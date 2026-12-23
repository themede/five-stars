// =============================================================================
//  Coupling.h - a trailer on its tractor.
//
//  Two vehicles, each with its own axles, springs, tyres and brakes, and one
//  joint between them: the kingpin in the fifth wheel (or a ball in a drawbar's
//  eye). Nothing here knows how a rig behaves. That the trailer cuts the
//  corner, that it leans on the tractor in a bend and tips with it, that it
//  pushes the tractor round when the drive axles lock - all of it is what two
//  bodies do when one point of them has to stay together.
//
//  The joint, as a real fifth wheel is made:
//    - the pin stays in the plate: three directions held;
//    - it yaws freely about the plate's normal and pitches freely about the
//      plate's cross pin;
//    - it does not roll: the plate holds the trailer upright through a stiff
//      spring. The axis it holds is square to the cross pin and to the pin, so
//      a trailer standing across its tractor is held by nothing and tips on
//      its own, which is how jackknifed trailers end up on their side. A ball
//      hitch holds no roll at all;
//    - it stops where the trailer's front corner meets the back of the cab.
//
//  Both are stepped here, not by themselves: the forces of both, then the
//  joint's impulse on the velocities those would give, then the positions.
//
//  Lattices. When both are CarHybrid and either wakes, both must: the joint
//  then belongs to the soft step, as beams from the trailer's kingpin nodes to
//  the tractor's plate nodes that tear at the plate's strength, and this one
//  only reads the angle back. A rigid pair never tears apart: a rigid body
//  stops in one step, and its forces in a crash are not forces.
// =============================================================================
#pragma once
#include "Chassis.h"

namespace pm {

class Coupling {
public:
    ~Coupling() { release(); }
    // Puts the trailer behind the tractor, in line with it, pin in plate, and
    // lets it stand there. False if either has nowhere to couple. Both must
    // outlive this or be let go first.
    bool join(Vehicle& tractor, Vehicle& trailer);
    // The trailer is left standing on its legs, wherever it was.
    void release();
    bool joined() const { return m_a != nullptr; }

    // On its wheels at rest, the trailer turned by `angle` against the tractor.
    void place(const Vec3& groundPos, float yaw, float angle = 0.0f);
    // In place of both vehicles' own update(). The trailer hears the driver's
    // brakes through its own, slower, air line.
    void update(float dt, const CarInput& in);

    float angle() const;                       // the tractor's heading against the trailer's, rad, + to the right
    float angleLimit() const { return m_limit; }
    bool  touchingCab() const { return m_touch; }
    const Vec3& force() const { return m_force; }   // on the trailer at the pin, N, last sub step
    float roll() const { return m_roll; }      // N m the plate held it upright with
    float gap() const;                         // how far the pin is from its place, m

private:
    void  solve(float dt);
    static void stand(Vehicle& v);

    Vehicle* m_a = nullptr;
    Vehicle* m_b = nullptr;
    bool  m_plate = false;                     // a fifth wheel: holds roll
    float m_limit = 3.0f;
    bool  m_touch = false;
    Vec3  m_force;
    float m_roll = 0.0f;
};

} // namespace pm
