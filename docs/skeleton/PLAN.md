# A human skeleton of any age and height: plan

One skeleton from which any person comes: a two-year-old child, a teenager, tall, short,
old. Height, age and build are changed with numbers, and the proportions adjust by
themselves. All future bodies, clothes and textures will stand on this skeleton, so what
matters most is that the foundation does not have to be redone later.

Written 23 December 2026. Five parallel sessions, each with **up to five rounds** of
improvements.

---

## 1. What there was

Height was a single number: `HumanRig::build(height)` multiplied all bones by
`height / 1.79`. Hence:

* a child came out as a shrunken adult: the head 7.7 times smaller than the height, while
  in a two-year-old it is only about five times smaller;
* below 1.20 m the height was clipped, and `makePhysique` clipped it below 1.35 m;
* all adults had the same proportions: no long legs, no broad shoulders;
* the mesh, the gait and the physics read the one `rig.scale` and assume that the arm and
  the head change together with the height.

## 2. The contract (done, checked by `tests/body_plan.cpp`)

```
BodySpec ──planFor()──► BodyPlan ──HumanRig::build(plan)──► HumanRig
 who this is             where the joints are,               the same 26 bones,
 age, height,            body thickness                      sockets, locators
 sex, build              around the bone
```

* `src/anim/BodyPlan.h`: `BodySpec`, `BodyPlan`, `BodyZone`, `referencePlan`, `planFor`.
  A field may be **added** (with a default value). It may not be renamed, removed or given
  a new meaning.
* `planFor` is for now a **draft**, its numbers are from memory. Session 1 rewrites it.
* `HumanRig::build(const BodyPlan&)` puts the same bones in new places. The numbers, names
  and count of bones (26) never change: the meshes are tied to them.
* `build(float)` stays as before **bit for bit**. Soldier, the clothes and all current
  poses stand on it. The test stores hashes of four heights.
* There is still one body mesh, around the reference rig of 1.79 m. `BodyPlan::flesh`
  says by how much to stretch each of its zones.
* `Skeleton.cpp` and `Physique.cpp` **call nothing from `BodyPlan.cpp`**: about forty
  tests build them without it. Everything that needs `planFor` lives in new files.

## 3. Who owns what

All work **in one folder** `C:\projects\person`. A file is edited only by its owner.

| Session | What it does | Own files |
| --- | --- | --- |
| **1 `skel-measure`** | proportions from measurements of people: from 2 to 90 years, both sexes, any height | `src/anim/BodyPlan.*`, `tests/body_plan*.cpp`, `docs/skeleton/proportions.md` |
| **2 `skel-rig`** | the skeleton itself: joints, sockets, locators, carrying poses between people, changing height on the fly | `src/anim/Skeleton.*`, `BoneMap.*`, `Retarget.*`, `Attach.*`, `Locator.*`, the new `src/anim/RigMorph.*`, `tests/rig_*.cpp`, `tests/asset_ready.cpp`, `tests/locators.cpp`, `docs/skeleton/rig.md` |
| **3 `skel-mesh`** | mesh and textures on a body of any proportions | the new `src/anim/BodyFit.*`, `tests/body_fit*.cpp`, `docs/skeleton/textures.md` |
| **4 `skel-motion`** | walking, running, sitting, swimming, weapons on the new proportions | `src/anim/Locomotion.*`, `Seated.*`, `Swim.*`, `WeaponHold.*`, `tests/gait_turn.cpp`, `crouch.cpp`, `seated_pose.cpp`, `soldier_hold.cpp`, `motion_response.cpp`, `tests/skeleton_gait*.cpp`, `docs/skeleton/motion.md` |
| **5 `skel-lab`** | mass and strength by age, random people, a viewer with sliders, the shared stage for shots | `src/game/Physique.*`, the new `src/game/Person.*`, `tests/body_size.cpp`, `tests/skeleton_stage.h`, `tests/skeleton_view.cpp`, `tests/person_*.cpp`, `docs/skeleton/person.md` |

**None of the five touches:**

* `src/body/*`, `src/anim/Knockdown.*`, `Vault.*`, `Jump.*`, `Melee.*`,
  `src/game/Jumper.*`, `src/phys/*`, `tests/body_stage.h` and other files from
  `docs/body/PLAN.md`: five movement sessions are editing them right now;
* `src/main.cpp`, `src/game/Crowd.*`, `Character.*`, `CarPlay.*`, `Soldier.*`,
  `DevPanel.*`, `Save.*`, `src/net/*`, `src/anim/VehicleEntry.*`, `src/render/*`,
  `shaders/*`, `forge/*`, `docs/README.md`, `CMakeLists.txt`: there is someone else's
  uncommitted work there.

Whatever is needed in these files is written in the `## Wiring` section of your own
document: file, place, exact lines. The lead session inserts them.

## 4. Rules

1. **Commit nothing, do not change the branch, do not call `git stash` / `checkout` /
   `reset` / `restore`.** The tree holds many uncommitted edits of others.
