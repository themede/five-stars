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
//  A panel that hangs (CarParts: its latch has gone) is in the car but not
//  part of its rigid body: it swings, and the car may sleep under it. A part
//  that came off is out of the lattice altogether, and the car weighs less.
//
//  A car at rest on something other than its wheels - on a bare corner with
//  the wheel gone, on its roof - sleeps PROPPED: held where it lies, for the
//  chassis alone would sink through whatever is under it, until the forces on
//  it change (the driver opens the throttle) or something touches it.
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
    int   mountsTorn = 0;        // of the beams from its hub nodes to the body
    bool  lost = false;          // too little of them left to carry it
    bool  gone = false;          // ... and out of the lattice, a body of its own
};

// How some of a lattice's nodes move as one thing: their centre of mass (from
// the body's origin), velocity and spin.
struct NodeMotion {
    float m = 0.0f;
    Vec3  c, v, w;
};
NodeMotion nodeMotion(const SoftBody& b, const std::vector<int>& nodes);
// Drags the nodes toward that common motion for the coming step, `rate` 1/s:
// it takes the shaking out of them and neither pushes nor turns the lot.
void dampInside(SoftBody& b, const std::vector<int>& nodes, float rate);
// A panel by itself. The lattice has one layer of nodes for a door or a
// bonnet, and a sheet of beams bends as cloth does: shut, its frame holds it
// flat; hanging or lying in the road it has to be its own ribs. This is their
// stiffness: every node drawn to where it is in the shape the panel had when
// it was taken, turned as the panel is now turned. Bent further than kRibGive
// it stays bent.
struct PanelShape {
    std::vector<Vec3> at;              // about the centre of mass, as taken
    Quat q = Quat::identity();         // how it has turned since
};
void takeShape(const SoftBody& b, const std::vector<int>& nodes, PanelShape& s);
void keepShape(SoftBody& b, const std::vector<int>& nodes, PanelShape& s);
// Turns them as one with this torque (N m) for the coming step.
void twist(SoftBody& b, const std::vector<int>& nodes, const Vec3& torque);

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
    // The same on a lattice that is already there (readPhysCar, a test's own):
    // nodes about their centre of mass, which stands where the def's does.
    // False if its wheels are not the def's.
    bool init(const VehicleDef& def, const SoftBody& nodes, const CarLattice& names, PhysWorld& world);
    void shutdown();
    // Parts, glass, mechanics: see CarSystem.h. Not owned; must outlive the car
    // or be removed. Added after init() it is attached at once.
    void addSystem(CarSystem* s);
    void removeSystem(CarSystem* s);
    // What happened, oldest first. Whoever reads it clears it.
    std::vector<CrashEvent> events;
    float scrapeOver = 20.0f;          // J: a touch of less is no Scrape
    // On its wheels, at rest, lattice asleep. Damage stays (as Vehicle::place).
    void place(const Vec3& groundPos, float yaw);
    // As it left the factory, standing where it is: lattice, wheels, chassis,
    // then every system. Unread events go.
    void repair();
    // Everything a saved game needs to put this car back as it is, systems
    // included, into a car made from the same def. load() on numbers that are
    // not this car's repairs it and returns false. The powertrain (gear, revs)
    // is not in it.
    void save(std::vector<float>& out) const;
    bool load(const float* in, int count);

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
    bool  propped() const { return m_propped; }
    PhysWorld* world() const { return m_world; }

    // ---- for the systems (CarParts) ----------------------------------------
    // Nodes in body axes about the centre of mass: as built, and as it sleeps
    // now. A panel swinging on a sleeping car is turned in rest().
    const std::vector<Vec3>& factory() const { return m_factory; }
    const SoftBody& asBuilt() const { return m_new; }
    std::vector<Vec3>& rest() { return m_rest; }
    // How the car moves without what hangs on it, after the last awake step.
    const NodeMotion& hull() const { return m_hullNow; }
    const std::vector<int>& hullNodes() const { return m_hull; }     // empty while nothing hangs
    // These nodes swing on the car (or, off, are part of it again).
    void setLoose(const std::vector<int>& nodes, bool loose);
    // These nodes have been cut out of the lattice (SoftBody::cutOut, retire):
    // the car goes on without them, awake.
    void partLeft(const std::vector<int>& nodes);
    // A push (N s, and N m s about the centre of mass) on a sleeping car's
    // rigid body: what a panel swinging on it does to it.
    void pushAsleep(const Vec3& lin, const Vec3& ang);

    // Calm: every node within calmSpeed of the rigid motion for sleepAfter (or,
    // on a car that stands, not a millimetre from its place all that time: a
    // node pinched in crushed metal between two beams that only push has a
    // speed at the end of every sub step and goes nowhere), and
    // nothing touching (or the car standing still). Then it sleeps.
    float calmSpeed = 0.05f;     // m/s
    // A car that stands goes to sleep after this long whatever still twitches
    // on it: a torn bonnet shivering on the engine must not cost a step of the
    // lattice for the rest of the game. gaveUp(): it was put to sleep so.
    float standAfter = 1.5f;     // s
    bool  gaveUp() const { return m_gaveUp; }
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
    void applyForces(const Vec3* tyreWas);
    Vec3 unheld() const;         // what the chassis alone would push the car with now, weight included
    void weigh();                // the chassis' mass and inertia from the nodes left
    void resetWheels();
    float readBack();            // returns the worst node speed against the rigid motion
    void updateWheels(float stepDt);

    static constexpr int kBody = kMaxWheels;
    void join(PhysWorld& world);         // chassis and lattice are built: the rest

    PhysWorld* m_world = nullptr;
    CarTyres m_tyres;                  // its wheels against kerbs and walls
    std::vector<CarSystem*> m_systems;
    bool  m_awake = false;
    bool  m_wakeAsked = false;
    bool  m_propped = false;
    Vec3  m_propForce;                 // unheld() as it fell asleep
    int   m_propOff = 0;               // steps running that it has been different
    // Scrapes under way, a place each (CrashEventType::Scrape).
    struct Rubbing { int node; Vec3 at, slid; float work, since; bool now; };      // `at` times the work so far
    std::vector<Rubbing> m_rubbing;
    void tellScrapes(float dt);
    int  partOf(int group, const Vec3& at) const;      // whose metal it is there, car space as built

    float m_calm = 0.0f;
    std::vector<Vec3> m_stood;   // where its nodes were when it last stirred, body axes
    float m_stoodFor = 0.0f;
    float m_fidget = 0.0f;       // s it has stood while something in it will not lie still
    bool  m_gaveUp = false;
    bool  looseLies() const;
    bool  stirred();             // has any gone a millimetre from there?

    std::vector<Vec3>    m_rest;       // body axes, about the centre of mass: what it sleeps as
    std::vector<Vec3>    m_factory;    // the same, as it left the factory
    std::vector<uint8_t> m_wheelOf;    // the station, or kBody for the body
    std::vector<uint8_t> m_inCar;      // 0 for the nodes of a wheel or a part that came off
    std::vector<uint8_t> m_loose;      // 1 for a hanging panel's
    std::vector<int>     m_hull;       // in the car and not hanging: filled only while something hangs
    bool  m_anyLoose = false;
    NodeMotion m_hullNow;
    std::vector<int>     m_core;       // body nodes: what the turn is matched on
    std::vector<int>     m_wakeNodes;  // surface nodes of the body: what wakes it
    std::vector<int>     m_mounts[kMaxWheels];  // each wheel's beams to the body, stops left out
    float m_mountHold[kMaxWheels] = {};         // N they pull with before they give, all together
    std::vector<int>     m_cand;
    std::vector<float>   m_wgt;        // how far each body node is trusted in the match
    Vec3  m_xc, m_rc;                  // the weighted centres the match used, now and at rest
    HybridWheel m_wheel[kMaxWheels];

    // The rigid body read out of the lattice after the last step, in the
    // lattice's own frame (origin + local): centre, velocity, spin, turn.
    Vec3  m_c, m_v, m_w;
    Quat  m_q = Quat::identity();
    float m_mass = 0.0f;
    SoftBody m_new;                    // the lattice as built, for repair()
    float m_newMass = 0.0f;            // ... and the chassis' numbers
    Vec3  m_newInertia;
    float m_toeSign = 1.0f;            // which way Quat::rotY turns +Z
};

} // namespace pm
