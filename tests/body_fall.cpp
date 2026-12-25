// =============================================================================
//  body_fall.cpp - rows 2, 3 and 4 of docs/body/PLAN.md, measured.
//
//  The real body (ActiveBody) on the shared stage, with FallReact, AirReact and
//  Tumble doing the deciding. Every line is a count over many falls, not one:
//  three bodies, 30 / 60 / 144 frames a second, seeds that change the stance,
//  the push and its direction. What is asked for:
//
//    2  a 180 N s push in the chest: hands before the chest and the head in at
//       least nine forward falls of ten, the head never at more than 3 m/s,
//       nothing deeper than 2 cm;
//    3  1.5 m is a squat and on; 3.5 m at a run a roll, on the feet in
//       1.2-1.8 s; 3.5 m from standing a fall; 8 m nobody gets up from;
//    4  eight steps: down to the floor, not stuck, not buzzing; a 35 degree
//       slope carries a body, a 10 degree one stops it.
//
//    body_fall.exe [2] [3] [4] [-n seeds] [-far] [-v]
//
//  Build: node tools\phys\ctest.js body_fall --wx --dir build_body_fall
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_fall.cpp
//       src\body\ActiveBody.cpp src\body\BodyTypes.cpp src\body\FallKit.cpp src\body\FallReact.cpp src\body\FallRoll.cpp
//       src\body\Tumble.cpp src\body\AirReact.cpp src\body\Dive.cpp
//       src\anim\Skeleton.cpp src\anim\Vault.cpp src\game\Physique.cpp src\game\Character.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\body_fall.exe
// =============================================================================
#ifdef _MSC_VER
#pragma warning(disable : 4996)     // getenv
#endif
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <thread>
#include <vector>
#include "body_fall_rig.h"

using namespace pm;

static int  g_fail = 0;
static bool g_verbose = false;
static Vec3 g_origin;
static uint32_t g_only = 0;          // one case, watched frame by frame
static float g_from = 0.0f, g_rate = 20.0f;

static void range(double v, double lo, double hi, const char* what) {
    const bool ok = v >= lo && v <= hi;
    std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, v);
    if (!ok) ++g_fail;
}

struct Man { float h, m; const char* name; };
static const Man kMen[3] = { { 1.55f, 46.0f, "1.55 m 46 kg" }, { 1.79f, 73.7f, "1.79 m 73.7 kg" }, { 1.96f, 108.0f, "1.96 m 108 kg" } };
static const int kFps[3] = { 30, 60, 144 };

struct Case { int man = 1, fps = 60; uint32_t seed = 1; int kind = 0; };
struct Result {
    Case  c;
    bool  sane = true;
    float hands = 99, chest = 99, head = 99, pelvis = 99, near_ = 99;   // first touches, s
    float headSpeed = 0, chestSpeed = 0;
    float deep = 0, held = 0, joint = 0;
    float rest = -1;              // s to lying (or standing)
    int   end = 0;                // the mode it ended in
    float upAfter = -1, down = 0, along = 0, tilt = 0; // landings
    int   landing = 0;
    bool  staysDown = false;
    float comY = 0, comZ = 0;     // where the body ended, from the stage's origin
    float buzz = 0;               // m a part travelled in the last second, worst
    float shake = 0;              // ... and how much of that was there and back again
    float slowest = 0;            // s the longest stop that was not the end
    float travel = 0;             // m along the ground
    bool  rolled = false;         // went over the shoulder
    bool  cleanUp = false;        // was on its feet, upright, slow in the vertical, when Balance got it
    std::string trail;
};

static void each(const std::vector<Case>& cases, std::vector<Result>& out, const std::function<Result(const Case&, BodyStage&)>& fn) {
    out.resize(cases.size());
    std::atomic<size_t> next{ 0 };
    const unsigned n = std::max(1u, std::min(12u, std::thread::hardware_concurrency()));
    std::vector<std::thread> pool;
    for (unsigned i = 0; i < n; ++i)
        pool.emplace_back([&] {
            for (size_t k = next++; k < cases.size(); k = next++) {
                auto st = std::make_unique<BodyStage>();
                st->build(g_origin);
                out[k] = fn(cases[k], *st);
                out[k].c = cases[k];
            }
        });
    for (std::thread& t : pool) t.join();
}

