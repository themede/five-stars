# Inventory of the older scenes: what stands there and what a car does to it

Read from the code of `the repository root` (commit 8c770c9). Nothing was built or
run: every "what happens" below is from reading, not from a test. Paths are relative to that folder. `m.cpp` = `src/main.cpp`.

## 0. Words and scenes

- **Scene choice** m.cpp:965-975. New York is the default. Village = `-village`, `-town`, `-sea`, `-vault`, `-wreck` or picked in the
  menu. Times Square = `-times` or picked. `bigCity` = Times or New York (m.cpp:975).
- **"Yard" and "Greenwich Village" are ONE scene.** The yard (`!bigCity`) stands round the origin, the Village south of it.
- **One box = one index in four parallel lists**: `props` (drawn), `obstacles` (people, AABB), `carBlocks` (player's car and
  debris, AABB), `TestWorld world.boxes` (bullets, camera, AABB). m.cpp:1326-1333, 1365-1369. In the table "all 3" = obstacles +
  carBlocks + TestWorld.
- All sizes are HALF sizes x / y / z in metres. Collision ignores yaw (`src/world/City.h:28`, "collision stays AABB").
- **wall** = immovable. Old chassis: bounces with restitution 0.12 (`src/vehicle/Chassis.cpp:1602-1605`), damage reported above 120 J
  (1609). `-newcar` (CrashCar): a rigid static shape; a thin upright box becomes a round capsule (`src/game/CrashCar.cpp:24-27, 94-96`).
- **none** = no solid at all: the car drives through it.
- "batched" = the visible thing is baked into a static merged mesh (`src/world/CityRender.cpp:380-395`); it cannot be moved alone.
- "StreetProps" = instanced model that follows the prop's matrix (`src/world/StreetPropsRender.cpp:209-`): it CAN be moved and tilted.

---

## Part 1. Inventory

### 1A. Yard (Village scene only, `!bigCity`)

