// =============================================================================
//  AirBody.cpp - the crouch, the flight, the knees, the roll, hands and knees.
// =============================================================================
#include "AirBody.h"
#include <cmath>

namespace pm {

static constexpr float kG = 9.81f;

const char* airLandingName(AirLanding k) {
    switch (k) {
    case AirLanding::Knees: return "knees";
    case AirLanding::Roll:  return "roll";
    case AirLanding::Hands: return "hands";
    default:                return "fall";
    }
}

void AirBody::init(HumanRig* rig, const Physique& phys) {
    m_rig = rig;
    m_phys = phys;
    m_roll.init(rig, phys);
    reset();
}

void AirBody::reset() {
    m_up = m_wasUp = false;
    m_landT = 9.0f;
    m_slipT = 9.0f;
    m_own = Own::None;
    m_done = false;
    m_roll.reset();
}

AirBody::Hold AirBody::mix(const Hold& a, const Hold& b, float w) {
    Hold o;
    const float *pa = &a.lean, *pb = &b.lean;
    float* po = &o.lean;
    for (int i = 0; i < kHold; ++i) po[i] = lerpf(pa[i], pb[i], w);
    return o;
}

// `hips` is how high the pelvis is over `pos`, m.
void AirBody::write(const Hold& h, const Vec3& pos, float yaw, float hips, Pose& pose, bool arms) const {
    const HumanRig& r = *m_rig;
    const Skeleton& sk = r.skel;
    const auto set = [&](int bone, const Quat& q) { pose.localRot[(size_t)bone] = q; };
    for (int i = 0; i < sk.count(); ++i) {
        const bool arm = i == r.clav[0] || i == r.clav[1] || i == r.upperarm[0] || i == r.upperarm[1] ||
                         i == r.lowerarm[0] || i == r.lowerarm[1] || i == r.hand[0] || i == r.hand[1];
        if (arm && !arms) continue;
        pose.localRot[(size_t)i] = Quat::identity();
        if (i != r.root && i != r.pelvis) pose.localPos[(size_t)i] = sk.bones[(size_t)i].bindLocalPos;
    }
    pose.localPos[(size_t)r.root] = pos;
    set(r.root, Quat::rotY(yaw));
    pose.localPos[(size_t)r.pelvis] = Vec3(0.0f, hips, 0.0f);
    set(r.pelvis, Quat::rotY(-0.45f * h.twist) * Quat::rotX(h.lean));
    set(r.spine1, Quat::rotX(0.40f * h.bend) * Quat::rotY(0.45f * h.twist));
    set(r.spine2, Quat::rotX(0.35f * h.bend) * Quat::rotY(0.55f * h.twist));
    set(r.chest,  Quat::rotX(0.25f * h.bend) * Quat::rotY(0.45f * h.twist));
    // The eyes stay on the ground ahead whatever the trunk does.
    const float neck = clampf(h.nod - h.lean - h.bend, -0.95f, 0.60f);
    set(r.neck, Quat::rotY(-0.45f * h.twist) * Quat::rotX(0.45f * neck));
    set(r.head, Quat::rotY(-0.45f * h.twist) * Quat::rotX(0.55f * neck));
    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        // Hips are given against the vertical, the trunk may lean as it likes.
        set(r.thigh[i], Quat::rotX(-h.lean) * Quat::rotY(0.45f * h.twist) * Quat::rotZ(side * h.splay[i]) * Quat::rotX(-h.hip[i]));
        set(r.calf[i], Quat::rotX(h.knee[i]));
        set(r.foot[i], Quat::rotX(h.toe[i] + h.hip[i] - h.knee[i]));     // toe: of the sole against the ground
        if (!arms) continue;
        set(r.upperarm[i], Quat::rotX(-h.raise[i]) * Quat::rotZ(side * h.spread[i]) * Quat::rotY(-side * 0.35f));
        set(r.lowerarm[i], Quat::rotX(-h.elbow[i]));
        set(r.hand[i], Quat::rotX(-0.12f));
    }
    // An ankle goes so far and no farther.
    for (int i = 0; i < 2; ++i) {
        const float a = clampf(h.toe[i] + h.hip[i] - h.knee[i], -0.45f, 0.85f);
        set(r.foot[i], Quat::rotX(a));
        set(r.toe[i], Quat::rotX(-0.25f * saturate(a / 0.85f)));
    }
    pose.computeWorld(sk);
}

