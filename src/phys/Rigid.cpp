// =============================================================================
//  Rigid.cpp - rigid bodies: integration, joints with limits and motors,
//              contacts against the static world and against each other,
//              all as rows of one sequential-impulse loop per sub step.
// =============================================================================
#include "Rigid.h"
#include "Collide.h"
#include "Hull.h"
#include "PhysMaterial.h"
#include "Constraint.h"   // the other half of the joints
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
    case RigidShapeKind::Hull:
    case RigidShapeKind::Compound: return b.shapes ? b.shapes->volume : 0.0f;
    case RigidShapeKind::Wheel:   return PI * b.radius * b.radius * 2.0f * b.half.x;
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
    case RigidShapeKind::Hull:
    case RigidShapeKind::Compound: {
        // Its own floor: a crumb of glass weighs two grams and still tumbles.
        const Vec3 k = b.shapes ? b.shapes->inertia * m : Vec3(1, 1, 1);
        b.invI = Vec3(1.0f / std::max(k.x, 1.0e-9f), 1.0f / std::max(k.y, 1.0e-9f), 1.0f / std::max(k.z, 1.0e-9f));
        return;
    }
    case RigidShapeKind::Wheel: {
        const float r2 = b.radius * b.radius, t = m * (0.25f * r2 + b.half.x * b.half.x / 3.0f);
        I = Vec3(0.5f * m * r2, t, t);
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
    m_apose.clear(); m_cpose.clear(); m_chainAt.clear(); m_leaners.clear(); m_tiedIn.clear(); m_grips.clear(); m_ties.clear(); m_freeJoints.clear(); m_groupGave.clear(); m_freeGroups.clear(); m_jointEvents.clear();
}

int RigidSet::newGroup() {
    if (!m_freeGroups.empty()) {                    // one that lost its last body, or joined another
        const int g = m_freeGroups.back();
        m_freeGroups.pop_back();
        m_groupCand[(size_t)g].clear();
        m_groupShapes[(size_t)g].clear();
        m_groupGave[(size_t)g] = 0;
        return g;
    }
    m_groupBodies.emplace_back();
    m_groupJoints.emplace_back();
    m_groupCand.emplace_back();
    m_groupShapes.emplace_back();
    m_groupGave.push_back(0);
    return (int)m_groupBodies.size() - 1;
}

int RigidSet::addBody(const RigidBody& src) {
    RigidBody b = src;
    b.xp = b.x;
    b.qp = b.q;
    b.alive = true;
    if (b.kinematic) { b.invMass = 0.0f; b.invI = Vec3(); }     // whichever was set first, the flag or the mass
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
    if (m_leaners.size() < m_bodies.size()) m_leaners.resize(m_bodies.size(), 0.0f);
    if (m_tiedIn.size() < m_bodies.size()) m_tiedIn.resize(m_bodies.size(), 0);
    m_tiedIn[(size_t)idx] = 0;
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
    bodyGone(i);
    m_memo[(size_t)i].n = 0;
    ++m_memo[(size_t)i].life;
    m_free.push_back(i);
    Vec3 lo, hi;
    rigidBounds(b, lo, hi);
    wakeIn(lo, hi);
}

void RigidSet::wakeIn(const Vec3& lo, const Vec3& hi) {
    for (const RigidBody& b : m_bodies) {
        if (!b.alive || b.awake || b.kinematic) continue;
        const float r = rigidReach(b) + 0.03f;
        if (b.x.x - r > hi.x || b.x.x + r < lo.x || b.x.y - r > hi.y || b.x.y + r < lo.y || b.x.z - r > hi.z || b.x.z + r < lo.z) continue;
        Vec3 l, h;
        rigidBounds(b, l, h);
        if (l.x - 0.03f > hi.x || h.x + 0.03f < lo.x || l.y - 0.03f > hi.y || h.y + 0.03f < lo.y || l.z - 0.03f > hi.z || h.z + 0.03f < lo.z) continue;
        wakeGroup(b.group);
    }
}

void RigidSet::dropLoads() {
    for (RigidBody& b : m_bodies)
        if (!b.awake) b.force = b.torque = Vec3();
}

// Carried by the game, by its speed or by being put somewhere else.
static bool carried(const RigidBody& b) {
    return b.alive && b.kinematic &&
           (dot(b.v, b.v) + dot(b.w, b.w) > 0.0f || b.x.x != b.xp.x || b.x.y != b.xp.y || b.x.z != b.xp.z ||
            b.q.x != b.qp.x || b.q.y != b.qp.y || b.q.z != b.qp.z || b.q.w != b.qp.w);
}

