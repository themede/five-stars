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
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../core/Math.h"
#include "../game/Physique.h"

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
void solveTwoBoneIK(Pose& pose, const Skeleton& sk, int boneA, int boneB,
                    const Vec3& target, const Vec3& poleHint,
                    float L1, float L2, float weight);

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

    // Builds the rig at a given stature. Every bone offset is the reference
    // rig's taken to that height, so the proportions are identical and every
    // length the animation reads - leg reach, hip width, ankle height - comes
    // out of the bones rather than out of a constant somewhere else.
    void build(float bodyHeight = kRefHeight);
};

} // namespace pm
