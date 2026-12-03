// =============================================================================
//  Rigid.cpp - XPBD rigid bodies: integration, joints with limits and motors,
//              contacts against the static world and against each other.
// =============================================================================
#include "Rigid.h"
#include <algorithm>
#include <cmath>

namespace pm {

// ------------------------------------------------------------ mass -------
float rigidVolume(const RigidBody& b) {
    switch (b.shape) {
    case RigidShapeKind::Sphere:  return 4.0f / 3.0f * PI * b.radius * b.radius * b.radius;
    case RigidShapeKind::Capsule: return PI * b.radius * b.radius * (2.0f * b.half.y) +
                                         4.0f / 3.0f * PI * b.radius * b.radius * b.radius;
    case RigidShapeKind::Box:     return 8.0f * b.half.x * b.half.y * b.half.z;
    }
    return 0.0f;
}

void rigidSetMass(RigidBody& b, float m) {
    if (m <= 0.0f || b.kinematic) { b.invMass = 0.0f; b.invI = Vec3(); return; }
    b.invMass = 1.0f / m;
    Vec3 I;
    switch (b.shape) {
    case RigidShapeKind::Sphere: {
        const float i = 0.4f * m * b.radius * b.radius;
        I = Vec3(i, i, i);
        break;
    }
    case RigidShapeKind::Capsule: {
        const float r = b.radius, hl = b.half.y;
        const float vc = PI * r * r * 2.0f * hl, vs = 4.0f / 3.0f * PI * r * r * r;
        const float mc = m * vc / (vc + vs), ms = m - mc;
        const float iy = mc * r * r * 0.5f + ms * 0.4f * r * r;
        const float ix = mc * (r * r * 0.25f + (2.0f * hl) * (2.0f * hl) / 12.0f) +
                         ms * (0.4f * r * r + hl * hl + 0.375f * hl * r);
        I = Vec3(ix, iy, ix);
        break;
    }
    case RigidShapeKind::Box: {
        const Vec3 h = b.half;
        I = Vec3(m / 3.0f * (h.y * h.y + h.z * h.z), m / 3.0f * (h.x * h.x + h.z * h.z),
                 m / 3.0f * (h.x * h.x + h.y * h.y));
        break;
    }
    }
    b.invI = Vec3(1.0f / std::max(I.x, 1.0e-6f), 1.0f / std::max(I.y, 1.0e-6f),
                  1.0f / std::max(I.z, 1.0e-6f));
}

// World space inverse inertia times a vector.
static inline Vec3 invIw(const RigidBody& b, const Vec3& v) {
    const Vec3 l = rotate(conjugate(b.q), v);
    return rotate(b.q, Vec3(l.x * b.invI.x, l.y * b.invI.y, l.z * b.invI.z));
}
static inline Vec3 Iw(const RigidBody& b, const Vec3& v) {
    const Vec3 l = rotate(conjugate(b.q), v);
    return rotate(b.q, Vec3(b.invI.x > 0 ? l.x / b.invI.x : 0.0f,
                            b.invI.y > 0 ? l.y / b.invI.y : 0.0f,
                            b.invI.z > 0 ? l.z / b.invI.z : 0.0f));
}

float rigidInvMassAt(const RigidBody& b, const Vec3& r, const Vec3& n) {
    if (b.invMass <= 0.0f) return 0.0f;
    const Vec3 rn = cross(r, n);
    return b.invMass + dot(rn, invIw(b, rn));
}

float rigidInvInertiaAbout(const RigidBody& b, const Vec3& axis) {
    if (b.invMass <= 0.0f) return 0.0f;
    return dot(axis, invIw(b, axis));
}

static inline void spin(Quat& q, const Vec3& d) {
    const Quat dq = Quat(d.x, d.y, d.z, 0.0f) * q;
    q.x += 0.5f * dq.x; q.y += 0.5f * dq.y; q.z += 0.5f * dq.z; q.w += 0.5f * dq.w;
    q = normalize(q);
}

void rigidApplyPositional(RigidBody& b, const Vec3& p, const Vec3& r) {
    if (b.invMass <= 0.0f) return;
    b.x += p * b.invMass;
    spin(b.q, invIw(b, cross(r, p)));
}

void rigidApplyAngular(RigidBody& b, const Vec3& p) {
    if (b.invMass <= 0.0f) return;
    spin(b.q, invIw(b, p));
}

// Rotation vector of a unit quaternion, shortest way round.
static inline Vec3 rotVec(Quat q) {
    if (q.w < 0.0f) { q.x = -q.x; q.y = -q.y; q.z = -q.z; q.w = -q.w; }
    const float s = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z);
    if (s < 1.0e-9f) return Vec3(q.x, q.y, q.z) * 2.0f;
    const float ang = 2.0f * std::atan2(s, q.w);
    return Vec3(q.x, q.y, q.z) * (ang / s);
}

