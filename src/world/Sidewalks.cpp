// =============================================================================
//  Sidewalks.cpp - deriving the footways from the road graph, and routing on
//  them.
//
//  Nothing here is authored either. Four corners per road, a pavement down each
//  side, a crossing over every leg of every junction, and the fillets that join
//  what is left - and that last one is the only part with any thought in it.
//  Sorting the corners of a junction by angle and joining each neighbouring
//  pair looks right and is wrong: at a crossroads the two corners either side of
//  a leg are NOT neighbours in angle, and joining them walks people straight up
//  the middle of the road they were supposed to cross. So the LEGS are sorted
//  instead, and each neighbouring pair of legs contributes one corner - the one
//  between them.
// =============================================================================
#include "Sidewalks.h"
#include "Roads.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace pm {
namespace {

inline uint32_t nextRnd(uint32_t& s) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return s;
}
inline float rnd01(uint32_t& s) {
    return (float)(nextRnd(s) >> 8) * (1.0f / 16777216.0f);
}

// Closest point on a segment, as the parameter along it.
inline float projectOnSegment(const Vec3& p, const Vec3& a, const Vec3& b) {
    const Vec3 ab = b - a;
    const float len2 = ab.x * ab.x + ab.z * ab.z;
    if (len2 < 1e-6f) return 0.0f;
    return saturate(((p.x - a.x) * ab.x + (p.z - a.z) * ab.z) / len2);
}

// What a walker pays to use a crossing, over and above its length. It is the
// reason a route runs down one side of a road rather than weaving across it,
// and the reason a light is worth a detour: people do not treat a crossing as
// four metres of pavement, they treat it as a decision.
inline float crossingCost(bool signalled) { return signalled ? 7.0f : 16.0f; }

} // namespace

void WalkNet::clear() {
    m_net = nullptr;
    m_nodes.clear();
    m_edges.clear();
    m_plazaEdges.clear();
    m_cross.clear();
    m_adj.clear();
    m_cells.clear();
    m_cw = m_ch = 0;
}

void WalkNet::drop(bool (*gone)(const Vec3& a, const Vec3& b)) {
    std::vector<WalkEdge> kept;
    std::vector<int> now(m_edges.size(), -1), plaza;
    for (size_t i = 0; i < m_edges.size(); ++i) {
        const WalkEdge& e = m_edges[i];
        if (gone(m_nodes[(size_t)e.a].pos, m_nodes[(size_t)e.b].pos)) continue;
        now[i] = (int)kept.size();
        kept.push_back(e);
    }
    if (kept.size() == m_edges.size()) return;
    for (int i : m_plazaEdges) if (now[(size_t)i] >= 0) plaza.push_back(now[(size_t)i]);
    m_edges = std::move(kept);
    m_plazaEdges = std::move(plaza);
    for (std::vector<int>& a : m_adj) a.clear();
    for (int i = 0; i < (int)m_edges.size(); ++i) { m_adj[(size_t)m_edges[(size_t)i].a].push_back(i); m_adj[(size_t)m_edges[(size_t)i].b].push_back(i); }
    indexEdges();
}

constexpr float kEdgeCell = 64.0f;

void WalkNet::indexEdges() {
    m_cells.clear();
    m_cw = m_ch = 0;
    if (m_edges.size() < 700) return;
    Vec3 lo(1e9f, 0, 1e9f), hi(-1e9f, 0, -1e9f);
    for (const WalkEdge& e : m_edges)
        for (int k : { e.a, e.b }) {
            const Vec3& p = m_nodes[(size_t)k].pos;
            lo.x = std::min(lo.x, p.x); lo.z = std::min(lo.z, p.z);
            hi.x = std::max(hi.x, p.x); hi.z = std::max(hi.z, p.z);
        }
    m_cx = lo.x; m_cz = lo.z;
    m_cw = (int)((hi.x - lo.x) / kEdgeCell) + 1;
    m_ch = (int)((hi.z - lo.z) / kEdgeCell) + 1;
    m_cells.resize((size_t)m_cw * (size_t)m_ch);
    for (int i = 0; i < (int)m_edges.size(); ++i) {
        const WalkEdge& e = m_edges[(size_t)i];
        if (e.kind == WalkKind::Crossing) continue;
        const Vec3 a = m_nodes[(size_t)e.a].pos, b = m_nodes[(size_t)e.b].pos;
        const int x0 = (int)((std::min(a.x, b.x) - m_cx) / kEdgeCell);
        const int x1 = (int)((std::max(a.x, b.x) - m_cx) / kEdgeCell);
        const int z0 = (int)((std::min(a.z, b.z) - m_cz) / kEdgeCell);
        const int z1 = (int)((std::max(a.z, b.z) - m_cz) / kEdgeCell);
        for (int z = z0; z <= z1; ++z)
            for (int x = x0; x <= x1; ++x) m_cells[(size_t)z * m_cw + x].push_back(i);
    }
}

