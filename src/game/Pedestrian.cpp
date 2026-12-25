// =============================================================================
//  Pedestrian.cpp - deciding where to put the next foot in a town.
//
//  Read it in the order it runs: what is about to hit me, where am I allowed to
//  be, and only then where was I going. That order is not tidiness - it is the
//  behaviour. A person who checks their route before they check the bus coming
//  at them is a person who gets run over, and a crowd of them reads as a crowd
//  of sleepwalkers.
// =============================================================================
#include "Pedestrian.h"
#include "../world/Roads.h"   // the lights: needed by the decisions, not by the type
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// A car arriving this soon is not traffic to be judged, it is an emergency.
constexpr float kPanicTime = 1.7f;
// ... and the body keeps running for a moment after it has gone by.
constexpr float kDodgeTail = 0.5f;
// How long a crossing stays marked as used by one person. Long enough that the
// drivers see it every frame, short enough that it clears the moment they are
// off it.
constexpr float kMarkLife = 0.45f;

inline float rnd01(uint32_t& s) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return (float)(s >> 8) * (1.0f / 16777216.0f);
}
inline float rndRange(uint32_t& s, float a, float b) { return a + (b - a) * rnd01(s); }

// Right of a heading, in the same handedness the roads use.
inline Vec3 rightOf(const Vec3& d) { return Vec3(d.z, 0.0f, -d.x); }

inline float yawOf(const Vec3& d) { return std::atan2(d.x, d.z); }

// Where this car will be in `t` seconds. Pred1/pred2 are the path, not the
// nose: a car halfway through a left turn is pointed at a kerb and headed for
// the crossing, and a person who reads the nose steps out in front of it.
Vec3 pathAt(const VehicleSense& c, float t) {
    const Vec3 v(c.vel.x, 0.0f, c.vel.z);
    const bool have1 = (c.pred1.x != 0.0f || c.pred1.y != 0.0f || c.pred1.z != 0.0f);
    const bool have2 = (c.pred2.x != 0.0f || c.pred2.y != 0.0f || c.pred2.z != 0.0f);
    const Vec3 p1 = have1 ? c.pred1 : c.pos + v;
    const Vec3 p2 = have2 ? c.pred2 : c.pos + v * 2.0f;
    if (t <= 1.0f) return c.pos + (p1 - c.pos) * t;
    if (t <= 2.0f) return p1 + (p2 - p1) * (t - 1.0f);
    return p2 + (p2 - p1) * (t - 2.0f);
}

// When does this car arrive at that point, if it ever does?
//
// The path is tried first, over a few seconds: that is what catches a car
// coming round a corner whose nose is aimed at the kerb. Anything further
// away falls back to a straight line of its current velocity, which over a
// long approach is the same answer.
//
// A car that is not moving is a special case worth getting right. It is NOT a
// reason to stand on the kerb - people walk in front of stopped cars all day,
// and a car that has stopped to let somebody cross would otherwise be the exact
// thing that stops them crossing. It only counts when it is genuinely parked on
// top of the spot in question, and then only against the body, with no margin:
// the bumper of a car waiting at the line is half a metre from the crossing and
// that is not a threat, it is a Tuesday.
float timeToReach(const VehicleSense& c, const Vec3& p, float clearance,
                  bool stoppedCounts) {
    const Vec3 v(c.vel.x, 0.0f, c.vel.z);
    const Vec3 rel = p - c.pos;
    const float sp = lengthXZ(v);

    if (sp < 0.6f) {
        if (!stoppedCounts) return 1e9f;
        // The body, plus enough not to walk down its flank. Not the clearance
        // the moving case uses: that one is a safety margin against something
        // that is going to be somewhere else, and this one is a doorway.
        //
        // Along its length it has to be really ON the spot, though. A car that
        // stopped at the line with its nose a hand's width over the stripes is
        // stepped round - the crossing walk already goes round a nose, and the
        // car is a solid now, so nobody walks through it. Counting that nose
        // as a wall held a whole kerb of people through green after green, and
        // with them the turning car that was waiting for them to go.
        const Vec3 f = normalizeSafe(Vec3(c.fwd.x, 0.0f, c.fwd.z), Vec3(0, 0, 1));
        return (std::fabs(dot(rel, f)) < c.halfLength - 0.60f &&
                std::fabs(dot(rel, rightOf(f))) < c.halfWidth + 0.25f) ? 0.0f : 1e9f;
    }

    // A declared turn off this line, with enough road left to make it, is not
    // a reason to wait. The path already catches a car that HAS started the
    // turn; this is the one that has decided to and has not begun yet.
    if (std::fabs(c.blinker) > 0.5f && std::fabs(c.blinker) < 1.5f) {
        const Vec3 f = normalizeSafe(Vec3(c.fwd.x, 0.0f, c.fwd.z), Vec3(0, 0, 1));
        const float along = dot(rel, f);
        const float side = dot(rel, rightOf(f));
        if (along > 10.0f && std::fabs(side) > 1.5f && c.blinker * side < 0.0f)
            return 1e9f;
    }

    const float reach = clearance + c.halfWidth;
    const float reach2 = reach * reach;
    float best = 1e9f;
    const int kN = 12;
    Vec3 prev = pathAt(c, 0.0f);
    for (int i = 1; i <= kN; ++i) {
        const float t1 = 3.2f * (float)i / (float)kN;
        const Vec3 nxt = pathAt(c, t1);
        const Vec3 ab = nxt - prev;
        const float ab2 = ab.x * ab.x + ab.z * ab.z;
        float u = 0.0f;
        if (ab2 > 1e-8f)
            u = saturate(((p.x - prev.x) * ab.x + (p.z - prev.z) * ab.z) / ab2);
        const Vec3 hit = prev + ab * u;
        const float dx = p.x - hit.x, dz = p.z - hit.z;
        if (dx * dx + dz * dz <= reach2) {
            const float t0 = 3.2f * (float)(i - 1) / (float)kN;
            const float t = t0 + (t1 - t0) * u;
            if (t > 1e-3f || dot(v, rel) >= 0.0f)
                best = std::min(best, std::max(t, 0.0f));
        }
        prev = nxt;
    }
    if (best < 1e8f) return best;

    const Vec3 dir = v * (1.0f / sp);
    const float along = dot(rel, dir);
    if (along < -c.halfLength) return 1e9f;                      // already past
    if (std::fabs(dot(rel, rightOf(dir))) > clearance + c.halfWidth)
        return 1e9f;                                             // it will miss
    return std::max(along - c.halfLength - clearance, 0.0f) / sp;
}

