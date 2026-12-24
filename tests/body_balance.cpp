// =============================================================================
//  body_balance.cpp - rows 5, 6 and 7 of docs/body/PLAN.md, section 6, measured.
//
//    body_balance.exe [shove] [hold] [trip] [rise] [hurt] [-j threads] [-v]
//
//  shove   60 N s at 75 kg rocks, 180 drops; where a body goes down against
//          where Knockdown says it does
//  hold    a wall and a rail 0.6 m ahead: worth something, and the palm on them
//  trip    a 15 cm kerb at a walk, a jog and a run; a missed step; ice; a lying
//          body in the way
//  rise    up from any side and out of any heap a fall leaves
//  hurt    a bad leg, a bad arm, no strength, hit again on the way up
//
//  Three bodies, 30 / 60 / 144 frames a second, and some of it a kilometre from
//  the origin. What the eye has to judge is in body_balance_view.cpp.
//
//  Build: node tools\phys\ctest.js body_balance --wx --dir build_body_balance
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_balance.cpp
//       src\body\Balance.cpp src\body\Stumble.cpp src\body\GetUp.cpp src\body\BalancePose.cpp src\body\ActiveBody.cpp src\body\BodyTypes.cpp
//       src\anim\Knockdown.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp
//       src\game\Character.cpp src\game\Physique.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\body_balance.exe
// =============================================================================
#include <atomic>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include "body_balance_rig.h"

using namespace pm;

static int  g_fail = 0, g_ok = 0, g_threads = 6;
static bool g_verbose = false;

static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.4g\n", ok ? "ok  " : "FAIL", what, got);
    ok ? ++g_ok : ++g_fail;
}
static void say(const char* f, ...) {
    if (!g_verbose) return;
    char b[400];
    va_list a;
    va_start(a, f);
    std::vsnprintf(b, sizeof b, f, a);
    va_end(a);
    std::fputs(b, stdout);                                       // one call: lines of two threads do not mix
}

// n jobs on a few threads; each has a stage of its own, so they share nothing.
static void each(int n, const std::function<void(int)>& f) {
    std::atomic<int> next{ 0 };
    std::vector<std::thread> pool;
    for (int t = 0; t < std::min(g_threads, n); ++t)
        pool.emplace_back([&]() { for (int i = next++; i < n; i = next++) f(i); });
    for (std::thread& t : pool) t.join();
}

static const float kFps[3] = { 60.0f, 30.0f, 144.0f };
static const Vec3  kFar(1000.0f, 0.0f, 1000.0f);
static const HumanRig& meshRig() { static const HumanRig r = []() { HumanRig m; m.build(); return m; }(); return r; }

struct Rand {
    uint32_t s;
    explicit Rand(uint32_t seed) : s(seed * 2654435761u + 77u) {}
    float operator()() { s = s * 1664525u + 1013904223u; return (float)((s >> 8) & 0xFFFFFF) / 16777216.0f; }
    float operator()(float a, float b) { return a + (b - a) * (*this)(); }
};

// ---------------------------------------------------------------------------
//  Watching one person: jumps, feet that slide, things in the ground.
// ---------------------------------------------------------------------------
static float stageHeight(void* user, float x, float z) {
    BodySense s;
    s.world = (const StaticWorld*)user;
    return floorUnder(s, Vec3(x, s.world->groundAt(x, z), z), 0.45f);
}

struct Watch {
    float age = 0;
    std::vector<Vec3> p1, p2;
    std::vector<Mat4> bones;
    float jump = 0;                  // m, worst of a bone past its own speed, near a hand-over
    int   jumpBone = -1;
    float slide = 0;                 // m a planted foot of the mesh drifted
    float slideT = 0;                // s after it began to be watched
    int   slideFoot = 0;
    float dv = 0;                    // m/s in one frame, the centre of mass, while it rises
    float deep = 0;                  // m a part went into the ground
    int   deepPart = 0;
    float kerb = 0;                  // m a shoe went into the kerb
    Vec3  anchor[2][2];              // foot, heel and ball
    float since[2][2] = {};          // s it has lain on the floor
    BodyMode before = BodyMode::Animated;
    int   near = 0;                  // frames left to look at after a hand-over
    Vec3  comV;
    bool  haveV = false;

