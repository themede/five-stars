# Inventory: outdoor things in parks, shore, harbour, landmark plazas, civic, seasons, events, scenes, jobs and stories

Read from the code of branch `claude/street-physics-d45ddb` (8c770c9), 2026-12-26. Nothing was built or run: sizes and counts come from the numbers in the code.

How to read the tables
- File names without a folder are in `src/world/`; `game/` = `src/game/`, `main.cpp` = `src/main.cpp`.
- Solid boxes are given as **half** sizes x, y, z in metres (own axes of the thing), then the `Surface`. All are axis-aligned boxes; a turned thing gets the box round it.
- "patch a m / r" = merged into square patches of a metres, drawn up to r metres (0 = always).
- Range of the kits: Park `Lawn` big 60 m / 0, fine 40 m / 85 (NyParkPlan.h:18). Shore `Sheets` wide 88 / 0, mid 72 / 330, fine 48 / 130, tiny 26 / 46 (NyShoreKit.h:70). Harbour `Quay` big 90 / 0, fine 70 / 150 (NyHarbourPiers.h:17). Landmarks A `Site` body (whole block, always), fine 80 / 250, small 60 / 120 (NyLandmarksAKit.h:55). Landmarks B `Site` body, fine 60 / 250, mid 60 / 160, tiny 60 / 90 (NyLandmarksBKit.h:109).
- "lamp" = also pushes a `CityLamp` (light of its own) that must go out when the thing falls.

How a solid reaches the car today (same for all rows)
- `NyDetail::solids` -> `nyc.addSolids` main.cpp:1897 -> `NewYork::solidsNear` (NewYork.cpp:1314-1366) -> `refreshPool` main.cpp:3320-3348 (95 m round the hero, refilled every 14 m of his way) -> `obstacles`, `carBlocks`, `world.boxes`.
- Trees: a trunk box .17 x 1.5 x .17 Wood whatever the size of the tree (NewYork.cpp:1328-1330). Fixtures: boxes in NewYork.cpp:1331-1345.
- `Vehicle::solveCollisions` (vehicle/Chassis.cpp:1474): immovable box against the rectangle of the car. A box whose top is <= clearance + .02 m above the wheels' ground is driven over (clearance .17 default Chassis.h:118, .11 at Chassis.cpp:29, .22 at :59). A stair of .15 m steps still stops a car: the second step is under the bumper before the wheels are on the first.
- Nothing in this list can move, fall or break today; the knock-over machinery (`DebrisSystem`, `BreakableWorld`, `LooseWorld`, main.cpp:1377-1424) is not fed with New York things.

## 1. Park: Hamilton Green (NyPark*.cpp)

Reachable: yes. Four gates with about 9.6 m between the piers, no kerb in the way (kerbs are drawn only, RoadsLayout.h:103-107); an iron fence 1.1 m high closes the rest.

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Iron park fence | NewYork.cpp:676-684 | round the block, 10 m gap at each gate | block box | yes, thick .05, y .55 half (NewYork.cpp:676-684) | 8 runs | 1.1 m high | no | base city file; would come off by panels |
| Fixture benches and base lamps | NewYork.cpp:694-698 | along the two axes | `CityFixture` Bench; lamp by CityRender | bench 1.27,.43,.35; lamp .09,h/2,.09 Metal (NewYork.cpp:1331-1349) | ~16-20 benches, ~8-10 lamps (loop) | bench 1.8 long; lamp 3.6 | lamp | base city file, not mine |
| Big square fountain | NewYork.cpp:669-675 | centre of the plaza | block boxes | yes, whole basin | 1 | 12.7 x 12.7 x .6, bowl on a 2.4 m column | no | stone, heavy: should not move |
| Trees | NewYork.cpp:685-693 | up to 230 tries, free lawn | tree system | trunk .17,1.5,.17 Wood | < 230 | 6-12 m | no | also trees of kits below |
| Path lamp | NyHarbourKit.h:136-143 | NyPark.cpp:186 (rule 173-201: 21 winding walks, every ~11 m lamp and bench by turns) | big patch 60/0 | .09,1.75,.09 Metal NyHarbourKit.h:141 | ~40 (walk lengths / 22 m) | .34 foot, 3.5 h | glow + lamp | iron post, glass lantern |
| Path bench | NyHarbourKit.h:146-161 | NyPark.cpp:190, same rule | fine 40/85 | .92,.42,.33 Wood NyHarbourKit.h:160 | ~30-40 | 1.84 x .65 x .90 | no | slats + iron |
| Path bin | NyPark.cpp:192-194 | beside every second bench | fine | .27,.44,.27 Metal | ~10-20 | .64 round x .88 | no | green metal; loose thing |
| Gate pier with ball or urn | NyPark.cpp:204-239 | two at each gate | big | .55,2.05,.55 Stone :219 | 8 | 1.0-1.3 sq x 5.3 | glow + lamp :224 | stone; iron arch "HAMILTON GREEN" above 3.75 m is drawn only |
| Clipped yew hedge | NyPark.cpp:241-262 | along the N-S walk, x = c +-4.1, more than 25.5 m from the middle | fine, 2 m pieces | long boxes .38,.475,len Grass :261 | 4 rows | .76 thick x .95 | no | a car stops dead at it |
| Flower bed, plaza | NyPark.cpp:263-283 | ring round the plaza | fine | none | up to 32 | 3.4 x 2.0 x .22, flowers to .7 | no | low stone edge, driven through |
| Rock outcrop | NyPark.cpp:286-306 | fixed list | big + tufts fine | 3 stepped boxes Stone :299 | 8 | r 3.2-4.4, h .42 r | no | immovable |
| Food kiosk (ROASTED NUTS, ICES, COFFEE, PRETZELS) | NyPark.cpp:308-339 | one at each quarter of the plaza | big + fine goods | 1.35,1.25,1.0 Wood :339 | 4 | 2.7 x 2.0 x 2.5 + roof to 3.7 | text, glow, lamp :338 | wood, awning, bottles on the counter |
| Standing table by a kiosk | NyPark.cpp:340-345 | one per kiosk | fine | .25,.54,.25 Metal | 4 | .64 round x 1.08 | no | loose thing |
| Finger post | NyPark.cpp:351-368 | c +-4.4, +-20.6 | fine | .08,1.6,.08 Metal :358 | 4 | h 3.45, 4 arms | text | iron |
| Map board | NyPark.cpp:369-387 | inside each gate | fine | .8,.95,.06 Metal :387 | 4 | 1.5 x .1 x 1.9 | text | |
| Drinking fountain | NyPark.cpp:388-391 | by the gates | fine | .3,.47,.3 Stone | 4 | .76 round x 1.05 | no | stone |
| Pond kerb and water | NyParkSights.cpp:107-168 | west half | big + fine | **none** (kerb .24 high not solid, water not solid) | 1 | ~54 x 34 m, water at y .10 | no | a car drives onto the pond as on ground |
| Boulders, reeds, lilies | NyParkSights.cpp:107-168 | round the pond | fine | none | dozens | boulders .3-1 m | no | boulders are drawn only |
| Rowing boats, waiting / moving | NyPark.cpp:424-425; NyParkMove.cpp:144-156 | on the pond | big; mover | none | 2 + 2 | 3.6 long | no | birds and sea lions too are movers without solids |
| Bow bridge pier with bronze urn | NyParkSights.cpp:95-102 (bridge 21-105) | ends of the bridge | big | .42,.65,.82 Stone; deck in steps solid | 4 | .84 x 1.64 x 2.2 | no | stone |
| Boathouse, landing stage, mooring posts | NyParkSights.cpp:170-237 | north shore of the pond | big + fine | walls, stage yes; 6 posts .95 h (232-235) none | 1; 6 | 12.4 x 8.8 m house, 2 m arches | lamp | building; 2 benches :236 |
| Carousel | NyParkSights.cpp:239-272; turning part NyParkMove.cpp:79-137 | SE quarter | big; mover range 0 / 130 | floor .19/.38 :250, core :252, railing ring 22 boxes :260 | 1 | r 9.4 | lamp, glow | horses and platform move, no solids of their own |
| Carousel ticket box "RIDES" | NyParkSights.cpp:262-269 | beside it | big | .8,1.3,.8 Wood | 1 | 1.9 round x 3.2 | text | light wooden box |
| Bandstand | NyParkSights.cpp:274-327 | NE quarter | big + fine | posts .12,1.6,.12 :290, rails :301, deck :304 | 1 (8 posts) | r 4.6, deck .95 h | lamp | music stands and chairs on it (316-324) drawn only |
| Glasshouse | NyParkSights.cpp:329-441 | N side | big | walls Surface::Glass :348, beds, posts | 1 | building ~20 x 9 | glass, lamps | glass would break |
| Folly (ruined arch, tower stump) | NyParkSights.cpp:443-476 | SW | big | piers .62,1.8,.55 :458; stones :476 | 1 | to ~5 m | no | stone |
| Fallen column drum | NyParkSights.cpp:478-484 | by the folly | big | .42,.4,.42 Stone | 5 | .84 round x .8 | no | could roll |
| Playground fence | NyParkPlay.cpp:88-89 | 22 x 16 m, 2.8 m openings W and E | fine | rail boxes thick .07 | 1 ring | 1.08 h | no | a car fits through 2.8 m |
| Climbing tower with slide | NyParkPlay.cpp:94-119 | playground | fine | :98,99,105,116 | 1 | 2.4 x 2.4 x 3.6 + roof | no | wood |
| Swing frame; seats | NyParkPlay.cpp:121-127; NyParkMove.cpp:138-143 | playground | fine; seats mover range 110 | posts .08,.8,1.0 x3 :125; seats none | 1; 4 | 6.8 w x 2.45 h | no | steel |
| Climbing dome | NyParkPlay.cpp:128-140 | playground | fine | 1.5,.8,1.5: smaller than drawn (r 2.3) | 1 | 4.6 round x 2.1 | no | steel bars |
| Sandpit with bucket, castle | NyParkPlay.cpp:142-147 | playground | fine | **none** | 1 | 5.7 x 4.3 x .3 | no | |
| Seesaw; spring horse | NyParkPlay.cpp:148-158 | playground | fine | .16,.35,1.7; .2,.45,.45 | 1; 2 | 3.4 long; .9 h | no | |
| Ball court mesh fence and gates | NyParkPlay.cpp:201-221 | 25 x 14 m, two corner gates 2.2 m | fine | half thick .05, y 1.8 :217 | 1 ring | 3.6 h | no | chain link |
| Basketball hoop | NyParkPlay.cpp:185-200 | ends of the court | fine | post .10,1.4,.10 | 2 | post 3.4, ring 3.05 | no | board not solid |
| Court lamp | NyParkPlay.cpp:223-224 | court | big | .09,2.6,.09 | 2 | 5.2 h | lamp | |
| Stone chess table; stool | NyParkPlay.cpp:228-248 | chess corner | fine | .46,.38,.46 :243; .2,.23,.2 :246 Stone | 6; 12 | .92 sq x .76; .45 h | no | chessmen on top: loose trifles |
| Menagerie: seal pool, aviary, goat pen, gate piers | NyParkPlay.cpp:252-362 | W side | big + fine | pool :273; aviary 307-308; rails :339; piers :359 | 1 each, 2 piers | pool r 6.5 x .62; aviary r 2.7 x 5.7; piers .7 x .7 x 3.6 | text board "MENAGERIE" at 2.95 | 3 goats and a barrel drawn, not solid |
| Statue on a plinth, bronze | NyParkPlay.cpp:364-382 | c +-14.5 | big | plinth .80,1.02,.80 Stone :372 (figure above is not solid) | 4 | 1.6 sq x 4.3 | text | |
| Equestrian "General Hale" | NyParkPlay.cpp:383-395 | N walk | big | .85,1.0,1.6 | 1 | 1.7 x 3.2 x 5 | text | |
| Obelisk "1811" | NyParkPlay.cpp:396-408 | S walk | big | yes | 1 | plinth ~2 sq, 9 m | text | |
| Bronze dog BISCUIT | NyParkPlay.cpp:409-417 | by the playground | fine | plinth .42,.22,.7 | 1 | ~1.4 h | text | |
| Other benches and lamps of the attractions | same kit | NyParkPlay.cpp:160,222,249,361; NyParkSights.cpp:236,271,326,440 | fine / big | as above | ~20 benches, 1 lamp | | lamp | |