| # | kind | scene | made at | drawn as | solid today | hit by a car | count | half size m | mass in code | remarks |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | cabin (tall crate) | yard | m.cpp:1151 | StreetProps `cabin` (StreetProps.cpp:153) | all 3 | `LooseWorld` | 1 | .60/1.20/.60 | derived 214 kg | `yardCrate` rule m.cpp:1406 |
| 2 | wide crate | yard | m.cpp:1152 | `crate_wide` | all 3 | `LooseWorld` | 1 | 1.2/.6/1.2 | derived, clamped 260 | |
| 3 | big crate | yard | m.cpp:1156 | `crate_big` | all 3 | `LooseWorld` | 1 | 1/1/1 | derived, clamped 260 | |
| 4 | deck (low platform) | yard | m.cpp:1157 | `deck` | all 3 | `LooseWorld` | 1 | 2/.25/2 | derived, clamped 260 | half.y .25 escapes the "roof" rule |
| 5 | concrete pillars a, b, c | yard | m.cpp:1153, 1155, 1158 | `pillar_a/b/c` | all 3 | wall | 3 | .5/1.8/.5; .8/2.4/.8; .6/1.6/.6 | - | too tall for looksMovable |
| 6 | canopy (small roof) | yard | m.cpp:1154 | `canopy` | all 3 | wall | 1 | 1.5/.15/1.5 at y 1.9 | - | hangs in the air once its posts are knocked away |
| 7 | canopy posts | yard | m.cpp:1159-1160 | `post_heavy` | all 3 | `LooseWorld` | 2 | .2/.9/.2 | derived 17.9 kg | see 6 |
| 8 | crate | plaza | m.cpp:1192 | `crate` | all 3 | `LooseWorld` | 1 | .38 cube | 28 | |
| 9 | cardboard box | plaza | m.cpp:1193 | `cardboard` | all 3 | `LooseWorld` | 1 | .28 cube | 16 | |
| 10 | barrel | plaza | m.cpp:1194 | `barrel` | all 3 | `LooseWorld` | 1 | .22/.46/.22 | 44 | simulated as a box: never rolls |
| 11 | wheelie bin | plaza | m.cpp:1195 | `wheelie` | all 3 | `LooseWorld` | 1 | .32/.52/.32 | 55 | |
| 12 | milk crate | plaza | m.cpp:1196 | `milk_crate` | all 3 | `LooseWorld` | 1 | .22 cube | 12 | |
| 13 | small dumpster | plaza | m.cpp:1197 | `dumpster` | all 3 | `LooseWorld` | 1 | .55/.42/.40 | 95 | |
| 14 | traffic cone | plaza | m.cpp:1198-1199 | `cone` | all 3 | `LooseWorld` | 2 | .12/.18/.12 | 4 | |
| 15 | plank fence bay | yard z=15 | m.cpp:1239-1241 | `fence_plank` | all 3 | `BreakableWorld` plank | 6 | 1.0/.62/.06 | density: 155 kg, 12 chunks | strength derived 26.8 kJ |
| 16 | timber fence post | yard z=15 | m.cpp:1242-1244 | `fence_timber_post` | all 3 | `BreakableWorld` wood | 5 | .07/.80/.07 | 19 kg, 4 chunks | 4.7 kJ |
| 17 | guard rail | yard z=-14 | m.cpp:1245-1247 | `guardrail` | all 3 | `BreakableWorld` metal | 3 | 1.55/.22/.07 | 1489 kg (solid steel), 4 chunks of 372 kg | health SET 55 kJ |
| 18 | brick pier | yard z=-14 | m.cpp:1248-1249 | `brick_pier` | all 3 | `BreakableWorld` brick | 2 | .22/.95/.22 | 699 kg, 16 chunks | health SET 90 kJ |
| 19 | concrete block | yard z=9 | m.cpp:1250-1251 | `concrete_block` | all 3 | `BreakableWorld` concrete | 2 | .55 cube | 3194 kg, 18 chunks | 3.46 MJ: in practice a wall |
| 20 | yard lamp posts (6 spots, 4 low washes) | yard ring | m.cpp:1303-1315 | batched `lantern` (CityRender.cpp:294-309, 385) | **none** | none | 10 | post .063, y 4.6 (spots) / 0.7 | - | visible iron posts with no collision |
| 21 | test boxes `-box x,z,w,h,d[,kg]` | ANY scene | m.cpp:1213-1228 | cube | all 3 | kg>0: `LooseWorld`, else wall | by flag | by flag | as given | the only way to get a loose thing into New York or Times today |
| 22 | `-wallyard` wall, `-dropdemo` ledge | any | m.cpp:1170-1173; 1281-1291 | cube | all 3 (ledge: not people) | wall | 0-1 | by flag | - | test only (`src/game/WallYard.h`) |

### 1B. Models with no box (Village only)

`StreetProps::streetDecor()` `src/world/StreetProps.cpp:211-232`, added at m.cpp:3058-3060. Header says "A thing nobody bumps into yet ...
`half` is the box it would need" (`StreetProps.h:97-99`). All: solid **none**, car passes through, no mass, StreetProps decor instance.

| # | kind | made at (StreetProps.cpp) | count | half size it would need |
|---|---|---|---|---|
| 23 | street name sign | 213-214 | 2 | .06/1.45/.06 |
| 24 | parking sign | 215-216 | 2 | .06/1.15/.06 |
| 25 | letter box | 217 | 1 | .25/.625/.25 |
| 26 | pay phone | 218 | 1 | .40/1.05/.20 |
| 27 | bicycle rack | 219-220 | 2 | .88/.50/.30 |
| 28 | bollard | 221-223 | 3 | .15/.45/.15 |
| 29 | pallet (two stacked) | 224-225 | 2 | .60/.07/.50 |
| 30 | small crate | 226 | 1 | .28 cube |
| 31 | jersey barrier | 227-228 | 2 | 1.0/.40/.30 |
| 32 | chain link panel | 229-230 | 2 | 1.2/.90/.05 |

`addDecor` returns an index but `place()` works on props only (`StreetProps.h:120, 127`): decor cannot be moved after it is added.

### 1C. Greenwich Village, `src/world/City.cpp`

