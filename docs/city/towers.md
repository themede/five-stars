# The towers of Manhattan (stream `towers`)

Twelve towers can be walked into from the street and from the lifts to the roof. Files:
`src/world/NyTower*` (what stands there), `src/game/Tower*` (what goes on), hooks in
`src/main.cpp`, `NewYork.cpp` and `NyParts.cpp` marked `// towers:`.

| | Tower | Kind | Street | Files |
|---|---|---|---|---|
| 0 | Harbinger Building | pre-war offices | Fifth Avenue | `NyTowerOffices` |
| 1 | Corliss Tower | glass, trading floors, a bank | Madison Avenue | `NyTowerTrading`, `Bank` |
| 2 | The Aldergate | grand hotel | Fifth Avenue | `NyTowerHotel`, `HotelBelow`, `HotelRooms` |
| 3 | Hotel Tarrant | cheap hotel | side street | `NyTowerCheap` |
| 4 | The Ledgerman | newspaper | Madison Avenue | `NyTowerPaper`, `Press` |
| 5 | Quarrier House | law firm | Eighth Avenue | `NyTowerLaw`, `LawLets` |
| 6 | Beacon Studios | broadcasting, records | Madison Avenue | `NyTowerStudio`, `Records` |
| 7 | St Brannoc's | hospital wing | Third Avenue | `NyTowerWard`, `Clinic` |
| 8 | The Belvoir | grand flats, penthouse | side street | `NyTowerBelvoir`, `BelvoirRooms`, `BelvoirHouse` |
| 9 | Orchard Court | plain flats | side street | `NyTowerOrchard` |
| 10 | Needle Trades Hall | garment lofts | side street | `NyTowerLofts`, `Needle` |
| 11 | One Larch Place | still being built | Third Avenue | `NyTowerSite`, `SiteWork` |

What several of them share: `NyTowerKit` (walls, doors, places, things to do), `Core`, `Ring` (corridors and
bays), `Rooms` (offices, washrooms, meeting rooms), `Roof`, `Moving` (lifts, cradle), `Flat` and `Homes` (flats
divided and furnished so that every door and seat stays reachable), `Den.h` and `Wing.h` (a room seen
from its door). A new kind of house is one `KindRule`: which storey is what, the ground floor, a storey.

## How hundreds of storeys are had without keeping them

- `NyTowerLot` finds the twelve among the city's own blocks and takes their real measures: bodies,
  setbacks, storey height, rows of windows. Nothing about the outside changes but the ground floor.
- `buildTowerStorey(tower, n)` makes storey `n` by rule out of the core (six lifts, two stairs, shafts,
  washrooms), the ring of corridors and the rooms between them and the windows, which are where the
  front has them. The same number gives the same storey every time. It returns meshes, solids, rooms with
  a zone, doors, lamps, sprinklers, places for people (`TowerSpot`) and things to do (`TowerDo`).
- `TowerStore` makes them on a thread of its own as the player comes near and forgets them six seconds
  after nobody wants them. Kept: the storey one is on, one above, one below, two each way on the stairs.
- `TowerRender` sends only the storey one is on to the card; over and under it the stair wells, and
  only from the stairs; 45,000 triangles a frame at most. A lift's doors wait for the storey behind them.
- Windows are one-way glass onto the city that is there anyway. Outside, the front is the city's own.

## What goes on

- **Lifts** (`TowerLifts`): six cars, called from landings and from inside, stops in the order of travel, doors
  that wait for whoever stands in them; people use the same cars. The player rides standing on the car's floor.
- **People** (`TowerFolk`): each desk, bed and post is somebody's with hours of their own. They arrive by the
  door, the lift or the stairs, work, fetch coffee, meet, eat, go home; cleaners and guards at night. Only
  storeys that are there have people. They talk (`TowerTalk`): to one another by the kind of house, and
  to the player: where a room really is, who sits on which floor, a figure of the safe.
- **Who may be where** (`TowerAccess`): zones Public, Visitors, Staff, Private, Shut. A pass from the
  desk is for one storey and one day; a badge comes with a day's work; keys for hotel rooms; whoever is seen
  where he should not be is asked (F: show the pass, lie, be lost, be rude), then a guard comes and walks him
  out; from one who runs from the guard it goes to the police. Being shown out lasts the day.
- **Things to do** (`TowerDoings`, `TowerPuzzles`): desks, machines, counters, shares with a tape that is
  ahead of the price, letters to be sorted by the real board downstairs, a safe, a front page out of what
  really happens in the city today, a case with one false witness, orders over the hot plates, room service that is
  brought, telescope, window cleaners' cradle, rivets, seams, presses, piano, beds, treatment, main switch.
  What a thing answers is looked up by its words on the screen: `TowerReading` has what can be read,
  `TowerDeeds` what comes of an act (time, money, health, well or badly done). A thing without a line there gets
  the general answer of its sort, so a new room works at once and can be given its own words later.
