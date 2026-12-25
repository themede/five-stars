# Object physics: session plan

The user's task (24 December 2026): "a physics engine, like in Source". Understood as:
**a world where every thing behaves like a thing.** A crate can be pushed, picked up,
thrown, put on another crate, smashed; a plank floats, a steel cabinet sinks; a lamp
swings on a chain, a winch pulls, a seesaw tips; all of it from one material table and
one solver.

The solver is already our own (`docs/physics/PLAN.md`, `STATUS.md` Ph1–Ph3): impulses
with warm starting, islands, sleep, a tower of 10 boxes stands. **We take no one else's
code**: not from the Source SDK, not from leaks, not from other engines. Open papers and
talks are fine.

These are stages Ph10 and part of Ph11 of the physics plan, split into sessions. Cars
(`docs/vehicle/ROUNDS.md`) and the human body (`docs/body/PLAN.md` in the main folder)
are done by others.

## Do not overdo it (the user's decision, 2026-12-24)

The main thing is that destruction exists and looks real. We fix what the player sees,
hears, or where the game crashes and slows down. Accuracy that cannot be seen in the
frame we do not improve further, and we do not add new features without being asked. The
same goes for cars: `docs/vehicle/ROUNDS.md`, "What matters now".

## What is missing compared to Source

| What Source has | What we have | Who |
| --- | --- | --- |
| a body of convex pieces of any shape | ball, capsule, box, one shape per body | solid |
| large heaps and stacks, fast small things do not fly through a wall | a tower of 10; speculative contact only with statics, not tested on bullets and shards | solid |
| ray, shape sweep, "what is inside a volume" against moving bodies | ray against statics only | solid |
| rope, spring, slider, pulley, weld with strength, motor, winch | ball, hinge, cone, weld, universal; `breakForce` exists | joints |
| surface table: mass, friction, bounce, sound, effect | four scattered ones (`BreakMaterialInfo`, `SurfaceInfo`, `PartMaterial`, the friction number in a body); a shared one is set up, `PhysMaterial.*` | props |
| pick up, carry, throw; push with the body; stand on a moving thing | `LooseWorld` pushes boxes, they cannot be picked up | props |
| buoyancy by material and shape, blast wave, impact and sliding sounds | exists for the old debris, separately | props |
| a crate, fence, glass, barrel break into their own pieces | a health bar and random cubes (`Breakable`) | break |
| all of this in the game, with saving and a budget | the game does not call `PhysWorld` at all | game, after the first four |

## Who owns what

| Session | Own files |
| --- | --- |
| **solid**: shapes, contact, queries | `src/phys/Rigid.*` (except the joint functions), `Collide.*`, `Static.*`, new `Hull.*`, `Query.*`; `tests/phys_solid*.cpp`, `tests/phys_rigid.cpp`, `tests/phys_collide.cpp`, `tests/view/solid.inl`, `docs/physics/solid.md` |
| **joints**: connections | new `src/phys/Constraint.*`, `Rope.*`; in `Rigid.*` only `Joint`, `JointKind`, `JointPose`, `addJoint`, `jointPose` … `solveJoints`; `tests/phys_joints*.cpp`, `tests/view/joints.inl`, `docs/physics/joints.md` |
| **props**: things in the world and in the hands | `src/phys/PhysMaterial.*`, new `Prop.*`, `Hold.*`, `Pusher.*`, `Buoyancy.*`, `Blast.*`, `PhysEvents.*`; `tests/phys_props*.cpp`, `tests/phys_material.cpp`, `tests/view/props.inl`, `docs/physics/props.md` |
| **break**: breaks into pieces | `src/phys/PropDef.*`, new `Break.*`, `Shatter.*`; `tests/phys_break*.cpp`, `tests/view/breaks.inl`, `docs/physics/break.md` |
| **game** (second wave) | wiring: `src/game/Objects.*`, `src/damage/Debris.*`, `Breakable.*` on top of the new one, `main.cpp`, `Save.*`, budgets |

`PhysMaterial.h` and `PropDef.h` are already there: they are the contract, you can rely
on them right away. A field may be **added** with a default value; renaming it or
changing its meaning is only for the owner, and only after saying so in their document.

**None of the four touches**: `src/phys/World.*`, `Soft.*`, `SoftContact.*`,
`Car*`, `Vehicle*`, `SkinBind.*` (the car agents are there now), `src/vehicle/*`,
`src/body/*`, `src/anim/*`, `src/main.cpp`, `src/game/*`, `src/damage/*`,
`src/render/*`, `shaders/*`, `docs/physics/PLAN.md`, `STATUS.md`. If it cannot be done
without a line in `World.*`, make it the smallest possible and record it in your own
document, section "Wiring": file, function, lines. Acting between steps is possible
without edits too: `PhysStepHook`.

## Rules

1. Your own tree, your own branch, only in it. Do not touch the folder
   `C:\projects\person` outside the tree. Do not push, do not merge into others'
   branches, do not use `git stash`.
2. Commit often: one line in English, no body and no signatures,
   `physics: convex hulls against boxes`.
3. `node tools\phys\ctest.js <test> --wx` builds and runs one test,
   `node tools\phys\suite.js --jobs 3 --wx` the whole set,
   `node tools\phys\shots.js <scene>` draws a scene into `build_phys\shots\<scene>.png`.
   A test name must not match a module name: the `obj` would land in the same file.
   Another dozen sessions work on the machine: do not start more than three builds at
   once, do not kill processes by name, re-check a failure that is only on "ms"
   separately.
4. A number before a picture, a picture before the word "done". Bounds from real life
   (handbook, formula, measurement), not from what came out. Do not loosen them to get
   green: if it did not work out, write so, with the number.
5. **At least three rounds**: build, shoot scenes, look with your own eyes, write down
   the three worst places, fix. Each round as a line "was → became" with a number in
   your document. After the third, go over your part again as if it were someone else's,
   and do as many more rounds as the findings need, up to five.
6. Do not ask the user for confirmation: decide yourself and write down why.
7. Check at 30, 60 and 144 frames per second and 1 km from the origin.
   `float` gets coarse there, down to 0.06 mm: see `STATUS.md`, Ph2 and Ph4.
8. `phys_rigid`, `phys_collide`, `phys_city`, `phys_car`, `phys_hybrid` stay green, and
   the step cost from Ph2 (10 towers 1.05 ms, 10 people 1.27 ms) does not grow by more
   than 10%.
9. Comments in code in English, as in the neighbouring files: why, not what. No settings
   or layers for the future.
10. In the main folder `Rigid.*` has an uncommitted change from the body-core session
    (`RigidBody::owed`, `JointPose::motorOff/motorK`). Do not carry it over yourself and
    do not be surprised: the lead will reconcile it at merge. Keep your changes in
    `Rigid.cpp` in chunks, and put long ones in your own file.

## Budget (PLAN, section 4)

150 moving things within 0.5 ms per frame, sleeping ones cost nothing, pool of 512,
after warm-up a step does not allocate memory.

## End of work

In your document: what works (a table "goal / got"), what is visible in the frames,
including the bad, what did not work out, a "Wiring" section for the game with exact
calls. In the last message: branch, last commit, `suite.js` result, paths to the frames
and the three weakest places.
