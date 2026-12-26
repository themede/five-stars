// =============================================================================
//  Chassis.h - the car itself: suspension, tyres, steering, brakes, aero and
//              the rigid body they all push on.
//
//  Drivetrain.h stops at the driven axle. This is everything around it: one to
//  six axles on springs, a Pacejka shaped tyre at each contact patch, and a six
//  degree of freedom body that every force is applied to AT THE POINT WHERE IT
//  REALLY ACTS. Weight transfer, body roll, understeer on turn in, wheelspin
//  out of a corner, a handbrake slide and a hull that floats then floods are
//  not special cases anywhere in here - they all fall out of that one decision.
//
//  The car knows nothing about rendering, the player or the world beyond a
//  ground height and a list of solid boxes. `Vehicle::update` is the whole API.
//
//  ABS / TCS / ESC sit on top of that, they do not replace it: they dump the
//  pedal that locked or lit a wheel, and they put a brake on one corner when
//  the yaw disagrees with the steer. A rally car and a muscle car leave them
//  off, because locking the rear and spinning a tyre ARE the handling.
//
//  Units are SI: metres, kilograms, newtons, radians, seconds. Coordinates are
//  the engine convention - left handed, +X right, +Y up, +Z forward.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "Fleet.h"
#include "Tyre.h"

namespace pm {

struct VehicleDef;

// A car's four. Anything may have more: Vehicle::wheelCount() of them, station
// 2a the left end of axle a and 2a + 1 the right.
enum WheelId { WheelFL = 0, WheelFR, WheelRL, WheelRR, WheelCount };
inline bool wheelIsFront(int i) { return i < WheelRL; }
inline bool wheelIsLeft(int i)  { return (i & 1) == 0; }

// Axis aligned solid the car can hit or climb onto. Same shape as the crowd
// `Obstacle`, kept separate so the vehicle module does not depend on the game.
struct SolidBox {
    Vec3 center, half;
};

// ------------------------------------------------------------ suspension ----
// The spring rate is never typed in directly: it is derived from a ride
// frequency and the mass actually sitting on that corner, which is how a real
// setup sheet reads and what keeps the car sane when the mass changes.
struct SuspensionSpec {
    float restLength    = 0.34f;  // spring length at full droop, m
    float travel        = 0.22f;  // usable compression before the bump stop
    float rideFreqFront = 1.35f;  // Hz
    float rideFreqRear  = 1.50f;  // stiffer rear: the car settles nose first
    float bumpZeta      = 0.32f;  // damping, fraction of critical, compressing
    float reboundZeta   = 0.60f;  // ... extending. Rebound is always stiffer.
    float antiRollFront = 0.45f;  // roll bar rate, as a fraction of the corner rate
    float antiRollRear  = 0.28f;
    float bumpStopRate  = 14.0f;  // multiplier on the rate past `travel`
};

// ------------------------------------------------------------------ axle ----
// One axle as the chassis runs it. A car's two are filled from its ChassisSpec,
// anybody else's from its VehicleDef, and from there on nothing asks which.
struct ChassisAxle {
    float z = 0.0f;            // from the centre of mass, + forward
    float track = 1.55f;
    TyreSpec tyre;             // what one station rolls on: a dual pair is one tyre here
    bool  dual = false;
    bool  driven = false;
    float steer = 0.0f;        // share of the front wheels' angle, - the other way
    float steerArm = 2.6f;     // m to the line the vehicle turns about
    float brake = 0.0f;        // share of the whole brake torque
    float hand = 0.0f;         // ... and of the parking brake's
    // Axles of one number hang on one balancer (or one air line) and share what
    // stands on them, whatever the road does under each.
    int   bogie = 0;
    float even = 0.0f;         // how well: 0 each on its own spring, 1 perfectly

