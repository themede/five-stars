# Movement on any body

Session 4 `skel-motion`. Files: `src/anim/Locomotion.*`, `Seated.*`, `Swim.*`, `WeaponHold.*`. The plan:
[PLAN.md](PLAN.md), the bones: [rig.md](rig.md). Started 23 December 2026, last round 25 December 2026.

Tests, all built the same way:

    node tools\phys\ctest.js <test> --wx --dir build_skel_motion

| test | what it does |
| --- | --- |
| `skeleton_gait_same` | the old adult, bit for bit |
| `skeleton_gait_logic` | the numbers of the whole row. Takes parts by name (`measured walk jog sprint turns stops crouch stand sideways chair passenger driver tread crawl glide box ready rifle pistol`); `--table` prints every person |
| `run_form` | the adult's jog and fresh sprint against published measurements of people |
| `leg_tangle` | the player's own controller with A and D pressed back and forth, corners, side steps: do the legs go through each other. `--scenes` prints each scene, `--series <n> <hz>` frame by frame |
| `skeleton_gait_adult` | a report on the ordinary adult; it cannot fail. `--series` prints frame by frame |
| `skeleton_gait_view` | sheets of eight frames: `<motion> [name]`, motions `walk jog sprint turn crouch stand start stop spin sit ride drive tread swim glide carry aim`; the name `adult` puts the old 1.79 m body beside a planned man of 1.76 m |

Two words used below:

- **the old adult** is the body of `build(float)`: today's player and crowd;
- **a planned person** is `build(planFor(...))`: any age, any height.

**24 December 2026, later: the old gait is gone.** The user asked for it. On foot the body of `build(float)`, the
player and the crowd, now walks, runs and turns like a planned person: `Build::tidy`, `cfg.toeRoll` and `cfg.armClear`
were removed from `Locomotion`. Seats and water still keep the old adult. "Before" and "old adult" below are history.

## The walk

25 December 2026, branch `claude/gait-crooked-b780ee`. The user: people "walk crooked", and above all the way the feet are
moved. The walk was still the old one, a foot carried along an arc over the ground with the legs following by IK. It is
now swung from the joints like the run (`Locomotion::planWalk`, `rollWalkingFoot`, `walkRise`, `swingRunningLegs`).

What was seen, most visible first, and what came of it. The adult at 1.45 m/s, 60 fps:

| fault | before | now | people |
| --- | --- | --- | --- |
| Walks on bent legs: least knee of the standing leg / late in the stance | 14-16° / 31-40° | 7° / rises only with the heel | 5-8° |
| Flat-footed: pitch of the sole as the toes leave | 17-29° | 59-63° | 55-60° |
| Feet apart, heel to heel across | 21 cm | 14.5 cm | 8-14 cm |
| The foot swings round outside instead of past the other leg | 6 cm | 1-2 cm | about 1 cm |
| ... and is carried high, toes in the air | 8 cm | 2-3 cm | 1-2 cm |
| The stop: halts in 0.1 s, a foot out in front, then both feet up for 0.15 s | yes | one step under the body, the other foot closes | |
| Hips twist / head turns with every step | ±14° / ±12° | ±5° / ±2° | ±4-5°, head still |
| Hips: flat, then a drop of 3 cm in 0.05 s | yes | an even rise and fall of 3 cm | about 4 cm |
| Round a corner both feet are in the air | 0.17 s | not at 90° | never |
| Setting off, the second step comes a third of a second late and leaves flat | yes | even from the second step on | |

- **When.** `m_walk` is the share of it: from 0.25 to 0.80 m/s, straight ahead only, and none of it crouched, limping,
  in a sharp turn, on a toddler, on ice, on stairs (the ground is looked at 0.75 s ahead), when pushed along without
  wanting to go anywhere, or with somebody lying at his feet (`stepCarefully`, called by `Underfoot`). There the old
  careful step is still used. A run takes over through `m_run`.
- **The heel** comes up because the leg behind has run out of length, not by a curve of time: the pitch is solved so
  that the knee keeps to its plan.
