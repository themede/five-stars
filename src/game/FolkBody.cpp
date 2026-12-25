#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {

const HumanRig& folkRig() {
    static const HumanRig rig = [] { HumanRig r; r.build(); return r; }();
    return rig;
}

FolkPose::FolkPose() { pose.init(folkRig().skel); }

// From the wrist to the bar in a closed hand (WeaponHold has the same two numbers).
static constexpr float kBarIn = 0.036f, kBarDown = 0.083f;

Vec3 folkPalm(const FolkPose& p, int side) {
    const HumanRig& r = folkRig();
    return (p.pose.worldPos[(size_t)r.hand[side]] + rotate(p.pose.worldRot[(size_t)r.hand[side]], Vec3(side ? -kBarIn : kBarIn, -kBarDown, 0))) * p.scale;
}

void folkBones(const FolkPose& p, const HumanRig& mesh, const Mat4& place, Mat4* out) {
    // One factor from the mesh to the reference body and on to this person.
    const float grow = p.scale / std::max(mesh.scale, 0.01f);
    for (int i = 0; i < kHumanSkinBoneCount; ++i) {
        // Bind rotations are all identity, so the inverse bind is a shift and the
        // three products come down to one.
        const Quat& q = p.pose.worldRot[(size_t)i];
        const Mat4 b = matFromQuatPos(q, p.pose.worldPos[(size_t)i] * p.scale);
        const Vec3& o = mesh.skel.bindWorldPos[(size_t)i];
        Mat4& m = out[i];
        for (int c = 0; c < 3; ++c) {
            for (int k = 0; k < 3; ++k) m.m[k][c] = grow * (b.m[k][0] * place.m[0][c] + b.m[k][1] * place.m[1][c] + b.m[k][2] * place.m[2][c]);
            m.m[3][c] = b.m[3][0] * place.m[0][c] + b.m[3][1] * place.m[1][c] + b.m[3][2] * place.m[2][c] + place.m[3][c]
                      - o.x * m.m[0][c] - o.y * m.m[1][c] - o.z * m.m[2][c];
        }
        m.m[0][3] = m.m[1][3] = m.m[2][3] = 0.0f;
        m.m[3][3] = 1.0f;
    }
}

void folkPose(FolkAct act, float t, const FolkWho& who, const FolkFit& fit, FolkPose& out) {
    folk::Body b(out, t, who, fit);
    if (!folk::poseStand(b, act) && !folk::poseSit(b, act) && !folk::poseWork(b, act)) folk::poseStand(b, FolkAct::Stand);
}