2. Your own build folder: `node tools\phys\ctest.js <test> --wx --dir build_skel_<name>`.
   Kill only your own processes, by id. Temporary things: into your own folder, not the
   root.
3. `CMakeLists.txt` builds everything from `src/` wholesale, so every saved file must
   compile with `/W4 /WX`. Write in coherent pieces.
4. **An adult must not get worse.** For a rig from `build(float)` the behaviour stays as
   before bit for bit. Before the first edit capture the "before" and compare with it.
5. A number before a picture, a picture before the word "done". The shots are looked over
   by eye (BMP → PNG).
6. Check on one row of people (**the row**): 2, 4, 6, 8, 10, 12, 14, 16 years, then adults
   1.50, 1.63, 1.76, 1.90, 2.05 m of both sexes and 75 years.
7. If someone else's file does not build, wait a minute and retry. Do not fix what is not
   yours.
8. Children are shown **dressed**: on the bench that is a neutral mannequin or the body's
   ordinary clothes. These sessions do not put children into the crowd, into a fight or
   under a car: who is shown in the game and where is for the user to decide.
9. Do not send the user's names, mail and paths in external requests.

**Traps already found**

* The left side is **−X** (`HumanRig::upperarm[0]`).
* Scaling the finished skinning matrices around the feet looks right and drags every foot
  along the ground. The sliding is visible only on a mesh vertex run through the matrices
  (`tests/body_size.cpp::testFeetDoNotSlide`), not in `pose.worldPos`.
* Non-uniform bone scale spoils the normals: `skin()` in `shaders/common.hlsli` multiplies
  the normal by the same matrix as the point.
* In `solveTwoBoneIK` the distance is limited from below to 0.06 **metres**: for a child
  that is a noticeable share of the arm. Such metres without a multiplier must be looked
  for everywhere.
* A test name must not match a module name: `ctest.js` puts both into one `.obj`.
* Do not launch an exe from a path that contains `-person`.

## 5. Rounds

Each session has **up to five** rounds. A round: run the whole row → shoot a sheet → write
down the worst → fix it → record it in your own document as one line "was → now" with a
number.

You may stop earlier only if all the numbers from section 6 are green and there is nothing
to fix on the sheet. After the fifth round the remainder is not hidden but written down:
what is red, by how much and why.

Every session does its last round on the **fresh** files of the others, above all on the
finished `planFor`.

## 6. What counts as done

| No. | Done when |
| --- | --- |
| 1 | height by age from 2 to 20 years agrees with a published table to within ±1 cm (median, both sexes); sitting height share ±0.01; head, arm, hand, shoulders, pelvis, foot ±3% of the source; every figure has a source; an age step of 0.1 year moves any joint smoothly, with no jumps or kinks; adults of the same height differ in legs, arms, shoulders within the measured spread; 100,000 random `BodySpec` give a usable body; a list of the adult's differences from the reference rig, with numbers |
| 2 | the whole row: joint order correct, left and right mirrored, sole on the floor ±0.1 mm, eyes on the face, sockets on the body surface; changing height or age on the fly does not jerk the pose (a joint does not jump more than 1 mm per step beyond the growth, the foot stays put); an adult pose on a child: feet on the floor, the hand in the same place relative to the body; building a rig no longer than 20 us; `build(float)` bit for bit |
| 3 | the mesh sits on any rig of the row: no gap or step at a joint (neighbouring vertices do not part by more than 2 mm beyond the stretch), no inverted triangles, foot on the floor; a child's face reads as a child's and not as a shrunken adult's; normals correct to 1°; texture stretch measured by zone and no more than 1.35 between axes; one unwrap for all; the document `textures.md` tells the artist how many pixels per centimetre to give each zone |
| 4 | the whole row walks, runs, crouches, sits, swims: the foot on screen slips no more than 4 cm per stance (as an adult does now), the foot is not under the floor, knee and elbow are not bent backwards and not stretched into a straight line, the arms do not pass through the body; step length and cadence by age agree with the measured ones ±10%; an adult from `build(float)` as before bit for bit |
| 5 | mass by age and height agrees with a table ±5% (median), centre of mass, mass shares of the parts, speed and strength with a source; the adult as before; the viewer: sliders for age, height, sex, build, legs, arms, shoulders change the person at once, bones, mesh and ruler are visible; a shot from the command line repeats; `randomPerson` gives a population with the measured spread of height and mass |

## 7. Later

The lead session, when all five have finished:

1. reads the "Wiring" sections and inserts them: `main.cpp`, `Crowd`, `Remotes`,
   `CarPlay`, `Soldier`, `DevPanel`, `Save`, `common.hlsli`, `MeshBuilder`, `forge`;
2. builds the game, runs all the body tests and compares the adult "was → now";
3. gives the movement sessions (`docs/body/PLAN.md`) the list of places where they read
   `rig.scale` but need a bone length;
4. shoots the whole row in the game itself.
