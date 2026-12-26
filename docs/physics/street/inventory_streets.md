# Street objects of the New York district: inventory from the code

Read from `the repository root` at commit 8c770c9. Nothing was built or run: every count is worked out on paper from the placement rules. File names are in `src/world/` unless a folder is given.

## How to read the table

**Counts.** "~" is an estimate, not a measurement. For the kerb and wall mixes it is tries x weight / sum of weights, which is an UPPER bound, because a thing that finds no room is dropped; I would guess 70-90% survive. "not derivable" means the rule depends on data I could not evaluate by reading. Counts are for the main (Manhattan) half; Kings and Queens are left out unless said.

**Solid.** Half sizes x, y, z in the thing's own frame. `rail?` is "no" unless said: only highway parapets and the median are `rail=true`. Default surface: Metal through `Kit::solid` (NyStreetKit.cpp:78-81), Stone through `NyDetail::solid` (NyDetail.h:80), Wood in NySignsGoods.cpp:20. Every solid is a world axis box; `Kit::solid` puts the box ROUND a turned thing.

**Drawn as**, short names:

| short | meaning |
|---|---|
| small / middle / large / tall / road | merged static patch of 80 m cells, seen to 65 / 110 / 150 / 900 / 120 m (NyStreetKit.h:126-128). One thing cannot be hidden without cutting its triangles out of the patch |
| fixture | baked into the block's near mesh, `bakeNear` NewYorkRender.cpp:113-118; loaded within 210 m, dropped past 270 m |
| far | baked into the block's far mesh, `bakeFar` NewYorkRender.cpp:44-111; always drawn |
| tree | vegetation system, instanced, 340 m (src/main.cpp ~2436-2452) |
| prop | instanced from a list, one entry per thing (`Props::placed`, `SignMover::update`, NySignsMover.cpp:128 on). Easy to remove one |
| mover | drawn from a transform every frame. Easy |

**Who places the pavement things.** `Dresser::run` NyStreet.cpp:56-80 walks ~490 pavement sides. Kerb things: `kerb()` 245-261 through `putKerb()` 127-135, centre line .12 m + half depth in from the kerb, spacing by mood 9.8-54 m (line 45). Wall things: `wall()` 228-243 through `putWall()` 136-145, .06 m off the building line, spacing 19-80 m (line 46). Mix tables: lines 23-39. All stand square to the axes. On the 28 sides along the elevated railway there are no kerb things.

## Table

### Kerb things (`nystreet::Kerb`, all 20 values; made in NyStreetItems.cpp, table 424-434)

