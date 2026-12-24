// =============================================================================
//  wall_run.cpp - the player runs into things: what does it cost?
//
//  A game is steered. A wall is slid along, a square hit at a jog is a brace
//  with the hands, a bench end is something you go round, and only a sprint
//  straight into masonry may take the feet for a moment. All of it as numbers,
//  at a walk, a jog and a sprint, at 30, 60 and 144 frames a second:
//
//    lost   s without control (Knockdown owns the body)
//    fell   whether he ended on the ground
//    along  ground covered along the wall in 1.5 s, share of a free run's
//    stuck  s after the first touch until he is moving at half pace again
//    in     m the drawn body (head, hands, feet, chest) is inside the thing
//    snap   m a bone jumps in the frame the pose changes owner
//
//  The frame below is main.cpp's, in its order. `wall_run table` prints every
//  row. Compiled with /DWALLS_BEFORE it is the frame as it was before WallMeet.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\wall_run.cpp ^
//       src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp src\game\CarContact.cpp src\game\Character.cpp ^
//       src\game\Physique.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp ^
//       src\anim\Knockdown.cpp src\anim\Melee.cpp src\game\Pedestrian.cpp ^
//       src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp ^
//       src\world\Ground.cpp src\world\Water.cpp src\game\Objects.cpp src\damage\Debris.cpp ^
//       src\game\WallMeet.cpp ^
//       /Fobuild\tobj\ /Fe:build\wall_run.exe
// =============================================================================
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include "../src/game/Crowd.h"
#include "../src/game/CarContact.h"
#include "../src/game/Objects.h"
#ifndef WALLS_BEFORE
#include "../src/game/WallMeet.h"
#endif

using namespace pm;

static int g_fail = 0;
static bool g_table = false;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-66s got %.3f\n", what, got); ++g_fail; }
    else      std::printf("  ok    %-66s %.3f\n", what, got);
}

static const char* kGait[3] = { "walk", "jog", "sprint" };
static const int   kFps[3] = { 30, 60, 144 };

struct Box { Vec3 c, h; float mass = 0.0f; };        // mass > 0: it can be shoved

struct Scene {
    std::vector<Box> boxes;
    std::vector<VehicleSense> cars;
    float kerbZ = 1.0e9f, kerbY = 0.0f;              // the ground steps up past this z
    float treads = 0.0f;                             // ... and again every so many metres
    Vec3  start = Vec3(0, 0, -7.0f);
    Vec3  dir = Vec3(0, 0, 1);                       // what the stick says
    Vec3  then;                                      // ... from `turnAt` seconds after the touch
    float turnAt = 1.0e9f;
    float seconds = 6.0f;
    bool  armed = false;
};

struct Result {
    float touch = -1.0f;         // s, when he first met it
    float lost = 0.0f, stuck = 0.0f, along = 0.0f, in = 0.0f, snap = 0.0f, bodyIn = 0.0f;
    float shake = 0.0f;          // rad the facing swung to and fro after the touch
    float away = -1.0f;          // s from the stick turning until he leaves at 1 m/s
    float past = -1.0e9f;        // the furthest z he got to
    float palms = 0.0f;          // s a palm was within 6 cm of the thing
    bool  fell = false;
    std::string what;      // which bone went deepest
};

static float heightOf(void* u, float, float z) {
    const Scene& s = *(const Scene*)u;
    if (z < s.kerbZ) return 0.0f;
    if (s.treads <= 0.0f) return s.kerbY;
    return s.kerbY * (1.0f + std::min(std::floor((z - s.kerbZ) / s.treads), 7.0f));
}

static float inside(const Obstacle& o, const Vec3& p, float r) {
    const Vec3 d(o.half.x + r - std::fabs(p.x - o.center.x), o.half.y + r - std::fabs(p.y - o.center.y),
                 o.half.z + r - std::fabs(p.z - o.center.z));
    return std::min(d.x, std::min(d.y, d.z));
}

