# How a body carries itself

Session `anat-carriage`, 25 December 2026. Files: `src/anim/Carriage.*`, `tests/carriage.cpp`, `tests/carriage_view.cpp`,
`tests/carriage_walk.h`. The plan: [PLAN.md](PLAN.md). The gait underneath: [../skeleton/motion.md](../skeleton/motion.md).

**State: works in its tests, not wired into the game.** The lines for that are at the end.

    node tools\phys\ctest.js carriage --wx --dir build_carriage

The test takes parts by name: `same slide clear grow rates stairs look`. `clear` takes about 45 s, the others a few seconds.
`table` prints the measurements and cannot fail. `carriage_view` draws the sheets; its build line is in its header.

## What it does

`mannerOf(shape, physique)` turns muscle, fat, age and sex into 29 numbers, a `Manner`. All of them are 0 for
`Figure::Ordinary` at 30, and then nothing is touched. A person's manner acts in three places:

| call | what it changes | why there |
| --- | --- | --- |
| `gait(base)` | the gait's own config: step, width, toe-out, foot lift, arm swing | feet are planted wider, so nothing slides |
| `update(...)` | the finished pose: sway, stoop, shoulders, arms clear of the trunk | never moves a sole; legs are solved again on the same ankles |
| `tune(base)`, `stairPace()` | the controller: setting off, coasting, turning, pace on stairs | |

Speed, acceleration, strength and stamina are not here. `Physique` takes them from the mass, and `personOf()` of
anat-fitness slows the heavy. Doing it here too would count the weight twice.

A new body does not switch, it is grown into over some seconds.

`wearShape(plan, shape, female)` thickens a `BodyPlan`, so that today's mesh can wear a figure until the new body exists.

## Measured

At each person's own walk, 60 fps. "Apart" is ankle to ankle across, "elbow" is how far the upper arm stands off.

| person | speed, m/s | stride, m | steps/min | apart, m | sway, ° | stoop, ° | arm swing | elbow, ° |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ordinary (same as today) | 1.45 | 1.52 | 114 | 0.144 | 2.2 | 2.0 | 0.56 | 7 |
| thin | 1.45 | 1.57 | 111 | 0.133 | 2.2 | 2.0 | 0.57 | 8 |
| runner | 1.45 | 1.58 | 110 | 0.133 | 2.2 | 2.0 | 0.57 | 8 |
| athlete | 1.44 | 1.52 | 114 | 0.147 | 1.9 | 2.0 | 0.51 | 10 |
| bodybuilder | 1.43 | 1.48 | 116 | 0.162 | 1.9 | 2.0 | 0.40 | 18 |
| strongman | 1.38 | 1.43 | 116 | 0.178 | 3.4 | 1.0 | 0.42 | 29 |
| stout | 1.41 | 1.46 | 116 | 0.161 | 3.2 | 1.1 | 0.51 | 16 |
| obese | 1.35 | 1.38 | 118 | 0.196 | 7.7 | 0.1 | 0.45 | 29 |
| ordinary, 75 | 1.29 | 1.38 | 112 | 0.147 | 1.8 | 12.6 | 0.41 | 9 |
| obese woman | 1.28 | 1.27 | 121 | 0.186 | 7.9 | 0.4 | 0.41 | 34 |

What the test holds, all green on 25 December:

* **Ordinary at 30**: not one frame differs, at 15, 60 and 144 fps, man and woman, four heights. A body that grew stout and
  thin again is back to the exact bits after 30 s.
* **Feet**: a standing sole slides at most 3.0 mm a stance more than without the layer (stout woman of 75, stopping), which
  is right at the limit of 3 mm. The layer moves a planted ankle by 0.2 mm at most (obese, on stairs).
* **Arms**: figures 1 to 7 and the old go into trunk or thigh no more than 12 mm deeper than today's ordinary man, who
  himself goes in up to 43 mm (turning on the spot). It is a limit against today, not zero contact. The strongman's walk
  went from 41 mm in to 55 mm clear, the obese man's from 38 mm in to 37 mm clear.
* **Growing** thin, stout, obese, bodybuilder, ordinary while walking: no jump at 15, 60 and 144 fps.
* **15 to 144 fps**: the same stride, sway and arms. At a sprint and 15-20 fps a step is only 4-5 whole frames, so the check
  allows the stride one frame of way. The ordinary gait has the same spread.
* **Stairs**, ten up and ten down: ordinary 6.6 s, man of 75 8.7 s, obese man 8.05 s (7.4 and 7.05 without the layer).

`alive_layer` was run too and is green. `skeleton_gait_same`, `skeleton_gait_logic`, `run_form` and `leg_tangle` were not
run: nothing they compile was changed.

## Pictures

[proof/carriage/](proof/carriage/): `walk_front`, `walk_side`, `walk_back`, `jog_side`, `stand`, and `before_after` (obese,
bodybuilder and a man of 78, without and with the layer). In a row everybody is at the same moment of the step.

The mesh is today's, thickened, and has a narrow waist on everybody. The arms make room for the girth the shape will have, so
on the strongman and the obese they look too far out until the new body is there. **Look at this again on the new body.**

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

