// =============================================================================
//  jump_feel.cpp - what the player gets when he presses Space, or meets a step.
//
//  jump_logic checks the ballistics and vault_climb the geometry; both were
//  green while every jump at a run ended on the face. This one runs the frame
//  of main.cpp in the same order - ground, vault, jumper, controller, landing,
//  pose - at 30, 60 and 144 fps and measures what can be felt and seen:
//
//    * from the key to the feet leaving the ground, and height, and speed kept
//    * time in which the stick does nothing, and falls nobody asked for
//    * joints that move faster in one frame than a body can (a pop)
//    * soles inside the ground, and standing soles in the air
//
//  Run one part with:  jump_feel.exe [hop|sure|air|edge|stairs|vault] [-v | -vv]
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\jump_feel.cpp
//       src\anim\Jump.cpp src\anim\HeroMotion.cpp src\anim\Vault.cpp src\anim\Locomotion.cpp src\anim\Knockdown.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Jumper.cpp src\game\Character.cpp
//       src\game\Physique.cpp
//       /Fobuild\tobj\ /Fe:build\jump_feel.exe
// =============================================================================
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <functional>
#include "../src/anim/HeroMotion.h"
#include "../src/anim/Vault.h"
#include "../src/anim/Locomotion.h"
#include "../src/anim/Knockdown.h"
#include "../src/game/Jumper.h"

using namespace pm;

static int  g_fail = 0;
static bool g_verbose = false, g_frames = false, g_knees = false;

static void check(bool ok, const char* what, double got, double lim) {
    std::printf("  %s  %-58s %8.3f  (%.3f)\n", ok ? "ok  " : "FAIL", what, got, lim);
    if (!ok) ++g_fail;
}
static void most(const char* what, double got, double lim)  { check(got <= lim, what, got, lim); }
static void least(const char* what, double got, double lim) { check(got >= lim, what, got, lim); }

using HeightF = std::function<float(float, float)>;
static float heightCb(void* u, float x, float z) { return (*static_cast<HeightF*>(u))(x, z); }

struct Move { Vec3 dir; int gait = 0; bool jump = false; };

// ---------------------------------------------------------------------------
//  One frame of main.cpp, without the city.
// ---------------------------------------------------------------------------
struct Game {
    HumanRig rig;
    Physique phys = makePhysique(1.79f, 0.0f);
    Character hero;
    Locomotion loco;
    Jumper jumper;
    HeroMotion motion;
    Vault vault;
    Knockdown fall;
    Pose pose;
    HeightF ground = [](float, float) { return 0.0f; };
    std::vector<VaultBox> boxes;
    VaultOffer offer;
    float traction = 1.0f, limp = 0.0f;

    int trips = 0, snags = 0, vaults = 0;
    float t = 0;

    void init(const Vec3& at, float yaw) {
        rig.build(phys.height);
        pose.init(rig.skel);
        hero.init(at, yaw);
        hero.applyPhysique(phys);
        hero.setGroundHeight(ground(at.x, at.z));
        loco.init(&rig);
        loco.setHeightQuery(heightCb, &ground);
        loco.reset(hero.state());
        loco.cfg.snagSpeed = 1.0e3f;
        jumper.init(); jumper.setBody(phys);
        jumper.cfg.windup = 0.07f;
        motion.init(&rig, &loco);
        motion.setHeightQuery(heightCb, &ground);
        vault.init(&rig); vault.setBody(phys);
        fall.init(&rig);
        fall.setHeightQuery(heightCb, &ground);
    }

    Vec3 normalAt(float x, float z) const {
        const float e = 0.35f;
        return normalize(Vec3(ground(x - e, z) - ground(x + e, z), 2 * e, ground(x, z - e) - ground(x, z + e)));
    }

    void tripNow(float s) { if (!fall.active()) { fall.trip(hero, s); if (fall.active()) ++trips; } }

