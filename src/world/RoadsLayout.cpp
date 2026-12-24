// =============================================================================
//  RoadsLayout.cpp - kerb lines, sidewalks and everything on the asphalt.
//
//  The kerb is found the way a draughtsman finds it: between every two
//  neighbouring legs of a junction there is one corner, where the left kerb of
//  one meets the right kerb of the next. Round that corner off and the kerb line
//  of a whole block is corners joined by straights. Everything across the kerb -
//  gutter on one side, sidewalk on the other - is swept along it.
//
//  All randomness is seeded from the graph, so a street looks the same every run
//  and no two streets look the same.
// =============================================================================
#include "RoadsLayout.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

uint32_t hash2(uint32_t a, uint32_t b) {
    uint32_t h = a * 0x9E3779B1u + b * 0x85EBCA77u + 0x27D4EB2Fu;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return h ? h : 1u;
}
uint32_t next(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
float rnd(uint32_t& s) { return (float)(next(s) >> 8) * (1.0f / 16777216.0f); }
float rnd(uint32_t& s, float a, float b) { return a + (b - a) * rnd(s); }
float smooth(float a, float b, float x) { const float t = saturate((x - a) / (b - a)); return t * t * (3.0f - 2.0f * t); }
V2 flat(const Vec3& v) { return V2(v.x, v.z); }
int8_t s8(float v) { return (int8_t)clampf(v * 127.0f + (v < 0 ? -0.5f : 0.5f), -127.0f, 127.0f); }

constexpr uint32_t bit(RoadMat m) { return 1u << (uint32_t)m; }
constexpr uint32_t kOnRoad = bit(RoadMat::Asphalt) | bit(RoadMat::Gutter);
constexpr uint32_t kOnKerb = bit(RoadMat::Kerb);
constexpr uint32_t kOnWalk = bit(RoadMat::Sidewalk);

// Texture layers the covers use; the same order RoadsVisual loads them in.
enum Layer { LManholeA = 9, LManholeB, LValves, LDrain, LHatch, LTactile, LTreePit, LVent };

constexpr float kStraight = 0.06f;          // radians off a half turn that still count as straight on

} // namespace

// ================================= api =======================================
void RoadNet::setPaving(const Vec3& inside, int style) {
    RoadPaving p;
    p.inside = inside;
    p.style = style;
    m_paving.push_back(p);
}

void RoadNet::treePits(std::vector<RoadTreePit>& out) const {
    RoadsLayout L;
    L.build(*this, m_paving);
    out = L.pits;
}

void RoadsLayout::clear() { *this = RoadsLayout(); }

void RoadsLayout::build(const RoadNet& net, const std::vector<RoadPaving>& paving) {
    clear();
    m_net = &net;
    m_paving = paving;
    m_lo = V2(1e9f, 1e9f);
    m_hi = V2(-1e9f, -1e9f);
    if (net.linkCount() == 0) return;

    buildCorners();
    buildEdges();
    traceLoops();
    for (const Edge& E : m_edges) emitEdge(E);
    emitRoad();
    markRoads();
    markSidewalks();
    placeSignals();
    bakeControl();
    binDecals();
}

void RoadsLayout::growBounds(const V2& p) {
    m_lo.x = std::min(m_lo.x, p.x); m_lo.z = std::min(m_lo.z, p.z);
    m_hi.x = std::max(m_hi.x, p.x); m_hi.z = std::max(m_hi.z, p.z);
}

// =============================== corners =====================================
void RoadsLayout::buildCorners() {
    const int links = m_net->linkCount();
    m_leg.assign((size_t)links * 2, LegCorners());

    struct Leg { int link, end; V2 u; float ang, h; };
    std::vector<Leg> legs;
    for (int n = 0; n < m_net->nodeCount(); ++n) {
        const RoadNode& N = m_net->node(n);
        const V2 o = flat(N.pos);
        legs.clear();
        for (int k = 0; k < N.legs; ++k) {
            Leg g;
            g.link = N.leg[k];
            const RoadLink& L = m_net->link(g.link);
            g.end = (L.a == n) ? 0 : 1;
            g.u = flat(L.dir) * (g.end == 0 ? 1.0f : -1.0f);
            g.ang = std::atan2(g.u.z, g.u.x);
            g.h = L.halfWidth();
            legs.push_back(g);
        }
        if (legs.empty()) continue;
        std::sort(legs.begin(), legs.end(), [](const Leg& a, const Leg& b) { return a.ang < b.ang; });

        const int count = (int)legs.size();
        for (int i = 0; i < count; ++i) {
            const Leg& a = legs[(size_t)i];
            const Leg& b = legs[(size_t)((i + 1) % count)];
            Corner c;
            c.node = n; c.legA = a.link; c.legB = b.link;
            c.theta = b.ang - a.ang;
            if (c.theta <= 0.0f) c.theta += TWO_PI;

            if (count == 1) {                       // the end of a street
                c.cap = c.straight = true;
                c.theta = TWO_PI;
                c.capB = o + leftOf(a.u) * -a.h;
                c.capA = o + leftOf(a.u) * a.h;
                c.P = c.capA;
            } else if (std::fabs(c.theta - PI) < kStraight) {
                c.straight = true;
                c.P = o + leftOf(a.u) * ((a.h + b.h) * 0.5f);
                c.capA = o + leftOf(a.u) * a.h;
                c.capB = o + leftOf(b.u) * -b.h;
            } else {
                const float st = std::sin(c.theta), ct = std::cos(c.theta);
                const float s = (b.h + a.h * ct) / st;
                const float t = (a.h + b.h * ct) / st;
                c.P = o + leftOf(a.u) * a.h + a.u * s;
                c.convex = c.theta < PI;
                const float inner = c.convex ? c.theta : TWO_PI - c.theta;
                // A block corner is tight because people walk round it; the
                // outside of a bend is wide because cars do.
                c.R = c.convex ? 2.0f : 5.0f;
                c.T = c.R / std::tan(inner * 0.5f);
                c.C = c.P + normalize(a.u + b.u) * (c.R / std::sin(inner * 0.5f));
                c.ta = s + c.T;
                c.tb = t + c.T;
            }
            const int id = (int)m_corners.size();
            m_corners.push_back(c);
            m_leg[(size_t)(a.link * 2 + a.end)].left = id;
            m_leg[(size_t)(b.link * 2 + b.end)].right = id;
        }
    }

    for (int e = 0; e < 2; ++e) m_trim[e].assign((size_t)links, 0.0f);
    for (int li = 0; li < links; ++li) {
        for (int e = 0; e < 2; ++e) {
            const LegCorners& k = m_leg[(size_t)(li * 2 + e)];
            float t = 0.0f;
            if (k.left >= 0)  t = std::max(t, m_corners[(size_t)k.left].ta);
            if (k.right >= 0) t = std::max(t, m_corners[(size_t)k.right].tb);
            m_trim[e][(size_t)li] = t + 0.4f;
        }
        const float room = m_net->link(li).length - 0.5f;
        const float want = m_trim[0][(size_t)li] + m_trim[1][(size_t)li];
        if (want > room) {
            const float k = room / want;
            m_trim[0][(size_t)li] *= k;
            m_trim[1][(size_t)li] *= k;
        }
    }
}

// The kerb round a corner, walked with the block on the left: from leg B's
// tangent point to leg A's. `half` picks the first or second half of it (or -1
// for all), `offset` moves it toward the block.
std::vector<RoadsLayout::KerbPt> RoadsLayout::arc(const Corner& c, int half, float offset) const {
    std::vector<KerbPt> out;
    if (c.straight) return out;
    const RoadNode& N = m_net->node(c.node);
    const V2 o = flat(N.pos);
    (void)o;
    auto dirOf = [&](int link) {
        const RoadLink& L = m_net->link(link);
        return flat(L.dir) * (L.a == c.node ? 1.0f : -1.0f);
    };
    const V2 pb = c.P + dirOf(c.legB) * c.T, pa = c.P + dirOf(c.legA) * c.T;
    const float a0 = std::atan2(pb.z - c.C.z, pb.x - c.C.x);
    float sweep = std::atan2(pa.z - c.C.z, pa.x - c.C.x) - a0;
    while (sweep > PI) sweep -= TWO_PI;
    while (sweep < -PI) sweep += TWO_PI;
    const int steps = std::max(2, (int)std::ceil(std::fabs(sweep) / 0.14f)) & ~1;
    const int from = (half == 1) ? steps / 2 : 0, to = (half == 0) ? steps / 2 : steps;
    for (int i = from; i <= to; ++i) {
        const float a = a0 + sweep * (float)i / (float)steps;
        const V2 r(std::cos(a), std::sin(a));
        KerbPt k;
        k.arc = true;
        k.n = c.convex ? r * -1.0f : r;
        k.p = c.C + r * c.R + k.n * offset;
        // The ends are the tangent points themselves, not a cosine of them, so
        // the straight that follows starts on the same bits.
        if (offset == 0.0f && i == 0) k.p = pb;
        if (offset == 0.0f && i == steps) k.p = pa;
        out.push_back(k);
    }
    return out;
}

