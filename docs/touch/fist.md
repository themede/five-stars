# Fists that touch (session 3, touch-fist)

Files: `src/touch/Fist.*`, `src/anim/Melee.*`, `tests/melee_fight.cpp`, `tests/touch_fist*`,
`tests/punch_*`, `tools/punch/`. Wired into the game since 2026-12-24 (`## Wiring` is how it was
done). The arm itself was redone on 2026-12-25: the next section is the one that holds for poses.

A punch picks a place on the living body, follows it, stops on the skin about 1 cm
in, is held there 0.05-0.08 s and goes home. The touch is the hit; there is no other
way to count one. A miss flies on to arm's length and comes back 1.45 times slower.

## The arm (2026-12-25)

The user: "the arms are crooked when the character punches, no geometry is respected". It was
the pose, not the mesh. The same mesh is whole as soon as the bones are right.
`tests/punch_anatomy.cpp` walks every frame of 1920 strikes (jab, cross, hook; both hands; from the
guard and from hanging arms; four pairs of heights, 1.55 to 1.96 m; thin air and 0.62, 0.72, 0.84 m;
aimed high and low; 15, 30, 60, 144 fps). The old code failed 16 of its 28 rows:

| Worst over all strikes | Before | Now | Limit |
| --- | --- | --- | --- |
| Hand turned against the elbow | 180° | 64° | 80° |
| ... of it at the wrist alone | 180° | 29° | 45° |
| Wrist bent, any frame | 85° | 8° | 20° |
| Wrist bent at the hit | 69° | 1° | 5° |
| Fist closed at the hit | 0.7 | 0.9 | 0.85 |
| Way of the fist against the forearm at the hit | 107° | 64° | 65° |
| Elbow, most bent | 152° | 143° | 145° |
| Upper arm across the chest | 36° | 25° | 35° |
| Body turned into the blow at the hit, least: jab / cross / hook | 6 / 5 / 6° | 9 / 22 / 23° | 4° |
| Other hand at the hit, below the shoulders | 71 cm | 13 cm above | 5 cm |
| Jump of a joint between two frames at 144 fps | 15.7 cm | 4.2 cm | 5 cm |
| Hand turning about the forearm | 14 600 °/s | 1350 °/s | 2000 °/s |
| Top speed of the knuckles | 23 m/s | 16 m/s | 17 m/s |

The speed rows are only a guard against jerks. The fist was to stay as fast as the fight was built
for, and an elbow opening at that speed is faster than a real one (4400 °/s, 6300 before).

What was wrong, in order of how much it showed:

1. The hand was laid by `boneLook(fist, aim)`, and on a straight blow the two are parallel: the roll
   was anything. All of it landed on the wrist, whose skin blends over 2 cm: a candy wrapper.
2. The wrist was solved to the target and the fist hung on it at its own angle.
3. The side of the elbow came from a pole direction. As the arm passed it, the elbow flipped.
4. The trunk turned after the fist had arrived. Hips and legs did nothing.
5. On a blow into the air the other arm hung at the hip.

How it works now, all in `Melee.cpp`:

* Forearm and fist are **one straight bone** from the elbow to the knuckles; the two-bone solve goes
  to the knuckles, so the wrist cannot bend.
* The elbow is an **angle about the line from the shoulder** (`elbowSide`): 0 where it falls by itself,
  + outwards. Straight blows 0.17 → 0.60, hook 1.66 (shoulder height). It turns at most 18 rad/s,
  always round by the outside: out of an arm swinging behind a walking man the short way leads through the
  chest. Between frames it is kept as a direction in the chest's axes, because under a hand straight
  above the shoulder the zero of the angle turns round by itself.
* `limitShoulder` swings the elbow until the shoulder can hold it: 22° across the chest, 40° behind,
  78° about its own length. The elbow stays within 14-143°, and the reach softens from 88 % on.
* The turn of the hand is shared, 55 % along the forearm.
* `driveBody`: the hips turn over feet that stay planted, the heel behind the blow lifts, the trunk
  follows, the head keeps looking. With the other man close the shoulder stays further back.