// --------------------------------------------------------------- the set --
void RigidSet::clear() {
    m_bodies.clear(); m_joints.clear();
    m_groupBodies.clear(); m_groupJoints.clear(); m_groupCand.clear();
    m_free.clear();
}

int RigidSet::newGroup() {
    m_groupBodies.emplace_back();
    m_groupJoints.emplace_back();
    m_groupCand.emplace_back();
    return (int)m_groupBodies.size() - 1;
}

int RigidSet::addBody(const RigidBody& src) {
    RigidBody b = src;
    b.xp = b.x;
    b.qp = b.q;
    b.alive = true;
    if (b.group < 0 || b.group >= (int)m_groupBodies.size()) b.group = newGroup();
    int idx;
    if (!m_free.empty()) {
        idx = m_free.back();
        m_free.pop_back();
        m_bodies[(size_t)idx] = b;
    } else {
        idx = (int)m_bodies.size();
        m_bodies.push_back(b);
    }
    m_groupBodies[(size_t)b.group].push_back(idx);
    return idx;
}

void RigidSet::removeBody(int i) {
    RigidBody& b = m_bodies[(size_t)i];
    if (!b.alive) return;
    b.alive = false;
    b.awake = false;
    auto& gb = m_groupBodies[(size_t)b.group];
    gb.erase(std::remove(gb.begin(), gb.end(), i), gb.end());
    for (int ji : m_groupJoints[(size_t)b.group]) {
        Joint& j = m_joints[(size_t)ji];
        if (j.a == i || j.b == i) j.broken = true;
    }
    m_free.push_back(i);
}

int RigidSet::addJoint(const Joint& j) {
    m_joints.push_back(j);
    const int idx = (int)m_joints.size() - 1;
    // A joint puts both ends in one group: they solve together and do not
    // collide with each other.
    const int ga = m_bodies[(size_t)j.a].group;
    if (j.b >= 0) {
        const int gb = m_bodies[(size_t)j.b].group;
        if (gb != ga) {
            for (int bi : m_groupBodies[(size_t)gb]) {
                m_bodies[(size_t)bi].group = ga;
                m_groupBodies[(size_t)ga].push_back(bi);
            }
            for (int ji : m_groupJoints[(size_t)gb]) m_groupJoints[(size_t)ga].push_back(ji);
            m_groupBodies[(size_t)gb].clear();
            m_groupJoints[(size_t)gb].clear();
        }
    }
    m_groupJoints[(size_t)ga].push_back(idx);
    return idx;
}

void RigidSet::wakeGroup(int g) {
    for (int bi : m_groupBodies[(size_t)g]) {
        m_bodies[(size_t)bi].awake = true;
        m_bodies[(size_t)bi].still = 0.0f;
    }
}

bool RigidSet::groupAwake(int g) const {
    for (int bi : m_groupBodies[(size_t)g])
        if (m_bodies[(size_t)bi].awake && !m_bodies[(size_t)bi].kinematic) return true;
    return false;
}

