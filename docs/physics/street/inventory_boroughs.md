# Outdoor things a car could reach: Kings and Queens

Read from the code of worktree street-physics-d45ddb (nothing built or run). All paths are under `src/world/` unless said otherwise. Sizes in metres, w x d x h (along the street x across it x up). Box half sizes are x, y, z in the frame of the maker (right, up, out) unless the box is square. "Range" is the draw distance of the NyPatches square the thing is merged into. "solid" = a box pushed by `NyDetail::solid` (NyDetail.h:80). Every solid of both boroughs is an ordinary one: it stops cars. The `rail` flag (people and bullets only) is set nowhere in the boroughs, only by the decks (NewYork.cpp:1352).

Shared rules
- Merged patches: a thing has no identity. To knock one down, its triangles must be left out of the patch (or cut out of it) and its solid dropped. This is true of everything below except `CityFixture`, block `lamps`/`trees` and movers.
- `NyDetail::trees` get no collision of their own; block trees do (NewYork.cpp:1328-1330). A detail tree is solid only when the maker pushed a box next to it.
- Block lamp posts and block fixtures of BOTH boroughs run through the same lists as Manhattan: Queens blocks are appended to the kings list (NewYork.cpp:1257), drawn by NewYorkRender.cpp:98-118 and CityRender::bakeFixture, solids in NewYork::solidsNear (NewYork.cpp:1314-1366).
- `nystreet` street furniture (NyStreet.cpp:60, NyStreetKit.cpp:215) is laid only along `city.blocks()`, i.e. Manhattan. No Kerb/Wall item is ever placed in Kings or Queens; the boroughs have own makers.

---
# KINGS

## Kings: streets (kerbs of blocks, NewYork.cpp)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Street lamp, tall | NewYorkRender.cpp:98-107 (mast beam r .075 to lamp height + .5, foot box) | NewYork.cpp:980-985, avenue sides, from 11 m every 27 m, .55 from the kerb | block bake (Metal + glow) | .09, h/2, .09 Metal, NewYork.cpp:1346-1349 | ~300 of ~900 (230 street sides, 27-31 m spacing) | .34 x .34 x 7.1 | glow head, CityLamp 380 | single merged mast per block; foot box .17/.35/.17 is where it would shear |
| Street lamp, short (lantern) | CityRender::bakeLantern, called NewYorkRender.cpp:117 | same lines, other streets and all of works/quay blocks, every 31 m, lamp at 4.2 | block bake, near half only | same rule, .09 wide | ~600 | .3 x .3 x 4.5 | glow, CityLamp 210 | |
| Street tree | tree system (NyTree) | NewYork.cpp:986-991 every 8-11.5 m, .95 in; not on works blocks nor market sides | tree system | .17, 1.5, .17 Wood, NewYork.cpp:1328-1330 | ~1800 (side lengths / 9.75) | crown r 2.5-3.4, 8.5-12.5 high | - | no pit or guard drawn |
| Hydrant | CityRender::bakeFixture | NewYork.cpp:993, one per side at 7 m, .6 in | fixture | .22,.42,.24 Metal, NewYork.cpp:1335 | ~230 | .44 x .48 x .84 | - | kings hydrants also keep parked cars away (game/CurbCars.cpp) |
| Litter bin | CityRender::bakeFixture | NewYork.cpp:994 at 5 m on avenue/market sides, :996 second one at market | fixture | .31,.49,.31 Metal, :1336 | ~150 | .62 x .62 x .98 | - | |
| Newsstand | CityRender::bakeFixture | NewYork.cpp:997, market sides, 50 % | fixture | 1.57,1.32,.85 Metal, :1338 | ~13 | 3.1 x 1.7 x 2.6 | - | |
| Mailbox | CityRender::bakeFixture | NewYork.cpp:998, market sides, 60 % | fixture | .35,.59,.31 Metal, :1337 | ~16 | .7 x .62 x 1.2 | - | |
| Traffic light | RoadsRender.cpp:203-214 (`m_poleMesh`: pole, foot box, head) | Roads.cpp:221-235, one per signalled approach; signalled = 3+ legs and a wide road (Roads.cpp:203) | own mesh, instanced by RoadNet::drawSignals (RoadsRender.cpp:265) with lens discs | **none** | crossings on avenues, ~60-100 heads per borough (rough) | .46 x .35 x 4.2 | 3 lenses glow | same object as Manhattan; `RoadsLayout::placeSignals` (RoadsLayout.cpp:1050) lists richer poles, arms, cabinets but nothing draws that list |
| Parked car | NyCars models | game/CurbCars.cpp:41-75 along every link with `setParking` 2.05 (NewYork.cpp:157) both sides, 9 m off the ends, clear of hydrants | own system (CurbCars), driven by hour | own system: already wakes and moves (`m_awake`, `m_loose`) | hundreds; not derivable without running | 1.8 x 4-5 x 1.5 | glass, lamps | already physical, listed for completeness |
| Porch floor and steps (invisible) | - | NewYork.cpp:910-919 for Frame houses, 2.3 deep .54 high, steps .36/.18 | drawn by KingsHomes | Wood boxes | one set per frame house | w x 2.3 x .54 | - | masonry/wood fixed part of the house, not to be knocked |

No street-name signs, no parking meters, no bollards on kings kerbs: they do not exist in the code.

## Kings: parkway, wires, squares, courts (KingsStreets.cpp)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Mall tree | tree system | :38-39, both sides of the mall at x +-2.75, every 8.6 m | tree system | .2,1.5,.2 Wood | ~270 | 8-12 high | - | kerb of mall .16 is not a solid :27-29 |
| Mall bench | nykit::bench NyHarbourKit.h:146-161 | :41 | patch 80 m / 200 m | .92/.33 x .42 Wood (bench) | ~130 | 1.84 x .6 x .9 | - | cast ends, slats |
| Mall lamp post | nykit::lampPost NyHarbourKit.h:136-143 | :43, 4.0 m | patch 80/200 + detail lamp | .09,2.0,.09 Metal | ~45 | .3 x .3 x 4.3 | glow lantern, lamp 170 range 15 | cast iron |
| Flower bed (bulbs) | :44-48 | in the mall | patch | none | ~45 | low | - | drive over |
| **Wire pole** | :96-118 | every 28.5 m, south kerb .45 in, streets 0-12, from avenue 3 (k<9) or 1 (k>=9) to avenue 4 | patch 90/200 | .15,4.5,.15 Wood :109 | ~120 | arms 2.4 wide, 9.2 high, r .15 to .10 | insulators; transformer can on each third :111 | creosoted wood; wires to the next pole and service drops to houses (:112-125) are merged into the same patches: they must fall, snap or vanish with the pole |
| Bandstand | :149-163 | Ivy Square, 1 | patch | base two crossed boxes 4.6,.45,3.4 and 3.4,.45,4.6 Stone :151; 8 posts .1,1.5,.1 Metal :156; railing none | 1 | 9.2 x 9.2 x ~7 | bulbs, lamp | posts carry the roof: leave standing or treat as a building |
| Square tree | tree system | :169-170 | tree system | .22,1.5,.22 Wood | ~55 | - | - | |
| Square bench | nykit::bench | :175 | patch | as above | 8 | 1.84 x .6 x .9 | - | |
| Square lamp post | nykit::lampPost | :178, 4.2 m | patch + lamp | .09,2.1,.09 Metal | 4 | .3 x .3 x 4.5 | glow, lamp | |
| Flower clump | :176 | square | patch | none | ~20 | .6 high | - | |
| Basketball post | :197-201 | courts under the bridge road | patch 80/230 | .1,1.6,.1 Metal | 6 | board 1.8 x .1 x 1.06, 4 high; post 3.2 | - | hoop and net hang on it |
| Court tree | tree system | :209 | tree system | **none** (no matching solid) | 4 | - | - | drawn, a car goes through |
| Court bench | nykit::bench | :211 | patch | as above | 5 | - | - | |

## Kings: in front of and behind the houses (KingsHomes.cpp; near patches 56 m / 62 m)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Brownstone front fence with gate posts | `garden` :26-39 | every Brownstone house, .15 inside the building line, two runs beside the stoop | patch 56/62 | run half w,.5,.05 Metal, 2 per house :32-38 | 2 per brownstone (hundreds) | 1.5-2.5 long x 1.02, posts 1.2 | - | wrought iron in a stone foot |
| Clipped hedge | :44 | behind the fence | patch | none | ~1 of 2 gardens | w x .4 x .76 | - | |
| Garden bush, flowers | :45-49 | in the garden | patch | none | several per house | .5-.9 | - | drive over |
| Stone urn | :50 | in the garden | patch | none | part of the gardens | r .3 x .76 | - | cast stone, would tip |
| Dustbin | :53-54 | look%3==0, 2 per house | patch | **none** | 2 on a third of the houses | r .31 x .79 | - | zinc, lid; the first thing to fly |
| Porch posts and roof | `frameHouse` :82-108 | every wooden house | patch | posts none; balustrade hw,.42,.05 Wood :102 | 4 posts per house | posts 2.4 high | porch lamp glow | the roof is carried by them |
| Porch swing, chairs | :118-124 | on the porch (.54 up) | patch | none | 1-2 per wooden house | - | - | behind the balustrade |
| Front fence: pickets / hedge / low brick wall | :128-137 (three kinds, one switch) | wooden houses, on the building line | patch | **one box for all three** hw,.42,.1 Wood :137 | 2 runs per house | w x .1-.4 x ~.86 | - | pickets break, hedge bends, brick crumbles: the kind is not stored |
| Bush | :138 | before the porch | patch | none | 2-3 per house | r .5 | - | |
| Flagpole | :140 | look%6==0 | patch | none | 1 in 6 wooden houses | 5.5 high, r .03 | - | cloth flag |
| Entrance canopy of flats | `flatsDoor` :149-162 | each block of flats, from the door to the kerb | patch | **none** (4 brass posts) | one per flats entrance (tens) | 2.8 x 4.7 x 3.3 | name on the valance | cloth on a frame of brass tubes; the posts stand on the pavement |
| Urn with bush | :163-166 | beside the flats' door | patch | .3,.6,.3 Stone | 2 per entrance | .6 x .6 x 1.2 | - | |
| Low lawn rail | :168-169 | along the flats' front | patch | none | 2 runs per building | .56 high | - | iron hoops |
| Shop awning | `shopfront` :241-248 | Larkin Avenue shops | patch 56/78 | none | ~2 of 3 shops | w x 1.55 at 2.28-3.0 up | - | hung on the wall, no posts; a lorry's box can catch it |
| Hanging shop sign | :249-255 | shops | patch | none | per shop | 4-5 m up | text, some glow | out of a car's reach |
| Fruit crates on legs | :257-264 | goods 0 and 5: 6 trades of 24, up to 5 per shop | patch | **none** | ~5 on a quarter of the shops | .84 x .6 x .65 | - | wood boxes with fruit |
| Cafe table with 2 chairs | :265-271 | trades with coffee | patch | .75,.38,.3 Wood | 1 on some shops | 1.5 x .6 x .76 | - | one box for the group |
| A-board | :272 | look%7==0 | patch | none | 1 shop in 7 | .56 x .35 x .9 | text | |
| Loading dock of a loft | `lofts` :322-323 | every other bay | patch 80/150 | 1.7,.42,.7 Wood | many | 3.4 x 1.4 x .84 | - | fixed; canopy on rods 3.75 up |
| Guard stone | :325 | beside loft doors | patch | none | 2 per door | .3 x .3 x .6 | - | granite, should stop a car and does not |
| Back yard things: board fence 1.7, washing posts and clothes, shed 2.4x2.2x2.6, trees, bean beds, tin pool r 1.5, back steps | `yards` :359-406 | houses facing north or south, behind them | patch 64/110 | **none of it** | one yard each | - | - | enclosed by rows of houses; reached only through a gap in a row |

Over 4 m on kings houses: roof boards, chimneys, water tanks, hoists, cornices, fire escapes.

## Kings: waterfront, works (KingsWater.cpp, KingsBridge.cpp)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Mooring bollard | KingsWater.cpp:11-14 | :47 every 13 m on the quay, :341 dock sides, :345 | patch 80/190, dock 70/200 | .2,.32,.2 Metal | ~75 | r .27 x .66 | - | cast iron, should stay |
| Quay railing | nykit::rail NyHarbourKit.h:106-109 | :37-40, 11.7 m pieces | patch | 5.9,.54,.07 Metal | ~31 | 11.7 x .07 x 1.08 | - | breaking it lets a car into the water |
| Quay bench | nykit::bench | :41 | patch | bench | ~15 | 1.84 x .6 x .9 | - | |
| Quay lamp post | nykit::lampPost | :42 (4.3 m), :48 (4.6 m) | patch + lamp | .09,h/2,.09 Metal | ~30 | .3 x .3 x 4.6 | glow, lamp | |
| Plane tree | tree system | :53-58 | tree system | .2,1.5,.2 Wood | ~48 | - | - | |
| Monument: ship's screw, anchor | :65-89 | quay | patch | plinths 1.2,.7,1.2 and 2.2,.18,2.2 Stone :68-69 | 2 | ~3 x 3 x 3.5 | plate text | permanent |
| Market tent stall | `market` :162-189 | under the bridge road, x 2012-2142 every 6.4 m, two rows | patch 70/170 | only the table 2.2,.43,.55 Wood :179; **poles and tent none** | ~30 | 5.2 x 3.6 x 3.2 | - | 4 thin poles, cloth, a trestle table with fruit crates, pots or cloth |
| Market lamps on wires | :190-198 | 5 m up | patch | none | ~40 | - | glow, lamps | over a car |
| Gasholder | :239-264 | Gravel Basin | patch | crossed boxes :262 Metal | 2 | r 23 | - | permanent |
| Silos and conveyor trestle | :266-298 | basin | patch | silos 29.2,14,8.2 :276; trestle legs 1.6,2,1.6 Metal x4 :294 | 1 set | - | - | leg boxes are far fatter than the legs |
| Crane portal | :304-316 | dock side, 2 | patch; the turning top is a mover :461-522 | 8 legs 1.1,1.6,.45 Metal :311 | 2 | 13 high | lamp | permanent |
| Railway wagon, box | :321-331 | on the dock rails | patch | 6.1,2.0,1.4 Metal | 2 | 12.2 x 2.8 x 3.9 | number text | tons: a car stops |
| Flat wagon with pipes | :321-331 | | patch | 6.1,1.6,1.35 Metal | 1 | 12.2 x 2.8 x 3.2 | - | pipes could roll off |
| Floodlight mast | :347-354 | basin | patch + lamp | .18,5.5,.18 Metal | 7 | .4 x .4 x 11 | glow, lamp 620 | |
| Timber stack | :356-364 | basin | patch | 3.8,.18*layers+.1,1.95 Wood | 9 | 7.6 x 3.9 x 1.2-2.6 | - | 3-7 layers of boards |
| Scrap heap | :365-371 | basin | patch | 3.8,.4h,3.0 Metal | 5 | 7.6 x 6 x 2.2-4 | - | box is a block, the heap a cone |
| Oil drums | :372-376 | one group of 24 | patch | **one box** 8.2,.5,1.1 Metal | 24 | r .32 x 1.0 | - | must be 24 boxes to fly |
| Wire fence of the basin | :387-402 | 5 runs, posts every 5 m, two 8 m gate gaps | patch | **one box per run** half len,1.25,.05 Metal | 437 m, ~88 bays | 5 x .05 x 2.5 per bay | sign text | posts + mesh; needs a box per bay |
| Hull on a cradle | :406-446 | boatyard | patch 80/220 | 1.9,2.3,.8L Wood :442 | 4 | 4.2 x 19-27 x 5 | name | |
| Saw shop post | :447 | boatyard roof | patch | .16,2.2,.16 Wood | 6 | 4.4 high | - | carries a tin roof |
| Saw bench | :449-456 | boatyard | patch | 1.2,.45,.5 Wood | 6 | 2.4 x 1 x .9 | - | |
| Memorial arch pier, columns on pedestals | KingsBridge.cpp:125-204 | parkway z=194 | patch | piers :137 (2.0 or 1.15),6.8,2.6 Stone; outer pedestals r+.18,1.0,.5 :172-177; **inner columns none** | 1 arch | 14 high | text | permanent |
| Bridge abutments, highway columns | KingsBridge.cpp:78-108; Decks::solids | along the bridge road | patch | 4.4,..,1.75 Stone; bents Concrete | tens | - | - | permanent |

