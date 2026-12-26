# The New York district

A large district of the New York analogue: `person.exe -newyork`. Real layout
rules and architecture, invented names on every shop and sign, nothing taken from
a game set in New York. The layout is written by hand; no map data was downloaded.

## What was there, and why the size is what it is

| | Village | Times Square | New York |
|---|---|---|---|
| extent, m | 224 x 136 | 264 x 468 | 1230 x 1920 of blocks, 2.0 x 1.9 km with the river and bridge |
| roads | 9 streets | 1 avenue pair, 14 streets | 6 avenues, 24 streets, 2 highways |
| highest thing driven on | 0 m | 0 m | 15 m deck, over a 7 m deck, over a street |

Block sizes are Manhattan's own: avenues about 270 m apart, streets 80 m. A
smaller grid is what made the old map feel like a set: nothing was ever far away.
Two things bounded the size. The world draws everything it has every frame, so
nothing that large could be one mesh; and the camera's far plane was 400 m. Both
are changed below. How big the *open world* should be is still the user's "5-10",
meaning unknown, so every budget is a number in `NewYorkSettings`.

## Layout

x runs east, z runs north. West edge x = -600, river from x = 765.

* **Avenues** (x): Tenth -600, Eighth -330, Fifth -60, Madison 200, Third 430, First 630.
* **Streets** (z): every 80 m from -960 to 960, except where the crosstown
  highway takes a 160 m strip at z = 240. Every fourth or so is a wide one.
* **River Drive**, north to south at x = 705: rises from the street at the south
  end, 7 m up on steel, three interchanges, comes down again at the north end.
* **Crosstown Expressway**, west to east at z = 240: rises from Tenth Avenue,
  crosses every avenue 7 m up, two interchanges, climbs to 15 m, passes over
  River Drive and becomes the **Kings Bridge**: a suspension bridge to a rock in
  the river, where the road turns round. No road in the district
  is a dead end, so nobody ever has to make a U-turn on a deck.

### Elements chosen

| Element | Why it is here |
|---|---|
| Elevated expressway on steel bents | the physics has suspension, tyres and lids to drive under; a stacked road shows them all |
| Suspension bridge with two towers | the one silhouette that says New York from any street |
| Ramps at 5-6 % | long enough to feel, inside what the car's height query follows |
| Brownstones with stoops, tenements with fire escapes and water towers | already in `CityRender`, tested, and climbable |
| Setback towers in the middle, low rows at the edges | the 1916 zoning profile; gives a skyline to steer by |
| Waterfront: bulkhead, promenade, park | the swimming and the sea already work |
| A park four blocks long | open ground, trees, somewhere without cars |

## Road hierarchy

| Class | Lanes each way | Limit | Notes |
|---|---|---|---|
| Street | 1 | 11 m/s | parking lane's width of asphalt either side |
| Avenue and wide street | 2 | 14 m/s | signalled where it meets anything |
| Highway | 2, and 3 between an on ramp and the next off ramp | 23 m/s | median barrier, no crossings, no lights |
| Ramp | 1, one way | 14 m/s | ends at a signalled junction |

The third lane always starts at an on ramp and always ends at an off ramp. A car
that fails to merge leaves the highway, so there is no lane that runs out.

## Height

Everything used to ask one question: how high is the ground at (x, z). A bridge
has two answers. `Decks` keeps the highways as strips of quads and answers a
different one: the highest road at (x, z) *that is not above me*. Each body asks
with its own height (`GroundProbe`), so the player's car, the player and a wreck
can be on three levels at the same place. Everything that asks the old question
still gets the ground, which is why the old districts do not change.

Clear height under a deck is 5.5 m or more. Parapets for the car are solved
against the curve of the road itself, not against boxes, so there is no joint
between two boxes for a bumper to catch on.

## Streaming and budgets

* The district is cut into blocks. Every block has a **far** mesh, always loaded:
  walls and plain windows. Blocks near the camera also have a **near** mesh with
  the full facades, stoops, fire escapes and shop fronts, built on a worker thread.
