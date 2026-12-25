// =============================================================================
//  people_run.cpp - the player goes through people and never ends on the floor.
//
//  The user's rule: nobody on foot puts the player down. Standing, running at him,
//  falling onto him, lying in the way: he is slowed or turned aside, upright, and
//  the stick is his. At a walk, a jog and a sprint, at 30, 60 and 144 fps, sound,
//  on ice, hurt and spent. Pedestrians may fall.
//
//    fell   frames off his feet     lost  s without control
//    gone   m covered towards where the stick points, as a share of a free run
//    stuck  the longest he stood still with the stick held, s
//
//  `people_run before` plays the same with the old rules (peopleProof off, a
//  sprint not bent round a trunk); `table` prints every row.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\people_run.cpp ^
//       src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp src\game\CarContact.cpp src\game\Character.cpp ^
//       src\game\Physique.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp ^
//       src\anim\Knockdown.cpp src\anim\Melee.cpp src\game\Pedestrian.cpp ^
//       src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp ^
//       src\world\Ground.cpp src\world\Water.cpp ^
//       /Fobuild\tobj\ /Fe:build\people_run.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>
#include "../src/game/Crowd.h"
#include "../src/body/HitReact.h"

using namespace pm;

static int  g_fail = 0;
static bool g_table = false, g_before = false;
static const char* kGait[] = { "walk", "jog", "sprint" };

static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-62s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

struct Legs { const char* n; float traction, hurt, strain; };

struct Man {                        // the player's half of the frame, in main.cpp's order
    Physique phys; HumanRig rig; Character ctrl; Locomotion loco;
    Knockdown fall; Pose pose; Brush brush; Underfoot under;
    Vec3 want; bool off = false;
    void init(const Vec3& at, float yaw, const Legs& l) {
        phys = makePhysique(1.79f, 0.0f); rig.build(phys.height);
        ctrl.init(at, yaw); ctrl.applyPhysique(phys);
        ctrl.setTraction(l.traction); ctrl.setHurtScale(l.hurt); ctrl.setStrain(l.strain);
        loco.init(&rig); loco.reset(ctrl.state());
        fall.init(&rig, 3u); fall.setBody(phys);
        fall.cfg.peopleProof = !g_before;
        pose.init(rig.skel); brush.init(&rig); under.init(&rig);
    }
    void frame(const Vec3& stick, int gait, float dt, Crowd& c) {
        want = (g_before && gait >= 2) ? stick : c.floor().bend(0, ctrl.state().pos, stick);
        ctrl.update(want, gait, dt);
        off = fall.active();
        if (!off) ctrl.addImpulse(brush.push(dt, ctrl.state().velocity));
        want = want * (gait <= 0 ? ctrl.config.walkSpeed : ctrl.config.jogSpeed);
        c.setPlayerGround(&rig, &pose, under.raised());
        c.resolve(ctrl, phys.radius(), dt, &fall);
        if (fall.active()) {
            fall.update(dt, ctrl, pose);
            under.fall(dt, c.floor(), 0, fall, pose);
            if (!fall.active()) { loco.reset(ctrl.state()); loco.absorbLand(ctrl.recover()); }
        } else {
            loco.update(ctrl.state(), dt, pose);
            fall.handOver(dt, ctrl, pose);
            under.walk(dt, c.floor(), 0, ctrl.state(), loco, pose);
            float met = 0.0f;
            if (under.consumeTrip(met) && !fall.active()) fall.overSomebody(ctrl, met);
            Locomotion::Snag sn;
            while (loco.consumeSnag(sn)) if (!fall.active()) fall.stumble(ctrl, sn.rise);
        }
        c.animate(dt);
        const BrushBody b{ &brush, &rig, &pose, ctrl.state().velocity, want, ctrl.mass(), off };
        c.touch(dt, &b);
    }
};

static void place(Actor& a, float h, const Vec3& at, float yaw) {
    a.phys = makePhysique(h, 0.0f); a.rig.build(a.phys.height);
    a.radius = a.phys.radius();
    a.ctrl.init(at, yaw); a.ctrl.applyPhysique(a.phys);
    a.loco.init(&a.rig); a.loco.reset(a.ctrl.state());
    a.fall.init(&a.rig, 9u); a.fall.setBody(a.phys);
    a.brush.init(&a.rig); a.under.init(&a.rig); a.react->init(&a.rig, a.phys, 5u);
    a.pose.init(a.rig.skel);
}

