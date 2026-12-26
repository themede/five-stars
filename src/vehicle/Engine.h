// =============================================================================
//  Engine.h - the car engine: torque curve, idle governor, rev limiter, turbo,
//             thermals and fuel burn.
//
//  This is the motor ALONE. It knows nothing about gears, wheels or the road:
//  it is a single rotating body that is handed a throttle and a load torque and
//  integrates its own speed. Everything downstream - clutch, gearbox,
//  differential - lives in Drivetrain.h and talks to this through
//  crankTorque() / inertia() / setSpeed().
//
//  Two ways to drive it:
//    1. Standalone:  update(dt, throttle, load)      - it integrates itself.
//    2. Solved:      prepare(dt, throttle) -> read crankTorque() -> either
//                    integrate(dt, clutchTorque) when the clutch slips, or
//                    setSpeed(dt, omega) when the clutch is locked and the
//                    driveline decides the speed. Powertrain does this.
//
//  Units are SI: Nm, rad/s, kg m^2, seconds, degrees Celsius, kg of fuel.
//  rpm only ever shows up where a human would use it - curves and gauges.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"

namespace pm {

// ------------------------------------------------------------- helpers ------
inline float rpmToRad(float rpm) { return rpm * (TWO_PI / 60.0f); }
inline float radToRpm(float w)   { return w * (60.0f / TWO_PI); }
inline float powerKW(float nm, float rpm) { return nm * rpmToRad(rpm) * 0.001f; }
inline float kwToHp(float kw)    { return kw * 1.35962f; }

// --------------------------------------------------------- torque curve -----
// Wide open throttle torque, normalised so 1.0 == EngineSpec::peakTorque.
// Points are sorted by rpm; segments are blended with a smoothstep, so the
// curve is smooth and never overshoots its own control points.
struct CurvePoint { float rpm = 0.0f; float value = 0.0f; };

struct TorqueCurve {
    std::vector<CurvePoint> pts;
    bool  empty() const { return pts.empty(); }
    float eval(float rpm) const;
};

// --------------------------------------------------------------- kinds ------
enum class EngineKind : int {
    InlineFour = 0,     // 2.0 naturally aspirated, the sensible one
    HotHatch,           // 2.0 turbo, big midrange
    V6Turbo,
    V8Muscle,           // lazy revs, heavy crank, torque everywhere
    Diesel,             // 4500 limiter, peak torque at 1900
    Motorcycle,         // 0.05 kg m^2 of crank, 13k limiter
    Electric,           // no idle, no stall, flat torque then constant power
    Count
};
const char* engineName(EngineKind k);

// --------------------------------------------------------------- layout -----
// How the cylinders stand and in what order they fire. It changes no torque:
// it is what the engine sounds like, how it shakes and what is seen of it.
constexpr int kMaxCylinders = 12;
enum class EngineLayout : int {
    Inline = 0,         // evenly: a single, a twin, a four, a six
    V,                  // evenly, bank after bank: a V6
    CrossV8,            // evenly in all, unevenly in each bank: the burble
    VTwin,              // 45 degrees on one crank pin: 315, then 405
    None,               // electric
    Count
};
const char* engineLayoutName(EngineLayout l);

// The firings of one cycle, two turns of the crank.
struct EngineFiring {
    int     count = 0;                    // 0: it does not fire
    float   at[kMaxCylinders] = {};       // degrees of 720, from the first, rising
    uint8_t bank[kMaxCylinders] = {};     // 0 or 1: which exhaust it goes to
};

// ---------------------------------------------------------------- spec ------
struct EngineSpec {
    const char* name  = "2.0 I4";
    EngineKind  kind  = EngineKind::InlineFour;
    int          cylinders = 4;
    EngineLayout layout    = EngineLayout::Inline;

    // ---- rev range ----
    float idleRpm       = 820.0f;
    float stallRpm      = 300.0f;   // a running engine below this dies
    float peakTorqueRpm = 4200.0f;
    float peakPowerRpm  = 6200.0f;
    float redlineRpm    = 6600.0f;  // where the tacho turns red
    float limiterRpm    = 6950.0f;  // where the fuel stops

    // ---- output ----
    float peakTorque    = 200.0f;   // Nm at peakTorqueRpm, before boost
    TorqueCurve curve;              // left empty -> generated from the rpms

    // ---- mechanics ----
    float inertia       = 0.22f;    // kg m^2: crank, flywheel, clutch cover
    float frictionNm    = 9.0f;     // constant rubbing loss
    float frictionPerRad= 0.014f;   // viscous loss, Nm per rad/s
    float pumpingNm     = 40.0f;    // closed throttle pumping loss at redline