- **The hips** are as high as a nearly straight leg lets them be, lowest between the feet. The leg in the air no longer
  pulls them down in one frame: they go down evenly to where the landing foot can be reached.
- **Corners.** The foot in the air hurries so as to be down before the standing one is twisted past 30° (`Leg::hurry`);
  the standing one waits for it.
- **First step.** The gait clock runs with the first step (`m_tick`), not with the speed of a man hardly moving.
- **Stop.** `Character` brakes a walker who lets go more softly (`strolls`); aiming and changes of direction are as sharp
  as before.
- **To the physics.** A foot taken at the push-off is turned further out of the ground and eases back more slowly
  (`ActiveBody::flattenFoot`, `write`).
- **Down from a low crate** he has just climbed (0.35 m, at a walk): the foot over the edge fell 14 cm in one frame and the
  hips 5 cm. What holds a sole out of the ground is now let go like a falling foot (`HeroMotion::m_lift`), and the hips
  follow a landed foot at a speed that grows (`gently`). At 144 fps the knee jolts 7 m/s instead of 32, the hips 3.3
  instead of 6.4.
- The left and the right leg measure the same. In the run, a difference of up to 10° between them at 60 fps is one frame
  of the fastest part of the stride, not a limp: at 144 fps it is gone.

### Filming it

    build\person.exe -rundemo 90 -route z0.7,ow3.3,1.5 -front 3 -turn 90 -bones b.csv -shot 5.3 -sequence 4 -nohud -clear -hour 12 -notraffic

`-route` is a timetable for the player's keys, in the letters of `-keys`, turned with `-rundemo`: `o` walk, `f` sprint,
`w a s d`, a number of seconds after each. Begin it with a letter (`z0.7` stands still). `-bones` writes every bone of the
player (id -1) and of everybody within 14 m, each frame. `-keys` and `-at` had stopped reading their values and do again.

### Left over in the walk

- The trunk leans into a corner at a walk by up to 13° and the head leads by 45°; people about half of that.
- Sideways, backwards and on stairs it is the careful step, on more bent legs than need be.
- The first step out of a stand is still taken off a flat foot.
- `touch_floor`: three rows of stepping over somebody are red (0.032-0.036 m, limit 0.03) that were 0.029 at the most.
  Started 10-30 cm further away the old walk fails such rows too (shins 0.037-0.050).
- `people_run`, a man falling in front of a jogger: he keeps 0.279 of his way, limit 0.30, before 0.569. Moved in time by
  0.1-0.4 s it is 0.51-0.70, as before; the old walk was not seen to fail it.
- `touch_contact`, `body_hits`: looked into on 25 December, start moved by 7-10 cm at a time, old walk against new.
  Leaning on each other fails 31 times instead of 40, six in a huddle 15 instead of 19: more red rows were one start.
  The late bullet is 1 shot in 360, the old walk had later ones (0.100 s against 0.067).
  **Real:** past the shoulder of somebody who stands (30 cm off the line, 60 fps) a walker was held up in 7 of 14 meetings
  instead of 1. Two forearms that hang met head on, and `armGive` lets no arm swing back past its own thigh. The branch
  `claude/people-bump-eb184c` lets nobody stick at a shoulder: 0 of 14 there with this walk.
- Turning straight back at a walk, both feet are off the ground for one frame.

## The run

24 December 2026, branch `gait/run`. The user looked at the run in the game and called it disgusting: it was the walk
played faster. He ran sitting down, trunk upright, arms hanging, no push and hardly any flight; a corner at a sprint was
a skid of eight metres. Now a run is a gait of its own (`Locomotion::planRun`, `runBounce`, `swingRunningLegs`):

- `m_run` goes from 0 to 1 between about 2.0 and 2.6 m/s (of the reference leg). At a walk it is exactly 0 and nothing of
  the run is computed: walking straight ahead measures the same as before.
- The table `kRun[]` at the top of `Locomotion.cpp` says what a runner looks like at 2.2, 3.3 and 6.2 m/s: the angles of
  the knee, thigh, sole, trunk and arms. The length of the stride and the time on the ground are not chosen, they follow
  from the leg being nearly straight as it lands and as it leaves.
