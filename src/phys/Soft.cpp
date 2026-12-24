// =============================================================================
//  Soft.cpp - nodes, beams, the sub step, and metal that stays bent.
// =============================================================================
#include "Soft.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {

static const char* kBeamNames[(int)BeamKind::Count] = {
    "frame", "skin", "brace", "support", "limit", "hinge", "latch", "mount", "glassframe"
};

const char* beamKindName(BeamKind k) {
    const int i = (int)k;
    return (i >= 0 && i < (int)BeamKind::Count) ? kBeamNames[i] : "?";
}

bool beamKindFromName(const char* s, BeamKind& out) {
    for (int i = 0; i < (int)BeamKind::Count; ++i)
        if (std::strcmp(s, kBeamNames[i]) == 0) { out = (BeamKind)i; return true; }
    return false;
}

// Each coordinate of p that is 8 m or more from zero, to whole metres; the
// others 0. A body near its origin keeps it, so one that never wanders far
// (every test bench) keeps x in world space.
static Vec3 wholeMetresFar(const Vec3& p) {
    auto f = [](float a) { return std::fabs(a) < 8.0f ? 0.0f : std::floor(a + 0.5f); };
    return Vec3(f(p.x), f(p.y), f(p.z));
}

// ---------------------------------------------------------------- build ----
void SoftBody::clear() {
    x.clear(); xp.clear(); v.clear(); w.clear(); nmass.clear(); radius.clear();
    origin = Vec3();
    flags.clear(); ngroup.clear(); beams.clear(); tris.clear(); folds.clear();
    edges.clear(); tyres.clear();
    m_triSegs.clear(); m_triSegsWas.clear(); m_tyreShapes.clear();
    m_force.clear(); m_cand.clear(); m_pairs.clear(); m_breaks.clear();
    m_groups.assign(1, SoftGroupStats());
    m_mass = m_plasticWork = m_dampLoss = m_contactLoss = m_still = 0.0f;
    m_brokenTotal = 0;
    m_awake = true;
}

int SoftBody::addNode(const Vec3& p, float m, float r, int group, uint32_t f) {
    x.push_back(p - origin); xp.push_back(p - origin); v.push_back(Vec3());
    nmass.push_back(m);
    w.push_back((m > 0.0f && !(f & NodePinned)) ? 1.0f / m : 0.0f);
    radius.push_back(r);
    flags.push_back(f);
    ngroup.push_back((int16_t)group);
    m_force.push_back(Vec3());
    if ((size_t)group >= m_groups.size()) m_groups.resize((size_t)group + 1);
    return (int)x.size() - 1;
}

int SoftBody::addBeam(const BeamSpec& s) {
    Beam b;
    b.a = (uint16_t)s.a; b.b = (uint16_t)s.b; b.kind = s.kind;
    b.group = (int16_t)s.group;
    b.rest = b.rest0 = std::max(length(x[(size_t)s.b] - x[(size_t)s.a]), 1.0e-4f);
    b.compliance = s.k > 0.0f ? 1.0f / s.k : 0.0f;
    b.damp = s.c;
    b.yc = s.yieldC; b.yt = s.yieldT;
    b.harden = s.harden;
    b.brk = s.breakStrain;
    b.lmin = s.lmin; b.lmax = s.lmax;
    b.bar = s.bar ? 1 : 0;
    beams.push_back(b);
    if ((size_t)s.group >= m_groups.size()) m_groups.resize((size_t)s.group + 1);
    m_groups[(size_t)s.group].beams++;
    return (int)beams.size() - 1;
}

int SoftBody::addTri(int a, int b, int c, int group, uint8_t material) {
    SoftTri t;
    t.a = (uint16_t)a; t.b = (uint16_t)b; t.c = (uint16_t)c;
    t.group = (int16_t)group; t.material = material;
    tris.push_back(t);
    return (int)tris.size() - 1;
}

int SoftBody::addFold(int p, int a, int b, int c, float gap, float k, float yield, int group, float press) {
    const Vec3 xa = x[(size_t)a], d = x[(size_t)p] - xa;
    // Wound so that the plane faces p; the point of a panel is in it, either way will do.
    if (press <= 0.0f && dot(d, cross(x[(size_t)b] - xa, x[(size_t)c] - xa)) < 0.0f) std::swap(b, c);
    const Vec3 eb = normalizeSafe(x[(size_t)b] - xa, Vec3(0, 1, 0)), ec = normalizeSafe(x[(size_t)c] - xa, Vec3(1, 0, 0));
    SoftFold f;
    f.p = (uint16_t)p; f.a = (uint16_t)a; f.b = (uint16_t)b; f.c = (uint16_t)c;
    const float high = dot(d, normalizeSafe(cross(eb, ec), Vec3()));
    f.gap = press > 0.0f ? high : high > gap ? gap : 0.0f;
    f.flat = f.gap;
    f.press = press;
    f.sb = dot(d, eb);
    f.sc = dot(d, ec);
    f.compliance = k > 0.0f ? 1.0f / k : 0.0f;
    f.yield = yield;
    f.group = (int16_t)group;
    folds.push_back(f);
    return (int)folds.size() - 1;
}

void SoftBody::finalize() {
    m_mass = 0.0f;
    for (size_t i = 0; i < x.size(); ++i) m_mass += nmass[i];
    m_force.assign(x.size(), Vec3());
    m_breaks.reserve(64);
    m_pairs.reserve(x.size() * 4);
    m_cand.reserve(256);
    m_triSegs.reserve(512);
    m_triSegsWas.reserve(512);
    m_tyreShapes.reserve(64);
    buildOrder();
    skinChanged();
}