* From hanging arms the wrist travels round the front of the body and brings the gait's own roll
  along, letting go of it on the way. `placeFist` moves the whole arm and keeps the wrist.
* `BodyShape`: the ball of a **closed** hand sits right behind the knuckles on the forearm's line. It
  used to be the ball of an open hand. An open hand is as it was.
* `fistMeet` parts raised hands up to 10 times over instead of 5: `touch_fist` is green for the first time.

`punch_anatomy` stands still. The same arm on the walk, sideways and turning, with the real mesh of the
sleeve, is `tests/arms_move.cpp`: run both (it found the elbow going 24 cm through the chest).

Looking at it:

    node tools/phys/ctest.js punch_anatomy --wx --dir build_punch      (-v: where the worst is; film: angles a frame)
    tools/punch/build_view.bat now                                       (wants forge\build.bat libs once)
    WHO=man,woman tools/punch/try.sh cross+r+g,hook+l+g+m side,front,top,fist 3 6 10 260

    node tools/punch/compare.js before.png now.png out.png 0,2,3          (red bar before, green after)

For the owners of the meshes, nothing here can cure it:

* The cuffs of the jacket stand off the wrist; from above one looks into the sleeve and sees its pale inside.
* With the upper arm at shoulder height (a hook) the underside of the sleeve ends in a sharp corner at
  the armpit and its cloth is stretched. It was so before too.

Seen in the game with `-touchdemo 3`, not of the arm: the blow now lands on the face, and the man who is hit
staggers with both arms stretched out, on one leg, for most of a second (`Knockdown`).

## Before → now (the contact, 2026-12-24)

| What | Before | Now |
| --- | --- | --- |
| Fist to skin at a counted hit | 2-26 cm away (PLAN; `touch_base` 2-25) | worst 1.3 cm in every test, 1.4 cm in the wired crowd |
| Counted hits that did not touch | nearly all | 0 |
| Fist inside a body, one punch | not limited | 1.3 cm |
| Fist inside a body, free fights | not limited | under 2 cm except 3 frames, worst 3.5 cm (below) |
| Blow at somebody covered | lands on a cylinder | 94 / 97 / 100 % (jab / cross / hook) on hand or forearm when the guard reads it |
| Punch thrown at somebody standing there lands | hook 8-11 of 14 | 98-100 %, because it is thrown only from where it reaches |
| Fighters face each other | - | 97-99 % of the time on their feet |
| Force at the hit, jab / cross / hook | 41 / 82-85 / 81 Ns | 41 / 77 / 84 Ns |
| Cost | - | ten pairs 0.07 ms; wired crowd of 40 with ten fights 0.11 ms (limit 0.3) |

The cross is 6-9 % softer because it now meets the skin before the arm is at full
speed. `melee_fight` (a free swing) is where it was: 42 / 83 / 87 Ns, no threshold changed.

### Round 1
First sheets. Fists meet face, chest and belly; heads and trunks answer. Worst seen:
open palms, the other hand hanging at the hip, the guard missing hooks (27 %), the hand jumping
12 cm as it started home, trunk shaking at 30 fps.
Fixed: a closed hand, the other hand stays up, the guard goes to where the fist really
comes from, exact springs in Melee.

### Round 2
Hands went 4-6 cm into hands in free fights, on the frame of the hit (23-52 frames over
2 cm per run). Now a hand that is hit gives way and the fist follows it. Frames over
2 cm: 0-3 per run. The miss sheet really shows a miss.

### Round 3
Fighters stopped at chest range, so a jab never reached a head of the same height. Now the
place is picked first and the feet go close enough for it, giving up after 0.9 s. That
let a short one walk into a tall one to 0.42 m, so nobody closes in under half a metre.
The fist is shorter and thicker, near the real length of one.

Sheets: `build_touch_fist/tree/o/shots/fist_{jab,cross,hook,hand,guard,miss,fight,six}.png`.

## What is left

* **Forearms**: only the hand is kept out. The striker's forearm goes up to 11 cm (once 20)
  into the other one's arms at close range. Session 1's body contact has to part them.
