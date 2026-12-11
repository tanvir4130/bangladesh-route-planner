# Bangladesh Route Planner — C version

The same planner as the website (bangladesh-route-planner.vercel.app),
written as one easy C file: `route_planner.c`. Same data — 66 places,
250 connections (183 bus, 51 train, 9 launch, 7 flight) with distances,
times, fares, operators, class ladders and schedules. Synced with the
site on 11 Dec 2026 after the 16 new direct Dhaka bus routes and
5 fare updates went live (64 of 65 places now have a direct Dhaka
bus; only Bhola, an island, does not).

## Compile and run

Linux / macOS:

    gcc -std=c11 -Wall route_planner.c -o route_planner
    ./route_planner

Windows (MinGW / Dev-C++ / Code::Blocks): open `route_planner.c`,
compile and run — or in a terminal:

    gcc route_planner.c -o route_planner.exe
    route_planner.exe

No extra libraries — only stdio, stdlib, string, ctype, math.

## How to use

Main menu:

1. **Plan a trip** — choose From, Destination, Travel by
   (All vehicles / Bus / Train / Launch / Flight) and Passengers,
   then press Enter to Search. Results appear only after Search,
   like the site. All vehicles shows Direct Bus first, then
   Direct Train, then Cheapest; one vehicle shows only that
   vehicle's way. Fares multiply by passengers automatically.
2. **All routes explorer** — every route up to a maximum number
   of legs (1–4), filterable by vehicle, sorted cheapest or fastest.
3. **Place explorer** — all 66 places by division; pick one to see
   what it is famous for, its direct connections, and the cheapest
   way to reach it.
4. **Cheapest places from Dhaka** — give a budget in Tk (or press
   Enter for all) and see every place reachable within it, cheapest
   first, with fare, time and the way (e.g. Train + Bus).
5. **Fastest way** — like Plan a trip, but Dijkstra optimises time
   instead of fare (Dhaka → Cox's Bazar = 1h 12m flight).
6. **Compare two vehicles** — e.g. Bus vs Train for one trip:
   direct fare, cheapest fare, fastest time and legs side by side,
   plus each vehicle's cheapest route in detail.
7. **Direct bus fare list from Dhaka** — all 64 direct Dhaka bus
   fares in one table, sorted by fare, with operators.
8. **Search operator** — type part of a name (`Hanif`, `Golden`)
   and see every connection that operator runs.
9. **Fewest changes route (BFS)** — breadth-first search finds the
   route with the minimum number of legs (Dhaka → Bandarban = 1 leg,
   direct bus Tk 850), so you change vehicle as rarely as possible.
10. **Minimum network (MST)** — Prim's algorithm and/or Kruskal's
    algorithm find the cheapest network joining all 66 places:
    65 edges, total **Tk 9,936** by both algorithms. Optionally
    prints the full edge list, cheapest first.
11. **Greedy trip under budget** — from Dhaka, repeatedly take the
    cheapest direct connection to an unvisited place within your
    budget (budget Tk 1,000 visits 7 new places for Tk 921).
12. **Trip history** — searches you made this session (Plan, Fastest
    and BFS); pick one to see its result again.
13. **About: algorithms & fare sources** — every algorithm topic,
    where it is used, its complexity, and where fares came from.

Places can be chosen by number or by typing part of the name
(`cox` finds Cox's Bazar, `band` finds Bandarban). Type `list`
to see all places.

## Algorithm topics applied (CSE 213) — for viva

Places are graph **nodes** (V = 66), connections are weighted
**edges** (E = 250), weight = fare or time.

| Topic | Where it is used | Complexity |
|---|---|---|
| Dijkstra | Menu 1 cheapest, 5 fastest, also 3/4/6 | O(V²) here; O(E log V) with heap |
| DFS | Menu 2, all routes up to N legs | O(V+E) traverse; all-routes can grow exponentially |
| BFS | Menu 9, fewest legs/changes | O(V+E) |
| Prim's MST | Menu 10, minimum network | O(V²) here; O(E log V) with heap |
| Kruskal's MST + union-find | Menu 10, minimum network | O(E log E), sorting dominates |
| Merge Sort | Menu 2 orders DFS results | O(n log n) always, stable, O(n) extra |
| Quick Sort | Menus 3/4/7/10 fare lists; sorts names for binary search | O(n log n) average, O(n²) worst |
| Binary Search | Place chooser (exact + prefix), partial-match fallback | O(log n) after one O(n log n) sort |
| Greedy | Menu 11 nearest-cheapest tour | O(V×E); fast, not guaranteed optimal |

Viva points: Dijkstra and both MST algorithms make greedy choices
that are *proven* optimal; the menu-11 greedy tour is not — a cheap
first hop can strand you. BFS minimises legs, Dijkstra minimises
fare/time. Prim grows one tree; Kruskal grows a forest and needs
union-find to reject cycle-forming edges. Both MST totals must agree
(Tk 9,936); edge sets may differ when fares tie.

## Notes

- Real fares were checked on bdtickets, Golden Line, Rail.bd,
  S. Alam and Soudia (Nov–Dec 2026); many bus fares are counter
  fares; the rest are distance-based estimates. Confirm at the
  counter before travelling.
- What cannot carry over from the website: background photos,
  the satellite map and the Google Maps button — this is a
  console program.
- `sample_run.txt` shows an example session.
