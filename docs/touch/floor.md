# People on the ground: step over, trip, end up side by side

Session 4 `touch-floor`, 24 December 2026. Files: `src/touch/Underfoot.*`,
`tests/touch_floor*`, this document. Nothing was changed in `Crowd`, `Knockdown`
or `main.cpp`: the edits are in "Wiring" below and were tried on a copy of the
tree.

## In short

To the crowd a person lying down used to be an upright cylinder at the hips,
with no legs and no head. Now it is the body that is drawn (`BodyShape`), and the
rules are:

| Case | What happens |
| --- | --- |
| Legs and arms of the lying person | the foot goes up, across and down beside them, not into them |
| Trunk, head, toes that stick up | walked round, by the feet or past the head |
| A run | nobody looks down, the foot catches the body, `Knockdown::trip` has the rest |
| Falling onto somebody standing | one blow, as hard as the chest was moving, then the weight slides off sideways |
| Two who fell together | move apart and lie beside each other |
| Getting up where somebody stands | the bystander steps away, no faster than a walk |

## How it works

- `FloorPeople`, one per world: who is on the ground now, the shape of each, and
  the rules for pairs. `gather()` collects people, `meet()` moves controllers and
  starts falls.
- `Underfoot`, one per person: a layer over the finished pose, after the gait or
  the fall. With nobody lying near, the pose does not change by a single bit.
- `FloorPeople::box()` gives a lying person as a box, to go round in advance;
  `bend()` turns the way the player asks to go round a trunk.

**Why not through the ground height the gait reads.** `considerSnag` only sees a
rise of 0.14 m or more at 2.8 m/s or more, and `plantYAt` would put the foot **on**
the body. The opposite is needed: beside it. So the layer moves the plant itself.

## Before → after

Depth in centimetres, the worst of 36 runs: height 1.55 / 1.79 / 1.96, 30 / 60 /
144 fps, face up and face down, from both sides. The lying person is always 1.79.
A minus means there was still a gap between the bodies.

| Walking over | before | round 1 | round 2 | round 3 | target |
| --- | --- | --- | --- | --- | --- |
| shins | 11.3 | 4.7 | 4.6 | **4.3** (4 runs of 36 deeper than 3) | 3 |
| knees | 10.0, nobody got past | 3.6 | 2.3 | 2.5 | 3 |
| hips | 17.0, 4 of 36 got past | 4.2 | 2.6 | 2.8 | 3 |
| chest | 15.1 | −2.0 | −2.5 | −2.5 | 3 |
| head | 16.9 | −1.6 | −0.9 | −0.9 | 3 |

| Jogging over | before | round 1 | round 2 | round 3 |
| --- | --- | --- | --- | --- |
| shins | 10.6 | 4.5 | 3.7 | **3.7** (2 runs of 36 deeper than 3) |
| knees | 12.3, 12 got past | 3.4 | 1.7 | 2.5 |
| hips | 18.4, 24 got past | 4.8 | 1.8 | 2.1 |
| chest | 15.8 | −2.6 | −1.8 | −1.8 |
| head | 14.2 | −0.6 | −1.5 | −1.5 |

At a walk and at a jog everybody now gets past and nobody falls.

| The rest | before | after |
| --- | --- | --- |
| Running over legs and hips | ran straight through, 10–17 cm, nobody ever fell | 36 of 36 fall, no contact before the fall |
| Running over chest and head | straight through, 17 and 14 cm | run round with `bend()`; without it they trip |
| The fall over the lying person itself | there was no fall | no deeper than 1.3 cm, then they lie apart |
| Falling onto a stander, 1.8 / 3 / 5 m/s | no blow at all, 15–20 cm | one blow; staggered / staggered / went down |
| 18 pairs who fell together | 2 pairs inside each other, up to 22.5 cm | 0 pairs |
| Getting up on an occupied spot | bystander jerked at up to 7.6 m/s, 5.5 cm | up to 1.2 m/s, 2.3 cm |
| Cost, 40 people, 10 lying, 10 walking over them | | 0.05 ms in a usual frame |

The cost is the median frame: other programs were loading the processor during the
measurements, and single frames came out in milliseconds.

**A real crowd with the wiring in** (`touch_floor_crowd`, four seeds of 15 s).
Frames with a walker deeper than 3 cm in somebody lying:

| People, of them lying | before | after |
| --- | --- | --- |
| 6, 2 | 1038 (9.4 %), up to 18.3 cm | 22 (0.2 %), up to 7.1 cm |
| 8, 2 | 990 (8.4 %), up to 18.0 cm | 1, 4.0 cm |
| 40, 10 | 1573 (3.1 %), up to 19.9 cm | 52 (0.1 %), up to 14.7 cm |

