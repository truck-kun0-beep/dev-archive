#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define MAX_LOCATIONS 80
#define MAX_NAME_LEN 50
#define INF 999999
#define MODE_DISTANCE 1
#define MODE_TIME 2
#define DATA_FILE "map_data.txt"
#define MAX_ALT_ROUTES 3
#define MAX_PATHS_STORE 300
#define MAX_WAYPOINTS 7
#define MAX_KEY_NODES (MAX_WAYPOINTS + 2)

typedef struct {
    char names[MAX_LOCATIONS][MAX_NAME_LEN];
    int distance[MAX_LOCATIONS][MAX_LOCATIONS];
    int time[MAX_LOCATIONS][MAX_LOCATIONS];
    int numLocations;
} Graph;

typedef struct {
    int path[MAX_LOCATIONS];
    int length;
    int weight;
} PathResult;

typedef enum {
    LOAD_OK,
    LOAD_NOT_FOUND,
    LOAD_INVALID
} LoadStatus;

void initGraph(Graph *g);
void readLine(const char *prompt, char *buffer, int size);
int readInt(const char *prompt);
int readChoiceInt(const char *prompt, int optionA, int optionB);
int equalsIgnoreCase(const char *a, const char *b);
int containsIgnoreCase(const char *text, const char *sub);
int findLocationIndex(Graph *g, const char *name);
int findMatches(Graph *g, const char *query, int matches[]);
int resolveLocationInteractive(Graph *g, const char *promptLabel);
void pauseScreen(void);
void swapInt(int *a, int *b);

int addLocation(Graph *g, const char *name, int quiet);
int addRoad(Graph *g, const char *from, const char *to, int dist, int time, int twoWay, int quiet);
void deleteLocation(Graph *g, int idx);
void deleteRoad(Graph *g, int i, int j, int bothDirections);

void saveMapToFile(Graph *g);
LoadStatus loadMapFromFile(Graph *g);

void dijkstra(Graph *g, int source, int mode, int dist[], int prev[]);
void buildPathArray(int prev[], int dest, int path[], int *pathLen);
void showRouteByIndex(Graph *g, int src, int dst, int mode);

void dfsAllPaths(Graph *g, int (*weight)[MAX_LOCATIONS], int u, int dst,
                 int visited[], int path[], int depth, int currentWeight,
                 PathResult results[], int *resultCount);
void sortPathResults(PathResult results[], int count);

void permuteAndEvaluate(int order[], int k, int n, int keyNodes[],
                        int keyDist[MAX_KEY_NODES][MAX_LOCATIONS],
                        int *bestTotal, int bestOrder[], int *found,
                        int *unreachableCount);

void displayAllLocations(Graph *g);
void displayAllRoads(Graph *g);

void menuAddLocation(Graph *g);
void menuAddRoad(Graph *g);
void menuDeleteLocation(Graph *g);
void menuDeleteRoad(Graph *g);
void menuResetMap(Graph *g);
void menuFindRoute(Graph *g, int mode);
void menuCompareRoutes(Graph *g);
void menuAlternativeRoutes(Graph *g);
void menuMultiStopAuto(Graph *g);

int main(void) {
    Graph g;
    initGraph(&g);
    LoadStatus loadStatus = loadMapFromFile(&g);

    printf("=====================================================\n");
    printf("             ROUTE PLANNER - MAIN MENU\n");
    printf("=====================================================\n");

    if (loadStatus == LOAD_NOT_FOUND) {
        printf("[WARNING] Could not load %s.\n", DATA_FILE);
        printf("[INFO] Starting with an empty map.\n");
        printf("[INFO] Add locations/roads or place %s in the program directory.\n", DATA_FILE);
    } else if (loadStatus == LOAD_INVALID) {
        printf("[INFO] Starting with an empty map. Your file on disk was NOT changed --\n");
        printf("       fix it by hand, or delete it and rebuild your map from the menu.\n");
    } else if (g.numLocations > 0) {
        printf("[OK] Loaded %d saved location(s) from \"%s\".\n", g.numLocations, DATA_FILE);
    } else {
        printf("[INFO] \"%s\" was loaded but contains no locations yet.\n", DATA_FILE);
    }

    int choice, running = 1;
    while (running) {
        printf("\n----------------------------------------------------\n");
        printf(" 1. Find SHORTEST Route (by Distance)\n");
        printf(" 2. Find FASTEST Route (by Time)\n");
        printf(" 3. Compare Distance vs Time Routes\n");
        printf(" 4. Find Alternative Routes\n");
        printf(" 5. Plan a Multi-Stop Trip (best order picked for you)\n");
        printf(" 6. View All Locations\n");
        printf(" 7. View All Roads\n");
        printf(" 8. Add a New Location\n");
        printf(" 9. Add a New Road\n");
        printf("10. Delete a Location\n");
        printf("11. Delete a Road\n");
        printf("12. Reset Entire Map (delete everything)\n");
        printf(" 0. Exit\n");
        printf("----------------------------------------------------\n");

        choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1: menuFindRoute(&g, MODE_DISTANCE); break;
            case 2: menuFindRoute(&g, MODE_TIME); break;
            case 3: menuCompareRoutes(&g); break;
            case 4: menuAlternativeRoutes(&g); break;
            case 5: menuMultiStopAuto(&g); break;
            case 6: displayAllLocations(&g); break;
            case 7: displayAllRoads(&g); break;
            case 8: menuAddLocation(&g); break;
            case 9: menuAddRoad(&g); break;
            case 10: menuDeleteLocation(&g); break;
            case 11: menuDeleteRoad(&g); break;
            case 12: menuResetMap(&g); break;
            case 0:
                printf("\nThank you for using Route Planner. Goodbye!\n");
                running = 0;
                break;
            default:
                printf("\n[ERROR] Invalid choice. Please enter a number from the menu.\n");
        }
        if (running && choice != 0) pauseScreen();
    }
    return 0;
}