* **Trunks** in free fights touch by 1-4 cm, once 6.6 cm in the bout of six at 144 fps. The
  test stage parts people by circles; the same session's contact is the cure.
* A hook of a short one at the belly of a tall one often ends on a hanging forearm.
* There is no weaving: a fighter leans into a blow but does not slip one.
* Players over the network still use `remotes.hitByStrike` with its own distance check.

## HitReact is not needed for the contact

`src/body/HitReact.*` is unfinished (`docs/body/PLAN.md`, section 9: `body_hits` 75 ok, 13 FAIL). It is used as
it is and only for how the hit part gives way; stopping the fist, counting the hit, the
force and the damage do not ask it. Checked with it switched off:

| | With | Without |
| --- | --- | --- |
| Fist to skin at a counted hit, worst | 1.3 cm | 1.4 cm |
| One punch / covered / runs past | green | green |
| Free fights, frames over 2 cm | 3 | 9, worst 4.2 cm |
| `melee_fight` and `touch_fist_crowd`, wired | green | green |

`touch_fist -noreact` repeats the first three rows. In the crowd an empty `Actor::react` means no
reaction: leave out the two `make_shared<HitReact>` and their `init` lines to wire the fists
before `HitReact` is accepted.

For the punch one of its red lines matters: in the worst case the place that was hit has moved
4 mm only after 0.10 s, the target is 0.05 s. The fist is held on the skin 0.05-0.08 s,
so there the body may start to give only when the fist is already leaving.

## Found in other people's files

* **`pm::BodyImpact` is defined twice**, in `src/body/HitReact.h` and `src/vehicle/Chassis.h`.
  They cannot be included in one file, and `main.cpp` has the second. The wiring goes round it
  (`HitReact` by pointer, its header only in `Crowd.cpp`). Renaming one is the real fix. Two different types of one name in one program also break
  C++'s one-definition rule. Reported to the body lead session on 2026-12-24.
* **Springs at 30 fps**: `Spring1::updateCritical` here is unstable past omega * dt = 0.83;
  `Knockdown` gave NaN in a fight of six. Fixed on `merge/all` by `80599d9`. **Take that commit
  before the wiring.** All bout numbers here were measured with its `Math.h`.
  It also edits `Melee.cpp`: expect a small conflict, keep this side.
* `Actor::ctrl.teleport` without `loco.reset` leaves the feet where they were and stretches the body.

## Checks

| Test | Not wired | Wired |
| --- | --- | --- |
| `melee_fight` | 0 failures | 0 failures |
| `crowd_collision`, `street_bodies`, `fall_and_rise`, `city_life` | green | green |
| `touch_fist open covered aside cost` | green | same code |
| `touch_fist two six` | red, 3 frames; green since 2026-12-25 | same code |
| `touch_fist_crowd` (player and crowd) | does not compile | 0 failures |
| 120 duels in the crowd (3 x 40) | 16.5 hits each, over in 6.8 s, someone floored in 50 of 120 | 11 hits, 5.1 s, 65 of 120 |

`melee_fight`: its made-up strikes now really reach the body (`Strike::from` set, the body stands
first, the blocked one is aimed at the raised hand). Thresholds are untouched.

    node tests/touch_fist_tree.js --wire      (a wired copy in build_touch_fist/tree)
    cd build_touch_fist/tree
    node tools/phys/ctest.js touch_fist_crowd --dir w

## Wiring

`tests/touch_fist_wire.js` is this list in a form that runs. In the checkout that is to be wired:

    node -e "require('./tests/touch_fist_wire.js')('.')"

It stops at the first edit whose place it cannot find (the ones before it are then already
written). It was built and tested on this checkout; on `merge/all` it applies cleanly but was not built.

