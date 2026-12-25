// =============================================================================
//  ActiveBody.cpp - building the sixteen parts, driving them, reading them back.
// =============================================================================
#include "ActiveBody.h"
#include "Probe.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

constexpr float kG = 9.81f;
constexpr float kParkY = -4000.0f;      // where released parts wait, asleep

inline Vec3 rotVec(Quat q) {
    if (q.w < 0.0f) q = Quat(-q.x, -q.y, -q.z, -q.w);
    const Vec3 v(q.x, q.y, q.z);
    const float s = length(v);
    if (s < 1.0e-7f) return v * 2.0f;
    return v * (2.0f * std::atan2(s, q.w) / s);
}

inline Quat fromRotVec(const Vec3& v) {
    const float a = length(v);
    if (a < 1.0e-7f) return normalize(Quat(v.x * 0.5f, v.y * 0.5f, v.z * 0.5f, 1.0f));
    const float s = std::sin(0.5f * a) / a;
    return Quat(v.x * s, v.y * s, v.z * s, std::cos(0.5f * a));
}

// A rotation as swing (moves X, no turn about it) then twist about X.
void splitTwist(const Quat& r, Vec3& swing, float& twist) {
    Quat t(r.x, 0.0f, 0.0f, r.w);
    const float l = std::sqrt(t.x * t.x + t.w * t.w);
    t = l > 1.0e-6f ? Quat(t.x / l, 0, 0, t.w / l) : Quat::identity();
    swing = rotVec(r * conjugate(t));
    twist = wrapPi(2.0f * std::atan2(t.x, t.w));
}

Quat joinTwist(const Vec3& swing, float twist) {
    return fromRotVec(Vec3(0.0f, swing.y, swing.z)) * Quat::rotX(twist);
}

inline Quat frameOf(const Vec3& x, const Vec3& y) { return quatFromBasis(x, y, cross(x, y)); }

// The limbs, by LimbReach index: hand l, hand r, foot l, foot r.
struct LimbParts { Part up, low, tip, root; int side; bool arm; };
const LimbParts kLimbs[kLimbCount] = {
    { Part::UpperArmL, Part::ForearmL, Part::HandL, Part::Chest,  0, true  },
    { Part::UpperArmR, Part::ForearmR, Part::HandR, Part::Chest,  1, true  },
    { Part::ThighL,    Part::ShinL,    Part::FootL, Part::Pelvis, 0, false },
    { Part::ThighR,    Part::ShinR,    Part::FootR, Part::Pelvis, 1, false },
};

inline int jointOf(Part p) { return (int)p - 1; }
inline Part partOf(int joint) { return (Part)(joint + 1); }

// The point of a shape furthest along -n (the one resting on a surface with
// normal n). A face or an edge gives its middle, not one of its corners.
Vec3 supportPoint(const RigidBody& b, const Vec3& n) {
    const Vec3 l = rotate(conjugate(b.q), n);
    if (b.shape == RigidShapeKind::Box) {
        const auto pick = [](float d, float h) { return std::fabs(d) < 0.05f ? 0.0f : (d > 0.0f ? -h : h); };
        return b.toWorld(Vec3(pick(l.x, b.half.x), pick(l.y, b.half.y), pick(l.z, b.half.z)));
    }
    const float y = b.shape == RigidShapeKind::Capsule && std::fabs(l.y) > 0.05f ? (l.y > 0.0f ? -b.half.y : b.half.y) : 0.0f;
    return b.toWorld(Vec3(0, y, 0)) - n * b.radius;
}

// First surface straight below p, analytic: the ground, boxes, turned boxes;
// posts and triangles by the world's own (marched) ray.
void groundBelow(const StaticWorld& w, const Vec3& p, float reach, std::vector<int>& cand, float& y, Vec3& n) {
    y = w.hasGround() ? w.groundAt(p.x, p.z) : p.y - reach;
    n = w.hasGround() ? w.groundNormal(p.x, p.z) : Vec3(0, 1, 0);
    cand.clear();
    w.query(Vec3(p.x, std::min(y, p.y) - 0.01f, p.z), Vec3(p.x, p.y, p.z), cand);
    for (int si : cand) {
        const StaticShape& s = w.shape(si);
        if (s.kind == StaticKind::Box || s.kind == StaticKind::OBox) {
            const Quat q = s.kind == StaticKind::OBox ? s.q : Quat::identity();
            const Vec3 o = rotate(conjugate(q), p - s.c), d = rotate(conjugate(q), Vec3(0, -1, 0));
            float t0 = -1.0e9f, t1 = 1.0e9f;
            Vec3 nl(0, 1, 0);
            const float oa[3] = { o.x, o.y, o.z }, da[3] = { d.x, d.y, d.z }, ha[3] = { s.h.x, s.h.y, s.h.z };
            bool hit = true;
            for (int a = 0; a < 3 && hit; ++a) {
                if (std::fabs(da[a]) < 1.0e-6f) { hit = std::fabs(oa[a]) <= ha[a]; continue; }
                float a0 = (-ha[a] - oa[a]) / da[a], a1 = (ha[a] - oa[a]) / da[a];
                float sgn = -1.0f;
                if (a0 > a1) { std::swap(a0, a1); sgn = 1.0f; }
                if (a0 > t0) { t0 = a0; nl = Vec3(a == 0 ? sgn : 0.0f, a == 1 ? sgn : 0.0f, a == 2 ? sgn : 0.0f); }
                t1 = std::min(t1, a1);
            }
            if (!hit || t0 > t1 || t0 < 0.0f) continue;       // missed, or p is inside it
            const float top = p.y - t0;
            if (top > y) { y = top; n = rotate(q, nl); }
        } else {
            SurfaceHit h;
            if (probeWorld(w, p, Vec3(p.x, y, p.z), h) && h.shape == si && h.point.y > y) { y = h.point.y; n = h.normal; }
        }
    }
}

} // namespace

// ------------------------------------------------------------ building ----
ActiveBody::~ActiveBody() { detach(); }

void ActiveBody::init(const HumanRig& rig, const Physique& phys, PhysWorld& world) {
    if (m_world && m_world != &world) detach();
    if (m_active) release();
    m_rig = &rig;
    m_phys = phys;
    m_world = &world;
    buildSpecs();
    m_goal.pose.init(rig.skel);
    m_goal.reset(rig.skel);
    m_sense = BodySense();
    m_sense.mass = phys.mass;
    m_sense.height = phys.height;
}

