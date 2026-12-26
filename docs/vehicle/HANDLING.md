# How the cars drive now

Measured 2026-12-25 on `claude/car-ride-72d5a7` by `tests/veh_handling.cpp`, after part A of
[PLAN.md](PLAN.md). Everything is done with the player's keys, on flat dry ground, at 60 frames a
second. Print it again with `node tools/phys/suite.js --wx veh_handling` (one quarter of the cars:
`veh_handling.exe 0 8`); the tables are in `build_phys/log/veh_handling.txt`. The same tables from
before are in the second half of this page.

* First table: W held from rest; S held from 100 km/h; Space and D at 60; the fastest slalom.
* Second table: D held at 80 km/h; a tap of D; the gas let go in the corner.
* Third table: a tap of 0.15 s at 100 km/h; the brake, and all the gas, in a corner; a slide held for
  five seconds by A, D and W; the parking brake and then right, left, right on full gas.
* `-`: the car does not reach the speed the run starts from.

| car | top after 40 s, km/h | 0-100, s | nose up, deg | 100-0, m | nose down, deg | off the line, m | handbrake turn, deg | km/h left | slalom, km/h |
|---|---|---|---|---|---|---|---|---|---|
| hatch | 180 | 10.8 | 1.4 | 43.4 | 3.0 | 0.00 | 58 | 39 | 40 |
| hot_hatch | 222 | 7.6 | 0.9 | 42.6 | 1.7 | 0.00 | 56 | 40 | 45 |
| sports | 265 | 5.9 | 0.6 | 38.0 | 1.1 | 0.00 | 75 | 35 | 45 |
| muscle | 246 | 7.2 | 1.6 | 42.8 | 3.3 | 0.00 | 68 | 41 | 40 |
| rally | 217 | 6.6 | 0.9 | 41.2 | 1.6 | 0.00 | 68 | 37 | 45 |
| van | 182 | 9.4 | 1.4 | 47.3 | 3.1 | 0.00 | 41 | 44 | 30 |
| ev | 197 | 9.1 | 0.4 | 41.1 | 1.2 | 0.00 | 77 | 31 | 40 |
| sedan | 169 | 11.5 | 0.8 | 42.2 | 2.1 | 0.00 | 64 | 38 | 40 |
| wagon | 212 | 8.4 | 0.9 | 42.1 | 2.0 | 0.00 | 65 | 39 | 40 |
| suv_diesel | 192 | 8.3 | 2.1 | 42.4 | 2.6 | 0.00 | 55 | 43 | 40 |
| delivery_truck | 133 | 16.6 | 0.9 | 43.4 | 2.0 | 0.00 | 44 | 44 | 35 |
| commuter_bus | 123 | 22.2 | 1.8 | 46.0 | 3.2 | 0.00 | 32 | 47 | 30 |
| vortice | 279 | 5.5 | 0.7 | 37.9 | 1.2 | 0.00 | 84 | 35 | 40 |
| arco | 296 | 4.8 | 0.7 | 38.4 | 1.1 | 0.00 | 86 | 33 | 40 |
| cuneo | 246 | 7.0 | 0.7 | 37.3 | 1.3 | 0.00 | 88 | 31 | 40 |
| saetta | 262 | 5.6 | 0.8 | 38.5 | 1.2 | 0.00 | 86 | 33 | 40 |
| tempesta | 276 | 5.5 | 0.7 | 38.6 | 1.1 | 0.00 | 86 | 34 | 40 |
| riviera | 243 | 7.2 | 0.6 | 37.0 | 1.2 | 0.00 | 88 | 32 | 45 |
| fiamma | 297 | 5.1 | 0.7 | 37.5 | 1.2 | 0.00 | 87 | 31 | 35 |
| meridian | 303 | 5.0 | 0.7 | 37.6 | 1.2 | 0.00 | 87 | 32 | 40 |
| monarque | 299 | 5.5 | 0.7 | 38.2 | 1.1 | 0.00 | 85 | 36 | 45 |
| luft75 | 243 | 6.8 | 0.9 | 37.3 | 1.9 | 0.00 | 88 | 30 | 40 |
| falke | 263 | 6.2 | 0.7 | 37.2 | 1.2 | 0.00 | 82 | 36 | 40 |
| stallion | 264 | 6.9 | 1.8 | 43.8 | 3.4 | 0.00 | 68 | 41 | 35 |
| comet | 240 | 7.0 | 1.8 | 42.9 | 3.3 | 0.00 | 68 | 40 | 35 |
| kairo | 232 | 8.0 | 0.6 | 37.4 | 1.4 | 0.00 | 82 | 34 | 45 |
| shiden | 249 | 7.1 | 0.7 | 38.2 | 1.4 | 0.00 | 81 | 35 | 45 |
| sora | 233 | 7.8 | 0.6 | 37.2 | 1.3 | 0.00 | 88 | 31 | 40 |
| regent | 240 | 6.7 | 0.8 | 42.0 | 1.6 | 0.00 | 60 | 44 | 40 |
| flux | 207 | 8.5 | 0.5 | 42.0 | 1.5 | 0.00 | 71 | 33 | 40 |
| vector | 192 | 11.0 | 0.3 | 41.5 | 1.1 | 0.00 | 54 | 40 | 45 |
| summit | 186 | 8.0 | 2.1 | 43.1 | 2.6 | 0.00 | 60 | 40 | 40 |