static Physique physOf(const Case& c) {
    Physique p = makePhysique(kMen[c.man].h, 0.0f);
    p.mass = kMen[c.man].m;
    return p;
}

// Runs to `seconds`, watching the last second for a body that will not lie still.
static Result finish(Faller& f, const Case& c, float seconds, const Vec3& from) {
    const float dt = 1.0f / (float)kFps[c.fps];
    Result r;
    const int n = (int)(seconds / dt), tail = (int)(1.0f / dt);
    Vec3 last[kPartCount], from1[kPartCount];
    float path[kPartCount] = {};
    float stop = 0.0f;
    for (int i = 0; i < n; ++i) {
        f.tick(dt);
        const BodySense& s = f.body.sense();
        if (g_only && f.clock > g_from && (int)(f.clock * g_rate) != (int)((f.clock - dt) * g_rate)) {
            int fast = 0;
            for (int k = 1; k < kPartCount; ++k) if (length(s.part[k].vel) > length(s.part[fast].vel)) fast = k;
            std::string on;
            for (int k = 0; k < kPartCount; ++k) if (s.part[k].touching) on += std::string(" ") + partName((Part)k);
            std::printf("  %.2f %-7s com %.2f %.2f %.2f v %.2f %.2f %.2f tilt %.2f spin %.2f fastest %s %.2f aid %.2f deep %.0f joint %.0f |%s\n",
                        f.clock, bodyModeName(f.mode), s.com.x - g_origin.x, s.com.y, s.com.z - g_origin.z, s.comVel.x, s.comVel.y, s.comVel.z,
                        fallkit::tiltOf(s), length(s.at(Part::Chest).spin), partName((Part)fast), length(s.part[fast].vel), f.goal.aid,
                        f.body.deepest() * 1000.0f, f.body.worstJointError() * RAD2DEG, on.c_str());
            if (std::getenv("HAND"))
                for (int k = 0; k < 2; ++k) {
                    const PartSense& b = s.at(sided(Part::HandL, k));
                    const PartSense& a = s.at(sided(Part::ForearmL, k));
                    const Quat rel = conjugate(a.rot) * b.rot, want = f.goal.pose.localRot[(size_t)f.rig.hand[k]];
                    const Vec3 fw = rotate(rel, Vec3(0, -1, 0)), ww = rotate(want, Vec3(0, -1, 0));
                    std::printf("        hand %d v %.2f spin %.1f touch %d reach %.2f str %.2f stiff %.2f | wrist %.2f %.2f %.2f wants %.2f %.2f %.2f | forearm v %.2f spin %.1f\n", k, length(b.vel), length(b.spin), (int)b.touching,
                                f.goal.reach[(int)Limb::HandL + k].weight, f.goal.strength[idx(sided(Part::HandL, k))], f.goal.stiffness, fw.x, fw.y, fw.z, ww.x, ww.y, ww.z, length(a.vel), length(a.spin));
                }
            if (f.goal.path > 0.0f && std::getenv("NECK")) {
                const auto nod = [](const Quat& a, const Quat& b) { const Vec3 u = rotate(conjugate(a) * b, Vec3(0, 1, 0)); return std::atan2(u.z, u.y); };
                const Pose& g = f.goal.pose;
                const Quat &gp = g.worldRot[(size_t)f.rig.pelvis], &gc = g.worldRot[(size_t)f.rig.chest], &gh = g.worldRot[(size_t)f.rig.head];
                std::printf("        neck %.2f, body %.2f | bend %.2f, body %.2f | head y %.2f, body %.2f | chest y %.2f, body %.2f | pelvis y %.2f, body %.2f\n",
                            nod(gc, gh), nod(s.at(Part::Chest).rot, s.at(Part::Head).rot), nod(gp, gc), nod(s.at(Part::Pelvis).rot, s.at(Part::Chest).rot),
                            partCentre(f.rig, g, Part::Head).y, s.at(Part::Head).pos.y, partCentre(f.rig, g, Part::Chest).y, s.at(Part::Chest).pos.y,
                            partCentre(f.rig, g, Part::Pelvis).y, s.at(Part::Pelvis).pos.y);
                const auto turn = [](const Quat& a, const Quat& b) { const Quat q = conjugate(a) * b; return 2.0f * std::atan2(std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z), std::fabs(q.w)); };
                std::printf("        ");
                for (int k = 0; k < 2; ++k) {
                    const Quat &gt = g.worldRot[(size_t)f.rig.thigh[k]], &gs = g.worldRot[(size_t)f.rig.calf[k]], &gf = g.worldRot[(size_t)f.rig.foot[k]];
                    std::printf("leg %d: hip %.2f, body %.2f; knee %.2f, body %.2f; ankle %.2f, body %.2f | ", k, turn(gp, gt), turn(s.at(Part::Pelvis).rot, s.at(sided(Part::ThighL, k)).rot),
                                turn(gt, gs), turn(s.at(sided(Part::ThighL, k)).rot, s.at(sided(Part::ShinL, k)).rot), turn(gs, gf), turn(s.at(sided(Part::ShinL, k)).rot, s.at(sided(Part::FootL, k)).rot));
                }
                std::printf("\n");
            }
            if (f.goal.path > 0.0f)
                for (int k = 0; k < 2; ++k) {
                    const PartSense& b = s.at(sided(Part::FootL, k));
                    const Vec3 a = f.goal.pose.worldPos[(size_t)f.rig.foot[k]];
                    const Vec3 fz = rotate(f.goal.pose.localRot[(size_t)f.rig.foot[k]], Vec3(0, 0, 1));
                    std::printf("        up %+.2f side %+.2f", std::atan2(fz.y, fz.z), std::atan2(fz.x, fz.z));
                    std::printf(" foot %d: pose ankle %.0f mm over the sole's height, toes %+.2f rad; body toes %+.2f, touch y %.0f mm; path %.2f\n", k,
                                (a.y - g_origin.y - f.rig.ankleHeight) * 1000.0f, std::asin(clampf(rotate(f.goal.pose.worldRot[(size_t)f.rig.foot[k]], Vec3(0, 0, 1)).y, -1.0f, 1.0f)),
                                std::asin(clampf(rotate(b.rot, Vec3(0, 0, 1)).y, -1.0f, 1.0f)), b.touching ? b.touchPoint.y * 1000.0f : 999.0f, f.goal.path);
                }
        }
        if (g_only && s.at(Part::Head).hitSpeed > 1.0f) {
            const PartSense& h = s.at(Part::Head);
            std::printf("  %.3f HEAD %.1f m/s, normal %.2f %.2f %.2f, %.2f m over the ground, head at y %.2f, %s\n", f.clock, h.hitSpeed, h.touchNormal.x, h.touchNormal.y,
                        h.touchNormal.z, h.touchPoint.y - g_origin.y, h.pos.y - g_origin.y, f.goal.path > 0 ? "path" : "free");
        }
        if (i >= n - tail)
            for (int k = 0; k < kPartCount; ++k) {
                if (i > n - tail) path[k] += length(s.part[k].pos - last[k]);
                last[k] = s.part[k].pos;
                if (i == n - tail) from1[k] = last[k];
            }
        // Hung up: stopped, but not down on the floor yet.
        if (f.mode == BodyMode::Fall && length(s.comVel) < 0.15f && f.fall.down() && s.com.y - g_origin.y > 0.42f) {
            stop += dt;
            r.slowest = std::max(r.slowest, stop);
        } else stop = 0.0f;
    }
    const BodySense& s = f.body.sense();
    r.sane = f.sane;
    r.hands = f.hands();
    r.chest = std::min(f.first(Part::Chest), f.first(Part::Belly));
    r.head = f.first(Part::Head);
    r.pelvis = f.first(Part::Pelvis);
    r.near_ = std::min(std::min(f.first(Part::UpperArmL), f.first(Part::UpperArmR)),
                       std::min(f.first(Part::ForearmL), f.first(Part::ForearmR)));
    r.headSpeed = f.part[(int)Part::Head].speed;
    r.chestSpeed = f.part[(int)Part::Chest].speed;
    r.deep = f.deepest;
    r.held = f.deepHeld;
    r.joint = f.joint;
    r.rest = f.restAt;
    r.end = (int)f.mode;
    const BodyLanding& l = f.air.landing();
    r.upAfter = l.upAfter; r.down = l.down; r.along = l.along; r.tilt = l.tilt; r.landing = (int)l.kind; r.staysDown = l.staysDown;
    r.comY = s.com.y - g_origin.y;
    r.comZ = s.com.z - from.z;
    r.travel = lengthXZ(s.com - from);
    for (int k = 0; k < kPartCount; ++k) {
        r.buzz = std::max(r.buzz, path[k]);
        r.shake = std::max(r.shake, path[k] - length(s.part[k].pos - from1[k]));
    }
    r.rolled = f.rolled;
    r.cleanUp = f.cleanUp;
    r.trail = f.trail + (f.blame.empty() ? "" : "  NaN: " + f.blame);
    return r;
}

