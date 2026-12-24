// =============================================================================
//  person_logic.cpp - is a person of any age one consistent person?
//
//  Mass, strength, speed, centre of mass and the spread of a population against
//  published tables. A table that a number was MADE from proves nothing, so
//  every check says which kind it is: "own" (the curve still says what its
//  source says) or "other" (a table the code has never seen).
//  Sources: docs/skeleton/person.md.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\person_logic.cpp
//        src\game\Physique.cpp src\game\Person.cpp src\game\Character.cpp
//        src\anim\BodyPlan.cpp
//        /Fobuild\tobj\ /Fe:build\person_logic.exe
// =============================================================================
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <chrono>
#include <vector>
#include "../src/game/Character.h"
#include "../src/game/Person.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-62s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

struct Hash {
    uint64_t h = 1469598103934665603ull;
    void add(float f) {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        for (int i = 0; i < 4; ++i) { h ^= (u >> (8 * i)) & 255u; h *= 1099511628211ull; }
    }
    void add(const Physique& p) {
        const float v[] = {
            p.height, p.mass, p.build, p.scale(), p.bmi(), p.volume(), p.radius(), p.comHeight(),
            p.legLength(), p.armLength(), p.shoulderHeight(), p.eyeHeight(), p.dragArea(), p.leanMass(),
            p.strengthPerKg(), p.speedScale(), p.accelScale(), p.turnScale(), p.strideScale(),
            p.fistMass(), p.reach(), p.stability() };
        for (float f : v) add(f);
    }
};

// Everything makePhysique and randomPhysique gave before a Physique knew an
// age: the crowd is dealt out of this very sequence.
static void testAdultsUntouched() {
    std::printf("[adults are the same bodies as before, bit for bit]\n");
    Hash d, m, r;
    d.add(Physique());
    for (int i = 0; i <= 120; ++i)
        for (int j = 0; j <= 40; ++j) m.add(makePhysique(1.20f + 0.01f * (float)i, -1.6f + 0.1f * (float)j));
    uint32_t last = 0;
    for (uint32_t seed : { 1u, 7u, 12345u, 0xDEADBEEFu }) {
        uint32_t rng = seed;
        for (int i = 0; i < 5000; ++i) r.add(randomPhysique(rng));
        last ^= rng;
    }
    std::printf("      0x%016llxull 0x%016llxull 0x%016llxull 0x%08xu\n", (unsigned long long)d.h,
                (unsigned long long)m.h, (unsigned long long)r.h, last);
    check(d.h == 0xf85695b8875533f2ull, "the default body", 0);
    check(m.h == 0xa6065c82433e244eull, "makePhysique, 4961 bodies", 0);
    check(r.h == 0x64f05d513300e678ull, "randomPhysique, 20000 bodies", 0);
    check(last == 0x56d09350u, "and the random numbers it used up", 0);
}

// ---------------------------------------------------------------------------
static BodySpec someone(float age, float female, float height = 0.0f, float build = 0.0f) {
    BodySpec s;
    s.age = age; s.female = female; s.height = height; s.build = build;
    return s;
}
static double off(double got, double want) { return (got / want - 1.0) * 100.0; }

// Weight for age, CDC 2000, the median, kg. The code holds stature and body
// mass index; this third table of the same survey was fitted on its own.
struct WeightRow { float age, male, female; };
static const WeightRow kWeight[] = {
    {  2.00f, 12.67f, 12.06f }, {  4.04f, 16.32f, 15.88f }, {  6.04f, 20.78f, 20.34f }, {  8.04f, 25.75f, 25.76f },
    { 10.04f, 32.09f, 33.06f }, { 12.04f, 40.67f, 41.83f }, { 14.04f, 51.23f, 49.49f }, { 16.04f, 61.10f, 53.95f },
    { 18.04f, 67.29f, 56.23f }, { 20.00f, 70.60f, 58.22f } };

