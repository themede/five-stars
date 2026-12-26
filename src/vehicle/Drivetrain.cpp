#include "Drivetrain.h"
#include "Fleet.h"
#include <algorithm>
#include <initializer_list>

namespace pm {

// --------------------------------------------------------- gearbox specs ----
static void setRatios(GearboxSpec& g, std::initializer_list<float> r) {
    int i = 0;
    for (float v : r) { if (i <= kMaxGears) g.ratios[i] = v; ++i; }
    for (; i <= kMaxGears; ++i) g.ratios[i] = 0.0f;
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

    default: break;
    }
    return g;
}

// ------------------------------------------------------------- car specs ----
const char* carName(CarKind k) {
    static const char* names[] = { "Hatchback", "HotHatch", "Sports", "Muscle",
                                   "Rally", "Van", "EV", "Sedan", "Wagon", "SUV",
                                   "Box Truck", "City Bus" };
    static_assert(sizeof(names)/sizeof(names[0]) == kOriginalCars);
    if(const auto* v=fleetVariant(k)) return v->name;
    int i = (int)k;
    return (i >= 0 && i < kOriginalCars) ? names[i] : "?";
}

namespace {
// The engine a car of the fleet has instead of its base's.
struct OwnEngine { CarKind kind; const char* name; int cylinders; EngineLayout layout; float limiter; bool breathes; float pop; };     // pop: how gladly it spits on the overrun
constexpr OwnEngine kOwnEngines[] = {
    { CarKind::Vortice,  "6.5 V12 hybrid",        12, EngineLayout::V,       8700.f, true, 0.8f },
    { CarKind::Arco,     "6.5 V12",               12, EngineLayout::V,       8350.f, true, 0.9f },
    { CarKind::Cuneo,    "5.2 V12",               12, EngineLayout::V,       7300.f, true, 0.8f },
    { CarKind::Saetta,   "5.2 V10",               10, EngineLayout::V,       8500.f, true, 0.8f },
    { CarKind::Tempesta, "5.2 V10",               10, EngineLayout::V,       8700.f, true, 1.0f },
    { CarKind::Riviera,  "4.9 flat 12",           12, EngineLayout::V,       7300.f, true, 0.4f },
    { CarKind::Fiamma,   "6.5 V12",               12, EngineLayout::V,      10200.f, true, 0.9f },
    { CarKind::Meridian, "4.0 V8 twin turbo",      8, EngineLayout::V,       8300.f, false, 1.2f },
    { CarKind::Monarque, "8.0 W16, four turbos",  16, EngineLayout::V,       6900.f, false, 0.5f },
    { CarKind::Luft75,   "3.3 flat six turbo",     6, EngineLayout::V,       6900.f, false, 0.9f },
    { CarKind::Falke,    "4.0 V8 twin turbo",      8, EngineLayout::CrossV8, 7200.f, false, 1.4f },
    { CarKind::Stallion, "5.0 V8",                 8, EngineLayout::CrossV8, 7400.f, true, 0.9f },
    { CarKind::Comet,    "7.0 V8",                 8, EngineLayout::CrossV8, 5900.f, true, 0.7f },
    { CarKind::Kairo,    "1.3 twin rotor turbo",   6, EngineLayout::Inline,  8300.f, false, 2.0f },
    { CarKind::Shiden,   "2.6 straight six turbo", 6, EngineLayout::Inline,  7600.f, false, 1.2f },
    { CarKind::Sora,     "3.0 V6",                 6, EngineLayout::V,       8200.f, true, 0.4f },
    { CarKind::Regent,   "6.7 V12",    12, EngineLayout::V,       5950.f, true, 0.0f },
};
// The same power at other revs: the gears are changed with them, so the car pulls and
// tops out as it did, and only the driver's right foot and ear know the difference. One
// that breathes by itself answers at once, and has to be wound up instead: its best pull
// comes late.
void giveEngine(PowertrainSpec& p, const OwnEngine& o) {
    EngineSpec& e = p.engine;
    const float r = o.limiter / e.limiterRpm;
    e.name = o.name; e.cylinders = o.cylinders; e.layout = o.layout; e.overrunPop = o.pop;
    if (o.breathes && e.boostMax > 0) {
        const float was = e.peakPowerRpm;
        e.peakTorqueRpm = .70f * e.limiterRpm; e.peakPowerRpm = .93f * e.limiterRpm;
        e.peakTorque *= (1 + e.boostMax * e.boostTorque) * was / e.peakPowerRpm; e.boostMax = 0;     // the curve is as full there as it was
    }
    for (float* v : { &e.peakTorqueRpm, &e.peakPowerRpm, &e.redlineRpm, &e.limiterRpm, &e.spoolRpm, &e.spoolFullRpm, &e.cutResume }) *v *= r;
    for (float* v : { &e.peakTorque, &e.frictionNm, &e.pumpingNm }) *v /= r;
    e.frictionPerRad /= r * r; e.inertia /= r * r;
    p.gearbox.finalDrive *= r; p.gearbox.upshiftRpm *= r;
    p.gearbox.downshiftRpm = std::max(p.gearbox.downshiftRpm * r, 1.3f * e.idleRpm);
}
}