| kind | made at | placed at, rule | drawn as | solid today | count | size w x d x h m | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Kerb::Meter, parking meter | NyStreetItems.cpp:39-45 | NyStreet.cpp:253-257, rows of 3, 5.5 m apart | small | (.09,.70,.07) Metal :44 | ~230 rows, ~600-700 | .19 x .13 x 1.43 | small display | thin post with a head; snaps at the foot |
| Kerb::PayBox, ticket machine | :47-58 | kerb mix | small | (.22,.83,.18) Metal :57 | ~125 | .48 x .40 x 2.03 | text PAY | cabinet, solar panel on a mast above the solid |
| Kerb::Papers, newspaper boxes | :61-79 | kerb mix | small | one box for the row (.26n,.58,.21) Metal :78 | ~170 rows of 4 | 2.08 x .40 x 1.1-1.3 | text, pane | four separate boxes, should scatter one by one |
| Kerb::Bikes, hoops with bicycles | :81-97 (bicycle 23-35) | kerb mix | small | hoop with bicycle (.80,.50,.14) :94, empty hoop (.31,.41,.06) :95, Metal | ~205 | 1.95 x .62 x 1.0 | no | bicycles come off, hoops are bolted down |
| Kerb::Phone, phone booth | :100-116 | kerb mix | middle | (.45,1.16,.37) Metal :115 | ~70 | .94 x .76 x 2.32 | text PHONE, glass | frame, panes, set inside |
| Kerb::Screen, advert column | :119-136 | kerb mix | middle | (.43,1.47,.13) Metal :135 | ~120 | .86 x .26 x 2.94 | glow, glass | a live CityScreens panel is hung on some of them separately (see surprises) |
| Kerb::Alarm, call post | :138-146 | kerb mix | small | (.17,.87,.15) Metal :145 | ~155 | .38 x .38 x 1.75 | lens | cast iron, box on a post |
| Kerb::Relay, control cabinet | :149-163 | kerb mix | small | (.36,.70,.30) Metal :162 | ~165 | .72 x .60 x 1.40 | stickers | sheet metal, doors could open |
| Kerb::Planter, concrete tub | :165-186 | kerb mix | small | (.85,.33,.42) Concrete :185 | ~130 | 1.78 x .90 x .65, plants to 1.2 | no | heavy; plants above the solid |
| Kerb::Bollards | :188-195 | kerb mix, 3 posts 1.5 m apart | small | each (.10,.48,.10) Metal :193 | ~215 rows, ~640 posts | .20 dia x .96 | reflective band | meant to stop a car |
| Kerb::Bags, rubbish bags | :202-213 (bag 197) | kerb mix, highest weight in Homes (11) | small | one box (.95,.42,.38) Default :212 | ~350 heaps | 1.9 x .86 x ~.9 | no | soft; should fly apart as separate bags |
| Kerb::Cans, dustbins | :215-233 | kerb mix | small | one box (.33n,.46,.30) Metal :232, n = 3 | ~180 rows | each .60 dia x .86-1.02 | no | lids come off |
| Kerb::Steam, steam stack | :236-244 | kerb mix | middle | (.29,1.35,.29) Metal :243 | ~48 | base .84, stack .58 dia x 2.71 | no | striped plastic pipe on a base wider than the solid |
| Kerb::Clock, street clock | :247-273 | NyStreet.cpp:249-250, avenues, 20% of sides, at most 14 | large | foot (.30,.50,.30) :271, post (.10,1.15,.10) at y 2.16 :272, Metal | ~14 | foot .60, case 1.24 dia at 3.92, top 5.07 | glow faces, text | cast iron; the case at the top has no solid |
| Kerb::Drum, cable drum | :275-293 | kerb mix (Works); depot NyStreetYards.cpp:526 | middle | (.55,.62,.36) Wood :292 | ~40 + 4 | 1.24 dia x .72 wide | no | stands on edge on chocks, would roll |
| Kerb::Boxes, cardboard | :296-312 | kerb mix | small | one box (.95,.36,.34) Default :311 | ~150 heaps | 1.9 x .80 x .3-1.0 | print | light, separate cartons |
| Kerb::Shelter, bus shelter with route post | :316-358 | `stop()` NyStreet.cpp:148-153, 18% of avenue sides without railway | middle | back (2.2,1.2,.05) Glass :354; advert (.07,1.15,.39) Glass :355; seat (1.1,.24,.13) Wood :356; route post (.06,1.5,.06) Metal :357 | ~40 | 5.0 x 1.0 x 2.53, post 3.0 | text, glow, glass | roof at 2.46 has no solid; panes, advert case, seat, roof, post are separate parts |
| Kerb::Pallets | :360-373 | kerb mix (Works); depot Yards:526 | middle | per pile (.60,.0725n,.44) Wood :371, n 2-5 | ~73 sets of 2 | 2.6 x .90 x .3-.73 | no | wood, breaks |
| Kerb::Cart, vendor's cart | :376-395 | kerb mix | middle | (.92,.62,.42) Metal :394 | ~62 | 1.88 x .96 x 1.42, parasol 2.57 | text | parasol no solid; not the same as FixtureKind::Cart |
| Kerb::Cones | :405-420 (coneAt 397-402) | kerb mix | small | ONE box (.54,.50,.42) at x -.55 :419 | ~40 sets | 2.6 x .88 x 1.02 | stripes | solid covers the left part only |

### Wall things (`nystreet::Wall`, all 12 values; made in NyStreetFronts.cpp, table 364-371)

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Wall::Fruit, fruit stall | NyStreetFronts.cpp:110-143 | wall mix, avenues only (width test NyStreet.cpp:139) | middle | (1.9,.47,.53) Wood :142 | ~80 | 3.8 x 1.24 x 2.62 | text | awning and its 4 poles no solid; crates of fruit would spill |
| Wall::Cafe, pavement cafe | :163-188 (chair 145, table 155) | wall mix, avenues | middle | each table set (.80,.38,.30) :174 x2; hedge box (.975,.42,.17) Wood :183 x2 | ~84 | 5.4 x 1.66 x 2.65 | text | chairs, tables, parasol, hedge boxes; parasol no solid |
| Wall::Docks, hire bicycles | :191-207 | wall mix, avenues | middle | kiosk (.20,.95,.16) :205; ONE box over all bicycles (2.73,.50,.72) :206, Metal | ~55 | 6.4 x 1.66 x 1.9 | text, glow | gaps between bicycles are solid |
| Wall::Hatch, cellar doors | :210-223 | wall mix | small | none | ~250 | 1.7 x .86 x .19 | no | low, flush; nothing to knock down |
| Wall::Bins | :225 (= Kerb::Cans) | wall mix | small | as Kerb::Cans | ~370 rows | 1.98 x .66 x 1.0 | no | leans to the wall |
| Wall::Skip, wheeled dumpster | :228-244 | wall mix, avenues (width test) | middle | (1.14,.66,.57) Metal :243 | ~25-30 | 2.1 x 1.22 x 1.4 | text | on castors, would roll; lid |
| Wall::Crates | :246-261 | wall mix | middle | per stack (r,h x n,.42) Wood :258 | ~100 | 2.8 x .88 x .64-2.7 | print | tall stacks topple |
| Wall::Board, A-board | :263-274 | wall mix | small | (.32,.50,.22) Wood :273 | ~220 | .64 x .48 x 1.0 | text | light, folds |
| Wall::Siamese, standpipe | :276-286 | wall mix | small | (.20,.38,.13) Metal :285 | ~310 | .46 x .34 x .76 | no | fixed to the wall |
| Wall::Flag, flagpole | :289-304 | wall mix | large | foot (.29,.20,.29) Stone :302; pole (.06,4.25,.06) at y 4.7 Metal :303 | up to ~60 | 9.2 high, cloth 1.9 x 1.3 | no | falls whole; cloth no solid |
| Wall::Dig, roadworks | :326-360 | wall mix, avenues | middle | barriers (1.17,.5,.06) Wood :352 (3, and 2 turned ends); generator (.62,.52,.40) Metal :358; spoil (.8,.28,.35) Dirt :359 | ~30 | 7.4 x 1.66 x 1.25 | amber glow, stripes | barriers and generator movable, the hole is paint |
| Wall::Flowers, flower stand | :306-323 | wall mix | middle | (1.2,.35,.36) Wood :322 | ~40 | 2.4 x .74 x .9 | prices | pails come off |

