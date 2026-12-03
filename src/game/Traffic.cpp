// =============================================================================
//  Traffic.cpp - the driving, the queueing, the overtaking and the crashing.
//
//  Read it in the order the frame runs:
//
//      despawn   what is far enough behind the camera to be forgotten
//      spawn     ... and what takes its place, out of sight
//      index     per lane queues, so a driver only looks at its own lane
//      think     one driver's decisions: how fast, and which lane
//      advance   integrate, and hand over from a lane to a junction curve
//      collide   what happens when the decisions were not good enough
//
//  The longitudinal model is the Intelligent Driver Model. It is worth knowing
//  why: one formula gives free flow, car following, a smooth stop at a red light
//  and a queue that starts moving from the front, and every one of those is just
//  a different thing handed in as "the gap and the speed of what is ahead". So a
//  red light IS a stationary car, a wreck IS a stationary car, and a body in the
//  road IS a slow car. Nothing in here has a special case for any of them.
// =============================================================================
#include "Traffic.h"
#include "../world/Ground.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// ------------------------------------------------------------------- dice ----
// A car's own random stream. The traffic's (m_rng) decides where a car appears
// and which way it turns, and the length of that sequence is part of how a town
// plays out - so what a car IS, its paint and its driver included, is rolled on
// a stream of its own, seeded from it without drawing from it.
uint32_t mixBits(uint32_t h) {
    h ^= h >> 16; h *= 0x85EBCA6Bu;
    h ^= h >> 13; h *= 0xC2B2AE35u;
    h ^= h >> 16;
    return h ? h : 1u;
}
float roll(uint32_t& d) {
    d ^= d << 13; d ^= d >> 17; d ^= d << 5;
    return (float)(d >> 8) * (1.0f / 16777216.0f);
}
float rollRange(uint32_t& d, float a, float b) { return a + (b - a) * roll(d); }

// ---------------------------------------------------------- who is driving ---
// One row per class of car. `weight` is how many of them there are out of a
// hundred in the Village on a weekday; the rest is how that sort of car is
// driven, as multiples of the average (see DriverTraits). `calm` and `keen` are
// the range of temper the seat attracts: the same person is in every row, but a
// cab finds them at the end of a twelve hour shift.
struct ClassTemper {
    CarKind kind;
    float weight;
    float calm, keen;                  // aggression, 0..1
    float headway, minGap;
    float accel, brake, pedal;
    float pace;                        // x the speed they would have wanted
    float corner;
    float patience, changeWait, changeTime;
    float heldUp, squeeze;
    float keepRight;                   // negative: and lives in the kerb lane
    float hunt;
    float reaction, reckless, manners; // manners shifts courtesy
};

const ClassTemper kClass[] = {
    // kind                wt    calm  keen   hdwy  gap    acc   brk   pedal  pace  cornr  patnc wait  time   held  sqz   right  hunt   react reckl mann
    { CarKind::Taxi,      25.0f, 0.55f,1.00f, 0.88f,0.80f, 1.18f,1.12f,1.25f, 1.03f,1.10f, 0.60f,0.45f,1.00f, 0.97f,0.95f,200.0f, 6.0f, 0.75f,1.70f,-0.10f },
    { CarKind::Sedan,     17.0f, 0.10f,0.80f, 1.00f,1.00f, 1.00f,1.00f,1.00f, 1.00f,1.00f, 1.00f,1.00f,1.00f, 0.82f,1.00f, 40.0f, 0.0f, 1.00f,0.70f, 0.00f },
    { CarKind::SUV,       17.0f, 0.35f,0.90f, 0.97f,1.00f, 1.05f,1.00f,1.00f, 1.02f,0.95f, 0.95f,0.95f,1.05f, 0.82f,1.00f, 40.0f, 0.0f, 0.95f,0.80f,-0.05f },
    { CarKind::Hatchback,  8.5f, 0.10f,0.85f, 1.00f,0.95f, 1.00f,1.00f,1.05f, 1.00f,1.05f, 1.00f,1.00f,0.95f, 0.82f,1.00f, 40.0f, 0.0f, 1.00f,0.80f, 0.00f },
    { CarKind::Estate,     6.0f, 0.05f,0.60f, 1.05f,1.00f, 0.95f,0.95f,0.95f, 1.00f,0.95f, 1.15f,1.10f,1.05f, 0.80f,1.00f, 34.0f, 0.0f, 1.00f,0.50f, 0.10f },
    { CarKind::EV,         6.0f, 0.20f,0.65f, 1.00f,1.00f, 1.35f,0.90f,1.45f, 1.02f,1.00f, 1.00f,1.00f,1.10f, 0.82f,1.00f, 40.0f, 0.0f, 0.75f,0.60f, 0.05f },
    { CarKind::Executive,  5.0f, 0.10f,0.45f, 1.05f,1.05f, 1.12f,0.95f,0.90f, 1.08f,1.05f, 1.30f,1.10f,1.15f, 0.85f,1.00f, 40.0f, 0.0f, 0.90f,0.40f, 0.10f },
    { CarKind::Van,        5.0f, 0.10f,0.60f, 1.15f,1.15f, 0.72f,0.90f,0.85f, 0.95f,0.70f, 1.80f,1.60f,1.30f, 0.70f,0.80f,-30.0f, 0.0f, 1.10f,0.60f, 0.00f },
    { CarKind::Pickup,     3.0f, 0.35f,0.90f, 0.95f,1.00f, 0.95f,0.95f,0.95f, 1.00f,0.85f, 0.95f,1.00f,1.10f, 0.82f,1.00f, 40.0f, 0.0f, 1.00f,0.90f,-0.05f },
    { CarKind::BoxTruck,   2.5f, 0.00f,0.35f, 1.35f,1.35f, 0.50f,0.80f,0.65f, 0.88f,0.50f, 3.50f,2.20f,1.75f, 0.55f,0.30f,-24.0f, 0.0f, 1.25f,0.20f, 0.10f },
    { CarKind::Minibus,    2.5f, 0.00f,0.30f, 1.25f,1.25f, 0.60f,0.75f,0.70f, 0.90f,0.55f, 5.00f,2.60f,1.75f, 0.45f,0.20f,-20.0f, 0.0f, 1.10f,0.00f, 0.20f },
    { CarKind::Police,     2.0f, 0.40f,0.60f, 0.95f,1.00f, 1.25f,1.10f,1.20f, 1.06f,1.20f, 0.80f,0.90f,1.00f, 0.85f,0.90f, 40.0f, 0.0f, 0.70f,0.00f, 0.50f },
    { CarKind::HotHatch,   1.0f, 0.55f,1.00f, 0.95f,0.90f, 1.30f,1.15f,1.35f, 1.06f,1.40f, 0.80f,0.75f,0.95f, 0.88f,1.00f,200.0f,10.0f, 0.70f,1.40f,-0.10f },
    { CarKind::Sports,     0.8f, 0.55f,1.00f, 0.92f,0.90f, 1.70f,1.25f,1.50f, 1.08f,1.60f, 0.75f,0.70f,0.95f, 0.88f,1.00f,200.0f,10.0f, 0.65f,1.40f,-0.10f },
    { CarKind::Muscle,     0.6f, 0.55f,1.00f, 0.95f,0.95f, 1.55f,1.10f,1.40f, 1.07f,1.15f, 0.80f,0.80f,1.00f, 0.88f,1.00f,200.0f,10.0f, 0.70f,1.50f,-0.10f },
    { CarKind::Rally,      0.1f, 0.50f,0.90f, 0.95f,0.95f, 1.40f,1.15f,1.30f, 1.05f,1.50f, 0.90f,0.90f,1.00f, 0.85f,1.00f,200.0f,10.0f, 0.70f,1.00f, 0.00f },
};

const ClassTemper& classOf(CarKind k) {
    for (const ClassTemper& t : kClass) if (t.kind == k) return t;
    return kClass[1];                  // a class nobody has written up: a sedan
}

bool isLong(CarKind k) {
    return k == CarKind::Van || k == CarKind::Minibus || k == CarKind::BoxTruck;
}

CarKind pickKind(uint32_t& dice, bool longAllowed) {
    float total = 0.0f;
    for (const ClassTemper& t : kClass)
        if (longAllowed || !isLong(t.kind)) total += t.weight;
    float at = roll(dice) * total;
    for (const ClassTemper& t : kClass) {
        if (!longAllowed && isLong(t.kind)) continue;
        at -= t.weight;
        if (at <= 0.0f) return t.kind;
    }
    return CarKind::Sedan;
}

// `c.aggression` has to be set: it is the one number the rest lean on.
void makeDriver(TrafficCar& c, const ClassTemper& t) {
    const float a = c.aggression;
    auto about = [&](float v) { return v * rollRange(c.dice, 0.93f, 1.07f); };
    DriverTraits& d = c.drive;
    d.headway    = about(t.headway * (1.35f - 0.7f * a));
    d.minGap     = about(t.minGap);
    d.accel      = about(t.accel);
    d.brake      = about(t.brake);
    d.pedal      = about(t.pedal);
    d.corner     = about(t.corner * (0.8f + 0.5f * a));
    d.changeTime = about(t.changeTime);
    d.changeWait = about(t.changeWait);
    d.patience   = about(std::max(t.patience * (1.4f - a), 0.25f));
    d.heldUp     = t.heldUp;
    d.squeeze    = saturate(t.squeeze * a);
    d.keepRight  = about(std::fabs(t.keepRight));
    d.kerbLane   = t.keepRight < 0.0f;
    d.hunt       = t.hunt;
    d.courtesy   = saturate(1.0f - a + t.manners);
}

// ------------------------------------------------------------------ paint ----
// What the street is painted. Three cars in four are white, black, grey or
// silver, and the rest are dark: a street full of primaries reads as a toy, and
// the player's own car should be the bright one. The saturated ones belong to
// the few cars somebody bought to be looked at.
struct Paint { float weight; Vec3 rgb; };

