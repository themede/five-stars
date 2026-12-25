# Getting up and catching himself

Session `get-up` of [ROUND2.md](ROUND2.md), branch `claude/get-up-67ffe8`, 2026-12-25.

## What the game does now

| Moment | Before | Now |
| --- | --- | --- |
| From the front | The body bends in the air and the pelvis goes straight up; hands and feet touch nothing | Palms under the shoulders push, a knee comes under, the other foot is planted, the last hand leaves the thigh |
| From the back | The same, mirrored | Up over an arm to sitting, feet under, a squat, up |
| From a side | Snapped to front or back | Over elbow and knee |
| Pace | One time for all | Longer after a hard landing, with injuries, out of breath, from the age of 40 |
| A trip or a slip at a walk or a jog | Always a fall: the blow at the ankle was under `sweepHeight` | One to three real steps, head down, arms out; at a full run still a fall |
| A wall within reach meanwhile | Nothing | Palms on it |

Kerbs and people lying down: the player only dips and keeps the stick. That is the user's decision of 2026-12-25 (the player is
steady, others react), so it was left alone. A pedestrian who trips over somebody goes through `trip()` and gets the steps.

## The player is steady (the user's word, 2026-12-25)

| | The player | An NPC |
| --- | --- | --- |
| Trip or slip up to a jog | Steps, always ends on his feet; steers all through; with a key held has the stick back after 0.35 s with 0.5 to 1.0 of his speed | Steps, may lose the race and fall |
| The same at a run | A broken stride: a dip and 0.2 to 0.4 of the speed gone, the stick is never taken | A fall |
| Slip at a jog with no key held | The same broken stride | Steps |
| Getting up | 1.3 to 1.6 s from any pose; a movement key starts it 0.15 s after he lies still | 1.5 to 2.7 s for a sound adult, longer by age, hurt and breath |

Switches: `Recover::setSteady`, `Rise::setQuick`, `Knockdown::setWantsUp`. Steady is off while he is unconscious or collapsing,
so that he still goes down then. `getup_game player`: 24 cases, 60 runs each at 15 to 144 fps, no fall in any.


- `GetUp` and `StepRace` (`Balance.*`) plan where hands, knees and feet stand and when. `BalancePose` draws that.
  They were made for the physical body. **Drawn** mode (`setDrawn`, `BodyPoser::drawn`) is the same plan shown as it is:
  no physics corrects it, so the poser itself keeps planted parts on their spots.
- `Rise` runs `GetUp` for `Knockdown` from Down to None. `Recover` runs `Stumble` for a trip or slip in Stagger.
  Both work in substeps of at most 1/90 s, and take the starting pose through `senseFromPose`, so any lying pose will do.
- `RiseGround` collects ground height, loose lids and solids near him once, at the start.
- Values that differ between the two modes go through `tempo(drawn, carried)`. The physical body keeps its old numbers.

Traps met on the way:

- The plan listening to its own drawn pose slows itself down (hips from 1.4 to 0.45 m/s) and can lock with both knees
  bent for good. In drawn mode the plan never reads the pose back.
- A correction repeated 20 times a frame applies a small weight 20 times: use the share of each round.
- Limits that switch on in one frame (ankle, elbow, knee) are what a jump looks like at 144 fps. Fade them.
- `film.ps1`: no quotes round the `-cam` value. With them the view is ignored without a word.

## Wiring

Everything is off with `-oldrise`; a `Knockdown` with no hook set behaves as before.

`src/main.cpp`:

1. `RiseWorld riseWorld` with ground, lids and obstacles; `heroRise`, `heroSteps`, and the makers `riseOf`, `stepsOf` for the crowd.
2. `heroFall.setRise`, `heroFall.setSteps`, `crowd.setRise`, `crowd.setSteps`.
3. `heroRise->setQuick(true)`; each frame before `heroFall.update`: `setLimp` on both, `setHurry(moveDir)` and `setSteady(...)` on
   `heroSteps`, `heroFall.setWantsUp(...)`.
4. Demos: `-risedemo <deg>[,<m/s>]`, `-tripdemo <gait>[,<stick held>[,<ice>]]`.

**Outside my files.** `Knockdown.*` and `Crowd.*` belong to `people-bump`, who read the change and agreed (2026-12-25):
staggers from a push or a blow are theirs, a trip or slip caught with steps is here. Steps that are lost never floor
the player (`cfg.peopleProof` in `hookedSteps`); a blow in the middle of them becomes an ordinary stagger. A trial merge with `claude/people-bump-eb184c` (52caf95) has no conflict,
and `touch_bump`, `fall_and_rise`, `crowd_motion` pass in it; the game was not built from it. What changed:

- `src/anim/Knockdown.*`: `RiseHook` with `setRise`/`rise`, `StepHook` with `setSteps`, `setWantsUp`; the hand-over in `update`,
  `loseFeet` and `reset`.
- `src/game/Crowd.*`: `setRise`, `setSteps`, and the limp passed to the rise hook.

Agreed with `fall-real` (2026-12-25, not written yet, a step for after both branches are merged): `BodyPerson` carries
the player's fall until the end of its Lie (still, pause over, not held down), not the first Down frame: `phase()` says Down
while the limbs still settle. Then it lets the parts go and `Rise::begin(body, drawn pose, landingSpeed())` takes the pose; if that says
no, the director's own `GetUp` goes on. While `Rise` draws, `heroParts.watch(dt, body, pose)` is called each frame, so that a hit can
`take()` the body back at its real speed. The movement key (`setWantsUp`) then has to shorten their Lie, since `Knockdown` is not in Down.
`StepHook` comes before the feet are gone and does not meet any of this.

## Proof

`tests/getup_game.cpp`: `check [-player]` (getting up), `steps` (trips), `player` (the player's rules), `sheet <case>` (pictures). Heights 1.55, 1.79, 1.96 m; 20, 30,
60, 144 fps; one case 1 km from the origin. Films: `tools/getup/film.ps1`; strips from the game, before and after: `proof/getup/{rise,trip,people}.jpg`.

| Getting up, worst of all cases | Now | Wanted |
| --- | --- | --- |
| Gets up; time | all; 1.5 to 2.74 s | all; 1.5 to 3.5 s |
| Knee that carries moves | 0.010 m | 0.02 |
| Ball of a foot that carries moves | **0.024 m** (from a side, 1.96 m) | 0.02 |
| Palm that carries moves | **0.025 m** (from a side, 1.79 m) | 0.02 |
| Skin in the ground | **0.050 m** (calf, a moment, from a side); from the front 0.031, from the back 0.038 | 0.02 |
| What carries is above the ground | **0.025 m** | 0.02 |
| Sharpest single-frame acceleration | **825 m/s2** (a hand, 144 fps) | 90 |

| Trips and slips, 72 runs each | Falls | Ball slides | Toe in the ground | Sharpest acceleration, m/s2 |
| --- | --- | --- | --- | --- |
| Trip at a walk | 0 | 0.008 | 0.002 | **814** |
| The same with a wall 0.75 m ahead | 0 | 0.006 | 0.002 | **2111** (a hand) |
| Slip at a walk | 0 | **0.028** | 0.016 | **2353** (a shin, 1.96 m, 144 fps) |
| Trip at a jog | 0 | 0.020 | **0.028** | **2356** (a shin, 1.96 m, 144 fps) |
| Trip at a run | 72, as meant | | | |

The player's own: a carrying sole slides up to **0.05 m** at a jog when he turns 70 degrees in the middle of it, **0.033 m** in a slip without a key,
and up to **0.12 m** in a slip at a jog without a key (1.55 m, 15 fps); a jog straight on 0.01, a slip with a key held 0.017. Getting up in 1.5 s: palm **0.021**, ball of the foot **0.023**,
skin **0.049**, a single frame of **1282 m/s2**.

Bold is red. The physical body: `body_balance` 41 ok / 15 FAIL, was 38 / 18. Still red there from PLAN section 9: the rail is
missed in 9 of 36, a carrying foot slides 11 to 15 cm, the jerk into the gait, 21 nearly dead who do not get up. The game does not
use that path. `body_hits` has the same reds as the untouched source, `body_core_director` four fewer; the crowd,
fight, jump, wall and touch tests pass.

Against `origin/main` of 2026-12-25 15:30 (8df70ba), merged: `body_balance` 16 red, main 17; `body_hits` 14, main 15; `body_core_director` 26,
main 24: the hardest landing told after 180 N s at a walk is 7.53 m/s of 7.5 allowed (one fall of 36; 5.1 on main). That is the physical
body, which the game does not use yet: for `fall-real` to look at when it is wired.

## Left

- A railing as such: palms go onto anything solid in reach, the grip round a thin rail was not filmed in the game.
- The reds above.
- Lower heights and taller people were checked in the test and its sheets, the game was filmed with the 1.79 m player at 20 fps steps.