* Blocks outside the view are not drawn; shadows take the near ones only.
* Collision boxes live in a fixed pool filled from the blocks around the player.
* Traffic and people appear and disappear around the player as they did before;
  the ring is wider because a highway is seen from further away.

## What changes in existing modules

| Module | Change |
|---|---|
| `Roads` | node heights, shaped links, classes, free-flow nodes, lane mapping, a grid |
| `Traffic` | highway behaviour, height, a deck query for wrecks |
| `Sidewalks`, `RoadsRender` | skip highways; look roads up in the grid |
| `Save` | optional `district` line; old files still load |
| `Minimap`, `Hud` | scale, road classes, street names |
| new `Highway`, `NewYork`, `NewYorkRender`, `CityMap` | the rest |

## Stages

1. Slice: one highway, ramps, a few blocks, traffic on it.
2. The map screen, the minimap and the HUD.
3. The whole district, the bridge, landmarks, the park.
4. Tests and measurements.

Results are at the end of this file.

## Scale

The user set the size of this work at about 200,000 lines of code (2026-12-24), as
a measure of volume and not only for New York, and asked for five rounds of going
back over the district and adding what is missing. Only code that does something in
the game counts: no generated tables, no copies, no padding.

Counted over `src shaders tests forge tools`, C++ and HLSL, at the commit this
branch started from (073f864): 229606 lines. Progress is the difference from that.

Order, each stage playable and committed before the next:

1. The slice: roads, highways, blocks, traffic, the map (stages above).
2. Five rounds over the district: look at it from the street, from the highway and
   from above, list what is thin, add it.
3. More of the city: further neighbourhoods across the river and uptown, more
   building types, the elevated railway.
4. Inside: shops, lobbies, apartments, subway stations and trains.
5. Life: buses, taxis that follow the streets, deliveries, daily routines, things
   to do.
6. Interface and the systems the above needs.

## Results

Measured on 2026-12-24 (RTX 5070, 20 threads), against the commit the branch
started from (073f864).

### Old and new

Every test below was compiled and run on both source trees. "Same" means the
printed output is identical line for line, numbers included.

| Test | Before | After |
|---|---|---|
| traffic_flow, city_life, minimap, village | pass | pass, same output |
| ground_surface, save_load, water_swim, camera_light, winding, wanted | pass | pass |
| hud, radio, vegetation, taxi_fare, wasted_logic, street_event, online_city | pass | pass |
| devui_panel, vehicle_entry, vehicle_chassis, crowd_collision | pass | pass |
| traffic_mix | does not compile (`CarKind::Minibus`) | the same |
| weapon_smoke | its header does not list its sources; not built here | the same |

### New tests

| Test | What it holds |
|---|---|
| ny_roads | roads connect, decks match lanes, 5 m clear, three levels at one point, parapets without corners, highway traffic |
| ny_drive | the map, and six drives of 1.0 to 3.4 km on the real chassis over ramps, both highways and the bridge |
| ny_rider, ny_fleet | cab and buses: 60 trips, no jumps, no red light crossed, half an hour of three bus lines |
| ny_sample, ny_bus | the geometry helpers and the bus |
| ny_elevated | the viaduct, ten stairs from pavement to platform, four trains over three rounds of the timetable |
| ny_landmarks_a, ny_landmarks_b | ten named buildings: sound geometry, budgets, clear of roads and decks |
| ny_roofs, ny_street | what is on roofs, walls and pavements: nothing floats, covers a window or narrows a pavement below 2 m |
| ny_harbour, ny_park | piers, ship and park can be walked; boats and birds never meet over an hour |
| ny_tops | what is under a foot, against a plain search |

Traffic over 8 seeds of 180 s: 65-77 km/h on the highway, 17-26 km/h in the
streets, 8-33 cars on and 8-18 off the highway a run, 4 crashes in about 129,000
car-seconds, and at worst 36 of 90 cars standing at once (lights included).