    // `planted`: a foot that the plan has standing still.
    void frame(const Person& p, float dt, const bool planted[2], const Vec3* kerbAt) {
        const Skeleton& sk = p.rig.skel;
        age += dt;
        if (p.mode != before && p.mode == BodyMode::Animated) near = 3;
        if (p1.size() == p.pose.worldPos.size() && p2.size() == p1.size() && near > 0) {
            for (int b = 0; b < sk.count(); ++b) {
                if (!sk.bones[(size_t)b].isDeform()) continue;
                const float d = length(p.pose.worldPos[(size_t)b] - p1[(size_t)b] * 2.0f + p2[(size_t)b]);
                if (d > jump) { jump = d; jumpBone = b; }
            }
            --near;
        }
        p2 = p1;
        p1 = p.pose.worldPos;
        // A foot is what the skin shows: the mesh's vertex, not the bone.
        p.pose.skinningMatrices(meshRig().skel, p.rig.scale, bones);
        // It arrives on the heel and leaves off the ball, and an ankle rolling
        // over either is not sliding: what may not move is the end that lies
        // on the floor.
        for (int f = 0; f < 2; ++f)
            for (int e = 0; e < 2; ++e) {
                const Vec3 b = meshRig().skel.bindWorldPos[(size_t)meshRig().foot[f]];
                const Vec3 at = transformPoint(bones[(size_t)meshRig().foot[f]], Vec3(b.x, 0.0f, b.z + (e ? 0.13f : -0.05f)));
                if (!planted[f] || at.y - stageHeight((void*)&p.st->world, at.x, at.z) > 0.015f) { since[f][e] = 0; continue; }
                since[f][e] += dt;
                if (since[f][e] < 0.05f) anchor[f][e] = at;      // it settles as it takes the weight
                else if (lengthXZ(at - anchor[f][e]) > slide) { slide = lengthXZ(at - anchor[f][e]); slideT = age; slideFoot = f; }
            }
        if (p.mode != BodyMode::Animated) {
            RigidSet& rs = p.st->phys.rigids();
            for (int i = 0; i < kPartCount; ++i) {
                const RigidBody& b = rs.body(p.body.rigidOf((Part)i));
                for (int c = 0; c < 8; ++c) {
                    const Vec3 w = b.toWorld(Vec3(c & 1 ? b.half.x : -b.half.x, c & 2 ? b.half.y : -b.half.y, c & 4 ? b.half.z : -b.half.z));
                    const bool foot = i == (int)Part::FootL || i == (int)Part::FootR;
                    if (foot && p.st->world.groundAt(w.x, w.z) - w.y > deep) { deep = p.st->world.groundAt(w.x, w.z) - w.y; deepPart = i; }
                    if (foot && kerbAt && age > 0.05f) {                        // how far inside the kerb's box, the nearest way out
                        const float in = std::min(w.z - (kerbAt->z + BodyStage::kKerbZ), kerbAt->y + BodyStage::kKerbH - w.y);
                        kerb = std::max(kerb, in);
                    }
                }
            }
            if (p.run == &p.getup && haveV && before == p.mode) dv = std::max(dv, length(p.sense.comVel - comV));
            comV = p.sense.comVel;
            haveV = true;
        } else haveV = false;
        before = p.mode;
    }
};
static float jumpLimit(float fps) { return fps < 40.0f ? 0.030f : 0.010f; }     // a bone's own acceleration grows with the frame

static const StepRace& raceOf(const Person& p) {
    return p.stood == &p.stumble.core().stand() ? p.stumble.core() : p.balance.core();
}
static void plantedFeet(const Person& p, bool out[2]) {
    for (int f = 0; f < 2; ++f) {
        out[f] = false;
        if (p.run == &p.getup) {
            if (p.mode != BodyMode::Rise) continue;
            const BodyPoser& b = p.getup.poser();
            out[f] = b.progress(2 + f) >= 1.0f && b.goingTo(2 + f).kind == BodyPoser::Hold::World && b.goingTo(2 + f).carry > 0.9f;
        } else if (p.run) {
            const StepRace& r = raceOf(p);
            out[f] = r.footCarries(f) && !r.footHeld(f) && p.sense.at(sided(Part::FootL, f)).touching;
        }
    }
}

// ---------------------------------------------------------------------------
//  5. A shove
// ---------------------------------------------------------------------------
struct Shove {
    BodySize size;
    float fps = 60, angle = 0, J = 0;
    uint32_t seed = 1;
    int   place = 0;                 // 0 open floor, 1 wall, 2 rail
    Vec3  origin;
    // out
    bool  fell = false, up = false, held = false;
    float t = 0, push = 0, palmOff = 0, palmTime = 0, load = 0;
    int   steps = 0;
    Watch w;
};

// How far the palm is off what it holds, m; less than nothing = inside.
static float palmGap(const Person& p, int side, int place) {
    const RigidBody& b = p.st->phys.rigids().body(p.body.rigidOf(sided(Part::HandL, side)));
    const Vec3 o = p.st->origin;
    if (place == 1) {
        float far = -1.0e9f;
        for (int c = 0; c < 8; ++c)
            far = std::max(far, b.toWorld(Vec3(c & 1 ? b.half.x : -b.half.x, c & 2 ? b.half.y : -b.half.y, c & 4 ? b.half.z : -b.half.z)).z);
        return o.z + BodyStage::kWallZ - far;
    }
    // The rail runs along X: the hand's box against that line.
    float best = 1.0e9f;
    for (int i = -20; i <= 20; ++i) {
        const Vec3 q(b.x.x + 0.01f * (float)i, o.y + BodyStage::kRailY, o.z + BodyStage::kRailZ);
        const Vec3 l = rotate(conjugate(b.q), q - b.x);
        const Vec3 d(std::max(std::fabs(l.x) - b.half.x, 0.0f), std::max(std::fabs(l.y) - b.half.y, 0.0f), std::max(std::fabs(l.z) - b.half.z, 0.0f));
        best = std::min(best, length(d));
    }
    return best - BodyStage::kRailR;
}

static void run(Shove& r) {
    BodyStage st;
    st.build(r.origin);
    Person p;
    const Spot spot = r.place == 1 ? st.wall : r.place == 2 ? st.rail : st.flat;
    p.init(st, r.size, spot, r.seed);
    const float dt = 1.0f / r.fps;
    p.walk(0.4f + 0.05f * (float)(r.seed % 5), dt, Vec3(), 0);
    p.shove(Vec3(std::sin(r.angle), 0, std::cos(r.angle)) * r.J, 0.72f);
    for (float t = 0; t < 4.5f; t += dt) {
        bool planted[2];
        p.frame(dt);
        plantedFeet(p, planted);
        r.w.frame(p, dt, planted, nullptr);
        const StepRace& c = p.balance.core();
        r.steps = c.steps();
        if (p.mode == BodyMode::Balance) {
            r.push = std::max(r.push, c.handPush());
            for (int s = 0; s < 2; ++s) {
                if (!c.handOn(s) || !p.sense.at(sided(Part::HandL, s)).touching) continue;
                r.held = true;
                r.palmTime += dt;
                r.load += p.sense.at(sided(Part::HandL, s)).hit;
                const float g = palmGap(p, s, r.place);
                if (std::fabs(g) > std::fabs(r.palmOff)) r.palmOff = g;
            }
        }
        if (p.mode == BodyMode::Fall || p.mode == BodyMode::Limp) { r.fell = true; r.t = t; break; }
        if (p.mode == BodyMode::Animated) { if (!r.up) { r.up = true; r.t = t; } if (t > r.t + 0.35f) break; }
    }
}