// ---------------------------------------------------------------------------
//  On the feet: the crouch before, the knees after
// ---------------------------------------------------------------------------
void AirBody::ground(const JumpState& hop, const CharacterState& cs, float dt, Pose& pose) {
    if (!m_rig) return;
    const HumanRig& r = *m_rig;
    if (hop.landed) {
        m_landT = 0.0f;
        m_landV = -hop.landVy;
        m_landRun = saturate((cs.speed / r.scale - 0.8f) / 3.0f);
    } else m_landT += dt;
    m_up = false;

    // How far the hips go: v^2 over what the legs brake with. HeroMotion carries
    // the first of it over the seam, the rest is asked for here.
    const float hard = saturate((m_landV - 3.0f) / (speedOf(cfg.knees) - 3.0f));
    // Running, a hop of his own hardly shows: he has the next stride to lose the rest in.
    const float deep = r.legReach * hard * lerpf(0.42f, 0.27f * hard, m_landRun);
    const float tDown = 0.13f + 0.05f * hard, tHold = 0.04f + 0.08f * hard, tUp = lerpf(0.28f, 0.50f, hard);
    float land = 0.0f;
    if (m_landT < tDown) land = std::sin(HALF_PI * m_landT / tDown);
    else if (m_landT < tDown + tHold) land = 1.0f;
    else land = 1.0f - smoothstep01((m_landT - tDown - tHold) / tUp);
    // Down in the first half of the wind-up; in the second the legs push faster and
    // faster, so that he leaves with the speed he has and not with a jerk.
    const float u = hop.windup;
    const auto sq = [](float x) { return x * x; };
    const float wind = u < 0.5f ? smoothstep01(u / 0.5f) : 1.0f - 0.95f * sq((u - 0.5f) / 0.5f);
    const float back = u < 0.5f ? smoothstep01(u / 0.5f) : 1.0f - 2.2f * smoothstep01((u - 0.5f) / 0.5f);
    m_slipT += dt;
    // Two sways, the first the wide one, dying out in some 0.7 s.
    const float slip = m_slip * smoothstep01(m_slipT / 0.09f) * (1.0f - smoothstep01((m_slipT - 0.12f) / 0.60f));
    const float sway = slip * std::cos(m_slipT * 11.0f) * (m_side == 1 ? 1.0f : -1.0f);
    const float sink = std::max(std::max(deep * land, 0.09f * r.scale * wind), 0.09f * r.scale * slip);
    if (sink < 1.0e-4f) return;

    const Skeleton& sk = r.skel;
    Vec3 ankle[2], knee[2];
    Quat sole[2];
    for (int i = 0; i < 2; ++i) {
        ankle[i] = pose.worldPos[(size_t)r.foot[i]];
        knee[i] = pose.worldPos[(size_t)r.calf[i]];
        sole[i] = pose.worldRot[(size_t)r.foot[i]];
    }
    const float fold = sink / (0.42f * r.legReach);
    // The seat goes back as the trunk comes forward: the weight stays on the feet.
    pose.localPos[(size_t)r.pelvis] += Vec3(0.0f, -sink, -0.16f * r.scale * fold * (1.0f - 0.6f * m_landRun));
    pose.localRot[(size_t)r.pelvis] = pose.localRot[(size_t)r.pelvis] * Quat::rotX(0.34f * fold);
    pose.localRot[(size_t)r.spine1] = Quat::rotX(0.22f * fold) * pose.localRot[(size_t)r.spine1];
    pose.localRot[(size_t)r.spine2] = Quat::rotX(0.16f * fold) * pose.localRot[(size_t)r.spine2];
    pose.localRot[(size_t)r.neck] = Quat::rotX(-0.30f * fold) * pose.localRot[(size_t)r.neck];
    if (slip > 0.0f) {
        pose.localPos[(size_t)r.pelvis].x += 0.05f * r.scale * sway;
        pose.localRot[(size_t)r.spine1] = Quat::rotZ(0.24f * sway) * pose.localRot[(size_t)r.spine1];
        pose.localRot[(size_t)r.neck] = Quat::rotZ(-0.18f * sway) * pose.localRot[(size_t)r.neck];
    }
    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        // Before a jump the arms go back; after one they are thrown forward and out.
        const float a = land * hard * (1.0f - 0.55f * m_landRun);
        pose.localRot[(size_t)r.upperarm[i]] = Quat::rotX(0.35f * (u > 0.0f ? back : 0.0f) - 0.60f * a) * Quat::rotZ(side * (0.42f * a + slip * (0.85f + 0.35f * side * sway))) *
                                               pose.localRot[(size_t)r.upperarm[i]];
        pose.localRot[(size_t)r.lowerarm[i]] = pose.localRot[(size_t)r.lowerarm[i]] * Quat::rotX(-0.45f * a - 0.20f * wind);
    }
    pose.computeWorld(sk);
    const Vec3 fwd(std::sin(cs.yaw), 0.0f, std::cos(cs.yaw));
    for (int i = 0; i < 2; ++i) {
        const Vec3 hip = pose.worldPos[(size_t)r.thigh[i]];
        const Vec3 pole = knee[i] - lerp(hip, ankle[i], 0.5f) + fwd * (0.25f * fold);
        solveTwoBoneIK(pose, sk, r.thigh[i], r.calf[i], ankle[i], pole, r.thighLen, r.calfLen, 1.0f);
        pose.localRot[(size_t)r.foot[i]] = conjugate(pose.worldRot[(size_t)r.calf[i]]) * sole[i];
    }
    pose.computeWorld(sk);
}