// ================================ edges ======================================
void RoadsLayout::buildEdges() {
    const int links = m_net->linkCount();
    m_edges.assign((size_t)links * 2, Edge());
    for (int li = 0; li < links; ++li) {
        const RoadLink& L = m_net->link(li);
        for (int end = 0; end < 2; ++end) {
            Edge& E = m_edges[(size_t)(li * 2 + end)];
            E.link = li;
            E.from = m_leg[(size_t)(li * 2 + end)].left;
            E.to   = m_leg[(size_t)(li * 2 + (1 - end))].right;
            if (E.from < 0 || E.to < 0) continue;
            const Corner& c0 = m_corners[(size_t)E.from];
            const Corner& c1 = m_corners[(size_t)E.to];
            E.e = flat(L.dir) * (end == 0 ? 1.0f : -1.0f);
            E.n = leftOf(E.e);
            const V2 base = flat(m_net->node(end == 0 ? L.a : L.b).pos) + E.n * L.halfWidth();
            const float x0 = c0.straight ? 0.0f : dot(c0.P - base, E.e);
            const V2 farP = flat(m_net->node(end == 0 ? L.b : L.a).pos) + E.n * L.halfWidth();
            const float x1 = c1.straight ? length(farP - base) : dot(c1.P - base, E.e);
            E.a = base + E.e * x0;
            E.len = x1 - x0;
            E.seed = hash2((uint32_t)li * 2u + (uint32_t)end, 0x51DEu);
            E.t0 = c0.T;
            E.t1 = c1.T;
            E.width = kSidewalk;
            E.m0 = c0.straight ? 0.0f : (c0.convex ? E.width / std::tan(c0.theta * 0.5f) : c0.T);
            E.m1 = c1.straight ? 0.0f : (c1.convex ? E.width / std::tan(c1.theta * 0.5f) : c1.T);
            if (E.m0 + E.m1 > E.len - 0.5f) {
                const float k = std::max(0.0f, E.len - 0.5f) / std::max(0.1f, E.m0 + E.m1);
                E.m0 *= k;
                E.m1 *= k;
            }
        }
    }
    for (Edge& E : m_edges) sampleEdge(E);

    // Where a crossing meets the kerb, the kerb comes down to it.
    for (int li = 0; li < links; ++li) {
        const RoadLink& L = m_net->link(li);
        for (int end = 0; end < 2; ++end) {
            const int node = (end == 0) ? L.a : L.b;
            if (m_net->node(node).legs < 2) continue;
            const V2 u = flat(L.dir) * (end == 0 ? 1.0f : -1.0f);
            const V2 mid = flat(m_net->node(node).pos) + u * (L.trim[end] + 0.25f);
            for (float side : { 1.0f, -1.0f }) {
                const V2 q = mid + leftOf(u) * (side * L.halfWidth());
                float best = 2.2f;
                Ramp r;
                for (const Edge& E : m_edges)
                    for (const KerbPt& k : E.pts) {
                        const float d = length(k.p - q);
                        if (d < best) { best = d; r.p = k.p; r.n = k.n; r.node = node; r.link = li; }
                    }
                if (best < 2.2f) m_ramps.push_back(r);
            }
        }
    }

    // Catch basins: one at the low end of a block face, clear of the ramps.
    for (size_t i = 0; i < m_edges.size(); ++i) {
        Edge& E = m_edges[i];
        if (E.from < 0) continue;
        uint32_t rng = hash2(E.seed, 77u);
        const float lo = std::max(E.t0, 0.0f) + 3.0f, hi = E.len - std::max(E.t1, 0.0f) - 4.2f;
        if (hi < lo) continue;
        for (int k = 0; k < 2; ++k) {
            if (k == 1 && rnd(rng) < 0.55f) continue;
            for (float off = 0.0f; off < 3.0f; off += 0.6f) {
                const float x = (k == 0) ? lo + off : hi - off;
                const V2 c = E.a + E.e * (x + 0.58f);
                if (nearRamp(c, 2.4f)) continue;
                m_inlets.push_back({ (int)i, x });
                break;
            }
        }
    }
    for (Edge& E : m_edges) sampleEdge(E);
}

bool RoadsLayout::nearRamp(const V2& p, float r) const {
    for (const Ramp& q : m_ramps)
        if (length(q.p - p) < r) return true;
    return false;
}

void RoadsLayout::sampleEdge(Edge& E) {
    E.pts.clear();
    if (E.from < 0 || E.len < 0.5f) return;
    const Corner& c0 = m_corners[(size_t)E.from];
    const Corner& c1 = m_corners[(size_t)E.to];

    std::vector<float> xs;
    const float x0 = E.t0, x1 = E.len - E.t1;
    const int n = std::max(1, (int)std::ceil((x1 - x0) / 1.5f));
    for (int i = 0; i <= n; ++i) xs.push_back(lerpf(x0, x1, (float)i / (float)n));
    auto add = [&](float x) { if (x > x0 + 0.02f && x < x1 - 0.02f) xs.push_back(x); };
    add(E.m0);
    add(E.len - E.m1);
    for (const Inlet& I : m_inlets) if (&m_edges[(size_t)I.edge] == &E) { add(I.x); add(I.x + 1.15f); }
    for (const Ramp& r : m_ramps) {
        const V2 d = r.p - E.a;
        if (std::fabs(dot(d, E.n)) > 0.5f) continue;
        for (float o : { -1.65f, -1.2f, -0.9f, -0.65f, 0.65f, 0.9f, 1.2f, 1.65f }) add(dot(d, E.e) + o);
    }
    std::sort(xs.begin(), xs.end());
    std::vector<float> ux;
    for (float x : xs) if (ux.empty() || x - ux.back() > 0.015f) ux.push_back(x);
    if (x1 - ux.back() > 1e-4f) ux.back() = x1;

    // First half of the kerb that belongs to this edge is the second half of the
    // corner it starts from; the last is the first half of the one it ends on.
    std::vector<KerbPt> head = arc(c0, 1, 0.0f), tail = arc(c1, 0, 0.0f);
    const V2 I0 = c0.straight || !c0.convex ? V2() : c0.P + normalize(c0.C - c0.P) * (E.width / std::sin(c0.theta * 0.5f));
    const V2 I1 = c1.straight || !c1.convex ? V2() : c1.P + normalize(c1.C - c1.P) * (E.width / std::sin(c1.theta * 0.5f));
    auto innerOf = [&](KerbPt& k) {
        k.x = dot(k.p - E.a, E.e);
        k.inner = k.p + k.n * E.width;
        if (!c0.straight && c0.convex && k.x < E.m0 + 1e-3f) k.inner = I0;
        if (!c1.straight && c1.convex && k.x > E.len - E.m1 - 1e-3f) k.inner = I1;
    };
    for (size_t i = 0; i + 1 < head.size(); ++i) { innerOf(head[i]); E.pts.push_back(head[i]); }
    for (float x : ux) {
        KerbPt k;
        k.p = E.a + E.e * x;
        k.n = E.n;
        innerOf(k);
        E.pts.push_back(k);
    }
    for (size_t i = 1; i < tail.size(); ++i) { innerOf(tail[i]); E.pts.push_back(tail[i]); }

    float s = 0.0f;
    for (size_t i = 0; i < E.pts.size(); ++i) {
        KerbPt& k = E.pts[i];
        if (i) s += length(k.p - E.pts[i - 1].p);
        k.s = s;
        float r = 0.0f;
        for (const Ramp& q : m_ramps) r = std::max(r, 1.0f - smooth(0.62f, 1.60f, length(q.p - k.p)));
        k.ramp = r;
        growBounds(k.p + k.n * 7.0f);
        growBounds(k.p);
    }
}

void RoadsLayout::traceLoops() {
    // Every corner has exactly one kerb leaving it - along leg A - so following
    // corners round gives the blocks.
    std::vector<int> out(m_corners.size(), -1);
    for (size_t i = 0; i < m_edges.size(); ++i)
        if (m_edges[i].from >= 0) out[(size_t)m_edges[i].from] = (int)i;

    int loops = 0;
    for (size_t i = 0; i < m_edges.size(); ++i) {
        if (m_edges[i].from < 0 || m_edges[i].loop >= 0) continue;
        std::vector<int> ring;
        int at = (int)i;
        while (at >= 0 && m_edges[(size_t)at].loop < 0) {
            m_edges[(size_t)at].loop = loops;
            ring.push_back(at);
            at = out[(size_t)m_edges[(size_t)at].to];
        }
        float area = 0.0f;
        V2 mid;
        for (size_t k = 0; k < ring.size(); ++k) {
            const V2 a = m_edges[(size_t)ring[k]].a, b = m_edges[(size_t)ring[(k + 1) % ring.size()]].a;
            area += cross(a, b) * 0.5f;
            mid = mid + a * (1.0f / (float)ring.size());
        }
        uint32_t rng = hash2((uint32_t)(int)(mid.x * 3.0f), (uint32_t)(int)(mid.z * 3.0f));
        int style = (rnd(rng) < 0.30f) ? 1 : 0;
        if (area > 0.0f)
            for (const RoadPaving& h : m_paving) {
                bool in = false;
                for (size_t k = 0; k < ring.size(); ++k) {
                    const V2 a = m_edges[(size_t)ring[k]].a, b = m_edges[(size_t)ring[(k + 1) % ring.size()]].a;
                    if ((a.z > h.inside.z) != (b.z > h.inside.z) &&
                        h.inside.x < (b.x - a.x) * (h.inside.z - a.z) / (b.z - a.z) + a.x) in = !in;
                }
                if (in) style = h.style;
            }
        for (int k : ring) {
            Edge& E = m_edges[(size_t)k];
            E.style = style;
            // One face of a block in six was relaid differently from the rest.
            if (style < 2 && rnd(rng) < 0.16f) E.style = 1 - style;
        }
        ++loops;
    }
}