static Result play(const Scene& scene, int gait, int fps) {
    Scene sc = scene;
    if (gait == 0) sc.start = sc.start * 0.45f;       // a walk would still be on its way
    static HumanRig meshRig;
    if (meshRig.root < 0) meshRig.build();
    const float dt = 1.0f / (float)fps;
    const Physique body = makePhysique(1.82f, 0.15f);
    HumanRig rig; rig.build(body.height);
    Character me; me.init(sc.start, std::atan2(sc.dir.x, sc.dir.z)); me.applyPhysique(body);
    Locomotion loco; loco.init(&rig); loco.reset(me.state());
    loco.setHeightQuery(&heightOf, (void*)&sc);
    Knockdown fall; fall.init(&rig, 0xFA11u); fall.setBody(body);
    fall.setHeightQuery(&heightOf, (void*)&sc);
    Pose pose; pose.init(rig.skel);

    std::vector<Obstacle> obs;
    std::vector<SolidBox> solids;
    DebrisSystem debris; debris.init(0x0B1EC7u, 32); debris.setGround(0.0f);
    for (const Box& b : sc.boxes) { obs.push_back({ b.c, b.h }); solids.push_back({ b.c, b.h }); }
    LooseWorld loose; loose.init(&debris, LooseLinks{ &obs, &solids });
    for (int i = 0; i < (int)sc.boxes.size(); ++i)
        if (sc.boxes[(size_t)i].mass > 0.0f)
            loose.add(i, sc.boxes[(size_t)i].c, sc.boxes[(size_t)i].h, Vec3(1, 1, 1), sc.boxes[(size_t)i].mass);

    Crowd crowd; crowd.init(&meshRig, 0, 5u, 20.0f);
    crowd.setObstacles(&obs); crowd.setCars(&sc.cars);
    const float r = body.radius();
#ifndef WALLS_BEFORE
    WallMeet walls; walls.init(&rig); walls.setBody(body);
    walls.setWorld(&obs, &sc.cars, &loose);
#endif

    Result out;
    const Vec3 dir = normalize(sc.dir);
    Vec3 touchPos, lastRel[64];
    float freeSpeed = 0.0f, lastYaw = me.state().yaw, lastTurn = 0.0f, stuckFor = 0.0f;
    bool  wasActive = false, have = false, stuckOver = false;
    const int bones[9] = { rig.head, rig.hand[0], rig.hand[1], rig.foot[0], rig.foot[1], rig.chest, rig.calf[0], rig.calf[1], rig.pelvis };

    for (float t = 0.0f; t < sc.seconds; t += dt) {
        const bool turned = out.touch >= 0.0f && t > out.touch + sc.turnAt;
        Vec3 want = turned ? sc.then : dir;
        int g = gait;
        const Vec3 p0 = me.state().pos;
        me.setGroundHeight(heightOf((void*)&sc, p0.x, p0.z));
        loco.setGroundY(me.groundHeight());
#ifndef WALLS_BEFORE
        want = walls.steer(dt, me, fall.active(), want, g);
#endif
        me.update(want, g, dt);
#ifndef WALLS_BEFORE
        walls.soften(dt, me);
#endif
        // ---- the crates, then the walls: main.cpp's order
        const Vec3 vel = me.state().velocity;
        const float yield = loose.shoveBody(me.state().pos, r, vel, me.mass());
        const Vec3 hit = loose.lastShoveOnBody();
        crowd.resolve(me, r, dt, &fall);
        if (yield > 0.02f) me.setVelocity(me.state().velocity + (vel - me.state().velocity) * yield);
#ifdef WALLS_BEFORE
        if (lengthXZ(hit) > 0.05f) me.addImpulse(hit);
        if (!fall.active() && lengthXZ(hit) > 2.55f) fall.strike(me, hit, 0.55f);
#else
        walls.shoved(me, fall, vel, hit);
        walls.met(crowd.playerInto(), crowd.playerWall());
#endif
        debris.update(dt);
        loose.sync();

        // ---- the pose
        if (fall.active()) {
            fall.update(dt, me, pose);
            if (!fall.active()) { loco.reset(me.state()); loco.absorbLand(me.recover()); }
        } else {
            loco.update(me.state(), dt, pose);
#ifndef WALLS_BEFORE
            fall.handOver(dt, me, pose);
#endif
            Locomotion::Snag sn;
            while (loco.consumeSnag(sn)) {
                if (fall.active()) continue;
#ifdef WALLS_BEFORE
                fall.trip(me, clampf(sn.rise / 0.22f, 0.35f, 1.15f));
#else
                if (fall.stumble(me, sn.rise) == HitResult::Stagger) loco.absorbLand(me.recover());
#endif
            }
        }
#ifndef WALLS_BEFORE
        walls.layer(dt, me.state(), pose, fall.active(), sc.armed, sc.armed);
#endif

        // ---- what happened
        const CharacterState& cs = me.state();
        const float gap = [&] {
            float best = 1.0e9f;
            for (const Obstacle& o : obs) {
                if (!o.blocksBody()) continue;
                best = std::min(best, lengthXZ(Vec3(std::max(std::fabs(cs.pos.x - o.center.x) - o.half.x, 0.0f), 0,
                                                    std::max(std::fabs(cs.pos.z - o.center.z) - o.half.z, 0.0f))) - r);
            }
            for (const VehicleSense& c : sc.cars)
                best = std::min(best, lengthXZ(Vec3(std::max(std::fabs(cs.pos.x - c.pos.x) - c.halfWidth, 0.0f), 0,
                                                    std::max(std::fabs(cs.pos.z - c.pos.z) - c.halfLength, 0.0f))) - r);
            return best;
        }();
        const bool atKerb = sc.kerbZ < 1.0e8f && cs.pos.z > sc.kerbZ - 0.3f;
        if (out.touch < 0.0f) {
            freeSpeed = std::max(freeSpeed, cs.speed);
            // Where the way starts to be the thing's: a stride before the skin.
            if (gap < 0.05f + 0.10f * cs.speed || atKerb) { out.touch = t; touchPos = cs.pos; }
        }
        out.past = std::max(out.past, cs.pos.z);
        out.bodyIn = std::max(out.bodyIn, -gap);
        if (fall.active()) out.lost += dt;
        out.fell = out.fell || fall.grounded();
        if (out.touch >= 0.0f) {
            if (!stuckOver) {
                if (cs.speed < 0.5f * freeSpeed || fall.active()) stuckFor = t - out.touch;
                stuckOver = t > out.touch + 3.0f;
                out.stuck = stuckFor;
            }
            if (t <= out.touch + 1.5f) out.along = lengthXZ(cs.pos - touchPos) / (1.5f * std::max(freeSpeed, 0.1f));
            const float turn = wrapPi(cs.yaw - lastYaw);
            if (!turned && turn * lastTurn < 0.0f) out.shake += std::fabs(turn);
            lastTurn = turn;
            if (turned && out.away < 0.0f && dot(cs.velocity, sc.then) > 1.0f && !fall.active())
                out.away = t - out.touch - sc.turnAt;
        }
        lastYaw = cs.yaw;
        bool palm = false;
        for (const Obstacle& o : obs) {
            if (!o.blocksBody()) continue;
            for (int b : { rig.head, rig.chest, rig.hand[0], rig.hand[1], rig.handEnd[0], rig.handEnd[1],
                           rig.lowerarm[0], rig.lowerarm[1], rig.toe[0], rig.toe[1], rig.calf[0], rig.calf[1] })
                if (inside(o, pose.worldPos[(size_t)b], 0.0f) > out.in) {
                    // The legs are Locomotion's: a toe may touch, the rest may not.
                    if ((b == rig.toe[0] || b == rig.toe[1]) && inside(o, pose.worldPos[(size_t)b], 0.0f) < 0.11f) continue;
                    out.in = inside(o, pose.worldPos[(size_t)b], 0.0f);
                    out.what = rig.skel.bones[(size_t)b].name;
                }
            for (int s = 0; s < 2; ++s) palm = palm || inside(o, pose.worldPos[(size_t)rig.handEnd[s]], 0.06f) > 0.0f;
        }
        if (palm) out.palms += dt;
        for (int i = 0; i < 9; ++i) {
            const Vec3 rel = pose.worldPos[(size_t)bones[i]] - cs.pos;
            if (have && fall.active() != wasActive) out.snap = std::max(out.snap, length(rel - lastRel[i]));
            lastRel[i] = rel;
        }
        have = true;
        wasActive = fall.active();
    }
    return out;
}

