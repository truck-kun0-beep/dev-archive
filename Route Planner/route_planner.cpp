/* =====================================================================
   SMART ROUTE PLANNER - C++ BACKEND
   Algorithms Lab Project

   This file keeps the original graph model and Dijkstra's algorithm
   from the console version, and exposes them over a small local
   HTTP + JSON API so a browser front-end can drive the same route
   logic that used to live behind a text menu.

   Everything under "GRAPH DATA / ALGORITHM CORE" is the same graph +
   Dijkstra design as the original project (adjacency list, min-heap,
   O((V + E) log V)). Everything under "HTTP SERVER" is plumbing only
   -- a tiny hand-rolled HTTP server (POSIX sockets) and a tiny JSON
   reader/writer, written from scratch so the project has no external
   dependencies to install.
   ===================================================================== */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <queue>
#include <algorithm>
#include <limits>
#include <mutex>
#include <thread>
#include <cstring>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>

using namespace std;

const int INF = numeric_limits<int>::max() / 2;   // "no road" / unreachable
const string DATA_FILE = "map_data.txt";
const int MAX_WAYPOINTS = 7;                        // sanity cap on multi-stop input
const int PORT = 8080;

/* =====================================================================
   GRAPH DATA / ALGORITHM CORE
   (same model as the original console project)
   ===================================================================== */

struct Edge {
    int to;
    int distance;   // km
    int time;       // minutes
};

struct Road {
    string from, to;
    int distance, time;
};

vector<string> locations;
vector<vector<Edge>> graph;
vector<Road> roads;

// Guards "locations" / "graph" / "roads" since the HTTP server can
// handle a read while an edit is in flight on another thread.
mutex graphMutex;

void rebuildGraph() {
    graph.assign(locations.size(), {});
    for (const Road &r : roads) {
        int u = -1, v = -1;
        for (size_t i = 0; i < locations.size(); i++) {
            if (locations[i] == r.from) u = (int)i;
            if (locations[i] == r.to)   v = (int)i;
        }
        if (u != -1 && v != -1) {
            graph[u].push_back({v, r.distance, r.time});
        }
    }
}

int findLocation(const string &name) {
    for (size_t i = 0; i < locations.size(); i++)
        if (locations[i] == name) return (int)i;
    return -1;
}

string toLower(string s) {
    for (char &c : s) c = (char)tolower((unsigned char)c);
    return s;
}

// Partial, case-insensitive search -- powers the /api/search autocomplete.
vector<int> searchLocation(const string &query) {
    vector<int> matches;
    string q = toLower(query);
    for (size_t i = 0; i < locations.size(); i++) {
        if (toLower(locations[i]).find(q) != string::npos)
            matches.push_back((int)i);
    }
    return matches;
}

/* ---------------------- MAP EDITING ---------------------------------- */

bool addLocation(const string &name, string &error) {
    if (name.empty()) { error = "Location name cannot be empty."; return false; }
    if (findLocation(name) != -1) { error = "Location \"" + name + "\" already exists."; return false; }
    locations.push_back(name);
    rebuildGraph();
    return true;
}

bool deleteLocation(const string &name, string &error) {
    int idx = findLocation(name);
    if (idx == -1) { error = "Location not found."; return false; }
    locations.erase(locations.begin() + idx);
    roads.erase(remove_if(roads.begin(), roads.end(), [&](const Road &r) {
        return r.from == name || r.to == name;
    }), roads.end());
    rebuildGraph();
    return true;
}

bool addRoad(const string &from, const string &to, int dist, int time, bool twoWay, string &error) {
    if (findLocation(from) == -1) { error = "Location \"" + from + "\" does not exist."; return false; }
    if (findLocation(to) == -1)   { error = "Location \"" + to   + "\" does not exist."; return false; }
    if (from == to) { error = "Cannot connect a location to itself."; return false; }
    if (dist <= 0 || time <= 0) { error = "Distance and time must be positive."; return false; }
    for (const Road &r : roads)
        if (r.from == from && r.to == to) { error = "This road already exists."; return false; }

    roads.push_back({from, to, dist, time});
    if (twoWay) roads.push_back({to, from, dist, time});
    rebuildGraph();
    return true;
}