    // ---- driver interface ----
    float throttleLag   = 16.0f;    // butterfly damp rate, 1/s
    float lowEndFill    = 1.6f;     // how much more a small throttle opening is
                                    // worth down low, where the engine cannot
                                    // pull enough air to care about the plate.
                                    // 0 for anything without a throttle body
                                    // (diesel, electric): those are fuel/current
                                    // proportional and linear all the way down.
    float idleP         = 0.00055f; // governor P, throttle per rpm of error
    float idleI         = 0.00060f; // governor I, throttle per rpm-second
    float idleTrimMax   = 0.30f;    // ceiling on the I term
    float cutTime       = 0.055f;   // limiter fuel cut duration
    float cutResume     = 240.0f;   // rpm under the limiter where fuel returns
    float overrunPop    = 0.35f;    // how gladly it pops when lifting hard: a quarter of the pops in a second
    float stallHold     = 0.11f;    // seconds below stallRpm before it dies.
                                    // A locked clutch at rest used to kill the
                                    // motor in one physics step; a real idle
                                    // can dip under the stall line and live.

    // ---- starting ----
    float starterTorque = 170.0f;
    float starterRpm    = 340.0f;   // speed the starter alone can hold
    float crankTime     = 0.45f;    // seconds of cranking before it catches

    // ---- forced induction (boostMax 0 == naturally aspirated) ----
    float boostMax      = 0.0f;     // bar of positive manifold pressure
    float boostTorque   = 0.80f;    // extra torque fraction per bar
    float spoolRpm      = 2400.0f;  // where it starts making pressure
    float spoolFullRpm  = 4200.0f;  // where it can reach boostMax
    float spoolTime     = 0.55f;    // lag coming up, seconds
    float blowoffTime   = 0.12f;    // lag coming down, off throttle
    float antiLag       = 0.0f;     // 0..1: keep the turbo spinning off throttle
                                    // by dumping fuel into a hot exhaust. Rally
                                    // cars live on this; a street turbo does not.

    // ---- thermal ----
    float ambientC      = 20.0f;
    float coolantRunC   = 92.0f;    // thermostat target
    float warmupRate    = 0.045f;   // 1/s toward the target at moderate load
    float coldTorque    = 0.88f;    // torque multiplier when stone cold
    float coldIdleRpm   = 380.0f;   // extra idle rpm when cold
    float hotTorque     = 0.78f;    // torque left when the radiator has lost
                                    // (coolant ~22 C past the thermostat)

    // ---- fuel ----
    float bsfc          = 7.8e-8f;  // kg of fuel per joule of crank work
    float idleFlow      = 0.00016f; // kg/s just to keep it alive
    float fuelDensity   = 0.745f;   // kg/l, for the litres readout
    float brakeTorque   = 0.0f;     // engine or exhaust brake at the redline, Nm.
                                    // A truck's: it holds the whole load on a
                                    // descent. Zero on anything light.
    float regenTorque   = 0.0f;     // EV only: closed-throttle braking as a
                                    // fraction of peakTorque. Petrol leaves
                                    // this at zero; engine braking is pumping.
};

EngineSpec engineSpec(EngineKind k);
EngineFiring engineFiring(const EngineSpec& s);
// Firings a second: the note it sings.
inline float firingHz(const EngineSpec& s, float rpm) {
    return s.layout == EngineLayout::None ? 0.0f : rpm / 120.0f * (float)s.cylinders;
}

// --------------------------------------------------------------- audio ------
// Everything a sound system needs without it knowing any physics. The one shot
// flags are true for exactly one frame.
struct EngineAudio {
    float rpm      = 0.0f;
    float rpmNorm  = 0.0f;      // 0 at idle, 1 at the limiter
    float load     = 0.0f;      // 0..1, how hard it is actually pulling
    float boost    = 0.0f;      // 0..1 of boostMax, turbo whistle
    bool  cranking = false;
    bool  limiter  = false;     // hitting the cut this frame
    bool  backfire = false;     // one shot: limiter cut or overrun pop
    bool  blowoff  = false;     // one shot: dump valve

    float    throttle = -1.0f;  // 0..1, how far the plate is open, the idle governor's
                                // share included. Free revs have no load but plenty of
                                // this. -1: whoever filled this in did not say
    float    drag     = 0.0f;   // 0..1, the wheels turning the engine: overrun, or the
                                // braking current of an electric one
    bool     firing   = true;   // fuel and a spark: false in a limiter cut, or switched off
    // The one shots counted, so that a reader slower than the physics misses none.
    uint32_t pops     = 0;
    uint32_t dumps    = 0;
};

// What a crash has left the engine with, from whoever keeps track of it
// (phys/CarMech). As it comes from the factory none of it changes anything.
struct EngineCare {
    float cooling  = 1.0f;      // of the radiator's work, 0..1
    float oil      = 1.0f;      // of the oil pressure, 0..1
    bool  fed      = true;      // fuel and a spark, or a battery's current
    bool  starter  = true;      // something to turn it over with
    float heatMass = 34.0e3f;   // J/K of what warms with the fire: in the minute that
                                // matters, 3 cm deep, two fifths of the engine
};

// ---------------------------------------------------------------------------
class Engine {
public:
    void init(const EngineSpec& s, bool running = false);
    void init(EngineKind k, bool running = false) { init(engineSpec(k), running); }
    void retune(const EngineSpec& s);   // other parts in it, as it runs