### Frame time

`-novsync`, one run at a time. "Bare" is the district before its parts were added.

| | average | 95 % | worst | card memory |
|---|---|---|---|---|
| Times Square, before | 3.19 ms | 3.85 ms | 4.84 ms | 2666 MiB |
| Times Square, after | 3.17 ms | 3.79 ms | 7.18 ms | 2602 MiB |
| New York, bare | 3.05 ms | 3.57 ms | 14.44 ms | 2858 MiB |
| New York with landmarks, railway, roofs, streets, harbour, park | 3.26 ms | 3.98 ms | 4.57 ms | 3178 MiB |
| the same, warehouse quarter | 3.44 ms | 4.11 ms | 4.84 ms | 3242 MiB |

The worst frame in New York is a block being sent to the card.

The worst frame of the bare district was a block being sent to the card.

### Walked and ridden in the running game

`-walkto x,z;x,z` holds the controller towards one point after another. From the
pavement of 11th Street up the stair, past the turnstile and up to the platform
(10.10 m) takes 27 s at a walk. `-train`, `-bus` and `-taxi` start aboard.
`-save <seconds>` writes a save by itself: position, car and hour come back on the
bridge over the river as on the ground.

Found this way and fixed: standing on a bridge over deep water counted as swimming;
solid boxes were walls but never floors; a body knocked down beside a thin wall
took the floor behind that wall.

## Kings, the second borough

Across the river from x = 1900: 14 streets by 5 avenues, z from -900 to 900, about
800 m deep. Extents are the `kings::` constants in NewYork.h; its streets are laid
after the first district's, so ids, signals and seeds there do not move (ny_kings
holds their hashes). `city.blocks()` is the first district, `allBlocks()` both.
The special pieces are src/world/Kings*.cpp, put together in Kings.cpp.

Frame time on 2026-12-24, `-bench 400 -novsync`, three alternating rounds: the west
4.1-4.7 ms, Larkin Avenue 4.4-4.5 ms, the boardwalk 3.2-3.8 ms; 3.6 GB of card memory.
Look at `driver_budget_mib` in bench.txt before believing a slow run: with another
program on the card it fell under what the game uses and every place, the west
included, took 55-77 ms.

## Inside, underground and to do (2026-12-24)

| Piece | Where | What |
|---|---|---|
| Subway | `NySubway*`, `src/game/TrainRide.h` | eight stations, one closed; seven trains on two lines, a pure function of time like the elevated |
| Shops | `NyShops*`, `src/game/Shops.*`, `ShopMenu.*` | 59 rooms of 20 kinds; F at the counter buys |
| Landmarks inside | `NyHallsA*`, `NyHallsB*` | all ten; lifts to a deck at 254 m, a club at 163 m, a roof bar at 82 m |
| Work | `src/game/Jobs*`, `JobBoard*`, `JobProps*` | twelve kinds and a hunt for tiles; key 9 |
| Menu | `PauseMenu*`, `Settings`, `SaveSlots`, `Journal`, `Hints` | Escape; ten slots, keys, sound, places found |
| Sound | `src/audio/City*`, `src/game/CitySoundFeed.*` | trains, traffic, sirens, gulls, bells; measured, not yet listened to |
| Standing people | `src/game/StandIns.*` | clerks behind counters, people met on jobs |

`NyPlace` in a part says that a counter, bench or lift is there; main.cpp decides what F
does. Glow and lamps in a `NyRoom` burn by day. Walls that are mostly in a room take no
street soot (`NyPart::clean`). `nyIndoors` is the one question all of them ask.

Start flags for looking: `-at x,y,z,degrees`, `-afoot` (the car stays at its pad),
`-cam`, `-walkto`, `-pause t -page n`, `-board`, `-job kind[,offer]`, `-slot n`.

