# Relief for the New York district

Analysis and plan of 2026-12-26 at `a8ced53`. Stage 1, Kiln Hill, was built the same day on `claude/ny-relief-a2e9a3`:
what it became and what it lacks is in section 9. The rest is the plan as it was written, before any code.

The request was about "the map of New York": high and low ground is not taken into account.
It is read here as the terrain of the city itself; the map screens are covered in section 7,
so the other reading is answered too.

**In short.** The street level of the whole district is exactly y = 0. What has height stands on
or over that plane. Recommended: one height function, set by heights at the street crossings,
with the city still *authored* flat and lifted at a few central places when it is handed to the
renderer, the physics and the traffic. First stage: Kiln Hill, 9.5 m, fourteen blocks of the East
Side with no highway, no elevated railway and no raised subway stair in them.

How the statements are backed: *measured* = printed by a throwaway program linked against the
library of this commit; *read* = the code was opened; *listed* = found by search, the code round it
not read. Estimates are called estimates. Nothing was tried in the running game.

## 1. Is it flat? Yes

| What | Where | Status |
|---|---|---|
| The contract for every part: "Ground is y = 0, the pavement is the same height as the road" | `docs/city/NY_PARTS.md:27` | read |
| Dry land returns 0; `Ground::heightAt` is that plus test treads | `src/world/Water.cpp:130`, `src/world/Ground.cpp:9` | read |
| A road node loses its height: `n.pos = Vec3(pos.x, 0.0f, pos.z)` | `src/world/Roads.cpp:103` | read |
| A straight road has no grade, and its lane keeps the height of its first node | `laneGrade`, `lanePoint`, `src/world/Roads.cpp:397-418` | read |
| Asphalt is drawn at a constant 0.020, paint at 0.034 | `src/world/RoadsRender.cpp:24-25,113-140` | read |
| Pavement is one sheet per block at 0.012; the land under it one sheet at -0.03 | `src/world/NewYorkRender.cpp:47-66,147-160` | read |
| Bullets meet the ground as the plane y = 0 | `src/weapon/Ballistics.cpp:464`, `src/main.cpp:1364` | read |

Even kerbs have no height.

### Where height already varies

| Thing | Heights, m | Where |
|---|---|---|
| River Drive, Crosstown Expressway | 7, then 15 over River Drive | `driveY`, `crossY`, `NewYork.cpp:35-45` |
| Kings Bridge, Rock Island | bridge 17 over the rock, rock 10, Kings approach 8.5 | `NewYork.h:51-54,85` |
| Ramps | shaped roads with a real grade, about 5-6 % | `Roads.h` `RoadShape`; `NEW_YORK.md` |
| Third Avenue elevated | rails 9.0, platform 10.1, z -936 to 149 | `NyElevated.h:23-24` |
| Queens elevated and stone viaduct | 9.0 / 10.1; 42.8 falling to 14.0 | `Queens.h:32-36` |
| Subway | halls -3.7, rails -9, -14, deep ones -16.5 | `NySubway.h:33,70-77`, `NySubwayPlan.cpp:21` |
| River | water -0.35, bed about -11 | `Water.h`, `NewYork.cpp:100-111` |
| Shore | a vertical wall in Manhattan, a sand beach at the south of Kings, boardwalk 1.2 | `NewYork.cpp:100-111`, `NewYork.h:91` |
| Queens grave hill | 9.0, walkable, in sixty steps | `QueensParkHill.h:12-13` |
| Parks | pond .10, rock outcrops, no hills | `NyPark.h:23-25` |
| Building plinths | stoops .76, library 1.2 and 3.0, cathedral 1.05, museum 4.0, courthouse 4.5 | `NewYork.cpp:496`; the rest listed |

So vehicles, traffic and people already manage slopes **on decks**. What is missing is ground under
the streets. The grave hill is the precedent for one rule shared by turf, solids and stones.
The unmerged northern borough also has a 12 m rock ridge, but its streets go round it.

## 2. What relies on flat ground

