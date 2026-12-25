// =============================================================================
//  body_plan.cpp - does a BodyPlan make a person, at two years and at thirty?
//
//  Two things have to hold at once. The old build(height) must not move by a
//  bit, because the soldier, the clothes and every pose in the engine sit on
//  it. And a child must come out as a child: big head, short legs, feet on the
//  floor, every bone longer than zero.
//
//  Then planFor() against what was measured on people. The tables below are the
//  measurements themselves, as published or as fitted to the raw rows; the
//  smoothed ones the engine uses are in BodyPlan.cpp and are not looked at here.
//  Where each comes from: docs/skeleton/proportions.md.
//
//  "body_plan -table" prints the row of people and the grown man of 1.79
//  against the reference rig, for the document.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_plan.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp
//        /Fobuild\tobj\ /Fe:build\body_plan.exe
// =============================================================================
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <chrono>
#include <cstring>
#include <vector>
#include "../src/anim/Skeleton.h"
#include "../src/anim/BodyPlan.h"
#include "../src/anim/RigCheck.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-58s %.5f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

static uint64_t hashRig(const HumanRig& r) {
    uint64_t h = 1469598103934665603ull;
    auto add = [&](float f) {
        uint32_t u; std::memcpy(&u, &f, 4);
        for (int i = 0; i < 4; ++i) { h ^= (u >> (8 * i)) & 255u; h *= 1099511628211ull; }
    };
    for (const Vec3& p : r.skel.bindWorldPos) { add(p.x); add(p.y); add(p.z); }
    for (const Bone& b : r.skel.bones) { add(b.bindLocalPos.x); add(b.bindLocalPos.y); add(b.bindLocalPos.z); }
    add(r.thighLen); add(r.calfLen); add(r.legReach); add(r.hipHeight);
    add(r.ankleHeight); add(r.hipHalfWidth); add(r.height); add(r.scale);
    return h;
}

// Taken from build(float) of commit f988aac, before a plan existed.
static void testOldBuildUntouched() {
    std::printf("[build(height) is still the same rig, bit for bit]\n");
    const float h[4] = { 1.55f, 1.79f, 1.82f, 1.96f };
    const uint64_t want[4] = {
        0xc9000cb2eaf565d9ull, 0xa43c471aef885548ull,
        0xb06336d2be3681eaull, 0x911998958e1d93acull };
    for (int i = 0; i < 4; ++i) {
        HumanRig r; r.build(h[i]);
        const uint64_t got = hashRig(r);
        std::printf("      %.2f m  0x%016llxull\n", h[i], (unsigned long long)got);
        check(got == want[i], "same bits as before", h[i]);
    }
}

static void testReferencePlanIsTheOldRig() {
    std::printf("[the reference plan rebuilds the reference rig]\n");
    for (float h : { 1.30f, 1.55f, 1.79f, 1.96f }) {
        HumanRig a, b; a.build(h); b.build(referencePlan(h));
        float worst = 0.0f;
        for (size_t i = 0; i < a.skel.bones.size(); ++i)
            worst = std::max(worst, length(a.skel.bindWorldPos[i] - b.skel.bindWorldPos[i]));
        check(a.skel.count() == b.skel.count() && worst < 2.0e-6f, "worst joint off by, m", worst);
    }
}

static void testChildren() {
    std::printf("[a child is a child]\n");
    float lastHead = 1.0f, lastHeight = 0.0f;
    for (float age : { 2.0f, 4.0f, 6.0f, 8.0f, 10.0f, 12.0f, 14.0f, 16.0f, 18.0f }) {
        BodySpec who; who.age = age;
        const BodyPlan p = planFor(who);
        HumanRig r; r.build(p);
        const Skeleton& s = r.skel;
        const float head = (p.height - p.headY) / p.height;
        std::printf("      %4.0f y  %.3f m  head bone %.3f  hip %.3f  arm %.3f of stature\n", age,
                    p.height, head, p.hipY / p.height, (p.upperArm + p.forearm + p.hand) / p.height);
        check(p.height > lastHeight, "taller than the younger one, m", p.height);
        check(head <= lastHead + 1.0e-5f, "head no bigger a share than the younger one's", head);
        lastHead = head; lastHeight = p.height;
        float shortest = 9.0f;
        for (int i = 2; i < kHumanSkinBoneCount; ++i) shortest = std::min(shortest, s.boneLength(i));
        check(shortest > 0.012f, "shortest bone, m", shortest);
        check(std::fabs(s.bindWorldPos[(size_t)r.locPlant[0]].y) < 1.0e-5f, "sole on the floor, m",
              s.bindWorldPos[(size_t)r.locPlant[0]].y);
        check(std::fabs(s.bindWorldPos[(size_t)r.headEnd].y - p.height) < 1.0e-6f, "crown at the stature, m",
              s.bindWorldPos[(size_t)r.headEnd].y);
        check(std::fabs(r.legReach - (p.hipY - p.ankleY)) < 1.0e-5f, "leg reach follows the plan, m", r.legReach);
    }
}