bool deleteRoad(const string &from, const string &to, bool bothDirections, string &error) {
    size_t before = roads.size();
    roads.erase(remove_if(roads.begin(), roads.end(), [&](const Road &r) {
        if (r.from == from && r.to == to) return true;
        if (bothDirections && r.from == to && r.to == from) return true;
        return false;
    }), roads.end());
    if (roads.size() == before) { error = "No such road exists."; return false; }
    rebuildGraph();
    return true;
}

/* ---------------------- SAVE / LOAD ----------------------------------
   Same plain-text layout as the original project:
       count
       name...
       count
       from|to|distance|time...
   ------------------------------------------------------------------ */
void saveMap() {
    ofstream fout(DATA_FILE);
    if (!fout) { cerr << "[WARNING] Could not save map to \"" << DATA_FILE << "\".\n"; return; }
    fout << locations.size() << "\n";
    for (const string &name : locations) fout << name << "\n";
    fout << roads.size() << "\n";
    for (const Road &r : roads)
        fout << r.from << "|" << r.to << "|" << r.distance << "|" << r.time << "\n";
}

bool loadMap() {
    ifstream fin(DATA_FILE);
    if (!fin) return false;

    int locCount;
    if (!(fin >> locCount)) return false;
    fin.ignore();

    for (int i = 0; i < locCount; i++) {
        string name;
        if (!getline(fin, name)) break;
        locations.push_back(name);
    }

    int roadCount;
    if (fin >> roadCount) {
        fin.ignore();
        for (int i = 0; i < roadCount; i++) {
            string line;
            if (!getline(fin, line)) break;
            stringstream ss(line);
            string from, to, distStr, timeStr;
            getline(ss, from, '|');
            getline(ss, to, '|');
            getline(ss, distStr, '|');
            getline(ss, timeStr, '|');
            if (from.empty() || to.empty() || distStr.empty() || timeStr.empty()) continue;
            roads.push_back({from, to, stoi(distStr), stoi(timeStr)});
        }
    }

    rebuildGraph();
    return true;
}

/* ---------------------- DIJKSTRA'S ALGORITHM --------------------------
   Unchanged from the console version: adjacency-list + priority_queue,
   O((V + E) log V). useTime picks the edge weight (minutes vs km).
   ------------------------------------------------------------------ */
void dijkstra(int source, bool useTime, vector<int> &dist, vector<int> &parent) {
    int n = (int)locations.size();
    dist.assign(n, INF);
    parent.assign(n, -1);
    vector<bool> visited(n, false);

    priority_queue<pair<int,int>, vector<pair<int,int>>, greater<pair<int,int>>> pq;
    dist[source] = 0;
    pq.push({0, source});

    while (!pq.empty()) {
        int u = pq.top().second;
        pq.pop();
        if (visited[u]) continue;
        visited[u] = true;

        for (const Edge &e : graph[u]) {
            int w = useTime ? e.time : e.distance;
            if (!visited[e.to] && dist[u] + w < dist[e.to]) {
                dist[e.to] = dist[u] + w;
                parent[e.to] = u;
                pq.push({dist[e.to], e.to});
            }
        }
    }
}

vector<int> buildPath(const vector<int> &parent, int dest) {
    vector<int> path;
    for (int v = dest; v != -1; v = parent[v]) path.push_back(v);
    reverse(path.begin(), path.end());
    return path;
}

/* =====================================================================
   TINY JSON HELPERS (read + write)
   The frontend only ever sends small, flat objects we control, so this
   is intentionally a minimal hand-rolled reader rather than a full
   JSON library -- just enough to pull strings/numbers/bools/arrays
   out of a request body and to build response objects.
   ===================================================================== */

string jsonEscape(const string &s) {
    string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += c;
        }
    }
    return out;
}

