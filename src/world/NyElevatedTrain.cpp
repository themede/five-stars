// NyElevatedTrain.cpp - the trains of the elevated railway: their timetable and
// their cars.
//
// Four trains go round a loop that is folded flat: north on the east track,
// south on the west one, over a crossover at each end. Two of them cross as they
// leave a terminal, the other two as they arrive, so both platforms of a terminal
// are used and both kinds take the same time to come round.
#include "NyElevatedKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nyel {
using namespace nymesh;
using namespace paint;
namespace {
const Vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);

// ================================ timetable ==================================
constexpr double kPull = 1.0, kFast = 14.0, kSlow = 8.0;     // m/s2, m/s, m/s over points
constexpr double kStop = 20.0, kTurn = 44.0;                 // seconds at a platform, at a terminal
constexpr double kHalfTrain = 2.5 * kCarPitch + kCarHalf;
constexpr double kShut = 1.0;                                // doors start to open this long after the stop
constexpr double kSlide = 1.6;

// A stretch of steady acceleration. `way` is the direction it goes in.
struct Leg { double t, dt, z, v, a; int way, station; };

struct Timetable {
    std::vector<Leg> legs;
    double length = 0.0;

    void add(double dt, double v, double a, int way, int station) {
        if (dt <= 1e-9) return;
        double z = kStation[0].z;
        if (!legs.empty()) {
            const Leg& p = legs.back();
            z = p.z + p.way * (p.v * p.dt + 0.5 * p.a * p.dt * p.dt);
        }
        if (station >= 0) z = kStation[station].z;           // no drift from stop to stop
        legs.push_back({ length, dt, z, v, a, way, station });
        length += dt;
    }
    // From platform to platform. `slow` metres at the start, or at the end, are
    // over a crossover, until the last car is clear of it.
    void run(double metres, double slow, bool atEnd, int way) {
        struct Part { double dt, v, a; } p[5];
        int n = 0;
        double v = 0.0, left = metres;
        if (slow > 0.0) {
            const double up = kSlow / kPull;
            p[n++] = { up, 0.0, kPull };
            p[n++] = { (slow - 0.5 * kSlow * up) / kSlow, kSlow, 0.0 };
            v = kSlow;
            left -= slow;
        }
        const double top = std::min(kFast, std::sqrt(kPull * left + 0.5 * v * v));
        const double even = left - (top * top - v * v) / (2 * kPull) - top * top / (2 * kPull);
        p[n++] = { (top - v) / kPull, v, kPull };
        p[n++] = { std::max(even, 0.0) / top, top, 0.0 };
        p[n++] = { top / kPull, top, -kPull };
        if (!atEnd) for (int i = 0; i < n; ++i) add(p[i].dt, p[i].v, p[i].a, way, -1);
        else for (int i = n - 1; i >= 0; --i) add(p[i].dt, p[i].v + p[i].a * p[i].dt, -p[i].a, way, -1);
    }
    explicit Timetable(bool crossLeaving) {
        const int last = kStations - 1;
        const double south = kCrossover[0][1] + kHalfTrain - kStation[0].z + 2.0;
        const double north = kStation[last].z - (kCrossover[1][0] - kHalfTrain) + 2.0;
        // A terminal's wait is cut in half by the turn, when the lights change ends.
        add(0.5 * kTurn, 0, 0, 1, 0);
        for (int i = 0; i < last; ++i) {
            const double d = kStation[i + 1].z - kStation[i].z;
            const bool leave = i == 0 && crossLeaving, arrive = i + 1 == last && !crossLeaving;
            run(d, leave ? south : arrive ? north : 0.0, arrive, 1);
            add(i + 1 == last ? 0.5 * kTurn : kStop, 0, 0, 1, i + 1);
        }
        add(0.5 * kTurn, 0, 0, -1, last);
        for (int i = last; i > 0; --i) {
            const double d = kStation[i].z - kStation[i - 1].z;
            const bool leave = i == last && crossLeaving, arrive = i == 1 && !crossLeaving;
            run(d, leave ? north : arrive ? south : 0.0, arrive, -1);
            add(i == 1 ? 0.5 * kTurn : kStop, 0, 0, -1, i - 1);
        }
    }
};

