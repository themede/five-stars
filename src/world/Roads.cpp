// =============================================================================
//  Roads.cpp - the graph, the lane geometry derived from it, and the lights.
//
//  Nothing in here is stored twice. A lane has no vertices and no spline: it is
//  a link, a direction and an index, and every position is computed from the two
//  node positions when somebody asks. That is what makes a hundred cars asking
//  "where am I" a hundred times a second affordable, and it is why a road can be
//  moved by moving its node.
// =============================================================================
#include "Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

const Vec3 kUp(0.0f, 1.0f, 0.0f);

// 2D cross product in the ground plane - the sign says which side of a heading
// something is on, the magnitude solves the two ray intersection the junction
// curves are built from.
inline float cross2(const Vec3& a, const Vec3& b) { return a.x * b.z - a.z * b.x; }

inline uint32_t nextRnd(uint32_t& s) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return s;
}
inline float rnd01(uint32_t& s) {
    return (float)(nextRnd(s) >> 8) * (1.0f / 16777216.0f);
}

} // namespace

// ================================ building ===================================
void RoadNet::clear() {
    m_nodes.clear();
    m_links.clear();
    m_heads.clear();
    m_laneCount = 0;
    m_clock = 0.0f;
}

int RoadNet::addNode(const Vec3& pos) {
    RoadNode n;
    n.pos = Vec3(pos.x, 0.0f, pos.z);     // the network is flat; the ground is
    m_nodes.push_back(n);
    return (int)m_nodes.size() - 1;
}

int RoadNet::addLink(int a, int b, int lanesAB, int lanesBA,
                     float laneWidth, float speed) {
    if (a < 0 || b < 0 || a >= (int)m_nodes.size() || b >= (int)m_nodes.size() || a == b)
        return -1;
    RoadLink L;
    L.a = a; L.b = b;
    L.lanes[0] = std::max(0, lanesAB);
    L.lanes[1] = std::max(0, lanesBA);
    if (L.laneCount() == 0) return -1;
    L.laneWidth = laneWidth;
    L.speed = speed;
    m_links.push_back(L);
    return (int)m_links.size() - 1;
}

float RoadNet::junctionRadius(int nodeId) const {
    const RoadNode& N = m_nodes[nodeId];
    float widest = 0.0f;
    for (int i = 0; i < N.legs; ++i)
        widest = std::max(widest, m_links[N.leg[i]].halfWidth());

    if (N.legs >= 3) return widest;

    // Two legs are a joint in one road, not a junction. If they run straight on
    // the lanes may meet with no gap at all; the more the road bends there, the
    // more room the corner needs.
    if (N.legs == 2) {
        Vec3 d0 = m_links[N.leg[0]].dir, d1 = m_links[N.leg[1]].dir;
        if (m_links[N.leg[0]].b == nodeId) d0 = d0 * -1.0f;   // point away from the node
        if (m_links[N.leg[1]].b == nodeId) d1 = d1 * -1.0f;
        float bend = saturate((dot(d0, d1) + 1.0f));          // 0 straight, 1 doubled back
        return lerpf(0.15f, widest, bend);
    }
    return 0.15f;                                             // a dead end
}