## 2. Play: Pier 19 (NyPlay*.cpp)

Reachable: **no**. The deck is 1.2 m up, six steps and a 5.3 m wide entry are the only way.

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Rails, gate posts | NyPlay.cpp:304-314 | edge of the deck | Quay 90/0, 70/150 | yes | 1 ring, 2 posts | 1.08 h | text | |
| Tavern building | NyPlay.cpp:105-210 | on the deck | big | yes | 1 | building | text, lamps, glass | |
| Handball wall | NyPlay.cpp:213-219 | on the deck | big | yes | 1 | .32 x 6.1 x 4.9 h | no | |
| Landing pad lights | NyPlay.cpp:251-256 | circle | fine | none | 12 | small | glow | |
| Sky Tours office; wind sock pole; BOAT HIRE float and post | NyPlay.cpp:257-293 | on the deck / float | big | office, pole yes; hire post none | 1 each | 4.4 x 2.9 x 2.7; 5.2 h | text | |
| Lamps 3+1, benches 5+2, bollards 3 | NyPlay.cpp:208, 321-324 | deck | kit | yes (kit) | 4 / 7 / 3 | kit | lamp | |
| Balls, boats, darts, cue | NyPlayThings.cpp; game NyPlay.h:104-135 | thrown by the player | mover / per frame | none | few | .12-.24 | no | loose already |

## 3. Harbour (NyHarbour*.cpp)

Reachable: only the promenade at grade (x 735-765, z +-960). Piers, docks and floats stand at y 1.2 behind steps whose first tread is .20 m, more than a normal car's clearance + .02 (.19); a chassis with .22 m clearance could get its wheels on the first step, the .40 m second one stops it.

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Promenade bench, lamp, tree, railing (base) | NewYork.cpp:762-790 | benches x 761.5 every 16 m, lamps x 757.5 every 32 m, trees x 744, railing x 764.6 | fixture / tree system / block box | fixtures; railing .06,.52,len | ~115 / ~60 / ~100 (1920 m / step) | lamp 3.9 | lamp | base file; the railing keeps cars out of the river |
| Coin viewer | NyHarbour.cpp:122-130 | promenade() 113-142: every 16 m at x 763.7, viewer / life ring / bollard by turns, not in front of piers | fine 70/150 | .17,.75,.17 Metal | ~33 (119 places minus doors, a third) | .5 x .5 x 1.5 | glass eye | loose head on a pedestal |
| Life-ring frame | NyHarbour.cpp:131-139 | same | fine | .08,.95,.45 Metal | ~33 | .9 w x 1.9 h | no | ring would come off |
| Bollard | NyHarbour.cpp:92-95, 140 | same | fine | .2,.33,.2 Metal | ~33 | .52 round x .66 | no | iron, cast in |
| Pier steps with cheek walls | NyHarbour.cpp:47-58 | at 9 pier doors, x 761.8-764.2 | big | steps; walls 1.4,.77,.31 Stone :58 | 9 / 18 | 2.9 x .68 x 1.54 | no | granite |
| Iron gatepost with lantern, name board | NyHarbour.cpp:59-75 | on each pier's edge | big | .2,2.3,.2 Metal :64 | 18 | 4.6 h, board at 5 m | text, glow, lamp :67 | behind the steps |
| Pier 17: kiosks 3, planters 6, benches 16, lamps 12, bins 6, bollards 4, pavilion | NyHarbour.cpp:145-263 | on the deck | big / fine | kiosk 1.75,1.4,1.2 Wood; rest by kit | as listed | kiosk 3.5 x 2.4 x 2.84; planter 3.2 x 1.5 x .56; bin .56 sq x .96 | text, glow, lamps | not reachable |
| Pier 21: crates and barrels ~14 groups, skiff on trestles, mast, bollards ~14 | NyHarbour.cpp:266-383 | on the deck | fine | groups 1.0/.7,.55,.7 | as listed | | no | not reachable; wood, loose |
| Marina hut, flagstaff, ~24 boats, 14 power posts | NyHarbour.cpp:386-489 | floats | big / fine | boats :465; posts none | as listed | | lamp | water |
| Floating bath: cabins, cafe, 14 loungers, 7 parasols, guard chair | NyHarbour.cpp:492-605 | on the pontoon | fine | loungers, parasols **none** (571-586) | as listed | | text | water |
| Cargo dock: crane legs, 12 container stacks, gravel bays, silos, reach stacker, 6 light masts 17 m | NyHarbourDock.cpp:208-369 | on the dock deck | big | yes; belt :303-310 none | as listed | stacks 7.6 x 2.6 n x 12-25 m | lamps | not reachable (1.2 m) |
| Ferry terminal: rails, gates, ticket booths | NyHarbourDock.cpp:69-205 | on the dock deck | big | yes | 1 | building | text, lamps | not reachable |
| Boats, tugs, helicopters, gulls | NyHarbourMove.cpp | water and air | movers | none | | | | not reachable |

## 4. Shore: Halcyon Shore (NyShore*.cpp; x 2760..3132, z -900..-588, ground y 0.012)