// The worst of the three frame rates.
static Result worst(const char* name, const Scene& sc, int gait) {
    Result w;
    w.along = 1.0e9f; w.palms = 1.0e9f; w.past = 1.0e9f;
    for (int fps : kFps) {
        const Result r = play(sc, gait, fps);
        if (g_table)
            std::printf("    %-26s %-6s %3d  lost %.2f %s along %.2f stuck %.2f in %.2f body %.3f snap %.2f away %5.2f shake %.2f palms %.2f past %.2f %s\n",
                        name, kGait[gait], fps, r.lost, r.fell ? "FELL" : "    ", r.along, r.stuck, r.in, r.bodyIn,
                        r.snap, r.away, r.shake, r.palms, r.past, r.in > 0.04f ? r.what.c_str() : "");
        w.touch = r.touch;
        w.lost = std::max(w.lost, r.lost); w.stuck = std::max(w.stuck, r.stuck);
        w.in = std::max(w.in, r.in); w.snap = std::max(w.snap, r.snap); w.bodyIn = std::max(w.bodyIn, r.bodyIn);
        w.shake = std::max(w.shake, r.shake); w.fell = w.fell || r.fell;
        w.along = std::min(w.along, r.along); w.palms = std::min(w.palms, r.palms); w.past = std::min(w.past, r.past);
        w.away = (r.away < 0.0f || w.away >= 90.0f) ? 99.0f : std::max(w.away, r.away);
    }
    return w;
}