void SoftBody::skinChanged() {
    // Every side of every triangle in the skin, sorted by its two nodes: the
    // same side twice is a seam, once is a free edge.
    struct Side { uint32_t key; uint32_t tri; uint8_t bit; };
    std::vector<Side> sides;
    sides.reserve(tris.size() * 3);
    for (size_t i = 0; i < tris.size(); ++i) {
        SoftTri& t = tris[i];
        t.bits &= TriGone;
        if ((flags[t.a] | flags[t.b] | flags[t.c]) & NodeGone) t.bits |= TriGone;
        if (t.bits & TriGone) continue;
        const uint16_t nv[3] = { t.a, t.b, t.c };
        for (int k = 0; k < 3; ++k) {
            const uint32_t p = nv[k], q = nv[(k + 1) % 3];
            sides.push_back({ (std::min(p, q) << 16) | std::max(p, q), (uint32_t)i, (uint8_t)(1u << k) });
        }
    }
    std::sort(sides.begin(), sides.end(), [](const Side& p, const Side& q) {
        return p.key != q.key ? p.key < q.key : (p.tri != q.tri ? p.tri < q.tri : p.bit < q.bit);
    });
    edges.clear();
    for (size_t i = 0; i < sides.size();) {
        size_t e = i + 1;
        while (e < sides.size() && sides[e].key == sides[i].key) ++e;
        if (e - i == 1) tris[sides[i].tri].bits |= sides[i].bit;
        auto far = [&](const Side& s) { const SoftTri& t = tris[s.tri]; return s.bit == TriOpenAB ? t.c : (s.bit == TriOpenBC ? t.a : t.b); };
        const uint16_t l = far(sides[i]), r = e - i == 2 ? far(sides[i + 1]) : l;
        edges.push_back({ (uint16_t)(sides[i].key >> 16), (uint16_t)(sides[i].key & 0xFFFFu), -1, l, r });
        i = e;
    }
    const size_t skin = edges.size();
    for (size_t i = 0; i < beams.size(); ++i) {
        const Beam& b = beams[i];
        if (!b.bar || b.broken || ((flags[b.a] | flags[b.b]) & NodeGone)) continue;
        const uint16_t lo = std::min(b.a, b.b), hi = std::max(b.a, b.b);
        bool have = false;
        for (size_t k = 0; k < skin && !have; ++k) have = edges[k].a == lo && edges[k].b == hi;
        if (!have) edges.push_back({ lo, hi, (int)i });
    }
}

void SoftBody::buildOrder() {
    // Solve order. Built order puts beams that share a node next to each
    // other, and then every beam waits for the one before it to store the
    // node it is about to load: the solver runs at the latency of one beam.
    // Greedy colouring - each beam takes the lowest colour neither of its
    // nodes has used - and solving colour by colour gives the CPU runs of
    // beams with nothing in common to overlap. Still Gauss-Seidel, still one
    // fixed order, still the same answer on every machine.
    const size_t nb = beams.size();
    std::vector<uint64_t> used(x.size(), 0);      // colours 0..63 per node
    std::vector<uint8_t> colour(nb, 0);
    int colours = 1;
    for (size_t i = 0; i < nb; ++i) {
        const uint64_t taken = used[beams[i].a] | used[beams[i].b];
        int col = 0;
        while (col < 63 && (taken >> col) & 1u) ++col;
        colour[i] = (uint8_t)col;
        used[beams[i].a] |= 1ull << col;
        used[beams[i].b] |= 1ull << col;
        colours = std::max(colours, col + 1);
    }
    m_order.clear();
    m_order.reserve(nb);
    for (int col = 0; col < colours; ++col)
        for (size_t i = 0; i < nb; ++i)
            if (colour[i] == col) m_order.push_back((uint16_t)i);
    m_preparedH = 0.0f;
}

void SoftBody::prepare(float h) {
    const float invH2 = 1.0f / (h * h);
    m_hot.resize(m_order.size());
    m_hotForce.assign(m_order.size(), 0.0f);
    m_panel.reserve(m_order.size());
    m_selfWatch = false;
    if (!panels.empty()) {
        m_joined.assign((x.size() * x.size() + 63) / 64, 0);
        m_bolted.assign(panels.size() * panels.size(), 0);
    }
    for (size_t k = 0; k < m_order.size(); ++k) {
        const Beam& b = beams[m_order[k]];
        HotBeam& hb = m_hot[k];
        hb.a = b.a; hb.b = b.b;
        hb.index = m_order[k];
        hb.kind = (uint8_t)b.kind;
        hb.live = b.broken ? 0 : 1;
        if (!panels.empty()) {
            if (b.kind != BeamKind::Support && b.kind != BeamKind::Limit) {
                const size_t g = (size_t)ngroup[b.a], q = (size_t)ngroup[b.b];
                m_bolted[g * panels.size() + q] = m_bolted[q * panels.size() + g] = 1;
            }
            m_selfWatch |= b.broken != 0;
            if (!b.broken) for (size_t at : { (size_t)b.a * x.size() + b.b, (size_t)b.b * x.size() + b.a }) m_joined[at >> 6] |= 1ull << (at & 63);
        }
        hb.rest = b.rest;
        hb.yc = b.yc; hb.yt = b.yt;
        const float ws = w[b.a] + w[b.b];
        const float at = b.compliance * invH2;
        hb.inv = (ws + at) > 0.0f ? 1.0f / (ws + at) : 0.0f;
        if (hb.inv <= 0.0f) hb.live = 0;
        hb.kap = (ws > 0.0f && b.damp > 0.0f) ? std::min(b.damp * h, 1.0f / ws) : 0.0f;
        // energy the damping takes, per (m of travel)^2: kap vrel^2 (1 - kap ws / 2)
        hb.lossK = hb.kap * (1.0f - 0.5f * hb.kap * ws) * invH2;
    }
    m_preparedH = h;
}

