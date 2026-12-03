#include "Debris.h"
#include <cmath>

namespace pm {

// Diagonal inertia of a solid box about its own axes.
static inline Vec3 boxInertia(float mass, const Vec3& h) {
    const float m3 = std::max(mass, 0.01f) / 3.0f;
    return Vec3(std::max(m3 * (h.y * h.y + h.z * h.z), 1.0e-4f),
                std::max(m3 * (h.x * h.x + h.z * h.z), 1.0e-4f),
                std::max(m3 * (h.x * h.x + h.y * h.y), 1.0e-4f));
}

static void applyImpulse(DebrisPiece& p, const Vec3& I, const Vec3& j, const Vec3& at) {
    p.vel += j * (1.0f / std::max(p.mass, 0.01f));
    const Quat qi = conjugate(p.rot);
    const Vec3 rb = rotate(qi, at - p.pos);
    const Vec3 jb = rotate(qi, j);
    const Vec3 tb = cross(rb, jb);
    Vec3 wb = rotate(qi, p.angVel);
    wb += Vec3(tb.x / I.x, tb.y / I.y, tb.z / I.z);
    p.angVel = rotate(p.rot, wb);
}

// World-axis extents of a rotated box. Broad phase only.
static Vec3 obbAabb(const Quat& rot, const Vec3& half) {
    const Vec3 x = rotate(rot, Vec3(half.x, 0, 0));
    const Vec3 y = rotate(rot, Vec3(0, half.y, 0));
    const Vec3 z = rotate(rot, Vec3(0, 0, half.z));
    return Vec3(std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x),
                std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z));
}

// The mass a contact at `at` pushing along `n` actually has to move: the linear
// mass plus however much of the spin the lever arm couples in.
static float contactMass(const DebrisPiece& p, const Vec3& I, const Vec3& n, const Vec3& at) {
    const Quat qi = conjugate(p.rot);
    const Vec3 rb = rotate(qi, at - p.pos);
    const Vec3 nb = rotate(qi, n);
    const Vec3 rn = cross(rb, nb);
    const float ang = rn.x * rn.x / I.x + rn.y * rn.y / I.y + rn.z * rn.z / I.z;
    return 1.0f / std::max(1.0f / std::max(p.mass, 0.01f) + ang, 1.0e-6f);
}

void DebrisSystem::init(uint32_t seed, int capacity) {
    m_rng = seed ? seed : 1u;
    m_capacity = std::max(capacity, 8);
    m_pieces.clear();
    m_pieces.reserve((size_t)m_capacity);
    m_lastPairHits = 0;
}

void DebrisSystem::clear() {
    m_pieces.clear();
    m_lastPairHits = 0;
}

void DebrisSystem::wake(DebrisPiece& p) {
    if (!p.active) return;
    p.resting = false;
    p.still = 0.0f;
}

void DebrisSystem::wake(int i) {
    if (i < 0 || i >= (int)m_pieces.size()) return;
    wake(m_pieces[(size_t)i]);
}

void DebrisSystem::impulse(int i, const Vec3& j, const Vec3& at) {
    if (i < 0 || i >= (int)m_pieces.size()) return;
    DebrisPiece& p = m_pieces[(size_t)i];
    if (!p.active) return;
    wake(p);
    applyImpulse(p, boxInertia(p.mass, p.half), j, at);
}

float DebrisSystem::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

int DebrisSystem::live() const {
    int n = 0;
    for (size_t i = 0; i < m_pieces.size(); ++i) if (m_pieces[i].active) ++n;
    return n;
}

int DebrisSystem::moving() const {
    int n = 0;
    for (size_t i = 0; i < m_pieces.size(); ++i)
        if (m_pieces[i].active && !m_pieces[i].resting) ++n;
    return n;
}

float DebrisSystem::groundAt(float x, float z) const {
    return m_groundFn ? m_groundFn(m_groundUser, x, z) : m_groundY;
}

