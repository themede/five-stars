// =============================================================================
//  Drivetrain.h - clutch, torque converter, gearbox, differential.
//                 Everything between the crank and the driven wheels.
//
//  The chassis owns the wheels; this module never touches them. Once a frame it
//  is told what the driven axle is doing (speed, inertia, the torque the road
//  and the brakes are putting into it) and it answers with the torque to apply
//  to that axle. Whatever integrates the wheels - a full rigid body, or the
//  TestCar rig at the bottom of this file - stays free to do it its own way.
//
//  The clutch is solved, not faked: every step it works out the torque that
//  would exactly synchronise the crank and the input shaft, and transmits that
//  if the clutch can hold it. Below capacity it locks and the engine is bolted
//  to the wheels; above it, it slips at capacity and burns the difference.
//  The same solve covers launching, stalling, engine braking and a money shift.
//
//  Sign convention: positive axle speed and positive axle torque drive the car
//  forwards. Reverse is a negative total ratio, so the engine still spins the
//  right way and none of the maths needs a special case.
// =============================================================================
#pragma once
#include "Engine.h"

namespace pm {

// -------------------------------------------------------------- clutch ------
struct ClutchSpec {
    float capacity  = 1.55f;   // holding torque, as a multiple of peak torque
    float engageTime= 0.20f;   // how fast the auto clutch moves, seconds
    float releaseTime = 0.0f;  // ... and how fast it comes out again, 0 = the
                               // same. A foot is quicker down than up, and it
                               // is what keeps a panic stop from stalling it.
    float bite      = 0.35f;   // pedal fraction where it starts to grab
    float lockTol   = 6.0f;    // rad/s under which it is allowed to report lock
    float launchRpm = 900.0f;  // rpm over idle it aims for on a full throttle launch
};

// ----------------------------------------------------- torque converter -----
// Fluid coupling with torque multiplication at low speed ratio, plus a lockup
// clutch for the high gears. `capacityK` is the classic K factor in
// rpm / sqrt(Nm): lower = tighter converter = higher stall speed resistance.
struct ConverterSpec {
    float stallRatio    = 2.05f;   // torque multiplication at zero speed ratio
    float couplingSR    = 0.86f;   // speed ratio where multiplication is gone
    float capacityK     = 112.0f;  // ~2200 rpm stall speed behind 450 Nm
    float coastCoupling = 2.4f;    // Nm per rad/s when the turbine drives back
    float lockupSR      = 0.85f;   // lockup clutch takes over from here up
    int   lockupMinGear = 3;
    float lockupTime    = 0.35f;
    float lockupPedal   = 0.85f;   // foot further down than this and it opens
                                   // again for the torque. Above 1 it never
                                   // does: a modern box locks and stays locked,
                                   // and that is most of why it is quicker.
    float lockupMinRpm  = 0.0f;    // crank speed it lets go at. Anything that
                                   // locks in first gear needs one: a locked
                                   // converter stalls like a clutch does.
    float lockupCapacity = 1.4f;   // holding torque, in peak torques BEFORE
                                   // boost - a turbo wants nearer three
};

enum class CouplingKind { Clutch, Converter, Direct };   // Direct = EV, no clutch

// ------------------------------------------------------------- gearbox ------
struct GearboxSpec {
    const char* name = "6 speed manual";
    int   gearCount  = 6;
    float ratios[9]  = { 0.0f, 3.55f, 2.05f, 1.42f, 1.08f, 0.87f, 0.72f, 0.0f, 0.0f };
    float reverse    = 3.40f;
    float finalDrive = 3.90f;
    float efficiency = 0.93f;
    float inertia    = 0.020f;  // input shaft + gears, kg m^2 at input speed
    float shiftTime  = 0.30f;   // clutch out, gear, clutch back in
    float shiftCut   = 0.0f;    // throttle cut while shifting, 0..1 (DSG/auto)
    bool  automatic  = false;