static void testMassByAge() {
    std::printf("[mass by age: a typical child weighs what the chart says, other]\n");
    double worst = 0;
    for (const WeightRow& r : kWeight) {
        const Person m = makePerson(someone(r.age, 0.0f)), w = makePerson(someone(r.age, 1.0f));
        const double a = off(m.phys.mass, r.male), b = off(w.phys.mass, r.female);
        std::printf("      %5.1f y  boy %5.1f kg (%+5.1f%%)   girl %5.1f kg (%+5.1f%%)\n", r.age, m.phys.mass, a, w.phys.mass, b);
        worst = std::max(worst, std::max(std::fabs(a), std::fabs(b)));
    }
    check(worst < 5.0, "furthest from the median weight, %", worst);

    // A grown man of build 0 is the man makePhysique always made.
    const Physique old = makePhysique(1.79f, 0.0f);
    const Person now = makePerson(someone(30.0f, 0.0f, 1.79f));
    check(std::fabs(off(now.phys.mass, old.mass)) < 0.01, "a man of 30, 1.79 m, against makePhysique, % mass", off(now.phys.mass, old.mass));
    check(std::fabs(off(now.phys.strengthPerKg(), old.strengthPerKg())) < 0.5, "... strength", off(now.phys.strengthPerKg(), old.strengthPerKg()));
    check(std::fabs(off(now.phys.comHeight(), old.comHeight())) < 0.5, "... centre of mass", off(now.phys.comHeight(), old.comHeight()));
    check(std::fabs(off(now.phys.speedScale(), old.speedScale())) < 2.0, "... speed", off(now.phys.speedScale(), old.speedScale()));

    // More build is more of everything, at any age, and the way back is right.
    bool rises = true;
    double back = 0;
    for (int age = 2; age <= 90; ++age)
        for (int sex = 0; sex < 2; ++sex) {
            float last = 0.0f;
            for (float b = kMinBuild; b <= kMaxBuild + 1e-3f; b += 0.1f) {
                const float v = bodyMassIndexFor((float)age, (float)sex, b);
                rises = rises && v > last && std::isfinite(v);
                last = v;
                back = std::max(back, (double)std::fabs(buildForIndex((float)age, (float)sex, v) - clampf(b, kMinBuild, kMaxBuild)));
            }
        }
    check(rises, "a heavier build is always a heavier body", 0);
    check(back < 2e-3, "index to build and back, worst", back);
}

// ---------------------------------------------------------------------------
// Standing centre of mass, percent of stature: Snyder 1975, combined sexes,
// the mean of each age group. The code holds the drawn curve, not these.
struct ComRow { float age, share, sd; };
static const ComRow kBoard[] = {
    { 2.75f, 59.2f, 2.2f }, { 3.8f, 59.1f, 1.9f }, { 4.8f, 59.1f, 1.8f }, { 5.8f, 59.2f, 1.4f }, { 6.8f, 58.6f, 1.2f },
    { 7.5f, 58.3f, 1.5f }, { 8.5f, 58.0f, 1.3f }, { 9.5f, 57.7f, 1.0f }, { 10.5f, 57.5f, 0.9f }, { 11.5f, 57.6f, 1.0f },
    { 12.5f, 57.7f, 1.4f } };

static void testCentreOfMass() {
    std::printf("[the centre of mass: a child's is higher in the body]\n");
    // The engine stands its man at 0.552; the board has the same man at 0.567.
    double worst = 0, worstJoints = 0;
    const double man = comOfPlan(makePerson(someone(30, 0)).plan, segmentShares(30)) / makePerson(someone(30, 0)).plan.height;
    for (const ComRow& r : kBoard) {
        double got = 0, joints = 0;
        for (int sex = 0; sex < 2; ++sex) {
            const Person p = makePerson(someone(r.age, (float)sex));
            got    += 0.5 * p.phys.comHeight() / p.phys.height;
            joints += 0.5 * comOfPlan(p.plan, segmentShares(r.age)) / p.plan.height;
        }
        got *= 100.0 * 0.567 / 0.552;
        joints *= 56.7 / man;
        std::printf("      %5.1f y  board %.1f +- %.1f   Physique %.1f   out of joints and shares %.1f\n", r.age, r.share, r.sd, got, joints);
        worst = std::max(worst, std::fabs(got - r.share));
        worstJoints = std::max(worstJoints, std::fabs(joints - r.share));
    }
    check(worst < 0.8, "Physique against the board, % of stature, own", worst);
    check(worstJoints < 2.0, "joints and mass shares against the board, other", worstJoints);

    BodySpec s = someone(30, 0, 1.79f);
    const float usual = makePerson(s).phys.comHeight();
    s.legs = 2.0f;
    check(makePerson(s).phys.comHeight() > usual + 0.005f, "longer legs lift it, metres", makePerson(s).phys.comHeight() - usual);
}

