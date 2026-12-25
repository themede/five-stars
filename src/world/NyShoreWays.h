// =============================================================================
//  NyShoreWays.h - where everything that moves on Halcyon Shore is at a moment.
//
//  The movers that draw the rides, the player who sits in them, the people who may
//  be put in their seats and the tests all ask here, so none can disagree. Every
//  answer is a function of the time alone.
//
//  Track: a closed way for wheels - rounded corners in plan, half waves in height,
//  the whole smoothed until its curvature has no steps, banked for the speed it is
//  taken at.
// =============================================================================
#pragma once
#include <functional>
#include <vector>
#include "NyShorePlan.h"

namespace pm {
namespace nyshore {

struct Pose {
    Vec3 pos, fwd{ 0, 0, 1 }, up{ 0, 1, 0 };
    Vec3 right() const { return cross(up, fwd); }
    Vec3 at(float x, float y, float z) const { return pos + right() * x + up * y + fwd * z; }
    Mat4 mat() const;
};

class Track {
public:
    struct Corner {
        float x, y, z, r;
    };    // r: the bend's radius; 0: a place on a straight that only gives a height
    struct Knot {
        Vec3 pos, dir, up;
        float v = 0, t = 0;
    };
    // `rounds` of smoothing: the curve gives way by about .35 * sqrt(rounds) metres.
    Track(const std::vector<Corner>& way, int rounds);
    // What the wheels do: metres a second at s. `dwell` seconds at s = 0; `ease` metres to get away and to stop.
    void run(const std::function<float(float s)>& speed, float dwell, float ease);
    void bank(float share, float most);    // lean into the bends: 1 is all of it, `most` radians at most

    float length() const { return m_len; }
    float period() const { return m_period; }
    float dwell() const { return m_dwell; }
    float speed(float s) const;
    Pose at(float s) const;
    // Metres from the stop at a time; vehicle `n` of `of` follows evenly behind in time.
    float when(double t, int n = 0, int of = 1) const;
    float left(double t, int n, int of) const;                  // seconds this one still stands; below 0: until it comes back
    float place(float x, float z, float y = -1000.0f) const;    // the s nearest to a place
    const std::vector<Knot>& knots() const { return m_k; }
    static constexpr float kStep = 0.5f;

private:
    void clock(float ease);
    std::vector<Knot> m_k;
    float m_len = 0, m_step = kStep, m_dwell = 0, m_period = 1;
};

// A ride that stands, gathers way, turns and stops again: `turns` whole rounds in each cycle.
struct Rounds {
    double cycle;
    float still, ramp, turns;
    double turned(double t) const;       // since time 0, in rounds
    float rate(double t) const;          // rounds a second
    double when(double rounds) const;    // the first moment it had turned so far
    float left(double t) const;          // seconds it still stands; below 0: until it stands again
};

enum class Ride : int { Cups = 0, Dodgems, Ghost, Flume, Little, Count };
constexpr int kRides = (int)Ride::Count;
struct RideInfo {
    const char* name;
    const char* verb;
    int cents;
    int seats;
    Vec3 gate, off;
    float reach;
};
const RideInfo& rideInfo(Ride r);
// The hips of whoever sits in seat `i`, and the way he faces.
Pose seat(Ride r, double t, int i);
// Seconds this seat's car can still be got into or out of; below 0: until it next can.
float seatLeft(Ride r, double t, int i);
// The seat somebody at the gate would get now, or -1.
int freeSeat(Ride r, double t);

// ---- the teacups -------------------------------------------------------------------
extern const Rounds kCupRounds;
constexpr float kDiscR = 8.4f, kTableAt = 4.6f, kTableR = 3.3f, kCupAt = 2.05f, kCupR = 1.05f;
float discAngle(double t), tableAngle(double t, int table), cupAngle(double t, int cup);
Vec3 tableMiddle(double t, int table);
Vec3 cupMiddle(double t, int cup);

// ---- the dodgems --------------------------------------------------------------------
constexpr int kDodgemCars = 12;
constexpr double kDodgemCycle = 110.0;
constexpr float kDodgemStill = 24.0f, kDodgemR = 0.92f;    // a car's bumper is a circle to all the others
Plot dodgemFloor();
struct Dodgem {
    Vec3 at;
    float yaw;
    float speed;
    float jolt;
};    // jolt: how lately it was hit, 1..0
Dodgem dodgem(double t, int car);
bool dodgemsRun(double t);

// ---- the ghost hotel -----------------------------------------------------------------
constexpr int kGhostCars = 6;
const Track& corridors();
Pose ghostCar(double t, int car);
// How long ago a car passed a place on the way, in seconds: what wakes a figure.
float ghostSince(double t, float s);

// ---- the log flume -------------------------------------------------------------------
constexpr int kLogs = 6;
const Track& channel();
Pose logBoat(double t, int log);
struct FlumeMarks {
    float lift, top, drop, splash;
};
const FlumeMarks& flumeMarks();
float splashSince(double t);    // seconds since the last log came down

// ---- the children's railway ------------------------------------------------------------
constexpr int kWaggons = 5;    // the engine first
constexpr float kWaggonPitch = 2.1f;
const Track& littleTrack();
Pose waggon(double t, int i);

// Angle from noon in a whole number of turns, for a hand of a clock and the like.
inline float turnOf(double rounds) { return (float)((rounds - std::floor(rounds)) * (double)TWO_PI); }
}    // namespace nyshore
}    // namespace pm