    float restLength = 0.34f;  // spring length at full droop, m
    float travel = 0.22f;      // compression where the bump stop starts
    float droop = 0.0f;        // how far below that the balancer lets a wheel follow a hole
    float springK = 0.0f, dampBump = 0.0f, dampReb = 0.0f, arb = 0.0f;   // a station: N/m, N s/m
    float anchorY = 0.0f;      // top mount, from the centre of mass
    float load = 0.0f;         // N a station stands with
    float stand = 0.0f;        // ... and how far that squashes its spring, m
    float nominal = 3300.0f;   // N a station: what mu is quoted at
    float mass = 337.5f;       // kg a station's tyre may be asked to stop sideways
};

// --------------------------------------------------------------- chassis ----
struct ChassisSpec {
    float mass        = 1350.0f;
    float wheelbase   = 2.62f;
    float trackFront  = 1.55f;
    float trackRear   = 1.53f;
    float frontWeight = 0.60f;   // static load fraction on the front axle
    float cgHeight    = 0.52f;   // centre of mass above the ground at rest
    float cabForward  = 0.f;     // move the entire driving position and entrance together

    float bodyLength  = 4.32f;   // the collision box, and what the roll and
    float bodyWidth   = 1.80f;   // pitch inertias are computed from
    float bodyHeight  = 1.42f;
    float groundClearance = 0.17f;  // the collision box starts here, not at the
                                    // ground: below it the wheels do the work
    float rollInertiaScale = 0.70f;  // mass sits low, not spread like a box

    float steerMax     = 35.0f * DEG2RAD;  // inner wheel, at a standstill
    float steerSpeed   = 3.4f;             // rad/s at the wheel, steering out
    float steerReturn  = 6.0f;             // ... and coming back to centre
    float ackermann    = 0.70f;            // 0 = parallel, 1 = geometric
    float steerFalloff = 0.42f;            // share of steerMax left at speed
    float steerFalloffSpeed = 33.0f;       // m/s where the falloff is reached

    float brakeTorque  = 6000.0f; // total over both axles, Nm. Big enough to
                                  // lock a wheel: ABS is what stops that being
                                  // the end of the story, not a cap in here.
    float brakeBias    = 0.62f;   // share to the front
    float handbrake    = 2400.0f; // rear axle only. Never ABS'd: locking the
                                  // rear on purpose is the whole of a slide.

    // Driver aids. They sit on top of the tyre model, they do not replace it:
    // a locked wheel is still a locked wheel, these just dump the pedal that
    // got it there. Off on a rally car and a muscle car, on everything else.
    bool  abs = true;             // dump brake pressure on a locking wheel
    bool  tcs = true;             // cut drive on a spinning one
    bool  esc = true;             // yaw error -> a brake on one corner
    float absSlip = 0.18f;        // |slip ratio| that trips ABS
    float absFine = 0.0f;         // how finely it holds the wheel there: 0 the factory's, 1 a racing one
    float tcsSlip = 0.20f;        // slip ratio that trips TCS
    float escYaw   = 0.18f;       // rad/s of yaw error before ESC bites
    float escBrake = 0.40f;       // extra brake, as a fraction of brakeTorque
    // How far the rear axle may travel sideways, rad, before ESC takes the drive
    // away and brakes the outside front. A yaw rate alone does not know a car
    // that goes slowly round while it slides ever more sideways.
    float escSlip  = 0.20f;
    // ... and how much further while the driver holds the slide on opposite lock.
    float escFree  = 0.45f;
    // How far the tail hangs out before the player's counter-steer aid takes lock
    // off (game/DriveInput.h), rad: the car's temper. Physics does not look at it.
    float tailFree = 0.13f;

    // Hands off the rim (CarInput::hands), the front tyres turn it: rad/s at the
    // road wheels when they pull with all they have.
    float selfAlign = 1.25f;

    float dragArea       = 0.68f; // Cd * A, m^2
    float downforceFront = 0.05f; // Cl * A at the front axle
    float downforceRear  = 0.09f;

    // Sealed hull volume, m^3. 0 = derived so a dry car floats at about
    // 45% immersion in seawater. Flooding (sills under for `floodTime`)
    // replaces that air with water and the same hull becomes a rock.
    float displacement = 0.0f;
    float floodTime    = 28.0f;

    SuspensionSpec sus;
    TyreSpec       tyre;
    CarKind kind = CarKind::Hatchback;  // body-specific fixtures and damage volumes

