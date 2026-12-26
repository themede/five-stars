// QueensElTrain.cpp - the elevated line's timetable and its cars.
//
// Three trains, a third of the round apart. Each comes into a terminal on the track it
// ran on, stands there, and crosses over as it leaves; the next one is due two and a
// half minutes later, so the points are long clear.
#include "QueensElKit.h"

namespace pm {
namespace queensel {
namespace {
constexpr double kPull = 1.0, kFast = 14.0, kSlow = 8.0;               // m/s2, m/s, m/s over the points
constexpr double kStop = 22.0, kTurn = 46.0, kShut = 1.0, kSlide = 1.5;     // seconds at a platform, at an end; doors after the stop, their travel
constexpr double kPoints = 137.0;                                      // metres until the last car is off them

struct Leg { double t, dt, x, v, a; int way, station; };               // steady pull for a while

struct Timetable {
    std::vector<Leg> legs;
    double length = 0;
    void add(double dt, double v, double a, int way, int station) {
        double x = kStationX[std::max(station, 0)];
        if (station < 0) { const Leg& p = legs.back(); x = p.x + p.way * (p.v * p.dt + .5 * p.a * p.dt * p.dt); }
        legs.push_back({ length, dt, x, v, a, way, station });
        length += dt;
    }
    void run(double metres, double slow, int way) {
        double v = 0;
        if (slow > 0) {
            const double up = kSlow / kPull;
            add(up, 0, kPull, way, -1);
            add((slow - .5 * kSlow * up) / kSlow, kSlow, 0, way, -1);
            v = kSlow;
        }
        const double even = metres - slow - (kFast * kFast - v * v) / (2 * kPull) - kFast * kFast / (2 * kPull);
        add((kFast - v) / kPull, v, kPull, way, -1);
        add(even / kFast, kFast, 0, way, -1);
        add(kFast / kPull, kFast, -kPull, way, -1);
    }
    Timetable() {
        for (int way : { 1, -1 })
            for (int n = 0; n < kStations; ++n) {
                const int i = way > 0 ? n : kStations - 1 - n;
                const bool end = n == 0 || n == kStations - 1;
                add(end ? .5 * kTurn : kStop, 0, 0, way, i);           // an end's wait is halved by the turn, when the lamps change ends
                if (n + 1 < kStations) run(std::fabs(kStationX[i + way] - kStationX[i]), n ? 0 : kPoints, way);
            }
    }
};
const Timetable& timetable() { static const Timetable t; return t; }
} // namespace

double elCycle() { return timetable().length; }

Car elCar(double seconds, int train, int index) {
    const Timetable& T = timetable();
    double t = std::fmod(seconds + T.length * (double)train / kTrains, T.length);
    if (t < 0) t += T.length;
    size_t i = (size_t)(std::upper_bound(T.legs.begin(), T.legs.end(), t, [](double q, const Leg& l) { return q < l.t; }) - T.legs.begin());
    const Leg& l = T.legs[i ? i - 1 : 0];
    const double u = std::min(t - l.t, l.dt), x = l.x + l.way * (l.v * u + .5 * l.a * u * u) + ((double)index - .5 * (kCars - 1)) * (double)kCarPitch;
    Car c;
    // It sits on its two trucks, each on the rails.
    const float a = (float)(x - 5.2), b = (float)(x + 5.2);
    const Vec3 p(a, queens::kElRailY, trackZ(a, l.way)), q(b, queens::kElRailY, trackZ(b, l.way));
    c.pos = (p + q) * .5f;
    const Vec3 east = normalize(q - p);
    c.dir = east * (float)l.way;
    c.yaw = std::atan2(east.x, east.z) + (index == 0 || index == 2 ? PI : 0.0f);      // a cab at either end
    c.speed = (float)std::max(l.v + l.a * u, 0.0);
    c.station = l.station;
    if (l.station >= 0) {
        // The two halves of an end's wait are one stop.
        const bool end = l.station == 0 || l.station == kStations - 1, first = end && l.way == (l.station ? 1 : -1);
        const double since = end && !first ? u + l.dt : u, until = l.dt - u + (first ? l.dt : 0.0);
        c.door = smoothstep01((float)((std::min(since, until) - kShut) / kSlide));
        c.side = c.pos.z > queens::kElZ ? 1 : -1;
    }
    return c;
}
} // namespace queensel

namespace queenspart {
namespace rail {
namespace {
using namespace queensel;
constexpr float kSill = 2.00f, kHead = 2.90f, kEave = 3.10f, kRidge = 3.58f, kThick = .09f, kLow = kFloor - .17f;
const Vec3 kSea(.085f, .27f, .245f), kButter(.64f, .55f, .34f), kRoofRed(.22f, .085f, .06f), kGold(.60f, .43f, .10f), kInner(.60f, .57f, .46f),
    kUnder(.055f, .055f, .055f), kPole(.60f, .60f, .58f);
const Vec3 kSeat[2] = { Vec3(.50f, .27f, .06f), Vec3(.40f, .10f, .06f) };

struct Gap { float a, b; };
const Gap kDoor[3] = { { -5.55f, -4.25f }, { -.65f, .65f }, { 4.25f, 5.55f } };
const Gap kWindow[8] = { { -7.2f, -6.0f }, { -3.95f, -3.0f }, { -2.85f, -1.95f }, { -1.8f, -.9f }, { .9f, 1.8f }, { 1.95f, 2.85f }, { 3.0f, 3.95f },
    { 6.0f, 7.2f } };

// One side: a skin out, a skin in, and the depth between them round every opening.
void carSide(NyPart& p, float s) {
    SimpleMeshData &m = p.of(NySkin::Metal), &in = p.of(NySkin::Plaster);
    const float xo = kCarWide, xi = kCarWide - kThick;
    auto row = [&](std::vector<Gap> holes, float y0, float y1, const Vec3& col, const Vec3& inside) {
        std::sort(holes.begin(), holes.end(), [](const Gap& a, const Gap& b) { return a.a < b.a; });
        holes.push_back({ kCarHalf, kCarHalf });
        float z = -kCarHalf;
        for (const Gap& h : holes) {
            facing(m, X * s, Vec3(xo * s, y0, z), Vec3(xo * s, y0, h.a), Vec3(xo * s, y1, h.a), Vec3(xo * s, y1, z), col);
            facing(in, X * -s, Vec3(xi * s, y0, z), Vec3(xi * s, y0, h.a), Vec3(xi * s, y1, h.a), Vec3(xi * s, y1, z), inside);
            z = h.b;
        }
    };
    auto reveal = [&](const Gap& h, float y0, float y1, const Vec3& col) {
        for (float z : { h.a, h.b }) facing(m, Z * (z == h.a ? 1.0f : -1.0f), Vec3(xo * s, y0, z), Vec3(xi * s, y0, z), Vec3(xi * s, y1, z),
            Vec3(xo * s, y1, z), col * .7f);
        for (float y : { y0, y1 }) facing(m, Y * (y == y0 ? 1.0f : -1.0f), Vec3(xo * s, y, h.a), Vec3(xi * s, y, h.a), Vec3(xi * s, y, h.b),
            Vec3(xo * s, y, h.b), col * .7f);
    };
    const std::vector<Gap> doors(kDoor, kDoor + 3);
    std::vector<Gap> all(kWindow, kWindow + 8);
    all.insert(all.end(), kDoor, kDoor + 3);
    row(doors, kFloor, kSill, kSea, kInner * .7f);
    row(all, kSill, kHead, kButter, kInner);
    row({}, kHead, kEave, kSea, kInner);
    facing(m, X * s, Vec3(xo * s, kLow, -kCarHalf), Vec3(xo * s, kLow, kCarHalf), Vec3(xo * s, kFloor, kCarHalf), Vec3(xo * s, kFloor, -kCarHalf),
        kSea * .8f);
    for (const Gap& h : kDoor) {
        reveal(h, kFloor, kHead, kSea);
        box(m, Vec3((xo + .02f) * s, kFloor - .03f, .5f * (h.a + h.b)), Vec3(.045f, .022f, kDoorHalf), kPole * .8f);
    }
    for (const Gap& h : kWindow) {
        reveal(h, kSill, kHead, kButter);
        strap(m, Vec3((xo - .05f) * s, 2.62f, h.a), Vec3((xo - .05f) * s, 2.62f, h.b), Y * .02f, kOxblood);      // a sash that drops
    }
    // Gold lines over and under the windows, a row of rivets' worth of batten along the sill.
    for (float y : { kSill - .05f, kHead + .04f }) facing(m, X * s, Vec3((xo + .008f) * s, y - .013f, -kCarHalf), Vec3((xo + .008f) * s, y - .013f,
        kCarHalf), Vec3((xo + .008f) * s, y + .013f, kCarHalf), Vec3((xo + .008f) * s, y + .013f, -kCarHalf), kGold);
    for (const Gap& w : { Gap{ -kCarHalf, -5.55f }, Gap{ -4.25f, -.65f }, Gap{ .65f, 4.25f }, Gap{ 5.55f, kCarHalf } })
        for (float y : { 1.22f, 1.72f }) bar(m, Vec3((xo + .012f) * s, y, w.a + .08f), Vec3((xo + .012f) * s, y, w.b - .08f), X * .014f, Y * .018f,
            kSea * 1.35f);
    // Cards along the cornice inside, lit from behind: they are what makes a passing train glow.
    facing(p.glow, normalize(Vec3(-s, -.35f, 0)), Vec3((xi - .01f) * s, kHead + .02f, -7.3f), Vec3((xi - .01f) * s, kHead + .02f, 7.3f),
        Vec3((xi - .09f) * s, kEave - .015f, 7.3f), Vec3((xi - .09f) * s, kEave - .015f, -7.3f), Vec3(.85f, .74f, .50f));
}

// A monitor roof: two low slopes and a raised lantern with lights along its sides.
void carRoof(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float w = kCarWide + .05f, l = kCarHalf, q = .62f, y = kEave + .17f;
    for (float s : { -1.0f, 1.0f }) {
        facing(m, Vec3(s, 2, 0), Vec3(w * s, kEave - .02f, -l), Vec3(w * s, kEave - .02f, l), Vec3(1.1f * s, y - .03f, l), Vec3(1.1f * s, y - .03f,
            -l), kRoofRed);
        facing(m, Y, Vec3(1.1f * s, y - .03f, -l), Vec3(1.1f * s, y - .03f, l), Vec3(q * s, y, l), Vec3(q * s, y, -l), kRoofRed);
        facing(m, X * s, Vec3(q * s, y, -l + .5f), Vec3(q * s, y, l - .5f), Vec3(q * s, kRidge - .08f, l - .5f), Vec3(q * s, kRidge - .08f,
            -l + .5f), kButter * .9f);
        for (int i = 0; i < 7; ++i) {
            const float z = -6.0f + 2.0f * (float)i;
            facing(p.glow, X * s, Vec3((q + .012f) * s, y + .05f, z - .7f), Vec3((q + .012f) * s, y + .05f, z + .7f),
                Vec3((q + .012f) * s, kRidge - .12f, z + .7f), Vec3((q + .012f) * s, kRidge - .12f, z - .7f), Vec3(.62f, .42f, .16f));
        }
        facing(m, Vec3(s * .2f, 1, 0), Vec3((q + .07f) * s, kRidge - .09f, -l + .4f), Vec3((q + .07f) * s, kRidge - .09f, l - .4f),
            Vec3(0, kRidge, l - .4f), Vec3(0, kRidge, -l + .4f), kRoofRed * .85f);
        facing(m, -Y, Vec3((q + .07f) * s, kRidge - .10f, -l + .4f), Vec3((q + .07f) * s, kRidge - .10f, l - .4f), Vec3(q * s, kRidge - .10f,
            l - .4f), Vec3(q * s, kRidge - .10f, -l + .4f), kRoofRed * .6f);
        facing(m, Z * s, Vec3(-q, y, (l - .5f) * s), Vec3(q, y, (l - .5f) * s), Vec3(q, kRidge - .08f, (l - .5f) * s), Vec3(-q, kRidge - .08f,
            (l - .5f) * s), kButter * .9f);
        facing(m, Z * s, Vec3(-w, kEave - .02f, l * s), Vec3(w, kEave - .02f, l * s), Vec3(1.1f, y - .03f, l * s), Vec3(-1.1f, y - .03f, l * s),
            kSea);
    }
    facing(m, Y, Vec3(-q, y - .001f, -l), Vec3(q, y - .001f, -l), Vec3(q, y - .001f, l), Vec3(-q, y - .001f, l), kRoofRed);
    facing(p.of(NySkin::Plaster), -Y, Vec3(-kCarWide, kEave - .01f, -l), Vec3(kCarWide, kEave - .01f, -l), Vec3(kCarWide, kEave - .01f, l),
        Vec3(-kCarWide, kEave - .01f, l), kInner * 1.1f);
    for (int i = 0; i < 6; ++i) box(p.glow, Vec3(0, kEave - .05f, -6.25f + 2.5f * (float)i), Vec3(.09f, .03f, .5f), Vec3(1.0f, .88f, .62f));
}

void truck(NyPart& p, float z) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    for (float a : { -1.0f, 1.0f }) {
        for (float s : { -1.0f, 1.0f }) rod(m, Vec3(.68f * s, .42f, z + a), Vec3(.80f * s, .42f, z + a), .42f, .42f, kRailHead * .7f, 12);
        bar(m, Vec3(-.68f, .42f, z + a), Vec3(.68f, .42f, z + a), Y * .06f, Z * .06f, kUnder);
    }
    for (float s : { -1.0f, 1.0f }) {
        for (float a : { -1.0f, 1.0f }) box(m, Vec3(1.0f * s, .44f, z + a), Vec3(.09f, .14f, .15f), kUnder * 1.7f);
        strap(m, Vec3(1.0f * s, .60f, z - 1.2f), Vec3(1.0f * s, .60f, z + 1.2f), Y * .06f, kUnder * 1.4f);
        for (float e : { -1.0f, 1.0f }) strap(m, Vec3(1.02f * s, .62f, z + e * .95f), Vec3(1.02f * s, .30f, z + e * .25f), Y * .05f, kUnder * 1.3f);
        rod(m, Vec3(1.0f * s, .32f, z), Vec3(1.0f * s, .60f, z), .10f, .10f, Vec3(.22f, .16f, .08f), 7);
        box(m, Vec3(1.36f * s, .13f, z), Vec3(.12f, .025f, .10f), kRust);   // the shoe on the third rail
    }
    box(m, Vec3(0, .72f, z), Vec3(.95f, .13f, .30f), kUnder);
}

void carEnd(NyPart& p, float e, bool cab) {
    SimpleMeshData &m = p.of(NySkin::Metal), &in = p.of(NySkin::Plaster);
    const float z = kCarHalf * e, w = kCarWide;
    auto sheet = [&](float a, float b, float y0, float y1, const Vec3& col) {
        facing(m, Z * e, Vec3(a, y0, z), Vec3(b, y0, z), Vec3(b, y1, z), Vec3(a, y1, z), col);
        facing(in, Z * -e, Vec3(a, y0, z - .06f * e), Vec3(b, y0, z - .06f * e), Vec3(b, y1, z - .06f * e), Vec3(a, y1, z - .06f * e), kInner);
    };
    sheet(-w, w, kLow, kSill, kSea);
    sheet(-w, w, kHead, kEave - .02f, kSea);
    for (const Gap& h : { Gap{ -w, -1.14f }, Gap{ -.50f, -.26f }, Gap{ .26f, .50f }, Gap{ 1.14f, w } }) sheet(h.a, h.b, kSill, kHead, kButter);
    for (float x : { -.40f, .40f }) bar(m, Vec3(x, kFloor, z + .015f * e), Vec3(x, kHead + .02f, z + .015f * e), X * .018f, Z * .018f, kGold);
    bar(m, Vec3(0, .78f, z - .3f * e), Vec3(0, .78f, z + .24f * e), X * .09f, Y * .09f, kUnder * 1.6f);
    box(m, Vec3(0, .92f, z + .02f * e), Vec3(1.2f, .07f, .10f), kUnder * 1.4f);
    for (float x : { -1.22f, 1.22f }) bar(m, Vec3(x, kFloor, z + .05f * e), Vec3(x, 2.5f, z + .05f * e), X * .014f, Z * .014f, kPole);
    if (!cab) {                                    // a folding gate between two cars
        for (int i = 0; i < 4; ++i) strap(m, Vec3(-.36f + .18f * (float)i, kFloor, z + .10f * e), Vec3(-.18f + .18f * (float)i, 2.1f, z + .10f * e),
            X * .010f, kPole * .7f);
        return;
    }
    for (float x : { -.82f, .82f }) rod(m, Vec3(x, 1.45f, z), Vec3(x, 1.45f, z + .06f * e), .17f, .15f, kPole * .8f, 10);
    // hazard bars, in the line's gold
    for (int i = 0; i < 5; ++i) strap(m, Vec3(-1.25f + .5f * (float)i, 1.0f, z + .02f * e), Vec3(-1.0f + .5f * (float)i, 1.28f, z + .02f * e),
        X * .07f, kGold);
    box(m, Vec3(0, 3.0f, z + .03f * e), Vec3(.62f, .085f, .03f), Vec3(.02f, .02f, .02f));
}

void inside(NyPart& p) {
    SimpleMeshData &m = p.of(NySkin::Plaster), &metal = p.of(NySkin::Metal);
    facing(m, Y, Vec3(-kCarWide, kFloor, -kCarHalf), Vec3(kCarWide, kFloor, -kCarHalf), Vec3(kCarWide, kFloor, kCarHalf), Vec3(-kCarWide, kFloor,
        kCarHalf), Vec3(.19f, .13f, .09f));
    static const Gap row[4] = { { -7.4f, -5.8f }, { -4.05f, -.85f }, { .85f, 4.05f }, { 5.8f, 7.4f } };
    for (float s : { -1.0f, 1.0f })
        for (const Gap& r : row) {
            const int n = std::max(2, (int)std::lround((r.b - r.a) / .52f));
            for (int i = 0; i < n; ++i) {          // rattan, one place yellow, one place red
                const float z = lerpf(r.a, r.b, ((float)i + .5f) / (float)n), h = .5f * (r.b - r.a) / (float)n - .015f;
                box(m, Vec3(1.02f * s, kFloor + .42f, z), Vec3(.23f, .05f, h), kSeat[i & 1]);
                facing(m, X * -s, Vec3(1.20f * s, kFloor + .48f, z - h), Vec3(1.20f * s, kFloor + .48f, z + h), Vec3(1.235f * s, kFloor + .88f,
                    z + h), Vec3(1.235f * s, kFloor + .88f, z - h), kSeat[i & 1]);
            }
            facing(m, X * -s, Vec3(.95f * s, kFloor, r.a), Vec3(.95f * s, kFloor, r.b), Vec3(.95f * s, kFloor + .37f, r.b),
                Vec3(.95f * s, kFloor + .37f, r.a), kUnder * 3);
            bar(metal, Vec3(.78f * s, 2.95f, r.a), Vec3(.78f * s, 2.95f, r.b), X * .014f, Y * .014f, kPole);
            for (float z : { r.a, r.b }) bar(metal, Vec3(.80f * s, kFloor, z), Vec3(.80f * s, kEave, z), X * .014f, Z * .014f, kPole);
        }
}

void wholeCar(NyPart& p, bool cab) {
    for (float s : { -1.0f, 1.0f }) carSide(p, s);
    carRoof(p);
    carEnd(p, 1, cab);
    carEnd(p, -1, false);
    inside(p);
    SimpleMeshData& m = p.of(NySkin::Metal);
    facing(m, -Y, Vec3(-kCarWide, kLow, -kCarHalf), Vec3(kCarWide, kLow, -kCarHalf), Vec3(kCarWide, kLow, kCarHalf), Vec3(-kCarWide, kLow, kCarHalf),
        kUnder);
    for (float z : { -5.2f, 5.2f }) truck(p, z);
    box(m, Vec3(-.80f, .66f, 1.2f), Vec3(.40f, .24f, 1.4f), kUnder * 1.6f);
    box(m, Vec3(.82f, .66f, -1.4f), Vec3(.36f, .24f, 1.0f), kUnder * 1.9f);
    rod(m, Vec3(.85f, .66f, .2f), Vec3(.85f, .66f, 2.4f), .20f, .20f, kUnder * 1.5f, 8);
    for (float s : { -1.0f, 1.0f }) text(m, Vec3((kCarWide + .02f) * s, 1.40f, 2.45f), X * s, .20f, "MERIDIAN", kGold);
}

// The three leaves of the +x side that slide the same way.
void leaves(NyPart& p, int way) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float x = kCarWide - .5f * kThick;
    for (const Gap& d : kDoor) {
        const float mid = .5f * (d.a + d.b), a = way < 0 ? d.a : mid, b = way < 0 ? mid : d.b;
        for (float s : { -1.0f, 1.0f }) {
            auto sheet = [&](float z0, float z1, float y0, float y1) { const float q = x + .018f * s;
                facing(m, X * s, Vec3(q, y0, z0), Vec3(q, y0, z1), Vec3(q, y1, z1), Vec3(q, y1, z0), y0 < 1.9f ? kSea * 1.2f : kButter); };
            sheet(a, b, kFloor + .01f, 1.92f); sheet(a, b, 2.80f, kHead);
            sheet(a, a + .12f, 1.92f, 2.80f); sheet(b - .12f, b, 1.92f, 2.80f);
        }
        const float meet = way < 0 ? b : a;
        facing(m, Z * (way < 0 ? 1.0f : -1.0f), Vec3(x - .018f, kFloor, meet), Vec3(x + .018f, kFloor, meet), Vec3(x + .018f, kHead, meet),
            Vec3(x - .018f, kHead, meet), kUnder);
    }
}

struct Trains final : Ride {
    enum { Cab, Trailer, LeafA, LeafB, Head, Tail, East, West, Minute, Hour, Red, Green, Count };
    size_t first = 0;
    void models(std::vector<NyModel>& all) override {
        first = all.size();
        all.resize(first + Count);
        auto part = [&](int i) -> NyPart& { return all[first + (size_t)i].part; };
        wholeCar(part(Cab), true);
        wholeCar(part(Trailer), false);
        leaves(part(LeafA), 1); leaves(part(LeafB), -1);
        part(LeafA).range = part(LeafB).range = 260.0f;
        const float z = kCarHalf + .065f;
        for (float x : { -.82f, .82f }) {
            rod(part(Head).glow, Vec3(x, 1.45f, z), Vec3(x, 1.45f, z + .02f), .13f, .12f, Vec3(1.0f, .93f, .74f), 10);
            rod(part(Tail).glow, Vec3(x, 1.45f, z), Vec3(x, 1.45f, z + .02f), .09f, .08f, Vec3(1.0f, .04f, .03f), 8);
        }
        for (int i : { East, West }) {             // boards in the end over the door, and in a window of each side
            const char* to = i == East ? "PAVILION ST" : "GANTRY ST";
            text(part(i).glow, Vec3(0, 2.955f, z), Z, .09f, to, Vec3(1.0f, .72f, .22f));
        }
        for (int i : { Minute, Hour }) {
            const float l = i == Minute ? .23f : .15f, w = i == Minute ? .010f : .016f;
            facing(part(i).of(NySkin::Ironwork), Z, Vec3(-w, -.05f, 0), Vec3(w, -.05f, 0), Vec3(w * .5f, l, 0), Vec3(-w * .5f, l, 0), kIron);
            part(i).range = 60.0f;
        }
        for (int i : { Red, Green }) { rod(part(i).glow, Vec3(0, 0, 0), Vec3(0, 0, .02f), .07f, .065f, i == Red ? Vec3(1.0f, .05f, .03f) : Vec3(.08f,
            1.0f, .45f), 9); part(i).range = 400.0f; }
    }
    void pose(std::vector<NyModel>& all, double seconds, float hour) override {
        auto put = [&](int i, const Mat4& a) { all[first + (size_t)i].at.push_back(a); };
        for (int i = 0; i < Count; ++i) all[first + (size_t)i].at.clear();
        float busy[2][kStations] = {};             // how near a train is beyond each station, eastbound and westbound
        for (auto& b : busy) for (float& v : b) v = 1e9f;
        for (int t = 0; t < kTrains; ++t)
            for (int i = 0; i < kCars; ++i) {
                const Car c = elCar(seconds, t, i);
                const bool cab = i == 0 || i == kCars - 1, east = c.dir.x > 0;
                put(cab ? Cab : Trailer, nykit::pose(c.pos, c.yaw));
                if (cab) {
                    const bool leads = (i != 0) == east;
                    put(leads ? Head : Tail, nykit::pose(c.pos, c.yaw));
                    put(east ? East : West, nykit::pose(c.pos, c.yaw));
                }
                const Vec3 f = heading(c.yaw), r = cross(kUp, f);
                for (float s : { 1.0f, -1.0f }) {
                    const bool open = (float)c.side * r.z * s > 0;
                    const Vec3 slide = f * (s * (open ? .60f * c.door : 0.0f));
                    put(LeafA, nykit::pose(c.pos + slide, c.yaw + (s > 0 ? 0 : PI)));
                    put(LeafB, nykit::pose(c.pos - slide, c.yaw + (s > 0 ? 0 : PI)));
                }
                for (int k = 0; k < kStations; ++k) {
                    const float ahead = (c.pos.x - kStationX[k]) * (east ? 1.0f : -1.0f) - kPlatformHalf;
                    if (ahead > 0) busy[east ? 0 : 1][k] = std::min(busy[east ? 0 : 1][k], ahead);
                }
            }
        // Red until the last car is well past the next signal.
        for (int way : { 1, -1 })
            for (int k = 0; k < kStations; ++k) {
                const float x = kStationX[k] + (float)way * (kPlatformHalf + 4.0f);
                if (x < kElX0 + 20 || x > kElX1 - 20) continue;
                const bool red = busy[way > 0 ? 0 : 1][k] < 330.0f;
                put(red ? Red : Green, nykit::pose(Vec3(x - (float)way * .11f, kTieTop + 2.67f + (red ? -.16f : .16f), kElZ - (float)way * 4.28f),
                    way > 0 ? -HALF_PI : HALF_PI));
            }
        for (int i = 0; i < kStations; ++i)
            for (float side : { -1.0f, 1.0f })
                for (float d : { -1.0f, 1.0f }) {
                    const Vec3 c = elClock(i, side) + X * (d * .108f);
                    put(Minute, nykit::pose(c + X * (d * .006f), d * HALF_PI, 0, -TWO_PI * std::fmod(hour, 1.0f)));
                    put(Hour, nykit::pose(c, d * HALF_PI, 0, -TWO_PI * std::fmod(hour, 12.0f) / 12.0f));
                }
    }
};
} // namespace
} // namespace rail

std::unique_ptr<Ride> elTrains() { return std::make_unique<rail::Trains>(); }
} // namespace queenspart
} // namespace pm