static Scene wallAt(float degrees) {
    // The wall stands across z = 0; the way in is `degrees` off its normal.
    Scene s;
    const float a = degrees * DEG2RAD;
    s.dir = Vec3(std::sin(a), 0, std::cos(a));
    s.start = s.dir * -7.0f;
    s.boxes.push_back({ Vec3(0, 2.0f, 0.5f), Vec3(30.0f, 2.0f, 0.5f) });
    return s;
}

static void testWall() {
    std::printf("\n[a long wall, by the angle off its normal]\n");
    char what[128];
    for (int g = 0; g < 3; ++g) {
        for (float deg : { 0.0f, 10.0f, 20.0f, 30.0f, 45.0f, 60.0f, 75.0f }) {
            char name[40]; std::snprintf(name, sizeof name, "wall %.0f", deg);
            Scene s = wallAt(deg);
            const Result r = worst(name, s, g);
            const bool square = deg < 25.0f;
            if (square && g == 2) {
                std::snprintf(what, sizeof what, "%s at %.0f deg: control back within half a second", kGait[g], deg);
                check(r.lost <= 0.60f && !r.fell, what, r.lost + (r.fell ? 10.0f : 0.0f));
            } else {
                std::snprintf(what, sizeof what, "%s at %.0f deg: control is never lost", kGait[g], deg);
                check(r.lost <= 0.0f, what, r.lost);
            }
            if (deg >= 45.0f) {
                const float keep = deg < 50.0f ? 0.55f : 0.75f;
                std::snprintf(what, sizeof what, "%s at %.0f deg: it is slid along, share of a free run", kGait[g], deg);
                check(r.along >= keep, what, r.along);
            }
            std::snprintf(what, sizeof what, "%s at %.0f deg: nothing of him is in the wall, m", kGait[g], deg);
            check(r.in < 0.05f && r.bodyIn < 0.01f, what, std::max(r.in, r.bodyIn));
            std::snprintf(what, sizeof what, "%s at %.0f deg: the facing does not swing, rad", kGait[g], deg);
            check(r.shake < 0.30f, what, r.shake);
        }
    }
}

static void testBrace() {
    std::printf("\n[square into a wall, then back]\n");
    char what[128];
    for (int g = 0; g < 3; ++g) {
        Scene s = wallAt(0.0f);
        s.then = Vec3(0, 0, -1); s.turnAt = 0.35f;
        const Result r = worst("wall 0, then back", s, g);
        std::snprintf(what, sizeof what, "%s: he is on his way back within a second", kGait[g]);
        check(r.away <= (g == 2 ? 1.20f : 0.90f), what, r.away);
        if (g > 0) {
            std::snprintf(what, sizeof what, "%s: the palms take it, s on the wall", kGait[g]);
            check(r.palms > 0.10f, what, r.palms);
        }
        std::snprintf(what, sizeof what, "%s: the pose does not jump between owners, m", kGait[g]);
        check(r.snap < 0.14f, what, r.snap);
    }
}

