// =============================================================================
//  NyRelief.h - how high the ground of New York is. docs/city/RELIEF.md.
//
//  The district is laid out at y = 0 and stays so in its plans. This says how far
//  each place is lifted when the plan is handed to the game: one table of heights at
//  the crossings, level across a crossing, a rounded even climb between two.
//
//  street() is the open ground. A house stands level on its lot, at the height the
//  pavement has before its door: floor() is what is underfoot, in or out of a house,
//  and datum() is what a thing of the plan is lifted by - a wall, a sign, a bench.
//
//  Off until on(true): every other district, `-flat`, and the tests of the plan.
// =============================================================================
#pragma once
#include <vector>
#include "NewYork.h"
#include "../render/MeshBuilder.h"

namespace pm {
struct NyDetail;

class NyRelief {
public:
    // Before the roads are laid; then the houses, once the plan is finished.
    static void on(bool yes);
    static bool on() { return s_on; }
    static void settle(const NewYork& city, const NyDetail& detail);

    static float street(float x, float z) { return s_on && x > kX0 && x < kX1 && z > kZ0 && z < kZ1 ? blend(x, z) : 0.0f; }
    static float floor(float x, float z);
    static float datum(const Vec3& p);
    // Rise per metre along a level direction.
    static float grade(float x, float z, const Vec3& dir);
    // Is the ground lifted here, or within `around` metres?
    static bool  raised(float x, float z, float around = 0.0f);
    static bool  raised(const Vec3& p, float around = 0.0f) { return raised(p.x, p.z, around); }

    // A house: its walls, its level, and the lowest ground along them.
    struct Lot { NyRect at; Vec3 out; float y = 0.0f, low = 0.0f; bool door = false; };
    static const std::vector<Lot>& lots() { return s_lots; }
    // The house at a place, or the nearest within `around`; null in the open.
    static const Lot* lotAt(float x, float z, float around = 0.0f);
    // The house that takes along a thing whose foot is at p.
    static const Lot* holds(const Vec3& p);

    // Geometry made for a flat city, put on the ground. Long edges over a bend are cut.
    // open: by street(), else by datum(). went: where the indices of every triangle begin now, and the end; empty: as before.
    static void lift(SimpleMeshData& m, bool open = false, std::vector<uint32_t>* went = nullptr);
    static void raise(SimpleMeshData& m, size_t firstVertex, float by);
    // Boxes to collide with: a house's go down to its ground, long ones in the street become steps.
    static void lift(const NewYork::Solid& s, std::vector<NewYork::Solid>& out);
    static void lift(std::vector<NewYork::Solid>& all);
    static Vec3 lifted(const Vec3& p) { return Vec3(p.x, p.y + datum(p), p.z); }

    // All there is on the hills lies inside this.
    static constexpr float kX0 = 212.0f, kX1 = 618.0f, kZ0 = 320.0f, kZ1 = 880.0f;
private:
    static float blend(float x, float z);
    static bool s_on;
    static std::vector<Lot> s_lots;
};

} // namespace pm
