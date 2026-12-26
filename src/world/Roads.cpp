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
#include "LandHeight.h"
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

// ================================= shape =====================================
RoadShape RoadShape::make(const std::vector<Vec3>& line, float want) {
    RoadShape r;
    if (line.size() < 2) return r;
    float total = 0.0f;
    for (size_t i = 1; i < line.size(); ++i) total += lengthXZ(line[i] - line[i - 1]);
    const int n = std::max(1, (int)std::lround(total / std::max(want, 0.5f)));
    r.length = total;
    r.step = total / (float)n;
    r.p.reserve((size_t)n + 1);
    size_t seg = 1;
    float at = 0.0f;                         // where line[seg-1] is
    float segLen = lengthXZ(line[1] - line[0]);
    for (int i = 0; i <= n; ++i) {
        const float s = r.step * (float)i;
        while (seg + 1 < line.size() && s > at + segLen) {
            at += segLen;
            ++seg;
            segLen = lengthXZ(line[seg] - line[seg - 1]);
        }
        const float t = segLen > 1e-5f ? saturate((s - at) / segLen) : 0.0f;
        r.p.push_back(lerp(line[seg - 1], line[seg], t));
    }
    r.p.back() = line.back();
    r.right.resize(r.p.size());
    for (int i = 0; i <= n; ++i) {
        const Vec3 d = r.p[(size_t)std::min(i + 1, n)] - r.p[(size_t)std::max(i - 1, 0)];
        r.right[(size_t)i] = cross(kUp, normalizeSafe(Vec3(d.x, 0.0f, d.z), Vec3(0, 0, 1)));
    }
    return r;
}

Vec3 RoadShape::at(float s, float offset) const {
    const int last = (int)p.size() - 1;
    const float u = clampf(s / step, 0.0f, (float)last);
    const int i = std::min((int)u, last - 1);
    const float t = u - (float)i;
    return lerp(p[i] + right[i] * offset, p[i + 1] + right[i + 1] * offset, t);
}

Vec3 RoadShape::tangent(float s) const {
    const int last = (int)p.size() - 1;
    const float u = clampf(s / step, 0.0f, (float)last);
    const int i = std::min((int)u, last - 1);
    const Vec3 r = normalizeSafe(lerp(right[i], right[i + 1], u - (float)i), right[i]);
    return Vec3(-r.z, 0.0f, r.x);            // cross(right, up)
}

float RoadShape::grade(float s) const {
    const int last = (int)p.size() - 1;
    const int i = std::min((int)clampf(s / step, 0.0f, (float)last), last - 1);
    return (p[i + 1].y - p[i].y) / step;
}

// ================================ building ===================================
void RoadNet::clear() {
    m_shapes.clear();
    m_names.clear();
    m_grid.clear();
    m_gw = m_gh = 0;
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

int RoadNet::addNodeAt(const Vec3& pos) {
    const int n = addNode(pos);
    m_nodes[n].pos.y = pos.y;
    return n;
}

int RoadNet::addShapedLink(int a, int b, const std::vector<Vec3>& line, RoadClass cls,
                           int lanesAB, int lanesBA, float laneWidth, float speed,
                           float median) {
    const int id = addLink(a, b, lanesAB, lanesBA, laneWidth, speed);
    if (id < 0) return id;
    RoadLink& L = m_links[id];
    L.cls = cls;
    L.median = median;
    L.shape = (int)m_shapes.size();
    m_shapes.push_back(RoadShape::make(line));
    return id;
}

float RoadNet::junctionRadius(int nodeId) const {
    const RoadNode& N = m_nodes[nodeId];
    if (N.freeFlow) return 5.0f;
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
        L.length = (L.shape >= 0) ? m_shapes[L.shape].length : lengthXZ(ab);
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
        N.freeFlow = N.legs > 0;
        for (int k = 0; k < N.legs; ++k)
            if (!m_links[N.leg[k]].fast()) N.freeFlow = false;
        N.radius = junctionRadius(i);
        // Lights go where the traffic warrants them: a crossing of multi lane
        // avenues. A T-junction of two single lane streets is left to give way,
        // which is a different piece of code and the reason it exists.
        bool busy = false;
        for (int k = 0; k < N.legs; ++k) {
            const RoadLink& L = m_links[N.leg[k]];
            if (std::max(L.lanes[0], L.lanes[1]) >= 2) busy = true;
        }
        N.signalled = (N.legs >= 3) && busy && !N.freeFlow;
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
            m_heads.push_back({ at + laneRightAt(kerb, laneLength(kerb)) * (L.laneWidth * 0.85f + 0.5f * L.parking), n, li });
        }
    }
    buildGridIndex();
}