static void testSegments() {
    std::printf("[shares of the mass]\n");
    double sum = 0;
    bool lighter = true;
    float last = 1.0f;
    for (float age = 2.0f; age <= 90.0f; age += 0.25f) {
        const SegmentShares s = segmentShares(age);
        sum = std::max(sum, std::fabs((double)s.total() - 1.0));
        lighter = lighter && s.head <= last + 1e-6f;
        last = s.head;
    }
    check(sum < 1e-5, "they add up to one at every age, off by", sum);
    check(lighter, "the head only ever gets lighter against the rest", 0);
    // 15 years, Jensen 1986: not used, his 15 and 18 do not agree with the
    // sixteen parts the engine has. Printed so that nobody forgets.
    const SegmentShares t = segmentShares(15.0f);
    std::printf("      15 y, Jensen in brackets: head %.1f (6.7) trunk %.1f (41.6) arm %.1f (3.5) thigh %.1f (12.1) shin %.1f (5.6)\n",
                100 * t.head, 100 * t.trunk, 100 * t.upperArm, 100 * t.thigh, 100 * t.shin);
    const SegmentShares a = segmentShares(30.0f);
    check(a.head == 0.081f && a.trunk == 0.497f && a.thigh == 0.100f && a.shin == 0.0465f && a.foot == 0.0145f &&
          a.upperArm == 0.028f && a.forearm == 0.016f && a.hand == 0.006f, "a grown body is the table in BodyTypes.cpp", a.total());
}

// ---------------------------------------------------------------------------
// The engine's own runner over twenty metres from standing.
static double dash20(const Physique& p) {
    Character c;
    c.init(Vec3(), 0.0f);
    c.applyPhysique(p);
    c.config.sprintSpeed *= p.sprintScale() / p.speedScale();      // the line Character::applyPhysique gets
    const float dt = 1.0f / 240.0f;
    float t = 0.0f;
    while (c.state().pos.z < 20.0f && t < 30.0f) { c.update(Vec3(0, 0, 1), 2, dt); t += dt; }
    return t;
}

static void testStrengthAndSpeed() {
    std::printf("[strength and speed by age]\n");
    // A body of that age squeezes what was measured: grip follows strength per
    // kilogram times the kilograms.
    const Person man = makePerson(someone(30, 0));
    const double perUnit = 51.0 / (man.phys.strengthPerKg() * man.phys.mass);
    double worst = 0;
    for (const float age : { 5.0f, 10.0f, 15.0f, 20.0f, 30.0f, 50.0f, 65.0f, 75.0f, 85.0f })
        for (int sex = 0; sex < 2; ++sex) {
            const Person p = makePerson(someone(age, (float)sex));
            const double kg = p.phys.strengthPerKg() * p.phys.mass * perUnit;
            worst = std::max(worst, std::fabs(off(kg, gripStrength(age, (float)sex))));
        }
    check(worst < 8.0, "grip of a typical body against Dodds 2014, %, own", worst);

    struct Walk { float age, male, female; };
    // Children: Sutherland, Rygelova, Lythgo. Grown: Bohannon and Andrews 2011.
    const Walk walks[] = { { 2, .77f, .77f }, { 3, .87f, .87f }, { 4, 1.02f, 1.02f }, { 5, 1.065f, 1.065f }, { 6, 1.13f, 1.13f },
                           { 7, 1.19f, 1.19f }, { 25, 1.36f, 1.34f }, { 35, 1.43f, 1.34f }, { 45, 1.43f, 1.39f }, { 55, 1.43f, 1.31f },
                           { 65, 1.34f, 1.24f }, { 75, 1.26f, 1.13f }, { 85, .97f, .94f } };
    double walkOff = 0;
    for (const Walk& w : walks) {
        const double m = 1.4125 * makePerson(someone(w.age, 0)).phys.speedScale(), f = 1.4125 * makePerson(someone(w.age, 1)).phys.speedScale();
        std::printf("      %4.0f y  walks at %.2f / %.2f m/s, measured %.2f / %.2f\n", w.age, m, f, w.male, w.female);
        walkOff = std::max(walkOff, std::max(std::fabs(off(m, w.male)), std::fabs(off(f, w.female))));
    }
    check(walkOff < 10.0, "comfortable walk against the tables, worst %", walkOff);

    // Twenty metres, seconds: Duenas-Dorado 2026. The runner's own acceleration
    // and strength are in it, so this is more than the speed table read back.
    struct Run { float age, male, female; };
    const Run runs[] = { { 7.5f, 4.73f, 4.99f }, { 8.5f, 4.40f, 4.65f }, { 9.5f, 4.23f, 4.70f }, { 10.5f, 3.93f, 4.25f },
                         { 12.5f, 3.94f, 3.99f }, { 13.5f, 3.55f, 4.00f }, { 14.5f, 3.21f, 3.59f }, { 15.5f, 3.17f, 3.88f }, { 16.5f, 3.28f, 3.66f } };
    const double man20 = dash20(man.phys);
    double runOff = 0;
    for (const Run& r : runs) {
        const double m = dash20(makePerson(someone(r.age, 0)).phys) / man20, f = dash20(makePerson(someone(r.age, 1)).phys) / man20;
        std::printf("      %4.1f y  20 m in %.2f / %.2f s, measured %.2f / %.2f\n", r.age, m * man20, f * man20, r.male, r.female);
        runOff = std::max(runOff, std::max(std::fabs(off(m, r.male / 3.225)), std::fabs(off(f, r.female / 3.225))));
    }
    std::printf("      a man of 30: %.2f s, a man of 75: %.2f s\n", man20, dash20(makePerson(someone(75, 0)).phys));
    check(runOff < 12.0, "time over that of a grown man, worst %", runOff);

    // Per kilogram a child is weaker than a man and an old man weaker than both.
    const float s5 = makePerson(someone(5, 0)).phys.strengthPerKg(), s80 = makePerson(someone(80, 0)).phys.strengthPerKg();
    check(s5 > 0.5f && s5 < 0.8f, "a five year old, strength per kilogram", s5);
    check(s80 > 0.5f && s80 < 0.8f, "a man of eighty", s80);
}