const Vec3 kWhite(0.86f, 0.87f, 0.88f);
const Vec3 kBlack(0.055f, 0.057f, 0.062f);
const Vec3 kGraphite(0.18f, 0.19f, 0.21f);
const Vec3 kGrey(0.36f, 0.37f, 0.39f);
const Vec3 kSilver(0.72f, 0.73f, 0.75f);
const Vec3 kNavy(0.12f, 0.20f, 0.36f);
const Vec3 kSteelBlue(0.09f, 0.28f, 0.42f);
const Vec3 kDarkRed(0.34f, 0.12f, 0.13f);
const Vec3 kDarkGreen(0.14f, 0.24f, 0.18f);
const Vec3 kBeige(0.55f, 0.48f, 0.36f);
const Vec3 kCabYellow(0.93f, 0.60f, 0.02f);

const Paint kFamilyPaint[] = {
    { 26.0f, kWhite }, { 21.0f, kBlack }, { 9.0f, kGraphite }, { 8.0f, kGrey },
    { 12.0f, kSilver }, { 6.0f, kNavy }, { 4.5f, kSteelBlue }, { 6.0f, kDarkRed },
    { 4.0f, kDarkGreen }, { 3.5f, kBeige },
};
const Paint kExecutivePaint[] = {
    { 46.0f, kBlack }, { 18.0f, kGraphite }, { 8.0f, kGrey }, { 12.0f, kSilver },
    { 9.0f, kWhite }, { 7.0f, kNavy },
};
const Paint kLoudPaint[] = {
    { 22.0f, Vec3(0.68f, 0.06f, 0.05f) },     // red
    { 12.0f, Vec3(0.88f, 0.66f, 0.06f) },     // yellow
    { 10.0f, Vec3(0.84f, 0.33f, 0.05f) },     // orange
    { 16.0f, Vec3(0.05f, 0.22f, 0.66f) },     // blue
    {  6.0f, Vec3(0.12f, 0.46f, 0.16f) },     // green
    { 12.0f, kWhite }, { 12.0f, kBlack }, { 10.0f, kGraphite },
};
const Paint kPolicePaint[] = { { 70.0f, kWhite }, { 30.0f, kBlack } };
const Paint kVanPaint[] = {
    { 72.0f, kWhite }, { 9.0f, kSilver }, { 6.0f, kGrey }, { 5.0f, kBlack },
    { 5.0f, kNavy }, { 3.0f, kDarkGreen },
};
const Paint kBoxPaint[] = { { 86.0f, kWhite }, { 8.0f, kSilver }, { 6.0f, kBeige } };
const Paint kBusPaint[] = { { 52.0f, kWhite }, { 26.0f, kSteelBlue }, { 22.0f, kSilver } };

template <int N>
Vec3 pickPaint(const Paint (&list)[N], uint32_t& dice) {
    float total = 0.0f;
    for (const Paint& p : list) total += p.weight;
    float at = roll(dice) * total;
    for (const Paint& p : list) {
        at -= p.weight;
        if (at <= 0.0f) return p.rgb;
    }
    return list[0].rgb;
}

Vec3 paintFor(CarKind k, uint32_t& dice) {
    Vec3 c;
    switch (k) {
    case CarKind::Taxi:      return kCabYellow;      // all of them, exactly
    case CarKind::Police:    c = pickPaint(kPolicePaint, dice); break;
    case CarKind::Van:       c = pickPaint(kVanPaint, dice); break;
    case CarKind::BoxTruck:  c = pickPaint(kBoxPaint, dice); break;
    case CarKind::Minibus:   c = pickPaint(kBusPaint, dice); break;
    case CarKind::Executive: c = pickPaint(kExecutivePaint, dice); break;
    case CarKind::Sports:
    case CarKind::Muscle:
    case CarKind::HotHatch:  c = pickPaint(kLoudPaint, dice); break;
    default:                 c = pickPaint(kFamilyPaint, dice); break;
    }
    // No two batches of the same white are the same white.
    return c * rollRange(dice, 0.96f, 1.03f);
}

// --------------------------------------------------------------- the kerb ----
// Where this lane's stop is, for a driver who makes them: the middle of the
// block, off both junctions, and only where there is a lane to go round in.
void planStop(TrafficCar& c, const RoadNet& net) {
    c.stopAt = -1.0f;
    c.stopHold = 0.0f;
    if (c.kind != CarKind::Minibus || c.inJunction) return;
    if (net.lanesOn(c.lane.link, c.lane.dir) < 2) return;
    const float first = 12.0f + c.halfLength;
    const float last  = net.laneLength(c.lane) - 20.0f - c.halfLength;
    if (last <= first || c.s > first) return;
    if (roll(c.dice) > 0.75f) return;                // nobody rang the bell
    c.stopAt   = rollRange(c.dice, first, last);
    c.stopHold = rollRange(c.dice, 3.0f, 6.0f);
}

// How much further than an ordinary car a long one reaches out of a bend: its
// corners swing round the outside of the curve its middle is on. Straight on it
// is no wider than it looks.
float longSwing(const TrafficCar& c) {
    if (!isLong(c.kind) || c.turnCap > 50.0f) return 0.0f;
    const float R = std::max(c.conn.length / HALF_PI, 2.0f);
    const float out = std::sqrt(sq(R + c.halfWidth) + sq(c.halfLength)) - R - c.halfWidth;
    return clampf(out - 0.7f, 0.0f, 1.2f);
}

// A car's footprint in the ground plane, as an oriented rectangle.
struct Rect2 {
    Vec3  c, ax, az;      // centre, unit right, unit forward
    float hx = 1.0f, hz = 2.0f;
};

// Separating axis test. `normal` comes back as the direction A has to move to
// get out of B, and `depth` as how far.
bool rectOverlap(const Rect2& A, const Rect2& B, Vec3& normal, float& depth) {
    const Vec3 d = B.c - A.c;
    const Vec3 axes[4] = { A.ax, A.az, B.ax, B.az };
    float best = 1e9f;
    Vec3  bestN;
    for (int i = 0; i < 4; ++i) {
        const Vec3& n = axes[i];
        const float rA = std::fabs(dot(A.ax, n)) * A.hx + std::fabs(dot(A.az, n)) * A.hz;
        const float rB = std::fabs(dot(B.ax, n)) * B.hx + std::fabs(dot(B.az, n)) * B.hz;
        const float sep = dot(d, n);
        const float overlap = rA + rB - std::fabs(sep);
        if (overlap <= 0.0f) return false;              // a gap: they are apart
        if (overlap < best) {
            best = overlap;
            bestN = (sep > 0.0f) ? n * -1.0f : n;       // push A away from B
        }
    }
    normal = bestN;
    depth = best;
    return true;
}

// Do the two paths through a junction cross closely enough to matter? Both are
// short curves, so sampling them is exact enough and there is nothing to solve:
// nine points each, and the closest approach against a clearance.
bool spansConflict(const PathSpan& a, const PathSpan& b, float clearance) {
    const int kSamples = 9;
    const float c2 = clearance * clearance;
    for (int i = 0; i < kSamples; ++i) {
        const Vec3 pa = a.at(a.length * (float)i / (float)(kSamples - 1));
        for (int j = 0; j < kSamples; ++j) {
            const Vec3 pb = b.at(b.length * (float)j / (float)(kSamples - 1));
            const float dx = pa.x - pb.x, dz = pa.z - pb.z;
            if (dx * dx + dz * dz < c2) return true;
        }
    }
    return false;
}

} // namespace

// ================================ lifetime ===================================
void Traffic::init(RoadNet* net, uint32_t seed) {
    m_net = net;
    m_rng = seed ? seed : 1u;
    clear();
}

void Traffic::clear() {
    m_cars.clear();
    m_impacts.clear();
    m_laneCars.clear();
    m_nodeClaim.clear();
    if (m_net) {
        m_laneCars.resize((size_t)std::max(m_net->laneCount(), 0));
        m_nodeClaim.assign((size_t)std::max(m_net->nodeCount(), 0), -1);
    }
}

float Traffic::rnd01() {
    m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5;
    return (float)(m_rng >> 8) * (1.0f / 16777216.0f);
}

