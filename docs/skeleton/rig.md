# Skeleton: what in it is forever, what changes and how to use it

Session 2 `skel-rig`. Files: `src/anim/Skeleton.*`, `RigCheck.h`, `RigMorph.*`, `Retarget.*`,
`BoneMap.*`, `Attach.*`, `Locator.*`. The overall plan: [PLAN.md](PLAN.md).

---

## 1. Contract for meshes and textures

### Never changes

* **26 bones, their numbers and names.** A mesh stores the numbers, so this is the hardest place of the engine.

| No. | name | No. | name | No. | name |
| --- | --- | --- | --- | --- | --- |
| 0 | `root` | 8 | `clavicle_l` | 18 | `thigh_l` |
| 1 | `pelvis` | 9 | `upperarm_l` | 19 | `calf_l` |
| 2 | `spine_01` | 10 | `lowerarm_l` | 20 | `foot_l` |
| 3 | `spine_02` | 11 | `hand_l` | 21 | `toe_l` |
| 4 | `chest` | 12 | `hand_end_l` | 22 | `thigh_r` |
| 5 | `neck` | 13 | `clavicle_r` | 23 | `calf_r` |
| 6 | `head` | 14 | `upperarm_r` | 24 | `foot_r` |
| 7 | `head_end` | 15 | `lowerarm_r` | 25 | `toe_r` |
|  |  | 16 | `hand_r` |  |  |
|  |  | 17 | `hand_end_r` |  |  |

* **Who is whose parent.** A new bone is not inserted in the middle. If fingers or forearm
  twist are ever needed, they go after 26 and after the sockets, as a separate palette.
* **Fingers** are such a palette (`src/anim/Hands.h`): slots 32-61 of the skinning matrices are the man's
  30 finger bones, 62-91 the woman's, 15 to a hand. `HumanRig` does not know them. `Renderer::setBones` lays them on top of
  `hand_l` / `hand_r`, so whatever moves the hand carries the fingers; with no `HandPalette` they stay as modelled.
  A pose is a `HandShape`; the player's is chosen by `handGoals(HandCue)` and eased by `HandMotion`.
* **Axes.** Metres. Y is up, the face looks to +Z, the left side is **−X** (index `[0]`).
  The system is left-handed, matrices are row matrices: `v * M`.
* **Bind pose.** Standing straight, arms hanging down, feet together, sole at y = 0, `root` at zero.
  The rotation of every bone in this pose is identity, that is, its axes coincide with the world axes. Arms and legs
  run along their own −Y axis, the spine and head along +Y, the foot along +Z.
* **Reference 1.79 m** (`HumanRig::build(1.79)` = `referencePlan()`): body, clothes and hairstyle
  are modelled around it, `BodyFit` carries them over to any other person.
* **Sockets and locators** (`socket_*`, `plant_*`, `com`, `look`, `sit`, `pole_*`) come after the 26 bones and are not part
  of the skinning palette. Look them up only **by name** or through the fields of `HumanRig`, not by number.
* `build(height)` gives the same bits as before (hashes in `tests/body_plan.cpp`).

### Changes from person to person

* the places of all 25 bones (except `root`) and of all sockets; body thickness around the bone (`rig.plan.flesh`);
* in one and the same person on the fly: height and age can be changed every frame (`RigMorph`).

### May be added

* sockets and locators at the end of the `kHuman` table in `Skeleton.cpp`: name, parent, place on the reference.
  This is the only place where they are written down. The rule for how a locator rides on another body is written next
  to it, in `placeMarkers`.

### Where the sockets are

In height a socket holds on to the **joints** around it, sideways and in depth to the **thickness** of its body part.

