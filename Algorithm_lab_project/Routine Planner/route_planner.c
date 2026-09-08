#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

/* ---------------------- CONSTANTS --------------------------- */
#define MAX_LOCATIONS 80       /* maximum number of places allowed    */
#define MAX_NAME_LEN  50       /* maximum length of a place name      */
#define INF 999999              /* "infinity" -> represents NO ROAD    */

#define MODE_DISTANCE 1         /* Dijkstra mode: minimize km           */
#define MODE_TIME     2         /* Dijkstra mode: minimize minutes      */

#define DATA_FILE "map_data.txt" /* where the map is auto-saved         */

#define MAX_ALT_ROUTES   3      /* how many alternative routes to show */
#define MAX_PATHS_STORE  300    /* safety cap on paths while searching */

#define MAX_WAYPOINTS    7      /* max "places to visit" in a multi-stop
                                    trip. Kept small because we try
                                    every possible order: 7! = 5040,
                                    which is still instant.            */
#define MAX_KEY_NODES   (MAX_WAYPOINTS + 2)  /* start + waypoints + end */

/* ---------------------- GRAPH STRUCTURE ---------------------- */
typedef struct {
    char names[MAX_LOCATIONS][MAX_NAME_LEN];     /* place names           */
    int  distance[MAX_LOCATIONS][MAX_LOCATIONS]; /* km  between i and j   */
    int  time[MAX_LOCATIONS][MAX_LOCATIONS];     /* min between i and j   */
    int  numLocations;                           /* how many places so far*/
} Graph;

/* Used while searching for alternative routes (backtracking) */
typedef struct {
    int path[MAX_LOCATIONS];
    int length;
    int weight;
} PathResult;

/* Result of trying to load the saved map, so main() can decide what
 * message to show -- and, importantly, whether it is safe to leave
 * the file alone (see loadMapFromFile for details).                  */
typedef enum {
    LOAD_OK,         /* map_data.txt existed and was read (maybe with minor warnings) */
    LOAD_NOT_FOUND,  /* map_data.txt does not exist in this folder                    */
    LOAD_INVALID     /* map_data.txt exists but its header is corrupted/unreadable    */
} LoadStatus;

/* ==================== FUNCTION PROTOTYPES ==================== */
void  initGraph(Graph *g);
void  readLine(const char *prompt, char *buffer, int size);
int   readInt(const char *prompt);
int   readChoiceInt(const char *prompt, int optionA, int optionB);
int   equalsIgnoreCase(const char *a, const char *b);
int   containsIgnoreCase(const char *text, const char *sub);
int   findLocationIndex(Graph *g, const char *name);
int   findMatches(Graph *g, const char *query, int matches[]);
int   resolveLocationInteractive(Graph *g, const char *promptLabel);
void  pauseScreen(void);
void  swapInt(int *a, int *b);

int   addLocation(Graph *g, const char *name, int quiet);
int   addRoad(Graph *g, const char *from, const char *to, int dist, int time, int twoWay, int quiet);
void  deleteLocation(Graph *g, int idx);
void  deleteRoad(Graph *g, int i, int j, int bothDirections);

void  saveMapToFile(Graph *g);
LoadStatus loadMapFromFile(Graph *g);

void  dijkstra(Graph *g, int source, int mode, int dist[], int prev[]);
void  buildPathArray(int prev[], int dest, int path[], int *pathLen);
void  showRouteByIndex(Graph *g, int src, int dst, int mode);

void  dfsAllPaths(Graph *g, int (*weight)[MAX_LOCATIONS], int u, int dst,
                   int visited[], int path[], int depth, int currentWeight,
                   PathResult results[], int *resultCount);
void  sortPathResults(PathResult results[], int count);

void  permuteAndEvaluate(int order[], int k, int n, int keyNodes[],
                          int keyDist[MAX_KEY_NODES][MAX_LOCATIONS],
                          int *bestTotal, int bestOrder[], int *found,
                          int *unreachableCount);

