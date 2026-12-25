// =============================================================================
//  Bike.h - a motorcycle: two wheels in line, and somebody balancing on them.
//
//  A CONTRACT, not yet the thing: the motorcycle session writes Bike.cpp, the
//  rider session sits a person on RiderPoints, the game asks the same questions
//  it asks of a Vehicle. Change it here first, then tell the others.
//
//  Why not Chassis: every axle there is a left and a right wheel, and a body
//  lying at seventy degrees has no wheels on the road. What is shared is what
//  is the same: Tyre.h, the engine and the box (motorPowertrain), CarInput.
//
//  It is steered by leaning. `CarInput::steer` asks for a lean; the bars are
//  turned to get it, the other way first, as a rider does. Below walking pace a
//  limited torque holds it up, and at a stand a foot does. Limited: a hit
//  throws it, and from there it is a body in PhysWorld, not a Bike.
//
//  Made from a VehicleDef whose axles are `single`. Axes and units as Chassis.h.
// =============================================================================
#pragma once
#include "Chassis.h"
#include "VehicleDef.h"

namespace pm {

enum BikeWheel { BikeFront = 0, BikeRear, BikeWheels };

// Where a rider's body goes, world. Left is 0, as in SeatRig.
struct RiderPoints {
    Vec3 hip;
    Vec3 grip[2];
    Vec3 peg[2];
    Vec3 knee[2];                        // the tank's sides
    Vec3 footDown[2];                    // on the road beside it, for a stop
    Quat rot = Quat::identity();         // the machine's turn, lean and all
    Quat bars = Quat::identity();        // the handlebar's, steered
};

enum class BikeState : uint8_t {
    Riding = 0,                          // it balances
    Foot,                                // held up by a leg at a stand
    Stand,                               // on its stand, nobody on it
    Down                                 // fallen: whoever owns the wreck moves it
};

class Bike {
public:
    // False if the def is no motorcycle: two single wheels, the front one
    // steered, the rear one driven, an engine of its own.
    bool init(const VehicleDef& def);
    void place(const Vec3& groundPos, float yaw);       // on its stand
    void update(float dt, const CarInput& in);          // sub steps inside, as Vehicle's

    void mount(bool somebody);           // a rider's weight is on it, or not
    // N s at a point. More than the balance can take, and it is Down.
    void addImpulse(const Vec3& j, const Vec3& worldPoint);
    void drop();                         // let go of it
    void pickUp();                       // back on its wheels where it lies

    // ---- what the world is, as Vehicle has it ------------------------------
    void setGroundHeightFn(Vehicle::GroundHeightFn fn, void* user);
    void setBlocks(const std::vector<SolidBox>* b);
    void setGrip(float g);
    void setWheelGrip(int i, float g);
    void setWind(const Vec3& w);

    // ---- where it is -------------------------------------------------------
    BikeState state() const;
    const Vec3& position() const;        // centre of mass, without the rider
    const Quat& rotation() const;        // lean and pitch in it
    const Vec3& velocity() const;
    const Vec3& angularVel() const;
    float speed() const;                 // signed, along the facing, m/s
    float lean() const;                  // radians, + to the right
    float barAngle() const;              // radians, + to the right
    const WheelState& wheel(int i) const;        // BikeWheel
    RiderPoints rider() const;

    // What it ran into in the last update(), and how it fell, for the rider's
    // own fall: the velocity at the seat when the balance went.
    const std::vector<BodyImpact>& impacts() const;
    bool consumeThrown(Vec3& seatVel);

    Powertrain&       pt();
    const Powertrain& pt() const;
    const VehicleDef& def() const;
};

} // namespace pm