void RoadNet::finish(uint32_t seed) {
    uint32_t rng = seed ? seed : 1u;

    // 1. link geometry and lane numbering.
    m_laneCount = 0;
    for (RoadLink& L : m_links) {
        const Vec3 ab = m_nodes[L.b].pos - m_nodes[L.a].pos;
        L.length = lengthXZ(ab);
        L.dir    = normalizeSafe(Vec3(ab.x, 0.0f, ab.z), Vec3(0, 0, 1));
        L.right  = cross(kUp, L.dir);
        L.laneBase = m_laneCount;
        m_laneCount += L.laneCount();
    }

    // 2. who meets whom.
    for (RoadNode& N : m_nodes) N.legs = 0;
    for (int i = 0; i < (int)m_links.size(); ++i) {
        const RoadLink& L = m_links[i];
        RoadNode& A = m_nodes[L.a];
        RoadNode& B = m_nodes[L.b];
        if (A.legs < kMaxLegs) A.leg[A.legs++] = i;
        if (B.legs < kMaxLegs) B.leg[B.legs++] = i;
    }

    // 3. how much asphalt belongs to the junction rather than to the lanes.
    for (int i = 0; i < (int)m_nodes.size(); ++i) {
        RoadNode& N = m_nodes[i];
        N.radius = junctionRadius(i);
        // Lights go where the traffic warrants them: a crossing of multi lane
        // avenues. A T-junction of two single lane streets is left to give way,
        // which is a different piece of code and the reason it exists.
        bool busy = false;
        for (int k = 0; k < N.legs; ++k) {
            const RoadLink& L = m_links[N.leg[k]];
            if (std::max(L.lanes[0], L.lanes[1]) >= 2) busy = true;
        }
        N.signalled = (N.legs >= 3) && busy;
        N.phase = rnd01(rng) * signals.cycle();
    }
    for (RoadLink& L : m_links) {
        L.trim[0] = m_nodes[L.a].radius;
        L.trim[1] = m_nodes[L.b].radius;
        // A short block between two wide junctions must still leave a lane long
        // enough to drive on, or a car would arrive at the next stop line before
        // it had cleared the last one.
        const float room = L.length - 6.0f;
        const float want = L.trim[0] + L.trim[1];
        if (want > room && want > 1e-3f) {
            const float k = std::max(room, 0.0f) / want;
            L.trim[0] *= k;
            L.trim[1] *= k;
        }
    }

    // 4. where the light heads stand: one per signalled approach, out beyond the
    //    kerb lane at the stop line, so a driver sees it over the car in front.
    m_heads.clear();
    for (int n = 0; n < (int)m_nodes.size(); ++n) {
        const RoadNode& N = m_nodes[n];
        if (!N.signalled) continue;
        for (int i = 0; i < N.legs; ++i) {
            const int li = N.leg[i];
            const RoadLink& L = m_links[li];
            const int inDir = (L.b == n) ? 0 : 1;          // lanes heading in
            if (L.lanes[inDir] <= 0) continue;
            LaneRef kerb{ li, inDir, L.lanes[inDir] - 1 };
            const Vec3 at = lanePoint(kerb, laneLength(kerb));
            m_heads.push_back({ at + laneRight(kerb) * (L.laneWidth * 0.85f), n, li });
        }
    }
}

void RoadNet::buildGrid(const std::vector<float>& xs, const std::vector<float>& zs,
                        int lanesEach, float laneWidth, float speed) {
    clear();
    if (xs.size() < 2 || zs.size() < 2) return;

    const int nx = (int)xs.size(), nz = (int)zs.size();
    std::vector<int> id((size_t)nx * (size_t)nz, -1);
    for (int i = 0; i < nx; ++i)
        for (int j = 0; j < nz; ++j)
            id[(size_t)i * nz + j] = addNode(Vec3(xs[i], 0.0f, zs[j]));

    for (int i = 0; i < nx; ++i)
        for (int j = 0; j < nz; ++j) {
            if (i + 1 < nx) addLink(id[(size_t)i * nz + j], id[(size_t)(i + 1) * nz + j],
                                    lanesEach, lanesEach, laneWidth, speed);
            if (j + 1 < nz) addLink(id[(size_t)i * nz + j], id[(size_t)i * nz + (j + 1)],
                                    lanesEach, lanesEach, laneWidth, speed);
        }
    finish();
}

// ================================= lanes =====================================
int RoadNet::laneId(const LaneRef& r) const {
    const RoadLink& L = m_links[r.link];
    return L.laneBase + (r.dir == 0 ? r.index : L.lanes[0] + r.index);
}

