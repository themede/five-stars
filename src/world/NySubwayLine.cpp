// NySubwayLine.cpp - where the lines run, and when.
//
// The avenue is straight and the tunnel under it is not: between stations it swings
// from one side to the other, so that nobody ever looks from one platform to the
// next, and goes down five metres to the station by the park and up again.
//
// Six trains go round a loop folded flat, north on the east track and south on the
// west one. Every other train changes track as it leaves a terminal, the ones
// between as they arrive, so a train always comes into the empty platform. Every
// other service goes round in the same way, over points of its own.
//
// The two deep lines keep to the bottom of the river and to a street on either
// shore, and those are not opposite each other: under the water they bear away.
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
float step(float s, float a, float b) { return smoothstep01((s - a) / (b - a)); }
// Where a deep line's tracks stand apart, for a platform between them and for the
// long stair beyond its end.
float deepWide(int line, float s) {
    float most = 0.0f;
    for (int i = kStations; i < stationCount(); ++i) {
        const Station& t = stationAt(i);
        if (t.line != line) continue;
        const float lo = t.mid - t.half - kBoxEnd - 3.0f - (t.end < 0 ? kShaft : 0.0f), hi = t.mid + t.half + kBoxEnd + 3.0f + (t.end > 0 ? kShaft : 0.0f);
        most = std::max(most, step(s, lo - 40.0f, lo) * (1.0f - step(s, hi, hi + 40.0f)));
    }
    return most;
}
}
float middle(int line, float s) {
    switch (line) {
    case kShuttleLine: return kShuttleTrack - swing(kShuttleSwing, s);
    case kEighth:    return swing({ 147.0f, 200.0f, 0.5f }, s) - swing({ 281.0f, 334.0f, 0.5f }, s) - swing({ -330.0f, -230.0f, 1.1f }, s);
    case kCrosstown: return 78.9f * step(s, 760.0f, 1950.0f) + swing({ 200.0f, 440.0f, 3.2f }, s) - swing({ 2146.0f, 2232.0f, 0.8f }, s);
    case kNorthern:  return 451.1f * step(s, 640.0f, 2290.0f) + swing({ 130.0f, 400.0f, 3.4f }, s) + swing({ 2500.0f, 2640.0f, 1.8f }, s) - swing({ 2840.0f, 2980.0f, 1.8f }, s);
    default: break;
    }
    float a = 0.0f;
    for (const Swing& b : kSwing) a += swing(b, s);
    return a;
}
float spread(int line, float s) {
    switch (line) {
    case kShuttleLine: return 0.0f;
    case kEighth: {                                      // two tracks at the ends, four between, wide apart where there are islands
        const float far_ = std::fabs(s);
        if (far_ > 640.0f) return lerpf(9.0f, kSpread, step(far_, 707.0f, 764.0f));
        const float isle = std::max(step(far_, 470.0f, 572.0f), 1.0f - step(std::fabs(s + 160.0f), 68.0f, 172.0f));
        return lerpf(5.0f, 9.0f, isle);
    }
    case kCrosstown: case kNorthern: return lerpf(kSpread, 4.6f, deepWide(line, s));
    default: break;
    }
    const Station& isle = kStation[1];                   // the tracks part round its platform
    return lerpf(kSpread, 4.6f, smoothstep01((112.0f - std::fabs(s - isle.mid)) / 45.0f));
}
float railY(int line, float s) {
    if (line == kShuttleLine || line == kEighth) return -9.0f;
    if (line == kCrosstown || line == kNorthern) return -16.5f - 4.5f * (step(s, 640.0f, 900.0f) - step(s, 1650.0f, 1950.0f));
    return -9.0f - 5.0f * (smoothstep01((s - 150.0f) / 240.0f) - smoothstep01((s - 562.0f) / 203.0f));
}
bool innerTracks(int line, float s) { return line == kEighth && std::fabs(s) < kInnerEnd; }
const std::vector<Points>& pointsOf(int line) {
    static const std::vector<Points> all[kLines] = {
        { { -812.0f, -768.0f, false }, { 768.0f, 812.0f, false } }, {},
        { { -812.0f, -768.0f, false }, { 768.0f, 812.0f, false }, { -560.0f, -516.0f, true }, { 516.0f, 560.0f, true } },
        { { -290.0f, -246.0f, false }, { 2440.0f, 2484.0f, false } },
        { { -145.0f, -101.0f, false }, { 3230.0f, 3274.0f, false } } };
    return all[line];
}
bool atPoints(int line, float s, float m, bool inner) {
    for (const Points& p : pointsOf(line)) if (p.inner == inner && s > p.s0 - m && s < p.s1 + m) return true;
    return false;
}
bool inStation(int line, float s, float m) {
    for (int i = 0; i < stationCount(); ++i) { const Station& t = stationAt(i); if (t.line == line && std::fabs(s - t.mid) < t.half + m) return true; }
    return false;
}
float trackAt(int line, float s, int way, bool crossLeaving, bool inner) {
    const float north = crossLeaving ? 1.0f : -1.0f, m = (float)way;
    const Points *a = nullptr, *b = nullptr;
    for (const Points& p : pointsOf(line)) if (p.inner == inner) (a ? b : a) = &p;
    if (!a || !b) return m;
    // At the southern terminal those that cross as they leave stand on the west side.
    if (s < 0.5f * (a->s1 + b->s0)) return lerpf(-north, m, smoothstep01((s - a->s0) / (a->s1 - a->s0)));
    return lerpf(m, north, smoothstep01((s - b->s0) / (b->s1 - b->s0)));
}