    // Floor of the cabin relative to the underside of the vehicle. Raising
    // the seats to the window line must not raise the collision box.
    float cabinClearance() const {
        if(kind==CarKind::Regent || kind==CarKind::Summit) return groundClearance+.132f;
        if(kind==CarKind::Vector) return groundClearance+.114f;
        return groundClearance + (kind==CarKind::Hatchback?.134f:kind==CarKind::SUV?.168f:0.f);
    }
};

ChassisSpec carChassis(CarKind k);

// A full car: what the engine bay does and what the corners do.
struct CarSetup {
    PowertrainSpec pt;
    ChassisSpec    ch;
};
CarSetup carSetup(CarKind k);

// ---------------------------------------------------------------- input -----
struct CarInput {
    float steer     = 0.0f;   // -1 left .. +1 right
    // How firmly the rim is held: 1 it goes where `steer` says, 0 the road has it.
    float hands     = 1.0f;
    // `steer` is a share of the whole lock at any speed: the driver has thought
    // of the speed. Off: the lock shrinks with it (ChassisSpec::steerFalloff).
    bool  wholeLock = false;
    float throttle  = 0.0f;
    float brake     = 0.0f;
    float handbrake = 0.0f;
    bool  shiftUp   = false;  // edge triggered by the caller
    bool  shiftDown = false;
    int   gearRequest = kGearKeep;
    float clutch    = 0.0f;   // manual only
    bool  autoClutch= true;
    float engineBrake = 0.0f; // 0..1 the lever; the brake pedal works it too
    bool  ignition  = true;
    bool  starter   = false;
};

// ---------------------------------------------------------------- wheel -----
struct WheelState {
    Vec3  pos;                         // world centre of the wheel
    Quat  rot = Quat::identity();      // body * steer * spin, ready to render
    Vec3  contactPoint;
    Vec3  contactNormal = Vec3(0, 1, 0);
    float steer  = 0.0f;               // this wheel angle, radians
    float spin   = 0.0f;               // rolling angle, for the rim
    float omega  = 0.0f;               // rad/s
    float compression = 0.0f;          // metres into the travel
    float load   = 0.0f;               // N through the contact patch
    float slipRatio = 0.0f;
    float slipAngle = 0.0f;            // radians, filtered by relaxation
    float fx = 0.0f, fy = 0.0f;        // N in the contact plane
    float skid = 0.0f;                 // 0..1 past the grip limit: smoke, marks, noise
    bool  contact = false;
    float afloat = 0.0f;               // 0 the tread is on the road .. 1 aquaplaning
    float waterDrag = 0.0f;            // N the water in its way takes

    // 1 = up, 0 = running on the rim. A flat tyre is not a special case in the
    // model: it is a smaller, softer, draggier tyre, and everything that makes
    // a puncture feel like one - the pull to that side, the lost braking, the
    // corner sitting lower - falls out of those three numbers.
    float inflation = 1.0f;