int DebrisSystem::spawn(const DebrisPiece& in) {
    DebrisPiece p = in;
    p.active = true;
    p.resting = false;
    p.still = 0.0f;
    p.age = 0.0f;
    p.wet = false;
    p.onHull = false;
    p.skipHull = false;

    for (size_t i = 0; i < m_pieces.size(); ++i) {
        if (!m_pieces[i].active) { m_pieces[i] = p; return (int)i; }
    }
    if ((int)m_pieces.size() < m_capacity) {
        m_pieces.push_back(p);
        return (int)m_pieces.size() - 1;
    }

    // Full. Sacrifice something that has already stopped moving and is the
    // least interesting thing on the ground - never a piece still in the air,
    // and never a pinned crate that is part of the street.
    int victim = -1;
    float bestAge = -1.0f;
    for (size_t i = 0; i < m_pieces.size(); ++i) {
        if (m_pieces[i].pinned || !m_pieces[i].resting) continue;
        if (m_pieces[i].age > bestAge) { bestAge = m_pieces[i].age; victim = (int)i; }
    }
    if (victim < 0) {
        for (size_t i = 0; i < m_pieces.size(); ++i) {
            if (m_pieces[i].pinned) continue;
            if (m_pieces[i].age > bestAge) { bestAge = m_pieces[i].age; victim = (int)i; }
        }
    }
    if (victim < 0) return -1;
    m_pieces[(size_t)victim] = p;
    return victim;
}

void DebrisSystem::spawnShards(const Vec3& center, const Vec3& u, const Vec3& v,
                               const Vec3& normal, float burst, int count,
                               const Vec3& tint) {
    const float ul = length(u), vl = length(v);
    const Vec3 un = normalizeSafe(u, Vec3(1, 0, 0));
    const Vec3 vn = normalizeSafe(v, Vec3(0, 1, 0));
    const Vec3 n  = normalizeSafe(normal, Vec3(0, 1, 0));

    for (int i = 0; i < count; ++i) {
        DebrisPiece s;
        const float a = rndSigned(), b = rndSigned();
        s.pos = center + un * (a * ul) + vn * (b * vl);
        // Toughened glass leaves the frame as a cloud: mostly outwards, with
        // the edges of the pane flicking further than the middle.
        const float spread = 0.35f + 0.65f * std::max(std::fabs(a), std::fabs(b));
        s.vel = n * (burst * (0.55f + 0.75f * rnd01())) +
                un * (rndSigned() * burst * 0.45f * spread) +
                vn * (rndSigned() * burst * 0.45f * spread) +
                Vec3(0.0f, burst * 0.25f * rnd01(), 0.0f);
        s.angVel = Vec3(rndSigned(), rndSigned(), rndSigned()) * 22.0f;
        const float sz = 0.016f + rnd01() * 0.030f;
        s.half = Vec3(sz, 0.0022f, sz * (0.6f + rnd01() * 0.7f));
        s.rot = Quat::axisAngle(Vec3(rndSigned(), rndSigned() + 0.3f, rndSigned()),
                                rnd01() * TWO_PI);
        s.mass = 0.02f;
        s.restitution = 0.22f;
        s.friction = 0.45f;
        s.kind = DebrisKind::Shard;
        s.tint = tint;
        s.life = 5.0f + rnd01() * 3.0f;
        spawn(s);
    }
}

// One contact point: stop it sinking, bounce what is left, and rub off the
// sliding. Restitution is killed at low closing speed or the piece jitters on
// the ground for ever instead of coming to rest.
void DebrisSystem::hitSolid(DebrisPiece& p, const SolidBox& b, float dt,
                            const Vec3& surf, int hull) {
    if (b.half.x <= 0.0f || b.half.y <= 0.0f) return;
    const Vec3 x = rotate(p.rot, Vec3(p.half.x, 0, 0));
    const Vec3 y = rotate(p.rot, Vec3(0, p.half.y, 0));
    const Vec3 z = rotate(p.rot, Vec3(0, 0, p.half.z));
    const Vec3 ext(std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x),
                   std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                   std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z));
    const Vec3 d = p.pos - b.center;
    if (std::fabs(d.x) > b.half.x + ext.x ||
        std::fabs(d.y) > b.half.y + ext.y ||
        std::fabs(d.z) > b.half.z + ext.z)
        return;
    for (int c = 0; c < 8; ++c) {
        const Vec3 local((c & 1) ? p.half.x : -p.half.x,
                         (c & 2) ? p.half.y : -p.half.y,
                         (c & 4) ? p.half.z : -p.half.z);
        const Vec3 wp = p.pos + rotate(p.rot, local);
        const Vec3 fromC = wp - b.center;
        if (std::fabs(fromC.x) > b.half.x ||
            std::fabs(fromC.y) > b.half.y ||
            std::fabs(fromC.z) > b.half.z)
            continue;
        const float px = b.half.x - std::fabs(fromC.x);
        const float py = b.half.y - std::fabs(fromC.y);
        const float pz = b.half.z - std::fabs(fromC.z);
        Vec3 n;
        float pen;
        if (px < py && px < pz)      { n = Vec3(signf(fromC.x), 0, 0); pen = px; }
        else if (py < pz)            { n = Vec3(0, signf(fromC.y), 0); pen = py; }
        else                         { n = Vec3(0, 0, signf(fromC.z)); pen = pz; }
        if (hull >= 0) p.onHull = true;
        contact(p, wp, n, pen, dt, surf, hull);
    }
}

