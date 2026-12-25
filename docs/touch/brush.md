# Brush: trunk, shoulders and arms next to another person

> Since 25 December 2026 whoever walks or runs **into** somebody pushes them: `bowlInto`, `flinch` and the 3.6 m/s
> below are gone, see [bump.md](bump.md). `Brush` has what is less than that: a shoulder in passing.

Files: `src/touch/Brush.*`, `tests/touch_brush*`. State on 2026-12-24: three
rounds done, **not wired into the game**, nothing committed.

The layer works on finished poses, after the gait and the fists. It:

- takes the near shoulder back early and tucks the arm in when two people pass;
- turns the trunk from a bump, by the mass and speed of both, and keeps the eyes on whoever did it;
- puts the palms up when somebody walks straight in, and lays them on the body;
- keeps the arms outside the other body when people stand close together;
- asks the controller for a short step. It never moves the root itself.

Children do not take part: they are passed with `brush = nullptr` and are only
avoided.

## Checks

```
node tools/phys/ctest.js touch_brush --wx --dir build_touch_brush
node tools/phys/ctest.js touch_brush_view --wx --dir build_touch_brush
```

The first one measures (sections `walk fps pass still cost`), the second draws
sheets into `build_touch_brush/shots`. **The first one returns 1 today**: 8 rows
are marked `<<`, and all of them are listed under "What is left".

## Before and after

"Before" is the same scenes without the layer, with session 1's draft of parting
the bodies.

| What | Before | Round 1 | Round 2 | Round 3 | Target |
|---|---|---|---|---|---|
| Deepest place, 41 meetings | 13.7 cm | 8.0 cm | 4.1 cm | 4.3 cm, one frame | ≤2 cm or ≤2 frames |
| Longest run deeper than 2 cm | 38 frames | 15 | 10 | 1 | ≤2 |
| Turn of the one bumped, by 0.1 s | 2–5° | 6–43° | 13–37° | 13–35° | 10–35° |
| Largest turn in a meeting | 2–5° | 43° | 42° | 39° | ≤35° |
| Carried away by the shove | up to 1.29 m | up to 0.47 m | up to 0.47 m | up to 0.47 m | ≤0.5 m |
| Sole slip added by the layer, per frame | none | up to 28 mm | up to 17 mm | up to 5 mm | 0 |
| Cost of the layer, 40 people, 10 pairs | none | 0.258 ms | 0.056 ms | 0.051 ms | ≤0.3 ms for everything |

The 1.29 m comes from `touch_base`, which is the game as it is now. The rest of
"before" comes from this test's own scene.

- **Round 1.** The layer was written. Worst: a bump from behind hardly turned
  anybody, palms went 3 cm into the back, hands came up late.
- **Round 2.** The shoulder decides which way to turn, arms are measured with the
  new capsules, palms come up 0.72 s ahead. Worst: a person crouched while
  stepping aside.
- **Round 3.** The crouch is nearly gone. Slip is judged by the end of the foot
  that is standing. An arm between two bodies no longer saws back and forth.

After round 3, a check on a copy of the real `Crowd.cpp` found two faults in the
layer, both fixed. Somebody bumped while walking was given a step against their
own direction and stopped for half a second. Raised hands could push their owner
backwards.

The sheets `walk jog off back side pass stick lift` were looked at by eye: no
twisted arms, palms lie on the body, everybody in the lift is in one piece.

## What is left

- **Sprint, head on:** a hand 4.3 cm inside the pelvis for one frame.
- **Two joggers exactly head on:** forearms 3.4 cm deep for two frames, trunk at 40°.
- **Jog into a back:** the turn reaches 39° (24° by 0.1 s).
- **Slip added by the layer:** 3.4–5.1 mm a frame in six rows of 41 (the check allows 3 mm).
- **Total slip is larger:** up to 36 mm a frame for the one bumped (up to 16
  without the layer, but then they hardly step), up to 28 mm for the one walking
  (up to 60 without the layer). It comes from the gait, when the body stops over
  a step, and from `settle()`. "Feet do not slide" is not fully met, and it
  cannot be cured in `Brush`.