void WalkNet::edgesNear(const Vec3& p, float radius, std::vector<int>& out) const {
    out.clear();
    const int x0 = std::max(0, (int)std::floor((p.x - radius - m_cx) / kEdgeCell));
    const int x1 = std::min(m_cw - 1, (int)std::floor((p.x + radius - m_cx) / kEdgeCell));
    const int z0 = std::max(0, (int)std::floor((p.z - radius - m_cz) / kEdgeCell));
    const int z1 = std::min(m_ch - 1, (int)std::floor((p.z + radius - m_cz) / kEdgeCell));
    for (int z = z0; z <= z1; ++z)
        for (int x = x0; x <= x1; ++x)
            for (int i : m_cells[(size_t)z * m_cw + x]) out.push_back(i);
}

void WalkNet::addEdge(int a, int b, WalkKind kind, int crossing) {
    if (a < 0 || b < 0 || a == b) return;
    WalkEdge e;
    e.a = a; e.b = b;
    e.kind = kind;
    e.crossing = crossing;
    e.length = lengthXZ(m_nodes[(size_t)b].pos - m_nodes[(size_t)a].pos);
    const int id = (int)m_edges.size();
    m_edges.push_back(e);
    m_adj[(size_t)a].push_back(id);
    m_adj[(size_t)b].push_back(id);
}