// Finds "key" then returns the raw text of its value (trimmed), or ""
// if the key isn't present. Good enough for our flat request bodies.
string jsonFindRaw(const string &body, const string &key) {
    string needle = "\"" + key + "\"";
    size_t pos = body.find(needle);
    if (pos == string::npos) return "";
    pos = body.find(':', pos + needle.size());
    if (pos == string::npos) return "";
    pos++;
    while (pos < body.size() && isspace((unsigned char)body[pos])) pos++;

    if (pos < body.size() && body[pos] == '"') {
        size_t end = pos + 1;
        string val;
        while (end < body.size() && body[end] != '"') {
            if (body[end] == '\\' && end + 1 < body.size()) {
                char n = body[end + 1];
                if (n == 'n') val += '\n';
                else if (n == 't') val += '\t';
                else val += n;
                end += 2;
            } else {
                val += body[end];
                end++;
            }
        }
        return val;
    }
    if (pos < body.size() && body[pos] == '[') {
        int depth = 0;
        size_t end = pos;
        do {
            if (body[end] == '[') depth++;
            else if (body[end] == ']') depth--;
            end++;
        } while (end < body.size() && depth > 0);
        return body.substr(pos, end - pos);
    }
    size_t end = pos;
    while (end < body.size() && body[end] != ',' && body[end] != '}' && body[end] != ']') end++;
    string raw = body.substr(pos, end - pos);
    while (!raw.empty() && isspace((unsigned char)raw.back())) raw.pop_back();
    return raw;
}

string jsonGetString(const string &body, const string &key, const string &def = "") {
    string v = jsonFindRaw(body, key);
    return v.empty() ? def : v;
}

int jsonGetInt(const string &body, const string &key, int def = 0) {
    string v = jsonFindRaw(body, key);
    if (v.empty()) return def;
    try { return stoi(v); } catch (...) { return def; }
}

bool jsonGetBool(const string &body, const string &key, bool def = false) {
    string v = jsonFindRaw(body, key);
    if (v.empty()) return def;
    return v == "true";
}

// Parses a JSON array of strings like ["A","B","C"] into a vector.
vector<string> jsonGetStringArray(const string &body, const string &key) {
    vector<string> out;
    string raw = jsonFindRaw(body, key);
    size_t i = 0;
    while (i < raw.size()) {
        if (raw[i] == '"') {
            size_t end = i + 1;
            string val;
            while (end < raw.size() && raw[end] != '"') {
                if (raw[end] == '\\' && end + 1 < raw.size()) { val += raw[end + 1]; end += 2; }
                else { val += raw[end]; end++; }
            }
            out.push_back(val);
            i = end + 1;
        } else {
            i++;
        }
    }
    return out;
}

/* =====================================================================
   API HANDLERS
   Each returns (httpStatus, jsonBody). This is where the frontend's
   requests are translated into calls on the graph/Dijkstra core above.
   ===================================================================== */

string locationsToJsonArray() {
    ostringstream out;
    out << "[";
    for (size_t i = 0; i < locations.size(); i++) {
        if (i) out << ",";
        out << "{\"id\":" << i << ",\"name\":\"" << jsonEscape(locations[i]) << "\"}";
    }
    out << "]";
    return out.str();
}

pair<int,string> handleGetLocations() {
    lock_guard<mutex> lock(graphMutex);
    ostringstream out;
    out << "{\"success\":true,\"locations\":" << locationsToJsonArray() << "}";
    return {200, out.str()};
}

pair<int,string> handleGetGraph() {
    lock_guard<mutex> lock(graphMutex);
    ostringstream out;
    out << "{\"success\":true,\"nodes\":[";
    for (size_t i = 0; i < locations.size(); i++) {
        if (i) out << ",";
        out << "{\"id\":" << i << ",\"name\":\"" << jsonEscape(locations[i]) << "\"}";
    }
    out << "],\"edges\":[";
    bool first = true;
    for (size_t u = 0; u < graph.size(); u++) {
        for (const Edge &e : graph[u]) {
            if (!first) out << ",";
            first = false;
            out << "{\"from\":" << u << ",\"to\":" << e.to
                << ",\"distance\":" << e.distance << ",\"time\":" << e.time << "}";
        }
    }
    out << "]}";
    return {200, out.str()};
}

pair<int,string> handleSearch(const string &query) {
    lock_guard<mutex> lock(graphMutex);
    vector<int> matches = searchLocation(query);
    ostringstream out;
    out << "{\"success\":true,\"matches\":[";
    for (size_t i = 0; i < matches.size(); i++) {
        if (i) out << ",";
        out << "{\"id\":" << matches[i] << ",\"name\":\"" << jsonEscape(locations[matches[i]]) << "\"}";
    }
    out << "]}";
    return {200, out.str()};
}