    void step(const Move& mIn, float dt) {
        Move m = mIn;
        t += dt;
        const Vec3 at = hero.state().pos;
        hero.setTraction(traction);
        hero.setGroundNormal(normalAt(at.x, at.z));
        hero.setMedium(1, 1, 1);
        hero.setFloating(false, 0);
        hero.setGroundHeight(ground(at.x, at.z));

        offer = vault.active() ? vault.offer()
              : vault.probe(hero.state().pos, hero.state().yaw, hero.groundHeight(),
                            boxes.empty() ? nullptr : boxes.data(), (int)boxes.size(), heightCb, &ground, hero.state().speed);
        if (m.jump && offer.ok && !vault.active() && !fall.active() && !jumper.airborne())
            if (vault.begin(offer, hero.state().pos, hero.state().yaw, hero.state().speed)) ++vaults;
        if (fall.active() && vault.active()) vault.reset();
        if (vault.active()) jumper.cancel(nullptr);
        else if (fall.active()) jumper.cancel(&hero);
        else {
            JumpInput ji;
            ji.pressed = m.jump && !offer.ok;
            jumper.update(dt, hero, ji);
            if (jumper.state().landed && !jumper.airborne()) hero.absorbLand(jumper.landingEffort(-jumper.state().landVy));
        }
        if (vault.active()) { m.dir = Vec3(); m.gait = 0; }
        hero.update(m.dir, m.gait, dt);
        if (!vault.active()) collide();

        if (jumper.state().landed) {
            const float vy = -jumper.state().landVy;
            const float hold = jumper.giveWay(hero.traction(), limp, hero.state().speed, jumper.jumped());
            if (vy > hold) tripNow(clampf(0.28f + (vy - hold) / 2.40f, 0.28f, 1.15f));
        }

        const bool owned = vault.active();
        if (owned) {
            vault.update(dt, pose);
            hero.setGroundHeight(vault.feet().y);
            hero.teleport(vault.feet());
            hero.setYaw(vault.yaw());
            if (vault.consumeFinished()) {
                hero.setVelocity(vault.leftoverVel());
                const float vy = -vault.landing().landVy;
                hero.absorbLand(jumper.landingEffort(vy));
                if (vy > jumper.giveWay(hero.traction(), limp, hero.state().speed)) tripNow(vault.tripStrength(hero.traction(), limp));
            } else hero.setVelocity(Vec3());
        }

        const CharacterState& cs = hero.state();
        loco.setGroundY(motion.floorUnder(cs, hero.groundHeight(), !jumper.airborne() && !owned && !fall.active(), dt));
        if (fall.active()) {
            fall.update(dt, hero, pose);
            motion.forget();
            if (!fall.active()) { loco.reset(hero.state()); loco.absorbLand(hero.recover()); }
        } else if (owned) {
            motion.finish(MoveMode::Vault, cs, 0, dt, pose);
            if (!vault.active()) { motion.land(cs, vault.lead(), 0.0f); loco.absorbLand(hero.recover()); }
        } else if (jumper.airborne()) {
            motion.air(jumper.state(), cs, dt, pose);
            motion.finish(MoveMode::Air, cs, 0, dt, pose);
        } else {
            if (jumper.state().landed) { motion.land(cs, motion.lead(), dt); loco.absorbLand(hero.recover()); }
            loco.update(cs, dt, pose);
            motion.finish(MoveMode::Gait, cs, jumper.state().windup, dt, pose);
            Locomotion::Snag sn;
            while (loco.consumeSnag(sn)) { ++snags; tripNow(clampf(sn.rise / 0.22f, 0.35f, 1.15f)); }
        }
    }

    void collide() {
        const float r = 0.30f;
        for (const VaultBox& b : boxes) {
            const Vec3 p = hero.state().pos;
            if (p.y >= b.center.y + b.half.y - 0.12f) continue;
            const float cx = clampf(p.x, b.center.x - b.half.x, b.center.x + b.half.x);
            const float cz = clampf(p.z, b.center.z - b.half.z, b.center.z + b.half.z);
            const Vec3 d(p.x - cx, 0, p.z - cz);
            const float dist = lengthXZ(d);
            if (dist < r && dist > 1e-4f) hero.pushOut(d * ((r - dist) / dist), d * (1.0f / dist));
        }
    }

    // Lowest point of a sole over the ground under it, m.
    float sole(int i) const {
        const Vec3 a = pose.worldPos[rig.foot[i]];
        const Quat q = pose.worldRot[rig.foot[i]];
        float low = 1e9f;
        const float zs[2] = { -0.055f * rig.scale, rig.plan.ballZ };
        for (float z : zs) {
            const Vec3 p = a + rotate(q, Vec3(0, -rig.ankleHeight, z));
            float d = p.y - ground(p.x, p.z);
            // Inside the corner of a step it is as deep as the way out, not as high as the step.
            if (d < 0) for (float o : { 0.01f, 0.02f, 0.03f, 0.04f, 0.06f, 0.08f })
                for (float s : { -o, o }) if (p.y >= ground(p.x, p.z + s)) d = std::max(d, -o);
            low = std::min(low, d);
        }
        return low;
    }
};

