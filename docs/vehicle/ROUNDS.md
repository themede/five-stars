# Vehicle framework: rounds of work

The user's goal: **a skeleton on which any vehicle is built** (passenger car, van,
truck, tractor with a trailer, bus). The main parts, their mounts and strength, running
gear, destruction. Models and textures will be put on later, so every part is a slot for
a model. We do not do paint or shader beauty.

The vehicle description: `src/vehicle/VehicleDef.h`. A new vehicle is a new `VehicleDef`
and nothing else: no code may ask "is this a truck?", only what is written in the
description. The physics stage before this: `docs/physics/PLAN.md` (3.5, 3.6, 5.1) and
`docs/physics/STATUS.md` (Ph4–Ph6, the pitfalls are there too, a must read).

## What matters now: visible destruction (the user's decision, 2026-12-24)

The user's words: do not overdo the details; the main thing is that destruction exists
and looks real, above all **a glancing hit and the outer parts**.

**We do:**
1. A sideswipe: car against car, against a wall, against a guard rail, against a post; at
   5-30 degrees, 30-100 km/h. It crumples and scratches in a strip along the side, the
   car slides on and does not stick, does not stop dead, does not hop.
2. Outer parts: bumper, wing, door, bonnet, boot lid, mirror, headlights, glass. They
   crumple where they were hit, come away, dangle, tear off and lie on the road.
3. So that nothing grates on the eye: nothing sticks through the bonnet, parts do not
   pass through each other or through their own car, the skin has no holes and no ragged
   triangles.

**We do not do, until the user asks:** radiator leak, belts, overheating and other
internal mechanics; fractions of a degree and of a millimetre that cannot be seen in the
frame; rare techniques and scenes for the sake of a table. What is already written stays
but is not developed, and its lines in `veh_mech` do not hold up a merge.

**How to decide whether to do it:** is it visible from three metres at ordinary speed? If
not, we do not do it. If a change fixes the invisible at the price of the visible, we do
not take it. It does not crash, does not blow up, does not hang and fits in the time:
that is always needed.

A shorter round: one visible goal, frames before and after, a test for a gross error, a
report of up to 25 lines.

## The skeleton comes first (the user's decision, 2026-12-24, later the same day)

What the user needs is the skeleton: parts that work on physics, onto which models
and textures are hung later, and which is easy to add to (`SKELETON.md`). No more
rounds of polishing. What is begun gets closed, small faults stay written down, and
new work on destruction starts only when the user asks for it.

## Who owns what

| Part | Files | Test | Scenes |
| --- | --- | --- | --- |
| **kit**: construction set and model slots | `src/vehicle/VehicleDef.*`, `src/game/VehicleShell.*` (new), `src/game/CarSkin.*`, `src/phys/SkinBind.*` | `tests/vehicle_def.cpp`, `tests/veh_shell.cpp` | `tests/view/kit.inl` |
| **lattice**: nodes and beams | `src/phys/VehicleLattice.*`, `src/phys/CarLattice.*` | `tests/veh_lattice.cpp`, `tests/phys_car.*` | `tests/view/lattice.inl` |
| **parts**: what hangs, tears off and smashes | `src/phys/CarParts.*` (new), `src/phys/CarHybrid.*`, `src/phys/CarSystem.h`, `SoftBody::cutOut/retire` | `tests/veh_parts.cpp`, `tests/phys_hybrid.cpp` | `tests/view/parts.inl` |
| **contact**: car against car, post, tyre against a wall | `src/phys/Soft.*`, `World.*`, `Collide.*`, `Static.*`, `Rigid.*`, `SoftContact.*` (new) | `tests/veh_contact.cpp` | `tests/view/contact.inl` |
| **running**: axles, suspension, drive, failures | `src/vehicle/Chassis.*`, `Drivetrain.*`, `Engine.*`, `src/phys/CarMech.*` (new) | `tests/veh_running.cpp`, `vehicle_chassis`, `vehicle_powertrain` | `tests/view/running.inl` |

In someone else's file you may make a small change you cannot do without, and name it in
the report. More is needed: write in the report what you need from the neighbour.

## Rules

* Each has their own tree and branch. Work only in it, with absolute paths. Do not touch
  the folder `C:\projects\person` outside your tree: another program is editing there
  now. Do not push, do not merge, do not use `git stash`.
* Do not stop others' processes, kill nothing by name.
* `node tools\phys\ctest.js <test> --wx` builds and runs one test,
  `node tools\phys\suite.js --jobs 4 --wx` the whole set (seconds),
  `node tools\phys\shots.js <scene>...` draws scenes into `build_phys\shots\<scene>.png`.
  The test picks up sources from `src/phys`, `src/vehicle`, `src/damage` by itself via
  `#include`; others for a scene are named by a line `//@src src\game\X.cpp` in its
  `.inl`.
