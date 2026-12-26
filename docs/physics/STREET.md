# Street things: what stands on the map and how a car knocks it down

Plan of 2026-12-26, read at 8c770c9 (`origin/main` that day). A list and a plan; stage 1 was built the same day (section 6).
Numbers marked **measured** came from running the real city and the real physics layer in a throwaway program;
the rest is read from the code or worked out on paper, and says so.

Full lists, one row for every kind with file and line (about 1,000 rows), are in `docs/physics/street/`:

| File | What |
|---|---|
| `inventory_streets.md` | Manhattan streets, yards, roads, railway, subway stairs |
| `inventory_parks.md` | parks, shore, harbour, squares, civic, seasons, events, scenes, jobs, stories |
| `inventory_boroughs.md` | Kings and Queens |
| `inventory_old.md` | the yard, the Village, Times Square, and how loose and breakable things work today |
| `game_side.md` | traffic, crowd, player on foot, police, sound, saving, lights, effects, frame time |
| `masses.md` | real masses and strengths with their public sources |

## 1. In short

- **79 groups of things** (section 3). By what a car does to them: 16 fly off, 16 fall over, 19 break up, 10 bend,
  7 are shoved, 11 stay standing.
- **Today nothing in New York moves.** A bin, a hydrant and a mailbox are walls. Traffic lights, gravestones, cafe chairs, beach
  umbrellas and most garden things are ghosts: the car drives through them.
- **The physics needed is already written** (`src/phys`: PropWorld, BreakWorld, PhysEvents) and the game does not use it.
  The fifth step of `SOURCE.md`, wiring it in, never happened.
- **Recommendation: a mix** (section 4). Bodies and breaking from `src/phys`, the game's existing doors for cars, solids and people.
- **It works in a trial** (section 2.3): the same result at 15, 30 and 60 fps, 3.9 km from the origin and on a hill.
- **First stage**: traffic lights, hydrants with water, bins, lamps that go dark, cones, hit by the player's car.

## 2. What exists

### 2.1 Three systems, one of them used in New York by nobody

| System | Where | Used in the game | In New York |
|---|---|---|---|
| Breakable: health in joules, then box chunks | `src/damage/Breakable.*` | main.cpp:1385-1392, only the yard's 18 pieces | empty |
| Loose: whole things as debris pieces | `src/game/Objects.*` | main.cpp:1397-1411, 26 pieces of the Village | empty |
| Physics layer: Prop, Break, Events, Shatter, Blast | `src/phys/*` | **none of these five** (searched: only tests include them) | - |

The brief said the game does not call `PhysWorld` at all. That is out of date. It is used by falling people (`src/body/BodyWorld.cpp:17-20`,
one world, up to 18 steps a frame, stepped at main.cpp:6267-6268) and by the new car behind the flag `-newcar` (`src/game/CrashCar.*`, a second
world of its own). What was never wired is the part for things.

Existing tests `phys_break_hits`, `phys_break_keep` and `phys_props_all` were run on 2026-12-26: all pass.

### 2.2 How a car meets a thing today

1. `NewYork::solidsNear` (NewYork.cpp:1314-1366) collects boxes within 95 m. `refreshPool` (main.cpp:3320-3348) copies them into 2,000 slots, again after
   every 14 m the player moves. A box has **no name and no link to what is drawn**, and its slot changes with every refresh.
2. The car's own step (`Vehicle::solveCollisions`, Chassis.cpp:1474) meets each box as a wall, but first asks
   `IBarrier::barrierHit` (Chassis.cpp:1580, contract Chassis.h:250-267): "how many joules did you eat, or do you stand?" That door is the right one to use.
3. What is drawn sits in merged meshes: street things in 80 m patches (`NyPatches`, NyDetail.h:86), fixtures and lamps in one mesh a block
   (NewYorkRender.cpp:44-118). **Each lamp is drawn twice**, there and in one city-wide mesh (main.cpp:3043, CityRender.cpp:385).
4. Traffic lights are the exception: each is drawn by itself with its own matrix (RoadsRender.cpp:265-299), and no solid was found for them.

### 2.3 Measured

**How much there is.** Built from the real city code:

| | Manhattan | Kings and Queens |
|---|---|---|
| kerb and wall things | 3,603 (399,047 triangles) | none; they have makers of their own |
| fixtures (hydrant, bin, bench, mailbox, newsstand, cart) | 1,451 | 857 |
| street lamps, tall / low | 430 / 1,551 | 862 / 1,274 |
| block trees | 2,599 | 3,152 |

Within 60 m of a street point there are 51 things (median), 89 in one case of ten, 167 at most.

**What a hit does.** A 1.4 t car against test shapes with rough masses, in `PhysWorld` + `BreakWorld`:

| Thing | Car loses, km/h, at 20 / 50 / 90 |
|---|---|
| cone 3 kg | 0.1 / 0.2 / 0.4 |
| bin 25 kg | 0.5 / 1.3 / 2.2 |
| hydrant 70 kg, bolted | 2.3 / 3.7 / 6.4 |
| lamp post 163 kg, weak foot (6 kJ) | 4.7 / 4.2 / 5.6 |
| three newspaper boxes | 2.6 / 5.4 / 9.6 |
| empty dumpster 650 kg, not on wheels | 11 / 27 / 49 |

- Clipped with the corner of the car at 50 km/h, the same things turn it: bin 7, hydrant 25, dumpster 83 degrees a second. So glancing hits differ from square ones by themselves.
- Bin, hydrant, lamp and dumpster, nine places each: the car's loss is **the same to 0.01 m/s at 15, 30 and 60 fps and 3.9 km from the origin**. On a 7.5 % hill it differs by up to 0.5 m/s, as it should.
- Cost on one thread at 60 fps: 20 things hit at once 0.3-0.7 ms a frame on average, 50 things 0.8-1.3 ms; worst single frame 1-5 ms.
- Not good yet: light things **slide too far**. A cone at 90 km/h went 143 m and a bin 118 m; real ones go some 15-40 m. They need air drag and
  rougher ground contact (stage 1). Things also took over 6 s to fall asleep in some runs.

The trial had the player's car only as a box, one thing or group at a time, no traffic, no people and no drawing.

## 3. The list

"Where, how many": **measured** where it says so, otherwise an estimate from the placing rules. "Drawn": *patch* or *block* = baked into a merged mesh,
*own* = has its own matrix, *mover* = set every frame. "A car today": *wall* = stops dead, *ghost* = drives through.

### 3.1 Inventory

**Street furniture on every pavement**