void WalkNet::build(const RoadNet& net, float pavement) {
    clear();
    m_net = &net;
    m_pavement = std::max(pavement, 0.4f);

    // ---- 1. a corner per road, per side, per end ---------------------------
    // Laid out so the id can be computed rather than looked up: the corner of
    // link `li` at end `e` on side `s` is 4*li + 2*e + s, with s = 0 meaning the
    // link's right hand side.
    const int links = net.linkCount();
    m_nodes.resize((size_t)links * 4);
    auto cornerId = [](int li, int end, int sideIdx) { return li * 4 + end * 2 + sideIdx; };

    for (int li = 0; li < links; ++li) {
        const RoadLink& L = net.link(li);
        const float off = L.halfWidth() + m_pavement;
        for (int end = 0; end < 2; ++end) {
            const int nodeId = (end == 0) ? L.a : L.b;
            const Vec3 away = (end == 0) ? L.dir : L.dir * -1.0f;   // out of the junction
            const Vec3 base = net.node(nodeId).pos + away * L.trim[end];
            for (int s = 0; s < 2; ++s) {
                const float side = (s == 0) ? 1.0f : -1.0f;
                WalkNode& w = m_nodes[(size_t)cornerId(li, end, s)];
                w.pos  = base + L.right * (side * off);
                w.link = li;
                w.side = (int)side;
                w.node = nodeId;
            }
        }
    }
    m_adj.assign(m_nodes.size(), std::vector<int>());

    // ---- 2. the pavement down each side ------------------------------------
    for (int li = 0; li < links; ++li)
        for (int s = 0; s < 2 && !net.link(li).fast(); ++s)
            addEdge(cornerId(li, 0, s), cornerId(li, 1, s), WalkKind::Pavement, -1);

    // ---- 3. a crossing over every leg --------------------------------------
    // It sits on the stop line, because that is where the lane ends: the car
    // stopping for a red and the car stopping for somebody on the crossing are
    // stopping in the same place, which is what lets a driver treat the two as
    // one rule.
    for (int li = 0; li < links; ++li) {
        const RoadLink& L = net.link(li);
        if (L.fast()) continue;                   // nobody walks on a highway
        for (int end = 0; end < 2; ++end) {
            const int nodeId = (end == 0) ? L.a : L.b;
            const int a = cornerId(li, end, 0), b = cornerId(li, end, 1);
            Crossing x;
            x.a = a; x.b = b;
            x.mid = (m_nodes[(size_t)a].pos + m_nodes[(size_t)b].pos) * 0.5f;
            x.axis = normalizeSafe(m_nodes[(size_t)b].pos - m_nodes[(size_t)a].pos,
                                   L.right * -1.0f);
            x.length = lengthXZ(m_nodes[(size_t)b].pos - m_nodes[(size_t)a].pos);
            x.halfRoad = L.halfWidth();
            x.link = li;
            x.node = nodeId;
            x.signalled = net.node(nodeId).signalled;
            const int id = (int)m_cross.size();
            m_cross.push_back(x);
            addEdge(a, b, WalkKind::Crossing, id);
        }
    }

    // ---- 4. the corners ----------------------------------------------------
    // Legs in angle order; between each neighbouring pair of legs there is
    // exactly one corner, and it joins the anticlockwise corner of one to the
    // clockwise corner of the next. Which of a link's two corners is which
    // follows from the end: leaving a junction along the link's own direction
    // puts anticlockwise on its left, arriving at one puts it on its right.
    struct Leg { float ang; int ccw; int cw; };
    std::vector<Leg> legs;
    for (int n = 0; n < net.nodeCount(); ++n) {
        const RoadNode& N = net.node(n);
        if (N.legs < 2) continue;                 // a dead end has only a crossing
        legs.clear();
        for (int k = 0; k < N.legs; ++k) {
            const int li = N.leg[k];
            const RoadLink& L = net.link(li);
            if (L.fast()) continue;
            const int end = (L.a == n) ? 0 : 1;
            const Vec3 u = (end == 0) ? L.dir : L.dir * -1.0f;
            // Side 0 is +right. Anticlockwise from `u` is -right at the a end
            // and +right at the b end.
            const int ccwIdx = (end == 0) ? 1 : 0;
            Leg leg;
            leg.ang = std::atan2(u.z, u.x);
            leg.ccw = cornerId(li, end, ccwIdx);
            leg.cw  = cornerId(li, end, 1 - ccwIdx);
            legs.push_back(leg);
        }
        if (legs.size() < 2) continue;
        std::sort(legs.begin(), legs.end(),
                  [](const Leg& a, const Leg& b) { return a.ang < b.ang; });
        for (size_t i = 0; i < legs.size(); ++i) {
            const Leg& cur = legs[i];
            const Leg& nxt = legs[(i + 1) % legs.size()];
            float gap = nxt.ang - cur.ang;
            while (gap <= 0.0f) gap += TWO_PI;

            // Up to half a turn, the two corners face each other across open
            // ground and a straight line between them is the pavement. Further
            // round than that - the outside of a bend, the back of a T - and
            // the straight line is a short cut through the junction and both
            // roads leading into it, so the way round has to be walked: one
            // point out on the bisector, far enough to clear the corner.
            if (gap < PI + 0.17f) {
                addEdge(cur.ccw, nxt.cw, WalkKind::Corner, -1);
                continue;
            }
            const float mid = cur.ang + gap * 0.5f;
            const float out = (N.radius + m_pavement) * 1.45f;
            WalkNode w;
            w.pos = N.pos + Vec3(std::cos(mid), 0.0f, std::sin(mid)) * out;
            w.node = n;
            m_nodes.push_back(w);
            m_adj.push_back(std::vector<int>());
            const int bend = (int)m_nodes.size() - 1;
            addEdge(cur.ccw, bend, WalkKind::Corner, -1);
            addEdge(bend, nxt.cw, WalkKind::Corner, -1);
        }
    }
    indexEdges();
}