void initGraph(Graph *g) {
    g->numLocations = 0;
    for (int i = 0; i < MAX_LOCATIONS; i++) {
        for (int j = 0; j < MAX_LOCATIONS; j++) {
            g->distance[i][j] = INF;
            g->time[i][j] = INF;
        }
        g->distance[i][i] = 0;
        g->time[i][i] = 0;
    }
}

void readLine(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);
    if (fgets(buffer, size, stdin) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
    } else {
        buffer[0] = '\0';
    }
}

int readInt(const char *prompt) {
    char buffer[100];
    int value;
    while (1) {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) continue;
        if (sscanf(buffer, "%d", &value) == 1) return value;
        printf("[ERROR] Please enter a valid whole number.\n");
    }
}

int readChoiceInt(const char *prompt, int optionA, int optionB) {
    while (1) {
        int val = readInt(prompt);
        if (val == optionA || val == optionB) return val;
        printf("[ERROR] Please enter %d or %d.\n", optionA, optionB);
    }
}

int equalsIgnoreCase(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return (*a == '\0' && *b == '\0');
}

int containsIgnoreCase(const char *text, const char *sub) {
    char textLower[MAX_NAME_LEN], subLower[MAX_NAME_LEN];
    int i;
    for (i = 0; text[i] != '\0' && i < MAX_NAME_LEN - 1; i++)
        textLower[i] = (char)tolower((unsigned char)text[i]);
    textLower[i] = '\0';
    for (i = 0; sub[i] != '\0' && i < MAX_NAME_LEN - 1; i++)
        subLower[i] = (char)tolower((unsigned char)sub[i]);
    subLower[i] = '\0';
    return strstr(textLower, subLower) != NULL;
}

int findLocationIndex(Graph *g, const char *name) {
    for (int i = 0; i < g->numLocations; i++) {
        if (equalsIgnoreCase(g->names[i], name)) return i;
    }
    return -1;
}

int findMatches(Graph *g, const char *query, int matches[]) {
    int count = 0;
    if (strlen(query) == 0) return 0;
    for (int i = 0; i < g->numLocations; i++) {
        if (containsIgnoreCase(g->names[i], query)) matches[count++] = i;
    }
    return count;
}

int resolveLocationInteractive(Graph *g, const char *promptLabel) {
    char query[MAX_NAME_LEN], prompt[100];
    snprintf(prompt, sizeof(prompt), "%s : ", promptLabel);
    readLine(prompt, query, sizeof(query));

    int matches[MAX_LOCATIONS], count = findMatches(g, query, matches);
    if (count == 0) {
        printf("[ERROR] No location matches \"%s\".\n", query);
        return -1;
    }
    if (count == 1) return matches[0];

    printf("\nMultiple locations match \"%s\":\n", query);
    for (int i = 0; i < count; i++)
        printf(" %d. %s\n", i + 1, g->names[matches[i]]);
    
    int pick = readInt("Enter the number of the location you meant: ");
    if (pick < 1 || pick > count) {
        printf("[ERROR] Invalid selection.\n");
        return -1;
    }
    return matches[pick - 1];
}

void pauseScreen(void) {
    char buf[10];
    printf("\nPress Enter to continue...");
    fgets(buf, sizeof(buf), stdin);
}