void  displayAllLocations(Graph *g);
void  displayAllRoads(Graph *g);

void  menuAddLocation(Graph *g);
void  menuAddRoad(Graph *g);
void  menuDeleteLocation(Graph *g);
void  menuDeleteRoad(Graph *g);
void  menuResetMap(Graph *g);
void  menuFindRoute(Graph *g, int mode);
void  menuCompareRoutes(Graph *g);
void  menuAlternativeRoutes(Graph *g);
void  menuMultiStopAuto(Graph *g);

/* ============================ MAIN ============================ */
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

    int choice;
    int running = 1;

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
            case 1:  
                menuFindRoute(&g, MODE_DISTANCE);
                break;
            case 2:
                menuFindRoute(&g, MODE_TIME);
                break;
            case 3:
                menuCompareRoutes(&g);
                break;
            case 4:
                menuAlternativeRoutes(&g);
                break;
            case 5:
                menuMultiStopAuto(&g);
                break;
            case 6:
                displayAllLocations(&g);
                break;
            case 7:
                displayAllRoads(&g);
                break;
            case 8:
                menuAddLocation(&g);
                break;
            case 9:
                menuAddRoad(&g);
                break;
            case 10:    
                menuDeleteLocation(&g);
                break;
            case 11:
                menuDeleteRoad(&g);
                break;
            case 12:
                menuResetMap(&g);
                break;
            case 0:
                printf("\nThank you for using Route Planner. Goodbye!\n");
                running = 0;
                break;
            default:
                printf("\n[ERROR] Invalid choice. Please enter a number from the menu.\n");
        }
        if (running && choice != 0) {
            pauseScreen();
        }
    }

    return 0;
}

/* ==================== BASIC / HELPER FUNCTIONS ==================== */

/* Initialize graph: zero locations, and every road distance/time = INF
 * (INF means "no direct road exists between these two places yet")   */
void initGraph(Graph *g) {
    g->numLocations = 0;
    for (int i = 0; i < MAX_LOCATIONS; i++) {
        for (int j = 0; j < MAX_LOCATIONS; j++) {
            g->distance[i][j] = INF;
            g->time[i][j]     = INF;
        }
        g->distance[i][i] = 0;  /* distance from a place to itself is 0 */
        g->time[i][i]     = 0;
    }
}

/* Safely read a line of text (place name etc.) using fgets, and
 * remove the trailing newline character.                            */
void readLine(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);
    if (fgets(buffer, size, stdin) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';   /* strip the newline */
    } else {
        buffer[0] = '\0';
    }
}

/* Safely read an integer. Keeps asking until the user types a valid
 * whole number.                                                     */
int readInt(const char *prompt) {
    char buffer[100];
    int value;
    while (1) {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) continue;
        if (sscanf(buffer, "%d", &value) == 1) {
            return value;
        }
        printf("[ERROR] Please enter a valid whole number.\n");
    }
}

/* Ask a question that only accepts one of two specific whole numbers
 * (e.g. 0 or 1). Keeps re-asking until the user gives one of them.
 * Used for every "yes/no" or "pick option A or B" style question so
 * we never silently accept garbage input like 5 or -1.               */
int readChoiceInt(const char *prompt, int optionA, int optionB) {
    while (1) {
        int val = readInt(prompt);
        if (val == optionA || val == optionB) {
            return val;
        }
        printf("[ERROR] Please enter %d or %d.\n", optionA, optionB);
    }
}

/* Case-insensitive EXACT comparison (written manually so we don't
 * depend on non-standard functions like strcasecmp()).               */
int equalsIgnoreCase(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++; b++;
    }
    return (*a == '\0' && *b == '\0');
}

/* Case-insensitive SUBSTRING check: is "sub" found anywhere inside
 * "text"? Used for partial name search (e.g. "gul" matches "Gulshan").
 * We make lowercase copies and then use the standard strstr().       */
