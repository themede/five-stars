// =============================================================================
//  body_hits.cpp - rows 8 and 9 of docs/body/PLAN.md, measured.
//
//  Row 8, being hit. Every blow is thrown at two copies of the same walk, one
//  of which is hit, and what is measured is the difference between them: what
//  moved first, which way, how soon, whether the feet of the hit one are still
//  exactly where the walk put them, and whether the hand that went to the wound
//  is on it. All of it on three bodies, at 30, 60 and 144 frames a second, over
//  seeds and points of the body.
//
//    body_hits.exe [section]        flinch, collapse, car
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_hits.cpp
//        src\body\HitReact.cpp src\body\Collapse.cpp src\body\CarHit.cpp src\body\BodyTypes.cpp src\body\ActiveBody.cpp
//        src\body\FallKit.cpp src\body\FallReact.cpp src\body\FallRoll.cpp src\body\Tumble.cpp src\body\AirReact.cpp src\body\Dive.cpp
//        src\body\Balance.cpp src\body\BalancePose.cpp src\anim\Knockdown.cpp src\anim\Vault.cpp src\game\CarContact.cpp
//        src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//        src\anim\Skeleton.cpp src\anim\Locomotion.cpp src\game\Character.cpp
//        src\game\Physique.cpp src\world\Ground.cpp src\world\Water.cpp
//        src\world\Sidewalks.cpp src\world\Roads.cpp src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\body_hits.exe
// =============================================================================
#include <algorithm>
#include <atomic>
#include <functional>
#include <thread>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <memory>
#include "body_hits_body.h"
#include "body_hits_car.h"
#include "../src/render/MeshBuilder.h"

using namespace pm;

static int g_fail = 0;
static bool g_trace = false;            // one case, told part by part
static void (*g_probe)(Falling&) = nullptr;   // called every frame of a case, by a debugging main
static float g_spin = 0.0f;             // -spin: another threshold for falling asleep, to try
static bool g_talk = false;             // -v: where the numbers come from
static void range(double v, double lo, double hi, const char* what) {
    const bool ok = v >= lo && v <= hi;
    std::printf("  %s  %-66s %9.4f   [%g .. %g]\n", ok ? "ok  " : "FAIL", what, v, lo, hi);
    if (!ok) ++g_fail;
}

// Every case has a world of its own, so they go to six threads. Each starts
// its own dice, and the results are read back in order: the answer does not
// depend on which thread got what.
static void eachOf(int n, const std::function<void(int)>& f) {
    std::atomic<int> next(0);
    std::vector<std::thread> th;
    for (int i = 0; i < 6; ++i) th.emplace_back([&] { for (int k; (k = next++) < n;) f(k); });
    for (std::thread& t : th) t.join();
}

struct Spread {
    std::vector<float> v;
    void add(float x) { v.push_back(x); }
    float worst() const { return v.empty() ? 0.0f : *std::max_element(v.begin(), v.end()); }
    float least() const { return v.empty() ? 0.0f : *std::min_element(v.begin(), v.end()); }
    float mean() const { float s = 0; for (float x : v) s += x; return v.empty() ? 0.0f : s / (float)v.size(); }
    float dev() const { const float m = mean(); float s = 0; for (float x : v) s += sq(x - m); return v.empty() ? 0.0f : std::sqrt(s / (float)v.size()); }
    float at(float q) { if (v.empty()) return 0.0f; std::sort(v.begin(), v.end()); return v[(size_t)((float)(v.size() - 1) * q)]; }
};

static const float kDt[3] = { 1.0f / 30.0f, 1.0f / 60.0f, 1.0f / 144.0f };

static thread_local uint32_t g_rng = 12345u;
static float rnd(float a, float b) {
    g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5;
    return a + (b - a) * (float)(g_rng >> 8) * (1.0f / 16777216.0f);
}

// ---------------------------------------------------------------------------
//  Two walks, one hit
// ---------------------------------------------------------------------------
struct Pair {
    Walker a, b;                    // a is hit, b is what would have been
    Vec3 off;                       // a and b walk the same line
    void init(const Person3& p, uint32_t seed, int gait, float dt, float warm) {
        a.init(p, seed);
        b.init(p, seed);
        for (float t = 0; t < warm; t += dt) step(dt, gait);
    }
    void step(float dt, int gait) { a.step(dt, gait); b.step(dt, gait); }
    Vec3 diff(Part p) const { return partCentre(a.rig, a.pose, p) - partCentre(b.rig, b.pose, p); }
    // How far a part has turned from where it would have been, rad.
    float turned(int bone) const {
        const Quat d = conjugate(b.pose.worldRot[(size_t)bone]) * a.pose.worldRot[(size_t)bone];
        return 2.0f * std::acos(clampf(std::fabs(d.w), 0.0f, 1.0f));
    }
};

static float trunkFold(const Pair& p) {
    // The pitch of the chest against the walk's own, forward positive.
    const Vec3 fa = rotate(p.a.pose.worldRot[(size_t)p.a.rig.chest], Vec3(0, 1, 0));
    const Vec3 fb = rotate(p.b.pose.worldRot[(size_t)p.b.rig.chest], Vec3(0, 1, 0));
    const float yaw = p.a.ctrl.state().yaw;
    const Vec3 f(std::sin(yaw), 0, std::cos(yaw));
    return std::atan2(dot(fa, f), fa.y) - std::atan2(dot(fb, f), fb.y);
}