// ---------------------------------------------------------------------------
//  The measurements. [0] boys and men, [1] girls and women.
// ---------------------------------------------------------------------------
// CDC 2000 growth charts, median stature at 2.0, 2.5 .. 20.0 years, cm.
static const float kCdc[2][37] = {
    { 86.45f, 90.98f, 94.96f, 98.70f, 102.22f, 105.60f, 108.90f, 112.16f, 115.39f, 118.60f, 121.77f, 124.87f, 127.88f,
      130.76f, 133.51f, 136.12f, 138.62f, 141.06f, 143.52f, 146.14f, 149.05f, 152.37f, 156.09f, 160.02f, 163.84f,
      167.21f, 169.94f, 172.01f, 173.51f, 174.56f, 175.29f, 175.80f, 176.16f, 176.42f, 176.60f, 176.74f, 176.85f },
    { 84.98f, 89.96f, 93.92f, 97.37f, 100.75f, 104.18f, 107.66f, 111.19f, 114.71f, 118.17f, 121.49f, 124.64f, 127.59f,
      130.34f, 132.92f, 135.43f, 137.99f, 140.79f, 143.98f, 147.54f, 151.19f, 154.50f, 157.15f, 159.08f, 160.39f,
      161.27f, 161.86f, 162.26f, 162.55f, 162.76f, 162.91f, 163.03f, 163.12f, 163.20f, 163.25f, 163.30f, 163.34f } };

// NHANES 2015-18, mean stature by decade: 20-29 .. 70-79, 80 and over, cm.
static const float kOldStature[2][7] = { { 175.8f, 176.3f, 176.3f, 175.4f, 174.4f, 173.0f, 170.4f },
                                         { 162.6f, 162.7f, 162.3f, 161.3f, 160.7f, 158.2f, 155.6f } };

// Snyder 1977 at these ages, share of the median stature; the last column is
// ANSUR II brought to the population of NHANES III.
constexpr int kCols = 11;
static const float kAges[kCols] = { 2, 3, 4, 6, 8, 10, 12, 14, 16, 18, 30 };
struct Measured { const char* name; float within; float v[2][kCols]; };
static const Measured kSitting = { "sitting height", 0.01f, {
    { .6029f, .5838f, .5704f, .5514f, .5359f, .5235f, .5157f, .5092f, .5156f, .5198f, .5230f },
    { .5954f, .5754f, .5641f, .5505f, .5342f, .5240f, .5164f, .5189f, .5263f, .5288f, .5290f } } };
static const Measured kMeasured[] = {
    { "head, chin to crown", 0.03f, {
        { .1930f, .1868f, .1769f, .1609f, .1494f, .1416f, .1358f, .1288f, .1250f, .1257f, .1278f },
        { .1905f, .1816f, .1749f, .1581f, .1472f, .1407f, .1319f, .1264f, .1262f, .1248f, .1292f } } },
    { "hip joint over the floor", 0.03f, {
        { .4385f, .4510f, .4668f, .4902f, .5018f, .5152f, .5258f, .5257f, .5216f, .5187f, .5185f },
        { .4531f, .4638f, .4764f, .4925f, .5062f, .5190f, .5217f, .5218f, .5187f, .5142f, .5170f } } },
    { "knee joint over the floor", 0.03f, {
        { .2460f, .2415f, .2484f, .2618f, .2708f, .2762f, .2827f, .2791f, .2770f, .2720f, .2803f },
        { .2393f, .2531f, .2549f, .2635f, .2689f, .2750f, .2754f, .2731f, .2721f, .2729f, .2847f } } },
    { "acromion to elbow", 0.03f, {
        { .1882f, .1774f, .1766f, .1825f, .1852f, .1876f, .1900f, .1896f, .1891f, .1907f, .1910f },
        { .1732f, .1751f, .1779f, .1763f, .1790f, .1812f, .1825f, .1848f, .1852f, .1821f, .1909f } } },
    { "elbow to wrist", 0.03f, {
        { .1389f, .1432f, .1441f, .1475f, .1482f, .1489f, .1512f, .1524f, .1515f, .1521f, .1526f },
        { .1420f, .1396f, .1425f, .1424f, .1412f, .1431f, .1450f, .1444f, .1443f, .1424f, .1468f } } },
    { "hand", 0.03f, {
        { .1120f, .1132f, .1123f, .1108f, .1088f, .1087f, .1097f, .1096f, .1079f, .1083f, .1101f },
        { .1140f, .1118f, .1120f, .1097f, .1081f, .1087f, .1085f, .1070f, .1062f, .1060f, .1103f } } },
    { "foot", 0.03f, {
        { .1562f, .1584f, .1582f, .1568f, .1563f, .1574f, .1582f, .1567f, .1519f, .1520f, .1542f },
        { .1586f, .1563f, .1574f, .1556f, .1556f, .1561f, .1530f, .1481f, .1460f, .1452f, .1511f } } },
    // From six to eighteen the mean of Snyder and NHANES III.
    { "shoulders, across the acromia", 0.03f, {
        { .2280f, .2294f, .2279f, .2223f, .2205f, .2200f, .2200f, .2204f, .2229f, .2277f, .2360f },
        { .2445f, .2298f, .2266f, .2229f, .2208f, .2206f, .2188f, .2194f, .2218f, .2231f, .2250f } } },
    { "hip joints, half apart", 0.03f, {
        { .0477f, .0476f, .0485f, .0496f, .0499f, .0507f, .0511f, .0506f, .0499f, .0497f, .0499f },
        { .0496f, .0492f, .0495f, .0500f, .0506f, .0513f, .0510f, .0507f, .0503f, .0499f, .0503f } } },
    { "notch over the breastbone", 0.01f, {
        { .7610f, .7598f, .7705f, .7826f, .7923f, .8034f, .8100f, .8088f, .8112f, .8104f, .8195f },
        { .7613f, .7634f, .7722f, .7830f, .7937f, .8062f, .8066f, .8080f, .8100f, .8103f, .8166f } } },
    // Not in the plan's list. Eyes were measured sitting, with a spread of a
    // tenth between children; the ankle with one of up to a quarter.
    { "eyes under the crown", 0.07f, {
        { .1138f, .1101f, .1037f, .0985f, .0892f, .0840f, .0782f, .0707f, .0673f, .0643f, .0644f },
        { .1136f, .1099f, .1023f, .0953f, .0867f, .0803f, .0737f, .0708f, .0712f, .0682f, .0667f } } },
    { "ankle over the floor", 0.07f, {
        { .0348f, .0392f, .0385f, .0406f, .0401f, .0399f, .0415f, .0405f, .0415f, .0389f, .0414f },
        { .0319f, .0369f, .0391f, .0395f, .0387f, .0377f, .0377f, .0374f, .0384f, .0374f, .0384f } } },
};

