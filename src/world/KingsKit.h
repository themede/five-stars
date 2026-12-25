// =============================================================================
//  KingsKit.h - shared by Kings*.cpp only: colours, small helpers, the pieces the
//  entry in Kings.cpp calls, and the shapes that the still half and the moving half
//  of a ride must agree on.
// =============================================================================
#pragma once
#include <functional>
#include "Kings.h"
#include "NyHarbourKit.h"

namespace pm {
namespace kingspart {
using namespace nykit;

const Vec3 kIron(.055f, .065f, .060f), kWhite(.70f, .69f, .65f), kSand(.66f, .56f, .40f), kPlank(.40f, .32f, .24f),
           kPane(.055f, .068f, .085f), kGranite(.42f, .41f, .39f), kLime(.60f, .56f, .47f), kRust(.30f, .15f, .09f),
           kPitch(.115f, .115f, .12f), kTimber(.24f, .18f, .13f), kHedge(.42f, .62f, .30f), kSteel(.22f, .28f, .31f);
// Fairground paint: strong, and faded by the salt.
const Vec3 kPaint[8] = { { .62f, .10f, .08f }, { .10f, .30f, .52f }, { .70f, .52f, .10f }, { .12f, .42f, .30f },
                         { .66f, .30f, .10f }, { .68f, .64f, .54f }, { .45f, .14f, .30f }, { .16f, .46f, .52f } };
const Vec3 kWarm(1.0f, .78f, .48f);

// A direction along an axis, its right hand side, and a point from the two.
struct Side {
    Vec3 at, out, right;
    Side(const Vec3& a, const Vec3& o) : at(a), out(o), right(cross(kUp, o)) {}
    Vec3 p(float r, float up, float o) const { return at + right * r + kUp * up + out * o; }
    Vec3 half(float r, float up, float o) const {              // of an axis aligned box
        return Vec3(std::fabs(right.x) * r + std::fabs(out.x) * o, up, std::fabs(right.z) * r + std::fabs(out.z) * o);
    }
    void box(SimpleMeshData& m, float r, float up, float o, float hr, float hu, float ho, const Vec3& col) const {
        nymesh::block(m, p(r, up, o), right * hr, kUp * hu, out * ho, col);
    }
    // An upright slat seen from its two broad sides: a picket, a baluster, a fence bar.
    void slat(SimpleMeshData& m, float r, float y0, float y1, float o, float hr, const Vec3& col) const {
        for (float s : { 1.0f, -1.0f }) nymesh::facing(m, out * s, p(r - hr, y0, o), p(r + hr, y0, o), p(r + hr, y1, o), p(r - hr, y1, o), s > 0 ? col : col * .9f);
    }
    // A sheet on a wall, looking out.
    void sheet(SimpleMeshData& m, float r0, float r1, float y0, float y1, float o, const Vec3& col) const {
        nymesh::facing(m, out, p(r0, y0, o), p(r1, y0, o), p(r1, y1, o), p(r0, y1, o), col);
    }
};

inline const char* word(std::initializer_list<const char*> all, int i) { return all.begin()[i]; }
// Flat on the ground.
inline void mat(SimpleMeshData& m, float x0, float z0, float x1, float z1, float y, const Vec3& col) {
    facing(m, kUp, Vec3(x0, y, z0), Vec3(x1, y, z0), Vec3(x1, y, z1), Vec3(x0, y, z1), col);
}
// Seen from both sides: cloth, canopies.
inline void cloth(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const Vec3 n = normalizeSafe(cross(b - a, c - a), kUp);
    facing(m, n, a, b, c, d, col);
    facing(m, -n, a, b, c, d, col * .8f);
}
// A roof of two slopes over a box, its ridge along `r`; `over` is the eaves' overhang.
void gable(NyPart& p, const Vec3& c, const Vec3& r, float halfRun, float halfDeep, float rise, float over, const Vec3& tiles, NySkin wall, const Vec3& tint);
// ... of four slopes to a point or to a short ridge.
void hip(SimpleMeshData& m, const Vec3& c, float hx, float hz, float rise, float over, const Vec3& tiles);

// The pieces. Each owns its seed.
void bridge(const NewYork& city, NyDetail& out);
void memorialArch(NyDetail& out);
void waterfront(const NewYork& city, NyDetail& out);
void dock(const NewYork& city, NyDetail& out);
void porches(const NewYork& city, NyDetail& out);        // the wooden houses
void gardens(const NewYork& city, NyDetail& out);        // brownstones and flats
void shops(const NewYork& city, NyDetail& out);
void lofts(const NewYork& city, NyDetail& out);
void yards(const NewYork& city, NyDetail& out);
void streets(const NewYork& city, const RoadNet& net, NyDetail& out);
void beach(const NewYork& city, NyDetail& out);
void pier(NyDetail& out);
void fair(const NewYork& city, NyDetail& out);
void coaster(NyDetail& out);
void wheel(NyDetail& out);

// A ride: its models are added once; `pose` puts them where they are at a time.
struct Ride {
    virtual ~Ride() = default;
    virtual void models(std::vector<NyModel>& all) = 0;
    virtual void pose(std::vector<NyModel>& all, double seconds, float hour) = 0;
};
std::unique_ptr<Ride> coasterTrain();
std::unique_ptr<Ride> wheelRide();
std::unique_ptr<Ride> fairRides();               // carousel, parachutes, swings
std::unique_ptr<Ride> dockCrane();

// ---- where things stand ------------------------------------------------------
constexpr float kDockCraneX[2] = { 1952.0f, 2016.0f }, kDockCraneZ = -262.0f, kCraneGauge = 4.5f, kCraneY = 13.0f;
// The park, from west to east.
constexpr float kWheelX = 2204.0f, kWheelZ = -748.0f, kWheelR = 21.0f, kWheelY = 24.5f;
constexpr float kDropX = 2250.0f, kDropZ = -772.0f, kDropHigh = 66.0f;            // the parachute tower
constexpr float kHorseX = 2302.0f, kHorseZ = -746.0f, kHorseR = 9.5f;             // the carousel
constexpr float kSwingX = 2250.0f, kSwingZ = -706.0f;
}
} // namespace pm