struct Shot { Part part; Vec3 at; };
// Points over the front, the sides and the back of a body.
static Shot randomShot() {
    static const Part parts[] = { Part::Belly, Part::Chest, Part::Pelvis, Part::Head, Part::UpperArmL, Part::UpperArmR,
                                  Part::ForearmL, Part::ForearmR, Part::ThighL, Part::ThighR, Part::ShinL, Part::ShinR };
    Shot s;
    s.part = parts[(int)rnd(0.0f, 11.999f)];
    switch (s.part) {
    case Part::Belly:  s.at = Vec3(rnd(-0.12f, 0.12f), rnd(0.0f, 0.12f), 0.0f); break;
    case Part::Chest:  s.at = Vec3(rnd(-0.15f, 0.15f), rnd(-0.10f, 0.08f), 0.0f); break;
    case Part::Pelvis: s.at = Vec3(rnd(-0.15f, 0.15f), rnd(-0.08f, 0.06f), 0.0f); break;
    case Part::Head:   s.at = Vec3(rnd(-0.05f, 0.05f), rnd(0.0f, 0.12f), 0.0f); break;
    case Part::UpperArmL: case Part::UpperArmR: s.at = Vec3(0, rnd(-0.24f, -0.05f), 0); break;
    case Part::ForearmL: case Part::ForearmR:   s.at = Vec3(0, rnd(-0.20f, -0.03f), 0); break;
    case Part::ThighL: case Part::ThighR:       s.at = Vec3(rnd(-0.03f, 0.03f), rnd(-0.24f, -0.05f), 0); break;
    default:                                    s.at = Vec3(0, rnd(-0.30f, -0.08f), 0); break;
    }
    return s;
}