// ---------------------------------------------------------------------------
static void testNoJumps() {
    std::printf("[nobody jumps on a birthday]\n");
    double mass = 0, com = 0, strength = 0, speed = 0, dash = 0;
    for (int sex = 0; sex < 2; ++sex) {
        Physique last = makePerson(someone(2.0f, (float)sex)).phys;
        for (float age = 2.1f; age <= 90.0f; age += 0.1f) {
            const Physique p = makePerson(someone(age, (float)sex)).phys;
            mass     = std::max(mass, std::fabs(off(p.mass, last.mass)));
            com      = std::max(com, std::fabs(off(p.comHeight() / p.height, last.comHeight() / last.height)));
            strength = std::max(strength, std::fabs(off(p.strengthPerKg(), last.strengthPerKg())));
            speed    = std::max(speed, std::fabs(off(p.speedScale(), last.speedScale())));
            dash     = std::max(dash, std::fabs(off(p.sprintScale(), last.sprintScale())));
            last = p;
        }
    }
    check(mass < 2.0, "a tenth of a year moves the mass by, %", mass);
    check(com < 0.3, "... the centre of mass, over the height", com);
    // A child of two grows by 1% of its height in that time, and learns to walk.
    check(strength < 1.5, "... the strength", strength);
    check(speed < 2.0, "... the walk", speed);
    check(dash < 2.5, "... the run", dash);
}

// ---------------------------------------------------------------------------
struct Many {
    std::vector<double> v;
    double mean() const { double s = 0; for (double x : v) s += x; return s / (double)v.size(); }
    double at(double q) { std::sort(v.begin(), v.end()); return v[(size_t)(q * (double)(v.size() - 1))]; }
};