    // How far the corner has been knocked out of true, and whether the hub let
    // go altogether. Camber is not a look: a leaning tyre pushes sideways
    // toward the lean (camber thrust), so a bent corner drags the car off line
    // even on perfect rubber - and a car running on a bare hub has almost no
    // grip and enormous drag at that corner, which is exactly how it behaves.
    float camber = 0.0f;
    bool  lost   = false;
    // A corner knocked round on its mounts: steer the driver did not ask for,
    // radians, the same sign as `steer`. The car pulls the way it points.
    float toe    = 0.0f;
};

// What a crash has left of the ways to stop, drive and steer it, from whoever
// keeps track (phys/CarMech, vehicle/AirBrakes). As built, none of it changes
// anything.
struct ChassisFaults {
    // How much of the full pressure can still reach each wheel's brake: 1 all,
    // 0 a torn hose.
    float brakeLine[kMaxWheels] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    // Its half shaft (or all that is before it) is broken: the stub spins for
    // nothing, and an open differential gives the other wheel no more than that.
    bool  shaft[kMaxWheels] = {};
    // Its tie rod is off: the wheel trails wherever the road takes it.
    bool  tieRod[kMaxWheels] = {};
    // The parking brake put on by itself, 0..1: springs with no air against them.
    float parking = 0.0f;
};

// Every force the chassis worked out in its last update(), for an owner who
// moves the body itself (phys/CarHybrid: a crumpling lattice). Gravity is not
// in it - whoever moves the body has their own.
struct ChassisForces {
    Vec3 at[kMaxWheels];               // contact patch, world
    Vec3 spring[kMaxWheels];           // spring, damper, bump stop and bar there, N
    Vec3 tyre[kMaxWheels];             // the tyre there, N
    Vec3 body;                         // air, downforce, water, a trailer's legs, a parked car held, N
    Vec3 bodyTorque;                   // ... and their torque about the centre of mass
};

// ------------------------------------------------------------- barriers -----
// Something in the block list that can be destroyed instead of bounced off.
// The chassis asks BEFORE it resolves the contact, because a fence that gives
// way must not also push the car back: by the time the game could react to an
// impact report, twenty physics sub steps of bouncing have already happened.
class IBarrier {
public:
    virtual ~IBarrier() = default;
    // `energy` is what the contact is worth in joules and `mass` the effective
    // mass behind it. Return the energy the barrier ATE on its way down, or a
    // negative number if it survived and has to be bounced off as usual.
    //
    // That one number is the difference between a picket fence and a crash
    // barrier: both end up destroyed, but the car comes out of them at very
    // different speeds, and neither case needs a rule of its own.
    virtual float barrierHit(int block, const Vec3& point, const Vec3& normal,
                             const Vec3& dir, float energy, float mass) = 0;
};

// What the body hit, in world space, for whoever wants to dent it. Collected
// during the step and cleared at the top of the next update().
struct BodyImpact {
    Vec3  point;
    Vec3  normal;                      // out of the thing that was hit
    Vec3  dir;                         // the way the energy travelled
    float energy = 0.0f;               // J actually taken out of the car
    float speed  = 0.0f;               // closing speed at the contact, m/s
    // How WIDE the contact was, in metres - taken from the face of the thing
    // that was hit, not from how hard it was hit. A bollard and a wall can
    // arrive with identical energy and leave completely different damage, and
    // this is the only number that knows the difference.
    float radius = 0.35f;
    int   block  = -1;                 // which solid, -1 = the ground
};

// A place the bodywork is touching right now, whether or not it was a crash.
// Impacts are the hits; these are the points. A car leaning on a wall, sliding
// down a barrier or being shunted by traffic all show up here, and F3 draws
// them. Cleared at the top of the next update(), same lifetime as impacts().
enum class BodyContactKind : uint8_t { Rest, Scrape, Impact };

struct BodyContact {
    Vec3  point;
    Vec3  normal;                      // out of the thing that is touched
    Vec3  dir;                         // the way the energy is travelling
    float penetration = 0.0f;          // metres into the other body
    float vn = 0.0f;                   // closing speed, m/s (negative = into it)
    float vt = 0.0f;                   // sliding speed along the face, m/s
    float energy = 0.0f;               // J taken this step, 0 on a quiet rest
    float load = 0.0f;                 // N the contact just applied, if any
    float radius = 0.35f;
    int   block  = -1;
    BodyContactKind kind = BodyContactKind::Rest;
};

// ---------------------------------------------------------------------------
class Vehicle {
public:
    void init(CarKind k);
    void init(const PowertrainSpec& pt, const ChassisSpec& ch, bool running = true);
    // Other parts in the same car, where it stands and as it runs: gear, revs, heat,
    // damage and speed stay. For the same kind of car only.
    void retune(const CarSetup& s);
    // Any vehicle, from what it is made of (VehicleDef.h): one to six axles,
    // each with its own tyres, springs, brakes and drive. False if this chassis
    // cannot carry it. The def of one of the game's own cars gives that car, to
    // the last digit.
    bool init(const VehicleDef& def);
    // How many of the wheel arrays are in use.
    int  wheelCount() const { return m_wheelsN; }
    int  axleCount() const { return m_wheelsN / 2; }
    const ChassisAxle& axle(int a) const { return m_axle[a]; }
    const ChassisAxle& axleOf(int wheel) const { return m_axle[wheel / 2]; }
    bool powered() const { return m_powered; }
    // Null for a car made from a ChassisSpec.
    const VehicleDef* def() const { return m_def.get(); }
    // The brakes' air, 0..1 of what the pedal can ask for. The pedal itself
    // where they are hydraulic.
    float brakePressure() const { return m_brake; }

