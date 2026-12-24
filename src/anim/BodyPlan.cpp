// =============================================================================
//  BodyPlan.cpp - who -> where the joints are, from measurements of people.
//
//  Every table here is a share of the stature that is the median for that age
//  and sex. Knots are measured children (Snyder 1977, 3900 of them), the last
//  one measured adults (ANSUR II, NHANES III), stature is the CDC growth chart.
//  Between knots runs a monotone cubic, so growing never jumps and never
//  overshoots. Where each number comes from, how a mark on the skin became a
//  joint and what is still a guess: docs/skeleton/proportions.md.
//
//  One rule for everything:
//
//      size = share(age, sex) * median(age, sex) * (height / median)^b * (1 + s*z)
//
//  b says how a part goes with stature among people of one age (legs grow
//  faster than stature, b = 1.18; the head hardly does, 0.35), so a boy of 1.40
//  at eight and a man of 1.40 are different bodies. s is the measured spread,
//  z the BodySpec's number of standard deviations.
// =============================================================================
#include "BodyPlan.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

// ---------------------------------------------------------------------------
//  Curves over age.
// ---------------------------------------------------------------------------
// Fritsch-Butland slopes: level at every peak, never past a neighbour, and
// level at the last knot, where growing is over.
float slopeAt(const float* x, const float* y, int n, int i) {
    if (i == n - 1) return 0.0f;
    const float h1 = x[i + 1] - x[i], d1 = (y[i + 1] - y[i]) / h1;
    if (i == 0) return d1;
    const float h0 = x[i] - x[i - 1], d0 = (y[i] - y[i - 1]) / h0;
    if (d0 * d1 <= 0.0f) return 0.0f;
    const float w0 = 2.0f * h1 + h0, w1 = h1 + 2.0f * h0;
    return (w0 + w1) / (w0 / d0 + w1 / d1);
}

float along(const float* x, const float* y, int n, float a) {
    if (a <= x[0]) return y[0];
    if (a >= x[n - 1]) return y[n - 1];
    int i = 0;
    while (a > x[i + 1]) ++i;
    const float h = x[i + 1] - x[i], t = (a - x[i]) / h, t2 = t * t, t3 = t2 * t;
    return y[i] * (2.0f * t3 - 3.0f * t2 + 1.0f) + y[i + 1] * (3.0f * t2 - 2.0f * t3) +
           h * (slopeAt(x, y, n, i) * (t3 - 2.0f * t2 + t) + slopeAt(x, y, n, i + 1) * (t3 - t2));
}

// Stature and BMI: CDC 2000 growth charts, medians, metres and kg/m2. A woman
// of twenty is still under the 23 that `build` 0 means for a grown person.
constexpr int kYears = 20;
const float kYear[kYears] = { 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 25 };
const float kStature[2][kYears] = {
    { 0.8645f, 0.9496f, 1.0222f, 1.0890f, 1.1539f, 1.2177f, 1.2788f, 1.3351f, 1.3862f, 1.4352f,
      1.4905f, 1.5609f, 1.6384f, 1.6994f, 1.7351f, 1.7529f, 1.7616f, 1.7660f, 1.7685f, 1.7685f },
    { 0.8498f, 0.9392f, 1.0075f, 1.0766f, 1.1471f, 1.2149f, 1.2759f, 1.3292f, 1.3799f, 1.4398f,
      1.5119f, 1.5715f, 1.6039f, 1.6186f, 1.6255f, 1.6291f, 1.6312f, 1.6325f, 1.6334f, 1.6334f } };
const float kBmi[2][kYears] = {
    { 16.58f, 16.04f, 15.65f, 15.43f, 15.38f, 15.50f, 15.76f, 16.13f, 16.60f, 17.15f,
      17.76f, 18.42f, 19.10f, 19.80f, 20.50f, 21.19f, 21.84f, 22.45f, 23.00f, 23.00f },
    { 16.42f, 15.75f, 15.32f, 15.16f, 15.20f, 15.43f, 15.79f, 16.26f, 16.81f, 17.42f,
      18.05f, 18.68f, 19.30f, 19.88f, 20.41f, 20.87f, 21.25f, 21.53f, 21.72f, 23.00f } };