void SoftBody::transform(const Quat& q, const Vec3& t) {
    // world q (origin + x) + t = q x + T: the whole metres of T become the
    // new origin, the rest goes into x
    const Vec3 T = rotate(q, origin) + t;
    const Vec3 o = wholeMetresFar(T);
    const Vec3 rest = T - o;
    origin = o;
    for (size_t i = 0; i < x.size(); ++i) {
        x[i] = rotate(q, x[i]) + rest;
        xp[i] = x[i];
        v[i] = rotate(q, v[i]);
    }
}

void SoftBody::recentre() {
    Vec3 lo(1e30f), hi(-1e30f);
    for (size_t i = 0; i < x.size(); ++i)
        if (!(flags[i] & NodeGone)) { lo = minV(lo, x[i]); hi = maxV(hi, x[i]); }
    if (lo.x > hi.x) return;
    const Vec3 s = wholeMetresFar((lo + hi) * 0.5f);
    if (s.x == 0.0f && s.y == 0.0f && s.z == 0.0f) return;
    for (size_t i = 0; i < x.size(); ++i) { x[i] -= s; xp[i] -= s; }
    origin += s;
}

void SoftBody::setVelocity(const Vec3& lin, const Vec3& ang, const Vec3& about) {
    const Vec3 a = about - origin;
    for (size_t i = 0; i < x.size(); ++i) v[i] = lin + cross(ang, x[i] - a);
    wake();
}

void SoftBody::placeRigid(const Quat& q, const Vec3& c, const std::vector<Vec3>& rest,
                          const Vec3& vel, const Vec3& angVel) {
    origin = wholeMetresFar(c);
    const Vec3 at = c - origin;
    const size_t n = std::min(x.size(), rest.size());
    Vec3 lo(1e30f), hi(-1e30f);
    for (size_t i = 0; i < n; ++i) {
        if (flags[i] & NodeGone) continue;
        const Vec3 r = rotate(q, rest[i]);
        x[i] = at + r;
        xp[i] = x[i];
        v[i] = vel + cross(angVel, r);
        lo = minV(lo, x[i] - Vec3(radius[i]));
        hi = maxV(hi, x[i] + Vec3(radius[i]));
    }
    // A sleeper is not stepped, so nothing else would move its bounds, and
    // the world finds who is near it by them.
    m_lo = lo; m_hi = hi;
}

void SoftBody::pin(int node, bool on) {
    m_preparedH = 0.0f;
    if (on) { flags[(size_t)node] |= NodePinned; w[(size_t)node] = 0.0f; v[(size_t)node] = Vec3(); }
    else {
        flags[(size_t)node] &= ~NodePinned;
        w[(size_t)node] = nmass[(size_t)node] > 0.0f ? 1.0f / nmass[(size_t)node] : 0.0f;
    }
}

void SoftBody::retire(const std::vector<int>& nodes) {
    for (int i : nodes) {
        flags[(size_t)i] |= NodeGone | NodeNoWorld;
        flags[(size_t)i] &= ~NodePinned;
        nmass[(size_t)i] = 0.0f;
        w[(size_t)i] = 0.0f;
        v[(size_t)i] = Vec3();
    }
    // Broken, not torn: the group's count of torn beams stays what the crash
    // did. A beam between a node that went and one that stayed was already
    // torn, or the part would not have come off.
    for (Beam& b : beams)
        if ((flags[b.a] & NodeGone) || (flags[b.b] & NodeGone)) b.broken = 1;
    m_mass = 0.0f;
    for (float m : nmass) m_mass += m;
    beamsChanged();
    skinChanged();
}

void SoftBody::cutOut(const std::vector<int>& nodes, SoftBody& out, std::vector<int>& map) {
    out.clear();
    map.assign(x.size(), -1);
    for (int i : nodes) {
        if (map[(size_t)i] >= 0 || (flags[(size_t)i] & NodeGone)) continue;
        const uint32_t f = (flags[(size_t)i] | NodeSurface) & ~(NodeNoWorld | NodePinned);
        map[(size_t)i] = out.addNode(x[(size_t)i], nmass[(size_t)i], std::max(radius[(size_t)i], 0.03f),
                                     ngroup[(size_t)i], f);
    }
    out.origin = origin;
    for (size_t i = 0; i < x.size(); ++i)
        if (map[i] >= 0) { out.v[(size_t)map[i]] = v[i]; out.xp[(size_t)map[i]] = x[i]; }
    for (const Beam& b : beams) {
        if (map[b.a] < 0 || map[b.b] < 0) continue;
        Beam c = b;
        c.a = (uint16_t)map[b.a];
        c.b = (uint16_t)map[b.b];
        out.beams.push_back(c);
    }
    for (const SoftTri& t : tris) {
        if (map[t.a] < 0 || map[t.b] < 0 || map[t.c] < 0) continue;
        SoftTri c = t;
        c.a = (uint16_t)map[t.a];
        c.b = (uint16_t)map[t.b];
        c.c = (uint16_t)map[t.c];
        out.tris.push_back(c);
    }
    for (const SoftFold& f : folds) {
        if (map[f.p] < 0 || map[f.a] < 0 || map[f.b] < 0 || map[f.c] < 0) continue;
        SoftFold k = f;
        k.p = (uint16_t)map[f.p];
        k.a = (uint16_t)map[f.a];
        k.b = (uint16_t)map[f.b];
        k.c = (uint16_t)map[f.c];
        out.folds.push_back(k);
    }
    out.setGroupCount(groupCount());
    out.friction = friction;
    out.maxDepenetration = maxDepenetration;
    out.dampCapSpeed = dampCapSpeed;
    out.substeps = substeps;
    out.sleepSpeed = sleepSpeed;
    out.sleepTime = sleepTime;
    out.canSleep = true;
    out.collideWorld = true;
    out.finalize();
    out.wake();
    retire(nodes);
}