- **A lift with six people:** an arm shakes by up to 1.5 mm a frame at 60 fps and
  3.3 mm at 30 fps (target 1 mm). `settle()` now and then snaps a thigh by
  5.2 mm (12 frames of 450).
- **Two people standing close:** shake up to 0.25 mm. Air from −0.1 to +4.8 cm
  (target −1…+4 cm), the most when face to face.
- **Passing 0.4 m off centre:** the speed jumps by 0.73 m/s in a frame, 0.80 at
  30 fps. Nobody stops: the slowest is 1.19 m/s.
- **Stepping aside from a bump on the side:** the head drops by about 5 cm.

## Avoidance in `Crowd::avoidance`

Measured on the real `Crowd.cpp`, 12 random sets of people per row. "Speed" is the
slowest moment of the passage as a share of the normal pace.

| Pavement of 1.5 m | Speed before | after | Stuck before | after |
|---|---|---|---|---|
| Two people meet | 54% | 92% | 0 | 0 |
| A jogger overtakes a walker | 49% | 80% | 0 | 0 |
| Round somebody standing | 5% | 62% | 0 | 0 |
| One against two abreast | −7% | −35% | 0 | 0 |
| Three against three | −20% | 9% | **8 of 12** | **0 of 12** |

On 2 m, three against three got stuck 2 times of 12, now never. "After" is the
avoidance change together with the layer.

Why people jammed:

1. **A wall pushed away whoever walked along it**, by the radius plus 24 cm. The
   oncoming person pushed towards the wall, the wall pushed back, and the walker
   wavered. Now 5 cm is enough along a wall.
2. **The side was chosen anew for every oncoming person**, and in a group the
   choices cancelled out. Now oncoming people are passed on the right unless they
   are clearly over on that side already.
3. **People braked to 35% even for somebody they were already passing.** Now only
   what is squarely in the way brakes, and never below the pace of whoever walks
   ahead.

One against two abreast on 1.5 m still stops for 0.13 s and is pushed back for a
moment: three abreast do not fit. The pair has to fall into single file, which is
separate work.

## Docking

### 1. `src/game/Crowd.h`, `src/game/Crowd.cpp`

The finished change is below. `git apply --check --ignore-whitespace` passes on
the tree of 2026-12-24, 16:21. The same file is in the shared session notes as
`touch-brush-crowd.patch`.

Tested on a copy: `street_bodies` 45 of 45, `melee_fight` 45 of 45,
`crowd_collision` 25 of 28. The three that fail check the old reaction in
`bowlInto`:

- "a walk is felt as a shoulder" and "they look at who hit them" expect `flinch`
  and `glanceT`. The layer does this now, so look at `brush.bumped()`.
- "a jog into them is a stagger" expects a `Knockdown` from a jog. Below 3.6 m/s
  that is now a `Brush` bump.

Rewrite these three expectations when wiring. `fall_and_rise` does not use `Crowd`.

### 2. The step after a shove

`Vec3 Brush::push(dt, velocity)` returns a change of velocity, m/s, world, along
the ground. Call it every frame right after `Character::update` and hand it to
`addImpulse`.

- A step is 4–42 cm long and takes 0.30–0.45 s; its speed is half a sine wave.
- What the controller sheds by itself is asked for again, so the length comes out
  as intended.
- Somebody walking is only turned aside. Raised hands slow them to a stand at the
  most.

### 3. `src/main.cpp`, the player

**These lines have not been compiled**: `main.cpp` was only read.

```cpp
// next to heroRig, after loco.init(&heroRig);          (~1113)
Brush heroBrush;
heroBrush.init(&heroRig);

// right after hero.update(moveDir, gait, dt);          (~3336)
const bool brushOff = heroFall.active() || heroVault.active() || swimming || brawling ||
                      driving || carplay.entryActive();
if (!brushOff) hero.addImpulse(heroBrush.push(dt, hero.state().velocity));

// right after crowd.animate(dt);                       (~3862)
heroBrush.setHandsBusy(!unarmed, !unarmed);
const float heroPace = gait <= 0 ? hero.config.walkSpeed : hero.config.jogSpeed;
const BrushBody heroTouch{ &heroBrush, &heroRig, &pose, hero.state().velocity,
                           moveDir * heroPace, hero.mass(), brushOff };
crowd.touch(dt, &heroTouch);
```