// ============================== geometry =====================================
void RoadsLayout::emitEdge(const Edge& E) {
    if (E.pts.size() < 2) return;
    const float G = kGutter;
    const float Lm = std::max(0.5f, E.len - E.m0 - E.m1);
    const float slabs = std::max(1.0f, std::floor(Lm / 1.5f + 0.5f));
    auto slabU = [&](float x) {
        if (x < E.m0) return (x - E.m0) / 1.5f;
        if (x > E.len - E.m1) return slabs + (x - (E.len - E.m1)) / 1.5f;
        return (x - E.m0) / Lm * slabs;
    };
    const uint8_t seed = (uint8_t)(E.seed & 255u);

    auto vert = [&](const KerbPt& k, const V2& p, float y, const Vec3& nrm, RoadMat mat,
                    float u, float v, float d) -> uint32_t {
        RoadVertex q;
        q.pos = toVec3(p, y);
        q.nrm[0] = s8(nrm.x); q.nrm[1] = s8(nrm.y); q.nrm[2] = s8(nrm.z);
        const V2 t = k.arc ? leftOf(k.n) * -1.0f : E.e;
        q.tan[0] = s8(t.x); q.tan[1] = 0; q.tan[2] = s8(t.z);
        q.uv[0] = u; q.uv[1] = v;
        q.sd[0] = k.s; q.sd[1] = d;
        const float px = dot(p - E.a, E.e), pd = dot(p - E.a, E.n);
        q.slab[0] = slabU(px); q.slab[1] = pd / 1.5f;
        if (mat == RoadMat::Sidewalk) {
            q.uv[0] = px; q.uv[1] = pd;
            q.tan[0] = s8(E.e.x); q.tan[2] = s8(E.e.z);
        }
        q.mat[0] = (uint8_t)mat; q.mat[1] = (uint8_t)E.style; q.mat[2] = seed; q.mat[3] = k.arc ? 1 : 0;
        q.ramp = k.ramp;
        verts.push_back(q);
        return (uint32_t)verts.size() - 1;
    };
    auto tri = [&](uint32_t a, uint32_t b, uint32_t c, const Vec3& out) {
        const Vec3 e1 = verts[b].pos - verts[a].pos, e2 = verts[c].pos - verts[a].pos;
        const Vec3 g = cross(e1, e2);
        if (dot(g, g) < 1e-12f) return;
        idx.push_back(a);
        if (dot(g, out) >= 0.0f) { idx.push_back(b); idx.push_back(c); }
        else                     { idx.push_back(c); idx.push_back(b); }
    };
    auto quad = [&](uint32_t a0, uint32_t a1, uint32_t b0, uint32_t b1, const Vec3& out) {
        tri(a0, a1, b1, out);
        tri(a0, b1, b0, out);
    };
    const Vec3 up(0, 1, 0);

    // The gutter profile: flat at the wheel side, steepest at the kerb.
    const int kGut = 6;
    const float go[kGut] = { -0.80f, -0.75f, -0.52f, -0.30f, -0.13f, 0.004f };
    auto fall = [&](float o, float ramp) {
        const float depth = lerpf(kFall, 0.016f, ramp);
        const float t = saturate((G + o) / G);
        return kRoadY - depth * std::pow(t, 1.35f);
    };

    struct Row { uint32_t g[kGut]; uint32_t f[4]; uint32_t t[2]; uint32_t w[2]; uint32_t s[2]; };
    std::vector<Row> rows(E.pts.size());
    for (size_t i = 0; i < E.pts.size(); ++i) {
        const KerbPt& k = E.pts[i];
        Row& r = rows[i];
        const Vec3 n3 = toVec3(k.n, 0.0f);
        for (int j = 0; j < kGut; ++j) {
            const float o = go[j];
            const float y = (j == 0) ? kRoadY - 0.006f : fall(o, k.ramp);
            const float dy = (fall(std::min(o + 0.02f, 0.0f), k.ramp) - fall(o - 0.02f, k.ramp)) / 0.04f;
            const Vec3 nn = normalize(up - n3 * dy);
            const V2 p = k.p + k.n * o;
            r.g[j] = vert(k, p, y, nn, RoadMat::Gutter, p.x, p.z, o);
        }
        const float y0 = fall(0.0f, k.ramp) - 0.004f;
        const Vec3 face = normalize(n3 * -1.0f + up * 0.10f), nose = normalize(n3 * -0.75f + up);
        r.f[0] = vert(k, k.p, y0, face, RoadMat::Kerb, k.s, 0.0f, 0.0f);
        r.f[1] = vert(k, k.p + k.n * 0.009f, kKerbTop - 0.016f, face, RoadMat::Kerb, k.s, kKerbTop - 0.016f - y0, 0.009f);
        r.f[2] = vert(k, k.p + k.n * 0.016f, kKerbTop - 0.004f, nose, RoadMat::Kerb, k.s, kKerbTop - 0.004f - y0, 0.016f);
        r.f[3] = vert(k, k.p + k.n * 0.034f, kKerbTop, up, RoadMat::Kerb, k.s, kKerbTop - y0 + 0.018f, 0.034f);
        r.t[0] = r.f[3];
        r.t[1] = vert(k, k.p + k.n * kKerbWide, kKerbTop, up, RoadMat::Kerb, k.s, kKerbTop - y0 + 0.15f, kKerbWide);
        r.w[0] = vert(k, k.p + k.n * kKerbWide, kWalkY, up, RoadMat::Sidewalk, 0, 0, kKerbWide);
        r.w[1] = vert(k, k.inner, kWalkY, up, RoadMat::Sidewalk, 0, 0, E.width);
        const V2 so = normalize(k.inner - k.p);
        r.s[0] = vert(k, k.inner, kWalkY, toVec3(so, 0.4f), RoadMat::Pit, k.s, 0.0f, E.width);
        r.s[1] = vert(k, k.inner + so * 0.02f, -0.06f, toVec3(so, 0.2f), RoadMat::Pit, k.s, 0.07f, E.width);
    }

    auto inletAt = [&](float xa, float xb) {
        const float m = (xa + xb) * 0.5f;
        for (const Inlet& I : m_inlets)
            if (&m_edges[(size_t)I.edge] == &E && m > I.x && m < I.x + 1.15f) return true;
        return false;
    };
    for (size_t i = 0; i + 1 < E.pts.size(); ++i) {
        const Row& a = rows[i];
        const Row& b = rows[i + 1];
        const Vec3 n3 = toVec3(E.pts[i].n, 0.0f);
        for (int j = 0; j + 1 < kGut; ++j) quad(a.g[j], a.g[j + 1], b.g[j], b.g[j + 1], up);
        const bool inlet = !E.pts[i].arc && !E.pts[i + 1].arc && inletAt(E.pts[i].x, E.pts[i + 1].x);
        if (!inlet) {
            for (int j = 0; j < 3; ++j) quad(a.f[j], a.f[j + 1], b.f[j], b.f[j + 1], n3 * -1.0f + up * 0.3f);
            quad(a.t[0], a.t[1], b.t[0], b.t[1], up);
        }
        quad(a.w[0], a.w[1], b.w[0], b.w[1], up);
        quad(a.s[0], a.s[1], b.s[0], b.s[1], n3);
    }

    // Catch basin mouths: an iron hood over a dark throat, let into the kerb.
    for (const Inlet& I : m_inlets) {
        if (&m_edges[(size_t)I.edge] != &E) continue;
        KerbPt ka, kb;
        for (const KerbPt& k : E.pts) { if (std::fabs(k.x - I.x) < 0.02f) ka = k; if (std::fabs(k.x - I.x - 1.15f) < 0.02f) kb = k; }
        if (kb.x <= ka.x) continue;
        const Vec3 n3 = toVec3(E.n, 0.0f), e3 = toVec3(E.e, 0.0f);
        auto P = [&](const KerbPt& k, float o) { return k.p + E.n * o; };
        auto strip = [&](float o0, float y0, float o1, float y1, const Vec3& nn, RoadMat m, float v0, float v1, float inset) {
            KerbPt a = ka, b = kb;
            a.p = a.p + E.e * inset; a.x += inset; a.s += inset;
            b.p = b.p - E.e * inset; b.x -= inset; b.s -= inset;
            const uint32_t q0 = vert(a, P(a, o0), y0, nn, m, 0.0f, v0, o0), q1 = vert(a, P(a, o1), y1, nn, m, 0.0f, v1, o1);
            const uint32_t q2 = vert(b, P(b, o0), y0, nn, m, 1.15f, v0, o0), q3 = vert(b, P(b, o1), y1, nn, m, 1.15f, v1, o1);
            quad(q0, q1, q2, q3, nn);
        };
        const float gy = fall(0.0f, 0.0f);
        // hood: lip, top plate
        strip(-0.004f, kKerbTop - 0.034f, -0.004f, kKerbTop - 0.006f, n3 * -1.0f, RoadMat::Iron, 0.0f, 0.028f, 0.0f);
        strip(-0.004f, kKerbTop - 0.006f, 0.004f, kKerbTop + 0.002f, normalize(up - n3), RoadMat::Iron, 0.028f, 0.040f, 0.0f);
        strip(0.004f, kKerbTop + 0.002f, 0.30f, kKerbTop + 0.002f, up, RoadMat::Iron, 0.040f, 0.336f, 0.0f);
        strip(0.30f, kKerbTop + 0.002f, 0.30f, kWalkY - 0.01f, n3, RoadMat::Iron, 0.336f, 0.35f, 0.0f);
        // throat: floor, back, sides
        strip(0.0f, gy - 0.004f, 0.24f, gy - 0.10f, normalize(up - n3 * 0.4f), RoadMat::Pit, 0.0f, 0.26f, 0.0f);
        strip(0.24f, gy - 0.10f, 0.24f, kKerbTop - 0.02f, n3 * -1.0f, RoadMat::Pit, 0.26f, 0.45f, 0.0f);
        for (int side = 0; side < 2; ++side) {
            const KerbPt& k = side ? kb : ka;
            const Vec3 nn = e3 * (side ? -1.0f : 1.0f);
            const uint32_t q0 = vert(k, P(k, 0.0f), gy - 0.004f, nn, RoadMat::Kerb, k.s, 0.0f, 0.0f);
            const uint32_t q1 = vert(k, P(k, 0.0f), kKerbTop, nn, RoadMat::Kerb, k.s, 0.12f, 0.0f);
            const uint32_t q2 = vert(k, P(k, 0.24f), gy - 0.10f, nn, RoadMat::Pit, k.s, 0.0f, 0.24f);
            const uint32_t q3 = vert(k, P(k, 0.24f), kKerbTop, nn, RoadMat::Pit, k.s, 0.12f, 0.24f);
            quad(q0, q1, q2, q3, nn);
            // the hood's own ends
            const uint32_t h0 = vert(k, P(k, -0.004f), kKerbTop - 0.034f, nn * -1.0f, RoadMat::Iron, 0.0f, 0.0f, 0.0f);
            const uint32_t h1 = vert(k, P(k, -0.004f), kKerbTop + 0.0f, nn * -1.0f, RoadMat::Iron, 0.0f, 0.03f, 0.0f);
            const uint32_t h2 = vert(k, P(k, 0.30f), kKerbTop - 0.034f, nn * -1.0f, RoadMat::Iron, 0.3f, 0.0f, 0.3f);
            const uint32_t h3 = vert(k, P(k, 0.30f), kKerbTop + 0.002f, nn * -1.0f, RoadMat::Iron, 0.3f, 0.03f, 0.3f);
            quad(h0, h1, h2, h3, nn * -1.0f);
        }
        // two bars across the mouth
        for (float f : { 0.36f, 0.68f }) {
            const V2 c = ka.p + E.e * (1.15f * f);
            KerbPt k = ka;
            const float w = 0.012f;
            const uint32_t b0 = vert(k, c - E.e * w + E.n * -0.002f, gy - 0.004f, n3 * -1.0f, RoadMat::Iron, 0.0f, 0.0f, 0.0f);
            const uint32_t b1 = vert(k, c + E.e * w + E.n * -0.002f, gy - 0.004f, n3 * -1.0f, RoadMat::Iron, 0.024f, 0.0f, 0.0f);
            const uint32_t b2 = vert(k, c - E.e * w + E.n * -0.002f, kKerbTop - 0.03f, n3 * -1.0f, RoadMat::Iron, 0.0f, 0.1f, 0.0f);
            const uint32_t b3 = vert(k, c + E.e * w + E.n * -0.002f, kKerbTop - 0.03f, n3 * -1.0f, RoadMat::Iron, 0.024f, 0.1f, 0.0f);
            quad(b0, b2, b1, b3, n3 * -1.0f);
        }
    }
}