static void flinch() {
    HumanRig meshRig;
    meshRig.build();
    SkinMeshData mesh;
    MeshBuilder::buildCharacter(meshRig, mesh);

    std::printf("\n== 8a. a fist: what moves, when, which way\n");
    const Blow fists[] = {
        { "jaw, from the right", BodyEventKind::Punch, Part::Head,  Vec3(0.055f, 0.03f, 0.085f), Vec3(-1.0f, 0.0f, -0.25f), 87.0f, 0 },
        { "face, a jab",         BodyEventKind::Punch, Part::Head,  Vec3(0.0f, 0.05f, 0.11f),   Vec3(0, 0, -1), 42.0f, 0 },
        { "stomach",             BodyEventKind::Punch, Part::Belly, Vec3(0.02f, 0.04f, 0.12f),  Vec3(0, 0, -1), 84.0f, 0 },
        { "right shoulder",      BodyEventKind::Punch, Part::Chest, Vec3(0.155f, 0.05f, 0.09f), Vec3(0, 0, -1), 84.0f, 0 },
        { "left upper arm",      BodyEventKind::Punch, Part::UpperArmL, Vec3(-0.06f, -0.12f, 0.02f), Vec3(1, 0, -0.2f), 60.0f, 0 },
    };
    for (const Blow& f : fists) {
        std::printf(" [%s]\n", f.name);
        Spread onset, along, late, peakTurn, peakFold, twist, over;
        for (int bi = 0; bi < 3; ++bi)
            for (int fi = 0; fi < 3; ++fi)
                for (uint32_t seed = 1; seed <= 12; ++seed) {
                    const float dt = kDt[fi];
                    Pair p;
                    p.init(bodies3()[bi], seed, (seed & 1) ? 0 : -1, dt, 1.0f + 0.07f * (float)seed);
                    const BodyEvent e = blowEvent(p.a, f);
                    p.a.react.hit(p.a.pose, e);
                    const Vec3 dir = normalize(e.impulse);
                    float tPart = 9.0f, tFar = 9.0f, dirAt = -1.0f, turn = 0.0f, fold = 0.0f, tw = 0.0f, t = 0.0f;
                    const Part last = f.part == Part::Head ? Part::Belly : Part::Head;
                    while (t < 1.2f) {
                        p.step(dt, (seed & 1) ? 0 : -1);
                        t += dt;
                        // The point that was hit, not the middle of the part: a
                        // jaw goes round before the head goes anywhere.
                        const Vec3 d = p.a.spot(f.part, f.at) - p.b.spot(f.part, f.at);
                        if (tPart > 8.0f && length(d) > 0.004f) { tPart = t; dirAt = dot(normalize(d), dir); }
                        if (tFar > 8.0f && length(p.diff(last)) > 0.004f) tFar = t;
                        turn = std::max(turn, p.turned(p.a.rig.head));
                        fold = std::max(fold, trunkFold(p));
                        const float yc = quatYawOf(p.a.pose.worldRot[(size_t)p.a.rig.chest]) - quatYawOf(p.b.pose.worldRot[(size_t)p.b.rig.chest]);
                        if (std::fabs(wrapPi(yc)) > std::fabs(tw)) tw = wrapPi(yc);
                    }
                    float rest = 0.0f;
                    while (t < 4.0f) { p.step(dt, (seed & 1) ? 0 : -1); t += dt; }
                    for (int k = 0; k < kPartCount; ++k) rest = std::max(rest, length(p.diff((Part)k)));
                    onset.add(tPart); along.add(dirAt); late.add(tFar - tPart);
                    peakTurn.add(turn); peakFold.add(fold); twist.add(tw); over.add(rest);
                }
        range(onset.worst(), 0.0, 0.050, "s until the place that was hit has moved 4 mm, the slowest");
        range(along.least(), 0.35, 1.01, "cosine between that and the blow, the worst");
        if (f.part == Part::Head) {
            range(late.at(0.0f), 0.0, 1.0, "s later the belly follows, the least");
            range(peakTurn.mean() * RAD2DEG, 14.0, 60.0, "deg the head turns, mean");
        }
        if (f.part == Part::Belly) range(peakFold.mean() * RAD2DEG, 25.0, 70.0, "deg the body folds forward, mean");
        if (f.at.x > 0.1f)         range(twist.mean() * RAD2DEG, 12.0, 45.0, "deg the chest turns, right shoulder back, mean");
        range(over.worst(), 0.0, 0.004, "m off the walk four seconds later, the worst part");
    }

    std::printf("\n== 8b. rounds: 9 mm and 5.56 all over the body, walking\n");
    Spread onset, comShift, palmOff, skinOff, footOff, soleOff, slower, jump, reachT, share;
    int hands = 0, noHand = 0;
    Spread byOn[kPartCount], byPalm[kPartCount], byJump[kPartCount];
    for (int bi = 0; bi < 3; ++bi)
        for (int fi = 0; fi < 3; ++fi)
            for (int k = 0; k < 40; ++k) {
                const float dt = kDt[fi];
                Pair p;
                p.init(bodies3()[bi], 100u + (uint32_t)k, 0, dt, 1.0f + rnd(0.0f, 0.9f));
                const Shot sh = randomShot();
                const float yaw = rnd(-PI, PI);
                Blow b{ "", BodyEventKind::Bullet, sh.part, sh.at, Vec3(std::sin(yaw), rnd(-0.1f, 0.1f), std::cos(yaw)),
                        14.0f, (k & 1) ? 520.0f : 1500.0f };
                BodyEvent e = blowEvent(p.a, b);
                e.point = e.point - normalize(e.impulse) * 0.30f;       // where a standing cylinder was entered
                p.a.react.hit(p.a.pose, e);
                const Vec3 dir = normalize(e.impulse);
                float tPart = 9.0f, t = 0.0f, com = 0.0f, held = -1.0f;
                Vec3 lastHand[2];
                bool haveLast = false;
                while (t < 3.0f) {
                    p.step(dt, 0);
                    t += dt;
                    const Vec3 d = p.a.spot(sh.part, sh.at) - p.b.spot(sh.part, sh.at);
                    if (tPart > 8.0f && length(d) > 0.004f) tPart = t;
                    if (t < 0.4f) {
                        Vec3 c;
                        for (int q = 0; q < kPartCount; ++q) c += p.diff((Part)q) * partMassShare((Part)q);
                        com = std::max(com, dot(Vec3(c.x, 0, c.z), normalizeSafe(Vec3(dir.x, 0, dir.z), Vec3(0, 0, 1))));
                    }
                    for (int s = 0; s < 2; ++s) {
                        // The feet stay where the walk put them, bone and sole.
                        footOff.add(length(p.a.pose.worldPos[(size_t)p.a.rig.foot[s]] - p.b.pose.worldPos[(size_t)p.b.rig.foot[s]]) *
                                    (p.b.loco.legDebug(s).swinging ? 0.0f : 1.0f));
                        const Vec3 h = p.a.pose.worldPos[(size_t)p.a.rig.hand[s]];
                        if (haveLast) { jump.add(length(h - lastHand[s]) / dt); byJump[(int)sh.part].add(length(h - lastHand[s]) / dt); }
                        lastHand[s] = h;
                        if (p.a.react.holding(s)) {
                            if (held < 0.0f) held = t;
                            Vec3 at, n;
                            p.a.react.woundAt(p.a.pose, p.a.react.woundOf(s), at, n);
                            const Vec3 palm = (p.a.pose.worldPos[(size_t)p.a.rig.hand[s]] + p.a.pose.worldPos[(size_t)p.a.rig.handEnd[s]]) * 0.5f;
                            palmOff.add(length(palm - at));
                            byPalm[(int)sh.part].add(length(palm - at));
                        }
                    }
                    haveLast = true;
                }
                onset.add(tPart);
                byOn[(int)sh.part].add(tPart);
                comShift.add(com);
                if (held > 0.0f) { ++hands; reachT.add(held); }
                else if (sh.part < Part::ShinL && sh.part != Part::Pelvis) ++noHand;
            }
    if (g_talk)
        for (int q = 0; q < kPartCount; ++q)
            if (!byOn[q].v.empty())
                std::printf("        %-11s onset %.3f  palm mean %.3f 98%% %.3f worst %.3f  hand %.1f m/s\n", partName((Part)q), byOn[q].worst(),
                            byPalm[q].mean(), byPalm[q].at(0.98f), byPalm[q].worst(), byJump[q].worst());
    range(onset.worst(), 0.0, 0.050, "s until the place that was hit has moved 4 mm, the slowest");
    range(comShift.at(0.98f), 0.0, 0.045, "m the whole body goes with the round (98 of 100)");
    range(footOff.worst(), 0.0, 0.002, "m a standing foot is off the walk's, the worst");
    range(palmOff.at(0.98f), 0.0, 0.05, "m from the palm to the wound (98 of 100)");
    range(palmOff.worst(), 0.0, 0.10, "m from the palm to the wound, the worst frame");
    range(reachT.mean(), 0.3, 1.2, "s until the hand is on it, mean");
    range((double)hands / (3 * 3 * 40), 0.60, 1.0, "share of all rounds with a hand on the wound");
    range(jump.worst(), 0.0, 9.0, "m/s, the fastest a hand ever goes");

    std::printf("\n== 8c. the mark is on the skin\n");
    for (int bi = 0; bi < 3; ++bi) {
        Walker w;
        w.init(bodies3()[bi], 5u);
        for (int i = 0; i < 90; ++i) w.step(1.0f / 60.0f, 0);
        std::vector<Mat4> bones;
        w.pose.skinningMatrices(meshRig.skel, w.rig.scale, bones);
        std::vector<Vec3> skin(mesh.verts.size());
        for (size_t i = 0; i < skin.size(); ++i) {
            const SkinVertex& v = mesh.verts[i];
            Vec3 q;
            for (int k = 0; k < 4; ++k) q += transformPoint(bones[std::min((size_t)v.bone[k], bones.size() - 1)], v.pos) * ((float)v.weight[k] / 255.0f);
            skin[i] = q;
        }
        Spread off;
        for (int k = 0; k < 120; ++k) {
            const Shot sh = randomShot();
            const float yaw = rnd(-PI, PI);
            const Vec3 d(std::sin(yaw), 0, std::cos(yaw));
            Vec3 at, n;
            skinPoint(w.rig, w.pose, sh.part, w.spot(sh.part, sh.at) - d * 0.30f, at, n);
            float best = 9.0f;
            for (size_t i = 0; i + 2 < mesh.idx.size(); i += 3) {
                const Vec3 c = (skin[mesh.idx[i]] + skin[mesh.idx[i + 1]] + skin[mesh.idx[i + 2]]) * (1.0f / 3.0f);
                best = std::min(best, length(c - at));
            }
            off.add(best);
        }
        skinOff.add(off.at(0.95f));
        std::printf("        %s: median %.3f, 95%% %.3f m\n", bodies3()[bi].name, off.at(0.5f), off.at(0.95f));
    }
    range(skinOff.worst(), 0.0, 0.035, "m from the mark to the nearest triangle of the drawn body");

    std::printf("\n== 8d. the same at any frame rate, different on everybody\n");
    {
        Spread rel;
        for (int bi = 0; bi < 3; ++bi)
            for (const Blow& f : fists) {
                float peak[3] = { 0, 0, 0 };
                for (int fi = 0; fi < 3; ++fi) {
                    Pair p;
                    p.init(bodies3()[bi], 7u, -1, kDt[fi], 2.0f);
                    p.a.react.hit(p.a.pose, blowEvent(p.a, f));
                    for (float t = 0; t < 1.2f; t += kDt[fi]) {
                        p.step(kDt[fi], -1);
                        peak[fi] = std::max(peak[fi], p.turned(f.part == Part::Head ? p.a.rig.head : p.a.rig.chest));
                    }
                }
                rel.add(std::max({ peak[0], peak[1], peak[2] }) / std::max(std::min({ peak[0], peak[1], peak[2] }), 1.0e-3f));
            }
        range(rel.worst(), 1.0, 1.15, "largest over smallest peak at 30, 60 and 144 fps");
        Spread fold, when;
        for (uint32_t seed = 1; seed <= 60; ++seed) {
            Pair p;
            p.init(bodies3()[1], seed, -1, kDt[1], 1.0f);
            p.a.react.hit(p.a.pose, blowEvent(p.a, fists[2]));
            float pk = 0.0f, tp = 0.0f;
            for (float t = 0; t < 1.5f; t += kDt[1]) {
                p.step(kDt[1], -1);
                const float f = trunkFold(p);
                if (f > pk) { pk = f; tp = t; }
            }
            fold.add(pk); when.add(tp);
        }
        range(fold.dev() / fold.mean(), 0.08, 0.35, "spread of the fold over sixty people, of its mean");
        range(when.dev(), 0.02, 0.25, "s, spread of when it is deepest");
    }

    std::printf("\n== 8e. a burst adds up and does not break anybody\n");
    {
        Spread one, three, limit;
        for (uint32_t seed = 1; seed <= 24; ++seed) {
            for (int n = 1; n <= 3; n += 2) {
                Pair p;
                p.init(bodies3()[1], seed, -1, kDt[1], 1.0f);
                const Blow b{ "", BodyEventKind::Bullet, Part::Belly, Vec3(0.05f, 0.05f, 0.12f), Vec3(0, 0, -1), 14.0f, 520.0f };
                float t = 0.0f, pk = 0.0f;
                int fired = 0;
                while (t < 1.6f) {
                    if (fired < n && t >= 0.09f * (float)fired) { p.a.react.hit(p.a.pose, blowEvent(p.a, b)); ++fired; }
                    p.step(kDt[1], -1);
                    t += kDt[1];
                    pk = std::max(pk, trunkFold(p));
                    for (int bn : { p.a.rig.spine1, p.a.rig.spine2, p.a.rig.chest, p.a.rig.neck, p.a.rig.head })
                        limit.add(2.0f * std::acos(clampf(std::fabs(p.a.pose.localRot[(size_t)bn].w), 0.0f, 1.0f)));
                }
                (n == 1 ? one : three).add(pk);
            }
        }
        range(three.mean() / one.mean(), 1.25, 2.6, "three rounds fold a body this much more than one");
        range(limit.worst() * RAD2DEG, 0.0, 46.0, "deg, the most any one joint of the spine or neck is bent");
    }

    std::printf("\n== 8f. and they walk on\n");
    {
        Spread hurt, leg, cost;
        for (int bi = 0; bi < 3; ++bi)
            for (uint32_t seed = 1; seed <= 8; ++seed)
                for (int l = 0; l < 2; ++l) {
                    Walker a, b;
                    a.init(bodies3()[bi], seed);
                    b.init(bodies3()[bi], seed);
                    for (int i = 0; i < 120; ++i) { a.step(kDt[1], 0, true); b.step(kDt[1], 0, true); }
                    const Vec3 from = a.ctrl.state().pos;
                    const Blow bl{ "", BodyEventKind::Bullet, l ? Part::ThighR : Part::Belly,
                                   l ? Vec3(0, -0.16f, 0.09f) : Vec3(0.07f, 0.04f, 0.12f), Vec3(0, 0, -1), 14.0f, 520.0f };
                    a.react.hit(a.pose, blowEvent(a, bl));
                    for (int i = 0; i < 300; ++i) { a.step(kDt[1], 0, true); b.step(kDt[1], 0, true); }
                    (l ? leg : hurt).add(length(a.ctrl.state().pos - from) / length(b.ctrl.state().pos - from));
                }
        range(hurt.mean(), 0.60, 0.95, "of the distance, five seconds with a hole in the side");
        range(leg.mean(), 0.40, 0.80, "... and in the leg");
    }
}

