#include "Chassis.h"
#include <cmath>

namespace pm {

static const float kGravity = 9.81f;
static const float kAirDensity = 1.225f;

// ============================== presets =====================================
// The outside of the car, in the order a tape measure finds it: wheelbase,
// tracks, tyre, the box, and the overhangs. The box is hung on the wheelbase by
// the overhangs, not centred on the weight - so the same call works out where
// its middle is once the front axle's share of the mass says where the CG is.
static void sizeUp(ChassisSpec& c, float wheelbase, float trackF, float trackR,
                   float tyreR, float tyreW, float L, float W, float H,
                   float clearance, float overhangF, float overhangR) {
    c.wheelbase = wheelbase;
    c.trackFront = trackF;    c.trackRear = trackR;
    c.tyre.radius = tyreR;    c.tyre.width = tyreW;
    c.bodyLength = L;         c.bodyWidth = W;         c.bodyHeight = H;
    c.groundClearance = clearance;
    c.bodyOffsetZ = 0.5f * ((1.0f - c.frontWeight) * wheelbase + overhangF -
                            c.frontWeight * wheelbase - overhangR);
}

// Springs read off as ride frequencies. The travel and the strut follow from
// them: a soft spring sits deep under its own car, and needs that much more
// strut on top of it or it lives on the bump stops.
static void springs(ChassisSpec& c, float freqF, float freqR, float bump, float rebound,
                    float barF, float barR, float spare = 0.10f) {
    c.sus.rideFreqFront = freqF;  c.sus.rideFreqRear = freqR;
    c.sus.bumpZeta = bump;        c.sus.reboundZeta = rebound;
    c.sus.antiRollFront = barF;   c.sus.antiRollRear = barR;
    const float w = TWO_PI * std::min(freqF, freqR);
    c.sus.travel = kGravity / (w * w) + spare;
    c.sus.restLength = c.sus.travel + 0.10f;
}

// Every kind has its own sheet, and the numbers on it are the ones that make a
// car drive like itself: where the weight is, how high, what it stands on, and
// how much of the driver's mistake the aids are allowed to clean up.
ChassisSpec carChassis(CarKind k) {
    ChassisSpec c;
    switch (k) {
    case CarKind::Hatchback:
        // Light, tall for its track, thin tyres. Everything it does it tells
        // you about first.
        c.mass = 1090.0f; c.frontWeight = 0.62f; c.cgHeight = 0.54f;
        sizeUp(c, 2.55f, 1.51f, 1.50f, 0.305f, 0.195f, 4.05f, 1.76f, 1.46f, 0.15f, 0.83f, 0.67f);
        springs(c, 1.28f, 1.46f, 0.28f, 0.55f, 0.14f, 0.24f);
        c.tyre.inertia = 0.75f; c.tyre.mu = 0.96f; c.tyre.combined = 0.5f; c.tyre.gripLong = 1.10f;
        c.tyre.Blat = 11.5f; c.tyre.relaxLat = 0.40f;
        c.steerMax = 37.0f * DEG2RAD; c.steerSpeed = 3.0f; c.steerReturn = 5.0f;
        c.steerFalloff = 0.34f;
        c.brakeTorque = 4400.0f; c.brakeBias = 0.66f; c.handbrake = 1900.0f;
        c.escCut = 0.50f;
        c.dragArea = 0.66f;
        break;

    case CarKind::HotHatch:
        // Stiff at the back on purpose: lift off and it is the rear tyre that
        // runs out first. ESC waits longer than anybody's mother would like.
        c.mass = 1390.0f; c.frontWeight = 0.62f; c.cgHeight = 0.50f;
        sizeUp(c, 2.63f, 1.57f, 1.55f, 0.325f, 0.235f, 4.28f, 1.82f, 1.43f, 0.13f, 0.88f, 0.77f);
        springs(c, 1.65f, 1.95f, 0.36f, 0.65f, 0.40f, 0.68f);
        c.tyre.inertia = 0.95f; c.tyre.mu = 1.12f; c.tyre.combined = 0.6f; c.tyre.gripLong = 1.10f;
        c.tyre.gripRear = 0.955f;
        c.tyre.Blat = 12.0f; c.tyre.relaxLat = 0.36f;
        c.steerMax = 36.0f * DEG2RAD; c.steerSpeed = 3.8f; c.steerReturn = 6.5f;
        c.steerFalloff = 0.32f;
        c.brakeTorque = 6000.0f; c.brakeBias = 0.64f; c.handbrake = 2600.0f;
        c.escYaw = 0.27f; c.escCut = 0.40f; c.tcsSlip = 0.22f;
        c.dragArea = 0.68f;
        break;

    case CarKind::Sports:
        // Mid engined: the mass is between the axles, the box is well ahead of
        // it, and it turns in about as fast as the hands can.
        c.mass = 1180.0f; c.frontWeight = 0.41f; c.cgHeight = 0.43f;
        sizeUp(c, 2.48f, 1.58f, 1.58f, 0.32f, 0.245f, 4.16f, 1.86f, 1.16f, 0.115f, 1.00f, 0.68f);
        springs(c, 1.95f, 2.10f, 0.40f, 0.70f, 0.60f, 0.45f, 0.11f);
        c.rollInertiaScale = 0.60f;
        c.tyre.inertia = 1.00f; c.tyre.mu = 1.24f; c.tyre.loadSens = 0.16f;
        c.tyre.combined = 0.5f; c.tyre.gripLong = 1.08f; c.tyre.gripRear = 1.10f;
        c.tyre.Blat = 13.0f; c.tyre.relaxLat = 0.32f;
        c.steerMax = 33.0f * DEG2RAD; c.steerSpeed = 4.8f; c.steerReturn = 8.0f;
        c.steerFalloff = 0.30f;
        c.brakeTorque = 7600.0f; c.brakeBias = 0.60f; c.handbrake = 2800.0f;
        c.escYaw = 0.14f; c.escCut = 0.50f; c.tcsSlip = 0.13f;
        c.dragArea = 0.68f; c.downforceFront = 0.14f; c.downforceRear = 0.24f;
        break;

    case CarKind::Muscle:
        c.mass = 1720.0f; c.frontWeight = 0.52f; c.cgHeight = 0.53f;
        sizeUp(c, 2.84f, 1.62f, 1.62f, 0.345f, 0.275f, 4.86f, 1.92f, 1.38f, 0.13f, 0.95f, 1.07f);
        springs(c, 1.20f, 1.28f, 0.24f, 0.48f, 0.35f, 0.20f);
        // Fat soft rears that spin and keep pulling while they do it: the
        // curve falls off slowly, so a burnout is a way of leaving.
        c.tyre.inertia = 1.40f; c.tyre.mu = 1.05f; c.tyre.gripRear = 1.07f;
        c.tyre.Blong = 7.0f; c.tyre.Clong = 1.32f; c.tyre.combined = 0.2f; c.tyre.gripLong = 1.12f;
        c.tyre.Blat = 10.5f; c.tyre.relaxLat = 0.48f;
        c.steerMax = 33.0f * DEG2RAD; c.steerSpeed = 1.6f; c.steerReturn = 4.0f;
        c.steerFalloff = 0.20f;
        c.brakeTorque = 8000.0f; c.handbrake = 5000.0f;
        c.dragArea = 0.78f; c.speedLimit = 252.0f / 3.6f;
        // A muscle car is allowed to light the rears and to step out: TCS and
        // ESC would sand that off. ABS stays, so a panic stop still steers.
        c.tcs = false; c.esc = false;
        break;

    case CarKind::Rally:
        c.mass = 1300.0f; c.frontWeight = 0.55f; c.cgHeight = 0.54f;
        sizeUp(c, 2.63f, 1.62f, 1.61f, 0.325f, 0.225f, 4.28f, 1.86f, 1.46f, 0.19f, 0.88f, 0.77f);
        springs(c, 1.55f, 1.65f, 0.34f, 0.60f, 0.12f, 0.28f, 0.20f);   // long legs, it jumps
        c.tyre.inertia = 0.95f; c.tyre.mu = 1.10f; c.tyre.loadSens = 0.16f;
        c.tyre.combined = 0.55f; c.tyre.gripRear = 1.02f; c.tyre.gripLong = 1.06f;
        // Gravel rubber on tarmac: no edge to it anywhere, which is why it can
        // be thrown sideways and caught.
        c.tyre.Blat = 11.0f; c.tyre.relaxLat = 0.36f;
        c.steerMax = 40.0f * DEG2RAD; c.steerSpeed = 4.4f; c.steerReturn = 7.0f;
        c.steerFalloff = 0.24f;
        c.brakeTorque = 6000.0f; c.brakeBias = 0.64f; c.handbrake = 4200.0f;
        c.dragArea = 0.80f;
        // Aids off: a locked rear and a spinning wheel ARE the handling.
        c.abs = false; c.tcs = false; c.esc = false;
        break;

    case CarKind::Van:
        // Springs for a load that is not there, hard tyres, and the wind on
        // two and a third metres of side.
        c.mass = 2100.0f; c.frontWeight = 0.57f; c.cgHeight = 0.80f;   // tall and tippy
        sizeUp(c, 3.30f, 1.73f, 1.72f, 0.345f, 0.225f, 5.40f, 2.02f, 2.35f, 0.18f, 0.95f, 1.15f);
        springs(c, 1.22f, 1.50f, 0.26f, 0.50f, 0.10f, 0.0f);
        c.rollInertiaScale = 0.85f;
        c.tyre.inertia = 1.40f; c.tyre.mu = 0.80f; c.tyre.rollResist = 0.018f;
        c.tyre.combined = 0.5f; c.tyre.gripLong = 1.06f;
        c.tyre.Blat = 9.0f; c.tyre.relaxLat = 0.60f;
        c.steerMax = 37.0f * DEG2RAD; c.steerSpeed = 1.25f; c.steerReturn = 2.8f;
        c.steerFalloff = 0.46f;
        c.brakeTorque = 7400.0f; c.handbrake = 3200.0f;
        c.escCut = 0.60f;
        c.dragArea = 1.26f;
        break;

    case CarKind::EV:
        // Two tonnes, all of it on the floor: it sits flat, it goes now, and it
        // still takes two tonnes of tyre to turn.
        c.mass = 1990.0f; c.frontWeight = 0.48f; c.cgHeight = 0.43f;   // battery floor
        sizeUp(c, 2.92f, 1.64f, 1.64f, 0.345f, 0.235f, 4.72f, 1.90f, 1.46f, 0.145f, 0.86f, 0.94f);
        springs(c, 1.45f, 1.55f, 0.36f, 0.65f, 0.40f, 0.28f);
        c.rollInertiaScale = 0.55f;
        c.tyre.inertia = 1.30f; c.tyre.mu = 1.02f; c.tyre.combined = 0.5f; c.tyre.gripLong = 1.08f;
        c.tyre.gripRear = 1.05f;
        c.tyre.Blat = 10.5f; c.tyre.relaxLat = 0.48f;
        c.steerSpeed = 2.6f; c.steerReturn = 5.0f;
        c.steerFalloff = 0.32f;
        c.brakeTorque = 8200.0f; c.handbrake = 3400.0f;
        c.escCut = 0.60f;
        c.dragArea = 0.58f; c.speedLimit = 225.0f / 3.6f;
        break;

    case CarKind::Sedan:
        // The one all the others are measured against.
        c.mass = 1400.0f; c.frontWeight = 0.60f; c.cgHeight = 0.53f;
        sizeUp(c, 2.75f, 1.58f, 1.57f, 0.32f, 0.215f, 4.72f, 1.83f, 1.45f, 0.15f, 0.92f, 1.05f);
        springs(c, 1.28f, 1.42f, 0.30f, 0.58f, 0.48f, 0.18f);
        c.tyre.mu = 0.99f; c.tyre.combined = 0.5f; c.tyre.gripLong = 1.12f;
        c.tyre.Blat = 10.0f; c.tyre.relaxLat = 0.50f;
        c.steerSpeed = 1.9f; c.steerReturn = 4.0f;
        c.steerFalloff = 0.32f;
        c.brakeTorque = 5600.0f; c.brakeBias = 0.64f;
        c.escCut = 0.60f;
        c.dragArea = 0.64f;
        break;

    case CarKind::Executive:
        // Soft over the bumps and held by its bars and dampers everywhere else:
        // the one car here that is comfortable and quick at once.
        c.mass = 1820.0f; c.frontWeight = 0.52f; c.cgHeight = 0.52f;
        sizeUp(c, 2.98f, 1.63f, 1.62f, 0.345f, 0.245f, 5.02f, 1.90f, 1.45f, 0.14f, 0.88f, 1.16f);
        springs(c, 1.12f, 1.22f, 0.40f, 0.72f, 0.85f, 0.55f);
        c.tyre.inertia = 1.35f; c.tyre.mu = 1.07f; c.tyre.combined = 0.5f; c.tyre.gripLong = 1.10f;
        c.tyre.gripRear = 1.02f;
        c.tyre.Blat = 10.5f; c.tyre.relaxLat = 0.46f;
        c.steerSpeed = 2.3f; c.steerReturn = 4.6f;
        c.steerFalloff = 0.32f;
        c.brakeTorque = 8400.0f; c.handbrake = 3200.0f;
        c.escYaw = 0.14f; c.escCut = 0.80f;
        c.dragArea = 0.62f; c.speedLimit = 251.0f / 3.6f;   // agreed between gentlemen
        break;

    case CarKind::Estate:
        // The sedan with a boot full of dog: a little more mass, a little more
        // of it behind, and the back springs to carry it.
        c.mass = 1530.0f; c.frontWeight = 0.56f; c.cgHeight = 0.55f;
        sizeUp(c, 2.79f, 1.58f, 1.57f, 0.32f, 0.215f, 4.78f, 1.83f, 1.48f, 0.15f, 0.92f, 1.07f);
        springs(c, 1.26f, 1.58f, 0.30f, 0.58f, 0.42f, 0.12f);
        c.tyre.mu = 0.955f; c.tyre.combined = 0.5f; c.tyre.gripLong = 1.10f;
        c.tyre.Blat = 9.8f; c.tyre.relaxLat = 0.50f;
        c.steerSpeed = 2.0f; c.steerReturn = 4.0f;
        c.steerFalloff = 0.32f;
        c.brakeTorque = 5800.0f; c.brakeBias = 0.61f;
        c.escCut = 0.60f;
        c.dragArea = 0.66f;
        break;

    case CarKind::SUV:
        // Four driven wheels, and nothing any of them can do about the height.
        c.mass = 1920.0f; c.frontWeight = 0.55f; c.cgHeight = 0.69f;
        sizeUp(c, 2.82f, 1.66f, 1.66f, 0.37f, 0.255f, 4.80f, 1.95f, 1.76f, 0.21f, 0.92f, 1.06f);
        springs(c, 1.25f, 1.34f, 0.28f, 0.55f, 0.28f, 0.12f, 0.13f);
        c.rollInertiaScale = 0.78f;
        c.tyre.inertia = 1.70f; c.tyre.mu = 0.94f; c.tyre.combined = 0.5f; c.tyre.gripLong = 1.10f;
        c.tyre.Blat = 9.5f; c.tyre.relaxLat = 0.58f;
        c.steerSpeed = 1.6f; c.steerReturn = 3.4f;
        c.steerFalloff = 0.34f;
        c.brakeTorque = 8000.0f; c.handbrake = 3400.0f;
        c.escCut = 0.70f;
        c.dragArea = 0.98f;
        break;

    case CarKind::Pickup:
        // Leaf springs made for a tonne, and no tonne on them: the back axle
        // is stiff, barely damped and barely loaded. It hops, and it is the
        // end that lets go first.
        c.mass = 2200.0f; c.frontWeight = 0.60f; c.cgHeight = 0.72f;
        sizeUp(c, 3.40f, 1.70f, 1.70f, 0.385f, 0.265f, 5.45f, 2.00f, 1.86f, 0.23f, 0.93f, 1.12f);
        springs(c, 1.20f, 2.20f, 0.26f, 0.50f, 0.28f, 0.0f, 0.14f);
        c.sus.dampRear = 0.40f;
        c.rollInertiaScale = 0.80f;
        c.tyre.inertia = 2.00f; c.tyre.mu = 0.84f; c.tyre.gripRear = 1.08f;
        c.tyre.combined = 0.65f; c.tyre.gripLong = 1.06f;
        c.tyre.Blat = 9.0f; c.tyre.relaxLat = 0.65f;
        c.steerMax = 36.0f * DEG2RAD; c.steerSpeed = 1.3f; c.steerReturn = 3.0f;
        c.steerFalloff = 0.34f;
        c.brakeTorque = 9000.0f; c.brakeBias = 0.66f; c.handbrake = 3800.0f;
        c.escYaw = 0.12f; c.escCut = 0.70f; c.tcsSlip = 0.14f;
        c.dragArea = 1.10f; c.speedLimit = 180.0f / 3.6f;
        break;

    case CarKind::Taxi:
        // The dampers gave up before the meter did.
        c.mass = 1460.0f; c.frontWeight = 0.59f; c.cgHeight = 0.55f;
        sizeUp(c, 2.75f, 1.58f, 1.57f, 0.32f, 0.215f, 4.72f, 1.83f, 1.45f, 0.15f, 0.92f, 1.05f);
        springs(c, 1.02f, 1.10f, 0.12f, 0.24f, 0.30f, 0.08f, 0.09f);
        c.tyre.mu = 0.95f; c.tyre.combined = 0.5f; c.tyre.gripLong = 1.06f;
        c.tyre.Blat = 9.0f; c.tyre.relaxLat = 0.65f;
        c.steerMax = 40.0f * DEG2RAD;           // it turns round in a side street
        c.steerSpeed = 1.4f; c.steerReturn = 3.0f;
        c.steerFalloff = 0.36f;
        c.brakeTorque = 5400.0f; c.brakeBias = 0.64f;
        c.escCut = 0.50f;
        c.dragArea = 0.70f;                     // the sign on the roof
        break;

    case CarKind::Police:
        // The same body as the taxi and nothing else in common with it.
        c.mass = 1680.0f; c.frontWeight = 0.55f; c.cgHeight = 0.53f;
        sizeUp(c, 2.75f, 1.58f, 1.57f, 0.32f, 0.215f, 4.72f, 1.83f, 1.45f, 0.15f, 0.92f, 1.05f);
        springs(c, 1.62f, 1.75f, 0.42f, 0.74f, 0.65f, 0.45f);
        c.tyre.inertia = 1.10f; c.tyre.mu = 1.10f; c.tyre.combined = 0.55f; c.tyre.gripLong = 1.12f;
        c.tyre.Blat = 11.5f; c.tyre.relaxLat = 0.40f;
        c.steerSpeed = 3.2f; c.steerReturn = 5.8f;
        c.steerFalloff = 0.30f;
        c.brakeTorque = 7600.0f; c.brakeBias = 0.60f; c.handbrake = 3400.0f;
        c.escYaw = 0.22f; c.escBrake = 0.32f; c.escCut = 0.40f;   // pursuit mode: late, light
        c.dragArea = 0.78f;                     // a bar of lamps in the wind
        break;

    case CarKind::Minibus:
        // Six metres of other people. Whatever is asked of it arrives late and
        // leans on the way.
        c.mass = 2850.0f; c.frontWeight = 0.52f; c.cgHeight = 0.95f;
        sizeUp(c, 3.75f, 1.76f, 1.72f, 0.35f, 0.225f, 6.10f, 2.05f, 2.65f, 0.18f, 1.00f, 1.35f);
        springs(c, 1.20f, 1.30f, 0.24f, 0.48f, 0.15f, 0.0f, 0.12f);
        c.rollInertiaScale = 0.90f;
        c.tyre.inertia = 1.60f; c.tyre.mu = 0.76f; c.tyre.rollResist = 0.018f;
        c.tyre.combined = 0.5f; c.tyre.gripLong = 1.02f;
        c.tyre.Blat = 8.5f; c.tyre.relaxLat = 0.68f;
        c.steerMax = 38.0f * DEG2RAD; c.steerSpeed = 0.95f; c.steerReturn = 2.2f;
        c.steerFalloff = 0.44f;
        c.brakeTorque = 8600.0f; c.brakeBias = 0.58f; c.handbrake = 4600.0f;
        c.escCut = 0.70f;
        c.dragArea = 1.75f; c.speedLimit = 145.0f / 3.6f;
        break;

    case CarKind::BoxTruck:
        // A wardrobe on a ladder. Nothing happens quickly, including stopping.
        c.mass = 4200.0f; c.frontWeight = 0.46f; c.cgHeight = 1.12f;
        sizeUp(c, 3.80f, 1.78f, 1.72f, 0.385f, 0.235f, 6.60f, 2.20f, 3.05f, 0.22f, 1.05f, 1.75f);
        springs(c, 1.16f, 1.40f, 0.24f, 0.46f, 0.12f, 0.0f, 0.14f);
        c.rollInertiaScale = 0.95f;
        c.tyre.inertia = 3.20f; c.tyre.mu = 0.65f; c.tyre.rollResist = 0.014f;
        c.tyre.combined = 0.5f; c.tyre.gripRear = 1.15f;    // two to a side
        c.tyre.Blat = 8.0f; c.tyre.relaxLat = 0.80f;
        c.steerMax = 40.0f * DEG2RAD; c.steerSpeed = 0.62f; c.steerReturn = 1.5f;
        c.steerFalloff = 0.40f; c.steerFalloffSpeed = 28.0f;
        c.brakeTorque = 9800.0f; c.brakeBias = 0.52f; c.handbrake = 7500.0f;
        c.escCut = 0.70f;
        c.dragArea = 3.40f; c.speedLimit = 130.0f / 3.6f;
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
void Vehicle::init(CarKind k) {
    CarSetup s = carSetup(k);
    init(s.pt, s.ch, true);
}

void Vehicle::init(const PowertrainSpec& ptSpec, const ChassisSpec& ch, bool running) {
    spec = ch;
    m_pt.init(ptSpec, running);
    rebuild();
    place(Vec3(0, 0, 0), 0.0f);
}

// Everything derived from the spec sheet lives here, so a spec can be edited at
// runtime and the car re-derived without touching the state.
void Vehicle::rebuild() {
    const float L = std::max(spec.wheelbase, 0.5f);
    const float fw = clampf(spec.frontWeight, 0.2f, 0.8f);
    // Static load fractions fix where the centre of mass sits: the front axle
    // carries `fw`, so the CG is that much closer to the front.
    const float toRear  = fw * L;            // CG -> rear axle
    const float toFront = L - toRear;        // CG -> front axle

    for (int i = 0; i < WheelCount; ++i) {
        const bool  front = wheelIsFront(i);
        const float corner = spec.mass * (front ? fw : 1.0f - fw) * 0.5f;
        const float freq   = front ? spec.sus.rideFreqFront : spec.sus.rideFreqRear;

        // k from a ride frequency: omega^2 * m. A 1.5 Hz corner under 400 kg is
        // ~36 kN/m whatever the car weighs, which is the point.
        const float k = corner * sq(TWO_PI * std::max(freq, 0.3f));
        const float critical = 2.0f * std::sqrt(k * corner);
        m_springK[i]  = k;
        const float axle = front ? spec.sus.dampFront : spec.sus.dampRear;
        m_dampBump[i] = spec.sus.bumpZeta    * critical * axle;
        m_dampReb[i]  = spec.sus.reboundZeta * critical * axle;
        m_arb[i]      = k * (front ? spec.sus.antiRollFront : spec.sus.antiRollRear);

        const float track = front ? spec.trackFront : spec.trackRear;
        const float x = (wheelIsLeft(i) ? -0.5f : 0.5f) * track;
        const float z = front ? toFront : -toRear;

        // The top mount is placed so that at static load the CG ends up exactly
        // at `cgHeight`. Spawning the car is then a no-op for the springs
        // instead of a drop test.
        const float staticComp = corner * kGravity / k;
        const float anchorY = (spec.tyre.radius - spec.cgHeight) +
                              (spec.sus.restLength - staticComp);
        m_anchor[i] = Vec3(x, anchorY, z);
    }

    m_nominalLoad = std::max(spec.mass * kGravity * 0.25f, 100.0f);

    // Inertia about the body axes. Roll is scaled down because the heavy parts
    // (engine, gearbox, floor, fuel) sit low, not spread through a solid box.
    const float W = spec.bodyWidth, H = spec.bodyHeight, Ln = spec.bodyLength;
    m_inertia = Vec3(spec.mass * (H * H + Ln * Ln) / 12.0f,                 // pitch, about X
                     spec.mass * (W * W + Ln * Ln) / 12.0f,                 // yaw,   about Y
                     spec.mass * (W * W + H * H) / 12.0f * spec.rollInertiaScale);
}

void Vehicle::place(const Vec3& groundPos, float yaw) {
    m_rot = Quat::rotY(yaw);
    m_pos = Vec3(groundPos.x, groundPos.y + spec.cgHeight, groundPos.z);
    m_vel = Vec3();
    m_angVel = Vec3();
    m_steer = 0.0f;
    for (int i = 0; i < WheelCount; ++i) {
        m_absHold[i] = 0.0f;
        m_tcsCut[i] = 0.0f;
        m_escBrake[i] = 0.0f;
    }
    m_escDemand = 0.0f;
    m_absLit = m_tcsLit = m_escLit = false;
    m_waterFrac = 0.0f;
    m_flood = 0.0f;
    m_intakeWet = false;

    const float fw = clampf(spec.frontWeight, 0.2f, 0.8f);
    for (int i = 0; i < WheelCount; ++i) {
        WheelState& w = m_wheels[i];
        const float corner = spec.mass * (wheelIsFront(i) ? fw : 1.0f - fw) * 0.5f;
        const float comp = corner * kGravity / m_springK[i];
        // Damage survives a respawn: putting the car back on its wheels is the
        // game's business, and it does that by repairing it, not by moving it.
        const float infl = w.inflation, cam = w.camber;
        const bool gone = w.lost;
        w = WheelState();
        w.inflation = infl;
        w.camber = cam;
        w.lost = gone;
        w.compression = comp;
        w.load = corner * kGravity;
        w.contact = true;
        w.pos = m_pos + rotate(m_rot, m_anchor[i]) -
                rotate(m_rot, Vec3(0, 1, 0)) * (spec.sus.restLength - comp);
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

float Vehicle::skid() const {
    float s = 0.0f;
    for (int i = 0; i < WheelCount; ++i) s = std::max(s, m_wheels[i].skid);
    return s;
}

bool Vehicle::airborne() const {
    for (int i = 0; i < WheelCount; ++i) if (m_wheels[i].contact) return false;
    return true;
}

void Vehicle::setWater(float surfaceY, float density, const Vec3& current) {
    m_waterY = surfaceY;
    m_waterRho = clampf(density, 200.0f, 2000.0f);
    m_waterCur = current;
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
        spec.bodyOffsetZ + spec.bodyLength * 0.34f));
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
            const Vec3 c = m_pos + rotate(m_rot, Vec3(ix * hx, hy,
                                                      spec.bodyOffsetZ + iz * hz));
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
    return m_pos + rotate(m_rot, Vec3(x, -spec.cgHeight, 0.10f));
}

// Feet level inside the cabin - the character stands at its feet, so that is
// what the seat has to hand back.
Vec3 Vehicle::seatPoint(bool leftSide) const {
    const float x = 0.36f * (leftSide ? -1.0f : 1.0f);
    return m_pos + rotate(m_rot, Vec3(x, -spec.cgHeight + 0.32f, -0.05f));
}

// ============================== steering ====================================
void Vehicle::updateSteering(float dt, const CarInput& in) {
    // Less lock at speed. Without this the same stick deflection that parks the
    // car would spin it at 120 km/h, and no amount of tyre tuning saves that.
    const float sp = std::fabs(speed());
    const float limit = lerpf(1.0f, spec.steerFalloff,
                              saturate(sp / std::max(spec.steerFalloffSpeed, 1.0f)));
    const float target = clampf(in.steer, -1.0f, 1.0f) * limit;

    // Coming back to centre is quicker than steering out - the caster does that
    // for a real driver, and the hands only have to let go.
    const bool returning = std::fabs(target) < std::fabs(m_steer) && target * m_steer >= 0.0f;
    const float rate = (returning ? spec.steerReturn : spec.steerSpeed) /
                       std::max(spec.steerMax, 0.01f);
    m_steer = moveTowards(m_steer, target, rate * dt);

    // Ackermann: on the same circle the inside wheel is on a smaller radius and
    // must turn further, or it drags sideways at parking speed.
    const float inner = m_steer * spec.steerMax;
    float outer = inner;
    if (std::fabs(inner) > 1.0e-4f) {
        const float radius = spec.wheelbase / std::tan(std::fabs(inner));
        const float geo = std::atan(spec.wheelbase / (radius + spec.trackFront));
        outer = signf(inner) * lerpf(std::fabs(inner), geo, saturate(spec.ackermann));
    }
    const bool right = m_steer >= 0.0f;
    m_wheels[WheelFR].steer = right ? inner : outer;
    m_wheels[WheelFL].steer = right ? outer : inner;
    m_wheels[WheelRL].steer = 0.0f;
    m_wheels[WheelRR].steer = 0.0f;
}

// ABS, TCS and ESC. They all read LAST FRAME's slip and yaw: the tyre step
// that is about to run has not happened yet, and waiting for it would mean
// the aid always acted one step late on numbers it had just created. A
// 240 Hz step is short enough that last frame is "now" as far as a pump
// and a valve are concerned.
void Vehicle::updateAids(float dt, const CarInput& in) {
    const float brake = saturate(in.brake);
    const float hand  = saturate(in.handbrake);
    const float pedal = saturate(in.throttle);
    const float v     = lengthXZ(m_vel);
    const DriveLayout layout = m_pt.spec().layout;
    const bool driveFront = layout != DriveLayout::RWD;
    const bool driveRear  = layout != DriveLayout::FWD;

    // ---- ABS: dump pressure on a wheel whose slip has gone past the peak --
    // Below walking pace the valves open again so the car can actually stop;
    // a pump that kept dumping at 1 m/s is why some toy models creep forever.
    // A missing wheel has no sensor. The handbrake is not in this loop.
    for (int i = 0; i < WheelCount; ++i) {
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

    // EBD: if the rear is locking harder than the front, dump the rear first.
    // That is the whole of "the rear came around under braking" - the fronts
    // are allowed to work nearer the peak while the rears are pulled back.
    if (spec.abs && brake > 0.15f && v > 2.4f) {
        const float frontSlip = 0.5f * (m_wheels[WheelFL].slipRatio +
                                        m_wheels[WheelFR].slipRatio);
        for (int i = WheelRL; i <= WheelRR; ++i) {
            if (m_wheels[i].lost || !m_wheels[i].contact) continue;
            const float extra = frontSlip - m_wheels[i].slipRatio;
            if (extra > 0.04f) {
                m_absHold[i] = std::max(m_absHold[i], saturate(extra * 3.5f));
                m_absLit = true;
            }
        }
    }

    // ---- TCS: cut drive on a spinning driven wheel -----------------------
    // Reverse is the same wheel going the other way.
    const float way = m_pt.gear() < 0 ? -1.0f : 1.0f;
    for (int i = 0; i < WheelCount; ++i) {
        const bool driven = wheelIsFront(i) ? driveFront : driveRear;
        WheelState& w = m_wheels[i];
        if (!spec.tcs || !driven || pedal < 0.04f || w.lost || !w.contact || v < 0.25f) {
            m_tcsCut[i] = damp(m_tcsCut[i], 0.0f, 10.0f, dt);
            continue;
        }
        const float spin = w.slipRatio * way;
        if (spin > spec.tcsSlip) {
            m_tcsCut[i] = saturate(m_tcsCut[i] + dt * 12.0f);
            m_tcsLit = true;
        } else if (spin < spec.tcsSlip * 0.55f) {
            m_tcsCut[i] = saturate(m_tcsCut[i] - dt * 7.0f);
        }
    }

    // ---- ESC: yaw error becomes a brake on one corner --------------------
    // Desired yaw is the bicycle-model rate for this steer and this speed.
    // Oversteer (more yaw than asked) gets the outside front; understeer
    // (less) gets the inside rear. The handbrake wins: ESC that fights a
    // slide the driver just asked for is a different car.
    for (int i = 0; i < WheelCount; ++i) m_escBrake[i] = 0.0f;
    m_escDemand = 0.0f;
    if (spec.esc && hand < 0.15f && v > 5.0f && !airborne()) {
        const float delta = m_steer * spec.steerMax;
        float yawDes = speed() * std::tan(clampf(delta, -1.15f, 1.15f)) /
                       std::max(spec.wheelbase, 0.5f);
        // A bicycle model will ask for 3 g in a hairpin. The tyres cannot
        // give that, and treating the shortfall as understeer would have ESC
        // standing on a rear brake through every tight corner. The reference
        // is what the grip can actually support.
        const float mu = spec.tyre.mu * std::min(spec.tyre.gripFront, spec.tyre.gripRear);
        const float maxYaw = (mu * m_grip * kGravity * 1.05f) / std::max(v, 1.0f);
        yawDes = clampf(yawDes, -maxYaw, maxYaw);
        const float yawErr = m_angVel.y - yawDes;
        const float dead = spec.escYaw;
        if (std::fabs(yawErr) > dead) {
            const float demand = saturate((std::fabs(yawErr) - dead) /
                                          std::max(dead * 2.2f, 0.05f));
            m_escLit = true;
            m_escDemand = demand;
            // The SIDE comes from the error alone: too much right yaw wants a
            // left wheel held back whichever way the corner goes, and going
            // backwards the same drag turns the car the other way. The END
            // comes from whether the car is rotating more than it was asked to
            // (outside front) or less (inside rear). A left hand slide is the
            // mirror of a right hand one and gets the mirrored wheel.
            const float sense = (std::fabs(speed()) > 0.5f) ? signf(speed()) : 1.0f;
            const float turn = std::fabs(yawDes) > 0.02f ? yawDes : m_angVel.y;
            const bool  left = yawErr * sense > 0.0f;
            if (yawErr * turn > 0.0f) m_escBrake[left ? WheelFL : WheelFR] = demand;
            else                      m_escBrake[left ? WheelRL : WheelRR] = demand * 0.75f;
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
    const float sub = dt / (float)steps;

    m_impacts.clear();
    m_contacts.clear();
    m_absLit = m_tcsLit = m_escLit = false;

    CarInput once = in;
    for (int i = 0; i < steps; ++i) {
        step(sub, once);
        // Edge triggered inputs must not fire once per sub step.
        once.shiftUp = once.shiftDown = false;
        once.starter = false;
        once.gearRequest = kGearKeep;
    }
}

void Vehicle::step(float dt, const CarInput& in) {
    dt = std::max(dt, 1.0e-5f);
    // `r` is now per wheel: a flat tyre is a smaller one. See tyreRadius().
    const Vec3  up = rotate(m_rot, Vec3(0, 1, 0));
    const Vec3  fwd = forward();
    const float brake = saturate(in.brake);
    const float hand = saturate(in.handbrake);

    updateSteering(dt, in);
    updateAids(dt, in);

    Vec3 F(0.0f, -spec.mass * kGravity, 0.0f);
    Vec3 T;

    // ---- 1. suspension geometry -------------------------------------------
    // Where each wheel sits this step, and how far its spring is squashed.
    Vec3  contactN[WheelCount];
    for (int i = 0; i < WheelCount; ++i) {
        WheelState& w = m_wheels[i];
        const Vec3 anchor = m_pos + rotate(m_rot, m_anchor[i]);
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
        const float comp = spec.sus.restLength - reach;

        w.contact = comp > 0.0f;
        w.compression = clampf(comp, 0.0f, spec.sus.restLength);
        w.pos = anchor - up * (spec.sus.restLength - w.compression);
        contactN[i] = n;
        w.contactNormal = n;
        w.contactPoint = w.pos - n * r;
    }

    // ---- 2. springs, dampers, anti roll bars -------------------------------
    for (int i = 0; i < WheelCount; ++i) {
        WheelState& w = m_wheels[i];
        if (!w.contact) { w.load = 0.0f; continue; }

        const float comp = w.compression;
        const float over = comp - spec.sus.travel;
        float N = m_springK[i] * comp;
        if (over > 0.0f) N += m_springK[i] * spec.sus.bumpStopRate * over;

        // The bar feeds on the difference across the axle, so it adds load to
        // the compressed (outside) corner and takes it off the inside one. That
        // is the whole mechanism behind tuning balance with roll bars.
        const int other = i ^ 1;
        N += m_arb[i] * (comp - m_wheels[other].compression);

        const float vComp = -dot(pointVel(w.contactPoint), contactN[i]);
        N += (vComp > 0.0f ? m_dampBump[i] : m_dampReb[i]) * vComp;

        N = clampf(N, 0.0f, spec.mass * kGravity * 6.0f);
        w.load = N;
        const Vec3 f = contactN[i] * N;
        F += f;
        T += cross(w.contactPoint - m_pos, f);
    }

    // ---- 3. tyres ----------------------------------------------------------
    // Forces first, powertrain second: the clutch solver has to be told what
    // the road is already doing to the driven wheels before it decides how much
    // torque to send them.
    float roadTorque[WheelCount] = {};   // road + brakes + rolling resistance
    float tyreK[WheelCount] = {};        // dFx/domega, folded into the wheel step
    float brakeMag[WheelCount] = {};
    Vec3  road;                          // what the four patches did between them
    float holding = 0.0f;                // and what they could do with the brakes on

    for (int i = 0; i < WheelCount; ++i) {
        WheelState& w = m_wheels[i];
        const bool front = wheelIsFront(i);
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
                   (front ? spec.brakeBias : 1.0f - spec.brakeBias) * brake *
                   (1.0f - m_absHold[i]);
        bt += spec.brakeTorque * spec.escBrake * m_escBrake[i];
        if (!front) bt += spec.handbrake * 0.5f * hand;   // never ABS'd
        brakeMag[i] = bt;

        if (!w.contact) {
            w.fx = w.fy = 0.0f;
            w.slipRatio = 0.0f;
            w.skid = 0.0f;
            roadTorque[i] = -bt * clampf(w.omega * 2.0f, -1.0f, 1.0f);
            continue;
        }

        const Vec3 n = contactN[i];
        Vec3 wf = normalizeSafe(projectOnPlane(rotate(m_rot * Quat::rotY(w.steer),
                                                      Vec3(0, 0, 1)), n), fwd);
        const Vec3 wr = normalizeSafe(cross(n, wf), right());

        const Vec3 pv = pointVel(w.contactPoint);
        const float vLong = dot(pv, wf);
        const float vLat = dot(pv, wr);

        // Slip ratio against a floor speed, so a standing wheel does not divide
        // by nothing and report infinite slip.
        const float ref = std::max(std::fabs(vLong), 1.5f);
        w.slipRatio = (w.omega * r - vLong) / ref;

        // Lateral force needs rolling distance to build, not time: that is the
        // relaxation length, and it is what stops the tyre from screaming into
        // an oscillation the moment the car is nudged sideways at a standstill.
        const float alphaTarget = std::atan2(-vLat, std::max(std::fabs(vLong), 1.0f));
        const float build = saturate((std::fabs(vLong) + 0.8f) * dt /
                                     std::max(spec.tyre.relaxLat, 0.05f));
        w.slipAngle += (alphaTarget - w.slipAngle) * build;

        // Load sensitivity: the more you press a tyre, the less it gives back
        // per newton. Weight transfer therefore always costs total grip.
        const float axleGrip = front ? spec.tyre.gripFront : spec.tyre.gripRear;
        const float mu = spec.tyre.mu * axleGrip * m_grip * m_wheelGrip[i] * flatGrip *
                         clampf(1.0f - spec.tyre.loadSens * (w.load / m_nominalLoad - 1.0f),
                                0.35f, 1.6f);

        const float bk = spec.tyre.Blong * w.slipRatio;
        float fx = mu * w.load * std::sin(spec.tyre.Clong * std::atan(bk));
        float fy = mu * w.load * std::sin(spec.tyre.Clat *
                                          std::atan(spec.tyre.Blat * w.slipAngle));

        // The same two slips read as one vector. Each is measured against its
        // own peak, the curve is asked once for the length of the vector, and
        // the force goes along it. With only one kind of slip in the patch this
        // is exactly the pair above.
        if (spec.tyre.combined > 0.0f) {
            const float peakL = std::tan(HALF_PI / spec.tyre.Clong);
            const float peakS = std::tan(HALF_PI / spec.tyre.Clat);
            const float sx = bk / peakL;
            const float sy = spec.tyre.Blat * w.slipAngle / peakS;
            const float rho = std::sqrt(sx * sx + sy * sy);
            if (rho > 1.0e-4f) {
                const float cx = mu * w.load * (sx / rho) *
                                 std::sin(spec.tyre.Clong * std::atan(rho * peakL));
                const float cy = mu * w.load * (sy / rho) *
                                 std::sin(spec.tyre.Clat * std::atan(rho * peakS));
                fx = lerpf(fx, cx, saturate(spec.tyre.combined));
                fy = lerpf(fy, cy, saturate(spec.tyre.combined));
            }
        }

        // Camber thrust: a leaning tyre pushes sideways the way it leans, even
        // going dead straight. On a healthy car the cambers are zero and this
        // line does nothing; on a car with a folded corner it is the reason it
        // will not track straight however carefully it is driven.
        fy += mu * w.load * 0.55f * w.camber;

        // One contact patch, one friction budget: drive hard enough and the
        // tyre stops steering. Understeer on power and a lift-off snap are both
        // this line.
        const float total = std::sqrt(fx * fx + fy * fy);
        const float limit = mu * w.load;
        if (total > limit && total > 1.0e-3f) {
            const float s = limit / total;
            fx *= s;
            fy *= s;
        }

        fx *= spec.tyre.gripLong;       // the circle above is drawn in mu; the
                                        // patch is a little longer than wide

        // The lateral force may never do more than stop the sideways motion of
        // the corner it acts on. Without this cap a stiff tyre at a low speed
        // pushes the car past zero and rings at the step frequency.
        const float fyCap = spec.mass * 0.25f * std::fabs(vLat) / dt + 1.0f;
        fy = clampf(fy, -fyCap, fyCap);

        w.fx = fx;
        w.fy = fy;
        const Vec3 f = wf * fx + wr * fy;
        F += f;
        T += cross(w.contactPoint - m_pos, f);
        road += f;
        holding += std::min(bt / r, mu * w.load);

        // How hard the tyre resists a change in wheel speed. Past the peak the
        // derivative goes negative and is dropped: that is wheelspin, and it is
        // supposed to run away.
        const float dShape = spec.tyre.Clong * spec.tyre.Blong *
                             std::cos(spec.tyre.Clong * std::atan(bk)) / (1.0f + bk * bk);
        tyreK[i] = std::max(mu * spec.tyre.gripLong * w.load * dShape, 0.0f) * (r / ref) * r;

        const float roll = -spec.tyre.rollResist * flatRoll * m_wheelRoll[i] * w.load * r *
                           clampf(w.omega * 2.0f, -1.0f, 1.0f);
        roadTorque[i] = -fx * r + roll - bt * clampf(w.omega * 2.0f, -1.0f, 1.0f);

        w.skid = saturate(std::sqrt(sq(w.slipRatio / 0.28f) + sq(w.slipAngle / 0.22f)) - 1.0f);
    }

    // ---- 4. powertrain -----------------------------------------------------
    const DriveLayout layout = m_pt.spec().layout;
    const bool driveFront = layout != DriveLayout::RWD;
    const bool driveRear  = layout != DriveLayout::FWD;

    AxleState ax;
    int driven = 0;
    float sumOmega = 0.0f, sumInertia = 0.0f, sumLoad = 0.0f;
    for (int i = 0; i < WheelCount; ++i) {
        const bool isDriven = wheelIsFront(i) ? driveFront : driveRear;
        if (!isDriven) continue;
        sumOmega += m_wheels[i].omega;
        sumInertia += spec.tyre.inertia;
        sumLoad += roadTorque[i];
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
        const float way = m_pt.gear() < 0 ? -1.0f : 1.0f;
        for (int i = 0; i < WheelCount; ++i) {
            const bool isDrive = wheelIsFront(i) ? driveFront : driveRear;
            if (isDrive) worst = std::max(worst, m_wheels[i].slipRatio * way);
        }
        if (worst > spec.tcsSlip) {
            tcsPedal *= lerpf(1.0f, 0.22f,
                              saturate((worst - spec.tcsSlip) / 0.28f));
            m_tcsLit = true;
        }
    }
    tcsPedal *= 1.0f - saturate(spec.escCut) * m_escDemand;
    if (spec.speedLimit > 0.0f)
        tcsPedal *= saturate((spec.speedLimit - std::fabs(speed())) / 1.5f);
    di.throttle = tcsPedal;
    di.clutch = saturate(in.clutch);
    di.shiftUp = in.shiftUp;
    di.shiftDown = in.shiftDown;
    di.gearRequest = in.gearRequest;
    di.ignition = in.ignition;
    di.starter = in.starter;
    di.autoClutch = in.autoClutch;

    const PowertrainOut& o = m_pt.update(dt, di, ax);

    float driveTorque[WheelCount] = {};
    if (driveFront)
        m_pt.splitFront(o.frontTorque, m_wheels[WheelFL].omega, m_wheels[WheelFR].omega,
                        driveTorque[WheelFL], driveTorque[WheelFR]);
    if (driveRear)
        m_pt.splitRear(o.rearTorque, m_wheels[WheelRL].omega, m_wheels[WheelRR].omega,
                       driveTorque[WheelRL], driveTorque[WheelRR]);
    for (int i = 0; i < WheelCount; ++i)
        driveTorque[i] *= (1.0f - m_tcsCut[i]);

    // ---- 5. wheel speeds ---------------------------------------------------
    for (int i = 0; i < WheelCount; ++i) {
        WheelState& w = m_wheels[i];
        // The tyre and the brake are both folded into the denominator, which is
        // what an implicit step would have done with them. Explicitly they are
        // stiff enough to blow a 0.9 kg m^2 wheel through the whole slip range
        // in one step and ring for ever.
        const float brakeK = (std::fabs(w.omega) < 0.5f) ? brakeMag[i] * 2.0f : 0.0f;
        const float denom = spec.tyre.inertia + (tyreK[i] + brakeK) * dt;
        w.omega += (driveTorque[i] + roadTorque[i]) / denom * dt;
        w.spin = wrapPi(w.spin + w.omega * dt);
        // Camber sits between the steering and the spin: the wheel is tilted on
        // its strut and then spins about its own - now tilted - axle.
        w.rot = m_rot * Quat::rotY(w.steer) * Quat::rotZ(w.camber) * Quat::rotX(w.spin);
    }

    // ---- 6. aero and water -------------------------------------------------
    applyFluid(dt, F, T);

    const Vec3 airVel = m_vel - m_wind;
    const float airSpeed = length(airVel);
    if (airSpeed > 0.05f)
        F += airVel * (-0.5f * kAirDensity * spec.dragArea * airSpeed);

    const float q = 0.5f * kAirDensity * sq(dot(m_vel, fwd));
    if (q > 1.0f) {
        const Vec3 front = m_pos + rotate(m_rot, Vec3(0, 0, m_anchor[WheelFL].z));
        const Vec3 rearP = m_pos + rotate(m_rot, Vec3(0, 0, m_anchor[WheelRL].z));
        const Vec3 df = up * (-q * spec.downforceFront);
        const Vec3 dr = up * (-q * spec.downforceRear);
        F += df + dr;
        T += cross(front - m_pos, df) + cross(rearP - m_pos, dr);
    }

    // ---- 7. integrate ------------------------------------------------------
    m_vel += F * (dt / std::max(spec.mass, 1.0f));

    const Vec3 tb = rotate(conjugate(m_rot), T);
    Vec3 wb = rotate(conjugate(m_rot), m_angVel);
    wb += Vec3(tb.x / m_inertia.x, tb.y / m_inertia.y, tb.z / m_inertia.z) * dt;
    m_angVel = clampLength(rotate(m_rot, wb), 14.0f);

    const Vec3 moved = m_vel * dt;
    m_pos += moved;
    const Quat wq(m_angVel.x * 0.5f * dt, m_angVel.y * 0.5f * dt,
                  m_angVel.z * 0.5f * dt, 0.0f);
    const Quat dq = wq * m_rot;
    m_rot = normalize(Quat(m_rot.x + dq.x, m_rot.y + dq.y,
                           m_rot.z + dq.z, m_rot.w + dq.w));

    solveCollisions(dt);

    // Parked cars must be parked. Below walking pace with the brake on, bleed
    // off what is left instead of letting the tyre model creep or shiver.
    // A hull that has left the bed is not parked: the handbrake cannot hold
    // a current, and damping XZ here would cancel Archimedes' leftover.
    if (brake + hand > 0.3f && di.throttle < 0.05f && lengthXZ(m_vel) < 0.35f &&
        !(m_waterFrac > 0.22f && airborne())) {
        m_vel = Vec3(damp(m_vel.x, 0.0f, 12.0f, dt), m_vel.y,
                     damp(m_vel.z, 0.0f, 12.0f, dt));
        m_angVel = dampV(m_angVel, Vec3(), 12.0f, dt);

        // A slip tyre has no static friction: it only pushes back once it is
        // already sliding, so a car left on a hill walks down it at a few
        // centimetres a second for ever. If the braked patches can carry
        // everything that is trying to move it - the hill, the wind, a
        // converter pulling against the pedal - then it does not move.
        Vec3 push = F - road;
        push.y = 0.0f;
        const float pull = std::fabs(o.axleTorque) / std::max(spec.tyre.radius, 0.05f);
        if (lengthXZ(m_vel) < 0.08f && m_waterFrac < 0.05f &&
            length(push) + pull < holding * 0.95f) {
            m_vel.x = m_vel.z = 0.0f;
            m_angVel.y = 0.0f;
            m_pos.x -= moved.x;
            m_pos.z -= moved.z;
            for (int i = 0; i < WheelCount; ++i) m_wheels[i].omega = 0.0f;
        }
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
    const float zs[4] = {  hz,  hz, -hz, -hz };
    const Vec3 mid = m_pos + fwd * spec.bodyOffsetZ;
    for (int i = 0; i < 4; ++i) {
        const Vec3 p = mid + side * xs[i] + fwd * zs[i] + Vec3(0.0f, midY, 0.0f);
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

    for (size_t bi = 0; bi < m_blocks->size(); ++bi) {
        const SolidBox& b = (*m_blocks)[bi];

        // Vertical first, and it is a real test rather than a broad phase: a
        // high roof is something you drive under, a kerb something you drive
        // over, and neither is a wall.
        if (b.center.y + b.half.y <= bodyFloor + 0.02f) continue;
        if (b.center.y - b.half.y >= bodyRoof) continue;

        // The middle of the box, which is not the middle of the mass: the
        // rectangle is tested where the sheet metal is, and the impulse still
        // turns the car about its CG. Read every time round - the last block
        // moved the car.
        const Vec3 mid = m_pos + fwd * spec.bodyOffsetZ;
        const Vec3 d3 = Vec3(b.center.x - mid.x, 0.0f, b.center.z - mid.z);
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
        const Vec3 wp = mid + side * clampf(rel.x, -hx, hx) + fwd * clampf(rel.z, -hz, hz) +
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
