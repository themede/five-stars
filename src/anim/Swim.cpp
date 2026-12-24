#include "Swim.h"
#include "Locomotion.h"
#include <cmath>

namespace pm {

// Same solve as Locomotion and Seated use: law of cosines plus a pole vector to
// choose the bend plane. Kept local for the same reason they keep theirs - the
// three modules agree about nothing else.
static void twoBoneIK(Pose& pose, const Skeleton& sk, int boneA, int boneB,
                      const Vec3& target, const Vec3& poleHint, float L1, float L2,
                      float nearest, float farthest, float face, const Vec3* palm) {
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

// A bone that points down (-Y) in bind pose, swung towards +Z (the chest side,
// which is DOWN once the body is prone). Positive = a down beat.
static inline Quat qSwingFwd(float a) { return Quat::rotX(-a); }

void SwimPose::init(HumanRig* rig) {
    m_rig = rig;
    reset();
}

void SwimPose::reset() {
    m_headYaw.reset(0.0f);
    m_headPitch.reset(0.0f);
    m_time = 0.0f;
    m_hand[0] = m_hand[1] = Vec3();
}

// ---------------------------------------------------------------------------
//  The hand path of one arm, in the body's own frame.
//
//  Half the cycle is the PULL - the hand enters above the head, presses down
//  the centre line and finishes past the hip. The other half is the RECOVERY,
//  where the arm leaves the water (local -Z, the sky side) and swings wide and
//  forward to enter again. The two halves share their end points, which is what
//  makes the cycle continuous without a single blend weight.
// ---------------------------------------------------------------------------
//  Everything below is measured FROM THE SHOULDER and in units of arm length,
//  so the same path works whatever the rig's proportions are.
static Vec3 crawlHand(float p, float sx, const Vec3& shoulder, float arm) {
    // Entry: the hand goes in above the head, a little inside the shoulder line.
    const Vec3 catchP = shoulder + Vec3(sx * 0.18f * arm, 0.93f * arm, 0.10f * arm);
    // Exit: past the hip, the arm straight along the body.
    const Vec3 finish = shoulder + Vec3(sx * 0.42f * arm, -0.88f * arm, 0.10f * arm);

    if (p < 0.5f) {
        const float u = p * 2.0f;
        Vec3 h = lerp(catchP, finish, smootherstep01(u));
        // Deepest in mid pull: this bow under the body IS the propulsion.
        h.z += 0.45f * arm * std::sin(PI * u);
        // and it sweeps in towards the centre line and back out - the S pull.
        h.x -= sx * 0.22f * arm * std::sin(PI * u);
        return h;
    }
    const float u = (p - 0.5f) * 2.0f;
    Vec3 h = lerp(finish, catchP, smootherstep01(u));
    h.z -= 0.52f * arm * std::sin(PI * u);      // clear of the water
    h.x += sx * 0.55f * arm * std::sin(PI * u); // and swung wide
    return h;
}

// Treading water: the hands scull flat in front of the chest, out and in, which
// is the one thing that keeps a vertical body's head above the surface.
static Vec3 scullHand(float p, float sx, const Vec3& shoulder, float arm, float t) {
    const float a = (p + 0.25f * sx) * TWO_PI + t * 0.6f;
    return shoulder + Vec3(sx * arm * (0.55f + 0.22f * std::cos(a)),
                           arm * (-0.45f + 0.10f * std::sin(a * 2.0f)),
                           arm * (0.55f + 0.16f * std::sin(a)));
}

void SwimPose::update(const SwimState& s, float dt, Pose& pose) {
    if (!m_rig) return;
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    m_time += dt;

    pose.resetToBind(sk);

    // ---- the body's frame ---------------------------------------------------
    // Roll first (about the spine, which is +Y in bind), then lay the body down
    // by as much as it is prone, then aim it. A dive is simply more than ninety
    // degrees of that tilt.
    const float tilt = HALF_PI * s.prone - s.pitch;
    const Quat R = Quat::rotY(s.yaw) * Quat::rotX(tilt) * Quat::rotY(s.roll);
    const Vec3 rootPos = s.centre - rotate(R, Vec3(0.0f, s.centreHeight, 0.0f));

    auto toWorld = [&](const Vec3& local) { return rootPos + rotate(R, local); };

    pose.localPos[rig.root] = rootPos;
    pose.localRot[rig.root] = R;

    // ---- spine --------------------------------------------------------------
    // A swimming body is not a plank: it arches slightly, and it snakes with the
    // stroke - the hips follow the shoulders half a beat later, which is where a
    // crawl gets its rhythm from.
    const float snake = std::sin(s.stroke * TWO_PI) * 0.06f * s.prone * s.effort;
    const float arch = lerpf(0.10f, -0.06f, s.prone);      // upright: curled; prone: arched
    pose.localRot[rig.pelvis] = Quat::rotX(arch * 0.5f) * Quat::rotY(-snake);
    pose.localRot[rig.spine1] = Quat::rotX(arch) * Quat::rotY(snake * 0.5f);
    pose.localRot[rig.spine2] = Quat::rotX(arch * 0.8f) * Quat::rotY(snake * 0.8f);
    pose.localRot[rig.chest]  = Quat::rotX(arch * 0.6f) * Quat::rotY(snake);

    // ---- head ---------------------------------------------------------------
    // Prone, the head is extended so the eyes look along the body rather than
    // at the bottom; at the surface it turns to breathe on one side, in time
    // with that arm's recovery. Under water there is nothing to turn for.
    const float look = lerpf(0.0f, 0.62f, s.prone) * (s.underwater ? 0.55f : 1.0f);
    const float breatheWindow = smoothstep01(1.0f - std::fabs(wrap01(s.stroke + 0.25f) - 0.5f) * 4.0f);
    const float breathe = (!s.underwater && s.prone > 0.35f)
                        ? breatheWindow * (0.55f + 0.45f * saturate(1.2f - s.breath)) * s.prone
                        : 0.0f;
    m_headYaw.updateCritical(breathe * 1.05f, 2.4f, dt);
    m_headPitch.updateCritical(-look, 2.6f, dt);
    pose.localRot[rig.neck] = Quat::rotX(m_headPitch.value * 0.35f);
    pose.localRot[rig.head] = Quat::rotY(m_headYaw.value) * Quat::rotX(m_headPitch.value * 0.75f);

    // Shoulders roll with the stroke: the recovering side lifts clear.
    const float shrug = std::sin(s.stroke * TWO_PI) * 0.22f * s.prone * s.effort;
    pose.localRot[rig.clav[0]] = Quat::rotZ(-shrug);
    pose.localRot[rig.clav[1]] = Quat::rotZ(-shrug);

    pose.computeWorld(sk);

    // ---- arms ---------------------------------------------------------------
    const float own = bodyOwnShape(rig);
    for (int i = 0; i < 2; ++i) {
        const float sx = (i == 0) ? -1.0f : 1.0f;
        const float p = wrap01(s.stroke + ((i == 0) ? 0.0f : 0.5f));

        // The shoulder in the body's own frame, and how far the arm reaches
        // from it: both straight out of the rig, so the stroke fits the body.
        const Vec3 shoulder = sk.bindWorldPos[rig.upperarm[i]];
        const float arm = (sk.boneLength(rig.lowerarm[i]) + sk.boneLength(rig.hand[i])) *
                          (0.94f + 0.06f * s.effort);

        Vec3 local = lerp(scullHand(p, sx, shoulder, arm, m_time),
                          crawlHand(p, sx, shoulder, arm), s.prone);

        // A glide has both arms locked out in front, hands together: the
        // streamline every dive and every push off the bottom starts from.
        const Vec3 glideHand = shoulder + Vec3(-sx * 0.02f * arm, 0.97f * arm, 0.02f * arm);
        local = lerp(local, glideHand, s.glide);

        const Vec3 target = toWorld(local);
        m_hand[i] = target;

        // The elbow stays HIGH - above the hand through the pull and above the
        // shoulder through the recovery. A dropped elbow is the single thing
        // that makes a swimming animation look like drowning.
        const Vec3 poleLocal(sx * 1.0f, 0.25f, lerpf(0.55f, -0.95f, s.prone));
        const Vec3 pole = rotate(R, poleLocal);

        const float L1 = sk.boneLength(rig.lowerarm[i]);
        const float L2 = sk.boneLength(rig.hand[i]);

        // The hand is a paddle: flat, square to the direction it is pressing.
        const Vec3 press = rotate(R, Vec3(0.0f, -1.0f, 0.35f));
        const float face = own > 0.0f ? -1.0f : 1.0f;
        const Quat handWorld = boneLook(normalizeSafe(press, Vec3(0, -1, 0)), pole * face);
        const Vec3 palm = rotate(handWorld, Vec3(0, 0, 1));
        twoBoneIK(pose, sk, rig.upperarm[i], rig.lowerarm[i], target, pole, L1, L2,
                  lerpf(0.06f, ikMinReach(L1, L2), own), lerpf(0.995f, 0.975f, own), face, &palm);
        pose.localRot[rig.hand[i]] = conjugate(pose.worldRot[rig.lowerarm[i]]) * handWorld;
    }

    // ---- legs ---------------------------------------------------------------
    // Three things share one solver:
    //   prone + moving  : a flutter kick, six beats to the arm cycle, and it is
    //                     a WHIP - the knee bends on the way up and snaps
    //                     straight on the way down, which is where the thrust is;
    //   prone + gliding : both legs together, a dolphin beat;
    //   upright         : the legs cycle wide and slow, treading water.
    const float kickAmp = lerpf(0.18f, 0.42f, s.effort) * s.prone;
    for (int i = 0; i < 2; ++i) {
        const float sx = (i == 0) ? -1.0f : 1.0f;
        const float beat = s.stroke * 3.0f + ((i == 0) ? 0.0f : 0.5f);
        const float flutter = std::sin(wrap01(beat) * TWO_PI);
        // Both legs on the same beat while streamlined.
        const float dolphin = std::sin(wrap01(s.stroke * 2.0f) * TWO_PI);
        const float swing = lerpf(flutter, dolphin, s.glide) * kickAmp;

        // The knee trails a quarter beat behind the hip: that lag IS the whip.
        const float knee = std::max(0.0f, -std::sin((wrap01(beat) - 0.22f) * TWO_PI)) *
                           kickAmp * 1.9f;

        // Treading water: knees out and a slow, wide cycle.
        const float tread = (1.0f - s.prone);
        const float treadPhase = wrap01(s.stroke + ((i == 0) ? 0.0f : 0.5f)) * TWO_PI;
        const float treadHip = std::sin(treadPhase) * 0.45f + 0.35f;
        const float treadKnee = 0.75f + 0.45f * std::cos(treadPhase);

        pose.localRot[rig.thigh[i]] =
            qSwingFwd(lerpf(swing, treadHip, tread)) * Quat::rotZ(sx * 0.10f * tread * 2.2f);
        pose.localRot[rig.calf[i]] = qSwingFwd(-lerpf(knee, treadKnee, tread));
        // Ankles are loose and pointed - a swimmer's feet never flex back.
        pose.localRot[rig.foot[i]] =
            Quat::rotX(lerpf(-0.55f - swing * 0.35f, -0.15f, tread));
    }

    pose.computeWorld(sk);
}

} // namespace pm