static void testPopulation() {
    std::printf("[a street of people is as varied as the measured one]\n");
    // Weight, kg, percentiles 5 50 95: NHANES 2015-2018 tables 1, 3 and 5. The
    // code holds stature and index and how they go together, never a weight.
    struct Row { float from, to; bool woman; float h5, h50, h95, w5, w50, w95; };
    const Row rows[] = {
        {  6,  7, false, 109.6f, 118.0f, 128.4f, 17.9f, 22.5f, 34.1f }, {  6,  7, true, 109.1f, 119.3f, 127.1f, 16.9f, 22.4f, 34.8f },
        { 10, 11, false, 130.7f, 141.1f, 151.7f, 27.2f, 38.7f, 63.4f }, { 10, 11, true, 130.2f, 142.3f, 154.7f, 24.9f, 39.5f, 58.6f },
        { 16, 17, false, 160.1f, 172.6f, 185.8f, 50.9f, 66.8f, 102.0f }, { 16, 17, true, 151.9f, 161.7f, 172.7f, 47.7f, 61.8f, 97.7f },
        { 20, 30, false, 164.5f, 176.0f, 187.1f, 58.3f, 81.3f, 128.1f }, { 20, 30, true, 151.0f, 162.8f, 172.8f, 48.5f, 69.5f, 118.4f },
        { 30, 40, false, 163.5f, 176.7f, 188.7f, 65.0f, 89.7f, 139.9f }, { 30, 40, true, 151.2f, 162.6f, 173.4f, 50.3f, 73.3f, 127.6f },
        { 40, 50, false, 163.6f, 176.5f, 188.4f, 66.3f, 90.5f, 133.3f }, { 40, 50, true, 150.7f, 162.6f, 174.2f, 53.3f, 75.2f, 123.8f },
        { 50, 60, false, 162.8f, 175.3f, 187.7f, 63.2f, 89.6f, 130.6f }, { 50, 60, true, 150.7f, 160.9f, 171.4f, 49.2f, 74.6f, 121.1f },
        { 60, 70, false, 162.5f, 174.3f, 185.0f, 62.3f, 89.5f, 128.1f }, { 60, 70, true, 149.3f, 160.8f, 171.7f, 50.8f, 75.1f, 112.7f },
        { 70, 80, false, 161.5f, 173.1f, 184.7f, 60.5f, 85.3f, 119.0f }, { 70, 80, true, 147.5f, 157.9f, 168.1f, 50.7f, 73.2f, 107.3f } };
    uint32_t rng = 20261224u;
    double worstH = 0, worstMid = 0, worstTail = 0;
    for (const Row& r : rows) {
        PeopleMix mix;
        mix.ageMin = r.from; mix.ageMax = r.to; mix.female = r.woman ? 1.0f : 0.0f; mix.fadeFrom = 90.0f;
        Many h, w;
        for (int i = 0; i < 20000; ++i) {
            const BodySpec s = randomSpec(rng, mix);
            h.v.push_back(100.0 * s.height);
            w.v.push_back(bodyMassIndexFor(s.age, s.female, s.build) * sq(s.height));
        }
        const double e[6] = { h.at(.05) - r.h5, h.at(.5) - r.h50, h.at(.95) - r.h95, off(w.at(.05), r.w5), off(w.at(.5), r.w50), off(w.at(.95), r.w95) };
        std::printf("      %2.0f-%2.0f %s  height 5/50/95 off %+4.1f %+4.1f %+4.1f cm   weight %5.1f %5.1f %5.1f kg, off %+4.1f %+4.1f %+5.1f %%\n",
                    r.from, r.to, r.woman ? "women" : "men  ", e[0], e[1], e[2], w.at(.05), w.at(.5), w.at(.95), e[3], e[4], e[5]);
        for (int k = 0; k < 3; ++k) worstH = std::max(worstH, std::fabs(e[k]));
        worstMid = std::max(worstMid, std::fabs(e[4]));
        worstTail = std::max(worstTail, std::max(std::fabs(e[3]), std::fabs(e[5])));
    }
    check(worstH < 3.5, "height at the 5th, 50th, 95th percentile, worst cm", worstH);
    check(worstMid < 5.0, "median weight, worst %, other", worstMid);
    check(worstTail < 10.0, "5th and 95th percentile of weight, worst %, other", worstTail);

    // The street as it comes by default.
    Many h, w, age;
    int women = 0, minors = 0;
    double mh = 0, mw = 0;
    const int n = 40000;
    std::vector<Person> all;
    for (int i = 0; i < n; ++i) {
        const Person p = randomPerson(rng);
        h.v.push_back(p.phys.height); w.v.push_back(p.phys.mass); age.v.push_back(p.spec.age);
        all.push_back(p);
        women += p.spec.female > 0.5f; minors += p.spec.age < 18.0f;
    }
    mh = h.mean(); mw = w.mean();
    double shh = 0, sww = 0, shw = 0;
    for (int i = 0; i < n; ++i) { const double a = h.v[(size_t)i] - mh, b = w.v[(size_t)i] - mw; shh += a * a; sww += b * b; shw += a * b; }
    // planFor draws nobody above build 1.6: the weight people of that build
    // should have had. Zero once BodySpec carries the index itself.
    int cut = 0;
    double meant = 0;
    for (const Person& p : all) {
        const double m = bodyMassIndexFor(p.spec.age, p.spec.female, p.spec.build) * p.phys.height * p.phys.height;
        meant += m / n;
        cut += m > p.phys.mass * 1.01;
    }
    std::printf("      meant to weigh %.1f kg on average; %.1f%% of them are drawn and weighed lighter than they are\n", meant, 100.0 * cut / n);
    std::printf("      default street: %.2f +- %.3f m, %.1f +- %.1f kg, height and mass together %.2f, women %.2f, median age %.0f\n",
                mh, std::sqrt(shh / n), mw, std::sqrt(sww / n), shw / std::sqrt(shh * sww), (double)women / n, age.at(0.5));
    check(minors == 0, "no children unless somebody asks", minors);
    check(shw / std::sqrt(shh * sww) > 0.25, "the tall are heavier, correlation", shw / std::sqrt(shh * sww));

    // One step of the caller's dice per person, whatever comes out.
    uint32_t a = 77u, b = 77u;
    for (int i = 0; i < 1000; ++i) { randomPerson(a); b = b * 1664525u + 1013904223u; }
    check(a == b, "one person takes one random number", 0);
    PeopleMix same;
    same.spread = 0.0f; same.ageMin = same.ageMax = 40.0f; same.female = 0.0f;
    uint32_t c = 5u;
    const BodySpec x = randomSpec(c, same), y = randomSpec(c, same);
    check(x.height == y.height && x.build == y.build && x.legs == 0.0f && y.head == 0.0f, "no spread, no difference", x.height);
}