// ================================= timetable =================================
namespace {
constexpr double kPull = 1.0, kFast = 13.0, kOverPoints = 10.0, kShuttleFast = 12.0, kExpressFast = 16.0, kDeepFast = 20.0;
constexpr double kStop = 22.0, kTurn = 44.0, kShut = 1.0, kSlide = 1.6;
constexpr int kShuttleRounds = 5;                        // of the shuttle's in one of the line's

// Metres of tunnel against metres of avenue: curves and grades make it longer.
class Ruler {
public:
    explicit Ruler(int line) : m_from(line < kEighth ? -kLineEnd : lineOf(line).s0) {
        const int count = line < kEighth ? 1892 : (int)std::ceil(lineOf(line).s1 - m_from);
        m_at.resize((size_t)count + 1);
        Vec3 last(middle(line, m_from), railY(line, m_from), 0);
        for (int i = 0; i <= count; ++i) {
            const float s = m_from + (float)i;
            const Vec3 p(middle(line, s), railY(line, s), 0);
            m_at[(size_t)i] = i ? m_at[(size_t)i - 1] + std::sqrt(1.0 + (double)lengthSq(p - last)) : 0.0;
            last = p;
        }
    }
    double arc(double s) const { const double u = s - m_from; const size_t i = (size_t)std::clamp((int)u, 0, last()); return m_at[i] + (u - (double)i) * (m_at[i + 1] - m_at[i]); }
    double s(double arc) const {
        const size_t i = (size_t)std::clamp((int)(std::upper_bound(m_at.begin(), m_at.end(), arc) - m_at.begin()) - 1, 0, last());
        return (double)i + (arc - m_at[i]) / (m_at[i + 1] - m_at[i]) + (double)m_from;
    }
private:
    int last() const { return (int)m_at.size() - 2; }
    float m_from;
    std::vector<double> m_at;
};
const Ruler& ruler(int line) { static const Ruler all[kLines] = { Ruler(0), Ruler(1), Ruler(2), Ruler(3), Ruler(4) }; return all[line]; }

struct Leg { double t0, t1; int from, to; double top; };  // from == to: standing there
struct Timetable {
    std::vector<Leg> legs;
    double length = 0.0;
    int line;
    double metres(int a, int b) const { return std::fabs(ruler(line).arc(stationAt(b).mid) - ruler(line).arc(stationAt(a).mid)); }
    void add(int from, int to, double dt, double top) { legs.push_back({ length, length + dt, from, to, top }); length += dt; }
    void run(int a, int b, double top) {
        const double d = metres(a, b);
        top = std::min(top, std::sqrt(d * kPull) * 0.98);        // too near to reach its best
        add(a, b, d / top + top / kPull, top);
    }
    explicit Timetable(int service) : line(services()[(size_t)service].line) {
        const std::vector<int>& stop = services()[(size_t)service].stops;
        if (service == 1) {
            const double round = Timetable(0).length / kShuttleRounds, there = metres(6, 7) / kShuttleFast + kShuttleFast / kPull;
            run(6, 7, kShuttleFast); add(7, 7, 0.5 * round - there, 0);
            run(7, 6, kShuttleFast); add(6, 6, 0.5 * round - there, 0);
            return;
        }
        const int n = (int)stop.size() - 1;
        const double fast = line >= kCrosstown ? kDeepFast : services()[(size_t)service].inner ? kExpressFast : kFast;
        for (int i = 0; i < 2 * n; ++i) {
            const int p = i < n ? i : 2 * n - i, q = i < n ? i + 1 : 2 * n - 1 - i;
            const bool end = q == 0 || q == n;
            run(stop[(size_t)p], stop[(size_t)q], end || p == 0 || p == n ? kOverPoints : fast);
            add(stop[(size_t)q], stop[(size_t)q], end ? kTurn : kStop, 0);
        }
    }
};
const Timetable& timetable(int service) {
    static const std::vector<Timetable> all = [] { std::vector<Timetable> v; for (size_t i = 0; i < services().size(); ++i) v.emplace_back((int)i); return v; }();
    return all[(size_t)service];
}

// ---- trouble: a service's own clock ------------------------------------------------
constexpr double kEase = 14.0;                           // seconds from full speed to a stand, and back
std::vector<Hold>& holdsOf(int service) { static std::vector<Hold> all[8]; return all[service & 7]; }
// How late a hold has made a service: the clock runs down over kEase, stands, and
// picks up again; it is never seen to jump, and neither is a train.
double lateBy(const Hold& h, double t) {
    auto ease = [](double u) { const double x = std::clamp(u / kEase, 0.0, 1.0); return kEase * x * x * x * (1.0 - 0.5 * x); };      // the integral of smoothstep
    const double u = t - h.at;
    if (u <= 0.0) return 0.0;
    double late = u < kEase ? ease(u) : 0.5 * kEase + std::min(u - kEase, h.stand);
    const double v = u - kEase - h.stand;
    if (v > 0.0) late += std::min(v, kEase) - ease(v);
    return late;
}

struct Place { double arc, v; int way, station, next; float door; };
// Everybody asks about the same instant: cars, lamps, boards, riders, the driver's horn.
unsigned g_holdsAre = 1;                                 // another number whenever a hold has changed
Place placeAnew(double seconds, int train);
Place place(double seconds, int train) {
    struct Known { double at = -1e18; unsigned holds = 0; Place p; };
    static thread_local Known known[64];
    Known& k = known[train & 63];
    if (train > 63) return placeAnew(seconds, train);
    if (k.at != seconds || k.holds != g_holdsAre) { k.p = placeAnew(seconds, train); k.at = seconds; k.holds = g_holdsAre; }
    return k.p;
}
Place placeAnew(double seconds, int train) {
    const int service = serviceOf(train);
    const Service& S = services()[(size_t)service];
    const Timetable& T = timetable(service);
    const Ruler& R = ruler(T.line);
    double pace = 1.0;
    if (const std::vector<Hold>& all = holdsOf(service); !all.empty()) {
        const double now = serviceClock(seconds, service);
        pace = std::max((serviceClock(seconds + 0.02, service) - serviceClock(seconds - 0.02, service)) / 0.04, 0.0);
        seconds = now;
    }
    double t = std::fmod(seconds + T.length * (double)(train - S.first) / (double)S.trains, T.length);
    if (t < 0.0) t += T.length;
    size_t i = 0;
    while (i + 1 < T.legs.size() && t >= T.legs[i].t1) ++i;
    const Leg& l = T.legs[i];
    const double u = t - l.t0, from = R.arc(stationAt(l.from).mid);
    auto wayOfRun = [&](const Leg& q) { return stationAt(q.to).mid > stationAt(q.from).mid ? 1 : -1; };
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
    return { from + way * gone, v * pace, way, -1, l.to, 0.0f };
}

Vec3 onTrack(int train, double arc, int way) {
    const Service& S = services()[(size_t)serviceOf(train)];
    const float s = (float)ruler(S.line).s(arc);
    const float a = middle(S.line, s) + (S.line == kShuttleLine ? 0.0f : trackAt(S.line, s, way, ((train - S.first) & 1) == 0, S.inner) * (S.inner ? kInner : spread(S.line, s)));
    return wayOf(S.line).p(a, railY(S.line, s), s);
}
}