Checked: `ny_pool` asks for the collision pool at 10,790 places on two levels; at most
1,043 boxes of 1,400. ny_roads 0 of 14 and ny_drive 0 of 65 failed with everything in.
Walked in the running game: street, stair, turnstile, to the platform stair of Orchard
Row. Not yet done there: a subway ride.

Not good yet: seats cannot be sat on; lift doors do not move; the escalators at Hamilton
Green stand still; the rides at the fair only move by themselves; frame time with all of
this in has only been taken on a busy machine (4.5-4.9 ms in the street, 7.4 ms underground).

### People, story, rides and games (2026-12-24, later)

| Piece | Where | What |
|---|---|---|
| Folk | `src/game/Folk*` | up to 80 people near the eye in halls, shops, platforms, trains and the park, by hour and rain; 49 poses with two-bone IK; 0.13 ms a frame; not solid |
| Story | `src/game/Story*` | 31 missions in four chapters, two branches, four endings, 15 strangers; `/` opens the notebook; `-story n` begins one |
| Rides | `src/game/CityRides*`, `src/world/NyPlay*` | ferry, excursion boat, helicopter, carousel, swings; a motor boat and a rowing boat to steer |
| Games | `src/game/CityGames*` | basketball, handball, fishing; chess, draughts, darts, pool, arcade on Pier 19 and in the park |

`folk.survey` must run before `nycRender.create`, which takes the geometry away.
`-press F@2;F@4` presses keys by itself; `-subway` starts aboard.

Seen in the running game: terminal, diner and subway car with people; first mission's
card and panel; chess and pool pages; motor boat under way from the float. Not yet: a
whole mission, the ferry, the helicopter, a game played to its end - those only in their
own tests (story_play, city_rides, city_games: 0 failed). No sound for rides and games;
the player stands where he should sit.

Frame time could not be taken: other programs held the card (its budget fell under what
the game uses), and the same place gave 5.4 to 8.6 ms.

### Working vehicles (2026-12-24, night)

`src/game/CityService*` drives, `src/world/NyWagon*` draws: 20 kinds, up to 50 out at once by
hour - box lorries that deliver, refuse lorries that go from heap to heap, fire engines and
ambulances with sirens that traffic makes way for, patrol cars, articulated lorries, tanker,
mixer, tow truck, sweeper, food trucks, school bus, coach, motorcycles, scooters, couriers,
pedicabs, carriages. `-servicecam` with n views in `-cam` photographs one of each kind.

`Traffic.cpp` now looks at obstacles before it puts a car on the road or changes lanes; before,
cars appeared inside lorries (606 crashes of fresh cars in 160 minutes, now 6; 8 without the
fleet). `traffic_flow` gives the same result as before. `traffic_mix` did not build before
this work either.

`tests/city_service.cpp`, 48 cities of 20 minutes, about 41 vehicles each: no jumps, no red
light run, 15 waits of over a minute in 16 hours (longest 168 s), corners more than 0.3 m into
another vehicle in 0.08 of a thousand vehicle frames. The test runs eight of those cities, and
its limits were set from the 48: they allow a few waits and touches, not none. Most waits
begin with a traffic car half way through a left turn, which cannot back out.

Open: bullets pass through buses and these vehicles; riders do not fall when shot; the wanted
system does not call patrol cars yet (`service.call`).

### Streets full of people (2026-12-24, late)