// Builds {"names":[...],"ids":[...]} for a Dijkstra path.
string pathToJson(const vector<int> &path) {
    ostringstream out;
    out << "{\"names\":[";
    for (size_t i = 0; i < path.size(); i++) {
        if (i) out << ",";
        out << "\"" << jsonEscape(locations[path[i]]) << "\"";
    }
    out << "],\"ids\":[";
    for (size_t i = 0; i < path.size(); i++) {
        if (i) out << ",";
        out << path[i];
    }
    out << "]}";
    return out.str();
}

pair<int,string> handleRoute(const string &body) {
    lock_guard<mutex> lock(graphMutex);
    string from = jsonGetString(body, "from");
    string to   = jsonGetString(body, "to");
    string mode = jsonGetString(body, "mode", "distance"); // "distance" or "time"
    bool useTime = (mode == "time");

    int src = findLocation(from);
    int dst = findLocation(to);
    if (src == -1 || dst == -1)
        return {404, "{\"success\":false,\"error\":\"One or both locations were not found.\"}"};
    if (src == dst)
        return {200, "{\"success\":false,\"error\":\"Start and destination are the same place.\"}"};

    vector<int> dist, parent;
    dijkstra(src, useTime, dist, parent);
    if (dist[dst] >= INF)
        return {200, "{\"success\":false,\"error\":\"No route exists between these locations.\"}"};

    vector<int> path = buildPath(parent, dst);

    // Also compute the "other" metric along this same path for the stat cards.
    int otherMetric = 0;
    for (size_t i = 0; i + 1 < path.size(); i++)
        for (const Edge &e : graph[path[i]])
            if (e.to == path[i + 1]) { otherMetric += useTime ? e.distance : e.time; break; }

    ostringstream out;
    out << "{\"success\":true,"
        << "\"distance\":" << (useTime ? otherMetric : dist[dst]) << ","
        << "\"time\":" << (useTime ? dist[dst] : otherMetric) << ","
        << "\"mode\":\"" << (useTime ? "time" : "distance") << "\","
        << "\"path\":" << pathToJson(path)
        << "}";
    return {200, out.str()};
}

pair<int,string> handleMultiStop(const string &body) {
    lock_guard<mutex> lock(graphMutex);
    vector<string> stopNames = jsonGetStringArray(body, "stops");
    string mode = jsonGetString(body, "mode", "distance");
    bool useTime = (mode == "time");

    if (stopNames.size() < 2)
        return {400, "{\"success\":false,\"error\":\"Need at least a start and a destination.\"}"};
    if ((int)stopNames.size() > MAX_WAYPOINTS + 2)
        return {400, "{\"success\":false,\"error\":\"Too many stops.\"}"};

    vector<int> stopIds;
    for (const string &n : stopNames) {
        int id = findLocation(n);
        if (id == -1)
            return {404, "{\"success\":false,\"error\":\"Location \\\"" + jsonEscape(n) + "\\\" was not found.\"}"};
        stopIds.push_back(id);
    }

    ostringstream legsJson;
    legsJson << "[";
    int totalDistance = 0, totalTime = 0;
    bool brokenLeg = false;
    vector<int> fullPath; // merged path across every leg, for the map

    for (size_t i = 0; i + 1 < stopIds.size(); i++) {
        int src = stopIds[i], dst = stopIds[i + 1];
        vector<int> dist, parent;
        dijkstra(src, useTime, dist, parent);

        if (i) legsJson << ",";
        if (dist[dst] >= INF) {
            brokenLeg = true;
            legsJson << "{\"success\":false,\"from\":\"" << jsonEscape(locations[src])
                      << "\",\"to\":\"" << jsonEscape(locations[dst]) << "\"}";
            continue;
        }

        vector<int> path = buildPath(parent, dst);
        int otherMetric = 0;
        for (size_t k = 0; k + 1 < path.size(); k++)
            for (const Edge &e : graph[path[k]])
                if (e.to == path[k + 1]) { otherMetric += useTime ? e.distance : e.time; break; }

        int legDistance = useTime ? otherMetric : dist[dst];
        int legTime = useTime ? dist[dst] : otherMetric;
        totalDistance += legDistance;
        totalTime += legTime;

        if (fullPath.empty()) fullPath = path;
        else fullPath.insert(fullPath.end(), path.begin() + 1, path.end());

        legsJson << "{\"success\":true,\"from\":\"" << jsonEscape(locations[src])
                  << "\",\"to\":\"" << jsonEscape(locations[dst])
                  << "\",\"distance\":" << legDistance
                  << ",\"time\":" << legTime
                  << ",\"path\":" << pathToJson(path) << "}";
    }
    legsJson << "]";

    ostringstream out;
    out << "{\"success\":true,\"brokenLeg\":" << (brokenLeg ? "true" : "false")
        << ",\"totalDistance\":" << totalDistance
        << ",\"totalTime\":" << totalTime
        << ",\"legs\":" << legsJson.str()
        << ",\"fullPath\":" << pathToJson(fullPath)
        << "}";
    return {200, out.str()};
}