bool WalkNet::addPlazaLink(const Vec3& start, const Vec3& end, WalkKind joinKind) {
    if (joinKind != WalkKind::Pavement && joinKind != WalkKind::Plaza) return false;
    // Cut each adjoining pavement at the actual point of arrival. Connecting
    // only to its nearest corner would send people diagonally past storefronts
    // or into a road without the crossing ever being marked.
    struct Join { int edge = -1; Vec3 pos; };
    auto locate = [&](const Vec3& at) {
        Join j;
        float best = 2.5f;
        for (int i = 0; i < edgeCount(); ++i) {
            const WalkEdge& e = edge(i);
            if (e.kind != joinKind) continue;
            const Vec3 a = node(e.a).pos, b = node(e.b).pos;
            const Vec3 p = a + (b - a) * projectOnSegment(at, a, b);
            const float d = lengthXZ(p - at);
            if (d < best) { best = d; j = {i, p}; }
        }
        return j;
    };
    const Join a = locate(start), b = locate(end);
    if (a.edge < 0 || b.edge < 0 || a.edge == b.edge) return false;
    const float length = lengthXZ(b.pos - a.pos);
    if (length < 1.0f) return false;
    for (float s = 0; s <= length; s += 0.5f)
        if (onRoadway(a.pos + (b.pos - a.pos) * (s / length))) return false;

    auto join = [&](const Join& j) {
        WalkEdge& e = m_edges[j.edge];
        const int to = e.b;
        if (lengthXZ(j.pos - node(e.a).pos) < 0.1f) return e.a;
        if (lengthXZ(j.pos - node(to).pos) < 0.1f) return to;
        WalkNode n = node(e.a);
        n.node = -1;
        n.pos = j.pos;
        const int id = nodeCount();
        m_nodes.push_back(n);
        m_adj.push_back({j.edge});
        auto& links = m_adj[to];
        links.erase(std::remove(links.begin(), links.end(), j.edge), links.end());
        e.b = id;
        e.length = lengthXZ(node(e.a).pos - j.pos);
        if (joinKind == WalkKind::Plaza) m_plazaEdges.push_back(edgeCount());
        addEdge(id, to, joinKind, -1);
        return id;
    };
    const int from = join(a), to = join(b);
    m_plazaEdges.push_back(edgeCount());
    addEdge(from, to, WalkKind::Plaza, -1);
    indexEdges();
    return true;
}

void WalkNet::decay(float dt) {
    for (Crossing& x : m_cross) {
        x.occupied = std::max(0.0f, x.occupied - dt);
        x.waiting  = std::max(0.0f, x.waiting  - dt);
    }
}

// ============================== the asphalt ==================================
float WalkNet::roadwayDepth(const Vec3& p, Vec3& escape) const {
    escape = Vec3(0, 0, 0);
    if (!m_net) return 0.0f;
    float deepest = 0.0f;

    thread_local std::vector<int> close;
    m_net->linksNear(p, 14.0f, close);
    for (int li : close) {
        const RoadLink& L = m_net->link(li);
        if (L.fast()) continue;
        const Vec3 a = m_net->node(L.a).pos;
        const Vec3 rel = p - a;
        const float along = dot(rel, L.dir);
        if (along < 0.0f || along > L.length) continue;
        const float side = dot(rel, L.right);
        const float depth = L.halfWidth() - std::fabs(side);
        if (depth <= 0.0f || depth <= deepest) continue;
        deepest = depth;
        escape = L.right * ((side >= 0.0f) ? 1.0f : -1.0f);
    }

    // The middle of a junction belongs to every leg at once, so no leg's
    // rectangle covers it - it has to be its own test.
    auto middle = [&](int n) {
        const RoadNode& N = m_net->node(n);
        if (N.freeFlow) return;
        const Vec3 d = p - N.pos;
        const float dist = lengthXZ(d);
        const float depth = N.radius - dist;
        if (depth <= 0.0f || depth <= deepest) return;
        deepest = depth;
        escape = normalizeSafe(Vec3(d.x, 0.0f, d.z), Vec3(1, 0, 0));
    };
    if ((int)close.size() == m_net->linkCount()) {
        for (int n = 0; n < m_net->nodeCount(); ++n) middle(n);
    } else {
        for (int li : close) { middle(m_net->link(li).a); middle(m_net->link(li).b); }
    }
    return deepest;
}

