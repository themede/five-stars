#include "Melee.h"
#include <cmath>

namespace pm {

static inline Vec3 yawFwd(float yaw)   { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
static inline Vec3 rightOf(const Vec3& fwd) { return Vec3(fwd.z, 0.0f, -fwd.x); }

// How much of the fist's travel is spent going out at full tilt. A punch is
// not a constant speed: it accelerates out of the guard, peaks just short of
// full extension and is already slowing when the elbow locks.
static inline float strikeEase(float u) { return smootherstep01(saturate(u)); }

void Melee::init(HumanRig* rig, uint32_t seed) {
    m_rig = rig;
    m_rng = seed ? seed : 1u;
    if (rig && rig->height > 0.5f) m_phys = makePhysique(rig->height, 0.0f);
    reset();
}

void Melee::setBody(const Physique& p) { m_phys = p; }

void Melee::reset() {
    for (int i = 0; i < 2; ++i) m_arm[i] = Arm();
    m_strike = Strike();
    m_cool = 0.0f;
    m_recoil = 0.0f;
    m_strain = 0.0f;
    m_chain = 0.0f;
    m_guardW = 0.0f;
    m_wantGuard = false;
    m_hipTwist.reset(0.0f);
    m_chestTwist.reset(0.0f);
    m_leanIn.reset(0.0f);
}

float Melee::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

float Melee::armMass(PunchKind k) const {
    const float share = (k == PunchKind::Jab)   ? cfg.massJab
                      : (k == PunchKind::Cross) ? cfg.massCross
                                                : cfg.massHook;
    return m_phys.mass * share;
}

bool Melee::striking() const {
    return m_arm[0].phase == ArmPhase::Strike || m_arm[1].phase == ArmPhase::Strike;
}

float Melee::windScale() const {
    // A body that has been hit, or has nothing left, is late leaving the
    // guard. A body that just landed one is already on the way.
    return (1.0f + 0.55f * m_strain + 0.40f * m_recoil) *
           (1.0f - cfg.chainWind * m_chain);
}

float Melee::speedScale() const {
    return 1.0f - 0.38f * m_strain - 0.22f * m_recoil;
}

bool Melee::punch(int hand, PunchKind kind) {
    hand = (hand != 0) ? 1 : 0;
    if (m_cool > 0.0f) return false;
    if (m_arm[hand].phase != ArmPhase::Idle) return false;
    if (striking()) return false;            // one fist out at a time
    if (m_recoil > 0.55f) return false;      // still wearing the last one

    Arm& a = m_arm[hand];
    a.kind = kind;
    a.phase = ArmPhase::Wind;
    a.t = 0.0f;
    a.spent = false;
    a.dur = (kind == PunchKind::Jab)   ? cfg.windJab
          : (kind == PunchKind::Cross) ? cfg.windCross
                                       : cfg.windHook;
    // Nobody throws the same punch twice. A tenth either way is the difference
    // between a fighter and a metronome.
    a.dur *= (0.85f + 0.30f * rnd01()) * windScale();
    m_lastHand = hand;
    m_cool = cfg.cooldown * (1.0f - 0.45f * m_chain);
    return true;
}

void Melee::consumeStrike() {
    if (m_strike.hand >= 0 && m_strike.hand < 2)
        m_arm[m_strike.hand].spent = true;
    m_strike.live = false;
    m_chain = saturate(m_chain + cfg.chainGain);
}

bool Melee::throwPunch(bool heavy) {
    const int hand = 1 - m_lastHand;
    // The power hand throws a straight one, the lead hand comes round the side:
    // a right cross and a left hook, which is what the stance makes easy.
    const PunchKind kind = !heavy ? PunchKind::Jab
                         : (hand == 1 ? PunchKind::Cross : PunchKind::Hook);
    return punch(hand, kind);
}

void Melee::reportContact() {
    for (int i = 0; i < 2; ++i) {
        Arm& a = m_arm[i];
        if (a.phase != ArmPhase::Strike) continue;
        // It stopped on something. No follow through into empty air.
        a.phase = ArmPhase::Recover;
        a.t = 0.0f;
        a.dur = (a.kind == PunchKind::Jab)   ? cfg.recoverJab
              : (a.kind == PunchKind::Cross) ? cfg.recoverCross
                                             : cfg.recoverHook;
    }
    m_strike.live = false;
}

// ---------------------------------------------------------------------------
//  Where the knuckles are for a given extension. Everything is measured from
//  the shoulder the gait actually produced, so a punch thrown mid-stride comes
//  out of the body that is taking that stride.
// ---------------------------------------------------------------------------
Vec3 Melee::fistTarget(const Arm& a, int hand, const CharacterState& cs,
                       const Pose& pose, float ext) const {
    const HumanRig& rig = *m_rig;
    const float k = m_phys.scale();
    const float side = (hand == 0) ? -1.0f : 1.0f;

    const Vec3 shoulder = pose.worldPos[rig.upperarm[hand]];
    const Vec3 fwd = yawFwd(cs.yaw);
    Vec3 aim = fwd;
    if (m_hasTarget)
        aim = normalizeSafe(m_target, fwd);
    // The hook still travels across the body in the horizontal plane: an
    // elevated hook that also climbs is a haymaker, not a hook.
    const Vec3 flat = normalizeSafe(Vec3(aim.x, 0.0f, aim.z), fwd);
    const Vec3 right = rightOf(flat);
    const Vec3 up(0.0f, 1.0f, 0.0f);

    const float L = m_phys.armLength();

    // Hands up by the chin, elbows in, forearms vertical. This is where a fist
    // lives when it is not going anywhere, and it is close in: a guard held out
    // at arm's length guards nothing.
    const Vec3 guard = shoulder + flat * (0.14f * k) + up * (0.17f * k)
                                - right * (side * 0.03f * k);

    Vec3 end;
    float bulge = 0.0f;
    if (a.kind == PunchKind::Hook) {
        // Round the side, elbow bent, and it arrives across the target rather
        // than into it - so it is shorter than a straight punch by the amount
        // the elbow never opens.
        const float elev = clampf(aim.y, -0.65f, 0.65f);
        end = shoulder + aim * (L * cfg.reachHook * 0.82f)
                       - right * (side * L * cfg.reachHook * 0.46f)
                       + up * (0.04f * k + elev * L * 0.28f);
        bulge = L * 0.24f;
    } else {
        const float r = (a.kind == PunchKind::Jab) ? cfg.reachJab : cfg.reachCross;
        // Elevation lives in `aim`. Camera pitch is often modest, so a little
        // extra lift/drop on top of the direction makes a look-up actually
        // land on the head and a look-down on the body instead of both
        // stopping at the same chest height the IK finds easiest.
        const float elev = clampf(aim.y, -0.65f, 0.65f);
        end = shoulder + aim * (L * r) + up * (0.02f * k + elev * L * 0.35f);
    }

    Vec3 p = lerp(guard, end, ext);
    if (bulge > 0.0f)
        p = p + right * (side * bulge * std::sin(PI * saturate(ext)));
    return p;
}

// ---------------------------------------------------------------------------
void Melee::update(float dt, const CharacterState& cs, Pose& pose) {
    if (!m_rig) return;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;

    m_cool = std::max(0.0f, m_cool - dt);
    m_recoil = damp(m_recoil, 0.0f, 6.0f, dt);
    m_guardW = damp(m_guardW, m_wantGuard ? 1.0f : 0.0f, 11.0f, dt);
    m_chain = damp(m_chain, 0.0f, cfg.chainDecay, dt);

    // Fist speed out of the same strength scaling everything else uses: the
    // work a shoulder can put into the arm goes with strength times the length
    // it acts over, and the arm it has to accelerate goes with body mass.
    const float vScale = std::sqrt(std::max(m_phys.strengthPerKg() * m_phys.scale(), 0.05f));
    const float travel = std::max(m_phys.armLength() * 0.70f, 0.20f);

    m_strike.live = false;

    float drive = 0.0f;       // -1..1, which way the torso is turning
    float armW[2] = { m_guardW, m_guardW };

    for (int i = 0; i < 2; ++i) {
        Arm& a = m_arm[i];
        a.prevExt = a.ext;

        const float kindSpeed = (a.kind == PunchKind::Jab)   ? 1.00f
                              : (a.kind == PunchKind::Cross) ? 0.86f
                                                             : 0.78f;
        const float peak = cfg.fistSpeed * vScale * kindSpeed * speedScale();
        const float strikeDur = clampf(travel / std::max(peak * 0.62f, 1.0f), 0.05f, 0.40f);

        switch (a.phase) {
        case ArmPhase::Wind:
            a.t += dt;
            // Chambering: the fist comes back off the guard to load the punch,
            // and a hook loads further than a jab because it has further to go.
            a.ext = -0.22f * ((a.kind == PunchKind::Jab) ? 0.5f : 1.0f) *
                    smoothstep01(saturate(a.t / std::max(a.dur, 0.01f)));
            armW[i] = 1.0f;
            if (a.t >= a.dur) {
                a.phase = ArmPhase::Strike;
                a.t = 0.0f;
                a.dur = strikeDur;
            }
            break;
        case ArmPhase::Strike: {
            a.t += dt;
            const float u = saturate(a.t / std::max(a.dur, 0.01f));
            const float r = (a.kind == PunchKind::Jab)   ? cfg.reachJab
                          : (a.kind == PunchKind::Cross) ? cfg.reachCross
                                                         : cfg.reachHook;
            a.ext = lerpf(-0.22f, r, strikeEase(u));
            armW[i] = 1.0f;
            if (a.t >= a.dur) {
                a.phase = ArmPhase::Recover;
                a.t = 0.0f;
                a.dur = (a.kind == PunchKind::Jab)   ? cfg.recoverJab
                      : (a.kind == PunchKind::Cross) ? cfg.recoverCross
                                                     : cfg.recoverHook;
                // A miss spends the pocket. A landed punch already called
                // consumeStrike and the chain is still warm.
                if (!a.spent) m_chain = 0.0f;
            }
            break;
        }
        case ArmPhase::Recover: {
            a.t += dt;
            const float u = saturate(a.t / std::max(a.dur, 0.01f));
            a.ext = lerpf(a.ext, 0.0f, 1.0f - std::exp(-9.0f * dt));
            armW[i] = lerpf(1.0f, m_guardW, smoothstep01(u));
            if (a.t >= a.dur) {
                a.phase = ArmPhase::Idle;
                a.ext = 0.0f;
                a.hadFist = false;
                a.spent = false;
            }
            break;
        }
        default:
            a.ext = 0.0f;
            break;
        }

        const float side = (i == 0) ? -1.0f : 1.0f;
        if (a.phase != ArmPhase::Idle) drive += side * saturate(a.ext + 0.22f);
    }

    // The torso turns into the punch and arrives a beat behind the fist: the
    // hips first, the chest after them. That lag is the kinetic chain, and it
    // is also why a punch thrown off balance has nothing behind it.
    m_hipTwist.updateCritical(-drive * 0.20f, 5.0f, dt);
    m_chestTwist.updateCritical(-drive * 0.34f, 3.6f, dt);
    m_leanIn.updateCritical(std::fabs(drive) * 0.10f - m_recoil * 0.22f, 4.0f, dt);

    const float torsoW = saturate(std::max(std::max(armW[0], armW[1]), std::fabs(drive)));
    if (torsoW > 0.002f) {
        // Above the pelvis only. The legs were already solved onto the ground
        // and the pelvis is what they hang from, so turning it here would drag
        // planted feet sideways.
        pose.localRot[rig.spine1] = pose.localRot[rig.spine1] *
            Quat::rotY(m_hipTwist.value * torsoW) * Quat::rotX(m_leanIn.value * 0.4f * torsoW);
        pose.localRot[rig.spine2] = pose.localRot[rig.spine2] *
            Quat::rotY(m_chestTwist.value * 0.45f * torsoW) * Quat::rotX(m_leanIn.value * 0.35f * torsoW);
        pose.localRot[rig.chest] = pose.localRot[rig.chest] *
            Quat::rotY(m_chestTwist.value * 0.55f * torsoW) * Quat::rotX(m_leanIn.value * 0.25f * torsoW);
        pose.computeWorld(sk);
    }

    const float upperLen = sk.boneLength(rig.lowerarm[0]);
    const float foreLen  = sk.boneLength(rig.hand[0]);
    const float fistLen  = sk.boneLength(rig.handEnd[0]);

    const Vec3 fwd = yawFwd(cs.yaw);
    Vec3 aim = fwd;
    if (m_hasTarget) aim = normalizeSafe(m_target, fwd);
    const Vec3 flat = normalizeSafe(Vec3(aim.x, 0.0f, aim.z), fwd);
    const Vec3 right = rightOf(flat);
    const Vec3 up(0.0f, 1.0f, 0.0f);

    for (int i = 0; i < 2; ++i) {
        Arm& a = m_arm[i];
        const float w = saturate(armW[i]);
        if (w < 0.004f) { a.hadFist = false; continue; }

        const float side = (i == 0) ? -1.0f : 1.0f;
        const Vec3 knuckles = fistTarget(a, i, cs, pose, a.ext);

        // The IK chain ends at the wrist; the fist is a hand's length beyond it.
        // Which way it lies changes over the punch: at the guard the forearm is
        // vertical and the fist sits above the wrist, and by full extension the
        // whole arm is one line from the shoulder to the knuckles.
        const Vec3 outward = normalizeSafe(knuckles - pose.worldPos[rig.upperarm[i]], aim);
        const float out = saturate(a.ext * 1.7f);
        const Vec3 fistAxis = normalizeSafe(lerp(up, outward, out), outward);
        const Vec3 wrist = knuckles - fistAxis * fistLen;

        // Elbows tucked in under the hands at the guard, down and out through a
        // straight punch, and out to the side through a hook - which is what
        // makes a hook read as a hook at all.
        const Vec3 poleGuard = up * (-1.0f) + right * (side * 0.10f) - aim * 0.15f;
        const Vec3 poleOut = (a.kind == PunchKind::Hook && a.phase != ArmPhase::Idle)
                           ? (right * (side * 0.95f) + up * 0.15f - aim * 0.10f)
                           : (right * (side * 0.45f) - up * 0.80f - aim * 0.20f);
        Vec3 pole = lerp(poleGuard, poleOut, out);

        solveTwoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], wrist, pole,
                       upperLen, foreLen, w);

        // The hand carries on along the punch rather than dangling.
        const Quat handWorld = boneLook(fistAxis, aim);
        const Quat handLocal = conjugate(pose.worldRot[rig.lowerarm[i]]) * handWorld;
        pose.localRot[rig.hand[i]] = slerp(pose.localRot[rig.hand[i]], handLocal, w);

        // The shoulder goes with the punch: that last few centimetres of reach
        // is the clavicle, not the arm.
        const float shove = saturate(a.ext) * (a.phase == ArmPhase::Idle ? 0.0f : 1.0f);
        const Quat clav = Quat::rotY(-side * (0.10f + 0.22f * shove)) *
                          Quat::rotX(-0.06f * shove);
        pose.localRot[rig.clav[i]] = slerp(pose.localRot[rig.clav[i]], clav, w);
    }