void RoadsLayout::emitRoad() {
    auto vert = [&](const V2& p) -> uint32_t {
        RoadVertex q;
        q.pos = toVec3(p, kRoadY);
        q.uv[0] = p.x; q.uv[1] = p.z;
        q.sd[0] = 0.0f; q.sd[1] = -2.5f;
        q.mat[0] = (uint8_t)RoadMat::Asphalt;
        verts.push_back(q);
        return (uint32_t)verts.size() - 1;
    };
    auto tri = [&](uint32_t a, uint32_t b, uint32_t c) {
        const Vec3 g = cross(verts[b].pos - verts[a].pos, verts[c].pos - verts[a].pos);
        idx.push_back(a);
        if (g.y >= 0.0f) { idx.push_back(b); idx.push_back(c); } else { idx.push_back(c); idx.push_back(b); }
    };

    for (int li = 0; li < m_net->linkCount(); ++li) {
        const RoadLink& L = m_net->link(li);
        const V2 a = flat(m_net->node(L.a).pos), d = flat(L.dir), r = flat(L.right);
        const float h = L.halfWidth() - kGutter;
        const float x0 = m_trim[0][(size_t)li], x1 = L.length - m_trim[1][(size_t)li];
        if (x1 <= x0) continue;
        const int n = std::max(1, (int)((x1 - x0) / 12.0f));
        uint32_t p0 = vert(a + d * x0 - r * h), p1 = vert(a + d * x0 + r * h);
        for (int i = 1; i <= n; ++i) {
            const float x = lerpf(x0, x1, (float)i / (float)n);
            const uint32_t q0 = vert(a + d * x - r * h), q1 = vert(a + d * x + r * h);
            tri(p0, p1, q1);
            tri(p0, q1, q0);
            p0 = q0; p1 = q1;
        }
    }

    // Junctions: a fan from the node over its leg mouths and corner curves.
    for (int n = 0; n < m_net->nodeCount(); ++n) {
        const RoadNode& N = m_net->node(n);
        if (N.legs == 0) continue;
        const V2 o = flat(N.pos);
        struct Leg { int link, end; V2 u; float ang; };
        std::vector<Leg> legs;
        for (int k = 0; k < N.legs; ++k) {
            Leg g;
            g.link = N.leg[k];
            g.end = (m_net->link(g.link).a == n) ? 0 : 1;
            g.u = flat(m_net->link(g.link).dir) * (g.end == 0 ? 1.0f : -1.0f);
            g.ang = std::atan2(g.u.z, g.u.x);
            legs.push_back(g);
        }
        std::sort(legs.begin(), legs.end(), [](const Leg& a, const Leg& b) { return a.ang < b.ang; });
        std::vector<V2> ring;
        for (const Leg& g : legs) {
            const float h = m_net->link(g.link).halfWidth() - kGutter;
            const float vt = m_trim[g.end][(size_t)g.link];
            ring.push_back(o + g.u * vt - leftOf(g.u) * h);
            ring.push_back(o + g.u * vt + leftOf(g.u) * h);
            const int ci = m_leg[(size_t)(g.link * 2 + g.end)].left;
            if (ci < 0) continue;
            const Corner& c = m_corners[(size_t)ci];
            if (c.cap) { ring.push_back(c.capA); ring.push_back(c.capB); continue; }
            std::vector<KerbPt> pts = arc(c, -1, -kGutter);
            for (size_t k = pts.size(); k-- > 0;) ring.push_back(pts[k].p);
        }
        const uint32_t c = vert(o);
        uint32_t first = vert(ring[0]), prev = first;
        for (size_t i = 1; i <= ring.size(); ++i) {
            const uint32_t q = (i == ring.size()) ? first : vert(ring[i]);
            tri(c, prev, q);
            prev = q;
        }
        growBounds(o);
    }
}

// =============================== decals ======================================
RoadDecal& RoadsLayout::mark(RoadMark k, uint32_t mask, const V2& c, const V2& u, float hu, float hv, uint32_t seed) {
    RoadDecal d;
    d.x = c.x; d.z = c.z;
    const V2 nu = normalize(u);
    d.dx = nu.x; d.dz = nu.z;
    d.hu = hu; d.hv = hv;
    d.kind = (uint32_t)k | (mask << 8);
    d.seed = seed & 0xffffu;
    decals.push_back(d);
    return decals.back();
}

std::vector<V2> RoadsLayout::wander(const V2& a, const V2& b, float amp, float step, uint32_t& rng) const {
    std::vector<V2> out;
    const float len = length(b - a);
    const int n = std::max(2, (int)(len / step));
    const V2 d = normalize(b - a), side = leftOf(d);
    float off = 0.0f, vel = 0.0f;
    for (int i = 0; i <= n; ++i) {
        const float t = (float)i / (float)n;
        vel = vel * 0.55f + rnd(rng, -1.0f, 1.0f) * amp * 0.6f;
        off = (off + vel) * 0.90f;
        const float jog = rnd(rng, -0.18f, 0.18f) * step;
        out.push_back(a + d * clampf(len * t + ((i > 0 && i < n) ? jog : 0.0f), 0.0f, len) + side * off);
    }
    return out;
}

void RoadsLayout::polyline(RoadMark k, uint32_t mask, const std::vector<V2>& pts, float reach,
                           float p0, float p1, float p2, uint32_t seed) {
    for (size_t i = 0; i + 1 < pts.size(); ++i) {
        const V2 d = pts[i + 1] - pts[i];
        const float l = length(d);
        if (l < 1e-3f) continue;
        RoadDecal& q = mark(k, mask, (pts[i] + pts[i + 1]) * 0.5f, d, l * 0.5f + reach, reach, seed);
        q.p[0] = p0; q.p[1] = p1; q.p[2] = p2; q.p[3] = l * 0.5f;
    }
}