Barges, the tug (:212-237, :532-546) float: no car gets there.

## Kings: beach and fair (KingsBeach.cpp, KingsFair.cpp, KingsCoaster.cpp, KingsWheel.cpp)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Boardwalk | KingsBeach.cpp:44-47 | x 1932-2760, z -824..-800 | patch | one deck 1.2 high Wood | 1 | - | - | **only stairs lead up (:74-82): no car reaches what stands on it** unless it jumps |
| Boardwalk railing | nykit::rail | :83-97, 9 m pieces | patch 80/180 | 4.6,.54,.07 Metal | ~165 | 9 x .07 x 1.08 | - | |
| Boardwalk bench | nykit::bench | :104 every 13 m | patch | bench | ~62 | - | - | |
| Twin-globe lamp | :105-110 | boardwalk | patch + lamp | .12,2.4,.12 Metal | ~31 | 1 x .3 x 5 | 2 glow globes | |
| Shelter | :111-116 | boardwalk | patch | 4 posts .07,1.35,.07 Wood | ~7 | 7 x 3.8 x 3.4 | - | two benches in it |
| Drinking fountain, litter drum | :117 | boardwalk | patch | .28,.5,.28 Metal | ~9 | r .32 x 1.0 | - | |
| Coin telescope | :118 | boardwalk | patch | none | ~10 | .3 x .5 x 1.55 | - | |
| Beach umbrella | :129-147 | sand, 260 tries | patch 70/210 | none | ~165 | r 1.15 x 2.15 | - | cloth on a stick |
| Towel | :129-147 | sand | patch | none | ~250 | flat | - | |
| Deck chair pair | :148-152 | sand | patch | none | tens | .6 x .9 x .9 | - | |
| Lifeguard chair | :155-166 | sand | patch | .8,1.3,.8 Wood | 6 | 2 x 2 x 3.5, flag 5.4 | "GUARD" | |
| Rowing boat | :167-174 | sand | patch | .6,.3,2.0 Wood | 6 | 1.5 x 4.8 x .8 | - | |
| Volleyball net | :177-185 | sand | patch | posts .08,1.25,.08 Wood; net none | 3 | 9 x .1 x 2.5 | - | |
| Groyne | :188-197 | sand to sea | patch | 1.7,2.8,6 Stone | 6 | - | - | permanent |
| Pier things: ~20 benches, ~10 lamps, rods, bucket, gate pillars .35,2.4,.35 | :209-290 | on the pier | patch | as their kinds | - | - | gate: glow, "THE LONG PIER" | behind the boardwalk: no car |
| Midway stall | KingsFair.cpp:163-198 | :280-288 | patch 50/110 | 2.36,1.55,.93 Wood :197 | 23 | 4.6 x 2.85 (with awning) x 3.85 | name, bulbs glow, lamp 90 | light wood booth: bottles, prizes, boxes, a sausage grill; a prime candidate to burst |
| String-light pole | :289-307 | midway | patch + lamp | .1,3.1,.1 Wood | 8 | r .1 x 6.2 | bulbs on wires at 5-6 m | wires hang between poles |
| Fair bench | nykit::bench | :308-314 | patch | bench | ~15 | - | - | |
| Fair litter bin | :308-314 | beside the bench | patch | .26,.48,.26 Metal | ~15 | r .30 x .96 | - | |
| Waiting rail | :67-72, :128-132, KingsWheel.cpp:136-146 | carousel, tower, wheel | patch | thin Metal boxes | ~10 runs | 1.08 high | - | |
| Carousel pavilion post, dado | :12-79 | 1 | patch | 16 posts .2,2.8,.2 Wood | 16 | - | glow | carries a roof; carousel itself is a mover without solids |
| Parachute tower, flying chairs mast | :81-159 | 1 each | patch + movers | legs 1,3,1; mast 1.1,4.5,1.1 Metal | - | - | - | permanent; 8 parachutes come down to the ground without a solid |
| Arcade gate pillars | :252 | 2 | patch | 1.05,4.5,2.2 | 2 | - | letters, lamps | permanent |
| Changing cabin | :375-382 | baths | patch | 1,1.3,.9 Wood | 18 | 1.8 x 1.8 x 2.85 | - | boards; behind a 2.8 m court wall |
| Baths lamp post | nykit::lampPost :364 | 2 | patch | lampPost | 2 | 4.2 | lamp | |
| Crazy golf hole: windmill, rock, lighthouse, whale | :390-414 | 9 holes | patch | **one box for all** .8,1.0,.8 Stone :410 | 9 | up to 2 x 3.8 x 4.5 | - | whale and lighthouse larger than their box; edges .18 and flag stick none |
| Picket fence round the coaster | KingsCoaster.cpp:237-253 | plot 178 x 121 m | patch | half run,.82,.06 Wood | ~600 m | 1.64 high | - | |
| Coaster timber bent | KingsCoaster.cpp:116-162 | every 3.6 m of track | patch | **none** | hundreds of posts .22 | up to 25 high | bulbs | behind the fence, but a car that breaks it drives through the structure |
| Station roof posts | :220-225 | coaster | patch | .11,2.7,.11 Wood, west row only | ~8 | - | - | |
| Great wheel feet, ticket box | KingsWheel.cpp:109-163 | 1 | patch + mover | feet 1.6,1.6,1.0 Stone; box 1,1.2,1 Wood | 4 + 1 | box 2 x 2 x 3.2 | glow, text | |

## Kings: enclosed yards, gardens, playgrounds (KingsIn*.cpp)

Lots: KingsIn.cpp:13-40. All of these are made by the helpers of KingsInOut.cpp, regrouped into patches with ranges 26/42/60/110 m (KingsIn.cpp:50-71) and their solids merged where they touch (`join`, KingsIn.cpp:74-120), so box numbers do not map one to one to things. A car gets in only where noted.

| kind | made at (KingsInOut.cpp) | placed at, rule | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|
| Fence, six kinds: boards, link, iron, brick, pickets, hedge | :21-146 | every lot: yards KingsInYards.cpp:700-722 (21 runs), school KingsInSchool.cpp:546-549, garden KingsInGarden.cpp:114-117, bar KingsInBar.cpp:218-220, court KingsInAlley.cpp:218-220, burnt lot :395, studios KingsInStudios.cpp:862-865, church KingsInPray.cpp:758 | half thickness .045 (.11 brick, .26 hedge), Wood / ThinMetal / Stone / Foliage :100-105 | ~40 runs, 3-73 m | 1.05-3.2 high | - | the street-side ones a car meets: school iron 2.2, garden iron 1.7, burnt lot iron 1.5, bar boards 1.75, studios iron 2.4 |
| Dustbin group | :568-579 | yards :726, alley KingsInAlley.cpp:282, bar :283, brownstone fronts KingsInBrown.cpp:81 | .31n,.34,.255 ThinMetal (one box a group) | ~18 groups of 2-3 | r .28 x .73 each | - | |
| Picnic table | :373-387 | bar garden 3, church lawn 6 (KingsInPray.cpp:737), yards 2-3 | .95,.375,.78 Wood | ~12 | 1.9 x 1.6 x .75 | plates | |
| Garden chair / lounger / parasol / grill | :388-468 | yards, garden, pool | chair .34,.2,.31; lounger .30,.17,.76; parasol **none**; grill .435,.43,.25 Metal | ~40 / ~12 / ~6 / ~4 | parasol 2.5 high | grill glow | |
| Shed, compost bin, wheelbarrow, tools | :469-540 | garden :205, school :670-672, yards | shed w/2,1.125,d/2 Wood; compost .56,.425,.51; barrow .28,.28,.575 ThinMetal; tools none | 3 / 5 / 3 | 2.2-2.6 x 1.7-1.9 x 2.3 | - | |
| Raised bed | :207-332 | garden 12+1 (KingsInGarden.cpp:160), school 8, burnt lot 3, church 2, yards 8 | Dirt when .25 or higher | ~34 | 3-7 x 1.9 x .2-.4 | name stake | |
| Tree | :202-205 | all lots | .14,1.2,.14 Wood | ~14 | 6-9 | - | |
| Washing pole and lines | :335-342 | alley 6 (KingsInAlley.cpp:316, 6.6 m), yards 6 | .06,h/2,.06 Wood; clothes are movers | 12 | - | - | |
| Hoop post | :580-602 | alley cage 2 (KingsInAlley.cpp:205), school 1 (:553), yards 1 | .07,1.5,.07 Metal | 4 | 3.0 | - | |
| Bench, crates, bicycle, tyre stack, barrel | KingsInKit.cpp / :611 | everywhere in the lots | bench and crates yes, **bicycles none** | ~15 / ~20 / ~14 | - | - | |
| Yard lamp post | KingsInYardsNorth.cpp:624-631 | yards 2, school 1 (:685), alley 2 (:243) | .10,1.5,.10 Metal | 5 | 3.2 | lamp 70 | |
| Playground: globe frame, slide, 2 swing frames, roundabout | KingsInSchool.cpp:90-131, :600-625 | school yard | globe 10 legs .07,.48,.07; slide three boxes; swing legs .06,.8,.12; roundabout 1.0,.45,1.0 all Metal | 1 / 1 / 2 / 1 | globe r 2.1; slide .6 x 4.3 x 2.75; swings 4.1 x 1.9 x 2.72; r 1.45 x .96 | - | school yard is closed by link fence 2.4 and a brick wall; the only gate is 1.8 m (:546) |
| Handball wall | KingsInSchool.cpp:636-639 | school | 9.6,2.1,.14 Stone | 1 | 19 x .24 x 4.2 | mural | |
| Bleacher of boards on crates | KingsInAlley.cpp:230-240 | by the court | .17,h/2,3.0 Wood | 2 | 6 x .34 x .42/.76 | - | |
| Opened hydrant with sprinkler | KingsInAlley.cpp:345-352 | alley | .17,.4,.17 Metal | 1 | r .17 x .8 | water mover | the one hydrant in the boroughs that already sprays |
| Bathtub planters, piano planter, bottle tree | KingsInAlley.cpp:460-505 | burnt lot | tub .5,.3,.5 Metal; tree .1,1.15,.1 Wood | 3 / 1 / 1 | - | - | gate 2.4 m, not a car's |
| Garden arch, hives, scarecrow, glasshouse, hen house, shelter | KingsInGarden.cpp:9-106, :118-138, :197-236 | Dogwood Street garden | hives .32,.57,.34 Wood; scarecrow .12,.95,.12; glasshouse Glass walls; shelter posts .08,1.3,.08; **arch none** | 3 / 1 / 1 / 1 / 1 | glasshouse 3.8 x 6.2 x 2.9 | "GARDEN" board, glass | gate 2.6 m |
| Beer garden: shack, 2 barrels, planter boxes, light posts | KingsInBar.cpp:226-288 | corner of the bar | barrels .30,.46,.30; planter .245,.225,.9; posts none | - | - | string lights, lamp | fence 1.75 boards on the pavement: a car can break in |
| Pool deck: guard chair, 5 loungers, 3 parasols, steps | KingsInPool.cpp:37-62, :434-460 | open-air pool | chair .48,.875,.51 Wood | 1 / 5 / 3 | deck raised | - | behind the bath house: no car |
| Yard rarities (workshop, festival booth, amplifiers, fire drum, pond, lantern, wood stacks, long table with chairs, clay oven, 4 motorcycles, engine hoist, tyres, 5 drums, old van, film screen, smoker, slide, sandpit, tree house, rose arches, sundial, chess table, book box, iron sculptures, gas bottles, scrap heap) | KingsInYards.cpp, KingsInYardsNorth.cpp | joined yards x 2414-2509, z 351-424 | nearly all have own boxes | 1-5 each | - | several glow | a car can squeeze in only by the horse walk from Fern Street (pillars KingsInYards.cpp:27-31 leave ~5.8 m) and then stands in the bocce yard; the inner gates are 1.3 m |
| Tram rails across the pavement | KingsInBarn.cpp:233 | before 3 arches | none | 3 pairs | .026 high | - | flat |


---
# QUEENS