constexpr int kKnots = 11;
const float kAge[kKnots] = { 2, 3, 4, 6, 8, 10, 12, 14, 16, 18, 21 };
struct Curve { float m[kKnots], f[kKnots]; };

// --- the skeleton, shares of the median stature -----------------------------
const Curve kHip = {
    { 0.4378f, 0.4538f, 0.4681f, 0.4893f, 0.5032f, 0.5160f, 0.5249f, 0.5274f, 0.5235f, 0.5202f, 0.5184f },
    { 0.4498f, 0.4649f, 0.4767f, 0.4920f, 0.5069f, 0.5182f, 0.5231f, 0.5217f, 0.5172f, 0.5147f, 0.5167f }};
const Curve kKnee = {
    { 0.2431f, 0.2439f, 0.2485f, 0.2613f, 0.2708f, 0.2771f, 0.2804f, 0.2791f, 0.2771f, 0.2763f, 0.2793f },
    { 0.2414f, 0.2506f, 0.2558f, 0.2636f, 0.2696f, 0.2739f, 0.2744f, 0.2732f, 0.2733f, 0.2758f, 0.2836f }};
const Curve kAnkle = {
    { 0.0364f, 0.0379f, 0.0389f, 0.0401f, 0.0404f, 0.0405f, 0.0407f, 0.0407f, 0.0408f, 0.0408f, 0.0410f },
    { 0.0340f, 0.0364f, 0.0381f, 0.0391f, 0.0387f, 0.0381f, 0.0378f, 0.0377f, 0.0378f, 0.0380f, 0.0382f }};
const Curve kNotch = {
    { 0.7596f, 0.7616f, 0.7697f, 0.7825f, 0.7928f, 0.8033f, 0.8091f, 0.8095f, 0.8105f, 0.8122f, 0.8191f },
    { 0.7605f, 0.7645f, 0.7716f, 0.7831f, 0.7944f, 0.8050f, 0.8070f, 0.8081f, 0.8096f, 0.8113f, 0.8164f }};
const Curve kUpperArm = {
    { 0.1833f, 0.1796f, 0.1785f, 0.1817f, 0.1851f, 0.1876f, 0.1891f, 0.1897f, 0.1900f, 0.1904f, 0.1910f },
    { 0.1737f, 0.1754f, 0.1766f, 0.1773f, 0.1791f, 0.1810f, 0.1826f, 0.1838f, 0.1847f, 0.1858f, 0.1882f }};
const Curve kForearm = {
    { 0.1398f, 0.1425f, 0.1444f, 0.1471f, 0.1484f, 0.1496f, 0.1509f, 0.1517f, 0.1520f, 0.1523f, 0.1526f },
    { 0.1410f, 0.1411f, 0.1416f, 0.1420f, 0.1422f, 0.1432f, 0.1440f, 0.1442f, 0.1444f, 0.1447f, 0.1459f }};
const Curve kHand = {
    { 0.1127f, 0.1127f, 0.1122f, 0.1106f, 0.1093f, 0.1090f, 0.1092f, 0.1090f, 0.1088f, 0.1090f, 0.1098f },
    { 0.1137f, 0.1124f, 0.1115f, 0.1097f, 0.1086f, 0.1084f, 0.1078f, 0.1071f, 0.1068f, 0.1072f, 0.1087f }};
const Curve kFoot = {
    { 0.1567f, 0.1580f, 0.1581f, 0.1569f, 0.1566f, 0.1575f, 0.1577f, 0.1559f, 0.1533f, 0.1526f, 0.1539f },
    { 0.1582f, 0.1570f, 0.1569f, 0.1558f, 0.1559f, 0.1555f, 0.1524f, 0.1485f, 0.1464f, 0.1462f, 0.1489f }};
const Curve kShoulders = {
    { 0.2290f, 0.2288f, 0.2274f, 0.2227f, 0.2205f, 0.2197f, 0.2197f, 0.2208f, 0.2236f, 0.2279f, 0.2356f },
    { 0.2419f, 0.2317f, 0.2265f, 0.2227f, 0.2208f, 0.2200f, 0.2192f, 0.2198f, 0.2213f, 0.2229f, 0.2250f }};
