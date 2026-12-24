#include "AnimalGait.h"
#include <cmath>

namespace pm {

static const float kG = 9.81f;

const char* gaitName(Gait g) {
    switch (g) {
        case Gait::Stand:  return "stand";
        case Gait::Walk:   return "walk";
        case Gait::Trot:   return "trot";
        case Gait::Canter: return "canter";
        case Gait::Gallop: return "gallop";
        case Gait::Bound:  return "bound";
        case Gait::Hop:    return "hop";
        case Gait::Fly:    return "fly";
        default:           return "glide";
    }
}

static inline float rnd01(uint32_t& s) {
    s = s * 1664525u + 1013904223u;
    return (float)((s >> 8) & 0xFFFFFF) / 16777215.0f;
}

// Critically damped scalar spring, the same one the human rig uses, kept local
// because the tail wants one per joint and a struct per joint is noise. Exact
// over dt for the same reason (core/Math.h): an explicit step of a 6 Hz tail
// runs away below 46 frames a second.
static inline void springTo(float& value, float& vel, float target, float freq, float dt) {
    const float omega = TWO_PI * freq;
    const float x = value - target;
    const float c = (vel + omega * x) * dt;
    const float decay = std::exp(-omega * dt);
    value = target + (x + c) * decay;
    vel = (vel - omega * c) * decay;
}

void AnimalGait::init(AnimalRig* rig, uint32_t seed) {
    m_rig = rig;
    m_rng = seed ? seed : 1u;
    m_legCount = rig->winged() ? 2 : 4;
    for (int i = 0; i < LegCount; ++i) {
        m_leg[i] = Leg();
        m_leg[i].side  = (i == LegFL || i == LegHL) ? -1.0f : 1.0f;
        m_leg[i].front = (i < 2);
    }
    m_phaseRnd = rnd01(m_rng);
    m_phase = m_phaseRnd;
    m_flap  = rnd01(m_rng);
}

void AnimalGait::reset(const AnimalState& st) {
    for (int i = 0; i < LegCount; ++i) {
        Vec3 a = legAnchor(st, i);
        m_leg[i].pos = m_leg[i].plant = m_leg[i].idleFrom = a;
        m_leg[i].fromRel = m_leg[i].toRel = Vec3();
        m_leg[i].anchor = a;
        m_leg[i].stance = true;
    }
    m_bodyY = st.standY();
    m_prevVel = st.vel;
    m_gait = Gait::Stand;
}

// ---------------------------------------------------------------------------
//  Which gait. The Froude number does the work: the same two numbers hold for
//  a rat and for a deer, and the leg length in them is what makes one of them
//  trot at 0.9 m/s and the other at 2.4.
// ---------------------------------------------------------------------------
void AnimalGait::chooseGait(const AnimalState& st, float dt) {
    m_gaitHold -= dt;
    const float speed = st.speed;
    const float hip = std::max(m_rig->hipY, 0.03f);
    m_froude = (speed * speed) / (kG * hip);

    Gait want;
    if (st.airborne)                want = (speed > cfg.glideSpeed && st.climb < 0.4f)
                                         ? Gait::Glide : Gait::Fly;
    else if (speed < 0.06f)         want = Gait::Stand;
    else if (m_rig->winged())       want = cfg.hopsOnGround ? Gait::Hop : Gait::Walk;
    else if (m_froude < cfg.walkFr) want = Gait::Walk;
    else if (m_froude < cfg.trotFr) want = Gait::Trot;
    else                            want = cfg.bounds ? Gait::Bound : Gait::Gallop;

    // A canter is the one gait that is a choice rather than a speed: it sits
    // between the trot and the gallop and an unhurried animal uses it.
    if (want == Gait::Gallop && m_froude < cfg.trotFr * 1.6f) want = Gait::Canter;

    if (want != m_gait) {
        // Hysteresis, so a body hovering on a transition speed does not
        // flicker between two footfall patterns every other frame.
        if (m_gaitHold <= 0.0f || want == Gait::Stand || m_gait == Gait::Stand) {
            m_gait = want;
            m_gaitHold = 0.35f;
        }
    }
}

void AnimalGait::footfallTable(Gait g, float* o, float& duty) const {
    // The footfall pattern is the gait. Offsets are fractions of one cycle.
    switch (g) {
        case Gait::Walk:   // lateral sequence: HL, FL, HR, FR
            o[LegFL] = 0.25f; o[LegFR] = 0.75f; o[LegHL] = 0.00f; o[LegHR] = 0.50f;
            duty = cfg.dutyWalk; break;
        case Gait::Trot:   // diagonal pairs
            o[LegFL] = 0.00f; o[LegFR] = 0.50f; o[LegHL] = 0.50f; o[LegHR] = 0.00f;
            duty = cfg.dutyTrot; break;
        case Gait::Canter: // three beat, leading on the right
            o[LegFL] = 0.52f; o[LegFR] = 0.66f; o[LegHL] = 0.00f; o[LegHR] = 0.14f;
            duty = lerpf(cfg.dutyTrot, cfg.dutyFast, 0.5f); break;
        case Gait::Gallop: // transverse gallop, hind pair then fore pair
            o[LegFL] = 0.50f; o[LegFR] = 0.60f; o[LegHL] = 0.00f; o[LegHR] = 0.10f;
            duty = cfg.dutyFast; break;
        case Gait::Bound:  // both hind feet together, past the front pair
            o[LegFL] = 0.48f; o[LegFR] = 0.51f; o[LegHL] = 0.00f; o[LegHR] = 0.03f;
            duty = cfg.dutyFast; break;
        case Gait::Hop:    // two legs, together
            o[LegFL] = 0.50f; o[LegFR] = 0.50f; o[LegHL] = 0.00f; o[LegHR] = 0.00f;
            duty = 0.42f; break;
        default:           // standing, or flying with the legs up
            o[LegFL] = o[LegFR] = o[LegHL] = o[LegHR] = 0.0f;
            duty = 1.0f; break;
    }
    // A bird that walks alternates its two legs like anything else.
    if (m_rig->winged() && g == Gait::Walk) {
        o[LegHL] = 0.0f; o[LegHR] = 0.5f;
        duty = cfg.dutyWalk;
    }
}

// A point of the body, given in body space, put down on the ground in world
// space. Yaw only - the lean and the bob of the trunk are handled separately.
Vec3 AnimalGait::bodyPoint(const AnimalState& st, float side, float z) const {
    const float x = side * m_rig->stanceHalfWidth;
    const float c = std::cos(st.yaw), s = std::sin(st.yaw);
    return Vec3(st.pos.x + x * c + z * s, st.standY(), st.pos.z - x * s + z * c);
}

Vec3 AnimalGait::legAnchor(const AnimalState& st, int leg) const {
    // Under the FOOT of the bind pose, not under the joint it hangs from: a
    // folded leg stands its paw well forward of its own hip, and putting the
    // anchor at the hip would ask every stride to start out of reach.
    const float z = (leg < 2) ? m_rig->frontPawZ : m_rig->hindPawZ;
    return bodyPoint(st, m_leg[leg].side, z) + m_leg[leg].jointFix;
}

void AnimalGait::stepLegs(const AnimalState& st, float dt) {
    float offs[LegCount];
    float duty = 1.0f;
    footfallTable(m_gait, offs, duty);

    // A foot may only stay down while the leg can still reach it. Stance
    // travel is duty * stride, half of it either side of the anchor, so once
    // the stride passes twice the excursion the foot HAS to leave early - and
    // that is exactly where the flight phase of a gallop comes from. Without
    // this the gait asks for a stance the leg cannot cover and the IK drags
    // the paw along the ground, which no amount of tuning elsewhere hides.
    if (m_gait != Gait::Stand && m_stride > 1e-3f) {
        float room = std::min(m_rig->frontExcursion, m_rig->hindExcursion);
        float maxDuty = 2.0f * room * 0.70f / m_stride;
        duty = clampf(std::min(duty, maxDuty), 0.14f, 0.95f);
    }
    m_duty = duty;

    const float h = m_rig->shoulderHeight;
    const float fast = saturate(m_froude / std::max(cfg.trotFr, 0.2f));
    const float stepH = cfg.stepHeightF * h * (0.35f + 0.85f * fast);
    const float cycleTime = (m_cadence > 0.05f) ? (1.0f / m_cadence) : 1.0f;
    const Vec3  fwd(std::sin(st.yaw), 0.0f, std::cos(st.yaw));
    const Vec3  travel = normalizeSafe(Vec3(st.vel.x, 0, st.vel.z), fwd);

    const int order4[4] = { LegFL, LegFR, LegHL, LegHR };
    const int order2[2] = { LegHL, LegHR };
    const int* order = (m_legCount == 2) ? order2 : order4;

    for (int n = 0; n < m_legCount; ++n) {
        const int i = order[n];
        Leg& g = m_leg[i];
        g.jointRef = bodyPoint(st, g.side, (i < 2) ? m_rig->shoulderZ : m_rig->hipZ);
        g.anchor = legAnchor(st, i);

        if (st.airborne) {          // in the air the legs are tucked, not placed
            g.stance = false;
            g.pos = g.anchor + Vec3(0, m_rig->hipY * 0.35f, 0);
            g.idleT = -1.0f;
            continue;
        }

        const float p = wrap01(m_phase + offs[i]);
        g.phase = p;
        const bool wantStance = (m_gait == Gait::Stand) || (p < duty);

        if (wantStance) {
            if (!g.stance) {                 // touchdown: lock the foot down
                g.plant = g.anchor + g.toRel;
                g.plant.y = st.standY();
                g.stance = true;
            }
            // While standing, a foot that has been left behind by a turn or a
            // shuffle picks itself up and is put back under its own joint.
            if (m_gait == Gait::Stand) {
                if (g.idleT >= 0.0f) {
                    g.idleT += dt;
                    float t = saturate(g.idleT / 0.26f);
                    g.pos = lerp(g.idleFrom, g.anchor, smootherstep01(t));
                    g.pos.y = st.standY() + stepH * 0.35f * std::sin(PI * t);
                    if (t >= 1.0f) { g.idleT = -1.0f; g.plant = g.anchor; g.pos = g.plant; }
                    continue;
                }
                bool anyStepping = false;
                for (int k = 0; k < LegCount; ++k) anyStepping |= (m_leg[k].idleT >= 0.0f);
                if (!anyStepping && lengthXZ(g.plant - g.anchor) > 0.30f * h) {
                    g.idleFrom = g.plant;
                    g.idleT = 0.0f;
                }
            }
            g.pos = g.plant;
            g.pos.y = st.standY();
        } else {
            if (g.stance) {                  // lift off
                g.fromRel = g.plant - g.anchor;
                g.fromRel.y = 0.0f;
                g.stance = false;
                g.idleT = -1.0f;
            }
            const float sw = saturate((p - duty) / std::max(1.0f - duty, 0.05f));
            // The foot is carried RELATIVE TO THE BODY. Half the stance travel
            // out in front is where it is aiming, which falls out of the cycle
            // rather than out of a lead distance somebody tuned - and because
            // the anchor moves with the body, the foot stays inside the leg at
            // every point of the swing instead of only at the two ends.
            Vec3 lead = travel * (duty * cycleTime * st.speed * 0.5f);
            g.toRel = (sw < 0.05f) ? lead : dampV(g.toRel, lead, 14.0f, dt);

            g.pos = g.anchor + lerp(g.fromRel, g.toRel, smootherstep01(sw));
            g.pos.y = st.standY() + stepH * std::sin(PI * sw);
        }
    }
}

// ---------------------------------------------------------------------------
void AnimalGait::poseBody(const AnimalState& st, float dt, Pose& pose) {
    const Skeleton& sk = m_rig->skel;
    pose.resetToBind(sk);

    const float h = m_rig->shoulderHeight;
    const float fast = saturate(m_froude / std::max(cfg.trotFr, 0.2f));

    // Vertical oscillation of the trunk. Two dips per cycle in a symmetric
    // gait, one big one through a gallop - it is the difference between an
    // animal running and an animal gliding along on wheels.
    float bobAmp = h * (0.012f + 0.030f * fast);
    float bob;
    if (m_gait == Gait::Gallop || m_gait == Gait::Bound || m_gait == Gait::Canter)
        bob = bobAmp * 1.4f * std::sin(TWO_PI * m_phase);
    else if (m_gait == Gait::Stand)
        bob = h * 0.002f * std::sin(m_time * 1.7f);       // breathing
    else
        bob = bobAmp * std::sin(TWO_PI * 2.0f * m_phase);

    float drop = cfg.standF;
    drop *= (1.0f - 0.22f * st.crouch - 0.10f * st.fear);
    if (st.lying) drop *= 0.30f;
    float targetY = st.standY() - (1.0f - drop) * h + bob;
    if (st.airborne) targetY = st.pos.y;
    m_bodyY = damp(m_bodyY, targetY, st.airborne ? 20.0f : 14.0f, dt);

    // Pitch from acceleration, roll from the turn - and for a flier both of
    // them come from the flight instead.
    float targetPitch, targetRoll;
    if (st.airborne) {
        targetPitch = -std::atan2(st.climb, std::max(st.speed, 0.5f)) * 0.7f;
        targetRoll  = st.bank;
    } else {
        float accelFwd = m_accel.x * std::sin(st.yaw) + m_accel.z * std::cos(st.yaw);
        targetPitch = clampf(-accelFwd * 0.020f, -0.22f, 0.22f)
                    + st.crouch * 0.10f + (st.feeding ? 0.05f : 0.0f);
        targetRoll  = clampf(-st.angVel * st.speed * cfg.bodyRollGain * 0.10f, -0.20f, 0.20f);
    }
    m_pitch = damp(m_pitch, targetPitch, 8.0f, dt);
    m_roll  = damp(m_roll,  targetRoll,  7.0f, dt);
    m_yawLag = damp(m_yawLag, clampf(st.angVel * 0.10f, -0.35f, 0.35f), 9.0f, dt);

    pose.localPos[m_rig->root] = Vec3(st.pos.x, m_bodyY, st.pos.z);
    pose.localRot[m_rig->root] = Quat::rotY(st.yaw) * Quat::rotX(m_pitch) * Quat::rotZ(m_roll);

    // The back. A galloping animal folds and extends its spine once per cycle -
    // that flexion is a real part of the stride length, not decoration.
    float gallop = (m_gait == Gait::Gallop || m_gait == Gait::Bound) ? 1.0f
                 : (m_gait == Gait::Canter ? 0.6f : 0.0f);
    float flex = cfg.spineFlex * gallop * std::sin(TWO_PI * m_phase + 0.6f);
    float curve = -m_yawLag;                 // the body bends into the turn
    pose.localRot[m_rig->pelvis] = Quat::rotX(flex * 0.35f) * Quat::rotY(curve * 0.30f);
    pose.localRot[m_rig->loin]   = Quat::rotX(-flex * 0.55f + st.crouch * 0.12f)
                                 * Quat::rotY(curve * 0.40f);
    pose.localRot[m_rig->chest]  = Quat::rotX(flex * 0.30f) * Quat::rotY(curve * 0.30f);
    pose.localRot[m_rig->withers]= Quat::rotX(flex * 0.20f);
}

void AnimalGait::poseHead(const AnimalState& st, float dt, Pose& pose) {
    const Skeleton& sk = m_rig->skel;

    // Carriage first: an alert animal lifts its head, a tired or feeding one
    // drops it, a frightened one lowers it and pulls it back.
    float carry = -0.28f * st.alert + 0.55f * (st.feeding ? 1.0f : 0.0f)
                + 0.22f * st.tired + 0.18f * st.fear + 0.30f * st.crouch;
    if (st.lying) carry += 0.25f;

    float wantYaw = 0.0f, wantPitch = carry;
    if (st.hasLook && !st.feeding) {
        Vec3 headPos = pose.worldPos[m_rig->head];
        Vec3 d = st.lookAt - headPos;
        float len = length(d);
        if (len > 0.05f) {
            // Into the frame of the neck, so the clamp is a real neck limit.
            Quat inv = conjugate(pose.worldRot[m_rig->neckB]);
            Vec3 l = rotate(inv, d * (1.0f / len));
            wantYaw   = clampf(std::atan2(l.x, std::max(l.z, 0.05f)), -1.25f, 1.25f);
            wantPitch = clampf(-std::asin(clampf(l.y, -1.0f, 1.0f)), -0.7f, 0.9f) + carry * 0.4f;
        }
    }
    m_headYaw   = damp(m_headYaw,   wantYaw,   st.alert > 0.5f ? 14.0f : 7.0f, dt);
    m_headPitch = damp(m_headPitch, wantPitch, 8.0f, dt);

    // Pigeons and chickens thrust the head forward and hold it still while the
    // body catches up. It is the most recognisable thing a walking bird does.
    float bobY = 0.0f, bobZ = 0.0f;
    if (cfg.headBob > 0.0f && !st.airborne && st.speed > 0.05f) {
        float t = wrap01(m_phase);
        float thrust = smootherstep01(saturate(t * 3.0f)) - saturate((t - 0.55f) * 2.2f);
        bobZ = cfg.headBob * m_rig->prop.headLength * m_rig->scale * 0.55f * (thrust - 0.35f);
        bobY = cfg.headBob * 0.05f * std::sin(TWO_PI * t);
    }

    // Split the turn over the neck so it curves instead of hinging.
    pose.localRot[m_rig->neckA] = Quat::rotY(m_headYaw * 0.35f) * Quat::rotX(m_headPitch * 0.40f);
    pose.localRot[m_rig->neckB] = Quat::rotY(m_headYaw * 0.35f) * Quat::rotX(m_headPitch * 0.35f);
    pose.localRot[m_rig->head]  = Quat::rotY(m_headYaw * 0.30f) * Quat::rotX(m_headPitch * 0.25f);
    pose.localPos[m_rig->head]  = sk.bones[m_rig->head].bindLocalPos + Vec3(0, bobY, bobZ);

    // Ears: up and forward when alert, flat back when afraid. Prey animals
    // swivel one ear at what alarmed them, which is free here - the head is
    // already pointing at it.
    float back = damp(m_earBack, saturate(st.fear * 1.2f - st.alert * 0.4f), 9.0f, dt);
    m_earBack = back;
    for (int i = 0; i < 2; ++i) {
        if (m_rig->ear[i] < 0) continue;
        float sx = (i == 0) ? -1.0f : 1.0f;
        float flick = 0.06f * std::sin(m_time * (2.3f + 0.7f * (float)i) + m_phaseRnd * 6.0f)
                    * (1.0f - back);
        pose.localRot[m_rig->ear[i]] =
            Quat::rotX(back * 1.15f - st.alert * 0.20f + flick) *
            Quat::rotZ(sx * (back * 0.55f - st.alert * 0.15f));
    }
}

void AnimalGait::poseTail(const AnimalState& st, float dt, Pose& pose) {
    const float wagRate = cfg.tailWagHz * (0.7f + 0.6f * st.happy);
    const float wag = (st.happy * 0.55f) * std::sin(TWO_PI * wagRate * m_time);
    const float stepSwing = (m_gait == Gait::Stand) ? 0.0f
                          : 0.10f * std::sin(TWO_PI * m_phase) * saturate(m_froude);

    for (int i = 0; i < 4; ++i) {
        if (m_rig->tail[i] < 0) continue;
        const float t = (float)i / 3.0f;
        // Each segment lags the one before it, which is the whole look of a
        // tail: it is dragged, not driven.
        float lag = 0.55f + 0.45f * t;
        float targetYaw = -st.angVel * 0.16f * lag + wag * (0.5f + t) + stepSwing * lag;
        float targetPitch = st.fear * (1.30f * (0.4f + t))          // tucked under
                          - st.alert * 0.22f * (1.0f - 0.3f * t)    // held high
                          + st.tired * 0.25f * t
                          + (st.lying ? 0.35f : 0.0f);
        float freq = cfg.tailFreq / (1.0f + 0.45f * (float)i);
        springTo(m_tailYaw[i], m_tailYawVel[i], targetYaw, freq, dt);
        springTo(m_tailPitch[i], m_tailPitchVel[i], targetPitch, freq, dt);
        pose.localRot[m_rig->tail[i]] =
            Quat::rotY(m_tailYaw[i]) * Quat::rotX(m_tailPitch[i]);
    }
}

// ---------------------------------------------------------------------------
//  One leg: two bone IK to the ankle, then the cannon and the paw by hand.
//  The three segment leg is why this is not just solveTwoBoneIK - the ankle is
//  a joint the body never puts on the ground, and where it sits above the foot
//  is what makes a dog look like a dog rather than a table.
// ---------------------------------------------------------------------------
// Point a bone so that the offset to its own child ends up along `dir`.
//
// This is NOT boneLook(), and the difference matters: boneLook assumes a bone
// points along its local -Y in bind pose, which is true of a human limb and
// false of every bone in a folded animal leg - a humerus at fifty degrees from
// the vertical would be placed fifty degrees out. Here the bind offset itself
// is the reference, so a leg drawn as a zigzag is solved as a zigzag.
static void aimBone(Pose& pose, const Skeleton& sk, int bone, int child, const Vec3& dir) {
    Vec3 bind = normalizeSafe(sk.bones[child].bindLocalPos, Vec3(0, -1, 0));
    pose.setWorldRot(sk, bone, fromTo(bind, normalizeSafe(dir, bind)));
}

void AnimalGait::solveLeg(Pose& pose, int leg, const Vec3& foot, const Vec3& fwd) {
    const Skeleton& sk = m_rig->skel;
    const int side = (leg == LegFL || leg == LegHL) ? 0 : 1;
    const bool front = (leg < 2);

    const int bA = front ? m_rig->upperarm[side] : m_rig->femur[side];
    const int bB = front ? m_rig->forearm[side]  : m_rig->tibia[side];
    const int bC = front ? m_rig->fcannon[side]  : m_rig->hcannon[side];
    const int bP = front ? m_rig->fpaw[side]     : m_rig->hpaw[side];
    const int bT = front ? m_rig->ftoe[side]     : m_rig->htoe[side];
    if (bA < 0 || bB < 0 || bC < 0 || bP < 0 || bT < 0) return;

    const float L1 = front ? m_rig->upperLen : m_rig->femurLen;
    const float L2 = front ? m_rig->foreLen  : m_rig->tibiaLen;
    const float L3 = front ? m_rig->fcannonLen : m_rig->hcannonLen;
    const float pawH = sk.bindWorldPos[bP].y;

    Vec3 pawTarget = foot + Vec3(0, pawH, 0);

    // The cannon leans its top towards the joint it hangs from, by as much as
    // the foot is out from under that joint. Holding it vertical instead looks
    // fine standing still and costs the leg most of its reach at a gallop,
    // because the ankle then has to travel the whole excursion on its own.
    Vec3 hip = pose.worldPos[bA];
    Vec3 flat(hip.x - pawTarget.x, 0.0f, hip.z - pawTarget.z);
    float out = lengthXZ(flat);
    float drop = std::max(front ? m_rig->frontDrop : m_rig->hindDrop, 0.02f);
    Vec3 lean = normalizeSafe(flat, Vec3(0, 0, 0)) * clampf(out / drop, 0.0f, 0.85f);
    Vec3 cannonDir = normalize(Vec3(0, 1, 0) + lean);
    Vec3 ankle = pawTarget + cannonDir * L3;

    // Elbow back, stifle forward: the two knees of a quadruped point opposite
    // ways, and getting that wrong is the classic broken-dog silhouette.
    const Vec3 pole = front ? (fwd * -1.0f) : fwd;

    // Law of cosines for the two upper bones, exactly as solveTwoBoneIK does
    // it - the difference is only in how the result is written onto bones that
    // do not point down in bind pose.
    const Vec3 root = pose.worldPos[bA];
    Vec3 toT = ankle - root;
    float d = clampf(length(toT), 0.02f, (L1 + L2) * 0.999f);
    Vec3 u = normalizeSafe(toT, Vec3(0, -1, 0));
    Vec3 v = pole - u * dot(pole, u);
    v = normalizeSafe(v, normalizeSafe(Vec3(0, -1, 0) - u * dot(Vec3(0, -1, 0), u), Vec3(0, 0, 1)));

    float cosA = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    float sinA = std::sqrt(std::max(0.0f, 1.0f - cosA * cosA));
    Vec3 mid = root + u * (L1 * cosA) + v * (L1 * sinA);
    Vec3 end = root + u * d;

    aimBone(pose, sk, bA, bB, mid - root);
    aimBone(pose, sk, bB, bC, end - mid);
    aimBone(pose, sk, bC, bP, pawTarget - end);

    // The paw is flat on the ground while it is planted and hangs its toe down
    // through the swing.
    float sw = m_leg[leg].stance ? 0.0f
             : saturate((m_leg[leg].phase - m_duty) / std::max(1.0f - m_duty, 0.05f));
    Vec3 toeDir = normalize(fwd - Vec3(0, std::sin(PI * sw) * 0.55f, 0));
    aimBone(pose, sk, bP, bT, toeDir);
}

void AnimalGait::poseLegs(const AnimalState& st, float dt, Pose& pose) {
    const Skeleton& sk = m_rig->skel;
    const Vec3 fwd(std::sin(st.yaw), 0.0f, std::cos(st.yaw));

    const int order4[4] = { LegFL, LegFR, LegHL, LegHR };
    const int order2[2] = { LegHL, LegHR };
    const int* order = (m_legCount == 2) ? order2 : order4;

    pose.computeWorld(sk);

    if (st.airborne) {
        // Tucked up under the body. A flying bird with its legs down is a
        // landing bird, and the AI says which one this is.
        for (int n = 0; n < m_legCount; ++n) {
            const int i = order[n];
            const int side = (i == LegFL || i == LegHL) ? 0 : 1;
            if (m_rig->femur[side] < 0) continue;
            pose.localRot[m_rig->femur[side]]   = Quat::rotX(-1.15f);
            pose.localRot[m_rig->tibia[side]]   = Quat::rotX(2.10f);
            pose.localRot[m_rig->hcannon[side]] = Quat::rotX(-1.10f);
        }
        pose.computeWorld(sk);
        return;
    }

    // Each leg is solved whole - the analytic solve writes rotations, never
    // positions, so one recompute at the end puts every joint where it goes.
    for (int n = 0; n < m_legCount; ++n) {
        const int i = order[n];
        solveLeg(pose, i, m_leg[i].pos, fwd);
    }
    pose.computeWorld(sk);

    // What the trunk did to the joint this leg hangs from - the bob, the lean,
    // the arch of a galloping back - measured rather than predicted, and fed
    // back into where the next step is aimed. Without it a galloping body
    // takes its shoulders a few centimetres off the line the footfall was
    // planned on and the planted paw quietly pays for the difference.
    for (int n = 0; n < m_legCount; ++n) {
        const int i = order[n];
        const Vec3 j = pose.worldPos[m_rig->limbRoot(i)];
        Vec3 want(j.x - m_leg[i].jointRef.x, 0.0f, j.z - m_leg[i].jointRef.z);
        m_leg[i].jointFix = dampV(m_leg[i].jointFix, want, 25.0f, dt);
    }
}

// ---------------------------------------------------------------------------
void AnimalGait::poseWings(const AnimalState& st, float dt, Pose& pose) {
    if (!m_rig->winged()) return;

    const bool gliding = st.airborne && st.speed > cfg.glideSpeed && st.climb < 0.4f;
    float rate = st.airborne ? cfg.flapHz * (gliding ? 0.0f : (1.0f + 0.5f * saturate(st.climb * 0.3f)))
                             : 0.0f;
    m_flap = wrap01(m_flap + rate * dt);

    // Downstroke is the fast half: the wing spends about a third of the cycle
    // pulling and the rest recovering, so the two halves are not a sine.
    float f = m_flap;
    float stroke = (f < 0.38f) ? -std::sin(PI * (f / 0.38f))           // down, hard
                               : std::sin(PI * ((f - 0.38f) / 0.62f)); // up, slower
    float elevation, sweep, twist;
    if (st.airborne) {
        elevation = gliding ? 0.05f : stroke * 1.05f;
        sweep     = gliding ? -0.18f : -0.30f + stroke * 0.25f;
        twist     = gliding ? 0.10f : stroke * 0.55f;
    } else {
        // Folded: the hand tucks back along the body and the elbow closes.
        elevation = -0.12f;
        sweep     = -1.35f;
        twist     = 0.0f;
        // ... and opens for balance while hopping or turning sharply.
        float open = saturate(st.speed * 0.5f + st.alert * 0.3f + st.fear);
        elevation += open * 0.25f;
        sweep     += open * 0.55f;
    }

    for (int i = 0; i < 2; ++i) {
        if (m_rig->scapula[i] < 0) continue;
        float sx = (i == 0) ? -1.0f : 1.0f;   // left wing mirrors the roll
        pose.localRot[m_rig->scapula[i]]  = Quat::rotZ(sx * elevation * 0.35f);
        pose.localRot[m_rig->upperarm[i]] = Quat::rotZ(sx * elevation * 0.75f)
                                          * Quat::rotY(sx * sweep * 0.30f);
        pose.localRot[m_rig->forearm[i]]  = Quat::rotZ(sx * elevation * 0.35f)
                                          * Quat::rotY(sx * sweep * 0.70f);
        pose.localRot[m_rig->fcannon[i]]  = Quat::rotZ(sx * (elevation * 0.30f + twist * 0.4f))
                                          * Quat::rotY(sx * sweep * 0.55f);
    }
}

// ---------------------------------------------------------------------------
void AnimalGait::update(const AnimalState& st, float dt, Pose& pose) {
    if (!m_rig) return;
    dt = clampf(dt, 0.0f, 0.10f);
    m_time += dt;

    if (dt > 1e-5f) {
        Vec3 raw = (st.vel - m_prevVel) * (1.0f / dt);
        m_accel = dampV(m_accel, raw, 10.0f, dt);
        m_prevVel = st.vel;
    }

    chooseGait(st, dt);

    // Stride length from the Froude number, then the cycle from the stride -
    // so the cadence is a RESULT and the foot never has to slide to keep up.
    const float hip = std::max(m_rig->hipY, 0.03f);
    float strideF = cfg.strideFactor * std::pow(std::max(m_froude, 1e-4f), cfg.strideExp);
    strideF = clampf(strideF, cfg.strideMinF, cfg.strideMaxF);
    m_stride = std::max(strideF * hip, 0.02f);
    if (m_gait == Gait::Hop) m_stride = std::max(cfg.hopLength * m_rig->scale, 0.05f);
    m_cadence = (m_stride > 1e-4f) ? (st.speed / m_stride) : 0.0f;

    if (m_gait != Gait::Stand && !st.airborne)
        m_phase = wrap01(m_phase + st.speed * dt / m_stride);

    stepLegs(st, dt);

    poseBody(st, dt, pose);
    pose.computeWorld(m_rig->skel);
    poseHead(st, dt, pose);
    poseTail(st, dt, pose);
    poseWings(st, dt, pose);
    poseLegs(st, dt, pose);
}

} // namespace pm