struct Row {
    int fell = 0; float lost = 0.0f, gone = 0.0f, stuck = 0.0f;
    void worst(const Row& o) {
        fell += o.fell; lost = std::max(lost, o.lost); stuck = std::max(stuck, o.stuck); gone = std::min(gone, o.gone);
    }
};

struct Watch {
    Row r; float still = 0.0f; Vec3 was; float s = 0.0f;
    void look(const Man& m, const Vec3& stick, float dt) {
        if (m.fall.grounded() || m.fall.phase() == FallPhase::Falling) ++r.fell;
        if (m.fall.active()) r.lost += dt;
        s += dot(m.ctrl.state().pos - was, stick); was = m.ctrl.state().pos;
        still = lengthXZ(m.ctrl.state().velocity) < 0.25f ? still + dt : 0.0f;
        r.stuck = std::max(r.stuck, still);
    }
};

static HumanRig g_mesh;
static const float kFps[] = { 30.0f, 60.0f, 144.0f };
static const Legs kLegs[] = { { "sound", 1.0f, 1.0f, 0.0f }, { "on ice", 0.35f, 1.0f, 0.0f },
                              { "hurt", 1.0f, 0.50f, 0.0f }, { "spent", 1.0f, 1.0f, 0.80f } };

using Setup = std::function<void(Crowd&)>;
using Drive = std::function<void(Crowd&, Man&, float t, float dt)>;

// He runs up from 6 m away for `run` seconds with the stick straight ahead.
static Row play(int people, int gait, float fps, const Legs& legs, float x, float run,
                const Setup& setup, const Drive& drive) {
    const float dt = 1.0f / fps;
    float free = 0.0f;
    for (int pass = 0; pass < 2; ++pass) {          // first with nobody there
        Crowd c; c.init(&g_mesh, people, 7u, 20.0f);
        for (int i = 0; i < people; ++i) place(c.actor(i), 1.79f, Vec3(200.0f + 3.0f * i, 0, 200.0f), PI);
        Man m; m.init(Vec3(x, 0, 0), 0.0f, legs);
        if (pass) setup(c);
        const Vec3 stick(0, 0, 1);
        for (int i = 0; i < (int)(1.0f * fps); ++i) { // whoever falls is down by now
            if (pass) drive(c, m, -1.0f, dt);
            for (int k = 0; k < people; ++k) c.actor(k).ctrl.update(Vec3(), 1, dt);
            m.frame(Vec3(), gait, dt, c);
        }
        Watch w; w.was = m.ctrl.state().pos;
        for (int i = 0; i < (int)(run * fps); ++i) {
            if (pass) drive(c, m, i * dt, dt);
            else for (int k = 0; k < people; ++k) c.actor(k).ctrl.update(Vec3(), 1, dt);
            m.frame(stick, gait, dt, c);
            w.look(m, stick, dt);
        }
        if (!pass) free = std::max(w.s, 0.1f);
        else { w.r.gone = w.s / free; return w.r; }
    }
    return Row();
}

static void stand(Crowd& c, float dt) {
    for (int k = 0; k < c.count(); ++k) {
        Actor& a = c.actor(k);
        a.ctrl.update(Vec3(), 1, dt);
        if (!a.fall.active()) a.ctrl.addImpulse(a.brush.push(dt, a.ctrl.state().velocity));
    }
}

static float runFor(int gait) { return gait == 0 ? 7.0f : gait == 1 ? 4.0f : 3.0f; }