pair<int,string> handleAddLocation(const string &body) {
    lock_guard<mutex> lock(graphMutex);
    string name = jsonGetString(body, "name");
    string error;
    if (!addLocation(name, error)) return {400, "{\"success\":false,\"error\":\"" + jsonEscape(error) + "\"}"};
    saveMap();
    return {200, "{\"success\":true,\"id\":" + to_string(locations.size() - 1) + "}"};
}

pair<int,string> handleDeleteLocation(const string &body) {
    lock_guard<mutex> lock(graphMutex);
    string name = jsonGetString(body, "name");
    string error;
    if (!deleteLocation(name, error)) return {400, "{\"success\":false,\"error\":\"" + jsonEscape(error) + "\"}"};
    saveMap();
    return {200, "{\"success\":true}"};
}

pair<int,string> handleAddRoad(const string &body) {
    lock_guard<mutex> lock(graphMutex);
    string from = jsonGetString(body, "from");
    string to = jsonGetString(body, "to");
    int dist = jsonGetInt(body, "distance");
    int time = jsonGetInt(body, "time");
    bool twoWay = jsonGetBool(body, "twoWay", true);
    string error;
    if (!addRoad(from, to, dist, time, twoWay, error))
        return {400, "{\"success\":false,\"error\":\"" + jsonEscape(error) + "\"}"};
    saveMap();
    return {200, "{\"success\":true}"};
}

pair<int,string> handleDeleteRoad(const string &body) {
    lock_guard<mutex> lock(graphMutex);
    string from = jsonGetString(body, "from");
    string to = jsonGetString(body, "to");
    bool both = jsonGetBool(body, "bothDirections", false);
    string error;
    if (!deleteRoad(from, to, both, error))
        return {400, "{\"success\":false,\"error\":\"" + jsonEscape(error) + "\"}"};
    saveMap();
    return {200, "{\"success\":true}"};
}

/* =====================================================================
   HTTP SERVER
   Minimal POSIX-socket HTTP/1.1 server: no external library, just
   enough of the protocol to serve a small JSON API on localhost.
   ===================================================================== */

struct HttpRequest {
    string method;
    string path;
    string query;
    string body;
};

// Reads one full request (headers, then body via Content-Length) off a
// connected socket.
bool readRequest(int client, HttpRequest &req) {
    string raw;
    char buf[4096];

    size_t headerEnd = string::npos;
    while (headerEnd == string::npos) {
        ssize_t n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) return false;
        raw.append(buf, n);
        headerEnd = raw.find("\r\n\r\n");
        if (raw.size() > 1 << 20) return false; // guard against runaway headers
    }

    string headerPart = raw.substr(0, headerEnd);
    string bodyPart = raw.substr(headerEnd + 4);

    istringstream headerStream(headerPart);
    string requestLine;
    getline(headerStream, requestLine);
    if (!requestLine.empty() && requestLine.back() == '\r') requestLine.pop_back();

    istringstream lineStream(requestLine);
    string fullPath;
    lineStream >> req.method >> fullPath;

    size_t qPos = fullPath.find('?');
    if (qPos != string::npos) {
        req.path = fullPath.substr(0, qPos);
        req.query = fullPath.substr(qPos + 1);
    } else {
        req.path = fullPath;
        req.query = "";
    }

    int contentLength = 0;
    string headerLine;
    while (getline(headerStream, headerLine)) {
        if (!headerLine.empty() && headerLine.back() == '\r') headerLine.pop_back();
        string lower = toLower(headerLine);
        if (lower.rfind("content-length:", 0) == 0) {
            contentLength = atoi(headerLine.substr(headerLine.find(':') + 1).c_str());
        }
    }

    while ((int)bodyPart.size() < contentLength) {
        ssize_t n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0) break;
        bodyPart.append(buf, n);
    }
    req.body = bodyPart;
    return true;
}

