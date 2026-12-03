// =============================================================================
//  Rigid.cpp - rigid bodies: integration, joints with limits and motors,
//              contacts against the static world and against each other,
//              all as rows of one sequential-impulse loop per sub step.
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

// The same from the cached world matrix: what the solver uses, many times a
// sub step. refreshInertia keeps it in step with q.
static inline void refreshInertia(RigidBody& b) {
    // Built exactly symmetric: each off-diagonal entry is computed once and
    // used twice. Rows multiplied out separately differ in the last bit, and
    // that lopsided matrix kept a tower of ten boxes buzzing at 2 mm/s.
    const Vec3 c[3] = { rotate(b.q, Vec3(1, 0, 0)), rotate(b.q, Vec3(0, 1, 0)), rotate(b.q, Vec3(0, 0, 1)) };
    const float d[3] = { b.invI.x, b.invI.y, b.invI.z };
    float m00 = 0, m11 = 0, m22 = 0, m01 = 0, m02 = 0, m12 = 0;
    for (int k = 0; k < 3; ++k) {
        m00 += d[k] * c[k].x * c[k].x;
        m11 += d[k] * c[k].y * c[k].y;
        m22 += d[k] * c[k].z * c[k].z;
        m01 += d[k] * c[k].x * c[k].y;
        m02 += d[k] * c[k].x * c[k].z;
        m12 += d[k] * c[k].y * c[k].z;
    }
    b.iiw[0] = Vec3(m00, m01, m02);
    b.iiw[1] = Vec3(m01, m11, m12);
    b.iiw[2] = Vec3(m02, m12, m22);
}
static inline Vec3 iiw(const RigidBody& b, const Vec3& v) {
    return Vec3(dot(b.iiw[0], v), dot(b.iiw[1], v), dot(b.iiw[2], v));
}
static inline float invMassAtC(const RigidBody& b, const Vec3& r, const Vec3& n) {
    if (b.invMass <= 0.0f) return 0.0f;
    const Vec3 rn = cross(r, n);
    return b.invMass + dot(rn, iiw(b, rn));
}
static inline float invInertiaAboutC(const RigidBody& b, const Vec3& axis) {
    if (b.invMass <= 0.0f) return 0.0f;
    return dot(axis, iiw(b, axis));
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
    m_bodies.clear(); m_joints.clear(); m_memo.clear(); m_jpose.clear();
    m_groupBodies.clear(); m_groupJoints.clear(); m_groupCand.clear(); m_groupShapes.clear();
    m_free.clear();
}

int RigidSet::newGroup() {
    m_groupBodies.emplace_back();
    m_groupJoints.emplace_back();
    m_groupCand.emplace_back();
    m_groupShapes.emplace_back();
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
    if (m_memo.size() < m_bodies.size()) m_memo.resize(m_bodies.size());
    m_memo[(size_t)idx].n = 0;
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
    m_memo[(size_t)i].n = 0;
    m_free.push_back(i);
}

int RigidSet::addJoint(const Joint& j) {
    m_joints.push_back(j);
    m_jpose.emplace_back();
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

void RigidSet::applyImpulse(int i, const Vec3& p, const Vec3& at) {
    RigidBody& b = m_bodies[(size_t)i];
    if (!b.alive || b.invMass <= 0.0f) return;
    if (!b.awake) wakeGroup(b.group);
    b.v += p * b.invMass;
    b.w += invIw(b, cross(at - b.x, p));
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
            rad[n++] = 0.0f;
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
        refreshInertia(b);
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
        // One thread solves a group at a time, so its scratch is its own.
        std::vector<int>& shapes = m_groupShapes[(size_t)g];
        shapes.clear();
        world.query(lo, hi, shapes);
        for (int s : shapes) cand.push_back({ bi, s });
    }
}

void RigidSet::integrateVelocities(const int* groups, int n, float h, const Vec3& g) {
    for (int k = 0; k < n; ++k) {
        for (int bi : m_groupBodies[(size_t)groups[k]]) {
            RigidBody& b = m_bodies[(size_t)bi];
            if (!b.alive || !b.awake || b.invMass <= 0.0f) continue;
            b.v += (g + b.force * b.invMass) * h;
            // torque and the gyroscopic term
            const Vec3 L = Iw(b, b.w);
            b.w += invIw(b, b.torque - cross(b.w, L)) * h;
        }
    }
}

void RigidSet::integratePositions(const int* groups, int n, float h) {
    for (int k = 0; k < n; ++k) {
        for (int bi : m_groupBodies[(size_t)groups[k]]) {
            RigidBody& b = m_bodies[(size_t)bi];
            if (!b.alive) continue;
            b.xp = b.x;
            b.qp = b.q;
            if (!b.awake) continue;
            b.x += b.v * h;
            spin(b.q, b.w * h);
            refreshInertia(b);
        }
    }
    prepareJoints(groups, n);
}