Size: S = a few lines, M = up to about 200 lines, L = more, or many places. Sizes are estimates.

### Already works on a slope once it is given the height (read)

* The player's car: height and normal under each wheel, and a downhill pull (`Chassis.cpp:957-985`).
* The player and the older crowd: gravity along the ground, height under each foot
  (`Character.cpp:350-358`, `Crowd.cpp:76-124`, `Locomotion.h:190`).
* Wrecked traffic cars roll downhill (`Traffic.cpp:1182-1200`).
* Traffic, buses, cabs and working vehicles take height and pitch from the lane
  (`Traffic.cpp:1109-1111`, `LaneRider.cpp:290`). They run on rails: a grade does not slow them.
* Falls, balance, climbing and wildlife take a height callback (mostly listed).

### Has to change

| Area | What is flat in it | Files | Size |
|---|---|---|---|
| Ground | `bedHeight` returns 0 on land. Weather, debris, wildlife, ragdolls and the camera's floor ask the water directly, not `Ground` | `Water.cpp:130`, `Ground.cpp:9`, `main.cpp:1026,1353,1377,1753,2144,2192,7551` | S |
| Roads, lanes, junctions | nodes, grade, lane height, nearest road (`:332` takes 0), asphalt and paint as single quads | `Roads.cpp`, `RoadsRender.cpp` | M |
| Pavements, WalkNet | corners copy the node's height, so they follow the roads; the drawn sheet needs finer strips | `Sidewalks.cpp:131-140`, `NewYorkRender.cpp:47-66` | S |
| Generated houses | every body starts at 0; a house is several boxes with no number of its own; lamp posts are drawn from 0 to the lamp | `NewYork.cpp:432-560`, `NewYorkRender.cpp:98-107` | M |
| Parts (15,645 meshes) | absolute heights; many objects are merged into one mesh, so "one object" cannot be found afterwards | `NyDetail.h`, all `Ny*`, `Kings*`, `Queens*` | L if done part by part, M if lifted centrally |
| Doors, rooms, counters | `NyRoom`, `NyPlace`, solids at 0 | the same data, the same lift | S |
| Collision boxes | upright boxes only: a long one on a slope must be cut into steps | `NewYork.cpp:1314`, `main.cpp:3297-3312` | S |
| Trees, lamps, street furniture | y = 0 at the foot | the same data, the same lift | S |
| Kerb cars | stand level, no pitch | `CurbCars.cpp:60-66,97` | S |
| Walking grid | solids judged by .35 and 1.2 above 0 | `Nav.cpp:13`, `main.cpp:3324` | S |
| Street people | floors return a literal 0 in five modules | `Folk.cpp:89`, `CityEventsStage.cpp:330`, `CityPoliceGround.cpp:67`, `FolkGround.cpp:92`, `StoryWorld.cpp:159` | L one by one, M through section 5 |
| Minds | walking never changes y (`MindsMove.cpp:458`) | `Minds*` | the same |
| Incidents, parades, scenes | actors pinned to 0; a site is one level plane | `IncidentsStage.cpp:49`, `CityEvents.h:154`, `StreetScenes*` | the same; wide sites stay on level ground |
| Police, stories, jobs, trade | stored spots at 0, tests such as "is it in the street" | `CityPolice*`, `Story*`, `Tales*`, `Jobs*`, `TradeSites.cpp:84` | the same |
| "Below the street" tests | about 60 absolute limits (-0.6, -1, -2, +3 ...) | `StandTops.h:31`, `UnderGame.cpp`, `main.cpp:2194,2229,5783,7464,7994`, others | S each |
| Cars on another level | `y > 3.5` means "on a deck": on a hill it would hide real cars from people | `main.cpp:5545` | S |
| Bullets | flat plane | `Ballistics.cpp:464` | S |
| Subway | stairs begin at 0, tunnels are absolute | `NySubway*`, `NyUnder*` | none, by rule 3 of section 5 |
| River, waves | level is absolute | `Water*` | none: land only rises |
| Rain | puddles come from noise, not slope: they would hang on a hill | `StreetWater.cpp:39-90` | M |
| Dirt on walls | soot, damp and splashes are measured from y = 0, so houses on a hill would lose them | `pbr.hlsli:504,832`, `facade.hlsl:278,335` | S |
| Far view, streaming | boxes come from the meshes, so they follow; the near half's box starts at -1 | `NewYorkRender.cpp` `draw` | S |
| Saves | feet and car carry y; the car is put on the ground again, the feet are not | `Save.cpp:62`, `main.cpp:3534,3559` | S |