void swapInt(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

int addLocation(Graph *g, const char *name, int quiet) {
    if (strlen(name) == 0) {
        if (!quiet) printf("[ERROR] Location name cannot be empty.\n");
        return -1;
    }
    if (findLocationIndex(g, name) != -1) {
        if (!quiet) printf("[ERROR] Location \"%s\" already exists.\n", name);
        return -1;
    }
    if (g->numLocations >= MAX_LOCATIONS) {
        if (!quiet) printf("[ERROR] Cannot add more locations (limit of %d reached).\n", MAX_LOCATIONS);
        return -1;
    }
    int idx = g->numLocations;
    strncpy(g->names[idx], name, MAX_NAME_LEN - 1);
    g->names[idx][MAX_NAME_LEN - 1] = '\0';
    g->numLocations++;
    return idx;
}

int addRoad(Graph *g, const char *from, const char *to, int dist, int time, int twoWay, int quiet) {
    int i = findLocationIndex(g, from);
    int j = findLocationIndex(g, to);
    if (i == -1 || j == -1 || i == j || dist <= 0 || time <= 0) {
        if (!quiet) {
            if (i == -1) printf("[ERROR] Location \"%s\" does not exist.\n", from);
            else if (j == -1) printf("[ERROR] Location \"%s\" does not exist.\n", to);
            else if (i == j) printf("[ERROR] Cannot connect a location to itself.\n");
            else printf("[ERROR] Distance and time must be positive numbers.\n");
        }
        return 0;
    }
    g->distance[i][j] = dist;
    g->time[i][j] = time;
    if (twoWay) {
        g->distance[j][i] = dist;
        g->time[j][i] = time;
    }
    return 1;
}

void deleteLocation(Graph *g, int idx) {
    int n = g->numLocations;
    for (int i = idx; i < n - 1; i++)
        strcpy(g->names[i], g->names[i + 1]);
    for (int i = idx; i < n - 1; i++) {
        for (int j = 0; j < n; j++) {
            g->distance[i][j] = g->distance[i + 1][j];
            g->time[i][j] = g->time[i + 1][j];
        }
    }
    for (int j = idx; j < n - 1; j++) {
        for (int i = 0; i < n; i++) {
            g->distance[i][j] = g->distance[i][j + 1];
            g->time[i][j] = g->time[i][j + 1];
        }
    }
    g->numLocations = n - 1;
}

void deleteRoad(Graph *g, int i, int j, int bothDirections) {
    g->distance[i][j] = INF;
    g->time[i][j] = INF;
    if (bothDirections) {
        g->distance[j][i] = INF;
        g->time[j][i] = INF;
    }
}

void saveMapToFile(Graph *g) {
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        printf("[WARNING] Could not save map to \"%s\". Your changes will be lost when you exit.\n", DATA_FILE);
        return;
    }
    fprintf(fp, "%d\n", g->numLocations);
    for (int i = 0; i < g->numLocations; i++)
        fprintf(fp, "%s\n", g->names[i]);
    int roadCount = 0;
    for (int i = 0; i < g->numLocations; i++)
        for (int j = 0; j < g->numLocations; j++)
            if (i != j && g->distance[i][j] != INF) roadCount++;
    fprintf(fp, "%d\n", roadCount);
    for (int i = 0; i < g->numLocations; i++)
        for (int j = 0; j < g->numLocations; j++)
            if (i != j && g->distance[i][j] != INF)
                fprintf(fp, "%s|%s|%d|%d\n", g->names[i], g->names[j], 
                        g->distance[i][j], g->time[i][j]);
    fclose(fp);
}

static int parsePositiveInt(const char *s, int *outVal) {
    if (s == NULL || s[0] == '\0') return 0;
    for (int i = 0; s[i] != '\0'; i++) {
        if (!isdigit((unsigned char)s[i])) return 0;
    }
    int val = atoi(s);
    if (val <= 0) return 0;
    *outVal = val;
    return 1;
}

static int parsePositiveIntOrZero(const char *s, int *outVal) {
    if (s == NULL || s[0] == '\0') return 0;
    for (int i = 0; s[i] != '\0'; i++) {
        if (!isdigit((unsigned char)s[i])) return 0;
    }
    *outVal = atoi(s);
    return 1;
}