// ============================== population ===================================
bool Traffic::addCar(const LaneRef& lane, float s, bool primed) {
    if (!m_net || !lane.valid()) return false;
    if ((int)m_cars.size() >= cfg.maxCars + 4) return false;

    const float len = m_net->laneLength(lane);
    s = clampf(s, 0.0f, std::max(len - 1.0f, 0.0f));
    if (len - s < 8.0f) return false;          // too close to the next junction

    TrafficCar c;
    c.lane = lane;
    c.s = s;

    // Who this is, before anything is drawn from the traffic's own stream: the
    // seed is read off the state of it and leaves it where it was.
    c.seed = mixBits(m_rng ^ 0x5EED0CA2u);
    c.dice = mixBits(c.seed + 0x9E3779B9u);
    int longs = 0;
    for (const TrafficCar& o : m_cars) if (isLong(o.kind)) ++longs;
    const int longMost = std::max(1, (int)(cfg.longShare * (float)cfg.maxCars + 0.5f));
    c.kind = pickKind(c.dice, longs < longMost);
    const ClassTemper& temper = classOf(c.kind);
    // Whoever lives in the kerb lane has been in it for a while already.
    if (temper.keepRight < 0.0f)
        c.lane.index = m_net->lanesOn(lane.link, lane.dir) - 1;

    // The body comes from the very spec the player's car is built from, so a van
    // in the traffic is the same size as a van the player can drive.
    const ChassisSpec sp = carChassis(c.kind);
    c.halfLength  = sp.bodyLength * 0.5f;
    c.halfWidth   = sp.bodyWidth * 0.5f;
    c.cgHeight    = sp.cgHeight;
    c.wheelBase   = sp.wheelbase;
    c.wheelRadius = sp.tyre.radius;
    c.mass        = sp.mass;

    // Room to appear in. Checked against every car on the road rather than the
    // lane index, because a car that is halfway through a lane change is on both
    // lanes, and one coming round a junction is about to be on this one.
    const int id = m_net->laneId(c.lane);
    float ahead = 1e9f, aheadSpeed = 0.0f;
    for (const TrafficCar& o : m_cars) {
        float at;
        if (m_net->laneId(o.lane) == id) at = queuePos(o);
        else if (o.state == DriveState::Changing && !o.inJunction &&
                 o.lane.sameRoad(c.lane) && o.targetIndex == c.lane.index) at = o.s;
        else if (o.inJunction && o.nextLane.valid() && o.nextLane.sameLane(c.lane))
            at = o.s - o.conn.length;
        else continue;
        const float room = std::max(11.0f, c.halfLength + o.halfLength + 6.5f);
        if (std::fabs(at - s) < room) return false;
        const float gap = at - s - c.halfLength - o.halfLength;
        if (at > s && gap < ahead) {
            ahead = gap;
            aheadSpeed = o.wrecked() ? 0.0f : o.speed;
        }
    }

    // The draw that used to pick one of seven kinds at even odds. It is still
    // made, and so is the paint's below: the sequence behind it is the town.
    rnd01();
    c.aggression = lerpf(temper.calm, temper.keen, rnd01());
    c.reckless   = rnd01() < cfg.recklessFrac * temper.reckless;
    // A pushy driver is a quick one off the line as well as a close one behind.
    c.reaction   = rndRange(cfg.reactMin, cfg.reactMax) * (1.25f - 0.5f * c.aggression) *
                   temper.reaction;
    rnd01();
    c.paint = paintFor(c.kind, c.dice);
    makeDriver(c, temper);
    c.fareWait = rollRange(c.dice, 4.0f, 22.0f);

    const float limit = m_net->laneSpeed(lane);
    c.desiredSpeed = limit * rndRange(0.80f, 1.02f + 0.20f * c.aggression) * temper.pace;
    c.intentTurn = -2;
    c.horn = 0.0f;
    c.blockWait = 0.0f;
    c.scare = 0.0f;
    c.claimHold = 0.0f;
    c.clock = rnd01() * 4.0f;           // desync the blinkers
    // A car that has just appeared is already moving with the traffic; one that
    // is being placed to fill the roads at startup may be anywhere in its cycle.
    c.speed = primed ? c.desiredSpeed * rndRange(0.35f, 1.0f) : c.desiredSpeed * 0.9f;

    // Never drop a car somewhere it cannot behave. Appearing twenty metres from a
    // red light at fifty km/h leaves it no way to stop, and a car that runs a
    // light because of where it was created is not a driver making a mistake - it
    // is the streaming making one. The same goes for appearing behind a queue.
    const float brake  = cfg.brakeComf * c.drive.brake;
    const float toLine = std::max(len - s - 6.0f, 0.0f);
    c.speed = std::min(c.speed, std::sqrt(2.0f * brake * toLine));
    c.speed = std::min(c.speed, std::sqrt(sq(aheadSpeed) +
                                2.0f * brake * std::max(ahead - cfg.minGap, 0.0f)));

    planStop(c, *m_net);
    m_cars.push_back(c);
    placeOnPath((int)m_cars.size() - 1);
    return true;
}

void Traffic::removeCar(int i) {
    if (i < 0 || i >= (int)m_cars.size()) return;
    m_cars.erase(m_cars.begin() + i);
}

void Traffic::prime(const Vec3& viewPos) {
    if (!m_net) return;
    for (int k = 0; k < cfg.maxCars * 3 && (int)m_cars.size() < cfg.maxCars; ++k) {
        LaneRef lane;
        float s = 0.0f;
        if (!m_net->spotNear(viewPos, 18.0f, cfg.spawnMax, m_rng, lane, s)) break;
        addCar(lane, s, true);
    }
    index();
}

void Traffic::spawn(const Vec3& viewPos, const Vec3& viewFwd) {
    int want = cfg.maxCars - (int)m_cars.size();
    while (want-- > 0) {
        bool placed = false;
        for (int tries = 0; tries < 6 && !placed; ++tries) {
            LaneRef lane;
            float s = 0.0f;
            if (!m_net->spotNear(viewPos, cfg.spawnMin, cfg.spawnMax, m_rng, lane, s))
                return;                            // nothing on the network fits
            const Vec3 p = m_net->lanePoint(lane, s);
            const Vec3 d = p - viewPos;
            const float dist = lengthXZ(d);
            const float facing = dot(normalizeSafe(Vec3(d.x, 0.0f, d.z), viewFwd), viewFwd);
            // Never let one blink into existence in front of the player. Far
            // enough away it does not matter - at a hundred metres a car is a
            // few pixels and the fog is already eating it.
            if (facing > cfg.viewCos && dist < 90.0f) continue;
            placed = addCar(lane, s, false);
        }
        if (!placed) return;
    }
}

void Traffic::despawn(const Vec3& viewPos, const Vec3& viewFwd) {
    for (int i = (int)m_cars.size() - 1; i >= 0; --i) {
        const TrafficCar& c = m_cars[i];
        const Vec3 d = c.pos - viewPos;
        const float dist = lengthXZ(d);
        const float facing = dot(normalizeSafe(Vec3(d.x, 0.0f, d.z), viewFwd), viewFwd);
        const bool seen = facing > cfg.viewCos;

        bool gone = (dist > cfg.despawn) || (!seen && dist > cfg.behind);
        // A wreck is cleared once it has been sat there long enough AND nobody
        // is looking at it: cars do not vanish out of a rear view mirror.
        if (c.wrecked() && c.wreckAge > cfg.wreckLife && (!seen || dist > 50.0f))
            gone = true;
        if (gone) removeCar(i);
    }
}

// ================================= index =====================================
float Traffic::queuePos(const TrafficCar& c) const {
    // A car in a junction keeps its place in the queue of the lane it came from,
    // just past the end of it. That is what lets a follower still on the lane see
    // it without any knowledge of junctions at all.
    return c.inJunction ? m_net->laneLength(c.lane) + c.s : c.s;
}

int Traffic::queueLane(const TrafficCar& c) const {
    return m_net->laneId(c.lane);
}

void Traffic::index() {
    if (!m_net) return;
    if ((int)m_laneCars.size() != m_net->laneCount())
        m_laneCars.resize((size_t)std::max(m_net->laneCount(), 0));
    for (std::vector<int>& q : m_laneCars) q.clear();
    m_nodeClaim.assign((size_t)std::max(m_net->nodeCount(), 0), -1);

    for (int i = 0; i < (int)m_cars.size(); ++i) {
        const TrafficCar& c = m_cars[i];
        const int id = queueLane(c);
        if (id >= 0 && id < (int)m_laneCars.size()) m_laneCars[id].push_back(i);

        // Halfway between two lanes is in both of them, as far as everybody
        // behind is concerned.
        if (c.state == DriveState::Changing) {
            LaneRef t = c.lane;
            t.index = c.targetIndex;
            const int tid = m_net->laneId(t);
            if (tid >= 0 && tid < (int)m_laneCars.size() && tid != id)
                m_laneCars[tid].push_back(i);
        }

        // Right of way inside an unsignalled junction. A wreck never holds one -
        // it is an obstacle every approach can see instead, and a junction that
        // stayed claimed by a wreck would never let anybody through again.
        if (c.wrecked() || c.node < 0 || c.node >= (int)m_nodeClaim.size()) continue;
        if (c.claimed) m_nodeClaim[c.node] = i;
        else if (c.inJunction && m_nodeClaim[c.node] < 0) m_nodeClaim[c.node] = i;
    }
}

// ============================== looking ahead ================================
Traffic::Ahead Traffic::scanLane(int me, const LaneRef& lane, float from, float window) const {
    Ahead r;
    if (!lane.valid()) return r;
    const int id = m_net->laneId(lane);
    if (id < 0 || id >= (int)m_laneCars.size()) return r;

    const TrafficCar& c = m_cars[me];
    for (int j : m_laneCars[id]) {
        if (j == me) continue;
        const TrafficCar& o = m_cars[j];
        const float d = queuePos(o) - from;
        if (d <= 0.0f || d > window) continue;
        const float gap = d - c.halfLength - o.halfLength;
        if (gap < r.gap) {
            r.gap = std::max(gap, -0.5f);
            r.speed = o.wrecked() ? 0.0f : o.speed;
            // A bus at its stop is going nowhere for a while and has its hazards
            // on to say so: nobody waits behind it to find out.
            r.stuck = o.wrecked() || (o.stopping() && o.speed < 0.6f);
        }
    }
    return r;
}

Traffic::Ahead Traffic::scanAhead(int me) const {
    const TrafficCar& c = m_cars[me];
    const float window = 70.0f;
    Ahead best;

    if (!c.inJunction) {
        best = scanLane(me, c.lane, c.s, window);
        if (c.state == DriveState::Changing) {
            LaneRef t = c.lane;
            t.index = c.targetIndex;
            const Ahead o = scanLane(me, t, c.s, window);
            if (o.gap < best.gap) best = o;
        }
        // Past the stop line: whoever is already on the road we are turning into.
        const float toEnd = m_net->laneLength(c.lane) - c.s;
        if (c.nextLane.valid() && best.gap > toEnd) {
            const Ahead o = scanLane(me, c.nextLane, -(toEnd + c.conn.length), window);
            if (o.gap < best.gap) best = o;
        }
    } else {
        // Cars ahead on the same curve are registered in the lane we both came
        // from, so one scan covers the junction as well.
        best = scanLane(me, c.lane, m_net->laneLength(c.lane) + c.s, window);
        const float toEnd = c.conn.length - c.s;
        const Ahead o = scanLane(me, c.nextLane, -toEnd, window);
        if (o.gap < best.gap) best = o;
    }
    return best;
}

void Traffic::scanNeighbour(int me, const LaneRef& lane, Ahead& front, Ahead& back) const {
    front = Ahead();
    back = Ahead();
    if (!lane.valid()) return;
    const int id = m_net->laneId(lane);
    if (id < 0 || id >= (int)m_laneCars.size()) return;

    const TrafficCar& c = m_cars[me];
    const float from = queuePos(c);
    for (int j : m_laneCars[id]) {
        if (j == me) continue;
        const TrafficCar& o = m_cars[j];
        const float d = queuePos(o) - from;
        const float gap = std::fabs(d) - c.halfLength - o.halfLength;
        Ahead& side = (d >= 0.0f) ? front : back;
        if (gap < side.gap) {
            side.gap = gap;
            side.speed = o.wrecked() ? 0.0f : o.speed;
            side.stuck = o.wrecked();
        }
    }
}