### Sheds, tree pits, posts on corners

| kind | made at | placed at, rule | drawn as | solid today | count | size | text/glow/lamp/glass | remarks |
|---|---|---|---|---|---|---|---|---|
| Pavement shed with scaffolding | `shed` NyStreetFronts.cpp:12-82 | `sheds()` NyStreet.cpp:172-203, 11.3% of fronts, longest piece without tree or lamp, 4.5-26 m | large | posts (.06,1.4,.06) :23 (all at the kerb, only the end ones at the wall); deck (h,.06,.5 deep) at y 3.06 Wood :54 | ~150-250 | 4.5-26 x 3.56-4.46 x 4.14; net to 24 | glow lamps, text on 22% | some have a net and scaffold up the house (24% of those with front >12 m), no solid. Posts carry a deck people can stand on |
| Tree guard | in `pits()` NyStreet.cpp:206-226 (219 on) | trees with chance .035, not at the railway | small | NONE | ~50-75 | 1.7 x 1.06 x .52 | no | iron tube round the pit; the pit is flat |
| Pavement grating (subway air) | `gratings()` NyStreet.cpp:265-284 | avenue sides, 55%, 2-4 in a row | small | none, flat | up to ~350 | 2.8 x 1.0 x .05 | no | not an obstacle |
| Street name post | NyStreetMarks.cpp:249-304 | one per junction of avenue and street | middle | (.09,.5 high,.09) Metal :284 | ~142, ~47 of them with an arm | .18 x 3.55, or 6.2 with a 6.2 m arm | text, lane sign, camera | arm, blades, sign and camera above have no solid |
| ONE WAY post | NyStreetMarks.cpp:225-246 | very few places | middle | (.06,1.35,.06) Metal :234 | ~2 | .12 x 2.75, plate .92 x .32 | text | sign on a post |

### Parked cars and food trucks of the yards (`nystreet::Car`, all 7 values; NyStreetCars.cpp)

Static meshes, placed only in yards and under the crosstown deck: `park` NyStreetYards.cpp:183-186, `buildYards` 691-700 (every 2.9 m, 7%, ~25-35 under the deck). Range large. Solid is ONE full box Metal, `carSolid` NyStreetCars.cpp:54-57, half = half of the size below. Made by `car` 59-150, glass and lamps, sizes `kShape` 23-29. Doors, bonnet, wheels are not separate parts.

| kind | size len x wide x high | remarks |
|---|---|---|
| Car::Saloon | 4.75 x 1.84 x 1.45 | |
| Car::Estate | 4.70 x 1.84 x 1.56 | |
| Car::Van | 5.40 x 2.00 x 2.30 | |
| Car::Pickup | 5.60 x 1.98 x 1.82 | |
| Car::BoxTruck | 7.00 x 2.20 x 3.20 | text MOVERS |
| Car::Taxi | 4.85 x 1.86 x 1.50 | roof light glows, text CAB |
| foodTruck | 153-181; solid (1.10,1.5,3.05) Metal :180, .1 off centre | parked in `feast` yards, 3 each; awning .95 m out has no solid; text, glow |

Count of static cars overall, from the rules, at most: car parks ~9 each (half of ~18 bays) x 2, car lot ~14, depots ~4 each (lorries and vans) x 2, under the deck ~25-35, food trucks 3 each x 2. So roughly 65-80.

### Yards (NyStreetYards.cpp; `buildYards` 663-702, only the 5 Strip blocks along the crosstown; range large, site tall)

At most: site 1, court 5, carPark 2, playground 3, scrap 2, feast 2, skate 3, garden 1, carLot 1, depot 2.