void RoadsLayout::markRoads() {
    for (int li = 0; li < m_net->linkCount(); ++li) {
        const RoadLink& L = m_net->link(li);
        uint32_t rng = hash2((uint32_t)li, 0xA5F0u);
        const V2 a = flat(m_net->node(L.a).pos), d = flat(L.dir), r = flat(L.right);
        const float h = L.halfWidth();
        auto at = [&](float x, float lat) { return a + d * x + r * lat; };

        float bandOut[2], stopAt[2];
        const float wearBase = rnd(rng, 0.30f, 0.66f);
        for (int e = 0; e < 2; ++e) {
            const int node = (e == 0) ? L.a : L.b;
            const RoadNode& N = m_net->node(node);
            const float t = L.trim[e];
            bandOut[e] = stopAt[e] = t + 0.2f;
            if (N.legs < 2) continue;
            const LegCorners& k = m_leg[(size_t)(li * 2 + e)];
            const Corner& cl = m_corners[(size_t)k.left];
            const Corner& cr = m_corners[(size_t)k.right];
            const float mouth = std::max(cl.straight ? 0.0f : cl.ta - cl.T, cr.straight ? 0.0f : cr.tb - cr.T);
            if (N.legs == 2 && t < 1.0f) continue;         // a joint in one road
            float out, in;
            if (t - mouth > 1.5f) { out = t + 0.5f; in = t - 2.1f; stopAt[e] = out + 0.30f; }
            else                  { out = t + 0.95f; in = std::max(t - 0.75f, mouth - 0.55f); if (in > out - 1.4f) in = out - 1.4f; stopAt[e] = out + 0.50f; }
            bandOut[e] = out;
            const float sgn = (e == 0) ? 1.0f : -1.0f;
            auto fromNode = [&](float q) { return (e == 0) ? q : L.length - q; };

            const bool ladder = N.signalled || rnd(rng) < 0.6f;
            const float wear = clampf(wearBase + rnd(rng, -0.18f, 0.22f), 0.12f, 0.85f);
            const float reach = h - 0.42f, mid = (in + out) * 0.5f, half = (out - in) * 0.5f;
            if (ladder) {
                const float pitch = 0.95f;
                const int bars = (int)std::floor(2.0f * reach / pitch);
                const float start = -0.5f * (float)(bars - 1) * pitch;
                for (int i = 0; i < bars; ++i) {
                    const float lat = start + (float)i * pitch;
                    RoadDecal& q = mark(RoadMark::Paint, kOnRoad, at(fromNode(mid), lat), d, half, 0.20f, next(rng));
                    q.p[0] = 0; q.p[1] = clampf(wear + rnd(rng, -0.10f, 0.10f), 0.05f, 0.95f);
                }
            }
            if (!ladder || rnd(rng) < 0.5f) {
                for (float q : { in + 0.10f, out - 0.10f }) {
                    RoadDecal& m = mark(RoadMark::Paint, kOnRoad, at(fromNode(q), 0.0f), r, h - 0.25f, 0.13f, next(rng));
                    m.p[0] = 0; m.p[1] = wear;
                }
            }
            // Stop line across the lanes that arrive here.
            if (N.legs >= 3) {
                const int inDir = (e == 0) ? 1 : 0;
                const int lanes = L.lanes[inDir];
                if (lanes > 0) {
                    const float side = (inDir == 0) ? 1.0f : -1.0f;
                    const float w = (float)lanes * L.laneWidth;
                    RoadDecal& m = mark(RoadMark::Paint, kOnRoad, at(fromNode(stopAt[e] + 0.17f), side * (w * 0.5f + 0.02f)), r, w * 0.5f - 0.32f, 0.17f, next(rng));
                    m.p[0] = 0; m.p[1] = clampf(wear + 0.05f, 0.0f, 0.9f);
                    // Arrows, where there is a choice of lane.
                    const V2 fwd = d * (inDir == 0 ? 1.0f : -1.0f);
                    if (lanes >= 2) {
                        bool left = false, right = false, ahead = false;
                        const LaneRef in0{ li, inDir, 0 };
                        for (int g = 0; g < N.legs; ++g) {
                            if (N.leg[g] == li) continue;
                            const RoadLink& O = m_net->link(N.leg[g]);
                            const int od = (O.a == node) ? 0 : 1;
                            if (O.lanes[od] <= 0) continue;
                            const int turn = m_net->turnSign(in0, LaneRef{ N.leg[g], od, 0 });
                            if (turn < 0) left = true; else if (turn > 0) right = true; else ahead = true;
                        }
                        for (int i = 0; i < lanes; ++i) {
                            const float lat = side * ((0.5f + (float)i) * L.laneWidth);
                            const bool outer = (i == lanes - 1);
                            float cell = 0.0f, mirror = 1.0f;
                            if (i == 0 && left)        { cell = ahead ? 2.0f : 1.0f; mirror = -1.0f; }
                            else if (outer && right)   { cell = ahead ? 2.0f : 1.0f; }
                            else if (!ahead)           continue;
                            for (float dist : { 6.0f, 21.0f }) {
                                if (stopAt[e] + dist > L.length * 0.5f - 3.0f) continue;
                                RoadDecal& s = mark(RoadMark::Symbol, kOnRoad, at(fromNode(stopAt[e] + dist), lat), leftOf(fwd) * -1.0f, 0.64f, 1.60f, next(rng));
                                s.p[0] = cell; s.p[1] = clampf(wear + rnd(rng, -0.05f, 0.15f), 0.1f, 0.85f); s.p[2] = mirror; s.p[3] = 0;
                            }
                        }
                    } else if (!N.signalled && rnd(rng) < 0.5f && L.length > 50.0f) {
                        RoadDecal& s = mark(RoadMark::Symbol, kOnRoad, at(fromNode(stopAt[e] + 3.2f), side * 0.5f * L.laneWidth), leftOf(fwd) * -1.0f, 0.64f, 1.35f, next(rng));
                        s.p[0] = 4; s.p[1] = clampf(wear + 0.1f, 0.2f, 0.85f); s.p[2] = 1.0f; s.p[3] = 0;
                    }
                }
            }
            (void)sgn;
        }

        // ---- lines along the road ------------------------------------------
        const float x0 = std::max(bandOut[0], stopAt[0] - 0.1f) + 0.15f, x1 = L.length - std::max(bandOut[1], stopAt[1] - 0.1f) - 0.15f;
        auto run = [&](float from, float to, float lat, float hw, float colour, float w0, float segLen) {
            for (float x = from; x < to - 0.05f; x += segLen) {
                const float e = std::min(x + segLen, to);
                RoadDecal& m = mark(RoadMark::Paint, kOnRoad, at((x + e) * 0.5f, lat), d, (e - x) * 0.5f + 0.005f, hw, next(rng));
                m.p[0] = colour; m.p[1] = clampf(w0 + rnd(rng, -0.12f, 0.12f), 0.05f, 0.9f);
            }
        };
        if (L.lanes[0] > 0 && L.lanes[1] > 0 && x1 > x0) {
            const float w = clampf(wearBase - 0.05f, 0.1f, 0.8f);
            run(x0, x1, 0.105f, 0.055f, 1.0f, w, 6.5f);
            run(x0, x1, -0.105f, 0.055f, 1.0f, w, 6.5f);
        }
        for (int dir = 0; dir < 2; ++dir) {
            const float side = (dir == 0) ? 1.0f : -1.0f;
            for (int i = 0; i + 1 < L.lanes[dir]; ++i) {
                const float lat = side * (float)(i + 1) * L.laneWidth;
                // Solid over the last stretch before the stop line, dashed elsewhere.
                const bool arriveAtB = (dir == 0);
                float s0 = x0, s1 = x1;
                const float solid = std::min(14.0f, (x1 - x0) * 0.3f);
                if (arriveAtB) { run(x1 - solid, x1, lat, 0.05f, 0.0f, wearBase, 5.0f); s1 = x1 - solid - 2.0f; }
                else           { run(x0, x0 + solid, lat, 0.05f, 0.0f, wearBase, 5.0f); s0 = x0 + solid + 2.0f; }
                for (float x = s0; x + 3.0f < s1; x += 7.5f) {
                    RoadDecal& m = mark(RoadMark::Paint, kOnRoad, at(x + 1.5f, lat), d, 1.5f, 0.055f, next(rng));
                    m.p[0] = 0; m.p[1] = clampf(wearBase + rnd(rng, -0.15f, 0.2f), 0.05f, 0.92f);
                }
            }
            if (L.laneCount() >= 4) run(x0 + 2.0f, x1 - 2.0f, side * (h - 0.90f), 0.05f, 0.0f, clampf(wearBase + 0.12f, 0.0f, 0.85f), 7.0f);
        }

        // ---- what has been dug up ------------------------------------------
        const float lo = m_trim[0][(size_t)li] + 1.0f, hi = L.length - m_trim[1][(size_t)li] - 1.0f;
        if (hi - lo > 6.0f) {
            const float span = hi - lo;
            const int cuts = (int)(span / 18.0f + rnd(rng) * 2.0f);
            for (int i = 0; i < cuts; ++i) {
                const float x = rnd(rng, lo + 2.0f, hi - 2.0f);
                const bool trench = rnd(rng) < 0.55f;
                const float hu = trench ? rnd(rng, 1.8f, 5.5f) : rnd(rng, 0.5f, 1.3f);
                const float hv = trench ? rnd(rng, 0.38f, 0.62f) : rnd(rng, 0.45f, 1.1f);
                const bool across = trench && rnd(rng) < 0.25f;
                const float lat = rnd(rng, -(h - 1.4f), h - 1.4f);
                RoadDecal& m = mark(RoadMark::Patch, kOnRoad, at(clampf(x, lo + hu, hi - hu), across ? 0.0f : lat),
                                    (across ? r : d) + (across ? d : r) * rnd(rng, -0.02f, 0.02f),
                                    across ? h - 1.0f : hu, hv, next(rng));
                m.p[0] = rnd(rng) < 0.6f ? rnd(rng, 0.0f, 0.22f) : rnd(rng, 0.35f, 0.6f);
                m.p[1] = rnd(rng, 0.86f, 1.10f);
                m.p[2] = rnd(rng) < 0.6f ? rnd(rng, 0.03f, 0.055f) : 0.0f;
                m.p[3] = rnd(rng, -0.006f, 0.003f);
            }
            // Cracks. Across the road first: every few metres, kerb to kerb.
            for (float x = lo + rnd(rng, 1.0f, 6.0f); x < hi; x += rnd(rng, 5.5f, 13.0f)) {
                const bool full = rnd(rng) < 0.55f;
                const float l0 = full ? -(h - 0.3f) : rnd(rng, -(h - 0.4f), 0.0f);
                const float l1 = full ? (h - 0.3f) : rnd(rng, 0.4f, h - 0.4f);
                const std::vector<V2> pts = wander(at(x, l0), at(x + rnd(rng, -0.8f, 0.8f), l1), 0.16f, 0.55f, rng);
                const uint32_t seed = next(rng);
                polyline(RoadMark::Crack, kOnRoad, pts, 0.10f, rnd(rng, 0.0016f, 0.0048f), rnd(rng, 0.004f, 0.009f), rnd(rng, 0.5f, 1.0f), seed);
                if (rnd(rng) < 0.5f) polyline(RoadMark::Tar, kOnRoad, pts, 0.14f, rnd(rng, 0.030f, 0.052f), 0.5f, 0.0f, seed);
            }
            // Then along it, down the joints between paver passes.
            std::vector<float> joints;
            joints.push_back(0.35f * signf(rnd(rng) - 0.5f));
            for (int dir = 0; dir < 2; ++dir)
                for (int i = 0; i + 1 < L.lanes[dir]; ++i) joints.push_back((dir == 0 ? 1.0f : -1.0f) * ((float)(i + 1) * L.laneWidth + rnd(rng, -0.3f, 0.3f)));
            joints.push_back((h - rnd(rng, 1.1f, 2.0f)) * signf(rnd(rng) - 0.5f));
            for (float lat : joints) {
                float x = lo + rnd(rng, 0.0f, 8.0f);
                while (x < hi - 3.0f) {
                    const float e = std::min(hi, x + rnd(rng, 5.0f, 22.0f));
                    const std::vector<V2> pts = wander(at(x, lat), at(e, lat + rnd(rng, -0.2f, 0.2f)), 0.10f, 0.75f, rng);
                    const uint32_t seed = next(rng);
                    polyline(RoadMark::Crack, kOnRoad, pts, 0.10f, rnd(rng, 0.0014f, 0.0040f), 0.006f, rnd(rng, 0.3f, 1.0f), seed);
                    if (rnd(rng) < 0.42f) polyline(RoadMark::Tar, kOnRoad, pts, 0.14f, rnd(rng, 0.030f, 0.050f), 0.5f, 0.0f, seed);
                    x = e + rnd(rng, 2.0f, 16.0f);
                }
            }
            const int blobs = (int)(span / 22.0f + rnd(rng));
            for (int i = 0; i < blobs; ++i) {
                const float lat = (h - rnd(rng, 0.9f, 1.8f)) * signf(rnd(rng) - 0.5f);
                RoadDecal& m = mark(RoadMark::Craze, kOnRoad, at(rnd(rng, lo, hi), lat), d, rnd(rng, 0.8f, 2.4f), rnd(rng, 0.5f, 1.0f), next(rng));
                m.p[0] = rnd(rng, 0.6f, 1.0f);
            }
            // ---- iron -------------------------------------------------------
            float x = lo + rnd(rng, 2.0f, 10.0f);
            while (x < hi - 1.0f) {
                const int lane = (int)(rnd(rng) * (float)L.laneCount());
                const float lat = -h + ((float)lane + 0.5f) * L.laneWidth + rnd(rng, -0.35f, 0.35f);
                RoadDecal& m = mark(RoadMark::Cover, kOnRoad, at(x, lat), V2(std::cos(x * 7.1f), std::sin(x * 7.1f)), 0.62f, 0.62f, next(rng));
                m.p[0] = (float)(rnd(rng) < 0.6f ? LManholeA : LManholeB);
                m.p[1] = 0.384f;                                   // cover radius
                m.p[2] = rnd(rng) < 0.6f ? rnd(rng, 0.46f, 0.58f) : 0.0f;   // asphalt collar
                m.p[3] = 0.80f;                                    // texture spans
                x += rnd(rng, 16.0f, 30.0f);
            }
            const int caps = (int)(span / 14.0f);
            for (int i = 0; i < caps; ++i) {
                const float lat = (h - rnd(rng, 0.95f, 2.4f)) * signf(rnd(rng) - 0.5f);
                RoadDecal& m = mark(RoadMark::Plate, kOnRoad, at(rnd(rng, lo, hi), lat), d, 0.16f, 0.16f, next(rng));
                const int q = (int)(rnd(rng) * 3.99f);
                m.p[0] = (float)LValves; m.p[1] = 10.0f + (float)q; m.p[2] = (q == 2) ? 0.118f : (q == 3 ? 0.052f : 0.125f); m.p[3] = (q == 2) ? 0.088f : -1.0f;
                if (rnd(rng) < 0.35f) {                            // sprayed locate marks
                    RoadDecal& s = mark(RoadMark::Symbol, kOnRoad, at(rnd(rng, lo, hi), lat * 0.9f), V2(std::cos(lat * 9.0f), std::sin(lat * 9.0f)), 0.52f, 1.0f, next(rng));
                    s.p[0] = 7; s.p[1] = rnd(rng, 0.45f, 0.8f); s.p[2] = 1.0f; s.p[3] = 3.0f + std::floor(rnd(rng) * 2.99f);
                }
            }
        }

        // ---- what traffic leaves behind --------------------------------------
        for (int dir = 0; dir < 2; ++dir)
            for (int i = 0; i < L.lanes[dir]; ++i) {
                const LaneRef lane{ li, dir, i };
                const float len = m_net->laneLength(lane);
                const V2 fwd = flat(m_net->laneDir(lane)), rt = flat(m_net->laneRight(lane));
                const int drips = 3 + (int)(rnd(rng) * 5.0f);
                for (int q = 0; q < drips; ++q) {
                    const float back = 1.2f + 11.0f * rnd(rng) * rnd(rng);
                    if (back > len - 1.0f) continue;
                    const V2 c = flat(m_net->lanePoint(lane, len - back)) + rt * rnd(rng, -0.32f, 0.32f);
                    const float s = rnd(rng, 0.06f, 0.30f);
                    RoadDecal& m = mark(RoadMark::Stain, kOnRoad, c, fwd, s * rnd(rng, 1.0f, 1.9f), s, next(rng));
                    m.p[0] = rnd(rng, 0.35f, 0.95f); m.p[1] = 0.0f;
                }
                if (rnd(rng) < 0.45f && len > 14.0f) {             // a hard stop
                    const float sl = rnd(rng, 2.5f, 8.0f), back = rnd(rng, 0.5f, 3.0f), drift = rnd(rng, -0.04f, 0.04f);
                    for (float w : { -0.77f, 0.77f }) {
                        RoadDecal& m = mark(RoadMark::Skid, kOnRoad, flat(m_net->lanePoint(lane, len - back - sl * 0.5f)) + rt * w, fwd + rt * drift, sl * 0.5f, 0.15f, next(rng));
                        m.p[0] = rnd(rng, 0.35f, 0.8f); m.p[1] = rnd(rng, 0.085f, 0.11f);
                    }
                }
            }
    }

    // ---- inside the junctions ----------------------------------------------
    for (int n = 0; n < m_net->nodeCount(); ++n) {
        const RoadNode& N = m_net->node(n);
        if (N.legs < 3) continue;
        uint32_t rng = hash2((uint32_t)n, 0x70B1u);
        const V2 o = flat(N.pos);
        const float R = std::max(3.0f, N.radius);
        {
            const float a = rnd(rng) * TWO_PI, q = rnd(rng, 0.0f, R * 0.4f);
            RoadDecal& m = mark(RoadMark::Cover, kOnRoad, o + V2(std::cos(a), std::sin(a)) * q, V2(std::cos(a * 3), std::sin(a * 3)), 0.62f, 0.62f, next(rng));
            m.p[0] = (float)LManholeA; m.p[1] = 0.384f; m.p[2] = 0.52f; m.p[3] = 0.80f;
        }
        for (int i = 0; i < 3; ++i) {
            const float a = rnd(rng) * TWO_PI, b = a + rnd(rng, 2.2f, 4.0f);
            const std::vector<V2> pts = wander(o + V2(std::cos(a), std::sin(a)) * (R * 0.92f), o + V2(std::cos(b), std::sin(b)) * (R * rnd(rng, 0.3f, 0.92f)), 0.22f, 0.6f, rng);
            const uint32_t seed = next(rng);
            polyline(RoadMark::Crack, kOnRoad, pts, 0.10f, rnd(rng, 0.0018f, 0.0042f), 0.007f, rnd(rng, 0.5f, 1.0f), seed);
            if (rnd(rng) < 0.55f) polyline(RoadMark::Tar, kOnRoad, pts, 0.14f, rnd(rng, 0.032f, 0.052f), 0.5f, 0.0f, seed);
        }
        {
            RoadDecal& m = mark(RoadMark::Patch, kOnRoad, o + V2(rnd(rng, -0.4f, 0.4f), rnd(rng, -0.4f, 0.4f)) * R, V2(1.0f, rnd(rng, -0.03f, 0.03f)), rnd(rng, 0.6f, 1.6f), rnd(rng, 0.5f, 1.2f), next(rng));
            m.p[0] = rnd(rng, 0.0f, 0.3f); m.p[1] = rnd(rng, 0.9f, 1.05f); m.p[2] = 0.045f; m.p[3] = -0.004f;
        }
        // Rubber on the turns people take too fast.
        for (int k = 0; k < N.legs; ++k) {
            const RoadLink& L = m_net->link(N.leg[k]);
            const int inDir = (L.b == n) ? 0 : 1;
            if (L.lanes[inDir] <= 0 || rnd(rng) < 0.4f) continue;
            const LaneRef in{ N.leg[k], inDir, L.lanes[inDir] - 1 };
            uint32_t pick = next(rng);
            const LaneRef out = m_net->chooseExit(in, pick);
            if (!out.valid()) continue;
            const PathSpan sp = m_net->connector(in, out);
            const int seg = 9;
            for (float w : { -0.77f, 0.77f })
                for (int i = 0; i < seg; ++i) {
                    const float s0 = sp.length * (0.08f + 0.80f * (float)i / seg), s1 = sp.length * (0.08f + 0.80f * (float)(i + 1) / seg);
                    auto tp = [&](float s) { const Vec3 t = sp.tangent(s); return flat(sp.at(s)) + V2(t.z, -t.x) * w; };
                    const V2 p0 = tp(s0), p1 = tp(s1);
                    RoadDecal& m = mark(RoadMark::Skid, kOnRoad, (p0 + p1) * 0.5f, p1 - p0, length(p1 - p0) * 0.5f + 0.03f, 0.15f, 7u + (uint32_t)k);
                    m.p[0] = 0.40f * std::sin(PI * ((float)i + 0.5f) / seg); m.p[1] = 0.095f; m.p[2] = 1.0f;
                }
        }
    }

    // ---- drains: the grate in front of each kerb mouth ----------------------
    for (const Inlet& I : m_inlets) {
        const Edge& E = m_edges[(size_t)I.edge];
        const V2 c = E.a + E.e * (I.x + 0.575f) - E.n * 0.335f;
        RoadDecal& m = mark(RoadMark::Plate, kOnRoad, c, E.e, 0.48f, 0.32f, E.seed);
        m.p[0] = (float)LDrain; m.p[1] = 1.0f; m.p[2] = 1.0f; m.p[3] = 0.012f;
        RoadDecal& s = mark(RoadMark::Stain, kOnRoad, c - E.n * 0.1f, E.e, 1.3f, 0.65f, E.seed + 3u);
        s.p[0] = 0.8f; s.p[1] = 1.0f;
        RoadDecal& z = mark(RoadMark::Patch, kOnRoad, c - E.n * 0.10f, E.e, 0.72f, 0.46f, E.seed + 5u);
        z.p[0] = 0.12f; z.p[1] = 0.95f; z.p[2] = 0.035f; z.p[3] = -0.004f;
    }
}