- **Bad days** (`TowerAlarm`): fire (grows, spreads, sprinklers, extinguisher, firemen, smoke that hurts), the
  bell that empties the house, a power cut with one lamp in four on a battery, a lift that sticks (bell, doors, weight, or wait).
  By themselves about once in an hour inside; by the player's own hand any time.

## To look at it

    -newyork -tower which,storey[,room] -afoot         begins inside
    -newyork -tower 0,0 -afoot -towertour tour.txt     a picture of each line, then ends; tour.log has numbers

A line of a tour: `name tower storey room hour seconds turn [fire|cut|stuck|bell|press|ride|panel|hoist]`; the room is a number, -1, or
a name with `_` for spaces; storey -1 looks for the first that has that room.
`ride` puts the player into a moving lift, `panel` opens its board, `hoist` climbs into the cradle or the site's hoist.

## Tests

    bash tools/city/lib.sh                      once after a build of the game
    bash tools/city/test.sh ny_tower            then build_test/ny_tower/ny_tower.exe <tower> [storey]

| Test | Asks |
|---|---|
| `ny_tower` | every storey made twice the same; a body walks from the lifts into every room, to every seat and every thing to do, up both stairs; triangles, solids, time |
| `tower_folk <tower>` | a day of eleven storeys: nobody stands for ever, sits on another's lap, walks through things; a fire bell empties the floor in 85 s |
| `tower_lifts [tower]` | sixty trips with others in the cars; a way for the people to each of their places |
| `tower_doings <tower>` | every act begun and ended, every paper has words, letters with one right hole, a stranger is asked and shown out, the bad days end |

All four are green for all twelve towers: 323 storeys, 9,600 rooms, 28,500 places for people, 10,100 things to do.

The older tests that see the same city, on this branch: `ny_pool`, `ny_tops`, `ny_civic`, `ny_homes`, `ny_halls_a`,
`ny_halls_b`, `ny_roofs`, `ny_venue`, `ny_roads`, `ny_drive`, `city_service` have nothing wrong (without a folder `build_ny`
some report the pictures they cannot write). Red before the towers and still: `ny_street` 1, `folk_town` 3 (a
fourth, the slowest hundredth of a frame, on a full machine), `street_scenes` 1, `folk_streets` 1 (5.5 % caught
on a crossing by the green where 5 % are allowed; the city without the towers gives 5.7 %).

## Measured

2026-12-25, RTX 5070, 1440x810, while two or three other games ran on the same card.

| What | Number | Limit |
|---|---|---|
| card memory of the towers, inside | 2 to 77 MB by the storey | 100 MB |
| processor, the towers' own update, trading floor, 11:00 | 0.14 to 0.16 ms a frame | |
| processor, giving the towers to the card | 0.011 to 0.016 ms a frame | |
| card time of the towers | **not measured** | 0.3 ms |
| heaviest storey | 244,727 triangles, 597 solids | |
| building a storey, on a worker thread | mean 6 to 131 ms by the tower, slowest 1.5 s, on a full machine | |

The card time is open. Two attempts: with other games on the card a frame took 420 ms (three games want more memory than it has), and a share
of 0.3 ms cannot be seen in that; the second was stopped when other games came back. To measure it: an empty card, `PM_FULL_LOAD=1`, `PM_GFX_PROFILE=1`, the towers drawn
once and five times, a quarter of the difference. Outside, storey 0 of near towers is still drawn (lit lobbies seen
from the street), so "nothing outside" is not strictly met either; its cost is not measured.

## What came out of looking

- People did not leave at a fire bell: whoever waited for their turn to go was sent for a coffee first.
- In flats two people sat in one chair: somebody had borrowed it, and its owner came home.
- The middle of a row of seats had no way out, so half an audience never came.
- Inside a lift the view trailed behind the car and smeared; it looks out of a corner of the car now.
- At night a lobby was black from the pavement, and a man before a lamp was cut out of black paper.
- Iron indoors had rust on it. Only the building site keeps it.
- "Various firms" stood on twenty buttons of one lift. Each names the firm behind the first door now.

## Missing

- Some large rooms are thin: the hotel's gymnasium, sauna and laundry, the middle of the scenery dock, the
  floor of the news studio, the offices of the vice consuls.
- The goods entrance of the lofts has no roller door, and its goods lift is one of the six in the core.
- Lit windows of the front are the city's own and do not know who is at work behind them.
- Nobody but the player rides the cradle, and the two window cleaners never come down to the street.
- The dress of the people is the crowd's: some guests of a party have come with a rucksack.
