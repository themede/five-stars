# Ph10: breakable things (session break, 2026-12-24)

Files: `src/phys/PropDef.*` (what a prop is, its weight, text, catalogue), `BreakNet.*`
(where the load goes), `Shatter.*` (what a piece falls apart into), `Break.*` (all of it
together, lives in the world). Tests `tests/phys_break_*.cpp`, scenes `tests/view/breaks.inl`.

## How it works

A prop has no "health". There are pieces (a plank, a post, a brick) and bonds (nails, a
tenon, a seam, a post in the ground), each bond has its own strength in pull-off, shear and
bending and its own work of fracture in joules. When something runs into a prop:

1. **Impact.** One step before contact, a single common inelastic impact of everyone who
   touches each other is computed (the car, behind it a plank, behind that a rail): what
   the impulses would be if the prop did not give way, and how much energy that would eat.
2. **Load.** The impulses spread over pieces and bonds, as over a frame, and every nail
   gets its own pull-off, shear and bending.
3. **The weakest gives** and takes its energy out of the impact: a nail came out, a hinge
   bent, a plank snapped where the bending is greater. The load goes around, the next one
   gives, and so on until the energy runs out.
4. Whoever hit loses exactly as much as was eaten. Everything no longer held by anything
   goes off as a separate body with its own mass, inertia, velocity and rotation.

That is why a fence is never a "wall for one step": how much it costs a car comes out of
the nails and planks. A constant load (a person on a table, a plank on a single nail, a
cable) goes the same way, only instead of energy it has a force.

An intact prop on the ground is several static boxes and zero cost. An intact loose one is
a single body. A bond with the word `hangs`, once bent, becomes a hinge: a rail hangs on
the neighbouring post, a door without a latch swings open.

## The `phys_break 1` text

```
phys_break 1
prop door                 name
material wood             for the pieces below, until changed
hollow 0.8                share of air inside (how it floats)
leak 0.002                m² of gaps through which water gets in
shell box ...             what the prop collides with while intact (a crate has one box instead of 28 planks)
piece <n> <name> box   <centre> <half sizes> [quaternion]   mass <kg|auto> [material <m>] [laminated]
                sphere <centre> <radius> | capsule <centre> <radius> <half length> [quaternion] | hull <n> <vertices>
shape <n> box ...         one more shape of the same piece
bond <a> <b|ground> at <point> normal <normal> area <m²> strength <J>
                [tension <N>] [shear <N>] [moment <N m>] [hangs]
```

Differences from PLAN 5.3. `strength` is energy in joules, as there. `shear` is not joules
but newtons, and next to it stand `tension` and `moment`: energy alone is not enough to
decide what gives first. A nail is weak in pull-off but eats a lot of work; glue is the
opposite. Whatever is not written is taken from the material and the area.

`propCheck` checks sizes and names, every bond on both its pieces, connectivity to the
ground, pieces inside one another, mass against density (10%) and, if the mesh volume is
given, the volume of the pieces against it (3%). `propRead` does not accept `nan`, negative
sizes, a zero quaternion and extra words at the end of a line, names have no spaces. A
capsule is along its Y.

The catalogue, `propBuild("name")`, the list is in `propNames()`:

| prop | pieces | bonds | kg | | prop | pieces | bonds | kg |
|---|---|---|---|---|---|---|---|---|
| crate | 28 | 56 | 13.9 | | cardboard_box | 6 | 12 | 0.5 |
| fence_bay | 20 | 53 | 72.4 | | plastic_barrier | 1 | 0 | 10.0 |
| fence_run (10 bays) | 191 | 521 | 608 | | brick_wall | 78 | 204 | 320 |
| picket_fence | 17 | 32 | 21.8 | | concrete_block | 1 | 0 | 1988 |
| bench | 10 | 27 | 76.7 | | pallet | 20 | 33 | 22.6 |
| chair | 11 | 16 | 6.1 | | window, window_tempered | 5 | 16 | 18.1 |
| table | 9 | 16 | 25.1 | | window_laminated | 5 | 16 | 24.5 |
| door | 7 | 18 | 25.5 | | | | | |