`crowd.touch` is always needed: it now works out the matrices to draw with, and
without it the crowd freezes. `heroHold.update` stays later and puts the hands on
the weapon over the trunk as already turned.

### 4. Order of the frame

1. `think`: `ctrl.update`, then `addImpulse(brush.push)`.
2. `resolve`: `bowlInto` (from 3.6 m/s only), then `BodyParting::solve/apply`.
3. `animate`: gait, falling, fists.
4. `touch`: `brushAll`, then `BodyParting::settle(dt)`, then the matrices.

`settle` is required: without it thighs go 10–16 cm into each other. Its place is
marked in `Crowd::touch`.

It has to come after `brushAll`, not before, because the layer turns the hips and
moves the feet. Both orders were measured on the same scenes:

| | `settle` after the layer | `settle` before the layer |
|---|---|---|
| Walk straight in, 60 fps: thigh in thigh | 0.9 cm, never over 2 cm | 7.2 cm, 7 frames |
| The same at 144 fps | 1.1 cm, never over 2 cm | 6.5 cm, 21 frames |
| Lift, worst shake in a frame, 60 fps | 5.2 mm (a rare thigh snap) | 1.5 mm |

So "before" is calmer in a lift, but legs go through each other. `TouchScene::step`,
and so the sheets of `touch_brush_view`, use the recommended order too.

### 5. Falling and fighting

- `off = true` while `Knockdown::active()`, or while the person sits, climbs or
  fights. The layer fades out smoothly and comes back the same way.
- Hands in use: `setHandsBusy(left, right)`. Trunk and eyes keep working.
- No change is needed in `Knockdown.*` or `src/body/*`. The layer only reads
  `Knockdown::active()` and, through `BodyShape`, the `Part` list of
  `src/body/BodyTypes.h`. That code is not finished (`docs/body/PLAN.md`, section
  9), so rerun `touch_brush` if the list changes. Requests go to the lead session
  of the body work.

### The whole change