// ---------------------------------------------------------------------------
//  What a run of frames looked like.
// ---------------------------------------------------------------------------
struct Watch {
    // A joint against the hips' place on the ground. How much its velocity changes
    // in one frame, m/s: a pop is all of it in a frame, whatever the frame rate.
    float jolt[5] = {};             // pelvis, head, hand, foot, knee
    float joltAt[5] = {};
    float bent = 0;                 // a knee behind the line from hip to ankle: bent the wrong way, m
    float deep = 0;                 // deepest sole inside the ground, m
    float deepAt = 0;
    std::vector<Vec3> was, vel;
    int n = 0;

    void see(const Game& g, float dt) {
        const HumanRig& r = g.rig;
        const int bones[9] = { r.pelvis, r.head, r.hand[0], r.hand[1], r.foot[0], r.foot[1], r.calf[0], r.calf[1], r.chest };
        const int kind[9] = { 0, 1, 2, 2, 3, 3, 4, 4, 1 };
        std::vector<Vec3> now(9), v(9);
        for (int i = 0; i < 9; ++i) now[i] = g.pose.worldPos[bones[i]];
        if (n > 0) for (int i = 0; i < 9; ++i) v[i] = (now[i] - was[i]) * (1.0f / dt);
        if (n > 1) for (int i = 0; i < 9; ++i) {
            const float j = length(v[i] - vel[i]);
            if (j > jolt[kind[i]]) { jolt[kind[i]] = j; joltAt[kind[i]] = g.t; }
        }
        was = now; vel = v; ++n;
        const Vec3 face(std::sin(g.hero.state().yaw), 0, std::cos(g.hero.state().yaw));
        for (int i = 0; i < 2; ++i) {
            const Vec3 h = g.pose.worldPos[r.thigh[i]], k = g.pose.worldPos[r.calf[i]] - h;
            const Vec3 leg = normalizeSafe(g.pose.worldPos[r.foot[i]] - h, Vec3(0, -1, 0));
            // Only a leg that hangs: folded under the body the line says nothing.
            if (leg.y < -0.7f) bent = std::max(bent, -dot(k - leg * dot(k, leg), face));
        }
        for (int i = 0; i < 2; ++i) {
            const float d = -g.sole(i);
            if (d > deep) { deep = d; deepAt = g.t; }
        }
        if (g_knees) for (int i = 0; i < 2; ++i) { const Vec3 h = g.pose.worldPos[r.thigh[i]], k = g.pose.worldPos[r.calf[i]] - h, f = g.pose.worldPos[r.foot[i]] - h; std::printf("KNEE %.3f %d knee %.2f %.2f %.2f foot %.2f %.2f %.2f\n", g.t, i, k.x, k.y, k.z, f.x, f.y, f.z); }
        if (g_frames)
            std::printf("    %.3f feet y %.3f %.3f z %.3f %.3f sw %d%d z %.2f y %.3f v %.2f hip %.3f soles %+.3f %+.3f %s%s%s\n", g.t,
                        g.pose.worldPos[r.foot[0]].y, g.pose.worldPos[r.foot[1]].y, g.pose.worldPos[r.foot[0]].z, g.pose.worldPos[r.foot[1]].z, g.loco.legDebug(0).swinging, g.loco.legDebug(1).swinging, g.hero.state().pos.z,
                        g.hero.state().pos.y, g.hero.state().speed, g.pose.worldPos[r.pelvis].y, g.sole(0), g.sole(1),
                        g.jumper.airborne() ? "air " : "", g.vault.active() ? "vault " : "", g.fall.active() ? "DOWN" : "");
    }
    void print(const char* tag) const {
        std::printf("    %-26s jolt m/s: hips %.1f (%.2fs) head %.1f (%.2fs) hand %.1f (%.2fs) foot %.1f (%.2fs) knee %.1f (%.2fs); sole deep %.3f (%.2fs)\n",
                    tag, jolt[0], joltAt[0], jolt[1], joltAt[1], jolt[2], joltAt[2], jolt[3], joltAt[3], jolt[4], joltAt[4], deep, deepAt);
    }
};