## Target and what was got

The numbers are from my branch; in brackets the same in the combined copy, into which the
solid, joints and props branches are merged. Where it is a series, it is the average over
six run-ins offset by a palm's width.

| target | got |
|---|---|
| 1.35 t at 30 km/h through a fence bay loses 5-20% of speed | from the plank side 6.4% (7.1%), from the rail side 5.1% (5.6%), at most 8.1% (9.0%). This is at the very bottom of the target |
| nothing breakable stops you dead | 320 run-ins into five props (4-30 m/s, offset ±0.75 m, turn ±0.15): none loses more than 30% in one step, at most 21% (23%) against the wall at 4 m/s. Was 49 of 320 |
| the bay flies apart into planks and posts | 32-35 pieces: planks, rails, splinters |
| a bench flies apart but withstands a fist | the fist did nothing; from a car 24 parts, the car loses 7.5% |
| a concrete block stops you | the car body stood 1.1 m short of the middle of the block; through `sweep()` it pushes it by 0.66 m and stops, the nose not inside (was 2.2-3.4 m right through) |
| everything asleep after 10 s, nothing under the ground | 0 awake; the lowest corner is 0-2 mm below ground |
| momentum and rotation are conserved | a cannonball into a flying crate: momentum to within 0.05%, rotation to within 0.23% |
| no extra energy | at most 0.8 J per step (4.6; once 27 J out of 112 kJ, see "Merge") |
| what flies and rides does not "sleep" | a crate on a lift and on a cart for 8 s: lagged by 0-9 cm, broken in the air it falls |
| a person is not a car | 80 kg at walking pace: fence, door, chair intact; 1500 kg running: breaks them |
| bullet 8 g, 850 m/s | a plank takes 152 J, a door 160, concrete all of it; nothing falls off, glass breaks |
| mass is conserved | to within 0.2% |
| a pulled-out post leaves the rails hanging | after a 3.7 kN jerk 30 rails of 30 stand; a post knocked out completely: its two bays fall, sometimes with the neighbouring one, the fence stands beyond that |
| a table without two legs falls | the edge of the top from 0.72 m to 0.03 m |
| 30, 60, 144 frames and 1 km out | speed loss 7.5 / 7.9 / 7.9%; a kilometre out 8.08% against 8.12% here |
| pool of 512, small stuff fades out, large stays, far goes away | checked with a pool of 48: no more than 48, no splinters after 7 s, 18 large ones stayed, those 80 m behind your back were removed |
| save and load | all pieces in place to within 0.1 µm; half a record is not accepted and spoils nothing |
| sleeping ones cost nothing | 100 untouched props: 0 ms |
| 150 moving within 0.5 ms per frame | my hooks: debris of a ten-bay run 0.31 ms (0.19). **The whole step with the solver is more**: 150 falling crates 1.1 ms per frame, 150 chairs 14 ms, and with `Hull.h` after the merge 1.3 ms |
| the most expensive step | a run into a fence 2.9-3.1 ms (3.5-4.5), a wall 6-9 ms, 60 windows in one step 9-14 ms (22-31) |
| no memory allocations in a warmed-up step | 0 over 240 steps, while nothing is breaking |

## Rounds: before → after

1. **Cost of an impact.** The most expensive step of a run into the fence 19.7 ms → 2.8 ms,
   debris 0.30 → 0.06 ms per step. The bond network is solved over the nearby pieces (32
   instead of all), the matrix is ordered, a prop that held is not recomputed for 6 steps
   in a row, the coarse pass ends earlier.
2. **Rest.** Heaps stirred "for 8 s or endlessly" → asleep after 2-5 s. The pose of a
   bonded heap was taken from one body and crept away; now from all bodies at once. A heap
   whose energy per kilogram stays small for a second falls asleep as a whole. The lowest
   corner under the ground 25-37 mm → 0-2 mm: a piece that has fallen asleep is once laid
   down by its real corners.