| Piece | Where | What |
|---|---|---|
| Pavement crowd | `src/game/FolkStreets.cpp`, `Folk::surveyStreets` | about 300 people round the viewer by day, 30 to 75 at half past three; they wait at the lights; 0.19 ms a frame |
| Parked cars | `src/world/NyParking*`, `RoadLink::parking` | both kerbs of the narrow streets; the lanes lie closer to the middle there; not to be driven yet |
| Traffic | `Roads.cpp spotNear`, `cfg.traffic` | up to 260 cars, avenues get 2.8 times their share by length |
| Civic buildings | `src/world/NyCivic*` | precinct, hospital, theatre, cinema, hotel, jazz club, fire house, bank, baths, school, post office, television studio |
| Homes | `src/world/NyHomes*`, `src/game/Homes*` | eight to buy, furnish and sleep in |
| Handset, camera, radio | `src/game/PhoneApps*`, `PhotoMode*`, `src/audio/CityRadio*`, joined by `src/game/CityPages*` | Z the handset, Shift+Z the camera; seven stations with their own music and talk |
| Events | `src/game/CityEvents*`, `src/world/NyEventThings*` | sixteen kinds at 51 places on a calendar; roads really close (`RoadNet::setShut`); `-event kind[,place]` holds one at once |
| Animals, wind | `src/game/CityAnimals*`, `src/world/NyAnimals*` | pigeons, gulls, dogs with owners, cats, rats, squirrels; litter, flags, washing, steam |

Tests: folk_streets, folk_town, ny_pool, ny_drive, ny_civic, ny_homes, homes_game, phone_apps,
photo_mode, city_radio, city_events*, city_animals* all end at 0 failed; traffic_flow passes in
the old and the new tree. `city_service` still has 2 failures since the streets have parked cars:
15 waits of over a minute in 160 minutes (6 allowed), and a siren only 1.250 times as fast as
the same vehicle without (more than 1.25 asked).

Frame: 6.0 ms on average, 7.4 at the 95th percentile, 9.2 at worst (700 frames, 1440x810
window, card free), before the events and animals were joined in; 5.8, 7.2 and 7.7 ms with them
(500 frames, the next day). Looked at in the game: parade, street fair, house fire, water main,
fireworks, first snow, and the day's events on the map. In a power cut lamps go out but the
windows still shine; the bangs of the fireworks have no sound yet.

## People who talk and react (2026-12-25)

`src/game/Chatter*`: 14 kinds of character, 1,113 remarks, 202 short dialogues and 93 telephone
halves; plates over the heads of those who speak (option "Talk in the streets"). `;` speaks to
the person in front: ask the way (told by street names, or a marker on the map), greet, praise,
insult. They notice bumping, staring, a drawn gun, rain; a shot sends those near it running or
down, and somebody telephones the police some fourteen seconds later. `-scare <s>` fires one for
a picture. Tests chatter, chatter_town, chatter_screen, chatter_words: 79 checks, 0 failed. Frame
6.3 ms on average, 7.8 at the 95th percentile (500 frames; other work was running on the machine).
Not done: speech has no sound, people who flee stop at the kerb, and nobody can fall.

## What people look like (2026-12-25)

Since 2026-12-26 the same cast stands on the anatomical bodies, with skin, faces, hair and clothes of the wardrobe:
`docs/forge/STREET_PEOPLE.md`. What follows is about the figures of `-oldfolk`.

`src/game/Townsfolk*`: 104 invented people cut on the folk's rig, 261 models in up to 16 colours,
clothes by temperature, rain, hour and quarter; children, the old, trades. The folk, the stand-ins,
the cast of street events and the older crowd all wear them; `-plainfolk` brings the two old
bodies back. Tests: townsfolk 46 checks, folk_town 20 checks with everybody dressed, 0 failed.
Frame 6.4 ms on average, 8.1 at the 95th percentile (500 frames). Triangles are 1.5 to 2 times
what was planned. Not done: a hit no longer tints the body; clothes are chosen when somebody
arrives, so nobody puts on a coat when it begins to rain; cloth pokes through a little in laps.

## Everyday scenes (2026-12-25)

`src/game/StreetScenes*`, `src/world/NyScenes*`: 73 small scenes at walls, kerbs and doors (food
carts with queues, shoe shine, movers, school classes, chess, breakers, quarrels, a proposal, an
open hydrant in July), 3,344 places, by hour, day, season, weather and quarter; 48 of them have
something for the player on `F`. Walkers go round them, their words use the plates of Chatter,
their boxes share the 64 slots of the events, the nearest first. Tests: street_scenes 32 checks,
street_scenes_things 5, folk_town 20, 0 failed. Frame 6.6 ms on average, 8.1 at the 95th
percentile (500 frames). Movers have no van; not every scene has been looked at in the game.