// ---------------------------------------------------------------------------
static bool sane(const Person& p) {
    const BodyPlan& b = p.plan;
    const Physique& q = p.phys;
    const float v[] = { q.mass, q.leanMass(), q.strengthPerKg(), q.speedScale(), q.sprintScale(), q.turnScale(), q.radius(),
                        q.comHeight(), q.legLength(), q.armLength(), q.eyeHeight(), q.shoulderHeight(), q.stability(), q.reach() };
    for (float f : v) if (!std::isfinite(f) || f <= 0.0f) return false;
    return q.height == b.height && q.legLength() == b.hipY && q.eyeHeight() == b.eyeY && q.leanMass() <= q.mass * 1.25f &&
           q.comHeight() > 0.45f * q.height && q.comHeight() < 0.65f * q.height && b.hipY < b.shoulderY && b.shoulderY < b.eyeY &&
           // Two: a grown man of 0.78 m, by the law of cross sections alone.
           b.eyeY < b.height && q.mass > 6.0f && q.mass < 260.0f && q.strengthPerKg() < 2.3f;
}

static void testAnybody() {
    std::printf("[anybody at all]\n");
    uint32_t r = 99u;
    auto u = [&r](float lo, float hi) { r = r * 1664525u + 1013904223u; return lerpf(lo, hi, (float)(r >> 8) / 16777216.0f); };
    int bad = 0;
    for (int i = 0; i < 100000; ++i) {
        BodySpec s;
        s.age = u(-5, 120); s.height = i % 3 ? u(0.3f, 2.8f) : 0.0f; s.female = u(-0.2f, 1.2f); s.build = u(-3, 7);
        s.legs = u(-4, 4); s.arms = u(-4, 4); s.shoulders = u(-4, 4); s.hips = u(-4, 4); s.head = u(-4, 4); s.hands = u(-4, 4); s.feet = u(-4, 4);
        const Person p = makePerson(s);
        if (!sane(p) && ++bad <= 6) {
            const BodyPlan& b = p.plan;
            std::printf("      bad: %.1f y %.2f m f %.2f build %.1f  legs %.1f arms %.1f head %.1f | %.0f kg lean %.0f S %.2f com %.3f hip %.3f shoulder %.3f neck %.3f eye %.3f\n",
                        p.spec.age, b.height, p.spec.female, p.spec.build, p.spec.legs, p.spec.arms, p.spec.head, p.phys.mass, p.phys.leanMass(),
                        p.phys.strengthPerKg(), p.phys.comHeight() / b.height, b.hipY, b.shoulderY, b.neckY, b.eyeY);
        }
    }
    check(bad == 0, "100 000 random specs, out of range too, bad ones", bad);
    PeopleMix all;
    all.ageMin = 2.0f;
    bad = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 20000; ++i) bad += !sane(randomPerson(r, all));
    std::printf("      one dealt person takes %.2f us\n",
                std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 20000.0);
    check(bad == 0, "20 000 dealt people from 2 to 85, bad ones", bad);
}