| # | Kind | Where, how many | Made in | Drawn | A car today |
|---|---|---|---|---|---|
| 1 | Traffic light | 914 in all, one for each signalled approach (measured); ~540 of them Manhattan (rule) | RoadsRender.cpp:201-216, Roads.cpp:221-236 | own | ghost |
| 2 | Street lamp, tall | avenues: 430 Manhattan, 862 Kings and Queens (measured) | NewYorkRender.cpp:97-105 + second copy CityRender.cpp:385 | block, twice | wall |
| 3 | Street lamp, short lantern | streets: 1,551 + 1,274 (measured) | CityRender.cpp:294-309, NewYorkRender.cpp:113-118 + second copy | block, twice | wall |
| 4 | Park, quay, plaza and yard lamp post | ~700 over all boroughs | NyHarbourKit.h:136-143 and own makers in NyLandmarks*, NyShore, Queens* | patch | wall |
| 5 | Highway lamp mast | ~125 on the median | HighwayRender.cpp:124-141 | block | ghost |
| 6 | Fire hydrant | 448 + 509 (measured), a few in yards | StreetFurniture.inl:333-343, solid NewYork.cpp:1335 | block | wall |
| 7 | Litter bin (basket) | 672 + 303 (measured), ~120 more in parks | StreetFurniture.inl:356-365 | block | wall |
| 8 | Mailbox | 121 + 30 (measured) | StreetFurniture.inl:344-355 | block | wall |
| 9 | Newsstand | 56 + 15 (measured), ~22 on Meridian Avenue | StreetFurniture.inl:139-164, QueensAveKerb.cpp:10-36 | block / patch | wall |
| 10 | Bus shelter | 33 (measured), 17 Meridian, 2 more | NyStreetItems.cpp:316-358, QueensAveKerb.cpp:88-109 | patch | wall |
| 11 | Parking meter | 502 (measured) | NyStreetItems.cpp:39-45 | patch | wall |
| 12 | Ticket machine | 112 (measured), ~20 more | NyStreetItems.cpp:47-58 | patch | wall |
| 13 | Newspaper boxes, rows of 3-5 | 147 + ~20 rows, ~670 boxes | NyStreetItems.cpp:61-79, QueensAveKerb.cpp:110-122 | patch | wall, one box a row |
| 14 | Bicycle hoops with bicycles | 180 (measured) + ~100 elsewhere | NyStreetItems.cpp:81-97 | patch | wall |
| 15 | Hire bicycle dock | 27 (measured), 1 in Queens | NyStreetFronts.cpp:191-207 | patch | wall, one box |
| 16 | Phone booth | 60 (measured), ~22 posts Meridian | NyStreetItems.cpp:100-116 | patch | wall |
| 17 | Advert column with a screen | 111 (measured) | NyStreetItems.cpp:119-136, screen NySignsLit.cpp:85-95 | patch + live screen | wall |
| 18 | Call post (alarm) | 149 (measured) | NyStreetItems.cpp:138-146 | patch | wall |
| 19 | Control cabinet | 175 (measured), 3 at events | NyStreetItems.cpp:149-163 | patch | wall |
| 20 | Concrete planter | 115 (measured), ~150 other tubs and urns | NyStreetItems.cpp:165-186 | patch | wall |
| 21 | Bollard on the pavement | 142 groups, ~430 posts (measured) | NyStreetItems.cpp:188-195 | patch | wall |
| 22 | Rubbish bags | 297 heaps (measured) + ~200 | NyStreetItems.cpp:197-213 | patch | wall, one box |
| 23 | Dustbins and wheelie bins | 148 + 197 rows of 3 (measured), ~700 at homes in Kings and Queens | NyStreetItems.cpp:215-233, QueensHomesShapes.cpp | patch | wall in Manhattan, ghost at homes |
| 24 | Steam stack | 43 (measured) | NyStreetItems.cpp:236-244 | patch | wall |
| 25 | Street clock | 14 (measured), 3 more | NyStreetItems.cpp:247-273 | patch | wall |
| 26 | Cable drum | 44 (measured) + ~10 | NyStreetItems.cpp:275-293 | patch | wall |
| 27 | Cardboard boxes, crates of goods | 134 + 149 groups (measured) | NyStreetItems.cpp:296-312, NyStreetFronts.cpp:246-261 | patch | wall, one box |
| 28 | Pallets | 56 + ~50 groups | NyStreetItems.cpp:360-373 | patch | wall |
| 29 | Food cart with parasol | 35 + 20 (measured), ~60 in Queens, 4 of firms | NyStreetItems.cpp:376-395, StreetFurniture.inl:100-137, QueensAveKerb.cpp:38-68 | patch / block | wall |
| 30 | Traffic cones | 36 groups, ~180 (measured), 24 airfield, 2-20 a street job | NyStreetItems.cpp:397-420, NyEventThings.cpp:49-54 | patch / mover | one box over part of the set, ghost at events |
| 31 | Pavement shed (scaffold roof) | 354 pieces (measured) | NyStreetFronts.cpp:12-82 | patch | wall |
| 32 | Pavement gratings, manholes, cellar doors, pipes on walls | 888 + 144 + 43 and more | NyStreet.cpp:265-284, NyStreetFronts.cpp:210-286 | patch | flat or wall |
| 33 | Flagpole at a front, on a lawn, in a park | 8 (measured) + ~75 | NyStreetFronts.cpp:289-304 and others | patch | wall or ghost |
| 34 | Street name post, one-way post, notices | ~145 + ~60 in the boroughs | NyStreetMarks.cpp:225-304 | patch | wall |
| 35 | Tree guard | 80 (measured) | NyStreet.cpp:206-226 | patch | ghost |

**At the shop fronts**

| # | Kind | Where, how many | Made in | Drawn | A car today |
|---|---|---|---|---|---|
| 36 | Fruit stall, grocer's steps | 37 (measured), ~40 Queens, ~20 Kings | NyStreetFronts.cpp:110-143, QueensAveWindow.cpp:280-294 | patch | wall |
| 37 | Pavement cafe: tables, chairs, parasol, hedge boxes | 27 (measured), ~130 tables on squares and in the boroughs | NyStreetFronts.cpp:145-188, NyLandmarksB*:173-202 | patch | tables wall, chairs ghost |
| 38 | A-boards and sandwich boards | 90 (measured) + several hundred | NyStreetFronts.cpp:263-274, NySignsGoods.cpp:301-335 | patch / own | wall |
| 39 | Goods outside a shop: racks, barrels, books, chairs, toys, plants | several hundred shops, 17 kinds | NySignsGoods.cpp:28-275 | own | wall |
| 40 | Flower stand, pails, potted plants | 28 (measured) + ~60 | NyStreetFronts.cpp:306-323 | patch | wall |
| 41 | Wheeled dumpster, small skip | 12 (measured), ~40 in yards | NyStreetFronts.cpp:228-244 | patch | wall |
| 42 | Roadworks: barriers, generator, spoil, lights | 6 (measured), more at events | NyStreetFronts.cpp:326-360, NyEventThingsWorks.cpp:96-168 | patch / mover | wall |
| 43 | Door canopy on posts | 30 % of midrise doors, ~60 in the boroughs, 6 civic | NyFacadesItems.cpp:119-143, QueensHomesFlats.cpp:94-113, KingsHomes.cpp:149-162 | patch | wall, ghost in Kings |
| 44 | Awnings, shutters, shop windows | every shop | NyShopsFront.cpp, CityRender.cpp:149-163 | patch | wall |

**Trees and green**

| # | Kind | Where, how many | Made in | Drawn | A car today |
|---|---|---|---|---|---|
| 45 | Young tree, trunk to 15 cm | about a third of 5,750 block trees (to be set by height), ~2,150 other | tree system, solid NewYork.cpp:1328-1330 | own | wall, ghost in Queens parks |
| 46 | Grown tree, trunk over 25 cm | the rest | same | own | wall |
| 47 | Hedge, bushes | ~40 long runs, hundreds of small ones | NyPark.cpp:241-262, QueensHomesShapes.cpp | patch | wall |
| 48 | Beds, tubs with flowers, pumpkins, garden ornaments | thousands | NyLandmarks*, QueensHomesTerrace.cpp:79-150 | patch | mostly ghost |

**Fences and railings (one bay at a time)**