static float quantile(std::vector<float> v, float q) {
    if (v.empty()) return 0.0f;
    std::sort(v.begin(), v.end());
    return v[(size_t)clampf(q * (float)(v.size() - 1) + 0.5f, 0.0f, (float)(v.size() - 1))];
}
template <class F> static float share(const std::vector<Result>& r, F f) {
    int n = 0;
    for (const Result& x : r) n += f(x) ? 1 : 0;
    return r.empty() ? 0.0f : (float)n / (float)r.size();
}
template <class F> static std::vector<float> values(const std::vector<Result>& r, F f) {
    std::vector<float> v;
    for (const Result& x : r) v.push_back(f(x));
    return v;
}
template <class F> static std::vector<Result> only(const std::vector<Result>& r, F f) {
    std::vector<Result> v;
    for (const Result& x : r) if (f(x)) v.push_back(x);
    return v;
}
static void list(const std::vector<Result>& r, const char* why, const std::function<bool(const Result&)>& bad) {
    if (!g_verbose) return;
    int all[3] = {};
    for (const Result& x : r) all[x.c.man] += bad(x) ? 1 : 0;
    if (all[0] + all[1] + all[2]) std::printf("        %s: %d %d %d by body\n", why, all[0], all[1], all[2]);
    int n[3] = {};
    for (const Result& x : r)
        if (bad(x) && ++n[x.c.man] <= 6)
            std::printf("        %s: man %d fps %d seed %u kind %d  hands %.2f chest %.2f head %.2f pelvis %.2f | head %.1f m/s deep %.0f mm joint %.0f rest %.2f up %.2f com y %.2f z %.2f buzz %.3f stop %.1f | %s %.1f/%.1f tilt %.2f %s %s\n",
                        why, x.c.man, kFps[x.c.fps], x.c.seed, x.c.kind, x.hands, x.chest, x.head, x.pelvis, x.headSpeed,
                        x.deep * 1000.0f, x.joint * RAD2DEG, x.rest, x.upAfter, x.comY, x.comZ, x.buzz, x.slowest, landingName((LandingKind)x.landing), x.down, x.along, x.tilt, x.rolled ? "ROLLED" : "no-roll", x.trail.c_str());
}

