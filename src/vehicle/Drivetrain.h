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
    float lockupPedal   = 0.85f;   // a deeper pedal than this opens it again
};

enum class CouplingKind { Clutch, Converter, Direct };   // Direct = EV, no clutch

// ------------------------------------------------------------- gearbox ------
constexpr int kMaxGears = 16;

struct GearboxSpec {
    const char* name = "6 speed manual";
    int   gearCount  = 6;
    float ratios[kMaxGears + 1] = { 0.0f, 3.55f, 2.05f, 1.42f, 1.08f, 0.87f, 0.72f, 0.0f, 0.0f };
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
    // A truck's twelve are a finger apart and every change is most of a second
    // without drive: its box goes straight to the gear it wants, past the ones
    // between, and to first when the truck has stopped.
    bool  skips        = false;

    // A belt between two cones (a scooter): gear 1 slides between its ratio
    // and `variatorTop`, keeping the engine at `variatorRpm` with the throttle
    // open and lower with less of it. 0: there is none.
    float variatorRpm  = 0.0f;
    float variatorTop  = 0.0f;
};

enum class GearboxKind : int {
    Manual5 = 0, Manual6, Close6, DSG7, Auto8, Bike6, Single, Count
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
    DiffSpec      interAxle;           // between the driven axles of a bogie
    DriveLayout   layout     = DriveLayout::RWD;
    CouplingKind  coupling   = CouplingKind::Clutch;
    float         frontSplit = 0.0f;   // AWD: share of the torque sent forward
};

// ------------------------------------------------------ trucks and buses ----
// A diesel and its box in catalogue numbers, the ones on the vehicle's plate;
// the rest of a PowertrainSpec follows from them.
struct DieselDrive {
    float litres = 0.0f;           // 0: none, the vehicle has a car's powertrain
    float torque = 0.0f;           // Nm at the crank, flat from
    float torqueFrom = 900.0f;     // ... this rpm
    float torqueTo   = 1400.0f;    // ... to this one
    float powerKW = 0.0f;          // held from there to
    float ratedRpm = 1800.0f;      // ... here, where the governor starts to shut
    float engineBrakeKW = 0.0f;    // at 1.25 of the rated rpm
    int   gears = 0;
    float firstGear = 1.0f, topGear = 1.0f;   // the ones between are an even row
    float finalDrive = 1.0f;
    bool  converter = false;       // a bus's automatic; otherwise an automated clutch
};

enum class DieselKind : int {
    Light = 0,      // 4.6 l, 6 gears: a 7.5 tonne box truck
    Medium,         // 9 l, 9 gears: three axles, 26 tonnes
    Heavy,          // 12.8 l, 12 gears: a tractor at 40 tonnes
    Bus,            // 7.7 l behind a converter and 6 gears: a 12 m city bus
    Count
};
DieselDrive    dieselDrive(DieselKind k);
PowertrainSpec dieselPowertrain(const DieselDrive& d);

// ----------------------------------------------------------- motorcycles ----
// The same for a motorcycle: what stands in its papers, and a box in one lump
// with the engine. The clutch works by itself as a car's does.
struct MotorDrive {
    float litres = 0.0f;           // 0: none
    int   cylinders = 4;
    EngineLayout layout = EngineLayout::Inline;
    float torque = 0.0f;           // Nm at the crank, at
    float torqueRpm = 0.0f;        // ... this rpm
    float powerRpm = 0.0f;         // where it gives the most power
    float limiterRpm = 0.0f;
    int   gears = 0;
    float firstGear = 1.0f, topGear = 1.0f;   // the ones between close up toward the top
    float finalDrive = 1.0f;       // primary drive x chain
    // A scooter's belt: one gear whose ratio slides from the one above down to
    // `variatorTop` to hold the engine near these rpm. 0: a gearbox.
    float variatorRpm = 0.0f, variatorTop = 0.0f;
};
PowertrainSpec motorPowertrain(const MotorDrive& m);

// Wheel stations a vehicle may have: six axles, one a side. A pair of dual
// tyres is one station (AxleDef::dual). Station 2a is the left end of axle a,
// 2a + 1 the right: a car's are WheelFL, FR, RL, RR as they always were.
constexpr int kMaxWheels = 12;

enum class CarKind : int {
    Hatchback = 0,  // FWD 2.0 NA, 6 speed manual, open diff
    HotHatch,       // FWD 2.0 turbo, 7 speed DSG, LSD
    Sports,         // RWD V6 twin turbo, 6 speed manual, LSD
    Muscle,         // RWD V8, 8 speed auto with a converter
    Rally,          // AWD 2.0 turbo, close ratio 6 speed, locked diffs
    Van,            // FWD diesel, tall 6 speed
    EV,             // AWD electric, single speed
    // Append only. Saves, garages and network packets contain these IDs.
    Sedan,          // FWD 2.0, 8 speed automatic
    Wagon,          // AWD turbo estate, 7 speed DSG
    SUV,            // AWD diesel, 8 speed automatic
    BoxTruck,       // delivery truck, rear drive
    CityBus,        // short two-axle commuter bus
    Vortice, Arco, Cuneo, Saetta, Tempesta, Riviera, Fiamma, Meridian,
    Monarque, Luft75, Falke, Stallion, Comet, Kairo, Shiden, Sora,
    Regent, Flux, Vector, Summit,
    Count
};
constexpr int kOriginalCars = int(CarKind::Vortice);
static_assert(kOriginalCars==12);
inline bool commercialCab(CarKind kind) {
    return kind==CarKind::BoxTruck || kind==CarKind::CityBus;
}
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
    float engineBrake= 0.0f;         // 0..1, where the engine has one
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
    void retune(const PowertrainSpec& s);   // other parts, the same gear and revs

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
    // One torque over the `n` driven axles of a bogie, by their speeds.
    void splitAxles(float torque, const float* omega, int n, float* out) const;

    Engine&       engine()       { return m_engine; }
    const Engine& engine() const { return m_engine; }
    const PowertrainSpec& spec() const { return m_spec; }
    const PowertrainOut&  out()  const { return m_out; }

private:
    void  requestShift(int delta, bool timed);
    void  advanceShift(float dt);
    void  autoShift(const DriveInput& in);
    void  pickGear(float pedal);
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
    float m_axleOmega  = 0.0f;      // the driven wheels, as last told
    float m_rpmWas     = 0.0f;
    float m_sinceUp    = 10.0f;     // s since the box last went up
    float m_hillTimer  = 0.0f;      // ... and until it may try again, having failed
    float m_variatorLow = 0.0f;     // the ratio its belt starts from
    float m_rpmRate    = 0.0f;      // how fast the revs climb in gear, rpm/s: how heavy it is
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
