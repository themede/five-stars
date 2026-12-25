// NyPlayWays.cpp - the timetables. See NyPlayWays.h.
#include "NyPlayWays.h"
#include "NyHarbour.h"
#include "NyParkPlan.h"
#include "NyPlay.h"

namespace pm {
namespace nyplay {
using namespace nykit;
using nyharbour::kBerthE;
using nyharbour::kBerthW;
using nyharbour::kSlipZ;
using nyharbour::kWater;
namespace {
constexpr double kBeat = 300.0, kCrossing = 180.0;

float turns(double t, double period, double phase = 0.0) {
    const double u = t / period + phase;
    return (float)(u - std::floor(u));
}
double within(double t, double cycle) { const double u = std::fmod(t, cycle); return u < 0 ? u + cycle : u; }

Mat4 afloat(const Vec3& p, float yaw, double t, float len, float roll = 0) {
    const float w = 2.6f / (2.6f + .06f * len), a = p.x * .013f + p.z * .017f;
    const float x = (float)std::fmod(t, 4000.0 * PI);
    return pose(p + kUp * (kWater + .10f * w * std::sin(1.1f * x + a)), yaw, .022f * w * std::sin(1.3f * x + a * 1.7f), roll + .03f * w * std::sin(.9f * x + a * 2.3f));
}
}

// ==================================== a way ====================================
// A uniform cubic B-spline with its ends pinned: it starts at the first place,
// stops at the last, and neither its course nor its turning ever jumps.
Way::Way(std::vector<Vec3> through) : m_p(std::move(through)) {
    const Vec3 a = m_p.front(), b = m_p.back();
    m_p.insert(m_p.begin(), 2, a);
    m_p.insert(m_p.end(), 2, b);
    m_len.push_back(0.0f);
    const int n = ((int)m_p.size() - 3) * kFine;
    Vec3 was = point(0.0f);
    for (int i = 1; i <= n; ++i) {
        const Vec3 p = point((float)i / (float)kFine);
        m_len.push_back(m_len.back() + pm::length(p - was));
        was = p;
    }
}
Vec3 Way::point(float u) const {
    const int last = (int)m_p.size() - 4, i = std::min(std::max((int)u, 0), last);
    const float t = clampf(u - (float)i, 0.0f, 1.0f), t2 = t * t, t3 = t2 * t;
    return (m_p[(size_t)i] * (1 - 3 * t + 3 * t2 - t3) + m_p[(size_t)i + 1] * (4 - 6 * t2 + 3 * t3) + m_p[(size_t)i + 2] * (1 + 3 * t + 3 * t2 - 3 * t3) + m_p[(size_t)i + 3] * t3) * (1.0f / 6.0f);
}
float Way::param(float s) const {
    s = clampf(s, 0.0f, m_len.back());
    size_t i = (size_t)(std::upper_bound(m_len.begin(), m_len.end(), s) - m_len.begin());
    i = std::min(std::max(i, (size_t)1), m_len.size() - 1);
    const float a = m_len[i - 1], b = m_len[i];
    return ((float)(i - 1) + (b > a ? (s - a) / (b - a) : 0.0f)) / (float)kFine;
}
Vec3 Way::at(float s) const { return point(param(s)); }
Vec3 Way::dir(float s) const {
    const float e = 0.75f, l = length();
    return normalizeSafe(at(std::min(s + e, l)) - at(std::max(s - e, 0.0f)), Vec3(0, 0, 1));
}
float Way::find(float from, bool (*past)(const Vec3&)) const {
    for (float s = from; s < length(); s += 1.0f) if (past(at(s))) return s;
    return length();
}

// ==================================== the ferry ================================
Craft ferry(double t, int which) {
    const float side = which ? 1.0f : -1.0f;
    const double u = within(t, 2 * kBeat);
    const bool back = u >= kBeat;
    const float s = saturate((float)((back ? u - kBeat : u) / kCrossing)), v = 30 * sq(s) * sq(1 - s);
    const float go = (back ? -v : v) * (kBerthE - kBerthW) / (float)kCrossing;
    const float over = back ? 1 - smootherstep01(s) : smootherstep01(s), k = which ? 1 - over : over;
    const float wide = 26 * side, bow = std::sin(PI * k);
    Craft c;
    c.pos = Vec3(lerpf(kBerthW, kBerthE, k), 0, side * kSlipZ + wide * bow * bow * bow * bow);
    c.yaw = HALF_PI - std::atan(wide * 4 * bow * bow * bow * std::cos(PI * k) * PI / (kBerthE - kBerthW));
    c.speed = which ? -go : go;
    c.at = afloat(c.pos, c.yaw, t, 60);
    return c;
}
Landing ferryLanding(double t, int which) {
    const double u = within(t, 2 * kBeat), v = u >= kBeat ? u - kBeat : u;
    Landing l;
    l.in = v >= kCrossing;
    // The first boat goes out in the first half of the round, the second comes in.
    const bool west = (u >= kBeat) == (which == 0);
    l.home = l.in ? west : false;
    l.left = (float)(l.in ? kBeat - v : kCrossing - v);
    return l;
}

// =============================== the excursion boat ===============================
// Everything else on the river keeps out of its way or is kept out of: west of the
// tugs' track at x = 960, outside the pier ends, and over the ferries' lanes twice,
// each time in the middle of the two minutes both ferries lie in their slips.
const Way& tourWay() {
    static const float x = kPierEnd + 4.9f, z = kPierZ;
    static const Way way({ Vec3(x, 0, z), Vec3(x, 0, z + 14), Vec3(x, 0, z + 28), Vec3(x, 0, z + 42), Vec3(x + 5, 0, z + 62), Vec3(922, 0, -268), Vec3(934, 0, -228), Vec3(941, 0, -180), Vec3(942, 0, -120), Vec3(942, 0, -40), Vec3(942, 0, 60),
                           Vec3(942, 0, 160), Vec3(942, 0, 240), Vec3(943, 0, 310), Vec3(942, 0, 348), Vec3(936, 0, 372), Vec3(923, 0, 381), Vec3(910, 0, 371), Vec3(904, 0, 346), Vec3(904, 0, 318), Vec3(908, 0, 270),
                           Vec3(910, 0, 200), Vec3(914, 0, 110), Vec3(918, 0, 0), Vec3(922, 0, -110), Vec3(924, 0, -230), Vec3(930, 0, -320), Vec3(938, 0, -400),
                           Vec3(941, 0, -480), Vec3(941, 0, -550), Vec3(938, 0, -592), Vec3(928, 0, -613), Vec3(912, 0, -621), Vec3(897, 0, -612), Vec3(889, 0, -590), Vec3(891, 0, -556), Vec3(908, 0, -520),
                           Vec3(918, 0, -480), Vec3(919, 0, -446), Vec3(911, 0, -422), Vec3(x + .2f, 0, z - 48), Vec3(x, 0, z - 32), Vec3(x, 0, z - 16), Vec3(x, 0, z) });
    return way;
}
namespace {
constexpr double kSails = 110, kOver1 = 240, kOver2 = 540, kBack = 845;
// How far along at a given second of the round: through the four appointments, never back.
float tourRun(double u, float* speed) {
    static const float S = tourWay().length();
    static const float a = tourWay().find(0, [](const Vec3& p) { return p.z >= 0; });
    static const float b = tourWay().find(tourWay().find(a, [](const Vec3& p) { return p.z >= 200; }), [](const Vec3& p) { return p.z < 190; });
    static const float c = tourWay().find(b, [](const Vec3& p) { return p.z <= 0; });
    const float at[4] = { 0, a, c, S };
    const double when[4] = { kSails, kOver1, kOver2, kBack };
    if (speed) *speed = 0;
    if (u <= when[0]) return 0;
    if (u >= when[3]) return S;
    int i = u < when[1] ? 0 : u < when[2] ? 1 : 2;
    float rate[3], slope[4] = { 0, 0, 0, 0 };
    for (int k = 0; k < 3; ++k) rate[k] = (at[k + 1] - at[k]) / (float)(when[k + 1] - when[k]);
    for (int k = 1; k < 3; ++k) slope[k] = 2 * rate[k - 1] * rate[k] / (rate[k - 1] + rate[k]);
    const float h = (float)(when[i + 1] - when[i]), q = (float)(u - when[i]) / h, q2 = q * q, q3 = q2 * q;
    if (speed) *speed = ((6 * q2 - 6 * q) * at[i] + (6 * q - 6 * q2) * at[i + 1]) / h + (3 * q2 - 4 * q + 1) * slope[i] + (3 * q2 - 2 * q) * slope[i + 1];
    return (2 * q3 - 3 * q2 + 1) * at[i] + (3 * q2 - 2 * q3) * at[i + 1] + h * ((q3 - 2 * q2 + q) * slope[i] + (q3 - q2) * slope[i + 1]);
}
}
Craft tour(double t) {
    Craft c;
    const float s = tourRun(within(t, kTourCycle), &c.speed);
    const Way& w = tourWay();
    // A hull thirty metres long points where its middle fifteen metres are going.
    const Vec3 d = normalizeSafe(w.at(std::min(s + 8, w.length())) - w.at(std::max(s - 8, 0.0f)), Vec3(0, 0, 1));
    c.pos = w.at(s);
    c.yaw = std::atan2(d.x, d.z);
    c.at = afloat(c.pos, c.yaw, t, 34);
    return c;
}
Landing tourLanding(double t) {
    const double u = within(t, kTourCycle);
    Landing l;
    l.in = l.home = u <= kSails || u >= kBack;
    l.left = (float)(l.in ? (u <= kSails ? kSails - u : kTourCycle - u + kSails) : kBack - u);
    return l;
}

// ================================== the helicopter ================================
// Up from the pad, over Riverfront Walk and round the district between the towers and
// clear of all of them. The two that fly by themselves keep to the river at 165 m and
// to a round at 430 m; this one is west of the first and under the second.
namespace {
constexpr double kLift = 90, kAway = 100, kHome = 388, kDown = 404;    // off the skids, on its way, back over the pad, on them again
constexpr float kHover = 14.0f;
struct Sight { Vec3 at; const char* name; };
const Sight kFlight[] = {
    { Vec3(886, 0, kPierZ), "Pier 19" }, { Vec3(872, 6, kPierZ - 2), "Pier 19" }, { Vec3(830, 34, kPierZ - 14), "Riverfront Walk" }, { Vec3(760, 84, -400), "River Drive" },
    { Vec3(660, 150, -470), "River Drive" }, { Vec3(520, 210, -560), "the market halls" }, { Vec3(360, 250, -650), "the tenements" }, { Vec3(150, 270, -720), "the courthouse" },
    { Vec3(-80, 280, -700), "the courthouse" }, { Vec3(-300, 285, -590), "Glass Plaza" }, { Vec3(-450, 290, -400), "Glass Plaza" }, { Vec3(-490, 290, -180), "the library" },
    { Vec3(-440, 285, 40), "midtown" }, { Vec3(-400, 270, 230), "the Crosstown Expressway" }, { Vec3(-330, 250, 400), "Hamilton Green" }, { Vec3(-220, 240, 560), "Hamilton Green" },
    { Vec3(-60, 240, 640), "the museum" }, { Vec3(120, 245, 600), "the museum" }, { Vec3(270, 250, 480), "uptown" }, { Vec3(400, 250, 330), "the Crosstown Expressway" },
    { Vec3(500, 245, 160), "the elevated railway" }, { Vec3(590, 230, 0), "the ferry house" }, { Vec3(660, 200, -130), "the ferry house" }, { Vec3(740, 140, -240), "Pier 17" },
    { Vec3(800, 82, -310), "Pier 17" }, { Vec3(850, 36, -340), "Pier 19" }, { Vec3(878, 8, -352), "Pier 19" }, { Vec3(886, 0, kPierZ), "Pier 19" } };
constexpr int kSights = (int)(sizeof kFlight / sizeof *kFlight);

float flown(double u) {
    // Up to speed over a sixth of the way in time, and down again.
    const float q = saturate((float)((u - kAway) / (kHome - kAway))), e = .16f, top = 1 / (1 - e);
    auto ramp = [&](float x) { const float y = x / e; return top * e * y * y * y * (1 - .5f * y); };     // the integral of 3y^2 - 2y^3
    return copterWay().length() * (q < e ? ramp(q) : q > 1 - e ? 1 - ramp(1 - q) : top * (q - .5f * e));
}
Vec3 copterPos(double t) {
    const double u = within(t, kCopterCycle);
    const float up = u < kAway ? smootherstep01((float)((u - kLift) / (kAway - kLift))) : u > kHome ? 1 - smootherstep01((float)((u - kHome) / (kDown - kHome))) : 1.0f;
    return copterWay().at(flown(u)) + kUp * (kPad.y + kHover * up);
}
}
const Way& copterWay() {
    static const Way way([] { std::vector<Vec3> p; for (const Sight& s : kFlight) p.push_back(s.at); return p; }());
    return way;
}
Craft copter(double t) {
    const double u = within(t, kCopterCycle);
    const Way& w = copterWay();
    const float s = flown(u);
    auto course = [&](float at) { const Vec3 d = w.at(std::min(at + 9, w.length())) - w.at(std::max(at - 9, 0.0f)); return std::atan2(d.x, d.z); };
    Craft c;
    c.pos = copterPos(t);
    c.yaw = course(s);
    // Coming in she turns on the spot over the pad, to stand as she will leave.
    if (u > kHome) c.yaw += wrapPi(course(0) - c.yaw) * smootherstep01((float)((u - kHome) / (.75 * (kDown - kHome))));
    // She leans the way she is being pushed: the nose down to go, into the turn to turn.
    const float h = .4f;
    const Vec3 a = copterPos(t - h), b = copterPos(t + h), push = (a + b - c.pos * 2) * (1 / (h * h)), v = (b - a) * (.5f / h);
    const Vec3 f = heading(c.yaw), r = cross(kUp, f);
    c.speed = lengthXZ(v);
    const float air = u > kLift && u < kDown ? 1.0f : 0.0f;
    c.at = pose(c.pos, c.yaw, -air * clampf(.05f * dot(push, f) + .0026f * c.speed, -.25f, .25f), air * clampf(std::atan(dot(push, r) / 9.81f), -.5f, .5f));
    return c;
}
Landing copterLanding(double t) {
    const double u = within(t, kCopterCycle);
    Landing l;
    l.in = l.home = u < kLift || u >= kDown;
    l.left = (float)(l.in ? (u < kLift ? kLift - u : kCopterCycle - u + kLift) : kDown - u);
    return l;
}
const char* copterView(double t) {
    const Vec3 p = copterPos(t);
    int best = 0;
    for (int i = 1; i < kSights; ++i) if (lengthXZ(kFlight[i].at - p) < lengthXZ(kFlight[best].at - p)) best = i;
    return kFlight[best].name;
}

// =================================== the carousel =================================
float carouselAngle(double t) {
    const float ride = (float)kCarouselRide, ease = 10, s = (float)std::fmod(t, kCarouselCycle), q = std::min(s, ride), top = 5 * TWO_PI / (ride - ease);
    return q < ease ? .5f * top * q * q / ease : q > ride - ease ? 5 * TWO_PI - .5f * top * sq(ride - q) / ease : top * (q - .5f * ease);
}
bool carouselStill(double t) { return within(t, kCarouselCycle) > kCarouselRide; }
Mount mount(double t, int i) {
    static const struct { int count; float r, lift; } ring[3] = { { 14, 6.35f, .22f }, { 10, 4.65f, .26f }, { 6, 3.05f, .18f } };
    int k = 0;
    while (k < 2 && i >= ring[k].count) i -= ring[k++].count;
    const float a = carouselAngle(t), at = TWO_PI * ((float)i + (k == 1 ? 2.5f : .5f * (float)(k & 1))) / (float)ring[k].count + a;
    Mount m;
    m.chariot = k == 1 && i % 5 == 0;
    m.yaw = at + HALF_PI;
    // A horse's saddle is 1.25 over its hooves; a chariot's bench rides on the floor.
    const float up = ring[k].lift * std::sin(4 * a + PI * (float)i + .7f * (float)k) + .34f;
    m.seat = nypark::kCarousel + heading(at) * ring[k].r + kUp * (nypark::kCarouselY + (m.chariot ? .47f : up - .10f + 1.25f));
    if (m.chariot) m.seat -= heading(m.yaw) * .35f;
    return m;
}

// ==================================== the swings ==================================
float swingAngle(double t, int i) {
    static const float high[kSwings] = { .62f, .09f, .48f, .70f };
    return high[i] * std::sin((float)(TWO_PI * turns(t, 2.83, .21 * i)));
}
Vec3 swingSeat(double t, int i) {
    static const float x[kSwings] = { -2.45f, -1.0f, 1.0f, 2.45f };
    return transformPoint(pose(Vec3(nypark::kSwingX + x[i], 2.42f, nypark::kSwingZ), 0, swingAngle(t, i)), Vec3(0, -1.915f, 0));
}

// ==================================== the pond =====================================
Craft rower(double t, int i) {
    const Vec3 c = nypark::kPond + Vec3(i ? 12.6f : -13.6f, 0, i ? .3f : 0);
    const float rx = i ? 5.4f : 6.2f, rz = 4.4f, th = TWO_PI * (i ? 1 - turns(t, 84, .3) : turns(t, 90)), way = i ? -1.0f : 1.0f;
    const Vec3 v(way * rx * std::cos(th), 0, -way * rz * std::sin(th));
    const float stroke = TWO_PI * turns(t, i ? 2.6 : 2.4);
    Craft r;
    r.pos = c + Vec3(rx * std::sin(th), nypark::kPondY + .008f * std::sin(stroke), rz * std::cos(th));
    r.yaw = std::atan2(v.x, v.z);
    r.speed = lengthXZ(v) * TWO_PI / (i ? 84.0f : 90.0f);
    r.at = pose(r.pos, r.yaw, .012f * std::sin(stroke));
    return r;
}
std::vector<Vec3> pondShore(const NewYork& city) {
    const NyBlock* green = nullptr;
    for (const NyBlock& b : city.blocks()) if (b.zone == NyZone::Park) green = &b;
    if (!green) return {};
    // Dug once more, on a table nobody sees: the bank gives way to the trees' roots,
    // and only the one who digs it knows where.
    NyDetail aside;
    nypark::Lawn l{ aside, *green, green->centre() };
    nypark::buildPond(l);
    return l.shore;
}
}
} // namespace pm