// Every place, frame rate and pair of legs of one scene at one gait.
static void sweep(const char* name, int people, const std::vector<float>& xs, float least,
                  const std::function<Setup(float)>& setup, const Drive& drive) {
    for (int gait = 0; gait < 3; ++gait) {
        Row all, ice; all.gone = ice.gone = 9.0f;
        for (const Legs& l : kLegs) for (float fps : kFps) for (float x : xs) {
            const Row r = play(people, gait, fps, l, x, runFor(gait), setup(x), drive);
            if (g_table) std::printf("    %-26s %-6s %-6s %3.0f x %+.2f  fell %3d lost %.2f gone %.2f stuck %.2f\n",
                                     name, kGait[gait], l.n, fps, x, r.fell, r.lost, r.gone, r.stuck);
            (l.traction < 0.5f ? ice : all).worst(r);
        }
        char what[128];
        std::snprintf(what, sizeof what, "%s, %s: frames on the floor", name, kGait[gait]);
        check(all.fell + ice.fell == 0, what, all.fell + ice.fell);
        std::snprintf(what, sizeof what, "%s, %s: without control, s", name, kGait[gait]);
        check(std::max(all.lost, ice.lost) <= 0.0f, what, std::max(all.lost, ice.lost));
        // Stopped on ice, nobody is quickly under way again: a limit of its own.
        std::snprintf(what, sizeof what, "%s, %s, on ice: longest stand, s", name, kGait[gait]);
        check(ice.stuck < 1.10f, what, ice.stuck);
        std::snprintf(what, sizeof what, "%s, %s: longest stand with the stick held, s", name, kGait[gait]);
        check(all.stuck < 0.75f, what, all.stuck);
        std::snprintf(what, sizeof what, "%s, %s: gets on, share of a free run", name, kGait[gait]);
        check(all.gone > least, what, all.gone);
    }
}

static void testStanding() {
    std::printf("\n[somebody stands in the way]\n");
    const auto still = [](Crowd& c, Man&, float, float dt) { stand(c, dt); };
    sweep("one", 1, { 0.0f, 0.15f, 0.30f, 0.50f }, 0.30f, [](float) {
        return [](Crowd& c) { c.actor(0).ctrl.teleport(Vec3(0, 0, 6.0f)); }; }, still);
    sweep("a queue of five", 5, { 0.10f, 0.35f }, 0.20f, [](float) {
        return [](Crowd& c) { for (int i = 0; i < 5; ++i) c.actor(i).ctrl.teleport(Vec3(0.12f * (i & 1), 0, 6.0f + 1.1f * i)); }; }, still);
}

static void testRunning() {
    std::printf("\n[somebody runs into him]\n");
    for (const float from : { 0.0f, 90.0f, 180.0f }) {
        char name[48]; std::snprintf(name, sizeof name, "a sprinter from %.0f deg", from);
        const Vec3 d(std::sin(from * DEG2RAD), 0, std::cos(from * DEG2RAD));
        sweep(name, 1, { 0.0f, 0.25f }, 0.25f, [](float) { return [](Crowd&) {}; },
              [d](Crowd& c, Man& m, float t, float dt) {
                  Actor& a = c.actor(0);
                  if (t < 0.8f) { a.ctrl.teleport(m.ctrl.state().pos + d * 5.0f + Vec3(0.1f, 0, 0)); a.ctrl.setVelocity(d * -5.8f); }
                  const Vec3 to = m.ctrl.state().pos - a.pos();
                  // At him until they have met; then he has had enough and stands.
                  a.ctrl.update(t < 0.0f || t > 2.0f ? Vec3() : normalizeSafe(Vec3(to.x, 0, to.z), -d), 2, dt);
              });
    }
}