bool Traffic::laneChangeSafe(int me, const LaneRef& target) const {
    const TrafficCar& c = m_cars[me];
    Ahead front, back;
    scanNeighbour(me, target, front, back);

    // In front: enough room that we are not immediately braking in somebody
    // else's gap. A pushy driver takes a smaller one.
    const float needFront = std::max(4.0f + 0.55f * c.speed - 2.5f * c.drive.squeeze, 3.5f);
    if (front.valid() && front.gap < needFront) return false;

    // Behind: whoever is back there must not have to stand on the brakes. The gap
    // has to cover the whole manoeuvre, not the instant it starts - a car closing
    // at eight metres a second eats twelve of them while we are still moving over.
    const float closing = std::max(0.0f, back.speed - c.speed);
    const float needBack = std::max(4.5f + closing * (cfg.changeTime * c.drive.changeTime + 0.7f) -
                                    1.0f * c.drive.squeeze, 3.0f);
    if (back.valid() && back.gap < needBack) return false;
    return true;
}

Traffic::Ahead Traffic::scanObstacles(int me) const {
    Ahead r;
    const TrafficCar& c = m_cars[me];
    const Vec3 f = c.forward(), rt = c.right();

    // Anything in the strip of road directly in front of the bumper. A corridor
    // test rather than a path test: over the thirty metres that matter it is the
    // same answer, and it costs four dot products.
    auto consider = [&](const Vec3& p, const Vec3& v, float radius, bool stuck) {
        const Vec3 rel = p - c.pos;
        const float along = dot(rel, f);
        if (along <= 0.0f || along > 55.0f) return;
        if (std::fabs(dot(rel, rt)) > c.halfWidth + radius + 0.20f) return;
        const float gap = along - c.halfLength - radius;
        if (gap < r.gap) {
            r.gap = std::max(gap, -0.5f);
            r.speed = dot(v, f);
            r.stuck = stuck;
        }
    };

    if (m_obs)
        for (const TrafficObstacle& o : *m_obs)
            consider(o.pos, o.vel, o.radius, lengthXZ(o.vel) < 0.8f);

    // Wrecks, wherever they finished up. Their queue slot is frozen where the
    // crash happened, so this is what covers one that slid across a junction or
    // ended up facing the wrong way.
    for (int j = 0; j < (int)m_cars.size(); ++j) {
        if (j == me || !m_cars[j].wrecked()) continue;
        const TrafficCar& w = m_cars[j];
        consider(w.pos, Vec3(), std::max(w.halfWidth, w.halfLength * 0.75f), true);
    }

    // And a car on another approach that braked too late and is stood with its
    // nose over its own stop line. It is still on its lane, so no queue and no
    // junction test ever sees it - and a green on the cross street drove into
    // that bonnet at full speed. Only the nose sticks out, so only the nose
    // counts: a circle on the bumper, not one round the whole car.
    for (int j = 0; j < (int)m_cars.size(); ++j) {
        if (j == me) continue;
        const TrafficCar& o = m_cars[j];
        if (o.wrecked() || o.inJunction || o.lane.link == c.lane.link) continue;
        const float over = o.s + o.halfLength - m_net->laneLength(o.lane);
        if (over <= 0.0f) continue;
        consider(o.pos + o.forward() * (o.halfLength - o.halfWidth),
                 o.forward() * o.speed, o.halfWidth, o.speed < 0.8f);
    }
    return r;
}

bool Traffic::junctionClear(int me, int nodeId) const {
    const TrafficCar& c = m_cars[me];
    if (!c.nextLane.valid() || nodeId < 0) return true;
    const float myLeft = m_net->laneLength(c.lane) - c.s - c.halfLength;

    for (int j = 0; j < (int)m_cars.size(); ++j) {
        if (j == me) continue;
        const TrafficCar& o = m_cars[j];
        const bool inside = o.inJunction && o.node == nodeId;
        // Somebody at the line who has already committed to going counts too. Two
        // cars arriving together would otherwise both look at an empty junction
        // and both set off into it; whoever is nearer is the one who does, and a
        // dead heat goes to the lower index. Nearer and not lower, because the
        // other one may have its nose over the line already - and a driver made
        // to stop there is a bonnet in the middle of a junction.
        bool committed = !o.inJunction && o.entering && o.nextLane.valid() &&
                         m_net->nodeAhead(o.lane) == nodeId;
        if (committed) {
            const float lead = myLeft - (m_net->laneLength(o.lane) - o.s - o.halfLength);
            committed = (lead > 0.5f) || (lead > -0.5f && j < me);
        }
        if (!inside && !committed) continue;
        // Somebody out of my own lane is somebody I am following, not somebody I
        // am crossing: their curve IS my curve, and the gap to them is the car
        // following model's business.
        if (o.lane.sameLane(c.lane)) continue;
        if (spansConflict(c.conn, o.conn, c.halfWidth + o.halfWidth + 0.7f +
                          longSwing(c) + longSwing(o)))
            return false;
    }
    return true;
}

// ============================ the driving model ===============================
Vec3 Traffic::predict(int i, float t) const {
    if (i < 0 || i >= (int)m_cars.size() || !m_net) return Vec3();
    const TrafficCar& c = m_cars[(size_t)i];
    if (c.wrecked()) return c.pos + c.vel * t;

    float s = c.s + c.speed * t;
    const Vec3 side = m_net->laneRight(c.lane) * c.lateral;

    if (!c.inJunction) {
        const float len = m_net->laneLength(c.lane);
        if (s <= len || !c.nextLane.valid()) return m_net->lanePoint(c.lane, std::min(s, len)) + side;
        s -= len;
    }
    if (!c.nextLane.valid()) return c.pos;
    if (s <= c.conn.length) return c.conn.at(s);
    return m_net->lanePoint(c.nextLane,
                            std::min(s - c.conn.length, m_net->laneLength(c.nextLane)));
}

const Crossing* Traffic::crossingOn(int nodeId, int linkId) const {
    if (!m_cross || nodeId < 0 || linkId < 0) return nullptr;
    for (const Crossing& x : *m_cross)
        if (x.node == nodeId && x.link == linkId) return &x;
    return nullptr;
}

float Traffic::idm(const TrafficCar& c, const Ahead& a, float desired) const {
    const DriverTraits& d = c.drive;
    const float a0 = cfg.accelMax * d.accel;
    const float v  = c.speed;
    const float v0 = std::max(desired, 0.5f);
    const float free = 1.0f - sq(sq(v / v0));
    float acc = a0 * free;

    if (a.valid()) {
        // The gap a driver insists on: standstill room, plus their headway, plus
        // whatever closing speed has to be taken out. Wet asphalt lengthens the
        // headway rather than the reflexes - that is what people actually do.
        const float spook = (c.scare > 0.0f) ? 1.35f : 1.0f;
        const float T = cfg.headway * d.headway * lerpf(1.45f, 1.0f, m_grip) * spook;
        const float dv = v - a.speed;
        const float brake = 2.0f * std::sqrt(a0 * cfg.brakeComf * d.brake);
        const float want = cfg.minGap * d.minGap + std::max(0.0f, v * T + v * dv / brake);
        const float gap = std::max(a.gap, 0.35f);
        acc -= a0 * sq(want / gap);
    }
    return acc;
}

// What a bus and a cab do in the kerb lane. A stop comes back in `kerb` as one
// more stationary thing to stop behind, crawling for a fare as a factor on the
// speed they would have liked; everybody else gets nothing and a 1.
//
// Everything here is something the street has to be able to afford. Both want a
// second lane to be passed in, neither happens near a junction or in a queue,
// and both are dropped the moment that stops being true.
float Traffic::kerbside(int i, const Ahead& lead, float toEnd, float dt, Ahead& kerb) {
    TrafficCar& c = m_cars[i];
    c.kerbPull = 0.0f;
    if (c.kind != CarKind::Minibus && c.kind != CarKind::Taxi) return 1.0f;

    const int lanes = c.inJunction ? 0 : m_net->lanesOn(c.lane.link, c.lane.dir);
    const bool able = lanes >= 2 && c.lane.index == lanes - 1 &&
                      c.state == DriveState::Cruise && c.scare <= 0.0f;

    if (c.kind == CarKind::Minibus) {
        if (c.stopAt < 0.0f) return 1.0f;
        const float left = c.stopAt - c.s;
        const bool  there = c.speed < 0.35f && std::fabs(left) < 2.5f;
        bool off = !able || c.stopHold <= 0.0f || left < -2.5f;
        if (!off && !there && left < 34.0f) {
            // Somebody already standing past the stop, or a queue in the lane
            // the others would go round in: not this time.
            if (lead.valid() && lead.speed < 2.0f && lead.gap < left + 14.0f) off = true;
            Ahead front, back;
            scanNeighbour(i, m_net->neighbour(c.lane, -1), front, back);
            if (front.valid() && front.speed < 1.5f && front.gap < left + 18.0f) off = true;
        }
        if (off) {
            c.stopAt = -1.0f;
            c.stopHold = 0.0f;
            return 1.0f;
        }
        if (there) c.stopHold -= dt;
        if (left < 34.0f) {
            c.kerbPull = (c.stopHold > 0.9f) ? 0.40f : 0.0f;
            // The IDM stops a minimum gap short of whatever it is shown.
            kerb.gap = std::max(left + cfg.minGap * c.drive.minGap, 0.4f);
            kerb.speed = 0.0f;
        }
        return 1.0f;
    }

    // A cab with nobody in the back. It drifts over and rolls along the kerb for
    // a few seconds with an eye on the pavement - when nobody is behind it.
    if (c.fareT > 0.0f) {
        c.fareT -= dt;
        if (!able || toEnd < 24.0f) c.fareT = 0.0f;
        else c.kerbPull = 0.30f;
        return (c.fareT > 0.0f) ? 0.62f : 1.0f;
    }
    c.fareWait -= dt;
    if (c.fareWait > 0.0f || !able || toEnd < 36.0f || c.speed < 4.0f) return 1.0f;
    c.fareWait = rollRange(c.dice, 9.0f, 26.0f);
    Ahead front, back;
    scanNeighbour(i, c.lane, front, back);
    if (back.valid() && back.gap < 20.0f) return 1.0f;
    if (lead.valid() && lead.gap < 14.0f) return 1.0f;
    c.fareT = rollRange(c.dice, 2.5f, 4.5f);
    return 1.0f;
}