float RoadNet::laneLength(const LaneRef& r) const {
    const RoadLink& L = m_links[r.link];
    return std::max(L.length - L.trim[0] - L.trim[1], 1.0f);
}

Vec3 RoadNet::laneDir(const LaneRef& r) const {
    const RoadLink& L = m_links[r.link];
    return (r.dir == 0) ? L.dir : L.dir * -1.0f;
}

Vec3 RoadNet::laneRight(const LaneRef& r) const {
    const RoadLink& L = m_links[r.link];
    return (r.dir == 0) ? L.right : L.right * -1.0f;
}

Vec3 RoadNet::lanePoint(const LaneRef& r, float s) const {
    const RoadLink& L = m_links[r.link];
    const Vec3 travel = laneDir(r);
    const Vec3 right  = laneRight(r);
    const Vec3 start  = (r.dir == 0) ? m_nodes[L.a].pos + L.dir * L.trim[0]
                                     : m_nodes[L.b].pos - L.dir * L.trim[1];
    return start + right * ((0.5f + (float)r.index) * L.laneWidth) + travel * s;
}

PathSpan RoadNet::laneSpan(const LaneRef& r) const {
    PathSpan sp;
    sp.length = laneLength(r);
    sp.p0 = lanePoint(r, 0.0f);
    sp.p2 = lanePoint(r, sp.length);
    sp.p1 = (sp.p0 + sp.p2) * 0.5f;
    return sp;
}

int RoadNet::nodeAhead(const LaneRef& r) const {
    const RoadLink& L = m_links[r.link];
    return (r.dir == 0) ? L.b : L.a;
}

int RoadNet::nodeBehind(const LaneRef& r) const {
    const RoadLink& L = m_links[r.link];
    return (r.dir == 0) ? L.a : L.b;
}

LaneRef RoadNet::neighbour(const LaneRef& r, int delta) const {
    LaneRef out = r;
    out.index = r.index + delta;
    if (out.index < 0 || out.index >= m_links[r.link].lanes[r.dir]) out.link = -1;
    return out;
}

// ================================ routing ====================================
int RoadNet::turnSign(const LaneRef& in, const LaneRef& out) const {
    const Vec3 a = laneDir(in), b = laneDir(out);
    const float side = dot(b, cross(kUp, a));
    if (side > 0.35f) return 1;
    if (side < -0.35f) return -1;
    return 0;
}

LaneRef RoadNet::chooseExit(const LaneRef& in, uint32_t& rng) const {
    const int n = nodeAhead(in);
    const RoadNode& N = m_nodes[n];
    const Vec3 inDir = laneDir(in);

    struct Cand { LaneRef lane; float weight; };
    Cand cand[kMaxLegs];
    int count = 0;
    float total = 0.0f;

    const int lanesIn = m_links[in.link].lanes[in.dir];
    const bool fromKerb  = (in.index == lanesIn - 1);
    const bool fromInner = (in.index == 0);

    // Two passes. The first one obeys lane discipline - you turn right from the
    // kerb lane and left from the inside one - which is not politeness: it is
    // what stops two cars leaving the same approach on curves that cross each
    // other in the middle of the junction. Only if that leaves nowhere to go
    // (a middle lane at a T-junction) is the rule dropped.
    for (int pass = 0; pass < 2 && count == 0; ++pass) {
        for (int i = 0; i < N.legs; ++i) {
            const int li = N.leg[i];
            if (li == in.link) continue;                       // that is a U-turn
            const RoadLink& L = m_links[li];
            const int outDir = (L.a == n) ? 0 : 1;             // the way out of here
            const int lanes = L.lanes[outDir];
            if (lanes <= 0) continue;

            const Vec3 outDirV = (outDir == 0) ? L.dir : L.dir * -1.0f;
            const float ahead = dot(inDir, outDirV);
            if (ahead < -0.7f) continue;                       // doubles straight back

            LaneRef out{ li, outDir, 0 };
            const int turn = turnSign(in, out);
            if (pass == 0) {
                if (turn > 0 && !fromKerb) continue;
                if (turn < 0 && !fromInner) continue;
            }
            // The lane the turn hands you: the inside one out of a left, the kerb
            // one out of a right, and the one you were already in going straight.
            //
            // Not at a bend, though, and not when discipline has been dropped: a
            // road that simply turns a corner keeps its lanes, and snapping them
            // by turn direction there would funnel both of them into one lane and
            // put the two cars in it into each other.
            const bool bend = (N.legs <= 2);
            out.index = (bend || pass == 1)
                      ? std::min(in.index, lanes - 1)
                      : (turn < 0) ? 0
                      : (turn > 0) ? lanes - 1
                                   : std::min(in.index, lanes - 1);

            const float w = (turn == 0) ? 3.0f : (turn > 0 ? 1.4f : 1.0f);
            cand[count].lane = out;
            cand[count].weight = w;
            total += w;
            ++count;
        }
    }

    if (count == 0) {
        // A dead end. Turn round, which is the one place a U-turn is legal.
        LaneRef back{ in.link, 1 - in.dir, 0 };
        const int lanes = m_links[in.link].lanes[back.dir];
        if (lanes <= 0) return LaneRef();
        back.index = std::min(in.index, lanes - 1);
        return back;
    }

    float pick = rnd01(rng) * total;
    for (int i = 0; i < count; ++i) {
        pick -= cand[i].weight;
        if (pick <= 0.0f) return cand[i].lane;
    }
    return cand[count - 1].lane;
}