int RigidSet::addJoint(const Joint& j) {
    int idx = (int)m_joints.size();
    if (!m_freeJoints.empty()) {
        idx = m_freeJoints.back();
        m_freeJoints.pop_back();
        m_joints[(size_t)idx] = j;
    } else {
        m_joints.push_back(j);
        m_jpose.emplace_back();
        m_apose.emplace_back();
        m_cpose.emplace_back();
    }
    wakeGroup(m_bodies[(size_t)j.a].group);
    if (j.b >= 0) wakeGroup(m_bodies[(size_t)j.b].group);
    // A joint puts both ends in one group: they solve together and do not
    // collide with each other. One that keeps them apart ties the two groups.
    const int ga = m_bodies[(size_t)j.a].group;
    if (j.apart) {
        m_ties.push_back(idx);
    } else if (j.b >= 0) {
        const int gb = m_bodies[(size_t)j.b].group;
        if (gb != ga) {
            for (int bi : m_groupBodies[(size_t)gb]) {
                m_bodies[(size_t)bi].group = ga;
                m_groupBodies[(size_t)ga].push_back(bi);
            }
            for (int ji : m_groupJoints[(size_t)gb]) m_groupJoints[(size_t)ga].push_back(ji);
            m_groupBodies[(size_t)gb].clear();
            m_groupJoints[(size_t)gb].clear();
            m_groupGave[(size_t)ga] |= m_groupGave[(size_t)gb];
            m_freeGroups.push_back(gb);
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
    for (int bi : m_groupBodies[(size_t)g]) {
        const RigidBody& b = m_bodies[(size_t)bi];
        if (b.kinematic ? carried(b) : b.awake) return true;
    }
    return false;
}

void rigidBounds(const RigidBody& b, Vec3& lo, Vec3& hi) {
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
    case RigidShapeKind::Hull:
    case RigidShapeKind::Compound: {
        if (!b.shapes) break;
        const Vec3 m = (b.shapes->lo + b.shapes->hi) * 0.5f, h = (b.shapes->hi - b.shapes->lo) * 0.5f;
        const Vec3 ax = rotate(b.q, Vec3(1, 0, 0)), ay = rotate(b.q, Vec3(0, 1, 0)), az = rotate(b.q, Vec3(0, 0, 1));
        const Vec3 c = b.x + ax * m.x + ay * m.y + az * m.z;
        e = Vec3(std::fabs(ax.x) * h.x + std::fabs(ay.x) * h.y + std::fabs(az.x) * h.z,
                 std::fabs(ax.y) * h.x + std::fabs(ay.y) * h.y + std::fabs(az.y) * h.z,
                 std::fabs(ax.z) * h.x + std::fabs(ay.z) * h.y + std::fabs(az.z) * h.z);
        lo = c - e; hi = c + e;
        return;
    }
    case RigidShapeKind::Wheel: {
        const Vec3 ax = rotate(b.q, Vec3(1, 0, 0));
        auto reach = [&](float a) { return b.radius * std::sqrt(std::max(0.0f, 1.0f - a * a)) + b.half.x * std::fabs(a); };
        e = Vec3(reach(ax.x), reach(ax.y), reach(ax.z));
        break;
    }
    }
    lo = b.x - e; hi = b.x + e;
}

// ------------------------------------------------------ a body's shapes --
int rigidShapeCount(const RigidBody& b) {
    return b.shape == RigidShapeKind::Compound ? (b.shapes ? (int)b.shapes->list.size() : 0) : 1;
}

static void posed(RigidShapeKind kind, const Vec3& c, const Quat& q, const Vec3& half, float radius, const Hull* hull,
                  ConvexShape& out) {
    switch (kind) {
    case RigidShapeKind::Sphere:
    case RigidShapeKind::Wheel:             // to other bodies and to queries a ball
    case RigidShapeKind::Capsule: {
        const Vec3 e = kind == RigidShapeKind::Capsule ? rotate(q, Vec3(0, half.y, 0)) : Vec3();
        out.kind = ConvexShape::Round;
        out.a0 = c - e;
        out.a1 = c + e;
        out.r = radius;
        return;
    }
    case RigidShapeKind::Box:
        out.kind = ConvexShape::Box;
        out.box = boxPose(c, q, half);
        return;
    case RigidShapeKind::Hull:
    case RigidShapeKind::Compound:
        out.kind = ConvexShape::Hull;
        out.hull = hullPose(*hull, c, q);
        return;
    }
}

void rigidShapeAt(const RigidBody& b, int i, const Vec3& origin, ConvexShape& out, const Vec3& more) {
    const Vec3 at = (b.x - origin) + more;
    if (b.shape != RigidShapeKind::Compound) { posed(b.shape, at, b.q, b.half, b.radius, nullptr, out); return; }
    const RigidShape& s = b.shapes->list[(size_t)i];
    posed(s.kind, at + rotate(b.q, s.c), b.q * s.q, s.half, s.radius, s.hull.get(), out);
}

uint8_t rigidShapeMaterial(const RigidBody& b, int i) {
    if (b.shape != RigidShapeKind::Compound) return b.material;
    const uint8_t m = b.shapes->list[(size_t)i].material;
    return m ? m : b.material;
}

int rigidShapePiece(const RigidBody& b, int i) {
    return b.shape == RigidShapeKind::Compound ? b.shapes->list[(size_t)i].piece : b.piece;
}

float rigidReach(const RigidBody& b) {
    switch (b.shape) {
    case RigidShapeKind::Sphere:  return b.radius;
    case RigidShapeKind::Capsule: return b.half.y + b.radius;
    case RigidShapeKind::Box:     return length(b.half);
    case RigidShapeKind::Wheel:   return std::sqrt(b.radius * b.radius + b.half.x * b.half.x);
    default:                      return b.shapes ? b.shapes->reach : 0.0f;
    }
}

float rigidThin(const RigidBody& b) {
    switch (b.shape) {
    case RigidShapeKind::Sphere:
    case RigidShapeKind::Capsule: return b.radius;
    case RigidShapeKind::Box:     return std::min(b.half.x, std::min(b.half.y, b.half.z));
    case RigidShapeKind::Wheel:   return std::min(b.half.x, b.radius);
    default:                      return b.shapes ? b.shapes->thin : 0.0f;
    }
}

void RigidSet::groupBounds(int g, float reach, Vec3& lo, Vec3& hi) const {
    lo = Vec3(1e30f); hi = Vec3(-1e30f);
    for (int bi : m_groupBodies[(size_t)g]) {
        const RigidBody& b = m_bodies[(size_t)bi];
        Vec3 l, h;
        rigidBounds(b, l, h);
        // Its spin only counts past the slack already in `reach`.
        const float r = reach + length(b.v) * (1.0f / 240.0f) * 1.5f +
                        std::max(0.0f, length(b.w) * (1.0f / 240.0f) * rigidReach(b) - 0.03f);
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
    case RigidShapeKind::Hull:
    case RigidShapeKind::Compound:
        return 0;                               // see groundTouches
    case RigidShapeKind::Box: {
        int n = 0;
        for (int k = 0; k < 8; ++k) {
            pts[n] = Vec3((k & 1) ? b.half.x : -b.half.x, (k & 2) ? b.half.y : -b.half.y,
                          (k & 4) ? b.half.z : -b.half.z);
            rad[n++] = 0.0f;
        }
        return n;
    }
    case RigidShapeKind::Wheel:
        break;   // its points depend on which way the surface is: wheelPoints
    }
    return 0;
}

// Where a wheel meets a surface with normal n: on each of its two shoulders,
// rings with a tube's round edge, the point furthest down n and two more a
// third of the way round either side. Rolling, only the lowest touch; on its
// side all three of the lower shoulder do, and it lies still on them.
// Returns the tube's radius: the points are centres of spheres that big, about
// the wheel's own.
static float wheelPoints(const RigidBody& b, const Vec3& n, Vec3* pts) {
    const float tube = std::min(b.half.x, 0.2f * b.radius), ring = b.radius - tube, out = b.half.x - tube;
    const Vec3 ax = rotate(b.q, Vec3(1, 0, 0));
    Vec3 d = ax * dot(ax, n) - n;
    const float len = length(d);
    // Flat on its side every direction is as low as the next: keep to the
    // wheel's own, so the points do not run round it.
    d = len > 0.02f ? d * (1.0f / len) : rotate(b.q, Vec3(0, 1, 0));
    const Vec3 s = cross(ax, d);
    for (int k = 0; k < 2; ++k) {
        const Vec3 c = ax * (k ? out : -out);
        pts[3 * k] = c + d * ring;
        pts[3 * k + 1] = c + (d * -0.5f + s * 0.8660254f) * ring;
        pts[3 * k + 2] = c + (d * -0.5f - s * 0.8660254f) * ring;
    }
    return tube;
}

void RigidSet::beginGroup(int g, const StaticWorld& world, float stepDt) {
    // Room for a street corner at once, not a little more at every new one.
    auto& cand = m_groupCand[(size_t)g];
    cand.clear();
    cand.reserve(64);
    m_groupShapes[(size_t)g].reserve(64);
    for (int bi : m_groupBodies[(size_t)g])
        if (carried(m_bodies[(size_t)bi])) { wakeGroup(g); break; }
    for (int bi : m_groupBodies[(size_t)g]) {
        RigidBody& b = m_bodies[(size_t)bi];
        b.hitJ = Vec3();
        b.hitPeak = 0.0f;
        refreshInertia(b);
        b.farStep = length(b.v) * stepDt * 1.5f + 0.03f + rigidThin(b);
        if (!b.awake || b.kinematic) continue;
        Vec3 lo, hi;
        rigidBounds(b, lo, hi);
        const float reach = length(b.v) * stepDt * 1.5f + length(b.w) * stepDt *
                            (length(b.half) + b.radius) + 0.03f;
        lo -= Vec3(reach); hi += Vec3(reach);
        if (world.hasGround()) {
            const float gy = world.groundAt(b.x.x, b.x.z);
            // (the end of a long thing may be over higher ground than its middle)
            if (lo.y <= gy + 0.05f + (b.shape == RigidShapeKind::Compound ? rigidReach(b) : 0.0f)) cand.push_back({ bi, -1 });
        }
        // One thread solves a group at a time, so its scratch is its own.
        std::vector<int>& shapes = m_groupShapes[(size_t)g];
        shapes.clear();
        world.query(lo, hi, shapes);
        for (int s : shapes) if (!b.noScenery || !(world.shape(s).flags & 16u)) cand.push_back({ bi, s });
    }
}

void RigidSet::integrateVelocities(const int* groups, int n, float h, const Vec3& g) {
    for (int k = 0; k < n; ++k) {
        for (int bi : m_groupBodies[(size_t)groups[k]]) {
            RigidBody& b = m_bodies[(size_t)bi];
            if (!b.alive || !b.awake || b.invMass <= 0.0f) continue;
            b.v += (g + b.force * b.invMass) * h;
            b.whirls = dot(b.w, b.w) > whirlSpin * whirlSpin;
            if (b.whirls) {
                b.w += iiw(b, b.torque) * h;        // the gyroscopic part comes with the turn itself
                continue;
            }
            // torque and the gyroscopic term
            const Vec3 L = Iw(b, b.w);
            b.w += invIw(b, b.torque - cross(b.w, L)) * h;
        }
    }
}

// Fast, and turned aside since its contacts were found: the rest of the step,
// some four sub steps, does not go where it was looked.
bool RigidSet::strayed(const RigidBody& b, float h) const {
    const Vec3 dv = b.v - b.foundV;
    const float thin = rigidThin(b), t2 = 16.0f * h * h;
    return dot(b.v, b.v) * t2 > thin * thin && dot(dv, dv) * t2 > std::max(contactMargin * contactMargin, 0.25f * thin * thin);
}

// Long and thin, and turning: its ends go many times its thickness in a step,
// and what was found is one side of it, while the next to come down is another.
bool RigidSet::swings(const RigidBody& b, float h) const {
    const float ends = 4.0f * h * rigidReach(b), wide = std::max(rigidThin(b), contactMargin);
    return dot(b.w, b.w) * ends * ends > 9.0f * wide * wide;
}

void RigidSet::integratePositions(const int* groups, int n, float h) {
    for (int k = 0; k < n; ++k) {
        for (int bi : m_groupBodies[(size_t)groups[k]]) {
            RigidBody& b = m_bodies[(size_t)bi];
            if (!b.alive) continue;
            b.xp = b.x;
            b.qp = b.q;
            if (!b.awake) continue;
            Vec3 d = b.v * h;
            const float turn = length(b.w) * h;
            if (!b.kinematic) {
                // Hit so hard this step that it would leave what was looked up
                // round it: it goes as far as that, and on with the next step.
                const float go = length(d);
                float far = std::min(b.farStep, b.farFound);
                // Turned aside by a hit, it no longer goes where it was looked:
                // no farther than half its thickness, and its contacts are
                // found again before the next sub step (spinsFast).
                if (go > rigidThin(b) && !onRope(bi) && strayed(b, h)) far = std::min(far, rigidThin(b));
                if (go > far) d = d * (std::max(far, 0.0f) / go);
                b.farStep -= std::min(go, far);
                b.farFound -= std::min(go, far);
            }
            if (turn > maxTurn) {
                // It can not be shown turning so fast. It goes as much less far,
                // or a thing pivoting on its corner would leave that corner
                // behind and sink through what the corner stands on.
                b.w = b.w * (maxTurn / turn);
                if (!b.kinematic) d = d * (maxTurn / turn);
            }
            // A kilometre out two neighbouring floats are 0.06 mm apart, and
            // a slow body moves less than half of that in a sub step: x + v h
            // is x. It would creep on the spot for ever, never at rest. What
            // the sum could not hold is kept for the next one.
            const Vec3 e = d + b.owed, x = b.x + e;
            b.owed = e - (x - b.x);
            b.x = x;
            if (b.whirls && !b.kinematic) {
                // Turned by the spin it has half way, which its angular
                // momentum gives. What little energy the step still gets
                // wrong it may lose, never gain.
                const Vec3 L = Iw(b, b.w);
                const float e0 = dot(b.w, L);
                // (a cube or a ball keeps its spin however it is turned)
                const bool even = b.invI.x == b.invI.y && b.invI.y == b.invI.z;
                const int parts = even ? 1 : std::min(4, 1 + (int)(std::min(turn, maxTurn) * 8.0f));
                const float hp = h / (float)parts;
                for (int i = 0; i < parts; ++i) {
                    const Quat q0 = b.q;
                    spin(b.q, b.w * (0.5f * hp));
                    const Vec3 mid = invIw(b, L);
                    b.q = q0;
                    spin(b.q, mid * hp);
                    b.w = invIw(b, L);
                }
                const float e1 = dot(b.w, L);
                if (e1 > e0) b.w = b.w * std::sqrt(e0 / e1);
            } else {
                spin(b.q, b.w * h);
            }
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
    // The big numbers first: see integratePositions.
    p.C = b ? (a.x - b->x) + (p.ra - p.rb) + (a.owed - b->owed) : (a.x - j.pb) + p.ra + a.owed;
    M3 K = { Vec3(), Vec3(), Vec3() };
    addPointMass(K, a, p.ra);
    if (b) addPointMass(K, *b, p.rb);
    M3 Ki;
    p.kOk = inverse(K, Ki);
    if (p.kOk) { p.k0 = Ki.r0; p.k1 = Ki.r1; p.k2 = Ki.r2; }
    if (j.motor) {
        // The same for every pass over this sub step, and the dearest thing in one.
        p.motorOff = rotVec(j.target * conjugate(p.R));
        p.motorK = Vec3(invInertiaAboutC(a, p.X) + (b ? invInertiaAboutC(*b, p.X) : 0.0f),
                        invInertiaAboutC(a, p.Y) + (b ? invInertiaAboutC(*b, p.Y) : 0.0f),
                        invInertiaAboutC(a, p.Z) + (b ? invInertiaAboutC(*b, p.Z) : 0.0f));
    }
    return p;
}

void RigidSet::poseJoint(int ji) {
    const Joint& j = m_joints[(size_t)ji];
    m_jpose[(size_t)ji] = jointPose(j, m_bodies[(size_t)j.a], j.b >= 0 ? &m_bodies[(size_t)j.b] : nullptr);
}

void RigidSet::prepareJoints(const int* groups, int n) {
    bool gears = false;
    for (int k = 0; k < n; ++k) {
        for (int ji : m_groupJoints[(size_t)groups[k]]) {
            const Joint& j = m_joints[(size_t)ji];
            if (j.broken) continue;
            if (!m_bodies[(size_t)j.a].awake && (j.b < 0 || !m_bodies[(size_t)j.b].awake)) continue;
            if (j.chain) { poseLink(ji); continue; }
            poseJoint(ji);
            // Last, a gear reads the poses of the joints it meshes.
            if (j.kind == JointKind::Gear) gears = true;
            else if (j.axis.any() || j.kind >= JointKind::Distance) prepareAxis(ji);
            else m_joints[(size_t)ji].axis.idle();
        }
    }
    for (int k = 0; gears && k < n; ++k)
        for (int ji : m_groupJoints[(size_t)groups[k]])
            if (m_joints[(size_t)ji].kind == JointKind::Gear && !m_joints[(size_t)ji].broken) prepareAxis(ji);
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
    if (j.kind == JointKind::Fixed || j.kind == JointKind::Slider) {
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
            if (p.hasAxis) warmAxis(ji);
            if (j.kind >= JointKind::Distance && j.kind != JointKind::Slider) continue;
            // the point (a slider's accP is in its own frame: warmAxis did it)
            const bool point = j.kind != JointKind::Slider;
            if (point && a.invMass > 0.0f) { a.v += j.accP * a.invMass; a.w += iiw(a, cross(p.ra, j.accP)); }
            if (point && b && b->invMass > 0.0f) { b->v -= j.accP * b->invMass; b->w -= iiw(*b, cross(p.rb, j.accP)); }
            const Soft none = { 0.0f, 1.0f, 0.0f };
            if (!j.chain) jointAngular(j, a, b, p, none, false, 0.0f, true);
            if (j.motor) spinBoth(a, b, j.accMotor);
        }
    }
}

// The torque a joint locks with, held to its strength: a weld that is bending
// over goes on resisting, and no more than that.
static void holdTorque(Joint& j, const JointPose& p, RigidBody& a, RigidBody* b, float cap) {
    const float l = length(j.accLock);
    if (l <= cap) return;
    const Vec3 d = j.accLock * (cap / l - 1.0f);
    const bool whole = j.kind == JointKind::Slider;
    spinBoth(a, b, (whole ? p.X : p.T) * d.x + p.Y * d.y + p.Z * d.z);
    j.accLock += d;
    j.yielding = true;
}

void RigidSet::solveJoint(Joint& j, const JointPose& p, RigidBody& a, RigidBody* b, float h, bool useBias) {
    const float invH = 1.0f / h;
    const Soft soft = makeSoft(std::min(jointHertz, 0.25f * invH), jointDamping, h);

    if (j.kind == JointKind::Fixed) { solveWeld(j, p, a, b, h, useBias); return; }

    // The muscle first, so the limits and the point have the last word.
    if (j.motor) {
        // C = where the child is minus where it should be, in the parent's axes.
        const Vec3 d = p.motorOff;
        const float k = j.motorCompliance > 0.0f ? 1.0f / j.motorCompliance : 1.0e9f;
        const float c = std::max(j.motorDamping, 0.0f);
        const float gamma = 1.0f / (h * (c + h * k));
        const float beta = h * k / (c + h * k);
        const Vec3 axes[3] = { p.X, p.Y, p.Z };
        const float Cs[3] = { -d.x, -d.y, -d.z }, kms[3] = { p.motorK.x, p.motorK.y, p.motorK.z };
        const Vec3 wr = a.w - (b ? b->w : Vec3());
        Vec3 acc = j.accMotor;
        Vec3 add;
        for (int i = 0; i < 3; ++i) {
            const Vec3& u = axes[i];
            const float km = kms[i];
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
    if (j.breakTorque > 0.0f) holdTorque(j, p, a, b, j.breakTorque * h);

    // The point: a slider has none.
    if (p.kOk && j.kind != JointKind::Slider) {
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
        Vec3 P = mul(Ki, vr + bias) * -ms - j.accP * is;
        if (j.breakForce > 0.0f) P = heldTo(j.accP, P, j.breakForce * h, j.yielding);
        j.accP += P;
        if (a.invMass > 0.0f) { a.v += P * a.invMass; a.w += iiw(a, cross(p.ra, P)); }
        if (b && b->invMass > 0.0f) { b->v -= P * b->invMass; b->w -= iiw(*b, cross(p.rb, P)); }
    }
    if (!useBias) {
        j.lastForce = length(j.accP) * invH;
        if (j.kind == JointKind::Slider) {              // across the rail, and along it
            const JointAxis& x = j.axis;
            j.lastForce = std::sqrt(j.lastForce * j.lastForce + sq((x.accLo + x.accHi + x.accSpring + x.accMotor + x.accFriction) * invH));
        }
        j.lastTorque = length(j.accLock) * invH;
    }
}

void RigidSet::solveJoints(const int* groups, int n, float h, bool useBias, std::vector<RigidContact>* contacts) {
    if (contacts && useBias) layChains(groups, n, h, *contacts);
    // Forward, then (with jointPasses 2) back: one pass in a fixed order hands
    // each joint's correction to the next one along the chain.
    for (int k = 0; k < n; ++k) {
        const std::vector<int>& js = m_groupJoints[(size_t)groups[k]];
        const size_t nj = js.size();
        for (int pass = 0; pass < jointPasses; ++pass) {
            for (size_t i = 0; i < nj; ++i) {
                const int ji = js[(pass & 1) ? nj - 1 - i : i];
                Joint& j = m_joints[(size_t)ji];
                if (j.broken) continue;
                RigidBody& a = m_bodies[(size_t)j.a];
                RigidBody* b = j.b >= 0 ? &m_bodies[(size_t)j.b] : nullptr;
                if (!a.awake && (!b || !b->awake)) continue;
                const JointPose& p = m_jpose[(size_t)ji];
                // A rope is a real spring, not a drift correction: there is
                // nothing for the relax pass to take back.
                if (j.chain && !useBias) {
                    if (pass == 0 && j.prev < 0) steadyChain(ji, h);
                    continue;
                }
                if (!useBias && pass == 0) j.yielding = false;
                if (p.hasAxis) solveAxis(ji, h, useBias, pass == 0);
                if (j.chain) { if (pass == 0 && j.motor) bendLink(ji, h); }
                else if (j.kind < JointKind::Distance || j.kind == JointKind::Slider) solveJoint(j, p, a, b, h, useBias);
                // The sweep is past the whole rope: all its links at once.
                if (j.chain && ((pass & 1) ? j.prev : j.next) < 0) solveChain(chainHead(ji), h, pass == 0, contacts);
                if (!useBias && pass == jointPasses - 1 && (j.breakForce > 0.0f || j.breakTorque > 0.0f)) strain(ji, h);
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
// they overlap, so every sub step sees the gap as the bodies have moved. It is
// summed from how far each has moved since, never from where they are: a
// kilometre out two such places a hair apart are the same float.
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

// The axis of a round body: a capsule's segment, a sphere's centre twice.
static void axisOf(const RigidBody& b, const Vec3& at, Vec3& p0, Vec3& p1) {
    const Vec3 e = rotate(b.q, Vec3(0, b.shape == RigidShapeKind::Capsule ? b.half.y : 0.0f, 0));
    p0 = at - e;
    p1 = at + e;
}

// Contacts of simple body a against simple body b closer than `margin`, about
// a's centre: surface points on each, a normal per point from b into a.
// Returns the count, at most 4.
static int pairContacts(const RigidBody& a, const RigidBody& b, Vec3* pa, Vec3* pb, Vec3* nEach,
                        float margin) {
    const Vec3 at = (b.x - a.x) + (b.owed - a.owed);
    const bool aRound = a.shape != RigidShapeKind::Box, bRound = b.shape != RigidShapeKind::Box;
    if (!aRound && !bRound) {
        Vec3 n;
        const int k = collideBoxBox(boxPose(Vec3(), a.q, a.half), boxPose(at, b.q, b.half), margin, n, pa, pb);
        for (int i = 0; i < k; ++i) nEach[i] = n;
        return k;
    }
    Vec3 a0, a1, b0, b1;
    if (aRound && bRound) {
        axisOf(a, Vec3(), a0, a1);
        axisOf(b, at, b0, b1);
        return collideCapsuleCapsule(a0, a1, a.radius, b0, b1, b.radius, margin, nEach, pa, pb);
    }
    if (aRound) {
        axisOf(a, Vec3(), a0, a1);
        return collideCapsuleBox(a0, a1, a.radius, boxPose(at, b.q, b.half), margin, nEach, pa, pb);
    }
    axisOf(b, at, b0, b1);
    const int k = collideCapsuleBox(b0, b1, b.radius, boxPose(Vec3(), a.q, a.half), margin, nEach, pb, pa);
    for (int i = 0; i < k; ++i) nEach[i] = -nEach[i];
    return k;
}

// ------------------------------------------------------ finding contacts --
// What the two surfaces do to each other. A side with a material is what the
// table says it is; one without has the numbers its body carries, and a static
// shape without leaves it to the other, as it always did.
static void surface(const RigidBody& a, const RigidBody* b, uint8_t ma, uint8_t mb, RigidContact& c) {
    if (!ma && !mb) {
        c.friction = b ? std::sqrt(a.friction * b->friction) : a.friction;
        c.restitution = b ? std::max(a.restitution, b->restitution) : a.restitution;
        c.rolling = b ? std::max(a.rolling, b->rolling) : a.rolling;
        return;
    }
    const PhysMaterial &A = physMaterial(ma), &B = physMaterial(mb);
    // The one that bounces best has its way: a ball comes back off a crate as
    // off a floor. What does not move bounces nothing and has no say.
    const bool aGoes = a.invMass > 0.0f, bGoes = b && b->invMass > 0.0f;
    const float keep = aGoes && bGoes ? std::max(a.bounce, b->bounce) : bGoes ? b->bounce : a.bounce;
    c.rolling = std::max(ma ? A.rolling : a.rolling, mb ? B.rolling : (b ? b->rolling : 0.0f));
    if ((ma && mb) || (ma && !b)) {
        c.friction = physFriction((PhysMat)ma, (PhysMat)mb);
        c.restitution = keep * physRestitution((PhysMat)ma, (PhysMat)mb);
        return;
    }
    const float ea = ma ? A.restitution * a.bounce : a.restitution, eb = mb ? B.restitution * (b ? b->bounce : 1.0f) : b->restitution;
    c.friction = std::sqrt((ma ? A.friction : a.friction) * (mb ? B.friction : b->friction));
    c.restitution = std::max(ea, eb) * (std::min(ea, eb) > 0.0f ? 1.0f : 0.5f);
}

// The impulses a point of the same two bodies within 2 cm of this one ended
// last step with. Each remembered point warms one new point at most.
void RigidSet::warmFrom(int body, int other, const Vec3& at, RigidContact& c) {
    ContactMemo& m = m_memo[(size_t)body];
    const uint32_t life = other >= 0 ? m_memo[(size_t)other].life : 0u;
    float best = 0.02f * 0.02f;
    int k = -1;
    for (int i = 0; i < m.n; ++i) {
        if (m.pt[i].other != other || m.pt[i].life != life || (m.used & (1u << i))) continue;
        const Vec3 d = m.pt[i].la - at;
        const float d2 = dot(d, d);
        if (d2 < best) { best = d2; k = i; }
    }
    if (k < 0) return;
    m.used |= 1u << k;
    c.lambdaN = m.pt[k].lambdaN;
    c.jt1 = dot(m.pt[k].jt, c.t1);
    c.jt2 = dot(m.pt[k].jt, c.t2);
    c.jr = m.pt[k].jr;
}

// One contact point: anchors, effective masses along the normal and two
// tangents, the surfaces, and the impulses it starts from.
// A ball that turns fast: the point it touches with is a new one all the time,
// and how far that is from the floor does not change. Followed on the skin, it
// goes up and round, the ball seems to have left the floor, and there is no
// friction to stop it.
static bool rolls(const RigidBody& b, float fast) {
    return (b.shape == RigidShapeKind::Sphere || b.shape == RigidShapeKind::Capsule) && dot(b.w, b.w) > fast * fast;
}
static Vec3 axisPoint(const RigidBody& b, const Vec3& l) {
    return Vec3(0, b.shape == RigidShapeKind::Capsule ? clampf(l.y, -b.half.y, b.half.y) : 0.0f, 0);
}

// How heavy the two are at a contact, along it and across.
static void weighContact(const RigidBody& a, const RigidBody* b, RigidContact& c) {
    auto mass = [&](const Vec3& d) {
        const float w = invMassAtC(a, c.ra, d) + (b ? invMassAtC(*b, c.rb, d) : 0.0f);
        return w > 0.0f ? 1.0f / w : 0.0f;
    };
    c.massN = mass(c.n);
    c.massT1 = mass(c.t1);
    c.massT2 = mass(c.t2);
}

void RigidSet::addContact(int ai, int bi, int shape, const Touch& t, bool hit, std::vector<RigidContact>& out) {
    RigidBody& a = m_bodies[(size_t)ai];
    RigidBody* b = bi >= 0 ? &m_bodies[(size_t)bi] : nullptr;
    const Vec3& n = t.n;
    RigidContact c;
    c.a = ai;
    c.b = bi;
    c.shape = shape;
    c.n = n;
    c.ra = t.pa;
    c.rb = b ? t.pb - ((b->x - a.x) + (b->owed - a.owed)) : Vec3();
    c.la = rotate(conjugate(a.q), c.ra);
    c.lb = b ? rotate(conjugate(b->q), c.rb) : a.x + t.pb;
    c.ga = c.la;
    c.gb = c.lb;
    Vec3 ga = c.ra, gb = c.rb;
    if (rolls(a, whirlSpin)) { c.ga = axisPoint(a, c.la); ga = rotate(a.q, c.ga); }
    if (b && rolls(*b, whirlSpin)) { c.gb = axisPoint(*b, c.lb); gb = rotate(b->q, c.gb); }
    c.gap0 = dot(n, t.pa - t.pb) - dot(n, ga) + (b ? dot(n, gb) : 0.0f);
    // Two bodies were looked at where they are, owed and all; gapNow adds it.
    if (b) c.gap0 -= dot(n, a.owed - b->owed);
    c.hit = hit;
    c.pieceA = t.pieceA;
    c.pieceB = t.pieceB;
    c.matA = t.matA;
    c.matB = t.matB;
    c.t1 = normalize(std::fabs(n.x) > 0.57f ? Vec3(n.y, -n.x, 0.0f) : Vec3(0.0f, n.z, -n.y));
    c.t2 = cross(n, c.t1);
    weighContact(a, b, c);
    c.vn0 = dot(n, relVel(a, b, c));
    // A rope's material is what it sounds like; how it rubs is its own number
    // (RopeSpec::friction), and a lever meant for cloth is five times its radius.
    surface(a, b, onRope(ai) ? (uint8_t)0 : t.matA, b && onRope(bi) ? (uint8_t)0 : t.matB, c);
    // What has corners is stopped by them. A lever for a ball's sake would
    // stand a chip of brick on its edge: it may be a fiftieth of the thickness.
    // (A body with numbers of its own keeps them.)
    auto cornered = [](const RigidBody& r, uint8_t mat) {
        return mat && (r.shape == RigidShapeKind::Compound || r.shape == RigidShapeKind::Box);
    };
    if (cornered(a, t.matA)) c.rolling = std::min(c.rolling, 0.02f * rigidThin(a));
    if (b && cornered(*b, t.matB) && !b->kinematic && a.shape != RigidShapeKind::Sphere && a.shape != RigidShapeKind::Capsule)
        c.rolling = std::min(c.rolling, 0.02f * rigidThin(*b));
    if (!hit) {
        warmFrom(ai, bi >= 0 ? bi : -10 - shape, c.la, c);
        if (b && c.lambdaN == 0.0f) warmFrom(bi, ai, c.lb, c);
    }
    out.push_back(c);
}

// A table on a floor touches it with sixteen corners in one plane, and four of
// them hold it as well: points that lie in one plane of what they touch, with
// one normal, come down to four. A point that carried something last step goes
// before one a little better placed: the four that hold it now hold it on.
int RigidSet::thinOut(Touch* t, int n, int body, int other) const {
    if (n <= 4) return n;
    const ContactMemo& memo = m_memo[(size_t)body];
    const Quat toLocal = conjugate(m_bodies[(size_t)body].q);
    Touches room;
    Touch* const keep = room.data();
    bool done[kTouch] = {};
    int m = 0;
    for (int i = 0; i < n; ++i) {
        if (done[i]) continue;
        Vec3 p[kTouch];
        float dep[kTouch];
        int at[kTouch], k = 0, pick[4];
        for (int j = i; j < n; ++j) {
            if (done[j] || dot(t[j].n, t[i].n) < 0.9998f || std::fabs(dot(t[j].pb - t[i].pb, t[i].n)) > 0.001f) continue;
            done[j] = true;
            at[k++] = j;
        }
        if (k <= 4) { for (int j = 0; j < k; ++j) keep[m++] = t[at[j]]; continue; }
        for (int j = 0; j < k; ++j) {
            const Touch& c = t[at[j]];
            p[j] = c.pb;
            dep[j] = dot(c.pb - c.pa, c.n);
            const Vec3 la = rotate(toLocal, c.pa);
            for (int q = 0; q < memo.n; ++q) {
                const Vec3 d = memo.pt[q].la - la;
                if (memo.pt[q].other == other && memo.pt[q].lambdaN > 0.0f && dot(d, d) < 1.0e-4f) { dep[j] += 0.0005f; break; }
            }
        }
        const int left = pickFour(p, dep, k, t[i].n, pick);
        for (int j = 0; j < left; ++j) keep[m++] = t[at[pick[j]]];
    }
    for (int i = 0; i < m; ++i) t[i] = keep[i];
    return m;
}

// Its bounds along the whole way, against those of the other: most of what a
// fast thing might reach lies beside its way or behind it.
static inline bool wayMeets(const Vec3& lo, const Vec3& hi, const Vec3& go, float margin, const Vec3& blo, const Vec3& bhi) {
    return lo.x + std::min(go.x, 0.0f) <= bhi.x + margin && hi.x + std::max(go.x, 0.0f) >= blo.x - margin &&
           lo.y + std::min(go.y, 0.0f) <= bhi.y + margin && hi.y + std::max(go.y, 0.0f) >= blo.y - margin &&
           lo.z + std::min(go.z, 0.0f) <= bhi.z + margin && hi.z + std::max(go.z, 0.0f) >= blo.z - margin;
}

// Something that goes farther in a step than it is thick. The points nearest
// now say nothing about where it will hit: a splinter flying past the corner of
// a wall would bounce off the air beside it, off the plane through the corner.
// So it is moved along its way until it touches, and the contact is what it
// touches there, waiting for it at the distance it still has to go.
int RigidSet::sweptContacts(const ConvexShape& A, const ConvexShape& B, const Vec3& go,
                            const Vec3& turnA, const Vec3& turnB, const Vec3& atB,
                            float margin, float whole, Touch* t, int room) const {
    Vec3 n[4], pa[4], pb[4], hitN, at;
    float s = 0.0f;
    if (room < 4) return 0;
    int k;
    Vec3 on;                                        // how far along
    if (sweep(A, B, go, s, hitN, at)) {
        on = go * s;
        ConvexShape there = A;
        there.a0 += on; there.a1 += on; there.box.c += on; there.hull.c += on;
        // All of it that comes over the surface, not only what is there first: a
        // cube that lands on a corner is held by the other three as well, or it
        // would go on round that corner and through.
        k = collide(there, B, std::max(contactMargin, whole), n, pa, pb);
        if (k == 0 && !(B.kind == ConvexShape::Tri && B.inner)) { k = 1; n[0] = hitN; pa[0] = pb[0] = at; }
    } else {
        // It misses, or is through the front of a triangle by its middle, which
        // is no way to hit it, or it is its turning that will bring it there:
        // the end of a plank comes down on the floor sooner than its middle's
        // way says. What is found by looking ahead may still be nothing, for
        // the plane across the nearest points goes on past the end of the
        // thing. So each point is followed on its own way, and left out if it
        // comes to its plane where there is nothing. (Two millimetres early:
        // one it only just does not come to it would brush by rounding, and a
        // brush pays the whole bounce. And a quarter longer than the step, for
        // the last relax pass looks one sub step past the end of it.)
        const int found = collide(A, B, margin + length(go), n, pa, pb);
        k = 0;
        for (int i = 0; i < found; ++i) {
            // (the skin of something round stays where it is as it turns)
            const Vec3 arm = A.kind == ConvexShape::Round ? pa[i] + n[i] * A.r : pa[i];
            const Vec3 armB = (B.kind == ConvexShape::Round ? pb[i] - n[i] * B.r : pb[i]) - atB;
            const Vec3 way = go + cross(turnA, arm) - cross(turnB, armB);
            const float near = dot(n[i], way), gap = dot(n[i], pa[i] - pb[i]);
            if (gap > 0.0f && near < -0.001f && gap + 1.25f * near < 0.002f) {
                // Either a point of this comes to that, or one of that to this:
                // the other of the two may be off its own thing's end.
                const Vec3 all = way * std::min(1.25f, gap / -near);
                const auto off = [](const Vec3& p, const ConvexShape& S) {
                    ConvexShape point;
                    point.a0 = point.a1 = p;
                    Vec3 qa, qb, qn;
                    return distanceBetween(point, S, qa, qb, qn) > 0.0025f;
                };
                if ((off(pa[i] + all, B) || off(pa[i], A)) && (off(pb[i] - all, A) || off(pb[i], B))) continue;
            }
            n[k] = n[i]; pa[k] = pa[i]; pb[k] = pb[i];
            ++k;
        }
    }
    for (int i = 0; i < k; ++i) { t[i].n = n[i]; t[i].pa = pa[i] - on; t[i].pb = pb[i]; t[i].pieceB = -1; }
    return k;
}

// The contacts of body bi against static shape `shape` (-1 ground).
void RigidSet::staticContacts(int bi, int shape, const StaticWorld& world, float stepDt,
                              std::vector<RigidContact>& out) {
    RigidBody& b = m_bodies[(size_t)bi];
    const int pieces = rigidShapeCount(b);
    const bool several = b.shape == RigidShapeKind::Compound;
    const Vec3 go = b.v * stepDt;
    const float turn = length(b.w) * rigidReach(b) * stepDt;
    const float margin = contactMargin + length(go) + turn;
    if (b.shape == RigidShapeKind::Wheel) {
        // Which way the surface is comes from the whole wheel as a ball.
        SurfaceHit hit;
        auto touches = [&](const Vec3& p, float r) {
            return shape < 0 ? world.sphereVsGroundAt(b.x, p, r, margin, hit) : world.sphereVsAt(b.x, shape, p, r, margin, hit);
        };
        if (!touches(Vec3(), b.radius)) return;
        Vec3 pts[6];
        const float tube = wheelPoints(b, hit.normal, pts);
        for (const Vec3& p : pts) {
            if (!touches(p, tube) || hit.depth <= -margin) continue;
            Touch t;
            t.n = hit.normal; t.pa = p - hit.normal * tube; t.pb = hit.point;
            t.pieceA = b.piece;
            t.matA = b.material; t.matB = hit.material;
            addContact(bi, -1, shape, t, false, out);
        }
        return;
    }
    const bool quick = !onRope(bi) && dot(go, go) > sq(rigidThin(b));
    // Of something quick or turning fast any corner may be the next one down:
    // all of them are kept, not the four that would hold it if it lay there.
    const bool manyWays = quick || swings(b, 0.25f * stepDt);
    Touches room;
    Touch* const t = room.data();
    int k = 0;
    if (shape >= 0) {
        const StaticShape& s = world.shape(shape);
        if (several || quick) {
            ConvexShape A, B;
            world.shapeAt(shape, b.x, B);
            const Vec3 slo = s.lo - b.x, shi = s.hi - b.x;
            for (int i = 0; i < pieces; ++i) {
                // A fence of sixty pickets lies on all of them: the ones held
                // so far come down to the few that count, and on with the rest.
                if (k + 4 > kTouch) k = thinOut(t, k, bi, -10 - shape);
                if (k + 4 > kTouch) break;
                rigidShapeAt(b, i, b.x, A);
                Vec3 lo, hi;
                A.bounds(lo, hi);
                if (lo.x > shi.x + margin || hi.x < slo.x - margin || lo.y > shi.y + margin || hi.y < slo.y - margin ||
                    lo.z > shi.z + margin || hi.z < slo.z - margin) continue;
                int got;
                if (quick && !wayMeets(lo, hi, go, contactMargin + turn, slo, shi)) continue;
                if (quick) got = sweptContacts(A, B, go, b.w * stepDt, Vec3(), Vec3(), contactMargin + turn, 2.0f * rigidReach(b), t + k, kTouch - k);
                else {
                    Vec3 n[4], pa[4], pb[4];
                    got = collide(A, B, margin, n, pa, pb);
                    for (int j = 0; j < got; ++j) { t[k + j].n = n[j]; t[k + j].pa = pa[j]; t[k + j].pb = pb[j]; t[k + j].pieceB = -1; }
                }
                for (int j = 0; j < got; ++j, ++k) {
                    t[k].pieceA = (int16_t)rigidShapePiece(b, i);
                    t[k].matA = rigidShapeMaterial(b, i);
                }
            }
            if (several && !manyWays) k = thinOut(t, k, bi, -10 - shape);
        } else {
            // Every simple shape against every static one, solved for what it is.
            Vec3 n[4], pa[4], pb[4];
            const Vec3 at = s.c - b.x;
            if (b.shape == RigidShapeKind::Box) {
                const BoxPose A = boxPose(Vec3(), b.q, b.half);
                switch (s.kind) {
                case StaticKind::Box:
                case StaticKind::OBox:
                    k = collideBoxBox(A, boxPose(at, s.kind == StaticKind::OBox ? s.q : Quat::identity(), s.h), margin,
                                      n[0], pa, pb);
                    for (int i = 1; i < k; ++i) n[i] = n[0];
                    break;
                case StaticKind::Capsule:
                    // the post is A here: swap the sides back
                    k = collideCapsuleBox(at, s.h - b.x, s.r, A, margin, n, pb, pa);
                    for (int i = 0; i < k; ++i) n[i] = -n[i];
                    break;
                case StaticKind::Tri: {
                    const Vec3 v[3] = { at, s.h - b.x, s.t - b.x };
                    k = collideBoxTri(A, v, s.r, margin, n[0], pa, pb, (unsigned)(s.flags >> 1) & 7u);
                    for (int i = 1; i < k; ++i) n[i] = n[0];
                    break;
                }
                }
            } else {
                Vec3 a0, a1;
                axisOf(b, Vec3(), a0, a1);
                switch (s.kind) {
                case StaticKind::Box:
                case StaticKind::OBox:
                    k = collideCapsuleBox(a0, a1, b.radius,
                                          boxPose(at, s.kind == StaticKind::OBox ? s.q : Quat::identity(), s.h), margin,
                                          n, pa, pb);
                    break;
                case StaticKind::Capsule:
                    k = collideCapsuleCapsule(a0, a1, b.radius, at, s.h - b.x, s.r, margin, n, pa, pb);
                    break;
                case StaticKind::Tri: {
                    const Vec3 v[3] = { at, s.h - b.x, s.t - b.x };
                    k = collideCapsuleTri(a0, a1, b.radius, v, s.r, margin, n, pa, pb, (unsigned)(s.flags >> 1) & 7u);
                    break;
                }
                }
            }
            for (int i = 0; i < k; ++i) {
                t[i].n = n[i]; t[i].pa = pa[i]; t[i].pb = pb[i];
                t[i].pieceA = b.piece;
                t[i].pieceB = -1;
                t[i].matA = b.material;
            }
        }
        for (int i = 0; i < k; ++i) {
            t[i].matB = s.material;
            addContact(bi, -1, shape, t[i], quick, out);
        }
        return;
    }
    // The ground: a height field, smooth under anything this size. Corners of
    // a box or a hull, the ends and middle of a capsule.
    Vec3 pts[Hull::kMaxVerts];
    float rad[Hull::kMaxVerts];
    for (int i = 0; i < pieces; ++i) {
        int ns;
        Vec3 at;
        Quat q = b.q;
        if (several) {
            const RigidShape& s = b.shapes->list[(size_t)i];
            at = rotate(b.q, s.c);
            q = b.q * s.q;
            if (s.hull) {
                ns = (int)s.hull->verts.size();
                for (int j = 0; j < ns; ++j) { pts[j] = s.hull->verts[(size_t)j]; rad[j] = 0.0f; }
            } else {
                RigidBody one;
                one.shape = s.kind;
                one.half = s.half;
                one.radius = s.radius;
                ns = samples(one, pts, rad);
            }
        } else {
            ns = samples(b, pts, rad);
        }
        for (int j = 0; j < ns; ++j) {
            const Vec3 p = at + rotate(q, pts[j]);
            SurfaceHit hit;
            if (!world.sphereVsGroundAt(b.x, p, rad[j], margin, hit) || hit.depth <= -margin) continue;
            if (k == kTouch) k = thinOut(t, k, bi, -10 - shape);
            if (k == kTouch) break;
            // The deepest point of the sample sphere, on the body; the surface
            // point on the world.
            t[k].n = hit.normal;
            t[k].pa = p - hit.normal * rad[j];
            t[k].pb = hit.point;
            t[k].pieceB = -1;
            t[k].pieceA = (int16_t)rigidShapePiece(b, i);
            t[k].matA = rigidShapeMaterial(b, i);
            t[k].matB = hit.material;
            ++k;
        }
    }
    if (several && !manyWays) k = thinOut(t, k, bi, -10 - shape);
    for (int i = 0; i < k; ++i) addContact(bi, -1, shape, t[i], quick, out);
}

// How far a body can carry a point in one outer step.
static inline float stepReach(const RigidBody& b, float dt) {
    return (length(b.v) + length(b.w) * rigidReach(b)) * dt;
}

void RigidSet::findContacts(const int* groups, int n, const int* pairs, int npairs, const StaticWorld& world,
                            float stepDt, std::vector<RigidContact>& out) {
    if (!out.empty()) {
        // Half way through a step: what the ones found before did stays to be
        // read, and a bounce they owe is paid now, before they are forgotten.
        restitution(out);
        size_t m = 0;
        for (RigidContact& c : out) {
            if (c.sumN <= 0.0f) continue;
            c.spent = true;
            c.massN = c.massT1 = c.massT2 = c.lambdaN = c.jt1 = c.jt2 = c.friction = c.restitution = c.rolling = 0.0f;
            c.jr = Vec3();
            if (&out[m] != &c) out[m] = c;
            ++m;
        }
        out.resize(m);
    }
    prepareJoints(groups, n);
    for (int k = 0; k < n; ++k)
        for (int bi : m_groupBodies[(size_t)groups[k]]) {
            RigidBody& b = m_bodies[(size_t)bi];
            m_memo[(size_t)bi].used = 0;
            b.foundX = b.x;
            b.foundV = b.v;
            b.farFound = contactMargin + length(b.v) * stepDt + rigidThin(b);
        }
    for (int k = 0; k < n; ++k) {
        for (const Cand& cd : m_groupCand[(size_t)groups[k]]) {
            RigidBody& b = m_bodies[(size_t)cd.body];
            if (!b.awake || b.invMass <= 0.0f) continue;
            staticContacts(cd.body, cd.shape, world, stepDt, out);
        }
    }
    for (int pi = 0; pi < npairs; ++pi) {
        const int ga = pairs[2 * pi], gb = pairs[2 * pi + 1];
        for (int ia : m_groupBodies[(size_t)ga]) {
            RigidBody& a = m_bodies[(size_t)ia];
            if (!a.alive) continue;
            Vec3 alo, ahi;
            rigidBounds(a, alo, ahi);
            for (int ib : m_groupBodies[(size_t)gb]) {
                RigidBody& b = m_bodies[(size_t)ib];
                if (!b.alive) continue;
                if (a.invMass <= 0.0f && b.invMass <= 0.0f) continue;
                if (!(a.collideMask & b.layer) || !(b.collideMask & a.layer)) continue;
                const float mg = contactMargin + stepReach(a, stepDt) + stepReach(b, stepDt);
                Vec3 blo, bhi;
                rigidBounds(b, blo, bhi);
                if (alo.x > bhi.x + mg || ahi.x < blo.x - mg || alo.y > bhi.y + mg ||
                    ahi.y < blo.y - mg || alo.z > bhi.z + mg || ahi.z < blo.z - mg) continue;
                Touches room;
                Touch* const t = room.data();
                int k = 0;
                const Vec3 go = (a.v - b.v) * stepDt;
                const bool quick = !onRope(ia) && !onRope(ib) && dot(go, go) > sq(std::min(rigidThin(a), rigidThin(b)));
                if (!quick && a.shape != RigidShapeKind::Compound && b.shape != RigidShapeKind::Compound) {
                    Vec3 pa[4], pb[4], ne[4];
                    k = pairContacts(a, b, pa, pb, ne, mg);
                    for (int i = 0; i < k; ++i) {
                        t[i].n = ne[i]; t[i].pa = pa[i]; t[i].pb = pb[i];
                        t[i].pieceA = a.piece; t[i].pieceB = b.piece;
                        t[i].matA = a.material; t[i].matB = b.material;
                    }
                } else {
                    const float turn = contactMargin + (length(a.w) * rigidReach(a) + length(b.w) * rigidReach(b)) * stepDt;
                    const int na = rigidShapeCount(a), nb = rigidShapeCount(b);
                    ConvexShape A, B;
                    for (int i = 0; i < na; ++i) {
                        rigidShapeAt(a, i, a.x, A);
                        Vec3 lo, hi;
                        A.bounds(lo, hi);
                        for (int j = 0; j < nb; ++j) {
                            if (k + 4 > kTouch) k = thinOut(t, k, ia, ib);
                            if (k + 4 > kTouch) break;
                            rigidShapeAt(b, j, a.x, B, b.owed - a.owed);
                            B.bounds(blo, bhi);
                            if (lo.x > bhi.x + mg || hi.x < blo.x - mg || lo.y > bhi.y + mg || hi.y < blo.y - mg ||
                                lo.z > bhi.z + mg || hi.z < blo.z - mg) continue;
                            int got;
                            if (quick && !wayMeets(lo, hi, go, turn, blo, bhi)) continue;
                            if (quick) got = sweptContacts(A, B, go, a.w * stepDt, b.w * stepDt, (b.x - a.x) + (b.owed - a.owed), turn, 2.0f * std::min(rigidReach(a), rigidReach(b)), t + k, kTouch - k);
                            else {
                                Vec3 pa[4], pb[4], ne[4];
                                got = collide(A, B, mg, ne, pa, pb);
                                for (int q = 0; q < got; ++q) { t[k + q].n = ne[q]; t[k + q].pa = pa[q]; t[k + q].pb = pb[q]; }
                            }
                            for (int q = 0; q < got; ++q, ++k) {
                                t[k].pieceA = (int16_t)rigidShapePiece(a, i);
                                t[k].pieceB = (int16_t)rigidShapePiece(b, j);
                                t[k].matA = rigidShapeMaterial(a, i);
                                t[k].matB = rigidShapeMaterial(b, j);
                            }
                        }
                    }
                    if ((na > 1 || nb > 1) && !quick && !swings(a, 0.25f * stepDt) && !swings(b, 0.25f * stepDt)) k = thinOut(t, k, ia, ib);
                }
                if (k > 0) {
                    if (!a.awake) { a.awake = true; a.still = 0.0f; }
                    if (!b.awake) { b.awake = true; b.still = 0.0f; }
                }
                for (int i = 0; i < k; ++i) addContact(ia, ib, -2, t[i], quick, out);
            }
        }
    }
}

// ------------------------------------------------------ solving contacts --
void RigidSet::warmStart(std::vector<RigidContact>& contacts) {
    for (RigidContact& c : contacts) {
        RigidBody& a = m_bodies[(size_t)c.a];
        RigidBody* b = c.b >= 0 ? &m_bodies[(size_t)c.b] : nullptr;
        // A pin that has turned since is not as heavy there as it was, by up to
        // fifty times: pushed by the old weight it gains speed from every push.
        if (!c.spent && (a.whirls || (b && b->whirls))) weighContact(a, b, c);
        if (c.hit) {                                // the blow has been dealt: dealt again it throws the thing back faster than it came
            c.lambdaN = c.jt1 = c.jt2 = 0.0f;
            c.jr = Vec3();
            continue;
        }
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
            if (c.held) { c.maxLambdaN = std::max(c.maxLambdaN, c.lambdaN); continue; }
            RigidBody& a = m_bodies[(size_t)c.a];
            RigidBody* b = c.b >= 0 ? &m_bodies[(size_t)c.b] : nullptr;
            const float s = gapNow(a, b, c);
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
    for (RigidContact& c : contacts) {
        RigidBody& a = m_bodies[(size_t)c.a];
        c.sumN += c.lambdaN;
        c.sumT += c.t1 * c.jt1 + c.t2 * c.jt2;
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
        if (a.whirls || (b && b->whirls)) weighContact(a, b, c);
        const float vn = dot(c.n, relVel(a, b, c));
        const float imp = -c.massN * (vn + c.restitution * c.vn0);
        const float lam = std::max(c.lambdaN + imp, 0.0f);
        const float dl = lam - c.lambdaN;
        c.lambdaN = lam;
        c.sumN += dl;
        if (dl != 0.0f) contactImpulse(a, b, c, c.n * dl);
        if (c.hit && dl > 0.0f) {
            // All of a quick blow may come here, none of it in the sub steps.
            // Its peak is told as if it took one of them, as theirs is.
            const float push = dl * 960.0f;
            a.hitJ += c.n * dl;
            a.hitPeak = std::max(a.hitPeak, push);
            if (b) { b->hitJ -= c.n * dl; b->hitPeak = std::max(b->hitPeak, push); }
        }
    }
}

bool RigidSet::spinsFast(const int* groups, int n, float h) const {
    const float lim = refreshTurn / h;
    for (int k = 0; k < n; ++k)
        for (int bi : m_groupBodies[(size_t)groups[k]]) {
            const RigidBody& b = m_bodies[(size_t)bi];
            if (!b.awake) continue;
            if (dot(b.w, b.w) > lim * lim) return true;
            if (!onRope(bi) && (strayed(b, h) || swings(b, h))) return true;
        }
    return false;
}

void RigidSet::storeContacts(const int* groups, int n, const std::vector<RigidContact>& contacts) {
    for (int k = 0; k < n; ++k)
        for (int bi : m_groupBodies[(size_t)groups[k]]) m_memo[(size_t)bi].n = 0;
    for (const RigidContact& c : contacts) {
        if (c.spent) continue;
        // With body a; a slab with thirty things on it has no more room, and
        // then the thing on it keeps the point.
        const bool atA = m_memo[(size_t)c.a].n < ContactMemo::kMax;
        if (!atA && (c.b < 0 || m_memo[(size_t)c.b].n >= ContactMemo::kMax)) continue;
        ContactMemo& m = m_memo[(size_t)(atA ? c.a : c.b)];
        ContactMemo::Point& p = m.pt[m.n++];
        p.other = atA ? (c.b >= 0 ? c.b : -10 - c.shape) : c.a;
        p.life = p.other >= 0 ? m_memo[(size_t)p.other].life : 0u;
        p.la = atA ? c.la : c.lb;
        p.lambdaN = c.lambdaN;
        p.jt = c.t1 * c.jt1 + c.t2 * c.jt2;
        p.jr = c.jr;
    }
}

float RigidSet::endGroup(int g, float stepDt) {
    bool still = true, any = false;
    for (int bi : m_groupBodies[(size_t)g]) {
        RigidBody& b = m_bodies[(size_t)bi];
        b.force = Vec3();
        b.torque = Vec3();
        if (!b.alive || !b.awake) continue;
        if (b.kinematic) { still &= !carried(b); continue; }
        any = true;
        const int link = bi < (int)m_chainAt.size() ? m_chainAt[(size_t)bi] : -1;
        if (link >= 0 ? !pieceRests(link, b, stepDt) : length(b.v) > sleepSpeed || length(b.w) > sleepSpin) still = false;
    }
    float t = 0.0f;
    for (int bi : m_groupBodies[(size_t)g]) {
        RigidBody& b = m_bodies[(size_t)bi];
        if (!b.alive || !b.awake) continue;
        b.still = still ? b.still + stepDt : 0.0f;
        t = std::max(t, b.still);
    }
    // A platform that stands is no reason for what lies on it to stay awake.
    if (!any) return still ? 1.0e30f : 0.0f;
    if (still && jointsBusy(g)) {   // a slow motor, a door still closing, a load still swinging
        for (int bi : m_groupBodies[(size_t)g]) m_bodies[(size_t)bi].still = 0.0f;
        return 0.0f;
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