| Socket | Parent | Where | What it holds on to |
| --- | --- | --- | --- |
| `socket_eye_l/r` | `head` | centre of the eye at the surface | `plan.eyeY`, head width and depth |
| `socket_face`, `look` | `head` | bridge of the nose; 20 cm in front of the face | the same |
| `socket_hair`, `socket_hat` | `head` | inside the skull, above the eyes | share of the way from the eyes to the crown |
| `socket_weapon_l/r`, `socket_prop_l/r` | `hand` | palm | length and thickness of the hand |
| `socket_holster_l/r` | `pelvis` | at the side by the hip joint | hip joint; thickness of thigh and pelvis in half |
| `socket_belt` | `pelvis` | front of the belt | height between `pelvis` and `spine_01`, thickness of both zones |
| `socket_back`, `socket_sling`, `socket_chest_rig` | `chest` | back, shoulder blade, chest | height between `chest` and `neck`, chest thickness |
| `socket_shoulder_l/r` | `clavicle` | shoulder strap | share of the way from the clavicle to the shoulder |
| `plant_l/r` | `foot` | middle of the sole | always y = 0 |
| `sit` | `pelvis` | under the pelvis | hip joint |
| `com` | `pelvis` | centre of mass of a standing person | mass of the body parts per de Leva, weighted by their volume |
| `pole_knee`, `pole_elbow` | `thigh`, `upperarm` | in front of the knee, behind the elbow | length of the limb itself |

---

## 2. How to use it

**Build.** `rig.build(planFor(who))`. Over a finished rig the build allocates nothing, addresses and numbers are the same.

**Check.** `checkRig(rig)` from `RigCheck.h` returns a list: what, at which bone, how much came out and how much is required.
Header only, nothing needs to be added to the `cl` line.

**Lengths.** `rig.scale` is only the height. For everything else there is the share of the body part in question: `legScale`, `armScale`,
`trunkScale`, `headScale`, `handScale`, `footScale`, `hipScale`, `shoulderScale`, and metres: `legReach`, `armReach`,
`thighLen`, `calfLen`, `upperArmLen`, `forearmLen`. In a rig from `build(height)` all shares equal `scale` bit for bit, so
replacing `rig.scale` with the right share does not move an adult.

**Remembered lengths at `init`?** Keep `rig.version` alongside:

```cpp
if (m_seen != rig->version) { readLengths(); m_seen = rig->version; }
```

This is the shape number: different if any joint, socket or thickness has moved, and the same for identical people.

**Change height on the fly.** `RigMorph`:

```cpp
m_morph.to(rig, planFor(older), 2.0f);                     // two seconds; a slider may call it every frame
if (m_morph.active()) m_morph.step(dt, rig, pose, floorY);  // the pose stands still, grows along with the body
if (m_morph.active()) m_morph.step(dt, rig);                 // the pose is written anew every frame (walking)
```

* Standing feet stay put, knees keep their bend, the pelvis rises with the legs.
* If the legs have become shorter than the stride stands, the feet slide together smoothly: from 24 degrees of spread and up to 31.
* For a seated person pass `true` as the fifth argument: the pelvis stays on the seat, the foot leaves the floor when the shin is short.
  From the pose alone a seated person cannot be told from a crouching one, so whoever seats them says it.
* A person lying or on all fours stays on the floor, this is evident by itself.
* The hands follow the rotations. If a palm must stay on the belt or on a railing, compute the pose anew
  with `transferPose` from the source pose instead of accumulating it step by step.
* While the body is in physics (ragdoll), do not change the height: the capsules and masses have one size for the whole fall.

**One person's pose on another.** `transferPose(adult, pose, child, pose2)` from `Retarget.h`. The bone rotations
stay, and then what drifted because of the different proportions is corrected: soles at their height above the floor, pelvis by
leg length, palm at the same place on the body. Cannot reach the knee or the floor: the back bends. Cannot reach the
crown: the palm goes as far as the arm reaches, along the surface. The step comes out by leg length, so multiply the distance
travelled by `to.legReach / from.legReach`, otherwise the feet slide.

---

## 3. Rounds

"Was" was captured on 23 December before the first edit.

