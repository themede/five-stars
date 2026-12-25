// Everything on the river that moves, as functions of time.
//
// Nobody looks out for anybody here, so the timetable does it. The two ferries cross
// together, for three minutes in every five, and are both in their slips for the other
// two. Everything that goes up and down the river goes round a closed track whose two
// crossings of the ferry's lanes are a multiple of five minutes apart, and starts so
// that both fall in the middle of that gap. The tracks lie one inside another.
#include "NyHarbourMove.h"
#include "NyHarbourBoats.h"

namespace pm {
namespace nyharbour {
using namespace nykit;
namespace {
constexpr double kBeat = 300.0, kCrossing = 180.0, kGap = 240.0;   // seconds: slot, ferry under way, middle of the gap

float turns(double t, double period, double phase = 0.0) {         // 0..1 round a cycle
    const double u = t / period + phase;
    return (float)(u - std::floor(u));
}

struct Spot { Vec3 p; float yaw; };

// Up the east side and down the west: two straights and two half circles. All between
// the bridge towers, for past the second one the deck comes down lower than a tug.
struct Track {
    float xw, xe, straight;                // straights at x = xw and xe, from -straight to straight
    double period;
    Spot at(double t, int slot) const {
        const float R = .5f * (xe - xw), mid = .5f * (xe + xw), arc = PI * R, all = 4 * straight + 2 * arc;
        float s = all * turns(t - kGap - kBeat * slot, period);        // 0: northbound, abreast of the ferry house
        if (s < straight) return { Vec3(xe, 0, s), 0 };
        s -= straight;
        if (s < arc) return { Vec3(mid + R * std::cos(s / R), 0, straight + R * std::sin(s / R)), -s / R };
        s -= arc;
        if (s < 2 * straight) return { Vec3(xw, 0, straight - s), -PI };
        s -= 2 * straight;
        if (s < arc) return { Vec3(mid - R * std::cos(s / R), 0, -straight - R * std::sin(s / R)), -PI - s / R };
        return { Vec3(xe, 0, -straight + (s - arc)), 0 };
    }
};
const Track kFreight{ 960, 1210, 1010, 4 * kBeat };
const Track kTour{ 1050, 1130, 850, 2 * kBeat };

// How far across the ferries are, 0 at the district, 1 at the far landing; and how fast.
float ferryAcross(double t, float& speed) {
    const double u = std::fmod(t, 2 * kBeat);
    const bool back = u >= kBeat;
    const float s = saturate((float)((back ? u - kBeat : u) / kCrossing)), v = 30 * sq(s) * sq(1 - s);
    speed = (back ? -v : v) * (kBerthE - kBerthW) / (float)kCrossing;
    return back ? 1 - smootherstep01(s) : smootherstep01(s);
}
Spot ferryAt(float u, float side) {
    const float wide = 26 * side, bow = std::sin(PI * u);
    return { Vec3(lerpf(kBerthW, kBerthE, u), 0, side * kSlipZ + wide * bow * bow * bow * bow),
             HALF_PI - std::atan(wide * 4 * bow * bow * bow * std::cos(PI * u) * PI / (kBerthE - kBerthW)) };
}

struct Sail { Vec3 c; float rx, rz; double period; double phase; int look; bool against; };
struct Gull { Vec3 c; float r; double period, phase; float flap; bool against; };
struct Mark { Vec3 p; bool red; float phase; };

struct River : HarbourMover {
    std::vector<Sail> sails;
    std::vector<Gull> gulls;
    std::vector<Mark> marks;
    SailPlan plan[4];
    int ferryBoat, freight[2], tour, hull_[4], main_[4], jib_[4], heliBody, heliRotor, bird, wing[2], buoys[2];
    int ferryWake, freightWake, tourWake, sailWake;

    int add(NyPart&& p, Craft k, float range = 0) {
        models.emplace_back();
        models.back().part = std::move(p);
        models.back().part.range = range;
        kind.push_back(k);
        return (int)models.size() - 1;
    }
    void put(int model, const Mat4& m) { models[(size_t)model].at.push_back(m); }