| car | turns, deg/s | half of it after, s | overshoot, % | sideways, g | leans, deg | slides, deg | tap: turned, deg | tap: deg/s | gas off: turns more, deg/s | gas off: slides, deg |
|---|---|---|---|---|---|---|---|---|---|---|
| hatch | 21.5 | 0.10 | 56 | 0.84 | 4.9 | 3.8 | 5.5 | 23.4 | 2.6 | 3.0 |
| hot_hatch | 21.8 | 0.10 | 56 | 0.86 | 2.1 | 3.9 | 5.4 | 23.2 | 6.3 | 3.7 |
| sports | 25.3 | 0.10 | 65 | 1.00 | 1.3 | 9.6 | 7.1 | 28.4 | 10.0 | 10.1 |
| muscle | 17.8 | 0.12 | 125 | 0.71 | 5.2 | 12.0 | 5.1 | 20.5 | 10.1 | 13.1 |
| rally | 25.0 | 0.12 | 62 | 0.99 | 2.0 | 8.6 | 4.5 | 22.1 | 7.5 | 8.4 |
| van | 19.0 | 0.15 | 35 | 0.64 | 6.0 | 2.8 | 3.6 | 15.1 | 5.8 | 1.4 |
| ev | 23.1 | 0.12 | 54 | 0.91 | 1.9 | 7.9 | 6.1 | 25.4 | 19.4 | 10.1 |
| sedan | 22.0 | 0.12 | 51 | 0.86 | 3.2 | 4.5 | 5.4 | 22.4 | 9.4 | 4.9 |
| wagon | 24.1 | 0.12 | 49 | 0.94 | 3.0 | 6.0 | 5.4 | 22.1 | 13.7 | 6.2 |
| suv_diesel | 22.6 | 0.12 | 42 | 0.74 | 3.5 | 4.2 | 4.9 | 20.4 | 7.4 | 2.0 |
| delivery_truck | 21.0 | 0.13 | 22 | 0.59 | 3.2 | 3.4 | 3.3 | 14.0 | 8.6 | 1.6 |
| commuter_bus | 18.5 | 0.15 | 7 | 0.53 | 5.2 | 2.4 | 3.0 | 10.6 | 4.9 | 1.7 |
| vortice | 28.5 | 0.12 | 56 | 1.13 | 1.3 | 9.6 | 7.5 | 28.0 | 5.3 | 9.8 |
| arco | 28.1 | 0.12 | 59 | 1.12 | 1.2 | 11.6 | 7.4 | 27.8 | 6.6 | 10.2 |
| cuneo | 27.9 | 0.10 | 67 | 1.11 | 1.3 | 10.0 | 8.4 | 31.4 | 5.6 | 9.3 |
| saetta | 27.7 | 0.12 | 65 | 1.10 | 1.4 | 9.0 | 7.8 | 30.1 | 4.8 | 9.3 |
| tempesta | 29.5 | 0.12 | 53 | 1.17 | 1.4 | 9.9 | 7.6 | 29.3 | 10.1 | 9.6 |
| riviera | 27.9 | 0.12 | 59 | 1.11 | 1.3 | 9.5 | 7.8 | 29.5 | 5.8 | 9.0 |
| fiamma | 29.8 | 0.12 | 55 | 1.18 | 1.3 | 13.6 | 8.1 | 28.4 | 22.6 | 13.8 |
| meridian | 29.9 | 0.12 | 52 | 1.19 | 1.3 | 13.7 | 7.9 | 28.7 | 18.5 | 12.9 |
| monarque | 26.8 | 0.12 | 68 | 1.07 | 1.4 | 10.0 | 7.4 | 29.3 | 10.4 | 9.2 |
| luft75 | 27.1 | 0.12 | 72 | 1.06 | 1.5 | 9.8 | 8.8 | 28.6 | 6.9 | 8.9 |
| falke | 27.7 | 0.12 | 58 | 1.10 | 1.4 | 10.3 | 7.2 | 28.1 | 11.3 | 10.4 |
| stallion | 15.3 | 0.10 | 124 | 0.61 | 5.3 | 12.0 | 5.3 | 20.1 | 9.1 | 13.0 |
| comet | 17.7 | 0.12 | 99 | 0.70 | 5.4 | 12.1 | 5.5 | 20.5 | 10.4 | 13.3 |
| kairo | 25.5 | 0.10 | 69 | 1.01 | 1.5 | 8.5 | 7.1 | 28.1 | 9.9 | 8.0 |
| shiden | 29.8 | 0.12 | 42 | 1.15 | 1.6 | 8.6 | 6.8 | 26.9 | 8.8 | 8.3 |
| sora | 27.3 | 0.12 | 66 | 1.09 | 1.5 | 9.5 | 7.8 | 29.8 | 5.4 | 9.0 |
| regent | 23.4 | 0.12 | 47 | 0.93 | 3.3 | 9.5 | 4.9 | 20.7 | 8.9 | 10.1 |
| flux | 22.0 | 0.12 | 52 | 0.87 | 2.3 | 7.4 | 5.8 | 23.3 | 17.2 | 9.5 |
| vector | 21.8 | 0.12 | 31 | 0.82 | 2.4 | 3.6 | 3.9 | 19.7 | 8.2 | 3.4 |
| summit | 21.8 | 0.10 | 49 | 0.77 | 3.6 | 3.9 | 5.2 | 21.9 | 6.5 | 2.3 |