// Where Knockdown puts this body down, N s at the same height.
static bool knockdownFalls(const BodySize& size, float J) {
    const Physique phys = physiqueOf(size);
    HumanRig rig;
    rig.build(phys.height);
    Character c;
    c.init(Vec3(), 0.0f);
    c.applyPhysique(phys);
    Knockdown kd;
    kd.init(&rig, 5u);
    kd.setBody(phys);
    Pose pose;
    pose.init(rig.skel);
    kd.hit(c, Vec3(0, 0, J), 0.72f * phys.height);
    for (float t = 0; t < 8.0f && kd.active(); t += 1.0f / 200.0f) {
        c.update(Vec3(), 0, 1.0f / 200.0f);
        kd.update(1.0f / 200.0f, c, pose);
        if (kd.phase() == FallPhase::Falling || kd.grounded()) return true;
    }
    return false;
}
static float threshold(float lo, float hi, int rounds, const std::function<bool(float)>& falls) {
    for (int i = 0; i < rounds; ++i) {
        const float m = 0.5f * (lo + hi);
        (falls(m) ? hi : lo) = m;
    }
    return 0.5f * (lo + hi);
}

static void testShove() {
    std::printf("[5. a shove in the chest]\n");
    std::vector<Shove> all;
    for (const BodySize& b : kBodies)
        for (int f = 0; f < 3; ++f)
            for (int d = 0; d < 8; ++d)
                for (float J : { 60.0f, 110.0f, 180.0f })
                    for (uint32_t s = 0; s < (f == 0 ? 3u : 1u); ++s) {
                        Shove r;
                        r.size = b; r.fps = kFps[f]; r.angle = (float)d * PI / 4.0f; r.J = J * b.m / 75.0f; r.seed = 3 + 11 * s + (uint32_t)d;
                        if (f == 0 && s == 2) r.origin = kFar;
                        all.push_back(r);
                    }
    each((int)all.size(), [&](int i) { run(all[(size_t)i]); });
    int n[3] = {}, fell[3] = {}, stuck = 0, steps60 = 0, steps110 = 0;
    float slow = 0, jump = 0, slide = 0, deep = 0, jumpOver = 0;
    for (const Shove& r : all) {
        const float per75 = r.J * 75.0f / r.size.m;
        const int k = per75 < 80 ? 0 : (per75 < 150 ? 1 : 2);
        ++n[k];
        fell[k] += r.fell;
        stuck += !r.fell && !r.up;
        if (k == 0) steps60 = std::max(steps60, r.steps);
        if (k == 1 && !r.fell) steps110 = std::max(steps110, r.steps);
        if (r.up) slow = std::max(slow, r.t);
        if (r.up) { jumpOver = std::max(jumpOver, r.w.jump / jumpLimit(r.fps)); jump = std::max(jump, r.w.jump); }
        if (!r.fell) slide = std::max(slide, r.w.slide);         // somebody going down does scrape
        deep = std::max(deep, r.w.deep);
        if ((k == 0 && r.fell) || (k == 2 && !r.fell) || (!r.fell && r.w.slide > 0.05f) || (r.up && r.w.jump > jumpLimit(r.fps)) || (!r.fell && !r.up))
            say("    %.2f m %3.0f fps %4.0f deg %3.0f N s seed %u%s: %s at %.2f, %d steps, slide %.3f @%.2f jump %.3f (%s)\n", r.size.h, r.fps, r.angle / DEG2RAD, per75, r.seed,
                r.origin.x > 0 ? " far" : "", r.fell ? "fell" : (r.up ? "up" : "never settled"), r.t, r.steps, r.w.slide, r.w.slideT, r.w.jump,
                r.w.jumpBone >= 0 ? meshRig().skel.bones[(size_t)r.w.jumpBone].name.c_str() : "-");
    }
    std::printf("      %d runs: 3 bodies, 8 ways, 30/60/144 fps, a third of the 60s at 1 km\n", (int)all.size());
    check(fell[0] == 0, "60 N s at 75 kg: nobody falls, of all runs fell", fell[0]);
    check(fell[2] == n[2], "180 N s: everybody falls, of all runs stayed up", n[2] - fell[2]);
    check(steps60 <= 2, "60 N s costs at most two steps", steps60);
    check(steps110 >= 2 && steps110 <= 5, "110 N s costs a few", steps110);
    check(stuck == 0, "nobody is still at it after 4.5 s", stuck);
    check(slow < 3.0f, "the longest took to stand like the gait again, s", slow);
    check(jumpOver <= 1.0f, "no bone jumps at the hand-over (1 cm; 3 cm at 30 fps), m", jump);
    check(slide < 0.05f, "a foot that carries stays where it is on the mesh, m", slide);
    check(deep < 0.02f, "no shoe goes into the ground, m", deep);

    std::printf("[5. where a body goes down, against Knockdown]\n");
    struct Th { BodySize b; float fps, angle; float real = 0, says = 0; };
    std::vector<Th> th;
    for (const BodySize& b : kBodies) {
        for (int d = 0; d < 4; ++d) th.push_back({ b, 60.0f, (float)d * HALF_PI });
        th.push_back({ b, 30.0f, 0.0f });
        th.push_back({ b, 144.0f, 0.0f });
    }
    each((int)th.size(), [&](int i) {
        Th& q = th[(size_t)i];
        const float k = q.b.m / 75.0f;
        q.says = threshold(40 * k, 260 * k, 12, [&](float J) { return knockdownFalls(q.b, J); });
        q.real = threshold(q.says * 0.5f, q.says * 1.5f, 7, [&](float J) {
            Shove r;
            r.size = q.b; r.fps = q.fps; r.angle = q.angle; r.J = J; r.seed = 7;
            run(r);
            return r.fell;
        });
    });
    float worst = 0;
    for (const Th& q : th) {
        say("    %.2f m %3.0f fps %4.0f deg: %.0f N s against %.0f\n", q.b.h, q.fps, q.angle / DEG2RAD, q.real, q.says);
        worst = std::max(worst, std::fabs(q.real / q.says - 1.0f));
    }
    std::printf("      1.55 m %.0f N s (Knockdown %.0f), 1.79 m %.0f (%.0f), 1.96 m %.0f (%.0f)\n",
                th[0].real, th[0].says, th[6].real, th[6].says, th[12].real, th[12].says);
    check(worst <= 0.15f, "the blow that drops it is Knockdown's within 15%, off by", worst);
}

