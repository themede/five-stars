# solid: shapes, contact, queries

Branch `claude/phys-solid-c20401`. Files: `src/phys/Rigid.*` (except joints),
`Collide.*`, `Static.*`, new `Hull.*` and `Query.*`; tests `tests/phys_solid_*.cpp`;
scenes `tests/view/solid.inl`.

There is no one else's code here. The methods are well known: separating axes, face by
face clipping, stepping by distance to touch, rotation by angular momentum.

## Goal and what was got

Numbers from one machine, one core, unless said otherwise. "Frame" = 1/60 s.

| Goal | Got | Checked by |
| --- | --- | --- |
| Convex hull: volume, centre, inertia | agrees with the handbook for box, cylinder, tetrahedron, cone; 200 random clouds without violations; up to 32 vertices | `phys_solid_hull` |
| Hull against everything | 10,000 random pairs of each kind: the way out is no longer than the best from a full search of axes; separated bodies never "touch" | `phys_solid_touch` |
| No more than 4 points, and they do not jump | a thing of any kind on any support stands, sleeps, does not creep without sleep | `phys_solid_touch` |
| Several shapes on a body | table, bracket, hammer: mass, centre, inertia by the parallel axis theorem; stools stand on each other | `phys_solid_hull`, `_heap` |
| Old single-shape bodies as before | `phys_rigid`, `phys_collide`, `phys_city` green without changing bounds. One difference is deliberate, see "What changed for old bodies" | the same |
| Friction and bounce by material pair | the angle where sliding starts within 0.5° of the table, bounce height within 8 mm of e²h | `phys_solid_heap` |
| Tower of 20, pyramid of 10 rows, heap of 150 | stand and sleep; the tower falls asleep in 0.56 s, the heap in 3.8–4.9 s (4 seeds), creep no more than 0.6 mm | `phys_solid_heap` |
| Heavy on light | 50:1: overlap 2.7 mm, the column settled by 10.4 mm, did not come apart | `phys_solid_heap` |
| A 3 cm shard does not fly through | 40, 100, 300 m/s, five targets, 67,500 extra shots on three seeds: 0 went through | `phys_solid_fast` |
| and does not bounce off air at an edge | 0 of 800 onto a wall, 4–12 mm from the edge | `phys_solid_fast` |
| A hit creates no energy | no more than 1% on each kind of target | `phys_solid_fast` |
| A 2 m plank does not sink an end into the floor | worst corner 3.8 mm over 4800 throws (4 seeds) | `phys_solid_throw` |
| A ball slows by rolling | 0.379 m/s² at 1.5–25 m/s, calculated 0.379 | `phys_solid_throw` |
| Mesh seams are not edges | a crate over 768 triangles: 1.633 m without a hop, as on a single box | `phys_solid_mesh` |
| Ray, sweep, volume | match brute force over all things; 200,000 rays into a mesh with no gaps | `phys_solid_query` |
| Hundreds of queries per frame | 500 bodies: `refresh` 0.06 ms, 300 rays of 80 m 0.30, 100 sweeps 0.06, 10 volumes 0.02 | `phys_solid_query` |
| Memory | a step and queries allocate nothing after warm-up; a body driving down the street too (118 → 0 per half second) | `_heap`, `_query`, a one-off measurement |
| 1 km from the origin | shards, planks, ball, queries, seams as at the origin. Heaps sleep after 3.9–5.3 s, woken ones creep up to 0.25 mm in 5 s; the tower of 20 jitters at 0.0015 m/s, as at the origin | `phys_solid_far` |
| Ph2 cost no more than +10% | people 1.263 → 1.307 ms, towers 1.043 → 1.071, 150 boxes 1.669 → 1.704 (+2–3%) | best of 6 alternating runs of old and new code |
| **150 moving within 0.5 ms** | **half met**: scattered over 50 places on 4 threads 0.46 ms (on one 1.59), in 10 heaps 0.72; **one solid heap does not fit**: 2.7–3.3 ms, a mixed one in a pit 4.1, and threads do not help | a one-off measurement, median of 120 frames |

## Rounds: was → became

1. **Points and seams.** A crate over a floor of triangles: 0.343 m with a 53.7 mm hop →
   1.633 m without a hop. Points jumped between corners, the heap did not sleep → 16
   heaps of 16 fell asleep.
2. **Cost.** A hull–box pair 3.1 → 1.1 us, hull–hull 6.8 → 3.9 us;
   a sleeping heap 0.216 → 0.019 ms.
3. **Shards.** Through: up to 66 of 900 → 0; hit energy +37–45% → no more than 1%;
   bouncing off air at an edge → 0 of 800.