| # | Kind | Where, how many | Made in | Drawn | A car today |
|---|---|---|---|---|---|
| 49 | Picket, board and lath fences | ~1,000 front yards, ~900 m of long runs | KingsHomes.cpp:128-137, KingsCoaster.cpp:237-253, QueensHomesShapes.cpp:157-225 | patch | ONE box a run |
| 50 | Wire netting (chain link), corrugated iron | ~7.5 km: airfield 2.9, rail yard 3.2, lots, courts | QueensYard.cpp:386-397, QueensAir*:239, KingsWater.cpp:387-402 | patch | ONE box a run, up to 1,105 m |
| 51 | Iron railing, knee hoops | park 8 runs, cemetery 900 m, plazas, front yards | NewYork.cpp:676-684, QueensGraves*:168 | block / patch | ONE box a run |
| 52 | River and quay railing | ~2 km Manhattan, ~1.3 km boroughs | NewYork.cpp:775-776, QueensGantry.cpp:302-313 | block / patch | ONE box a run, 160 m |
| 53 | Low brick wall, garden gate piers | ~500 houses | QueensHomesShapes.cpp:157-225 | patch | in the run's box |
| 54 | Crowd barriers, sawhorses, road-closed signs | at events, pens, police blocks | NyEventThings.cpp:35-75, NySeasonsFeast.cpp:251-266 | mover | wall or ghost |

**Parks, squares, shore, play**

| # | Kind | Where, how many | Made in | Drawn | A car today |
|---|---|---|---|---|---|
| 55 | Bench | 134 (measured) + ~900 in parks, quays, squares, boroughs | StreetFurniture.inl:312-327, NyHarbourKit.h:146-161 | block / patch | wall |
| 56 | Stone bench, chess table, plinth, statue, fountain, gate pier, balustrade | ~200 | NyPark*.cpp, NyLandmarks*.cpp | patch | wall |
| 57 | Kiosks and ticket booths of wood | ~45 | NyPark.cpp:308-339, NyLandmarksB*:281-324, NyShoreStalls.cpp | patch | wall |
| 58 | Market stalls and fair booths | 39 Market, 126 Lantern Market, ~30 Kings, 23 midway, 18+ winter huts, 4-18 a fair | NyLandmarksBMarket.cpp:375-415, QueensMarket.cpp:27-49, KingsWater.cpp:162-189, KingsFair.cpp:163-198 | patch / mover | counter only, one box per 7 in Lantern Market |
| 59 | Beach umbrellas, deck chairs, towels, cool boxes | ~320 umbrellas, ~400 chairs | KingsBeach.cpp:129-152, NyShoreSand.cpp:17-68, QueensGantryMore.cpp:200 | patch | ghost |
| 60 | Playground pieces, hoops, goals, nets | ~20 grounds | NyParkPlay.cpp, KingsInSchool.cpp:600-625, QueensPark*.cpp | patch | wall, part ghost |
| 61 | Gravestones | 5,000-5,500 at Hillrest | QueensGraves.cpp:309-323 | patch | ghost |
| 62 | Life rings, coin viewers, telescopes, fingerposts, map boards, fountains | ~150 | NyHarbour.cpp:92-140, NyPark.cpp:351-391 | patch | wall |

**Homes, yards and works in Kings and Queens**

| # | Kind | Where, how many | Made in | Drawn | A car today |
|---|---|---|---|---|---|
| 63 | Wire pole | ~120 on Kings streets | KingsStreets.cpp:96-118 | patch | wall |
| 64 | Letter box on a post, little library, for-sale sign, hoop on a foot | ~400 | QueensHomesDetached.cpp:198-215, QueensHomesKerb.cpp:178-181 | patch | ghost |
| 65 | Garden sheds, washing poles, swings, pools, tables | ~1,100 yards | QueensHomesTerrace.cpp:305-372, KingsHomes.cpp:359-406 | patch | ghost |
| 66 | Oil drums, barrels, tyres, gas bottles | ~250 drums, ~60 tyre stacks | KingsWater.cpp:372-376, QueensYard.cpp:267-309, QueensRepair.cpp:158-165 | patch | one box a group |
| 67 | Stacks: timber, sleepers, rails, stone, containers, scrap, pressed cars | ~200 | QueensYard.cpp:267-309, KingsWater.cpp:356-371, NewYork.cpp:634-650 | patch | wall |
| 68 | Static cars, lorries, vans, trailers | ~300 in lots and yards, ~600 seasonal vans at most | NyStreetCars.cpp, QueensHomesDetached.cpp:235-262 | patch | wall |
| 69 | Railway wagons, buffers | ~280 wagons | QueensYard.cpp:166-218 | patch | wall |
| 70 | Point stands, runway lights, lit signs, barrier arms, hand carts | ~350 | QueensYard.cpp:146, QueensAir*:127-132 | patch | ghost |
| 71 | Parked aircraft | ~9 | QueensAir*:303-306 | patch | body only |

**Put up by the season, an event, a scene, a job**

| # | Kind | Where, how many | Made in | Drawn | A car today |
|---|---|---|---|---|---|
| 72 | Snowmen, snow heaps, leaf heaps, hay, sacks | hundreds | NySeasonsSnow.cpp, NySeasonsAutumn.cpp | patch | wall or ghost |
| 73 | Winter market huts, great firs, presents, tables of a street party | up to ~150 huts, 2 great firs, hundreds of small firs | NySeasonsSquare.cpp:18-493, NySeasonsSummer.cpp:403-471 | patch | wall |
| 74 | Things of events, scenes, incidents, police, jobs, stories | at most a few dozen near the player, ~150 kinds | NyEventThings*.cpp, NyScenes*.cpp, IncidentsThings.cpp:487-526, JobProps.cpp, StoryProps.cpp, TalesThings.cpp | mover | wall (64 nearest) or ghost |

**What stays standing, whatever hits it**

| # | Kind | Where, how many | Made in | Drawn | A car today |
|---|---|---|---|---|---|
| 75 | Buildings, stoops, steps, walls | all | NewYork.cpp | block | wall |
| 76 | Railway columns, highway and viaduct piers, bridge towers, pipe racks, gantries, cranes, tanks | ~190 + ~200 columns, all piers | NyElevated.cpp:228-264, QueensEl.cpp:18-40, Highway.cpp:268-342 | patch | wall |
| 77 | Mooring bollards, crash-rated posts before the towers | ~150 + ~150 | NyHarbour.cpp:92-95, NyLandmarks* | patch | wall |
| 78 | Subway stair railings | 65 | NySubwayHall.cpp:323-419 | patch | wall |
| 79 | Highway parapet, median | all | Highway.cpp:224-255 | block | rail |

### 3.2 Behaviour

The car weighs 1.4 t. Its energy is 21.6 kJ at 20 km/h, 135 at 50 and 438 at 90. "Car loses" is km/h, square hit, from
two numbers: the mass the bumper feels (a tall post hit low feels like 0.3 of its weight) and the work of breaking the foot. Good to about a third.
Speeds and distances of what flies are what to aim for, not results.

Sources are in `street/masses.md`. Best supported: cone, drum, wheelie bin, basket, ticket machine, bench, barriers, fence, posts, street-light rules.
**Estimates with no source found**: mailbox, newspaper box, shelter, newsstand, shed, and the force that snaps a hydrant.

**Street furniture on every pavement**