// ---------------------------------------------------------------------------
static bool sameSpec(const BodySpec& a, const BodySpec& b) {
    return a.age == b.age && a.height == b.height && a.female == b.female && a.build == b.build && a.legs == b.legs && a.arms == b.arms &&
           a.shoulders == b.shoulders && a.hips == b.hips && a.head == b.head && a.hands == b.hands && a.feet == b.feet;
}

static void testBytes() {
    std::printf("[sixteen bytes]\n");
    // The record of one particular person, written down: if this ever changes
    // without kSpecVersion changing, old saves have been broken.
    BodySpec s = someone(8.25f, 1.0f, 1.3f, -0.5f);
    s.legs = 1.0f; s.arms = -1.0f; s.shoulders = 0.5f; s.hips = -0.5f; s.head = 2.5f; s.hands = -2.5f; s.feet = 0.02f;
    uint8_t b[kSpecBytes];
    packSpec(s, b);
    const uint8_t want[kSpecBytes] = { 1, 0x39, 0x03, 0xC8, 0x32, 255, 0x3C, 0xF6, 50, 0xCE, 25, 0xE7, 125, 0x83, 1, 0 };
    std::printf("      ");
    for (uint8_t x : b) std::printf("%02x ", x);
    std::printf("\n");
    check(std::memcmp(b, want, kSpecBytes - 1) == 0, "layout of version 1", b[15]);

    uint32_t rng = 3u;
    PeopleMix all;
    all.ageMin = 2.0f;
    int lost = 0, twice = 0, caught = 0, flips = 0;
    double worst = 0;
    for (int i = 0; i < 20000; ++i) {
        const Person p = randomPerson(rng, all);
        BodySpec back;
        packSpec(p.spec, b);
        lost += !unpackSpec(b, sizeof(b), back) || !sameSpec(back, p.spec);
        const Person q = makePerson(back);
        twice += std::memcmp(&q.plan, &p.plan, sizeof(BodyPlan)) != 0 || q.phys.mass != p.phys.mass || q.phys.com != p.phys.com;
        worst = std::max(worst, (double)std::fabs(q.phys.height - p.spec.height));
        uint8_t d[kSpecBytes];
        std::memcpy(d, b, sizeof(b));
        d[i % kSpecBytes] ^= (uint8_t)(1u << (i / kSpecBytes % 8));
        ++flips;
        caught += !unpackSpec(d, sizeof(d), back);
    }
    check(lost == 0, "20 000 people through the bytes and back, changed", lost);
    check(twice == 0, "and the body built from them, not the same to the bit", twice);
    check(caught == flips, "one wrong bit is always noticed, of 20 000", caught);

    BodySpec keep = s;
    packSpec(s, b);
    check(!unpackSpec(b, 15, keep) && !unpackSpec(nullptr, 16, keep) && sameSpec(keep, s), "a short record is refused and touches nothing", 0);
    b[0] = 2;
    check(!unpackSpec(b, 16, keep), "so is a version nobody knows", 0);
    double index = 0;
    for (float age : { 4.0f, 12.0f, 30.0f, 70.0f })
        for (float bmi : { 16.0f, 22.0f, 27.0f }) {
            BodySpec w;
            w.age = age; w.female = 1.0f; w.bmi = bmi;
            const float back = makePerson(w).phys.bmi();
            index = std::max(index, (double)std::fabs(back - clampf(bmi, bodyMassIndexFor(age, 1.0f, kMinBuild), bodyMassIndexFor(age, 1.0f, kMaxBuild))));
        }
    check(index < 0.01, "somebody whose index is said outright has it", index);
    BodySpec nan;
    nan.age = std::nanf(""); nan.height = std::nanf(""); nan.build = std::nanf(""); nan.legs = std::nanf("");
    check(sane(makePerson(nan)), "not-a-number becomes an ordinary man", makePerson(nan).phys.height);
}

int main() {
    testAdultsUntouched();
    testMassByAge();
    testCentreOfMass();
    testSegments();
    testStrengthAndSpeed();
    testNoJumps();
    testPopulation();
    testAnybody();
    testBytes();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