**`touch_base` [4]**, the player over somebody lying, with the player's body handed
over as in the wiring:

| | before | after |
| --- | --- | --- |
| they stay down | inside for up to 99 frames, up to 10.9 cm | 0 frames in all five places |
| they get up underfoot | up to 38 frames, up to 17.7 cm | up to 4 frames, up to 9.1 cm |

`fall_and_rise`, `street_bodies`, `crowd_collision` and `melee_fight` with the
wiring in: no FAIL, as before it. `street_bodies` and `crowd_collision` came out
the same to the digit, which means nobody lies in the way there and they do not
test the layer itself.

### What each round did

1. The layer, the pairs, going round. What was bad: the stander jumped up when
   hit, the fallen one hung level in the air, the foot jerked at up to 175 m/s.
2. A path of its own for the foot with a speed limit (13 m/s), the fallen one tips
   over whatever holds them up, one blow per fall, the foot is drawn back before it
   rises, a truer lean of the shin at the plant.
3. A short person puts a foot **between** the legs of the lying one instead of
   striding over both. Going up on the toes of the rear foot was tried, was worse
   (7.6 cm) and was taken out. The crowd check found a 33 m/s blow that came from
   the change of pose in the first frame of a fall; fixed.

## What is left

- **Shins: 4.3 cm at a walk, 3.7 cm at a jog.** The 3 cm target is missed in 6 runs
  of 72. At a walk it is the 1.55 m person: the lying legs are spread over 85 cm and
  the thigh touches a shin. At a jog the thigh touches the raised toes. These are
  the two FAIL lines of `touch_floor`; the threshold was left alone on purpose.
- **Falling onto a stander**: the arms go 15–19 cm through them, trunk and legs
  5 cm (one frame deeper than 5). The pose of a fall does not know anybody is there.
- **The lying person starts to get up while being stepped over**: up to 4 frames,
  up to 9 cm.
- **Rare frames of up to 14.7 cm in a crowd** (0.1 %). Not looked into case by case.
- The lying person was only measured at 1.79. Slopes and stairs were not checked.
- **Not looked at in the game itself**: the `main.cpp` edits were only compiled.

## Wiring

One script does all of it. It wants every place to be found exactly once and stops
with an error otherwise:

```
node tests/touch_floor_wire.js .
```

`CMakeLists.txt` needs nothing, it takes all of `src/`. The script adds three files
(`Underfoot.cpp`, `BodyShape.cpp`, `BodyTypes.cpp`) to the build lines of the tests
that use `Crowd.cpp`: `city_life`, `crowd_collision`, `melee_fight`,
`street_bodies`, `touch_base`, `touch_floor_crowd`.

Order within a frame: controllers → `gather` → pairs of standing people (`pushApart`
or `BodyContact`) → `meet` → gait or fall → `Underfoot` → `consumeTrip`.

- **Together with session 1.** Do not add people for whom `m_floor.low(id)` is not
  null to `BodyContact`, or the lying one is pushed twice.
- **The arm of session 2 and the fist of session 3** go after `Underfoot`: it moves
  the hips.
- **The player has to be handed over** with `setPlayerBody`. Without it they walk
  through people lying down: the cylinders are off for those pairs.

### Trips go forward now: `body/trip-forward`

A trip used to throw people on their backs. The body session fixed it in 3393c10
(local branch `body/trip-forward`, 24 December 2026): `Knockdown::trip()` goes over
forwards, and sliding on ice, where the back is right, is a function of its own,
`Knockdown::slip()`. The fix is theirs; the script here no longer has a `trip` key.

Tried on a copy: the working files, then 3393c10, then `touch_floor_wire.js`. The
script applies cleanly on top, both `slip()` calls stay, and `fall_and_rise` (67 ok),
`street_bodies`, `crowd_collision` and `melee_fight` have no FAIL. What changes here:

| | without 3393c10 | with it |
| --- | --- | --- |
| the fall over the lying person | on the back, up to 1.3 cm | forward onto the hands, up to 0.4 cm |
| getting up 0.25 m from a stander | 2.0 cm | **6.6 cm, 48 frames deeper than 3**: a new FAIL |
| walk over the shins, runs deeper than 3 cm | 4 of 36, 4.3 cm | 5 of 36, 4.3 cm |
| jog over the shins, runs deeper than 3 cm | 2 of 36, 3.7 cm | 3 of 36, 3.7 cm |
| walk over the hips | 2.8 cm | 2.8 cm |
| crowd 40, 10 lying: frames deeper than 3 cm | 52 (0.1 %) | 277 (0.6 %), up to 13.2 cm |

