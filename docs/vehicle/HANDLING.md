# How the cars drive now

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

## What it shows

1. **D held at 80 km/h spins** sports, muscle, tempesta, fiamma, meridian, monarque, falke,
   stallion, comet and regent, and **turns the bus over**. The cause has not been looked for.
2. The delivery truck still corners differently at 30 and at 60 frames a second (0.86). Not
   explained. It is the one red line of the test, and stays red until it is mended.

## Mended on 2026-12-25, and in the table above

* **The van never left first gear by keys**, 38 km/h at most. `autoGear` changed up at 6400 rpm at full
  throttle; the diesel's limiter is at 4600. It now changes up at 0.92 of the limiter at the latest.
* **A left turn was not the right one in a mirror**, for 18 of 32 cars. The stability aid took
  oversteer in a left turn for understeer and braked the inside rear wheel. All of them mirror
  now, and thirteen go through the slalom 5 to 10 km/h faster; nothing else in the table moved
  but the van.

## Other red tests on this branch

* `vehicle_entry`, 16 lines: getting into Muscle, SUV, Box Truck, City Bus, Stallion, Comet and
  Vector. A joint jumps, or the hand is off the door (23 cm on the bus). Green without the new
  bodies: the movement was made for the old doors.
* `vehicle_classes` does not build. It does not on `origin/main` either.