## Queens: streets (kerbs of blocks, QueensBlocks.cpp `kerbs`; about 60 blocks, ~200 street sides)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Street lamp, tall 6.8 | NewYorkRender.cpp:98-107 (as Kings) | QueensBlocks.cpp:186-192, wide streets except Meridian Avenue, from 11 m every 27 m, .55 in; none under bridge deck or viaduct (:184-185) | block bake | .09, h/2, .09 Metal, NewYork.cpp:1346-1349 | ~250 (estimate from side lengths) | .34 x .34 x 7.3 | glow, CityLamp 390 | same thing as Manhattan |
| Street lamp, short 4.2 | CityRender::bakeLantern | same lines, narrow streets every 30 m | block bake, near half | same | ~550 | .3 x .3 x 4.5 | glow, CityLamp 215 | |
| Street tree | tree system | QueensBlocks.cpp:193-198, every 8.5-13 m from 16 m, .95 in; not on Warehouse/Quay/Landmark blocks nor Meridian | tree system | .17,1.5,.17 Wood, NewYork.cpp:1328-1330 | ~1200 | crown r 2.1-3.1, 7.5-11.5 high | - | |
| Hydrant | CityRender::bakeFixture | QueensBlocks.cpp:201, one per side at 7 m | fixture | .22,.42,.24 Metal, NewYork.cpp:1335 | ~190 | .44 x .48 x .84 | - | one in nine is drawn open with water: QueensHomesKerb.cpp:80-99, placed :187-200 (picture only, does not follow the hydrant if it is moved) |
| Litter bin | CityRender::bakeFixture | QueensBlocks.cpp:202 wide sides, :204 a second one on Meridian | fixture | .31,.49,.31 Metal, NewYork.cpp:1336 | ~90 | .62 x .62 x .98 | - | |
| Mailbox | CityRender::bakeFixture | QueensBlocks.cpp:205 Meridian only, 60 % | fixture | .35,.59,.31 Metal, NewYork.cpp:1337 | ~10 | .7 x .62 x 1.2 | - | |
| Traffic light | RoadsRender.cpp:203-214 | Roads.cpp:221-235, one per approach of a signalled crossing (3+ legs and a wide road) | own mesh, RoadNet::drawSignals :265 | none | ~100 (not counted from data) | 3.4 arm height, head to 4.16 | glow | same code in all boroughs |
| Parked cars | game/CurbCars.cpp | QueensRoads.cpp:90 `setParking` on narrow streets | vehicles | already bodies | - | - | - | nothing to do |

## Queens: Meridian Avenue kerb (QueensAveKerb.cpp; patches 20 m, range 42)

`kerbside` :157-201: a strip .85 m from the kerb, one item every 5-11 m from 17 m on, drawn by weights out of 36; ~18 block sides x ~10 items.

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Newsstand (own model, not the fixture) | QueensAveKerb.cpp:10-36 | weight 5 | patch | 1.5,1.2,.56 ThinMetal :35 | ~22 | 3.4 x 1.26 x 2.47 | glow, text | papers, sweets, drinks on it |
| Food cart: mango, tamales, halal | :38-68 | weights 4, 3, 4 | patch | ~.985,.5,.45 Metal :67 | ~50 | 1.9 x .9 x .97, parasol 2.45 or roof 2.28 | text; halal glows | on 2 wheels; roof and parasol are not in the box |
| Phone and charging post | :70-86 | weight 5 | patch | .3,1.2,.42 Metal :85 | ~22 | 1.24 x .92 x 2.42 | glow, text | box narrower than drawn |
| Bus shelter | :88-109 | one per block side | patch | back 1.95,1.225,.045 Glass, side .06,1.225,.465 Glass, bench Wood :106-108 | ~17 | 4.16 x 1.24 x 2.52 | glass, lit poster, lamp 70 | three boxes = natural pieces |
| News boxes, 3-5 in a row | :110-122 | weight 4 | patch | one box for the group, ThinMetal :121 | ~20 groups, ~80 boxes | .42 x .4 x 1.12 each | text | should come apart one by one |
| Bicycles on 3 hoops | :123-132 | weight 4 | patch | 1.15,.44,.36 Metal :131 | ~18 | 2.3 x 1.7 x .9 | - | |
| Blanket with hats, bags, a stool | :134-144 | weight 4 | patch | none | ~18 | 2 x 1.2, flat | - | small loose goods |
| Flower stand | :145-154 | weight ~2 | patch | 1.25,.35,.43 Wood :153 | ~8 | 2.5 x .86 x 1.1 | - | buckets |
| Bench | nykit::bench NyHarbourKit.h:146-161, placed :195 | weight ~1 | patch | Wood ~.92,.42,.33 | ~5 | 1.9 x .66 x .85 | - | |

## Queens: avenue shop fronts (QueensAve*.cpp; big 110 m/always, mid 32/84, fine 20/38; a few hundred shops, 21 trades in turn)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Shop window front | QueensAve.cpp:323 (shutter :133) | every shop | patch | full front x 3.8 h, .36 deep Glass; shutter ThinMetal | 1 per shop | 5-7 wide | glass, glow, text | wall, not a free thing; stops a car today |
| Awning, barrel hood | QueensAve.cpp:161-173 | over fronts | patch | none | ~2 of 3 shops | 1.15-1.6 out, 2.7-3 up | text | no posts; a lorry could tear it off |
| Fruit steps | QueensAveWindow.cpp:280-294 | grocers; `pavement` :269-383, skipped where railway stairs come down | patch | .33 half high, .38-1.24 deep, Wood | ~1 in 10 shops | 3-4 x 1.2 x 1.0 | price cards | 20 kinds of fruit in crates |
| Fish table | :295-305 | fish shop | patch | 1.18 half, .8 h Wood | ~1 in 21 | 2.4 x .8 x .85 | - | ice, fish |
| Scarf and dress rail | :306-314 | clothes | patch | 1.55 h ThinMetal :313 | ~1 in 15 | 2.4 x .5 x 1.55 | - | |
| Tubs, brooms, buckets | :315-325 | hardware | patch | .7 h | ~1 in 21 | 2 x .6 x 1.3 | - | |
| Suitcases in a row | :326-331 | luggage | patch | .8 h | ~1 in 21 | 2.4 x .4 x .8 | - | |
| Folding table of phones, discs | :332-341 | electronics, music | patch | .76 h Wood | ~1 in 15 | 2 x .7 x .76 | text | |
| Small table with 2 stools | :342-348 | tea, eat houses | patch | none | ~1 in 6 | .7 x .7 x .74 | - | drawn, not solid |
| Potted plants | :349-351 | florist | patch | none | ~1 in 21 | .3-.5 x .5-1.2 h | - | |
| A-board and 2 gum machines | :366-380 | the rest | patch | none | ~1 in 5 | .6 x .5 x .95 / .3 x .3 x 1.1 | text | |
| Rubbish bags by the side wall | QueensAve.cpp:301-302 | corner shops | patch | none | 3 each | r .3 | - | |
| Diner star mast | QueensEatTables.cpp:167-172 | near (2333, 1320) | patch + mover on top (QueensMarketRide) | .4,1.5,.4 Metal | 1 | foot .8 sq, 6.9 h | glow | |

## Queens: elevated railway over Meridian Avenue (QueensEl.cpp, QueensElStation.cpp)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Railway column | QueensEl.cpp:18-40 | :219-229, z 1330 +- 7.75 (kerb line), every ~15.4 m, x 2006-3486 | Layers base 80 m/always + close 24/21 | .27,4.08,.27 Metal :39 | ~200 (100 bents x 2) | .4 x .4 x 8.16 on foot .68 x .68 x .44 | painted number, black/yellow bands | carries deck and trains: must stand. Bend a plate, no more |
| Station stair | QueensElStation.cpp:44 treads | 5 stations x 2 sides | patch | treads Wood | 10+ flights | from 0 to 8.3 h | - | carries people |
| Stair landing post | QueensElStation.cpp:93-101 | under each landing | patch | .09, h/2, .09 Metal | ~20-40 | .13 sq, 4-8 h | - | structural |
| Green globe posts at a stair's foot | QueensElStation.cpp:159-167 | 2 per stair foot | patch | .08,1.5,.08 Metal | ~40 | .3 x .3 x 3.5 | glow, lamp 110, station name | free to fall |

## Queens: homes (QueensHomes*.cpp; ~1150 homes; yard patches 48/56, body 48/74, fine 36/40, cars 48/92)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Front fence, seven kinds: iron, steel, wall, wire, pickets, hedge, balusters | QueensHomesShapes.cpp:157-225 | terraces QueensHomesTerrace.cpp:280-289; detached QueensHomesDetached.cpp:143-162 (5 of 6) | yard patch | Wood for all kinds; .95 h, .06 half thick (terrace), .85 h (detached; .2 hedge, .07 else). `Runs` (QueensHomesShapes.cpp:7-26) join fences on one line into ONE box, up to ~8 houses long | ~1000 houses | .82-1.06 h | - | surface wrong for wall/iron; box must be cut into bays |
| Gate piers, some with lions | QueensHomesTerrace.cpp:280-291 | heavy fences | patch | part of the joined box | several hundred | .3 x .3 x .92, lion +.4 | - | |
| Open gate leaf | QueensHomesTerrace.cpp:292-295 | terraces | patch | none | ~600 | .9 x .8 h | - | |
| Side fence between front yards | QueensHomesTerrace.cpp:297-301; detached hedge QueensHomesDetached.cpp:163 | terraces / detached | patch | .8 h / none | ~800 | .78 h | - | |
| Stoop | QueensHomesTerrace.cpp:43-70 | terraces | patch | .82,.18,.475 :49 | ~800 | 1.6 x .95 x .36 | - | handrails and cheeks with pots not solid |
| Door awning on 2 posts | QueensHomesTerrace.cpp:235-238 | some terraces | patch | none | 1 in ~4 | 1.8 x 1.2 x 2.5 | - | |
| Garden ornaments, 17 kinds: roses, chairs and table, grotto with saint, bird bath, corn, flamingos, wrapped fig, gnome, clipped bushes, bicycle, pram, lawn chair ... | QueensHomesTerrace.cpp:79-150 `garden` | one or two per terrace yard | patch | none | ~1000 | saint .84 x .7 x 1.16, bath r .48 h 1.0, fig 2 m high | - | all drawn, none solid; grotto, bath are stone and heavy, rest is light |
| Wheelie bin + trash can in front | QueensHomesTerrace.cpp `garden`; cans QueensHomesShapes.cpp | terraces | patch | none | ~300 | .52 x .6 x 1.03 / r .285 h .7 | - | |
| Yard tree | same `garden` (plum); QueensHomesDetached.cpp:209-214 | terraces some; detached 40 % | tree system | none (terrace) / .17,1.5,.17 Wood (detached) | ~100 / ~130 | 3-7 h | - | |
| Way-through gate between terraces | QueensHomes.cpp:126-135 | end of rows | patch | 2.05 h | ~60 | 1-1.5 wide x 2.05 | - | iron |
| End wall of yards | QueensHomes.cpp:82-103 `closing` | open ends of rows | patch | 2 h, half .10 | ~60 | up to 10 long x 2 | - | |
| Back yard things: washing pole, shed, arbour, canes, pool, table and parasol, slide, dog house, trees, barbecue, swing, trampoline, tree house, deck | QueensHomesTerrace.cpp:305-372; QueensHomesDetached.cpp:270-320 | every back yard | patch | NONE of them | ~1100 yards x 2-3 | shed 2.8 x 2.2 x 2.3, trampoline r 1.75, pool r 2 | - | behind houses; terraces have lanes behind that a car fits, detached yards can be entered by the drive once its gate is down |
| Back fences and boards | QueensHomesDetached.cpp:270-320 | detached yards | patch | none for boards 1.7 h | ~300 | 1.7 h | - | drawn, not solid |
| Garage on the lane | QueensHomesTerrace.cpp:365-372 | terraces with lane | patch | only the front line, 2.3 h :371 | ~200 | 3.5 x 5.4 x 2.35 | hoop on some | building-like; car can drive into its side |
| Garage beside a house | QueensHomesDetached.cpp:218-230 | detached with drive | patch | 1.47,1.25,2.75 :229-230 | ~250 | 2.9 x 5.5 x 2.35 | - | leave as building |
| Drive's back gate | QueensHomesDetached.cpp:233-234 | with drive | patch | 1.8 h | ~250 | 2.6 x 1.8 h | - | |
| Car in the drive (pickup, van, estate, saloon) | nystreet::car + carSolid, QueensHomesDetached.cpp:258-262 | 15 % of drives | cars 48/92 patch | carSolid boxes | ~40-50 | real car | glass | same as nystreet::Car |
| Ice-cream van UNCLE COLD | QueensHomesDetached.cpp:235-257 | 1 house in 131 | patch | .95,1.2,2.5 | ~2-3 | 1.9 x 5 x 2.4 + cone | text | |
| Flagpole on a lawn | QueensHomesDetached.cpp:184-192 | few | patch | none | ~15 | 6.2 h | - | |
| For-sale sign on posts | QueensHomesDetached.cpp:198-205 | few | patch | none | ~10 | .78 x .1 x 1.45 | text | |
| Letter box on a post | QueensHomesDetached.cpp:215 | 1 detached house in 3 | patch | none | ~105 | .2 x .48 x 1.2 | - | the classic thing to knock over |
| Porch of a detached house | QueensHomesDetached.cpp:80-93 | detached | patch | floor and railing solid, roof posts not | ~320 | 2-3 deep x 2.6 h | - | posts carry the roof |
| Canvas canopy on 4 brass posts | QueensHomesFlats.cpp:94-113 | every apartment house | patch | posts .05,1.3,.05 Metal :109 | ~30 | 2.5 x 4-6 x 3.1 | house number | same thing in Kings has no solids |
| Flats' front hedge or iron fence | QueensHomesFlats.cpp:120-122 | flats | patch | .85 h, .2 half | ~60 runs | .85 h | - | |
| Flats' court: sandpit, swing or slide, 2 bins, seat, washing pole | QueensHomesFlats.cpp:157-175 | flats | patch | only the sandpit .95,.14,.95 :168 | ~30 x 5 | - | - | behind the house |
| Cellar doors | QueensHomesFlats.cpp:128-137 | flats | patch | none | ~30 | flat | - | |
| Rubbish heap: bags, sofa, mattress, television, boxes, trash cans | QueensHomesKerb.cpp:22-43 | `kerbLife` :147-201, 1 street row in 3, 31 % of its houses | patch | sofa only .75,.4,.35 Wood :30 | ~110 heaps | 2 x .9 x 1 | - | all loose |
| Folding chairs, cool box, radio | QueensHomesKerb.cpp:59-68 | 4.5 % | patch | none | ~50 | chair .5 x .5 x .84 | - | |
| Little library on a post | QueensHomesKerb.cpp:178-179 | 4 % | patch | .3,.8,.2 Wood | ~45 | .64 x .4 x 1.75 | glass door | |
| Basketball hoop at the kerb | QueensHomesKerb.cpp:180-181 | 3 % | patch | .07,1.6,.07 | ~35 | 1.1 x .9 x 3.35 | - | on a heavy foot |
| Loose bicycle | QueensHomesKerb.cpp:182 | 3 % | patch | none | ~35 | 1.7 x .5 x 1 | - | |
| Block party: tables, chairs, barbecue, balloons | QueensHomesKerb.cpp:100-125 | Orchard Road, x 3190-3322 | patch | tables 1.5,.38,.38 Wood :106, barbecue .3,.5,.3 :121 | ~12 tables, ~40 chairs, 2-3 grills | 3 x .76 | - | stands in the ROADWAY |
| Bunting poles | QueensHomesKerb.cpp:126-144 | 9 pairs, same road | patch | .05,3.4,.05 Wood | 18 | r .035, 6.9 h | - | each pair holds a string across the street |
| Chalk: hopscotch, bases | QueensHomesKerb.cpp | - | patch | none | ~30 | flat | - | |