    // ---- driver ----
    void setIgnition(bool on);
    void setStarter(bool on) { m_starterOn = on; }
    void crank();                         // key turn: ignition + starter, self releasing
    void stall();                         // kill it, leave the flywheel spinning
    void kill() { setIgnition(false); }
    // The engine brake's lever, 0..1. Works with the pedal up and the crank
    // well above idle, and only if the spec has one.
    void setEngineBrake(float on) { m_brakeLever = saturate(on); }

    // ---- what is wrong with it ----
    // With less than all of its cooling it keeps a balance of heat: what the
    // fuel leaves in the metal against what the radiator that is left and the
    // air take away. Too hot, or its bearings run dry, and it seizes for good.
    // An electric motor saves itself: it cuts its current until it has cooled.
    void  setCare(const EngineCare& c) { m_care = c; }
    const EngineCare& care() const { return m_care; }
    bool  seized() const { return m_seized; }
    void  seize();
    float bearingC() const { return m_bearing; }
    // As it stood in the garage: warm, whole and running. Keeps the spec.
    void  mend();
    // For a saved game: its heat and whether it is seized or running.
    void  putHeat(float coolantC, float bearingC, bool seized, bool running);

    // ---- per frame, standalone ----
    // `throttle` is the pedal 0..1, `load` is what the clutch takes off the
    // crank in Nm (positive resists). Returns the new rpm.
    float update(float dt, float throttle, float load);

    // ---- per frame, solved by the driveline ----
    void  prepare(float dt, float throttle);   // valves, turbo, heat, torque
    float integrate(float dt, float load);     // free crank: dw = (T - load)/J
    void  setSpeed(float dt, float omega);     // clutch locked: speed imposed

    // ---- torque ----
    float crankTorque() const { return m_torque; }   // net, this instant
    float wotTorque(float rpm) const;                // wide open, incl. boost
    float brakingTorque(float rpm) const;            // closed throttle, <= 0
    float cylinderFill(float rpm, float throttle) const;  // 0..1 of WOT torque
    float peakOutputKW() const;                      // advertised power

    // ---- gauges ----
    float rpm() const        { return radToRpm(m_omega); }
    float omega() const      { return m_omega; }
    float throttle() const   { return m_throttle; }  // after the butterfly lag
    float boostBar() const   { return m_boost; }
    float coolantC() const   { return m_coolant; }
    float powerOutKW() const { return powerKW(m_torque, rpm()); }
    float fuelUsedKg() const { return m_fuelUsed; }
    float fuelUsedL() const  { return m_fuelUsed / m_spec.fuelDensity; }
    float fuelFlowKgS() const{ return m_fuelFlow; }
    float loadNorm() const   { return m_loadNorm; }
    bool  running() const    { return m_running; }
    bool  cranking() const   { return m_starterOn && !m_running; }
    bool  fuelCut() const    { return m_cutTimer > 0.0f; }
    bool  redlining() const  { return rpm() >= m_spec.redlineRpm; }

    float inertia() const    { return m_spec.inertia; }
    const EngineSpec&  spec() const  { return m_spec; }
    const TorqueCurve& curve() const { return m_curve; }
    const EngineAudio& audio() const { return m_audio; }
    void  setSeed(uint32_t s) { m_rng = s ? s : 1u; }

private:
    float rnd01();
    float curveAt(float rpm) const;
    float engineBrakeTorque(float rpm) const;
    float governedThrottle(float pedal, float dt);
    void  updateTurbo(float dt, float pedal);
    void  updateThermal(float dt);
    void  updateHeat(float dt);
    void  updateBearings(float dt);
    void  updateLimiter(float dt);
    void  postStep(float dt, float load);

    EngineSpec  m_spec;
    TorqueCurve m_curve;                 // resolved: the spec's, or generated

    float m_omega    = 0.0f;             // rad/s
    float m_torque   = 0.0f;             // net crank torque, Nm
    float m_throttle = 0.0f;             // what the engine actually runs on
    float m_butterfly= 0.0f;             // pedal after the intake lag
    float m_gov      = 0.0f;             // idle governor demand, a floor
    float m_pedal    = 0.0f;             // raw, last frame, for lift detection
    float m_idleTrim = 0.0f;             // governor I term
    float m_brakeLever = 0.0f;           // engine brake asked for, 0..1
    float m_boost    = 0.0f;             // bar
    float m_coolant  = 20.0f;
    float m_loadNorm = 0.0f;
    float m_fuelUsed = 0.0f, m_fuelFlow = 0.0f;
    float m_cutTimer = 0.0f;
    float m_crankTimer = 0.0f;
    float m_stallTimer = 0.0f;

    bool  m_ignition    = true;
    bool  m_starterOn   = false;
    bool  m_autoStarter = false;
    bool  m_running     = false;

    EngineCare  m_care;
    bool  m_seized   = false;
    bool  m_saving   = false;            // an electric one, too hot: cut until it cools
    float m_bearing  = 20.0f;            // the crank's bearings, C: the block's while oiled

    EngineAudio m_audio;
    uint32_t    m_rng = 0x1BADB002u;
};

} // namespace pm
