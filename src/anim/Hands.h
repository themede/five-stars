// =============================================================================
//  Hands.h - fingers: where the joints are, what a hand does, and how it gets there.
//
//  The rig keeps its 26 deform bones and 52 rows: no index moves, no pose, no
//  retarget and no ragdoll knows about fingers. A finger is a palette of its own
//  (docs/skeleton/rig.md, section 1), written by Renderer::setBones into slots the
//  body never uses:
//
//      0..25   the body             26..28  HeadShape
//      32..61  the man's fingers    62..91  the woman's
//
//  A slot holds "bend in the mesh's bind space, then the hand bone". So a hand
//  follows whatever moves the hand bone - gait, IK, a fall, a child's BodyFit -
//  and a caller that says nothing about fingers gets the hand as it was modelled,
//  which is a relaxed one. A man's and
//  a woman's knuckles are in different places; both sets are always there and the
//  mesh picks one by its bone numbers, so nobody has to be told who is drawn.
//
//  The joints below are also what forge models the hand around
//  (forge/recipes/person/hands.h): one table, or the skin creases beside the joint.
//
//  Who decides what a hand does: handGoals() takes what the game already knows
//  (HandCue) and HandMotion eases each finger there at its own pace.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

enum Finger { kThumb = 0, kIndex, kMiddle, kRing, kLittle, kFingers };

constexpr int kFingerFirst    = 32;                      // first palette slot
constexpr int kFingerPerHand  = kFingers * 3;
constexpr int kFingerPerBody  = 2 * kFingerPerHand;
constexpr int kFingerMatrices = 2 * kFingerPerBody;      // the man's, then the woman's
// Helper bones, computed from the pose each frame so that a bent joint keeps its
// section (docs/anatomy/arm.md, "Bends"). The palette ends with them.
constexpr int kArmHelperFirst = kFingerFirst + kFingerMatrices;   // 92, five a side, left first
constexpr int kLegHelperFirst = kArmHelperFirst + 10;             // 102, five a side, left first
constexpr int kHelperEnd      = kLegHelperFirst + 10;             // 112
// side 0 = left, 1 = right, as everywhere; joint 0 = the knuckle.
constexpr int fingerBone(bool woman, int side, int finger, int joint) {
    return kFingerFirst + (woman ? kFingerPerBody : 0) + side * kFingerPerHand + finger * 3 + joint;
}
constexpr bool isFingerBone(int bone) { return bone >= kFingerFirst && bone < kFingerFirst + kFingerMatrices; }
// The bone of the rig a palette slot belongs to: the hand for a finger, itself
// for the rest. For whoever indexes an array of rig bones with a mesh's bones.
constexpr int rigBone(int bone) {
    return !isFingerBone(bone) ? bone : ((bone - kFingerFirst) / kFingerPerHand) % 2 ? 16 : 11;
}

// ---------------------------------------------------------------------------
//  The right hand of the reference body in its bind pose, from the wrist joint,
//  metres. It hangs: fingers to -Y, the palm looks to -X, the thumb is to +Z.
//  The left one is its mirror image in X.
// ---------------------------------------------------------------------------
struct HandFrame {
    Vec3  joint[kFingers][4];    // knuckle, middle joint, end joint, tip. Thumb: base, knuckle, joint, tip
    Vec3  flex[kFingers];        // turning about it by a positive angle closes the finger
    Vec3  pulp[kFingers];        // the way the soft side looks when the finger is straight
    float bent[kFingers][3];     // how far each joint is closed in the bind pose, radians
    float size, girth, breadth;  // against the man's: length, thickness, width of the palm
};
const HandFrame& handFrame(bool woman);

// Radians. Fingers: how far a joint is closed, 0 = straight. The thumb is
// measured from how it hangs, because it has no straight.
struct HandPose {
    float flex[kFingers][3] = {};
    float spread[kFingers]  = {};    // away from the middle finger; thumb: minus is out in front of the palm
    float twist = 0.0f;              // the thumb turning its pulp to the fingers
};
HandPose lerp(const HandPose& a, const HandPose& b, float t);