## Queens: Lantern Market (QueensMarket*.cpp, grounds x 1995-2142, z 1180-1315; patches shell 40/150, fine 8/20, near 18/44)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Market stall, 18 wares | QueensMarketStalls.cpp:212-257 `stall` | QueensMarket.cpp:27-49, 6 rows x 21 | shell 40/150 + fine 8/20 | per GROUP of 7 stalls: counter 12.9,.475,.32 Wood :41, back 12.95,1.25,.06 :42, two sides .04,1.25,.85 :44 | 126 | 3.7 x 2.4 x 2.92 | name board (some glow), 2 bulbs, lamp 95 at every second | goods: skewers, noodles, tea, toys, phone cases, knives, socks, plants, records, watches, lamps; gas bottle, stool. One box spans 26 m: must be cut into stalls. Cloth roof and front poles have no solid |
| Long hall table with 6 stools | QueensMarket.cpp:54-76 | x 2007-2117 every 5.1 m | fine 8/20 | 1.5,.37,.42 Metal :75 (stools none) | 22 | 3 x .84 x .74 | - | bowls, bottles |
| Round table with 3-4 stools | :78-87 (`stoolTable`) | two alleys, every 6.3 m | fine | none (QueensAveKit.h:294-312 pushes nothing) | 30 | r .46 x .74 | - | drawn, not solid |
| Bulb pole | :93-99 | 4 x 4 grid | shell | .07,2.2,.07 Wood :96 | 16 | r .07 x 4.5 | holds wires with glowing bulbs | wires go to the next pole and to the bridge columns |
| Market arch, great and two small | :121-151 `arch` | (2139,1240), (2067,1316), (1996,1240) :317-321 | shell | 2 posts .42, h/2, .42 Wood :131 | 3 | 10.8 / 9.2 wide x 6.6 / 5.6 | glow letters, lamp 420 / 200 | two posts carry one beam |
| Mast of the turning sign | :322-327 | (2139,1228) | shell + mover | .30,3,.30 Metal | 1 | foot 1.1 sq, 10.2 h | glow | |
| Lucky cat 3.2 m on a drum | :328-338 | (2122,1240) | near | 1.4,1.2,1.4 Stone | 1 | r 1.7 x 3.8 | lamp 220; paw is a mover | |
| Food lorry | :155-182 `lorry` | :343-347, 3 on the south side | near 18/44 | 2.4,1.475,1.1 and .65,.8,1 Metal :178-179 | 3 | 6.1 x 2.2 x 2.95 | text, lamp 120 | real car candidate |
| Picnic table | :183-190 | 4 per lorry :348-354 | near | .95,.375,.40 Wood :190 (benches none) | 12 | 1.9 x 1.6 x .76 | - | 3 with parasol (none) |
| Flea-market pitch: clothes rail / record boxes, chair, lamp / table of radios / hats, vases, books | :194-223 `pitch` | :358-365 grid 5 x 13, 12 % left out | fine 8/20 | only the table 1.2,.37,.275 Wood :214 (1 in 4) | ~57 | 3 x 1.8 x up to 1.6 | - | every fifth has a parasol; all loose goods |
| Information booth with two roofs | :226-249 | (2085,1285) | near | 1.42,1.35,1.42 Wood :247 | 1 | 3.5 x 3.5 x 3.9 | glow lanterns, lamp 170, text | |
| Fair booths: bottles, darts, ducks | :269-305 `games` | (2060-2074,1296) | near | counter 2.35,.5,.285, back, two sides Wood :301-303 | 3 | 4.7 x 3.0 x 2.9 | glow, lamp 150 | |
| Delivery scooter | QueensAveKit.h:269, placed QueensMarket.cpp:374-379 | rank at x 2137.6 | fine | none | 9 | 1.7 x .6 x 1.1 | text | drawn, not solid |
| Bicycle rack with bicycles | QueensMarket.cpp:380-384 | rank at x 1997.6 | fine | one box .6,.43,7.2 Metal :384 | 9 hoops, ~7 bicycles | 14.4 long | - | |
| Bin, some with bags | QueensAveKit.h:258-262, placed :385-390 | alleys, north edge | near | .27,.44,.27 Metal | 10 | .62 x .62 x .88 | - | |
| Lamp post (nykit) | placed :366-367 | flea market | near | .09,2.5,.09 Metal | 3 | 5 h | glow, lamp | |
| Stage with trusses, loudspeakers, drum kit | QueensMarketGreen.cpp:151-204 | (2036,1303) | far + near | 4.8,.4,2.6 Wood :194, back wall :195 | 1 | 9.6 x 5.2 x 5 | glow, lamp 420 | |
| Stage bench | QueensMarketGreen.cpp:197-203 | 3 x 3 before the stage | near | 1.25,.23,.19 Wood :201 | 9 | 2.5 x .38 x .46 | - | |
| Wheel of lights: stand, fence, ticket box | QueensMarketGreen.cpp:206-222 | (2108,1300) | patch; wheel is a mover | legs none; rails 1.08 h; box .7,1.15,.7 Wood :221 | 1 | wheel hub 5.6 up | glow, lamp 260 | wheel's own legs are not solid |
| Trees of the market | tree system | QueensMarket.cpp:265-266, :355 | trees | none | 12 | 7-10 h | - | |

## Queens: Bridge Green (QueensMarketGreen.cpp `green` :226-311; far 60/200, fine 24/58)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Bronze group THE CROSSING on its plinth | :246-263 | (2234,1204) | far | 2.7,.16,2.3 / 2.1,1.01,1.7 Stone / figures 1.25,1.6,.7 Metal :257 | 1 | 5.4 x 4.6 x 5.3 | text, 2 ground lamps 90 | heavy: stays |
| Flower bed in a stone rim | :36-53 | 8 (:268, :273) | fine | hx,.15,hz Stone :53 | 8 | 3.8 x 1.6 x .3 | - | kerb |
| Park bench | nykit::bench | :270 four, :293 along walks | fine | Wood ~.92,.42,.33 | ~12 | 1.9 x .66 x .85 | - | |
| Lamp post 4.4 | nykit::lampPost | :294-295 | fine | .09,2.2,.09 Metal | ~8 | 4.4 h | glow, lamp 170 | |
| Bin | QueensAveKit.h:258 | :296 | fine | .27,.44,.27 Metal | 3 | .62 x .62 x .88 | - | |
| Coffee kiosk, eight sides | :73-107 | :275 (2234,1284) | fine | 1.62,1.4,1.32 Wood :105 | 1 | 3.3 x 2.7 x 3.6 | text, glow, lamp 130 | |
| Cafe table, 2 chairs, parasol | :276-284 | before the kiosk | fine | none | 4 | r .38 x .74 | - | drawn, not solid |
| Chess table with 2 stone seats | :56-69 | :285-286 | fine | .45,.38,.45 Stone (seats none) | 6 | .9 x .9 x .76 | - | |
| City-bicycle dock with pay post | :136-148 | :287 (2262,1311) | fine | 6,.45,.75 Metal :146; post .3,.975,.12 :147 | 1 dock, 10 places, ~6 bicycles | 12.6 x 1.5 x .9 | glow lamps, screen | |
| Bus shelter on three Y posts | :111-132 `loop` | :288 (2266,1181) | fine | posts .11,1.15,.16 Metal :115; benches 2.1,.24,.62 Wood :130 | 1 | 12.4 x 3.2 x 3.24 | text, glow, lamp 150 | roof stands on the posts |
| Trees | tree system | :298-307 | trees | none | ~18 | 8.5-12.5 h | - | open lawn: a car gets there |

## Queens: Exposition Meadows, the park (QueensPark*.cpp; big 80/always, mid 60/150, small 32/64, posts 60/130, stones 14/32)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Park edge hoops (iron, knee high) | QueensPark.cpp:397-414 | round the whole park, open at the gates | small | one box per run, .25 h x .07 Metal | ~1500 m in 12 runs | .5 h | - | a car should run over it; run must be cut |
| Gate pier with ball | QueensPark.cpp:416-418 | 7 path gates x 2 | mid | .3,.9,.3 Stone | 14 | .6 x .6 x 2.0 | - | |
| Path lamp 3.6 | QueensParkKit.cpp:63 `furnish(17)` | every 17 m of path, in turn with benches | posts 60/130 | .09,1.8,.09 Metal | ~55 (about 2 km of path / 17 / 2) | 3.6 h | glow, lamp | |
| Path bench (some with a sitter) | QueensParkKit.cpp:67 | same | small | Wood | ~55 | 1.9 x .66 x .85 | - | painted people sit on every third: they are part of the patch |
| Path bin | QueensParkKit.cpp:71-75 | at every second bench | small | .27,.44,.27 Metal | ~25 | .64 x .64 x .88 | - | |
| Park tree | tree system, QueensParkKit.cpp:84-100 | rows along the streets and avenue, 9 groves QueensPark.cpp:491-500 | trees | none | up to 420 (cap QueensParkKit.h:65) | 8-15 h | - | drawn, not solid |
| Food cart with parasol and a seller | QueensParkKit.cpp:198-222 | QueensPark.cpp:482-487; one on the beach QueensGantryMore.cpp:237 | small | 1.1,.6,.6 Metal :220 | 7 | 1.6 x 1.3 x 2.65 | text | |
| Board on two legs | QueensParkKit.cpp:278-287 | gates, landings | small | .8,.95,.06 Metal :286 | ~10 incl. riverside | 1.7 x .08 x 1.9 | text | |
| Picnic table (some with sitters) | QueensParkKit.cpp:223-240 | QueensPark.cpp:90 five, :368 with barbecues, boathouse terrace 2, pier | small | .95,.38,.42 Wood :232 | ~20 | 1.9 x 1.7 x .76 | - | |
| Barbecue on a post, with its cook | QueensPark.cpp:368-379 | :464-465 | small | .3,.5,.2 Metal :378 | up to 8 | .64 x .44 x 1.02 | - | |
| Picnic blanket with two people | QueensPark.cpp:382-395 | :466-467, riverside QueensGantry.cpp:364-370 | small | none | ~7 + ~25 | flat | - | |
| Football goal | QueensPark.cpp:32-50 | 2 pitches x 2 | mid/small | posts .08,1.2,.08 Metal :43 | 4 | 6.6 x 1.6 x 2.4 | - | |
| Field benches, cricket sight board / score board | QueensPark.cpp:55-57, :75 | pitches | small/mid | bench; board 2.6,1.5,.12 Wood :75 | 8 / 1-2 | 5.2 x .24 x 3 | text | |
| Skate ramps, pyramid, kerb, rail | QueensPark.cpp:94-138 | (3462,1291) | patch | stepped boxes Concrete :120, :135, :137, rail Metal | 1 set | 16 x 7 x 1.6 | - | ground works: stay |
| Lamp 6 m of the skate park | QueensPark.cpp:149 | | posts | .09,3,.09 Metal | 2 | 6 h | glow, lamp 380 | |
| Playground: swing frame, rope mast, two huts with bridge and slides, sandpit, spring beasts | QueensPark.cpp:154-230 | (3388,1297) | patch; swing seats movers | frame .08,.8,1 :165; net stepped boxes :179; huts :187-211; beasts .2,.45,.45 Wood :227 | 1 / 1 / 2 / 1 / 4-5 | huts 2.4 x 2.4 x 4.5 | - | |
| Carousel house, ticket box | QueensPark.cpp:236-266 | (3262,1165) | patch + mover | round floor; posts .1,1.8,.1 Metal :249; box .8,1.2,.8 Wood :266 | 1 / 1 | r 6.6 | lamps 170 | |
| Aviary dome | QueensPark.cpp:273-326 | | patch | wall boxes 1.6 h :294 | 1 | ~r 12 | - | building-like |
| Rocket on its plinth, service tower | QueensPark.cpp:328-366 | | patch | plinth 2.2,.5,2.2 Concrete :334 and steps :333 | 1 | ~25 h | text | |
| Flagpole of the avenue | QueensParkGlobe.cpp:200-221 | two rows of 12, x 3085 +- 7.6, z 1187-1303 | mid 60/150 | .1,3,.1 Metal :207 (drawn r .30 foot, .08 shaft, 11.3 h) | 24 | 11.3 h, flag 2.5 x 1.5 | - | flag is stiff mesh in the patch; ideal to fall |
| Avenue bench / lamp | QueensParkGlobe.cpp:222-228 | both sides | small/posts | as usual | 12 / 12 | | glow, lamp | |
| Globe: basin wall, plinth, benches, lamps | QueensParkGlobe.cpp:57-164 | (3085,1140) | big | ring of 60 boxes .55 h :141; plinth 4.3,.75,4.3 :126 | 1; 8 benches, 8 lamps | r 18, 40 h | lamps 520 | stays |
| Pools and flower beds | QueensParkGlobe.cpp:172-199 | 4 pools, 3 beds | big | kerbs .24 half Stone :179-180, bed 3.4,.2,1.6 :191 | 4 / 3 | 8.4 x 20.2 | - | |
| Gate of ribs on two fins | QueensParkGlobe.cpp:231-253 | (3085,1312) | big | fins .45,3.1,1.6 :240 | 1 | 20 wide x 8.6 | text, glow, lamps 260 | |
| Pavilion columns, its wire fence | QueensParkGlobe.cpp:258-360 | round the ruined pavilion | patch | columns 1.25,4,1.25 :279; fence 2.4 h :360 | ~16 / ~80 m | wire 2.4 h | - | towers :390 stay |
| Boathouse, jetty, terrace tables with parasols | QueensParkLake.cpp:41-116 | (3345,1123) | patch | posts of jetty none; jetty Wood :108 | 1; 2 tables | - | text | jetty posts drawn not solid |
| Rowing boats, swan boats | nypark::rowboat, QueensParkLake.cpp:114; QueensParkMove.cpp:81 | at the jetty, on the lake | small / movers | none | 6 / 3-4 | 4 x 1.3 | - | on water |
| Footbridges, island pavilion, rocks | QueensParkLake.cpp:11-39, :185-215 | lake | patch | yes | 2 / 1 | - | - | no road leads there |
| Runners, players, kites, dogs, swans, painted people | QueensParkMove.cpp; `anybody` QueensParkKit.cpp:171 | | movers / patches | none | ~60 | 1.7 h | - | statues of people that a car drives through |