int containsIgnoreCase(const char *text, const char *sub) {
    char textLower[MAX_NAME_LEN], subLower[MAX_NAME_LEN];
    int i;
    for (i = 0; text[i] != '\0' && i < MAX_NAME_LEN - 1; i++) {
        textLower[i] = (char)tolower((unsigned char)text[i]);
    }
    textLower[i] = '\0';
    for (i = 0; sub[i] != '\0' && i < MAX_NAME_LEN - 1; i++) {
        subLower[i] = (char)tolower((unsigned char)sub[i]);
    }
    subLower[i] = '\0';
    return strstr(textLower, subLower) != NULL;
}

/* Find the index of a location by EXACT name. Returns -1 if not found. */
int findLocationIndex(Graph *g, const char *name) {
    for (int i = 0; i < g->numLocations; i++) {
        if (equalsIgnoreCase(g->names[i], name)) {
            return i;
        }
    }
    return -1;
}

/* Find every location whose name CONTAINS the query text (partial,
 * case-insensitive search). Fills matches[] with the indices found
 * and returns how many were found.                                  */
int findMatches(Graph *g, const char *query, int matches[]) {
    int count = 0;
    if (strlen(query) == 0) return 0;
    for (int i = 0; i < g->numLocations; i++) {
        if (containsIgnoreCase(g->names[i], query)) {
            matches[count++] = i;
        }
    }
    return count;
}

/* Ask the user for a location name (full or partial). If more than
 * one place matches what they typed, show a numbered list and let
 * them pick. Returns the chosen index, or -1 on error/cancel.        */
int resolveLocationInteractive(Graph *g, const char *promptLabel) {
    char query[MAX_NAME_LEN];
    char prompt[100];
    snprintf(prompt, sizeof(prompt), "%s : ", promptLabel);
    readLine(prompt, query, sizeof(query));

    int matches[MAX_LOCATIONS];
    int count = findMatches(g, query, matches);

    if (count == 0) {
        printf("[ERROR] No location matches \"%s\".\n", query);
        return -1;
    }
    if (count == 1) {
        return matches[0];
    }

    printf("\nMultiple locations match \"%s\":\n", query);
    for (int i = 0; i < count; i++) {
        printf(" %d. %s\n", i + 1, g->names[matches[i]]);
    }
    int pick = readInt("Enter the number of the location you meant: ");
    if (pick < 1 || pick > count) {
        printf("[ERROR] Invalid selection.\n");
        return -1;
    }
    return matches[pick - 1];
}

/* Stops the screen from scrolling past before you can read it. */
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

/* ==================== GRAPH BUILDING / EDITING ==================== */

/* Add a new location. Returns the new index, or -1 on error.
 * If quiet = 1, error messages are suppressed (used while loading
 * the saved map file, where we don't want to spam the screen).      */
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

/* Add a road between two EXISTING locations, given by name.
 * dist = road length in km, time = travel time in minutes.
 * twoWay = 1 if usable both ways, 0 if one-way (from -> to only). */
int addRoad(Graph *g, const char *from, const char *to, int dist, int time, int twoWay, int quiet) {
    int i = findLocationIndex(g, from);
    int j = findLocationIndex(g, to);

    if (i == -1) {
        if (!quiet) printf("[ERROR] Location \"%s\" does not exist.\n", from);
        return 0;
    }
    if (j == -1) {
        if (!quiet) printf("[ERROR] Location \"%s\" does not exist.\n", to);
        return 0;
    }
    if (i == j) {
        if (!quiet) printf("[ERROR] Cannot connect a location to itself.\n");
        return 0;
    }
    if (dist <= 0 || time <= 0) {
        if (!quiet) printf("[ERROR] Distance and time must be positive numbers.\n");
        return 0;
    }

    g->distance[i][j] = dist;
    g->time[i][j]     = time;

    if (twoWay) {
        g->distance[j][i] = dist;
        g->time[j][i]     = time;
    }
    return 1;
}

/* Remove a location completely: its name, and its row/column in the
 * distance and time matrices, are removed and everything after it
 * shifts down/left by one to close the gap.                         */
