#include "Seated.h"
#include "Locomotion.h"
#include "../vehicle/Locators.h"
#include <cmath>

namespace pm {

// Same solve as the one in Locomotion: law of cosines plus a pole vector to
// pick which way the joint bends. Kept local rather than shared because the two
// modules disagree about everything else, and one shared IK is not worth a
// header dependency between them.
static void twoBoneIK(Pose& pose, const Skeleton& sk, int boneA, int boneB,
                      const Vec3& target, const Vec3& poleHint, float L1, float L2,
                      float nearest = 0.06f, float farthest = 0.995f,
                      float face = 1.0f, const Vec3* palm = nullptr) {
    const Vec3 root = pose.worldPos[boneA];
    const Vec3 toT = target - root;
    const float d = clampf(length(toT), nearest, (L1 + L2) * farthest);
    const Vec3 u = normalizeSafe(toT, Vec3(0, -1, 0));

    Vec3 v = poleHint - u * dot(poleHint, u);
    v = normalizeSafe(v, normalizeSafe(Vec3(0, -1, 0) - u * dot(Vec3(0, -1, 0), u),
                                       Vec3(0, 0, 1)));

    const float cosA = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    const float sinA = std::sqrt(std::max(0.0f, 1.0f - cosA * cosA));
    const Vec3 mid = root + u * (L1 * cosA) + v * (L1 * sinA);
    const Vec3 end = root + u * d;

    // A knee points along the pole, the inside of an elbow away from it. The
    // body of build(height) has always had its elbows rolled like knees here;
    // it keeps them (`face` = 1), anybody else has them the right way (-1).
    const Vec3 upper = normalizeSafe(mid - root, Vec3(0, -1, 0)), fore = normalizeSafe(end - mid, Vec3(0, -1, 0));
    const Quat wa = boneLook(upper, v * face);
    Quat wb = boneLook(fore, v * face);
    if (face < 0.0f && palm) {
        // The two bones of a forearm share the turn of the wrist.
        const Vec3 a = rotate(wb, Vec3(0, 0, 1));
        Vec3 b = *palm - fore * dot(*palm, fore);
        b = normalizeSafe(b, a);
        wb = boneLook(fore, normalizeSafe(a * 0.55f + b * 0.45f, a));
    }

    const int pa = sk.bones[boneA].parent;
    const Quat parentA = (pa >= 0) ? pose.worldRot[pa] : Quat::identity();
    pose.localRot[boneA] = conjugate(parentA) * wa;
    pose.worldRot[boneA] = wa;
    pose.localRot[boneB] = conjugate(wa) * wb;
    pose.worldRot[boneB] = wb;
}

// Hip bone over the cushion and ahead of the backrest, for a grown body.
static const float kSitUnder = 0.050f + 0.085f;
static const float kSitBack  = 0.115f;
static float sitUnder(const HumanRig& r, float recline) {
    // Leaning back rolls the thick of the seat under the bone.
    return r.plan.pelvisY - r.plan.hipY + 0.085f * r.plan.at(BodyZone::Thigh).z
         + 0.10f * r.plan.at(BodyZone::Pelvis).z * std::sin(recline);
}
static float sitBack(const HumanRig& r) { return kSitBack * r.plan.at(BodyZone::Pelvis).z; }

// Does this leg have to hang? 0 = the foot rests where it is told to, 1 = it
// cannot: the place is out of reach, or in reach only with the knee pushed down
// through the front of the cushion.
static float cannotRest(const Vec3& hipJoint, const Vec3& target, const Vec3& pole, const Vec3& up,
                        float L1, float L2) {
    const Vec3 to = target - hipJoint;
    const float far = smoothstep01((length(to) / (L1 + L2) - 0.92f) / 0.07f);
    if (far >= 1.0f) return 1.0f;
    const Vec3 u = normalizeSafe(to, up * -1.0f);
    const float d = clampf(length(to), ikMinReach(L1, L2), (L1 + L2) * 0.99f);
    const float ca = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    const Vec3 thigh = u * ca + normalizeSafe(pole - u * dot(pole, u), up) * std::sqrt(1.0f - ca * ca);
    return std::max(far, smoothstep01((-dot(thigh, up) - 0.13f) / 0.12f));
}

SeatRig chairFor(const HumanRig& rig, const Vec3& at, const Quat& rot,
                 float seatHeight, float seatDepth) {
    // What update() will not take off by itself, a body of build(height) needs
    // here: the chair is the same chair for everybody.
    const float rest = 1.0f - bodyOwnShape(rig);
    SeatRig s;
    s.bodyRot = rot;
    s.wheel = false;
    s.recline = 0.10f;
    s.footPitch = 0.0f;
    s.edge = seatDepth - kSitBack;
    const Vec3 hip(0.0f, seatHeight + kSitUnder - rest * (kSitUnder - sitUnder(rig, s.recline)),
                   kSitBack - rest * (kSitBack - sitBack(rig)));
    s.hip = at + rotate(rot, hip);
    for (int i = 0; i < 2; ++i)
        s.pedal[i] = at + rotate(rot, Vec3((i == 0 ? -1.25f : 1.25f) * rig.hipHalfWidth, rig.ankleHeight,
                                           sitBack(rig) + rig.thighLen + 0.02f * rig.legScale));
    return s;
}

Cockpit cockpitFor(float cgHeight, float groundClearance, float bodyWidth,
                   bool driverOnLeft, float cabForward) {
    // Same cabin points the vehicle locators publish as seat_driver /
    // steering_wheel / pedal_*. A seated pose and a name lookup cannot drift.
    const VehicleCabinLocal loc = vehicleCabinLocal(cgHeight, groundClearance,
                                                    bodyWidth, driverOnLeft, cabForward);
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
    m_hang[0] = m_hang[1] = 0.0f;
    m_hands.reset();
}

Vec3 SeatedPose::gripPoint(const SeatRig& s, bool leftHand) const {
    // The wrists sit near nine and three. Each palm extends up the rim towards
    // ten and two. Which way round is WheelHands' business; the rim frame has +X
    // to the driver's left, so its angles run the other way.
    const int i = leftHand ? 0 : 1;
    const float a = -m_hands.angle(i), off = m_hands.off(i);
    const Vec3 radial = rotate(s.wheelRot, Vec3(std::sin(a), std::cos(a), 0));
    const Vec3 grip = s.wheelHub + radial * s.wheelRadius;
    if (off <= 0.0f) return grip;
    // Off the rim towards the driver and a little outside it: clear of the
    // spokes, of the thumb's side and of the stalks behind.
    return grip + rotate(s.wheelRot, Vec3(0, 0, 1)) * (0.062f * off) + radial * (0.018f * off);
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
    pose.localRot[rig.pelvis] = Quat::rotX(-s.recline) * Quat::rotZ(sway.x * 0.35f);

    // `hip` is where a grown pelvis is. A smaller one rests on the same cushion
    // and against the same backrest, so its bone is lower and further back.
    const float own = bodyOwnShape(rig);
    const float young = 1.0f - saturate((rig.plan.age - 12.0f) / 8.0f);
    float back = 0.0f, slouch = 0.0f;
    if (own > 0.0f) {
        const BodyPlan& bp = rig.plan;
        back = own * (kSitBack - sitBack(rig));
        // From four or five on a child whose knees stop short of the edge slides
        // forward until they bend over it, and leans back to make up for it. A
        // toddler just sits with the legs out.
        const Vec3 u = rotate(s.bodyRot, Vec3(0, 1, 0)), f = rotate(s.bodyRot, Vec3(0, 0, 1));
        const Vec3 joint = s.hip - u * (bp.pelvisY - bp.hipY + kSitUnder - sitUnder(rig, s.recline)) - f * back;
        const Vec3 rest = (s.pedal[0] + s.pedal[1]) * 0.5f;
        // A driver runs the whole seat forward instead, until the brake can be
        // pushed to the floor.
        // Long legs push it back, as much as the backrest gives.
        const float legs = rig.thighLen + rig.calfLen, brake = length(rest + f * 0.05f - joint);
        const float rail = s.wheel ? own * (clampf(brake - 0.90f * legs, 0.0f, 0.12f)
                                          - clampf(0.76f * legs - brake, 0.0f, 0.035f)) : 0.0f;
        const float slide = s.wheel ? 0.0f : own * saturate((bp.age - 3.0f) / 2.5f)
                          * cannotRest(joint, rest, u + f * 0.55f, u, rig.thighLen, rig.calfLen)
                          * clampf(s.edge + back + 0.03f - rig.thighLen, 0.0f, 0.10f);
        back -= slide + rail;
        slouch = std::atan(slide / std::max(bp.chestY - bp.pelvisY, 0.05f));
        pose.localPos[rig.pelvis] = Vec3(0.0f, -own * (kSitUnder - sitUnder(rig, s.recline)), -back);
        pose.localRot[rig.pelvis] = Quat::rotX(-s.recline - slouch) * Quat::rotZ(sway.x * 0.35f);
    }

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
    if (slouch > 0.0f) {
        pose.localRot[rig.spine2] = Quat::rotX(slouch * 0.45f) * pose.localRot[rig.spine2];
        pose.localRot[rig.chest]  = Quat::rotX(slouch * 0.35f) * pose.localRot[rig.chest];
        pose.localRot[rig.neck]   = Quat::rotX(slouch * 0.20f) * pose.localRot[rig.neck];
    }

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
        Vec3 pole = up * 1.0f + fwd * 0.55f + right * ((i == 0) ? -0.28f : 0.22f);
        const float out = (i == 0) ? -1.0f : 1.0f;
        const float L1 = rig.thighLen, L2 = rig.calfLen;
        const Vec3 hipJoint = pose.worldPos[rig.thigh[i]];
        float footPitch = s.footPitch;
        if (s.wheel && own > 0.0f) {
            // Heel on the floor, toes up on the pedal, and the pedal pushed by
            // the ankle. (The body of build(height) has its ankle on the pedal
            // and the shoe through the floor.)
            const float press = (i == 1) ? std::max(0.5f * s.throttle, s.brake) : 0.3f;
            const float tip = lerpf(-0.45f, -0.15f, press);
            const Vec3 heel = up * (rig.ankleHeight * std::cos(tip) - 0.06f * rig.footScale * std::sin(tip) - 0.02f);
            target = lerp(target, s.pedal[i] + heel, own);
            footPitch = lerpf(footPitch, tip, own);
            // Long legs in a small car go apart to let the hands pass, as far as
            // the door allows.
            const float folded = smoothstep01((0.92f - length(target - hipJoint) / (L1 + L2)) / 0.28f);
            pole = pole + right * (out * 0.63f * own * folded);
        }
        m_hang[i] = own > 0.0f ? own * cannotRest(hipJoint, target, pole, up, L1, L2) : 0.0f;
        const float hang = m_hang[i];
        const Vec3 floorAt = target;
        float upright = 0.0f;                 // the shin, for the foot below it
        if (hang > 0.0f) {
            // The floor is too far, so the leg does what the cushion lets it:
            // the thigh lies on it, and the shin hangs if the knee is over the
            // edge. A two year old's knee is not, and their legs stick out.
            const Vec3 thigh = normalize(fwd + up * (0.65f * s.recline - 0.06f) + right * (out * lerpf(0.10f, 0.20f, young)));
            const Vec3 knee = hipJoint + thigh * L1;
            const float past = dot(knee - hipJoint, fwd) - back - s.edge;
            float down = lerpf(0.16f, 1.36f, smoothstep01((past + 0.06f) / 0.09f));
            // Short legs that hang do not hang still.
            down += 0.07f * young * std::sin(m_breathe * 2.3f + 2.2f * (float)i);
            // Never through the floor.
            const float room = dot(knee - target, up);
            down = std::min(down, std::asin(clampf(room / L2, 0.02f, 1.0f)));
            upright = smoothstep01((down - 0.60f) / 0.50f);
            const Vec3 shin = normalize(fwd + right * (out * 0.08f)) * std::cos(down) - up * std::sin(down);
            target = lerp(target, knee + shin * L2, hang);
            pole = lerp(normalize(pole), normalizeSafe(knee - (hipJoint + knee + shin * L2) * 0.5f, up), hang);
        }
        twoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], target, pole, L1, L2, 0.06f,
                  lerpf(0.995f, 0.990f, own));

        // Foot flat on the floor, toes on the pedal; a hanging one goes limp.
        Quat footWorld = s.bodyRot * Quat::rotX(footPitch);
        if (hang > 0.0f)
        {
            // Short by less than a foot: the toes find the floor.
            const Vec3 ankle = pose.worldPos[rig.calf[i]] + rotate(pose.worldRot[rig.calf[i]], Vec3(0, -L2, 0));
            const float gap = std::max(0.0f, dot(ankle - floorAt, up)) / std::max(rig.plan.ballZ, 0.01f);
            const Quat tip = s.bodyRot * Quat::rotX(footPitch + std::asin(std::min(gap, 0.85f)));
            const Quat limp = pose.worldRot[rig.calf[i]] * Quat::rotX(0.38f);
            footWorld = slerp(footWorld, slerp(tip, limp, std::max(1.0f - upright, smoothstep01((gap - 0.70f) / 0.30f))), hang);
        }
        pose.localRot[rig.foot[i]] = conjugate(pose.worldRot[rig.calf[i]]) * footWorld;
    }

    // ---- arms --------------------------------------------------------------
    if (!s.wheel) {
        // On the thighs, palms down, the way hands lie when they have no work.
        for (int i = 0; i < 2; ++i) {
            const float out = (i == 0) ? -1.0f : 1.0f;
            const Vec3 a = pose.worldPos[rig.thigh[i]];
            const Quat tq = pose.worldRot[rig.thigh[i]];
            const Vec3 along = rotate(tq, Vec3(0, -1, 0));
            const Vec3 top = normalizeSafe(up - along * dot(up, along), up);
            const float L1 = rig.upperArmLen, L2 = rig.forearmLen;
            // As far along as the arm goes with an easy elbow, over the skin of
            // a thigh that is thinner towards the knee.
            const float thick = rig.plan.at(BodyZone::Thigh).z, far = 0.84f * (L1 + L2);
            const Vec3 sh = pose.worldPos[rig.upperarm[i]];
            const Vec3 line = a + right * (out * 0.012f * rig.hipScale) + top * (0.080f * thick + 0.046f * rig.handScale);
            const float dc = dot(line - sh, along);
            const float t = clampf((std::sqrt(std::max(0.0f, dc * dc - dot(line - sh, line - sh) + far * far)) - dc)
                                   / std::max(rig.thighLen, 0.01f), 0.30f, 0.88f);
            const Vec3 wrist = line + along * (t * rig.thighLen) + top * (lerpf(0.030f, -0.012f, t) * thick);
            const Vec3 pole = right * (out * 0.80f) - fwd * 0.75f - up * 0.25f;
            // Fingers along the thigh and a little inwards, following its slope.
            const Vec3 f = normalizeSafe(along - right * (out * 0.22f) - top * 0.10f, along);
            const Vec3 y = f * -1.0f;
            const Vec3 x = normalizeSafe(top - y * dot(top, y), top) * out;
            const Vec3 z = cross(x, y);
            twoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], wrist, pole, L1, L2,
                      ikMinReach(L1, L2), 0.97f, -1.0f, &z);
            pose.localRot[rig.hand[i]] = conjugate(pose.worldRot[rig.lowerarm[i]]) * quatFromBasis(x, y, z);
        }
        pose.computeWorld(sk);
        return;
    }
    // Below its low limit the rim is in the lap of a body with a shape of its own.
    WheelHands::Limits lim;
    lim.low = lerpf(0.80f, 0.45f, own);
    // Short arms let go before they are straight: the top of the rim is the far end of it.
    for (int i = 0; s.grip && i < 2; ++i) {
        const float reach = 0.975f * (sk.boneLength(rig.lowerarm[i]) + sk.boneLength(rig.hand[i]));
        const auto far = [&](float at) {
            const float a = i == 0 ? at : -at;
            const Vec3 p = s.wheelHub + rotate(s.wheelRot, Vec3(std::sin(a), std::cos(a), 0)) * s.wheelRadius;
            return length(p - pose.worldPos[rig.upperarm[i]]) - 0.055f * rig.handScale - reach;
        };
        float lo = lim.top, hi = 1.10f;
        if (far(lo) <= 0.0f) continue;
        for (int n = 0; n < 8; ++n) { const float mid = 0.5f * (lo + hi); (far(mid) > 0.0f ? lo : hi) = mid; }
        lim.top = hi;
    }
    m_hands.update(s.steerAngle, dt, lim);
    for (int i = 0; i < 2; ++i) {
        const Vec3 grip = gripPoint(s, i == 0);
        // Elbows hang down and out, never up: that single choice is the
        // difference between a driver and a marionette.
        const Vec3 pole = up * -1.0f + right * ((i == 0) ? -0.75f : 0.75f) - fwd * 0.35f;
        const float L1 = sk.boneLength(rig.lowerarm[i]);
        const float L2 = sk.boneLength(rig.hand[i]);
        // The hand wraps the rim: the bone points along the rim's tangent.
        const Vec3 axis = rotate(s.wheelRot, Vec3(0, 0, 1));
        const Vec3 spoke = grip - s.wheelHub;
        const Vec3 radial = normalizeSafe(spoke - axis * dot(spoke, axis), up);
        const Vec3 tangent = normalizeSafe(cross(axis, radial), fwd);
        if (s.grip) {
            // Up the rim lies the thumb, the palm on the outside of it and a little
            // on the driver's side, and the fingers close round the far side. How far
            // round the tube the palm sits, and how much across it, is what the
            // forearm asks for: near the top it comes from below, lower down from
            // behind. A first solve finds the elbow, the second one the hand.
            const float out = (i == 0) ? -1.0f : 1.0f, k = rig.handScale;
            const Vec3 along = tangent * -out;               // up, either hand
            const auto hold = [&](float tilt, float across, Quat& hand) {
                Vec3 z = along;
                const Vec3 x = (radial * std::cos(tilt) + axis * std::sin(tilt)) * out;
                Vec3 y = cross(z, x);
                const Vec3 y0 = y;
                y = y0 * std::cos(across) + z * std::sin(across);
                z = z * std::cos(across) - y0 * std::sin(across);
                hand = quatFromBasis(x, y, z);
                const Vec3 wrist = grip + x * (out * 0.036f * k) + y * (0.083f * k);
                twoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], wrist, pole, L1, L2,
                          ikMinReach(L1, L2), 0.99f, -1.0f, &z);
            };
            Quat hand;
            hold(0.60f, 0.0f, hand);
            const Vec3 elbow = pose.worldPos[rig.upperarm[i]] + rotate(pose.worldRot[rig.upperarm[i]], Vec3(0, -L1, 0));
            const Vec3 fore = normalizeSafe(elbow - grip, axis);
            const float tilt = clampf(std::atan2(-dot(fore, radial), dot(fore, axis)), 0.05f, 1.15f);
            hold(tilt, clampf(std::asin(clampf(dot(fore, along), -1.0f, 1.0f)), -0.42f, 0.42f), hand);
            pose.localRot[rig.hand[i]] = conjugate(pose.worldRot[rig.lowerarm[i]]) * hand;
            continue;
        }
        const Quat handWorld = boneLook(tangent * ((i == 0) ? 1.0f : -1.0f), axis);
        const Vec3 palm = rotate(handWorld, Vec3(0, 0, 1));
        twoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], grip, pole, L1, L2,
                  0.06f, lerpf(0.995f, 0.980f, own), own > 0.0f || s.elbows ? -1.0f : 1.0f, &palm);
        pose.localRot[rig.hand[i]] = conjugate(pose.worldRot[rig.lowerarm[i]]) * handWorld;
    }

    pose.computeWorld(sk);
}

} // namespace pm
