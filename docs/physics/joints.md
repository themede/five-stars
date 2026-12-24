# Joints: ropes, springs, doors, pulleys, welding

Branch `claude/phys-joints-003b8d` (from `car/base` 385e976), 24.12.2026. The code is our
own: `src/phys/Constraint.*`, `src/phys/Rope.*`, the joint part of `src/phys/Rigid.*`.
There is no other people's code (Source SDK, leaks, other engines): the formulas are from
a mechanics textbook.

Everything is solved in the same loop as contacts: with warm start, sleep and islands.

## What there is

| what | call |
|---|---|
| length limit, rigid rod | `jointRope`, `jointRod` |
| spring with damping, in Hz or N/m | `jointSpring`, `jointSpringK` |
| slider with stops, hinge, ball, weld | `jointSlider`, `jointHinge`, `jointBall`, `jointWeld` |
| motor, door closer/servo, friction | `jointMotor`, `jointServo`, `jointFriction` |
| pulley with a ratio, winch, gears and rack | `jointPulley`, `jointWinch`, `jointGear` |
| strength by force and torque, break event | `Joint::breakForce`, `breakTorque`, `jointEvents()` |
| a rope that can be seen and touched | `makeRope`, `makeRopeAlong`, `cutRope`, `removeRope` |
| tie a thing into the middle of a rope, let go | `tieRope`, `untieRope` |
| points for drawing | `ropePoints`, `ropeCurve`, `jointAnchorA/B` |

A rope is a chain of short capsules. The links are all solved at once from end to end,
so the load can be thousands of times heavier than a link.

## Target and what was got

| check | should be | got | 1 km from the origin |
|---|---|---|---|
| period of a pendulum on a rope | 2.88197 s | 2.88199 s | −0.05% |
| pendulum: extra energy, at the worst moment | 0 | 0.11% (does not accumulate) | 0.004% |
| spring 640 N/m, 4 kg | 2.01317 Hz | +0.00% | +0.00% |
| Atwood 12 and 8 kg, speed after 1.5 s | 2.943 m/s | −0.00% | −0.00% |
| 2:1 block and tackle | 2.80286 m/s | −0.00% | −0.00% |
| slider with 30 N friction, after 1 s | 6.81 m/s | −0.00% | −0.00% |
| door: motor 5 N m, after 0.5 s | 0.370188 rad/s | −0.00% | +0.54% |
| door stops from friction | 1.6208 rad | −0.04% | −0.87% |
| winch 0.5 m/s with 100 kg | 0.5 m/s | −0.02% | −0.02% |
| gears of 20 and 60 teeth | 6.42857 rad/s | −0.00% | −0.00% |
| weld breaks at | 500 N, 100 N m | +0.02% | +0.02% |
| sag of 11 m of rope over 10 m | 2.00301 m | +0.04% | +0.07% |
| 100 kg on a 12 mm rope, load 6366 times heavier than a link: stretch | ≤ 1–2% | 1.18% | 1.18% |
| 1 t on a 10 mm cable (18403 times): stretch | ≤ 1–2% | 0.25% | 0.25% |
| a 6 mm rope breaks at | 2628 N | +0.10% | +0.10% |
| friction around a round beam (Euler), μ = 0.3 | 0.3 | 0.292–0.312 | same |
| without friction over a sharp edge, 40 against 20 kg | 3.27 m/s² | **−11.4%** | −11.4% |
| 100 kg tied into the middle of a rope: tension | 1558 N | +0.13% | not measured |
| 30, 60, 144 frames/s (3 s of swinging) | the same | difference 0 | not measured |
| sixteen ropes, repeat and 8 threads | bit for bit | yes | not measured |

Cost on one core, per 1/60 s frame:

| what | target | got |
|---|---|---|
| 10 towers (Ph2), before and after, best of 6 alternating runs | no more than +10% dearer | 1.065 → 1.056 ms (−1%) |
| 10 people (Ph2), the same way | no more than +10% dearer | 1.271 → 1.308 ms (+3%) |
| hanging ropes, per 150 bodies | 0.5 ms | 0.46–0.49 ms, only just |
| **ropes stretched over a beam, per 150 bodies** | 0.5 ms | **0.69–0.70 ms, did not fit** |
| everything asleep, 434 bodies | 0 | 0.03 ms |
| memory allocations per step after warm-up | 0 | 0 |

The `phys_rigid` numbers (the human doll included), except the milliseconds, matched the
original ones to the last digit.

## Rounds: before → after

1. **A rope on an edge and on impact.** It sank into an edge by 45 mm → 0. Two things
   colliding with slack between them: energy grew 4.6 times → 1.000.
   Out of 420 collisions 2 explosions and 3 false breaks → 0 and 0.
2. **Cost.** Hanging 4640 → about 1680 thousand cycles; over a beam 7919 → 3800–4370.
   A kilometre from the origin it never fell asleep → falls asleep within 2 s.
3. **Looks.** On a box the rope stood in an arch → it lies along the edges. A load
   tied into the middle sped up to 782 m/s → it holds with a gap of 1.7 mm.
   A box on a rope did not fall asleep → 1.6 s.