void SoftBody::addImpulse(int node, const Vec3& j) {
    v[(size_t)node] += j * w[(size_t)node];
    wake();
}

void SoftBody::sleep() {
    for (auto& vi : v) vi = Vec3();
    m_awake = false;
    m_still = 0.0f;
}

// -------------------------------------------------------------- queries ----
Vec3 SoftBody::centerOfMass() const {
    Vec3 c;
    float m = 0.0f;
    for (size_t i = 0; i < x.size(); ++i) { c += x[i] * nmass[i]; m += nmass[i]; }
    return origin + (m > 0.0f ? c / m : c);
}

Vec3 SoftBody::momentum() const {
    Vec3 p;
    for (size_t i = 0; i < x.size(); ++i) p += v[i] * nmass[i];
    return p;
}

float SoftBody::kineticEnergy() const {
    float e = 0.0f;
    for (size_t i = 0; i < x.size(); ++i) e += 0.5f * nmass[i] * lengthSq(v[i]);
    return e;
}

// From the force each beam carried in the last sub step, not from how far it
// is out of length. With one solver pass a beam acts as its own compliance
// in series with what its two masses allow in a sub step, h^2 (wa + wb): it
// pushes with F = C / (compliance + h^2 (wa + wb)), and that is the spring
// that gives the energy back. Out of length times k overstated a crashed
// car's springback fifty times; F^2/2k alone understated it as many.
float SoftBody::elasticEnergy() const {
    const float h2 = m_preparedH * m_preparedH;
    float e = 0.0f;
    for (const Beam& b : beams) {
        if (b.broken || b.compliance <= 0.0f) continue;
        e += 0.5f * b.force * b.force * (b.compliance + h2 * (w[b.a] + w[b.b]));
    }
    return e;
}

float SoftBody::maxSpeed() const {
    float m = 0.0f;
    for (const Vec3& vi : v) m = std::max(m, lengthSq(vi));
    return std::sqrt(m);
}

// ------------------------------------------------------------- stepping ----
Vec3 flushNormal(const Vec3& n, const Vec3& face) {
    const float l2 = lengthSq(face);
    if (l2 < 0.25f) return n;
    const Vec3 f = face * (1.0f / std::sqrt(l2));
    const float in = -dot(n, f);
    if (in < 0.3f) return n;
    const Vec3 t = n + f * in;
    const float tl = length(t), most = 0.2f * in;
    return tl <= most ? n : normalize(t * (most / tl) - f * in);
}

void SoftBody::facePanels() {
    m_face.assign(x.size(), Vec3());
    if (panels.empty()) return;
    const Vec3 mid = (m_lo + m_hi) * 0.5f;
    for (const SoftTri& t : tris) {
        const size_t g = (size_t)t.group;
        if ((t.bits & TriGone) || !panels[g] || (g < hanging.size() && hanging[g])) continue;
        Vec3 n = cross(x[t.b] - x[t.a], x[t.c] - x[t.a]);
        if (dot(n, x[t.a] - mid) < 0.0f) n = n * -1.0f;
        for (int i : { (int)t.a, (int)t.b, (int)t.c }) m_face[(size_t)i] += n;
    }
    for (Vec3& n : m_face) n = normalizeSafe(n, Vec3());
}

void SoftBody::beginStep(const StaticWorld& world, float stepDt) {
    m_contactCount = m_touching = m_selfTouching = 0;
    rubs.clear();
    m_contactJ = Vec3();
    if (x.empty()) return;
    recentre();
    Vec3 lo(1e30f), hi(-1e30f);
    float vmax = 0.0f;
    for (size_t i = 0; i < x.size(); ++i) {
        if (flags[i] & NodeGone) continue;
        lo = minV(lo, x[i] - Vec3(radius[i]));
        hi = maxV(hi, x[i] + Vec3(radius[i]));
        vmax = std::max(vmax, lengthSq(v[i]));
    }
    if (lo.x > hi.x) lo = hi = Vec3();
    m_lo = lo; m_hi = hi;
    m_pairs.clear();
    m_was = x;
    m_flows = m_plasticWork > m_flowedAt;
    m_flowedAt = m_plasticWork;
    m_perStep = 1.0f / stepDt;
    if (m_awake) facePanels();
    if (!m_awake || !collideWorld) return;

    // Margin: the furthest any node can get this step, plus a little for the
    // body flexing under the hit. Pairs outside it cannot touch before the
    // next outer step rebuilds the list.
    const float reach = std::sqrt(vmax) * stepDt * 1.5f + 0.05f;
    m_cand.clear();
    world.query(origin + lo - Vec3(reach), origin + hi + Vec3(reach), m_cand);
    SurfaceHit hit;
    for (size_t i = 0; i < x.size(); ++i) {
        if (!(flags[i] & NodeSurface) || (flags[i] & NodeNoWorld) || w[i] <= 0.0f) continue;
        const float r = radius[i];
        const float mi = std::sqrt(lengthSq(v[i])) * stepDt * 1.5f + 0.04f;
        if (world.sphereVsGroundAt(origin, x[i], r, mi, hit)) m_pairs.push_back({ (uint16_t)i, -1 });
        for (int s : m_cand) {
            const StaticShape& sh = world.shape(s);
            const Vec3 slo = sh.lo - origin, shi = sh.hi - origin;
            if (x[i].x + r + mi < slo.x || x[i].x - r - mi > shi.x ||
                x[i].y + r + mi < slo.y || x[i].y - r - mi > shi.y ||
                x[i].z + r + mi < slo.z || x[i].z - r - mi > shi.z) continue;
            if (world.sphereVsAt(origin, s, x[i], r, mi, hit)) m_pairs.push_back({ (uint16_t)i, s });
        }
    }
}

