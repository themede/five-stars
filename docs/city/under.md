# The subway as a part of the city (stream `under`)

Everything below the pavement: `src/world/NySubway*`, `src/world/NyUnder*`, `src/game/Under*`,
`src/game/TrainRide.h`. Hooks in shared files are marked `// under:`.

## Round 1: five lines and thirty stations

- The network is a table (`NySubwayPlan.cpp`, `network()`, `services()`): stations 0..7 and trains 0..6
  are the old ones, number for number. New: four tracks under Eighth Avenue (K local, W express),
  the deep T from Eighth Avenue to Kings, the deep Y from Eighth Avenue to Queens; 27 trains.
- Every deep station has its own roof, wall and mural (`NyUnderDeep.cpp`), a stair and two moving
  stairs whose steps move (`NyUnderWorks.cpp`). CROSSTOWN under Eighth Avenue was never opened.
- `NyUnderRender` takes everything below -0.62 m out of the city's meshes and puts on the card only
  what is near; above ground and away from a stair it draws and uploads nothing.
- `NyUnderWays` finds the ways through a station from its solids: nobody draws paths by hand.
- `UnderGame` lights the cars from inside and keeps the light below the same day and night.

Tests: `ny_under` (all ways, trains against walls and each other, arrivals, holds, moving stairs),
`ny_subway` (the old one; it now looks at every stair in the street, and its budgets were raised:
100,000 triangles and 600 solids round one place, because three stations lie one over the other
under 20th Street).

Pictures: `-undertour n` moves the player to another view of the subway every n frames, `-underfrom k`
starts with the k-th.

## Round 2: the people

- `UnderRiders` keeps at most 104 riders round the player: they come down the open stairs, pay or
  jump the turnstile, wait where a door will open, let others off, take the seat they like best or a
  strap, get off at their own stop, change where two stations are one, and go up again. How many
  there are is `crowd(hour, weekend)`: two tides on a weekday, none on a Sunday, almost nobody at four.
- `UnderStaff.cpp`: cleaner, two policemen who stop those they saw jump, busker, preacher, platform
  man, conductor, dancers, seller, beggar, a lost child and the parent on another floor.
- The player walks through the car, sits down (F) and gets up, pays a dollar at the turnstile or runs
  over it ($20 if the police stand there), gives a dollar to the music, takes the child by the hand.
- Ways are built on another thread when one comes near a station; the street has none of this.

## Round 3: trouble

- `UnderTrouble`: signals, a sick passenger, doors, a dog, a work train, no current (the cars go dark
  but for one battery lamp), water. A delay is a pause in the clock of one service, so trains, boards,
  riders and routes agree about it. Rain fills the low stations' trackbeds and makes delays likelier.
- By the day's number: one street stair of a station shut behind a trestle (never its only one), a
  moving stair that stands; the W express does not run at night and at the weekend.
- `NyUnderBoards`: what comes next, from the same timetable. LATE when nobody knows.
- The loudspeakers say what is true and lose part of it; how much depends on the station and the
  conductor.

## Round 4: behind, danger, the way

- The Foundry shed (`NyUnderBehind.cpp`): down the steps at the northern end of FOUNDRY's eastern
  platform, along the tunnel, through the opening on the right. Two cars, a pit one can walk under
  one of them, a bench, somebody welding.
- The signal room in the hall of TERMINAL, west wall, beyond the turnstiles: every lamp on its board
  is a train where it really is.
- A moving train and the third rail hurt; the driver sounds his horn. Moving stairs carry the player.
- `UnderMap`: with a mark on the map, a line at the top of the screen at a stair, on a platform and in
  the car says which train, which way and where to get off. Every station is on the map.
- Rats on the platforms of Eighth Avenue too.

## Falling below the street

A body that falls, and the hands and knees that get it up again, used to take the street for the
floor: a player knocked down on the tracks got up on the roadway above. `main.cpp` now gives the
player's fall and rise the floor he is really on when he is below -2 m (`// under:` at `heroRiseWorld`
and `bodyWorld.setGround`). Seen: the third rail throws him on the sleepers, the train ends it, he wakes at
the hospital with "The third rail".

## Looking at it

- `-shotfast` leaves pictures out, and with them the steps of the people: riders seem to stand still
  while the train goes on. To see them walk, film without it.
- `-bench n` writes what the subway takes of a frame (`under_ms` the middle, `under_least_ms` the
  best twentieth) and what it has on the card (`under_mib`).

- Rain, wet floors and splashes stop at the street: below it the street counts as a roof.
- A rider's camera keeps inside his car (`TrainRide::walls`). On a platform it does not know the trains:
  standing at the edge with the view over the track, a passing train goes through the eye.

## Measured

2026-12-25, RTX 5070, 1440 x 810, optimised build, half past eight in the morning, other sessions
building and playing on the same computer. The middle frame, the best twentieth in brackets.

| where | people | processor, ms | on the card |
|---|---|---|---|
| in a train | 97 | 0.275 (0.230) | 6.2 MB |
| on a platform | 107 | 0.281 (0.265) | 8.2 MB |
| in the street, no stair near | 0 | 0.006 | 0 |

- Trains, doors, boards and moving stairs are not in the table: 0.05 to 0.06 ms below (`under_trouble`, best of
  ten), 0.0001 ms in the street. **Together it is about 0.33 ms, a little over the 0.3 ms allowed**, at rush hour
  on a busy computer; not measured on a quiet one. Before the place of a train was kept for the
  frame the moving things alone took 0.2 ms.
- Not measured: time on the card, main memory.
- Tests: `ny_subway`, `ny_under`, `under_riders`, `under_trouble` have no failures.
- Once in this round the game fell while loading (0xC0000005 in `nyharbour::otherBank`, a vector that grows,
  called from `buildNyHarbour`, before anything of the subway runs). The same program then loaded four times out of four. Cause not found.

## Missing

- Lifts. The moving stairs move, there is no lift anywhere.
- The people of the street do not go below: riders come from the head of a stair and end there
  (see "needs"). The lines are not drawn on the big map; the stations are marked on it and the way is told in words.
- The new stations share one plan of hall and platform; roof, wall, mural and colours differ, the
  shape does not. No station has a mezzanine, shops or a passage to a cellar of its own.
- One preacher, one busker and one lost child at a time; nobody talks to anybody but the player.
- No work train to be seen though the loudspeaker names one; a stalled train stands, nobody walks out
  along the tunnel.
- About 30,000 lines were planned; this is what was worth building, not a third of it. Next that would be worth
  it: the hand-over with `Minds*`, lifts, a hall of its own for the four big stations.

## Needs from others

- `minds`: a state "below until T, comes up at stair k" for a Mind, so that `UnderRiders` can take one
  over at `nysub::allStairs()[i].mouth` and give it back after `underRoute(from, to).seconds`.
- whoever owns the big map: lines between the stations (`nysub::services()`, `stationAt(i)`).
- `uptown`: if the pavements of Meridian Avenue, Ivy Street or 33rd Street change, run `ny_subway`:
  the street stairs must stay clear of the line people walk.