static const Vec3 kFwd(0, 0, 1);
static const float kHz[3] = { 30, 60, 144 };
static const char* kGait[4] = { "stand", "walk", "jog", "sprint" };

struct JumpRun {
    float liftMs = -1, apex = 0, air = 0, before = 0, after = 0, least = 99, down = 0, back = -1;
    int trips = 0;
    Watch w;
};

// Warm up at a gait, jump at 1.5 s, watch until 1.6 s after it.
static JumpRun jumpAt(int gait, float hz, float phaseShift, const Vec3& airDir = kFwd) {
    // Not at the origin: a place taken for a direction does not show there.
    Game g; g.init(Vec3(12.0f, 0, -60.0f), 0);
    JumpRun r;
    const float dt = 1.0f / hz, press = 1.5f + phaseShift;
    bool pressed = false, was = false; float landed = -1, at = 0;
    while (g.t < press + 2.2f) {
        Move m; if (gait > 0) { m.dir = kFwd; m.gait = gait - 1; }
        if (g.t >= press && !pressed) { m.jump = pressed = true; at = g.t; r.before = g.hero.state().speed; }
        if (g.jumper.airborne()) m.dir = gait > 0 ? airDir : Vec3();
        g.step(m, dt);
        if (g.t > press - 0.1f) r.w.see(g, dt);
        if (pressed && r.liftMs < 0 && g.jumper.airborne()) r.liftMs = (g.t - at) * 1000.0f;
        r.apex = std::max(r.apex, g.hero.state().pos.y);
        if (g.jumper.airborne()) r.air += dt;
        if (was && !g.jumper.airborne() && landed < 0) landed = g.t;
        was = g.jumper.airborne();
        if (landed >= 0) {
            if (g.t < landed + 0.6f) r.least = std::min(r.least, g.hero.state().speed);
            if (r.back < 0 && !g.fall.active() && g.hero.state().speed >= 0.95f * r.before) r.back = g.t - landed;
        }
        if (g.fall.active()) r.down += dt;
    }
    r.trips = g.trips;
    return r;
}

static void testHop() {
    std::printf("[jump: standing, walking, jogging, sprinting]\n");
    for (int gait = 0; gait < 4; ++gait) {
        float lift = 0, kept = 9, back = 0, down = 0, hips = 0, hand = 0, foot = 0, head = 0, deep = 0, bent = 0; int trips = 0;
        for (float hz : kHz) {
            for (int p = 0; p < 6; ++p) {
                const JumpRun r = jumpAt(gait, hz, p * 0.11f);
                lift = std::max(lift, r.liftMs); down = std::max(down, r.down); trips += r.trips;
                if (gait) { kept = std::min(kept, r.least / std::max(r.before, 0.1f)); back = std::max(back, r.back < 0 ? 9.0f : r.back); }
                hips = std::max(hips, r.w.jolt[0]); head = std::max(head, r.w.jolt[1]);
                hand = std::max(hand, r.w.jolt[2]); foot = std::max(foot, r.w.jolt[3]); deep = std::max(deep, r.w.deep); bent = std::max(bent, r.w.bent);
                if (p == 0) {
                    std::printf("  %-6s %3.0f fps: lift %.0f ms, apex %.2f m, air %.2f s, speed %.2f -> least %.2f, back after %.2f s, off feet %.2f s\n",
                                kGait[gait], hz, r.liftMs, r.apex, r.air, r.before, gait ? r.least : 0, r.back, r.down);
                    r.w.print("");
                }
            }
        }
        std::printf("  -- %s, 18 jumps\n", kGait[gait]);
        check(trips == 0, "falls nobody asked for", trips, 0);
        most("off his feet, s", down, 0);
        most("key to lift-off, ms", lift, gait == 0 ? 130 : 40);
        if (gait) { least("share of the speed kept over the landing", kept, 0.80); most("back at 95 % of it after, s", back, 0.35); }
        most("hips jolt, m/s in a frame", hips, 4.2);
        most("head or chest jolts, m/s", head, 4.5);
        most("a hand jolts, m/s", hand, 8);
        most("a foot jolts, m/s", foot, 14);
        most("deepest sole in the ground, m", deep, 0.03);
        most("a knee bent backwards, m", bent, 0.03);
    }
}