void deleteLocation(Graph *g, int idx) {
    int n = g->numLocations;

    for (int i = idx; i < n - 1; i++) {
        strcpy(g->names[i], g->names[i + 1]);
    }
    /* shift rows up (deletes row "idx") */
    for (int i = idx; i < n - 1; i++) {
        for (int j = 0; j < n; j++) {
            g->distance[i][j] = g->distance[i + 1][j];
            g->time[i][j]     = g->time[i + 1][j];
        }
    }
    /* shift columns left (deletes column "idx") */
    for (int j = idx; j < n - 1; j++) {
        for (int i = 0; i < n; i++) {
            g->distance[i][j] = g->distance[i][j + 1];
            g->time[i][j]     = g->time[i][j + 1];
        }
    }
    g->numLocations = n - 1;
}

/* Remove the road between i and j (and j and i, if bothDirections). */
void deleteRoad(Graph *g, int i, int j, int bothDirections) {
    g->distance[i][j] = INF;
    g->time[i][j]     = INF;
    if (bothDirections) {
        g->distance[j][i] = INF;
        g->time[j][i]     = INF;
    }
}

/* ==================== SAVE / LOAD (auto persistence) ====================
 * File layout (plain text, easy to open and check by hand):
 *
 *   number_of_locations
 *   location_name_1
 *   location_name_2
 *   ...
 *   number_of_roads
 *   from|to|distance|time
 *   from|to|distance|time
 *   ...
 *
 * Every direction of every road is stored as its own line, so a
 * two-way road between A and B is just two lines: A|B|.. and B|A|..
 * This keeps loading simple (always one-way, twoWay = 0) while still
 * reproducing the exact map, including one-way roads.                */
void saveMapToFile(Graph *g) {
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        printf("[WARNING] Could not save map to \"%s\". Your changes will be lost when you exit.\n", DATA_FILE);
        return;
    }

    fprintf(fp, "%d\n", g->numLocations);
    for (int i = 0; i < g->numLocations; i++) {
        fprintf(fp, "%s\n", g->names[i]);
    }

    int roadCount = 0;
    for (int i = 0; i < g->numLocations; i++) {
        for (int j = 0; j < g->numLocations; j++) {
            if (i != j && g->distance[i][j] != INF) roadCount++;
        }
    }

    fprintf(fp, "%d\n", roadCount);
    for (int i = 0; i < g->numLocations; i++) {
        for (int j = 0; j < g->numLocations; j++) {
            if (i != j && g->distance[i][j] != INF) {
                fprintf(fp, "%s|%s|%d|%d\n", g->names[i], g->names[j], g->distance[i][j], g->time[i][j]);
            }
        }
    }

    fclose(fp);
}

/* Small helper: is this string a plain positive whole number, with
 * nothing else in it? Used to validate distance/time fields so a
 * broken road line (e.g. missing a value, or text instead of a
 * number) is skipped instead of silently becoming 0 or a huge
 * garbage number.                                                    */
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

/* Same idea, but 0 is also accepted (used for the "how many
 * locations/roads" count lines, since an empty map is valid).        */
static int parsePositiveIntOrZero(const char *s, int *outVal) {
    if (s == NULL || s[0] == '\0') return 0;
    for (int i = 0; s[i] != '\0'; i++) {
        if (!isdigit((unsigned char)s[i])) return 0;
    }
    *outVal = atoi(s);
    return 1;
}