    River() {
        ferryBoat = add(ferry(), Craft::Boat);
        for (int i = 0; i < 2; ++i) freight[i] = add(tugAndBarge(i), Craft::Boat);
        tour = add(sightseer(), Craft::Boat);
        for (int i = 0; i < 4; ++i) {
            hull_[i] = add(yachtHull(i, plan[i]), Craft::Boat);
            main_[i] = add(mainSail(plan[i], i), Craft::Part);
            jib_[i] = add(jib(plan[i]), Craft::Part);
        }
        heliBody = add(helicopter(Vec3(.05f, .16f, .30f)), Craft::Flyer);
        heliRotor = add(rotor(), Craft::Part);
        bird = add(gullBody(), Craft::Flyer, 260);
        for (int i = 0; i < 2; ++i) wing[i] = add(gullWing(i ? 1.0f : -1.0f), Craft::Part, 260);
        for (int i = 0; i < 2; ++i) buoys[i] = add(buoy(i == 1), Craft::Buoy);
        ferryWake = add(wake(60, 15), Craft::Wake, 600);
        freightWake = add(wake(86, 14), Craft::Wake, 600);
        tourWake = add(wake(34, 8.4f), Craft::Wake, 600);
        sailWake = add(wake(9.5f, 2.9f), Craft::Wake, 300);

        // Each pair of yachts has a stretch of water to itself.
        struct Water_ { float x, z, rx, rz; };
        static const Water_ reach[7] = { { 918, 530, 13, 88 }, { 1520, 480, 100, 108 }, { 1530, 765, 110, 120 }, { 1520, 1055, 110, 120 },
                                         { 1530, -220, 100, 108 }, { 1540, -520, 110, 130 }, { 1530, -860, 110, 140 } };
        for (int i = 0; i < 7; ++i)
            for (int k = 0; k < 2; ++k) {
                const Water_& w = reach[i];
                const double round = PI * (3 * (w.rx + w.rz) - std::sqrt((3 * w.rx + w.rz) * (w.rx + 3 * w.rz)));
                sails.push_back({ Vec3(w.x, 0, w.z), w.rx, w.rz, round / (2.4 + .15 * (i % 4)), .5 * k + .13 * i, (i * 3 + k) % 4, (i & 1) != 0 });
            }
        // Gulls over the pier ends, each at its own height so that two never meet.
        static const Vec3 flock[5] = { { 893, 9, -480 }, { 936, 10, -240 }, { 905, 24, 0 }, { 905, 20, 330 }, { 930, 20, 800 } };
        uint32_t rng = 0x6A11u;
        for (const Vec3& f : flock)
            for (int k = 0; k < 6; ++k) {
                const float r = pick(rng, 6, 14);
                gulls.push_back({ f + kUp * (1.5f * (float)k), r, TWO_PI * r / pick(rng, 5.5f, 7.5f), rnd(rng), pick(rng, 0, 6), rnd(rng) < .5f });
            }
        for (float z : { -900.0f, -600.0f, -300.0f, 130.0f, 430.0f, 730.0f })
            for (int s = 0; s < 2; ++s) marks.push_back({ Vec3(s ? 1170.0f : 1005.0f, 0, z), s == 1, z * .37f + (float)s });
    }

    // Afloat: a slow heave and a nod, longer boats less of it.
    static Mat4 afloat(const Spot& s, double t, float len, float roll = 0) {
        const float w = 2.6f / (2.6f + .06f * len), a = s.p.x * .013f + s.p.z * .017f;
        const float x = (float)std::fmod(t, 4000.0 * PI);
        return pose(s.p + kUp * (kWater + .10f * w * std::sin(1.1f * x + a)), s.yaw, .022f * w * std::sin(1.3f * x + a * 1.7f), roll + .03f * w * std::sin(.9f * x + a * 2.3f));
    }
    void foam(int model, const Spot& s, float speed, float full) {
        const float k = saturate(std::fabs(speed) / full);
        put(model, matScale(Vec3(1, std::max(k, .02f), 1)) * pose(s.p + kUp * (kWater - .02f - .3f * (1 - k)), speed < 0 ? s.yaw + PI : s.yaw));
    }

