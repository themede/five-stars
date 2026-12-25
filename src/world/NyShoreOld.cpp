// NyShoreOld.cpp - see NyShoreOld.h.
#include "NyShoreOld.h"
#include "KingsKit.h"

namespace pm {
namespace nyshore {
namespace {
// One of the three machines Kings has, posed for the moment last asked about.
struct Machine {
    std::unique_ptr<kingspart::Ride> ride;
    std::vector<NyModel> model;
    double at = -1e300;
    explicit Machine(std::unique_ptr<kingspart::Ride> r) : ride(std::move(r)) {
        ride->models(model);
        for (NyModel& m : model) m.part = NyPart{};    // only the places are wanted
    }
    const std::vector<NyModel>& now(double t) {
        if (t != at) {
            ride->pose(model, t, 12.0f);
            at = t;
        }
        return model;
    }
};
Machine& machine(OldRide r) {
    static Machine flyer(kingspart::coasterTrain()), wheel(kingspart::wheelRide()), fair(kingspart::fairRides());
    return r == OldRide::Flyer ? flyer : r == OldRide::Wheel ? wheel : fair;
}
// The fair's models in the order it adds them: the carousel's floor, three rows of
// seahorses, two colours of canopy, the chairs' crown, the chairs.
constexpr size_t kHorse = 1, kChute = 4, kChair = 7;

Pose seatOn(const Mat4& m, const Vec3& hips) {
    const Vec3 r(m.m[0][0], m.m[0][1], m.m[0][2]), u(m.m[1][0], m.m[1][1], m.m[1][2]), f(m.m[2][0], m.m[2][1], m.m[2][2]),
        o(m.m[3][0], m.m[3][1], m.m[3][2]);
    Pose p;
    p.pos = o + r * hips.x + u * hips.y + f * hips.z;
    p.fwd = f;
    p.up = u;
    return p;
}
bool stands(OldRide r, double t, int i) {
    const Vec3 a = oldSeat(r, t, i).pos;
    if (r == OldRide::Wheel) return a.y < 1.95f;                 // the car's floor within a step of the platform
    if (r == OldRide::Parachutes && a.y > 1.2f) return false;    // it also stands still at the top
    return length(oldSeat(r, t + .06, i).pos - a) < .002f;
}
}

const RideInfo& oldRideInfo(OldRide r) {
    using namespace kingspart;
    static const RideInfo info[kOldRides] = {
        { "The Breakwater Flyer", "ride the Flyer", 900, 16, Vec3(2008.55f, 1.9f, -754.5f), Vec3(2008.55f, 1.9f, -752.5f), 2.2f },
        { "The Great Wheel", "take a car on the wheel", 800, 64, Vec3(kWheelX, .6f, kWheelZ + 2.4f), Vec3(kWheelX, .6f, kWheelZ + 2.4f), 2.2f },
        { "The Seahorse Carousel", "ride a seahorse", 400, 30, Vec3(kHorseX, 0, kHorseZ + 11.6f), Vec3(kHorseX + .8f, 0, kHorseZ + 11.6f), 2.2f },
        { "The Parachute Tower", "be hauled up and dropped", 800, 16, Vec3(kDropX, 0, kDropZ + 13.4f), Vec3(kDropX, 0, kDropZ + 13.8f), 2.0f },
        { "The Flying Chairs", "fly in a chair", 600, 18, Vec3(kSwingX, 0, kSwingZ + 12.4f), Vec3(kSwingX, 0, kSwingZ + 12.8f), 2.0f },
    };
    return info[(int)r];
}
Pose oldSeat(OldRide r, double t, int i) {
    const std::vector<NyModel>& m = machine(r).now(t);
    const float side = i & 1 ? .33f : -.33f;
    switch (r) {
    case OldRide::Flyer: {    // four cars, two rows in each, the front row first
        const int car = i / 4;
        return seatOn(car ? m[1].at[(size_t)(car - 1)] : m[0].at[0], Vec3(side, .66f, i % 4 < 2 ? .20f : -.98f));
    }
    case OldRide::Wheel: {    // benches along both sides of a car, faces inward
        const int car = i / 4;
        const float bench = i % 4 < 2 ? 1.0f : -1.0f;
        Pose p = seatOn(m[1 + (size_t)(car % 2)].at[(size_t)(car / 2)], Vec3(bench * .75f, -1.86f, side * 1.5f));
        p.fwd = p.right() * -bench;
        return p;
    }
    case OldRide::Seahorses: return seatOn(m[kHorse + (size_t)(i / 10)].at[(size_t)(i % 10)], Vec3(0, 1.18f, 0));
    case OldRide::Parachutes: return seatOn(m[kChute + (size_t)(i / 2 % 2)].at[(size_t)(i / 4)], Vec3(side, .62f, 0));
    case OldRide::Chairs: return seatOn(m[kChair].at[(size_t)i], Vec3(0, -4.95f, 0));
    default: return Pose{};
    }
}
float oldSeatLeft(OldRide r, double t, int i) {
    // Found by looking ahead, first by whole steps, then to a tenth of a second, and kept
    // until that moment comes: the answer for a whole car, which stands or goes as one.
    struct Known {
        double from = 0, to = -1;
        bool stands = false;
    };
    static Known all[kOldRides][32];
    const int car = r == OldRide::Flyer || r == OldRide::Wheel ? i / 4
                    : r == OldRide::Parachutes                 ? i / 2
                                                               : i,
              first = r == OldRide::Flyer || r == OldRide::Wheel ? car * 4
                      : r == OldRide::Parachutes                 ? car * 2
                                                                 : car;
    Known& k = all[(int)r][car];
    if (t < k.from || t >= k.to) {
        k.from = t;
        k.stands = stands(r, t, first);
        double from = t, to = t;
        for (int n = 0; n < 240 && stands(r, to, first) == k.stands; ++n) {
            from = to;
            to += .75;
        }
        while (to - from > .1) {
            const double mid = .5 * (from + to);
            (stands(r, mid, first) == k.stands ? from : to) = mid;
        }
        k.to = to;
    }
    return k.stands ? (float)(k.to - t) : (float)(t - k.to);
}
int oldFreeSeat(OldRide r, double t) {
    const RideInfo& info = oldRideInfo(r);
    int best = -1;
    float closest = 1e9f;
    for (int i = 0; i < info.seats; ++i) {
        if (oldSeatLeft(r, t, i) < 1.6f) continue;
        const float d = length(oldSeat(r, t, i).pos - info.gate);
        if (d < closest) {
            closest = d;
            best = i;
        }
    }
    return best;
}
}    // namespace nyshore
}    // namespace pm