- The hips fall freely between two feet and are thrown up again by the one on the ground.
- The leg in the air takes over the angles and the speed it had on the ground, folds, drives the knee and lands with the
  speed the ground will have under it. That is what took the jolt out of the knee.
- Sideways and backwards (aiming, fists up) nobody runs like this: there it is still the quick walk.

`tests/run_form.cpp` measures the adult like a motion capture lab, at 30, 60 and 144 fps, against published ranges. The
adult at 60 fps, before (merge/all, e669737) and now:

| | jog 3.3 m/s: people | before | now | sprint 6.2 m/s: people | before | now |
| --- | --- | --- | --- | --- | --- | --- |
| knee as the foot lands, deg | 13 (8-26) | 16 | 24 | 12-28 | **47** | 30 |
| knee under the load, deg | 44 | **38** | 44 | 36 | **55** | 50 |
| knee folds in the swing, deg | 106 | 93 | 104 | 123 | 117 | 122 |
| thigh in front / behind, deg | +35 / -25 | **+46 / -14** | +37 / -25 | +52 / -28 | +58 / **-7** | +51 / -27 |
| foot on the ground / both in the air, s | .25 / .10 | .23 / .10 | .23 / .13 | .16 / .14 | .11 / .17 | .13 / .17 |
| steps a minute | 169 | 180 | 169 | 198 | 214 | 198 |
| hips rise and fall, cm | 8 (6-9) | **2** | 5 | about 7 | **2** | 6 |
| trunk leans forward, deg | 6.5 | 4 | 8 | 9 | 7 | 10 |
| elbow, least to most bent, deg | 82-101 | **39-51** | 83-101 | most 105 | **78** | 108 |
| upper arm in front / behind the trunk, deg | behind 38 | 30 | 46 | 22 / 56 | **1 / 41** | 20 / 60 |
| knee's speed jumps in one frame, deg/s | | 1102 | 751 | | 781 | 992 |

Bold is outside what people do. Two things to know about it:

- The knee under the load of a sprint stays at 50. With the 36 of the paper the hips can not come down as far as they
  fall in the flight; 46-50 is as straight as this body gets.
- The last row of the sprint did not get better at a steady speed. The leg moves more now (the thigh covers 78 degrees
  instead of 65), and the old one hid the landing in a knee that was bent all the time. The 1265 and 1501 deg/s that
  `skeleton_gait_adult` reported for a jog and for its "sprint" (a tired one of 2.6 m/s) are 728 and 1197 now.

The lean was first set to the mean of the papers (6.4 degrees on a jog). In the game that still looked upright, so it is
now in the upper half of what they measured.

**Out of breath.** Holding Shift for eight seconds used to end in a "sprint" of 2.6 m/s, slower than a jog, and the breath
never came back. Now a winded runner drops to an ordinary jog, pants for three seconds and gets his breath back while
jogging; with Shift held he sprints again by himself. Only somebody badly hurt sinks to a walk.

**Arms.** `keepArmsClear` sees the knee coming (where it will be in a few frames, never further than 0.22 of the leg) and
keeps the wrist under 4 m/s against the chest. In a cut the arms swing shorter with the elbow higher (`m_armCalm`). The
two red lines of `skeleton_gait_logic`, an arm inside the body in turns (0.066) and at a crouch (0.095), are green with
the limits as they were.

### Steering

`Character.cpp`. Until now the body turned and the speed did not: a sprint went on along the old line for a second. The
feet now take the speed round with the body (`carry`), up to 20 m/s² (`plantAccel`); that is more than the 12 or so of a
good athlete, on purpose, because in a game steering comes first. A runner brakes into a corner and turns round faster
than a walker. Ice still slides.

