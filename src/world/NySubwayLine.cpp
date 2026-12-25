// NySubwayLine.cpp - where the two lines run, and when.
//
// The avenue is straight and the tunnel under it is not: between stations it swings
// from one side to the other, so that nobody ever looks from one platform to the
// next, and goes down five metres to the station by the park and up again.
//
// Six trains go round a loop folded flat, north on the east track and south on the
// west one. Every other train changes track as it leaves a terminal, the ones
// between as they arrive, so a train always comes into the empty platform.
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nysub {

// ================================= the way ===================================
namespace {
struct Swing { float s0, s1, wide; };
constexpr Swing kSwing[] = { { -762.0f, -548.0f, 4.4f }, { -412.0f, -228.0f, 3.9f }, { -92.0f, 54.0f, 4.1f }, { 185.0f, 400.0f, 4.4f }, { 562.0f, 765.0f, 4.4f } };
constexpr Swing kShuttleSwing{ 50.0f, 300.0f, 2.7f };

float swing(const Swing& b, float s) {                   // over to one side, to the other, and back
    if (s <= b.s0 || s >= b.s1) return 0.0f;
    const float u = (s - b.s0) / (b.s1 - b.s0);
    return b.wide * 1.54f * std::sin(TWO_PI * u) * sq(std::sin(PI * u));
}
}
float middle(bool shuttle, float s) {
    if (shuttle) return kShuttleTrack - swing(kShuttleSwing, s);
    float a = 0.0f;
    for (const Swing& b : kSwing) a += swing(b, s);
    return a;
}
float spread(bool shuttle, float s) {
    if (shuttle) return 0.0f;
    const Station& isle = kStation[1];                   // the tracks part round its platform
    return lerpf(kSpread, 4.6f, smoothstep01((112.0f - std::fabs(s - isle.mid)) / 45.0f));
}
float railY(bool shuttle, float s) {
    if (shuttle) return -9.0f;
    return -9.0f - 5.0f * (smoothstep01((s - 150.0f) / 240.0f) - smoothstep01((s - 562.0f) / 203.0f));
}
bool atPoints(float s, float m) { for (const auto& p : kPoints) if (s > p[0] - m && s < p[1] + m) return true; return false; }
bool inStation(bool shuttle, float s, float m) {
    for (const Station& t : kStation) if (t.shuttle == shuttle && std::fabs(s - t.mid) < t.half + m) return true;
    return false;
}
float trackAt(float s, int way, bool crossLeaving) {
    const float north = crossLeaving ? 1.0f : -1.0f, m = (float)way;
    // At the southern terminal those that cross as they leave stand on the west side.
    if (s < 0.0f) return lerpf(-north, m, smoothstep01((s - kPoints[0][0]) / (kPoints[0][1] - kPoints[0][0])));
    return lerpf(m, north, smoothstep01((s - kPoints[1][0]) / (kPoints[1][1] - kPoints[1][0])));
}

// ================================= timetable =================================
namespace {
constexpr double kPull = 1.0, kFast = 13.0, kOverPoints = 10.0, kShuttleFast = 12.0;
constexpr double kStop = 22.0, kTurn = 44.0, kShut = 1.0, kSlide = 1.6;
constexpr int kShuttleRounds = 5;                        // of the shuttle's in one of the line's

// Metres of tunnel against metres of avenue: curves and grades make it longer.
class Ruler {
public:
    explicit Ruler(bool shuttle) {
        Vec3 last(middle(shuttle, -kLineEnd), railY(shuttle, -kLineEnd), 0);
        for (int i = 0; i <= kCount; ++i) {
            const float s = -kLineEnd + (float)i;
            const Vec3 p(middle(shuttle, s), railY(shuttle, s), 0);
            m_at[i] = i ? m_at[i - 1] + std::sqrt(1.0 + (double)lengthSq(p - last)) : 0.0;
            last = p;
        }
    }
    double arc(double s) const { const double u = s + kLineEnd; const int i = std::clamp((int)u, 0, kCount - 1); return m_at[i] + (u - i) * (m_at[i + 1] - m_at[i]); }
    double s(double arc) const {
        const int i = std::clamp((int)(std::upper_bound(m_at, m_at + kCount + 1, arc) - m_at) - 1, 0, kCount - 1);
        return i + (arc - m_at[i]) / (m_at[i + 1] - m_at[i]) - (double)kLineEnd;
    }
private:
    static constexpr int kCount = 1892;
    double m_at[kCount + 1];
};
const Ruler& ruler(bool shuttle) { static const Ruler a(false), b(true); return shuttle ? b : a; }

struct Leg { double t0, t1; int from, to; double top; };  // from == to: standing there
struct Timetable {
    std::vector<Leg> legs;
    double length = 0.0;
    bool shuttle;
    double metres(int a, int b) const { return std::fabs(ruler(shuttle).arc(kStation[b].mid) - ruler(shuttle).arc(kStation[a].mid)); }
    void add(int from, int to, double dt, double top) { legs.push_back({ length, length + dt, from, to, top }); length += dt; }
    void run(int a, int b, double top) { add(a, b, metres(a, b) / top + top / kPull, top); }
    explicit Timetable(bool shuttle_) : shuttle(shuttle_) {
        if (shuttle) {
            const double round = Timetable(false).length / kShuttleRounds, there = metres(6, 7) / kShuttleFast + kShuttleFast / kPull;
            run(6, 7, kShuttleFast); add(7, 7, 0.5 * round - there, 0);
            run(7, 6, kShuttleFast); add(6, 6, 0.5 * round - there, 0);
            return;
        }
        const int stop[5] = { 0, 1, 2, 4, 5 };
        for (int i = 0; i < 8; ++i) {
            const int a = stop[i < 4 ? i : 8 - i], b = stop[i < 4 ? i + 1 : 7 - i];
            const bool end = b == 0 || b == 5;
            run(a, b, end || a == 0 || a == 5 ? kOverPoints : kFast);
            add(b, b, end ? kTurn : kStop, 0);
        }
    }
};
const Timetable& timetable(bool shuttle) { static const Timetable a(false), b(true); return shuttle ? b : a; }

struct Place { double arc, v; int way, station, next; float door; };
Place place(double seconds, int train) {
    const bool shuttle = train == kShuttle;
    const Timetable& T = timetable(shuttle);
    double t = std::fmod(seconds + (shuttle ? 0.0 : T.length * (double)train / (double)kLineTrains), T.length);
    if (t < 0.0) t += T.length;
    size_t i = 0;
    while (i + 1 < T.legs.size() && t >= T.legs[i].t1) ++i;
    const Leg& l = T.legs[i];
    const double u = t - l.t0, from = ruler(shuttle).arc(kStation[l.from].mid);
    auto wayOfRun = [&](const Leg& q) { return kStation[q.to].mid > kStation[q.from].mid ? 1 : -1; };
    if (l.from == l.to) {
        const Leg &before = T.legs[i - 1], &after = T.legs[(i + 1) % T.legs.size()];
        const double left = l.t1 - t;
        const float door = smoothstep01((float)(std::min(u - kShut, left - kShut) / kSlide));
        return { from, 0.0, u < left ? wayOfRun(before) : wayOfRun(after), l.from, l.from, door };
    }
    // Steady pull, steady speed, steady brakes.
    const double up = l.top / kPull, whole = l.t1 - l.t0, d = T.metres(l.from, l.to);
    double gone, v;
    if (u < up) { v = kPull * u; gone = 0.5 * v * u; }
    else if (u < whole - up) { v = l.top; gone = 0.5 * l.top * up + l.top * (u - up); }
    else { v = kPull * (whole - u); gone = d - 0.5 * v * (whole - u); }
    const int way = wayOfRun(l);
    return { from + way * gone, v, way, -1, l.to, 0.0f };
}

Vec3 onTrack(int train, double arc, int way) {
    const bool shuttle = train == kShuttle;
    const float s = (float)ruler(shuttle).s(arc);
    const float a = middle(shuttle, s) + (shuttle ? 0.0f : trackAt(s, way, (train & 1) == 0) * spread(shuttle, s));
    return wayOf(shuttle).p(a, railY(shuttle, s), s);
}
}

double cycle() { return timetable(false).length; }

Car car(double seconds, int train, int index) {
    const bool shuttle = train == kShuttle;
    const Place p = place(seconds, train);
    const int n = carsOf(train);
    const double u = p.arc + ((double)index - 0.5 * (n - 1)) * (double)kCarPitch;
    // The car sits on its two bogies, each on the rails.
    const Vec3 a = onTrack(train, u - 5.2, p.way), b = onTrack(train, u + 5.2, p.way);
    Car c;
    c.pos = (a + b) * 0.5f;
    const Vec3 ahead = normalize(b - a);
    const float turned = index < n / 2 ? -1.0f : 1.0f;   // the front half faces one way, the back half the other
    c.yaw = std::atan2(ahead.x * turned, ahead.z * turned);
    c.pitch = std::asin(clampf(ahead.y * turned, -1.0f, 1.0f));
    const Vec3 step = (onTrack(train, u + 5.7, p.way) + onTrack(train, u - 4.7, p.way) - onTrack(train, u + 4.7, p.way) - onTrack(train, u - 5.7, p.way)) * 0.5f;
    c.dir = normalizeSafe(step, ahead) * (float)p.way;
    c.speed = (float)p.v * length(step);
    c.door = p.door;
    c.station = p.station;
    if (p.station >= 0) {
        const Way w = wayOf(shuttle);
        const Layout l = kStation[p.station].layout;
        const int track = dot(c.pos - w.o, w.across()) > 0.0f ? 1 : -1;
        c.side = l == Layout::Single ? -1 : l == Layout::Island ? -track : track;
        c.out = w.across() * (float)c.side;
    }
    return c;
}

Vec3 inside(const Car& c, float x, float y, float z) {
    const Vec3 f(std::sin(c.yaw) * std::cos(c.pitch), std::sin(c.pitch), std::cos(c.yaw) * std::cos(c.pitch)), r = normalize(cross(Vec3(0, 1, 0), f));
    return c.pos + r * x + cross(f, r) * (kFloorUp + y) + f * z;
}

bool board(double seconds, const Vec3& p, int& train, int& index, float& along) {
    for (int t = 0; t < kTrains; ++t) {
        if (place(seconds, t).door < 0.5f) continue;
        for (int i = 0; i < carsOf(t); ++i) {
            const Car c = car(seconds, t, i);
            const Vec3 d = p - c.pos, f(std::sin(c.yaw), 0, std::cos(c.yaw));
            const float off = dot(d, c.out), at = dot(d, f);
            if (std::fabs(d.y - kFloorUp) > 1.2f || off < 0.0f || off > kCarWide + 2.2f || std::fabs(at) > kCarHalf) continue;
            for (float door : kDoorAt) if (std::fabs(at - door) < 1.8f) { train = t; index = i; along = door; return true; }
        }
    }
    return false;
}
bool alight(double seconds, int train, int index, float along, Vec3& p) {
    const Car c = car(seconds, train, index);
    if (c.door < 0.5f) return false;
    p = inside(c, 0, 0, along) + c.out * (kCarWide + 1.1f);
    return true;
}
int nextStation(double seconds, int train) { return place(seconds, train).next; }

// ================================= signals ===================================
const std::vector<Signal>& signals() {
    static const std::vector<Signal> all = [] {
        std::vector<Signal> v;
        for (int i = 0; i + 1 < kStations; ++i) {
            const Station &a = kStation[i], &b = kStation[i + 1];
            if (a.shuttle != b.shuttle) continue;
            const float s0 = a.mid + a.half + kBoxEnd + 5.0f, s1 = b.mid - b.half - kBoxEnd - 5.0f;
            v.push_back({ a.shuttle, s0, 1 }); v.push_back({ a.shuttle, s1, -1 });
            if (a.shuttle) continue;                     // one train there: nothing to space
            for (float u : { 0.38f, 0.72f }) { v.push_back({ false, lerpf(s0, s1, u), 1 }); v.push_back({ false, lerpf(s1, s0, u), -1 }); }
        }
        return v;
    }();
    return all;
}
Vec3 lens(const Signal& g, int aspect) {
    const float a = middle(g.shuttle, g.s) + (float)g.way * (reach(g.shuttle, g.s) - 0.17f);
    return wayOf(g.shuttle).p(a, railY(g.shuttle, g.s) + 2.35f + 0.24f * (float)aspect, g.s - (float)g.way * 0.14f);
}
int aspectOf(const Signal& g, double seconds) {
    const Ruler& r = ruler(g.shuttle);
    double gap = 1e9;                                    // metres to the tail of the train ahead
    for (int t = 0; t < kTrains; ++t) {
        if ((t == kShuttle) != g.shuttle) continue;
        const Place p = place(seconds, t);
        if (p.way != g.way) continue;
        const double half = 0.5 * (carsOf(t) - 1) * kCarPitch + kCarHalf, ahead = (p.arc - r.arc(g.s)) * g.way;
        if (ahead > -half) gap = std::min(gap, ahead - half);
    }
    return gap < 90.0 ? 0 : gap < 230.0 ? 1 : 2;
}

}} // namespace pm::nysub