From memory or chosen by eye: degrees of sway, hip shift and toe-out, how far the arms are held off, shoulders turning with the
chest, a runner's spring, girth per unit of muscle, all factors for turning, starting and stairs.

Where it departs from the sources, on purpose or not:

* The obese step is 0.10 m shorter at the same speed, because the task asked for it. Browning did not find that.
* The obese feet are 37% further apart, past the measured 30%: this figure is heavier than Browning's people.
* The old man's feet stay 0.147 m apart, as today: his shorter step hides the wider setting.

## Left

* The share of the step spent standing is fixed inside `Locomotion`, so the longer stance of the obese is missing. It
  needs a config number there.
* Children get no manner of their own.
* The stout woman of 75 has no spare room under the sliding limit.
* Not seen in the game: other layers (weapon, fists, climbing) over this one are untested.
* `carriage_view` was built by hand from the line in its header.

## Wiring

**First, the name.** `src/touch/BodyShape.h` also defines `pm::BodyShape`; `main.cpp` and `Crowd.h` see both and will not compile.
anat-living renamed the anatomy one to `FigureShape` (branch `claude/anat-living-a007c7`, commit 8db57be). When joining, replace
`BodyShape` by `FigureShape` in `Carriage.*`, `tests/carriage.cpp` and `tests/carriage_walk.h`; the include `BodyShape.h` stays.
The lines below use the new name.

Line numbers are those of `anat/base` (cbc1bb2). None of these lines has been compiled.

### main.cpp

With the includes: `#include "anim/Carriage.h"`.

After `loco.cfg.snagSpeed = 1.0e3f;` (1345). It must be after it, or the copy loses that setting:

```cpp
    FigureShape heroShape = figureShape(Figure::Ordinary);   // or the shape anat-fitness keeps
    Carriage heroCarriage;
    heroCarriage.init(&heroRig);
    heroCarriage.setBody(heroShape, heroBody);
    const LocoConfig heroGait = loco.cfg;                    // his own numbers: always start from these
    const MoveConfig heroMove = hero.config;
```

In place of `hero.update(moveDir, gait, dt);` (4222):

```cpp
        heroCarriage.setBody(heroShape, heroBody);
        loco.cfg = heroCarriage.gait(heroGait);
        hero.config = heroCarriage.tune(heroMove);
        hero.update(moveDir * heroCarriage.stairPace(), gait, dt);
```

Right after `if (!noAlive) heroAlive.update(live, cs, loco, dt, pose);` (4845), before the fists and the weapon:

```cpp
            CarriageInput carry;
            carry.allow = live.allow > 0.5f && loco.aimWeight() <= 0.0f ? 1.0f : 0.0f;
            carry.arms = live.arms;
            heroCarriage.update(carry, cs, loco, dt, pose);
```

* Not after the second Alive call (4860): there something else owns the body.
* `heroBody` is const today. Once a workout changes it, call `hero.applyPhysique` and take `heroMove = hero.config` again
  (then not const) before the next `tune`.
* Where the player is put somewhere else (2472, 2785, 2874, 4982), after `loco.reset`: `heroCarriage.reset();`.

### Crowd.h, Crowd.cpp

In `Actor`, after `Locomotion loco;`:

```cpp
    FigureShape shape;           // muscle and fat
    Carriage   carriage;
    LocoConfig gaitOwn;          // as rolled at birth, before the carriage
    MoveConfig moveOwn;
```

After the four random changes of `a.loco.cfg` (168), before `a.loco.reset`:

```cpp
        a.carriage.init(&a.rig);
        a.carriage.setBody(a.shape, a.phys);
        a.gaitOwn = a.loco.cfg;
        a.moveOwn = a.ctrl.config;
        a.loco.cfg = a.carriage.gait(a.gaitOwn);
```

`a.shape` has to be rolled off a random stream of its own, as `pedSeed` is, or every person in the city gets a different body.
`a.rig.build(a.phys.height)` ignores the shape: a figure is seen only with a rig built from a plan.

In place of `a.ctrl.update(a.steer, gait, dt);` (693):

```cpp
        a.loco.cfg = a.carriage.gait(a.gaitOwn);
        a.ctrl.config = a.carriage.tune(a.moveOwn);
        a.ctrl.update(a.steer * a.carriage.stairPace(), gait, dt);
```

Right before `a.fists.update(dt, a.ctrl.state(), a.pose);` (1535):

```cpp
            CarriageInput carry;
            carry.allow = a.fall.active() || a.foe >= 0 || a.fists.busy() || a.fists.guarding() ? 0.0f : 1.0f;
            a.carriage.update(carry, a.ctrl.state(), a.loco, dt, a.pose);
```

### net/Remotes.cpp

Shapes are not sent over the network. Until they are, everybody else is ordinary and nothing is needed. Then: the
same three steps round `b.loco.init` (95) and `b.loco.update` (200).

### Build

Nothing to add: `CMakeLists.txt` takes sources by GLOB. Tests that list their sources need `src\anim\Carriage.cpp` once `Crowd.cpp` uses it.
