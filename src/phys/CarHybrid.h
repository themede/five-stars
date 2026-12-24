// =============================================================================
//  CarHybrid.h - a car that drives on its chassis and crashes as a lattice.
//
//  The main decision of the physics plan (PLAN 3.5). Driving stays on the
//  rigid chassis the handling was tuned on (vehicle/Chassis.h). The lattice
//  (CarLattice.h) SLEEPS while the bodywork touches nothing: the chassis
//  carries it along, it costs nothing, and the handling does not change by a
//  hair. The moment a body node comes near something it is moving into, the
//  lattice wakes:
//
//    1. its nodes are already moving as the rigid body was (v + w x r);
//    2. every outer step the chassis works out its forces as usual but does
//       not move the car. Springs and tyres go into the wheel's two hub nodes,
//       so a hub that has torn off stops holding the car up of its own accord.
//       The air goes into the whole body. Torque left over from putting a
//       force at the hub rather than the contact patch goes in as a rigid
//       turn, so the car leans and steers as the chassis would;
//    3. after the step the rigid body is read back out of the lattice and
//       handed to the chassis: the centre of mass, the momentum, the angular
//       momentum, and the turn that best matches the lattice to its rest shape;
//    4. once nothing is touching and the lattice moves only as a whole, it
//       sleeps with its new rest shape, and the chassis drives on alone.
//
//  What bent is handed to the chassis as it happens: where each wheel's mounts
//  went (wheelbase, track, a corner sitting high), camber and toe from the
//  line through its two hub nodes, and a wheel whose mounts tore is lost. A
//  bent car drives bent because its wheels stand bent, not because a rule
//  says so.
//
//  The car's tyres are its contact with the road. While the chassis carries a
//  wheel, that wheel's lattice nodes leave the world alone (NodeNoWorld); a
//  wheel that tears off becomes a thing of its own and collides again.
// =============================================================================
#pragma once
#include <vector>
#include "CarLattice.h"
#include "CarSystem.h"
#include "CarTyres.h"
#include "World.h"
#include "../vehicle/Chassis.h"
#include "../vehicle/VehicleDef.h"

namespace pm {

// The lattice numbers of a car: its ChassisSpec, plus what that does not say.
CarDims carDims(const ChassisSpec& spec, CarKind kind);

// What the lattice says about one corner, in the chassis' body axes.
struct HybridWheel {
    Vec3  mount;                 // how far the outer hub node is from the factory, m
    float camber = 0.0f;         // as Vehicle::setWheelCamber: + leans toward +X
    float toe = 0.0f;            // as Vehicle::setWheelToe: + is steer to +X
    int   mountsTorn = 0;        // of the six from its hub nodes to the body
    bool  lost = false;
};

class CarHybrid : public PhysStepHook {
public:
    ~CarHybrid() override;
    // Builds the chassis and the lattice and joins the world: from then on the
    // world's outer steps drive the car, through beforeStep and afterStep.
    // `lattice`: the numbers to build it from when they are not the chassis' own
    // (skinnedCarDims, a lattice under a drawn body).
    void init(CarKind kind, PhysWorld& world, const CarDims* lattice = nullptr);
    // Any vehicle, from what it is made of: chassis and lattice both from the
    // def. False (and nothing joined) if either cannot be built yet.
    bool init(const VehicleDef& def, PhysWorld& world);
    void shutdown();
    // Parts, glass, mechanics: see CarSystem.h. Not owned; must outlive the car
    // or be removed. Added after init() it is attached at once.
    void addSystem(CarSystem* s);
    void removeSystem(CarSystem* s);
    // What happened, oldest first. Whoever reads it clears it.
    std::vector<CrashEvent> events;
    // On its wheels, at rest, lattice asleep. Damage stays (as Vehicle::place).
    void place(const Vec3& groundPos, float yaw);

    // The driver, read every outer step. Edge-triggered inputs (shifts, the
    // starter, a gear request) fire once and are cleared here.
    CarInput input;

    Vehicle    car;
    SoftBody   body;
    CarLattice lat;
    CarDims    dims;
    VehicleDef def;                      // what it is made of; its parts' groups are lat.groupOfPart

    bool  latticeAwake() const { return m_awake; }
    // Wake it before the next step whatever it is touching (a shot, a test).
    void  wakeNow() { m_wakeAsked = true; }
    const HybridWheel& wheel(int i) const { return m_wheel[i]; }

    // Calm: every node within calmSpeed of the rigid motion for sleepAfter, and
    // nothing touching (or the car standing still). Then it sleeps.
    float calmSpeed = 0.05f;     // m/s
    float sleepAfter = 0.25f;    // s
    bool  allowSleep = true;
    // 1/s: how fast shaking inside the lattice dies away, relative to its
    // rigid motion: 8% of critical for a 30 Hz panel, half for a 5 Hz flap.
    // At 6 a bonnet left on one stop by a 30 km/h crash kept ringing.
    float internalDamping = 30.0f;

    // What the switches cost, for the tests: the worst node's speed against
    // the rigid motion at the moment it fell asleep (the jump the chassis
    // takes over with); and how many times it has woken and slept.
    float lastSleepJump = 0.0f;
    float internal = 0.0f;       // the worst node against the rigid motion after the last awake step, m/s
    int   internalNode = -1;     // ... which node that was
    int   wakes = 0, sleeps = 0;

    void beforeStep(float stepDt) override;
    void afterStep(float stepDt) override;

private:
    void wake();
    void sleepNow(float jump);
    bool approaching(float stepDt);
    void applyForces();
    float readBack();            // returns the worst node speed against the rigid motion
    void updateWheels(float stepDt);

    static constexpr int kBody = kMaxWheels;
    void join(PhysWorld& world);         // chassis and lattice are built: the rest

    PhysWorld* m_world = nullptr;
    CarTyres m_tyres;                  // its wheels against kerbs and walls
    std::vector<CarSystem*> m_systems;
    bool  m_awake = false;
    bool  m_wakeAsked = false;
    float m_calm = 0.0f;

    std::vector<Vec3>    m_rest;       // body axes, about the centre of mass: what it sleeps as
    std::vector<Vec3>    m_factory;    // the same, as it left the factory
    std::vector<uint8_t> m_wheelOf;    // the station, or kBody for the body
    std::vector<uint8_t> m_inCar;      // 0 for the nodes of a wheel that came off
    std::vector<int>     m_core;       // body nodes: what the turn is matched on
    std::vector<int>     m_wakeNodes;  // surface nodes of the body: what wakes it
    std::vector<int>     m_mounts[kMaxWheels];  // each wheel's beams from a hub node to the body
    std::vector<int>     m_cand;
    std::vector<float>   m_wgt;        // how far each body node is trusted in the match
    Vec3  m_xc, m_rc;                  // the weighted centres the match used, now and at rest
    HybridWheel m_wheel[kMaxWheels];

    // The rigid body read out of the lattice after the last step, in the
    // lattice's own frame (origin + local): centre, velocity, spin, turn.
    Vec3  m_c, m_v, m_w;
    Quat  m_q = Quat::identity();
    float m_mass = 0.0f;
    float m_toeSign = 1.0f;            // which way Quat::rotY turns +Z
};

} // namespace pm
