#include "Locomotion.h"

namespace pm {

// Bone-space rotation helpers. Bones point down (-Y) in bind pose.
static inline Quat qPitchFwd(float a)  { return Quat::rotX(a); }   // + tips the up axis forward
static inline Quat qLeanRight(float a) { return Quat::rotZ(-a); }  // + tips the up axis to +X
static inline Quat qSwingFwd(float a)  { return Quat::rotX(-a); }  // + swings a down bone to +Z

static inline Vec3 yawFwd(float yaw)   { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
static inline Vec3 yawRight(float yaw) { return Vec3(std::cos(yaw), 0.0f, -std::sin(yaw)); }

// ---------------------------------------------------------------------------
void Locomotion::init(HumanRig* rig) {
    m_rig = rig;
    m_k  = (rig && rig->scale > 0.01f) ? rig->scale : 1.0f;
    m_vk = std::sqrt(m_k);
    for (int i = 0; i < 2; ++i) {
        m_legs[i].side = i;
        m_legs[i].sideSign = (i == 0) ? -1.0f : 1.0f;
        m_legs[i].phaseOffset = (i == 0) ? 0.0f : 0.5f;
    }
}

void Locomotion::reset(const CharacterState& cs) {
    for (int i = 0; i < 2; ++i) {
        Leg& l = m_legs[i];
        l.swinging = false;
        l.swingT = 0.0f;
        l.contact = idlePlant(l, cs);
        l.contactYaw = cs.yaw;
        l.stanceW = 1.0f;
        l.pitch = 0.0f;
        l.pivot = 0.0f;
        l.ankle = l.contact + Vec3(0.0f, m_rig->ankleHeight, 0.0f);
        l.localFwd = 0.0f;
        l.plantedTime = 1.0f;
        l.armed = true;
        l.snagged = false;
    }
    m_phase = 0.0f;
    m_stepN = 0;
    m_snagN = 0;
    m_moving = false;
    m_gaitIntensity = 0.0f;
    m_pelvisYOffset = 0.0f;
    m_pelvisY.reset(0.0f);
    m_leanFwd.reset(0.0f);
    m_leanSide.reset(0.0f);
    m_pelvisX.reset(0.0f);
    m_pelvisZ.reset(0.0f);
    m_pelvisYaw.reset(0.0f);
    m_chestYaw.reset(0.0f);
    m_headYaw.reset(0.0f);
    m_headPitch.reset(0.0f);
    m_headRoll.reset(0.0f);
    m_armSwing[0].reset(0.0f);
    m_armSwing[1].reset(0.0f);
    m_idleShift = 0.0f;
    m_idleHip = 1.0f;
    m_idleHipT = 0.35f;
    m_settleOffered = false;
    m_lookOn = false;
    m_lookDir = yawFwd(cs.yaw);
    m_rainIn = m_comfortIn = m_spentIn = m_armedIn = 0.0f;
    m_rainW = m_comfortW = m_spentW = m_armedW = 0.0f;
    m_hunch = m_shrug = 0.0f;
    m_landW = 0.0f;
}

void Locomotion::absorbLand(float amount) {
    amount = saturate(amount);
    if (amount < 0.05f) return;
    m_landW = std::max(m_landW, amount);
    // The catch is a dip and a brace. The next stride is already
    // shorter; this is the body folding over the plant.
    m_pelvisY.vel -= (0.70f + 2.20f * amount) * m_k;
    m_leanFwd.vel += 0.35f + 1.10f * amount;
    m_hunch = std::max(m_hunch, amount * 0.14f);
}

void Locomotion::setBurden(float rain, float comfort, float spent, float armed) {
    m_rainIn = saturate(rain);
    m_comfortIn = clampf(comfort, -1.0f, 1.0f);
    m_spentIn = saturate(spent);
    m_armedIn = saturate(armed);
}

void Locomotion::setLook(const Vec3& worldDir) {
    const float len = length(worldDir);
    if (len < 1.0e-4f) { m_lookOn = false; return; }
    m_lookDir = worldDir * (1.0f / len);
    m_lookOn = true;
}

// ---------------------------------------------------------------------------
//  1. gait timing
// ---------------------------------------------------------------------------
void Locomotion::updateGaitTiming(const CharacterState& cs, float dt) {
    // Every length below belongs to THIS body and every speed is read
    // against its own gait, so one set of numbers describes a 1.55 m walk
    // and a 1.95 m one.
    m_stride  = clampf((cfg.strideBase + cfg.stridePerSpeed * cs.speed / m_vk) * m_k,
                       0.80f * m_k, cfg.strideMax * m_k);
    // Soft ground shortens the stride: the foot sinks and the push-off has
    // less of a firm edge to leave from. Cadence rises to keep the speed.
    m_stride *= lerpf(1.0f, 0.88f, saturate(m_feel.sink / 0.06f));
    // A sharp turn is planted with shorter, quicker steps. A long stance is
    // what lets the body yaw a planted foot onto the wrong side of the hips.
    m_stride *= lerpf(1.0f, 1.0f - cfg.turnStrideCut, turnSharpness(cs));
    // A limp is a shorter cycle: the hurt plant will not take the
    // load of a full stride, so both plants come in.
    m_stride *= lerpf(1.0f, 0.80f, m_limp);
    // An empty tank is a shorter cycle too. The plant will not take
    // the load of a fresh stride, so the steps come quicker and closer.
    m_stride *= lerpf(1.0f, 0.86f, m_spentIn);
    m_stride *= lerpf(1.0f, 0.78f, m_landW);
    m_cadence = cs.speed / std::max(m_stride, 0.05f);   // full cycles per second

    float t = saturate(cs.speed / (5.0f * m_vk));
    float dutyFromSpeed = lerpf(cfg.dutyWalk, cfg.dutyRun, t);

    // Cap the stance so a planted foot never travels further than the leg can
    // reach. Without this the pelvis is dragged into a permanent crouch at
    // speed, and the run loses its flight phase.
    float maxContact = lerpf(cfg.contactTravelSlow, cfg.contactTravelFast,
                             saturate(cs.speed / (6.0f * m_vk))) * m_k;
    float dutyCap = clampf(maxContact / std::max(m_stride, 0.05f), 0.12f, 0.88f);

    m_duty = std::min(dutyFromSpeed, dutyCap);
    m_duty *= lerpf(1.0f, 0.84f, turnSharpness(cs));
    m_duty = clampf(m_duty, 0.12f, 0.88f);
    m_contactTravel = m_duty * m_stride;
    m_footLead = m_contactTravel * cfg.footLeadFraction;

    m_stepHeight = lerpf(cfg.stepHeightMin, cfg.stepHeightMax,
                         saturate(cs.speed / (5.5f * m_vk))) * m_k * m_feel.stepMul;
    m_stepHeight *= lerpf(1.0f, 0.68f, m_landW);
    m_landW = damp(m_landW, 0.0f, 1.25f, dt);

    bool wantMove = cs.speed > 0.18f * m_vk || (cs.hasInput && cs.speed > 0.06f * m_vk)
                 || (!cs.hasInput && cs.speed > 0.28f * m_vk);

    if (wantMove && !m_moving) {
        m_moving = true;
        m_settleOffered = false;
        // Standing, the load is already on one hip. Step with the other -
        // that is the first plant you see in a real walk-off. Mid-gait,
        // the trailing foot is the one that has already done its work.
        int trail = (m_legs[0].localFwd <= m_legs[1].localFwd) ? 0 : 1;
        if (m_gaitIntensity < 0.28f && std::fabs(m_idleHip) > 0.35f)
            trail = (m_idleHip > 0.0f) ? 0 : 1;
        m_phase = wrap01(m_duty - m_legs[trail].phaseOffset);
        float dur = (1.0f - m_duty) / std::max(m_cadence, 0.7f);
        dur = clampf(dur, 0.18f, 0.36f);
        if (!m_legs[trail].swinging) {
            startSwing(m_legs[trail], cs, dur);
            m_leanFwd.vel += 1.15f;
        }
    } else if (!wantMove && m_moving &&
               !m_legs[0].swinging && !m_legs[1].swinging) {
        // The coast is not a slide onto locked feet. If the hips are
        // still ahead of the support, one more plant takes the leftover.
        const float supportZ = 0.5f * (m_legs[0].localFwd + m_legs[1].localFwd);
        const bool leftover = cs.speed > 0.16f * m_vk && supportZ < -0.04f * m_k;
        if (leftover && !m_settleOffered) {
            m_settleOffered = true;
            int trail = (m_legs[0].localFwd <= m_legs[1].localFwd) ? 0 : 1;
            startSwing(m_legs[trail], cs, 0.22f);
            m_leanFwd.vel -= 0.55f;
        } else {
            m_moving = false;
        }
    }

    if (m_moving) m_phase = wrap01(m_phase + m_cadence * dt);

    // Keep the gait up through a stop. Intensity used to track speed, so
    // the legs died the moment you let go and the leftover was a slide.
    // The plants are what shed that leftover.
    const float brakeKeep = saturate(-cs.accelFwd / 5.0f) * saturate(cs.speed / 1.10f);
    const float cutKeep = saturate(std::fabs(cs.accelSide) / 5.0f) * saturate(cs.speed / 1.10f);
    const float wantInt = saturate(cs.speed / (0.85f * m_vk) + brakeKeep * 0.85f
                                   + cutKeep * 0.70f + m_landW * 0.55f);
    m_gaitIntensity = damp(m_gaitIntensity, wantInt, 3.4f, dt);
}

float Locomotion::hurtOf(const Leg& leg) const {
    if (m_limp < 0.03f) return 0.0f;
    if (m_limpSide < 0) return m_limp * 0.55f;
    return (leg.side == m_limpSide) ? m_limp : m_limp * 0.12f;
}

float Locomotion::dutyFor(const Leg& leg) const {
    const float h = hurtOf(leg);
    if (m_limp > 0.03f && m_limpSide >= 0 && leg.side != m_limpSide)
        return clampf(m_duty * lerpf(1.0f, 1.14f, m_limp), 0.12f, 0.90f);
    return clampf(m_duty * lerpf(1.0f, 0.56f, h), 0.12f, 0.88f);
}

// ---------------------------------------------------------------------------
//  2. foot placement
// ---------------------------------------------------------------------------
Vec3 Locomotion::idlePlant(const Leg& leg, const CharacterState& cs) const {
    Vec3 fwd = yawFwd(cs.yaw), right = yawRight(cs.yaw);
    float lateral = leg.sideSign * (m_rig->hipHalfWidth + (cfg.stanceWidth + 0.015f) * m_k);
    float stagger = leg.sideSign * 0.030f * m_k;        // relaxed, slightly offset stance
    Vec3 p = cs.pos + right * lateral + fwd * stagger;
    p.y = plantYAt(p);
    return p;
}

float Locomotion::sampleGround(float x, float z) const {
    return m_heightFn ? m_heightFn(m_heightUser, x, z) : m_groundY;
}

float Locomotion::minHalfStance() const {
    return std::max(cfg.stanceMinHalf * m_k, m_rig->hipHalfWidth * 0.45f);
}

float Locomotion::turnSharpness(const CharacterState& cs) const {
    return saturate(std::fabs(cs.angVel) / 3.2f);
}

Vec3 Locomotion::keepPlantClear(Vec3 plant, const Leg& leg,
                                const Vec3& origin, float yaw) const {
    Vec3 fwd = yawFwd(yaw), right = yawRight(yaw);
    Vec3 d(plant.x - origin.x, 0.0f, plant.z - origin.z);
    float lat = dot(d, right);
    float lon = dot(d, fwd);
    const float minLat = minHalfStance();
    if (leg.sideSign < 0.0f) lat = std::min(lat, -minLat);
    else                     lat = std::max(lat,  minLat);

    plant = origin + right * lat + fwd * lon;
    plant.y = plantYAt(plant);

    const Leg& other = m_legs[1 - leg.side];
    Vec3 otherP = other.swinging ? other.swingTo : other.contact;
    Vec3 sep(plant.x - otherP.x, 0.0f, plant.z - otherP.z);
    float sepLen = lengthXZ(sep);
    const float minSep = cfg.footSepMin * m_k;
    if (sepLen < minSep) {
        float push = minSep - std::max(sepLen, 1e-4f);
        plant += right * (leg.sideSign * push);
        float otherLat = dot(Vec3(otherP.x - origin.x, 0.0f, otherP.z - origin.z), right);
        if (otherLat * leg.sideSign > 0.0f)
            plant += right * (leg.sideSign * minSep * 0.45f);
    }
    plant.y = plantYAt(plant);
    return plant;
}

Vec3 Locomotion::predictPlant(const Leg& leg, const CharacterState& cs, float timeAhead) const {
    if (!m_moving) return idlePlant(leg, cs);

    // Integrate the character forward along its turning arc, so the feet lead
    // into the turn instead of being dragged sideways behind the body.
    float ta = clampf(timeAhead, 0.0f, 0.7f);
    Vec3  p = cs.pos;
    Vec3  v = cs.velocity;
    float y = cs.yaw;
    const int N = 4;
    float h = ta / N;
    for (int k = 0; k < N; ++k) {
        float dy = cs.angVel * h;
        y += dy;
        v = rotate(Quat::rotY(dy), v);   // the velocity turns with the body
        p += v * h;
    }

    Vec3 fwd = yawFwd(y), right = yawRight(y);
    const float sharp = turnSharpness(cs);
    const float turnSign = (std::fabs(cs.angVel) > 0.12f) ? signf(cs.angVel) : 0.0f;
    const bool outer = turnSign != 0.0f && (leg.sideSign * turnSign) < 0.0f;
    const bool inner = turnSign != 0.0f && !outer;

    float narrow = lerpf(1.0f, cfg.stanceNarrow, cs.speedNorm);
    float latMag = (m_rig->hipHalfWidth + cfg.stanceWidth * m_k) * narrow;
    // Outer foot steps around the turn, wider and further forward. Inner
    // foot plants shorter, under the hip - never across the midline.
    if (outer) latMag *= lerpf(1.0f, 1.24f, sharp);
    if (inner) latMag *= lerpf(1.0f, 0.80f, sharp);
    latMag = std::max(latMag, minHalfStance());

    float lead = m_footLead;
    if (outer) lead *= lerpf(1.0f, 1.16f, sharp);
    if (inner) lead *= lerpf(1.0f, 0.55f, sharp);
    lead *= lerpf(1.0f, 0.50f, hurtOf(leg));

    // Both feet shift a little into the turn to support the lean, but the
    // old uncapped offset is what pushed the inner foot onto the wrong side.
    float into = clampf(cs.angVel * cs.speed * 0.008f, -0.050f, 0.050f) * m_k;
    float lat = leg.sideSign * latMag + into;

    Vec3 plant = p + fwd * lead + right * lat;
    plant.y = plantYAt(plant);

    // A planted foot stays put while the body keeps yawing. Place this
    // landing so it is still on its own side halfway through the coming
    // stance, not only at the moment it touches.
    if (m_cadence > 0.05f) {
        const float guard = clampf(cs.angVel * (m_duty / m_cadence) * cfg.plantGuardFrac,
                                   -1.05f, 1.05f);
        const float c = std::cos(guard), s = std::sin(guard);
        float lx = lat, lz = lead;
        float lxLater = lx * c - lz * s;
        const float minLat = minHalfStance();
        if (lxLater * leg.sideSign < minLat) {
            if (std::fabs(c) > 0.18f)
                lx = (leg.sideSign * minLat + lz * s) / c;
            else
                lx = leg.sideSign * (minLat + 0.04f * m_k);
            if (outer && lz < 0.04f * m_k) lz += 0.05f * m_k;
            plant = p + right * lx + fwd * lz;
            plant.y = plantYAt(plant);
        }
    }

    return keepPlantClear(plant, leg, p, y);
}

void Locomotion::startSwing(Leg& leg, const CharacterState& cs, float duration) {
    leg.swinging = true;
    leg.swingT = 0.0f;
    leg.swingDur = clampf(duration, 0.11f, 0.65f);
    leg.swingFrom = leg.contact;
    leg.swingFrom.y = plantYAt(leg.swingFrom);
    leg.swingTo = predictPlant(leg, cs, leg.swingDur);
    leg.snagged = false;
    considerSnag(leg, cs);
}

float Locomotion::footPitchStance(float u) const {
    if (u < 0.14f) return lerpf(-0.20f, 0.0f, smoothstep01(u / 0.14f));   // heel strike
    if (u < 0.58f) return 0.0f;                                           // flat
    return lerpf(0.0f, 0.52f, smoothstep01((u - 0.58f) / 0.42f));         // toe off
}

float Locomotion::footPivotStance(float u) const {
    if (u < 0.16f) return lerpf(-0.055f * m_k, 0.0f, smoothstep01(u / 0.16f));
    if (u < 0.58f) return 0.0f;
    return lerpf(0.0f, 0.125f * m_k, smoothstep01((u - 0.58f) / 0.42f));
}

// A straight lerp from the old plant to the new one cuts through the other
// shin as soon as the body has yawed. Bow the swing outward around the
// planted foot, the way a real swing circumducts.
Vec3 Locomotion::swingGroundPos(const Leg& leg, const Leg& other,
                                const CharacterState& cs, float t) const {
    const float e = smootherstep01(t);
    Vec3 ground = lerp(leg.swingFrom, leg.swingTo, e);
    Vec3 chord(leg.swingTo.x - leg.swingFrom.x, 0.0f, leg.swingTo.z - leg.swingFrom.z);
    Vec3 outward = yawRight(cs.yaw) * leg.sideSign;
    Vec3 perp(-chord.z, 0.0f, chord.x);
    if (dot(perp, outward) < 0.0f) perp = perp * -1.0f;
    perp = (lengthXZ(chord) < 0.04f * m_k) ? outward : normalizeSafe(perp, outward);

    Vec3 fromBody(ground.x - cs.pos.x, 0.0f, ground.z - cs.pos.z);
    if (dot(perp, fromBody) < 0.0f) perp = outward;

    const float bow = (cfg.swingCircumduct * m_k
                       + 0.075f * m_k * turnSharpness(cs)
                       + (m_moving ? 0.0f : 0.02f * m_k))
                      * std::sin(PI * saturate(t));
    ground += perp * bow;

    Vec3 otherP = other.contact;
    Vec3 away(ground.x - otherP.x, 0.0f, ground.z - otherP.z);
    const float keep = cfg.footSepMin * m_k * 0.90f;
    const float d = lengthXZ(away);
    if (d < keep)
        ground += (d > 1e-4f) ? away * ((keep - d) / d) : outward * keep;

    const float y0 = leg.swingFrom.y;
    const float y1 = plantYAt(ground);
    ground.y = lerpf(y0, y1, e);
    return ground;
}

// At most one new swing a frame. A planted foot that has been yawed onto
// the wrong side of the hips outranks the regular gait trigger - that is
// the pretzel the old cycle would hold for a whole extra step.
void Locomotion::chooseSteppingLeg(const CharacterState& cs, float dt, float lp[2]) {
    int best = -1;
    float bestScore = -1.0f;
    float bestDur = 0.22f;

    auto offer = [&](int i, float dur, float score) {
        if (m_legs[i].swinging) return;
        if (score > bestScore) {
            best = i;
            bestScore = score;
            bestDur = dur;
        }
    };

    if (m_moving) {
        for (int i = 0; i < 2; ++i) {
            Leg& leg = m_legs[i];
            if (leg.swinging) continue;
            const float duty = dutyFor(leg);
            const float dur = (1.0f - duty) / std::max(m_cadence, 0.7f);
            if (lp[i] < duty) leg.armed = true;
            const bool phaseUp = (leg.armed && lp[i] >= duty) ||
                                 (m_cadence * dt > (1.0f - duty));
            if (phaseUp) offer(i, dur, 1.0f + (lp[i] - duty));

            if (leg.plantedTime <= 0.07f) continue;
            Quat qyi = conjugate(Quat::rotY(cs.yaw));
            Vec3 local = rotate(qyi, leg.contact - cs.pos);
            const float lat = local.x * leg.sideSign;
            const float twist = std::fabs(wrapPi(cs.yaw - leg.contactYaw));
            if (lat < 0.024f * m_k)
                offer(i, dur, 3.4f - lat * 8.0f);
            else if (twist > cfg.twistLift)
                offer(i, dur, 2.1f + twist);
        }
        if (best >= 0) {
            const Leg& other = m_legs[1 - best];
            if (other.swinging && other.swingT < 0.58f && bestScore < 2.4f)
                best = -1;
        }
        if (best >= 0) {
            m_legs[best].armed = false;
            startSwing(m_legs[best], cs, bestDur);
            if (bestScore >= 2.4f)
                m_phase = wrap01(m_duty - m_legs[best].phaseOffset);
        }
        return;
    }

    m_idleTimer -= dt;
    if (m_idleTimer > 0.0f) return;

    const float spin = saturate(std::fabs(cs.angVel) / 5.0f);
    const float dur = lerpf(cfg.idleStepTime, 0.150f, spin);
    for (int i = 0; i < 2; ++i) {
        if (m_legs[i].swinging) continue;
        Vec3 want = idlePlant(m_legs[i], cs);
        const float posErr = lengthXZ(want - m_legs[i].contact);
        const float angErr = std::fabs(wrapPi(cs.yaw - m_legs[i].contactYaw));
        Quat qyi = conjugate(Quat::rotY(cs.yaw));
        Vec3 local = rotate(qyi, m_legs[i].contact - cs.pos);
        const float lat = local.x * m_legs[i].sideSign;
        const bool need = posErr > cfg.idleStepDist * m_k ||
                          angErr > cfg.idleStepAngle ||
                          lat < 0.030f * m_k;
        if (!need) continue;
        const float score = posErr + angErr * 0.40f
                            + std::max(0.0f, 0.10f * m_k - lat) * 5.0f;
        offer(i, dur, score);
    }
    if (best >= 0) {
        const Leg& other = m_legs[1 - best];
        if (other.swinging && other.swingT < 0.60f && bestScore < 0.22f)
            best = -1;
    }
    if (best >= 0) {
        startSwing(m_legs[best], cs, bestDur);
        m_idleTimer = 0.11f;
    }
}

void Locomotion::updateLegs(const CharacterState& cs, float dt) {
    float lp[2];
    for (int i = 0; i < 2; ++i) lp[i] = wrap01(m_phase + m_legs[i].phaseOffset);

    chooseSteppingLeg(cs, dt, lp);

    for (int i = 0; i < 2; ++i) {
        Leg& leg = m_legs[i];
        Leg& other = m_legs[1 - i];
        leg.justLanded = false;

        if (leg.swinging) {
            leg.swingT = saturate(leg.swingT + dt / leg.swingDur);
            float remain = leg.swingDur * (1.0f - leg.swingT);

            // Re-predict the touchdown every frame so the foot tracks a turn
            // that started after the leg left the ground.
            Vec3 want = predictPlant(leg, cs, remain);
            leg.swingTo = lerp(leg.swingTo, want, 1.0f - std::exp(-14.0f * dt));
            considerSnag(leg, cs);

            const float t = leg.swingT;
            Vec3 ground = swingGroundPos(leg, other, cs, t);

            const float lip = std::max(0.0f, leg.swingTo.y - leg.swingFrom.y);
            float h = (m_moving ? m_stepHeight : 0.045f * m_k) * std::sin(PI * std::pow(t, 0.72f));
            h *= 1.0f + 0.22f * turnSharpness(cs);
            h *= lerpf(1.0f, 1.32f, hurtOf(leg));
            // A stair is a plant on a higher tread, not a slide up the riser.
            // The chord already lerps the sole; this is the extra lift that
            // clears the nose of the step.
            h += lip * 0.88f * std::sin(PI * saturate(t));
            leg.contact = Vec3(ground.x, ground.y + h, ground.z);

            float yawTarget = m_moving ? (cs.yaw + cs.angVel * remain) : cs.yaw;
            leg.contactYaw = dampAngle(leg.contactYaw, yawTarget, 12.0f, dt);

            // foot in the air: push off toe-down, then dorsiflex for the heel strike
            float pitchAir = (t < 0.35f) ? lerpf(0.52f, -0.12f, smoothstep01(t / 0.35f))
                                         : lerpf(-0.12f, -0.22f, smoothstep01((t - 0.35f) / 0.65f));
            leg.pitch = pitchAir * m_gaitIntensity;
            leg.pivot = 0.0f;

            if (leg.swingT >= 1.0f) {
                ground = keepPlantClear(Vec3(ground.x, plantYAt(ground), ground.z),
                                        leg, cs.pos, cs.yaw);
                leg.swinging = false;
                leg.contact = ground;
                leg.plantedTime = 0.0f;
                leg.justLanded = true;
                leg.pitch = -0.16f * m_gaitIntensity;
                leg.pivot = -0.05f * m_gaitIntensity;
                pushFootstep(i, leg.contact, cs.speedNorm);
            }
        } else {
            // ---- planted: the contact point never moves on firm ground.
            // Soft or slick surfaces are not a weld: the plant may creep a
            // few centimetres toward the body. Capped hard so this can never
            // look like the old sliding-gait bug.
            leg.plantedTime += dt;
            leg.contact.y = plantYAt(leg.contact);
            if (m_feel.slip > 0.08f) {
                const Vec3 hip = cs.pos + yawRight(cs.yaw) *
                                 (leg.sideSign * (m_rig->hipHalfWidth + cfg.stanceWidth * m_k));
                const Vec3 delta(hip.x - leg.contact.x, 0.0f, hip.z - leg.contact.z);
                const float dist = lengthXZ(delta);
                const float creep = m_feel.slip * 0.28f * dt;
                if (dist > 0.004f)
                    leg.contact += delta * (std::min(creep, dist) / dist);
            }

            // A planted sole can twist a little on the ball. Past that the
            // next step has to pick it up - we do not let it stay at 90°.
            const float twist = wrapPi(cs.yaw - leg.contactYaw);
            const float maxHold = 0.30f;
            if (std::fabs(twist) > maxHold)
                leg.contactYaw = cs.yaw - signf(twist) * maxHold;
            else if (std::fabs(cs.angVel) > 0.30f)
                leg.contactYaw = dampAngle(leg.contactYaw, cs.yaw, 3.2f, dt);

            const float duty = dutyFor(leg);
            float u = (m_moving && duty > 0.001f) ? saturate(lp[i] / duty) : 0.0f;
            leg.pitch = footPitchStance(u) * m_gaitIntensity;
            leg.pivot = footPivotStance(u) * m_gaitIntensity;
        }

        leg.stanceW = damp(leg.stanceW, leg.swinging ? 0.0f : 1.0f, 16.0f, dt);

        // ---- ankle target from the contact point ---------------------------
        Quat footRot = Quat::rotY(leg.contactYaw + leg.sideSign * cfg.toeOutAngle) *
                       Quat::rotX(leg.pitch);
        Vec3 footFwd = yawFwd(leg.contactYaw);
        Vec3 ankle = leg.contact + footFwd * leg.pivot +
                     rotate(footRot, Vec3(0.0f, m_rig->ankleHeight, -leg.pivot));
        ankle.y = std::max(ankle.y, plantYAt(leg.contact) + 0.035f * m_k);
        leg.ankle = ankle;

        m_dbg[i].ankleTarget = ankle;
        m_dbg[i].contact = leg.contact;
        m_dbg[i].predicted = leg.swingTo;
        m_dbg[i].swinging = leg.swinging;
        m_dbg[i].phase = lp[i];
    }
}

// ---------------------------------------------------------------------------
//  3 + 4. body derivation and posture
// ---------------------------------------------------------------------------
void Locomotion::buildUpperBody(const CharacterState& cs, float dt, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;

    pose.resetToBind(sk);
    pose.localPos[rig.root] = Vec3(cs.pos.x, m_groundY, cs.pos.z);
    pose.localRot[rig.root] = Quat::rotY(cs.yaw);

    // ---- feet expressed in character space ---------------------------------
    Quat qyi = conjugate(Quat::rotY(cs.yaw));
    Vec3 lf = rotate(qyi, m_legs[0].contact - cs.pos);
    Vec3 rf = rotate(qyi, m_legs[1].contact - cs.pos);
    m_legs[0].localFwd = lf.z;
    m_legs[1].localFwd = rf.z;

    float wl = m_legs[0].stanceW, wr = m_legs[1].stanceW;
    float wsum = wl + wr;
    Vec3 support = (wsum > 0.02f) ? (lf * wl + rf * wr) * (1.0f / wsum) : (lf + rf) * 0.5f;

    // ---- idle life ---------------------------------------------------------
    // Weight parks on one hip and lives there for a few seconds, then
    // walks across. A sine through the pelvis is fidgeting; this is
    // standing the way a person stands.
    float idle = 1.0f - m_gaitIntensity;
    float wantHip = 0.0f;
    if (idle > 0.62f) {
        m_idleHipT -= dt;
        if (m_idleHipT <= 0.0f) {
            m_idleHip = (m_idleHip >= 0.0f) ? -1.0f : 1.0f;
            m_idleHipT = 2.50f + 2.10f * (0.50f + 0.50f * noise1(m_time * 0.17f + 3.1f));
        }
        wantHip = m_idleHip * 0.058f * m_k;
    } else {
        m_idleHipT = 0.20f;
    }
    m_idleShift = damp(m_idleShift, wantHip * idle, 1.15f, dt);

    m_rainW    = damp(m_rainW,    m_rainIn,    1.35f, dt);
    m_comfortW = damp(m_comfortW, m_comfortIn, 1.10f, dt);
    m_spentW   = damp(m_spentW,   m_spentIn,   1.55f, dt);
    m_armedW   = damp(m_armedW,   m_armedIn,   4.20f, dt);
    const float rainH = m_rainW;
    const float cold  = saturate(-m_comfortW);
    const float hot   = saturate( m_comfortW);
    const float spent = m_spentW;
    const float armed = m_armedW;
    // A soaked coat closes the chest. Cold does the same and adds a
    // shiver. Heat and an empty tank drop the ribs. A gun in the hand
    // is a little of both: you do not stroll with a rifle the way you
    // stroll empty.
    m_hunch = damp(m_hunch, rainH * 0.14f + cold * 0.16f + spent * 0.16f
                            + hot * 0.06f + armed * 0.045f, 2.20f, dt);
    m_shrug = damp(m_shrug, rainH * 0.11f + cold * 0.17f, 2.20f, dt);

    const float breathHz = 0.95f + spent * 0.85f + hot * 0.22f;
    const float breathAmp = 0.011f * (0.35f + 0.65f * idle)
                          + spent * 0.018f + hot * 0.010f;
    float breath = std::sin(m_time * breathHz) * breathAmp;
    const float shiver = cold * (0.50f + 0.50f * spent)
                       * noise1(m_time * 9.2f) * 0.034f;
    float idleSwayX = noise1(m_time * 0.37f + 1.7f) * 0.012f * m_k * idle;
    float idleSwayY = noise1(m_time * 0.29f + 4.2f) * 0.010f * m_k * idle;

    // ---- pelvis ------------------------------------------------------------
    float pelvisXTarget = support.x * cfg.pelvisFollowSupport + m_idleShift * idle + idleSwayX;
    if (m_limp > 0.03f && m_limpSide >= 0) {
        // Weight goes onto the good leg. The hurt hip drops; the trunk
        // lists that way so the short plant does not have to take it.
        const float sign = (m_limpSide == 0) ? -1.0f : 1.0f;
        pelvisXTarget -= sign * 0.038f * m_k * m_limp;
    }
    float pelvisZTarget = support.z * 0.10f;
    m_pelvisX.updateCritical(pelvisXTarget, cfg.pelvisFreq, dt);
    m_pelvisZ.updateCritical(pelvisZTarget, cfg.pelvisFreq, dt);

    float pelvisYawTarget = clampf(-(rf.z - lf.z) * cfg.pelvisYawFromFeet, -0.30f, 0.30f)
                            * m_gaitIntensity;
    m_pelvisYaw.updateCritical(pelvisYawTarget, cfg.chestFreq, dt);

    // landing impact -> the pelvis dips and springs back
    for (int i = 0; i < 2; ++i) {
        if (m_legs[i].justLanded)
            m_pelvisY.vel -= (0.22f + 1.5f * cs.speedNorm) * m_gaitIntensity * m_k *
                             m_feel.stiffness;
    }
    float crouch = -cfg.crouchAtSpeed * m_k * cs.speedNorm + idleSwayY
                 - 0.028f * m_k * m_limp
                 - (spent * 0.036f + rainH * 0.012f + hot * 0.018f + m_landW * 0.050f) * m_k;
    m_pelvisY.updateCritical(crouch, cfg.pelvisFreq, dt);

    // ---- lean --------------------------------------------------------------
    float turnLean = clampf(cfg.leanTurnScale * std::atan2(cs.speed * cs.angVel, 9.81f),
                            -cfg.leanTurnMax, cfg.leanTurnMax);
    float fwdLean = clampf(std::atan2(cs.accelFwd, 9.81f) * 0.60f, -0.22f, 0.34f)
                    + cfg.leanSpeedBase * cs.speedNorm;
    m_leanFwd.updateCritical(fwdLean, cfg.leanFreq, dt);
    if (m_limp > 0.03f && m_limpSide >= 0) {
        const float sign = (m_limpSide == 0) ? -1.0f : 1.0f;
        turnLean -= sign * 0.10f * m_limp;
    }
    m_leanSide.updateCritical(turnLean, cfg.leanFreq, dt);

    float leanF = m_leanFwd.value;
    float leanS = m_leanSide.value;

    // pelvis roll: the hip on the swing side drops slightly
    float pelvisRoll = -(wr - wl) * 0.055f * m_gaitIntensity;

    pose.localRot[rig.pelvis] = Quat::rotY(m_pelvisYaw.value) *
                                qPitchFwd(leanF * 0.30f) *
                                qLeanRight(leanS * 0.45f + pelvisRoll);

    // ---- spine -------------------------------------------------------------
    // A walk looks into the turn; a run's mass is still going the old
    // way, so the chest lags the hips the faster you go.
    const float leadU = 1.0f - saturate((cs.speed - 1.10f) / 3.20f);
    float torsoTrail = cs.angVel * lerpf(-0.105f, 0.055f, leadU);

    // Standing, a long look is not just the neck. The chest comes
    // around after the head; the hips stay with the plants. A run
    // puts the eyes back on the path, so this stays out of it.
    const Vec3 ahead = yawFwd(cs.yaw);
    Vec3 look = m_lookOn ? m_lookDir : ahead;
    const float runW = saturate((cs.speed - 0.35f) / 3.40f);
    look = normalizeSafe(Vec3(lerpf(look.x, ahead.x, runW * 0.82f),
                              look.y * (1.0f - runW * 0.75f),
                              lerpf(look.z, ahead.z, runW * 0.82f)), ahead);
    float gazeYaw   = wrapPi(std::atan2(look.x, look.z) - cs.yaw);
    float gazePitch = std::asin(clampf(look.y, -1.0f, 1.0f));

    m_aimWeight = damp(m_aimWeight, m_aimActive ? 1.0f : 0.0f, 9.0f, dt);
    float aimElev = std::asin(clampf(m_aimDir.y, -1.0f, 1.0f));
    if (m_aimWeight > 0.04f) {
        const float aimYaw = wrapPi(std::atan2(m_aimDir.x, m_aimDir.z) - cs.yaw);
        gazeYaw   = lerpf(gazeYaw,   clampf(aimYaw, -0.95f, 0.95f), m_aimWeight);
        gazePitch = lerpf(gazePitch, aimElev, m_aimWeight);
    }

    const float idleLook = (1.0f - runW) * (0.40f + 0.60f * idle);
    const float lookPull = saturate((std::fabs(gazeYaw) - 0.22f) / 0.75f);
    const float chestLook = clampf(gazeYaw, -0.62f, 0.62f)
                          * 0.38f * idleLook * lookPull;
    float spineYawTotal = -m_pelvisYaw.value * (1.0f + cfg.spineCounterYaw)
                        + torsoTrail + chestLook;
    m_chestYaw.updateCritical(spineYawTotal, cfg.chestFreq, dt);

    float perSpineYaw   = m_chestYaw.value / 3.0f;
    float perSpinePitch = leanF * 0.26f + breath + m_hunch + shiver * 0.45f
                        - aimElev * 0.20f * m_aimWeight
                        + clampf(gazePitch, -0.20f, 0.16f) * 0.22f * idleLook;
    float perSpineRoll  = leanS * 0.20f;

    const int spineBones[3] = { rig.spine1, rig.spine2, rig.chest };
    for (int i = 0; i < 3; ++i) {
        float w = (i == 2) ? 1.15f : 0.95f;             // the chest carries a bit more
        pose.localRot[spineBones[i]] = Quat::rotY(perSpineYaw * w) *
                                       qPitchFwd(perSpinePitch * w) *
                                       qLeanRight(perSpineRoll * w);
    }

    // ---- neck and head -----------------------------------------------------
    float torsoYaw   = m_pelvisYaw.value + m_chestYaw.value;
    float torsoPitch = leanF * 0.30f + perSpinePitch * 3.05f;

    // The neck keeps the eyes on the look after the chest has
    // already taken its share. Clamp still holds: a 180 is a turn.
    float headYawTarget = -torsoYaw * 0.50f
                          + clampf(gazeYaw, -0.92f, 0.92f)
                          + clampf(cs.angVel * 0.18f, -0.30f, 0.30f)
                          + noise1(m_time * 0.43f + 2.1f) * 0.05f * idle;
    float headPitchTarget = -torsoPitch * 0.48f
                            + clampf(gazePitch, -0.42f, 0.36f)
                            + 0.04f * cs.speedNorm
                            + rainH * 0.11f + cold * 0.07f + spent * 0.05f
                            + noise1(m_time * 0.31f) * 0.03f * idle;
    float headRollTarget = -leanS * 0.38f;

    m_headYaw.updateCritical(headYawTarget, cfg.headFreq, dt);
    m_headPitch.updateCritical(headPitchTarget, cfg.headFreq, dt);
    m_headRoll.updateCritical(headRollTarget, cfg.headFreq, dt);

    pose.localRot[rig.neck] = Quat::rotY(m_headYaw.value * 0.35f) *
                              qPitchFwd(m_headPitch.value * 0.35f) *
                              qLeanRight(m_headRoll.value * 0.35f);
    pose.localRot[rig.head] = Quat::rotY(m_headYaw.value * 0.65f) *
                              qPitchFwd(m_headPitch.value * 0.65f) *
                              qLeanRight(m_headRoll.value * 0.65f);

    // ---- arms --------------------------------------------------------------
    for (int i = 0; i < 2; ++i) {
        float sideSign = m_legs[i].sideSign;
        // Arms swing opposite the leg on the same side.
        float target = -m_legs[i].localFwd * cfg.armSwingGain * m_gaitIntensity;
        target += std::sin(m_time * 0.8f + i * 2.1f) * 0.025f * idle;   // idle micro sway
        // A hard stop puts the hands out. The feet are busy; the arms
        // are what keep the mass from going over them.
        target += saturate(-cs.accelFwd / 8.0f) * saturate(cs.speed / 2.0f) * 0.20f;
        // Empty, the hands find the thighs. Armed, the right hand stays
        // where a holstered pistol still lives.
        target += spent * idle * 0.20f;
        const float gunHand = (i == 1) ? lerpf(1.0f, 0.12f, armed)
                                       : lerpf(1.0f, 0.52f, armed);
        target *= gunHand;
        m_armSwing[i].updateCritical(target, cfg.armFreq, dt);

        float swing = m_armSwing[i].value;
        float elbow = lerpf(cfg.elbowMin, cfg.elbowMax, cs.speedNorm) +
                      std::max(0.0f, swing) * 0.45f
                      + armed * (i == 1 ? 0.22f : 0.06f)
                      + cold * 0.10f;
        float abduct = 0.075f + 0.11f * cs.speedNorm + std::fabs(swing) * 0.06f;
        abduct *= lerpf(1.0f, 0.58f, saturate(rainH + cold));
        abduct += shiver * sideSign * 0.35f;

        pose.localRot[rig.clav[i]] = Quat::rotY(-sideSign * swing * 0.05f) *
                                     qLeanRight(sideSign * (-0.02f - 0.04f * std::max(0.0f, swing))) *
                                     qPitchFwd(m_shrug + shiver * 0.55f);

        pose.localRot[rig.upperarm[i]] = qSwingFwd(swing) *
                                         Quat::rotZ(sideSign * abduct) *
                                         Quat::rotY(-sideSign * 0.10f);

        pose.localRot[rig.lowerarm[i]] = qSwingFwd(elbow) * Quat::rotY(-sideSign * 0.12f);

        pose.localRot[rig.hand[i]] = qSwingFwd(0.10f + 0.10f * swing) *
                                     Quat::rotZ(sideSign * 0.08f);
    }

    // ---- pelvis height: lower it until both legs can actually reach ---------
    float maxReach = rig.legReach * 0.985f;
    float yOff = m_pelvisY.value;
    Vec3 bindPelvis = sk.bones[rig.pelvis].bindLocalPos;

    // Nobody crouches below their own knees. Without this floor the search
    // below will follow a foot anywhere: one missed step, and it walks the
    // whole body into the ground looking for a contact that is already metres
    // behind it. A deep squat is about half the leg, so that is the limit.
    const float maxDrop = rig.hipHeight * 0.45f;

    for (int it = 0; it < 5; ++it) {
        pose.localPos[rig.pelvis] = bindPelvis + Vec3(m_pelvisX.value, yOff, m_pelvisZ.value);
        pose.computeWorld(sk);

        float worst = 0.0f;
        for (int i = 0; i < 2; ++i) {
            float d = length(m_legs[i].ankle - pose.worldPos[rig.thigh[i]]);
            worst = std::max(worst, d - maxReach);
        }
        if (worst <= 0.0008f) break;
        yOff = std::max(yOff - worst * 0.94f, -maxDrop);
    }
    m_pelvisYOffset = yOff;
}

// ---------------------------------------------------------------------------
//  5. leg IK
// ---------------------------------------------------------------------------
void Locomotion::solveLegIK(const CharacterState& cs, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;

    float L1 = rig.thighLen, L2 = rig.calfLen;
    float maxReach = (L1 + L2) * 0.9985f;

    Vec3 fwd = yawFwd(cs.yaw), right = yawRight(cs.yaw);

    for (int i = 0; i < 2; ++i) {
        Leg& leg = m_legs[i];
        Vec3 hip = pose.worldPos[rig.thigh[i]];
        Vec3 target = leg.ankle;

        Vec3 toT = target - hip;
        float d = clampf(length(toT), 0.12f, maxReach);
        Vec3 u = normalizeSafe(toT, Vec3(0, -1, 0));

        // Knee pole: a blend of the body's facing and the foot's, always
        // splayed onto this leg's own side so a yawed plant cannot fold
        // the knee across the midline.
        Vec3 footFwd = yawFwd(leg.contactYaw);
        Vec3 footRight = yawRight(leg.contactYaw);
        Vec3 poleFwd = normalizeSafe(fwd + footFwd, fwd);
        float splay = 0.30f + 0.10f * turnSharpness(cs);
        Vec3 pole = poleFwd + (footRight * 0.55f + right * 0.45f) * (leg.sideSign * splay)
                    + Vec3(0.0f, 0.12f, 0.0f);
        if (leg.swinging) pole += poleFwd * 0.35f + footRight * (leg.sideSign * 0.14f);
        Vec3 v = pole - u * dot(pole, u);
        v = normalizeSafe(v, normalizeSafe(fwd - u * dot(fwd, u), Vec3(0, 0, 1)));
        if (dot(v, right) * leg.sideSign < 0.0f)
            v = v - right * (dot(v, right) - leg.sideSign * 0.04f);
        v = v - u * dot(v, u);
        v = normalizeSafe(v, normalizeSafe(fwd - u * dot(fwd, u), Vec3(0, 0, 1)));

        float cosA = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
        float sinA = std::sqrt(std::max(0.0f, 1.0f - cosA * cosA));
        Vec3 knee = hip + u * (L1 * cosA) + v * (L1 * sinA);

        pose.setWorldRot(sk, rig.thigh[i], boneLook(normalizeSafe(knee - hip, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.calf[i],  boneLook(normalizeSafe(target - knee, Vec3(0, -1, 0)), v));

        Quat footRot = Quat::rotY(leg.contactYaw + leg.sideSign * cfg.toeOutAngle) *
                       Quat::rotX(leg.pitch);
        pose.setWorldRot(sk, rig.foot[i], footRot);

        // toes flex up over the ball of the foot during push-off
        float toeFlex = std::max(0.0f, leg.pitch - 0.10f) * 0.85f;
        pose.localRot[rig.toe[i]] = Quat::rotX(-toeFlex);

        m_dbg[i].knee = knee;
    }
}

// ---------------------------------------------------------------------------
//  Aim layer. Runs last, once the world transforms are valid: it needs the
//  chest to be where the gait actually put it, breathing and footfall included,
//  so the weapon inherits all of that motion for free.
// ---------------------------------------------------------------------------
void Locomotion::applyAimLayer(const CharacterState& cs, Pose& pose) {
    (void)cs;          // the aim line comes from the camera, not from the body
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;

    Vec3 chestPos = pose.worldPos[rig.chest];
    Quat chestRot = pose.worldRot[rig.chest];
    Vec3 chestRight = rotate(chestRot, Vec3(1, 0, 0));
    Vec3 chestUp    = rotate(chestRot, Vec3(0, 1, 0));

    Vec3 aim = normalizeSafe(m_aimDir, rotate(chestRot, Vec3(0, 0, 1)));

    // Weapon frame: +Z along the bore, so the renderer and the ballistics agree.
    Vec3 wRight = normalizeSafe(cross(Vec3(0, 1, 0), aim), chestRight);
    Vec3 wUp    = cross(aim, wRight);
    Quat aimRot = quatFromBasis(wRight, wUp, aim);

    // Where the gun is held, blended between hanging at the hip and shouldered.
    Vec3 lowGrip = pose.worldPos[rig.hand[1]] + rotate(chestRot, Vec3(0.0f, 0.0f, 0.10f));
    Vec3 highGrip = chestPos + chestRight * 0.115f + chestUp * (-0.045f) + aim * 0.20f;

    m_gripPos = lerp(lowGrip, highGrip, m_aimWeight);
    m_gripRot = slerp(pose.worldRot[rig.hand[1]], aimRot, m_aimWeight);

    if (m_aimWeight < 0.004f) return;

    float w = m_aimWeight;
    float upperLen = sk.boneLength(rig.lowerarm[0]);
    float foreLen  = sk.boneLength(rig.hand[0]);

    // Right hand on the grip, left hand forward on the hand guard.
    Vec3 targetR = m_gripPos;
    Vec3 targetL = m_gripPos + aim * 0.28f - wRight * 0.045f - wUp * 0.035f;

    for (int i = 0; i < 2; ++i) {
        float sideSign = (i == 0) ? -1.0f : 1.0f;
        Vec3 target = (i == 0) ? targetL : targetR;

        // Elbows hang down and splay outwards - the right one more than the left.
        Vec3 pole = -chestUp + chestRight * (sideSign * (i == 1 ? 0.75f : 0.30f)) - aim * 0.30f;

        solveTwoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], target, pole,
                       upperLen, foreLen, w);

        // The hand follows the bore rather than dangling off the forearm.
        Quat handWorld = aimRot * Quat::rotX(0.35f) * Quat::rotZ(sideSign * 0.20f);
        Quat handLocal = conjugate(pose.worldRot[rig.lowerarm[i]]) * handWorld;
        pose.localRot[rig.hand[i]] = slerp(pose.localRot[rig.hand[i]], handLocal, w);

        // Shoulders roll forward into the stance.
        Quat clavAim = Quat::rotY(-sideSign * 0.10f) * qPitchFwd(0.08f);
        pose.localRot[rig.clav[i]] = slerp(pose.localRot[rig.clav[i]], clavAim, w);
    }

    pose.computeWorld(sk);
    m_gripRot = slerp(pose.worldRot[rig.hand[1]], aimRot, m_aimWeight);
}

// ---------------------------------------------------------------------------
void Locomotion::pushFootstep(int side, const Vec3& pos, float speedNorm) {
    if (m_stepN >= 2) return;
    Footstep& s = m_steps[m_stepN++];
    s.side = side;
    s.pos = pos;
    s.surface = m_feel.surface;
    s.strength = saturate(0.35f + 0.65f * speedNorm);
    s.loudness = m_feel.loudness * s.strength;
}

bool Locomotion::consumeFootstep(Footstep& out) {
    if (m_stepN <= 0) return false;
    out = m_steps[--m_stepN];
    return true;
}

void Locomotion::considerSnag(Leg& leg, const CharacterState& cs) {
    if (leg.snagged) return;
    if (cs.speed < cfg.snagSpeed) return;

    const float y0 = leg.swingFrom.y;
    const float y1 = plantYAt(leg.swingTo);
    const float rise = y1 - y0;
    if (rise < cfg.snagRise) return;

    // A ramp lifts steadily. A kerb stays flat and then jumps: the mid
    // sample is still the old height while the plant is already on the lip.
    const Vec3 mid = lerp(leg.swingFrom, leg.swingTo, 0.55f);
    if (plantYAt(mid) - y0 > rise * 0.45f) return;

    if (m_snagN >= 2) return;
    leg.snagged = true;
    Snag& s = m_snags[m_snagN++];
    s.side = leg.side;
    s.pos = Vec3(leg.swingTo.x, y1, leg.swingTo.z);
    s.rise = rise;
    s.speed = cs.speed;
}

bool Locomotion::consumeSnag(Snag& out) {
    if (m_snagN <= 0) return false;
    out = m_snags[--m_snagN];
    return true;
}

void Locomotion::update(const CharacterState& cs, float dt, Pose& pose) {
    if (!m_rig) return;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    m_time += dt;

    updateGaitTiming(cs, dt);
    updateLegs(cs, dt);
    buildUpperBody(cs, dt, pose);
    solveLegIK(cs, pose);
    pose.computeWorld(m_rig->skel);
    applyAimLayer(cs, pose);
}

} // namespace pm