static void bodyBounds(const RigidBody& b, Vec3& lo, Vec3& hi) {
    Vec3 e;
    switch (b.shape) {
    case RigidShapeKind::Sphere: e = Vec3(b.radius); break;
    case RigidShapeKind::Capsule: {
        const Vec3 ax = rotate(b.q, Vec3(0, b.half.y, 0));
        e = Vec3(std::fabs(ax.x), std::fabs(ax.y), std::fabs(ax.z)) + Vec3(b.radius);
        break;
    }
    case RigidShapeKind::Box: {
        const Vec3 ax = rotate(b.q, Vec3(1, 0, 0)), ay = rotate(b.q, Vec3(0, 1, 0)),
                   az = rotate(b.q, Vec3(0, 0, 1));
        e = Vec3(std::fabs(ax.x) * b.half.x + std::fabs(ay.x) * b.half.y + std::fabs(az.x) * b.half.z,
                 std::fabs(ax.y) * b.half.x + std::fabs(ay.y) * b.half.y + std::fabs(az.y) * b.half.z,
                 std::fabs(ax.z) * b.half.x + std::fabs(ay.z) * b.half.y + std::fabs(az.z) * b.half.z);
        break;
    }
    }
    lo = b.x - e; hi = b.x + e;
}

void RigidSet::groupBounds(int g, float reach, Vec3& lo, Vec3& hi) const {
    lo = Vec3(1e30f); hi = Vec3(-1e30f);
    for (int bi : m_groupBodies[(size_t)g]) {
        const RigidBody& b = m_bodies[(size_t)bi];
        Vec3 l, h;
        bodyBounds(b, l, h);
        const float r = reach + length(b.v) * (1.0f / 240.0f) * 1.5f;
        lo = minV(lo, l - Vec3(r));
        hi = maxV(hi, h + Vec3(r));
    }
}

float RigidSet::groupCost(int g) const {
    return (float)m_groupBodies[(size_t)g].size() * 8.0f + (float)m_groupJoints[(size_t)g].size() * 6.0f;
}

// Sample spheres a shape is tested with: local centre and radius.
static int samples(const RigidBody& b, Vec3* pts, float* rad) {
    switch (b.shape) {
    case RigidShapeKind::Sphere:
        pts[0] = Vec3(); rad[0] = b.radius;
        return 1;
    case RigidShapeKind::Capsule:
        pts[0] = Vec3(0, -b.half.y, 0); pts[1] = Vec3(); pts[2] = Vec3(0, b.half.y, 0);
        rad[0] = rad[1] = rad[2] = b.radius;
        return 3;
    case RigidShapeKind::Box: {
        int n = 0;
        for (int k = 0; k < 8; ++k) {
            pts[n] = Vec3((k & 1) ? b.half.x : -b.half.x, (k & 2) ? b.half.y : -b.half.y,
                          (k & 4) ? b.half.z : -b.half.z);
            rad[n++] = 0.004f;
        }
        return n;
    }
    }
    return 0;
}

void RigidSet::beginGroup(int g, const StaticWorld& world, float stepDt) {
    auto& cand = m_groupCand[(size_t)g];
    cand.clear();
    for (int bi : m_groupBodies[(size_t)g]) {
        RigidBody& b = m_bodies[(size_t)bi];
        b.hitJ = Vec3();
        b.hitPeak = 0.0f;
        if (!b.awake || b.kinematic) continue;
        Vec3 lo, hi;
        bodyBounds(b, lo, hi);
        const float reach = length(b.v) * stepDt * 1.5f + length(b.w) * stepDt *
                            (length(b.half) + b.radius) + 0.03f;
        lo -= Vec3(reach); hi += Vec3(reach);
        if (world.hasGround()) {
            const float gy = world.groundAt(b.x.x, b.x.z);
            if (lo.y <= gy + 0.05f) cand.push_back({ bi, -1 });
        }
        static thread_local std::vector<int> shapes;
        shapes.clear();
        world.query(lo, hi, shapes);
        for (int s : shapes) cand.push_back({ bi, s });
    }
}