void SoftBody::predict(float h, const Vec3& g) {
    if (!m_awake) return;
    const size_t n = x.size();
    // 1. predict
    m_dx.resize(n);
    for (size_t i = 0; i < n; ++i) {
        xp[i] = x[i];
        if (w[i] <= 0.0f) { v[i] = Vec3(); m_dx[i] = Vec3(); continue; }
        v[i] += (g + m_force[i] * w[i]) * h;
        m_dx[i] = v[i] * h;   // x itself is put together at the end of the sub step
    }
}

void SoftBody::solveBeams(float h) {
    if (!m_awake) return;
    if (m_order.size() != beams.size()) buildOrder();
    if (h != m_preparedH) prepare(h);
    const float invH2 = 1.0f / (h * h);
    // 2. beams, once each, in colour order (see buildOrder), always the same.
    // Alternating the order every sub step looks fairer but it is not: the
    // two orders leave the nodes in two slightly different places, and a
    // node hopping between them every 0.5 ms moves at metres a second
    // (measured: a 1:50 chain at rest buzzed at 7 m/s alternating, 0 in order).
    //
    // Damping rides in the same pass: after the beam is put right, the part
    // of this sub step's travel that stretches or squeezes it is taken out by
    // the share kap = min(c h, 1/(wa+wb)) - never more than all of it, so it
    // can stop the two ends closing but never throw them apart.
    //
    // Not a panel's: in a hood left bent, the travel "so far" is mostly other
    // beams' pushes not answered yet. Damping that is a force out of nowhere,
    // different for every order of the beams, and across a thin sheet nothing
    // resists it: such a hood lay on the road and shook at 3 m/s for ever.
    // Theirs comes after the pass, when a thing at rest has not travelled.
    // Only there: while metal gives way the lattice's strengths, measured with
    // the damping in the pass, are what a crash is tuned to.
    float dampLoss = 0.0f;
    const size_t nb = m_hot.size();
    HotBeam* hot = m_hot.data();
    float* force = m_hotForce.data();
    // Where a node is now: xp + DX. Only DX is written, so the loop reads the
    // two and writes one (x is put together once, at the end of the sub step).
    Vec3* __restrict DX = m_dx.data();
    const Vec3* __restrict XP = xp.data();
    const float* W = w.data();
    const uint8_t kLimit = (uint8_t)BeamKind::Limit, kSupport = (uint8_t)BeamKind::Support, kSkin = (uint8_t)BeamKind::Skin;
    const float relCap = dampCapSpeed * h;
    m_panel.clear();
    for (size_t k = 0; k < nb; ++k) {
        HotBeam& hb = hot[k];
        if (!hb.live) continue;
        const float wa = W[hb.a], wb = W[hb.b];
        const Vec3 moved = DX[hb.b] - DX[hb.a];          // this sub step, so far
        Vec3 d = (XP[hb.b] - XP[hb.a]) + moved;
        const float L2 = lengthSq(d);
        if (L2 < 1.0e-14f) continue;
        const float L = std::sqrt(L2);
        d = d * (1.0f / L);
        float C = L - hb.rest;
        if (hb.kind == kLimit) {
            const Beam& b = beams[hb.index];
            const float lo = b.rest0 * b.lmin, hi = b.rest0 * b.lmax;
            C = L < lo ? L - lo : (L > hi ? L - hi : 0.0f);
        } else if (hb.kind == kSupport && C > 0.0f) {
            C = 0.0f;
        }
        float dl = 0.0f;
        float F = 0.0f;
        if (C != 0.0f) {
            dl = -C * hb.inv;
            F = -dl * invH2;                        // + = tension
            bool flowed = false;
            if (hb.yt > 0.0f && F > hb.yt) { F = hb.yt; flowed = true; }
            else if (hb.yc > 0.0f && F < -hb.yc) { F = -hb.yc; flowed = true; }
            if (flowed) {
                Beam& b = beams[hb.index];
                dl = -F * h * h;
                // The length the beam ends this sub step at, and the length
                // it would have to have to carry F elastically: the gap
                // between that and its old rest length is metal that moved
                // for good.
                const float Lafter = L + (wa + wb) * dl;
                const float newRest = Lafter - F * b.compliance;
                const float dRest = newRest - hb.rest;
                const float work = std::fabs(F * dRest);
                m_plasticWork += work;
                m_groups[(size_t)b.group].plasticWork += work;
                hb.rest = b.rest = std::max(newRest, b.rest0 * 0.05f);
                if (b.harden > 0.0f) {
                    const float grow = 1.0f + b.harden * std::fabs(dRest) / b.rest0;
                    hb.yc = b.yc = hb.yc * grow;
                    hb.yt = b.yt = hb.yt * grow;
                }
                if (b.brk > 0.0f && b.rest - b.rest0 > b.brk * b.rest0) {
                    b.broken = 1;
                    hb.live = 0;
                    ++m_brokenTotal;
                    m_groups[(size_t)b.group].broken++;
                    if (m_breaks.size() < 256) m_breaks.push_back({ (int)hb.index, b.group, b.kind });
                }
            }
        }
        force[k] = F;
        // A strap that hangs slack and a stop nothing has reached do nothing.
        if (hb.kind == kSkin && !m_flows) {
            if (hb.kap > 0.0f) m_panel.push_back({ (uint16_t)k, d });
        } else if (hb.kap > 0.0f && (C != 0.0f || (hb.kind != kLimit && hb.kind != kSupport))) {
            // Travel along the beam this sub step, after the fix: its length
            // now (L + (wa+wb) dl) less its length at the start of the sub
            // step measured along today's direction, which is L less the
            // travel so far along d.
            float rel = (wa + wb) * dl + dot(moved, d);   // m, + = opening
            if (relCap > 0.0f) rel = clampf(rel, -relCap, relCap);
            dl -= rel * hb.kap;                           // pull the ends back together
            dampLoss += hb.lossK * rel * rel;
        }
        const Vec3 ca = d * (wa * dl), cb = d * (wb * dl);
        DX[hb.a] -= ca;
        DX[hb.b] += cb;
    }
    for (const auto& p : m_panel) {
        const HotBeam& hb = hot[p.first];
        float rel = dot(DX[hb.b] - DX[hb.a], p.second);
        if (relCap > 0.0f) rel = clampf(rel, -relCap, relCap);
        const float dl = -rel * hb.kap;
        dampLoss += hb.lossK * rel * rel;
        DX[hb.a] -= p.second * (W[hb.a] * dl);
        DX[hb.b] += p.second * (W[hb.b] * dl);
    }
    m_dampLoss += dampLoss;
    if (!folds.empty()) solveFolds(h);
}