// ---------------------------------------------------------------------------
//  5. Something to hold
// ---------------------------------------------------------------------------
static void testHold() {
    std::printf("[5. a wall and a rail 0.6 m ahead]\n");
    struct Th { BodySize b; int place; float fps; float open = 0, with = 0; };
    std::vector<Th> th;
    for (const BodySize& b : kBodies)
        for (int pl = 1; pl <= 2; ++pl)
            for (float f : kFps) th.push_back({ b, pl, f });
    each((int)th.size(), [&](int i) {
        Th& q = th[(size_t)i];
        const float says = threshold(40 * q.b.m / 75.0f, 260 * q.b.m / 75.0f, 12, [&](float J) { return knockdownFalls(q.b, J); });
        const auto falls = [&](int place) {
            return [&, place](float J) {
                Shove r;
                r.size = q.b; r.fps = q.fps; r.J = J; r.seed = 7; r.place = place;
                run(r);
                return r.fell;
            };
        };
        q.open = threshold(says * 0.5f, says * 1.5f, 7, falls(0));
        q.with = threshold(says * 0.5f, says * 3.5f, 8, falls(q.place));
    });
    float least[3] = { 9, 9, 9 };
    for (const Th& q : th) {
        say("    %.2f m %s %3.0f fps: %.0f N s, open %.0f\n", q.b.h, q.place == 1 ? "wall" : "rail", q.fps, q.with, q.open);
        least[q.place] = std::min(least[q.place], q.with / q.open);
    }
    check(least[1] > 1.05f, "a wall raises what it takes, least of 9, times", least[1]);
    check(least[2] > 1.05f, "a rail raises what it takes, least of 9, times", least[2]);

    std::vector<Shove> all;
    for (const BodySize& b : kBodies)
        for (int pl = 1; pl <= 2; ++pl)
            for (float f : kFps)
                for (uint32_t s = 0; s < 4; ++s) {
                    Shove r;
                    r.size = b; r.fps = f; r.place = pl; r.seed = 5 + s; r.J = (125.0f + 10.0f * (float)s) * b.m / 75.0f;
                    r.angle = ((float)s - 1.5f) * 0.14f;
                    if (s == 3) r.origin = kFar;
                    all.push_back(r);
                }
    each((int)all.size(), [&](int i) { run(all[(size_t)i]); });
    for (int pl = 1; pl <= 2; ++pl) {
        int n = 0, held = 0, fell = 0;
        float off = 0, time = 9, load = 1.0e9f;
        for (const Shove& r : all) {
            if (r.place != pl) continue;
            ++n;
            held += r.held;
            fell += r.fell;
            off = std::max(off, std::fabs(r.palmOff));
            if (r.held) { time = std::min(time, r.palmTime); load = std::min(load, r.load); }
            if (!r.held || std::fabs(r.palmOff) > 0.02f || r.fell)
                say("    %.2f m %s %3.0f fps seed %u: %s, palm off %.3f for %.2f s, load %.1f N s, %s\n", r.size.h, pl == 1 ? "wall" : "rail", r.fps, r.seed,
                    r.held ? "held" : "no hand", r.palmOff, r.palmTime, r.load, r.fell ? "fell" : "up");
        }
        const char* what = pl == 1 ? "wall" : "rail";
        char b[90];
        std::snprintf(b, sizeof b, "%s: a hand gets there, of %d runs did not", what, n);
        check(held == n, b, n - held);
        std::snprintf(b, sizeof b, "%s: stays up at 125..155 N s, fell", what);
        check(fell <= n / 12, b, fell);
        std::snprintf(b, sizeof b, "%s: the hand lies on it within 2 cm, worst m", what);
        check(off <= 0.02f, b, off);
        std::snprintf(b, sizeof b, "%s: and carries: least N s through the palms", what);
        check(load > 2.0f, b, load);
    }
}

// ---------------------------------------------------------------------------
//  6. Tripping
// ---------------------------------------------------------------------------
enum class Way { Kerb, Down, Ice, Body, Snag };      // Snag: the gait saw the kerb and says itself that it caught a toe
struct Trip {
    BodySize size;
    Way   way = Way::Kerb;
    float fps = 60;
    int   gait = 0;
    uint32_t seed = 1;
    Vec3  origin;
    Part  caught = Part::FootL;
    bool  met = false, through = false, clear = false, fell = false, up = false, hands = false;
    int   steps = 0;
    float t = 0, speed = 0, tilt = 0;
    Watch w;
};