Draw patches of this kit (NyShoreKit.h:70): wide 88 m squares, no range; mid 72 m / 330 m; fine 48 m / 130 m; tiny 26 m / 46 m. "kit" = NyShoreKit.cpp. Surf Row, the midway, the rides and the lawns are on the flat and open to the street (see section a); the boardwalk (1.2 m solid slab, z -824..-800) shuts off the sand and everything on the boardwalk.

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Lamp post of Surf Row | NyShore.cpp:123 | :119-130, two rows x 2778..3108 step 30, 5.4 m either side of the row's middle | fine/mid | yes, post box Metal | 24 | 4.6 h | lamp, globes | iron; falls whole |
| Park lamp, three globes | NyShore.cpp:37-56 | :110-117 | fine/mid | .13,2.2,.13 Metal | 28 | 5.15 h | lamp, glass globes | iron |
| Bench | kit; NyShore.cpp:125, :131-138 | Surf Row 24, park spots 18, midway and playground few, band shell 42 (NyShoreWalk.cpp:272-277) | fine | yes, kit bench box | ~90 on the flat, ~47 more on the boardwalk (NyShoreWalk.cpp:147-149) | ~1.8 x .6 x .9 | no | wood on iron |
| Tree in a stone tub | NyShoreKit.cpp:226-230 | NyShore.cpp:127 | tree system + fine tub | .7,.21,.7 Stone | ~20 | tub r .85 x .42 h | no | tub would slide, tree tip |
| Litter bin | NyShoreKit.cpp:221-225 | NyShore.cpp:128, :131-138, NyShoreStalls.cpp:311-316, NyShoreWalk.cpp:167 | fine | .27,.5,.27 Metal | 24+9+4 on the flat, ~12 boardwalk | r .31 x 1.0 h | no | light, first to fly |
| Planted bed | NyShore.cpp:16-36 | :101-108 | fine | yes Stone :23 | 9 | kerb .32 h | no | permanent masonry; .32 m is above every bumper line, stops a car |
| Gateway, two lattice towers with neon | NyShore.cpp:143-252 | once at the west end | wide | 1.7,1.1,1.7 Metal :147 | 2 towers | 3.4 sq x 20 h, 18 m clear | neon text, lamps | a building, not a prop; solid only 2.2 m high |
| Ticket booth | NyShore.cpp:240-251 | by the gateway | mid/fine | .95,.55,.8 + upper box :249 | 2 | 1.9 x 1.6 x 3.4 | text, lamp, glass globe | wood |
| Iron park fence, east side | NyShore.cpp:327-330 | along x 3131.7 | mid | yes, fence box half thick .05 (kit:123) | 1 run | 2.2 h | no | panels would come out |
| Storm fence of laths | NyShore.cpp:332-337 | dune foot | fine | **none** | 110 laths | ~1.2 h | no | drawn, drive-through; on the sand side |
| Band shell stage, piano, drum kit, speakers, stools | NyShoreWalk.cpp:190-299 | once, x 2768-2846 | mid/fine | stage 1 m yes; instruments on top | 1 | stage 1 m h | lamps | instruments not reachable (on the stage) |
| Hedge round the band shell | NyShoreWalk.cpp:262-271 | 12 m gap east | mid | yes, Surface::Dirt | 1 ring | ~1 h | no | soft, should give way |
| White pole with strings of bulbs | NyShoreWalk.cpp:284-298 | round the benches of the band shell | fine | .1,2.8,.1 | 8 | 5.6 h | lamps, glow bulbs | falling one pulls the strings of its neighbours |
| Playground: picket fence | NyShoreWalk.cpp:311-315 | 6 m gap W | fine | yes | 1 ring | 1.0 h | no | wood laths |
| Playground: climbing ship | NyShoreWalk.cpp:316-373 | once | mid | several boxes | 1 | large | no | wood |
| Playground: spray hoop | NyShoreWalk.cpp:377-385 | in a row | fine | .07,.8,.07 (feet) | 3 | ~2 h | no | pipe |
| Playground: whale | NyShoreWalk.cpp:386-392 | once | fine | 1.5,.7,.8 | 1 | 3 x 1.6 x 1.4 | no | concrete |
| Playground: spring beast | NyShoreWalk.cpp:394-405 | row | fine | .18,.45,.4 | 4 | ~.9 h | no | light |
| Playground: swing, benches, neon entry posts | NyShoreWalk.cpp:406-421 | once | fine | yes | 1 / 2 / 2 | posts 3.4 h | neon text | |
| Midway game booth | NyShoreStalls.cpp:67-94, prizes 96-112 | midway z ~-707 | mid/fine | counter and walls | 5 | ~4-6 wide x 3 x 3.7 + gable | text, lamps | timber hut; prizes would scatter |
| High striker | NyShoreStalls.cpp:286-307 | midway | mid | foot 1.3,.2,.9 :288; board .55,3.0,.12 :289 | 1 | 6.75 h | lamps, text | tall and thin: a classic faller |
| Snack kiosk (POLAR PETE, FLOSS, TWISTS, HOT NUTS, LEMON AID) | NyShoreStalls.cpp:114-177 | :308-309, x 2965 step 11.8, z -700.6 | mid/fine | walls | 5 | 4.1 x 2.9 x 3.0 + board | text, lamp | |
| Kiosk table with 3 chairs, half with a parasol | NyShoreKit.cpp:202-220 | NyShoreStalls.cpp:311-316 | fine | table .42,.37,.42 Metal; **chairs and parasol none** | 8 tables, 24 chairs, 4 parasols | table r .54 x .75; parasol 2.6 h | no | light metal |
| Mad Tea cups: disc, posts, railings, operator box | NyShoreSpin.cpp:38-97 | once | mid | disc r 9.6 x .34 :42; posts .11,1.9,.11 :51; rails :59,:96; box :90 | 1 (8 posts) | 19 across | lamps, text | cups are movers :98-131, no solids |
| Bump Hall (dodgems): posts, front rails, cash box | NyShoreSpin.cpp:133-212 | once | wide/mid | step .30 :138; posts .13,2.1,.13 :155,:162; rails :176; box :209 | 1 | 30 x 22 | neon | open hall, .30 step stops a car |
| Little railway: pale fence, platform, windmill, tunnel, pond edge | NyShoreSpin.cpp:270-337 | once | mid/fine | fence .8 h yes; windmill 1.0,1.8,1.0 :316; pond :286 | 1 | windmill 4.7 h | text | engine and vans are movers :338+, no solids |
| Log flume: trestle legs, pool walls, deck, pines, crates of logs, fence | NyShoreFlume.cpp:10-174 | once, x 2958-3090 | wide/mid | legs .14,.9,.14 :59; walls :81-83; pines .16,1,.16; crates 1.6,.5,.75 :150-166; fence 1.1 :169-173 | 1 | large | text, lamps | legs hold a structure up; logs loose |
| Hotel Mortlake porch, Topsy Hall slide steps, sideshow platform, rope posts, ticket desk | NyShoreGhost.cpp:162-165; NyShoreFun.cpp:216-217; NyShoreShow.cpp:87-95 | fronts of the buildings | mid/fine | porch posts .1,1.6,.1; platform 1.3,.4,.8; desk .6,.55,.5; **rope posts none** :89-94 | 1 each, 2 rope posts | desk 1.2 x 1 x 1.1 | text | desk and posts loose, the rest building |
| Aquarium entrance canopy, seal pool, stands, benches | NyShoreSea.cpp:121, :233-255 | once | mid | posts .06,1.6,.06; pool wall 1.4 h | 1 | pool wall 1.4 h | text | canopy posts thin |
| Surf Row clock, barber pole, gate wheels | NyShoreStreet.cpp:493-534 | on shop fronts | movers | none | 3 | | glow | on walls |
| Boardwalk: 47 benches, 15 lamps 5.8 m, 12 bins, 6 telescopes, 3 pavilions, 6 showers, rails, 4 food carts, 2 weighing machines, clam bar deck | NyShoreWalk.cpp:10-186; carts NyShoreFood.cpp:204-234; scales :235-242; clam bar :121-200 | on the slab 1.2 m up | mid/fine | yes; cart 1.0,.32,.5 raised at y .75; **scale: only its .3 m foot** | as listed | cart 2.0 x 1.0 x 2.5 | text, glow, lamps | not reachable by a car: stairs only |
| Beach camp: towels, parasol, cool box, chairs, ball, castle | NyShoreSand.cpp:17-68 | :104-117, by hour and weather | fine/tiny | **none at all** | up to 175 camps, ~140 parasols | parasol ~2.2 h | no | not reachable today; if a car gets on the sand everything here is a ghost |
| Lifeguard hut, volleyball court, jetty, hire stand, rule board | NyShoreSand.cpp:69-98, :120-134, :136-143, :145-166, :167-176 | :119 and same lines | mid/fine | hut, posts .08,1.25,.08, jetties, surf rack 1.7,1.0,.12, board .07,1.2,.07; **net and 9 folded chairs none** | 3 / 2 / 3 / 1 / 4 | hut ~4 h | text | sand only |

## 5. Landmark plazas (NyLandmarksA*.cpp, NyLandmarksB*.cpp; Manhattan)

Kits: "A" = NyLandmarksAKit.cpp, patches fine 80 m / 250 m, small 60 m / 120 m (NyLandmarksAKit.h:55). "B" = NyLandmarksBSite.cpp, patches fine 60 m / 250 m, mid 60 / 160, tiny 60 / 90 (NyLandmarksBKit.h:109). NyHalls*.cpp are interiors only: nothing outdoors.

### 5.1 Common kinds, one maker each

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Bollard A | A:550-559 | Plaza court NyLandmarksAPlaza.cpp:368 (18); Terminal island NyLandmarksATerminal.cpp:322 (11); Spire passage NyLandmarksASpire.cpp:314-315 (14, pitch 2.5) | small | .12,.47,.12 Metal :557 | 43 | r .15 x .95 | no | anchored steel; should bend or hold, not fly |
| Bollard B | B:235-243 | Courthouse :354 (13, pitch 2.5), Market :478 (18, 2.24) and :318, Museum :430 (22, 2.48), Wedge :390 (8, 1.9), :391 (19, 2.0), :491 (19, 3.0) | tiny | .1,.45,.1 :241 | ~105 | r .13 x .92 | no | same |
| Lamp post A | A:451-471 | Library :138,:450,:508-512; Crown :337; Terminal :319-320; Spire :312 | fine/small | .1,h/2,.1 Metal :470 | ~25 | 3.6-4.6 h, 1-5 globes | lamp, glass globes | cast iron |
| Lamp post B | B:204-222 | Cathedral :609,:676-677; Courthouse :343,:345,:434,:449; Market :465,:473,:531,:552; Museum :382,:428; Wedge :387-388,:449,:452,:467,:489 | fine/mid | .12,h/2,.12 Metal :221 | ~50 | 3.6-4.6 h, 1-4 globes | lamp, glass | cast iron |
| Glass-head lamp column | NyLandmarksAPlaza.cpp:210-218 | :286-287, :347-348 | small | .08,.45h,.08 | 10 | 3.6 h | lamp, glass | thin |
| Bench A | A:508-518 | Library :145,:447-448,:508-512; Crown :335-336; Plaza :349; Terminal :345; Spire :310-311 | small | .95,.23,.25 Wood :517 | ~56 | 1.9 x .5 x .93 | no | |
| Bench B | B:130-146 | Cathedral :607; Courthouse :343,:348,:434,:450; Market :472,:550; Museum :383,:419; Wedge :385-393,:451,:463-465,:472 | mid/tiny | .9,.23,.28 Wood :145 | ~62 | 1.8 x .56 x .9 | no | solid .46 h, back above it not |
| Planter A (some with tree or hedge) | A:520-535 | Library :392; Crown :333,:448; Plaza :345,:437-443; Terminal :310-311; Spire :308 | fine | yes if h >= .25 :534, Stone | ~25 | 3-16 x 3-12 x .45-.6 | no | masonry, permanent |
| Planter B | B:148-161 | Courthouse :344; Wedge :385,:468 | fine | :160 Stone | ~10 | 1.3-1.8 sq x .7-.8 | no | small ones could shift |
| Tree with grate | A:537-548, B:163 | all plazas; Library :444 (32 planes) | tree system | trunk box by tree system | ~120 | | no | |
| Café table with 3 chairs, some with parasol | B:173-202 | Courthouse :351-352, Market :476, Museum :421-422, Wedge :386,:447 | mid/tiny | table .4,.37,.4 ThinMetal :201; **chairs, parasol none** | 24 tables, 72 chairs, ~14 parasols | table ~.8 x .74; parasol r 1.35 x 2.6 | no | light |
| Restaurant table with parasol and 3 shell chairs | NyLandmarksAPlaza.cpp:350-366 | court behind the Plaza | small | table .45,.38,.45; **rest none** | 8 | ~1.9 across | no | |
| Reading-garden table with 2 chairs | NyLandmarksALibrary.cpp:403-414 | :449 | small | **none** | 14 | ~.7 table | no | wholly a ghost |
| Kiosk with name (LATE EDITION, OYSTER BAR, CHOWDER, ICES, HOT NUTS, PRETZELS, COFFEE AND PIE, BOOKS, FLOWERS) | B:281-324 | Courthouse :340; Market :477,:554; Museum :420; Wedge :445-446,:486-487 | mid/tiny | 1.6,1.5,1.08 Wood :323 | 9 | 3.2 x 2.0 x 3.55 | text, glow, lamp | timber hut with goods |
| Hexagonal garden kiosk | NyLandmarksALibrary.cpp:469-486 | same | fine | 1.8,1.4,1.8 Wood :484 | 2 | r 1.9 x 4.5 | lamp, glass | |
| Flagpole | A:490-506, B:245-264 | Library :137 (2, 17 m), Plaza :288 (3, 15 m), Terminal :318 (2, 14 m), Courthouse :346 (2, 13 m), Museum :424-425 (2, 11 m) | fine | .12,2.0,.12 (A:505); **B's maker none**, callers add it (:347, :425) | 11 | 11-17 h | cloth | very tall faller |
| Urn on a pier | A:350-360 | Library :131-136, :517-521; Museum :387-389 | small | pier yes, **urn none** | ~10 | ~.9 h | no | loose on top |
| Statue on a plinth | B:326-341; Terminal :313-316; Library lions :117-128 | Cathedral :610; Courthouse :338,:435; Museum :362-363; Wedge :389; Terminal founder; Library 2 lions | fine | two Stone boxes :339-340; founder 1.6,1.3,1.6; lion 1.3,1.8,2.45 :127 | 10 | 2.5-7 h | carved text | heavy; permanent |
| Steel or stone sculpture (Tidewrack; steel leaves; cairn) | NyLandmarksAPlaza.cpp:187-207; NyLandmarksBMuseum.cpp:364-379 | same | fine | feet .7,1.1,.7 :203; 1.2,1.75,1.2; 1.2,1.7,1.0 | 3 | up to 9 h | name plate **none** :205 | permanent |
| Fountain or basin | B:343-380; Library :487-507; Crown :329; Plaza :269,:342; Museum :350-361,:404-418 | as cited, Cathedral :604, Courthouse :431, Wedge :459 | fine | two crossed boxes B:378-379, rims .42-.6 h | 10 | r 2.6-6.5, or 15 x 7 | some glow, lamp | masonry |
| Hedge | B:114-127 | Cathedral, Courthouse, Museum, Wedge | fine | yes, Surface::Foliage :126 | ~20 runs | ~1 h | no | should give way |
| Iron railing / fence | B:86-112; Terminal :394,:400 | Cathedral :656-665, Courthouse :437-438, Market :548-549, Museum :386 | fine | half thick .07 Metal :111 | ~15 runs | 1.9-2.3 h | no | panels |
| Gate pier | Cathedral :666-669; Courthouse :439; Museum :387-389; Market :537-541 | same | fine | yes, Stone | 8+6+2+4 | .7-.8 sq x 2.4-2.9 | no | masonry |
| Stone balustrade | A:323-348 | Library :112-115, :514-523 | fine | yes | ~10 runs | 1.0 h | no | |
| Cycle rack, about half the hoops with a bicycle | B:382-409 | Courthouse :353,:445; Market :479,:553; Wedge :453,:490 | tiny | one box n/2 x .4 x .32 Metal :408 | 8 racks, ~45 hoops, ~22 bicycles | hoop .83 h | no | the bicycles are the loose part |

