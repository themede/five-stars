// =============================================================================
//  SeatUse.h - the player goes to a seat that is not behind their own wheel: a
//  bench or a cafe chair (Rest), the seat beside a cab driver (CabRide).
//
//  Both are the same bargain CarPlay makes for its door: the character walks
//  there on its own feet, then the seat owns the pose until the body is back on
//  the ground. main.cpp talks to whichever of them is on.
// =============================================================================
#pragma once
#include <vector>
#include "DoorWalk.h"
#include "../world/Ground.h"
#include "../anim/SitDown.h"
#include "Character.h"
#include "../world/City.h"

namespace pm {

class SeatUse {
public:
    virtual ~SeatUse() = default;
    bool walking() const { return m_walk.on(); }
    virtual bool holds() const = 0;             // the pose is this seat's
    bool on() const { return walking() || holds(); }
    // Where to walk now; starts the move from `pose` on arrival.
    Vec3 approach(float dt, const CharacterState& who, const Pose& pose, int& gait);
    virtual void leave() = 0;                   // the key again: off the seat, or not after all
    virtual bool walkOff() = 0;                 // on its feet: free at once
    virtual void reset() { m_walk.stop(); m_handOver = 0.0f; m_finished = false; }
    virtual Vec3 feet() const = 0;
    virtual float yaw() const = 0;
    const Pose& pose() const { return m_pose; }
    bool consumeFinished() { const bool f = m_finished; m_finished = false; return f; }
    void handOver(float dt, Pose& pose);        // lets go over the first steps after it

protected:
    virtual void arrived(const CharacterState& who, const Pose& pose) = 0;
    void done() { m_finished = true; m_handOver = 0.26f; }
    HumanRig* m_rig = nullptr;
    DoorWalk  m_walk;
    Pose      m_pose;
    bool      m_finished = false;
    float     m_handOver = 0.0f;
};

// The nearest place to sit within reach among the city's benches and tables.
bool nearestSeat(const std::vector<CityFixture>& all, const Vec3& from, float reach, SeatPlace& out,
                 Vec3& boxCentre, Vec3& boxHalf);

class Rest : public SeatUse {
public:
    void init(HumanRig* rig);
    bool begin(const std::vector<CityFixture>& all, const Vec3& feet, const NearSolids& around);
    void update(float dt);
    bool holds() const override { return m_sit.active(); }
    bool seated() const { return m_sit.seated(); }
    void leave() override;
    bool walkOff() override;
    void reset() override { SeatUse::reset(); m_sit.reset(); }
    Vec3 feet() const override { return m_sit.feet(); }
    float yaw() const override { return m_sit.yaw(); }

private:
    void arrived(const CharacterState& who, const Pose& pose) override;
    SitDown   m_sit;
    SeatPlace m_place;
};

class CabRide : public SeatUse {
public:
    void init(HumanRig* rig, CarKind kind, const Ground* ground);
    // `at` is the chassis origin of the cab, which stands.
    void place(const Vec3& at, float yaw) { m_at = at; m_yawCar = yaw; }
    bool begin(const Vec3& feet, const NearSolids& around);
    void sitIn() { if (!on() && m_rig) m_in = true; }       // the door has no room to open
    void update(float dt);
    bool holds() const override { return m_entry.active() || m_in; }
    bool seated() const { return m_in && !m_entry.active(); }
    void leave() override;
    bool walkOff() override;
    void reset() override { SeatUse::reset(); m_entry.reset(); m_in = false; }
    float door() const { return m_entry.doorAngle(); }
    Vec3 feet() const override;
    float yaw() const override { return m_in ? m_yawCar : m_entry.yaw(); }

private:
    void arrived(const CharacterState& who, const Pose& pose) override;
    Doorway doorway() const;
    VehicleEntry m_entry;
    SeatedPose   m_seat;
    Pose         m_seatPose;
    ChassisSpec  m_spec;
    CarKind      m_kind = CarKind::Hatchback;
    const Ground* m_ground = nullptr;
    Vec3  m_at, m_last, m_vel, m_accel;
    float m_yawCar = 0.0f, m_room = 2.0f;
    bool  m_in = false, m_moved = false;
};

} // namespace pm