3. **Extra energy.** A strong hit on a post scattered planks 200 m: the velocity of a
   heap was computed with a "paper" inertia instead of the inertia of the bodies, and every
   step spun it up by a tenth. Now: the gain per step is less than 1 J. At the time I also
   decided that this had cured the dead stops too. That was wrong, see round 5.
4. **Looks.** Tempered glass fell as 13 cm tiles → a web of cracks in the frame and a
   scatter of 12 mm crumbs on the ground (the physics is the same, 30 lumps).

5. **A fresh review** (a separate reader ran their own probes, found 15 places). Fixed:
   * dead stop: 49 of 320 → 0. A prop that had held against one hit did not notice others
     for 6 steps; now only the same hit on the same pieces is skipped. Ball of 800 kg:
     1 of 32 → 0, among the bricks it did not get into the list of 14 neighbours, now the
     strongest go first;
   * beyond 20 hits per step the rest was a wall: 20 windows of 60 intact → 0;
   * broken things fell asleep in the air and on a lift → only what lies on something
     stationary falls asleep;
   * a walking capsule counted as 1500 kg → 80 kg, or whatever `massOf` says;
   * `sweep()` let you through the block → it returns `push`;
   * other walls after a cell unload were taken for its own, two props with the same name
     for one, `nan` gave bodies nowhere, a bullet split a two-tonne block, an overloaded
     shelf hung until touched, `Held` showered every step.

6. **After the merge** (three red lines on `car/base`). The causes:
   * **One group for two.** `RigidSet` now hands emptied groups out again by itself, and
     Break handed them out too, from a store of its own. Two fragments got one number,
     stopped colliding, sank into each other, and were squeezed apart when the numbers
     parted: 7.37 J in a step. The store is gone;
   * **the halves of a snapped board began 2-6 cm inside each other**: the box of a part
     went to the tips of its splinters. Now it ends where the board is whole across. Pairs
     deeper than 1 cm at birth, 40 run-ins: 614 with boxes to the middle of the splinters,
     101 now;
   * **a blow gave more than it took**, up to 37 J: it was worked out as if those behind
     had already leaned on those in front. Now it is held to the share that adds nothing;
   * **debris bounced like balls**: a body with a material reads `RigidBody::bounce`, not
     `restitution`, so the shares 0.3 and 0.6 were lost. A 250 kg ram at 30 m/s, 20
     places: pieces faster than the ram a second later 3 → 0;
   * **the kilometre was chance.** One run varies by 14%, so the ratio of two means of
     eight by 7%, against a bound of 8%. The bound is the same, the runs are 200 a side:
     1.005;
   * **cost**: boards that are far away are left out by their bounds, and weighing what
     still stands waits up to 12 steps while blows fall. Before the bounce fix, old and new
     builds in turn, four times each: step 3.8-4.3 → 3.3-3.8 ms, frame 6.4-7.2 → 4.3-5.0;
   * "a ram, a fence, a pane" was one run, and the pane does not always break (75 of 90
     before, 59 of 90 after). Now nine runs, five have to.

### Round 7: boards instead of panels (stopped unfinished, do not merge as it is)

A blow is now over in v / 8 mm: until then the mass of each piece holds it where it is
(`Job::quick`, `rest` in `BreakNet::build`), so the nails give where the car hits and not by
the posts. `brk_run` before: whole clean panels lying flat. After: single boards, snapped
rails, torn edges; one bay next to the breach still lies down whole. The bay without its post (`brk_hang`) was not solved.

Red after this round, all green before it:

* `phys_break_rough`: 2 of 320 run-ins lose over 30% of the speed in one step, `fence_run` at
  4 m/s, 74% at the most.
* `phys_break_hits`, bench: 4 pieces awake after ten seconds, one 9.7 cm under the ground.
* `phys_break_ways`: 3 pieces awake at the end of one run.
* `phys_break_keep`: the step a car goes through a fence, 4.17 ms with a bound of 4.0.

Where to start: `pickNodes` reads `j.fast` before that turn has set it, so the first turn
always takes the big net. With 14 pieces at every speed the step was 3.55 ms, but 9 of 320
stopped short.

## What is bad