static void testAround() {
    std::printf("\n[things to go round]\n");
    char what[128];
    struct Thing { const char* n; Box b; };
    const Thing things[] = {
        { "bench end",      { Vec3(0, 0.26f, 1.2f),    Vec3(0.30f, 0.26f, 1.20f), 46.0f } },
        { "bench end, off", { Vec3(0.15f, 0.26f, 1.2f), Vec3(0.30f, 0.26f, 1.20f), 46.0f } },
        { "iron bench end", { Vec3(0, 0.45f, 1.0f),    Vec3(0.32f, 0.45f, 1.00f) } },
        { "pole",           { Vec3(0, 2.0f, 0),        Vec3(0.10f, 2.0f, 0.10f) } },
        { "pole, off",      { Vec3(0.12f, 2.0f, 0),    Vec3(0.10f, 2.0f, 0.10f) } },
        { "bollard",        { Vec3(0.05f, 0.5f, 0),    Vec3(0.12f, 0.5f, 0.12f) } },
        { "house corner",   { Vec3(3.1f, 2.0f, 3.0f),  Vec3(3.0f, 2.0f, 3.0f) } },
    };
    for (const Thing& th : things)
        for (int g = 0; g < 3; ++g) {
            Scene s; s.boxes.push_back(th.b);
            const Result r = worst(th.n, s, g);
            std::snprintf(what, sizeof what, "%s, %s: control is never lost", th.n, kGait[g]);
            check(r.lost <= 0.0f, what, r.lost);
            std::snprintf(what, sizeof what, "%s, %s: gone past it, share of a free run", th.n, kGait[g]);
            check(r.along >= 0.60f, what, r.along);
            std::snprintf(what, sizeof what, "%s, %s: not through it, m", th.n, kGait[g]);
            check(r.bodyIn < 0.12f, what, r.bodyIn);
        }
    // Broadside there is no way round: it is a wall of its own height.
    for (int g = 0; g < 3; ++g) {
        Scene s; s.boxes.push_back({ Vec3(0, 0.26f, 0.3f), Vec3(1.2f, 0.26f, 0.30f), 46.0f });
        const Result r = worst("bench, broadside", s, g);
        std::snprintf(what, sizeof what, "bench broadside, %s: nobody lies down over it", kGait[g]);
        check(!r.fell && r.lost <= (g == 2 ? 0.60f : 0.0f), what, r.lost + (r.fell ? 10.0f : 0.0f));
    }
    for (int g = 0; g < 3; ++g) {
        Scene s; s.boxes.push_back({ Vec3(0, 0.6f, 0.6f), Vec3(0.8f, 0.6f, 0.6f), 260.0f });
        const Result r = worst("heavy crate", s, g);
        std::snprintf(what, sizeof what, "heavy crate, %s: nobody lies down over it", kGait[g]);
        check(!r.fell && r.lost <= (g == 2 ? 0.60f : 0.0f), what, r.lost + (r.fell ? 10.0f : 0.0f));
    }
}

static void testCorner() {
    std::printf("\n[a corner between two walls]\n");
    char what[128];
    for (int g = 0; g < 3; ++g)
        for (float deg : { 20.0f, 45.0f, 70.0f }) {
            Scene s = wallAt(deg);
            s.boxes.push_back({ Vec3(2.5f, 2.0f, -10.0f), Vec3(0.5f, 2.0f, 10.0f) });    // its face at x = 2
            s.then = Vec3(-0.6f, 0, -0.8f); s.turnAt = 1.6f;
            char name[40]; std::snprintf(name, sizeof name, "corner %.0f", deg);
            const Result r = worst(name, s, g);
            std::snprintf(what, sizeof what, "corner at %.0f deg, %s: he stays on his feet", deg, kGait[g]);
            check(!r.fell && r.lost <= (g == 2 ? 0.60f : 0.0f), what, r.lost + (r.fell ? 10.0f : 0.0f));
            std::snprintf(what, sizeof what, "corner at %.0f deg, %s: in neither wall, m", deg, kGait[g]);
            check(r.bodyIn < 0.02f && r.in < 0.06f, what, std::max(r.bodyIn, r.in));
            std::snprintf(what, sizeof what, "corner at %.0f deg, %s: he does not dither, rad", deg, kGait[g]);
            check(r.shake < 0.40f, what, r.shake);
            std::snprintf(what, sizeof what, "corner at %.0f deg, %s: and out of it again, s", deg, kGait[g]);
            check(r.away <= 1.0f, what, r.away);
        }
}