void DebrisSystem::hitHull(DebrisPiece& p, const MovingHull& h, float dt, int hull) {
    if (h.half.x <= 0.0f || h.half.y <= 0.0f) return;
    const Vec3 pext = obbAabb(p.rot, p.half);
    const Vec3 hex = obbAabb(h.rot, h.half);
    const Vec3 d = p.pos - h.center;
    if (std::fabs(d.x) > hex.x + pext.x ||
        std::fabs(d.y) > hex.y + pext.y ||
        std::fabs(d.z) > hex.z + pext.z)
        return;

    // Same eight corners as an axis-aligned block, in the hull's own frame
    // so a car pointing down the street is a car, not a fat AABB.
    const Quat qi = conjugate(h.rot);
    for (int c = 0; c < 8; ++c) {
        const Vec3 local((c & 1) ? p.half.x : -p.half.x,
                         (c & 2) ? p.half.y : -p.half.y,
                         (c & 4) ? p.half.z : -p.half.z);
        const Vec3 wp = p.pos + rotate(p.rot, local);
        const Vec3 fromC = rotate(qi, wp - h.center);
        if (std::fabs(fromC.x) > h.half.x ||
            std::fabs(fromC.y) > h.half.y ||
            std::fabs(fromC.z) > h.half.z)
            continue;
        const float px = h.half.x - std::fabs(fromC.x);
        const float py = h.half.y - std::fabs(fromC.y);
        const float pz = h.half.z - std::fabs(fromC.z);
        Vec3 nLocal;
        float pen;
        if (px < py && px < pz)      { nLocal = Vec3(signf(fromC.x), 0, 0); pen = px; }
        else if (py < pz)            { nLocal = Vec3(0, signf(fromC.y), 0); pen = py; }
        else                         { nLocal = Vec3(0, 0, signf(fromC.z)); pen = pz; }
        p.onHull = true;
        const Vec3 n = rotate(h.rot, nLocal);
        const Vec3 surf = h.vel + cross(h.angVel, wp - h.center);
        contact(p, wp, n, pen, dt, surf, hull);
    }
}

void DebrisSystem::contact(DebrisPiece& p, const Vec3& worldPoint, const Vec3& n,
                           float penetration, float dt, const Vec3& surf, int hull) {
    const Vec3 I = boxInertia(p.mass, p.half);
    const Vec3 r = worldPoint - p.pos;
    Vec3 pv = p.vel + cross(p.angVel, r);
    const float vn = dot(pv - surf, n);

    p.pos += n * (penetration * 0.55f);

    float invOther = 0.0f;
    if (hull >= 0 && m_hulls && hull < m_hullN)
        invOther = 1.0f / std::max(m_hulls[hull].mass, 1.0f);

    auto react = [&](const Vec3& jWorld) {
        if (hull < 0 || hull >= (int)m_hullJ.size()) return;
        m_hullJ[(size_t)hull] -= jWorld;
        m_hullAt[(size_t)hull] = worldPoint;
    };

    auto grip = [&](float limit) {
        pv = p.vel + cross(p.angVel, r);
        const Vec3 rel = pv - surf;
        const Vec3 tang = rel - n * dot(rel, n);
        const float tl = length(tang);
        if (tl <= 1.0e-4f || limit <= 0.0f) return;
        const Vec3 td = tang * (1.0f / tl);
        const float tmeff = 1.0f / std::max(
            1.0f / contactMass(p, I, td, worldPoint) + invOther, 1.0e-6f);
        const float jt = std::min(tl * tmeff, limit);
        applyImpulse(p, I, td * -jt, worldPoint);
        react(td * -jt);
    };

    if (vn < 0.0f) {
        const float e = (vn > -0.9f) ? 0.0f : p.restitution;
        const float meff = 1.0f / std::max(
            1.0f / contactMass(p, I, n, worldPoint) + invOther, 1.0e-6f);
        const float j = -(1.0f + e) * vn * meff;
        applyImpulse(p, I, n * j, worldPoint);
        react(n * j);
        if (hull >= 0 && hull < (int)m_hullE.size())
            m_hullE[(size_t)hull] += 0.5f * j * std::fabs(vn);
        // Coulomb friction against the sliding that is left — relative to
        // the surface, so a crate on a moving bonnet is carried.
        grip(p.friction * j);
        return;
    }

    // Resting on a moving solid: the bounce already died, but the weight
    // this step still has to grip or the crate is left hanging.
    if (hull >= 0 && penetration > 0.0f) {
        const float N = std::max(p.mass, 0.01f) * 9.81f * std::max(dt, 1.0e-4f);
        grip(p.friction * N);
    }
}