Order in a frame: `setPlayerBody` → `playerPunch` → `think` (distance, throwing) → `resolve` →
gait → `playerAim` → player's `Melee::update` → `playerReact` → `Crowd::animate` (aim, guard, fists,
reaction) → `resolveFight` (the meeting; skins again whoever's arms moved).

Tests that compile `Crowd.cpp` (`city_life`, `crowd_collision`, `street_bodies`, `touch_base`) need in their cl line:

    src\touch\Fist.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp
    src\body\BodyTypes.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp

If session 1's body contact is wired too, it goes before `resolveFight`: the fists have to meet
the bodies where they finally stand.

#### src/game/Crowd.h

**the two new layers** — replace

```cpp
#include "../anim/Melee.h"
```

with

```cpp
#include "../anim/Melee.h"
#include "../touch/Fist.h"
#include <memory>
```

**what every person remembers** — replace

```cpp
    Melee      fists;
```

with

```cpp
    Melee      fists;
    FistState  aim;             // what the fists are aimed at, on a living body
    // The part that was hit gives way. By pointer: body/HitReact.h and
    // vehicle/Chassis.h both define a pm::BodyImpact and cannot meet in one file.
    // Empty = no reaction; the contact and the count do not need it.
    std::shared_ptr<HitReact> react;
```

**the player has a body too** — replace

```cpp
struct Actor {
```

with

```cpp
// The player's body for the fists: entity 0 is not in the crowd. All of it lives
// in main and outlives the crowd.
struct CrowdPlayer {
    const HumanRig* rig = nullptr;
    const Physique* phys = nullptr;
    Pose*      pose = nullptr;
    Melee*     fists = nullptr;
    FistState* aim = nullptr;
    float      yaw = 0.0f;              // refreshed every frame
    bool       hands = false;           // unarmed and free to fight
    bool       present = true;          // a body in the street: not in a car
};

struct Actor {
```

**calls for main** — replace

```cpp
    // One strike against the crowd, from whoever threw it.
```

with

```cpp
    // Without it nobody can hit the player and the player aims at nothing.
    void setPlayerBody(const CrowdPlayer& p);
    // The button: at whoever stands before the camera, else at the air.
    void playerPunch(bool heavy, const Vec3& look);
    // Every frame before the player's Melee::update.
    void playerAim(float dt);
    // And after it, on the finished pose: what a blow did to them.
    void playerReact(float dt);

    // One strike against the crowd, from whoever threw it.
```

**private helpers** — replace

```cpp
    void  plantOnGround(Actor& a);
```

with

```cpp
    void  plantOnGround(Actor& a);
    bool  shapeOf(int entity, BodyShape& out);
    void  skin(Actor& a);
    void  offended(Actor& a, int attacker, const Vec3& attackerPos, float attackerMass,
                   const PunchHit& h);
```

**state** — replace

```cpp
    Vec3 m_playerPos;
```

with

```cpp
    Vec3 m_playerPos;
    CrowdPlayer m_hero;
    std::shared_ptr<HitReact> m_heroReact;
    int   m_heroFoe = -1;
    float m_dt = 1.0f / 60.0f;          // of the last animate, for resolveFight
```

#### src/game/Crowd.cpp

**the reaction** — replace

```cpp
#include "Crowd.h"
```

with

```cpp
#include "Crowd.h"
#include "../body/HitReact.h"
```

**no cylinder, no fist radius** — replace everything from

```cpp
// Roughly how wide a fist is.
```

up to and including `static const float kFistRadius = 0.075f;` with
 nothing.

**init** — replace

```cpp
        a.fists.setBody(a.phys);
```

with

```cpp
        a.fists.setBody(a.phys);
        a.fists.cfg.clench = true;
        a.aim.rng = seed + (uint32_t)i * 6151u + 31u;
        a.react = std::make_shared<HitReact>();
        a.react->init(&a.rig, a.phys, seed + (uint32_t)i * 4099u + 5u);
```

**think: distance, and a punch that reaches** — replace everything from

```cpp
            // Close enough to land one. Reach is the arm, so a tall fighter
```

up to, not including, `} else { ⏎             a.ctrl.setAimLock(false, 0.0f);` with

```cpp
            // Far off they walk up. Near by the fists say how close the punch
            // they have in mind has to be, measured to the skin.
            BodyShape foeBody;
            const Actor* foeA = (a.foe != 0) ? find(a.foe) : nullptr;
            const bool near = d < 2.2f && !a.pose.worldPos.empty() && shapeOf(a.foe, foeBody);
            if (near) {
                const FistStance g = fistStance(a.aim, a.fists, a.rig, p, foeBody,
                                                0.25f + 0.35f * saturate(a.phys.build + 0.5f), dt);
                desired = n * g.along;
                gait = 0;
                if (g.ready && a.punchTimer <= 0.0f && !(foeA && foeA->fall.active())) {
                    if (fistThrow(a.aim, a.fists, a.rig, a.pose, a.ctrl.state().yaw, foeBody))
                        a.punchTimer = rndRange(0.40f, 1.10f);
                } else {
                    guard = true;
                }
            } else if (d > a.phys.reach() + foeRadius) {
                desired = n;
                gait = (d > 3.5f) ? 1 : 0;
            }
```

**animate: aim and guard before the fists** — replace

```cpp
    const float meshScale = (m_rig && m_rig->scale > 0.01f) ? m_rig->scale : 1.0f;

    for (Actor& a : m_actors) {
        plantOnGround(a);
```

with

```cpp
    m_dt = dt;
    for (Actor& a : m_actors) {
        if (a.foe < 0 || a.fall.active() || a.pose.worldPos.empty()) continue;
        BodyShape foeBody;
        if (!shapeOf(a.foe, foeBody)) continue;
        fistAim(a.aim, a.fists, a.rig, a.pose, a.ctrl.state().yaw, foeBody, dt);
        if (a.foe == 0) {
            if (m_hero.hands)           // the player asked for the guard: it reads all
                fistGuard(*m_hero.fists, *m_hero.rig, *m_hero.pose, m_hero.yaw, a.aim, a.fists, 1.0f);
        } else if (Actor* f = find(a.foe)) {
            if (!f->pose.worldPos.empty())
                fistGuard(f->fists, f->rig, f->pose, f->ctrl.state().yaw, a.aim, a.fists);
        }
    }

    for (Actor& a : m_actors) {
        plantOnGround(a);
```

**animate: the hit part gives way, then the skin** — replace everything from

```cpp
        // One mesh, every body: the pose belongs to this person's rig and the
```

up to, not including, `// --------------------------------------------------------------------------- ⏎ //  Fists` with

```cpp
        const bool handsUp = a.fists.busy() || a.fists.guarding();
        if (a.react) a.react->setHandsBusy(handsUp, handsUp);
        if (a.react && !a.fall.grounded()) a.react->layer(dt, a.pose);
        skin(a);
    }
}

// One mesh, every body: the pose belongs to this person's rig and the mesh is
// scaled onto it from its own bind pose, so the feet the gait planted are the
// feet you see.
void Crowd::skin(Actor& a) {
    const float meshScale = (m_rig && m_rig->scale > 0.01f) ? m_rig->scale : 1.0f;
    a.pose.skinningMatrices(m_rig->skel, a.rig.scale / meshScale, a.bones);
    fistClench(*m_rig, a.fists, a.bones);
}

bool Crowd::shapeOf(int entity, BodyShape& out) {
    if (entity == 0) {
        if (!m_hero.rig || !m_hero.present || m_hero.pose->worldPos.empty()) return false;
        out = shapeAt(*m_hero.rig, *m_hero.pose, m_playerPos);
        return true;
    }
    const Actor* f = find(entity);
    if (!f || f->pose.worldPos.empty()) return false;
    out = shapeAt(f->rig, f->pose, f->pos());
    return true;
}
```

**fistReaches, landPunch, resolvePunch, resolveFight** — replace everything from

```cpp
// Does this strike reach that body, and where. The body is a standing cylinder;
```

up to, not including, `bool Crowd::knockDown(int entity, const Vec3& dv, float height) {` with

```cpp
// One punch that has touched one body. The impulse goes straight into the
// knockdown solver, which is the same door a car bumper uses: what happens next -
// nothing, a stagger, the pavement - is decided there by this body's own mass and
// how quickly its own feet move.
static void landPunch(Body& v, const FistHit& s, PunchHit& out) {
    const float J = s.impulse * ((s.guarded && v.fists) ? v.fists->cfg.guardLet : 1.0f);
    out.guarded = s.guarded;
    out.damage = J * kDamagePerImpulse;
    out.where = s.point;
    if (v.health) *v.health = std::max(0.0f, *v.health - out.damage);
    if (v.fists) v.fists->takeHit(s.guarded ? 0.25f : 0.85f);
    if (v.wounds && !s.guarded)
        v.wounds->hit(hitZoneOf(s.part), WoundKind::Blunt, J * 3.2f, sideOf(s.part));

    if (s.guarded) {
        // Blocked: it still moves you, it just does not take your balance.
        v.ctrl->addImpulse(s.dir * (J / std::max(v.phys->mass, 1.0f)));
        return;
    }

    const HitResult r = v.fall->hit(*v.ctrl, s.dir * J, clampf(s.height, 0.05f, v.phys->height));
    out.staggered = (r == HitResult::Stagger);
    out.knockedDown = (r == HitResult::Fall);

    // Out of it. Not because the punch was big enough to throw a body around -
    // it never is - but because a body with nothing left does not catch itself,
    // and that is what going down actually is.
    if (v.health && *v.health <= 0.0f && !v.fall->grounded()) {
        v.fall->knock(*v.ctrl, s.dir * (v.fall->cfg.minKnockSpeed * 1.25f),
                      v.phys->height * 0.70f);
        out.knockedDown = true;
    }
}

// Being hit is an argument. Whether you take it up depends on how you are built
// and how it is going: size, nerve, and what is left of you.
void Crowd::offended(Actor& a, int attacker, const Vec3& attackerPos, float attackerMass,
                     const PunchHit& h) {
    a.flinch = 1.0f;
    if (a.foe == attacker) return;
    const float odds = a.nerve * saturate(a.health * 0.01f) *
                       clampf(a.phys.mass / std::max(attackerMass, 1.0f), 0.5f, 1.6f);
    if (odds > 0.42f && !h.knockedDown) {
        startFight(a, attacker, attackerPos);
    } else {
        a.foe = -1;
        a.fleeTimer = 5.0f;
        a.fleeFrom = attackerPos;
        a.idleTimer = 0.0f;
    }
}

// A strike of somebody who has no body here. The fist is swept from Strike::from
// to Strike::pos against the skin of everybody: touching counts, near does not.
PunchHit Crowd::resolvePunch(int attacker, const Vec3& attackerPos, float attackerMass,
                             const Melee::Strike& s) {
    PunchHit out;
    if (!s.live) return out;
    const float ball = 0.038f;
    Actor* best = nullptr;
    float bestT = 2.0f;
    TouchContact at;
    for (Actor& a : m_actors) {
        if (a.entity == attacker || a.pose.worldPos.empty()) continue;
        if (lengthXZ(Vec3(s.pos.x - a.pos().x, 0.0f, s.pos.z - a.pos().z)) > 1.6f) continue;
        float t;
        TouchContact c;
        if (!sweepBall(shapeAt(a.rig, a.pose, a.pos()), s.from, s.pos, ball, t, c) || t >= bestT) continue;
        bestT = t; best = &a; at = c;
    }
    if (!best) return out;

    FistHit h;
    h.by = attacker; h.who = best->entity;
    h.hand = s.hand; h.kind = s.kind; h.part = at.b;
    h.normal = at.normal; h.dir = s.dir; h.speed = s.speed; h.impulse = s.impulse;
    h.point = lerp(s.from, s.pos, bestT) - at.normal * ball;
    h.height = std::max(h.point.y - best->pos().y, 0.05f);
    h.guarded = at.b >= Part::UpperArmL && at.b <= Part::HandR &&
                best->fists.guarding() && !best->fall.grounded();
    BodyEvent e;
    e.kind = BodyEventKind::Punch;
    e.part = h.part; e.point = h.point;
    e.impulse = h.dir * (h.impulse * (h.guarded ? best->fists.cfg.guardLet : 1.0f));
    if (best->react) best->react->hit(best->pose, e);

    Body v;
    v.ctrl = &best->ctrl; v.fall = &best->fall; v.fists = &best->fists;
    v.phys = &best->phys; v.health = &best->health;
    landPunch(v, h, out);
    out.entity = best->entity;
    offended(*best, attacker, attackerPos, attackerMass, out);
    return out;
}

void Crowd::setPlayerBody(const CrowdPlayer& p) {
    m_hero = p;
    if (m_heroReact || !p.rig || !p.phys) return;
    m_heroReact = std::make_shared<HitReact>();
    m_heroReact->init(p.rig, *p.phys, 0xF158u);
}

void Crowd::playerReact(float dt) {
    if (!m_heroReact || m_hero.pose->worldPos.empty()) return;
    const bool busy = !m_hero.hands || m_hero.fists->busy() || m_hero.fists->guarding();
    m_heroReact->setHandsBusy(busy, busy);
    m_heroReact->layer(dt, *m_hero.pose);
}

void Crowd::playerPunch(bool heavy, const Vec3& look) {
    if (!m_hero.rig) return;
    Melee& me = *m_hero.fists;
    m_heroFoe = -1;
    const Vec3 f = normalizeSafe(Vec3(look.x, 0.0f, look.z), Vec3(0, 0, 1));
    float best = 1.0e9f;
    for (const Actor& a : m_actors) {
        const Vec3 d(a.pos().x - m_playerPos.x, 0.0f, a.pos().z - m_playerPos.z);
        const float len = lengthXZ(d);
        if (len > 1.7f || a.fall.grounded() || dot(d, f) < 0.60f * len) continue;
        const float score = len + 0.8f * (1.0f - dot(d, f) / std::max(len, 0.01f));
        if (score < best) { best = score; m_heroFoe = a.entity; }
    }
    BodyShape s;
    m_hero.aim->plan = !heavy ? PunchKind::Jab : m_hero.aim->rnd() < 0.5f ? PunchKind::Cross : PunchKind::Hook;
    if (m_heroFoe >= 0 && !m_hero.pose->worldPos.empty() && shapeOf(m_heroFoe, s))
        fistThrow(*m_hero.aim, me, *m_hero.rig, *m_hero.pose, m_hero.yaw, s, true, &look);
    else
        me.throwPunch(heavy);
}

void Crowd::playerAim(float dt) {
    BodyShape s;
    if (!m_hero.rig || !m_hero.hands || m_heroFoe < 0 || m_hero.pose->worldPos.empty() ||
        !shapeOf(m_heroFoe, s)) return;
    fistAim(*m_hero.aim, *m_hero.fists, *m_hero.rig, *m_hero.pose, m_hero.yaw, s, dt);
    if (Actor* f = find(m_heroFoe))
        if (f->foe == 0)
            fistGuard(f->fists, f->rig, f->pose, f->ctrl.state().yaw, *m_hero.aim, *m_hero.fists);
}

// Everybody near a raised fist, once, with every pose of the frame finished. A
// fist that meets skin stops there, and that is the hit; nothing else is.
float Crowd::resolveFight(Character& player, Knockdown& playerFall, Melee& playerFists,
                          const Physique& playerBody, float& playerHealth,
                          BodyWounds* playerWounds) {
    static constexpr int kMen = 24;
    FistMan men[kMen];
    Actor* act[kMen] = {};
    int n = 0;

    const bool heroIn = m_hero.rig && m_hero.present && !m_hero.pose->worldPos.empty();
    if (!m_hero.rig && playerFists.strike().live) {     // no body given: the bare strike
        const Melee::Strike ps = playerFists.strike();
        if (resolvePunch(0, player.state().pos, playerBody.mass, ps).entity >= 0) {
            playerFists.consumeStrike();
            playerFists.reportContact();
        }
    }
    const auto raised = [](const Melee& f) { return f.busy() || f.guardWeight() > 0.05f; };
    if (heroIn) {
        FistMan& m = men[n++];
        m.id = 0; m.rig = m_hero.rig; m.pose = m_hero.pose;
        m.fists = m_hero.hands ? &playerFists : nullptr;
        m.state = m_hero.aim; m.react = m_heroReact.get();
        m.pos = player.state().pos; m.yaw = player.state().yaw; m.down = playerFall.grounded();
    }
    const auto add = [&](Actor& a) {
        act[n] = &a;
        FistMan& m = men[n++];
        m.id = a.entity; m.rig = &a.rig; m.pose = &a.pose; m.fists = &a.fists;
        m.state = &a.aim; m.react = a.react.get();
        m.pos = a.pos(); m.yaw = a.ctrl.state().yaw; m.down = a.fall.grounded();
    };
    // The fighters first, then whoever stands in their way.
    for (Actor& a : m_actors)
        if (n < kMen && !a.pose.worldPos.empty() && (a.foe >= 0 || raised(a.fists))) add(a);
    const int fighters = n;
    for (Actor& a : m_actors) {
        if (a.foe >= 0 || raised(a.fists)) continue;
        bool near = false;
        for (int i = 0; i < fighters && !near; ++i)
            near = (act[i] || (m_hero.hands && raised(playerFists))) && lengthXZ(men[i].pos - a.pos()) < 2.4f;
        if (near && n < kMen && !a.pose.worldPos.empty()) add(a);
        else a.aim.seen = false;
    }
    if (fighters == (heroIn ? 1 : 0) && !(heroIn && m_hero.hands && raised(playerFists))) {
        if (heroIn) m_hero.aim->seen = false;
        return 0.0f;
    }

    FistHit hits[kMen];
    const int got = fistMeet(men, n, m_dt, hits, kMen);
    float playerDamage = 0.0f;
    for (int k = 0; k < got; ++k) {
        const FistHit& h = hits[k];
        PunchHit out;
        out.entity = h.who;
        Body v;
        if (Actor* a = act[h.whoIndex]) {
            v.ctrl = &a->ctrl; v.fall = &a->fall; v.fists = &a->fists;
            v.phys = &a->phys; v.health = &a->health;
            landPunch(v, h, out);
            const Actor* by = act[h.byIndex];
            offended(*a, h.by, men[h.byIndex].pos, by ? by->mass() : playerBody.mass, out);
        } else {
            v.ctrl = &player; v.fall = &playerFall; v.fists = &playerFists;
            v.phys = &playerBody; v.health = &playerHealth; v.wounds = playerWounds;
            landPunch(v, h, out);
            playerDamage += out.damage;
        }
    }
    for (int i = 0; i < n; ++i) if (act[i]) skin(*act[i]);      // arms have moved
    return playerDamage;
}
```

#### src/main.cpp

**the player: state** — replace

```cpp
    fists.setBody(heroBody);
```

with

```cpp
    fists.setBody(heroBody);
    fists.cfg.clench = true;
    FistState heroAim;
```

**every frame: where the player is and whether the hands are free** — replace

```cpp
        bool guard = false;
        if (brawling) {
```

with

```cpp
        bool guard = false;
        {
            CrowdPlayer me;
            me.rig = &heroRig; me.pose = &pose; me.fists = &fists;
            me.aim = &heroAim; me.phys = &heroBody;
            me.yaw = hero.state().yaw; me.hands = brawling;
            me.present = !driving && !carplay.entryActive();
            crowd.setPlayerBody(me);
        }
        if (brawling) {
```

**the button** — replace

```cpp
                fists.throwPunch(!guard);
```

with

```cpp
                crowd.playerPunch(!guard, cam.forward());
```

**before the fists, and the reaction after them** — replace

```cpp
            if (brawling) fists.update(dt, cs, pose);
            else          fists.reset();
```

with

```cpp
            if (brawling) { crowd.playerAim(dt); fists.update(dt, cs, pose); }
            else          { fists.reset(); heroAim.reset(); }
            crowd.playerReact(dt);
```

**the closed hand on the skin** — replace

```cpp
        pose.skinningMatrices(rig.skel, heroRig.scale / rig.scale, bones);
```

with

```cpp
        pose.skinningMatrices(rig.skel, heroRig.scale / rig.scale, bones);
        fistClench(rig, fists, bones);
```