    pose.computeWorld(sk);

    // ---- what the fists are doing, in world -------------------------------
    for (int i = 0; i < 2; ++i) {
        Arm& a = m_arm[i];
        const Vec3 fist = pose.worldPos[rig.handEnd[i]];
        Vec3 vel;
        if (a.hadFist) vel = (fist - a.fist) * (1.0f / dt);
        a.fist = fist;
        a.hadFist = true;

        if (a.phase != ArmPhase::Strike || a.spent) continue;

        const float speed = length(vel);
        // Only a fist that is out and moving is a hit. Close to the chest it is
        // a shove at best, and on the way back it is nothing at all.
        // Asked this way round so that a fist which is not a number is no hit
        // either: every comparison with a NaN is false.
        if (!(a.ext >= 0.45f && speed >= 1.8f && speed < 1.0e3f)) continue;
        if (m_strike.live && speed <= m_strike.speed) continue;

        m_strike.live = true;
        m_strike.hand = i;
        m_strike.kind = a.kind;
        m_strike.pos = fist;
        m_strike.dir = normalizeSafe(vel, yawFwd(cs.yaw));
        m_strike.speed = speed;
        m_strike.height = fist.y;
        // Momentum the knuckles carry into whatever stops them. A body is not
        // a wall, so some of it bounces: that is the restitution.
        m_strike.impulse = armMass(a.kind) * speed * (1.0f + cfg.restitution);
    }
}

} // namespace pm