void ActiveBody::buildSpecs() {
    const HumanRig& r = *m_rig;
    const float M = m_phys.mass;
    m_seen = r.version;
    Pose bind;
    bind.init(r.skel);
    bind.computeWorld(r.skel);
    const auto at = [&](int bone) { return bind.worldPos[(size_t)bone]; };

    // ---- shapes, metres on the reference body ----
    // This person's are those stretched the way their own bones and flesh are:
    // a child's head is most of a grown one, a child's leg less than half.
    struct Shape { RigidShapeKind kind; Vec3 half; float radius, friction; };
    const RigidShapeKind Box = RigidShapeKind::Box, Cap = RigidShapeKind::Capsule;
    const Shape torso[4] = {
        { Box, Vec3(0.150f, 0.090f, 0.100f), 0.0f,   0.65f },   // pelvis
        { Cap, Vec3(0.0f,   0.040f, 0.0f),   0.115f, 0.65f },   // belly
        { Box, Vec3(0.155f, 0.130f, 0.105f), 0.0f,   0.65f },   // chest
        { Cap, Vec3(0.0f,   0.045f, 0.0f),   0.088f, 0.55f },   // head and neck
    };
    const Shape limb[6] = {
        { Cap, Vec3(0.0f,   0.112f, 0.0f),   0.045f, 0.65f },   // upper arm
        { Cap, Vec3(0.0f,   0.100f, 0.0f),   0.037f, 0.65f },   // forearm
        { Box, Vec3(0.016f, 0.066f, 0.040f), 0.0f,   0.90f },   // hand: thin across the palm
        { Cap, Vec3(0.0f,   0.165f, 0.0f),   0.070f, 0.65f },   // thigh
        { Cap, Vec3(0.0f,   0.165f, 0.0f),   0.050f, 0.65f },   // shin
        { Box, Vec3(0.043f, 0.0575f, 0.125f), 0.0f,  0.90f },   // foot, sole on the ground in the bind pose
    };
    const BodyZone zone[4 + 6] = { BodyZone::Pelvis, BodyZone::Belly, BodyZone::Chest, BodyZone::Head,
                                   BodyZone::UpperArm, BodyZone::Forearm, BodyZone::Hand,
                                   BodyZone::Thigh, BodyZone::Shin, BodyZone::Foot };
    // How much longer each part is than the reference one: joint to joint.
    const auto far = [&](Part p) { return length(at(partEndBone(r, p)) - at(partBone(r, p))); };
    float bulk[kPartCount], sum = 0.0f;
    for (int i = 0; i < kPartCount; ++i) {
        const int si = i < 4 ? i : 4 + (i - 4) / 2;
        const Shape& s = i < 4 ? torso[i] : limb[si - 4];
        const Vec3 fat = r.plan.at(zone[si]);
        float longer = fat.y;
        switch (zone[si]) {
        case BodyZone::Chest:    longer = (at(r.neck).y - at(r.spine2).y) / 0.290f; break;
        case BodyZone::Belly:    longer = (at(r.spine2).y - at(r.spine1).y) / 0.140f; break;
        case BodyZone::Head:     longer = (at(r.headEnd).y - at(r.neck).y) / 0.260f; break;
        case BodyZone::UpperArm: longer = far((Part)i) / 0.280f; break;
        case BodyZone::Forearm:  longer = far((Part)i) / 0.250f; break;
        case BodyZone::Hand:     longer = far((Part)i) / 0.140f; break;
        case BodyZone::Thigh:    longer = far((Part)i) / 0.430f; break;
        case BodyZone::Shin:     longer = far((Part)i) / 0.410f; break;
        default: break;
        }
        m_centre[i] = partCentre(r, bind, (Part)i) - at(partBone(r, (Part)i));
        RigidBody& b = m_proto[i];
        b = RigidBody();
        b.shape = s.kind;
        if (s.kind == Cap) {
            b.radius = s.radius * 0.5f * (fat.x + fat.z);
            b.half = Vec3(0.0f, std::max((s.half.y + s.radius) * longer - b.radius, 0.1f * b.radius), 0.0f);
        } else {
            b.half = Vec3(s.half.x * fat.x, s.half.y * longer, s.half.z * fat.z);
            // The sole is on the ground when the ankle is where it belongs.
            if (zone[si] == BodyZone::Foot) b.half.y = at(partBone(r, (Part)i)).y + m_centre[i].y;
        }
        bulk[i] = partMassShare((Part)i) * fat.x * fat.z * longer;
        sum += bulk[i];
        b.friction = s.friction;
        b.restitution = 0.0f;
        b.rolling = 0.008f * r.scale;
        b.user = kPartUser - i;
    }
    for (int i = 0; i < kPartCount; ++i) {
        RigidBody& b = m_proto[i];
        m_share[i] = bulk[i] / sum;
        rigidSetMass(b, m_share[i] * M);
        // A limb hardly resists a turn about its own length, and a bent elbow
        // hangs a hundred times that on it: the solver answers with a shaking
        // arm (12 degrees through the hinge in a sprint). What is carried
        // along the limb outside the bone, muscle and sleeve, is given to it.
        if (cfg.slimInertia > 0.0f && i >= 4) {
            const float across = std::min(b.invI.x, b.invI.z) / cfg.slimInertia;
            b.invI = Vec3(std::min(b.invI.x, across), std::min(b.invI.y, across), std::min(b.invI.z, across));
        }
    }

    // ---- joints ----
    // Joint axes in the bind pose. Limbs: X down the limb, Y the axis of
    // flexion (a turn about it swings the limb forward, +Z), Z what is left (a
    // turn about it swings the limb to -X, the body's left). The trunk: X up,
    // Y the axis of a forward bend.
    const Quat down = frameOf(Vec3(0, -1, 0), Vec3(-1, 0, 0));
    const Quat up   = frameOf(Vec3(0, 1, 0), Vec3(1, 0, 0));
    const float torque75 = M / 75.0f;
    // A cone whose middle is not the bind pose: limits lo..hi on each axis.
    const auto cone = [&](Part p, const Vec3& where, const Quat& F, float yLo, float yHi, float zLo, float zHi,
                          float twist, float torque) {
        JointSpec& j = m_spec[jointOf(p)];
        j.kind = JointKind::Cone;
        j.twistFirst = false;
        const Part par = partParent(p);
        j.pa = where - (at(partBone(r, p)) + m_centre[(int)p]);
        j.pb = where - (at(partBone(r, par)) + m_centre[(int)par]);
        const Vec3 mid(0.0f, 0.5f * (yLo + yHi) * DEG2RAD, 0.5f * (zLo + zHi) * DEG2RAD);
        j.fa = F;
        j.fb = F * fromRotVec(mid);
        j.swingY = 0.5f * (yHi - yLo) * DEG2RAD;
        j.swingZ = 0.5f * (zHi - zLo) * DEG2RAD;
        j.twistMin = -twist * DEG2RAD;
        j.twistMax = twist * DEG2RAD;
        j.torque = torque * torque75;
    };
    const auto hinge = [&](Part p, const Vec3& where, const Vec3& axis, float hi, float torque) {
        JointSpec& j = m_spec[jointOf(p)];
        j.kind = JointKind::Hinge;
        const Part par = partParent(p);
        j.pa = where - (at(partBone(r, p)) + m_centre[(int)p]);
        j.pb = where - (at(partBone(r, par)) + m_centre[(int)par]);
        j.fa = j.fb = frameOf(axis, Vec3(0, 1, 0));
        j.swingY = j.swingZ = 0.0f;
        j.twistMin = -3.0f * DEG2RAD;       // the bind pose is straight, and inside
        j.twistMax = hi * DEG2RAD;
        j.torque = torque * torque75;
    };
    // The trunk bends half way between two bones where it can: the bone in
    // between then takes half the angle and nothing changes length.
    cone(Part::Belly, at(r.spine1), up, -20, 30, -20, 20, 20, 300);
    cone(Part::Chest, (at(r.spine2) + at(r.chest)) * 0.5f, up, -25, 40, -25, 25, 30, 300);
    cone(Part::Head,  (at(r.neck) + at(r.head)) * 0.5f, up, -60, 50, -40, 40, 70, 50);
    for (int s = 0; s < 2; ++s) {
        // Outward is +Z of the joint for the left side and -Z for the right.
        const auto side = [&](float in, float out, float& lo, float& hi) {
            lo = s == 0 ? -in : -out;
            hi = s == 0 ? out : in;
        };
        float lo, hi;
        side(35, 120, lo, hi);
        // 170 forward, not the table's 150: the rig has no moving shoulder
        // blade, and the last 20 degrees to straight up are the blade's.
        cone(sided(Part::UpperArmL, s), at(r.upperarm[s]), down, -50, 170, lo, hi, 80, 80);
        hinge(sided(Part::ForearmL, s), at(r.lowerarm[s]), Vec3(-1, 0, 0), 145, 60);
        // The rig has one bone where a forearm has two: turning the palm over
        // happens at the wrist here.
        // Bent back it goes to a right angle when it is leant on (a hand flat
        // on the ground under a straight arm).
        side(70, 88, lo, hi);
        cone(sided(Part::HandL, s), at(r.hand[s]), down, -25, 25, lo, hi, 85, 15);
        m_spec[jointOf(sided(Part::HandL, s))].twistFirst = true;
        // The rim is an ellipse about 50 degrees forward: a straight leg gets
        // 44 out and 21 in of these, a raised one all of it.
        side(35, 58, lo, hi);
        cone(sided(Part::ThighL, s), at(r.thigh[s]), down, -20, 120, lo, hi, 40, 250);
        hinge(sided(Part::ShinL, s), at(r.calf[s]), Vec3(1, 0, 0), 140, 250);
        // 35 up, not 20: with a bent knee and weight on it an ankle gives that,
        // and a squat needs it. The twist is the shin's two bones again.
        cone(sided(Part::FootL, s), at(r.foot[s]), down, -45, 35, -20, 20, 25, 120);
    }

    // Motor springs: full torque at cfg.motorTurn of error, damped for what
    // hangs below the joint, and never less than cfg.motorLag behind.
    for (int j = 0; j < kJoints; ++j) {
        JointSpec& js = m_spec[j];
        const Vec3 pivot = at(partBone(r, partOf(j))) + m_centre[j + 1] + js.pa;
        float I = 0.0f;
        for (int i = 0; i < kPartCount; ++i) {
            Part p = (Part)i;
            while (p != Part::Count && p != partOf(j)) p = partParent(p);
            if (p == Part::Count) continue;
            const Vec3 c = at(partBone(r, (Part)i)) + m_centre[i];
            I += m_share[i] * M * lengthSq(c - pivot) + 1.0f / std::max(m_proto[i].invI.x, 1.0e-6f);
        }
        js.k = js.torque / cfg.motorTurn;
        js.c = std::max(2.0f * std::sqrt(js.k * I), js.k * cfg.motorLag);
    }
}

void ActiveBody::makeSlots() {
    if (m_made) return;
    RigidSet& rs = m_world->rigids();
    m_group = rs.newGroup();
    for (int i = 0; i < kPartCount; ++i) {
        RigidBody b = m_proto[i];
        b.group = m_group;
        m_body[i] = rs.addBody(b);
    }
    for (int j = 0; j < kJoints; ++j) {
        Joint q;
        q.a = m_body[j + 1];
        q.b = m_body[(int)partParent(partOf(j))];
        q.kind = m_spec[j].kind;
        m_joint[j] = rs.addJoint(q);
    }
    for (int l = 0; l < kLimbCount; ++l) {
        Joint q;
        q.a = m_body[(int)kLimbs[l].tip];
        q.b = -1;
        q.kind = JointKind::Ball;
        q.broken = true;
        m_grip[l] = rs.addJoint(q);
        rs.joint(m_grip[l]).broken = true;
    }
    m_made = true;
    m_world->addHook(this);
    park();
}