The body session measured 3.7 cm for the walk over the hips, on a different base; it
did not come up here. Nothing in `Underfoot` has been tuned to the new poses: the
getting up and the crowd line are what to look at first once 3393c10 is on main.

**Both looked into and fixed on `touch/wire`.** The crowd line was not about feet at
all: whoever was hit from the side lay on their edge, one arm and one leg in the
ground and the others up to 1.26 m in the air, and people walked into those.
`Knockdown` now rolls the body onto its chest or back on the way down, and arms and
legs of somebody on their back rest on the ground (`fall_and_rise`, "lies flat").
A bystander steps back 0.35 s before the lying person gets up (`Config::stirs`), and
leaves 0.70 m once they are up (`Config::upRoom`).

| | before | after |
| --- | --- | --- |
| getting up 0.25 m from a stander | 7.0 cm | never touch, 2.4 cm of air |
| crowd 40, 10 lying, 9 m: frames deeper than 3 cm | 639 (1.2 %), up to 15.7 cm | 15 (0.03 %), up to 8.4 cm |
| over the shins, walk / jog | 4.3 / 3.7 cm | 3.0 / 3.1 cm |

To look at it: `-touchdemo 4` (lying after a blow from the side), `-touchdemo 5`
(getting up next to the player).

**After the new walk and run (2587f15).** The arms hang wider, so `Config::upRoom` is
0.76 m. A knee that could not get out of one leg without going into the next one used
to stay where it was; now it tries both sides (`Underfoot::walk`, `bend`).

| | 2587f15 | after |
| --- | --- | --- |
| walk over the hips | 6.4 cm | 2.8 cm |
| getting up 0.25 m from a stander | 3.7 cm | never touch, 2.3 cm of air |
| over the shins, walk / jog | under 3 cm | 2.9 / 1.1 cm |

The crowd of 40 with 10 lying: 18 frames deeper than 3 cm of 40783, the worst 12.5 cm.

### The exact edits