LoadStatus loadMapFromFile(Graph *g) {
    FILE *fp = fopen(DATA_FILE, "r");
    if (fp == NULL) return LOAD_NOT_FOUND;

    char line[300];
    int lineNumber = 0;
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        printf("[ERROR] \"%s\" is empty.\n", DATA_FILE);
        return LOAD_INVALID;
    }
    lineNumber++;
    line[strcspn(line, "\n")] = '\0';
    int locCount;
    if (!parsePositiveIntOrZero(line, &locCount) || locCount < 0 || locCount > MAX_LOCATIONS) {
        fclose(fp);
        printf("[ERROR] Invalid number of locations in map file (line %d).\n", lineNumber);
        return LOAD_INVALID;
    }
    for (int i = 0; i < locCount; i++) {
        if (fgets(line, sizeof(line), fp) == NULL) break;
        lineNumber++;
        line[strcspn(line, "\n")] = '\0';
        addLocation(g, line, 1);
    }
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return LOAD_OK;
    }
    lineNumber++;
    line[strcspn(line, "\n")] = '\0';
    int roadCount;
    if (!parsePositiveIntOrZero(line, &roadCount) || roadCount < 0) {
        fclose(fp);
        return LOAD_OK;
    }
    for (int i = 0; i < roadCount; i++) {
        if (fgets(line, sizeof(line), fp) == NULL) break;
        lineNumber++;
        line[strcspn(line, "\n")] = '\0';
        char from[MAX_NAME_LEN] = "", to[MAX_NAME_LEN] = "";
        int dist = 0, time = 0, ok = 1;
        char *token = strtok(line, "|");
        if (token) { strncpy(from, token, MAX_NAME_LEN - 1); from[MAX_NAME_LEN - 1] = '\0'; } else ok = 0;
        token = ok ? strtok(NULL, "|") : NULL;
        if (token) { strncpy(to, token, MAX_NAME_LEN - 1); to[MAX_NAME_LEN - 1] = '\0'; } else ok = 0;
        token = ok ? strtok(NULL, "|") : NULL;
        if (!token || !parsePositiveInt(token, &dist)) ok = 0;
        token = ok ? strtok(NULL, "|") : NULL;
        if (!token || !parsePositiveInt(token, &time)) ok = 0;
        if (ok && findLocationIndex(g, from) != -1 && findLocationIndex(g, to) != -1)
            addRoad(g, from, to, dist, time, 0, 1);
    }
    fclose(fp);
    return LOAD_OK;
}

void dijkstra(Graph *g, int source, int mode, int dist[], int prev[]) {
    int visited[MAX_LOCATIONS] = {0}, n = g->numLocations;
    int (*weight)[MAX_LOCATIONS] = (mode == MODE_DISTANCE) ? g->distance : g->time;
    for (int i = 0; i < n; i++) { dist[i] = INF; prev[i] = -1; }
    dist[source] = 0;
    for (int count = 0; count < n - 1; count++) {
        int u = -1, minDist = INF;
        for (int v = 0; v < n; v++) {
            if (!visited[v] && dist[v] < minDist) {
                minDist = dist[v];
                u = v;
            }
        }
        if (u == -1) break;
        visited[u] = 1;
        for (int v = 0; v < n; v++) {
            if (!visited[v] && weight[u][v] != INF && dist[u] != INF) {
                int newDist = dist[u] + weight[u][v];
                if (newDist < dist[v]) { dist[v] = newDist; prev[v] = u; }
            }
        }
    }
}

void buildPathArray(int prev[], int dest, int path[], int *pathLen) {
    int temp[MAX_LOCATIONS], len = 0, node = dest;
    while (node != -1) { temp[len++] = node; node = prev[node]; }
    for (int i = 0; i < len; i++) path[i] = temp[len - 1 - i];
    *pathLen = len;
}

void showRouteByIndex(Graph *g, int src, int dst, int mode) {
    if (src == dst) {
        printf("[NOTE] Starting location and destination are the same place.\n");
        return;
    }
    int dist[MAX_LOCATIONS], prev[MAX_LOCATIONS];
    dijkstra(g, src, mode, dist, prev);
    if (dist[dst] == INF) {
        printf("\n[NO ROUTE FOUND] There is no path connecting \"%s\" to \"%s\".\n",
               g->names[src], g->names[dst]);
        printf("(These two locations are in disconnected parts of the map.)\n");
        return;
    }
    int path[MAX_LOCATIONS], pathLen;
    buildPathArray(prev, dst, path, &pathLen);
    int (*weight)[MAX_LOCATIONS] = (mode == MODE_DISTANCE) ? g->distance : g->time;
    const char *unit = (mode == MODE_DISTANCE) ? "km" : "min";
    printf("\n=====================================================\n");
    printf(" %s ROUTE: %s  ->  %s\n",
           (mode == MODE_DISTANCE) ? "SHORTEST" : "FASTEST", g->names[src], g->names[dst]);
    printf("=====================================================\n");
    int running = 0;
    for (int i = 0; i < pathLen - 1; i++) {
        int a = path[i], b = path[i + 1];
        running += weight[a][b];
        printf(" %2d. %-25s -> %-25s  (%d %s, total so far: %d %s)\n",
               i + 1, g->names[a], g->names[b], weight[a][b], unit, running, unit);
    }
    printf("-----------------------------------------------------\n");
    printf(" TOTAL %s: %d %s over %d stop(s)\n",
           (mode == MODE_DISTANCE) ? "DISTANCE" : "TIME", dist[dst], unit, pathLen - 1);
    printf("=====================================================\n");
}