void Traffic::think(int i, float dt) {
    TrafficCar& c = m_cars[i];
    const DriverTraits& drv = c.drive;
    const float brakeComf = cfg.brakeComf * drv.brake;
    c.cooldown = std::max(0.0f, c.cooldown - dt);

    const float laneLen = m_net->laneLength(c.lane);
    const float toEnd = c.inJunction ? (c.conn.length - c.s) : (laneLen - c.s);
    const int   lanes = m_net->lanesOn(c.lane.link, c.lane.dir);

    // ---- 1. where am I going after this lane -------------------------------
    // The turn is picked well before the junction, and independently of the
    // lane they are in: that is what gives them time to be in the right one.
    // chooseExit then waits until they are (or until they run out of road).
    if (!c.inJunction && c.intentTurn < -1 && toEnd < 110.0f) {
        c.intentTurn = m_net->chooseTurn(c.lane, m_rng);
        // Nobody brings six metres down a street to swing it round the corner if
        // the next street will do: think again, on their own dice.
        for (int k = 0; k < 3 && c.intentTurn != 0 && isLong(c.kind); ++k)
            c.intentTurn = m_net->chooseTurn(c.lane, c.dice);
    }

    if (!c.inJunction && !c.nextLane.valid() && toEnd < 50.0f) {
        const int prefer = (c.intentTurn < -1) ? c.lane.index
                                               : m_net->laneForTurn(c.lane, c.intentTurn);
        if (c.lane.index == prefer || toEnd < 28.0f) {
            c.nextLane = m_net->chooseExit(c.lane, m_rng);
            for (int k = 0; k < 3 && isLong(c.kind) && c.nextLane.valid() &&
                            m_net->turnSign(c.lane, c.nextLane) > 0; ++k)
                c.nextLane = m_net->chooseExit(c.lane, c.dice);
            if (c.nextLane.valid()) {
                c.conn = m_net->connector(c.lane, c.nextLane);
                c.intentTurn = m_net->turnSign(c.lane, c.nextLane);
                if (c.intentTurn == 0) {
                    c.turnCap = 99.0f;
                } else {
                    // A quarter circle of this length has this radius, and a
                    // corner is taken at whatever lateral acceleration the
                    // driver accepts.
                    const float R = std::max(c.conn.length / HALF_PI, 2.0f);
                    c.turnCap = std::sqrt(cfg.turnLatAccel * m_grip * drv.corner * R);
                }
            }
        }
    }

    // ---- 2. how fast would I like to be going ------------------------------
    c.scare = std::max(0.0f, c.scare - dt);
    float desired = std::min(c.desiredSpeed, m_net->laneSpeed(c.lane) * 1.25f) *
                    lerpf(0.68f, 1.0f, m_grip);
    if (c.scare > 0.0f) desired *= 0.82f;
    if (c.inJunction) {
        desired = std::min(desired, c.turnCap);
    } else if (c.nextLane.valid() && c.turnCap < desired) {
        // Arrive at the corner already down to its speed: v^2 = cap^2 + 2 b d.
        const float d = std::max(toEnd, 0.1f);
        desired = std::min(desired, std::sqrt(sq(c.turnCap) + 2.0f * brakeComf * d));
    }
    // Ease off toward a crossing. Not a stop - the stop is for a body in it -
    // just the lift off that gives somebody at the kerb a gap they can read.
    if (!c.inJunction && !c.reckless && toEnd < 28.0f) {
        const int n = m_net->nodeAhead(c.lane);
        if (crossingOn(n, c.lane.link))
            desired = std::min(desired, lerpf(12.0f, 7.5f, drv.courtesy) + toEnd * 0.12f);
    }

    // ---- 3. every constraint, and the one that bites ----------------------
    const Ahead lead = scanAhead(i);
    const Ahead wall = scanObstacles(i);
    Ahead kerb;
    const float crawl = kerbside(i, lead, toEnd, dt, kerb);
    const float pace  = desired;       // what they would do with no business here
    desired *= crawl;
    float acc = idm(c, Ahead(), desired);
    acc = std::min(acc, idm(c, lead, desired));
    acc = std::min(acc, idm(c, wall, desired));
    acc = std::min(acc, idm(c, kerb, desired));
    // A slam on the brakes for something in the road is a near miss even if
    // they miss. They take the next half minute more carefully.
    if (wall.valid() && wall.gap < 5.5f && c.speed > 5.0f && acc < -3.5f)
        c.scare = std::max(c.scare, 4.5f);

    if (!c.inJunction) {
        const int n = m_net->nodeAhead(c.lane);
        const RoadNode& N = m_net->node(n);
        bool stop = false;

        // How far short of the line to stop. A light is stopped for with the
        // nose almost on it; a crossing is stopped for BEHIND it, because the
        // white lines are where somebody is about to be walking and a bumper
        // parked on them is a bumper somebody has to walk round.
        float lineBack = 0.6f;

        const Light lt = m_net->light(n, c.lane.link);
        if (lt == Light::Red) {
            stop = true;
        } else if (lt == Light::Yellow) {
            // The yellow decision: can I be through before it turns, and if not,
            // can I stop for it? A driver who cannot do either has to pick, and
            // the reckless ones pick wrong.
            const float left = m_net->lightRemaining(n, c.lane.link);
            const bool clears = c.speed * left > toEnd + c.halfLength;
            const float stopping = sq(c.speed) / (2.0f * brakeComf);
            stop = !clears && toEnd > stopping * 0.75f;
            if (c.reckless && !clears && toEnd < stopping * 1.8f) stop = false;
        }

        // An unsignalled crossroads is first come, first served: a car takes the
        // junction before it enters it and gives it back on the far side. The
        // node has to be recorded with the claim, not when the car finally
        // arrives - a claim nobody can look up is no claim at all.
        if (!N.signalled && N.legs >= 3 && n < (int)m_nodeClaim.size()) {
            if (!c.claimed) {
                // Having just given it back, they let somebody else try first -
                // otherwise the next frame hands it straight to whoever comes
                // earliest in the list, which is the same driver again.
                if (c.claimHold < 0.0f) c.claimHold = std::min(c.claimHold + dt, 0.0f);
                // And only whoever is at the head of the lane may take it: the
                // second car in the queue owning the junction is the first one
                // waiting for it for ever.
                const bool head = !lead.valid() || lead.gap > toEnd - c.halfLength;
                const bool free = head && c.claimHold >= 0.0f &&
                                  (m_nodeClaim[n] < 0 || m_nodeClaim[n] == i);
                if (toEnd < 9.0f) {
                    if (free) {
                        m_nodeClaim[n] = i;
                        c.claimed = true;
                        c.node = n;
                        c.claimHold = 0.0f;
                    }
                    else      stop = true;
                }
            } else if (c.speed < 0.3f) {
                // A claim that is never used is a junction that never clears.
                // Somebody who has been sat on it for several seconds - a
                // crossing that will not empty, a wreck in the way - gives it
                // back so the next approach can try.
                c.claimHold += dt;
                if (c.claimHold > 3.5f + 2.0f * drv.courtesy) {
                    if (m_nodeClaim[n] == i) m_nodeClaim[n] = -1;
                    c.claimed = false;
                    c.claimHold = -1.5f;
                    stop = true;
                }
            }
        } else {
            c.claimHold = 0.0f;
        }

        // The crossing on this approach. The traffic engine has no idea what a
        // pedestrian is: it has a place in the road that is marked as in use,
        // and a place in the road that is marked as about to be. The first one
        // is stopped for however late it is noticed - that is what the brakes
        // are for. The second is given way to only by somebody who can still
        // stop tidily, which is both the law and what people do.
        if (const Crossing* x = crossingOn(n, c.lane.link)) {
            const float stopping = sq(c.speed) / (2.0f * brakeComf);
            if (x->busy()) { stop = true; lineBack = 1.8f; }
            // Somebody merely waiting to cross is given way to where there is
            // nothing else to arrange it - and only there. At a signalled
            // crossing the light has already decided whose turn it is, and a
            // driver who brakes on a green for everyone stood at the kerb is
            // not being polite, they are being a traffic jam.
            else if (x->demanded() && !x->signalled && !c.reckless &&
                     toEnd > stopping * 0.85f) {
                stop = true;
                lineBack = 1.8f;
            }
        }

        // ... and the one on the way OUT, for a car that is turning across it.
        // Refusing to enter the junction is better than stopping in the middle
        // of it: a car halfway round a corner with somebody in front of it is
        // blocking the road it came from as well as the one it is joining.
        // Somebody waiting counts here, unlike on the approach: a crossing on
        // the road being turned INTO is one whose light, if it has one, is the
        // pedestrian's - the green that sent this car round the corner is the
        // same green that told them to walk.
        if (!stop && c.nextLane.valid() && toEnd < 6.0f + c.speed * 1.2f) {
            const Crossing* x = crossingOn(n, c.nextLane.link);
            if (x && (x->busy() || x->demanded())) stop = true;
        }

        // Look before pulling out. A green light says the other axis has been
        // stopped; it does not say the junction is empty, and the car still
        // finishing its left turn across it is exactly what an accident is.
        if (!stop && toEnd < 3.0f + c.speed * 1.0f && !junctionClear(i, n))
            stop = true;

        // Do not go into a junction you cannot get out of. Without this rule a
        // queue that has backed up through a crossing parks a car in the middle
        // of it, and the next green on the other axis drives straight into it.
        if (!stop && c.nextLane.valid() && toEnd < 4.0f + c.speed * 1.2f) {
            const Ahead exit = scanLane(i, c.nextLane, -(toEnd + c.conn.length), 90.0f);
            const float roomPast = exit.gap - toEnd - c.conn.length;
            if (exit.valid() && exit.speed < 1.5f &&
                roomPast < 2.0f * c.halfLength + cfg.minGap * std::max(drv.minGap, 1.0f))
                stop = true;
        }

        // Committed: from here the next thing that happens is the junction, and
        // everybody else arriving at it has to take that into account.
        c.entering = !stop && c.nextLane.valid() && toEnd < 3.5f + c.speed;

        if (stop) {
            // Stop with the NOSE at the line, not the centre of the car. Half a
            // car length matters more than it sounds: a junction is only a few
            // metres wide, so a car that stops astride its own stop line is
            // parked in the path of the road it is waiting to cross.
            Ahead line;
            line.gap = std::max(toEnd - c.halfLength - lineBack, 0.0f);
            line.speed = 0.0f;
            acc = std::min(acc, idm(c, line, desired));
        }

        // Stopped too late, with the bonnet out where somebody else has to go
        // round it - and, as often as not, waiting for exactly that somebody. A
        // driver puts it in reverse. Only as far as the line, only with the room
        // behind, and slower than walking.
        const float over = c.halfLength + 0.15f - toEnd;
        c.noseWait = (stop && over > 0.55f && c.speed < 0.05f &&
                      c.state == DriveState::Cruise) ? c.noseWait + dt : 0.0f;
        if (c.reversing || c.noseWait > 1.5f) {
            Ahead front, back;
            scanNeighbour(i, c.lane, front, back);
            c.reversing = stop && over > 0.0f && c.state == DriveState::Cruise &&
                          c.speed < 0.05f && (!back.valid() || back.gap > 0.9f);
        }
    } else if (c.nextLane.valid()) {
        // Already committed and somebody has stepped onto the crossing being
        // turned across. Now it IS worth stopping in the junction: the
        // alternative is driving over them.
        const Crossing* x = crossingOn(c.node, c.nextLane.link);
        if (x && x->busy()) {
            Ahead line;
            line.gap = std::max(toEnd - c.halfLength - 0.5f, 0.0f);
            line.speed = 0.0f;
            acc = std::min(acc, idm(c, line, desired));
        }
    }

    // The right foot is not a servo, and neither is the driver behind it. The
    // pedal moves at a human rate, and a car at a standstill does not pull away
    // the instant the one in front does - which is the whole reason a queue at a
    // green discharges as a wave, and why the fourth car gets through the
    // junction and the eighth does not.
    //
    // Braking is exempt from both lags. A driver who hesitates over the brake is
    // a driver who hits things, and that is a different sort of realism from the
    // one this is for.
    // A car that has come to rest is not braking at nine metres a second, it is
    // sitting on its brakes. Saying so is what stops the pedal lag from turning
    // a green light into a two second sulk while the number climbs back.
    if (c.speed < 0.05f) c.accel = std::max(c.accel, 0.0f);

    float pedal = clampf(acc, -cfg.brakeMax, cfg.accelMax * drv.accel);
    if (c.speed < 0.25f && pedal > 0.0f) {
        c.startWait += dt;
        if (c.startWait < c.reaction) pedal = 0.0f;
    } else if (c.speed > 0.6f) {
        c.startWait = 0.0f;
    }
    c.accel = (pedal < c.accel) ? pedal : damp(c.accel, pedal, cfg.accelLag * drv.pedal, dt);
    c.brakeLight = (c.accel < -0.7f) ? 1.0f : damp(c.brakeLight, 0.0f, 8.0f, dt);

    // ---- 4. the horn ------------------------------------------------------
    // Aimed at a body in the corridor, not at the car in front. A queue at a
    // red is not something you honk at; a person standing in the lane is.
    bool personInWay = false;
    if (m_obs && !c.inJunction) {
        const Vec3 f = c.forward(), rt = c.right();
        for (const TrafficObstacle& o : *m_obs) {
            if (o.vehicle || o.movable) continue;
            const Vec3 rel = o.pos - c.pos;
            const float along = dot(rel, f);
            if (along <= 0.0f || along > 12.0f) continue;
            if (std::fabs(dot(rel, rt)) > c.halfWidth + o.radius + 0.45f) continue;
            if (along - c.halfLength - o.radius < 7.0f) { personInWay = true; break; }
        }
    }
    if (personInWay && c.speed < 3.2f) {
        c.blockWait += dt;
        // A tap, then a pause, then another tap. Holding the horn down is
        // what a stuck keyboard does, not what a driver does.
        const float first = 1.15f - 0.75f * c.aggression;
        if (c.blockWait >= first && c.horn <= 0.0f &&
            std::fmod(c.blockWait - first, 1.8f) < dt + 1e-3f)
            c.horn = 0.40f;
    } else {
        c.blockWait = 0.0f;
    }
    c.horn = std::max(0.0f, c.horn - dt);

    // ---- 5. the blinker ---------------------------------------------------
    // A lane change owns it while it is happening. Otherwise it is the turn
    // they have already decided on, from far enough out that the car behind
    // can see it.
    if (c.state == DriveState::Changing) {
        c.blinker = (c.changeTo < 0.0f) ? -1.0f : 1.0f;
    } else if (kerb.valid()) {
        // Pulling up, standing with the hazards on, and asking to be let out.
        c.blinker = (c.speed > 0.6f) ? 1.0f : (c.stopHold > 0.9f) ? 2.0f : -1.0f;
    } else if (c.intentTurn != 0 && c.intentTurn > -2 && toEnd < 48.0f) {
        c.blinker = (float)c.intentTurn;
    } else {
        c.blinker = 0.0f;
    }

    // ---- 6. should I be in a different lane -------------------------------
    if (c.state != DriveState::Cruise || c.inJunction || kerb.valid()) return;

    const int prefer = (c.intentTurn < -1) ? c.lane.index
                                           : m_net->laneForTurn(c.lane, c.intentTurn);
    const bool destChange = (prefer != c.lane.index) && toEnd < 110.0f && toEnd > 16.0f;
    // A destination change is allowed through the cooldown: being in the wrong
    // lane at the line is worse than changing twice in four seconds.
    if (c.cooldown > 0.0f && !destChange) return;
    // Never over a junction, and never so late that the change would still be
    // going on at the stop line: a car straddling two lanes at a junction is in
    // both of them and in the way of both.
    if (lanes < 2 || c.s < 4.0f) return;
    if (!destChange && toEnd < 24.0f) return;

    const bool heldUp = lead.valid() && lead.speed < pace * drv.heldUp &&
                        lead.gap < 10.0f + c.speed * 1.8f;
    c.patience = heldUp ? c.patience + dt : 0.0f;

    int want = 0;
    if (destChange) {
        want = (prefer < c.lane.index) ? -1 : 1;
    } else if ((lead.valid() && lead.stuck && lead.gap < 18.0f) ||
               (wall.valid() && wall.stuck && wall.gap < 16.0f) ||
               (personInWay && c.blockWait > 2.4f)) {
        // A wreck, a parked car, or a body that has not moved after the horn:
        // they are not going to pull away.
        want = -1;
    } else if (c.patience > drv.patience) {
        want = -1;                      // pull out towards the centre and pass
    } else if (drv.hunt > 0.0f && c.intentTurn == 0 && c.speed > 2.0f &&
               lead.valid() && lead.gap < 16.0f + c.speed * 1.8f) {
        // Not held up yet, but there is more road in the other lane: the shorter
        // queue, the gap that has just opened. Whoever drives all day takes it -
        // unless they are about to turn, and need the lane they are in for that.
        for (int side = -1; side <= 1 && want == 0; side += 2) {
            const LaneRef over = m_net->neighbour(c.lane, side);
            if (!over.valid()) continue;
            Ahead front, back;
            scanNeighbour(i, over, front, back);
            if (front.gap > lead.gap + drv.hunt && !front.stuck) want = side;
        }
    } else if (!heldUp && (c.passing || drv.kerbLane) && c.lane.index < lanes - 1 &&
               (!lead.valid() || lead.gap > 28.0f)) {
        // The road is clear: get back in. How clear it has to be is a matter of
        // who is asking - a truck lives over there, a cab does not bother.
        Ahead front, back;
        scanNeighbour(i, m_net->neighbour(c.lane, 1), front, back);
        if (front.gap > drv.keepRight || (front.valid() && front.speed > pace)) want = 1;
    }
    if (want == 0) return;
    const bool pullOut = (want < 0) && !destChange;

    LaneRef target = m_net->neighbour(c.lane, want);
    // Already in the overtaking lane with somebody slow in front of it - the
    // only way past is on the outside, which is what a real driver ends up doing.
    if (!target.valid() && want == -1) target = m_net->neighbour(c.lane, 1);
    if (!target.valid() || !laneChangeSafe(i, target)) return;

    c.passing = pullOut && target.index < c.lane.index;
    c.state = DriveState::Changing;
    c.targetIndex = target.index;
    c.changeFrom = c.lateral;
    c.changeTo = (float)(target.index - c.lane.index) * m_net->laneWidth(c.lane);
    c.changeT = 0.0f;
    // The turn ahead was picked for the lane being left, and which turns are even
    // allowed depends on the lane - so it has to be picked again from the new one.
    c.nextLane = LaneRef();
    c.turnCap = 99.0f;
    c.blinker = (c.changeTo < 0.0f) ? -1.0f : 1.0f;
    c.patience = 0.0f;
}

