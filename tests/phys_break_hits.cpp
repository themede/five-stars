// =============================================================================
//  phys_break_hits.cpp - what gives, what holds, and what it costs whoever hit.
//
//  Stage F10 of docs/physics/PLAN.md. A 1.35 t car, a fist, a boot, a stone and
//  a fall against the props built in code, compared with what the real things do.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_break_hits.cpp
//       src\phys\Break.cpp src\phys\BreakNet.cpp src\phys\Shatter.cpp src\phys\PropDef.cpp src\phys\PhysMaterial.cpp
//       src\phys\Collide.cpp src\phys\World.cpp src\phys\Rigid.cpp src\phys\Soft.cpp src\phys\Static.cpp src\phys\Jobs.cpp
// =============================================================================
#include "phys_break_kit.h"
using namespace pm;
using breakkit::World;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.6g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

// The car at a thing 3 m away, then it brakes. Speed lost by the time it is
// through, as a share.
static float drive(World& w, float speed, const Vec3& dir, const Vec3& to, float after = 0.45f);
// The same six times, a hand's breadth apart: which board splits is chance.
static void lose(const char* prop, float speed, const Vec3& dir) {
    float mean = 0.0f, most = 0.0f;
    for (int k = 0; k < 6; ++k) {
        World w;
        w.add(prop);
        const float l = drive(w, speed, dir, Vec3(0.08f * ((float)k - 2.5f), 0, 0));
        mean += l / 6.0f;
        most = std::max(most, l);
    }
    check(mean > 0.05f && mean < 0.20f, "speed lost, share, mean of six", mean);
    check(most < 0.20f, "                   the most of the six", most);
}
static float drive(World& w, float speed, const Vec3& dir, const Vec3& to, float after) {
    w.addCar(to - dir * 5.2f, dir, speed);
    const float coast = 0.012f * 9.81f * (3.15f / speed + after);
    w.watch = true;
    w.run(3.15f / speed + after);
    const float lost = (speed - coast - w.carSpeed()) / speed;
    w.car.brake = true;
    return lost;
}
static void settle(World& w, const char* what, float mass) {
    w.run(10.0f);
    check(w.awake(true) == 0, "all asleep ten seconds on, still awake", w.awake(true));
    check(w.under() < 0.02f, "nothing under the ground, m", w.under());
    check(w.gain < 5.0f, "no step adds energy, the most, J", w.gain);
    check(w.farthest() < 40.0f, "nothing flung off, the farthest at, m", w.farthest());
    check(std::fabs(w.mass() / mass - 1.0f) < 0.01f, "no wood lost, share of the weight", w.mass() / mass);
    w.tell(what);
}

static void testFence() {
    for (float side : { 1.0f, -1.0f }) {
        std::printf("[a bay of plank fence, 1.35 t at 30 km/h, %s]\n", side > 0 ? "from the boards" : "from the rails");
        World w;
        const uint32_t id = w.add("fence_bay");
        const float m = w.mass();
        drive(w, 8.33f, Vec3(0, 0, -side), Vec3());
        lose("fence_bay", 8.33f, Vec3(0, 0, -side));
        check(w.bw.broken(id), "it broke", w.bw.broken(id));
        check(w.bw.looseCount() >= 12, "loose boards, rails and splinters", w.bw.looseCount());
        settle(w, "fence", m);
    }
}

static void testBench() {
    std::printf("[a park bench]\n");
    World w;
    const uint32_t id = w.add("bench");
    const float m = w.mass();
    BreakBlow fist;
    fist.at = Vec3(0.2f, 0.45f, 0.0f);
    fist.dir = Vec3(0, -1, 0);
    fist.mass = 3.0f; fist.speed = 9.0f; fist.stiffness = 2.0e4f;
    const BreakAnswer a = w.bw.strike(fist);
    check(a.id == id && !a.broke && !w.bw.broken(id), "a punch lands and it stands", a.id == id);
    const float lost = drive(w, 8.33f, Vec3(0, 0, -1), Vec3(0.3f, 0, 0));
    check(w.bw.looseCount() >= 8, "a car at 30 km/h: slats and legs loose", w.bw.looseCount());
    check(lost > 0.01f && lost < 0.20f, "speed lost, share", lost);
    settle(w, "bench", m);
}

