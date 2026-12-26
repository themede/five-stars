# How the rest of the game would meet street things (cones, bins, hydrants, posts)

Read-only study of `the repository root` at 8c770c9, 2026-12-26.
Nothing was built or run: everything below is from reading the code. "Inference" marks a conclusion that no
single line states. Paths are relative to the worktree; `main` = `src/main.cpp`.

## 0. Facts that decide the design (cross-cutting)

- **Three index-aligned lists** hold every solid: `obstacles` (people), `carBlocks` (player's car, debris),
  `world.boxes` (bullets). Layout: props, then 48 wreckage slots (main:1414-1424), then the New York pool of
  `solidSlots = 2000` (main:1425-1438, `src/world/NewYork.h:30-31`, radius `solidLoad = 95`), the last
  `kEventSlots = 64` of which belong to events (main:1431, 3359-3377). All boxes are AXIS-ALIGNED
  (`src/game/Crowd.h:45-61`).
- **The pool is refilled only after the player has moved 14 m** (main:3320-3348: `lengthXZ(at - poolAt) < 14.0f`
  returns) or when `poolAt` is thrown away (main:8547-8548, a kerb change). It takes everything from
  `NewYork::solidsNear` again, so a knocked-over original must be left out THERE or it comes back as an invisible
  wall. No such filter exists.
- **What is a solid today** (`src/world/NewYork.cpp:1314-1366`): boxes, trees, fixtures Bench, Hydrant (.22/.42/.24
  half), Bin (.31/.49/.31), Mailbox, Newsstand, Cart (:1331-1345), lamp posts as a .18 m square column to the lamp
  (:1346-1349), decks, landmarks, extras. `default: continue` (:1340): Signpost, Bollard, BikeRack etc.
  (`src/world/City.h:50-53`) have NO solid. Traffic-light poles have none either: `m_heads` is used only to
  draw (`src/world/RoadsRender.cpp:269,322`).
- **What is drawn is baked per block**: masts of 5 m and over into the far chunk (`src/world/NewYorkRender.cpp:97-105`),
  fixtures and short lanterns into the near batch (:113-118). There is no per-instance hide; one bin cannot be
  removed without re-baking its block or taking these kinds out of the bake. The way to draw moved ones exists:
  `NewYorkRender::addModel` + `place(model, vector<Mat4>)` (`src/world/NewYorkRender.h:47-50`).
- **LooseWorld is empty in New York**: it is filled from `props` only (main:1399-1411). Its engine is DebrisSystem,
  capacity 384 (main:1378), shared with car wreckage and glass.
- **Cost of DebrisSystem for 150 awake pieces**: every awake piece tests EVERY entry of `carBlocks` each substep
  (`src/damage/Debris.cpp:357-360`; box rejection first, :175-188) and pairs are an O(n^2) loop (:445-464). With
  ~2050 slots, 150 awake and 2 substeps at 60 fps that is about 0.6 million box tests a frame, 2.5 million at 15 fps
  with 8 substeps (inference, arithmetic). It needs a grid or a near-list first.
- **DebrisSystem knows no decks**: ground is `Water::groundHeight` = bed height (main:1379,
  `src/world/Water.cpp:149-152`), and deck and rail boxes are taken out of `carBlocks` (main:3339-3340). A loose
  thing on the bridge or the highway falls through to the land (inference).
- **Slots of a lying thing are the AABB of its rotated box** (`src/game/Objects.cpp:24-31, 181-215`). An 8.6 m pole
  lying at 45 degrees becomes a solid square of about 6 x 6 m for people, cars and bullets (inference). Long things
  need several slots along their length.

## 1. Traffic

**Shape and motion**
- An ambient car is "a SCALAR ON A LANE" (`src/game/Traffic.h:6-24`), 260 in New York (`NewYork.h:33`). It follows the
  car ahead by a formula (IDM), box `halfLength 2.1, halfWidth 0.9`, 1350 kg by default (`Traffic.h:165-169`), real
  sizes from its ChassisSpec.
- **It cannot leave the road by itself.** Only `crash()` (`src/game/Traffic.cpp:1231-1274`) takes it off the rail:
  "Off the rail. From here on it is a free body"; after that `driveWreck` (:1171-1228) slides a 2D box with 0.78 g
  of friction.
- **A wreck collides with no wall, post or house**: `driveWreck` reads ground height and, on decks, the parapet only;
  `collide()` (:1276-1397) knows cars and the obstacle list. So an ambient car CAN reach a lamp post, but only as a
  wreck, and today it slides through it unless the post is a DebrisSystem piece (see hulls below).
- A crash needs closing speed > `crashSpeed` 2.0 m/s against a car or an obstacle marked `vehicle` (:1346-1348, 1438),
  or an outside hit >= 9000 J through `applyHit` (:1503-1514: "if (energy < 9000.0f) return").

**What they see**
- One list, `trafficObstacles`, rebuilt every frame at main:5413-5542: service vehicles, kerb blocks, event gates,
  animals, buses and cab, player's car, player, crowd, remote players, police and incident people, wildlife, and last
  the loose things:
  ```
  if (!loose.isMovableSlot(i)) continue;            // main:5531
  t.radius = std::max(box.half.x, box.half.z);      // main:5537  a CIRCLE
  t.id = kLooseObstacleId + i; t.mass = loose.slotMass(i); t.movable = true;   // 5538-5540
  ```
- Pool boxes (dumpster, hydrant, post) are NOT in the list: a dumpster that is a mere solid is invisible. One that
  LooseWorld owns, or that sits in one of the 48 wreckage slots, is seen. Things of top <= 0.35 m are skipped
  (`blocksBody()`, main:5533) unless in a wreckage slot, which is raised to 0.42 half height
  (`Objects.cpp:205-211`).
- `scanObstacles` (`Traffic.cpp:472-523`): a straight corridor 55 m ahead, `|side| <= halfWidth + radius + 0.20` (:484-485),
  not the curve of the lane. A 8 m post as one circle has a radius of 4 m and shuts every lane; give it as a row of
  small circles, as `CityService::obstacles` does (`src/game/CityServiceContact.cpp:111-129`), or as a box with
  `fwd, halfLength, halfWidth` (`Traffic.h:58-77`; note the corridor test still uses `radius` only).

**What they do**
- Brake to it (`Traffic.cpp:693-713`).
- Standing thing (`speed < 0.8`) nearer than 16 m: wants a lane change (:973-978), towards the centre, else the outer
  lane (:994-997). It needs 2 lanes, >= 4 m from the lane's start (:959), >= 24 m to its end (:960) and a free place
  (:1000).
- **Otherwise it waits for ever**: no time-out, no passing inside the lane, no use of the opposite side. Ordinary
  streets have one lane each way, 4.6 m wide; only wide streets and avenues have two of 3.5-3.6 m
  (`src/world/NewYork.cpp:156, 220-221`; nine of 25 streets are wide, :55-57). So a 1.8 m car could pass a bin INSIDE a
  4.6 m lane by leaning, if anything told it to.
- No horn for it: `if (o.vehicle || o.movable) continue;` (:911).
- Drivers' temper sits on top: a wall < 12 m counts as being held up (`src/game/Drivers.cpp:152`), a blocked column
  honks (`src/game/DriversRoad.cpp:164-170`), somebody turns off a jammed street (:41-45), merging lets one in (:78-107).
- Ready tools for squeezing past: `DriverWill::lean` "off the middle of its lane, metres to the right", `side`, `ghost`
  (`src/game/DriversWill.h:36-60`). Nothing sets `lean` from an obstacle.

**What contact does**
- Movable obstacle: closing > 0.40 m/s gives an impact `0.5*red*closing^2`, the car loses `c.speed *= 1 - 0.55*share`
  and stays on its rail (:1353-1374). main:5649-5655 answers with `loose.barrierHit(...)` and `earMix.impact` above 80 J.
- Second path: up to 40 hulls (player's car first, then ambient cars within 90 m of the camera in index order,
  main:5677-5695) are given to DebrisSystem as moving boxes 1.4 m high; impulses return into `tc.vel` or
  `tc.speed/lateralRate`, above 9000 J into `applyHit` (main:5717-5739). This is the path by which a wreck would hit a
  loose post.
- **Buses, cab and about 50 working vehicles are in neither path**: not hulls, no obstacle list of loose things. They
  would drive through a bin (main:5280-5300, 5677-5702).

**The other fleets**
- Buses/cab (`src/game/LaneRider.cpp:208-229` watch, 258-270): brake along their own path; after 15 s standing they
  squeeze by 0.10 m, after 30 s by 0.45 m, never past anything with `half < 0.7`. Not told of loose things
  (main:5280-5289). One line per thing: `fleet.watch(pos, vel, half, halfWide)`.
- Working vehicles: `goRound` really drives round something that will stay (`src/game/CityServiceDrive.cpp:275-300`): at once if `parked`, else after 28 s, with a siren after 0.8 s (:398).
  Fed only traffic, buses, player's car, people (main:5293-5298). Hook: `service.see(ServiceSeen{... Other, parked})`
  (`src/game/CityService.h:58-59, 128-133`).
- Kerb cars (`src/game/CurbCars.h`) never move when hit; `curb.bump(point, 0.8, speed)` gives alarm, glass, dents
  (main:8540-8541).

**Existing hooks for "something lies in the road"**
- Whole link: `RoadNet::setShut(sorted links)` (`src/world/Roads.h:179-181`: "Closed to those who have not turned in yet:
  a fair, a parade, a burst main"), rebuilt every frame from `events.closed()` + `police.blocked()` (main:8510-8514).
  Add own links there.
- Gate across the road: `EventGate {pos, fwd, halfWidth}` (`src/game/CityEvents.h:108`).
- Crews: `service.call(WagonKind, at)` (main:8437); kinds include Tow, Sweeper, FireEngine, Flatbed
  (`src/world/NyWagon.h:23-26`).
- `StreetEvent` is only a readout; it blocks nothing.

**What it would take**: (a) feed traffic, `fleet.watch` and `service.see` from one list of awake or fallen things as
rows of small circles; (b) a passing rule for one-lane streets (lean if the thing leaves about 2 m, else cross when the
other side is clear, else after N seconds call a crew and `setShut`); (c) light things (cone, bag, paper) flagged "drive
over" and left out of the braking list; (d) solids for wrecks; (e) buses and working vehicles as hulls.

## 2. Crowd on foot

**Four kinds of people**
- Crowd actors with bodies: 44 (`NewYork.h:36`). Minds: the pavement people, aims and a net but no bodies. Folk: seen
  only, "no bullet, car or shoulder touches them" (`src/game/Folk.h:10-12`). StreetScenes: staged groups.
  `SpotCrowd.h` figures are a timetable and react to nothing.

**Crowd actors**
- Avoid live boxes of `obstacles` that block a body (top > 0.35 m, bottom < 1.20 m, `Crowd.h:51-54`):
  `Crowd.cpp:1067-1095`. A near list per actor is remade after 30 frames or a few steps, positions are read live, so a
  moved bin IS walked round within half a second. A fallen post of 0.18 m is neither avoided nor solid: they walk
  through it. Give it a height of 0.42 half, as wreckage has.
- Box speed is passed as zero (`passBox(..., Vec3())`, :1093), so nobody steps out of the way of a rolling bin.
- Hard contact: `pushOutOfWorld` over all boxes each frame (:1248-1288).
- They push loose things: `loose.shoveBody` for each actor (main:6431-6440).

**Minds and nets**
- WalkNet is built once from the roads (`src/world/Sidewalks.h:100-165`); live data are only the crossings' timers. No
  dynamic blocking, no rebuild. NavGrid (2 m cells, 180 x 180) is re-stamped only with the pool (main:3345-3347).
- **Dynamic blocking for Minds exists**: `MindKeep {at, radius}` (`src/game/Minds.h:60`), tested in
  `MindsMove.cpp:31-42`, filled every frame from `street.closed` (main:8222-8238). A bin is one circle, a post a row.
- Folk take the same circles as `closed` (`Folk.h:88-89`), but their ways are surveyed once.

**Reaction to a crash or bang**
- Bus: `streetHeard(ChatWhat, pos, size, player)` (main:3155-3160) reaches Chatter, Psyche, Drivers (shots only) and
  SoulCity (crashes not by the player).
- Called for a player crash above 4 m/s (main:8305-8306), traffic impacts > 3000 J (main:8308-8309), a car on the
  pavement (main:8303-8304).
- Answers to Crash: gather, film, call for help, help, shout, advise, joke, stare, duck (`src/game/PsycheChoice.cpp:96-104`);
  to PavementCar: flee, shout (:105-106).
- Standing round a place: `MindSight{pos, room, reach, pull, kind, id}` with `MindLure::Accident` (`Minds.h:58-59`) is
  handled (`src/game/MindsCompany.cpp:462-488`), but main pushes only Music and Event (main:8243, 8249). **Accident is
  never used**: one push gives onlookers round a felled post, and `room` keeps them out of it.
- `Crowd::alarm(at, radius)` (`Crowd.cpp:1203-1212`: flight inside min(radius, 22 m)) is called for gunshots only
  (main:7305).
- `startleAll` (main:3296-3300) reaches wildlife, city animals and StreetScenes, not Crowd nor Minds. Called for player
  impacts > 450 J (main:5340-5341) and traffic impacts > 700 J (main:5608-5609).

**"Jump clear of a runner"** (`src/game/StreetScenes.cpp:298-339`)
- One point threat: `f.player, f.playerVel, f.afoot`. Fires at `fast > 2.6 && ahead < fast * 0.9 && fabs(miss) < 0.75`
  (:304); step to the side `0.85 - way*miss` (:312), up to 4 neighbours move together (:308, 319), never off the kerb
  (`q.z < 0.3`, :318) nor into boxes.
- A car does nothing to a queue today: `if (f.afoot && ...)` (:299) is false while driving.
- **It can serve a car or a barrel**: add `threats {pos, vel, halfWidth}` to `SceneFeed` (`StreetScenes.h:167-179`),
  loop the block, `|miss| < halfWidth + 0.45`, step = halfWidth + 0.5 - |miss|, look 1.5-2 s ahead for a car. For a
  car on the pavement the kerb rule must be allowed to break (the road may be the safe side). It covers only
  StreetScenes; for Crowd put the thing in `streetCars` as a VehicleSense (`src/game/Pedestrian.h:51-74`), for Minds
  add it to `mindCarList` (main:8234).

## 3. Player on foot

- **Solids**: `loose.shoveBody` first (main:6425-6430), then `crowd.resolve(hero, ...)` (main:6457) over `obstacles`,
  axis-aligned.
- **Pushing**: `Objects.cpp:422-478`: impulse = reduced mass x closing speed, at 0.55 m above the feet; on the lid it is
  support, not a shove (:434).
- **StandOn**: `standOn.begin(&obstacles, &loose, hero.pos)` each frame (main:5867); flat tops up to 2.70 m
  (`Crowd.h:48`); loose lids carry with their speed (`Objects.cpp:347-385`). Boxes in the lists work at once; the top is
  the AABB's, always level, so a lying round post is a flat plank.
- **WallMeet**: `pushMass` 70 kg: lighter loose things are pushed, not braced against (`src/game/WallMeet.h:32-33, 53`);
  it gets `&loose` (main:2261).
- **WallClimb**: remembers its box by index and rides along when it moves (`src/game/WallClimb.cpp:59-60, 72-75`).
  If a slot is reused for another thing (wreckage slots are re-dealt every frame, `Objects.cpp:217-246`), the climber
  is carried to it (inference). Stable slots per thing are needed.
- **BodyWorld** (falling bodies): own StaticWorld copy, synced by index from the WHOLE `obstacles` list
  (`src/body/BodyWorld.cpp:23-48`), on wake (main:2144) and every frame while busy (main:6266-6268). Only changed boxes
  are moved, then the grid is rebuilt. No own radius: it holds what the pool holds (95 m). Thin tall boxes become round
  posts (:11-14, 27-29); a slot that was made as one shape keeps its kind: `if (kind == Box) moveBox` (:41), so a slot
  first used for a post stays where it was, for ever. The pool deals its slots anew every 14 m, so this looks like an
  EXISTING fault already: a falling body may meet a post that is no longer there and miss the box that took its slot
  (inference from the code, not tried). It certainly bites when a post falls in its own slot.
- 240 steps a second, at most 18 a frame (:20).
- **Can a fallen body collide with loose things?** Yes with settled or slow upright ones, as immovable boxes. Not with
  tumbling ones: a thing that is not `solidEnough` (tumble < 2.4 rad/s, speed < 5.5 m/s, up.y > 0.62;
  `Objects.cpp:147-156`) is taken out of the list (:256-257). The body never pushes them. Cars are kinematic movers
  there (`BodyWorld.cpp:50-66`, main:5704); the same call could carry the nearest awake things.

## 4. Police, fines, money

- **Two layers.** `Crime {Discharge, Assault, Murder, Property, Reckless, CopHit, CopKill}` (`src/game/Wanted.h:30-39`) is
  the old one; in New York the lambda `crime(...)` maps it to `PoliceAct` (main:3118-3129).
- **Property damage exists**: `PoliceAct::Damage` "damage to property / somebody breaking things up": grade 2, fine $250,
  2 hours, heard at 20 m, 35% of witnesses ring, "Somebody has to pay for that. Guess who."
  (`src/game/CityPoliceLaw.cpp:28`). Also Bump $150, PavementDrive $350, HitAndRun $900, Blast $2500 (:20-22, 29).
- **How it is known**: `PoliceWorks::act` (`src/game/CityPoliceDesk.cpp:108-147`): an officer who sees it, a patrol car
  within 42 m, an officer who hears it, else witnesses (:148 ff; at most 2-3 callers, those with minds decide through
  `testify`). The same act within 6 s and 25 m is one act (:112-113), so a row of five bins is one charge.
- **Nobody reports damage done with a car today** except through people: a passer-by who chooses to call the law on a
  Crash gives `Crime::Property` (main:8367-8378), and an angry driver (main:8716). `Reckless` comes from running
  people down (main:6484-6493). The police themselves add RedLight, Speeding, PavementDrive
  (`src/game/CityPoliceRoad.cpp:62-74`).
- **To add "knocked down a lamp post"**: cheapest is one call `crime(Crime::Property, where, nullptr, 0)` when the
  player's car or hands fell a fixed thing (severity must stay <= 1: above 1 it becomes Blast, main:3125). For an own
  text: a new row in `PoliceAct` (`CityPoliceLaw.h:17-23`), in the table (`CityPoliceLaw.cpp:11-35`, same order) and in
  the switch at `src/game/SoulCity.cpp:134-143`. `wheels = true` makes the car and its plate the description. Saves use
  the key word, not the number (`CityPoliceLaw.h:27`), so adding is safe.
- **Money**: fine = sum x (.6 + .4 worst) x repeats, +15% per arrest (`CityPoliceLaw.cpp:59-65`); taken by
  `PoliceOrder::Pay` (`CityPolice.h:85-97`), the unpaid part stays `owed`. The purse is `fate.cash()/setCash`.
- **Insurance**: only a firm's own (`TradeFirm.h:154`, weekly dues `TradeFirm.cpp:366`, answers in
  `TradeMattersCity.cpp:40, 103`). None for the car or for city property. A bill for a hydrant would be new.

## 5. Sound

- **`earMix.impact(const Vec3& pos, float energyJ)`** (`src/audio/Mix.h:89`, `Mix.cpp:177-192`): one timbre for
  everything, a dull boom of 110 down to 48 Hz with crunch, loudness `energy / 8000 J`, audible to 48 m, 0.14-0.42 s.
  **It has no material.** A bin at 80 J is about 1% loud, i.e. close to silent (inference from the formula).
- Voices: 24 (`Mix.h:146`); when full the quietest dying one is replaced (`Mix.cpp:113-129`). A pile of 150 awake things
  would flush everything else out: impacts must be merged and limited per frame.
- `Surface` has Wood, Stone, Concrete, Metal, ThinMetal, Glass, Water... (`src/weapon/WeaponTypes.h:44-47`; no plastic)
  and `mixTimbre(Surface)` (`Mix.h:54`), but only footsteps use them. The natural extension is
  `impact(pos, energy, Surface)` with own modes in `impactSample` (`src/audio/Output.cpp:194-208`, dispatch :456).
- **Continuous**: one skid loop for the player's car (`setSkid`, main:7908), one engine, wind, rain; tyre hiss as one
  summed loop: `beginHiss / hiss(pos, litres, speed) / endHiss` (`Mix.h:105-107`, main:7867-7873). A hydrant can add its
  litres to that hiss, but it then shares the tyres' loop. There is **no scrape loop** for things.
- **City voices** (`src/audio/CitySound.h`): 24 slots, 20 chosen (`CityVoicesMix.h:18`, `CitySound.h:100`), positional,
  with houses in between. Pushed each frame as `CityNoise{kind, variant, pos, gain, id}` into `cityEar->noise`
  (main:8728-8734; id stays the same while it lasts).
- What exists there (`CityVoices.h:36-44`): Clatter (kitchen-like metal), Hammer (variant 1 = steel), Drill, Steam,
  Vent, Lapping, AirBrake, ShopDoor. The open hydrant scene uses `Vent` for its water
  (`src/game/StreetScenesTalk.cpp:255`), the burst one `Steam` (`src/game/IncidentsWorks.cpp:30`).
- **Missing**: metal clang, hollow bin, glass, plastic, wood knock, metal scrape, water jet. All sound is synthesised;
  no sample files.
- Walls for hearing are only the first 48 fitting entries of `obstacles` (main:7889-7904).

## 6. Saving

- **Format**: text lines, version 1 (`src/game/Save.h:9-12, 26`). `WorldSave` holds feet, clock, weather, the player's one
  car, weapon, health, clothes (:28-46): **no world object**.
- **A slot = that file + named texts**: `SlotExtra::keep(name, text)` / `find(name)` (`src/game/SaveSlots.h:25-34`).
  Lines are cut at 180 letters and joined again (`SaveSlots.cpp:11-28, 43-56`); control characters are dropped only from
  the place name. No limit on the size of a note was found.
- Written at main:3745-3754 (`x.keep("journal", ...)`, events, police, trade...), read at main:3713-3799. **To add
  things**: `x.keep("street", things.save())` in main:3719-3755 and `savedExtra.find("street")` near main:3765. One line
  per thing: stable id (block, kind, index or rounded base position), state (standing, lying, gone, broken), position,
  yaw/pitch, day. 200 things are about 10 KB.
- Key U writes only the plain save without the notes (main:4220-4228); autosave and the menu write the notes
  (main:4230-4237).
- **Loading restarts the program** with `-slot N` (main:4088, 10358-10368), so everything not saved is new.
- **Death resets nothing in the world**: `loose.reset()` and `debris.clear()` are called in ONE place, key G
  (main:4865, 4877). The same for arrest (main:8425-8433: the player is moved, the pool refilled).
- **Key G** (main:4857-4893): repairs the car, `barriers.reset()`, `debris.clear()`, restores `props`, `loose.reset()`,
  re-stamps nav. It loops `props` only, so a New York thing list needs its own `reset()` there plus
  `poolAt = Vec3(1e9f, 0, 1e9f)` to bring the solids back.
- `StateGuard` (`src/game/StateGuard.h:6-19`) guards the player, crowd, camera and weather against non-numbers; not
  debris. A NaN in a thrown thing would reach cars through `hullImpulse` (inference).
- Natural forgetting: tie the list to `events.day()`, so that the city mends its posts overnight.

## 7. Lights and signals

**Street lamps**
- `lamps = nyc.lamps() + nycDetail.lamps` once at start (main:1916-1918); `CityLamp {pos, color, intensity, range,
  outerDeg, fixture, always}` (`src/world/City.h:83-91`).
- Each frame `gfx.clearLights()` (main:8084), then the nearest 16 by distance (main:8104-8118, `partial_sort` REORDERS the
  list: identify a lamp by position, never by index), brightness x `lampDim` (main:8122-8127).
- Card limit 32 lights in all (`src/render/Renderer.h:109`; `addLight` returns false beyond, `Renderer.cpp:844-848`),
  shared with headlights, screens (4), service (6), events (8), seasons (6) (main:8098, 8769-8795).
- **A hook for "dark" exists**: `cutOff(pos)` skips lamps inside `events.scene().dark` rectangles (main:8107-8114, 8121;
  `CityEvents.h:121`). A knocked lamp = one more test there (a small set of dead positions).
- The glowing head is a baked box in `out.glow` (`NewYorkRender.cpp:101`), lit by `lampDim` for the whole chunk (:387): it
  would go on shining in the air until posts leave the bake.

**Traffic lights**
- State is computed, not stored: `RoadNet::light(node, fromLink)` from `m_clock + N.phase` (`src/world/Roads.cpp:722-740`),
  8 / 2.4 / 1.8 s (`Roads.h:154-159`). **An unsignalled node returns Green** (:731).
- Lamps: `m_heads {pos, node, link}`, one per approach (`Roads.cpp:222-236`), pole + one glowing lens drawn one by one
  (`RoadsRender.cpp:265-299`). Not baked, so one head can be skipped or drawn lying down.
- Who reads it: traffic (`Traffic.cpp:729-743`), Minds at crossings (`src/game/MindsMove.cpp:65-95`), buses
  (`LaneRider.cpp:246-258`), police for red lights (`CityPoliceRoad.cpp:62`).
- **A dead signal**: with `N.signalled == false` traffic already does "first come, first served" (`Traffic.cpp:745-773`,
  condition `!N.signalled && !N.freeFlow && N.legs >= 3`). So a setter `setSignalDead(node)` that turns `signalled` off
  gives an all-way stop at once, and red-light fines stop too. Heads must then be drawn from another flag, since
  `m_heads` is built only for signalled nodes. If only ONE of four heads falls, the simplest honest rule is: that
  approach still obeys (the others are visible), the lens is dark.

## 8. Effects

- **One draw call for all particles**: `gfx.drawParticles(vector<ParticleVertex>)` (`src/render/Renderer.h:95-102, 441`;
  `Renderer.cpp:1360-1383`, unsorted, no depth write). `kind`: 0 rain, 1 snow, 2 hail, 3 dust/steam, 4 splash ring, 5 spray,
  6 bubble, 7 foam, 8+ water films (`shaders/weather.hlsl:241-265`). No kind for sparks (nothing glowing); no limit in the
  call.
- **Dust and spray are ready**: push `EventPuff {pos, vel, size, alpha, wet, rnd}` (`CityEvents.h:103`) into
  `townScene.puffs`, or a vertex straight into `eventPuffs` (main:9305-9318; wet = kind 5, else 3,
  `CityEventsDraw.cpp:106-112`). Puffs are stateless: the owner recomputes them each frame.
- **Hydrant jet exists as scenery, three times**: `EventThing::Jet` segments + `SplashRing` for a firemen's test
  (`src/game/CityPoliceFire.cpp:49-60`) and the incident BurstHydrant, a 3.6 m fountain with puffs, a key to turn it off
  and children (`src/game/IncidentsWorks.cpp:8-69`, model `BrokenHydrant`); a fan `SceneThing::Spray` with puddle
  (`StreetScenesTalk.cpp:238-260`). All at places their director chooses. The BurstHydrant look can be reused for a
  hydrant a car has broken; it pushes nobody and wets nothing.
- **SplashFx** (`src/world/SplashFx.h:41-46`): flying water, at most 3600 parcels, 44 per hit, up to 75 m. Input is
  `streetWater.hits()` only (main:7862): `WaterHit {pos, vel, width, depth, litres, kind}`
  (`src/world/StreetWater.h:38-49`). A jet can be fed as extra hits (a copy of the vector with own entries), kind Body.
- **StreetWater**: depth per 0.25 m in a 96 m window (`StreetWater.h:59-61`); water can only be pushed aside
  (`push`, returns 0 below 0.15 mm, `StreetWater.cpp:245`); the fill is one number for the whole street
  (`setFill`, :72). **There is no call to add water at a place**: a puddle under a hydrant needs a new
  `pour(pos, litres)` into `m_push` (it already flows and is drawn).
- **Papers**: `blown->wake(pos, vel, radius)` lifts scraps (`src/world/NyEventThingsWind.h:28`), called for passing cars
  (main:8620); 70 scraps within 38 m (:51-52). There is no call to spawn: a burst bin needs `spill(pos, n)`.
- **Sparks**: none. Hits by bullets are debug lines (`src/weapon/WeaponDebug.cpp:27-39`).
- **Smoke**: tyre and engine puffs belong to the player's car (at most 220-260, `src/game/CarPlay.cpp:744-790`). Fire
  is a heat grid (`src/world/Fire.h`), drawn in New York only through events.
- **Glass**: `debris.spawnShards(center, u, v, normal, burst, count, tint)` (`src/damage/Debris.h:128`), inside the 384
  pieces; when full the oldest resting unpinned piece is dropped (`Debris.cpp:118-126`). Things that must stay need
  `pinned = true`.
- Weather's own dust is capped at 600 and lives round the camera (`src/world/Weather.h:149-158`); no call to emit it at a
  place.

## 9. Time

- **One variable step per frame**: `dt = clampf(dt, 0.0f, 0.1f)` (main:3985-3989); no accumulator. `-shot`/`-bench`: fixed
  1/60, `-hz` 15..240 (main:2726-2727, 3997). Menu open: `dt = 1e-4` (main:4005-4007), so nothing may divide by dt blindly.
- **Order in the frame (main)**: input, save, key G 4861 -> carplay.update 5270 -> fleet 5290 -> service 5299 -> player car's
  impacts heard 5339 -> obstacle list 5413-5542 -> drivers 5549-5571 -> traffic.update 5573 -> traffic impacts 5607-5664
  -> hulls 5677-5703, bodyWorld.movers 5704, carplay.setMovers 5705 -> `loose.buryCarSolids` 5706 -> debris.update 5707
  -> hull impulses back 5709-5739 -> barriers.update 5741 -> loose.sync 5742 -> standOn.begin 5867 -> hero.update 6265
  -> bodyWorld.sync/step 6267-6268 -> crowd.think 6383 -> shoveBody 6425-6440 -> crowd.resolve 6457 -> crowd.animate 6974
  -> weapons 7294 ff -> splash and sound 7862-7917 -> Minds, Psyche, Chatter 8205-8378 -> police, incidents, trade
  8425-8514 -> kerb cars 8542 -> scenes.update 8584 -> placeEventSolids 8613 -> lights 8084 ff / 8767 ff -> draw.
- **Consequences**: traffic sees loose things where they were a frame ago (5530 reads what 5742 wrote). The player's car
  asks `barrierHit` inside its own substeps (`src/vehicle/Chassis.cpp:1579-1599`: "return the energy the barrier ATE" or a
  negative number to bounce, `Chassis.h:250-267`), so breakaway posts fit there: energy > 4 J is enough to be asked,
  and the car loses exactly what was eaten.
- **Substeps**

  | Part | Step | Most a frame | Below |
  |---|---|---|---|
  | Player's car (default) `Chassis.cpp:815-823` | 1/240 | 24 | whole down to 10 fps |
  | Player's car with `-newcar` `CrashCar.cpp:15, 230-236` | 1/240 | 8 | under 30 fps it runs slow |
  | Debris/loose `Debris.cpp:561-564` | 1/120 | 8 | under 15 fps the step grows |
  | Falling bodies `BodyWorld.cpp:20`, `src/phys/World.h:75` | 1/240 | 18 | under 13 fps slow |
  | Traffic `Traffic.cpp:1479` | whole dt, <= 0.1 | 1 | coarse; at 15 fps a car at 14 m/s moves 0.93 m |
  | Sound mix `Mix.cpp:331` | whole dt, <= 1/15 | 1 | |

- **15-60 fps**: the player's car, debris and bodies hold. Weak spots (inference): thin things at speed. At 15 fps an
  ambient car moves about a metre between contact tests, so a cone or a 0.18 m post can be skipped by the traffic list
  (circle test per frame); the hull path is tested at 1/120 s, but the hull itself does not move during these substeps
  (hulls are set once, main:5703). A swept test is needed for posts and cones.
- The project's load guard lowers the frame rate on purpose (`src/gpu/LoadGuard.h:3-19`), so 15-30 fps is a normal state
  on this machine, not a rare one.

## 10. Shortest list of missing pieces, by weight

1. A registry of street things with stable ids: leaves the static ones out of `solidsNear` and the block bake, owns its
   slots (several per long thing), draws by `addModel/place`, resets on G and by day, saves as a note.
2. Physics with a broad phase for 150 awake (DebrisSystem as it is scans 2050 boxes per piece), decks as ground.
3. One feed of things to traffic, buses, working vehicles, `MindKeep`, `MindSight::Accident`, scenes' threats.
4. A rule for passing on one-lane streets, otherwise a single bin in a lane stops that street for good.
5. Material in `impact`, a scrape loop, a water jet; sparks; `StreetWater::pour`; scraps `spill`.
6. `cutOff` for dead lamps, `setSignalDead(node)`.
7. One call `crime(Crime::Property, ...)`.