// ---------------------------------------------------------------------------
//  Row 8, the end of it: strength runs out, the body lies down and sleeps.
// ---------------------------------------------------------------------------
struct Fate {
    float down = 99.0f, asleep = 99.0f;     // s from the moment it started
    float rest = 0.0f;                      // the last time the body as a whole was going anywhere
    float hump = 0.0f, shift = 0.0f, deep = 0.0f, joint = 0.0f, headHit = 0.0f;
    float back = 0.0f;                      // how far the trunk leans back to the wall, rad
    bool  wall = false, tried = false;
    bool  sat = false;
    Part  who = Part::Pelvis;               // whose joint was forced furthest, and when
    float when = 0.0f;
    Part  busy = Part::Count;               // what was still moving at the end
    float v = 0.0f, w = 0.0f;
};
enum class Scene { SuddenStand, SuddenWalk, SuddenRun, FadeStand, FadeWalk, FadeRun, Wall, Kerb, Steps, Faint, Count };
static const char* const kSceneName[] = { "sudden, standing", "sudden, walking", "sudden, running", "fading, standing", "fading, walking",
                                          "fading, running", "a wall behind", "over a kerb", "down the steps", "fainting" };

static Fate runFate(Scene sc, const Person3& who, uint32_t seed, float dt, const Vec3& origin, float secs = 8.0f) {
    g_rng = seed * 2654435761u + (uint32_t)sc * 97u + 1u;
    for (int i = 0; i < 4; ++i) rnd(0, 1);
    BodyStage st;
    st.build(origin);
    st.phys.maxStepsPerFrame = 12;
    if (g_spin > 0.0f) st.phys.rigids().sleepSpin = g_spin;
    std::unique_ptr<Falling> f(new Falling);
    f->init(st, who, seed);
    const float warm = rnd(1.2f, 2.2f);
    const Blow belly{ "", BodyEventKind::Bullet, Part::Belly, Vec3(rnd(-0.1f, 0.1f), rnd(0.0f, 0.08f), 0.12f), Vec3(rnd(-0.6f, 0.6f), 0, -1), 14.0f, 520.0f };
    const Blow chest{ "", BodyEventKind::Bullet, Part::Chest, Vec3(rnd(-0.12f, 0.12f), rnd(-0.05f, 0.05f), 0.13f), Vec3(rnd(-0.6f, 0.6f), 0, -1), 14.0f, 520.0f };
    const Blow& b = (seed & 1) ? belly : chest;
    switch (sc) {
    case Scene::SuddenStand: f->walk(st.flat.at, 0, -1, dt, warm); f->die(Part::Head, 500.0f); break;
    case Scene::SuddenWalk:  f->walk(st.flat.at, 0, 0, dt, warm);  f->die(Part::Head, 500.0f); break;
    case Scene::SuddenRun:   f->walk(st.flat.at, 0, 2, dt, warm);  f->die(Part::Head, 500.0f); break;
    case Scene::FadeStand:   f->walk(st.flat.at, 0, -1, dt, warm); f->shoot(b); break;
    case Scene::FadeWalk:    f->walk(st.flat.at, 0, 0, dt, warm);  f->shoot(b); break;
    case Scene::FadeRun:     f->walk(st.flat.at, 0, 2, dt, warm);  f->shoot(b); break;
    case Scene::Wall:        f->walk(st.wall.at + Vec3(rnd(-1.0f, 1.0f), 0, BodyStage::kWallZ - rnd(0.20f, 0.50f)), PI + rnd(-0.4f, 0.4f), -1, dt, warm); f->shoot(b); break;
    case Scene::Kerb:        f->walk(st.kerb.at + Vec3(0, 0, rnd(0.3f, 0.8f)), rnd(-0.5f, 0.5f), 0, dt, warm); f->shoot(b); break;
    case Scene::Steps:       f->walk(st.stepsTop.at + Vec3(0, 0, rnd(-0.1f, 0.35f)), rnd(-0.5f, 0.5f), 0, dt, warm); f->shoot(b); break;
    default:                 f->walk(st.flat.at, 0, -1, dt, warm); f->faint(); break;
    }
    Fate r;
    const Vec3 com0 = f->body.sense().com;
    float low = 1.0f;
    while (f->t < secs) {
        f->step();
        const BodySense& s = f->body.sense();
        if (f->col.down() && r.down > 90.0f) r.down = f->t;
        if (length(s.comVel) > 0.35f) r.rest = f->t;
        const float l = f->col.strength(Part::ShinL);
        low = std::min(low, l);
        if (l > low + 0.10f) r.tried = true;
        r.headHit = std::max(r.headHit, s.at(Part::Head).touching ? s.at(Part::Head).hitSpeed : 0.0f);
        if (g_probe) g_probe(*f);
        if (g_trace) {
            static Vec3 last[kPartCount];
            static float at = 0.0f, peak[kPartCount];
            for (int p = 0; p < kPartCount; ++p) peak[p] = std::max(peak[p], length(s.part[p].vel));
            if (f->t - at > 0.4f) {
                std::printf("%5.2f %s%s ", f->t, f->col.down() ? "down " : "", f->col.spent() ? "spent" : "");
                for (int p = 0; p < kPartCount; ++p) {
                    const float m = length(s.part[p].pos - last[p]);
                    if (m > 0.004f || peak[p] > 0.10f) std::printf(" %s %.0fmm/%.2f", partName((Part)p), m * 1000.0f, peak[p]);
                    last[p] = s.part[p].pos;
                    peak[p] = 0.0f;
                }
                std::printf("\n");
                at = f->t;
            }
        }
        if (f->body.asleep()) { r.asleep = f->t; break; }
    }
    const BodySense& s = f->body.sense();
    r.hump = (s.at(Part::Pelvis).pos.y - s.groundY) / f->w.rig.scale;
    r.shift = length(Vec3(s.com.x - com0.x, 0, s.com.z - com0.z));
    r.wall = f->col.onWall();
    r.sat = s.up.y > 0.55f;
    r.back = std::asin(clampf(s.up.z, -1.0f, 1.0f));
    for (int p = 0; p < kPartCount; ++p) {
        const float v = length(s.part[p].vel), w = length(s.part[p].spin);
        if (std::max(v / 0.05f, w / 0.08f) > std::max(r.v / 0.05f, r.w / 0.08f)) { r.busy = (Part)p; r.v = v; r.w = w; }
    }
    r.deep = f->deepest;
    r.joint = f->joint;
    r.who = f->jointWho;
    r.when = f->jointWhen;
    return r;
}