const Curve kHipHalf = {
    { 0.0474f, 0.0479f, 0.0485f, 0.0495f, 0.0501f, 0.0507f, 0.0508f, 0.0505f, 0.0502f, 0.0500f, 0.0498f },
    { 0.0494f, 0.0494f, 0.0495f, 0.0501f, 0.0507f, 0.0510f, 0.0510f, 0.0507f, 0.0504f, 0.0502f, 0.0502f }};
const Curve kHead = {
    { 0.1937f, 0.1861f, 0.1770f, 0.1609f, 0.1495f, 0.1417f, 0.1352f, 0.1300f, 0.1278f, 0.1272f, 0.1272f },
    { 0.1906f, 0.1819f, 0.1744f, 0.1583f, 0.1475f, 0.1401f, 0.1326f, 0.1288f, 0.1278f, 0.1276f, 0.1276f }};
const Curve kEye = {
    { 0.5895f, 0.5890f, 0.5882f, 0.5873f, 0.5791f, 0.5680f, 0.5547f, 0.5401f, 0.5271f, 0.5150f, 0.4997f },
    { 0.5915f, 0.5895f, 0.5859f, 0.5808f, 0.5704f, 0.5596f, 0.5505f, 0.5441f, 0.5376f, 0.5292f, 0.5146f }};

// --- the flesh, girths and widths at the BMI in kBaseBmi --------------------
const Curve kBaseBmi = {
    { 16.58f, 16.04f, 15.65f, 15.38f, 15.76f, 16.60f, 17.76f, 19.10f, 20.50f, 21.84f, 23.00f },
    { 16.42f, 15.75f, 15.32f, 15.20f, 15.79f, 16.81f, 18.05f, 19.30f, 20.41f, 21.25f, 23.00f }};
const Curve kNeckGirth = {
    { 0.2771f, 0.2554f, 0.2408f, 0.2222f, 0.2096f, 0.2020f, 0.1972f, 0.1957f, 0.1981f, 0.2026f, 0.2110f },
    { 0.2710f, 0.2512f, 0.2373f, 0.2203f, 0.2081f, 0.1993f, 0.1926f, 0.1891f, 0.1897f, 0.1919f, 0.1960f }};
const Curve kChestWide = {
    { 0.1806f, 0.1719f, 0.1647f, 0.1536f, 0.1489f, 0.1479f, 0.1485f, 0.1511f, 0.1552f, 0.1584f, 0.1605f },
    { 0.1835f, 0.1700f, 0.1631f, 0.1573f, 0.1552f, 0.1542f, 0.1546f, 0.1566f, 0.1590f, 0.1608f, 0.1614f }};
const Curve kChestGirth = {
    { 0.5640f, 0.5392f, 0.5210f, 0.4970f, 0.4849f, 0.4812f, 0.4832f, 0.4901f, 0.5041f, 0.5213f, 0.5476f },
    { 0.5675f, 0.5360f, 0.5153f, 0.4933f, 0.4853f, 0.4853f, 0.4861f, 0.4901f, 0.5000f, 0.5135f, 0.5387f }};
// Front to back at the nipples. A tape and callipers disagree here from study
// to study, but every one of them finds the same share of the girth from two
// years to twenty, and a girl's grows with her breast.
const Curve kChestDeep = {
    { 0.1356f, 0.1297f, 0.1253f, 0.1195f, 0.1153f, 0.1131f, 0.1136f, 0.1152f, 0.1185f, 0.1226f, 0.1287f },
    { 0.1359f, 0.1283f, 0.1234f, 0.1181f, 0.1134f, 0.1125f, 0.1120f, 0.1166f, 0.1235f, 0.1299f, 0.1388f }};
const Curve kWaistWide = {
    { 0.1772f, 0.1715f, 0.1672f, 0.1570f, 0.1537f, 0.1533f, 0.1530f, 0.1521f, 0.1529f, 0.1553f, 0.1614f },
    { 0.1861f, 0.1731f, 0.1659f, 0.1589f, 0.1576f, 0.1584f, 0.1599f, 0.1629f, 0.1667f, 0.1703f, 0.1728f }};