// What the measurer would read off this body: from joints back to skin.
static float sittingOf(const BodyPlan& p) {
    return p.height - p.hipY + lerpf(0.0400f, 0.0415f, p.female) * p.height;      // the seat is 4% under the hip joint
}
static float readOff(const BodyPlan& p, int what) {
    const float arm = p.upperArm / 0.853f;
    switch (what) {
        case 0:  return p.headSize * 0.232f;
        case 1:  return p.hipY;
        case 2:  return p.kneeY;
        case 3:  return arm;
        case 4:  return p.forearm - 0.043f * arm - 0.0009f * p.height;
        case 5:  return p.hand + 0.0012f * p.height;
        case 6:  return p.ballZ / 0.486f;
        case 7:  return 2.0f * (p.shoulderX + 0.0055f * p.height);
        case 8:  return p.hipX;
        case 9:  return p.clavicleY;
        case 10: return p.height - p.eyeY;
        default: return p.ankleY;
    }
}

static BodySpec person(float age, float female, float height = 0.0f) {
    BodySpec s; s.age = age; s.female = female; s.height = height;
    return s;
}

static void testStature() {
    std::printf("[stature is the growth chart]\n");
    for (int g = 0; g < 2; ++g) {
        float worst = 0.0f, at = 0.0f;
        for (int i = 0; i < 37; ++i) {
            const float age = 2.0f + 0.5f * i, e = std::fabs(100.0f * planFor(person(age, (float)g)).height - kCdc[g][i]);
            if (e > worst) { worst = e; at = age; }
        }
        std::printf("      worst at %.1f y\n", at);
        check(worst < 1.0f, g ? "girls 2 to 20, off the CDC median by, cm" : "boys 2 to 20, off the CDC median by, cm", worst);
        worst = 0.0f;
        for (int i = 0; i < 7; ++i) {
            const float age = i < 6 ? 25.0f + 10.0f * i : 84.0f;
            worst = std::max(worst, std::fabs(100.0f * typicalHeight(age, (float)g) - kOldStature[g][i]));
        }
        check(worst < 1.5f, g ? "women 25 to 84, off NHANES by, cm" : "men 25 to 84, off NHANES by, cm", worst);
    }
    // The spurt of a girl is two years earlier.
    float when[2] = { 0, 0 };
    for (int g = 0; g < 2; ++g) {
        float best = 0.0f;
        for (float a = 9.0f; a < 17.0f; a += 0.1f) {
            const float v = typicalHeight(a + 0.1f, (float)g) - typicalHeight(a, (float)g);
            if (v > best) { best = v; when[g] = a; }
        }
    }
    check(when[0] - when[1] > 1.5f && when[0] - when[1] < 2.6f, "a girl's growth spurt is earlier by, years", when[0] - when[1]);
}