```diff
diff --git a/src/game/Crowd.cpp b/src/game/Crowd.cpp
index d56e777..1e85952 100644
--- a/src/game/Crowd.cpp
+++ b/src/game/Crowd.cpp
@@ -168,6 +168,7 @@ void Crowd::init(HumanRig* meshRig, int count, uint32_t seed, float radius) {
         plantOnGround(a);
 
         a.pose.init(a.rig.skel);
+        a.brush.init(&a.rig);
 
         a.goal = pickGoal();
         a.goalTimer = rndRange(6.0f, 20.0f);
@@ -644,6 +645,7 @@ void Crowd::think(float dt, const Vec3& playerPos, float playerRadius,
         }
 
         a.ctrl.update(a.steer, gait, dt);
+        a.ctrl.addImpulse(a.brush.push(dt, a.ctrl.state().velocity));
     }
 }
 
@@ -702,17 +704,25 @@ Vec3 Crowd::avoidance(const Actor& a, int self, const Vec3& dir, float pace,
         }
         const float inv = 1.0f / std::sqrt(vv);
         const Vec3 e(v.z * inv, 0.0f, -v.x * inv);          // right of the relative motion
+        // Somebody coming the other way is passed on the right unless they are
+        // well over already: that is what makes lanes of a crowd.
+        const float keep = (dot(w, dir) < -0.2f) ? 0.55f * R : 0.15f * R;
         const float c = dist * dist - R * R;
+        // Only what is squarely in the way is worth slowing down for, and
+        // never to less than the pace of whoever is walking ahead.
+        const float miss = std::fabs(dot(x, e));
+        const float square = saturate(1.6f - 2.0f * miss / R);
+        const float with = saturate(dot(w, dir) / std::max(pace, 0.3f));
 
         if (c <= 0.0f) {
             // Already inside the shoulder room and still closing. Nothing to
             // plan: ease off and lean out of it.
             const float o = dot(x, e);
-            const float side = (o > 0.15f * R) ? -1.0f : 1.0f;
+            const float side = (o > keep) ? -1.0f : 1.0f;
             const float inside = saturate(1.0f - (dist - a.radius - rb) / kPersonal);
             corr += e * (side * share * pace * (0.35f + 0.45f * inside));
             if (dot(x, dir) > 0.0f)
-                brake = std::min(brake, lerpf(1.0f, 0.35f, inside));
+                brake = std::min(brake, std::max(lerpf(1.0f, 0.35f, inside * square), with));
             return;
         }
 
@@ -726,7 +736,7 @@ Vec3 Crowd::avoidance(const Actor& a, int self, const Vec3& dir, float pace,
         const float tc = b / vv;
         const Vec3 m(x.x - v.x * tc, 0.0f, x.z - v.z * tc);
         const float o = dot(m, e);
-        const float side = (o > 0.15f * R) ? -1.0f : 1.0f;
+        const float side = (o > keep) ? -1.0f : 1.0f;
         const float need = (side > 0.0f) ? (o + R) : (R - o);
         // Faded in over the far edge of the horizon, so somebody walking into
         // range does not arrive as a step change in the steering.
@@ -736,7 +746,7 @@ Vec3 Crowd::avoidance(const Actor& a, int self, const Vec3& dir, float pace,
         // Too late to steer round it cleanly: slow down, the way people do
         // when they have left it late.
         if (t < 0.9f && dot(x, dir) > 0.0f)
-            brake = std::min(brake, lerpf(0.35f, 1.0f, t / 0.9f));
+            brake = std::min(brake, std::max(lerpf(1.0f, 0.35f, (1.0f - t / 0.9f) * square), with));
     };
 
     // The same side rule for a box: project its corners onto my path and
@@ -759,7 +769,9 @@ Vec3 Crowd::avoidance(const Actor& a, int self, const Vec3& dir, float pace,
             aMin = std::min(aMin, along);  aMax = std::max(aMax, along);
             sMin = std::min(sMin, across); sMax = std::max(sMax, across);
         }
-        const float grow = a.radius + kClear;
+        // Walking along its face is not walking into it: beside a wall a
+        // person keeps a hand's width, or two people never pass on a pavement.
+        const float grow = a.radius + (aMin < 0.0f ? 0.05f : kClear);
         sMin -= grow; sMax += grow;
         aMin -= a.radius; aMax += a.radius;
         if (aMax < 0.0f || aMin > sp * kHorizon) return;    // behind, or not yet
@@ -918,21 +930,17 @@ void Crowd::bowlInto(Character& hitter, float hitterMass,
     // Who is actually running at whom. Relative closing alone would blame
     // a standing body for being arrived at, and knock the sprinter over.
     const float approach = dot(hitter.state().velocity, n);
-    if (approach < 1.05f) return;
+    if (approach < BrushConfig().tackle) return;      // slower than that is Brush's
     const float closing = approach - dot(victim.state().velocity, n);
-    if (closing < 1.05f) return;
+    if (closing < BrushConfig().tackle) return;
 
     if (victimActor) {
         victimActor->flinch = std::max(victimActor->flinch, saturate(closing / 2.40f));
         victimActor->glanceAt = hitter.state().pos;
         victimActor->glanceT = std::max(victimActor->glanceT, 0.85f + 0.55f * saturate(closing / 3.0f));
     }
-    victim.addImpulse(n * (closing * 0.28f));
-    hitter.addImpulse(n * (-closing * 0.16f));
-
-    if (closing < 1.90f) return;
-    const float scale = (closing >= 2.55f) ? 0.55f : 0.28f;
-    victimFall.hit(victim, n * (closing * hitterMass * scale), victimChest);
+    hitter.addImpulse(n * (-closing * 0.35f));
+    victimFall.hit(victim, n * (closing * hitterMass * 0.55f), victimChest);
 }
 
 // A car is a solid, standing or moving, and it is the same solid for the
@@ -1096,8 +1104,6 @@ void Crowd::resolve(Character& player, float playerRadius, float dt,
 
 // ---------------------------------------------------------------------------
 void Crowd::animate(float dt) {
-    const float meshScale = (m_rig && m_rig->scale > 0.01f) ? m_rig->scale : 1.0f;
-
     for (Actor& a : m_actors) {
         plantOnGround(a);
         if (a.fall.active()) {
@@ -1166,13 +1172,27 @@ void Crowd::animate(float dt) {
                 a.fall.trip(a.ctrl, saturate((a.ctrl.slideExcess() - 3.20f) / 2.40f));
             a.fists.update(dt, a.ctrl.state(), a.pose);
         }
-        // One mesh, every body: the pose belongs to this person's rig and the
-        // mesh is scaled onto it from its own bind pose, so the feet the gait
-        // planted are the feet you see.
-        a.pose.skinningMatrices(m_rig->skel, a.rig.scale / meshScale, a.bones);
     }
 }
 
+void Crowd::touch(float dt, const BrushBody* player) {
+    const float meshScale = (m_rig && m_rig->scale > 0.01f) ? m_rig->scale : 1.0f;
+    m_brushBodies.clear();
+    for (Actor& a : m_actors) {
+        const float pace = (a.gait <= 0) ? a.ctrl.config.walkSpeed : a.ctrl.config.jogSpeed;
+        m_brushBodies.push_back({ &a.brush, &a.rig, &a.pose, a.ctrl.state().velocity, a.steer * pace,
+                                  a.mass(), a.fall.active() || a.foe >= 0 || a.fists.busy() });
+    }
+    if (player) m_brushBodies.push_back(*player);
+    brushAll(m_brushBodies.data(), (int)m_brushBodies.size(), dt);
+    // BodyContact::settle(dt) goes here.
+    // One mesh, every body: the pose belongs to this person's rig and the
+    // mesh is scaled onto it from its own bind pose, so the feet the gait
+    // planted are the feet you see.
+    for (Actor& a : m_actors)
+        a.pose.skinningMatrices(m_rig->skel, a.rig.scale / meshScale, a.bones);
+}
+
 // ---------------------------------------------------------------------------
 //  Fists
 // ---------------------------------------------------------------------------
diff --git a/src/game/Crowd.h b/src/game/Crowd.h
index 0b06a47..ffe4c6e 100644
--- a/src/game/Crowd.h
+++ b/src/game/Crowd.h
@@ -28,6 +28,7 @@
 #include "../anim/Locomotion.h"
 #include "../anim/Knockdown.h"
 #include "../anim/Melee.h"
+#include "../touch/Brush.h"
 #include "../anim/Skeleton.h"
 #include "Pedestrian.h"
 
@@ -64,6 +65,7 @@ struct Actor {
     Locomotion loco;
     Knockdown  fall;            // owns the body while it is off its feet
     Melee      fists;
+    Brush      brush;           // shoulders, arms and head against other people
     Pose       pose;
     std::vector<Mat4> bones;
 
@@ -197,6 +199,10 @@ public:
 
     // 3. animate on the corrected positions, so the feet never lag a push.
     void animate(float dt);
+    // 3b. shoulders, arms and heads of whoever is close, the player included
+    //     (null = nobody), then the matrices to draw with. After everybody's
+    //     gait and fists, the player's too.
+    void touch(float dt, const BrushBody* player = nullptr);
 
     // 4. every fist that is live this frame against every body in its way -
     //    the player's fists against the crowd, and the crowd's against the
@@ -295,6 +301,7 @@ private:
     int m_carContacts = 0, m_carHits = 0, m_runOvers = 0;
     float m_playerCarHitT = 0.0f;
     bool  m_playerAboard = false;
+    std::vector<BrushBody> m_brushBodies;
     Vec3 m_playerPos;
 };
 
```