const Curve kWaistGirth = {
    { 0.5334f, 0.5059f, 0.4830f, 0.4490f, 0.4320f, 0.4267f, 0.4237f, 0.4175f, 0.4190f, 0.4301f, 0.4575f },
    { 0.5476f, 0.5098f, 0.4848f, 0.4535f, 0.4403f, 0.4350f, 0.4297f, 0.4289f, 0.4359f, 0.4483f, 0.4734f }};
const Curve kHipsWide = {
    { 0.1929f, 0.1876f, 0.1822f, 0.1743f, 0.1712f, 0.1718f, 0.1746f, 0.1779f, 0.1808f, 0.1830f, 0.1844f },
    { 0.1976f, 0.1898f, 0.1845f, 0.1771f, 0.1755f, 0.1773f, 0.1822f, 0.1886f, 0.1953f, 0.2011f, 0.2085f }};
const Curve kHipsGirth = {
    { 0.5905f, 0.5476f, 0.5218f, 0.4983f, 0.4921f, 0.4945f, 0.4996f, 0.5025f, 0.5077f, 0.5162f, 0.5329f },
    { 0.5830f, 0.5500f, 0.5301f, 0.5113f, 0.5087f, 0.5144f, 0.5238f, 0.5386f, 0.5549f, 0.5712f, 0.5956f }};
const Curve kArmGirth = {
    { 0.1804f, 0.1667f, 0.1577f, 0.1472f, 0.1429f, 0.1425f, 0.1449f, 0.1479f, 0.1531f, 0.1596f, 0.1695f },
    { 0.1814f, 0.1679f, 0.1589f, 0.1488f, 0.1454f, 0.1446f, 0.1443f, 0.1457f, 0.1498f, 0.1551f, 0.1648f }};
const Curve kForearmGirth = {
    { 0.1794f, 0.1661f, 0.1576f, 0.1477f, 0.1426f, 0.1409f, 0.1418f, 0.1439f, 0.1474f, 0.1518f, 0.1582f },
    { 0.1784f, 0.1656f, 0.1569f, 0.1465f, 0.1420f, 0.1397f, 0.1380f, 0.1379f, 0.1399f, 0.1429f, 0.1490f }};
const Curve kWristGirth = {
    { 0.1353f, 0.1211f, 0.1129f, 0.1045f, 0.0987f, 0.0960f, 0.0948f, 0.0941f, 0.0941f, 0.0947f, 0.0963f },
    { 0.1314f, 0.1208f, 0.1135f, 0.1043f, 0.0994f, 0.0957f, 0.0933f, 0.0923f, 0.0924f, 0.0924f, 0.0931f }};
const Curve kThighGirth = {
    { 0.3124f, 0.3030f, 0.2957f, 0.2864f, 0.2854f, 0.2893f, 0.2932f, 0.2938f, 0.2969f, 0.3039f, 0.3189f },
    { 0.3265f, 0.3144f, 0.3073f, 0.3004f, 0.3017f, 0.3065f, 0.3111f, 0.3183f, 0.3277f, 0.3380f, 0.3537f }};
const Curve kCalfGirth = {
    { 0.2299f, 0.2163f, 0.2071f, 0.1986f, 0.1963f, 0.1966f, 0.1980f, 0.1987f, 0.2000f, 0.2022f, 0.2063f },
    { 0.2310f, 0.2184f, 0.2094f, 0.2001f, 0.1974f, 0.1977f, 0.1983f, 0.2006f, 0.2046f, 0.2095f, 0.2177f }};
const Curve kAnkleGirth = {
    { 0.1728f, 0.1573f, 0.1473f, 0.1370f, 0.1321f, 0.1303f, 0.1304f, 0.1289f, 0.1269f, 0.1255f, 0.1244f },
    { 0.1716f, 0.1577f, 0.1484f, 0.1389f, 0.1348f, 0.1317f, 0.1294f, 0.1287f, 0.1287f, 0.1286f, 0.1288f }};
const Curve kHandWide = {
    { 0.0564f, 0.0548f, 0.0535f, 0.0520f, 0.0509f, 0.0504f, 0.0504f, 0.0506f, 0.0506f, 0.0506f, 0.0502f },
    { 0.0559f, 0.0538f, 0.0525f, 0.0505f, 0.0494f, 0.0486f, 0.0478f, 0.0469f, 0.0465f, 0.0466f, 0.0474f }};
