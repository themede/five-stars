# The motorcycle

Part D of `PLAN.md`, done 2026-12-25 on `claude/car-bike-cdb18f` (from `cars/common`, not
pushed, not merged). Three machines that balance by steering, their models, and their falls.
Nobody sits on them yet.

## Look at it

```
person.exe -village -notraffic -bikedemo sport,ride -bikeat -180,-10,90
person.exe -village -notraffic -bikedemo all,stand -bikeat 0,-30,0
```

`-bikedemo <sport|cruiser|scooter|all>[,<stand|ride|low|high|hit|wheelie|stoppie>[,<view 0..3>]]`,
`-bikeat x,z,yawDeg`, `-bikepoints` (where hips, hands, knees and feet go). For a film add
`-shot 9 -sequence 16 -shotfast -shotas <prefix>`, and `-hour 21.5` for its lamps.
The open ground by the shore, `-150,0,90`, has room for the slides.

## Files

| File | What |
| --- | --- |
| `src/vehicle/Bike.*` | The machine and whoever balances it. No renderer, no world of bodies |
| `src/vehicle/BikeWreck.*` | Fallen: a body in `PhysWorld`, what it scrapes with, picking it up |
| `src/game/BikeModel.*` | What it looks like, made by code from the def; its lamps' light |
| `src/game/BikeDemo.*` | `-bikedemo` only, and the sparks (`BikeSparks`) |
| `assets/vehicles/bike_*.txt` | The three machines: `ride` and `motor` blocks beside the usual parts |
| `tests/bike.cpp` | 270 odd checks; `--trace`, `--falls`, `--high`, `--rest` to look closer |

## How it stays up

One rigid body of machine and rider with a sprung fork and swing arm, 480 steps a second, two
round tyres with camber thrust (`Tyre.h`), wheels that spin and resist being turned over.

The keys ask for a **lean**, and the bars are turned to get it: to lean right they go left
first, 2.4 degrees at 50 km/h. Above walking pace the rider sets the front wheel by the force
it has to give, so a slide is met with opposite lock by itself. Below 15 km/h a helping torque
is added, never more than a third of weight x height of the centre (about 19 degrees of lean);
at a stop the left foot goes down. The fall-back of the plan, a lean out of a formula, was
**not needed**.

Aids, in `Bike::spec`: `abs`, `tcs`, `antiWheelie`, `antiStoppie`. Without the last two (and `abs`) the
sport one can be held on its rear wheel by the throttle and on its front one by the brake.

## Numbers (`tests/bike.cpp`, all green)

- Hands off at 60 km/h for 30 s: upright and in its lane, at 15, 30, 60 and 144 fps.
- Lean against atan(v^2 / r g), full keys, 80 km/h: sport 41.1 / 39.9, cruiser 33.2 / 30.9,
  scooter 35.1 / 36.3. Worst of all corners 2.4 degrees. The rider hangs to the inside, which
  is the difference. Left is right to the last digit; every frame rate the same corner.
- Random keys, throttle and brakes, 40 minutes a machine: no fall. Nor a kilometre out.
- A car at 40 km/h into the side: down.
- Low side from 16 m/s: 27..34 m along the road (mu 0.35..0.75 as measured of real machines).

| | here | published |
| --- | --- | --- |
| sport, 0-60 mph | 3.10 s | 3.0 s [1] |
| sport, quarter mile | 10.95 s, 208 km/h | 10.67 s, 210 km/h [1] |
| sport, top | 251 km/h | about 257 (160 mph) [1] |
| sport, 60-0 mph | 38.6 m | 36.6..38.1 m [2], a weak source |
| cruiser, 0-60 mph | 4.44 s | 4.45 s [3], 4.4 s [4] |
| cruiser, quarter mile | 13.14 s | 13.28 s [3], 13.23 s [4] |
| cruiser, 60-0 mph | 42.8 m | 40.3 m [4], 46.4 m (152.3 ft, the magazine's buyer's guide) |
| scooter, 0-60 km/h | 5.05 s | 5.7 s [5], 6.26 s [6] |
| scooter, 0-100 km/h | 15.7 s | 16.9 s [5], 18.5 s [6] |
| scooter, top | 114.9 km/h | 115.8 km/h by GPS [5] |
| scooter, 60-0 km/h | 18.7 m | 20.3 m [6] |

The scooter pulls away about a tenth quicker than either real one.

1. Cycle World, 600 comparison: https://www.cycleworld.com/honda-cbr600rr-vs-kawasaki-zx-6r-vs-suzuki-gsx-r600-vs-triumph-daytona-675-vs-yamaha-yzf-r6/
2. https://www.xjd.com/t-600cc-sport-bikes-dyno-comparison/
3. Cycle World: https://www.cycleworld.com/story/motorcycle-reviews/2021-harley-davidson-heritage-classic-114-vs-2022-indian-super-chief-limited/
4. Cycle World: https://www.cycleworld.com/2018-harley-davidson-softail-heritage-classic-114-cruiser-motorcycle-review/
5. https://tmcblog.com/2021/02/25/data-hasil-test-akselerasi-yamaha-nmax-155-non-abs-2021-milik-konsumen-di-sirkuit-sentul-besar/
6. https://www.bikedekho.com/news/yamaha-aerox-155-real-world-numbers-explained-acceleration-braking-and-mileage

The designs and names are our own; the figures only say how fast such a machine is.

## Falls

`Bike::state()` goes to `Down` with a `fall()`: `LowSide`, `HighSide`, `Over`, `Hit`, `Dropped`.
Then, each frame:

```
if (bike.state() == BikeState::Down && !wreck.taken()) wreck.take(world, bike);
world.step(dt);
wreck.follow(dt);            // the bike's matrices now follow the body
wreck.scrapes();             // where, how fast, how hard, metal or not: sparks, sound, marks
wreck.lift(share);           // 0..1, by whoever heaves it up; letGo() and it falls back
```

A short dab of the rear brake in a bend is caught; held it is a low side; let go of in between
the tyre bites and it is a high side (sport and scooter: the cruiser is too long and heavy).
The world wants `maxStepsPerFrame` of 16 or more, or a wreck at 15 fps runs slow.

What cost time: the parts' boxes are square and the machine is not. On them it lay with its
wheels in the air and span like a top. `BikeWreck` takes the corners off, folds the pegs and
leaves the mirrors out (`bike.exe --rest` says what it lies on).

## For whoever comes next

**The rider** (`Bike::rider()`): hips, grips, pegs, knees, the foot on the road, in the world,
bars and lean in them already. `hang` and `brace` are how far the balance *already counts on*
the rider's weight being moved: the pose has to follow them. `consumeThrown()` gives the
velocity at the seat when it goes down: the start of the rider's own fall. `mount(true)` puts
the weight on.

**Traffic**: ask `Bike::struckBy(box, vel, mass)` every frame for each car near it, and take the
impulse it returns off the car. Traffic does not see a motorcycle yet, nor it the traffic.

**The player's keys**: it takes the same `CarInput` as a car, `gearRequest -1` walks it back.

**Models**: `BikeModel::draw(..., gone)` hides parts by the def's index; every piece knows its part.

## Not done

- No rider, no getting on, no F, no traffic, no net, no sound of its own (the def has the firing
  order; `Output.cpp` belongs to the engine part).
- It drives through people and through cars that are not in the list of blocks (the taxi too).
- Bars stay as they were in the fall, and the forks do not work while it lies.
- Nothing bends or scratches: mirrors and indicators on the low side go, in the demo only. No
  scrape marks on the road.
- The plates are blank, the mirrors reflect only the sky, one level of detail for any distance.