void ActiveBody::parkGrips() {
    for (int l = 0; l < kLimbCount; ++l) {
        if (m_made) m_world->rigids().joint(m_grip[l]).broken = true;
        m_gripState[l] = Grip();
    }
}

void ActiveBody::park() {
    RigidSet& rs = m_world->rigids();
    for (int i = 0; i < kPartCount; ++i) {
        RigidBody& b = rs.body(m_body[i]);
        b.x = b.xp = Vec3((float)(m_group % 64) * 4.0f, kParkY, (float)(m_group / 64) * 4.0f);
        b.v = b.w = Vec3();
        b.alive = false;
        b.awake = false;
    }
    parkGrips();
}

void ActiveBody::release() {
    slick(0.0f);
    if (!m_active) return;
    m_active = false;
    park();
}

void ActiveBody::detach() {
    if (m_made && m_world) {
        RigidSet& rs = m_world->rigids();
        m_world->removeHook(this);
        // The world may have been cleared under us: then the parts are gone.
        if (rs.groupCount() > m_group && rs.bodyCount() > m_body[kPartCount - 1]) {
            for (int i = 0; i < kPartCount; ++i) {
                rs.body(m_body[i]).alive = true;        // removeBody skips the dead
                rs.removeBody(m_body[i]);
            }
        }
    }
    m_made = m_active = false;
    m_world = nullptr;
}

// ------------------------------------------------------- joint geometry ----
Quat ActiveBody::jointRel(int j) const {
    const RigidSet& rs = m_world->rigids();
    const Joint& q = rs.joint(m_joint[j]);
    return conjugate(rs.body(q.b).q * q.fb) * (rs.body(q.a).q * q.fa);
}

ActiveBody::Frames ActiveBody::framesFor(int j, const Quat& rel) const {
    const JointSpec& s = m_spec[j];
    if (!s.twistFirst) return { s.fa, s.fb };
    // The solver reads a bend, then a turn about the bent limb. Both frames
    // turned by the turn there is now make that the other way round.
    const Quat r = conjugate(s.fa) * rel * s.fa;
    const Quat T = Quat::rotX(clampf(wrapPi(2.0f * std::atan2(r.x, r.w)), s.twistMin, s.twistMax));
    return { s.fa * T, s.fa * T * (conjugate(s.fa) * s.fb) };
}

// Arms solved by the engine's two bone IK bend the elbow about the other side
// of the same axis: the upper arm and the forearm are both half a turn round
// their own length from where the walk has them. The parts have one elbow, so
// such an arm is read half a turn round. Which it is, the shoulder and the
// elbow say: one of the two readings is an arm that nobody has.
bool ActiveBody::armTurned(int side, const Quat& chest, const Quat& upper, const Quat& lower) const {
    const int ju = jointOf(sided(Part::UpperArmL, side)), jl = jointOf(sided(Part::ForearmL, side));
    const Quat up = conjugate(chest) * upper, low = conjugate(upper) * lower, half = Quat::rotY(PI);
    const float asIs = excessRel(ju, up) + excessRel(jl, low);
    if (asIs < 0.15f) return false;
    return excessRel(ju, up * half) + excessRel(jl, conjugate(half) * low * half) < 0.5f * asIs;
}

Quat ActiveBody::clampRel(int j, const Quat& rel, float share) const {
    const Frames f = framesFor(j, rel);
    return normalize(f.fb * clampToLimits(j, conjugate(f.fb) * rel * f.fa, share) * conjugate(f.fa));
}

float ActiveBody::excessRel(int j, const Quat& rel) const {
    const Frames f = framesFor(j, rel);
    return limitExcess(j, conjugate(f.fb) * rel * f.fa);
}

void ActiveBody::turnFrames(int j) {
    const RigidSet& rs = m_world->rigids();
    m_frames[j] = framesFor(j, conjugate(rs.body(m_body[(int)partParent(partOf(j))]).q) * rs.body(m_body[j + 1]).q);
}

Quat ActiveBody::clampToLimits(int j, const Quat& R, float share) const {
    const JointSpec& s = m_spec[j];
    Vec3 sw;
    float tw;
    splitTwist(R, sw, tw);
    if (s.kind == JointKind::Hinge) {
        sw = Vec3();
    } else {
        const float y = sw.y / (s.swingY * share), z = sw.z / (s.swingZ * share);
        const float rho = std::sqrt(y * y + z * z);
        if (rho > 1.0f) sw = sw * (1.0f / rho);
    }
    const float mid = 0.5f * (s.twistMin + s.twistMax), half = 0.5f * (s.twistMax - s.twistMin) * share;
    tw = clampf(tw, mid - half, mid + half);
    return joinTwist(sw, tw);
}

float ActiveBody::limitExcess(int j, const Quat& R) const {
    const JointSpec& s = m_spec[j];
    Vec3 sw;
    float tw;
    splitTwist(R, sw, tw);
    float e = std::max(s.twistMin - tw, tw - s.twistMax);
    if (s.kind == JointKind::Hinge) return std::max({ e, std::sqrt(sw.y * sw.y + sw.z * sw.z), 0.0f });
    const float y = sw.y / s.swingY, z = sw.z / s.swingZ;
    const float rho = std::sqrt(y * y + z * z);
    if (rho > 1.0f) {
        const float gy = y / (s.swingY * rho), gz = z / (s.swingZ * rho);
        e = std::max(e, (rho - 1.0f) / std::sqrt(gy * gy + gz * gz));
    }
    return std::max(e, 0.0f);
}

float ActiveBody::worstJointError(Part* which) const {
    if (!m_active) return 0.0f;
    float w = 0.0f;
    for (int j = 0; j < kJoints; ++j) {
        const float e = limitExcess(j, jointRel(j));
        if (e > w) { w = e; if (which) *which = partOf(j); }
    }
    return w;
}

float ActiveBody::poseExcess(const Pose& p, Part* worst) const {
    const HumanRig& r = *m_rig;
    float w = 0.0f;
    for (int j = 0; j < kJoints; ++j) {
        const Part child = partOf(j), par = partParent(child);
        Quat a = p.worldRot[(size_t)partBone(r, child)], b = p.worldRot[(size_t)partBone(r, par)];
        for (int s = 0; s < 2; ++s) {
            const Part ua = sided(Part::UpperArmL, s), fa = sided(Part::ForearmL, s);
            if (child != ua && child != fa && child != sided(Part::HandL, s)) continue;
            if (!armTurned(s, p.worldRot[(size_t)r.chest], p.worldRot[(size_t)r.upperarm[s]],
                           p.worldRot[(size_t)r.lowerarm[s]])) continue;
            if (child == ua || child == fa) a = a * Quat::rotY(PI);
            if (par == ua || par == fa) b = b * Quat::rotY(PI);
        }
        const float e = excessRel(j, conjugate(b) * a);
        if (e > w) { w = e; if (worst) *worst = child; }
    }
    return w;
}

float ActiveBody::worstJointGap() const {
    if (!m_active) return 0.0f;
    const RigidSet& rs = m_world->rigids();
    float w = 0.0f;
    for (int j = 0; j < kJoints; ++j) {
        const Joint& q = rs.joint(m_joint[j]);
        const RigidBody& a = rs.body(q.a);
        const RigidBody& b = rs.body(q.b);
        w = std::max(w, length((a.x - b.x) + rotate(a.q, q.pa) - rotate(b.q, q.pb)));
    }
    return w;
}

// The joints as they are `blend` of the way from the pose that was taken over
// (0) to the parts' own geometry (1).
void ActiveBody::placeJoints(float blend) {
    RigidSet& rs = m_world->rigids();
    const Skeleton& sk = m_rig->skel;
    for (int j = 0; j < kJoints; ++j) {
        Joint& q = rs.joint(m_joint[j]);
        const JointSpec& s = m_spec[j];
        q.pa = lerp(m_pa0[j], s.pa, blend);
        q.pb = lerp(m_pb0[j], s.pb, blend);
        q.fa = m_frames[j].fa * slerp(m_fix0[j], Quat::identity(), blend);
        q.fb = m_frames[j].fb;
        const int side = partOf(j) == Part::UpperArmL ? 0 : partOf(j) == Part::UpperArmR ? 1 : -1;
        if (side >= 0) {
            // The shoulder rides the collar bone, which the pose moves.
            const int cl = m_rig->clav[side];
            const Quat c = slerp(m_local0[(size_t)cl], m_goal.pose.localRot[(size_t)cl], blend);
            q.pa = s.pa;
            q.pb = sk.bones[(size_t)cl].bindLocalPos +
                   rotate(c, sk.bones[(size_t)m_rig->upperarm[side]].bindLocalPos) - m_centre[(int)Part::Chest];
        }
    }
}