// ================================ motion =====================================
void Traffic::advance(int i, float dt) {
    TrafficCar& c = m_cars[i];

    c.speed = std::max(0.0f, c.speed + c.accel * dt);
    // Backing up is a place, not a speed: everything that asks how fast this car
    // is going is asking about the way it faces, and the answer is not at all.
    float ds = c.speed * dt;
    if (c.reversing) {
        c.speed = 0.0f;
        c.accel = 0.0f;
        ds = -0.6f * dt;
    }
    c.s = std::max(c.s + ds, 0.0f);
    c.wheelSpin += ds / std::max(c.wheelRadius, 0.05f);

    // A lane change is a lateral offset that grows and then becomes the new lane.
    auto settle = [&]() {
        c.lane.index = c.targetIndex;
        c.lateral = 0.0f;
        c.lateralRate = 0.0f;
        c.state = DriveState::Cruise;
        c.cooldown = cfg.changeWait * c.drive.changeWait;
        c.blinker = 0.0f;
        c.nextLane = LaneRef();          // the turn was picked for the old lane
        c.turnCap = 99.0f;
    };
    if (c.state == DriveState::Changing) {
        c.changeT += dt / std::max(cfg.changeTime * c.drive.changeTime, 0.1f);
        if (c.changeT >= 1.0f) {
            settle();
        } else {
            const float was = c.lateral;
            c.lateral = lerpf(c.changeFrom, c.changeTo, smoothstep01(c.changeT));
            c.lateralRate = (c.lateral - was) / std::max(dt, 1e-4f);
        }
    } else if (!c.inJunction && (c.lateral != 0.0f || c.kerbPull != 0.0f)) {
        // Over towards the kerb, and back into the middle of the lane - at the
        // rate the car is rolling, because a parked one does not slide sideways.
        const float was = c.lateral;
        c.lateral = damp(c.lateral, c.kerbPull, 0.22f * c.speed, dt);
        if (c.kerbPull == 0.0f && std::fabs(c.lateral) < 0.004f) c.lateral = 0.0f;
        c.lateralRate = (c.lateral - was) / std::max(dt, 1e-4f);
    }

    // ---- handing over from a lane to a junction curve and back -------------
    if (!c.inJunction) {
        const float len = m_net->laneLength(c.lane);
        if (c.s >= len) {
            if (c.state == DriveState::Changing) settle();   // straighten up first
            if (!c.nextLane.valid()) {
                c.nextLane = m_net->chooseExit(c.lane, m_rng);
                if (c.nextLane.valid()) c.conn = m_net->connector(c.lane, c.nextLane);
            }
            if (!c.nextLane.valid()) {                       // nowhere left to go
                c.s = len - 0.01f;
                c.speed = 0.0f;
                return;
            }
            c.node = m_net->nodeAhead(c.lane);
            c.inJunction = true;
            c.reversing = false;
            c.noseWait = 0.0f;
            c.s -= len;
            c.lateral = 0.0f;
            c.lateralRate = 0.0f;
        }
    } else if (c.s >= c.conn.length) {
        c.s -= c.conn.length;
        c.lane = c.nextLane;
        c.nextLane = LaneRef();
        c.inJunction = false;
        if (c.claimed && c.node >= 0 && c.node < (int)m_nodeClaim.size() &&
            m_nodeClaim[c.node] == i)
            m_nodeClaim[c.node] = -1;
        c.claimed = false;
        c.entering = false;
        c.node = -1;
        c.turnCap = 99.0f;
        c.intentTurn = -2;
        c.claimHold = 0.0f;
        c.passing = false;
        c.s = std::min(c.s, m_net->laneLength(c.lane) - 0.01f);
        planStop(c, *m_net);
    }
}