static void testShares() {
    std::printf("[every part against its source, 2 to 18 years and grown, both sexes]\n");
    for (int g = 0; g < 2; ++g) {
        float worst = 0.0f, at = 0.0f;
        for (int i = 0; i < kCols; ++i) {
            const BodyPlan p = planFor(person(kAges[i], (float)g));
            const float e = std::fabs(sittingOf(p) / p.height - kSitting.v[g][i]);
            if (e > worst) { worst = e; at = kAges[i]; }
        }
        std::printf("      worst at %.0f y\n", at);
        check(worst < kSitting.within, g ? "sitting height, women, off by, of stature" : "sitting height, men, off by, of stature", worst);
    }
    // NHES II and III, another ten thousand children: 6, 11, 12, 14, 16, 17 at
    // the last birthday, so half a year on.
    const float age[6] = { 6.5f, 11.5f, 12.5f, 14.5f, 16.5f, 17.5f };
    const float nhes[2][6] = { { .5455f, .5168f, .512f, .512f, .516f, .518f }, { .5424f, .5169f, .519f, .523f, .527f, .528f } };
    float worst = 0.0f;
    for (int g = 0; g < 2; ++g)
        for (int i = 0; i < 6; ++i) {
            const BodyPlan p = planFor(person(age[i], (float)g));
            worst = std::max(worst, std::fabs(sittingOf(p) / p.height - nhes[g][i]));
        }
    check(worst < 0.01f, "sitting height against NHES, off by, of stature", worst);

    for (int k = 0; k < (int)(sizeof(kMeasured) / sizeof(kMeasured[0])); ++k) {
        const Measured& m = kMeasured[k];
        float bad = 0.0f, a = 0.0f; int sex = 0;
        for (int g = 0; g < 2; ++g)
            for (int i = 0; i < kCols; ++i) {
                const BodyPlan p = planFor(person(kAges[i], (float)g));
                const float e = std::fabs(readOff(p, k) / p.height / m.v[g][i] - 1.0f);
                if (e > bad) { bad = e; a = kAges[i]; sex = g; }
            }
        char b[96];
        std::snprintf(b, sizeof b, "%s, off by, share (%s, %.0f)", m.name, sex ? "f" : "m", a);
        check(bad < m.within, b, bad);
    }
}

// Among grown people of one sex: ANSUR II, share = at * (H / 1.7685)^(b - 1).
static void testTallAndShort() {
    std::printf("[a tall one is not a short one enlarged]\n");
    struct Row { const char* name; int what; float at[2], b[2]; } rows[] = {
        { "hip joint", 1, { .5185f, .5170f }, { 1.19f, 1.15f } },
        { "knee", 2, { .2803f, .2847f }, { 1.19f, 1.18f } },
        { "acromion to elbow", 3, { .1910f, .1909f }, { 1.06f, 1.11f } },
        { "elbow to wrist", 4, { .1526f, .1468f }, { 1.05f, 1.09f } },
        { "shoulders", 7, { .2360f, .2250f }, { .63f, .71f } },
        { "hand", 5, { .1101f, .1103f }, { .89f, .91f } },
        { "foot", 6, { .1542f, .1511f }, { .89f, .92f } } };
    for (const Row& r : rows) {
        float worst = 0.0f;
        for (int g = 0; g < 2; ++g)
            for (float h : { 1.50f, 1.63f, 1.76f, 1.90f, 2.05f }) {
                const float want = r.at[g] * std::pow(h / (g ? 1.6334f : 1.7685f), r.b[g] - 1.0f) * h;
                worst = std::max(worst, std::fabs(readOff(planFor(person(30, (float)g, h)), r.what) / want - 1.0f));
            }
        char b[96];
        std::snprintf(b, sizeof b, "%s, 1.50 to 2.05 m, off by, share", r.name);
        check(worst < 0.03f, b, worst);
    }
    float worst = 0.0f;
    for (float h : { 1.60f, 1.70f, 1.80f, 1.90f, 2.00f }) {
        const BodyPlan p = planFor(person(30, 0, h));
        worst = std::max(worst, std::fabs(sittingOf(p) / h - .5230f * std::pow(h / 1.7685f, -0.22f)));
    }
    check(worst < 0.01f, "sitting height of men 1.60 to 2.00, off by, of stature", worst);

    // The same stature at eight and at thirty.
    const BodyPlan kid = planFor(person(8, 0, 1.40f)), man = planFor(person(30, 0, 1.40f));
    // Not the head: a grown one of 1.40 has a grown head, 20.7 cm to 19.7.
    check(kid.shoulderX < 0.90f * man.shoulderX, "1.40 m: shoulders of eight over grown ones", kid.shoulderX / man.shoulderX);
    check(kid.at(BodyZone::Neck).x < 0.90f * man.at(BodyZone::Neck).x, "1.40 m: a neck of eight over a grown one",
          kid.at(BodyZone::Neck).x / man.at(BodyZone::Neck).x);
    check(kid.at(BodyZone::Thigh).x < 0.92f * man.at(BodyZone::Thigh).x, "1.40 m: a thigh of eight over a grown one",
          kid.at(BodyZone::Thigh).x / man.at(BodyZone::Thigh).x);
}