// ---------------------------------------------------------------------------
//  The air
// ---------------------------------------------------------------------------
void AirBody::air(const JumpState& hop, const CharacterState& cs, int lead, float arms, float dt, Pose& pose) {
    if (!m_rig) return;
    const HumanRig& r = *m_rig;
    const float k = r.scale;
    const bool first = !m_up || hop.tookOff;
    if (first) {
        m_up = true;
        m_t = 0.0f;
        m_run = saturate((cs.speed / k - 0.5f) / 4.6f);
        m_wheel = 0.4f;
        m_side = lead < 0 ? 1 : lead;
        m_landT = 9.0f;
    }
    m_t += dt;
    const float h = std::max(hop.height, 0.0f);
    const float left = (hop.vy + std::sqrt(std::max(hop.vy * hop.vy + 2.0f * kG * h, 0.0f))) / kG;
    const float down = std::sqrt(std::max(hop.vy * hop.vy + 2.0f * kG * h, 0.0f));
    const float whole = m_t + left;
    const int L = m_side, R = 1 - m_side;
    const float run = m_run, stand = 1.0f - smoothstep01(run / 0.22f);

    // Where the eyes go: the spot he is going to come down on, well ahead at a run.
    const float ahead = std::max(cs.speed * left, 0.0f) + 0.9f + 2.2f * run;
    const float nod = clampf(std::atan2(h + 0.35f, ahead), 0.0f, 0.95f);

    // --- the push: everything long, the arms on their way up ---
    Hold push;
    push.lean = 0.05f + 0.14f * run;
    push.bend = -0.06f;
    push.nod = 0.5f * nod;
    push.hip[L] = lerpf(0.10f, 1.05f, run) * (1.0f - stand) - 0.06f * stand;
    push.knee[L] = lerpf(0.35f, 1.25f, run) * (1.0f - stand) + 0.10f * stand;
    push.hip[R] = lerpf(-0.12f, -0.52f, run) * (1.0f - stand) - 0.06f * stand;
    push.knee[R] = lerpf(0.10f, 0.22f, run) * (1.0f - stand) + 0.10f * stand;
    push.toe[L] = lerpf(0.55f, 0.10f, run); push.toe[R] = 0.75f;
    push.raise[L] = lerpf(1.75f, -0.55f, 1.0f - stand);
    push.raise[R] = lerpf(1.85f, 1.05f, 1.0f - stand);
    push.elbow[L] = lerpf(0.55f, 1.15f, 1.0f - stand); push.elbow[R] = lerpf(0.50f, 1.05f, 1.0f - stand);
    push.spread[0] = push.spread[1] = 0.22f;
    push.twist = 0.22f * run * (L == 1 ? 1.0f : -1.0f);

    // --- the top: a stand gathers its knees, a run is a long stride ---
    Hold top;
    top.lean = 0.10f + 0.10f * run;
    top.bend = 0.14f * stand + 0.05f;
    top.nod = nod;
    top.hip[L] = lerpf(0.75f, 1.20f, run); top.knee[L] = lerpf(1.10f, 0.70f, run);
    top.hip[R] = lerpf(0.10f, -0.42f, run); top.knee[R] = lerpf(0.80f, 1.00f, run);
    for (int i = 0; i < 2; ++i) {
        const float d = i == 0 ? 0.05f : -0.05f;              // never the mirror image
        top.hip[i] = lerpf(top.hip[i], 0.82f + d, stand);
        top.knee[i] = lerpf(top.knee[i], 1.28f - d, stand);
        top.toe[i] = lerpf(0.45f, 0.40f, stand);
        top.splay[i] = 0.05f + 0.04f * stand;
        top.spread[i] = lerpf(0.42f + 0.20f * run, 0.60f, stand);
    }
    const float pace = smoothstep01(run / 0.6f);
    top.raise[L] = lerpf(lerpf(-0.05f, -0.55f, pace), 0.95f, stand); top.elbow[L] = lerpf(0.75f, 0.70f, stand);
    top.raise[R] = lerpf(lerpf(0.50f, 1.15f, pace), 1.05f, stand);   top.elbow[R] = lerpf(0.80f, 0.65f, stand);
    for (int i = 0; i < 2; ++i) top.spread[i] += 0.30f * (1.0f - stand) * (1.0f - pace);
    if (hop.falling) {                       // stepped off, not jumped: the arms go out for the balance
        const float s = 1.0f - 0.6f * pace;
        for (int i = 0; i < 2; ++i) {
            top.raise[i] = lerpf(top.raise[i], i == L ? 0.35f : 0.60f, s);
            top.spread[i] = lerpf(top.spread[i], i == L ? 1.15f : 1.00f, s);
            top.elbow[i] = lerpf(top.elbow[i], 0.60f, s);
        }
        top.hip[L] *= lerpf(0.75f, 1.0f, pace);
    }
    // Nothing hangs still in the air: the stride goes on opening, the arms sink.
    const float on = clampf(m_t / std::max(whole, 0.2f), 0.0f, 1.0f) - 0.5f;
    top.hip[L] -= 0.30f * on; top.knee[L] -= 0.55f * on * (1.0f - stand);
    top.hip[R] -= 0.20f * on * (1.0f - stand); top.knee[R] += 0.35f * on * (1.0f - stand);
    for (int i = 0; i < 2; ++i) { top.raise[i] -= 0.45f * on; top.spread[i] += 0.30f * on; }
    top.twist = 0.26f * run * (L == 1 ? 1.0f : -1.0f);

    // --- the reach: legs out under him, knees not locked, arms out for the balance ---
    const float hard = saturate((down - 4.0f) / 3.5f);        // from a height both feet come down
    const float both = std::max(stand, hard);
    Hold reach;
    reach.lean = lerpf(0.10f, 0.02f, run) + 0.10f * hard;
    reach.bend = 0.10f + 0.12f * hard;
    reach.nod = nod;
    // At a run the foot is already coming back under him when it meets the ground.
    reach.hip[L] = lerpf(0.42f, 0.36f, run); reach.knee[L] = lerpf(0.28f, 0.22f, run);
    reach.hip[R] = lerpf(0.05f, -0.12f, run); reach.knee[R] = lerpf(0.55f, 1.35f, run);
    for (int i = 0; i < 2; ++i) {
        const float d = i == L ? 0.09f : -0.05f;
        reach.hip[i] = lerpf(reach.hip[i], 0.34f + d + 0.16f * run, both);
        reach.knee[i] = lerpf(reach.knee[i], 0.40f + 0.6f * d, both);
        reach.toe[i] = lerpf(i == L ? -0.12f : 0.50f, 0.18f, both);
        reach.splay[i] = 0.06f + 0.05f * both;
        reach.spread[i] = lerpf(0.45f, 0.78f, both);
        reach.elbow[i] = lerpf(0.90f, 0.55f, both);
    }
    reach.raise[L] = lerpf(-0.25f, 0.62f, both); reach.raise[R] = lerpf(0.75f, 0.52f, both);
    reach.twist = 0.12f * run * (1.0f - both) * (L == 1 ? 1.0f : -1.0f);

    // --- nothing under him for a long time: he fights for something to hold ---
    Hold wild;
    m_wheel += TWO_PI * 1.55f * dt;
    wild.lean = 0.18f; wild.bend = 0.10f; wild.nod = nod;
    for (int i = 0; i < 2; ++i) {
        const float a = m_wheel + (i == L ? 0.0f : 2.3f), b = 0.92f * m_wheel + (i == L ? PI : 0.0f);
        wild.raise[i] = 1.55f - 1.35f * std::cos(a);
        wild.spread[i] = 1.00f - 0.60f * std::sin(a);
        wild.elbow[i] = 0.45f + 0.25f * std::sin(a + 0.8f);
        wild.hip[i] = 0.50f + 0.75f * std::sin(b);
        wild.knee[i] = 0.95f + 0.62f * std::sin(b - 1.1f);
        wild.splay[i] = 0.12f;
        wild.toe[i] = 0.30f;
    }

    // The fall he will not land on his feet: over he goes, arms out before the face.
    Hold flat = wild;
    flat.bend = -0.10f;
    for (int i = 0; i < 2; ++i) {
        flat.raise[i] = 1.80f + 0.60f * std::sin(m_wheel + (float)i * 2.0f);
        flat.spread[i] = 0.55f; flat.elbow[i] = 0.55f;
        flat.hip[i] = lerpf(wild.hip[i], 0.25f, 0.3f);
        flat.knee[i] = lerpf(wild.knee[i], 0.70f, 0.3f);
    }

    const float off = hop.falling ? 0.5f : 1.0f;              // no push in a step off an edge
    // From a stand the legs are pushed out long before the knees come up.
    const float toTop = smoothstep01((m_t - lerpf(0.05f, 0.13f, stand) * off) / 0.24f);
    Hold want = mix(push, top, hop.falling ? std::max(toTop, 0.35f) : toTop);
    const float high = smoothstep01((whole - 0.58f) / 0.42f) * (hop.falling ? 1.0f : smoothstep01((down - 6.0f) / 1.5f));
    want = mix(want, wild, high * smoothstep01((m_t - 0.12f) / 0.25f));
    const bool lost = down > speedOf(cfg.down);
    const float over = lost ? smoothstep01((m_t - 0.35f) / std::max(whole - 0.45f, 0.2f)) : 0.0f;
    if (lost) {
        flat.lean = 1.05f * over;
        want = mix(want, flat, over);
        want.lean = lerpf(0.18f, 1.05f, over) * high;
        want.nod = nod + 0.35f * over;
    } else {
        const float early = std::max(lerpf(0.24f, 0.32f, hard), 0.44f * run * (1.0f - hard));
        want = mix(want, reach, 1.0f - smoothstep01((left - 0.05f) / early));
    }

    // Springs, so that a change of plan (a roof below, a longer way down) is a move.
    float* w = &want.lean;
    for (int i = 0; i < kHold; ++i) {
        if (first) m_ch[i].reset(w[i]);
        w[i] = m_ch[i].updateCritical(w[i], 6.5f, dt);
    }

    // The point the jumper throws is the sole at take-off and at the landing. In
    // between it is the hips that keep to it, and the feet come up under them.
    float low = 1.0e9f;
    for (int i = 0; i < 2; ++i) {
        const float leg = r.thighLen * std::cos(want.hip[i]) + r.calfLen * std::cos(want.hip[i] - want.knee[i]);
        const float a = clampf(want.toe[i], -0.4f, 0.8f);
        low = std::min(low, -(leg + r.ankleHeight * std::cos(a) + std::max(r.plan.ballZ * std::sin(a), 0.0f)));
    }
    const float hipUp = r.hipHeight - (r.thighLen + r.calfLen + r.ankleHeight);   // joint below the pelvis bone
    const float bound = std::max(1.0f - smoothstep01(left / 0.24f), hop.falling ? 0.0f : 1.0f - smoothstep01(m_t / 0.14f));
    const float hips = lerpf(r.hipHeight, -low + hipUp, lost ? 0.0f : bound);
    m_whole = whole;
    write(want, cs.pos, cs.yaw, hips, pose, arms > 0.5f);

    // The foot he leaves an edge with is still over it as he goes down: it stays on
    // the edge till the heel is past, and does not drop through the corner.
    if (first) for (int i = 0; i < 2; ++i) { m_lift[i] = 0.0f; m_liftCh[i].reset(0.0f); }
    const Vec3 fwd(std::sin(cs.yaw), 0.0f, std::cos(cs.yaw));
    for (int i = 0; i < 2; ++i) {
        const Vec3 a = pose.worldPos[(size_t)r.foot[i]];
        const Quat q = pose.worldRot[(size_t)r.foot[i]];
        float in = -1.0f;
        for (float z : { -0.055f * k, r.plan.ballZ }) {
            const Vec3 p = a + rotate(q, Vec3(0.0f, -r.ankleHeight, z));
            in = std::max(in, height(p.x, p.z, p.y) - p.y);
        }
        // A straight leg folds with the root of what it is shortened by, so a foot met all
        // at once throws the knee out in a frame. It begins a little above the floor.
        const float soft = 0.025f * k;
        if (in < soft) in = in > -soft ? (in + soft) * (in + soft) / (4.0f * soft) : 0.0f;
        // Deep at once is a wall beside him, not a floor he was on.
        if (in > 0.35f * k || in > std::max(m_lift[i] + 0.06f * k + 3.0f * dt, 0.12f * k)) in = 0.0f;
        // Up with the edge, down again as a leg that is let go of.
        const float free = m_liftCh[i].updateCritical(0.0f, 3.2f, dt);
        if (in >= free) m_liftCh[i].reset(in);
        m_lift[i] = std::max(in, free);
        if (m_lift[i] < 0.002f) { m_lift[i] = 0.0f; continue; }
        const Vec3 hip = pose.worldPos[(size_t)r.thigh[i]], knee = pose.worldPos[(size_t)r.calf[i]];
        const Vec3 to = a + Vec3(0.0f, m_lift[i], 0.0f);
        solveTwoBoneIK(pose, r.skel, r.thigh[i], r.calf[i], to, knee - lerp(hip, a, 0.5f) + fwd * 0.2f, r.thighLen, r.calfLen, 1.0f);
        pose.localRot[(size_t)r.foot[i]] = conjugate(pose.worldRot[(size_t)r.calf[i]]) * q;
    }
    pose.computeWorld(r.skel);
}