| Round | Was | Now |
| --- | --- | --- |
| 1 | building from a plan built the rig twice and created 52 names; names and places written in two places | one table `kHuman`; 1.9 us from scratch, 1.4 us over a finished one, 0 allocations |
| 1 | `com` of a two-year-old in the pelvis, 0.50 of height | 0.56 of height (Palmer 1944: 0.57) |
| 1 | lower limit of arm and leg in IK 6 cm for everyone | a share of the arm; on 44,400 solutions of 1.20-2.30 m rigs 0 bits of difference from the old |
| 2 | pose transfer: a child's elbow jerked by 10.0 mm per frame squared more than the adult's (the palm at the thigh "stuck" to it) | 0.7 mm |
| 2 | a standing foot crept by 0.16 mm over 288 growth steps, a knee far from the world zero trembled by 2 mm | 0.02 mm; the computation runs from the root, not from the world zero |
| 2 | growth while crouching, stepping, lying, on a chair: the pelvis left the legs by 0.28 of their length, a lying body rose above the floor | the knee bend holds to 0.0001 of leg length, the lying one on the floor, the seated one on the chair |
| 3 | fresh `planFor` (24 December, 09:49): eyes lower than the check assumed, 20,000 of 20,000 random people "broken" | 0 of 20,000; eyes, face and hat go from the eye line |
| 3 | the palm on the belly of a 16-year-old girl slid off by 17 mm: the pelvis is wider than the waist, and the body parts were treated separately | the trunk is treated as one body, 10 mm |
| 3 | the holster 13 mm deeper than it should be in women | 8 mm, the worst is now at the rifle sling |
| 4 | socket eye against the drawn eye in children 16 mm (its own table in `BodyFit`) | 4 mm, after session 3's edit |

---

## 4. Checks

```
node tools\phys\ctest.js rig_build    --wx --dir build_skel_rig
node tools\phys\ctest.js rig_retarget --wx --dir build_skel_rig
node tools\phys\ctest.js rig_morph    --wx --dir build_skel_rig
node tools\phys\ctest.js rig_view     --wx --dir build_skel_rig sockets      (or pose, morph)
```