// --------------------------------------------------------------- joints --
// Joints are solved in the same velocity loop as the contacts, with the same
// three steps: warm start (last sub step's impulses), a solve whose drift
// correction is a stiff soft spring, and a relax pass after the move. They
// used to be position projections run after the contacts, and a body held by
// both - a hand on the ground at the end of an arm - crawled: the joint moved
// it after friction had had its say, friction can only stop a speed, not
// take back a move, and the hand walked off at 6 mm/s.
//
// Rows: the point (3 at once), then the angular rows each kind has - locks
// (equal to zero), limits (one sided, speculative near the edge so a fast
// swing stops at the limit instead of past it) and the motor (a spring of
// the muscle's stiffness and damping, its torque capped).
namespace {

struct M3 { Vec3 r0, r1, r2; };

inline Vec3 mul(const M3& m, const Vec3& v) { return Vec3(dot(m.r0, v), dot(m.r1, v), dot(m.r2, v)); }

inline bool inverse(const M3& m, M3& out) {
    const Vec3 c0 = cross(m.r1, m.r2), c1 = cross(m.r2, m.r0), c2 = cross(m.r0, m.r1);
    const float det = dot(m.r0, c0);
    if (std::fabs(det) < 1.0e-20f) return false;
    const float k = 1.0f / det;
    // rows of the inverse are the columns of [c0 c1 c2] / det
    out.r0 = Vec3(c0.x, c1.x, c2.x) * k;
    out.r1 = Vec3(c0.y, c1.y, c2.y) * k;
    out.r2 = Vec3(c0.z, c1.z, c2.z) * k;
    return true;
}

// The mass seen by an impulse at offset r: (1/m) I - [r] I^-1 [r], for one body.
inline void addPointMass(M3& K, const RigidBody& b, const Vec3& r) {
    if (b.invMass <= 0.0f) return;
    const Vec3 e[3] = { Vec3(1, 0, 0), Vec3(0, 1, 0), Vec3(0, 0, 1) };
    Vec3 col[3];
    for (int i = 0; i < 3; ++i) {
        // column i: m^-1 e_i + (I^-1 (r x e_i)) x r
        col[i] = e[i] * b.invMass + cross(iiw(b, cross(r, e[i])), r);
    }
    K.r0 += Vec3(col[0].x, col[1].x, col[2].x);
    K.r1 += Vec3(col[0].y, col[1].y, col[2].y);
    K.r2 += Vec3(col[0].z, col[1].z, col[2].z);
}

struct Soft { float biasRate, massScale, impulseScale; };

inline Soft makeSoft(float hertz, float zeta, float h) {
    if (hertz <= 0.0f) return { 0.0f, 1.0f, 0.0f };
    const float omega = 2.0f * PI * hertz;
    const float a1 = 2.0f * zeta + h * omega;
    const float a2 = h * omega * a1;
    const float a3 = 1.0f / (1.0f + a2);
    return { omega / a1, a2 * a3, a3 };
}

inline void spinBoth(RigidBody& a, RigidBody* b, const Vec3& p) {
    if (a.invMass > 0.0f) a.w += iiw(a, p);
    if (b && b->invMass > 0.0f) b->w -= iiw(*b, p);
}

inline float angMass(const RigidBody& a, const RigidBody* b, const Vec3& u) {
    const float k = invInertiaAboutC(a, u) + (b ? invInertiaAboutC(*b, u) : 0.0f);
    return k > 0.0f ? 1.0f / k : 0.0f;
}

} // namespace

// Child orientation relative to the parent frame, split into swing (moves X)
// and twist (about X).
static void swingTwist(const Quat& r, Quat& swing, Quat& twist) {
    twist = Quat(r.x, 0.0f, 0.0f, r.w);
    const float l = std::sqrt(twist.x * twist.x + twist.w * twist.w);
    twist = l > 1.0e-9f ? Quat(twist.x / l, 0, 0, twist.w / l) : Quat::identity();
    swing = r * conjugate(twist);
}

static JointPose jointPose(const Joint& j, const RigidBody& a, const RigidBody* b) {
    JointPose p;
    p.ra = rotate(a.q, j.pa);
    p.rb = b ? rotate(b->q, j.pb) : Vec3();
    const Quat Qa = a.q * j.fa;
    const Quat Qb = b ? b->q * j.fb : j.fb;
    p.X = rotate(Qb, Vec3(1, 0, 0));
    p.Y = rotate(Qb, Vec3(0, 1, 0));
    p.Z = rotate(Qb, Vec3(0, 0, 1));
    p.Xa = rotate(Qa, Vec3(1, 0, 0));
    // The twist of a swing-twist split turns at the relative spin along the
    // bisector of the two X axes, scaled by 1 / (1 + cos swing): the child's
    // own X alone reads part of a fast swing as twist (a cone joint swung at
    // 30 degrees went 2.7 degrees past its twist limit that way).
    p.T = (p.Xa + p.X) * (1.0f / std::max(1.0f + dot(p.Xa, p.X), 0.05f));
    p.R = conjugate(Qb) * Qa;
    Quat sw, tw;
    swingTwist(p.R, sw, tw);
    const Vec3 s = rotVec(sw);
    p.sy = s.y;
    p.sz = s.z;
    p.twist = wrapPi(2.0f * std::atan2(tw.x, tw.w));
    p.C = (a.x + p.ra) - (b ? b->x + p.rb : j.pb);
    M3 K = { Vec3(), Vec3(), Vec3() };
    addPointMass(K, a, p.ra);
    if (b) addPointMass(K, *b, p.rb);
    M3 Ki;
    p.kOk = inverse(K, Ki);
    if (p.kOk) { p.k0 = Ki.r0; p.k1 = Ki.r1; p.k2 = Ki.r2; }
    return p;
}

void RigidSet::prepareJoints(const int* groups, int n) {
    for (int k = 0; k < n; ++k) {
        for (int ji : m_groupJoints[(size_t)groups[k]]) {
            const Joint& j = m_joints[(size_t)ji];
            if (j.broken) continue;
            const RigidBody& a = m_bodies[(size_t)j.a];
            const RigidBody* b = j.b >= 0 ? &m_bodies[(size_t)j.b] : nullptr;
            if (!a.awake && (!b || !b->awake)) continue;
            m_jpose[(size_t)ji] = jointPose(j, a, b);
        }
    }
}

// One angular row along u: C is the error, growing when the child turns
// about +u relative to the parent. Equality rows drive C to zero; limit rows
// (`limit`) keep C >= 0 with a one-sided impulse.
static void angularRow(RigidBody& a, RigidBody* b, const Vec3& u, float C, float& acc, bool limit,
                       const Soft& soft, bool useBias, float invH) {
    const float m = angMass(a, b, u);
    if (m <= 0.0f) return;
    float bias = 0.0f, ms = 1.0f, is = 0.0f;
    if (limit && C > 0.0f) {
        bias = C * invH;                         // not at the limit yet: reach it, no further
    } else if (useBias) {
        bias = soft.biasRate * C;
        ms = soft.massScale;
        is = soft.impulseScale;
    }
    const Vec3 wr = a.w - (b ? b->w : Vec3());
    float imp = -m * ms * (dot(wr, u) + bias) - is * acc;
    if (limit) {
        const float nacc = std::max(acc + imp, 0.0f);
        imp = nacc - acc;
        acc = nacc;
    } else {
        acc += imp;
    }
    if (imp != 0.0f) spinBoth(a, b, u * imp);
}