* **Energy is still added now and then.** Of 360 different run-ins into a fence, a bench and
  a picket fence 19 have a step that adds more than 5 J, 50 J at the most (before this round
  13 of 360, 107 J). In the runs looked into, Break's own hook added nothing: it came in the
  solver's step, in jammed heaps and among pieces on nails. Whose it is, is not proved. One
  line of `phys_break_ways` is red for it, 8.3 J at 20 m/s. It does not throw things: of 60
  run-ins at 30 km/h one piece lies beyond 40 m, none beyond 60.
* With its post knocked to pieces a bay may stay up on the nails of the next post without
  sagging: `brk_hang`. Before round 6 the bits of the post dragged both bays down.
* The loss on the fence from the rail side is 5.1%: below the middle of the target, no
  margin.
* 60 windows or a wall in one step give a peak of 6-14 ms (up to 31 ms in the common tree).
  An ordinary run into a fence is also 6 ms per frame in the heaviest frame.
* A fence run goes down farther than one would like: from a run into a post 2-5 bays of
  ten lie down (two the car takes out itself), head-on and at a slant, at 30 and 50 km/h.
  Beyond that the run stands.
* The plastic barrier is not torn by anything (1633 J only push it), a cardboard box under
  two tonnes does not crumple, the block sinks 21 cm into it: there is no denting here,
  only tearing.
* Room in `StaticWorld` is not returned after `remove` (`disable` does not free it): one
  box per piece of fence or wall, until the cell goes. `StaticWorld::remove` is needed.
* A crate from half a metre loses a plank in about one case out of eight.
* A standing prop cannot be moved, only `remove` and `add`.
* A prop number repeats when one slot has been occupied 65 thousand times.

## Frames