const Timetable& timetable(bool crossLeaving) {
    static const Timetable a(true), b(false);
    return crossLeaving ? a : b;
}

struct Place { double z, v; int way, station; float door; bool crossLeaving; };

Place place(double seconds, int train) {
    const bool kind = (train & 1) == 0;
    const Timetable& T = timetable(kind);
    double t = std::fmod(seconds + T.length * (double)train / (double)kTrains, T.length);
    if (t < 0.0) t += T.length;
    size_t i = (size_t)(std::upper_bound(T.legs.begin(), T.legs.end(), t, [](double q, const Leg& l) { return q < l.t; }) - T.legs.begin());
    i = i > 0 ? i - 1 : 0;
    const Leg& l = T.legs[i];
    const double u = std::min(t - l.t, l.dt);
    Place p{ l.z + l.way * (l.v * u + 0.5 * l.a * u * u), std::max(l.v + l.a * u, 0.0), l.way, l.station, 0.0f, kind };
    if (l.station >= 0) {
        // Seconds since it stopped and until it goes. The two halves of a
        // terminal's wait are one stop: the last half is the first in the table.
        const bool end = l.station == 0 || l.station == kStations - 1, before = end && l.way == (l.station == 0 ? -1 : 1);
        const double since = end && !before ? u + l.dt : u, until = l.dt - u + (before ? l.dt : 0.0);
        p.door = smoothstep01((float)(std::min(since - kShut, until - kShut) / kSlide));
    }
    return p;
}

// How far east of the middle the track is that this train uses here.
float trackAt(float z, int way, bool crossLeaving) {
    const float s = crossLeaving ? -1.0f : 1.0f, n = -s, m = (float)way;
    const float* a = kCrossover[0];
    const float* b = kCrossover[1];
    return kTrack * (z < 0.5f * (a[1] + b[0]) ? lerpf(s, m, smoothstep01((z - a[0]) / (a[1] - a[0])))
                                              : lerpf(m, n, smoothstep01((z - b[0]) / (b[1] - b[0]))));
}
}

double cycle() { return timetable(true).length; }

Car car(double seconds, int train, int index) {
    const Place p = place(seconds, train);
    // The car sits on its two bogies, each on the rails.
    const float z = (float)(p.z + ((double)index - 0.5 * (kCars - 1)) * (double)kCarPitch), arm = 5.2f;
    const Vec3 a(kX + trackAt(z - arm, p.way, p.crossLeaving), kRailY, z - arm), b(kX + trackAt(z + arm, p.way, p.crossLeaving), kRailY, z + arm);
    Car c;
    c.pos = (a + b) * 0.5f;
    const Vec3 north = normalize(b - a);
    // The southern half of a train faces south: a cab at either end.
    c.yaw = std::atan2(north.x, north.z) + (index == 0 || index == 2 || index == 4 ? PI : 0.0f);
    c.dir = north * (float)p.way;
    c.speed = (float)p.v / std::max(north.z, 0.5f);
    c.door = p.door;
    c.station = p.station;
    c.side = p.station >= 0 ? (c.pos.x > kX ? 1 : -1) : 0;
    return c;
}

