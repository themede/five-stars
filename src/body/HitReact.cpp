// =============================================================================
//  HitReact.cpp - see HitReact.h.
//
//  Angles are rotation vectors in the YAW frame of the body: +X pitches a
//  joint forward, +Y turns it to the right, +Z leans it to the LEFT. The frame
//  turns with the person, so a blow taken in the middle of a corner stays on
//  the side it landed on.
// =============================================================================
#include "HitReact.h"
#include <cmath>

namespace pm {

namespace {

constexpr float kStep = 1.0f / 480.0f;     // the springs are stepped this finely
                                           // at any frame rate

inline Vec3 clampEach(const Vec3& v, const Vec3& lim) {
    const auto soft = [](float x, float l) { return l > 1.0e-4f ? l * std::tanh(x / l) : 0.0f; };
    return Vec3(soft(v.x, lim.x), soft(v.y, lim.y), soft(v.z, lim.z));
}

inline Quat turnOf(const Vec3& v) {
    const float a = length(v);
    return a > 1.0e-6f ? Quat::axisAngle(v * (1.0f / a), a) : Quat::identity();
}

// ---- the outline of the trunk and the head, reference body, bind pose ------
// Measured off MeshBuilder's body: half width, and how far the front and the
// back are from the spine.
struct Ring { float y, x, front, back; };
const Ring kRings[] = {
    { 0.840f, 0.205f, 0.115f, 0.115f }, { 0.920f, 0.212f, 0.122f, 0.122f },
    { 0.980f, 0.208f, 0.116f, 0.116f }, { 1.040f, 0.185f, 0.128f, 0.128f },
    { 1.100f, 0.143f, 0.119f, 0.119f }, { 1.160f, 0.150f, 0.121f, 0.121f },
    { 1.220f, 0.184f, 0.134f, 0.128f }, { 1.280f, 0.191f, 0.160f, 0.128f },
    { 1.340f, 0.184f, 0.152f, 0.128f }, { 1.400f, 0.180f, 0.130f, 0.128f },
    { 1.460f, 0.170f, 0.134f, 0.130f }, { 1.520f, 0.115f, 0.104f, 0.108f },
    { 1.580f, 0.068f, 0.080f, 0.066f }, { 1.640f, 0.072f, 0.106f, 0.071f },
    { 1.700f, 0.090f, 0.112f, 0.083f }, { 1.760f, 0.092f, 0.102f, 0.080f },
    { 1.800f, 0.060f, 0.070f, 0.065f },
};
constexpr int kRingN = (int)(sizeof(kRings) / sizeof(kRings[0]));

Ring ringAt(float y) {
    if (y <= kRings[0].y) { Ring r = kRings[0]; r.y = y; return r; }
    for (int i = 1; i < kRingN; ++i) {
        if (y > kRings[i].y) continue;
        const Ring& a = kRings[i - 1];
        const Ring& b = kRings[i];
        const float t = (y - a.y) / (b.y - a.y);
        return { y, lerpf(a.x, b.x, t), lerpf(a.front, b.front, t), lerpf(a.back, b.back, t) };
    }
    Ring r = kRings[kRingN - 1];
    r.y = y;
    return r;
}

bool isTrunk(Part p) { return p <= Part::Head; }

void trunkSpan(Part p, float& lo, float& hi) {
    switch (p) {
    case Part::Pelvis: lo = 0.84f; hi = 1.06f; break;
    case Part::Belly:  lo = 1.06f; hi = 1.25f; break;
    case Part::Chest:  lo = 1.25f; hi = 1.535f; break;
    default:           lo = 1.535f; hi = 1.80f; break;
    }
}

float limbRadius(Part p, float t) {
    switch (p) {
    case Part::UpperArmL: case Part::UpperArmR: return lerpf(0.074f, 0.060f, t);
    case Part::ForearmL:  case Part::ForearmR:  return lerpf(0.066f, 0.046f, t);
    case Part::HandL:     case Part::HandR:     return 0.034f;
    case Part::ThighL:    case Part::ThighR:    return lerpf(0.112f, 0.086f, t);
    case Part::ShinL:     case Part::ShinR:     return lerpf(0.092f, 0.072f, t);
    default:                                    return 0.050f;
    }
}

// A world point in the bind pose of the reference body, seen from one bone.
Vec3 toBind(const HumanRig& rig, const Pose& pose, int bone, const Vec3& p) {
    const size_t b = (size_t)bone;
    const Vec3 local = rotate(conjugate(pose.worldRot[b]), p - pose.worldPos[b]);
    return (rig.skel.bindWorldPos[b] + local) * (1.0f / rig.scale);
}

// Metres outside a part, negative inside.
float outside(const HumanRig& rig, const Pose& pose, Part p, const Vec3& at) {
    if (isTrunk(p)) {
        const Vec3 q = toBind(rig, pose, partBone(rig, p), at);
        float lo, hi;
        trunkSpan(p, lo, hi);
        const float dy = std::max(std::max(lo - q.y, q.y - hi), 0.0f);
        const Ring r = ringAt(clampf(q.y, lo, hi));
        const float b = q.z >= 0.0f ? r.front : r.back;
        const float m = std::sqrt(sq(q.x / r.x) + sq(q.z / b));
        const float len = std::sqrt(sq(q.x) + sq(q.z));
        const float dr = m > 1.0e-4f ? len * (1.0f - 1.0f / m) : -std::min(r.x, b);
        if (dy <= 0.0f) return dr * rig.scale;
        return std::sqrt(sq(std::max(dr, 0.0f)) + sq(dy)) * rig.scale;
    }
    const Vec3 a = pose.worldPos[(size_t)partBone(rig, p)];
    const Vec3 b = pose.worldPos[(size_t)partEndBone(rig, p)];
    const Vec3 ab = b - a;
    const float t = saturate(dot(at - a, ab) / std::max(dot(ab, ab), 1.0e-6f));
    return length(at - (a + ab * t)) - limbRadius(p, t) * rig.scale;
}

} // namespace

// ---------------------------------------------------------------------------
//  Parts, zones, skin
// ---------------------------------------------------------------------------
HitZone hitZoneOf(Part p) {
    switch (p) {
    case Part::Head: return HitZone::Head;
    case Part::UpperArmL: case Part::UpperArmR:
    case Part::ForearmL:  case Part::ForearmR: return HitZone::Arm;
    case Part::HandL:     case Part::HandR:    return HitZone::Hand;
    case Part::ThighL:    case Part::ThighR:
    case Part::ShinL:     case Part::ShinR:    return HitZone::Leg;
    case Part::FootL:     case Part::FootR:    return HitZone::Foot;
    default:                                   return HitZone::Body;
    }
}

int sideOf(Part p) {
    if (p < Part::UpperArmL || p >= Part::Count) return 0;
    return (((int)p - (int)Part::UpperArmL) & 1) ? 1 : -1;
}

Part partAt(const HumanRig& rig, const Pose& pose, const Vec3& at, const Vec3& dir, HitZone zone) {
    // The ballistics' neck is our head: the neck goes with it.
    const HitZone want = zone == HitZone::Neck ? HitZone::Head : zone;
    const Vec3 d = normalizeSafe(dir, Vec3(0, 0, 0));
    Part best = Part::Chest;
    float bestOut = 1.0e9f;
    const int n = lengthSq(d) > 0.5f ? 70 : 1;
    for (int i = 0; i < n; ++i) {
        // Start a little behind the point: the cylinder it was found on is not
        // always outside the body it stands for.
        const Vec3 p = at + d * (n > 1 ? (-0.12f + 0.012f * (float)i) : 0.0f);
        for (int k = 0; k < kPartCount; ++k) {
            if (want != HitZone::Count && hitZoneOf((Part)k) != want) continue;
            const float o = outside(rig, pose, (Part)k, p);
            if (o < bestOut) { bestOut = o; best = (Part)k; }
        }
        if (bestOut <= 0.0f) break;
    }
    return best;
}

void skinPoint(const HumanRig& rig, const Pose& pose, Part p, const Vec3& at,
               Vec3& onSkin, Vec3& normal) {
    if (isTrunk(p)) {
        const int bone = partBone(rig, p);
        Vec3 q = toBind(rig, pose, bone, at);
        float lo, hi;
        trunkSpan(p, lo, hi);
        const float y = clampf(q.y, lo, hi);
        const Ring r = ringAt(y);
        if (std::fabs(q.x) + std::fabs(q.z) < 1.0e-4f) q.z = 1.0f;
        const float b = q.z >= 0.0f ? r.front : r.back;
        const float m = std::sqrt(sq(q.x / r.x) + sq(q.z / b));
        const Vec3 s(q.x / m, y, q.z / m);
        const Vec3 n = normalizeSafe(Vec3(s.x / sq(r.x), 0.0f, s.z / sq(b)), Vec3(0, 0, 1));
        const size_t bi = (size_t)bone;
        onSkin = pose.worldPos[bi] + rotate(pose.worldRot[bi], s * rig.scale - rig.skel.bindWorldPos[bi]);
        normal = rotate(pose.worldRot[bi], n);
        return;
    }
    const Vec3 a = pose.worldPos[(size_t)partBone(rig, p)];
    const Vec3 b = pose.worldPos[(size_t)partEndBone(rig, p)];
    const Vec3 ab = b - a;
    const float t = saturate(dot(at - a, ab) / std::max(dot(ab, ab), 1.0e-6f));
    const Vec3 c = a + ab * t;
    const Vec3 along = normalizeSafe(ab, Vec3(0, -1, 0));
    normal = normalizeSafe(projectOnPlane(at - c, along),
                           rotate(pose.worldRot[(size_t)partBone(rig, p)], Vec3(0, 0, 1)));
    onSkin = c + normal * (limbRadius(p, t) * rig.scale);
}

// ---------------------------------------------------------------------------
//  Impacts
// ---------------------------------------------------------------------------
void HitImpactLog::reset() {
    for (Open& o : m_open) o = Open();
    m_n = 0;
}

void HitImpactLog::add(const BodyHitImpact& i) {
    if (m_n < kMax) m_done[m_n++] = i;
}

void HitImpactLog::feed(const BodySense& s, float dt) {
    for (int k = 0; k < kPartCount; ++k) {
        const PartSense& p = s.part[k];
        Open& o = m_open[k];
        if (p.hit > 0.0f && p.hitSpeed > minSpeed) {
            // Half the impulse times the speed it met it with is what a body
            // that does not bounce keeps.
            const float e = 0.5f * p.hit * p.hitSpeed;
            if (!o.on) { o = Open(); o.on = true; o.i.part = (Part)k; }
            if (p.hitSpeed > o.i.speed) { o.i.speed = p.hitSpeed; o.i.at = p.touchPoint; }
            o.i.energy += e;
            o.J += p.hit;
        }
        if (!o.on) continue;
        o.t += dt;
        if (o.t < 0.09f) continue;
        // A part never keeps more than it was carrying plus what was behind
        // it: resting weight pressed through a hip is not a blow.
        const float m = s.mass * partMassShare((Part)k) * 3.0f;
        o.i.energy = std::min(o.i.energy, 0.5f * m * sq(o.i.speed));
        if (o.i.energy >= minEnergy) {
            o.i.zone = hitZoneOf(o.i.part);
            o.i.side = (int8_t)sideOf(o.i.part);
            add(o.i);
        }
        o = Open();
    }
}

int HitImpactLog::take(BodyHitImpact* out, int max) {
    const int n = std::min(max, m_n);
    for (int i = 0; i < n; ++i) out[i] = m_done[i];
    for (int i = n; i < m_n; ++i) m_done[i - n] = m_done[i];
    m_n -= n;
    return n;
}

// ---------------------------------------------------------------------------
//  The joints
// ---------------------------------------------------------------------------
namespace {

struct JointRow {
    int   parent;
    float y;         // where the joint is, bind, reference body
    float comY;      // ... and the middle of everything hanging from it
    float I, Iy;     // kg m^2 about it: tipping, twisting
    float hz, zeta;
    float hinge;     // 1 = what it hangs from does not move, 0 = it is free
    float lag;       // how much of the parent's acceleration it is left behind by
    Vec3  lim;       // rad: pitch, turn, lean
};

const JointRow kRow[HitReact::kJ] = {
    /* Hips  */ { -1,                0.98f, 1.25f, 9.0f,  1.7f,  1.9f, 0.70f, 0.5f, 0.0f, Vec3(0.26f, 0.12f, 0.20f) },
    /* Waist */ { HitReact::Hips,    1.10f, 1.39f, 4.8f,  1.1f,  2.0f, 0.62f, 0.5f, 0.0f, Vec3(0.55f, 0.18f, 0.30f) },
    /* Mid   */ { HitReact::Waist,   1.24f, 1.44f, 2.4f,  0.9f,  2.3f, 0.62f, 0.5f, 0.0f, Vec3(0.50f, 0.18f, 0.26f) },
    /* Ribs  */ { HitReact::Mid,     1.38f, 1.50f, 1.4f,  0.7f,  2.6f, 0.62f, 0.5f, 0.0f, Vec3(0.36f, 0.16f, 0.20f) },
    /* Neck  */ { HitReact::Ribs,    1.53f, 1.69f, 0.17f, 0.050f, 3.2f, 0.55f, 0.9f, 0.45f, Vec3(0.50f, 0.52f, 0.42f) },
    /* Head  */ { HitReact::Neck,    1.62f, 1.71f, 0.08f, 0.045f, 3.8f, 0.58f, 0.7f, 0.25f, Vec3(0.36f, 0.46f, 0.30f) },
    /* ShL   */ { HitReact::Ribs,    1.45f, 1.17f, 0.35f, 0.10f, 2.4f, 0.50f, 0.9f, 0.40f, Vec3(0.80f, 0.45f, 0.70f) },
    /* ShR   */ { HitReact::Ribs,    1.45f, 1.17f, 0.35f, 0.10f, 2.4f, 0.50f, 0.9f, 0.40f, Vec3(0.80f, 0.45f, 0.70f) },
    /* ElL   */ { HitReact::ShoulderL, 1.17f, 0.98f, 0.06f, 0.06f, 3.0f, 0.55f, 0.9f, 0.20f, Vec3(0.80f, 0.0f, 0.0f) },
    /* ElR   */ { HitReact::ShoulderR, 1.17f, 0.98f, 0.06f, 0.06f, 3.0f, 0.55f, 0.9f, 0.20f, Vec3(0.80f, 0.0f, 0.0f) },
};
constexpr float kCouple = 0.55f;     // of a joint's muscle torque, on what it hangs from

int boneOf(const HumanRig& r, int j) {
    switch (j) {
    case HitReact::Hips:      return r.pelvis;
    case HitReact::Waist:     return r.spine1;
    case HitReact::Mid:       return r.spine2;
    case HitReact::Ribs:      return r.chest;
    case HitReact::Neck:      return r.neck;
    case HitReact::Head:      return r.head;
    case HitReact::ShoulderL: return r.upperarm[0];
    case HitReact::ShoulderR: return r.upperarm[1];
    case HitReact::ElbowL:    return r.lowerarm[0];
    default:                  return r.lowerarm[1];
    }
}

// Is this part carried by this joint?
bool carries(int j, Part p) {
    switch (j) {
    case HitReact::Hips:  return p == Part::Pelvis || p == Part::Belly || p == Part::Chest;
    case HitReact::Waist: return p == Part::Belly || p == Part::Chest;
    case HitReact::Mid:   return p == Part::Chest;
    case HitReact::Ribs:  return p == Part::Chest;
    case HitReact::Neck:
    case HitReact::Head:  return p == Part::Head;
    case HitReact::ShoulderL: return p == Part::UpperArmL || p == Part::ForearmL || p == Part::HandL;
    case HitReact::ShoulderR: return p == Part::UpperArmR || p == Part::ForearmR || p == Part::HandR;
    case HitReact::ElbowL:    return p == Part::ForearmL || p == Part::HandL;
    default:                  return p == Part::ForearmR || p == Part::HandR;
    }
}

int legOf(Part p) {
    if (p < Part::ThighL || p >= Part::Count) return -1;
    return ((int)p - (int)Part::ThighL) & 1;
}
int armOf(Part p) {
    if (p < Part::UpperArmL || p > Part::HandR) return -1;
    return ((int)p - (int)Part::UpperArmL) & 1;
}

inline float ease(float t) { return smootherstep01(t); }

} // namespace

float HitReact::rnd01() {
    m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5;
    return (float)(m_rng >> 8) * (1.0f / 16777216.0f);
}

void HitReact::init(const HumanRig* rig, const Physique& phys, uint32_t seed) {
    m_rig = rig;
    m_phys = phys;
    m_k = rig ? rig->scale : phys.scale();
    m_rng = seed * 2654435761u + 0x9E3779B9u;
    if (!m_rng) m_rng = 1u;
    for (int i = 0; i < 4; ++i) rnd01();
    const float s = phys.mass / kRefMass * sq(m_k);
    for (int j = 0; j < kJ; ++j) m_I[j] = kRow[j].I * s;
    if (rig) {
        Pose bind;
        bind.init(rig->skel);
        bind.computeWorld(rig->skel);
        for (int i = 0; i < kPartCount; ++i)
            m_mid[i] = partCentre(*rig, bind, (Part)i) - rig->skel.bindWorldPos[(size_t)partBone(*rig, (Part)i)];
    }
    // Nobody takes a punch like the next person: how loose, how quick, and
    // which hand they think with.
    m_gain  = 0.84f + 0.32f * rnd01();
    m_quick = 0.86f + 0.28f * rnd01();
    m_handed = rnd01() < 0.88f ? 1.0f : -1.0f;
    m_soft = 0.90f + 0.22f * rnd01();
    reset();
}

void HitReact::reset() {
    for (Osc3& o : m_joint) o = Osc3();
    m_shift = Osc3();
    for (int i = 0; i < 2; ++i) {
        m_knee[i] = Osc3();
        m_give[i] = Osc1();
        m_flop[i] = Osc1();
        m_flopTo[i] = 0.0f;
        m_stoop[i] = 0.0f;
        m_hand[i] = Hand();
        m_footDown[i] = true;
        m_footY[i] = 0.0f;
    }
    for (Answer& a : m_answer) a = Answer();
    m_woundN = 0;
    m_pain = 0.0f;
    m_calm = 0.0f;
    m_awake = false;
}

void HitReact::bandage() {
    m_woundN = 0;
    for (int i = 0; i < 2; ++i) { m_hand[i].wound = -1; m_flopTo[i] = 0.0f; }
    m_pain = std::min(m_pain, 0.25f);
}

BodyMode HitReact::verdict(const BodySense& s, const BodyEvent& e) const {
    if (!s.alive || !s.conscious || e.kind == BodyEventKind::Death ||
        e.kind == BodyEventKind::Faint) return BodyMode::Limp;
    float J = length(e.impulse);
    // Whatever the catalogue says a round hands over, its momentum is twice
    // its energy over its speed, and no round worth the name is slower than
    // this.
    if (e.kind == BodyEventKind::Bullet && e.energy > 0.0f) J = std::min(J, 2.0f * e.energy / 300.0f);
    const float dv = J / std::max(s.mass, 1.0f);
    // A hurt, tired or one-legged body has less left to answer with.
    const float left = 1.0f - 0.45f * s.strain - 0.30f * std::max(s.limp[0], s.limp[1]) -
                       0.25f * (1.0f - saturate(s.health * 0.01f));
    const float dvEff = dv / std::max(left, 0.25f);
    if (dvEff >= cfg.fallSpeed) return BodyMode::Fall;
    if (dvEff >= cfg.flinchSpeed) return BodyMode::Balance;
    return BodyMode::Flinch;
}

// ---------------------------------------------------------------------------
//  The blow: angular speed of every joint under it.
// ---------------------------------------------------------------------------
void HitReact::kick(const Pose& pose, Part part, const Vec3& at, const Vec3& J, float shove, float yaw) {
    const HumanRig& rig = *m_rig;
    const Quat toLocal = Quat::rotY(-yaw);
    const Vec3 Jl = rotate(toLocal, J);
    const Vec3 origin = pose.worldPos[(size_t)rig.pelvis];
    const Vec3 p = rotate(toLocal, at - origin);
    const float mk = m_phys.mass / kRefMass;

    const int arm = armOf(part), leg = legOf(part);
    for (int j = 0; j < kJ; ++j) {
        const JointRow& r = kRow[j];
        const bool on = carries(j, part);
        // The trunk under an arm or a leg that was hit gets a share straight
        // away; under a head it gets nothing until the neck pulls.
        float share = on ? 1.0f : 0.0f;
        if (!on && arm >= 0 && j <= Ribs) share = 0.45f;
        if (!on && leg >= 0 && j == Hips) share = 0.25f;
        if (!on && part == Part::Pelvis && j <= Ribs) share = 1.0f;
        if (!on && part == Part::Belly && (j == Mid || j == Ribs)) share = 1.0f;
        if (share <= 0.0f) continue;

        const Vec3 jp = rotate(toLocal, pose.worldPos[(size_t)boneOf(rig, j)] - origin);
        // The middle of what hangs from it, taken along the bone's own up.
        const Vec3 up = rotate(toLocal, rotate(pose.worldRot[(size_t)boneOf(rig, j)], Vec3(0, 1, 0)));
        const Vec3 com = jp + up * ((r.comY - r.y) * m_k);
        Vec3 L;
        if (on || arm >= 0) L = cross(p - jp, Jl) * r.hinge + cross(p - com, Jl) * (1.0f - r.hinge);
        else                L = cross(jp - com, Jl) * 0.45f;    // hit below the joint: what is above stays behind

        // Twisting goes against a much smaller inertia than tipping.
        const float Iy = r.Iy * mk * sq(m_k);
        Vec3 w(L.x / m_I[j], L.y / Iy, L.z / m_I[j]);
        w = w * (share * m_gain);
        if (j >= ElbowL) {
            // The elbow only bends one way: forearm towards the shoulder.
            const Vec3 ax = rotate(toLocal, rotate(pose.worldRot[(size_t)boneOf(rig, j)], Vec3(1, 0, 0)));
            w = Vec3(-dot(w, ax), 0.0f, 0.0f);
        }
        // What a joint can take before the ligaments do the rest.
        const float om = TWO_PI * r.hz;
        m_joint[j].dv += clampEach(w, r.lim * (om * (j >= ShoulderL ? 1.1f : 2.3f)));
    }

    if (arm >= 0) {
        // However hard a forearm is hit, the hand on the end of it does not go
        // faster than an arm that is flung.
        const Vec3 el = pose.worldPos[(size_t)rig.lowerarm[arm]];
        const float fromElbow = length(pose.worldPos[(size_t)rig.hand[arm]] - el) + 0.08f * m_k;
        const float fromShoulder = length(pose.worldPos[(size_t)rig.hand[arm]] - pose.worldPos[(size_t)rig.upperarm[arm]]);
        Osc3& sh = m_joint[ShoulderL + arm];
        Osc3& eb = m_joint[ElbowL + arm];
        const float v = length(sh.dv) * fromShoulder + std::fabs(eb.dv.x) * fromElbow;
        const float most = 6.0f * m_k;
        if (v > most) { sh.dv *= most / v; eb.dv *= most / v; }
    }

    // The hips, a little: most of a push is the solver's business.
    m_shift.dv += normalizeSafe(Vec3(Jl.x, 0.0f, Jl.z), Vec3()) * shove;
    if (leg >= 0) {
        m_knee[leg].dv += clampLength(Vec3(Jl.x, 0.0f, Jl.z) * (1.0f / (8.0f * mk)), 3.2f);
        // Nobody stands on a leg that has just been hit as hard as before.
        m_give[leg].dv += std::min(length(Jl) * 0.017f, 0.50f) * m_k;
    }
}

// ---------------------------------------------------------------------------
//  The answer. `local` is where it landed: x to the right of the middle, y the
//  bind height, z in front, all on the reference body.
// ---------------------------------------------------------------------------
void HitReact::addAnswer(const Answer& a) {
    int slot = -1;
    float oldest = -1.0f;
    for (int i = 0; i < kAnswers; ++i) {
        if (!m_answer[i].on) { slot = i; break; }
        if (m_answer[i].t > oldest) { oldest = m_answer[i].t; slot = i; }
    }
    m_answer[slot] = a;
    m_answer[slot].on = true;
    m_answer[slot].t = 0.0f;
}

void HitReact::answerPunch(Part part, const Vec3& local, const Vec3& d, float s) {
    Answer a;
    a.delay = (cfg.reflexDelay + cfg.reflexSpread * (2.0f * rnd01() - 1.0f)) / m_quick;
    a.rise = 0.12f;
    a.hold = 0.16f + 0.24f * rnd01();
    a.fall = 0.45f + 0.35f * rnd01();
    const float v = s * (0.80f + 0.40f * rnd01());
    const float side = local.x >= 0.0f ? 1.0f : -1.0f;
    const int   near = side > 0.0f ? 1 : 0;
    const bool  behind = local.z < -0.02f && d.z > 0.35f;
    const bool  flank = std::fabs(d.x) > 0.75f && std::fabs(local.x) > 0.09f;

    const auto cover = [&](int hand, Part where, float secs) {
        if (m_busy[hand] || m_hand[hand].wound >= 0) return;
        m_hand[hand].coverPart = where;
        m_hand[hand].coverT = secs;
        m_hand[hand].delay = std::max(m_hand[hand].delay, a.delay);
    };

    if (part == Part::Head) {
        // Chin down, shoulders round it, and away from where that came from.
        a.turn[Neck].x += 0.17f * v;
        a.turn[Head].x += 0.12f * v;
        a.turn[Ribs].x += 0.11f * v;
        a.turn[Mid].x  += 0.08f * v;
        a.turn[Mid].z  += -d.x * 0.11f * v;
        a.turn[Waist].z += -d.x * 0.09f * v;
        a.turn[Waist].x += d.z * 0.05f * v;
        a.turn[Neck].y += (d.x > 0.0f ? 1.0f : -1.0f) * std::fabs(d.x) * 0.14f * v;
        a.shift = Vec3(d.x, 0.0f, d.z) * (0.025f * v);
        if (s > 0.55f && rnd01() < 0.60f) cover(m_busy[near] ? 1 - near : near, Part::Head, 0.45f + 0.55f * rnd01());
    } else if (part <= Part::Chest) {
        if (behind) {
            // From behind: the hips go forward and the shoulders stay.
            a.turn[Waist].x -= 0.13f * v;
            a.turn[Mid].x   -= 0.12f * v;
            a.turn[Neck].x  -= 0.10f * v;
            a.shift = Vec3(0.0f, 0.0f, 0.045f * v);
        } else if (flank) {
            // Under the ribs from the side: fold over it, elbow down onto it.
            a.turn[Waist].z -= side * 0.20f * v;
            a.turn[Mid].z   -= side * 0.15f * v;
            a.turn[Waist].x += 0.10f * v;
            a.turn[Neck].x  += 0.10f * v;
            a.shift = Vec3(-side * 0.035f * v, 0.0f, -0.01f * v);
            a.buckle = 0.022f * v;
            if (rnd01() < 0.75f) cover(near, Part::Belly, 0.5f + 0.7f * rnd01());
        } else if (local.y < 1.27f) {
            // The stomach: everything folds round it and the air is gone.
            a.turn[Hips].x  += 0.10f * v;
            a.turn[Waist].x += 0.33f * v;
            a.turn[Mid].x   += 0.28f * v;
            a.turn[Ribs].x  += 0.17f * v;
            a.turn[Neck].x  += 0.13f * v;
            a.turn[Head].x  += 0.04f * v;
            a.shift = Vec3(0.0f, 0.0f, -0.065f * v);
            a.buckle = 0.050f * v;
            a.hold += 0.22f * v;
            const float secs = 0.55f + 0.65f * rnd01();
            cover(0, Part::Belly, secs);
            cover(1, Part::Belly, secs * (0.8f + 0.4f * rnd01()));
        } else {
            // The chest is a cage: it rocks, turns, and gets its shoulder in.
            a.turn[Ribs].x += 0.09f * v;
            a.turn[Mid].x  += 0.06f * v;
            a.turn[Neck].x += 0.09f * v;
            a.turn[Mid].y  += -side * d.z * std::min(std::fabs(local.x) * 1.6f, 0.22f) * v;
            a.shift = Vec3(0.0f, 0.0f, 0.02f * d.z * v);
        }
    } else if (armOf(part) >= 0) {
        const float as = (float)sideOf(part);
        a.turn[Ribs].z -= as * 0.07f * v;
        a.turn[Ribs].y += -as * d.z * 0.10f * v;
        a.turn[Neck].x += 0.05f * v;
    } else {
        a.buckleLeg = legOf(part);
        a.buckle = 0.055f * v;
        a.turn[Waist].x += 0.09f * v;
        a.turn[Neck].x += 0.08f * v;
    }
    addAnswer(a);
}

void HitReact::answerBullet(Part part, const Vec3& local, const Vec3& d, float s) {
    Answer a;
    a.delay = (cfg.reflexDelay * 0.85f + cfg.reflexSpread * (2.0f * rnd01() - 1.0f)) / m_quick;
    a.rise = 0.15f;
    a.hold = 0.35f + 0.35f * rnd01();
    a.fall = 0.9f + 0.7f * rnd01();
    const float v = s * (0.80f + 0.40f * rnd01());
    const float side = std::fabs(local.x) < 0.03f ? (rnd01() < 0.5f ? -1.0f : 1.0f)
                                                  : (local.x > 0.0f ? 1.0f : -1.0f);
    const bool behind = d.z > 0.35f;

    if (part == Part::Head) {
        a.turn[Neck].x += 0.22f * v;
        a.turn[Head].x += 0.12f * v;
        a.turn[Mid].x  += 0.16f * v;
        a.turn[Waist].x += 0.12f * v;
        a.turn[Waist].z += -d.x * 0.12f * v;
        a.buckle = 0.05f * v;
    } else if (part <= Part::Chest) {
        const bool high = local.y > 1.30f;
        a.turn[Hips].x  += (high ? 0.03f : 0.07f) * v;
        a.turn[Waist].x += (high ? 0.10f : 0.21f) * v;
        a.turn[Mid].x   += (high ? 0.14f : 0.19f) * v;
        a.turn[Ribs].x  += 0.12f * v;
        a.turn[Neck].x  += 0.13f * v;
        if (behind) {
            // Shot in the back: a moment of arching before the fold, which the
            // blow itself does not have the momentum to give.
            a.turn[Waist].x -= 0.24f * v;
            a.turn[Mid].x   -= 0.22f * v;
            a.turn[Neck].x  -= 0.24f * v;
        }
        a.turn[Waist].z -= side * 0.09f * v;
        a.turn[Mid].z   -= side * 0.08f * v;
        a.turn[Ribs].y  += -side * d.z * (high ? 0.16f : 0.05f) * v;
        a.shift = Vec3(0.0f, 0.0f, (behind ? 0.02f : -0.035f) * v);
        a.buckle = 0.045f * v;
    } else if (armOf(part) >= 0) {
        const float as = (float)sideOf(part);
        a.turn[Waist].x += 0.06f * v;
        a.turn[Mid].x   += 0.08f * v;
        a.turn[Ribs].z  -= as * 0.12f * v;
        a.turn[Ribs].y  += -as * d.z * 0.14f * v;
        a.turn[Neck].x  += 0.10f * v;
        a.turn[Neck].y  += as * 0.14f * v;            // a look at it
    } else {
        const float ls = (float)sideOf(part);
        const bool foot = part >= Part::FootL;
        a.buckleLeg = legOf(part);
        a.buckle = foot ? 0.055f * v : (0.035f + 0.125f * v);
        a.delay = 0.03f + 0.03f * rnd01();            // the leg goes, nobody decides it
        a.rise = 0.13f;
        a.hold = 0.06f + 0.08f * rnd01();
        a.fall = 0.55f + 0.30f * rnd01();
        a.turn[Hips].x  += 0.05f * v;
        a.turn[Waist].x += 0.15f * v;
        a.turn[Mid].x   += 0.10f * v;
        a.turn[Neck].x  += 0.10f * v;
        a.turn[Waist].z += ls * 0.10f * v;            // the weight goes to the other one
        a.shift = Vec3(-ls * 0.030f * v, 0.0f, 0.0f);
    }
    addAnswer(a);
}

// ---------------------------------------------------------------------------
void HitReact::mark(const Pose& pose, Part part, const Vec3& at, float s) {
    if (part >= Part::HandL && part <= Part::HandR) return;    // a hand is not something to hold a hand on
    const HumanRig& rig = *m_rig;
    Vec3 on, n;
    skinPoint(rig, pose, part, at, on, n);
    const size_t b = (size_t)partBone(rig, part);
    const Quat inv = conjugate(pose.worldRot[b]);

    WoundMark w;
    w.part = part;
    w.local = rotate(inv, on - pose.worldPos[b]);
    w.normal = rotate(inv, n);
    w.strength = s;
    if (isTrunk(part) && part != Part::Head && w.normal.z < -0.45f) {
        // The middle of your own back is the one place you cannot reach. What
        // people get to is the flank at the same height.
        const float sx = w.local.x >= 0.0f ? 1.0f : -1.0f;
        const float y = (rig.skel.bindWorldPos[b].y + w.local.y) / m_k;
        const Ring r = ringAt(y);
        const Vec3 q(sx * r.x * 0.93f, y, -r.back * 0.367f);
        w.local = q * m_k - rig.skel.bindWorldPos[b];
        w.normal = normalizeSafe(Vec3(q.x / sq(r.x), 0.0f, q.z / sq(r.back)), Vec3(sx, 0, 0));
    }

    int slot = m_woundN;
    if (m_woundN < kWounds) ++m_woundN;
    else {
        slot = 0;
        for (int i = 1; i < kWounds; ++i)
            if (m_wound[i].strength < m_wound[slot].strength) slot = i;
    }
    m_wound[slot] = w;
    for (Hand& h : m_hand) if (h.wound == slot) h.wound = -1;       // another hole now

    const int arm = armOf(part);
    if (arm >= 0) {
        // The arm it went through is not going to hold anything.
        m_flopTo[arm] = std::max(m_flopTo[arm], saturate(0.35f + 0.65f * s));
        m_hand[arm].wound = -1;
        m_hand[arm].coverT = 0.0f;
    }
    chooseHands();
}

// Which hand goes to which hole. The worst one gets the nearest hand that is
// free, sound, and can get there.
void HitReact::chooseHands() {
    const auto suits = [&](int hand, const WoundMark& w) -> float {
        if (m_busy[hand] || m_flopTo[hand] > 0.55f) return 0.0f;
        const float hs = hand ? 1.0f : -1.0f;
        const int arm = armOf(w.part);
        if (arm == hand) return 0.0f;
        if (arm >= 0) return 1.0f;
        const float x = w.local.x / m_k;
        const float bindY = (m_rig->skel.bindWorldPos[(size_t)partBone(*m_rig, w.part)].y + w.local.y) / m_k;
        if (w.part >= Part::ShinL) return 0.0f;                 // not while standing
        if (w.part >= Part::ThighL)
            return (sideOf(w.part) > 0) == (hand == 1) && bindY > 0.775f && w.normal.z > -0.3f ? 1.0f : 0.0f;
        if (w.part == Part::Head) return 0.8f + 0.2f * hs * signf(x);
        // High on the chest the same-side hand cannot get its palm in: across.
        const float across = invlerp(1.28f, 1.38f, bindY);
        const float same = hs * clampf(x / 0.08f, -1.0f, 1.0f);
        return 0.70f + 0.25f * lerpf(same, -same, across) + 0.04f * hs * m_handed;
    };
    int order[kWounds];
    for (int i = 0; i < m_woundN; ++i) order[i] = i;
    for (int i = 0; i < m_woundN; ++i)
        for (int k = i + 1; k < m_woundN; ++k)
            if (m_wound[order[k]].strength > m_wound[order[i]].strength) std::swap(order[i], order[k]);

    int want[2] = { -1, -1 };
    for (int i = 0; i < m_woundN; ++i) {
        const WoundMark& w = m_wound[order[i]];
        if (w.age > cfg.holdTime) continue;
        const float l = want[0] < 0 ? suits(0, w) : 0.0f;
        const float r = want[1] < 0 ? suits(1, w) : 0.0f;
        if (l <= 0.0f && r <= 0.0f) continue;
        want[r > l ? 1 : 0] = order[i];
    }
    for (int h = 0; h < 2; ++h) {
        if (m_hand[h].wound == want[h]) continue;
        m_hand[h].wound = want[h];
        if (want[h] < 0) continue;
        m_hand[h].coverT = 0.0f;
        m_hand[h].delay = cfg.handDelay * (0.7f + 0.6f * rnd01()) / m_quick;
    }
}

void HitReact::hit(const Pose& pose, const BodyEvent& e) {
    if (!m_rig) return;
    const HumanRig& rig = *m_rig;
    const Part part = e.part < Part::Count ? e.part : Part::Chest;
    const float yaw = quatYawOf(pose.worldRot[(size_t)rig.root]);
    const Vec3 dir = normalizeSafe(e.impulse, rotate(Quat::rotY(yaw), Vec3(0, 0, -1)));

    // The point on the skin: carried on along the blow until it is inside.
    Vec3 at = e.point;
    {
        float best = 1.0e9f;
        for (int i = 0; i < 70; ++i) {
            const Vec3 p = e.point + dir * (-0.12f + 0.012f * (float)i);
            const float o = outside(rig, pose, part, p);
            if (o < best) { best = o; at = p; }
            if (o <= 0.0f) break;
        }
    }
    Vec3 on, n;
    skinPoint(rig, pose, part, at, on, n);

    const Vec3 bind = toBind(rig, pose, partBone(rig, part), on);
    const Vec3 dl = rotate(Quat::rotY(-yaw), dir);

    if (e.kind == BodyEventKind::Bullet || (e.kind == BodyEventKind::Blast && e.energy > 0.0f)) {
        const float E = std::max(e.energy, 40.0f);
        float s = 1.0f - std::exp(-std::pow(E / 900.0f, 0.70f));
        // A burst adds up, but the second round finds muscles already braced.
        s = saturate(s * (1.0f - 0.25f * m_pain)) * m_gain;
        // The push it really has, and the jerk of the muscle it went through.
        // What a jerk can do goes with the muscle: a forearm has a tenth of
        // what a thigh has.
        const float real = std::min(length(e.impulse), 2.0f * E / 300.0f) * (armOf(part) >= 0 ? 0.4f : 1.0f);
        const float meat = part <= Part::Chest ? 1.0f
                         : part == Part::Head ? 0.55f
                         : part < Part::ForearmL ? 0.42f
                         : part < Part::ThighL ? 0.13f : 0.80f;
        kick(pose, part, on, dir * (real + (14.0f + 28.0f * s) * meat),
             part <= Part::Chest ? 0.20f + 0.12f * s : 0.04f, yaw);
        answerBullet(part, bind, dl, s);
        mark(pose, part, on, s);
        m_pain = 1.0f - (1.0f - m_pain) * (1.0f - 0.60f * s);
    } else {
        const float J = length(e.impulse);
        const float s = saturate(1.0f - std::exp(-J / (46.0f * std::max(m_phys.stability(), 0.4f)))) * m_gain;
        kick(pose, part, on, dir * (J * cfg.punchShare),
             J * cfg.punchShare * (part <= Part::Chest ? 1.05f : 0.55f) / std::max(m_phys.mass, 1.0f), yaw);
        answerPunch(part, bind, dl, s);
        m_pain = 1.0f - (1.0f - m_pain) * (1.0f - 0.22f * s);
    }
    m_calm = 0.0f;
    m_awake = true;
}

// ---------------------------------------------------------------------------
//  Springs
// ---------------------------------------------------------------------------
void HitReact::step(float h, const Vec3* target, const Vec3& shift, const float* give) {
    Vec3 pull[kJ];                      // the muscle's own acceleration
    for (int j = 0; j < kJ; ++j) {
        const float w = TWO_PI * kRow[j].hz * m_soft;
        pull[j] = (target[j] - m_joint[j].v) * (w * w) - m_joint[j].dv * (2.0f * kRow[j].zeta * w);
    }
    Vec3 acc[kJ];
    for (int j = 0; j < kJ; ++j) acc[j] = pull[j];
    // What a muscle does to the head it does to the shoulders the other way.
    for (int j = kJ - 1; j > 0; --j) {
        if (j >= ElbowL) continue;      // the elbow's own axis, not the yaw frame
        const int p = kRow[j].parent;
        const float rx = kRow[j].I / kRow[p].I, ry = kRow[j].Iy / kRow[p].Iy;
        acc[p] -= Vec3(pull[j].x * rx, pull[j].y * ry, pull[j].z * rx) * kCouple;
    }
    // ... and whatever hangs from a thing that is jerked is left behind.
    for (int j = 1; j < kJ; ++j) {
        if (kRow[j].lag <= 0.0f || j >= ElbowL) continue;
        acc[j] -= acc[kRow[j].parent] * kRow[j].lag;
    }
    for (int j = 0; j < kJ; ++j) {
        m_joint[j].dv += acc[j] * h;
        m_joint[j].v  += m_joint[j].dv * h;
    }
    const auto pullTo = [h](Osc3& o, const Vec3& t, float hz, float z) {
        const float w = TWO_PI * hz;
        o.dv += ((t - o.v) * (w * w) - o.dv * (2.0f * z * w)) * h;
        o.v += o.dv * h;
    };
    const auto pullTo1 = [h](Osc1& o, float t, float hz, float z) {
        const float w = TWO_PI * hz;
        o.dv += ((t - o.v) * (w * w) - o.dv * (2.0f * z * w)) * h;
        o.v += o.dv * h;
    };
    pullTo(m_shift, shift, 2.2f, 0.75f);
    for (int i = 0; i < 2; ++i) {
        pullTo(m_knee[i], Vec3(), 3.6f, 0.60f);
        pullTo1(m_give[i], give[i], 3.4f, 0.80f);
        pullTo1(m_flop[i], m_flopTo[i], 2.6f, 0.90f);
    }
}

// ---------------------------------------------------------------------------
//  The layer
// ---------------------------------------------------------------------------
void HitReact::layer(float dt, Pose& pose) {
    if (!m_rig) return;
    if (!m_awake) return;
    dt = clampf(dt, 1.0f / 1000.0f, 1.0f / 12.0f);
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float yaw = quatYawOf(pose.worldRot[(size_t)rig.root]);
    const Quat Qy = Quat::rotY(yaw), Qi = Quat::rotY(-yaw);

    // ---- where the gait put the feet; they stay there ----------------------
    Vec3 ankle[2], knee[2];
    Quat foot[2];
    bool landed[2] = { false, false };
    const float low = std::min(pose.worldPos[(size_t)rig.foot[0]].y, pose.worldPos[(size_t)rig.foot[1]].y);
    m_ground = low - rig.ankleHeight;
    for (int i = 0; i < 2; ++i) {
        ankle[i] = pose.worldPos[(size_t)rig.foot[i]];
        knee[i] = pose.worldPos[(size_t)rig.calf[i]];
        foot[i] = pose.worldRot[(size_t)rig.foot[i]];
        const bool down = std::min(ankle[i].y - rig.ankleHeight,
                                   pose.worldPos[(size_t)rig.toe[i]].y - 0.025f * m_k) < m_ground + 0.025f * m_k;
        landed[i] = down && !m_footDown[i];
        m_footDown[i] = down;
        m_footY[i] = ankle[i].y;
    }

    // ---- the answers, and the way a hurt person carries themselves ---------
    Vec3 target[kJ];
    Vec3 shift;
    float give[2] = { 0, 0 };
    bool busy = false;
    for (Answer& a : m_answer) {
        if (!a.on) continue;
        // A knee can only give way under somebody's weight: a leg that was
        // shot in the air goes when it lands.
        const bool waiting = a.buckleLeg >= 0 && a.t <= a.delay && !m_footDown[a.buckleLeg] && a.t < 0.45f;
        if (!waiting || a.t + dt < a.delay) a.t += dt;
        const float u = a.t - a.delay;
        const float up = ease(u / a.rise);
        const float dn = 1.0f - ease((u - a.rise - a.hold) / a.fall);
        const float w = u <= 0.0f ? 0.0f : up * dn;
        if (u > a.rise + a.hold + a.fall) { a.on = false; continue; }
        busy = true;
        for (int j = 0; j < kJ; ++j) target[j] += a.turn[j] * w;
        shift += a.shift * (w * m_k);
        if (a.buckleLeg >= 0) give[a.buckleLeg] += a.buckle * w * m_k;
        else { give[0] += a.buckle * w * m_k; give[1] += a.buckle * w * m_k; }
    }
    Vec3 pose0[kJ];
    for (int i = 0; i < m_woundN; ++i) {
        WoundMark& w = m_wound[i];
        w.age += dt;
        // It hurts for as long as nobody has looked at it, a little less each
        // minute.
        const float s = w.strength * (0.45f + 0.55f * std::exp(-w.age / 14.0f)) * ease(w.age / 0.6f);
        const float x = w.local.x / m_k;
        const float side = clampf(x / 0.06f, -1.0f, 1.0f);
        if (w.part <= Part::Chest) {
            pose0[Waist].x += 0.13f * s;
            pose0[Mid].x   += 0.11f * s;
            pose0[Ribs].x  += 0.07f * s;
            pose0[Neck].x  += 0.05f * s;
            pose0[Waist].z -= side * 0.085f * s;
            pose0[Mid].z   -= side * 0.065f * s;
            pose0[Neck].z  += side * 0.05f * s;
        } else if (w.part == Part::Head) {
            pose0[Neck].x += 0.14f * s;
            pose0[Mid].x  += 0.08f * s;
        } else if (armOf(w.part) >= 0) {
            const float as = (float)sideOf(w.part);
            pose0[Ribs].z -= as * 0.055f * s;
            pose0[Mid].x  += 0.05f * s;
            pose0[Neck].x += 0.05f * s;
        } else {
            const float ls = (float)sideOf(w.part);
            const bool held = m_hand[0].wound == i || m_hand[1].wound == i;
            pose0[Waist].x += (held ? 0.24f : 0.10f) * s;
            pose0[Mid].x   += (held ? 0.16f : 0.07f) * s;
            pose0[Waist].z -= ls * (held ? 0.10f : -0.05f) * s;
            pose0[Neck].x  -= (held ? 0.10f : 0.0f) * s;      // still looking where they go
        }
        if (w.part >= Part::ThighL && landed[legOf(w.part)]) {
            // Every step on it: the knee dips and the face says so.
            m_give[legOf(w.part)].dv += 0.55f * s * m_k;
            m_joint[Neck].dv.x += 0.9f * s;
        } else if (w.part <= Part::Chest && (landed[0] || landed[1])) {
            m_joint[Waist].dv.x += 0.40f * s;
            m_joint[Neck].dv.x += 0.50f * s;
        }
    }
    if (m_woundN > 0) {
        // Four holes do not fold a body four times over.
        const Vec3 cap(0.30f, 0.20f, 0.16f);
        for (int j = 0; j < kJ; ++j) target[j] += clampEach(pose0[j], cap);
    }
    // The back bends for a hand that cannot quite get there.
    for (int i = 0; i < 2; ++i) {
        const float need = m_hand[i].need / m_k;
        const float bent = clampf(m_stoop[i] + need * 6.0f, 0.0f, 0.62f);
        // Down at once, up slowly: the next stride would only ask for it again.
        m_stoop[i] = need > 0.002f ? damp(m_stoop[i], bent, 15.0f, dt) : damp(m_stoop[i], 0.0f, 0.35f, dt);
        target[Waist].x += 0.55f * m_stoop[i];
        target[Mid].x   += 0.40f * m_stoop[i];
        target[Waist].z -= (i ? 1.0f : -1.0f) * 0.22f * m_stoop[i];
        target[Neck].x  -= 0.40f * m_stoop[i];
    }
    for (int j = 0; j < kJ; ++j) target[j] = clampEach(target[j], kRow[j].lim);

    // ---- integrate ---------------------------------------------------------
    const int n = std::max(1, (int)std::ceil(dt / kStep - 1.0e-4f));
    for (int i = 0; i < n; ++i) step(dt / (float)n, target, shift, give);

    // ---- write it: hips ----------------------------------------------------
    const float gL = std::max(m_give[0].v, 0.0f), gR = std::max(m_give[1].v, 0.0f);
    const float drop = 0.72f * std::max(gL, gR) + 0.28f * std::min(gL, gR);
    const float roll = clampf(-(gR - gL) / m_k * 1.05f, -0.17f, 0.17f);
    const Vec3 sh = clampLength(m_shift.v, 0.13f * m_k);
    const Vec3 hipTurn = clampEach(m_joint[Hips].v, kRow[Hips].lim) + Vec3(0, 0, roll);
    const float moved = length(sh) + drop + length(hipTurn) + length(m_knee[0].v) + length(m_knee[1].v);

    const size_t pel = (size_t)rig.pelvis;
    {
        const Quat rootInv = conjugate(pose.worldRot[(size_t)rig.root]);
        pose.localPos[pel] += rotate(rootInv, rotate(Qy, sh) - Vec3(0, drop, 0));
        const Quat D = rootInv * Qy * turnOf(hipTurn) * Qi * pose.worldRot[(size_t)rig.root];
        pose.localRot[pel] = normalize(D * pose.localRot[pel]);
    }
    // ---- the spine and the neck -------------------------------------------
    int parentBone = rig.pelvis;
    Quat parentW = pose.worldRot[(size_t)rig.root] * pose.localRot[pel];
    for (int j = Waist; j <= Head; ++j) {
        const int b = boneOf(rig, j);
        const Quat D = Qy * turnOf(clampEach(m_joint[j].v, kRow[j].lim)) * Qi;
        pose.localRot[(size_t)b] = normalize(conjugate(parentW) * D * parentW * pose.localRot[(size_t)b]);
        parentW = parentW * pose.localRot[(size_t)b];
        parentBone = b;
    }
    (void)parentBone;
    pose.computeWorld(sk);
    // ---- the arms ----------------------------------------------------------
    for (int i = 0; i < 2; ++i) {
        const size_t ua = (size_t)rig.upperarm[i], la = (size_t)rig.lowerarm[i];
        const Quat pw = pose.worldRot[(size_t)rig.clav[i]];
        const Vec3 v = clampEach(m_joint[ShoulderL + i].v, kRow[ShoulderL + i].lim);
        pose.localRot[ua] = normalize(conjugate(pw) * Qy * turnOf(v) * Qi * pw * pose.localRot[ua]);

        const float flop = saturate(m_flop[i].v);
        if (flop > 1.0e-3f) {
            // Hanging: straight down from wherever the shoulder is, a little
            // behind the body it is swinging from, elbow not quite open.
            const float s = i ? 1.0f : -1.0f;
            const Vec3 lag = m_shift.dv * -0.05f - m_joint[Ribs].dv * 0.012f;
            const Vec3 downL = normalize(Vec3(s * 0.06f + lag.x, -1.0f, 0.02f + lag.z));
            const Quat hang = boneLook(rotate(Qy, downL), rotate(Qy, normalize(Vec3(-s * 0.55f, 0.0f, 1.0f))));
            pose.localRot[ua] = slerp(pose.localRot[ua], conjugate(pw) * hang, flop * 0.92f);
            pose.localRot[la] = slerp(pose.localRot[la], Quat::rotX(-0.16f), flop * 0.90f);
            pose.localRot[(size_t)rig.hand[i]] = slerp(pose.localRot[(size_t)rig.hand[i]], Quat::rotX(-0.10f), flop * 0.8f);
        }
        const float flex = clampf(m_joint[ElbowL + i].v.x, -1.3f, 1.3f);
        if (std::fabs(flex) > 1.0e-4f) {
            const Quat q = pose.localRot[la];
            const float cur = -2.0f * std::atan2(q.x, q.w);
            const float to = clampf(cur + flex, std::min(cur, 0.04f), 2.45f);
            pose.localRot[la] = normalize(q * Quat::rotX(-(to - cur)));
        }
    }
    pose.computeWorld(sk);
    if (moved > 1.0e-4f) legs(pose, ankle, foot, knee);
    hands(dt, pose);
    pose.computeWorld(sk);

    // ---- is it over? -------------------------------------------------------
    m_pain = damp(m_pain, m_woundN > 0 ? 0.35f : 0.0f, 0.22f, dt);
    float stir = moved + std::fabs(m_give[0].dv) + std::fabs(m_give[1].dv) + length(m_shift.dv);
    for (int j = 0; j < kJ; ++j) stir += length(m_joint[j].v) + 0.1f * length(m_joint[j].dv);
    for (int i = 0; i < 2; ++i)
        stir += m_hand[i].w + std::max(m_hand[i].coverT, 0.0f) + m_flop[i].v + m_flopTo[i];
    m_calm = (busy || m_woundN > 0 || stir > 0.004f) ? 0.0f : m_calm + dt;
    if (m_calm > 0.10f) {
        for (Osc3& o : m_joint) o = Osc3();
        m_shift = Osc3();
        m_awake = false;
    }
    m_last = pose;
}

// The legs again, under hips that moved. Same reach the gait allows itself, so
// a leg it had straight is not pulled off the ground here.
void HitReact::legs(Pose& pose, const Vec3* ankle, const Quat* foot, const Vec3* knee) const {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float L1 = rig.thighLen, L2 = rig.calfLen;
    const float reach = (L1 + L2) * 0.9985f;
    const float yaw = quatYawOf(pose.worldRot[(size_t)rig.root]);
    const Quat Qy = Quat::rotY(yaw);

    // Hips that went up or sideways out of a leg's reach come down for it.
    float down = 0.0f;
    for (int i = 0; i < 2; ++i) {
        const Vec3 d = ankle[i] - pose.worldPos[(size_t)rig.thigh[i]];
        const float flat = lengthXZ(d);
        const float can = std::sqrt(std::max(sq(reach) - sq(flat), sq(0.2f)));
        down = std::max(down, -d.y - can);
    }
    if (down > 0.0f) {
        const Quat rootInv = conjugate(pose.worldRot[(size_t)rig.root]);
        pose.localPos[(size_t)rig.pelvis] += rotate(rootInv, Vec3(0, -down, 0));
        pose.computeWorld(sk);
    }
    for (int i = 0; i < 2; ++i) {
        const Vec3 hip = pose.worldPos[(size_t)rig.thigh[i]];
        const Vec3 kick = rotate(Qy, clampLength(m_knee[i].v, 0.14f * m_k));
        Vec3 target = ankle[i];
        if (!m_footDown[i]) target += kick;         // in the air the whole shin goes
        const Vec3 toT = target - hip;
        const float d = clampf(length(toT), 0.12f, reach);
        const Vec3 u = normalizeSafe(toT, Vec3(0, -1, 0));
        // The knee keeps the side the gait gave it, plus what the blow did.
        const Vec3 fwd = rotate(Qy, Vec3(0, 0, 1));
        Vec3 v = knee[i] - (hip + ankle[i]) * 0.5f;
        v = normalizeSafe(projectOnPlane(v, u), fwd) + projectOnPlane(fwd, u) * 0.10f + projectOnPlane(kick, u) * (3.2f / m_k);
        v = normalizeSafe(projectOnPlane(v, u), fwd);
        const float cosA = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
        const float sinA = std::sqrt(std::max(0.0f, 1.0f - cosA * cosA));
        const Vec3 kn = hip + u * (L1 * cosA) + v * (L1 * sinA);
        pose.setWorldRot(sk, rig.thigh[i], boneLook(normalizeSafe(kn - hip, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.calf[i], boneLook(normalizeSafe(hip + u * d - kn, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.foot[i], foot[i]);
    }
    pose.computeWorld(sk);
}

// ---------------------------------------------------------------------------
//  Hands
// ---------------------------------------------------------------------------
void HitReact::woundAt(const Pose& pose, int i, Vec3& at, Vec3& normal) const {
    const WoundMark& w = m_wound[i];
    const size_t b = (size_t)partBone(*m_rig, w.part);
    at = pose.worldPos[b] + rotate(pose.worldRot[b], w.local);
    normal = rotate(pose.worldRot[b], w.normal);
}

// Puts a palm on a point of the skin. The hand lies along the surface with the
// fingers going the way the forearm brings them.
void HitReact::handOnto(Pose& pose, int hand, const Vec3& at, const Vec3& n, float w, float dt) {
    const HumanRig& rig = *m_rig;
    Hand& h = m_hand[hand];
    const Skeleton& sk = rig.skel;
    const float s = hand ? 1.0f : -1.0f;
    const Quat body = pose.worldRot[(size_t)rig.chest];
    const Vec3 right = rotate(body, Vec3(1, 0, 0));
    const Vec3 up = rotate(body, Vec3(0, 1, 0));
    const Vec3 fwd = rotate(body, Vec3(0, 0, 1));
    const Vec3 shoulder = pose.worldPos[(size_t)rig.upperarm[hand]];
    const float palm = 0.068f * m_k;

    const float cross01 = saturate(-dot(at - shoulder, right) * s / (0.20f * m_k));   // reaching over to the other side
    const float high = saturate((dot(at - shoulder, up) + 0.10f * m_k) / (0.18f * m_k));
    Vec3 pole = right * (s * lerpf(0.46f, 0.80f, cross01)) - fwd * lerpf(0.86f, -0.10f, cross01) - up * lerpf(0.24f, 0.65f, cross01);
    pole = lerp(pole, right * (s * 0.55f) + fwd * 0.25f - up * 0.70f, high);

    // The shoulder comes round with a reach across.
    const float shove = w * (0.05f + 0.26f * cross01);
    const Quat clav = Quat::rotY(-s * shove);
    pose.localRot[(size_t)rig.clav[hand]] = normalize(pose.localRot[(size_t)rig.clav[hand]] * clav);
    pose.computeWorld(sk);

    // The path starts where the hand is and arrives square to the skin.
    const Vec3 palmNow = (pose.worldPos[(size_t)rig.hand[hand]] * 0.52f + pose.worldPos[(size_t)rig.handEnd[hand]] * 0.48f);
    const float e = ease(w);
    const Vec3 seat = at + n * (0.020f * m_k);
    const Vec3 goal = lerp(palmNow, seat, e) + (n * 0.6f + fwd * 0.4f) * (0.10f * m_k * std::sin(PI * e));

    const float L1 = sk.boneLength(rig.lowerarm[hand]), L2 = sk.boneLength(rig.hand[hand]);
    const size_t ua = (size_t)rig.upperarm[hand], la = (size_t)rig.lowerarm[hand], ha = (size_t)rig.hand[hand];
    const Quat was[3] = { pose.localRot[ua], pose.localRot[la], pose.localRot[ha] };
    // Solved as if the hand were all the way there, then blended in: the elbow
    // must not change its mind on the way.
    Vec3 fingers = -up;
    for (int it = 0; it < 3; ++it) {
        const Vec3 from = it == 0 ? shoulder + pole * (0.24f * m_k) : pose.worldPos[la];
        const Vec3 along = goal - from;
        fingers = normalizeSafe(projectOnPlane(along, n), normalizeSafe(projectOnPlane(-up, n), fwd));
        // A wrist bends back about a radian, not two.
        const Vec3 line = normalizeSafe(along, fingers);
        const float bend = std::acos(clampf(dot(fingers, line), -1.0f, 1.0f));
        if (bend > 1.05f) fingers = normalizeSafe(lerp(line, fingers, 1.05f / bend), fingers);
        if (it == 0 && lengthSq(h.fingers) > 0.5f) fingers = normalizeSafe(rotate(body, h.fingers), fingers);
        const Vec3 wrist = goal - fingers * palm;
        solveTwoBoneIK(pose, sk, rig.upperarm[hand], rig.lowerarm[hand], wrist, pole, L1, L2, 1.0f);
        pose.computeWorld(sk);
    }
    // They turn on the wound, they do not flip.
    const Vec3 want = rotate(conjugate(body), fingers);
    h.fingers = lengthSq(h.fingers) > 0.5f ? normalizeSafe(dampV(h.fingers, want, 14.0f, dt), want) : want;
    fingers = rotate(body, h.fingers);
    const Vec3 wrist = goal - fingers * palm;
    solveTwoBoneIK(pose, sk, rig.upperarm[hand], rig.lowerarm[hand], wrist, pole, L1, L2, 1.0f);
    {
        // The solver turns a bone's front to the pole, which for a knee is the
        // way it bends and for an elbow is the way it does not: the upper arm
        // comes out half a turn round its own axis and the sleeve with it.
        const Quat half = Quat::rotY(PI);
        pose.localRot[ua] = normalize(pose.localRot[ua] * half);
        pose.localRot[la] = normalize(conjugate(half) * pose.localRot[la] * half);
        pose.computeWorld(sk);
    }
    // Asked for the whole way from the start, so that the back is already
    // bending while the hand is still travelling.
    h.need = std::max(0.0f, length(seat - fingers * palm - shoulder) - (L1 + L2) * 0.985f);

    const Vec3 by = -fingers;
    // The palm of the left hand looks along its own +X, of the right one -X.
    const Vec3 bx = normalizeSafe(projectOnPlane(n * s, by), right);
    const Vec3 bz = cross(bx, by);
    pose.localRot[ha] = conjugate(pose.worldRot[la]) * quatFromBasis(bx, by, bz);
    const float blend = ease(w * 2.2f);
    pose.localRot[ua] = slerp(was[0], pose.localRot[ua], blend);
    pose.localRot[la] = slerp(was[1], pose.localRot[la], blend);
    pose.localRot[ha] = slerp(was[2], pose.localRot[ha], blend);
    pose.computeWorld(sk);
}

void HitReact::hands(float dt, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const auto world = [&](Part p, const Vec3& local) {
        const size_t b = (size_t)partBone(rig, p);
        return pose.worldPos[b] + rotate(pose.worldRot[b], local);
    };
    for (int i = 0; i < 2; ++i) {
        Hand& h = m_hand[i];
        if (h.wound >= 0 && (m_busy[i] || m_wound[h.wound].age > cfg.holdTime)) h.wound = -1;
        if (m_busy[i]) h.coverT = 0.0f;
        h.delay = std::max(0.0f, h.delay - dt);

        // ---- where it would like to be -------------------------------------
        int id = -1;
        Part part = Part::Belly;
        Vec3 local, normal;
        if (h.delay <= 0.0f && h.wound >= 0) {
            const WoundMark& w = m_wound[h.wound];
            id = h.wound; part = w.part; local = w.local; normal = w.normal;
        } else if (h.delay <= 0.0f && h.coverT > 0.0f) {
            // Over the place it hurts, from the side this hand lives on.
            h.coverT -= dt;
            const float s = i ? 1.0f : -1.0f;
            part = h.coverPart;
            id = 100 + (int)part;
            const Vec3 bindP = part == Part::Head ? Vec3(s * 0.055f, 1.655f, 0.075f)
                                                  : Vec3(s * 0.045f, 1.135f + s * m_handed * 0.028f, 0.115f);
            const size_t b = (size_t)partBone(rig, part);
            Vec3 at, n;
            skinPoint(rig, pose, part, world(part, bindP * m_k - rig.skel.bindWorldPos[b]), at, n);
            local = rotate(conjugate(pose.worldRot[b]), at - pose.worldPos[b]);
            normal = rotate(conjugate(pose.worldRot[b]), n);
        }
        const Quat body = pose.worldRot[(size_t)rig.chest];
        const float rate = dt / (cfg.handTime / m_quick);
        h.slide = std::max(0.0f, h.slide - rate * 1.2f);
        if (id >= 0 && id != h.id) {
            if (h.w > 0.02f) {
                const Vec3 was = world(h.part, h.local) + rotate(body, h.off) * ease(h.slide);
                h.off = rotate(conjugate(body), was - world(part, local));
                h.slide = 1.0f;
            } else {
                h.slide = 0.0f;
            }
            h.id = id; h.part = part; h.local = local; h.normal = normal;
        }
        h.w = clampf(h.w + (id >= 0 ? rate * (id >= 100 ? 1.6f : 1.0f) : -rate * 0.6f), 0.0f, 1.0f);
        if (h.w <= 0.0f) { h.id = -1; h.fingers = Vec3(); h.need = 0.0f; continue; }

        const Vec3 at = world(h.part, h.local) + rotate(body, h.off) * ease(h.slide);
        handOnto(pose, i, at, rotate(pose.worldRot[(size_t)partBone(rig, h.part)], h.normal), h.w, dt);
    }
}

// ---------------------------------------------------------------------------
//  For the others
// ---------------------------------------------------------------------------
float HitReact::limp() const {
    float w = 0.0f;
    for (int i = 0; i < m_woundN; ++i)
        if (m_wound[i].part >= Part::ThighL) w = std::max(w, m_wound[i].strength * (m_wound[i].part >= Part::FootL ? 0.6f : 1.0f));
    return saturate(w * 1.05f);
}

int HitReact::limpSide() const {
    float w[2] = { 0, 0 };
    for (int i = 0; i < m_woundN; ++i) {
        const int l = legOf(m_wound[i].part);
        if (l >= 0) w[l] = std::max(w[l], m_wound[i].strength);
    }
    if (w[0] <= 0.0f && w[1] <= 0.0f) return -1;
    if (w[0] > 0.0f && w[1] > 0.0f && std::fabs(w[0] - w[1]) < 0.15f) return -1;
    return w[1] > w[0] ? 1 : 0;
}

float HitReact::speedMul() const {
    float m = 1.0f;
    for (int i = 0; i < m_woundN; ++i) {
        const WoundMark& w = m_wound[i];
        const float c = w.part >= Part::ThighL ? 0.55f : (w.part <= Part::Head ? 0.34f : 0.14f);
        m *= 1.0f - c * saturate(w.strength);
    }
    return clampf(m, 0.30f, 1.0f);
}

void HitReact::dress(const BodySense& s, BodyGoal& goal, float weight) const {
    if (!m_rig || weight <= 0.0f) return;
    for (int i = 0; i < 2; ++i) {
        const int k = m_hand[i].wound;
        if (k < 0) continue;
        const WoundMark& w = m_wound[k];
        // The sense knows the middle of a part, the wound its bone.
        const Vec3 mid = m_mid[(int)w.part];
        const PartSense& p = s.at(w.part);
        const Vec3 n = rotate(p.rot, w.normal);
        LimbReach& r = goal.limb((Limb)i);
        r.weight = weight;
        r.at = p.pos + rotate(p.rot, w.local - mid) + n * (0.020f * m_k);
        r.normal = n;
        r.grip = 0.0f;
    }
}

// ---------------------------------------------------------------------------
void HitReact::begin(const BodySense& s, const BodyEvent& why) {
    (void)s;
    if (!m_rig) return;
    if (m_last.worldPos.empty()) {
        m_last.init(m_rig->skel);
        m_last.computeWorld(m_rig->skel);
    }
    hit(m_last, why);
}

BodyMode HitReact::update(const BodySense& s, float dt, BodyGoal& goal) {
    (void)dt;
    if (!m_rig || m_last.localRot.empty()) return BodyMode::Animated;
    goal.pose = m_last;
    goal.path = 1.0f;
    if (!s.alive || !s.conscious) return BodyMode::Limp;
    return m_awake ? BodyMode::Flinch : BodyMode::Animated;
}

} // namespace pm