`node tools\phys\shots.js <scene>`, pictures in `build_phys\shots\`. I looked at all nine.
`brk_fence` the bay tears apart, the posts fall separately, some planks hang together as a
panel on the rails. `brk_run` a breach and the neighbours lying (the "worst step" line there
jumps from 3 to 60 ms for one and the same run: that is other load on the machine, a clean
run is 3.0 ms). `brk_bench` planks and legs. `brk_wall` fist-sized pieces and a strip of
masonry lying. `brk_glass` a spider web, crumbs, shards in the frame. `brk_drop` the crate
loses a plank, the pallet a block. `brk_hang` (before round 6) a post is pulled out, the bay hangs at a slant
on the neighbouring post, the table has fallen, the door has opened. `brk_block` the car is
standing, `brk_blast` the fence has flown apart, the table and crate are thrown away.

## Wiring (for the game session)

There is one world per game, it lives next to `PhysWorld`, declare it after it:

```cpp
pm::BreakWorld breaks;
breaks.init(physWorld, staticWorld);                       // installs itself as a step hook
uint32_t id = breaks.add(pm::propBuild("fence_run"), pos, rot, myIndex);
staticWorld.build();                                       // once after all the adds
// every frame, after physWorld.step(...)
breaks.frame(dt, camera.pos, camera.forward);
for (const pm::BreakEvent& e : breaks.events) { /* sound by e.mat and e.energy, dust by e.size, e.at, e.dir */ }
breaks.events.clear();
breaks.each([&](const pm::BreakView& v) { /* draw, see below */ });
```

| game event | call |
|---|---|
| a car that is a world body (`CarHybrid`) | nothing: the hook does it all |
| a car on its own chassis (`Chassis`, `barrierHit`) | before its step `breaks.sweep(mover, dt)`; take velocity and rotation back from `mover`, shift the position by `v dt + mover.push`. Remove the old `BreakableWorld` from `worldHit` |
| character, lift (kinematic body) | `breaks.massOf = [](int body) { return kg; }`; empty: 80 kg |
| fist, foot, bullet | `breaks.strike({at, dir, mass, speed, reach, stiffness})`; the answer is what is left of the bullet's speed. Lighter than 50 g and faster than 120 m/s makes a hole: event `Pierced`, the game draws the mark |
| explosion | `breaks.blast(at, impulse, radius)`, Pa·s at one metre. For a charge in kg from the props branch: `blastAt(tnt, 1.0f).impulse` |
| cable, winch | `breaks.pull(id, point, force)`: the force is constant, breaks until something comes away or the remainder holds |
| whose is this | `breaks.ofShape(shape)`, `breaks.ofBody(body)` |
| a prop from `PropWorld` | `breaks.adopt(def, body, pos, rot)` and `breaks.onTake = ...`: say `PropWorld::remove(h)` there; until it breaks the body is theirs, the pieces are ours |
| unloading a city cell | for every prop `save(id)`, then `remove(id)`, and only then `staticWorld.removeCell` (if done the other way round, others' things will not suffer, but the prop will be left without boxes) |
| loading | `add` the same prop at the same place, `staticWorld.build()`, `load(id, text)` |
| "put everything back" (G) | `remove(id)` and `add` again |

Drawing a `BreakView`: `v.whole` is a piece as it was made (a part of the mesh by the piece
name), `v.shard` is a fragment with corners and faces (`shardTriangles`), both in the prop's
axes `v.pos, v.rot`. `v.web` is the cracks as segments. `v.grain > 0`: instead of a fragment,
little cubes `shardCrumbs(shard, v.grain, v.apart, out)`. `v.show` goes from 1 to 0 while a
piece fades out.

Not allowed: calling `strike`, `sweep`, `blast`, `pull`, `add`, `remove` from inside a step
or from another thread; keeping pointers from a `BreakView` longer than a frame.

At least 8 steps per frame are needed for 30 fps to run at full speed (`maxStepsPerFrame`
in `World.h` is 6 now, joints and props write the same).

## Merge (for the lead)

* The solid, joints and props branches conflict over `Rigid.cpp`, `Rigid.h`, `World.cpp`,
  `PropDef.h`; everywhere "keep both sides" is right. Checked on a separate copy with solid
  f8c76ca, joints b29cb2f, props 3276d49 (branch commits later than these are not checked).
  With the earlier solid 692b16a the solver added 27 J per step after a 112 kJ hit, with
  f8c76ca that is gone. Of the seven break tests two lines there are red, I did not raise
  the thresholds:
  * `phys_break_hits`, "nothing flung off": a 0.52 kg half plank lies at 44 m with a
    threshold of 40. The car hits a 43 kg panel, the panel at 12 m/s hits the half plank,
    it goes off at 16.6 m/s and slides. That is a restitution of 0.3 twice in a row, extra
    energy 0.001 J;
  * `phys_break_keep`, the most expensive step of the run-in: 3.9-4.7 ms with a threshold
    of 4.0.
* `makeBody` from `Hull.h` is already called, mass and inertia are overwritten after it. The
  `PhysWorld::contacts()` journal works in the combined copy, but Break does not read it: it
  computes impacts itself before the solver step.
* Also in that copy tests that are not mine are red: `phys_props`, `phys_props_events`,
  `phys_props_push`, `phys_joints_rope`, `phys_solid_hull`, `phys_solid_far`: the branches
  disagree about the friction of a material pair and about densities.
* Conflicts with f8c76ca in `Rigid.*`, `World.*`, `phys_view.cpp`: both sides everywhere,
  except `endGroup`. There the loop is like this: a kinematic body through `carried`,
  `any = true`, then `pieceRests` for the chain links; after it both `jointsBusy` and
  `if (!any)`.
* When `Hull.h` is present, the fragments themselves become convex bodies and an intact
  prop a compound one (`PM_BREAK_COMPOUND` in `Break.cpp`); nothing needs switching. When
  `RigidSet::removeJoint` exists, removed hinges are really deleted, without it they lie
  dead.
* Not mine, did not fix: in `rigidSetMass` for a capsule the hemisphere term
  `0.375f * hl * r` should be `0.75f` (the transverse inertia is 5% less than the sum over
  20,000 discs).
* For solid: a 0.34 kg splinter pinched under a 53 kg panel drags it at 0.57 m/s, and this
  is hardly visible in the body velocities. Here Break itself puts such heaps to sleep.