// How near a limit a limit row starts to act: inside this it is speculative.
static const float kLimitReach = 0.15f;   // rad

// The angular rows of a joint, their impulses applied along the current axes
// (warm start) or solved.
static void jointAngular(Joint& j, RigidBody& a, RigidBody* b, const JointPose& p, const Soft& soft,
                         bool useBias, float invH, bool warm) {
    auto row = [&](const Vec3& u, float C, float& acc, bool limit) {
        if (warm) { if (acc != 0.0f) spinBoth(a, b, u * acc); }
        else angularRow(a, b, u, C, acc, limit, soft, useBias, invH);
    };
    if (j.kind == JointKind::Fixed) {
        const Vec3 e = rotVec(p.R);
        row(p.X, e.x, j.accLock.x, false);
        row(p.Y, e.y, j.accLock.y, false);
        row(p.Z, e.z, j.accLock.z, false);
    } else {
        // Swing: locked axes, or the ellipse limit.
        float limY = j.swingY, limZ = j.swingZ;
        if (j.kind == JointKind::Hinge) limY = limZ = 0.0f;
        const bool lockY = limY < 1.0e-4f, lockZ = limZ < 1.0e-4f;
        if (lockY) row(p.Y, p.sy, j.accLock.y, false);
        if (lockZ) row(p.Z, p.sz, j.accLock.z, false);
        if (!lockY && !lockZ && (limY < PI || limZ < PI)) {
            // The ellipse rho = |(sy / limY, sz / limZ)| <= 1, pushed back
            // along its gradient, the normal to the rim. Pushed along the
            // radius instead, the push on an ellipse has a part along the rim:
            // a foot whirling round its 45 x 20 degree ankle gained speed at
            // every touch, 50 -> 170 rad/s in a tumble down five steps.
            const float qy = p.sy / limY, qz = p.sz / limZ;
            const float rho = std::sqrt(qy * qy + qz * qz);
            if (rho > 1.0e-6f) {
                const float gy = qy / (limY * rho), gz = qz / (limZ * rho);
                const float gl = std::sqrt(gy * gy + gz * gz);
                const float C = (1.0f - rho) / gl;   // angle to the rim along the normal, to first order
                const Vec3 u = -(p.Y * (gy / gl) + p.Z * (gz / gl));
                if (C < kLimitReach) row(u, C, j.accSwing, true);
                else j.accSwing = 0.0f;
            } else {
                j.accSwing = 0.0f;
            }
        } else if (!lockY && lockZ && limY < PI) {
            // one swing axis free within +-limY
            const float Clo = p.sy + limY, Chi = limY - p.sy;
            if (Clo < kLimitReach) row(p.Y, Clo, j.accSwing, true); else j.accSwing = 0.0f;
            if (Chi < kLimitReach) row(-p.Y, Chi, j.accSwing2, true); else j.accSwing2 = 0.0f;
        } else if (lockY && !lockZ && limZ < PI) {
            const float Clo = p.sz + limZ, Chi = limZ - p.sz;
            if (Clo < kLimitReach) row(p.Z, Clo, j.accSwing, true); else j.accSwing = 0.0f;
            if (Chi < kLimitReach) row(-p.Z, Chi, j.accSwing2, true); else j.accSwing2 = 0.0f;
        }
        // Twist: locked, limited, or free.
        float tmin = j.twistMin, tmax = j.twistMax;
        if (j.kind == JointKind::Universal) tmin = tmax = 0.0f;
        if (tmax - tmin < 1.0e-4f) {
            row(p.T, p.twist - tmin, j.accLock.x, false);
        } else if (tmin > -PI || tmax < PI) {
            const float Clo = p.twist - tmin, Chi = tmax - p.twist;
            if (Clo < kLimitReach) row(p.T, Clo, j.accTwistLo, true); else j.accTwistLo = 0.0f;
            if (Chi < kLimitReach) row(-p.T, Chi, j.accTwistHi, true); else j.accTwistHi = 0.0f;
        }
    }
}

void RigidSet::warmJoints(const int* groups, int n) {
    for (int k = 0; k < n; ++k) {
        for (int ji : m_groupJoints[(size_t)groups[k]]) {
            Joint& j = m_joints[(size_t)ji];
            if (j.broken) continue;
            RigidBody& a = m_bodies[(size_t)j.a];
            RigidBody* b = j.b >= 0 ? &m_bodies[(size_t)j.b] : nullptr;
            if (!a.awake && (!b || !b->awake)) continue;
            const JointPose& p = m_jpose[(size_t)ji];
            // the point
            if (a.invMass > 0.0f) { a.v += j.accP * a.invMass; a.w += iiw(a, cross(p.ra, j.accP)); }
            if (b && b->invMass > 0.0f) { b->v -= j.accP * b->invMass; b->w -= iiw(*b, cross(p.rb, j.accP)); }
            const Soft none = { 0.0f, 1.0f, 0.0f };
            jointAngular(j, a, b, p, none, false, 0.0f, true);
            if (j.motor) spinBoth(a, b, j.accMotor);
        }
    }
}

