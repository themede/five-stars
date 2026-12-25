# How a body carries itself

Session `anat-carriage`, 25 December 2026. Files: `src/anim/Carriage.*`, `tests/carriage_test.cpp`, `carriage_view.cpp`,
`carriage_bake.cpp`, `carriage_walk.h`, `carriage_body.h`. The plan: [PLAN.md](PLAN.md). The gait underneath:
[../skeleton/motion.md](../skeleton/motion.md).

**State: finished in its tests, not wired into the game.** The lines for the game are ready, were compiled and ran (see the end).

    node tools\phys\ctest.js carriage_test --wx --dir build_carriage

Parts by name: `same slide clear grow rates stairs look arms code alive push ends people halt real`. `table`, `norms` and `girth`
print and cannot fail; nor can `real` (arms against the baked skin). `clear`, `alive` and `real` need `carriage_bake` run first.

## What it does

`mannerOf(shape, physique, seed)` turns muscle, fat, age and sex into 33 numbers, a `Manner`. All are 0 for an ordinary man of
30, and then nothing is touched. An ordinary woman has a stance and a walk of her own.

| call | what it changes |
| --- | --- |
| `gait(base)` | the gait's own config: step, width, toe-out, foot lift, arm swing, depth of a crouch, a flat run |
| `update(...)` | the finished pose: sway, stoop, hips, shoulders, arms clear of the trunk; never moves a sole that is down |
| `tune(base)`, `stairPace()` | the controller: setting off, coasting, turning, pace on stairs |
| `seat(dt, pose)` | knees and arms of a body on a chair |
| `setHeightQuery(fn, user)` | lets the old and the heavy see a stair before they are on it |

* `seed` gives habits of one's own (step, width, toes, swing, stoop...), one of them plain to see. 0 = none: the player.
* Speed and strength come from `Physique`, not from here: the weight would count twice.
* A new body is grown into over seconds.
* Say `setBody` every frame, also while the body lies or drives: that is how the manner comes back softly.

## Measured (`carriage_test norms`)

| walk | speed, m/s | step, m | steps/min | on stairs, m/s |
| --- | --- | --- | --- | --- |
| ordinary man | 1.45 | 0.85 | 114 | 1.67 |
| bodybuilder | 1.43 | 0.83 | 116 | 1.42 |
| obese man | 1.35 | 0.80 | 113 | 0.80 |
| ordinary woman | 1.39 | 0.85 | 118 | 1.60 |
| man of 75 | 1.29 | 0.77 | 112 | 0.80 |
| woman of 75 | 1.19 | 0.77 | 112 | 0.75 |

Held by the test, all green on 25 December on the bodies baked from arm 88b75ea, trunk, leg and skin:

* **Ordinary man of 30**: not one frame differs at 15, 60 and 144 fps.
* **Feet**: no more slide than without the layer (limit 3 mm a stance). 240 random bodies: a planted ankle does not move.
* **Arms** go no more than 12 mm deeper into the trunk than the ordinary man's, 20 mm on soft bodies; thighs 12 mm.
* **With `Alive`**: soles stay, hands that hold something stay. **Pushed**: no more sliding or tripping, the player does not fall.
* **Stairs**: one kerb slows a little, a wall, a drop and a slope of 35% are no stair.
* **Bad input**: a frame that is no number is forgotten; after a fall the first frame is within 3 mm of the plain gait.
* **Cost**: about 3 microseconds a person a frame, the height query not timed.

## Pictures

[proof/carriage/](proof/carriage/): standing and walking of the bigger figures before and after, people by seed, age, the sprint
before and after, stairs down. They show the bodies of the afternoon; the newest bodies were measured, not filmed.
In the two sheets of round 1 and 5 the rows are not the same people: compare B with B (strongman) and C above with D below (obese).

## Where the numbers come from

Read:

* Browning et al. 2009, J Biomech: 10 obese (BMI 35.6) and 10 normal people. Steps 0.150 m wide against 0.115, at every
  speed; longer stance. **Stride was not shorter at the same speed.**
* Pau et al. 2021, Sensors 21:5980: obese 1.16 m/s against 1.30, stride 1.23 m against 1.38, stance 61.9% against 59.2%.
* Livingston, 5 old and 5 young women: stride 1.26 m against 1.48, 1.12 m/s against 1.34; slower steps going upstairs.
* The girth of fat uses the exponents already in `BodyPlan`, the stoop its curve of kyphosis.

Seen only as an abstract or a search result:

* Ko 2010: steps of older people 0.12 m wide against 0.10.
* Spyropoulos 1991: obese men slower, wider, shorter.
* Fon 1980: kyphosis 27° at 20-29, 35-40° from 50 on.
* Mirelman 2015: arm swing falls with age. Plate et al. found the opposite on a treadmill.
* Mian 2007: old people go down stairs slower. Reviews: feet turned out more with obesity.

* Later, for `norms`: Lewis 2017 (a woman's pelvis), Mobbs 2025 (step at 75: .69 m, here .71 at his height).

From memory or by eye: degrees of sway, hip shift, how far the arms stand off, factors for turning, starting, stairs, sprint and
crouch of the stout, the size of the habits.

## Left

* **The gait under it, in everybody** (`Locomotion`, for the lead): 2 to 2.5 treads a step at 1.67 m/s on stairs (people: one,
  about 0.8); the last foot hangs 0.57 s in a stop and both arms reach forward; crouching, both arms hang in the air.
* The careful climb takes 1.4 treads a step until [carriage_treads.patch](carriage_treads.patch) is taken; then one. All parts are green with it.
* Sitting down both arms reach forward alike (`SitDown`); people of 1.66 m sit with the ankles 27-32 mm too high (`Seated`).
* A figure is not seen in the game yet: the clothed mesh is the old body, so the arms stand off for a girth nobody sees.
  Wire the player's figure together with the new body.
* The wired crowd was seen only from afar. Age of the player cannot be set from the command line.
* Children get no manner of their own.

## Wiring

    git apply docs/anatomy/carriage_wiring.patch
    git apply docs/anatomy/carriage_treads.patch

The first touches `main.cpp` and `Crowd.*`, the second two lines of `Locomotion` and one of `Carriage`. The first was built and run
on this branch, the second passed the tests. By hand, the order matters:

1. Keep the person's own `loco.cfg` and `config` once; every frame `setBody`, then `gait(own)`, `tune(own)`, speed times `stairPace()`.
2. `update` after `Alive`, before fists and weapon; `allow = 0` when aiming or fighting.
3. In the air, on a vault and climbing: `update` with `allow = 0` after `HeroMotion::finish`, or the manner vanishes in one frame.
4. `seat` for a body on a chair; `setHeightQuery` for the player and in `Crowd::setHeightQuery`.
5. When `StateGuard` repairs the player: `heroCarriage.reset()` (not in the patch).

People over the network are ordinary until shapes are sent (`net/Remotes.cpp`).