// ================================= the cars ==================================
namespace {
constexpr float kFloor = kFloorY - kRailY;             // 1.1 m over the rails
constexpr float kSill = 2.02f, kHead = 2.92f, kEave = 3.12f, kRoof = 3.60f;
constexpr float kThick = 0.09f;

struct Livery { Vec3 body, band, roof, door; bool fluted; };
const Livery kLivery[2] = {
    { Vec3(.52f, .54f, .55f), Vec3(.05f, .14f, .34f), Vec3(.30f, .31f, .31f), Vec3(.47f, .49f, .50f), true },
    { Vec3(.27f, .045f, .035f), Vec3(.62f, .52f, .30f), Vec3(.14f, .13f, .12f), Vec3(.21f, .035f, .03f), false } };
const Vec3 kInside(.62f, .60f, .52f), kDeck(.13f, .12f, .11f), kSeat(.52f, .20f, .05f), kUnder(.055f, .055f, .055f), kPole(.60f, .60f, .60f);

struct Hole { float a, b; };                           // a window or a doorway along a wall
// Every opening of a side, south to north: doors at kDoorZ, windows between.
const Hole kWindow[6] = { { -7.0f, -5.95f }, { -3.95f, -2.62f }, { -2.28f, -0.95f }, { 0.95f, 2.28f }, { 2.62f, 3.95f }, { 5.95f, 7.0f } };

// One side of a car: a skin outside, a skin inside, and the depth between them
// round every opening. `s` is which side.
void carSide(NyPart& p, float s, const Livery& L) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    SimpleMeshData& in = p.of(NySkin::Plaster);
    const float xo = kCarWide, xi = kCarWide - kThick;
    auto wall = [&](float a, float b, float y0, float y1, const Vec3& col) {
        facing(m, X * s, Vec3(xo * s, y0, a), Vec3(xo * s, y0, b), Vec3(xo * s, y1, b), Vec3(xo * s, y1, a), col);
        facing(in, X * -s, Vec3(xi * s, y0, a), Vec3(xi * s, y0, b), Vec3(xi * s, y1, b), Vec3(xi * s, y1, a), kInside);
    };
    auto reveal = [&](const Hole& h, float y0, float y1, bool sill) {
        for (float z : { h.a, h.b }) facing(m, Z * (z == h.a ? 1.0f : -1.0f), Vec3(xo * s, y0, z), Vec3(xi * s, y0, z), Vec3(xi * s, y1, z), Vec3(xo * s, y1, z), L.body * 0.6f);
        facing(m, -Y, Vec3(xo * s, y1, h.a), Vec3(xi * s, y1, h.a), Vec3(xi * s, y1, h.b), Vec3(xo * s, y1, h.b), L.body * 0.6f);
        if (sill) facing(m, Y, Vec3(xo * s, y0, h.a), Vec3(xi * s, y0, h.a), Vec3(xi * s, y0, h.b), Vec3(xo * s, y0, h.b), L.body * 0.8f);
    };
    const float low = kFloor - 0.16f;
    // Between the doors: a panel under the windows and piers beside them.
    float from = -kCarHalf;
    for (int d = 0; d <= 3; ++d) {
        const float to = d < 3 ? kDoorZ[d] - kDoorHalf : kCarHalf;
        wall(from, to, low, kSill, L.body);
        float z = from;
        for (const Hole& w : kWindow) {
            if (w.a < from || w.b > to) continue;
            wall(z, w.a, kSill, kHead, L.body);
            reveal(w, kSill, kHead, true);
            // The sash: a bar across for the part that drops, seen from both sides.
            strap(m, Vec3((xo - 0.05f) * s, 2.62f, w.a), Vec3((xo - 0.05f) * s, 2.62f, w.b), Y * 0.022f, kPole * 0.7f);
            z = w.b;
        }
        wall(z, to, kSill, kHead, L.body);
        if (L.fluted) {
            for (int i = 0; i < 6; ++i) {
                const float y = low + 0.10f + 0.135f * (float)i;
                const Vec3 a((xo + 0.018f) * s, y, from), b((xo + 0.018f) * s, y, to), u = X * (-0.018f * s), v = Y * 0.045f;
                facing(m, X * s + Y, a + u + v, b + u + v, b, a, L.body * 1.12f);
                facing(m, X * s - Y, a + u - v, b + u - v, b, a, L.body * 0.8f);
            }
        }
        if (d < 3) {
            const Hole h{ to, to + 2.0f * kDoorHalf };
            reveal(h, kFloor, kHead + 0.06f, false);
            box(m, Vec3((xo + 0.02f) * s, kFloor - 0.03f, 0.5f * (h.a + h.b)), Vec3(0.045f, 0.025f, kDoorHalf), kPole * 0.8f);
            facing(m, X * s, Vec3(xo * s, low, h.a), Vec3(xo * s, low, h.b), Vec3(xo * s, kFloor - 0.05f, h.b), Vec3(xo * s, kFloor - 0.05f, h.a), L.body);
            from = h.b;
        }
    }
    wall(-kCarHalf, kCarHalf, kHead + 0.06f, kEave, L.band);
    // What is left between the windows' heads and that band, off the doors.
    from = -kCarHalf;
    for (int d = 0; d <= 3; ++d) {
        const float to = d < 3 ? kDoorZ[d] - kDoorHalf : kCarHalf;
        wall(from, to, kHead, kHead + 0.06f, L.body);
        from = to + 2.0f * kDoorHalf;
    }
}