    // Drops the car on the ground with the springs already at static load, so
    // it does not bounce on spawn.
    void place(const Vec3& groundPos, float yaw);

    void setGroundHeight(float y) { m_groundY = y; }
    // Per-sample height, so a beach slope is four different contact heights
    // rather than one plane the springs cannot express. The contact normal
    // is differenced from the same samples: without it the car pitches and
    // then sits there, because every spring still pushes straight up.
    // Boxes still win when they sit above it - a kerb is a kerb.
    using GroundHeightFn = float (*)(void* user, float x, float z);
    void setGroundHeightFn(GroundHeightFn fn, void* user) { m_heightFn = fn; m_heightUser = user; }
    // A crate lid the wheels may rest on, with the same ceiling the
    // boxes use: a dumpster you are under is not the ground, a pallet
    // you have already climbed is.
    void setLidQuery(GroundHeightFn fn, void* user) { m_lidFn = fn; m_lidUser = user; }
    void setBlocks(const std::vector<SolidBox>* b) { m_blocks = b; }
    void setGrip(float g) { m_grip = clampf(g, 0.05f, 1.2f); }   // Weather::traction()
    // What THIS corner is standing on. Weather grip is global ice; this is
    // sand under one wheel and tarmac under the other. 1 = the spec sheet.
    void setWheelGrip(int i, float g) { m_wheelGrip[i] = clampf(g, 0.05f, 1.4f); }
    void setWheelRoll(int i, float r) { m_wheelRoll[i] = clampf(r, 0.4f, 16.0f); }
    // Metres this corner sits below the height field. Sand, mud: the
    // same GroundFeel::sink the feet already read. A crate still wins
    // when it is the higher surface - you do not sink into a box.
    void setWheelSink(int i, float s) { m_wheelSink[i] = clampf(s, 0.0f, 0.20f); }
    // Millimetres of street water this corner is going through (world/StreetWater.h).
    // Its film is Weather::traction()'s; this is what stands. 0 = no part of it runs.
    void setWheelWater(int i, float mm) { m_wheelWater[i] = clampf(mm, 0.0f, 120.0f); }
    float wheelWater(int i) const { return m_wheelWater[i]; }
    // The speed at which that corner floats on `mm` of water, m/s.
    float aquaplaneSpeed(int i, float mm) const;
    float wheelGrip(int i) const { return m_wheelGrip[i]; }
    float wheelSink(int i) const { return m_wheelSink[i]; }
    void setWind(const Vec3& w) { m_wind = w; }
    void setBarriers(IBarrier* b) { m_barriers = b; }

    // A plane of water the hull is sitting in. The chassis does not know
    // what a wave is: it is given a surface height, a density and a current,
    // and Archimedes plus quadratic drag do the rest. Dry is a surface
    // below any keel the car can reach.
    void setWater(float surfaceY, float density = 1025.0f, const Vec3& current = Vec3());
    void clearWater() { setWater(-1.0e9f); }
    float waterFraction() const { return m_waterFrac; }   // 0 dry .. 1 under
    float flood() const { return m_flood; }               // 0 sealed .. 1 full
    void  setFlood(float f) { m_flood = saturate(f); }    // a cabin already open
    bool  intakeWet() const { return m_intakeWet; }
    Vec3  intakePoint() const;
    float sealedVolume() const;
    float keelY() const;

    // Punctures and bent corners, from whoever is keeping track of them (see
    // damage/VehicleDamage).
    void setTyreInflation(int i, float v) { m_wheels[i].inflation = saturate(v); }
    float tyreInflation(int i) const { return m_wheels[i].inflation; }
    void setWheelCamber(int i, float rad) { m_wheels[i].camber = clampf(rad, -0.6f, 0.6f); }
    void setWheelLost(int i, bool lost) { m_wheels[i].lost = lost; }
    void setWheelToe(int i, float rad) { m_wheels[i].toe = clampf(rad, -0.6f, 0.6f); }
    // How far a corner's mounts have been pushed, body space, metres: a
    // shorter wheelbase, a narrower track, a corner sitting high. The spring
    // and the wheel move with them.
    void setWheelMount(int i, const Vec3& offset) { m_mount[i] = offset; }
    const Vec3& wheelMount(int i) const { return m_mount[i]; }
    bool wheelLost(int i) const { return m_wheels[i].lost; }
    // Kept until said otherwise (or the car is made anew).
    void setFaults(const ChassisFaults& f) { m_faults = f; }
    const ChassisFaults& faults() const { return m_faults; }
    // What the tyre is actually rolling on: a flat one is a smaller wheel, a
    // missing one leaves the car down on its hub, and the corner drops onto its
    // bump stops because of it.
    float tyreRadius(int i) const {
        const float r = m_axle[i / 2].tyre.radius;
        if (m_wheels[i].lost) return std::max(r * 0.42f, 0.04f);
        return std::max(r * lerpf(0.90f, 1.0f, m_wheels[i].inflation), 0.05f);
    }