| car | tap at 100: turned, deg | tap at 100: slides, deg | brake in a corner: turns more, deg/s | slides, deg | gas in a corner: slides, deg | slide by the keys, s | from, deg | to, deg | thrown right-left-right: slides, deg |
|---|---|---|---|---|---|---|---|---|---|
| hatch | 2.8 | 0.9 | 1.4 | 2.0 | 1.2 | 0.0 | 90 | 0 | 3 |
| hot_hatch | 2.8 | 0.9 | 2.5 | 2.7 | 1.7 | 0.0 | 90 | 0 | 5 |
| sports | 3.2 | 1.0 | 0.0 | 14.6 | 12.0 | 5.0 | 17 | 21 | 36 |
| muscle | 2.6 | 0.8 | 0.0 | 7.6 | 12.6 | 5.0 | 20 | 21 | 32 |
| rally | 2.6 | 0.7 | 0.0 | 12.9 | 14.2 | 0.0 | 90 | 0 | 9 |
| van | 2.0 | 0.7 | 6.9 | 1.8 | 2.3 | 0.0 | 90 | 0 | 2 |
| ev | 3.0 | 0.9 | 0.0 | 12.5 | 1.9 | 0.0 | 90 | 0 | 15 |
| sedan | 2.9 | 0.9 | 0.0 | 5.0 | 1.4 | 0.0 | 90 | 0 | 5 |
| wagon | 2.8 | 0.9 | 0.0 | 5.5 | 1.5 | 0.0 | 90 | 0 | 5 |
| suv_diesel | 2.8 | 0.9 | 6.6 | 3.0 | 1.3 | 0.0 | 90 | 0 | 5 |
| delivery_truck | 1.9 | 0.6 | 2.8 | 2.8 | 1.7 | 0.0 | 90 | 0 | 3 |
| commuter_bus | 1.8 | 0.6 | 3.0 | 1.8 | 3.2 | 0.0 | 90 | 0 | 2 |
| vortice | 3.7 | 1.1 | 0.0 | 11.5 | 13.2 | 5.0 | 12 | 20 | 34 |
| arco | 3.8 | 1.1 | 0.0 | 14.0 | 13.8 | 5.0 | 12 | 20 | 82 |
| cuneo | 4.1 | 1.3 | 0.0 | 13.0 | 12.6 | 5.0 | 18 | 22 | 32 |
| saetta | 4.0 | 1.2 | 0.0 | 10.2 | 11.3 | 5.0 | 16 | 21 | 28 |
| tempesta | 3.6 | 1.1 | 0.0 | 10.2 | 10.8 | 5.0 | 18 | 21 | 32 |
| riviera | 3.7 | 1.1 | 0.0 | 13.0 | 9.5 | 5.0 | 20 | 22 | 26 |
| fiamma | 4.1 | 1.1 | 0.0 | 14.1 | 17.4 | 5.0 | 21 | 31 | 81 |
| meridian | 4.0 | 1.1 | 0.0 | 13.1 | 16.1 | 5.0 | 22 | 29 | 70 |
| monarque | 3.7 | 1.1 | 0.0 | 10.6 | 12.2 | 1.8 | 8 | 19 | 28 |
| luft75 | 4.7 | 1.3 | 0.0 | 11.4 | 9.5 | 5.0 | 10 | 19 | 19 |
| falke | 3.6 | 1.1 | 0.0 | 11.2 | 12.5 | 5.0 | 20 | 22 | 37 |
| stallion | 2.7 | 0.8 | 0.0 | 10.8 | 12.6 | 5.0 | 20 | 21 | 31 |
| comet | 2.7 | 0.8 | 0.0 | 10.7 | 13.4 | 5.0 | 20 | 22 | 33 |
| kairo | 3.6 | 1.1 | 0.0 | 10.8 | 7.9 | 5.0 | 17 | 22 | 33 |
| shiden | 3.7 | 1.1 | 0.0 | 11.0 | 9.9 | 5.0 | 20 | 22 | 24 |
| sora | 3.8 | 1.2 | 0.0 | 12.1 | 11.8 | 5.0 | 17 | 22 | 22 |
| regent | 2.4 | 0.7 | 0.3 | 7.4 | 8.8 | 5.0 | 20 | 22 | 29 |
| flux | 3.0 | 0.9 | 0.0 | 10.7 | 2.6 | 0.0 | 90 | 0 | 11 |
| vector | 2.1 | 0.6 | 0.0 | 2.9 | 1.9 | 0.0 | 90 | 0 | 3 |
| summit | 2.9 | 1.0 | 6.2 | 1.8 | 1.1 | 0.0 | 90 | 0 | 3 |