static void run(Trip& r, float off) {
    BodyStage st;
    st.build(r.origin);
    Person p;
    const float dt = 1.0f / r.fps;
    Spot spot = st.flat;
    if (r.way == Way::Kerb || r.way == Way::Snag) spot = Spot{ st.kerb.at + Vec3(0, 0, (r.gait == 0 ? -1.0f : -4.5f) - off), 0.0f };
    if (r.way == Way::Down) spot = Spot{ st.kerb.at + Vec3(0, BodyStage::kKerbH, 3.0f + off), PI };
    p.init(st, r.size, spot, r.seed);
    if (r.way == Way::Snag) p.loco.setHeightQuery(&stageHeight, &st.world);
    p.walk(0.3f, dt, Vec3(), 0);
    const Vec3 fwd = yawForward(spot.yaw);
    BodyEvent e;
    Vec3 toeWas[2];
    bool have = false, over = false;
    SnagWatch watch;
    GrabBox low;                                                 // somebody lying there
    low.c = spot.at + Vec3(0, 0.11f, 4.0f + off);
    low.h = Vec3(0.9f, 0.11f, 0.17f);
    bool was[2] = { true, true };
    for (float a = 0; a < 8.0f && !r.met; a += dt) {
        p.gait(dt, fwd, r.gait);
        if (r.way == Way::Snag) {
            Locomotion::Snag sn;
            while (p.loco.consumeSnag(sn)) watch.arm(sn.side, sn.pos, sn.rise);
            BodySense s = senseFromPose(p.rig, p.phys, p.pose, p.prev, dt, p.ctrl.state().pos.y);
            s.world = &st.world;
            r.met = watch.update(p.rig, s, dt, e);
            continue;
        }
        BodySense s = senseFromPose(p.rig, p.phys, p.pose, p.prev, dt, p.ctrl.state().pos.y);
        s.world = &st.world;
        if (r.way == Way::Kerb || r.way == Way::Body) {          // a foot that clears it is no trip: another run-up
            const float z = r.way == Way::Kerb ? st.kerb.at.z + BodyStage::kKerbZ : low.c.z - low.h.z;
            const float top = r.way == Way::Kerb ? st.kerb.at.y + BodyStage::kKerbH : low.c.y + low.h.y;
            for (int f = 0; f < 2; ++f) {
                const PartSense& q = s.at(sided(Part::FootL, f));
                const Vec3 toe = q.pos + rotate(q.rot, Vec3(0, -0.0575f, 0.125f) * p.rig.scale);
                if (have && toeWas[f].z < z && toe.z >= z) { over = true; r.through = lerpf(toeWas[f].y, toe.y, (z - toeWas[f].z) / (toe.z - toeWas[f].z)) < top - 0.014f * p.rig.scale; }
                toeWas[f] = toe;
            }
            have = true;
        }
        if (r.way != Way::Ice) { r.met = findTrip(p.rig, s, dt, e, r.way == Way::Body ? &low : nullptr, r.way == Way::Body ? 1 : 0); if (!r.met && over) { r.clear = true; return; } continue; }
        for (int f = 0; f < 2 && !r.met; ++f) {
            const PartSense& q = s.at(sided(Part::FootL, f));
            const bool down = std::fabs(q.vel.y) < 0.12f && lengthXZ(q.vel) < 0.4f && q.pos.y - s.groundY < 0.09f * p.rig.scale;
            if (down && !was[f] && a > 1.5f + off) {
                e = BodyEvent();
                e.kind = BodyEventKind::Slip;
                e.part = sided(Part::FootL, f);
                e.point = q.pos;
                e.strength = r.gait == 0 ? 0.5f : 1.0f;
                r.met = true;
            }
            was[f] = down;
        }
    }
    if (!r.met) return;
    r.speed = p.ctrl.state().speed;
    r.caught = e.part;
    p.trip(e);
    const Vec3 kerbAt = st.kerb.at;
    for (float t = 0; t < 4.5f; t += dt) {
        p.frame(dt);
        bool planted[2];
        plantedFeet(p, planted);
        r.w.frame(p, dt, planted, r.way == Way::Kerb ? &kerbAt : nullptr);
        r.steps = p.stumble.core().steps();
        const float ahead = std::max(dot(p.sense.at(Part::HandL).pos - p.sense.at(Part::Chest).pos, fwd),
                                     dot(p.sense.at(Part::HandR).pos - p.sense.at(Part::Chest).pos, fwd));
        if (p.mode == BodyMode::Balance && ahead > 0.20f * p.rig.scale) r.hands = true;
        if (p.mode == BodyMode::Balance) r.tilt = dot(p.sense.up, fwd);
        if (p.mode == BodyMode::Fall || p.mode == BodyMode::Limp) { r.fell = true; r.t = t; break; }
        if (p.mode == BodyMode::Animated) { if (!r.up) { r.up = true; r.t = t; } if (t > r.t + 0.35f) break; }
    }
}

static void run(Trip& r) {
    Rand rnd(r.seed);
    for (int go = 0; go < 14 && !r.met && !r.through; ++go) run(r, rnd(0.0f, 0.9f));
}

static Part e_part(const Trip& r) { return r.caught; }

