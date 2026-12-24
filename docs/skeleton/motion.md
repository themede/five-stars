# Movement on any body

Session 4 `skel-motion`. Files: `src/anim/Locomotion.*`, `Seated.*`, `Swim.*`, `WeaponHold.*`. The plan:
[PLAN.md](PLAN.md), the bones: [rig.md](rig.md). Started 23 December 2026, last round 24 December 2026.

Tests, all built the same way:

    node tools\phys\ctest.js <test> --wx --dir build_skel_motion

| test | what it does |
| --- | --- |
| `skeleton_gait_same` | the old adult, bit for bit |
| `skeleton_gait_logic` | the numbers of the whole row. Takes parts by name (`measured walk jog sprint turns stops crouch stand chair passenger driver tread crawl glide box ready rifle pistol`); `--table` prints every person |
| `skeleton_gait_adult` | a report on the ordinary adult; it cannot fail. `--series` prints frame by frame |
| `skeleton_gait_view` | sheets of eight frames: `<motion> [name]`, motions `walk jog sprint turn crouch stand start stop spin sit ride drive tread swim glide carry aim`; the name `adult` puts the old 1.79 m body beside a planned man of 1.76 m |

Two words used below:

- **the old adult** is the body of `build(float)`: today's player and crowd;
- **a planned person** is `build(planFor(...))`: any age, any height.

**24 December 2026, later: the old gait is gone.** The user asked for it. On foot the body of `build(float)`, the
player and the crowd, now walks, runs and turns like a planned person: `Build::tidy`, `cfg.toeRoll` and `cfg.armClear`
were removed from `Locomotion`. Seats and water still keep the old adult. "Before" and "old adult" below are history.

## What keeps the old adult in place

`skeleton_gait_same` runs the body of `build(float)` through six scenes (on foot, on rough ground, with
a weapon, with a weapon on rough ground, in a car, in water) at 4 heights and 30/60/144 fps, and compares a
hash of the 26 bones, the gait numbers and the grips with a table taken from the code before the first edit
(23 December). Any change to the old adult, even by one bit, fails the test.

## Measured walking by age

Read in the papers themselves. Speed in m/s, step in m, cadence in steps a minute.

| age | speed | step | cadence | source |
| --- | --- | --- | --- | --- |
| 2.0 | 0.77 | 0.279 | 163 | Sutherland 1980 |
| 2.4 | 0.90 | 0.34 | 160 | Rygelová 2023 |
| 3.0 | 0.87 | 0.335 | 154 | Sutherland |
| 3.5 | 0.99 | 0.38 | 158 | Rygelová |
| 4.0 | 1.02 | 0.395 | 157 | Sutherland |
| 5.0 | 1.065 | 0.432 | 153 | Sutherland |
| 6.0 | 1.13 | 0.450 | 149 | Sutherland |
| 6.4 | 1.13 | 0.49 | 137 | Rygelová |
| 7.0 | 1.19 | 0.490 | 144 | Sutherland |
| 7.5 | 1.325 | 0.597 | 133 | Lythgo 2011 |
| 8.5 | 1.37 | 0.631 | 131 | Lythgo |
| 10.5 | 1.39 | 0.674 | 123 | Lythgo |
| 12.6 | 1.39 | 0.726 | 115 | Lythgo |
| 19.7 | 1.52 | 0.778 | 118 | Lythgo |
| 75-79 m / f | 1.22 / 1.12 | 0.68 / 0.59 | 106 / 114 | Hollman 2011 |

- Single support in Sutherland: 33.5% of the cycle at two, 35.4 at three, 36.8 at five, 38 at seven. A foot
  is on the ground for 67% of the cycle at two and 62% at seven.
- Arms swing against the legs in 76% of two year olds, 91% of three year olds, everybody from 3.5.
- Step width is about 8-9 cm from two years to adulthood (Dusing 2007, Lythgo, Rygelová), so against the
  hips and the leg a child stands much wider.
