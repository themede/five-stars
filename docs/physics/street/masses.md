# Street furniture: sizes, masses, strengths (New York / US cities)

Collected 2026-12-26 for a driving game. Reference car: 1.4 t.

## How far to trust this file

- **[R]** = I opened the page and read it. **[S]** = I saw the figure only in the search engine's extract of that page. FHWA (highways.dot.gov) refuses automated reading, the National Academies page came back blank, and PDFs were not opened (no downloads), so **every FHWA, crash-test and PDF figure is [S]**. Check the original before quoting one outside the game.
- **calc** = arithmetic from sizes and density, shown. **estimate** = my engineering judgement, no source found.
- Densities used: steel 7850, cast iron 7200, concrete 2400, granite 2720, green wood 900, moist soil 1600 kg/m3.
- All "force at bumper" figures are calc for a hit 0.5 m above ground.

## 1. The car: energy budget

| speed | energy | momentum | front crush on a wall | force on a wall |
|---|---|---|---|---|
| 20 km/h | 21.6 kJ | 7.8 kN*s | 0.20 m | ~210 kN |
| 50 km/h | 135 kJ | 19.4 kN*s | 0.51 m | ~530 kN |
| 90 km/h | 438 kJ | 35.0 kN*s | 0.91 m | ~960 kN (front is used up, cabin starts to go) |

- Stiffness: a linear spring of ~750 N/m per kg of car, so **~1050 kN/m for 1.4 t** over the full front. The source is a study of 1999-2004 US barrier tests; single models ran from ~550 to ~3265 kN/m. [S] https://saemobilus.sae.org/content/2005-01-1375/ . Another SAE paper warns that one linear spring is only an approximation. [S] https://saemobilus.sae.org/content/940914
- A narrow post meets less structure: use **350-500 kN/m** (estimate, a third to a half of the full front).
- Cross-check: a 1662 kg car at 36 mph (58 km/h, 215 kJ) hit a steel transmission pole. Peak ~41 g, all over in 0.12 s, car thrown back at 7 mph, pole only dented 3 in. [R] https://www.tdworld.com/transmission-reliability/article/20973370/impact-of-a-car-crash-on-a-steel-transmission-pole . The spring above gives ~43 g at 56 km/h, so it fits.

**Loose objects.** Speed lost by the car = m/(1400+m) x v x (1+e), with e about 0.2:

| object mass | at 20 | at 50 | at 90 km/h |
|---|---|---|---|
| 5 kg (cone) | 0.1 | 0.2 | 0.4 km/h |
| 20 kg (drum, crowd barrier) | 0.3 | 0.8 | 1.5 |
| 90 kg (pay station, mailbox) | 1.4 | 3.6 | 6.5 |
| 200 kg | 3.0 | 7.5 | 13.5 |
| 500 kg (full water barrier) | 6.3 | 15.8 | 28 |
| 900 kg | 9.4 | 23.5 | 42 |
| 1900 kg (jersey barrier, full planter) | 14 | 35 | 62 |

This is for a centred hit on something free to move. A tall object hit low tips and rolls over the bonnet instead; its effective mass is then smaller (next section).

## 2. Breakaway poles: rules and tests

- **Speed change limit:** 16 ft/s = 4.9 m/s for the car (older AASHTO, and still the figure given for luminaire poles in current MASH); NCHRP 350 used 5.0 m/s. [S] https://highways.dot.gov/media/15176 , https://www.nationalacademies.org/read/27869/chapter/4
- **Stub left in the ground:** at most 4 in (100 mm). [S] https://highways.dot.gov/safety/rwd/reduce-crash-severity/faqs-breakaway-sign-and-luminaire-supports
- **Maximum mass above the base:** 450 kg (1000 lb) recommended; heavier poles can crush the roof. [S] https://highways.dot.gov/media/16236
- **Test cars:** 820 kg at 20 and 60 mph (old), 1100 kg from 19 mph (MASH test 3-60). So the base must already let go at ~30 km/h under a small car. [S] same FHWA and National Academies pages
- **What counts as breakaway:** slip base, frangible couplings, or a **cast aluminium** transformer base. A pole that merely bends needs its own crash test. [S] FHWA FAQ above
- **Measured, coupling base:** 816 kg pendulum at 35.3 km/h lost 3.1 m/s; 4.8 m/s calculated at 100 km/h; pole and lamp 461 kg; stub 32 mm. [S] https://highways.dot.gov/media/16236
- **Measured, another base:** 820 kg at 34.2 km/h lost 3.3 m/s, 1.7 m/s extrapolated at 100 km/h (the extract of this table was garbled). [S] https://highways.dot.gov/safety/rwd/reduce-crash-severity/hardware-eligibility-letters/safety-eligibility-letter-ls-54
- **Energy, calc from those two tests:** impulse 2.5-2.7 kN*s, **~21 kJ removed from the striker** (that includes the nose crushing and the pole being thrown). **Use 15-20 kJ to release a breakaway base.** The rule itself allows at most ~4.0 kN*s, i.e. 2.9 m/s for a 1.4 t car.
- **Mass felt at the bumper, calc:** a 9 m pole hit at 0.5 m behaves like **0.3 x its mass** (uniform rod spinning about its centre). Checked: 0.3 x 461 kg gives 4.65 m/s at 100 km/h against 4.8 in the letter.
- **Which way it falls:** within 2/5 of its height sideways from the lane, and within one full height along the direction of travel. [R] https://www.txdot.gov/manuals/trf/hwi/lighting_design_and_layout/pole_placement_guidelines-chdcgcic/falling_area_for_breakaway_poles-i1004983.html
- **Cities mostly avoid them:** not used where there are many pedestrians, where wires are close, on concrete barriers or behind guard rail. [R] https://www.txdot.gov/manuals/trf/hwi/lighting_design_and_layout/pole_placement_guidelines-chdcgcic/when_not_to_use_breakaway_poles-i1004883.html . An Iowa guide advises against them near pedestrians at 45 mph or less. [S] https://www.intrans.iastate.edu/wp-content/uploads/2019/11/TSIS_faq22l.pdf
- **New York's standard lamp post has a steel transformer base** [R] https://www.nycstreetdesign.info/node/26 . Steel is not on the list above, so I infer that it is **not breakaway: it bends or tears at the base** instead of flying off. I found no NYC text that says so outright.