enum class HandShape : uint8_t {
    Relaxed,      // hanging at rest
    Walk,         // the same with a little more tone
    Run,          // loosely closed
    Fist,
    Grip,         // round a bar: handguard, handle
    Trigger,      // round a pistol grip, forefinger on the trigger
    Wheel,        // round the rim, thumb along it
    Flat,         // pushing, climbing, on the ground
    Open,         // fingers apart: falling, reaching out
    Paddle,       // swimming: flat and closed, a little cupped
    Point,
    Lap,          // lying on something
    Count
};
const HandPose& handPose(HandShape shape);

// The palette for both hands, mesh bind space (Renderer::setBones puts the hand
// bone after it). `reference` body: wrists at (+-0.175, 0.920, 0).
struct HandPalette { Mat4 m[kFingerMatrices]; };
// Fills the finger slots of a palette of at least kFingerFirst + kFingerMatrices.
// No orders: the fingers are part of the hand bone. Header only, so that whoever
// links the renderer does not have to link this module.
inline void placeFingers(const Mat4& left, const Mat4& right, const HandPalette* hands, Mat4* palette) {
    for (int i = 0; i < kFingerMatrices; ++i) {
        const Mat4& hand = (i % kFingerPerBody) < kFingerPerHand ? left : right;
        Mat4& o = palette[kFingerFirst + i];
        if (!hands) { o = hand; continue; }
        const Mat4& a = hands->m[i];
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 3; ++c)
                o.m[r][c] = a.m[r][0] * hand.m[0][c] + a.m[r][1] * hand.m[1][c] + a.m[r][2] * hand.m[2][c] + (r == 3 ? hand.m[3][c] : 0.0f);
            o.m[r][3] = r == 3 ? 1.0f : 0.0f;
        }
    }
}
void handPalette(const HandPose& left, const HandPose& right, HandPalette& out);
const HandPalette& relaxedHands();

// ---------------------------------------------------------------------------
//  What the game knows -> what each hand does.
// ---------------------------------------------------------------------------
struct HandCue {
    float speed   = 0.0f;                // m/s over the ground
    bool  seated  = false;               // in a vehicle
    bool  wheel   = false;               // ... and holding its wheel
    float loose[2] = { 0.0f, 0.0f };     // ... this hand is letting go of it: WheelHands::open()
    bool  swimming = false;
    bool  climbing = false;              // palms on a ledge
    bool  falling  = false;              // thrown off the feet, or in the air
    float weapon  = 0.0f;                // WeaponHold::weight()
    bool  armed   = false;               // the right hand has the gun even when the left has let go
    bool  firing  = false;
    float fist[2] = { 0.0f, 0.0f };      // Melee::clenched()
    bool  push[2] = { false, false };    // this palm is on a wall or on somebody
    bool  talking = false;
    bool  point   = false;               // the right hand shows the way
};
struct HandGoal { HandPose pose; float rate = 9.0f; bool holds = false; };
void handGoals(const HandCue& cue, HandGoal out[2]);

class HandMotion {
public:
    void reset() { *this = HandMotion(); }
    // `hand`: the two hand matrices of the skin palette that is about to be
    // drawn. Fingers are light: they trail a hand that is swung.
    void update(float dt, const HandGoal goal[2], const Mat4& left, const Mat4& right);
    void update(float dt, const HandCue& cue, const Mat4& left, const Mat4& right) {
        HandGoal g[2]; handGoals(cue, g); update(dt, g, left, right);
    }
    const HandPalette& palette() const { return m_out; }
    const HandPose& pose(int side) const { return m_now[side & 1]; }

private:
    HandPose    m_now[2];
    HandPalette m_out = relaxedHands();
    Vec3        m_was[2], m_vel[2];
    float       m_lag[2] = { 0, 0 }, m_lagV[2] = { 0, 0 };
    float       m_time = 0.0f;
    bool        m_ready = false;
};

} // namespace pm
