// =============================================================================
//  touch_fist.cpp - is a punch a fist on somebody's skin?
//
//  Row by row what docs/touch/PLAN.md section 6 asks of a fight, measured on the
//  capsules of the finished pose: a counted hit has the knuckles within 2 cm of
//  the skin, nothing is counted in the air, no fist is more than 2 cm inside
//  anybody, a covered man is hit on the arm. Three heights, three frame rates,
//  two people and six.
//
//    touch_fist.exe [-v] [-noreact] [open|covered|aside|two|six|cost ...]      no names = all
//
//  Build: node tools\phys\ctest.js touch_fist --wx --dir build_touch_fist
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\touch_fist.cpp
//       src\touch\Fist.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp
//       src\body\BodyTypes.cpp src\body\HitReact.cpp
//       src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//       /Fobuild\tobj\ /Fe:build\touch_fist.exe
// =============================================================================
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <thread>
#include "touch_fist_bout.h"

using namespace pm;

static int g_fail = 0;
static bool g_talk = false;
static void range(double v, double lo, double hi, const char* what) {
    const bool ok = v >= lo && v <= hi;
    std::printf("  %s  %-64s %9.4f   [%g .. %g]\n", ok ? "ok  " : "FAIL", what, v, lo, hi);
    if (!ok) ++g_fail;
}
static void eachOf(int n, const std::function<void(int)>& f) {
    std::atomic<int> next(0);
    std::vector<std::thread> th;
    for (int i = 0; i < 6; ++i) th.emplace_back([&] { for (int k; (k = next++) < n;) f(k); });
    for (std::thread& t : th) t.join();
}
static const char* kName[3] = { "jab", "cross", "hook" };

// The deepest any raised fist of `a` is in anybody, and the forearm behind it.
static void inside(const Bout& w, int a, float& fist, float& fore) {
    const Melee& m = w.sc[a].fists;
    if (w.sc[a].fall.active() || !(m.busy() || m.guardWeight() > 0.05f)) return;
    for (int j = 0; j < w.sc.count(); ++j) {
        if (j == a) continue;
        for (int h = 0; h < 2; ++h) {
            const TouchCap& c = w.sc[a].shape.at(sided(Part::HandL, h));
            fist = std::max(fist, touchBall(w.sc[j].shape, c.b, c.r).depth);
            const TouchCap& e = w.sc[a].shape.at(sided(Part::ForearmL, h));
            for (float t : { 0.25f, 0.5f, 0.75f, 1.0f })
                fore = std::max(fore, touchBall(w.sc[j].shape, lerp(e.a, e.b, t), e.r).depth);
        }
    }
}

struct One {
    bool thrown = false, hit = false, guarded = false;
    PunchKind kind = PunchKind::Jab;
    Part  part = Part::Chest, aimed = Part::Chest;
    float J = 0, speed = 0, gap = 0, deep = -1, fore = -1, closest = 9, headTurn = 0;
    int   hits = 0;
};

