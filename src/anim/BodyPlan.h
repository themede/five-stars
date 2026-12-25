// =============================================================================
//  BodyPlan.h - where the joints of one particular person are.
//
//  A child is not a small adult. At two the head is a fifth of the stature and
//  the hips sit well below the middle; at thirty the head is an eighth and the
//  hips are above it. One number (rig.scale) cannot say that, so a body is
//  described in two steps:
//
//      BodySpec   who it is: age, height, sex, build, and how this person
//                 departs from the typical one (long legs, wide shoulders);
//      BodyPlan   what that makes: every joint in metres in the bind pose,
//                 and how thick the flesh around each bone is.
//
//  HumanRig::build(const BodyPlan&) turns the plan into the same 26 deform
//  bones, sockets and locators as always. The body MESH stays authored around
//  the reference rig; a plan says how far each zone of it has to be stretched.
//
//  Who does what, and who owns which file: docs/skeleton/PLAN.md.
//  This header is shared by those sessions: fields may be ADDED (with a
//  default), never renamed, removed or given a new meaning.
//
//  Everything here except planFor() is inline and plain data ON PURPOSE: some
//  forty tests compile Skeleton.cpp without BodyPlan.cpp, so Skeleton.cpp and
//  Physique.cpp must never call anything that lives in BodyPlan.cpp.
//
//  Units: metres, years. Bind pose: Y up, faces +Z, arms hanging straight down,
//  left side at -X. All x values below are half widths (positive).
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

constexpr float kPlanRefHeight = 1.79f;   // == kRefHeight, checked in Skeleton.cpp
constexpr float kPlanMinAge = 2.0f, kPlanMaxAge = 90.0f;
constexpr float kPlanMinHeight = 0.78f, kPlanMaxHeight = 2.30f;

// ---------------------------------------------------------------------------
//  Who the person is.
// ---------------------------------------------------------------------------
struct BodySpec {
    float age    = 30.0f;     // years; decides the proportions
    float height = 0.0f;      // soles to crown; 0 = typical for this age and sex
    float female = 0.0f;      // 0 male .. 1 female, anything between is allowed
    float build  = 0.0f;      // -1 slight .. 0 average .. +1 heavy, as in Physique
    // How this person departs from what is typical for their age, sex and
    // height, in standard deviations. 0 = typical, sane range -2.5 .. 2.5.
    float legs = 0.0f, arms = 0.0f, shoulders = 0.0f, hips = 0.0f;
    float head = 0.0f, hands = 0.0f, feet = 0.0f;
    // Mass over height squared, for whoever already knows it: 10 .. 60, and then
    // `build` is not looked at. 0 = what the build makes of it.
    float bmi = 0.0f;
};

// ---------------------------------------------------------------------------
//  The parts of the body mesh that stretch as one. Left and right share.
// ---------------------------------------------------------------------------
enum class BodyZone : uint8_t {
    Pelvis, Belly, Waist, Chest, Neck, Head,
    Shoulder, UpperArm, Forearm, Hand,
    Thigh, Shin, Foot, Toe,
    Count
};
constexpr int kBodyZoneCount = (int)BodyZone::Count;

// The zone of a deform bone, by its (stable) index in HumanRig.
inline BodyZone zoneOfBone(int bone) {
    constexpr BodyZone kZone[26] = {
        BodyZone::Pelvis, BodyZone::Pelvis, BodyZone::Belly, BodyZone::Waist, BodyZone::Chest,
        BodyZone::Neck, BodyZone::Head, BodyZone::Head,
        BodyZone::Shoulder, BodyZone::UpperArm, BodyZone::Forearm, BodyZone::Hand, BodyZone::Hand,
        BodyZone::Shoulder, BodyZone::UpperArm, BodyZone::Forearm, BodyZone::Hand, BodyZone::Hand,
        BodyZone::Thigh, BodyZone::Shin, BodyZone::Foot, BodyZone::Toe,
        BodyZone::Thigh, BodyZone::Shin, BodyZone::Foot, BodyZone::Toe };
    return (bone >= 0 && bone < 26) ? kZone[bone] : BodyZone::Pelvis;
}

// ---------------------------------------------------------------------------
//  The joints, in the bind pose. The defaults ARE the reference body.
// ---------------------------------------------------------------------------
struct BodyPlan {
    float age    = 30.0f;
    float female = 0.0f;
    float height = kPlanRefHeight;                     // crown (head_end)

    // --- heights above the floor ---
    float ankleY = 0.090f, kneeY = 0.500f, hipY = 0.930f;
    float pelvisY = 0.980f, spine1Y = 1.100f, spine2Y = 1.240f, chestY = 1.380f;
    float neckY = 1.530f, headY = 1.620f;
    float clavicleY = 1.490f, shoulderY = 1.450f;
    float eyeY = 1.700f;