// One standard deviation of the spec is one of the people measured.
static void testSpread() {
    std::printf("[grown people of one stature differ as people do]\n");
    struct Row { const char* name; float BodySpec::*z; int what; float sd; } rows[] = {
        { "legs: hip joint", &BodySpec::legs, 1, .026f }, { "legs: knee", &BodySpec::legs, 2, .029f },
        { "arms: acromion to elbow", &BodySpec::arms, 3, .033f }, { "arms: elbow to wrist", &BodySpec::arms, 4, .041f },
        { "shoulders", &BodySpec::shoulders, 7, .040f }, { "hips", &BodySpec::hips, 8, .055f },
        { "head", &BodySpec::head, 0, .040f }, { "hands", &BodySpec::hands, 5, .040f }, { "feet", &BodySpec::feet, 6, .034f } };
    for (const Row& r : rows) {
        BodySpec s = person(30, 0, 1.79f);
        const float mid = readOff(planFor(s), r.what);
        s.*r.z = 1.0f;
        const float up = readOff(planFor(s), r.what) / mid - 1.0f;
        s.*r.z = -2.0f;
        const float down = 1.0f - readOff(planFor(s), r.what) / mid;
        char b[96];
        std::snprintf(b, sizeof b, "%s, one deviation is, share (measured %.3f)", r.name, r.sd);
        check(std::fabs(up - r.sd) < 0.2f * r.sd && std::fabs(down - 2.0f * up) < 1.0e-3f, b, up);
    }
}

// Every number a plan has, metres; the flesh of every zone among them.
static void numbersOf(const BodyPlan& p, std::vector<float>& v) {
    v = { p.height, p.ankleY, p.kneeY, p.hipY, p.pelvisY, p.spine1Y, p.spine2Y, p.chestY, p.neckY, p.headY,
          p.clavicleY, p.shoulderY, p.eyeY, p.hipX, p.clavicleX, p.clavicleZ, p.shoulderX, p.upperArm, p.forearm,
          p.hand, p.ballZ, p.ballY, 0.232f * p.headSize };
    for (const Vec3& f : p.flesh) { v.push_back(0.1f * f.x); v.push_back(0.1f * f.y); v.push_back(0.1f * f.z); }
}

template <class F> static void walk(const char* name, float a, float b, float step, float jump, float bend, F spec) {
    std::vector<float> v0, v1, v2;
    float fast = 0.0f, kink = 0.0f, atF = 0.0f, atK = 0.0f;
    size_t whoK = 0;
    int n = 0;
    for (float x = a; x <= b + 1.0e-4f; x += step, ++n) {
        numbersOf(planFor(spec(x)), v2);
        if (n > 0) for (size_t i = 0; i < v2.size(); ++i)
            if (std::fabs(v2[i] - v1[i]) > fast) { fast = std::fabs(v2[i] - v1[i]); atF = x; }
        if (n > 1) for (size_t i = 0; i < v2.size(); ++i)
            if (const float k = std::fabs(v2[i] - 2.0f * v1[i] + v0[i]); k > kink) { kink = k; atK = x; whoK = i; }
        v0 = v1; v1 = v2;
    }
    char s[96];
    std::snprintf(s, sizeof s, "%s: biggest step, m (at %.2f)", name, atF);
    check(fast < jump, s, fast);
    std::snprintf(s, sizeof s, "%s: sharpest turn, m a step a step (at %.2f, #%d)", name, atK, (int)whoK);
    check(kink < bend, s, kink);
}

static void testSmooth() {
    std::printf("[nothing jumps or breaks on the way]\n");
    // A boy at the top of his spurt grows 9 cm a year, so 9 mm in a tenth.
    walk("a boy, 0.1 y", 2, 25, 0.1f, 0.0105f, 0.0010f, [](float a) { return person(a, 0); });
    walk("a girl, 0.1 y", 2, 25, 0.1f, 0.0105f, 0.0010f, [](float a) { return person(a, 1); });
    walk("at 1.40 m, 0.1 y", 2, 90, 0.1f, 0.0060f, 0.0010f, [](float a) { return person(a, 0, 1.40f); });
    walk("grown to old, 0.1 y", 20, 90, 0.1f, 0.0010f, 0.0003f, [](float a) { return person(a, 1); });
    walk("man to woman, 0.02", 0, 1, 0.02f, 0.0035f, 0.0002f, [](float f) { return person(30, f); });
    walk("stature, 5 mm", 0.80f, 2.29f, 0.005f, 0.0075f, 0.0003f, [](float h) { return person(30, 0, h); });
    walk("build, 0.05", -1.35f, 4.95f, 0.05f, 0.0020f, 0.0002f, [](float b) { BodySpec s = person(30, 0); s.build = b; return s; });
    walk("BMI of a man, 0.25", 13, 60, 0.25f, 0.0020f, 0.0002f, [](float b) { BodySpec s = person(30, 0); s.bmi = b; return s; });
    walk("BMI of a woman, 0.25", 13, 60, 0.25f, 0.0020f, 0.0002f, [](float b) { BodySpec s = person(30, 1); s.bmi = b; return s; });
    walk("BMI at two, 0.25", 11, 30, 0.25f, 0.0020f, 0.0002f, [](float b) { BodySpec s = person(2, 0); s.bmi = b; return s; });
}