// ------------------------------------------------------------ hand-over ----
void ActiveBody::takeOver(const Pose& now, const Pose& before, float dt) {
    if (!m_world || !m_rig) return;
    if (m_seen != m_rig->version) buildSpecs();         // they have grown since
    makeSlots();
    const HumanRig& r = *m_rig;
    RigidSet& rs = m_world->rigids();
    const float inv = dt > 1.0e-6f ? 1.0f / dt : 0.0f;
    const float lead = m_world->alpha() * m_world->stepDt;

    bool turned[2];
    for (int s = 0; s < 2; ++s)
        turned[s] = armTurned(s, now.worldRot[(size_t)r.chest], now.worldRot[(size_t)r.upperarm[s]],
                              now.worldRot[(size_t)r.lowerarm[s]]);
    const auto partRot = [&](const Pose& p, Part q) {
        const Quat w = p.worldRot[(size_t)partBone(r, q)];
        const bool arm = q >= Part::UpperArmL && q <= Part::ForearmR;
        return arm && turned[((int)q - (int)Part::UpperArmL) & 1] ? w * Quat::rotY(PI) : w;
    };
    // A pose that jumped (a teleport) has no speed worth keeping.
    const bool jumped = length(now.worldPos[(size_t)r.pelvis] - before.worldPos[(size_t)r.pelvis]) * inv > 60.0f;
    for (int i = 0; i < kPartCount; ++i) {
        const Part p = (Part)i;
        const size_t bone = (size_t)partBone(r, p);
        RigidBody b = m_proto[i];
        b.group = m_group;
        b.q = normalize(partRot(now, p));
        b.x = now.worldPos[bone] + rotate(b.q, m_centre[i]);
        const Quat q0 = normalize(partRot(before, p));
        if (!jumped) {
            b.v = (b.x - (before.worldPos[bone] + rotate(q0, m_centre[i]))) * inv;
            b.w = rotVec(b.q * conjugate(q0)) * inv;
        }
        m_twist0[i] = conjugate(b.q) * now.worldRot[bone];
        // Back to where the last whole step was, so that the pose written
        // this frame is this pose.
        b.x -= b.v * lead;
        b.q = normalize(fromRotVec(b.w * -lead) * b.q);
        b.xp = b.x;
        b.qp = b.q;
        rs.body(m_body[i]) = b;
        m_touch[i] = Touch();
    }
    for (int s = 0; s < 2; ++s) {
        const int f = (int)sided(Part::FootL, s);
        RigidBody& b = rs.body(m_body[f]);
        PartState foot = { b.x, b.q };
        flattenFoot(s, foot);
        m_twist0[f] = conjugate(foot.q) * b.q * m_twist0[f];
        b.x = b.xp = foot.x;
        b.q = b.qp = foot.q;
    }
    m_local0 = now.localRot;
    m_spine0 = conjugate(slerp(now.worldRot[(size_t)r.spine1], now.worldRot[(size_t)r.chest], 0.5f)) *
               now.worldRot[(size_t)r.spine2];
    m_neck0 = conjugate(slerp(now.worldRot[(size_t)r.chest], now.worldRot[(size_t)r.head], 0.5f)) *
              now.worldRot[(size_t)r.neck];

    // Until somebody says otherwise the muscles hold the pose they were in.
    m_goal.reset(r.skel);
    m_goal.pose.localPos = now.localPos;
    m_goal.pose.localRot = now.localRot;

    for (int j = 0; j < kJoints; ++j) {
        const JointSpec& s = m_spec[j];
        Joint& q = rs.joint(m_joint[j]);
        const RigidBody& a = rs.body(q.a);
        const RigidBody& b = rs.body(q.b);
        q.kind = s.kind;
        q.swingY = s.swingY; q.swingZ = s.swingZ;
        q.twistMin = s.twistMin; q.twistMax = s.twistMax;
        q.broken = false;
        q.breakForce = 0.0f;
        q.accP = q.accLock = q.accMotor = Vec3();
        q.accSwing = q.accSwing2 = q.accTwistLo = q.accTwistHi = 0.0f;
        // Both ends at the same point, and no limit passed, to begin with.
        const Vec3 at = ((a.x - b.x) + rotate(a.q, s.pa) + rotate(b.q, s.pb)) * 0.5f;    // from b.x
        m_pb0[j] = rotate(conjugate(b.q), at);
        m_pa0[j] = rotate(conjugate(a.q), at - (a.x - b.x));
        turnFrames(j);
        m_hold[j] = m_want[j] = m_asked[j] = m_sleptWith[j] = conjugate(b.q) * a.q;
        const Quat Fa = a.q * m_frames[j].fa, Fb = b.q * m_frames[j].fb;
        m_fix0[j] = conjugate(Fa) * Fb * clampToLimits(j, conjugate(Fb) * Fa, 1.0f);
    }
    m_age = 0.0f;
    m_air = 0.0f;
    m_calm = 0.0f;
    m_havePath = false;
    m_stepsSinceGoal = 0;
    m_stepsPerGoal = 4;
    parkGrips();
    m_active = true;
    placeJoints(0.0f);
    const BodyGoal hold = m_goal;
    setGoal(hold);
    m_senseFresh = true;
    // Feet that were on the ground still are: nobody should have to wait a
    // step to know what they stand on.
    const BodySense s0 = senseFromPose(r, m_phys, now, before, dt, now.worldPos[(size_t)r.root].y);
    for (int i = 0; i < kPartCount; ++i) {
        m_touch[i].now = m_touch[i].before = s0.part[i].touching;
        m_touch[i].p = s0.part[i].touchPoint;
        m_touch[i].n = Vec3(0, 1, 0);
    }
    m_sense.mass = m_phys.mass;
    m_sense.height = m_phys.height;
    sense();
}

// A walking foot goes over its toes, and the part has none: at the push-off
// the front of it is 3 cm in the ground. The part starts turned about the
// ankle until it is out; the drawn foot does not know (m_twist0).
void ActiveBody::flattenFoot(int side, PartState& s) const {
    const Part f = sided(Part::FootL, side);
    const Vec3 half = m_proto[(int)f].half, ankle = s.x - rotate(s.q, m_centre[(int)f]);
    const StaticWorld& w = m_world->statics();
    static thread_local std::vector<int> cand;
    cand.clear();
    const Vec3 reach(length(half));
    w.query(s.x - reach, s.x + reach, cand);
    for (int it = 0; it < 6; ++it) {
        Vec3 r;
        float depth = 0.003f;
        for (int c = 0; c < 8; ++c) {
            const Vec3 p = s.x + rotate(s.q, Vec3((c & 1) ? half.x : -half.x, (c & 2) ? half.y : -half.y, (c & 4) ? half.z : -half.z));
            SurfaceHit h;
            const auto take = [&]() { if (h.normal.y > 0.5f && h.depth > depth) { depth = h.depth; r = p - ankle; } };
            if (w.sphereVsGround(p, 0.0f, 0.0f, h)) take();
            for (int k : cand) if (w.sphereVs(k, p, 0.0f, 0.0f, h)) take();
        }
        const float lever = lengthXZ(r);
        if (lever < 0.02f) break;
        s.q = normalize(fromRotVec(normalize(cross(r, Vec3(0, 1, 0))) * std::min(depth / lever, 0.4f)) * s.q);
        s.x = ankle + rotate(s.q, m_centre[(int)f]);
    }
}

// A pose may ask for what this person's joints do not do. Where it owns the
// body the parts go as near to it as they can: every joint past its limit is
// brought back to it, with all that hangs on it.
void ActiveBody::fitPath(PartState w[kPartCount]) const {
    const auto bring = [&](int j) {
        const int c = j + 1, par = (int)partParent(partOf(j));
        const Quat rel = conjugate(w[par].q) * w[c].q;
        if (excessRel(j, rel) <= 0.0f) return;
        const Quat turn = normalize(w[par].q * clampRel(j, rel, 0.98f) * conjugate(w[c].q));
        const Vec3 pivot = w[c].x + rotate(w[c].q, m_spec[j].pa);
        for (int i = c; i < kPartCount; ++i) {
            Part p = (Part)i;
            while (p != Part::Count && (int)p != c) p = partParent(p);
            if (p == Part::Count) continue;
            w[i].x = pivot + rotate(turn, w[i].x - pivot);
            w[i].q = normalize(turn * w[i].q);
        }
    };
    for (int j = 0; j < kJoints; ++j) bring(j);
    for (int s = 0; s < 2; ++s) {
        flattenFoot(s, w[(int)sided(Part::FootL, s)]);
        bring(jointOf(sided(Part::FootL, s)));
    }
}

// ----------------------------------------------------------------- goal ----
void ActiveBody::goalWorld(PartState out[kPartCount]) const {
    const Pose& p = m_goal.pose;
    for (int i = 0; i < kPartCount; ++i) {
        const size_t bone = (size_t)partBone(*m_rig, (Part)i);
        out[i].q = p.worldRot[bone];
        out[i].x = p.worldPos[bone] + rotate(out[i].q, m_centre[i]);
    }
}