4. **Plank and ball** (complaints from props). Worst plank sinking 294 → 3.8 mm. A ball
   at 12 m/s did not slow down at all → 0.379 m/s². The cause with the ball: the contact
   point spun with the skin, and the solver thought the ball was in the air.
5. **A fresh review** (a separate agent, seeing the code for the first time, ten findings
   with probes). Eight are fixed, each has a check in `phys_solid_life`, except the last:
   * shards froze on an edge: up to 94 of 100 on grass → 0. The rolling arm from the
     table (4–20 mm) held small bits like a ball; for things with corners it is now no
     more than 2% of the thickness;
   * a new body in a freed slot received the old one's hit: 819 m/s instead of 17 → 18.2;
   * a fence of 100 pickets fell through a slab (points beyond 96 were not counted) → lies,
     goes no deeper than 0.4 mm; four pallets of 20 boards: tilt 1.1° and no sleep → 0°,
     asleep;
   * a kinematic wall passed through sleepers → pushes; on a standing platform no one
     fell asleep → they sleep; a platform on its own did not move at its velocity → moves;
   * the support was removed, the sleeper hung in the air → falls;
   * force on a sleeper piled up and fired all at once: 1.23 m/s → 0;
   * `kinematic` after `makeBody` gave a falling platform → stands;
   * a 1 cm little box spun 94 times slower than it should → by the formula (a one-off
     measurement).

   Not fixed: terrain under a box in queries, and groups of removed bodies (see below).
6. **`owed` in the solver**, after all four branches were merged. Seven red lines of
   `phys_solid_far` → one (the tower at 0.0105 m/s against a bound of 0.005) → none: two bodies are
   now measured from each other together with `owed`, not only the gap between them, and the tower jitters at 0.0015.

Tried and undone: contact twice as stiff, 240 Hz instead of 120 (the tower settles by
2.1 mm instead of 8.4, but tall stacks jitter at 0.05–0.1 m/s and the pyramid creeps by
36 mm); depth weight of 100 × patch size when picking four points (the heap did not fall
asleep, creep 92 mm; min(50, 400 × size) was taken).

## What the frames show

`node tools\phys\shots.js <scene>`, the sheet is in `build_phys\shots\<scene>.png`.

| Scene | Seen | Bad |
| --- | --- | --- |
| `solid_heap` | 150 things of six kinds settle into a heap, after 6 s all sleep | noticed nothing |
| `solid_stacks` | tower, pyramid, barrels, stools, 100 kg on a column of crates; asleep by 3.9 s | noticed nothing |
| `solid_fall` | an 80 kg ball knocks out the side of a pyramid, the top falls | for about a second the top comes down **as one piece**, without scattering. It has almost no support at that moment, so it looks plausible, but the eye catches on it |
| `solid_slide` | a slab at 32°: brick and rubber hold, ice, glass, steel, wood slide off | noticed nothing |
| `solid_burst` | 90 shards at 100 m/s in a closed room, 0 got outside | little is visible in two frames: the shards are small |
| `solid_query` | marks lie on surfaces, normals point outwards | noticed nothing |

## What changed for old bodies

* A ball or capsule **behind** a one-sided triangle and to the side of it, without
  touching, no longer gets a contact. Previously such a ball bounced off air at the edge
  of a mesh.
* Fast rotation (from 2 rad/s) goes by angular momentum: over 4 s of free flight energy
  holds within 2.2%, momentum within 1%.
* A fast ball slows by rolling (round 4).
* A long thin thing, while spinning, searches for contacts every sub step. This costs
  only the group that has it.

## What did not work out and known weaknesses

* **The 0.5 ms budget for 150** in one solid heap is not reached. 2.4 of 4.1 ms of a
  mixed heap goes into searching for contacts; the rest (solver, pairs) is about 1.8 ms,
  so remembering contacts of resting pairs will not by itself save the budget. One heap =
  one island = one core. Sleep saves it: after 4–5 s the heap costs 0.02 ms.
* A box and a hull see **terrain** only under their corners, both in the solver and in
  queries: a 1 m hump under a 2 m slab is not noticed. A ball and a capsule see it.
  Recorded in `Query.h`.
* The **wheel** from `car/base` remains a ball towards other bodies and in queries. It did
  not come cheap: it needs its own hull for every size.
* A sheet 0.2 mm thick and 2 m long can lose up to 4% of its outline when the hull is
  built.
* Two boxes, and anything that meets a triangle, may fail to see a corner-to-corner
  meeting in advance.
* A plank fallen onto the **joint of two pieces** of one composite slab: the nearest
  place there is edge to edge, one point, and the other end is caught a step later.
  12–20 mm for one step of 1/240 s, 3 throws out of 2400. A slab of one piece holds
  1.7 mm.