void RigidSet::solveJoint(Joint& j, const JointPose& p, RigidBody& a, RigidBody* b, float h, bool useBias) {
    const float invH = 1.0f / h;
    const Soft soft = makeSoft(std::min(jointHertz, 0.25f * invH), jointDamping, h);

    // The muscle first, so the limits and the point have the last word.
    if (j.motor) {
        // C = where the child is minus where it should be, in the parent's axes.
        const Vec3 d = rotVec(j.target * conjugate(p.R));
        const float k = j.motorCompliance > 0.0f ? 1.0f / j.motorCompliance : 1.0e9f;
        const float c = std::max(j.motorDamping, 0.0f);
        const float gamma = 1.0f / (h * (c + h * k));
        const float beta = h * k / (c + h * k);
        const Vec3 axes[3] = { p.X, p.Y, p.Z };
        const float Cs[3] = { -d.x, -d.y, -d.z };
        const Vec3 wr = a.w - (b ? b->w : Vec3());
        Vec3 acc = j.accMotor;
        Vec3 add;
        for (int i = 0; i < 3; ++i) {
            const Vec3& u = axes[i];
            const float km = invInertiaAboutC(a, u) + (b ? invInertiaAboutC(*b, u) : 0.0f);
            if (km <= 0.0f) continue;
            const float accU = dot(acc, u);
            const float imp = -(dot(wr, u) + beta * invH * Cs[i] + gamma * accU) / (km + gamma);
            add += u * imp;
        }
        Vec3 nacc = acc + add;
        const float cap = j.maxTorque * h;
        const float l = length(nacc);
        if (l > cap) nacc = nacc * (cap / l);
        spinBoth(a, b, nacc - acc);
        j.accMotor = nacc;
    }

    jointAngular(j, a, b, p, soft, useBias, invH, false);

    // The point.
    if (p.kOk) {
        const M3 Ki = { p.k0, p.k1, p.k2 };
        const Vec3& C = p.C;
        Vec3 vr = a.v + cross(a.w, p.ra);
        if (b) vr -= b->v + cross(b->w, p.rb);
        Vec3 bias;
        float ms = 1.0f, is = 0.0f;
        if (useBias) {
            bias = C * soft.biasRate;
            ms = soft.massScale;
            is = soft.impulseScale;
        }
        const Vec3 P = mul(Ki, vr + bias) * -ms - j.accP * is;
        j.accP += P;
        if (a.invMass > 0.0f) { a.v += P * a.invMass; a.w += iiw(a, cross(p.ra, P)); }
        if (b && b->invMass > 0.0f) { b->v -= P * b->invMass; b->w -= iiw(*b, cross(p.rb, P)); }
    }
    if (!useBias) {
        j.lastForce = length(j.accP) * invH;
        if (j.breakForce > 0.0f && j.lastForce > j.breakForce) {
            j.broken = true;
            j.accP = Vec3(); j.accLock = Vec3(); j.accMotor = Vec3();
            j.accSwing = j.accSwing2 = j.accTwistLo = j.accTwistHi = 0.0f;
        }
    }
}

void RigidSet::solveJoints(const int* groups, int n, float h, bool useBias) {
    // Forward, then (with jointPasses 2) back: one pass in a fixed order hands
    // each joint's correction to the next one along the chain.
    for (int k = 0; k < n; ++k) {
        const std::vector<int>& js = m_groupJoints[(size_t)groups[k]];
        const size_t nj = js.size();
        for (int pass = 0; pass < jointPasses; ++pass) {
            for (size_t i = 0; i < nj; ++i) {
                Joint& j = m_joints[(size_t)js[(pass & 1) ? nj - 1 - i : i]];
                if (j.broken) continue;
                RigidBody& a = m_bodies[(size_t)j.a];
                RigidBody* b = j.b >= 0 ? &m_bodies[(size_t)j.b] : nullptr;
                if (!a.awake && (!b || !b->awake)) continue;
                solveJoint(j, m_jpose[(size_t)js[(pass & 1) ? nj - 1 - i : i]], a, b, h, useBias);
            }
        }
    }
}

// ------------------------------------------------------------- contacts --
// Contacts are found once per outer step, a little before they touch (the
// margin), and solved every sub step at the velocity level: sequential
// impulses, each point starting from the impulse it ended the last step with
// (warm starting), overlap pushed out by a soft spring-damper no faster than
// maxDepenetration, and a relax pass after the move that takes back the speed
// the push-out gave. A box on four corners, a tower of ten, a person lying on
// the ground: the impulses settle to the weight and stay there.
//
// The position-only contact this replaced (one push per point per sub step)
// could not share a box's weight between its corners in one pass: it
// over-pushed the first corners, could not take it back, and every resting
// box rocked; on a slope the excess normal push let friction hold a box that
// should have slid.
//
// A contact is two anchors and a normal: a point on body a (its own local
// coordinates), a point on b (b's local coordinates, or a fixed world point
// on the static world) and the direction from b into a. Its separation at any
// moment is how far apart the anchors are along the normal, negative when
// they overlap, so every sub step sees the gap as the bodies have moved.
static inline Vec3 anchorA(const RigidBody& a, const RigidContact& c) { return a.x + rotate(a.q, c.la); }
static inline Vec3 anchorB(const RigidBody* b, const RigidContact& c) {
    return b ? b->x + rotate(b->q, c.lb) : c.lb;
}

static inline void contactImpulse(RigidBody& a, RigidBody* b, const RigidContact& c, const Vec3& p) {
    if (a.invMass > 0.0f) {
        a.v += p * a.invMass;
        a.w += iiw(a, cross(c.ra, p));
    }
    if (b && b->invMass > 0.0f) {
        b->v -= p * b->invMass;
        b->w -= iiw(*b, cross(c.rb, p));
    }
}

static inline void applyAngular(RigidBody& a, RigidBody* b, const Vec3& p) {
    if (a.invMass > 0.0f) a.w += iiw(a, p);
    if (b && b->invMass > 0.0f) b->w -= iiw(*b, p);
}

static inline Vec3 relVel(const RigidBody& a, const RigidBody* b, const RigidContact& c) {
    Vec3 v = a.v + cross(a.w, c.ra);
    if (b) v -= b->v + cross(b->w, c.rb);
    return v;
}

// ----------------------------------------------------------- box vs box ---
// Separating axes and face clipping: the contact a box resting on a box (or
// on a kerb, a step, a crate) actually has. Corner samples against the other
// box cannot do it: a corner sitting exactly on the other box's edge is as
// near its side face as its top, and gets pushed sideways (a stack of two
// sank 3 cm and was held up only by friction that way).
struct BoxPose { Vec3 c; Vec3 ax[3]; float h[3]; };

static BoxPose boxPose(const Vec3& c, const Quat& q, const Vec3& half) {
    BoxPose p;
    p.c = c;
    p.ax[0] = rotate(q, Vec3(1, 0, 0));
    p.ax[1] = rotate(q, Vec3(0, 1, 0));
    p.ax[2] = rotate(q, Vec3(0, 0, 1));
    p.h[0] = half.x; p.h[1] = half.y; p.h[2] = half.z;
    return p;
}