### 5.2 One place only

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Orange tree in a wooden tub | NyLandmarksALibrary.cpp:139-144 | library terrace | small | yes Wood | 4 | 1.0 x 1.0 x .85 | no | 1.2 m up, not reachable |
| Steel dustbin | NyLandmarksACrown.cpp:453-457 | back lane | small | one box for all five 2.4,.475,.35 :458 | 5 | r .35 x .98 | no | one box must become five |
| Theatre ticket booth | NyLandmarksACrown.cpp:374 | under the marquee | small | yes | 1 | ~1.5 sq x 2.5 | text, glass | |
| Travertine block, name block THORNE PLAZA | NyLandmarksAPlaza.cpp:276-285, :290-293 | on the .45 terrace | fine | yes Stone | 8 + 1 | .9 x 3 x .45; 5.6 x .7 x 1.0 | text | terrace edge stops a car |
| Taxi rank roof on iron posts | NyLandmarksATerminal.cpp:330-345 | yard, island .14 h | fine | posts .15,1.7,.15 :343 | 1 roof, 5 posts | ~3.4 h | 3 lamps | posts carry the roof; reachable |
| Mail cart | NyLandmarksATerminal.cpp:402-409 | yard | small | one box for all 4.7,.6,1.0 Wood :410 | 5 | 1.0 x 2.0 x 1.3 | no | on wheels, loose |
| Goods crate | NyLandmarksASpire.cpp:365-369 | goods yard | small | one box 3.5,1.05,.65 Wood | 9 | ~.8 | no | |
| Dumpster | NyLandmarksASpire.cpp:370-376 | goods yard | small | one box 4.6,.7,.75 Metal | 4 | 1.9 x 1.3 x 1.4 | no | heavy, slides |
| Oil tank | NyLandmarksASpire.cpp:377-380 | goods yard | small | 3.5,1.3,1.1 | 1 | 7 x 2.2 x 2.6 | no | |
| Open yard gate leaf | NyLandmarksASpire.cpp:357-362 | goods yard | small | **none** | 2 | ~3 h | no | ghost |
| Parish notice board | NyLandmarksBCathedral.cpp:516-526 | parvis | mid | yes | 1 | 1.9 x .12 x 2.3 | text | on two posts |
| Subway entrance of the square | NyLandmarksBCourthouse.cpp:285-318 | :339 | fine | walls :314,:317 | 1 | | text, lamp | permanent |
| Market stall with striped cloth | NyLandmarksBMarket.cpp:375-415 | :452-454 (16 along the south pavement), :474 (2), :529-530 (21 in the yard, 3 rows of 7) | mid/tiny | trestle 1.45,.475,.48 Wood :415; **poles and cloth none** | 39 | 3.2 x 2.0 x 2.72 | name text | fruit, cheese, cloth: the richest scatter of all |
| Crates in a stack | NyLandmarksBMarket.cpp:321-332 | :313,:455,:531 | tiny | :331 Wood | ~20 stacks | .9 x .7 x n*.4 | no | |
| Barrel | NyLandmarksBMarket.cpp:333-340 | :313,:456,:531 | tiny | :339 Wood | ~12 | r .31 x .85 | no | rolls |
| Flower stand | NyLandmarksBMarket.cpp:417-429 | :468-469 | tiny | .63,.4,1.0 Wood | 4 | 1.26 x 2 x ~1 | no | |
| Hand cart | NyLandmarksBMarket.cpp:431-442 | :470, :533-534 | tiny | .62,.43,.95 Wood | 4 | 1.2 x 1.9 x ~.9 | no | on wheels |
| Box van HALE FISH / DELL FARMS | NyLandmarksBMarket.cpp:342-372 | :316-317 | mid | 3.1,1.55,1.1 ThinMetal :371 | 2 | 6.2 x 2.2 x 3.15 | text, glass | a mesh with a box, not a car of the traffic |
| Water tank on legs | NyLandmarksBMarket.cpp:564 | yard | fine | legs .4,2,.4 | 1, 4 legs | tank 13 m up | text | structure |
| Street clock | NyLandmarksBWedge.cpp:346-364 | :375 | fine | .45,2.9,.45 Metal | 1 | 5.8 h | glow faces, lamp | tall iron |
| Pergola columns | NyLandmarksBWedge.cpp:413-430 | :471 | fine | .2,1.35,.2 | ~42 | 2.7 h | no | carry beams |
| Chess table with two stools | NyLandmarksBWedge.cpp:474-485 | garden | tiny | .42,.39,.42; stools .2,.24,.2 Stone | 6 + 12 | .84 sq x .78 | no | stone, anchored |
| Raised bed | NyLandmarksBWedge.cpp:394-411 | square | fine | yes | 5 | .6 h | no | |

## 6. Civic buildings (NyCivic*.cpp)

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Hospital canopy post | NyCivicCare.cpp:183-185 | main door | patch | .07,1.6,.07 Metal | 2 | 3.2 h | text on the canopy | carries the canopy |
| Guard post at the ambulance door | NyCivicCare.cpp:201-203 | either side of the door | patch | .09,.5,.09 | 2 | 1.0 h | no | anchored |
| Hotel canopy on brass posts, carpet | NyCivicHotel.cpp:101-108 | main door | patch | posts .05,1.5,.05 | 1 canopy, 2 posts | 3 x 2.6 at 3.1 h | lamp, text | posts very thin, would go first |
| Letter boxes in the post office wall | NyCivicMoney.cpp:282-300 | street wall | patch | .27,.675,.25 Metal | 2 | .54 x .5 x 1.4 | text | on the wall |
| Patrol car (static) | NyCivicGear.cpp:517-561 | precinct garage NyCivicWatch.cpp:332-333 | patch | .90 x .95 h + cab, ThinMetal :560-561 | 2 | 4.9 long | glass, text | indoors, but the garage door 6.2 x 3.7 m (:110) is open to the ground: a car can drive in and hits a wall-like mesh |
| Ambulance (static) | NyCivicGear.cpp:562-599 | NyCivicCare.cpp:257, door 5.4 x 4.0 (:155) | patch | :598-599 | 1 | 2.1 x 5.8 x 2.7 | glass, text | same |
| Fire engine (static) | NyCivicGear.cpp:600-659 | NyCivicWatch.cpp:443, door 4.4 x 4.0 (:392) | patch | :659 | 1 | 2.44 x 8.35 x 2.6 | glass, text | just inside the door |
| Overhead: green globes, wall flags, theatre and cinema canopies | NyCivicStage.cpp:163-168; NyCivicScreen.cpp:144; NyCivicWatch.cpp | walls | patch | canopies yes | ~10 | > 3 m up | glow, text | not reachable; one summary line |

## 7. Seasons (NySeasons*.cpp; game side game/NySeasonsLife*.cpp)