4. **A fresh review by other eyes**: 15 proven defects, all fixed and
   rechecked by the programs that found them. The main ones: removing a body with
   several joints corrupted the lists; after a box was removed a rope acted
   on another joint with the same number; a switched-off spring kept pushing;
   a servo on two free bodies swung at 3.97 Hz instead of 2; a rope of zero
   length crashed the program; a weak motor fell asleep before getting up to speed. Tests
   were set up for most of them (`odds and ends`, `tied into the middle`).

5. **Knots in the middle of a rope** appeared after the snapshot the review looked at,
   so I checked them with random actions: tying, letting go, cutting,
   removing boxes. Found: on tying, the rope split into two groups, and
   if the group with its start went first, the solution was computed from the previous
   step's matrix: a piece flew off at 108 km/s. Now a rope with knots is one group and
   is divided only where it has broken. Also: the number of a removed knot could go to
   the neighbouring one, and the rope counted it twice. Now: 96 runs, 1074 knots, the
   lists are intact, in the test with unbroken ropes nothing faster than 39 m/s.

6. **A jerk after `untieRope` on the merged tree: 124.5 → 22.7 m/s** (limit 45).
   Links next to a tied box do not collide with it. The knot was untied —
   the rope was left inside a 64 kg box. Deep contacts of such a link were released
   ("passes through"), but at the point where its axis crosses a face the depth is always
   exactly the radius, and it counted as an ordinary support. Two neighbouring links were
   pushed out through opposite faces, the pull grew from 2 to 151 kN in two steps and went
   into velocity. Now all the contacts of a pair decide "through" together (`layChains`).
   The merge did not introduce the bug, it only led a case onto it: in 368 other
   seeds, 7 flew faster than 45 m/s before the merge, 12 after it, 5 now.
   Along the way `onRope` recognises all links (`RigidBody::ropePiece`), both the end ones
   and the cut-off ones: before, those went by the fast path of solid and rubbed like cloth.
   Test: "a crate run through by a tight rope" (on the old code 33.7 m/s, 290 kN).

## What the frames show

`build_phys/shots/joint_*.png`, to take again: `node tools/phys/shots.js <scene>`.

| scene | good | bad |
|---|---|---|
| `joint_rope` | the rope hugs a box, sags between posts, the swing hangs | the coil of chain collapses into one ring: the rope passes through itself |
| `joint_close` | the same up close | |
| `joint_hang` | chain, lamp, swing, seesaw plank | after 40 s the lamp still swings by 0.33 m |
| `joint_crane` | a ball on a cable breaks through a wall | the wall comes down in places, the upper bricks hang on their neighbours |
| `joint_works` | springs, lift, pulley, winch, gears | |
| `joint_door` | the door with friction stays put, with the closer it shuts | |
| `joint_weld` | the shelf tears off at about the eighth box | |
| `joint_tow` | the tug goes around a post, the weak rope breaks | the load on the weak rope is partly off the edge of the frame |
| `joint_tied` | a plank bridge holds an 80 kg box, a garland, a doll hangs by its arm | under the box the planks stand at an angle, there is a gap between them |

## What did not work out and what not to do

- A rope stretched over a beam is dearer than the target: 0.70 ms instead of 0.5 per
  150 bodies.
- Over a sharp edge without friction a rope goes 11% slower: a link does not bend.
  There is sometimes a hump of half a link before the edge. On a round beam take `link` no
  more than a third of its radius.
- A rope does not collide with itself: there are no knots or coils.
- A rope pressed by two bodies gives way: they will close up tight.
- A heavy load on a rope swings for a long time and therefore does not sleep for a long
  time (the bridge — 18 s).
- A light gear with a heavy rack takes 20–40 ms to get up to speed.
- A box through which a tight rope has passed can get stuck on it, stretching it
  to 30 kN. In a sweep of random knots 5 seeds of 368 give a jerk of 50–77 m/s.
  I tried also not pushing links butted end-on into a face: a pull of 23 kN instead of 31,
  but speeds of 7.7 m/s instead of 4.4, so I did not take it.
- Known red since `owed` came in (2026-12-24): "a crate run through by a tight
  rope", 15.1 m/s against 7.3. One position of 60 (number 3, a chain): a link pops
  out of the crate's side and is slower than the bound again within four steps; the
  crate stays under 1 m/s. `owed` is counted right in every place the rope asks
  for a gap, so no simple cause was found. The bound stays.
- A rope breaks with real recoil: a thick cable under hundreds of kN lashes
  at 100 m/s and faster, once I saw 489 m/s for one step.
- A rope to a **kinematic** body does not let the load fall asleep: `World.cpp`,
  `solveIsland`, every step wakes groups that have no awake ones. Tie to the world (`-1`)
  or to a fixed body.
- Do not hang anything heavy on rope pieces with `jointBall`: it will fly apart.
  That is what `tieRope` is for.

## Wiring

### Calls