static One single(PunchKind k, float hMe, float hHim, float dist, float off, float dt, bool cover,
                  float across = 0.0f, uint32_t seed = 1u, int hand = 1) {
    Bout w;
    w.sc.dt = dt;
    w.add(hMe, Vec3(0, 0, 0), 0.0f, 0.0f, seed);
    w.add(hHim, Vec3(off, 0, dist), PI, 0.0f, seed + 9u);
    w.b[0]->foe = 1; w.b[1]->foe = 0; w.b[1]->cover = cover;
    if (hand == 0) { w.sc[0].fists.punch(1, PunchKind::Jab); }
    for (float t = 0; t < 0.9f; t += dt) w.step();
    One o;
    o.kind = k;
    // Running past, thrown as they come by.
    if (across != 0.0f) {
        w.sc.parting = TouchParting::None;
        w.b[0]->foe = 1; w.b[1]->foe = -1;
        w.sc[1].ctrl.setAimLock(false, 0.0f);
        w.sc[1].ctrl.teleport(Vec3(across > 0.0f ? -4.0f : 4.0f, 0, dist));
        for (int i = 0; i < 2000 && w.sc[1].pos().x * across < off; ++i) { w.sc[1].walk(Vec3(across > 0.0f ? 1.0f : -1.0f, 0, 0), 2); w.step(); }
    }
    o.thrown = w.throwAt(0, k);
    if (!o.thrown) return o;
    o.kind = w.sc[0].fists.kindOf(hand);
    o.aimed = w.b[0]->st.part;
    const Vec3 face0 = rotate(w.sc[1].pose.worldRot[(size_t)w.sc[1].rig.head], Vec3(0, 0, 1));
    for (float t = 0; t < 0.9f; t += dt) {
        w.step();
        const TouchCap& c = w.sc[0].shape.at(sided(Part::HandL, hand));
        const float d = -touchBall(w.sc[1].shape, c.b, c.r).depth;
        o.closest = std::min(o.closest, d);
        inside(w, 0, o.deep, o.fore);
        for (const FistHit& h : w.hits) {
            if (h.by != 0) continue;
            if (!o.hit) { o.hit = true; o.part = h.part; o.J = h.impulse; o.speed = h.speed; o.gap = d; o.guarded = h.guarded; }
            ++o.hits;
        }
        const Vec3 face = rotate(w.sc[1].pose.worldRot[(size_t)w.sc[1].rig.head], Vec3(0, 0, 1));
        o.headTurn = std::max(o.headTurn, std::acos(clampf(dot(face, face0), -1.0f, 1.0f)) * RAD2DEG);
    }
    return o;
}

static const float kH[3] = { 1.55f, 1.79f, 1.96f };

static void testSingles(bool cover) {
    std::printf(cover ? "[2] the same against somebody who is covered\n"
                      : "[1] one punch at somebody who stands there: 3 x 3 heights, 30/60/144 fps\n");
    struct Case { PunchKind k; float a, b, d, off, dt; uint32_t seed; int hand; One o; };
    std::vector<Case> cs;
    for (int k = 0; k < 3; ++k) for (float a : kH) for (float b : kH) for (float d : { 0.50f, 0.60f, 0.70f, 0.80f })
        for (float off : { 0.0f, 0.12f }) for (float fps : { 30.0f, 60.0f, 144.0f }) for (uint32_t s : { 1u, 2u }) for (int hand : { 0, 1 })
            cs.push_back({ (PunchKind)k, a, b, d, off, 1.0f / fps, s, hand, One() });
    eachOf((int)cs.size(), [&](int i) { Case& c = cs[(size_t)i];
        c.o = single(c.k, c.a, c.b, c.d, c.off, c.dt, cover, 0.0f, c.seed, c.hand); });
    for (int k = 0; k < 3; ++k) {
        int thrown = 0, hit = 0, guarded = 0, twice = 0, parts[kPartCount] = {}, onAim = 0;
        float J = 0, v = 0, gap = -9, deep = -9, fore = -9, turn = 0;
        std::map<int, std::pair<int, int>> byDist;
        for (const Case& c : cs) {
            if (!c.o.thrown || (int)c.o.kind != k) continue;
            ++thrown;
            auto& bd = byDist[(int)(c.d * 100 + 0.5f)];
            ++bd.first;
            deep = std::max(deep, c.o.deep);
            if (g_talk && (c.o.deep > 0.02f || !c.o.hit))
                std::printf("    %s %.2f on %.2f at %.2f off %.2f dt %.4f hand %d aim %s: %s closest %+.3f deep %+.3f fore %+.3f\n",
                            kName[k], c.a, c.b, c.d, c.off, c.dt, c.hand, partName(c.o.aimed), c.o.hit ? partName(c.o.part) : "MISS", c.o.closest, c.o.deep, c.o.fore);
            if (!c.o.hit) continue;
            ++hit; ++bd.second;
            fore = std::max(fore, c.o.fore);
            if (c.o.hits > 1) ++twice;
            if (c.o.guarded) ++guarded;
            ++parts[(int)c.o.part];
            if (c.o.part == c.o.aimed) ++onAim;
            J += c.o.J; v += c.o.speed; gap = std::max(gap, std::fabs(c.o.gap)); turn += c.o.headTurn;
        }
        const float n = (float)std::max(hit, 1);
        std::printf("  %-5s thrown %3d, landed %3d, on what was aimed at %3d, on the arm of a covered man %3d; %.0f Ns at %.1f m/s, head turned %.0f deg\n        by distance:",
                    kName[k], thrown, hit, onAim, guarded, J / n, v / n, turn / n);
        for (auto& d : byDist) std::printf(" %d cm %d/%d", d.first, d.second.second, d.second.first);
        std::printf("\n        on:");
        for (int p = 0; p < kPartCount; ++p) if (parts[p]) std::printf(" %s %d", partName((Part)p), parts[p]);
        std::printf("; forearm inside %.3f m at worst\n", fore);
        char s[96];
        std::snprintf(s, sizeof s, "%s: thrown because it reaches, so it lands, share", kName[k]);
        range((double)hit / std::max(thrown, 1), 0.97, 1.0, s);
        std::snprintf(s, sizeof s, "%s: knuckles to skin at the hit, worst, m", kName[k]);
        range(gap, 0.0, 0.02, s);
        std::snprintf(s, sizeof s, "%s: the fist is never deeper than, m", kName[k]);
        range(deep, -1.0, 0.02, s);
        std::snprintf(s, sizeof s, "%s: counted twice", kName[k]);
        range(twice, 0, 0, s);
        if (cover) {
            std::snprintf(s, sizeof s, "%s: lands on the covering arm, share", kName[k]);
            range((double)guarded / n, 0.90, 1.0, s);
        }
    }
}

