# Body movement: plan

A person falls, stumbles, grabs, rolls and gets up with their body, not with a canned pose.
The reference for the feel is GTA. All of it our own, on our own solver.

Written 23 December 2026. These are stages Ph8 and part of Ph9 from `docs/physics/PLAN.md`
(section 3.7), split into five parallel sessions.

"5–10" in the task is understood like this: **ten movements**, and every session goes
through **at least five rounds** of "looked at my own frames, found the worst, fixed it".

---

## 1. What exists

| Where | What it does | What about it |
| --- | --- | --- |
| `src/phys/Rigid.*`, `World.*` | rigid bodies, joints with limits and muscle motors, sleep, islands. 10 people (160 parts) = 1.65 ms per frame on one core | done, we build on this |
| `tests/phys_human.h` | a body of 16 parts of fixed height for solver tests | a model. There is no real body to a person's height and mass yet |
| `src/anim/Knockdown.*` | the race for balance (stayed up or fell), a pendulum fall, getting up along a path | we take the race and the get-up path. The fall itself is a pose: the arms do not brace, the body does not bend over a kerb |
| `src/anim/Vault.*` | step, vault, climbing up to 0.78 of height | we extend it: a wall taller than the person, hang |
| `src/anim/Jump.*`, `src/game/Jumper.*` | jump, stepping off an edge, hard landing | we add flight from a height and landing with a roll |
| `src/anim/Melee.*` | punches, recoil into the arm | the reaction of the one who was hit is barely visible now |
| `src/anim/Locomotion.*` | gait, swing of the foot, catching on an edge (`considerSnag`) | we do not touch it: another session is editing it now |
| `src/game/CarContact.*`, `Crowd` | a car pushes and knocks down | the hit ends in a pendulum pose, nobody lands on the bonnet |

## 2. Ten movements

| No. | Movement | Session |
| --- | --- | --- |
| 1 | The body is handed to physics and comes back without a jerk (pose → physics → pose) | A |
| 2 | Falling forwards, backwards and sideways: the arms brace, the head is protected, the torso twists | B |
| 3 | Falling from a height: flails in flight, lands according to the height (crouch, roll, broke something) | B |
| 4 | Rolls down stairs and slides down a slope | B |
| 5 | Stayed up: balancing steps, arm swings, grabs a wall or a railing | C |
| 6 | Tripped on a kerb, a step, someone lying down | C |
| 7 | Gets up: from the front, from the back, from the side; an injured person gets up differently | C |
| 8 | Reaction to a bullet and a fist in the part that was hit; clutches the wound, sinks, goes limp | D |
| 9 | Car: legs swept by the bumper, thrown onto the bonnet, flung off | D |
| 10 | Of their own will: dive with a roll, slide across the bonnet, hang and pull up onto a wall, jump out of a moving car | E |

## 3. How it is built

```
event (hit, edge, button)
        │
   BodyDirector ── picks a mode ──► BodyBehaviour (B, C, D, E)
        │                                  │  reads BodySense
        │                                  ▼  writes BodyGoal
        └────────────► ActiveBody: goal → motors, PhysWorld, parts → pose
                                           │
                             Pose ◄────────┘  Character::teleport / setDown
```

* `src/body/BodyTypes.*` is **done**, checked by `tests/body_types.cpp`. It is the
  contract: 16 parts, `BodySense` (what is happening to the body), `BodyGoal` (what the
  muscles are asked for), `BodyEvent` (what happened), `BodyBehaviour` (one skill).
* A behaviour knows nothing about physics. It can be written and checked on a `BodySense`
  taken from a pose (`senseFromPose`) while the core is not ready. Later on a real body.
* Only `ActiveBody` owns the physics. The agreed shape (session A puts it out first of
  all, the others count on it):

```cpp
class ActiveBody {
public:
    void init(const HumanRig& rig, const Physique& phys, PhysWorld& world);
    void takeOver(const Pose& now, const Pose& before, float dt);  // pose → parts, with velocities
    void release();                        // remove the parts from the world
    bool active() const;
    void impulse(Part p, const Vec3& J, const Vec3& at);
    void setGoal(const BodyGoal& g);       // once a frame, before PhysWorld::step
    const BodySense& sense();              // after PhysWorld::step
    void writePose(Pose& out) const;       // parts → pose, bones do not change length
    float worstJointError() const;         // rad past the limit
    float deepest() const;                 // m below the surface
};
```

