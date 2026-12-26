# The map as a model of the city

V opens it (Shift+V: the minimap on and off). The view from the seat and the change of car went to M.
Settings files from before (version 1) get the new keys unless the player had moved them.

The big map draws the far half of every block, which is on the card anyway, in plain colours under a
sun of its own. While it is open the street is not drawn, only simulated.

| Part | Where |
|---|---|
| camera, dragging, zoom, tilt, marker, route | `src/game/CityMap.*`, no graphics in it |
| the picture: shadow map, model, finish, route ribbon | `src/game/CityMapView.*`, `shaders/citymap.hlsl` |
| names and signs on top | `src/game/CityMapDraw.cpp` |

* `CityMap::setModel(true)` turns it on. The village and Times Square keep the flat drawing: they have no far
  meshes. `-flatmap` gives it in New York too.
* `CityMap::ground` is the one place that asks how high the street is. Null means 0; the hills
  (RELIEF.md) set it, and clicks, the marker and the camera follow.
* The scene is muted with `Device::setMuted` between the cascades and `presentOverlay`.

## Looking and measuring

* `tools/city_map/shots.ps1`: seven fixed views in one run (`-mapview x,z,pixels a metre,yaw,pitch;...`).
* `tools/city_map/keys.ps1`: presses V in a running game and photographs opening and closing.
* `tools/city_map/bench.ps1`: frame time. 2026-12-26, RTX 5070, 1920x1080: the card needs 2.0 ms over
  Midtown and 2.3 ms for the whole city. The rest of the frame is the game's own simulation.
* `tests/city_map.cpp`: the camera. `-vkvalidate`: 0 messages.

## How it reads

* Names: parts of town are spaced capitals, houses and places a plate over the roof, streets edged letters.
  `CityMap::addName` keeps them by rank and weight (the higher house first); at most 7 plates from afar.
* The way is 11 points wide on the screen at 1080 lines from anywhere, a lane wide close to. Turns
  (`CityMap::corners`) take their place before every other word and never lie on the way itself.
* Glass: the way and the marker are first laid into `m_reveal` (how much, and at what depth); `PSGlass`
  keeps one sample of a pixel of whatever stands nearer. Without a marker plain `PSMain` runs.
* Paint: `kindPaint` (kind of house) mixed with `kParts` (part of town), in CityMapView.cpp. A new part of
  town needs a line in `kParts`, or it keeps the colour of its kind.

## Next

1. Night and rain.
2. Colours and type of the new interface (`src/game/Look.h`, branch claude/game-ui-83ab88), which also redoes the minimap.
3. Trains and boats that move, the speed of the simulation behind the map.
