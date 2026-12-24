// =============================================================================
//  CarTyres.h - a hybrid car's wheels as round things.
//
//  The chassis knows a wheel as a point with a spring under it, standing on
//  the height it is told. That is right on a road and wrong at a kerb (the
//  point is on the pavement or it is not) and at a wall (it is not told about
//  walls at all, and the wheel went into the wall while the nose folded). This
//  gives it the rest, from the physics' side:
//
//    what it can roll over    a wheel comes up on a kerb from the moment its
//                             tread meets the edge, not when its middle gets
//                             there: the chassis is told the height a wheel of
//                             that radius rests at. The edge pushes back as
//                             well as up; the back part, which the chassis'
//                             idea of a slope is too smooth for, goes in here;
//    what it cannot           is met by the wheel as a cylinder in the lattice
//                             (SoftTyre): walls, posts, other cars.
//
//  With nothing standing near a wheel the chassis gets StaticWorld::groundAt
//  to the bit, so the handling on a road is what it was.
// =============================================================================
#pragma once
#include <vector>
#include "CarLattice.h"
#include "Static.h"
#include "../vehicle/Chassis.h"

namespace pm {

class CarTyres {
public:
    // Chassis and lattice are built: gives the lattice its tyres and the
    // chassis its ground.
    void fit(Vehicle& car, SoftBody& body, const CarLattice& lat, const StaticWorld& world);
    // The car has been put down: where its wheels stand in the lattice now.
    void placed(const Vehicle& car, const SoftBody& body);
    // Before the chassis' step: what stands near each wheel.
    void look(const Vehicle& car, float dt);
    // After it: the lattice's tyres to where the springs hold the wheels, and
    // the push of what they are climbing - into the hubs if the lattice is
    // awake, or the chassis. True if a sleeping lattice should feel it.
    bool step(Vehicle& car, SoftBody& body, bool awake, float dt);

    // How high the bottom of a wheel of radius r stands at (x, z), rolling
    // along f (level, unit), its bottom now at `bottom`: `ground`, or up on
    // what it can climb. `back`: the push's horizontal part along f for one
    // newton up (- against the way it rolls).
    float rise(float x, float z, const Vec3& f, float r, float halfWidth, float bottom, float ground,
               const std::vector<int>& near, float* back = nullptr) const;

private:
    static float heightFn(void* user, float x, float z);

    const StaticWorld* m_world = nullptr;
    const Vehicle* m_car = nullptr;
    int  m_n = 0;
    bool m_any = false;                          // something stands near some wheel
    int  m_tyre[kMaxWheels] = {};                // which SoftTyre, -1 none
    Vec3 m_at[kMaxWheels];                       // its middle from the outer hub node, body axes, as it stood
    float m_stood[kMaxWheels] = {};              // the spring's compression then
    std::vector<int> m_near[kMaxWheels];
};

} // namespace pm
