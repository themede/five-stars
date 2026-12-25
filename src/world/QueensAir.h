// =============================================================================
//  QueensAir.h - Marsh Point Airfield: where its things stand, and where every one
//  of its aeroplanes is at any moment.
//
//  plane(seconds, which) is a pure function: the drawing half (QueensAirPlanes), the
//  ground crew and the test all ask it, and so can the game, for sound or a ride.
//  Five airliners share a timetable of nine minutes, a movement on the runway every
//  45 seconds; a light aeroplane touches down and goes again every four and a half
//  minutes; an airship rounds the borough.
// =============================================================================
#pragma once
#include "QueensKit.h"

namespace pm {
namespace queenspart {
enum class AirKind : int { Jet = 0, Prop, Business, Light, Airship, Count };
enum class AirPhase : int { Away = 0, Final, Rollout, TaxiIn, Parked, Pushback, TaxiOut, Hold, LineUp, TakeOff, Climb, Circuit };
struct PlaneAt {
    Vec3  pos;                      // the point on the ground between the main wheels (or under it)
    float yaw = 0, pitch = 0, roll = 0;     // nose up and right wing down are positive
    float speed = 0;                // m/s over the ground
    float gear = 1;                 // 1 down and locked, 0 put away
    float power = 0;                // of the engines, 0 stopped, .3 idling, 1 taking off
    float spin = 0;                 // how far the propellers have turned, radians
    float brake = 0;                // spoilers and reversers, 0..1
    AirPhase phase = AirPhase::Away;
    AirKind  kind = AirKind::Jet;
    bool  there = false;            // false: too far off to be drawn
};
constexpr int kLiners = 5, kPlanes = 7;     // 0..4 the timetable, 5 the light aeroplane, 6 the airship
constexpr double kAirDay = 540.0, kSlot = 45.0;
PlaneAt plane(double seconds, int which);
const char* flightName(int which);          // as the boards have it

namespace air {
// ---- the ground -------------------------------------------------------------
constexpr int   kStands = 6;
constexpr float kStandX[kStands] = { 2886, 2930, 2968, 3006, 3044, 3088 };
constexpr float kNoseZ = 1829.0f, kWallZ = 1812.0f;             // where a nose stops; the terminal's wall to the apron
constexpr float kLinkX[3] = { 2700, 2850, 3545 };               // taxiway to runway: the way off for jets, for slower ones, the way on
constexpr float kApronX0 = 2700, kApronX1 = 3330, kApronZ0 = 1813, kApronZ1 = 1881;
constexpr float kWalkX[2] = { 2908, 3066 }, kWalkZ1 = 1838.0f;  // the covered walks
constexpr float kBeltX = 3024.0f, kRoadZ = 1819.0f;             // where baggage leaves the building; the road along it
constexpr float kTermX0 = 2900, kTermX1 = 3080, kTermZ0 = 1774;
constexpr float kRadarX = 2520, kRadarZ = 1846, kRadarY = 15.6f, kSockX = 3345, kSockZ = 1879, kSockY = 6.2f;
constexpr float kTowerX = 3100, kTowerZ = 1792, kCabY = 19.0f;

// ---- aeroplanes ---------------------------------------------------------------
struct Shape {                       // metres; z is counted from the main wheels, forward positive
    float nose, tail, span, axle;    // axle: height of the fuselage's middle
    float radius, noseLeg;           // of the fuselage; where the nose wheel is
    float doorZ, doorY, holdZ;       // front passenger door (left), its sill; hold door (right)
};
const Shape& shapeOf(AirKind k);
int  standOf(int which);             // of an airliner, -1 for the others
// Seconds since it stopped at its stand, and till it is pushed away. Both positive while it is there.
struct Turn { double since, left; };
Turn turnOf(double seconds, int which);
float pushSeconds(int which);

// A way along the ground: straight pieces and corners rounded with a radius.
class Way {
public:
    Way() = default;
    Way(const std::vector<Vec3>& p, const std::vector<float>& radius);
    float len() const { return m_len; }
    Vec3  at(float s, float& yaw, float& bend) const;           // bend: radians a metre, right positive
private:
    struct Piece { Vec3 a; float yaw, len, bend; };
    std::vector<Piece> m_p;
    float m_len = 0;
};
// From rest to rest or any speeds, never over v: the distance after t seconds.
struct Run {
    float v0, v, v1, a, len;
    Run(float v0_, float v_, float v1_, float a_, float len_);
    float time() const { return t0 + t1 + t2; }
    float at(float t, float* speed = nullptr) const;
    float t0, t1, t2;
};

// ---- things more than one file draws --------------------------------------------
struct Livery { Vec3 body, belly, stripe, tail; const char* name; };
const Livery& liveryOf(int which);
void airframe(NyPart& p, AirKind k, const Livery& l, bool cowls = true);      // without wheels and propellers
void wheels(NyPart& p, AirKind k, int leg);                  // 0 the nose leg, 1 left, 2 right; from its hinge
Vec3 hinge(AirKind k, int leg);
void propeller(NyPart& p, AirKind k);
int  engines(AirKind k, Vec3 at[2]);                         // hubs of the propellers
// Something on wheels by its outline from the side (z forward, y up), rounded round its middle.
void slabbed(SimpleMeshData& m, const std::vector<Vec3>& side, float half, const Vec3& col);
void tyre(NyPart& p, const Vec3& c, float r, float half);
void tug(NyPart& p), stairsTruck(NyPart& p, float high), tractor(NyPart& p), cart(NyPart& p, uint32_t seed);
void motorCar(NyPart& p, const Vec3& paint, bool taxi);
// Capitals lying on the ground, read by somebody looking along `up`. paint: markings.
void flatText(SimpleMeshData& m, const Vec3& c, const Vec3& up, float high, float weight, const char* s, const Vec3& col);
// on any plane
void letters(SimpleMeshData& m, const Vec3& c, const Vec3& right, const Vec3& up, float high, float weight, const char* s, const Vec3& col);
// Rings along z joined up, tail to nose (nose to tail: the inside of a tube is seen). tint(z, a): a from straight up, to the right.
struct Hoop { float z, r, y; };
void spindle(SimpleMeshData& m, const Vec3& c, const std::vector<Hoop>& h, int sides, const std::function<Vec3(float, float)>& tint);
inline Vec3 marking(const Vec3& c) { return c + Vec3(200, 200, 200); }

// ---- the pieces of airfield() ----------------------------------------------------
void runway(NyDetail& out);
void marsh(NyDetail& out);
void fences(NyDetail& out);
void apron(NyDetail& out);
void terminal(NyDetail& out);
void tower(NyDetail& out);
void hangars(NyDetail& out);
void sheds(NyDetail& out);           // fire station, cargo, fuel, radar, the flying club
void parking(NyDetail& out);
} // namespace air
} // namespace queenspart
} // namespace pm
