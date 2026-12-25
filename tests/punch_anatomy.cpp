// =============================================================================
//  punch_anatomy.cpp - is it a human arm in every frame of every strike?
//
//    punch_anatomy.exe [-v] [film]     -v: where the worst of each row was; film: the
//                                      angles of the player's strikes, frame by frame
//
//  Three strikes, two hands, from the guard and from hanging arms, four pairs of
//  heights, at thin air and at three distances, high and low, at 15 to 144 fps.
//
//  Build: node tools\phys\ctest.js punch_anatomy --wx --dir build_punch
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\punch_anatomy.cpp
//       src\touch\Fist.cpp src\touch\BodyShape.cpp src\touch\BodyContact.cpp
//       src\body\BodyTypes.cpp src\body\HitReact.cpp
//       src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//       src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//       /Fobuild\tobj\ /Fe:build\punch_anatomy.exe
// =============================================================================
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include "punch_lab.h"
using namespace pm;

static const char* kKind[3] = { "jab", "cross", "hook" };

struct Case { PunchCase c; std::string name; };
enum Row { FlexMin, FlexMax, Side, Pron, Cuff, Wrist, Turn, Across, Behind, Girdle, BodyTurn, Bones, InTrunk, InHead, InArm,
           FistSpeed, ElbowSpeed, ShoulderRate, ElbowRate, HandRate, Jolt, FootSlide,
           HitWrist, HitFlex, HitClench, HitAlong, HitLate, OtherUp, kRows };
struct Limit { const char* what; float lo, hi; bool atHit; };
static const Limit kLimit[kRows] = {
    { "elbow, straightest, deg",                             0.0f,  180.0f, false },
    { "elbow, most bent, deg",                               0.0f,  145.0f, false },
    { "elbow out of its hinge, deg",                         0.0f,   13.0f, false },   // the gait's own hanging arm has 12
    { "hand turned against the elbow, deg",                  0.0f,   80.0f, false },
    { "... of it at the wrist, deg",                         0.0f,   45.0f, false },
    { "wrist bent, any frame, deg",                          0.0f,   20.0f, false },
    { "upper arm about its own length, deg",                 0.0f,   90.0f, false },
    { "upper arm across the chest, deg",                     0.0f,   35.0f, false },
    { "upper arm behind the back, deg",                      0.0f,   50.0f, false },
    { "collar bone from rest, deg",                          0.0f,   32.0f, false },
    { "chest against the hips, deg",                         0.0f,   40.0f, false },
    { "bone length changes, mm",                             0.0f,    0.5f, false },
    { "own arm in the own trunk, cm",                      -99.0f,    2.0f, false },
    { "own arm in the own head, cm",                       -99.0f,    1.0f, false },
    { "arm in the other arm, cm",                          -99.0f,    1.0f, false },
    { "knuckles, m/s",                                       0.0f,   17.0f, false },   // the fight was made for this fist: 23 before the arms were redone
    { "elbow, m/s",                                          0.0f,   12.5f, false },   // an elbow that opens at that fist speed; was 12.7
    { "shoulder joint, deg/s",                               0.0f, 2900.0f, false },   // was 4276
    { "elbow joint, deg/s",                                  0.0f, 4600.0f, false },   // was 6302
    { "hand about the forearm, deg/s",                       0.0f, 2000.0f, false },
    { "jump: change of the step of a joint at 144 fps, cm",  0.0f,    5.0f, false },   // was 15.7; what is left is the other body in the way of the hand
    { "planted toes slide, cm",                              0.0f,    1.0f, false },
    { "AT THE HIT wrist bent, deg",                          0.0f,    5.0f, true  },
    { "AT THE HIT elbow, deg",                              12.0f,  115.0f, true  },
    { "AT THE HIT fist closed, 0..1",                        0.85f,   1.0f, true  },
    { "AT THE HIT way of the fist against the forearm, deg", 0.0f,   65.0f, true  },
    { "AT THE HIT body turned into it, deg",                 4.0f,   70.0f, true  },
    { "AT THE HIT other hand below the shoulders, cm",     -99.0f,    5.0f, true  },
};
struct Worst { float lo = 1e9f, hi = -1e9f; std::string at, atLo; };
struct Tally {
    Worst w[kRows];
    void see(Row r, float v, const std::string& n, float t) {
        char s[24]; std::snprintf(s, sizeof s, " %+.3f s", t);
        if (!(v <= w[r].hi)) { w[r].hi = v; w[r].at = n + s; }          // a NaN is the worst of all
        if (!(v >= w[r].lo)) { w[r].lo = v; w[r].atLo = n + s; }
    }
    void add(const Tally& o) {
        for (int i = 0; i < kRows; ++i) {
            if (!(o.w[i].hi <= w[i].hi)) { w[i].hi = o.w[i].hi; w[i].at = o.w[i].at; }
            if (!(o.w[i].lo >= w[i].lo)) { w[i].lo = o.w[i].lo; w[i].atLo = o.w[i].atLo; }
        }
    }
};
static float between(const Quat& a, const Quat& b) {
    return 2.0f * std::acos(clampf(std::fabs(dot(a, b)), 0.0f, 1.0f)) / DEG2RAD;
}