void DebrisSystem::stepPiece(DebrisPiece& p, float dt) {
    p.onHull = false;
    // Air: a pane of glass flutters, a door does not. Area over mass is the
    // whole difference and it is already in the box.
    const Vec3 rel = p.vel - m_wind;
    const float speed = length(rel);
    if (speed > 0.01f) {
        const float area = (p.half.x * p.half.y + p.half.y * p.half.z +
                            p.half.z * p.half.x) * 1.4f;
        const float k = 0.5f * 1.225f * 1.05f * area / std::max(p.mass, 0.01f);
        p.vel -= rel * std::min(k * speed * dt, 0.6f);
    }
    Vec3 buoy;
    if (m_buoyFn && p.kind != DebrisKind::Shard)
        buoy = m_buoyFn(m_buoyUser, p.pos, p.vel, p.mass, p.half);
    p.vel.y += m_gravity * dt;
    p.vel += buoy * dt;
    if (!p.wet && lengthSq(buoy) > 0.5f && m_splashFn) {
        const float spd = length(p.vel);
        if (spd > 1.1f) {
            const float e = saturate((spd - 1.0f) / 7.0f) *
                            saturate(p.mass / 28.0f) * 2.4f;
            if (e > 0.08f) m_splashFn(m_splashUser, p.pos, e);
        }
    }
    p.wet = lengthSq(buoy) > 0.5f;
    p.angVel *= std::max(1.0f - 0.35f * dt, 0.0f);

    p.pos += p.vel * dt;
    const Quat wq(p.angVel.x * 0.5f * dt, p.angVel.y * 0.5f * dt,
                  p.angVel.z * 0.5f * dt, 0.0f);
    const Quat dq = wq * p.rot;
    p.rot = normalize(Quat(p.rot.x + dq.x, p.rot.y + dq.y, p.rot.z + dq.z, p.rot.w + dq.w));

    // ---- ground, corner by corner -----------------------------------------
    // Eight contacts is what makes a flat panel lie flat: a single centre
    // contact has no idea which way up the piece is.
    for (int c = 0; c < 8; ++c) {
        const Vec3 local((c & 1) ? p.half.x : -p.half.x,
                         (c & 2) ? p.half.y : -p.half.y,
                         (c & 4) ? p.half.z : -p.half.z);
        const Vec3 wp = p.pos + rotate(p.rot, local);
        const float g = groundAt(wp.x, wp.z);
        if (wp.y >= g) continue;
        contact(p, wp, Vec3(0, 1, 0), g - wp.y, dt);
    }

    // ---- world boxes -------------------------------------------------------
    // Same eight corners as the ground. A crate against a wall lies on a face
    // instead of hovering a bounding-sphere away from it; a plank on a kerb
    // tips if it only has an edge on the lip.
    if (m_blocks) {
        for (size_t bi = 0; bi < m_blocks->size(); ++bi)
            hitSolid(p, (*m_blocks)[bi], dt);
    }
    if (!p.skipHull) {
        for (int i = 0; i < m_hullN && m_hulls; ++i)
            hitHull(p, m_hulls[i], dt, i);
    }
    p.skipHull = false;

    // ---- sleep -------------------------------------------------------------
    // Water that is still lifting (or dragging in a current) is work. Sleeping
    // here would freeze a crate halfway to the surface. `buoy` was the extra
    // this step already applied.
    const float motion = length(p.vel) + length(p.angVel) * 0.25f;
    if (p.onHull || lengthSq(buoy) > 2.5f) {
        p.still = 0.0f;
    } else if (motion < 0.30f) {
        p.still += dt;
        if (p.still > 0.35f) {
            p.resting = true;
            p.vel = Vec3();
            p.angVel = Vec3();
        }
    } else {
        p.still = 0.0f;
    }
}