// The roof: a turtleback outside, a flat ceiling with two rows of lights inside.
void carRoof(NyPart& p, const Livery& L, bool full) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const int n = full ? 8 : 4;
    auto at = [&](int i, float z) {
        const float a = PI * (float)i / (float)n;
        return Vec3(-kCarWide * std::cos(a), kEave + (kRoof - kEave) * std::pow(std::max(std::sin(a), 0.0f), 0.75f), z);
    };
    for (int i = 0; i < n; ++i) facing(m, at(i, 0) + at(i + 1, 0) - Y * 5.0f, at(i, -kCarHalf), at(i + 1, -kCarHalf), at(i + 1, kCarHalf), at(i, kCarHalf), L.roof);
    for (float e : { -1.0f, 1.0f })
        for (int i = 0; i < n; ++i) tri(m, Z * e, Vec3(0, kEave, kCarHalf * e), at(i, kCarHalf * e), at(i + 1, kCarHalf * e), L.body);
    if (!full) return;
    facing(p.of(NySkin::Plaster), -Y, Vec3(-kCarWide, kEave - 0.01f, -kCarHalf), Vec3(kCarWide, kEave - 0.01f, -kCarHalf), Vec3(kCarWide, kEave - 0.01f, kCarHalf), Vec3(-kCarWide, kEave - 0.01f, kCarHalf), kInside * 1.1f);
    for (float x : { -0.55f, 0.55f }) box(p.glow, Vec3(x, kEave - 0.05f, 0), Vec3(0.07f, 0.03f, 7.0f), Vec3(.95f, .93f, .82f));
    // Ventilators along the ridge.
    for (float z : { -6.0f, -3.0f, 0.0f, 3.0f, 6.0f }) {
        box(m, Vec3(0, kRoof + 0.05f, z), Vec3(0.34f, 0.07f, 0.55f), L.roof * 0.8f);
        box(m, Vec3(0, kRoof + 0.13f, z), Vec3(0.42f, 0.015f, 0.62f), L.roof * 1.1f);
    }
}

void bogie(NyPart& p, float z, bool full) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    if (!full) { box(m, Vec3(0, 0.46f, z), Vec3(1.05f, 0.40f, 1.45f), kUnder); return; }
    for (float a : { -1.02f, 1.02f }) {
        for (float s : { -1.0f, 1.0f }) {
            // Tread and flange, the flange inside the rail.
            rod(m, Vec3(0.70f * s, 0.42f, z + a), Vec3(0.82f * s, 0.42f, z + a), 0.42f, 0.41f, kRailHead * 0.7f, 14);
            box(m, Vec3(1.02f * s, 0.42f, z + a), Vec3(0.09f, 0.13f, 0.14f), kUnder * 1.6f);
        }
        rod(m, Vec3(-0.70f, 0.42f, z + a), Vec3(0.70f, 0.42f, z + a), 0.07f, 0.07f, kUnder, 6);
    }
    for (float s : { -1.0f, 1.0f }) {
        bar(m, Vec3(1.0f * s, 0.62f, z - 1.35f), Vec3(1.0f * s, 0.62f, z + 1.35f), X * 0.06f, Y * 0.07f, kUnder * 1.3f);
        bar(m, Vec3(1.0f * s, 0.36f, z - 0.55f), Vec3(1.0f * s, 0.36f, z + 0.55f), X * 0.06f, Y * 0.06f, kUnder * 1.3f);
        for (float d : { -0.22f, 0.22f }) lathe(m, Vec3(1.0f * s, 0.42f, z + d), { { 0.09f, 0 }, { 0.07f, 0.05f }, { 0.09f, 0.10f }, { 0.07f, 0.15f } }, Vec3(.20f, .17f, .10f), 8);
        // The shoe that rides on the third rail.
        box(m, Vec3(1.42f * s, 0.14f, z), Vec3(0.13f, 0.025f, 0.11f), kRust);
        bar(m, Vec3(1.05f * s, 0.30f, z), Vec3(1.38f * s, 0.16f, z), Y * 0.03f, Z * 0.05f, kTie);
    }
    box(m, Vec3(0, 0.70f, z), Vec3(0.95f, 0.12f, 0.28f), kUnder);
}

