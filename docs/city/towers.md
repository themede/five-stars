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
