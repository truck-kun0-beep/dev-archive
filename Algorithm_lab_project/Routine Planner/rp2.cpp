/* =====================================================================
   ROUTE PLANNER
   Algorithms Lab Project

   Models locations as vertices and roads as weighted, directed edges
   (a "two-way" road is simply stored as two directed edges). Finds
   shortest/fastest paths with Dijkstra's algorithm, supports basic
   map editing, and persists the map to a plain text file.
   ===================================================================== */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <queue>
#include <algorithm>
#include <limits>
#include <iomanip>

using namespace std;

const int INF = numeric_limits<int>::max() / 2;   // "no road" / unreachable
const string DATA_FILE = "map_data.txt";
const int MAX_WAYPOINTS = 7;                        // sanity cap on multi-stop input
const int LINE_WIDTH = 74;                          // width used for divider lines

/* ---------------------- GRAPH DATA ---------------------------------
   locations[i]      -> name of location i
   graph[i]          -> list of roads leading OUT of location i
   roads             -> master list of every directed road (used to
                         rebuild "graph" after edits, and to save the
                         file). Kept separate from "graph" so adding /
                         deleting a location never requires shifting a
                         2-D matrix by hand -- we just rebuild.
   --------------------------------------------------------------------*/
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

/* ==================== SMALL HELPERS ==================== */

// Rebuilds the adjacency list "graph" from "locations" + "roads".
// Called after ANY edit (add/delete location or road) so the two
// stay in sync. Simple and easy to explain: O(V + E).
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

// Exact name lookup (case-sensitive is fine here; names are stored
// exactly as typed). Returns -1 if not found.
int findLocation(const string &name) {
    for (size_t i = 0; i < locations.size(); i++)
        if (locations[i] == name) return (int)i;
    return -1;
}

string toLower(string s) {
    for (char &c : s) c = (char)tolower((unsigned char)c);
    return s;
}

// Partial, case-insensitive search. Returns the indices of every
// location whose name contains "query".
vector<int> searchLocation(const string &query) {
    vector<int> matches;
    string q = toLower(query);
    for (size_t i = 0; i < locations.size(); i++) {
        if (toLower(locations[i]).find(q) != string::npos)
            matches.push_back((int)i);
    }
    return matches;
}

// Reads a full line of text as input.
string readLine(const string &prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}

// Reads an integer, re-asking until valid.
int readInt(const string &prompt) {
    while (true) {
        cout << prompt;
        string s;
        getline(cin, s);
        stringstream ss(s);
        int val;
        if (ss >> val && ss.eof()) return val;
        cout << "[ERROR] Please enter a valid whole number.\n";
    }
}

// Asks the user to type a location name (full or partial) and lets
// them pick from the matches if more than one is found.
int resolveLocation(const string &label) {
    string query = readLine(label + ": ");
    vector<int> matches = searchLocation(query);

    if (matches.empty()) {
        cout << "[ERROR] No location matches \"" << query << "\".\n";
        return -1;
    }
    if (matches.size() == 1) return matches[0];

    cout << "\nMultiple locations match \"" << query << "\":\n";
    for (size_t i = 0; i < matches.size(); i++)
        cout << " " << i + 1 << ". " << locations[matches[i]] << "\n";
    int pick = readInt("Enter the number of the location you meant: ");
    if (pick < 1 || pick > (int)matches.size()) {
        cout << "[ERROR] Invalid selection.\n";
        return -1;
    }
    return matches[pick - 1];
}

/* ---------------------- OUTPUT / DISPLAY HELPERS --------------------
   printDivider() / printHeader() / pauseScreen() exist purely to make
   console output easier to read -- they don't touch any map data.
   --------------------------------------------------------------------*/
void printDivider(char c = '=') {
    cout << string(LINE_WIDTH, c) << "\n";
}

// Centers a title inside a divider line, e.g.:
// ============== ALL ROADS (4) ==============
void printHeader(const string &title, char c = '=') {
    int pad = (int)(LINE_WIDTH - title.size() - 2);
    if (pad < 2) { cout << title << "\n"; return; }
    int left = pad / 2, right = pad - left;
    cout << string(left, c) << " " << title << " " << string(right, c) << "\n";
}