## Why cars spun, and the bus fell over

* **The keys asked for twice what the front tyres can use.** D at 80 km/h put the wheels at 20 degrees; a
  tyre here gives its most at 10. The car was past its grip before it had begun to turn, and a
  rear axle that also carried full throttle let go first.
* **The aids did not see it.** The stability aid compared yaw rates only, so a tail that swings out slowly
  was no fault; the traction aid waited for 20% of wheel spin. The muscle cars have neither.
* **The bus tips at 0.77 g and its tyres hold 0.94.** It had to be asked for less.
* **The delivery truck at 30 and 60 fps** was the same thing: wheels far past grip, the car in a slow
  swing, and the last second of the run falling on another part of it. The run-up also ended in another
  gear. It is not an error of the integration.

## What was changed

* **Keys are hands and feet** (`src/game/DriveInput.h`). The wheel goes to the angle the corner and
  the tyres have a use for at this speed, and takes time over it; less for one that would tip. The gas
  comes in over 0.22 s, the brake over 0.14 s. Sticks and triggers go straight through.
* **The wheel returns by itself** (`Chassis`, `selfAlign`): the road's pull on the front tyres turns the
  rim, back to the middle or into a slide. `CarInput::hands` is how hard somebody holds it.
* **The slide aid**, `DriveTuning::counterSteer`, "Помогать рулём в заносе" in the settings,
  `steerhelp` in controls.txt. It takes lock off as the tail comes out, catches a tail that runs away
  when the keys are let go, and past 29 degrees eases the W key. It works through the wheel and
  the pedal only: no force on the car.