static void judge(const Case& k, Tally& T) {
    const PunchFilm F = filmPunch(k.c);
    const HumanRig& r = F.rig;
    if (!F.thrown) { T.see(HitWrist, 1e6f, k.name + " NOT THROWN", 0); return; }
    const float hz = k.c.hz;
    for (size_t i = 0; i < F.f.size(); ++i) {
        const PunchFrame& f = F.f[i];
        const auto rel = [&](const PunchFrame& q, int b) { return atBone(q.pose, b); };
        T.see(BodyTurn, std::fabs(quatYawOf(conjugate(f.pose.worldRot[(size_t)r.pelvis]) * f.pose.worldRot[(size_t)r.chest])) / DEG2RAD, k.name, f.t);
        for (int h = 0; h < 2; ++h) {
            const std::string n = k.name + (h == k.c.hand ? "" : " (other arm)");
            const ArmAngles a = armAngles(r, f.pose, f.shape, h);
            const auto see = [&](Row w, float v) { T.see(w, v, n, f.t); };
            see(FlexMin, a.flex); see(FlexMax, a.flex); see(Side, std::fabs(a.side)); see(Pron, std::fabs(a.pron)); see(Cuff, std::fabs(a.cuff));
            see(Wrist, a.wrist); see(Turn, std::fabs(a.turn)); see(Across, a.across); see(Behind, a.behind); see(Girdle, a.girdle);
            see(InTrunk, a.inTrunk); see(InHead, a.inHead); see(InArm, a.inArm);
            see(Bones, 1000.0f * std::max(std::fabs(length(atBone(f.pose, r.lowerarm[h]) - atBone(f.pose, r.upperarm[h])) - r.skel.boneLength(r.lowerarm[h])),
                                          std::fabs(length(atBone(f.pose, r.hand[h]) - atBone(f.pose, r.lowerarm[h])) - r.skel.boneLength(r.hand[h]))));
            if (i == 0) continue;
            const PunchFrame& g = F.f[i - 1];
            const auto step = [&](int b) { return rel(f, b) - rel(g, b); };
            const auto turn = [&](int b) { return between(f.pose.localRot[(size_t)b], g.pose.localRot[(size_t)b]) * hz; };
            see(FistSpeed, length(step(r.handEnd[h])) * hz);
            see(ElbowSpeed, length(step(r.lowerarm[h])) * hz);
            see(ShoulderRate, turn(r.upperarm[h]));
            see(ElbowRate, turn(r.lowerarm[h]));
            see(HandRate, turn(r.hand[h]));
            // The toe stays, the heel may come up.
            see(FootSlide, 100.0f * lengthXZ(step(r.toe[h])));
            // Stopped by a body is a real stop; from anything else nothing jerks.
            const bool stop = f.hit || g.hit || (F.impact >= 0 && k.c.foe > 0.0f && std::abs((int)i - F.impact) <= 1);
            if (i >= 2 && hz > 100.0f && !stop)
                for (int b : { r.lowerarm[h], r.hand[h], r.handEnd[h], r.upperarm[h] })
                    see(Jolt, 100.0f * length(step(b) - (rel(g, b) - rel(F.f[i - 2], b))));
        }
    }
    if (F.impact < 1) { T.see(HitWrist, 1e6f, k.name + " NO BLOW", 0); return; }
    const PunchFrame& f = F.f[(size_t)F.impact];
    const PunchFrame& g = F.f[(size_t)F.impact - 1];
    const int h = k.c.hand;
    const ArmAngles a = armAngles(r, f.pose, f.shape, h);
    T.see(HitWrist, a.wrist, k.name, f.t);
    T.see(HitFlex, a.flex, k.name, f.t);
    T.see(HitClench, f.clench[h], k.name, f.t);
    // A fist that stops in thin air has no way any more; one frame of 1/15 s is the whole blow.
    if (f.hit && hz > 25.0f) {
        const Vec3 way = normalizeSafe(atBone(f.pose, r.handEnd[h]) - atBone(g.pose, r.handEnd[h]), Vec3(0, 0, 1));
        const Vec3 fore = normalize(atBone(f.pose, r.hand[h]) - atBone(f.pose, r.lowerarm[h]));
        T.see(HitAlong, std::acos(clampf(dot(way, fore), -1.0f, 1.0f)) / DEG2RAD, k.name, f.t);
    }
    // From where the load had taken it to where it is now.
    float most = -1e9f;
    const float sd = h ? 1.0f : -1.0f;
    for (int i = 0; i <= F.impact; ++i) most = std::max(most, quatYawOf(F.f[(size_t)i].pose.worldRot[(size_t)r.chest]) * sd / DEG2RAD);
    if (hz > 25.0f) T.see(HitLate, most - quatYawOf(f.pose.worldRot[(size_t)r.chest]) * sd / DEG2RAD, k.name, f.t);
    if (f.t > 0.12f) T.see(OtherUp, 100.0f * (atBone(f.pose, r.upperarm[1 - h]).y - atBone(f.pose, r.handEnd[1 - h]).y), k.name, f.t);
}