static void collapse() {
    std::printf("\n== 8g. strength runs out: three bodies, 30/60/144 fps, eight people each\n");
    Spread lean, rest, sudden, fade, deep, joint, hump, moved, strayed;
    int tries = 0, fades = 0, sat = 0, walls = 0, never = 0, all = 0;
    std::vector<Fate> got((size_t)Scene::Count * 72);
    eachOf((int)got.size(), [&](int i) {
        const int k = i % 8, fi = i / 8 % 3, bi = i / 24 % 3;
        got[(size_t)i] = runFate((Scene)(i / 72), bodies3()[bi], 1000u + 77u * (uint32_t)k + (uint32_t)(bi * 3 + fi), kDt[fi], Vec3(), 9.0f);
    });
    for (int sc = 0; sc < (int)Scene::Count; ++sc) {
        Spread d, a, h, dp, jt;
        for (int bi = 0; bi < 3; ++bi)
            for (int fi = 0; fi < 3; ++fi)
                for (uint32_t k = 0; k < 8; ++k) {
                    const Fate& r = got[(size_t)(sc * 72 + bi * 24 + fi * 8) + k];
                    ++all;
                    d.add(r.down);
                    // Down the steps the trunk is down long before it has stopped.
                    const float from = sc == (int)Scene::Steps ? std::max(r.down, r.rest) : r.down;
                    a.add(r.asleep - from);
                    h.add(r.hump);
                    if (g_talk && r.joint > 0.25f) std::printf("        forced: %s body %d fps %d k %u  %s %.2f rad at %.2f\n", kSceneName[sc], bi, fi, k, partName(r.who), r.joint, r.when);
                    if (g_talk && r.deep > 0.02f) std::printf("        deep: %s body %d fps %d k %u  %.3f\n", kSceneName[sc], bi, fi, k, r.deep);
                    dp.add(r.deep);
                    jt.add(r.joint);
                    if (r.asleep > 90.0f || r.down > 90.0f) { ++never; if (g_talk) std::printf("        never: %s body %d fps %d k %u down %.2f  %s %.3f m/s %.3f rad/s hips %.2f joint %.2f\n", kSceneName[sc], bi, fi, k, r.down, partName(r.busy), r.v, r.w, r.hump, r.joint); }
                    rest.add(std::min(r.asleep - from, 9.0f));
                    deep.add(r.deep);
                    joint.add(r.joint);
                    if (sc == (int)Scene::SuddenStand) { sudden.add(r.down); }
                    if (sc == (int)Scene::FadeStand) { fade.add(r.down); strayed.add(r.shift); }
                    if (sc == (int)Scene::FadeStand || sc == (int)Scene::FadeWalk) { ++fades; if (r.tried) ++tries; }
                    if (sc == (int)Scene::Wall) { ++walls; if (r.sat) ++sat; lean.add(r.back); }
                    if (sc <= (int)Scene::FadeRun) hump.add(r.hump);
                }
        std::printf("        %-18s down %.2f (%.2f..%.2f)   asleep after it %.2f, 95%% %.2f, worst %.2f   hips %.2f, 95%% %.2f  deep %.3f joint %.2f %.2f\n", kSceneName[sc],
                    d.mean(), d.least(), d.worst(), a.mean(), a.at(0.95f), a.worst(), h.mean(), h.at(0.95f), dp.worst(), jt.at(0.9f), jt.worst());
    }
    range(never, 0, 0, "bodies that never went to sleep");
    range(rest.at(0.95f), 0.0, 3.0, "s from down (the steps: from stopping) to asleep, 95 of 100");
    range(rest.worst(), 0.0, 4.0, "... the slowest");
    range(sudden.mean(), 0.35, 1.0, "s until a sudden one is down, standing, mean");
    range(fade.least(), 0.6, 1.4, "s until a fading one is down, standing, the first");
    range(fade.worst(), 1.2, 2.6, "... and the last");
    range((double)tries / fades, 0.75, 1.0, "share of fading ones whose knees try once more");
    range(strayed.at(0.95f), 0.0, 1.1, "m a standing one's middle ends up from where they were shot");
    range((double)sat / walls, 0.55, 1.0, "share with a wall behind them that end sitting against it");
    if (g_talk) std::printf("        their backs lean towards the wall by %.2f rad, half of them (%.2f .. %.2f)\n", lean.at(0.5f), lean.at(0.1f), lean.at(0.9f));
    range(hump.at(0.95f), 0.0, 0.26, "m the hips lie above the ground, on the flat (95 of 100)");
    range(deep.at(0.98f), 0.0, 0.02, "m into the ground (98 of 100)");
    range(deep.worst(), 0.0, 0.04, "... the worst");
    range(joint.at(0.90f), 0.0, 0.30, "rad past a joint's limit (90 of 100; a wrist landed on)");
}