How they live: every thing is a `SeasonPlace` found once by the planner; `NySeasons` builds a merged patch per 40 m cell and layer near the eye, so **nothing here has a mesh of its own**: taking one thing away means rebuilding its cell. Layers (NySeasonsBench.cpp:48-51): Tall 900 m, Hung 165, Stand 100, Ridge 90, Cap 70, Fallen 60, Small 52, Frost 42. Solids are collected at NySeasons.cpp:387-399 (within 90 m) and enter the ordinary pool through `seasons.solids()` (main.cpp:3331, within 45 m), refilled when `solidsVersion()` changes (main.cpp:8569). Rules: streets `streetRules` in NySeasonsPlaces.cpp ("P"), the two squares `squareRules` in NySeasonsSquares.cpp:30-180 ("S"). The two squares are Hamilton Green side about (-60, 330) and Kings Plaza about (2249, 214).
Street things stand `.32 m` inside the kerb (P:37-44): the first things a car mounting the pavement meets.
Counts for streets are **upper bounds**: about 135 km of pavement edge (docs/city/NEW_YORK.md:387) divided by the rule's step, times the share of the draw; the planner drops what does not fit. Only one season at a time is up. Dates: NySeasonsDates.cpp:30-49 (day of the year).

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Great fir with lights | NySeasonsSquare.cpp:18-78 | S:113-139 | Tall | .22,.15,.22 feet :68; 1.45,.45,1.45 box :75; stem .3,1.0,.3 :76 | 2 | 13-19 h | glow, lamps | days 326-4; guy ropes; huge |
| Ice rink: boards, lamp masts | NySeasonsSquare.cpp:111-173 | S:113 | Stand | boards .5 half high Wood :163; masts .15,.6,.15 :173 | 2 | 22 x 14 / 18 x 11 / 15 x 9 | lamps | boards 1.0 h would break panel by panel |
| Skate hut | NySeasonsSquare.cpp:185-220 | S | Stand | 2.2,1.25,1.18 + bench Wood | 2 | 5.2 x 4.5 x 3.7 with roof and bench | text, lamp | |
| Market hut (goods: toys, glass balls, biscuits, candles...) | NySeasonsSquare.cpp:225-350 | S: 1+8 a square; P:209 kerb of avenues, step 74 m, 1 in 3 | Stand | 1.25,1.1,1.0 Wood :350 | 18 + up to ~130 | 3.0 x 2.65 x 2.95 | text, lamp | timber; goods scatter |
| Firs for sale in a rail | NySeasonsSquare.cpp:356-401 | S:140-144 (2); P:208 step 74 m, 1 in 6 | Stand | h,.6,.45 Wood :401 (h = half length 3.4) | 2 + up to ~300 | 6.8 x 1.2 x ~2.2 | text, lamps | trees would fly singly |
| Singers' steps | NySeasonsSquare.cpp:405-410 | S | Stand | three tread boxes, .275 deep, Wood | 2 | ~4 x 1.7 x .9 | no | |
| Menorah; kinara | NySeasonsSquare.cpp:424, :449 | S | Stand | .75,.25,.45 Stone :426 (arms above **none**); .95,.43,.3 Wood :457 | 2; 2 | 2.6 x .9 x ~3; 2.0 x .64 x 2.0 | glow | |
| Heap of presents | NySeasonsSquare.cpp:477-493 | S (2 each); P:210 step 74, 1 in 6; P:182 walls 12 % | Stand | two boxes ~1.0,.5,.46 x scale Wood | 4 + up to ~300 | ~2 x 1.6 x 1.0 | glow | cardboard: lightest scatter |
| Two potted firs at a stoop | NySeasonsWinter.cpp:250-275 | P:165, doors with a stoop | Stand | **none** | hundreds, not derivable | pot r .21, fir 1.15-1.4 h | glow | |
| Yard figure: wire deer, air snowman, sugar sticks... (5 looks) | NySeasonsWinter.cpp:312-370 | P:201, 55 % of front yards (Kings, wooden houses) | Stand | **none** | not derivable | 2.0 x 1.25 x 2.0 | glow | air-blown or wire: should flatten |
| Kerb ridge of ploughed snow | NySeasonsSnow.cpp:19 | P:233-252, whole kerb in 7 m pieces, gaps at doors, crossings, hydrants | Ridge | **none** | ~15,000 pieces at most | up to 7 x .7-.92 x .3-.5 | no | by weather, days 318-92; car drives through, no drag |
| Corner snow heap | NySeasonsSnow.cpp:51-69 | P:253-254, 70 % of kerbs, 6.6 m from the corner | Stand | .52r,.28y,.42r Stone, only 3 of 4 (`seed & 6`) | up to ~650 | ~2 x 1.5 x .85 | no | a stone-hard box in soft snow |
| Wall drift, slush, step snow | NySeasonsSnow.cpp:72,75,161 | P:255-262,:282 | Fallen/Cap | none | thousands | < .3 h | no | decal-like |
| Snowman | NySeasonsSnow.cpp:179-229 | P:315 greens (14 in the park, 4 in others), P:320 streets, P:324 40 % of yards; S 2 | Stand | .34s,.5s,.34s Stone :229 | up to ~400 | r .4 x .95-1.55 | no | should burst into three balls |
| Snow fort | NySeasonsSnow.cpp:251-268 | P:316, 5 in the park, 1 in other greens | Stand | front wall only, .75r,.3,.16 | ~20 | 3 x 2 x .6 | no | |
| Orange trees in glazed pots, a pair | NySeasonsFeast.cpp:86-107 | S 3; P:342 shop windows of the old east side, 35 % | Stand | .24,.3,.24 Stone each | tens | pot r .25, 1.3 h | no | days 30-48 |
| Sweets stall; drum stand | NySeasonsFeast.cpp:120-176; :179-198 | S 5 + 2; P:344-348 old east side, step 27 m, 1 in 3 / rare | Stand | h,.42,.42 (h 1.3); drum .5,.62,.5 + .24,.34,.2 Wood | tens; few | 2.6 x 1 x ~2.2; drum 1 x 1.3 | text, lamp | |
| Night pens (crowd barriers) | NySeasonsFeast.cpp:251-266 | S:150-155, on the roadway | Stand | a,.53,.06 per run | 6 runs | 1.1 h | no | light steel, New Year's night (363-0) |
| Party stall | NySeasonsFeast.cpp:274-296 | S:150-155 | Stand | .95,.43,.38 Wood | 4 | 1.9 x .8 x ~2.2 | text, lamp | |
| Tulip tub | NySeasonsSpring.cpp:76-94 | P:381 beside shop windows | Stand | box .48 h Stone, or round .33,.22,.33 Wood | hundreds | 1.5 x .7 x .85 | no | days 88-138 |
| Street-cleaning cart | NySeasonsSpring.cpp:269-296 | P:399, step 160 m | Stand | .62,.45,.28 | up to ~840 | 3.35 x 1.0 x 2.0 with brooms | no | on wheels |
| Open hydrant spray | NySeasonsSummer.cpp:33 | P:447-456, 1 in 6 hydrants off towers | Small | none (the hydrant is a fixture of its own) | not derivable | spray 2 m | no | days 152-250; belongs to the hydrant |
| Café parasol with table | NySeasonsSummer.cpp:65-89 | P:462, 50-75 % of shop windows on the pavement | Stand | .34,.4,.34 (parasol none) | hundreds to thousands | 2.5 sq x 2.7 | no | summer |
| Ice cream van | NySeasonsSummer.cpp:91-141 | P:481-487 on the roadway, step 75 m, 1 in 3, where a van fits; P:492 one a green | Stand | 2.45,1.2,w | up to ~600 | 5.2 x 2.9 x 3.85 | text, glow, lamp, glass | a car-sized static box in the parking lane; no traffic car |
| Lemonade table | NySeasonsSummer.cpp:143-159 | P:477 step 75 m, 1 in 3 | Stand | .6,.32,.34 Wood | up to ~600 | 1.2 x .7 x ~1.6 | text | |
| Paddling pool | NySeasonsSummer.cpp:162-179 | P:478 side streets; P:496 35 % of yards | Stand | r,.17,r Wood | up to ~470 + yards | r .75-.8 x .34 | no | rubber and water |
| Deck chairs | NySeasonsSummer.cpp:182-209 | P:473 stoops; P:491 greens (20 in the park); S 5 | Stand | **none** | hundreds | row 1.9-2.8 x .9 x .9 | no | |
| Long table with benches | NySeasonsSummer.cpp:403-464 | P:538 step 90 m, half; S 4 | Stand | h,.37,.40 Wood (h 2.7) | up to ~590 | 5.4 x 1.6 x .9 | no | days 178-185, plates and food |
| Oil-drum grill | NySeasonsSummer.cpp:466-471 | P:539, :542 40 % of yards; S 2 | Stand | .48,.43,.3 | up to ~590 + yards | 1.0 x .6 x .95 | glow, smoke | |
| Balloon arch | NySeasonsSummer.cpp:546-562 | P:439 doors; S 2 | Stand | two foot weights .2,.5,.2 Stone | tens | 3.9 x .6 x 3.0 | no | Rainbow days 163-178 |
| Leaf heap | NySeasonsAutumn.cpp:44 | P:565 30 % of trees off the kerb, P:575 half of yards | Stand | **none** | hundreds | r .95 x .5 | no | should scatter; correct that it is not solid |
| Paper sacks of leaves | NySeasonsAutumn.cpp:60-80 | P:562, 20 % of half of the street trees | Stand | .9,.38,.17 Wood | hundreds | 4 sacks, 1.8 x .35 x .85 | no | light |
| Hay bales | NySeasonsAutumn.cpp:100-115 | P:576 step 150, P:628 step 170; S 3 | Stand | .93,.3,.24 Wood | up to ~850 | 1.9 x .5 x .6-1.0 | no | |
| Corn sheaf | NySeasonsAutumn.cpp:117 | P:576, :624 | Stand | **none** | up to ~450 + shops | r .4 x 1.9 | no | |
| Harvest board | NySeasonsAutumn.cpp:184-202 | P:624 22 % of shop windows, half | Stand | .55,.5,.36 Wood | tens to hundreds | 1.8 x .7 x ~1.6 | text | days 308-330 |
| Pie table | NySeasonsAutumn.cpp:204-221 | P:628; S 4 | Stand | h,.38,.38 Wood (h 1.9) | up to ~400 | 3.8 x .8 x ~1 | no | |
| Pumpkins on a stoop | NySeasonsFright.cpp:13-26 | P:583 50-90 % of stoops | Stand | **none** | hundreds | r .12-.27 each, up to 10 | glow, lamp | days 286-304; roll |
| Pumpkin slope for sale | NySeasonsFright.cpp:27-43 | P:605 step 110, 2 in 5; S 4 | Stand | h,.33,.58 Wood (h 1.3) | up to ~490 | 2.6 x 1.2 x .8 | text | rolls everywhere: best scatter of the seasons |
| Skeletons | NySeasonsFright.cpp:139-176 | P:596 stoops, :617 yards | Stand | .25,.5,.22 | hundreds | ~1.7 h | no | |
| Foam gravestones | NySeasonsFright.cpp:234-262 | P:614 yards | Stand | **none** | yards | .5 x .1 x .7 each | text, lamp | foam |
| Straw man | NySeasonsFright.cpp:264-291 | P:613, :617 yards | Stand | .12,.5y,.12 Wood | yards | 1.75 h | no | |
| Cauldron with two witches | NySeasonsFright.cpp:293-331 | P:606 step 110, 1 in 5 | Stand | .35,.35,.35 + two .25,.8,.25 | up to ~245 | 2 x .9 x 1.7 | glow | |
| Election yard signs | NySeasonsVotes.cpp:121-131 | P:657 60 % of yards | Stand | **none** | yards | .64 x .8 on wire | text | days 276-309; wire legs |
| Volunteers' table with parasol and board | NySeasonsVotes.cpp:132-156 | P:653 step 95 m, 1 in 3; S 2 | Stand | .75,.38,.33 Wood | up to ~470 | 2.6 x .8 x 2.3 | text | |
| VOTE HERE board | NySeasonsVotes.cpp:158-172 | P:650 schools, P:653 step 95 m, 1 in 3 | Stand | .34,.6,.25 Wood | up to ~470 | .72 x .52 x 1.28 | text | |
| Giant cap on its brim | NySeasonsVotes.cpp:258-285 | P:682 avenues, rare; S 1 | Stand | .8r,.5r,.8r | up to ~20 | r .85 | text | pennant years only |
| Scarf stall | NySeasonsVotes.cpp:288-314 | P:678 avenues, step 85 m, 1 in 4 | Stand | .95,.4,.36 Wood | up to ~80 | 1.9 x .8 x ~2 | text | |
| Ice machine, switch box, ladder, home-made snowmen, a fir being carried in | NySeasonsThingsBig.cpp:49; game/NySeasonsLifeIce.cpp:129-148; NySeasonsLifeNight.cpp:285-292; NySeasonsLifePlay.cpp:538-549 | by the hour, by the people of the season | mover | 1.0,.8,1.0; .24,.65,.16; .40,1.0,.40; .42,.6e,.42; .35,.8,.35 through EventSolid | 0-5 at once | 2.0 x 2.6 x 1.7; ... | text, glow | the only seasonal things with a mesh of their own |
| Salt cart, street piano | NySeasonsThingsBig.cpp:86, :99 | game/NySeasonsLife.cpp:371 (walks); piano by a person | mover | **none** | few | .6 x 1.1 x 1.0; 1.5 x .9 x 1.2 | no | |
| On lamp posts: garlands, light figures, flags, colours, team boards | NySeasonsWinter.cpp:146-176, NySeasonsSummer.cpp:391,:493, NySeasonsVotes.cpp:206 | P:154-158, :661-669 | Hung | none (the post is a fixture) | every avenue post in season | 2.5-5 m up | glow, text | **must fall with the lamp post** |
| Across the street: light strings, lanterns, bunting, banners, pennants, wash lines | NySeasonsWinter.cpp:31, Feast:15, Summer:333,:476, Votes:78,:190, Spring:201 | P:47-71 | Hung | none | hundreds | > 5.2 m up (P:64) | glow, text | not reachable; one summary line. Same for roof, wall and window things |

