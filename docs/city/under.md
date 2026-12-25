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
