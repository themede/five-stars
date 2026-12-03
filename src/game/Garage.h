// =============================================================================
//  Garage.h - a safehouse garage: the car you left is the car you get back.
//
//  Pay 'n' Spray is a visit: cash in, dents out, leave. A garage is a
//  cupboard. You drive something in, the bay keeps a snapshot (kind, paint,
//  wreck, facing), and later you take that snapshot out. Closing the window
//  used to throw the day away; a filled slot is the day keeping the car.
//
//      Bay      an oriented room. "Inside" is the centre; "seated" is every
//               corner of the footprint. A nose over the threshold is not
//               a store, it is a near miss.
//      Slots    three by default. Store fills the first empty. Take pops
//               the last car you put in. The wreck number is stored, not
//               repaired - that is the spray shop's job.
//      Leave    after a store or a take the bay is busy until the body
//               leaves, so one press is one car.
//
//  Nobody here moves a chassis or draws a door. The readout is slots and
//  a deny. CarPlay::setKind / place are the caller's job. Units: metres,
//  seconds. Same LH coords as the rest.
// =============================================================================
#pragma once
#include "../core/Math.h"
#ifdef near
#undef near
#endif
#ifdef far
#undef far
#endif

namespace pm {

enum class GaragePhase : int {
    Idle = 0,     // nobody in the bay
    Ready,        // seated / on foot and the action would work
    Busy          // just stored or taken; wait for them to leave
};

enum class GarageDeny : int {
    None = 0,
    Away,         // not in the room
    TooFast,      // still rolling
    NotSeated,    // centre in, a corner out
    Full,         // no empty slot
    Empty,        // nothing to take
    NeedCar,      // store pressed without a car
    NeedFoot      // take pressed while still in a seat
};

struct GarageBooth {
    Vec3  center = Vec3(0.0f, 1.3f, 0.0f);
    Vec3  half   = Vec3(3.2f, 1.5f, 5.2f);
    float yaw    = 0.0f;
};

struct GarageCar {
    int   kind  = 0;
    int   paint = 0;
    float wreck = 0.0f;
    float yaw   = 0.0f;
    Vec3  pos;
    float speed = 0.0f;     // m/s, absolute
    float halfL = 2.1f;
    float halfW = 0.9f;
};

struct GarageSlot {
    bool  filled = false;
    int   kind   = 0;
    int   paint  = 0;
    float wreck  = 0.0f;
    float yaw    = 0.0f;
};

struct GarageConfig {
    float maxSpeed = 1.55f;
    float inset    = 0.10f;
    float nearR    = 16.0f;
    int   slots    = 3;
};

const char* garagePhaseName(GaragePhase p);
const char* garageDenyName(GarageDeny d);

class SafeGarage {
public:
    GarageConfig cfg;

    void reset();
    void setBooth(const GarageBooth& b);
    const GarageBooth& booth() const { return m_bay; }

    void sense(float dt, const GarageCar* car, const Vec3& body, bool onFoot);

    bool store(const GarageCar& car);           // first empty slot
    bool takeLast(GarageCar& out);              // most recently stored
    bool take(int slot, GarageCar& out);

    GaragePhase phase() const { return m_phase; }
    GarageDeny  deny() const { return m_deny; }
    bool  near() const { return m_near; }
    bool  inside() const { return m_inside; }
    bool  seated() const { return m_seated; }
    bool  canStore() const;
    bool  canTake() const;
    int   filled() const;
    int   capacity() const { return m_cap; }
    int   lastSlot() const { return m_last; }
    const GarageSlot& slot(int i) const;

    bool carInside(const GarageCar& car) const;
    bool carFullyInside(const GarageCar& car) const;
    bool pointInside(const Vec3& p, float shrink = 0.0f) const;

    void boothCorners(Vec3 out[8]) const;

private:
    Vec3 toLocal(const Vec3& p) const;
    int  firstEmpty() const;

    GarageBooth m_bay;
    GaragePhase m_phase = GaragePhase::Idle;
    GarageDeny  m_deny  = GarageDeny::Away;
    GarageSlot  m_slot[4];
    int   m_cap   = 3;
    int   m_last  = -1;
    bool  m_near  = false;
    bool  m_inside = false;
    bool  m_seated = false;
    bool  m_foot   = true;
};

} // namespace pm