// The end of a car: a door with a window, a window either side, and on a cab the
// lamps, the sign over the door and the driver's glass.
void carEnd(NyPart& p, float e, const Livery& L, bool cab, bool full) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    SimpleMeshData& in = p.of(NySkin::Plaster);
    const float z = kCarHalf * e, low = kFloor - 0.16f;
    auto sheet = [&](float a, float b, float y0, float y1, const Vec3& col) {
        facing(m, Z * e, Vec3(a, y0, z), Vec3(b, y0, z), Vec3(b, y1, z), Vec3(a, y1, z), col);
        if (full) facing(in, Z * -e, Vec3(a, y0, z - 0.06f * e), Vec3(b, y0, z - 0.06f * e), Vec3(b, y1, z - 0.06f * e), Vec3(a, y1, z - 0.06f * e), kInside);
    };
    const float w = kCarWide;
    sheet(-w, w, low, kSill, L.body);
    sheet(-w, w, kHead, kEave, L.band);
    if (full) for (const Hole& h : { Hole{ -w, -1.12f }, Hole{ -0.52f, -0.24f }, Hole{ 0.24f, 0.52f }, Hole{ 1.12f, w } }) sheet(h.a, h.b, kSill, kHead, L.body);
    else sheet(-w, w, kSill, kHead, kPane);
    if (!full) return;
    // Rubber round the glass, the door's frame, a threshold and its chains.
    for (float x : { -0.40f, 0.40f }) bar(m, Vec3(x, kFloor, z + 0.015f * e), Vec3(x, kHead + 0.02f, z + 0.015f * e), X * 0.018f, Z * 0.018f, kPole * 0.6f);
    bar(m, Vec3(-0.42f, kHead + 0.02f, z + 0.015f * e), Vec3(0.42f, kHead + 0.02f, z + 0.015f * e), Y * 0.018f, Z * 0.018f, kPole * 0.6f);
    box(m, Vec3(0, kFloor - 0.06f, z + 0.10f * e), Vec3(0.55f, 0.03f, 0.11f), kUnder * 2.0f);
    for (float x : { -1.25f, 1.25f }) bar(m, Vec3(x, kFloor, z + 0.05f * e), Vec3(x, 2.6f, z + 0.05f * e), X * 0.015f, Z * 0.015f, kPole);
    // The coupler, buffers and hoses.
    bar(m, Vec3(0, 0.78f, z - 0.4f * e), Vec3(0, 0.78f, z + 0.27f * e), X * 0.08f, Y * 0.08f, kUnder);
    box(m, Vec3(0, 0.78f, z + 0.24f * e), Vec3(0.17f, 0.13f, 0.055f), kUnder * 1.8f);
    box(m, Vec3(0, 0.88f, z - 0.05f * e), Vec3(1.15f, 0.08f, 0.10f), kUnder * 1.4f);
    if (!cab) return;
    for (float x : { -0.80f, 0.80f }) {
        rod(m, Vec3(x, 1.42f, z), Vec3(x, 1.42f, z + 0.05f * e), 0.16f, 0.15f, kPole * 0.8f, 12);
        rod(m, Vec3(x, kEave + 0.17f, z), Vec3(x, kEave + 0.17f, z + 0.05f * e), 0.07f, 0.06f, kPole * 0.8f, 8);
    }
    const Vec3 sign(0, 3.02f, z + 0.03f * e);
    box(m, sign, Vec3(0.52f, 0.075f, 0.025f), Vec3(.02f, .02f, .02f));
    letters(m, "3RD AVENUE", sign + Z * (0.030f * e), Z * e, 0.095f, Vec3(.75f, .62f, .22f));
    // A round plate with the line's own letter on the driver's side.
    rod(m, Vec3(-0.80f * e, 1.80f, z), Vec3(-0.80f * e, 1.80f, z + 0.02f * e), 0.145f, 0.145f, L.band, 16);
    letters(m, "K", Vec3(-0.80f * e, 1.80f, z + 0.028f * e), Z * e, 0.17f, kWhite);
}

