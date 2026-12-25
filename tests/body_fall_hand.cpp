// =============================================================================
//  body_fall_hand.cpp - Knockdown decides, the parts fall: the seam of
//  anim/FallBody.h, the way main.cpp and Crowd.cpp go through it.
//
//  Watched: no bone jumps when the parts take over and when the gait gets him
//  back, everybody lies and stands again, landings are told, a body told to stay
//  down stays, one that is dead goes to sleep. At 15 to 144 frames a second, for
//  three bodies, at the origin and a kilometre from it.
//
//  Build: node tools\phys\ctest.js body_fall_hand --wx --dir build_body_hand
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_fall_hand.cpp
//       src\body\BodyDirector.cpp src\body\ActiveBody.cpp src\body\BodyTypes.cpp
//       src\body\Balance.cpp src\body\Stumble.cpp src\body\GetUp.cpp src\body\BalancePose.cpp
//       src\body\FallKit.cpp src\body\FallReact.cpp src\body\FallRoll.cpp src\body\Tumble.cpp src\body\AirReact.cpp src\body\Dive.cpp
//       src\body\HitReact.cpp src\body\Collapse.cpp src\body\CarHit.cpp
//       src\anim\Knockdown.cpp src\anim\Vault.cpp src\anim\Skeleton.cpp src\anim\Locomotion.cpp
//       src\game\Character.cpp src\game\Physique.cpp src\game\CarContact.cpp
//       src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp src\render\MeshBuilder.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\body_fall_hand.exe
// =============================================================================
#include <cstring>
#include <memory>
#include "body_core_game.h"