    // Long frames are chopped into fixed sub steps, so the handling does not
    // change with the frame rate.
    void update(float dt, const CarInput& in);

    const Vec3& position() const { return m_pos; }   // centre of mass
    const Quat& rotation() const { return m_rot; }
    const Vec3& velocity() const { return m_vel; }
    const Vec3& angularVel() const { return m_angVel; }
    Vec3  forward() const { return rotate(m_rot, Vec3(0, 0, 1)); }
    Vec3  right()   const { return rotate(m_rot, Vec3(1, 0, 0)); }
    Vec3  up()      const { return rotate(m_rot, Vec3(0, 1, 0)); }

    float speed() const;        // signed, along the facing, m/s
    float speedKmh() const;     // absolute
    float driftAngle() const;   // radians between facing and travel
    // The same at an axle, turning included: which way its ground goes by, from
    // straight ahead, + to the right. What a front wheel left alone points along,
    // and how far the rear has stepped out.
    float axleSlip(int a) const;
    // Sideways, m/s^2: what the tyres hold on this road, and where it would tip.
    float gripAccel() const { return spec.tyre.mu * m_grip * 9.81f; }
    float tipAccel() const { return 9.81f * 0.25f * (spec.trackFront + spec.trackRear) / std::max(spec.cgHeight, 0.1f); }
    // How hard the road turns the rim, of what it can, + to the right.
    float rimPull() const { return m_rimPull; }
    // The parking brake put it into a slide, and it is still in it.
    bool  slideMeant() const { return m_slideMeant > 0.0f; }
    float steerAngle() const { return m_steer * spec.steerMax; }
    float skid() const;         // worst wheel, 0..1
    bool  airborne() const;

    // The lamps on the dash, true for the whole of the last update() if any
    // sub step actually dumped a pedal. Read them after update().
    bool absWorking() const { return m_absLit; }
    bool tcsWorking() const { return m_tcsLit; }
    bool escWorking() const { return m_escLit; }
    void setAbs(bool on) { spec.abs = on; }
    void setTcs(bool on) { spec.tcs = on; }
    void setEsc(bool on) { spec.esc = on; }

    // Where a character stands to get in, and where they sit once inside.
    // Named markers (wheels, seats, handles, lamps) live on VehicleLocators.
    Vec3 doorPoint(bool leftSide) const;
    Vec3 seatPoint(bool leftSide) const;

    // Where a wheel sits in body space at static ride height - what a fender
    // arch has to be built around, since the arch belongs to the body and does
    // not move with the suspension.
    Vec3 wheelRestLocal(int i) const {
        return Vec3(m_anchor[i].x, m_axle[i / 2].tyre.radius - spec.cgHeight, m_anchor[i].z);
    }

    Mat4 bodyMatrix() const { return matFromQuatPos(m_rot, m_pos); }
    Mat4 wheelMatrix(int i) const { return matFromQuatPos(m_wheels[i].rot, m_wheels[i].pos); }
    const WheelState& wheel(int i) const { return m_wheels[i]; }