double cycle() { return timetable(0).length; }
double cycleOf(int service) { return timetable(service).length; }
void setHolds(int service, std::vector<Hold> holds) { holdsOf(service) = std::move(holds); ++g_holdsAre; }
namespace { bool g_off[8] = {}; }
void setRunning(int service, bool runs) { g_off[service & 7] = !runs; }
bool running(int service) { return !g_off[service & 7]; }
double headway(int service) { return timetable(service).length / (double)services()[(size_t)service].trains; }
double rideSeconds(int service, int from, int to) {
    const Timetable& T = timetable(service);
    double best = -1.0;
    for (size_t i = 0; i < T.legs.size(); ++i) {
        if (T.legs[i].from != from || T.legs[i].to == from) continue;
        double u = 0.0;
        for (size_t k = 0; k < T.legs.size() / 2 + 1; ++k) {
            const Leg& l = T.legs[(i + k) % T.legs.size()];
            u += l.t1 - l.t0;
            if (l.to == to) { if (best < 0.0 || u < best) best = u; break; }
            if (k > 0 && l.from == from) break;
        }
    }
    return best;
}
double serviceClock(double seconds, int service) {
    double late = 0.0;
    for (const Hold& h : holdsOf(service)) late += lateBy(h, seconds);
    return seconds - late;
}
bool held(double seconds, int service) {
    for (const Hold& h : holdsOf(service)) if (seconds > h.at + 0.5 * kEase && seconds < h.at + 1.5 * kEase + h.stand) return true;
    return false;
}