| at 60 fps | before | now |
| --- | --- | --- |
| sprint, 90°: moves the new way after | 1.77 s | 0.42 s |
| ... and is carried on along the old line for | 7.88 m | 1.63 m |
| ... the speed points past the face by | 66° | 11° |
| sprint, 180° | 1.53 s, 5.58 m | 0.72 s, 1.65 m |
| sprint, 45° | 1.58 s | 0.22 s |
| jog, 90° | 0.73 s, 1.70 m | 0.33 s, 0.71 m |
| jog, 180° | 1.30 s, 1.33 m | 0.68 s, 0.60 m |
| walk, 90° / 180° | 0.65 / 1.12 s | 0.55 / 0.95 s |
| from standing to a jog, 90 % of the speed | 0.68 s | 0.42 s |
| from standing, running off the other way: faces it after | 0.72 s | 0.60 s |

`testCutDrifts` of `character_logic` demanded the skid. It was rewritten openly as `testCutHolds` and now demands the
corner; it is the only test whose meaning was turned round, and no limit of another test was loosened.

**Stepping sideways** with the fists or a gun up had an old fault: a foot jumped 20 cm in one frame and the hips fell
15 cm after it. The foot that landed was making room for a step the other one had not taken yet. New part `sideways` of
`skeleton_gait_logic`: fastest foot 4.2 m/s, it was 23 to 31.

### Left and right

24 December 2026, branch `claude/gait-sideways-cc1e79`. The user played and saw the legs tangle when he went left and
right. `tests/leg_tangle.cpp` presses those keys: 96 scenes at 30, 60 and 144 fps, with the legs as thick as the drawn
ones. The worst of all scenes:

| | before | now | limit |
| --- | --- | --- | --- |
| free: a foot inside the other one (minus is a gap) | 7.2 cm | 0.7 cm | 1.5 cm |
| free: a shin inside the other one | 2.3 cm | 0.4 cm | 1.5 cm |
| free: fastest ankle (straight sprint: 10.7) | 43.4 m/s | 16.4 m/s | 17 m/s |
| free: its speed jumps in one frame by (straight sprint: 4.5) | 37.5 m/s | 8.7 m/s | 10 m/s |
| free: the hips rise or fall | 2.05 m/s | 2.13 m/s | 2.2 m/s |
| gun or fists up: fastest ankle | 18.5 m/s | 8.5 m/s | 17 m/s |
| gun or fists up: its speed jumps in one frame by | 12.8 m/s | 4.6 m/s | 10 m/s |
| gun or fists up: the hips rise or fall | 3.47 m/s | 1.81 m/s | 2.2 m/s |

What was wrong, and what `Locomotion.cpp` does now:

- A foot in the air kept to a line drawn in the world as it left the ground. The body turned under it, so the line went
  through the other leg or far out to the side. Now the line turns with the body.
- Clear of the standing leg meant pushed away from it, to whichever side the foot happened to be on. Now each foot stays on
  its own side (`cfg.legClear`), with more room when the standing shoe is turned in.
- When the other foot stepped early, the clock of the step jumped and the foot was thrown after it. Now the landing
  moves along with the body.
- A running leg goes sideways on a smooth curve in the body's frame, and lands no wider than `cfg.runWidest`.
- A standing foot rolls at a limited rate, so the heel does not slap down when the step changes.
- `Character.cpp`: in a tight turn the speed shook between two values every frame. It is solved for now (`intoCorner`).

Straight ahead at a sprint the shoes now pass 3.5 cm apart; it was 9.6. The four rows on foot of
`skeleton_gait_same.inl` (on foot, rough ground, armed, armed on rough ground) were taken again on purpose; the car and
the water did not change by a bit.

### Looking at it

    build\person.exe -rundemo 0 -front 4 -turn 90 -fists -nohud -clear -hour 12 -notraffic

`-rundemo [degrees]` runs the player through a jog with a corner each way and back, then the same at a sprint; the
degrees turn the whole path. With `-front` the camera stays on one side of the street (`-turn 90` from the side, `-turn 0`
from ahead). `-weapon 3` instead of `-fists` puts a gun in his hands. `-sides 0.6` presses left and right instead, changing
every 0.6 s: walked, jogged, sprinted, five seconds each; `-rundemo 90 -turn 90` keeps him off the bench. With `-shot 15 -sequence` every second frame is saved.