    // ---- a body that is not the chassis' own -------------------------------
    // External: update() works out every force as usual - springs, tyres,
    // the powertrain, the wheels' spin, the aids, the air - and keeps them in
    // forces() instead of moving the car, one sub step per call; the owner
    // moves the body and hands it back with setBodyState(). What the car has
    // run into is then the owner's business too, so the boxes are not
    // collided with (they are still the ground under the wheels).
    void setExternalBody(bool on) { m_external = on; }
    bool externalBody() const { return m_external; }
    const ChassisForces& forces() const { return m_forces; }
    void setBodyState(const Vec3& pos, const Quat& rot, const Vec3& vel, const Vec3& angVel) {
        m_pos = pos; m_rot = rot; m_vel = vel; m_angVel = angVel;
    }
    // A loaded car's wheels turn and stand as they did when it was saved; on
    // standing ones it would brake for a moment.
    void setWheelMotion(int i, float omega, float compression, float slipAngle) {
        m_wheels[i].omega = omega; m_wheels[i].compression = compression; m_wheels[i].slipAngle = slipAngle;
    }
    // The body against the boxes, when the chassis moves it itself. Off for
    // a car whose body is a lattice: the lattice meets the world, and wakes
    // before it does.
    void setBodyCollisions(bool on) { m_bodyCollide = on; }
    const Vec3& inertia() const { return m_inertia; }   // body axes: pitch, yaw, roll
    // What is left of the car after something came off it. The springs stay as
    // they were built, so it rides higher on them.
    void setMass(float kg, const Vec3& inertia) { spec.mass = kg; m_inertia = inertia; }
    // ... and where its centre of mass has gone from where it was built, body
    // axes: the pin and a trailer's legs stand where they did. The wheels are
    // the owner's to move (setWheelMount).
    void setCentre(const Vec3& moved) { m_hitch -= moved - m_centre; m_centre = moved; }
    void setLegs(bool there) { m_legsGone = !there; }

    // The car was hit by something outside the module (a shot, a prop).
    void addImpulse(const Vec3& j, const Vec3& worldPoint);

    // Something outside the module is in the way and says how far to move
    // out of it - a traffic car the solver never sees, leaned on at a crawl.
    // Position only, flat: the springs keep their load and the velocity is
    // whatever addImpulse made of it.
    void nudge(const Vec3& d) { m_pos.x += d.x; m_pos.z += d.z; }

    // Everything the bodywork ran into this frame, worst first is not promised -
    // the order is the order they happened in. Valid until the next update().
    const std::vector<BodyImpact>& impacts() const { return m_impacts; }

    // Every point the shell is touching this frame: rests, scrapes and the
    // impacts above. Corners that sit inside a box are listed separately from
    // the SAT contact that actually resolved the overlap, so a wall across the
    // nose is two points, not one smear at the centre.
    const std::vector<BodyContact>& contacts() const { return m_contacts; }

    // A touch that arrived from outside the solver (traffic, a prop). Records
    // the point for this frame. Does not change the motion - addImpulse does
    // that - and does not invent a BodyImpact: whoever hit us already has its
    // own energy, and double-counting it here would dent the car twice.
    void noteContact(const Vec3& point, const Vec3& normal, const Vec3& dir,
                     float energy, float speed, float radius = 0.35f);

    Powertrain&          pt()  { return m_pt; }
    const Powertrain&    pt()  const { return m_pt; }
    const PowertrainOut& out() const { return m_pt.out(); }

    ChassisSpec spec;

private:
    friend class Coupling;                 // steps two of them as one (Coupling.h)

    void  rebuild();                       // derive rates, inertia, anchors: a car's
    bool  rebuildFromDef();                // ... anybody else's, for what stands on it now
    void  clearFrame();
    void  step(float dt, const CarInput& in);
    // The three parts of a step, apart so that a coupling can put its own
    // force between the second and the third.
    void  solveForces(float dt, const CarInput& in, Vec3& F, Vec3& T);
    void  moveVelocity(float dt, const Vec3& F, const Vec3& T);
    void  movePosition(float dt, const CarInput& in);
    void  springForces(Vec3& F, Vec3& T, const Vec3* contactN);
    void  balance(float* held);
    void  addLegs(Vec3& F, Vec3& T);
    void  touchGround(float dt);
    float airPressure(float dt, float pedal);
    void  updateSteering(float dt, const CarInput& in);
    float roadOnRim() const;
    void  trailWheel(float dt, int i);
    float parkingBrake(const CarInput& in) const { return std::max(saturate(in.handbrake), m_faults.parking); }
    void  updateAids(float dt, const CarInput& in);
    void  applyFluid(float dt, Vec3& F, Vec3& T);
    void  solveCollisions(float dt);
    Vec3  surfaceNormal(const Vec3& p, float ceiling) const;
    void  pushContact(const BodyContact& c);
    void  touchCorners(const SolidBox& b, int block,
                       const Vec3& side, const Vec3& fwd, float hx, float hz,
                       float midY, const Vec3& nrm, float pen, const Vec3& already);
    float surfaceUnder(const Vec3& p, float ceiling, float sink = 0.0f) const;
    Vec3  pointVel(const Vec3& worldPoint) const;