void RigidSet::integrate(const int* groups, int n, float h, const Vec3& g) {
    for (int k = 0; k < n; ++k) {
        for (int bi : m_groupBodies[(size_t)groups[k]]) {
            RigidBody& b = m_bodies[(size_t)bi];
            if (!b.alive) continue;
            b.xp = b.x;
            b.qp = b.q;
            if (!b.awake) continue;
            if (b.invMass > 0.0f) {
                b.v += (g + b.force * b.invMass) * h;
                // torque and the gyroscopic term
                const Vec3 L = Iw(b, b.w);
                b.w += invIw(b, b.torque - cross(b.w, L)) * h;
            }
            b.x += b.v * h;
            spin(b.q, b.w * h);
        }
    }
}

// --------------------------------------------------------------- joints --
// One angular correction: rotate a by +dphi relative to b (world vector).
static float angular(RigidBody& a, RigidBody* b, const Vec3& dphi, float compliance, float h,
                     float maxLambda = 1.0e30f) {
    const float th = length(dphi);
    if (th < 1.0e-7f) return 0.0f;
    const Vec3 n = dphi / th;
    const float wa = rigidInvInertiaAbout(a, n);
    const float wb = b ? rigidInvInertiaAbout(*b, n) : 0.0f;
    const float at = compliance / (h * h);
    if (wa + wb + at <= 0.0f) return 0.0f;
    float dl = th / (wa + wb + at);
    if (dl > maxLambda) dl = maxLambda;
    rigidApplyAngular(a, n * dl);
    if (b) rigidApplyAngular(*b, n * -dl);
    return dl;
}

// Bring world points pa (on a) and pb (on b, or fixed) together.
static float positional(RigidBody& a, RigidBody* b, const Vec3& pa, const Vec3& pb,
                        float compliance, float h) {
    Vec3 d = pa - pb;
    const float c = length(d);
    if (c < 1.0e-8f) return 0.0f;
    const Vec3 n = d / c;
    const Vec3 ra = pa - a.x;
    const Vec3 rb = b ? pb - b->x : Vec3();
    const float wa = rigidInvMassAt(a, ra, n);
    const float wb = b ? rigidInvMassAt(*b, rb, n) : 0.0f;
    const float at = compliance / (h * h);
    if (wa + wb + at <= 0.0f) return 0.0f;
    const float dl = -c / (wa + wb + at);
    rigidApplyPositional(a, n * dl, ra);
    if (b) rigidApplyPositional(*b, n * -dl, rb);
    return -dl;
}

// Child orientation relative to the parent frame, split into swing (moves X)
// and twist (about X).
static void swingTwist(const Quat& r, Quat& swing, Quat& twist) {
    twist = Quat(r.x, 0.0f, 0.0f, r.w);
    const float l = std::sqrt(twist.x * twist.x + twist.w * twist.w);
    twist = l > 1.0e-9f ? Quat(twist.x / l, 0, 0, twist.w / l) : Quat::identity();
    swing = r * conjugate(twist);
}