std::vector<Arrival> arrivals(double seconds, int station, double within) {
    std::vector<Arrival> v;
    const int line = stationAt(station).line;
    for (size_t k = 0; k < services().size(); ++k) {
        const Service& S = services()[k];
        if (!running((int)k) || S.line != line || std::find(S.stops.begin(), S.stops.end(), station) == S.stops.end()) continue;
        const Timetable& T = timetable((int)k);
        const double clock = serviceClock(seconds, (int)k);
        // What a hold will still cost whoever comes after it; what is not begun nobody knows of.
        double wait = 0.0;
        for (const Hold& h : holdsOf((int)k)) if (seconds > h.at) wait += std::max(0.0, h.stand + kEase - lateBy(h, seconds));
        for (int n = 0; n < S.trains; ++n) {
            double t = std::fmod(clock + T.length * (double)n / (double)S.trains, T.length);
            if (t < 0.0) t += T.length;
            for (const Leg& l : T.legs) {
                if (l.from != l.to || l.from != station) continue;
                double in = l.t0 - t;
                if (l.t1 - t < 0.0) in += T.length;
                if (in > within) continue;
                Arrival a;
                a.train = S.first + n;
                a.at = seconds + in + kShut + (in > 0.0 ? wait : 0.0); a.leaves = seconds + in + (l.t1 - l.t0) - kShut + wait;
                // Which way it leaves: at an end back again, else on.
                const size_t i = (size_t)(&l - T.legs.data());
                const Leg& next = T.legs[(i + 1) % T.legs.size()];
                const bool up = stationAt(next.to).mid > stationAt(next.from).mid;
                a.bound = up ? S.stops.back() : S.stops.front();
                const float s = stationAt(station).mid, track = S.line == kShuttleLine ? 0.0f : trackAt(line, s, up ? 1 : -1, (n & 1) == 0, S.inner);
                a.a = middle(line, s) + track * (S.inner ? kInner : spread(line, s));
                const Layout y = stationAt(station).layout;
                a.side = y == Layout::Single ? -1 : (track > 0 ? 1 : -1) * (y == Layout::Island || y == Layout::Deep || (y == Layout::Express && !S.inner) ? -1 : 1);
                v.push_back(a);
            }
        }
    }
    std::sort(v.begin(), v.end(), [](const Arrival& a, const Arrival& b) { return a.at < b.at; });
    return v;
}