    // --- half widths and depths ---
    float hipX = 0.095f;                               // hip joint from the midline
    float clavicleX = 0.035f, clavicleZ = 0.010f;
    float shoulderX = 0.175f;                          // shoulder joint

    // --- lengths along the arm, joint to joint; hand = wrist to fingertip ---
    float upperArm = 0.280f, forearm = 0.250f, hand = 0.140f;

    // --- foot: ball of the foot ahead of the ankle, and its height ---
    float ballZ = 0.135f, ballY = 0.025f;

    // How the mesh of the reference body is stretched around each bone, as a
    // plain factor: x across, y up the body, z front to back. (1,1,1) = the
    // reference body itself. For a bone that has a child, y is the length of
    // that bone over the reference one, so the ends of two zones meet. For the
    // foot and the toe the long way is z. The hand of the reference rig is 0.140
    // long and the one of the mesh 0.196, so the hand's y is no size of a hand:
    // z is its breadth, and 2z - x its true length, over the mesh's own.
    Vec3 flesh[kBodyZoneCount] = {
        Vec3(1), Vec3(1), Vec3(1), Vec3(1), Vec3(1), Vec3(1), Vec3(1),
        Vec3(1), Vec3(1), Vec3(1), Vec3(1), Vec3(1), Vec3(1), Vec3(1) };

    // Mass over height squared of the person the flesh was made for.
    float bmi = 23.0f;

    // Size of the head, chin to crown, over the reference head's 0.232 m. NOT
    // the length of the head bone: the reference head sticks out 26 mm over its
    // own head_end, and a measured person has the top of the skull at `height`.
    // planFor() therefore puts the joint 0.196 * headSize under the crown, so
    // that a head scaled by headSize about its joint ends exactly at `height`,
    // with the chin and the eyes where they were measured.
    float headSize = 1.0f;

    // How much further forward the upper back is bent than at twenty-five,
    // radians. The bind pose stands straight whatever it says: whoever poses the
    // person shares it out over spine_02 and chest, lifts the head back and turns
    // the upper arms back by all of it, or they point behind instead of hanging.
    float stoop = 0.0f;

    const Vec3& at(BodyZone z) const { return flesh[(int)z]; }
    Vec3&       at(BodyZone z)       { return flesh[(int)z]; }
};

// The reference body taken to another height by one number: what
// HumanRig::build(float) has always made. The body mesh is authored on
// referencePlan(1.79). It is a measuring stick, not a claim about people.
inline BodyPlan referencePlan(float height = kPlanRefHeight) {
    BodyPlan p;
    const float k = height / kPlanRefHeight;
    p.height = height;
    float* const v[] = {
        &p.ankleY, &p.kneeY, &p.hipY, &p.pelvisY, &p.spine1Y, &p.spine2Y, &p.chestY,
        &p.neckY, &p.headY, &p.clavicleY, &p.shoulderY, &p.eyeY, &p.hipX, &p.clavicleX,
        &p.clavicleZ, &p.shoulderX, &p.upperArm, &p.forearm, &p.hand, &p.ballZ, &p.ballY };
    for (float* f : v) *f *= k;
    for (Vec3& s : p.flesh) s = Vec3(k);
    p.headSize = k;
    return p;
}

// The typical stature at an age, metres. Past thirty it slowly goes down again.
float typicalHeight(float age, float female);

// Mass over height squared, kg/m2: what is typical at an age (23 for a grown
// person, 15.4 at six), and what a spec's `build` or its own `bmi` makes of it. The flesh of a
// plan is drawn for bmiFor(who); a mass taken from the same number agrees with
// what is seen.
float typicalBmi(float age, float female);
float bmiFor(const BodySpec& who);

// For when the stature is all that is known. 1.55 m and up (a woman 1.44) is a
// grown person of thirty; anybody shorter is a child of the age at which that
// stature is typical. For a short grown person fill in a BodySpec instead.
BodySpec specFromHeight(float height, float female = 0.0f);

// Who -> where the joints are. Any spec gives a usable body: values outside the
// sane range are clamped, never refused.
BodyPlan planFor(const BodySpec& who);


// What to build the mesh's own rig with when the mesh is not a man. A body made
// as a woman is already wider in the hips; without this BodyFit would widen her
// a second time. Joints of the reference, flesh of a grown woman of 1.79.
// meshPlan(0) is referencePlan() to the bit.
BodyPlan meshPlan(float female);

} // namespace pm