static std::vector<Case> grid(int seeds, int kinds) {
    std::vector<Case> v;
    for (int m = 0; m < 3; ++m)
        for (int f = 0; f < 3; ++f)
            for (int k = 0; k < kinds; ++k)
                for (int s = 0; s < seeds; ++s) {
                    Case c;
                    c.man = m; c.fps = f; c.kind = k; c.seed = (uint32_t)(1 + s + 100 * m + 1000 * f + 10000 * k);
                    if (!g_only || c.seed == g_only) v.push_back(c);
                }
    return v;
}

// Lying still. Trembling is there and back again, and nobody may do it; a limb
// that sinks the last centimetres is only settling, as long as few do.
static void still(const std::vector<Result>& r) {
    range(quantile(values(r, [](const Result& x) { return x.shake * 1000.0f; }), 1.0f), 0.0, 10.0, "mm any part trembled in the last second, worst");
    range(quantile(values(r, [](const Result& x) { return x.buzz * 1000.0f; }), 0.98f), 0.0, 40.0, "mm any part sank in the last second, 98%");
    list(r, "still", [](const Result& x) { return x.shake > 0.010f || x.buzz > 0.10f; });
    std::printf("        (the slowest to settle: %.0f mm)\n", quantile(values(r, [](const Result& x) { return x.buzz * 1000.0f; }), 1.0f));
}