// The flesh against what callipers found; what the tape found is held against
// the mesh itself, in body_plan_girth.cpp.
static void testFlesh() {
    std::printf("[the flesh]\n");
    // Girth of the chest, m (Snyder; ANSUR II with NHANES III), its depth as a share of it:
    // NHES II (6.5 to 11.5 years) and Taiwan 2018 (2 to 6), which differ by a
    // tenth on children of one age, and ANSUR II.
    struct Deep { float age, girth, lo, hi; };
    static const Deep kDeep[2][7] = {
        { { 2, .489f, .227f, .247f }, { 3, .511f, .227f, .255f }, { 4, .533f, .227f, .258f }, { 6.5f, .586f, .227f, .255f },
          { 8.5f, .633f, .225f, .252f }, { 11.5f, .707f, .223f, .250f }, { 30, .969f, .235f, .235f } },
        { { 2, .485f, .222f, .262f }, { 3, .502f, .222f, .254f }, { 4, .519f, .222f, .255f }, { 6.5f, .580f, .222f, .257f },
          { 8.5f, .632f, .217f, .251f }, { 11.5f, .718f, .214f, .246f }, { 30, .882f, .258f, .258f } } };
    const BodyPlan man = planFor(person(30, 0, 1.79f));
    float worst = 0.0f, flat = 9.0f, round = 0.0f;
    for (int g = 0; g < 2; ++g)
        for (const Deep& d : kDeep[g]) {
            // The man whose chest is a flesh of 1 has one 0.2295 m deep.
            const float got = 0.2295f * planFor(person(d.age, (float)g)).at(BodyZone::Chest).z / d.girth;
            worst = std::max(worst, std::max(got / d.hi - 1.0f, 1.0f - got / d.lo));
        }
    check(worst < 0.05f, "chest, front to back, outside what was measured by", worst);
    for (int g = 0; g < 2; ++g)
        for (float a = 2; a < 91; a += 1) {
            const BodyPlan p = planFor(person(a, (float)g));
            const Vec3 f = p.at(BodyZone::Chest);
            flat = std::min(flat, f.z / f.x); round = std::max(round, f.z / f.x);
        }
    check(flat > 0.85f && round < 1.20f, "chest at its flattest, depth over breadth, of the mesh's", flat);
    worst = 0.0f;
    for (float a : { 2.0f, 4.0f, 8.0f, 14.0f, 30.0f }) {
        const BodyPlan p = planFor(person(a, 0));
        const Vec3 h = p.at(BodyZone::Hand);
        worst = std::max(worst, std::fabs((2.0f * h.z - h.x) * readOff(man, 5) / readOff(p, 5) - 1.0f));
    }
    check(worst < 0.01f, "true length of the hand is 2z - x, off by", worst);
    BodySpec s = person(40, 1);
    s.bmi = 46.6f; s.build = -1.0f;                             // the 95th percentile of women, NHANES
    const BodyPlan big = planFor(s);
    s.bmi = 23.0f;
    const BodyPlan mid = planFor(s);
    check(big.bmi == 46.6f && mid.bmi == 23.0f, "a BMI that is told is the BMI drawn", big.bmi);
    const float grew = big.at(BodyZone::Belly).x / mid.at(BodyZone::Belly).x, deep = big.at(BodyZone::Belly).z / mid.at(BodyZone::Belly).z;
    check(std::fabs(0.59f * grew + 0.41f * deep - std::pow(46.6f / 23.0f, 0.72f)) < 0.08f, "waist of BMI 46.6 over that of 23", 0.59f * grew + 0.41f * deep);
    check(std::fabs(big.hipY - mid.hipY) < 1.0e-6f && std::fabs(big.shoulderX - mid.shoulderX) < 1.0e-6f, "weight moves no joint, m", big.hipY - mid.hipY);
}