static void testCar() {
    std::printf("\n[a parked car]\n");
    char what[128];
    for (int g = 1; g < 3; ++g)
        for (float deg : { 0.0f, 45.0f, 65.0f }) {
            Scene s;
            VehicleSense c;
            c.pos = Vec3(1.2f, 0, 0.9f); c.fwd = Vec3(0, 0, 1);
            c.halfLength = 0.88f; c.halfWidth = 4.0f; c.bumper = 0.52f;     // a long one, broadside
            s.cars.push_back(c);
            const float a = deg * DEG2RAD;
            s.dir = Vec3(std::sin(a), 0, std::cos(a)); s.start = s.dir * -7.0f;
            char name[40]; std::snprintf(name, sizeof name, "car %.0f", deg);
            const Result r = worst(name, s, g);
            std::snprintf(what, sizeof what, "car at %.0f deg, %s: nobody lies down over it", deg, kGait[g]);
            check(!r.fell && r.lost <= (g == 2 && deg < 20.0f ? 0.60f : 0.0f), what, r.lost + (r.fell ? 10.0f : 0.0f));
        }
}

static void testKerb() {
    std::printf("\n[a kerb and a flight of steps]\n");
    char what[128];
    for (float rise : { 0.10f, 0.15f, 0.20f })
        for (int g = 0; g < 3; ++g) {
            Scene s; s.kerbZ = 0.0f; s.kerbY = rise;
            char name[40]; std::snprintf(name, sizeof name, "kerb %.0f cm", rise * 100.0f);
            const Result r = worst(name, s, g);
            std::snprintf(what, sizeof what, "%s, %s: a stumble at most", name, kGait[g]);
            check(!r.fell && r.lost <= 0.0f, what, r.lost + (r.fell ? 10.0f : 0.0f));
            std::snprintf(what, sizeof what, "%s, %s: and he runs on, share of a free run", name, kGait[g]);
            check(r.along >= 0.60f, what, r.along);
        }
    for (int g = 0; g < 3; ++g) {
        Scene s; s.kerbZ = 0.0f; s.kerbY = 0.17f; s.treads = 0.32f;
        const Result r = worst("steps up", s, g);
        std::snprintf(what, sizeof what, "steps up, %s: he does not go down on them", kGait[g]);
        check(!r.fell && r.lost <= 0.0f, what, r.lost + (r.fell ? 10.0f : 0.0f));
    }
}

static void testRise() {
    std::printf("\n[getting up: on the ground, not above it]\n");
    for (const bool back : { false, true })
        for (const float rise : { 1.20f, 1.85f }) {
            const Physique body = makePhysique(1.82f, 0.15f);
            HumanRig rig; rig.build(body.height);
            Character me; me.init(Vec3(), 0.0f); me.applyPhysique(body);
            Locomotion loco; loco.init(&rig); loco.reset(me.state());
            Knockdown fall; fall.init(&rig, 3u); fall.setBody(body);
            fall.cfg.riseTime = rise;
            Pose pose; pose.init(rig.skel);
            const float dt = 1.0f / 60.0f;
            for (int i = 0; i < 90; ++i) { me.update(Vec3(0, 0, 1), 1, dt); loco.update(me.state(), dt, pose); }
            if (back) fall.slip(me, 0.8f); else fall.trip(me, 0.8f);
            float high = 0.0f, low = 1.0f, jump = 0.0f, was = 0.0f;
            for (int i = 0; i < 900 && fall.active(); ++i) {
                me.update(Vec3(), 1, dt); fall.update(dt, me, pose);
                const float hip = pose.worldPos[(size_t)rig.pelvis].y;
                if (fall.phase() == FallPhase::Rising) {
                    float y = 9.0f;     // the root is a point between the feet, not a part of him
                    for (int b = 0; b < kHumanSkinBoneCount; ++b) if (b != rig.root) y = std::min(y, pose.worldPos[(size_t)b].y);
                    high = std::max(high, y); low = std::min(low, y);
                    jump = std::max(jump, std::fabs(hip - was));
                }
                was = hip;
            }
            char what[128];
            std::snprintf(what, sizeof what, "off his %s in %.2f s: the lowest of him is never higher than, m", back ? "back" : "face", rise);
            check(high < 0.17f, what, high);
            std::snprintf(what, sizeof what, "off his %s in %.2f s: nor deeper than, m", back ? "back" : "face", rise);
            check(low > -0.05f, what, low);
            std::snprintf(what, sizeof what, "off his %s in %.2f s: the hips move smoothly, m a frame", back ? "back" : "face", rise);
            check(jump < 0.06f, what, jump);
        }
}