// ---------------------------------------------------------------------------
//  Row 9: a car.
// ---------------------------------------------------------------------------
struct Crash {
    float leg = -1, head = -1, headV = 0, thrown = 0, lost = 0, joint = 0, deep = 0, inCar = 0, part = 0, partCar = 0, top = 0, high = 0, legsUp = 0;
    float palm = 0, spin = 0, press = 0, moved = 0, rest = 99.0f, legE = 0, headE = 0, upright = 1.0f;
    CarPart legOn = CarPart::Count, headOn = CarPart::Count;
    bool  sane = true, down = false, touched = false, fold = false;
    Part  jointWho = Part::Pelvis, fastWho = Part::Pelvis;
    float fastWhen = 0;
    std::string trail;
};
static Crash runCrash(Road rd, const Person3& who, uint32_t seed, float dt, const Vec3& origin, float secs) {
    BodyStage st;
    float warm = 1.6f;
    const Street s = roadCase(rd, seed, st, warm);
    st.build(origin);
    std::unique_ptr<Struck> k(new Struck);
    k->init(st, who, seed);
    k->setup(s, dt, warm);
    Crash r;
    float still = 0.0f;
    while (k->t < secs) {
        k->step();
        if (k->since < 0.0f) continue;
        const BodySense& b = k->body.sense();
        if (b.at(Part::Chest).pos.y - b.groundY < 0.55f * k->w.rig.scale) r.down = true;
        r.upright = std::min(r.upright, b.up.y);
        still = length(b.comVel) < 0.20f ? still + dt : 0.0f;
        if (still > 0.4f && k->since > 0.8f) { r.rest = k->since; break; }
    }
    r.touched = k->since >= 0.0f;
    r.leg = k->legAfter(); r.legOn = k->legOn;
    r.head = k->headAfter(); r.headOn = k->headOn; r.headV = k->headV;
    r.thrown = k->thrown();
    r.lost = k->carLost / k->carV0;
    r.joint = k->joint; r.jointWho = k->jointWho;
    r.deep = k->deepest; r.inCar = k->inCar; r.part = k->worstPart; r.partCar = k->fastCar; r.top = k->top; r.high = k->high;
    r.legsUp = k->legsUp / k->w.rig.scale;
    r.palm = k->palmT; r.spin = k->spin; r.press = k->press;
    r.sane = k->sane;
    r.fastWho = k->fastWho; r.fastWhen = k->fastWhen;
    r.fold = k->car.mirrorFolded(0) || k->car.mirrorFolded(1);
    r.trail = k->trail;
    for (const BodyHitImpact& b : k->blows) {
        if (b.part >= Part::ThighL) r.legE = std::max(r.legE, b.energy);
        if (b.part == Part::Head) r.headE = std::max(r.headE, b.energy);
    }
    return r;
}