static void testTrip() {
    std::printf("[6. a toe on a 15 cm kerb, a missed step, ice, a lying body]\n");
    std::vector<Trip> all;
    for (const BodySize& b : kBodies)
        for (int f = 0; f < 3; ++f)
            for (uint32_t s = 0; s < (f == 0 ? 6u : 3u); ++s) {
                const auto add = [&](Way w, int gait) {
                    Trip r;
                    r.size = b; r.fps = kFps[f]; r.seed = 1 + s; r.way = w; r.gait = gait;
                    if (f == 0 && s == 5) r.origin = kFar;
                    all.push_back(r);
                };
                for (int g = 0; g < 3; ++g) add(Way::Kerb, g);
                add(Way::Down, 0);
                add(Way::Ice, 0);
                add(Way::Ice, 1);
                add(Way::Body, 0);
                add(Way::Snag, 1);
                add(Way::Snag, 2);
            }
    each((int)all.size(), [&](int i) { run(all[(size_t)i]); });
    struct Sum { int n = 0, met = 0, fell = 0, up = 0, hands = 0, lo = 99, hi = 0; float slow = 0, slide = 0, kerb = 0, jumpOver = 0, back = 1; } sum[9];
    const auto kind = [](const Trip& r) { return r.way == Way::Kerb ? r.gait : r.way == Way::Down ? 3 : r.way == Way::Ice ? 4 + r.gait : r.way == Way::Body ? 6 : 6 + r.gait; };
    const char* name[9] = { "kerb at a walk", "kerb at a jog", "kerb at a run", "a step down missed", "ice at a walk", "ice at a jog", "a lying body", "snag at a jog", "snag at a run" };
    int through = 0, cleared = 0;
    for (const Trip& r : all) {
        Sum& s = sum[kind(r)];
        ++s.n;
        s.met += r.met;
        through += r.through && !r.met;
        if (!r.met) { cleared += r.clear && !r.through; say("    %s %.2f m %3.0f fps seed %u: %s\n", name[kind(r)], r.size.h, r.fps, r.seed, r.through ? "went THROUGH" : r.clear ? "cleared it every time" : "never met"); continue; }
        s.fell += r.fell;
        s.up += r.up;
        s.hands += r.hands;
        if (r.up) { s.lo = std::min(s.lo, r.steps); s.hi = std::max(s.hi, r.steps); s.slow = std::max(s.slow, r.t); s.jumpOver = std::max(s.jumpOver, r.w.jump / jumpLimit(r.fps)); }
        if (!r.fell) s.slide = std::max(s.slide, r.w.slide);
        s.kerb = std::max(s.kerb, r.w.kerb);
        if (r.fell) s.back = std::min(s.back, r.tilt);
        say("    %-18s %.2f m %3.0f fps seed %u at %.1f m/s: %s %.2f s, %d steps, slide %.3f, in kerb %.3f, jump %.3f%s\n", name[kind(r)], r.size.h, r.fps, r.seed,
            r.speed, r.fell ? "fell" : (r.up ? "up" : "stuck"), r.t, r.steps, r.w.slide, r.w.kerb, r.w.jump, r.hands ? ", hands out" : ""); say("        slid at %.2f, foot %d (caught %s)\n", r.w.slideT, r.w.slideFoot, partName(e_part(r)));
    }
    for (int k = 0; k < 9; ++k)
        std::printf("      %-18s %2d runs: fell %2d, up %2d in %d-%d steps, longest %.2f s\n", name[k], sum[k].n, sum[k].fell, sum[k].up, sum[k].lo == 99 ? 0 : sum[k].lo, sum[k].hi, sum[k].slow);
    int missed = 0, stuck = 0;
    float slide = 0, kerb = 0, jump = 0;
    for (const Sum& s : sum) { missed += s.n - s.met; stuck += s.met - s.fell - s.up; slide = std::max(slide, s.slide); kerb = std::max(kerb, s.kerb); jump = std::max(jump, s.jumpOver); }
    check(through == 0, "every toe that meets an edge is noticed, went through", through);
    std::printf("      %d people cleared it in 14 run-ups each: no foot met it, no trip\n", cleared);
    check(missed == cleared + through, "every other run-up ends in a trip, did not", missed - cleared - through);
    check(sum[2].met >= 8 && sum[8].met == sum[8].n, "a run gives trips to judge by", sum[2].met + sum[8].met);
    check(sum[0].fell == 0 && sum[0].lo >= 1, "kerb at a walk: a step and it stays up, fell", sum[0].fell);
    check(sum[0].hi <= 3, "... no more than three steps", sum[0].hi);
    const int ran = sum[2].met + sum[8].met;
    check(sum[2].fell + sum[8].fell == ran, "kerb at a run: it falls, stayed up", ran - sum[2].fell - sum[8].fell);
    check(sum[2].hands + sum[8].hands == ran, "... with the hands out in front, without", ran - sum[2].hands - sum[8].hands);
    check(sum[3].fell == 0, "a step down missed at a walk: stays up, fell", sum[3].fell);
    check(sum[4].fell == 0, "ice at a walk: stays up, fell", sum[4].fell);
    check(sum[5].fell > 0 && sum[5].back < 0.0f, "ice at a jog puts people down, backwards, lean", sum[5].back);
    check(sum[6].fell == 0, "a lying body at a walk: stays up, fell", sum[6].fell);
    check(stuck == 0, "nobody is still at it after 4.5 s", stuck);
    check(kerb < 0.02f, "a shoe does not go through the edge, m", kerb);
    check(slide < 0.05f, "a foot that carries stays where it is on the mesh, m", slide);
    check(jump <= 1.0f, "no jump at the hand-over, share of what is allowed", jump);
}

// ---------------------------------------------------------------------------
//  7. Getting up
// ---------------------------------------------------------------------------
struct Rise {
    BodySize size;
    float fps = 60;
    uint32_t seed = 1;
    float pitch = 90, roll = 0;
    bool  heap = false;              // out of a real fall instead of laid out
    float health = 100, strain = 0, limp = 0, arm = 0;
    float hitAt = 0, hitJ = 0;       // s after it starts to rise; N s at 75 kg
    Vec3  origin;
    // out
    bool  up = false, fell = false;
    int   lying = 0, lead = 0, fails = 0;
    float feet = 0, t = 0, far = 0, afterHit = -1;
    float legShare = 0, armShare = 0, legPeak = 0;
    Watch w;
};