| kind | made at | solid today | count | size | text/glow | remarks |
|---|---|---|---|---|---|---|
| Chain-link or picket fence run | `fence` 15-40, `enclose` 42-48 | one box per run (.5 run,.5 high,.06) ThinMetal :39 | not derivable, ~4-6 runs per yard | 1.25-3.4 high | no | one solid for the whole run |
| Yard bench | 50-54 | (.9,.24,.24) Wood :53 | up to 16 (2 per court and playground) | 1.8 x .48 x .48 | no | |
| Basketball hoop | `court` 69-106 | post (.08,1.45,.08) :100 | 2 per court, up to 10 | 3.05 rim | no | board and rim no solid |
| Climbing tower with slide | `playground` 109-176 | (.82,.8,.82) :135, slide (1.35,.45,.30) :136 | up to 3 | ~1.6 x 1.6 x 2.6 | no | |
| Swings | 146 | legs (.07,1.2,.75) :146 | up to 3 | 4.4 long | no | seats no solid |
| Climbing dome | 160 | (1.15,.7,1.15) :160 | up to 3 | 2.3 dia x 1.4 | no | |
| Spring animals | 162-170 | none | 2 per playground, up to 6 | ~.8 high | no | drawn, not solid |
| Car park attendant's hut | `carPark` 188-229 | (.64,1.05,.77) Wood :215 | up to 2 | 1.3 x 1.5 x 2.1 | glass | |
| Car park gate | 217 | post (.14,.5,.14) :217; arm none (drawn 218) | up to 2 | arm ~3 m | stripes | a car can drive through the arm |
| Car park price board | 228 | post (.07,1.95,.07) :228 | up to 2 | 2.0 x 1.7 at 3.2 on one 3.9 m post | text PARK | |
| Wheel stops | carPark | none, flat | bays | .1 high | no | |
| Sales office trailer | `carLot` 231-276 | (3.4,1.38,1.25) ThinMetal :258 | 1 | 6.8 x 2.5 x 2.76 | text LUCKY AUTO | |
| Pennant masts | 265 | (.06,2.5,.06) :265 | 4 | 5.0 high | no | bunting between them |
| Skate ramps, box, ledge, wall | `skate` 279-332 | Concrete :295,300,312,315,319,321 | up to 3 sets | up to 2.5 high wall | graffiti | too heavy to move |
| Vegetable beds | `garden` 335-394 | (1.12,.20,.77) Wood :364 | up to 18, one garden | 2.24 x 1.54 x .4 | labels | |
| Garden shed, water butt | 374, 376 | (1.2,1.1,1.0) Wood :374; (.30,.45,.30) :376 | 1 each | | no | |
| Picnic table | 389; `feast` 482 | (.9,.39,.80) Wood :389, :482 | ~20 (about 9 per feast, 1 in the garden) | 1.8 x 1.6 x .78 | no | parasols of the feast no solid |
| Garden name board | 390-392 | none | 1 | 4.8 x .48 at 2.55 on two 2.7 m posts | text COMMUNITY GARDEN | drawn, not solid |
| Scrap bay walls | `scrap` 397-465 | (.25,1.1,2.6) Concrete :406 | 4 per scrap yard, up to 8 | 2.2 high | no | |
| Scrap heap | 416 | (2.2,.85,1.9) Metal :416 | up to ~6 | 4.4 x 3.8 x 1.7 | no | box over a cone |
| Pressed cars, stacked | 424 | (2.2,.33n,.88) Metal :424, n 2-4 | up to 3 stacks per scrap yard, 6 | 4.4 x 1.76 | no | could fall off the pile |
| Metal bales | 435 | (.62,.51n,.55) Metal :435, n 1-3 | up to 8 stacks per scrap yard, 16 | 1.24 x 1.1 x 1.02 each | no | |
| Scrap grab | 452 | (1.25,1.0,1.8) Metal :452 | up to 2 | turned .35 rad: box bigger than drawn | no | |
| Corrugated sheet fence | 462 | (.5 run,1.2,.06) ThinMetal :462 | up to 2 | 2.4 high | text | |
| String-light posts | 485 | (.06,2.2,.06) :485 | 4 per feast | 4.4 high | glow, light :497 | bulbs hang between them |
| "THE UNDERPASS KITCHEN" sign posts | 500 | (.07,1.85,.07) :500 | 2 per feast | 3.7 high | text | |
| Shipping containers, stacked | `depot` 504-529 | (1.27,2.61,3.05) :525 | up to 2 | two high | text | |
| Building site frame | `site` 582-657 | slabs Concrete :595, columns (.22,.5 top,.22) :605, stair tower (1.2,8,.85) :632 | 1 | several floors | no | building, not a thing |
| Tower crane | `crane` 532-580 | base (2.6,.35,2.6) Concrete :578, mast (.92,...,.92) :579 | 1 | high | glow | the ballast base is the only part a car meets |
| Site huts, two high | 640 | (3.0,2.61,1.2) ThinMetal | 1 | 6 x 2.4 x 5.2 | text | |
| Sand heap | 642 | (2.6,.45,1.0) Sand | 1 | | no | bars beside it no solid |
| Hoarding | 647-654 | (.5 run,1.2,.06) Wood :651 | 1 ring | 2.4 high | text HALVORSEN BUILD, KEEP OUT | plywood panels |
| Rubbish skip (yards) | `skip` NyStreetFronts.cpp:84-105 | (w,.62,d) Metal :104 | ~3 | 3.4 x 1.64 x 1.7 | text | not Wall::Skip |

### Fixtures (`FixtureKind`, all 16 values; drawn StreetFurniture.inl `streetFurniture` 297-391; solids NewYork.cpp:1331-1345, all Metal; placed `furnish()` NewYork.cpp:703-758; range: fixture)