The first three print `all good` and the worst case with its name. The last one draws sheets into `build_skel_rig\shots\`.
After any edit of `planFor` or `BodyFit`, run all three.

---

## Wiring

Line numbers as of 24 December, 10:02. Neighbouring sessions are editing these files, so the piece of code itself is given alongside.
Already moved to body-part shares and `version`, no need to touch: `Locomotion`, `Seated`, `WeaponHold`, `ActiveBody`,
`Climb`, `GetUp`, `FallKit`, the capsules in `Dive` (lines 101-105).

An adult does not change from the replacements below: in a rig from `build(height)` all shares equal `scale` bit for bit.

### 4.1. Mesh: one number instead of fitting

Until these lines are replaced, a person not from `build(height)` is drawn as an adult shrunk as a whole. The
`BodyFit::palette` is needed (session 3, [textures.md](textures.md)).

| Where | Now |
| --- | --- |
| `src/main.cpp:4447` | `pose.skinningMatrices(rig.skel, heroRig.scale / rig.scale, bones);` |
| `src/game/CarPlay.cpp:811-813` | `meshScale = m_rig->scale / m_meshRig->scale` |
| `src/game/Crowd.cpp:1099, 1172` | `a.pose.skinningMatrices(m_rig->skel, a.rig.scale / meshScale, a.bones);` |
| `src/net/Remotes.cpp:162, 188, 195, 202` | the same with `b.rig.scale / meshScale` |

Call `BodyFit::build` again when `rig.version` has changed.

### 4.2. Who builds a rig by height

`src/main.cpp:1101`, `src/game/Crowd.cpp:126`, `src/net/Remotes.cpp:91`: `rig.build(phys.height)`. For a person with an age,
`rig.build(planFor(spec))`; where to get `spec`, see [person.md](person.md). `src/main.cpp:698` is the reference of the mesh, do not change it.

### 4.3. `rig.scale` where the length of a body part is needed

| Where | What it is | Replace with |
| --- | --- | --- |
| `body/Balance.cpp:28` `m_k = rig.scale` | step, foot height | `rig.legScale` |
| `body/BalancePose.cpp:138` `m_k = rig.scale` | palm at the knee, foot | `rig.legScale`; in line 332 (sole) `rig.footScale` |
| `body/BalancePose.cpp:622-623` | spread of the feet | `rig.hipScale`, the forward reach `rig.legScale` |
| `body/AirReact.cpp:68` `0.93f * k`, `:326` `1.20f * scale` | height of the centre of mass | `k = rig.skel.bindWorldPos[rig.locCom].y / humanBone(rig.locCom).y` |
| `body/AirReact.cpp:124, 190` | where to put the legs | `rig.legScale` |
| `body/FallReact.cpp:136` | reach of the arms | `rig.armScale` |
| `body/Collapse.cpp:49` | height of pelvis and chest above the floor | `rig.trunkScale`; in line 224 the height of the centre of mass, as above |
| `body/Dive.cpp:432` | path of the roll | `rig.trunkScale` |
| `body/CarHit.cpp:376` | arms and trunk already have their own shares, the rest remains | `rig.legScale` |
| `body/Stumble.cpp:15-19` `shoeOf(s, side, k)`, `k` from the height | toe and heel | `rig.footScale` |
| `anim/VehicleEntry.cpp:317` `0.52f * scale` | from pelvis to shoulder | `0.52f * m_rig->trunkScale` |
| `body/HitReact.cpp:86` `toBind` | point on the reference body | below |
| `body/HitReact.cpp:108, 182` `limbRadius(p, t) * rig.scale` | thickness of the limb | `* std::sqrt(f.x * f.z)`, `f = rig.plan.at(zoneOfBone(partBone(rig, p)))` |

```cpp
// HitReact.cpp, toBind: remove the thickness and length of this part, not the height
const Vec3& f = rig.plan.at(zoneOfBone(bone));
const HumanBone& h = humanBone(bone);
return Vec3(h.x + local.x / f.x, h.y + local.y / f.y, h.z + local.z / f.z);
```

The reverse path in line 170 must multiply, not divide: `onSkin = pos + rotate(rot, (s - reference) * f)`.

### 4.4. Who remembers sizes at `init` and will not learn of a height change on the fly

Everyone stores the rig as a pointer, the address does not change with height. But these copy numbers. Each needs the line
`if (m_seen != m_rig->version) { reread; m_seen = m_rig->version; }` at the start of `update`:

| Where | What is remembered |
| --- | --- |
| `anim/Knockdown.cpp:71` | `cfg.bodyLength = rig->height` |
| `anim/Vault.cpp:165` | `m_height` |
| `anim/Melee.cpp:17` | `m_phys` from the height |
| `body/Balance.cpp:28-35` | `m_k`, `m_cfg`, `m_vLose` |
| `body/BalancePose.cpp:138-142` | `m_k`, leg and arm lengths |
| `body/BalancePose.cpp:600` | `StandPose` holds a **copy** of the rig: on growth call `init` again |
| `body/Collapse.cpp:49`, `body/CarHit.cpp:376-378` | shares |
| `body/Climb.cpp:210-211`, `body/Dive.cpp:432-433` | body sizes and shape |

While these lines are missing, after changing the player's height it is safe to call their `init` once more: `main.cpp:1113-1189`,
`Crowd.cpp:132-161`, `Remotes.cpp:95-97`. Do not change the height during a fall.

### 4.5. Small things

* `tests/gltf_skin.cpp`, the `cl` line in the header: `src\render\Jpeg.cpp` is missing, without it the test does not build. With it, green.
* `src/main.cpp:343`: `placeholderHalf(b.kind)` accepts a second argument, the height of whoever wears it (the box under F1).
* `src/main.cpp:4283`: the camera looks at 1.55 and 1.34 m whatever the player's height. For a small one: `heroRig.plan.eyeY - 0.15f`.
* Whoever needs `transferPose` in walking: move the root by the child's `legReach` over the adult's `legReach`.

### 4.6. What remains

* The adult eye in `BodyFit` is 9-13 mm below `plan.eyeY` (a 1.76 man: 12.8 mm), so `rig_build` has one red
  line "eye socket from the drawn eye". The fix is in `headShapeFor`, session 3 has been told.
* In an adult's `Locomotion`, at heel-off the toe goes under the floor by up to 19 mm, and the knee jerks in that frame. Pose
  transfer repeats this at the child's height, it does not add it itself.
* Import of other people's skeletons: from Mixamo `Spine`, `Spine1`, `Spine2` land on `spine_01`, `spine_01`, `spine_02`, `chest` gets
  nothing. This was so before too.
