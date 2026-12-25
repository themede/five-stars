// =============================================================================
//  Skeleton.h - bone hierarchy + pose evaluation.
//
//  Bind pose convention: every bone has an identity local rotation, so a bone's
//  local axes coincide with the world axes in bind pose. Limb bones point along
//  local -Y (downwards), which is what boneLook() in Math.h assumes.
//
//  The first kHumanSkinBoneCount bones are the deform joints a body mesh is
//  weighted to. Everything after that is an empty marker: attach sockets
//  (socket_*) and support locators (plant / com / look / sit / pole). Both
//  ride a parent so hair, weapons, foot plants and aim can be queried later
//  without changing those 26 indices or any animation that writes them.
//
//  What a mesh or a texture may rely on for good: docs/skeleton/rig.md.
//  Is a rig sound: RigCheck.h. Changing a living person's size: RigMorph.h.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "../game/Physique.h"
#include "BodyPlan.h"

namespace pm {

// Stable deform joint count for a human. Clothes and a replacement body mesh
// bind to these names / indices. Sockets and locators are appended and never
// inserted here.
constexpr int kHumanSkinBoneCount = 26;

struct Bone {
    std::string name;
    int   parent = -1;
    Vec3  bindLocalPos;      // offset from the parent in bind pose
    Quat  bindLocalRot;      // always identity in this rig
    bool  socket  = false;   // attach node (socket_*), not a skinned joint
    bool  locator = false;   // support / contact / aim marker, not a skinned joint

    bool isDeform() const { return !socket && !locator; }
};

class Skeleton {
public:
    std::vector<Bone> bones;
    std::vector<Vec3> bindWorldPos;
    std::vector<Quat> bindWorldRot;
    std::vector<Mat4> invBind;

    int  addBone(const char* name, int parent, const Vec3& worldPosInBind,
                 bool socket = false, bool locator = false);
    void finalize();
    int  find(const char* name) const;
    int  count() const { return (int)bones.size(); }

    // Deform joints only. Skinning palettes stay this long so a mesh authored
    // against the 26 human bones (or an animal's original chain) keeps working
    // after sockets are hung off the hierarchy.
    int  skinCount() const;

    // Distance between a bone and its child in bind pose (bone length).
    float boneLength(int child) const;
};

struct Pose {
    std::vector<Vec3> localPos;
    std::vector<Quat> localRot;
    std::vector<Vec3> worldPos;
    std::vector<Quat> worldRot;

    void init(const Skeleton& s);
    void resetToBind(const Skeleton& s);
    void computeWorld(const Skeleton& s);
    void skinningMatrices(const Skeleton& s, std::vector<Mat4>& out) const;

    // Skinning a pose built on one body with a mesh built for another.
    //
    // The rig is scaled to the person's height, but there is still only ONE
    // body mesh: it was authored around the reference rig, so its own bind
    // pose has to supply invBind, and a uniform scale takes that geometry -
    // limb length, limb thickness - up or down to meet the pose. Do it the
    // other way round (skin normally, then scale the result about the feet)
    // and the body looks right but every planted foot slides, because the
    // gait underneath it is still a 1.79 m gait.
    void skinningMatrices(const Skeleton& meshBind, float meshScale,
                          std::vector<Mat4>& out) const;

    // Helpers for writing animation in world space.
    void setWorldRot(const Skeleton& s, int bone, const Quat& worldRot);
};

// Two bone IK: law of cosines for the joint, a pole vector to pick which way
// the elbow or the knee bends. `weight` blends the result over whatever the
// pose already had there, so an IK layer composes with the animation under it
// instead of replacing it. Shared because the legs, the aim and the fists all
// want exactly the same solve.
//
// The end never comes closer to the root than kIkMinReach metres, or than
// kIkMinShare of the limb when the limb is a small child's. The shortest limb
// build(height) can make, the arm at 1.20 m, is 0.355 m: past the point where
// the two meet, so every such rig keeps the 6 cm it always had. An elbow bent
// as far as elbows go still leaves 0.31 of the arm, so at any size the limit
// lies under what a body can do and only keeps the solve away from zero.
constexpr float kIkMinReach = 0.06f, kIkMinShare = 0.1695f;
inline float ikMinReach(float L1, float L2) {
    return std::min(kIkMinReach, kIkMinShare * (L1 + L2));
}
void solveTwoBoneIK(Pose& pose, const Skeleton& sk, int boneA, int boneB,
                    const Vec3& target, const Vec3& poleHint,
                    float L1, float L2, float weight);

// The top of the skull over the head joint, on the reference head. head_end of
// the reference rig is 26 mm under it; planFor() puts the skull at the stature.
constexpr float kSkullTop = 0.196f;

// ---------------------------------------------------------------------------
//  The humanoid rig used by the character, with cached bone indices.
// ---------------------------------------------------------------------------
struct HumanRig {
    Skeleton skel;