| kind | drawn | placed | solid | count | size | text/glow | remarks |
|---|---|---|---|---|---|---|---|
| Hydrant | inl 333-343 | :744, 7.5 m from the corner, one per side | (.22,.42,.24) | ~440 | .35 x .86 | no | water when broken; police and kerb cars use its position |
| Bin | 356-365 | :745, :747 | (.31,.49,.31) | ~670 | .61 dia x .96 | no | wire or iron basket |
| Mailbox | 344-355 | :748, 50% of avenue sides | (.35,.59,.31) | ~110 | .70 x .62 x 1.18 | text | bolted sheet steel |
| Newsstand | 139-164 | :749, 25% | (1.57,1.32,.85) | ~55 | 3.3 x 2.02 roof x 2.64 | text, glow | racks reach .93 out, beyond the solid |
| Cart (food cart) | 100-137 | :750-751, Tower blocks 50% | (1.20,.79,.62) | ~23 | 2.4 x 1.24, parasol 3.3 dia to 2.92 | text | parasol no solid |
| Bench | 312-327 | park :696-697, shore :783 | (1.27,.43,.35) | park 16, shore ~100-120 | 2.54 x .70 x .86 | no | |
| Grate | 377-381 | :753-754 | none, flat | ~900 | flat | no | |
| Cafe, BikeRack, Signpost, Subway, Bollard, TreeBed, Manhole, WaterTower, Flowers | 76, 166, 366, 201, 328, 238, 382, 274, 238 | NOT placed in the main district (searched all of world/); used only in Kings, Queens or Times Square | none, no case in the switch | 0 here | | | if someone places one it has no solid |

### Lamps (solid NewYork.cpp:1346-1349: half (.09,.5 pos.y,.09) Metal, a plain post)

| kind | drawn | placed | count | size | remarks |
|---|---|---|---|---|---|
| Tall avenue lamp | far, NewYorkRender.cpp:97-105, AND CityRender (see surprises) | NewYork.cpp:727-734, avenues, every 27 m | ~410-460 | 7.2 light, mast 7.7, foot .34 x .34 x .7 | glow; banners on every third |
| Short street lantern | fixture, `lantern` CityRender.cpp:294-309, AND CityRender | :727-734, streets every 34 m and under the railway | ~1,450-1,500 | 4.4 | glow |
| Park lamp | as short | :698 | 8 | 3.6 | glow |
| Shore lamp | as short | :784-785 | up to ~60 | 3.9 | glow |
| Highway lamp mast | HighwayRender.cpp:127-144 on the median, two arms | NewYork.cpp:1260-1267 lights; masts every ~35 m | ~120-130 | 9 m above the deck | NO solid at all |
| Lamp-post banner | `postBanner` NySignsSky.cpp:54; placed `banners` NySignsHigh.cpp:129-145 | every third tall lamp | ~100-150 | .64 x 1.72 at ~4.35 | no solid; separate mesh, stays in the air if the post falls |

### Trees, iron and masonry from NewYork.cpp

| kind | placed at | drawn as | solid | count | size | remarks |
|---|---|---|---|---|---|---|
| Street tree | NewYork.cpp:735-742, Brownstone/Tenement/Midrise, every 9.5-16 m | tree | trunk (.17,1.5,.17) Wood :1328-1330 | ~2,000-2,200 | 6.5-9.5 high | crown not solid |
| Park and shore trees | :685-693, :782 | tree | same | ~130-170 and ~100-110 | 6.5-14 | |
| Park iron fence | :677-684, 8 runs | far (NewYorkRender.cpp:73-85) | (.5 run,.55,.05) Metal, one box per run | 8 | 1.1 high | |
| Park fountain | :669-676 | far | basin walls .30 high, stem, bowl; Stone | 1 | 13 m square | |
| Shore railing | :775-776, 12 runs of 160 m | far | (.06,.52,80) Metal | 12 | 1.12 high | one box is 160 m long |
| Strip shipping container | :634-648 | far (box list) | (3.0,1.20,1.16) Metal :640 | ~30 | 6.1 x 2.4 x 2.6 | ribs and doors as separate thin boxes |
| Strip wooden crate | :650 | far | (.6,.55,.6) Wood | ~30 | 1.2 x 1.2 x 1.1 | plain box |
| Brownstone stoop | :496-499 | fixture (CityRender.cpp:83-107) | ~(1.15,.38,1.0) Stone | one per brownstone house, not derivable | 2.3 x 2.0 x .76 | iron railings to 1.53 no solid |
| Stone tub by brownstone doors | CityRender.cpp:238-242 | fixture | NONE | most brownstones | 1.46 x 1.06 x .60 | drawn, not solid |
| Shop awnings | CityRender.cpp:149-163, NyShopsFront.cpp ~163-207 | fixture / shop parts | none | per shop | hem 2.2-2.4 up, 1.05 out | a tall lorry on the pavement would pass through |

### Roads and highway