```diff
### src/game/Crowd.h
@@ -31,2 +31,3 @@
 #include "../anim/Skeleton.h"
+#include "../touch/Underfoot.h"
 #include "Pedestrian.h"
@@ -65,2 +66,3 @@
     Knockdown  fall;            // owns the body while it is off its feet
+    Underfoot  under;           // the feet over whoever lies in the way
     Melee      fists;
@@ -157,2 +159,9 @@
     void setPlayerAboard(bool aboard) { m_playerAboard = aboard; }
+    // The body the player is drawn with, so that people step over it too; set
+    // every frame before resolve(). Null: the player is out of it (swimming, in
+    // a car). `raised` is their Underfoot::raised().
+    void setPlayerBody(const HumanRig* rig, const Pose* pose, float raised) {
+        m_playerRig = rig; m_playerPose = pose; m_playerRaised = raised;
+    }
+    const FloorPeople& floor() const { return m_floor; }
 
@@ -297,2 +306,7 @@
     bool  m_playerAboard = false;
+    FloorPeople m_floor;                 // who is on the ground, this frame
+    std::vector<FloorMan> m_floorMen;
+    const HumanRig* m_playerRig = nullptr;
+    const Pose*     m_playerPose = nullptr;
+    float           m_playerRaised = 0.0f;
     Vec3 m_playerPos;
### src/game/Crowd.cpp
@@ -161,2 +161,3 @@
         a.loco.init(&a.rig);
+        a.under.init(&a.rig);
         a.loco.cfg.stridePerSpeed *= rndRange(0.92f, 1.08f);
@@ -789,11 +790,20 @@
         if (b.entity == a.foe) continue;
-        const bool down = b.fall.grounded() || b.fall.phase() == FallPhase::Falling;
+        if (const LowBody* low = m_floor.low(b.entity)) {
+            Vec3 c, f;
+            float hl, hw;
+            FloorPeople::box(*low, c, f, hl, hw);
+            passBox(c, f, hl, hw, Vec3());
+            continue;
+        }
         const bool helps = !b.fall.active() && lengthXZ(b.steer) > 0.2f &&
                            b.foe < 0;
-        passBody(b.pos(), down ? Vec3() : b.ctrl.state().velocity,
-                 down ? b.radius + b.phys.height * 0.25f : b.radius,
-                 helps ? 0.5f : 1.0f);
+        passBody(b.pos(), b.ctrl.state().velocity, b.radius, helps ? 0.5f : 1.0f);
     }
     // The player does not avoid anybody, so the crowd takes the whole miss.
-    if (a.foe != 0) passBody(playerPos, playerVel, playerRadius, 1.0f);
+    if (const LowBody* low = m_floor.low(0)) {
+        Vec3 c, f;
+        float hl, hw;
+        FloorPeople::box(*low, c, f, hl, hw);
+        if (a.foe != 0) passBox(c, f, hl, hw, Vec3());
+    } else if (a.foe != 0) passBody(playerPos, playerVel, playerRadius, 1.0f);
 
@@ -1053,2 +1063,12 @@
 
+    // Who is on the ground. Pairs with one of them in it have rules of their
+    // own (FloorPeople::meet), and the cylinders below leave them alone.
+    m_floorMen.clear();
+    if (m_playerRig && m_playerPose)
+        m_floorMen.push_back({ 0, m_playerRig, m_playerPose, &player, playerFall, m_playerRaised });
+    for (Actor& a : m_actors)
+        m_floorMen.push_back({ a.entity, &a.rig, &a.pose, &a.ctrl, &a.fall, a.under.raised() });
+    m_floor.gather(m_floorMen.data(), (int)m_floorMen.size(), dt);
+    const bool playerLow = m_floor.low(0) != nullptr;
+
     // Player into the crowd, and the crowd into the player. A sprinting
@@ -1057,2 +1077,3 @@
     for (Actor& a : m_actors) {
+        if (playerLow || m_floor.low(a.entity)) continue;
         bowlInto(player, playerMass, a.ctrl, a.fall, a.phys.height * 0.64f,
@@ -1068,9 +1089,11 @@
             Actor& a = m_actors[i];
+            if (m_floor.low(a.entity)) continue;
             for (int j = i + 1; j < (int)m_actors.size(); ++j) {
                 Actor& b = m_actors[j];
-                pushApart(a.ctrl, a.radius, a.mass(), b.ctrl, b.radius, b.mass());
+                if (!m_floor.low(b.entity)) pushApart(a.ctrl, a.radius, a.mass(), b.ctrl, b.radius, b.mass());
             }
-            pushApart(player, playerRadius, playerMass, a.ctrl, a.radius, a.mass());
+            if (!playerLow) pushApart(player, playerRadius, playerMass, a.ctrl, a.radius, a.mass());
         }
     }
+    m_floor.meet(dt);
 
@@ -1109,2 +1132,3 @@
             a.fall.update(dt, a.ctrl, a.pose);
+            a.under.fall(dt, m_floor, a.entity, a.fall, a.pose);
             if (a.fall.consumeLanded())
@@ -1158,2 +1182,5 @@
             a.loco.update(a.ctrl.state(), dt, a.pose);
+            a.under.walk(dt, m_floor, a.entity, a.ctrl.state(), a.loco, a.pose);
+            float met = 0.0f;
+            if (a.under.consumeTrip(met)) a.fall.trip(a.ctrl, met);
             Locomotion::Snag sn;
### src/main.cpp
@@ -1113,2 +1113,4 @@
     loco.init(&heroRig);
+    Underfoot heroUnder;                 // their feet over whoever lies in the way
+    heroUnder.init(&heroRig);
     loco.reset(hero.state());
@@ -3335,2 +3337,5 @@
 
+        // Walking, they go round a trunk by themselves; at a sprint nobody looks down.
+        if (gait < 2 && !driving && !swimming)
+            moveDir = crowd.floor().bend(0, hero.state().pos, moveDir);
         hero.update(moveDir, gait, dt);
@@ -3489,2 +3494,7 @@
         crowd.setPlayerAboard(driving || carplay.entryActive() || taxi.seated());
+        {
+            const bool away = driving || carplay.entryActive() || taxi.seated() || swimming ||
+                              jumper.airborne() || heroVault.active();
+            crowd.setPlayerBody(away ? nullptr : &heroRig, &pose, heroUnder.raised());
+        }
         crowd.resolve(hero, kPlayerRadius, dt, &heroFall);
@@ -3804,2 +3814,3 @@
             heroFall.update(dt, hero, pose);
+            heroUnder.fall(dt, crowd.floor(), 0, heroFall, pose);
             if (heroFall.consumeLanded()) {
@@ -3834,2 +3845,7 @@
             loco.update(cs, dt, pose);
+            heroUnder.walk(dt, crowd.floor(), 0, cs, loco, pose);
+            {
+                float met = 0.0f;
+                if (heroUnder.consumeTrip(met) && !heroFall.active()) heroFall.trip(hero, met);
+            }
             {
```