void dfsAllPaths(Graph *g, int (*weight)[MAX_LOCATIONS], int u, int dst,
                 int visited[], int path[], int depth, int currentWeight,
                 PathResult results[], int *resultCount) {
    if (*resultCount >= MAX_PATHS_STORE) return;
    visited[u] = 1;
    path[depth] = u;
    if (u == dst) {
        PathResult *r = &results[*resultCount];
        for (int i = 0; i <= depth; i++) r->path[i] = path[i];
        r->length = depth + 1;
        r->weight = currentWeight;
        (*resultCount)++;
    } else {
        for (int v = 0; v < g->numLocations; v++) {
            if (!visited[v] && weight[u][v] != INF) {
                dfsAllPaths(g, weight, v, dst, visited, path, depth + 1,
                           currentWeight + weight[u][v], results, resultCount);
            }
        }
    }
    visited[u] = 0;
}

void sortPathResults(PathResult results[], int count) {
    for (int i = 1; i < count; i++) {
        PathResult key = results[i];
        int j = i - 1;
        while (j >= 0 && results[j].weight > key.weight) {
            results[j + 1] = results[j];
            j--;
        }
        results[j + 1] = key;
    }
}

void permuteAndEvaluate(int order[], int k, int n, int keyNodes[],
                        int keyDist[MAX_KEY_NODES][MAX_LOCATIONS],
                        int *bestTotal, int bestOrder[], int *found,
                        int *unreachableCount) {
    if (k == n) {
        int total = 0, prevKey = 0, reachable = 1;
        for (int i = 0; i < n; i++) {
            int nextKey = order[i];
            int cost = keyDist[prevKey][keyNodes[nextKey]];
            if (cost >= INF) { reachable = 0; break; }
            total += cost;
            prevKey = nextKey;
        }
        if (reachable) {
            int cost = keyDist[prevKey][keyNodes[n + 1]];
            if (cost >= INF) {
                reachable = 0;
            } else {
                total += cost;
                if (*bestTotal == -1 || total < *bestTotal) {
                    *bestTotal = total;
                    for (int i = 0; i < n; i++) bestOrder[i] = order[i];
                    *found = 1;
                }
            }
        }
        if (!reachable) (*unreachableCount)++;
        return;
    }
    for (int i = k; i < n; i++) {
        swapInt(&order[k], &order[i]);
        permuteAndEvaluate(order, k + 1, n, keyNodes, keyDist, bestTotal, bestOrder, found, unreachableCount);
        swapInt(&order[k], &order[i]);
    }
}

void displayAllLocations(Graph *g) {
    if (g->numLocations == 0) {
        printf("\n[INFO] No locations yet. Add one from the menu.\n");
        return;
    }
    printf("\n----- ALL LOCATIONS (%d) -----\n", g->numLocations);
    for (int i = 0; i < g->numLocations; i++)
        printf(" %2d. %s\n", i + 1, g->names[i]);
}

void displayAllRoads(Graph *g) {
    if (g->numLocations == 0) {
        printf("\n[INFO] No locations yet. Add one from the menu.\n");
        return;
    }
    printf("\n----- ALL ROADS -----\n");
    int found = 0;
    for (int i = 0; i < g->numLocations; i++) {
        for (int j = 0; j < g->numLocations; j++) {
            if (i != j && g->distance[i][j] != INF) {
                int twoWay = (g->distance[j][i] == g->distance[i][j] && g->time[j][i] == g->time[i][j]);
                if (twoWay && i > j) continue;
                printf(" %-22s %s %-22s  %4d km, %4d min\n",
                       g->names[i], twoWay ? "<->" : "-->", g->names[j],
                       g->distance[i][j], g->time[i][j]);
                found = 1;
            }
        }
    }
    if (!found) printf(" (no roads added yet)\n");
}

void menuAddLocation(Graph *g) {
    char name[MAX_NAME_LEN];
    readLine("\nEnter new location name: ", name, sizeof(name));
    if (addLocation(g, name, 0) != -1) {
        printf("[OK] \"%s\" added.\n", name);
        saveMapToFile(g);
    }
}

