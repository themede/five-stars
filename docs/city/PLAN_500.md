# New York to 500,000 lines

The user's goal of 2026-12-25 for this work: 500,000 lines over the shared branch, up from 300,000.
At fc1a124 it is about 266,000, so some 235,000 are to come: eight streams of about 30,000. First in
importance is the intelligence of the people and of the traffic (the user's order), then life in
places that stand empty.

Lines are a measure of volume. Only code that does something in the game counts: no generated
tables, no copies of one function, no padding, no comments for length. A stream that has run out of
things worth doing says so and stops short.

## Streams

| Stream | New files | Owns (may change freely) | What |
|---|---|---|---|
| minds | `src/game/Soul*` | `Minds*`, `Psyche*`, `Chatter*` | how people think: aims, ties, knowledge, talk, work, money |
| flow | `src/game/Flow*`, `src/world/Flow*` | `Traffic.*`, `Drivers*`, `LaneRider.*`, `CityFleet.*`, `CityService*`, `Roads.*` | how traffic thinks: lanes, lights, parking, deliveries, jams, cyclists, cab drivers |
| under | `src/world/NyUnder*`, `src/game/Under*` | `NySubway*`, `NyElevated*`, `TrainRide.*` | life below: riders, staff, lines to every borough, depots, tunnels |
| towers | `src/world/NyTower*`, `src/game/Tower*` | nothing | inside the towers: lobbies, lifts, offices, hotels, flats, plant, roofs, their people |
| sport | `src/world/NySport*`, `src/game/Sport*` | `CityGames*`, `NyPlay*` | stadium, arena, gyms, courts, games the player plays and watches |
| uptown | `src/world/Uptown*` | `Queens*`, `Kings*` and the streaming of `NewYorkRender.*` | the fourth borough in the north, and buffers by distance so that the card has room |
| trade | `src/world/NyTrade*`, `src/game/Trade*` | `Shops.*`, `ShopMenu.*`, `Jobs*`, `JobBoard*`, `PhoneApps*` | money: own a shop, a flat, a cab firm; prices, rent, staff, rivals, gangs who want a share |
| plots | `src/game/Plot*`, `src/world/NyPlot*` | `Tales*`, `Story*`, `CityPages.*`, `Journal.*` | stories with set pieces, news that report what happened, the city's memory of the player |

Not to be touched by any of them, other sessions work there: bodies, skeleton, muscles, skin, faces,
hands, gait, falls, climbing (`src/anim`, `src/body`), wardrobe, vehicle physics, motorcycles and
handling (`src/vehicle`), the textures of buildings and `assets`, rain and water, the renderer's core
and `src/gpu`.

## Rules of a stream

1. Prefer new files with the stream's prefix; under about 1,500 lines each. A file another stream owns
   is read, not changed: write what you need from it into your notes, `docs/city/<stream>.md`.
2. `src/main.cpp` and other files nobody owns: a few lines per hook, marked `// <stream>:`, in a
   commit of their own. The lead merges eight of these.
3. The contract for anything built is `docs/city/NY_PARTS.md`; the design is `NEW_YORK.md`. A New York
   analogue: real layout and architecture, invented names, signs and brands, nothing from any game
   set in New York. No downloads of maps or assets.
4. Every module has a test, `tests/<name>.cpp`, written to find what is wrong. Traffic and crowds are
   chaotic: compare dozens of seeds with the state before.
5. Look at it in the running game, and look at the pictures. A green test is not a picture.
6. Frame: Fifth Avenue at 14:00 takes about 11 ms. A stream may add 0.3 ms of processor time at the
   most, and what is far away or out of sight costs next to nothing. The game holds 4.6 GB of the
   card: uptown brings that down, the others add no more than 100 MB each.
7. Any list index that comes from a number kept from an earlier frame is checked against the list.
   A crash that took a week to appear came from one that was not.
8. Commits in working steps, one subject line, no body and no trailers. Local only: nobody pushes.
9. The computer: the rules in `C:/projects/person/CLAUDE.md` hold (first command `cap.ps1`, look
   before something heavy, one game at a time). Test with `tools/city/test.sh`, which needs no build
   of the game; build the whole game (`tools/city/build.bat`) when there is something to see.
   Disk is short: one build folder, removed at the end.

## Tools

    bash tools/city/test.sh <test> [changed sources]     a test against the library of the last build
    cmd //c "tools\\city\\build.bat"                     the game, into build_city
    bash tools/city/lib.sh                               a library of your own, after a build
    bash tools/city/shot.sh <name> <flags>               run it and get PNGs; crash.txt names a crash

## Rounds

Each stream goes round four times: design and the core with its test (about 8,000 lines), wired into
the game and looked at, then breadth, then a last round of looking for what is thin or wrong. After
each round it commits and writes what is done, measured and missing into `docs/city/<stream>.md`.

## Joining

The lead session merges the eight branches into `claude/ny-merge` one at a time in the order minds,
flow, uptown, under, towers, sport, trade, plots, builds, compares the red tests with the list in
`NEW_YORK.md`, and looks at the three districts after each.