// How far beside the triangle under it, in its own sides, a node still lands on
// the stack.
constexpr float kBeside = 0.3f;

// How far a panel goes in before there is as much again behind it.
constexpr float kBacking = 0.04f;

// Every push here is the gradient of something that does not change when the
// whole body moves or turns, so it adds no momentum and no spin.
void SoftBody::solveFolds(float h) {
    const float h2 = h * h, invH2 = 1.0f / h2;
    Vec3* DX = m_dx.data();
    Vec3* XP = xp.data();
    const float* W = w.data();
    for (SoftFold& f : folds) {
        if ((flags[f.p] | flags[f.a] | flags[f.b] | flags[f.c]) & NodeGone) continue;
        // Sideways: p's place along a-b, then along a-c.
        for (int side = 0; side < (f.yield > 0.0f ? 2 : 0); ++side) {
            const int nb = side ? f.c : f.b;
            float& s0 = side ? f.sc : f.sb;
            const Vec3 pa = XP[f.a] + DX[f.a];
            const Vec3 e = (XP[nb] + DX[nb]) - pa, d = (XP[f.p] + DX[f.p]) - pa;
            const float L2 = lengthSq(e);
            if (L2 < 1.0e-8f) continue;
            const float iL = 1.0f / std::sqrt(L2);
            const Vec3 u = e * iL;
            const float s = dot(d, u), C = s - s0;
            const Vec3 gb = (d - u * s) * iL, ga = (u + gb) * -1.0f;
            const float ws = W[f.p] + lengthSq(gb) * W[nb] + lengthSq(ga) * W[f.a];
            const float sum = ws + f.compliance * invH2;
            if (sum <= 0.0f) continue;
            float lam = -C / sum;
            const float cap = f.yield * h2;
            // Sheet metal does not flow along itself: a panel's point slips from
            // what snags it and is back where it was, or it left a hole behind.
            if (std::fabs(lam) > cap && f.press > 0.0f) lam = lam > 0.0f ? cap : -cap;
            else if (std::fabs(lam) > cap) {
                lam = lam > 0.0f ? cap : -cap;
                const float F = lam * invH2;
                const float slid = s + ws * lam + F * f.compliance;   // as a beam's new rest length
                const float work = std::fabs(F * (slid - s0));
                m_plasticWork += work;
                m_groups[(size_t)f.group].plasticWork += work;
                s0 = slid;
            }
            DX[f.p] += u * (lam * W[f.p]);
            DX[nb] += gb * (lam * W[nb]);
            DX[f.a] += ga * (lam * W[f.a]);
        }
        if (f.press > 0.0f) {
            const Vec3 pa = XP[f.a] + DX[f.a];
            const Vec3 e1 = (XP[f.b] + DX[f.b]) - pa, e2 = (XP[f.c] + DX[f.c]) - pa, d = (XP[f.p] + DX[f.p]) - pa;
            const Vec3 cr = cross(e1, e2);
            const float cl2 = lengthSq(cr);
            // What carried it is crushed to a sliver: which way that faces
            // whips round, and a point held to it would be thrown. Opened up
            // again, it holds the point where that has got to.
            const bool sliver = f.on;
            f.on = cl2 < 0.1f * lengthSq(e1) * lengthSq(e2) || cl2 < 1.0e-6f;
            if (f.on) {
                // Nothing says how high it stands now: it goes along with the
                // nearest of them, or it would swing there for good.
                const float wa = W[f.p] + W[f.a];
                if (wa <= 0.0f) continue;
                const Vec3 rel = DX[f.p] - DX[f.a], j = rel * (-0.2f / wa);
                m_dampLoss += 0.5f * (1.0f - 0.8f * 0.8f) * lengthSq(rel) * invH2 / wa;
                DX[f.p] += j * W[f.p];
                DX[f.a] -= j * W[f.a];
                continue;
            }
            const float sb = dot(cross(d, e2), cr) / cl2, sc = dot(cross(e1, d), cr) / cl2, sa = 1.0f - sb - sc;
            if (std::min(sa, std::min(sb, sc)) < -1.0f) continue;
            const float ws = W[f.p] + sa * sa * W[f.a] + sb * sb * W[f.b] + sc * sc * W[f.c], sum = ws + f.compliance * invH2;
            if (ws <= 0.0f) continue;
            const Vec3 n = cr * (1.0f / std::sqrt(cl2));
            const float high = dot(d, n);
            if (sliver) f.gap = high;
            float lam = (f.gap - high) / sum;
            const float in = std::min(std::fabs(f.gap - f.flat) / kBacking, 3.0f), cap = f.press * (1.0f + in * in) * h2;
            if (std::fabs(lam) > cap) {
                lam = lam > 0.0f ? cap : -cap;
                const float F = lam * invH2, now = high + ws * lam + F * f.compliance;
                const float work = std::fabs(F * (now - f.gap));
                m_plasticWork += work;
                m_groups[(size_t)f.group].plasticWork += work;
                f.gap = now;
            }
            // Sheet metal does not ring.
            const Vec3 rel = DX[f.p] - DX[f.a] * sa - DX[f.b] * sb - DX[f.c] * sc + n * (ws * lam);
            const Vec3 j = n * lam - rel * (0.05f / ws);
            m_dampLoss += 0.5f * (1.0f - 0.95f * 0.95f) * lengthSq(rel) * invH2 / ws;
            DX[f.p] += j * W[f.p];
            DX[f.a] -= j * (sa * W[f.a]);
            DX[f.b] -= j * (sb * W[f.b]);
            DX[f.c] -= j * (sc * W[f.c]);
            continue;
        }
        // The folds stacked solid: on p and on the point of the plane under it.
        if (f.gap <= 0.0f) continue;
        const Vec3 pa = XP[f.a] + DX[f.a];
        const Vec3 e1 = (XP[f.b] + DX[f.b]) - pa, e2 = (XP[f.c] + DX[f.c]) - pa, d = (XP[f.p] + DX[f.p]) - pa;
        const Vec3 cr = cross(e1, e2);
        const float cl2 = lengthSq(cr), dn = dot(d, cr);
        const bool was = f.on;
        f.on = false;
        if (cl2 < 1.0e-10f || (dn > 0.0f && dn * dn >= f.gap * f.gap * cl2)) continue;
        const float cl = std::sqrt(cl2);
        // Beside the bay there is nothing to stack on.
        const float sb = dot(cross(d, e2), cr) / cl2, sc = dot(cross(e1, d), cr) / cl2, sa = 1.0f - sb - sc;
        if (std::min(sa, std::min(sb, sc)) < -kBeside) continue;
        const float ws = W[f.p] + sa * sa * W[f.a] + sb * sb * W[f.b] + sc * sc * W[f.c];
        if (ws <= 0.0f) continue;
        // What it is in by from the sub step before is this stop not having
        // pushed hard enough yet, if it was at work then. If not, the corner
        // swung in from the side, and the metal is stacked that much closer: the
        // stop is from there on where the corner is. Pushed out of it instead,
        // against the beams that hold it in, it shook a wreck for good. What is
        // through the sheet is cleared slowly and gives no speed, as at a wall
        // (solveWorld).
        const float dn0 = dot(XP[f.p] - XP[f.a] * sa - XP[f.b] * sb - XP[f.c] * sc, cr) / cl;
        if (!was) f.gap = std::min(f.gap, std::max(dn0, 0.005f));
        const float depth = f.gap - dn / cl;
        if (depth <= 0.0f) continue;
        const float travel = was ? depth : std::min(depth, std::max(dn0 - dn / cl, 0.0f));
        const float old = std::min(depth - travel, maxDepenetration * h);
        f.on = depth - travel - old < 1.0e-5f;
        const Vec3 per = cr * (1.0f / (ws * cl)), stop = per * travel, clear = per * old;
        const float vn = -dot(v[f.p] - v[f.a] * sa - v[f.b] * sb - v[f.c] * sc, cr) / cl;
        if (vn > 0.0f) {
            const float an = std::min(vn, travel / h);
            m_contactLoss += 0.5f * (vn * vn - (vn - an) * (vn - an)) / ws;
        }
        if (old > 0.0f) {
            XP[f.p] += clear * W[f.p];
            XP[f.a] -= clear * (sa * W[f.a]);
            XP[f.b] -= clear * (sb * W[f.b]);
            XP[f.c] -= clear * (sc * W[f.c]);
        }
        DX[f.p] += stop * W[f.p];
        DX[f.a] -= stop * (sa * W[f.a]);
        DX[f.b] -= stop * (sb * W[f.b]);
        DX[f.c] -= stop * (sc * W[f.c]);
    }
}