// ---------------------------------------------------------------------------
//  The touch
// ---------------------------------------------------------------------------
AirLanding AirBody::choose(float down, float along, float limp) const {
    // A hop of his own (4.9 m/s at the most) is nothing even to a lame one.
    if (down <= std::max(speedOf(cfg.knees) * lerpf(1.0f, 0.75f, saturate(limp)), 4.9f)) return AirLanding::Knees;
    if (down > speedOf(cfg.down)) return AirLanding::Fall;
    return along >= cfg.run && limp < 0.6f ? AirLanding::Roll : AirLanding::Hands;
}

AcroWorld AirBody::world() const {
    AcroWorld w;
    w.groundY = m_feet.y;
    w.heightFn = m_fn;
    w.heightUser = m_user;
    w.boxes = m_boxes;
    w.count = m_count;
    return w;
}

bool AirBody::begin(AirLanding kind, const CharacterState& cs, float down, const Pose& pose) {
    if (!m_rig || (kind != AirLanding::Roll && kind != AirLanding::Hands)) return false;
    m_landT = 9.0f;
    m_up = false;
    m_done = false;
    m_age = m_rush = 0.0f;
    m_yaw = cs.yaw;
    m_at = m_feet = cs.pos;
    m_vel = cs.velocity;
    m_hard = saturate((down - speedOf(cfg.knees)) / (speedOf(cfg.down) - speedOf(cfg.knees)));
    if (kind == AirLanding::Hands) {
        m_own = Own::Hands;
        m_slide = std::min(cs.speed, 2.2f);
        return true;
    }
    RollStart s;
    s.drawn = true;
    s.entry = RollEntry::Feet;
    s.from = &pose;
    s.comVel = Vec3(cs.velocity.x, -down, cs.velocity.z);
    s.yaw = cs.yaw;
    s.heading = std::atan2(cs.velocity.x, cs.velocity.z);
    s.keep = cfg.keep;
    s.vigour = lerpf(1.0f, 0.80f, m_hard);
    if (!m_roll.begin(s, world())) return false;
    m_own = Own::Roll;
    m_side = m_roll.shoulder();
    return true;
}