// ---------------------------------------------------------------------------
static void row2(int seeds) {
    std::printf("[2] a 180 N s push in the chest\n");
    // kind 0 forward, 1 back, 2 to the left, 3 to the right; 25 degrees either way.
    const std::vector<Case> cases = grid(seeds, 4);
    std::vector<Result> all;
    each(cases, all, [](const Case& c, BodyStage& st) {
        auto f = std::make_unique<Faller>();
        FallRng r(c.seed * 31u + 7u);
        const float face = TWO_PI * r.next();
        const float rel[4] = { 0.0f, PI, -HALF_PI, HALF_PI };
        const float push = face + rel[c.kind] + r.in(-0.44f, 0.44f);
        const Vec3 J(std::sin(push) * 180.0f, r.in(-10.0f, 10.0f), std::cos(push) * 180.0f);
        f->place(st, physOf(c), st.flat, Vec3(0, 0, 0), c.seed, face);
        f->person(100.0f);
        const Vec3 at = f->body.sense().at(Part::Chest).pos + Vec3(r.in(-0.06f, 0.06f), r.in(-0.05f, 0.05f), 0);
        f->body.impulse(Part::Chest, J, at);
        BodyEvent why;
        why.kind = BodyEventKind::Push;
        why.impulse = J;
        f->start(BodyMode::Fall, why);
        return finish(*f, c, 4.0f, st.flat.at);
    });
    const char* names[4] = { "forward", "back", "left", "right" };
    for (int k = 0; k < 4; ++k) {
        const std::vector<Result> r = only(all, [&](const Result& x) { return x.c.kind == k; });
        std::printf("  -- %s, %d falls\n", names[k], (int)r.size());
        if (k == 0) {
            const auto good = [](const Result& x) { return x.hands < std::min(x.chest, x.head); };
            for (int m = 0; m < 3; ++m)
                range(share(only(r, [&](const Result& x) { return x.c.man == m; }), good), 0.90, 1.0, kMen[m].name);
            for (int m = 0; m < 3; ++m)
                range(share(only(r, [&](const Result& x) { return x.c.fps == m; }), good), 0.90, 1.0,
                      m == 0 ? "share with the hands down first, at 30 fps" : m == 1 ? "... at 60" : "... at 144");
            list(r, "hands late", [&](const Result& x) { return !good(x); });
        }
        if (k == 1) range(share(r, [](const Result& x) { return std::min(x.pelvis, std::min(x.chest, x.near_)) < x.head; }), 0.95, 1.0,
                          "share where the head was not the first to land");
        // The shoulder is a part of the chest here: in a roll it is the first down.
        if (k >= 2) range(share(r, [](const Result& x) { return std::min(std::min(x.hands, x.chest), std::min(x.near_, x.pelvis)) < x.head; }), 0.95, 1.0,
                          "share where an arm, the shoulder or the hip was down before the head");
        range(quantile(values(r, [](const Result& x) { return x.headSpeed; }), 0.5f), 0.0, 3.0, "m/s, the head's hardest knock, median");
        range(quantile(values(r, [](const Result& x) { return x.headSpeed; }), 1.0f), 0.0, 3.0, "m/s, ... worst");
        range(quantile(values(r, [](const Result& x) { return x.deep * 1000.0f; }), 1.0f), 0.0, 20.0, "mm, the deepest any part went");
        // Two ways for it to be over: lying, or on the feet out of a roll. What
        // happens on the feet from there is Balance's, and here only a stand-in.
        const auto lies = [](const Result& x) { return x.end == (int)BodyMode::Lie; };
        const auto done = [&](const Result& x) { return lies(x) || (x.end == (int)BodyMode::Balance && x.cleanUp); };
        range(share(r, done), 1.0, 1.0, "share that came to lie, or up on the feet out of a roll");
        std::printf("        (%.0f%% rolled, %.0f%% came up on the feet)\n", 100.0f * share(r, [](const Result& x) { return x.rolled; }), 100.0f * share(r, [&](const Result& x) { return !lies(x); }));
        range(quantile(values(r, [](const Result& x) { return x.rest; }), 1.0f), 0.0, 3.2, "s to that, slowest");
        still(only(r, lies));
        range(share(r, [](const Result& x) { return x.sane; }), 1.0, 1.0, "share still made of numbers");
        range(quantile(values(r, [](const Result& x) { return x.joint * RAD2DEG; }), 0.95f), 0.0, 90.0, "deg past a joint's limit, 95% (body_core's number, not ours)");
        if (k >= 2) list(r, "head first", [](const Result& x) { return std::min(std::min(x.hands, x.chest), std::min(x.near_, x.pelvis)) >= x.head; });
        list(r, "nan", [](const Result& x) { return !x.sane; });
        list(r, "head", [](const Result& x) { return x.headSpeed > 3.0f; });
        list(r, "deep", [](const Result& x) { return x.deep > 0.020f; });
        list(r, "rest", [&](const Result& x) { return !done(x) || x.rest > 3.2f || (lies(x) && x.buzz > 0.03f); });
    }
}