static void testLying() {
    std::printf("\n[somebody lies in the way]\n");
    for (const float turn : { 0.0f, 45.0f, 90.0f }) {
        char name[48]; std::snprintf(name, sizeof name, "one lying at %.0f deg", turn);
        const Vec3 d(std::sin(turn * DEG2RAD), 0, std::cos(turn * DEG2RAD));
        sweep(name, 1, { -1.2f, -0.8f, -0.4f, 0.0f, 0.4f, 0.8f, 1.2f }, 0.45f, [d](float) {
            return [d](Crowd& c) { c.actor(0).ctrl.teleport(Vec3(0, 0, 6.0f)); c.actor(0).fall.knock(c.actor(0).ctrl, d * 3.0f, 1.2f); }; },
            [](Crowd& c, Man&, float, float dt) { if (c.actor(0).fall.grounded()) c.actor(0).fall.holdDown(); stand(c, dt); });
    }
    sweep("four lying in a heap", 4, { -0.5f, 0.0f, 0.5f }, 0.25f, [](float) {
        return [](Crowd& c) { for (int i = 0; i < 4; ++i) {
            c.actor(i).ctrl.teleport(Vec3(0.9f * (i & 1) - 0.45f, 0, 5.5f + 0.9f * (i >> 1)));
            c.actor(i).fall.knock(c.actor(i).ctrl, Vec3(i & 1 ? 1.0f : -1.0f, 0, 0.5f * i) * 2.0f, 1.2f); } }; },
        [](Crowd& c, Man&, float, float dt) { for (int i = 0; i < 4; ++i) if (c.actor(i).fall.grounded()) c.actor(i).fall.holdDown(); stand(c, dt); });
}

static void testFalling() {
    std::printf("\n[somebody falls onto him or gets up under him]\n");
    sweep("a falling man", 1, { 0.0f, 0.3f }, 0.30f, [](float) { return [](Crowd&) {}; },
          [](Crowd& c, Man& m, float t, float dt) {
              Actor& a = c.actor(0);
              if (t < 1.0f) a.ctrl.teleport(m.ctrl.state().pos + Vec3(0.75f, 0, 0.7f));
              else if (!a.fall.active() && t < 1.0f + 2.0f * dt)
                  a.fall.knock(a.ctrl, Vec3(-4.0f, 0, -1.0f) + m.ctrl.state().velocity, 1.2f);
              stand(c, dt);
          });
}

// A street full of them, a third on the ground, and he runs to and fro in it.
static void testCrowd() {
    std::printf("\n[twenty seconds in the thick of it]\n");
    for (int gait = 0; gait < 3; ++gait) {
        Row all; int down = 0;
        for (float fps : kFps) for (uint32_t seed = 1; seed <= 3; ++seed) {
            const float dt = 1.0f / fps;
            Crowd c; c.init(&g_mesh, 24, seed * 7717u, 5.0f);
            Man m; m.init(Vec3(), 0.0f, kLegs[seed % 4]);
            for (int i = 0; i < 8; ++i) c.knockDown(c.actor(i).entity, Vec3(i & 1 ? 3.0f : -3.0f, 0, 1.0f), 1.2f);
            Watch w; w.was = m.ctrl.state().pos;
            for (int i = 0; i < (int)(20.0f * fps); ++i) {
                const float t = i * dt, turn = std::floor(t / 1.7f) * 2.4f;
                Vec3 stick(std::sin(turn), 0, std::cos(turn));
                const Vec3 p = m.ctrl.state().pos;
                if (lengthXZ(p) > 5.0f) stick = normalizeSafe(Vec3(-p.x, 0, -p.z), stick);
                for (int k = 0; k < 8; ++k) if (c.actor(k).fall.grounded()) c.actor(k).fall.holdDown();
                c.think(dt, p, m.phys.radius());
                m.frame(stick, gait, dt, c);
                w.look(m, stick, dt);
                down = std::max(down, c.down());
            }
            if (g_table) std::printf("    crowd %-6s %3.0f seed %u  fell %3d lost %.2f stuck %.2f\n", kGait[gait], fps, seed, w.r.fell, w.r.lost, w.r.stuck);
            all.worst(w.r);
        }
        char what[128];
        std::snprintf(what, sizeof what, "crowd, %s: frames on the floor", kGait[gait]);
        check(all.fell == 0, what, all.fell);
        std::snprintf(what, sizeof what, "crowd, %s: without control, s", kGait[gait]);
        check(all.lost <= 0.0f, what, all.lost);
        std::snprintf(what, sizeof what, "crowd, %s: there was somebody to fall over", kGait[gait]);
        check(down >= 6, what, down);
    }
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "table")) g_table = true;
        if (!std::strcmp(argv[i], "before")) g_before = true;
    }
    g_mesh.build();
    testStanding();
    testRunning();
    testLying();
    testFalling();
    testCrowd();
    std::printf("\n%s (%d failure%s)\n", g_fail ? "FAILED" : "PASSED", g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}