// Holds the screen so a result isn't immediately wiped out by the
// next menu print. Called once after every menu action.
void pauseScreen() {
    cout << "\n(Press Enter to return to the menu) ";
    string dummy;
    getline(cin, dummy);
}

/* ==================== MAP EDITING ==================== */

// Adds a vertex (location). Returns true on success.
bool addLocation(const string &name) {
    if (name.empty()) { cout << "[ERROR] Location name cannot be empty.\n"; return false; }
    if (findLocation(name) != -1) { cout << "[ERROR] Location \"" << name << "\" already exists.\n"; return false; }
    locations.push_back(name);
    rebuildGraph();
    return true;
}

// Removes a vertex and every road touching it.
bool deleteLocation(const string &name) {
    int idx = findLocation(name);
    if (idx == -1) { cout << "[ERROR] Location not found.\n"; return false; }

    locations.erase(locations.begin() + idx);
    roads.erase(remove_if(roads.begin(), roads.end(), [&](const Road &r) {
        return r.from == name || r.to == name;
    }), roads.end());
    rebuildGraph();
    return true;
}

// Adds an edge. twoWay = true also adds the reverse direction.
bool addRoad(const string &from, const string &to, int dist, int time, bool twoWay) {
    if (findLocation(from) == -1) { cout << "[ERROR] Location \"" << from << "\" does not exist.\n"; return false; }
    if (findLocation(to) == -1)   { cout << "[ERROR] Location \"" << to   << "\" does not exist.\n"; return false; }
    if (from == to) { cout << "[ERROR] Cannot connect a location to itself.\n"; return false; }
    if (dist <= 0 || time <= 0) { cout << "[ERROR] Distance and time must be positive.\n"; return false; }

    for (const Road &r : roads)
        if (r.from == from && r.to == to) { cout << "[ERROR] This road already exists.\n"; return false; }

    roads.push_back({from, to, dist, time});
    if (twoWay) roads.push_back({to, from, dist, time});
    rebuildGraph();
    return true;
}

// Removes the road(s) between two locations.
bool deleteRoad(const string &from, const string &to, bool bothDirections) {
    size_t before = roads.size();
    roads.erase(remove_if(roads.begin(), roads.end(), [&](const Road &r) {
        if (r.from == from && r.to == to) return true;
        if (bothDirections && r.from == to && r.to == from) return true;
        return false;
    }), roads.end());

    if (roads.size() == before) { cout << "[ERROR] No such road exists.\n"; return false; }
    rebuildGraph();
    return true;
}

/* ==================== SAVE / LOAD ====================
   File layout (plain text):
       number_of_locations
       location_1
       location_2
       ...
       number_of_roads
       from|to|distance|time
       from|to|distance|time
       ...
   Every direction is its own line, so a two-way road is simply two
   lines. This format is identical to the original C project's file.
   ------------------------------------------------------------------ */
void saveMap() {
    ofstream fout(DATA_FILE);
    if (!fout) { cout << "[WARNING] Could not save map to \"" << DATA_FILE << "\".\n"; return; }

    fout << locations.size() << "\n";
    for (const string &name : locations) fout << name << "\n";

    fout << roads.size() << "\n";
    for (const Road &r : roads)
        fout << r.from << "|" << r.to << "|" << r.distance << "|" << r.time << "\n";
}