* The target pose is computed like all poses in the engine: `Spring1` springs, paths,
  two-bone IK. There are no ready-made clips.
* Nearby (up to 60 m) a person falls with the body, farther away the `Knockdown` pendulum
  stays.

## 4. Who owns what

All five work **in one folder** `C:\projects\person`, so a file is edited only by its
owner. The others read it.

| Session | Own files |
| --- | --- |
| **A `body-core`** active body | `src/body/ActiveBody.*`, `src/body/BodyDirector.*`, `tests/body_stage.h` (the shared stage for shots), `tests/body_core*.cpp`, `docs/body/core.md`. Only it may edit `src/phys/Rigid.*`, and only if there is no other way |
| **B `body-fall`** falling | `src/body/FallReact.*`, `src/body/AirReact.*`, `src/body/Tumble.*`, `tests/body_fall*.cpp`, `docs/body/fall.md` |
| **C `body-balance`** balance and getting up | `src/body/Balance.*`, `src/body/Stumble.*`, `src/body/GetUp.*`, `src/anim/Knockdown.*`, `tests/fall_and_rise.cpp`, `tests/body_balance*.cpp`, `docs/body/balance.md` |
| **D `body-hits`** punches, bullets, car | `src/body/HitReact.*`, `src/body/CarHit.*`, `src/body/Collapse.*`, `src/anim/Melee.*`, `tests/melee_fight.cpp`, `tests/body_hits*.cpp`, `docs/body/hits.md` |
| **E `body-acro`** acrobatics | `src/body/Dive.*`, `src/body/Climb.*`, `src/body/HoodSlide.*`, `src/body/BailOut.*`, `src/anim/Vault.*`, `src/anim/Jump.*`, `src/game/Jumper.*`, `tests/vault.cpp`, `tests/jump_*.cpp`, `tests/body_acro*.cpp`, `docs/body/acro.md` |

`src/body/BodyTypes.*` is shared: a field may be **added** (with a default value), but not
renamed and not given a new meaning. After an edit, run `body_types`.

**None of the five touches**: `src/main.cpp`, `src/game/Crowd.*`,
`src/game/Character.*`, `src/anim/Locomotion.*`, `src/game/CarPlay.*`,
`src/anim/VehicleEntry.*`, `src/render/*`, `shaders/*`, `docs/README.md`,
`CMakeLists.txt`. There is someone else's uncommitted work in them right now. Whatever is
needed in these files is written in the `## Wiring` section of your own document: file,
place, exact lines. The lead session inserts them.

## 5. Rules

1. **Commit nothing, do not change the branch, do not call `git stash` / `checkout` /
   `reset`.** The tree holds other people's uncommitted edits.
