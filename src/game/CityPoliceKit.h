// =============================================================================
//  CityPoliceKit.h - what they wear, hold, ride and fly, as models. Knows no renderer.
//
//  Dress is measured on the residents' meshes (tests/city_police_view.cpp measure): each
//  piece is made round its bone in the body as it was bound, a finger's breadth outside
//  the skin. Hand things have their origin where the fist closes, y up, z where they point.
// =============================================================================
#pragma once
#include <vector>
#include "CityPoliceFigure.h"
#include "../world/NyDetail.h"

namespace pm {

class PoliceThings : public NyMover {                                       // models[PoliceThing]
public:
    PoliceThings();
    void clear() { for (NyModel& m : models) m.at.clear(); }
    void add(PoliceThing t, const Mat4& at) { if (t < PoliceThing::Count) models[(size_t)t].at.push_back(at); }
    void update(double, float, const Vec3&) override {}
};
class PoliceStable : public NyMover {                                       // three coats, each a trunk, a head and four legs in two halves
public:
    PoliceStable();
    void clear() { for (NyModel& m : models) m.at.clear(); }
    void add(const PoliceMount& m, double seconds);
    void update(double, float, const Vec3&) override {}
    static constexpr int kPieces = 6, kCoats = 3;
};
class PoliceHangar : public NyMover {                                       // body, rotor, tail rotor, lamps, the light's glass
public:
    PoliceHangar();
    void show(const PoliceCopter* c, double seconds);
    void update(double, float, const Vec3&) override {}
};

namespace policekit {
struct Hoop { Vec3 c; float x, z; float roll = 0.0f; };                     // an oval about y, `roll` leans it forward
// A skin over ovals from the first to the last, seen from outside; `ends`: closed.
void skin(SimpleMeshData& m, const std::vector<Hoop>& s, const Vec3& col, int sides, bool ends = true, float from = 0.0f, float to = TWO_PI);
void wear(std::vector<NyModel>& all);                                       // CityPoliceWear.cpp
void hands(std::vector<NyModel>& all);                                      // CityPoliceHands.cpp
}

} // namespace pm