#ifndef WALLS_BEFORE
// Straight into Knockdown, without the hands: whoever has none to spare, and
// what a body looks like in the frames where one owner of the pose gives it to
// the next.
static void testSlam() {
    std::printf("\n[no hands: the wall gets all of it]\n");
    struct Legs { const char* n; float traction, hurt; };
    for (const Legs& l : { Legs{ "sound", 1.0f, 1.0f }, Legs{ "on ice", 0.30f, 1.0f }, Legs{ "a bad leg", 1.0f, 0.45f } })
        for (float into : { 3.0f, 5.6f }) {
            const Physique body = makePhysique(1.82f, 0.15f);
            HumanRig rig; rig.build(body.height);
            Character me; me.init(Vec3(), 0.0f); me.applyPhysique(body);
            me.setTraction(l.traction); me.setHurtScale(l.hurt);
            Locomotion loco; loco.init(&rig); loco.reset(me.state());
            Knockdown fall; fall.init(&rig, 3u); fall.setBody(body);
            Pose pose; pose.init(rig.skel);
            const float dt = 1.0f / 60.0f;
            for (int i = 0; i < 90; ++i) { me.setVelocity(Vec3(0, 0, into)); me.update(Vec3(0, 0, 1), into > 4.0f ? 2 : 1, dt); loco.update(me.state(), dt, pose); }
            me.setVelocity(Vec3());
            fall.slam(me, into, Vec3(0, 0, -1));
            float lost = 0.0f, snap = 0.0f;
            bool fell = false;
            std::vector<Vec3> last;
            int owner = -1;
            for (int i = 0; i < 480; ++i) {
                me.update(Vec3(), 1, dt);
                if (fall.active()) {
                    lost += dt;
                    fall.update(dt, me, pose);
                    if (!fall.active()) { loco.reset(me.state()); loco.absorbLand(me.recover()); }
                } else { loco.update(me.state(), dt, pose); fall.handOver(dt, me, pose); }
                fell = fell || fall.grounded();
                std::vector<Vec3> now;
                for (int b = 0; b < kHumanSkinBoneCount; ++b) now.push_back(pose.worldPos[(size_t)b] - me.state().pos);
                // Only where the body changes hands: a recovery step and a head that meets the
                // ground are quick by themselves, a pose that is swapped shows here (0.45-0.68).
                const int now0 = fall.active() ? 1 + (int)fall.phase() : 0;
                if (now0 != owner)
                    for (size_t b = 0; b < last.size(); ++b) snap = std::max(snap, length(now[b] - last[b]));
                owner = now0;
                last = now;
            }
            char what[128];
            if (into < 4.0f || l.traction * l.hurt >= 1.0f) {
                std::snprintf(what, sizeof what, "%s, %.1f m/s: a step at most, s", l.n, into);
                check(!fell && lost <= (into < 4.0f ? 0.0f : 0.80f), what, lost + (fell ? 10.0f : 0.0f));
            } else {
                std::snprintf(what, sizeof what, "%s, %.1f m/s: that one may put him down, s", l.n, into);
                check(lost > 0.0f, what, lost);
            }
            std::snprintf(what, sizeof what, "%s, %.1f m/s: no pose is swapped when the body changes hands, m", l.n, into);
            check(snap < 0.16f, what, snap);
        }
}
#endif

int main(int argc, char** argv) {
    g_table = argc > 1 && !std::strcmp(argv[1], "table");
    testWall();
    testBrace();
    testAround();
    testCorner();
    testCar();
    testKerb();
#ifndef WALLS_BEFORE
    testSlam();
#endif
    testRise();
    std::printf("\n%s (%d failure%s)\n", g_fail ? "FAILED" : "PASSED", g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}