static inline float boxReach(const BoxPose& b, const Vec3& L) {
    return b.h[0] * std::fabs(dot(b.ax[0], L)) + b.h[1] * std::fabs(dot(b.ax[1], L)) +
           b.h[2] * std::fabs(dot(b.ax[2], L));
}

// Clip polygon `in` (n points) to dot(p, nrm) <= off. Returns the count.
static int clipPlane(const Vec3* in, int n, const Vec3& nrm, float off, Vec3* out) {
    int m = 0;
    for (int i = 0; i < n; ++i) {
        const Vec3& p = in[i];
        const Vec3& q = in[(i + 1) % n];
        const float dp = dot(p, nrm) - off, dq = dot(q, nrm) - off;
        if (dp <= 0.0f) out[m++] = p;
        if ((dp < 0.0f) != (dq < 0.0f) && dp != dq) out[m++] = p + (q - p) * (dp / (dp - dq));
        if (m >= 15) break;
    }
    return m;
}

// Contacts of box A against box B closer than `margin`: points on A (pa) and
// on B (pb), normal from B into A. Returns the count (0 = apart), at most 8.
static int boxBox(const BoxPose& A, const BoxPose& B, Vec3& nOut, Vec3* pa, Vec3* pb, float margin) {
    const Vec3 T = B.c - A.c;
    float best = -1e30f;
    int kind = -1, ia = 0, ib = 0;       // kind 0 = face of A, 1 = face of B, 2 = edges
    Vec3 bestL;
    auto consider = [&](Vec3 L, int k, int i, int j) -> bool {
        const float len = length(L);
        if (len < 1.0e-5f) return true;            // parallel edges: nothing to learn
        L = L / len;
        float d = dot(T, L);
        const float s = std::fabs(d) - (boxReach(A, L) + boxReach(B, L));
        if (s > margin) return false;              // a separating axis
        if (d < 0.0f) L = -L;                      // from A towards B
        // Prefer faces: an edge axis has to be clearly better to win, or a
        // box lying flat would flicker between face and edge contacts.
        const bool better = k == 2 ? s > best * 0.95f + 0.001f : (k == 1 ? s > best * 0.98f + 1.0e-4f : s > best);
        if (better || kind < 0) { best = s; kind = k; ia = i; ib = j; bestL = L; }
        return true;
    };
    for (int i = 0; i < 3; ++i) if (!consider(A.ax[i], 0, i, 0)) return 0;
    for (int j = 0; j < 3; ++j) if (!consider(B.ax[j], 1, 0, j)) return 0;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (!consider(cross(A.ax[i], B.ax[j]), 2, i, j)) return 0;
    if (kind < 0) return 0;

    if (kind == 2) {
        const Vec3 L = bestL;
        Vec3 ea = A.c, eb = B.c;
        for (int k = 0; k < 3; ++k) {
            if (k != ia) ea += A.ax[k] * (A.h[k] * signf(dot(A.ax[k], L)));
            if (k != ib) eb -= B.ax[k] * (B.h[k] * signf(dot(B.ax[k], L)));
        }
        const Vec3 a0 = ea - A.ax[ia] * A.h[ia], a1 = ea + A.ax[ia] * A.h[ia];
        const Vec3 b0 = eb - B.ax[ib] * B.h[ib], b1 = eb + B.ax[ib] * B.h[ib];
        // closest points of two segments
        const Vec3 d1 = a1 - a0, d2 = b1 - b0, r = a0 - b0;
        const float aa = dot(d1, d1), ee = dot(d2, d2), ff = dot(d2, r), cc = dot(d1, r), bb = dot(d1, d2);
        const float den = aa * ee - bb * bb;
        float s = den > 1.0e-12f ? clampf((bb * ff - cc * ee) / den, 0.0f, 1.0f) : 0.0f;
        float t = (bb * s + ff) / std::max(ee, 1.0e-12f);
        if (t < 0.0f) { t = 0.0f; s = clampf(-cc / std::max(aa, 1.0e-12f), 0.0f, 1.0f); }
        else if (t > 1.0f) { t = 1.0f; s = clampf((bb - cc) / std::max(aa, 1.0e-12f), 0.0f, 1.0f); }
        pa[0] = a0 + d1 * s;
        pb[0] = b0 + d2 * t;
        nOut = -L;
        return dot(nOut, pb[0] - pa[0]) > -margin ? 1 : 0;
    }

    // Face contact. Reference box R (whose face is the plane), incident box I.
    const bool refA = kind == 0;
    const BoxPose& R = refA ? A : B;
    const BoxPose& I = refA ? B : A;
    const int ri = refA ? ia : ib;
    const Vec3 L = refA ? bestL : -bestL;          // out of R's face, towards I
    const float refOff = dot(R.c, L) + R.h[ri];
    // Incident face: the face of I most against L.
    int ij = 0;
    float most = 0.0f;
    for (int j = 0; j < 3; ++j) {
        const float d = std::fabs(dot(I.ax[j], L));
        if (d > most) { most = d; ij = j; }
    }
    const Vec3 inN = I.ax[ij] * (dot(I.ax[ij], L) > 0.0f ? -1.0f : 1.0f);
    const int u = (ij + 1) % 3, v = (ij + 2) % 3;
    const Vec3 fc = I.c + inN * I.h[ij];
    const Vec3 U = I.ax[u] * I.h[u], V = I.ax[v] * I.h[v];
    Vec3 poly[16] = { fc - U - V, fc + U - V, fc + U + V, fc - U + V };
    Vec3 tmp[16];
    int np = 4;
    for (int k = 0; k < 3 && np > 0; ++k) {
        if (k == ri) continue;
        const float c0 = dot(R.c, R.ax[k]);
        np = clipPlane(poly, np, R.ax[k], c0 + R.h[k], tmp);
        np = clipPlane(tmp, np, -R.ax[k], -(c0 - R.h[k]), poly);
    }
    // Keep at most four points, spread as wide as the patch: two boxes turned
    // a hair against each other clip to an octagon, eight points close in
    // pairs, and two neighbours both took the impulse one point had last step
    // (a tower of ten buzzed at 2 mm/s that way). Deepest first, then the one
    // farthest from it, then the two that make the biggest quad.
    Vec3 cand[16];
    float dep[16];
    int nc = 0;
    for (int k = 0; k < np; ++k) {
        const float depth = refOff - dot(poly[k], L);
        if (depth <= -margin) continue;
        bool near = false;
        for (int q = 0; q < nc; ++q) {
            const Vec3 d = cand[q] - poly[k];
            if (dot(d, d) < 1.0e-6f) { near = true; if (depth > dep[q]) { cand[q] = poly[k]; dep[q] = depth; } break; }
        }
        if (!near) { cand[nc] = poly[k]; dep[nc] = depth; ++nc; }
    }
    int pick[4] = { -1, -1, -1, -1 };
    int np2 = 0;
    if (nc <= 4) {
        for (int k = 0; k < nc; ++k) pick[np2++] = k;
    } else {
        int i0 = 0;
        for (int k = 1; k < nc; ++k) if (dep[k] > dep[i0]) i0 = k;
        int i1 = -1;
        float best1 = -1.0f;
        for (int k = 0; k < nc; ++k) {
            const Vec3 d = cand[k] - cand[i0];
            if (k != i0 && dot(d, d) > best1) { best1 = dot(d, d); i1 = k; }
        }
        // signed area against the line i0-i1, along L
        int i2 = -1, i3 = -1;
        float hiA = 0.0f, loA = 0.0f;
        for (int k = 0; k < nc; ++k) {
            if (k == i0 || k == i1) continue;
            const float a = dot(cross(cand[i1] - cand[i0], cand[k] - cand[i0]), L);
            if (a > hiA) { hiA = a; i2 = k; }
            if (a < loA) { loA = a; i3 = k; }
        }
        pick[np2++] = i0;
        pick[np2++] = i1;
        if (i2 >= 0) pick[np2++] = i2;
        if (i3 >= 0) pick[np2++] = i3;
    }
    int n = 0;
    for (int q = 0; q < np2; ++q) {
        const int k = pick[q];
        const Vec3 onI = cand[k];
        const Vec3 onR = cand[k] + L * dep[k];
        if (refA) { pa[n] = onR; pb[n] = onI; }
        else      { pa[n] = onI; pb[n] = onR; }
        ++n;
    }
    nOut = refA ? -L : L;                          // from B into A
    return n;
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

// Contacts of body a against body b closer than `margin`: surface points on
// each, normal from b into a. Returns the count, at most 8.
static int pairContacts(const RigidBody& a, const RigidBody& b, Vec3* pa, Vec3* pb, Vec3* nEach,
                        float margin) {
    const bool aRound = a.shape != RigidShapeKind::Box, bRound = b.shape != RigidShapeKind::Box;
    if (!aRound && !bRound) {
        Vec3 n;
        const int k = boxBox(boxPose(a.x, a.q, a.half), boxPose(b.x, b.q, b.half), n, pa, pb, margin);
        for (int i = 0; i < k; ++i) nEach[i] = n;
        return k;
    }
    if (aRound && bRound) {
        const Vec3 ea = rotate(a.q, Vec3(0, a.shape == RigidShapeKind::Capsule ? a.half.y : 0.0f, 0));
        const Vec3 eb = rotate(b.q, Vec3(0, b.shape == RigidShapeKind::Capsule ? b.half.y : 0.0f, 0));
        Vec3 ca, cb;
        segSeg(a.x - ea, a.x + ea, b.x - eb, b.x + eb, ca, cb);
        const Vec3 d = ca - cb;
        const float l = length(d);
        if (a.radius + b.radius - l <= -margin) return 0;
        const Vec3 nn = l > 1.0e-8f ? d / l : Vec3(0, 1, 0);
        nEach[0] = nn;
        pa[0] = ca - nn * a.radius;
        pb[0] = cb + nn * b.radius;
        return 1;
    }
    // One round, one box: the round one's sample spheres against the box.
    const RigidBody& rnd = aRound ? a : b;
    const RigidBody& box = aRound ? b : a;
    Vec3 pts[8];
    float rad[8];
    const int ns = samples(rnd, pts, rad);
    int n = 0;
    for (int s = 0; s < ns; ++s) {
        const Vec3 pw = rnd.x + rotate(rnd.q, pts[s]);
        Vec3 surf, nn;
        float dist;
        pointVsBox(pw, box.x, box.half, box.q, surf, nn, dist);
        if (rad[s] - dist <= -margin) continue;
        const Vec3 onRound = pw - nn * rad[s];    // nn points out of the box
        if (aRound) { nEach[n] = nn;  pa[n] = onRound; pb[n] = surf; }
        else        { nEach[n] = -nn; pa[n] = surf;    pb[n] = onRound; }
        ++n;
    }
    return n;
}

// ------------------------------------------------------ finding contacts --
// One contact point: anchors, effective masses along the normal and two
// tangents, and the impulses it ended last step with if a point of the same
// two bodies was within 2 cm of it then.
void RigidSet::addContact(int ai, int bi, int shape, const Vec3& n, const Vec3& pa, const Vec3& pb,
                          std::vector<RigidContact>& out) {
    RigidBody& a = m_bodies[(size_t)ai];
    RigidBody* b = bi >= 0 ? &m_bodies[(size_t)bi] : nullptr;
    RigidContact c;
    c.a = ai;
    c.b = bi;
    c.shape = shape;
    c.n = n;
    c.la = rotate(conjugate(a.q), pa - a.x);
    c.lb = b ? rotate(conjugate(b->q), pb - b->x) : pb;
    c.ra = pa - a.x;
    c.rb = b ? pb - b->x : Vec3();
    c.t1 = normalize(std::fabs(n.x) > 0.57f ? Vec3(n.y, -n.x, 0.0f) : Vec3(0.0f, n.z, -n.y));
    c.t2 = cross(n, c.t1);
    auto mass = [&](const Vec3& d) {
        const float w = invMassAtC(a, c.ra, d) + (b ? invMassAtC(*b, c.rb, d) : 0.0f);
        return w > 0.0f ? 1.0f / w : 0.0f;
    };
    c.massN = mass(n);
    c.massT1 = mass(c.t1);
    c.massT2 = mass(c.t2);
    c.vn0 = dot(n, relVel(a, b, c));
    c.friction = b ? std::sqrt(a.friction * b->friction) : a.friction;
    c.restitution = b ? std::max(a.restitution, b->restitution) : a.restitution;
    c.rolling = b ? std::max(a.rolling, b->rolling) : a.rolling;
    const int other = bi >= 0 ? bi : -10 - shape;
    // Each remembered point warms one new point at most.
    ContactMemo& m = m_memo[(size_t)ai];
    float best = 0.02f * 0.02f;
    int k = -1;
    for (int i = 0; i < m.n; ++i) {
        if (m.pt[i].other != other || (m.used & (1u << i))) continue;
        const Vec3 d = m.pt[i].la - c.la;
        const float d2 = dot(d, d);
        if (d2 < best) { best = d2; k = i; }
    }
    if (k >= 0) {
        m.used |= 1u << k;
        c.lambdaN = m.pt[k].lambdaN;
        c.jt1 = dot(m.pt[k].jt, c.t1);
        c.jt2 = dot(m.pt[k].jt, c.t2);
        c.jr = m.pt[k].jr;
    }
    out.push_back(c);
}

// The contacts of body bi against static shape `shape` (-1 ground).
void RigidSet::staticContacts(int bi, int shape, const StaticWorld& world, float margin,
                              std::vector<RigidContact>& out) {
    RigidBody& b = m_bodies[(size_t)bi];
    if (b.shape == RigidShapeKind::Box && shape >= 0) {
        const StaticShape& s = world.shape(shape);
        if (s.kind == StaticKind::Box || s.kind == StaticKind::OBox) {
            const BoxPose A = boxPose(b.x, b.q, b.half);
            const BoxPose B = boxPose(s.c, s.kind == StaticKind::OBox ? s.q : Quat::identity(), s.h);
            Vec3 n, pa[8], pb[8];
            const int k = boxBox(A, B, n, pa, pb, margin);
            for (int i = 0; i < k; ++i) addContact(bi, -1, shape, n, pa[i], pb[i], out);
            return;
        }
    }
    Vec3 pts[8];
    float rad[8];
    SurfaceHit hit;
    const int ns = samples(b, pts, rad);
    for (int s = 0; s < ns; ++s) {
        const Vec3 pw = b.x + rotate(b.q, pts[s]);
        const bool ok = shape < 0 ? world.sphereVsGround(pw, rad[s], margin, hit)
                                  : world.sphereVs(shape, pw, rad[s], margin, hit);
        if (!ok || hit.depth <= -margin) continue;
        // The deepest point of the sample sphere, on the body; the surface
        // point on the world.
        addContact(bi, -1, shape, hit.normal, pw - hit.normal * rad[s], hit.point, out);
    }
}

// How far a body can carry a point in one outer step.
static inline float stepReach(const RigidBody& b, float dt) {
    return (length(b.v) + length(b.w) * (length(b.half) + b.radius)) * dt;
}

void RigidSet::findContacts(const int* groups, int n, const StaticWorld& world, float stepDt,
                            std::vector<RigidContact>& out) {
    out.clear();
    prepareJoints(groups, n);
    for (int k = 0; k < n; ++k)
        for (int bi : m_groupBodies[(size_t)groups[k]]) m_memo[(size_t)bi].used = 0;
    for (int k = 0; k < n; ++k) {
        for (const Cand& cd : m_groupCand[(size_t)groups[k]]) {
            RigidBody& b = m_bodies[(size_t)cd.body];
            if (!b.awake || b.invMass <= 0.0f) continue;
            staticContacts(cd.body, cd.shape, world, contactMargin + stepReach(b, stepDt), out);
        }
    }
    Vec3 pa[8], pb[8], ne[8];
    for (int gi = 0; gi < n; ++gi) {
        for (int gj = gi + 1; gj < n; ++gj) {
            for (int ia : m_groupBodies[(size_t)groups[gi]]) {
                RigidBody& a = m_bodies[(size_t)ia];
                if (!a.alive) continue;
                Vec3 alo, ahi;
                bodyBounds(a, alo, ahi);
                for (int ib : m_groupBodies[(size_t)groups[gj]]) {
                    RigidBody& b = m_bodies[(size_t)ib];
                    if (!b.alive) continue;
                    if (a.invMass <= 0.0f && b.invMass <= 0.0f) continue;
                    if (!(a.collideMask & b.layer) || !(b.collideMask & a.layer)) continue;
                    const float mg = contactMargin + stepReach(a, stepDt) + stepReach(b, stepDt);
                    Vec3 blo, bhi;
                    bodyBounds(b, blo, bhi);
                    if (alo.x > bhi.x + mg || ahi.x < blo.x - mg || alo.y > bhi.y + mg ||
                        ahi.y < blo.y - mg || alo.z > bhi.z + mg || ahi.z < blo.z - mg) continue;
                    const int k = pairContacts(a, b, pa, pb, ne, mg);
                    if (k > 0) {
                        if (!a.awake) { a.awake = true; a.still = 0.0f; }
                        if (!b.awake) { b.awake = true; b.still = 0.0f; }
                    }
                    for (int i = 0; i < k; ++i) addContact(ia, ib, -2, ne[i], pa[i], pb[i], out);
                }
            }
        }
    }
}

// ------------------------------------------------------ solving contacts --
void RigidSet::warmStart(std::vector<RigidContact>& contacts) {
    for (RigidContact& c : contacts) {
        RigidBody& a = m_bodies[(size_t)c.a];
        RigidBody* b = c.b >= 0 ? &m_bodies[(size_t)c.b] : nullptr;
        contactImpulse(a, b, c, c.n * c.lambdaN + c.t1 * c.jt1 + c.t2 * c.jt2);
        applyAngular(a, b, c.jr);
    }
}

void RigidSet::solveContacts(std::vector<RigidContact>& contacts, float h, bool useBias) {
    const float invH = 1.0f / h;
    // The soft push-out: a spring-damper of contactHertz with damping ratio
    // contactDamping, in the implicit form that stays stable at any sub step.
    const float hertz = std::min(contactHertz, 0.25f * invH);
    const float omega = 2.0f * PI * hertz;
    const float a1 = 2.0f * contactDamping + h * omega;
    const float a2 = h * omega * a1;
    const float a3 = 1.0f / (1.0f + a2);
    const float biasRate = omega / a1, softMass = a2 * a3, softImpulse = a3;
    const int passes = useBias ? std::max(1, contactIterations) : 1;
    for (int it = 0; it < passes; ++it) {
        for (RigidContact& c : contacts) {
            RigidBody& a = m_bodies[(size_t)c.a];
            RigidBody* b = c.b >= 0 ? &m_bodies[(size_t)c.b] : nullptr;
            const float s = dot(c.n, anchorA(a, c) - anchorB(b, c));
            float bias = 0.0f, ms = 1.0f, is = 0.0f;
            if (s > 0.0f) {
                bias = s * invH;                    // not touching yet: close the gap, no more
            } else if (useBias) {
                bias = std::max(biasRate * s, -maxDepenetration);
                ms = softMass;
                is = softImpulse;
            }
            const float vn = dot(c.n, relVel(a, b, c));
            const float imp = -c.massN * ms * (vn + bias) - is * c.lambdaN;
            const float lam = std::max(c.lambdaN + imp, 0.0f);
            const float dl = lam - c.lambdaN;
            c.lambdaN = lam;
            c.maxLambdaN = std::max(c.maxLambdaN, lam);
            if (dl != 0.0f) contactImpulse(a, b, c, c.n * dl);

            // Friction: stop the slide, within mu times the normal impulse.
            const Vec3 vr = relVel(a, b, c);
            float j1 = c.jt1 - c.massT1 * dot(c.t1, vr);
            float j2 = c.jt2 - c.massT2 * dot(c.t2, vr);
            const float cap = c.friction * c.lambdaN;
            const float jl2 = j1 * j1 + j2 * j2;
            if (jl2 > cap * cap) {
                const float k = cap / std::sqrt(jl2);
                j1 *= k;
                j2 *= k;
            }
            const float d1 = j1 - c.jt1, d2 = j2 - c.jt2;
            c.jt1 = j1;
            c.jt2 = j2;
            if (d1 != 0.0f || d2 != 0.0f) contactImpulse(a, b, c, c.t1 * d1 + c.t2 * d2);

            // Rolling and spinning: stop the relative turn, within the
            // patch's lever times the normal impulse.
            if (c.rolling > 0.0f) {
                const Vec3 wr = a.w - (b ? b->w : Vec3());
                const float wl = length(wr);
                if (wl > 1.0e-7f) {
                    const Vec3 d = wr / wl;
                    const float k = invInertiaAboutC(a, d) + (b ? invInertiaAboutC(*b, d) : 0.0f);
                    if (k > 0.0f) {
                        Vec3 jr = c.jr - d * (wl / k);
                        const float rcap = c.rolling * c.lambdaN;
                        const float rl = length(jr);
                        if (rl > rcap) jr = rl > 0.0f ? jr * (rcap / rl) : Vec3();
                        applyAngular(a, b, jr - c.jr);
                        c.jr = jr;
                    }
                }
            }
        }
    }
    if (useBias) return;
    // After the relax pass the impulses are this sub step's: what the
    // contacts did to each body.
    for (const RigidContact& c : contacts) {
        RigidBody& a = m_bodies[(size_t)c.a];
        a.hitJ += c.n * c.lambdaN;
        a.hitPeak = std::max(a.hitPeak, c.lambdaN * invH);
        if (c.b >= 0) {
            RigidBody& b = m_bodies[(size_t)c.b];
            b.hitJ -= c.n * c.lambdaN;
            b.hitPeak = std::max(b.hitPeak, c.lambdaN * invH);
        }
    }
}

void RigidSet::restitution(std::vector<RigidContact>& contacts) {
    for (RigidContact& c : contacts) {
        if (c.restitution <= 0.0f || c.vn0 > -restitutionSpeed || c.maxLambdaN <= 0.0f) continue;
        RigidBody& a = m_bodies[(size_t)c.a];
        RigidBody* b = c.b >= 0 ? &m_bodies[(size_t)c.b] : nullptr;
        const float vn = dot(c.n, relVel(a, b, c));
        const float imp = -c.massN * (vn + c.restitution * c.vn0);
        const float lam = std::max(c.lambdaN + imp, 0.0f);
        const float dl = lam - c.lambdaN;
        c.lambdaN = lam;
        if (dl != 0.0f) contactImpulse(a, b, c, c.n * dl);
    }
}

void RigidSet::storeContacts(const int* groups, int n, const std::vector<RigidContact>& contacts) {
    for (int k = 0; k < n; ++k)
        for (int bi : m_groupBodies[(size_t)groups[k]]) m_memo[(size_t)bi].n = 0;
    for (const RigidContact& c : contacts) {
        ContactMemo& m = m_memo[(size_t)c.a];
        if (m.n >= ContactMemo::kMax) continue;
        ContactMemo::Point& p = m.pt[m.n++];
        p.other = c.b >= 0 ? c.b : -10 - c.shape;
        p.la = c.la;
        p.lambdaN = c.lambdaN;
        p.jt = c.t1 * c.jt1 + c.t2 * c.jt2;
        p.jr = c.jr;
    }
}

float RigidSet::endGroup(int g, float stepDt) {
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
    return still ? t : 0.0f;
}

void RigidSet::sleepGroup(int g) {
    for (int bi : m_groupBodies[(size_t)g]) {
        RigidBody& b = m_bodies[(size_t)bi];
        if (b.kinematic) continue;
        b.awake = false;
        b.v = Vec3();
        b.w = Vec3();
    }
}

} // namespace pm