## 8. City events (game/CityEvents*.cpp; models NyEventThings*.cpp)

16 kinds at 51 places (docs/city/NEW_YORK.md:286), 2 to 4 a day, calendar CityEventsCalendar.cpp:34-150. All things are **movers**: one model each, a transform per copy per frame, so they can be moved singly at once. All solids go through `EventSolid` and are Surface::Wood whatever they are made of (main.cpp:3376). "S" = CityEventsStalls.cpp, "T" = CityEventsTrouble.cpp, "M" = CityEventsMarch.cpp, "W" = CityEventsShow.cpp.

| kind | made at | placed at, rule | drawn as (range) | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Road barrier (sawhorse) | NyEventThings.cpp:35-47 | CityEventsStage.cpp:185-206, across every shut road; police blocks CityPoliceRoad.cpp:171-176 | mover 170 | 1.2,.55,.25 (CityEventsStage.cpp:199); police 1.2+.15,.5,.15 | per gate max(2, width/3.1); police width/2.7 | 2.4 x .64 x 1.1 | glow lamp | **the first thing a player's car hits**; wood, breaks |
| ROAD CLOSED sign | NyEventThings.cpp:56-75 | CityEventsStage.cpp:201-203, 1.3 m before the gate | mover 150 | **none** | 1 a gate | 1.04 x .56 x 1.2 | text | |
| Traffic cone | NyEventThings.cpp:49-54 | CityEventsStage.cpp:204 (2 a gate); T:17 rings of 10; steam pipe pile T:149-157; police CityPoliceRoad.cpp:177, CityPoliceKerb.cpp:131,:188, CityPoliceFire.cpp:129 | mover 120 | **none** | 2-20 a site | .38 sq x .72 | no | |
| Market stalls: fruit, bread, cloth, games | NyEventThingsFair.cpp:39-116 | S:14-20; street fair 18 (S:104-113), market 12 (S:135-144), fair night 4 (S:181-185), park vendor CityPolicePeace.cpp:216 | mover 190 | counter only 1.45,.44,.36 (S:20); poles, roof **none** | 4-18 a site | 3.2 x 2.3 x 2.7 | glow bulbs, lamp at night | thin steel frame, cloth roof; bears, jars, fruit scatter |
| Pumpkins for sale | NyEventThingsFair.cpp:186-198 | S:139, every 4th stall | mover 110 | none | 3 | 2.2 x .9 x .6 | no | |
| Fruit crate | NyEventThingsFair.cpp:199-208 | market S:147-161 (7); protest M:250; candles in a power cut T:437 | mover 90 | none | 1-10 | .6 x .4 x .35 | no | carried by the player |
| High striker | NyEventThingsFair.cpp:118-134 | street fair S:73-80 | mover 220 | .3,2.4,.3 (S:77) | 1 | 1.44 x 1.9 x 5.3 | glow, text | tall faller |
| Bandstand with roof | NyEventThingsSky.cpp:134-144 | street fair S:56-60 | mover 220 | 3.6,.30,2.2 (platform only) | 1 | 7.2 x 4.4 x 4.1 | glow | |
| Bunting on two poles | NyEventThings.cpp:77-88 | S:43-50; 5 in the fair, 3 at fair night | mover 220 | **none, poles neither** | 3-5 | 14 across, 5.2 up | no | |
| Lantern table | NyEventThingsSky.cpp:203-207 | S:203-204 | mover 90 | .9,.36,.38 | 3 | 1.8 x .76 x .74 | glow, lamp | |
| Film lamp on a tripod | NyEventThingsWorks.cpp:22-38 | S:254-255 | mover 150/260 | .35,.7,.35 | 3 | 1.5 sq x 3.3 | glow, lamp | top-heavy |
| Film camera on a dolly, track | NyEventThingsWorks.cpp:40-53, :76-79 | S:244-247 | mover 110/90 | .75,.7,.45; track none | 1 + 2 | .84 x 1.5 x 1.9 | no | |
| Camera crane | NyEventThingsWorks.cpp:55-74 | S:261-264 | mover 170/200 | base .75,.9,.85; arm none | 1 | 1.4 x 1.6 x 2.1, arm 9.4 | no | |
| Reflector, folding chairs | NyEventThingsWorks.cpp:312-317, :81-91 | S:258, :268 | mover 110/70 | none | 1 + 3 | 1 h; .54 x .5 x .98 | no | |
| Lorry, food truck, flatbed, fire engine, carriage (static wagons) | NyWagon*.cpp, sizes NyWagon.h:36-58 | market S:144-145; film S:286-287; water main T:98; fire T:236-237, crane lift T:336; wedding W:245-247 | EventWagons mover | their box, whole height | 1-2 a site | 7.4-10 long | lamps, glass, text | **parked scenery, not the cars of game/CityService**: no mass, no damage |
| Parade floats: light, garden, clock, kettle | NyEventThingsParade.cpp:53-160 | M:96-110, 12 units along the route | mover 320 | 1.35,.55,4.0, **only while driving along z** (`fabs(sin(yaw)) < .2`, M:103) | 4 | ~2.7 x 8 x 3-5 | glow | in the turns drawn but not solid |
| Four balloons with ropes | NyEventThingsParade.cpp:190-280 | M:56-93 | mover 700 | none | 4 | 13-16 long, belly 5+ m up | no | ropes come down to 1 m |
| Marathon arch | NyEventThingsFair.cpp:136-147 | M:199-200 | mover 420 | feet .55,2.2,.55 | 1 | 10 x 1.1 x 5.6 | text | inflated: should buckle |
| Water table; mile sign | NyEventThingsFair.cpp:149-164 | M:204-205; :201 | mover 110/170 | .38,.38,1.2; **sign none** | 3; 1 | 2.4 x .76 x .85; 2.7 h | text | 36 cups each |
| Hole in the road, spoil heap, pipes, pump, tool chest, light mast, valve | NyEventThingsWorks.cpp:96-168 | burst main T:68-113 | mover 60-240 | pump .8,.7,1.1; heap 1.1,.4,.8; pipes .9,.3,2.0; mast .8,.7,1.1; valve .2,.45,.2; **hole and chest none** | 1-3 each | mast 5.2 h; heap 2.6 x 2 x .8 | glow, lamp | the hole is only drawn: no wheel falls in |
| Steam stack, open manhole | NyEventThingsWorks.cpp:126-140 | steam pipe T:133-134 | mover 220/90 | .5,1.5,.5; manhole none | 1 | r .62 x 3.0 | no | |
| Hoses, coil, jets | NyEventThingsWorks.cpp:191-210 | T:260-272; CityPoliceFire.cpp:57-129 | mover | none | 3-5 | flat | no | |
| Mobile crane, water tank in the sling | NyEventThingsWorks.cpp:241-306 | crane lift T:340-354 | mover 260-500 | truck 1.3,1.2,5.2; tank 1.5,1.45,1.5 while on the ground | 1 | 2.6 x 10.4 x 4, boom 26 m | glow | |
| Relay cabinet with door | NyEventThingsWorks.cpp:172-189 | power cut T:413-416; fireworks desk W:45-46 | mover 100 | .27,.8,.45 | 3; 1 | .92 x .54 x 1.6 | no | door separate model: would hang open |
| Ball game: backstop, bases, score board, two stands | NyEventThingsSky.cpp:87-116, :169-178 | park W:114-123 | mover 170 | backstop 2.3,1.8,.08 (wings none); stands .9,.55,3.0; **board none** | 1/4/1/2 | backstop 8.4 x 1.6 x 3.6; stand 6 x 1.8 x 1.3 | text | |
| Wedding: flower arch, flower posts, ropes | NyEventThingsSky.cpp:68-85 | W:227-232 | mover 140/80 | **none** | 1; 6 | 2.5 x .3 x 3.1; r .16 x 1.05 | no | |
| Snowmen in the making, drifts, sled | NyEventThingsSky.cpp:185-200 | first snow W:274-331 | mover 90-130 | .45,.7,.45 x size; rest none | 3 / 26 / 2 | 1.6 h | no | park lawns |
| Fireworks barge, mortars | NyEventThingsSky.cpp:50-66 | on the river W:42-43 | mover 700 | none | 1 + 6 | 24 long | no | water |

## 9. Small street scenes (game/StreetScenes*.cpp; models NyScenes*.cpp)