- Running (Schepens 1998): below 11 km/h the step rate falls from about 4 Hz at two to about 2.5 Hz after 12.

Sources: Sutherland, Olshen, Cooper, Woo 1980, J Bone Joint Surg 62-A:336-353 (read off figures 19-24, good to
about 1%); Rygelová, Uchytil, Torres, Janura 2023, PLOS ONE 0285558; Lythgo, Wilson, Galea 2011, Gait & Posture
33:29-35 (in trainers); Hollman, McDade, Petersen 2011, Gait & Posture 34:111-118; Schepens, Willems, Cavagna
1998, J Physiol 509:927-940; Dusing, Thorpe 2007, Gait & Posture 25:631-639.

## Rounds

**Before the pause: gait.** Metres are tied to the length they depend on; age went into the step, the stance, the
arms and the sway. "Before" is the same test on the same body plan with the old movement files
(`build_skel_motion/was.sh skeleton_gait_logic --table`).

| what, worst of the row | before | after |
| --- | --- | --- |
| a child's step and cadence against the measured ones | -15.3% | -10.6% (continued in round 2) |
| the sole slides per stance: walk / turn / stop | 2.1 / 12.1 / 2.5 cm | 0.6 / 1.1 / 0.6 cm |
| the sole goes under the floor | 2.5 cm | 0.5 cm |
| an arm inside the body on a walk | 9.2 cm | 3.1 cm |
| the old adult | | bit for bit |

After the pause there were exactly three closing rounds.

**Round 1: sitting, water, a thing in the hands.**

| what, worst of the row | before | after |
| --- | --- | --- |
| the driver's soles under the car floor | 17 cm (the old adult still has it) | 0 |
| a 2.05 m driver's knee, sideways from the middle of the seat | 41 cm, through the door | 37 cm |
| a hand off the steering wheel | | 0.5 cm |
| an arm inside the body on a chair, share of the arm | 0.033 | 0.029 |
| hands off the box they carry | | 0 |

Legs that cannot reach the floor hang (`dangling`), with the back against the backrest. Weapons are for adults
only; children get an ordinary object (`WeaponGrip::thing`).

**Round 2: gait.** A planned man of 1.76 m with the game's own controller, nothing capped. "Before" is the same
man before the round.

| what | before | after | people |
| --- | --- | --- | --- |
| a child's step and cadence against the measured ones, worst row | -10.6% | -8.7% | 0 |
| step at 19.7 years | -11.0% | -6.9% | 0 |
| straightest knee, walking / standing | 19° / 20° | 15° / 10° | 3-7° / about 5° |
| the standing knee gives under load to | 29° | 21° | 15-20° |
| worst knee jolt in one frame at 144 fps, walk / jog | 1166 / 2402 °/s | 724 / 1577 °/s | |
| thigh forward / back on a walk | +40 / -22° | +33 / -16° | +25 / -15° |
| the pelvis bobs on a walk | 5.2 cm | 4.6 cm | 4-5 cm |
| turning back from standing: foot against body | 178° (the toes went round backwards) | 36° | |
| the same turn: both feet off the ground | 0.52 s | 0.05 s | 0 |

The last two rows were a mistake of my own first round and never touched the old adult: a foot whose target was
more than half a turn away took the short way round, backwards.

**Round 3: the fresh plan and rig, the old tests.** On the final files: `skeleton_gait_logic` 134 of 134 at 30, 60 and 144 fps;
`skeleton_gait_same` 0 of 72 differ; green: `gait_turn`, `crouch`, `motion_response`, `body_size`, `footfall`, `water_swim`,
`seated_pose`, `soldier_hold`, `vehicle_entry`, `rig_build`.
The sole on a sharp turn from standing went from 4.9 to 0.5 cm in this round. In `skeleton_gait_logic` a missed
ankle now counts only for a standing leg. A leg in the air has its own limit, 0.05 of the leg: it falls short on
purpose, so that it does not pull the hips down.

