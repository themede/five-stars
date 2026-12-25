// =============================================================================
//  NyPlayWays.h - where the things one can ride are at a given moment.
//
//  The ferry, the carousel, the swings and the hired boats on the pond are drawn
//  by NyHarbourMove.cpp and NyParkMove.cpp out of functions they keep to
//  themselves. A passenger needs the same numbers, so they are written down here
//  again, and tests/city_rides.cpp holds the two against each other at hundreds
//  of moments: whoever changes a timetable there is told here.
//
//  The excursion boat and the helicopter are drawn from this file.
// =============================================================================
#pragma once
#include <vector>
#include "NyDetail.h"

namespace pm {
namespace nyplay {

// Something afloat or in the air: +z of its own space is ahead.
struct Craft {
    Vec3  pos;
    float yaw = 0.0f, speed = 0.0f;
    Mat4  at;                                  // with its heave, nod and lean
};

// ---- the ferry: two of them, one from each bank at the same moment -----------------
Craft ferry(double t, int which);
struct Landing { bool in = false, home = false; float left = 0.0f; };   // in a slip; the district's; seconds to sailing or arriving
Landing ferryLanding(double t, int which);

// ---- the excursion boat: Pier 19, Kings Bridge, Stevens Dock and back --------------
constexpr double kTourCycle = 900.0;
Craft tour(double t);
Landing tourLanding(double t);                 // `home` is the only place it stops

// ---- the helicopter ----------------------------------------------------------------
constexpr double kCopterCycle = 420.0;
Craft copter(double t);
Landing copterLanding(double t);
const char* copterView(double t);              // what is below: for the pilot to say

// ---- the carousel ------------------------------------------------------------------
constexpr double kCarouselCycle = 140.0, kCarouselRide = 100.0;
constexpr int kMounts = 14 + 10 + 6;           // rings from the outside; two of the middle ring are chariots
struct Mount { Vec3 seat; float yaw = 0.0f; bool chariot = false; };
float carouselAngle(double t);
bool  carouselStill(double t);
Mount mount(double t, int i);

// ---- the swings ----------------------------------------------------------------------
constexpr int kSwings = 4;
float swingAngle(double t, int i);
Vec3  swingSeat(double t, int i);              // they look along +z

// ---- on the pond ----------------------------------------------------------------------
Craft rower(double t, int i);                  // the two hired boats that are out
// The kerb, a stone to a corner, as NyPark lays it for this district.
std::vector<Vec3> pondShore(const NewYork& city);

// A smooth way through places, told by the metre.
class Way {
public:
    explicit Way(std::vector<Vec3> through);
    float length() const { return m_len.back(); }
    Vec3  at(float s) const;
    Vec3  dir(float s) const;
    float find(float from, bool (*past)(const Vec3&)) const;      // the first place that is
private:
    Vec3  point(float u) const;
    float param(float s) const;
    std::vector<Vec3>  m_p;
    std::vector<float> m_len;
    static constexpr int kFine = 24;
};
const Way& tourWay();
const Way& copterWay();
}
} // namespace pm