void RigidSet::solveJoints(const int* groups, int n, float h) {
    for (int k = 0; k < n; ++k) {
        for (int ji : m_groupJoints[(size_t)groups[k]]) {
            Joint& j = m_joints[(size_t)ji];
            if (j.broken) continue;
            RigidBody& a = m_bodies[(size_t)j.a];
            RigidBody* b = j.b >= 0 ? &m_bodies[(size_t)j.b] : nullptr;
            if (!a.awake && (!b || !b->awake)) continue;

            const Quat Qa = a.q * j.fa;
            const Quat Qb = b ? b->q * j.fb : j.fb;

            // Orientation first, then the point: the point correction then
            // works on the final turn of both bodies.
            const Quat R = conjugate(Qb) * Qa;           // a's frame in b's
            Quat want = R;
            bool limited = false;
            if (j.kind == JointKind::Fixed) {
                want = Quat::identity();
                limited = true;
            } else if (j.kind != JointKind::Ball || j.swingY < PI || j.swingZ < PI ||
                       j.twistMin > -PI || j.twistMax < PI) {
                Quat sw, tw;
                swingTwist(R, sw, tw);
                // Swing as a rotation vector in the parent's YZ plane.
                Vec3 s = rotVec(sw);
                float sy = s.y, sz = s.z;
                float limY = j.swingY, limZ = j.swingZ;
                if (j.kind == JointKind::Hinge) limY = limZ = 0.0f;
                const float ey = limY > 1.0e-4f ? sy / limY : (std::fabs(sy) > 1.0e-6f ? 1.0e6f : 0.0f);
                const float ez = limZ > 1.0e-4f ? sz / limZ : (std::fabs(sz) > 1.0e-6f ? 1.0e6f : 0.0f);
                const float e2 = ey * ey + ez * ez;
                if (e2 > 1.0f) {
                    if (limY <= 1.0e-4f && limZ <= 1.0e-4f) { sy = sz = 0.0f; }
                    else if (limY <= 1.0e-4f) { sy = 0.0f; sz = clampf(sz, -limZ, limZ); }
                    else if (limZ <= 1.0e-4f) { sz = 0.0f; sy = clampf(sy, -limY, limY); }
                    else { const float k2 = 1.0f / std::sqrt(e2); sy *= k2; sz *= k2; }
                    const Vec3 nv(0.0f, sy, sz);
                    const float na = length(nv);
                    sw = na > 1.0e-8f ? Quat::axisAngle(nv / na, na) : Quat::identity();
                    limited = true;
                }
                float tw_ang = 2.0f * std::atan2(tw.x, tw.w);
                tw_ang = wrapPi(tw_ang);
                float tmin = j.twistMin, tmax = j.twistMax;
                if (j.kind == JointKind::Universal) tmin = tmax = 0.0f;
                if (tw_ang < tmin || tw_ang > tmax) {
                    tw_ang = clampf(tw_ang, tmin, tmax);
                    tw = Quat::rotX(tw_ang);
                    limited = true;
                }
                if (limited) want = sw * tw;
            }
            if (limited) {
                // Rotation that takes a's frame from R to `want`, in world.
                const Vec3 dloc = rotVec(want * conjugate(R));
                angular(a, b, rotate(Qb, dloc), 0.0f, h);
            }

            // The muscle.
            if (j.motor) {
                const Quat Qa2 = a.q * j.fa;
                const Quat Qb2 = b ? b->q * j.fb : j.fb;
                const Quat R2 = conjugate(Qb2) * Qa2;
                const Vec3 dloc = rotVec(j.target * conjugate(R2));
                angular(a, b, rotate(Qb2, dloc), j.motorCompliance, h, j.maxTorque * h * h);
            }

            // The point.
            const Vec3 pa = a.x + rotate(a.q, j.pa);
            const Vec3 pb = b ? b->x + rotate(b->q, j.pb) : j.pb;
            const float lam = positional(a, b, pa, pb, 0.0f, h);
            j.lastForce = lam / (h * h);
            if (j.breakForce > 0.0f && j.lastForce > j.breakForce) j.broken = true;
        }
    }
}

// ------------------------------------------------------------- contacts --
static void solveContact(RigidBody& a, RigidBody* b, RigidContact& c, float depth, float h,
                         const Vec3& pa_prevLocal, const Vec3& pb_prevLocal) {
    const float wa = rigidInvMassAt(a, c.ra, c.n);
    const float wb = b ? rigidInvMassAt(*b, c.rb, c.n) : 0.0f;
    if (wa + wb <= 0.0f) return;
    const float dl = depth / (wa + wb);
    rigidApplyPositional(a, c.n * dl, c.ra);
    if (b) rigidApplyPositional(*b, c.n * -dl, c.rb);
    c.lambdaN += dl;
    a.hitJ += c.n * (dl / h);
    if (b) b->hitJ -= c.n * (dl / h);

    // Static friction: undo the sliding of the two contact points this sub
    // step, if the normal push was big enough to hold it.
    const Vec3 paNow = a.x + c.ra;
    const Vec3 paPrev = a.xp + rotate(a.qp, pa_prevLocal);
    Vec3 dp = paNow - paPrev;
    if (b) {
        const Vec3 pbNow = b->x + c.rb;
        const Vec3 pbPrev = b->xp + rotate(b->qp, pb_prevLocal);
        dp -= pbNow - pbPrev;
    }
    const Vec3 dt = dp - c.n * dot(dp, c.n);
    const float tl = length(dt);
    if (tl < 1.0e-9f) return;
    const Vec3 t = dt / tl;
    const float wta = rigidInvMassAt(a, c.ra, t);
    const float wtb = b ? rigidInvMassAt(*b, c.rb, t) : 0.0f;
    if (wta + wtb <= 0.0f) return;
    const float lt = tl / (wta + wtb);
    if (lt < c.friction * c.lambdaN) {
        rigidApplyPositional(a, t * -lt, c.ra);
        if (b) rigidApplyPositional(*b, t * lt, c.rb);
    }
}