void insides(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    SimpleMeshData& metal = p.of(NySkin::Metal);
    facing(m, Y, Vec3(-kCarWide, kFloor, -kCarHalf), Vec3(kCarWide, kFloor, -kCarHalf), Vec3(kCarWide, kFloor, kCarHalf), Vec3(-kCarWide, kFloor, kCarHalf), kDeck);
    static const Hole kRow[4] = { { -7.25f, -5.75f }, { -4.05f, -0.85f }, { 0.85f, 4.05f }, { 5.75f, 7.25f } };
    for (float s : { -1.0f, 1.0f })
        for (const Hole& r : kRow) {
            const float mid = 0.5f * (r.a + r.b), half = 0.5f * (r.b - r.a);
            box(m, Vec3(1.02f * s, kFloor + 0.42f, mid), Vec3(0.23f, 0.05f, half), kSeat);
            block(m, Vec3(1.215f * s, kFloor + 0.68f, mid), Vec3(0.03f, 0, 0), Vec3(0.02f * s, 0.22f, 0), Z * half, kSeat);
            box(m, Vec3(1.08f * s, kFloor + 0.19f, mid), Vec3(0.13f, 0.18f, half), kUnder * 3.0f);
            for (float z : { r.a, r.b }) bar(metal, Vec3(0.82f * s, kFloor, z), Vec3(0.82f * s, kEave, z), X * 0.016f, Z * 0.016f, kPole);
            bar(metal, Vec3(0.80f * s, 2.98f, r.a), Vec3(0.80f * s, 2.98f, r.b), X * 0.016f, Y * 0.016f, kPole);
        }
    for (float z : kDoorZ) rod(metal, Vec3(0, kFloor, z), Vec3(0, kEave, z), 0.02f, 0.02f, kPole, 6);
}

// The door leaves of the +x side. `way` +1: those that slide north, -1 south, 0 all.
void doorLeaves(NyPart& p, const Livery& L, int way) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float x = kCarWide - 0.5f * kThick, y0 = kFloor + 0.01f, y1 = kHead + 0.05f;
    for (float c : kDoorZ)
        for (int w : { -1, 1 }) {
            if (way && w != way) continue;
            const float a = w < 0 ? c - kDoorHalf : c, b = a + kDoorHalf;
            const float g0 = a + 0.12f, g1 = b - 0.12f, s0 = 1.95f, s1 = 2.78f;
            for (float side : { -1.0f, 1.0f }) {
                const float q = x + 0.018f * side;
                auto sheet = [&](float z0, float z1, float u0, float u1) { facing(m, X * side, Vec3(q, u0, z0), Vec3(q, u0, z1), Vec3(q, u1, z1), Vec3(q, u1, z0), L.door); };
                sheet(a, b, y0, s0); sheet(a, b, s1, y1); sheet(a, g0, s0, s1); sheet(g1, b, s0, s1);
            }
            const float meet = w < 0 ? b : a;        // the rubber edge where two leaves meet
            facing(m, Z * (w < 0 ? 1.0f : -1.0f), Vec3(x - 0.018f, y0, meet), Vec3(x + 0.018f, y0, meet), Vec3(x + 0.018f, y1, meet), Vec3(x - 0.018f, y1, meet), kUnder);
        }
}