    Powertrain m_pt;
    WheelState m_wheels[kMaxWheels];
    ChassisAxle m_axle[kMaxWheels / 2];
    int   m_wheelsN = WheelCount;
    std::shared_ptr<const VehicleDef> m_def;
    bool  m_powered = true;
    float m_bodyMid = 0.0f;          // the box's middle, ahead of the centre of mass
    float m_sink = 0.0f, m_pitch = 0.0f;   // how a load on board makes it stand

    // What stands on it that is not its own: the coupling's pull at `m_hitch`
    // (body axes), N upward on the vehicle. A trailer on its own has legs there.
    Vec3  m_hitch;
    float m_hitchUp = 0.0f;
    bool  m_coupled = false;
    float m_legK = 0.0f, m_legZ = 0.0f;
    bool  m_legsGone = false;
    Vec3  m_centre;                  // setCentre

    float m_brake = 0.0f, m_airLine = 0.0f, m_brakeDelay = 0.0f;
    float m_drivePedal = 0.0f;       // throttle after the aids, this sub step
    float m_driveTorque[kMaxWheels] = {};   // what the shafts brought each wheel last, N m
    ChassisFaults m_faults;
    float m_stub[kMaxWheels] = {};   // rad/s of what is left of a broken half shaft

    Vec3  m_pos, m_vel, m_angVel;
    Quat  m_rot = Quat::identity();

    Vec3  m_anchor[kMaxWheels];      // suspension top mount, body space
    Vec3  m_mount[kMaxWheels];       // how far the crash moved it (setWheelMount)
    Vec3  anchorOf(int i) const { return m_anchor[i] + m_mount[i]; }
    ChassisForces m_forces;
    bool  m_external = false;
    bool  m_bodyCollide = true;
    Vec3  m_inertia = Vec3(1, 1, 1);

    float m_steer = 0.0f;            // -1..1, filtered input
    float m_rimPull = 0.0f;
    float m_slideMeant = 0.0f;       // s
    float m_escCut = 0.0f;           // 0..1 of the drive the ESC has taken away
    float m_sideG = 0.0f;            // sideways acceleration, m/s^2, a tenth of a second old
    float m_groundY = 0.0f;
    GroundHeightFn m_heightFn = nullptr;
    void* m_heightUser = nullptr;
    GroundHeightFn m_lidFn = nullptr;
    void* m_lidUser = nullptr;
    float m_grip = 1.0f;
    float m_wheelGrip[kMaxWheels] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    float m_wheelRoll[kMaxWheels] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    float m_wheelSink[kMaxWheels] = {};
    float m_wheelWater[kMaxWheels] = {};     // mm
    Vec3  m_wind;
    float m_waterY = -1.0e9f;
    float m_waterRho = 1025.0f;
    Vec3  m_waterCur;
    float m_waterFrac = 0.0f;
    float m_flood = 0.0f;
    bool  m_intakeWet = false;
    const std::vector<SolidBox>* m_blocks = nullptr;
    IBarrier* m_barriers = nullptr;
    std::vector<BodyImpact> m_impacts;
    std::vector<BodyContact> m_contacts;

    // Per-corner hold 0..1: 0 = the pedal is what the driver asked, 1 = the
    // aid has dumped it. ABS dumps brake, TCS dumps drive, ESC adds brake.
    Vec3  m_stick[kMaxWheels];       // how far a parked tyre has wound up, along and across, m
    float m_absHold[kMaxWheels] = {}, m_absRace[kMaxWheels] = {};
    float m_tcsCut[kMaxWheels]  = {};
    float m_escBrake[kMaxWheels]= {};
    bool  m_absLit = false, m_tcsLit = false, m_escLit = false;
};

} // namespace pm