    // automatic only
    float upshiftRpm   = 6200.0f;  // at full throttle; shifts earlier when cruising
    float downshiftRpm = 1300.0f;
    float shiftHold    = 0.60f;    // minimum seconds between shifts
    float kickdown     = 0.78f;    // pedal above this asks for a lower gear
    float downshiftSport = 0.70f;  // foot down, it drops a gear below this much
                                   // of upshiftRpm. Has to sit under the revs an
                                   // upshift lands on or the box goes looking
                                   // for the gear it has just left: a wide
                                   // ratio diesel wants 0.45.
};

enum class GearboxKind : int {
    Manual5 = 0, Manual6, Close6, DSG7, Auto8, Bike6, Single,
    Auto6,      // six ratios and a lazy converter
    Robot6,     // a manual with a robot on the lever: cheap, and every shift
                // is a pause in the drive you can count
    Count
};
GearboxSpec gearboxSpec(GearboxKind k);

// -------------------------------------------------------- differential ------
enum class DiffKind { Open, LSD, Locked };

struct DiffSpec {
    DiffKind kind   = DiffKind::Open;
    float preload   = 30.0f;   // Nm of locking torque with no input torque
    float powerLock = 0.40f;   // extra locking, as a fraction of input torque
    float coastLock = 0.15f;   // ... on the overrun
    float viscous   = 2.5f;    // Nm per rad/s of wheel speed difference
};

// Splits an axle torque between two wheels. `wl`/`wr` are the wheel speeds; the
// locking torque always works to slow the faster wheel down.
void diffSplit(const DiffSpec& d, float axleTorque, float wl, float wr,
               float& outL, float& outR);

// ------------------------------------------------------------- layout -------
enum class DriveLayout { RWD, FWD, AWD };

struct PowertrainSpec {
    EngineSpec    engine;
    GearboxSpec   gearbox;
    ClutchSpec    clutch;
    ConverterSpec converter;
    DiffSpec      frontDiff, rearDiff;
    DriveLayout   layout     = DriveLayout::RWD;
    CouplingKind  coupling   = CouplingKind::Clutch;
    float         frontSplit = 0.0f;   // AWD: share of the torque sent forward
};

enum class CarKind : int {
    Hatchback = 0,  // FWD 1.4 NA, 5 speed manual, open diff
    HotHatch,       // FWD 2.0 turbo, 7 speed DSG, LSD
    Sports,         // RWD V6 twin turbo, 6 speed manual, LSD
    Muscle,         // RWD V8, 8 speed auto with a converter
    Rally,          // AWD 2.0 turbo, close ratio 6 speed, locked diffs
    Van,            // FWD diesel, 6 speed robot
    EV,             // AWD electric, single speed
    // Everything below was appended. The numbers are in save files, in the
    // garage and on the wire, so a new kind goes at the end and nowhere else.
    Sedan,          // FWD 2.0 NA, 6 speed manual: the family car
    Executive,      // RWD V6 turbo, 8 speed auto: long, quiet, quick
    Estate,         // FWD diesel, 7 speed dual clutch
    SUV,            // AWD turbo four, 8 speed auto
    Pickup,         // RWD V8, 8 speed auto, nothing over the back axle
    Taxi,           // the sedan with an old automatic, softened by three
                    // hundred thousand km
    Police,         // the sedan with the pursuit engine, rear biased AWD and
                    // the stiff springs
    Minibus,        // RWD diesel, six metres of passengers
    BoxTruck,       // RWD diesel, a box on a ladder frame
    Count
};
const char*    carName(CarKind k);
PowertrainSpec carSpec(CarKind k);

// -------------------------------------------------------------- inputs ------
constexpr int kGearKeep = -1000;     // "leave the gear alone"

struct DriveInput {
    float throttle   = 0.0f;
    float clutch     = 0.0f;         // 1 = pedal on the floor (manual only)
    bool  shiftUp    = false;        // edge triggered by the caller
    bool  shiftDown  = false;
    int   gearRequest= kGearKeep;    // absolute: -1 reverse, 0 neutral, 1..n
    bool  ignition   = true;
    bool  starter    = false;
    bool  autoClutch = true;         // let the box work the clutch for you
};

// What the chassis knows about the driven end of the car.
struct AxleState {
    float omega   = 0.0f;   // rad/s of the driven wheels, + = forwards
    float inertia = 1.8f;   // kg m^2 the axle really shows over one step. For a
                            // tyre model that is the wheels and nothing else -
                            // the mass of the car arrives through `load`, not
                            // through the axle. Only add m r^2 if your chassis
                            // bolts the car to the wheels rigidly (no slip).
                            // Overstating it makes the clutch solver overshoot
                            // and the driveline ring.
    float load    = 0.0f;   // signed external torque already on the axle from
                            // the road and the brakes (negative when it resists
                            // forward rotation). Used to solve the clutch.
};

struct PowertrainOut {
    float axleTorque   = 0.0f;  // Nm to apply at the driven axle, after losses
    float frontTorque  = 0.0f;  // the same torque split by the layout
    float rearTorque   = 0.0f;
    float engineRpm    = 0.0f;
    float engineTorque = 0.0f;
    float clutchTorque = 0.0f;
    float clutchSlip   = 0.0f;  // rad/s, crank minus input shaft
    float slipPower    = 0.0f;  // W burned in the clutch or the converter
    float engagement   = 0.0f;  // 0..1 clutch position
    float lockup       = 0.0f;  // 0..1 converter lockup clutch
    float ratio        = 0.0f;  // gear * final drive, 0 in neutral
    float boostBar     = 0.0f;
    int   gear         = 0;     // -1 reverse, 0 neutral, 1..gearCount
    bool  shifting     = false;
    bool  locked       = false; // clutch fully locked this step
    bool  stalled      = false;
};

// ---------------------------------------------------------------------------
class Powertrain {
public:
    void init(const PowertrainSpec& s, bool engineRunning = true);
    void init(CarKind k, bool engineRunning = true) { init(carSpec(k), engineRunning); }