// ================================= index =====================================
// A few dozen links are cheaper to scan than to look up; a few hundred are not.
constexpr float kLinkCell = 64.0f;

void RoadNet::buildGridIndex() {
    m_grid.clear();
    m_gw = m_gh = 0;
    if (m_links.size() < 120) return;
    Vec3 lo(1e9f, 0, 1e9f), hi(-1e9f, 0, -1e9f);
    auto box = [&](const RoadLink& L, Vec3& a, Vec3& b) {
        a = Vec3(1e9f, 0, 1e9f); b = Vec3(-1e9f, 0, -1e9f);
        auto add = [&](const Vec3& p) {
            a.x = std::min(a.x, p.x); a.z = std::min(a.z, p.z);
            b.x = std::max(b.x, p.x); b.z = std::max(b.z, p.z);
        };
        if (L.shape >= 0) for (const Vec3& p : m_shapes[L.shape].p) add(p);
        else { add(m_nodes[L.a].pos); add(m_nodes[L.b].pos); }
        const float w = L.halfWidth() + 1.0f;
        a.x -= w; a.z -= w; b.x += w; b.z += w;
    };
    for (const RoadLink& L : m_links) {
        Vec3 a, b; box(L, a, b);
        lo.x = std::min(lo.x, a.x); lo.z = std::min(lo.z, a.z);
        hi.x = std::max(hi.x, b.x); hi.z = std::max(hi.z, b.z);
    }
    m_gx = lo.x; m_gz = lo.z;
    m_gw = (int)((hi.x - lo.x) / kLinkCell) + 1;
    m_gh = (int)((hi.z - lo.z) / kLinkCell) + 1;
    m_grid.resize((size_t)m_gw * (size_t)m_gh);
    for (int i = 0; i < (int)m_links.size(); ++i) {
        Vec3 a, b; box(m_links[i], a, b);
        for (int z = (int)((a.z - m_gz) / kLinkCell); z <= (int)((b.z - m_gz) / kLinkCell); ++z)
            for (int x = (int)((a.x - m_gx) / kLinkCell); x <= (int)((b.x - m_gx) / kLinkCell); ++x)
                m_grid[(size_t)z * m_gw + x].push_back(i);
    }
}

void RoadNet::linksNear(const Vec3& p, float radius, std::vector<int>& out) const {
    out.clear();
    if (m_grid.empty()) {
        for (int i = 0; i < (int)m_links.size(); ++i) out.push_back(i);
        return;
    }
    const int x0 = std::max(0, (int)std::floor((p.x - radius - m_gx) / kLinkCell));
    const int x1 = std::min(m_gw - 1, (int)std::floor((p.x + radius - m_gx) / kLinkCell));
    const int z0 = std::max(0, (int)std::floor((p.z - radius - m_gz) / kLinkCell));
    const int z1 = std::min(m_gh - 1, (int)std::floor((p.z + radius - m_gz) / kLinkCell));
    for (int z = z0; z <= z1; ++z)
        for (int x = x0; x <= x1; ++x)
            for (int i : m_grid[(size_t)z * m_gw + x]) out.push_back(i);
    if (x1 > x0 || z1 > z0) {
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
    }
}

void RoadNet::project(int linkId, const Vec3& p, float& s, float& side) const {
    const RoadLink& L = m_links[linkId];
    if (L.shape < 0) {
        const Vec3 d = p - m_nodes[L.a].pos;
        s = dot(Vec3(d.x, 0, d.z), L.dir);
        side = dot(d, L.right);
        return;
    }
    const RoadShape& S = m_shapes[L.shape];
    float best = 1e18f;
    s = side = 0.0f;
    for (int i = 0; i + 1 < (int)S.p.size(); ++i) {
        const Vec3 a = S.p[i], d = S.p[i + 1] - a, q = p - a;
        const float ll = d.x * d.x + d.z * d.z;
        const float t = ll > 1e-6f ? saturate((q.x * d.x + q.z * d.z) / ll) : 0.0f;
        const float ex = q.x - d.x * t, ez = q.z - d.z * t, e2 = ex * ex + ez * ez;
        if (e2 >= best) continue;
        best = e2;
        s = ((float)i + t) * S.step;
        const Vec3 r = lerp(S.right[i], S.right[i + 1], t);
        side = (ex * r.x + ez * r.z >= 0.0f ? 1.0f : -1.0f) * std::sqrt(e2);
    }
}