| # | Kind | Group | Size m | Mass kg | How it stands | 20 km/h | 50 km/h | 90 km/h | Car loses at 20 / 50 / 90 | What follows | On foot | Put back |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | Traffic light | falls | post 3.4, head to 4.2 | 80 | cast foot, 4 bolts | leans, may hold | snaps at the foot, falls along the car's way | torn off, thrown 15-25 m | 4 / 2 / 2 | lens dark, glass, sparks, the crossing becomes first come first served once every head is down | no | crew, next day |
| 2 | Street lamp, tall | falls | 7.7 | 185 | steel foot, 4 bolts, NOT a breakaway type | car stops, post leans a few degrees | folds at the foot and comes down | torn off | stops / 12 / 9 | light out, sparks, glass of the head, banner or garland falls with it | no | stump and cone same day, new post in 3 days |
| 3 | Street lamp, short lantern | falls | 4.4 | 170 | cast iron, bolted | holds or cracks | snaps in 2-3 pieces | shatters, pieces fly 20 m | 6 / 4 / 4 | light out, lantern glass | no | as above |
| 4 | Park, quay, plaza and yard lamp post | falls | 3.5-6 | 120-170 | cast iron, bolted | holds or cracks | snaps | snaps, flies | 6 / 3 / 4 | light out | no | as above |
| 5 | Highway lamp mast | stands | 9 above the deck | 250 | bolted to the median | - | - | folds | stops / 12 / 10 | light out, needs care: may fall to the street below | no | stage 5 |
| 6 | Fire hydrant | falls | 0.86 high | 95 | flange made to snap | holds or snaps | snaps clean, rolls 15-20 m | thrown 30 m | 5 / 5 / 6 | WATER: 10-12 m column that sinks to a gush, wet street, 5-10 min | no | crew shuts it off, back next day |
| 7 | Litter bin (basket) | flies | 0.6 x 1.0 | 25-45 | stands loose | pushed, falls | flies 10-20 m, dented | flies 30 m | <1 / 1 / 2 | papers, cups, a bag | can be shoved over | next day |
| 8 | Mailbox | flies | 0.7 x 0.6 x 1.2 | 110 | 4 thin feet bolted | leans or holds | torn off, tumbles 10-15 m | flies | 3 / 4 / 7 | letters blow about | no | 3 days |
| 9 | Newsstand | breaks | 3.3 x 1.7 x 2.6 | 2300 | frame on a slab | car stops, panel dented | panels and shutters cave in, frame leans | half of it torn open, roof drops | stops / 27 / 39 | papers, sweets, bottles, lamp out | no | boarded, 3 days |
| 10 | Bus shelter | breaks | 5 x 1 x 2.5 | 1000 | 4 posts bolted, glass | glass bursts, post bends | glass gone, two posts fold, roof hangs | flattened | stops / 14 / 20 | glass crumbs, poster, lamp out | no | 3 days |
| 11 | Parking meter | falls | 1.4 | 20 | pipe in concrete | bends over | bends flat or tears off | torn off, flies | 1 / <1 / <1 | coins | no | next day |
| 12 | Ticket machine | flies | 0.5 x 0.4 x 2.0 | 90 | 4 anchors | holds, dents | torn off, slides 10 m | flies 25 m | 4 / 3 / 4 | screen dark, sparks | no | 3 days |
| 13 | Newspaper boxes, rows of 3-5 | flies | 0.5 x 0.4 x 1.2 each | 45 | loose or chained | first ones slide | scatter one by one, 5-15 m | fly | 1 / 2 / 3 | doors open, papers blow | one can be shoved | next day |
| 14 | Bicycle hoops with bicycles | bends | hoop 0.9, bicycle 1.8 | 14 a bicycle | hoop bolted, bicycle locked | bicycle folds | bicycles torn off, hoop flat | fly, drag under the car | 1 / 1 / 2 | bell, a wheel rolls on | bicycle falls when shoved | next day |
| 15 | Hire bicycle dock | bends | 6.4 long | 45 a place | heavy plates, loose | end bicycle folds | bicycles peel off one after another | row swept | 5 / 4 / 6 | screen dark | no | 3 days |
| 16 | Phone booth | breaks | 0.9 x 0.8 x 2.3 | 130 | 4 bolts | glass bursts | torn off, falls | flies in pieces | 5 / 4 / 6 | glass, light out, receiver on its cord | no | 3 days |
| 17 | Advert column with a screen | falls | 0.9 x 0.3 x 2.9 | 400 | bolted to a footing | holds | torn at the foot, falls flat | thrown over | stops / 11 / 14 | screen flickers, dies, sparks | no | 3 days |
| 18 | Call post (alarm) | falls | 1.75 | 90 | cast iron, bolted | holds or cracks | snaps | flies | 5 / 3 / 3 | lamp out, fire engine may come | no | next day |
| 19 | Control cabinet | flies | 0.7 x 0.6 x 1.4 | 120 | bolted | dents | torn off, doors open | flies, crushed | 4 / 4 / 7 | sparks, its crossing goes dark | no | 3 days |
| 20 | Concrete planter | shoved | 1.8 x 0.9 x 0.65 | 1500 | own weight | moves 0.4 m | shoved 3 m, earth spills | shoved 8 m, cracks | 10 / 26 / 47 | earth and flowers | no | 3 days |
| 21 | Bollard on the pavement | stands | 0.2 x 1.0 | 50+ | pipe filled with concrete, 1 m deep | car stops | bent 20-45 degrees, car stops | flattened, car wrecked | stops / stops / see text | - | no | 3 days |
| 22 | Rubbish bags | flies | 0.7 bag | 12 each | loose | roll apart | burst, fly 5-10 m | burst, spray | <1 / <1 / 1 | litter blows | kicked | next day |
| 23 | Dustbins and wheelie bins | flies | 0.6 x 0.9 | 12-50 | loose | fall, roll | fly 15 m, lids off | fly 30 m | <1 / 1 / 2 | rubbish, lid rings | shoved over | next day |
| 24 | Steam stack | falls | 0.6 x 2.7 | 45 | plastic pipe strapped to a base | topples | flies 15 m | flies | <1 / 1 / 2 | steam bursts wide and low from the hole | no | next day |
| 25 | Street clock | falls | 5.1 high | 500 | cast iron, 4 bolts | holds | snaps, falls whole | snaps in pieces | stops / 9 / 11 | clock stops at the time of the hit, glass, light out | no | a week |
| 26 | Cable drum | flies | 1.24 | 70 | on chocks | ROLLS away | rolls fast, may hit others | splinters | <1 / 2 / 4 | - | can be rolled | next day |
| 27 | Cardboard boxes, crates of goods | flies | 0.5 | 5-20 | loose stacks | stack falls | boxes fly, crates break | burst | <1 / 1 / 2 | goods roll | pushed | next day |
| 28 | Pallets | breaks | 1.2 x 0.9 | 17 each | loose | slide | fly, boards snap | splinter | <1 / 1 / 2 | - | pushed | next day |
| 29 | Food cart with parasol | breaks | 1.9 x 0.9, parasol 2.6 | 250 | on wheels, brake | rolls 2 m | crushed, thrown on its side | bursts | 5 / 8 / 13 | pans, buns, bottles, steam, small gas flame, the seller jumps clear | pushed slowly | next day |
| 30 | Traffic cones | flies | 0.7-1.0 | 3.5 | loose | knocked, some run over | fly 5-15 m | fly to 40 m | <1 / <1 / <1 | - | kicked | next day |
| 31 | Pavement shed (scaffold roof) | breaks | posts 2.8, deck 3.1 up, 4-26 long | 600 a bay | stands on boards, not anchored | post bends | post knocked out, that bay sags | two or three bays come down | 4 / 3 / 4 | planks, netting, dust, people under it run | no | 3 days |
| 32 | Pavement gratings, manholes, cellar doors, pipes on walls | stands | flat | - | part of the ground or the house | - | - | - | - | - | - | - |
| 33 | Flagpole at a front, on a lawn, in a park | falls | 6-9 | 90 | bolted or in concrete | leans | folds | torn off | 6 / 3 / 3 | the flag comes down | no | 3 days |
| 34 | Street name post, one-way post, notices | falls | 3.5 (6.2 with an arm) | 15 (60 with an arm) | pipe or channel | bends | bends flat or snaps | snaps, plates fly | 1 / <1 / <1 | - | no | next day |
| 35 | Tree guard | bends | 1.7 x 1.1 x 0.5 | 50 | bars in the ground | bends | crushed | crushed | 2 / 2 / 3 | - | no | 3 days |