const Curve kFootWide = {
    { 0.0683f, 0.0660f, 0.0644f, 0.0627f, 0.0617f, 0.0612f, 0.0611f, 0.0606f, 0.0597f, 0.0591f, 0.0580f },
    { 0.0662f, 0.0642f, 0.0630f, 0.0609f, 0.0599f, 0.0592f, 0.0581f, 0.0570f, 0.0564f, 0.0562f, 0.0565f }};
const Curve kHeadWide = {
    { 0.1543f, 0.1434f, 0.1350f, 0.1220f, 0.1119f, 0.1044f, 0.0978f, 0.0921f, 0.0888f, 0.0875f, 0.0870f },
    { 0.1528f, 0.1420f, 0.1338f, 0.1203f, 0.1105f, 0.1026f, 0.0962f, 0.0924f, 0.0910f, 0.0906f, 0.0904f }};
const Curve kHeadLong = {
    { 0.1998f, 0.1881f, 0.1779f, 0.1598f, 0.1464f, 0.1357f, 0.1263f, 0.1187f, 0.1144f, 0.1128f, 0.1126f },
    { 0.1999f, 0.1852f, 0.1745f, 0.1567f, 0.1435f, 0.1327f, 0.1240f, 0.1186f, 0.1159f, 0.1149f, 0.1152f }};

// The reference head as it is drawn: chin at 1.584, top of the skull at 1.816.
constexpr float kMeshHeadTall = 0.232f, kMeshCrownY = 1.816f;
constexpr float kMeshFootLong = 0.275f;               // toe to heel

// ---------------------------------------------------------------------------
//  The person the tables are asked about.
// ---------------------------------------------------------------------------
struct Who {
    float age = 30.0f, female = 0.0f;
    float median = 1.7685f;        // stature typical for the age, before old age takes any
    float rel = 0.0f;              // ln(own stature / that)
    float fat = 0.0f;              // ln(own BMI / the one of the tables)

    float share(const Curve& c) const {
        return lerpf(along(kAge, c.m, kKnots, age), along(kAge, c.f, kKnots, age), female);
    }
    // A length or a width of bone: `b` is how it goes with stature.
    float bone(const Curve& c, float b) const { return share(c) * median * std::exp(b * rel); }
    // A girth: `b` is how it goes with BMI.
    float girth(const Curve& c, float b) const { return share(c) * median * std::exp(0.6f * rel + b * fat); }
};

// How much shorter than at thirty, metres: discs and vertebrae, so all of it
// comes out of the trunk. Men 3 cm by seventy and 5 by eighty, women about
// half as much again.
float lostHeight(float age, float female) {
    const float t = std::max(age - 30.0f, 0.0f) / 40.0f;
    return lerpf(0.030f * std::pow(t, 2.29f), 0.042f * std::pow(t, 2.11f), female);
}

// Kyphosis past that of the twenties, radians. Medians on radiographs: 27
// degrees at 20-29, then 35 (men) and 40 (women) over all of 50-95.
float bentBack(float age, float female) {
    const float t = std::max(age - 25.0f, 0.0f) / 40.0f;
    return lerpf(8.0f, 13.0f, female) * DEG2RAD * std::pow(t, 1.3f);
}

float grownHeight(float age, float female) {
    return lerpf(along(kYear, kStature[0], kYears, age), along(kYear, kStature[1], kYears, age), female);
}

inline float by(float z, float s) { return 1.0f + s * clampf(z, -2.5f, 2.5f); }

// Depth of an oval whose girth grew by `g` and width by `w`, when it was `q`
// times as wide as deep.
float depthFor(float g, float w, float q) {
    const float d = g * g * (1.0f + q * q) - w * w * q * q;
    return std::sqrt(clampf(d, 0.36f * g * g, 1.96f * g * g));
}

// What a tape and a pair of callipers find on this person, metres.
struct Tape {
    float hips, hipsWide, waist, waistWide, chest, chestWide, chestDeep, neck;
    float arm, forearm, wrist, thigh, calf, ankle;
    float hand, handWide, foot, footWide, headWide, headLong;
};