// The player never goes down off a jump of his own: not on ice, not lame, not
// up or down a kerb, a flight of steps or on to somebody.
static void testSure() {
    std::printf("[a jump always ends on the feet]\n");
    struct Place { const char* name; HeightF h; };
    const Place places[] = {
        { "flat", [](float, float) { return 0.0f; } },
        { "kerb up", [](float, float z) { return z > 6.0f ? 0.15f : 0.0f; } },
        { "kerb down", [](float, float z) { return z > 6.0f ? 0.0f : 0.15f; } },
        { "steps up", [](float, float z) { return 0.17f * clampf(std::floor((z - 5.0f) / 0.5f) + 1, 0, 12); } },
        { "steps down", [](float, float z) { return 0.17f * clampf(12 - std::floor((z - 5.0f) / 0.5f), 0, 12); } },
        { "platform of 1.2 m", [](float, float z) { return z > 6.0f ? 0.0f : 1.2f; } } };
    struct Legs { const char* name; float grip, limp; };
    const Legs legs[] = { { "dry", 1.0f, 0 }, { "ice", 0.14f, 0 }, { "lame", 1.0f, 1.0f }, { "lame on ice", 0.14f, 1.0f } };
    for (const Place& pl : places) for (const Legs& l : legs) {
        int jumps = 0, fell = 0; float worst = 0;
        for (int gait = 0; gait < 4; ++gait) for (float hz : kHz) for (int p = 0; p < 4; ++p) {
            Game g; g.ground = pl.h; g.traction = l.grip; g.limp = l.limp;
            const float dt = 1.0f / hz;
            // Off the ground within a metre and a half of the edge, whatever the pace.
            const float from = 5.0f + 0.3f * p;
            g.init(Vec3(3.0f, pl.h(3.0f, gait ? from - 5.0f : from), gait ? from - 5.0f : from), 0);
            bool pressed = false; float end = 0;
            while (g.t < 25 && (!pressed || g.t < end)) {
                Move m; if (gait) { m.dir = kFwd; m.gait = gait - 1; }
                if (!pressed && g.t > 0.5f && g.hero.state().pos.z >= from - 0.01f) { m.jump = pressed = true; end = g.t + 2.0f; ++jumps; }
                const int was = g.trips;
                g.step(m, dt);
                // Walking off the platform after it is a drop, and another matter.
                if (g.trips > was && (g.jumper.jumped() || !g.jumper.state().landed)) ++fell;
                if (g.jumper.state().landed) worst = std::max(worst, -g.jumper.state().landVy);
            }
        }
        char what[96]; std::snprintf(what, sizeof what, "%s, %s: falls in %d jumps (landing up to %.1f)", pl.name, l.name, jumps, worst);
        check(jumps >= 36 && fell == 0, what, fell, 0);
    }
    // Nor over what he meets in the air: toes and soles have no say in it, a bumper does.
    for (int blow = 0; blow < 3; ++blow) {
        Game g; g.init(Vec3(), 0);
        for (int i = 0; i < 90; ++i) { Move m; m.dir = kFwd; m.gait = 2; g.step(m, 1.0f / 60); }
        g.fall.setSure(true);
        const HitResult r = blow == 0 ? g.fall.trip(g.hero, 1.0f) : blow == 1 ? g.fall.slip(g.hero, 1.0f)
                                      : g.fall.strike(g.hero, Vec3(6, 0, 0), 0.5f);
        check((r == HitResult::None) == (blow < 2), blow == 0 ? "sure of his feet: a toe caught is nothing" : blow == 1 ? "a slip is nothing" : "a car still knocks him down", (int)r, blow < 2 ? 0 : 1);
    }
}