static void run(Rise& r) {
    BodyStage st;
    st.build(r.origin);
    Person p;
    Rand rnd(r.seed);
    p.init(st, r.size, Spot{ st.flat.at + Vec3(-6, 0, -6), rnd(-PI, PI) }, r.seed);
    const float dt = 1.0f / r.fps, M = r.size.m / 75.0f;
    p.health = r.health; p.strain = r.strain;
    const int bad = (int)(r.seed & 1u);
    p.limp[bad] = r.limp;
    p.getup.setWeakArm(bad == 0 ? r.arm : 0.0f, bad == 1 ? r.arm : 0.0f);
    p.walk(0.3f, dt, Vec3(), 0);
    if (r.heap) {
        const float a = rnd(-PI, PI);
        p.take();
        p.run = nullptr;
        p.mode = BodyMode::Limp;
        const Part at[3] = { Part::Chest, Part::Pelvis, Part::Head };
        const Part q = at[(int)rnd(0.0f, 2.99f)];
        const Vec3 off(rnd(-0.1f, 0.1f), 0, rnd(-0.1f, 0.1f));
        p.body.impulse(q, Vec3(std::sin(a), rnd(-0.1f, 0.3f), std::cos(a)) * (rnd(140.0f, 320.0f) * M), p.sense.at(q).pos + off);
        for (float t = 0; t < 2.6f; t += dt) p.frame(dt);
    } else {
        p.lay(r.pitch + rnd(-8.0f, 8.0f), r.roll + rnd(-15.0f, 15.0f), 1.2f, dt);
    }
    const Vec3 lay = p.sense.at(Part::Pelvis).pos;
    p.rise(2.0f);
    r.w.before = p.mode;
    float all = 0, onLeg = 0, onArm = 0, armAll = 0;
    bool  hit = false;
    float hitT = 0;
    for (float t = 0; t < 14.0f; t += dt) {
        if (r.hitAt > 0 && !hit && p.mode == BodyMode::Rise && p.getup.riseTime() >= r.hitAt) {
            hit = true;
            hitT = t;
            const float a = rnd(-PI, PI);
            p.hitAgain(Vec3(std::sin(a), 0, std::cos(a)) * (r.hitJ * M));
        }
        p.frame(dt);
        bool planted[2];
        plantedFeet(p, planted);
        r.w.frame(p, dt, planted, nullptr);
        if (p.mode == BodyMode::Rise) {
            r.lying = (int)p.getup.lying();
            r.lead = p.getup.lead();
            float sum = 0;
            for (int i = 0; i < kPartCount; ++i) sum += p.sense.part[i].hit;
            const float leg = p.sense.at(sided(Part::FootL, bad)).hit + p.sense.at(sided(Part::ShinL, bad)).hit;
            // From when it has something else to stand on until the gait's own stance.
            const GetUp::Lying ly = p.getup.lying();
            const float from = ly == GetUp::Lying::Back ? 1.3f : 1.1f;
            if (p.getup.riseTime() > from && p.sense.up.y > 0.0f && p.getup.poser().goingTo(2 + bad).carry < 0.5f) {
                all += sum; onLeg += leg;
                r.legPeak = std::max(r.legPeak, leg / dt / (r.size.m * 9.81f));
            }
            armAll += sum;
            onArm += p.sense.at(sided(Part::HandL, bad)).hit + p.sense.at(sided(Part::ForearmL, bad)).hit;
        }
        r.fails = p.getup.failures();
        const float hips = p.pose.worldPos[(size_t)p.rig.pelvis].y - p.st->world.groundAt(p.pose.worldPos[(size_t)p.rig.pelvis].x, p.pose.worldPos[(size_t)p.rig.pelvis].z);
        if (r.feet == 0 && hips > 0.90f * p.rig.hipHeight && (p.mode == BodyMode::Animated || p.sense.up.y > 0.95f)) r.feet = t;
        if (p.mode == BodyMode::Fall || p.mode == BodyMode::Limp) { r.fell = true; r.t = t; if (hit) r.afterHit = t - hitT; break; }
        if (p.mode == BodyMode::Animated) {
            if (!r.up) { r.up = true; r.t = t; r.far = lengthXZ(p.pose.worldPos[(size_t)p.rig.pelvis] - lay); }
            if (t > r.t + 0.35f) break;
        }
    }
    r.legShare = all > 0 ? onLeg / all : 0;
    r.armShare = armAll > 0 ? onArm / armAll : 0;
}

static const char* lyingName(int l) { static const char* n[] = { "front", "back", "side", "sitting", "kneeling", "standing" }; return n[l]; }

static void report(const Rise& r) {
    say("    %.2f m %3.0f fps seed %2u %s%s, lay %s: %s %.2f s, on its feet %.2f, %.2f m away, dv %.2f jump %.3f (%s) slide %.3f @%.2f deep %.3f %s fails %d leg %.2f arm %.2f\n", r.size.h, r.fps, r.seed,
        r.heap ? "heap" : "laid", r.origin.x > 0 ? " far" : "", lyingName(r.lying), r.fell ? "FELL" : (r.up ? "up" : "STUCK"), r.t, r.feet, r.far, r.w.dv, r.w.jump,
        r.w.jumpBone >= 0 ? meshRig().skel.bones[(size_t)r.w.jumpBone].name.c_str() : "-", r.w.slide, r.w.slideT, r.w.deep, partName((Part)r.w.deepPart), r.fails, r.legShare, r.armShare);
}

static void testRise() {
    std::printf("[7. up from wherever it lies]\n");
    std::vector<Rise> all;
    const float way[4][2] = { { 90, 0 }, { -90, 0 }, { 90, 90 }, { 90, -90 } };
    for (const BodySize& b : kBodies) {
        for (int f = 0; f < 3; ++f)
            for (int w = 0; w < 4; ++w)
                for (uint32_t s = 0; s < 2; ++s) {
                    Rise r;
                    r.size = b; r.fps = kFps[f]; r.pitch = way[w][0]; r.roll = way[w][1]; r.seed = 3 + 5 * s + (uint32_t)w;
                    if (f == 0 && s == 1) r.origin = kFar;
                    all.push_back(r);
                }
        for (int f = 0; f < 3; ++f)
            for (uint32_t s = 0; s < (f == 0 ? 20u : 6u); ++s) {
                Rise r;
                r.size = b; r.fps = kFps[f]; r.seed = 100 + s; r.heap = true;
                all.push_back(r);
            }
    }
    each((int)all.size(), [&](int i) { run(all[(size_t)i]); });
    int fell = 0, stuck = 0, from[6] = {};
    float lo = 99, hi = 0, far = 0, jump = 0, slide = 0, deep = 0, dv = 0;
    for (const Rise& r : all) {
        fell += r.fell;
        stuck += !r.up && !r.fell;
        ++from[r.lying];
        if (r.up) {
            lo = std::min(lo, r.feet); hi = std::max(hi, r.feet); far = std::max(far, r.far);
            jump = std::max(jump, r.w.jump / jumpLimit(r.fps));
        }
        slide = std::max(slide, r.w.slide);
        deep = std::max(deep, r.w.deep);
        dv = std::max(dv, r.w.dv * (r.fps < 40.0f ? 0.6f : 1.0f));
        report(r);
    }
    std::printf("      %d runs, half of them out of a heap: front %d, back %d, side %d, sitting %d, kneeling %d\n", (int)all.size(), from[0], from[1], from[2], from[3], from[4]);
    check(fell == 0, "everybody gets up at the first go, fell", fell);
    check(stuck == 0, "nobody stays down for ever", stuck);
    check(lo >= 2.4f, "the quickest is on its feet after, s", lo);
    check(hi <= 4.0f, "the slowest is on its feet after, s", hi);
    check(far <= 0.5f, "no further than half a metre from where it lay, m", far);
    check(dv < 0.8f, "the body is not thrown about: most in a frame, m/s", dv);
    check(slide < 0.05f, "a foot that carries stays where it is on the mesh, m", slide);
    check(deep < 0.02f, "no shoe goes into the ground, m", deep);
    check(jump <= 1.0f, "into the gait without a jerk, share of 1 cm a frame", jump);
}

