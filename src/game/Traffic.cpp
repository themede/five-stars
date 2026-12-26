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
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// Paint the traffic comes in. Muted on purpose: a street full of primaries reads
// as a toy, and the player's own car should be the bright one.
const Vec3 kTrafficPaint[] = {
    Vec3(0.72f, 0.73f, 0.75f),   // silver
    Vec3(0.18f, 0.19f, 0.21f),   // graphite
    Vec3(0.86f, 0.87f, 0.88f),   // white
    Vec3(0.34f, 0.12f, 0.13f),   // dark red
    Vec3(0.12f, 0.20f, 0.36f),   // navy
    Vec3(0.20f, 0.31f, 0.24f),   // bottle green
    Vec3(0.55f, 0.48f, 0.36f),   // beige
    Vec3(0.09f, 0.28f, 0.42f),   // steel blue
};
constexpr int kPaintCount = (int)(sizeof(kTrafficPaint) / sizeof(kTrafficPaint[0]));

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

// Two things further apart in height than this are on different roads.
constexpr float kOtherLevel = 3.0f;
// ... measured from the land: forty metres down a hill it is a storey lower, and still in front.
bool otherLevel(const Vec3& a, const Vec3& b) { return std::fabs(Land::over(a) - Land::over(b)) > kOtherLevel; }
// Seconds of green a driver leaves to those still walking before he looks for his own way over.
constexpr float kPeoplePatience = 2.0f;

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

void Traffic::clearShut() {
    if (!m_net) return;
    for (int i = (int)m_cars.size() - 1; i >= 0; --i) if (m_net->shut(m_cars[(size_t)i].lane.link)) removeCar(i);
    index();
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
static void fit(TrafficCar& c, const ChassisSpec& sp) {
    c.halfLength  = sp.bodyLength * 0.5f;
    c.halfWidth   = sp.bodyWidth * 0.5f;
    c.cgHeight    = sp.cgHeight;
    c.wheelBase   = sp.wheelbase;
    c.wheelRadius = sp.tyre.radius;
    c.mass        = sp.mass;
    c.track       = 0.5f * (sp.trackFront + sp.trackRear);
    c.tyreWidth   = sp.tyre.width;
    c.toFront     = sp.wheelbase * (1.0f - clampf(sp.frontWeight, 0.2f, 0.8f));
}

void Traffic::stray(const TrafficCar& as, const ChassisSpec& sp) {
    TrafficCar c = as;
    fit(c, sp);
    c.id = ++m_ids;
    c.lane = LaneRef();
    c.state = DriveState::Wrecked;
    c.stray = true;
    c.wreckAge = 5.0f;                         // its lamps were out before it was hit
    m_cars.push_back(c);
}

bool Traffic::addCar(const LaneRef& lane, float s, bool primed) {
    if (!m_net || !lane.valid()) return false;
    if ((int)m_cars.size() >= cfg.maxCars + 4) return false;

    const float len = m_net->laneLength(lane);
    s = clampf(s, 0.0f, std::max(len - 1.0f, 0.0f));
    if (len - s < 8.0f) return false;          // too close to the next junction

    // Room to appear in. Checked against every car on the road rather than the
    // lane index, because a car that is halfway through a lane change is on both.
    for (const TrafficCar& o : m_cars) {
        // Streaming runs before the queue index is rebuilt. Honour both
        // occupied lanes here too, including the target from the first
        // frame of a lane change. The newcomer cannot dodge a merging car.
        const bool merging = o.state == DriveState::Changing &&
                             o.lane.sameRoad(lane) && o.targetIndex == lane.index;
        if ((o.lane.sameLane(lane) || merging) && std::fabs(queuePos(o) - s) < 11.0f)
            return false;
        if (o.inJunction && o.nextLane.sameLane(lane) && o.conn.length - o.s + s < 11.0f)
            return false;
    }

    // Nor where a bus or a lorry is, nor so close behind one that it cannot stop.
    if (m_obs) {
        const Vec3 p = m_net->lanePoint(lane, s), f = m_net->laneDirAt(lane, s);
        for (const TrafficObstacle& o : *m_obs) {
            const Vec3 rel = o.pos - p;
            if (!o.vehicle || otherLevel(o.pos, p)) continue;
            const float along = dot(rel, f), side = std::fabs(rel.x * f.z - rel.z * f.x), half = std::max(o.halfLength, o.radius);
            if (side < 2.6f + o.halfWidth && along > -(half + 10.0f) && along < half + 32.0f) return false;
        }
    }

    TrafficCar c;
    c.id = ++m_ids;
    c.lane = lane;
    c.s = s;
    // Preserve the passenger-car mix. Trucks and buses take up substantially
    // more lane space and should not each be as common as a compact.
    const float pick=rnd01();
    if (pick>=.98f) c.kind=CarKind::CityBus;
    else if (pick>=.94f) c.kind=CarKind::BoxTruck;
    else if (pick>=.82f) {
        // More everyday vehicles than exotics. Keep the old commercial
        // probabilities and the number of random draws per spawn intact.
        constexpr int first=int(CarKind::Regent);
        c.kind=CarKind(std::min(int(CarKind::Count)-1,first+int((pick-.82f)/.12f*(int(CarKind::Count)-first))));
    }
    else if (pick>=.68f)
        c.kind=CarKind(kOriginalCars+int((pick-.68f)/.14f*(int(CarKind::Regent)-kOriginalCars)));
    else c.kind=CarKind(int((pick/.68f)*int(CarKind::BoxTruck)));

    // The body comes from the very spec the player's car is built from, so a van
    // in the traffic is the same size as a van the player can drive.
    const ChassisSpec sp = dress ? dress((uint32_t)(rnd01() * 16777216.0f), c) : carChassis(c.kind);
    fit(c, sp);

    c.aggression = rnd01();
    c.reckless   = rnd01() < cfg.recklessFrac;
    // A pushy driver is a quick one off the line as well as a close one behind.
    c.reaction   = rndRange(cfg.reactMin, cfg.reactMax) * (1.25f - 0.5f * c.aggression);
    if (c.model < 0) c.paint = kTrafficPaint[(int)(rnd01() * (float)kPaintCount) % kPaintCount];

    const float limit = m_net->laneSpeed(lane);
    c.temper = rndRange(0.80f, 1.02f + 0.20f * c.aggression);
    if (commercialCab(c.kind)) {
        c.reckless = false;
        c.aggression *= .52f;
        c.temper = std::min(.94f, c.temper * (c.kind == CarKind::CityBus ? .84f : .91f));
    }
    c.desiredSpeed = limit * c.temper;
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
    // is the streaming making one.
    const float toLine = std::max(len - s - 6.0f, 0.0f);
    c.speed = std::min(c.speed, std::sqrt(2.0f * cfg.brakeComf * toLine));
    // Nor right behind somebody who stands, faster than it can stop for them.
    for (const TrafficCar& o : m_cars) {
        const float on = queuePos(o) - s - c.halfLength - o.halfLength - 2.0f;
        if (o.lane.sameLane(lane) && on > -2.5f && on < 60.0f) c.speed = std::min(c.speed, std::sqrt(sq(o.wrecked() ? 0.0f : o.speed) + 2.0f * cfg.brakeComf * std::max(on, 0.0f)));
    }

    m_cars.push_back(c);
    placeOnPath((int)m_cars.size() - 1);
    return true;
}

bool Traffic::adopt(const LaneRef& lane, float s, float v, const std::function<ChassisSpec(TrafficCar&)>& what) {
    const auto was = dress;
    dress = [&](uint32_t, TrafficCar& c) { return what(c); };
    const bool in = addCar(lane, s, true);
    dress = was;
    if (in) m_cars.back().speed = std::min(v, m_cars.back().speed);
    return in;
}

void Traffic::release(uint32_t id) {
    for (int i = 0; i < (int)m_cars.size(); ++i) if (m_cars[(size_t)i].id == id) { removeCar(i); return; }
}

void Traffic::removeCar(int i) {
    if (i < 0 || i >= (int)m_cars.size()) return;
    m_cars.erase(m_cars.begin() + i);
}

int Traffic::most(const Vec3& viewPos) {
    if (cfg.room <= 0.0f) return cfg.maxCars;
    if (lengthXZ(viewPos - m_mostAt) > 25.0f) {
        m_mostAt = viewPos;
        float metres = 0.0f;
        std::vector<int> near_;
        m_net->linksNear(viewPos, cfg.spawnMax, near_);
        for (int id : near_)
            for (int dir = 0; dir < 2; ++dir) {
                const int lanes = m_net->link(id).lanes[dir];
                if (lanes <= 0) continue;
                LaneRef r;
                r.link = id; r.dir = dir; r.index = 0;
                const float len = m_net->laneLength(r);
                for (float s = 5.0f; s < len; s += 10.0f)
                    if (lengthXZ(m_net->lanePoint(r, s) - viewPos) < cfg.spawnMax) metres += 10.0f * (float)lanes;
            }
        m_most = (int)(metres / cfg.room);
    }
    return std::min(cfg.maxCars, m_most);
}

void Traffic::prime(const Vec3& viewPos) {
    if (!m_net) return;
    for (int k = 0, full = most(viewPos); k < cfg.maxCars * 3 && (int)m_cars.size() < full; ++k) {
        LaneRef lane;
        float s = 0.0f;
        if (!m_net->spotNear(viewPos, 18.0f, cfg.spawnMax, m_rng, lane, s)) break;
        addCar(lane, s, true);
    }
    index();
}

void Traffic::spawn(const Vec3& viewPos, const Vec3& viewFwd) {
    int want = most(viewPos) - (int)m_cars.size();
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
            if (facing > cfg.viewCos && dist < cfg.popDist) continue;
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

        bool gone = (dist > cfg.despawn) || (!seen && dist > cfg.behind) || (!seen && dist > 25.0f && m_net->shut(c.lane.link));
        // A wreck is cleared once it has been sat there long enough AND nobody
        // is looking at it: cars do not vanish out of a rear view mirror.
        if (c.stray) gone = dist > cfg.despawn || (!seen && c.wreckAge > 4.0f * cfg.wreckLife && dist > 50.0f);
        else if (c.wrecked() && !c.kept && c.wreckAge > cfg.wreckLife && (!seen || dist > 50.0f))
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
    return c.lane.valid() ? m_net->laneId(c.lane) : -1;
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
bool Traffic::laneOver(const TrafficCar& c, const LaneRef& lane, const Crossing& x) const {
    if (!m_obs) return false;                      // nobody to look at: the crossing's word is all there is
    const Vec3 from = m_net->lanePoint(lane, 0.0f), dir = m_net->laneDir(lane), side = m_net->laneRight(lane);
    const Vec3 at = from + dir * dot(x.mid - from, dir);
    for (const TrafficObstacle& o : *m_obs) {
        if (o.vehicle || o.movable) continue;
        const Vec3 rel = o.pos - at;
        if (std::fabs(dot(rel, dir)) > 4.0f || otherLevel(o.pos, at)) continue;
        const float across = dot(rel, side), v = dot(o.vel, side), wide = c.halfWidth + o.radius + 0.35f;
        if (std::fabs(across) < wide) return false;
        // The longer he has stood, the smaller the gap he takes.
        const float far_ = c.peopleWait > 7.0f ? 0.8f : c.peopleWait > 4.0f ? 1.5f : 2.9f;
        for (float t = 0.7f; t < far_; t += 0.7f) if (std::fabs(across + v * t) < wide) return false;
    }
    return true;
}

bool Traffic::between(TrafficCar& c, const LaneRef& lane, const Crossing& x, Light light) const {
    if (light != Light::Green || !m_obs) return false;
    if (c.peopleGo > 0.0f) return true;
    if (c.peopleWait < kPeoplePatience || !laneOver(c, lane, x)) return false;
    c.peopleGo = 5.0f;                             // once he goes he goes, and does not stop on the stripes
    return true;
}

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
        // What he is going round is not what he follows.
        if (c.order.around != 0.0f && queuePos(o) < c.order.aroundTo + 1.0f && (o.wrecked() || o.will.shut || o.order.blink == 2) && o.speed < 0.3f) continue;
        const float gap = d - c.halfLength - o.halfLength;
        if (gap < r.gap) {
            r.gap = std::max(gap, -0.5f);
            r.speed = o.wrecked() ? 0.0f : o.speed;
            r.stuck = o.wrecked() || o.will.shut;
            r.who = j;
        }
    }
    return r;
}