void ActiveBody::setGoal(const BodyGoal& g) {
    if (&g != &m_goal) m_goal = g;
    if (!m_active) return;
    const HumanRig& r = *m_rig;
    m_goal.pose.computeWorld(r.skel);
    PartState want[kPartCount];
    goalWorld(want);
    for (int s = 0; s < 2; ++s) {
        PartState& ua = want[(int)sided(Part::UpperArmL, s)];
        PartState& fa = want[(int)sided(Part::ForearmL, s)];
        if (armTurned(s, want[(int)Part::Chest].q, ua.q, fa.q)) {
            ua.q = ua.q * Quat::rotY(PI);
            fa.q = fa.q * Quat::rotY(PI);
        }
    }
    float change = 0.0f;
    for (int j = 0; j < kJoints; ++j) {
        const Quat rel = clampRel(j, conjugate(want[(int)partParent(partOf(j))].q) * want[j + 1].q, 0.98f);
        if (m_goal.strength[j + 1] > 0.05f)
            change = std::max(change, length(rotVec(conjugate(m_sleptWith[j]) * rel)));
        m_asked[j] = rel;
        // Somebody lying down is often told to hold the pose they have, made
        // anew from the parts every frame. Followed to the letter that is no
        // hold at all: the goal sags with the body and it creeps for minutes.
        // Lying still, a muscle minds only a change it could feel.
        const Vec3 off = rotVec(rel * conjugate(m_want[j]));
        const float a = length(off), dead = cfg.restDead * m_calm;
        m_want[j] = a > dead ? normalize(fromRotVec(off * (-dead / std::max(a, 1.0e-6f))) * rel) : m_want[j];
    }
    // Path targets run from where the last ones had got to.
    if (m_goal.path > 0.0f) {
        if (!m_havePath) {
            const RigidSet& rs = m_world->rigids();
            for (int i = 0; i < kPartCount; ++i) {
                m_pathFrom[i].x = rs.body(m_body[i]).x;
                m_pathFrom[i].q = rs.body(m_body[i]).q;
            }
        } else {
            const float f = saturate((float)m_stepsSinceGoal / (float)std::max(m_stepsPerGoal, 1));
            for (int i = 0; i < kPartCount; ++i) {
                m_pathFrom[i].x = lerp(m_pathFrom[i].x, m_pathTo[i].x, f);
                m_pathFrom[i].q = slerp(m_pathFrom[i].q, m_pathTo[i].q, f);
            }
        }
        fitPath(want);
        for (int i = 0; i < kPartCount; ++i) m_pathTo[i] = want[i];
        m_havePath = true;
    } else {
        m_havePath = false;
    }
    if (m_stepsSinceGoal > 0) m_stepsPerGoal = m_stepsSinceGoal;
    m_stepsSinceGoal = 0;

    // A sleeper wakes when it is asked for something new.
    bool wanted = change > 0.05f || m_goal.aid > 0.0f || m_goal.path > 0.0f;
    for (int l = 0; l < kLimbCount; ++l) wanted = wanted || m_goal.reach[l].weight > 0.05f;
    if (wanted && asleep()) wake();
}

void ActiveBody::setMotors() {
    RigidSet& rs = m_world->rigids();
    for (int j = 0; j < kJoints; ++j) {
        Joint& q = rs.joint(m_joint[j]);
        const JointSpec& s = m_spec[j];
        const float str = saturate(m_goal.strength[j + 1]), stiff = std::max(m_goal.stiffness, 0.0f);
        // A slack joint is not a bearing: it drags. It holds the bend it has
        // with what little it resists with, and slips when that is not enough.
        const float slack = 1.0f - saturate(str / 0.05f), grab = 0.10f;
        const Quat rel = conjugate(rs.body(q.b).q) * rs.body(q.a).q;
        const Vec3 off = rotVec(rel * conjugate(m_hold[j]));
        const float a = length(off);
        if (slack <= 0.0f) m_hold[j] = rel;
        else if (a > grab) m_hold[j] = normalize(fromRotVec(off * (-grab / a)) * rel);
        const float k = std::max(s.k * str * stiff, slack * cfg.slackTone * s.torque / grab);
        q.motor = true;
        const Quat to = slack <= 0.0f ? m_want[j] : slerp(m_want[j], m_hold[j], slack);
        q.target = conjugate(m_frames[j].fb) * to * m_frames[j].fa;
        q.motorCompliance = k > 1.0e-3f ? 1.0f / k : 1.0e3f;
        q.motorDamping = s.c * (0.04f + 0.96f * std::sqrt(str * std::min(stiff, 1.5f)));
        q.maxTorque = s.torque * std::max(str, cfg.slackTone);
    }
}

// ---------------------------------------------------------------- limbs ----
Vec3 ActiveBody::limbTip(int l) const {
    const LimbParts& L = kLimbs[l];
    const RigidBody& t = m_world->rigids().body(m_body[(int)L.tip]);
    // Relative to the part's centre: the palm's skin, or the sole.
    if (L.arm) return t.toWorld(Vec3(L.side == 0 ? t.half.x : -t.half.x, 0.0f, 0.0f));
    return t.toWorld(Vec3(0.0f, -t.half.y, -0.0125f * m_rig->footScale));
}

Vec3 ActiveBody::palm(int side) const { return m_active ? limbTip(side) : Vec3(); }
Vec3 ActiveBody::sole(int side) const { return m_active ? limbTip(2 + side) : Vec3(); }

// How far the rest of a hand reaches past its palm (a foot past its sole)
// into a surface with normal N: 0 when it lies flat on it.
float ActiveBody::tipSticks(int l, const Vec3& N) const {
    const RigidBody& t = m_world->rigids().body(m_body[(int)kLimbs[l].tip]);
    const Vec3 n = rotate(conjugate(t.q), N);
    return std::max(0.0f, dot(limbTip(l) - t.x, N) + std::fabs(n.x) * t.half.x + std::fabs(n.y) * t.half.y +
                              std::fabs(n.z) * t.half.z);
}