73 kinds in the table StreetScenesList.cpp:14-92 (hours, sky, days of the year, quarters). At most **18** at once within **72 m** of the eye (StreetScenes.h:226-228), on found free pavement (kinds "kerb" stand at the kerb, 1 to 2.25 m deep). Every thing is a mover of its own. Boxes: `SceneStage::solid` (half sizes and height), turned into EventSolid at StreetScenes.cpp:374-375. Files: Food / Trade / Works / Moves / Show / Games / Talk = StreetScenes<name>.cpp; model lines in NyScenes<Food|Trade|Works|Home|Play>.cpp.

| kind | made at | placed at | drawn as (range) | solid today (half x, z; height) | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Hot dog cart with parasol | NyScenesFood.cpp:11,:187 | Food:44-46, kerb, 10-23 h | mover 95 | .98,.34; 1.0 | 0-1 of a kind within 110 m | 1.9 x .7, parasol ~2.4 | text | on wheels; parasol not solid |
| Halal cart; coffee cart | NyScenesFood.cpp:42,:188-189 | Food:60-62; :77-79, kerb | mover 95 | 1.40,.60; 2.4 / 1.20,.52; 2.4 | 0-1 | 2.7-2.3 x 1.2 x 2.4 | text, glow, lamp, glass | box bodies |
| Chestnut cart; ice trike; tamale pram | NyScenesFood.cpp:81,101,121 | Food:95,111,156, kerb | mover 80-85 | .50,.36; 1.0 / .80,.32; 1.0 / .30,.26; .9 | 0-1 | 1.0-1.6 long | text | wheels |
| Fruit stand, 3.8 m | NyScenesFood.cpp:135 | Food:126-128, wall | mover 90 | 1.95,.52; 1.2 | 0-1 | 3.8 x 1.0 x 2.3 | text | tiers of fruit |
| Soup table; bread rack | NyScenesFood.cpp:195,205 | Food:171,204 | mover 60 | .92,.34; .9 / .30,.27; 1.6 | 0-1 | 1.8 x .7 x .76; 1.6 h | no | |
| Shoe-shine stand; news pile; umbrella bin | NyScenesTrade.cpp:98,105,113 | Trade:21,47,120 | mover 60-70 | .44,.48; 1.2 / .42,.26; .7 / .22,.22; .6 | 0-1 | | text | |
| Book table; flower stand; glasses rack; scarf rail | NyScenesTrade.cpp:109-112 | Trade:65-110 | mover 65-75 | 1.30,.36 / 1.05,.40 / .68,.30 / .90,.28; .8-1.6 | 0-1 | 1.4-2.6 long | text | much light goods |
| Telescope and its board | NyScenesTrade.cpp:117,124 | Trade:137-141 | mover 60/50 | .40,.36; 1.4, **board none** | 0-1 | 1.6 h | text | |
| Firs on a rail; palm reader's table | NyScenesTrade.cpp:129,141 | Trade:153,174 | mover 90/60 | 1.85,.50; 1.7 / .36,.34; .75 | 0-1 | 3.6 x 1 x 2 | lamp | |
| Road drill site: slab, compressor, 5 cones, rail | NyScenesWorks.cpp:29-51 | Works:8-24, kerb, working days | mover 60-90 | compressor .95,.50; 1.1; rail .16,.62; **slab and cones none** | 0-1 | 7 x 2 | lamp | |
| Window cleaners' cradle, cones | NyScenesWorks.cpp:53 | Works:39-57 | mover 170 | none | 0-1 | 3 m, 3+ m up | no | hangs on the wall; cones at its foot reachable |
| Pair of steps, bucket, wet-paint board, railings | NyScenesWorks.cpp:58-76 | Works:120, :68,:104, :219-224 | mover 45-80 | ladder .30,.48; 2.2 (:121); fence 2.25,.05; 1.0; **bucket, board none** | 0-1 | ladder 2.2 h | text | |
| Rubbish bags, heap | NyScenesWorks.cpp:72-73 | Works:183-194, kerb, 19.5-1 h | mover 70/80 | .68-1.15,.30; .7 | 0-1 (3-4 bags) | ~1.4-2.3 long | no | soft |
| Movers' goods: sofa, piano, mirror, mattress, armchair, lamp, boxes | NyScenesHome.cpp:35-50 | Moves:27-50 | mover 60-90 | .72,.78,... ; the carried one .42-.45 x half (:38, :50) | 0-1 | sofa 2 m | glass (mirror) | piano: heavy, mirror: shards |
| Parcel trolley; upended bicycle; bicycle at a wall | NyScenesHome.cpp:51-54 | Moves:76-100, :112-120; Talk:109 | mover 60-70 | .30,.28; 1.2 / .75,.22; .9 / .85,.14; .9 | 0-1 | | no | |
| Luggage cart, rope posts of a doorman or club | NyScenesTrade.cpp:180,183 | Moves:314-328; Talk:167-175 | mover 60-70 | cart .52,.30; 1.7; club row 2.05,.05; .9; **doorman's two posts none** | 0-1 | posts 1.0 h | glow sign | |
| Easel, stools, sketches; coin hat; cardboard, boom box | NyScenesTrade.cpp:158; NyScenesPlay.cpp:10-11 | Show:17-43 | mover 40-60 | easel .28,.30; 1.6, **rest none** | 0-1 | | no | |
| Statue's plinth; magician's table; reporter's lamp | NyScenesPlay.cpp:12,15,23 | Show:69,80,131 | mover 50-80 | .38,.38; .4 / .40,.26; .8 / .30,.30; 2.2 | 0-1 | | glow, lamp | |
| Chess tables, card box, domino table, chairs, crates, radio | NyScenesPlay.cpp:15-31; NyScenesTrade.cpp:148-152 | Games:9-86, :165-176 | mover 45-60 | .36,.36; .75 (each) / .42,.26 / .44,.42 / .22,.22; .5 a chair | 0-1 | | no | chairs of the domino players not solid |
| Preacher's box and sign; petition stand; red kettle; suitcase | NyScenesTrade.cpp:167-179 | Talk:9-39, :150-152 | mover 55-75 | .27,.21; .33 / .45,.27; .8 / .30,.28; 1.6; **sign, suitcase none** | 0-1 | | text | |
| Open hydrant with spray, puddle | NyScenesHome.cpp:68 | Talk:238-245, kerb, summer | mover 60-80 | .16,.16; .7 | 0-1 | | no | a second hydrant beside the fixture ones |
| Awning put up for the scene | NyScenesHome.cpp:63 | Talk:204-205 | mover 100 | none | 0-1 | 4.4 wide, front edge 2.45 up | no | on the wall |
| Small loose things: oranges, papers, hat, cards, skateboards, bubbles, lantern on a stick | NyScenesHome.cpp, NyScenesPlay.cpp | Moves:129-205, :262-284; Show; Games | mover 15-60 | none | few | < .8 | no | too small to matter |

## 10. Businesses, incidents, police, jobs and stories

| kind | made at | placed at, rule | drawn as (range) | solid today | count | size w x d x h | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| News kiosk (papers, shutter, lamp, heater) | NyTradeThings.cpp:23-125 | game/TradeScene.cpp:167-176 at TradeSites.cpp:121-124 | mover 170 | 1.30,1.25,.77 (NyTradeThings.cpp:366) | 4, permanent | 2.6 x 1.7 x 2.6 | text, glow, lamp, glass | iron box; papers fly |
| Hot dog cart of a firm, with canopy, urn, lights | game/IncidentsThings.cpp:515 | TradeScene.cpp:147-161 at TradeSites.cpp:117-120 | mover 150 | .86,.50,.42 (IncidentsThings.cpp:489) | 4, permanent | 1.7 x .85 x ~2.3 | text, lamp | |
| Cab hut | NyTradeThings.cpp:127-175 | TradeScene.cpp:180-184 at TradeSites.cpp:134-135 | mover 170 | .95,1.2,.84 | 2, permanent | 1.9 x 1.6 x 2.6 | text, glow, lamp, glass | |
| Waiting cabs of the firm | game/IncidentsThings.cpp:520 | TradeScene.cpp:186-193, at the kerb | mover 200 | .92,.72,2.3 | up to 3 a hut | 4.6 x 1.85 x 1.45 | glass, text | **dummy cars: no physics, no damage, no glass** |
| TO LET / FOR SALE board, chalk menu, magazine rack, chestnut drum, ice chest | NyTradeThings.cpp:367-372, :384-389 | TradeScene.cpp:152-173 | mover 60-80 | .47,.7,.12; .30,.45,.22; .20,.8,.20; .24,.43,.24; .40,.31,.27 | 1-3 a stand | ~1.4 h | text | light |
| Morning delivery: crates or sacks | NyTradeThings.cpp:391 | TradeScene.cpp:197-199, 5-8 h | mover 70 | .60,.40,.24 | 1 a stand | 1.2 x .5 x .8 | no | |
| Things of an incident: cart, café table, crates, bin, card box, collecting table, chess table, watch case, bench, sofa, plinth, puppet booth, broken hydrant | game/IncidentsThings.cpp:487-526 | put() in Incidents*.cpp, e.g. Market:22,:100,:186,:325; Cons:15-230; Rescue:15-187; Works:15,:134; Show:13,:115; Neighbours:60 | mover 60-150 | IncidentsThings.cpp:489-502: .34-1.02 x .23-1.1 | one incident near the player at a time, 1-3 things | as the box | text on some | crates have a second model "CratesDown" |
| Things of an incident without a box: bicycle, ladder, scaffold, plank, winch, tripod, stools, music and microphone stand, radio, coin hat, grate | same | Works:76-77,:185-187; Beasts:67; Arts:14,:196; Errands:13; Rides:220 | mover 40-200 | **none**: `incidentSolid` default :503 | same | scaffold ~4 h | no | the scaffold is the big one: a car drives through it |
| Saloon, red saloon, taxi, sports car of an incident | game/IncidentsThings.cpp:519-520 | Road:17,:87; Rides:88,:162 on the roadway | mover 200 | .92,.72,2.3 | 0-2 | 4.6 long | glass | dummy cars; also announced to traffic by `roadUsers` (IncidentsStage.cpp:463-470) |
| Runaway hot dog cart | same | Market:186-232 | mover 150 | moves with it | 0-1 | 1.7 x .85 | text | already rolls by its own script |
| Police road block: two patrol cars, barriers, cones | NyWagonCars.cpp; NyEventThings.cpp | CityPoliceRoad.cpp:153-178 | wagons + mover | cars .92 x box, .7 half high; barriers; cones none | 0-few, while wanted | 5.0 x 1.9 x 1.66 | lights, glass | the dearest place for flying barriers: the player rams it on purpose. The cars are scenery, not `Vehicle` |
| Police scenes: folding stall, crates of a crook, cones and chest at a towed car | CityPoliceCrime.cpp:251; CityPolicePeace.cpp:216; CityPoliceKerb.cpp:131-132 | same | mover | stall yes; rest none | few | | no | |
| Trestle before a shut subway stair | game/UnderGame.cpp:131-135 | at the mouth | detail | .72 x .55 x .1 | per shut stair | 1.4 x .2 x 1.1 | | at street level |
| Job: parcels, newspapers, crate | game/JobProps.cpp:8-33 | JobsWheel.cpp:217; JobsFoot.cpp:119,:168 | mover 120 | **none** | 1-9 | .48 x .36 x .34; .9 x .7 x .7 | text | only while the job runs |
| Job: race gate, inflated | game/JobProps.cpp:35-51 | JobsRace.cpp:39, the next two gates on the road | mover, always | **none** | 2 | 13.2 wide x 6.9; legs r .43, foot 1.5 sq | glow | legs beside the lane, driven through today |
| Job: card table; mosaic on a stand | game/JobProps.cpp:53-77 | JobsCards.cpp:117; JobsFoot.cpp:215 | mover 120 | **none** | 1 | 1.2 x .84 x .76; 1.3 h | glow | |
| Job cars: rivals, dead car, towed car | game/JobProps.cpp:121-133 | JobsRace.cpp:110; JobsWheel.cpp:376,:395 | Traffic::drawCar | **none** | 1-5 | car | glass | picture only, a car drives through them |
| Story: papers, chalk board, book, cat, barrel, umbrella, dog | game/StoryProps.cpp:11-106 | StoryErrands.cpp:202 | mover 80 | **none** | 0-2 | board 1.6 x .08 x 1.4; barrel ~.9 | text | |
| Story cars | game/StoryPropsCars.cpp:8-12 | StoryShadow.cpp:65,:153,:198 | Traffic::drawCar | **none** | 1 | car | glass | |
| Tales: plaque on a post, poster on an easel, chess table, planter, laid table, selling stand, two chairs, flowers, hive, bicycle, sacks, crates and small things (34 shapes) | game/TalesThings.cpp:29-360 | Tales.cpp:85,:192,:392 | mover 120 / 70 | **none** | 0-5 near a place of a tale | plaque 1.35 h; stand ~1.8 x 2.2 | text on some, marker glows | some traces stay for good once found |
| Flags of the town on ground masts | NyEventThingsWind.cpp:260-275 (Pole) | NyEventThingsWind.cpp:148-155, a list of fixed places, first free spot | mover 175 | **none** | up to ~10 | 7.2 h | cloth of moving strips | masts stand on the pavement and in the park, a car drives through |
| Shore stalls as games | game/ShoreRidesStalls.cpp | on the counters of the midway | per frame | none | balls, rings, bottles | small | glow | indoors of the booth |
| Folk's hand props, prams, dog leads, shopping | game/FolkProps.cpp, game/MindsThings.cpp | in people's hands | mover | none | | | | go with the person, not map things |
| Animals; SoulLegs | NyAnimals*.cpp; game/SoulLegs.cpp | | mover | none | | | | put up **no** objects (no coops or kennels there) |