**At the shop fronts**

| # | Kind | Group | Size m | Mass kg | How it stands | 20 km/h | 50 km/h | 90 km/h | Car loses at 20 / 50 / 90 | What follows | On foot | Put back |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 36 | Fruit stall, grocer's steps | breaks | 3.8 x 1.2 | 180 | trestles, awning on poles | front crates spill | collapses, fruit everywhere | bursts | 3 / 5 / 9 | fruit rolls on the road, is squashed by wheels, seller shouts | crate falls | next day |
| 37 | Pavement cafe: tables, chairs, parasol, hedge boxes | breaks | table 0.7, chair 0.8 | 10 / 5, parasol 30 | loose | pushed | fly, parasol rolls | fly | <1 / 2 / 3 | cups, plates | pushed, chair falls | same day |
| 38 | A-boards and sandwich boards | flies | 0.6 x 1.0 | 9 | loose | folds | flies 15 m | flies | <1 / <1 / <1 | - | falls | same day |
| 39 | Goods outside a shop: racks, barrels, books, chairs, toys, plants | breaks | 2.5 x 0.8 | 60-150 | loose | pushed | scatters | scatters | 2 / 3 / 6 | balls roll, clothes on the bonnet, books flutter | some | same day |
| 40 | Flower stand, pails, potted plants | breaks | 2.4 x 0.7 | 90 | trestle | pails fall | flies apart | flies | 2 / 3 / 5 | water, petals | pail | same day |
| 41 | Wheeled dumpster, small skip | shoved | 2.1 x 1.2 x 1.4 | 400-900 | castors, brake | ROLLS 5 m | thrown 15-25 m | tumbles | 6 / 15 / 27 | lid bangs, rubbish | rolls if pushed hard | next day |
| 42 | Roadworks: barriers, generator, spoil, lights | breaks | barrier 2.3 | 30-200 | loose | barriers fall | fly, boards snap | splinter | 1 / 2 / 4 | the open hole bumps the wheel | barrier falls | next day |
| 43 | Door canopy on posts | falls | 2 x 2.9 x 2.9 | 120 | thin brass posts | post bends | posts go, canopy hangs from the wall | torn off | 2 / 2 / 3 | cloth lies over the car's path | no | a week |
| 44 | Awnings, shutters, shop windows | stands | - | - | part of the building | - | window: see 7 | - | - | glass is a later stage | - | - |

**Trees and green**

| # | Kind | Group | Size m | Mass kg | How it stands | 20 km/h | 50 km/h | 90 km/h | Car loses at 20 / 50 / 90 | What follows | On foot | Put back |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 45 | Young tree, trunk to 15 cm | breaks | to 7 high | 150 | rooted | holds, shakes | snaps or is pushed over | snaps, crown sweeps the bonnet | 9 / 5 / 5 | leaves, broken stump | no | stump stays, new tree in a week |
| 46 | Grown tree, trunk over 25 cm | stands | 8-14 | 600+ | rooted | car stops | car stops, bark torn, leaves fall | 30 cm may break, 40 cm never | stops / stops / see text | leaves, birds | no | - |
| 47 | Hedge, bushes | bends | 0.8 x 1 | 30 a metre | rooted | car stuck in it | goes through, loses speed | through | 2 / 2 / 3 | leaves | walks round | a week |
| 48 | Beds, tubs with flowers, pumpkins, garden ornaments | flies | 0.3-1 | 5-80 | loose | pushed | break | break | <1 / <1 / 1 | earth, pots | kicked | next day |

**Fences and railings (one bay at a time)**

| # | Kind | Group | Size m | Mass kg | How it stands | 20 km/h | 50 km/h | 90 km/h | Car loses at 20 / 50 / 90 | What follows | On foot | Put back |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 49 | Picket, board and lath fences | breaks | bay 2 m | 35 a bay | posts in earth | bay breaks | goes through | goes through | 1 / 1 / 2 | boards | no | 3 days |
| 50 | Wire netting (chain link), corrugated iron | bends | bay 3-5 m | 45 a bay | pipe posts in concrete | sags, holds | through, drags 2-3 bays | through | 2 / 2 / 3 | netting on the bonnet | no | 3 days |
| 51 | Iron railing, knee hoops | bends | bay 2-6 m | 30 a metre | leaded into stone | holds | one bay bends in or breaks out | two bays gone | 7 / 5 / 6 | - | no | a week |
| 52 | River and quay railing | bends | 1.1 high | 30 a metre | bolted | holds | bay breaks out, car may go into the water | through | 15 / 6 / 7 | splash | no | a week |
| 53 | Low brick wall, garden gate piers | shoved | 0.9 high | 400 a metre | mortar | cracks | bricks fly | through | 11 / 11 / 17 | brick dust | no | a week |
| 54 | Crowd barriers, sawhorses, road-closed signs | shoved | 2-2.6 | 20 | loose, hooked together | falls | flies, drags its neighbours | flies | <1 / 1 / 2 | - | falls | with the event |

**Parks, squares, shore, play**

| # | Kind | Group | Size m | Mass kg | How it stands | 20 km/h | 50 km/h | 90 km/h | Car loses at 20 / 50 / 90 | What follows | On foot | Put back |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 55 | Bench | bends | 1.8-2.5 | 120 | bolted feet | holds | torn off, slats snap | flies in pieces | 4 / 4 / 6 | - | no | 3 days |
| 56 | Stone bench, chess table, plinth, statue, fountain, gate pier, balustrade | stands | - | 500-20,000 | stone on a foundation | car stops | chips fly, small ones shift | same | stops | stone chips, dust | no | - |
| 57 | Kiosks and ticket booths of wood | breaks | 2.7 x 2 x 3 | 700 | stands on its floor | wall cracks | wall caves in, roof drops | goes to boards | stops / 14 / 20 | goods, bottles | no | a week |
| 58 | Market stalls and fair booths | breaks | 2.5-5 x 3 | 150 | poles, cloth, trestle | pole goes, cloth sags | collapses round the car | swept away | 3 / 4 / 7 | goods, cloth over the car for a moment | no | next day |
| 59 | Beach umbrellas, deck chairs, towels, cool boxes | flies | 2.2 | 8 | stick in the sand | fly | fly | fly | <1 / <1 / <1 | umbrella rolls in the wind | fall | same day |
| 60 | Playground pieces, hoops, goals, nets | bends | 1-4 | 100-400 | in concrete | holds | frame bends, seats swing | frame torn | 8 / 7 / 10 | - | swings swing | a week |
| 61 | Gravestones | breaks | 0.6-1.2 | 150-300 | set on a base | topples | topples, breaks in two | row falls | 2 / 4 / 7 | stone dust, flowers | no | a week |
| 62 | Life rings, coin viewers, telescopes, fingerposts, map boards, fountains | flies | 1.5-3.4 | 40-90 | bolted | holds | torn off | flies | 3 / 2 / 3 | - | no | 3 days |

**Homes, yards and works in Kings and Queens**

