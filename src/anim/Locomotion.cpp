#include "Locomotion.h"

namespace pm {

// Bone-space rotation helpers. Bones point down (-Y) in bind pose.
static inline Quat qPitchFwd(float a)  { return Quat::rotX(a); }   // + tips the up axis forward
static inline Quat qLeanRight(float a) { return Quat::rotZ(-a); }  // + tips the up axis to +X
static inline Quat qSwingFwd(float a)  { return Quat::rotX(-a); }  // + swings a down bone to +Z

static inline Vec3 yawFwd(float yaw)   { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
static inline Vec3 yawRight(float yaw) { return Vec3(std::cos(yaw), 0.0f, -std::sin(yaw)); }

// The trailing shoe opens a little more than the leading one. Only set this
// at spawn or during a swing so a weight transfer cannot swivel planted toes.
float Locomotion::idleYaw(const CharacterState& cs, int side) const {
    const float out = side == 0 ? -1.0f : 1.0f;
    return cs.yaw + out * (out == m_ahead ? 0.07f : 0.13f) * (1.0f - cs.crouch);
}

// Exact critically damped response over one frame with a held target. The
// explicit spring becomes unstable at 20 Hz for the pelvis, and a long frame
// used to reverse the velocity impulse applied on landing.
static void follow(Spring1& s, float target, float hz, float dt) {
    const float w = TWO_PI * hz;
    const float x = s.value - target;
    const float c = (s.vel + w * x) * dt;
    const float decay = std::exp(-w * dt);
    s.value = target + (x + c) * decay;
    s.vel = (s.vel - w * c) * decay;
}

// ---------------------------------------------------------------------------
//  What age does to a walk, measured. Sources and the numbers themselves are in
//  docs/skeleton/motion.md; between two rows the value runs straight.
// ---------------------------------------------------------------------------
struct AgeRow { float age, step, duty; };
static constexpr AgeRow kAgeGait[] = {
    { 2.0f, 1.05f, 0.060f }, { 3.0f, 1.07f, 0.050f }, { 5.0f, 1.14f, 0.040f }, { 5.8f, 1.165f, 0.035f },
    { 7.0f, 1.165f, 0.030f }, { 12.0f, 1.13f, 0.000f }, { 20.0f, 1.03f, 0.000f },
};
static AgeRow ageGait(float age) {
    constexpr int n = (int)(sizeof(kAgeGait) / sizeof(kAgeGait[0]));
    if (age <= kAgeGait[0].age) return kAgeGait[0];
    for (int i = 1; i < n; ++i) {
        const AgeRow& a = kAgeGait[i - 1];
        const AgeRow& b = kAgeGait[i];
        if (age >= b.age) continue;
        const float t = (age - a.age) / (b.age - a.age);
        return { age, lerpf(a.step, b.step, t), lerpf(a.duty, b.duty, t) };
    }
    return kAgeGait[n - 1];
}
static float fadeOut(float age, float from, float to) { return 1.0f - saturate((age - from) / (to - from)); }

// ---------------------------------------------------------------------------
//  What people look like at a run, by speed (m/s of the reference leg). Angles in
//  degrees: `strike` and `push` are the sole at touchdown and at toe-off (toes
//  down +), `kneeIn` and `kneeOut` the knee at those two moments, `thigh` and
//  `knee` the peaks of the swing, `arm` the reach of the upper arm either way of
//  `armMid`, `elbow` its bend. Sources in docs/skeleton/motion.md.
// ---------------------------------------------------------------------------
struct RunRow { float v, ahead, strike, push, kneeIn, kneeOut, thigh, knee, lean, arm, armMid, elbow, bend, hips, chest; };
static constexpr RunRow kRun[] = {
    { 2.2f, 0.215f, -12.0f, 48.0f, 13.0f, 16.0f, 30.0f,  90.0f,  7.5f, 18.0f, -18.0f, 90.0f, -8.0f,  7.0f, 14.0f },
    { 3.3f, 0.245f, -13.0f, 55.0f, 14.0f, 15.0f, 34.0f, 104.0f, 10.5f, 21.0f, -19.0f, 92.0f, -9.0f,  8.0f, 16.0f },
    { 6.2f, 0.270f,  -4.0f, 62.0f, 20.0f, 19.0f, 51.0f, 122.0f, 13.0f, 35.0f, -17.0f, 94.0f, 14.0f, 12.0f, 17.0f },
};
static RunRow runAt(float v) {
    constexpr int n = (int)(sizeof(kRun) / sizeof(kRun[0]));
    const int i = v < kRun[1].v ? 1 : n - 1;
    const RunRow &a = kRun[i - 1], &b = kRun[i];
    const float t = saturate((v - a.v) / (b.v - a.v));
    RunRow r;
    const float *pa = &a.v, *pb = &b.v; float* pr = &r.v;
    for (int k = 0; k < (int)(sizeof(RunRow) / sizeof(float)); ++k) pr[k] = lerpf(pa[k], pb[k], t);
    return r;
}

// One stretch of a curve that leaves `a` at speed `va` and comes to `b` at `vb`.
static float hermite(float a, float va, float b, float vb, float t) {
    const float t2 = t * t, t3 = t2 * t;
    return a * (2.0f * t3 - 3.0f * t2 + 1.0f) + va * (t3 - 2.0f * t2 + t)
         + b * (3.0f * t2 - 2.0f * t3) + vb * (t3 - t2);
}
// ... and two of them over 0..1, at rest at `peak` on the way. Speeds per unit.
static float overPeak(float a, float va, float peak, float at, float b, float vb, float t) {
    return t < at ? hermite(a, va * at, peak, 0.0f, t / at)
                  : hermite(peak, 0.0f, b, vb * (1.0f - at), (t - at) / (1.0f - at));
}

// Hip to ankle in the plane of the run (forward, up) as thigh and knee, and back.
static void legAngles(float L1, float L2, float f, float up, float& thigh, float& knee) {
    const float d = clampf(std::sqrt(f * f + up * up), std::fabs(L1 - L2) + 0.02f, (L1 + L2) * 0.9998f);
    knee = std::acos(clampf((d * d - L1 * L1 - L2 * L2) / (2.0f * L1 * L2), -1.0f, 1.0f));
    thigh = std::atan2(f, -up) + std::asin(clampf(L2 * std::sin(knee) / d, -1.0f, 1.0f));
}

GaitPace gaitPaceFor(const HumanRig& rig) {
    const float vk = std::sqrt(rig.legScale), age = rig.plan.age;
    const float old = saturate((age - 55.0f) / 25.0f);
    GaitPace g;
    g.walk   *= vk * lerpf(1.0f, 0.86f, fadeOut(age, 2.0f, 5.0f))  * lerpf(1.0f, 0.84f, old);
    g.jog    *= vk * lerpf(1.0f, 0.62f, fadeOut(age, 2.0f, 9.0f))  * lerpf(1.0f, 0.72f, old);
    g.sprint *= vk * lerpf(1.0f, 0.52f, fadeOut(age, 2.0f, 12.0f)) * lerpf(1.0f, 0.60f, old);
    return g;
}

// How far a hanging hand is inside the widest part of the hips, as an angle at
// the shoulder. Arguments are over the reference body's own.
static float hipOverHand(float hips, float shoulder, float arm) {
    return (0.200f * hips - 0.175f * shoulder) / (0.530f * arm);
}

void Locomotion::readBody() {
    m_b = Build();
    m_k = m_vk = 1.0f;
    if (!m_rig) return;
    const HumanRig& r = *m_rig;
    m_seen = r.version;
    m_k  = r.legScale > 0.01f ? r.legScale : 1.0f;
    m_vk = std::sqrt(m_k);
    m_b.hip = r.hipScale; m_b.foot = r.footScale; m_b.trunk = r.trunkScale;
    m_b.arm = r.armScale; m_b.shoulder = r.shoulderScale;

    const float age = r.plan.age;
    m_b.young  = fadeOut(age, 12.0f, 20.0f);
    m_b.toddle = fadeOut(age, 2.0f, 6.0f);
    m_b.guard  = smoothstep01(fadeOut(age, 2.3f, 4.6f));
    m_b.len = lerpf(1.0f, m_k, m_b.young);
    m_b.vel = lerpf(1.0f, m_vk, m_b.young);
    const AgeRow row = ageGait(age);
    m_b.step  = 1.0f + (row.step - 1.0f) * bodyOwnShape(r);
    m_b.duty  = row.duty;
    m_b.width = 1.0f + 0.14f * fadeOut(age, 2.0f, 4.5f);

    // Over the stature, so that a body which is the reference times one number
    // gives exactly 1 and exactly 0.
    const float inv = std::max(r.scale, 0.01f);
    const float hips = r.plan.at(BodyZone::Pelvis).x / inv;
    const float across = r.shoulderScale / inv, arm = r.armScale / inv;
    m_b.clear = clampf(hipOverHand(hips, across, arm) - hipOverHand(1.0f, 1.0f, 1.0f), 0.0f, 0.25f)
              + 0.09f * m_b.young;
    m_b.aimSide = across * m_b.len;
    m_b.aimUp   = r.trunkScale / inv * m_b.len;
    m_b.aimOut  = arm * m_b.len;
}

// ---------------------------------------------------------------------------
void Locomotion::init(HumanRig* rig) {
    m_rig = rig;
    readBody();
    for (int i = 0; i < 2; ++i) {
        m_legs[i].side = i;
        m_legs[i].sideSign = (i == 0) ? -1.0f : 1.0f;
        m_legs[i].phaseOffset = (i == 0) ? 0.0f : 0.5f;
    }
}

void Locomotion::reset(const CharacterState& cs) {
    if (m_rig && m_seen != m_rig->version) readBody();
    m_ahead = 1.0f;
    for (int i = 0; i < 2; ++i) {
        Leg& l = m_legs[i];
        l.swinging = false;
        l.swingT = 0.0f;
        l.contact = idlePlant(l, cs);
        l.contactYaw = idleYaw(cs, i);
        l.stanceW = 1.0f;
        l.pitch = 0.0f;
        l.pivot = l.pivotUp = 0.0f;
        l.ankle = l.contact + Vec3(0.0f, m_rig->ankleHeight, 0.0f);
        l.localFwd = 0.0f;
        l.plantedTime = 1.0f;
        l.armed = true;
        l.snagged = false;
    }
    m_phase = m_beat = m_hop = 0.0f;
    m_run = m_runBody = m_bounce = 0.0f;
    m_walkIn = m_walk = 0.0f;
    m_armCalm = 1.0f;
    m_stepN = 0;
    m_snagN = 0;
    m_moving = false;
    m_gaitIntensity = 0.0f;
    m_pelvisYOffset = -cfg.crouchDrop * cs.crouch * m_k;
    m_pelvisY.reset(m_pelvisYOffset);
    m_leanFwd.reset(0.0f);
    m_leanSide.reset(0.0f);
    m_idleShift = 0.043f * m_b.hip * (1.0f - cs.crouch);
    m_pelvisX.reset(m_idleShift);
    m_pelvisZ.reset(0.0f);
    m_pelvisYaw.reset(0.0f);
    m_chestYaw.reset(0.0f);
    m_headYaw.reset(0.0f);
    m_headPitch.reset(0.0f);
    m_headRoll.reset(0.0f);
    m_armSwing[0].reset(0.0f);
    m_armSwing[1].reset(0.0f);
    m_forearmFollow[0] = m_forearmFollow[1] = 0.0f;
    m_armOut[0] = m_armOut[1] = 0.0f;
    m_wristSeen = false;
    m_turnLead = m_brace = m_winded = 0.0f;
    // A repeatable offset per spawn keeps groups from breathing, shifting
    // and shivering together. It stays fixed as the character walks.
    const float offset = wrap01(cs.pos.x * 0.347f + cs.pos.z * 0.219f + m_k * 3.1f);
    m_breathPhase = TWO_PI * offset;
    m_time = offset * 17.0f;
    m_idleTimer = 0.0f;
    m_idleHip = 1.0f;
    m_idleHipT = 1.75f + offset * 2.25f;
    m_aimWeight = 0.0f;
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
    m_pelvisY.vel -= (0.70f + 2.20f * amount) * m_k / m_b.vel;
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
    // What age adds was measured on a walk; a run goes by the leg alone.
    const float walking = 1.0f - smoothstep01((cs.speed / m_vk - 1.6f) / 1.8f);
    const float ageStep = 1.0f + (m_b.step - 1.0f) * walking;
    m_stride  = clampf((cfg.strideBase + cfg.stridePerSpeed * cs.speed / m_vk) * m_k,
                       cfg.strideMin * m_k, cfg.strideMax * m_k) * ageStep;
    // Soft ground shortens the stride: the foot sinks and the push-off has
    // less of a firm edge to leave from. Cadence rises to keep the speed.
    m_stride *= lerpf(1.0f, 0.88f, saturate(m_feel.sink / 0.06f));
    // A run covers more ground a cycle than that line says: part of it is flown.
    planRun(cs, dt);
    planWalk(cs, dt);
    m_stride *= 1.0f + 0.05f * m_walk * (1.0f - m_b.young);
    m_stride *= 1.0f + m_run * (0.060f + 0.006f * clampf(cs.speed / m_vk - 2.5f, 0.0f, 5.0f));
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
    m_stride *= lerpf(1.f, .76f, cs.crouch);
    m_cadence = cs.speed / std::max(m_stride, 0.05f);   // full cycles per second

    float t = saturate(cs.speed / (5.0f * m_vk));
    float dutyFromSpeed = lerpf(cfg.dutyWalk + m_b.duty, cfg.dutyRun, t);
    dutyFromSpeed = lerpf(dutyFromSpeed, .69f, cs.crouch);

    // Cap the stance so a planted foot never travels further than the leg can
    // reach. Without this the pelvis is dragged into a permanent crouch at
    // speed, and the run loses its flight phase.
    float maxContact = lerpf(cfg.contactTravelSlow, cfg.contactTravelFast,
                             saturate(cs.speed / (6.0f * m_vk))) * m_k * ageStep
                       * (1.0f + 0.10f * m_b.young * walking);
    // A walker is on both feet for an eighth of the cycle twice, and rolls a long
    // way over the ball before he lets go.
    dutyFromSpeed = lerpf(dutyFromSpeed, 0.660f + m_b.duty - 0.032f * clampf(cs.speed / m_vk, 0.0f, 2.0f), m_walk);
    maxContact *= 1.0f + 0.05f * m_walk;
    float dutyCap = clampf(maxContact / std::max(m_stride, 0.05f), 0.12f, 0.88f);

    m_duty = std::min(dutyFromSpeed, dutyCap);
    // Running, a foot leaves when the leg behind the hips is out nearly straight.
    if (m_run > 0.0f)
        m_duty = lerpf(m_duty, clampf(m_runTravel / std::max(m_stride, 0.05f), 0.16f, 0.46f), m_run);
    m_duty *= lerpf(1.0f, 0.84f, turnSharpness(cs));
    m_duty = clampf(m_duty, 0.12f, 0.88f);
    m_contactTravel = m_duty * m_stride;
    m_footLead = m_contactTravel * lerpf(cfg.footLeadFraction, 0.385f, m_walk);
    if (m_run > 0.0f) m_footLead = lerpf(m_footLead, m_runLead, m_run);
    if (m_walk > 0.0f) {
        // The hips are lowest as the weight goes from one foot to the other, on a leg
        // all but straight; and highest over a leg that has nearly straightened again.
        const float L1 = m_rig->thighLen, L2 = m_rig->calfLen;
        const auto reach = [&](float knee) { return std::sqrt(L1 * L1 + L2 * L2 + 2.0f * L1 * L2 * std::cos(knee * DEG2RAD)); };
        const float a = m_rig->ankleHeight, heel = -0.055f * m_b.foot;
        const float s1 = std::sin(strikePitch()), c1 = std::cos(strikePitch());
        const float in = reach(3.0f), ahead = m_footLead + heel + a * s1 - heel * c1;
        m_walkHip = a * c1 + heel * s1 + std::sqrt(std::max(in * in - ahead * ahead, 0.25f * in * in)) + 0.004f * m_k;
        m_walkLift = clampf(a + reach(12.0f) - m_walkHip, 0.0f, 0.060f * m_k);
    }

    const float lift = saturate(cs.speed / (5.5f * m_vk));
    m_stepHeight = lerpf(cfg.stepHeightMin, cfg.stepHeightMax,
                         smoothstep01(lift)) * m_k * m_feel.stepMul;
    m_stepHeight *= lerpf(1.0f, 0.68f, m_landW);
    m_stepHeight *= lerpf(1.f, .78f, cs.crouch);
    m_landW = damp(m_landW, 0.0f, 1.25f, dt);

    bool wantMove = cs.speed > 0.18f * m_vk || (cs.hasInput && cs.speed > 0.06f * m_vk)
                 || (!cs.hasInput && cs.speed > 0.28f * m_vk);

    if (wantMove && !m_moving) {
        m_moving = true;
        m_settleOffered = false;
        const bool stood = m_gaitIntensity < 0.28f;
        // Standing, the load is already on one hip. Step with the other -
        // that is the first plant you see in a real walk-off. Mid-gait,
        // the trailing foot is the one that has already done its work.
        int trail = (m_legs[0].localFwd <= m_legs[1].localFwd) ? 0 : 1;
        if (m_gaitIntensity < 0.28f && std::fabs(m_idleHip) > 0.35f)
            trail = (m_idleHip > 0.0f) ? 0 : 1;
        m_phase = wrap01(m_duty - m_legs[trail].phaseOffset);
        // Out of a stand there is no old step for the hips and the arms to finish.
        if (stood) m_beat = m_hop = m_phase;
        m_firstStep = stood ? trail : -1;
        m_firstSpeed = cs.speed;
        float dur = (1.0f - m_duty) / std::max(m_cadence, 0.7f);
        dur = clampf(dur, 0.18f, 0.36f);
        // With a turn to make, the first step is a quick one.
        dur = lerpf(dur, std::min(dur, 0.22f * m_b.vel), saturate(std::fabs(cs.turnError) / 1.2f));
        // The other one takes the whole of the body over from here: it has stood for
        // long, but it is at the beginning of its step.
        if (!m_legs[1 - trail].swinging) m_legs[1 - trail].stood = saturate(1.0f - 0.5f / m_duty);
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
            m_ahead = m_legs[1].localFwd >= m_legs[0].localFwd ? 1.0f : -1.0f;
        }
    }

    // The first step is quicker than the walk it begins, and the clock goes with it: left
    // to the speed of a man hardly moving, it kept the other foot waiting a third of a
    // second and then sent it off in a hurry, flat, with the first one behind it again.
    m_tick = m_cadence;
    if (m_firstStep >= 0) {
        const Leg& leg = m_legs[m_firstStep];
        if (!m_moving || !leg.swinging) m_firstStep = -1;
        // (How hard he sets off tells after a twentieth of a second: thrown into a run
        // he is past all this before the foot is down.)
        else if (const float gone = leg.swingT * leg.swingDur; gone > 0.05f) {
            if (cs.speed - m_firstSpeed > 4.0f * m_vk * gone) m_firstStep = -1;
            else m_tick = clampf((1.0f - wrap01(m_phase + leg.phaseOffset)) / std::max(leg.left, dt), m_cadence, 1.6f / m_b.vel);
        }
    }
    if (m_moving) m_phase = wrap01(m_phase + m_tick * dt);
    // A foot that has to step early sets the clock on; the hips and the arms may
    // not jump with it.
    const auto chase = [&](float& clock, float period, float share) {
        clock += m_tick * dt;
        float late = (m_phase - clock) / period;
        late = (late - std::floor(late + 0.5f)) * period;
        const float most = share * m_cadence * dt;
        clock = wrap01(clock + clampf(late * (1.0f - std::exp(-9.0f * dt)), -most, most));
    };
    chase(m_beat, 1.0f, 0.12f);
    chase(m_hop, 0.5f, 0.45f);          // one foot is as good as the other to the hips

    // Keep the gait up through a stop. Intensity used to track speed, so
    // the legs died the moment you let go and the leftover was a slide.
    // The plants are what shed that leftover.
    const float brakeKeep = saturate(-cs.accelFwd / 5.0f) * saturate(cs.speed / (1.10f * m_b.vel));
    const float cutKeep = saturate(std::fabs(cs.accelSide) / 5.0f) * saturate(cs.speed / (1.10f * m_b.vel));
    const float wantInt = saturate(cs.speed / (0.85f * m_vk) + brakeKeep * 0.85f
                                   + cutKeep * 0.70f + m_landW * 0.55f);
    m_gaitIntensity = damp(m_gaitIntensity, wantInt, 3.4f, dt);
}

// Bent back over the ball at lift-off, loose soon after.
float Locomotion::runToeFlex(const Leg& leg) const {
    return lerpf(std::max(leg.liftPitch, 0.0f), 0.10f, smoothstep01(leg.swingT / 0.30f));
}

// The walk of a man who goes where he looks. It is made the way the run is: the leg
// in the air is swung by its joints, the heel comes up because the leg behind the
// hips has run out, and the hips go up and down over the legs in one smooth wave.
void Locomotion::planWalk(const CharacterState& cs, float dt) {
    const float v = cs.speed / m_vk;
    const float along = cs.speed > 0.2f ? dot(cs.velocity, yawFwd(cs.yaw)) / cs.speed : 1.0f;
    // A stair is climbed by putting the foot on it, not by swinging past.
    // It is seen coming a step ahead, and left when both feet are off it.
    float tread = 0.0f;
    const float here = sampleGround(cs.pos.x, cs.pos.z);
    for (float t : { 0.25f, 0.50f, 0.75f })
        tread = std::max(tread, std::fabs(sampleGround(cs.pos.x + cs.velocity.x * t, cs.pos.z + cs.velocity.z * t) - here));
    for (const Leg& leg : m_legs)
        tread = std::max(tread, std::fabs((leg.swinging ? leg.swingFrom.y : plantYAt(leg.contact)) - plantYAt(cs.pos)));
    const float want = smoothstep01((v - 0.25f) / 0.55f) * smoothstep01((along - 0.70f) / 0.22f)
                     * (1.0f - cs.crouch) * (1.0f - m_limp) * (1.0f - m_b.toddle)
                     * (1.0f - smoothstep01((tread / m_k - 0.04f) / 0.08f))
                     // On ice nobody lands on the heel, and over somebody on the ground
                     // the feet are lifted and put down flat.
                     * (1.0f - smoothstep01((m_feel.slip - 0.10f) / 0.15f)) * (1.0f - m_careful)
                     // Turning on his heel a man puts his feet round each other with care.
                     * (1.0f - smoothstep01((std::max(turnSharpness(cs), 0.8f * std::fabs(cs.turnError)) - 0.25f) / 0.45f));
    m_careful = std::max(m_careful - 4.0f * dt, 0.0f);
    // Pushed along with nowhere to go himself he catches his balance, he does not stroll.
    const float goes = cs.hasInput ? want : std::min(want, m_walkIn);
    m_walkIn = moveTowards(m_walkIn, m_moving ? goes : 0.0f, 6.0f / m_b.vel * dt);
    m_walk = m_walkIn * (1.0f - m_run);
}

float Locomotion::strikePitch() const { return -0.30f; }

// Over the lowest place, metres; a beat is one step and starts at a landing.
float Locomotion::walkRise(float beat) const {
    return m_walkLift * 0.5f * (1.0f - std::cos(TWO_PI * (beat - 0.09f)));
}

// The knee of the leg that stands: straight while the body goes over it, and giving
// way at the end, when the other foot has the weight. What the leg lacks then, the
// heel gives it by coming off the ground.
void Locomotion::rollWalkingFoot(Leg& leg, const Vec3& hip, float dt) {
    if (leg.swinging || m_walk <= 0.0f || leg.stood < 0.30f) return;
    const HumanRig& rig = *m_rig;
    const float L1 = rig.thighLen, L2 = rig.calfLen;
    const float late = saturate((leg.stood - 0.68f) / 0.32f);
    const float knee = (6.0f + 36.0f * late * late * (1.6f - 0.6f * late)) * DEG2RAD;
    const float reach = std::sqrt(L1 * L1 + L2 * L2 + 2.0f * L1 * L2 * std::cos(knee));
    const float yaw = leg.contactYaw + leg.sideSign * cfg.toeOutAngle;
    const Vec3 on = yawFwd(yaw);
    const float ballZ = rig.plan.ballZ, ballY = rig.plan.ballY;
    const auto ankleAt = [&](float pitch) {
        Vec3 p = leg.contact + on * ballZ
               + rotate(Quat::rotY(yaw) * Quat::rotX(pitch), Vec3(0.0f, rig.ankleHeight - ballY, -ballZ));
        p.y += ballY;
        return p;
    };
    float lo = 0.0f, hi = 1.10f;
    if (length(ankleAt(0.0f) - hip) <= reach) hi = 0.0f;
    for (int it = 0; it < 14 && hi > 0.0f; ++it) {
        const float mid = 0.5f * (lo + hi);
        if (length(ankleAt(mid) - hip) > reach) lo = mid; else hi = mid;
    }
    // However short the step was, he leaves over the ball and not off a flat sole.
    hi = std::max(hi, 0.75f * late * late);
    const float was = std::max(leg.pitchWas, 0.0f);
    const float roll = clampf(hi, was - 3.0f * dt, was + 9.0f * dt);
    leg.pitch = lerpf(leg.pitch, std::max(roll, 0.0f), m_walk);
    if (leg.pitch <= 0.0f) return;
    leg.pivot = ballZ; leg.pivotUp = ballY;
    leg.ankle = ankleAt(leg.pitch);
    m_dbg[leg.side].ankleTarget = leg.ankle;
}

// The one run this body has at this speed. The step is not chosen, it follows: the
// hips are as high as a nearly straight leg lets them be when the foot lands, and
// the foot stays down until the leg behind them is nearly straight again.
void Locomotion::planRun(const CharacterState& cs, float dt) {
    const float v = cs.speed / m_vk;
    // Sideways and backwards nobody runs like this.
    const float along = cs.speed > 0.2f ? dot(cs.velocity, yawFwd(cs.yaw)) / cs.speed : 1.0f;
    const float want = smoothstep01((v - 1.95f) / 0.65f) * smoothstep01((along - 0.70f) / 0.22f)
                     * (1.0f - cs.crouch) * (1.0f - m_limp);
    // A hard start goes through that band in a twelfth of a second. A body does not.
    // Only somebody stopped dead by another body does not get to finish his stride.
    m_run = moveTowards(m_run, want, lerpf(18.0f, 6.0f, smoothstep01((v - 0.4f) / 0.9f)) / m_b.vel * dt);
    m_runBody = damp(m_runBody, m_run, 7.0f / m_b.vel, dt);
    if (m_run <= 0.0f && m_runBody < 0.004f) { m_runBody = 0.0f; return; }

    const RunRow r = runAt(v);
    const HumanRig& rig = *m_rig;
    const float L1 = rig.thighLen, L2 = rig.calfLen;
    m_runStrike = r.strike * DEG2RAD * (1.0f - 0.55f * m_b.toddle);
    m_runPush   = r.push * DEG2RAD;
    m_runThigh  = r.thigh * DEG2RAD;
    m_runKnee   = r.knee * DEG2RAD;  m_runKneeIn = r.kneeIn * DEG2RAD;
    // 1.09 is what the pelvis and the three spine bones make of one unit.
    m_runLean   = r.lean * DEG2RAD / 1.09f;
    m_runArm    = r.arm * DEG2RAD;   m_runArmMid = r.armMid * DEG2RAD;
    m_runElbow  = r.elbow * DEG2RAD; m_runElbowSwing = r.bend * DEG2RAD;
    m_runHips   = r.hips * DEG2RAD;  m_runChest = r.chest * DEG2RAD;

    const auto reach = [&](float knee) {
        return std::sqrt(L1 * L1 + L2 * L2 + 2.0f * L1 * L2 * std::cos(knee * DEG2RAD));
    };
    // The ankle against the place of the flat foot, on the heel and on the ball.
    const float a = rig.ankleHeight, heel = -0.055f * m_b.foot;
    const float s1 = std::sin(m_runStrike), c1 = std::cos(m_runStrike);
    const float inZ = heel + a * s1 - heel * c1, inY = a * c1 + heel * s1;
    const float ballZ = rig.plan.ballZ, ballY = rig.plan.ballY;
    const float s2 = std::sin(m_runPush), c2 = std::cos(m_runPush);
    const float outZ = ballZ + (a - ballY) * s2 - ballZ * c2, outY = ballY + (a - ballY) * c2 + ballZ * s2;

    const float ahead = r.ahead * m_k, in = reach(r.kneeIn), out = reach(r.kneeOut);
    m_runHip = inY + std::sqrt(std::max(in * in - ahead * ahead, 0.25f * in * in));
    const float drop = m_runHip - outY;
    const float behind = std::sqrt(std::max(out * out - drop * drop, 0.04f * out * out));
    m_runLead = ahead - inZ;
    m_runTravel = m_runLead + behind + outZ;
}

// Where the hips are over their height at touchdown, metres, a beat being one
// step. Free fall between two feet, exactly; on the foot, an even push that takes the
// fall over and gives it back. That is stiffer than a whole body on a spring: its
// middle sinks further than its hips do, or the knee would fold to 55 and not to 45.
float Locomotion::runBounce(float beat) const {
    if (m_cadence < 0.3f || m_duty >= 0.5f) return 0.0f;
    const float g = 9.81f, T = 0.5f / m_cadence, Tc = m_duty / m_cadence, Tf = T - Tc;
    const float t = beat * T;
    if (t >= Tc) { const float f = t - Tc; return 0.5f * g * f * (Tf - f); }
    return -0.5f * g * Tf * t * (1.0f - t / Tc);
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
    float lateral = leg.sideSign * (m_rig->hipHalfWidth +
                    (cfg.stanceWidth + lerpf(0.036f, 0.060f, cs.crouch)) * m_b.hip) * m_b.width;
    float stagger = leg.sideSign * m_ahead * lerpf(0.063f, 0.030f, cs.crouch) * m_k;
    Vec3 p = cs.pos + right * lateral + fwd * stagger;
    p.y = plantYAt(p);
    return p;
}

float Locomotion::sampleGround(float x, float z) const {
    return m_heightFn ? m_heightFn(m_heightUser, x, z) : m_groundY;
}

float Locomotion::minHalfStance() const {
    return std::max(cfg.stanceMinHalf * m_b.hip, m_rig->hipHalfWidth * 0.45f);
}

float Locomotion::turnSharpness(const CharacterState& cs) const {
    // What a step feels is the turn it has to take, and a child's step is short.
    return saturate(std::fabs(cs.angVel) * m_b.vel / 3.2f);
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
    // The foot that comes down later is the one to look for another place.
    const bool first = other.swinging && leg.swinging && leg.left <= other.left;
    Vec3 otherP = other.swinging ? other.swingTo : other.contact;
    Vec3 sep(plant.x - otherP.x, 0.0f, plant.z - otherP.z);
    float sepLen = lengthXZ(sep);
    const float minSep = cfg.footSepMin * m_b.foot;
    if (sepLen < minSep && !first) {
        float push = minSep - std::max(sepLen, 1e-4f);
        plant += right * (leg.sideSign * push);
        float otherLat = dot(Vec3(otherP.x - origin.x, 0.0f, otherP.z - origin.z), right);
        if (otherLat * leg.sideSign > 0.0f)
            plant += right * (leg.sideSign * minSep * 0.45f);
    }
    plant.y = plantYAt(plant);
    return plant;
}

// Where the body will be, along its turning arc.
Vec3 Locomotion::bodyAhead(const CharacterState& cs, float time, float& yaw, Vec3& velocity) const {
    Vec3 p = cs.pos;
    velocity = cs.velocity;
    yaw = cs.yaw;
    const int N = 4;
    const float h = clampf(time, 0.0f, 0.7f) / N;
    for (int k = 0; k < N; ++k) {
        const float dy = cs.angVel * h;
        yaw += dy;
        velocity = rotate(Quat::rotY(dy), velocity);   // the velocity turns with the body
        p += velocity * h;
    }
    return p;
}

Vec3 Locomotion::predictPlant(const Leg& leg, const CharacterState& cs, float timeAhead) const {
    if (!m_moving) return idlePlant(leg, cs);

    // Integrate the character forward along its turning arc, so the feet lead
    // into the turn instead of being dragged sideways behind the body.
    Vec3 v; float y;
    const Vec3 p = bodyAhead(cs, timeAhead, y, v);

    Vec3 fwd = yawFwd(y), right = yawRight(y);
    const float sharp = turnSharpness(cs);
    const float turnSign = (std::fabs(cs.angVel) > 0.12f) ? signf(cs.angVel) : 0.0f;
    const bool outer = turnSign != 0.0f && (leg.sideSign * turnSign) < 0.0f;
    const bool inner = turnSign != 0.0f && !outer;

    float narrow = lerpf(1.0f, cfg.stanceNarrow, cs.speedNorm);
    float latMag = (m_rig->hipHalfWidth + cfg.stanceWidth * m_b.hip) * narrow * m_b.width;
    latMag += .049f * m_b.hip * cs.crouch;
    latMag = lerpf(latMag, cfg.walkHalf * m_b.hip * m_b.width, m_walk * (1.0f - sharp));
    // Outer foot steps around the turn, wider and further forward. Inner
    // foot plants shorter, under the hip - never across the midline.
    if (outer) latMag *= lerpf(1.0f, 1.24f, sharp);
    if (inner) latMag *= lerpf(1.0f, 0.80f, sharp);
    latMag = std::max(latMag, minHalfStance());

    // On a cut the body can still be travelling across its new facing.
    // Lead the actual velocity, including lateral and backwards steps.
    const Vec3 travel = normalizeSafe(v, fwd);
    float lead = m_footLead * dot(travel, fwd);
    if (outer) lead *= lerpf(1.0f, 1.16f, sharp);
    if (inner) lead *= lerpf(1.0f, 0.55f, sharp);
    lead *= lerpf(1.0f, 0.50f, hurtOf(leg));

    // Both feet shift a little into the turn to support the lean, but the
    // old uncapped offset is what pushed the inner foot onto the wrong side.
    float into = clampf(cs.angVel * cs.speed * 0.008f, -0.050f, 0.050f) * m_b.hip;
    float lat = leg.sideSign * latMag + into + 0.55f * m_footLead * dot(travel, right);

    Vec3 plant = p + fwd * lead + right * lat;
    // The last step goes under a body that is coming to rest, not out in front of it.
    if (!cs.hasInput) {
        const float rest = 1.0f - smoothstep01((lengthXZ(cs.velocity) / m_vk - 0.35f) / 1.10f);
        const float front = std::max(m_legs[1 - leg.side].localFwd, 0.0f) > 0.10f * m_k ? -1.0f : 1.0f;
        const Vec3 stand = p + fwd * (front * 0.063f * m_k)
                         + right * (leg.sideSign * 0.85f * (m_rig->hipHalfWidth + (cfg.stanceWidth + 0.036f) * m_b.hip) * m_b.width);
        plant = lerp(plant, stand, rest);
    }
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
                lx = leg.sideSign * (minLat + 0.04f * m_b.hip);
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
    leg.ran = 0.0f;
    leg.liftPitch = leg.pitch;
    leg.liftPivot = leg.pivot;
    leg.liftPivotUp = leg.pivotUp;
    leg.swingDur = leg.left = clampf(duration, 0.11f, 0.65f);
    leg.thigh0 = leg.thigh; leg.knee0 = leg.knee; leg.point0 = leg.point;
    leg.thighVel0 = leg.thighVel; leg.kneeVel0 = leg.kneeVel; leg.pointVel0 = leg.pointVel;
    leg.beside0 = leg.beside; leg.besideVel0 = leg.besideVel;
    leg.turned = 0.0f;
    leg.hurry = 1.0f;
    leg.swingFrom = leg.contact;
    leg.swingFrom.y = plantYAt(leg.swingFrom);
    leg.swingTo = predictPlant(leg, cs, leg.swingDur);
    leg.snagged = false;
    considerSnag(leg, cs);
}

float Locomotion::heelUp() const { return lerpf(0.58f, 0.40f, m_run); }

float Locomotion::footPitchStance(float u) const {
    const float strike = lerpf(lerpf(-0.20f * (1.0f - 0.55f * m_b.toddle), strikePitch(), m_walk), m_runStrike, m_run);
    if (u < 0.14f) return lerpf(strike, 0.0f, smoothstep01(u / 0.14f));   // heel strike
    const float up = heelUp();
    if (u < up) return 0.0f;                                              // flat
    const float w = saturate((u - up) / (1.0f - up));
    const float walk = 0.52f * smoothstep01(w);                           // toe off
    // A runner's heel is still on its way up when the toes leave.
    return m_run > 0.0f ? lerpf(walk, m_runPush * w * w * (1.55f - 0.55f * w), m_run) : walk;
}

float Locomotion::footPivotStance(float u) const {
    if (u < 0.16f) return lerpf(-0.055f * m_b.foot, 0.0f, smoothstep01(u / 0.16f));
    if (u < 0.58f) return 0.0f;
    return lerpf(0.0f, 0.125f * m_b.foot, smoothstep01((u - 0.58f) / 0.42f));
}

// A straight lerp from the old plant to the new one cuts through the other
// shin as soon as the body has yawed. Bow the swing outward around the
// planted foot, the way a real swing circumducts.
Vec3 Locomotion::swingGroundPos(const Leg& leg, const Leg& other,
                                const CharacterState& cs, float t) const {
    // The ground moves backwards in the runner's frame. A quintic linger
    // at both ends of a long stride pulls a free foot past its reach, even
    // dragging the pelvis down in mid-air. Recover the heel earlier at speed.
    const float run = smoothstep01(saturate((cs.speed / m_vk - 1.0f) / 3.5f));
    float e = lerpf(smootherstep01(t), smoothstep01(t), run);
    // The hips travel evenly under all this. A foot that is already over its
    // landing with the body still on the way has the leg out straight ahead and
    // hanging, so it keeps part of its way for the end.
    if (m_moving) {
        const float with = lerpf(smoothstep01(t), t, 1.0f - m_duty);
        e = lerpf(e, with, 0.80f);
    }
    // A leg in the air hangs from hips that turn, and goes round with them. Left on
    // the old line over the ground it ends up beside a body that has turned away.
    Vec3 from = leg.swingFrom;
    if (leg.turned != 0.0f)
        from = cs.pos + rotate(Quat::rotY(leg.turned), Vec3(from.x - cs.pos.x, 0.0f, from.z - cs.pos.z));
    Vec3 ground = lerp(from, leg.swingTo, e);
    // Bow away from the body. Choosing a side of the touchdown chord
    // flips the arc in one frame as the chord swings through a right angle.
    const Vec3 outward = yawRight(cs.yaw) * leg.sideSign;
    const float bow = (cfg.swingCircumduct * m_b.hip
                       + 0.075f * m_b.hip * turnSharpness(cs)
                       - (m_moving ? 0.0f : 0.03f * m_b.hip))
                      * std::sin(PI * saturate(t));
    ground += outward * bow;
    // It passes on its own side of the hips and of the leg that stands, wherever
    // the turn has taken that one.
    const float lateral = dot(ground - cs.pos, outward);
    float least = minHalfStance();
    // Turned in under a turning body, that foot has its toes in the way too.
    const float toes = 0.10f * std::max(0.0f, dot(yawFwd(other.contactYaw), outward));
    least += other.stanceW * std::max(0.0f, dot(other.contact - cs.pos, outward) + (cfg.legClear + toes) * m_b.foot - least);
    ground += outward * (smoothstep01(t / 0.25f) * std::max(0.0f, least - lateral));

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
            float dur = (1.0f - duty) / std::max(m_cadence, 0.7f);
            // Setting off into a turn the cadence is still next to nothing, and half
            // a second is a long time to hang over a body that is spinning.
            dur = lerpf(dur, std::min(dur, 0.25f * m_b.vel), turnSharpness(cs));
            if (lp[i] < duty) leg.armed = true;
            const bool phaseUp = (leg.armed && lp[i] >= duty) ||
                                 (m_cadence * dt > (1.0f - duty));
            if (phaseUp) offer(i, dur, 1.0f + (lp[i] - duty));

            // Turning, accelerating, or a long frame can also move a whole
            // stance past touchdown. A trailing foot near the reach limit
            // must take priority even while the other leg is recovering.
            // Counted from where this foot belongs, not from the middle: stepping to
            // the right the left one starts a hip's breadth behind already.
            const Vec3 behind = cs.pos + yawRight(cs.yaw) * (leg.sideSign * minHalfStance()) - leg.contact;
            if (dot(behind, cs.velocity) > cs.speed * lerpf((0.49f + 0.09f * m_walk) * m_k, m_runTravel - m_runLead + 0.12f * m_k, m_run))
                offer(i, dur, 3.0f + lengthXZ(behind));
            // Picking up speed, a runner's leg is out straight before the clock says
            // so. It has pushed all it can: up, or it pulls the hips down after it.
            else if (m_run > 0.5f && leg.thigh < 0.0f) {
                // The rising heel gives back most of what the hips run away with, so the
                // knee's own speed tells the next frame, not the speed of the body.
                const float L1 = m_rig->thighLen, L2 = m_rig->calfLen;
                const float next = std::max(leg.knee + std::min(leg.kneeVel, 0.0f) * dt, 0.0f);
                if (L1 * L1 + L2 * L2 + 2.0f * L1 * L2 * std::cos(next) > sq(0.984f * (L1 + L2))) offer(i, dur, 2.35f);
            }

            Quat qyi = conjugate(Quat::rotY(cs.yaw));
            Vec3 local = rotate(qyi, leg.contact - cs.pos);
            const float lat = local.x * leg.sideSign;
            if (leg.plantedTime <= 0.07f && lat > 0.0f) continue;
            const float twist = std::fabs(wrapPi(cs.yaw - leg.contactYaw));
            if (lat < 0.024f * m_b.hip)
                offer(i, dur, 3.4f - lat * 8.0f);
            else if (twist > lerpf(cfg.twistLift, 0.45f, m_run))
                offer(i, dur, 2.1f + twist);
        }
        if (best >= 0) {
            const Leg& other = m_legs[1 - best];
            if (other.swinging && other.swingT < lerpf(0.58f, 0.36f, m_run) && bestScore < 2.4f)
                best = -1;
            // Walking, a foot waits for the other one to land: a turn is not
            // a reason to have both of them in the air. Twisted as far as it goes
            // (2.1 + 0.76 rad) it does not wait, it would be dragged round.
            else if (other.swinging && other.swingT < 0.92f &&
                     bestScore < 2.86f && cs.speed < 1.9f * m_vk)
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
    const float dur = lerpf(cfg.idleStepTime * m_b.vel, 0.150f, spin);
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
                          lat < 0.030f * m_b.hip;
        if (!need) continue;
        const float score = posErr + angErr * 0.40f
                            + std::max(0.0f, 0.10f * m_b.hip - lat) * 5.0f;
        offer(i, dur, score);
    }
    if (best >= 0) {
        const Leg& other = m_legs[1 - best];
        // A man at rest never has both feet off the ground, unless he is spun round or pushed.
        if (other.swinging && other.swingT < 0.60f && bestScore < 0.27f)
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
        leg.pitchWas = leg.pitch;

        if (leg.swinging) {
            // A running foot lands when the clock says so, whatever the speed did on
            // the way: the hips are falling to meet it at that very moment.
            float rate = dt / leg.swingDur;
            if (m_run > 0.0f && m_moving && lp[i] > 0.8f * m_duty) {
                const float due = (1.0f - lp[i]) / std::max(m_cadence, 0.7f) + dt;
                rate = lerpf(rate, clampf(dt * (1.0f - leg.swingT) / due, 0.6f * rate, 1.4f * rate), m_run);
            }
            // Walking round a corner, the foot that stands is twisted under a body that
            // goes on turning. The one in the air comes down in time to take over.
            if (m_moving && !other.swinging) {
                const float twist = wrapPi(cs.yaw - other.contactYaw) * signf(cs.angVel);
                const float room = std::max((0.52f - twist) / std::max(std::fabs(cs.angVel), 0.05f), 0.05f);
                const float strolls = cs.hasInput ? 1.0f - smoothstep01((cs.speed / m_vk - 1.7f) / 0.6f) : 0.0f;
                leg.hurry = damp(leg.hurry, lerpf(1.0f, clampf(leg.left / room, 1.0f, 1.6f), strolls), 24.0f, dt);
            }
            rate *= leg.hurry;
            leg.swingT = saturate(leg.swingT + rate);
            leg.turned += cs.angVel * dt;
            float remain = dt * (1.0f - leg.swingT) / rate;
            // The other foot leaving early sets the clock on and this one has to be
            // down sooner. The body will not have got as far by then, and the landing
            // comes back with it - left where it was, the leg shot out after it.
            const float due = std::max(leg.left - dt, 0.0f);
            if (m_moving && std::fabs(remain - due) > 0.004f) {
                Vec3 v; float y0, y1;
                const Vec3 p0 = bodyAhead(cs, due, y0, v), p1 = bodyAhead(cs, remain, y1, v);
                leg.swingTo = p1 + rotate(Quat::rotY(y1 - y0), leg.swingTo - p0);
            }
            leg.left = remain;

            // Re-predict the touchdown every frame so the foot tracks a turn
            // that started after the leg left the ground.
            Vec3 want = predictPlant(leg, cs, remain);
            leg.swingTo = lerp(leg.swingTo, want, 1.0f - std::exp(-14.0f * dt));
            // The new place comes over a few frames, and in those the old one may be on
            // the wrong side of a body that changed its mind.
            if (m_moving) {
                Vec3 v; float y;
                const Vec3 p = bodyAhead(cs, remain, y, v), out = yawRight(y) * leg.sideSign;
                const float at = dot(leg.swingTo - p, out);
                leg.swingTo += out * std::max(0.0f, minHalfStance() - at);
                // ... or so far out that a runner would have to throw the leg there.
                if (m_run > 0.0f) leg.swingTo += out * (m_run * std::min(0.0f, cfg.runWidest * m_b.hip - at));
            }
            considerSnag(leg, cs);

            const float t = leg.swingT;
            Vec3 ground = swingGroundPos(leg, other, cs, t);

            const float lip = std::max(0.0f, leg.swingTo.y - leg.swingFrom.y);
            float h = (m_moving ? m_stepHeight : 0.045f * m_k) * std::sin(PI * std::pow(t, 0.72f));
            // That curve leaves the ground at full speed, and the knee jerks with it.
            // The square of it starts from rest and tops out just as high.
            if (m_moving)
                h = lerpf(h, h * std::sin(PI * std::pow(t, 0.72f)), 0.90f - 0.60f * m_b.toddle);
            h *= 1.0f + 0.22f * turnSharpness(cs);
            h *= lerpf(1.0f, 1.32f, hurtOf(leg));
            // A stair is a plant on a higher tread, not a slide up the riser.
            // The chord already lerps the sole; this is the extra lift that
            // clears the nose of the step.
            h += lip * 0.88f * std::sin(PI * saturate(t));
            leg.contact = Vec3(ground.x, ground.y + h, ground.z);

            float yawTarget = m_moving ? (cs.yaw + cs.angVel * remain) : idleYaw(cs, i);
            // Come down turned ahead of the body by half of what it will turn
            // over this foot. The way round is the body's way: a target more
            // than half a turn off would take the toes round backwards.
            const float ahead = m_moving ? clampf(cs.angVel * (remain + 0.10f), -1.0f, 1.0f)
                                         : wrapPi(yawTarget - cs.yaw);
            const float left = wrapPi(cs.yaw - leg.contactYaw) + ahead;
            leg.contactYaw = wrapPi(leg.contactYaw + left * saturate(2.0f * dt / (remain + 2.0f * dt)));

            // Roll off the actual toe contact, tuck the heel behind the
            // runner, then reach the next plant on the heel. Losing the
            // toe pivot in one frame used to drop the ankle by 6 cm.
            const float release = smoothstep01(saturate(t / 0.25f));
            const float reach = smoothstep01(saturate((t - 0.20f) / 0.48f));
            const float heel = smoothstep01(saturate((t - 0.78f) / 0.22f));
            const float tuck = 0.35f + 0.52f * cs.speedNorm;
            const float pitchAir = lerpf(tuck, -0.12f, reach) - 0.08f * heel;
            leg.pitch = lerpf(leg.liftPitch, pitchAir * m_gaitIntensity *
                              lerpf(1.f,.55f,cs.crouch), release);
            leg.pivot = leg.liftPivot * (1.0f - release)
                      - 0.055f * m_b.foot * heel * m_gaitIntensity;
            leg.pivotUp = leg.liftPivotUp * (1.0f - release);

            if (leg.swingT >= 1.0f) {
                ground = keepPlantClear(Vec3(ground.x, plantYAt(ground), ground.z),
                                        leg, cs.pos, cs.yaw);
                leg.swinging = false;
                leg.contact = ground;
                leg.plantedTime = 0.0f;
                leg.justLanded = true;
                // A fast stance may last just this frame. Waiting for the
                // next tick to arm can leave a foot behind for a full cycle.
                leg.armed = lp[i] < dutyFor(leg);
                leg.stood = 0.0f;
                if (m_walk > 0.0f) leg.pitch = lerpf(leg.pitch, strikePitch(), m_walk);
                if (m_run > 0.0f) leg.pitch = lerpf(leg.pitch, m_runStrike, m_run);
                pushFootstep(i, leg.contact, cs);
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
                                 (leg.sideSign * (m_rig->hipHalfWidth + cfg.stanceWidth * m_b.hip) * m_b.width);
                const Vec3 delta(hip.x - leg.contact.x, 0.0f, hip.z - leg.contact.z);
                const float dist = lengthXZ(delta);
                const float creep = m_feel.slip * 0.28f * dt;
                if (dist > 0.004f)
                    leg.contact += delta * (std::min(creep, dist) / dist);
            }

            // A planted sole can twist a little on the ball. Past that the
            // next step has to pick it up - we do not let it stay at 90°.
            const float twist = wrapPi(cs.yaw - leg.contactYaw);
            // The sole is not dragged round: it stays, and the foot steps.
            const float maxHold = lerpf(0.78f, 0.62f, m_run);
            if (std::fabs(twist) > maxHold)
                leg.contactYaw = cs.yaw - signf(twist) * maxHold;
            else if (std::fabs(cs.angVel) > 0.30f)
                leg.contactYaw = dampAngle(leg.contactYaw, cs.yaw, 0.64f, dt);

            // On a cut the other leg may reset the gait clock just as this
            // heel hits the ground. Roll each sole from its own touchdown.
            const float duty = std::max(0.001f, dutyFor(leg));
            // (A walk that is only just gathering speed is counted step by step: the clock
            // of the moment, held against all the time he stood before, says "done".)
            leg.stood = !m_moving ? 0.5f : saturate(m_walk > m_run ? leg.stood + m_tick * dt / duty : leg.plantedTime * m_cadence / duty);
            const float u = leg.stood;
            const float rolled = leg.pitch;
            leg.pitch = footPitchStance(u) * m_gaitIntensity * lerpf(1.f,.56f,cs.crouch);
            leg.pivot = footPivotStance(u) * m_gaitIntensity;
            leg.pivotUp = 0.0f;
            if (u >= heelUp()) {
                // With the sole flat the pivot moves nothing, so it may go to the
                // ball in one step: from there on the heel comes up and the toes
                // stay where they are.
                leg.pivot = m_rig->plan.ballZ;
                leg.pivotUp = m_rig->plan.ballY;
            }
            // Stopping, setting off again and a change of pace all move the clock, and
            // the heel would slap down or fly up in one frame and jerk the hips along.
            if (leg.plantedTime > 1.5f * dt && rolled >= 0.0f) {
                const float eased = clampf(leg.pitch, std::max(rolled - 5.0f * dt, 0.0f),
                                           rolled + lerpf(8.0f, 40.0f, m_run) * dt);
                if (eased > leg.pitch) {
                    leg.pivot = m_rig->plan.ballZ;
                    leg.pivotUp = m_rig->plan.ballY;
                }
                leg.pitch = eased;
            }
        }

        leg.stanceW = damp(leg.stanceW, leg.swinging ? 0.0f : 1.0f, 16.0f, dt);

        // ---- ankle target from the contact point ---------------------------
        Quat footRot = Quat::rotY(leg.contactYaw + leg.sideSign * cfg.toeOutAngle) *
                       Quat::rotX(leg.pitch);
        // The sole points where the toes do; a pivot laid along the heading walks
        // a centimetre sideways as it goes from heel to ball.
        const Vec3 footFwd = yawFwd(leg.contactYaw + leg.sideSign * cfg.toeOutAngle);
        Vec3 ankle = leg.contact + footFwd * leg.pivot +
                     rotate(footRot, Vec3(0.0f, m_rig->ankleHeight - leg.pivotUp, -leg.pivot));
        ankle.y += leg.pivotUp;
        ankle.y = std::max(ankle.y, plantYAt(leg.contact) + 0.035f * m_k);
        leg.ankle = ankle;

        m_dbg[i].ankleTarget = ankle;
        m_dbg[i].contact = leg.contact;
        m_dbg[i].predicted = leg.swingTo;
        m_dbg[i].swinging = leg.swinging;
        m_dbg[i].left = leg.swinging ? leg.left : 0.0f;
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
        wantHip = m_idleHip * 0.066f * m_b.hip * lerpf(1.0f, 0.36f, cs.crouch);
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
    const float relaxed = smoothstep01(idle) * (1.0f - cs.crouch) *
                          (1.0f - armed) * (1.0f - m_aimWeight);
    const float loadBias = clampf(m_idleShift / (0.066f * m_b.hip), -1.0f, 1.0f);
    // A soaked coat closes the chest. Cold does the same and adds a
    // shiver. Heat and an empty tank drop the ribs. A gun in the hand
    // is a little of both: you do not stroll with a rifle the way you
    // stroll empty.
    m_hunch = damp(m_hunch, rainH * 0.14f + cold * 0.16f + spent * 0.16f
                            + hot * 0.06f + armed * 0.045f, 2.20f, dt);
    m_shrug = damp(m_shrug, rainH * 0.11f + cold * 0.17f, 2.20f, dt);

    // Effort changes the rate at the current point of a breath. Multiplying
    // the whole scene time by a changing rate makes a tired chest strobe.
    const float effort = std::max(spent, cs.speedNorm * cs.speedNorm);
    m_winded = damp(m_winded, effort, effort > m_winded ? 1.3f : 0.36f, dt);
    const float rate = 1.42f + 1.80f * m_winded + 0.24f * hot + 0.12f * noise1(m_time * 0.51f);
    m_breathPhase = std::fmod(m_breathPhase + rate * dt, TWO_PI);
    const float inhale = std::sin(m_breathPhase) + 0.14f * std::sin(2.0f * m_breathPhase);
    const float breath = inhale * (0.005f + 0.006f * idle + 0.013f * m_winded + 0.004f * hot);
    const float shiver = cold * (0.50f + 0.50f * spent)
                       * noise1(m_time * 9.2f) * 0.034f;
    float idleSwayX = noise1(m_time * 0.37f + 1.7f) * 0.012f * m_k * idle;
    float idleSwayY = noise1(m_time * 0.29f + 4.2f) * 0.010f * m_k * idle;

    // ---- pelvis ------------------------------------------------------------
    // The hips catch a stop before the arms settle. A short release keeps
    // the knees flexed through the last step, even after speed reaches zero.
    const float braking = saturate(-cs.accelFwd / 7.5f) * saturate(cs.speed / m_vk);
    m_brace = damp(m_brace, braking, braking > m_brace ? 16.0f : 4.8f, dt);
    // A small child has not learnt to keep the weight between the feet yet: the
    // hips go over to whichever foot is down.
    float pelvisXTarget = support.x * (cfg.pelvisFollowSupport + 0.30f * m_b.toddle * m_gaitIntensity)
                        + m_idleShift * idle + idleSwayX * (1.0f + 0.8f * m_b.toddle);
    if (m_limp > 0.03f && m_limpSide >= 0) {
        // Weight goes onto the good leg. The hurt hip drops; the trunk
        // lists that way so the short plant does not have to take it.
        const float sign = (m_limpSide == 0) ? -1.0f : 1.0f;
        pelvisXTarget -= sign * 0.038f * m_b.hip * m_limp;
    }
    // Shift the hips behind the heels as the torso comes forward. During
    // a low walk keep the weight closer to the forward support foot.
    const float sitBack = lerpf(.153f,.108f,m_gaitIntensity) * cs.crouch;
    float pelvisZTarget = support.z * 0.10f - (0.030f * m_brace + sitBack) * m_k;
    // A run lands under the body: there is nothing to follow from foot to foot.
    pelvisXTarget *= 1.0f - 0.45f * m_run;
    pelvisZTarget = lerpf(pelvisZTarget, -0.030f * m_brace * m_k, swung());
    // ... but in a corner all of the body lies into it, the hips with it.
    pelvisXTarget += 0.15f * m_k * m_leanSide.value * m_run;
    follow(m_pelvisX, pelvisXTarget, cfg.pelvisFreq / m_b.vel, dt);
    follow(m_pelvisZ, pelvisZTarget, cfg.pelvisFreq / m_b.vel, dt);

    float pelvisYawTarget = clampf(-(rf.z - lf.z) / m_b.len * cfg.pelvisYawFromFeet, -0.30f, 0.30f)
                            * (m_gaitIntensity + 0.85f * relaxed);
    // Which leg is behind, -1 the left one to +1 the right one; the springs that
    // hang on it are a twentieth of a cycle late, so it runs that much ahead.
    const float runs = m_runBody;
    const float drive = runs > 0.0f ? -std::cos(TWO_PI * (m_beat - m_duty + 0.02f)) : 0.0f;
    // Walking the leg that has just landed is the one in front, and the hip above it
    // goes five degrees with it. No more: the rest looks like a man wringing himself out.
    const float walks = m_walk * (1.0f - runs);
    const float stroll = std::cos(TWO_PI * (m_beat + 0.02f)) * saturate(cs.speed / (1.45f * m_vk));
    const float runFreq = lerpf(1.0f, 3.4f, std::max(runs, walks));
    pelvisYawTarget = lerpf(pelvisYawTarget, 0.090f * stroll, walks);
    pelvisYawTarget = lerpf(pelvisYawTarget, m_runHips * drive, runs);
    follow(m_pelvisYaw, pelvisYawTarget, cfg.chestFreq * runFreq / m_b.vel, dt);

    // landing impact -> the pelvis dips and springs back
    for (int i = 0; i < 2; ++i) {
        if (m_legs[i].justLanded)
            m_pelvisY.vel -= (0.22f + 1.15f * cs.speedNorm) * m_gaitIntensity * m_k * (1.0f - swung()) *
                             m_feel.stiffness * lerpf(1.f,.46f,cs.crouch) / m_b.vel;
    }
    // The walk sinks a little as it hurries. The run has its own height.
    float crouch = lerpf(lerpf(-cfg.crouchAtSpeed * m_k * cs.speedNorm, m_walkHip - rig.hipHeight, m_walkIn),
                         m_runHip - rig.hipHeight, m_run) + idleSwayY
                 - (0.028f * m_limp + 0.055f * m_brace) * m_k
                 - (spent * 0.036f + rainH * 0.012f + hot * 0.018f + m_landW * 0.050f) * m_k;
    crouch -= cs.crouch * m_k * (cfg.crouchDrop - .018f*m_gaitIntensity);
    follow(m_pelvisY, std::max(crouch,-.45f*rig.hipHeight), cfg.pelvisFreq / m_b.vel, dt);

    // ---- lean --------------------------------------------------------------
    float turnLean = clampf(cfg.leanTurnScale * std::atan2(cs.speed * cs.angVel, 9.81f),
                            -cfg.leanTurnMax, cfg.leanTurnMax);
    float fwdLean = clampf(std::atan2(cs.accelFwd, 9.81f) * 0.60f, -0.22f, 0.34f)
                    + lerpf(cfg.leanSpeedBase * cs.speedNorm, m_runLean, runs);
    follow(m_leanFwd, fwdLean, cfg.leanFreq / m_b.vel, dt);
    if (m_limp > 0.03f && m_limpSide >= 0) {
        const float sign = (m_limpSide == 0) ? -1.0f : 1.0f;
        turnLean -= sign * 0.10f * m_limp;
    }
    // A corner at a run is over in four tenths of a second, and the lean is what
    // makes it: it has to be there while it lasts.
    follow(m_leanSide, turnLean, lerpf(cfg.leanFreq, 3.0f, m_runBody) / m_b.vel, dt);

    float leanF = m_leanFwd.value + cs.crouch * lerpf(.47f,.36f,m_aimWeight);
    float leanS = m_leanSide.value;
    // ... and the trunk leans over that foot in one piece with the head.
    const float waddle = (wr - wl) * m_gaitIntensity * m_b.toddle * (1.0f - 0.5f * cs.speedNorm);
    leanS += 0.075f * waddle;

    // pelvis roll: the hip on the swing side drops slightly
    const float supportSide = (wr - wl) * m_gaitIntensity;
    float pelvisRoll = -supportSide * 0.055f - m_idleShift * idle / m_b.hip
                     - 0.024f * loadBias * relaxed;

    pose.localRot[rig.pelvis] = Quat::rotY(m_pelvisYaw.value) *
                                qPitchFwd(leanF * 0.30f) *
                                qLeanRight(leanS * 0.45f + pelvisRoll);

    // ---- spine -------------------------------------------------------------
    // A walk looks into the turn; a run's mass is still going the old
    // way, so the chest lags the hips the faster you go.
    const float leadU = 1.0f - saturate((cs.speed / m_b.vel - 1.10f) / 3.20f);
    float torsoTrail = cs.angVel * lerpf(-0.065f, 0.055f, leadU);

    // Standing, a long look is not just the neck. The chest comes
    // around after the head; the hips stay with the plants. A run
    // puts the eyes back on the path, so this stays out of it.
    const Vec3 ahead = yawFwd(cs.yaw);
    Vec3 look = m_lookOn ? m_lookDir : ahead;
    const float runW = saturate((cs.speed / m_b.vel - 0.35f) / 3.40f);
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

    // Read the requested turn while angular velocity is still building.
    // A deliberate look or camera aim takes priority over this anticipation.
    const float freeLook = (1.0f - m_aimWeight) *
        (1.0f - smoothstep01((std::fabs(gazeYaw) + std::fabs(gazePitch) - 0.08f) / 0.35f));
    m_turnLead = damp(m_turnLead, cs.hasInput ? clampf(cs.turnError, -1.5f, 1.5f) : 0.0f,
                      18.0f, dt);
    const float lead = m_turnLead * freeLook;
    const float idleLook = (1.0f - runW) * (0.40f + 0.60f * idle);
    const float lookPull = saturate((std::fabs(gazeYaw) - 0.22f) / 0.75f);
    const float chestLook = clampf(gazeYaw, -0.62f, 0.62f)
                          * 0.38f * idleLook * lookPull;
    float spineYawTotal = -m_pelvisYaw.value * (1.0f + cfg.spineCounterYaw * (1.0f - 0.7f * m_b.toddle))
                        + torsoTrail + chestLook + 0.14f * lead;
    if (walks > 0.0f)
        spineYawTotal = lerpf(spineYawTotal, -m_pelvisYaw.value - 0.095f * stroll + torsoTrail + chestLook + 0.14f * lead, walks);
    // Running, the shoulders go against the hips with the arms.
    if (runs > 0.0f)
        spineYawTotal = lerpf(spineYawTotal, -m_pelvisYaw.value - m_runChest * drive + torsoTrail + 0.14f * lead, runs);
    follow(m_chestYaw, spineYawTotal, cfg.chestFreq * runFreq / m_b.vel, dt);

    float perSpineYaw   = m_chestYaw.value / 3.0f;
    float perSpinePitch = leanF * 0.26f - breath + m_hunch * 0.42f + shiver * 0.45f
                        + m_brace * 0.055f - aimElev * 0.20f * m_aimWeight
                        - clampf(gazePitch, -0.20f, 0.16f) * 0.22f * idleLook;
    float perSpineRoll  = leanS * 0.20f - pelvisRoll * 0.41f;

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
    // The face of a runner stays on the road whatever the shoulders do.
    float headYawTarget = -torsoYaw * lerpf(0.50f, 0.92f, std::max(runs, walks))
                          + clampf(gazeYaw, -0.92f, 0.92f)
                          + clampf(cs.angVel * 0.13f * freeLook + lead * 0.32f, -0.58f, 0.58f)
                          + noise1(m_time * 0.43f + 2.1f) * 0.08f * idle * freeLook;
    // Positive X rotation points the face down. The gaze's Y goes up.
    float headPitchTarget = -torsoPitch * lerpf(lerpf(.48f,.86f,cs.crouch), 0.80f, runs)
                            - clampf(gazePitch, -0.42f, 0.36f)
                            + 0.04f * cs.speedNorm
                            + rainH * 0.11f + cold * 0.07f + spent * 0.05f
                            + noise1(m_time * 0.31f) * 0.03f * idle * freeLook;
    float headRollTarget = -leanS * (0.38f - 0.30f * m_b.toddle);

    follow(m_headYaw, headYawTarget, cfg.headFreq * runFreq / m_b.vel, dt);
    follow(m_headPitch, headPitchTarget, cfg.headFreq / m_b.vel, dt);
    follow(m_headRoll, headRollTarget, cfg.headFreq / m_b.vel, dt);

    pose.localRot[rig.neck] = Quat::rotY(m_headYaw.value * 0.35f) *
                              qPitchFwd(m_headPitch.value * 0.35f) *
                              qLeanRight(m_headRoll.value * 0.35f);
    pose.localRot[rig.head] = Quat::rotY(m_headYaw.value * 0.65f) *
                              qPitchFwd(m_headPitch.value * 0.65f) *
                              qLeanRight(m_headRoll.value * 0.65f);

    // ---- arms --------------------------------------------------------------
    // At two the arms still balance: up, bent, away from the sides and hardly
    // swinging. They come down over the next year or two of walking.
    // In a cut the steps come half as fast again: the arms go shorter, the hands
    // up to the ribs, over the knee that is suddenly on their side.
    const float calm = 1.0f - 0.75f * turnSharpness(cs);
    m_armCalm = damp(m_armCalm, calm, (calm < m_armCalm ? 11.0f : 3.0f) / m_b.vel, dt);
    const float guard = m_b.guard * lerpf(0.40f, 1.0f, m_gaitIntensity)
                      * (1.0f - 0.5f * armed) * (1.0f - 0.35f * cs.crouch);
    for (int i = 0; i < 2; ++i) {
        float sideSign = m_legs[i].sideSign;
        const float loaded = sideSign * loadBias;
        // Only the difference between feet drives the arm pendulum. Both
        // feet trailing the body in flight should not throw both hands up.
        const float stride = (m_legs[1 - i].localFwd - m_legs[i].localFwd) * (0.5f / m_k);
        float target = stride * cfg.armSwingGain * (1.0f + 0.48f * cs.speedNorm)
                     * m_gaitIntensity - 0.28f * cs.speedNorm;
        target += std::sin(m_time * 0.8f + i * 2.1f) * 0.025f * idle;   // idle micro sway
        // Flexion at rest is shared between upper arm and forearm. The elbow
        // settles behind the ribs and the hand falls back towards the thigh.
        target -= relaxed * (0.12f + 0.026f * loaded);
        // A hard stop puts the hands out. The feet are busy; the arms
        // are what keep the mass from going over them.
        target += 0.26f * m_brace + sideSign * 0.08f * lead;
        // Empty, the hands find the thighs. Armed, the right hand stays
        // where a holstered pistol still lives.
        target += spent * idle * 0.20f;
        target = lerpf(target, target*.54f + .24f - sideSign*.060f, cs.crouch);
        const float gunHand = (i == 1) ? lerpf(1.0f, 0.12f, armed)
                                       : lerpf(1.0f, 0.52f, armed);
        target *= gunHand;
        const float wander = noise1(m_time * 0.62f + 5.3f * (float)i) * guard;
        target = lerpf(target, target * 0.30f - 0.10f, guard) + 0.09f * wander;
        // A runner's arm works from the shoulder, bent, against its own leg.
        const float back = i == 0 ? -drive : drive;       // +1 = this leg is behind, this arm in front
        if (runs > 0.0f)
            target = lerpf(target, (m_runArmMid + m_runArm * m_armCalm * back
                                    * cfg.armSwingGain / 0.95f) * lerpf(1.0f, gunHand, 0.7f)
                                   + 0.20f * m_brace, runs * (1.0f - 0.7f * guard));
        follow(m_armSwing[i], target, cfg.armFreq * runFreq / m_b.vel, dt);

        float swing = m_armSwing[i].value;
        // At each reversal the wrist finishes the old arc after the elbow.
        m_forearmFollow[i] = damp(m_forearmFollow[i], swing, 14.0f, dt);
        const float lag = clampf(m_forearmFollow[i] - swing, -0.28f, 0.28f);
        float elbow = lerpf(cfg.elbowMin, cfg.elbowMax, cs.speedNorm) +
                      swing * 0.34f + lag * 0.60f
                      + armed * (i == 1 ? 0.22f : 0.06f)
                      + cold * 0.10f + .56f*cs.crouch
                      + relaxed * (0.21f - 0.046f * loaded + 0.012f * inhale)
                      + guard * 0.84f + 0.14f * wander;
        if (runs > 0.0f)
            elbow = lerpf(elbow, m_runElbow + 0.60f * (1.0f - m_armCalm) + m_runElbowSwing * m_armCalm * clampf((swing - m_runArmMid) / std::max(m_runArm, 0.1f), -1.2f, 1.2f), runs);
        float abduct = 0.075f + 0.11f * cs.speedNorm + std::fabs(swing) * 0.06f;
        abduct *= lerpf(1.0f, 0.58f, saturate(rainH + cold));
        // The hip moves under the arm on the weight-bearing side. Open that
        // shoulder a little to keep the wrist outside the trouser seam.
        abduct += 0.09f * runs;
        abduct += .165f * cs.crouch + relaxed * (0.12f + 0.095f * loaded);
        abduct += shiver * sideSign * 0.35f + 0.12f * m_brace
                + 0.10f * saturate(-sideSign * lead)
                + guard * 0.34f + m_b.clear
                + m_b.young * (0.06f * cs.crouch + 0.05f * idle);

        pose.localRot[rig.clav[i]] = Quat::rotY(-sideSign * swing * 0.05f) *
                                     qLeanRight(sideSign * (-0.02f - 0.06f * std::max(0.0f, swing)
                                                            - breath * 2.0f) - 0.045f * supportSide
                                                + relaxed * (0.035f * loadBias + sideSign * 0.023f)) *
                                     qPitchFwd(m_shrug + shiver * 0.55f);

        pose.localRot[rig.upperarm[i]] = qSwingFwd(swing) *
                                         Quat::rotZ(sideSign * abduct) *
                                         Quat::rotY(-sideSign * (0.10f - 0.42f * guard + 0.14f * runs));

        pose.localRot[rig.lowerarm[i]] = qSwingFwd(clampf(elbow, 0.10f, lerpf(1.62f, 2.15f, runs))) *
                                         Quat::rotZ(-sideSign * relaxed * 0.216f) *
                                         Quat::rotY(-sideSign * 0.12f);

        pose.localRot[rig.hand[i]] = qSwingFwd(0.10f + 0.10f * swing + lag * 0.42f
                                               - relaxed * 0.20f) *
                                     Quat::rotZ(sideSign * 0.08f);
    }

    // ---- pelvis height: lower it until both legs can actually reach ---------
    // 0.985 of a leg is a knee that never gets under 20 degrees, a man about to
    // sit down. This one stands at 10 and walks at 16; any straighter and the
    // knee starts to snap.
    // A runner lands on a leg planned a little straighter than that; asked for 16
    // degrees his hips dropped three millimetres in the frame of every landing.
    float maxReach = rig.legReach * lerpf(lerpf(lerpf(0.996f, 0.990f, m_gaitIntensity), 0.9975f, m_walk), 0.995f, m_run);
    // IK can pull the hip down on an unexpected long plant. Let the knees
    // extend over time when that constraint is released.
    float yOff = std::min(m_pelvisY.value + m_bounce, m_pelvisYOffset + lerpf(1.15f, 2.0f, m_run) * m_k * dt);
    Vec3 bindPelvis = sk.bones[rig.pelvis].bindLocalPos;

    // Nobody crouches below their own knees. Without this floor the search
    // below will follow a foot anywhere: one missed step, and it walks the
    // whole body into the ground looking for a contact that is already metres
    // behind it. A deep squat is about half the leg, so that is the limit.
    const float maxDrop = rig.hipHeight * 0.45f;

    if (m_walk > 0.0f) {
        pose.localPos[rig.pelvis] = bindPelvis + Vec3(m_pelvisX.value, yOff, m_pelvisZ.value);
        pose.computeWorld(sk);
        for (int i = 0; i < 2; ++i) rollWalkingFoot(m_legs[i], pose.worldPos[rig.thigh[i]], dt);
    }

    for (int it = 0; it < 5; ++it) {
        pose.localPos[rig.pelvis] = bindPelvis + Vec3(m_pelvisX.value, yOff, m_pelvisZ.value);
        pose.computeWorld(sk);

        float worst = 0.0f;
        for (int i = 0; i < 2; ++i) {
            const Vec3 hip = pose.worldPos[rig.thigh[i]];
            float d = length(m_legs[i].ankle - hip);
            // A leg in the air does not pull the hips down: it is out straight for
            // a moment and the foot comes as far as it comes. By the landing the
            // hips have to be there.
            const Leg& leg = m_legs[i];
            float loose = leg.swinging ? 0.09f * m_b.len * smoothstep01(leg.swingT / 0.22f)
                                       * smoothstep01((1.0f - leg.swingT) / 0.60f) : 0.0f;
            // A runner's comes from the hip and can not pull on it at all.
            // For the landing the hips have to be there, though, and not in one frame.
            if (leg.swinging) loose += m_run * m_k * smoothstep01((1.0f - leg.swingT) / 0.35f) + m_walk * m_k;
            // Come down a little further than the hips were told, that foot takes them
            // along over two or three frames and not in one.
            const float gently = (leg.swinging || leg.plantedTime < 0.25f) && m_moving
                               ? std::max(yOff - m_pelvisYOffset + (2.0f + 25.0f * (leg.swinging ? 0.0f : std::max(leg.plantedTime - 0.08f, 0.0f)))
                                                                   * m_k / m_b.vel * dt, 0.0f) : 1.0f;
            worst = std::max(worst, std::min(d - maxReach - loose, gently));
            // A walker's hips have no flight to fall through: they go down evenly, to
            // where that foot can reach the ground by the time it gets there.
            if (leg.swinging && m_walk > 0.0f) {
                const Vec3 on = yawFwd(cs.yaw + cs.angVel * leg.left);
                const float heel = -0.055f * m_b.foot, s1 = std::sin(strikePitch()), c1 = std::cos(strikePitch());
                const Vec3 rel = leg.swingTo + on * (heel + rig.ankleHeight * s1 - heel * c1) - hip - cs.velocity * leg.left;
                const float up = leg.swingTo.y + rig.ankleHeight * c1 + heel * s1
                               + std::sqrt(std::max(maxReach * maxReach - rel.x * rel.x - rel.z * rel.z, 0.5f * maxReach * maxReach));
                const float most = std::max(yOff - m_pelvisYOffset + 1.6f * m_k / m_b.vel * dt, 0.0f);
                worst = std::max(worst, std::min((hip.y - up - 0.65f * m_k / m_b.vel * leg.left) * saturate(12.0f * m_walk), most));
            }
        }
        if (worst <= 0.0008f) break;
        yOff = std::max(yOff - worst * 0.94f, -maxDrop);
    }
    m_pelvisYOffset = yOff;
}

// ---------------------------------------------------------------------------
//  The running leg in the air. It leaves the ground with the angles and the speed
//  it had there, folds, drives the knee up and comes down onto the next plant with
//  the speed the ground will have under it - so the knee has nothing to jerk over.
//  Worked out from the hip as it is now, after the pelvis is placed; what a walk
//  would do with the same foot is already in leg.ankle.
// ---------------------------------------------------------------------------
void Locomotion::swingRunningLegs(const CharacterState& cs, float dt, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const float L1 = rig.thighLen, L2 = rig.calfLen;
    const Vec3 fwd = yawFwd(cs.yaw), right = yawRight(cs.yaw);
    for (int i = 0; i < 2; ++i) {
        Leg& leg = m_legs[i];
        const Vec3 hip = pose.worldPos[rig.thigh[i]];
        const float free = swung();
        if (leg.swinging && (free > 0.0f || leg.ran > 0.0f)) {
            const float t = leg.swingT, remain = leg.left;
            // What a walker's leg does, and what a runner's; between the two, both.
            const float ran = free > 0.0f ? m_run / free : 1.0f;
            const float strike = lerpf(strikePitch(), m_runStrike, ran);
            const float kneeEnd = lerpf(7.0f * DEG2RAD, m_runKneeIn, ran);
            const float thighTop = lerpf(27.0f * DEG2RAD, m_runThigh, ran), thighAt = lerpf(0.74f, 0.68f, ran);
            const float kneeTop = lerpf(62.0f * DEG2RAD, m_runKnee, ran), kneeAt = lerpf(0.37f, 0.46f, ran);

            // The hip as the foot will find it, and the ankle there.
            Vec3 way; Vec3 v = cs.velocity; float yaw = cs.yaw;
            for (int k = 0; k < 4; ++k) {
                const float turn = cs.angVel * remain * 0.25f;
                yaw += turn;
                v = rotate(Quat::rotY(turn), v);
                way += v * (remain * 0.25f);
            }
            Vec3 land = hip + way;
            // How far the hips will have fallen by then. In step with the clock that is
            // all of the bounce; a foot that comes a little early or late meets them
            // on their way.
            const float beat = 2.0f * (m_hop + remain * m_cadence), off = beat - std::floor(beat + 0.5f);
            const float meets = runBounce(wrap01(off)) * (1.0f - smoothstep01(std::fabs(off) / 0.25f));
            land.y = hip.y - m_bounce + meets * m_run * (1.0f - 0.6f * turnSharpness(cs))
                   + walkRise(wrap01(off)) * m_walk;
            const Vec3 on = yawFwd(yaw);
            const float heel = -0.055f * m_b.foot;
            const Vec3 ankle = leg.swingTo + on * heel
                + rotate(Quat::rotY(yaw) * Quat::rotX(strike), Vec3(0.0f, rig.ankleHeight, -heel));
            float f1 = dot(ankle - land, on);
            // The leg swings in a plane of its own, tipped to where the foot stands
            // beside the hip: "down" is measured along that.
            const float up1 = -std::sqrt(sq(ankle.y - land.y) + sq(dot(ankle - land, yawRight(yaw))));
            // Hips that come in higher than planned would land on a stiff leg. The
            // foot goes down a little nearer instead.
            const float most = std::sqrt(L1 * L1 + L2 * L2 + 2.0f * L1 * L2 * std::cos(0.85f * kneeEnd));
            if (f1 > 0.0f && f1 * f1 + up1 * up1 > most * most) {
                const float near1 = std::sqrt(std::max(most * most - up1 * up1, 0.0f));
                leg.swingTo += on * ((near1 - f1) * free);
                f1 = near1;
            }
            float thigh1, knee1, thigh2, knee2;
            legAngles(L1, L2, f1, up1, thigh1, knee1);
            const float fall = 0.5f * 9.81f * std::max(0.0f, 0.5f / std::max(m_cadence, 0.3f) - m_duty / std::max(m_cadence, 0.3f));
            const float h = 0.004f;
            legAngles(L1, L2, f1 - cs.speed * h, up1 + fall * h, thigh2, knee2);

            const float T = leg.swingDur;
            const float thighIn = clampf((thigh2 - thigh1) / h * T, -3.2f, 0.0f);
            const float kneeIn  = clampf((knee2 - knee1) / h * T, 0.0f, lerpf(0.5f, 2.4f, ran));
            const float thigh = overPeak(leg.thigh0, clampf(leg.thighVel0 * T, lerpf(-0.2f, -1.6f, ran), 1.6f),
                                         std::max(thighTop, thigh1 + 0.04f), thighAt, thigh1, thighIn, t);
            const float knee  = overPeak(leg.knee0, clampf(leg.kneeVel0 * T, -0.6f, 3.0f),
                                         std::max(kneeTop, knee1 + 0.10f), kneeAt, knee1, kneeIn, t);
            const float point = overPeak(leg.point0, clampf(leg.pointVel0 * T, -2.0f, 2.0f),
                                         -0.08f, 0.45f, strike + thigh1 - knee1, 0.0f, t);
            const float shank = thigh - knee;

            const float down = L1 * std::cos(thigh) + L2 * std::cos(shank);
            // Out to the side it goes from where it was under the hip to where it will
            // be, in the body's own frame: the turn of the body is no part of that way.
            const float inner = std::max(rig.hipHalfWidth - minHalfStance(), 0.0f);
            const float beside1 = leg.sideSign * std::max(dot(ankle - land, yawRight(yaw)) * leg.sideSign, -inner);
            float beside = hermite(leg.beside0, clampf(leg.besideVel0 * T, -0.3f, 0.3f) * m_k, beside1, 0.0f, lerpf(t, t * t, 0.6f));
            const Leg& other = m_legs[1 - i];
            {
                // ... and past the standing leg, not through it.
                const Vec3 foot = other.ankle - hip, top = pose.worldPos[rig.thigh[1 - i]] - hip;
                const float reach = L1 * std::sin(thigh) + L2 * std::sin(shank);
                const float up = saturate((-down - foot.y) / std::max(top.y - foot.y, 0.1f));
                const Vec3 there = lerp(foot, top, up);
                const float near1 = 1.0f - smoothstep01((std::fabs(reach - dot(there, fwd)) / m_k - 0.14f) / 0.22f);
                const float least = dot(there, right) * leg.sideSign + cfg.legClear * m_b.foot;
                beside += leg.sideSign * other.stanceW * near1 * smoothstep01(t / 0.25f) * std::max(0.0f, least - beside * leg.sideSign);
            }
            Vec3 at = hip + fwd * (L1 * std::sin(thigh) + L2 * std::sin(shank)) + right * beside
                    - Vec3(0.0f, std::sqrt(std::max(down * down - beside * beside, 0.04f * down * down)), 0.0f);
            const float pitch = point - shank;

            leg.ankle = lerp(leg.ankle, at, free);
            leg.pitch = lerpf(leg.pitch, pitch, free);

            // Neither the heel nor the toes go through the floor on the way.
            const float sp = std::sin(leg.pitch), cp = std::cos(leg.pitch), a = rig.ankleHeight;
            const float heelLow = -a * cp + 0.06f * m_b.foot * sp;
            const float toeLow  = -(a - rig.plan.ballY) * cp - rig.plan.ballZ * sp - rig.plan.ballY
                                - 0.07f * m_b.foot * std::sin(clampf(leg.pitch - runToeFlex(leg), 0.0f, 1.5f));
            const float floor = plantYAt(leg.ankle), low = leg.ankle.y + std::min(heelLow, toeLow) - floor;
            // A foot that set off in a run is still pointed down when the run is over.
            leg.ran = std::max(leg.ran, free);
            const float clear = lerpf(0.018f, 0.030f, ran) * m_k * std::sin(PI * t) * free;
            if (low < clear) leg.ankle.y += (clear - low) * smoothstep01(leg.ran / 0.25f);
            m_dbg[i].ankleTarget = leg.ankle;
            // Who steps over somebody asks where the sole is, not where a walk had it.
            const Vec3 under = leg.ankle + fwd * (-a * sp);
            m_dbg[i].contact = lerp(leg.contact, Vec3(under.x, leg.ankle.y + std::min(heelLow, toeLow), under.z), leg.ran);
        }

        // Remember the angles whoever made them, for the next lift-off.
        const Vec3 rel = leg.ankle - hip;
        float thigh, knee;
        legAngles(L1, L2, dot(rel, fwd), -std::sqrt(sq(rel.y) + sq(dot(rel, right))), thigh, knee);
        const float point = leg.pitch + thigh - knee;
        const float inv = 1.0f / dt, beside = dot(rel, right);
        leg.besideVel = (beside - leg.beside) * inv;
        leg.beside = beside;
        leg.thighVel = (thigh - leg.thigh) * inv;
        leg.kneeVel  = (knee - leg.knee) * inv;
        leg.pointVel = (point - leg.point) * inv;
        leg.thigh = thigh; leg.knee = knee; leg.point = point;
    }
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
        float d = clampf(length(toT), 0.12f * m_b.len, maxReach);
        if (leg.swinging) {
            // Into the last of its reach a leg goes slower and slower, or the knee
            // snaps straight between two frames.
            const float easy = 0.94f * (L1 + L2), room = 0.057f * (L1 + L2), far = length(toT);
            const float soft = far > easy ? easy + room * (1.0f - std::exp(-(far - easy) / room)) : d;
            d = lerpf(d, std::min(soft, maxReach), smoothstep01(leg.swingT / 0.15f)
                                                 * smoothstep01((1.0f - leg.swingT) / 0.35f) * (1.0f - swung()));
        }
        Vec3 u = normalizeSafe(toT, Vec3(0, -1, 0));

        // Knee pole: a blend of the body's facing and the foot's, always
        // splayed onto this leg's own side so a yawed plant cannot fold
        // the knee across the midline.
        Vec3 footFwd = yawFwd(leg.contactYaw);
        Vec3 footRight = yawRight(leg.contactYaw);
        Vec3 poleFwd = normalizeSafe(fwd + footFwd, fwd);
        float splay = lerpf(0.30f, 0.10f, swung()) + 0.10f * turnSharpness(cs);
        Vec3 pole = poleFwd + (footRight * 0.55f + right * 0.45f) * (leg.sideSign * splay)
                    + Vec3(0.0f, 0.12f, 0.0f);
        if (leg.swinging) pole += poleFwd * 0.35f + footRight * (leg.sideSign * 0.14f * (1.0f - swung()));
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
        const float flat = leg.swinging ? 1.0f - smoothstep01(leg.swingT / 0.35f) : 1.0f;
        toeFlex = lerpf(toeFlex, std::max(0.0f, leg.pitch), flat);
        // The sole of a running leg goes past the vertical; the toes do not.
        if (leg.swinging && swung() > 0.0f)
            toeFlex = lerpf(toeFlex, runToeFlex(leg), swung());
        pose.localRot[rig.toe[i]] = Quat::rotX(-toeFlex);

        m_dbg[i].knee = knee;
    }
}