int RoadNet::chooseTurn(const LaneRef& in, uint32_t& rng) const {
    // Same candidates as chooseExit, but the lane they are in does not matter:
    // this is the decision that makes them change into the one it does.
    const int n = nodeAhead(in);
    if (n < 0 || n >= (int)m_nodes.size()) return 0;
    const RoadNode& N = m_nodes[n];
    const Vec3 inDir = laneDir(in);

    int turns[kMaxLegs];
    float weights[kMaxLegs];
    int count = 0;
    float total = 0.0f;

    for (int i = 0; i < N.legs; ++i) {
        const int li = N.leg[i];
        if (li == in.link) continue;
        const RoadLink& L = m_links[li];
        const int outDir = (L.a == n) ? 0 : 1;
        if (L.lanes[outDir] <= 0) continue;
        const Vec3 outDirV = (outDir == 0) ? L.dir : L.dir * -1.0f;
        if (dot(inDir, outDirV) < -0.7f) continue;
        LaneRef out{ li, outDir, 0 };
        const int turn = turnSign(in, out);
        const float w = (turn == 0) ? 3.0f : (turn > 0 ? 1.4f : 1.0f);
        turns[count] = turn;
        weights[count] = w;
        total += w;
        ++count;
    }
    if (count == 0) return 0;

    float pick = rnd01(rng) * total;
    for (int i = 0; i < count; ++i) {
        pick -= weights[i];
        if (pick <= 0.0f) return turns[i];
    }
    return turns[count - 1];
}

int RoadNet::laneForTurn(const LaneRef& in, int turn) const {
    const int n = m_links[in.link].lanes[in.dir];
    if (n <= 1) return 0;
    if (turn < 0) return 0;
    if (turn > 0) return n - 1;
    return in.index;
}