void RoadsLayout::markSidewalks() {
    for (size_t ei = 0; ei < m_edges.size(); ++ei) {
        const Edge& E = m_edges[ei];
        if (E.pts.size() < 2) continue;
        uint32_t rng = hash2(E.seed, 0x5EEDu);
        auto at = [&](float x, float dd) { return E.a + E.e * x + E.n * dd; };
        const float lo = std::max(E.m0, E.t0) + 0.6f, hi = E.len - std::max(E.m1, E.t1) - 0.6f;
        auto inletNear = [&](float x, float r) {
            for (const Inlet& I : m_inlets) if (I.edge == (int)ei && std::fabs(I.x + 0.575f - x) < r) return true;
            return false;
        };

        // Kerb paint: a red run, sometimes a yellow one at the corner.
        if (hi - lo > 20.0f) {
            if (rnd(rng) < 0.55f) {
                const float c = rnd(rng, lo + 6.0f, hi - 6.0f), hu = rnd(rng, 2.2f, 4.5f);
                RoadDecal& m = mark(RoadMark::Paint, kOnKerb, at(c, 0.075f), E.e, hu, 0.105f, next(rng));
                m.p[0] = 2; m.p[1] = rnd(rng, 0.40f, 0.72f);
            }
            if (rnd(rng) < 0.6f) {
                const bool first = rnd(rng) < 0.5f;
                const float hu = rnd(rng, 2.0f, 4.0f), c = first ? E.t0 + 2.2f + hu : E.len - E.t1 - 2.2f - hu;
                RoadDecal& m = mark(RoadMark::Paint, kOnKerb, at(c, 0.075f), E.e, hu, 0.105f, next(rng));
                m.p[0] = 1; m.p[1] = rnd(rng, 0.42f, 0.75f);
            }
        }

        // Tree pits, in the strip by the kerb.
        std::vector<float> taken;
        if (hi - lo > 16.0f) {
            float x = lo + rnd(rng, 4.0f, 8.0f);
            while (x < hi - 3.0f) {
                const V2 c = at(x, 0.97f);
                if (!nearRamp(c, 3.2f) && !inletNear(x, 2.2f) && rnd(rng) < 0.82f) {
                    RoadDecal& m = mark(RoadMark::Plate, kOnWalk, c, E.n, 0.60f, 0.80f, next(rng));
                    m.p[0] = (float)LTreePit; m.p[1] = 1.0f; m.p[2] = 1.0f; m.p[3] = 0.0f;
                    RoadTreePit t;
                    t.pos = toVec3(c, 0.0f);
                    t.yaw = std::atan2(E.e.x, E.e.z);
                    pits.push_back(t);
                    taken.push_back(x);
                }
                x += rnd(rng, 8.0f, 11.5f);
            }
        }
        auto clear = [&](float x, float r) {
            for (float t : taken) if (std::fabs(t - x) < r) return false;
            return true;
        };

        // Along the building line: cellar hatches. By the kerb: vents, boxes.
        for (float x = lo + rnd(rng, 2.0f, 9.0f); x < hi - 1.5f; x += rnd(rng, 9.0f, 19.0f)) {
            if (E.style == 2 || rnd(rng) < 0.25f) continue;
            RoadDecal& m = mark(RoadMark::Plate, kOnWalk, at(x, E.width - 0.86f), E.e, 0.80f, 0.70f, next(rng));
            m.p[0] = (float)LHatch; m.p[1] = 1.0f; m.p[2] = 1.0f; m.p[3] = 0.0f;
        }
        for (float x = lo + rnd(rng, 4.0f, 16.0f); x < hi - 3.0f; x += rnd(rng, 18.0f, 34.0f)) {
            if (E.style == 2 || !clear(x, 3.0f) || inletNear(x, 3.0f)) continue;
            const float n = std::floor(rnd(rng, 2.0f, 4.99f));
            RoadDecal& m = mark(RoadMark::Plate, kOnWalk, at(x, 1.02f), E.e, 0.5f * n, 0.5f, next(rng));
            m.p[0] = (float)LVent; m.p[1] = n; m.p[2] = 1.0f; m.p[3] = 0.022f;
        }
        for (float x = lo + rnd(rng, 1.0f, 5.0f); x < hi; x += rnd(rng, 4.0f, 10.0f)) {
            const float dd = rnd(rng, 0.55f, 3.4f);
            if (!clear(x, 1.6f) && dd < 2.0f) continue;
            const int q = (int)(rnd(rng) * 3.99f);
            RoadDecal& m = mark(RoadMark::Plate, kOnWalk, at(x, dd), E.e, 0.16f, 0.16f, next(rng));
            m.p[0] = (float)LValves; m.p[1] = 10.0f + (float)q; m.p[2] = (q == 2) ? 0.118f : (q == 3 ? 0.052f : 0.125f); m.p[3] = (q == 2) ? 0.088f : -1.0f;
        }
        if (rnd(rng) < 0.5f && hi - lo > 12.0f) {
            const float x = rnd(rng, lo + 2.0f, hi - 2.0f);
            if (clear(x, 1.8f)) {
                RoadDecal& m = mark(RoadMark::Cover, kOnWalk, at(x, rnd(rng, 1.6f, 3.0f)), E.e, 0.42f, 0.42f, next(rng));
                m.p[0] = (float)LManholeB; m.p[1] = 0.384f; m.p[2] = 0.0f; m.p[3] = 0.80f;
            }
        }

        // Somebody dug here too, and put back asphalt.
        for (float x = lo + rnd(rng, 3.0f, 20.0f); x < hi - 2.0f; x += rnd(rng, 20.0f, 45.0f)) {
            if (E.style == 2) continue;
            const float hu = rnd(rng, 0.35f, 1.1f), hv = rnd(rng, 0.3f, 0.75f);
            RoadDecal& m = mark(RoadMark::Patch, kOnWalk, at(x, rnd(rng, 1.0f, E.width - 1.0f)), E.e + E.n * rnd(rng, -0.04f, 0.04f), hu, hv, next(rng));
            m.p[0] = rnd(rng, 0.0f, 0.5f); m.p[1] = rnd(rng, 0.9f, 1.1f); m.p[2] = 0.0f; m.p[3] = rnd(rng, -0.002f, 0.008f);
        }
        // Cracks that ignore the joints, spills, and locate marks.
        for (float x = lo; x < hi; x += rnd(rng, 3.0f, 8.0f)) {
            const float a = rnd(rng) * TWO_PI, len = rnd(rng, 0.8f, 3.0f), dd = rnd(rng, 0.5f, E.width - 0.5f);
            const V2 c = at(x, dd), u(std::cos(a), std::sin(a));
            const std::vector<V2> pts = wander(c - u * (len * 0.5f), c + u * (len * 0.5f), 0.09f, 0.34f, rng);
            if (E.style != 2) polyline(RoadMark::Crack, kOnWalk, pts, 0.07f, rnd(rng, 0.0008f, 0.0026f), 0.004f, rnd(rng, 0.2f, 0.7f), next(rng));
        }
        for (float x = lo; x < hi; x += rnd(rng, 1.2f, 4.0f)) {
            const float s = rnd(rng, 0.10f, 0.55f);
            RoadDecal& m = mark(RoadMark::Stain, kOnWalk, at(x, rnd(rng, 0.4f, E.width - 0.3f)), V2(std::cos(x * 5), std::sin(x * 5)), s * rnd(rng, 1.0f, 2.0f), s, next(rng));
            m.p[0] = rnd(rng, 0.25f, 0.8f); m.p[1] = rnd(rng) < 0.7f ? 2.0f : (rnd(rng) < 0.5f ? 3.0f : 4.0f);
        }
        if (rnd(rng) < 0.6f && hi - lo > 8.0f) {
            RoadDecal& s = mark(RoadMark::Symbol, kOnWalk, at(rnd(rng, lo + 1.0f, hi - 1.0f), rnd(rng, 1.2f, 2.6f)), E.n, 0.40f, 0.78f, next(rng));
            s.p[0] = 7; s.p[1] = rnd(rng, 0.4f, 0.75f); s.p[2] = 1.0f; s.p[3] = 3.0f + std::floor(rnd(rng) * 2.99f);
        }
    }

    // Tactile pads where the kerb drops.
    for (const Ramp& r : m_ramps) {
        const V2 e = leftOf(r.n) * -1.0f;
        RoadDecal& m = mark(RoadMark::Plate, kOnWalk, r.p + r.n * (kKerbWide + 0.14f + 0.305f), e, 0.61f, 0.305f, hash2((uint32_t)r.link, (uint32_t)r.node));
        m.p[0] = (float)LTactile; m.p[1] = 2.0f; m.p[2] = 1.0f; m.p[3] = 0.0f;
    }
}