void SoftBody::solveWorld(const StaticWorld& world, float h) {
    if (!m_awake) return;
    const float invH = 1.0f / h;
    // 3. the world: push out, positional friction against the step's travel
    SurfaceHit hit;
    for (const NodeShape& p : m_pairs) {
        const size_t i = p.node;
        x[i] = xp[i] + m_dx[i];
        const bool ok = p.shape < 0 ? world.sphereVsGroundAt(origin, x[i], radius[i], 0.0f, hit)
                                    : world.sphereVsAt(origin, p.shape, x[i], radius[i], 0.0f, hit);
        if (!ok || hit.depth <= 0.0f) continue;
        const Vec3 nrm = p.shape < 0 ? hit.normal : flushNormal(hit.normal, m_face[i]);
        const Vec3 x0 = x[i];
        // Undo all of this sub step's travel into the surface, and at most
        // maxDepenetration * h of whatever depth was there before it: pushing
        // a node 30 cm out in 0.5 ms would launch it at 600 m/s.
        const float travelIn = std::max(0.0f, -dot(m_dx[i], nrm));
        const float push = std::min(hit.depth, travelIn + maxDepenetration * h);
        x[i] += nrm * push;
        m_dx[i] += nrm * push;
        // The part of the push that clears old depth moves the node without
        // giving it speed: xp goes with it. Otherwise every sub step's
        // allowance would add another 2 m/s and the node leaves anyway.
        const float old = push - travelIn;
        if (old > 0.0f) { xp[i] += nrm * old; m_dx[i] -= nrm * old; }
        // A hub stands in for its wheel, and a wheel rolls: what it does
        // along the road is the tyre's business, and the chassis puts the
        // tyre's force into the hub (PLAN 3.5). No friction here.
        if (!(flags[i] & NodeHub)) {
            const Vec3 dx = m_dx[i];
            const Vec3 tang = dx - nrm * dot(dx, nrm);
            const float tl = length(tang);
            const float lim = friction * push;
            const Vec3 cut = tl <= lim ? tang : (tl > 1.0e-9f ? tang * (lim / tl) : Vec3());
            x[i] -= cut;
            m_dx[i] -= cut;
        }
        m_contactJ += nrm * (push * nmass[i] * invH);
        // What the contact took out of the speed the node brought with it
        // (v is still the predicted velocity here). Not the change of
        // (x - xp) across this fix: the beams pushed the node into the wall
        // earlier in the same sub step, and a joint solve would have cancelled
        // that push against the wall without any speed - counting it read
        // ten times the real loss at the bottom of a crush.
        {
            const Vec3 dv = (x[i] - x0) * invH;               // the fix as a change of speed
            const float vn = std::max(0.0f, -dot(v[i], nrm));  // speed into the surface
            const float an = std::min(vn, std::max(0.0f, dot(dv, nrm)));
            float loss = 0.5f * (vn * vn - (vn - an) * (vn - an));
            const Vec3 vt = v[i] - nrm * dot(v[i], nrm);
            const float vtl = length(vt);
            if (vtl > 1.0e-6f) {
                const Vec3 dir = vt * (1.0f / vtl);
                const float at = std::min(vtl, std::max(0.0f, -dot(dv, dir)));
                loss += 0.5f * (vtl * vtl - (vtl - at) * (vtl - at));
            }
            m_contactLoss += nmass[i] * loss;
        }
        ++m_contactCount;
        if (keepRubs && !(flags[i] & NodeHub) && travelIn > 0.0f) {
            const Vec3 went = m_dx[i] - nrm * dot(m_dx[i], nrm);
            const float along = length(went), N = travelIn * nmass[i] * invH;
            SoftRub r;
            r.node = (int)i;
            r.at = x[i] - nrm * radius[i];
            r.n = nrm * N;
            r.slid = went;
            r.work = friction * N * along * invH;
            rubbed(r);
        }
    }
}