Two traps:

* `GroundProbe::height` takes the higher of ground and deck (`Highway.cpp:19`). Ground above a
  deck swallows it.
* The map finds the nearest road with a weight of 9 on height differences (`CityMap.cpp:140`). If the
  player rises and the roads there do not, routes start from the wrong street.

### Tests

51 `tests/ny_*.cpp`; by search 34 of them compare a height with a number (listed). They build
the parts directly, so as long as parts stay authored flat they should keep passing unchanged.
Tests that see the joined, lifted city need new ones. `tests/ny_walk.h:13` says "the ground is at 0".

### Measured size of the thing

| Window | Blocks | House bodies | Solids | On the ground | Rooms | Bodies over 30 m wide | Subway stairs |
|---|---|---|---|---|---|---|---|
| **Kiln Hill** (Madison to First, z 320..880) | 14 | 368 | 1,902 | 1,359 | 25 | 24 | 1, at the edge |
| Tenth to Eighth, north | 7 | 435 | 1,478 | 704 | 19 | 0 | 3, on Eighth |
| Tenth to Eighth, south | 9 | 602 | 1,475 | 643 | 7 | 0 | 2, on Eighth |
| Fifth, z -480..-160 | 8 | 50 | 2,613 | 1,043 | 43 | 15 | 5, at the edges |
| Kings north of the bridge | 20 | 564 | 3,909 | 2,718 | 84 | 36 | 0 |
| Queens north of Meridian | 24 | 730 | 5,288 | 4,568 | 15 | 5 | 0 |
| Whole district | 340 | 7,213 | 61,484 | 34,145 | 770 | 335 | 65 |

The parts hold 20.5 M triangles; 1.26 M vertices lie in the Kiln Hill window. No deck stands over
any window but Queens south. "House bodies" counts lowest boxes, so one house may count more than once.

## 3. The real relief of New York