| kind | made at | placed at | drawn as | solid | count | size | remarks |
|---|---|---|---|---|---|---|---|
| Traffic light | mesh RoadsRender.cpp:201-216 | Roads.cpp:221-236, one per signalled approach, 1.26-1.6 m behind the kerb | mover-like: `drawSignals` RoadsRender.cpp:265-299, one draw per post and one per lens, within 260 m | NONE | ~540 | post 3.4, head to 4.16, foot .23 | easiest to knock down: position list `m_heads`; its lights must go off and drivers need a rule |
| Highway pier | Highway.cpp:268-310 | every ~24 m of deck | HighwayRender.cpp:145-155 | (.50) pair or (.62) single Concrete :313-320 | `bents()` | to the deck | plinth .25 m wider, not solid; structural |
| Highway parapet | HighwayRender.cpp:81-94 | rails Highway.cpp:224-248 | highway mesh | `rail=true` :343-348 | | .95 high | cars held by `Decks::hold`, not by boxes |
| Median barrier (jersey shape) | HighwayRender.cpp:101-110 | rail Highway.cpp:249-255 | highway mesh | `rail=true` | | .85 high | drawn also over the last 16 m at junction mouths, where there is no rail |
| Embankment walls | Highway.cpp:326-342 | where the deck comes down | highway mesh | Concrete, `Wall` | | | |

No toll booths, sign gantries, guard rails or loose jersey blocks exist in this district (searched).

### Elevated railway, street part (NyElevated.cpp, NyElevatedStation.cpp; Third Avenue x = 430)

| kind | made at | placed at | drawn as | solid | count | size | remarks |
|---|---|---|---|---|---|---|---|
| Railway column | NyElevated.cpp:228-264 | `makePlan` 111-151, both kerbs, at most 11.6 m apart | Kit base/fine/close | (.24,~3.43,.24) Metal :263 | ~190 (95 bents, worked out from the rule) | .40 x .38, concrete foot .68 x .68 x .43 | foot drawn wider than solid; must not fall |
| Station street stair | NyElevatedStation.cpp `flight` 104-115 | 2 per station | Kit | each tread Metal, side railings (NyElevated.cpp:93-101) | 10 | 1.4 wide | roof on posts, no solid |
| Stair landing posts | `landing` 153-166 | 6 per side per station | Kit | (.09,...,.09) Metal :164 | 60 | .14 sq, foot .34 | |
| Entrance newels with green globes | 205-211 | 2 per stair | Kit fine | NONE | 20 | .26 dia x 1.9 | glow |
| Station name over the stair | 212-219 | 1 per stair | Kit | none | 10 | at 2.86 | text, lamp |

### Subway entrances, street level (NySubwayHall.cpp `layStair` 323-419)

| kind | placed at | drawn as | solid | count | size | remarks |
|---|---|---|---|---|---|---|
| Stair railing | `stairsOf` NySubway.h:157-176 | Kit | two sides (.05,.55,~half flight) :372 and end :376, Metal | 39 in the district (65 with Kings and Queens) | 1.1 high | the ground is cut open 1.48 m wide behind it (`q.hole`, NySubwayHall.cpp:330); check what a wheel does there once the railing can break |
| Two lamp posts with globes | 379-388 | Kit fine | none of their own | 78 | 2.64, globe at 2.81 | glow green or red |
| "SUBWAY" plate | ~394 | Kit fine | none | 39 | at 2.24 | text; hangs between the two posts |
| "STAIR CLOSED" trestle | NyUnderToday.cpp:32-47, 55-59 | mover, 70 m | NONE | only on closed stairs of the day | 1.5 x .52 x 1.3 | text |

### Shop goods and boards on the pavement (NySignsGoods.cpp; placed NySignsPlace.cpp:108-131)

Goods: 72% of shops whose trade has goods, pavement over 2.9 m, half width .8-1.25 m; solids scaled with the stall. All prop, Stand range 42 m. Solid surface Wood. Counts: `NySignCount.goods` and `.boards`, not written down anywhere, so not derivable from reading; I expect several hundred of each.

| kind (`Goods`) | made at | solid (at half width 1.25) | remarks |
|---|---|---|---|
| Fruit, Fish: crates | 28-56 | (half,.4,.34) :55 | spill |
| Flowers, Plants: buckets | 58-80 | (half,.3,.30) :79 | |
| Books, Records: trough | 82-94 | (half,.5,.24) :93 | |
| Rack: clothes rail on wheels | 96-108 | (half,.8,.20) :107 | rolls |
| Tables: bistro tables | 110-131 | per table (.30,.4,.28) :129 | chairs beyond the solid |
| Barrels | 133-150 | each (.23,.35,.23) :148 | |
| Hardware: bins, brooms, cable reel, ladder | 152-173 | :157, 167, 171 | ladder and buckets NO solid |
| Toys: horse, ball cage | 175-190 | :185, :189 | balls would roll |
| Papers: card rack | 192-204 | (<=.85,.62,.14) :203 | |
| Gum: ball machines | 206-219 | (.18n,.55,.14) :218 | glass |
| Rugs | 221-229 | (half,.6,.16) :228 | |
| Chairs | 231-242 | each (.20,.45,.20) :240 | |
| Luggage | 244-255 | (.26,.5y,.18) :253 | |
| Cycles | 257-275 | each (.80,.5,.10) :272 | |
| Sandwich board | 301-335; placed Place.cpp:122-130, 1.40 m out from the wall | (.24,.50,.30) Wood (Place.cpp:127) | prop range 38 m; .6 x .45 x 1.0; text; second kind of A-board next to Wall::Board |