static void crashes(const Vec3& origin, int seeds) {

    const int kRoads = (int)Road::Count, n = kRoads * 9 * seeds;
    std::vector<Crash> all((size_t)n);
    eachOf(n, [&](int i) {
        const int rd = i / (9 * seeds), body = (i / (3 * seeds)) % 3, fi = (i / seeds) % 3, k = i % seeds;
        const Road road = (Road)rd;
        all[(size_t)i] = runCrash(road, bodies3()[body], roadSeed(body, k), kDt[fi], origin,
                                  road == Road::Ten || road == Road::Wall ? 4.5f : 7.5f);
    });
    int insane = 0;
    Spread joint, deep, inCar, part;
    for (int rd = 0; rd < kRoads; ++rd) {
        Spread leg, head, headV, thrown, lost, up, palm, spin, press, high, top, legE, headE, perFps[3];
        int bumper = 0, onFront = 0, down = 0, hit = 0, palmed = 0, folded = 0, headed = 0;
        for (int i = rd * 9 * seeds; i < (rd + 1) * 9 * seeds; ++i) {
            const Crash& c = all[(size_t)i];
            if (!c.sane) ++insane;
            if (!c.touched) continue;
            ++hit;
            if (c.legOn == CarPart::Bumper && c.leg < 0.012f) ++bumper;
            if (c.head >= 0.0f) { ++headed; head.add(c.head); headV.add(c.headV); if (c.headOn == CarPart::Bonnet || c.headOn == CarPart::Windscreen) ++onFront; }
            if (c.down) ++down;
            if (c.palm > 0.05f) ++palmed;
            if (c.fold) ++folded;
            if (g_talk && c.part > 30.0f) std::printf("        fast: %s body %d fps %d k %d  %s %.1f m/s at %.3f\n", kRoadName[rd], (i / (3 * seeds)) % 3, (i / seeds) % 3, i % seeds, partName(c.fastWho), c.part, c.fastWhen);
            thrown.add(c.thrown); lost.add(c.lost); up.add(c.legsUp); palm.add(c.palm); spin.add(c.spin); press.add(c.press);
            high.add(c.high); top.add(c.top); legE.add(c.legE); headE.add(c.headE);
            perFps[(i / seeds) % 3].add(c.thrown);
            joint.add(c.joint); deep.add(c.deep); part.add(c.partCar / (rd == (int)Road::Ten || rd == (int)Road::Wall ? 3.0f : 12.0f));
            if (rd != (int)Road::Wall) inCar.add(c.inCar);
            if (g_talk && ((rd < 2 && (c.head > 0.16f || c.thrown < (rd ? 11.0f : 7.0f) || c.thrown > (rd ? 20.0f : 15.0f))) || (rd == 2 && c.down)))
                std::printf("        out: %s body %d fps %d k %d  head %.3f %s  thrown %.1f  %s\n", kRoadName[rd], (i / (3 * seeds)) % 3, (i / seeds) % 3, i % seeds, c.head, carPartName(c.headOn), c.thrown, c.trail.c_str());
        }
        if (g_talk || origin.x == 0.0f)
            std::printf("  %-15s head %.3f (%.3f..%.3f) at %4.1f m/s  thrown %5.1f (%.1f..%.1f)  car lost %.1f%% (%.1f..%.1f)  legs over chest %.2f, 90%% %.2f  spin %.1f  high %.2f  press %.0f kN  leg %.0f J head %.0f J\n",
                        kRoadName[rd], head.at(0.5f), head.at(0.05f), head.at(0.95f), headV.at(0.5f), thrown.at(0.5f), thrown.at(0.05f), thrown.at(0.95f),
                        100 * lost.at(0.5f), 100 * lost.at(0.05f), 100 * lost.at(0.95f), up.at(0.5f), up.at(0.9f), spin.at(0.5f), high.at(0.9f), press.at(0.95f) / 1000.0f, legE.at(0.5f), headE.at(0.5f));
        const float N = (float)std::max(hit, 1);
        range(hit / (9.0 * seeds), 1.0, 1.0, (std::string(kRoadName[rd]) + ": share the car met at all").c_str());
        switch ((Road)rd) {
        case Road::Forty:
        case Road::Fifty: {
            const bool forty = rd == 0;
            range(bumper / N, 0.97, 1.0, "  share whose leg is the first thing hit, by the bumper");
            range(onFront / N, 0.95, 1.0, "  share whose head meets the bonnet or the windscreen");
            range(head.at(0.05f), forty ? 0.08 : 0.06, 0.16, "  s from the bumper to the head, the first (5 of 100)");
            range(head.at(0.95f), 0.08, forty ? 0.16 : 0.15, "  ... and the last (95 of 100)");
            range(thrown.at(0.05f), forty ? 7.0 : 11.0, 30.0, "  m thrown, the shortest (5 of 100)");
            range(thrown.at(0.95f), 0.0, forty ? 15.0 : 20.0, "  ... and the longest (95 of 100)");
            range(100 * lost.at(0.02f), 3.0, 8.0, "  % of its speed the car lost, the least");
            range(100 * lost.at(0.98f), 3.0, 8.0, "  ... and the most");
            range(std::max(std::fabs(perFps[0].at(0.5f) - perFps[1].at(0.5f)), std::fabs(perFps[2].at(0.5f) - perFps[1].at(0.5f))) / perFps[1].at(0.5f), 0.0, 0.15, "  difference between 30, 60 and 144 fps, share of the throw");
            break;
        }
        case Road::Ten:
            range(1.0 - down / N, 1.0, 1.0, "  share that stays on its feet");
            range(palmed / N, 0.75, 1.0, "  share with a palm on the bonnet");
            range(thrown.at(0.95f), 0.1, 2.0, "  m they were walked along (95 of 100)");
            break;
        case Road::Mirror:
            range(folded / N, 0.90, 1.0, "  share whose mirror folds");
            range(spin.at(0.5f), 1.2, 14.0, "  rad/s the trunk is turned, half of them");
            range(100 * lost.at(0.95f), 0.0, 1.0, "  % of its speed the car lost");
            break;
        case Road::Wall:
            range(press.at(0.95f) / 1000.0, 1.0, 45.0, "  kN between the car and the wall (95 of 100)");
            range(top.at(1.0f), 0.0, 5.0, "  m/s the fastest of them was thrown out with");
            break;
        default:
            range(onFront / N, 0.90, 1.0, "  share whose head meets the bonnet or the windscreen");
            break;
        }
    }
    range(insane, 0, 0, "bodies that stopped being numbers");
    range(joint.at(0.95f), 0.0, 0.60, "rad past a joint's limit (95 of 100)");
    range(deep.at(0.98f), 0.0, 0.04, "m into the ground (98 of 100)");
    range(inCar.at(0.95f), 0.0, 0.10, "m the middle of a part gets into the car (95 of 100)");
    range(part.at(0.95f), 0.0, 3.0, "fastest part while the car has them, against its speed (95 of 100)");
}
static void cars() {
    std::printf("\n== 9. a car: three bodies, 30/60/144 fps, twelve people each\n");
    crashes(Vec3(), 12);
}

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "all";
    for (int i = 1; i < argc; ++i) {
        g_talk = g_talk || !std::strcmp(argv[i], "-v");
        if (!std::strcmp(argv[i], "-spin") && i + 1 < argc) g_spin = (float)std::atof(argv[i + 1]);
    }
    const auto want = [&](const char* s) { return what == "all" || what == s; };
    if (want("flinch")) flinch();
    if (want("collapse")) collapse();
    if (want("car")) cars();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