void RigidSet::solveStatic(const int* groups, int n, const StaticWorld& world, float h,
                           std::vector<RigidContact>& scratch) {
    Vec3 pts[8];
    float rad[8];
    SurfaceHit hit;
    for (int k = 0; k < n; ++k) {
        for (const Cand& cd : m_groupCand[(size_t)groups[k]]) {
            RigidBody& b = m_bodies[(size_t)cd.body];
            if (!b.awake || b.invMass <= 0.0f) continue;
            const int ns = samples(b, pts, rad);
            for (int s = 0; s < ns; ++s) {
                const Vec3 pw = b.x + rotate(b.q, pts[s]);
                const bool ok = cd.shape < 0 ? world.sphereVsGround(pw, rad[s], 0.0f, hit)
                                             : world.sphereVs(cd.shape, pw, rad[s], 0.0f, hit);
                if (!ok || hit.depth <= 0.0f) continue;
                RigidContact c;
                c.a = cd.body;
                c.b = -1;
                c.shape = cd.shape;
                c.n = hit.normal;
                // The deepest point of the sample sphere, on the body.
                c.ra = (pw - hit.normal * rad[s]) - b.x;
                c.vnBefore = dot(b.pointVel(b.x + c.ra), c.n);
                c.friction = b.friction;
                c.restitution = b.restitution;
                const Vec3 local = rotate(conjugate(b.q), c.ra);
                solveContact(b, nullptr, c, hit.depth, h, local, Vec3());
                b.hitPeak = std::max(b.hitPeak, c.lambdaN / h);
                scratch.push_back(c);
            }
        }
    }
}

// Closest points between segments [p1,q1] and [p2,q2].
static void segSeg(const Vec3& p1, const Vec3& q1, const Vec3& p2, const Vec3& q2,
                   Vec3& c1, Vec3& c2) {
    const Vec3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
    const float a = dot(d1, d1), e = dot(d2, d2), f = dot(d2, r);
    float s, t;
    if (a <= 1.0e-12f && e <= 1.0e-12f) { s = t = 0.0f; }
    else if (a <= 1.0e-12f) { s = 0.0f; t = clampf(f / e, 0.0f, 1.0f); }
    else {
        const float c = dot(d1, r);
        if (e <= 1.0e-12f) { t = 0.0f; s = clampf(-c / a, 0.0f, 1.0f); }
        else {
            const float bb = dot(d1, d2), den = a * e - bb * bb;
            s = den > 1.0e-12f ? clampf((bb * f - c * e) / den, 0.0f, 1.0f) : 0.0f;
            t = (bb * s + f) / e;
            if (t < 0.0f) { t = 0.0f; s = clampf(-c / a, 0.0f, 1.0f); }
            else if (t > 1.0f) { t = 1.0f; s = clampf((bb - c) / a, 0.0f, 1.0f); }
        }
    }
    c1 = p1 + d1 * s;
    c2 = p2 + d2 * t;
}