// ---------------------------------------------------------------------------
static void row3(int seeds) {
    std::printf("[3] from a height\n");
    // 0: 1.5 m at a walk or standing, 1: 3.5 m at a run, 2: 3.5 m from standing, 3: 8 m
    std::vector<Result> all;
    each(grid(seeds, 4), all, [](const Case& c, BodyStage& st) {
        auto f = std::make_unique<Faller>();
        FallRng r(c.seed * 17u + 3u);
        const Spot* spots[4] = { &st.drop15, &st.drop35, &st.drop35, &st.drop80 };
        const float speed[4] = { r.in(0.0f, 1.8f), r.in(3.8f, 6.0f), r.in(0.2f, 1.0f), r.in(0.3f, 5.0f) };
        Spot at = *spots[c.kind];
        at.at.z += BodyStage::kEdgeZ + 0.35f;
        const float yaw = r.in(-0.25f, 0.25f);
        const Vec3 v(std::sin(yaw) * speed[c.kind], 0, std::cos(yaw) * speed[c.kind]);
        f->place(st, physOf(c), at, v, c.seed, yaw + r.in(-0.15f, 0.15f));
        f->person(100.0f);
        // Nobody steps off an edge perfectly upright.
        f->body.impulse(Part::Chest, Vec3(r.in(-3, 3), 0, r.in(-4, 6)) * (kMen[c.man].m / kRefMass), f->body.sense().at(Part::Chest).pos);
        BodyEvent why;
        why.kind = BodyEventKind::Drop;
        f->start(BodyMode::Air, why);
        return finish(*f, c, c.kind >= 2 ? 6.5f : 4.5f, at.at);
    });
    const auto of = [&](int k) { return only(all, [&](const Result& x) { return x.c.kind == k; }); };
    {
        const std::vector<Result> r = of(0);
        std::printf("  -- 1.5 m, %d landings\n", (int)r.size());
        const auto good = [](const Result& x) { return x.landing == (int)LandingKind::Absorb && x.end == (int)BodyMode::Balance &&
                                                       std::min(x.chest, std::min(x.head, x.pelvis)) > 90.0f; };
        range(share(r, good), 0.95, 1.0, "share that squatted and stood, nothing but feet (or a hand) down");
        range(quantile(values(r, [](const Result& x) { return x.upAfter; }), 0.5f), 0.2, 1.0, "s from the touch to standing, median");
        range(quantile(values(r, [](const Result& x) { return x.deep * 1000.0f; }), 1.0f), 0.0, 20.0, "mm deep, worst");
        list(r, "1.5 m", [&](const Result& x) { return !good(x) || x.deep > 0.02f; });
    }
    {
        const std::vector<Result> r = of(1);
        std::printf("  -- 3.5 m at a run, %d landings\n", (int)r.size());
        const auto middle = only(r, [](const Result& x) { return x.c.man == 1; });
        range(quantile(values(middle, [](const Result& x) { return x.down; }), 0.0f), 7.95, 8.5, "m/s into the ground, 1.79 m, least");
        range(quantile(values(middle, [](const Result& x) { return x.down; }), 1.0f), 8.0, 8.5, "m/s ... most");
        range(quantile(values(r, [](const Result& x) { return x.down; }), 0.0f), 7.6, 8.6, "m/s, all three, least");
        const auto good = [](const Result& x) { return x.landing == (int)LandingKind::Roll && x.upAfter > 0.0f; };
        range(share(r, good), 0.95, 1.0, "share that rolled and came up on the feet");
        range(quantile(values(r, [](const Result& x) { return x.upAfter; }), 0.05f), 1.2, 1.8, "s from the touch to the feet, quickest");
        range(quantile(values(r, [](const Result& x) { return x.upAfter; }), 0.95f), 1.2, 1.8, "s ... slowest");
        range(quantile(values(r, [](const Result& x) { return x.headSpeed; }), 1.0f), 0.0, 3.0, "m/s, the head's hardest knock");
        range(quantile(values(r, [](const Result& x) { return x.held * 1000.0f; }), 1.0f), 0.0, 20.0, "mm deep for as long as an eye can see, worst");
        list(r, "run", [&](const Result& x) { return !good(x) || x.headSpeed > 3.0f || x.held > 0.02f; });
    }
    {
        const std::vector<Result> r = of(2);
        std::printf("  -- 3.5 m from standing, %d landings\n", (int)r.size());
        const auto fell = [](const Result& x) { return x.end == (int)BodyMode::Lie && std::min(x.pelvis, std::min(x.chest, x.hands)) < 90.0f; };
        range(share(r, fell), 0.95, 1.0, "share that went down");
        range(share(r, [](const Result& x) { return x.staysDown; }), 0.0, 0.0, "share that would not get up again");
        range(quantile(values(r, [](const Result& x) { return x.headSpeed; }), 0.95f), 0.0, 4.0, "m/s, the head's hardest knock, 95%");
        range(quantile(values(r, [](const Result& x) { return x.deep * 1000.0f; }), 1.0f), 0.0, 25.0, "mm deep, worst");
        range(quantile(values(r, [](const Result& x) { return x.rest; }), 0.5f), 1.0, 3.0, "s to lying, median");
        range(quantile(values(r, [](const Result& x) { return x.rest; }), 1.0f), 1.0, 5.0, "s ... slowest");
        list(r, "stand", [&](const Result& x) { return !fell(x) || x.headSpeed > 4.0f || x.deep > 0.025f; });
    }
    {
        const std::vector<Result> r = of(3);
        std::printf("  -- 8 m, %d landings\n", (int)r.size());
        const auto good = [](const Result& x) { return x.staysDown && x.end == (int)BodyMode::Lie; };
        range(share(r, good), 1.0, 1.0, "share that lay where they landed and stay down");
        range(quantile(values(r, [](const Result& x) { return x.held * 1000.0f; }), 1.0f), 0.0, 20.0, "mm deep for as long as an eye can see, worst");
        range(quantile(values(r, [](const Result& x) { return x.deep * 1000.0f; }), 1.0f), 0.0, 60.0, "mm deep for one step of the solver, worst");
        list(r, "8 m", [&](const Result& x) { return !good(x) || x.held > 0.02f || x.buzz > 0.06f; });
    }
    range(share(all, [](const Result& x) { return x.sane; }), 1.0, 1.0, "share still made of numbers");
    still(only(all, [](const Result& x) { return x.end == (int)BodyMode::Lie; }));
}