void ActiveBody::applyReach(float) {
    RigidSet& rs = m_world->rigids();
    const HumanRig& r = *m_rig;
    for (int l = 0; l < kLimbCount; ++l) {
        const LimbReach& want = m_goal.reach[l];
        const float w = saturate(want.weight);
        if (w <= 0.001f) { m_swivel[l] = 0.0f; continue; }
        const LimbParts& L = kLimbs[l];
        const float sx = L.side == 0 ? -1.0f : 1.0f;
        RigidBody& root = rs.body(m_body[(int)L.root]);
        RigidBody& tip = rs.body(m_body[(int)L.tip]);
        const int jUp = jointOf(L.up), jLow = jointOf(L.low), jTip = jointOf(L.tip);
        const Vec3 A = root.toWorld(rs.joint(m_joint[jUp]).pb);
        const Vec3 up = rotate(root.q, Vec3(0, 1, 0)), fwd = rotate(root.q, Vec3(0, 0, 1)),
                   out = rotate(root.q, Vec3(sx, 0, 0));
        const Vec3 N = normalizeSafe(want.normal, Vec3(0, 1, 0));
        const Vec3 p = limbTip(l);

        // A hand comes down onto a surface, it does not slide its fingertips
        // along it to the place: until it is over the place it stays clear,
        // and until it lies flat it stays as far off as its fingers stick out.
        // Then it leans on it a little.
        // (A foot's arc is the business of whoever makes the step.)
        Vec3 at = want.at;
        if (L.arm) {
            const float hs = r.handScale;
            const float aside = length(projectOnPlane(want.at - p, N)) - (want.grip > 0.0f ? cfg.graspReach * hs : 0.0f);
            at += N * (clampf(0.7f * (aside - 0.03f * hs), 0.0f, 0.12f * hs) + tipSticks(l, N) - 0.012f * hs);
        }

        // How the tip lies on the surface.
        Quat Qt;
        Vec3 tipAt;                                          // palm or sole from the wrist or ankle, in the tip's frame
        if (L.arm) {
            // Fingers away from the shoulder along the surface, a little
            // towards the head: how a hand lands.
            Vec3 d = projectOnPlane(at - A, N) + projectOnPlane(up, N) * 0.35f;
            d = normalizeSafe(d, normalizeSafe(projectOnPlane(fwd, N), projectOnPlane(Vec3(0, 0.3f, 1), N)));
            const Vec3 by = -d, bx = N * sx;                 // the palm's side of X is the body's middle
            Qt = quatFromBasis(bx, by, cross(bx, by));
            tipAt = Vec3(-sx * tip.half.x, 0, 0) - rs.joint(m_joint[jTip]).pa;
        } else {
            Vec3 d = projectOnPlane(fwd, N);
            if (lengthSq(d) < 0.04f) d = projectOnPlane(up, N) * (fwd.y > 0.0f ? -1.0f : 1.0f);
            d = normalizeSafe(d, Vec3(0, 0, 1));
            Qt = quatFromBasis(cross(N, d), N, d);
            tipAt = Vec3(0, -tip.half.y, -0.0125f * r.footScale) - rs.joint(m_joint[jTip]).pa;
        }

        const float L1 = r.skel.boneLength(L.arm ? r.lowerarm[L.side] : r.calf[L.side]);
        const float L2 = r.skel.boneLength(L.arm ? r.hand[L.side] : r.foot[L.side]);
        // The elbow goes out, back and down; the knee goes forward.
        const Vec3 pole0 = L.arm ? out * 0.8f - fwd * 0.5f - up * 0.35f : fwd + out * 0.15f;
        Vec3 to, u, pole;
        float ca = 1.0f, sa = 0.0f, d = 0.0f;
        const auto solve = [&]() {
            to = at - rotate(Qt, tipAt) - A;
            d = clampf(length(to), std::fabs(L1 - L2) + 0.05f, (L1 + L2) * 0.997f);
            u = normalizeSafe(to, -up);
            pole = normalizeSafe(projectOnPlane(pole0, u), projectOnPlane(L.arm ? -fwd : up, u));
            pole = normalizeSafe(pole, out);
            ca = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
            sa = std::sqrt(std::max(0.0f, 1.0f - ca * ca));
        };
        Quat Qu, Ql;
        const auto place = [&](float swivel) {
            const Vec3 e = pole * std::cos(swivel) + cross(u, pole) * std::sin(swivel);
            const Vec3 mid = u * (L1 * ca) + e * (L1 * sa);
            // Local +Z: into the crook of the elbow, over the front of the knee.
            const Vec3 front = L.arm ? -e : e;
            Qu = boneLook(mid, front);
            Ql = boneLook(u * d - mid, front);
        };
        solve();
        if (L.arm) {
            // The elbow is free to swing round the line from the shoulder to
            // the hand, and goes where the wrist and the shoulder like it.
            const auto cost = [&](float swivel) {
                place(swivel);
                const Quat rel = conjugate(Ql) * Qt;
                const float ew = excessRel(jTip, rel), bend = length(rotVec(rel));
                const float es = excessRel(jUp, conjugate(root.q) * Qu);
                return 6.0f * (ew * ew + es * es) + 0.12f * bend * bend + 0.06f * swivel * swivel;
            };
            float& sw = m_swivel[l];
            float& turn = m_swivelTry[l];                    // one side is tried a step: nobody can see the other
            if (cost(sw + turn) < cost(sw)) sw = clampf(sw + turn, -1.6f, 1.6f);
            else turn = -turn;
        }
        place(m_swivel[l]);
        // A wrist that cannot lay the hand flat there lays it as flat as it
        // can, and the arm still brings the middle of the palm to the place.
        {
            const Quat rel = conjugate(Ql) * Qt;
            if (excessRel(jTip, rel) > 0.0f) {
                Qt = Ql * clampRel(jTip, rel, 0.96f);
                solve();
                place(m_swivel[l]);
            }
        }

        const auto aim = [&](int j, const Quat& parent, const Quat& child) {
            Joint& q = rs.joint(m_joint[j]);
            const Quat rel = clampRel(j, conjugate(parent) * child, 0.98f);
            q.target = slerp(q.target, conjugate(m_frames[j].fb) * rel * m_frames[j].fa, w);
        };
        aim(jUp, root.q, Qu);
        aim(jLow, Qu, Ql);
        aim(jTip, Ql, Qt);

        // Muscles bend a little under load; the last centimetres are pushed
        // by the arm's own strength, with the shoulder pushed back.
        const Vec3 e = at - p;
        const float el = length(e);
        if (el < 0.20f * (L.arm ? r.armScale : r.legScale)) {
            const float str = saturate(m_goal.strength[(int)L.up]) * w;
            const float m75 = m_phys.mass / 75.0f;
            const float cap = cfg.reachAssist * m_spec[jLow].torque / L2 * str;
            const Vec3 vr = tip.pointVel(p) - root.pointVel(A);
            const Vec3 F = clampLength(e * (1200.0f * m75 * str) - vr * (35.0f * m75 * str), cap);
            tip.force += F;
            tip.torque += cross(p - tip.x, F);
            root.force -= F;
            // The shoulder turns the arm as well as pushing it: the pair of
            // forces must not spin the two of them in the air.
            root.torque -= cross(p - root.x, F);
        }
    }
}

void ActiveBody::updateGrips(float stepDt) {
    RigidSet& rs = m_world->rigids();
    for (int l = 0; l < kLimbCount; ++l) {
        const LimbReach& want = m_goal.reach[l];
        Grip& g = m_gripState[l];
        Joint& q = rs.joint(m_grip[l]);
        const bool ask = want.grip > 0.0f && want.weight > 0.3f;
        const bool moved = length(want.at - g.at) > 0.12f * m_rig->handScale;
        // Fingers give for a moment before they open: what counts is the load
        // over a tenth of a second, not the jerk of the catch.
        if (g.on) {
            g.load += (q.lastForce - g.load) * saturate(stepDt / cfg.gripGive);
            if (g.load > want.grip && ask) { g.on = false; g.lost = true; q.broken = true; g.t = 0.0f; }
        }
        if (g.on && (!ask || moved)) { g.on = false; q.broken = true; }
        // ... and can close again on something else, or after a moment.
        if (g.lost && (!ask || moved || (g.t += stepDt) > 0.35f)) g.lost = false;
        if (!ask) { g.at = want.at; continue; }
        if (!g.on && !g.lost) {
            const Vec3 p = limbTip(l);
            g.at = want.at;
            if (length(want.at - p) > cfg.graspReach * m_rig->handScale) continue;
            const RigidBody& t = rs.body(q.a);
            q.pa = rotate(conjugate(t.q), p - t.x);
            q.accP = q.accLock = q.accMotor = Vec3();
            q.motor = false;
            q.broken = false;
            g.on = true;
            g.from = p;
            g.t = 0.0f;
            g.load = 0.0f;
        }
        if (g.on) {
            // Taken where the hand is, drawn to the exact spot after, as fast
            // as the load on the fingers lets it: a body on straight arms
            // comes up with the hand.
            g.t += stepDt * saturate(1.5f - 2.5f * std::max(g.load, q.lastForce) / want.grip);
            // A hand that does not lie flat is held where its edge touches: tied
            // any deeper, the tie and the surface pull it apart.
            const Vec3 N = normalizeSafe(want.normal, Vec3(0, 1, 0));
            const float clear = tipSticks(l, N);
            q.pb = lerp(g.from, want.at + N * clear, smoothstep01(g.t / 0.20f));
            q.pb += N * std::max(0.0f, clear - dot(q.pb - want.at, N));
            q.breakForce = 0.0f;
        }
    }
}

bool ActiveBody::gripping(Limb l) const { return m_active && m_gripState[(int)l].on; }
float ActiveBody::gripForce(Limb l) const {
    return gripping(l) ? m_gripState[(int)l].load : 0.0f;
}

// ------------------------------------------------------ help and a path ----
void ActiveBody::applyAid(float) {
    const float share = saturate(m_goal.aid);
    if (share <= 0.0f) return;
    RigidSet& rs = m_world->rigids();
    RigidBody& pel = rs.body(m_body[0]);
    const float M = m_phys.mass, cap = share * M * kG;
    Vec3 com, vel;
    for (int i = 0; i < kPartCount; ++i) {
        const RigidBody& b = rs.body(m_body[i]);
        com += (b.x - pel.x) * partMassShare((Part)i);
        vel += b.v * partMassShare((Part)i);
    }
    // Along the ground: to the speed asked for, and with none asked for back
    // over the feet.
    Vec3 want = m_goal.aidVel;
    want.y = 0.0f;
    int feet = 0;
    Vec3 mid;
    for (int s = 0; s < 2; ++s) {
        const int f = (int)sided(Part::FootL, s);
        if (!m_touch[f].now) continue;
        mid += limbTip(2 + s) - pel.x;
        ++feet;
    }
    if (feet > 0) {
        const float still = 1.0f - saturate(length(want) / 0.3f);
        Vec3 off = mid * (1.0f / (float)feet) - com;
        off.y = 0.0f;
        want += clampLength(off * 4.0f, 0.8f) * still;
    }
    Vec3 F = clampLength((want - Vec3(vel.x, 0, vel.z)) * (M / 0.12f), cap);
    // Up: to the height the pose has its hips at.
    const Pose& gp = m_goal.pose;
    const float hipWant = gp.worldPos[(size_t)m_rig->pelvis].y - gp.worldPos[(size_t)m_rig->root].y;
    const float hip = pel.x.y - m_sense.groundY;
    const float w = TWO_PI * 1.6f;
    F.y = clampf(M * (w * w * (hipWant - hip) - 2.0f * w * pel.v.y), 0.0f, cap);
    pel.force += F;
    // Against tilt: the pelvis the way the pose holds it, faced where asked.
    const Quat flat = Quat::rotY(m_goal.aidYaw) * conjugate(gp.worldRot[(size_t)m_rig->root]);
    const Quat Q = flat * gp.worldRot[(size_t)m_rig->pelvis];
    const Vec3 e = rotVec(Q * conjugate(pel.q));
    const float ts = m_rig->trunkScale, I = M * 0.10f * ts * ts, wt = TWO_PI * 2.2f;
    pel.torque += clampLength(e * (I * wt * wt) - pel.w * (2.0f * I * wt), cap * 0.22f * ts);
}