static void testHurt() {
    std::printf("[7. hurt, spent, hit again]\n");
    std::vector<Rise> leg, arm, weak, hit, nudge;
    const float way[4][2] = { { 90, 0 }, { -90, 0 }, { 90, 90 }, { 90, -90 } };
    for (const BodySize& b : kBodies)
        for (int w = 0; w < 4; ++w)
            for (uint32_t s = 0; s < 4; ++s) {
                Rise r;
                r.size = b; r.pitch = way[w][0]; r.roll = way[w][1]; r.seed = 1 + s + 4 * (uint32_t)w; r.fps = kFps[s < 2 ? 0 : s - 1];
                Rise a = r;
                a.limp = 0.8f; a.health = 65;
                leg.push_back(a);
                a = r;
                a.arm = 1.0f; a.health = 80;
                arm.push_back(a);
                a = r;
                a.health = 12; a.strain = 0.5f;
                weak.push_back(a);
                a = r;
                a.hitAt = 0.4f + 0.55f * (float)s; a.hitJ = 110;
                hit.push_back(a);
                a.hitJ = 20;
                nudge.push_back(a);
            }
    std::vector<Rise*> all;
    for (std::vector<Rise>* v : { &leg, &arm, &weak, &hit, &nudge }) for (Rise& r : *v) all.push_back(&r);
    each((int)all.size(), [&](int i) { run(*all[(size_t)i]); });
    const auto tally = [&](const char* name, const std::vector<Rise>& v, int& up, float& hi) {
        say("   %s\n", name);
        up = 0; hi = 0;
        for (const Rise& r : v) { up += r.up; if (r.up) hi = std::max(hi, r.feet); report(r); }
    };
    int up;
    float hi, share = 0, dv = 0, jump = 0;
    tally("a leg shot through", leg, up, hi);
    for (const Rise& r : leg) share = std::max(share, r.legShare);
    check(up == (int)leg.size(), "on one good leg: everybody gets up, did not", (double)leg.size() - up);
    check(hi < 6.0f, "... the slowest on its feet after, s", hi);
    check(share < 0.12f, "... the bad one carries nothing: worst share of the load", share);
    tally("an arm shot through", arm, up, hi);
    share = 0;
    for (const Rise& r : arm) share = std::max(share, r.armShare);
    check(up == (int)arm.size(), "on one good arm: everybody gets up, did not", (double)arm.size() - up);
    check(share < 0.06f, "... the bad one is not leaned on: worst share of the load", share);
    tally("12 health", weak, up, hi);
    int once = 0, more = 0;
    for (const Rise& r : weak) { once += r.fails == 1; more += r.fails > 1; }
    check(up == (int)weak.size(), "nearly dead: they do get up, did not", (double)weak.size() - up);
    check(once > 0 && once < (int)weak.size() && more == 0, "... some not at the first go, never twice, of 48", once);
    check(hi < 14.0f, "... the slowest on its feet after, s", hi);
    tally("hit again, 110 N s", hit, up, hi);
    int down = 0;
    float late = 0;
    for (const Rise& r : hit) { down += r.fell; if (r.fell) late = std::max(late, r.afterHit); }
    check(down == (int)hit.size(), "110 N s on the way up: down again, stayed", (double)hit.size() - down);
    check(late <= 0.051f, "... at once, s", late);
    tally("nudged, 20 N s", nudge, up, hi);
    for (const Rise& r : nudge) { dv = std::max(dv, r.w.dv); if (r.up) jump = std::max(jump, r.w.jump / jumpLimit(r.fps)); }
    check(up == (int)nudge.size(), "20 N s on the way up: carries on, did not", (double)nudge.size() - up);
    check(jump <= 1.0f, "... and still no jerk into the gait", jump);
}

int main(int argc, char** argv) {
    bool on[5] = {}, any = false;
    const char* names[5] = { "shove", "hold", "trip", "rise", "hurt" };
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-v")) g_verbose = true;
        else if (!std::strcmp(argv[i], "-j")) g_threads = std::max(1, std::atoi(argv[++i]));
        else for (int k = 0; k < 5; ++k) if (!std::strcmp(argv[i], names[k])) on[k] = any = true;
    }
    void (*const tests[5])() = { testShove, testHold, testTrip, testRise, testHurt };
    meshRig();
    for (int k = 0; k < 5; ++k) if (on[k] || !any) tests[k]();
    std::printf("\n%s  %d ok, %d FAIL\n", g_fail ? "FAILED" : "all good", g_ok, g_fail);
    return g_fail ? 1 : 0;
}