PowertrainSpec carSpec(CarKind k) {
    if(const auto* v=fleetVariant(k)) {
        PowertrainSpec p=carSpec(k==CarKind::Regent ? CarKind::Muscle : v->base);
        p.engine.peakTorque*=v->torqueScale;
        if(v->frontSplit>0) {
            p.layout=DriveLayout::AWD;
            p.frontSplit=v->frontSplit;
            p.frontDiff.kind=DiffKind::LSD;
        }
        if(v->base==CarKind::Sports && v->torqueScale>1.05f) {
            p.gearbox=gearboxSpec(GearboxKind::DSG7);
            p.gearbox.finalDrive=3.46f/v->torqueScale+.56f;
        }
        for(const OwnEngine& o:kOwnEngines) if(o.kind==k) giveEngine(p,o);
        return p;
    }
    PowertrainSpec p;
    switch (k) {
    case CarKind::Hatchback:
        p.engine  = engineSpec(EngineKind::InlineFour);
        p.gearbox = gearboxSpec(GearboxKind::Manual6);
        p.layout  = DriveLayout::FWD;
        break;

    case CarKind::HotHatch:
        p.engine  = engineSpec(EngineKind::HotHatch);
        p.engine.overrunPop = 1.0f;
        p.gearbox = gearboxSpec(GearboxKind::DSG7);
        p.layout  = DriveLayout::FWD;
        p.frontDiff.kind = DiffKind::LSD;
        break;

    case CarKind::Sports:
        p.engine  = engineSpec(EngineKind::V6Turbo);
        p.engine.overrunPop = 0.9f;
        p.gearbox = gearboxSpec(GearboxKind::Manual6);
        p.gearbox.finalDrive = 3.55f;
        p.layout  = DriveLayout::RWD;
        p.rearDiff.kind = DiffKind::LSD;
        p.rearDiff.powerLock = 0.45f;
        p.clutch.capacity = 1.7f;
        break;

    case CarKind::Muscle:
        p.engine   = engineSpec(EngineKind::V8Muscle);
        p.gearbox  = gearboxSpec(GearboxKind::Auto8);
        p.layout   = DriveLayout::RWD;
        p.coupling = CouplingKind::Converter;
        p.rearDiff.kind = DiffKind::LSD;
        break;

    case CarKind::Rally:
        p.engine  = engineSpec(EngineKind::HotHatch);
        p.engine.name = "2.0 turbo, anti lag";
        p.engine.boostMax = 1.45f; p.engine.spoolTime = 0.28f;
        p.engine.antiLag = 1.0f; p.engine.overrunPop = 2.6f;
        p.engine.limiterRpm = 7200.0f; p.engine.redlineRpm = 7000.0f;
        p.gearbox = gearboxSpec(GearboxKind::Close6);
        p.layout  = DriveLayout::AWD;
        p.frontSplit = 0.40f;
        p.frontDiff.kind = DiffKind::LSD;
        p.rearDiff.kind  = DiffKind::Locked;
        p.clutch.capacity = 2.0f; p.clutch.engageTime = 0.12f;
        break;

    case CarKind::Van:
        p.engine  = engineSpec(EngineKind::Diesel);
        p.gearbox = gearboxSpec(GearboxKind::Manual6);
        p.gearbox.finalDrive = 4.40f;
        p.layout  = DriveLayout::FWD;
        p.clutch.capacity = 1.8f;
        break;

    case CarKind::BoxTruck:
    case CarKind::CityBus: {
        const bool bus=k==CarKind::CityBus;
        p.engine=engineSpec(EngineKind::Diesel);
        p.engine.name=bus?"Transit diesel":"Delivery diesel";
        p.engine.peakTorque=bus?428.f:344.f;
        p.engine.throttleLag=bus?3.45f:5.20f;
        p.engine.inertia=bus?.61f:.46f;
        p.gearbox=gearboxSpec(GearboxKind::Auto8);
        p.gearbox.finalDrive=bus?6.10f:5.25f;
        p.gearbox.upshiftRpm=bus?3500.f:3850.f;
        p.gearbox.downshiftRpm=1350.f;
        p.coupling=CouplingKind::Converter;
        p.layout=DriveLayout::RWD;
        p.rearDiff.kind=DiffKind::LSD;
        break;
    }
    case CarKind::Sedan:
    case CarKind::SUV:
        p.engine = engineSpec(k == CarKind::SUV ? EngineKind::Diesel : EngineKind::InlineFour);
        p.gearbox = gearboxSpec(GearboxKind::Auto8);
        p.coupling = CouplingKind::Converter;
        p.layout = k == CarKind::SUV ? DriveLayout::AWD : DriveLayout::FWD;
        p.engine.overrunPop = 0.0f;              // both are quiet people's cars
        if (k == CarKind::SUV) {
            p.gearbox.finalDrive = 3.85f;
            p.gearbox.upshiftRpm = 4050.f;
            p.gearbox.downshiftRpm = 1300.f;
            p.frontSplit = 0.45f;
            p.rearDiff.kind = DiffKind::LSD;
        }
        break;

    case CarKind::Wagon:
        p.engine = engineSpec(EngineKind::HotHatch);
        p.engine.overrunPop = 1.1f;
        p.gearbox = gearboxSpec(GearboxKind::DSG7);
        p.layout = DriveLayout::AWD;
        p.frontSplit = 0.6f;
        break;

    case CarKind::EV:
        p.engine   = engineSpec(EngineKind::Electric);
        p.gearbox  = gearboxSpec(GearboxKind::Single);
        p.layout   = DriveLayout::AWD;
        p.coupling = CouplingKind::Direct;
        p.frontSplit = 0.45f;
        break;

    default: break;
    }
    return p;
}