// How wide of this car a body gets if it runs `dir` from here. The legs are not
// a teleport: whatever speed they already have is shed at what a sole can
// push, so a person running across the road at three metres a second cannot
// simply be somewhere else - and the car is where its path says, turning or
// not, so the answer for a car halfway round a corner is the right one.
float missBy(const VehicleSense& c, const Vec3& pos, const Vec3& vel,
             const Vec3& dir, float vmax) {
    const float h = 0.1f;
    const Vec3 fallback = normalizeSafe(Vec3(c.fwd.x, 0.0f, c.fwd.z), Vec3(0, 0, 1));
    Vec3 p(pos.x, 0.0f, pos.z);
    Vec3 v(vel.x, 0.0f, vel.z);
    float worst = 1e9f;
    for (int i = 1; i <= 18; ++i) {
        const float t = (float)i * h;
        v = v + clampLength(dir * vmax - v, 9.0f * h);
        p = p + v * h;
        const Vec3 cp = pathAt(c, t);
        const Vec3 f = normalizeSafe(pathAt(c, t + 0.1f) - cp, fallback);
        const Vec3 rel(p.x - cp.x, 0.0f, p.z - cp.z);
        const float dx = std::max(std::fabs(dot(rel, rightOf(f))) - c.halfWidth, 0.0f);
        const float dz = std::max(std::fabs(dot(rel, f)) - c.halfLength, 0.0f);
        worst = std::min(worst, std::sqrt(dx * dx + dz * dz));
    }
    return worst;
}

// The soonest anything arrives where this body is standing.
float threatTime(const PedWorld& w, const Vec3& p, float clearance,
                 bool stoppedCounts) {
    float best = 1e9f;
    if (!w.cars) return best;
    for (const VehicleSense& c : *w.cars)
        best = std::min(best, timeToReach(c, p, clearance, stoppedCounts));
    return best;
}

// Whoever is closest to arriving, for the head to turn towards and the body to
// jump away from. Only what is moving: a parked car is something to walk
// round, and the crowd's steering does that. Counted here it was a threat
// arriving in zero seconds, and brushing past one on the pavement sent people
// sprinting sideways away from a car that was not going anywhere.
const VehicleSense* nearestThreat(const PedWorld& w, const Vec3& p, float clearance,
                                  float& ttcOut) {
    const VehicleSense* best = nullptr;
    ttcOut = 1e9f;
    if (!w.cars) return nullptr;
    for (const VehicleSense& c : *w.cars) {
        const float t = timeToReach(c, p, clearance, false);
        if (t < ttcOut) { ttcOut = t; best = &c; }
    }
    return best;
}

// Is there a gap? The crossing is walked in the head first: at every sample
// along it, when will I be standing there, and when will the nearest car be?
// The smallest difference is the gap this person is being offered, and the
// whole of "a wide road needs a longer gap than a narrow one" falls out of it
// without anybody writing that down.
bool gapAccepted(const PedWorld& w, const Vec3& from, const Vec3& to,
                 float clearance, float speed, float margin, float& slack,
                 bool stoppedCounts = true) {
    slack = 1e9f;
    // Close enough together that nothing fits between two of them: a car parked
    // across a crossing only covers its own WIDTH of it, and a walker who
    // samples every three metres steps straight into one.
    const int kSamples = 12;
    const float span = lengthXZ(to - from);
    const float v = std::max(speed, 0.6f);
    for (int i = 1; i <= kSamples; ++i) {
        const float t = (float)i / (float)kSamples;
        const Vec3 p = from + (to - from) * t;
        const float mine = span * t / v;                  // when I am there
        // Stopped cars count here, but only where they genuinely sit on top of
        // the spot: a car waiting at the line is not a reason to stay on the
        // kerb - it is a reason to walk in front of it - while a car that has
        // come to rest across the crossing is a wall, and walking into the side
        // of it is exactly what somebody who ignored it would do.
        slack = std::min(slack, threatTime(w, p, clearance, stoppedCounts) - mine);
    }
    return slack > margin;
}