static void testAir() {
    std::printf("[in the air: turning, and a jump asked for early]\n");
    for (float hz : kHz) {
        const float dt = 1.0f / hz;
        Game g; g.init(Vec3(), 0);
        bool pressed = false; float yaw = 0, turned = 0, speed0 = 0, speed1 = 0;
        while (g.t < 3.5f) {
            Move m; m.dir = kFwd; m.gait = 1;
            if (g.t >= 1.5f && !pressed) { m.jump = pressed = true; yaw = g.hero.state().yaw; speed0 = g.hero.state().speed; }
            if (g.jumper.airborne()) m.dir = Vec3(1, 0, 0);
            g.step(m, dt);
            if (g.jumper.airborne()) { turned = g.hero.state().yaw - yaw; speed1 = g.hero.state().speed; }
        }
        std::printf("  %3.0f fps: jog, stick thrown 90 deg in the air: body turns %.0f deg, speed %.2f -> %.2f\n",
                    hz, turned * RAD2DEG, speed0, speed1);
        least("turns in the air, deg", turned * RAD2DEG, 25);
        // Let go of the stick in the air: nothing there to brake on.
        Game b; b.init(Vec3(), 0); pressed = false; speed0 = speed1 = 0;
        while (b.t < 2.2f) {
            Move m; m.dir = kFwd; m.gait = 2;
            if (b.t >= 1.5f && !pressed) { m.jump = pressed = true; speed0 = b.hero.state().speed; }
            if (b.jumper.airborne()) m.dir = Vec3();
            b.step(m, dt); if (b.jumper.airborne()) speed1 = b.hero.state().speed;
        }
        least("speed kept with the stick let go in the air, share", speed1 / speed0, 0.75);
        // Pressed 100 ms before the ground: it must fire on landing.
        for (float early : { 0.03f, 0.10f, 0.18f }) {
            Game e; e.init(Vec3(), 0); pressed = false; bool second = false, asked = false; float land = -1;
            // The first run finds when it lands.
            for (int pass = 0; pass < 2; ++pass) {
                Game q; q.init(Vec3(), 0); pressed = false; asked = false; bool air = false;
                while (q.t < 3.5f) {
                    Move m; m.dir = kFwd; m.gait = 1;
                    if (q.t >= 1.5f && !pressed) m.jump = pressed = true;
                    if (pass == 1 && !asked && q.t >= land - early) { m.jump = asked = true; }
                    q.step(m, dt);
                    if (pass == 0 && air && !q.jumper.airborne()) { land = q.t; break; }
                    if (pass == 1 && q.t > land - dt * 0.5f && q.t < land + 0.12f && q.jumper.airborne() && q.jumper.state().vy > 0) second = true;
                    air = q.jumper.airborne();
                }
            }
            char what[80]; std::snprintf(what, sizeof what, "a press %.0f ms before the ground jumps again", early * 1000);
            check(second, what, second, 1);
        }
    }
}

static void testEdge() {
    std::printf("[stepping off an edge]\n");
    for (float h : { 0.12f, 0.17f, 0.30f, 0.45f, 0.80f, 1.20f, 2.00f }) {
        for (int gait = 0; gait < 3; ++gait) {
            float down = 0, kept = 9, hips = 0, foot = 0, deep = 0, air = 0;
            for (float hz : kHz) {
                Game g; g.ground = [h](float, float z) { return z < 4.0f ? h : 0.0f; };
                g.init(Vec3(0, h, 0), 0);
                const float dt = 1.0f / hz; Watch w; float before = 0, after = 99, a = 0, d = 0, over = -1;
                while (g.t < 5.5f && (over < 0 || g.t < over + 1.6f)) {
                    Move m; m.dir = kFwd; m.gait = gait;
                    g.step(m, dt);
                    if (g.hero.state().pos.z < 4) before = g.hero.state().speed;
                    else { if (over < 0) over = g.t; if (!g.jumper.airborne()) after = std::min(after, g.hero.state().speed); }
                    if (g.hero.state().pos.z > 3) w.see(g, dt);
                    if (g.jumper.airborne()) a += dt;
                    if (g.fall.active()) d += dt;
                }
                air = std::max(air, a); down = std::max(down, d); kept = std::min(kept, after / before);
                hips = std::max(hips, w.jolt[0]); foot = std::max(foot, w.jolt[3]); deep = std::max(deep, w.deep);
            }
            std::printf("  %.2f m at a %-6s: in the air %.2f s, off feet %.2f s, speed kept %.2f, jolt hips %.1f foot %.1f, sole deep %.3f\n",
                        h, kGait[gait + 1], air, down, kept, hips, foot, deep);
            char w1[80];
            if (h < 0.35f) { std::snprintf(w1, sizeof w1, "a step of %.2f m is a step, not a fall, s in the air", h); most(w1, air, 0); }
            if (h < 1.5f)  { std::snprintf(w1, sizeof w1, "%.2f m does not put him on the ground, s", h); most(w1, down, 0); }
            if (h < 1.0f)  least("speed kept", kept, 0.70);
            most("hips jolt, m/s", hips, 5.0);
            most("a foot jolts, m/s", foot, 14);
            most("deepest sole, m", deep, 0.05);
        }
    }
}