// ----------------------------------------------------------- motorcycles ----
PowertrainSpec motorPowertrain(const MotorDrive& m) {
    PowertrainSpec p;
    EngineSpec& e = p.engine;
    e = engineSpec(EngineKind::Motorcycle);    // a 600 four; the rest goes by the size
    const float size = m.litres / 0.6f;
    e.name = "motorcycle engine";
    e.cylinders = m.cylinders; e.layout = m.layout;
    e.peakTorque = m.torque;
    e.peakTorqueRpm = m.torqueRpm; e.peakPowerRpm = m.powerRpm;
    e.limiterRpm = m.limiterRpm; e.redlineRpm = 0.96f * m.limiterRpm;
    e.idleRpm = clampf(0.1f * m.limiterRpm, 900.0f, 1400.0f);
    e.stallRpm = 0.46f * e.idleRpm;
    e.starterRpm = 0.63f * e.idleRpm; e.starterTorque *= size;
    // A few big pistons need a heavier wheel to get from one stroke to the next.
    // The kind's own crank is a car's idea of a light one: in first gear it would
    // weigh as much as the rider. A 600's whole turning mass is 0.014 kg m^2.
    e.inertia = 0.014f * size * std::sqrt(m.litres / (float)std::max(m.cylinders, 1) / 0.15f);
    e.frictionNm *= size; e.pumpingNm *= size; e.idleFlow *= size;
    e.frictionPerRad *= size;
    // The plate's torque is what leaves the crank, its own losses come on top.
    // A big twin is out of breath well before its limiter, the others are not.
    const float top = m.layout == EngineLayout::VTwin ? 0.86f : 0.93f, end = m.layout == EngineLayout::VTwin ? 0.68f : 0.80f;
    auto loss = [&](float rpm) { return e.frictionNm + e.frictionPerRad * rpmToRad(rpm); };
    e.peakTorque = m.torque + loss(m.torqueRpm);
    auto at = [&](float rpm, float share) { e.curve.pts.push_back({ rpm, (share * m.torque + loss(rpm)) / e.peakTorque }); };
    at(0.0f, 0.36f);
    at(e.idleRpm, 0.55f);
    at(lerpf(e.idleRpm, m.torqueRpm, 0.55f), 0.88f);
    at(m.torqueRpm, 1.0f);
    at(m.powerRpm, top);
    at(m.limiterRpm, end);
    at(1.14f * m.limiterRpm, 0.35f);

    GearboxSpec& g = p.gearbox;
    g = gearboxSpec(GearboxKind::Bike6);
    g.name = "motorcycle box";
    g.gearCount = std::min(std::max(m.gears, 1), kMaxGears);
    for (int i = 0; i <= kMaxGears; ++i) g.ratios[i] = 0.0f;
    // Even steps of road speed per rpm: the ratios run evenly the other way up.
    for (int i = 1; i <= g.gearCount; ++i) {
        const float t = (float)(i - 1) / (float)std::max(g.gearCount - 1, 1);
        g.ratios[i] = 1.0f / lerpf(1.0f / m.firstGear, 1.0f / m.topGear, t);
    }
    g.finalDrive = m.finalDrive;
    g.variatorRpm = m.variatorRpm; g.variatorTop = m.variatorTop;
    if (g.variatorRpm > 0.0f) {                // a belt slips and warms, and its clutch grips late
        g.efficiency = 0.84f;
        p.clutch.launchRpm = 0.55f * g.variatorRpm - 0.5f * e.idleRpm;
    } else {
        p.clutch.capacity = 1.25f;             // four fingers: it slips before the front comes up
        p.clutch.launchRpm = std::max(0.62f * m.torqueRpm - e.idleRpm, 0.8f * e.idleRpm);   // pulled away on it, as it is done
    }
    p.layout = DriveLayout::RWD;
    p.rearDiff.kind = DiffKind::Locked;        // one wheel
    return p;
}