bool AirBody::dive(const CharacterState& cs, const Vec3& way, const Pose& pose) {
    if (!m_rig || owns()) return false;
    RollStart s;
    s.drawn = true;
    s.from = &pose;
    s.comVel = cs.velocity;
    s.yaw = cs.yaw;
    // Ahead and to either side. Nobody throws himself backwards blind: with the
    // stick behind him he goes over the shoulder nearest to it.
    s.heading = cs.yaw;
    if (lengthSq(way) > 0.01f) s.heading += clampf(wrapPi(std::atan2(way.x, way.z) - cs.yaw), -HALF_PI, HALF_PI);
    s.pushSpeed = std::max(cs.speed, 3.4f * m_rig->scale);
    s.keep = 0.80f;
    m_feet = m_at = cs.pos;
    m_yaw = cs.yaw;
    m_vel = cs.velocity;
    m_done = false;
    if (!m_roll.begin(s, world())) return false;
    m_own = Own::Roll;
    m_side = m_roll.shoulder();
    return true;
}

bool AirBody::hitWall(Vec3& normal, float& into) const {
    if (m_roll.end() != RollEnd::HitWall) return false;
    normal = m_roll.wallNormal();
    into = std::max(-dot(m_roll.velocity(), normal), 0.0f);
    return true;
}