// Only ever READS the file -- never creates/overwrites it. If it is
// missing or broken, we start with an empty in-memory map instead of
// touching whatever is (or isn't) on disk.
bool loadMap() {
    ifstream fin(DATA_FILE);
    if (!fin) return false;

    int locCount;
    if (!(fin >> locCount)) return false;
    fin.ignore(); // consume the leftover newline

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

/* ==================== DIJKSTRA'S ALGORITHM ====================
   Classic adjacency-list + priority_queue Dijkstra.
     dist[]   -> shortest distance/time from "source" to every vertex
     parent[] -> previous vertex on that shortest path (for rebuilding it)
   useTime = true  -> minimize minutes
   useTime = false -> minimize kilometres
   "blocked" (optional) -> a per-vertex flag: any vertex marked true is
   treated as if it doesn't exist -- Dijkstra will never travel through
   it. Used by the "avoid these locations" alternative-route feature.
   Time complexity: O((V + E) log V)
   ================================================================ */
void dijkstra(int source, bool useTime, vector<int> &dist, vector<int> &parent,
              const vector<bool> *blocked = nullptr) {
    int n = (int)locations.size();
    dist.assign(n, INF);
    parent.assign(n, -1);
    vector<bool> visited(n, false);

    // Vertices the caller wants avoided are marked "visited" up front
    // so Dijkstra never expands them and never relaxes an edge into
    // them -- functionally identical to removing them from the graph.
    if (blocked) {
        for (int i = 0; i < n; i++)
            if ((*blocked)[i]) visited[i] = true;
    }

    // min-heap of (distance, vertex)
    priority_queue<pair<int,int>, vector<pair<int,int>>, greater<pair<int,int>>> pq;

    if (!visited[source]) {
        dist[source] = 0;
        pq.push({0, source});
    }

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

// Rebuilds the path (list of vertex indices, source -> dest) from a
// Dijkstra parent[] array.
vector<int> buildPath(const vector<int> &parent, int dest) {
    vector<int> path;
    for (int v = dest; v != -1; v = parent[v]) path.push_back(v);
    reverse(path.begin(), path.end());
    return path;
}

// Longest location name currently in play -- used so the path/road
// tables can size their name column instead of guessing a fixed width.
int longestNameWidth() {
    size_t w = 4; // minimum so headers like "FROM"/"TO" still fit
    for (const string &n : locations) w = max(w, n.size());
    return (int)min(w, (size_t)28); // cap so one giant name can't blow up the table
}

void printPath(const vector<int> &path, bool useTime) {
    if (path.size() < 2) return;

    // width based only on the names in THIS path, not every location
    size_t nameW = 4;
    for (int idx : path) nameW = max(nameW, locations[idx].size());

    const string unit = useTime ? "min" : "km";
    int total = 0;

    for (size_t i = 0; i + 1 < path.size(); i++) {
        int u = path[i], v = path[i + 1];
        for (const Edge &e : graph[u]) {
            if (e.to == v) {
                int w = useTime ? e.time : e.distance;
                total += w;
                cout << "  " << setw(2) << right << (i + 1) << ". "
                     << left << setw(nameW) << locations[u] << " -> "
                     << left << setw(nameW) << locations[v]
                     << "  " << right << setw(5) << w << " " << unit
                     << "   (running total: " << total << " " << unit << ")\n";
                break;
            }
        }
    }
}

/* ==================== ROUTE FEATURES ==================== */

void showRoute(int src, int dst, bool useTime) {
    if (src == dst) { cout << "\n[NOTE] Start and destination are the same place.\n"; return; }

    vector<int> dist, parent;
    dijkstra(src, useTime, dist, parent);

    if (dist[dst] >= INF) {
        cout << "\n[NO ROUTE FOUND] \"" << locations[src] << "\" and \"" << locations[dst]
             << "\" are not connected.\n";
        return;
    }

    vector<int> path = buildPath(parent, dst);
    cout << "\n";
    printHeader((useTime ? string("FASTEST ROUTE") : string("SHORTEST ROUTE")));
    cout << "  " << locations[src] << " -> " << locations[dst] << "\n";
    printDivider('-');
    printPath(path, useTime);
    printDivider('-');
    cout << "  TOTAL: " << dist[dst] << (useTime ? " min" : " km")
         << "  over " << path.size() - 1 << " road(s)\n";
    printDivider();
}

void compareRoutes(int src, int dst) {
    if (src == dst) { cout << "\n[NOTE] Start and destination are the same place.\n"; return; }

    vector<int> distByKm, parentByKm, distByMin, parentByMin;
    dijkstra(src, false, distByKm, parentByKm);
    dijkstra(src, true, distByMin, parentByMin);

    if (distByKm[dst] >= INF) {
        cout << "\n[NO ROUTE FOUND] These locations are not connected.\n";
        return;
    }

    cout << "\n";
    printHeader("ROUTE COMPARISON");
    cout << "  " << locations[src] << " -> " << locations[dst] << "\n";

    printDivider('-');
    cout << "  BY DISTANCE:\n";
    printPath(buildPath(parentByKm, dst), false);
    cout << "  TOTAL: " << distByKm[dst] << " km\n";

    printDivider('-');
    cout << "  BY TIME:\n";
    printPath(buildPath(parentByMin, dst), true);
    cout << "  TOTAL: " << distByMin[dst] << " min\n";
    printDivider();
}

/* ---------------------------------------------------------------------
   ALTERNATIVE ROUTE (avoid-locations version)

   1) Show the normal best route (shortest distance or fastest time).
   2) Ask the user which locations, if any, they'd like to avoid.
   3) Re-run Dijkstra with those locations blocked out of the graph
      entirely (as if they were deleted) and show the best route that
      still gets from src to dst without passing through any of them.
   --------------------------------------------------------------------- */
void alternativeRoute(int src, int dst, bool useTime, const vector<int> &avoid) {
    if (src == dst) { cout << "\n[NOTE] Start and destination are the same place.\n"; return; }

    // ---- Best route (no restrictions) ----
    vector<int> dist, parent;
    dijkstra(src, useTime, dist, parent);
    if (dist[dst] >= INF) { cout << "\n[NO ROUTE FOUND] These locations are not connected.\n"; return; }

    vector<int> bestPath = buildPath(parent, dst);
    cout << "\n";
    printHeader("BEST ROUTE");
    printPath(bestPath, useTime);
    cout << "  TOTAL: " << dist[dst] << (useTime ? " min" : " km") << "\n";

    // ---- Alternative route avoiding the chosen locations ----
    vector<bool> blocked(locations.size(), false);
    for (int idx : avoid) blocked[idx] = true;

    vector<int> altDist, altParent;
    dijkstra(src, useTime, altDist, altParent, &blocked);

    cout << "\n";
    printHeader("ALTERNATIVE ROUTE");
    if (avoid.empty()) {
        cout << "  (no locations were excluded)\n";
    } else {
        cout << "  (avoiding: ";
        for (size_t i = 0; i < avoid.size(); i++) {
            cout << locations[avoid[i]];
            if (i + 1 < avoid.size()) cout << ", ";
        }
        cout << ")\n";
    }
    printDivider('-');
    if (altDist[dst] >= INF) {
        cout << "  No route exists from \"" << locations[src] << "\" to \"" << locations[dst]
             << "\" avoiding the selected location(s).\n";
    } else {
        vector<int> altPath = buildPath(altParent, dst);
        printPath(altPath, useTime);
        cout << "  TOTAL: " << altDist[dst] << (useTime ? " min" : " km") << "\n";
    }
    printDivider();
}

// Multi-stop route: visits the chosen stops in the ORDER the user
// entered them (Start -> Stop1 -> Stop2 -> ... -> Destination).
// Each leg is just an independent Dijkstra call. This is NOT a TSP
// solver -- it does not try to find the best order, only the best
// path for the order given.
void multiStopRoute(const vector<int> &stops, bool useTime) {
    cout << "\n";
    printHeader("MULTI-STOP ROUTE");
    int grandTotal = 0;
    bool brokenLeg = false;

    for (size_t i = 0; i + 1 < stops.size(); i++) {
        int src = stops[i], dst = stops[i + 1];
        vector<int> dist, parent;
        dijkstra(src, useTime, dist, parent);

        cout << "\n  Leg " << i + 1 << ":  " << locations[src] << " -> " << locations[dst] << "\n";
        printDivider('-');
        if (dist[dst] >= INF) {
            cout << "  [NO ROUTE] These two stops are not connected.\n";
            brokenLeg = true;
            continue;
        }
        printPath(buildPath(parent, dst), useTime);
        grandTotal += dist[dst];
    }

    printDivider();
    if (brokenLeg) cout << "  [WARNING] Grand total is incomplete -- one or more legs had no route.\n";
    cout << "  GRAND TOTAL: " << grandTotal << (useTime ? " min" : " km") << "\n";
    printDivider();
}

/* ==================== DISPLAY ==================== */

void displayLocations() {
    if (locations.empty()) { cout << "\n[INFO] No locations yet.\n"; return; }
    cout << "\n";
    printHeader("ALL LOCATIONS (" + to_string(locations.size()) + ")");
    for (size_t i = 0; i < locations.size(); i++)
        cout << "  " << setw(3) << right << (i + 1) << ".  " << locations[i] << "\n";
    printDivider();
}

void displayRoads() {
    if (roads.empty()) { cout << "\n[INFO] No roads yet.\n"; return; }
    int nameW = longestNameWidth();

    cout << "\n";
    printHeader("ALL ROADS (" + to_string(roads.size()) + ")");
    cout << "  " << left << setw(nameW) << "FROM" << "     "
         << left << setw(nameW) << "TO" << "     "
         << right << setw(4) << "DIST" << right << setw(8) << "TIME" << "\n";
    printDivider('-');
    for (const Road &r : roads)
        cout << "  " << left << setw(nameW) << r.from << "  -> "
             << left << setw(nameW) << r.to << "  "
             << right << setw(4) << r.distance << " km"
             << right << setw(5) << r.time << " min\n";
    printDivider();
}

/* ==================== MENU HANDLERS ==================== */

void menuAddLocation() {
    string name = readLine("\nEnter new location name: ");
    if (addLocation(name)) { cout << "[OK] \"" << name << "\" added.\n"; saveMap(); }
}

void menuDeleteLocation() {
    int idx = resolveLocation("\nLocation to delete");
    if (idx == -1) return;
    string name = locations[idx];
    string confirm = readLine("Delete \"" + name + "\" and all its roads? (yes/no): ");
    if (toLower(confirm) != "yes") { cout << "Cancelled.\n"; return; }
    deleteLocation(name);
    cout << "[OK] \"" << name << "\" deleted.\n";
    saveMap();
}

void menuAddRoad() {
    if (locations.size() < 2) { cout << "\n[ERROR] Need at least 2 locations first.\n"; return; }
    int i = resolveLocation("\nFrom location");
    if (i == -1) return;
    int j = resolveLocation("To location");
    if (j == -1) return;

    int dist = readInt("Distance in km: ");
    int time = readInt("Time in minutes: ");
    int twoWay = readInt("Is this a two-way road? (1 = Yes, 0 = One-way): ");

    if (addRoad(locations[i], locations[j], dist, time, twoWay == 1)) {
        cout << "[OK] Road added.\n";
        saveMap();
    }
}

void menuDeleteRoad() {
    if (locations.size() < 2) { cout << "\n[ERROR] Need at least 2 locations.\n"; return; }
    int i = resolveLocation("\nFrom location");
    if (i == -1) return;
    int j = resolveLocation("To location");
    if (j == -1) return;

    int both = readInt("Remove both directions? (1 = Yes, 0 = Just this direction): ");
    if (deleteRoad(locations[i], locations[j], both == 1)) {
        cout << "[OK] Road removed.\n";
        saveMap();
    }
}

void menuFindRoute(bool useTime) {
    if (locations.empty()) { cout << "\n[ERROR] No locations yet.\n"; return; }
    int src = resolveLocation("\nStarting location");
    if (src == -1) return;
    int dst = resolveLocation("Destination");
    if (dst == -1) return;
    showRoute(src, dst, useTime);
}

void menuCompare() {
    if (locations.empty()) { cout << "\n[ERROR] No locations yet.\n"; return; }
    int src = resolveLocation("\nStarting location");
    if (src == -1) return;
    int dst = resolveLocation("Destination");
    if (dst == -1) return;
    compareRoutes(src, dst);
}

void menuAlternative() {
    if (locations.empty()) { cout << "\n[ERROR] No locations yet.\n"; return; }
    int src = resolveLocation("\nStarting location");
    if (src == -1) return;
    int dst = resolveLocation("Destination");
    if (dst == -1) return;
    int modeChoice = readInt("Rank by 1) Distance or 2) Time? : ");
    bool useTime = (modeChoice == 2);

    // Ask which locations to avoid AFTER the mode is picked, but the
    // best route itself is printed inside alternativeRoute() so it
    // always appears first, exactly as requested.
    int avoidCount = readInt("How many locations would you like to avoid (0 for none)? ");
    if (avoidCount < 0) { cout << "[ERROR] Out of range.\n"; return; }

    vector<int> avoid;
    for (int i = 0; i < avoidCount; i++) {
        while (true) {
            int idx = resolveLocation("Location to avoid #" + to_string(i + 1));
            if (idx == -1) return;
            if (idx == src || idx == dst) {
                cout << "[ERROR] You can't avoid the start or destination.\n";
                continue;
            }
            if (find(avoid.begin(), avoid.end(), idx) != avoid.end()) {
                cout << "[ERROR] This location has already been selected.\n";
                continue;
            }
            avoid.push_back(idx);
            break;
        }
    }

    alternativeRoute(src, dst, useTime, avoid);
}

void menuMultiStop() {
    if (locations.size() < 2) { cout << "\n[ERROR] Need at least 2 locations.\n"; return; }

    int modeChoice = readInt("\nOptimize by 1) Distance or 2) Time? : ");
    bool useTime = (modeChoice == 2);

    vector<int> stops;
    int start = resolveLocation("Start location");
    if (start == -1) return;
    stops.push_back(start);

    int stopCount = readInt("How many stops in between (0-7)? ");
    if (stopCount < 0 || stopCount > MAX_WAYPOINTS) { cout << "[ERROR] Out of range.\n"; return; }

    for (int i = 0; i < stopCount; i++) {
        while (true) {
            int idx = resolveLocation("Stop #" + to_string(i + 1));
            if (idx == -1) return;
            if (find(stops.begin(), stops.end(), idx) != stops.end()) {
                cout << "[ERROR] This location has already been selected.\n";
                continue;
            }
            stops.push_back(idx);
            break;
        }
    }

    while (true) {
        int dest = resolveLocation("Destination");
        if (dest == -1) return;
        if (find(stops.begin(), stops.end(), dest) != stops.end()) {
            cout << "[ERROR] This location has already been selected.\n";
            continue;
        }
        stops.push_back(dest);
        break;
    }

    multiStopRoute(stops, useTime);
}

/* ==================== MAIN ==================== */

int main() {
    bool loaded = loadMap();

    cout << "=====================================================\n";
    cout << "                   ROUTE PLANNER\n";
    cout << "=====================================================\n";
    if (!loaded) {
        cout << "[WARNING] Could not find \"" << DATA_FILE << "\". Starting with an empty map.\n";
                cout << "\n----------------------------------------------------------------------\n";
    }

    bool running = true;
    while (running) {
        cout << " 1. Find Shortest Route\n";
        cout << " 2. Find Fastest Route\n";
        cout << " 3. Multi-Stop Route\n";
        cout << " 4. Compare Routes\n";
        cout << " 5. Alternative Route\n";
        cout << " 6. Add Location\n";
        cout << " 7. Delete Location\n";
        cout << " 8. Add Road\n";
        cout << " 9. Delete Road\n";
        cout << "10. Display All Locations\n";
        cout << "11. Display All Roads\n";
        cout << " 0. Exit\n";
        cout << "----------------------------------------------------\n";

        int choice = readInt("Enter your choice: ");
        switch (choice) {
            case 1: menuFindRoute(false); break;
            case 2: menuFindRoute(true); break;
            case 3: menuMultiStop(); break;
            case 4: menuCompare(); break;
            case 5: menuAlternative(); break;
            case 6: menuAddLocation(); break;
            case 7: menuDeleteLocation(); break;
            case 8: menuAddRoad(); break;
            case 9: menuDeleteRoad(); break;
            case 10: displayLocations(); break;
            case 11: displayRoads(); break;
            case 0: cout << "\nGoodbye!\n"; running = false; break;
            default: cout << "[ERROR] Invalid choice.\n";
        }

        if (running && choice != 0) {
            pauseScreen();
            cout << "\n";
        }
    }
    return 0;
}