# Better parts for a car

First stage (2026-12-26): what a car is made of and how it drives. Nothing of it
is seen on the car yet.

## In the game

Sit in a car, let it stand, press **7** (it can be changed in the settings,
"Parts for the car"). Up and down choose a part, Enter takes the next step, Left
takes a step out, Esc leaves. A step that was bought stays bought for that car:
it is taken out and put back for nothing. The parts are in the save
(`parts <kind>  <fitted>  <bought>`).

A car taken at the kerb can be tuned too, but the parts go with it.

## The six parts

| Part | Its own indicator | What a step changes |
|---|---|---|
| Engine | power, hp | torque; a turbo wakes up sooner, the pedal answers faster |
| Gearbox | time of a gear change, s | shift time, losses, from step 2 a locking axle. One gear (electric): a shorter gear, which costs top speed |
| Brakes | stop from 100 km/h, m | how finely the ABS holds the wheel at its limit; ABS for a car without it |
| Tyres | grip in a corner, g (lorries: in a straight line) | friction, and how much of it is lost under load |
| Suspension | lean at half a g, degrees | springs, bars, dampers, quicker steering |
| Weight | kg | mass |

Three steps each. What a step gives depends on the car (`tunedSetup`): a turbo
gains up to 36 % torque, an engine that breathes by itself 20 %, a diesel 28 %, an
electric motor 24 %, and a car that is already mad gets about half of that. A
lorry's tyres have a lower ceiling than a car's.

More brake force does not shorten a stop: every car of the game can lock its
wheels already. That is why the brakes are steps of ABS.

The centre of mass is not touched: the bodies and cabins are built from it.

## Where things are

| File | What it does |
|---|---|
| `src/vehicle/CarTuning.*` | the parts, their prices, `tunedSetup`, and `carSheet`, which test-drives a setup |
| `Vehicle::retune` | puts other numbers into a car as it drives: gear, revs, heat and damage stay |
| `src/game/TuneMenu.*` | the page |
| `CarPlay::parts`, `fitParts` | the sets of every kind of car, and putting them in |

The numbers on the page are driven, not guessed: `carSheet` takes the car up to
its top speed, to a stop three times and round a corner, with the player's own
keys (`DriveInput`). About 40 ms, on a thread of its own.

Look at it: `-car -vehicle 0 -tune 1,0,2,0,3,0 -tunepage 1.5`.

## Tests

`tests/car_tuning.cpp`: all 32 cars, every step of every part (640 test drives).
A step must better its own indicator, must not spoil the others, must not make
the car spin; parts put in on the move keep speed, revs and gear. `-table` prints
what every car becomes. `tests/tune_menu.cpp`: buying, taking out, money, saving.

## Not done

- The look: wheels, ride height, spoilers, paint.
- A workshop to drive to. The page opens anywhere for now.
- The crash engine's cars (`-newcar`) and motorcycles have no parts yet.
- The sound does not change with the engine.