void Traffic::placeOnPath(int i) {
    TrafficCar& c = m_cars[i];
    Vec3 p, t;
    if (c.inJunction) {
        p = c.conn.at(c.s);
        t = c.conn.tangent(c.s);
    } else {
        p = m_net->lanePoint(c.lane, c.s) + m_net->laneRight(c.lane) * c.lateral;
        t = m_net->laneDir(c.lane);
    }
    c.pos = Vec3(p.x, c.cgHeight, p.z);

    const float pathYaw = std::atan2(t.x, t.z);
    // Moving over is a real steering input, so it shows in the body angle and in
    // the front wheels rather than the car sliding sideways.
    // No steering lock puts a car across its own lane, though: moving over at a
    // crawl is the same arc, taken slowly, and not a car going sideways.
    const float drift = clampf(std::atan2(c.lateralRate, std::max(c.speed, 2.0f)),
                               -0.34f, 0.34f);
    c.yaw = pathYaw + drift;

    // What the front wheels are doing: the curve of the path, plus the drift.
    float curvature = 0.0f;
    if (c.inJunction && c.conn.length > 0.5f) {
        const Vec3 t2 = c.conn.tangent(std::min(c.s + 1.0f, c.conn.length));
        curvature = wrapPi(std::atan2(t2.x, t2.z) - pathYaw);
    }
    c.steer = clampf(std::atan(c.wheelBase * curvature) + drift * 1.6f, -0.62f, 0.62f);
    // `curvature` is radians per metre of this path, so the body turns at that
    // times the speed. Nothing on the rail needs it; whoever is standing next
    // to the rear wheel does.
    c.yawRate = clampf(curvature * c.speed, -3.0f, 3.0f);
}

float Traffic::groundAt(float x, float z) const {
    if (m_height) return m_height(m_heightUser, x, z);
    if (m_ground) return m_ground->heightAt(x, z);
    return 0.0f;
}

Vec3 Traffic::groundNormal(float x, float z) const {
    if (m_height) {
        const float eps = 0.35f;
        return heightFieldNormal(groundAt(x - eps, z), groundAt(x + eps, z),
                                 groundAt(x, z - eps), groundAt(x, z + eps), eps);
    }
    if (m_ground) return m_ground->normalAt(x, z);
    return Vec3(0, 1, 0);
}

void Traffic::driveWreck(int i, float dt) {
    TrafficCar& c = m_cars[i];
    c.wreckAge += dt;

    // Locked wheels and a dead engine. Nothing here is a tyre model: the car
    // has stopped being a car and is a box on the ground. Dry rubber holds
    // about 0.78 g; ice is the same Coulomb the shoes already use, so a wreck
    // on a glazed hill keeps going for the same reason a body does. The
    // surface multiplies that: sand is not tarmac, and the box sits in it.
    const float kG = 9.81f;
    const Vec3 n = groundNormal(c.pos.x, c.pos.z);
    const Vec3 gWorld(0.0f, -kG, 0.0f);
    const Vec3 gTan = gWorld - n * dot(gWorld, n);
    const Vec3 gXZ(gTan.x, 0.0f, gTan.z);
    GroundFeel feel;
    if (m_ground) feel = m_ground->sample(c.pos.x, c.pos.z).feel;
    const float mu = clampf(combinedTraction(m_grip, feel) * 0.78f, 0.06f, 1.10f);
    const float hold = mu * kG * std::max(n.y, 0.15f);

    c.vel += gXZ * dt;
    const float v = lengthXZ(c.vel);
    if (v > 0.02f) {
        const float drag = hold * dt;
        if (drag >= v) c.vel = Vec3();
        else           c.vel = c.vel * ((v - drag) / v);
    } else if (lengthXZ(gXZ) <= hold) {
        c.vel = Vec3();
    }

    c.pos += c.vel * dt;
    c.pos.y = groundAt(c.pos.x, c.pos.z) - feel.sink + c.cgHeight;
    c.yaw = wrapPi(c.yaw + c.yawRate * dt);
    c.yawRate = damp(c.yawRate, 0.0f, 2.6f, dt);
    c.speed = lengthXZ(c.vel);
    c.accel = 0.0f;
    c.wheelSpin += c.speed * dt / std::max(c.wheelRadius, 0.05f);
    c.blinker = 2.0f;                        // hazards
    c.brakeLight = (c.wreckAge < 2.0f) ? 1.0f : 0.0f;
}

// =============================== collisions ==================================
void Traffic::crash(int i, int other, const Vec3& point, const Vec3& normal,
                    float closing, int obstacleId, float otherMass) {
    TrafficCar& c = m_cars[i];
    const float mEff = (c.mass * otherMass) / std::max(c.mass + otherMass, 1.0f);

    TrafficImpact im;
    im.car = i;
    im.other = other;
    im.obstacleId = obstacleId;
    im.point = point;
    im.normal = normal;
    im.dir = normal * -1.0f;
    im.speed = closing;
    im.energy = 0.5f * mEff * sq(closing);
    im.mass = mEff;
    m_impacts.push_back(im);

    if (!c.wrecked()) {
        // Off the rail. From here on it is a free body, and the lane it was in
        // keeps it in the queue as something doing zero.
        c.state = DriveState::Wrecked;
        c.vel = c.forward() * c.speed;
        c.wreckAge = 0.0f;
        c.patience = 0.0f;
        c.reversing = false;
        c.fareT = 0.0f;
        c.stopAt = -1.0f;
        if (c.claimed && c.node >= 0 && c.node < (int)m_nodeClaim.size() &&
            m_nodeClaim[c.node] == i)
            m_nodeClaim[c.node] = -1;
        c.claimed = false;
    }

    const float share = otherMass / std::max(c.mass + otherMass, 1.0f);
    const Vec3  dv = normal * (closing * share * 1.15f);
    c.vel += dv;

    // The spin. A hit off the centre line turns the car, which is the difference
    // between a shunt and a car ending up across two lanes.
    const Vec3  r = point - c.pos;
    const Vec3  J = dv * c.mass;
    const float inertia = std::max(c.mass * (sq(2.0f * c.halfWidth) +
                                             sq(2.0f * c.halfLength)) / 12.0f, 1.0f);
    c.yawRate = clampf(c.yawRate + (r.z * J.x - r.x * J.z) / inertia, -5.0f, 5.0f);
    c.damage = saturate(c.damage + closing / 24.0f);
    c.speed = lengthXZ(c.vel);
}