void ActiveBody::applyPath(float stepDt) {
    if (m_goal.path <= 0.0f || !m_havePath) return;
    RigidSet& rs = m_world->rigids();
    const float path = saturate(m_goal.path);
    // The body moves with the pose as it moves, and closes what is between
    // them at a pace a person could: a pose far away is walked to, not snapped
    // to. It gets there by its joints. Drawn to its own place each, a forearm
    // and a hand would go different ways and the wrist between them would
    // break; so the pelvis goes to its place, every joint turns to its bend,
    // and where the parts come to is what follows from that.
    const float rate = 30.0f * path / std::max(1.0f - path, 1.0e-3f);
    const float a = path > 0.999f ? 1.0f : 1.0f - std::exp(-rate * stepDt);
    const int   n = std::max(m_stepsPerGoal, 1);
    const float f = saturate((float)(m_stepsSinceGoal + 1) / (float)n), inv = 1.0f / stepDt;
    const float own = m_stepsSinceGoal < n ? 1.0f / (float)n : 0.0f;      // of the pose's own move, this step
    const float close = cfg.pathSpeed * stepDt, turnClose = 2.0f * close, turnMost = 40.0f * stepDt;
    // From one bend towards another, no further than the pose itself turns in
    // this step and a little more.
    const auto towards = [&](const Quat& now, const Quat& from, const Quat& to) {
        const Quat at = slerp(from, to, f);
        const Vec3 e = rotVec(at * conjugate(now));
        const float m = length(e), most = std::min(length(rotVec(to * conjugate(from))) * own, turnMost) + turnClose;
        return m <= most ? at : normalize(fromRotVec(e * (most / m)) * now);
    };
    PartState to[kPartCount];
    {
        const RigidBody& b = rs.body(m_body[0]);
        const Vec3 at = lerp(m_pathFrom[0].x, m_pathTo[0].x, f);
        const float most = std::min(length(m_pathTo[0].x - m_pathFrom[0].x) * own, cfg.maxPartSpeed * stepDt) + close;
        to[0].x = b.x + clampLength(at - b.x, most);
        to[0].q = towards(b.q, m_pathFrom[0].q, m_pathTo[0].q);
    }
    for (int j = 0; j < kJoints; ++j) {
        const Joint& q = rs.joint(m_joint[j]);
        const int c = j + 1, p = (int)partParent(partOf(j));
        const RigidBody& bc = rs.body(m_body[c]);
        const RigidBody& bp = rs.body(m_body[p]);
        // Where the joint sits in the parent: the pose may shrug.
        const auto seat = [&](const Vec3& xp, const Quat& qp, const Vec3& xc, const Quat& qc) {
            return rotate(conjugate(qp), xc - xp + rotate(qc, q.pa));
        };
        const Vec3 s0 = seat(bp.x, bp.q, bc.x, bc.q);
        const Vec3 s1 = lerp(seat(m_pathFrom[p].x, m_pathFrom[p].q, m_pathFrom[c].x, m_pathFrom[c].q),
                             seat(m_pathTo[p].x, m_pathTo[p].q, m_pathTo[c].x, m_pathTo[c].q), f);
        const Quat rel = towards(conjugate(bp.q) * bc.q, conjugate(m_pathFrom[p].q) * m_pathFrom[c].q,
                                 conjugate(m_pathTo[p].q) * m_pathTo[c].q);
        to[c].q = normalize(to[p].q * rel);
        to[c].x = to[p].x + rotate(to[p].q, s0 + clampLength(s1 - s0, close)) - rotate(to[c].q, q.pa);
    }
    // A hand caught between the ground and the arm that comes down on it: a
    // joint bent past its limit has its whole limb give way.
    float yield[kPartCount];
    for (float& y : yield) y = 1.0f;
    for (int j = 0; j < kJoints; ++j) {
        const float y = 1.0f - saturate((limitExcess(j, jointRel(j)) - 0.02f) / 0.08f);
        if (y >= 1.0f) continue;
        for (Part p = partOf(j); p > Part::Head; p = partParent(p)) yield[(int)p] = std::min(yield[(int)p], y);
    }
    for (int i = 0; i < kPartCount; ++i) {
        RigidBody& b = rs.body(m_body[i]);
        Vec3 v = clampLength((to[i].x - b.x) * inv, 40.0f), w = clampLength(rotVec(to[i].q * conjugate(b.q)) * inv, 80.0f);
        float share = a * yield[i];
        const Touch& t = m_touch[i];
        if (t.now) {
            // What it lies on is there whether the pose knows of it or not.
            // Nothing is pushed into it, and a hand or a foot takes its shape.
            const Vec3 r = t.p - b.x;
            const float into = std::min(dot(v + cross(w, r), t.n) - std::min(dot(b.v + cross(b.w, r), t.n), 0.0f), 0.0f);
            v -= t.n * into;
            if (i >= (int)Part::HandL && i <= (int)Part::HandR) share *= cfg.pathTip;
        }
        b.v = lerp(b.v, v, share);
        b.w = lerp(b.w, w, share);
        b.force.y += b.mass() * kG * path;
    }
}

// ----------------------------------------------------------------- steps ----
void ActiveBody::beforeStep(float stepDt) {
    if (!m_active) return;
    if (m_senseFresh) {
        for (Touch& t : m_touch) { t.hit = 0.0f; t.speed = 0.0f; }
        m_senseFresh = false;
    }
    RigidSet& rs = m_world->rigids();
    for (int i = 0; i < kPartCount; ++i) {
        m_velBefore[i] = rs.body(m_body[i]).v;
        m_spinBefore[i] = rs.body(m_body[i]).w;
    }
    const bool blending = m_age <= cfg.blendIn + 2.0f * stepDt;
    if (!asleep())
        for (int j = 0; j < kJoints; ++j) {
            if (!m_spec[j].twistFirst) continue;
            turnFrames(j);
            Joint& q = rs.joint(m_joint[j]);
            q.fa = m_frames[j].fa;
            q.fb = m_frames[j].fb;
        }
    if (blending) placeJoints(smoothstep01(m_age / cfg.blendIn));
    m_age += stepDt;
    if (m_slick > 0.0f && (m_slick -= stepDt) <= 0.0f) slick(0.0f);
    if (!asleep()) {
        setMotors();
        applyReach(stepDt);
        updateGrips(stepDt);
        applyAid(stepDt);
        applyPath(stepDt);
    }
    ++m_stepsSinceGoal;
}

void ActiveBody::afterStep(float stepDt) {
    if (!m_active) return;
    RigidSet& rs = m_world->rigids();
    bool any = false;
    const bool sleeping = asleep();
    for (int i = 0; i < kPartCount; ++i) {
        const RigidBody& b = rs.body(m_body[i]);
        Touch& t = m_touch[i];
        if (sleeping) { any = any || t.now; continue; }     // what it lay on when it dropped off
        t.before = t.now;
        const float J = length(b.hitJ);
        t.now = b.hitPeak > 0.0f && J > 1.0e-7f;
        if (!t.now) continue;
        any = true;
        t.n = b.hitJ * (1.0f / J);
        t.p = supportPoint(b, t.n);
        t.hit += J;
        if (!t.before) {
            const float into = -dot(t.n, m_velBefore[i] + cross(m_spinBefore[i], t.p - b.x));
            t.speed = std::max(t.speed, into);
        }
    }
    m_air = any ? 0.0f : m_air + stepDt;
    if (sleeping) {
        for (int j = 0; j < kJoints; ++j) m_sleptWith[j] = m_asked[j];
        return;
    }
    // Lying, and hardly moving: see setGoal.
    const RigidBody& pel = rs.body(m_body[0]);
    const RigidBody& chest = rs.body(m_body[(int)Part::Chest]);
    bool rest = m_touch[0].now || m_touch[(int)Part::Chest].now || m_touch[(int)Part::Belly].now;
    rest = rest && chest.x.y - pel.x.y < 0.5f * length(chest.x - pel.x);
    for (int i = 0; i < kPartCount && rest; ++i) {
        const RigidBody& b = rs.body(m_body[i]);
        rest = lengthSq(b.v) < 0.25f * 0.25f && lengthSq(b.w) < 1.5f * 1.5f;
    }
    m_calm = saturate(m_calm + (rest ? stepDt / 0.4f : -stepDt / 0.1f));
}

bool ActiveBody::asleep() const { return m_active && !m_world->rigids().groupAwake(m_group); }
void ActiveBody::slick(float seconds) {
    if (!m_active) return;
    m_slick = seconds;
    for (Part p : { Part::FootL, Part::FootR })
        m_world->rigids().body(m_body[(int)p]).friction = seconds > 0.0f ? 0.02f : m_proto[(int)p].friction;
}
void ActiveBody::sleep() {
    if (!m_active || asleep()) return;
    m_world->rigids().sleepGroup(m_group);
    // What it holds now is what it sleeps with, or the next goal is news to it.
    for (int j = 0; j < kJoints; ++j) m_sleptWith[j] = m_asked[j];
}
void ActiveBody::wake() { if (m_active) m_world->rigids().wakeGroup(m_group); }