PathSpan RoadNet::connector(const LaneRef& in, const LaneRef& out) const {
    PathSpan sp;
    sp.p0 = lanePoint(in, laneLength(in));
    sp.p2 = lanePoint(out, 0.0f);

    const Vec3 t0 = laneDir(in), t2 = laneDir(out);
    const Vec3 d = sp.p2 - sp.p0;
    const float den = cross2(t0, t2);
    if (std::fabs(den) > 1e-3f) {
        // Where the two lane centre lines would meet if they ran on. That is the
        // corner a car turns around, so it is the bezier handle.
        const float u = clampf(cross2(d, t2) / den, 0.0f, 80.0f);
        sp.p1 = sp.p0 + t0 * u;
    } else {
        sp.p1 = (sp.p0 + sp.p2) * 0.5f;
    }

    // Arc length by sampling. Eight segments is well under a centimetre of error
    // on a junction sized curve and it is measured once, when the turn is chosen.
    const int kSteps = 8;
    float len = 0.0f;
    Vec3 prev = sp.p0;
    for (int i = 1; i <= kSteps; ++i) {
        const float t = (float)i / (float)kSteps;
        const float u = 1.0f - t;
        const Vec3 p = sp.p0 * (u * u) + sp.p1 * (2.0f * u * t) + sp.p2 * (t * t);
        len += lengthXZ(p - prev);
        prev = p;
    }
    sp.length = std::max(len, 0.5f);
    return sp;
}

// ============================== picking a spot ===============================
LaneRef RoadNet::randomLane(uint32_t& rng) const {
    if (m_links.empty()) return LaneRef();
    for (int attempt = 0; attempt < 16; ++attempt) {
        LaneRef r;
        r.link = (int)(nextRnd(rng) % (uint32_t)m_links.size());
        const RoadLink& L = m_links[r.link];
        r.dir = (nextRnd(rng) & 1u) ? 1 : 0;
        if (L.lanes[r.dir] <= 0) r.dir = 1 - r.dir;
        if (L.lanes[r.dir] <= 0) continue;
        r.index = (int)(nextRnd(rng) % (uint32_t)L.lanes[r.dir]);
        return r;
    }
    return LaneRef();
}

bool RoadNet::spotNear(const Vec3& p, float minR, float maxR, uint32_t& rng,
                       LaneRef& lane, float& s, int tries) const {
    const float lo = minR * minR, hi = maxR * maxR;
    for (int i = 0; i < tries; ++i) {
        LaneRef r = randomLane(rng);
        if (!r.valid()) return false;
        const float len = laneLength(r);
        const float at = rnd01(rng) * len;
        const Vec3 q = lanePoint(r, at);
        const Vec3 d = q - p;
        const float d2 = d.x * d.x + d.z * d.z;
        if (d2 < lo || d2 > hi) continue;
        lane = r;
        s = at;
        return true;
    }
    return false;
}

// ================================ signals ====================================
int RoadNet::axisGroup(int linkId) const {
    const RoadLink& L = m_links[linkId];
    return (std::fabs(L.dir.x) >= std::fabs(L.dir.z)) ? 0 : 1;
}

void RoadNet::updateSignals(float dt) {
    const float c = signals.cycle();
    m_clock += dt;
    if (c > 0.0f && m_clock > c) m_clock = std::fmod(m_clock, c);
}

Light RoadNet::light(int nodeId, int fromLink) const {
    if (nodeId < 0 || nodeId >= (int)m_nodes.size()) return Light::Green;
    const RoadNode& N = m_nodes[nodeId];
    if (!N.signalled) return Light::Green;

    const float c = signals.cycle();
    const float half = c * 0.5f;
    const float base = (float)axisGroup(fromLink) * half;
    float u = std::fmod(m_clock + N.phase - base + 2.0f * c, c);
    if (u < signals.green) return Light::Green;
    if (u < signals.green + signals.yellow) return Light::Yellow;
    return Light::Red;
}

float RoadNet::lightRemaining(int nodeId, int fromLink) const {
    if (nodeId < 0 || nodeId >= (int)m_nodes.size()) return 1e9f;
    const RoadNode& N = m_nodes[nodeId];
    if (!N.signalled) return 1e9f;

    const float c = signals.cycle();
    const float half = c * 0.5f;
    const float base = (float)axisGroup(fromLink) * half;
    const float u = std::fmod(m_clock + N.phase - base + 2.0f * c, c);
    if (u < signals.green) return signals.green - u;
    if (u < signals.green + signals.yellow) return signals.green + signals.yellow - u;
    return c - u;
}

} // namespace pm