// ============================== signals ======================================
void RoadsLayout::placeSignals() {
    for (int n = 0; n < m_net->nodeCount(); ++n) {
        const RoadNode& N = m_net->node(n);
        if (!N.signalled) continue;
        const V2 o = flat(N.pos);

        // One pole on every corner, just off the ramps.
        struct Post { V2 p, n; };
        std::vector<Post> posts;
        for (size_t ci = 0; ci < m_corners.size(); ++ci) {
            const Corner& c = m_corners[ci];
            if (c.node != n || c.cap) continue;
            Post best;
            float score = 1e9f;
            const V2 ref = c.straight ? c.P : c.P + (c.C - c.P) * 0.5f;
            for (const Edge& E : m_edges) {
                if (E.from != (int)ci && E.to != (int)ci) continue;
                for (const KerbPt& k : E.pts) {
                    if (k.ramp > 0.02f) continue;
                    float s = length(k.p - ref);
                    if (c.straight) s = std::fabs(s - 5.0f);
                    if (s < score && s < 9.0f) { score = s; best.p = k.p + k.n * 0.62f; best.n = k.n; }
                }
            }
            if (score < 1e8f) posts.push_back(best);
        }
        if (posts.empty()) continue;
        std::vector<bool> used(posts.size(), false);
        auto yawTo = [](const V2& d) { return std::atan2(d.x, d.z); };

        for (int k = 0; k < N.legs; ++k) {
            const int li = N.leg[k];
            const RoadLink& L = m_net->link(li);
            const int inDir = (L.b == n) ? 0 : 1;
            const V2 u = flat(L.dir) * (inDir == 0 ? -1.0f : 1.0f);     // out along the leg
            const V2 h = u * -1.0f;                                     // the way traffic comes in
            const V2 rt(h.z, -h.x);
            if (L.lanes[inDir] > 0) {
                const float laneMid = 0.5f * (float)L.lanes[inDir] * L.laneWidth;
                // Over the farP side of the junction, hung out over the lanes.
                int farP = -1;
                float fs = -1e9f;
                for (size_t i = 0; i < posts.size(); ++i) {
                    const V2 q = posts[i].p - o;
                    const float ahead = dot(q, h), side = dot(q, rt);
                    if (ahead < 1.5f) continue;
                    const float s = (side > 0.0f ? 4.0f : 0.0f) - std::fabs(side - laneMid) * 0.6f - ahead * 0.1f;
                    if (s > fs) { fs = s; farP = (int)i; }
                }
                if (farP >= 0) {
                    const Post& P = posts[(size_t)farP];
                    used[(size_t)farP] = true;
                    const float side = dot(P.p - o, rt);
                    const V2 arm = rt * (side > laneMid ? -1.0f : 1.0f);
                    SignalSpot a;
                    a.model = SignalModel::Arm; a.pos = toVec3(P.p, kWalkY); a.yaw = yawTo(arm); a.node = n; a.link = li;
                    signals.push_back(a);
                    const float reach = std::fabs(side - laneMid);
                    SignalSpot s;
                    s.model = SignalModel::Head; s.node = n; s.link = li; s.yaw = yawTo(u);
                    s.pos = toVec3(P.p + arm * clampf(reach, 1.6f, 5.0f) + u * 0.16f, 5.05f);
                    signals.push_back(s);
                    // A second, at eye height on the pole itself.
                    s.pos = toVec3(P.p + u * 0.24f, 3.05f);
                    signals.push_back(s);
                }
                // And on the near side, beside the stop line.
                int nearP = -1;
                float ns = 1e9f;
                for (size_t i = 0; i < posts.size(); ++i) {
                    const V2 q = posts[i].p - o;
                    if (dot(q, h) > -0.5f || dot(q, rt) < 0.5f || (int)i == farP) continue;
                    const float s = std::fabs(dot(q, rt) - L.halfWidth() - 0.6f) + 0.2f * std::fabs(dot(q, u) - L.trim[inDir == 0 ? 1 : 0]);
                    if (s < ns) { ns = s; nearP = (int)i; }
                }
                if (nearP >= 0 && ns < 6.0f) {
                    used[(size_t)nearP] = true;
                    SignalSpot s;
                    s.model = SignalModel::Head; s.node = n; s.link = li; s.yaw = yawTo(u);
                    s.pos = toVec3(posts[(size_t)nearP].p + u * 0.24f, 3.05f);
                    signals.push_back(s);
                }
            }
            // Pedestrian heads look across this leg from either side.
            const V2 mid = o + u * L.trim[inDir == 0 ? 1 : 0];
            for (float sd : { 1.0f, -1.0f }) {
                const V2 side = leftOf(u) * sd;
                const V2 end = mid + side * (L.halfWidth() + 0.8f);
                int best = -1;
                float bd = 7.5f;
                for (size_t i = 0; i < posts.size(); ++i) {
                    const float q = length(posts[i].p - end);
                    if (q < bd && dot(posts[i].p - mid, side) > 0.0f) { bd = q; best = (int)i; }
                }
                if (best < 0) continue;
                used[(size_t)best] = true;
                SignalSpot s;
                s.model = SignalModel::Ped; s.node = n; s.link = li; s.yaw = yawTo(side * -1.0f);
                s.pos = toVec3(posts[(size_t)best].p - side * 0.22f, 2.42f);
                signals.push_back(s);
                SignalSpot b;
                b.model = SignalModel::Button; b.node = n; b.link = li; b.yaw = yawTo(side * -1.0f);
                b.pos = toVec3(posts[(size_t)best].p, kWalkY);
                signals.push_back(b);
            }
        }
        bool cabinet = false;
        for (size_t i = 0; i < posts.size(); ++i) {
            if (!used[i]) continue;
            SignalSpot s;
            s.model = SignalModel::Pole; s.pos = toVec3(posts[i].p, kWalkY); s.yaw = yawTo(posts[i].n); s.node = n;
            signals.push_back(s);
            if (!cabinet) {
                cabinet = true;
                SignalSpot c;
                c.model = SignalModel::Cabinet; c.node = n; c.yaw = yawTo(posts[i].n * -1.0f);
                c.pos = toVec3(posts[i].p + posts[i].n * 0.15f + leftOf(posts[i].n) * 1.5f, kWalkY);
                signals.push_back(c);
            }
        }
    }
}