// ------------------------------------------------------ trucks and buses ----
DieselDrive dieselDrive(DieselKind k) {
    DieselDrive d;
    switch (k) {
    case DieselKind::Light:
        d.litres = 4.6f; d.torque = 700.0f; d.torqueFrom = 1200.0f; d.torqueTo = 1700.0f;
        d.powerKW = 140.0f; d.ratedRpm = 2400.0f; d.engineBrakeKW = 75.0f;
        d.gears = 6; d.firstGear = 6.37f; d.topGear = 0.78f; d.finalDrive = 3.90f;
        break;
    case DieselKind::Medium:
        d.litres = 9.0f; d.torque = 1600.0f; d.torqueFrom = 1050.0f; d.torqueTo = 1450.0f;
        d.powerKW = 250.0f; d.ratedRpm = 1900.0f; d.engineBrakeKW = 240.0f;
        d.gears = 9; d.firstGear = 12.7f; d.topGear = 1.0f; d.finalDrive = 3.08f;
        break;
    case DieselKind::Bus:
        d.litres = 7.7f; d.torque = 1200.0f; d.torqueFrom = 1100.0f; d.torqueTo = 1600.0f;
        d.powerKW = 220.0f; d.ratedRpm = 2200.0f; d.engineBrakeKW = 200.0f;
        d.gears = 6; d.firstGear = 3.36f; d.topGear = 0.62f; d.finalDrive = 6.20f;
        d.converter = true;
        break;
    default:
        d.litres = 12.8f; d.torque = 2300.0f; d.torqueFrom = 900.0f; d.torqueTo = 1400.0f;
        d.powerKW = 345.0f; d.ratedRpm = 1800.0f; d.engineBrakeKW = 375.0f;
        d.gears = 12; d.firstGear = 14.94f; d.topGear = 1.0f; d.finalDrive = 2.64f;
        break;
    }
    return d;
}