## What was broken in the old adult

Rows 1-5 went away with the old gait; 6-12 are still there. To repeat: `skeleton_gait_adult`, the rows
`build(1.79)`. To see it: `skeleton_gait_view <walk|start|stop|spin> adult`.

| # | what you see | number | planned person | where |
| --- | --- | --- | --- | --- |
| 1 | **Stands and walks on bent knees**, as if about to sit down | the knee never gets under 19-20° | 10-15° | `Locomotion.cpp`, `buildUpperBody`, `maxReach = legReach * 0.985` |
| 2 | **The knee jerks**: the leg in the air is out straight too early and pulls the hips down | 1082 °/s in one frame on a walk, 2441 on a jog; hips drop 5 cm in 0.07 s | 724 / 1577 | same function, the `worst` loop; `swingGroundPos`; the lift `sin(PI * t^0.72)` |
| 3 | **The sole slides in turns** | from standing, left 23 cm, back 25 cm; back while walking 13 cm | 0.5 / 1.0 / 0.7 cm | `updateLegs`, `maxHold` and `dampAngle` of the standing foot |
| 4 | The toe is under the floor as the heel lifts | 2.2 cm on every step (session 2 measured 19 mm) | 0 | `cfg.toeRoll = 1` fixes it |
| 5 | Hand and forearm inside the thigh | 6% of the arm on a walk, 11% in a turn | 3-4% | `cfg.armClear = 1` fixes it |
| 6 | **Stops from a walk in 0.10 s**, and the hips jump | hips 0.92 m/s faster than the body; people take one or two steps | 0.10 s, 0.77 m/s | `Character.h:41`, `brake = 13` m/s² |
| 7 | Sets off with no shift of weight | first foot up after 0.02 s (people 0.3-0.5 s) | same | `Character`, `Locomotion::updateGait` |
| 8 | Both feet off the ground in the first steps of a walk | 0.08 s | 0.10 s | same |
| 9 | Turns 180° in 0.72 s | 4.6 rad/s | same | `Character.h:57` |
| 10 | After 9 s a "sprint" is slower than a jog | 2.6 against 3.3 m/s | same | `Character.cpp:180-219`, fatigue; a gameplay decision |
| 11 | Driver: feet through the floor, elbows bent the wrong way | 17 cm; sine of the bend +0.93 | 0; -0.39 | `Seated.cpp` |
| 12 | Rifle at the shoulder: the forearm is in the chest | 14% of the arm | 13% | `WeaponHold.cpp` |

One decision by the lead session cures most of it: build the player and the crowd through `planFor` instead of
`build(float)`, or make `bodyOwnShape` return 1 for everybody. Rows 1-5 and 11 then get the "planned person"
numbers, and the table `skeleton_gait_same.inl` has to be taken again. Rows 6-10 are in `Character`.

## Left over

| what | number |
| --- | --- |
| The trailing knee bends too fast as the weight moves over | 19 to 39° in 0.07 s, people about 0.2 s |
| The knee on a walk still does not get straighter | 15°, people 3-7°; any straighter and the joint snaps |
| Knee jolt on a jog and a sprint | 1577 and 1565 °/s in one frame |
| Both feet off the ground: turning back while walking / setting off | 0.18 / 0.10 s |
| Step at 5.7 / 6.0 / 7.0 years against the papers, which disagree with each other | -8.7 / +6.7 / +5.2% |
| A driver from 1.90 m up does not fit this cabin: hand in the thigh | up to 0.069 of the arm, the knee 37 cm from the middle |
| Rifle at the shoulder with short arms: forearm in the chest | 0.153 of the arm |
| An old person's rounder back (`BodyPlan::stoop`) is not posed: the field came after the last round | 0.14 rad for a man of 65, 0.23 for a woman |

Not checked: the running game (these people are not wired into it yet), stairs and slopes for children, snow and
ice, limping and fatigue in children, a child's running step rate against Schepens.