| # | kind | made at | drawn as | solid today | hit by a car | count | half size m | mass | remarks |
|---|---|---|---|---|---|---|---|---|---|
| 33 | park / street lamp | addLampPost 105-111, called 505-529 | batched `lantern` | all 3, THREE boxes each | wall | 16 | post .07/1.55/.07; cap .22/.10/.22 y 3.20; head .16/.14/.16 y 3.42 | - | light is a separate list (`m_lamps`), goes on shining. The `lamp_park` model rule never fires (batched is skipped, StreetProps.h:180) |
| 34 | bench: seat | 351-359 | StreetProps `bench` | all 3 | `LooseWorld` | 6 | 1.20/.26/.30 | derived 46.4 kg | |
| 35 | bench: back | 353-354 | undrawn part (StreetProps.cpp:121) | all 3 | **wall** | 6 | 1.20/.16/.08 y .52 | - | fails looksMovable ("roof" rule); an invisible wall stays when the bench is gone |
| 36 | chess table | 362-364 | `chess_table` | all 3 | wall | 3 | .70/.38/.70 | - | |
| 37 | stool | 365-366 | `stool` | all 3 | `LooseWorld` | 6 | .22 cube | derived 5.3 kg | |
| 38 | statue on a plinth | 370-373 | cubes | all 3 | wall | 1 (4 boxes) | plinth .90/.95/.90 | - | |
| 39 | Washington arch | 303-326 | cubes + batched `park()` | all 3 | wall | 1 (16 boxes) | piers .88/5.75/.82 | - | |
| 40 | arch wing walls | 329-330 | cubes | all 3 | wall | 2 | 8.2/.55/.28 | - | |
| 41 | fountain | 334-349 | batched rim + cubes | all 3 | wall | 1 (28 boxes) | rim .85/.36/.32 | - | the jet is a solid box, no particles |
| 42 | park fence post | 382-396 | `fence_post` | all 3 | wall | 52 | .06/.95/.06 | - | |
| 43 | park fence rails | 401-404 | undrawn part | all 3 | wall | 56 | .04/.04/1.55 y .55, .92 | - | |
| 44 | park fence kerb = the drawn iron panel | 405-406, 411-413 | `fence_panel` | all 3 | wall | 50 (28 + 22) | .18/.16/1.55; 1.50/.16/.18 | - | along x there are no rail boxes, only the kerb |
| 45 | hydrant | 467-470, 485-488 | `hydrant` | all 3, two boxes | wall | 4 | .14/.42/.14 + cap .10/.08/.10 | - | |
| 46 | litter bin | 471-473, 489-492 | `bin` | all 3 | wall | 4 | .28/.48/.28 | - | Metal, so the bench rule misses it |
| 47 | newspaper box | 474-476, 493-494 | `newsbox` | all 3 | wall | 2 | .22/.55/.32 | - | |
| 48 | parking meter | 477-480, 495-498 | `meter` | all 3, two boxes | wall | 4 | .04/.55/.04 + head .10/.12/.08 | - | |
| 49 | planter | 481-483, 499-502 | `planter` | all 3 | wall | 4 | .55/.32/.55 | - | |
| 50 | park trees | 545-568 | Vegetation / CityTrees | **none** | none | rule: rings of 14 and 18 minus \|x\|<4.2, + 4 + 10, minus those on paths | height 4.2-5.3, crown 1.15-1.3 | - | cars and people walk through the trunk |
| 51 | street trees in pits | m.cpp:2421-2434 | same | **none** | none | one per `RoadsLayout::pits` pit not near a lamp or a sign | height 4.3-5.35, every 5th 2.2 | - | |
| 52 | scattered plants | m.cpp:2405 `populate(spawn, 85 m)` | same | none | none | up to `maxPlants` 520 | - | - | |
| 53 | hedges, grass | 570-590 | same | none (wind only, `Vegetation.cpp:186-207`) | none | 4 + 8 hedges, 22 + 16 tufts | hedge 1.0 high, .45 | - | |
| 54 | brownstone houses | 113-232, calls 417-464 | CityHouses / batched | all 3 | wall | 45 | about 6/6/5.5 | - | |
| 55 | stoops, areaways, iron stoop rails, chimneys | 143-145, 175-203 | with the house | all 3 | wall | per house; rails on `detail` ones | stoop 1.15/.38/1.0; rail .05/.06/.95; rail post .05/.55/.05 | - | |
| 56 | fire escapes | 205-217 | with the house | all 3 | wall (above 3.4 m) | odd variants with detail, up to 3 floors | 1.15/.06/.55 | - | |
| 57 | windows, shop glass | 153-171, 219-225 | with the house | all 3, Surface::Glass | wall, **never breaks** | 4-9 a house | .42/.62/.10; shop .95/.85/.08 | - | |
| 58 | awnings, doors | 147-150, 226-229 | with the house | all 3 | wall | per house | awning 1.05/.08/.55 | - | |
| 59 | college block (columns, portico, roof tank), church | 234-275, 277-297 | cubes + batched | all 3 | wall | 1 + 1 | column .28/3.1/.28 | - | |