2. Your own build folder: `node tools\phys\ctest.js <test> --wx --dir build_body_<name>`.
   `build\`, `build_phys\` and `build_body\` belong to others. Kill only your own
   processes, by id.
3. `CMakeLists.txt` builds everything from `src/` wholesale. A file in `src/body/` that
   does not compile breaks the game for everyone. So write in coherent pieces and build
   right away with `/W4 /WX`.
4. A number before a picture, a picture before the word "done". The test measures, the
   shots are looked over by eye (BMP → PNG, a sheet of 6–12 frames per movement).
5. At least five rounds. In each: shoot a sheet, write down the worst, fix it, record it
   in your own document as one line "was → now" with a number.
6. Check on three bodies: 1.55 m / 46 kg, 1.79 m / 73.7 kg, 1.96 m / 108 kg, at
   30, 60 and 144 frames per second, and 1 km from the origin.
7. If someone else's file does not build, wait a minute and retry. Do not fix what is
   not yours.

**Traps already found**

* In the rig the left side is **−X** (`HumanRig::upperarm[0]`), while in
  `tests/phys_human.h` left is +X. Do not carry the sign of the limits over blindly.
* The `chest` bone sits high in the ribs. The middle of a part is `partCentre`, not the
  midpoint between two bones.
* Far from the origin `float` gets coarse and the joints tremble. The check at 1 km is
  mandatory.
* Foot sliding is not visible in `pose.worldPos`. You have to run a mesh vertex through
  the skinning matrices, like `tests/body_size.cpp`.
* `ctest.js` puts `tests\vault.cpp` and `src\anim\Vault.cpp` into the same `vault.obj`,
  and the build fails with "Permission denied". A test name must not match a module name.
* Do not launch an exe from a path that contains `-person`: the `-person` switch is picked
  up in the path.

## 6. What counts as done

| No. | Done when |
| --- | --- |
| 1 | pose → physics → pose: no bone jumps more than 1 cm per frame beyond its own velocity; bone lengths ±1 mm; a joint past its limit by no more than 5°; 16 bodies ≤ 3 ms per frame on one core |
| 2 | a 180 N s push in the chest: the hands touch the ground before the chest and the head in at least 9 of 10 forward falls; the head does not hit faster than 3 m/s; backwards and sideways the chin and the shoulder do their job; no more than 2 cm into the ground |
| 3 | 1.5 m: crouched and walked on; 3.5 m on the move: roll, on their feet in 1.2–1.8 s, touchdown 8–8.5 m/s; 3.5 m from standing: a fall; 8 m: did not get up unaided |
| 4 | eight steps: the body makes it to the bottom, does not get stuck and does not tremble; on a 35° slope it slides, on 10° it stops |
| 5 | 60 N s rocks a 75 kg person without a fall, 180 N s drops them (thresholds agree with the `Knockdown` race to within 15%); a wall or railing at 0.6 m raises the threshold, the hand rests on the surface ±2 cm |
| 6 | a 15 cm kerb at a walk: a step and stayed up; at a run: arms forward and a fall; the foot does not pass through the edge |
| 7 | up in 2.5–4 s no farther than 0.5 m from the pelvis, from either side; an injured leg carries no weight; the transition into the gait has no jerk |
| 8 | the reaction starts no later than 50 ms and in the part that was hit; the person keeps walking if the hit is weak; the hand finds the wound ±5 cm; a dead body settles within 3 s and falls asleep |
| 9 | hatchback at 40 km/h: the legs take the bumper, head on the bonnet or windscreen after 0.08–0.16 s, flung 7–15 m; 50 km/h: 11–20 m; at 10 km/h a push without a fall |
| 10 | roll: the pelvis no lower than 0.15 m, on their feet in 0.9–1.3 s with a speed ≥ 60% of the entry speed; a wall up to 1.35 of height is taken from a hang, anything taller is not; from a car at 40 km/h the body rolls and sheds the speed, at 10 km/h it steps out walking |

## 7. Order

1. All five start at once. First of all (in the first half hour) A puts out `ActiveBody`
   and `tests/body_stage.h`, rough as they may be. Meanwhile B–E write decisions and poses
   on `senseFromPose`.
2. After that each runs their skill on a real body and does the rounds.
3. When all five have finished, the lead session:
   * inserts the "Wiring" sections into `main.cpp` and `Crowd.cpp`;
   * builds the game, runs all the old movement tests (`fall_and_rise`,
     `melee_fight`, `jump_logic`, `vault`, `crowd_collision`, `street_bodies`,
     `body_size`), compares with what was there before;
   * shoots the ten movements in the game itself.

The bonnet and windscreen in item 9 are made of boxes for now. Real crumpling panels will
come from the car session (the `.claude/worktrees/car` tree), the joint is described in
`docs/body/hits.md`.

## 8. Second wave: 15–20 sessions for improvement

On 23 December 2026 the user asked: after the first five, launch another 15–20 sessions
that improve the same things and check everything the same way. The lead session launches
them. Sessions A–E do not start it.

**When.** The first five have finished, their "Wiring" is inserted, the game builds, the
old movement tests are no worse than they were. Not earlier: what has to be improved is
what shows in the game, not only on the bench.

**How topics are chosen.** The lead session shoots the ten movements in the game and reads
the five final reports: what is red, what is unchecked, what looks worst. The weak gets a
session first. Below is a draft, not a finished list.

| Group | Possible topics |
| --- | --- |
| Falling | forwards at a run; backwards and sideways; height and landing; stairs and slopes; water and soft ground |
| Balance | steps and arms; grabbing walls, railings, cars; stumbling and ice; a crowd where people knock down and catch each other |
| Getting up | from the front and from the back; injured and tired |
| Hits | fist; bullets by zone and the injured walk; going limp and lying bodies |
| Car | bonnet and windscreen on real crumpling panels; jumping and falling out of a car |
| Acrobatics | rolls; hang and walls; bonnet and obstacles at a run |
| General | weapons and items in hand during a fall; speed and distant people; sound and traces of falls; saving and network |

**The rules** are the same as in section 5, plus three more:

1. One file, one owner. If two topics run into one module, they go in turn, not together.
   So the wave may go in batches.
2. Each session starts by measuring "before" on the current build and ends with the same
   measurement "after", on the same seeds and the same three bodies.
3. After each batch the lead session runs all the movement tests together: improving one
   movement must not spoil another.

## 9. State on main, 2026-12-24: committed unfinished

The five sessions were paused by the user before they finished. What they had is on main because it
builds with `/W4 /WX`, alone and inside the game, and nothing in the game includes it yet. It is not
accepted: section 6 is not met, and the game must not be wired to it until these lines are green.

"Before" is e990438 plus the body files. "Merged" is 5cfffba, all branches together, with b6b26a7.
Several tests ran at once on a busy machine; only `body_core_many` was timed without our other tests
beside it, and other sessions were still working.

| Test | Before, ok / FAIL | Merged, ok / FAIL | What is red on merged main |
| --- | --- | --- | --- |
| `body_types` | 34 / 0 | 34 / 0 | |
| `body_fall_logic` | 57 / 0 | 57 / 0 | |
| `body_core` | 200 / 2 | 202 / 0 | |
| `body_core_many` | 56 / 2 | 56 / 2 | time per frame: 3.6 ms falling and lying, 4.3 ms with both hands reaching |
| `body_core_director` | 84 / 22 | 87 / 19 | drawn joints 7-14 deg past the limit, 26 after 180 N s at a walk; landings not counted after 180 N s; `holdDown` lets the body up; a body meant to stay down does not fall asleep; two identical runs differ |
| `body_fall` | 87 / 6 | 79 / 14 | stairs, see below; hands reach the ground first in 80-87% of falls; 80% stop on a 10 degree slope, all should; the 1.55 m 46 kg body after a 180 N s push (0.567) |
| `body_balance` | 38 / 18 | 39 / 17 | a carrying foot slides 10-15 cm on the mesh; jerk into the gait 4 times the allowed; the rail is missed in 8 of 36; 4 fall on ice at a walk; 21 nearly dead do not get up |
| `body_hits` | 75 / 13 | 74 / 14 | head meets the bonnet or windscreen in 81-89% (95% wanted, 90% in the last scene); longest throws 15.4 m of 15 and 20.9 m of 20; the mirror misses 1 in 6 |
| `body_acro` | 99 / 10 | 99 / 10 | hand 24-25 mm into the ground, 73 mm off a kerb; knee folds to 152 deg; hood slide sinks 0.22 m into the metal and a leg jumps 0.51 m in a frame |

**Stairs, the first job for `body-fall` and `body-acro`.** On merged main a body gets to the bottom of
eight steps in 61-64% of falls (99% before), and the rest stop on the way or creep. Physics commit
692b16a made `StaticWorld::raycast` exact. The old ray, near the edge of a step, returned the side of
the step instead of its top, and the roll (`BodyShape::gap` in `Dive.cpp`) was tuned around that. The
new ray is right: retune the roll, do not bring the old ray back.

**Rays in body code go through `probeWorld`** (`src/body/Probe.h`), not through `raycast`: a ray that
starts inside a shape gets depth 1 and a normal along itself from `raycast`, which is neither a
distance nor the way out.

Not started: `BailOut` (leaving a moving car), the running jump, and the Wiring sections of the five
session documents (`core.md`, `fall.md`, `balance.md`, `hits.md`, `acro.md`).

`src/anim/Melee.*` and `tests/melee_fight.cpp` belong to the `touch-fist` session since 2026-12-24
(`docs/touch/PLAN.md`), not to `body-hits` as section 4 says.