    int root = -1, pelvis = -1, spine1 = -1, spine2 = -1, chest = -1;
    int neck = -1, head = -1, headEnd = -1;
    int clav[2]   = { -1, -1 };     // [0] = left, [1] = right
    int upperarm[2] = { -1, -1 };
    int lowerarm[2] = { -1, -1 };
    int hand[2]     = { -1, -1 };
    int handEnd[2]  = { -1, -1 };
    int thigh[2]  = { -1, -1 };
    int calf[2]   = { -1, -1 };
    int foot[2]   = { -1, -1 };
    int toe[2]    = { -1, -1 };

    // Named attach nodes. Indices are not part of the skinning contract -
    // gameplay and future assets look them up by the socket_* name.
    int sockHair = -1, sockHat = -1, sockFace = -1;
    int sockEye[2]      = { -1, -1 };
    int sockWeapon[2]   = { -1, -1 };
    int sockHolster[2]  = { -1, -1 };
    int sockBack = -1, sockSling = -1, sockBelt = -1, sockChestRig = -1;
    int sockProp[2]     = { -1, -1 };
    int sockShoulder[2] = { -1, -1 };

    // Support locators. Same rule as sockets: not in the skinning palette,
    // looked up by name. plant_* sit on the ground under each foot; grasp is
    // an alias of the weapon sockets, not a second pair of bones.
    int locPlant[2]     = { -1, -1 };
    int locCom = -1, locLook = -1, locSit = -1;
    int locPoleKnee[2]  = { -1, -1 };
    int locPoleElbow[2] = { -1, -1 };

    float thighLen = 0, calfLen = 0, legReach = 0;
    float hipHeight = 0, ankleHeight = 0, hipHalfWidth = 0;
    float height = kRefHeight;     // crown of the head in bind pose, metres
    float scale  = 1.0f;           // ... as a fraction of the reference rig
    BodyPlan plan;                 // the joints this rig was built from

    // How long each part is against the reference rig. This is what code that
    // says `0.05f * rig.scale` almost always means, and in a child the parts
    // are far apart: the head of a two year old is most of an adult head, the
    // leg is less than half an adult leg. For a rig made by build(height) every
    // one of them IS `scale`, to the last bit, so putting the right one in
    // place of `scale` cannot move an adult.
    float legScale   = 1.0f;       // hip joint to ankle: strides, knees, crouch
    float armScale   = 1.0f;       // shoulder to wrist: swings, guards, grips
    float trunkScale = 1.0f;       // hip joints to the head joint: leans, bows
    float headScale  = 1.0f;       // the skull (plan.headSize): looks, headgear
    float handScale  = 1.0f;       // the hand that is drawn: anything held
    float footScale  = 1.0f;       // ankle to ball: rolls, plants, shoes
    float hipScale   = 1.0f;       // hip joint to midline: stance width
    float shoulderScale = 1.0f;    // shoulder joint to midline
    float upperArmLen = 0, forearmLen = 0, armReach = 0;

    // A number for the shape: it differs whenever a joint, a marker or the
    // flesh differs, and is the same for two rigs that are the same. Whoever
    // copies lengths out of the rig keeps it beside them:
    //
    //     if (m_seen != rig->version) { readLengths(); m_seen = rig->version; }
    //
    // Then a person who grows (RigMorph) reaches the gait, the fists and the
    // physics without anybody having to call them. 0 = never built.
    uint64_t version = 0;

    // Builds the rig at a given stature. Every bone offset is the reference
    // rig's taken to that height, so the proportions are identical and every
    // length the animation reads - leg reach, hip width, ankle height - comes
    // out of the bones rather than out of a constant somewhere else.
    void build(float bodyHeight = kRefHeight);

    // Builds the rig of one particular person: a child, a long-legged adult.
    // Same bones, same indices, same names; only the places differ. `scale` is
    // still stature over reference stature, so it no longer says how long a leg
    // or an arm is - ask legScale, armScale and the lengths above for that.
    //
    // Building over a rig that is already built moves its bones and allocates
    // nothing, so it may be done every frame.
    void build(const BodyPlan& p);

private:
    void lay();                    // the bone list, if it is not there already
    void settle();                 // offsets, inverse bind, lengths, version
};

// One row of the list every human rig is made from: 26 deform bones, then the
// sockets, then the locators. The only place where a bone's name, its parent
// and where it is on the reference body are written down.
struct HumanBone {
    const char* name;
    int   parent;
    float x, y, z;                 // reference body, bind pose, metres
    bool  socket, locator;
};
constexpr int kHumanBoneCount = 52;
const HumanBone& humanBone(int index);

} // namespace pm