PowertrainSpec dieselPowertrain(const DieselDrive& d) {
    PowertrainSpec p;
    EngineSpec& e = p.engine;
    e = engineSpec(EngineKind::Diesel);
    e.name = "truck diesel";
    e.idleRpm = d.ratedRpm > 2100.0f ? 700.0f : 600.0f;
    e.stallRpm = 0.42f * e.idleRpm;
    e.peakTorqueRpm = 0.5f * (d.torqueFrom + d.torqueTo);
    e.peakPowerRpm = d.ratedRpm;
    e.redlineRpm = 1.25f * d.ratedRpm;
    e.limiterRpm = 1.15f * d.ratedRpm;
    e.cutResume = 60.0f;
    e.cylinders = d.litres > 6.0f ? 6 : 4;
    e.inertia = 0.27f * d.litres;              // a long stroke and a 430 mm flywheel
    e.frictionNm = 7.0f * d.litres;
    e.frictionPerRad = 0.055f * d.litres;
    e.pumpingNm = 5.0f * d.litres;
    e.throttleLag = 7.0f;
    e.starterTorque = 90.0f * d.litres; e.starterRpm = 260.0f; e.crankTime = 0.7f;
    e.idleFlow = 0.00005f * d.litres;
    e.hotTorque = 1.0f;                        // its radiator is sized for full load all day
    e.brakeTorque = d.engineBrakeKW * 1000.0f / rpmToRad(1.25f * d.ratedRpm);
    // Half of what it makes is boost, and the turbine is awake from idle.
    e.boostMax = 2.0f; e.boostTorque = 0.5f;
    e.spoolRpm = 0.75f * e.idleRpm; e.spoolFullRpm = d.torqueFrom;
    // A big rotor: slow to wake and slow to die, so most of the boost is still
    // there when the next gear is in.
    e.spoolTime = 0.45f; e.blowoffTime = 0.90f;
    // The plate's torque is what leaves the crank: its own losses come on top.
    const float half = 1.0f + e.boostMax * e.boostTorque;
    e.peakTorque = d.torque / half;
    auto at = [&](float rpm, float net) {
        const float w = rpmToRad(rpm);
        const float turbo = 1.0f + e.boostMax * e.boostTorque * invlerp(e.spoolRpm, e.spoolFullRpm, rpm);
        e.curve.pts.push_back({ rpm, (net + e.frictionNm + e.frictionPerRad * w) / (e.peakTorque * turbo) });
    };
    at(0.0f, 0.25f * d.torque);
    at(e.idleRpm, 0.55f * d.torque);
    at(d.torqueFrom, d.torque);
    at(d.torqueTo, d.torque);
    for (int i = 1; i <= 4; ++i) {
        const float rpm = lerpf(d.torqueTo, d.ratedRpm, 0.25f * (float)i);
        at(rpm, std::min(d.torque, d.powerKW * 1000.0f / rpmToRad(rpm)));
    }
    at(1.15f * d.ratedRpm, 0.35f * d.torque);

    GearboxSpec& g = p.gearbox;
    g.name = d.converter ? "bus automatic" : "automated truck box";
    g.gearCount = std::min(std::max(d.gears, 1), kMaxGears);
    for (int i = 0; i <= kMaxGears; ++i) g.ratios[i] = 0.0f;
    for (int i = 1; i <= g.gearCount; ++i)
        g.ratios[i] = d.firstGear * std::pow(d.topGear / d.firstGear, (float)(i - 1) / (float)std::max(g.gearCount - 1, 1));
    g.reverse = 0.92f * d.firstGear;
    g.finalDrive = d.finalDrive;
    g.efficiency = 0.94f;                      // 0.97 in the box, 0.97 in the axle
    g.inertia = 0.012f * d.litres;
    g.automatic = true;
    g.upshiftRpm = 0.97f * d.ratedRpm;
    g.kickdown = 2.0f;                         // the downshift line follows the pedal already
    p.layout = DriveLayout::RWD;
    if (d.converter) {
        p.coupling = CouplingKind::Converter;
        g.shiftTime = 0.40f; g.shiftCut = 0.30f; g.shiftHold = 0.8f;
        g.downshiftRpm = 1.25f * e.idleRpm;
        p.converter.stallRatio = 1.90f;
        p.converter.capacityK = 0.68f * d.ratedRpm / std::sqrt(d.torque);
        p.converter.coastCoupling = 0.012f * d.torque;
        p.converter.lockupMinGear = 1;
        p.converter.lockupPedal = 1.1f;        // it locks as soon as the bus rolls and stays so
    } else {
        p.coupling = CouplingKind::Clutch;
        g.skips = true;
        g.shiftTime = 0.65f; g.shiftCut = 0.95f; g.shiftHold = 0.35f;
        g.downshiftRpm = 1.38f * e.idleRpm;
        p.clutch.capacity = 1.45f * half;
        p.clutch.launchRpm = 0.55f * e.idleRpm;
        p.clutch.engageTime = 0.22f;
    }
    p.interAxle.kind = DiffKind::LSD;          // drivers lock it when it slips: this does it for them
    p.interAxle.preload = 0.1f * d.torque;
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
    m_axleOmega = m_rpmWas = m_rpmRate = m_hillTimer = 0.0f;
    m_sinceUp = 10.0f;
    m_variatorLow = s.gearbox.ratios[1];
}