void SoftBody::rubbed(const SoftRub& r) {
    for (SoftRub& q : rubs)
        if (q.node == r.node) {
            const Vec3 n = q.n + r.n, slid = q.slid + r.slid;
            const float work = q.work + r.work;
            q = r; q.n = n; q.slid = slid; q.work = work;
            return;
        }
    rubs.push_back(r);
}

void SoftBody::finishSubstep(float h) {
    if (!m_awake) return;
    const size_t n = x.size();
    const float invH = 1.0f / h;
    // 4. velocities from what the positions did - from the sub step's own
    // travel, added up as it was made, not from x - xp: a node at rest moves
    // a few hundredths of a millimetre in a sub step, where a position a
    // metre or two from the origin is only good to a few ten-thousandths,
    // and read off the difference the rounding came back as speed every sub
    // step, a random walk that rolled a car off on its free wheels
    for (size_t i = 0; i < n; ++i) { x[i] = xp[i] + m_dx[i]; v[i] = m_dx[i] * invH; }
}

// m/s and 1/s: what lies against something and moves slower than this loses its
// speed at this rate.
static const float kRocking = 0.5f, kRub = 2.0f;

float SoftBody::endStep(float stepDt) {
    for (auto& f : m_force) f = Vec3();
    if (!m_awake) return m_still;
    for (size_t k = 0; k < m_hot.size(); ++k) beams[m_hot[k].index].force = m_hotForce[k];
    bool rests = canSleep ? maxSpeed() < sleepSpeed : restful;
    bool rocks = false;
    if (canSleep && !rests && (m_touching > 0 || m_contactCount > 0)) {
        float most = 0.0f;
        for (int i = 0; i < nodeCount(); ++i) most = std::max(most, lengthSq(went(i)));
        rests = most < sleepSpeed * sleepSpeed;
        // Rocking on two or three points, a thing slides nowhere, and no contact
        // takes anything from it: a door that leaned on its car swung for ever.
        // Sheet and trim rub at the points it stands on.
        if (!rests && most < kRocking * kRocking) {
            const float keep = 1.0f - kRub * stepDt;
            m_contactLoss += kineticEnergy() * (1.0f - keep * keep);
            for (Vec3& vi : v) vi *= keep;
        }
        // A bonnet on two of its corners, a door leant on the car: it rocks where
        // it is, slow again and again. A small swing holds its clock and does not
        // set it back, or it would be watched for as long as it rocks.
        rocks = most < 4.0f * sleepSpeed * sleepSpeed;
    }
    if (rests) m_still += stepDt;
    else if (!rocks) m_still = 0.0f;
    return m_still;
}

} // namespace pm