static void testAnybody() {
    std::printf("[anybody at all is a usable body]\n");
    uint32_t rng = 0xB0D1E5u;
    const auto r01 = [&] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng & 0xFFFFFFu) / 16777216.0f; };
    int broken = 0, odd = 0, told = 0;
    double us = 0.0;
    const int kPeople = 100000;
    std::vector<float> v;
    for (int i = 0; i < kPeople; ++i) {
        // Half of them people, half whatever a slider or a bug can ask for.
        const bool wild = (i & 1) != 0;
        const auto z = [&] { return wild ? 8.0f * r01() - 4.0f : (r01() + r01() + r01() - 1.5f) * 1.667f; };
        BodySpec s;
        s.age = wild ? 130.0f * r01() - 10.0f : 2.0f + 88.0f * r01() * r01();
        s.female = wild ? 3.0f * r01() - 1.0f : (r01() < 0.5f ? 0.0f : 1.0f);
        s.height = wild ? 3.2f * r01() : typicalHeight(s.age, s.female) * (1.0f + 0.045f * z());
        s.build = wild ? 12.0f * r01() - 4.0f : 1.2f * (2.0f * r01() - 1.0f);
        if (r01() < 0.3f) s.bmi = wild ? 100.0f * r01() - 10.0f : typicalBmi(s.age, s.female) * (0.8f + 1.2f * r01() * r01());
        s.legs = z(); s.arms = z(); s.shoulders = z(); s.hips = z(); s.head = z(); s.hands = z(); s.feet = z();
        const auto t0 = std::chrono::steady_clock::now();
        const BodyPlan p = planFor(s);
        us += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
        const bool order = 0.0f < p.ballY && p.ballY < p.ankleY && p.ankleY < p.kneeY && p.kneeY < p.hipY && p.hipY < p.pelvisY &&
            p.pelvisY < p.spine1Y && p.spine1Y < p.spine2Y && p.spine2Y < p.chestY && p.chestY < p.neckY && p.neckY < p.headY &&
            p.headY < p.eyeY && p.eyeY < p.height && p.shoulderY < p.neckY && p.spine2Y < p.shoulderY &&
            p.clavicleX < p.shoulderX && p.clavicleY < p.headY && p.shoulderY - p.upperArm - p.forearm - p.hand > p.ankleY;
        numbersOf(p, v);
        bool sound = order;
        for (float x : v) sound = sound && x > 0.0f && x < 3.0f;
        HumanRig r; r.build(p);
        const RigReport rep = checkRig(r);
        // A stature no one of that age has gives shares no one has: then only
        // the skeleton has to be whole.
        bool whole = true, likely = true;
        for (const RigFault& f : rep.faults) {
            if (f.kind != RigFaultKind::Shape && f.kind != RigFaultKind::OffBody) whole = false;
            else likely = false;
        }
        if (!sound || !whole) {
            if (told++ < 4) std::printf("      #%d %.1f y %.2f m f %.1f: %s %s\n", i, s.age, s.height, s.female, order ? "" : "out of order", rep.text().c_str());
            ++broken;
        } else if (!wild && !likely) {
            if (odd++ < 3) std::printf("      #%d %.1f y %.2f m f %.1f: %s\n", i, s.age, s.height, s.female, rep.text().c_str());
        }
    }
    check(broken == 0, "of 100 000, with a broken skeleton", broken);
    check(odd == 0, "of 50 000 likely ones, with an unlikely shape", odd);
    check(us / kPeople < 20.0, "planFor, microseconds", us / kPeople);
}

static void testOldAge() {
    std::printf("[the old]\n");
    for (int g = 0; g < 2; ++g) {
        const BodyPlan young = planFor(person(30, (float)g)), old = planFor(person(80, (float)g));
        const float lost = young.height - old.height;
        std::printf("      %s: %.1f cm shorter at eighty, hip %.1f mm, arm %.1f mm\n", g ? "women" : "men", 100.0f * lost,
                    1000.0f * (young.hipY - old.hipY), 1000.0f * (young.upperArm - old.upperArm));
        check(lost > 0.04f && lost < 0.085f, "shorter by, m", lost);
        // Fon 1980: the median back of 50-95 is 8 degrees (women 13) rounder than at 20-29.
        const float bent = planFor(person(65, (float)g)).stoop * RAD2DEG;
        check(std::fabs(bent - (g ? 13.0f : 8.0f)) < 0.5f && young.stoop < 0.02f, "back rounder at 65 than at 25 by, degrees", bent);
        check(std::fabs(young.hipY - old.hipY) < 0.002f, "legs stay as long, m", young.hipY - old.hipY);
        check(young.neckY - old.neckY > 0.8f * lost, "the trunk pays for it, share", (young.neckY - old.neckY) / lost);
        check(old.at(BodyZone::Thigh).x < young.at(BodyZone::Thigh).x && old.at(BodyZone::Belly).x > young.at(BodyZone::Belly).x,
              "thinner legs, wider waist", old.at(BodyZone::Belly).x / young.at(BodyZone::Belly).x);
    }
}