static void testAside() {
    std::printf("[3] somebody who runs past\n");
    int thrown = 0, hit = 0; float gap = 0, deep = -9, closest = 9;
    for (int k = 0; k < 3; ++k) for (float d : { 0.55f, 0.70f }) for (float off : { -0.3f, 0.0f, 0.2f }) for (float x : { -1.0f, 1.0f }) for (uint32_t s : { 1u, 2u }) {
        const One o = single((PunchKind)k, 1.79f, 1.79f, d, off, 1.0f / 60.0f, false, x, s);
        if (!o.thrown) continue;
        ++thrown; deep = std::max(deep, o.deep);
        if (!o.hit) closest = std::min(closest, o.closest);
        if (o.hit) { ++hit; gap = std::max(gap, std::fabs(o.gap)); }
    }
    std::printf("  thrown %d, landed %d; the nearest of the misses passed %.3f m from the skin\n", thrown, hit, closest);
    range((double)hit / std::max(thrown, 1), 0.0, 0.7, "it can be missed: landed, share");
    range(gap, 0.0, 0.02, "what counted was on the skin, m");
    range(deep, -1.0, 0.02, "the fist is never deeper than, m");
}

struct Tally {
    int over = 0, thrown = 0, hit = 0, guarded = 0, frames = 0, standing = 0, inRange = 0, kinds[3] = {}, parts[kPartCount] = {};
    float gap = 0, deep = -9, fore = -9, J = 0, facing = 0, seconds = 0, apart = 0, core = -9, jump = 0;
};
static Tally bout(int n, float dt, uint32_t seed, float seconds) {
    Tally t;
    Bout w;
    w.sc.dt = dt;
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / (float)n;
        w.add(kH[(i + seed) % 3], Vec3(std::sin(a), 0, std::cos(a)) * (n == 2 ? 0.9f : 1.5f), a + PI, 0.0f, seed);
    }
    for (int i = 0; i < n; ++i) { w.b[(size_t)i]->foe = i ^ 1; w.b[(size_t)i]->brain = true; w.b[(size_t)i]->wait = 0.4f + 0.2f * (float)i; }
    for (float s = 0; s < seconds; s += dt) {
        w.step();
        ++t.frames;
        for (int i = 0; i < n; ++i) {
            Boxer& x = *w.b[(size_t)i];
            if (x.health <= 25.0f) x.health = 100.0f;       // a new round
            float now = -9.0f;
            inside(w, i, now, t.fore);
            t.deep = std::max(t.deep, now);
            if (now > 0.02f) ++t.over;
            if (g_talk && now > 0.02f)
                for (int j = 0; j < n; ++j) for (int h = 0; h < 2 && j != i; ++h) {
                    const TouchCap& c = w.sc[i].shape.at(sided(Part::HandL, h));
                    const TouchContact q = touchBall(w.sc[j].shape, c.b, c.r);
                    if (q.depth > 0.02f) std::printf("    %.0f fps t %.2f %d on %d hand %d phase %d kind %d %+.3f in %s, foe fall %d phases %d %d, apart %.2f, hits %d\n", 1.0f / dt, s, i, j, h,
                        (int)w.sc[i].fists.phase(h), (int)w.sc[i].fists.kindOf(h), q.depth, partName(q.b), w.sc[j].fall.active(), (int)w.sc[j].fists.phase(0), (int)w.sc[j].fists.phase(1), lengthXZ(w.sc[i].pos() - w.sc[j].pos()), (int)w.hits.size());
                }
            if (!w.sc[i].fall.active() && !w.sc[i ^ 1].fall.active()) {
                ++t.standing;
                const Vec3 d = w.sc[i ^ 1].pos() - w.sc[i].pos();
                const float yaw = w.yaw(i);
                if (dot(normalizeSafe(Vec3(d.x, 0, d.z), Vec3(0, 0, 1)), Vec3(std::sin(yaw), 0, std::cos(yaw))) > 0.94f) t.facing += 1.0f;
                t.apart += lengthXZ(d);
                t.core = std::max(t.core, w.sc.nearestCore(i, i ^ 1).depth);
            }
        }
        for (const FistHit& h : w.hits) {
            ++t.hit; t.J += h.impulse; ++t.kinds[(int)h.kind]; ++t.parts[(int)h.part];
            if (h.guarded) ++t.guarded;
            const TouchCap& c = w.sc[h.by].shape.at(sided(Part::HandL, h.hand));
            t.gap = std::max(t.gap, std::fabs(touchBall(w.sc[h.who].shape, c.b, c.r).depth));
        }
    }
    t.thrown = w.thrown;
    t.seconds = seconds;
    return t;
}
static void testBouts(int n, int seeds) {
    std::printf("[%d] %d people left to it, %d fights of 20 s\n", n == 2 ? 4 : 5, n, seeds * 3);
    std::vector<Tally> r((size_t)(seeds * 3));
    eachOf((int)r.size(), [&](int i) {
        const float fps[3] = { 30.0f, 60.0f, 144.0f };
        r[(size_t)i] = bout(n, 1.0f / fps[i % 3], 1u + (uint32_t)(i / 3), 20.0f); });
    for (int f = 0; f < 3; ++f) {
        Tally t;
        for (size_t i = (size_t)f; i < r.size(); i += 3) {
            const Tally& q = r[i];
            t.thrown += q.thrown; t.hit += q.hit; t.guarded += q.guarded; t.over += q.over; t.standing += q.standing;
            t.J += q.J; t.facing += q.facing; t.apart += q.apart; t.seconds += q.seconds;
            for (int k = 0; k < 3; ++k) t.kinds[k] += q.kinds[k];
            for (int k = 0; k < kPartCount; ++k) t.parts[k] += q.parts[k];
            t.gap = std::max(t.gap, q.gap); t.deep = std::max(t.deep, q.deep);
            t.fore = std::max(t.fore, q.fore); t.core = std::max(t.core, q.core);
        }
        const float h = (float)std::max(t.hit, 1), s = (float)std::max(t.standing, 1);
        std::printf("  %s fps: thrown %d, landed %d (jab %d cross %d hook %d), on the guard %d, %.0f Ns, %.2f m apart, torsos %.3f, forearm %.3f, %d frames over 2 cm\n        on:",
                    f == 0 ? "30" : f == 1 ? "60" : "144", t.thrown, t.hit, t.kinds[0], t.kinds[1], t.kinds[2], t.guarded, t.J / h, t.apart / s, t.core, t.fore, t.over);
        for (int p = 0; p < kPartCount; ++p) if (t.parts[p]) std::printf(" %s %d", partName((Part)p), t.parts[p]);
        std::printf("\n");
        range(t.gap, 0.0, 0.02, "knuckles to skin at a counted hit, worst, m");
        range(t.deep, -1.0, 0.02, "the fist is never deeper than, m");
        range((double)t.hit / std::max(t.thrown, 1), 0.60, 1.0, "of the punches thrown land, share");
        range(t.facing / s, 0.95, 1.0, "of the time on their feet they face each other, share");
        range(60.0 * t.hit / (t.seconds * (float)(n / 2)), 12.0, 200.0, "hits a minute in a pair");
    }
}

