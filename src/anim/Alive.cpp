#include "Alive.h"

namespace pm {

static inline Quat qPitchFwd(float a)  { return Quat::rotX(a); }   // + tips the up axis forward
static inline Quat qLeanRight(float a) { return Quat::rotZ(-a); }  // + tips the up axis to +X
static inline Quat qSwingFwd(float a)  { return Quat::rotX(-a); }  // + swings a down bone to +Z
static inline float sideOf(int i)      { return i == 0 ? -1.0f : 1.0f; }

// noise1 on a clock that may have been running all evening.
static float wob(double t) {
    return (float)(std::sin(t) * 0.5 + std::sin(t * 2.37 + 1.3) * 0.32 + std::sin(t * 4.71 + 2.7) * 0.18);
}
static float bump(float u) { return smootherstep01(u / 0.24f) * smootherstep01((1.0f - u) / 0.26f); }

static const float kIdleTime[(int)Alive::Idle::Count] = { 0.0f, 5.2f, 2.9f, 3.6f, 3.8f };

float Alive::Lag::step(float target, float hz, float z, float dt) {
    if (dt <= 0.0f) return x;
    const float w = TWO_PI * hz, rate = (target - to) / dt;
    // The path the thing settles on behind a moving target, then what is left
    // of the distance to that path.
    const float late = 2.0f * z * rate / w;
    const float y0 = x - (to - late), u0 = v - rate;
    float y, u;
    if (z < 0.999f) {
        const float wd = w * std::sqrt(1.0f - z * z), e = std::exp(-z * w * dt);
        const float c = std::cos(wd * dt), s = std::sin(wd * dt), b = (u0 + z * w * y0) / wd;
        y = e * (y0 * c + b * s);
        u = e * (u0 * c - (z * w * b + wd * y0) * s);
    } else {
        const float e = std::exp(-w * dt), b = u0 + w * y0;
        y = e * (y0 + b * dt);
        u = e * (u0 - w * b * dt);
    }
    x = target - late + y;
    v = rate + u;
    to = target;
    return x;
}

float Alive::rnd(float a, float b) {
    m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5;
    return a + (b - a) * (float)(m_rng & 0xFFFFFF) / 16777215.0f;
}

void Alive::init(const HumanRig* rig, uint32_t seed) {
    m_rig = rig;
    m_seed = seed ? seed : 1u;
    m_stand.init(rig->skel);
    reset();
}

void Alive::reset() {
    const HumanRig* rig = m_rig;
    const Config c = cfg;
    Pose keep = std::move(m_stand);
    const uint32_t seed = m_seed;
    *this = Alive();
    m_rig = rig; cfg = c; m_seed = seed; m_stand = std::move(keep);
    m_rng = seed * 2654435761u | 1u;
    m_t = rnd(0.0f, 40.0f);
    m_breathPhase = rnd(0.0f, 1.0f);
    m_loadTo = rnd(0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f;
    m_load.reset(m_loadTo * 0.4f);
    m_loadAt = m_t + rnd(cfg.holdMin, cfg.holdMax);
    m_idleAt = m_t + rnd(cfg.idleMin, cfg.idleMax);
    m_fixAt = m_t;
}

void Alive::play(Idle what) {
    m_idle = what;
    m_idleT0 = m_t;
    m_idleSide = rnd(0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f;
    m_idleW = 1.0f;
}

bool Alive::footOffset(int i, Vec3& off, float& yaw) const {
    off = m_foot[i].off;
    yaw = m_foot[i].yaw;
    return m_foot[i].t0 >= 0.0 || m_foot[i].given;      // on its way: may move
}

// ---------------------------------------------------------------------------
//  Everything that happens at a moment rather than every frame.
// ---------------------------------------------------------------------------
void Alive::clocks(const AliveInput& in, float dt) {
    const bool stands = m_ease > 0.85f && m_quiet > 0.6f;

    // The weight goes over to the other leg. Moving, the clock is put off, so
    // that nobody arrives somewhere and changes legs at once.
    if (!stands) m_loadAt = std::max(m_loadAt, m_t + 0.6 * cfg.holdMin);
    if (m_t >= m_loadAt) {
        const float s = m_loadTo >= 0.0f ? -1.0f : 1.0f;
        m_loadTo = s * rnd(0.82f, 1.0f);
        m_replant[s > 0.0f ? 0 : 1] = rnd(0.0f, 1.0f) < 0.75f;
        m_loadAt += rnd(cfg.holdMin, cfg.holdMax);
    }
    m_load.step(m_loadTo, 0.42f, 1.0f, dt);

    if (!stands || !in.calm) m_idleAt = std::max(m_idleAt, m_t + 0.45 * cfg.idleMin);
    if (m_t >= m_idleAt && m_idle == Idle::None) {
        // Never the same one twice running; the sleeve needs free hands.
        const int kinds = in.arms > 0.9f ? 4 : 3;
        int k = 1 + (int)(rnd(0.0f, 0.999f) * (float)kinds);
        if (k == m_idleLast) k = 1 + k % kinds;
        m_idleLast = k;
        play((Idle)k);
        m_idleAt += kIdleTime[k] + rnd(cfg.idleMin, cfg.idleMax);
    }
    // Called off, it lets go in a tenth of a second and is not taken up again.
    const bool off = m_quiet <= 0.0f || m_allow < 1.0f || !in.calm;
    if (m_idle != Idle::None) {
        m_idleW = moveTowards(m_idleW, off ? 0.0f : 1.0f, dt / 0.12f);
        if (m_t - m_idleT0 >= kIdleTime[(int)m_idle] || m_idleW <= 0.0f) m_idle = Idle::None;
    }

    // Breath. Air debt builds in seconds and is paid back over a minute or so.
    m_wind = damp(m_wind, in.effort, in.effort > m_wind ? 0.55f : 0.075f, dt);
    const float hz = lerpf(0.235f, 0.72f, std::pow(m_wind, 0.8f)) * (1.0f + 0.07f * wob(m_t * 0.21));
    m_breathPhase = wrap01(m_breathPhase + hz * dt);
    // In, out, and at rest a moment of nothing before the next one.
    const float pauseAt = lerpf(0.80f, 0.97f, m_wind), in01 = lerpf(0.38f, 0.45f, m_wind);
    const float p = m_breathPhase;
    m_breathNow = p < in01 ? smoothstep01(p / in01) : 1.0f - smoothstep01((p - in01) / (pauseAt - in01));
}

// ---------------------------------------------------------------------------
//  The feet: what this layer added to where the gait has them.
// ---------------------------------------------------------------------------
void Alive::feet(const CharacterState& cs, const Locomotion& loco, float dt) {
    const float k = m_rig->legScale;
    bool down = true;
    for (int i = 0; i < 2; ++i) {
        Foot& f = m_foot[i];
        const Locomotion::LegDebug& leg = loco.legDebug(i);
        if (f.seen && !leg.swinging && lengthXZ(leg.contact - f.was) > 0.35f) {
            f.off = Vec3(); f.yaw = 0; f.t0 = -1.0;      // carried off, not walked
        }
        f.was = leg.contact; f.seen = true;

        if (leg.swinging) {
            down = false;
            if (!f.given) {
                f.given = true; f.left0 = std::max(leg.left, 0.05f); f.gone = 0.0f;
                f.off0 = f.off; f.yaw0 = f.yaw; f.t0 = -1.0;
            }
            // All of it is back well before the sole comes down.
            f.gone = std::max(f.gone, 1.0f - leg.left / f.left0);
            const float s = 1.0f - smootherstep01(f.gone / 0.75f);
            f.off = f.off0 * s; f.yaw = f.yaw0 * s;
            f.lift *= s;
            m_replant[i] = true;
        } else {
            if (f.given) { f.given = false; f.off = Vec3(); f.yaw = 0; f.lift = 0; }
            if (f.t0 >= 0.0) {
                const float T = 0.46f, u = saturate((float)(m_t - f.t0) / T);
                const float s = smootherstep01((u - 0.12f) / 0.76f);
                f.off = lerp(f.from, f.to, s);
                f.yaw = lerpf(f.yawFrom, f.yawTo, s);
                f.lift = sq(std::sin(PI * u));
                if (u >= 1.0f) { f.t0 = -1.0; f.lift = 0.0f; }
            }
        }
    }

    const bool rests = down && !cs.hasInput && cs.speed < 0.12f && std::fabs(cs.angVel) < 0.35f;
    m_quiet = rests ? m_quiet + dt : 0.0f;

    // The leg without weight finds itself a place: a little nearer, a little
    // forward, the toes further out than the gait leaves them.
    const int loose = m_load.x > 0.0f ? 0 : 1;
    Foot& f = m_foot[loose];
    if (m_replant[loose] && std::fabs(m_load.x) > 0.70f && m_ease > 0.93f && m_quiet > 0.4f && f.t0 < 0.0) {
        m_replant[loose] = false;
        const float s = sideOf(loose);
        // The gait stands the left foot back and the right one forward.
        const Vec3 want(-s * rnd(0.010f, 0.034f) * k, 0.0f, (rnd(0.000f, 0.045f) - s * 0.020f) * k);
        // Kept in the world, so that a turn of the body does not drag the sole.
        f.from = f.off;
        f.to = rotate(Quat::rotY(cs.yaw), want);
        f.yawFrom = f.yaw;
        f.yawTo = s * rnd(0.07f, 0.26f);
        f.t0 = m_t;
    }
}

// ---------------------------------------------------------------------------
//  Where he looks. Angles are against the body's heading, pitch + up.
// ---------------------------------------------------------------------------
void Alive::look(const AliveInput& in, const CharacterState& cs, float dt) {
    const Vec3 ahead(std::sin(cs.yaw), 0.0f, std::cos(cs.yaw));
    const Vec3 to = normalizeSafe(in.look, ahead);
    float yaw = wrapPi(std::atan2(to.x, to.z) - cs.yaw);
    float pitch = std::asin(clampf(to.y, -1.0f, 1.0f));

    // A camera left alone stops being an order: he looks about by himself.
    const float turned = length(to - m_lookWas) / dt;
    m_lookWas = to;
    m_stillLook = turned > 0.06f ? 0.0f : m_stillLook + dt;
    const float free = m_ease * (in.lookAt ? 0.22f : smoothstep01((m_stillLook - 1.2f) / 1.5f));
    m_wander = damp(m_wander, free, 3.0f, dt);
    while (m_t >= m_fixAt) {
        // Long ones and short ones; mostly close to where he looked before.
        const bool far = rnd(0.0f, 1.0f) < 0.28f;
        m_fixYaw = rnd(-1.0f, 1.0f) * (far ? 0.55f : 0.17f);
        m_fixPitch = rnd(-0.10f, 0.05f);
        m_fixAt += rnd(0.0f, 1.0f) < 0.35f ? rnd(0.5f, 1.1f) : rnd(1.6f, 4.2f);
    }

    // Nobody looks behind himself for long. What is behind is let go of smoothly,
    // so that a camera going round him never throws the head from side to side.
    const float hold = 1.0f - smoothstep01((std::fabs(yaw) - 1.75f) / 0.70f);
    yaw = clampf(yaw, -1.35f, 1.35f) * hold;
    pitch = clampf(pitch, -0.70f, 0.55f) * lerpf(0.4f, 1.0f, hold);
    // The camera looks down on a man; he does not stare at the ground for it.
    if (!in.lookAt) pitch *= 0.45f;
    yaw += m_fixYaw * m_wander;
    pitch += m_fixPitch * m_wander;

    if (m_idle == Idle::LookRound) {
        const float u = (float)(m_t - m_idleT0) / kIdleTime[(int)m_idle];
        const float a = u < 0.42f ? 0.85f : (u < 0.84f ? -0.70f : 0.0f);
        const float w = m_idleW * (u < 0.84f ? 1.0f : 0.0f);
        yaw = lerpf(yaw, m_idleSide * a, w);
        pitch = lerpf(pitch, 0.02f, w);
    } else if (m_idle == Idle::Sleeve) {
        const float u = (float)(m_t - m_idleT0) / kIdleTime[(int)m_idle];
        if (u > 0.06f && u < 0.76f && lengthSq(m_sleeveAt) > 0.0f) {
            const Vec3 d = normalizeSafe(m_sleeveAt, ahead);
            yaw = wrapPi(std::atan2(d.x, d.z) - cs.yaw);
            pitch = std::asin(clampf(d.y, -1.0f, 1.0f)) * 0.85f;
        }
    } else if (m_idle == Idle::Neck) {
        pitch -= 0.06f * m_idleW;
    }
    yaw = clampf(yaw, -1.45f, 1.45f);
    pitch = clampf(pitch, -0.95f, 0.55f);

    if (std::fabs(yaw - m_wantYaw) + std::fabs(pitch - m_wantPitch) > 0.30f) m_gaze.jump = 1.0f;
    m_gaze.jump = moveTowards(m_gaze.jump, 0.0f, dt / 0.15f);
    m_wantYaw = yaw; m_wantPitch = pitch;

    // Small shifts are for the eyes, large ones take the head and the chest along.
    const float far = smoothstep01(std::fabs(yaw) / 0.70f);
    m_eyeYaw.step(yaw, 4.5f, 1.0f, dt);
    m_eyePitch.step(pitch, 4.5f, 1.0f, dt);
    m_headYaw.step(yaw * lerpf(0.42f, 0.84f, far), 0.95f, 0.92f, dt);
    m_headPitch.step(pitch * 0.62f, 0.95f, 0.92f, dt);
    m_chestYaw.step(yaw * 0.24f * far, 0.55f, 1.0f, dt);
}

// ---------------------------------------------------------------------------
//  Arms that hang: they keep to the vertical while the chest tilts and breathes.
// ---------------------------------------------------------------------------
static float insideCapsule(const Vec3& p, const Vec3& a, const Vec3& b, float r) {
    const Vec3 ab = b - a;
    const float t = saturate(dot(p - a, ab) / std::max(lengthSq(ab), 1.0e-6f));
    return r - length(p - (a + ab * t));
}

void Alive::hangArms(Pose& p, float arms, const Pose& under) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const Quat chest = p.worldRot[rig.chest];
    const Quat plumb = Quat::rotY(quatYawOf(chest));
    const Vec3 forward = rotate(chest, Vec3(0, 0, 1));

    const Vec3 thighFlesh = rig.plan.at(BodyZone::Thigh), hipFlesh = rig.plan.at(BodyZone::Pelvis);
    const float thighR = 0.106f * std::max(thighFlesh.x, thighFlesh.z);
    const float hipR = 0.120f * hipFlesh.z, hipHalf = std::max(0.205f * hipFlesh.x - hipR, 0.0f);
    const float palm = 0.040f * rig.plan.at(BodyZone::Hand).x;
    const Vec3 mid = (p.worldPos[rig.thigh[0]] + p.worldPos[rig.thigh[1]]) * 0.5f;
    const Vec3 across = rotate(p.worldRot[rig.pelvis], Vec3(hipHalf, 0, 0));

    for (int i = 0; i < 2; ++i) {
        const float s = sideOf(i), loaded = s * m_load.x;
        const float drift = wob(m_t * 0.47 + 3.7 * i);
        const float swing = -0.035f - 0.045f * loaded + 0.016f * drift;
        const float out = 0.155f + 0.030f * loaded;
        const float bend = 0.300f - 0.070f * loaded + 0.022f * wob(m_t * 0.39 + 1.1 * i);

        const Quat clav = p.worldRot[rig.clav[i]];
        const Quat frame = slerp(clav, plumb, 0.72f);
        Quat upper = frame * qSwingFwd(swing) * Quat::rotZ(s * out) * Quat::rotY(-s * 0.16f);
        const Quat lower = qSwingFwd(bend) * Quat::rotZ(-s * 0.075f) * Quat::rotY(-s * 0.16f);
        const Quat hand = qSwingFwd(0.06f + 0.020f * drift) * Quat::rotZ(s * 0.05f);

        // Clear of the hip and the thigh, however the pelvis stands under it.
        const Vec3 shoulder = p.worldPos[rig.upperarm[i]];
        float need = 0.0f;
        for (int it = 0; it < 5; ++it) {
            const Quat u = Quat::axisAngle(forward, s * need) * upper;
            const Vec3 elbow = shoulder + rotate(u, sk.bones[rig.lowerarm[i]].bindLocalPos);
            const Vec3 wrist = elbow + rotate(u * lower, sk.bones[rig.hand[i]].bindLocalPos);
            const Vec3 at[3] = { lerp(elbow, wrist, 0.7f), wrist,
                                 wrist + rotate(u * lower * hand, Vec3(0, -0.085f * rig.handScale, 0)) };
            float worst = 0.0f;
            for (const Vec3& q : at) {
                worst = std::max(worst, insideCapsule(q, mid - across, mid + across, hipR + palm));
                for (int l = 0; l < 2; ++l)
                    worst = std::max(worst, insideCapsule(q, p.worldPos[rig.thigh[l]], p.worldPos[rig.calf[l]], thighR + palm));
            }
            if (worst < 0.001f) break;
            need = std::min(need + worst / std::max(length(wrist - shoulder), 0.05f) * 1.1f, 0.45f);
        }
        upper = Quat::axisAngle(forward, s * need) * upper;

        p.localRot[rig.upperarm[i]] = slerp(under.localRot[rig.upperarm[i]], conjugate(clav) * upper, arms);
        p.localRot[rig.lowerarm[i]] = slerp(under.localRot[rig.lowerarm[i]], lower, arms);
        p.localRot[rig.hand[i]]     = slerp(under.localRot[rig.hand[i]], hand, arms);
    }
}

// The right hand takes the left cuff, gives it two small pulls and lets go.
void Alive::sleeve(Pose& p, float w) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float u = saturate((float)(m_t - m_idleT0) / kIdleTime[(int)Idle::Sleeve]);
    const float left = w * bump(u);
    const float right = w * smootherstep01((u - 0.07f) / 0.24f) * smootherstep01((0.93f - u) / 0.22f);
    if (left <= 0.0f) { m_sleeveAt = Vec3(); return; }
    const Quat chest = p.worldRot[rig.chest];
    const Vec3 at = p.worldPos[rig.chest];
    const float a = rig.armScale, tug = 0.010f * a * sq(std::sin(PI * clampf((u - 0.36f) / 0.17f, 0.0f, 2.0f)));

    const Vec3 wrist = at + rotate(chest, Vec3(-0.030f, -0.225f, 0.285f) * a);
    solveTwoBoneIK(p, sk, rig.upperarm[0], rig.lowerarm[0], wrist,
                   rotate(chest, Vec3(-0.75f, -0.65f, -0.10f)), rig.upperArmLen, rig.forearmLen, left);
    p.computeWorld(sk);

    const Vec3 fore = normalizeSafe(p.worldPos[rig.hand[0]] - p.worldPos[rig.lowerarm[0]], Vec3(0, -1, 0));
    const Vec3 cuff = p.worldPos[rig.hand[0]] - fore * (0.052f * a - tug);
    const Vec3 hand = cuff + rotate(chest, Vec3(0.085f, 0.030f, 0.045f) * a);
    solveTwoBoneIK(p, sk, rig.upperarm[1], rig.lowerarm[1], hand,
                   rotate(chest, Vec3(0.75f, -0.65f, -0.10f)), rig.upperArmLen, rig.forearmLen, right);
    p.computeWorld(sk);
    const Quat grip = boneLook(normalizeSafe(cuff - hand, Vec3(-1, 0, 0)), rotate(chest, Vec3(0, 1, 0)));
    // As far as a wrist goes; the fingers do the rest.
    Quat bent = conjugate(p.worldRot[rig.lowerarm[1]]) * grip;
    const float far = 2.0f * std::acos(std::min(1.0f, std::fabs(bent.w)));
    bent = slerp(Quat::identity(), bent, std::min(1.0f, 0.85f / std::max(far, 0.01f)));
    p.localRot[rig.hand[1]] = slerp(p.localRot[rig.hand[1]], bent, right);
    m_sleeveAt = cuff - p.worldPos[rig.head];
}

// ---------------------------------------------------------------------------
//  The body at ease, built on the two ankles, and mixed over the pose by w.
// ---------------------------------------------------------------------------
void Alive::ease(const CharacterState& cs, const Locomotion& loco, const Vec3 ankle[2], float w,
                 float arms, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    Pose& s = m_stand;
    s.localPos = pose.localPos;
    s.localRot = pose.localRot;

    const float L = m_load.x, k = rig.legScale;
    const float limp = 1.0f - 0.6f * loco.limp();
    const float roll = -cfg.hipRoll * L * limp;

    // ---- pelvis: over the leg that carries, its hip up, the other hip forward
    const Quat facing = Quat::rotY(cs.yaw), back = conjugate(facing);
    const Vec3 root = s.localPos[rig.root];
    const Vec3 a0 = rotate(back, ankle[0] - root), a1 = rotate(back, ankle[1] - root);
    const float share = 0.5f + (cfg.hipShift - 0.5f) * L;
    Vec3 hip = lerp(a0, a1, share);
    hip.x += 0.0045f * k * wob(m_t * 0.83 + 0.4);
    hip.z = lerpf(0.5f * (a0.z + a1.z), hip.z, 0.55f) + (0.012f + 0.0065f * wob(m_t * 0.61 + 2.2)) * k;
    const Quat pelvis = Quat::rotY(0.075f * L * limp) * qPitchFwd(0.015f) * qLeanRight(roll);

    // As high as the legs let it: that is what makes the knee under it straight.
    const float reach = cfg.supportReach * (rig.thighLen + rig.calfLen);
    float top[2];
    for (int i = 0; i < 2; ++i) {
        const Vec3 h = rotate(pelvis, sk.bones[rig.thigh[i]].bindLocalPos), a = i == 0 ? a0 : a1;
        const float flat = sq(hip.x + h.x - a.x) + sq(hip.z + h.z - a.z);
        top[i] = a.y - h.y + std::sqrt(std::max(sq(reach) - flat, 0.0f));
    }
    // The lower of the two, without a corner where they change over.
    const float gap = top[0] - top[1], soft = 0.004f * k;
    hip.y = 0.5f * (top[0] + top[1] - std::sqrt(gap * gap + soft * soft));
    s.localPos[rig.pelvis] = hip;
    s.localRot[rig.pelvis] = pelvis;

    // ---- spine: bends back over the leg and leaves the shoulders the other way
    const float hunch = loco.hunch();
    const float bow = 0.05f * m_wind;
    const float side = cfg.chestRoll * L * limp - roll;
    const float turn = m_chestYaw.x - 0.115f * L * limp;
    const float share3[3] = { 0.42f, 0.34f, 0.24f }, arch[3] = { -0.055f, 0.020f, 0.060f };
    const int bones[3] = { rig.spine1, rig.spine2, rig.chest };
    for (int i = 0; i < 3; ++i)
        s.localRot[bones[i]] = Quat::rotY(turn * share3[2 - i]) * qPitchFwd(arch[i] + hunch * 0.42f + bow)
                             * qLeanRight(side * share3[i]);
    s.computeWorld(sk);

    // ---- neck and head: held level, whatever is under them
    float tilt = -0.022f * L + 0.022f * wob(m_t * 0.33 + 5.0);
    float drop = 0.02f + 0.5f * hunch + 0.06f * m_wind;
    if (m_idle == Idle::Neck) {
        const float u = saturate((float)(m_t - m_idleT0) / kIdleTime[(int)m_idle]);
        tilt += m_idleSide * 0.20f * m_idleW * (smootherstep01(u / 0.25f) - 2.0f * smootherstep01((u - 0.40f) / 0.27f)
                                                + smootherstep01((u - 0.78f) / 0.22f));
        drop += 0.10f * m_idleW * bump(u);
    }
    const Quat face = facing * Quat::rotY(m_headYaw.x + 0.020f * wob(m_t * 0.51)) *
                      qPitchFwd(drop - m_headPitch.x + 0.012f * wob(m_t * 0.44 + 9.0)) * qLeanRight(tilt);
    const Quat bend = conjugate(s.worldRot[rig.chest]) * face;
    s.localRot[rig.neck] = slerp(Quat::identity(), bend, 0.42f);
    s.localRot[rig.head] = conjugate(s.localRot[rig.neck]) * bend;

    // ---- shoulders
    float up = 0.0f, rear = 0.0f;
    if (m_idle == Idle::Shoulders) {
        // Up, back, down, twice, the second one smaller.
        const float u = saturate((float)(m_t - m_idleT0) / kIdleTime[(int)m_idle]);
        const float a = TWO_PI * 2.0f * smoothstep01(u), g = m_idleW * smoothstep01(u / 0.12f)
                      * smoothstep01((1.0f - u) / 0.25f) * lerpf(1.0f, 0.6f, u);
        up = 0.15f * (1.0f - std::cos(a)) * g;
        rear = 0.16f * -std::sin(a) * g + 0.05f * g;
        s.localRot[rig.chest] = s.localRot[rig.chest] * qPitchFwd(-0.045f * g);
    }
    for (int i = 0; i < 2; ++i) {
        const float o = sideOf(i);
        s.localRot[rig.clav[i]] = Quat::rotY(o * (rear - 0.03f)) * Quat::rotZ(o * (up - 0.035f));
    }
    s.computeWorld(sk);
    hangArms(s, arms, pose);
    s.computeWorld(sk);
    if (m_idle == Idle::Sleeve) sleeve(s, m_idleW * arms);
    else m_sleeveAt = Vec3();

    // ---- over the pose
    pose.localPos[rig.pelvis] = lerp(pose.localPos[rig.pelvis], s.localPos[rig.pelvis], w);
    for (int b = rig.pelvis; b <= rig.handEnd[1]; ++b)
        pose.localRot[b] = slerp(pose.localRot[b], s.localRot[b], w);
}

// The gait's own solve, for ankles that stay where they are.
void Alive::legs(const Vec3 ankle[2], const Quat foot[2], const Vec3 knee[2], float yaw, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float L1 = rig.thighLen, L2 = rig.calfLen, most = (L1 + L2) * 0.9985f;
    pose.computeWorld(sk);
    // A foot this layer has put somewhere else may be out of reach of hips that
    // the gait hung for its own.
    float low = 0.0f;
    for (int it = 0; it < 3; ++it) {
        float over = 0.0f;
        for (int i = 0; i < 2; ++i)
            over = std::max(over, length(ankle[i] - pose.worldPos[rig.thigh[i]] + Vec3(0, low, 0)) - most);
        if (over <= 1.0e-5f) break;
        low = std::min(low + over * 1.02f, 0.06f * rig.legScale);
    }
    if (low > 0.0f) {
        pose.localPos[rig.pelvis].y -= low;
        pose.computeWorld(sk);
    }
    for (int i = 0; i < 2; ++i) {
        const Vec3 hip = pose.worldPos[rig.thigh[i]], to = ankle[i] - hip;
        const float d = clampf(length(to), 0.12f * (L1 + L2), most);
        const Vec3 u = normalizeSafe(to, Vec3(0, -1, 0));
        const Vec3 ahead(std::sin(yaw), 0.0f, std::cos(yaw));
        const Vec3 toes = rotate(foot[i], Vec3(0, 0, 1));
        // The knee looks where it looked, drawn a little towards the toes; a leg
        // that is almost straight has no say of its own.
        const Vec3 was = knee[i] - hip;
        const Vec3 own = was - u * dot(was, u);
        const Vec3 pole = own * (4.0f / (L1 + L2)) + (ahead + toes) * 0.5f;
        const Vec3 v = normalizeSafe(pole - u * dot(pole, u), ahead);
        const float c = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
        const Vec3 bend = hip + u * (L1 * c) + v * (L1 * std::sqrt(std::max(0.0f, 1.0f - c * c)));
        pose.setWorldRot(sk, rig.thigh[i], boneLook(normalizeSafe(bend - hip, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.calf[i], boneLook(normalizeSafe(hip + u * d - bend, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.foot[i], foot[i]);
    }
}

void Alive::update(const AliveInput& in, const CharacterState& cs, const Locomotion& loco,
                   float dt, Pose& pose) {
    if (!m_rig) return;
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    dt = clampf(dt, 1.0e-4f, 0.1f);
    m_t += dt;

    m_allow = moveTowards(m_allow, in.allow > 0.5f ? 1.0f : 0.0f, dt / 0.15f);
    if (m_allow <= 0.0f) {
        // Somebody else's body. The lungs and the eyes stay his own.
        for (Foot& f : m_foot) f = Foot();
        m_easeLag.reset(0.0f); m_ease = 0.0f; m_quiet = 0.0f;
        m_idle = Idle::None;
        m_headNod.reset(0); m_headSway.reset(0); m_armLag.reset(0);
        m_armOut.reset(0); m_handLag.reset(0); m_shrug.reset(0);
    } else {
        feet(cs, loco, dt);
        // Hips over a foot that is in the air would be a fall.
        const float to = m_quiet > 0.10f ? saturate(1.0f - cs.crouch * 1.6f) : 0.0f;
        m_easeLag.step(to, to > m_easeLag.x ? cfg.standIn : cfg.standOut, 1.0f, dt);
        m_ease = saturate(m_easeLag.x);
    }
    clocks(in, dt);
    look(in, cs, dt);

    if (m_allow > 0.0f) {
        const float allow = smoothstep01(m_allow);
        const float w = smoothstep01(m_ease) * allow;
        const float run = saturate((cs.speed - 1.6f) / 2.4f);

        bool moved = false;
        Vec3 ankle[2], knee[2];
        Quat foot[2];
        pose.computeWorld(sk);
        for (int i = 0; i < 2; ++i) {
            const Foot& f = m_foot[i];
            const Vec3 sole = loco.legDebug(i).contact;
            const Quat turn = Quat::rotY(f.yaw * allow);
            ankle[i] = sole + rotate(turn, pose.worldPos[rig.foot[i]] - sole) + f.off * allow;
            ankle[i].y += 0.030f * rig.legScale * f.lift * allow;
            foot[i] = turn * pose.worldRot[rig.foot[i]] * Quat::rotX(0.22f * f.lift * allow);
            knee[i] = pose.worldPos[rig.calf[i]];
            moved = moved || lengthSq(f.off) > 0.0f || f.yaw != 0.0f || f.lift > 0.0f;
        }
        // The hips stay where they were while the first foot leaves: they are built
        // on where it stood, not on where it is going.
        for (int i = 0; i < 2; ++i)
            if (!loco.legDebug(i).swinging || w <= 0.0f)
                m_stood[i] = ankle[i] - Vec3(0, 0.030f * rig.legScale * m_foot[i].lift * allow, 0);
        if (w > 0.0f) ease(cs, loco, m_stood, w, in.arms, pose);
        if (w > 0.0f || moved) legs(ankle, foot, knee, cs.yaw, pose);

        // ---- breath: the ribs open, the collarbones ride up, the head stays
        const float deep = std::pow(m_wind, 0.8f);
        const float own = allow * lerpf(lerpf(0.8f, 0.25f, run), 1.0f, w);
        const float air = (m_breathNow - 0.42f) * own;
        const float open = air * lerpf(0.034f, 0.105f, deep), raise = air * lerpf(0.060f, 0.190f, deep);
        pose.localRot[rig.spine2] = pose.localRot[rig.spine2] * qPitchFwd(-open * 0.45f);
        pose.localRot[rig.chest]  = pose.localRot[rig.chest]  * qPitchFwd(-open * 0.55f);
        pose.localRot[rig.neck]   = qPitchFwd(open * 0.75f) * pose.localRot[rig.neck];

        // ---- late for the start, late for the stop
        const float cap = 9.0f * std::sqrt(rig.legScale);
        const float af = clampf(cs.accelFwd, -cap, cap) * allow;
        const float lat = clampf(cs.speed * cs.angVel, -cap, cap) * allow * lerpf(1.0f, 0.5f, run);
        const float nod  = m_headNod.step(-af * 0.0100f, 1.5f, 0.50f, dt);
        const float sway = m_headSway.step(-lat * 0.0070f, 1.5f, 0.55f, dt);
        const float arm  = m_armLag.step(-af * 0.0150f, 1.25f, 0.38f, dt);
        const float wide = m_armOut.step(-lat * 0.0110f, 1.25f, 0.45f, dt);
        const float hand = m_handLag.step(-af * 0.0140f, 1.9f, 0.32f, dt);
        const float lift = m_shrug.step(std::fabs(af) * 0.0060f, 1.8f, 0.45f, dt);
        pose.localRot[rig.neck] = qPitchFwd(nod * 0.4f) * qLeanRight(sway * 0.4f) * pose.localRot[rig.neck];
        pose.localRot[rig.head] = qPitchFwd(nod * 0.6f) * qLeanRight(sway * 0.6f) * pose.localRot[rig.head];
        for (int i = 0; i < 2; ++i) {
            const float s = sideOf(i);
            pose.localRot[rig.clav[i]] = Quat::rotZ(s * (raise + lift)) * pose.localRot[rig.clav[i]];
            if (in.arms <= 0.0f) continue;
            // Into the ribs an arm does not go.
            const float out = std::max(s * wide, -0.02f) * in.arms;
            // The arms hang from what the breath lifts.
            pose.localRot[rig.upperarm[i]] = qSwingFwd(arm * in.arms) * Quat::rotZ(s * (out - 0.7f * raise))
                                           * pose.localRot[rig.upperarm[i]];
            pose.localRot[rig.lowerarm[i]] = qSwingFwd(std::max(0.6f * arm, -0.08f) * in.arms) * pose.localRot[rig.lowerarm[i]];
            pose.localRot[rig.hand[i]] = qSwingFwd(clampf(hand, -0.30f, 0.30f) * in.arms) * pose.localRot[rig.hand[i]];
        }
        pose.computeWorld(sk);
    }

    // ---- the eyes: what the head has not done
    const float cp = std::cos(m_eyePitch.x), gy = cs.yaw + m_eyeYaw.x;
    const Vec3 at(std::sin(gy) * cp, std::sin(m_eyePitch.x), std::cos(gy) * cp);
    const Vec3 in01 = rotate(conjugate(pose.worldRot[rig.head]), at);
    m_gaze.yaw = clampf(std::atan2(in01.x, in01.z), -0.60f, 0.60f);
    m_gaze.pitch = clampf(std::asin(clampf(in01.y, -1.0f, 1.0f)), -0.50f, 0.40f);
    const float c = std::cos(m_gaze.pitch);
    m_gaze.dir = rotate(pose.worldRot[rig.head],
                        Vec3(std::sin(m_gaze.yaw) * c, std::sin(m_gaze.pitch), std::cos(m_gaze.yaw) * c));
}

} // namespace pm