```cpp
RigidSet& rs = world.rigids();

// A lamp on a wire; a rope between a post and a crate.
Rope r = makeRope(rs, ropeSpec(RopeKind::Wire, 0.008f), { hook }, { lampTop, lamp });
Rope t = makeRope(rs, ropeSpec(RopeKind::Rope, 0.024f), { post }, { cratePoint, crate }, 5.0f);

// Every frame: draw as a tube of radius r.spec.radius. starts - the starts of the parts.
ropePoints(rs, r, points, starts);

// A hand grabbed the rope `at` metres from its start and let go.
int knot = tieRope(rs, t, at, handBody);        // -1: it did not work
if (knot >= 0) untieRope(rs, t, knot);

cutRope(rs, t, at);                             // a shot, a knife
removeRope(rs, t);                              // remove altogether

// A door: friction, closer, motor.
int d = jointHinge(rs, door, -1, hingePoint, Vec3(0, 1, 0), 0.0f, 1.9f);
jointFriction(rs, d, 3.0f);                     // N m
jointServo(rs, d, 0.0f, 0.5f, 1.0f, 40.0f);     // target, Hz, damping, limit N m

// A welded shelf: 500 N, 100 N m.
int w = jointWeld(rs, shelf, -1, at, 500.0f, 100.0f);
rs.joint(w).user = shelfId;

// After PhysWorld::step, once a frame.
for (const JointEvent& e : rs.jointEvents()) onBroken(e.user, e.at, e.force);
rs.clearJointEvents();
```

- The attachment point must be on the surface of the thing, not inside it.
- Before removing a thing tied into the middle, call `untieRope`: otherwise
  the rope will break at that place.
- A broken joint keeps its number until `removeJoint`. After `removeJoint` and
  `removeBody` the number goes to the next one: do not keep it beyond that.
- `cutRope` on a rope of one piece unties its near end.
- If you changed joint fields by hand, call `wakeJoint`.
- A wire that cannot be reached: only `ropeCurve`, without physics.
- A crane cable that winds up: `jointWinch`, draw it straight or with `ropeCurve`.

### Edits in other people's places

`World.cpp`:
1. `buildIslands`, before "Collect islands": `unitOf` and the loop over `tieCount()` —
   groups on one rope get into one island.
2. `solveIsland`: `solveJoints(..., true, &contacts)`.
3. `stepOnce`, right after `m_jobs.forEach`: `m_rigid.settleJoints();` — breaks
   and group separation from the main thread.

`Rigid.cpp`, the contact side (the owner is solid): `clear`, `newGroup` (takes
freed groups), `addBody` (three lines of sizes), `removeBody` →
`bodyGone`, `solveContacts` (the line `if (c.held)`), `endGroup` (`pieceRests` and
`jointsBusy`). `Rigid.h`: the `RigidBody::ropePiece` flag, set by `makeRope`.

### `RigidBody::owed` (body-core)

Counted everywhere the joint point is computed: `jointPose`, `prepareAxis` (`Distance`,
`Pulley`), `holds`, `sweepChain`; `gapOf` takes it from `gapNow`. A new place that subtracts
two `x` must also add the difference of `owed`.

### A rope to a car's soft lattice (a proposal, no code, not checked)

**First, without solver edits.** The eye is a small kinematic body.
In `PhysStepHook::beforeStep`:
1. take the position and velocity of the eye from the lattice nodes around the towing hook
   (the average over 3–4 nodes);
2. the rope is tied to the eye with an ordinary `makeRope`;
3. hand the force from the previous step (`joint(k).accP / h` of the rope's end joint,
   with the sign "from the rope on the hook") out to these nodes via
   `SoftBody::addForce`; while the lattice is asleep and the chassis carries the car —
   push the chassis with the same force.

The force lags by one step, 1/240 s. For the car as a whole that is little (the rope
swings it at ~10 rad/s, 0.04 rad per step), but for a single 5 kg node it is already a lot
(~0.5 rad), so several nodes are needed, and the energy on a jerk has to be checked.
A kinematic eye does not let things sleep: for a standing car make it fixed.

**If the hook has to be ripped out bodily** — a joint straight to a node: a `Joint` has a
node (`SoftBody*`, number) as its second side, it enters the last link with the node's
mass, and `buildIslands` unites the lattice and the rope. This is an edit of `World.*` and
of the phase order (the lattice's `predict` comes before the joints), to be done together
with the owner of the cars.

## Noticed along the way, did not fix

- `World.h`: `maxStepsPerFrame = 6`, while 30 frames/s need 8 steps. Below 40
  frames/s physics runs slower than time: at 30 — at 75% speed.
- `collideCapsuleBox`: if the capsule's axis crosses an edge of the box, two points with
  the normals of different faces are returned. The rope works around this on its side.
- Very small numbers (denormals) noticeably slow down `integrateVelocities`; it is worth
  turning on FTZ/DAZ in the `JobPool` threads.

## Tests

```
node tools/phys/ctest.js phys_joints --wx
node tools/phys/ctest.js phys_joints_rope --wx      # or with a part number 1..12
node tools/phys/suite.js --jobs 3 --wx
```