* **The stability aid** sees the tail, does not lock the wheel it brakes, and holds a car that is about
  to tip. After the parking brake it stands back until the tail is in again.
* **The camera** (`src/game/DriveCamera`): the car runs ahead on the gas and comes back on the brake, the view
  turns into the corner and in a slide looks where the car goes, a kerb knocks it, speed and a rough road
  make it tremble. The driver's head does the same in the cockpit. The picture only.
* **A gamepad**: left stick, triggers, right stick to look, Y for the door, and rumble (a switch beside
  the aid's). Not tried with a real pad in the hands.

## Characters

* **Hatch, forgiving:** leans 4.9 degrees where it leant 3.2, slides under 4 by the wheel and the pedals.
* **Muscle car, wags its tail:** 12 degrees on gas alone, 3.3 degrees of dive, lets the tail go to 10 before
  the aid stirs.
* **Rally car, turns on the brakes:** the brake in a corner brings the tail out 13 degrees (4 before);
  brakes are split 50 : 50, they were 58 : 42.
* **Van, heavy:** leans 6 degrees, takes half as long again to begin turning, slalom at 30.

## What moved, and why

* **0-100** is as it was, the van 9.4 s for 9.2 (longer, softer springs, and the nose lifts). **100-0** is up to
  3% longer, falke 3.05% (37.2 m for 36.1): the foot takes 0.14 s to go down.
* **The slalom by keys is slower** for many, the van and the bus most (30 for 40 and 45): hands take
  time. Quicker hands did not bring it back; before, some of these were won by a car half sideways.
* **Frame rate**: 30 and 144 against 60 within 2% of the degrees turned, 15 within 7%, all 32 cars. The test
  compares the whole three seconds now from one common run-up; the old line, the rate of the last second,
  is still printed under it (up to 8% there at 144, 24% at 15: a car at its limit swings slowly, and it is another part of the swing).
* `vehicle_chassis`, "30 fps vs 240, metres apart", 2.4 for 1.0 (limit 4): the gear changes of that
  test fall on other frames. On light gas without them it is under half a metre.
* `veh_running` keeps new reference numbers for the four re-sprung cars; none moved by a whole per cent
  (hatch 10.87 s and 42.40 m, muscle 7.17 and 42.85, rally 6.57 and 40.89, van 9.33 and 47.01).
* `phys_hybrid` moves with the hatch it drives: 4.6 degrees of roll for 3.1, 0.82 g for 0.86.

## What is left

* Arco, fiamma and meridian still go to 70-80 degrees when thrown right-left-right on full gas after the
  parking brake, and at 30 fps some go right round. They come back at 60 and 144.
* Monarque has four driven wheels and pulls itself straight after two seconds of slide.
* `-carat`, `-keys w1,wd0.5`, `-chase` film a drive the same way every time.

## Better parts

All the numbers here are of cars as they leave the factory. What parts change: [TUNING.md](TUNING.md).

## Other red tests on this branch

* `vehicle_entry` had 16 red lines until 2026-12-26; all green since, see ENTRY.md.
* `skeleton_gait_same`: 36 of 72 scenes (armed, armed on rough ground, in a car) differ from its table,
  the same ones before and after the hands on the wheel. The table waits to be taken again.
* `vehicle_classes` does not build. It does not on `origin/main` either.

## Before: the table of the morning of 2026-12-25

Measured 2026-12-25 on `cars/common` by `tests/veh_handling.cpp`, before the driving is
made livelier. Everything is done with the player's keys (`src/game/DriveInput.h`), on flat dry
ground, at 60 frames a second. Print it again with
`node tools/phys/suite.js --wx veh_handling`; the tables are in `build_phys/log/veh_handling.txt`.

* First table: W held from rest; S held from 100 km/h; Space and D at 60; the fastest slalom.
* Second table: D held at 80 km/h; a tap of D; the gas let go in the corner.
* `-`: the car does not reach the speed the run starts from.
* A big slide is a spin: the other figures of that line then describe the spin.

| car | top after 40 s, km/h | 0-100, s | nose up, deg | 100-0, m | nose down, deg | off the line, m | handbrake turn, deg | km/h left | slalom, km/h |
|---|---|---|---|---|---|---|---|---|---|
| hatch | 180 | 10.8 | 1.1 | 42.5 | 2.5 | 0.00 | 51 | 35 | 55 |
| hot_hatch | 222 | 7.6 | 0.9 | 41.5 | 1.7 | 0.00 | 49 | 35 | 45 |
| sports | 265 | 5.9 | 0.6 | 38.7 | 1.0 | 0.00 | 68 | 31 | 55 |
| muscle | 246 | 7.2 | 1.1 | 41.8 | 2.2 | 0.00 | 63 | 34 | 40 |
| rally | 217 | 6.6 | 0.9 | 41.4 | 1.4 | 0.00 | 61 | 30 | 50 |
| van | 182 | 9.2 | 1.1 | 46.6 | 2.7 | 0.00 | 41 | 38 | 40 |
| ev | 197 | 9.1 | 0.4 | 40.8 | 1.3 | 0.00 | 63 | 27 | 45 |
| sedan | 169 | 11.5 | 0.8 | 41.9 | 2.4 | 0.00 | 55 | 33 | 45 |
| wagon | 212 | 8.4 | 0.9 | 41.6 | 1.9 | 0.00 | 59 | 33 | 45 |
| suv_diesel | 192 | 8.3 | 2.1 | 41.2 | 2.7 | 0.00 | 50 | 37 | 45 |
| delivery_truck | 133 | 16.6 | 0.9 | 43.6 | 2.0 | 0.00 | 44 | 37 | 40 |
| commuter_bus | 123 | 22.2 | 1.8 | 45.5 | 3.1 | 0.00 | 45 | 38 | 45 |
| vortice | 279 | 5.5 | 0.7 | 37.2 | 1.1 | 0.00 | 78 | 28 | 50 |
| arco | 296 | 4.8 | 0.7 | 38.3 | 1.1 | 0.00 | 82 | 26 | 50 |
| cuneo | 246 | 7.0 | 0.7 | 37.1 | 1.3 | 0.00 | 89 | 23 | 50 |
| saetta | 262 | 5.6 | 0.8 | 38.4 | 1.1 | 0.00 | 90 | 23 | 45 |
| tempesta | 276 | 5.5 | 0.7 | 37.7 | 1.1 | 0.00 | 83 | 26 | 50 |
| riviera | 243 | 7.2 | 0.6 | 36.6 | 1.2 | 0.00 | 85 | 24 | 50 |
| fiamma | 297 | 5.1 | 0.7 | 37.4 | 1.2 | 0.00 | 88 | 24 | 45 |
| meridian | 303 | 5.0 | 0.7 | 37.3 | 1.1 | 0.00 | 86 | 23 | 45 |
| monarque | 299 | 5.5 | 0.7 | 38.2 | 1.0 | 0.00 | 79 | 29 | 50 |
| luft75 | 243 | 6.8 | 0.9 | 37.3 | 1.8 | 0.00 | 93 | 22 | 45 |
| falke | 263 | 6.2 | 0.7 | 36.1 | 1.2 | 0.00 | 77 | 28 | 45 |
| stallion | 264 | 6.9 | 1.2 | 42.7 | 2.3 | 0.00 | 62 | 35 | 40 |
| comet | 240 | 7.0 | 1.2 | 42.2 | 2.3 | 0.00 | 61 | 35 | 40 |
| kairo | 232 | 8.0 | 0.6 | 38.1 | 1.3 | 0.00 | 76 | 27 | 50 |
| shiden | 249 | 7.1 | 0.7 | 38.0 | 1.3 | 0.00 | 75 | 28 | 55 |
| sora | 233 | 7.8 | 0.6 | 36.7 | 1.2 | 0.00 | 87 | 24 | 55 |
| regent | 240 | 6.7 | 0.8 | 41.8 | 1.6 | 0.00 | 52 | 39 | 40 |
| flux | 207 | 8.5 | 0.5 | 41.6 | 1.5 | 0.00 | 58 | 29 | 45 |
| vector | 192 | 11.0 | 0.3 | 41.4 | 1.1 | 0.00 | 46 | 37 | 45 |
| summit | 186 | 8.0 | 2.1 | 42.4 | 2.7 | 0.00 | 55 | 34 | 45 |

| car | turns, deg/s | half of it after, s | overshoot, % | sideways, g | leans, deg | slides, deg | tap: turned, deg | tap: deg/s | gas off: turns more, deg/s | gas off: slides, deg |
|---|---|---|---|---|---|---|---|---|---|---|
| hatch | 23.4 | 0.08 | 43 | 0.84 | 3.2 | 3.9 | 7.2 | 29.9 | 3.6 | 2.6 |
| hot_hatch | 22.4 | 0.08 | 52 | 0.88 | 2.1 | 3.5 | 7.4 | 30.3 | 1.7 | 2.4 |
| sports | 31.6 | 0.08 | 39 | 0.96 | 1.1 | 36.9 | 8.0 | 35.0 | 3.3 | 47.2 |
| muscle | 52.0 | 0.22 | 7 | 1.80 | 3.6 | 65.3 | 7.2 | 26.5 | 3.0 | 91.7 |
| rally | 23.9 | 0.08 | 58 | 0.94 | 2.1 | 4.3 | 8.2 | 31.4 | 4.4 | 3.4 |
| van | 21.0 | 0.08 | 40 | 0.82 | 5.0 | 5.8 | 6.6 | 24.9 | 7.1 | 4.5 |
| ev | 24.2 | 0.08 | 44 | 0.96 | 1.9 | 6.5 | 7.5 | 30.0 | 13.7 | 4.5 |
| sedan | 23.8 | 0.08 | 35 | 0.86 | 3.2 | 4.3 | 7.1 | 28.2 | 5.8 | 3.4 |
| wagon | 23.5 | 0.08 | 49 | 0.92 | 2.9 | 6.1 | 7.4 | 28.6 | 12.5 | 4.4 |
| suv_diesel | 20.8 | 0.08 | 62 | 0.82 | 3.6 | 6.2 | 7.9 | 29.2 | 9.2 | 4.7 |
| delivery_truck | 19.7 | 0.10 | 49 | 0.61 | 3.4 | 7.9 | 5.5 | 21.3 | 9.0 | 8.6 |
| commuter_bus | -68.8 | 0.02 | -144 | -2.14 | 86.0 | 59.3 | 6.4 | 20.0 | -0.0 | 98.9 |
| vortice | 21.7 | 0.07 | 94 | 0.86 | 1.2 | 9.9 | 8.8 | 34.6 | 7.7 | 9.1 |
| arco | 23.4 | 0.07 | 80 | 0.92 | 1.2 | 10.2 | 8.8 | 34.6 | -0.0 | 12.0 |
| cuneo | 24.3 | 0.07 | 73 | 0.83 | 1.2 | 10.9 | 9.0 | 37.8 | 10.0 | 10.5 |
| saetta | 22.1 | 0.07 | 97 | 0.87 | 1.3 | 9.5 | 9.5 | 38.0 | 7.7 | 8.4 |
| tempesta | 44.4 | 0.12 | 1 | 1.80 | 1.3 | 48.0 | 9.2 | 36.2 | 0.8 | 17.9 |
| riviera | 25.8 | 0.07 | 57 | 0.87 | 1.2 | 9.8 | 8.6 | 35.6 | 12.0 | 9.3 |
| fiamma | 51.1 | 0.13 | 10 | 1.62 | 1.2 | 65.8 | 9.4 | 35.1 | 10.0 | 74.7 |
| meridian | 52.7 | 0.13 | 13 | 1.63 | 1.2 | 67.3 | 9.2 | 35.6 | 11.7 | 73.2 |
| monarque | 46.0 | 0.12 | 2 | 1.81 | 1.3 | 54.6 | 8.9 | 35.9 | 0.4 | 38.2 |
| luft75 | 25.4 | 0.07 | 69 | 0.79 | 1.5 | 16.7 | 10.3 | 36.8 | 16.5 | 20.7 |
| falke | 51.8 | 0.13 | 7 | 1.56 | 1.3 | 64.4 | 8.9 | 36.1 | 11.3 | 71.1 |
| stallion | 46.3 | 0.18 | 3 | 1.62 | 3.5 | 54.8 | 8.1 | 26.0 | 2.6 | 69.6 |
| comet | 57.8 | 0.25 | 14 | 1.93 | 3.6 | 75.4 | 8.1 | 26.6 | 3.5 | 88.3 |
| kairo | 28.3 | 0.08 | 49 | 0.91 | 1.5 | 9.4 | 8.7 | 36.3 | 15.6 | 7.2 |
| shiden | 23.6 | 0.07 | 76 | 0.76 | 1.6 | 11.4 | 8.4 | 34.9 | 10.1 | 10.9 |
| sora | 24.7 | 0.07 | 73 | 0.77 | 1.4 | 15.3 | 9.2 | 37.0 | 12.9 | 13.5 |
| regent | 43.6 | 0.17 | 9 | 1.48 | 2.9 | 57.3 | 6.8 | 27.2 | 0.0 | 48.5 |
| flux | 22.5 | 0.08 | 43 | 0.89 | 2.2 | 5.2 | 7.4 | 27.8 | 12.8 | 6.9 |
| vector | 21.7 | 0.08 | 35 | 0.86 | 2.5 | 4.0 | 6.1 | 25.6 | 9.9 | 4.0 |
| summit | 20.8 | 0.07 | 59 | 0.81 | 3.7 | 4.9 | 7.9 | 29.5 | 3.0 | 3.6 |

### What it shows

1. **D held at 80 km/h spins** sports, muscle, tempesta, fiamma, meridian, monarque, falke,
   stallion, comet and regent, and **turns the bus over**. The cause has not been looked for.
2. The delivery truck still corners differently at 30 and at 60 frames a second (0.86). Not
   explained. It is the one red line of the test, and stays red until it is mended.

### Mended on 2026-12-25, and in the table above

* **The van never left first gear by keys**, 38 km/h at most. `autoGear` changed up at 6400 rpm at full
  throttle; the diesel's limiter is at 4600. It now changes up at 0.92 of the limiter at the latest.
* **A left turn was not the right one in a mirror**, for 18 of 32 cars. The stability aid took
  oversteer in a left turn for understeer and braked the inside rear wheel. All of them mirror
  now, and thirteen go through the slalom 5 to 10 km/h faster; nothing else in the table moved
  but the van.