Tape measure(const Who& w, const BodySpec& who) {
    // The old have thinner limbs and a wider waist at the same BMI.
    const float old = sq(clampf((w.age - 35.0f) / 45.0f, 0.0f, 1.2f));
    const float limb = 1.0f - lerpf(0.08f, 0.03f, w.female) * old, leg = 1.0f - 0.09f * old, belly = 1.0f + 0.085f * old;
    const float hips = by(who.hips, 0.05f), yoke = by(who.shoulders, 0.040f), head = by(who.head, 0.035f);
    const float hands = by(who.hands, 0.040f), feet = by(who.feet, 0.035f);
    Tape t;
    t.hips      = w.girth(kHipsGirth, 0.48f) * (0.5f + 0.5f * hips);
    t.hipsWide  = w.girth(kHipsWide, 0.38f) * hips;
    t.waist     = w.girth(kWaistGirth, 0.68f) * belly;
    t.waistWide = w.girth(kWaistWide, 0.55f) * belly;
    t.chest     = w.girth(kChestGirth, 0.47f) * (0.5f + 0.5f * yoke);
    t.chestWide = w.girth(kChestWide, 0.30f) * yoke;
    t.chestDeep = w.girth(kChestDeep, 0.63f);
    t.neck      = w.girth(kNeckGirth, 0.33f);
    t.arm       = w.girth(kArmGirth, 0.65f) * limb;
    t.forearm   = w.girth(kForearmGirth, 0.42f) * limb;
    t.wrist     = w.girth(kWristGirth, 0.25f);
    t.thigh     = w.girth(kThighGirth, 0.60f) * leg;
    t.calf      = w.girth(kCalfGirth, 0.44f) * leg;
    t.ankle     = w.girth(kAnkleGirth, 0.30f);
    t.hand      = w.bone(kHand, 0.90f) * hands;
    t.handWide  = w.bone(kHandWide, 0.80f) * hands;
    t.foot      = w.bone(kFoot, 0.90f) * feet;
    t.footWide  = w.bone(kFootWide, 0.80f) * feet;
    t.headWide  = w.bone(kHeadWide, 0.15f) * head;
    t.headLong  = w.bone(kHeadLong, 0.30f) * head;
    return t;
}

// What a flesh of 1 means. The body meshes, clothes and all, are a man of
// 1.79 and BMI 23 with a centimetre or two of cloth on him (cut and measured in
// tests/body_plan_girth.cpp), so that man is what everybody is held against.
const Tape& meshTape() {
    static const Tape t = [] {
        Who man;
        man.rel = std::log(kPlanRefHeight / man.median);
        return measure(man, BodySpec());
    }();
    return t;
}

} // namespace

float typicalHeight(float age, float female) {
    const float a = clampf(age, kPlanMinAge, kPlanMaxAge), f = saturate(female);
    return grownHeight(a, f) - lostHeight(a, f);
}

float typicalBmi(float age, float female) {
    const float a = clampf(age, kPlanMinAge, kPlanMaxAge);
    return lerpf(along(kYear, kBmi[0], kYears, a), along(kYear, kBmi[1], kYears, a), saturate(female));
}

float bmiFor(const BodySpec& who) {
    if (who.bmi > 0.0f) return clampf(who.bmi, 10.0f, 60.0f);
    // Grown: 5 either way per unit of build, as in makePhysique. A child's
    // range is narrower, and narrower still on the thin side.
    const float build = clampf(who.build, -1.4f, 5.0f);
    const float grown = smoothstep01((who.age - 6.0f) / 14.0f);
    return typicalBmi(who.age, who.female) + 5.0f * build * lerpf(build > 0.0f ? 0.62f : 0.40f, 1.0f, grown);
}

BodySpec specFromHeight(float height, float female) {
    BodySpec s;
    s.female = saturate(female);
    s.height = clampf(height, kPlanMinHeight, kPlanMaxHeight);
    // Three standard deviations under the grown median: one grown person in
    // seven hundred is shorter. Under that it is a child of that height.
    if (s.height >= lerpf(1.55f, 1.44f, s.female)) return s;
    float young = kPlanMinAge, old = 18.0f;
    for (int i = 0; i < 24; ++i) {
        const float mid = 0.5f * (young + old);
        (typicalHeight(mid, s.female) < s.height ? young : old) = mid;
    }
    s.age = 0.5f * (young + old);
    return s;
}

