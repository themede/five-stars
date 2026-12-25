// =============================================================================
//  NySubway.h - the subway under Fifth Avenue, and the shuttle under 20th Street.
//
//  The line runs beneath x = -60 from z = -942 to 942: six stations, one of them
//  closed long ago, and six eight-car trains. Under the middle one a shuttle of
//  four cars leaves on a single track for Third Avenue and the foot of the
//  elevated railway. As up there, where a car is depends on the time and on
//  nothing else, so whoever asks gets the same answer.
//
//  A line is measured by two numbers: `s` along it and `a` across it. For the
//  avenue s is z and a is x + 60; for the shuttle s is x and a is z + 160.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "NyDetail.h"

namespace pm {
class RoadNet;

void buildNySubway(const NewYork& city, const RoadNet& net, NyDetail& out);
std::unique_ptr<NyMover> makeNySubway();

namespace nysub {
constexpr float kX = -60.0f;               // the middle of the avenue's line
constexpr float kShuttleZ = -160.0f;       // the middle of the street the shuttle is under
constexpr float kFloorUp = 1.1f;           // car floors and platforms, over the rails
constexpr float kHallY = -3.7f;            // the floor of every ticket hall
constexpr float kCarHalf = 7.5f, kCarWide = 1.35f, kCarPitch = 15.6f;
constexpr float kDoorAt[3] = { -4.9f, 0.0f, 4.9f };  // door centres along a car
constexpr float kDoorHalf = 0.65f;
constexpr int   kLineTrains = 6, kShuttle = 6, kTrains = 7;      // train 6 is the shuttle
constexpr int   kCars = 8, kShuttleCars = 4;
constexpr int   carsOf(int train) { return train == kShuttle ? kShuttleCars : kCars; }

enum class Layout : int { Side = 0, Island, Vault, Ghost, Single };
struct Station {
    const char* name;
    int   street;             // the street of the avenue's grid it lies under
    bool  shuttle;
    float mid, half;          // the platforms, along the line
    float rail;               // top of the rails
    float wall;               // the platform's back wall, from the middle of the line
    Layout layout;
    int   corners;            // street stairs: 1 southwest, 2 southeast, 4 northwest, 8 northeast
    float platformY() const { return rail + kFloorUp; }
    bool  stops() const { return layout != Layout::Ghost; }
};
constexpr int kStations = 8;
constexpr Station kStation[kStations] = {
    { "ORCHARD ROW",    1,  false, -880.0f, 62.0f,  -9.0f,  8.6f, Layout::Side,   1 | 4 | 8 },
    { "CATHEDRAL",      6,  false, -480.0f, 62.0f,  -9.0f,  6.7f, Layout::Island, 1 | 2 | 4 | 8 },
    { "TERMINAL",       10, false, -160.0f, 62.0f,  -9.0f, 10.1f, Layout::Side,   1 | 2 | 8 },
    { "COOPER GATE",    13, false,   95.0f, 35.0f,  -9.0f,  7.9f, Layout::Ghost,  4 },
    { "HAMILTON GREEN", 19, false,  479.0f, 62.0f, -14.0f,  8.7f, Layout::Vault,  1 | 8 },
    { "UPTOWN",         23, false,  880.0f, 62.0f,  -9.0f,  9.2f, Layout::Side,   1 | 2 | 8 },
    { "TERMINAL",       10, true,    -4.0f, 32.0f,  -9.0f,  5.4f, Layout::Single, 0 },
    { "THIRD AVENUE",   10, true,   359.0f, 32.0f,  -9.0f,  5.4f, Layout::Single, 1 | 4 } };

struct Car {
    Vec3  pos;                // on the rails under the middle of the car
    float yaw = 0.0f;         // the way its own front points; it never turns round
    float pitch = 0.0f;       // nose up on a grade, radians
    Vec3  dir;                // the way it is going, or about to go: unit
    float speed = 0.0f;       // along dir, m/s, never negative
    float door = 0.0f;        // 0 shut .. 1 open
    int   side = 0;           // the platform is on the side of -a or +a; 0 between stations
    Vec3  out;                // ... the same as a direction, zero between stations
    int   station = -1;       // where it stands, or -1
};
// Car 0 is the southern end of a train, the western one of the shuttle.
Car    car(double seconds, int train, int index);
double cycle();               // seconds after which every train is where it was

// A place in a car in the world: x to the right of its front, y over its floor, z ahead.
Vec3 inside(const Car& c, float x, float y, float z);
// A car with an open door within reach of someone on a platform; `along` is that
// door's place in the car.
bool board(double seconds, const Vec3& p, int& train, int& index, float& along);
// Where one stands on the platform beside a door. False while the doors are shut.
bool alight(double seconds, int train, int index, float along, Vec3& p);
int  nextStation(double seconds, int train);         // or the one it stands at

// The street stairs: in the avenue's pavement along the wall, going down away from
// the corner. Here in the header, so the street can ask without the railway.
constexpr float kTread = 0.28f;
constexpr int   kStreetRises = 21;
constexpr float kFlight = kTread * (float)(kStreetRises - 1);
constexpr float kLand = 1.8f;                        // the landing at its foot, under cover
constexpr float kHallHalf = 10.1f, kHallHalfShuttle = 9.1f;
struct Stair {
    int    station, side, dir;                       // side of the line; which way along s it goes down
    float  a0, a1, top;                              // the clear width; where the first step down is
    bool   shuttle;
    NyRect hole;                                     // the opening in the pavement
    Vec3   mouth, down;                              // stand here to go down that way
};
inline float hallHalf(bool shuttle) { return shuttle ? kHallHalfShuttle : kHallHalf; }
// The crossing a station's hall lies under, and its kerb, along s.
inline float crossing(const Station& t) { return t.shuttle ? 430.0f : ny::streetZ(t.street); }
inline float crossKerb(const Station& t) { return t.shuttle ? 7.2f : ny::wideStreet(t.street) ? 7.0f : 4.6f; }
inline std::vector<Stair> stairs() {
    std::vector<Stair> all;
    for (int i = 0; i < kStations; ++i)
        for (int c = 0; c < 4; ++c) {
            const Station& t = kStation[i];
            if (!(t.corners & (1 << c))) continue;
            Stair q;
            q.station = i; q.shuttle = t.shuttle;
            q.side = (c & 1) ? 1 : -1;
            q.dir = (c & 2) ? 1 : -1;
            // The shuttle's own street is the other way round: its corners are 1 south, 4 north.
            if (t.shuttle) { q.side = (c & 2) ? 1 : -1; q.dir = -1; }
            q.a0 = hallHalf(t.shuttle) + 0.32f; q.a1 = q.a0 + 1.48f;
            q.top = crossing(t) + (float)q.dir * (crossKerb(t) + 5.2f);
            const float lo = std::fmin((float)q.side * q.a0, (float)q.side * q.a1), hi = lo + 1.48f;
            const float s0 = std::fmin(q.top, q.top + (float)q.dir * kFlight), s1 = s0 + kFlight, m = 0.5f * (lo + hi);
            const float d = (float)q.dir;
            if (t.shuttle) { q.hole = { s0, kShuttleZ + lo, s1, kShuttleZ + hi }; q.mouth = Vec3(q.top - d, 0, kShuttleZ + m); q.down = Vec3(d, 0, 0); }
            else           { q.hole = { kX + lo, s0, kX + hi, s1 }; q.mouth = Vec3(kX + m, 0, q.top - d); q.down = Vec3(0, 0, d); }
            all.push_back(q);
        }
    return all;
}
// Is this spot in a stair, its railing or the two metres before its mouth?
inline bool covers(float x, float z, float r) {
    static const std::vector<Stair> all = stairs();
    for (const Stair& q : all) {
        const Vec3 m = q.mouth - q.down;
        const float x0 = std::fmin(q.hole.x0, m.x) - 0.12f - r, x1 = std::fmax(q.hole.x1, m.x) + 0.12f + r;
        const float z0 = std::fmin(q.hole.z0, m.z) - 0.12f - r, z1 = std::fmax(q.hole.z1, m.z) + 0.12f + r;
        if (x > x0 && x < x1 && z > z0 && z < z1) return true;
    }
    return false;
}
}
} // namespace pm