// ---------------------------------------------------------------------------
//  The forearm goes round the hip and the thigh instead of through them. The
//  legs are where they will be drawn by now, so the shoulder can be opened by
//  exactly what is missing; it closes again slowly, or a hand would twitch at
//  every knee that passes.
// ---------------------------------------------------------------------------
static float insideCapsule(const Vec3& p, const Vec3& a, const Vec3& b, float r) {
    const Vec3 ab = b - a;
    const float t = saturate(dot(p - a, ab) / std::max(dot(ab, ab), 1.0e-6f));
    return r - length(p - (a + ab * t));
}

void Locomotion::keepArmsClear(const CharacterState& cs, float dt, Pose& pose) {
    const HumanRig& rig = *m_rig;
    const BodyPlan& plan = rig.plan;
    const Vec3 thighFlesh = plan.at(BodyZone::Thigh), hipFlesh = plan.at(BodyZone::Pelvis);
    const float thighR = 0.106f * std::max(thighFlesh.x, thighFlesh.z);
    const float hipR = 0.120f * hipFlesh.z, hipHalf = std::max(0.205f * hipFlesh.x - hipR, 0.0f);
    const float cuff = 0.056f * plan.at(BodyZone::Forearm).x, palm = 0.034f * plan.at(BodyZone::Hand).x;

    const Quat pelvis = pose.worldRot[rig.pelvis];
    const Vec3 mid = (pose.worldPos[rig.thigh[0]] + pose.worldPos[rig.thigh[1]]) * 0.5f;
    const Vec3 side = rotate(pelvis, Vec3(hipHalf, 0, 0));
    const Vec3 forward = rotate(pose.worldRot[rig.chest], Vec3(0, 0, 1));

    // On his heels a man meets his own knee at every step: he keeps the arm out
    // for the next one instead of flapping.
    const float high = std::max(cs.crouch, m_runBody);      // how high the knees come
    const float back = lerpf(5.0f, 0.8f, std::max(cs.crouch, 0.6f * m_runBody)) / m_b.vel;

    // A knee on its way up is under the hand two frames after it was nowhere near.
    // The arm sees it coming: it makes room for where the knee is about to be.
    const Quat chest = pose.worldRot[rig.chest];
    const float ahead = m_wristSeen ? 0.10f * high * m_b.vel / dt : 0.0f;
    Vec3 kneeAhead[2];
    for (int s = 0; s < 2; ++s) {
        const Vec3 knee = rotate(conjugate(chest), pose.worldPos[rig.calf[s]] - pose.worldPos[rig.chest]);
        // Up and forward, that is. What the turn of the body does to it is no kick.
        Vec3 way = (knee - m_kneeWas[s]) * ahead;
        way.x = 0.0f;
        kneeAhead[s] = pose.worldPos[rig.calf[s]] + rotate(chest, clampLength(way, 0.22f * m_k));
        m_kneeWas[s] = knee;
    }

    bool moved = false;
    for (int i = 0; i < 2; ++i) {
        const Vec3 shoulder = pose.worldPos[rig.upperarm[i]];
        const Vec3 wrist = pose.worldPos[rig.hand[i]] - shoulder;
        const Vec3 elbow = pose.worldPos[rig.lowerarm[i]] - shoulder;
        // plan.hand goes to the finger tips; the middle of the palm goes by the drawn hand.
        const Quat hand = pose.worldRot[rig.hand[i]];
        const Vec3 knuckle = wrist + rotate(hand, Vec3(0, -0.077f * rig.handScale, 0));
        // A knee that comes up under the arm finds the fingers first.
        const Vec3 tips = wrist + rotate(hand, Vec3(0, -lerpf(0.077f, 0.150f, high) * rig.handScale, 0));
        const Vec3 at[5] = { lerp(elbow, wrist, 0.35f), lerp(elbow, wrist, 0.70f), wrist, knuckle, tips };
        const float r[5] = { cuff, cuff, lerpf(palm, cuff, 0.7f), palm, lerpf(palm, 0.7f * palm, high) };

        const float out = m_legs[i].sideSign;
        float need = 0.0f;
        for (int it = 0; it < 6; ++it) {
            const Quat q = Quat::axisAngle(forward, out * need);
            float worst = 0.0f;
            for (int k = 0; k < 5; ++k) {
                const Vec3 p = shoulder + rotate(q, at[k]);
                float in = insideCapsule(p, mid - side, mid + side, hipR + r[k]);
                for (int s = 0; s < 2; ++s) {
                    in = std::max(in, insideCapsule(p, pose.worldPos[rig.thigh[s]], pose.worldPos[rig.calf[s]], thighR + r[k]));
                    if (ahead > 0.0f)
                        in = std::max(in, insideCapsule(p, pose.worldPos[rig.thigh[s]], kneeAhead[s], thighR + r[k]));
                }
                worst = std::max(worst, in / std::max(length(at[k]), 0.05f));
            }
            if (worst <= 0.004f) break;
            need = std::min(need + worst * 1.15f, 0.70f);
        }
        // The arm gives way at the pace of an arm. Opened in one frame, a sharp
        // turn threw the hand out at 7 m/s. What the swing does not use of that
        // pace is there to get out of the way with: all of it when a man sits
        // down on his heels with his arms hanging, little in the middle of a cut.
        const Vec3 fromChest = pose.worldPos[rig.hand[i]] - pose.worldPos[rig.chest];
        const float busy = m_wristSeen ? length(fromChest - m_wristWas[i]) / dt : 0.0f;
        m_wristWas[i] = fromChest;
        const float pace = std::max(3.4f * m_b.vel - busy, 0.6f * m_b.vel) / std::max(length(wrist), 0.05f);
        m_armOut[i] = need > m_armOut[i] ? std::min(need, m_armOut[i] + pace * dt)
                                         : damp(m_armOut[i], need, back, dt);
        const float open = m_armOut[i] * (1.0f - m_aimWeight);
        if (open < 1.0e-4f) continue;
        // The same turn, said in the clavicle's own frame.
        const Quat clav = pose.worldRot[rig.clav[i]];
        pose.localRot[rig.upperarm[i]] = conjugate(clav) * Quat::axisAngle(forward, out * open)
                                       * clav * pose.localRot[rig.upperarm[i]];
        moved = true;
    }
    m_wristSeen = true;
    if (moved) pose.computeWorld(rig.skel);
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
    Vec3 lowGrip = pose.worldPos[rig.hand[1]] + rotate(chestRot, Vec3(0.0f, 0.0f, 0.10f * m_b.len));
    Vec3 highGrip = chestPos + chestRight * (0.115f * m_b.aimSide)
                  + chestUp * (-0.045f * m_b.aimUp) + aim * (0.20f * m_b.aimOut);

    m_gripPos = lerp(lowGrip, highGrip, m_aimWeight);
    m_gripRot = slerp(pose.worldRot[rig.hand[1]], aimRot, m_aimWeight);

    if (m_aimWeight < 0.004f) return;

    float w = m_aimWeight;
    float upperLen = sk.boneLength(rig.lowerarm[0]);
    float foreLen  = sk.boneLength(rig.hand[0]);

    // Right hand on the grip, left hand forward on the hand guard.
    Vec3 targetR = m_gripPos;
    Vec3 targetL = m_gripPos + aim * (0.28f * m_b.len) - wRight * (0.045f * m_b.len)
                 - wUp * (0.035f * m_b.len);

    // Roll the shoulders before solving. Moving the clavicles afterwards
    // displaces both wrists from their targets, especially during a turn.
    for (int i = 0; i < 2; ++i) {
        Quat clavAim = Quat::rotY(-m_legs[i].sideSign * 0.10f) * qPitchFwd(0.08f);
        pose.localRot[rig.clav[i]] = slerp(pose.localRot[rig.clav[i]], clavAim, w);
    }
    pose.computeWorld(sk);

    // Arms too short for both places draw the weapon in, rather than leave the
    // left hand hanging in the air behind it.
    {
        const float reach = 0.965f * (upperLen + foreLen);
        Vec3 in;
        for (int it = 0; it < 8; ++it) {
            const Vec3 dl = targetL + in - pose.worldPos[rig.upperarm[0]];
            const Vec3 dr = targetR + in - pose.worldPos[rig.upperarm[1]];
            const float ol = length(dl) - reach, orr = length(dr) - reach;
            if (ol <= 0.0f && orr <= 0.0f) break;
            if (ol > 0.0f)  in = in - normalizeSafe(dl, aim) * ol;
            if (orr > 0.0f) in = in - normalizeSafe(dr, aim) * orr;
        }
        in = in * w;
        targetL = targetL + in; targetR = targetR + in; m_gripPos = m_gripPos + in;
    }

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

    }

    pose.computeWorld(sk);
    m_gripRot = slerp(pose.worldRot[rig.hand[1]], aimRot, m_aimWeight);
}

