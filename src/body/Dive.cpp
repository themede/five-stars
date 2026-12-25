// =============================================================================
//  Dive.cpp - the roll: angles by keys, height by contact, travel by the
//  centre of mass.
// =============================================================================
#include "Dive.h"
#include "Probe.h"
#include "../phys/Static.h"
#include <cmath>
#include <algorithm>

namespace pm {

namespace {
constexpr float kG = 9.81f;
constexpr float D = DEG2RAD;
constexpr float kOldWay = 0.30f;     // s the speed across the way takes to die

float nearAngle(float a, float ref) { return ref + wrapPi(a - ref); }
} // namespace

// ---------------------------------------------------------------------------
//  The world
// ---------------------------------------------------------------------------
float AcroWorld::height(float x, float z) const {
    return heightFn ? heightFn(heightUser, x, z) : groundY;
}

float AcroWorld::floorAt(float x, float z, float under) const {
    float y = height(x, z);
    if (solid) {
        SurfaceHit h;
        if (probeWorld(*solid, Vec3(x, under, z), Vec3(x, under - 6.0f, z), h)) {
            // The ray goes in steps of 2 cm and stops inside: back out again.
            const float at = h.point.y + std::min(h.depth / std::max(h.normal.y, 0.2f), 0.021f);
            // A level given beside a world of shapes is only for where there is
            // nothing: it must not hold up what goes downhill.
            y = heightFn ? std::max(y, at) : at;
        }
    }
    for (int i = 0; i < count; ++i) {
        const VaultBox& b = boxes[i];
        const float top = b.center.y + b.half.y;
        if (top <= y || top > under) continue;
        if (std::fabs(x - b.center.x) <= b.half.x && std::fabs(z - b.center.z) <= b.half.z) y = top;
    }
    return y;
}

Vec3 AcroWorld::normalAt(float x, float z, float under) const {
    const float e = 0.12f;
    return heightFieldNormal(floorAt(x - e, z, under), floorAt(x + e, z, under),
                             floorAt(x, z - e, under), floorAt(x, z + e, under), e);
}

float AcroWorld::wallAhead(const Vec3& p, const Vec3& dir, float y0, float y1, float far,
                           Vec3* normal, int* box) const {
    float best = far;
    for (int i = 0; i < count; ++i) {
        const VaultBox& b = boxes[i];
        if (b.center.y + b.half.y < y0 || b.center.y - b.half.y > y1) continue;
        // A ray against the box seen from above.
        float t0 = 0.0f, t1 = best;
        Vec3 n;
        bool hit = true;
        const float o[2] = { p.x - b.center.x, p.z - b.center.z };
        const float d[2] = { dir.x, dir.z };
        const float h[2] = { b.half.x, b.half.z };
        for (int k = 0; k < 2 && hit; ++k) {
            if (std::fabs(d[k]) < 1.0e-5f) { hit = std::fabs(o[k]) <= h[k]; continue; }
            float a = (-h[k] - o[k]) / d[k], c = (h[k] - o[k]) / d[k];
            const float sn = d[k] > 0.0f ? -1.0f : 1.0f;
            if (a > c) std::swap(a, c);
            if (a > t0) { t0 = a; n = k == 0 ? Vec3(sn, 0, 0) : Vec3(0, 0, sn); }
            t1 = std::min(t1, c);
            hit = t0 <= t1;
        }
        if (!hit || lengthSq(n) < 0.5f || t0 >= best) continue;
        best = t0;
        if (normal) *normal = n;
        if (box) *box = i;
    }
    if (solid) {
        for (int k = 0; k < 3; ++k) {
            const float y = lerpf(y0 + 0.02f, y1, 0.5f * (float)k);
            SurfaceHit h;
            const Vec3 a(p.x, y, p.z);
            if (!probeWorld(*solid, a, a + dir * best, h) || h.normal.y > 0.6f) continue;
            const float t = dot(h.point - a, dir);
            if (t >= best) continue;
            best = t;
            if (normal) *normal = normalizeSafe(Vec3(h.normal.x, 0, h.normal.z), -dir);
            if (box) *box = -1;
        }
    }
    return best;
}

// ---------------------------------------------------------------------------
//  The outside of the body. Sizes are the character mesh's own (cloth and
//  all) on the 1.79 m rig; tests/body_acro.cpp measures them against it.
// ---------------------------------------------------------------------------
void BodyBalls::build(const HumanRig& r) {
    m_balls.clear();
    // Each part by its own size: in a child the head is most of a grown one.
    auto sizeOf = [&](Part p) {
        switch (p) {
        case Part::Head: return r.headScale;
        case Part::UpperArmL: case Part::UpperArmR: case Part::ForearmL: case Part::ForearmR: return r.armScale;
        case Part::HandL: case Part::HandR: return r.handScale;
        case Part::ThighL: case Part::ThighR: case Part::ShinL: case Part::ShinR: return r.legScale;
        case Part::FootL: case Part::FootR: return r.footScale;
        default: return r.trunkScale;
        }
    };
    auto add = [&](int bone, const Vec3& at, float rad, Part part, bool trunk) {
        const float k = sizeOf(part);
        BodyBall b;
        b.bone = bone; b.at = at * k; b.r = rad * k; b.part = part; b.trunk = trunk;
        m_balls.push_back(b);
    };
    for (int i = 0; i < 2; ++i) {
        const float s = i == 0 ? -1.0f : 1.0f;
        add(r.pelvis, Vec3(s * 0.096f, -0.044f, -0.010f), 0.127f, Part::Pelvis, true);
        add(r.pelvis, Vec3(s * 0.060f, 0.020f, 0.0f), 0.112f, Part::Pelvis, true);
        add(r.spine1, Vec3(s * 0.040f, 0.0f, 0.0f), 0.124f, Part::Belly, true);
        add(r.spine2, Vec3(s * 0.062f, 0.010f, 0.0f), 0.122f, Part::Belly, true);
        add(r.chest,  Vec3(s * 0.076f, -0.030f, 0.0f), 0.109f, Part::Chest, true);
        add(r.chest,  Vec3(s * 0.115f, 0.060f, 0.0f), 0.111f, Part::Chest, true);
        add(r.upperarm[i], Vec3(0, 0.0f, 0), 0.084f, sided(Part::UpperArmL, i), true);
        add(r.upperarm[i], Vec3(0, -0.14f, 0), 0.074f, sided(Part::UpperArmL, i), false);
        add(r.lowerarm[i], Vec3(0, 0.0f, 0), 0.062f, sided(Part::ForearmL, i), false);
        add(r.lowerarm[i], Vec3(0, -0.13f, 0), 0.060f, sided(Part::ForearmL, i), false);
        add(r.hand[i], Vec3(0, -0.01f, 0.0f), 0.030f, sided(Part::HandL, i), false);
        add(r.hand[i], Vec3(0, -0.08f, 0.0f), 0.022f, sided(Part::HandL, i), false);
        add(r.hand[i], Vec3(0, -0.12f, 0.0f), 0.018f, sided(Part::HandL, i), false);
        add(r.thigh[i], Vec3(0, -0.03f, -0.018f), 0.116f, sided(Part::ThighL, i), true);
        add(r.thigh[i], Vec3(0, -0.17f, 0), 0.108f, sided(Part::ThighL, i), false);
        add(r.thigh[i], Vec3(0, -0.32f, 0), 0.095f, sided(Part::ThighL, i), false);
        add(r.calf[i], Vec3(0, 0.0f, 0), 0.084f, sided(Part::ShinL, i), false);
        add(r.calf[i], Vec3(0, -0.12f, 0), 0.096f, sided(Part::ShinL, i), false);
        add(r.calf[i], Vec3(0, -0.30f, 0), 0.077f, sided(Part::ShinL, i), false);
        add(r.foot[i], Vec3(0, -0.045f, -0.055f), 0.044f, sided(Part::FootL, i), false);
        add(r.toe[i],  Vec3(0, 0.012f, -0.005f), 0.037f, sided(Part::FootL, i), false);
        add(r.toe[i],  Vec3(0, 0.008f, 0.062f), 0.029f, sided(Part::FootL, i), false);
    }
    // The front, for lying on it.
    add(r.chest,  Vec3(0, -0.020f, 0.034f), 0.126f, Part::Chest, true);
    add(r.spine1, Vec3(0, 0.020f, 0.036f), 0.126f, Part::Belly, true);
    // Down the middle of the back, where the pairs leave a groove.
    add(r.chest,  Vec3(0, 0.030f, -0.020f), 0.122f, Part::Chest, true);
    add(r.chest,  Vec3(0, -0.050f, -0.012f), 0.118f, Part::Chest, true);
    add(r.spine1, Vec3(0, 0.030f, -0.012f), 0.118f, Part::Belly, true);
    add(r.neck, Vec3(0, 0.0f, 0.0f), 0.085f, Part::Chest, false);
    add(r.head, Vec3(0, 0.030f, 0.010f), 0.090f, Part::Head, false);
    add(r.head, Vec3(0, 0.095f, 0.010f), 0.101f, Part::Head, false);
}

static float ballGap(const Vec3& c, float r, const AcroWorld& w, float under) {
    float g = (c.y - w.height(c.x, c.z));
    if (w.heightFn) g *= w.normalAt(c.x, c.z, -1.0e6f).y;
    g -= r;
    for (int i = 0; i < w.count; ++i) {
        const VaultBox& b = w.boxes[i];
        const float top = b.center.y + b.half.y;
        if (top > under) continue;
        // Over a box edge a ball rides up the corner, it does not jump.
        const float dx = std::max(std::fabs(c.x - b.center.x) - b.half.x, 0.0f);
        const float dz = std::max(std::fabs(c.z - b.center.z) - b.half.z, 0.0f);
        const float d2 = dx * dx + dz * dz;
        if (d2 >= r * r) continue;
        g = std::min(g, c.y - top - std::sqrt(r * r - d2));
    }
    if (w.solid) {
        SurfaceHit h;
        if (probeWorld(*w.solid, Vec3(c.x, std::max(under, c.y), c.z), Vec3(c.x, c.y - 3.0f, c.z), h))
            g = std::min(g, (c.y - h.point.y) * std::max(h.normal.y, 0.3f) - r);
    }
    return g;
}

float BodyBalls::gap(const Pose& p, const AcroWorld& w, bool trunkOnly, int* which) const {
    float best = 1.0e9f;
    const float under = p.worldPos[0].y + 0.35f;      // root = pelvis in a path pose
    for (size_t i = 0; i < m_balls.size(); ++i) {
        const BodyBall& b = m_balls[i];
        if (trunkOnly && !b.trunk) continue;
        const float g = ballGap(centre(p, b), b.r, w, under);
        if (g < best) { best = g; if (which) *which = (int)i; }
    }
    return best;
}

float BodyBalls::partGap(const Pose& p, const AcroWorld& w, Part part) const {
    float best = 1.0e9f;
    const float under = p.worldPos[0].y + 0.35f;
    for (const BodyBall& b : m_balls)
        if (b.part == part) best = std::min(best, ballGap(centre(p, b), b.r, w, under));
    return best;
}

// ---------------------------------------------------------------------------
//  Tools
// ---------------------------------------------------------------------------
namespace acro {

Vec3 yawFwd(float yaw)   { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
Vec3 yawRight(float yaw) { return Vec3(std::cos(yaw), 0.0f, -std::sin(yaw)); }

Vec3 comOf(const HumanRig& rig, const Pose& p) {
    Vec3 c;
    for (int i = 0; i < kPartCount; ++i) c += partCentre(rig, p, (Part)i) * partMassShare((Part)i);
    return c;
}

void refresh(const HumanRig& rig, Pose& p) { p.computeWorld(rig.skel); }

void shift(Pose& p, const HumanRig& rig, const Vec3& d) {
    p.localPos[(size_t)rig.root] += d;
    for (Vec3& v : p.worldPos) v += d;
}

void blend(const HumanRig& rig, const Pose& a, const Pose& b, float w, Pose& out) {
    const size_t n = (size_t)rig.skel.count();
    const size_t pe = (size_t)rig.pelvis, ro = (size_t)rig.root;
    const Vec3 pos = lerp(a.worldPos[pe], b.worldPos[pe], w);
    const Quat rot = slerp(a.worldRot[pe], b.worldRot[pe], w);
    if (out.localRot.size() != n) out.init(rig.skel);
    for (size_t i = 0; i < n; ++i) {
        if (i == pe || i == ro) continue;
        out.localPos[i] = lerp(a.localPos[i], b.localPos[i], w);
        out.localRot[i] = slerp(a.localRot[i], b.localRot[i], w);
    }
    out.localPos[ro] = pos;
    out.localRot[ro] = rot;
    out.localPos[pe] = Vec3();
    out.localRot[pe] = Quat::identity();
    out.computeWorld(rig.skel);
}

void leg(const HumanRig& rig, Pose& p, int i, const Vec3& ankle, const Vec3& pole, float w) {
    solveTwoBoneIK(p, rig.skel, rig.thigh[i], rig.calf[i], ankle, pole, rig.thighLen, rig.calfLen, w);
}

void arm(const HumanRig& rig, Pose& p, int i, const Vec3& wrist, const Vec3& pole, float w) {
    // The engine's two-bone solve turns the front of both bones towards the
    // joint, which is right for a knee. An elbow points the other way from the
    // front of the arm, and with it the thumb: so an arm is solved here.
    const size_t ua = (size_t)rig.upperarm[i], fa = (size_t)rig.lowerarm[i];
    const float L1 = rig.skel.boneLength(rig.lowerarm[i]), L2 = rig.skel.boneLength(rig.hand[i]);
    const Vec3 a = p.worldPos[ua];
    const Vec3 u = normalizeSafe(wrist - a, Vec3(0, -1, 0));
    // An elbow folds to about 145 degrees and never quite locks.
    const float least = std::sqrt(L1 * L1 + L2 * L2 - 2.0f * L1 * L2 * std::cos(35.0f * D));
    const float d = clampf(length(wrist - a), least, (L1 + L2) * 0.995f);
    Vec3 v = pole - u * dot(pole, u);
    v = normalizeSafe(v, normalizeSafe(Vec3(0, -1, 0) + u * u.y, Vec3(0, 0, -1)));
    const float cosA = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    const Vec3 mid = a + u * (L1 * cosA) + v * (L1 * std::sqrt(std::max(0.0f, 1.0f - cosA * cosA)));
    const Quat wa = boneLook(normalize(mid - a), -v), wb = boneLook(normalize(a + u * d - mid), -v);
    const Quat pa = p.worldRot[(size_t)rig.skel.bones[ua].parent];
    p.localRot[ua] = slerp(p.localRot[ua], conjugate(pa) * wa, w);
    p.worldRot[ua] = pa * p.localRot[ua];
    p.localRot[fa] = slerp(p.localRot[fa], conjugate(p.worldRot[ua]) * wb, w);
    p.worldRot[fa] = p.worldRot[ua] * p.localRot[fa];
}

static void boneTo(Pose& p, int bone, int parent, const Quat& world, float w) {
    const Quat local = conjugate(p.worldRot[(size_t)parent]) * world;
    p.localRot[(size_t)bone] = slerp(p.localRot[(size_t)bone], local, w);
    p.worldRot[(size_t)bone] = p.worldRot[(size_t)parent] * p.localRot[(size_t)bone];
}
void footRot(const HumanRig& rig, Pose& p, int i, const Quat& world, float w) {
    boneTo(p, rig.foot[i], rig.calf[i], world, w);
}
void handRot(const HumanRig& rig, Pose& p, int i, const Quat& world, float w) {
    boneTo(p, rig.hand[i], rig.lowerarm[i], world, w);
}

// A wrist bends some 25 degrees towards the thumb or away from it, 70 into the
// palm and 88 back when it is leant on; the forearm turns it over by 85.
Quat wristWithin(int i, const Quat& local) {
    Quat t(0.0f, local.y, 0.0f, local.w);
    const float n = std::sqrt(t.y * t.y + t.w * t.w);
    if (n < 1.0e-4f) return local;
    float turn = 2.0f * std::atan2(t.y, t.w);
    turn = wrapPi(turn);
    const Quat swing = Quat::rotY(-turn) * local;
    Vec3 v(swing.x, swing.y, swing.z);
    const float sn = length(v), an = 2.0f * std::atan2(sn, std::fabs(swing.w));
    v = sn > 1.0e-6f ? v * ((swing.w < 0.0f ? -an : an) / sn) : Vec3();
    const float mid = (i == 0 ? 9.0f : -9.0f) * D, x = v.x / (24.0f * D), z = (v.z - mid) / (78.0f * D);
    const float rho = std::sqrt(x * x + z * z);
    if (rho > 1.0f) { v.x /= rho; v.z = mid + (v.z - mid) / rho; }
    const float a = length(v);
    return Quat::rotY(clampf(turn, -84.0f * D, 84.0f * D)) * (a > 1.0e-5f ? Quat::axisAngle(v * (1.0f / a), a) : Quat::identity());
}

// An ankle: 35 degrees up, 45 down, 20 to either side, the shin's own 25 round.
Quat ankleWithin(const Quat& local) {
    const float n = std::sqrt(local.y * local.y + local.w * local.w);
    if (n < 1.0e-4f) return local;
    const float turn = wrapPi(2.0f * std::atan2(local.y, local.w));
    const Quat swing = local * Quat::rotY(-turn);
    Vec3 v(swing.x, swing.y, swing.z);
    const float sn = length(v), an = 2.0f * std::atan2(sn, std::fabs(swing.w));
    v = sn > 1.0e-6f ? v * ((swing.w < 0.0f ? -an : an) / sn) : Vec3();
    const float mid = 5.0f * D, x = (v.x - mid) / (40.0f * D), z = v.z / (20.0f * D);
    const float rho = std::sqrt(x * x + z * z);
    if (rho > 1.0f) { v.x = mid + (v.x - mid) / rho; v.z /= rho; }
    const float a = length(v);
    return (a > 1.0e-5f ? Quat::axisAngle(v * (1.0f / a), a) : Quat::identity()) * Quat::rotY(clampf(turn, -25.0f * D, 25.0f * D));
}

static LimbSet take(const Pose& p, int a, int b, int c) {
    return { p.localRot[(size_t)a], p.localRot[(size_t)b], p.localRot[(size_t)c] };
}
static void put(Pose& p, int a, int b, int c, const LimbSet& s) {
    p.localRot[(size_t)a] = s.up;
    p.localRot[(size_t)b] = s.fore;
    p.localRot[(size_t)c] = s.end;
}
LimbSet armSet(const HumanRig& r, const Pose& p, int i) { return take(p, r.upperarm[i], r.lowerarm[i], r.hand[i]); }
LimbSet legSet(const HumanRig& r, const Pose& p, int i) { return take(p, r.thigh[i], r.calf[i], r.foot[i]); }
void setArm(const HumanRig& r, Pose& p, int i, const LimbSet& s) { put(p, r.upperarm[i], r.lowerarm[i], r.hand[i], s); }
void setLeg(const HumanRig& r, Pose& p, int i, const LimbSet& s) { put(p, r.thigh[i], r.calf[i], r.foot[i], s); }
LimbSet mix(const LimbSet& a, const LimbSet& b, float w) {
    if (w <= 0.0f) return a;
    if (w >= 1.0f) return b;
    return { slerp(a.up, b.up, w), slerp(a.fore, b.fore, w), slerp(a.end, b.end, w) };
}

float hermite(float a, float va, float b, float vb, float T, float t) {
    if (T < 1.0e-5f) return b;
    const float u = saturate(t / T), u2 = u * u, u3 = u2 * u;
    return (2 * u3 - 3 * u2 + 1) * a + (u3 - 2 * u2 + u) * T * va +
           (-2 * u3 + 3 * u2) * b + (u3 - u2) * T * vb;
}
float hermiteVel(float a, float va, float b, float vb, float T, float t) {
    if (T < 1.0e-5f) return vb;
    const float u = saturate(t / T), u2 = u * u;
    return ((6 * u2 - 6 * u) * a + (-6 * u2 + 6 * u) * b) / T +
           (3 * u2 - 4 * u + 1) * va + (3 * u2 - 2 * u) * vb;
}

float track(const float* T, const float* v, int n, float t) {
    if (t <= T[0]) return v[0];
    if (t >= T[n - 1]) return v[n - 1];
    int i = 0;
    while (i < n - 2 && t >= T[i + 1]) ++i;
    auto slope = [&](int a) { return (v[a + 1] - v[a]) / std::max(T[a + 1] - T[a], 1.0e-4f); };
    auto tangent = [&](int a) {
        if (a == 0 || a == n - 1) return 0.0f;
        const float s0 = slope(a - 1), s1 = slope(a);
        if (s0 * s1 <= 0.0f) return 0.0f;
        const float h0 = T[a] - T[a - 1], h1 = T[a + 1] - T[a];
        const float w0 = 2.0f * h1 + h0, w1 = h1 + 2.0f * h0;
        return (w0 + w1) / (w0 / s0 + w1 / s1);
    };
    return hermite(v[i], tangent(i), v[i + 1], tangent(i + 1), T[i + 1] - T[i], t - T[i]);
}

// A target too close for the joint to fold to is moved away level with the
// ground, never down into it.
static Vec3 notCloser(const Vec3& from, const Vec3& to, float least, const Vec3& dir) {
    const Vec3 q = to - from;
    if (lengthSq(q) >= least * least) return to;
    const float b = dot(q, dir);
    return to + dir * (std::sqrt(b * b + least * least - lengthSq(q)) - b);
}

// The same for a limit that may be passed for a moment: a foot that steps from
// behind the hips to the front of them passes under them, and must not jump.
static Vec3 notCloserSoft(const Vec3& from, const Vec3& to, float least, const Vec3& dir) {
    const Vec3 q = to - from;
    const float c = least * least - lengthSq(q);
    if (c <= 0.0f) return to;
    const float b = dot(q, dir), far = std::sqrt(b * b + c);
    return to + dir * (((b < 0.0f ? -far : far) - b) * std::fabs(b) / std::sqrt(b * b + 0.0225f));
}

// The end of a limb moved a little, the elbow or knee left in the plane it is
// in. By turning the bones from where they are, so their roll stays theirs.
static void nudge(const HumanRig& rig, Pose& p, int upper, int fore, int end, Vec3 to, const Vec3& front, float fold, float hinge) {
    const size_t U = (size_t)upper, F = (size_t)fore, E = (size_t)end;
    const Vec3 a = p.worldPos[U], b = p.worldPos[F], c = p.worldPos[E];
    const float L1 = rig.skel.boneLength(fore), L2 = rig.skel.boneLength(end);
    const float least = std::sqrt(L1 * L1 + L2 * L2 - 2.0f * L1 * L2 * std::cos(fold));
    to = notCloser(a, to, least, normalizeSafe(Vec3(b.x - a.x, 0, b.z - a.z), Vec3(0, 0, 1)));
    const Vec3 u = normalizeSafe(to - a, Vec3(0, -1, 0));
    const float d = clampf(length(to - a), least, (L1 + L2) * 0.999f);
    Vec3 v = (b - a) + front * (0.05f * L1);
    v = normalizeSafe(v - u * dot(v, u), front);
    const float ca = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    const Vec3 mid = a + u * (L1 * ca) + v * (L1 * std::sqrt(std::max(0.0f, 1.0f - ca * ca)));
    const Quat eq = p.worldRot[E];
    const Vec3 far = a + u * d - mid;
    Quat uq = fromTo(b - a, mid - a) * p.worldRot[U];
    Quat fq = fromTo(c - b, far) * p.worldRot[F];
    // An elbow and a knee are hinges: the upper bone is turned about its own
    // length until the lower one swings straight ahead of it (or behind). An
    // all but straight limb has no such plane, and keeps the roll it had.
    const Vec3 in = rotate(conjugate(uq), far) * (1.0f / std::max(length(far), 1.0e-4f));
    const float bend = std::sqrt(in.x * in.x + in.z * in.z), w = smoothstep01((bend - 0.08f) / 0.35f);
    if (w > 0.0f) {
        const float sign = hinge;               // +1 an elbow, -1 a knee
        const float by = std::atan2(in.x * sign, in.z * sign) * w;
        uq = uq * Quat::rotY(by);
        const Quat flat = uq * Quat::rotX(-sign * std::atan2(bend, -in.y));
        fq = slerp(fq, flat, w);
        // What is left of the plane is taken by the far end, not by its place.
        fq = fromTo(rotate(fq, Vec3(0, -1, 0)), far) * fq;
    }
    p.localRot[U] = conjugate(p.worldRot[(size_t)rig.skel.bones[U].parent]) * uq;
    p.localRot[F] = conjugate(uq) * fq;
    p.localRot[E] = conjugate(fq) * eq;
    p.computeWorld(rig.skel);
}

void nudgeArm(const HumanRig& r, Pose& p, int i, const Vec3& wrist) {
    nudge(r, p, r.upperarm[i], r.lowerarm[i], r.hand[i], wrist,
          rotate(p.worldRot[(size_t)r.upperarm[i]], Vec3(0, 0, -1)), 35.0f * D, 1.0f);
    p.localRot[(size_t)r.hand[i]] = wristWithin(i, p.localRot[(size_t)r.hand[i]]);
    p.computeWorld(r.skel);
}
void nudgeLeg(const HumanRig& r, Pose& p, int i, const Vec3& ankle) {
    nudge(r, p, r.thigh[i], r.calf[i], r.foot[i], ankle,
          rotate(p.worldRot[(size_t)r.thigh[i]], Vec3(0, 0, 1)), 22.0f * D, -1.0f);
}

Quat palmOn(int side, const Vec3& fingers, const Vec3& n) {
    // Bind pose: fingers along -Y, thumb +Z, the palm looks at the other hand.
    // Palm into the surface: the hand's outward X is the normal (right) or
    // against it (left).
    const Vec3 f = normalizeSafe(fingers - n * dot(fingers, n), Vec3(0, 0, 1));
    const Vec3 bx = side == 1 ? n : -n;
    const Vec3 by = -f;
    return quatFromBasis(bx, by, cross(bx, by));
}

} // namespace acro

using namespace acro;

// ---------------------------------------------------------------------------
void PoseHandover::begin(const HumanRig& rig, const Pose& last, const Vec3& vel, float seconds) {
    m_rig = &rig;
    m_from = last;
    m_vel = vel;
    m_t = 0.0f;
    m_len = seconds;
}

void PoseHandover::apply(float dt, Pose& pose) {
    if (!active() || !m_rig) return;
    m_t += dt;
    shift(m_from, *m_rig, m_vel * dt);
    const float w = smootherstep01(m_t / m_len);
    if (w >= 1.0f) return;
    blend(*m_rig, m_from, pose, w, m_mix);
    // Hand the result back in the owner's own layout: root where it put it.
    const size_t pe = (size_t)m_rig->pelvis, ro = (size_t)m_rig->root;
    const Vec3 rp = pose.localPos[ro];
    const Quat rq = pose.localRot[ro];
    const Vec3 pp = m_mix.worldPos[pe];
    const Quat pq = m_mix.worldRot[pe];
    pose = m_mix;
    pose.localPos[ro] = rp;
    pose.localRot[ro] = rq;
    pose.localRot[pe] = conjugate(rq) * pq;
    pose.localPos[pe] = rotate(conjugate(rq), pp - rp);
    pose.computeWorld(m_rig->skel);
}

// ---------------------------------------------------------------------------
const char* rollEndName(RollEnd e) {
    switch (e) {
    case RollEnd::Running:  return "running";
    case RollEnd::Crouched: return "crouched";
    case RollEnd::Prone:    return "prone";
    case RollEnd::HitWall:  return "hit wall";
    case RollEnd::OffLedge: return "off ledge";
    default:                return "none";
    }
}

const char* rollPhaseName(RollPhase p) {
    switch (p) {
    case RollPhase::Push:   return "push";
    case RollPhase::Flight: return "flight";
    case RollPhase::Hands:  return "hands";
    case RollPhase::Roll:   return "roll";
    case RollPhase::Rise:   return "rise";
    case RollPhase::Slide:  return "slide";
    default:                return "none";
    }
}

void RollPath::init(const HumanRig* rig, const Physique& phys) {
    m_rig = rig;
    m_phys = phys;
    m_k = rig->scale;
    m_shape.build(*rig);
    m_from.init(rig->skel);
    m_work.init(rig->skel);
    reset();
}

void RollPath::reset() {
    m_phase = RollPhase::None;
    m_end = RollEnd::None;
    m_finished = false;
    m_t = 0.0f;
}

float RollPath::key(const float* v, float t) const { return track(m_T, v, kEvents, t); }

float RollPath::speedAt(float t) const {
    if (t >= m_T[kEvents - 1]) return m_V[kEvents - 1];
    int i = 0;
    while (i < kEvents - 2 && t >= m_T[i + 1]) ++i;
    return lerpf(m_V[i], m_V[i + 1], invlerp(m_T[i], m_T[i + 1], t));
}

float RollPath::distAt(float t) const {
    float s = 0.0f;
    for (int i = 0; i < kEvents - 1; ++i) {
        const float a = m_T[i], b = m_T[i + 1];
        if (t <= a || b <= a) break;
        const float e = std::min(t, b);
        const float ve = lerpf(m_V[i], m_V[i + 1], (e - a) / (b - a));
        s += 0.5f * (m_V[i] + ve) * (e - a);
    }
    if (t > m_T[kEvents - 1]) s += m_V[kEvents - 1] * (t - m_T[kEvents - 1]);
    return s;
}

// Where the centre of mass is over the ground, seen from above.
Vec3 RollPath::wayAt(float t) const {
    const Vec3 rest0 = Vec3(m_in.comVel.x, 0.0f, m_in.comVel.z) - m_dir * m_V[0];
    const float tt = std::min(t, kOldWay);
    return m_com0 + m_dir * distAt(t) + rest0 * (tt - tt * tt / (2.0f * kOldWay));
}

// How much higher or lower the ground is that far along the way. It follows
// slopes and kerbs; where the ground ends in a drop, or in a wall, it stops
// following: that is not something a roll was thrown for.
float RollPath::groundAlong(float dist, const AcroWorld& w) const {
    const Vec3 from(m_com0.x, 0, m_com0.z);
    float y = m_floor;
    const int n = std::max(1, (int)std::ceil(dist / 0.12f));
    for (int i = 1; i <= n; ++i) {
        const Vec3 q = from + m_dir * (dist * (float)i / (float)n);
        const float h = w.floorAt(q.x, q.z, y + 0.40f);
        if (h < y - 0.32f) break;
        y = h;
    }
    return y - m_floor;
}

void RollPath::shapeAt(float t, Shape& s) const {
    s.mean = Quat::rotY(m_in.heading) * Quat::rotX(key(m_theta, t)) *
             Quat::rotZ(m_pathSide * key(m_bank, t)) * Quat::rotY(key(m_rel, t));
    s.flex = key(m_flex, t);
    s.headTuck = key(m_tuck, t);
    const float bs = m_side == 1 ? 1.0f : -1.0f;
    const float away = saturate(key(m_bank, t) / (30.0f * D));
    s.headTilt = bs * away * 22.0f * D;
    s.headTurn = -bs * away * 18.0f * D;
    for (int i = 0; i < 2; ++i) {
        s.hip[i] = key(m_hip[i], t);
        s.knee[i] = key(m_knee[i], t);
        s.splay[i] = (i == 0 ? -1.0f : 1.0f) * lerpf(4.0f, 12.0f, saturate(s.hip[i] / (90.0f * D))) * D;
    }
}

void RollPath::trunkPose(const Shape& s, Pose& p) const {
    const HumanRig& r = *m_rig;
    p.resetToBind(r.skel);
    auto rot = [&](int b, const Quat& q) { p.localRot[(size_t)b] = q; };
    p.localPos[(size_t)r.root] = Vec3();
    rot(r.root, s.mean * Quat::rotX(-0.5f * s.flex));
    p.localPos[(size_t)r.pelvis] = Vec3();
    // Thirty degrees from the pelvis to the ribs and forty in them is all a
    // back has: shared out so that both ends run out together.
    rot(r.spine1, Quat::rotX(0.43f * s.flex));
    rot(r.spine2, Quat::rotX(0.29f * s.flex));
    rot(r.chest,  Quat::rotX(0.28f * s.flex));
    rot(r.neck, Quat::rotX(0.45f * s.headTuck) * Quat::rotZ(0.5f * s.headTilt) * Quat::rotY(0.4f * s.headTurn));
    rot(r.head, Quat::rotX(0.55f * s.headTuck) * Quat::rotZ(0.5f * s.headTilt) * Quat::rotY(0.6f * s.headTurn));
    for (int i = 0; i < 2; ++i) {
        rot(r.thigh[i], Quat::rotZ(s.splay[i]) * Quat::rotX(-s.hip[i]));
        rot(r.calf[i], Quat::rotX(s.knee[i]));
        rot(r.foot[i], Quat::rotX(0.35f * saturate(s.knee[i])));
    }
    p.computeWorld(r.skel);
}

void RollPath::place(Pose& p, const Vec3& com) const {
    shift(p, *m_rig, com - comOf(*m_rig, p));
}

// The gap under what the body lies on. Going backwards over a shoulder the
// hands take the weight off the neck: the head is held clear, and the body is
// as high as that needs.
float RollPath::carried(const Pose& p, const AcroWorld& w, bool limbs) const {
    float g = m_shape.gap(p, w, true);
    // On a slope it can be the head that would meet the ground first.
    if (!m_backward) g = std::min(g, m_shape.partGap(p, w, Part::Head));
    if (m_backward) {
        g = std::min(g, m_shape.partGap(p, w, Part::Head) - 0.022f * m_k);
        // ... and coming over, the knees and then the feet are under the body.
        for (int i = 0; i < 2 && limbs; ++i) {
            const Vec3 q = p.worldPos[(size_t)m_rig->calf[i]], f = p.worldPos[(size_t)m_rig->foot[i]];
            const float under = p.worldPos[0].y + 0.35f;
            g = std::min(g, q.y - w.floorAt(q.x, q.z, under) - 0.088f * m_k);
            g = std::min(g, f.y - w.floorAt(f.x, f.z, under) - m_rig->ankleHeight);
        }
    }
    return g;
}

// The slope under the body, as a plane through the ground below its middle.
static float planeHeight(void* user, float x, float z) {
    const Vec3* p = (const Vec3*)user;           // [0] the point, [1] the rise per metre
    return p[0].y + p[1].x * (x - p[0].x) + p[1].z * (z - p[0].z);
}
AcroWorld RollPath::plane(const Vec3& at, float y) {
    m_plane[0] = Vec3(at.x, y, at.z);
    AcroWorld w;
    w.heightFn = planeHeight;
    w.heightUser = m_plane;
    return w;
}

// How the ground lies there. A step is not a slope: where the two halves of
// the way do not agree the answer is level, and the kerb is met as a kerb.
Vec3 RollPath::slopeAt(const Vec3& at, const AcroWorld& w) const {
    if (!w.heightFn && !w.solid) return Vec3();
    const float e = 0.30f, under = m_floor + 0.45f;
    const float h = w.floorAt(at.x, at.z, under);
    auto one = [&](float dx, float dz) {
        const float a = w.floorAt(at.x + dx, at.z + dz, under) - h, b = h - w.floorAt(at.x - dx, at.z - dz, under);
        return std::fabs(a - b) < 0.05f ? clampf((a + b) / (2.0f * e), -0.7f, 0.7f) : 0.0f;
    };
    return Vec3(one(e, 0), 0, one(0, e));
}

float RollPath::restingCom(float t, float*) {
    Shape s;
    shapeAt(t, s);
    trunkPose(s, m_work);
    const Vec3 c = comOf(*m_rig, m_work);
    return c.y - carried(m_work, plane(c, 0.0f), true);
}

float RollPath::standCom() const {
    // A body running out of a roll is still a little low.
    return m_phys.comHeight() * (m_in.low ? 0.68f : 0.955f);
}

// ---------------------------------------------------------------------------
bool RollPath::begin(const RollStart& in, const AcroWorld& w) {
    if (!m_rig || !in.from) return false;
    m_in = in;
    m_from = *in.from;
    m_in.from = &m_from;
    const HumanRig& rig = *m_rig;
    const float k = m_k, rk = std::sqrt(k);
    m_dir = yawFwd(in.heading);
    m_right = yawRight(in.heading);
    m_t = 0.0f;
    m_end = RollEnd::None;
    m_finished = false;
    m_planted = m_palmsSet = false;
    m_held[0] = m_held[1] = false;
    m_wallN = m_off = Vec3();
    m_haveLast = false;
    m_haveLegs = false;
    m_landed = in.entry != RollEntry::Hands;

    m_com0 = comOf(rig, m_from);
    m_floor = w.floorAt(m_com0.x, m_com0.z, m_com0.y);
    m_floorVel = 0.0f;
    m_landing = m_floor;
    m_y0 = m_com0.y - m_floor;
    m_vy0 = in.comVel.y;

    // --- which way round ---
    m_rel0 = wrapPi(in.yaw - in.heading);
    m_backward = in.entry == RollEntry::Back;
    const float cross = 42.0f * D;         // how far the body turns across its way
    if (!m_backward) {
        float side = in.shoulder == 0 ? -1.0f : 1.0f;
        if (in.shoulder < 0) {
            // Across a slope it is the uphill shoulder: the head is then on
            // the side where there is room for it.
            const Vec3 q = m_com0 + m_dir * (2.6f * k);
            const float l = w.floorAt(q.x - m_right.x * 0.4f, q.z - m_right.z * 0.4f, m_com0.y);
            const float r = w.floorAt(q.x + m_right.x * 0.4f, q.z + m_right.z * 0.4f, m_com0.y);
            if (l > r + 0.05f) side = -1.0f;
        }
        if (in.shoulder < 0 && std::fabs(m_rel0) > 0.2f) side = m_rel0 < 0.0f ? 1.0f : -1.0f;
        m_pathSide = side;
        m_side = side > 0.0f ? 1 : 0;
        m_relRoll = -side * cross;
    } else {
        // Facing back along the way: the shoulder right of the way is the left.
        const float off = wrapPi(m_rel0 - PI);
        float side = in.shoulder == 0 ? 1.0f : -1.0f;
        if (in.shoulder < 0) side = off >= 0.0f ? 1.0f : -1.0f;
        m_pathSide = side;
        m_side = side > 0.0f ? 0 : 1;
        m_rel0 = PI + off;
        m_relRoll = PI + side * 30.0f * D;
    }
    const float want = in.useEndYaw ? wrapPi(in.endYaw - in.heading) : (m_backward ? PI : 0.0f);
    m_relEnd = nearAngle(want, m_relRoll);

    // --- the shape at each event, degrees ---
    const int lead = m_side, trail = 1 - m_side;
    auto set = [&](float* dst, std::initializer_list<float> v) {
        int i = 0;
        for (float x : v) dst[i++] = x * D;
    };
    const float startLean = in.entry == RollEntry::Hands ? 8.0f : 4.0f;
    if (in.prone) {
        //                    start      off    palms  chest  belly  thighs slide  end
        set(m_theta,       { startLean, 38,    84,    90,    91,    91,    91,    91 });
        set(m_flex,        { 6,         2,     -6,    -12,   -10,   -8,    -8,    -8 });
        set(m_tuck,        { 0,         -14,   -30,   -44,   -42,   -36,   -30,   -28 });
        set(m_bank,        { 0,         0,     0,     0,     0,     0,     0,     0 });
        set(m_hip[lead],   { 10,        -8,    -4,    -4,    6,     10,    14,    18 });
        set(m_knee[lead],  { 15,        12,    22,    30,    24,    14,    12,    22 });
        set(m_hip[trail],  { 10,        24,    2,     -4,    2,     6,     8,     8 });
        set(m_knee[trail], { 15,        48,    30,    36,    26,    12,    8,     6 });
        m_relRoll = 0.0f;
    } else if (m_backward) {
        //                    start      tip    seat   back   shoulder hands  feet   up
        set(m_theta,       { 0,         24,    52,    118,   196,   258,   318,   352 });
        set(m_flex,        { 6,         42,    62,    68,    68,    66,    54,    10 });
        set(m_tuck,        { 0,         22,    38,    41,    41,    40,    22,    -4 });
        set(m_bank,        { 0,         2,     10,    28,    40,    26,    6,     0 });
        set(m_hip[0],      { 10,        78,    104,   116,   118,   118,   116,   14 });
        set(m_knee[0],     { 15,        104,   118,   112,   108,   136,   132,   20 });
        set(m_hip[1],      { 10,        78,    100,   112,   120,   120,   116,   14 });
        set(m_knee[1],     { 15,        104,   114,   104,   100,   132,   132,   20 });
    } else {
        //                    start      off    palms  should back   hip    feet   up
        set(m_theta,       { startLean, 40,    106,   141,   218,   306,   340,   377 });
        set(m_flex,        { 6,         6,     26,    62,    68,    68,    58,    10 });
        set(m_tuck,        { 0,         -12,   14,    41,    41,    40,    18,    -6 });
        set(m_bank,        { 0,         4,     18,    38,    40,    34,    14,    0 });
        set(m_hip[lead],   { 10,        -12,   6,     44,    96,    112,   104,   20 });
        set(m_knee[lead],  { 15,        14,    26,    50,    92,    104,   96,    24 });
        set(m_hip[trail],  { 10,        36,    16,    60,    108,   118,   112,   14 });
        set(m_knee[trail], { 15,        58,    34,    72,    118,   128,   124,   40 });
    }
    {
        const float r0 = m_rel0, rr = m_relRoll, re = m_relEnd;
        const float rel[kEvents] = { r0, lerpf(r0, rr, 0.35f), rr, rr, rr, rr,
                                     lerpf(rr, re, 0.45f), re };
        std::copy(rel, rel + kEvents, m_rel);
    }

    // --- when each event is ---
    const float vigour = clampf(in.vigour, 0.5f, 1.0f);
    const float vIn = std::max(dot(Vec3(in.comVel.x, 0, in.comVel.z), m_dir), 0.0f);
    const float vOff = in.pushSpeed > 0.0f ? std::max(in.pushSpeed, vIn) : vIn;
    const bool running = vIn > 2.0f;
    // Going faster turns faster: the ground does the turning.
    const float quick = clampf(lerpf(1.10f, 0.86f, saturate((vOff - 1.8f) / 3.6f)), 0.86f, 1.10f) * rk /
                        lerpf(0.9f, 1.0f, vigour);
    float T[kEvents] = {};
    if (in.entry == RollEntry::Hands) {
        T[1] = (running ? 0.11f : 0.24f) * rk / vigour;
        T[2] = T[1] + 0.30f;                     // set below by the flight itself
    } else if (in.entry == RollEntry::Feet) {
        T[1] = 0.05f * rk;
        T[2] = T[1] + 0.13f * rk;
    } else {
        T[1] = 0.16f * rk / vigour;
        T[2] = T[1] + 0.17f * rk;
    }
    const float hands = in.prone ? 0.09f : (m_backward ? 0.13f : 0.10f);
    T[3] = T[2] + hands * quick;
    if (in.prone) {
        T[4] = T[3] + 0.05f * rk;
        T[5] = T[4] + 0.05f * rk;
        T[6] = T[5] + 0.10f;
        T[7] = T[6] + 0.10f;
    } else if (m_backward) {
        T[4] = T[3] + 0.15f * quick;
        T[5] = T[4] + 0.13f * quick;
        T[6] = T[5] + 0.13f * quick;
        T[7] = T[6] + 0.34f * rk;
    } else {
        T[4] = T[3] + 0.13f * quick;
        T[5] = T[4] + 0.15f * quick;
        T[6] = T[5] + 0.07f * quick;
        T[7] = T[6] + 0.32f * rk / lerpf(0.8f, 1.0f, vigour);
    }
    std::copy(T, T + kEvents, m_T);

    // --- how fast ---
    auto speeds = [&]() {
        const float vEnd = in.prone ? 0.0f : vOff * in.keep;
        m_V[0] = vIn; m_V[1] = vOff; m_V[2] = vOff;
        m_V[3] = lerpf(vOff, vEnd, 0.22f);
        m_V[4] = lerpf(vOff, vEnd, 0.52f);
        m_V[5] = lerpf(vOff, vEnd, 0.84f);
        m_V[6] = lerpf(vOff, vEnd, 0.96f);
        m_V[7] = vEnd;
    };
    speeds();

    // --- how high ---
    if (in.entry == RollEntry::Hands) {
        // Off the ground: the legs all but straight under a leaning trunk.
        m_yOff = m_phys.comHeight() * lerpf(0.90f, 0.95f, vigour) * (running ? 0.98f : 0.94f);
        // As the palms land the arms are nearly straight under the shoulders.
        Shape s;
        shapeAt(m_T[2], s);
        trunkPose(s, m_work);
        const Vec3 c = comOf(rig, m_work);
        const Vec3 sh = (m_work.worldPos[(size_t)rig.upperarm[0]] + m_work.worldPos[(size_t)rig.upperarm[1]]) * 0.5f;
        const float reach = 0.90f * (rig.skel.boneLength(rig.lowerarm[0]) + rig.skel.boneLength(rig.hand[0]));
        m_yTouch = c.y - sh.y + reach * (in.prone ? 0.66f : 0.86f) + 0.035f * k;
        // The flight: long enough to turn over in, short of a leap.
        const float air = (running ? 0.31f : 0.33f) * rk * lerpf(0.86f, 1.0f, vigour);
        // Where it comes down may be higher or lower than where it left: up a
        // slope it is sooner, or the legs would have to throw it too high.
        float fly = air, dh = 0.0f;
        const float before = distAt(m_T[1]) + 0.25f * k;
        auto landing = [&](float f) {
            // The shoulder is half a metre further on: a kerb there counts.
            const float at = groundAlong(before + vOff * f, w), on = groundAlong(before + vOff * f + 0.55f * k, w);
            return clampf(on > at + 0.06f * k ? on : at, -1.6f, 0.80f);
        };
        for (int n = 0; n < 6; ++n) {
            dh = landing(fly);
            m_vyOff = (m_yTouch + dh - m_yOff) / fly + 0.5f * kG * fly;
            if (m_vyOff < 2.5f) break;
            fly *= 0.86f;
        }
        // No jump is needed to come down on something lower; a flatter, longer
        // one is what that looks like, and down a slope longer still.
        if (m_vyOff < 0.35f) {
            for (int n = 0; n < 6; ++n) {
                m_vyOff = lerpf(0.35f, -0.9f, saturate((-dh - 0.10f) / 0.8f));
                const float drop = std::max(m_yOff - m_yTouch - dh, 0.0f);
                fly = lerpf(fly, (m_vyOff + std::sqrt(m_vyOff * m_vyOff + 2.0f * kG * drop)) / kG, n < 5 ? 0.7f : 1.0f);
                if (n < 5) dh = landing(fly);
            }
        }
        m_landing = m_floor + groundAlong(distAt(m_T[1]) + vOff * fly, w);     // under the middle of the body
        const float shiftT = fly - (m_T[2] - m_T[1]);
        for (int i = 2; i < kEvents; ++i) m_T[i] += shiftT;
        m_vyTouch = m_vyOff - kG * fly;
    } else {
        // The feet are on the ground: straight down into the fold.
        m_yOff = m_y0;
        m_vyOff = m_vy0;
        m_yTouch = restingCom(m_T[2]) + (m_backward ? 0.0f : 0.16f * k);
        m_vyTouch = m_backward ? -0.7f : -1.9f;
    }
    m_plane[1] = m_landed ? slopeAt(m_com0, w) : Vec3();
    settle();
    m_yUp = standCom();

    // --- the feet it starts on ---
    for (int i = 0; i < 2; ++i) {
        m_foot0[i] = m_from.worldPos[(size_t)rig.foot[i]];
        m_footRot0[i] = m_from.worldRot[(size_t)rig.foot[i]];
    }
    m_push = m_foot0[0].y <= m_foot0[1].y ? 0 : 1;

    m_com = m_com0;
    m_vel = in.comVel;
    m_yawOut = in.yaw;
    m_feet = Vec3(m_com0.x, m_floor, m_com0.z);
    m_phase = RollPhase::Push;
    return true;
}

// ---------------------------------------------------------------------------
//  Legs: on the ground at both ends of the move, folded in between.
// ---------------------------------------------------------------------------
void RollPath::planFeet(const AcroWorld& w) {
    const HumanRig& rig = *m_rig;
    const float half = rig.hipHalfWidth + 0.03f * m_k;
    const float face = m_in.heading + m_relEnd;
    const Vec3 R = yawRight(face), F = yawFwd(face);
    // Half over a kerb is on the kerb: the higher of heel and toe carries.
    auto sole = [&](const Vec3& c) {
        const float under = m_com.y + 0.2f;
        const Vec3 toe = c + F * (0.19f * m_k), heel = c - F * (0.07f * m_k);
        return std::max(w.floorAt(toe.x, toe.z, under), w.floorAt(heel.x, heel.z, under)) + rig.ankleHeight;
    };
    const float away = m_backward ? 0.0f : 1.0f;
    for (int i = 0; i < 2; ++i) {
        const bool first = i == m_side;
        const float at = first ? m_T[6] : m_T[6] + second() * (m_T[7] - m_T[6]);
        const float v = speedAt(at);
        Vec3 c = wayAt(at);
        c += m_dir * ((first ? 0.20f + 0.055f * v : 0.10f + 0.075f * v) * m_k * away +
                      (m_backward ? 0.06f * m_k + 0.15f * v : 0.0f));
        c += R * ((i == 0 ? -half : half));
        c.y = sole(c);
        m_plant[i] = c;
    }
    // Coming out sideways the feet are one behind the other along the way, a
    // hip's width apart, and not both where the body happens to be.
    const float across = std::fabs(std::sin(m_relEnd));
    if (across > 0.01f) {
        const int a = m_side, b = 1 - m_side;
        const Vec3 mid = wayAt(m_T[7]);
        const float sa = a == 0 ? -1.0f : 1.0f;
        Vec3 pa = mid + R * (sa * (half + 0.05f * m_k)), pb = mid - R * (sa * (half + 0.05f * m_k));
        pa.y = sole(pa);
        pb.y = sole(pb);
        m_plant[a] = lerp(m_plant[a], pa, across);
        m_plant[b] = lerp(m_plant[b], pb, across);
    }
    m_planted = true;
}

// g kept above nothing, and smooth about it: the last m of the way in slows down.
static float softAbove(float g, float m) { return g >= m ? g : m * std::exp(std::max(g / m - 1.0f, -30.0f)); }

static constexpr float kAnkleUp = 33.0f * D, kAnkleDown = 42.0f * D;

static LimbSet solveLeg(const HumanRig& rig, Pose& p, int i, Vec3 ankle, const Vec3& pole, const Quat& foot, float tightest) {
    // The calf is against the thigh at some 140 degrees.
    const float L1 = rig.thighLen, L2 = rig.calfLen;
    const auto fold = [&](float deg) { return std::sqrt(L1 * L1 + L2 * L2 - 2.0f * L1 * L2 * std::cos(deg * D)); };
    const float least = fold(41.0f), hard = fold(tightest);
    const Vec3 ahead = normalizeSafe(Vec3(pole.x, 0, pole.z), Vec3(0, 0, 1));
    const auto room = [&](const Vec3& to) {
        const Vec3 h = p.worldPos[(size_t)rig.thigh[i]];
        return notCloser(h, notCloserSoft(h, to, least, ahead), hard, ahead);
    };
    const float most = rig.legReach * 0.985f;
    const Vec3 hip = p.worldPos[(size_t)rig.thigh[i]];
    const Vec3 q = ankle - hip;
    const float len = length(q);
    if (len > most) ankle = hip + q * (most / len);
    else ankle = room(ankle);
    leg(rig, p, i, ankle, pole);
    footRot(rig, p, i, foot);
    // An ankle bends up by some 35 degrees. Under a shin that leans further the
    // heel comes up and the foot stands on its ball; and that lifts the ankle,
    // which stands the shin up: so a little at a time.
    // Down it goes 45: a foot far out in front stands on its heel.
    const Vec3 ball(0, -rig.ankleHeight, 0.15f * rig.footScale), heel(0, -rig.ankleHeight, -0.06f * rig.footScale);
    const Vec3 onBall = ankle + rotate(foot, ball), onHeel = ankle + rotate(foot, heel);
    float tipped = 0.0f;
    for (int n = 0; n < 6; ++n) {
        const Vec3 f = rotate(p.localRot[(size_t)rig.foot[i]], Vec3(0, 0, 1));
        const float up = std::atan2(f.y, std::max(f.z, 0.05f));
        const float over = up > kAnkleUp ? up - kAnkleUp : up < -kAnkleDown ? up + kAnkleDown : 0.0f;
        if (over == 0.0f) break;
        tipped = clampf(tipped + 0.75f * over, -0.9f, 1.05f);
        const Quat turned = foot * Quat::rotX(tipped);
        leg(rig, p, i, notCloser(p.worldPos[(size_t)rig.thigh[i]], tipped > 0.0f ? onBall - rotate(turned, ball) : onHeel - rotate(turned, heel),
                                 hard, ahead), pole);
        footRot(rig, p, i, turned);
    }
    p.localRot[(size_t)rig.foot[i]] = ankleWithin(p.localRot[(size_t)rig.foot[i]]);
    return { p.localRot[(size_t)rig.thigh[i]], p.localRot[(size_t)rig.calf[i]], p.localRot[(size_t)rig.foot[i]] };
}

void RollPath::legs(float t, Pose& p, const AcroWorld& w) {
    const HumanRig& rig = *m_rig;
    const float reach = rig.legReach * 0.985f;
    const float tightest = !m_in.drawn || m_backward || std::fabs(m_rel0) > 100.0f * D ? 24.0f : 34.0f;     // deg left in the knee
    const float face = m_in.heading + key(m_rel, t);
    const Vec3 bodyF = rotate(p.worldRot[(size_t)rig.pelvis], Vec3(0, 0, 1));
    const bool onFeetFirst = m_in.entry != RollEntry::Hands;
    const float leave = onFeetFirst ? m_T[2] + 0.02f : m_T[1];

    for (int i = 0; i < 2; ++i) {
        const size_t th = (size_t)rig.thigh[i], ca = (size_t)rig.calf[i], fo = (size_t)rig.foot[i];
        const Vec3 hip = p.worldPos[th];
        const float s = i == 0 ? -1.0f : 1.0f;
        const Vec3 out = rotate(p.worldRot[(size_t)rig.pelvis], Vec3(s, 0, 0));
        const LimbSet had = { p.localRot[th], p.localRot[ca], p.localRot[fo] };
        const Quat fkRot = p.worldRot[fo];
        LimbSet now = had;

        // Pushing off: the foot stays where it was until the leg runs out.
        const bool inAir = i != m_push && m_foot0[i].y > m_foot0[m_push].y + 0.03f * m_k;
        const bool first = i == m_side;
        const float down = first ? m_T[6] : m_T[6] + second() * (m_T[7] - m_T[6]);
        const float lead = first ? 0.11f : 0.19f;
        // Going forwards one foot is enough to go over from: the one still in the air
        // trails. Put down in front it would be under the head a moment later.
        const bool trails = inAir && !m_backward && (m_in.drawn || !onFeetFirst);
        if (t < leave + 0.12f && !trails) {
            Vec3 a = m_foot0[i];
            const float ground = m_com0.y - m_y0 + rig.ankleHeight;
            const float carried = lengthXZ(wayAt(m_T[2]) - m_com0 - m_dir * distAt(m_T[2]));
            if (inAir || (m_backward && carried > 0.12f * m_k)) {
                // Moving the wrong way: two quick steps under the body, the
                // foot that is in the air first, and it is those that brake it.
                const float t0 = inAir ? 0.0f : 0.09f, t1 = inAir ? 0.15f : 0.25f;
                const float u = saturate((t - t0) / (t1 - t0));
                Vec3 b = wayAt(m_T[2]) + yawFwd(m_in.yaw) * (0.46f * m_k) + yawRight(m_in.yaw) * (s * (rig.hipHalfWidth + 0.03f * m_k));
                b.y = ground;
                a.y = std::max(a.y, ground);
                a = lerp(a, b, smoothstep01(u));
                a.y += 0.07f * m_k * 4.0f * u * (1.0f - u) * (inAir ? 0.4f : 1.0f);
            }
            const float u = saturate(t / std::max(leave, 0.02f));
            // The heel comes up as the body goes over the toes.
            const float heel = m_in.entry == RollEntry::Back ? 0.0f : smoothstep01((u - 0.35f) / 0.65f);
            a.y = std::max(a.y, ground) + 0.095f * m_k * heel;
            a += m_dir * (0.045f * m_k * heel);
            const float L = length(a - hip);
            // It lets go when its time comes, or when the leg runs out.
            float off = std::max(smoothstep01((t - leave + 0.02f) / 0.13f),
                                       smoothstep01((L / reach - 0.92f) / 0.35f));
            // ... or when the seat comes down on it: past that the knee has nowhere
            // to go, and would turn over from one side of the foot to the other.
            if (m_in.drawn && onFeetFirst && !m_backward) off = std::max(off, smoothstep01((0.66f - L / reach) / 0.24f));
            // A foot well out in front is not waited for: the trunk goes over it, and
            // a leg that held on would end up beside the head.
            if (m_in.drawn && onFeetFirst && !m_backward) {
                const float front = smoothstep01((dot(m_foot0[i] - m_com0, m_dir) / m_k - 0.10f) / 0.20f);
                off = std::max(off, front * smoothstep01((t - 0.03f) / 0.09f));
            }
            const Quat flat = Quat::rotY(quatYawOf(m_footRot0[i])) * Quat::rotX(0.75f * heel);
            const Vec3 pole = m_in.entry == RollEntry::Hands ? bodyF * 0.9f + out * 0.2f
                                                             : yawFwd(m_in.yaw) + out * 0.2f + Vec3(0, 1.0f, 0);
            const LimbSet on = solveLeg(rig, p, i, a, pole, flat, tightest);
            now = mix(on, had, off);
        } else if (t > down - lead && !m_in.prone) {
            // Coming up: the foot of the leading side first, the other steps past.
            if (!m_planted) planFeet(w);
            const float u = saturate((t - (down - lead)) / lead);
            Vec3 a = m_plant[i];
            a.y += 0.12f * m_k * (1.0f - smoothstep01(u)) + 0.08f * m_k * 4.0f * u * (1.0f - u) * (first ? 0.0f : 1.0f);
            float pitch = 0.0f;
            // ... and leaves again when the body has gone past it.
            const Vec3 d = m_plant[i] - hip;
            const float behind = -dot(Vec3(d.x, 0, d.z), m_dir);
            if (u >= 1.0f && behind > 0.22f * m_k && !m_in.low && !m_backward) {
                const float over = saturate((behind - 0.22f * m_k) / (0.45f * m_k));
                a = m_plant[i] + m_dir * (0.9f * std::max(behind - 0.40f * m_k, 0.0f));
                a.y += (0.10f * over + 0.16f * smoothstep01((over - 0.4f) / 0.6f)) * m_k;
                pitch = 0.95f * over;
            }
            const LimbSet on = solveLeg(rig, p, i, a, yawFwd(face) * 0.8f + bodyF * (m_backward ? 0.0f : 0.4f) + out * 0.12f + Vec3(0, 0.35f, 0),
                                       Quat::rotY(face + s * 0.10f) * Quat::rotX(pitch), tightest);
            now = mix(had, on, smootherstep01(u * 1.1f));
        }
        p.localRot[th] = now.up;
        p.localRot[ca] = now.fore;
        p.localRot[fo] = now.end;
    }
}

// A hip and a knee have the weight of the leg on them: they start, turn and stop,
// at some 15 rad/s at the most. What the plan asks for beyond that is a leg going
// through itself, and it is made to take its time. By the time the feet are due
// on the ground again the legs do exactly what they are told.
void RollPath::legsWithin(float dt, Pose& p) {
    const HumanRig& rig = *m_rig;
    const float close = smoothstep01((m_t - m_T[3]) / std::max(m_T[5] - m_T[3], 0.05f));
    const float w = lerpf(34.0f, 220.0f, close * close), most = lerpf(15.0f, 40.0f, close);
    const auto turn = [&](const Quat& now, const Quat& want, Vec3& spin) {
        Quat d = want * conjugate(now);
        if (d.w < 0.0f) d = Quat(-d.x, -d.y, -d.z, -d.w);
        const Vec3 v(d.x, d.y, d.z);
        const float sn = length(v);
        const Vec3 e = sn > 1.0e-6f ? v * (2.0f * std::atan2(sn, d.w) / sn) : Vec3();
        // Critically damped, solved and not stepped: the same at any frame rate.
        const float x = std::exp(-w * dt);
        const Vec3 b = spin - e * w;                   // of -e, which goes to nothing
        const Vec3 left = (b * dt - e) * x;
        Vec3 by = left + e;
        spin = (b - (b * dt - e) * w) * x;
        const float an = length(by);
        if (an > most * dt) { by = by * (most * dt / an); spin = by * (1.0f / dt); }
        const float n = length(by);
        return n > 1.0e-6f ? normalize(Quat::axisAngle(by * (1.0f / n), n) * now) : now;
    };
    for (int i = 0; i < 2; ++i) {
        if (!m_haveLegs) {
            m_legWas[i] = legSet(rig, m_from, i);
            for (Vec3& s : m_legSpin[i]) s = Vec3();
        }
        const LimbSet to = legSet(rig, p, i);
        LimbSet& s = m_legWas[i];
        s.up = turn(s.up, to.up, m_legSpin[i][0]);
        s.fore = turn(s.fore, to.fore, m_legSpin[i][1]);
        s.end = turn(s.end, to.end, m_legSpin[i][2]);
        setLeg(rig, p, i, s);
    }
    m_haveLegs = true;
}

// ---------------------------------------------------------------------------
//  Arms: out to the ground, on it, then round the knees, then running.
// ---------------------------------------------------------------------------
void RollPath::planHands(float t, const Pose& p, const AcroWorld& w) {
    // Where the palms will be when they land: the body carried on to there.
    const HumanRig& rig = *m_rig;
    (void)p; (void)t;
    const float at = m_backward ? lerpf(m_T[4], m_T[5], 0.35f) : m_T[2];
    const float under = m_com.y + 0.1f;
    const float yy = m_backward ? restingCom(at) : m_yTouch;
    Shape s;
    shapeAt(at, s);
    trunkPose(s, m_work);
    Vec3 c = wayAt(at);
    c.y = w.floorAt(c.x + m_dir.x * 0.4f * m_k, c.z + m_dir.z * 0.4f * m_k, under) + yy;
    place(m_work, c);
    for (int i = 0; i < 2; ++i) {
        const Vec3 sh = m_work.worldPos[(size_t)rig.upperarm[i]];
        const bool lead = i == m_side;
        const float ahead = m_backward ? 0.20f : m_in.prone ? 0.30f : lead ? 0.05f : 0.13f;
        const float s1 = (i == 0) == m_backward ? 1.0f : -1.0f;      // its side of the way
        Vec3 a = sh + m_dir * (ahead * m_k) + m_right * (s1 * 0.05f * m_k);
        a.y = w.floorAt(a.x, a.z, under) + 0.034f * m_k;
        m_palm[i] = a;
        m_palmRel[i] = a - sh;
    }
    m_palmsSet = true;
}

static LimbSet solveArm(const HumanRig& rig, Pose& p, int i, const Vec3& wrist, const Vec3& pole,
                       const Quat* hand, float handW = 1.0f) {
    arm(rig, p, i, wrist, pole);
    p.localRot[(size_t)rig.hand[i]] = Quat::rotX(-0.18f);
    if (hand) handRot(rig, p, i, *hand, handW);
    return { p.localRot[(size_t)rig.upperarm[i]], p.localRot[(size_t)rig.lowerarm[i]], p.localRot[(size_t)rig.hand[i]] };
}
void RollPath::arms(float t, Pose& p, const AcroWorld& w) {
    const HumanRig& rig = *m_rig;
    const float k = m_k;
    const Quat cq = p.worldRot[(size_t)rig.chest];
    const Vec3 cp = p.worldPos[(size_t)rig.chest];
    auto C = [&](float x, float y, float z) { return cp + rotate(cq, Vec3(x, y, z) * k); };
    const float L = rig.skel.boneLength(rig.lowerarm[0]) + rig.skel.boneLength(rig.hand[0]);
    const Vec3 up(0, 1, 0);
    const Vec3 cf = rotate(cq, Vec3(0, 0, 1)), cu = rotate(cq, Vec3(0, 1, 0));

    if (!m_palmsSet && (!m_backward || t > m_T[2])) planHands(t, p, w);

    for (int i = 0; i < 2; ++i) {
        const float s = i == 0 ? -1.0f : 1.0f;
        const bool lead = i == m_side;
        const Vec3 sh = p.worldPos[(size_t)rig.upperarm[i]];
        const Vec3 out = rotate(cq, Vec3(s, 0, 0));
        const size_t ua = (size_t)rig.upperarm[i], fa = (size_t)rig.lowerarm[i], ha = (size_t)rig.hand[i];
        const LimbSet had = { p.localRot[ua], p.localRot[fa], p.localRot[ha] };

        auto within = [&](Vec3 at, float far) {
            const Vec3 q = at - sh;
            const float d = length(q);
            return d > far ? sh + q * (far / d) : at;
        };
        // Round the knees: the leading arm under the chest, the other outside.
        const LimbSet tuck = solveArm(rig, p, i, lead ? C(s * 0.03f, -0.17f, 0.26f) : C(s * 0.07f, -0.10f, 0.29f),
                                     out * 0.8f - cu * 0.5f + cf * 0.1f, nullptr);
        // Running out: one forward, one back.
        const LimbSet run = lead ? solveArm(rig, p, i, C(s * 0.24f, -0.30f, -0.10f), out * 0.35f - cf * 0.9f - cu * 0.25f, nullptr)
                                : solveArm(rig, p, i, C(s * 0.15f, -0.20f, 0.27f), out * 0.35f - cf * 0.9f - cu * 0.25f, nullptr);
        LimbSet now = had;
        if (m_backward) {
            // Forward for balance, the palms beside the ears, then they push.
            const LimbSet ahead = solveArm(rig, p, i, C(s * 0.16f, -0.12f, 0.42f), -cu * 0.6f + out * 0.5f, nullptr);
            const LimbSet ears = solveArm(rig, p, i, C(s * 0.21f, 0.16f, 0.12f), cf * 0.8f + out * 0.5f - cu * 0.2f, nullptr);
            now = mix(had, ahead, smootherstep01(invlerp(m_T[0], m_T[1], t)));
            now = mix(now, ears, smootherstep01(invlerp(m_T[2] - 0.05f, m_T[3] + 0.03f, t)));
            const float on = smootherstep01(invlerp(m_T[3] + 0.03f, m_T[4] + 0.03f, t));
            const float t0 = m_T[6] - 0.04f;
            if (t >= t0 && m_held[i]) {
                now = m_hold[i];
            } else if (on > 0.0f) {
                const Quat h = palmOn(i, -m_dir, up);
                now = mix(now, solveArm(rig, p, i, within(m_palm[i], L * 0.97f), out * 0.6f + up * 0.7f, &h), on);
                m_hold[i] = now;
            }
            m_held[i] = t >= t0;
            now = mix(now, run, smootherstep01(invlerp(m_T[6] - 0.04f, m_T[7], t)));
        } else {
            // Reaching for the ground, on it, and off it again.
            // Carried along by the shoulder until just before it lands: the hand
            // comes down at the speed of the body and is slowed by the ground,
            // it does not stop dead on a mark.
            const float land = smoothstep01(invlerp(m_T[2] - 0.055f, m_T[2] + 0.045f, t));
            Vec3 pm = lerp(sh + m_palmRel[i], m_palm[i], land);
            pm.y = m_palm[i].y + softAbove(pm.y - m_palm[i].y, 0.035f * k) * (1.0f - land);
            if (lead && !m_in.prone) {
                // The body goes over this arm: by the time the shoulder is
                // down the hand is behind it, under the chest.
                const float in = smoothstep01(invlerp(m_T[2] - 0.02f, m_T[3] - 0.01f, t));
                Vec3 under = sh - m_dir * (0.30f * k) - out * (0.10f * k);
                under.y = pm.y;
                const float ahead = dot(pm - under, m_dir);
                pm = lerp(pm, under, in * smoothstep01(ahead / (0.12f * k)));
            } else if (!m_in.prone) {
                // The other one pushes and is then carried off by the body.
                const Vec3 off = sh - m_dir * (0.14f * k) + out * (0.08f * k) - up * (0.30f * k);
                pm = lerp(pm, off, smoothstep01(invlerp(m_T[3] - 0.07f, m_T[3] + 0.03f, t)));
                pm.y = std::max(pm.y, m_palm[i].y);
            }
            if (m_in.prone) {
                // The palms slide along with the body, under the shoulders.
                Vec3 rest = sh + m_dir * (0.21f * k) + m_right * (s * 0.09f * k);
                rest.y = w.floorAt(rest.x, rest.z, m_com.y + 0.2f) + 0.034f * k;
                pm = lerp(pm, rest, smootherstep01(invlerp(m_T[2], m_T[4], t)));
            }
            pm = within(pm, L * 0.97f);
            // The leading elbow is ahead and to its side: the forearm comes
            // down across the way. The other one is out and pushes.
            const Vec3 pole = lead ? (m_right * (0.80f * m_pathSide) + m_dir * 0.45f + up * 0.25f) : (out * 0.8f + up * 0.45f - m_dir * 0.2f);
            const Vec3 fingers = lead ? normalize(m_dir * 0.55f - out * 0.55f) : normalize(m_dir * 0.9f + out * 0.1f);
            const Quat h = palmOn(i, fingers, up);
            const float t0 = m_in.prone ? 1.0e6f : lead ? m_T[3] - 0.01f : m_T[3] + 0.02f;
            if (t < t0 || !m_held[i]) {
                // From wherever the arm was, forward first, then down.
                const LimbSet ahead = solveArm(rig, p, i, C(s * 0.16f, 0.24f, 0.36f), out * 0.8f - cu * 0.6f - cf * 0.2f, nullptr);
                now = mix(had, ahead, smootherstep01(invlerp(0.0f, m_T[1] + 0.05f, t)));
                now = mix(now, solveArm(rig, p, i, pm, pole, &h, smoothstep01(invlerp(m_T[2] - 0.16f, m_T[2] - 0.01f, t))),
                             smootherstep01(invlerp(m_T[1] + 0.04f, m_T[2] - 0.04f, t)));
                m_hold[i] = now;
            } else {
                now = m_hold[i];
            }
            m_held[i] = t >= t0;
            if (!m_in.prone) {
                now = mix(now, tuck, smootherstep01(invlerp(t0, t0 + 0.15f, t)));
                now = mix(now, run, smootherstep01(invlerp(m_T[6] - 0.03f, m_T[7], t)));
            }
        }
        p.localRot[ua] = now.up;
        p.localRot[fa] = now.fore;
        p.localRot[ha] = wristWithin(i, now.end);
    }
}

// What the angles would still leave in the ground gives way to it, one bone
// after another: the far end of a bone is kept above the surface, and the bone
// turns to where that puts it. Smooth in and out, so nothing flips.
static void bendUp(const HumanRig& rig, Pose& p, int bone, const Vec3& end, float r, const Vec3& hint,
                   const AcroWorld& w, float under, float m) {
    const Vec3 a = p.worldPos[(size_t)bone];
    const Vec3 b = a + rotate(p.worldRot[(size_t)bone], end);
    const float fl = w.floorAt(b.x, b.z, under) + r;
    const float g = b.y - fl;
    if (g >= m) return;
    const float L = length(end);
    const float y = clampf(fl + softAbove(g, m) - a.y, -0.999f * L, 0.999f * L);
    Vec3 flat(b.x - a.x, 0, b.z - a.z);
    flat += hint * (0.12f * L);
    flat = normalizeSafe(flat, hint) * std::sqrt(std::max(L * L - y * y, 0.0f));
    const Quat turn = fromTo(b - a, Vec3(flat.x, y, flat.z));
    const int pa = rig.skel.bones[(size_t)bone].parent;
    const Quat q = turn * p.worldRot[(size_t)bone];
    p.localRot[(size_t)bone] = conjugate(p.worldRot[(size_t)pa]) * q;
    p.computeWorld(rig.skel);
}

void RollPath::clear(Pose& p, const AcroWorld& w) const {
    const HumanRig& rig = *m_rig;
    const float k = m_k, m = 0.018f * k, under = m_com.y + 0.25f;
    const Skeleton& sk = rig.skel;
    for (int i = 0; i < 2; ++i) {
        const float s = i == 0 ? -1.0f : 1.0f;
        Vec3 aside = rotate(p.worldRot[(size_t)rig.chest], Vec3(s, 0, 0));
        aside.y = 0.0f;
        aside = normalizeSafe(aside - m_dir * 0.3f, m_right);
        bendUp(rig, p, rig.upperarm[i], sk.bones[(size_t)rig.lowerarm[i]].bindLocalPos, 0.071f * k, aside, w, under, m);
        {
            // The hand goes up whole, elbow and all. The thick of the forearm
            // is half way down it: lying, it needs more room under the wrist
            // than standing on the palm does.
            const Vec3 e = p.worldPos[(size_t)rig.lowerarm[i]], h = p.worldPos[(size_t)rig.hand[i]];
            const Vec3 tip = p.worldPos[(size_t)rig.handEnd[i]];
            const float lies = 1.0f - saturate(std::fabs(h.y - e.y) / (rig.skel.boneLength(rig.hand[i])) * 1.6f);
            const Vec3 half = (e + h) * 0.5f;
            // A hand on its edge is as wide as it is long to the knuckles.
            const float edge = 0.030f * std::fabs(rotate(p.worldRot[(size_t)rig.hand[i]], Vec3(0, 0, 1)).y);
            const float g = std::min({ h.y - w.floorAt(h.x, h.z, under) - (m_in.drawn ? 0.039f + 0.012f * lies : 0.032f + 0.018f * lies) * k,
                                       tip.y - w.floorAt(tip.x, tip.z, under) - ((m_in.drawn ? 0.026f : 0.018f) + edge) * k,
                                       2.0f * (half.y - w.floorAt(half.x, half.z, under) - 0.054f * k) });
            const float soft = 0.010f * k;
            if (g < soft)
                nudgeArm(rig, p, i, h + Vec3(0, softAbove(g, soft) - g, 0));
        }
        Vec3 ahead = rotate(p.worldRot[(size_t)rig.pelvis], Vec3(0, 0, 1));
        ahead.y = 0.0f;
        ahead = normalizeSafe(ahead + m_dir * 0.3f, m_dir);
        bendUp(rig, p, rig.thigh[i], sk.bones[(size_t)rig.calf[i]].bindLocalPos, 0.084f * k, ahead, w, under, m);
        // A foot that would be in the ground is picked up by its own knee.
        float g = 1.0e9f;
        const Quat fq = p.worldRot[(size_t)rig.foot[i]];
        const Vec3 fp = p.worldPos[(size_t)rig.foot[i]];
        const Vec3 at[3] = { Vec3(0, -0.045f, -0.058f), Vec3(0, -0.055f, 0.110f), Vec3(0, -0.055f, 0.185f) };
        const float br[3] = { 0.046f, 0.037f, 0.029f };
        const float edge = 0.030f * std::fabs(rotate(fq, Vec3(1, 0, 0)).y);      // standing on its side
        for (int j = 0; j < 3; ++j) {
            const Vec3 q = fp + rotate(fq, at[j] * k);
            g = std::min(g, q.y - w.floorAt(q.x, q.z, under) - (br[j] + edge) * k);
        }
        for (float u : { 0.4f, 0.75f }) {
            const Vec3 q = lerp(p.worldPos[(size_t)rig.calf[i]], fp, u);
            g = std::min(g, (q.y - w.floorAt(q.x, q.z, under) - 0.070f * k) / u);
        }
        const float soft = 0.014f * k;
        if (g < soft)
            nudgeLeg(rig, p, i, fp + Vec3(0, softAbove(g, soft) - g, 0));
    }
}

float RollPath::pathWeight() const {
    switch (m_phase) {
    case RollPhase::Flight: return 0.92f;
    case RollPhase::Hands:  return 0.86f;
    case RollPhase::Roll:   return 0.86f;
    case RollPhase::Slide:  return 0.55f;
    default:                return 1.0f;
    }
}

float RollPath::need(const Pose& p, const Vec3& ahead, const AcroWorld& w, bool limbs) {
    const float f = carried(p, plane(comOf(*m_rig, p), 0.0f), limbs);
    m_work = p;
    shift(m_work, *m_rig, ahead);
    return f - carried(m_work, w, limbs);
}

// How high the body is as the shoulder and as the feet come down, on the
// ground as it lies.
void RollPath::settle() {
    const float e = 1.0f / 240.0f;
    m_yRoll = restingCom(m_T[3]);
    m_vyRoll = (restingCom(m_T[3] + e) - m_yRoll) / e;
    m_yFeet = restingCom(m_T[6]);
    m_vyFeet = (m_yFeet - restingCom(m_T[6] - e)) / e;
}

bool RollPath::terrain(const Pose& p, float dt, const AcroWorld& w, bool limbs) {
    const Vec3 v(m_vel.x, 0, m_vel.z);
    const Vec3 lies = slopeAt(m_com, w);
    m_plane[1] = m_landed ? lerp(m_plane[1], lies, 1.0f - std::exp(-14.0f * dt)) : lies;
    const float climb = dot(m_plane[1], v);          // m/s the slope itself rises by
    const float here = need(p, Vec3(), w, limbs);
    float want = here;
    // A kerb lifts the body before it is under it: nobody rolls into its face.
    constexpr float kLift = 1.8f;
    for (float a : { 0.03f, 0.06f, 0.09f })
        want = std::max(want, need(p, v * a, w, limbs) - (kLift + climb) * a);
    want = std::max(here, std::min(want, m_floor + (kLift + climb) * dt + 0.002f));
    if (!m_landed) {
        // The shoulder comes down a step further on than the palms.
        for (float a : { 0.0f, 0.12f }) {
            const Vec3 q = wayAt(m_T[3]) + m_off + m_dir * (a * m_k);
            want = std::max(want, w.floorAt(q.x, q.z, want + 0.30f * m_k) - dot(m_plane[1], q - m_com));
        }
        m_floor = want;
        m_floorVel = 0.0f;
        m_landed = true;
        settle();
        return want > m_landing - 0.30f * m_k;
    }
    // The middle of the body has nothing under it: it goes over the edge.
    const float below = w.floorAt(m_com.x, m_com.z, m_floor + 0.25f * m_k);
    if (m_floor - std::max(want, below) > 0.32f * m_k || (m_floor - below > 0.45f * m_k)) return false;
    m_floorVel -= kG * dt;
    const float fall = m_floor + (climb + m_floorVel) * dt;
    if (want >= fall) {
        m_floorVel = std::min((want - m_floor) / dt - climb, 0.0f);
        m_floor = want;
    } else {
        m_floor = fall;
    }
    return true;
}

bool RollPath::walls(const Pose& p, float dt, const AcroWorld& w) {
    if (!w.count && !w.solid) return false;
    const Vec3 v(m_vel.x, 0, m_vel.z);
    const float speed = length(v);
    if (speed < 0.05f) return false;
    const Vec3 d = v / speed;
    float lo = 1.0e9f, hi = -1.0e9f;
    for (const BodyBall& b : m_shape.balls()) {
        if (!b.trunk && b.part != Part::Head) continue;
        const float y = m_shape.centre(p, b).y;
        lo = std::min(lo, y - b.r);
        hi = std::max(hi, y + b.r);
    }
    lo = std::max(lo + 0.06f * m_k, m_floor + 0.24f * m_k);
    if (hi <= lo) return false;
    Vec3 n;
    const float far = w.wallAhead(m_com, d, lo, hi, 1.6f, &n);
    if (far >= 1.6f || lengthSq(n) < 0.5f) return false;
    const float room = far * std::max(-dot(d, n), 0.0f);
    float reach = 0.0f;
    for (const BodyBall& b : m_shape.balls()) {
        const bool end = b.part == Part::HandL || b.part == Part::HandR || b.part == Part::FootL || b.part == Part::FootR;
        reach = std::max(reach, dot(m_shape.centre(p, b) - m_com, -n) + b.r - (end ? 0.03f * m_k : 0.0f));
    }
    const float into = -dot(v, n);
    m_pen = reach - room;
    if (reach + into * dt <= room) return false;
    // Slowly or along it, it is a shove aside; at any speed it is a fall.
    if (into > 1.7f) { m_wallN = n; return true; }
    m_off += n * std::max(reach + into * dt - room, 0.0f);
    return false;
}

void RollPath::finish(RollEnd e) {
    m_end = e;
    m_phase = RollPhase::None;
    m_finished = true;
}

// ---------------------------------------------------------------------------
void RollPath::update(float dt, const AcroWorld& w, Pose& out) {
    if (!m_rig || m_phase == RollPhase::None) return;
    const HumanRig& rig = *m_rig;
    if ((int)out.localRot.size() < rig.skel.count()) out.init(rig.skel);
    dt = clampf(dt, 1.0f / 1000.0f, 1.0f / 15.0f);
    m_t += dt;
    const float t = std::min(m_t, m_T[7]);

    // --- where the centre of mass is ---
    // What it was doing that is not this way dies in the push.
    const Vec3 rest0 = Vec3(m_in.comVel.x, 0.0f, m_in.comVel.z) - m_dir * m_V[0];
    const float ta = kOldWay;
    Vec3 c = wayAt(m_t) + m_off;        // past the end too: the last frame is a whole one

    const Vec3 before = m_com;
    const float y0 = m_com0.y - m_y0;             // the ground it left
    float y = 0.0f;
    bool rests = false;
    Shape s;
    shapeAt(t, s);
    trunkPose(s, out);

    // The pose it came from lets go over the first tenth of a second.
    const float fromW = 1.0f - smootherstep01(t / (m_in.entry == RollEntry::Hands ? std::max(m_T[1], 0.12f) : 0.12f));
    if (fromW > 0.0f) {
        blend(rig, out, m_from, fromW, m_work);
        out = m_work;
    }

    bool off = false;
    if (!m_landed && t >= m_T[2]) {
        // Down: whatever is there, the arc met it when it did.
        const float a = m_T[2] - m_T[1];
        const float y2 = y0 + m_yOff + m_vyOff * a - 0.5f * kG * a * a;
        place(out, Vec3(c.x, y2, c.z));
        m_com = Vec3(c.x, y2, c.z);
        off = !terrain(out, dt, w, false);
        m_yTouch = y2 - m_floor;
    } else if (m_landed) {
        c.y = m_com.y;
        place(out, c);
        off = !terrain(out, dt, w, t >= m_T[3]);
    }
    const float ground = m_floor;
    float vy = 0.0f;
    if (t < m_T[1]) {
        m_phase = RollPhase::Push;
        const bool dip = m_in.entry == RollEntry::Hands && m_T[1] > 0.18f;
        if (dip) {
            // Standing: down first, then up. That is where the push comes from.
            const float half = 0.52f * m_T[1];
            const float low = m_y0 - 0.13f * m_k;
            if (t < half) { y = y0 + hermite(m_y0, m_vy0, low, 0.0f, half, t); vy = hermiteVel(m_y0, m_vy0, low, 0, half, t); }
            else {
                y = y0 + hermite(low, 0.0f, m_yOff, m_vyOff, m_T[1] - half, t - half);
                vy = hermiteVel(low, 0.0f, m_yOff, m_vyOff, m_T[1] - half, t - half);
            }
        } else if (m_in.entry == RollEntry::Hands) {
            y = y0 + hermite(m_y0, m_vy0, m_yOff, m_vyOff, m_T[1], t);
            vy = hermiteVel(m_y0, m_vy0, m_yOff, m_vyOff, m_T[1], t);
        } else {
            y = ground + hermite(m_y0, m_vy0, m_yTouch, m_vyTouch, m_T[2], t);
            vy = hermiteVel(m_y0, m_vy0, m_yTouch, m_vyTouch, m_T[2], t);
        }
    } else if (t < m_T[2]) {
        if (m_in.entry == RollEntry::Hands) {
            m_phase = RollPhase::Flight;
            const float a = t - m_T[1];
            y = y0 + m_yOff + m_vyOff * a - 0.5f * kG * a * a;
            vy = m_vyOff - kG * a;
        } else {
            m_phase = RollPhase::Push;
            y = ground + hermite(m_y0, m_vy0, m_yTouch, m_vyTouch, m_T[2], t);
            vy = hermiteVel(m_y0, m_vy0, m_yTouch, m_vyTouch, m_T[2], t);
        }
    } else if (t < m_T[3]) {
        m_phase = RollPhase::Hands;
        y = ground + hermite(m_yTouch, m_vyTouch, m_yRoll, m_vyRoll, m_T[3] - m_T[2], t - m_T[2]);
        vy = hermiteVel(m_yTouch, m_vyTouch, m_yRoll, m_vyRoll, m_T[3] - m_T[2], t - m_T[2]);
    } else if (t < m_T[6] || m_in.prone) {
        m_phase = m_in.prone ? RollPhase::Slide : RollPhase::Roll;
        rests = true;
    } else {
        m_phase = RollPhase::Rise;
        y = ground + hermite(m_yFeet, m_vyFeet, m_yUp, 0.0f, m_T[7] - m_T[6], t - m_T[6]);
        vy = hermiteVel(m_yFeet, m_vyFeet, m_yUp, 0.0f, m_T[7] - m_T[6], t - m_T[6]);
    }

    // On the ground the outside of the body says how high it is, and so it
    // does whenever the plan would have put the trunk into the ground.
    if (rests) {
        const Vec3 at = comOf(rig, out);
        c.y = at.y - carried(out, plane(at, 0.0f), true) + m_floor;
    } else {
        c.y = y;
    }
    place(out, c);
    if (t >= m_T[1]) {
        float g = carried(out, w, rests);
        if (m_phase == RollPhase::Flight) g = std::min(g, m_shape.partGap(out, w, Part::Head));
        if (g < 0.0f) {
            c.y -= g;
            place(out, c);
        }
    }

    m_vel = m_dir * speedAt(t) + rest0 * saturate(1.0f - t / ta);
    m_vel.y = rests ? (c.y - before.y) / dt : vy;
    m_com = c;
    legs(t, out, w);
    if (m_in.drawn && m_in.entry == RollEntry::Feet) legsWithin(dt, out);
    refresh(rig, out);
    arms(t, out, w);
    refresh(rig, out);
    clear(out, w);
    // The next frame goes on from the leg that was drawn, ground and all.
    if (m_haveLegs) for (int i = 0; i < 2; ++i) m_legWas[i] = legSet(rig, out, i);

    m_yawOut = wrapPi(m_in.heading + key(m_rel, t));
    m_feet = Vec3(c.x, ground, c.z);

    // What comes after either of these is the physics', from this pose.
    if (walls(out, dt, w)) {
        // A slow frame can be well inside already: the one before it is where
        // it met the wall.
        if (m_pen > 0.02f * m_k && m_haveLast) {
            out = m_last;
            m_com = before;
        }
        finish(RollEnd::HitWall);
    }
    else if (off)
        finish(RollEnd::OffLedge);
    else if (m_t >= m_T[7])
        finish(m_in.prone ? RollEnd::Prone : m_in.low ? RollEnd::Crouched : RollEnd::Running);
    if (w.count || w.solid) {
        m_last = out;
        m_haveLast = true;
    }
}

// ---------------------------------------------------------------------------
//  Dive
// ---------------------------------------------------------------------------
void Dive::init(const HumanRig* rig, const Physique& phys) {
    m_rig = rig;
    m_phys = phys;
    m_roll.init(rig, phys);
}

bool Dive::allowed(const DiveAsk& a) const {
    // A leg that carries nothing cannot throw a body, a spent one can barely.
    return a.from && !m_roll.active() && a.strain < 0.96f && std::max(a.limp[0], a.limp[1]) < 0.75f;
}

bool Dive::begin(const DiveAsk& a, const AcroWorld& w) {
    if (!allowed(a)) return false;
    RollStart r;
    r.from = a.from;
    r.yaw = a.yaw;
    r.comVel = a.vel;
    const float speed = lengthXZ(a.vel);
    r.heading = a.haveDir ? a.dirYaw : (speed > 0.8f ? std::atan2(a.vel.x, a.vel.z) : a.yaw);
    const float rel = wrapPi(r.heading - a.yaw);
    m_octant = ((int)std::floor(rel / (PI * 0.25f) + 0.5f) + 8) & 7;
    r.entry = std::fabs(rel) > 112.0f * D && !a.stayDown ? RollEntry::Back : RollEntry::Hands;
    r.drawn = true;
    const float hurt = std::max(a.limp[0], a.limp[1]);
    r.vigour = clampf(1.0f - 0.35f * a.strain - 0.35f * hurt, 0.55f, 1.0f);
    // What the legs give a body that is standing still. A low one has the
    // longer stroke but the worse start.
    const float push = 2.9f * std::sqrt(m_phys.scale()) * std::sqrt(m_phys.strengthPerKg()) *
                       r.vigour * lerpf(1.0f, 0.90f, a.crouch);
    r.pushSpeed = r.entry == RollEntry::Back ? 1.7f * std::sqrt(m_phys.scale()) : push;
    r.keep = speed > 2.0f ? 0.70f : 0.62f;
    r.prone = a.stayDown;
    r.low = a.stayLow;
    r.useEndYaw = a.keepFacing || r.entry == RollEntry::Back;
    r.endYaw = a.yaw;
    return m_roll.begin(r, w);
}

} // namespace pm
