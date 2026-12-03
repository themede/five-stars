#include "Seated.h"
#include "../vehicle/Locators.h"
#include <cmath>

namespace pm {

// Same solve as the one in Locomotion: law of cosines plus a pole vector to
// pick which way the joint bends. Kept local rather than shared because the two
// modules disagree about everything else, and one shared IK is not worth a
// header dependency between them.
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

Cockpit cockpitFor(float cgHeight, float groundClearance, float bodyWidth,
                   bool driverOnLeft) {
    // Same cabin points the vehicle locators publish as seat_driver /
    // steering_wheel / pedal_*. A seated pose and a name lookup cannot drift.
    const VehicleCabinLocal loc = vehicleCabinLocal(cgHeight, groundClearance,
                                                    bodyWidth, driverOnLeft);
    Cockpit c;
    c.hip = loc.hip;
    c.wheelHub = loc.wheelHub;
    c.wheelRot = loc.wheelRot;
    c.wheelRadius = loc.wheelRadius;
    c.pedal[0] = loc.pedalBrake;
    c.pedal[1] = loc.pedalGas;
    return c;
}

void SeatedPose::init(HumanRig* rig) {
    m_rig = rig;
    reset();
}

void SeatedPose::reset() {
    m_sway.reset(Vec3());
    m_headYaw.reset(0.0f);
    m_breathe = 0.0f;
}

Vec3 SeatedPose::gripPoint(const SeatRig& s, bool leftHand) const {
    // Angle around the rim, zero at the top, and the hands are at roughly ten
    // to two. The steering angle is added here and subtracted in the mesh
    // transform, so hands and rim turn together by construction.
    //
    // Only up to a point: past about 60 degrees a real driver slides a hand or
    // re-grips rather than following the rim all the way round, and an arm that
    // follows it anyway simply cannot reach - the IK then quietly stops on the
    // shoulder's limit and the hand floats off the wheel. Clamping here is that
    // slide, and it keeps the hands on the rim at full lock.
    const float a = (leftHand ? 0.62f : -0.62f) + clampf(s.steerAngle, -1.05f, 1.05f);
    const Vec3 up = rotate(s.wheelRot, Vec3(0, 1, 0));
    const Vec3 side = rotate(s.wheelRot, Vec3(1, 0, 0));
    return s.wheelHub + (up * std::cos(a) + side * std::sin(a)) * s.wheelRadius;
}

void SeatedPose::update(const SeatRig& s, float dt, Pose& pose) {
    if (!m_rig) return;
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);

    // The car's acceleration, seen from inside the car. Braking throws the
    // driver forward and a corner throws them sideways - same as the body
    // getting pushed around on foot, only here the push comes from the chassis.
    const Vec3 localAccel = rotate(conjugate(s.bodyRot), s.accel);
    m_sway.updateCritical(clampLength(localAccel * 0.014f, 0.16f), 1.9f, dt);
    const Vec3 sway = m_sway.value;
    m_breathe += dt;

    pose.resetToBind(sk);

    // ---- pelvis on the seat ------------------------------------------------
    // The root carries the whole body into the car's frame, so the driver rolls
    // with the body on a cambered corner without a line of code about roll.
    pose.localPos[rig.root] = s.hip;
    pose.localRot[rig.root] = s.bodyRot;
    pose.localPos[rig.pelvis] = Vec3(0, 0, 0);     // the bind offset is a
                                                   // STANDING hip, a metre up
    pose.localRot[rig.pelvis] = Quat::rotX(-0.24f) * Quat::rotZ(sway.x * 0.35f);

    // ---- spine -------------------------------------------------------------
    // Note the sign: the body is thrown the way the car is NOT accelerating.
    // Braking (a backwards acceleration) pitches the chest forward, which is
    // the whole reason for feeding real acceleration in rather than throttle.
    const float breath = std::sin(m_breathe * 1.7f) * 0.012f;
    pose.localRot[rig.spine1] = Quat::rotX(0.10f - sway.z * 0.5f) * Quat::rotZ(sway.x * 0.30f);
    pose.localRot[rig.spine2] = Quat::rotX(0.07f + breath) * Quat::rotZ(sway.x * 0.22f);
    // The chest works the wheel a little too, which is both how it is done and
    // what buys the arms the last few centimetres of reach at lock.
    pose.localRot[rig.chest] = Quat::rotX(0.05f) * Quat::rotZ(sway.x * 0.15f) *
                               Quat::rotY(-clampf(s.steerNorm, -1.0f, 1.0f) * 0.11f);
    pose.localRot[rig.neck]   = Quat::rotX(0.04f);

    // Eyes lead the car into the corner, the way they do on foot.
    m_headYaw.updateCritical(clampf(s.steerNorm, -1.0f, 1.0f) * 0.30f, 1.4f, dt);
    pose.localRot[rig.head] = Quat::rotY(m_headYaw.value) * Quat::rotX(0.03f - sway.z * 0.4f);

    // Shoulders roll forward to reach the wheel.
    pose.localRot[rig.clav[0]] = Quat::rotY(0.16f);
    pose.localRot[rig.clav[1]] = Quat::rotY(-0.16f);

    pose.computeWorld(sk);

    // ---- legs --------------------------------------------------------------
    // The knee is above the line from hip to pedal, which is the whole
    // difference between sitting in a car and lying in a bed.
    const Vec3 up = rotate(s.bodyRot, Vec3(0, 1, 0));
    const Vec3 fwd = rotate(s.bodyRot, Vec3(0, 0, 1));
    const Vec3 right = rotate(s.bodyRot, Vec3(1, 0, 0));

    for (int i = 0; i < 2; ++i) {
        // The right foot works the pedals, so it moves; the left just rests.
        Vec3 target = s.pedal[i];
        if (i == 1) target += fwd * (s.throttle * 0.035f + s.brake * 0.055f) -
                              up * (s.brake * 0.02f);
        const Vec3 pole = up * 1.0f + fwd * 0.55f + right * ((i == 0) ? -0.28f : 0.22f);
        twoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], target, pole,
                  rig.thighLen, rig.calfLen);

        // Foot flat on the floor, toes on the pedal.
        const Quat footWorld = s.bodyRot * Quat::rotX(0.55f);
        pose.localRot[rig.foot[i]] = conjugate(pose.worldRot[rig.calf[i]]) * footWorld;
    }

    // ---- arms --------------------------------------------------------------
    for (int i = 0; i < 2; ++i) {
        const Vec3 grip = gripPoint(s, i == 0);
        // Elbows hang down and out, never up: that single choice is the
        // difference between a driver and a marionette.
        const Vec3 pole = up * -1.0f + right * ((i == 0) ? -0.75f : 0.75f) - fwd * 0.35f;
        const float L1 = sk.boneLength(rig.lowerarm[i]);
        const float L2 = sk.boneLength(rig.hand[i]);
        twoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], grip, pole, L1, L2);

        // The hand wraps the rim: the bone points along the rim's tangent.
        const Vec3 radial = normalizeSafe(grip - s.wheelHub, up);
        const Vec3 axis = rotate(s.wheelRot, Vec3(0, 0, 1));
        const Vec3 tangent = normalizeSafe(cross(axis, radial), fwd);
        const Quat handWorld = boneLook(tangent * ((i == 0) ? 1.0f : -1.0f), axis);
        pose.localRot[rig.hand[i]] = conjugate(pose.worldRot[rig.lowerarm[i]]) * handWorld;
    }

    pose.computeWorld(sk);
}

} // namespace pm
