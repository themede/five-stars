// =============================================================================
//  DoorWalk.h - to the door of a car on one's own feet, and whether it opens.
//
//  The climb (anim/VehicleEntry.h) starts at the handle. Getting there is
//  walking: this only says where to go next, round the car if it is in the way,
//  and the character walks as it always does. The same goes for a chair.
//
//  It also looks at what stands around: a door against a wall opens as far as
//  the wall lets it, and a door that does not open enough is not a way in.
// =============================================================================
#pragma once
#include <vector>
#include "../anim/VehicleEntry.h"
#include "../damage/Debris.h"
#include "../vehicle/Chassis.h"

namespace pm {

struct NearSolids {
    const std::vector<SolidBox>* blocks = nullptr;
    const std::vector<MovingHull>* cars = nullptr;
    // Room for somebody standing here, their feet at p.
    bool free(const Vec3& p, float radius) const;
    // Radians the door turns before it meets something, up to d.openAngle.
    float doorRoom(const Doorway& d) const;
};

class DoorWalk {
public:
    // Round a box (the car; none if `half` is zero) to `goal`. False: no way.
    bool plan(const Vec3& from, const Vec3& goal, const Vec3& centre, float yaw, const Vec3& half, const NearSolids& around);
    void stop() { m_on = false; }
    bool on() const { return m_on; }
    // The way to go now; gait 1 while there is a run in it.
    Vec3 steer(float dt, const Vec3& at, int& gait);
    bool there() const { return m_there; }
    bool lost() const { return m_lost; }        // something is in the way after all

private:
    std::vector<Vec3> m_path;
    size_t m_next = 0;
    bool   m_on = false, m_there = false, m_lost = false;
    float  m_best = 0.0f, m_since = 0.0f, m_time = 0.0f;
};

} // namespace pm
