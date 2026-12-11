# Bangladesh Route Planner

Live site: https://bangladesh-route-planner.vercel.app

A route planner for travel across Bangladesh: 66 places (64 districts +
Teknaf + Kuakata), 250 connections by bus, train, launch and flight.

## Features
- Choose From, Destination and Travel by (All vehicles / Bus / Train /
  Launch / Flight), click Search Routes
- Results: Direct Bus first, then Direct Train, then Cheapest;
  a single chosen vehicle shows only that vehicle's service
- Passenger count auto-calculates total fare
- Dijkstra best route, DFS all-routes explorer (Maximum way 1-4),
  Sort by Recommended / Cheapest / Fastest
- Satellite route map with real highway and railway geometry,
  Open in Google Maps (destination only, uses your location)
- Place explorer: all 66 places by division, famous spots, counters
- Real fares from bdtickets, Golden Line, Rail.bd, S. Alam, Soudia and
  counter fares; remaining fares are modelled estimates and marked so

## Code
Site code is in `web/` - `index.html` (HTML/CSS/JavaScript, Leaflet +
Esri satellite tiles) and `web/assets/` (road/rail geometry).
Background photos live in the deployed site, not in this repo copy.

Section I2, Group 2 - Lab Project, Fall 2026.