// ---------------------------------------------------------------------------
static void row4(int seeds) {
    std::printf("[4] stairs and slopes\n");
    // 0 steps, facing down; 1 steps, any way; 2 slope 35; 3 slope 10
    std::vector<Result> all;
    each(grid(seeds, 4), all, [](const Case& c, BodyStage& st) {
        auto f = std::make_unique<Faller>();
        FallRng r(c.seed * 13u + 5u);
        const Spot* spots[4] = { &st.stepsTop, &st.stepsTop, &st.slope35, &st.slope10 };
        Spot at = *spots[c.kind];
        at.at.z += 0.25f;
        const float yaw = c.kind == 1 ? TWO_PI * r.next() : r.in(-0.5f, 0.5f);
        const float m = kMen[c.man].m / kRefMass;
        const float J = r.in(110.0f, 200.0f) * m, a = r.in(-0.3f, 0.3f);
        const Vec3 v(0, 0, r.in(0.0f, 1.8f));
        f->place(st, physOf(c), at, v, c.seed, yaw);
        f->person(100.0f);
        const Vec3 imp(std::sin(a) * J, 0, std::cos(a) * J);
        f->body.impulse(Part::Chest, imp, f->body.sense().at(Part::Chest).pos);
        BodyEvent why;
        why.kind = BodyEventKind::Push;
        why.impulse = imp;
        f->start(BodyMode::Fall, why);
        return finish(*f, c, 9.0f, *&at.at);
    });
    const auto of = [&](int k) { return only(all, [&](const Result& x) { return x.c.kind == k; }); };
    const char* names[2] = { "eight steps, facing them", "eight steps, any way round" };
    for (int k = 0; k < 2; ++k) {
        const std::vector<Result> r = of(k);
        std::printf("  -- %s, %d falls\n", names[k], (int)r.size());
        // On the floor: the middle of the body is over it, not over a tread.
        const auto bottom = [](const Result& x) { return x.comY < 0.42f; };
        range(share(r, bottom), 0.97, 1.0, "share that got to the bottom");
        range(share(r, [](const Result& x) { return x.end == (int)BodyMode::Lie; }), 1.0, 1.0, "share that came to lie");
        range(quantile(values(r, [](const Result& x) { return x.rest; }), 0.95f), 0.0, 6.0, "s to lying, 95%");
        range(quantile(values(r, [](const Result& x) { return x.slowest; }), 1.0f), 0.0, 1.0, "s, the longest it hung on a step");
        still(r);
        // The plan gives no norm for a head on a staircase: printed, not judged.
        range(quantile(values(r, [](const Result& x) { return x.held * 1000.0f; }), 1.0f), 0.0, 20.0, "mm deep for as long as an eye can see, worst");
        range(quantile(values(r, [](const Result& x) { return x.deep * 1000.0f; }), 1.0f), 0.0, 80.0, "mm deep for one step of the solver, worst");
        for (int f = 0; f < 3; ++f)
            std::printf("        head at %d fps: median %.1f, 90%% %.1f m/s\n", kFps[f],
                        quantile(values(only(r, [&](const Result& x) { return x.c.fps == f; }), [](const Result& x) { return x.headSpeed; }), 0.5f),
                        quantile(values(only(r, [&](const Result& x) { return x.c.fps == f; }), [](const Result& x) { return x.headSpeed; }), 0.9f));
        list(r, "knock", [](const Result& x) { return x.headSpeed > 4.5f; });
        list(r, "steps", [&](const Result& x) { return !bottom(x) || x.end != (int)BodyMode::Lie || x.rest > 6.0f || x.buzz > 0.04f || x.slowest > 1.0f || x.held > 0.020f; });
    }
    {
        const std::vector<Result> r = of(2);
        std::printf("  -- a 35 degree slope 5 m long, %d falls\n", (int)r.size());
        const auto bottom = [](const Result& x) { return x.comY < 0.45f; };
        range(share(r, bottom), 0.97, 1.0, "share that went all the way down");
        range(share(r, [](const Result& x) { return x.end == (int)BodyMode::Lie; }), 1.0, 1.0, "share that came to lie at the foot of it");
        still(r);
        list(r, "35", [&](const Result& x) { return !bottom(x) || x.end != (int)BodyMode::Lie || x.buzz > 0.04f; });
    }
    {
        const std::vector<Result> r = of(3);
        std::printf("  -- a 10 degree slope 6.8 m long, %d falls\n", (int)r.size());
        // Lying, or up on the feet out of a roll: either way it did not slide off.
        const auto lies = [](const Result& x) { return x.end == (int)BodyMode::Lie; };
        const auto stopped = [&](const Result& x) { return (lies(x) || (x.end == (int)BodyMode::Balance && x.cleanUp)) && x.travel < 5.0f; };
        range(share(r, stopped), 1.0, 1.0, "share that stopped on it");
        range(quantile(values(r, [](const Result& x) { return x.rest; }), 1.0f), 0.0, 4.0, "s to lying, slowest");
        still(only(r, lies));
        list(r, "10", [&](const Result& x) { return !stopped(x) || x.rest > 4.0f || (lies(x) && x.buzz > 0.04f); });
    }
    range(share(all, [](const Result& x) { return x.sane; }), 1.0, 1.0, "share still made of numbers");
}

int main(int argc, char** argv) {
    bool rows[5] = {}, any = false;
    int seeds = 10;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-n") && i + 1 < argc) seeds = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-far")) g_origin = Vec3(1000.0f, 0.0f, 1000.0f);
        else if (!std::strcmp(argv[i], "-v")) g_verbose = true;
        else if (!std::strcmp(argv[i], "-only") && i + 1 < argc) g_only = (uint32_t)std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "-from") && i + 1 < argc) { g_from = (float)std::atof(argv[++i]); g_rate = 1000.0f; }
        else if (argv[i][0] >= '2' && argv[i][0] <= '4') { rows[argv[i][0] - '0'] = true; any = true; }
    }
    if (g_origin.x > 0.0f) std::printf("a kilometre from the origin\n");
    if (!any || rows[2]) row2(seeds);
    if (!any || rows[3]) row3(seeds);
    if (!any || rows[4]) row4(seeds);
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