void Powertrain::retune(const PowertrainSpec& s) {
    m_spec = s;
    m_engine.retune(s.engine);
    m_timedShift = s.gearbox.automatic;
    m_variatorLow = s.gearbox.ratios[1];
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
    // An engine brake is strongest near the redline: with the lever right down
    // the box finds the lowest gear that stays under it.
    if (in.engineBrake > 0.8f && pedal < 0.05f && m_spec.engine.brakeTorque > 0.0f) {
        const float top = m_spec.engine.redlineRpm;
        int to = m_gear;
        if (engineRpmAt(m_axleOmega, m_gear) > 0.97f * top) to = std::min(m_gear + 1, gb.gearCount);
        else while (to > 1 && engineRpmAt(m_axleOmega, to - 1) < 0.88f * top) --to;
        if (to != m_gear) requestShift(to - m_gear, true);
        return;
    }
    if (gb.skips) { pickGear(pedal); return; }

    // Lift off and it short shifts; stand on it and it holds on to the limiter.
    float up   = lerpf(gb.upshiftRpm * 0.60f, gb.upshiftRpm, sport);
    float down = lerpf(gb.downshiftRpm, gb.upshiftRpm * 0.70f, sport);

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

// The gear by what the wheels are doing, not by the crank: at rest with the
// clutch out the crank idles and says nothing.
void Powertrain::pickGear(float pedal) {
    const GearboxSpec& gb = m_spec.gearbox;
    const float sport = saturate(pedal * 1.25f);
    const float rpm = engineRpmAt(m_axleOmega, m_gear);
    const float up   = lerpf(0.62f * gb.upshiftRpm, gb.upshiftRpm, sport);
    const float down = lerpf(gb.downshiftRpm, 0.62f * gb.upshiftRpm, sport);
    int to = m_gear;
    if (rpm > up && m_gear < gb.gearCount) {
        // Revs that climb fast are a light load or a steep ratio: the gear
        // between would last less than the change into it.
        to = m_gear + (m_rpmRate > 500.0f ? 3 : m_rpmRate > 130.0f ? 2 : 1);
        to = std::min(to, gb.gearCount);
        while (to > m_gear + 1 && engineRpmAt(m_axleOmega, to) < 1.08f * down) --to;
    } else if (rpm < down && m_gear > 1) {
        to = m_gear - 1;
        while (to > 1 && engineRpmAt(m_axleOmega, to) < 1.10f * down) --to;
    }
    // On a steep hill the change itself costs the speed the next gear needs. A
    // box that has just been sent back down stays there a while.
    if (to > m_gear && m_hillTimer > 0.0f) to = rpm > 0.98f * m_spec.engine.limiterRpm ? m_gear + 1 : m_gear;
    if (to < m_gear && m_sinceUp < 3.0f) m_hillTimer = 12.0f;
    if (to > m_gear) m_sinceUp = 0.0f;
    if (to != m_gear) requestShift(to - m_gear, true);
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
        } else if (m_spec.gearbox.skips && inputOmega > std::max(we, idleW)) {
            target = 1.0f;                      // rolling along faster than the crank: it has only to be let in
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

    m_engage = damp(m_engage, target, 1.0f / std::max(c.engageTime, 0.01f), dt);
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
    m_axleOmega = axle.omega;
    if (gb.skips) {
        // Only with the drive taken up: a slipping clutch or a change says
        // nothing about the weight behind it.
        const float r = engineRpmAt(axle.omega, m_gear);
        const float rate = (m_shiftTimer > 0.0f || !m_out.locked) ? 0.0f : (r - m_rpmWas) / dt;
        m_rpmRate = damp(m_rpmRate, clampf(rate, -4000.0f, 4000.0f), 5.0f, dt);
        m_rpmWas = r;
    }
    if (m_holdTimer > 0.0f) m_holdTimer -= dt;
    if (m_hillTimer > 0.0f) m_hillTimer -= dt;
    m_sinceUp += dt;
    if (in.gearRequest != kGearKeep) selectGear(in.gearRequest);
    if (in.shiftUp)   shiftUp();
    if (in.shiftDown) shiftDown();
    if (gb.automatic) autoShift(in);
    advanceShift(dt);
    if (gb.variatorRpm > 0.0f) {
        const float hold = rpmToRad(gb.variatorRpm) * lerpf(0.55f, 1.0f, smoothstep01(in.throttle * 1.25f));
        const float want = clampf(hold / std::max(std::fabs(axle.omega) * gb.finalDrive, 1.0f), gb.variatorTop, m_variatorLow);
        m_spec.gearbox.ratios[1] = damp(gb.ratios[1], want, 6.0f, dt);
    }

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
        // Going down it blips the crank up to where the lower gear will want it.
        if (gb.skips && m_pendingGear > 0)
            pedal = std::max(pedal, saturate((engineRpmAt(m_axleOmega, m_pendingGear) - m_engine.rpm() - 40.0f) / 300.0f));
    }
    m_engine.setEngineBrake(m_shiftTimer > 0.0f ? 0.0f : in.engineBrake);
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
                            pedal < m_spec.converter.lockupPedal && m_engine.running();
            m_lockup = damp(m_lockup, canLock ? 1.0f : 0.0f,
                            1.0f / std::max(m_spec.converter.lockupTime, 0.01f), dt);

            const float most = m_spec.engine.peakTorque *
                               (1.0f + m_spec.engine.boostMax * m_spec.engine.boostTorque);
            float capL = 1.4f * most * m_lockup;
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

void Powertrain::splitAxles(float torque, const float* omega, int n, float* out) const {
    if (n == 1) { out[0] = torque; return; }
    if (n == 2) { diffSplit(m_spec.interAxle, torque, omega[0], omega[1], out[0], out[1]); return; }
    // More than two: each against the rest, and what that adds up to taken out.
    float sum = 0.0f, mean = 0.0f;
    for (int i = 0; i < n; ++i) mean += omega[i] / (float)n;
    for (int i = 0; i < n; ++i) {
        float rest = 0.0f;
        diffSplit(m_spec.interAxle, torque * 2.0f / (float)n, omega[i], mean, out[i], rest);
        sum += out[i];
    }
    for (int i = 0; i < n; ++i) out[i] += (torque - sum) / (float)n;
}

// ================================ TestCar ===================================
void TestCar::init(CarKind k) {
    TestCarSetup s;
    switch (vehicleFamily(k)) {
    case CarKind::Hatchback: break;
    case CarKind::BoxTruck:
        s.mass=3420.f; s.wheelRadius=.40f; s.wheelInertia=2.15f;
        s.drivenWeight=.60f; s.brakeTorque=6900.f; s.dragArea=2.63f;
        break;
    case CarKind::CityBus:
        s.mass=5380.f; s.wheelRadius=.405f; s.wheelInertia=2.85f;
        s.drivenWeight=.585f; s.brakeTorque=10500.f; s.dragArea=3.4f;
        break;
    case CarKind::Sedan:
        s.mass = 1490.f; s.drivenWeight = .56f; s.brakeTorque = 3200.f;
        break;
    case CarKind::Wagon:
        s.mass = 1670.f; s.wheelRadius = .335f; s.wheelInertia = 1.1f;
        s.drivenWheels = 4; s.drivenWeight = 1.f; s.dragArea = .73f; s.brakeTorque = 3550.f;
        break;
    case CarKind::SUV:
        s.mass = 2110.f; s.wheelRadius = .387f; s.wheelInertia = 1.65f;
        s.drivenWheels = 4; s.drivenWeight = 1.f; s.dragArea = 1.04f; s.brakeTorque = 4050.f;
        break;
    case CarKind::HotHatch:
        s.mass = 1420.0f; s.mu = 1.10f; s.brakeTorque = 3000.0f;
        break;
    case CarKind::Sports:
        s.mass = 1520.0f; s.wheelRadius = 0.34f; s.wheelInertia = 1.10f;
        s.drivenWeight = 0.55f; s.mu = 1.15f; s.dragArea = 0.62f;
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
    default: break;
    }
    if(const auto* v=fleetVariant(k)) {
        s.mass=v->mass; s.wheelRadius=v->radius; s.wheelInertia=v->mass*.00072f;
        s.drivenWheels=v->frontSplit>0.f?4:2;
        s.drivenWeight=v->frontSplit>0.f?1.f:1.f-v->frontWeight;
        s.brakeTorque=v->mass*2.4f;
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