void menuAddRoad(Graph *g) {
    if (g->numLocations < 2) {
        printf("\n[ERROR] You need at least 2 locations before adding a road.\n");
        return;
    }
    int i = resolveLocationInteractive(g, "\nFrom location");
    if (i == -1) return;
    int j = resolveLocationInteractive(g, "To location");
    if (j == -1) return;
    if (i == j) {
        printf("[ERROR] Cannot connect a location to itself.\n");
        return;
    }
    if (g->distance[i][j] != INF) {
        printf("\n[WARNING] A road already exists between these locations.\n");
        printf(" Current: %s -> %s   (%d km, %d min)\n",
               g->names[i], g->names[j], g->distance[i][j], g->time[i][j]);
        printf(" 1. Update existing road\n");
        printf(" 0. Cancel\n");
        int decision = readChoiceInt("Enter your choice: ", 0, 1);
        if (decision == 0) {
            printf("Cancelled. Existing road left unchanged.\n");
            return;
        }
    }
    int dist = readInt("Distance in km: ");
    int time = readInt("Time in minutes: ");
    int twoWay = readChoiceInt("Is this a two-way road? (1 = Yes, 0 = One-way only): ", 0, 1);
    if (addRoad(g, g->names[i], g->names[j], dist, time, twoWay, 0)) {
        printf("[OK] Road added: %s %s %s (%d km, %d min)\n", g->names[i], twoWay ? "<->" : "->", g->names[j], dist, time);
        saveMapToFile(g);
    }
}

void menuDeleteLocation(Graph *g) {
    if (g->numLocations == 0) {
        printf("\n[ERROR] No locations to delete.\n");
        return;
    }
    int idx = resolveLocationInteractive(g, "\nLocation to delete");
    if (idx == -1) return;
    char confirm[10], prompt[150];
    snprintf(prompt, sizeof(prompt), "Delete \"%s\" and every road connected to it? (yes/no): ", g->names[idx]);
    readLine(prompt, confirm, sizeof(confirm));
    if (!equalsIgnoreCase(confirm, "yes")) {
        printf("Cancelled.\n");
        return;
    }
    printf("[OK] \"%s\" deleted.\n", g->names[idx]);
    deleteLocation(g, idx);
    saveMapToFile(g);
}

void menuDeleteRoad(Graph *g) {
    if (g->numLocations < 2) {
        printf("\n[ERROR] Not enough locations.\n");
        return;
    }
    int i = resolveLocationInteractive(g, "\nFrom location");
    if (i == -1) return;
    int j = resolveLocationInteractive(g, "To location");
    if (j == -1) return;
    if (g->distance[i][j] == INF && g->distance[j][i] == INF) {
        printf("[ERROR] There is no road between \"%s\" and \"%s\".\n", g->names[i], g->names[j]);
        return;
    }
    int both = readChoiceInt("Remove both directions if this is a two-way road? (1 = Yes, 0 = Just this direction): ", 0, 1);
    deleteRoad(g, i, j, both);
    printf("[OK] Road removed between \"%s\" and \"%s\".\n", g->names[i], g->names[j]);
    saveMapToFile(g);
}

void menuResetMap(Graph *g) {
    printf("\n[WARNING] This will permanently delete ALL locations and roads.\n");
    char confirm[10];
    readLine("Type YES (all capitals) to confirm: ", confirm, sizeof(confirm));
    if (strcmp(confirm, "YES") != 0) {
        printf("Reset cancelled.\n");
        return;
    }
    initGraph(g);
    saveMapToFile(g);
    printf("[OK] Map has been reset. It is now empty.\n");
}

void menuFindRoute(Graph *g, int mode) {
    if (g->numLocations == 0) {
        printf("\n[ERROR] No locations yet. Add some from the menu first.\n");
        return;
    }
    int src = resolveLocationInteractive(g, "\nStarting location");
    if (src == -1) return;
    int dst = resolveLocationInteractive(g, "Destination");
    if (dst == -1) return;
    showRouteByIndex(g, src, dst, mode);
}