### 1D. Times Square, `src/world/TimesSquare.cpp`

Everything is batched and has one box (`fixture` lambda 122-128); Surface Metal, benches Wood. **Nothing here is loose or breakable, no
mass anywhere.** Drawn by `StreetFurniture.inl` through `CityRender.cpp:386`.

| # | kind | made at | solid today | hit by a car | count | half size m | remarks |
|---|---|---|---|---|---|---|---|
| 60 | street lamp | 324-331, garden 274-276 | all 3, three boxes | wall | 51 + 4 | as 33 | light in `m_lamps`, independent |
| 61 | bench | 255, 272 | all 3 | wall | 10 + 4 | 1.27/.435/.35 | Wood, but half.y .435 > .40: the bench rule misses it |
| 62 | tree bed (planter with a sapling) | 252-254 | all 3 (bed) | wall | 10 | .78/.285/.78 | the sapling has no solid |
| 63 | garden tree | 262-267 | all 3 (trunk) | wall | 8 | trunk .20/.95/.20 | trunk box is only 1.9 m high |
| 64 | flower box | 273 | all 3 | wall | 4 | 1.12/.245/.40 | |
| 65 | hedges, grass | 268-271 | none | none | 24, 36 | - | |
| 66 | food cart | 281-284 | all 3 | wall | 4 | 1.20/.79/.62 | |
| 67 | news stand | 285-287 | all 3 | wall | 3 | 1.57/1.32/.85 | |
| 68 | subway entrance | 288-289 | all 3 | wall | 2 | 1.32/.61/2.1 | |
| 69 | cafe set (table, 2 chairs, parasol) | 290-294 | all 3, ONE box | wall | 9 | 1.19/.42/.52 | parasol drawn to about 2.9 m, box ends at .84 |
| 70 | bicycle rack with 2 bicycles | 295-296 | all 3, one box | wall | 3 | 1.12/.54/.74 | |
| 71 | sign post | 297-303 | all 3 | wall | 8 | .095/1.725/.095 | |
| 72 | bollard | 304-311 | all 3 | wall | 42 | .12/.445/.12 | |
| 73 | hydrant | 318-319 | all 3 | wall | 25 | .22/.425/.24 | |
| 74 | litter bin | 320 | all 3 | wall | 26 | .31/.49/.31 | |
| 75 | letter box | 321-322 | all 3 | wall | 9 | .35/.59/.31 | |
| 76 | grate, manhole cover | 316-317 | none (flat) | none | 26 + 26 | - | |
| 77 | red steps and glass sides | 229-243 | all 3; treads not for people (m.cpp:1331) | wall | 16 treads + 16 glass + 1 back | glass .10/y/.50 | glass never breaks |
| 78 | screens | 129-136 | metal frame box, all 3 | wall | by building rule | 0.30 deep | picture only in `TimesScreens.cpp`, no damage state |
| 79 | theatre marquee and blade | 188-197 | all 3 | wall | one per theatre lot | blade .3/4.6/1.3 | |
| 80 | buildings, roof tanks, masts | 137-155, 200-216 | all 3 | wall | by rule | tank 2.05/4.05/2.05 | |

### 1E. Roads and highways (all scenes)