// One body against another, by sample spheres of `a` against the shape of `b`.
// Fills c.n (out of b, into a), returns depth > 0 on contact.
static int pairContacts(const RigidBody& a, const RigidBody& b, RigidContact* out, float* depth) {
    int n = 0;
    const bool aRound = a.shape != RigidShapeKind::Box, bRound = b.shape != RigidShapeKind::Box;
    if (aRound && bRound) {
        const Vec3 ea = rotate(a.q, Vec3(0, a.shape == RigidShapeKind::Capsule ? a.half.y : 0.0f, 0));
        const Vec3 eb = rotate(b.q, Vec3(0, b.shape == RigidShapeKind::Capsule ? b.half.y : 0.0f, 0));
        Vec3 ca, cb;
        segSeg(a.x - ea, a.x + ea, b.x - eb, b.x + eb, ca, cb);
        const Vec3 d = ca - cb;
        const float l = length(d);
        const float dep = a.radius + b.radius - l;
        if (dep <= 0.0f) return 0;
        const Vec3 nn = l > 1.0e-8f ? d / l : Vec3(0, 1, 0);
        out[0].n = nn;
        out[0].ra = (ca - nn * a.radius) - a.x;
        out[0].rb = (cb + nn * b.radius) - b.x;
        depth[0] = dep;
        return 1;
    }
    Vec3 pts[8];
    float rad[8];
    if (bRound) {
        // a is a box: b's samples against a's box, normal flipped.
        const int ns = samples(b, pts, rad);
        for (int s = 0; s < ns; ++s) {
            const Vec3 pw = b.x + rotate(b.q, pts[s]);
            Vec3 surf, nn; float dist;
            pointVsBox(pw, a.x, a.half, a.q, surf, nn, dist);
            const float dep = rad[s] - dist;
            if (dep <= 0.0f) continue;
            out[n].n = -nn;
            out[n].ra = surf - a.x;
            out[n].rb = (pw - nn * rad[s]) - b.x;
            depth[n++] = dep;
        }
        return n;
    }
    // b is a box: a's samples against it.
    const int ns = samples(a, pts, rad);
    for (int s = 0; s < ns; ++s) {
        const Vec3 pw = a.x + rotate(a.q, pts[s]);
        Vec3 surf, nn; float dist;
        pointVsBox(pw, b.x, b.half, b.q, surf, nn, dist);
        const float dep = rad[s] - dist;
        if (dep <= 0.0f) continue;
        out[n].n = nn;
        out[n].ra = (pw - nn * rad[s]) - a.x;
        out[n].rb = surf - b.x;
        depth[n++] = dep;
    }
    if (!aRound) {
        // Box against box: b's corners into a as well.
        Vec3 pb[8]; float rb[8];
        const int nb = samples(b, pb, rb);
        for (int s = 0; s < nb && n < 16; ++s) {
            const Vec3 pw = b.x + rotate(b.q, pb[s]);
            Vec3 surf, nn; float dist;
            pointVsBox(pw, a.x, a.half, a.q, surf, nn, dist);
            const float dep = rb[s] - dist;
            if (dep <= 0.0f) continue;
            out[n].n = -nn;
            out[n].ra = surf - a.x;
            out[n].rb = (pw - nn * rb[s]) - b.x;
            depth[n++] = dep;
        }
    }
    return n;
}

void RigidSet::solvePair(int ga, int gb, float h, std::vector<RigidContact>& scratch) {
    RigidContact cs[16];
    float dep[16];
    for (int ia : m_groupBodies[(size_t)ga]) {
        RigidBody& a = m_bodies[(size_t)ia];
        if (!a.alive) continue;
        Vec3 alo, ahi;
        bodyBounds(a, alo, ahi);
        for (int ib : m_groupBodies[(size_t)gb]) {
            RigidBody& b = m_bodies[(size_t)ib];
            if (!b.alive) continue;
            if (!(a.collideMask & b.layer) || !(b.collideMask & a.layer)) continue;
            Vec3 blo, bhi;
            bodyBounds(b, blo, bhi);
            if (alo.x > bhi.x || ahi.x < blo.x || alo.y > bhi.y || ahi.y < blo.y ||
                alo.z > bhi.z || ahi.z < blo.z) continue;
            const int n = pairContacts(a, b, cs, dep);
            for (int k = 0; k < n; ++k) {
                RigidContact c = cs[k];
                c.a = ia; c.b = ib; c.shape = -2;
                c.vnBefore = dot(a.pointVel(a.x + c.ra) - b.pointVel(b.x + c.rb), c.n);
                c.friction = std::sqrt(a.friction * b.friction);
                c.restitution = std::max(a.restitution, b.restitution);
                const Vec3 la = rotate(conjugate(a.q), c.ra), lb = rotate(conjugate(b.q), c.rb);
                if (!a.awake) { a.awake = true; a.still = 0.0f; }
                if (!b.awake) { b.awake = true; b.still = 0.0f; }
                solveContact(a, &b, c, dep[k], h, la, lb);
                a.hitPeak = std::max(a.hitPeak, c.lambdaN / h);
                b.hitPeak = std::max(b.hitPeak, c.lambdaN / h);
                scratch.push_back(c);
            }
        }
    }
}