### Not solved

- Setting off sideways at a sprint, the hips drop at up to 2.1 m/s for three frames as the first long step lands.
- `rig_retarget`: the worst jerk of a child's joint is 0.0036 m a frame a frame, before 0.0032, limit 0.001. Legs eased
  into their full length (`Retarget.cpp`) took it down from 0.0067; what is left is the hand of the girl of 12.
- `touch_floor`: stepping over somebody's hips at a walk goes 0.064 m deep, before 0.059, limit 0.03. At a jog all of it
  is green (0.021, before 0.028).
- Aiming and going backwards, the hips still jerk (62 mm a frame a frame at 3.8 m/s, before 58): a backward step is a
  forward one played with the wrong end of the foot first.
- **Running into something** is not the run: `Crowd::impactWall` hands the player to `Knockdown`, which stands him up with
  his arms out for a second or two, or lays him flat, even for the end of a bench.

### Sources of the run

Legs and trunk: Fukuchi 2017 (PeerJ, PMC5426356; the row of 3.3 m/s), Lin 2023 (Sensors, PMC10708829), Bohm 2025
(R Soc Open Sci, PMC12014234), Clark 2020 (Biol Open, PMC7595692), Robinson 2025 (Sci Rep, PMC12484578), Miyashiro 2019
(PMC7739839), Ho 2021 (PMC8516606), Lahti 2020 (PeerJ, PMC7747683), Lang 2023 (Sports, PMC10611096), Jiménez 2026
(PMC13608732), Wilk 2025 (PMC11656458), Dorn 2012 (J Exp Biol 215:1944), Dewolf 2016 (J Exp Biol). Arms: Tsai 2004 and
Nemtsev 2015 (ISBS), Yegian 2019 (thesis, Harvard), Okajima 1996 (Japanese, 9(1):49-56). Trunk and pelvis, abstracts
only: Teng & Powers 2014, Preece 2016, Nagahara 2018.

Weak spots: Lin measured on a curved treadmill without a motor; the landing angles of Bohm are probably low and the two
disagree (28 against 12 degrees at 6.2 m/s). Not found for 6.2 m/s: the arms, the foot at landing, and the rise and fall
of the body above 5.5 m/s; those are carried on from slower speeds.

## What keeps the old adult in place

`skeleton_gait_same` runs the body of `build(float)` through six scenes (on foot, on rough ground, with
a weapon, with a weapon on rough ground, in a car, in water) at 4 heights and 30/60/144 fps, and compares a
hash of the 26 bones, the gait numbers and the grips with a table taken from the code before the first edit
(23 December). The four rows on foot were taken again on 24 December, last after "The run". Any change to the old adult, even by one bit, fails the test.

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
| 10 | After 9 s a "sprint" is slower than a jog. **Fixed**, see "The run" | 2.6 against 3.3 m/s | same | `Character.cpp`, fatigue |
| 11 | Driver: feet through the floor, elbows bent the wrong way | 17 cm; sine of the bend +0.93 | 0; -0.39 | `Seated.cpp` |
| 12 | Rifle at the shoulder: the forearm is in the chest | 14% of the arm | 13% | `WeaponHold.cpp` |

One decision by the lead session cures most of it: build the player and the crowd through `planFor` instead of
`build(float)`, or make `bodyOwnShape` return 1 for everybody. Rows 1-5 and 11 then get the "planned person"
numbers, and the table `skeleton_gait_same.inl` has to be taken again. Rows 6-10 are in `Character`.

## Left over

| what | number |
| --- | --- |
| The trailing knee bends too fast as the weight moves over | 19 to 39° in 0.07 s, people about 0.2 s |
| The knee on a walk still does not get straighter | was 15°; 7° since "The walk", people 3-7° |
| Knee jolt on a jog and a sprint | was 1577 and 1565 °/s in one frame; 677 and 1224 since "The run" |
| Both feet off the ground: turning back while walking / setting off | was 0.18 / 0.10 s; one frame / none since "The walk" |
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