void ActiveBody::impulse(Part p, const Vec3& J, const Vec3& at) {
    if (!m_active || p >= Part::Count) return;
    RigidSet& rs = m_world->rigids();
    wake();
    Vec3 rest = J, where = at;
    for (Part q = p; q != Part::Count; q = partParent(q)) {
        const RigidBody& b = rs.body(m_body[(int)q]);
        const Vec3 take = clampLength(rest, cfg.maxPartSpeed / b.invMass);
        rs.applyImpulse(m_body[(int)q], take, where);
        rest -= take;
        if (lengthSq(rest) < 1.0e-6f) return;
        if (q != Part::Pelvis) where = b.toWorld(rs.joint(m_joint[jointOf(q)]).pa);
    }
    addVelocity(rest * (1.0f / m_phys.mass));
}

void ActiveBody::addVelocity(const Vec3& dv) {
    if (!m_active) return;
    wake();
    for (int i = 0; i < kPartCount; ++i) m_world->rigids().body(m_body[i]).v += dv;
}

float ActiveBody::kinetic() const {
    if (!m_active) return 0.0f;
    float e = 0.0f;
    for (int i = 0; i < kPartCount; ++i) {
        const RigidBody& b = m_world->rigids().body(m_body[i]);
        const Vec3 l = rotate(conjugate(b.q), b.w);
        e += 0.5f * b.mass() * lengthSq(b.v) +
             0.5f * (l.x * l.x / b.invI.x + l.y * l.y / b.invI.y + l.z * l.z / b.invI.z);
    }
    return e;
}

// ----------------------------------------------------------------- sense ----
void ActiveBody::setPerson(float health, float strain, const float limp[2], bool conscious, bool alive) {
    m_sense.health = health;
    m_sense.strain = strain;
    m_sense.limp[0] = limp[0];
    m_sense.limp[1] = limp[1];
    m_sense.conscious = conscious;
    m_sense.alive = alive;
}

const BodySense& ActiveBody::sense() {
    if (!m_active) return m_sense;
    const RigidSet& rs = m_world->rigids();
    Vec3 com, comV;
    for (int i = 0; i < kPartCount; ++i) {
        const RigidBody& b = rs.body(m_body[i]);
        const Touch& t = m_touch[i];
        PartSense& p = m_sense.part[i];
        p.pos = b.x;
        p.rot = b.q;
        p.vel = b.v;
        p.spin = b.w;
        p.touching = t.now;
        p.touchPoint = t.p;
        p.touchNormal = t.now ? t.n : Vec3(0, 1, 0);
        p.hit = t.hit;
        p.hitSpeed = t.speed;
        com += (b.x - rs.body(m_body[0]).x) * m_share[i];
        comV += b.v * m_share[i];
    }
    com += rs.body(m_body[0]).x;
    static thread_local std::vector<int> cand;
    groundBelow(m_world->statics(), com + Vec3(0, 0.05f, 0), 60.0f, cand, m_sense.groundY, m_sense.groundN);
    m_sense.airTime = m_air;
    m_sense.world = &m_world->statics();
    finishSense(m_sense);
    // Those shares are a grown body's. A child's head is a fifth of it.
    m_sense.com = com;
    m_sense.comVel = comV;
    m_sense.comAbove = com.y - m_sense.groundY;
    m_senseFresh = true;
    return m_sense;
}

float ActiveBody::deepest(Part* which) const {
    if (!m_active) return 0.0f;
    const RigidSet& rs = m_world->rigids();
    const StaticWorld& w = m_world->statics();
    float worst = 0.0f;
    std::vector<int> cand;
    for (int i = 0; i < kPartCount; ++i) {
        const RigidBody& b = rs.body(m_body[i]);
        Vec3 pts[8];
        int n = 0;
        if (b.shape == RigidShapeKind::Box)
            for (int c = 0; c < 8; ++c)
                pts[n++] = b.toWorld(Vec3((c & 1) ? b.half.x : -b.half.x, (c & 2) ? b.half.y : -b.half.y,
                                          (c & 4) ? b.half.z : -b.half.z));
        else
            for (int c = -1; c <= 1; ++c) pts[n++] = b.toWorld(Vec3(0, (float)c * b.half.y, 0));
        const float rad = b.shape == RigidShapeKind::Box ? 0.0f : b.radius;
        float here = 0.0f;
        for (int c = 0; c < n; ++c) {
            SurfaceHit h;
            if (w.sphereVsGround(pts[c], rad, 0.0f, h)) here = std::max(here, h.depth);
            cand.clear();
            w.query(pts[c] - Vec3(rad), pts[c] + Vec3(rad), cand);
            for (int s : cand) if (w.sphereVs(s, pts[c], rad, 0.0f, h)) here = std::max(here, h.depth);
        }
        if (here > worst) { worst = here; if (which) *which = (Part)i; }
    }
    return worst;
}

// ------------------------------------------------------- parts -> a pose ----
void ActiveBody::writePose(Pose& out) const {
    if (!m_active) return;
    const HumanRig& r = *m_rig;
    const Skeleton& sk = r.skel;
    const RigidSet& rs = m_world->rigids();
    if ((int)out.localRot.size() != sk.count()) out.init(sk);
    const float s = smoothstep01(m_age / cfg.blendIn);
    // The frame ends part way into a step the physics has not taken yet.
    const float lead = m_world->alpha() * m_world->stepDt;

    Quat part[kPartCount];
    for (int i = 0; i < kPartCount; ++i) {
        const RigidBody& b = rs.body(m_body[i]);
        part[i] = normalize(fromRotVec(b.w * lead) * b.q);
    }
    // A blow that stops a hand dead while the body behind it does 5 m/s bends
    // the wrist past its stop for a frame or two, until the shock has gone up
    // the arm. The stop is what is drawn.
    for (int j = 0; j < kJoints; ++j) {
        const Quat& par = part[(int)partParent(partOf(j))];
        const Quat fix = slerp(m_fix0[j], Quat::identity(), s);
        const Quat rel = conjugate(par) * part[j + 1];
        const Frames f = framesFor(j, rel);
        const Quat Fa = f.fa * fix, R = conjugate(f.fb) * rel * Fa;
        const float past = limitExcess(j, R), give = 0.05f;
        if (past > give)
            part[j + 1] = normalize(par * f.fb * slerp(clampToLimits(j, R, 1.0f), R, give / past) * conjugate(Fa));
    }
    const RigidBody& pel = rs.body(m_body[0]);
    Vec3 hip = pel.x + pel.v * lead - rotate(part[0], m_centre[0]);
    for (int i = 0; i < kPartCount; ++i) {
        // A foot taken at the push-off may be sixty degrees off its part (flattenFoot):
        // that takes its time, or the toes whip round.
        const float off = length(rotVec(m_twist0[i])), slow = std::max(off / 0.28f, 1.0f);
        part[i] = normalize(part[i] * slerp(m_twist0[i], Quat::identity(), smoothstep01(m_age / (cfg.blendIn * slow))));
    }

    // The root is the character's place: under the hips, facing where the
    // chest faces.
    Vec3 rootPos(hip.x, m_sense.groundY, hip.z);
    Quat rootRot = Quat::rotY(m_sense.yaw);
    const float w = smoothstep01((m_goal.path - 0.8f) / 0.2f);
    const Pose& gp = m_goal.pose;
    if (w > 0.0f) {
        rootPos = lerp(rootPos, gp.worldPos[(size_t)r.root], w);
        rootRot = slerp(rootRot, gp.worldRot[(size_t)r.root], w);
        hip = lerp(hip, gp.worldPos[(size_t)r.pelvis], w);
    }

    const Quat spine2 = slerp(part[(int)Part::Belly], part[(int)Part::Chest], 0.5f) *
                        slerp(m_spine0, Quat::identity(), s);
    const Quat neck = slerp(part[(int)Part::Chest], part[(int)Part::Head], 0.5f) *
                      slerp(m_neck0, Quat::identity(), s);
    for (int i = 0; i < sk.count(); ++i) {
        const size_t b = (size_t)i;
        if (i == r.root) {
            out.localPos[b] = out.worldPos[b] = rootPos;
            out.localRot[b] = out.worldRot[b] = rootRot;
            continue;
        }
        const size_t par = (size_t)sk.bones[b].parent;
        out.localPos[b] = i == r.pelvis ? rotate(conjugate(rootRot), hip - rootPos) : sk.bones[b].bindLocalPos;
        Quat world;
        bool own = true;
        if (i == r.spine2) world = spine2;
        else if (i == r.neck) world = neck;
        else {
            own = false;
            for (int p = 0; p < kPartCount && !own; ++p)
                if (partBone(r, (Part)p) == i) { world = part[p]; own = true; }
        }
        Quat local = own ? normalize(conjugate(out.worldRot[par]) * world)
                         : slerp(m_local0[b], gp.localRot[b], s);
        if (w > 0.0f) local = i == r.pelvis ? conjugate(rootRot) * slerp(world, gp.worldRot[b], w)
                                            : slerp(local, gp.localRot[b], w);
        out.localRot[b] = local;
        out.worldRot[b] = out.worldRot[par] * local;
        out.worldPos[b] = out.worldPos[par] + rotate(out.worldRot[par], out.localPos[b]);
    }
}

} // namespace pm