string urlDecode(const string &s) {
    string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int val;
            sscanf(s.substr(i + 1, 2).c_str(), "%x", &val);
            out += (char)val;
            i += 2;
        } else if (s[i] == '+') {
            out += ' ';
        } else {
            out += s[i];
        }
    }
    return out;
}

string queryParam(const string &query, const string &key) {
    size_t pos = 0;
    while (pos < query.size()) {
        size_t amp = query.find('&', pos);
        if (amp == string::npos) amp = query.size();
        string pair = query.substr(pos, amp - pos);
        size_t eq = pair.find('=');
        if (eq != string::npos && pair.substr(0, eq) == key)
            return urlDecode(pair.substr(eq + 1));
        pos = amp + 1;
    }
    return "";
}

void sendResponse(int client, int status, const string &body) {
    string statusText = status == 200 ? "OK" : status == 404 ? "Not Found" :
                         status == 400 ? "Bad Request" : status == 204 ? "No Content" : "Error";
    ostringstream out;
    out << "HTTP/1.1 " << status << " " << statusText << "\r\n"
        << "Content-Type: application/json\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Access-Control-Allow-Origin: *\r\n"
        << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        << "Access-Control-Allow-Headers: Content-Type\r\n"
        << "Connection: close\r\n\r\n"
        << body;
    string full = out.str();
    send(client, full.c_str(), full.size(), 0);
}

void handleClient(int client) {
    HttpRequest req;
    if (!readRequest(client, req)) { close(client); return; }

    if (req.method == "OPTIONS") {
        sendResponse(client, 204, "");
        close(client);
        return;
    }

    pair<int,string> result = {404, "{\"success\":false,\"error\":\"Unknown endpoint.\"}"};

    if (req.method == "GET" && req.path == "/api/locations") {
        result = handleGetLocations();
    } else if (req.method == "GET" && req.path == "/api/graph") {
        result = handleGetGraph();
    } else if (req.method == "GET" && req.path == "/api/search") {
        result = handleSearch(queryParam(req.query, "q"));
    } else if (req.method == "POST" && req.path == "/api/route") {
        result = handleRoute(req.body);
    } else if (req.method == "POST" && req.path == "/api/multistop") {
        result = handleMultiStop(req.body);
    } else if (req.method == "POST" && req.path == "/api/locations/add") {
        result = handleAddLocation(req.body);
    } else if (req.method == "POST" && req.path == "/api/locations/delete") {
        result = handleDeleteLocation(req.body);
    } else if (req.method == "POST" && req.path == "/api/roads/add") {
        result = handleAddRoad(req.body);
    } else if (req.method == "POST" && req.path == "/api/roads/delete") {
        result = handleDeleteRoad(req.body);
    } else if (req.method == "GET" && req.path == "/api/health") {
        result = {200, "{\"success\":true,\"status\":\"ok\"}"};
    }

    sendResponse(client, result.first, result.second);
    close(client);
}

int main() {
    bool loaded = loadMap();
    cout << "=====================================================\n";
    cout << "           SMART ROUTE PLANNER - C++ BACKEND\n";
    cout << "=====================================================\n";
    if (!loaded) {
        cout << "[WARNING] Could not find \"" << DATA_FILE << "\". Starting with an empty map.\n";
    } else {
        cout << "[OK] Loaded " << locations.size() << " locations and " << roads.size() << " roads.\n";
    }

    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) { cerr << "[ERROR] Could not create socket.\n"; return 1; }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server, (sockaddr*)&address, sizeof(address)) < 0) {
        cerr << "[ERROR] Could not bind to port " << PORT << ". Is it already in use?\n";
        return 1;
    }
    if (listen(server, 32) < 0) {
        cerr << "[ERROR] Could not listen on port " << PORT << ".\n";
        return 1;
    }

    cout << "[OK] API listening on http://localhost:" << PORT << "\n";
    cout << "     Open index.html in your browser to use the app.\n";
    cout << "=====================================================\n";

    while (true) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int client = accept(server, (sockaddr*)&clientAddr, &clientLen);
        if (client < 0) continue;
        thread(handleClient, client).detach();
    }

    close(server);
    return 0;
}