void AirBody::update(float dt, Pose& pose, bool hurry) {
    if (!owns()) return;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    m_rush = clampf(m_rush + (hurry && m_own == Own::Hands && m_age > 0.40f ? 6.0f : -6.0f) * dt, 0.0f, 1.0f);
    m_age += dt * (1.0f + 0.7f * m_rush);
    if (m_own == Own::Hands) { hands(dt, pose); return; }
    m_roll.update(dt, world(), pose);
    m_feet = m_roll.feet();
    m_yaw = m_roll.yaw();
    m_vel = m_roll.velocity();
    m_vel.y = 0.0f;
    if (!m_roll.active()) { m_own = Own::None; m_done = true; }
}

// Down on hands and knees and up again. A path: where the hips go, where the
// palms and the toes stand; the limbs are solved to them.
void AirBody::hands(float dt, Pose& pose) {
    const HumanRig& r = *m_rig;
    const Skeleton& sk = r.skel;
    const float k = r.scale;
    const Vec3 fwd(std::sin(m_yaw), 0.0f, std::cos(m_yaw)), right(std::cos(m_yaw), 0.0f, -std::sin(m_yaw));
    // What little speed there was goes on under the palms and dies.
    m_at += fwd * (m_slide * dt);
    m_slide *= std::exp(-7.0f * dt);
    if (m_age > 0.26f) m_slide = 0.0f;                   // the palms are down: they stay where they are

    //                      touch squat  knees  rest   foot   rise   stand
    const float slow = lerpf(0.85f, 1.15f, m_hard);
    const float T[7]     = { 0.0f, 0.14f, 0.32f, 0.32f + 0.22f * slow, 0.32f + 0.52f * slow, 0.32f + 0.80f * slow, 0.32f + 1.14f * slow };
    const float hipY[7]  = { 0.86f, 0.51f, 0.52f, 0.51f, 0.56f, 0.74f, 0.985f };      // of hipHeight
    const float hipZ[7]  = { 0.00f,-0.02f, 0.24f, 0.25f, 0.28f, 0.38f, 0.46f };
    const float lean[7]  = { 0.12f, 0.80f, 1.22f, 1.20f, 0.88f, 0.55f, 0.06f };
    const float bend[7]  = { 0.10f, 0.40f, 0.35f, 0.42f, 0.35f, 0.25f, 0.03f };
    const float nod[7]   = { 0.70f, 0.90f, 1.35f, 1.45f, 0.70f, 0.25f, 0.00f };
    const float palm[7]  = { 0.00f, 0.70f, 1.00f, 1.00f, 0.95f, 0.00f, 0.00f };       // hands on the ground
    const float kneel[7] = { 0.00f, 0.15f, 1.00f, 1.00f, 1.00f, 0.55f, 0.00f };       // heels up, on the toes
    const float step[7]  = { 0.00f, 0.00f, 0.00f, 0.05f, 1.00f, 1.00f, 1.00f };       // the front foot
    const float close[7] = { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.35f, 1.00f };       // the other one comes up to it
    const float t = m_age;
    const auto at = [&](const float* v) { return acro::track(T, v, 7, t); };
    const int f = m_side;

    Hold h;
    h.lean = at(lean); h.bend = at(bend); h.nod = at(nod);
    for (int i = 0; i < 2; ++i) {
        const float up = saturate(1.0f - at(palm));
        h.raise[i] = lerpf(1.2f, 0.35f + 0.25f * (h.lean), up);
        h.elbow[i] = lerpf(0.35f, 0.55f, up);
        h.spread[i] = 0.18f + 0.25f * up * saturate(1.0f - t / T[1]);
    }
    const Vec3 pos(m_at.x, height(m_at.x, m_at.z, m_at.y), m_at.z);
    write(h, pos, m_yaw, at(hipY) * r.hipHeight, pose, true);
    pose.localPos[(size_t)r.pelvis].z = at(hipZ) * k;
    pose.computeWorld(sk);

    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        const bool front = i == f;
        // Feet: where they landed, up on the toes, then one after the other forward.
        const float go = front ? at(step) : at(close);
        const float z0 = front ? 0.03f : -0.05f, z1 = front ? 0.46f : 0.42f;
        const float heel = std::max(front ? at(kneel) * (1.0f - go) : at(kneel), 0.0f);
        const float lift = 0.10f * std::sin(PI * saturate(go)) * k;
        Vec3 a = pos + right * (side * (r.hipHalfWidth + 0.03f * k)) + fwd * (lerpf(z0, z1, go) * k);
        a.y = height(a.x, a.z, pos.y);
        const float tip = 0.95f * heel;
        const Quat sole = Quat::rotY(m_yaw + side * 0.12f) * Quat::rotX(tip);
        // Turned about the ball, which stays where it is.
        const float b = r.plan.ballZ;
        a += Vec3(0.0f, (r.ankleHeight + 0.006f * k * heel) * std::cos(tip) + b * std::sin(tip) + lift, 0.0f) +
             fwd * (b * (1.0f - std::cos(tip)) + r.ankleHeight * std::sin(tip));
        const Vec3 pole = fwd * 1.0f + right * (side * 0.22f) - Vec3(0.0f, 0.55f * heel, 0.0f);
        solveTwoBoneIK(pose, sk, r.thigh[i], r.calf[i], a, pole, r.thighLen, r.calfLen, 1.0f);
        pose.computeWorld(sk);
        pose.localRot[(size_t)r.foot[i]] = conjugate(pose.worldRot[(size_t)r.calf[i]]) * sole;
        pose.localRot[(size_t)r.toe[i]] = Quat::rotX(-0.8f * tip);

        const float w = at(palm);
        if (w > 0.001f) {
            Vec3 p = pos + right * (side * 0.23f * k) + fwd * ((0.72f + (front ? 0.05f : -0.03f)) * k);
            p.y = height(p.x, p.z, pos.y) + 0.045f * k;
            solveTwoBoneIK(pose, sk, r.upperarm[i], r.lowerarm[i], p, right * (side * 0.7f) - fwd * 0.6f + Vec3(0, 0.1f, 0),
                           r.upperArmLen, r.forearmLen, smoothstep01(w));
            pose.computeWorld(sk);
            acro::handRot(r, pose, i, acro::palmOn(i, normalize(fwd + right * (side * 0.25f)), Vec3(0, 1, 0)), smoothstep01(w));
        }
    }
    pose.computeWorld(sk);
    m_feet = pos + fwd * (at(hipZ) * k);
    m_feet.y = height(m_feet.x, m_feet.z, pos.y);
    m_vel = Vec3();
    if (t >= T[6]) { m_own = Own::None; m_done = true; }
}

} // namespace pm
