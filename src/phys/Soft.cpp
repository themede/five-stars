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

// ---------------------------------------------------------------- build ----
void SoftBody::clear() {
    x.clear(); xp.clear(); v.clear(); w.clear(); nmass.clear(); radius.clear();
    flags.clear(); ngroup.clear(); beams.clear(); tris.clear();
    m_force.clear(); m_cand.clear(); m_pairs.clear(); m_breaks.clear();
    m_groups.assign(1, SoftGroupStats());
    m_mass = m_plasticWork = m_dampLoss = m_still = 0.0f;
    m_brokenTotal = 0;
    m_awake = true;
}

int SoftBody::addNode(const Vec3& p, float m, float r, int group, uint32_t f) {
    x.push_back(p); xp.push_back(p); v.push_back(Vec3());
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

void SoftBody::finalize() {
    m_mass = 0.0f;
    for (size_t i = 0; i < x.size(); ++i) m_mass += nmass[i];
    m_force.assign(x.size(), Vec3());
    m_breaks.reserve(64);
    m_pairs.reserve(x.size() * 4);
    m_cand.reserve(256);
    buildOrder();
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
    for (Beam& b : beams) {
        const float ws = w[b.a] + w[b.b];
        const float at = b.compliance * invH2;
        b.inv = (ws + at) > 0.0f ? 1.0f / (ws + at) : 0.0f;
        b.kap = (ws > 0.0f && b.damp > 0.0f) ? std::min(b.damp * h, 1.0f / ws) : 0.0f;
        // energy the damping takes, per (m of travel)^2: kap vrel^2 (1 - kap ws / 2)
        b.lossK = b.kap * (1.0f - 0.5f * b.kap * ws) * invH2;
    }
    m_preparedH = h;
}

void SoftBody::transform(const Quat& q, const Vec3& t) {
    for (size_t i = 0; i < x.size(); ++i) {
        x[i] = rotate(q, x[i]) + t;
        xp[i] = x[i];
        v[i] = rotate(q, v[i]);
    }
}

void SoftBody::setVelocity(const Vec3& lin, const Vec3& ang, const Vec3& about) {
    for (size_t i = 0; i < x.size(); ++i) v[i] = lin + cross(ang, x[i] - about);
    wake();
}

void SoftBody::pin(int node, bool on) {
    m_preparedH = 0.0f;
    if (on) { flags[(size_t)node] |= NodePinned; w[(size_t)node] = 0.0f; v[(size_t)node] = Vec3(); }
    else {
        flags[(size_t)node] &= ~NodePinned;
        w[(size_t)node] = nmass[(size_t)node] > 0.0f ? 1.0f / nmass[(size_t)node] : 0.0f;
    }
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
    return m > 0.0f ? c / m : c;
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

float SoftBody::elasticEnergy() const {
    float e = 0.0f;
    for (const Beam& b : beams) {
        if (b.broken || b.compliance <= 0.0f) continue;
        const float L = length(x[b.b] - x[b.a]);
        float C = L - b.rest;
        if (b.kind == BeamKind::Support && C > 0.0f) continue;
        if (b.kind == BeamKind::Limit) {
            const float lo = b.rest0 * b.lmin, hi = b.rest0 * b.lmax;
            C = L < lo ? L - lo : (L > hi ? L - hi : 0.0f);
        }
        e += 0.5f * C * C / b.compliance;
    }
    return e;
}

float SoftBody::maxSpeed() const {
    float m = 0.0f;
    for (const Vec3& vi : v) m = std::max(m, lengthSq(vi));
    return std::sqrt(m);
}

// ------------------------------------------------------------- stepping ----
void SoftBody::beginStep(const StaticWorld& world, float stepDt) {
    m_contactCount = 0;
    m_contactJ = Vec3();
    if (x.empty()) return;
    Vec3 lo(1e30f), hi(-1e30f);
    float vmax = 0.0f;
    for (size_t i = 0; i < x.size(); ++i) {
        lo = minV(lo, x[i] - Vec3(radius[i]));
        hi = maxV(hi, x[i] + Vec3(radius[i]));
        vmax = std::max(vmax, lengthSq(v[i]));
    }
    m_lo = lo; m_hi = hi;
    m_pairs.clear();
    if (!m_awake || !collideWorld) return;

    // Margin: the furthest any node can get this step, plus a little for the
    // body flexing under the hit. Pairs outside it cannot touch before the
    // next outer step rebuilds the list.
    const float reach = std::sqrt(vmax) * stepDt * 1.5f + 0.05f;
    m_cand.clear();
    world.query(lo - Vec3(reach), hi + Vec3(reach), m_cand);
    SurfaceHit hit;
    for (size_t i = 0; i < x.size(); ++i) {
        if (!(flags[i] & NodeSurface) || w[i] <= 0.0f) continue;
        const float r = radius[i];
        const float mi = std::sqrt(lengthSq(v[i])) * stepDt * 1.5f + 0.04f;
        if (world.sphereVsGround(x[i], r, mi, hit)) m_pairs.push_back({ (uint16_t)i, -1 });
        for (int s : m_cand) {
            const StaticShape& sh = world.shape(s);
            if (x[i].x + r + mi < sh.lo.x || x[i].x - r - mi > sh.hi.x ||
                x[i].y + r + mi < sh.lo.y || x[i].y - r - mi > sh.hi.y ||
                x[i].z + r + mi < sh.lo.z || x[i].z - r - mi > sh.hi.z) continue;
            if (world.sphereVs(s, x[i], r, mi, hit)) m_pairs.push_back({ (uint16_t)i, s });
        }
    }
}

void SoftBody::predict(float h, const Vec3& g) {
    if (!m_awake) return;
    const size_t n = x.size();
    // 1. predict
    for (size_t i = 0; i < n; ++i) {
        xp[i] = x[i];
        if (w[i] <= 0.0f) { v[i] = Vec3(); continue; }
        v[i] += (g + m_force[i] * w[i]) * h;
        x[i] += v[i] * h;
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
    float dampLoss = 0.0f;
    const size_t nb = m_order.size();
    for (size_t k = 0; k < nb; ++k) {
        const size_t bi = m_order[k];
        Beam& b = beams[bi];
        if (b.broken) continue;
        const float wa = w[b.a], wb = w[b.b];
        if (b.inv <= 0.0f) continue;
        Vec3 d = x[b.b] - x[b.a];
        const float L2 = lengthSq(d);
        if (L2 < 1.0e-14f) continue;
        const float L = std::sqrt(L2);
        d = d * (1.0f / L);
        float C;
        if (b.kind == BeamKind::Limit) {
            const float lo = b.rest0 * b.lmin, hi = b.rest0 * b.lmax;
            if (L < lo) C = L - lo;
            else if (L > hi) C = L - hi;
            else { b.force = 0.0f; C = 0.0f; }
        } else {
            C = L - b.rest;
            if (b.kind == BeamKind::Support && C > 0.0f) { b.force = 0.0f; C = 0.0f; }
        }
        float dl = 0.0f;
        if (C != 0.0f) {
            dl = -C * b.inv;
            float F = -dl * invH2;                  // + = tension
            bool flowed = false;
            if (b.yt > 0.0f && F > b.yt) { F = b.yt; flowed = true; }
            else if (b.yc > 0.0f && F < -b.yc) { F = -b.yc; flowed = true; }
            if (flowed) {
                dl = -F * h * h;
                // The length the beam ends this sub step at, and the length
                // it would have to have to carry F elastically: the gap
                // between that and its old rest length is metal that moved
                // for good.
                const float Lafter = L + (wa + wb) * dl;
                const float newRest = Lafter - F * b.compliance;
                const float dRest = newRest - b.rest;
                const float work = std::fabs(F * dRest);
                m_plasticWork += work;
                m_groups[(size_t)b.group].plasticWork += work;
                b.rest = std::max(newRest, b.rest0 * 0.05f);
                if (b.harden > 0.0f) {
                    const float grow = 1.0f + b.harden * std::fabs(dRest) / b.rest0;
                    b.yc *= grow; b.yt *= grow;
                }
                if (b.brk > 0.0f && std::fabs(b.rest - b.rest0) > b.brk * b.rest0) {
                    b.broken = 1;
                    ++m_brokenTotal;
                    m_groups[(size_t)b.group].broken++;
                    if (m_breaks.size() < 256) m_breaks.push_back({ (int)bi, b.group, b.kind });
                }
            }
            b.force = F;
        }
        if (b.kap > 0.0f) {
            // Travel along the beam this sub step, after the fix: its length
            // now (L + (wa+wb) dl) less its length at the start of the sub
            // step measured along today's direction.
            const float rel = L + (wa + wb) * dl - dot(xp[b.b] - xp[b.a], d);   // m, + = opening
            dl -= rel * b.kap;                            // pull the ends back together
            dampLoss += b.lossK * rel * rel;
        }
        x[b.a] -= d * (wa * dl);
        x[b.b] += d * (wb * dl);
    }
    m_dampLoss += dampLoss;
}

void SoftBody::solveWorld(const StaticWorld& world, float h) {
    if (!m_awake) return;
    const float invH = 1.0f / h;
    // 3. the world: push out, positional friction against the step's travel
    SurfaceHit hit;
    for (const NodeShape& p : m_pairs) {
        const size_t i = p.node;
        const bool ok = p.shape < 0 ? world.sphereVsGround(x[i], radius[i], 0.0f, hit)
                                    : world.sphereVs(p.shape, x[i], radius[i], 0.0f, hit);
        if (!ok || hit.depth <= 0.0f) continue;
        const Vec3 nrm = hit.normal;
        x[i] += nrm * hit.depth;
        const Vec3 dx = x[i] - xp[i];
        const Vec3 tang = dx - nrm * dot(dx, nrm);
        const float tl = length(tang);
        const float lim = friction * hit.depth;
        if (tl <= lim) x[i] -= tang;
        else if (tl > 1.0e-9f) x[i] -= tang * (lim / tl);
        m_contactJ += nrm * (hit.depth * nmass[i] * invH);
        ++m_contactCount;
    }
}

void SoftBody::finishSubstep(float h) {
    if (!m_awake) return;
    const size_t n = x.size();
    const float invH = 1.0f / h;
    // 4. velocities from what the positions did
    for (size_t i = 0; i < n; ++i) v[i] = (x[i] - xp[i]) * invH;
}

void SoftBody::endStep(float stepDt) {
    for (auto& f : m_force) f = Vec3();
    if (!m_awake) return;
    if (canSleep && maxSpeed() < sleepSpeed) {
        m_still += stepDt;
        if (m_still >= sleepTime) sleep();
    } else {
        m_still = 0.0f;
    }
}

} // namespace pm
