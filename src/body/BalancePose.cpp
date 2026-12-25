// =============================================================================
//  BalancePose.cpp - see BalancePose.h.
// =============================================================================
#include "BalancePose.h"
#include "Probe.h"
#include "../phys/Static.h"

namespace pm {

namespace {

constexpr float kToeOut = 0.12f;             // LocoConfig::toeOutAngle

float sideSign(int side) { return side == 0 ? -1.0f : 1.0f; }

Vec3 logQ(Quat q) {
    if (q.w < 0.0f) q = Quat(-q.x, -q.y, -q.z, -q.w);
    const Vec3 v(q.x, q.y, q.z);
    const float s = length(v);
    if (s < 1.0e-7f) return v * 2.0f;
    return v * (2.0f * std::atan2(s, q.w) / s);
}

Quat expQ(const Vec3& r) {
    const float a = length(r);
    if (a < 1.0e-7f) return normalize(Quat(r.x * 0.5f, r.y * 0.5f, r.z * 0.5f, 1.0f));
    const float s = std::sin(a * 0.5f) / a;
    return Quat(r.x * s, r.y * s, r.z * s, std::cos(a * 0.5f));
}

} // namespace

// ---------------------------------------------------------------------------
//  Springs
// ---------------------------------------------------------------------------
void springTo(Spring1& s, float target, float hz, float dt) {
    const float w = TWO_PI * hz;
    const float x = s.value - target;
    const float c = (s.vel + w * x) * dt;
    const float e = std::exp(-w * dt);
    s.value = target + (x + c) * e;
    s.vel = (s.vel - w * c) * e;
}

void springTo(Spring3& s, const Vec3& target, float hz, float dt) {
    const float w = TWO_PI * hz;
    const Vec3 x = s.value - target;
    const Vec3 c = (s.vel + x * w) * dt;
    const float e = std::exp(-w * dt);
    s.value = target + (x + c) * e;
    s.vel = (s.vel - c * w) * e;
}

void springTo(SpringQ& s, const Quat& target, float hz, float dt) {
    const float w = TWO_PI * hz;
    const Vec3 x = logQ(s.value * conjugate(target));
    const Vec3 c = (s.vel + x * w) * dt;
    const float e = std::exp(-w * dt);
    s.value = normalize(expQ((x + c) * e) * target);
    s.vel = (s.vel - c * w) * e;
}

// ---------------------------------------------------------------------------
//  A pose from the parts
// ---------------------------------------------------------------------------
void poseFromSense(const HumanRig& r, const BodySense& s, Pose& out) {
    const Skeleton& sk = r.skel;
    if ((int)out.localRot.size() != sk.count()) out.init(sk);
    out.resetToBind(sk);

    std::vector<Quat>& W = out.worldRot;
    const Quat root = Quat::rotY(s.yaw);
    const Quat pel = s.at(Part::Pelvis).rot, bel = s.at(Part::Belly).rot;
    const Quat che = s.at(Part::Chest).rot, hea = s.at(Part::Head).rot;
    W[(size_t)r.root] = root;
    W[(size_t)r.pelvis] = pel;
    W[(size_t)r.spine1] = bel;
    W[(size_t)r.spine2] = slerp(bel, che, 0.5f);
    W[(size_t)r.chest] = che;
    W[(size_t)r.neck] = slerp(che, hea, 0.5f);
    W[(size_t)r.head] = W[(size_t)r.headEnd] = hea;
    for (int i = 0; i < 2; ++i) {
        W[(size_t)r.clav[i]] = che;
        W[(size_t)r.upperarm[i]] = s.at(sided(Part::UpperArmL, i)).rot;
        W[(size_t)r.lowerarm[i]] = s.at(sided(Part::ForearmL, i)).rot;
        W[(size_t)r.hand[i]] = W[(size_t)r.handEnd[i]] = s.at(sided(Part::HandL, i)).rot;
        W[(size_t)r.thigh[i]] = s.at(sided(Part::ThighL, i)).rot;
        W[(size_t)r.calf[i]] = s.at(sided(Part::ShinL, i)).rot;
        W[(size_t)r.foot[i]] = W[(size_t)r.toe[i]] = s.at(sided(Part::FootL, i)).rot;
    }
    const Vec3 hips = s.at(Part::Pelvis).pos;
    out.localPos[(size_t)r.root] = Vec3(hips.x, s.groundY, hips.z);
    out.localRot[(size_t)r.root] = root;
    for (int b = 0; b < sk.count(); ++b) {
        const int p = sk.bones[(size_t)b].parent;
        if (p < 0 || !sk.bones[(size_t)b].isDeform()) continue;
        out.localRot[(size_t)b] = normalize(conjugate(W[(size_t)p]) * W[(size_t)b]);
    }
    out.localPos[(size_t)r.pelvis] = rotate(conjugate(root), hips - out.localPos[(size_t)r.root]);
    out.computeWorld(sk);
}

float floorUnder(const BodySense& s, const Vec3& p, float from) {
    if (s.world) {
        // The ray walks in steps of 2 cm and stops at the first one inside; a
        // sole wants to know to the millimetre where the top is.
        SurfaceHit h;
        const Vec3 a(p.x, p.y + from, p.z);
        if (probeWorld(*s.world, a, Vec3(p.x, p.y - 2.5f, p.z), h) && h.point.y < a.y - 1.0e-3f) {
            std::vector<int> ids;
            const Vec3 r(0.05f, 0.05f, 0.05f);
            s.world->query(h.point - r, h.point + r, ids);
            float in = h.point.y, out = std::min(h.point.y + 0.021f, a.y);
            for (int i = 0; i < 6; ++i) {
                const Vec3 m(p.x, 0.5f * (in + out), p.z);
                SurfaceHit g;
                bool solid = s.world->sphereVsGround(m, 0.0f, 0.0f, g) && g.depth >= 0.0f;
                for (size_t j = 0; j < ids.size() && !solid; ++j)
                    solid = s.world->enabled(ids[j]) && s.world->sphereVs(ids[j], m, 0.0f, 0.0f, g) && g.depth >= 0.0f;
                (solid ? in : out) = m.y;
            }
            return in;
        }
        if (s.world->hasGround()) return s.world->groundAt(p.x, p.z);
    }
    return s.groundY;
}

Vec3 clearOfWalls(const BodySense& s, Vec3 at, float R, float k, const Vec3& away) {
    if (!s.world) return at;
    std::vector<int> ids;
    for (int it = 0; it < 3; ++it) {
        ids.clear();
        const Vec3 mid(at.x, s.groundY + 0.90f * k, at.z), half(R, 0.60f * k, R);
        s.world->query(mid - half, mid + half, ids);
        bool moved = false;
        for (int id : ids)
            for (float up : { 0.55f, 0.80f, 1.05f, 1.30f }) {
                SurfaceHit h;
                const Vec3 c(at.x, s.groundY + up * k, at.z);
                if (!s.world->enabled(id) || !s.world->sphereVs(id, c, R, 0.0f, h) || h.depth <= 0.002f || std::fabs(h.normal.y) > 0.6f) continue;
                at += normalizeSafe(Vec3(h.normal.x, 0.0f, h.normal.z), away) * h.depth;
                moved = true;
            }
        if (!moved) break;
    }
    return at;
}

// ---------------------------------------------------------------------------
//  BodyPoser
// ---------------------------------------------------------------------------
void BodyPoser::init(const HumanRig& rig) {
    m_rig = &rig;
    m_k = rig.scale;
    m_L1 = rig.thighLen;
    m_L2 = rig.calfLen;
    m_A1 = rig.skel.boneLength(rig.lowerarm[0]);
    m_A2 = rig.skel.boneLength(rig.hand[0]);
    m_pose.init(rig.skel);
    m_off.assign((size_t)rig.skel.count(), Quat::identity());
}

void BodyPoser::start(const Pose& p, const Vec3& pelvisVel, float fade) {
    const HumanRig& r = *m_rig;
    const Skeleton& sk = r.skel;
    for (float& b : m_bent) b = -1.0f;
    m_pel.value = p.worldPos[(size_t)r.pelvis];
    m_pel.vel = pelvisVel;
    m_pelQ.reset(p.worldRot[(size_t)r.pelvis]);
    pelvisAt = m_pel.value;
    pelvisRot = m_pelQ.value;
    m_bend.reset(0); m_side.reset(0); m_twist.reset(0); m_headP.reset(0); m_headY.reset(0);
    bend = tip = twist = headPitch = headYaw = 0.0f;
    for (int i = 0; i < 2; ++i) {
        arm[i] = ArmShape();
        leg[i] = LegShape();
        const float a[4] = { arm[i].raise, arm[i].spread, arm[i].elbow, arm[i].turn };
        const float l[4] = { leg[i].hip, leg[i].spread, leg[i].knee, leg[i].foot };
        for (int j = 0; j < 4; ++j) { m_arm[i][j].reset(a[j]); m_leg[i][j].reset(l[j]); }
    }
    for (LimbState& l : m_limb) l = LimbState();
    m_tuck.reset(0);
    m_fix.reset(Vec3());
    m_shoeLow[0] = m_shoeLow[1] = 0.0f;
    m_shoe[0].reset(0);
    m_shoe[1].reset(0);

    // What the start pose has that the springs above do not.
    std::fill(m_off.begin(), m_off.end(), Quat::identity());
    m_age = 0.0f;
    m_fade = 0.0f;
    update(0.0f);
    for (int b = 0; b < sk.count(); ++b) {
        if (b == r.root || b == r.pelvis || !sk.bones[(size_t)b].isDeform()) continue;
        m_off[(size_t)b] = normalize(conjugate(m_pose.localRot[(size_t)b]) * p.localRot[(size_t)b]);
    }
    m_fade = std::max(fade, 1.0e-3f);
    update(0.0f);
}

void BodyPoser::move(int limb, const Place& to, float seconds, float lift) {
    LimbState& l = m_limb[limb];
    const HumanRig& r = *m_rig;
    // Where it is now is where it starts from: free, or a place in the world.
    if (l.t >= 1.0f) {
        l.from = l.to;
        if (l.to.kind == Hold::Thigh || (limb < 2 && l.to.kind == Hold::World)) {      // as it is drawn: on its tips, maybe
            l.from.kind = Hold::World;
            l.from.at = m_pose.worldPos[(size_t)r.hand[limb]];
            l.from.hint = m_pose.worldPos[(size_t)r.lowerarm[limb]];
            l.from.rot = m_pose.worldRot[(size_t)r.hand[limb]];
        }
    } else {
        const int hand = limb < 2 ? r.hand[limb] : r.foot[limb - 2];
        const int mid = limb < 2 ? r.lowerarm[limb] : r.calf[limb - 2];
        l.from.kind = Hold::World;
        l.from.at = m_pose.worldPos[(size_t)hand];
        l.from.hint = m_pose.worldPos[(size_t)mid];
        l.from.rot = m_pose.worldRot[(size_t)hand];
        l.from.carry = 0.0f;
    }
    if (limb < 2 && l.from.kind == Hold::World) {
        // An arm that is nearly straight says little about where its elbow points.
        const Vec3 sh = m_pose.worldPos[(size_t)r.upperarm[limb]], u = normalizeSafe(l.from.at - sh, Vec3(0, -1, 0));
        l.from.hint += normalizeSafe(projectOnPlane(l.from.hint - sh, u), rotate(m_pose.worldRot[(size_t)r.upperarm[limb]], Vec3(0, 0, -1))) * (0.30f * m_k);
    }
    if (limb >= 2) { m_shoe[limb - 2].reset(0); m_shoeLow[limb - 2] = 0.0f; }     // it is in `from` already
    l.to = to;
    l.dur = std::max(seconds, 1.0e-3f);
    l.lift = lift;
    l.t = 0.0f;
}

void BodyPoser::place(int limb, const Place& p) {
    LimbState& l = m_limb[limb];
    l.from = l.to = p;
    l.t = 1.0f;
    l.dur = 0.0f;
    l.lift = 0.0f;
}

void BodyPoser::aim(int limb, const Vec3& at, const Vec3& hint) {
    m_limb[limb].to.at = at;
    m_limb[limb].to.hint = hint;
}

float BodyPoser::carryOf(int limb) const {
    const LimbState& l = m_limb[limb];
    const float from = l.to.kind == Hold::Kneel ? 0.55f : 0.80f;            // the hips have to come over a knee
    const float in = l.to.carry * smoothstep01((l.t - from) / (1.0f - from));
    const float out = l.t < 1.0f ? l.from.carry * (1.0f - smoothstep01(l.t / 0.30f)) : 0.0f;
    return saturate(in + out);
}

BodyPoser::Eval BodyPoser::evalPlace(int limb, const Place& p, const Eval& free) const {
    if (p.kind == Hold::Free) return free;
    if (p.kind == Hold::Thigh) {
        const HumanRig& r = *m_rig;
        const Vec3 knee = m_pose.worldPos[(size_t)r.calf[p.side]];
        const Vec3 hip = m_pose.worldPos[(size_t)r.thigh[p.side]];
        const Vec3 along = normalizeSafe(knee - hip, Vec3(0, 0, 1));
        const Vec3 front = rotate(m_pose.worldRot[(size_t)r.thigh[p.side]], Vec3(0, 0, 1));
        const Vec3 up = normalizeSafe(projectOnPlane(front + Vec3(0, 0.4f, 0), along), front);
        const Vec3 out = rotate(m_pose.worldRot[(size_t)r.pelvis], Vec3(sideSign(limb), 0, 0));
        const Vec3 palm = knee - along * (0.055f * m_k) + up * (0.075f * m_k);
        const Vec3 sh = m_pose.worldPos[(size_t)r.upperarm[limb]];
        const Place w = palmAt(limb, palm, up, normalizeSafe(along + out * -0.35f, along),
                               (sh + palm) * 0.5f + out * (0.25f * m_k) + Vec3(0, -0.05f * m_k, 0));
        return { w.at, w.hint, w.rot, 0.0f };
    }
    return { p.at, p.hint, p.rot, 0.0f };
}

BodyPoser::Eval BodyPoser::evalLimb(int limb, const Eval& free) const {
    const LimbState& l = m_limb[limb];
    if (l.t >= 1.0f) {
        Eval e = evalPlace(limb, l.to, free);
        e.freeness = l.to.kind == Hold::Free ? 1.0f : 0.0f;
        e.knee = drawn && l.to.kind == Hold::Kneel ? 1.0f : 0.0f;
        return e;
    }
    const float go = limb < 2 ? l.t : saturate((l.t - 0.10f) / 0.90f);       // a foot comes up before it goes
    const float u = smootherstep01(go) * 0.7f + smoothstep01(go) * 0.3f;
    const Eval a = evalPlace(limb, l.from, free), b = evalPlace(limb, l.to, free);
    Eval e;
    e.end = lerp(a.end, b.end, u);
    e.end.y += l.lift * std::sin(PI * std::pow(l.t, 0.85f));
    e.mid = lerp(a.mid, b.mid, u);
    e.mid.y += l.lift * 0.5f * std::sin(PI * l.t);
    e.rot = slerp(a.rot, b.rot, u);
    // A knee that comes under is dragged there: thigh and shin keep their lengths,
    // so where the hips are says where on the ground it is, and the shin lies behind.
    if (drawn && limb >= 2 && l.to.kind == Hold::Kneel) {
        const Vec3 hip = m_pose.worldPos[(size_t)m_rig->thigh[limb - 2]];
        const float kneeY = std::max(lerpf(a.mid.y, l.to.hint.y, smoothstep01(l.t / 0.35f)), l.to.hint.y);
        const float dy = clampf(hip.y - kneeY, 0.0f, m_L1 * 0.999f);
        const Vec3 back = normalizeSafe(Vec3(l.to.at.x - l.to.hint.x, 0, l.to.at.z - l.to.hint.z), Vec3(0, 0, -1));
        const float ahead = dot(l.to.hint - Vec3(hip.x, l.to.hint.y, hip.z), back);     // + behind the hip
        const float flat = std::sqrt(m_L1 * m_L1 - dy * dy);
        const Vec3 across = lerp(a.mid, l.to.hint, u) - hip;
        Vec3 k = hip + back * (ahead < 0.0f && l.t > 0.6f ? -flat : flat) + (across - back * dot(across, back));
        k.y = kneeY;
        const float there = smoothstep01((l.t - 0.60f) / 0.40f), in = smoothstep01(l.t / 0.35f);
        k = lerp(k, l.to.hint, there);
        const float k_ = m_k;      // high enough for the whole shoe at the angle it has by now
        const float low = std::min(rotate(e.rot, Vec3(0, -0.092f * k_, 0.180f * k_)).y, rotate(e.rot, Vec3(0, -0.092f * k_, -0.070f * k_)).y);
        const float footY = std::max(lerpf(a.end.y, l.to.at.y, in), floorAt(l.to.at) - low), fy = clampf(footY - k.y, -m_L2, m_L2);
        const Vec3 f = Vec3(k.x, footY, k.z) + back * std::sqrt(std::max(m_L2 * m_L2 - fy * fy, 0.0f));
        e.mid = lerp(e.mid, k, in);
        e.end = lerp(e.end, lerp(f, l.to.at, there), in);
    }
    if (drawn && limb >= 2) e.knee = (l.from.kind == Hold::Kneel ? 1.0f - u : 0.0f) + (l.to.kind == Hold::Kneel ? u : 0.0f);
    e.freeness = (l.from.kind == Hold::Free ? 1.0f - u : 0.0f) + (l.to.kind == Hold::Free ? u : 0.0f);
    return e;
}

void BodyPoser::solveLimb(int limb, const Eval& e) {
    if (e.freeness >= 0.9999f) return;
    const HumanRig& r = *m_rig;
    const Skeleton& sk = r.skel;
    const bool arm_ = limb < 2;
    const int i = arm_ ? limb : limb - 2;
    const int A = arm_ ? r.upperarm[i] : r.thigh[i];
    const int B = arm_ ? r.lowerarm[i] : r.calf[i];
    const int C = arm_ ? r.hand[i] : r.foot[i];
    const float L1 = arm_ ? m_A1 : m_L1, L2 = arm_ ? m_A2 : m_L2;

    const Vec3 root = m_pose.worldPos[(size_t)A];
    const Vec3 to = e.end - root;
    const float d = clampf(length(to), 0.25f * (L1 + L2), (L1 + L2) * 0.9985f);
    const Vec3 u = normalizeSafe(to, Vec3(0, -1, 0));
    // A limb that is nearly straight has no elbow to point anywhere, so the old
    // bend stands in for it; a knee has only the one way to go in any case.
    const Vec3 zNow = rotate(m_pose.worldRot[(size_t)A], Vec3(0, 0, arm_ ? -1.0f : 1.0f));
    Vec3 v = projectOnPlane(e.mid - root, u);
    v = normalizeSafe(v + projectOnPlane(zNow, u) * ((arm_ ? 0.04f : lerpf(0.09f, 0.002f, e.knee)) * m_k), normalizeSafe(projectOnPlane(zNow, u), Vec3(0, 0, 1)));
    const float ca = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    const float sa = std::sqrt(std::max(0.0f, 1.0f - ca * ca));
    const Vec3 mid = root + u * (L1 * ca) + v * (L1 * sa);
    const Vec3 end = root + u * d;
    // The knee bends towards +Z of its bones, the elbow away from it.
    const Vec3 z = arm_ ? -v : v;
    const Quat wa = boneLook(mid - root, z), wb = boneLook(end - mid, z);

    const float keep = smoothstep01((e.freeness - 0.55f) / 0.45f);      // of the free shape
    const Quat fa = m_pose.localRot[(size_t)A], fb = m_pose.localRot[(size_t)B], fc = m_pose.localRot[(size_t)C];
    const Quat pa = m_pose.worldRot[(size_t)sk.bones[(size_t)A].parent];
    m_pose.localRot[(size_t)A] = slerp(conjugate(pa) * wa, fa, keep);
    m_pose.worldRot[(size_t)A] = pa * m_pose.localRot[(size_t)A];
    m_pose.localRot[(size_t)B] = slerp(conjugate(wa) * wb, fb, keep);
    m_pose.worldRot[(size_t)B] = m_pose.worldRot[(size_t)A] * m_pose.localRot[(size_t)B];
    m_pose.localRot[(size_t)C] = slerp(conjugate(m_pose.worldRot[(size_t)B]) * e.rot, fc, keep);
    m_pose.worldRot[(size_t)C] = m_pose.worldRot[(size_t)B] * m_pose.localRot[(size_t)C];
    for (int b : { B, C })
        m_pose.worldPos[(size_t)b] = m_pose.worldPos[(size_t)sk.bones[(size_t)b].parent] +
            rotate(m_pose.worldRot[(size_t)sk.bones[(size_t)b].parent], m_pose.localPos[(size_t)b]);
}

// A palm the arm can no longer reach comes up over the finger tips, which stay:
// how a hand leaves the ground it pushed off.
void BodyPoser::onTips(int i, Eval& e) const {
    const LimbState& l = m_limb[i];
    if (l.to.kind != Hold::World || l.t < 0.5f || l.to.carry <= 0.0f) return;
    const Vec3 sh = m_pose.worldPos[(size_t)m_rig->upperarm[i]];
    const float reach = (m_A1 + m_A2) * 0.985f;
    if (lengthSq(sh - e.end) <= reach * reach) return;
    const Vec3 ends = e.end + rotate(e.rot, Vec3(0, -0.170f * m_k, 0));
    const Vec3 lies = e.end - ends, up = normalizeSafe(sh - ends, Vec3(0, 1, 0)) * length(lies);
    float lo = 0.0f, hi = 1.0f;
    for (int n = 0; n < 12; ++n) {
        const float m = 0.5f * (lo + hi);
        const Vec3 w = ends + rotate(slerp(Quat::identity(), fromTo(lies, up), m), lies);
        (lengthSq(sh - w) > reach * reach ? lo : hi) = m;
    }
    const Quat q = slerp(Quat::identity(), fromTo(lies, up), hi * smoothstep01((l.t - 0.5f) / 0.5f));
    e.end = ends + rotate(q, lies);
    e.rot = q * e.rot;
}

// A hand on its way. Straight arms start to bend with a snap, so it stays a little
// short of straight; and its finger tips do not go through the ground.
void BodyPoser::softArm(int i, Eval& e) const {
    const LimbState& l = m_limb[i];
    const float much = smoothstep01(l.t / 0.40f) * (l.to.kind == Hold::Free ? 1.0f : 1.0f - smoothstep01((l.t - 0.55f) / 0.45f));
    const float ends = std::min(e.end.y, e.end.y + rotate(e.rot, Vec3(0, -0.170f * m_k, 0)).y) - floorAt(e.end);
    if (l.to.kind != Hold::Free || l.t < 0.5f) e.end.y += std::max(0.020f * m_k - ends, 0.0f) * smoothstep01(l.t / 0.25f);
    const Vec3 sh = m_pose.worldPos[(size_t)m_rig->upperarm[i]], to = e.end - sh;
    const float d = length(to), R = m_A1 + m_A2, most = 0.86f * R, spare = 0.985f * R - most;
    if (d <= most) return;
    const float soft = most + spare * (1.0f - std::exp(-(d - most) / spare));
    e.end = sh + to * (lerpf(std::min(d, 0.999f * R), soft, much) / d);
}

// A shoe on its way somewhere clears the ground with all of itself, not just
// with the ankle, and at the angle an ankle can bring it to: the solver's foot
// is one piece, and a toe that catches stays behind.
void BodyPoser::fitShoe(int limb) {
    const HumanRig& r = *m_rig;
    const int i = limb - 2;
    const LimbState& l = m_limb[limb];
    const Quat shin = m_pose.worldRot[(size_t)r.calf[i]];
    const Vec3 f = rotate(conjugate(shin) * m_pose.worldRot[(size_t)r.foot[i]], Vec3(0, 0, 1));
    const float up = std::atan2(f.y, f.z);                                   // + toes towards the shin
    const float can = clampf(up, -42.0f * DEG2RAD, 32.0f * DEG2RAD);
    const float on = drawn ? smoothstep01((m_age - 0.2f * m_fade) / std::max(1.3f * m_fade, 1.0e-3f)) : (m_age > m_fade ? 1.0f : 0.0f);
    if (up != can && on > 0.0f) {
        m_pose.localRot[(size_t)r.foot[i]] = Quat::rotX((up - can) * on) * m_pose.localRot[(size_t)r.foot[i]];
        m_pose.worldRot[(size_t)r.foot[i]] = shin * m_pose.localRot[(size_t)r.foot[i]];
    }
    m_shoeLow[i] = -m_shoe[i].value;
    if (l.t >= 1.0f || l.to.kind == Hold::Free) return;
    const Quat q = m_pose.worldRot[(size_t)r.foot[i]];
    const float low = std::min(rotate(q, Vec3(0, -0.092f * m_k, 0.180f * m_k)).y, rotate(q, Vec3(0, -0.092f * m_k, -0.070f * m_k)).y);
    const float air = l.to.kind == Hold::Kneel ? 0.0f : 0.045f;
    m_shoeLow[i] = floorAt(m_pose.worldPos[(size_t)r.foot[i]]) + air * m_k - (m_pose.worldPos[(size_t)r.foot[i]].y + low);
}

// A free limb is joint angles, and joint angles do not know where the ground
// is: lift the elbow or the knee onto it, then the wrist or the ankle.
void BodyPoser::keepAboveFloor(int limb) {
    const HumanRig& r = *m_rig;
    const Skeleton& sk = r.skel;
    const bool arm_ = limb < 2;
    const int i = arm_ ? limb : limb - 2;
    const int chain[3] = { arm_ ? r.upperarm[i] : r.thigh[i], arm_ ? r.lowerarm[i] : r.calf[i],
                           arm_ ? r.hand[i] : r.foot[i] };
    const float rad[2] = { (arm_ ? 0.045f : 0.055f) * m_k, (arm_ ? 0.030f : 0.045f) * m_k };
    for (int s = 0; s < 2; ++s) {
        const Vec3 a = m_pose.worldPos[(size_t)chain[s]], b = m_pose.worldPos[(size_t)chain[s + 1]];
        const float want = floorAt(b) + rad[s];
        if (b.y >= want) continue;
        const Vec3 dir = b - a;
        const float L = length(dir);
        const float dy = clampf(want - a.y, -L * 0.999f, L * 0.999f);
        const float flat = std::sqrt(std::max(L * L - dy * dy, 0.0f));
        const Vec3 h = normalizeSafe(Vec3(dir.x, 0, dir.z), rotate(m_pose.worldRot[(size_t)r.pelvis], Vec3(arm_ ? sideSign(i) : 0.0f, 0, arm_ ? 0.0f : 1.0f)));
        const Quat turn = fromTo(dir, Vec3(h.x * flat, dy, h.z * flat));
        m_pose.setWorldRot(sk, chain[s], turn * m_pose.worldRot[(size_t)chain[s]]);
        for (int b2 = s; b2 < 2; ++b2) {
            const size_t p = (size_t)chain[b2], c = (size_t)chain[b2 + 1];
            if (b2 > s) m_pose.worldRot[p] = m_pose.worldRot[(size_t)chain[b2 - 1]] * m_pose.localRot[p];
            m_pose.worldPos[c] = m_pose.worldPos[p] + rotate(m_pose.worldRot[p], m_pose.localPos[c]);
        }
    }
}

void BodyPoser::update(float dt) {
    if (dt > 0.0f) {
        m_age += dt;
        springTo(m_pel, pelvisAt, bodyHz, dt);
        springTo(m_pelQ, pelvisRot, bodyHz, dt);
        springTo(m_bend, bend, trunkHz, dt);
        springTo(m_side, tip, trunkHz, dt);
        springTo(m_twist, twist, trunkHz, dt);
        springTo(m_headP, headPitch, trunkHz * 0.9f, dt);
        springTo(m_headY, headYaw, trunkHz * 0.9f, dt);
        for (int i = 0; i < 2; ++i) {
            const float a[4] = { arm[i].raise, arm[i].spread, arm[i].elbow, arm[i].turn };
            const float l[4] = { leg[i].hip, leg[i].spread, leg[i].knee, leg[i].foot };
            for (int j = 0; j < 4; ++j) {
                springTo(m_arm[i][j], a[j], limbHz, dt);
                springTo(m_leg[i][j], l[j], limbHz, dt);
            }
        }
        for (LimbState& l : m_limb)
            if (l.t < 1.0f) l.t = std::min(1.0f, l.t + dt / l.dur);
    }
    // A thigh comes up to the belly only so far. Past that the pelvis rolls
    // back under it and the spine rounds: how anybody sits with bent knees or
    // brings a foot forward from hands and knees.
    // (It takes a moment, like everything else: solved for anew every frame it
    // would jump whenever a limb starts or ends carrying.)
    build(m_tuck.value, dt);
    if (dt > 0.0f) {
        springTo(m_tuck, clampf(m_tuck.value + hipExcess(), 0.0f, 0.75f), 5.0f, dt);
        for (int i = 0; i < 2; ++i) {
            springTo(m_shoe[i], clampf(m_shoe[i].value + m_shoeLow[i], 0.0f, 0.20f * m_k), 7.0f, dt);
            m_shoe[i].value = std::max(m_shoe[i].value, 0.0f);
        }
    }
}

float BodyPoser::hipExcess() const {
    const HumanRig& r = *m_rig;
    float e = -10.0f;                                            // below zero: that much to spare
    for (int i = 0; i < 2; ++i) {
        const Vec3 d = rotate(conjugate(m_pose.worldRot[(size_t)r.pelvis]),
                              m_pose.worldPos[(size_t)r.calf[i]] - m_pose.worldPos[(size_t)r.thigh[i]]);
        const float flex = std::atan2(d.z, -d.y);               // -180..180; a leg cannot be straight up behind
        e = std::max(e, (flex < -150.0f * DEG2RAD ? flex + 2.0f * PI : flex) - 114.0f * DEG2RAD);
    }
    return e;
}

// The pose for where everything is now. `tuck` rad: the pelvis rolled back.
void BodyPoser::build(float tuck, float dt) {
    const HumanRig& r = *m_rig;
    const Skeleton& sk = r.skel;
    const Quat pelQ = normalize(m_pelQ.value * Quat::rotX(-tuck));
    const float bent = m_bend.value + std::min(tuck * 0.85f, std::max(0.95f - m_bend.value, 0.0f));
    const float off = m_fade > 0.0f ? 1.0f - smootherstep01(m_age / m_fade) : 0.0f;
    const auto put = [&](int bone, const Quat& q) {
        m_pose.localRot[(size_t)bone] = off > 1.0e-4f
            ? normalize(q * slerp(Quat::identity(), m_off[(size_t)bone], off)) : q;
    };

    // ---- trunk and the free shapes -----------------------------------------
    m_pose.resetToBind(sk);
    const Quat sp = Quat::rotY(m_twist.value / 3.0f) * Quat::rotX(bent / 3.0f) * Quat::rotZ(-m_side.value / 3.0f);
    put(r.spine1, sp);
    put(r.spine2, sp);
    put(r.chest, sp);
    const Quat hd = Quat::rotY(m_headY.value * 0.5f) * Quat::rotX(m_headP.value * 0.5f);
    put(r.neck, hd);
    put(r.head, hd);
    for (int i = 0; i < 2; ++i) {
        const float s = sideSign(i);
        put(r.clav[i], Quat::rotY(-s * 0.12f * saturate(m_arm[i][0].value)));
        put(r.upperarm[i], Quat::rotX(-m_arm[i][0].value) * Quat::rotZ(s * m_arm[i][1].value) * Quat::rotY(-s * m_arm[i][3].value));
        put(r.lowerarm[i], Quat::rotX(-m_arm[i][2].value));
        put(r.hand[i], Quat::identity());
        put(r.thigh[i], Quat::rotX(-m_leg[i][0].value) * Quat::rotZ(s * m_leg[i][1].value));
        put(r.calf[i], Quat::rotX(m_leg[i][2].value));
        put(r.foot[i], Quat::rotX(m_leg[i][3].value));
        put(r.toe[i], Quat::identity());
    }
    const float yaw = quatYawOf(m_pelQ.value);
    const auto placeRoot = [&](const Vec3& hips) {
        m_pose.localPos[(size_t)r.root] = Vec3(hips.x, floorY, hips.z);
        m_pose.localRot[(size_t)r.root] = Quat::rotY(yaw);
        m_pose.localPos[(size_t)r.pelvis] = rotate(Quat::rotY(-yaw), hips - m_pose.localPos[(size_t)r.root]);
        m_pose.localRot[(size_t)r.pelvis] = Quat::rotY(-yaw) * pelQ;
    };
    placeRoot(m_pel.value);
    m_pose.computeWorld(sk);

    // ---- the hips go where the limbs that carry can reach ------------------
    Vec3 fix(0, 0, 0);
    constexpr int kIts = 16;
    for (int it = 0; it < kIts; ++it) {
        float worst = 0.0f;
        for (int limb = 0; limb < kLimbCount; ++limb) {         // hands first, legs have the last word
            const LimbState& l = m_limb[limb];
            const float all = carryOf(limb) * (limb < 2 ? 0.985f * (1.0f - saturate(tuck / 0.30f)) : 1.0f);      // a trunk that comes up takes its hands along
            if (all <= 0.0f) continue;
            // Half a carry is half of the way there after all the rounds, not
            // half of what is left in each: that would be nearly all of it.
            const float c = 1.0f - std::pow(1.0f - std::min(all, 0.996f), 1.0f / (float)kIts);
            const Place& p = l.t > 0.5f || l.from.carry <= 0.0f ? l.to : l.from;
            if (p.kind == Hold::Free || p.kind == Hold::Thigh) continue;
            const bool arm_ = limb < 2;
            const int i = arm_ ? limb : limb - 2;
            const Vec3 top = m_pose.worldPos[(size_t)(arm_ ? r.upperarm[i] : r.thigh[i])] + fix;
            float over = 0.0f;
            Vec3 to;
            if (p.kind == Hold::Kneel || p.kind == Hold::Elbow) {
                to = p.hint - top;
                over = length(to) - (arm_ ? m_A1 : m_L1);
            } else {
                to = p.at - top;
                const float reach = arm_ ? (m_A1 + m_A2) * 0.985f : (m_L1 + m_L2) * 0.9930f;
                over = std::max(length(to) - reach, 0.0f);
            }
            const Vec3 dir = normalizeSafe(to, Vec3(0, -1, 0));
            fix += dir * (over * c);
            worst = std::max(worst, std::fabs(over * c));
        }
        fix.y = std::max(fix.y, floorAt(m_pel.value) + hipLow * m_k - m_pel.value.y);        // a hand does not pull it into the ground
        if (worst < 2.0e-5f) break;
    }
    // Solved for this very moment it jumps whenever something starts or ends
    // carrying: the hips take a moment, and the knee gives for that long.
    if (dt > 0.0f) springTo(m_fix, fix, fixHz, dt);
    // What is left of it at a knee on the ground is taken at once, by as much as
    // the knee carries: it has skin and cloth on the ground and would be seen to slide.
    Vec3 rest = m_fix.value;
    const auto share = [](float all) { return 1.0f - std::pow(1.0f - std::min(all, 0.9999f), 1.0f / 20.0f); };      // of each round
    for (int it = 0; drawn && it < 20; ++it)
        for (int i = 0; i < 2; ++i) {
            const LimbState& l = m_limb[2 + i];
            const bool going = l.t < 1.0f && l.from.kind == Hold::Kneel && l.from.carry > 0.0f;
            if (l.to.kind == Hold::World && !going) {                // a sole: only when the leg is too short for it
                const Vec3 span = l.to.at - (m_pose.worldPos[(size_t)r.thigh[i]] + rest);
                rest += normalizeSafe(span, Vec3(0, -1, 0)) * (std::max(length(span) - (m_L1 + m_L2) * 0.997f, 0.0f) * share(carryOf(2 + i)));
                continue;
            }
            if (l.to.kind != Hold::Kneel && !going) continue;
            const Vec3 to = (going ? l.from.hint : l.to.hint) - (m_pose.worldPos[(size_t)r.thigh[i]] + rest);
            const float gap = (length(to) - m_L1) * share(going ? l.from.carry * (1.0f - smoothstep01(l.t / 0.30f)) : carryOf(2 + i));
            rest += normalizeSafe(to, Vec3(0, -1, 0)) * gap;
        }
    if (lengthSq(rest) > 1.0e-10f) {
        placeRoot(m_pel.value + rest);
        m_pose.computeWorld(sk);
    }

    // ---- limbs, legs before hands: a hand may be on a knee -----------------
    for (int n = 0; n < kLimbCount; ++n) {
        const int limb = (n + 2) % 4;
        const bool arm_ = limb < 2;
        const int i = arm_ ? limb : limb - 2;
        const LimbState& l = m_limb[limb];
        const bool held = l.t >= 1.0f && l.to.kind != Hold::Free;
        const auto freeEval = [&]() {
            const size_t end = (size_t)(arm_ ? r.hand[i] : r.foot[i]);
            const size_t mid = (size_t)(arm_ ? r.lowerarm[i] : r.calf[i]);
            return Eval{ m_pose.worldPos[end], m_pose.worldPos[mid], m_pose.worldRot[end], 1.0f };
        };
        if (!held) keepAboveFloor(limb);
        Eval e = evalLimb(limb, freeEval());
        if (arm_ && drawn) onTips(i, e);
        if (arm_ && drawn) {
            if (l.t < 1.0f) softArm(i, e);
            // The angle of the elbow is what the eye follows: no faster than an arm bends.
            const Vec3 sh = m_pose.worldPos[(size_t)r.upperarm[i]], out = e.end - sh;
            const float d = std::max(length(out), 1.0e-3f);
            float a = std::acos(clampf((d * d - m_A1 * m_A1 - m_A2 * m_A2) / (2.0f * m_A1 * m_A2), -1.0f, 1.0f));
            if (m_bent[i] >= 0.0f && l.t < 1.0f && l.t > 0.0f) {
                const float most = 7.0f * dt * (1.0f + 3.0f * smoothstep01((l.t - 0.6f) / 0.4f)), b = clampf(a, m_bent[i] - most, m_bent[i] + most);
                e.end = sh + out * (std::sqrt(m_A1 * m_A1 + m_A2 * m_A2 + 2.0f * m_A1 * m_A2 * std::cos(b)) / d);
                a = b;
            }
            m_bent[i] = a;
        }
        if (!arm_ && l.t < 1.0f) e.end.y += m_shoe[i].value * smoothstep01((1.0f - l.t) / 0.18f);
        if (!arm_ && drawn) {                                    // and a knee, once the leg is off the ground
            const Vec3 hip = m_pose.worldPos[(size_t)r.thigh[i]], out = e.end - hip;
            const float d = std::max(length(out), 1.0e-3f);
            float a = std::acos(clampf((d * d - m_L1 * m_L1 - m_L2 * m_L2) / (2.0f * m_L1 * m_L2), -1.0f, 1.0f));
            const float free = l.to.kind == Hold::World && l.t >= 1.0f ? 1.0f - saturate(l.to.carry / 0.6f) : 0.0f;
            if (m_bent[limb] >= 0.0f && free > 0.0f) {
                const float most = 13.0f * dt / free, b = clampf(a, m_bent[limb] - most, m_bent[limb] + most);
                e.end = hip + out * (std::sqrt(m_L1 * m_L1 + m_L2 * m_L2 + 2.0f * m_L1 * m_L2 * std::cos(b)) / d);
                a = b;
            }
            m_bent[limb] = a;
        }
        solveLimb(limb, e);
        if (l.t < 1.0f) keepAboveFloor(limb);
        if (!arm_ && l.to.kind != Hold::Free) fitShoe(limb);
        // An ankle that bends no further has the toes in the ground: the heel comes up instead.
        if (!arm_ && heelGives && l.to.kind == Hold::World && l.t >= 1.0f)
            for (int again = 0; again < 2; ++again) {
                const Quat q = m_pose.worldRot[(size_t)r.foot[i]];
                const Vec3 a = m_pose.worldPos[(size_t)r.foot[i]];
                const Vec3 ball = rotate(q, Vec3(0, -m_rig->ankleHeight, 0.125f * m_k)), was = rotate(e.rot, Vec3(0, -m_rig->ankleHeight, 0.125f * m_k));
                const float in = std::min(e.end.y + was.y, l.to.at.y + was.y) - (a.y + ball.y);
                if (in <= 0.0f) break;
                const float some = smoothstep01(in / (0.012f * m_k));
                e.end.y += in;
                e.end.x += (was.x - ball.x) * some;
                e.end.z += (was.z - ball.z) * some;
                e.rot = slerp(e.rot, q, some);
                solveLimb(limb, e);
                fitShoe(limb);
            }
        // Toes give over the ball of a foot whose heel is up.
        if (!arm_ && m_limb[limb].to.kind != Hold::Free) {
            const Vec3 f = rotate(m_pose.worldRot[(size_t)r.foot[i]], Vec3(0, 0, 1));
            const float down = std::asin(clampf(-f.y, -1.0f, 1.0f)) + (drawn ? 0.06f + floorTilt.x * f.x + floorTilt.z * f.z : 0.0f);
            m_pose.localRot[(size_t)r.toe[i]] = Quat::rotX(-clampf((down - 0.10f) * (drawn ? 1.0f : 0.85f), 0.0f, drawn ? 1.35f : 1.1f) * (1.0f - off));
        }
    }
    m_pose.computeWorld(sk);
}

// ---------------------------------------------------------------------------
//  Places
// ---------------------------------------------------------------------------
BodyPoser::Place BodyPoser::footAt(int side, const Vec3& ground, float yaw, float pitch) const {
    (void)side;
    Place p;
    p.kind = Hold::World;
    p.rot = Quat::rotY(yaw) * Quat::rotX(pitch);
    const float ball = pitch > 0.0f ? 0.125f * m_k : (pitch < 0.0f ? -0.055f * m_k : 0.0f);
    p.at = ground + yawForward(yaw) * ball + rotate(p.rot, Vec3(0.0f, m_rig->ankleHeight, -ball));
    p.hint = p.at + yawForward(yaw) * (0.9f * m_k) + Vec3(0, 0.45f * m_k, 0);
    p.carry = 1.0f;
    return p;
}

BodyPoser::Place BodyPoser::kneeAt(int side, const Vec3& ground, const Vec3& back, bool toesUnder) const {
    (void)side;
    Place p;
    p.kind = Hold::Kneel;
    p.hint = ground + Vec3(0, kneeThick(), 0);
    const Vec3 b = normalizeSafe(Vec3(back.x, 0, back.z), Vec3(0, 0, -1));
    const float h = (toesUnder ? 0.170f : 0.055f) * m_k;
    const float dy = h - kneeThick();
    p.at = p.hint + b * std::sqrt(std::max(m_L2 * m_L2 - dy * dy, 0.0f)) + Vec3(0, dy, 0);
    // On the toes the sole faces back, on the instep it faces up.
    p.rot = Quat::rotY(std::atan2(-b.x, -b.z)) * Quat::rotX(toesUnder ? 1.12f : 1.50f);
    p.carry = 1.0f;
    return p;
}

BodyPoser::Place BodyPoser::palmAt(int side, const Vec3& point, const Vec3& normal, const Vec3& fingers,
                                   const Vec3& elbow) const {
    Place p;
    p.kind = Hold::World;
    const Vec3 n = normalizeSafe(normal, Vec3(0, 1, 0));
    const Vec3 f = normalizeSafe(projectOnPlane(fingers, n), normalizeSafe(cross(n, Vec3(1, 0, 0)), Vec3(0, 0, 1)));
    // A hanging hand has its fingers down (-Y) and its palm to the thigh.
    const Vec3 bx = n * sideSign(side), by = -f;
    p.rot = quatFromBasis(bx, by, cross(bx, by));
    p.at = point + n * (0.022f * m_k) - f * (0.070f * m_k);
    p.hint = elbow;
    p.carry = 1.0f;
    return p;
}

Vec3 BodyPoser::palmOf(int side, const Place& p) const {
    const Vec3 n = rotate(p.rot, Vec3(sideSign(side), 0, 0)), f = rotate(p.rot, Vec3(0, -1, 0));
    return p.at - n * (0.022f * m_k) + f * (0.070f * m_k);
}

BodyPoser::Place BodyPoser::elbowAt(int side, const Vec3& ground, const Vec3& along) const {
    Place p;
    const Vec3 a = normalizeSafe(Vec3(along.x, 0, along.z), Vec3(0, 0, 1));
    const Place palm = palmAt(side, ground, Vec3(0, 1, 0), a, ground);
    p.kind = Hold::Elbow;
    p.hint = ground + Vec3(0, 0.045f * m_k, 0);
    p.at = p.hint + a * m_A2 + Vec3(0, -0.015f * m_k, 0);
    p.rot = palm.rot;
    p.carry = 1.0f;
    return p;
}

BodyPoser::Place BodyPoser::onThigh(int side, int knee) const {
    (void)side;
    Place p;
    p.kind = Hold::Thigh;
    p.side = knee;
    return p;
}

// ---------------------------------------------------------------------------
//  StandPose
// ---------------------------------------------------------------------------
void StandPose::init(const HumanRig& rig) {
    m_rig = rig;
    m_loco.init(&m_rig);
    m_pose.init(m_rig.skel);
    m_on = false;
}

void StandPose::begin(const Vec3& at, float yaw, float groundY) {
    m_cs = CharacterState();
    m_cs.pos = Vec3(at.x, groundY, at.z);
    m_cs.yaw = yaw;
    m_loco.setGroundY(groundY);
    m_loco.reset(m_cs);
    m_loco.update(m_cs, 1.0f / 240.0f, m_pose);
    m_on = true;
}

void StandPose::update(float dt) {
    if (m_on && dt > 0.0f) m_loco.update(m_cs, dt, m_pose);
}

Vec3 StandPose::plant(const HumanRig& rig, int side, const Vec3& at, float yaw) {
    const float s = sideSign(side);
    return at + yawRight3(yaw) * (s * (rig.hipHalfWidth + (0.020f + 0.036f) * rig.scale))
              + yawForward(yaw) * (s * 0.063f * rig.scale);
}

float StandPose::plantYaw(int side, float yaw) {
    return yaw + (side == 0 ? -0.13f : 0.07f) + sideSign(side) * kToeOut;
}

Vec3 StandPose::bodyFor(const HumanRig& rig, int side, const Vec3& foot, float yaw) {
    return foot - (plant(rig, side, Vec3(0, 0, 0), yaw));
}

// ---------------------------------------------------------------------------
void blendPoses(const HumanRig& r, const Pose& a, const Pose& b, float t, Pose& out) {
    const Skeleton& sk = r.skel;
    if (t <= 0.0f) { out = a; return; }
    if (t >= 1.0f) { out = b; return; }
    if ((int)out.localRot.size() != sk.count()) out.init(sk);
    for (int i = 0; i < sk.count(); ++i) {
        out.localPos[(size_t)i] = lerp(a.localPos[(size_t)i], b.localPos[(size_t)i], t);
        out.localRot[(size_t)i] = slerp(a.localRot[(size_t)i], b.localRot[(size_t)i], t);
    }
    const Quat rootQ = out.localRot[(size_t)r.root];
    const Vec3 hips = lerp(a.worldPos[(size_t)r.pelvis], b.worldPos[(size_t)r.pelvis], t);
    const Quat hipsQ = slerp(a.worldRot[(size_t)r.pelvis], b.worldRot[(size_t)r.pelvis], t);
    out.localPos[(size_t)r.pelvis] = rotate(conjugate(rootQ), hips - out.localPos[(size_t)r.root]);
    out.localRot[(size_t)r.pelvis] = conjugate(rootQ) * hipsQ;
    out.computeWorld(sk);
    // The angles in between do not put the feet in between: solve them there.
    for (int i = 0; i < 2; ++i) {
        const size_t f = (size_t)r.foot[i], c = (size_t)r.calf[i];
        const Vec3 ankle = lerp(a.worldPos[f], b.worldPos[f], t);
        const Vec3 knee = lerp(a.worldPos[c], b.worldPos[c], t);
        const Quat rot = slerp(a.worldRot[f], b.worldRot[f], t);
        solveTwoBoneIK(out, sk, r.thigh[i], r.calf[i], ankle, knee - out.worldPos[(size_t)r.thigh[i]],
                       r.thighLen, r.calfLen, 1.0f);
        out.setWorldRot(sk, r.foot[i], rot);
    }
    out.computeWorld(sk);
}

} // namespace pm