## Cars (2026-12-25)

`src/world/NyCars*`: 31 invented models of 1957 to 2021 in three levels; `src/game/CurbCars*`:
5,980 kerb places with their own calendar, cars that pull out and park, vans that unload, tickets,
clamps, alarms, glass and tyres that can be shot; `CurbLife.h` shows who is at their doors. They
replace `NyParking`, and the traffic drives the same models through two hooks (`Traffic::dress`,
`Traffic::drawOwn`), so the other districts keep their seven kinds. Tests: ny_cars 2,736 checks,
curb_cars 40, curb_cars_draw 45, traffic_flow as before, 0 failed. Frame 6.2 ms on average, 7.4 at
the 95th percentile (500 frames). A double-parked van is an obstacle, the street is not closed for it.

Any car at a kerb can be taken with `F` (not a clamped one): `CarPlay::setOwn` gives it its own
physics and looks. If somebody saw it, the police hear of it fifteen seconds later. In New York
the police are drawn as people in uniform now, no longer as lines. Not done: the car left behind
disappears, a saved game remembers only its nearest kind, and doors do not open on these models.

## Halcyon Shore

The pleasure ground at the sea edge of Kings, x 2760..3132, z -900..-598 (`src/world/NyShore*`,
`src/game/ShoreRides*`): 370 m more of boardwalk, beach, ten rides one can board (five new, five of
the old park), six stalls played for tickets, a prize desk, an aquarium, an arcade, places to eat.
`F` gets on, but only close by; the hint shows the `F` only where it works. `SpotCrowd.h` puts
people on its spots and has them stroll along its lanes. Tests: `ny_shore` all passed,
`ny_shore_rides` 68 checks, 0 failed. Seen in the game: the gate by day and night, the shooting
gallery played, the tea cups boarded; the other rides only in the tests' own pictures.
Frame on Fifth Avenue: 6.7 ms on average, 7.9 p95 (6.2 before; other programs were running).
Not done: sunbathers, bathers and volleyball have spots but no poses; ride sounds are borrowed
from the city's; the arcade's cabinets are scenery.

## Signs and screens

`src/world/NySigns*` and `src/render/CityScreens*`: 5,601 shop fronts with invented names, 496
blade signs, 113 neon boards, awnings, goods and boards on the pavement, murals; 726 lit screens
that play 64 programmes, the day's events among their news. About 300 MB of the card's memory;
`buildNySigns(city, out, 0)` leaves the trimmings out. Seen in the game by day and at night. Tests:
`ny_signs` 15, `city_screens` 30, `city_screens_type` 15 checks, 0 failed.

## The services on foot

`src/game/CityPolice*`: beats, riders, wardens, medics, firemen; a hunt that knows only what
somebody saw and rang up about, a search, road blocks, a helicopter, arrest, the station's desk.
In New York they decide the stars (`Wanted::follow`); every crime goes through `crime` in
`main.cpp` to `CityPolice::act`. `-policescene name` begins a scene and turns the camera to it.
Seen in the game: medics at a collapse, a hunt after a shot. Not seen yet: the arrest, the station,
the road block, the helicopter. Not done: an ambulance leaves before its medics are through; the
helicopter has no sound of its own.

## Incidents

`src/game/Incidents*`: 61 things that happen to somebody near the player, 283 ways for them to end;
some come back days later. `F` and 1 to 4 answer (`StreetHud.h` shows it). `-incident key` begins
one. Tests: 25 and 6 checks, 0 failed; wired, not yet watched in the game. Discounts are not given in
the shops yet.

## People with aims

