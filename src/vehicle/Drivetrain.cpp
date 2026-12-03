#include "Drivetrain.h"
#include <initializer_list>

namespace pm {

// --------------------------------------------------------- gearbox specs ----
static void setRatios(GearboxSpec& g, std::initializer_list<float> r) {
    int i = 0;
    for (float v : r) { if (i < 9) g.ratios[i] = v; ++i; }
    for (; i < 9; ++i) g.ratios[i] = 0.0f;
}

GearboxSpec gearboxSpec(GearboxKind k) {
    GearboxSpec g;
    switch (k) {
    case GearboxKind::Manual5:
        g.name = "5 speed manual"; g.gearCount = 5;
        setRatios(g, { 0.0f, 3.45f, 1.95f, 1.31f, 0.98f, 0.78f });
        g.reverse = 3.30f; g.finalDrive = 4.05f;
        break;

    case GearboxKind::Manual6:
        break;                                   // the defaults are this box

    case GearboxKind::Close6:
        g.name = "close ratio 6 speed"; g.gearCount = 6;
        setRatios(g, { 0.0f, 2.92f, 2.07f, 1.60f, 1.30f, 1.09f, 0.92f });
        g.reverse = 3.10f; g.finalDrive = 4.30f;
        g.shiftTime = 0.18f; g.shiftCut = 0.35f; g.efficiency = 0.91f;
        break;

    case GearboxKind::DSG7:
        g.name = "7 speed dual clutch"; g.gearCount = 7;
        setRatios(g, { 0.0f, 3.56f, 2.53f, 1.65f, 1.24f, 1.00f, 0.80f, 0.66f });
        g.reverse = 3.68f; g.finalDrive = 4.12f; g.efficiency = 0.94f;
        g.shiftTime = 0.11f; g.shiftCut = 0.70f; g.automatic = true;
        g.upshiftRpm = 6300.0f; g.downshiftRpm = 1250.0f;
        g.shiftHold = 0.35f;
        break;

    case GearboxKind::Auto8:
        g.name = "8 speed automatic"; g.gearCount = 8;
        setRatios(g, { 0.0f, 4.71f, 3.14f, 2.10f, 1.67f, 1.29f, 1.00f, 0.84f, 0.67f });
        g.reverse = 3.30f; g.finalDrive = 3.27f; g.efficiency = 0.90f;
        g.inertia = 0.030f;
        g.shiftTime = 0.34f; g.shiftCut = 0.45f; g.automatic = true;
        g.upshiftRpm = 5900.0f; g.downshiftRpm = 1150.0f;
        g.shiftHold = 0.70f;
        break;

    case GearboxKind::Bike6:
        g.name = "6 speed sequential"; g.gearCount = 6;
        setRatios(g, { 0.0f, 2.75f, 2.00f, 1.60f, 1.33f, 1.14f, 1.00f });
        g.reverse = 0.0f;                        // bikes do not have one
        g.finalDrive = 5.80f;                    // primary drive x chain
        g.efficiency = 0.95f; g.inertia = 0.008f;
        g.shiftTime = 0.12f; g.shiftCut = 0.55f;
        break;

    case GearboxKind::Single:
        g.name = "single speed reduction"; g.gearCount = 1;
        setRatios(g, { 0.0f, 1.0f });
        g.reverse = 1.0f;                        // the motor just spins the other way
        g.finalDrive = 9.00f; g.efficiency = 0.96f; g.inertia = 0.010f;
        g.shiftTime = 0.0f;
        break;

    case GearboxKind::Auto6:
        g.name = "6 speed automatic"; g.gearCount = 6;
        setRatios(g, { 0.0f, 4.05f, 2.55f, 1.75f, 1.25f, 0.95f, 0.75f });
        g.reverse = 3.60f; g.finalDrive = 3.90f; g.efficiency = 0.87f;
        g.inertia = 0.032f;
        g.shiftTime = 0.45f; g.shiftCut = 0.40f; g.automatic = true;
        g.upshiftRpm = 5900.0f; g.downshiftRpm = 1150.0f;
        g.shiftHold = 0.80f; g.downshiftSport = 0.55f;
        break;

    case GearboxKind::Robot6:
        g.name = "6 speed automated manual"; g.gearCount = 6;
        setRatios(g, { 0.0f, 3.90f, 2.28f, 1.46f, 1.02f, 0.77f, 0.62f });
        g.reverse = 3.60f; g.finalDrive = 4.20f;
        g.shiftTime = 0.55f; g.shiftCut = 0.85f; g.automatic = true;
        g.upshiftRpm = 3900.0f; g.downshiftRpm = 1150.0f;
        g.shiftHold = 0.70f; g.downshiftSport = 0.45f;
        break;

    default: break;
    }
    return g;
}

// ------------------------------------------------------------- car specs ----
const char* carName(CarKind k) {
    static const char* names[] = { "Hatchback", "HotHatch", "Sports", "Muscle",
                                   "Rally", "Van", "EV", "Sedan", "Executive",
                                   "Estate", "SUV", "Pickup", "Taxi", "Police",
                                   "Minibus", "BoxTruck" };
    int i = (int)k;
    return (i >= 0 && i < (int)CarKind::Count) ? names[i] : "?";
}

// What a converter has become since: it gets the car off the line and then it
// is a clutch, in every gear and with the foot anywhere.
static void modernAuto(PowertrainSpec& p) {
    p.coupling = CouplingKind::Converter;
    p.converter.lockupMinGear = 1;
    p.converter.lockupSR = 0.70f;
    p.converter.lockupTime = 0.10f;
    p.converter.lockupPedal = 1.1f;
    p.converter.lockupMinRpm = 1800.0f;
    p.converter.lockupCapacity = 2.8f;
}

// The same diesel block in four sizes. `nm` is the naturally aspirated peak: the
// turbo puts another two thirds on top of it.
//
// None of them is mated to a plain manual. The hand that works one of those pulls
// the lever by the petrol tacho, and a hand that waits for 6400 never leaves first
// on an engine that stops at 4600.
static EngineSpec dieselTuned(const char* name, float nm, float inertia) {
    EngineSpec e = engineSpec(EngineKind::Diesel);
    e.name = name;
    e.peakTorque = nm;
    e.inertia = inertia;
    return e;
}

PowertrainSpec carSpec(CarKind k) {
    PowertrainSpec p;
    switch (k) {
    case CarKind::Hatchback:
        // Enough engine for a city and not one horse more: it has to be rowed.
        p.engine  = engineSpec(EngineKind::InlineFour);
        p.engine.name = "1.5 I4";
        p.engine.peakTorque = 152.0f; p.engine.inertia = 0.15f;
        p.engine.frictionNm = 7.0f;   p.engine.frictionPerRad = 0.010f;
        p.engine.pumpingNm = 30.0f;
        p.gearbox = gearboxSpec(GearboxKind::Manual5);
        p.gearbox.shiftTime = 0.34f;
        p.layout  = DriveLayout::FWD;
        p.clutch.engageTime = 0.14f;
        p.clutch.launchRpm = 1300.0f;
        break;

    case CarKind::HotHatch:
        p.engine  = engineSpec(EngineKind::HotHatch);
        p.engine.peakTorque = 215.0f; p.engine.spoolTime = 0.34f;
        p.gearbox = gearboxSpec(GearboxKind::DSG7);
        // Long first and second: the front tyres are the limit in both, and a
        // shorter gear would only be more smoke.
        setRatios(p.gearbox, { 0.0f, 3.10f, 2.16f, 1.58f, 1.21f, 0.97f, 0.80f, 0.66f });
        p.gearbox.finalDrive = 3.95f;
        p.layout  = DriveLayout::FWD;
        p.frontDiff.kind = DiffKind::LSD;
        p.frontDiff.coastLock = 0.05f;      // open on the overrun: the lift has
                                            // to be able to turn it in
        p.clutch.launchRpm = 2500.0f;
        p.clutch.engageTime = 0.08f; p.clutch.capacity = 2.5f;
        break;

    case CarKind::Sports:
        p.engine  = engineSpec(EngineKind::V6Turbo);
        p.engine.peakTorque = 254.0f;
        p.engine.inertia = 0.17f;           // light flywheel, it snaps up
        p.engine.spoolTime = 0.26f;
        p.gearbox = gearboxSpec(GearboxKind::Manual6);
        p.gearbox.finalDrive = 3.55f;
        p.gearbox.shiftTime = 0.18f;
        p.layout  = DriveLayout::RWD;
        p.rearDiff.kind = DiffKind::LSD;
        p.rearDiff.powerLock = 0.45f;
        p.clutch.capacity = 2.6f;           // held against the boosted torque
        p.clutch.engageTime = 0.08f;
        p.clutch.launchRpm = 3000.0f;
        break;

    case CarKind::Muscle:
        p.engine   = engineSpec(EngineKind::V8Muscle);
        p.engine.name = "6.6 V8";
        p.engine.peakTorque = 650.0f;
        p.gearbox  = gearboxSpec(GearboxKind::Auto8);
        p.gearbox.finalDrive = 3.30f;
        p.gearbox.shiftTime = 0.28f; p.gearbox.downshiftSport = 0.55f;
        p.gearbox.kickdown = 1.1f;          // there is always enough in this one
        p.layout   = DriveLayout::RWD;
        modernAuto(p);
        p.converter.lockupMinGear = 3;      // slipping in the first two: the
                                            // stall is half of the burnout
        p.rearDiff.kind = DiffKind::LSD;
        p.rearDiff.preload = 60.0f;         // both rears go together
        p.rearDiff.powerLock = 0.55f;
        break;

    case CarKind::Rally:
        p.engine  = engineSpec(EngineKind::HotHatch);
        p.engine.name = "2.0 turbo, anti lag";
        p.engine.peakTorque = 205.0f;
        p.engine.boostMax = 1.55f; p.engine.spoolTime = 0.24f;
        p.engine.antiLag = 1.0f;
        p.engine.limiterRpm = 7200.0f; p.engine.redlineRpm = 7000.0f;
        p.gearbox = gearboxSpec(GearboxKind::Close6);
        p.layout  = DriveLayout::AWD;
        p.frontSplit = 0.40f;
        p.frontDiff.kind = DiffKind::LSD;
        p.rearDiff.kind  = DiffKind::Locked;
        p.clutch.capacity = 2.8f; p.clutch.engageTime = 0.08f;
        p.clutch.launchRpm = 3600.0f;
        break;

    case CarKind::Van:
        p.engine  = dieselTuned("2.0 TDI", 250.0f, 0.34f);
        p.gearbox = gearboxSpec(GearboxKind::Robot6);
        p.layout  = DriveLayout::FWD;
        p.clutch.capacity = 2.4f;
        p.clutch.engageTime = 0.12f; p.clutch.releaseTime = 0.05f;
        break;

    case CarKind::EV:
        p.engine   = engineSpec(EngineKind::Electric);
        p.engine.peakTorque = 455.0f;       // two motors' worth over two axles
        p.engine.curve.pts = { {0.0f, 1.0f}, {3800.0f, 1.0f}, {5600.0f, 0.68f},
                               {9000.0f, 0.42f}, {12000.0f, 0.31f}, {15000.0f, 0.25f} };
        p.engine.regenTorque = 0.30f;
        p.gearbox  = gearboxSpec(GearboxKind::Single);
        p.layout   = DriveLayout::AWD;
        p.coupling = CouplingKind::Direct;
        p.frontSplit = 0.45f;
        break;

    case CarKind::Sedan:
        p.engine  = engineSpec(EngineKind::InlineFour);
        p.engine.peakTorque = 222.0f;
        p.gearbox = gearboxSpec(GearboxKind::Manual6);
        p.gearbox.shiftTime = 0.27f;
        p.layout  = DriveLayout::FWD;
        p.clutch.engageTime = 0.11f;
        p.clutch.launchRpm = 1500.0f;
        break;

    case CarKind::Executive:
        p.engine   = engineSpec(EngineKind::V6Turbo);
        p.engine.name = "3.0 V6 turbo";
        p.engine.peakTorque = 280.0f;
        p.gearbox  = gearboxSpec(GearboxKind::Auto8);
        p.gearbox.finalDrive = 3.15f;
        p.gearbox.upshiftRpm = 6200.0f;
        p.gearbox.shiftTime = 0.24f;        // quick, and it hides it
        p.layout   = DriveLayout::RWD;
        modernAuto(p);
        break;

    case CarKind::Estate:
        p.engine  = dieselTuned("2.0 TDI", 245.0f, 0.30f);
        p.gearbox = gearboxSpec(GearboxKind::DSG7);
        p.gearbox.finalDrive = 3.20f;
        p.gearbox.upshiftRpm = 3900.0f; p.gearbox.downshiftRpm = 1150.0f;
        p.gearbox.downshiftSport = 0.45f;
        p.layout  = DriveLayout::FWD;
        p.clutch.capacity = 2.4f;
        p.clutch.engageTime = 0.10f; p.clutch.releaseTime = 0.05f;
        break;

    case CarKind::SUV:
        p.engine   = engineSpec(EngineKind::HotHatch);
        p.engine.name = "2.0 turbo, long stroke";
        p.engine.peakTorque = 226.0f; p.engine.inertia = 0.24f;
        p.gearbox  = gearboxSpec(GearboxKind::Auto8);
        p.gearbox.finalDrive = 3.45f;
        p.gearbox.upshiftRpm = 5800.0f;
        p.gearbox.downshiftSport = 0.55f;
        p.layout   = DriveLayout::AWD;
        p.frontSplit = 0.45f;
        modernAuto(p);
        p.converter.capacityK = 125.0f;
        break;

    case CarKind::Pickup:
        // A truck V8: everything it has is below four thousand.
        p.engine   = engineSpec(EngineKind::V8Muscle);
        p.engine.name = "5.3 V8";
        p.engine.peakTorque = 540.0f;
        p.engine.peakTorqueRpm = 3800.0f; p.engine.peakPowerRpm = 5200.0f;
        p.engine.redlineRpm = 5600.0f;    p.engine.limiterRpm = 5900.0f;
        p.gearbox  = gearboxSpec(GearboxKind::Auto8);
        p.gearbox.finalDrive = 3.42f;
        p.gearbox.upshiftRpm = 5200.0f;
        p.gearbox.downshiftSport = 0.55f;
        p.layout   = DriveLayout::RWD;      // open diff: one leg or the other
        modernAuto(p);
        break;

    case CarKind::Taxi:
        p.engine   = engineSpec(EngineKind::InlineFour);
        p.engine.name = "2.0 I4, tired";
        p.engine.peakTorque = 222.0f; p.engine.frictionNm = 12.0f;
        p.gearbox  = gearboxSpec(GearboxKind::Auto6);
        p.layout   = DriveLayout::FWD;
        p.coupling = CouplingKind::Converter;
        p.converter.capacityK = 150.0f;     // a loose one, worn looser
        break;

    case CarKind::Police:
        p.engine   = engineSpec(EngineKind::V6Turbo);
        p.engine.name = "3.0 V6 turbo, pursuit";
        p.engine.peakTorque = 256.0f;
        p.gearbox  = gearboxSpec(GearboxKind::Auto8);
        p.gearbox.finalDrive = 3.27f;
        p.gearbox.upshiftRpm = 6400.0f;
        p.gearbox.shiftTime = 0.22f;
        p.layout   = DriveLayout::AWD;
        p.frontSplit = 0.35f;
        modernAuto(p);
        p.rearDiff.kind = DiffKind::LSD;
        break;

    case CarKind::Minibus:
        p.engine  = dieselTuned("2.2 TDI", 268.0f, 0.38f);
        p.gearbox = gearboxSpec(GearboxKind::Robot6);
        p.gearbox.finalDrive = 4.40f;
        p.gearbox.shiftTime = 0.60f;
        p.layout  = DriveLayout::RWD;
        p.clutch.capacity = 2.4f;
        p.clutch.engageTime = 0.14f; p.clutch.releaseTime = 0.05f;
        break;

    case CarKind::BoxTruck:
        p.engine  = dieselTuned("3.0 turbodiesel", 365.0f, 0.75f);
        p.engine.limiterRpm = 4100.0f; p.engine.redlineRpm = 3800.0f;
        p.engine.throttleLag = 6.0f;
        p.gearbox = gearboxSpec(GearboxKind::Robot6);
        p.gearbox.finalDrive = 5.10f;
        p.gearbox.upshiftRpm = 3500.0f; p.gearbox.shiftTime = 0.75f;
        p.gearbox.inertia = 0.06f;
        p.layout  = DriveLayout::RWD;
        p.clutch.capacity = 2.4f;
        p.clutch.engageTime = 0.26f; p.clutch.releaseTime = 0.05f;
        break;

    default: break;
    }
    return p;
}

// ---------------------------------------------------------- differential ----
void diffSplit(const DiffSpec& d, float axleTorque, float wl, float wr,
               float& outL, float& outR) {
    const float half = axleTorque * 0.5f;
    const float dw   = wl - wr;

    float lock = 0.0f;
    switch (d.kind) {
    case DiffKind::Open:
        lock = 0.0f;
        break;
    case DiffKind::LSD:
        lock = d.preload +
               std::fabs(axleTorque) * (axleTorque >= 0.0f ? d.powerLock : d.coastLock) +
               d.viscous * std::fabs(dw);
        break;
    case DiffKind::Locked:
        lock = d.preload + 400.0f + std::fabs(axleTorque) * 0.5f +
               d.viscous * 4.0f * std::fabs(dw);
        break;
    }

    // The locking torque always works to slow the faster wheel down. The ramp
    // is a soft sign over a couple of rad/s, so a straight line does not
    // chatter between the wheels but a real speed difference locks fully.
    float transfer = 0.5f * lock * clampf(dw * 0.5f, -1.0f, 1.0f);
    outL = half - transfer;
    outR = half + transfer;
}

// =============================== Powertrain =================================
void Powertrain::init(const PowertrainSpec& s, bool engineRunning) {
    m_spec = s;
    m_engine.init(s.engine, engineRunning);
    m_out  = PowertrainOut();
    // A single speed EV has no neutral to sit in - it wakes up in drive.
    m_gear = (s.coupling == CouplingKind::Direct && s.gearbox.gearCount == 1) ? 1 : 0;
    m_pendingGear = m_gear;
    m_shiftTimer = m_holdTimer = 0.0f;
    m_engage = (s.coupling == CouplingKind::Direct) ? 1.0f : 0.0f;
    m_lockup = 0.0f;
    m_timedShift = s.gearbox.automatic;
}

// ------------------------------------------------------------- ratios -------
float Powertrain::totalRatio(int gear) const {
    const GearboxSpec& gb = m_spec.gearbox;
    if (gear == 0 || gear > gb.gearCount) return 0.0f;
    if (gear < 0) return -gb.reverse * gb.finalDrive;
    return gb.ratios[gear] * gb.finalDrive;
}

float Powertrain::engineRpmAt(float axleOmega, int gear) const {
    return radToRpm(axleOmega * totalRatio(gear));
}

float Powertrain::axleOmegaAt(float rpm, int gear) const {
    float g = totalRatio(gear);
    return g != 0.0f ? rpmToRad(rpm) / g : 0.0f;
}

// The gear that puts the engine closest to where the driver wants it: near peak
// torque when cruising, near peak power with the pedal down, never over the
// limiter. Used by the AI and by the automatic's kickdown check.
int Powertrain::bestGearFor(float axleOmega, float throttle) const {
    const EngineSpec& e = m_spec.engine;
    float want = lerpf(e.peakTorqueRpm * 0.78f, e.peakPowerRpm, saturate(throttle));
    int   best = 1;
    float bestErr = 1.0e9f;
    for (int g = 1; g <= m_spec.gearbox.gearCount; ++g) {
        float r = engineRpmAt(axleOmega, g);
        if (r > e.limiterRpm * 0.97f) continue;
        float err = std::fabs(r - want) + (r < e.idleRpm * 1.15f ? 3000.0f : 0.0f);
        if (err < bestErr) { bestErr = err; best = g; }
    }
    return best;
}

// -------------------------------------------------------------- gears -------
void Powertrain::requestShift(int delta, bool timed) {
    if (m_shiftTimer > 0.0f) return;
    // Reverse, neutral and the forward gears are one strip: -1, 0, 1, 2...
    int t = (int)clampf((float)(m_gear + delta), -1.0f, (float)m_spec.gearbox.gearCount);
    if (t == m_gear) return;

    if (timed && m_spec.gearbox.shiftTime > 0.0f) {
        m_pendingGear = t;
        m_shiftTimer  = m_spec.gearbox.shiftTime;
    } else {
        m_gear = m_pendingGear = t;
        m_holdTimer = m_spec.gearbox.shiftHold;
    }
}

void Powertrain::shiftUp()   { requestShift(+1, m_timedShift); }
void Powertrain::shiftDown() { requestShift(-1, m_timedShift); }

void Powertrain::selectGear(int g) {
    g = (int)clampf((float)g, -1.0f, (float)m_spec.gearbox.gearCount);
    if (g == m_gear || m_shiftTimer > 0.0f) return;
    // Going to or from neutral or reverse is instant; a gear to gear change on
    // an automatic goes through the shift timer like any other shift.
    if (m_timedShift && m_gear > 0 && g > 0 && m_spec.gearbox.shiftTime > 0.0f) {
        m_pendingGear = g;
        m_shiftTimer  = m_spec.gearbox.shiftTime;
    } else {
        m_gear = m_pendingGear = g;
    }
}

void Powertrain::advanceShift(float dt) {
    if (m_shiftTimer <= 0.0f) return;
    const float half = m_spec.gearbox.shiftTime * 0.5f;
    float prev = m_shiftTimer;
    m_shiftTimer -= dt;
    // The dog rings meet halfway through, the clutch comes back for the rest.
    if (prev > half && m_shiftTimer <= half) m_gear = m_pendingGear;
    if (m_shiftTimer <= 0.0f) {
        m_shiftTimer = 0.0f;
        m_gear = m_pendingGear;
        m_holdTimer = m_spec.gearbox.shiftHold;
    }
}

void Powertrain::autoShift(const DriveInput& in) {
    const GearboxSpec& gb = m_spec.gearbox;
    if (m_shiftTimer > 0.0f || m_holdTimer > 0.0f) return;
    if (!m_engine.running()) return;

    const float rpm   = m_engine.rpm();
    const float pedal = saturate(in.throttle);
    const float sport = saturate(pedal * 1.25f);

    // An automatic does not sit in N with the pedal down. That used to be
    // the caller's job (and -car / the chassis tests still do it), but a
    // driver who only knows throttle/brake expects Drive to engage itself.
    if (m_gear == 0 && gb.automatic && pedal > 0.08f) {
        selectGear(1);
        return;
    }
    if (m_gear <= 0) return;

    // Lift off and it short shifts; stand on it and it holds on to the limiter.
    float up   = lerpf(gb.upshiftRpm * 0.60f, gb.upshiftRpm, sport);
    float down = lerpf(gb.downshiftRpm, gb.upshiftRpm * gb.downshiftSport, sport);

    if (m_gear < gb.gearCount && rpm > up) { requestShift(+1, true); return; }

    if (m_gear > 1) {
        float after = rpm * gb.ratios[m_gear - 1] / std::max(gb.ratios[m_gear], 0.01f);
        if (after < m_spec.engine.limiterRpm * 0.95f) {
            if (rpm < down) { requestShift(-1, true); return; }
            // Kickdown: the pedal is buried and there is a lower gear that
            // would not bounce off the limiter.
            if (pedal > gb.kickdown && after < gb.upshiftRpm * 0.97f) {
                requestShift(-1, true);
                return;
            }
        }
    }
}

// ------------------------------------------------------------- clutch -------
float Powertrain::clutchEngagement(float dt, const DriveInput& in, float inputOmega) {
    if (m_spec.coupling == CouplingKind::Direct) { m_engage = 1.0f; return 1.0f; }

    const ClutchSpec& c = m_spec.clutch;
    const bool driverWorksIt = !m_spec.gearbox.automatic && !in.autoClutch;

    if (driverWorksIt) {
        // The pedal IS the clutch position, no lag of our own.
        float p = saturate(in.clutch);
        m_engage = 1.0f - smoothstep01(invlerp(c.bite, 1.0f, p));
        return m_engage;
    }

    float target;
    if (m_gear == 0) {
        target = 0.0f;
    } else if (m_shiftTimer > 0.0f && m_spec.gearbox.shiftTime > 0.0f) {
        // Out for the first half of the shift, progressively back in for the
        // second - that ramp is what the shift shunt feels like.
        float t = 1.0f - m_shiftTimer / m_spec.gearbox.shiftTime;
        target = t < 0.5f ? 0.0f : smoothstep01((t - 0.5f) * 2.0f);
    } else if (!m_engine.running()) {
        target = 0.0f;
    } else {
        const float idleW = rpmToRad(std::max(m_spec.engine.idleRpm, 200.0f));
        const float we    = m_engine.omega();
        const float pedal = saturate(in.throttle);
        // Coming to rest in gear: dip the clutch so the idle governor can
        // hold the crank instead of the locked driveline dragging it through
        // stallRpm. Coasting at speed (input still turning) stays locked.
        const bool stopping = std::fabs(inputOmega) < idleW * 0.62f &&
                              pedal < 0.08f && we < idleW * 1.45f;
        if (stopping) {
            target = 0.0f;
        } else if (std::fabs(we - inputOmega) < c.lockTol && we > idleW * 0.9f) {
            target = 1.0f;                      // already synced, just hold it
        } else {
            // Launch: take up only as much as the revs above idle can pay for,
            // and only as fast as the driver is asking for.
            float launchW = idleW + rpmToRad(c.launchRpm) * pedal;
            float head    = invlerp(idleW * 0.85f, std::max(launchW, idleW * 1.05f), we);
            target = saturate(head) * saturate(pedal * 4.0f);
        }
    }

    const float time = (target < m_engage && c.releaseTime > 0.0f) ? c.releaseTime
                                                                    : c.engageTime;
    m_engage = damp(m_engage, target, 1.0f / std::max(time, 0.01f), dt);
    return m_engage;
}

// ---------------------------------------------------- torque converter ------
float Powertrain::converterTorque(float pumpW, float turbineW, float& engineLoad) const {
    const ConverterSpec& c = m_spec.converter;
    if (pumpW < 1.0f && turbineW < 1.0f) { engineLoad = 0.0f; return 0.0f; }

    if (turbineW <= pumpW) {
        float sr = pumpW > 1.0f ? saturate(turbineW / pumpW) : 0.0f;
        float x  = saturate(sr / std::max(c.couplingSR, 0.05f));
        float TR = lerpf(c.stallRatio, 1.0f, x);
        // The capacity factor climbs with the speed ratio and runs away as the
        // turbine catches the pump - that is what stops a converter from
        // dragging the engine down once the car is up to speed, and it is why
        // cruising slip is a few percent rather than a few tens of percent.
        float s2 = sq(std::min(sr, 0.97f) / 0.98f);
        float K  = c.capacityK / std::pow(std::max(1.0f - s2, 1.0e-3f), 0.55f);
        float Tp = sq(radToRpm(pumpW) / std::max(K, 1.0f));
        engineLoad = Tp;
        return Tp * TR;
    }

    // Coasting: the turbine is driving the pump, which is what an automatic's
    // (fairly weak) engine braking comes from.
    float t = c.coastCoupling * (turbineW - pumpW);
    engineLoad = -t;
    return -t;
}

// ------------------------------------------------------------ per frame -----
const PowertrainOut& Powertrain::update(float dt, const DriveInput& in, const AxleState& axle) {
    const GearboxSpec& gb = m_spec.gearbox;
    dt = std::max(dt, 1.0e-5f);
    m_timedShift = gb.automatic || in.autoClutch;

    // ---- gear selection ----
    if (m_holdTimer > 0.0f) m_holdTimer -= dt;
    if (in.gearRequest != kGearKeep) selectGear(in.gearRequest);
    if (in.shiftUp)   shiftUp();
    if (in.shiftDown) shiftDown();
    if (gb.automatic) autoShift(in);
    advanceShift(dt);

    // ---- engine ----
    m_engine.setIgnition(in.ignition);
    if (in.starter) m_engine.crank();
    float pedal = saturate(in.throttle);
    if (m_shiftTimer > 0.0f) {
        // Whoever is working the clutch also lifts. A human on a manual box
        // does it themselves, so their gearbox gets no cut from us; anything
        // slipping its own clutch has to back off or the engine flares to the
        // limiter and re-engages with a bang.
        float cut = gb.automatic ? gb.shiftCut : (in.autoClutch ? 0.85f : 0.0f);
        pedal *= (1.0f - saturate(cut));
    }
    m_engine.prepare(dt, pedal);

    const float g   = totalRatio();
    const float we  = m_engine.omega();
    const float win = axle.omega * g;
    const float engage = clutchEngagement(dt, in, win);

    float toShaft = 0.0f;       // torque delivered to the gearbox input
    float slipPow = 0.0f;
    bool  locked  = false;

    if (g == 0.0f) {
        m_engine.integrate(dt, 0.0f);               // neutral: free crank
    } else {
        // Everything reflected to the gearbox input shaft.
        const float Je  = std::max(m_engine.inertia(), 1.0e-4f);
        const float Jin = std::max(gb.inertia + axle.inertia / (g * g), 1.0e-4f);
        const float Te  = m_engine.crankTorque();
        const float Tin = axle.load / g;
        const float dw  = we - win;

        // The torque through the coupling that pulls the two shafts together.
        // With no slip left it collapses to the textbook lock torque
        // (Te*Jin - Tin*Je) / (Je + Jin).
        //
        // Slip is pulled out over ~1/kSync seconds rather than inside a single
        // step. The axle inertia we are handed is the one the wheels show once
        // the tyres have taken up the load, but over one step a wheel answers a
        // torque step far faster than that - sync in one step off that estimate
        // and the driveline rings. Anything slower than a step is a no-op.
        const float kSync = std::min(1.0f / dt, 60.0f);
        const float Teq = (dw * kSync + Te / Je - Tin / Jin) / (1.0f / Je + 1.0f / Jin);

        if (m_spec.coupling == CouplingKind::Converter) {
            float engineLoad = 0.0f;
            float turbine = converterTorque(we, win, engineLoad);

            float sr = we > 1.0f ? saturate(win / we) : 0.0f;
            bool  canLock = m_gear >= m_spec.converter.lockupMinGear &&
                            m_shiftTimer <= 0.0f && sr > m_spec.converter.lockupSR &&
                            pedal < m_spec.converter.lockupPedal && m_engine.running() &&
                            m_engine.rpm() >= m_spec.converter.lockupMinRpm;
            m_lockup = damp(m_lockup, canLock ? 1.0f : 0.0f,
                            1.0f / std::max(m_spec.converter.lockupTime, 0.01f), dt);

            float capL = m_spec.converter.lockupCapacity * m_spec.engine.peakTorque * m_lockup;
            float TcL  = clampf(Teq, -capL, capL);

            float crankLoad = lerpf(engineLoad, TcL, m_lockup);
            toShaft = lerpf(turbine, TcL, m_lockup);
            m_engine.integrate(dt, crankLoad);
            locked  = m_lockup > 0.9f && std::fabs(Teq) <= capL;
            slipPow = std::fabs(dw) * std::fabs(crankLoad) * (1.0f - m_lockup);
            m_out.clutchTorque = crankLoad;
        } else {
            float cap = (m_spec.coupling == CouplingKind::Direct)
                      ? 1.0e6f
                      : m_spec.clutch.capacity * m_spec.engine.peakTorque * engage * engage;
            float Tc = clampf(Teq, -cap, cap);
            locked  = std::fabs(Teq) <= cap;
            slipPow = locked ? 0.0f : std::fabs(dw) * std::fabs(Tc);
            m_engine.integrate(dt, Tc);
            toShaft = Tc;
            m_out.clutchTorque = Tc;
        }
    }

    // Driveline losses. They are taken off the magnitude in both directions:
    // some of the engine braking never reaches the road either.
    float axleTorque = toShaft * g * gb.efficiency;

    m_out.axleTorque   = axleTorque;
    switch (m_spec.layout) {
    case DriveLayout::RWD: m_out.rearTorque = axleTorque; m_out.frontTorque = 0.0f; break;
    case DriveLayout::FWD: m_out.frontTorque = axleTorque; m_out.rearTorque = 0.0f; break;
    case DriveLayout::AWD:
        m_out.frontTorque = axleTorque * m_spec.frontSplit;
        m_out.rearTorque  = axleTorque * (1.0f - m_spec.frontSplit);
        break;
    }

    m_out.engineRpm    = m_engine.rpm();
    m_out.engineTorque = m_engine.crankTorque();
    m_out.clutchSlip   = we - win;
    m_out.slipPower    = slipPow;
    m_out.engagement   = engage;
    m_out.lockup       = m_lockup;
    m_out.ratio        = g;
    m_out.boostBar     = m_engine.boostBar();
    m_out.gear         = m_gear;
    m_out.shifting     = m_shiftTimer > 0.0f;
    m_out.locked       = locked && g != 0.0f;
    m_out.stalled      = in.ignition && !m_engine.running() && !m_engine.cranking();
    return m_out;
}

void Powertrain::splitFront(float axleTorque, float wl, float wr, float& l, float& r) const {
    diffSplit(m_spec.frontDiff, axleTorque, wl, wr, l, r);
}

void Powertrain::splitRear(float axleTorque, float wl, float wr, float& l, float& r) const {
    diffSplit(m_spec.rearDiff, axleTorque, wl, wr, l, r);
}

// ================================ TestCar ===================================
void TestCar::init(CarKind k) {
    TestCarSetup s;
    switch (k) {
    case CarKind::Hatchback:
        s.mass = 1120.0f; s.wheelRadius = 0.305f; s.wheelInertia = 0.75f;
        s.drivenWeight = 0.62f; s.mu = 0.98f; s.dragArea = 0.66f;
        s.brakeTorque = 2400.0f;
        break;
    case CarKind::HotHatch:
        s.mass = 1420.0f; s.mu = 1.10f; s.brakeTorque = 3000.0f;
        break;
    case CarKind::Sports:
        s.mass = 1180.0f; s.wheelRadius = 0.32f; s.wheelInertia = 1.00f;
        s.drivenWeight = 0.59f; s.mu = 1.25f; s.dragArea = 0.70f;
        s.brakeTorque = 3400.0f;
        break;
    case CarKind::Muscle:
        s.mass = 1760.0f; s.wheelRadius = 0.35f; s.wheelInertia = 1.30f;
        s.drivenWeight = 0.53f; s.mu = 1.05f; s.dragArea = 0.78f;
        s.brakeTorque = 3600.0f;
        break;
    case CarKind::Rally:
        s.mass = 1300.0f; s.drivenWheels = 4; s.drivenWeight = 1.0f;
        s.mu = 1.20f; s.dragArea = 0.80f; s.brakeTorque = 3800.0f;
        break;
    case CarKind::Van:
        s.mass = 2100.0f; s.wheelRadius = 0.34f; s.wheelInertia = 1.40f;
        s.drivenWeight = 0.58f; s.mu = 0.95f; s.dragArea = 1.30f;
        s.rollResist = 0.018f; s.brakeTorque = 3400.0f;
        break;
    case CarKind::EV:
        s.mass = 1900.0f; s.wheelRadius = 0.34f; s.wheelInertia = 1.20f;
        s.drivenWheels = 4; s.drivenWeight = 1.0f;
        s.mu = 1.05f; s.dragArea = 0.58f; s.brakeTorque = 3600.0f;
        break;
    case CarKind::Sedan:
        s.mass = 1430.0f; s.drivenWeight = 0.60f; s.dragArea = 0.64f;
        break;
    case CarKind::Executive:
        s.mass = 1820.0f; s.wheelRadius = 0.345f; s.wheelInertia = 1.35f;
        s.drivenWeight = 0.48f; s.dragArea = 0.62f; s.brakeTorque = 3800.0f;
        break;
    case CarKind::Estate:
        s.mass = 1530.0f; s.drivenWeight = 0.57f; s.dragArea = 0.66f;
        s.brakeTorque = 3000.0f;
        break;
    case CarKind::SUV:
        s.mass = 1920.0f; s.wheelRadius = 0.37f; s.wheelInertia = 1.70f;
        s.drivenWheels = 4; s.drivenWeight = 1.0f;
        s.mu = 0.98f; s.dragArea = 0.92f; s.brakeTorque = 3800.0f;
        break;
    case CarKind::Pickup:
        s.mass = 2200.0f; s.wheelRadius = 0.385f; s.wheelInertia = 2.00f;
        s.drivenWeight = 0.41f; s.mu = 0.93f; s.dragArea = 1.15f;
        s.brakeTorque = 4000.0f;
        break;
    case CarKind::Taxi:
        s.mass = 1480.0f; s.drivenWeight = 0.59f; s.mu = 0.98f; s.dragArea = 0.70f;
        break;
    case CarKind::Police:
        s.mass = 1680.0f; s.wheelInertia = 1.10f;
        s.drivenWheels = 4; s.drivenWeight = 1.0f;
        s.mu = 1.12f; s.dragArea = 0.72f; s.brakeTorque = 4200.0f;
        break;
    case CarKind::Minibus:
        s.mass = 2850.0f; s.wheelRadius = 0.35f; s.wheelInertia = 1.60f;
        s.drivenWeight = 0.48f; s.mu = 0.85f; s.dragArea = 1.75f;
        s.rollResist = 0.018f; s.brakeTorque = 4600.0f;
        break;
    case CarKind::BoxTruck:
        s.mass = 4200.0f; s.wheelRadius = 0.385f; s.wheelInertia = 3.20f;
        s.drivenWeight = 0.56f; s.mu = 0.80f; s.dragArea = 3.40f;
        s.rollResist = 0.016f; s.brakeTorque = 7000.0f;
        break;
    default: break;
    }
    init(carSpec(k), s);
}

void TestCar::init(const PowertrainSpec& p, const TestCarSetup& s, bool running) {
    setup = s;
    m_pt.init(p, running);
    m_v = m_w = m_slip = m_fx = 0.0f;
}

void TestCar::update(float dt, const DriveInput& in, float brake, float grip) {
    // A light wheel on a stiff tyre wants a short step. Rather than make the
    // answer depend on the frame rate, chop anything long into sub steps - the
    // same thing a real chassis would do with its fixed physics tick.
    const float maxStep = 1.0f / 200.0f;
    int steps = (int)std::ceil(std::max(dt, 1.0e-5f) / maxStep);
    steps = std::min(steps, 16);
    float sub = dt / (float)steps;
    DriveInput once = in;
    for (int i = 0; i < steps; ++i) {
        step(sub, once, brake, grip);
        // Edge triggered inputs must not fire once per sub step.
        once.shiftUp = once.shiftDown = false;
        once.starter = false;
        once.gearRequest = kGearKeep;
    }
}

void TestCar::step(float dt, const DriveInput& in, float brake, float grip) {
    dt = std::max(dt, 1.0e-5f);
    const float r = std::max(setup.wheelRadius, 0.05f);
    const float g = 9.81f;
    brake = saturate(brake);

    // ---- tyre ----
    // Slip ratio against a floor speed so it stays finite at a standstill.
    float ref  = std::max(std::fabs(m_v), 1.2f);
    m_slip = (m_w * r - m_v) / ref;
    float load = setup.mass * g * setup.drivenWeight;
    float mu   = setup.mu * std::max(grip, 0.05f);
    // Magic formula shaped: peaks near 17% slip, tails off to ~0.8 of peak
    // once the tyre is properly spinning.
    const float B = 10.0f, C = 1.50f;
    float bk    = B * m_slip;
    float shape = std::sin(C * std::atan(bk));
    m_fx = mu * load * clampf(shape, -1.0f, 1.0f);

    // How hard the tyre fights a change in wheel speed, Nm per rad/s. Near zero
    // slip this is enormous, and a light wheel would blow through the whole
    // useful slip range inside one step - so the wheel is integrated
    // semi-implicitly below instead of ringing. Past the peak the tyre gives
    // way, the derivative goes negative and the damping is simply dropped:
    // that is wheelspin, and it is supposed to run away.
    float dShape = C * B * std::cos(C * std::atan(bk)) / (1.0f + bk * bk);
    float tyreK  = std::max(mu * load * dShape, 0.0f) * (r / ref) * r;

    // ---- what the powertrain sees ----
    float bt        = setup.brakeTorque * brake;
    float brakeSign = -clampf(m_w * 2.0f, -1.0f, 1.0f);   // fades out at rest
    float brakeDriven = bt * setup.drivenWeight * brakeSign;

    AxleState ax;
    ax.omega   = m_w;
    ax.inertia = std::max(setup.wheelInertia * setup.drivenWheels, 0.05f);
    ax.load    = -m_fx * r + brakeDriven;   // the car's mass, via the tyre

    const PowertrainOut& o = m_pt.update(dt, in, ax);

    // ---- integrate ----
    // The wheel carries only its own inertia, exactly what we told the clutch
    // solver: the mass of the car reaches it through the tyre force, not
    // through the axle. (Putting m r^2 in both places is the classic way to
    // halve your own acceleration.) The tyre's own stiffness is folded into the
    // denominator, which is what an implicit step would have done with it.
    // The brake gets the same treatment inside its own sign ramp, or a hard
    // stop would hammer the wheel back and forth across zero every step.
    float brakeK = (std::fabs(m_w) < 0.5f) ? bt * setup.drivenWeight * 2.0f : 0.0f;
    m_w += (o.axleTorque + ax.load) / (ax.inertia + (tyreK + brakeK) * dt) * dt;

    float drag = 0.5f * 1.225f * setup.dragArea * m_v * std::fabs(m_v);
    float roll = setup.rollResist * setup.mass * g * clampf(m_v * 2.0f, -1.0f, 1.0f);
    float freeBrake = bt * (1.0f - setup.drivenWeight) / r *
                      clampf(m_v * 2.0f, -1.0f, 1.0f);
    m_v += (m_fx - drag - roll - freeBrake) / setup.mass * dt;

    // Stop cleanly instead of creeping backwards on the brakes.
    if (brake > 0.5f && saturate(in.throttle) < 0.05f && std::fabs(m_v) < 0.05f) {
        m_v = 0.0f;
        if (o.ratio == 0.0f || !o.locked) m_w = damp(m_w, 0.0f, 20.0f, dt);
    }
}

} // namespace pm