namespace {

// How far any bone is from where its own speed was taking it, m.
struct Jump {
    Pose a, b;
    int n = 0;
    float of(const Pose& p) {
        float d = 0.0f;
        if (n >= 2)
            for (int i = 1; i < kHumanSkinBoneCount; ++i)
                d = std::max(d, length(p.worldPos[(size_t)i] - b.worldPos[(size_t)i] * 2.0f + a.worldPos[(size_t)i]));
        a = b; b = p; ++n;
        return d;
    }
};

// Knockdown with the parts of `f` behind it.
struct Solver {
    Knockdown kd;
    Solver(Folk& f, uint32_t seed) {
        kd.init(&f.rig, seed);
        kd.setBody(f.phys);
        kd.setFallBody(std::shared_ptr<FallBody>(&f.fall, [](FallBody*) {}));
    }
    ~Solver() { kd.setFallBody(nullptr); }
    void begin(const FallStart& why, Folk& f) {
        switch (why.kind) {
        case FallStart::Kind::Blow: kd.knock(f.ctrl, why.dv, why.height); break;
        case FallStart::Kind::Trip: kd.trip(f.ctrl, why.strength); break;
        case FallStart::Kind::Slip: kd.slip(f.ctrl, why.strength); break;
        case FallStart::Kind::Race: kd.hit(f.ctrl, Vec3(0, 0, 1.2f) * f.phys.mass, why.height); kd.holdDown(); break;
        }
    }
    void walk(Folk& f, float dt) {
        f.loco.update(f.ctrl.state(), dt, f.pose);
        kd.handOver(dt, f.ctrl, f.pose);
        kd.watch(dt, f.ctrl, f.pose);
    }
};

struct Seen {
    float in = 0, out = 0, gait = 0, downAt = -1, upAt = -1, landing = 0;
    int landings = 0;
    float face = 0;                     // where the chest looks as it lies, 1 at the sky
    bool sane = true, stayed = true;
    std::string trail;
};

// One frame in the order of main.cpp.
void frame(Stage& st, Folk& f, float dt) {
    const float limp[2] = { 0, 0 };
    st.phys.step(dt);
    f.fall.setPerson(f.health, 0.0f, limp, f.conscious, f.alive);
    f.ctrl.update(f.go, f.gait, dt);
    f.t += dt;
}

Seen fallOnce(const BodySize& size, float dt, bool far, int gait, const FallStart& why, uint32_t seed, float held) {
    Stage st;
    st.build();
    Folk f;
    f.init(&st.phys, nullptr, size, far ? Vec3(1000, 0, 1000) : Vec3(), 0.0f, seed);
    if (gait >= 0) { f.go = Vec3(0, 0, 1); f.gait = gait; }
    Seen r;
    Jump j;
    Solver k(f, seed);
    const auto walk = [&] { k.walk(f, dt); };
    while (f.t < 1.2f) {
        frame(st, f, dt);
        walk();
        const float d = j.of(f.pose);
        if (f.t > 0.8f) r.gait = std::max(r.gait, d);
    }
    frame(st, f, dt);
    k.begin(why, f);
    f.go = Vec3();
    k.kd.update(dt, f.ctrl, f.pose);
    if (!k.kd.carried()) { r.sane = false; return r; }
    r.in = j.of(f.pose);
    const float t0 = f.t;
    while (k.kd.active() && f.t < t0 + 14.0f) {
        frame(st, f, dt);
        if (f.t < t0 + held) k.kd.holdDown();
        const BodyMode m0 = f.fall.mode();
        k.kd.update(dt, f.ctrl, f.pose);
        const FallPhase p = k.kd.phase();
        if (f.fall.mode() != m0) f.trail += std::string(">") + bodyModeName(f.fall.mode()) + " " + std::to_string(f.t - t0).substr(0, 4);
        j.of(f.pose);
        if (p == FallPhase::Down && r.downAt < 0.0f) {
            r.downAt = f.t - t0;
            r.face = rotate(f.pose.worldRot[(size_t)f.rig.chest], Vec3(0, 0, 1)).y;
        }
        if (held > 0.0f && f.t > t0 + 3.0f && f.t < t0 + held && p != FallPhase::Down) r.stayed = false;
        if (k.kd.consumeLanded()) { ++r.landings; r.landing = std::max(r.landing, k.kd.landingSpeed()); }
        for (const Vec3& x : f.pose.worldPos) r.sane = r.sane && std::isfinite(x.x + x.y + x.z);
    }
    r.trail = f.trail;
    if (k.kd.active()) return r;
    r.upAt = f.t - t0;
    f.loco.reset(f.ctrl.state());
    for (float t = 0; t < 0.4f; t += dt) { frame(st, f, dt); walk(); r.out = std::max(r.out, j.of(f.pose)); }
    return r;
}

void testHand() {
    std::printf("[given, carried, given back]\n");
    struct Way { const char* name; FallStart::Kind kind; Vec3 dv; int gait; };
    const Way ways[6] = { { "shoved from behind", FallStart::Kind::Blow, Vec3(0, 0, 3.0f), -1 },
                          { "shoved in the chest", FallStart::Kind::Blow, Vec3(0, 0, -3.0f), -1 },
                          { "shoved from the side", FallStart::Kind::Blow, Vec3(3.0f, 0, 0), 0 },
                          { "tripped", FallStart::Kind::Trip, Vec3(), 1 },
                          { "slipped", FallStart::Kind::Slip, Vec3(), 1 },
                          { "a race that was lost", FallStart::Kind::Race, Vec3(), 0 } };
    const int rates[5] = { 15, 20, 30, 60, 144 };
    for (const Way& w : ways) {
        float in = 0, out = 0, down = 0, up = 0, quiet = 0;
        int runs = 0, lay = 0, stood = 0, told = 0, sane = 0, back = 0, belly = 0;
        for (int far = 0; far < 2; ++far)
            for (int rate : rates)
                for (const BodySize& size : kBodies) {
                    FallStart why;
                    why.kind = w.kind; why.dv = w.dv; why.height = 0.72f * size.height; why.strength = 0.8f;
                    const float dt = 1.0f / (float)rate;
                    const Seen r = fallOnce(size, dt, far != 0, w.gait, why, 5u + (uint32_t)runs, 0.0f);
                    ++runs;
                    // What a push does in one frame is a jump of dv * dt, and no fault.
                    in = std::max(in, r.in - length(w.dv) * dt * 1.6f - r.gait);
                    out = std::max(out, r.out - r.gait - 9.81f * dt * dt);
                    // Out of a run he may roll over the shoulder and be up: never Down.
                    lay += r.downAt >= 0 || (w.gait > 0 && r.upAt > 0) ? 1 : 0;
                    stood += r.upAt >= 0 ? 1 : 0;
                    told += r.landings > 0 ? 1 : 0;
                    if (r.downAt > 3.0f || r.landings == 0) std::printf("        %d fps, %.2f m, seed %d: down at %.2f, up at %.2f, %d landings: %s\n", rate, size.height, 5 + runs - 1, r.downAt, r.upAt, r.landings, r.trail.c_str());
                    sane += r.sane ? 1 : 0;
                    back += r.face > 0.3f ? 1 : 0;
                    belly += r.face < -0.3f ? 1 : 0;
                    down = std::max(down, r.downAt);
                    up = std::max(up, r.upAt);
                    quiet = std::max(quiet, r.landing);
                }
        std::printf("  -- %s\n", w.name);
        range(in * 100.0, -99, 3.0, "cm a bone jumps as the parts take him, worst");
        range(out * 100.0, -99, 6.0, "cm a bone jumps as the gait has him back, worst");
        if (w.kind == FallStart::Kind::Slip) { range(back, 0.75 * runs, runs, "of them on their backs"); range(belly, 0, 0.1 * runs, "of them on their bellies"); }
        range(lay, runs, runs, "of them on the ground (or rolled up onto the feet)");
        range(stood, runs, runs, "of them on their feet again");
        range(told, runs, runs, "of them with a landing told");
        range(sane, runs, runs, "of them made of numbers");
        range(down, 0.0, 3.0, "s until Down, the slowest");
        range(up, 0.0, 9.0, "s until he stands, the slowest");
        range(quiet, 0.5, 9.0, "m/s, the hardest landing told");
    }
}

void testHeld() {
    std::printf("[told to stay down]\n");
    int runs = 0, stayed = 0, stood = 0;
    for (int rate : { 20, 60 })
        for (const BodySize& size : kBodies)
            for (int k = 0; k < 4; ++k) {
                FallStart why;
                why.dv = Vec3(std::sin(1.57f * (float)k), 0, std::cos(1.57f * (float)k)) * 3.0f;
                why.height = 0.72f * size.height;
                const Seen r = fallOnce(size, 1.0f / (float)rate, false, 0, why, 31u + (uint32_t)runs, 7.0f);
                ++runs;
                stayed += r.stayed ? 1 : 0;
                stood += r.upAt >= 7.0f ? 1 : 0;
            }
    range(stayed, runs, runs, "of them Down the whole time");
    range(stood, runs, runs, "of them up when it is over");
}

void testDead() {
    std::printf("[dead]\n");
    int runs = 0, asleep = 0, awake = 0;
    float slowest = 0;
    for (const BodySize& size : kBodies)
        for (int k = 0; k < 4; ++k) {
            const float dt = 1.0f / 60.0f;
            Stage st; BodyCompany c;
            st.build();
            Folk f;
            f.init(&st.phys, &c, size, Vec3(), 0.0f, 3u + (uint32_t)k);
            while (f.t < 0.6f) { frame(st, f, dt); f.loco.update(f.ctrl.state(), dt, f.pose);  }
            f.alive = f.conscious = false; f.health = 0.0f;
            FallStart why;
            why.dv = Vec3(std::sin(1.57f * (float)k), 0, std::cos(1.57f * (float)k)) * 2.0f;
            why.height = 1.2f;
            frame(st, f, dt);
            f.fall.take(why, f.ctrl, f.pose);
            float since = -1.0f;
            while (f.t < 12.0f) {
                f.fall.carry(dt, f.ctrl, f.pose);
                if (!f.fall.parts()->asleep()) since = -1.0f; else if (since < 0.0f) since = f.t;
                frame(st, f, dt);
            }
            ++runs;
            asleep += since >= 0.0f ? 1 : 0;
            awake += c.awake;
            slowest = std::max(slowest, since);
        }
    range(asleep, runs, runs, "of them asleep within 11 s");
    range(slowest, 0, 9, "s, the last of them");
    range(awake, 0, 0, "bodies still counted awake");
}

} // namespace

int main() {
    testHand();
    testHeld();
    testDead();
    return g_fail ? (std::printf("\nFAILED (%d failures)\n", g_fail), 1) : (std::printf("\nall good\n"), 0);
}