void buildCar(NyPart& p, const Livery& L, bool cab) {
    for (float s : { -1.0f, 1.0f }) carSide(p, s, L);
    carRoof(p, L, true);
    carEnd(p, 1.0f, L, cab, true);
    carEnd(p, -1.0f, L, false, true);
    insides(p);
    SimpleMeshData& m = p.of(NySkin::Metal);
    facing(m, -Y, Vec3(-kCarWide, kFloor - 0.16f, -kCarHalf), Vec3(kCarWide, kFloor - 0.16f, -kCarHalf), Vec3(kCarWide, kFloor - 0.16f, kCarHalf), Vec3(-kCarWide, kFloor - 0.16f, kCarHalf), kUnder);
    for (float z : { -5.2f, 5.2f }) bogie(p, z, true);
    // What hangs under the floor: resistances, compressor, a reservoir, a battery box.
    box(m, Vec3(-0.80f, 0.64f, 1.4f), Vec3(0.38f, 0.26f, 1.3f), kUnder * 1.5f);
    box(m, Vec3(0.82f, 0.66f, -1.6f), Vec3(0.36f, 0.24f, 0.9f), kUnder * 1.8f);
    rod(m, Vec3(0.85f, 0.66f, 0.2f), Vec3(0.85f, 0.66f, 2.4f), 0.20f, 0.20f, kUnder * 1.6f, 10);
    box(m, Vec3(-0.80f, 0.68f, -1.7f), Vec3(0.30f, 0.20f, 0.7f), kUnder * 1.3f);
    if (cab) {        // the wall behind the driver, with its door to the car
        SimpleMeshData& in = p.of(NySkin::Plaster);
        for (float x : { -0.95f, 0.95f }) block(in, Vec3(x, 2.1f, 5.70f), X * 0.30f, Y * 1.0f, Z * 0.02f, kInside * 0.8f);
        box(in, Vec3(-0.85f, 1.75f, 7.1f), Vec3(0.35f, 0.12f, 0.2f), kUnder * 3.0f);
    }
}

// The same car from across the avenue: a closed box with its openings painted on.
void buildFarCar(NyPart& p, const Livery& L) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float low = kFloor - 0.16f, w = kCarWide;
    for (float s : { -1.0f, 1.0f }) {
        auto sheet = [&](float x, float a, float b, float y0, float y1, const Vec3& col) { facing(m, X * s, Vec3(x * s, y0, a), Vec3(x * s, y0, b), Vec3(x * s, y1, b), Vec3(x * s, y1, a), col); };
        sheet(w, -kCarHalf, kCarHalf, low, kHead + 0.06f, L.body);
        sheet(w, -kCarHalf, kCarHalf, kHead + 0.06f, kEave, L.band);
        for (const Hole& h : kWindow) sheet(w + 0.02f, h.a, h.b, kSill, kHead, kPane);
        for (float z : kDoorZ) for (float d : { -0.33f, 0.33f }) sheet(w + 0.02f, z + d - 0.2f, z + d + 0.2f, 1.95f, 2.78f, kPane);
        facing(p.glow, X * s, Vec3((w + 0.035f) * s, 2.70f, -7.0f), Vec3((w + 0.035f) * s, 2.70f, 7.0f), Vec3((w + 0.035f) * s, 2.78f, 7.0f), Vec3((w + 0.035f) * s, 2.78f, -7.0f), Vec3(.75f, .72f, .58f));
    }
    carRoof(p, L, false);
    for (float e : { -1.0f, 1.0f }) carEnd(p, e, L, false, false);
    facing(m, -Y, Vec3(-w, low, -kCarHalf), Vec3(w, low, -kCarHalf), Vec3(w, low, kCarHalf), Vec3(-w, low, kCarHalf), kUnder);
    for (float z : { -5.2f, 5.2f }) bogie(p, z, false);
    box(m, Vec3(0, 0.68f, 0), Vec3(1.1f, 0.24f, 2.6f), kUnder * 1.4f);
}

// ================================ the mover ==================================
constexpr float kNearCar = 75.0f, kNearLamp = 420.0f;

struct Trains final : NyMover {
    // Models 0..7: cab car and trailer, near and far, in each livery. Then, per
    // livery, a side's doors shut, and its leaves by the way they slide. Then lamps.
    enum { CabNear, TrailNear, CabFar, TrailFar, PerCar, DoorsShut = 2 * PerCar, LeafNorth, LeafSouth, PerDoor = 3,
           Head = DoorsShut + 2 * PerDoor, Tail, Lens0, Count = Lens0 + 3 };