void menuCompareRoutes(Graph *g) {
    if (g->numLocations == 0) {
        printf("\n[ERROR] No locations yet. Add some from the menu first.\n");
        return;
    }
    int src = resolveLocationInteractive(g, "\nStarting location");
    if (src == -1) return;
    int dst = resolveLocationInteractive(g, "Destination");
    if (dst == -1) return;
    if (src == dst) {
        printf("[NOTE] Start and destination are the same place.\n");
        return;
    }
    int distArr[MAX_LOCATIONS], prevDist[MAX_LOCATIONS];
    int timeArr[MAX_LOCATIONS], prevTime[MAX_LOCATIONS];
    dijkstra(g, src, MODE_DISTANCE, distArr, prevDist);
    dijkstra(g, src, MODE_TIME, timeArr, prevTime);
    if (distArr[dst] == INF || timeArr[dst] == INF) {
        printf("\n[NO ROUTE FOUND] There is no path from \"%s\" to \"%s\".\n", g->names[src], g->names[dst]);
        return;
    }
    int pathD[MAX_LOCATIONS], lenD, pathT[MAX_LOCATIONS], lenT;
    buildPathArray(prevDist, dst, pathD, &lenD);
    buildPathArray(prevTime, dst, pathT, &lenT);
    int distRoute_timeTotal = 0;
    for (int i = 0; i < lenD - 1; i++) distRoute_timeTotal += g->time[pathD[i]][pathD[i + 1]];
    int timeRoute_distTotal = 0;
    for (int i = 0; i < lenT - 1; i++) timeRoute_distTotal += g->distance[pathT[i]][pathT[i + 1]];
    printf("\n=====================================================\n");
    printf(" ROUTE COMPARISON: %s -> %s\n", g->names[src], g->names[dst]);
    printf("=====================================================\n");
    printf(" [BY DISTANCE]  ");
    for (int i = 0; i < lenD; i++) { printf("%s", g->names[pathD[i]]); if (i != lenD - 1) printf(" -> "); }
    printf("\n");
    printf(" [BY TIME]      ");
    for (int i = 0; i < lenT; i++) { printf("%s", g->names[pathT[i]]); if (i != lenT - 1) printf(" -> "); }
    printf("\n");
    printf("-----------------------------------------------------\n");
    printf(" %-20s %-18s %-18s\n", "", "Distance-Optimal", "Time-Optimal");
    printf(" %-20s %-18d %-18d (km)\n", "Total Distance:", distArr[dst], timeRoute_distTotal);
    printf(" %-20s %-18d %-18d (min)\n", "Total Time:", distRoute_timeTotal, timeArr[dst]);
    printf(" %-20s %-18d %-18d (stops)\n", "Number of stops:", lenD - 1, lenT - 1);
    printf("=====================================================\n");
    if (distArr[dst] == timeRoute_distTotal && distRoute_timeTotal == timeArr[dst]) {
        printf(" Both routes are actually the same road.\n");
    } else {
        printf(" Tip: the distance-optimal route is shortest in km,\n");
        printf("      the time-optimal route is fastest in minutes --\n");
        printf("      they are not always the same road!\n");
    }
}

void menuAlternativeRoutes(Graph *g) {
    if (g->numLocations == 0) {
        printf("\n[ERROR] No locations yet. Add some from the menu first.\n");
        return;
    }
    int src = resolveLocationInteractive(g, "\nStarting location");
    if (src == -1) return;
    int dst = resolveLocationInteractive(g, "Destination");
    if (dst == -1) return;
    if (src == dst) {
        printf("[NOTE] Start and destination are the same place.\n");
        return;
    }
    int modeChoice = readChoiceInt("\nRank routes by 1) Distance  or 2) Time? : ", 1, 2);
    int mode = (modeChoice == 2) ? MODE_TIME : MODE_DISTANCE;
    const char *unit = (mode == MODE_DISTANCE) ? "km" : "min";
    int (*weight)[MAX_LOCATIONS] = (mode == MODE_DISTANCE) ? g->distance : g->time;
    static PathResult results[MAX_PATHS_STORE];
    int resultCount = 0, visited[MAX_LOCATIONS] = {0}, path[MAX_LOCATIONS];
    dfsAllPaths(g, weight, src, dst, visited, path, 0, 0, results, &resultCount);
    if (resultCount == 0) {
        printf("\n[NO ROUTE FOUND] There is no path from \"%s\" to \"%s\".\n", g->names[src], g->names[dst]);
        return;
    }
    sortPathResults(results, resultCount);
    int show = (resultCount < MAX_ALT_ROUTES) ? resultCount : MAX_ALT_ROUTES;
    printf("\n=====================================================\n");
    printf(" ALTERNATIVE ROUTES: %s -> %s  (by %s)\n", g->names[src], g->names[dst],
           (mode == MODE_DISTANCE) ? "Distance" : "Time");
    printf("=====================================================\n");
    for (int r = 0; r < show; r++) {
        printf(" Route %d%s: ", r + 1, (r == 0) ? " (BEST)" : "");
        for (int i = 0; i < results[r].length; i++) {
            printf("%s", g->names[results[r].path[i]]);
            if (i != results[r].length - 1) printf(" -> ");
        }
        printf("   [%d %s]\n", results[r].weight, unit);
    }
    printf("=====================================================\n");
    printf("(%d total possible route(s) found; showing the best %d.)\n", resultCount, show);
}