// Does a car stand before this crossing that would drive if it were empty? One
// stopped for whoever crosses against its light is no gap for the next in line:
// taken for one, the crossing never empties and the avenue stands on its green.
bool carWaits(const PedWorld& w, const Crossing& x) {
    if (!w.cars) return false;
    for (const VehicleSense& c : *w.cars) {
        const Vec3 e(x.mid.x - c.pos.x, 0.0f, x.mid.z - c.pos.z);
        const Vec3 f(c.fwd.x, 0.0f, c.fwd.z);
        const float along = dot(e, f);
        if (along > 0.0f && along < 16.0f && std::fabs(dot(f, x.axis)) < 0.5f && lengthXZ(c.vel) < 1.5f &&
            std::fabs(dot(e, rightOf(f))) < x.halfRoad + 1.0f) return true;
    }
    return false;
}

// Somebody is in the road here. The drivers do not read people, they read
// crossings, so a body off its route still has to say where it is - whoever is
// coming should be braking for the nearest one to it.
void markRoad(WalkNet& walk, const Vec3& pos) {
    int best = -1;
    float bestD = 9.0f;
    for (int i = 0; i < walk.crossingCount(); ++i) {
        const float d = lengthXZ(walk.crossing(i).mid - pos);
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best < 0) return;
    Crossing& x = walk.crossing(best);
    x.occupied = std::max(x.occupied, kMarkLife);
}

} // namespace

// ============================ making a person ================================
void pedestrianRoll(Ped& p, uint32_t& rng) {
    p.traits.haste   = rnd01(rng);
    p.traits.caution = rnd01(rng);
    // Most people wait for the green; about one in six treats it as advice.
    p.traits.lawful  = (rnd01(rng) < 0.17f) ? rndRange(rng, 0.0f, 0.2f)
                                            : rndRange(rng, 0.6f, 1.0f);
    p.lane = rndRange(rng, 0.12f, 0.62f);
}

void pedestrianStart(Ped& p, const PedWorld& w, const Vec3& pos, uint32_t& rng) {
    (void)pos;
    p.phase = PedPhase::Walk;
    p.path.clear();
    p.at = 0;
    p.crossing = -1;
    p.waited = 0.0f;
    p.idle = 0.0f;
    p.alarm = 0.0f;
    p.dodgeHold = 0.0f;
    p.dodgeDir = Vec3();
    p.legTo = p.spotFor = Vec3(1e9f, 0.0f, 1e9f);
    p.stood = false;
    p.fright = 0.0f;
    p.haveLast = false;               // wherever they were is not a velocity
    p.dare = rndRange(rng, 2.0f, 8.0f);
    p.rethink = rndRange(rng, 5.0f, 30.0f);
    p.goal = w.home;
}