| Fact | Source | Use here |
|---|---|---|
| Manhattan's highest natural point: 265 ft (81 m), in the far north | [NYC Parks, Bennett Park](https://php-cms.nycgovparks.org/parks/M009/monuments/721) | height grows to the north and west |
| The West Side kept its hills, the East Side was largely flattened; Duffy's Hill is an exception | [Geography of New York City](https://en.wikipedia.org/wiki/Geography_of_New_York_City) | a western ridge; one steep hill in the east |
| Duffy's Hill: Lexington Avenue at 12.6 %, 1905 | [Duffy's Hill](https://en.wikipedia.org/wiki/Duffy%27s_Hill) | up to 8-9 % is well inside the real thing |
| Murray Hill lost about 20-40 ft in 1808; the avenue still climbs from 31st to 35th Street and falls after 37th | [Murray Hill](https://en.wikipedia.org/wiki/Murray_Hill,_Manhattan) | a hill is a climb of three or four blocks |
| The grid did not level the island: two thirds of blocks changed by less than 10 ft; it made slopes more even | [Gotham Center](https://www.gothamcenter.org/blog/gridplan05) | even grades along avenues are right |
| A railway viaduct 663 m long crosses the valley at 125th Street | [Manhattan Valley Viaduct](https://en.wikipedia.org/wiki/Manhattan_Valley_Viaduct) | streets dip, structures stay level |
| Brooklyn Heights: a plateau on a bluff rising sharply from the river; walk and highway stacked against it | [Brooklyn Heights](https://en.wikipedia.org/wiki/Brooklyn_Heights), [Promenade](https://www.wikipedia.org/wiki/Brooklyn_Promenade) | a bluff in Kings |
| Long Island is a moraine; Brooklyn's top about 216-220 ft, Queens' 260 ft | [Battle Hill](https://en.wikipedia.org/wiki/Battle_Hill_(Brooklyn)), [high points](https://en.wikipedia.org/wiki/List_of_New_York_high_points_by_county) | a long low ridge in Queens |

Not found: a reliable figure for the height of the Brooklyn Heights bluff. The 10 m below is a choice.

### Heights for this district

The district is about a tenth of the real length, so grades are kept and heights are not: real
80 m hills would leave no level street. This is an analogue; names are its own.

| Hill | Where | Top | Why it is noticed |
|---|---|---|---|
| **Kiln Hill** | crest on Third Avenue between z 560 and 640, down to First, Madison half as high (built: Madison stays at 0, or the museum block beside it would tilt) | 9.5 m | an avenue that climbs and hides what is behind it; a station there already has the name |
| Tenth Avenue ridge | two humps on Tenth, z -800..-160 and 400..880; down to 0 at Eighth | 10 m | long side streets look downhill over the roofs; leads to the 12 m ridge of the northern borough |
| Kings Heights | plateau from Ropewalk Avenue inland, z 342..885; quay stays at 0 | 10 m | a wall, stairs and a walk with the skyline across the water |
| Queens moraine | x 2490..3510, z 1430..1750 | 8 m | wooden houses stepping up a long slope |
| Midtown swell, optional | Fifth and Madison between two stations | 3-4 m | subtle, among the most expensive buildings |

"Low ground by the water" comes from raising the land behind it. Nothing goes below 0: the river
stands at -0.35.

### Kiln Hill as tried in the throwaway program (measured)

Heights on Third Avenue at streets k = 16..23 (z 320..880): 0, 2.5, 5.5, 9.5, 9.5, 5.5, 2, 0. Since stage 2:
0, 1.2, 2.8, 6.5, 9.5, 5.5, 2, 0, which spares the two long houses (section 10).

* Steepest on an avenue 8.1 %, on a street 6.6 %, inside a block 9.5 %.
* 0 of the 65 subway stairs rise. No deck stands over raised ground.
* Of 520 facades on the hill, the pavement at the end of the front differs from its middle by .13 m
  for half of them and by up to .37 m for nine in ten; 33 differ by over .45 m, 4 by over 1 m, 1.50 m at most.
* One question to the function costs 9.5 ns.

So a small house needs no step at all: half a hand of its foot disappears uphill, a low plinth
shows downhill. Only a few dozen wide ones need a real plinth.

## 4. Ways of doing it

| | A. One smooth terrain, everything remade on it | **B. Heights at crossings, one function, flat authoring lifted centrally** | C. A few separate hills as objects | D. Simulate flat, bend the picture |
|---|---|---|---|---|
| Look | best in parks, wrong in streets: junctions tilt | like the real grid: level crossings, even grades, houses in steps | good on the spot, nothing to live on | floors and windows lean; weight is missing |
| Cars and people | right | right | right only on the hill | nothing rolls; physics and picture disagree |
| Risk | very high: 276 files hold ground literals | medium, in a few gates | low | high in every shader, ray, camera and pick |
| Frame time | highest | small, see below | none | small on the processor, all shaders on the card |
| Work, new and changed lines | 15,000 and more | 5,000-8,000 over all stages | about 1,500 a hill, never reused | about 2,000, then endless exceptions |
| Later parts of the city | each must know about slopes | built flat as today | flat | flat |

**Recommended: B.** It gives real slopes and does not reopen 150,000 lines of finished parts.

Its cost, *estimated* until stage 1 measures it: 5,000-20,000 questions a frame at 10-30 ns with the
house lookup, 0.05-0.6 ms of processor time; the target is 0.3 ms. The card gets a few tens of thousands
of extra ground triangles. Lifting vertices at load is well under a second. The height picture for shaders is about 2 MB.

## 5. The design

New: `src/world/NyRelief.h/.cpp`, one object made before anything is laid.

1. **`street(x, z)`**: the height of the street surface. A table of heights at crossings; level over each
   crossing out to the building lines, an even grade between, rounded over about 11 m so that a car at
   50 km/h is lifted and not kicked. Inside blocks the four sides are blended.
2. **`datum(x, z)`**: the same in the street, but **one number inside a house**: the street's height at the
   middle of its front, where the door is. A house claims its lot, the strip before its front (stoop)
   and, above 2.5 m, the air to the kerb (signs, awnings, fire escapes).
3. **Heights are 0** at every subway entrance, ramp foot, deck, bank, bridge, station stair of the elevated
   and at the edge of the district. Then decks and tunnels never move. A test holds this.
4. **Flat space stays the truth.** `NewYork`, `NyDetail` and all their builders keep y = 0. Lifting happens
   when the finished data is handed over, after the last part (signs and shops read what earlier parts built):
   * meshes, in `NewYorkRender::create`: vertices by `datum`. Things in the street lean with the slope as real
     fences and kerbs do; a house moves as a whole. Subway meshes are taken out first, as now (`main.cpp:3190`);
   * solids, in `refreshPool` and the player's `StandTops`: lifted; long ones in the street are cut into steps of .1 m at most;
   * lamps, rooms, places, trees, labels: lifted copies for whoever works in the real world.
5. **Two kinds of module.** Vehicles, traffic, player, older crowd, physics, bullets and weather live in the
   real world and ask `street`/`datum`. Street life (`Folk*`, `Minds*`, `Incidents*`, `StreetScenes*`,
   `CityEvents*`, `CityPolice*`, `Story*`, `Tales*`) may stay flat inside: what goes in (player, cars, camera) is
   lowered by `datum`, what comes out (bodies, plates, marks, solids, hits) is raised by it. Their stored
   coordinates and their limits of -0.6, -2 or 3 then stay right as they are.
6. **Roads.** `lanePoint`, `laneGrade`, `nearestLink`, asphalt, paint and `WalkNet` ask `street`. Ground meshes are cut
   finely, about 2.5 m, where the grade is rounded: a 12 m tile there would miss the true surface by some .13 m.
7. **Shaders** get heights as a small texture, for dirt on walls, puddles and the map.
8. **Switch.** `-flat` gives the old city, for comparison and as a way back.

Point 5 is the part most worth proving early. It turns hundreds of edits into a few gates per module, but no
module has been tried that way, and anything that both draws and collides must pass the gate on both sides.

### Stays flat on purpose

The banks and River Drive, First Avenue, the avenues' crossings with the Crosstown Expressway, Third Avenue under
the elevated, Eighth Avenue with its station every third block, the sites of the ten named buildings (up to 236 m
long), all subway levels, Rock Island, the dock, the fair and beach of Kings, Meridian Avenue, the airfield, sports grounds,
and every place where a parade or a street fair is laid out.

## 6. Stages

Each can be played and tested by itself. "Owns" = nobody else edits it meanwhile.

### Before stage 1

`claude/ny-flow-dc060a` changes `Roads.*`, `Traffic.*` and `LaneRider.cpp`, the files stage 1 needs. Join it first,
or give stage 1 those files and let flow follow. Effect of relief on the unmerged branches:

| Branch | Effect |
|---|---|
| flow, `claude/ny-flow-dc060a` | strongest: the same files. Join first |
| uptown, `claude/dazzling-murdock-ffe664` | its mesh store in `NewYorkRender` packs meshes: lift before packing. Its bridges leave from z = 960: height 0 there. Its own 12 m ridge can stay |
| sport, `claude/ny-sport-3d6a0e` | parts are lifted like all others; grounds stay level; its crowd needs a gate if it ever stands on a hill |
| plots, `claude/relaxed-hugle-20691a` | stored places in `Tales*`/`Plot*`: covered by the gate of stage 2 |

Files of the three sessions on people's looks (`people-face-skin`, `people-hair`, `people-street`) are not
touched by stage 1. Before stage 2, check whether people-street is still working in `Folk*` or `Townsfolk*`.

### Stage 1. Kiln Hill

Cars, the player, the older crowd, houses and rain on one hill. Street life that is not ready is kept off it
by one question, `relief.raised(x, z)`, where it chooses its places.

* **Owns:** new `NyRelief.*`; `Roads.*`, `RoadsRender.cpp`, `Ground.*`, the dry branch of `Water.cpp`, `NewYorkRender.*`, `StreetWater.cpp`,
  `CurbCars*`, `Nav.cpp`, `Ballistics.*`; hooks in `main.cpp` marked `// relief:`; one line each in the choosers of street life.
* **Size:** about 1,500-2,000 lines, of them some 500 tests. An estimate.
* **Order inside:** function and its test; roads and traffic; drawn ground; houses and solids; rain and dirt; saves.
* **Checked by:**
  * `relief_ground`: asphalt, lane, pavement, `Ground` and solids agree within 2 cm; grade 9 % at most in streets; rule 3 everywhere;
  * `relief_houses`: no gap under a house, every door at most .15 m from the pavement, every room on the hill walked into with `ny_walk.h`;
  * `relief_drive`: the real chassis over the crest at 30, 50 and 80 km/h and at 15, 30 and 60 frames a second, a stop and a start uphill, a car left standing;
  * traffic over dozens of seeds against `-flat`: speeds, standing cars, crashes;
  * the present `ny_*` tests, unchanged; the red ones compared with the list in `NEW_YORK.md`;
  * `-bench` at the foot, on the crest and on Fifth Avenue against `-flat`: no more than 0.3 ms;
  * pictures up and down Third Avenue, along 28th Street, at a shop door, at night, in rain.
* **Done when** one can drive and walk over the hill, go into its shops, and see rain run off it; an old save made there loads standing on the street.

### Stage 2. Street life on slopes

The gates of point 5, module by module, on Kiln Hill; then the "keep off" question is taken away.

* **Owns:** 2a `Folk*`, `StreetScenes*`; 2b `Minds*`, `Soul*`, `Chatter*`; 2c `CityPolice*`, `Incidents*`; 2d `Story*`, `Tales*`, `Jobs*`, `Trade*`, `CityEvents*`, `CityAnimals*`, `NySeasonsLife*`.
* **Parallel:** all four, after the gate itself has been written and proved with 2a.
* **Checked by:** the modules' own tests unchanged in flat space; `relief_life`: feet within 3 cm of the ground, plates over heads, a shot
  hits where the body is drawn, police walk from the foot to the crest and see over it; one mission and one incident played on the hill.

### Stage 3. Tenth Avenue ridge

* **Owns:** heights in `NyRelief`, west edge ground in `NewYork.cpp`, what `NyWagon*`/`NyStreet*` need there.
* Side streets of 270 m at 4-5 %, houses in steps, no body over 30 m in the way. Eighth Avenue and z = 240 stay at 0.
* **Checked by** stage 1's tests, which read the table and so cover every new hill, and pictures from the river side.

### Stage 4. Kings Heights

* **Owns:** heights, new `KingsHeights.*` (wall, two public stairs, walk), hooks in `Kings.cpp`.
* The largest one: 36 wide bodies and 84 rooms in the window. Plinths for wide houses come here.
* **Checked by** `ny_kings*`, the drive from the bridge up to the Heights, and a walk from the quay up the stairs.

### Stage 5. Queens moraine and parks

* **Owns:** heights, `QueensPark*`, `NyPark*`. Low swells in Hamilton Green off its paths and pond.
* The viaduct keeps its line and its columns grow shorter; clear height is checked by the test of stage 1.

### Stage 6. The maps

* **Owns:** `CityMap*`, `Minimap*`. Section 7. Needs stage 1 only.

### Stage 7, optional. Midtown swell

Only if the others look right and something is still missing.

**Parallel:** after stage 1, stage 2 and stage 6 run side by side. Stages 3, 4 and 5 can be drawn up in parallel, but only
one session edits the table in `NyRelief` at a time, and each needs stage 2 to be full of people.

### What is risky

| Risk | Answer |
|---|---|
| Two spaces get mixed: people sunk or floating | conversion only in named gates; `relief_life` compares drawn feet with the ground |
| Traffic jams or crashes because cars now see over or behind a crest | dozens of seeds against `-flat`; other vehicles are judged along the lane |
| The seam between a level house and a sloping pavement looks torn | plinth and buried foot; looked at from a walker's height before going on |
| Doors and stairs caught by a few centimetres | the datum is the door's own height; the test walks every room |
| `main.cpp` and `Roads.*` are wanted by many sessions | small marked hooks; stage 1 alone and quickly merged |
| The hill is too tame, or odd | the heights are one table: changed in a minute, judged from pictures |

## 7. The map screens

Today the big map and the minimap draw x and z only (`CityMap.h`, `Minimap.h`). Flat is right for them,
but with hills they should say where it is steep.

* **Big map:** soft shading by height and thin contour lines every 2 m, under the roads; the name of each hill as a label; small
  chevrons pointing uphill on streets over 6 %. Off by a key. Drawn once from the height table into a picture, not each frame.
* **Minimap:** no shading, it is too small. A mark more than 4 m above or below the player gets a small arrow; this also helps
  today with highways and the subway.
* **Route:** the line gets its height from the lanes. `CityMap.cpp:136-140` and `driveLine` must use `lanePoint`, not
  node plus direction, or the nearest road is misjudged on a hill. Cars are not sent round hills; a walking
  route may count a climb as a little extra distance, which only matters once there are stairs in Kings.
* **Marker:** `toWorld` gives height 0 (as does `-marker`, `main.cpp:3871`); it takes `street(x, z)`.

### What the 3D map would need

The session "3D-карта города" has proposed a map made of the city's own far meshes. It waits for the user's yes and is not redesigned here.

* Houses, roads and decks come lifted by themselves, since they are the same meshes.
* From relief it needs `street(x, z)` and the height texture: for the camera's lowest height, for a click (a ray against the
  hills, not the plane y = 0), for the foot of the marker, the route ribbon, and names.
* It does not depend on the order. If it is built first, it should ask one function for the height of the ground, which returns 0 until stage 1.
* It then takes over the shading and contours of stage 6; only the minimap arrow and the route fixes remain.

## 8. Not checked

* Nothing was looked at in the running game: no slope has been seen or driven on under a street.
* Bodies of most venues, civic buildings, Kings interiors and shore parts were not read; the lift is judged from their shared data format.
* Moving things (Kings, Queens, civic, venue movers) were not traced one by one. Those on hills need a gate as in point 5.
* Audio, network players and the insides of `Soul*`, `Psyche*`, `Drivers*` were only searched.
* The land west of Tenth Avenue was not surveyed; stage 3 begins with it.

## 9. Stage 1 as built (2026-12-26)

**Kiln Hill stands.** Third Avenue climbs from 26th Street to 9.5 m at 30th Street and comes
down to 33rd; the side streets fall from it to Madison and First, which stay at 0. `-flat` gives the old city.

* `src/world/LandHeight.h`: `Land::street` and `Land::floor`, two function pointers for modules that must not know the
  city. Null means flat. `Land::over(p)` is the height over one's own ground, `Land::plan(p)` puts a real place back on the plan.
* `src/world/NyRelief.*`: the table, the lots (one level per house, the one of its door), `lift` for meshes and solids.
  A vertex or a box is held by a house by its height: over 1.4 m within 2.2 m of the wall, .3 to 1.4 m within .16, lower within .06.
* **The plan must never ask for a real height.** `RoadNet::lanePoint` is real; whatever is laid out on the plan and lifted
  afterwards wraps it in `Land::plan`. Turn arrows once hung five metres over the road for want of it;
  `relief_houses` now builds the parts with the hill and without and compares.
* `NyRelief::blend` is copied in `shaders/common.hlsli` (`landHeight`). Change both; `relief_rain` compares its own copy only.
* The hill ends 20 m before 33rd Street, not at its building line: a subway stair is there.

### Checked

`tools/city/test.sh relief_ground | relief_houses | relief_drive | relief_rain | relief_shots`: all green
(45, 31, 162 checks and two short ones). Of the older tests, `minds_net`, `folk_streets`, `folk_town`, `jobs_play`,
`tales_play`, `ny_street`, `ny_sample` and `ny_bus` are red with the same lines on main at `8c770c9`; the others are green.

In the running game, by pictures: up and down Third Avenue, 28th Street, a shop door, night, rain, a parked player's car,
and a save made on the flat city loaded on the hill: the player stands on the street.

### What it lacks

* `RoadNode` and `WalkNet` heights stay 0. Pooled water is lit as if level.
* The scripted driver (`shiftForDriver`) never takes a van past second gear, on the flat too: not of this work.

### Not done

* **Frame time against `-flat` is not measured.** Other sessions had games on the card all afternoon; the one clean run
  (foot of the hill, median 9.9 ms) has no flat one beside it. `tools/relief/bench.ps1` does the pairs and throws away a run
  beside which another game starts. Triangles of the parts grow by 0.2 %.
* In the game nobody has yet driven or walked over the hill for long, been chased there by the police, or done a story there; the tests cover
  driving with the plain chassis only.

## 10. Stage 2 as built (2026-12-26)

**Street life is on Kiln Hill**: passers-by, keepers, street scenes, police, incidents, trade, events, animals and
season decorations. `NyReliefOff.h` and the "not ready for a slope" lines are gone.

* **The rule.** A module goes on thinking on the flat plan. What comes in through its public header (player, eye, cars) is put
  down on the plan once; what goes out (bodies, things, marks, solids, noise) is real. No caller converts anything.
* `src/game/PlanLand.h`: `landUp`, `landDown` for a place, a matrix, a wagon and a whole `EventScene`. The police, the incidents and the trade use it.
* What stays on the plan and says so in its header: `FolkPath` nodes (`FolkPath::real`), `Minds::people/net/places`,
  `police.ground()`, `incidents.ground()`, `CityAnimals::sites/awake`, `NySeasons::places`. Ask them with `landDown`.
* A thing in the street is sheared: uprights stay upright, feet follow the slope. What hangs on a wall goes with its house.
* Whoever is inside a house stands on its floor, in the street on the street; at a door one goes over into the other on the last .35 m.
* The police see in the real world: `PoliceGround::hillBetween` lets the hill itself hide the player.
* `CityMap::ground` is set, so the marker, the clicks and the camera of the map follow the hill.
* **Heights changed:** the south side climbs more gently and the crest is at 30th Street alone. The two long houses of Third Avenue leave
  their pavement by .6 and .8 m at the ends instead of 1.25 and 1.5.

`tools/city/test.sh relief_life` (`relief_life list` names everybody who is wrong): six places on the hill, 14 s of walkers each, scenes,
incidents, police, animals and every event there.

### Checked

* Green: `relief_life` (32 checks), `relief_ground`, `relief_houses`, `relief_drive`, `relief_rain`, `relief_shots`, and the tests of people, scenes,
  incidents, trade, events, animals, seasons, souls, chatter and the map.
* Red with the same lines without this work: `minds_net` (also a matter of load), `folk_streets`, `folk_town`, `jobs_play`, `tales_play`, `ny_street`, and
  `city_police` (19 of 20 runners get away, 18 allowed; the same to the second at `a7c6fb5`).
* By pictures: the long houses, the crest from both sides, 28th Street, a police pair on the slope, autumn leaves and pumpkins, a Christmas garland across the avenue.

### What it lacks

* **Frame time against `-flat` is still not measured**: other games were on the card all day. `tools/relief/bench.ps1` waits for a free one.
* A chase over the crest, an incident and a mission on the hill have only been run by tests or not at all; nobody has played one there.
* Long things in the street (barriers, tape, litters) stay level, up to 13 cm off at an end on the steepest part.