void RigidSet::updateVelocities(const int* groups, int n, float h) {
    const float inv = 1.0f / h;
    for (int k = 0; k < n; ++k) {
        for (int bi : m_groupBodies[(size_t)groups[k]]) {
            RigidBody& b = m_bodies[(size_t)bi];
            if (!b.alive || !b.awake || b.kinematic) continue;
            b.v = (b.x - b.xp) * inv;
            Quat dq = b.q * conjugate(b.qp);
            Vec3 w = Vec3(dq.x, dq.y, dq.z) * (2.0f * inv);
            if (dq.w < 0.0f) w = -w;
            b.w = w;
        }
    }
}

void RigidSet::velocityPass(std::vector<RigidContact>& contacts, float h, const Vec3& g) {
    const float gh2 = 2.0f * length(g) * h;
    for (RigidContact& c : contacts) {
        if (c.lambdaN <= 0.0f) continue;
        RigidBody& a = m_bodies[(size_t)c.a];
        RigidBody* b = c.b >= 0 ? &m_bodies[(size_t)c.b] : nullptr;
        const Vec3 pa = a.x + c.ra;
        Vec3 vrel = a.pointVel(pa);
        if (b) vrel -= b->pointVel(b->x + c.rb);
        const float vn = dot(c.n, vrel);
        const Vec3 vt = vrel - c.n * vn;
        const float vtl = length(vt);
        Vec3 dv;
        const float fn = c.lambdaN / (h * h);
        if (vtl > 1.0e-7f) dv -= vt * (std::min(h * c.friction * fn, vtl) / vtl);
        const float e = std::fabs(c.vnBefore) <= gh2 ? 0.0f : c.restitution;
        dv += c.n * (-vn + std::max(-e * c.vnBefore, 0.0f));
        const float dl = length(dv);
        if (dl < 1.0e-9f) continue;
        const Vec3 dn = dv / dl;
        const float wa = rigidInvMassAt(a, c.ra, dn);
        const float wb = b ? rigidInvMassAt(*b, c.rb, dn) : 0.0f;
        if (wa + wb <= 0.0f) continue;
        const Vec3 p = dv / (wa + wb);
        a.v += p * a.invMass;
        a.w += invIw(a, cross(c.ra, p));
        if (b) {
            b->v -= p * b->invMass;
            b->w -= invIw(*b, cross(c.rb, p));
        }
    }
}

void RigidSet::endGroup(int g, float stepDt) {
    bool still = true;
    for (int bi : m_groupBodies[(size_t)g]) {
        RigidBody& b = m_bodies[(size_t)bi];
        b.force = Vec3();
        b.torque = Vec3();
        if (!b.alive || !b.awake || b.kinematic) continue;
        if (length(b.v) > sleepSpeed || length(b.w) > sleepSpin) still = false;
    }
    float t = 0.0f;
    for (int bi : m_groupBodies[(size_t)g]) {
        RigidBody& b = m_bodies[(size_t)bi];
        if (!b.alive || !b.awake) continue;
        b.still = still ? b.still + stepDt : 0.0f;
        t = std::max(t, b.still);
    }
    if (still && t >= sleepTime) {
        for (int bi : m_groupBodies[(size_t)g]) {
            RigidBody& b = m_bodies[(size_t)bi];
            if (b.kinematic) continue;
            b.awake = false;
            b.v = Vec3();
            b.w = Vec3();
        }
    }
}

} // namespace pm
