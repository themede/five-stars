# Rig: rounds and hand-over

Belongs to [rig.md](rig.md), session 2 of [PLAN.md](PLAN.md). Kept apart while `rig.md` is being translated: it replaces sections
3 (rounds) and the hand-over there. State of 24 December 2026, 16:05.

## 1. Rounds

A jerk is the second difference of a joint's place, frame to frame at 120 a second. "Row" is the twenty people of `tests/rig_people.h`,
from two to 75 years.

| Round | Was | Is |
| --- | --- | --- |
| 1 | building from a plan built the rig twice and allocated 52 names | one pass, about 1.9 µs, no allocation once built |
| 1 | centre of mass of a two year old in the pelvis, 0.50 of the height | 0.56 (Palmer 1944: 0.57) |
| 2 | pose transfer: a child's elbow jerked 10.0 mm more than the adult's | within the limit of 1 mm |
| 2 | a standing foot crept 0.16 mm over 288 steps of growth | 0.02 mm |
| 3 | a palm on the belly slid 17 mm on a girl of 16: hips wider than waist, parts taken one by one | the trunk is one body, 10 mm |
| 4 | fingertips in `plan.hand`: weapon and prop sockets would have left the palm by 25 mm, `handScale` of a man of 1.76 was 1.37 | sockets by the drawn hand, 0.0 mm for all twenty, `handScale` 0.99 |
| 4 | head size taken from the length of the bone, 15% too big | `plan.headSize`; hat and hair by the top of the skull |
| 4 | the check "palm on the skin" mixed up inside and outside at creases, a false 45 mm | sign from the solid angle of the whole skin |
| 5 | drawn eyes below `plan.eyeY`: adults by 16-22 mm, children by 5-12 | 2 mm, by session 3's `headShapeFor` |
| 5 | `rig.version` missed a change of the fingers alone | takes in `plan.hand`, `headSize`, `eyeY` |
| closing 1 | a child's knee jerked 1.77 mm more than the adult's sharpest joint, on the walk in git: a leg in the air came out half a percent straighter | 0.98 mm on the walk in git, 0.70 on the one in the tree: in the air the knee is exactly as bent as it was |
| closing 2 | shoulder socket 7-17 mm off its spot on the skin, rifle sling 3-8, holster on women 7-9 | shoulder 1.3 mm (6 on the two year old), sling 0 (0.7), holster 3 (4); limit of the check 20 → 15 mm |
| closing 3 | full run, shared tree and a clean copy of d95d561 with my files | shared tree: 12 of 14 tests green, 13 after session 4's last edit; the rest is in section 3 |

After the closing rounds session 1 called `planFor` final. It is the `BodyPlan.cpp` of 15:32:43, the one the closing rounds ran on.
`stoop` and `bmi` need nothing here: `blendPlans` mixes every number of a plan, new ones too. Nothing reads `stoop` yet; the rest pose
stays straight.

### For the translation of rig.md

Three rows of its table of sockets changed on 24 December at 15:56, and one line was added under the test commands:

* `socket_holster`: sideways from the middle of the hips by their width; the rest by half the thigh's and half the hips' flesh.
* `socket_back`, `socket_sling`, `socket_chest_rig`: height between `chest` and `neck`, depth of the chest; sideways half the width of
  the chest, half that of the shoulders.
* `socket_shoulder`: sideways a share of the way from collarbone to shoulder; in height the skin of the chest, between `chest` and `neck`.
* The heads `rig_build` looks at, `assets/character/man` and `woman`, are made by forge and not in git. Without them it prints
  `NOT CHECKED` and goes on.

## 2. Hand-over: what to change in other people's files

Line numbers of 24 December, 16:03; the code is quoted because the files move. Already on shares of the body and on `version`, leave
them: `Locomotion` (but for one line in 2.3), `Seated`, `WeaponHold`, `ActiveBody`, `Climb`, `GetUp`, `FallKit`, `HoodSlide`, the capsules in `Dive`.

The grown hero does not change by any of this: all the shares of a rig from `build(height)` equal `scale` to the bit.

### 2.1. The mesh: a palette instead of one number

Until these are replaced, anybody not from `build(height)` is drawn as an adult shrunk whole. Use `BodyFit::palette` (session 3,
[textures.md](textures.md)) and call `BodyFit::build` again when `rig.version` has changed.

| Where | Now |
| --- | --- |
| `src/main.cpp:4447` | `pose.skinningMatrices(rig.skel, heroRig.scale / rig.scale, bones);` |
| `src/game/CarPlay.cpp:811-812` | `meshScale = ... m_rig->scale / m_meshRig->scale` |
| `src/game/Crowd.cpp:1172` | `a.pose.skinningMatrices(m_rig->skel, a.rig.scale / meshScale, a.bones);` |
| `src/net/Remotes.cpp:188, 195, 202` | the same with `b.rig.scale / meshScale` |

### 2.2. Who builds a rig from a height

`src/main.cpp:1101` `heroRig.build(heroBody.height)`, `src/game/Crowd.cpp:126`, `src/net/Remotes.cpp:91`. For somebody with an age:
`rig.build(planFor(spec))`; where `spec` comes from is in [person.md](person.md). `src/main.cpp:698` is the rig of the mesh, leave it.

### 2.3. `rig.scale` where the length of a part is meant