Traffic::Ahead Traffic::scanAhead(int me) const {
    const TrafficCar& c = m_cars[me];
    const float window = m_net->fast(c.lane) ? cfg.fastLook : 70.0f;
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
    // else's gap. An aggressive driver takes a smaller one.
    const bool fast = m_net->fast(c.lane);
    const float needFront = std::max(4.0f + 0.55f * c.speed - 2.5f * c.aggression, 3.5f);
    if (front.valid() && front.gap < needFront +
        (fast ? std::max(0.0f, c.speed - front.speed) * 2.0f : 0.0f)) return false;

    // Behind: whoever is back there must not have to stand on the brakes. The gap
    // has to cover the whole manoeuvre, not the instant it starts - a car closing
    // at eight metres a second eats twelve of them while we are still moving over.
    const float closing = std::max(0.0f, back.speed - c.speed);
    const float needBack = std::max(4.5f + closing * (changeTime(c) + 0.7f) -
                                    1.0f * c.aggression, 3.0f) +
                           (fast ? 0.25f * back.speed * (back.valid() ? 1.0f : 0.0f) : 0.0f);
    if (back.valid() && back.gap < needBack) return false;
    if (m_obs) {
        const Vec3 p = m_net->lanePoint(target, c.s), f = m_net->laneDirAt(target, c.s);
        for (const TrafficObstacle& o : *m_obs) {
            const Vec3 rel = o.pos - p;
            if (!o.vehicle || otherLevel(o.pos, p)) continue;
            const float along = dot(rel, f), side = std::fabs(rel.x * f.z - rel.z * f.x), half = c.halfLength + std::max(o.halfLength, o.radius);
            const float vo = dot(o.vel, f), wide = o.halfWidth > 0.0f ? o.halfWidth : o.radius;
            if (side > c.halfWidth + wide + 0.3f) continue;
            if (along > 0.0f ? along < half + needFront + std::max(c.speed - vo, 0.0f) * 1.5f
                             : -along < half + 3.0f + std::max(vo - c.speed, 0.0f) * changeTime(c)) return false;
        }
    }
    return true;
}