// ============================= control map ===================================
void RoadsLayout::bakeControl() {
    const float pad = 4.0f;
    ctlX = m_lo.x - pad; ctlZ = m_lo.z - pad;
    float wx = m_hi.x - m_lo.x + 2.0f * pad, wz = m_hi.z - m_lo.z + 2.0f * pad;
    ctlTexel = 0.125f;
    while (wx / ctlTexel > 4096.0f || wz / ctlTexel > 4096.0f) ctlTexel *= 2.0f;
    ctlW = ((int)(wx / ctlTexel) + 8) & ~3;
    ctlH = ((int)(wz / ctlTexel) + 8) & ~3;
    const size_t n = (size_t)ctlW * (size_t)ctlH;
    std::vector<float> keep(n, 1.0f), oil(n, 0.0f), age(n, 0.5f);

    auto tx = [&](float x) { return (int)std::floor((x - ctlX) / ctlTexel); };
    auto tz = [&](float z) { return (int)std::floor((z - ctlZ) / ctlTexel); };

    // One stretch of a wheel path: a gaussian ridge about a segment.
    auto ridge = [&](std::vector<float>& m, bool multiply, const V2& a, const V2& b, float sigma, float wa, float wb) {
        const float reach = sigma * 2.6f;
        const int i0 = std::max(0, tx(std::min(a.x, b.x) - reach)), i1 = std::min(ctlW - 1, tx(std::max(a.x, b.x) + reach));
        const int j0 = std::max(0, tz(std::min(a.z, b.z) - reach)), j1 = std::min(ctlH - 1, tz(std::max(a.z, b.z) + reach));
        const V2 d = b - a;
        const float l2 = std::max(dot(d, d), 1e-6f);
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                const V2 p(ctlX + ((float)i + 0.5f) * ctlTexel, ctlZ + ((float)j + 0.5f) * ctlTexel);
                const float t = dot(p - a, d) / l2;
                if (t < 0.0f || t >= 1.0f) continue;
                const float e = length(p - a - d * t);
                if (e > reach) continue;
                const float g = std::exp(-0.5f * (e / sigma) * (e / sigma)) * lerpf(wa, wb, t);
                float& q = m[(size_t)j * (size_t)ctlW + (size_t)i];
                if (multiply) q *= 1.0f - g; else q = std::max(q, g);
            }
    };

    // Age, road by road: some were resurfaced last year, some never.
    for (int nd = 0; nd < m_net->nodeCount(); ++nd) {
        const RoadNode& N = m_net->node(nd);
        uint32_t rng = hash2((uint32_t)nd, 0xA6Eu);
        const float v = rnd(rng, 0.35f, 0.75f);
        const V2 o = flat(N.pos);
        float R = N.radius;
        for (int k = 0; k < N.legs; ++k) {
            const int li = N.leg[k];
            const int e = (m_net->link(li).a == nd) ? 0 : 1;
            R = std::max(R, std::min(14.0f, m_trim[e][(size_t)li]));
        }
        for (int j = std::max(0, tz(o.z - R)); j <= std::min(ctlH - 1, tz(o.z + R)); ++j)
            for (int i = std::max(0, tx(o.x - R)); i <= std::min(ctlW - 1, tx(o.x + R)); ++i)
                age[(size_t)j * (size_t)ctlW + (size_t)i] = v;
    }
    for (int li = 0; li < m_net->linkCount(); ++li) {
        const RoadLink& L = m_net->link(li);
        uint32_t rng = hash2((uint32_t)li, 0x0A6Eu);
        const float pick = rnd(rng);
        const float v = pick < 0.22f ? rnd(rng, 0.10f, 0.22f) : (pick < 0.62f ? rnd(rng, 0.42f, 0.62f) : rnd(rng, 0.74f, 0.95f));
        const V2 a = flat(m_net->node(L.a).pos), d = flat(L.dir), r = flat(L.right);
        const float lo = std::max(L.trim[0], 0.5f) + 1.4f, hi = L.length - std::max(L.trim[1], 0.5f) - 1.4f;
        const float h = L.halfWidth() + 0.5f;
        // Half width laid one year, half another, now and then.
        const float v2 = (rnd(rng) < 0.35f) ? clampf(v + rnd(rng, -0.25f, 0.25f), 0.05f, 0.95f) : v;
        for (int j = 0; j < ctlH; ++j) {
            const float z = ctlZ + ((float)j + 0.5f) * ctlTexel;
            const float zc = (std::fabs(d.z) > 1e-4f) ? 0.0f : std::fabs(z - a.z);
            if (zc > h) continue;
            if (z < std::min(a.z, a.z + d.z * L.length) - h || z > std::max(a.z, a.z + d.z * L.length) + h) continue;
            const float xlo = std::min(a.x, a.x + d.x * L.length) - h, xhi = std::max(a.x, a.x + d.x * L.length) + h;
            for (int i = std::max(0, tx(xlo)); i <= std::min(ctlW - 1, tx(xhi)); ++i) {
                const V2 p(ctlX + ((float)i + 0.5f) * ctlTexel, z);
                const float x = dot(p - a, d), lat = dot(p - a, r);
                if (x < lo || x > hi || std::fabs(lat) > h) continue;
                age[(size_t)j * (size_t)ctlW + (size_t)i] = (lat > 0.0f) ? v : v2;
            }
        }
    }

    for (int li = 0; li < m_net->linkCount(); ++li)
        for (int dir = 0; dir < 2; ++dir)
            for (int i = 0; i < m_net->lanesOn(li, dir); ++i) {
                const LaneRef lane{ li, dir, i };
                uint32_t rng = hash2((uint32_t)m_net->laneId(lane), 0x7AEu);
                const float len = m_net->laneLength(lane), w = rnd(rng, 0.62f, 0.86f), tr = rnd(rng, 0.74f, 0.82f);
                const V2 p0 = flat(m_net->lanePoint(lane, 0.0f)), p1 = flat(m_net->lanePoint(lane, len)), rt = flat(m_net->laneRight(lane));
                for (float s : { -tr, tr }) ridge(keep, true, p0 + rt * s, p1 + rt * s, 0.24f, w, w);
                const float st = std::max(0.0f, len - 13.0f);
                const V2 pm = flat(m_net->lanePoint(lane, st));
                ridge(oil, false, p0, pm, 0.26f, 0.22f, 0.22f);
                ridge(oil, false, pm, p1, 0.30f, 0.22f, 0.85f);
                // Every way out of the lane, as a curve of wheel marks.
                const RoadNode& N = m_net->node(m_net->nodeAhead(lane));
                for (int k = 0; k < N.legs; ++k) {
                    if (N.leg[k] == li) continue;
                    const RoadLink& O = m_net->link(N.leg[k]);
                    const int od = (O.a == m_net->nodeAhead(lane)) ? 0 : 1;
                    if (O.lanes[od] <= 0) continue;
                    const LaneRef out{ N.leg[k], od, std::min(i, O.lanes[od] - 1) };
                    const PathSpan sp = m_net->connector(lane, out);
                    const int seg = 14;
                    for (float s : { -tr, 0.0f, tr })
                        for (int q = 0; q < seg; ++q) {
                            auto tp = [&](float u) { const Vec3 t = sp.tangent(sp.length * u); return flat(sp.at(sp.length * u)) + V2(t.z, -t.x) * s; };
                            const V2 a = tp((float)q / seg), b = tp((float)(q + 1) / seg);
                            if (s == 0.0f) ridge(oil, false, a, b, 0.28f, 0.18f, 0.18f);
                            else           ridge(keep, true, a, b, 0.25f, 0.30f, 0.30f);
                        }
                }
            }

    control.assign(n * 4, 0);
    for (size_t i = 0; i < n; ++i) {
        control[i * 4 + 0] = (uint8_t)clampf((1.0f - keep[i]) * 255.0f + 0.5f, 0.0f, 255.0f);
        control[i * 4 + 1] = (uint8_t)clampf(oil[i] * 255.0f + 0.5f, 0.0f, 255.0f);
        control[i * 4 + 2] = (uint8_t)clampf(age[i] * 255.0f + 0.5f, 0.0f, 255.0f);
        control[i * 4 + 3] = 255;
    }
}

// ================================ binning ====================================
void RoadsLayout::binDecals() {
    gridCell = 1.0f;
    gridX = std::floor(m_lo.x) - 2.0f;
    gridZ = std::floor(m_lo.z) - 2.0f;
    gridW = (int)std::ceil(m_hi.x - gridX) + 2;
    gridH = (int)std::ceil(m_hi.z - gridZ) + 2;

    std::vector<uint32_t> order(decals.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = (uint32_t)i;
    std::stable_sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) {
        return (decals[a].kind & 255u) < (decals[b].kind & 255u);
    });

    std::vector<std::vector<uint32_t>> bin((size_t)gridW * (size_t)gridH);
    for (uint32_t id : order) {
        const RoadDecal& d = decals[id];
        const V2 c(d.x, d.z), u(d.dx, d.dz), v = leftOf(u);
        const float ex = std::fabs(u.x) * d.hu + std::fabs(v.x) * d.hv, ez = std::fabs(u.z) * d.hu + std::fabs(v.z) * d.hv;
        const int i0 = std::max(0, (int)std::floor((c.x - ex - gridX) / gridCell)), i1 = std::min(gridW - 1, (int)std::floor((c.x + ex - gridX) / gridCell));
        const int j0 = std::max(0, (int)std::floor((c.z - ez - gridZ) / gridCell)), j1 = std::min(gridH - 1, (int)std::floor((c.z + ez - gridZ) / gridCell));
        const float rad = 0.5f * gridCell;
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                const V2 q(gridX + ((float)i + 0.5f) * gridCell - c.x, gridZ + ((float)j + 0.5f) * gridCell - c.z);
                const float ru = rad * (std::fabs(u.x) + std::fabs(u.z));
                if (std::fabs(dot(q, u)) > d.hu + ru || std::fabs(dot(q, v)) > d.hv + ru) continue;
                std::vector<uint32_t>& b = bin[(size_t)j * (size_t)gridW + (size_t)i];
                if (b.size() < 40) b.push_back(id);
            }
    }
    cells.assign(bin.size(), 0);
    cellIndex.clear();
    for (size_t i = 0; i < bin.size(); ++i) {
        cells[i] = ((uint32_t)cellIndex.size() << 8) | (uint32_t)bin[i].size();
        cellIndex.insert(cellIndex.end(), bin[i].begin(), bin[i].end());
    }
    if (cellIndex.empty()) cellIndex.push_back(0);
}

} // namespace pm