BodyPlan planFor(const BodySpec& who) {
    BodyPlan p;                                       // still the reference body
    const BodyPlan ref;
    p.age = clampf(who.age, kPlanMinAge, kPlanMaxAge);
    p.female = saturate(who.female);
    p.height = clampf(who.height > 0.0f ? who.height : typicalHeight(p.age, p.female), kPlanMinHeight, kPlanMaxHeight);
    BodySpec sane = who;
    sane.age = p.age; sane.female = p.female;
    p.bmi = bmiFor(sane);
    p.stoop = bentBack(p.age, p.female);

    // An old person is measured as the one they were at thirty. What the spine
    // has lost since is taken off above the hips.
    Who w;
    w.age = p.age; w.female = p.female;
    w.median = grownHeight(p.age, p.female);
    const float lost = lostHeight(p.age, p.female) * p.height / typicalHeight(p.age, p.female);
    const float stood = p.height + lost;
    w.rel = std::log(stood / w.median);
    w.fat = std::log(p.bmi / w.share(kBaseBmi));
    const Tape t = measure(w, who);
    const Tape& m = meshTape();

    // --- head: chin to crown, and the joint it nods on -----------------------
    const float head = w.bone(kHead, 0.35f) * by(who.head, 0.035f);
    p.headSize = head / kMeshHeadTall;
    p.headY = p.height - (kMeshCrownY - ref.headY) * p.headSize;
    p.eyeY  = p.height - w.share(kEye) * head;

    // --- legs ----------------------------------------------------------------
    p.ankleY = w.bone(kAnkle, 0.92f);
    p.kneeY  = w.bone(kKnee, 1.20f) * by(who.legs, 0.028f);
    p.hipY   = w.bone(kHip, 1.18f) * by(who.legs, 0.025f);
    p.hipX   = w.bone(kHipHalf, 0.85f) * by(who.hips, 0.05f);
    p.ballZ = 0.486f * t.foot;
    p.ballY = ref.ballY * t.foot / kMeshFootLong;

    // --- trunk: the notch over the breastbone, the base of the neck on the way
    //     from there to the head, the rest shared out as on the reference -----
    //     (A stature far under any grown person's would push the chest into the
    //     jaw: 4% of it always stays between the notch and the head joint. It is
    //     7% on real people, and there this bends nothing.)
    p.clavicleY = w.bone(kNotch, 1.07f) - 0.85f * lost;
    const float room = (p.headY - p.clavicleY) / p.height - 0.040f;
    p.clavicleY = p.headY - p.height * (0.040f + 0.5f * (room + std::sqrt(room * room + 1.6e-5f)));
    // The head turns on the mesh's pivot, 35 mm under the joint of the skull, so
    // the base of the neck is put that much under C7 too: the neck keeps the
    // length it has between the two (82 mm on a man of 1.79).
    p.neckY = lerpf(p.clavicleY, p.headY, 0.38f);
    const float trunkK = (p.neckY - p.hipY) / (ref.neckY - ref.hipY);
    const auto up = [&](float y) { return p.hipY + (y - ref.hipY) * trunkK; };
    p.pelvisY = up(ref.pelvisY);
    p.spine1Y = up(ref.spine1Y);
    p.spine2Y = up(ref.spine2Y);
    p.chestY  = up(ref.chestY);

    // --- shoulders and arms --------------------------------------------------
    // Measured from the tip of the shoulder blade; the joint is a tenth of the
    // upper arm under it and a centimetre further in.
    const float shoulders = w.bone(kShoulders, 0.70f) * by(who.shoulders, 0.040f);
    const float upper = w.bone(kUpperArm, 1.07f) * by(who.arms, 0.032f);
    p.shoulderX = 0.5f * shoulders - 0.0055f * stood;
    p.shoulderY = p.clavicleY + lerpf(0.0013f, 0.0033f, p.female) * stood - 0.104f * upper;
    p.clavicleX = ref.clavicleX * shoulders / 0.4205f;
    p.clavicleZ = ref.clavicleZ * shoulders / 0.4205f;
    p.upperArm = 0.853f * upper;
    p.forearm  = w.bone(kForearm, 1.08f) * by(who.arms, 0.037f) + 0.043f * upper + 0.0009f * stood;
    p.hand = t.hand - 0.0012f * stood;

    // --- flesh ---------------------------------------------------------------
    // Along a bone it follows the bone; around it, the tape against the tape on
    // the man the mesh is.
    const float hipsW  = t.hipsWide / m.hipsWide, waistW = t.waistWide / m.waistWide;
    const float hipsD  = depthFor(t.hips / m.hips, hipsW, 1.40f);
    const float waistD = depthFor(t.waist / m.waist, waistW, 1.35f);
    // The chest was measured all three ways, by different people. Breadth and
    // depth say how round it is; two thirds of what they miss of the girth is theirs.
    const float wide = t.chestWide / m.chestWide, deep = t.chestDeep / m.chestDeep;
    const float share = std::pow(t.chest / m.chest / (0.55f * wide + 0.45f * deep), 0.667f);
    const float chestW = wide * share, chestD = deep * share;
    const float neckG  = t.neck / m.neck, armG = t.arm / m.arm, thighG = t.thigh / m.thigh;
    const float foreG  = 0.8f * t.forearm / m.forearm + 0.2f * t.wrist / m.wrist;
    const float shinG  = 0.8f * t.calf / m.calf + 0.2f * t.ankle / m.ankle;
    const float handW  = t.handWide / m.handWide, handK = t.hand / m.hand, footW = t.footWide / m.footWide;

    p.at(BodyZone::Pelvis)   = Vec3(hipsW, trunkK, hipsD);
    p.at(BodyZone::Belly)    = Vec3(waistW, trunkK, waistD);
    p.at(BodyZone::Waist)    = Vec3(lerpf(waistW, chestW, 0.65f), trunkK, lerpf(waistD, chestD, 0.65f));
    p.at(BodyZone::Chest)    = Vec3(chestW, trunkK, chestD);
    p.at(BodyZone::Neck)     = Vec3(neckG, (p.headY - p.neckY) / (ref.headY - ref.neckY), neckG);
    p.at(BodyZone::Head)     = Vec3(t.headWide / m.headWide, (p.height - p.headY) / (ref.height - ref.headY),
                                    t.headLong / m.headLong);
    p.at(BodyZone::Shoulder) = Vec3((p.shoulderX - p.clavicleX) / (ref.shoulderX - ref.clavicleX),
                                    0.5f * (armG + trunkK), 0.5f * (armG + chestD));
    p.at(BodyZone::UpperArm) = Vec3(armG, p.upperArm / ref.upperArm, armG);
    p.at(BodyZone::Forearm)  = Vec3(foreG, p.forearm / ref.forearm, foreG);
    p.at(BodyZone::Hand)     = Vec3(2.0f * handW - handK, p.hand / ref.hand, handW);     // see BodyPlan::flesh
    p.at(BodyZone::Thigh)    = Vec3(thighG, (p.hipY - p.kneeY) / (ref.hipY - ref.kneeY), thighG);
    p.at(BodyZone::Shin)     = Vec3(shinG, (p.kneeY - p.ankleY) / (ref.kneeY - ref.ankleY), shinG);
    p.at(BodyZone::Foot)     = Vec3(footW, p.ankleY / ref.ankleY, p.ballZ / ref.ballZ);
    p.at(BodyZone::Toe)      = p.at(BodyZone::Foot);
    // As far as the mesh stretches: a body of three hundred kilos, no less.
    for (Vec3& f : p.flesh) { f.x = std::min(f.x, 2.45f); f.z = std::min(f.z, 2.45f); }
    return p;
}

BodyPlan meshPlan(float female) {
    BodyPlan p = referencePlan();
    if (female <= 0.0f) return p;
    BodySpec s;
    s.female = female;
    s.height = kPlanRefHeight;
    const BodyPlan her = planFor(s);
    for (int z = 0; z < kBodyZoneCount; ++z)
        if (z != (int)BodyZone::Shoulder && z != (int)BodyZone::Foot && z != (int)BodyZone::Toe) {
            p.flesh[z].x = her.flesh[z].x;
            p.flesh[z].z = her.flesh[z].z;
        }
    return p;
}

} // namespace pm
