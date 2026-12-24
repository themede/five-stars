#include "Person.h"
#include <algorithm>
#include <cmath>
#include <type_traits>

namespace pm {

namespace {

// The thickness of the body and its weight have to come out of one index. A
// BodySpec that has a place for it gets it told; planFor() answers in plan.bmi
// with what it used, and that is what the person weighs.
template <class S, class = void> struct TellsIndex : std::false_type {};
template <class S> struct TellsIndex<S, std::void_t<decltype(std::declval<S&>().bmi)>> : std::true_type {};
template <class S> void tellIndex(S& s) {
    if constexpr (TellsIndex<S>::value) s.bmi = bodyMassIndexFor(s.age, s.female, s.build);
}
BodyPlan jointsOf(BodySpec s) {
    tellIndex(s);
    return planFor(s);
}

} // namespace

// ---------------------------------------------------------------------------
//  The centre of mass out of the joints.
// ---------------------------------------------------------------------------
float comOfPlan(const BodyPlan& p, const SegmentShares& s) {
    // Where along each part its own centre sits: Winter's shares for the limbs
    // (0.44 of the upper arm, 0.43 of the forearm, thigh and shin), the trunk
    // and the head by the middle of the box they fill.
    const float elbow = p.shoulderY - p.upperArm, wrist = elbow - p.forearm;
    float y = 0.0f;
    y += s.head  * lerpf(p.neckY, p.height, 0.60f);
    y += s.trunk * lerpf(p.hipY, p.neckY, 0.50f);
    y += 2.0f * s.upperArm * lerpf(p.shoulderY, elbow, 0.436f);
    y += 2.0f * s.forearm  * lerpf(elbow, wrist, 0.430f);
    y += 2.0f * s.hand     * (wrist - 0.5f * p.hand);
    y += 2.0f * s.thigh    * lerpf(p.hipY, p.kneeY, 0.433f);
    y += 2.0f * s.shin     * lerpf(p.kneeY, p.ankleY, 0.433f);
    y += 2.0f * s.foot     * 0.5f * p.ankleY;
    return y / s.total();
}

// ---------------------------------------------------------------------------
Person makePerson(const BodySpec& who) {
    Person r;
    r.spec = canonicalSpec(who);
    if (r.spec.height <= 0.0f) {
        r.spec.height = typicalHeight(r.spec.age, r.spec.female);
        r.spec = canonicalSpec(r.spec);
    }
    r.plan = jointsOf(r.spec);

    const BodySpec& s = r.spec;
    Physique& p = r.phys;
    p = physiqueFor(s.age, s.female, r.plan.height, s.build, r.plan.bmi);

    // Speeds first: physiqueFor compares a walk and a run with the typical leg
    // of that age, and the person's own leg then takes them up or down.
    p.leg      = r.plan.hipY;
    p.arm      = r.plan.upperArm + r.plan.forearm + r.plan.hand;
    p.shoulder = r.plan.shoulderY;
    p.eye      = r.plan.eyeY;

    // The board gives the centre of the usual body of that age; the joints say
    // how far this one is from it.
    BodySpec usual;
    usual.age = s.age;
    usual.female = s.female;
    usual.height = s.height;
    const SegmentShares shares = segmentShares(s.age);
    p.com += comOfPlan(r.plan, shares) - comOfPlan(jointsOf(usual), shares);
    return r;
}

// ===========================================================================
//  The population: NHANES 2015-2018 (NCHS Vital Health Stat 3(46), tables 7, 9,
//  11 for stature and 13, 14, 15 for the index). Nine percentiles of each age
//  were fitted with the three numbers of the LMS method; the fit is within 3%
//  of the published percentile almost everywhere (docs/skeleton/person.md).
// ===========================================================================
namespace {

struct Folk {
    float age;
    float L, M, S;       // body mass index
    float spread;        // of stature, over the median
    float together;      // correlation of stature and index
};
const Folk kMen[] = {
    {  2.5f, -4.6174f, 16.322f, 0.0799f, 0.0405f, 0.15f }, {  4.5f, -4.9485f, 16.057f, 0.0881f, 0.0420f, 0.20f },
    {  6.5f, -3.5300f, 16.315f, 0.1196f, 0.0440f, 0.35f }, {  8.5f, -1.9503f, 17.378f, 0.1665f, 0.0455f, 0.40f },
    { 10.5f, -1.2560f, 18.898f, 0.1966f, 0.0482f, 0.40f }, { 12.5f, -1.0622f, 20.249f, 0.2138f, 0.0502f, 0.40f },
    { 14.5f, -1.0194f, 21.891f, 0.2222f, 0.0475f, 0.30f }, { 16.5f, -1.4173f, 22.762f, 0.2096f, 0.0422f, 0.05f },
    { 18.5f, -1.5622f, 23.530f, 0.2061f, 0.0404f, 0.00f }, { 25.0f, -0.2953f, 26.641f, 0.2332f, 0.0400f, 0.00f },
    { 35.0f, -0.9661f, 28.867f, 0.2017f, 0.0425f, 0.00f }, { 45.0f, -1.0391f, 29.042f, 0.1822f, 0.0420f, 0.10f },
    { 55.0f, -0.8524f, 28.656f, 0.1919f, 0.0425f, 0.10f }, { 65.0f, -0.6062f, 28.956f, 0.1822f, 0.0410f, 0.15f },
    { 75.0f,  0.8126f, 29.015f, 0.1717f, 0.0395f, 0.15f }, { 85.0f, -0.3176f, 27.139f, 0.1613f, 0.0420f, 0.20f },
};
const Folk kWomen[] = {
    {  2.5f, -0.6530f, 16.155f, 0.0815f, 0.0412f, 0.15f }, {  4.5f, -1.9969f, 16.085f, 0.0972f, 0.0437f, 0.20f },
    {  6.5f, -2.5714f, 16.335f, 0.1354f, 0.0452f, 0.30f }, {  8.5f, -1.8530f, 17.433f, 0.1687f, 0.0462f, 0.40f },
    { 10.5f, -1.3140f, 19.025f, 0.1921f, 0.0495f, 0.45f }, { 12.5f, -0.8412f, 20.959f, 0.2078f, 0.0465f, 0.40f },
    { 14.5f, -1.2293f, 22.351f, 0.1940f, 0.0408f, 0.20f }, { 16.5f, -1.3706f, 23.535f, 0.2038f, 0.0398f, 0.00f },
    { 18.5f, -0.9746f, 24.707f, 0.2275f, 0.0397f, 0.05f }, { 25.0f, -0.5932f, 26.733f, 0.2674f, 0.0410f, 0.00f },
    { 35.0f, -0.7044f, 28.278f, 0.2549f, 0.0427f, 0.00f }, { 45.0f, -0.7921f, 29.033f, 0.2494f, 0.0430f, 0.00f },
    { 55.0f, -0.4701f, 28.817f, 0.2529f, 0.0420f, 0.00f }, { 65.0f, -0.1583f, 29.302f, 0.2273f, 0.0416f, 0.00f },
    { 75.0f, -0.4070f, 28.709f, 0.2103f, 0.0395f, 0.00f }, { 85.0f, -0.4769f, 27.030f, 0.2033f, 0.0401f, 0.00f },
};
constexpr int kFolkRows = (int)(sizeof(kMen) / sizeof(kMen[0]));

Folk folkAt(float age, bool woman) {
    const Folk* t = woman ? kWomen : kMen;
    int i = 1;
    while (i < kFolkRows - 1 && age > t[i].age) ++i;
    const Folk& a = t[i - 1];
    const Folk& b = t[i];
    const float u = saturate((age - a.age) / (b.age - a.age));
    return { age, lerpf(a.L, b.L, u), lerpf(a.M, b.M, u), lerpf(a.S, b.S, u),
             lerpf(a.spread, b.spread, u), lerpf(a.together, b.together, u) };
}

// Median stature of the grown, by decade. Under twenty it is typicalHeight().
struct Tall { float age, man, woman; };
const Tall kTall[] = {
    { 20.0f, 1.7600f, 1.6280f }, { 45.0f, 1.7650f, 1.6260f }, { 55.0f, 1.7530f, 1.6110f },
    { 65.0f, 1.7430f, 1.6050f }, { 75.0f, 1.7310f, 1.5790f }, { 85.0f, 1.7030f, 1.5580f },
};
float medianHeight(float age, bool woman) {
    constexpr int n = (int)(sizeof(kTall) / sizeof(kTall[0]));
    int i = 1;
    while (i < n - 1 && age > kTall[i].age) ++i;
    const Tall& a = kTall[i - 1];
    const Tall& b = kTall[i];
    const float u = saturate((age - a.age) / (b.age - a.age));
    const float grown = woman ? lerpf(a.woman, b.woman, u) : lerpf(a.man, b.man, u);
    if (age >= 20.0f) return grown;
    return lerpf(typicalHeight(age, woman ? 1.0f : 0.0f), grown, saturate((age - 17.0f) / 3.0f));
}

float indexOf(const Folk& f, float z) {
    // The power law is good as far as it was fitted, the 5th to the 95th
    // percentile; past two deviations it goes on as a straight line.
    const float zc = clampf(z, -2.0f, 2.0f);
    const float in = std::max(1.0f + f.L * f.S * zc, 0.05f);
    const float v = f.M * std::pow(in, 1.0f / f.L);
    return v + (z - zc) * v * f.S / in;
}

// A person's own dice, so that what one person needs never shifts the next.
struct Dice {
    uint64_t s;
    explicit Dice(uint32_t seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) {}
    float one() {                                             // 0 <= x < 1
        s += 0x9E3779B97F4A7C15ull;
        uint64_t z = s;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        z ^= z >> 31;
        return (float)(z >> 40) / 16777216.0f;
    }
    float bell(float limit) {                                 // a normal, redrawn past the limit
        for (int i = 0; i < 32; ++i) {
            const float r = std::sqrt(-2.0f * std::log(1.0f - one()));
            const float z = r * std::cos(2.0f * PI * one());
            if (std::fabs(z) <= limit) return z;
        }
        return 0.0f;
    }
};

} // namespace

float populationHeight(float age, float female, float z) {
    const float a = clampf(age, kPlanMinAge, kPlanMaxAge), f = saturate(female);
    const float man   = medianHeight(a, false) * (1.0f + folkAt(a, false).spread * z);
    const float woman = medianHeight(a, true) * (1.0f + folkAt(a, true).spread * z);
    return lerpf(man, woman, f);
}

float populationIndex(float age, float female, float z) {
    const float a = clampf(age, kPlanMinAge, kPlanMaxAge), f = saturate(female);
    return lerpf(indexOf(folkAt(a, false), z), indexOf(folkAt(a, true), z), f);
}

BodySpec randomSpec(uint32_t& rng, const PeopleMix& mix) {
    rng = rng * 1664525u + 1013904223u;                       // the step randomPhysique takes
    Dice d(rng);
    BodySpec s;

    s.female = d.one() < mix.female ? 1.0f : 0.0f;

    const float lo = clampf(std::min(mix.ageMin, mix.ageMax), kPlanMinAge, kPlanMaxAge);
    const float hi = clampf(std::max(mix.ageMin, mix.ageMax), kPlanMinAge, kPlanMaxAge);
    const auto likely = [&mix](float age) {
        return lerpf(1.0f, saturate(mix.oldest), saturate((age - mix.fadeFrom) / std::max(85.0f - mix.fadeFrom, 1.0f)));
    };
    s.age = lo;
    for (int i = 0; i < 64; ++i) {
        s.age = lerpf(lo, hi, d.one());
        if (d.one() <= likely(s.age)) break;
    }

    const Folk f = folkAt(s.age, s.female > 0.5f);
    const float k = clampf(mix.spread, 0.0f, 1.0f);
    const float tall = d.bell(2.6f);
    const float r = f.together;
    const float wide = r * tall + std::sqrt(1.0f - r * r) * d.bell(2.6f);
    s.height = populationHeight(s.age, s.female, tall * k);
    s.build  = buildForIndex(s.age, s.female, populationIndex(s.age, s.female, wide * k));

    // Long limbs come together. How much is a choice, not a measurement.
    const float limbs = d.bell(2.5f), own = d.bell(2.5f);
    s.legs      = k * limbs;
    s.arms      = k * clampf(0.5f * limbs + 0.866f * own, -2.5f, 2.5f);
    s.shoulders = k * d.bell(2.5f);
    s.hips      = k * d.bell(2.5f);
    s.head      = k * d.bell(2.5f);
    s.hands     = k * d.bell(2.5f);
    s.feet      = k * d.bell(2.5f);
    return canonicalSpec(s);
}

Person randomPerson(uint32_t& rng, const PeopleMix& mix) { return makePerson(randomSpec(rng, mix)); }

// ===========================================================================
//  Sixteen bytes.
// ===========================================================================
namespace {

constexpr float kAgeStep = 0.01f, kHeightStep = 0.0001f, kBuildStep = 0.0002f, kSdStep = 0.02f;

// A number that is not a number becomes the default instead of travelling on.
float sound(float v, float otherwise) { return std::isfinite(v) ? v : otherwise; }

void put16(uint8_t* p, int v) { p[0] = (uint8_t)(v & 255); p[1] = (uint8_t)((v >> 8) & 255); }
int  get16(const uint8_t* p) { return (int)p[0] | ((int)p[1] << 8); }
int  steps(float v, float step) { return (int)std::lround((double)v / (double)step); }

uint8_t checkSum(const uint8_t* p) {                          // CRC-8, polynomial 0x07
    uint8_t c = 0xFF;
    for (int i = 0; i < kSpecBytes - 1; ++i) {
        c = (uint8_t)(c ^ p[i]);
        for (int b = 0; b < 8; ++b) c = (uint8_t)((c & 0x80) ? (c << 1) ^ 0x07 : c << 1);
    }
    return c;
}

} // namespace

void packSpec(const BodySpec& w, uint8_t out[kSpecBytes]) {
    out[0] = kSpecVersion;
    put16(out + 1, steps(clampf(sound(w.age, 30.0f), kPlanMinAge, kPlanMaxAge), kAgeStep));
    const float h = sound(w.height, 0.0f);
    put16(out + 3, h > 0.0f ? steps(clampf(h, kPlanMinHeight, kPlanMaxHeight), kHeightStep) : 0);
    out[5] = (uint8_t)std::lround(saturate(sound(w.female, 0.0f)) * 255.0f);
    put16(out + 6, steps(clampf(sound(w.build, 0.0f), kMinBuild, kMaxBuild), kBuildStep));
    const float sd[7] = { w.legs, w.arms, w.shoulders, w.hips, w.head, w.hands, w.feet };
    for (int i = 0; i < 7; ++i) out[8 + i] = (uint8_t)(int8_t)steps(clampf(sound(sd[i], 0.0f), -2.5f, 2.5f), kSdStep);
    out[15] = checkSum(out);
}

bool unpackSpec(const uint8_t* b, size_t count, BodySpec& out) {
    if (!b || count < (size_t)kSpecBytes || b[0] != kSpecVersion || b[15] != checkSum(b)) return false;
    const int age = get16(b + 1), height = get16(b + 3);
    const int build = (int)(int16_t)(uint16_t)get16(b + 6);
    // The sum is right and the numbers are not: written by something else.
    if (age < steps(kPlanMinAge, kAgeStep) || age > steps(kPlanMaxAge, kAgeStep)) return false;
    if (height != 0 && (height < steps(kPlanMinHeight, kHeightStep) || height > steps(kPlanMaxHeight, kHeightStep))) return false;
    if (build < steps(kMinBuild, kBuildStep) || build > steps(kMaxBuild, kBuildStep)) return false;
    float sd[7];
    for (int i = 0; i < 7; ++i) {
        const int v = (int)(int8_t)b[8 + i];
        if (v < -125 || v > 125) return false;
        sd[i] = (float)v * kSdStep;
    }
    BodySpec s;
    s.age    = (float)age * kAgeStep;
    s.height = (float)height * kHeightStep;
    s.female = (float)b[5] / 255.0f;
    s.build  = (float)build * kBuildStep;
    s.legs = sd[0]; s.arms = sd[1]; s.shoulders = sd[2]; s.hips = sd[3];
    s.head = sd[4]; s.hands = sd[5]; s.feet = sd[6];
    out = s;
    return true;
}

BodySpec canonicalSpec(const BodySpec& who) {
    uint8_t b[kSpecBytes];
    packSpec(who, b);
    BodySpec s;
    unpackSpec(b, sizeof(b), s);
    return s;
}

} // namespace pm