| # | kind | made at | drawn as | solid today | hit by a car | count | size | remarks |
|---|---|---|---|---|---|---|---|---|
| 81 | traffic light on a pole | `src/world/Roads.cpp:221-236` (one per incoming approach of a signalled junction; signalled = 3+ legs, some link with 2+ lanes one way, 194-203) | `RoadsRender.cpp:201-216` mesh, one draw call per pole with its own matrix, 265-299 | **none in any scene** (`m_heads` is only read by RoadsRender) | **none: cars drive through it** | Village 14 heads on 4 junctions, Times 91 heads on 48 (computed from the road tables City.cpp:631-673, TimesSquare.cpp:20-50) | pole .054/1.70/.054, foot .117/.27/.117, housing .229/.61/.148 at y 3.55 | easiest thing to tilt: it already has a matrix per instance |
| 82 | second set of signals (pole, arm, head, pedestrian head, button, cabinet) | `RoadsLayout.cpp:1050-1171`, kinds `RoadsLayout.h:89-96` | **not drawn** | none | none | filled for the Village | - | dead data; nobody reads `RoadsLayout::signals` |
| 83 | road markings, kerbs, lids, drains | RoadsRender / RoadsVisual | flat meshes, decals | none | none | - | - | nothing physical |
| 84 | highway pier, cap, embankment, slab | `Highway.cpp:268-342` | HighwayRender | New York pool (part 2.5) | wall (slab: driven on) | New York ONLY: Village and Times have no fast links | pier .50 or .62 square, one bent per about 24 m | |
| 85 | highway parapet with a steel tube | `Highway.cpp:343-348`; drawn `HighwayRender.cpp:81-94` | batched per chunk | people and bullets only (`rail`, m.cpp:3340); cars: `Decks::hold` 351-397 | pushed back by position, never breaks | New York only | .12 thick, .95 high | no gantries exist in Highway* |
| 86 | highway lamp mast | drawn `HighwayRender.cpp:124-141`; lights NewYork.cpp:1260-1267 | batched | **none** | none | every 7th point of a median strip above 1 m | 9 m, .10 radius | New York only |

No scaffold exists in the old scenes (only an incident prop in New York, `src/game/IncidentsThings.cpp`, `scaffold`). `Sidewalks.*` is
a walking graph, `Terrain.*` only paints the ground round solids and trees (`Terrain.h:70-73`), `StandOn.h` treats boxes, crates and cars
as floors, `StandTops` is a static grid used in New York only (m.cpp:5179).

**86 rows of kinds.** Loose in the Village: 6 yard + 8 plaza + 6 bench seats + 6 stools = **26**. Breakable: **18**. Times Square 0 / 0. New York 0 / 0.

---

## Part 2. How it works today

### 2.1 What becomes loose, and with what mass (m.cpp:1397-1411)

- `p.breakable >= 0`: skipped (1401). `p.mass > 0`: loose with exactly that mass (1402-1405).
- Else loose only if `i < yardN && looksMovable(half)` (yard crate) or `surface == Wood && looksMovable(half) && half.y <= 0.40` (bench)
  (1406-1410), mass 0 = derived.
- `looksMovable` `src/game/Objects.h:52-61`: volume .015-8.5 m3, height .26-2.55 m, not "a post" (min half < .11 and higher than .70),
  not "a roof" (half.y < .20 and longer than 2.2).
- Derived mass `Objects.cpp:17-22`: 62 kg/m3 of the box, clamped 4..260 kg.
- Added as a `DebrisPiece`: restitution .18, friction .64, `life 0` (for ever), `pinned`, asleep, rotation identity (`Objects.cpp:45-77`).

### 2.2 What breaks, and on what energy

- Only `barrierSpecs` m.cpp:1235-1278, only `!bigCity`, 18 pieces. Strength = set health or J/m3 times volume (`Breakable.cpp:36-45`,
  table 8-17). `BreakableWorld` holds a damage sum: many small hits add up (`barrierHit` 328-341, `damageItem` 173-220).
- When it breaks: `shatterInner` 354-430 buries the solid at once through `dropBarrier` (m.cpp:412-428: `gone = true`, three lists moved
  to y -1000), then throws at most 4 chunks per axis and 24 in all, burst at most 11 m/s, life 26 s.
- Neighbours within .42 m take a share (`spreadFrom` 222-284); a beam whose last post fell drops (269-283); flying chunks of 55 J and more
  hit other breakables (`applyDebrisStrikes` 432-491); a damaged one leans and falls by itself (`update` 493-523).

### 2.3 How a car asks

- Contract `IBarrier::barrierHit` (`src/vehicle/Chassis.h:250-267`): returns joules eaten, or a negative number = "I stand, bounce off me".
  Both worlds are joined by `BarrierFork worldHit` (m.cpp:1445-1447), given to the car at m.cpp:1805.