int WalkNet::nearestEdge(const Vec3& p, float& t, float& dist) const {
    int best = -1;
    t = 0.0f;
    dist = 1e9f;
    auto look = [&](int i) {
        const WalkEdge& e = m_edges[(size_t)i];
        if (e.kind == WalkKind::Crossing) return;        // not a place to stand
        const Vec3& a = m_nodes[(size_t)e.a].pos;
        const Vec3& b = m_nodes[(size_t)e.b].pos;
        const float u = projectOnSegment(p, a, b);
        const float d = lengthXZ(p - (a + (b - a) * u));
        if (d < dist) { dist = d; t = u; best = i; }
    };
    if (!m_cells.empty()) {
        // Whatever is within `r` is certainly in these cells, so a hit closer
        // than that is the answer.
        thread_local std::vector<int> close;
        for (float r : { 12.0f, 60.0f, 200.0f }) {
            edgesNear(p, r, close);
            for (int i : close) look(i);
            if (dist <= r) return best;
        }
    }
    for (int i = 0; i < (int)m_edges.size(); ++i) look(i);
    return best;
}

Vec3 WalkNet::nearestPavement(const Vec3& p) const {
    float t = 0.0f, d = 0.0f;
    const int e = nearestEdge(p, t, d);
    if (e < 0) return p;
    const Vec3& a = m_nodes[(size_t)m_edges[(size_t)e].a].pos;
    const Vec3& b = m_nodes[(size_t)m_edges[(size_t)e].b].pos;
    return a + (b - a) * t;
}

bool WalkNet::acrossRoad(const Vec3& pos, Vec3& from, Vec3& to) const {
    from = nearestPavement(pos);
    to = from;
    if (!m_net) return false;

    // Already in the road: this is a retreat, not a cut.
    Vec3 escape;
    if (roadwayDepth(pos, escape) > 0.15f) return false;

    int best = -1;
    float bestDist = 4.6f;
    float bestAlong = 0.0f;
    float bestSide = 0.0f;

    thread_local std::vector<int> close;
    m_net->linksNear(pos, 20.0f, close);
    for (int li : close) {
        const RoadLink& L = m_net->link(li);
        if (L.fast()) continue;
        const Vec3 a = m_net->node(L.a).pos;
        const Vec3 rel = pos - a;
        const float along = dot(rel, L.dir);
        // Mid-block only. The last twelve metres of a link are the junction's,
        // and that is what the crossings are for.
        const float pad = std::max(L.trim[0], L.trim[1]) + 12.0f;
        if (along < pad || along > L.length - pad) continue;
        const float side = dot(rel, L.right);
        const float fromKerb = std::fabs(side) - L.halfWidth();
        if (fromKerb < -0.05f || fromKerb > bestDist) continue;
        bestDist = fromKerb;
        best = li;
        bestAlong = along;
        bestSide = side;
    }
    if (best < 0) return false;

    const RoadLink& L = m_net->link(best);
    const float dest = (bestSide >= 0.0f) ? -(L.halfWidth() + m_pavement)
                                          :  (L.halfWidth() + m_pavement);
    const Vec3 mid = m_net->node(L.a).pos + L.dir * bestAlong;
    to = nearestPavement(mid + L.right * dest);

    const float span = lengthXZ(to - from);
    if (span < L.halfWidth() * 1.35f) return false;     // same pavement
    if (span > 22.0f) return false;                     // too wide to dart over
    if (lengthXZ(from - pos) > 2.8f) from = pos;
    return true;
}

bool WalkNet::randomSpot(const Vec3& around, float minR, float maxR,
                         uint32_t& rng, Vec3& out) const {
    if (m_edges.empty()) return false;
    thread_local std::vector<int> close;
    if (!m_cells.empty()) edgesNear(around, maxR, close);
    const bool local = !m_cells.empty() && !close.empty();
    const int count = local ? (int)close.size() : (int)m_edges.size();
    // Plazas attract walkers from the adjoining pavements. Bound the local
    // search so actors outside this part of town still find regular streets.
    const bool plaza = !m_plazaEdges.empty() && rnd01(rng) < 0.42f;
    for (int tries = 0; tries < 96; ++tries) {
        int index = (plaza && tries < 6)
            ? m_plazaEdges[nextRnd(rng) % m_plazaEdges.size()]
            : ((int)(rnd01(rng) * (float)count)) % count;
        if (local && !(plaza && tries < 6)) index = close[(size_t)index];
        const WalkEdge& e = m_edges[index];
        if (e.kind == WalkKind::Crossing) continue;
        const Vec3& a = m_nodes[(size_t)e.a].pos;
        const Vec3& b = m_nodes[(size_t)e.b].pos;
        const Vec3 p = a + (b - a) * rnd01(rng);
        const float d = lengthXZ(p - around);
        if (d < minR || d > maxR) continue;
        out = p;
        return true;
    }
    return false;
}