## Queens: Gantry Point, the riverside (QueensGantry.cpp, QueensGantryMore.cpp; x 1900-1965, z 932-1978)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| River railing | QueensGantry.cpp:31-46 `guard` | x ~1900.6 the whole wall with 8 gaps :302-313 | posts far, thin bars near | one box per run .56 half Metal :45 | ~960 m in ~11 runs | 1.08 h | - | behind it water: a broken bay lets the car into the river |
| Promenade lamp 4.4 | :315-316 | every 24 m, x 1914.6 | posts | .09,2.2,.09 Metal | ~40 | 4.4 h | glow, lamp 210 | |
| Promenade bench | :318-324 | every 27 m | small | Wood | ~35 | 1.9 x .66 x .85 | - | some with painted sitters |
| Rust-steel planter with grasses | :325-330 | every 27 m | mid | .6,.3,1.9 Metal :328 | ~35 | 1.2 x 3.8 x .6 | - | heavy |
| Mooring bollard | :336-339 | every 31 m, x 1902.2 | mid | .2,.32,.2 Metal :339 | ~25 | r .27 x .64 | - | cast into the quay: must not move |
| Gantry (lattice towers, winch house, float bridge) | :58-117 | z 1385, 1425 | patch | tower legs .42,3,.16 Metal :67; buffers 1.2,.5,.5 :115 | 2 | 15 m h | big text | landmark, stays |
| Garden rail car | :119-139 | :352-353 on the old rails | mid | 5.6,.85,1.4 Metal :138 | 2 | 11.2 x 2.8 x 1.8 | text | 20 t |
| Piers 1-4 with lamps, benches, umbrellas, bar, fish table, hut | :151-233 | z 1366, 1462, 1612, 1862, x < 1900 | patch | deck Wood; own boxes | 4 | - | lamps | reached over 2-3 steps .2 h :158-160: a car may hop up |
| Ferry portal and 2 ticket machines | :263-269 | (1903,kFerryZ) | patch | posts .14,1.9,.14; machines .3,.8,.25 Metal | 1 / 2 | 5.5 x 3.9 / .6 x .5 x 1.6 | text, glow | |
| Ferry pontoon, glass shelter | :237-261 | on the water | patch | yes, Glass :256 | 1 | | | behind a 3.1 m gap |
| Granite seats with 2 telescopes | :275-299 | z 1530 | big | Stone steps; telescopes .14,.7,.14 at 1.68 up | 1 / 2 | 12 x 22 x 1.68 | - | |
| Script sign on its frame | QueensGantryMore.cpp:44-94 | riverside | big | posts .16,1.5,.16, back legs .3,.6,.3 Metal :83 | 1, ~6-8 posts | ~40 long x 12 h | red glow | stays |
| Tug playground: tug, 5 barrels, 3 buoys, 4 benches, slide | QueensGantryMore.cpp:97-182 | (1940,1196) | patch | tug boxes :133-157; barrel .28,.4,.28 Wood :170; buoy .5,.9,.5 Metal :175 | 1/5/3/4 | tug 15 x 5 | buoys glow | |
| Beach umbrella with 2 canvas chairs and a bucket | QueensGantryMore.cpp:194-211 | sand x 1919-1959, z 994-1052 | small | pole .05,1.1,.05 Metal :200 (chairs none) | 17 (34 chairs) | r 1.7 x 2.5; chair .6 x 1.2 x .95 | - | |
| Volleyball net | :213-220 | | small | 2 posts .07,1.2,.07 Metal | 1 | 8 x 2.4 | - | |
| Lifeguard's high seat | :225-234 | | mid | .8,1.3,.8 Wood | 1 | 1.7 x 1.7 x 3.2 | - | |
| Edge timbers of the sand | :190-192 | | small | none | ~40 | .26 x 2.4 x .2 | - | |
| Kayak shed, racks, launch table | :242-292 | | patch | racks 2,1.4,.5 Metal :270 | 1 / 3 | | | open shed |
| Dog run: fence, 2 red gates, 3 logs, hydrant, water bowl, 4 benches, board | :295-320 | (1938,1290) | patch | fence 1.3 h, .07 half; logs .25,.27,1.8 Wood; hydrant .25,.5,.25 Metal | ~100 m / 2 / 3 / 1 | 1.3 h | - | gates none |
| Allotments: raised beds, scarecrow, glasshouse, pump | :324-373 | | patch | beds 3.6,.21,1.0 Wood :336; glasshouse 2.65,1.2,1.65 :368 | ~10 / 1 / 1 / 1 | | glass | cabbages, canes, sunflowers not solid |
| Hammock on two posts | :378-391 | | mid/small | posts .09,.75,.09 Metal | 5 | 4.2 x 1 x 1.5 | - | |
| Misting table under a steel wave, 16 stools | :393-411 | (1930,1604) | big | table .95,.43,12 Stone; 10 posts .07,1.4,.07 Metal; stools none | 1 | 24 x 1.9 x .85, roof 3.5 | - | |
| Wooden lounger | :27-42 | :414-415 | small | 1.4,.27,.95 Wood :39 | 8 | 2.8 x 1.9 x .6-.9 | - | |
| Bocce lane edging | :417-428 | | mid | none | 2 | 4 x 22 x .22 | - | |
| Old channel buoy | :431-448 | lawns | big | 1.1k,.85,1.1k Metal :446 | up to 4 | r 1.35-1.75 x 4.5-5.9 | number | 2-4 t of steel; only the lower 1.7 m is solid |
| Trees of the riverside | tree system | :360-363 | trees | none | up to 170 | 7-15 h | - | |

## Queens: Hillrest Cemetery (QueensGraves.cpp, QueensGravesStones.cpp; x 2672-2988, z 1009-1153; mid 48/115, stones 14/28)

The west gate is an arch 4.6 m wide with a level paved way behind it: a car fits. The hill is 9 m high as 60 grass boxes of .15 m (QueensParkHill.h:12-13), so a car can climb it in steps.

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Headstone, 12 shapes: round, gable, shoulders, capped family stone, cross on two steps (one ringed), slant, needle, broken column, urn, double, ledger | QueensGravesStones.cpp:49-120 `headstone` | :309-323, grid 2.3 x 1.3 m over the hill, thinned by chance, paths, trees | slab in big 80/ALWAYS, head and words in stones 14/28 | NONE | about 5000-5500 (13 900 cells, ~18 % grass ways, ~.68 kept, ~a quarter lost to paths, plots, roots) | .54-.88 x .12-.2 x .7-1.15 (cross 1.4-1.9, needle 1.65-2.45) | carved words as flat quads | the biggest set of drawn-not-solid things in the borough. .16 m stands in the ground, already leaning; granite 100-400 kg |
| Flowers, small flag at a stone | :116-119 | 7 % / 3 % of stones | stones | none | ~370 / ~160 | .3 / .8 h | - | |
| Angel on a block | :176-201 | :252 | big | .7, H/2+.3, .7 Stone :185 | 14 | 1.7 x 1.7 x 3.5-4.6 | - | figure stands loose on the block |
| Obelisk | :204-219 | :253 | big | 1.9w, h/2, 1.9w Stone (box of the base over the full height) | 11 | .75-1.45 sq shaft x 4.5-8.5 | name | solid wider than the shaft above 1.5 m |
| Mausoleum with urns at the door | :124-174 | :251 | big | body Stone :136-138, steps :172; urns none | 15 | ~5 x 5 x 5 | name | building |
| Column with a figure on the summit, 4 benches | :222-238 | summit | big | 3 steps, .85,2.5,.85 | 1 / 4 | | | |
| Columbarium walls, basin, 2 benches | :256-282 | (2972,1045) | big | 1.6 half h x .85 Stone | 3 walls | 18-20 long x 3.2 | plates | |
| Open grave: earth heap, planks, 2 spades, 2 men | :283-293 | (2690,1041) | small | heap .95,.35,1.3 Dirt | 1 | | | |
| Keeper's electric cart | :294-305 | (2682,1047) | mid | .65,.6,1.4 Metal :305 | 1 | 1.25 x 2.8 x 1.9 | - | |
| Cemetery railing with stone piers | QueensGraves.cpp:149-168 | all round | posts mid, bars stones 14/28 | one box per run, 1.05 half, .06 Metal :168 | ~900 m, 7 runs, bays of 6 m, ~50 piers | pier .52 sq x 2.3, bars 2.1 h | - | piers are thicker than the box; cut into bays |
| Open gate leaf | QueensGraves.cpp:174-179 | 2 small gates | small | 2.2 h, .04 | 4 | 2.4 x 2.2 | - | |
| Clipped yew | QueensGraves.cpp:103-107 | both sides of the stair | mid | .35, H/2, .35 Foliage | ~20 | r .5 x 2.6-3.9 | - | |
| Stair lamp / path bench / tree | QueensGraves.cpp:102 / :366-376 / :356-361 | | posts/small/trees | lamp .09, bench Wood, trees NONE | ~10 / ~20 / 105 | 3.4 h / - / 7-12 h | lamps glow | |

## Queens: Marsh Point Airfield (QueensAir*.cpp; x 2490-3600, z 1762-2000)