static Car carAnew(double seconds, int train, int index);
Car car(double seconds, int train, int index) {
    struct Known { double at = -1e18; unsigned holds = 0; Car c; };
    static thread_local Known known[64 * 8];
    if (train < 0 || train > 63 || index < 0 || index > 7) return carAnew(seconds, train, index);
    Known& k = known[train * 8 + index];
    if (k.at != seconds || k.holds != g_holdsAre) { k.c = carAnew(seconds, train, index); k.at = seconds; k.holds = g_holdsAre; }
    return k.c;
}
static Car carAnew(double seconds, int train, int index) {
    const Service& S = services()[(size_t)serviceOf(train)];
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
        const Way w = wayOf(S.line);
        const Layout l = stationAt(p.station).layout;
        const int track = dot(c.pos - w.o, w.across()) > middle(S.line, stationAt(p.station).mid) - (S.line == kShuttleLine ? kShuttleTrack : 0.0f) ? 1 : -1;
        // An island is inside the outer tracks and outside the inner ones.
        c.side = l == Layout::Single ? -1 : l == Layout::Island || l == Layout::Deep || (l == Layout::Express && !S.inner) ? -track : track;
        c.out = w.across() * (float)c.side;
    }
    return c;
}

Vec3 inside(const Car& c, float x, float y, float z) {
    const Vec3 f(std::sin(c.yaw) * std::cos(c.pitch), std::sin(c.pitch), std::cos(c.yaw) * std::cos(c.pitch)), r = normalize(cross(Vec3(0, 1, 0), f));
    return c.pos + r * x + cross(f, r) * (kFloorUp + y) + f * z;
}

bool board(double seconds, const Vec3& p, int& train, int& index, float& along) {
    for (int t = 0; t < trainCount(); ++t) {
        const Service& S = services()[(size_t)serviceOf(t)];
        if (!running(serviceOf(t))) continue;
        const Way w = wayOf(S.line);
        const Vec3 d0 = p - w.o;
        if (std::fabs(dot(d0, w.across()) - middle(S.line, dot(d0, w.along()))) > 13.0f) continue;     // another street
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
int lastStation(double seconds, int train) {
    const Service& S = services()[(size_t)serviceOf(train)];
    const Place p = place(seconds, train);
    if (p.station == S.stops.front()) return S.stops.back();       // standing at an end: bound for the other
    if (p.station == S.stops.back()) return S.stops.front();
    return p.way > 0 ? S.stops.back() : S.stops.front();
}

// ================================= signals ===================================
const std::vector<Signal>& signals() {
    static const std::vector<Signal> all = [] {
        std::vector<Signal> v;
        for (int line = 0; line < kLines; ++line) {
            const std::vector<int> on = onLine(line);
            for (size_t i = 0; i + 1 < on.size(); ++i) {
                const Station &a = stationAt(on[i]), &b = stationAt(on[i + 1]);
                const float s0 = a.mid + a.half + kBoxEnd + 5.0f, s1 = b.mid - b.half - kBoxEnd - 5.0f;
                v.push_back({ line, s0, 1 }); v.push_back({ line, s1, -1 });
                if (line == kShuttleLine) continue;      // one train there: nothing to space
                for (float u : { 0.38f, 0.72f }) { v.push_back({ line, lerpf(s0, s1, u), 1 }); v.push_back({ line, lerpf(s1, s0, u), -1 }); }
            }
        }
        return v;
    }();
    return all;
}
Vec3 lens(const Signal& g, int aspect) {
    const float a = middle(g.line, g.s) + (float)g.way * (reach(g.line, g.s) - 0.17f);
    return wayOf(g.line).p(a, railY(g.line, g.s) + 2.35f + 0.24f * (float)aspect, g.s - (float)g.way * 0.14f);
}
int aspectOf(const Signal& g, double seconds) {
    const Ruler& r = ruler(g.line);
    double gap = 1e9;                                    // metres to the tail of the train ahead
    for (int t = 0; t < trainCount(); ++t) {
        const Service& S = services()[(size_t)serviceOf(t)];
        if (S.line != g.line || S.inner) continue;       // the inner tracks have theirs overhead, out of sight
        const Place p = place(seconds, t);
        if (p.way != g.way) continue;
        const double half = 0.5 * (carsOf(t) - 1) * kCarPitch + kCarHalf, ahead = (p.arc - r.arc(g.s)) * g.way;
        if (ahead > -half) gap = std::min(gap, ahead - half);
    }
    return gap < 90.0 ? 0 : gap < 230.0 ? 1 : 2;
}

}} // namespace pm::nysub