void menuMultiStopAuto(Graph *g) {
    if (g->numLocations < 2) {
        printf("\n[ERROR] Need at least 2 locations for a trip.\n");
        return;
    }
    int modeChoice = readChoiceInt("\nOptimize the trip by 1) Distance  or 2) Time? : ", 1, 2);
    int mode = (modeChoice == 2) ? MODE_TIME : MODE_DISTANCE;
    const char *unit = (mode == MODE_DISTANCE) ? "km" : "min";
    int start = resolveLocationInteractive(g, "\nStart location");
    if (start == -1) return;
    int end = resolveLocationInteractive(g, "End location");
    if (end == -1) return;
    int waypointCount = readInt("How many places to visit in between (0-7)? ");
    if (waypointCount < 0 || waypointCount > MAX_WAYPOINTS) {
        printf("[ERROR] Please enter a number between 0 and %d.\n", MAX_WAYPOINTS);
        return;
    }
    int keyNodes[MAX_KEY_NODES];
    keyNodes[0] = start;
    for (int i = 0; i < waypointCount; i++) {
        char label[40];
        while (1) {
            snprintf(label, sizeof(label), "Place to visit #%d", i + 1);
            int idx = resolveLocationInteractive(g, label);
            if (idx == -1) return;
            if (idx == start) {
                printf("[ERROR] This location is already the starting location. Choose a different place.\n");
                continue;
            }
            if (idx == end) {
                printf("[ERROR] This location is already the destination. Choose a different place.\n");
                continue;
            }
            int duplicate = 0;
            for (int j = 1; j <= i; j++) {
                if (keyNodes[j] == idx) { duplicate = 1; break; }
            }
            if (duplicate) {
                printf("[ERROR] This location has already been selected. Choose a different place.\n");
                continue;
            }
            keyNodes[i + 1] = idx;
            break;
        }
    }
    keyNodes[waypointCount + 1] = end;
    int totalKeyNodes = waypointCount + 2;
    static int keyDist[MAX_KEY_NODES][MAX_LOCATIONS];
    static int keyPrev[MAX_KEY_NODES][MAX_LOCATIONS];
    for (int k = 0; k < totalKeyNodes; k++)
        dijkstra(g, keyNodes[k], mode, keyDist[k], keyPrev[k]);
    int order[MAX_WAYPOINTS];
    for (int i = 0; i < waypointCount; i++) order[i] = i + 1;
    int bestOrder[MAX_WAYPOINTS], bestTotal = -1, found = 0, unreachableCount = 0;
    int totalOrders = 1;
    for (int i = 2; i <= waypointCount; i++) totalOrders *= i;
    permuteAndEvaluate(order, 0, waypointCount, keyNodes, keyDist, &bestTotal, bestOrder, &found, &unreachableCount);
    if (unreachableCount > 0)
        printf("\n[INFO] Some possible stop orders are unreachable (%d of %d order(s) skipped).\n", unreachableCount, totalOrders);
    if (!found) {
        printf("\n[ERROR] No route exists that visits all selected locations.\n");
        return;
    }
    int seq[MAX_KEY_NODES];
    seq[0] = 0;
    for (int i = 0; i < waypointCount; i++) seq[i + 1] = bestOrder[i];
    seq[waypointCount + 1] = waypointCount + 1;
    printf("\n=====================================================\n");
    printf(" BEST MULTI-STOP TRIP (optimized order, by %s)\n", (mode == MODE_DISTANCE) ? "Distance" : "Time");
    printf("=====================================================\n");
    printf(" %s", g->names[start]);
    for (int i = 1; i <= waypointCount + 1; i++)
        printf(" -> %s", g->names[keyNodes[seq[i]]]);
    printf("\n\n Total %s: %d %s\n", (mode == MODE_DISTANCE) ? "Distance" : "Time", bestTotal, unit);
    printf("=====================================================\n");
    printf("\n Full leg-by-leg route:\n");
    int grand = 0;
    for (int s = 0; s <= waypointCount; s++) {
        int fromKey = seq[s], toKey = seq[s + 1];
        int path[MAX_LOCATIONS], pathLen;
        buildPathArray(keyPrev[fromKey], keyNodes[toKey], path, &pathLen);
        printf(" Leg %d: ", s + 1);
        for (int i = 0; i < pathLen; i++) {
            printf("%s", g->names[path[i]]);
            if (i != pathLen - 1) printf(" -> ");
        }
        int legCost = keyDist[fromKey][keyNodes[toKey]];
        printf("   [%d %s]\n", legCost, unit);
        grand += legCost;
    }
    printf("-----------------------------------------------------\n");
    printf(" GRAND TOTAL: %d %s\n", grand, unit);
    printf("=====================================================\n");
}