static void testStairs() {
    std::printf("[stairs of 17 x 50 cm, kerbs and slopes]\n");
    struct Way { const char* name; HeightF h; float z0; float dirZ; };
    const auto stair = [](float, float z) { const int i = (int)std::floor((z - 3.0f) / 0.5f) + 1; return 0.17f * clampf((float)i, 0, 12); };
    const auto kerb = [](float, float z) { return z > 3.0f && z < 6.0f ? 0.15f : 0.0f; };
    const auto up = [](float, float z) { return 0.36f * clampf(z - 3.0f, 0, 6); };
    const auto across = [](float x, float) { return 0.27f * x; };
    const Way ways[] = { { "stairs up", stair, 0, 1 }, { "stairs down", stair, 11.0f, -1 }, { "kerb up and down", kerb, 0, 1 },
                         { "slope of 20 deg up", up, 0, 1 }, { "slope of 20 deg down", up, 11, -1 }, { "slope of 15 deg across", across, 0, 1 } };
    for (const Way& way : ways) for (int gait = 0; gait < 3; ++gait) {
        float air = 0, down = 0, hips = 0, foot = 0, deep = 0, kept = 9, footAt = 0; int snags = 0;
        for (float hz : kHz) {
            Game g; g.ground = way.h; g.init(Vec3(0, way.h(0, way.z0), way.z0), way.dirZ > 0 ? 0 : PI);
            const float dt = 1.0f / hz; Watch w; float top = 0;
            while (g.t < 8 && std::fabs(g.hero.state().pos.z - way.z0) < 11) {
                Move m; m.dir = Vec3(0, 0, way.dirZ); m.gait = gait; g.step(m, dt);
                if (g.t > 0.5f) w.see(g, dt);
                if (g.jumper.airborne()) air += dt;
                if (g.fall.active()) down += dt;
                top = std::max(top, g.hero.state().speed);
                if (g.t > 1.5f) kept = std::min(kept, g.hero.state().speed / top);
            }
            if (w.jolt[3] > foot) footAt = w.joltAt[3];
            hips = std::max(hips, w.jolt[0]); foot = std::max(foot, w.jolt[3]); deep = std::max(deep, w.deep); snags += g.snags;
        }
        if (g_verbose) std::printf("foot at %.2f\n", footAt);
        std::printf("  %-22s %-6s: in the air %.2f s, off feet %.2f s (%d snags), least speed %.2f, jolt hips %.1f foot %.1f, sole deep %.3f\n",
                    way.name, kGait[gait + 1], air, down, snags, kept, hips, foot, deep);
        most("falls on a step, s in the air", air, 0);
        most("off his feet, s", down, 0);
        most("hips jolt, m/s", hips, 5.0);
        most("a foot jolts, m/s", foot, 14);
        most("deepest sole, m", deep, 0.06);
    }
}