/* Load the map that was previously auto-saved.*/
LoadStatus loadMapFromFile(Graph *g) {
    FILE *fp = fopen(DATA_FILE, "r");
    if (fp == NULL) {
        return LOAD_NOT_FOUND;
    }

    char line[300];
    int lineNumber = 0;

    /* ---- line 1: number of locations ---- */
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

    /* ---- next locCount lines: location names ---- */
    for (int i = 0; i < locCount; i++) {
        if (fgets(line, sizeof(line), fp) == NULL) {
            printf("[WARNING] \"%s\" ended early: expected %d location(s), only found %d.\n",
                   DATA_FILE, locCount, i);
            break;
        }
        lineNumber++;
        line[strcspn(line, "\n")] = '\0';
        if (addLocation(g, line, 1) == -1) {
            printf("[WARNING] Skipping invalid location entry at line %d.\n", lineNumber);
        }
    }

    /* ---- next line: number of roads (optional -- file may stop here) ---- */
    if (fgets(line, sizeof(line), fp) == NULL) {
        fclose(fp);
        return LOAD_OK; /* no road-count line; the locations we loaded are still valid */
    }
    lineNumber++;
    line[strcspn(line, "\n")] = '\0';

    int roadCount;
    if (!parsePositiveIntOrZero(line, &roadCount) || roadCount < 0) {
        printf("[ERROR] Invalid number of roads in map file (line %d). Skipping roads.\n", lineNumber);
        fclose(fp);
        return LOAD_OK; /* locations already loaded are kept; just no roads */
    }

    /* ---- next roadCount lines: from|to|distance|time ---- */
    for (int i = 0; i < roadCount; i++) {
        if (fgets(line, sizeof(line), fp) == NULL) {
            printf("[WARNING] \"%s\" ended early: expected %d road(s), only found %d.\n",
                   DATA_FILE, roadCount, i);
            break;
        }
        lineNumber++;
        line[strcspn(line, "\n")] = '\0';

        char from[MAX_NAME_LEN] = "", to[MAX_NAME_LEN] = "";
        int dist = 0, time = 0;
        int ok = 1;

        char *token = strtok(line, "|");
        if (token) { strncpy(from, token, MAX_NAME_LEN - 1); from[MAX_NAME_LEN - 1] = '\0'; }
        else ok = 0;

        token = ok ? strtok(NULL, "|") : NULL;
        if (token) { strncpy(to, token, MAX_NAME_LEN - 1); to[MAX_NAME_LEN - 1] = '\0'; }
        else ok = 0;

        token = ok ? strtok(NULL, "|") : NULL;
        if (!token || !parsePositiveInt(token, &dist)) ok = 0;

        token = ok ? strtok(NULL, "|") : NULL;
        if (!token || !parsePositiveInt(token, &time)) ok = 0;

        if (ok && (findLocationIndex(g, from) == -1 || findLocationIndex(g, to) == -1)) {
            ok = 0; /* the road refers to a location that was never loaded */
        }

        if (!ok || !addRoad(g, from, to, dist, time, 0, 1)) {
            printf("[WARNING] Skipping invalid road entry at line %d.\n", lineNumber);
        }
    }

    fclose(fp);
    return LOAD_OK;
}

/* ==================== DIJKSTRA'S ALGORITHM ====================
 * Standard array-based Dijkstra, O(V^2). This is the simple
 * textbook version (no priority queue / heap)
 * mode = MODE_DISTANCE -> minimizes total km
 * mode = MODE_TIME     -> minimizes total minutes
 * (Same algorithm, we just point "weight" at a different matrix.)
 * ================================================================*/
void dijkstra(Graph *g, int source, int mode, int dist[], int prev[]) {
    int visited[MAX_LOCATIONS] = {0};
    int n = g->numLocations;

    int (*weight)[MAX_LOCATIONS] = (mode == MODE_DISTANCE) ? g->distance : g->time;

    for (int i = 0; i < n; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }
    dist[source] = 0;

    for (int count = 0; count < n - 1; count++) {
        int u = -1;
        int minDist = INF;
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
                if (newDist < dist[v]) {
                    dist[v] = newDist;
                    prev[v] = u;
                }
            }
        }
    }
}

/* Reconstruct the path (list of location indices, source -> dest)
 * from Dijkstra's prev[] array.                                     */