// Separating-axis test of two oriented boxes. `nrm` points from A toward B,
// `pen` is the overlap along it, `at` is a point in the middle of the overlap.
// False if they do not touch. The fifteen axes are the three faces of each
// box and the nine edge crosses; a zero-length cross is two parallel edges
// and is skipped.
static bool satOBB(const DebrisPiece& a, const DebrisPiece& b,
                   Vec3& nrm, float& pen, Vec3& at) {
    const Vec3 ax[3] = {
        rotate(a.rot, Vec3(1, 0, 0)),
        rotate(a.rot, Vec3(0, 1, 0)),
        rotate(a.rot, Vec3(0, 0, 1))
    };
    const Vec3 bx[3] = {
        rotate(b.rot, Vec3(1, 0, 0)),
        rotate(b.rot, Vec3(0, 1, 0)),
        rotate(b.rot, Vec3(0, 0, 1))
    };
    const Vec3 d = b.pos - a.pos;

    float best = 1.0e9f;
    Vec3  bestN;
    float bestRa = 0.0f;

    auto consider = [&](const Vec3& axis) -> bool {
        const float al = length(axis);
        if (al < 1.0e-5f) return true;
        const Vec3 u = axis * (1.0f / al);
        const float ra = a.half.x * std::fabs(dot(ax[0], u)) +
                         a.half.y * std::fabs(dot(ax[1], u)) +
                         a.half.z * std::fabs(dot(ax[2], u));
        const float rb = b.half.x * std::fabs(dot(bx[0], u)) +
                         b.half.y * std::fabs(dot(bx[1], u)) +
                         b.half.z * std::fabs(dot(bx[2], u));
        const float dist = dot(d, u);
        const float o = ra + rb - std::fabs(dist);
        if (o <= 0.0f) return false;
        if (o < best) {
            best = o;
            bestN = u * (dist >= 0.0f ? 1.0f : -1.0f);
            bestRa = ra;
        }
        return true;
    };

    for (int i = 0; i < 3; ++i) if (!consider(ax[i])) return false;
    for (int i = 0; i < 3; ++i) if (!consider(bx[i])) return false;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (!consider(cross(ax[i], bx[j]))) return false;

    nrm = bestN;
    pen = best;
    at = a.pos + nrm * (bestRa - pen * 0.5f);
    return true;
}

// Two pieces occupying the same space. The ground solve is eight corners; this
// one is SAT between the two oriented boxes, so a crate sits on another crate
// instead of hovering on a pair of bounding spheres.
void DebrisSystem::collidePieces() {
    const int n = (int)m_pieces.size();
    for (int i = 0; i < n; ++i) {
        DebrisPiece& a = m_pieces[(size_t)i];
        if (!a.active) continue;
        const Vec3 aext = obbAabb(a.rot, a.half);
        if (aext.x + aext.y + aext.z < 1.0e-4f) continue;

        for (int j = i + 1; j < n; ++j) {
            DebrisPiece& b = m_pieces[(size_t)j];
            if (!b.active) continue;
            if (a.resting && b.resting) continue;

            const Vec3 bext = obbAabb(b.rot, b.half);
            if (bext.x + bext.y + bext.z < 1.0e-4f) continue;

            const Vec3 gap(std::fabs(b.pos.x - a.pos.x) - (aext.x + bext.x),
                           std::fabs(b.pos.y - a.pos.y) - (aext.y + bext.y),
                           std::fabs(b.pos.z - a.pos.z) - (aext.z + bext.z));
            if (gap.x > 0.0f || gap.y > 0.0f || gap.z > 0.0f) continue;

            Vec3 nrm, at;
            float pen = 0.0f;
            if (!satOBB(a, b, nrm, pen, at)) continue;

            const float ma = std::max(a.mass, 0.01f);
            const float mb = std::max(b.mass, 0.01f);
            const float inv = 1.0f / (ma + mb);
            a.pos -= nrm * (pen * mb * inv);
            b.pos += nrm * (pen * ma * inv);

            const Vec3 va = a.vel + cross(a.angVel, at - a.pos);
            const Vec3 vb = b.vel + cross(b.angVel, at - b.pos);
            const float vn = dot(vb - va, nrm);
            if (vn >= -0.02f) {
                ++m_lastPairHits;
                continue;
            }

            const float e = 0.5f * (a.restitution + b.restitution);
            const Vec3 Ia = boxInertia(a.mass, a.half);
            const Vec3 Ib = boxInertia(b.mass, b.half);
            const float meffA = contactMass(a, Ia, nrm, at);
            const float meffB = contactMass(b, Ib, nrm, at);
            const float jn = -(1.0f + e) * vn / std::max(1.0f / meffA + 1.0f / meffB, 1.0e-6f);

            applyImpulse(a, Ia, nrm * -jn, at);
            applyImpulse(b, Ib, nrm *  jn, at);

            const Vec3 va2 = a.vel + cross(a.angVel, at - a.pos);
            const Vec3 vb2 = b.vel + cross(b.angVel, at - b.pos);
            const Vec3 rel = vb2 - va2;
            const Vec3 tang = rel - nrm * dot(rel, nrm);
            const float tl = length(tang);
            if (tl > 1.0e-4f) {
                const Vec3 td = tang * (1.0f / tl);
                const float tA = contactMass(a, Ia, td, at);
                const float tB = contactMass(b, Ib, td, at);
                const float mu = 0.5f * (a.friction + b.friction);
                const float jt = std::min(tl / std::max(1.0f / tA + 1.0f / tB, 1.0e-6f),
                                          mu * jn);
                applyImpulse(a, Ia, td *  jt, at);
                applyImpulse(b, Ib, td * -jt, at);
            }

            if (jn > 0.08f) {
                wake(a);
                wake(b);
            }
            ++m_lastPairHits;
        }
    }
}