## 3. The table

| item | size | mass kg | material, fixing | strength / breakaway | source | sure? |
|---|---|---|---|---|---|---|
| Traffic cone 28 in | 0.71 m, base ~0.36 m | 3.2 (7 lb); up to 4.5-5.4 | PVC, rubber base, loose | none; folds, goes under the car | [S] https://www.ferguson.com/product/work-area-protection-corporation-28-in-standard-traffic-cone-7-lb-w28pvcs/_/R-4719299 lists 7 lb | manufacturer |
| Traffic cone 36 in | 0.91 m | 4.5-5.4 (10-12 lb), up to 6.8 | same | none | [S] https://trafficsafetystore.com/traffic-cones lists 10, 12, 15 lb | seller |
| Channelizer drum | 0.91 m high, 0.46 m dia | shell 3.6-4.5 + base 11-18 = **15-22** | polyethylene on a tyre ring or rubber base, loose | shell pops off the base by design (estimate) | [S] https://www.modot.org/media/17446 and /13686: 36 in, 18 in, base 25 lb or 40 +/-2.5 lb | official (Missouri DOT) |
| Litter basket, wire mesh (NYC) | ~0.85 m high, ~0.6 m dia (estimate) | **13.6** empty; to ~45 full or soaked | steel mesh, stands loose (sometimes chained) | crushes flat, ~2-5 kJ (estimate) | [S] https://fastcompany.com/90957464/nycs-new-trash-cans-are-bigger-sleeker-and-rat-proofish : 30 lb empty; workers may lift ~100 lb | secondary |
| Litter basket, new NYC type | ~1 m (estimate) | body not found; estimate 60-90 with concrete base; liner 4.5 | metal body on a concrete base, plastic liner | slides, then tips | [S] https://www.route-fifty.com/infrastructure/2019/12/new-york-city-next-generation-trash-can/162001/ : liner ~10 lb | body mass: estimate |
| Steel / cast street bin | ~1.0 x 0.6 m | 60-120 | plate or cast iron, bolted with 3-4 M10-M12 | bolts let go at ~20-40 kN (estimate) | none found | estimate |
| Wheelie bin 240 L | 1.07-1.10 x 0.58 x 0.74 m | **11.4-16** empty; ~40-60 typical; 96 kg max load | HDPE, 2 wheels, loose | bounces, lid opens, may split at 50+ | [S] https://www.export.kaiserkraft.com/din-en-840-waste-bin/b/S56910 , https://testvalley.gov.uk/wasteandrecycling/bin-specifications | manufacturer |
| Black rubbish bag | ~0.7 x 0.5 x 0.4 m, ~0.1-0.15 m3 | 8-15 (light 4, food waste 20+) | thin PE film, loose | bursts at ~20 km/h and up | calc: 0.12 m3 x 100 kg/m3 = 12 kg | estimate |
| Fire hydrant, dry-barrel (New York type) | ~0.75-0.9 m above ground; barrel ~0.18-0.2 m | whole unit **196** (432 lb, for 5 ft bury); above ground **~80-110** (estimate) | ductile/cast iron; upper barrel on a breakable flange or shear bolts ~50 mm above ground, stem has a breakable coupling | force figure **not found**. Estimate: ~30 kN*m = 60-80 kN at bumper, 5-10 kJ, so it lets go from ~20-25 km/h. **Main valve stays shut, no geyser** | mass [S] https://www.ferguson.com/product/american-flow-control-waterous-classic-pacer--5-ft.-mechanical-joint-assembled-fire-hydrant-wwb67laolsdal/4085835.html ; behaviour [R] https://www.fireengineering.com/leadership/the-fire-hydrant/ ; [S] https://www.environmental-expert.com/downloads/model-929-reliant-fire-hydrant-brochure-460873 (valve stays closed on the traffic model) | mass: seller; behaviour: secondary + manufacturer; force: estimate |
| Fire hydrant, wet-barrel (California) | same | above ground ~70-110 (estimate) | break-off bolts at the flange, water always in the barrel | water escapes: geyser 9-12 m, see section 5. Some have a check valve that limits it | [R] fireengineering page above | secondary |
| Parking meter, single, on post | ~1.4-1.5 m | post 8.6 kg/m x 1.2 m = 10, head ~8-10, total **~20** | zinc or iron head on 2.5 in steel pipe, set in concrete | pipe yields at 5.9 kN*m = **12 kN at bumper** (calc): folds at walking pace and up | [S] https://duluthmn.gov/media/7298/2019-transportation-detail-binder.pdf : 2.5 in pipe. Head mass not found | calc + estimate |
| Pay station (NYC MuniMeter) | 1.71 x 0.475 x 0.40 m | **90** (198 lb); another make 79 (175 lb) | steel cabinet, bolted to concrete | ~4 anchors; shears at ~40-80 kN (estimate) | size [R] https://www.nycstreetdesign.info/furniture/munimeter ; mass [S] https://www.flowbird.group/smartcity/us/?p=3801 , https://ipsgroupinc.com/wp-content/uploads/2024/08/MS3-10-inch-Brochure-07-31-24-WEB.pdf . Matching the NYC meter to that model is my inference from the same width | official size, manufacturer mass |
| Lamp post, steel, cobra head, 30 ft | 9.1 m; base 0.19-0.20 m, wall 3 mm; arm 2.4 m | pole **109** (240 lb); + arm ~25-30, lamp ~8-10, base ~30-50 (estimates) = **170-200** | tapered galvanised steel on a steel transformer base, 4 anchor bolts | if fixed (New York): yields at 40-46 kN*m = **80-90 kN at bumper**, folding it takes ~40-60 kJ. If breakaway: 15-20 kJ. Mass felt ~50-60 kg | pole [S] https://lightmart.com/30-foot-round-tapered-steel-light-pole-7-5-inch-diameter-11-gauge-quick-ship ; NYC type [R] https://www.nycstreetdesign.info/node/26 (8 ft arm, steel base), 30 ft davit [R] /node/598 | manufacturer mass, calc strength |
| Decorative cast-iron lamp post | 3.1-4 m | **172** (one maker); New York historic types with big bases **250-450** (estimate) | cast iron, or iron base with steel/aluminium shaft; 4 anchor bolts | brittle: snaps in 2-4 pieces, little energy (5-15 kJ), at ~50-100 kN (estimate) | [S] https://www.archiexpo.com/prod/kronemag-millenium-srl/product-90760-1854429.html | manufacturer (not New York) |
| Traffic signal pole with mast arm | pole ~6-9 m, arm 4.6-9 m (15-30 ft) | **1020** (2250 lb, Wisconsin type); older New York guyed-arm poles ~350-500 (estimate) | steel, 4 big anchor bolts, deep foundation | **deliberately not breakaway**: impractical with a cantilever arm. 300 x 6.4 mm tube yields at 189 kN*m = **~380 kN** at bumper (calc) | mass [S] https://wisconsindot.gov:443/Documents/doing-bus/eng-consultants/cnslt-rsrces/tools/prods/657/0300/millerbernd-poles.pdf ; policy [S] https://connect.ncdot.gov/projects/Roadway/RoadwayDesignAdministrativeDocuments/Standard%20Signal%20Pole%20Placement%20-%20Clear%20Zone.pdf | official drawing |
| Pedestrian signal post | ~3 m, 114 mm pipe | post 48 (16.1 kg/m), with heads and base **~80** | steel or aluminium pipe, often screwed into a cast aluminium base | steel pipe yields at 18 kN*m = 35 kN; cast aluminium base cracks sooner, ~5-10 kJ | none found | calc + estimate |
| Sign post, U-channel | ~3 m, 2-2.4 m out of ground | **3.0-4.5 kg/m** (2-3 lb/ft), so 8-12 + sign 2-5 | rolled steel, driven, or bolted to a stub | accepted as breakaway up to 3 lb/ft by itself: bends flat or snaps. ~2-4 kN at bumper, 1-3 kJ (estimate) | [S] https://highways.dot.gov/safety/local-rural/maintenance-signs-and-sign-supports/iv-sign-supports | official |
| Sign post, square tube 2 in | same | ~3.2 kg/m solid wall, less with holes (calc) | perforated steel tube in a ground sleeve | breakaway up to 2 1/4 in; yields at 2 kN*m = 4 kN | [S] same page | official + calc |
| Wooden utility pole, 40 ft class 4 | 12.2 m, 1.8 m buried, 10.4 m out; ~0.27 m dia at ground | **490-576** (1080-1270 lb) + wires, transformer 150-400 | treated southern pine, set in earth | breaks at ~108 kN*m = **~215 kN** at bumper (calc: 0.27 m, 55 MPa) | [S] https://www.ledlightingsupply.com/light-poles/40-foot-wood-pole-class-4-treated-southern-yellow-pine . A special breakaway wooden pole still took 6 m/s from an 820 kg car at 96 km/h: [S] https://highways.dot.gov/media/16301 | manufacturer mass, calc strength |
| Steel bollard, 6 in pipe with concrete (ordinary) | ~0.9-1.1 m out, ~1 m deep, 168 mm | pipe 28 kg/m + fill 19 kg/m; ~50 above ground | set in a concrete footing | yields at 46 kN*m empty, ~55-60 filled = **~115 kN**; ~45 kJ to bend 45 degrees | calc | calc |
| Steel bollard, crash-rated | ~0.9-1.1 m | 150-400 | reinforced foundation | stops a 6804 kg truck: M30/K4 at 30 mph = **612 kJ**, M40/K8 = 1090 kJ, M50/K12 at 50 mph = **1700 kJ**; P1 = under 1 m travel. **Treat as immovable for a car** | [S] https://ameristarperimeter.com/site-documents/resource-pages/Barrier%20and%20Bollards%20Guide.pdf | manufacturer, energy is calc |
| Flexible plastic post | 0.91 m, ~50-80 mm | **1-2.3** (2.1-5 lb) | polyurethane, bolted or glued | survives at least 7 bumper + 7 tyre hits at 55 mph; back within 15 degrees of upright in 5 min | [S] https://ftp.dot.state.tx.us/pub/txdot-info/cst/DMS/4000_series/archives/4400-1222.pdf ; mass [S] https://xwalk.com/?p=8785 | official test, manufacturer mass |
| Newspaper box | ~1.2 x 0.5 x 0.43 m | **40-60** with coin box and feet; more if weighted | 1.5 mm sheet steel, loose, chained or bolted | slides and tumbles, door flies open | mass not found; calc: shell alone 23 kg. A newsrack patent mentions a 26 lb stabilising weight: [S] https://patents.google.com/patent/US5893615 | estimate |
| Blue mail collection box | ~1.25-1.3 x 0.6 x 0.5 m | **90-110** empty, mail +10-40 | ~2.7 mm steel plate on 4 legs, 4 anchor bolts | thin feet tear out at ~30-60 kN (estimate) | mass not found; calc: shell 61 kg + legs, chute, door | estimate |
| Bus stop shelter (New York) | 2.72 m high; 4.27 x 1.52 m standard, 3.05 x 1.52 short | **900-1100** (estimate) | stainless steel and glass, bolted, only 150-200 mm below the surface | tempered glass 10 mm breaks into crumbs at a touch; posts fold at ~20-40 kN each | size [R] https://www.nycstreetdesign.info/furniture/bus-stop-shelter ; a 2.8 x 1.7 m Czech one is **445 kg** [S] https://www.externalworksindex.co.uk/Docs/1742919767789/preview/Egoe-X1200LSSJ02400-bus-shelter-with-seating.pdf . Calc for New York: glass 16 m2 x 25 = 400, frame 300-400, ad panel 200-300 | official size, estimated mass |
| Information kiosk (LinkNYC) | 2.90 x 0.89 x 0.28 m | **~350-450** | steel/aluminium cabinet with screens, bolted to a footing | ~100-200 kN (estimate); stays put at 20, torn off at 90 | size [S] https://www.nycstreetdesign.info/furniture/linknyc . Mass calc: 0.72 m3 x ~550 kg/m3 | official size, estimated mass |
| Payphone on pedestal | ~2.1 x 0.8 x 0.6 m | 100-150 | steel and glass, bolted | ~40-60 kN | not found | estimate |
| Street bench (NYC) | 2.29 x 0.52 m, seat 0.46, back 0.87 m | **110-140** (a 6 ft steel-slat bench ships at 117) | steel or cast ends, bolted to concrete | 4-6 anchors, ~40-60 kN; slats bend | size [R] https://www.nycstreetdesign.info/furniture/benches ; [S] https://www.webstaurantstore.com/lifeyard-6-black-slatted-metal-bench/475BSM6BLK.html | official size, seller mass |
| Bike rack, NYC large hoop | 0.856 m dia, with crossbar | **25-45** | cast metal, on concrete | cast ring cracks or its bolts shear, ~20-40 kN | [R] https://www.nycstreetdesign.info/furniture/large-hoop-rack ; mass calc: 3.5 m of 45 mm solid iron = 40 kg | official size, calc |
| Bike rack, inverted U | 0.9 x 0.6 m | **12-15** | 2 in steel pipe (5.4 kg/m), flanges | each leg yields at ~6 kN; flattens | calc | calc |
| Bicycle / share bike / delivery e-bike | 1.7-1.8 m long | 12-15 / **20** (45 lb) / 30-45 | loose or locked | crumples, slides | [R] https://en.wikipedia.org/wiki/Citi_Bike ; others not found | secondary; rest estimate |
| Motorcycle | ~2.1 m | 180-250; scooter 100-130 | on side stand | falls, slides at mu ~0.4 | mass not looked up | general knowledge |
| Bistro chair / table | chair 0.82 x 0.42 x 0.5 m; table 0.6 m dia | **4.8** / 7-12 | sheet steel, folding, loose | fly | chair [S] https://www.finnishdesignshop.com/en-us/product/bistro-metal-chair-tonka ; table not found | manufacturer; table estimate |
| Parasol with base | 2.7 m dia, 2.4 m high | base **11-34** (24-75 lb) + umbrella 6-9 | cast iron or steel plate, loose | tips; canopy catches air | [S] https://www.bbqguys.com/galtech/european-cast-iron-75-lb-umbrella-stand-white | seller; umbrella estimate |
| A-board sign | 1.14 x 0.64 m | **8-9**, +1-5 with sand or water | plastic, loose | flies | [S] https://www.walmart.com/ip/16670418692 | seller |
| Hot dog push cart | 1.43 x 0.9 x 1.36 m (small) to 2.1 x 1.25 m | **102-204** empty (225, 290, 450 lb); full +80-150; big New York sidewalk carts ~400-700 loaded (estimate) | stainless sheet on wheels | sheet shell crumples, scatters its load; propane bottle | [S] https://www.800buycart.com/?p=298 , ?p=296 | manufacturer |
| Food truck | ~5.5-7.3 x 2.4 x 3 m | **5400-5900** (12-13 thousand lb) | vehicle | a heavy parked vehicle: the car stops | [S] trade press, probably https://www.ccjdigital.com/business/article/14923074/equipment ; step vans are 10-14 thousand lb gross: https://www.energy.gov/eere/vehicles/fact-707-december-26-2011-illustration-truck-classes | secondary |
| Newsstand kiosk (NYC) | 3.05-3.66 x 1.52 x 2.74 m; small 2.4 x 1.2 | **2000-2700** with stock | stainless steel and glass, on a slab with utilities | wall panels give at 30-60 kN; the frame stops a car at 20-50 | size [R] https://www.nycstreetdesign.info/furniture/newsstand ; mass calc: 34 m2 of shell x 50 + stock | official size, estimated mass |
| Fruit crate, full | 0.5 x 0.4 x 0.25 m | 10-20 | wood, card or plastic, loose | bursts | not found | general knowledge |
| Wooden pallet 48x40 | 1.22 x 1.02 x 0.14-0.17 m | **15-22** (17 typical) | softwood, nailed | snaps, ~1 kJ | [R] https://en.wikipedia.org/wiki/Pallet | secondary |
| Cardboard box 0.46 m | 0.46 x 0.46 x 0.41 m | 0.8-0.9 empty; 5-15 full | corrugated board | crushes | calc: 1.58 m2 x 0.55 kg/m2 | calc |
| Cable reel, wood | 1.22 m / 1.83 m dia | 55-80 / **180-280** empty; with cable up to several tonnes | wood, steel bolts; **rolls** | rolls away, splinters at 90 | [S] https://okonite.com/media/wysiwyg/Engineering%20Technical%20Center/Tech_33.pdf (72 in: 397-592 lb), https://www.repackify.com/knowledge-base/wooden-spools (48 in: 120-160 lb) | manufacturer; table columns hard to read |
| Concrete planter, round 48x36 in | 1.22 dia x 0.91 m, wall 76 mm | shell **816-907**; filled **~1900** | concrete, not fixed | slides at mu ~0.6 | [S] https://zoro.com/petersen-manufacturing-48-round-security-planter-concrete-rp48x36/i/G3479047 ; soil calc 0.68 m3 = 1090 kg | manufacturer + calc |
| Planter, NYC street rule | up to 0.9-1.2 m high, at least 1.53 m3 of soil | **2500-3500** filled | durable single material, not fixed, moved by forklift | as above | [R] https://www.nycstreetdesign.info/furniture/planters ; mass calc: soil 2450 kg | official size, calc |
| Tree | 100 mm trunk is the limit: above it counts as a fixed object | calc: 7 kg/m at 10 cm, 28 at 20, 64 at 30, 113 at 40 (crown extra: ~150 / 600 / 1500 kg whole tree, estimate) | rooted | see section 4 | [S] https://www.fhwa.dot.gov/planning/css/resources/csetrees (measured 100 mm above ground) | official limit |
| Street tree guard (NYC) | ~3.05 x up to 1.52 m, at least 0.46 m high | 40-60 for three sides | solid steel bars | bends; 5-10 kN per post | [R] https://www.nycstreetdesign.info/furniture/tree-guards | official size, estimate |
| Chain-link fence, 6 ft | 1.83 m high, posts every 3.05 m | **~13-15 per metre** (mesh 6.7, rail 3.4, posts 4.6) | posts 60 mm pipe, 5.4 kg/m, in concrete | a post yields at 3.1 kN*m = **6 kN**; car goes through at 20+, mesh wraps it and drags 2-4 bays | [S] https://sweets.construction.com/swts_content_files/351/P141456.htm : 3.65 lb/ft posts, 2.27 lb/ft rail; mesh calc | manufacturer + calc |
| Wrought-iron railing | 0.9-1.2 m high | 25-35 per metre | bars ~16-20 mm, posts leaded into stone | post 5-10 kN, breaks from the stone | not found | estimate |
| Police crowd barrier | 2.6 x 1.12 m (NYPD's are ~2.1 m) | **15-20** (34-44 lb) | tubular steel, flat feet, hooked together | each flies; hooked ones drag 2-3 neighbours | [S] https://www.zoro.com/angry-bull-barricades-steel-barricade-hot-dipped-galvanized-steel-44-in-height-85-ft-length-44-lb-silver-ac-hdx85-br-ga/i/G1095185/ | manufacturer |
| Wooden police sawhorse | 4.27 m (14 ft) plank | 35-50 | timber, loose; being phased out | plank snaps | [S] https://theurbanmermaid.blogspot.com/2016/03/saw-horses.html (14 ft, described as heavy); mass calc: 14 ft of 2x10 + legs | estimate |
| Water-filled barrier | 1.83 x 0.46 x 0.81 m | **35** empty, **~500** full (1100 lb); a 1.09 m high one 43 / 606 | polyethylene, pinned to neighbours | splits and dumps ~460 L at 40-50 km/h and up (estimate) | [S] https://www.trafficsafetystore.com/shop/water-wall-water-filled-barrier-orange-without-optional-fence/TWW-O , https://highways.dot.gov/safety/rwd/reduce-crash-severity/hardware-eligibility-letters/safety-eligibility-letter-b-130 | manufacturer + official |
| Concrete jersey barrier, 10 ft | 3.05 x 0.61 x 0.81 m | **1815-2020** (4000-4450 lb) | reinforced concrete, loose or pinned | slides at mu ~0.5-0.6; does not break under a car | [S] https://48barriers.com/products/concrete/10-jersey-barrier/ , https://belson.com/Concrete-Jersey-Barriers | manufacturer |
| W-beam guard rail | top at 0.79 m; steel 2.66 mm; posts every 1.905 m | rail **10 per metre**, posts 23 each: **~23-25 per metre** | W6x8.5 steel posts 1.83 m long, driven, or 6x8 in wood | gives way 0.9-1.8 m (strong posts), 1.6-2.6 m (weak posts) under a 2 t pickup at 100 km/h, 25 degrees | layout [S] https://highways.dot.gov/safety/rwd/reduce-crash-severity/hardware-eligibility-letters/safety-eligibility-letter-b-133 ; give [R] https://en.wikipedia.org/wiki/Traffic_barrier ; mass calc | official layout, calc mass |
| Dumpster 4 yd3 | 2.0 x 1.3-1.5 x 1.7 m | plastic **143**; steel **300-400** (estimate); full 700-1500 | steel 2.7 mm, often on casters | dents, rolls or slides | [S] https://www.webstaurantstore.com/toter-fl040-10082-4-cubic-yard-graystone-front-end-loading-mobile-trash-container-dumpster-2000-lb-capacity/991FL040GY.html (315 lb, 2000 lb load) | manufacturer (plastic); steel calc 216 kg shell + frame |
| Roll-off skip 20 yd3 | 6.7 x 2.4 x 1.4 m | empty **~1900-2200**; full 4500-5000 | 3-5 mm steel on skids and rollers, loose | the car stops | [S] https://www.dumpsters.com/articles/dumpster-weight-limits : 3750-6500 lb over all sizes, 20 yd holds ~3 US tons | secondary |
| Sidewalk shed (NYC) | deck ~2.4-3 m up, posts every ~2.4-3 m | **500-700 per bay** of ~2.5 m | steel posts and beams, timber deck, feet on boards, **not anchored** | designed for deck load 300 lb/ft2 (14.4 kPa), 150 for light ones, and only **2% sideways**: a post knocked out drops its bay | [S] https://www.nyc.gov/site/buildings/safety/sidewalk-sheds.page , https://www.nyc.gov/assets/buildings/pdf/baseline-shed-design.pdf . Post spacing and mass not found | official loads, estimated mass |
| Scaffold frame bay | 1.52 x 2.0 m frame, bay 2.1 m | frame ~20-23; brace 5.2; planks 3 x 20; **~110 per bay and lift** | steel tube 42 mm, pinned | a leg buckles at ~5-10 kN sideways | [S] https://www.lowes.com/pd/Build-Frames-Steel-Cross-Brace-for-Scaffolding/5013953749 (brace 11.6 lb) | brace: seller; rest estimate |
| Portable toilet | 2.29 x 1.12 x 1.22 m | **75** empty (165 lb); 95-200 in use, tank 227 L | polyethylene, loose | tips from ~10 km/h, shell splits | [S] https://www.satelliteindustries.com/restrooms/standard/axxis/ | manufacturer |
| Light tower / generator on trailer | 4.3-4.8 x 1.4-1.65 x 1.5-2.0 m, mast 9.1 m | **760-920** (1680-2020 lb) | steel, 2 wheels + jacks | tips, mast falls | [S] https://www.sunbeltrentals.com/equipment/detail/1178/0120415/4000w-wide-vertical-mast-light-tower/ | rental firm |
| Manhole cover | 0.61-0.69 m dia, ~25-40 mm | **45-68** ordinary 24 in; **113-136** heavy | cast iron, lies in its frame | not moved by a car; lifts only from below | [S] https://neenahfoundry.com/blog/how-much-does-a-manhole-cover-weigh-and-why-does-it-matter/ , https://encyclopedia.com/manufacturing/news-wires-white-papers-and-books/manhole-cover . New York's own not found: use 120 | manufacturer / secondary |
| Gravestone, granite | slab 0.61 x 0.61 x 0.15 m + base | slab **154** + base ~150 = ~300 | set on a base with putty or dowels | topples at ~2-5 kN; chips | calc: 2 ft3 x 170 lb; method [S] https://www.nps.gov/articles/000/calculating-the-weight-of-stone.htm | calc |
| Fuel dispenser | ~2.2-2.4 x 1.2 x 0.6 m | **363-386** (800-850 lb) | sheet steel, bolted to the island over a sump | shear valve under it snaps and **shuts off the fuel**; force not found, estimate 40-80 kN for the cabinet | mass [S] https://www.scribd.com/document/639282303/Untitled ; valve [S] https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/6913046 | secondary |
| Shipping container, empty | 20 ft: 6.06 x 2.44 x 2.59 m; 40 ft high: 12.19 x 2.44 x 2.90 m | **2250-2840** / **4150-4280** | corrugated steel ~2 mm | the car stops; side dents ~0.1-0.3 m | [S] https://www.dhl.com/us-en/home/global-forwarding/freight-forwarding-education-center/cargo-container-sizes-and-types.html | carrier |
| Pop-up tent 3x3 m | 3 x 3 x 3.3 m | **11-27** (24-60 lb), weights +4 x 10-18; with table and goods 80-150 | thin steel or aluminium frame, loose | collapses round the car | [S] https://www.webstaurantstore.com/backyard-pro-courtyard-series-10-x-10-white-straight-leg-light-duty-steel-instant-pop-up-canopy-tent/554LTBP10X10W.html | seller |
| Christmas tree, 2 m | 2 x 1.2 m | 15-30, stand +3-10 | loose or tied | drags under the car | not found | general knowledge |
| Pumpkin | 0.25-0.35 m | 4-9 | loose | bursts at ~15-20 km/h | calc: 0.3 m sphere x ~500 kg/m3 = 7 kg | estimate |

## 4. What a 1.4 t car does (my reading of the numbers above; all estimates)

| object | 20 km/h | 50 km/h | 90 km/h |
|---|---|---|---|
| cone, bag, box, chair, A-board, crate, tent | pushed or run over | flies 5-15 m | flies 15-40 m, breaks |
| drum, basket, bin, crowd barrier, bicycle | pushed 1-3 m | thrown 10-20 m, car loses ~1 km/h | thrown 30 m+, car loses 1-2 |
| sign post, parking meter, fence post | bends over | flattened or torn off, car loses 1-3 | torn off |
| mailbox, pay station, newspaper box, bench | feet bend, stays or leans | torn off, slides 5-15 m, car loses 4-7 | flies, car loses 7-10 |
| dry hydrant | bumper dented, may hold | snaps clean, no water, car loses 5-8 | snaps, thrown 20 m+, car loses 7-10 |
| lamp post, breakaway | on the edge (21.6 kJ against 15-20) | down, car loses ~5-6 | down over the car, loses ~5 |
| lamp post, New York steel base | car stops, post leans | folds at the base, car loses ~10-20 | torn off, car loses ~10-15 |
| cast-iron lamp post | car stops or post cracks | snaps in pieces, car loses 5-15 | shattered, car loses 10-15 |
| wooden utility pole | car stops | cracked, car stops or nearly | broken, car loses a third to a half of its speed |
| signal pole with arm | car stops | car stops, pole dented | car stops or nearly, pole leans or falls |
| ordinary 6 in bollard | car stops | bent 20-45 degrees, car stops | flattened, car wrecked |
| crash-rated bollard | car stops | car stops | car stops, front gone |
| jersey barrier, square on, not linked | shoved ~0.3-0.5 m | shoved ~3-4 m | shoved ~8-11 m |
| water barrier, full, not linked | shoved ~1-2.5 m | bursts, car loses ~16 | bursts, car loses ~28 |
| full planter (1.9 t) | shoved ~0.3-0.5 m | shoved ~3-4 m | shoved ~8-10 m, cracks |
| food truck, skip, container | car stops | car stops | car stops |

Shove distances are calc: shared speed after the hit = v x 1400/(1400+m), then friction with mu 0.55 (0.35 for plastic). Linked barriers move far less.

**Trees.** Bending strength (calc, 50 MPa green wood) and energy. The energy formula is E = 38.7 x D^2.31 (J, D in cm) for fir. I am quoting it **from memory**: the search confirmed the paper and that such a law exists, but not the coefficients ([R] abstract, https://academic.oup.com/treephys/article-abstract/26/1/63/1676209). Another study measured about half as much for beech coppice ([S] https://meetingorganizer.copernicus.org/EGU2011/EGU2011-4925.pdf).

| trunk | force at bumper | energy to break | result for a 1.4 t car |
|---|---|---|---|
| 8 cm (new street tree) | 5 kN | 5 kJ | goes over at 20 |
| 10 cm | 10 kN | 8 kJ | goes over at 20 |
| 15 cm | 33 kN | 20 kJ | holds at 20, breaks at 50 |
| 20 cm | 79 kN | 39 kJ | breaks at 50 with heavy damage |
| 25 cm | 153 kN | 66 kJ | about the limit at 50 |
| 30 cm | 265 kN | 100 kJ | stops a car at 50, may break at 90 |
| 35 cm | 421 kN | 143 kJ | about the limit at 90 |
| 40 cm and more | 628 kN | 194 kJ | stops the car at any city speed |

## 5. Water from a broken hydrant

- **New York (dry-barrel): nothing sprays when it is knocked off.** The main valve is below ground and the pressure holds it shut. [R] https://www.fireengineering.com/leadership/the-fire-hydrant/ . For honesty: a trickle from the barrel; a real jet only if the valve is damaged or the hydrant was already open.
- Hydrant opened in New York: **over 1000 gal/min (63 L/s)**; 20-25 gal/min with a spray cap. [S] https://www.nyc.gov/site/dep/news/25-025/dep-warns-against-illegally-opened-fire-hydrants-record-breaking-heatwave
- Two 2.5 in and one 4.5 in outlet: about **1500 gal/min (95 L/s)** or more. [R] fireengineering page above
- A 4.5 in outlet alone, calc (Q = 29.84 x 0.9 x d^2 x sqrt(p)): 2400 gal/min at 20 psi (150 L/s). This overstates it: wide outlets run partly empty.
- **Geyser, California:** 40 ft (12 m), ~60 000 gal in under 20 min, so **about 3000 gal/min (190 L/s)**. [S] https://www.cbsnews.com/amp/sanfrancisco/news/accident-triggers-corte-madera-geyser . Another: 30 ft (9 m). [S] https://www.cbsnews.com/sacramento/news/south-sacramento-fire-hydrant . Press talk of hundreds of feet is eyewitness exaggeration.
- Calc: a 9 / 12 / 15 m jet needs 13 / 15 / 17 m/s at the hole. **Suggested: 12 m, 15 m/s, 150-190 L/s, up to 20 min or until shut off.** Real shut-off took from 20 minutes to 5-9 hours.

## 6. Friction on dry asphalt

| pair | use | basis |
|---|---|---|
| rubber | 0.5-0.8 | [S] https://engineeringtoolbox.com/friction-coefficients-d_778.html |
| motorcycle on its side | 0.35-0.55, take 0.42 | [S] a public spreadsheet of test results (0.26-0.61), unverified; tests exist in SAE 840250 https://saemobilus.sae.org/content/840250 : surface matters, speed and model do not |
| steel, smooth sliding | 0.4 (0.3-0.6 when it gouges) | estimate, in line with motorcycles |
| hard plastic (bins, barriers) | 0.3-0.4 | estimate |
| wood | 0.5-0.6 | estimate |
| concrete, cast iron base | 0.55-0.65 | estimate |
| wet road | multiply by ~0.7-0.8 (rubber), ~0.9 (metal) | estimate |

## 7. How long repairs take in New York

- **Street light repair, all kinds:** 8.3 days on average, up from 6.3; it was 3.5 or less in 2010-2023. [S] https://www.nyc.gov/assets/operations/downloads/pdf/pmmr2026/dot.pdf
- **Priority hydrants:** 1.8 days in fiscal 2024 (2.2 before). [S] https://www.nyc.gov/assets/operations/downloads/pdf/mmr2024/dep.pdf . In 2009 it was 15.2 days. [S] https://comptroller.nyc.gov/reports/audit-report-on-the-department-of-environmental-protections-handling-of-fire-hydrant-inspections-and-repairs
- **A knocked-down pole:** no figure found. Estimate: made safe within hours, stump and cone for days, new pole in 2-8 weeks. A traffic signal is back on a temporary pole within a day.
- A dry hydrant needs only a new flange and coupling: 1-2 hours of work (estimate).

## 8. Not found

No source for: force or energy to break a hydrant flange; force to break a fuel shear valve; mass of the blue mailbox, newspaper box, LinkNYC kiosk, NYC shelter, newsstand, NYC lamp posts (steel or historic), parking meter head, NYC hoop rack; NYC sidewalk shed mass and post spacing; mass of the wooden sawhorse; tests of cars against trees by trunk size; results of the 1979 tests of cars against ordinary 40 ft class 4 poles (they exist: https://mwrsf.unl.edu/researchhub/files/Report210/TRP-03-05-79.pdf , not opened); friction of steel, plastic and wood on asphalt from a proper table. All of these are estimates above.

The three guesses that matter most for feel and are worth checking first: the hydrant's break force, whether New York lamp posts are fixed, and the wooden pole at 50 km/h.