static void testBlock() {
    std::printf("[a concrete block, 2 t]\n");
    World w;
    const uint32_t id = w.add("concrete_block");
    w.run(1.0f);
    const float from = -2.05f;
    drive(w, 8.33f, Vec3(0, 0, -1), Vec3(), 0.05f);
    w.car.brake = false;
    w.run(2.0f);
    check(w.carSpeed() < 0.4f, "the car has stopped, m/s", w.carSpeed());
    check(w.body(w.car.body).x.z > from - 1.5f, "how far it got past the block's middle, m", -w.body(w.car.body).x.z);
    check(!w.bw.broken(id), "the block is whole", !w.bw.broken(id));
    w.tell("block");
}

static void testCrate() {
    std::printf("[a wooden crate let fall]\n");
    for (float h : { 0.5f, 5.0f }) {
        int broke = 0, pieces = 0, whole = 0;
        for (int k = 0; k < 8; ++k) {
            World w;
            const uint32_t id = w.add("crate", Vec3(0, h + 0.3f, 0), normalize(Quat::rotZ(0.35f * (float)k) * Quat::rotX(0.23f * (float)k)));
            w.run(4.0f);
            broke += w.bw.broken(id);
            pieces += w.bw.looseCount();
            whole += w.bw.looseCount() == 1;
        }
        std::printf("    from %.1f m: %d of 8 with a nail bent or worse, %.1f parts each\n", h, broke, pieces / 8.0f);
        // A nail may bend where it comes down on a corner; a board coming off
        // is for one landing in eight.
        if (h < 1.0f) check(whole >= 7 && broke <= 4, "from half a metre all of it stays together, of 8", whole);
        else check(whole == 0 && pieces >= 48, "from five it bursts, parts of 8 crates", pieces);
    }
}

static void testGlass() {
    std::printf("[panes: a stone of 0.2 kg at 12 m/s, and a fist]\n");
    struct { const char* name; bool breaks, stays; } kinds[] = { { "window", true, false }, { "window_tempered", true, false }, { "window_laminated", true, true } };
    for (const auto& k : kinds) {
        World w;
        const uint32_t id = w.add(k.name);
        const float m = w.mass();
        w.addBall(Vec3(0.12f, 1.52f, 0.5f), Vec3(0, 0, -12.0f), 0.025f, 0.2f);
        w.run(0.1f);
        std::printf("  %s\n", k.name);
        check(w.bw.broken(id), "the stone hurts it", w.bw.broken(id));
        const int loose = w.bw.looseCount();
        if (k.stays) check(loose == 0 && w.count("cracked") == 1, "cracked, and all of it still in the frame, loose", loose);
        else check(loose >= 5, "out of the frame", loose);
        settle(w, k.name, m);
    }
}

static void testTable() {
    std::printf("[a table: two legs kicked out]\n");
    World w;
    const uint32_t id = w.add("table");
    w.run(1.0f);
    auto top = [&]() {
        float y = 0.0f;
        w.bw.each([&](const BreakView& v) { if (v.piece == 0) y = (v.pos + rotate(v.rot, pieceMass(*v.whole).com)).y; });
        return y;
    };
    const float stood = top();
    check(!w.bw.broken(id), "stands by itself", !w.bw.broken(id));
    for (float z : { -0.325f, 0.325f }) {
        BreakBlow b;
        b.at = Vec3(-0.58f, 0.30f, z);
        b.dir = Vec3(1, 0, 0);
        b.mass = 12.0f; b.speed = 9.0f; b.stiffness = 6.0e4f;
        const BreakAnswer a = w.bw.strike(b);
        std::printf("    kick: broke %d, %.1f J, going on at %.2f m/s\n", a.broke, a.energy, a.speedLeft);
    }
    w.run(3.0f);
    check(top() < 0.75f * stood, "its top is down, from m", stood);
    check(top() < 0.75f * stood, "                     to m", top());
    w.tell("table");
}

int main() {
    testFence();
    testBench();
    testBlock();
    testCrate();
    testGlass();
    testTable();
    std::printf(g_fail ? "\n%d FAILED\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