Traffic::Ahead Traffic::scanObstacles(int me) const {
    Ahead r;
    const TrafficCar& c = m_cars[me];
    const bool round = c.order.around != 0.0f && !c.inJunction;
    const Vec3 f = round ? m_net->laneDirAt(c.lane, c.s) : c.forward(), rt = round ? m_net->laneRightAt(c.lane, c.s) : c.right();

    // Anything in the strip of road directly in front of the bumper. A corridor
    // test rather than a path test: over the thirty metres that matter it is the
    // same answer, and it costs four dot products.
    auto consider = [&](const Vec3& p, const Vec3& v, float radius, bool stuck, int who = -1) {
        const Vec3 rel = p - c.pos;
        const float along = dot(Vec3(rel.x, 0.0f, rel.z), f);
        if (along <= 0.0f || along > 55.0f || otherLevel(p, c.pos)) return;
        // Going round: the strip is where he will drive, not where he is.
        if (std::fabs(dot(rel, rt) + (round ? c.lateral - c.order.around : 0.0f)) > c.halfWidth + (round ? std::min(radius, 1.25f) : radius) + 0.20f) return;
        const float gap = along - c.halfLength - radius;
        if (gap < r.gap) {
            r.gap = std::max(gap, -0.5f);
            r.speed = dot(v, f);
            r.stuck = stuck;
            r.who = who;
        }
    };

    if (m_obs)
        for (const TrafficObstacle& o : *m_obs)
            if (!o.behind) consider(o.pos, o.vel, o.radius, lengthXZ(o.vel) < 0.8f, (int)(&o - m_obs->data()));

    // Wrecks, wherever they finished up. Their queue slot is frozen where the
    // crash happened, so this is what covers one that slid across a junction or
    // ended up facing the wrong way.
    for (int j = 0; j < (int)m_cars.size(); ++j) {
        if (j == me || !m_cars[j].wrecked()) continue;
        const TrafficCar& w = m_cars[j];
        // One that still stands along the kerb is no wider than it is.
        const float across = w.stray ? std::fabs(std::sin(w.yaw - m_cars[(size_t)me].yaw)) : 1.0f;
        consider(w.pos, Vec3(), std::max(w.halfWidth, w.halfLength * 0.75f * across), true);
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

// Whether a body that follows a curve from s0 to its end, and a little beyond, keeps off one that
// stands at `at`: the real corners, for a long car's bonnet swings wide of its path.
static bool sweepClear(const PathSpan& path, float s0, float hw, float hl, const Vec3& at, const Vec3& dir, float ohw, float ohl) {
    constexpr float air = 0.25f;
    const float end = path.length + hl;
    for (float s = s0; s <= end; s += 0.7f) {
        const Vec3 f = path.tangent(std::min(s, path.length));
        const Vec3 p = path.at(std::min(s, path.length)) + f * std::max(s - path.length, 0.0f), e = at - p;
        const float c = std::fabs(f.x * dir.x + f.z * dir.z), q = std::fabs(f.x * dir.z - f.z * dir.x);
        const float a = std::fabs(e.x * f.x + e.z * f.z), b = std::fabs(e.x * f.z - e.z * f.x);
        const float u = std::fabs(e.x * dir.x + e.z * dir.z), w = std::fabs(e.x * dir.z - e.z * dir.x);
        if (a < hl + ohl * c + ohw * q + air && b < hw + ohl * q + ohw * c + air &&
            u < ohl + hl * c + hw * q + air && w < ohw + hl * q + hw * c + air) return false;
    }
    return true;
}

// Somebody comes the other way, in the lane beside this one, and will be here within seconds.
bool Traffic::meets(const TrafficCar& c) const {
    const LaneRef other{ c.lane.link, 1 - c.lane.dir, 0 };
    if (m_net->lanesOn(other.link, other.dir) <= 0) return false;
    const float here = m_net->laneLength(c.lane) - c.s;
    for (int j : inLane(other)) {
        if (j < 0 || j >= (int)m_cars.size() || m_cars[(size_t)j].inJunction) continue;
        const float to = here - m_cars[(size_t)j].s;
        if (to > -8.0f && to < 14.0f + 3.0f * (c.speed + m_cars[(size_t)j].speed)) return true;
    }
    return false;
}

// How far into the curve a car may wait for its gap so that the one opposite, who turns left as
// well, gets round in front of it. Negative: there is no such place, it waits at the line.
float Traffic::poiseAt(const TrafficCar& c, int nodeId) const {
    const RoadNode& N = m_net->node(nodeId);
    PathSpan over = c.conn;                                  // the same turn from the other side
    for (Vec3* p : { &over.p0, &over.p1, &over.p2 }) { p->x = 2.0f * N.pos.x - p->x; p->z = 2.0f * N.pos.z - p->z; }
    // ... and whoever comes straight on from there, in the lane next to the middle.
    PathSpan on = over;
    const Vec3 way = over.tangent(0.0f);
    on.length = 2.0f * N.radius; on.p2 = on.p0 + way * on.length; on.p1 = on.p0 + way * (0.5f * on.length);
    for (float s = clampf(N.radius - 0.5f * m_net->laneWidth(c.lane) - c.halfLength + 0.4f, 1.2f, 0.45f * c.conn.length); s >= 0.6f; s -= 0.6f)
        if (sweepClear(on, 0.0f, 1.0f, 2.5f, c.conn.at(s), c.conn.tangent(s), c.halfWidth, c.halfLength) &&
            sweepClear(over, 0.0f, 1.0f, 2.5f, c.conn.at(s), c.conn.tangent(s), c.halfWidth, c.halfLength)) return s;
    return -1.0f;
}

bool Traffic::junctionClear(int me, int nodeId) const {
    const TrafficCar& c = m_cars[me];
    if (!c.nextLane.valid() || nodeId < 0) return true;

    for (int j = 0; j < (int)m_cars.size(); ++j) {
        if (j == me) continue;
        const TrafficCar& o = m_cars[j];
        const bool inside = o.inJunction && o.node == nodeId;
        // Somebody at the line who has already committed to going counts too. Two
        // cars arriving together would otherwise both look at an empty junction
        // and both set off into it; the lower index gets to be the one who does.
        const bool committed = !o.inJunction && o.entering && o.nextLane.valid() &&
                               (j < me || c.inJunction) && m_net->nodeAhead(o.lane) == nodeId;
        if (!inside && !committed) continue;
        // Somebody out of my own lane is somebody I am following, not somebody I
        // am crossing: their curve IS my curve, and the gap to them is the car
        // following model's business.
        if (o.lane.sameLane(c.lane)) continue;
        // One who waits in the middle for his gap is a thing to go past, not a path to cross.
        if (o.poised && inside) {
            const Vec3 stand = o.conn.at(std::max(o.holdAt, o.s)), dir = o.conn.tangent(std::max(o.holdAt, o.s));
            if (sweepClear(c.conn, c.inJunction ? c.s : 0.0f, c.halfWidth, c.halfLength, stand, dir, o.halfWidth, o.halfLength)) continue;
        }
        if (spansConflict(c.conn, o.conn, c.halfWidth + o.halfWidth + 0.7f))
            return false;
    }
    return true;
}

bool Traffic::oncoming(int me, int nodeId) const {
    const TrafficCar& c = m_cars[me];
    const Vec3 f = m_net->laneDirAt(c.lane, m_net->laneLength(c.lane));
    Vec3 at = m_net->node(nodeId).pos;
    at.y += Land::streetAt(at.x, at.z);            // a node is a place of the flat plan
    // Seconds until its tail is out of their way. The longer it waits the less it asks for beyond that.
    const float rest = (c.inJunction ? c.conn.length - c.s : m_net->laneLength(c.lane) - c.s + c.conn.length) + c.halfLength;
    const float v = std::max(c.speed, 1.0f), reach = std::min(c.turnCap, 6.5f);
    const float up = std::max((reach - v) / 2.4f, 0.0f), run = 0.5f * (v + reach) * up;
    const float need = (rest < run ? 2.0f * rest / (v + reach) : up + (rest - run) / reach) + std::max(1.6f - 0.8f * c.aggression - 0.06f * std::min(c.peopleWait + c.poisedFor, 12.0f), 0.3f);
    // With one lane everybody behind him stands as long as he does. So he slips over before the one across from
    // him has got going, and when that has not worked for a while somebody who still can lets him in.
    const bool narrow = m_net->lanesOn(c.lane.link, c.lane.dir) < 2;
    const float waited = c.peopleWait + c.poisedFor, bold = 3.0f - 4.0f * c.aggression;
    for (int j = 0; j < (int)m_cars.size(); ++j) {
        const TrafficCar& o = m_cars[j];
        if (j == me || o.wrecked() || o.lane.link == c.lane.link) continue;
        if (o.inJunction ? o.node != nodeId : m_net->nodeAhead(o.lane) != nodeId) continue;
        if (o.intentTurn < 0 && o.intentTurn > -2) continue;                 // turns left as well: junctionClear settles that
        if (dot(m_net->laneDirAt(o.lane, m_net->laneLength(o.lane)), f) > -0.7f) continue;
        if (o.inJunction) { if (dot(o.pos - at, f) > -(o.halfLength + c.halfWidth + 1.0f)) return true; continue; }
        const float to = m_net->laneLength(o.lane) - o.s - o.halfLength;
        const Light l = m_net->lightFor(nodeId, o.lane.link, 0);
        if (l == Light::Red || (l == Light::Yellow && to > 0.12f * sq(o.speed) + 1.0f)) continue;
        // Stands, and has a reason to that will last. What held it a moment ago may be gone by now
        // for both of them, so only a full street beyond counts, and one who means to stand.
        if (o.speed < 0.6f && (o.sees.halt == HaltExit || o.will.shut)) continue;
        if (narrow && o.speed < 0.5f && to > -0.5f && (waited > bold || o.accel < 0.3f)) continue;
        if (narrow && waited > 7.0f && to > 3.0f + sq(o.speed) / 4.5f) continue;
        const float there = to + 1.5f, u = std::max(o.speed, 2.0f);
        // From a stand it takes a second to be off, and nobody turns in front of a moving bonnet.
        if ((o.speed < 1.0f ? 0.8f + std::sqrt(2.0f * there / 2.2f) : there / u) < need) return true;
    }
    if (m_obs)
        for (const TrafficObstacle& o : *m_obs) {
            if (!o.vehicle) continue;
            const Vec3 e = o.pos - at;
            const float v0 = -dot(o.vel, f), ahead = dot(e, f);
            if (v0 < 1.0f || otherLevel(o.pos, at) || std::fabs(e.x * f.z - e.z * f.x) > 8.0f || ahead < -o.halfLength - 2.0f) continue;
            if ((ahead - o.halfLength - 2.0f) / std::max(v0, 2.0f) < need) return true;
        }
    return false;
}

// Something that means to stand there, so soon after the corner that whoever turns in behind it stays in the junction.
bool Traffic::shutBeyond(const TrafficCar& c, const LaneRef& exit) const {
    if (!m_obs || !exit.valid()) return false;
    const Vec3 from = m_net->lanePoint(exit, 0.0f), dir = m_net->laneDirAt(exit, 0.0f), side = m_net->laneRightAt(exit, 0.0f);
    for (const TrafficObstacle& o : *m_obs) {
        if (!o.vehicle || lengthXZ(o.vel) > 0.3f) continue;
        const Vec3 e = o.pos - from;
        const float s = dot(e, dir), hl = o.halfLength > 0.0f ? o.halfLength : o.radius, hw = o.halfWidth > 0.0f ? o.halfWidth : o.radius;
        if (s + hl < 0.0f || s - hl > 2.0f * c.halfLength + 5.0f || otherLevel(o.pos, from)) continue;
        if (std::fabs(dot(e, side)) < hw + c.halfWidth) return true;
    }
    return false;
}

bool Traffic::wayOver(const TrafficCar& c, const LaneRef& lane, const Crossing& x, float seconds) const {
    if (!m_obs) return !x.busy();
    const Vec3 from = m_net->lanePoint(lane, 0.0f), dir = m_net->laneDirAt(lane, 0.0f), side = m_net->laneRightAt(lane, 0.0f);
    const Vec3 at = from + dir * dot(x.mid - from, dir);
    bool anybody = false;
    for (const TrafficObstacle& o : *m_obs) {
        if (o.vehicle || o.movable) continue;
        const Vec3 rel = o.pos - at;
        if (std::fabs(dot(rel, dir)) > 4.0f || otherLevel(o.pos, at)) continue;
        const float across = dot(rel, side), v = dot(o.vel, side), wide = c.halfWidth + o.radius + 0.45f;
        if (std::fabs(across) > 0.5f * x.length + 1.0f) continue;
        anybody = true;
        if (std::fabs(across) < wide) return false;
        for (float t = 0.5f; t < seconds; t += 0.5f) if (std::fabs(across + v * t) < wide) return false;
    }
    return anybody || !x.busy();                   // somebody we were not shown: take the crossing's word
}

void Traffic::corner(TrafficCar& c, bool flow) const {
    c.conn = m_net->connector(c.lane, c.nextLane);
    if (!flow) c.intentTurn = m_net->turnSign(c.lane, c.nextLane);
    c.turnCap = flow || c.intentTurn == 0 ? 99.0f
        : std::sqrt(cfg.turnLatAccel * m_grip * (0.8f + 0.5f * c.aggression) * std::max(c.conn.length / HALF_PI, 2.0f));
}

// The way out of the junction, for somebody who knows where he is going.
void Traffic::takeExit(int me, float toEnd, bool flow, bool fast) {
    TrafficCar& c = m_cars[me];
    const int n = m_net->nodeAhead(c.lane), lanes = m_net->lanesOn(c.lane.link, c.lane.dir);
    // A driver who has overlooked his street (Drivers.h) does not follow the order either.
    const int turn = !flow && c.will.turn > -2 && c.will.turn != c.order.turn ? c.will.turn : c.order.turn;
    if (c.state == DriveState::Cruise && c.intentTurn != turn && (c.intentTurn < -1 || toEnd > 12.0f || c.exitShut > 1.5f)) { c.intentTurn = turn; c.exitShut = 0.0f; c.nextLane = LaneRef(); c.turnCap = 99.0f; }
    if (c.nextLane.valid() || toEnd > (fast ? 120.0f : 50.0f)) return;
    const int legs = m_net->node(n).legs;
    const int prefer = flow ? c.lane.index : m_net->laneForTurn(c.lane, turn);
    if (c.lane.index != prefer && toEnd > 14.0f && legs > 2) return;
    if (!flow && turn == c.order.turn && c.order.link >= 0 && !m_net->shut(c.order.link) && (c.lane.index == prefer || legs <= 2)) {
        const int out = m_net->lanesOn(c.order.link, c.order.dir);
        const int same = std::min(c.lane.index + std::max(out - lanes, 0) * (c.lane.index == lanes - 1 && lanes > 1 ? 1 : 0), out - 1);
        c.nextLane = { c.order.link, c.order.dir, legs <= 2 ? std::min(c.lane.index, out - 1) : turn < 0 ? 0 : turn > 0 ? out - 1 : std::max(same, 0) };
    } else {
        // Not in the lane for it: on with the others, and another way from there.
        if (!flow && c.lane.index != prefer) c.missed = true;
        c.nextLane = m_net->chooseExit(c.lane, m_rng);
        for (int k = 0; k < 8 && !flow && c.nextLane.valid() && m_net->turnSign(c.lane, c.nextLane) != 0 && c.lane.index != prefer; ++k) c.nextLane = m_net->chooseExit(c.lane, m_rng);
    }
    if (c.nextLane.valid()) corner(c, flow);
}

// ============================ the driving model ===============================
Vec3 Traffic::predict(int i, float t) const {
    if (i < 0 || i >= (int)m_cars.size() || !m_net) return Vec3();
    const TrafficCar& c = m_cars[(size_t)i];
    if (c.wrecked()) return c.pos + c.vel * t;

    float s = c.s + c.speed * t;
    const Vec3 side = m_net->laneRightAt(c.lane, c.s) * c.lateral;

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
    if (m_net->link(linkId).fast()) return nullptr;       // nobody walks over one
    // Two per link in link order, unless something has been left out.
    for (size_t k = 2 * (size_t)linkId; k < 2 * (size_t)linkId + 2 && k < m_cross->size(); ++k)
        if ((*m_cross)[k].node == nodeId && (*m_cross)[k].link == linkId) return &(*m_cross)[k];
    for (const Crossing& x : *m_cross)
        if (x.node == nodeId && x.link == linkId) return &x;
    return nullptr;
}

float Traffic::idm(const TrafficCar& c, const Ahead& a, float desired) const {
    const float v  = c.speed;
    const float v0 = std::max(desired, 0.5f);
    const float free = 1.0f - sq(sq(v / v0));
    float acc = cfg.accelMax * free;

    if (a.valid()) {
        // The gap a driver insists on: standstill room, plus their headway, plus
        // whatever closing speed has to be taken out. Wet asphalt lengthens the
        // headway rather than the reflexes - that is what people actually do.
        const float spook = (c.scare > 0.0f) ? 1.35f : 1.0f;
        const float T = cfg.headway * (1.35f - 0.7f * c.aggression) *
                        lerpf(1.45f, 1.0f, m_grip) * lerpf(1.0f, cfg.wetHeadway, m_wet) * spook * std::max(c.will.gap, 0.75f);
        const float dv = v - a.speed;
        const float brake = 2.0f * std::sqrt(cfg.accelMax * brakePlan());
        const float want = cfg.minGap + std::max(c.will.room, 0.0f) + std::max(0.0f, v * T + v * dv / brake);
        const float gap = std::max(a.gap, 0.35f);
        acc -= cfg.accelMax * sq(want / gap);
    }
    return acc;
}

// Nobody stops harder than their tyres. Dry, brakeMax is the whole of it.
float Traffic::brakeMost(const TrafficCar& c) const {
    if (m_wet <= 0.0f && c.afloat <= 0.0f) return cfg.brakeMax;
    const float road = cfg.brakeMax * m_grip * (1.0f - c.afloat);
    return std::max(lerpf(cfg.brakeMax, road, saturate(std::max(m_wet, c.afloat) * 4.0f)), 0.8f);
}

void Traffic::think(int i, float dt) {
    TrafficCar& c = m_cars[i];
    c.cooldown = std::max(0.0f, c.cooldown - dt);

    const float laneLen = m_net->laneLength(c.lane);
    const float toEnd = c.inJunction ? (c.conn.length - c.s) : (laneLen - c.s);
    // On a highway or a ramp, and running into a node nobody stops at.
    const bool fast = m_net->fast(c.lane);
    const bool flow = !c.inJunction && m_net->node(m_net->nodeAhead(c.lane)).freeFlow;

    // ---- 1. where am I going after this lane -------------------------------
    // The turn is picked well before the junction, and independently of the
    // lane they are in: that is what gives them time to be in the right one.
    // chooseExit then waits until they are (or until they run out of road).
    c.holds = false;
    const bool ordered = cfg.thinks && !c.inJunction && c.order.on && c.order.node == m_net->nodeAhead(c.lane);
    if (ordered) takeExit(i, toEnd, flow, fast);
    if (!c.inJunction && c.intentTurn < -1 && toEnd < (flow ? cfg.fastPlan : 110.0f))
        c.intentTurn = m_net->chooseTurn(c.lane, m_rng);
    // A will of its own, as long as there is time to get into the lane for it.
    if (!ordered && !c.inJunction && !flow && c.will.turn > -2 && c.intentTurn != c.will.turn && c.state == DriveState::Cruise && toEnd > 30.0f && toEnd < 110.0f) {
        uint32_t dice = c.id * 2654435761u | 1u;
        for (int k = 0; k < 12; ++k) if (m_net->chooseTurn(c.lane, dice) == c.will.turn) { c.intentTurn = c.will.turn; c.nextLane = LaneRef(); c.turnCap = 99.0f; break; }
    }

    if (!ordered && !c.inJunction && !c.nextLane.valid() && toEnd < (fast ? 120.0f : 50.0f)) {
        const int prefer = (c.intentTurn < -1) ? c.lane.index
                                               : m_net->laneForTurn(c.lane, c.intentTurn);
        if (c.lane.index == prefer || toEnd < 28.0f) {
            c.nextLane = m_net->chooseExit(c.lane, m_rng);
            for (int k = 0; k < 10 && !flow && c.will.turn > -2 && c.will.turn == c.intentTurn && c.nextLane.valid() && m_net->turnSign(c.lane, c.nextLane) != c.will.turn; ++k)
                c.nextLane = m_net->chooseExit(c.lane, m_rng);
            if (c.nextLane.valid()) {
                c.conn = m_net->connector(c.lane, c.nextLane);
                if (!flow) c.intentTurn = m_net->turnSign(c.lane, c.nextLane);
                if (flow || c.intentTurn == 0) {
                    c.turnCap = 99.0f;
                } else {
                    // A quarter circle of this length has this radius, and a
                    // corner is taken at whatever lateral acceleration the
                    // driver accepts.
                    const float R = std::max(c.conn.length / HALF_PI, 2.0f);
                    c.turnCap = std::sqrt(cfg.turnLatAccel * m_grip *
                                          (0.8f + 0.5f * c.aggression) * R);
                }
            }
        }
    }

    // ---- 2. how fast would I like to be going ------------------------------
    c.scare = std::max(0.0f, c.scare - dt);
    float desired = std::min(c.desiredSpeed, m_net->laneSpeed(c.lane) * 1.25f) *
                    lerpf(0.68f, 1.0f, m_grip);
    if (m_wet > 0.0f || m_rain > 0.0f)       // the timid lift off twice as much as the pushy
        desired *= 1.0f - ((1.0f - cfg.wetSpeed) * m_wet + (1.0f - cfg.rainSpeed) * m_rain) * (1.4f - 0.8f * c.aggression);
    // Nobody drives into deep water at full speed if they saw it in time.
    if (c.puddleMM > cfg.deepMM && !c.reckless) {
        const float cap = lerpf(11.0f, 6.5f, saturate((c.puddleMM - cfg.deepMM) / 25.0f));
        const float room = std::max(c.puddleGap - c.halfLength, 0.0f);
        // Never a stamp on the brakes for it: a car already in it lifts off.
        desired = std::min(desired, std::max(std::sqrt(sq(cap) + 2.0f * 1.8f * room), 0.93f * c.speed));
    }
    if (c.scare > 0.0f) desired *= 0.82f;
    desired = std::min(desired * clampf(c.will.pace, 0.2f, 1.3f), std::max(c.will.cap, 0.5f));
    // Down to the speed of a slower road before it starts: off a highway onto
    // its ramp, off the ramp's end into the street.
    if (fast && c.nextLane.valid()) {
        const float cap = m_net->laneSpeed(c.nextLane) * c.temper;
        const float d = c.inJunction ? 0.0f : std::max(toEnd, 0.0f);
        desired = std::min(desired, std::sqrt(sq(cap) + 2.0f * 2.2f * d));
    }
    if (c.inJunction) {
        desired = std::min(desired, c.turnCap);
    } else if (c.nextLane.valid() && c.turnCap < desired) {
        // Arrive at the corner already down to its speed: v^2 = cap^2 + 2 b d.
        const float d = std::max(toEnd, 0.1f);
        desired = std::min(desired, std::sqrt(sq(c.turnCap) + 2.0f * brakePlan() * d));
    }
    // Ease off toward a crossing. Not a stop - the stop is for a body in it -
    // just the lift off that gives somebody at the kerb a gap they can read.
    if (!c.inJunction && !c.reckless && toEnd < 28.0f) {
        const int n = m_net->nodeAhead(c.lane);
        if (crossingOn(n, c.lane.link))
            desired = std::min(desired, lerpf(7.5f, 12.0f, c.aggression) + toEnd * 0.12f);
    }

    // ---- 3. every constraint, and the one that bites ----------------------
    float acc = idm(c, Ahead(), desired);
    const Ahead lead = scanAhead(i);
    const Ahead wall = scanObstacles(i);
    acc = std::min(acc, idm(c, lead, desired));
    acc = std::min(acc, idm(c, wall, desired));
    if (c.will.ghost < 1e8f) {
        Ahead own;
        own.gap = std::max(c.will.ghost + cfg.minGap, 0.0f); own.speed = c.will.ghostSpeed;
        acc = std::min(acc, idm(c, own, desired));
    }
    c.sees = DriverSees();
    c.sees.gap = lead.gap; c.sees.speed = lead.valid() ? lead.speed : 0.0f; c.sees.ahead = lead.who;
    c.sees.wall = wall.gap;
    if (wall.valid()) {
        c.sees.wallStands = wall.stuck; c.sees.wallCar = true;
        if (m_obs && wall.who >= 0) { const TrafficObstacle& o = (*m_obs)[(size_t)wall.who]; c.sees.wallId = o.id; c.sees.wallCar = o.vehicle; }
    }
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
        float lineBack = 0.6f + std::max(c.will.shy, 0.0f);
        // In a narrow street the line is further back, so everything there is to look at begins earlier.
        const float early = cfg.thinks && !fast && m_net->node(n).signalled && m_net->lanesOn(c.lane.link, c.lane.dir) < 2 ? 1.8f : 0.0f;
        uint8_t halt = 0;
        auto because = [&](bool was, uint8_t why) { if (stop && !was) halt = (uint8_t)(halt | why); return stop; };
        bool so = false;

        const int way = cfg.thinks && c.intentTurn == -1 ? -1 : 0;           // the arrow is only for those who go left
        const Light lt = way ? m_net->lightFor(n, c.lane.link, way) : m_net->light(n, c.lane.link);
        if (lt == Light::Red) {
            stop = true;
        } else if (lt == Light::Yellow) {
            // The yellow decision: can I be through before it turns, and if not,
            // can I stop for it? A driver who cannot do either has to pick, and
            // the reckless ones pick wrong.
            const float left = way && m_net->plan() ? m_net->plan()->left(n, c.lane.link, way) : m_net->lightRemaining(n, c.lane.link);
            const bool clears = c.speed * left > toEnd + c.halfLength;
            const float stopping = sq(c.speed) / (2.0f * brakePlan());
            stop = !clears && toEnd > stopping * 0.75f;
            if (c.reckless && !clears && toEnd < stopping * 1.8f && c.speed * (left + 0.5f) > toEnd) stop = false;
        }
        if (cfg.thinks && c.order.keepOut) stop = true;
        so = because(so, HaltLight);
        c.sees.green = N.signalled && lt == Light::Green;

        // An unsignalled crossroads is first come, first served: a car takes the
        // junction before it enters it and gives it back on the far side. The
        // node has to be recorded with the claim, not when the car finally
        // arrives - a claim nobody can look up is no claim at all.
        if (!N.signalled && !N.freeFlow && N.legs >= 3 && n < (int)m_nodeClaim.size()) {
            // On a narrow junction leave the swept corner of a turning bus
            // clear even before it arrives. A stopped queue cannot back up
            // when the next driver claims the turn.
            lineBack=std::max(lineBack,5.1f-N.radius);
            if (!c.claimed) {
                const bool free = (m_nodeClaim[n] < 0 || m_nodeClaim[n] == i);
                if (free && toEnd < 9.0f) {
                    m_nodeClaim[n] = i;
                    c.claimed = true;
                    c.node = n;
                    c.claimHold = 0.0f;
                } else if (!free) {
                    const float braking=sq(c.speed)/(2.f*std::max(.1f,cfg.brakeComf));
                    stop |= toEnd<std::max(9.f,braking+lineBack+c.halfLength);
                }
            } else if (c.speed < 0.3f) {
                // A claim that is never used is a junction that never clears.
                // Somebody who has been sat on it for several seconds - a
                // crossing that will not empty, a wreck in the way - gives it
                // back so the next approach can try.
                c.claimHold += dt;
                if (c.claimHold > 5.5f - 2.0f * c.aggression) {
                    if (m_nodeClaim[n] == i) m_nodeClaim[n] = -1;
                    c.claimed = false;
                    c.claimHold = 0.0f;
                    stop = true;
                }
            }
        } else {
            c.claimHold = 0.0f;
        }

        so = because(so, HaltJunction);

        // The crossing on this approach. The traffic engine has no idea what a
        // pedestrian is: it has a place in the road that is marked as in use,
        // and a place in the road that is marked as about to be. The first one
        // is stopped for however late it is noticed - that is what the brakes
        // are for. The second is given way to only by somebody who can still
        // stop tidily, which is both the law and what people do.
        if (const Crossing* x = crossingOn(n, c.lane.link)) {
            const float stopping = sq(c.speed) / (2.0f * brakePlan());
            // On a green that never empties one goes as soon as the own lane is free.
            if (x->busy() && !between(c, c.lane, *x, lt)) {
                stop = true;
                lineBack = 1.8f + std::max(c.will.shy, 0.0f);
            }
            // Somebody merely waiting to cross is given way to where there is
            // nothing else to arrange it - and only there. At a signalled
            // crossing the light has already decided whose turn it is, and a
            // driver who brakes on a green for everyone stood at the kerb is
            // not being polite, they are being a traffic jam.
            else if (x->demanded() && !x->signalled && (!c.reckless || c.will.gives) && !c.will.takes &&
                     toEnd > stopping * 0.85f) {
                stop = true;
                lineBack = 1.8f + std::max(c.will.shy, 0.0f);
            }
        }

        so = because(so, HaltCrossing);

        // ... and the one on the way OUT, for a car that is turning across it.
        // Refusing to enter the junction is better than stopping in the middle
        // of it: a car halfway round a corner with somebody in front of it is
        // blocking the road it came from as well as the one it is joining.
        // Somebody waiting counts here, unlike on the approach: a crossing on
        // the road being turned INTO is one whose light, if it has one, is the
        // pedestrian's - the green that sent this car round the corner is the
        // same green that told them to walk.
        if (!stop && c.nextLane.valid() && toEnd < 6.0f + early + c.speed * 1.2f) {
            const Crossing* x = crossingOn(n, c.nextLane.link);
            if (cfg.thinks && N.signalled) {
                // Into the junction as soon as his own lane of it will be free when he gets there.
                if (x && x->busy() && c.nextLane.link != c.lane.link && m_net->turnSign(c.lane, c.nextLane) != 0 && c.peopleGo <= 0.0f && !wayOver(c, c.nextLane, *x, 2.6f - std::min(0.12f * c.peopleWait, 1.6f))) stop = true;
            } else if (x && (x->busy() || x->demanded()) &&
                !between(c, c.nextLane, *x, lt)) stop = true;
        }

        so = because(so, HaltTurn);
        // Counted over the reds too, or a short green ends before anybody has lost patience.
        if (lt == Light::Green && stop && c.speed < 0.5f && toEnd < 8.0f + early) c.peopleWait += dt;
        else if (c.speed > 2.0f) c.peopleWait = 0.0f;
        c.peopleGo = std::max(0.0f, c.peopleGo - dt);

        // Look before pulling out. A green light says the other axis has been
        // stopped; it does not say the junction is empty, and the car still
        // finishing its left turn across it is exactly what an accident is.
        if (!stop && !flow && toEnd < (cfg.thinks ? 6.4f : 3.0f) + early + c.speed * 1.0f && !junctionClear(i, n))
            stop = true;
        // Left, with others coming the other way: up into the middle if nobody waits there already,
        // and round when there is a gap, or when they have red.
        if (cfg.thinks && !stop && !flow && N.legs >= 3 && c.intentTurn == -1 && c.nextLane.valid() && toEnd < 6.0f + early + c.speed * 1.4f && oncoming(i, n)) {
            bool room = N.signalled && N.radius > 5.5f && (lt == Light::Green);
            for (int j = 0; j < (int)m_cars.size() && room; ++j)
                if (j != i && m_cars[(size_t)j].inJunction && m_cars[(size_t)j].node == n && m_cars[(size_t)j].lane.sameLane(c.lane)) room = false;
            const float hold = !room ? -1.0f : c.poised ? c.holdAt : poiseAt(c, n);
            if (hold > 0.0f) { c.poised = true; c.poisedFor = 0.0f; c.holdAt = hold; }
            else { c.poised = false; stop = true; }
        } else if (toEnd > 1.0f) {
            c.poised = false;
            if (cfg.thinks && c.intentTurn == -1 && c.nextLane.valid() && toEnd < 6.0f + early + c.speed * 1.4f) c.holdAt = N.signalled && N.radius > 5.5f ? poiseAt(c, n) : -1.0f;
        }

        so = because(so, HaltJunction);

        // Do not go into a junction you cannot get out of. Without this rule a
        // queue that has backed up through a crossing parks a car in the middle
        // of it, and the next green on the other axis drives straight into it.
        if (cfg.thinks && !flow && !c.inJunction && c.nextLane.valid() && toEnd < 34.0f) {
            if ((c.looked -= dt) <= 0.0f) {
                c.looked = 0.4f + 0.2f * c.aggression;
                c.exitFull = shutBeyond(c, c.nextLane);
                const int lanes = m_net->lanesOn(c.nextLane.link, c.nextLane.dir);
                for (int k = 1; c.exitFull && k < lanes; ++k) {
                    LaneRef other = c.nextLane; other.index = (c.nextLane.index + k) % lanes;
                    if (shutBeyond(c, other)) continue;
                    c.nextLane = other; corner(c, flow); c.exitFull = false;
                }
            }
            c.exitShut = c.exitFull ? c.exitShut + dt : 0.0f;
            // Half a minute at the line is as long as anybody believes that it will go away.
            if (c.exitFull && c.exitShut < 30.0f && toEnd < 4.0f + early + c.speed * 1.2f) stop = true;
        } else if (!c.inJunction) { c.exitShut = 0.0f; c.exitFull = false; }
        if (!stop && !flow && c.nextLane.valid() && toEnd < 4.0f + early + c.speed * 1.2f) {
            const Ahead exit = scanLane(i, c.nextLane, -(toEnd + c.conn.length), 90.0f);
            const float roomPast = exit.gap - toEnd - c.conn.length;
            if (exit.valid() && (cfg.thinks ? exit.speed < 5.0f && roomPast + 1.6f * exit.speed < 2.0f * c.halfLength + cfg.minGap
                                            : exit.speed < 1.5f && roomPast < 2.0f * c.halfLength + cfg.minGap))
                stop = true;
        }

        so = because(so, HaltExit);
        // In a street of one lane each way whoever turns in swings over the middle: the line is
        // further back there, behind the stripes.
        if (cfg.thinks && !fast && N.signalled && m_net->lanesOn(c.lane.link, c.lane.dir) < 2 && c.halfLength < 4.0f) lineBack = std::max(lineBack, 4.8f);
        c.sees.halt = halt; c.sees.toLine = toEnd - c.halfLength;
        // Committed: from here the next thing that happens is the junction, and
        // everybody else arriving at it has to take that into account.
        c.entering = !stop && c.nextLane.valid() && toEnd < 3.5f + c.speed;

        if (stop) {
            // Stop with the NOSE at the line, not the centre of the car. Half a
            // car length matters more than it sounds: a junction is only a few
            // metres wide, so a car that stops astride its own stop line is
            // parked in the path of the road it is waiting to cross.
            Ahead line;
            // IDM already leaves minGap at rest. Its virtual leader must be
            // that far beyond the intended stop, or each queue loses several
            // metres of storage even when the lead bumper is at the line.
            line.gap = std::max(toEnd - c.halfLength - lineBack + cfg.minGap, 0.0f);
            line.speed = 0.0f;
            acc = std::min(acc, idm(c, line, desired));
        } else if (cfg.thinks && c.poised) {
            Ahead line;                                      // up to where he will wait, from before the line on
            line.gap = std::max(toEnd + c.holdAt + cfg.minGap, 0.0f);
            line.speed = 0.0f;
            acc = std::min(acc, idm(c, line, desired));
        }
    } else if (c.nextLane.valid()) {
        // Already committed and somebody has stepped onto the crossing being
        // turned across. Now it IS worth stopping in the junction: the
        // alternative is driving over them.
        const Crossing* x = crossingOn(c.node, c.nextLane.link);
        if (cfg.thinks) {
            // The gap he saw has closed before he was across: he is still where he can wait.
            if (!c.poised && c.intentTurn == -1 && c.holdAt > 0.0f && c.s < c.holdAt - 0.12f * sq(c.speed) && oncoming(i, c.node)) c.poised = true;
            if (c.poised) {
                c.poisedFor += dt;
                // Only when nobody comes, and the one across from him is not under way already.
                if (c.s > c.holdAt + 1.2f || (!oncoming(i, c.node) && junctionClear(i, c.node))) c.poised = false;
                else {
                    Ahead line;
                    c.holds = true;
                    line.gap = std::max(c.holdAt - c.s + cfg.minGap, 0.0f);
                    line.speed = 0.0f;
                    acc = std::min(acc, idm(c, line, desired));
                }
            }
            // Between those who walk, at a walk; past them once his bonnet is over the stripes.
            if (x && x->busy() && toEnd > c.halfLength - 0.8f && !wayOver(c, c.nextLane, *x, 1.6f)) {
                Ahead line;
                c.holds = true;
                line.gap = std::max(toEnd - c.halfLength - 1.4f + cfg.minGap, 0.0f);
                line.speed = 0.0f;
                acc = std::min(acc, idm(c, line, desired));
            } else if (x && x->busy()) acc = std::min(acc, 1.2f * (3.6f - c.speed));
        } else if (x && x->busy()) {
            Ahead line;
            line.gap = std::max(toEnd - c.halfLength - 0.5f, 0.0f);
            line.speed = 0.0f;
            acc = std::min(acc, idm(c, line, desired));
        }
    }

    // Going round something: carefully, and nobody comes, for those were asked to wait.
    if (cfg.thinks && c.order.around != 0.0f) acc = std::min(acc, 1.4f * (4.6f - c.speed));
    // Everybody else stands because of everybody else. This one can move, so he does, at a crawl.
    if (cfg.thinks && c.order.pushOn && c.inJunction && acc < 0.6f && (!wall.valid() || wall.gap > 1.5f) && lead.gap > 2.0f) acc = 0.8f * (1.5f - c.speed);

    // A place of his own choosing to stop at, beside the kerb.
    if (cfg.thinks && c.order.stop >= 0.0f && !c.inJunction) {
        Ahead line;
        line.gap = std::max(c.order.stop - c.s + cfg.minGap, 0.0f);
        line.speed = 0.0f;
        acc = std::min(acc, idm(c, line, desired));
        // The last metre at a crawl, for a following model never quite arrives.
        if (c.order.stop - c.s > 0.3f && c.order.stop - c.s < 2.0f && c.speed < 0.5f && !lead.valid()) acc = std::max(acc, 0.5f);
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

    float pedal = clampf(acc, -brakeMost(c), cfg.accelMax);
    if (commercialCab(c.kind))
        pedal=std::min(pedal,c.kind==CarKind::CityBus?1.34f:1.84f);
    if (pedal > 0.0f) pedal *= clampf(c.will.foot, 0.3f, 1.3f);
    if (c.will.shut) pedal = c.speed > 0.3f ? std::min(pedal, -cfg.brakeComf * 0.7f) : -0.5f;
    if (c.speed < 0.25f && pedal > 0.0f) {
        c.startWait += dt;
        if (c.startWait < c.reaction + std::max(c.will.late, 0.0f)) pedal = 0.0f;
    } else if (c.speed > 0.6f) {
        c.startWait = 0.0f;
    }
    c.accel = (pedal < c.accel) ? pedal : damp(c.accel, pedal, cfg.accelLag, dt);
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
            if (std::fabs(rel.y) > kOtherLevel) continue;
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
    } else if (c.intentTurn != 0 && c.intentTurn > -2 && toEnd < 48.0f) {
        c.blinker = (float)c.intentTurn;
    } else {
        c.blinker = 0.0f;
    }
    if (cfg.thinks && c.order.blink && c.state == DriveState::Cruise) c.blinker = c.order.blink == 2 ? 2.0f : 1.0f;
    if (cfg.thinks && c.order.stop >= 0.0f && c.state == DriveState::Cruise) return;                 // stays in his lane now

    // ---- 6. should I be in a different lane -------------------------------
    if (c.state != DriveState::Cruise || c.inJunction) return;

    const int lanes = m_net->lanesOn(c.lane.link, c.lane.dir);
    const int prefer = (c.intentTurn < -1) ? c.lane.index
                                           : m_net->laneForTurn(c.lane, c.intentTurn);
    const bool destChange = (prefer != c.lane.index) &&
                            toEnd < (flow ? cfg.fastPlan : 110.0f) && toEnd > (flow ? 40.0f : 16.0f);
    // A destination change is allowed through the cooldown: being in the wrong
    // lane at the line is worse than changing twice in four seconds.
    if (c.cooldown > 0.0f && !destChange) return;
    // Never over a junction, and never so late that the change would still be
    // going on at the stop line: a car straddling two lanes at a junction is in
    // both of them and in the way of both.
    if (lanes < 2 || c.s < 4.0f) return;
    if (!destChange && toEnd < (fast ? 70.0f : 24.0f)) return;

    const bool heldUp = lead.valid() && lead.speed < desired * 0.82f &&
                        lead.gap < 10.0f + c.speed * 1.8f;
    c.patience = heldUp ? c.patience + dt : 0.0f;

    int want = 0;
    if (c.will.shut) return;
    if (c.will.side && !destChange && lanes > 1 && toEnd > (fast ? 120.0f : 34.0f)) {
        want = c.will.side;
        if (c.lane.index + want < 0 || c.lane.index + want >= lanes) want = 0;
    } else if (destChange) {
        want = (prefer < c.lane.index) ? -1 : 1;
    } else if ((lead.valid() && lead.stuck && lead.gap < 18.0f) ||
               (wall.valid() && wall.stuck && wall.gap < 16.0f) ||
               (personInWay && c.blockWait > 2.4f)) {
        // A wreck, a parked car, or a body that has not moved after the horn:
        // they are not going to pull away.
        want = -1;
    } else if (c.will.stay) {
        want = 0;                       // it stays where it is, whoever is ahead
    } else if (c.patience > 1.4f - 1.0f * c.aggression) {
        want = -1;                      // pull out towards the centre and pass
    } else if ((c.order.on || c.order.over) && cfg.thinks && !fast) {
        // Early into the lane for what comes after the next junction, or into the shorter queue.
        if (c.order.lane >= 0 && c.order.lane < lanes && c.order.lane != c.lane.index && c.intentTurn >= -2) want = c.order.lane < c.lane.index ? -1 : 1;
    } else if (!heldUp && (c.lane.index > 0 || fast) &&
               (!lead.valid() || lead.gap > (fast ? 70.0f : 28.0f))) {
        want = 1;                       // the road is clear: get back in
    }
    if (want == 0) return;
    // A lane that leaves the road here is for those who are leaving.
    auto leaves = [&](const LaneRef& l) {
        return flow && !destChange && l.valid() && m_net->laneForTurn(l, 0) != l.index;
    };
    if (want == 1 && leaves(m_net->neighbour(c.lane, 1))) return;

    LaneRef target = m_net->neighbour(c.lane, want);
    // Already in the overtaking lane with somebody slow in front of it - the
    // only way past is on the outside, which is what a real driver ends up doing.
    if (!target.valid() && want == -1) target = m_net->neighbour(c.lane, 1);
    if (leaves(target)) return;
    if (!target.valid()) return;
    // Not from a stand with nowhere to go forward: that is a car across two lanes.
    if (cfg.thinks && !fast && c.speed < 2.5f && (toEnd < 26.0f || (lead.valid() && lead.gap < 3.5f))) { c.sees.wantsOver = true; c.sees.overTo = target.index; return; }
    if (!laneChangeSafe(i, target)) { c.sees.wantsOver = true; c.sees.overTo = target.index; return; }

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
    if (c.wading > 0.0f) c.speed = std::max(0.0f, c.speed - std::min(c.wading * dt, 0.25f * c.speed));
    const float ds = c.speed * dt;
    c.s += ds;
    c.wheelSpin += ds / std::max(c.wheelRadius, 0.05f);

    // A lane change is a lateral offset that grows and then becomes the new lane.
    auto settle = [&]() {
        c.lane.index = c.targetIndex;
        c.lateral = 0.0f;
        c.lateralRate = 0.0f;
        c.state = DriveState::Cruise;
        c.cooldown = cfg.changeWait;
        c.blinker = 0.0f;
        c.nextLane = LaneRef();          // the turn was picked for the old lane
        c.turnCap = 99.0f;
    };
    if (c.state == DriveState::Changing) {
        // The body goes over as far as its wheels carry it: at a walk that takes fifteen metres,
        // and standing still it does not go over at all.
        c.changeT += cfg.thinks ? std::min(dt / std::max(changeTime(c), 0.1f), ds * 0.4f / (1.5f * std::max(std::fabs(c.changeTo - c.changeFrom), 0.5f)))
                                : dt / std::max(changeTime(c), 0.1f);
        if (c.changeT >= 1.0f) {
            settle();
        } else {
            const float was = c.lateral;
            c.lateral = lerpf(c.changeFrom, c.changeTo, smoothstep01(c.changeT));
            c.lateralRate = (c.lateral - was) / std::max(dt, 1e-4f);
        }
    }

    // Off the middle of the lane and back to it, never sideways on the spot, and straight again
    // by the time the junction's curve begins.
    if (c.will.lean != 0.0f) c.leans = true;
    if (c.order.around != 0.0f && cfg.thinks && c.state == DriveState::Cruise && !c.inJunction) {
        // Right out of the lane, past what stands in it, and back: as steeply as the wheels allow.
        const float was = c.lateral, rate = std::min((c.speed < 2.5f ? 0.8f : 0.42f) * c.speed, 2.0f) * clampf(std::fabs(c.order.around - was) / 0.5f, 0.15f, 1.0f);
        c.lateral = moveTowards(was, c.order.around, rate * dt);
        c.lateralRate = (c.lateral - was) / std::max(dt, 1e-4f);
        c.leans = c.wide = true;
    } else if (c.wide && c.state == DriveState::Cruise && !c.inJunction) {
        const float was = c.lateral, rate = std::min(0.42f * c.speed, 2.0f) * clampf(std::fabs(was) / 0.5f, 0.15f, 1.0f);
        c.lateral = moveTowards(was, 0.0f, rate * dt);
        c.lateralRate = (c.lateral - was) / std::max(dt, 1e-4f);
        if (c.lateral == 0.0f) { c.lateralRate = 0.0f; c.wide = false; }
    } else if (c.leans && c.state == DriveState::Cruise && !c.inJunction) {
        const float most = clampf((m_net->laneLength(c.lane) - c.s - 2.0f) * 0.09f, 0.0f, 2.0f);
        // Lanes are two and a half metres apart in a side street: the bonnet must not swing over.
        const float rate = cfg.thinks ? std::min(0.14f * c.speed, 1.2f) : std::min(0.45f * c.speed, 2.2f), was = c.lateral;
        float lean = c.will.lean;
        // Whatever draws him over the middle, not into somebody's headlights.
        if (cfg.thinks && lean < -0.2f && c.lane.index == 0 && meets(c)) lean = -0.2f;
        c.lateral = clampf(was + clampf(lean - was, -rate * dt, rate * dt), -most, most);
        c.lateralRate = (c.lateral - was) / std::max(dt, 1e-4f);
        if (c.will.lean == 0.0f && std::fabs(c.lateral) < 0.01f) { c.lateral = c.lateralRate = 0.0f; c.leans = false; }
    }
    if (c.skew != 0.0f) c.skew = moveTowards(c.skew, 0.0f, 0.16f * ds);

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
            c.s -= len;
            c.lateral = 0.0f;
            c.lateralRate = 0.0f;
        }
    } else if (c.s >= c.conn.length) {
        c.s -= c.conn.length;
        if (m_net->fast(c.lane) || m_net->fast(c.nextLane))
            c.desiredSpeed = m_net->laneSpeed(c.nextLane) * c.temper;
        c.lane = c.nextLane;
        c.nextLane = LaneRef();
        c.inJunction = false;
        if (c.claimed && c.node >= 0 && c.node < (int)m_nodeClaim.size() &&
            m_nodeClaim[c.node] == i)
            m_nodeClaim[c.node] = -1;
        c.claimed = false;
        c.entering = false;
        c.poised = c.wide = false;
        c.order.on = false;
        c.node = -1;
        c.turnCap = 99.0f;
        c.intentTurn = -2;
        c.claimHold = 0.0f;
        c.s = std::min(c.s, m_net->laneLength(c.lane) - 0.01f);
    }
}