// ================================ one frame ==================================
namespace {

// A new goal somewhere in the part of town this person lives in, and the route
// to it. Falling back to the nearest pavement matters: somebody who has been
// knocked into a yard still has to be given a way back to the footway.
//
// Somebody on the move goes on the way they were going if there is anything
// there to go to: a crowd whose every new errand is a coin toss turns on its
// heel in the middle of the pavement half the time.
void repath(Ped& p, PedWorld& w, const Vec3& pos, const Vec3& moving, uint32_t& rng) {
    const bool walking = lengthXZ(moving) > 0.6f;
    for (int tries = walking ? 4 : 1; tries > 0; --tries) {
        Vec3 goal;
        if (!w.walk->randomSpot(w.home, 10.0f, w.range, rng, goal))
            goal = w.walk->nearestPavement(pos);
        p.goal = goal;
        p.at = 0;
        p.path.clear();
        w.walk->route(pos, goal, p.path);
        if (!walking) break;
        Vec3 first;
        for (const WalkStep& s : p.path) {
            first = s.pos - pos;
            if (lengthXZ(first) > 2.0f) break;
        }
        if (dot(first, moving) > -0.2f * lengthXZ(first) * lengthXZ(moving)) break;
    }
    p.legTo = Vec3(1e9f, 0.0f, 1e9f);
    p.rethink = rndRange(rng, 30.0f, 75.0f);
}

// The two kerbs of the crossing that ends at `beyond`, and where to stand for it.
// Everybody has a place of their own there and walks over on a line of their
// own, a little to the right: with one point for all of them a kerb is a heap
// and two streams meet nose to nose in the middle of the road. More room on the
// junction's side of the bars, because the other side has bumpers over it.
void kerbSpot(Ped& p, const PedWorld& w, int crossing, const Vec3& beyond) {
    const WalkNet& walk = *w.walk;
    const Crossing& x = walk.crossing(crossing);
    const Vec3 a = walk.node(x.a).pos, b = walk.node(x.b).pos;
    const Vec3 from = (lengthXZ(a - beyond) > lengthXZ(b - beyond)) ? a : b;
    const Vec3 over = normalizeSafe(beyond - from, x.axis);
    const Vec3 side = rightOf(over);
    float shift = p.lane * 0.5f;
    if (w.net && x.node >= 0 && dot(w.net->node(x.node).pos - x.mid, side) > 0.0f)
        shift = p.lane * 1.6f;
    Vec3 dummy;
    const Vec3 out = side * (shift + 0.30f);
    if (walk.roadwayDepth(from + out, dummy) > 0.0f || walk.roadwayDepth(beyond + out, dummy) > 0.0f)
        shift = 0.0f;
    p.fromKerb = from + side * shift;
    p.toKerb = beyond + side * shift;
    // Half a step back from the edge, not on it. The kerb line is where a
    // turning car's corner passes, and a person stood toeing it is the one
    // the tail of a tight right turn clips.
    p.spot = p.fromKerb - over * (0.40f + 0.55f * p.lane);
    p.spotFor = beyond;
}

// How far to the right of a leg this person walks. The route runs down a line
// 1.7 m from the asphalt with the bollards, hydrants and bins on one side of it
// and two metres of free pavement on the other. Those with the kerb on their
// right keep just clear of the furniture, those coming the other way walk along
// the buildings: two streams, and nobody down the gutter.
float laneOn(const Ped& p, const WalkNet& walk, const Vec3& a, const Vec3& b) {
    const Vec3 side = rightOf(normalizeSafe(b - a, Vec3()));
    const Vec3 mid = (a + b) * 0.5f;
    Vec3 dummy;
    const bool right = walk.roadwayDepth(mid + side * 2.3f, dummy) > 0.0f;
    const bool left = walk.roadwayDepth(mid - side * 2.3f, dummy) > 0.0f;
    if (right && !left) return -(0.02f + 0.9f * (0.62f - p.lane));
    if (left && !right) return 0.55f + 1.6f * (p.lane - 0.12f);
    return p.lane;
}

// Step `at` of the route as this person walks it: where their line down this leg
// meets their line down the next, and at a crossing the place where they stand.
Vec3 corner(Ped& p, const PedWorld& w, const Vec3& from, bool& stop) {
    const int i = p.at;
    const Vec3 at = p.path[(size_t)i].pos;
    const Vec3 in = normalizeSafe(at - from, Vec3());
    const Vec3 side = rightOf(in);
    stop = i + 1 >= (int)p.path.size();
    if (!stop) {
        const WalkStep& nxt = p.path[(size_t)i + 1];
        if (nxt.crossing >= 0 && nxt.crossing < w.walk->crossingCount()) {
            stop = true;
            if (lengthXZ(p.spotFor - nxt.pos) > 0.01f) kerbSpot(p, w, nxt.crossing, nxt.pos);
            return p.spot;
        }
        const Vec3 side2 = rightOf(normalizeSafe(nxt.pos - at, in));
        const float det = side.x * side2.z - side.z * side2.x;
        if (std::fabs(det) > 0.35f)
            return at + Vec3((p.off * side2.z - p.offNext * side.z) / det, 0.0f,
                             (p.offNext * side.x - p.off * side2.x) / det);
    }
    return at + side * p.off;
}

// A leg has begun: which way they keep on it, and on the next.
void beginLeg(Ped& p, const WalkNet& walk, const Vec3& from) {
    p.legFrom = from;
    p.legTo = p.path[(size_t)p.at].pos;
    p.off = laneOn(p, walk, p.legFrom, p.legTo);
    p.offNext = p.off;
    if (p.at + 1 < (int)p.path.size())
        p.offNext = laneOn(p, walk, p.legTo, p.path[(size_t)p.at + 1].pos);
}

// Move the spot on until it is `look` ahead of the body. True when it can go no
// further: the end of the route, or a kerb.
bool lead(Ped& p, const PedWorld& w, const Vec3& pos, float look) {
    if (lengthXZ(p.path[(size_t)p.at].pos - p.legTo) > 0.01f) {
        // A route nobody has walked yet. Its first line is the one they are on.
        beginLeg(p, *w.walk, w.walk->nearestPavement(pos));
        p.lead = pos;
    }
    {
        // Stepped off the line round somebody: back to it at a slant, not
        // straight across behind their back.
        const Vec3 line = normalizeSafe(p.legTo - p.legFrom, Vec3());
        const Vec3 rel = pos - p.legFrom;
        if (dot(rel, line) > 0.5f)
            look += std::min(2.2f * std::fabs(dot(rel, rightOf(line)) - p.off), 2.0f);
    }
    for (int n = 0; n < 80; ++n) {
        bool stop = false;
        const Vec3 to = corner(p, w, p.legFrom, stop);
        const Vec3 way = to - p.lead;
        const float left = lengthXZ(way);
        if (left > 0.02f) {
            if (lengthXZ(p.lead - pos) >= look) return false;
            p.lead = p.lead + way * (std::min(0.05f, left) / left);
            continue;
        }
        if (stop) return true;
        ++p.at;
        beginLeg(p, *w.walk, p.legTo);
    }
    return false;
}

// How fast this one likes to walk, over what their legs would do by themselves.
float strolling(const Ped& p) {
    return lerpf(0.82f + 0.34f * p.traits.haste, 1.32f, saturate(p.fright * 1.6f));
}

} // namespace