void buildPathArray(int prev[], int dest, int path[], int *pathLen) {
    int temp[MAX_LOCATIONS];
    int len = 0;

    int node = dest;
    while (node != -1) {
        temp[len++] = node;
        node = prev[node];
    }

    for (int i = 0; i < len; i++) {
        path[i] = temp[len - 1 - i];
    }
    *pathLen = len;
}

/* Find and print the route between two locations (already resolved
 * to indices, so no name ambiguity here).                           */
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

/* ==================== ALTERNATIVE ROUTES (backtracking) ====================
 * Instead of only the single cheapest path, this explores EVERY
 * loop-free (simple) path from src to dst using DFS + backtracking,
 * then sorts what it found and shows the best few. This works well
 * for the kind of small, sparse road maps you build by hand in this
 * project. (For a huge, densely-connected graph this would explore
 * too many paths, so we stop early if MAX_PATHS_STORE is reached.)  */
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

    visited[u] = 0; /* backtrack: un-mark so other branches can use this node */
}

/* Simple insertion sort by total weight (ascending). Fine for the
 * small number of results we keep.                                  */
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

/* ==================== MULTI-STOP TRIP (small TSP) ====================
 * You give a start, an end, and a list of "places to visit" in NO
 * particular order. We try every possible order of those places
 * (brute force / permutations) and keep the cheapest total trip.
 * This is only practical because we cap the number of in-between
 * places at MAX_WAYPOINTS -- 7! = 5040 orders, instant to check.    */
/* INF (see the CONSTANTS section) means "no path exists" -- it is
 * never treated as a real, usable distance/time anywhere below.
 * A stop order that needs an unreachable leg is simply thrown away,
 * not compared against the real candidates, and unreachableCount is
 * increased so the caller can tell the user that some orders had to
 * be skipped.                                                        */
void permuteAndEvaluate(int order[], int k, int n, int keyNodes[],
                         int keyDist[MAX_KEY_NODES][MAX_LOCATIONS],
                         int *bestTotal, int bestOrder[], int *found,
                         int *unreachableCount) {
    if (k == n) {
        int total = 0;
        int prevKey = 0; /* 0 = the start node's position in keyNodes[] */
        int reachable = 1;

        for (int i = 0; i < n; i++) {
            int nextKey = order[i];
            int cost = keyDist[prevKey][keyNodes[nextKey]];
            if (cost >= INF) { reachable = 0; break; }
            total += cost;
            prevKey = nextKey;
        }

        if (reachable) {
            int cost = keyDist[prevKey][keyNodes[n + 1]]; /* n+1 = the end node's position */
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

        if (!reachable) {
            (*unreachableCount)++;
        }
        return;
    }

    for (int i = k; i < n; i++) {
        swapInt(&order[k], &order[i]);
        permuteAndEvaluate(order, k + 1, n, keyNodes, keyDist, bestTotal, bestOrder, found, unreachableCount);
        swapInt(&order[k], &order[i]); /* undo the swap (backtrack) */
    }
}

/* ==================== DISPLAY FUNCTIONS ==================== */

void displayAllLocations(Graph *g) {
    if (g->numLocations == 0) {
        printf("\n[INFO] No locations yet. Add one from the menu.\n");
        return;
    }
    printf("\n----- ALL LOCATIONS (%d) -----\n", g->numLocations);
    for (int i = 0; i < g->numLocations; i++) {
        printf(" %2d. %s\n", i + 1, g->names[i]);
    }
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
                if (twoWay && i > j) continue; /* already printed from the other side */
                printf(" %-22s %s %-22s  %4d km, %4d min\n",
                       g->names[i], twoWay ? "<->" : "-->", g->names[j],
                       g->distance[i][j], g->time[i][j]);
                found = 1;
            }
        }
    }
    if (!found) {
        printf(" (no roads added yet)\n");
    }
}