void Traffic::collide() {
    const int n = (int)m_cars.size();

    // ---- traffic against traffic -------------------------------------------
    for (int i = 0; i < n; ++i) {
        TrafficCar& a = m_cars[i];
        for (int j = i + 1; j < n; ++j) {
            TrafficCar& b = m_cars[j];
            const float reach = a.halfLength + b.halfLength + 0.5f;
            if (lengthXZ(b.pos - a.pos) > reach) continue;

            Rect2 ra{ a.pos, a.right(), a.forward(), a.halfWidth, a.halfLength };
            Rect2 rb{ b.pos, b.right(), b.forward(), b.halfWidth, b.halfLength };
            Vec3 nrm;
            float depth = 0.0f;
            if (!rectOverlap(ra, rb, nrm, depth)) continue;

            const Vec3 va = a.wrecked() ? a.vel : a.forward() * a.speed;
            const Vec3 vb = b.wrecked() ? b.vel : b.forward() * b.speed;
            const float closing = dot(vb - va, nrm);
            const Vec3  point = (a.pos + b.pos) * 0.5f;

            if (closing > cfg.crashSpeed) {
                crash(i, j, point, nrm, closing, -1, b.mass);
                crash(j, i, point, nrm * -1.0f, closing, -1, a.mass);
            } else {
                // A nudge in a queue. Take the overlap out and let the one behind
                // lift off, rather than turning a parking speed touch into a
                // pile up.
                if (!a.wrecked()) { a.s -= depth * 0.5f; a.speed = std::min(a.speed, b.speed); }
                if (!b.wrecked()) { b.s += depth * 0.5f; }
                if (a.wrecked() || b.wrecked()) {
                    a.pos += nrm * (depth * 0.5f);
                    b.pos -= nrm * (depth * 0.5f);
                }
            }
        }
    }

    // ---- traffic against everything the game handed us ---------------------
    if (!m_obs) return;
    for (int i = 0; i < n; ++i) {
        TrafficCar& c = m_cars[i];
        const Vec3 f = c.forward(), rt = c.right();
        for (const TrafficObstacle& o : *m_obs) {
            const Vec3 rel = o.pos - c.pos;
            if (o.halfLength > 0.0f) {
                if (lengthXZ(rel) > c.halfLength + o.halfLength + o.halfWidth + 0.5f) continue;
                collideBox(i, o);
                continue;
            }
            if (lengthXZ(rel) > c.halfLength + o.radius + 0.5f) continue;

            // Circle against the body box, in the car's own frame.
            const float x = dot(rel, rt), z = dot(rel, f);
            const float cx = clampf(x, -c.halfWidth, c.halfWidth);
            const float cz = clampf(z, -c.halfLength, c.halfLength);
            const float dx = x - cx, dz = z - cz;
            const float d2 = dx * dx + dz * dz;
            if (d2 > sq(o.radius)) continue;

            const float d = std::sqrt(std::max(d2, 1e-6f));
            const Vec3 nrm = (d2 > 1e-5f) ? (rt * (-dx / d) + f * (-dz / d))
                                          : f * -1.0f;
            const Vec3 vc = c.wrecked() ? c.vel : f * c.speed;
            const float closing = dot(o.vel - vc, nrm);
            const Vec3 point = c.pos + rt * cx + f * cz;

            if (o.vehicle) {
                if (closing > cfg.crashSpeed) {
                    crash(i, -1, point, nrm, closing, o.id, 1400.0f);
                } else if (!c.wrecked()) {
                    c.speed = std::min(c.speed, std::max(dot(o.vel, f), 0.0f));
                    c.s -= (o.radius - d) * 0.5f;
                }
            } else if (o.movable) {
                // Two masses, the same exchange the player's bumper already
                // does through IBarrier. A cone is a tap; a dumpster is a shunt.
                if (closing > 0.40f) {
                    const float om = std::max(o.mass, 1.0f);
                    const float red = c.mass * om / (c.mass + om);
                    TrafficImpact im;
                    im.car = i;
                    im.obstacleId = o.id;
                    im.point = point;
                    im.normal = nrm;
                    im.dir = nrm * -1.0f;
                    im.speed = closing;
                    im.energy = 0.5f * red * sq(closing);
                    im.mass = c.mass;
                    m_impacts.push_back(im);
                    if (!c.wrecked()) {
                        const float share = om / (c.mass + om);
                        c.speed *= 1.0f - 0.55f * share;
                        c.s -= (o.radius - d) * share;
                    }
                }
            } else {
                // A body. It does not wreck the car, it goes under it - the game
                // is told, and the crowd does the rest.
                if (closing > 1.0f) {
                    TrafficImpact im;
                    im.car = i;
                    im.obstacleId = o.id;
                    im.point = point;
                    im.normal = nrm;
                    im.dir = nrm * -1.0f;
                    im.speed = closing;
                    im.energy = 0.5f * 70.0f * sq(closing);
                    im.mass = c.mass;
                    m_impacts.push_back(im);
                    if (!c.wrecked()) {
                        c.speed *= 0.82f;
                        c.scare = std::max(c.scare, 6.0f);
                    }
                }
            }
        }
    }
}

// A car that is not one of ours - the player's, a remote player's - met as the
// box it is. A hard hit is the same crash two traffic cars have. A lean is
// shared out: the rail lets a traffic car give way along its lane and nowhere
// else, so a bumper pressed into its door is pushed back entirely, and one
// pressed into its tail shares the overlap with it. Whatever the rail could
// not take goes back to the game as a soft impact - without it the player's
// car simply drove through the side of a stopped one at a crawl.
void Traffic::collideBox(int i, const TrafficObstacle& o) {
    TrafficCar& c = m_cars[i];
    const Vec3 f = c.forward(), rt = c.right();
    const Vec3 of = normalizeSafe(Vec3(o.fwd.x, 0.0f, o.fwd.z), Vec3(0, 0, 1));
    const Vec3 orr(of.z, 0.0f, -of.x);

    Rect2 ra{ c.pos, rt, f, c.halfWidth, c.halfLength };
    Rect2 rb{ Vec3(o.pos.x, c.pos.y, o.pos.z), orr, of, o.halfWidth, o.halfLength };
    Vec3 nrm;
    float depth = 0.0f;
    if (!rectOverlap(ra, rb, nrm, depth)) return;

    // Where they touch: the corners of either box that are inside the other.
    // Nose into a door is the two front corners; a scrape is one of each.
    auto inside = [](const Rect2& R, const Vec3& p) {
        const Vec3 d = p - R.c;
        return std::fabs(dot(d, R.ax)) <= R.hx && std::fabs(dot(d, R.az)) <= R.hz;
    };
    Vec3 sum;
    int k = 0;
    for (int s = 0; s < 4; ++s) {
        const float sx = (s & 1) ? 1.0f : -1.0f, sz = (s & 2) ? 1.0f : -1.0f;
        const Vec3 pa = ra.c + ra.ax * (ra.hx * sx) + ra.az * (ra.hz * sz);
        const Vec3 pb = rb.c + rb.ax * (rb.hx * sx) + rb.az * (rb.hz * sz);
        if (inside(rb, pa)) { sum += pa; ++k; }
        if (inside(ra, pb)) { sum += pb; ++k; }
    }
    const Vec3 point = (k > 0) ? sum * (1.0f / (float)k) : (ra.c + rb.c) * 0.5f;

    const Vec3 vc = c.wrecked() ? c.vel : f * c.speed;
    const float closing = dot(o.vel - vc, nrm);

    if (o.vehicle && closing > cfg.crashSpeed) {
        crash(i, -1, point, nrm, closing, o.id, std::max(o.mass, 400.0f));
        // Crashed or not, the boxes still overlap; the game moves its own car.
        m_impacts.back().depth = depth * 0.5f;
        if (c.wrecked()) c.pos += nrm * (depth * 0.5f);
        return;
    }

    // How much of the overlap this car can take itself.
    float mine = 0.0f;
    if (c.wrecked()) {
        mine = 0.5f;
        c.pos += nrm * (depth * mine);
    } else {
        // Half the overlap, but only along the lane: sliding s by that much
        // opens the gap by along^2 of it, and a door gets nothing.
        const float along = dot(nrm, f);            // - = the obstacle is ahead
        c.s += 0.5f * along * depth;
        mine = 0.5f * along * along;
        if (along < -0.3f)
            c.speed = std::min(c.speed, std::max(dot(o.vel, f), 0.0f));
    }

    TrafficImpact im;
    im.car = i;
    im.obstacleId = o.id;
    im.point = point;
    im.normal = nrm;
    im.dir = nrm * -1.0f;
    im.speed = std::max(closing, 0.0f);
    const float om = std::max(o.mass, 1.0f);
    im.mass = c.mass * om / (c.mass + om);
    im.energy = 0.5f * im.mass * sq(im.speed);
    im.soft = true;
    im.depth = depth * (1.0f - mine);
    m_impacts.push_back(im);
}

// ================================= frame =====================================
void Traffic::update(float dt, const Vec3& viewPos, const Vec3& viewFwd) {
    if (!m_net || dt <= 0.0f) return;
    dt = std::min(dt, 0.1f);

    m_impacts.clear();
    m_net->updateSignals(dt);

    const Vec3 fwd = normalizeSafe(Vec3(viewFwd.x, 0.0f, viewFwd.z), Vec3(0, 0, 1));
    despawn(viewPos, fwd);
    spawn(viewPos, fwd);
    index();

    for (int i = 0; i < (int)m_cars.size(); ++i) {
        m_cars[i].clock += dt;
        if (m_cars[i].wrecked()) {
            driveWreck(i, dt);
        } else {
            think(i, dt);
            advance(i, dt);
            placeOnPath(i);
        }
        m_cars[i].blinker = m_cars[i].wrecked() ? 2.0f : m_cars[i].blinker;
    }
    collide();
}

void Traffic::applyHit(int carIndex, const Vec3& point, const Vec3& dir, float energy) {
    if (carIndex < 0 || carIndex >= (int)m_cars.size() || energy <= 0.0f) return;
    TrafficCar& c = m_cars[carIndex];
    c.damage = saturate(c.damage + energy / 70000.0f);

    // Enough to move it is enough to take it off the rail; anything less is a
    // dent in a car that keeps driving.
    if (energy < 9000.0f) return;
    const Vec3 n = normalizeSafe(Vec3(dir.x, 0.0f, dir.z), c.forward());
    const float dv = std::sqrt(2.0f * energy / std::max(c.mass, 1.0f));
    crash(carIndex, -1, point, n, std::min(dv, 25.0f), -1, c.mass);
}

// ================================ readouts ===================================
int Traffic::wrecks() const {
    int n = 0;
    for (const TrafficCar& c : m_cars) if (c.wrecked()) ++n;
    return n;
}

int Traffic::stopped() const {
    int n = 0;
    for (const TrafficCar& c : m_cars) if (!c.wrecked() && c.speed < 0.6f) ++n;
    return n;
}

float Traffic::averageSpeed() const {
    if (m_cars.empty()) return 0.0f;
    float sum = 0.0f;
    for (const TrafficCar& c : m_cars) sum += c.speed;
    return sum / (float)m_cars.size();
}

} // namespace pm