## (a) Surprises

Where a car can drive (kerbs are drawn only and stop nothing, RoadsLayout.h:103-107)

| part | reachable by car? |
|---|---|
| Hamilton Green | yes, four gates ~9.6 m; the fence can only be passed at them today, but a fence that breaks opens the whole park |
| Pier 19, harbour piers, docks, floats, Pier 17/21 | no: 1.2 m decks behind steps; the promenade at grade yes |
| Halcyon Shore flat part: Surf Row, gateway, midway, rides, band shell, playground | yes, from East End Road through the paved Fair block (NewYork.cpp:1149-1161), no wall found on x = 2760. Boardwalk and sand: no (1.2 m slab, stairs only) |
| Landmark plazas | at grade and open: Crown court, Plaza rear court, Terminal forecourt and yard, Spire passage and goods yard, Courthouse square and garden (8 m gate), Market pavements and yard, Museum forecourt and court (5.2 m gate), Wedge square and grounds, Library reading garden (8 m openings). **Not**: Library front terrace (8 steps), Plaza front terrace (3 steps), Cathedral parvis (steps) |
| Civic | pavement in front yes; precinct garage, fire hall and ambulance bay have 4.4-6.2 m doors onto the ground, so a car can drive indoors to static service vehicles |
| Seasons | street things stand .32 m inside the kerb; the rink and its huts stand on the two squares; a few stand on the roadway itself (ice cream van, night pens) |
| Events, scenes, businesses | all on roadway or pavement |

1. **Bollards do not keep cars out.** Pitch is 1.9-3.0 m (clear 1.6-2.75 m); at the Spire (2.5), Courthouse (2.5), Museum (2.48), Plaza court and Wedge garden (3.0) a 1.8-1.9 m car goes between them. The plazas behind are therefore part of the task.
2. **Drawn but not solid (a car drives through):** beach camps (all), café chairs and parasols everywhere (table only is solid), the 14 reading tables of the Library, poles and roofs of market and fair stalls (only a .88-.95 m counter box is solid), cones, ROAD CLOSED signs, bunting poles, folding chairs, tripods, ladders and **the 4 m scaffold** of incidents, flag poles made by the B kit's maker unless the caller adds a box, the 9 ground masts of the town flags (NyEventThingsWind.cpp:148), all things and cars of jobs, stories and tales, most yard things and stoop things of the seasons, kerb ridges of snow, urns, open gate leaves.
3. **Solid in a way that will look wrong once things move:** one box for several things (5 dustbins, 5 mail carts, 9 crates, 4 dumpsters, a cycle rack with its bicycles, a row of leaf sacks); round basins as two crossed boxes; the park statues and the menorahs solid at the plinth only; event and scene boxes are always Surface::Wood, also for steel, cars and stone (main.cpp:3376); snow heaps and snowmen are Surface::Stone.
4. **Trees have one trunk box .17 x 1.5 x .17** whatever their size (NewYork.cpp:1328-1330).
5. **Dummy cars.** Waiting cabs of the cab firm, cars of incidents, job, story and tale cars, police road-block cars, event lorries and engines, the ice cream vans, the two box vans of the Market and the five service vehicles of Civic are all scenery with a box or with nothing. They look like cars and will behave like walls or ghosts beside real ones.
6. **What carries something else:** lamp posts carry seasonal garlands, figures, flags and team boards; the white poles of the band shell carry bulb strings; taxi-rank, hotel, hospital, sideshow and aquarium posts carry roofs; pergola columns carry beams; stall poles carry the cloth. Falling needs a link from the post to the load.
7. **Static things have no mesh of their own.** Parks, shore, harbour, plazas, civic and seasons are merged into square patches (40-90 m). To make one fall its triangles must leave the patch and get a mesh; events, scenes, businesses and incidents are movers already and can start at once.
8. **Lamps.** Everything marked "lamp" pushes its own light into the detail or the scene; it stays burning in the air unless it is taken out too.
9. A box is driven over only if its top is at or under clearance + .02 m (.13-.24 m by car): lawn kerbs and islands of .13-.14 m pass, everything from about .25 m up stops the car, and so does any flight of .15 m steps.

Over about 4 m and not on a post (one line): theatre, cinema and hotel canopies, neon of Surf Row and the gateway, wall flags and globes, wash lines, strings, lanterns, banners and bunting across streets (kept above 5.2 m by the planner, NySeasonsPlaces.cpp:64), roof sleighs and roof pools, balloons, crane booms, water tanks.

## (b) Things put up at run time

| layer | owner, when | into the collision lists? | what a car hitting it does today |
|---|---|---|---|
| City events | `CityEvents events`, scene rebuilt every frame (main.cpp:8501) | yes, `EventScene::solids` -> `townScene` -> `placeEventSolids` | immovable wall, normal crash damage to the car; the thing does not react. No code in CityEvents*.cpp or StreetScenes*.cpp mentions a vehicle |
| Police, incidents, businesses, seasons' people | `police.addTo`, `incidents.addTo`, `trade->scene.addTo` (main.cpp:8501-8504), `seasonsLife` (:8565-8568), lifts of the towers (:8609) | yes, same path | same |
| Small street scenes | `StreetScenes scenes`, `scenes.update` main.cpp:8584 | yes, `scenes.solids()` read directly | same; but an impact of a car startles people (`startleAll`, main.cpp:5341, :5609 -> `alarm`): within 10 + 55 x strength m they run off (StreetScenes.cpp:265-284, called at :371) and the scene ends. The things stay as they are until nobody looks |
| Shut subway stairs | `UnderGame` | yes | same |
| Seasons (static part) | `NySeasons seasons` | yes, by the ordinary pool, 45 m | same |
| Jobs, story, tales | `jobProps`, `storyProps`, `talesProps` movers | **no** | driven through |
| Wind litter, animals, hand props | movers | no | litter is blown (`WindBlown::wake`) |

Traffic knows of them by other ways: gates of events are obstacles for traffic and fleet (main.cpp:5288-5289, :5422-5431), roads are taken out of the net (`roads.setShut`, :8510-8514), police, incident and mind people or things **on the roadway** become traffic obstacles (:5511-5513). Scene things and seasonal ice cream vans are not announced to traffic.

Limits that matter for physics on them
- `placeEventSolids` (main.cpp:3359-3377) keeps the **64** nearest boxes (`kEventSlots`, :1431) within 60 m of the player, sorted anew every frame: **a slot is not a thing**. The index a car contact returns (`BodyContact.block`) names another thing in the next frame. Events need a stable id per box before a contact can say "this one fell".
- A street fair alone has 18 stalls + stage + striker + gates, so 64 can run out with a police block or a market beside it; what is left over is a ghost.
- All directors are stateless or script-driven: they say every frame where each thing stands. A fallen thing must be taken out of their list (a set of "knocked down" ids, checked where the thing is pushed) or it will stand up again on the next frame. The incidents are the exception: `IncidentProp` keeps `pos`, `yaw`, `pitch`, `roll` and a `what` that can change (crates -> CratesDown), so they can take a fall as it is.
- Players' parts in events (cones to place, crates to carry, valves, lanterns) read positions from the plan, not from the things: if a car knocks the valve away the task still works at the old place.
- Boxes are axis-aligned; most event sites and scene sites are set along the grid, incidents and police blocks get the box round a turned thing.