### House fronts, venues, civic buildings

| kind | made at | placed at | solid | count | remarks |
|---|---|---|---|---|---|
| Door canopy on two brass posts | `canopy` NyFacadesItems.cpp:119-143 | NyFacades.cpp:177, 30% of Midrise houses with room | posts (.04,1.2,.04) :140 | not derivable | 2.0 wide, 2.85 out, 2.88 high; number text, glow; falls if a post goes |
| Wall standpipe | `standpipe` 108-118 | NyFacades.cpp:141, 175, 218 | none | not derivable | .3 wide at .78 on the wall |
| Bookshop barrows | NyVenueBooks.cpp:57-73 | one shop | (1.0,.425,.35) :70 | 2 | books |
| Flower market pails | NyVenueFlowers.cpp:372-384 | along the front | NONE | ~17 | zinc pails |
| Grocer's fruit steps | `greens` NyVenueGrocer.cpp:12-28 | :234 | (h,.46,.515) | 3 | 2.4-4.4 long |
| Night club rope line | NyVenueNight.cpp:213 | at the door | one low box per span, ThinMetal .5 high (NyCivicThings.cpp:262-268) | 4 posts | posts and rope are one box |
| Garage tyre stack | NyVenueGarage.cpp:354 | at the front | (.35,.33,.35) Default | 1 | rolls |
| Restaurant and gallery columns | NyVenueDimSum.cpp:197-199, NyVenueGallery.cpp:361-363 | fronts | (.20,2,.20) Wood, (.14,1.5,.14) Metal | few | hold a balcony |
| Hospital door posts and gate posts | NyCivicCare.cpp:185, 203 | HOSPITAL lot | (.07,1.6,.07), (.09,.5,.09) Metal | 2 + 2 | canopy lamps between them |
| Hotel canopy | NyCivicHotel.cpp:100-109 | HOTEL GRAYLING | posts (.05,1.5,.05) :107 | 2 | text, 2.6 m out |
| Civic front columns, awning posts | NyCivicSchool.cpp:165; NyCivicStage.cpp:530 | the school; the jazz cellar THE LOW NOTE | (.22,1.85,.22); (.05,1.45,.05) | few | |
| Building site at ONE LARCH PLACE | `hoarding` NyTowerShell.cpp:106-119 | on the tower's face | none of its own (wall behind) | 1 | boards .6-2.5 m, red gate posts; huts, fence, skips are inside, out of scope |

### Vehicles that stand

| kind | where | solid | count | remarks |
|---|---|---|---|---|
| Kerb-parked car (31 models, NyCarsList.cpp; 2.74 m long and 760 kg to 7.70 m and 2,900 kg; two lorry models are heavier) | src/game/CurbCars.cpp:34-100 | two boxes Metal, src/game/CurbCarsHands.cpp:55-77, inserted in the pool within 45 m | 5,980 places in the whole net (docs/city/NEW_YORK.md:335), not all taken | already moves, dents, can be driven off. Removed for the police and parades |
| Working vehicles (box lorry, refuse lorry, fire engine, ambulance, patrol car and van, artic, tanker, flatbed, mixer, tow truck, sweeper, food truck, school bus, coach, motorcycle, scooter, bicycle, pedicab, carriage) | NyWagon.h:36-63, driven by src/game/CityService and CityEvents | their own bodies | few at a time | sizes in NyWagon.h |
| City bus | NyBus.cpp:96-213, NyFleetRender.cpp | traffic body | by timetable | ~12 m |
| Refuse heap for the lorry | `makeBagPile` NyWagonHorse.cpp:187-211; laid by src/game/CityService.cpp:215-227 | none found | appears on the refuse round | ~1 x 2 x .9, mover, 140 m; separate from Kerb::Bags |

### Not in the table, one line each

- Over ~4 m or fixed to walls: shop signs, blades, marquees, neon, hanging signs, barber poles, clocks, murals, roof letters, fire escapes, flagpoles on facades, elevated platforms and trains, highway decks, the bridge.
- Seasons, street events and street scenes also stand things on the pavement (barriers, cones, stalls, light masts, snowmen, pumpkins, market stalls). They come from `NySeasons*`, `NyEventThings.h`, `NyScenesThings.h`; events and scenes use the last 64 slots of the collision pool (src/main.cpp:3355-3380) and are movers.
- Civic, Landmark plazas, Homes, Harbour, Park, Shore, Play, Kings and Queens have their own parts and were only looked at where noted.

## (a) Surprises and bugs

**Drawn but not solid**
1. Traffic lights: about 540 posts, no solid anywhere. Cars drive through them.
2. Highway lamp masts, about 120-130, no solid.
3. Tree guards, stone tubs by brownstone doors, stoop railings, elevated newels with globes, the globe posts and plate at subway stairs, flower market pails, the STAIR CLOSED trestle, wall standpipes of houses, spring animals, garden name board.
4. Upper parts of things with a solid foot: parasols, stall awnings and poles, shelter roofs, scaffold nets, clock cases, hoop boards, gate arms, sign boards on posts.