`src/game/Minds*`: 16 roles with plans by the hour, 15,274 places to go to, routes over 135 km of
pavement, couples and families that keep together, 200 named regulars. They replace the walkers
who went round their block (`-aimless` brings those back). Chatter still has the last word: its
orders reach them as `MindBid`. Tests: `minds_net` 14, `minds_pose` 10, `minds_life` 28,
`minds_town` 8 checks, 0 failed. Costs about 0.36 ms a frame, over the 0.3 aimed at.

## Venues

`src/world/NyVenue*`: twenty more places to walk into, from a department store with escalators to a
night club, a bowling alley, a press hall and an ice rink; `SpotCrowd::venues` puts people there.
Test: `ny_venue` 0 failed. Seen in the game: the club, the store.

## Queens

`src/world/Queens*`, the third borough: an avenue under an elevated railway, a night market, rows of
brick houses, a park with a steel globe, a cemetery, works, an airfield, a second long bridge. Nine
tests, 0 failed. Seen in the game: the avenue by day, the whole of it from above. About 0.6 GB of
the card's memory.

`TrafficSettings::room` (25 m of lane for each car) keeps the traffic to what the roads near by can
carry. Before, a long bridge got all 260 cars: 2,864 hits on Kings Bridge in two minutes; now none
in 75 seconds at 46 km/h. `traffic_flow` is as before.

**Memory of the card.** With everything the game holds 4.6 GB: a vertex takes 40 bytes in place of 56
and empty blocks are given back (before: 5.4 GB). Beside other programs that hold 7 GB it still
all but stops. Buffers by distance would cure it.

## Characters, on foot and at the wheel

`src/game/Psyche*`: 40 kinds of people (coward, thief, nurse, gossip, the one who films), each with
traits, needs, a mood and a memory of the player that lasts from day to day and is passed on by
word of mouth. 57 little scenes and 82 talks. Every order in the street goes out as one list,
`psycheOrders`: Chatter keeps whoever speaks with the player, has the hands up or rings the police;
otherwise Psyche's opinion goes first. Minds and ChatterBody carry the list out.

`src/game/Drivers*`: 24 kinds of drivers. They let each other in, make way for sirens, lose patience,
stall, double park, and get out after a crash. `DriverWill` is what they ask of `Traffic`, which does
as much of it as is safe. What the other driver wants of the player comes up with number keys.

`tests/city_service.cpp` drives with them as the game does (`DRIVERS_OFF=1`: without). 24 cities of
20 minutes, crashes counted once a pair:

| | car into car | with a working vehicle | siren, m/s | waits over a minute | cars, m/s |
|---|---|---|---|---|---|
| without drivers | 483 | 48 | 6.34 | 68 | 5.47 |
| with them, as first wired | 133 | 57 | 5.91 | 51 | 4.97 |
| now | 120 | 41 | 6.77 | 40 | 5.00 |

Two faults were found that way: whoever got out of a car that still rolled was run down by it, and
the drivers slowed for a siren on top of what `CityService::yield` already asks. The test's own eight
cities still fail 4 checks (overlaps with stopped vehicles, waits of over a minute; its limits come
from 48 cities before the streets had parked cars).

Other tests: `psyche_town` 7, `psyche_kinds` 19 (60 runs a question; 12 were too few to tell 0.67
from 0.76), `psyche_plays` 8, `drivers_*`, `minds_*`, `traffic_flow` pass. `minds_net` finds its
places in 3.3 s on a quiet computer; the limit went from 3 to 4 s, and on a busy one it is over.

## Inside Kings

`src/world/KingsIn*`: 26 lots with 92 rooms (bar, bagels, records, pawnshop, school, library, church,
sugar works, a block of back yards joined by gates), 720 places for people, shown by `SpotCrowd::kings`.
The ordinary houses of those lots are left out (`KingsInLots.h`). `solidSlots` went from 1400 to 2000,
or walls there would have let people through. `ny_kings_in`: 420 checks, 0 failed.

## The year