| Where | What it is | Instead |
| --- | --- | --- |
| `body/Balance.cpp:28` `m_k = rig.scale` | step, height of a foot | `rig.legScale` |
| `body/BalancePose.cpp:154` `m_k = rig.scale` | palm at the knee, foot | `rig.legScale`; for the sole `rig.footScale` |
| `body/BalancePose.cpp:638-639` | feet apart | `rig.hipScale`, forward `rig.legScale` |
| `body/AirReact.cpp:63` (`k`, used in 68), `:326` | height of the centre of mass | `rig.skel.bindWorldPos[rig.locCom].y / humanBone(rig.locCom).y` |
| `body/AirReact.cpp:124, 190` | where the legs go | `rig.legScale` |
| `body/FallReact.cpp:136` | arms thrown out | `rig.armScale` |
| `body/Collapse.cpp:49` | hips and chest over the floor | `rig.trunkScale`; the centre of mass as above |
| `body/Dive.cpp:500` | length of a roll | `rig.trunkScale` |
| `body/CarHit.cpp:376` | what is left besides arms and trunk | `rig.legScale` |
| `body/Stumble.cpp:15`, called in 112 with `rig.scale`, in 145 with `k` | toe and heel | `rig.footScale` |
| `anim/VehicleEntry.cpp:317` `0.52f * scale` | hips to shoulder | `m_rig->trunkScale` |
| `anim/Locomotion.cpp:1183` `-0.55f * plan.hand` | knuckles | `-0.077f * rig.handScale`: `plan.hand` goes to the fingertips now |
| `body/HitReact.cpp:83` `toBind` | a point on the reference body | below |
| `body/HitReact.cpp:108, 182` `limbRadius(p, t) * rig.scale` | thickness of a limb | `* std::sqrt(f.x * f.z)`, `f = rig.plan.at(zoneOfBone(partBone(rig, p)))` |

```cpp
// HitReact.cpp, toBind: undo the thickness and the length of this part, not the height
Vec3 f = rig.plan.at(zoneOfBone(bone));
if (zoneOfBone(bone) == BodyZone::Head) f.y = rig.headScale;      // these two bones are not as long as the part
if (zoneOfBone(bone) == BodyZone::Hand) f.y = rig.handScale;
const HumanBone& h = humanBone(bone);
return Vec3(h.x + local.x / f.x, h.y + local.y / f.y, h.z + local.z / f.z);
```

The way back in line 170 multiplies: `onSkin = pos + rotate(rot, (s - reference) * f)`.

### 2.4. Who keeps numbers from `init` and does not hear of growth

Everybody holds the rig by pointer and it stays where it is, but these copy numbers. Each needs
`if (m_seen != m_rig->version) { read again; m_seen = m_rig->version; }` at the start of `update`:

| Where | What it keeps |
| --- | --- |
| `anim/Knockdown.cpp:71` | `cfg.bodyLength = rig->height` |
| `anim/Vault.cpp:165` | `m_height` |
| `anim/Melee.cpp:44` | `m_phys` from the height |
| `body/Balance.cpp:28-35` | `m_k`, `m_cfg`, `m_vLose` |
| `body/BalancePose.cpp:154-158` | `m_k`, lengths of legs and arms |
| `body/BalancePose.cpp:616` | `StandPose` keeps a **copy** of the rig: call `init` again |
| `body/Collapse.cpp:49`, `body/CarHit.cpp:376-378` | shares |
| `body/Climb.cpp:210-211`, `body/Dive.cpp:500-501` | sizes and the shape of the body |

Until then it is safe to call their `init` once more after a change of height. Do not change a height during a fall.

### 2.5. Small things

* `tests/gltf_skin.cpp`: the `cl` line in its header lacks `src\render\Jpeg.cpp` and does not link. With it the test is green.
* `src/main.cpp:343`: `placeholderHalf(b.kind)` takes a second argument, the scale of whoever wears the thing (the frame under F1).
* `src/main.cpp:4283`: the camera looks at 1.55 and 1.34 m whatever the height of the player. For a small one: `heroRig.plan.eyeY - 0.15f`.
* `transferPose` on a walk: move the root by the child's `legReach` over the adult's.

## 3. What is left, in numbers

* **Commit together:** my `Skeleton.*`, `Retarget.cpp`, `RigCheck.h`, `tests/rig_*` and session 3's `BodyFit.*`. With the `BodyFit.cpp` of
  d95d561 the eyes are drawn 22.5 mm below `plan.eyeY` and `rig_build` is red; with the one in the tree it is 2 mm and green.
* **Session 4:** `skeleton_gait_logic` was red by one line at 15:53 (the driver's arm 0.085 of its length inside the body) and is all green
  at 16:04, on the `Seated.cpp` of 15:57 and the `Locomotion.cpp` of 15:59.
* **Session 3:** `body_fit_logic` had 16 red lines on the `BodyFit.cpp` of 15:46, which has been edited since: neighbours that part,
  the unwrap of a two year old's head and neck, a sole 4.4 mm off the floor (woman 2.05).
* **Body modules:** `body_balance`, `body_fall`, `body_hits`, `body_core` are red by the same lines with the old skeleton and the new one;
  `body_fall_logic` is green. `body_acro` was not compared, it is not in git.
* **Adults of the row:** the knee of the man of 1.76 jerks up to 4 mm more than the hero's, legs being equal (four different walks; the
  hero's own sharpest joint does 87 to 249 mm). Not in a test, not looked at in the game.
* **Little to spare:** the child's jerk 0.98 mm of 1; palm at the cheek of the two year old 14.6 mm of 15; an elbow after a pose went
  there and back 21 mm of 30.
* **The two year old** is the least exact: shoulder socket 6 mm, holster 4. The neck is shorter than the mesh can go, and `BodyFit` moves it.
* A toe of the walking adult goes up to 19 mm under the floor when the heel lifts, and the knee snaps in that frame. The transfer repeats
  it at a child's size and adds nothing.
* Imported skeletons: Mixamo's `Spine`, `Spine1`, `Spine2` land on `spine_01`, `spine_01`, `spine_02`, and `chest` gets nothing. As before.
* The whole game was neither built nor run with this. None of section 2 is done yet.