* Thick triangles have sharp corners, not rounded ones.
* Without damping in joints a hanging arm or leg never falls asleep (for joints).
* 30 fps: `maxStepsPerFrame = 6` is too few, the world runs at 3/4 speed. It needs 8.
  The file is not mine.

## Wiring

### Make a thing

```cpp
RigidBody b;
if (makeBody(def, pos, rot, b)) {            // Hull.h; PropDef, PropPiece or ShapeIn[]
    b.layer = ...; b.collideMask = ...; b.v = ...;
    const int i = world.rigids().addBody(b);
}
```

* Mass, centre and principal axes are computed automatically. Own mass: overwrite
  `invMass`, `invI` after `makeBody` (the body is already in principal axes).
* **Draw the mesh by `b.modelPos()`, `b.modelRot()`**, not by `b.x`, `b.q`. To move a
  thing: `b.placeModel(pos, rot)`.
* A single box, ball or capsule remains a simple body. A hull or several shapes:
  `shape == Compound`, the list is in `b.shapes->list`, each has `c`, `q`, `material`,
  `piece`.
* `makeBody` returns `false` if there is no volume (a flat shard, fewer than 4 points).

### Ask the world

```cpp
PhysQuery q;                                  // one per world, keep it
q.refresh(world.statics(), world.rigids());   // once per frame, after world.step()
QueryFilter f; f.ignoreGroup = shooterGroup;
QueryHit h;
if (q.ray(eye, eye + look * 200.0f, f, h)) ...            // bullet, gaze
q.rayAll(a, b, f, hits, max);                             // piercing through
q.sweep(PhysQuery::capsule(lo, hi, r), at, way, f, h);    // character step, camera
q.overlap(PhysQuery::ball(3.0f), at, f, hits, max);       // blast, what is within reach
```

After `refresh` and until the next step you can ask from any threads. Soft bodies (car
bodies, tyres) are not in the answers. A body added after `refresh` is not found.

### Read a hit

In `RigidContact`: `sumN` (N·s along the normal over the outer step), `sumT` (friction,
on body `a`), `pieceA`/`pieceB` (who exactly), `matA`/`matB`, `hit` (a fast body, carries
no warm start), `vn0` < 0 (closing speed). The fields props relies on are not renamed.

### Rules that are easy to forget

* **Removed statics** (`StaticWorld::disable`, `removeCell`): call
  `rigids().wakeIn(lo, hi)`, otherwise whatever slept on it will hang. `removeBody` wakes
  the neighbours by itself.
* **A kinematic body** (lift, door): set `v` and `w`. If you also set `x`, the velocity
  must correspond to it: without it the body passes through things instead of pushing.
* A force on a sleeper is not stored and does not wake it: a strong wind must call
  `wakeGroup`.

### To the neighbours

* **props**: material pairs are on: `material` non-zero on both sides → `physFriction`,
  `physRestitution`. Replace `physRay` and `physRayBody` with `PhysQuery::ray`. Plank and
  ball are fixed (round 4).
* **break**: the piece number in the contact, normal and tangential impulse per step, own
  mass exist.
* **joints**: checked `collideCapsuleBox` with two disputing normals on a stick of
  r 1.5 cm, 300 throws onto the edge of a table and a crate: worst 6.4 mm, all fall
  asleep. Did not fix; for a thinner rope it stays as you have it.

### At merge (for the lead)

`car/base` with the wheel is already merged in here. The gyroscopic step of the wheel is
replaced by the general rotation by angular momentum; `veh_parts` is green. The "goal"
lines in `phys_car` and `veh_contact` match a clean `car/base` to the last digit.

1. `RigidBody::owed` is already here, with the name and meaning of body-core in main. When merging with main keep our
   side in `integratePositions` and `jointPose`: it does the same plus `farStep`. On top of
   main: `gapNow`, `pairContacts`, `addContact` (`rb`, `gap0`), the last argument of `rigidShapeAt`,
   and in `Constraint.cpp` `prepareAxis`, `holds`, `sweepChain`. Check: `phys_solid_far`.
2. `World.cpp`, `buildIslands`: four lines, sleepers outside the bounds of everything
   awake are skipped. Without them a sleeping heap costs 0.216 ms instead of 0.019. And
   the line `dropLoads()` in `stepOnce` after the islands are solved.
3. `tests/phys_view.cpp`: drawing of hulls, compound bodies and triangles; props has
   three lines of its own there too.
4. **Groups of removed bodies** are not returned to circulation here: 100,000 shards born
   and removed leave 100,000 groups, and a frame where nothing moves costs 0.315 ms. The
   joints session has already fixed this (`m_freeGroups`), I am not adding a second one.
   Check after merge.
5. Add `Query.cpp` to the game build and to the `src` lists of the tests that call it.