- Old chassis: asked BEFORE the contact is resolved, if the energy is above 4 J (`Chassis.cpp:1571-1600`).
- `-newcar`: asked once a frame on the predicted position (`CrashCar.cpp:138-190`), the lattice cannot ask.
- `LooseWorld::barrierHit` (`Objects.cpp:396-420`) ALWAYS gives way above 1 J, whatever the mass, throws the piece (`throwPiece`
  284-299, plus up to 3.5 m/s upwards) and returns the inelastic loss.
- Traffic cars: loose things are handed to them as movable circles each frame (m.cpp:5528-5542, `Traffic.cpp:1353-1374`), the hit comes
  back through m.cpp:5649-5655. **Traffic knows no static box and no breakable at all**: it only keeps to its lanes.

### 2.4 How pieces are drawn, reset, saved; pool sizes

- Chunks: every piece is a plain tinted box, `drawDebris` m.cpp:8976-8995. Car panels (`meshId >= 0`) are drawn by CarPlay, pinned
  things are drawn as their prop.
- A loose prop is drawn through its own prop: matrix = scale * piece matrix (m.cpp:5743-5748) -> StreetProps model
  (m.cpp:9084-9085) or cube (9146-). So a model tumbles correctly.
- Reset: key G or the dev panel, m.cpp:4861-4893 (car repaired, `barriers.reset`, `debris.clear`, gone props restored, `loose.reset` back to home
  marks, nav stamped again).
- Saved: **no**. `Save.h/.cpp` and `SaveSlots.*` have no field for crates, barriers or debris, and the save block m.cpp:3720-3741 writes none.
- Pools: debris **384** pieces shared by crates, chunks, glass and car parts (m.cpp:1378; class default 256, `Debris.h:100`); **48** wreckage
  slots so that lying pieces are solid (m.cpp:1414-1424, `Objects.cpp:217-246`); **40** moving hulls (m.cpp:5677); **64** shelters (5798);
  New York **2000** solid slots, of which 64 for events (`NewYork.h:31`, m.cpp:1431-1438). Full debris pool: oldest sleeping
  unpinned goes first, then the oldest unpinned, then -1 (`Debris.cpp:100-136`).

### 2.5 New York: does any of this apply?

- **No loose and no breakable thing is registered there.** `City::buildNewYork` (`NewYork.cpp:1282-1291`) makes no boxes, so `props` is
  empty; `barrierSpecs` and the extras are behind `!bigCity`. The machinery itself runs: the debris pool, the 48 wreckage slots and
  the hulls work, so torn car parts lie and are solid. `-box ...,kg` puts a real loose box there (m.cpp:1213-1228).
- Solids are streamed. `solidsNear` (`NewYork.cpp:1314-1366`) collects within 95 m: block boxes marked `solid`; tree trunks half .17/1.5/.17
  (1328-1330); fixtures Bench, Hydrant .22/.42/.24, Bin, Mailbox, Newsstand, Cart (1331-1345; every other kind, e.g. Cafe,
  BikeRack, Signpost, Bollard: no solid here); lamps half .09, y/2, .09 (1346-1349); decks; landmarks; `m_extra`. Nearest first.
- m.cpp:3320-3348, called each frame at 5180, does work only after 14 m of movement:

```cpp
auto refreshPool = [&](const Vec3& at) {
    if (!newYork || lengthXZ(at - poolAt) < 14.0f) return;
    poolAt = at;
    nyc.solidsNear(at, nyc.cfg.solidLoad, poolNear);
    // ... + home furniture, curb cars (45 m), towers, seasons, inserted in front
    const Vec3 nowhere(0.0f, -1000.0f, 0.0f);
    for (int i = 0; i < poolSlots - kEventSlots; ++i) {          // the last are the events'
        const size_t k = (size_t)(poolBase + i);
        const bool have = i < (int)poolNear.size();
        const NewYork::Solid s = have ? poolNear[(size_t)i]
                                      : NewYork::Solid{ nowhere, Vec3(), Surface::Stone, false };
        obstacles[k] = Obstacle{ s.center, s.half, s.deck };
        // The car rides decks and is held by rails; Decks knows both exactly.
        carBlocks[k] = s.deck || s.rail ? SolidBox{ nowhere, Vec3() } : SolidBox{ s.center, s.half };
        world.boxes[k].mn = s.center - s.half;
        world.boxes[k].mx = s.center + s.half;
        world.boxes[k].surface = s.surface;
    }
    nav.init(at - Vec3(180, 0, 180), 2.0f, 180, 180);  // and every obstacle stamped again
};
```