// ---------------------------------------------------------------------------
void Locomotion::pushFootstep(int side, const Vec3& pos, const CharacterState& cs) {
    if (m_stepN >= 2) return;
    Footstep& s = m_steps[m_stepN++];
    s.side = side;
    s.pos = pos;
    s.surface = m_feel.surface;
    s.strength = saturate(0.35f + 0.65f * cs.speedNorm);
    s.loudness = m_feel.loudness * s.strength * lerpf(1.f,.44f,cs.crouch);
}

bool Locomotion::consumeFootstep(Footstep& out) {
    if (m_stepN <= 0) return false;
    out = m_steps[--m_stepN];
    return true;
}

void Locomotion::considerSnag(Leg& leg, const CharacterState& cs) {
    if (leg.snagged) return;
    if (cs.speed < cfg.snagSpeed * m_b.vel) return;

    const float y0 = leg.swingFrom.y;
    const float y1 = plantYAt(leg.swingTo);
    const float rise = y1 - y0;
    if (rise < cfg.snagRise * m_b.len) return;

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
    if (m_seen != m_rig->version) readBody();
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    m_time += dt;

    updateGaitTiming(cs, dt);
    updateLegs(cs, dt);
    m_bounce = m_run > 0.0f ? runBounce(wrap01(2.0f * m_hop)) * m_run * (1.0f - 0.6f * turnSharpness(cs)) : 0.0f;
    if (m_walk > 0.0f) m_bounce += walkRise(wrap01(2.0f * m_hop)) * m_walk;
    buildUpperBody(cs, dt, pose);
    swingRunningLegs(cs, dt, pose);
    solveLegIK(cs, pose);
    pose.computeWorld(m_rig->skel);
    keepArmsClear(cs, dt, pose);
    applyAimLayer(cs, pose);
}

} // namespace pm