int main(int argc, char** argv) {
    const auto told = [&](const char* s) { for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], s)) return true; return false; };
    if (told("film")) {                     // every second frame of the player's strikes, in numbers
        for (int k = 0; k < 3; ++k) for (int h = 0; h < 2; ++h) for (int g = 0; g < 2; ++g) for (int foe = 0; foe < 2; ++foe) {
            PunchCase c; c.kind = (PunchKind)k; c.hand = h; c.guard = g != 0; c.foe = foe ? 0.70f : 0.0f; c.look = foe ? 0.12f : 0.0f;
            const PunchFilm F = filmPunch(c);
            std::printf("== %s %s %s %s: thrown %d, impact frame %d\n", kKind[k], h ? "right" : "left", g ? "from guard" : "from hanging", foe ? "at a man" : "air", F.thrown, F.impact);
            std::printf("     t ph  flex side pron cuff wrst turn acrs bhnd rais gird line trnk head arms | other: flex pron wrst turn trnk | chest knuckles\n");
            for (size_t i = 4; i < F.f.size() && F.f[i].t < 0.55f; i += 2) {
                const PunchFrame& f = F.f[i];
                const ArmAngles a = armAngles(F.rig, f.pose, f.shape, h), b = armAngles(F.rig, f.pose, f.shape, 1 - h);
                const Vec3 K = atBone(f.pose, F.rig.handEnd[h]);
                std::printf("%6.3f %d%c %5.0f%5.0f%5.0f%5.0f%5.0f%5.0f%5.0f%5.0f%5.0f%5.0f%5.0f%5.1f%5.1f%5.1f | %5.0f%5.0f%5.0f%5.0f%5.1f | %4.0f %.2f %.2f %.2f\n", f.t, (int)f.phase[h], f.hit ? '*' : ' ',
                    a.flex, a.side, a.pron, a.cuff, a.wrist, a.turn, a.across, a.behind, a.raise, a.girdle, a.line, a.inTrunk, a.inHead, a.inArm,
                    b.flex, b.pron, b.wrist, b.turn, b.inTrunk, quatYawOf(f.pose.worldRot[(size_t)F.rig.chest]) / DEG2RAD, K.x, K.y, K.z);
            }
        }
        return 0;
    }
    // Strikes x hands x start x heights x distances x frame rates, each on its own stage.
    std::vector<Case> all;
    const float size[4][2] = { { 1.82f, 1.79f }, { 1.55f, 1.96f }, { 1.96f, 1.55f }, { 1.55f, 1.55f } };
    const float rate[5] = { 15.0f, 24.0f, 30.0f, 60.0f, 144.0f };
    const float gap[4] = { 0.0f, 0.62f, 0.72f, 0.84f };
    for (int k = 0; k < 3; ++k) for (int h = 0; h < 2; ++h) for (int g = 0; g < 2; ++g)
        for (const auto& s : size) for (float d : gap) for (float hz : rate) for (float look : { -0.35f, 0.12f }) {
            Case c;
            c.c.kind = (PunchKind)k; c.c.hand = h; c.c.guard = g != 0; c.c.height = s[0]; c.c.foeHeight = s[1]; c.c.foe = d; c.c.hz = hz; c.c.look = look;
            char n[128];
            std::snprintf(n, sizeof n, "%s %s %s %.2f on %.2f at %.2f m, look %+.2f, %.0f fps", kKind[k], h ? "right" : "left", g ? "from guard" : "from hanging", s[0], s[1], d, look, hz);
            c.name = n;
            all.push_back(c);
        }
    Tally kinds[3], sum;
    std::atomic<int> next(0);
    std::vector<std::thread> th;
    std::vector<Tally> part(8 * 3);
    for (int t = 0; t < 8; ++t) th.emplace_back([&, t] {
        for (int i; (i = next++) < (int)all.size();) judge(all[(size_t)i], part[(size_t)(t * 3 + (int)all[(size_t)i].c.kind)]);
    });
    for (std::thread& t : th) t.join();
    for (int t = 0; t < 8; ++t) for (int k = 0; k < 3; ++k) { kinds[k].add(part[(size_t)(t * 3 + k)]); sum.add(part[(size_t)(t * 3 + k)]); }
    int fail = 0;
    std::printf("punch_anatomy: %d strikes, every frame, both arms\n", (int)all.size());
    std::printf("        %-52s %8s %8s %8s   limit\n", "worst of", kKind[0], kKind[1], kKind[2]);
    for (int i = 0; i < kRows; ++i) {
        const Limit& l = kLimit[i];
        const bool low = sum.w[i].lo < l.lo, high = !(sum.w[i].hi <= l.hi);
        const bool least = i == FlexMin || i == HitClench || i == HitLate;
        std::printf("  %s  %-52s", low || high ? "FAIL" : "ok  ", l.what);
        for (const Tally& k : kinds) std::printf(" %8.1f", least ? k.w[i].lo : k.w[i].hi);
        std::printf("   [%g .. %g]\n", l.lo, l.hi);
        if (low || high || told("-v")) std::printf("          %s\n", high || !(low || least) ? sum.w[i].at.c_str() : sum.w[i].atLo.c_str());
        fail += low || high;
    }
    std::printf(fail ? "FAILED (%d failures)\n" : "ALL OK\n", fail);
    return fail ? 1 : 0;
}
