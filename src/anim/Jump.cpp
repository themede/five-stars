#include "Jump.h"
#include <cmath>

namespace pm {

static void twoBoneIK(Pose& pose, const Skeleton& sk, int boneA, int boneB,
                      const Vec3& target, const Vec3& poleHint, float L1, float L2) {
    const Vec3 root = pose.worldPos[boneA];
    const Vec3 toT = target - root;
    const float d = clampf(length(toT), 0.06f, (L1 + L2) * 0.995f);
    const Vec3 u = normalizeSafe(toT, Vec3(0, -1, 0));

    Vec3 v = poleHint - u * dot(poleHint, u);
    v = normalizeSafe(v, normalizeSafe(Vec3(0, -1, 0) - u * dot(Vec3(0, -1, 0), u),
                                       Vec3(0, 0, 1)));

    const float cosA = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    const float sinA = std::sqrt(std::max(0.0f, 1.0f - cosA * cosA));
    const Vec3 mid = root + u * (L1 * cosA) + v * (L1 * sinA);
    const Vec3 end = root + u * d;

    const Quat wa = boneLook(normalizeSafe(mid - root, Vec3(0, -1, 0)), v);
    const Quat wb = boneLook(normalizeSafe(end - mid, Vec3(0, -1, 0)), v);

    const int pa = sk.bones[boneA].parent;
    const Quat parentA = (pa >= 0) ? pose.worldRot[pa] : Quat::identity();
    pose.localRot[boneA] = conjugate(parentA) * wa;
    pose.worldRot[boneA] = wa;
    pose.localRot[boneB] = conjugate(wa) * wb;
    pose.worldRot[boneB] = wb;
}

void JumpPose::init(HumanRig* rig) {
    m_rig = rig;
    reset();
}

void JumpPose::reset() {
    m_tuck.reset(0.0f);
    m_lean.reset(0.0f);
    m_arms.reset(0.0f);
}

void JumpPose::update(const JumpState& hop, const CharacterState& cs, float dt, Pose& pose) {
    if (!m_rig) return;
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    // Going up the knees come in; coming down they reach for the ground they
    // are about to meet. A hop that has not left yet (the takeoff frame) is
    // still almost a stand, so the tuck has to start from zero.
    float tuckWant = 0.0f;
    if (hop.airborne) {
        const float up = saturate(hop.height / 0.42f);
        if (hop.vy >= 0.0f) tuckWant = 0.22f + 0.62f * up;
        else                tuckWant = 0.70f * saturate((hop.height - 0.08f) / 0.34f);
    }
    m_tuck.updateCritical(tuckWant, 7.5f, dt);
    const float tuck = saturate(m_tuck.value);

    const float leanWant = clampf(cs.accelFwd * 0.018f, -0.22f, 0.18f);
    m_lean.updateCritical(leanWant, 3.2f, dt);
    m_arms.updateCritical(0.35f + 0.45f * tuck, 5.0f, dt);

    pose.resetToBind(sk);

    const Quat yaw = Quat::rotY(cs.yaw);
    pose.localPos[rig.root] = cs.pos;
    pose.localRot[rig.root] = yaw;
    pose.localRot[rig.pelvis] = Quat::rotX(-0.10f * tuck + m_lean.value);
    pose.localRot[rig.spine1] = Quat::rotX(-0.08f * tuck + m_lean.value * 0.45f);
    pose.localRot[rig.spine2] = Quat::rotX(0.06f * tuck);
    pose.localRot[rig.chest]  = Quat::rotX(0.04f * tuck);
    pose.localRot[rig.neck]   = Quat::rotX(-m_lean.value * 0.35f);

    pose.computeWorld(sk);

    const Vec3 up  = rotate(yaw, Vec3(0, 1, 0));
    const Vec3 fwd = rotate(yaw, Vec3(0, 0, 1));
    const Vec3 right = rotate(yaw, Vec3(1, 0, 0));

    for (int i = 0; i < 2; ++i) {
        const float side = (i == 0) ? -1.0f : 1.0f;
        const float reach = rig.legReach * (1.0f - 0.52f * tuck);
        const Vec3 hip = pose.worldPos[rig.thigh[i]];
        const Vec3 target = hip
            + right * (side * rig.hipHalfWidth * 0.35f)
            - up * reach
            + fwd * (0.06f + 0.10f * tuck);
        const Vec3 pole = hip + fwd * 0.35f + right * (side * 0.22f);
        twoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], target, pole,
                  rig.thighLen, rig.calfLen);

        const Quat footWorld = yaw * Quat::rotX(0.35f * tuck);
        pose.localRot[rig.foot[i]] = conjugate(pose.worldRot[rig.calf[i]]) * footWorld;
    }

    const float armL1 = sk.boneLength(rig.lowerarm[0]);
    const float armL2 = sk.boneLength(rig.hand[0]);
    for (int i = 0; i < 2; ++i) {
        const float side = (i == 0) ? -1.0f : 1.0f;
        const Vec3 sh = pose.worldPos[rig.upperarm[i]];
        const float out = 0.22f + 0.28f * m_arms.value;
        const Vec3 target = sh
            + right * (side * out)
            - up * (0.28f - 0.10f * tuck)
            + fwd * (0.08f * tuck);
        const Vec3 pole = sh - up * 0.4f + right * (side * 0.55f) - fwd * 0.15f;
        twoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], target, pole,
                  armL1, armL2);
    }

    pose.computeWorld(sk);
}

} // namespace pm