Fence 2.3 m on the street side, 1.3 m along the marsh; the lorry gate (2700,1765) has both arms UP: a car drives straight onto the apron and the runway.

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Airfield wire fence | QueensAirField.cpp:221-245 | all round | 40/65 | one box per run, .05 half ThinMetal :239 | ~2900 m in 15 runs, post every 4 m | 2.3 / 1.3 h | - | the longest box is 1105 m |
| Gate hut and 2 raised arms on posts | :246-260 | (2692-2704,1765) | 40/65 | hut 1.1,1.2,1.3 Metal; arm posts none | 1 / 2 | 2.2 x 2.6 x 2.45 / arm 5 m | glass drawn, text | |
| Runway edge light, end lights | :35-39, :101-107 | both edges every 32.7 m; 20 at the ends | 80/300 | none | ~64 + 20 | r .08 x .43 | glow | frangible in life: breaks off at the foot |
| Taxiway light | :108-115 | every 27 m | 80/180 | none | ~50 | same | glow blue/amber | |
| Slope lamp box | :116-124 | (3418, by the runway) | 80/300 | none | 4 | 1.1 x .8 x .63 | glow | |
| Lit taxiway sign on two legs | :40-46 `board` | :127-132 | 80/180 | none | 11 | .2 x 1.2-2.6 x 1.2 | glow text | |
| Blast fence section | :133-141 | (3584) | 80/500 | none | 9 | 1.5 x 5.7 x 1.4 | - | steel louvres, drawn not solid |
| Windsock mast | :142-150 | (3345,1879) | 80/500, sock mover | .1,3,.1 Metal | 1 | 6.8 h | red glow | |
| Approach lights on trestles | :199-217 | x 3622-4162 over the marsh | patch | none | 19 rows, 103 lamps | .9 h | glow | on water |
| Parked airliner, business jet | :292-309 `still` | stand 1, (3150,1846) | big 80/500 | body box and wheel box ThinMetal/Metal :303-306; WINGS AND TAIL NONE | 1 / 1 | 31.5 x 28 span x ~9 / 16.6 x 15.5 | text, lights | |
| Tied-down light aircraft | :310-315 | (3222-3276,1842-1856) | little 60/210 | body box only | 5 | 8 x 10.8 x 2.7 | - | ropes to rings; ~700 kg: should fly about |
| Helicopter | :316-341 | (3180,1852) | little | 1.2,1.4,1.4 ThinMetal (body; tail boom not) | 1 | 10 x 2.3 x 3.2, rotor 10.6 | - | |
| Baggage cart rank | :345-347; cart QueensAirPlanes.cpp:462 | (3126-3138,1818) | small 60/100 | ONE box 7.6,.85,.75 for all | 5 | 1.4 x 2.4 x 1.7 | - | up to 16 bags each |
| Baggage tractor | :348; QueensAirPlanes.cpp:447 | (3146,1818) | small | none (just outside the rank's box) | 1 | 1.25 x 2.5 x 1.8 | lights | |
| Traffic cone | :349-352 | 4 per stand | small | none | 24 | r .19 x .63 | - | |
| Fuel lorry with hose | :353-371 | by stand 1 | big | 1.15,1.3,4.1 Metal | 1 | 2.3 x 8.4 x 2.6 | text FLAMMABLE | |
| Covered walk to the stands | :372-395 | x 2908, 3066 | big | glass one side 1.4 h; posts and roof none | 2 | 3.8 x 26 x 3.3 | glass, glow, lamp 150 | 14 posts each |
| Apron floodlight mast | :397-411 | along the building | big | .2,7,.2 Metal | 5 | 14 h | glow, lamp 900 | |
| Apron vehicles in service: steps, pushback tug, tractor and train, wand men, passengers | QueensAirRides.cpp:158-240, models QueensAirPlanes.cpp:415-476 | timetable at 5 stands | movers | none | up to 4-5 of each | steps 1.6 x 6 x 3.4; tug 2.3 x 4.2 x 1.8 | flasher | drawn, not solid |
| Working aeroplanes | QueensAirRides.cpp, QueensAir.h `plane()` | 5 airliners, 1 light | movers | none | 7 with the airship | as above | lights | a car passes through a taxiing jet |
| Car park car, taxi | :418-431, :440; QueensAirPlanes.cpp:477 | 2 lots; taxi rank :460-461 | cars 40/85 | .9,.72,2.25 Metal | ~75 cars, 6 taxis, 3 at the kerb | 1.8 x 4.6 x 1.45 | lights glow | plain models, not vehicles; should become real parked cars |
| Car park lamp 6.2 | :442 | 2 per lot | small 80/120 | .09,3.1,.09 Metal | 4 | 6.2 h | glow, lamp 200 | |
| Ticket post with arm, PARK board on 2 legs | :446-454 | 2 lots | small | post .25,.6,.2 Metal; board none | 2 / 2 | .5 x .4 x 1.2 / 2.6 x .1 x 3.4 | text | |
| Terminal canopy post | QueensAirTerminal.cpp:226-240 | (2966-3014,1769) | fine | .14,1.85,.14 Metal | 4 | r .14 x 3.7 | lit canopy | carries the canopy |
| Baggage chute | QueensAirTerminal.cpp:265-277 | apron side | fine | 2.6,.36,.75 Metal | 1 | 5.2 x 1.5 x .72 | - | |
| Cargo pallet with netted boxes | QueensAirSheds.cpp:360-372 | before the freight shed | fine | 1.5,.8,1.2 Wood | 9 | 3 x 2.4 x 1.4-2.4 | - | |
| Freight dock | QueensAirSheds.cpp:348-350 | | patch | 1.0 h Pavement | 1 | 48 x 24 | - | |
| Tank wall, 3 tanks, 2 loading arms | QueensAirSheds.cpp:375-400 | (2523,1793) | patch | wall 1.0 h; tanks 4.3 half; pump .4,.9,.6 Metal :395 | 1/3/2 | tank r 5.2 x 9.2; pump .8 x 1.2 x 1.8, arm 3.6 h | text NO SMOKING | pumps are free to fall |
| Radar tower | QueensAirSheds.cpp:402-420 | (2520,1846) | patch | 4 legs .2,2,.2 Metal | 1 | 6 x 6 x 15.6 | - | |
| Flying club: porch posts, flagpole, 3 benches | QueensAirSheds.cpp:421-445 | (3248,1782) | patch | posts .08,1.3,.08 Wood; flagpole NONE; benches yes | 4 / 1 / 3 | pole 8 h | text, lamp 120 | |
| Snow plough lorry | QueensAirSheds.cpp:446-459 | (3400-3420,1786) | fine | 1.3,1.45,4.3 Metal | 4 | 3.8 x 8.5 x 2.9 | glass | |
| Sand heap | QueensAirSheds.cpp:460 | (3440,1788) | patch | 5.6,1.7,5.6 Sand | 1 | r 9 x 4.9 | - | |
| Open hangar: jet with a bare engine, old biplane, engine on stand, wings, chests, drums, staging | QueensAirSheds.cpp:174-271 | third hangar, door open | patch | own boxes | 1 each, ~4 chests, ~6 drums | - | - | the door is wide enough for a car |
| Fire tender in an open bay | QueensAirSheds.cpp:314-335 | fire station | fine | 1.45,1.6,4.65 Metal | 2 | 2.8 x 9.3 x 3.2 | - | |

## Queens: Silverline studio lot (QueensStudio*.cpp; x 2000-2306, z 1583-1737; gate at (2306,1657) with one arm raised, one down)

Wall 3.18 m round it all (QueensStudio.cpp:105-108). The gate lane is open, a car drives in.

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Gate booth, barrier posts and arms | QueensStudio.cpp:137-153 | gate | Sheets | booth walls; posts .15,.525,.15 Metal :150; ARMS NONE | 1 / 2 | arm 4.6 m, lowered one 1 m up | glass, text | the lowered arm is drawn, a car passes through it |
| Pylons of the gate, office flags | :117-128, :214-217 | | patch | pylons yes; flag poles 9 m up | 2 / 2 | 10.5 h | lamps 120, posters | |
| Parked cars of the offices and crew | :222-227, QueensStudioLot.cpp:518-520 `parked` | behind offices; yard | patch | carSolid | 4 + 6 | cars | glass | same as nystreet::Car |
| Equipment cases on wheels | :313-316 | at doors of stages 1, 2, 4 | kit | 1.05,.85,.35 Metal | 3 stacks x 4 | 1 x .7 x .8 each | - | |
| Clothes rail | :317-319 | same | kit | none | 3 | 2.2 x .1 x 1.85 | - | |
| Star's trailer with awning and steps | :323-349 | :379, on the lot's avenue | trim/kit | 3.6,1.425,1.25 Metal :349 | 5 | 7.2 x 2.5 x 2.85 | name | awning poles none |
| Lighting lorry, generator trailer | :372-375 | (2222-2234,1651) | patch | lorry; 1.1,1.1,1.9 Metal | 1 / 1 | | text | |
| Director's chairs, plant pots | :39-49, :380 | trailers, west street | kit | none | 3 / 3 | .6 x .5 x .9 | text | |
| False fronts of the west with boardwalk, posts, hitching rail, trough, barrels | QueensStudioLot.cpp:16-81 | :109-110 | patch | walls; boardwalk .16 h; posts .07,1.42,.07 Wood; hitching rail 1,.525,.05; trough and barrels NONE | 12 fronts, ~40 posts, ~8 rails, ~18 barrels | front 8-14 x 5-7.6, one plank thick | text | made to be driven through: thin wood with props behind |
| Painted desert | :111-130 | wall of stage 2 | patch | 15,6.25,.09 Wood | 1 | 30 x 12.5 x .2 | - | |
| Camera crane base on rails, film camera, light stands | :131-139, QueensStudio.cpp:11-37 | (2103-2134,1620) | kit + mover arm | base .8,1.05,1.3 Metal; camera, stands NONE | 1 / 1 / 3 | stand 2.8-3 h | - | |
| Stage coach | :142-155 | (2134,1623) | kit | 1.05,1.35,1.9 Wood | 1 | 2.1 x 3.8 (+2.8 pole) x 2.75 | text | |
| Cactus on a board | :82-86 | :156 | kit | none | 3 | r .22 (1.4 with arms) x 2-3.2 | - | plaster |
| Town arch PERDITION | :157-161 | | kit | posts .1,2.2,.1 Wood | 1 | 3.6 x .2 x 4.6 | text | |
| Paris fronts | :167-213 | :222-227 | patch | shop walls | 6 | 10-14 x 13 | text | scaffold behind |
| Paris cafe table with 2 chairs | :228-233 | | kit | .3,.375,.3 Metal (chairs none) | 4 | r .36 x .74 | - | |
| Paris street lamp | :235-239 | | trim | .2,2.1,.2 Metal | 3 | r .26 x 4.6 | glow, lamp 130 | |
| Poster column | :240-246 | | trim | .75,1.6,.75 Metal | 1 | r .95-1.1 x 4.5 | text | hollow tin |
| Metro arch and side rails | :247-261 | | trim | rails .06,.55,1.7 Metal; the arch itself none | 1 | 3.2 x 3.4 x 3.3 | text | |
| Sea tank, sky, wind machine | :268-317 | (1998,1657) | patch | tank .9 h Concrete; machine .8,1.05,.5 Metal | 1 / 1 | | - | |
| Dragon head, rocket, columns, pirate stern, wooden horse, giant hand | :321-449, :467-476 | props yard | trim | own boxes, Wood/Metal/Stone | 1 each, ~6 columns | dragon 4 x 7.6 x 5.4; horse 2.8 x 5.2 x 6; hand 2.4 x 1.2 x 4.9 | text on boards | plaster over wire: light for their size |
| Rack of flats | :459-466 | | trim | 8,2.3,2.45 Wood | 1 | 16 x 5 x 4.75 | text | |
| Stack of street lamps, red phone box | :477-485 | | trim/kit | 2.6,.2,.75 / .5,1.25,.5 Metal | 1 / 1 | | glass | |
| Tarpaulin heap, stone head on a pallet, 4 coach wheels, stack of 5 crates | :486-517 | grid of 40 | trim/kit | w,y/2,w Wood / .5,.85,.5 / 1.4,.7,.7 Wood / 1.35,.42,.42 + .9,.41,.42 Wood | ~30 in all | up to 3.4 sq x 2 | text on crates | |
| Yard lamp mast 8 m | :522-525 | | trim | .09,4,.09 Metal | 3 | 8 h | glow, lamp 260 | |
| Water tower legs | QueensStudio.cpp:231-245 | (2291,1718) | bulk | legs .55 half, pipe .5 | 4 + 1 | 10 sq x ~25 | text | stays |

## Queens: Meadow Yard, the railway yard (QueensYard.cpp, QueensYardHouses.cpp, QueensYardStock.cpp, QueensYardGoods.cpp; x 1996-3600, z 926-990; patches fine 42/close 28; gate 8 m wide standing open at (2034,990), rails lie flat, so a car can drive all over it)

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Freight wagon standing in a cut (box car, tank, hopper, gondola with scrap, flat with trunks, flat with containers, caboose) | QueensYardStock.cpp:70-206, :207 | QueensYard.cpp:188-218: 12 roads at z 931 + 4.4 i, one (5) kept free; cuts of 3-10 wagons, gaps 36-165 m | base (always) + fine patches | half length x .5(high-.15) x 1.48 Metal :212 | ~250-300 (text of the yard says 300; roads ~1300 m long, half filled) | 10.8-15 x 2.9 x 2.5-5.3 (`stockSize` :333-347) | road names, numbers | 20-80 t on rails: must stop a car, not fall |
| Switcher + caboose on stubs, diesel in the shed door | QueensYardStock.cpp | QueensYard.cpp:166-181 | base | 2 boxes each, Metal | 3 | 12-18 x 3 x 4.5 | glass, text | stays |
| Old steam engine on the turntable, shunter, goods trains | QueensYardGoods.cpp | turntable (3392,970.6), road 5, main | NyMover | none | 1 + 1 + trains | 17 x 3 x 4.3 | lamps | moving things without boxes |
| Turntable: stone ring flush with the ground; its girder bridge and hut are a mover | QueensYard.cpp:156-165; QueensYardGoods.cpp:53-60 | (3392,970.6) QueensElKit.h:177 | base; NyMover | none on the ring | 1 | r 9.6 | | stays |
| Buffer stop | QueensYard.cpp:10-26 | :171, :182-183, ends of stubs | fine | 1.25,.62,.3 Metal | 4 | 2.5 x 1.5 x 1.6 | red lamp glow | timber and rail, bolted to the track; beam and lamp would come off |
| Point stand: lever, target disc, lamp | :109-117 | :146-147 one at each point of both ladders | close | none | 22 | .6 x .4 x 1.78 | glow | cast iron on a sleeper; falls whole |
| Floodlight tower 19 m | :58-84 | :432-436 | fine | .5, h/2, .5 Metal | 8 | foot 1.4 sq x .6, lattice .8 sq | lamps | lattice on concrete; stays |
| Footbridge trestle, stairs | :244 | over the roads | base | .24,2.8,.10 Metal each; steps | 10 legs in 5 pairs | 5.6 h | lamp at stair foot :256 | stays |
| Stack of sleepers | :284, more :360-366 | service road z ~985: :267-309 one store every 13-21 m from x 2272 to 3576, kind = 2 of 5; 6 more | fine | 1.25,.09 rows,1.25 Wood | ~26 + 6 | 2.5 x 2.5 x .9-1.6 | | loose timber, 60-80 kg each |
| Stack of rails | :289 | 1 of 5 | fine | 5.5,.36,1.1 Metal | ~13 | 11 x 2.2 x .7 | | 5-10 t, stays |
| Row of seven wheelsets | :298 | 1 of 5 | fine | one box 3.9,.5,.95 Metal | ~13 | 7.8 x 1.9 x 1.0 | | each set ~1 t, would roll |
| Platelayers' trolley + 5 drums | :306-307 | 1 of 5 | fine/close | 1.1,.32,.75 Wood + one box .95,.44,.65 Metal for the 5 drums | ~13 (65 drums) | trolley 2.2 x 1.5 x .65; drum .58 x .88 | | trolley on wheels; drums loose |
| Water column | :310-318 | | fine | .2,1.6,.2 Metal | 3 | r .32 x 3.4 h, arm 1.9 m | | cast iron, bolted |
| Bays for ballast, walls and heap | :325-345 | | base | walls .17 Concrete 1.9 h; heap 1.9,.25h,1.5 Sand | 4 | ~5 x 5 x 1.9 | | stays |
| Mess van off its wheels, table and two benches | :346-352, :356 | | fine | 5.4,1.7,1.45 Wood; table 1.3,.38,.40 Wood; benches none | 1 + 1 + 2 | 10.8 x 2.9 x 3.4 | glass | table and benches light |
| Yard lamp post 4.2 m | :380-382 | along the service road | fine | .09,2.1,.09 Metal | 10 | r .06 x 4.2 | lamp | as nykit::lampPost |
| Wire netting on steel posts | :27-56 | :386-397: street side z 990.35, 2.15 h, gaps 2030-2038, 2241-2243, 2567-2572; quay side z 926.55, 1.4 h | fine + close | one ThinMetal box per 56 m run, .05 half :55 | ~3200 m, ~58 boxes, ~1150 posts at 2.8 m | posts .056 sq | | a car would take a gap of 2-3 posts, the box is a whole run |
| Gate pier with a ball | :399-404 | both sides of the gate | fine | .30,1.4,.30 Stone | 2 | .6 sq x 3 | | masonry |
| Gate leaf standing open | :405-407 | | fine | .06,1,1.75 Metal | 2 | 3.5 x 1.9 | | on hinges |
| Name over the gate on rods | :409-413 | | fine | none | 1 | from 4.35 m up | text | hangs on the piers |
| Gatekeeper's box | :414-421 | | fine | 1,1.1,1 Wood | 1 | 2 x 2 x 2.5 | glow, glass | wooden, light |
| Sand tower legs, dryer hut, sand heap | QueensYardHouses.cpp:374-377, :395, :399 | | base | .12,4,.12 Metal x4; hut; heap | 1 set | 14.5 m tower | | stays |
| Fuel tank on saddles; fuelling post with two arms | :401-407; :408-412 | by the shed | base | 4.9,1.6,1.2 Metal; .35,.75,.5 Metal | 1; 1 | 9.8 x 2.4 x 3.2; .7 x 1 x 1.5, arms to 3.3 h | | the pump would shear off |
| Office porch posts | :439 | | fine | none | 2 | 2.6 h | | carry a roof |
| Flagpole | :445-454 | in front of the office | fine | .07,1.2,.07 Metal (lowest 2.4 m only) | 1 | 9 h | | |
| Notice board on posts | :455-461 | | fine | .85,1,.06 Wood | 1 | 1.7 x 2 | text | as `notice` |

## Queens: repair quarter (QueensRepair*.cpp; blocks x 2332-2481 and 2499-2648, z 1009-1076; patches 57/40 %; ~30 shops 10.5-16 m wide, each with an open forecourt 4.5 m deep, and a lane of mud ~5 m wide through the middle of each block)

Patches of this kit (`Sheets`, QueensRepairKit.h:34-38; used by repair, stores, tanks, churches, studio): bulk = always drawn, trim = 150 m, things ("kit") = 80 m, bits = 40 m, each times the reach given to `Sheets` (repair .57, stores .65, churches .72).

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Car on the forecourt | `parked` QueensRepairKit.cpp:315-321 (nystreet::car) | QueensRepair.cpp:153-156, 3 shops of 4 | kit | car box ThinMetal | ~22 | 4.4 x 1.8 x 1.5 | glass | a parked car as in Manhattan |
| Tyre stacks (3) | `tyreStack` QueensRepairKit.cpp:256 | :158-159 tyre shops | kit | one box 1.05,.6,.33 Wood for all | ~6 shops | r .33 x 1.2 each | | loose tyres |
| Muffler rack | :160-162 | exhaust shops | kit | .4,1.15,.15 Metal (2.3 of 2.6 m) | ~5 | 2 x .4 x 2.6 | text | stands on two feet |
| Oil drums, 1-2 | `barrelDrum` QueensRepairKit.cpp:277 | :163-165, 60 % | kit | .3,.45,.3 for the first, none for the second | ~27 | r .29 x .88 | | loose |
| Feather flag on a pole | :168-171 | 40 % | kit | .05,2.5,.05 Metal | ~12 | 5 h | text | plastic foot; light |
| Skip and bins at the back wall | :174-176 | | kit | none | ~30 | up to 2 x 1.2 x 1.2 | | |
| Lane: parked car | :237-256 | every 15.5 m, four spots; 26 % | kit | ThinMetal | ~15 | | glass | |
| Lane: wreck, one or two high | `wreck` QueensRepairKit.cpp:322 | 52 % | kit | .95 or 2.3 x .625 n x ... ThinMetal :248 | ~28 | 4.4 x 1.8 x 1.25 per layer | | stripped cars, loose |
| Lane: six tyre stacks | :252 | 10 % | kit | one box 1.1,.7,.75 Wood | ~6 | 2.2 x 1.5 x 1.4 | | loose |
| Lane: pallets + 3 drums | :255 | 12 % | kit | one box 1.5,.45,1.4 Wood | ~7 | 3 x 2.8 x .9 | | loose |
| Site office container | :181-193 | one a block | trim | 3,1.39,1.22 Metal | 2 | 6 x 2.44 x 2.78 | text, glass | 2-3 t |
| Dog kennel | :194-200 | | kit | .5,.475,.6 Wood | 2 | 1 x 1.2 x .95 | text | light |
| Food truck | nystreet::foodTruck | :302 | kit | as in Manhattan | 1 | 6 x 2.2 x 3 | text, glow | same thing as Manhattan |
| Cable drum as a table, 2 drums as seats | :303-305 | at the food truck | kit | .4,.38,.4 Wood; seats none | 3 + 6 | r .55 x .76 | | rolls |
| Car wash sign on two posts | QueensRepairYard.cpp:59-60 | kerb of the wash | trim | .1,2.6,.1 Metal per post | 1 | 7 x .3 x 6 | text, glow | sign would come down with a post |
| Vacuum post with hose | :72-78 | | kit | .28,.75,.28 Metal | 4 | r .28 x 1.55 | | bolted cabinet |
| Wash canopy posts | :79 | | kit | none | 3 | r .05 x 3 h | | carry a roof |
| Pay booth | :85-87 | | trim | .8,1.18,.8 | 1 | 1.6 sq x 2.4 | glass, glow | |
| Cars waiting for the wash | :84, :89-90 | | kit | ThinMetal | 3 | | glass | |
| Scrap yard fence, corrugated iron on timber posts | :127-131 | IRONWOOD yard | trim | one ThinMetal box per run, .06 half | 6 runs, ~150 m | 2.6-3.0 h | text | sheets would tear off |
| Gate posts 5.8 m with a beam | :134-135 | | trim | .16,2.9,.16 Metal | 2 | beam at 5.2-5.8 | text | |
| Scrap heap | :97-117 | :140-141 | trim | two stepped boxes Metal | 3 | ~8 x 6 x 3-4 | | stays |
| Crane foot (the crane itself is a mover) | :142-144 | | trim | 1.4,1.7,1.4 Metal | 1 | 2.8 sq x 3.4 | | stays |
| Tipper lorry; pickup | :146; :137 | | kit | ThinMetal | 1; 1 | 7.6 x 2.4 x 3 | text, glass | |
| Stack of pressed cars | :151-154 | | kit | 2.3,.97,1 Metal | 3 | 4.6 x 2 x 1.9 | | ~1 t each layer |
| Row of 17 scrap cubes | :155-163 | | kit | one box 3.75,1.5,.6 Metal | 1 row | cube 1.1 | | |
| Press; weigh office; weighbridge plate | :165-169; :171-178; :170 | | trim | boxes; 2.6,1.4,1.2; none (flat) | 1 each | | text, glow | stay |
| Lamp mast 9 m | :181-184 | | trim | .11,4.5,.11 Metal | 2 | 9 h | lamp | |
| Garage forecourt: tyre stack, sandwich board, waiting car, pickup, wreck | QueensRepairShops.cpp:211-216, :313 | two garages one can walk into | kit | tyres .35,.625,.35; board none; cars ThinMetal | 1 / 1 / 2 / 1 | | text | |

## Queens: warehouses and their yards (QueensStores.cpp; blocks of the first two columns and two rows + the row z ~1770-1790; ~60 warehouses 19-34 m wide; patches 65/45 %)

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Yellow guard post at the lorry door | QueensStores.cpp:62-63 | `streetSide`, two a warehouse, on the pavement against the wall | trim | .13,.5,.16 Metal | ~120 | .26 x .32 x 1.0 | | same thing as a bollard, against the wall |
| Loading dock with steps | :98-102 | `dock`, the back of each | trim | whole length x 1.12 x 1.75-2.3 Concrete | ~60 | 12-28 x 2 x 1.12 | | stays |
| Dock hand rail | :103-104 | | kit | none | ~60 | 1.4 x 1 | | tube |
| Pallet with cartons on the dock | :119-121 | 60 % of doors | kit | .6,.45,.47 Wood at 1.12 up | ~110 | 1.2 x .95 x .5-.8 | | above the bonnet of a car |
| Lorry backed to the dock | `lorry` QueensRepairKit.cpp:378-445 | `innerYard` :204-221, every 21 m; wide yard always, narrow 60 % | kit | ThinMetal, cab + box | ~14 + 8 | 7.6 x 2.4 x 3.2 | firm's name, glass | |
| Fork lift | QueensRepairKit.cpp:446-461 | :213, 80 % | kit | .6,1.05,.98 Metal | ~22 | 1.2 x 2.6 x 2.1 | | 3 t, on wheels |
| Pallet stacks + drum | :216-218 | one group a spot | kit | one box 1.45 or .7,.45,.65 Wood; stacks of 4-12 pallets stand up to 1.7 m, box is .9 high | ~28 groups | 1.2 x 1.0 x .6-1.7 | | box lower than what is drawn |
| Goods van on the spur | :177-201 | :241-246 z 1790.9 | trim/kit | 6.2,1.98,1.38 Metal | 7 | 12.4 x 2.8 x 4.05 | text | on rails, stays |
| Rails of the spur | :168-176 | x 1990-2470 | trim | none (flat, .18 high) | 1 | | | |
| Lamp over the yard | `street` | on brackets of canopies | | none | | | lamp | > 4 m |

## Queens: tank farm and cement works (QueensStoresTanks.cpp; x 1980-2480, z 1796-1990, ground asphalt, gate standing open at the west side)

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Oil tank | :33-77 | :270-274 | bulk | seven boxes `roundSolid` :17 Metal | 8 | r 13-15 x 11-14 | number | stays |
| Bund wall round the tanks | :80-103 | :268 | trim | .22 half, 1.25 h Concrete | 2 rings, ~830 m | .44 thick x 1.25 | | keeps cars off the tanks; steel stile over the north wall |
| Pipe rack trestle | :106-122 | x 1992-2208, z 1858, every 9 m, two legs | trim | .13,3.8,.13 Metal each | 24 x 2 legs | 7.6 h, pipes 5.5-8 up | lamps | carries nine pipes: must not fall, or only bend |
| Riser with a hand wheel | :124-134 | one a tank, inside the bund | trim/kit | .26,.7,.2 Metal | 8 | | | |
| Pump house, gas holder frame, flare | :137, :200, :224 | (2193,1840), (2252,1888), (2012,1962) | bulk | walls; columns .5; .6 + 3 anchors .5,.25,.5 Concrete | 1 each | flare 44 m | flame | stay; flare guy wires have no boxes |
| Loading bay roof on six posts | :243-259 | (2212,1812) | bulk/trim | posts .15,3.1,.15 Metal; islands .7,.11,6 Concrete | 6 posts, 3 islands | 22 x 14, roof 6.2 up | text, lamp | posts carry the roof |
| Filling arm | :254-258 | on the islands | kit | none | 8 | 4.6 h, cabinet .4 sq x .7 | | pipe |
| Tank lorry | `lorry` Load::Tank | :260-261 | kit | ThinMetal | 2 | 7.6 x 2.4 x 3 | text | |
| Upright tank | :282-285 | x 2050-2094, z 1938 | trim | roundSolid r 2.6 | 5 | r 2.6 x 10.4 | | stays |
| Long tank on two saddles | :286-290 | x 2126-2144, z 1938 | trim | 1.5,2.05,6.5 Metal | 4 | 3.2 x 13 x 4.2 | | stays |
| Raft of 18 drums | :292-295 | x 2182-2200, z 1930 | kit | one box 2,.45,1 Metal | 3 (54 drums) | drum r .29 x .88 | | loose; one box for 18 |
| Wire fence, gate hut, name board | :297-302 | x 1981.5, two runs 42 + 28 m, 2.6 h, a gap of 10 m | kit/trim | ThinMetal runs; hut 1.1,1.35,1.1; board on wall of wire: none | 2 / 1 / 1 | | text, glass | |
| Silos, elevator tower, office of the works | :307-318, :356 | (2380,1850), (2352,1888) | bulk | boxes Concrete | | 27-39 m | text | stay |
| Belt gallery legs | :322-335 | | trim | .2,y/2,2.0 Metal (a wall 4 m wide where two thin legs are drawn) | 3 pairs | up to 26 m | | stays |
| Heap of sand/stone and block walls between | :338-343 | x 2426-2465 | trim | 3.6,1.2,3.5 Dirt; .3,1.5,6.5 Concrete | 4 + 5 walls | heap 10.8 x 10.4 x 4.2 (solid 7.2 x 7 x 2.4) | | |
| Hopper on four legs | :344-350 | | trim | one box 3.5,2.6,3 Metal | 1 | 7 x 6 x 5.2 | | drawn open below, solid closed |
| Concrete mixer lorry, tank lorry | :352-353, :365-367 | under the spouts, at x 2440-2452 | kit | ThinMetal | 6 + 1 | 7.6 x 2.4 x 3.4 | text | |
| Office car park: pickup, saloon | :362-363 | | kit | ThinMetal | 2 | | glass | |
| Precast wall 2.4 m | :369-371 | z 1811, x 2318-2462 | trim | one box of 144 m, .1 half Concrete | 1 (12 panels of 12 m) | 144 x .2 x 2.4 | text 40 m long | panels |

## Queens: the stone viaduct and what is under it (QueensHigh.cpp, QueensHighUnder.cpp; z 1500, x 2161-3600; patches fine 54/close 23; about 33 bays behind the houses + 8 over streets; path ~3 m wide along both sides from street to street, open to a car)

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Viaduct pier | QueensHigh.cpp:97-121 | between bays :350-355; two stand on the building lines of every street | base | half 1.65-2.3 x h/2 x ~5 Stone, plinth +.32 | ~40 | 3.3-4.6 x 10 x 14-42 | posters, bracket lamp 3.75 up :358-364 | stays |
| Gate tower | :196-265 | (2168,1500) | base | 7.5,17.2,14.4 Stone | 1 | 15 x 29 x 58 | lamps | stays |
| Lantern on a granite block before it | :251-256 | | base | .5,1.6,.5 Stone | 2 | 1 sq foot x 1, post to 4.2 | glow, lamp 210 | copper post on stone |
| Car park: parked car (saloon, van, estate) | QueensHighUnder.cpp:51-82 | :83-96, 74 % of places 2.7 m wide | fine/close | 2.2-2.45,.75,.88 Metal | ~70 in 4 lots | 4.4-4.9 x 1.76 x 1.4-1.95 | glass | own low-detail car, not nystreet::car |
| Wheel stop | :93 | one a place | close | none | ~95 | 1.7 x .18 x .14 | | concrete, pinned |
| Attendant's hut, raised barrier pole on a post, price sign on two posts | :100-106, :107-110, :111-115 | one a car park | fine | hut .9,1.1,.9 Wood; barrier none; sign none | 4 each | 1.8 sq x 2.2; post .32 sq x 1, pole 3.7; sign 2.2 x 3.4 h | glow, glass; text | all light |
| Wire netting round lots | QueensYard.cpp:27-56 | QueensHighUnder.cpp:97 (2.1 h), :173 (3.2), :296 (1.25), :370 (1.3), :444 (2.0), both long sides | fine/close | one ThinMetal box a side | ~34 runs of ~28 m | posts every 2.8 m | text on two | ends toward the piers are open |
| Handball wall | :123-126 | two a court lot | base | 6.1,2.45,.17 Concrete | 6 | 12.2 x .34 x 4.9 | paint | stays |
| Basketball post, board, ring | :156-172 | two a court | fine | .10,1.5,.10 Metal | 4-6 | 3.6 h, board 1.8 x 1.1 | | steel post in concrete, 3.6 h; board overhangs 1 m |
| Bench | `bench` via `seat` :42 | courts 2-3, boules 4, mural 4, nook 2 | close | bench box Wood | ~40 | 1.8 x .6 x .85 | | as FixtureKind::Bench |
| Boules lane kerb boards | :184-186 | | fine | none | 2 lanes | 27 x .16 x .22 | | |
| Stone card table and four stools | :194-203 | three a boules lot | close | table .45,.4,.45 Stone; stools none | 3 tables, 12 stools | .9 sq x .78; stool r .2 x .46 | | concrete |
| Score board on two posts | :205-210 | | fine | .72,.95,.05 Wood | 1-2 | 1.4 x 1.9 | text | as `notice` |
| Tub with a small tree | :278-284, :627-633 | mural lots 6, nook 6 | fine + tree system | .72,.31,.72 Stone | ~24 | r .86 x .62, tree 3-4 m | | heavy pot |
| Garden shed | :300-310 | allotments, eight a lot | fine | 1.0,1.0,1.1 Wood | ~48 | 2 x 2.2 x 2.0-2.7 | glass | light timber |
| Picket between plots | :311-312 | | close | none | ~36 rows of 8.4 m | .84 h | | |
| Raised bed with crops (sunflowers, bean canes, cabbage, tomatoes) | :313-354 | three a plot | fine | hw,.13,.68 Dirt | ~144 | ~6 x 1.36 x .26, crops to 2.3 | | a car could climb it |
| Water butt | :357-360 | one a plot | fine | none | ~48 | r .34 x .9 | | 200 kg full |
| Play fort with slide | :371-398 | playYard | fine | posts .07,1.5,.07 Wood x8, floor, slide 1.3,.45,.4 Metal | 2 | 9 x 1.8 x 3.9 | | |
| Climbing dome | :400-410 | | fine | 1.8,.8,1.8 Metal (drawn r 2.6 x 2.5) | 2 | | | tube |
| Swings, four seats | :412-424 | | fine | 3 frames .06,.8,1.0 Metal | 2 | 7.4 x 2.2 x 2.7 | | |
| Creature on a spring | :426-435 | | close | .22,.45,.40 Metal | 6 | .5 x .9 x 1 | | on a spring, bends |
| Stack of dressed stone, kerbs; three column drums | :445-466 | mason's yard, nine a lot | fine | h x rows Stone; 1.9,.4,.55 | 18 | up to 2.5 x 1.7 x 1.7 | | 1-4 t |
| Travelling hoist with a hanging block | :467-479 | | fine | feet .08,.8,.2 Metal x4; block .65,.32,.4 | 2 | 9.2 x 2.8 x 4.2 | text | on four legs |
| Mason's hut | :481-485 | | fine | 1.4,1.2,2.0 Metal | 2 | 2.8 x 4 x 2.4 | | container-like |
| Skate ramps, box, rail | :492-521 | skate lots | fine | steps Wood; 2.2,.22,.55 Stone; 2.6,.22,.045 Metal | 3 lots x 2 / 1 / 1 | ramp 3.7 x 10.8 x 1.45 (+1 rail) | tags | a car can use the ramp up to its rail |
| Pigeon loft on legs | :530-545 | pigeon lots | fine | 3.0,1.6,1.2 Wood | 2 | 6 x 2.4 x 3.9 | | solid to the ground, drawn on legs |
| Armchairs round an oil drum | :547-560 | | close | .42,.4,.42 Wood; .28,.42,.28 Metal | 6 + 2 | | | loose |
| Timber rack | :563-573 | two a lot | fine | 3.0,1.2,.8 Wood | 4 | 6 x 1.6 x 2.6 | | planks fall out |
| Heap of eleven tyres | :574-578 | | close | one box 1,.4,1.1 Default | 2 | 2 x 2.2 x .9 | | loose |
| Long picnic table with benches | :584-598 | tables lots, six a lot | fine | 1.1,.38,.95 Wood | 18 | 2.2 x 2 x .77 | | as park tables |
| Brick grill | :600-607 | two a lot | fine | .85,.8,.45 Stone | 6 | 1.7 x .9 x 2.2 | glow | |
| Strings of bulbs from pier to pier | :609-618 | | close/fine | none | 2 a lot | 3.6-4.4 up | glow, lamp | |

## Queens: the Meridian Bridge ashore (QueensBridge.cpp, QueensBridgeRock.cpp)

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Piers of the vaults ashore | QueensBridge.cpp:201-219 | under each bent of the deck, x 1896-1976 | always | 1.35,h/2,8.75 Stone | ~4-6 | 2.7 x 17.5 x to the deck | | stays; a car can drive under the vaults |
| Granite blocks under the last truss post | :267-269 | (1950,1240 +- 10.5) | always | 1.7,y/2,1.15 | 2 | 3.4 x 2.3 | | stays |
| Bench under the vaults | :251 | every second vault | near 40/150 | bench box | ~2 | 1.8 | | |
| Truss posts beside the road, towers | :52-107, :125-160 | trusses 10.35 m from the axis, 9 m of road free | always + lace 60/170 | towers 3.9 x 2.9 Stone, 2.0,22,1.5 Metal; truss members none | 4 towers x 2 | 40 m humps | lamps | behind the road's own guard rail (highway code); truss is not solid |
| Islet: ruin of a hospital, landing, light, nine trees, bent fence | QueensBridgeRock.cpp | in the river | | yes | | | lamp 900 | no car gets there |

## Queens: yards of the church, the mosque and the temple (QueensFaith*.cpp; trim/kit patches 72 %)

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Iron railings on the pavement line | `railings` QueensRepairKit.cpp:498-516 | church :429-431, 1.5 h; mosque :378-380, 1.4 h, three sides of the lot | kit | one box a run, .05 Metal | 5 + 4 runs, ~145 + ~155 m | | | cast iron on a kerb; same behaviour as a park rail |
| Brick gate pier with a ball | QueensFaithChurch.cpp:432-435 | | trim | .3,1.1,.3 | 4 | .6 sq x 2.75 | | |
| Painted wall of the temple 2.9 m, striped | QueensFaithTemple.cpp:150-163 | all four sides, one gate | trim | one box a run, .16 Stone | 5 runs, ~230 m | .32 thick | eight small beasts on top | masonry |
| Notice on two posts | `notice` :202-216 | church :437, mosque :425, temple :465 | trim | .95,1.05,.06 Wood | 3 | 1.9 x 2.1 | text | |
| Garden lamp post 3.6 m | nykit::lampPost | church :483, mosque :428-429, temple :466 | trim | as elsewhere | 2 + 3 + 2 | 3.6 h | lamp | |
| Garden tree | tree system | church :479-480, mosque :426-427, temple :459-460 | tree | none | 6 + 5 + 5 | 7.5-8.5 h | | trunks without boxes |
| Cypress | `cypress` QueensRepairKit.cpp:572-577 | mosque :390, :430 | kit | .15,1,.15 Wood | 6 | 5.5-6.2 h | | mesh, not the tree system |
| Flower bed | `bed` :562 | | kit | mosque's four .16 h; others none | 4 + 5 + 3 | | | flat |
| Bench; stone seat | church :477-478, mosque :401, temple :379 | | things | bench box; 1.3,.22,.25 | 2 + 2 + 1 | | | |
| Bicycle against the rails | church :481-482 | | things | none | 1 | 1.7 x .5 x 1 | | as Kerb::Bikes |
| Statue on a pedestal | church :470-472 | | trim | .6,1.6,.6 | 1 | r 1.3 foot, 3.4 h | | |
| Fountain basins, lotus tank, tulsi altar | mosque :396-399, temple :381-409, :461-462 | | trim | boxes .25-.54 h; isle; .5,.62,.5 | 1 each | | | stone, low |
| Flagstaff in brass on a lotus altar | temple :335-342 | | bulk | .8,.45,.8 + .2 to the top Metal | 1 | r .19, ~11 h | | |
| Stone bull under a canopy; bell frame | temple :343-356, :358-362 | | trim | 1,.95,1.5; .16,1.65,.16 x2 | 1; 1 | bell is a mover | | |
| Shoe rack with a sign | temple :366-377 | two at the gate | kit | 1.9,.72,.22 ThinMetal | 2 | 3.8 x .44 x 1.45, sign to 2 m | text | light |
| Canteen table with two benches | temple :430-434 | three | kit | only one bench .9,.23,.14 Wood | 3 | 1.8 x .8 x .74 | | table not solid |
| Temple car (juggernaut) | temple :437-453 | under its shed | trim | 2.15,2.5,2.5 Wood | 1 | 4.3 x 5 x 9 | | on wheels, 10 t |

---
## Over ~4 m and not on a post (one line for Queens)
Blade signs and roof boards, roof tanks and chimneys, cornices, fire escapes, awnings above shop fronts, canopies over lorry doors with lamps, bulb and bunting wires (tied to poles or walls), station platforms, signals and trains of the elevated line about 9 m up, deck, parapet lamps and signal bridges of the viaduct 14-43 m up, truss and spires of the Meridian Bridge, winch houses of the gantries, pipes of the tank farm 5.5-8 m up, belt gallery and silo heads of the cement works, floodlight heads, tower crane boom (mover), airship and aeroplanes in flight. No car reaches any of it.

---
# (a) Surprises that matter for knocking things down

**Structure**
1. Except for `CityFixture`, block lamps and trees, and movers, nothing here has an identity: a thing is triangles inside a merged patch and an anonymous box in `solids`. No link exists between the two, so a thing must be registered when it is made (position, range of vertices, index of the box, lamp).
2. No Kerb or Wall item of nystreet is ever placed in the boroughs (they run only along `city.blocks()`), so a behaviour hung on those enums alone would cover nothing here. What IS shared are the leaf functions: nykit::lampPost, nykit::bench, nykit::rail, nystreet::car, bicycle, foodTruck, `netting`, `notice`, `barrelDrum`, `pallets`, `tyreStack`, `parked`, `lorry`. Hooking those covers most of both boroughs with little code.
3. A lamp on a detail post is a separate entry in `NyDetail::lamps`; it goes on shining if only the post is removed. The same for `glow` triangles in the patch.

**Drawn but not solid today (a car drives through)**
- Queens cemetery: 5000+ headstones have no box at all, nor have the ~105 trees; the arch lets a car in.
- Traffic lights in both boroughs. Point stands of the railway yard. Runway and taxiway lights, lit airfield signs, blast fences, cones, approach lights.
- Nearly all detail trees of Queens: park up to 420, riverside up to 170, cemetery 105, green, market, court and church yard trees. In Kings only the four court trees (KingsStreets.cpp:209) lack a box.
- Wings and tails of parked airliners, tail boom of the helicopter, everything that moves on the apron (steps, tugs, baggage trains), taxiing planes, trains and the shunter.
- Dwelling fronts: dustbins, hedges and urns of brownstones; flagpoles; porch posts; Queens garden ornaments, wheelie bins, letter boxes, for-sale signs, door awnings; ALL things of back yards in both boroughs (sheds, pools, swings, board fences).
- Trade: tent poles and tents of the Kings market, fruit crates and A-boards of Kings shops, café tables, plants and A-boards of the Meridian avenue, round tables and scooters of the Lantern Market, most flea-market pitches, kiosk tables.
- Beach: umbrellas, towels, deck chairs and telescopes of Kings; canvas chairs in Queens (their umbrellas DO have a box).
- Coaster timbers (hundreds of posts). Raised or lowered barrier arms (studio, airfield, car parks). Canopy posts of Kings flats (the same thing in Queens is solid).

**Solid is not what is drawn**
- One box for a whole run: airfield fence up to 1105 m, Kings basin fence 437 m, river railing ~90 m, precast wall 144 m, yard netting 56 m, joined front fences of a whole row of houses. A broken bay needs the box to be split.
- One box for a group: 24 drums (Kings), 18 drums (tank farm), 7 market stalls (26 m), 5 baggage carts, bicycle ranks, 3-5 news boxes, tyre stacks, 17 scrap cubes, 6 pallet stacks and a drum.
- Bigger or closed: conveyor trestle legs, gasholders, belt gallery legs (wall 4 m wide), hopper (open below, closed box), obelisk (base width over full height), crazy golf (one box for all holes), pigeon loft on legs.
- Smaller: pallet stacks 1.7 m high with a .9 m box, flagpoles and buoys solid only below 1.7-6 m, heaps, phone kiosk, climbing dome.
- Surface is often wrong for sound and debris: front fences of seven kinds (iron, brick, hedge ...) are all Wood in Queens, three kinds all Wood in Kings.

**No car reaches it (leave out)**
- Kings: boardwalk (1.2 m up, stairs only) and pier, joined yards behind 1.3 m gates, school yard, garden, alley and pool deck, barges and tug. Queens: islet, ferry pontoon, station platforms, viaduct deck, bridge truss, sound stages and shops inside.
- Reachable though one would not think so: Meadow Yard (open gate 8 m), airfield apron and runway (both arms up at (2700,1765)), cemetery (arch 4.6 m), studio lot (one arm up), scrap yard (7 m gate), tank farm (10 m gap), the strip under the viaduct from every street, the block-party tables which stand in the roadway of Orchard Road. The river railing has 8 gaps (QueensGantry.cpp:304-306): the four piers of Queens, 10-14 m wide, are reached over three steps of .2 m, and at z 948-968 nothing closes the wall, so a car can go into the water.

**Must not fall, however hard the hit**: columns of the elevated railway (on the kerb line, 100 bents, they carry the deck and trains), viaduct piers, bridge vault piers and granite blocks, highway columns, pipe rack trestles, tower and gantry legs, tanks, silos, freight wagons, mausoleums, mooring bollards, loading docks, handball walls, posts that carry a roof (porches, shelters, loading bay, canopies) unless the roof is taken along.

**Things tied together**: wire poles of Kings (~120) carry wires in the same patches; bunting poles of Orchard Road stand in pairs; market bulb poles and string-light poles of the fair hold bulbs. When one falls the wire has to go too.

# (b) The same thing as a Manhattan kind: one behaviour serves both

| Here | Manhattan kind |
|---|---|
| Hydrant, bin, mailbox, newsstand of block kerbs (both boroughs) | identical: FixtureKind::Hydrant, Bin, Mailbox, Newsstand (City.h:50-53) |
| Street lamps and street trees of blocks (both) | identical: block `lamps`, `trees` (NewYork.cpp:1328, :1346) |
| Traffic light (both) | identical: RoadNet::drawSignals |
| Parked cars at the kerb (both) | identical: CurbCars (already bodies) |
| nykit::lampPost of parks, squares, quays, yards (roughly 250 in both boroughs) | Manhattan parks and harbour use the same function |
| nykit::bench (roughly 450) and own benches | FixtureKind::Bench |
| nykit::rail, park and churchyard railings, netting | rails of Manhattan parks; none in the Kerb enum |
| Bin of QueensAveKit, litter drum, fair bin | FixtureKind::Bin |
| Hydrant of the dog run, opened hydrants | FixtureKind::Hydrant |
| Dustbins, trash cans, wheelie bins | Kerb::Cans, Wall::Bins |
| Rubbish bags; heaps with sofa and boxes | Kerb::Bags, Kerb::Boxes |
| Oil drums, fire drums, barrels, water butts | Kerb::Drum |
| Pallets, cargo pallets | Kerb::Pallets |
| Traffic cones of the apron | Kerb::Cones |
| Urns, planters, tubs with trees | Kerb::Planter, FixtureKind::TreeBed |
| Yellow guard posts, guard stones | Kerb::Bollards, FixtureKind::Bollard |
| News boxes | Kerb::Papers |
| Phone and charging post | Kerb::Phone, Kerb::Screen |
| Ticket posts of car parks, bicycle pay post, ferry ticket machines | Kerb::PayBox |
| Bicycle hoops, docks, ranks, loose bicycles, scooters | Kerb::Bikes, FixtureKind::BikeRack |
| Bus shelters (avenue, green) | Kerb::Shelter |
| Food carts of the avenue and the park | Kerb::Cart, FixtureKind::Cart |
| Food trucks and lorries, food truck of the repair quarter | nystreet::foodTruck |
| Cafe tables with chairs and parasols, picnic tables | Wall::Cafe, FixtureKind::Cafe |
| Fruit crates and steps, goods before shops | Wall::Fruit, Wall::Crates |
| Flower stand, potted plants | Wall::Flowers, FixtureKind::Flowers |
| A-boards, price signs, notices on two posts, for-sale signs | Wall::Board, FixtureKind::Signpost |
| Skips, loading docks, cellar doors | Wall::Skip, Wall::Docks, Wall::Hatch |
| Cars in drives, forecourts, lots; vans; lorries | nystreet::Car (NyStreetKit.h:145). Exceptions: `Lot::parked` under the viaduct and the airfield car park have own low-detail cars |
| Flagpoles | Wall::Flag is on a wall; a standing flagpole is new |

**No Manhattan counterpart, new behaviour needed**: gravestones; wire poles with wires; fences by the bay (pickets, hedge, iron, wire netting, corrugated iron, brick); market stalls and tents; beach umbrellas and chairs; aircraft, steps and baggage carts; runway lights and lit signs; point stands and buffer stops; fork lifts; wrecks and pressed cars; fuel and vacuum posts; letter boxes; garden sheds; playground pieces; stacks (timber, sleepers, rails, stone, wheelsets).

Classes one could make of the ~480 rows: post that shears at the foot (lamp, sign, flagpole, umbrella, meter), box bolted down that breaks loose (mailbox, news box, bin, machine), loose light thing (chair, crate, cone, bag, bin), loose heavy thing (drum, pallet, planter, stone), fence bay, stall or tent that collapses, wheeled thing that rolls (car, cart, fork lift, wagon stays), standing slab (gravestone, statue), tree, fixed.