static void testCost() {
    std::printf("[6] cost\n");
    Bout w;
    for (int i = 0; i < 20; ++i) {
        const float a = (float)(i / 2) * 3.0f;
        w.add(1.79f, Vec3(a, 0, (i & 1) ? 0.45f : -0.45f), (i & 1) ? PI : 0.0f, 0.0f, 3u);
    }
    for (int i = 0; i < 20; ++i) { w.b[(size_t)i]->foe = i ^ 1; w.b[(size_t)i]->brain = true; }
    double ms = 0; int frames = 0;
    for (int i = 0; i < 600; ++i) {
        w.think(0.0f);
        const auto t0 = std::chrono::steady_clock::now();
        for (int k = 0; k < 20; ++k) {
            const BodyShape s = w.shapeNow(k ^ 1);
            Boxer& x = *w.b[(size_t)k];
            fistStance(x.st, w.sc[k].fists, w.sc[k].rig, w.sc[k].pos(), s, 0.4f, 0.0f);
            fistAim(x.st, w.sc[k].fists, w.sc[k].rig, w.sc[k].pose, 0.0f, s, 0.0f);
        }
        std::vector<FistMan> men;
        for (int p = 0; p < 10; ++p) {
            FistMan m[2];
            for (int q = 0; q < 2; ++q) {
                const int k = p * 2 + q;
                m[q].id = k; m[q].rig = &w.sc[k].rig; m[q].pose = &w.sc[k].pose; m[q].fists = &w.sc[k].fists;
                m[q].state = &w.b[(size_t)k]->st; m[q].pos = w.sc[k].pos();
            }
            FistHit h[4];
            fistMeet(m, 2, 1.0f / 60.0f, h, 4);
        }
        ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        ++frames;
        w.step();
    }
    range(ms / frames, 0.0, 0.3, "ten pairs fighting, ms a frame");
}

int main(int argc, char** argv) {
    bool named = false;
    for (int i = 1; i < argc; ++i) { if (!std::strcmp(argv[i], "-v")) g_talk = true; else if (!std::strcmp(argv[i], "-noreact")) Bout::react = false; else named = true; }
    const auto want = [&](const char* n) {
        if (!named) return true;
        for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], n)) return true;
        return false;
    };
    if (want("open"))    testSingles(false);
    if (want("covered")) testSingles(true);
    if (want("aside"))   testAside();
    if (want("two"))     testBouts(2, 8);
    if (want("six"))     testBouts(6, 3);
    if (want("cost"))    testCost();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
