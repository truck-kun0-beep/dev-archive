# Smart Route Planner — Dhaka

A route-planning web app backed by a C++ Dijkstra engine. The browser is a
thin client: every distance/time calculation is performed by the C++
backend over the same graph model and algorithm as the original console
project. The frontend only renders what the backend returns.

```
Browser (HTML/CSS/JS)
      │  fetch() → JSON over HTTP
      ▼
C++ backend (route_planner.cpp)
      │  Dijkstra over an adjacency list
      ▼
map_data.txt
```

## File structure

```
route-planner/
├── index.html         Frontend markup
├── style.css           Frontend styling (dark "night traffic map" theme)
├── script.js            Frontend logic — talks to the API, renders the SVG map
├── route_planner.cpp   C++ backend: graph, Dijkstra, JSON API, HTTP server
├── map_data.txt         Location + road data (loaded/saved by the backend)
└── README.md
```

## 1. Compile the C++ backend

Requires a C++17 compiler and POSIX sockets (Linux or macOS). No external
libraries are needed — the HTTP server and JSON handling are written from
scratch in `route_planner.cpp` so there's nothing to install.

```bash
g++ -std=c++17 -O2 -pthread route_planner.cpp -o route_planner
```

## 2. Start the backend

Run it from inside the `route-planner/` folder (it looks for `map_data.txt`
next to the executable):

```bash
./route_planner
```

You should see:

```
[OK] Loaded 18 locations and 52 roads.
[OK] API listening on http://localhost:8080
```

Leave this running — it's your local API server.

## 3. Open the website

Just open `index.html` directly in your browser (double-click it, or
`open index.html` / `start index.html`). No build step, no Node.js.

If your browser blocks `fetch()` from a `file://` page, serve the folder
instead with any static file server, e.g.:

```bash
python3 -m http.server 8090
```

then visit `http://localhost:8090`. Either way, the page always talks to
the backend at `http://localhost:8080`.

## How it works, frontend → backend → Dijkstra

1. The page loads the whole graph once via `GET /api/graph` and draws it
   as an SVG network (nodes = locations, lines = roads).
2. When you pick a **From**/**To** and hit **Find route**, the browser
   sends `POST /api/route` with `{ from, to, mode }`.
3. The C++ backend looks up both locations, runs Dijkstra's algorithm
   from `from` (minimizing km or minutes depending on `mode`), and walks
   the `parent[]` array back into a path.
4. It replies with JSON (`distance`, `time`, `path`). The frontend never
   computes this itself — it draws whatever path the backend returns as
   a glowing line on the map and lists it as route steps.
5. **Multi-stop** works the same way, just one Dijkstra call per leg
   (Start → Stop 1 → Stop 2 → … → Destination), in the order you entered
   them — there's no route-order optimization (no TSP), matching the
   original project's simplified multi-stop behavior.
6. **Manage map** (add/remove locations and roads) calls small mutation
   endpoints on the backend, which edit the in-memory graph, rewrite
   `map_data.txt`, and the frontend reloads `/api/graph` to refresh the
   map.

## API summary

| Method | Path                     | Body / Query                                    | Purpose                        |
|--------|--------------------------|--------------------------------------------------|---------------------------------|
| GET    | `/api/health`            | —                                                | Liveness check                  |
| GET    | `/api/locations`         | —                                                | List all locations              |
| GET    | `/api/graph`             | —                                                | Full node/edge list for the map |
| GET    | `/api/search?q=...`      | —                                                | Autocomplete search              |
| POST   | `/api/route`             | `{from, to, mode}`                              | Shortest/fastest route          |
| POST   | `/api/multistop`         | `{stops:[...], mode}`                           | Multi-leg route                 |
| POST   | `/api/locations/add`     | `{name}`                                        | Add a location                  |
| POST   | `/api/locations/delete`  | `{name}`                                        | Delete a location + its roads   |
| POST   | `/api/roads/add`         | `{from, to, distance, time, twoWay}`            | Add a road                      |
| POST   | `/api/roads/delete`      | `{from, to, bothDirections}`                    | Delete a road                   |

`mode` is `"distance"` (shortest, km) or `"time"` (fastest, minutes).

## Limitations / things to know

- **The map is schematic, not GPS.** There are no real coordinates in
  the data, so the frontend lays out the known Dhaka locations by hand
  in roughly their real relative positions (north↔south, east↔west) and
  falls back to a circular layout for any location added later. It's a
  network diagram, like a metro map, not a literal street map.
- **Multi-stop visits stops in the order you enter them.** It does not
  search for the optimal order (no TSP/permutations) — same behavior as
  the original console project, just with a much better UI.
- **Single-process, in-memory graph.** The backend keeps the graph in
  memory and rewrites `map_data.txt` after every edit; it's built for
  one local user at a time, not concurrent production traffic.
- **The built-in HTTP server is intentionally minimal.** It's a small
  hand-rolled POSIX-socket server so the project has zero external
  dependencies — it handles the API's own JSON bodies fine, but it's
  not a general-purpose web server.
- **CORS is wide open (`*`)** since this is meant to run locally for a
  course project, not be deployed publicly.
- If port `8080` is already in use, change `PORT` near the top of
  `route_planner.cpp` and re-compile, or free up the port first.