    Trains() {
        models.resize(Count);
        for (int i = 0; i < 2; ++i) {
            buildCar(models[(size_t)(i * PerCar + CabNear)].part, kLivery[i], true);
            buildCar(models[(size_t)(i * PerCar + TrailNear)].part, kLivery[i], false);
            buildFarCar(models[(size_t)(i * PerCar + CabFar)].part, kLivery[i]);
            buildFarCar(models[(size_t)(i * PerCar + TrailFar)].part, kLivery[i]);
            for (int w : { 0, 1, -1 }) doorLeaves(models[(size_t)(DoorsShut + i * PerDoor + (w == 0 ? 0 : w > 0 ? 1 : 2))].part, kLivery[i], w);
        }
        const float z = kCarHalf + 0.06f;
        for (float x : { -0.80f, 0.80f }) {
            rod(models[Head].part.glow, Vec3(x, 1.42f, z), Vec3(x, 1.42f, z + 0.02f), 0.13f, 0.12f, Vec3(1.0f, .95f, .80f), 12);
            rod(models[Tail].part.glow, Vec3(x, kEave + 0.17f, z), Vec3(x, kEave + 0.17f, z + 0.02f), 0.055f, 0.05f, Vec3(1.0f, .04f, .03f), 8);
            rod(models[Tail].part.glow, Vec3(x, 1.42f, z), Vec3(x, 1.42f, z + 0.015f), 0.07f, 0.07f, Vec3(1.0f, .04f, .03f), 8);
        }
        const Vec3 aspect[3] = { { 1.0f, .05f, .03f }, { 1.0f, .62f, .06f }, { .08f, 1.0f, .45f } };
        for (int i = 0; i < 3; ++i) rod(models[(size_t)(Lens0 + i)].part.glow, Vec3(0, 0, -0.02f), Vec3(0, 0, 0.02f), 0.075f, 0.07f, aspect[i], 10);
    }

    void update(double seconds, float, const Vec3& eye) override {
        for (NyModel& m : models) m.at.clear();
        const Quat turned = quatFromBasis(-X, Y, -Z);
        for (int t = 0; t < kTrains; ++t) {
            const int livery = t & 1, base = livery * PerCar;
            for (int i = 0; i < kCars; ++i) {
                const Car c = car(seconds, t, i);
                const bool cab = i == 0 || i == kCars - 1, close = length(c.pos - eye) < kNearCar;
                const Vec3 f(std::sin(c.yaw), 0, std::cos(c.yaw)), r = cross(Y, f);
                const Quat q = quatFromBasis(r, Y, f);
                models[(size_t)(base + (close ? 0 : (int)CabFar) + (cab ? 0 : 1))].at.push_back(matFromQuatPos(q, c.pos));
                if (cab) models[(size_t)((i == 0) == (c.dir.z < 0.0f) ? Head : Tail)].at.push_back(matFromQuatPos(q, c.pos));
                if (!close) continue;
                for (float s : { -1.0f, 1.0f }) {
                    const Quat side = s > 0 ? q : quatFromBasis(-r, Y, -f);
                    const size_t doors = (size_t)(DoorsShut + livery * PerDoor);
                    const bool open = c.door > 0.0f && (float)c.side * r.x * s > 0.0f;
                    if (!open) { models[doors].at.push_back(matFromQuatPos(side, c.pos)); continue; }
                    const Vec3 slide = f * (s * 0.62f * c.door);
                    models[doors + 1].at.push_back(matFromQuatPos(side, c.pos + slide));
                    models[doors + 2].at.push_back(matFromQuatPos(side, c.pos - slide));
                }
            }
        }
        // ---- signals: red while a train is in the block ahead, yellow for the next one
        for (const Signal& s : signals()) {
            if (length(Vec3(kX, 0, s.z) - eye) > kNearLamp) continue;
            float gap = 1e9f;
            for (int t = 0; t < kTrains; ++t) {
                const Place p = place(seconds, t);
                if (p.way != s.way) continue;
                const float ahead = ((float)p.z - s.z) * (float)s.way + (float)kHalfTrain;
                if (ahead > 0.0f) gap = std::min(gap, ahead - 2.0f * (float)kHalfTrain);
            }
            const int aspect = gap < 100.0f ? 0 : gap < 230.0f ? 1 : 2;
            models[(size_t)(Lens0 + aspect)].at.push_back(matFromQuatPos(s.way > 0 ? turned : Quat(), lens(s, aspect)));
        }
    }
};
}

}} // namespace pm::nyel

namespace pm {
std::unique_ptr<NyMover> makeNyElevated() { return std::make_unique<nyel::Trains>(); }
}