    void update(double t, float, const Vec3&) override {
        for (NyModel& m : models) m.at.clear();
        float speed;
        const float u = ferryAcross(t, speed);
        for (float side : { -1.0f, 1.0f }) {                       // one leaves each bank at the same moment
            const Spot s = ferryAt(side < 0 ? u : 1 - u, side);
            put(ferryBoat, afloat(s, t, 60));
            foam(ferryWake, s, side < 0 ? speed : -speed, 7);
        }
        for (int i = 0; i < 3; ++i) {
            const Spot s = kFreight.at(t, i);
            put(freight[i & 1], afloat(s, t, 86));
            foam(freightWake, s, 3.2f, 4.2f);
        }
        for (int i = 0; i < 2; ++i) {
            const Spot s = kTour.at(t, i);
            put(tour, afloat(s, t, 34));
            foam(tourWake, s, 6, 6);
        }
        for (const Sail& b : sails) {
            const float a = TWO_PI * turns(t, b.period, b.phase) * (b.against ? -1.0f : 1.0f), way = b.against ? -1.0f : 1.0f;
            const Vec3 go(b.rx * std::cos(a) * way, 0, -b.rz * std::sin(a) * way);
            const Spot s{ b.c + Vec3(b.rx * std::sin(a), 0, b.rz * std::cos(a)), std::atan2(go.x, go.z) };
            // The breeze blows to the north-east. The boom goes out to leeward, all the way
            // when running, and comes across quickly but not at once when the stern passes the wind.
            const float wind = .7f - s.yaw, lee = std::sin(wind);
            const float out = 1.25f * .5f * (1 + std::cos(wind)) * clampf(lee * 4, -1, 1) + .10f * lee;
            const SailPlan& q = plan[b.look];
            const Mat4 at = afloat(s, t, 9, .26f * lee * (1 - .4f * std::fabs(std::cos(wind))));
            put(hull_[b.look], at);
            put(main_[b.look], pose(Vec3(0, 0, q.boom), -out) * at);
            put(jib_[b.look], pose(Vec3(0, 0, q.stay), -.45f * out) * at);
            foam(sailWake, s, 2.0f, 5.0f);
        }
        // Two helicopters: one keeps to the river, over the bridge's towers, one is above every roof.
        for (int i = 0; i < 2; ++i) {
            const Vec3 c = i ? Vec3(40, 430, 0) : Vec3(1230, 165, 100), h = i ? Vec3(620, 10, 820) : Vec3(320, 14, 880);
            const float a = TWO_PI * turns(t, i ? 126.0 : 112.0, .3 * i);
            const Vec3 p = c + Vec3(h.x * std::sin(a), h.y * std::sin(2 * a), h.z * std::cos(a));
            const Mat4 at = pose(p, std::atan2(h.x * std::cos(a), -h.z * std::sin(a)), -.09f, .22f);
            put(heliBody, at);
            put(heliRotor, pose(Vec3(), TWO_PI * turns(t, .163)) * at);
        }
        for (const Gull& g : gulls) {
            const float way = g.against ? -1.0f : 1.0f, a = TWO_PI * turns(t, g.period, g.phase) * way;
            const float x = (float)std::fmod(t, 4000.0 * PI) + g.flap;
            const Vec3 p = g.c + Vec3(g.r * std::sin(a), .35f * std::sin(.7f * x), g.r * std::cos(a));
            const Mat4 at = pose(p, a + HALF_PI * way, 0, .38f * way);
            // A few beats, then a glide with the wings held up a little.
            const float beat = smoothstep01((std::sin(.55f * x) + .1f) * 2.5f), lift = .12f + .62f * beat * std::sin(17 * x);
            put(bird, at);
            put(wing[0], pose(Vec3(), 0, 0, lift) * at);
            put(wing[1], pose(Vec3(), 0, 0, -lift) * at);
        }
        const float x = (float)std::fmod(t, 4000.0 * PI);
        for (const Mark& m : marks)
            put(buoys[m.red], pose(m.p + kUp * (kWater + .12f * std::sin(1.2f * x + m.phase)), m.phase, .09f * std::sin(1.5f * x + m.phase * 2), .08f * std::sin(1.1f * x + m.phase * 3)));
    }
};
}
}

std::unique_ptr<NyMover> makeNyHarbour() {
    auto m = std::make_unique<nyharbour::River>();
    m->update(0.0, 12.0f, Vec3());
    return m;
}
} // namespace pm