| # | Kind | Group | Size m | Mass kg | How it stands | 20 km/h | 50 km/h | 90 km/h | Car loses at 20 / 50 / 90 | What follows | On foot | Put back |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 63 | Wire pole | falls | 9.2 | 550 | 1.8 m in the earth | car stops | cracks, leans on its wires, car stops or nearly | breaks, hangs in the wires | stops / 31 / 21 | wires sag and spark, the row goes dark | no | 3 days |
| 64 | Letter box on a post, little library, for-sale sign, hoop on a foot | falls | 1.2-3.3 | 15-120 | post in earth | falls | flies | flies | <1 / <1 / <1 | letters | no | next day |
| 65 | Garden sheds, washing poles, swings, pools, tables | breaks | - | 10-400 | loose or light | breaks | breaks | breaks | 3 / 4 / 6 | linen on the car, pool water | some | 3 days |
| 66 | Oil drums, barrels, tyres, gas bottles | flies | 0.6 x 0.9 | 20-60 | loose | fall, ROLL | fly, ring | fly | <1 / 2 / 3 | oil patch, tyres roll far | rolled | next day |
| 67 | Stacks: timber, sleepers, rails, stone, containers, scrap, pressed cars | shoved | - | 1,000-25,000 | own weight | car stops | top ones slide off | same | 14 / 34 / 61 | clang, dust | no | - |
| 68 | Static cars, lorries, vans, trailers | shoved | car | 1,200-5,500 | tyres | nudged | shoved, dents | shoved far | 10 / 24 / 43 | glass, alarm | no | turn into the kerb-car system |
| 69 | Railway wagons, buffers | shoved | 12 | 20,000+ | on rails | car stops | car stops | car stops | - | clang | no | - |
| 70 | Point stands, runway lights, lit signs, barrier arms, hand carts | falls | 0.5-2 | 10-60 | made to snap | snaps | snaps | snaps | <1 / <1 / 1 | light out | no | next day |
| 71 | Parked aircraft | bends | 8-40 | 600-40,000 | on wheels | light ones roll | skin dents, light ones spun | same | - | - | no | - |

**Put up by the season, an event, a scene, a job**

| # | Kind | Group | Size m | Mass kg | How it stands | 20 km/h | 50 km/h | 90 km/h | Car loses at 20 / 50 / 90 | What follows | On foot | Put back |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 72 | Snowmen, snow heaps, leaf heaps, hay, sacks | breaks | 0.5-1.8 | 20-250 | loose | breaks up | bursts | bursts | 1 / 2 / 4 | snow, leaves, straw in the air | kicked apart | with the season |
| 73 | Winter market huts, great firs, presents, tables of a street party | breaks | - | 20-900 | loose or staked | pushed | break | break | 11 / 10 / 15 | needles, glass balls, lights go out | some | with the season |
| 74 | Things of events, scenes, incidents, police, jobs, stories | flies | - | 1-300 | loose | pushed | fly or break | fly | 1 / 2 / 3 | the scene ends, people run | some | with the event |

**What stays standing, whatever hits it**

| # | Kind | Group | Size m | Mass kg | How it stands | 20 km/h | 50 km/h | 90 km/h | Car loses at 20 / 50 / 90 | What follows | On foot | Put back |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 75 | Buildings, stoops, steps, walls | stands | - | - | foundation | car stops | car stops | car stops | stops | chips, dust | - | - |
| 76 | Railway columns, highway and viaduct piers, bridge towers, pipe racks, gantries, cranes, tanks | stands | - | - | carry a deck, trains or tonnes | car stops | car stops | car stops | stops | paint scar, dust, the train goes on | - | - |
| 77 | Mooring bollards, crash-rated posts before the towers | stands | 0.5-0.95 | 150-400 | deep foundation | car stops | car stops | car stops | stops | sparks | - | - |
| 78 | Subway stair railings | stands | 1.1 | - | bolted to the kerb wall | holds | bends 20 cm, holds | same | stops | globes and the sign fall: they are loose posts | - | behind it is an open shaft, see 5.9 |
| 79 | Highway parapet, median | stands | 0.95 | - | poured with the deck | scrape | scrape | car thrown back | stops | sparks, dust | - | - |

### 3.3 What stays standing, and why

- **Buildings, stoops, walls.** Walls that break are a different task: they need rooms behind them.
- **Columns of the railway, highway piers, bridge towers, cranes, tanks.** They carry trains, roads or tonnes. If one fell, the thing above would have to fall too.
- **Trees with a trunk over about 25 cm.** They stop a car in life as well (30 cm: about 100 kJ to break; 40 cm: 194 kJ).
- **Stone on a foundation, mooring bollards, security posts.** Real security posts stop a lorry.
- **Subway stair railings.** They bend and hold. Behind them the ground is open.

They still answer: chips, dust, sparks, leaves, a paint scar, a dented car.

### 3.4 Two choices that differ from real New York

- **The hydrant gushes.** In New York the valve is below ground and a broken hydrant stays dry. The user's brief asks for water and everybody expects it, so it gushes 10-12 m, then sinks.
- **Mending is quicker than life.** A lamp repair takes the city 8 days on average. Here it is the next day to 3 days, with a stump and a cone meanwhile.

## 4. Which physics: comparison and choice

| | A. New engine for everything | B. Extend the old one | C. Mix (chosen) |
|---|---|---|---|
| Falls as one body, then breaks | yes | no: a Breakable leans, then turns into up to 24 boxes | yes |
| Post hit in its middle | yes | no: only the 8 corners of a piece touch anything (Debris.cpp:189-247) | yes |
| "Holds until", then loose | yes, bonds to the ground | Loose lets go at any nudge (Objects.cpp:396-420) | yes |
| Rolls (drum, tyre) | yes | no, everything is a box | yes |
| 150 awake | about 0.85 ms on one thread (`props.md`) | each piece tests about 2,050 boxes a step (Debris.cpp:357-360) | as A |
| On a bridge deck | statics of the world | falls through (main.cpp:3339-3340) | as A |
| The player's car | must first move into the new world (`-newcar`, not the default) | works | works today, `-newcar` later |
| People, bullets, climbing, standing on | all to be rewritten | works | works, through the same slots |
| Risk | high: car handling changes | low, but looks poor | middle |

**C, in detail**

- From `src/phys`: `PhysWorld` (the one falling people already use, so a person and a bin can meet), `BreakWorld` for whatever is fixed or has parts, `PropWorld` for plain
  loose things, `PhysEvents` for sounds and dust.
- From the game: the solids' slots for people and bullets, `barrierHit` for the first touch, hull impulses back to traffic cars (main.cpp:5709-5739), `DebrisSystem` for car panels and glass.
- Breakable and Loose stay for the Village until the last stage, then go.

## 5. The hard parts

### 5.1 A thing needs a name

New module `StreetThings`: one row for each thing, written when it is made: kind, place, seed, its ranges in the meshes, its solids, its lamp.
About 100 bytes a row; 20,000 rows are 2 MB. **A standing thing is only this row and costs nothing in a frame.** Its id comes from
where and what it is, so it is the same after loading.

`NewYork::Solid` gets one more field, `thing`. When a thing goes, its slots are emptied and `solidsNear` leaves it out; without that it would be back
as an invisible wall after 14 m. Rows that are one box for many (newspaper boxes, bins, fences up to 1,105 m) are split into a box for each.

### 5.2 Leaving the merged mesh, cheaply

While a patch is built, note which stretch of its triangles each thing takes. When the thing is hit:

- the patch is drawn in two or more stretches **around the gap**;
- the thing is drawn from **the same buffers**, only its stretch, with its own matrix.