void pedestrianStep(Ped& p, PedWorld& w, const Vec3& pos, float radius,
                    float speed, float dt, uint32_t& rng, PedDrive& out) {
    out = PedDrive();
    if (!w.walk || !w.walk->valid()) return;
    WalkNet& walk = *w.walk;

    p.alarm = damp(p.alarm, 0.0f, 1.6f, dt);
    p.fright = std::max(0.0f, p.fright - dt / 14.0f);
    p.rethink -= dt;
    p.dare = std::max(0.0f, p.dare - dt);

    Vec3 moving;
    if (p.haveLast && dt > 1.0e-4f)
        moving = clampLength(Vec3(pos.x - p.lastPos.x, 0.0f, pos.z - p.lastPos.z) * (1.0f / dt),
                             8.0f);
    p.lastPos = pos;
    p.haveLast = true;

    Vec3 escape;
    const float depth = walk.roadwayDepth(pos, escape);
    const bool inRoad = depth > 0.0f;
    const float clearance = radius + 0.30f;

    // A honk is a driver saying this body is in the way. On the pavement it
    // is a reason not to step out; in the road it is a reason to get out.
    bool honked = false;
    if (w.cars) {
        for (const VehicleSense& c : *w.cars) {
            if (!c.horn) continue;
            if (lengthXZ(c.pos - pos) < 14.0f) { honked = true; break; }
        }
    }
    if (honked) p.alarm = 1.0f;

    // ---- 1. is anything about to be where I am ----------------------------
    float ttc = 1e9f;
    const VehicleSense* threat = nearestThreat(w, pos, clearance, ttc);
    if (threat && ttc < kPanicTime) {
        p.dodgeHold = kDodgeTail;
        p.alarm = 1.0f;
    } else {
        p.dodgeHold = std::max(0.0f, p.dodgeHold - dt);
    }

    if (p.dodgeHold > 0.0f && threat) {
        // Out of the way, not away: the shortest line out of what is coming is
        // across its path, and of the two ways across, the one that ends on a
        // kerb is the one a person takes.
        // Which way out is decided once, when the car is first seen coming,
        // and then run - a person does not change their mind about which kerb
        // to dive for every sixtieth of a second.
        if (p.phase != PedPhase::Dodge || lengthXZ(p.dodgeDir) < 0.5f) {
            // Across its path where it will BE when it gets here, not across
            // the way its nose points now: a car halfway through a left turn
            // is aimed down one street and arriving from another.
            const float when = std::min(ttc, 2.5f);
            const Vec3 there = pathAt(*threat, when);
            const Vec3 fallback = normalizeSafe(Vec3(threat->vel.x, 0.0f, threat->vel.z),
                                                normalizeSafe(threat->fwd, Vec3(0, 0, 1)));
            const Vec3 v = normalizeSafe(pathAt(*threat, when + 0.25f) - there, fallback);
            const Vec3 side = rightOf(v);
            const Vec3 kerb = normalizeSafe(walk.nearestPavement(pos) - pos, side);

            // Both ways across it, carrying on, and turning back - each run in
            // the head with the legs' own speed, and the one that ends furthest
            // from the bumper wins. A kerb at the end of it is worth a little.
            const float vmax = std::max(speed, 0.6f) * 2.6f;
            Vec3 cand[4] = { side, side * -1.0f, Vec3(), Vec3() };
            int nCand = 2;
            if (lengthXZ(moving) > 0.6f) {
                cand[nCand++] = normalizeSafe(moving, side);
                cand[nCand++] = normalizeSafe(moving, side) * -1.0f;
            }
            float best = -1e9f;
            for (int k = 0; k < nCand; ++k) {
                float score = missBy(*threat, pos, moving, cand[k], vmax);
                if (dot(cand[k], kerb) > 0.3f) score += 0.25f;
                if (score > best) { best = score; p.dodgeDir = cand[k]; }
            }
        }
        p.phase = PedPhase::Dodge;
        p.fright = 1.0f;

        out.desired = p.dodgeDir;
        out.gait = 2;
        // Eyes on it. A person jumping out of the way of a bus does not turn
        // their back on it first - and the crowd turns that into a body that
        // keeps facing the car while its feet go straight to the kerb.
        out.faceTraffic = true;
        out.faceYaw = yawOf(normalizeSafe(threat->pos - pos, p.dodgeDir));
        if (inRoad) markRoad(walk, pos);
        return;
    }
    p.dodgeDir = Vec3();
    if (p.phase == PedPhase::Dodge) {
        // Whatever they were in the middle of is over; they are wherever the
        // jump left them.
        p.phase = inRoad ? PedPhase::Retreat : PedPhase::Walk;
        p.crossing = -1;
        p.path.clear();
    }

    // ---- 2. am I allowed to be standing here ------------------------------
    if (inRoad && p.phase != PedPhase::Cross && p.phase != PedPhase::Retreat) {
        p.phase = PedPhase::Retreat;
        p.crossing = -1;
        p.path.clear();
    }

    switch (p.phase) {

    // ------------------------------------------------------------------ road
    case PedPhase::Retreat: {
        if (!inRoad) {
            p.phase = PedPhase::Walk;
            p.path.clear();
            break;
        }
        markRoad(walk, pos);
        const Vec3 kerb = walk.nearestPavement(pos);
        out.desired = normalizeSafe(kerb - pos, escape);
        out.gait = (depth > 2.0f || p.alarm > 0.3f) ? 1 : 0;
        return;
    }

    // ----------------------------------------------------------- at the kerb
    case PedPhase::Wait: {
        if (p.crossing < 0 || p.crossing >= walk.crossingCount()) {
            p.phase = PedPhase::Walk;
            break;
        }
        Crossing& x = walk.crossing(p.crossing);
        p.waited += dt;

        // Stand at the kerb, square to the crossing, and watch what is coming.
        // They look both ways first: a person who steps off the instant they
        // arrive is a person who has not looked, and a crowd of them reads as
        // a crowd of sleepwalkers.
        const float lookTime = 0.28f + 0.40f * p.traits.caution;
        const Vec3 back = normalizeSafe(p.fromKerb - p.toKerb, Vec3());
        // They come to a stand on their spot instead of walking through it, and
        // stay: a shuffle back for every nudge is a kerb that never stands still.
        const Vec3 toSpot = p.spot - pos;
        const float off = lengthXZ(toSpot);
        if (off < 0.18f) p.stood = true;
        else if (off > 0.75f) p.stood = false;
        out.gait = 0;
        if (threat && ttc < 2.6f && dot(pos - p.fromKerb, back) < 1.1f) {
            out.desired = back;                              // off the line
        } else if (!p.stood) {
            out.desired = normalizeSafe(toSpot, Vec3());
            out.pace = std::min(strolling(p), 0.25f + 1.1f * off);
        }
        // The body squares up to the far kerb and stays there; the head does
        // the looking. The last step is taken square already.
        const Vec3 over = normalizeSafe(p.toKerb - p.fromKerb, x.axis);
        out.square = off < 0.55f || p.stood || lengthXZ(out.desired) < 0.05f;
        out.squareYaw = yawOf(over);
        out.faceTraffic = true;
        if (threat && ttc < 6.0f) {
            out.faceYaw = yawOf(normalizeSafe(threat->pos - pos, over));
        } else {
            out.faceYaw = out.squareYaw + std::sin(p.waited * 1.7f) * 1.25f;
        }

        // How much margin this person wants, and how much of it standing here
        // has already eaten. Nobody waits for ever: by the twentieth second the
        // most careful person in the crowd is taking the gap the boldest one
        // took at the second.
        // Nobody strolls over four lanes: a road is walked over briskly. A trot
        // is for when the walk does not fit - the light is about to change, the
        // gap is short - and for whoever is willing to. The important part is
        // that the gap and the light are judged at the speed they then go at: a
        // plan made at another one leaves somebody stranded on the centre line.
        const float span = lengthXZ(p.toKerb - p.spot);
        const float walkPace = std::max(strolling(p), 1.08f) + 0.10f * p.traits.haste;
        const float impatience = saturate(p.waited / 16.0f);
        float margin = lerpf(1.1f + 2.2f * p.traits.caution, 0.6f, impatience);
        if (p.alarm > 0.65f) margin *= 1.45f;     // a honk, or a near miss

        const bool looked = p.waited >= lookTime;
        bool turn = true;              // is it this person's turn to be here at all
        bool byLight = true;           // ... and does the light leave them the time
        float left = 1e9f;
        if (x.signalled && w.net) {
            const Light lt = w.net->light(x.node, x.link);
            const bool held = (lt == Light::Red);
            turn = held;
            left = w.net->lightRemaining(x.node, x.link);
            // A red for the traffic is worth a smaller margin, not a free pass:
            // it says the road has been stopped, not that the junction is empty,
            // and the car turning across the crossing has a green of its own.
            if (held) margin *= 0.5f;
            const bool lawfulNow = p.traits.lawful > 0.25f && impatience < 0.8f;
            byLight = held || !lawfulNow;
            if (!lawfulNow) left = 1e9f;
        }

        // Someone already on this crossing is the whole of a herd: the cars
        // are stopping for them, and standing on the kerb while your friend
        // is in the road is not caution, it is abandonment. The gap is still
        // checked - a car that has not seen the first one is still a car. Whoever
        // does what the light says does not follow a crowd against it.
        const bool herd = x.busy() && looked;
        const bool follows = herd && p.traits.lawful < 0.7f;
        if (herd) margin *= 0.45f;

        // Tell the road, but only when it is worth telling. "Somebody wants to
        // cross" is a useful thing for a driver to know when it means somebody
        // is about to step out; it is a lie when it means somebody is standing
        // at a kerb waiting for a light that will not change for ten seconds,
        // and a driver who believes that lie is a driver sat at a green for the
        // whole cycle. So it is only set when this person has the right to go.
        if (turn) x.waiting = std::max(x.waiting, kMarkLife);

        // Seconds the drivers still have to stand; past them those who wait here go.
        const float redLeft = !x.signalled || !w.net ? 1e9f
                            : w.net->light(x.node, x.link) == Light::Red ? w.net->lightRemaining(x.node, x.link) : 0.0f;
        const bool carsNext = redLeft < 1e8f && carWaits(w, x);
        const bool trots = p.traits.haste > 0.45f || impatience > 0.35f || herd;
        bool mayGo = false;
        for (int k = 0; k < (trots ? 2 : 1) && looked && !mayGo; ++k) {
            const float mult = (k == 0) ? walkPace : 1.9f;
            const float pace = std::max(speed, 0.6f) * mult;
            if (!follows && (!byLight || left < span / pace * 0.85f)) continue;
            if (carsNext && redLeft < span / pace) continue;
            float slack = 0.0f;
            if (!gapAccepted(w, p.fromKerb, p.toKerb, clearance, pace, margin, slack)) continue;
            mayGo = true;
            p.brisk = (k == 1);
            p.overPace = mult;
        }

        if (mayGo) {
            p.phase = PedPhase::Cross;
            p.waited = 0.0f;
            x.occupied = std::max(x.occupied, kMarkLife);
        }
        return;
    }

    // -------------------------------------------------------------- crossing
    case PedPhase::Cross: {
        if (p.crossing >= walk.crossingCount()) {
            p.phase = PedPhase::Walk;
            break;
        }
        if (p.crossing >= 0) {
            Crossing& x = walk.crossing(p.crossing);
            x.occupied = std::max(x.occupied, kMarkLife);
        } else {
            // A mid-block cut has no painted crossing. The nearest one still
            // has to hear about it, or the drivers will not stop.
            markRoad(walk, pos);
        }

        // They misjudged. The near kerb is still closer than the far one and
        // something is coming that will be here before they finish. Turning
        // back is what a person does; freezing in the middle is what a bug
        // does.
        if (ttc < 2.3f && threat) {
            const float back = lengthXZ(pos - p.fromKerb);
            const float fwd  = lengthXZ(pos - p.toKerb);
            if (back + 0.8f < fwd) {
                p.phase = PedPhase::Retreat;
                p.crossing = -1;
                p.path.clear();
                markRoad(walk, pos);
                return;
            }
        }

        // Committed is not the same as blind. The gap judged at the kerb is
        // judged again on the way over, against whatever is MOVING: a car
        // that turned in, one that was nearer than it looked. The threat test
        // above only sees a car once it is heading for where the body already
        // is - which for somebody about to step into the next lane is a car
        // that is already there. So: where I stand is clear and the lane ahead
        // is not, and I stop on the line and let it by. That is not freezing,
        // it is what everybody does on a wide road - and it is bounded: after
        // a few seconds of it they give up and go back.
        {
            const float pace = std::max(speed, 0.6f) * p.overPace;
            float ahead = 0.0f;
            if (!gapAccepted(w, pos, p.toKerb, clearance, pace, 0.30f, ahead, false) &&
                threatTime(w, pos, clearance, false) > 2.0f) {
                p.waited += dt;
                if (p.waited > 5.0f) {
                    p.phase = PedPhase::Retreat;
                    p.crossing = -1;
                    p.path.clear();
                } else {
                    out.gait = 0;
                    if (threat) {
                        out.faceTraffic = true;
                        out.faceYaw = yawOf(normalizeSafe(threat->pos - pos, Vec3(0, 0, 1)));
                    }
                }
                markRoad(walk, pos);
                return;
            }
            p.waited = std::max(0.0f, p.waited - dt);
        }

        const Vec3 toFar = p.toKerb - pos;
        const float left = lengthXZ(toFar);
        const float span = std::max(lengthXZ(p.toKerb - p.fromKerb), 0.1f);
        const float done = 1.0f - left / span;

        if (left < 0.6f || (!inRoad && done > 0.55f)) {
            // Over. A painted crossing continues the route; a mid-block cut
            // dumped them on the far pavement and the old route is on the
            // wrong side of the road.
            const bool cut = (p.crossing < 0);
            p.phase = PedPhase::Walk;
            p.crossing = -1;
            if (cut) {
                p.path.clear();
                p.rethink = 0.0f;
            } else {
                p.at = std::min(p.at + 1, (int)p.path.size());
                if (p.at < (int)p.path.size()) {
                    // On from the line they came over on, without a step aside.
                    beginLeg(p, walk, p.path[(size_t)p.at - 1].pos);
                    p.lead = pos;
                }
            }
            break;
        }

        out.desired = normalizeSafe(toFar, Vec3(0, 0, 1));

        // A car that has come to rest across the crossing is walked round, not
        // into. It happens: a junction backs up, somebody is left sitting on
        // the white lines, and the person already halfway over has to deal
        // with it. Round the nearer end, which is what the offset picks.
        if (w.cars) {
            const Vec3 dir = out.desired;
            const Vec3 side = rightOf(dir);
            for (const VehicleSense& c : *w.cars) {
                if (lengthXZ(Vec3(c.vel.x, 0.0f, c.vel.z)) > 0.8f) continue;
                const Vec3 rel = c.pos - pos;
                // The car projected onto where I am going and where I would
                // step aside to. A car across a crossing presents its LENGTH
                // sideways, and a circle round it is the wrong shape by two
                // metres in exactly the direction that matters.
                const Vec3 f = normalizeSafe(Vec3(c.fwd.x, 0.0f, c.fwd.z), dir);
                const Vec3 fs = rightOf(f);
                const float reachDir  = std::fabs(dot(f, dir)) * c.halfLength +
                                        std::fabs(dot(fs, dir)) * c.halfWidth;
                const float reachSide = std::fabs(dot(f, side)) * c.halfLength +
                                        std::fabs(dot(fs, side)) * c.halfWidth;
                const float ahead = dot(rel, dir);
                const float off = dot(rel, side);
                if (ahead < -0.5f || ahead > reachDir + 2.0f) continue;
                if (std::fabs(off) > reachSide + radius) continue;
                out.desired = normalizeSafe(dir * 0.4f + side * ((off > 0.0f) ? -1.0f : 1.0f),
                                            dir);
                break;
            }
        }

        // Nobody dawdles in a road. They trot if they are the trotting sort, if
        // the light is against them, or if something is coming that has not
        // earned a panic yet.
        bool lightDying = false;
        if (p.crossing >= 0 && w.net) {
            const Crossing& x = walk.crossing(p.crossing);
            if (x.signalled && w.net->light(x.node, x.link) != Light::Red)
                lightDying = true;
        }
        const bool hurried = p.brisk || p.alarm > 0.2f || ttc < 4.0f || lightDying;
        out.gait = hurried ? 1 : 0;
        out.pace = p.overPace;
        return;
    }

    default: break;
    }

    // ------------------------------------------------------------------ walk
    if (p.phase == PedPhase::Idle) {
        p.idle -= dt;
        out.gait = 0;
        // Standing about is not turning on the spot. With nothing coming the
        // crowd's own idle glance has the head; a car coming gets it.
        if (threat && ttc < 6.0f) {
            out.faceTraffic = true;
            out.faceYaw = yawOf(normalizeSafe(threat->pos - pos, Vec3(0, 0, 1)));
        }
        if (p.idle > 0.0f) return;
        p.phase = PedPhase::Walk;
        p.path.clear();
    }

    if (p.path.empty() || p.at >= (int)p.path.size() || p.rethink <= 0.0f)
        repath(p, w, pos, moving, rng);
    if (p.path.empty()) return;

    // Keep right. Two people meeting head on need an agreed side or they do the
    // pavement dance, and a stream of people on a footway looks like a stream
    // only when it has two lanes. It is a line beside the route and not a pull
    // to the right of wherever the body is: that one drifted to the kerb, was
    // switched off there, and switched on again a step later, all the way down
    // the block.
    bool end = false;
    if (p.path[(size_t)p.at].crossing < 0) {
        end = lead(p, w, pos, 1.35f + 0.25f * lengthXZ(moving));
        const float d = lengthXZ(p.lead - pos);
        const bool last = end && p.at + 1 >= (int)p.path.size();
        if (last && d < 0.55f) {
            // Arrived. People stop: at a window, at a corner, at nothing.
            p.path.clear();
            p.at = 0;
            p.rethink = 0.0f;
            if (rnd01(rng) < 0.45f) {
                p.phase = PedPhase::Idle;
                p.idle = rndRange(rng, 2.0f, 9.0f);
            } else {
                // Straight on to the next thing, without a missed step.
                out.desired = normalizeSafe(moving, Vec3());
                out.pace = strolling(p);
            }
            return;
        }
        if (end && !last && d < 1.3f) ++p.at;            // the kerb: the crossing is next
    }

    // A step that has a crossing attached is the far kerb of it, and it is not
    // walked to - it is waited for, from a step before the kerb on.
    const WalkStep& step = p.path[(size_t)p.at];
    if (step.crossing >= 0 && step.crossing < walk.crossingCount()) {
        kerbSpot(p, w, step.crossing, step.pos);
        p.crossing = step.crossing;
        p.phase = PedPhase::Wait;
        p.waited = 0.0f;
        p.stood = false;
        const Vec3 on = p.spot - pos;
        out.desired = normalizeSafe(on, Vec3());
        out.pace = std::min(strolling(p), 0.25f + 1.1f * lengthXZ(on));
        return;
    }

    const Vec3 dir = normalizeSafe(p.lead - pos, Vec3());
    out.desired = dir;
    // A person in a hurry walks fast. One in thirty is out for a run.
    out.pace = strolling(p);
    out.gait = (p.traits.haste > 0.97f) ? 1 : 0;

    // Look at what is coming when they are next to the kerb. That is the
    // difference between a crowd that knows there is a road and a crowd that
    // is walking through a field that happens to have cars in it.
    if (threat && ttc < 5.5f) {
        Vec3 dummy;
        bool byKerb = false;
        const Vec3 around[4] = {
            Vec3(1.3f, 0, 0), Vec3(-1.3f, 0, 0),
            Vec3(0, 0, 1.3f), Vec3(0, 0, -1.3f)
        };
        for (const Vec3& o : around)
            if (walk.roadwayDepth(pos + o, dummy) > 0.0f) { byKerb = true; break; }
        if (byKerb) {
            out.faceTraffic = true;
            out.faceYaw = yawOf(normalizeSafe(threat->pos - pos, dir));
        }
    }

    // A mid-block cut. The lawful ones never do this; the rest only do it
    // when the far pavement is right there, the next crossing is a walk, and
    // the gap is the kind of gap you would take without thinking. They still
    // write onto the nearest crossing, so the drivers stop for them the same
    // way they stop for a painted one.
    if (p.dare <= 0.0f && p.traits.lawful < 0.22f && !inRoad) {
        p.dare = rndRange(rng, 3.5f, 9.0f);
        float toCrossing = 1e9f;
        if (p.at < (int)p.path.size()) {
            for (int k = p.at; k < (int)p.path.size(); ++k)
                if (p.path[(size_t)k].crossing >= 0) {
                    toCrossing = lengthXZ(p.path[(size_t)k].pos - pos);
                    break;
                }
        }
        Vec3 cutFrom, cutTo;
        if (toCrossing > 18.0f && walk.acrossRoad(pos, cutFrom, cutTo) &&
            lengthXZ(cutTo - p.goal) + 4.0f < lengthXZ(pos - p.goal)) {
            const float pace = std::max(speed, 0.6f) * 1.9f;
            const float margin = 1.8f + 1.6f * p.traits.caution;
            float slack = 0.0f;
            if (gapAccepted(w, cutFrom, cutTo, clearance, pace, margin, slack)) {
                p.phase = PedPhase::Cross;
                p.crossing = -1;
                p.fromKerb = cutFrom;
                p.toKerb = cutTo;
                p.brisk = true;
                p.overPace = 1.9f;
                p.waited = 0.0f;
                markRoad(walk, pos);
            }
        }
    }
}

} // namespace pm
