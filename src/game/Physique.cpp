#include "Physique.h"

namespace pm {

// BMI at an average build, and how far a build moves it. 23 is the middle of
// the healthy band; +-1 build lands on 18 and 28, which is the range you
// actually see walking down a street.
static const float kBmiMid    = 23.0f;
static const float kBmiSpread = 5.0f;

Physique makePhysique(float height, float build) {
    Physique p;
    p.height = clampf(height, 1.35f, 2.10f);
    p.build  = clampf(build, -1.4f, 1.6f);
    p.mass   = (kBmiMid + kBmiSpread * p.build) * sq(p.height);
    return p;
}

Physique randomPhysique(uint32_t& rng) {
    auto next = [&rng]() {
        rng = rng * 1664525u + 1013904223u;
        return (float)((rng >> 8) & 0xFFFFFF) / 16777216.0f;
    };
    // Two rolls averaged is close enough to a bell curve, and it cannot throw
    // a 2.4 m outlier the way a real normal can.
    auto bell = [&next]() { return (next() + next() - 1.0f); };   // -1..1, peaked at 0

    const float height = 1.740f + bell() * 0.135f;    // ~1.60 .. 1.88, a few outside
    const float build  = bell() * 1.1f;
    return makePhysique(height, build);
}

// ===========================================================================
//  Any age. The tables are read off the publications named beside them; the
//  full references are in docs/skeleton/person.md.
// ===========================================================================
namespace {

struct Row2 { float age, male, female; };

template <int N>
float along(const Row2 (&t)[N], float age, float female) {
    int i = 1;
    while (i < N - 1 && age > t[i].age) ++i;
    const Row2& a = t[i - 1];
    const Row2& b = t[i];
    const float u = saturate((age - a.age) / (b.age - a.age));
    return lerpf(lerpf(a.male, b.male, u), lerpf(a.female, b.female, u), saturate(female));
}

// Median stature, m: CDC 2000 growth charts.
const Row2 kStature[] = {
    {  2.0f, 0.8645f, 0.8498f }, {  4.0f, 1.0251f, 1.0103f }, {  6.0f, 1.1566f, 1.1501f },
    {  8.0f, 1.2812f, 1.2783f }, { 10.0f, 1.3882f, 1.3821f }, { 12.0f, 1.4931f, 1.5149f },
    { 14.0f, 1.6414f, 1.6048f }, { 16.0f, 1.7361f, 1.6257f }, { 18.0f, 1.7619f, 1.6313f },
    { 20.0f, 1.7685f, 1.6334f },
};

// Leg over stature as it grows (Schepens 1998), put on the hip joint of this
// engine: the adult of the paper has 0.529, the reference rig 0.5196.
const Row2 kLegShare[] = {
    {  2.0f, 0.466f, 0.466f }, {  2.5f, 0.470f, 0.470f }, {  4.4f, 0.487f, 0.487f }, {  6.1f, 0.508f, 0.508f },
    {  8.1f, 0.510f, 0.510f }, { 10.0f, 0.526f, 0.526f }, { 11.5f, 0.534f, 0.534f }, { 13.5f, 0.533f, 0.533f },
    { 16.0f, 0.528f, 0.528f }, { 20.0f, 0.5196f, 0.5196f },
};

// Hand grip, median, kg: Dodds 2014, twelve British studies, 49 964 people.
const Row2 kGrip[] = {
    {  5.0f,  8.0f,  8.0f }, { 10.0f, 17.0f, 16.0f }, { 15.0f, 29.0f, 24.0f }, { 20.0f, 40.0f, 28.0f },
    { 25.0f, 48.0f, 30.0f }, { 30.0f, 51.0f, 31.0f }, { 35.0f, 51.0f, 31.0f }, { 40.0f, 50.0f, 31.0f },
    { 45.0f, 49.0f, 30.0f }, { 50.0f, 48.0f, 29.0f }, { 55.0f, 47.0f, 28.0f }, { 60.0f, 45.0f, 27.0f },
    { 65.0f, 43.0f, 25.0f }, { 70.0f, 39.0f, 24.0f }, { 75.0f, 35.0f, 21.0f }, { 80.0f, 32.0f, 19.0f },
    { 85.0f, 29.0f, 17.0f }, { 90.0f, 25.0f, 14.0f },
};

// Comfortable walking over what the leg alone says. Children: Sutherland 1980,
// Rygelova 2023, Lythgo 2011. Grown: Bohannon and Andrews 2011.
const Row2 kPace[] = {
    {  2.0f, 0.83f, 0.83f }, {  3.0f, 0.92f, 0.92f }, {  4.0f, 0.99f, 0.99f }, {  5.0f, 1.00f, 1.00f },
    { 60.0f, 1.00f, 1.00f }, { 65.0f, 0.95f, 0.93f }, { 75.0f, 0.89f, 0.86f }, { 85.0f, 0.70f, 0.72f },
};

// Twenty metres flat out from standing, speed over that of a man of twenty.
// 7 to 16: Duenas-Dorado 2026, medians. Under 7: preschool field tests. At 2:
// carried on. 2 and the smoothing between years are the only guesses here.
const Row2 kSprint[] = {
    {  2.0f, 0.400f, 0.400f }, {  3.0f, 0.462f, 0.460f }, {  4.0f, 0.514f, 0.510f }, {  5.0f, 0.552f, 0.550f },
    {  6.0f, 0.610f, 0.590f }, {  7.0f, 0.677f, 0.641f }, {  8.0f, 0.727f, 0.680f }, {  9.0f, 0.765f, 0.710f },
    { 10.0f, 0.800f, 0.750f }, { 12.0f, 0.840f, 0.800f }, { 13.0f, 0.900f, 0.820f }, { 14.0f, 0.970f, 0.850f },
    { 15.0f, 1.000f, 0.860f }, { 30.0f, 1.000f, 0.860f },
    // Growing old: the fastest walk falls to 0.56 past eighty and to 0.72 by
    // the late sixties (two surveys); the run is taken to follow it.
    { 70.0f, 0.720f, 0.619f }, { 85.0f, 0.560f, 0.482f }, { 90.0f, 0.520f, 0.447f },
};

// Centre of mass over stature, on the same balance board: children Snyder 1975
// (combined sexes, the smoothed curve), adults Cotton. Lying down lifts it a
// little, so only the ratio to the grown man is used.
const Row2 kComShare[] = {
    {  2.0f, 0.588f, 0.588f }, {  4.0f, 0.592f, 0.592f }, {  5.0f, 0.592f, 0.592f }, {  6.0f, 0.591f, 0.591f },
    {  7.0f, 0.588f, 0.588f }, {  8.0f, 0.584f, 0.584f }, {  9.0f, 0.580f, 0.580f }, { 10.0f, 0.576f, 0.576f },
    { 11.0f, 0.574f, 0.574f }, { 12.0f, 0.574f, 0.574f }, { 18.0f, 0.567f, 0.561f },
};

// Body mass index against age: CDC 2000, the L, M and S of the growth chart.
struct RowLms { float age, L, M, S; };
const RowLms kBmiMale[] = {
    {  2.0f, -2.0112f, 16.575f, 0.080592f }, {  3.0f, -1.4200f, 16.000f, 0.072634f }, {  4.0f, -1.7149f, 15.628f, 0.071889f },
    {  5.0f, -2.6152f, 15.419f, 0.075992f }, {  6.0f, -3.2117f, 15.384f, 0.083048f }, {  7.0f, -3.3232f, 15.513f, 0.092131f },
    {  8.0f, -3.1831f, 15.782f, 0.10209f },  {  9.0f, -2.9711f, 16.167f, 0.11172f },  { 10.0f, -2.7656f, 16.646f, 0.12011f },
    { 11.0f, -2.5906f, 17.201f, 0.12673f },  { 12.0f, -2.4474f, 17.815f, 0.13139f },  { 13.0f, -2.3295f, 18.472f, 0.13414f },
    { 14.0f, -2.2274f, 19.158f, 0.13525f },  { 15.0f, -2.1323f, 19.858f, 0.13511f },  { 16.0f, -2.0390f, 20.558f, 0.13420f },
    { 17.0f, -1.9491f, 21.242f, 0.13306f },  { 18.0f, -1.8747f, 21.896f, 0.13229f },  { 19.0f, -1.8351f, 22.501f, 0.13257f },
    { 20.0f, -1.8423f, 23.020f, 0.13454f },
};
const RowLms kBmiFemale[] = {
    {  2.0f, -0.98661f, 16.423f, 0.085452f }, {  3.0f, -2.0968f, 15.699f, 0.078605f }, {  4.0f, -3.0185f, 15.299f, 0.078713f },
    {  5.0f, -3.3501f, 15.152f, 0.084300f },  {  6.0f, -3.2256f, 15.217f, 0.093803f }, {  7.0f, -2.9262f, 15.454f, 0.10533f },
    {  8.0f, -2.6172f, 15.827f, 0.11716f },   {  9.0f, -2.3609f, 16.306f, 0.12801f },  { 10.0f, -2.1713f, 16.862f, 0.13706f },
    { 11.0f, -2.0452f, 17.469f, 0.14387f },   { 12.0f, -1.9755f, 18.101f, 0.14836f },  { 13.0f, -1.9550f, 18.736f, 0.15071f },
    { 14.0f, -1.9771f, 19.353f, 0.15126f },   { 15.0f, -2.0349f, 19.931f, 0.15051f },  { 16.0f, -2.1192f, 20.453f, 0.14909f },
    { 17.0f, -2.2157f, 20.906f, 0.14772f },   { 18.0f, -2.3037f, 21.275f, 0.14727f },  { 19.0f, -2.3557f, 21.551f, 0.14872f },
    { 20.0f, -2.3450f, 21.717f, 0.15297f },
};
constexpr float kGrownIndex[2] = { 23.0f, 21.7f };       // build 0, man and woman

template <int N>
RowLms lmsAt(const RowLms (&t)[N], float age) {
    int i = 1;
    while (i < N - 1 && age > t[i].age) ++i;
    const RowLms& a = t[i - 1];
    const RowLms& b = t[i];
    const float u = saturate((age - a.age) / (b.age - a.age));
    return { age, lerpf(a.L, b.L, u), lerpf(a.M, b.M, u), lerpf(a.S, b.S, u) };
}

// The chart is fitted between the 3rd and the 97th percentile, and past them
// its power law runs away: beyond two deviations it goes on as a straight line.
constexpr float kChartEnd = 2.0f;
float chartValue(const RowLms& r, float z) {
    const float zc = clampf(z, -kChartEnd, kChartEnd);
    const float in = 1.0f + r.L * r.S * zc;
    const float v = r.M * std::pow(in, 1.0f / r.L);
    return v + (z - zc) * v * r.S / in;
}
float chartZ(const RowLms& r, float v) {
    const float lo = chartValue(r, -kChartEnd), hi = chartValue(r, kChartEnd);
    if (v > hi) return kChartEnd + (v - hi) / (hi * r.S / (1.0f + r.L * r.S * kChartEnd));
    if (v < lo) return -kChartEnd - (lo - v) / (lo * r.S / (1.0f - r.L * r.S * kChartEnd));
    return (std::pow(v / r.M, r.L) - 1.0f) / (r.L * r.S);
}

const RowLms (&chartOf(int sex))[19] { return sex ? kBmiFemale : kBmiMale; }

// Shares of the mass by age, percent, as measured: 6 and 18 Jensen 1989, 12
// Jensen 1986; 2 is the line between 6 and 12 carried back (a head of 24%,
// and 25% is what the head circumference says). Jensen cuts a grown body into
// parts a little differently from the sixteen of BodyTypes.cpp, so what is
// taken from him is how each share CHANGES with age.
struct RowShare { float age; SegmentShares s; };
const RowShare kShares[] = {
    {  2.0f, { 23.6f, 43.9f, 1.87f, 1.03f, 0.73f,  6.83f, 4.13f, 1.77f } },
    {  6.0f, { 18.2f, 43.0f, 2.40f, 1.30f, 0.80f,  8.50f, 4.60f, 1.90f } },
    { 12.0f, { 10.1f, 41.7f, 3.20f, 1.70f, 0.90f, 11.00f, 5.30f, 2.10f } },
    { 18.0f, {  7.0f, 44.6f, 3.60f, 1.90f, 0.90f, 11.40f, 4.80f, 1.70f } },
};
constexpr int kShareRows = (int)(sizeof(kShares) / sizeof(kShares[0]));
const SegmentShares kGrownShares = { 0.081f, 0.497f, 0.028f, 0.016f, 0.006f, 0.100f, 0.0465f, 0.0145f };

float legShareTypical(float age) { return along(kLegShare, age, 0.0f); }

// Lean mass on the scale leanMass() has always used: the reference man counts
// all of his mass, everybody else counts it as far as they are as lean as he is.
float leanOf(float age, float female, float height, float bmi) {
    const float ref = 1.0f - bodyFatShare(30.0f, 0.0f, kGrownIndex[0]);
    return bmi * sq(height) * (1.0f - bodyFatShare(age, female, bmi)) / ref;
}

// How hard a kilogram of lean body pulls, against a man of thirty: the measured
// grip over what the cross section of a typical body of that age would give.
float typicalLean(float age, float female) {
    return leanOf(age, female, along(kStature, age, female), bodyMassIndexFor(age, female, 0.0f));
}
float vigourAt(float age, float female) {
    const float lean = typicalLean(age, female) / typicalLean(30.0f, 0.0f);
    return gripStrength(age, female) / gripStrength(30.0f, 0.0f) / std::pow(lean, 0.667f);
}

} // namespace

float bodyMassIndexFor(float age, float female, float build) {
    const float b = clampf(build, kMinBuild, kMaxBuild);
    float v[2];
    for (int sex = 0; sex < 2; ++sex) {
        const float grown = kGrownIndex[sex] * (1.0f + b * kBmiSpread / kBmiMid);
        v[sex] = age >= 20.0f ? grown
                              : chartValue(lmsAt(chartOf(sex), age), chartZ(lmsAt(chartOf(sex), 20.0f), grown));
    }
    return lerpf(v[0], v[1], saturate(female));
}

float buildForIndex(float age, float female, float bmi) {
    // Rises all the way, so halving finds it; the two sexes are blended in
    // bodyMassIndexFor and have no closed inverse together.
    float lo = kMinBuild, hi = kMaxBuild;
    for (int i = 0; i < 24; ++i) {
        const float mid = 0.5f * (lo + hi);
        (bodyMassIndexFor(age, female, mid) < bmi ? lo : hi) = mid;
    }
    return 0.5f * (lo + hi);
}

float bodyFatShare(float age, float female, float bmi) {
    // Deurenberg 1991, densitometry of 1229 people from 7 to 83; one line for
    // children and one for the grown, joined between 14 and 18 instead of
    // jumping at 16. Heavy bodies come out a little fatter than they are.
    const float male = 1.0f - saturate(female);
    const float child = 1.51f * bmi - 0.70f * age - 3.6f * male + 1.4f;
    const float grown = 1.20f * bmi + 0.23f * age - 10.8f * male - 5.4f;
    return clampf(lerpf(child, grown, saturate((age - 14.0f) / 4.0f)) * 0.01f, 0.04f, 0.60f);
}

float gripStrength(float age, float female) {
    if (age >= 5.0f) return along(kGrip, age, female);
    // Under five nobody squeezes on command: the muscle of a five year old, on
    // the lean body the child has.
    const float k = typicalLean(age, female) / typicalLean(5.0f, female);
    return along(kGrip, 5.0f, female) * std::pow(k, 0.667f);
}

SegmentShares segmentShares(float age) {
    if (age >= kShares[kShareRows - 1].age) return kGrownShares;
    int i = 1;
    while (i < kShareRows - 1 && age > kShares[i].age) ++i;
    const RowShare& a = kShares[i - 1];
    const RowShare& b = kShares[i];
    const float u = saturate((age - a.age) / (b.age - a.age));
    const SegmentShares& end = kShares[kShareRows - 1].s;
    const auto part = [&](float SegmentShares::* m) { return kGrownShares.*m * lerpf(a.s.*m, b.s.*m, u) / (end.*m); };
    SegmentShares s;
    s.head     = part(&SegmentShares::head);
    s.trunk    = part(&SegmentShares::trunk);
    s.upperArm = part(&SegmentShares::upperArm);
    s.forearm  = part(&SegmentShares::forearm);
    s.hand     = part(&SegmentShares::hand);
    s.thigh    = part(&SegmentShares::thigh);
    s.shin     = part(&SegmentShares::shin);
    s.foot     = part(&SegmentShares::foot);
    const float k = 1.0f / s.total();
    for (float* v : { &s.head, &s.trunk, &s.upperArm, &s.forearm, &s.hand, &s.thigh, &s.shin, &s.foot }) *v *= k;
    return s;
}

Physique physiqueFor(float age, float female, float height, float build, float index) {
    Physique p;
    p.age    = clampf(age, 2.0f, 90.0f);
    p.female = saturate(female);
    p.height = clampf(height, 0.78f, 2.30f);
    p.build  = clampf(build, kMinBuild, kMaxBuild);
    const float bmi = index > 0.0f ? index : bodyMassIndexFor(p.age, p.female, p.build);
    p.mass = bmi * sq(p.height);
    p.lean = leanOf(p.age, p.female, p.height, bmi);
    p.leg  = legShareTypical(p.age) * p.height;
    p.com  = p.height * 0.552f * along(kComShare, p.age, p.female) / along(kComShare, 30.0f, 0.0f);
    p.vigour = vigourAt(p.age, p.female);
    p.pace   = along(kPace, p.age, p.female);
    // The sprint table is for the typical leg of that age; a longer one is
    // faster by the same square root, which sprintScale() adds.
    const float leg  = legShareTypical(p.age) * along(kStature, p.age, p.female);
    const float leg0 = legShareTypical(30.0f) * along(kStature, 30.0f, 0.0f);
    p.dash = along(kSprint, p.age, p.female) / std::sqrt(leg / leg0);
    return p;
}

} // namespace pm