namespace folk {

float drift(float t, uint32_t seed, float period, float move) {
    const float u = t / period + unit(seed, 11) * 16.0f, i = std::floor(u);
    const uint32_t n = (uint32_t)(int)i;
    return lerpf(both(seed, n), both(seed, n + 1), smootherstep01(((u - i) * period - (period - move)) / move));
}

float spell(float t, uint32_t seed, float period, float share, float ease) {
    const float at = wrap01(t / period + unit(seed, 13)) * period, on = share * period;
    return smoothstep01(at / ease) * smoothstep01((on - at) / ease);
}

float wander(float t, uint32_t seed, float hz) {
    const float a = TWO_PI * hz * t + 40.0f * unit(seed, 17);
    return 0.55f * std::sin(a) + 0.30f * std::sin(a * 1.73f + 1.1f) + 0.15f * std::sin(a * 2.9f + 2.3f);
}

Body::Body(FolkPose& o, float time, const FolkWho& w, const FolkFit& f)
    : r(folkRig()), out(o), fit(f), who(w), t(time), seed(w.seed), inv(1.0f / std::max(w.scale, 0.3f)) {
    o.items = 0;
    o.scale = std::max(w.scale, 0.3f);
    o.pose.worldPos[(size_t)r.root] = Vec3();
    o.pose.worldRot[(size_t)r.root] = Quat::identity();
}

void Body::put(int bone, const Quat& q) {
    const Bone& b = r.skel.bones[(size_t)bone];
    Pose& p = out.pose;
    p.worldRot[(size_t)bone] = q;
    p.worldPos[(size_t)bone] = p.worldPos[(size_t)b.parent] + rotate(p.worldRot[(size_t)b.parent], b.bindLocalPos);
}

void Body::pelvis(const Vec3& where, const Quat& q) {
    out.pose.worldPos[(size_t)r.pelvis] = where;
    out.pose.worldRot[(size_t)r.pelvis] = q;
    for (int i = 0; i < 2; ++i) put(r.thigh[i], q);
}

void Body::spine(float pitch, float yaw, float roll, float shrug) {
    // Breath: the ribs open and the shoulders ride on them.
    const float breath = std::sin(t * 1.55f + 6.0f * unit(seed, 3));
    pitch -= 0.012f * breath;
    const Quat q = rot(r.pelvis);
    auto part = [&](float s) { return q * (Quat::rotY(yaw * s) * Quat::rotX(pitch * s) * Quat::rotZ(roll * s)); };
    put(r.spine1, part(0.30f));
    put(r.spine2, part(0.65f));
    const Quat c = part(1.0f);
    put(r.chest, c);
    put(r.neck, c);
    for (int i = 0; i < 2; ++i) {
        put(r.clav[i], c * Quat::rotZ(sign(i) * (shrug + 0.010f * breath)));
        put(r.upperarm[i], c);
    }
}

void Body::head(float yaw, float pitch, float roll) {
    const Quat c = rot(r.chest);
    Quat want = Quat::rotY(yaw) * Quat::rotX(pitch) * Quat::rotZ(roll);
    // No further from the chest than a neck goes.
    const float d = std::min(1.0f, std::fabs(dot(c, want))), angle = 2.0f * std::acos(d);
    if (angle > 1.15f) want = slerp(c, want, 1.15f / angle);
    put(r.neck, nlerp(c, want, 0.42f));
    put(r.head, want);
    put(r.headEnd, want);
}

void Body::lookAt(const Vec3& p, float share, float yaw, float pitch) {
    const Vec3 d = p - (at(r.neck) + Vec3(0, 0.17f, 0.08f));
    const float y = std::atan2(d.x, std::max(d.z, 0.02f)), x = -std::atan2(d.y, std::sqrt(d.x * d.x + d.z * d.z));
    head(lerpf(yaw, y, share), lerpf(pitch, 0.72f * x, share));          // the eyes do the rest
}

// ---- limbs ----------------------------------------------------------------------
// `way` is the side of the joint a bone's own +z looks to: a knee bends towards it, an
// elbow away from it. Gives back the lower bone's direction.
Vec3 Body::bend(int a, int b, const Vec3& end, const Vec3& pole, float l1, float l2, float way) {
    Pose& p = out.pose;
    const Vec3 root = p.worldPos[(size_t)a], d = end - root;
    const float dl = clampf(length(d), 0.29f * (l1 + l2), 0.9985f * (l1 + l2));
    const Vec3 u = normalizeSafe(d, Vec3(0, -1, 0));
    const Vec3 v = normalizeSafe(pole - u * dot(pole, u), Vec3(0, 0, way));
    const float ca = clampf((l1 * l1 + dl * dl - l2 * l2) / (2.0f * l1 * dl), -1.0f, 1.0f);
    const float sa = std::sqrt(1.0f - ca * ca);
    const Vec3 upper = u * ca + v * sa, mid = root + upper * l1, tip = root + u * dl;
    const Vec3 lower = (tip - mid) * (1.0f / l2);
    p.worldRot[(size_t)a] = boneLook(upper, v * way);
    p.worldPos[(size_t)b] = mid;
    p.worldRot[(size_t)b] = boneLook(lower, v * way);
    return lower;
}

void Body::leg(int side, const Vec3& ankle, float pitch, float yaw, const Vec3& knee) {
    bend(r.thigh[side], r.calf[side], ankle, knee, r.thighLen, r.calfLen, 1.0f);
    put(r.foot[side], Quat::rotY(yaw) * Quat::rotX(pitch));
    put(r.toe[side], rot(r.foot[side]) * Quat::rotX(-0.75f * saturate(pitch)));      // the toes stay on the floor
}

void Body::legFree(int side, const Vec3& ankle, const Vec3& knee, float flex) {
    bend(r.thigh[side], r.calf[side], ankle, knee, r.thighLen, r.calfLen, 1.0f);
    put(r.foot[side], rot(r.calf[side]) * Quat::rotX(flex));
    put(r.toe[side], rot(r.foot[side]));
}

float Body::hipsOver(const Vec3& where, const Quat& q, const Vec3& left, const Vec3& right, float stretch) const {
    float y = 1e9f;
    const float reach = stretch * r.legReach;
    for (int i = 0; i < 2; ++i) {
        const Vec3 o = rotate(q, r.skel.bones[(size_t)r.thigh[i]].bindLocalPos), a = i ? right : left;
        const float dx = where.x + o.x - a.x, dz = where.z + o.z - a.z;
        y = std::min(y, a.y + std::sqrt(std::max(reach * reach - dx * dx - dz * dz, 0.04f)) - o.y);
    }
    return y;
}

Body::Stance Body::idle(float wide) const {
    Stance s;
    s.wide = wide + 0.025f * unit(seed, 21);
    s.stagger = 0.07f * both(seed, 22);
    s.toe = 0.10f + 0.14f * unit(seed, 23);
    // Nobody stands in the middle: it is one leg or the other.
    const float w = drift(t, seed + 5, 9.0f + 5.0f * unit(seed, 24), 1.6f);
    s.weight = 0.95f * w / (std::fabs(w) + 0.16f);
    return s;
}

void Body::stand(const Stance& s) {
    const float yy = r.ankleHeight;
    Vec3 a[2];
    float yaw[2];
    for (int i = 0; i < 2; ++i) {
        a[i] = Vec3(sign(i) * s.wide, yy, sign(i) * -0.5f * s.stagger);
        yaw[i] = sign(i) * s.toe;
    }
    const float w = clampf(s.weight, -1.0f, 1.0f);
    // The loaded hip rides up and out over its foot.
    const Quat q = Quat::rotY(s.turn) * Quat::rotX(s.tilt) * Quat::rotZ(0.065f * w);
    Vec3 h(w * s.wide * 0.62f + 0.004f * wander(t, seed + 1, 0.11f), 0, s.back + 0.006f * wander(t, seed + 2, 0.09f) - 0.25f * w * s.stagger);
    h.y = std::min(hipsOver(h, q, a[0], a[1]), r.hipHeight + 0.05f) - s.drop;
    pelvis(h, q);
    for (int i = 0; i < 2; ++i) {
        const Vec3 f(std::sin(yaw[i]), 0, std::cos(yaw[i]));
        leg(i, a[i], 0.0f, yaw[i], f);
    }
}

void Body::sit(const Seat& s) {
    const float hip = m(fit.seat) + 0.088f, floor = m(fit.rest) + r.ankleHeight;
    const Quat q = Quat::rotY(s.turn) * Quat::rotX(-s.back) * Quat::rotZ(0.02f * wander(t, seed + 1, 0.05f));
    const Vec3 joint(s.side, hip, hipZ);
    pelvis(joint + rotate(q, Vec3(0, r.skel.bindWorldPos[(size_t)r.pelvis].y - r.hipHeight, 0)), q);
    spine(s.back + s.slump, -s.turn * 0.4f, 0.0f);
    if (!s.legs) return;
    for (int i = 0; i < 2; ++i) {
        const float out_ = sign(i) * (r.hipHalfWidth + s.apart * 0.5f);
        Vec3 a(s.side + out_ + 0.25f * s.apart * sign(i), floor, hipZ + 0.395f + s.ahead + 0.02f * both(seed, 31u + (uint32_t)i));
        // A floor too far down is not reached for: the shins hang.
        const float gap = hip - floor;
        float pitch = 0.0f;
        if (gap > 0.50f) { a.y = hip - 0.46f; pitch = 0.45f; }
        leg(i, a, pitch, sign(i) * (0.06f + s.apart * 0.6f), Vec3(sign(i) * 0.30f * s.apart, 1.0f, 0.45f));
    }
}

// ---- arms -----------------------------------------------------------------------
void Body::setHand(int side, const Vec3& fd, const Vec3& f, const Vec3& n) {
    const Vec3 x = n * -sign(side), y = -f, z = cross(x, y);
    // The forearm takes near half of the wrist's roll, as the two bones in it do.
    const Vec3 a = rotate(rot(r.lowerarm[side]), Vec3(0, 0, 1));
    const Vec3 b = normalizeSafe(z - fd * dot(z, fd), a);
    out.pose.worldRot[(size_t)r.lowerarm[side]] = boneLook(fd, normalizeSafe(a * 0.55f + b * 0.45f, a));
    put(r.hand[side], quatFromBasis(x, y, z));
    put(r.handEnd[side], rot(r.hand[side]));
}

// The hand and the forearm settle between them: where the fingers point moves the
// wrist, and the wrist moves the forearm. Always the same few rounds, and what is
// over a wrist's limit is taken off exactly: a hand that moves smoothly stays smooth.
void Body::settle(int side, const Vec3& palm_, Vec3 f, const Vec3& n_, const Vec3& elbow) {
    constexpr float kCos = 0.53f, kSin = 0.848f;                  // 58 degrees
    Vec3 fd, n;
    for (int k = 0; k < 5; ++k) {
        n = normalizeSafe(n_ - f * dot(n_, f), Vec3(0, -1, 0));
        fd = bend(r.upperarm[side], r.lowerarm[side], palm_ - n * kBarIn - f * kBarDown, elbow, r.upperArmLen, r.forearmLen, -1.0f);
        const float c = dot(f, fd);
        if (c < kCos && k < 4) f = fd * kCos + normalizeSafe(f - fd * c, n) * kSin;
    }
    setHand(side, fd, f, n);
}

void Body::reach(int side, const Vec3& palm_, const Vec3& f, const Vec3& n, const Vec3& elbow) { settle(side, palm_, normalize(f), n, elbow); }

void Body::grip(int side, const Vec3& bar, const Vec3& axis, const Vec3& elbow) {
    // The fingers go square to the bar, on from the forearm. Where a wrist cannot
    // follow, the bar lies aslant in the fist.
    const Vec3 z = normalize(axis);
    Vec3 fd = normalizeSafe(bar - lerp(at(r.upperarm[side]), at(r.upperarm[side]) + elbow * 0.25f, 0.8f), Vec3(0, 0, 1)), f, n;
    for (int k = 0; k < 3; ++k) {
        f = normalizeSafe(fd - z * dot(fd, z), Vec3(0, 0, 1));
        n = cross(-f, z) * -sign(side);
        fd = bend(r.upperarm[side], r.lowerarm[side], bar - n * kBarIn - f * kBarDown, elbow, r.upperArmLen, r.forearmLen, -1.0f);
    }
    settle(side, bar, f, n, elbow);
}

Vec3 Body::within(int side, const Vec3& p, float far_) const {
    const Vec3 o = at(r.upperarm[side]), d = p - o;
    const float l = length(d);
    return l > far_ ? o + d * (far_ / l) : p;
}

void Body::hang(int side, float ahead, float out_, float bend_) {
    const float s = sign(side);
    const Quat c = Quat::rotY(quatYawOf(rot(r.chest)));
    const Vec3 up = rotate(c, Vec3(s * std::sin(out_), -std::cos(out_) * std::cos(ahead), std::cos(out_) * std::sin(ahead)));
    const float e = ahead + bend_, in = out_ * 0.15f;
    const Vec3 lo = rotate(c, Vec3(s * std::sin(in), -std::cos(in) * std::cos(e), std::cos(in) * std::sin(e)));
    const Vec3 z = rotate(c, Vec3(-s * 0.30f, 0, 1));
    Pose& p = out.pose;
    p.worldRot[(size_t)r.upperarm[side]] = boneLook(up, z);
    put(r.lowerarm[side], boneLook(lo, z));
    put(r.hand[side], boneLook(normalize(lo + rotate(c, Vec3(-s * 0.05f, 0, 0.10f))), rotate(c, Vec3(-s * 0.55f, 0, 1))));
    put(r.handEnd[side], rot(r.hand[side]));
}

void Body::lap(int side, float along, float in) {
    const float s = sign(side);
    const Vec3 hip_ = at(r.thigh[side]), knee = at(r.calf[side]), d = normalize(knee - hip_);
    const Vec3 up = normalizeSafe(Vec3(0, 1, 0) - d * d.y, Vec3(0, 1, 0));
    reach(side, lerp(hip_, knee, along) + up * 0.090f - Vec3(s * in, 0, 0), d - Vec3(s * (0.35f + 2.0f * in), 0, 0), -up, Vec3(s * 0.8f, -0.3f, -0.8f));
}

void Body::pocket(int side) {
    const float s = sign(side);
    const Quat q = rot(r.pelvis);
    reach(side, at(r.pelvis) + rotate(q, Vec3(s * 0.165f, -0.075f, 0.065f)), rotate(q, Vec3(-s * 0.30f, -1.0f, 0.30f)), rotate(q, Vec3(-s, 0, -0.35f)), Vec3(s * 0.8f, -0.2f, -1.0f));
}

void Body::hip(int side) {
    const float s = sign(side);
    const Quat q = rot(r.pelvis);
    reach(side, at(r.pelvis) + rotate(q, Vec3(s * 0.155f, 0.055f, 0.055f)), rotate(q, Vec3(-s * 0.75f, -0.45f, 0.45f)), rotate(q, Vec3(-s * 0.8f, 0, -0.6f)), Vec3(s * 1.0f, 0.0f, -0.55f));
}

Vec3 Body::palm(int side) const {
    return at(r.hand[side]) + rotate(handRot(side), Vec3(side ? -kBarIn : kBarIn, -kBarDown, 0));
}

// ---- things ---------------------------------------------------------------------
FolkItem& Body::item(FolkProp p, const Vec3& where, const Quat& q, int hands, const Vec3& left, const Vec3& right) {
    FolkItem& i = out.item[std::min(out.items, FolkPose::kItems - 1)];
    out.items = std::min(out.items + 1, FolkPose::kItems);
    i.prop = p;
    i.pos = where * out.scale;
    i.rot = q;
    i.hands = hands;
    i.grip[0] = i.pos + rotate(q, left);
    i.grip[1] = i.pos + rotate(q, right);
    return i;
}

void Body::inHand(FolkProp p, int side, float along, const Vec3& off) {
    const Quat h = handRot(side);
    const Vec3 thumb = rotate(h, Vec3(0, 0, 1)), f = rotate(h, Vec3(0, -1, 0)), n = rotate(h, Vec3(-sign(side), 0, 0));
    const Vec3 y = normalize(thumb * std::cos(along) + f * std::sin(along)), x = cross(y, n);
    const Quat q = quatFromBasis(x, y, n);
    const Vec3 g = palm(side);
    FolkItem& i = item(p, g + rotate(q, off) * inv, q, 1 << side);
    i.grip[side] = g * out.scale;
}

} // namespace folk
} // namespace pm
