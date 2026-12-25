# Vehicles: motorcycles, livelier driving, anatomy and engine

Written 2026-12-25 from reading `origin/main` at `b64e1a0`. Nothing was built or driven for
it: what is said about behaviour follows from the code. Line references are to `origin/main`.

The user asked for four things: motorcycles in the game; better, livelier driving; the
anatomy of the car and a better engine; parallel sessions where they pay off.
This lifts the 2026-12-24 ban on internal mechanics in `ROUNDS.md`. The other half of that
decision stands: **what cannot be seen, heard or felt at the wheel is not worth doing.**

**Base branch: `cars/common`** (the user's word, 2026-12-25): the saved new cars of
`cars/fleet-wip`, `origin/main` and the common part of stage 0. Sessions start from it.
It is not pushed: the new bodies follow real cars and need attribution (`assets/cars/CREDITS.md`),
and whether they may be published is the user's decision.

## 1. What there is

| Part | State | Where |
| --- | --- | --- |
| Engine | Good base: torque curve, idle governor, limiter, turbo, heat, oil, seizing, fuel burn. Seven kinds, motorcycle included | `src/vehicle/Engine.*` |
| Drivetrain | Clutch really solved, converter, gearboxes, differentials. A motorcycle's six gears are there | `src/vehicle/Drivetrain.*` |
| Chassis | Six degrees of freedom, up to six axles, springs, load-sensitive tyres, ABS, TCS, ESC, water | `src/vehicle/Chassis.*` |
| Skeleton | A vehicle is a text file of parts and axles; fourteen of them | `assets/vehicles`, `SKELETON.md` |
| Crash engine | Body bends, doors hang, parts tear off | `src/phys/Car*`, only with `-newcar` |
| Failures | Radiator, oil, battery, gearbox, shafts, brake hoses; tested | `src/phys/CarMech.*`, **not used by the game** |

### What is wrong

1. **Keys are a switch.** W is full throttle, S is full brake, at once (`main.cpp`, "CarInput
   drv"). No gamepad anywhere in the code.
2. **The steering has no feel.** The wheel goes to its target at a fixed rate
   (`Vehicle::updateSteering`). The road never turns it: no self-aligning torque, so it does
   not find the way out of a slide by itself.
3. **The camera does not feel the car.** `CarPlay::cameraState` gives the camera zero
   acceleration, no roll and no pitch.
4. **Gears ignore the engine.** `CarPlay::autoGear` changes up at 4200-6400 rpm for every
   manual box. The diesel van is limited to 4600, so with W held it should sit in first gear
   on the limiter. A motorcycle that revs to 13000 would change up at half its revs.
5. **One engine sound.** `engineLoop` in `Output.cpp` always fires as a four: the V8, the V6
   and the electric car sound like the hatchback. Only the player's car has an engine sound
   in the mix.
6. **The anatomy is not in the ordinary car.** The default car runs the old
   `VehicleDamage`; engine, gearbox and radiator exist as parts only with `-newcar`, and
   even there nothing fails, because `CarMech` is not attached.
7. **Fuel is counted and nobody reads it.**
8. **Two wheels do not fit the chassis.** Every axle is a left and a right wheel, and a
   vehicle leaning past about seventy degrees loses its wheels' contact. New York draws
   two-wheelers in its street traffic, but they have no physics.

## 2. Decisions

* **A motorcycle is its own class, `src/vehicle/Bike.*`**, not a car with a narrow track.
  It shares the engine, the gearbox and the tyre with the car. Bending `Chassis` to one wheel
  an axle would put every tuned car at risk.
* **It balances by steering.** The rider's keys ask for a lean; a controller turns the bars
  to get it, as a real rider does. Below about 15 km/h a limited helping torque holds it up,
  and a foot goes down at a stop. The help is limited so that a hit can still throw it.
  If this is not steady from 15 to 144 fps after two honest attempts, the lean becomes a
  spring-driven angle computed from speed and radius, and we say so.
* **One tyre.** The tyre formula moves out of `Vehicle::solveForces` into
  `src/vehicle/Tyre.*`, bit for bit, before anybody changes it.
* **Livelier does not mean less honest.** Feel comes from input, steering torque, camera,
  sound and per-car tuning, on top of the physics. No hidden forces on a car, except a
  driving aid that has a name and a switch.
* **The crash engine becomes the default car**, once it is no worse than the old one. Otherwise
  the anatomy is made twice.
* **No cylinder-by-cylinder gas simulation.** An engine gets its layout and firing order;
  sound, shaking and looks follow from that.
* The tank does not run dry in play until the user asks for that.

## 3. Stage 0: before anybody starts (one session)

**Done 2026-12-25 on `cars/common`**, not on `origin/main`. The table is `HANDLING.md`; what it
found wrong and is not mended yet (spins at 80 km/h, the bus turning over) comes first in A. The van's
gears and the stability aid in left turns are mended. Left out of the merge, still on `cars/fleet-wip`: the
unfinished street and sky files, the flags `-fleet`, `-nose`, `-cabinsurvey`, the contact shadow
under the car, its own glass shader and the cockpit camera changes. The names in the
headers: `Tyre.h`, `Bike.h`, `MotorDrive`, `EngineLayout`, `PlayerDrive`. The skeleton of `sports` keeps
the old roadster's figures (`skeletonSheet`), because its new sheet cannot be built from parts.

1. **Save the unfinished car work in `C:\projects\person`.** The main folder holds
   uncommitted new cars (`Fleet.h`, `FleetData.inl`, `CarDesign.inl`, cockpit and trim files)
   and changes in `CarPlay`, `Chassis`, `Drivetrain`, `Traffic`, edited as late as today, and
   it is 721 commits behind `origin/main`. Find out whose it is, put it on a branch and
   merge it. Sessions started before that will redo or break it.
2. Move the tyre out (above). `vehicle_chassis` gives the same numbers to the last digit.
3. Contracts, headers only:
   * `VehicleDef`: class `Motorcycle`, an axle with a single wheel, parts for fork, swing
     arm, handlebar, footpegs, exhaust, chain;
   * `Bike.h`: the same questions `CarPlay` asks a `Vehicle`, plus lean, bar angle, seat,
     grips, pegs;
   * `EngineSpec`: cylinders, layout, firing intervals;
   * `DriveInput.h`: keys or stick in, `CarInput` out.
4. **Measure the driving as it is now**: a test that drives all seven cars through a step
   steer, a slalom, a handbrake turn, a lift in a corner, and an emergency stop, and writes a
   table. Without it "livelier" cannot be told from "different".

Done: everything on `origin/main`, tests as green as before, the table in this folder.

## 4. The work

### A. Driving (`ride`)

Owns `Chassis.*`, `Tyre.*`, new `src/game/DriveInput.*` and `src/game/DriveCamera.*`.

1. Pedals and wheel from keys with a rise and a release: a tap is a small input. Rate
   depends on speed. Gamepad with analogue triggers and stick, and rumble.
2. Self-aligning torque: the wheel returns by itself and turns into a slide when let go.
   A mild counter-steer aid with a switch.
3. Body life: dive, squat, roll and kerbs that show, tuned per car on the existing springs.
4. Camera: leans back under power, forward under braking, looks into the corner, shakes with
   the road and the speed; the driver's head moves in the cockpit view.
5. Character: hatch forgiving, muscle car wags its tail, rally car turns on the brakes,
   van heavy. Each described in one line and matched to numbers.

Done: a tap of A at 100 km/h does not upset the car; the rear-drive cars can be held in a
slide for five seconds with keys; 0-100 and braking distances within 3% of the stage 0
table unless changed on purpose; the same at 30 and 144 fps; film before and after.

### B. Engine and sound (`motor`)

Owns `Engine.*`, `Drivetrain.*`, `src/audio/Mix.*`, `src/audio/Output.*`.

1. Gear changes from the engine's own torque and limiter, for every box; a throttle blip on
   the way down; manual changing by keys as an option.
2. Layout and firing order: inline four, V6, V8, motorcycle four and twin, diesel, electric.
   Sound built from the firing intervals, intake and exhaust apart, inside and outside the car.
3. Life: the body shakes on starting and at idle, rocks on a throttle blip, shudders before
   stalling; clunk of a gear, whine of a gearbox, turbo, pops.
4. The nearest few traffic cars get an engine sound as well.
5. Overheating and oil loss can be heard before the engine dies.

Done: the van goes up through its gears with W held; a listener tells V8, four,
motorcycle and electric apart blind; a test checks the main frequency against the layout;
no new allocation in the sound thread.

### C. Anatomy (`anat-car`)

Owns `VehicleDef.*`, `VehiclePanels.*`, `VehicleShell.*`, `CarMech.*`, `CarParts.*`,
`CrashCar.*`, `src/damage/VehicleDamage.*`.

1. `CarMech` attached to `CrashCar`: a holed radiator steams, oil leaves a trail, a dead
   battery puts out the lights, a broken shaft leaves the wheel idle. The dash shows it.
2. Under the bonnet: engines that look like what they are (four, V6, V8, electric), with
   intake, exhaust, belt, radiator, battery. Moving parts move with the revs.
3. Underneath and in the wheels: discs and calipers, springs and dampers that work,
   arms, shafts, exhaust.
4. The bonnet opens by hand; what is broken can be seen there.
5. **`-newcar` becomes the default.** Conditions: all seven cars and the new models, damage,
   lamps, doors, saving, rain and traffic hits work; a frame costs no more than 0.5 ms above
   the old car; `-oldcar` stays for one round, then `VehicleDamage` goes.

Done: into a wall at 30 km/h the car drives on; at 60 it steams and dies within minutes;
from behind at 50 the engine is whole. Pictures of the engine bay of each kind.

### D. The motorcycle (`bike`)

Owns new `src/vehicle/Bike.*`, `assets/vehicles/<bikes>`, `tests/bike.cpp`.

1. Physics: two tyres with camber thrust, fork and swing arm, chain drive, front and rear
   brakes apart, balance by steering, wheelie and stoppie, sliding the rear.
2. Three machines: a sport 600, a heavy cruiser with a twin, a light scooter. Own designs,
   no real brands.
3. Models with parts in slots: tank, seat, fork, wheels, engine, exhaust, lamps, mirrors.
4. Falls: low side, high side, hitting a car. The machine becomes a rigid body in
   `PhysWorld`, slides with sparks, lies there and can be picked up.

Done: straight and hands off for 30 s at 60 km/h; the lean in a steady corner is within 3
degrees of `atan(v^2 / (r g))`; stands at a stop; does not fall over by itself at 15 to
144 fps or a kilometre from the origin; a car at 40 km/h into its side knocks it down.
Acceleration and braking against published figures, with the source.

### E. The rider (`rider`)

Owns new `src/anim/Riding.*`, `src/anim/BikeEntry.*`, `tests/riding.cpp`.

1. Pose: hands on grips, feet on pegs, knees at the tank; crouched, upright, scooter. Works
   for the heights and builds the game has. A passenger later.
2. Alive: hangs into the corner, looks through it, sits up when braking, foot down at a stop.
3. Getting on from either side, stand up, getting off, picking a fallen machine up.
4. Thrown off: hands over to the physical fall that is already in `origin/main`. The player
   is steady against small bumps, but a real crash does throw them.

Done: hands and feet stay within 2 cm of their points through the whole lean; no joint jumps
at a hand-over; filmed from the side and from behind.

### F. Into the game (the lead)

Owns `CarPlay.*`, `main.cpp`, `Traffic*`, saves. The others hand over hooks, they do
not edit these files.

1. F gets on a motorcycle; camera, dash, lamps, rain and saves know it.
2. Parked motorcycles in the streets, then in traffic. This waits for New York to be merged:
   that branch changes `Traffic.*` too. Its drawn two-wheelers are reused.
3. Online: other players on motorcycles.

## 5. Order

| Wave | Sessions at once | Why |
| --- | --- | --- |
| 0 | the lead alone | everybody needs the saved cars, the tyre and the contracts |
| 1 | `ride`, `motor`, `anat-car`, `bike` | different files, no waiting for each other |
| 2 | `rider`, and the lead wiring wave 1 | `rider` needs a machine that leans |
| 3 | the lead: crash engine by default, motorcycles in traffic | needs all of it and New York |

Four at once is the most this computer takes. The people's anatomy sessions are running now;
wave 1 is better started when they are done, or two at a time: `ride` and `bike` first,
since they are what the user will feel first.

Rules: own worktree from `cars/common`; `tools\load\cap.ps1` first; module tests on
the laptop; edit only what you own, ask for the rest in the report; finished work goes to
`cars/common` until the licences are settled; at least three looks at your own film before saying done.

## 6. Risks

* **Unfinished cars in the main folder** collide with three of the five parts. Stage 0, first.
* **Balance of the motorcycle** is the least certain piece. It has a fallback in section 2.
* **Changing the feel spoils a car that was fine.** The stage 0 table, one car at a time.
* **Crash engine by default** may cost frame time and show old gaps. It goes last, with a
  way back.
* **Stiff springs at low fps** have blown up before: every test runs at 15, 30 and 144 fps.