* Done means: a test with a number and a bound, bounds taken from real life (crash tests,
  standards, the car's spec sheet), not from what came out. Do not loosen others' or your
  own bounds to get green. It did not work out: write so, with the number.
* Look at every one of your scenes with your own eyes (Read on the png) and describe what
  is wrong in it. The number is green but the picture is absurd: then it is not done.
* The Ph4/Ph5 numbers of the passenger car (`phys_car`, `phys_hybrid`) stay within
  bounds. After any change to the lattice run `phys_car`.
* Comments in code in English, in the style of neighbouring files: why, not what. No
  abstractions for the future and no settings nobody asked for.
* Commits to your own branch, often. One line in English, no body and no signatures:
  `vehicle: ladder frame lattice for trucks`.
* Do not edit `docs/vehicle/STATUS.md`, the lead keeps it from the reports. Write
  measurements and deviations in the report.

## Report at the end of a round (up to 60 lines)

1. What works now, with "goal / got" numbers.
2. What is visible in the frames, including the bad. Paths to the png files.
3. What did not work out or is doubtful. Without softening.
4. Changes to shared interfaces and small edits in others' files.
5. The three weakest places of your part: where to start the next round.
6. Hash of the last commit and the `suite.js` result.

## Round 1

**kit.** Catalogue: add a pickup and an off-roader (frame), a flatbed or dump truck on
three axles, a 6×4 tractor, a three-axle semi-trailer, a bus. Numbers of real vehicle
classes: mass, wheelbase, track, axle loads. Description checks: the mass of the parts
and their centre against the declared ones, axle loads against statics, a part touches
its parent, parts do not hang in the air and do not stick out beyond the dimensions. A
text format for the description: write and read text to text, so that a vehicle can be
made without code. `VehicleShell`: every part gets a simple panel by its box (a bonnet
looks like a bonnet, a door with an opening, a cab is not a solid brick), bound to the
nodes of its lattice group (`lat.groupOfPart`), and a "put a model in the slot" call: a
mesh and material instead of the panel, they bend and fly off the same way. Without a
lattice (`groupOfPart` is empty) it is drawn rigid. Scenes: the whole line-up in a row
and a vehicle taken apart into parts.

**lattice.** `buildVehicleLattice` for framed vehicles: longitudinals and cross members,
cab on cushions, engine, body on bolts, doors, bumper, rear beam, any number of axles,
`groupOfPart` for everyone that has its own nodes. The same laws as in `CarLattice`
(mass, centre, inertia, mass share per beam, braces out of plane, rest for 1 s, a
kilometre from the origin). A truck into a wall at 30/50/80 km/h: the frame almost
straight, the cab crumples, the engine goes under it, the body shifts on the bolts; find
the bounds in the literature on truck frontal impacts. Passenger car: after `corner50`
the nose curls up like a shoe. Find the cause and remove it. Run all seven passenger
cars, not just the hatchback, head on 30/60/100, and a rear impact at 50 km/h.

**parts.** `CarParts` by `VehicleDef`: a part is in place, hangs (the latch is broken),
is gone (the mounts are broken). A hanging door and bonnet swing on the hinge from the
car's motion, also with a sleeping lattice. A torn off part is its own body, a wheel flies
off and rolls, a car with a torn off wheel falls asleep. Glass: laminated cracks, tempered
shatters; headlights smash; the thresholds are in STATUS Ph6. Events in
`CarHybrid::events`. `repair()` returns it as from the factory, `save/load` keeps the
state. `CarHybrid` for any number of wheels. Scene: side into a post at 50 km/h.

**contact.** Node against triangle between soft bodies: car into car head on, side, rear,
with 40% offset; momentum balances within 3%, energy is not created, bodies do not pass
through each other, a 4.7 t truck against a 1.35 t passenger car gives different
decelerations by mass. Post: the nose wraps around it, 40–80 cm at 60 km/h. The chassis
tyre as a cylinder against a wall and a kerb. Soft body against rigid (crate, a flown off
wheel). Step cost: two crashing cars up to 1.5 ms.

**running.** `Vehicle::init(const VehicleDef&)` for any number of axles up to six: twin
tyres, bogie, steered and driven axles, brakes per axle, leaf springs and air suspension,
axle loads agree with statics. `wheelCount()` is real, all arrays are on `kMaxWheels`.
The passenger numbers of `vehicle_chassis` have not moved by a single percent. The truck
powertrain: diesel, 8–12 gears, traction balance; acceleration, braking distance from
60 km/h, turning radius, roll and rollover threshold against spec sheet values. Start
`CarMech` (failures) in the second round, but say what data it needs from the lattice.

## Round 2

**running.** `CarMech` as a `CarSystem`: what stops working when crumpled. The radiator
leaks and the engine heats up until it seizes; sump, tank, battery, alternator, gearbox,
shaft, tie rod, brake lines per wheel, on a truck the air tanks and air (without air the
parking brake is clamped). Derive thresholds from what the lattice has: how crumpled the
part's box is, whether the mounts are broken, the distance between parts. No "health
bars". 30 km/h into a wall: the car drives on; 60: radiator and engine are done for;
rear impact 50: the front unit is intact. Events once each, `repair`, `save/load`.
Besides: compute trailer amplification by the definition from the standards (lateral
acceleration of the centres of mass of the units, ISO 14791 manoeuvre), return the check
there and explain 1.39; the handbrake holds the car on 18% (tyre at rest, not creep),
while not shifting the passenger cars' spec sheet numbers by more than 1%; 32–64 km/h
with a bound, not a printout.

**lattice.** (1) Nodes for every part that can fly off: boot lid, van rear doors,
mirrors, wings, bumpers and radiator (no fewer than four nodes not in one plane), on
trucks mirrors, headlights, grille, side guard, kingpin. (2) Crashes of the other framed
vehicles, not just one empty van: loaded truck, bus and tractor head on, dump truck,
off-roader and pickup head on and side into a post, passenger car under a truck's rear
bar. Bounds with a source or marked "estimate". (3) Engine under the bonnet: the bonnet
stops against the engine, panels do not go into the wheels. (4) Side post at 60 km/h: the
near side is pushed in by 30–50 cm, and the rebound is not 17–20 km/h; find where the
energy comes back. (5) Cost: an awake car fits 0.5 ms with a margin, not on the edge.

**contact.** (0) Reconcile with the new lattice (`SoftFold`, weights from the
descriptions) and hand it over green: this is the first milestone, before everything
else. (1) Real framed vehicles: truck against passenger car head on and side, passenger
car under the rear bar, bus into the rear; momentum within 3%, no one passes through.
(2) Self-contact: engine and bonnet, bonnet and bumper, a flown off part and its own car,
parts among themselves. (3) Cost of two crashing cars up to 1.5 ms including
self-contact. (4) Print unmet goals as FAIL, not MISS: rebound from the rear and from a
post, dent width around a post (the nose lattice is on the lattice agent). (5) A wheel
against a 25 cm kerb at 60 km/h takes off at 53 m/s: find and remove. A car that does not
fall asleep because of a jittering bonnet: find the cause.

**kit.** A slot for a model and texture all the way, so that from then on an artist works
and not a programmer. (1) Slot contract: for a door the window frame inside the size,
every slot has an anchor point, axes, dimensions and what must be covered; export of a
slot blank as a file (glTF with a box and axes) and loading a finished model from the
folder `assets/vehicles/<vehicle>/<slot>` instead of the panel. (2) Unwrap for panels in
metres, material and textures for a slot from a file: paint, glass, rubber, metal;
without a file the current colour stays. Check: put a real texture and a real model into
at least five slots of different vehicles. (3) `CarParts` in `VehicleShell`: the frame
shows a part falling off, glass cracking and shattering out, a headlight going out.
(4) A roll-up door on guides, van doors flush, dark dashes under the body frame: find the
cause. (5) Bus and dump truck up to the figures of their class (turning radius, rollover
threshold); weights and axle loads with a source or honestly marked "from memory". The
passenger car family: hatch, hot hatch and rally differ in silhouette at least as much as
their descriptions differ.

**parts** (after the lattice and contact are merged). A real truck: cab, doors, body on
bolts, tailgate. Doors under heavy crumpling: mass from the description, latch 9–11 kN,
jammed or opened, and why. All seven cars fall asleep without any of their wheels: at
present Muscle without a wheel at 40 km/h is not asleep even after 10 s.

## Neighbours

The active body of a person (Ph8) and the pedestrian in Ph9 are done by other sessions in
the main folder `C:\projects\person`; their plan and file ownership are in
`docs/body/PLAN.md` there. They do not touch the vehicle part. At merge into `main`:

* `src/phys/Rigid.*` may also have been changed by the body-core session: check against
  `docs/body/core.md`;
* their car hit on a body is still by boxes (bumper, bonnet, windscreen); the joint for
  our crumpling skin is described in `docs/body/hits.md`.
