#include "Chassis.h"
#include "VehicleDef.h"
#include "TyreWater.h"
#include <cmath>

namespace pm {

static const float kGravity = 9.81f;
static const float kAirDensity = 1.225f;

// ============================== presets =====================================
ChassisSpec carChassis(CarKind k) {
    if(const auto* v=fleetVariant(k)) {
        ChassisSpec c=carChassis(v->base);
        c.kind=k;
        c.bodyLength=v->length; c.bodyWidth=v->width; c.bodyHeight=v->height;
        c.mass=v->mass; c.frontWeight=v->frontWeight; c.wheelbase=v->wheelbase;
        c.cabForward=v->cabForward; c.groundClearance=v->clearance;
        c.cgHeight=v->height*(v->base==CarKind::Sports?.328f:.354f);
        c.tyre.radius=v->radius; c.tyre.width=v->tyreWidth;
        c.tyre.inertia=v->mass*.00072f;
        c.trackFront=v->width-v->tyreWidth-.081f;
        c.trackRear=c.trackFront+.018f;
        c.brakeTorque=v->mass*(v->base==CarKind::Sports?6.65f:5.05f);
        c.dragArea*=v->width*v->height/(v->base==CarKind::Sports?2.50f:2.82f);
        // All of a very strong engine at the back wheels: the tail has to be the last to let go.
        if(v->base==CarKind::Sports && v->torqueScale>1.4f && v->frontSplit<=0) c.sus.antiRollRear=.38f;
        return c;
    }
    ChassisSpec c;
    c.kind = k;
    switch (k) {
    case CarKind::Hatchback:                     // the defaults are the hatch
        // Forgiving: soft, leans to say so, and runs wide before the tail moves.
        c.sus.rideFreqFront = 1.18f; c.sus.rideFreqRear = 1.32f;
        c.sus.antiRollFront = 0.36f; c.sus.antiRollRear = 0.16f;
        c.sus.restLength = 0.37f; c.sus.travel = 0.26f;
        break;
    case CarKind::HotHatch:
        c.mass = 1420.0f; c.frontWeight = 0.62f; c.cgHeight = 0.50f;
        c.wheelbase = 2.60f; c.tyre.mu = 1.10f; c.brakeTorque = 6600.0f;
        c.sus.rideFreqFront = 1.60f; c.sus.rideFreqRear = 1.80f;
        c.sus.antiRollFront = 0.55f; c.sus.antiRollRear = 0.38f;
        break;
    case CarKind::Sports:
        // Put the new wheel arches astride the original cockpit origin.
        c.mass = 890.0f; c.frontWeight = 0.564f; c.cgHeight = 0.38f;
        c.wheelbase = 2.54f; c.trackFront = 1.62f; c.trackRear = 1.64f;
        c.bodyLength = 4.36f; c.bodyWidth = 1.91f; c.bodyHeight = 1.31f;
        c.groundClearance = 0.11f;
        c.tyre.radius = 0.335f; c.tyre.inertia = 0.85f; c.tyre.width = 0.245f;
        c.tyre.mu = 1.20f; c.tyre.loadSens = 0.18f;
        c.sus.rideFreqFront = 1.85f; c.sus.rideFreqRear = 2.05f;
        c.sus.travel = 0.17f; c.sus.antiRollFront = 0.50f; c.sus.antiRollRear = 0.45f;
        c.brakeTorque = 8200.0f; c.brakeBias = 0.64f;
        c.dragArea = 0.62f; c.downforceFront = 0.10f; c.downforceRear = 0.18f;
        c.steerMax = 33.0f * DEG2RAD;
        break;
    case CarKind::Muscle:
        c.mass = 1760.0f; c.frontWeight = 0.54f; c.cgHeight = 0.50f;
        c.wheelbase = 2.88f; c.trackFront = 1.60f; c.trackRear = 1.60f;
        c.bodyLength = 4.90f; c.bodyWidth = 1.92f; c.bodyHeight = 1.40f;
        c.tyre.radius = 0.35f; c.tyre.inertia = 1.30f; c.tyre.width = 0.27f;
        c.tyre.mu = 1.05f;
        // Squats on the gas, leans, and hangs its tail out further than the rest
        // before the player's aid says no.
        c.sus.rideFreqFront = 1.12f; c.sus.rideFreqRear = 1.08f;
        c.sus.antiRollFront = 0.42f; c.sus.antiRollRear = 0.30f;
        c.sus.restLength = 0.42f; c.sus.travel = 0.31f;   // a spring this soft stands 21 cm down
        c.tailFree = 0.18f;
        c.brakeTorque = 8600.0f; c.dragArea = 0.78f;
        c.steerMax = 32.0f * DEG2RAD;
        // A muscle car is allowed to light the rears and to step out: TCS and
        // ESC would sand that off. ABS stays, so a panic stop still steers.
        c.tcs = false; c.esc = false;
        break;
    case CarKind::Rally:
        c.mass = 1300.0f; c.frontWeight = 0.56f; c.cgHeight = 0.54f;
        c.wheelbase = 2.58f; c.trackFront = 1.60f; c.trackRear = 1.60f;
        c.tyre.mu = 1.22f; c.tyre.loadSens = 0.16f;
        c.sus.restLength = 0.42f; c.sus.travel = 0.30f;   // long legs, it jumps
        c.sus.rideFreqFront = 1.90f; c.sus.rideFreqRear = 2.00f;
        // The brake turns it: most of it is on the rear, and the bar there stiff.
        c.sus.antiRollFront = 0.22f; c.sus.antiRollRear = 0.55f;
        c.groundClearance = 0.22f;
        c.brakeTorque = 7800.0f; c.brakeBias = 0.50f; c.handbrake = 3400.0f;
        c.tailFree = 0.26f;
        c.dragArea = 0.80f; c.steerMax = 38.0f * DEG2RAD;
        // Aids off: a locked rear and a spinning wheel ARE the handling.
        c.abs = false; c.tcs = false; c.esc = false;
        break;
    case CarKind::Van:
        c.mass = 2100.0f; c.frontWeight = 0.57f; c.cgHeight = 0.78f;  // tall and tippy
        c.wheelbase = 3.20f; c.trackFront = 1.70f; c.trackRear = 1.68f;
        c.bodyLength = 5.40f; c.bodyWidth = 2.00f; c.bodyHeight = 2.35f;
        c.rollInertiaScale = 0.85f;
        c.tyre.radius = 0.34f; c.tyre.inertia = 1.40f; c.tyre.mu = 0.95f;
        c.tyre.rollResist = 0.018f;
        // Heavy: slow at the wheel, late to lean and late to come back.
        c.sus.rideFreqFront = 1.10f; c.sus.rideFreqRear = 1.32f;
        c.sus.restLength = 0.40f; c.sus.travel = 0.31f; c.steerSpeed = 0.62f; c.steerReturn = 1.5f;
        c.sus.antiRollFront = 0.30f; c.sus.antiRollRear = 0.18f;
        c.brakeTorque = 8600.0f; c.dragArea = 1.30f;
        c.steerMax = 36.0f * DEG2RAD; c.steerFalloff = 0.50f;
        break;
    case CarKind::BoxTruck:
    case CarKind::CityBus: {
        const bool bus=k==CarKind::CityBus;
        c.mass=bus?5380.f:3420.f; c.frontWeight=bus?.415f:.40f;
        c.cgHeight=bus?1.19f:.90f; c.cabForward=bus?2.31f:1.018f;
        c.wheelbase=bus?3.55f:3.90f;
        c.trackFront=bus?1.84f:1.72f; c.trackRear=bus?1.81f:1.73f;
        c.bodyLength=bus?6.60f:6.35f; c.bodyWidth=bus?2.32f:2.14f;
        c.bodyHeight=bus?3.24f:2.96f; c.groundClearance=bus?.31f:.25f;
        c.tyre.radius=bus?.405f:.40f; c.tyre.width=bus?.257f:.235f;
        c.tyre.inertia=bus?2.85f:2.15f; c.tyre.mu=.94f;
        c.tyre.rollResist=.018f; c.tyre.loadSens=.09f;
        c.sus.travel=.29f; c.sus.rideFreqFront=bus?1.18f:1.36f;
        c.sus.rideFreqRear=bus?1.32f:1.56f;
        c.sus.antiRollFront=.52f; c.sus.antiRollRear=.41f;
        c.rollInertiaScale=.8f; c.brakeTorque=bus?24100.f:15700.f;
        c.handbrake=bus?7900.f:5200.f; c.brakeBias=.55f;
        c.dragArea=bus?3.4f:2.63f; c.steerMax=41.f*DEG2RAD;
        c.steerSpeed=1.96f; c.steerFalloff=.65f;
        break;
    }
    case CarKind::Sedan:
        // Dimensions of the design sheet in forge/lib/car/cars.h.
        c.mass = 1490.f; c.frontWeight = .56f;
        c.bodyLength = 4.72f; c.bodyWidth = 1.83f; c.bodyHeight = 1.45f;
        c.wheelbase = 2.75f; c.trackFront = 1.58f; c.trackRear = 1.57f;
        c.groundClearance = .15f; c.tyre.width = .215f;
        c.brakeTorque = 6800.f; c.dragArea = .63f;
        break;
    case CarKind::Wagon:
        c.mass = 1670.f; c.frontWeight = .55f; c.cgHeight = .54f;
        c.bodyLength = 4.86f; c.bodyWidth = 1.86f; c.bodyHeight = 1.54f;
        c.wheelbase = 2.83f; c.trackFront = 1.60f; c.trackRear = 1.59f;
        c.tyre.radius = .335f; c.tyre.width = .225f; c.tyre.inertia = 1.1f;
        c.sus.rideFreqRear = 1.65f; c.brakeTorque = 7600.f; c.dragArea = .73f;
        break;
    case CarKind::SUV:
        c.mass = 2110.f; c.frontWeight = .53f; c.cgHeight = .68f;
        c.bodyLength = 4.77f; c.bodyWidth = 1.98f; c.bodyHeight = 1.85f;
        c.wheelbase = 2.85f; c.trackFront = 1.67f; c.trackRear = 1.66f;
        c.tyre.radius = .387f; c.tyre.width = .264f; c.tyre.inertia = 1.65f;
        c.groundClearance = .25f; c.sus.travel = .28f;
        c.brakeTorque = 9400.f; c.dragArea = 1.04f;
        break;
    case CarKind::EV:
        c.mass = 1900.0f; c.frontWeight = 0.50f; c.cgHeight = 0.42f;  // battery floor
        c.wheelbase = 2.90f; c.trackFront = 1.64f; c.trackRear = 1.64f;
        c.bodyLength = 4.70f; c.bodyWidth = 1.88f; c.bodyHeight = 1.44f;
        c.rollInertiaScale = 0.55f;
        c.tyre.radius = 0.34f; c.tyre.inertia = 1.20f; c.tyre.mu = 1.05f;
        c.sus.rideFreqFront = 1.55f; c.sus.rideFreqRear = 1.70f;
        c.brakeTorque = 8600.0f; c.dragArea = 0.58f;
        break;
    default: break;
    }
    return c;
}

CarSetup carSetup(CarKind k) {
    CarSetup s;
    s.pt = carSpec(k);
    s.ch = carChassis(k);
    return s;
}

// ============================== setup =======================================
// A def that says no more than the car's own sheet does is that car: it drives
// on the numbers it was tuned with.
static bool saysNothingNew(const VehicleDef& d) {
    if (d.frame != FrameKind::Unibody || d.axles.size() != 2 || !d.hasPowertrain || d.diesel.litres > 0.0f || d.cargo > 0.0f) return false;
    const ChassisSpec c = skeletonSheet(d.powertrain);
    auto same = [](float a, float b) { return std::fabs(a - b) < 1.0e-3f; };
    const float wb = d.axles[0].z - d.axles[1].z;
    return same(d.mass, c.mass) && same(wb, c.wheelbase) && same(d.axles[0].track, c.trackFront) && same(d.axles[1].track, c.trackRear) &&
           same(d.cg.y, c.cgHeight) && same((d.cg.z - d.axles[1].z) / wb, c.frontWeight) &&
           same(d.axles[0].tyreRadius, c.tyre.radius) && same(d.axles[1].tyreRadius, c.tyre.radius);
}

bool Vehicle::init(const VehicleDef& def) {
    if (def.axles.empty() || def.singleTrack() || def.wheelCount() > kMaxWheels || !(def.mass > 0.0f)) return false;
    if (saysNothingNew(def)) { init(carSpec(def.powertrain), skeletonSheet(def.powertrain), true); return true; }
    PowertrainSpec p = def.diesel.litres > 0.0f ? dieselPowertrain(def.diesel) : carSpec(def.powertrain);
    bool front = false, rear = false;
    for (size_t a = 0; a < def.axles.size(); ++a) (a ? rear : front) |= def.axles[a].driven;
    m_powered = def.hasPowertrain && (front || rear);
    p.layout = front && rear ? DriveLayout::AWD : front ? DriveLayout::FWD : DriveLayout::RWD;
    if (front && rear && p.frontSplit <= 0.0f) p.frontSplit = 0.35f;
    m_pt.init(p, m_powered);
    m_def = std::make_shared<const VehicleDef>(def);
    m_coupled = false;
    m_hitchUp = 0.0f;
    m_faults = ChassisFaults();
    if (!rebuildFromDef()) { init(CarKind::Hatchback); return false; }
    place(Vec3(0, 0, 0), 0.0f);
    return true;
}

void Vehicle::init(CarKind k) {
    CarSetup s = carSetup(k);
    init(s.pt, s.ch, true);
}

void Vehicle::init(const PowertrainSpec& ptSpec, const ChassisSpec& ch, bool running) {
    spec = ch;
    m_def.reset();
    m_powered = true;
    m_coupled = false;
    m_wheelsN = WheelCount;
    m_bodyMid = m_sink = m_pitch = m_hitchUp = m_legK = m_brakeDelay = 0.0f;
    m_pt.init(ptSpec, running);
    m_faults = ChassisFaults();
    rebuild();
    place(Vec3(0, 0, 0), 0.0f);
}

void Vehicle::retune(const CarSetup& s) {
    if (m_def) return;                       // a vehicle from a file has its own numbers
    spec = s.ch;
    m_pt.retune(s.pt);
    rebuild();
}

// Everything derived from the spec sheet lives here, so a spec can be edited at
// runtime and the car re-derived without touching the state. The seven cars
// were tuned on this arithmetic: it is not shared with rebuildFromDef.
void Vehicle::rebuild() {
    const float L = std::max(spec.wheelbase, 0.5f);
    const float fw = clampf(spec.frontWeight, 0.2f, 0.8f);
    // Static load fractions fix where the centre of mass sits: the front axle
    // carries `fw`, so the CG is that much closer to the front.
    const float toRear  = fw * L;            // CG -> rear axle
    const float toFront = L - toRear;        // CG -> front axle

    const DriveLayout layout = m_pt.spec().layout;
    for (int a = 0; a < 2; ++a) {
        const bool  front = a == 0;
        const float corner = spec.mass * (front ? fw : 1.0f - fw) * 0.5f;
        const float freq   = front ? spec.sus.rideFreqFront : spec.sus.rideFreqRear;
        ChassisAxle ax;
        ax.track = front ? spec.trackFront : spec.trackRear;
        ax.z = front ? toFront : -toRear;
        ax.tyre = spec.tyre;
        ax.driven = layout != (front ? DriveLayout::RWD : DriveLayout::FWD);
        ax.steer = front ? 1.0f : 0.0f;
        ax.steerArm = spec.wheelbase;
        ax.brake = front ? spec.brakeBias : 1.0f - spec.brakeBias;
        ax.hand = front ? 0.0f : 1.0f;
        ax.bogie = a;
        ax.restLength = spec.sus.restLength;
        ax.travel = spec.sus.travel;
        ax.nominal = std::max(spec.mass * kGravity * 0.25f, 100.0f);
        ax.mass = spec.mass * 0.25f;

        // k from a ride frequency: omega^2 * m. A 1.5 Hz corner under 400 kg is
        // ~36 kN/m whatever the car weighs, which is the point.
        const float k = corner * sq(TWO_PI * std::max(freq, 0.3f));
        const float critical = 2.0f * std::sqrt(k * corner);
        ax.springK  = k;
        ax.dampBump = spec.sus.bumpZeta    * critical;
        ax.dampReb  = spec.sus.reboundZeta * critical;
        ax.arb      = k * (front ? spec.sus.antiRollFront : spec.sus.antiRollRear);

        // The top mount is placed so that at static load the CG ends up exactly
        // at `cgHeight`. Spawning the car is then a no-op for the springs
        // instead of a drop test.
        const float staticComp = corner * kGravity / k;
        ax.load = corner * kGravity;
        ax.stand = staticComp;
        ax.anchorY = (spec.tyre.radius - spec.cgHeight) +
                     (spec.sus.restLength - staticComp);
        m_axle[a] = ax;
        for (int s = 0; s < 2; ++s)
            m_anchor[2 * a + s] = Vec3((s ? 0.5f : -0.5f) * ax.track, ax.anchorY, ax.z);
    }

    // Inertia about the body axes. Roll is scaled down because the heavy parts
    // (engine, gearbox, floor, fuel) sit low, not spread through a solid box.
    const float W = spec.bodyWidth, H = spec.bodyHeight, Ln = spec.bodyLength;
    m_inertia = Vec3(spec.mass * (H * H + Ln * Ln) / 12.0f,                 // pitch, about X
                     spec.mass * (W * W + Ln * Ln) / 12.0f,                 // yaw,   about Y
                     spec.mass * (W * W + H * H) / 12.0f * spec.rollInertiaScale);
}

// ---- anybody else's ------------------------------------------------------
namespace {

// Forces on supports in a row that hold up W with moment M about z = 0: as near
// to what each wants as statics allow. Two supports have only one answer.
void shareLoad(const float* z, const float* want, int n, float W, float M, float* out) {
    if (n == 1) { out[0] = W; return; }
    float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f;
    for (int i = 0; i < n; ++i) { s0 += want[i]; s1 += want[i] * z[i]; s2 += want[i] * z[i] * z[i]; }
    const float det = s0 * s2 - s1 * s1;
    const float a = (W * s2 - M * s1) / det, b = (M * s0 - W * s1) / det;
    for (int i = 0; i < n; ++i) out[i] = want[i] * (a + b * z[i]);
}

// A tyre is what it is pumped up to carry: 600 kg on a car's at 2 bar, 2.8 t on
// a truck's at 8, which grips less, turns in later and rolls easier for it.
TyreSpec tyreFor(const AxleDef& a, float ratedKg) {
    const float t = saturate((ratedKg * (a.dual ? 0.25f : 0.5f) - 600.0f) / 2200.0f);
    TyreSpec s;
    s.radius = a.tyreRadius;
    s.width = a.tyreWidth * (a.dual ? 2.15f : 1.0f);
    s.inertia = 0.6f * a.wheelMass * sq(a.tyreRadius);
    s.mu = lerpf(1.05f, 0.78f, t);
    s.loadSens = lerpf(0.22f, 0.14f, t);
    s.Blong = lerpf(10.0f, 7.5f, t);
    s.Blat = lerpf(11.0f, 6.5f, t);
    s.relaxLat = 1.4f * a.tyreRadius;
    s.rollResist = lerpf(0.014f, 0.0065f, t);
    return s;
}

} // namespace

// The running gear of a def, for what stands on it now: its own weight, the
// load on board, a trailer on its fifth wheel (m_hitchUp). Said again whenever
// one of those changes.
bool Vehicle::rebuildFromDef() {
    const VehicleDef& d = *m_def;
    const int n = (int)d.axles.size();
    const bool car = m_powered && d.diesel.litres <= 0.0f;   // it has a car's sheet to lean on
    const float g = kGravity;
    const Vec3 cg = d.totalCg();
    const float W0 = d.mass * g, W1 = d.totalMass() * g;
    const float own = 1.0f / (float)n;

    // Axles close together on a balancer or one air line stand as one support.
    int bogies = 0, bogieOf[kMaxWheels / 2] = {}, count[kMaxWheels / 2] = {};
    for (int a = 0; a < n; ++a) {
        const AxleDef& x = d.axles[(size_t)a];
        const bool shares = x.suspension == SuspensionKind::Bogie || x.suspension == SuspensionKind::SolidAir;
        const bool with = a > 0 && shares && d.axles[(size_t)a - 1].suspension == x.suspension && d.axles[(size_t)a - 1].z - x.z < 2.0f;
        if (!with) ++bogies;
        bogieOf[a] = bogies - 1;
        ++count[bogies - 1];
    }

    // What it is held up by: the bogies and, for a trailer, the kingpin or its legs.
    int kp = m_powered ? d.firstOf(PartKind::FifthWheel) : -1;
    if (kp < 0) kp = d.firstOf(PartKind::Hitch);
    Vec3 pin;
    if (kp >= 0) {
        const PartDef& p = d.parts[(size_t)kp];
        pin = p.center + Vec3(0.0f, p.kind == PartKind::FifthWheel ? p.half.y : 0.0f, 0.0f);
        m_hitch = pin - cg;
    }
    float z[kMaxWheels / 2 + 1] = {}, want[kMaxWheels / 2 + 1] = {}, empty[kMaxWheels / 2 + 1] = {}, now[kMaxWheels / 2 + 1] = {};
    for (int a = 0; a < n; ++a) {
        const AxleDef& x = d.axles[(size_t)a];
        const int q = bogieOf[a];
        z[q] += x.z / (float)count[q];
        want[q] += x.load > 0.0f ? x.load * g : x.ratedLoad > 0.0f ? x.ratedLoad * g : W0 * own;
    }
    int held = bogies;
    const bool leans = !m_powered && kp >= 0;
    if (leans) {
        m_legZ = std::max(pin.z - 2.4f, 0.5f * (pin.z + d.axles[0].z)) - cg.z;
        z[held] = m_coupled ? pin.z : m_legZ + cg.z;
        want[held++] = 0.4f * W0;
    }
    if (held == 1 && std::fabs(cg.z - z[0]) > 0.02f) return false;   // one axle and nothing to lean on
    shareLoad(z, want, held, W0, W0 * d.cg.z, empty);
    shareLoad(z, want, held, W1 - (leans ? 0.0f : m_hitchUp), W1 * cg.z - (leans ? 0.0f : m_hitchUp * pin.z), now);
    for (int q = 0; q < held; ++q) if (!(empty[q] > 0.0f)) return false;   // it would tip over standing

    spec = car ? skeletonSheet(d.powertrain) : ChassisSpec();
    const ChassisSpec sheet = spec;
    spec.mass = d.totalMass();
    spec.cgHeight = cg.y;
    spec.bodyLength = d.length; spec.bodyWidth = d.width; spec.bodyHeight = d.height;
    spec.groundClearance = d.clearance;
    spec.trackFront = d.axles.front().track; spec.trackRear = d.axles.back().track;
    spec.downforceFront = spec.downforceRear = 0.0f;
    spec.steerMax = d.steerLock;
    if (car) {
        spec.dragArea *= d.width * d.height / (sheet.bodyWidth * sheet.bodyHeight);
    } else {
        // A square front; a trailer rides in its tractor's lee. The wheel is
        // slow, and past town speeds a truck is steered by a few degrees: at
        // full stick the tyres and not the driver would decide.
        spec.dragArea = (m_powered ? 0.60f : 0.18f) * 0.92f * d.width * d.height;
        spec.steerSpeed = 0.75f; spec.steerReturn = 1.3f;
        spec.ackermann = 0.9f;
        spec.steerFalloff = 0.12f; spec.steerFalloffSpeed = 20.0f;
        spec.esc = false;
    }
    m_bodyMid = d.zFront - 0.5f * d.length - cg.z;
    m_brakeDelay = d.brakeDelay;
    m_wheelsN = 2 * n;

    // It turns about the line its unsteered axles agree on.
    float zTurn = 0.0f, shares = 0.0f, rolls = 0.0f, stops = 0.0f, gripped = 0.0f;
    int fixed = 0, parked = 0;
    for (const AxleDef& x : d.axles) {
        if (!x.steered) { zTurn += x.z; ++fixed; }
        if (x.handbrake) ++parked;
        shares += x.brakeShare;
    }
    zTurn = fixed ? zTurn / (float)fixed : d.axles.back().z;

    float comp0[kMaxWheels / 2] = {};
    for (int a = 0; a < n; ++a) {
        const AxleDef& x = d.axles[(size_t)a];
        const int q = bogieOf[a];
        const float mEmpty = 0.5f * empty[q] / (float)count[q] / g;                  // kg a station
        const float mNow = std::max(0.5f * now[q] / (float)count[q] / g, 0.05f * mEmpty);
        const float mRated = x.ratedLoad > 0.0f ? 0.5f * x.ratedLoad : 1.35f * mEmpty;
        ChassisAxle ax;
        ax.z = x.z - cg.z;
        ax.track = x.track;
        ax.tyre = tyreFor(x, 2.0f * mRated);
        ax.dual = x.dual;
        ax.driven = m_powered && x.driven;
        ax.steer = x.steered ? x.steerShare : 0.0f;
        ax.steerArm = std::max(std::fabs(x.z - zTurn), 0.5f);
        ax.brake = shares > 0.0f ? x.brakeShare / shares : own;
        ax.hand = x.handbrake ? 1.0f / (float)parked : 0.0f;
        ax.bogie = q;
        ax.nominal = mRated * g;

        // Springs. Steel is made for the axle's rated load and is stiff under
        // an empty one; air is pumped to whatever stands on it, and keeps both
        // the height and the frequency.
        float hz, on, zb = 0.22f, zr = 0.45f, bar, bump;
        switch (x.suspension) {
        case SuspensionKind::SolidLeaf: hz = x.steered ? 1.55f : 2.0f; on = mRated; bar = x.steered ? 0.25f : 0.10f; bump = 0.07f; break;
        case SuspensionKind::Bogie:     hz = 2.1f;  on = mRated; bar = 0.10f; bump = 0.07f; ax.even = count[q] > 1 ? 0.9f : 0.0f; break;
        case SuspensionKind::SolidAir:  hz = 1.3f;  on = mNow;   bar = 0.65f; bump = 0.09f; ax.even = count[q] > 1 ? 1.0f : 0.0f; break;
        default:
            hz = x.steered ? sheet.sus.rideFreqFront : sheet.sus.rideFreqRear; on = mEmpty;
            bar = x.steered ? sheet.sus.antiRollFront : sheet.sus.antiRollRear;
            zb = sheet.sus.bumpZeta; zr = sheet.sus.reboundZeta; bump = 0.12f;
            break;
        }
        const float spring = on * sq(TWO_PI * hz);
        const float tyre = mRated * g / 0.030f;      // it squats 3 cm under its rated load
        const float k = spring * tyre / (spring + tyre);
        const float critical = 2.0f * std::sqrt(k * on);
        ax.springK = k;
        ax.dampBump = zb * critical;
        ax.dampReb = zr * critical;
        ax.arb = bar * k;
        const bool air = x.suspension == SuspensionKind::SolidAir;
        comp0[a] = (air ? mNow : mEmpty) * g / k;
        ax.travel = std::max(comp0[a], (air ? mNow : mRated) * g / k) + bump;
        ax.restLength = ax.travel + 0.12f;
        ax.droop = ax.even > 0.0f ? 0.10f : 0.0f;
        ax.anchorY = (x.tyreRadius - cg.y) + (ax.restLength - comp0[a]);
        m_axle[a] = ax;
        for (int s = 0; s < 2; ++s) m_anchor[2 * a + s] = Vec3((s ? 0.5f : -0.5f) * ax.track, ax.anchorY, ax.z);
        rolls += 2.0f * mRated * ax.tyre.radius;
        // Brakes are sized for the rated load: a car's can lock any wheel, a
        // truck's stop a full one at two thirds of g and lock an empty one.
        const float heavy = saturate((1.05f - ax.tyre.mu) / 0.27f);
        stops += 2.0f * mRated * ax.tyre.radius * lerpf(1.25f, 0.70f, heavy);
        gripped += ax.tyre.mu * own;
    }
    spec.brakeTorque = stops * g;
    spec.handbrake = 0.30f * rolls * g;
    spec.tyre = m_axle[0].tyre;
    spec.tyre.mu = gripped;
    spec.wheelbase = std::max(d.axles.front().z - zTurn, 0.5f);

    // Where it comes to stand: every spring says N = 2k (comp0 + sink + pitch z)
    // and together they carry the weight. An empty one stands as drawn.
    float a00 = 0.0f, a01 = 0.0f, a10 = 0.0f, a11 = 0.0f, b0 = 0.0f, b1 = 0.0f;
    const float zs = leans ? z[bogies] - cg.z : 0.0f;      // moments about the pin, or the centre of mass
    float c0[kMaxWheels / 2], zz[kMaxWheels / 2];
    for (int a = 0; a < n; ++a) {
        const ChassisAxle& ax = m_axle[a];
        float mc = 0.0f, mz = 0.0f;
        for (int b = 0; b < n; ++b) if (bogieOf[b] == bogieOf[a]) { mc += comp0[b] / (float)count[bogieOf[a]]; mz += m_axle[b].z / (float)count[bogieOf[a]]; }
        c0[a] = lerpf(comp0[a], mc, ax.even);
        zz[a] = lerpf(ax.z, mz, ax.even);
        const float k2 = 2.0f * ax.springK;
        a00 += k2; a01 += k2 * zz[a]; b0 -= k2 * c0[a];
        a10 += k2 * (ax.z - zs); a11 += k2 * (ax.z - zs) * (leans ? zz[a] - zs : zz[a]); b1 -= k2 * c0[a] * (ax.z - zs);
    }
    if (leans) {
        // The pin holds its own height: turn about it.
        b1 -= W1 * zs;
        m_pitch = b1 / a11;
        m_sink = -m_pitch * zs;
    } else {
        b0 += W1 - m_hitchUp;
        b1 -= m_hitchUp * m_hitch.z;
        const float det = a00 * a11 - a01 * a10;
        if (n == 1 || std::fabs(det) < 1.0f) { m_pitch = 0.0f; m_sink = b0 / a00; }
        else { m_sink = (b0 * a11 - b1 * a01) / det; m_pitch = (b1 * a00 - b0 * a10) / det; }
    }
    float carried = 0.0f;
    for (int a = 0; a < n; ++a) {
        ChassisAxle& ax = m_axle[a];
        ax.load = std::max(ax.springK * (c0[a] + m_sink + m_pitch * zz[a]), 0.0f);
        ax.stand = comp0[a] + m_sink + m_pitch * ax.z;
        ax.mass = std::max(ax.load / g, 50.0f);
        carried += 2.0f * ax.load;
    }
    if (leans) {
        m_hitchUp = W1 - carried;
        m_legK = 0.5f * std::max(m_hitchUp, 0.0f) / 0.01f;       // the feet sink a centimetre
    }
    spec.frontWeight = 2.0f * m_axle[0].load / std::max(carried, 1.0f);

    // Its parts say how it is spread; a def without them is a box.
    m_inertia = d.parts.empty() ? Vec3(sq(d.height) + sq(d.length), sq(d.width) + sq(d.length), sq(d.width) + sq(d.height)) * (spec.mass / 12.0f)
                                : vehicleInertia(d);
    return true;
}

void Vehicle::place(const Vec3& groundPos, float yaw) {
    m_rot = Quat::rotY(yaw);
    m_pos = Vec3(groundPos.x, groundPos.y + spec.cgHeight, groundPos.z);
    if (m_def || m_heightFn) {
        // Six metres of wheelbase put down level on a hill are half a metre in
        // it at one end (and a low car on its bump stops is thrown over): it
        // stands along the ground its axles find.
        float y = 0.0f, tilt = 0.0f;
        const ChassisAxle &f = m_axle[0], &r = m_axle[m_wheelsN / 2 - 1];
        if (m_heightFn && f.z > r.z) {
            const Vec3 pf = groundPos + rotate(m_rot, Vec3(0, 0, f.z)), pr = groundPos + rotate(m_rot, Vec3(0, 0, r.z));
            const float hf = m_heightFn(m_heightUser, pf.x, pf.z), hr = m_heightFn(m_heightUser, pr.x, pr.z);
            tilt = std::atan((hf - hr) / (f.z - r.z));
            y = hr - (hf - hr) * r.z / (f.z - r.z) - m_heightFn(m_heightUser, groundPos.x, groundPos.z);
        }
        m_rot = m_rot * Quat::rotX(m_pitch - tilt);
        m_pos = groundPos + Vec3(0.0f, y, 0.0f) + rotate(Quat::rotY(yaw) * Quat::rotX(-tilt), Vec3(0.0f, spec.cgHeight - m_sink, 0.0f));
    }
    m_vel = Vec3();
    m_angVel = Vec3();
    m_steer = m_rimPull = m_escCut = m_sideG = m_slideMeant = 0.0f;
    m_brake = m_airLine = 0.0f;
    for (int i = 0; i < m_wheelsN; ++i) {
        m_absHold[i] = m_absRace[i] = 0.0f;
        m_tcsCut[i] = 0.0f;
        m_escBrake[i] = 0.0f;
        m_stick[i] = Vec3();
        m_driveTorque[i] = m_stub[i] = 0.0f;
    }
    m_absLit = m_tcsLit = m_escLit = false;
    m_waterFrac = 0.0f;
    m_flood = 0.0f;
    m_intakeWet = false;

    for (int i = 0; i < m_wheelsN; ++i) {
        WheelState& w = m_wheels[i];
        const ChassisAxle& ax = m_axle[i / 2];
        const float comp = ax.stand;
        // Damage survives a respawn: putting the car back on its wheels is the
        // game's business, and it does that by repairing it, not by moving it.
        const float infl = w.inflation, cam = w.camber, toe = w.toe;
        const bool gone = w.lost;
        w = WheelState();
        w.inflation = infl;
        w.camber = cam;
        w.toe = toe;
        w.lost = gone;
        w.compression = comp;
        w.load = ax.load;
        w.contact = true;
        w.pos = m_pos + rotate(m_rot, anchorOf(i)) -
                rotate(m_rot, Vec3(0, 1, 0)) * (ax.restLength - comp);
        w.contactPoint = w.pos - Vec3(0, tyreRadius(i), 0);
        w.rot = m_rot;
    }
}

// ============================== helpers =====================================
Vec3 Vehicle::pointVel(const Vec3& worldPoint) const {
    return m_vel + cross(m_angVel, worldPoint - m_pos);
}

void Vehicle::addImpulse(const Vec3& j, const Vec3& worldPoint) {
    m_vel += j * (1.0f / std::max(spec.mass, 1.0f));
    const Vec3 tq = cross(worldPoint - m_pos, j);
    const Vec3 tb = rotate(conjugate(m_rot), tq);
    Vec3 wb = rotate(conjugate(m_rot), m_angVel);
    wb += Vec3(tb.x / m_inertia.x, tb.y / m_inertia.y, tb.z / m_inertia.z);
    m_angVel = rotate(m_rot, wb);
}

// Height of the highest surface under `p` that is still below `ceiling`. The
// ceiling test is what stops a wheel from snapping up onto a roof it is under.
float Vehicle::surfaceUnder(const Vec3& p, float ceiling, float sink) const {
    const float field = (m_heightFn ? m_heightFn(m_heightUser, p.x, p.z)
                                    : m_groundY) - std::max(sink, 0.0f);
    float best = field;
    if (m_lidFn) {
        const float lid = m_lidFn(m_lidUser, p.x, p.z);
        if (lid > best && lid <= ceiling + 0.04f)
            best = lid;
    }
    if (!m_blocks) return best;
    for (size_t i = 0; i < m_blocks->size(); ++i) {
        const SolidBox& b = (*m_blocks)[i];
        const float top = b.center.y + b.half.y;
        if (top <= best || top > ceiling) continue;
        if (std::fabs(p.x - b.center.x) > b.half.x) continue;
        if (std::fabs(p.z - b.center.z) > b.half.z) continue;
        best = top;
    }
    return best;
}

Vec3 Vehicle::surfaceNormal(const Vec3& p, float ceiling) const {
    const float eps = 0.32f;
    return heightFieldNormal(surfaceUnder(Vec3(p.x - eps, p.y, p.z), ceiling),
                             surfaceUnder(Vec3(p.x + eps, p.y, p.z), ceiling),
                             surfaceUnder(Vec3(p.x, p.y, p.z - eps), ceiling),
                             surfaceUnder(Vec3(p.x, p.y, p.z + eps), ceiling),
                             eps);
}

float Vehicle::speed() const    { return dot(m_vel, forward()); }
float Vehicle::speedKmh() const { return lengthXZ(m_vel) * 3.6f; }

float Vehicle::driftAngle() const {
    if (lengthXZ(m_vel) < 0.5f) return 0.0f;
    const Vec3 f = forward();
    return wrapPi(std::atan2(m_vel.x, m_vel.z) - std::atan2(f.x, f.z));
}

float Vehicle::axleSlip(int a) const {
    const Vec3 v = rotate(conjugate(m_rot), pointVel(m_pos + rotate(m_rot, Vec3(0.0f, 0.0f, m_axle[a].z))));
    return std::atan2(v.x, std::max(std::fabs(v.z), 1.0f));
}

float Vehicle::skid() const {
    float s = 0.0f;
    for (int i = 0; i < m_wheelsN; ++i) s = std::max(s, m_wheels[i].skid);
    return s;
}

bool Vehicle::airborne() const {
    for (int i = 0; i < m_wheelsN; ++i) if (m_wheels[i].contact) return false;
    return true;
}

void Vehicle::setWater(float surfaceY, float density, const Vec3& current) {
    m_waterY = surfaceY;
    m_waterRho = clampf(density, 200.0f, 2000.0f);
    m_waterCur = current;
}

float Vehicle::aquaplaneSpeed(int i, float mm) const {
    return tyrewater::floatSpeed(mm, tyrewater::pressure(m_axle[i / 2].nominal, m_wheels[i].inflation));
}

float Vehicle::sealedVolume() const {
    if (spec.displacement > 0.10f) return spec.displacement;
    // Dry, this much air keeps the car up at ~45% immersion in seawater.
    return spec.mass / (1025.0f * 0.45f);
}

float Vehicle::keelY() const {
    return m_pos.y - spec.cgHeight + spec.groundClearance;
}

Vec3 Vehicle::intakePoint() const {
    // Front of the bay, about window-sill height: a floating hatch sits
    // with water at the glass, and that is exactly where a naturally
    // aspirated intake starts swallowing the sea.
    return m_pos + rotate(m_rot, Vec3(0.0f,
        -spec.cgHeight + spec.bodyHeight * 0.48f,
        spec.bodyLength * 0.34f));
}

void Vehicle::applyFluid(float dt, Vec3& F, Vec3& T) {
    const float keel = keelY();
    const float H = std::max(spec.bodyHeight, 0.20f);
    const float roof = keel + H;
    m_waterFrac = saturate((m_waterY - keel) / H);
    m_intakeWet = m_waterY > intakePoint().y + 0.02f;

    if (m_waterFrac > 0.38f)
        m_flood = saturate(m_flood + dt / std::max(spec.floodTime, 4.0f));
    else if (m_waterFrac < 0.18f)
        m_flood = saturate(m_flood - dt * 0.02f);

    if (m_waterFrac <= 0.002f) return;

    // Flooding replaces cabin air. 28% of the sealed volume is steel, foam
    // and tyres - not enough to float 1.3 t once the rest is water.
    const float V = sealedVolume() * (1.0f - 0.72f * m_flood);
    const float B = m_waterRho * kGravity * V * m_waterFrac;
    const Vec3 lift(0.0f, B, 0.0f);
    F += lift;

    // The slab's centroid, from the four floor corners. A vertical line
    // through the CG produces no pitch; the low end is where the volume is.
    const float hy = -spec.cgHeight + spec.groundClearance;
    const float hx = spec.bodyWidth * 0.5f;
    const float hz = spec.bodyLength * 0.5f;
    Vec3 acc;
    float wsum = 0.0f;
    for (int ix = -1; ix <= 1; ix += 2) {
        for (int iz = -1; iz <= 1; iz += 2) {
            const Vec3 c = m_pos + rotate(m_rot, Vec3(ix * hx, hy, iz * hz));
            const float depth = m_waterY - c.y;
            if (depth <= 0.0f) continue;
            const float w = std::min(depth, H);
            acc += c * w;
            wsum += w;
        }
    }
    const float midY = 0.5f * (keel + std::min(roof, m_waterY));
    const Vec3 at = (wsum > 1.0e-4f) ? acc * (1.0f / wsum)
                                     : Vec3(m_pos.x, midY, m_pos.z);
    T += cross(at - m_pos, lift);

    // Waterplane righting: the slab wants body-up toward world-up.
    T += cross(up(), Vec3(0.0f, 1.0f, 0.0f)) * (B * 0.16f);

    const Vec3 rel = m_vel - m_waterCur;
    const float spd = length(rel);
    if (spd > 0.04f) {
        const float area = spec.dragArea * lerpf(1.7f, 3.6f, m_waterFrac);
        F -= rel * (0.5f * m_waterRho * area * m_waterFrac * spd);
    }
    // Angular drag so a spin in the drink dies instead of going forever.
    // The integrator already multiplies T by dt: this is a rate, not an impulse.
    T += m_angVel * (-(0.55f + 3.4f * m_waterFrac) * spec.mass);
}

Vec3 Vehicle::doorPoint(bool leftSide) const {
    const float x = (spec.bodyWidth * 0.5f + 0.70f) * (leftSide ? -1.0f : 1.0f);
    return m_pos + rotate(m_rot, Vec3(x, -spec.cgHeight, 0.10f+spec.cabForward));
}

// Feet level inside the cabin - the character stands at its feet, so that is
// what the seat has to hand back.
Vec3 Vehicle::seatPoint(bool leftSide) const {
    const float x = 0.36f * (leftSide ? -1.0f : 1.0f);
    return m_pos + rotate(m_rot, Vec3(x, -spec.cgHeight + 0.32f, -0.05f+spec.cabForward));
}

// ============================== steering ====================================
// What the front tyres do to the rim. The side force acts a little behind the
// steering axis: the caster's trail, always, and the patch's own, which goes as
// the tyre lets go - the rim that turns light in the hands before the nose
// runs wide. Of the most it can be, and + turns to the right.
float Vehicle::roadOnRim() const {
    float pull = 0.0f, most = 0.0f;
    for (int a = 0; a < m_wheelsN / 2; ++a) {
        const ChassisAxle& ax = m_axle[a];
        if (ax.steer <= 0.0f) continue;
        for (int i = 2 * a; i < 2 * a + 2; ++i) {
            const WheelState& w = m_wheels[i];
            const float peak = std::tan(HALF_PI / ax.tyre.Clat) / ax.tyre.Blat;
            const float patch = std::max(1.0f - std::fabs(w.slipAngle) / (1.2f * peak), 0.0f);
            pull -= w.fy * (0.5f + 0.5f * patch);
            most += ax.tyre.mu * ax.load;
        }
    }
    return most > 0.0f ? clampf(pull / most, -1.0f, 1.0f) : 0.0f;
}

void Vehicle::updateSteering(float dt, const CarInput& in) {
    // Less lock at speed. Without this the same stick deflection that parks the
    // car would spin it at 120 km/h, and no amount of tyre tuning saves that.
    const float sp = std::fabs(speed());
    const float limit = lerpf(1.0f, spec.steerFalloff,
                              saturate(sp / std::max(spec.steerFalloffSpeed, 1.0f)));
    const float target = clampf(in.steer, -1.0f, 1.0f) * (in.wholeLock ? 1.0f : limit);
    const float hands = saturate(in.hands);

    // Coming back to centre is quicker than steering out - the caster does that
    // for a real driver, and the hands only have to let go.
    const bool returning = std::fabs(target) < std::fabs(m_steer) && target * m_steer >= 0.0f;
    const float rate = (returning ? spec.steerReturn : spec.steerSpeed) /
                       std::max(spec.steerMax, 0.01f);
    m_steer = moveTowards(m_steer, target, rate * hands * dt);
    // What the hands do not hold the road turns: back to the middle, and in a
    // slide past it, to where the car is going. Backwards a caster only makes
    // it worse, and there they hold on.
    m_rimPull = roadOnRim();
    if (hands < 1.0f && speed() > 0.0f)
        m_steer = clampf(m_steer + (1.0f - hands) * spec.selfAlign * m_rimPull / std::max(spec.steerMax, 0.01f) * dt, -1.0f, 1.0f);

    // Ackermann: on the same circle the inside wheel is on a smaller radius and
    // must turn further, or it drags sideways at parking speed.
    // Every steered axle has its own arm to the line the vehicle turns about.
    const bool right = m_steer >= 0.0f;
    for (int a = 0; a < m_wheelsN / 2; ++a) {
        const ChassisAxle& ax = m_axle[a];
        WheelState &l = m_wheels[2 * a], &r = m_wheels[2 * a + 1];
        if (ax.steer == 0.0f) { l.steer = r.steer = 0.0f; continue; }
        const float inner = m_steer * spec.steerMax * ax.steer;
        float outer = inner;
        if (std::fabs(inner) > 1.0e-4f) {
            const float radius = ax.steerArm / std::tan(std::fabs(inner));
            const float geo = std::atan(ax.steerArm / (radius + ax.track));
            outer = signf(inner) * lerpf(std::fabs(inner), geo, saturate(spec.ackermann));
        }
        const float rs = right ? inner : outer, ls = right ? outer : inner;
        if (m_faults.tieRod[2 * a + 1]) trailWheel(dt, 2 * a + 1); else r.steer = rs;
        if (m_faults.tieRod[2 * a]) trailWheel(dt, 2 * a); else l.steer = ls;
    }
}

// With nothing to steer it a wheel is a castor: the road turns it to the way
// it is being dragged, within half a metre of rolling, and it holds no corner.
void Vehicle::trailWheel(float dt, int i) {
    WheelState& w = m_wheels[i];
    const Vec3 v = rotate(conjugate(m_rot), pointVel(w.contactPoint));
    const float fast = std::sqrt(v.x * v.x + v.z * v.z);
    if (fast < 0.05f) return;
    const float along = clampf(std::atan2(v.x, std::fabs(v.z)) * (v.z < 0.0f ? -1.0f : 1.0f) - w.toe, -spec.steerMax, spec.steerMax);
    w.steer += (along - w.steer) * saturate(fast * dt / 0.5f);
}

// Air takes its time: the valve, the line and the chamber are two lags in a
// row, and three quarters of the pressure is there after 2.69 of them.
float Vehicle::airPressure(float dt, float pedal) {
    if (m_brakeDelay <= 0.0f) return pedal;
    const float rate = 2.69f / m_brakeDelay;
    m_airLine = damp(m_airLine, pedal, rate, dt);
    return damp(m_brake, m_airLine, rate, dt);
}

// ABS, TCS and ESC. They all read LAST FRAME's slip and yaw: the tyre step
// that is about to run has not happened yet, and waiting for it would mean
// the aid always acted one step late on numbers it had just created. A
// 240 Hz step is short enough that last frame is "now" as far as a pump
// and a valve are concerned.
void Vehicle::updateAids(float dt, const CarInput& in) {
    const float brake = m_brake;
    const float hand  = parkingBrake(in);
    const float pedal = saturate(in.throttle);
    const float v     = lengthXZ(m_vel);

    // ---- ABS: dump pressure on a wheel whose slip has gone past the peak --
    // Below walking pace the valves open again so the car can actually stop;
    // a pump that kept dumping at 1 m/s is why some toy models creep forever.
    // A missing wheel has no sensor. The handbrake is not in this loop.
    for (int i = 0; i < m_wheelsN; ++i) {
        WheelState& w = m_wheels[i];
        if (!spec.abs || brake < 0.04f || v < 2.4f || w.lost || !w.contact) {
            m_absHold[i] = damp(m_absHold[i], 0.0f, 18.0f, dt);
            continue;
        }
        if (w.slipRatio < -spec.absSlip) {
            m_absHold[i] = saturate(m_absHold[i] + dt * 16.0f);
            m_absLit = true;
        } else if (w.slipRatio > -spec.absSlip * 0.55f) {
            m_absHold[i] = saturate(m_absHold[i] - dt * 11.0f);
        }
    }

    // A racing one does not pump: it knows what stands on each wheel and what a
    // corner already takes of its grip, and gives the pads what is left.
    if (spec.abs && spec.absFine > 0.0f)
        for (int i = 0; i < m_wheelsN; ++i) {
            const WheelState& w = m_wheels[i];
            const ChassisAxle& ax = m_axle[i / 2];
            m_absRace[i] = 0.0f;
            const float full = spec.brakeTorque * 0.5f * ax.brake * std::min(brake, m_faults.brakeLine[i]);
            if (full < 1.0f || v < 2.4f || w.lost || !w.contact) continue;
            const float most = tyre::friction(ax.tyre, m_grip, m_wheelGrip[i], lerpf(0.42f, 1.0f, w.inflation), w.load, ax.nominal) * w.load;
            const float left = std::sqrt(std::max(sq(most) - sq(w.fy), sq(0.2f * most)));
            const float peak = std::tan(HALF_PI / ax.tyre.Clong) / ax.tyre.Blong;
            const float over = clampf((-w.slipRatio - 0.96f * peak) * 3.0f, -0.10f, 0.60f);
            m_absRace[i] = saturate(1.0f - 0.98f * left * tyreRadius(i) / full + over);
            m_absLit = m_absLit || m_absRace[i] > 0.05f;
        }

    // EBD: if the rear is locking harder than the front, dump the rear first.
    // That is the whole of "the rear came around under braking" - the fronts
    // are allowed to work nearer the peak while the rears are pulled back.
    if (spec.abs && brake > 0.15f && v > 2.4f) {
        const float frontSlip = 0.5f * (m_wheels[WheelFL].slipRatio +
                                        m_wheels[WheelFR].slipRatio);
        for (int i = WheelRL; i < m_wheelsN; ++i) {
            if (m_wheels[i].lost || !m_wheels[i].contact) continue;
            const float extra = frontSlip - m_wheels[i].slipRatio;
            if (extra > 0.04f) {
                m_absHold[i] = std::max(m_absHold[i], saturate(extra * 3.5f));
                m_absLit = true;
            }
        }
    }

    // The parking brake at speed: a slide on purpose, for as long as the tail is
    // out and half a second more. The aids stand back from it.
    if (hand > 0.3f && speed() > 6.0f) m_slideMeant = 0.5f;
    else if (std::fabs(axleSlip(m_wheelsN / 2 - 1)) < 0.10f || speed() < 3.0f) m_slideMeant = std::max(m_slideMeant - dt, 0.0f);
    const float tcsSlip = spec.tcsSlip * (m_slideMeant > 0.0f ? 2.5f : 1.0f);

    // ---- TCS: cut drive on a spinning driven wheel -----------------------
    for (int i = 0; i < m_wheelsN; ++i) {
        const bool driven = m_axle[i / 2].driven;
        WheelState& w = m_wheels[i];
        if (!spec.tcs || !driven || pedal < 0.04f || w.lost || !w.contact || v < 0.25f) {
            m_tcsCut[i] = damp(m_tcsCut[i], 0.0f, 10.0f, dt);
            continue;
        }
        if (w.slipRatio > tcsSlip) {
            m_tcsCut[i] = saturate(m_tcsCut[i] + dt * 12.0f);
            m_tcsLit = true;
        } else if (w.slipRatio < tcsSlip * 0.55f) {
            m_tcsCut[i] = saturate(m_tcsCut[i] - dt * 7.0f);
        }
    }

    // ---- ESC: yaw error becomes a brake on one corner --------------------
    // Desired yaw is the bicycle-model rate for this steer and this speed.
    // Oversteer (more yaw than asked) gets the outside front; understeer
    // (less) gets the inside rear. The handbrake wins: ESC that fights a
    // slide the driver just asked for is a different car.
    for (int i = 0; i < m_wheelsN; ++i) m_escBrake[i] = 0.0f;
    float cut = 0.0f, stray = 1.0f;                                           // stray: 0..1, the tail is out further than it may be
    if (spec.esc && hand < 0.15f && speed() > 5.0f && !airborne()) {
        // The rear steps out: the other way from the turn, further than its
        // tyres have any use for. Opposite lock is a driver who means it.
        // The parking brake pulled in a corner says it just as well, until the
        // tail is back in line.
        const float slip = axleSlip(m_wheelsN / 2 - 1), way = -signf(slip);   // the way the nose is turning in
        const float held = spec.escFree * (m_slideMeant > 0.0f ? 1.0f : saturate(-m_steer * spec.steerMax * way / 0.05f));
        const float out = std::fabs(slip) - spec.escSlip - held;
        stray = saturate(out / 0.06f);
        if (out > 0.0f) {
            // Off the gas first, and a brake only while it is still coming round.
            cut = saturate(out / 0.10f);
            m_escBrake[way > 0.0f ? WheelFL : WheelFR] = saturate((out - 0.05f) / 0.25f) * saturate(m_angVel.y * way / 0.35f);
        }
        // Tall ones tip before they slide: the same brake takes the outside
        // front's side force, and the speed.
        const float lean = std::fabs(m_sideG) / tipAccel();
        if (const float tip = saturate((lean - 0.62f) / 0.16f); tip > 0.0f) {
            float& b = m_escBrake[m_sideG > 0.0f ? WheelFL : WheelFR];
            b = std::max(b, tip);
            cut = std::max(cut, tip);
        }
        if (cut > 0.0f) m_escLit = true;
    }
    m_escCut = damp(m_escCut, cut, cut > m_escCut ? 25.0f : 5.0f, dt);
    if (spec.esc && hand < 0.15f && v > 5.0f && !airborne()) {
        const float delta = m_steer * spec.steerMax;
        float yawDes = speed() * std::tan(clampf(delta, -1.15f, 1.15f)) /
                       std::max(spec.wheelbase, 0.5f);
        // A bicycle model will ask for 3 g in a hairpin. The tyres cannot
        // give that, and treating the shortfall as understeer would have ESC
        // standing on a rear brake through every tight corner. The reference
        // is what the grip can actually support.
        const float maxYaw = (spec.tyre.mu * m_grip * kGravity * 1.05f) /
                             std::max(v, 1.0f);
        yawDes = clampf(yawDes, -maxYaw, maxYaw);
        const float yawErr = m_angVel.y - yawDes;
        const float dead = spec.escYaw;
        // More yaw than the wheels ask for is trouble only with the tail out:
        // before that it is the driver taking lock off again.
        const bool over = speed() > 0.5f ? yawErr * m_angVel.y >= 0.0f : yawErr * yawDes >= 0.0f;
        const float demand = saturate((std::fabs(yawErr) - dead) / std::max(dead * 2.2f, 0.05f)) * (over ? stray : 1.0f);
        if (demand > 0.0f) {
            m_escLit = true;
            // Backwards a brake pulls the other way round, so the side changes over.
            const float sense = (std::fabs(speed()) > 0.5f) ? signf(speed()) : 1.0f;
            if (over) {
                // Oversteer, the error the way it turns. Too much right yaw -> brake the left front (outside of a
                // right turn), and the other way around.
                float& b = m_escBrake[yawErr * sense > 0.0f ? WheelFL : WheelFR];
                b = std::max(b, demand);
            } else {
                m_escBrake[m_wheelsN - (yawDes * sense > 0.0f ? 1 : 2)] = demand * 0.75f;
            }
        }
    }
}

// ============================== the step ====================================
void Vehicle::update(float dt, const CarInput& in) {
    // A stiff spring on a light wheel wants a short step. Chopping the frame
    // keeps the handling the same at 30 and at 300 fps.
    const float maxStep = 1.0f / 240.0f;
    int steps = (int)std::ceil(std::max(dt, 1.0e-5f) / maxStep);
    steps = std::min(std::max(steps, 1), 24);
    if (m_external) steps = 1;   // the body does not move between them: one is all of it
    const float sub = dt / (float)steps;

    clearFrame();
    CarInput once = in;
    for (int i = 0; i < steps; ++i) {
        step(sub, once);
        // Edge triggered inputs must not fire once per sub step.
        once.shiftUp = once.shiftDown = false;
        once.starter = false;
        once.gearRequest = kGearKeep;
    }
}

void Vehicle::clearFrame() {
    m_impacts.clear();
    m_contacts.clear();
    m_absLit = m_tcsLit = m_escLit = false;
}

void Vehicle::step(float dt, const CarInput& in) {
    dt = std::max(dt, 1.0e-5f);
    Vec3 F, T;
    solveForces(dt, in, F, T);
    if (m_external) return;
    moveVelocity(dt, F, T);
    movePosition(dt, in);
}

// What the axles of one balancer make of their wheels' heights, and what a
// lifted wheel does. `held`: in, how far each spring is squashed by the road;
// out, how far it is squashed for the purpose of its force.
void Vehicle::balance(float* held) {
    const int axles = m_wheelsN / 2;
    const Vec3 up = rotate(m_rot, Vec3(0, 1, 0));
    for (int a = 0; a < axles; ++a) {
        const ChassisAxle& ax = m_axle[a];
        if (ax.even <= 0.0f || (a > 0 && m_axle[a - 1].bogie == ax.bogie)) continue;
        for (int s = 0; s < 2; ++s) {
            // A wheel at the end of the balancer's swing lets go of its share a
            // little before it leaves the ground, not at once.
            float sum = 0.0f, grip = 0.0f, on[kMaxWheels / 2] = {};
            for (int b = a; b < axles && m_axle[b].bogie == ax.bogie; ++b) {
                const WheelState& w = m_wheels[2 * b + s];
                on[b] = w.contact ? saturate((w.compression + ax.droop) / 0.04f) : 0.0f;
                sum += on[b] * w.compression;
                grip += on[b];
            }
            const float mean = grip > 0.0f ? sum / grip : 0.0f;
            for (int b = a; b < axles && m_axle[b].bogie == ax.bogie; ++b)
                held[2 * b + s] = on[b] * lerpf(m_wheels[2 * b + s].compression, mean, ax.even);
        }
    }
    // Two wheels on one axle, or on one bar: when the inner one has nothing
    // left to give it comes up off the road, and the axle can lean on the outer
    // one no further. That, and not a stiffer spring, is where a truck tips.
    for (int a = 0; a < axles; ++a) {
        const ChassisAxle& ax = m_axle[a];
        for (int s = 0; s < 2; ++s) {
            const int i = 2 * a + s, j = i ^ 1;
            WheelState& w = m_wheels[i];
            const bool light = !w.contact || ax.springK * held[i] + ax.arb * (held[i] - held[j]) <= 0.0f;
            if (!light || !m_wheels[j].contact || held[j] <= 0.0f) continue;
            held[i] = ax.arb * held[j] / (ax.springK + ax.arb);
            if (w.contact && held[i] < w.compression) continue;    // still on its way there
            w.contact = false;
            w.compression = std::min(held[i], ax.restLength);
            w.pos = m_pos + rotate(m_rot, anchorOf(i)) - up * (ax.restLength - w.compression);
            w.contactPoint = w.pos - w.contactNormal * tyreRadius(i);
        }
    }
}

void Vehicle::springForces(Vec3& F, Vec3& T, const Vec3* contactN) {
    float held[kMaxWheels];
    for (int i = 0; i < m_wheelsN; ++i) held[i] = m_wheels[i].compression;
    if (m_def) balance(held);   // the seven cars were tuned without it
    for (int i = 0; i < m_wheelsN; ++i) {
        WheelState& w = m_wheels[i];
        const ChassisAxle& ax = m_axle[i / 2];
        if (!w.contact) { w.load = 0.0f; continue; }

        const float comp = held[i];
        const float over = w.compression - ax.travel;
        float N = ax.springK * comp;
        if (over > 0.0f) N += ax.springK * spec.sus.bumpStopRate * over;

        // The bar feeds on the difference across the axle, so it adds load to
        // the compressed (outside) corner and takes it off the inside one. That
        // is the whole mechanism behind tuning balance with roll bars.
        N += ax.arb * (comp - held[i ^ 1]);

        const float vComp = -dot(pointVel(w.contactPoint), contactN[i]);
        N += (vComp > 0.0f ? ax.dampBump : ax.dampReb) * vComp;

        N = clampf(N, 0.0f, spec.mass * kGravity * 6.0f);
        w.load = N;
        const Vec3 f = contactN[i] * N;
        F += f;
        T += cross(w.contactPoint - m_pos, f);
        m_forces.spring[i] = f;
    }
}

// A trailer nobody has hold of stands on its two legs behind the kingpin.
void Vehicle::addLegs(Vec3& F, Vec3& T) {
    const float damp = 0.8f * std::sqrt(m_legK * 0.5f * m_hitchUp / kGravity);
    for (int s = -1; s <= 1; s += 2) {
        const Vec3 foot = m_pos + rotate(m_rot, Vec3((float)s * 0.35f * spec.bodyWidth, m_sink + m_pitch * m_legZ - spec.cgHeight - 0.01f, m_legZ) - m_centre);
        const float deep = surfaceUnder(foot, foot.y + 0.5f) - foot.y;
        if (deep <= 0.0f) continue;
        const Vec3 v = pointVel(foot);
        const float N = std::max(m_legK * deep - damp * v.y, 0.0f);
        const Vec3 slide(v.x, 0.0f, v.z);
        const Vec3 f = Vec3(0.0f, N, 0.0f) - slide * (0.6f * N / std::max(length(slide), 0.15f));
        F += f;
        T += cross(foot - m_pos, f);
    }
}

void Vehicle::solveForces(float dt, const CarInput& in, Vec3& F, Vec3& T) {
    // `r` is now per wheel: a flat tyre is a smaller one. See tyreRadius().
    const Vec3  up = rotate(m_rot, Vec3(0, 1, 0));
    const Vec3  fwd = forward();
    const float brake = m_brake = airPressure(dt, saturate(in.brake));
    const float hand = parkingBrake(in);

    updateSteering(dt, in);
    updateAids(dt, in);

    const Vec3 gravity(0.0f, -spec.mass * kGravity, 0.0f);
    F = gravity;
    T = Vec3();
    for (int i = 0; i < m_wheelsN; ++i) m_forces.spring[i] = m_forces.tyre[i] = Vec3();

    // ---- 1. suspension geometry -------------------------------------------
    // Where each wheel sits this step, and how far its spring is squashed.
    Vec3  contactN[kMaxWheels];
    for (int i = 0; i < m_wheelsN; ++i) {
        WheelState& w = m_wheels[i];
        const ChassisAxle& ax = m_axle[i / 2];
        const Vec3 anchor = m_pos + rotate(m_rot, anchorOf(i));
        const float surf = surfaceUnder(anchor, anchor.y, m_wheelSink[i]);
        const Vec3 n = surfaceNormal(anchor, anchor.y);
        const Vec3 plane(anchor.x, surf, anchor.z);
        const float r = tyreRadius(i);

        // Ray from the top mount along the strut, onto the local ground
        // plane. On flat ground this is (anchor.y - surf - r) / up.y, the
        // old 1/cos tilt term. On a slope the same arithmetic is the
        // distance to the plane, so the spring and the tyre push along n
        // and gravity is left with a downhill component.
        const float den = std::max(dot(n, up), 0.20f);
        const float reach = (dot(n, anchor - plane) - r) / den;
        const float comp = ax.restLength - reach;
        const float slack = ax.droop > 0.0f ? -ax.droop : 0.0f;

        // Past seventy degrees of lean it is the box that lies on the road.
        w.contact = comp > slack && (!m_def || up.y > 0.34f);
        w.compression = clampf(comp, slack, ax.restLength);
        w.pos = anchor - up * (ax.restLength - w.compression);
        contactN[i] = n;
        w.contactNormal = n;
        w.contactPoint = w.pos - n * r;
    }

    // ---- 2. springs, dampers, anti roll bars -------------------------------
    springForces(F, T, contactN);

    // ---- 3. tyres ----------------------------------------------------------
    // Forces first, powertrain second: the clutch solver has to be told what
    // the road is already doing to the driven wheels before it decides how much
    // torque to send them.
    float roadTorque[kMaxWheels] = {};   // road + brakes + rolling resistance
    float tyreK[kMaxWheels] = {};        // dFx/domega, folded into the wheel step
    float brakeMag[kMaxWheels] = {};

    // Standing on its brakes: come to rest as a whole (a patch may be still for
    // an instant in the middle of a spin), and not asked to go, or asked by less
    // than the brakes of the driven wheels hold. A hull that has left the bed
    // is not: no brake holds a current.
    bool idle = m_drivePedal < 0.05f;
    if (!idle && hand > 0.01f) {
        idle = true;
        for (int i = 0; i < m_wheelsN; ++i) {
            const ChassisAxle& ax = m_axle[i / 2];
            if (ax.driven && std::fabs(m_driveTorque[i]) >= 0.5f * ax.hand * hand * spec.handbrake) idle = false;
        }
    }
    const bool parked = brake + hand > 0.01f && idle &&
                        lengthXZ(m_vel) + 2.0f * std::fabs(m_angVel.y) < 0.15f && !(m_waterFrac > 0.22f && airborne());

    for (int i = 0; i < m_wheelsN; ++i) {
        WheelState& w = m_wheels[i];
        const ChassisAxle& ax = m_axle[i / 2];
        const TyreSpec& rubber = ax.tyre;
        const float r = tyreRadius(i);

        // What a puncture actually costs. Three numbers, and between them they
        // are the whole feel of a flat: a soft carcass cannot hold a slip angle
        // (grip), a folded sidewall ploughs (rolling resistance), and the two
        // together on ONE corner are what drags the car toward that side - the
        // pull is never applied as a force, it is the other wheels winning.
        const float infl = w.inflation;
        float flatGrip = lerpf(0.42f, 1.0f, infl);
        float flatRoll = lerpf(11.0f, 1.0f, infl);

        // A bent corner is a tyre standing on its shoulder: less patch, less
        // grip. A missing one is steel on tarmac - it will not steer, it will
        // not drive, and it drags like an anchor.
        flatGrip *= lerpf(1.0f, 0.55f, saturate(std::fabs(w.camber) / 0.42f));
        if (w.lost) {
            flatGrip = 0.14f;
            flatRoll = 26.0f;
        }

        // Standing water on the patch. The spec mu is dry; even a shallow
        // ford takes a slice, and a wheel under the surface is a paddle.
        if (w.contact && m_waterY > w.contactPoint.y + 0.02f) {
            const float puddle = saturate((m_waterY - w.contactPoint.y) / 0.12f);
            flatGrip *= lerpf(1.0f, 0.55f, puddle);
            flatRoll *= lerpf(1.0f, 2.4f, puddle);
        }

        float bt = spec.brakeTorque * 0.5f *
                   ax.brake * std::min(brake, m_faults.brakeLine[i]) *
                   (1.0f - (spec.abs && spec.absFine > 0.0f ? lerpf(m_absHold[i], m_absRace[i], spec.absFine) : m_absHold[i]));
        // The aid does not lock what it brakes: a sliding front tyre steers nothing.
        bt += spec.brakeTorque * spec.escBrake * m_escBrake[i] * m_faults.brakeLine[i] * saturate((w.slipRatio + 0.22f) / 0.10f);
        if (ax.hand > 0.0f) bt += spec.handbrake * 0.5f * ax.hand * hand;   // never ABS'd
        brakeMag[i] = bt;

        if (!w.contact) {
            w.fx = w.fy = 0.0f;
            w.slipRatio = 0.0f;
            w.skid = 0.0f;
            w.afloat = w.waterDrag = 0.0f;
            roadTorque[i] = -bt * clampf(w.omega * 2.0f, -1.0f, 1.0f);
            continue;
        }

        const Vec3 n = contactN[i];
        Vec3 wf = normalizeSafe(projectOnPlane(rotate(m_rot * Quat::rotY(w.steer + w.toe),
                                                      Vec3(0, 0, 1)), n), fwd);
        const Vec3 wr = normalizeSafe(cross(n, wf), right());

        const Vec3 pv = pointVel(w.contactPoint);
        const float vLong = dot(pv, wf);
        const float vLat = dot(pv, wr);

        // A puddle under this one wheel. The sea, where it is a ford, has its
        // own term above and is not taken twice.
        w.afloat = w.waterDrag = 0.0f;
        Vec3 waterF;
        if (m_wheelWater[i] > 0.0f && !w.lost && m_waterY <= w.contactPoint.y + 0.02f) {
            const Vec3 flat = projectOnPlane(pv, n);
            const float over = length(flat);
            const TyreWater tw = tyrewater::at(m_wheelWater[i], over, rubber.width, tyrewater::pressure(ax.nominal, infl));
            flatGrip *= tw.grip;
            w.afloat = 1.0f - tw.contact;
            // Never more than would stop this corner.
            w.waterDrag = std::min(tw.drag, ax.mass * over / dt);
            if (over > 0.01f) waterF = flat * (-w.waterDrag / over);
        }

        const float ref = tyre::slipFloor(vLong);
        w.slipRatio = (w.omega * r - vLong) / ref;
        tyre::relaxSlipAngle(rubber, vLong, vLat, dt, w.slipAngle);

        const float mu = tyre::friction(rubber, m_grip, m_wheelGrip[i], flatGrip, w.load, ax.nominal);
        const float limit = mu * w.load;
        const tyre::Force push = tyre::force(rubber, mu, w.load, w.slipRatio, w.slipAngle, w.camber);
        float fx = push.x, fy = push.y;

        // A tyre that slides along its length slides sideways with the same
        // rubber: the push is against the way the patch goes over the road, and
        // a locked wheel steers and holds next to nothing. That is what folds a
        // rig up. (The seven cars keep the plain budget above.)
        const float slid = m_def ? saturate((std::fabs(w.slipRatio) - 0.15f) / 0.45f) : 0.0f;
        if (slid > 0.0f) {
            const float gx = w.omega * r - vLong, gy = -vLat;
            const float g = limit * std::fabs(std::sin(rubber.Clong * std::atan(rubber.Blong * w.slipRatio))) / std::max(std::sqrt(gx * gx + gy * gy), 0.05f);
            fx = lerpf(fx, g * gx, slid);
            fy = lerpf(fy, g * gy, slid);
        }

        // The lateral force may never do more than stop the sideways motion of
        // the corner it acts on. Without this cap a stiff tyre at a low speed
        // pushes the car past zero and rings at the step frequency.
        const float fyCap = ax.mass * std::fabs(vLat) / dt + 1.0f;
        fy = clampf(fy, -fyCap, fyCap);

        // Slip is a speed, so a tyre made of slip alone lets go of a hill
        // slowly. On a vehicle standing on its brakes the tread winds up like a
        // spring and holds: across, up to what the road will bear, on every
        // wheel; along, where there is a brake, up to what that brake holds
        // against what the shafts bring.
        const bool stands = parked && bt > 0.0f;
        if (parked) {
            const float k = ax.nominal / 0.015f, c = 1.2f * std::sqrt(k * ax.mass);
            Vec3& s = m_stick[i];
            s.y = clampf(s.y + vLat * dt, -limit / k, limit / k);
            fy = clampf(-k * s.y - c * vLat, -limit, limit);
            if (stands) {
                const float lo = clampf((m_driveTorque[i] - bt) / r, -limit, limit);
                const float hi = clampf((m_driveTorque[i] + bt) / r, -limit, limit);
                s.x = clampf(s.x + vLong * dt, -hi / k, -lo / k);
                fx = clampf(-k * s.x - c * vLong, lo, hi);
                w.omega = 0.0f;
            }
        } else {
            m_stick[i] = Vec3();
        }

        w.fx = fx;
        w.fy = fy;
        Vec3 f = wf * fx + wr * fy;
        if (w.waterDrag > 0.0f) f += waterF;
        F += f;
        T += cross(w.contactPoint - m_pos, f);
        m_forces.tyre[i] = f;

        tyreK[i] = tyre::spinStiffness(rubber, mu, w.load, w.slipRatio, r, ref);
        // But the road may only stop the slip, not throw the wheel out the other
        // side of it: a light wheel past the peak did, and then a car standing
        // still pushed against itself with half its weight, a new way every
        // step. (On the move the seven cars are tuned with it.)
        const float slipW = std::fabs(w.omega - vLong / r);
        if (slipW > 1.0e-4f && std::fabs(vLong) < 0.5f && m_drivePedal < 0.05f) tyreK[i] = std::max(tyreK[i], std::fabs(fx) * r / slipW - rubber.inertia / dt);

        const float roll = -rubber.rollResist * flatRoll * m_wheelRoll[i] * w.load * r *
                           clampf(w.omega * 2.0f, -1.0f, 1.0f);
        roadTorque[i] = stands ? 0.0f : -fx * r + roll - bt * clampf(w.omega * 2.0f, -1.0f, 1.0f);
        // The wedge lifts ahead of the axle, and so turns a floating wheel back:
        // it slows down while the car does not.
        if (w.afloat > 0.0f && !stands)
            roadTorque[i] -= 0.05f * w.afloat * w.load * r * clampf(w.omega * 2.0f, -1.0f, 1.0f);

        w.skid = tyre::skid(w.slipRatio, w.slipAngle);
    }

    // ---- 4. powertrain -----------------------------------------------------
    AxleState ax;
    int driven = 0;
    float sumOmega = 0.0f, sumInertia = 0.0f, sumLoad = 0.0f;
    float shaftOmega[kMaxWheels] = {};   // of what the differential is turning
    for (int i = 0; i < m_wheelsN; ++i) {
        if (!m_axle[i / 2].driven) continue;
        const bool cut = m_faults.shaft[i];
        sumOmega += shaftOmega[i] = cut ? m_stub[i] : m_wheels[i].omega;
        sumInertia += m_axle[i / 2].tyre.inertia;
        if (!cut) sumLoad += roadTorque[i];
        ++driven;
    }
    ax.omega = driven ? sumOmega / (float)driven : 0.0f;
    ax.inertia = std::max(sumInertia, 0.05f);   // wheels only: the mass of the
    ax.load = sumLoad;                          // car arrives through the tyre

    DriveInput di;
    // TCS also lifts the pedal the engine sees, not just the torque at the
    // wheel: cutting spark is how a real ECU does the first half of it, and
    // the per-wheel cut below is the brake-on-the-spinner half.
    float tcsPedal = saturate(in.throttle);
    if (spec.tcs && tcsPedal > 0.04f) {
        float worst = 0.0f;
        for (int i = 0; i < m_wheelsN; ++i)
            if (m_axle[i / 2].driven) worst = std::max(worst, m_wheels[i].slipRatio);
        const float tcsSlip = spec.tcsSlip * (m_slideMeant > 0.0f ? 2.5f : 1.0f);
        if (worst > tcsSlip) {
            tcsPedal *= lerpf(1.0f, 0.22f,
                              saturate((worst - tcsSlip) / 0.28f));
            m_tcsLit = true;
        }
    }
    if (m_escCut > 0.001f) tcsPedal *= 1.0f - m_escCut;
    di.throttle = m_drivePedal = tcsPedal;
    di.clutch = saturate(in.clutch);
    di.shiftUp = in.shiftUp;
    di.shiftDown = in.shiftDown;
    di.gearRequest = in.gearRequest;
    di.ignition = in.ignition;
    di.starter = in.starter;
    di.autoClutch = in.autoClutch;
    // The brake pedal brings the engine brake in with it, and the ABS takes it
    // out again: on a wet road it locks an empty drive axle by itself.
    di.engineBrake = std::max(saturate(in.engineBrake), brake > 0.05f ? 0.6f : 0.0f);
    for (int i = 0; i < m_wheelsN; ++i)
        if (m_axle[i / 2].driven) di.engineBrake = std::min(di.engineBrake, 1.0f - m_absHold[i]);

    float driveTorque[kMaxWheels] = {};
    if (m_powered) {
        const PowertrainOut& o = m_pt.update(dt, di, ax);
        if (m_axle[0].driven)
            m_pt.splitFront(o.frontTorque, shaftOmega[WheelFL], shaftOmega[WheelFR],
                            driveTorque[WheelFL], driveTorque[WheelFR]);
        // The axles behind it, however many are driven, then each one's wheels.
        int rear[kMaxWheels / 2], rears = 0;
        float turn[kMaxWheels / 2], share[kMaxWheels / 2];
        for (int a = 1; a < m_wheelsN / 2; ++a)
            if (m_axle[a].driven) { turn[rears] = 0.5f * (shaftOmega[2 * a] + shaftOmega[2 * a + 1]); rear[rears++] = 2 * a; }
        if (rears) m_pt.splitAxles(o.rearTorque, turn, rears, share);
        for (int k = 0; k < rears; ++k)
            m_pt.splitRear(share[k], shaftOmega[rear[k]], shaftOmega[rear[k] + 1],
                           driveTorque[rear[k]], driveTorque[rear[k] + 1]);
        for (int i = 0; i < m_wheelsN; ++i)
            driveTorque[i] *= (1.0f - m_tcsCut[i]);
        // What is left of a broken shaft is a wheel off the ground: it takes
        // the torque that turns it and the car gets none.
        for (int i = 0; i < m_wheelsN; ++i) {
            if (!m_faults.shaft[i]) { m_stub[i] = m_wheels[i].omega; continue; }
            m_stub[i] += driveTorque[i] / m_axle[i / 2].tyre.inertia * dt;
            m_stub[i] = damp(m_stub[i], 0.0f, 0.5f, dt);
            driveTorque[i] = 0.0f;
        }
    }
    for (int i = 0; i < m_wheelsN; ++i) m_driveTorque[i] = driveTorque[i];

    // ---- 5. wheel speeds ---------------------------------------------------
    for (int i = 0; i < m_wheelsN; ++i) {
        WheelState& w = m_wheels[i];
        // The tyre and the brake are both folded into the denominator, which is
        // what an implicit step would have done with them. Explicitly they are
        // stiff enough to blow a 0.9 kg m^2 wheel through the whole slip range
        // in one step and ring for ever.
        const float brakeK = (std::fabs(w.omega) < 0.5f) ? brakeMag[i] * 2.0f : 0.0f;
        const float denom = m_axle[i / 2].tyre.inertia + (tyreK[i] + brakeK) * dt;
        w.omega += (driveTorque[i] + roadTorque[i]) / denom * dt;
        w.spin = wrapPi(w.spin + w.omega * dt);
        // Camber sits between the steering and the spin: the wheel is tilted on
        // its strut and then spins about its own - now tilted - axle.
        w.rot = m_rot * Quat::rotY(w.steer + w.toe) * Quat::rotZ(w.camber) * Quat::rotX(w.spin);
    }

    // What the wheels did, so the rest is told apart from it below.
    Vec3 wheelF, wheelT;
    for (int i = 0; i < m_wheelsN; ++i) {
        m_forces.at[i] = m_wheels[i].contactPoint;
        const Vec3 f = m_forces.spring[i] + m_forces.tyre[i];
        wheelF += f;
        wheelT += cross(m_wheels[i].contactPoint - m_pos, f);
    }

    // ---- 6. aero and water -------------------------------------------------
    applyFluid(dt, F, T);
    if (!m_powered && !m_coupled && !m_legsGone && m_legK > 0.0f) addLegs(F, T);

    const Vec3 airVel = m_vel - m_wind;
    const float airSpeed = length(airVel);
    if (airSpeed > 0.05f)
        F += airVel * (-0.5f * kAirDensity * spec.dragArea * airSpeed);

    const float q = 0.5f * kAirDensity * sq(dot(m_vel, fwd));
    if (q > 1.0f) {
        const Vec3 front = m_pos + rotate(m_rot, Vec3(0, 0, m_axle[0].z));
        const Vec3 rearP = m_pos + rotate(m_rot, Vec3(0, 0, m_axle[m_wheelsN / 2 - 1].z));
        const Vec3 df = up * (-q * spec.downforceFront);
        const Vec3 dr = up * (-q * spec.downforceRear);
        F += df + dr;
        T += cross(front - m_pos, df) + cross(rearP - m_pos, dr);
    }

    m_sideG = damp(m_sideG, dot(F - gravity, right()) / std::max(spec.mass, 1.0f), 10.0f, dt);

    if (m_external) {
        // Someone else moves the body: hand them the forces instead. A parked
        // car is still held - as the force that would have bled it to rest.
        m_forces.body = F - gravity - wheelF;
        m_forces.bodyTorque = T - wheelT;
        if (brake + hand > 0.3f && m_drivePedal < 0.05f && lengthXZ(m_vel) < 0.35f &&
            !(m_waterFrac > 0.22f && airborne())) {
            m_forces.body += Vec3(m_vel.x, 0.0f, m_vel.z) * (-12.0f * spec.mass);
            const Vec3 wb = rotate(conjugate(m_rot), m_angVel);
            m_forces.bodyTorque += rotate(m_rot, Vec3(wb.x * m_inertia.x, wb.y * m_inertia.y, wb.z * m_inertia.z)) * -12.0f;
        }
    }
}

// ---- 7. integrate ----------------------------------------------------------
void Vehicle::moveVelocity(float dt, const Vec3& F, const Vec3& T) {
    m_vel += F * (dt / std::max(spec.mass, 1.0f));

    const Vec3 tb = rotate(conjugate(m_rot), T);
    Vec3 wb = rotate(conjugate(m_rot), m_angVel);
    wb += Vec3(tb.x / m_inertia.x, tb.y / m_inertia.y, tb.z / m_inertia.z) * dt;
    m_angVel = clampLength(rotate(m_rot, wb), 14.0f);
}

void Vehicle::movePosition(float dt, const CarInput& in) {
    m_pos += m_vel * dt;
    const Quat wq(m_angVel.x * 0.5f * dt, m_angVel.y * 0.5f * dt,
                  m_angVel.z * 0.5f * dt, 0.0f);
    const Quat dq = wq * m_rot;
    m_rot = normalize(Quat(m_rot.x + dq.x, m_rot.y + dq.y,
                           m_rot.z + dq.z, m_rot.w + dq.w));

    if (m_bodyCollide) {
        solveCollisions(dt);
        if (m_def) touchGround(dt);
    }

    // Parked cars must be parked. Below walking pace with the brake on, bleed
    // off what is left instead of letting the tyre model creep or shiver.
    // A hull that has left the bed is not parked: the handbrake cannot hold
    // a current, and damping XZ here would cancel Archimedes' leftover.
    if (!m_def && m_brake + parkingBrake(in) > 0.3f && m_drivePedal < 0.05f && lengthXZ(m_vel) < 0.35f &&
        !(m_waterFrac > 0.22f && airborne())) {
        m_vel = Vec3(damp(m_vel.x, 0.0f, 12.0f, dt), m_vel.y,
                     damp(m_vel.z, 0.0f, 12.0f, dt));
        m_angVel = dampV(m_angVel, Vec3(), 12.0f, dt);
    }
}

// ============================== contacts ====================================
static BodyContactKind classifyTouch(float energy, float vn, float vt) {
    if (energy > 120.0f && vn < -0.40f) return BodyContactKind::Impact;
    if (vt > 1.60f) return BodyContactKind::Scrape;
    return BodyContactKind::Rest;
}

static float scrapeWork(float mass, float vt) {
    return 0.5f * mass * vt * vt * 0.018f;
}

void Vehicle::pushContact(const BodyContact& c) {
    // Sub steps of the same overlap land on the same millimetres. Keep the
    // louder one so a 16 ms frame does not report the same wall sixteen times.
    for (BodyContact& e : m_contacts) {
        if (e.block != c.block) continue;
        if (lengthXZ(e.point - c.point) > 0.20f) continue;
        if (c.energy > e.energy || c.penetration > e.penetration + 1.0e-4f)
            e = c;
        return;
    }
    if (m_contacts.size() < 64) m_contacts.push_back(c);
}

void Vehicle::noteContact(const Vec3& point, const Vec3& normal, const Vec3& dir,
                          float energy, float speed, float radius) {
    BodyContact c;
    c.point = point;
    c.normal = normalizeSafe(normal, Vec3(0, 0, 1));
    c.dir = normalizeSafe(dir, c.normal * -1.0f);
    c.vn = -speed;
    c.vt = 0.0f;
    c.energy = std::max(energy, 0.0f);
    c.radius = clampf(radius, 0.08f, 1.2f);
    c.kind = classifyTouch(c.energy, c.vn, std::fabs(speed));
    pushContact(c);
}

void Vehicle::touchCorners(const SolidBox& b, int block,
                           const Vec3& side, const Vec3& fwd, float hx, float hz,
                           float midY, const Vec3& nrm, float pen, const Vec3& already) {
    const float xs[4] = { -hx,  hx, -hx,  hx };
    const float zs[4] = {  hz + m_bodyMid,  hz + m_bodyMid, -hz + m_bodyMid, -hz + m_bodyMid };
    for (int i = 0; i < 4; ++i) {
        const Vec3 p = m_pos + side * xs[i] + fwd * zs[i] + Vec3(0.0f, midY, 0.0f);
        if (std::fabs(p.x - b.center.x) > b.half.x + 0.03f) continue;
        if (std::fabs(p.z - b.center.z) > b.half.z + 0.03f) continue;
        if (lengthXZ(p - already) < 0.16f) continue;
        const Vec3 pv = pointVel(p);
        const float vn = dot(pv, nrm);
        const float vt = length(pv - nrm * vn);
        BodyContact c;
        c.point = p;
        c.normal = nrm;
        c.dir = nrm * -1.0f;
        c.penetration = pen;
        c.vn = vn;
        c.vt = vt;
        c.energy = 0.0f;
        c.radius = 0.12f;
        c.block = block;
        c.kind = (vt > 1.60f) ? BodyContactKind::Scrape : BodyContactKind::Rest;
        pushContact(c);
    }
}

// A vehicle on its side lies on its box: the eight corners against the ground.
// Upright none of them reaches it. A lattice does this for itself, and the
// chassis alone never needed it until something could tip over.
void Vehicle::touchGround(float dt) {
    if (up().y > 0.85f) return;
    const float lo = spec.groundClearance - spec.cgHeight, hi = spec.bodyHeight - spec.cgHeight;
    for (int c = 0; c < 8; ++c) {
        const Vec3 at((c & 1 ? 0.5f : -0.5f) * spec.bodyWidth, c & 2 ? hi : lo, (c & 4 ? 0.5f : -0.5f) * spec.bodyLength + m_bodyMid);
        const Vec3 p = m_pos + rotate(m_rot, at);
        const float deep = (m_heightFn ? m_heightFn(m_heightUser, p.x, p.z) : m_groundY) - p.y;
        if (deep <= 0.0f) continue;
        const Vec3 up1(0.0f, 1.0f, 0.0f);
        auto felt = [&](const Vec3& n) {       // kg behind a push along n here
            const Vec3 rn = rotate(conjugate(m_rot), cross(p - m_pos, n));
            return 1.0f / (1.0f / spec.mass + sq(rn.x) / m_inertia.x + sq(rn.y) / m_inertia.y + sq(rn.z) / m_inertia.z);
        };
        const Vec3 v = pointVel(p);
        const float m = felt(up1);
        const float j = m * std::max(-v.y + 0.15f * std::max(deep - 0.01f, 0.0f) / dt, 0.0f);
        if (j <= 0.0f) continue;
        if (v.y < -1.0f && m_impacts.size() < 64) {
            BodyImpact im;
            im.point = p; im.normal = up1; im.dir = up1 * -1.0f;
            im.energy = 0.5f * m * v.y * v.y; im.speed = -v.y;
            m_impacts.push_back(im);
        }
        addImpulse(up1 * j, p);
        const Vec3 slide(v.x, 0.0f, v.z);
        const float s = length(slide);
        if (s > 0.01f) addImpulse(slide * (-std::min(0.5f * j, felt(slide * (1.0f / s)) * s) / s), p);
    }
}

// ============================== collisions ==================================
// The body against the world boxes, as a rectangle in XZ with a height test.
//
// Flat, not solid, on purpose: the wheels own everything vertical, and letting
// the suspension and the body both push on the same top face is how a car ends
// up vibrating on a kerb. And a separating axis test rather than the obvious
// "is any corner of the car inside the box": a post thinner than the car sits
// between the corners and skewers a corner test - which is exactly what a row
// of roof posts is. The overlap is resolved along the axis of least
// penetration, which is also the contact normal.
void Vehicle::solveCollisions(float dt) {
    if (!m_blocks || m_blocks->empty()) return;

    const float clearance = std::min(spec.groundClearance, spec.bodyHeight * 0.5f);
    const float bodyFloor = m_pos.y - spec.cgHeight + clearance;
    const float bodyRoof = m_pos.y - spec.cgHeight + spec.bodyHeight;

    const Vec3 fwd = normalizeSafe(Vec3(forward().x, 0.0f, forward().z), Vec3(0, 0, 1));
    const Vec3 side = normalizeSafe(Vec3(right().x, 0.0f, right().z), Vec3(1, 0, 0));
    const float hx = spec.bodyWidth * 0.5f, hz = spec.bodyLength * 0.5f;
    const float reach = std::sqrt(hx * hx + hz * hz);
    const float ahead = m_bodyMid;       // a truck's box is not about its centre of mass

    for (size_t bi = 0; bi < m_blocks->size(); ++bi) {
        const SolidBox& b = (*m_blocks)[bi];

        // Vertical first, and it is a real test rather than a broad phase: a
        // high roof is something you drive under, a kerb something you drive
        // over, and neither is a wall.
        if (b.center.y + b.half.y <= bodyFloor + 0.02f) continue;
        if (b.center.y - b.half.y >= bodyRoof) continue;

        const Vec3 d3 = Vec3(b.center.x - (m_pos.x + fwd.x * ahead), 0.0f, b.center.z - (m_pos.z + fwd.z * ahead));
        if (lengthXZ(d3) > reach + lengthXZ(b.half) + 0.5f) continue;

        const Vec3 axes[4] = { side, fwd, Vec3(1, 0, 0), Vec3(0, 0, 1) };
        float bestPen = 1.0e9f;
        Vec3  bestAxis;
        bool  hit = true;
        for (int a = 0; a < 4 && hit; ++a) {
            const Vec3& ax = axes[a];
            const float carR = hx * std::fabs(dot(side, ax)) + hz * std::fabs(dot(fwd, ax));
            const float blkR = b.half.x * std::fabs(ax.x) + b.half.z * std::fabs(ax.z);
            const float dist = dot(d3, ax);
            const float overlap = carR + blkR - std::fabs(dist);
            if (overlap <= 0.0f) { hit = false; break; }
            if (overlap < bestPen) {
                bestPen = overlap;
                bestAxis = ax * (dist > 0.0f ? -1.0f : 1.0f);   // out of the block
            }
        }
        if (!hit) continue;

        // The contact acts where the car's own rectangle is closest to the
        // block, so clipping a post with a wing spins the car instead of
        // stopping it dead and square.
        const Vec3 rel(dot(d3, side), 0.0f, dot(d3, fwd));
        const Vec3 wp = m_pos + side * clampf(rel.x, -hx, hx) + fwd * (clampf(rel.z, -hz, hz) + ahead) +
                        Vec3(0.0f, (clearance + spec.bodyHeight) * 0.5f - spec.cgHeight, 0.0f);

        const Vec3 pv = pointVel(wp);
        const float vn = dot(pv, bestAxis);
        const Vec3 tang = pv - bestAxis * vn;
        const float vt = length(tang);
        const float midY = (clearance + spec.bodyHeight) * 0.5f - spec.cgHeight;

        // How wide the thing being hit is across the face that was hit. A post
        // puts everything through one point; a wall smears the same energy over
        // the whole nose. Nothing downstream can work that out from the energy.
        const float across = (std::fabs(bestAxis.x) > std::fabs(bestAxis.z)) ? b.half.z
                                                                            : b.half.x;
        const float contactR = clampf(std::min(across, b.half.y), 0.12f, 0.9f);

        auto writeTouch = [&](float energy, float load) {
            BodyContact c;
            c.point = wp;
            c.normal = bestAxis;
            c.dir = bestAxis * -1.0f;
            c.penetration = bestPen;
            c.vn = vn;
            c.vt = vt;
            c.energy = energy;
            c.load = load;
            c.radius = contactR;
            c.block = (int)bi;
            c.kind = classifyTouch(energy, vn, vt);
            if (c.kind == BodyContactKind::Scrape && c.energy < 80.0f)
                c.energy = scrapeWork(spec.mass, vt);
            pushContact(c);
            touchCorners(b, (int)bi, side, fwd, hx, hz, midY, bestAxis, bestPen, wp);
        };

        if (vn >= 0.0f) {
            m_pos += bestAxis * (bestPen * 0.8f);
            writeTouch(0.0f, 0.0f);
            continue;
        }

        const Vec3 rn = rotate(conjugate(m_rot), cross(wp - m_pos, bestAxis));
        const float ang = sq(rn.x) / m_inertia.x + sq(rn.y) / m_inertia.y +
                          sq(rn.z) / m_inertia.z;
        // The mass the contact really has to stop, and the energy that goes
        // into the two of them. Both are needed before anything is resolved:
        // they are what decides whether the block survives being hit.
        const float meff = 1.0f / std::max(1.0f / spec.mass + ang, 1.0e-9f);
        const float energy = 0.5f * meff * vn * vn;

        // A frangible block is asked first. If it gives way there is nothing
        // left to bounce off - but it does not come apart for free: whatever
        // energy it took to destroy comes straight out of the car's motion into
        // the wall, which is what stops a fence from being invisible and a
        // crash barrier from being a fence.
        // A crate has to be asked about a parking-speed nudge, not only a
        // crash. A fence that is still standing returns -1 and we bounce;
        // 4 J is a roll against the parking brake, not a tap on the pedal.
        if (m_barriers && energy > 4.0f) {
            const float eaten = m_barriers->barrierHit(
                (int)bi, wp, bestAxis, normalizeSafe(pv, bestAxis * -1.0f), energy, meff);
            if (eaten >= 0.0f) {
                const float left = std::max(vn * vn - 2.0f * eaten / meff, 0.0f);
                const float after = -std::sqrt(left);          // still closing, slower
                const float j = meff * (after - vn);
                addImpulse(bestAxis * j, wp);

                BodyImpact im;
                im.point = wp;
                im.normal = bestAxis;
                im.dir = bestAxis * -1.0f;
                im.energy = eaten;      // the bodywork only felt what it broke
                im.speed = -vn;
                im.radius = contactR;
                im.block = (int)bi;
                if (m_impacts.size() < 64) m_impacts.push_back(im);
                writeTouch(eaten, std::fabs(j) / std::max(dt, 1.0e-5f));
                continue;
            }
        }

        m_pos += bestAxis * (bestPen * 0.8f);

        const float j = -(1.0f + 0.12f) * vn / (1.0f / spec.mass + ang);
        addImpulse(bestAxis * j, wp);

        // What the bodywork felt. Anything gentler than a shopping trolley is
        // not worth telling the game about.
        if (energy > 120.0f && m_impacts.size() < 64) {
            BodyImpact im;
            im.point = wp;
            im.normal = bestAxis;
            im.dir = bestAxis * -1.0f;
            im.energy = energy;
            im.speed = -vn;
            im.radius = contactR;
            im.block = (int)bi;
            m_impacts.push_back(im);
        }

        writeTouch(energy, std::fabs(j) / std::max(dt, 1.0e-5f));

        // Scrape: kill some of the sliding along the wall, never more than the
        // normal impulse could hold.
        if (vt > 0.05f)
            addImpulse(normalize(tang) * -std::min(vt * spec.mass * 0.30f, j * 0.7f), wp);
    }
}

} // namespace pm