static void testVault() {
    std::printf("[over and on to things]\n");
    struct Thing { const char* name; float h, thick; };
    const Thing things[] = { { "low crate", 0.35f, 0.5f }, { "bench", 0.50f, 0.6f }, { "rail", 0.90f, 0.10f }, { "fence", 1.24f, 0.12f }, { "crate", 0.90f, 1.0f } };
    for (const Thing& th : things) for (int gait = 0; gait < 4; ++gait) for (float deg : { 0.0f, 35.0f }) {
        float time = 0, down = 0, kept = 9, hips = 0, hand = 0, foot = 0, knee = 0, deep = 0, inside = 0, bent = 0; int did = 0;
        for (float hz : kHz) {
            const float a = deg * DEG2RAD; const Vec3 dir(std::sin(a), 0, std::cos(a));
            Game g; VaultBox b; b.center = Vec3(0, th.h * 0.5f, 5 + th.thick * 0.5f); b.half = Vec3(3, th.h * 0.5f, th.thick * 0.5f);
            g.boxes.push_back(b);
            const float back = gait == 0 ? 0.6f : 4.5f;
            g.init(Vec3(-dir.x * back, 0, 5 - dir.z * back), a);
            const float dt = 1.0f / hz; Watch w; bool pressed = false; float before = 0, after = -1, busy = 0, end = -1;
            while (g.t < 7 && (end < 0 || g.t < end + 0.8f)) {
                Move m; if (gait) { m.dir = dir; m.gait = gait - 1; }
                if (!pressed && (gait ? 5 - g.hero.state().pos.z < 0.80f : g.t > 1.0f)) { m.jump = pressed = true; before = g.hero.state().speed; }
                g.step(m, dt);
                if (pressed || g.t > 0.5f) w.see(g, dt);
                if (g.vault.active()) busy += dt; else if (pressed && busy > 0 && end < 0) { end = g.t; after = g.hero.state().speed; }
                if (g.fall.active()) down += dt;
                // The shins and feet are not allowed through the box.
                for (int i = 0; i < 2; ++i) for (float s : { 0.35f, 0.7f, 1.0f }) {
                    const Vec3 p = lerp(g.pose.worldPos[g.rig.calf[i]], g.pose.worldPos[g.rig.foot[i]], s);
                    if (g.vault.active() && p.z > 5 && p.z < 5 + th.thick)
                        inside = std::max(inside, std::min(th.h - p.y, std::min(p.z - 5, 5 + th.thick - p.z)));
                }
            }
            did += g.vaults; time = std::max(time, busy); if (gait) kept = std::min(kept, after / std::max(before, 0.1f));
            hips = std::max(hips, w.jolt[0]); foot = std::max(foot, w.jolt[3]); knee = std::max(knee, w.jolt[4]); bent = std::max(bent, w.bent); deep = std::max(deep, w.deep);
            // A quick reach for the edge is most of itself within one frame at 30 fps, and not in 16 ms.
            hand = std::max(hand, w.jolt[2] * (hz < 45 ? 0.6f : 1.0f));
            if (g_verbose) w.print(th.name);
        }
        std::printf("  %-9s %.2f x %.2f m, %-6s %2.0f deg: %d/3 taken, %.2f s, off feet %.2f s, speed kept %.2f, jolt hips %.1f hand %.1f foot %.1f, sole deep %.3f, leg in the box %.3f\n",
                    th.name, th.h, th.thick, kGait[gait], deg, did, time, down, gait ? kept : 0, hips, hand, foot, deep, inside);
        check(did == 3, "taken", did, 3);
        most("off his feet, s", down, 0);
        most("hips jolt, m/s", hips, 5.0);
        most("a hand jolts, m/s (at 30 fps x 0.6)", hand, 10);
        most("a knee jolts, m/s", knee, 25);
        most("a knee bent backwards, m", bent, 0.08);
        most("deepest sole, m", deep, 0.05);
        most("leg through the box, m", inside, 0.10);
        if (gait > 1) least("speed kept", kept, 0.55);
    }
    // Refused: too high, blocked, wrong way - a jump comes out instead.
    Game g; VaultBox wall; wall.center = Vec3(0, 1.0f, 5.2f); wall.half = Vec3(3, 1.0f, 0.2f); g.boxes.push_back(wall);
    g.init(Vec3(0, 0, 4.4f), 0);
    bool hop = false;
    for (int i = 0; i < 90; ++i) { Move m; m.jump = i == 30; g.step(m, 1.0f / 60); hop |= g.jumper.airborne(); }
    check(hop && g.vaults == 0, "a wall of 2 m is refused and the key still jumps", hop, 1);
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* only = nullptr;
    for (int i = 1; i < argc; ++i) { if (!std::strcmp(argv[i], "-v")) g_verbose = true; else if (!std::strcmp(argv[i], "-vv")) g_verbose = g_frames = true; else if (!std::strcmp(argv[i], "-knees")) g_knees = true; else only = argv[i]; }
    const auto on = [&](const char* n) { return !only || !std::strcmp(only, n); };
    if (on("hop")) testHop();
    if (on("sure")) testSure();
    if (on("air")) testAir();
    if (on("edge")) testEdge();
    if (on("stairs")) testStairs();
    if (on("vault")) testVault();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