- The last 64 slots are rewritten EVERY frame for events, scenes and the underground (m.cpp:3359-3377, called at 8613).
- Slot numbers are not stable: a lamp has another slot after every refresh. `Solid` has no id and no kind.

### 2.6 Lamp, tree, hydrant hit by the player's car

| | Village + yard | Times Square | New York |
|---|---|---|---|
| street lamp | wall, stands for ever, light stays on; the 10 yard lamps are driven through | wall, light stays on | wall (.09 post), light stays on; highway masts are driven through |
| tree | driven through, all of them | garden trunks: wall; saplings in beds: the bed is the wall | wall (.17 trunk, 3 m) |
| hydrant | wall | wall | wall |
| traffic light | driven through | driven through | driven through |

The lights come from separate lists (`lamps` m.cpp:1299-1317, drawn 8101-8135) that know nothing of the props.

### 2.7 Effects that exist and could be reused

- **Water jet: yes, in New York's scene systems only.** `EventThing::Jet` + `EventThing::SplashRing`: the incident `BurstHydrant` (3.6 m
  fountain, puffs, sound `V::Steam`, can be closed with a key; `src/game/IncidentsWorks.cpp:8-69`, model `BrokenHydrant`
  `IncidentsThings.cpp:337`); the firemen's yearly hydrant test (bow of water, `CityPoliceFire.cpp:10-61`); fire hoses
  (`CityEventsTrouble.cpp:20-31`); a static open hydrant mesh in summer (`NySeasonsSummer.cpp:33-`). None is started by a car hit, and none
  runs in the Village or Times (drawn under `if (newYork)`, m.cpp:9303-9317).
- **Splash parcels in any scene**: `SplashFx` (`src/world/SplashFx.h`), litres thrown by wheels and shoes, up to 3600 parcels; it takes `WaterHit`s
  from `StreetWater`, a hydrant could push the same.
- **Sparks: none for impacts.** The word appears only as decoration (a welder in `KingsInMove.cpp:327, 493`, fireworks `NyEventThingsSky.cpp:12`).
  The car draws only rubber marks and smoke (`CarPlay.cpp:811-848`), bullets draw debug lines.
- **Lamp goes dark: only by area.** The power-cut event fills `events.scene().dark` rectangles (`CityEvents.h:121`,
  `CityEventsTrouble.cpp:397-406`) and the lamp loop skips lamps inside (`cutOff`, m.cpp:8107-8110, 8121). That is a ready hook for a per-lamp
  "broken" flag. The glowing head is another drawing path. The car's own lamps do break (`VehicleDamage.cpp:371`).
- **Fire** `src/world/Fire.h`: a 64 x 64 field of 1.5 m cells round the player (m.cpp:634-653). Fuel comes from the GROUND under the cell
  (lawn, dirt, wood, sand; m.cpp:610-618), from explosions and from a burning car's petrol (5255-5259, 7413-7415). **Props do not burn**, and the
  flames are drawn only in the debug view (m.cpp:9349-9363).
- **A second prop system, not used by the game**: `src/phys/PropDef.*`, `Prop.*`, `Break.*`, `Shatter.h`: pieces and bonds, a bond to the ground holds
  up to tension / shear / moment / energy, then lets go or `hangs` like a hinge. Ready definitions (`PropDef.cpp:949-954`): crate, fence_bay,
  fence_run, picket_fence, bench, chair, table, door, cardboard_box, plastic_barrier, brick_wall, concrete_block, pallet, window,
  window_tempered, window_laminated. No lamp, hydrant, sign or tree. Only `tests/phys_*` and `tests/view` include it; m.cpp does not.

---

## Part 3. Limits and traps

### Energy numbers
- Benchmark in the comment `Breakable.cpp:6-7`: 1.5 t at 30 km/h is about 52 kJ and must flatten a fence, fold a rail and lose to concrete.
- J/m3 / density kg/m3 (`Breakable.cpp:10-16`): wood 150k/620, plank 90k/520, glass 26k/2500, plastic 120k/1100, metal 900k/7800, brick 900k/1900,
  concrete 2.6M/2400. Volume is that of the box: a hollow pole or thin sheet comes out far too strong and heavy (guard rail: 1489 kg).