Vec3 DebrisSystem::hullImpulse(int i) const {
    if (i < 0 || i >= (int)m_hullJ.size()) return Vec3();
    return m_hullJ[(size_t)i];
}

Vec3 DebrisSystem::hullPoint(int i) const {
    if (i < 0 || i >= (int)m_hullAt.size()) return Vec3();
    return m_hullAt[(size_t)i];
}

float DebrisSystem::hullEnergy(int i) const {
    if (i < 0 || i >= (int)m_hullE.size()) return 0.0f;
    return m_hullE[(size_t)i];
}

void DebrisSystem::wakeOnHulls() {
    if (!m_hulls || m_hullN <= 0) return;
    for (size_t i = 0; i < m_pieces.size(); ++i) {
        DebrisPiece& p = m_pieces[i];
        if (!p.active || !p.resting) continue;
        const float r = std::max(p.half.x, std::max(p.half.y, p.half.z)) * 1.75f;
        for (int h = 0; h < m_hullN; ++h) {
            const MovingHull& hull = m_hulls[h];
            const Vec3 ext = obbAabb(hull.rot, hull.half);
            const Vec3 d = p.pos - hull.center;
            if (std::fabs(d.x) > ext.x + r ||
                std::fabs(d.y) > ext.y + r ||
                std::fabs(d.z) > ext.z + r)
                continue;
            wake(p);
            break;
        }
    }
}

void DebrisSystem::update(float dt) {
    if (dt <= 0.0f) return;
    m_lastPairHits = 0;
    m_hullJ.assign((size_t)m_hullN, Vec3());
    m_hullAt.assign((size_t)m_hullN, Vec3());
    m_hullE.assign((size_t)m_hullN, 0.0f);
    wakeOnHulls();
    // Debris is light and hits hard corners: a long frame has to be chopped or
    // a shard tunnels through the ground between two positions.
    const int steps = std::min(std::max((int)std::ceil(dt / (1.0f / 120.0f)), 1), 8);
    const float sub = dt / (float)steps;

    for (size_t i = 0; i < m_pieces.size(); ++i) {
        DebrisPiece& p = m_pieces[i];
        if (!p.active) continue;
        p.age += dt;
        if (p.life > 0.0f && p.age >= p.life) p.active = false;
        if (!p.active || !p.resting) continue;
        if (p.kind == DebrisKind::Shard) continue;
        if (m_buoyFn) {
            const Vec3 a = m_buoyFn(m_buoyUser, p.pos, p.vel, p.mass, p.half);
            if (lengthSq(a) > 2.5f) wake(p);
        }
        // A gale is a force on the face, not a suggestion. Sleep through a
        // breeze; a storm that beats the grip has to start the slide.
        const float area = (p.half.x * p.half.y + p.half.y * p.half.z +
                            p.half.z * p.half.x) * 1.4f;
        const float q = 0.5f * 1.225f * 1.05f * area * lengthSq(m_wind);
        const float hold = p.friction * std::max(p.mass, 0.01f) * 9.81f * 0.50f;
        if (q > hold) wake(p);
    }

    for (int s = 0; s < steps; ++s) {
        for (size_t i = 0; i < m_pieces.size(); ++i) {
            DebrisPiece& p = m_pieces[i];
            if (!p.active || p.resting) continue;
            stepPiece(p, sub);
        }
        collidePieces();
    }
}

} // namespace pm