**Solid bigger or other than drawn**
5. Wall::Docks: one box over all hire bicycles. Rows of papers, cans, bags and boxes are one box each. Every car is one full box, `carSolid`.
6. Kerb::Cones: the solid covers only the left part of a 2.6 m set.
7. Newsstand racks and Kerb::Steam's base stick out of their solid. Elevated column feet and highway plinths are wider than theirs.
8. Fences and railings are one box per run, up to 160 m (shore). One post cannot be knocked out.

**Not square to the axes.** `Kit::solid` writes the box round the turned shape. Almost all street things are square to the axes; the exceptions I found are the scrap grab (yaw .35) and curved highway rails. A thing knocked askew cannot be put back as one axis box without growing.

**Things joined to other things**
9. Every lamp is drawn twice. src/main.cpp:3043 hands `nyc.lamps()` to `cityRender.create`, CityRender.cpp:385 bakes a `lantern` for each into one city-wide mesh, and that mesh is drawn at main.cpp:9040 and 9226. A falling lamp must be hidden in both meshes. For highway lamps this second lantern stands from y = 0 to about 16 m, through the deck.
10. Live screens on shelters and advert columns are found by the exact size of the solid (`pavements`, NySignsLit.cpp:85-95: .07/.39/1.15 and .13/.43/1.47). Change those half sizes and the screens disappear.
11. Banners hang on every third tall lamp in a separate mesh. Snow caps sit on hydrants, bins, mailboxes and benches (NySeasonsPlaces.cpp). Hydrant positions are read by the police and by the kerb cars.
12. Many systems copy all solids once at start and will go on avoiding a thing that has been knocked down: CityPoliceGround.cpp:41, FolkStreets.cpp:45, FolkSurvey.cpp:51, IncidentsGround.cpp:26, JobsWorld.cpp:63, MindsNet.cpp:33, StreetScenesSurvey.cpp:160, StoryWorld.cpp:161, TalesWorld.cpp:287 (all src/game).

**Drawing.** Most street things are in merged patches, so knocking one down means cutting it out of the patch or drawing the patch without it. Easy ones: traffic lights, shop goods and sandwich boards, kerb cars, events, trees.

**Two things with one name:** Cart (Kerb and FixtureKind), Skip (Wall::Skip on castors and `skip` in yards), A-boards (Wall::Board and sandwich), standpipes (Wall::Siamese and NyFacades), fruit stalls (Wall::Fruit and Goods::Fruit), bag heaps (Kerb::Bags and the refuse lorry's).

**Comments that do not match the code:** sheds "one in twelve", code 11.3%; tree guards "one in five", code 3.5%; lamp posts "the arm that reaches over the road", no arm is drawn for the tall lamp.

## (b) Where to count exactly

| what | where |
|---|---|
| every Kerb and Wall value | after `i.make(...)` in `putKerb` / `putWall`, NyStreet.cpp:127-145; `what` is the kind. The meter row calls `putKerb` three times |
| sheds | `Dresser::made`, NyStreet.cpp:201 (tests/ny_street.cpp:256-257 prints it) |
| tree guards | `m_guards`, NyStreet.cpp:219; clocks `m_clocks`, 250 |
| yards | `Use::made` in `buildYards`, NyStreetYards.cpp:663-702; things inside: count in each yard function |
| yard and under-deck cars | `park`, NyStreetYards.cpp:183 |
| corner posts, ONE WAY posts | loops in `buildMarks`, NyStreetMarks.cpp:225 and 249 |
| fixtures, lamps, trees, fences, boxes | after `NewYork::build`: loop `city.blocks()` and count `fixtures` by `kind`, `lamps` by height, `trees`, `boxes` with `fence`. Kings and Queens are in `city.kings()` |
| highway lamps | `city.lamps().size()` minus the lamps of all blocks |
| traffic lights | `RoadNet::m_heads.size()` after `finish()` (Roads.cpp:221-236) |
| highway piers, rails | `Decks::bents()`, `Decks::rails()`, `Decks::solids()` by `kind` |
| elevated columns | `makePlan().bents.size() * 2`, NyElevated.cpp:111-151 |
| subway entrances | `nysub::allStairs().size()` |
| shop goods, sandwich boards, banners | `NySignCount` returned by `buildNySigns` (`goods`, `boards`, `banners`); tests/ny_signs.cpp:34-35 prints the first two |
| goods by trade | NySignsPlace.cpp:118, by `t.goods` |
| door canopies, standpipes | NyFacades.cpp:177, and 141, 175, 218 |
| brownstone stoops and tubs | CityRender.cpp:232-242, per house |
| kerb cars | places `m_places.size()`, taken now `planned(...).here`, src/game/CurbCars.cpp |
| all solids of a thing's size | after `buildNyParts`: filter `NyDetail::solids` by foot near the ground and size, without `nyIndoors` ones |