    const PowertrainOut& update(float dt, const DriveInput& in, const AxleState& axle);

    // ---- gears ----
    void selectGear(int g);              // -1 reverse, 0 neutral, 1..gearCount
    void shiftUp();
    void shiftDown();
    int  gear() const { return m_gear; }
    int  gearCount() const { return m_spec.gearbox.gearCount; }
    bool shifting() const { return m_shiftTimer > 0.0f; }
    float totalRatio(int gear) const;    // gear * final, signed
    float totalRatio() const { return totalRatio(m_gear); }

    // ---- handy conversions for HUDs, AI and launch control ----
    float engineRpmAt(float axleOmega, int gear) const;
    float axleOmegaAt(float rpm, int gear) const;
    int   bestGearFor(float axleOmega, float throttle) const;

    // ---- wheels ----
    void splitFront(float axleTorque, float wl, float wr, float& l, float& r) const;
    void splitRear(float axleTorque, float wl, float wr, float& l, float& r) const;

    Engine&       engine()       { return m_engine; }
    const Engine& engine() const { return m_engine; }
    const PowertrainSpec& spec() const { return m_spec; }
    const PowertrainOut&  out()  const { return m_out; }

private:
    void  requestShift(int delta, bool timed);
    void  advanceShift(float dt);
    void  autoShift(const DriveInput& in);
    float clutchEngagement(float dt, const DriveInput& in, float inputOmega);
    float converterTorque(float pumpW, float turbineW, float& engineLoad) const;

    PowertrainSpec m_spec;
    Engine         m_engine;
    PowertrainOut  m_out;

    int   m_gear       = 0;
    int   m_pendingGear= 0;
    bool  m_timedShift = true;      // the box works the clutch, not the driver
    float m_shiftTimer = 0.0f;
    float m_holdTimer  = 0.0f;
    float m_engage     = 0.0f;      // auto clutch position, 0..1
    float m_lockup     = 0.0f;      // converter lockup, 0..1
};

// =============================== TestCar ====================================
//  A longitudinal rig: one driven axle, one tyre model, drag and rolling
//  resistance. No suspension, no steering, no weight transfer. It exists so the
//  powertrain can be driven, tuned and regression tested long before there is a
//  chassis, exactly like TestWorld does for the weapons.
// ============================================================================
struct TestCarSetup {
    float mass          = 1350.0f;  // kg
    float wheelRadius   = 0.32f;    // m
    float wheelInertia  = 0.90f;    // kg m^2 per driven wheel
    int   drivenWheels  = 2;
    float dragArea      = 0.68f;    // Cd * A, m^2
    float rollResist    = 0.014f;
    float brakeTorque   = 2800.0f;  // Nm at the driven axle at full brake
    float mu            = 1.05f;    // peak tyre friction, dry tarmac
    float drivenWeight  = 0.52f;    // static weight fraction on the driven axle
};

class TestCar {
public:
    void init(CarKind k);
    void init(const PowertrainSpec& p, const TestCarSetup& s, bool running = true);

    // `grip` scales tyre friction - feed it Weather::traction(). Long frames
    // are chopped into sub steps, so the answer does not depend on the frame
    // rate; `brake` is 0..1.
    void update(float dt, const DriveInput& in, float brake, float grip = 1.0f);

    float speed() const     { return m_v; }                 // m/s
    float speedKmh() const  { return m_v * 3.6f; }
    float wheelOmega() const{ return m_w; }
    float slipRatio() const { return m_slip; }
    float tractionN() const { return m_fx; }
    bool  wheelspin() const { return std::fabs(m_slip) > 0.20f; }

    Powertrain&          pt()  { return m_pt; }
    const PowertrainOut& out() const { return m_pt.out(); }
    TestCarSetup         setup;

private:
    void step(float dt, const DriveInput& in, float brake, float grip);

    Powertrain m_pt;
    float m_v = 0.0f, m_w = 0.0f, m_slip = 0.0f, m_fx = 0.0f;
};

} // namespace pm