int RoadNet::nearestLink(const Vec3& p, float reach) const {
    thread_local std::vector<int> close;
    linksNear(p, reach + 16.0f, close);
    int best = -1;
    float bestD = 1e9f;
    for (int i : close) {
        const RoadLink& L = m_links[i];
        float s, side;
        project(i, p, s, side);
        const float past = std::max(std::max(-s, s - L.length), 0.0f);
        const float off = std::max(std::fabs(side) - L.halfWidth(), 0.0f) + past;
        if (off > reach) continue;
        const float y = (L.shape >= 0) ? m_shapes[L.shape].at(s, 0.0f).y : Land::streetAt(p.x, p.z);
        const float d = off + 2.0f * std::fabs(p.y - y) + 0.01f * std::fabs(side);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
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

// Metres along a -> b, for a car `s` metres into its lane.
static float alongLink(const RoadLink& L, int dir, float s) {
    return dir == 0 ? L.trim[0] + s : L.length - L.trim[1] - s;
}

Vec3 RoadNet::laneDirAt(const LaneRef& r, float s) const {
    const RoadLink& L = m_links[r.link];
    if (L.shape < 0) return laneDir(r);
    const Vec3 t = m_shapes[L.shape].tangent(alongLink(L, r.dir, s));
    return r.dir == 0 ? t : t * -1.0f;
}

Vec3 RoadNet::laneRightAt(const LaneRef& r, float s) const {
    if (m_links[r.link].shape < 0) return laneRight(r);
    return cross(kUp, laneDirAt(r, s));
}

float RoadNet::laneGrade(const LaneRef& r, float s) const {
    const RoadLink& L = m_links[r.link];
    if (L.shape < 0) {
        if (!Land::street) return 0.0f;
        const Vec3 p = lanePoint(r, s);
        return Land::gradeAt(p.x, p.z, laneDir(r));
    }
    const float g = m_shapes[L.shape].grade(alongLink(L, r.dir, s));
    return r.dir == 0 ? g : -g;
}

Vec3 RoadNet::lanePoint(const LaneRef& r, float s) const {
    const RoadLink& L = m_links[r.link];
    if (L.shape >= 0) {
        const float o = L.laneOffset(r.dir, r.index);
        return m_shapes[L.shape].at(alongLink(L, r.dir, s), r.dir == 0 ? o : -o);
    }
    const Vec3 travel = laneDir(r);
    const Vec3 right  = laneRight(r);
    const Vec3 start  = (r.dir == 0) ? m_nodes[L.a].pos + L.dir * L.trim[0]
                                     : m_nodes[L.b].pos - L.dir * L.trim[1];
    Vec3 p = start + right * L.laneOffset(r.dir, r.index) + travel * s;
    p.y += Land::streetAt(p.x, p.z);
    return p;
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
    const Vec3 a = laneDirAt(in, laneLength(in)), b = laneDirAt(out, 0.0f);
    const float side = dot(b, cross(kUp, a));
    if (side > 0.35f) return 1;
    if (side < -0.35f) return -1;
    return 0;
}

int RoadNet::freeFlowLane(const LaneRef& in, int outLink, int outDir) const {
    const RoadLink& I = m_links[in.link];
    const RoadLink& O = m_links[outLink];
    const int nIn = I.lanes[in.dir], nOut = O.lanes[outDir];
    if (nOut <= 0 || outLink == in.link) return -1;
    const Vec3 a = laneDirAt(in, laneLength(in));
    const Vec3 b = laneDirAt(LaneRef{ outLink, outDir, 0 }, 0.0f);
    if (dot(a, b) < 0.5f) return -1;          // the carriageway going back
    // Same road on: the same lane, if it still exists. Off a highway: only the
    // outside lane reaches the ramp. On to one: the outside lane is the ramp's.
    if (I.cls == O.cls) return in.index < nOut ? in.index : -1;
    if (O.cls == RoadClass::Ramp) {
        if (nOut >= nIn) return in.index;     // the whole road goes that way
        return in.index >= nIn - nOut ? in.index - (nIn - nOut) : -1;
    }
    return nOut >= nIn ? nOut - nIn + in.index : -1;
}

LaneRef RoadNet::chooseExit(const LaneRef& in, uint32_t& rng) const {
    const int n = nodeAhead(in);
    const RoadNode& N = m_nodes[n];
    if (N.freeFlow) {
        // Every lane has exactly one way on: the choice was made by taking it.
        for (int i = 0; i < N.legs; ++i) {
            const int li = N.leg[i], od = (m_links[li].a == n) ? 0 : 1;
            const int lane = freeFlowLane(in, li, od);
            if (lane >= 0) return LaneRef{ li, od, lane };
        }
        return LaneRef();
    }
    const Vec3 inDir = laneDirAt(in, laneLength(in));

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
            if (li == in.link || shut(li)) continue;           // that is a U-turn, or a fair is on
            const RoadLink& L = m_links[li];
            const int outDir = (L.a == n) ? 0 : 1;             // the way out of here
            const int lanes = L.lanes[outDir];
            if (lanes <= 0) continue;

            const Vec3 outDirV = laneDirAt(LaneRef{ li, outDir, 0 }, 0.0f);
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
    if (N.freeFlow) {
        // One in three takes the exit when there is one; the rest go on.
        const int lanes = m_links[in.link].lanes[in.dir];
        const LaneRef kerb{ in.link, in.dir, lanes - 1 };
        for (int i = 0; i < N.legs; ++i) {
            const int li = N.leg[i], od = (m_links[li].a == n) ? 0 : 1;
            if (m_links[li].cls == RoadClass::Ramp && m_links[in.link].cls == RoadClass::Highway &&
                m_links[li].lanes[od] < lanes && freeFlowLane(kerb, li, od) >= 0)
                return rnd01(rng) < 0.34f ? 1 : 0;
        }
        return 0;
    }
    const Vec3 inDir = laneDirAt(in, laneLength(in));

    int turns[kMaxLegs];
    float weights[kMaxLegs];
    int count = 0;
    float total = 0.0f;

    for (int i = 0; i < N.legs; ++i) {
        const int li = N.leg[i];
        if (li == in.link || shut(li)) continue;
        const RoadLink& L = m_links[li];
        const int outDir = (L.a == n) ? 0 : 1;
        if (L.lanes[outDir] <= 0) continue;
        const Vec3 outDirV = laneDirAt(LaneRef{ li, outDir, 0 }, 0.0f);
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
    if (m_nodes[nodeAhead(in)].freeFlow) {
        if (turn > 0) return n - 1;
        // Staying on: out of any lane that leaves the road here.
        for (int k = in.index; k > 0; --k) {
            uint32_t any = 1u;
            const LaneRef out = chooseExit(LaneRef{ in.link, in.dir, k }, any);
            if (out.valid() && m_links[out.link].cls == m_links[in.link].cls) return k;
            if (out.valid() && m_links[out.link].lanes[out.dir] >= n) return k;
        }
        return 0;
    }
    if (turn < 0) return 0;
    if (turn > 0) return n - 1;
    return in.index;
}

PathSpan RoadNet::connector(const LaneRef& in, const LaneRef& out) const {
    PathSpan sp;
    sp.p0 = lanePoint(in, laneLength(in));
    sp.p2 = lanePoint(out, 0.0f);

    const Vec3 t0 = laneDirAt(in, laneLength(in)), t2 = laneDirAt(out, 0.0f);
    const Vec3 d = sp.p2 - sp.p0;
    const float den = cross2(t0, t2);
    if (std::fabs(den) > 1e-3f) {
        // Where the two lane centre lines would meet if they ran on. That is the
        // corner a car turns around, so it is the bezier handle.
        const float u = clampf(cross2(d, t2) / den, 0.0f, 80.0f);
        sp.p1 = sp.p0 + t0 * u;
        sp.p1.y = (sp.p0.y + sp.p2.y) * 0.5f;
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
    thread_local std::vector<int> close;
    if (!m_grid.empty()) {
        linksNear(p, maxR, close);
        if (close.empty()) return false;
    }
    for (int i = 0; i < tries; ++i) {
        LaneRef r;
        if (m_grid.empty()) {
            r = randomLane(rng);
        } else {
            // By length and lanes, so a long highway link gets its share of cars.
            const RoadLink* L = nullptr;
            for (int k = 0; k < 12; ++k) {
                r.link = close[nextRnd(rng) % (uint32_t)close.size()];
                L = &m_links[r.link];
                if (rnd01(rng) * 1200.0f < L->length * (float)L->laneCount() * (L->cls == RoadClass::Avenue ? 2.8f : 1.0f)) break;      // ... and an avenue more
            }
            if (shut(r.link)) continue;
            const int c = (int)(nextRnd(rng) % (uint32_t)L->laneCount());
            r.dir = c < L->lanes[0] ? 0 : 1;
            r.index = r.dir == 0 ? c : c - L->lanes[0];
        }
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
    if (m_plan) m_plan->step(dt);
    const float c = signals.cycle();
    m_clock += dt;
    if (c > 0.0f && m_clock > c) m_clock = std::fmod(m_clock, c);
}

Light RoadNet::light(int nodeId, int fromLink) const {
    if (nodeId < 0 || nodeId >= (int)m_nodes.size()) return Light::Green;
    const RoadNode& N = m_nodes[nodeId];
    if (!N.signalled) return Light::Green;
    if (m_plan) return m_plan->light(nodeId, fromLink, 0);

    const float c = signals.cycle();
    const float half = c * 0.5f;
    const float base = (float)axisGroup(fromLink) * half;
    float u = std::fmod(m_clock + N.phase - base + 2.0f * c, c);
    if (u < signals.green) return Light::Green;
    if (u < signals.green + signals.yellow) return Light::Yellow;
    return Light::Red;
}

float RoadNet::headYaw(int i) const {
    const SignalHead& h = m_heads[(size_t)i];
    const LaneRef in{ h.link, m_links[(size_t)h.link].a == h.node ? 1 : 0, 0 };
    const Vec3 facing = -laneDirAt(in, laneLength(in));
    return std::atan2(facing.x, facing.z);
}

void RoadNet::setHeadDown(const Vec3& foot, bool down) {
    for (SignalHead& h : m_heads) if (std::fabs(h.pos.x - foot.x) < 0.04f && std::fabs(h.pos.z - foot.z) < 0.04f) h.down = down;
}

float RoadNet::lightRemaining(int nodeId, int fromLink) const {
    if (nodeId < 0 || nodeId >= (int)m_nodes.size()) return 1e9f;
    const RoadNode& N = m_nodes[nodeId];
    if (!N.signalled) return 1e9f;
    if (m_plan) return m_plan->left(nodeId, fromLink, 0);

    const float c = signals.cycle();
    const float half = c * 0.5f;
    const float base = (float)axisGroup(fromLink) * half;
    const float u = std::fmod(m_clock + N.phase - base + 2.0f * c, c);
    if (u < signals.green) return signals.green - u;
    if (u < signals.green + signals.yellow) return signals.green + signals.yellow - u;
    return c - u;
}

float RoadNet::lineBack(int link, int node) const {
    if (!m_plan || link < 0 || node < 0 || !m_nodes[(size_t)node].signalled) return 0.0f;
    const RoadLink& L = m_links[(size_t)link];
    return !L.fast() && L.lanes[0] == 1 && L.lanes[1] == 1 ? 4.2f : 0.0f;
}

Light RoadNet::lightFor(int nodeId, int fromLink, int turn) const {
    if (m_plan && nodeId >= 0 && nodeId < (int)m_nodes.size() && m_nodes[nodeId].signalled) return m_plan->light(nodeId, fromLink, turn);
    return light(nodeId, fromLink);
}

float RoadNet::redFor(int nodeId, int fromLink) const {
    if (light(nodeId, fromLink) != Light::Red) return 0.0f;
    if (m_plan) return m_plan->redFor(nodeId, fromLink);
    return signals.cycle() - signals.green - signals.yellow - lightRemaining(nodeId, fromLink);
}

} // namespace pm