## Wiring

For the lead session. Line numbers as of 24 December.

**`Character`, `Physique`**
- Give a planned person `physiqueFor(age, female, height, build)` (or `makePerson`), not `makePhysique`: that one
  stops at 1.35 m and knows nothing of a child's strength. With only height and mass filled in, a two year old
  spins at 17 rad/s; with `physiqueFor` it is 6.5 rad/s, which is fine.
- `Character.cpp:66` multiplies the sprint by `speedScale()`, while `Physique.h:126` already has `sprintScale()`. A
  two year old runs 3.4 m/s instead of 2.5, a six year old 4.9 instead of 3.75. It should be
  `config.sprintSpeed *= p.sprintScale()`; an adult of 30 gets the same 6.16 either way. The other way is to take all
  three speeds from `gaitPaceFor(rig)` (`Locomotion.h`): the whole row was tested on those.

**Skinning.** `skinningMatrices(meshRig, rig.scale / meshScale)` knows one scale for the whole body. A planned person
has to be drawn through `BodyFit::palette`. Places: `Crowd.cpp:1172`, `CarPlay.cpp:812`, `main.cpp:4447`,
`Remotes.cpp:188, 195, 202`.

**Cars.** `SeatRig` is filled in `CarPlay.cpp:787` and `Remotes.cpp:176`; nothing changes for a driver.
- A passenger: `wheel = false`, `footPitch = 0`, and `pedal[i]` is the point on the floor plus `rig.ankleHeight`.
- `VehicleEntry.cpp:317`: `0.52f * scale` is the shoulder above the hips; a planned person needs `trunkScale` there.
- `VehicleEntry.cpp:365-366, 380-381` takes the ankle to the pedal. A planned person has the toes on the pedal and the
  heel on the floor, so the foot will hop at the end of getting in. Take the target from the finished `SeatedPose`.
- From 1.90 m up the seat has to run back 8-10 cm together with the drawn seat; it gives 3.5 cm now.
- A child seat, and keeping children from driving, is gameplay's decision.

**Chairs and objects.** `chairFor(rig, at, rot, seatHeight, seatDepth)` prepares a seat on any chair.
`WeaponGrip::thing(halfSize)` is the grip of an ordinary object, and the only one for children.

**Water.** Nothing to change: `Swimmer.cpp:43` uses `comHeight()`, and `physiqueFor` gives a child's (0.49 m at two).

**The movement modules and `src/body`** (other sessions' files, not touched). One `rig.scale` for the whole body is used in
the places below; legs need `legScale`, the trunk `trunkScale`, the feet `footScale`: `AirReact.cpp:63, 124, 190, 326`,
`Balance.cpp:28`, `BalancePose.cpp:154, 638-639`, `CarHit.cpp:376`, `Collapse.cpp:49`, `Dive.cpp:500`, `FallReact.cpp:136`,
`HitReact.cpp:86-108, 170, 182, 316`, `Stumble.cpp:112, 141`. `GetUp` and `HoodSlide` already use `legScale`.
- `Vault` and `Jump` take the leg lengths from the rig: a search found no single scale in them.
- `Melee.cpp:160, 228, 261, 357` uses `m_phys.scale()` (stature) where the reach needs `armScale`: an adult with short or
  long arms will miss by the difference. Fighting stays closed to children.
- `Knockdown`: the search found no use of the rig's scale; not run on children.
- `BalancePose.cpp:638` repeats the stance of `Locomotion::idlePlant`. A child's is wider (`m_b.width`), so the foot will
  shift when one module hands over to the other.
- The straighter knee (10° instead of 20°) lifts the hips of a standing planned person by about 1 cm. `Dive.cpp:940, 972` and
  `AirReact.cpp:178` still count on `legReach * 0.985`.

**`Crowd`.** `Crowd.cpp:164` adds plain metres to `stanceWidth`. `Locomotion` already multiplies them by the hips, so
nothing has to change.