No new mesh, nothing sent to the card. `Device::drawIndexed` already takes a first index (Gfx.cpp:1561), and so does the ray scene
(RayScene.h:58-61). `Renderer::drawStatic` (Renderer.cpp:1258) and `addStaticRay` (:809) need the two extra numbers.
Copying the meshes instead would cost 45 MB of memory for Manhattan's kerbs alone.

- A piece that comes off (a meter's head, one of four boxes) is a smaller stretch, so makers mark their parts.
- The near half of a block is rebuilt as the player comes and goes: the list of gaps is kept outside and applied again.
- Lamps have two stretches, one in each mesh. The second, city-wide copy should be dropped if it proves to be a plain duplicate (check in stage 1).
- A thing drawn from a patch disappears with it at 65-150 m. A fallen one may need its own, longer range.

### 5.3 The player's car

The car stays on its own chassis. In the things' world it has a **stand-in**: a body of the same mass on four springs.

1. When something breakable is less than about a second away, those things are put into the world, still planted.
2. Each frame the stand-in starts where the car starts, does the frame's steps, and hits what it hits.
3. The difference in speed, spin and place goes back to the chassis in the same frame.

This is what was tried in 2.3. It gives glancing hits and turning without extra rules. Things it takes over are removed from the car's own list, so
nothing is hit twice. The stand-in must ignore walls, which the chassis already handles: bodies ignore each other by layer today
(Rigid.cpp:1511) but not static shapes, so `src/phys` needs one small flag. It also needs a rounded front.

A first test held the stand-in at a fixed height instead of on springs. That test also had a mistake in it, so it proves nothing; springs are what was shown to work.

- `-newcar`: that car lives in a world of its own. Later the two worlds become one and the stand-in goes away.
- **Motorcycles** (`claude/car-bike-cdb18f`): the same stand-in with 200 kg. A bin then stops the bike and throws the rider.

### 5.4 Traffic

- A traffic car slides along its lane and knows only loose things, each as one circle (Traffic.cpp:472-523). A lying post would be a circle 4 m wide and close the street.
  Long things are told as a **row of small circles**.
- On a street with one lane each way it **waits for ever**. New rule: lean past if 2 m are free; else cross when the other side is clear; else after about 20 s a crew comes
  and the link is shut (`RoadNet::setShut`, Roads.h:179).
- Cones, bags and paper are driven over, not braked for.
- Buses and working vehicles have lists of their own (`fleet.watch`, `service.see`) and get the same things.
- A wrecked traffic car passes through posts and walls today. It becomes a stand-in too (stage 4), nearest 6 cars only.
- A dead traffic light: with `signalled` off, traffic already goes first come, first served (Traffic.cpp:745-773).

### 5.5 People

- The 44 people with bodies walk round boxes that move, but not round anything under 0.35 m. A lying post is given 0.42 m, as wreckage has.
- Pavement people take circles (`MindKeep`, Minds.h:60). The walking net itself is never rebuilt and does not need to be.
- **Jumping clear**: the scenes' sidestep (StreetScenes.cpp:298-339) knows only a player on foot. It gets a list of threats: cars, rolling drums, falling posts.
- Onlookers: `MindLure::Accident` is written (MindsCompany.cpp:462-488) and never used. One line puts a crowd round a fallen post.
- Nine systems copy all solids once at start (`inventory_streets.md`, surprise 12) and will go on walking round what is gone. Harmless; mended later.
- A person hit by a flying thing falls through the falling-body code, above the 80 J used today (main.cpp:6630).

### 5.6 The car's damage, sound, effects, police

- **Damage.** The stand-in's hit goes to the same dent code as a wall, with point and energy. A cone leaves nothing; a lamp folds the front at one spot.
- **Sound.** `earMix.impact` has one voice for everything and 80 J is nearly silent. Needed: metal, hollow bin, glass, plastic, wood, stone, a scrape loop, water. All made by
  formula, as now. At most 6 new impacts a frame, since there are 24 voices.
- **Effects.** Dust and spray exist. New: sparks, papers let loose at a place, water added at a place (`StreetWater` can only push it aside today).
- **Water.** The fountain of the incident `BurstHydrant` (IncidentsWorks.cpp:8-69) is the start. Then it wets the street and pushes light things.
- **Lamps.** One more test beside `cutOff` (main.cpp:8107) darkens a lamp.
- **Police.** "Damage to property" exists: $250, witnesses ring (CityPoliceLaw.cpp:28). One call when the player fells a **fixed** thing. A cone, a bag or a bin is free.

### 5.7 Saving and mending

- A named note in the save, as others do (main.cpp:3719-3755): one line for each thing not at home. 200 things are about 10 KB.
- Loose things go back when nobody looks and the player has been 150 m away. Fixed ones on the day in the table, at night.
- Limits: 300 changed things in the city, 150 lying ones near the player. Beyond that the oldest unseen one goes home first.
- Key G puts everything back.

### 5.8 Far from the origin, hills, slow frames

- 3.9 km out: measured, no difference. Moving a stretch of mesh there costs about 1 mm of accuracy (worked out).
- **Nothing may assume the ground is y = 0.** Ground height always comes from the ground function; the relief session is raising Third Avenue. Tests run on a slope from stage 1.
- Decks and bridges: the world gets the deck under the thing, not the land below.
- 15-60 fps: the world takes up to 18 steps of 1/240 s a frame, whole down to 14 fps. The project's own load guard lowers the frame rate, so 15-30 fps is normal here.

### 5.9 Budget

| | Limit |
|---|---|
| things awake at once | 150, of them 40 with several parts |
| processor | 1.0 ms a frame on average, 3 ms in the worst frame |
| put into the world in one frame | 8 things |
| drawing | 200 extra calls: gaps and moved things |
| memory | 2 MB rows + 2 MB bodies |

Above the limit, light things far from the camera freeze first. The worst frames in the trial (up to 5 ms for 50 things hit at once) are over this and need work.

### 5.10 What may go wrong

| Risk | How bad | Answer |
|---|---|---|
| Energy appears from nowhere in a hit (19 of 360 runs over 5 J, `break.md`) | things jump | cap the energy after each hit |
| Things squeezed under the car lift or stop it | ruins driving | soft underside; under 15 kg is pushed flat |
| Cost of planting things at speed: not measured | hitches | measure first in stage 1; plant ahead, 8 a frame |
| A felled post blocks a street for good | traffic dies | the 20 s rule, 5.4 |
| Screens on shelters are found by the exact size of the box (NySignsLit.cpp:85-95) | screens vanish | give them the thing's id before touching boxes |
| Events set their things again every frame | a felled stall stands up | a list of felled ids, checked by the directors |
| Subway stairs: open ground behind the railing | car in a hole | railing holds |
| Three vehicle branches change the same files | painful merge | see 6.2 |

## 6. Stages

Each can be played, tested and filmed by itself.

### Stage 1. The first corner (the player's car only)

**Seen:** all over Manhattan, by the player's car: traffic lights fall and go dark, hydrants snap and gush, bins fly with their papers, low and tall lamps come down and go out, cones scatter.

- **New files:** `src/game/StreetThings.*` (rows, states), `src/game/StreetHit.*` (stand-in, planting), `src/world/StreetKinds.*` (what each is made of), `src/game/HydrantJet.*`, `tests/street_things.cpp`, `tests/street_hit.cpp`.
- **Touched:** `Renderer.*` (stretches), `CityRender.*`, `NewYorkRender.*`, `NyDetail.h`, `NyStreetKit.*` (marks), `NewYork.*` (the id), `RoadsRender.cpp`, `src/phys/Rigid.*` (one flag), `main.cpp` (a few calls).
- **Order inside:** traffic lights first, since they need no cutting; then stretches for fixtures and lamps; then cones from a patch.
- **Checked:** car's loss within a third of table 3.2; the same at 15 / 30 / 60 fps, 3.5 km out and on a slope; a cone at 90 km/h stops within 40 m; all asleep in 6 s;
  nothing under the ground; after driving 100 m away and back the thing is still down; no hole or double in the picture; frame cost before and after.
- **Filmed:** new flag `-knockdemo <kind> <km/h> <offset>`: a car runs at one thing, square and with the wing, from the side at eye height, with frames 0.1 s apart.

#### Stage 1 as built (2026-12-26)

- **Who is who:** a thing is known by where its foot stands (`sameFoot`, 4 cm). Renderers, lamps and solids are asked with that place, so nobody keeps numbers in step.
- **Files:** `src/world/StreetKinds.*` (what each is made of), `src/game/StreetHit.*` (planting, the car's stand-in, what lies), `src/game/StreetGame.*` (the district's list, drawing, water, papers, dark lamps),
  `tests/street_things.cpp`, `tools/street/film.ps1` and `cost.ps1`. There is no `StreetThings.*`, `HydrantJet.*` or `tests/street_hit.cpp`: they came out too small for files of their own.
- **Leaving the picture:** `GpuMesh::gaps` are stretches of indices drawn round. A fallen lamp's mast and banner, a cone and a barrier are drawn out of the very mesh they were baked into (`drawOwned`).
- **The car:** every frame a box with its mass and speed stands in for it among the things; what the box lost goes back to the car. Walls are scenery: things meet them, the stand-in does not (the car's own code keeps it out).
- **A car put down on top of a post** is not thrown off it: the post is planted only once the car has moved away.
- **Works fence:** the one solid box over the open cover became a thin one for each of its two frames.

Measured in the test (60 fps, 1,400 kg, square on):

| km/h lost at | 20 | 50 | 90 |
|---|---|---|---|
| traffic light | 2.3 | 3.3 | 5.3 |
| hydrant | 3.3 | 3.4 | 5.5 |
| bin | 0.6 | 1.4 | 2.0 |
| tall lamp | 6.0 | 6.3 | 8.7 |
| low lamp | 3.2 | 4.0 | 6.3 |
| cone | 0.1 | 0.2 | 0.4 |
| barrier | 0.3 | 0.6 | 1.2 |

A car that keeps its foot down shoves a post along for 25 m before it lets go, so at 90 km/h posts end up to 70 m away; a cone 40 m. All sleep within 6 s.
The frame rate (15 / 30 / 60), 3.5 km from the origin and a slope change the loss by less than 0.3 km/h.

**Cost of a frame.** Physics: 0.05 to 0.25 ms on average while things fly, at most 1.2 million cycles (about 0.3 ms) in one frame, counted by the thread's own cycles.
Longer frames by the clock (4 ms, once 395) were other programs taking the processor: the same run gives 2.5 ms one time and 1,136 the next.
**The main thread's own work in a frame**, median of 400 frames at 1600x900: 29.0 to 29.2 million cycles with all of it off, 23.6 to 31.5 with it on and nothing fallen: no difference that can be told from chance.
**Drawing ten fallen things in sight:** 1.0 to 1.9 million cycles more (0.3 to 0.5 ms), taken inside one run, twelve frames with and twelve without; 98.5 against 99.1 ms on a card that others kept full.
The milliseconds of a quiet computer are not known: the card was shared all day and the same picture took 6 to 267 ms. `tools\street\cost.ps1` takes them; read `own_mcycles` when others are at work.
A car that stands still is only an obstacle to what lies round it (`StreetHit::still`), so all of it goes to sleep.

- **Not there yet:** traffic, people and bullets do not knock these down (stages 3, 4); nothing is saved; a thing goes back up when the player is 320 m away or 150 others lie.
- **Filming:** `tools\street\film.ps1 -Scenes 'hydrant,50;cone,50;away;back'`. The nearest good place may have a seasonal stall in it: the fifth number picks the next one.

### Stage 2. The whole pavement

**Seen:** every kerb and wall thing, shop goods, benches, mailboxes, newsstands, shelters. Rows come apart one by one, fruit rolls, glass bursts, things roll.

- **Files:** `NyStreetItems.cpp`, `NyStreetFronts.cpp`, `NySignsGoods.cpp` (part marks), `StreetKinds*`. The work is mostly descriptions, ten kinds at a time.
- **Checked:** a sheet of every kind at three speeds and one glancing hit; 50 things at once inside the budget.

### Stage 3. The street answers

**Seen:** traffic goes round what lies there, people jump clear, gather, call the police; crews clear up; the save remembers.

- **Files:** `Traffic.cpp`, `LaneRider.*`, `CityServiceDrive.cpp`, `StreetScenes.*`, `Minds*`, `CityPoliceLaw.*`, `Roads.*`, new `StreetMend.*`.
- **Checked:** a post across a one-lane street: traffic flows again within 60 s, in 20 seeds; save, load, same picture.

### Stage 4. Every vehicle

**Seen:** a rammed traffic car takes a lamp with it; buses push bins; motorcycles; people and falling bodies meet things; the player shoves a bin on foot.

- **Files:** `Traffic.*`, `BodyWorld.*`, `StreetHit.*`, `CrashCar.*`. After the vehicle branches are in main.

### Stage 5. Tall and held up

**Seen:** sheds come down bay by bay, stalls and canopies collapse, wire poles hang in their wires, fences open one bay at a time, young trees snap, railings let a car into the river.

- **Files:** sheds in `NyStreetFronts.cpp`, `KingsStreets.cpp`, fence makers, the tree system.
- **Checked:** a shed of 26 m with one, two, three posts out; nothing left hanging in the air.

### Stage 6. Parks, shore, Kings, Queens, seasons, events

**Seen:** the rest of the list. Shared makers (`nykit::lampPost`, `bench`, `rail`) cover much of it at once. Then gravestones, beaches, yards, snowmen, fairs.

- **Files:** by district, so sessions can share it out.

### Stage 7. The old scenes

The Village and Times Square move to the same system; Breakable and Loose are removed.

### 6.1 What can run side by side

| After | At the same time |
|---|---|
| now, beside stage 1 | sounds by material; sparks, papers and water (own files, called by nobody yet) |
| stage 1 | stage 2 and stage 3 |
| stages 2 and 3 | stage 5; stage 6 in up to three sessions: parks and shore, Kings, Queens |
| vehicle branches merged | stage 4 |

### 6.2 Other sessions' work

- **Vehicles**: `cars/common`, `claude/car-ride-72d5a7`, `claude/car-bike-cdb18f` (local, not pushed) change `Chassis.*`, `CarPlay.*`, `Traffic.*`, `Renderer.*` and `main.cpp`. Stage 1 keeps out of
  `Chassis.*` and `Traffic.*` and makes small changes in the other three.
- **Relief** (`claude/ny-relief-a2e9a3`) needs `Roads.*`, `Traffic.*` and `LaneRider.cpp`: stage 3 comes after it or is agreed with it.
- **People, faces, textures**: no common files in stages 1 and 2.

## 7. Not known yet

- The force that snaps a hydrant, and whether New York's lamp posts are meant to break away. Both are guesses that decide how they feel.
- The frame time of stage 1 in ms on a computer nobody else uses.
- How thick each tree's trunk is: the data has height and crown only as far as was read.
- Counts marked "~" are estimates.