static void testHeightAlone() {
    std::printf("[when the stature is all that is known]\n");
    float worst = 0.0f;
    for (int g = 0; g < 2; ++g)
        for (float h = 0.88f; h < 2.2f; h += 0.01f) {
            const BodySpec s = specFromHeight(h, (float)g);
            const BodyPlan p = planFor(s);
            worst = std::max(worst, std::fabs(p.height - h));
            if (s.age < 20.0f) worst = std::max(worst, std::fabs(typicalHeight(s.age, s.female) - h));
        }
    check(worst < 0.002f, "the body made has that stature, off by, m", worst);
    check(std::fabs(specFromHeight(1.154f).age - 6.0f) < 0.1f, "1.154 m is a boy of, years", specFromHeight(1.154f).age);
    check(specFromHeight(1.60f).age >= 20.0f && specFromHeight(1.45f, 1.0f).age >= 20.0f, "1.60 m is a grown man of, years", specFromHeight(1.60f).age);
    check(std::fabs(bmiFor(person(30, 0)) - 23.0f) < 0.02f && std::fabs(bmiFor(person(6, 0)) - 15.38f) < 0.05f,
          "BMI of an average boy of six", bmiFor(person(6, 0)));
}

static void printTables() {
    const BodyPlan ref, man = planFor(person(30, 0, 1.79f)), woman = planFor(person(30, 1, 1.79f));
    struct Row { const char* name; float a, b, c; };
    const Row rows[] = {
        { "ankleY", ref.ankleY, man.ankleY, woman.ankleY }, { "kneeY", ref.kneeY, man.kneeY, woman.kneeY },
        { "hipY", ref.hipY, man.hipY, woman.hipY }, { "pelvisY", ref.pelvisY, man.pelvisY, woman.pelvisY },
        { "chestY", ref.chestY, man.chestY, woman.chestY }, { "clavicleY", ref.clavicleY, man.clavicleY, woman.clavicleY },
        { "shoulderY", ref.shoulderY, man.shoulderY, woman.shoulderY }, { "neckY", ref.neckY, man.neckY, woman.neckY },
        { "headY", ref.headY, man.headY, woman.headY }, { "eyeY", ref.eyeY, man.eyeY, woman.eyeY },
        { "hipX", ref.hipX, man.hipX, woman.hipX }, { "shoulderX", ref.shoulderX, man.shoulderX, woman.shoulderX },
        { "upperArm", ref.upperArm, man.upperArm, woman.upperArm }, { "forearm", ref.forearm, man.forearm, woman.forearm },
        { "hand", ref.hand, man.hand, woman.hand }, { "ballZ", ref.ballZ, man.ballZ, woman.ballZ },
        { "head, chin to crown", 0.232f, 0.232f * man.headSize, 0.232f * woman.headSize } };
    std::printf("\n| 1.79 m | reference | man | cm | woman | cm |\n| --- | --- | --- | --- | --- | --- |\n");
    for (const Row& r : rows)
        std::printf("| %s | %.1f | %.1f | %+.1f | %.1f | %+.1f |\n", r.name, 100 * r.a, 100 * r.b, 100 * (r.b - r.a), 100 * r.c, 100 * (r.c - r.a));
    std::printf("\n| who | height | heads | hip | sitting | shoulders/head | arm | BMI | thigh | chest | belly |\n");
    const BodySpec row[] = { person(2, 0), person(4, 1), person(6, 0), person(8, 1), person(10, 0), person(12, 1), person(14, 0), person(16, 1),
        person(30, 1, 1.50f), person(30, 0, 1.50f), person(30, 1, 1.63f), person(30, 0, 1.63f), person(30, 1, 1.76f), person(30, 0, 1.76f),
        person(30, 1, 1.90f), person(30, 0, 1.90f), person(30, 1, 2.05f), person(30, 0, 2.05f), person(75, 1), person(75, 0) };
    for (const BodySpec& s : row) {
        const BodyPlan p = planFor(s);
        std::printf("| %s %.0f | %.3f | %.2f | %.3f | %.3f | %.2f | %.3f | %.1f | %.2f | %.2f | %.2f |\n", s.female > 0.5f ? "f" : "m", s.age, p.height,
                    p.height / (0.232f * p.headSize), p.hipY / p.height, sittingOf(p) / p.height, readOff(p, 7) / (0.232f * p.headSize),
                    (p.upperArm + p.forearm + p.hand) / p.height, p.bmi, p.at(BodyZone::Thigh).x, p.at(BodyZone::Chest).x, p.at(BodyZone::Belly).x);
    }
}

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "-table")) { printTables(); return 0; }
    testOldBuildUntouched();
    testReferencePlanIsTheOldRig();
    testChildren();
    testStature();
    testShares();
    testTallAndShort();
    testSpread();
    testSmooth();
    testFlesh();
    testAnybody();
    testOldAge();
    testHeightAlone();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