- Car asks above 4 J, loose answers above 1 J, bullet moves a crate from 12 J (`Objects.cpp:556`), blast from 40 J (585), a flying piece knocks a
  person down from 80 J (m.cpp:6630), chunk strikes a breakable from 55 J, explosion = 1100 J per damage point (m.cpp:7405).
- **LooseWorld has no "holds up to" threshold.** A lamp put in as loose would fall from a 4 J nudge or a person's shoulder. An anchored thing needs
  BreakableWorld-like strength first and a loose piece afterwards; neither class does both.
- A breakable does not fall over as one body: it leans, then turns into up to 24 boxes. There is no "whole pole falls" today.

### Contact solver (`src/damage/Debris.cpp`)
- **Only the piece's own 8 corners are tested**, against ground, boxes and hulls (`hitSolid` 189-209, `hitHull` 225-247, ground 343-351).
  A long pole hit in the middle by a car, or lying across a kerb or bonnet, has no contact there and sinks in. Biggest problem for poles and trees.
- One pass over the contacts, no warm start; penetration is moved out by .55 per step (257); no bounce below .9 m/s (284): stacks are soft.
- Step 1/120 s, at most 8 per frame (563): below 15 fps the step grows and thin things tunnel. CrashCar: 8 steps of 1/240 (`CrashCar.cpp:15-16`),
  below 30 fps its time runs slow.
- Sleep: motion under .30 for .35 s (371-380), never on a moving hull. A sleeping piece whose support is removed is not woken (wake: hulls 534-552, wind 581-583,
  water 573-576, contact with another piece 510-512).
- Everything is a box: barrels, cones and poles do not roll.

### Cost
- Each awake piece loops over ALL `carBlocks` in every sub step (357-360): in New York 2000+ boxes x 8 steps x pieces. Pieces against pieces is O(n2)
  (`collidePieces`, 391-517).
- `LooseWorld::indexOfProp` is a linear search (`Objects.cpp:122-126`) and is asked for every obstacle every frame (m.cpp:5530-5531): obstacles x loose.
- While any loose thing is awake the whole nav grid is reset and every obstacle stamped, each frame (m.cpp:5850-5859).

### Data traps
- **`refreshPool` rewrites slots from static city data.** A thing knocked down in New York stands up again after 14 m unless the
  "is down" state is kept outside and filtered in `solidsNear` / `refreshPool`. An index into `carBlocks` is no identity there.
- `-newcar` in New York: `CrashCar::syncBlocks` fixes the kind of shape when it first sees a slot; line 106 moves only Box shapes. A slot first seen as a post
  (capsule) is later enabled at its OLD place. Read from code, not tried. `m_static.build()` runs on any change (109): a rolling crate rebuilds each frame.
- A tilted long thing in the three lists is its AABB (`Objects.cpp:181-193`): a pole lying at 45 degrees is a square metres wide for cars and people.
- Yaw is lost: `loose.add` starts from identity (57) and the prop matrix is overwritten (m.cpp:5748). The two benches with yaw 90 degrees (City.cpp:359) turn
  as soon as the scene runs. Their collision box was never turned either.
- One thing = several boxes: lamp 3, hydrant 2, meter 2, bench 2, fence bay 3-4. They must go together; the bench back already stays behind (row 35).
- Batched things (all of Times Square, all lamps) sit in merged static meshes: to move one, it has to be left out of the batch and drawn alone.
- `streetDecor` has no prop index: no matrix to move, no list entry.
- Shadow pass of un-owned props uses `p.world`, not the leaning matrix (m.cpp:9037 against 9149).
- Times Square cab hull: `hullCar[]` stays 0 for it (m.cpp:5696-5702), so what debris does to the cab is given to `traffic.car(0)` (5719-5736).
- A blow into the hull above 450 J dents the player's car (m.cpp:5713-5716), and a traffic car above 9000 J is wrecked (5735-5736): heavy falling poles will do both.
- Rain shelters, keep-outs of plants, terrain, tree crowns and `StandTops` (`NewYork.cpp:1300-1312`) are built once from the boxes and do not follow a thing that fell.
- Hearing walls take the first 48 obstacles in list order and skip what `looksMovable` (m.cpp:7282-7290, 7893-7897).