// ================================ routing ====================================
bool WalkNet::route(const Vec3& from, const Vec3& to, std::vector<WalkStep>& out) const {
    out.clear();
    if (m_nodes.empty()) return false;

    float t0 = 0.0f, d0 = 0.0f, t1 = 0.0f, d1 = 0.0f;
    const int start = nearestEdge(from, t0, d0);
    const int end   = nearestEdge(to,   t1, d1);
    if (start < 0 || end < 0) return false;

    // Both ends on the same stretch of pavement: there is nothing to decide.
    if (start == end) {
        out.push_back(WalkStep{ to, -1 });
        return true;
    }

    const size_t n = m_nodes.size();
    std::vector<float> dist(n, 1e18f);
    std::vector<int> prev(n, -1), prevEdge(n, -1);
    typedef std::pair<float, int> Entry;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry> > open;

    // Two sources: either end of the pavement the walker is standing on, at what
    // it really costs to reach it. That is what stops a route from turning round
    // and walking back past the walker to pick up the graph.
    for (int k = 0; k < 2; ++k) {
        const int id = (k == 0) ? m_edges[(size_t)start].a : m_edges[(size_t)start].b;
        dist[(size_t)id] = lengthXZ(m_nodes[(size_t)id].pos - from);
        open.push(Entry(dist[(size_t)id], id));
    }

    // Once both ends of the destination pavement are final, nothing further out
    // can change the answer.
    const int goalA = m_edges[(size_t)end].a, goalB = m_edges[(size_t)end].b;
    bool doneA = false, doneB = false;
    while (!open.empty() && !(doneA && doneB)) {
        const Entry top = open.top();
        open.pop();
        const int at = top.second;
        if (top.first > dist[(size_t)at] + 1e-4f) continue;
        if (at == goalA) doneA = true;
        if (at == goalB) doneB = true;
        for (int ei : m_adj[(size_t)at]) {
            const WalkEdge& e = m_edges[(size_t)ei];
            const int other = (e.a == at) ? e.b : e.a;
            float w = e.length;
            if (e.kind == WalkKind::Crossing)
                w += crossingCost(m_cross[(size_t)e.crossing].signalled);
            const float nd = top.first + w;
            if (nd + 1e-4f >= dist[(size_t)other]) continue;
            dist[(size_t)other] = nd;
            prev[(size_t)other] = at;
            prevEdge[(size_t)other] = ei;
            open.push(Entry(nd, other));
        }
    }

    // Whichever end of the destination pavement is cheaper once the walk along
    // it is paid for.
    int goalNode = -1;
    float bestCost = 1e18f;
    for (int k = 0; k < 2; ++k) {
        const int id = (k == 0) ? m_edges[(size_t)end].a : m_edges[(size_t)end].b;
        const float c = dist[(size_t)id] + lengthXZ(m_nodes[(size_t)id].pos - to);
        if (c < bestCost) { bestCost = c; goalNode = id; }
    }
    if (goalNode < 0 || dist[(size_t)goalNode] > 1e17f) return false;

    std::vector<int> chain;
    for (int at = goalNode; at >= 0; at = prev[(size_t)at]) chain.push_back(at);
    std::reverse(chain.begin(), chain.end());

    for (size_t i = 0; i < chain.size(); ++i) {
        const int id = chain[i];
        const int ei = prevEdge[(size_t)id];
        WalkStep s;
        s.pos = m_nodes[(size_t)id].pos;
        s.crossing = (ei >= 0) ? m_edges[(size_t)ei].crossing : -1;
        out.push_back(s);
    }
    out.push_back(WalkStep{ to, -1 });
    return true;
}

} // namespace pm