/* ==================== MENU HELPERS ==================== */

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

    /* If a road FROM i TO j already exists, don't silently overwrite it --
     * ask the user whether they really mean to update it.                */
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
        printf("[OK] Road added: %s %s %s (%d km, %d min)\n",g->names[i],twoWay ? "<->" : "->",g->names[j],dist,time);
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

    char confirm[10];
    char prompt[150];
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

    int pathD[MAX_LOCATIONS], lenD;
    int pathT[MAX_LOCATIONS], lenT;
    buildPathArray(prevDist, dst, pathD, &lenD);
    buildPathArray(prevTime, dst, pathT, &lenT);

    /* work out the "other" unit's total for each route too, so we can
     * see the full picture (e.g. the shortest-km route might actually
     * take longer in minutes than the fastest-time route).            */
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
    printf(" %-20s %-18d %-18d (km)\n",  "Total Distance:", distArr[dst], timeRoute_distTotal);
    printf(" %-20s %-18d %-18d (min)\n", "Total Time:",     distRoute_timeTotal, timeArr[dst]);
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

    static PathResult results[MAX_PATHS_STORE]; /* static: too big for the stack */
    int resultCount = 0;
    int visited[MAX_LOCATIONS] = {0};
    int path[MAX_LOCATIONS];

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

    /* keyNodes[0] = start, keyNodes[1..waypointCount] = places to visit,
     * keyNodes[waypointCount+1] = end.                                   */
    int keyNodes[MAX_KEY_NODES];
    keyNodes[0] = start;

for (int i = 0; i < waypointCount; i++) {
    char label[40];

    while (1) {
        snprintf(label, sizeof(label), "Place to visit #%d", i + 1);

        int idx = resolveLocationInteractive(g, label);
        if (idx == -1) return;

        int duplicate = 0;

        /* A waypoint cannot be the starting location. */
        if (idx == start) {
            printf("[ERROR] This location is already the starting location. "
                   "Choose a different place.\n");
            continue;
        }

        /* A waypoint cannot be the final destination. */
        if (idx == end) {
            printf("[ERROR] This location is already the destination. "
                   "Choose a different place.\n");
            continue;
        }

        /* Check whether this waypoint was already selected. */
        for (int j = 1; j <= i; j++) {
            if (keyNodes[j] == idx) {
                duplicate = 1;
                break;
            }
        }

        if (duplicate) {
            printf("[ERROR] This location has already been selected. "
                   "Choose a different place.\n");
            continue;
        }

        /* Valid and unique waypoint. */
        keyNodes[i + 1] = idx;
        break;
    }
}

keyNodes[waypointCount + 1] = end;
    int totalKeyNodes = waypointCount + 2;

    /* Step 1: run Dijkstra ONCE from every key node, so we know the
     * cheapest cost between any two key nodes without repeating work. */
    static int keyDist[MAX_KEY_NODES][MAX_LOCATIONS];
    static int keyPrev[MAX_KEY_NODES][MAX_LOCATIONS];
    for (int k = 0; k < totalKeyNodes; k++) {
        dijkstra(g, keyNodes[k], mode, keyDist[k], keyPrev[k]);
    }

    /* Step 2: try every order of the middle waypoints (brute force --
     * fine because we cap waypoints at MAX_WAYPOINTS).                 */
    int order[MAX_WAYPOINTS];
    for (int i = 0; i < waypointCount; i++) order[i] = i + 1; /* positions into keyNodes[] */

    int bestOrder[MAX_WAYPOINTS];
    int bestTotal = -1;
    int found = 0;
    int unreachableCount = 0;
    /* total possible stop orders = waypointCount! (0! = 1! = 1) */
    int totalOrders = 1;
    for (int i = 2; i <= waypointCount; i++) totalOrders *= i;

    permuteAndEvaluate(order, 0, waypointCount, keyNodes, keyDist, &bestTotal, bestOrder, &found, &unreachableCount);

    if (unreachableCount > 0) {
        printf("\n[INFO] Some possible stop orders are unreachable (%d of %d order(s) skipped).\n",
               unreachableCount, totalOrders);
    }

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
    for (int i = 1; i <= waypointCount + 1; i++) {
        printf(" -> %s", g->names[keyNodes[seq[i]]]);
    }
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