void Traffic::placeOnPath(int i) {
    TrafficCar& c = m_cars[i];
    Vec3 p, t;
    if (c.inJunction) {
        p = c.conn.at(c.s);
        t = c.conn.tangent(c.s);
    } else {
        p = m_net->lanePoint(c.lane, c.s) + m_net->laneRightAt(c.lane, c.s) * c.lateral;
        t = m_net->laneDirAt(c.lane, c.s);
    }
    c.pos = Vec3(p.x, p.y + c.cgHeight, p.z);
    c.pitch = c.inJunction ? std::atan2(c.conn.p2.y - c.conn.p0.y, std::max(c.conn.length, 1.0f))
                           : std::atan(m_net->laneGrade(c.lane, c.s));

    const float pathYaw = std::atan2(t.x, t.z);
    // Moving over is a real steering input, so it shows in the body angle and in
    // the front wheels rather than the car sliding sideways.
    const float drift = std::atan2(c.lateralRate, std::max(c.speed, 2.0f));
    c.yaw = pathYaw + drift + c.skew;

    // What the front wheels are doing: the curve of the path, plus the drift.
    float curvature = 0.0f;
    if (c.inJunction && c.conn.length > 0.5f) {
        const Vec3 t2 = c.conn.tangent(std::min(c.s + 1.0f, c.conn.length));
        curvature = wrapPi(std::atan2(t2.x, t2.z) - pathYaw);
    } else if (!c.inJunction && m_net->fast(c.lane)) {
        const Vec3 t2 = m_net->laneDirAt(c.lane, c.s + 1.0f);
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

// A bent wing is no wreck. Standing nearly straight and nearly in its lane it can drive on,
// from where it stands: nothing jumps, the lean and the angle go as it rolls.
bool Traffic::mend(int i) {
    TrafficCar& c = m_cars[(size_t)i];
    if (!c.wrecked() || c.inJunction || c.damage > 0.55f || lengthXZ(c.vel) > 0.05f || !c.lane.valid() || m_net->fast(c.lane)) return false;
    const float len = m_net->laneLength(c.lane);
    const Vec3 a = m_net->lanePoint(c.lane, 0.0f), d = m_net->laneDirAt(c.lane, 0.0f), r = m_net->laneRightAt(c.lane, 0.0f), e = c.pos - a;
    const float s = dot(e, d), side = dot(e, r), turn = wrapPi(c.yaw - std::atan2(d.x, d.z));
    if (s < 3.0f || s > len - 14.0f || std::fabs(side) > 1.2f || std::fabs(turn) > 0.45f) return false;
    // Nobody has come to stand where it would be counted from now on.
    for (int j = 0; j < (int)m_cars.size(); ++j)
        if (j != i && m_cars[(size_t)j].lane.sameLane(c.lane) && std::fabs(queuePos(m_cars[(size_t)j]) - s) < c.halfLength + m_cars[(size_t)j].halfLength + 0.3f) return false;
    c.state = DriveState::Cruise;
    c.s = s; c.lateral = side; c.lateralRate = 0.0f; c.skew = turn; c.leans = true;
    c.speed = 0.0f; c.accel = 0.0f; c.vel = Vec3(); c.yawRate = 0.0f; c.wreckAge = 0.0f;
    c.nextLane = LaneRef(); c.turnCap = 99.0f; c.intentTurn = -2; c.claimed = c.entering = false; c.node = -1; c.startWait = 0.0f;
    c.blinker = 0.0f;
    return true;
}

void Traffic::driveWreck(int i, float dt) {
    if (m_cars[(size_t)i].will.mends && mend(i)) return;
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
    const float mu = clampf(combinedTraction(m_grip, feel) * 0.78f * (1.0f - c.afloat), 0.06f, 1.10f);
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
    if (m_net && c.lane.valid() && m_net->fast(c.lane)) {
        // On a deck: the road's own height, and its parapets hold the wreck in.
        const RoadLink& L = m_net->link(c.lane.link);
        const RoadShape& S = m_net->shape(L.shape);
        float s, side;
        m_net->project(c.lane.link, c.pos, s, side);
        const float room = std::max(L.halfWidth() - c.halfWidth, 0.5f);
        Vec3 on = S.at(s, side);
        if (std::fabs(side) > room && s > 0.5f && s < S.length - 0.5f) {
            const Vec3 r = cross(Vec3(0, 1, 0), S.tangent(s)) * (side > 0.0f ? 1.0f : -1.0f);
            on = S.at(s, side > 0.0f ? room : -room);
            c.pos.x = on.x; c.pos.z = on.z;
            const float outv = dot(c.vel, r);
            if (outv > 0.0f) c.vel -= r * (outv * 1.25f);
        }
        c.pos.y = on.y + c.cgHeight;
    } else {
        c.pos.y = groundAt(c.pos.x, c.pos.z) - feel.sink + c.cgHeight;
    }
    c.yaw = wrapPi(c.yaw + c.yawRate * dt);
    // On a hill it lies along the slope the way it has turned.
    if (Land::streetAt(c.pos.x, c.pos.z) != 0.0f) c.pitch = std::atan(Land::gradeAt(c.pos.x, c.pos.z, c.forward()));
    c.yawRate = damp(c.yawRate, 0.0f, 2.6f, dt);
    c.speed = lengthXZ(c.vel);
    c.accel = 0.0f;
    c.wheelSpin += c.speed * dt / std::max(c.wheelRadius, 0.05f);
    c.blinker = c.stray ? 0.0f : 2.0f;       // hazards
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
            if (std::fabs(b.pos.y - a.pos.y) > kOtherLevel) continue;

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
            if (std::fabs(rel.y) > kOtherLevel) continue;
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
    const bool shoved = c.wrecked() && o.vehicle && closing > 0.0f;
    if (c.wrecked()) {
        mine = 0.5f;
        c.pos += nrm * (depth * mine);
        // Leaned on, it goes along: the two share what speed there is, and it turns about where it is held.
        if (shoved) {
            const Vec3 dv = nrm * (closing * o.mass / std::max(c.mass + o.mass, 1.0f)), r = point - c.pos;
            c.vel += dv;
            const float inertia = std::max(c.mass * (sq(2.0f * c.halfWidth) + sq(2.0f * c.halfLength)) / 12.0f, 1.0f);
            c.yawRate = clampf(c.yawRate + c.mass * (r.z * dv.x - r.x * dv.z) / inertia, -5.0f, 5.0f);
        }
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
    im.shared = shoved;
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
        m_cars[i].blinker = !m_cars[i].wrecked() ? m_cars[i].blinker : m_cars[i].stray ? 0.0f : 2.0f;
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