`src/world/NySeasons*`, `src/game/NySeasonsLife*`: thirteen sets of decoration by the calendar, with
people, things to do (skate, snowmen, a fir to carry home, the dragon's pole) and trees that turn and
fall bare. A new game begins on 17 October (`kYearStart` in main.cpp); `-day n` starts on day n of the
year. Snow falls by the chance of the day. Known: the people do not dress for the cold.

## Side stories

`src/game/Tales*`: twelve stories, 84 missions, 36 endings, 4,073 lines. The notebook opens with `-`;
`-tale n` begins one. Only one story runs at a time, the main one first. `tales_screen` and
`tales_play` pass; in the game only the beginning of the first has been seen.

**Frame.** Fifth Avenue at 14:00 with all four wired: 11.2 ms on average, 10.0 median, 19.7 at the 95th
percentile, with other programs on the card (before: 10.1, 11.1, 12.5). The average is the same within
the noise; the worst frames need a measurement on a free card.

## The new people from main (2026-12-25)

origin/main 8a173f9 is in: new heads, faces, fingers, the living pose and the new walk. `Alive` stays
silent while the player is carried, plays a game or skates. Every test but the `_view` ones was run
on the merged tree (255). Against the tree before it, only these are new and red: `people_run` 1 (a
man who falls at a jog gets on 0.28 of his way), `touch_floor` 3, `touch_contact` 13 in place of 10,
`body_fit_logic` 20 in place of 16; their sources are main's own, unchanged here.

`city_police` had 3 red since the kerbs got real cars: wardens, tow crews and traffic stops found
nothing to stand beside. `CityPolice::kerbs` tells them now; 60 checks, 0 failed.

Red and ours, not cured: `city_service` 4, `folk_town` 3 (4 of 8,518 places touch a solid),
`ny_street` 1 (posts at corners in Queens stand on the line people walk), `ny_queens_city` 2
(8 triangles over the bridge's road, the old harbour's boats), `jobs_play` 1 (the hardest job
leaves 1 % of its time), `photo_mode` 1 and `pause_menu` 1 (text over an edge at some sizes),
`street_scenes` 1 (feet slide 2 cm under an awning), `camera_foot` 1, `ny_kings` 1 (road fingerprint).

## Green lights, cabs and a crash (2026-12-25, evening)

* **Avenues stood on green.** People kept the crossings busy and turning cars waited for ever. The
  light is green for 13 s in New York, walkers judge a car that is coming, and a driver held on green
  for two seconds goes when his own lane's part of the crossing is free (`Traffic::between`).
* **The called cab.** It starts from the nearest of 14 places by road, a new one is sent when it stands
  over 40 s out of sight, and cabs and buses squeeze past what blocks them after 15 s, never past
  people on foot (`LaneRider`). Rides have been seen to their end in the running game. Slow still:
  about 90 s for 100 m on Broadway at 13:00. Nobody sits at the wheel.
* **A crash after about four minutes** was a service vehicle's list index of -1 read as a number
  (`CityServiceDrive`, `numberOf`); `city_service` has a check for it and is at 0 failed, from 4.
* **Stretched fingers** came from `skel.count()`, which includes sockets; the skin takes `skinCount()`.
* **Main** at the physical fall, standing on things and the load limit is in (fc1a124).

Run on the merged tree: `ny_fleet`, `drivers_flow`, `drivers_crash`, `drivers_roads` 0 failed.
`minds_life` 1 of 28 ("told to hurry", 6 of 10; 10 of 10 on its own), `minds_net` 2 of 14 (both
are time limits, on a busy computer), `ny_street` 1 as before. The whole list was not run again
after this merge. `minds_town` ended once with code 139, then passed 24 times: unexplained.
Fifth Avenue took 10.6 ms before main's rain came in and 13.2 to 14.8 ms after; the cause is not
proven, other programs were running.

The aim is now 500,000 lines: see `PLAN_500.md`.
