#include "Skeleton.h"
#include <algorithm>
#include <cstring>

namespace pm {

int Skeleton::addBone(const char* name, int parent, const Vec3& worldPosInBind,
                      bool socket, bool locator) {
    Bone b;
    b.name = name;
    b.parent = parent;
    b.bindLocalRot = Quat::identity();
    b.bindLocalPos = (parent >= 0) ? (worldPosInBind - bindWorldPos[parent]) : worldPosInBind;
    b.socket = socket;
    b.locator = locator;
    bones.push_back(b);
    bindWorldPos.push_back(worldPosInBind);
    bindWorldRot.push_back(Quat::identity());
    return (int)bones.size() - 1;
}

void Skeleton::finalize() {
    invBind.resize(bones.size());
    for (size_t i = 0; i < bones.size(); ++i)
        invBind[i] = invertRigid(bindWorldRot[i], bindWorldPos[i]);
}

int Skeleton::find(const char* name) const {
    for (size_t i = 0; i < bones.size(); ++i)
        if (bones[i].name == name) return (int)i;
    return -1;
}

int Skeleton::skinCount() const {
    int n = 0;
    for (const Bone& b : bones) if (b.isDeform()) ++n;
    return n;
}

float Skeleton::boneLength(int child) const {
    if (child < 0 || child >= (int)bones.size()) return 0.0f;
    return length(bones[child].bindLocalPos);
}

// ---------------------------------------------------------------------------
void Pose::init(const Skeleton& s) {
    localPos.resize(s.bones.size());
    localRot.resize(s.bones.size());
    worldPos.resize(s.bones.size());
    worldRot.resize(s.bones.size());
    resetToBind(s);
}

void Pose::resetToBind(const Skeleton& s) {
    for (size_t i = 0; i < s.bones.size(); ++i) {
        localPos[i] = s.bones[i].bindLocalPos;
        localRot[i] = s.bones[i].bindLocalRot;
    }
}

void Pose::computeWorld(const Skeleton& s) {
    for (size_t i = 0; i < s.bones.size(); ++i) {
        int p = s.bones[i].parent;
        if (p < 0) {
            worldRot[i] = localRot[i];
            worldPos[i] = localPos[i];
        } else {
            worldRot[i] = worldRot[p] * localRot[i];
            worldPos[i] = worldPos[p] + rotate(worldRot[p], localPos[i]);
        }
    }
}

void Pose::skinningMatrices(const Skeleton& s, std::vector<Mat4>& out) const {
    const size_t n = std::min((size_t)s.skinCount(), worldPos.size());
    out.resize(n);
    for (size_t i = 0; i < n; ++i)
        out[i] = s.invBind[i] * matFromQuatPos(worldRot[i], worldPos[i]);
}

// The same thing for a body that is not the size of the mesh: the vertex is
// taken into its bone's frame by the MESH's bind pose, scaled there - which
// is the only place a uniform scale leaves no seam at a joint - and then put
// where this body's pose says the bone is.
void Pose::skinningMatrices(const Skeleton& meshBind, float meshScale,
                           std::vector<Mat4>& out) const {
    const size_t n = std::min((size_t)meshBind.skinCount(), worldPos.size());
    out.resize(n);
    const Mat4 s = matScale(Vec3(meshScale));
    for (size_t i = 0; i < n; ++i)
        out[i] = meshBind.invBind[i] * s * matFromQuatPos(worldRot[i], worldPos[i]);
}

// ---------------------------------------------------------------------------
void solveTwoBoneIK(Pose& pose, const Skeleton& sk, int boneA, int boneB,
                    const Vec3& target, const Vec3& poleHint,
                    float L1, float L2, float weight) {
    Vec3 root = pose.worldPos[boneA];
    Vec3 toT = target - root;
    float d = clampf(length(toT), ikMinReach(L1, L2), (L1 + L2) * 0.995f);
    Vec3 u = normalizeSafe(toT, Vec3(0, -1, 0));

    Vec3 v = poleHint - u * dot(poleHint, u);
    v = normalizeSafe(v, normalizeSafe(Vec3(0, -1, 0) - u * dot(Vec3(0, -1, 0), u), Vec3(0, 0, 1)));

    float cosA = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
    float sinA = std::sqrt(std::max(0.0f, 1.0f - cosA * cosA));
    Vec3 mid = root + u * (L1 * cosA) + v * (L1 * sinA);
    Vec3 end = root + u * d;

    Quat wa = boneLook(normalizeSafe(mid - root, Vec3(0, -1, 0)), v);
    Quat wb = boneLook(normalizeSafe(end - mid, Vec3(0, -1, 0)), v);

    int pa = sk.bones[boneA].parent;
    Quat parentA = (pa >= 0) ? pose.worldRot[pa] : Quat::identity();
    pose.localRot[boneA] = slerp(pose.localRot[boneA], conjugate(parentA) * wa, weight);
    pose.worldRot[boneA] = parentA * pose.localRot[boneA];

    pose.localRot[boneB] = slerp(pose.localRot[boneB], conjugate(pose.worldRot[boneA]) * wb, weight);
    pose.worldRot[boneB] = pose.worldRot[boneA] * pose.localRot[boneB];
}

void Pose::setWorldRot(const Skeleton& s, int bone, const Quat& wr) {
    int p = s.bones[bone].parent;
    localRot[bone] = (p < 0) ? wr : (conjugate(worldRot[p]) * wr);
    worldRot[bone] = wr;
}

// ---------------------------------------------------------------------------
//  Humanoid rig. Left side is -X (the character faces +Z). The places below
//  are the reference body, 1.79 m to the crown.
// ---------------------------------------------------------------------------
namespace {

// Rows of kHuman. The first 26 are the deform bones and never move: meshes are
// weighted to these numbers. Sockets and locators are looked up by name.
enum : int {
    bRoot, bPelvis, bSpine1, bSpine2, bChest, bNeck, bHead, bHeadEnd,
    bClavL, bUpperL, bLowerL, bHandL, bHandEndL,
    bClavR, bUpperR, bLowerR, bHandR, bHandEndR,
    bThighL, bCalfL, bFootL, bToeL,
    bThighR, bCalfR, bFootR, bToeR,

    bHair, bHat, bFace, bEyeL, bEyeR, bWeaponL, bWeaponR, bHolsterL, bHolsterR,
    bBack, bSling, bBelt, bChestRig, bPropL, bPropR, bShoulderL, bShoulderR,

    bPlantL, bPlantR, bCom, bLook, bSit, bPoleKneeL, bPoleKneeR, bPoleElbowL, bPoleElbowR,
    bCount
};
static_assert(bHair == kHumanSkinBoneCount && bCount == kHumanBoneCount, "26 deform bones come first");

// Floats and not Vec3, so the table is there before any constructor has run: a
// rig may well be a global in somebody else's file.
const HumanBone kHuman[kHumanBoneCount] = {
    { "root",               -1,       0.000f, 0.000f,  0.000f, false, false },
    { "pelvis",             bRoot,    0.000f, 0.980f,  0.000f, false, false },
    { "spine_01",           bPelvis,  0.000f, 1.100f,  0.000f, false, false },
    { "spine_02",           bSpine1,  0.000f, 1.240f,  0.000f, false, false },
    { "chest",              bSpine2,  0.000f, 1.380f,  0.000f, false, false },
    { "neck",               bChest,   0.000f, 1.530f,  0.000f, false, false },
    { "head",               bNeck,    0.000f, 1.620f,  0.000f, false, false },
    { "head_end",           bHead,    0.000f, 1.790f,  0.000f, false, false },
    { "clavicle_l",         bChest,  -0.035f, 1.490f,  0.010f, false, false },
    { "upperarm_l",         bClavL,  -0.175f, 1.450f,  0.000f, false, false },
    { "lowerarm_l",         bUpperL, -0.175f, 1.170f,  0.000f, false, false },
    { "hand_l",             bLowerL, -0.175f, 0.920f,  0.000f, false, false },
    { "hand_end_l",         bHandL,  -0.175f, 0.780f,  0.000f, false, false },
    { "clavicle_r",         bChest,   0.035f, 1.490f,  0.010f, false, false },
    { "upperarm_r",         bClavR,   0.175f, 1.450f,  0.000f, false, false },
    { "lowerarm_r",         bUpperR,  0.175f, 1.170f,  0.000f, false, false },
    { "hand_r",             bLowerR,  0.175f, 0.920f,  0.000f, false, false },
    { "hand_end_r",         bHandR,   0.175f, 0.780f,  0.000f, false, false },
    { "thigh_l",            bPelvis, -0.095f, 0.930f,  0.000f, false, false },
    { "calf_l",             bThighL, -0.095f, 0.500f,  0.000f, false, false },
    { "foot_l",             bCalfL,  -0.095f, 0.090f,  0.000f, false, false },
    { "toe_l",              bFootL,  -0.095f, 0.025f,  0.135f, false, false },
    { "thigh_r",            bPelvis,  0.095f, 0.930f,  0.000f, false, false },
    { "calf_r",             bThighR,  0.095f, 0.500f,  0.000f, false, false },
    { "foot_r",             bCalfR,   0.095f, 0.090f,  0.000f, false, false },
    { "toe_r",              bFootR,   0.095f, 0.025f,  0.135f, false, false },

    // Attach sockets go on AFTER the 26 deform bones. A replacement body mesh,
    // a shirt, a haircard set - they keep weighting the same indices the
    // procedural body already uses. The nodes themselves are empty: they exist
    // so an asset can be parented to a stable name later.
    { "socket_hair",        bHead,    0.000f, 1.705f,  0.020f, true, false },
    { "socket_hat",         bHead,    0.000f, 1.740f,  0.000f, true, false },
    { "socket_face",        bHead,    0.000f, 1.698f,  0.108f, true, false },
    { "socket_eye_l",       bHead,   -0.030f, 1.700f,  0.103f, true, false },
    { "socket_eye_r",       bHead,    0.030f, 1.700f,  0.103f, true, false },
    { "socket_weapon_l",    bHandL,  -0.175f, 0.850f,  0.030f, true, false },
    { "socket_weapon_r",    bHandR,   0.175f, 0.850f,  0.030f, true, false },
    { "socket_holster_l",   bPelvis, -0.130f, 0.900f,  0.040f, true, false },
    { "socket_holster_r",   bPelvis,  0.130f, 0.900f,  0.040f, true, false },
    { "socket_back",        bChest,   0.000f, 1.400f, -0.125f, true, false },
    { "socket_sling",       bChest,   0.095f, 1.395f, -0.080f, true, false },
    { "socket_belt",        bPelvis,  0.000f, 1.005f,  0.100f, true, false },
    { "socket_chest_rig",   bChest,   0.000f, 1.400f,  0.125f, true, false },
    { "socket_prop_l",      bHandL,  -0.175f, 0.870f,  0.045f, true, false },
    { "socket_prop_r",      bHandR,   0.175f, 0.870f,  0.045f, true, false },
    { "socket_shoulder_l",  bClavL,  -0.055f, 1.500f,  0.010f, true, false },
    { "socket_shoulder_r",  bClavR,   0.055f, 1.500f,  0.010f, true, false },

    // Support locators after sockets. Empty nodes: they ride a parent so a
    // plant stays under its foot and a look marker stays in front of the face
    // when the spine turns. grasp_l / grasp_r are aliases of the weapon
    // sockets, not extra bones. A plant is the sole's contact: on the ground
    // (y = 0), between heel and ball, under the ankle.
    { "plant_l",            bFootL,  -0.095f, 0.000f,  0.055f, false, true },
    { "plant_r",            bFootR,   0.095f, 0.000f,  0.055f, false, true },
    { "com",                bPelvis,  0.000f, 0.980f,  0.020f, false, true },
    { "look",               bHead,    0.000f, 1.700f,  0.200f, false, true },
    { "sit",                bPelvis,  0.000f, 0.900f, -0.070f, false, true },
    { "pole_knee_l",        bThighL, -0.095f, 0.500f,  0.220f, false, true },
    { "pole_knee_r",        bThighR,  0.095f, 0.500f,  0.220f, false, true },
    { "pole_elbow_l",       bUpperL, -0.175f, 1.170f, -0.180f, false, true },
    { "pole_elbow_r",       bUpperR,  0.175f, 1.170f, -0.180f, false, true },
};

Vec3 refAt(int b)          { return Vec3(kHuman[b].x, kHuman[b].y, kHuman[b].z); }
float refUp(int a, int b)  { return kHuman[b].y - kHuman[a].y; }

// How big the hand is against the reference one, as BodyFit draws it. Not
// plan.hand over the reference plan's: that one says how far the fingertips are
// from the wrist, and the 0.14 m of the reference rig end at the knuckles.
float handSize(const BodyPlan& p) {
    const Vec3& f = p.at(BodyZone::Hand);
    return std::min(f.y, 2.0f * f.z - f.x);
}
Vec3 mirrored(const Vec3& v) { return Vec3(-v.x, v.y, v.z); }

// Where the weight of a standing body is, metres above the floor. Each part
// has its share of an adult's mass and the centre of it along the segment (de
// Leva 1996, men), and weighs what its stretched flesh weighs, so the big head
// of a child lifts the point the way it does in life.
float weightHeight(const BodyPlan& p) {
    const float elbowY = p.shoulderY - p.upperArm, wristY = elbowY - p.forearm;
    const struct { BodyZone zone; float share, y; } part[] = {
        { BodyZone::Head,     0.0694f, lerpf(p.height, p.neckY, 0.598f) },
        { BodyZone::Chest,    0.1596f, p.chestY },
        { BodyZone::Belly,    0.1633f, (p.spine1Y + p.spine2Y) * 0.5f },
        { BodyZone::Pelvis,   0.1117f, p.pelvisY },
        { BodyZone::UpperArm, 0.0542f, lerpf(p.shoulderY, elbowY, 0.577f) },
        { BodyZone::Forearm,  0.0324f, lerpf(elbowY, wristY, 0.457f) },
        { BodyZone::Hand,     0.0122f, wristY - 0.4f * p.hand },
        { BodyZone::Thigh,    0.2832f, lerpf(p.hipY, p.kneeY, 0.410f) },
        { BodyZone::Shin,     0.0866f, lerpf(p.kneeY, p.ankleY, 0.440f) },
        { BodyZone::Foot,     0.0274f, p.ankleY * 0.45f },
    };
    float sum = 0.0f, up = 0.0f;
    for (const auto& s : part) {
        const Vec3& f = p.at(s.zone);
        const float m = s.share * f.x * f.y * f.z;
        sum += m;
        up += m * s.y;
    }
    return sum > 1.0e-9f ? up / sum : p.pelvisY;
}

// The deform joints, straight from the plan.
void placeJoints(const BodyPlan& p, Vec3* at) {
    at[bRoot]    = Vec3();
    at[bPelvis]  = Vec3(0.0f, p.pelvisY, 0.0f);
    at[bSpine1]  = Vec3(0.0f, p.spine1Y, 0.0f);
    at[bSpine2]  = Vec3(0.0f, p.spine2Y, 0.0f);
    at[bChest]   = Vec3(0.0f, p.chestY, 0.0f);
    at[bNeck]    = Vec3(0.0f, p.neckY, 0.0f);
    at[bHead]    = Vec3(0.0f, p.headY, 0.0f);
    at[bHeadEnd] = Vec3(0.0f, p.height, 0.0f);

    const float elbowY = p.shoulderY - p.upperArm;
    const float wristY = elbowY - p.forearm;
    at[bClavR]    = Vec3(p.clavicleX, p.clavicleY, p.clavicleZ);
    at[bUpperR]   = Vec3(p.shoulderX, p.shoulderY, 0.0f);
    at[bLowerR]   = Vec3(p.shoulderX, elbowY, 0.0f);
    at[bHandR]    = Vec3(p.shoulderX, wristY, 0.0f);
    // The same place in everybody's hand, so that a fist, a palm and a grip are
    // where they were tuned. The fingertips are plan.hand under the wrist.
    at[bHandEndR] = Vec3(p.shoulderX, wristY + refUp(bHandR, bHandEndR) * handSize(p), 0.0f);
    at[bThighR]   = Vec3(p.hipX, p.hipY, 0.0f);
    at[bCalfR]    = Vec3(p.hipX, p.kneeY, 0.0f);
    at[bFootR]    = Vec3(p.hipX, p.ankleY, 0.0f);
    at[bToeR]     = Vec3(p.hipX, p.ballY, p.ballZ);
    for (int i = 0; i < 5; ++i) at[bClavL + i]  = mirrored(at[bClavR + i]);
    for (int i = 0; i < 4; ++i) at[bThighL + i] = mirrored(at[bThighR + i]);
}

// The sockets and locators. Each one means a place on a body - the bridge of
// the nose, the front of the belt, the middle of the sole - so along the body
// it goes by the joints around it and only sideways and in depth by the flesh.
// (Going by its parent's flesh alone put a child's `com` in the hips and let a
// sole leave the floor whenever a foot and its ankle grew apart.)
void placeMarkers(const BodyPlan& p, Vec3* at) {
    // A height on the reference body between two joints -> the same on this one.
    const auto along = [&](float y, int a, int b) {
        return at[a].y + (y - kHuman[a].y) * (at[b].y - at[a].y) / refUp(a, b);
    };
    const auto spread = [](const Vec3& ref, const Vec3& f, float y) {
        return Vec3(ref.x * f.x, y, ref.z * f.z);
    };

    // The face goes by the eyes, the top of the head by eyes and crown.
    const Vec3& head = p.at(BodyZone::Head);
    const float eyeRef = kHuman[bEyeR].y;
    const float crownK = (p.headY + kSkullTop * p.headSize - p.eyeY) / (kHuman[bHead].y + kSkullTop - eyeRef);
    const float faceK  = (p.eyeY - p.headY) / (eyeRef - kHuman[bHead].y);
    for (int b : { bHair, bHat, bFace, bEyeL, bEyeR, bLook }) {
        const float up = kHuman[b].y - eyeRef;
        at[b] = spread(refAt(b), head, p.eyeY + up * (up > 0.0f ? crownK : faceK));
    }

    // In the hand: the palm and what it closes on.
    const Vec3& hand = p.at(BodyZone::Hand);
    for (int b : { bWeaponR, bPropR }) {
        const Vec3 off = refAt(b) - refAt(bHandR);
        at[b] = at[bHandR] + Vec3(off.x * hand.x, off.y * handSize(p), off.z * hand.z);
    }

    // Round the hip joint: a holster hangs on the thigh, a seat is under it. The
    // flesh there is half the thigh's and half the hips'.
    const Vec3& hips = p.at(BodyZone::Pelvis);
    const Vec3& thigh = p.at(BodyZone::Thigh);
    {
        const Vec3 off = refAt(bHolsterR) - refAt(bThighR);
        at[bHolsterR] = at[bThighR] + Vec3(0.0f, off.y * thigh.y, off.z * 0.5f * (thigh.z + hips.z));
        // Wide hips on narrow set joints carry the skin outwards, and it with
        // them: sideways it goes from the middle of the hips, not from the joint.
        at[bHolsterR].x = kHuman[bThighR].x * hips.x + off.x * 0.5f * (thigh.x + hips.x);
        const Vec3 seat = refAt(bSit) - refAt(bThighR);
        at[bSit] = Vec3(0.0f, p.hipY + seat.y * hips.z, seat.z * hips.z);
    }

    // On the trunk. The belt lies between two zones and is stretched by both,
    // which is what the skin under it does.
    {
        const float t = (kHuman[bBelt].y - kHuman[bPelvis].y) / refUp(bPelvis, bSpine1);
        at[bBelt] = spread(refAt(bBelt), lerp(hips, p.at(BodyZone::Belly), t),
                           along(kHuman[bBelt].y, bPelvis, bSpine1));
        // The top of the chest is as wide as something between the ribs and the
        // shoulders.
        Vec3 chest = p.at(BodyZone::Chest);
        chest.x = 0.5f * (chest.x + p.shoulderX / kHuman[bUpperR].x);
        for (int b : { bBack, bSling, bChestRig })
            at[b] = spread(refAt(b), chest, along(kHuman[b].y, bChest, bNeck));
        const Vec3 off = refAt(bShoulderR) - refAt(bClavR);
        const float out = off.x / (kHuman[bUpperR].x - kHuman[bClavR].x);
        const Vec3& yoke = p.at(BodyZone::Shoulder);
        at[bShoulderR] = at[bClavR] + Vec3(out * (p.shoulderX - p.clavicleX), 0.0f, off.z * yoke.z);
        // The skin over a collarbone is the chest's, and goes up and down with it.
        at[bShoulderR].y = along(kHuman[bClavR].y, bChest, bNeck) + off.y * yoke.y;
    }

    // Under the sole, on the floor whatever the ankle does.
    at[bPlantR] = Vec3(p.hipX, 0.0f, kHuman[bPlantR].z * p.ballZ / kHuman[bToeR].z);

    // Ahead of the knee and behind the elbow, as far off as the limb is long.
    at[bPoleKneeR]  = Vec3(p.hipX, p.kneeY,
                           kHuman[bPoleKneeR].z * (p.hipY - p.kneeY) / refUp(bCalfR, bThighR));
    at[bPoleElbowR] = Vec3(p.shoulderX, p.shoulderY - p.upperArm,
                           kHuman[bPoleElbowR].z * p.upperArm / refUp(bLowerR, bUpperR));

    static const float kRefWeight = weightHeight(BodyPlan());
    at[bCom] = Vec3(0.0f, weightHeight(p) * (kHuman[bCom].y / kRefWeight), kHuman[bCom].z * hips.z);

    for (int r : { bWeaponR, bPropR, bHolsterR, bShoulderR, bPlantR, bPoleKneeR, bPoleElbowR })
        at[r - 1] = mirrored(at[r]);                    // the left one is the row before
}

} // namespace

const HumanBone& humanBone(int index) {
    return kHuman[index < 0 ? 0 : (index < kHumanBoneCount ? index : kHumanBoneCount - 1)];
}

// Names, parents and kinds. They are the same for everybody, so a rig that
// already has them only gets its bones moved.
void HumanRig::lay() {
    Skeleton& s = skel;
    bool there = s.count() == kHumanBoneCount && s.bindWorldPos.size() == kHumanBoneCount &&
                 s.bindWorldRot.size() == kHumanBoneCount;
    for (int i = 0; there && i < kHumanBoneCount; ++i) {
        const Bone& b = s.bones[(size_t)i];
        const HumanBone& h = kHuman[i];
        there = b.parent == h.parent && b.socket == h.socket && b.locator == h.locator && b.name == h.name;
    }
    if (there) {
        for (int i = 0; i < kHumanBoneCount; ++i)
            s.bones[(size_t)i].bindLocalRot = s.bindWorldRot[(size_t)i] = Quat::identity();
    } else {
        s = Skeleton();
        s.bones.reserve(kHumanBoneCount);
        s.bindWorldPos.reserve(kHumanBoneCount);
        s.bindWorldRot.reserve(kHumanBoneCount);
        for (const HumanBone& h : kHuman) s.addBone(h.name, h.parent, Vec3(), h.socket, h.locator);
    }

    root = bRoot; pelvis = bPelvis; spine1 = bSpine1; spine2 = bSpine2; chest = bChest;
    neck = bNeck; head = bHead; headEnd = bHeadEnd;
    sockHair = bHair; sockHat = bHat; sockFace = bFace;
    sockBack = bBack; sockSling = bSling; sockBelt = bBelt; sockChestRig = bChestRig;
    locCom = bCom; locLook = bLook; locSit = bSit;
    for (int i = 0; i < 2; ++i) {
        const int arm = i * (bClavR - bClavL), leg = i * (bThighR - bThighL);
        clav[i] = bClavL + arm;  upperarm[i] = bUpperL + arm;  lowerarm[i] = bLowerL + arm;
        hand[i] = bHandL + arm;  handEnd[i] = bHandEndL + arm;
        thigh[i] = bThighL + leg;  calf[i] = bCalfL + leg;  foot[i] = bFootL + leg;  toe[i] = bToeL + leg;
        sockEye[i] = bEyeL + i;  sockWeapon[i] = bWeaponL + i;  sockHolster[i] = bHolsterL + i;
        sockProp[i] = bPropL + i;  sockShoulder[i] = bShoulderL + i;
        locPlant[i] = bPlantL + i;  locPoleKnee[i] = bPoleKneeL + i;  locPoleElbow[i] = bPoleElbowL + i;
    }
}

void HumanRig::settle() {
    Skeleton& s = skel;
    for (int i = 0; i < kHumanBoneCount; ++i) {
        const int par = kHuman[i].parent;
        s.bones[(size_t)i].bindLocalPos =
            par >= 0 ? s.bindWorldPos[(size_t)i] - s.bindWorldPos[(size_t)par] : s.bindWorldPos[(size_t)i];
    }
    s.finalize();

    thighLen    = s.boneLength(calf[0]);
    calfLen     = s.boneLength(foot[0]);
    legReach    = thighLen + calfLen;
    hipHeight   = s.bindWorldPos[thigh[0]].y;
    ankleHeight = s.bindWorldPos[foot[0]].y;
    hipHalfWidth = std::fabs(s.bindWorldPos[thigh[0]].x);
    upperArmLen = s.boneLength(lowerarm[0]);
    forearmLen  = s.boneLength(hand[0]);
    armReach    = upperArmLen + forearmLen;

    // FNV over whole floats: every place, and what moves a mesh or a reach
    // without moving a bone.
    uint64_t h = 1469598103934665603ull;
    const auto take = [&h](const Vec3& v) {
        uint32_t u[3];
        std::memcpy(u, &v, sizeof(u));
        for (uint32_t w : u) { h ^= w; h *= 1099511628211ull; h ^= h >> 29; }
    };
    for (const Vec3& v : s.bindWorldPos) take(v);
    for (const Vec3& v : plan.flesh) take(v);
    take(Vec3(plan.hand, plan.headSize, plan.eyeY));
    version = h ? h : 1;
}

// One number for the whole rig: every place on the reference body times it.
void HumanRig::build(float bodyHeight) {
    lay();
    height = clampf(bodyHeight, 1.20f, 2.30f);
    scale  = height / kRefHeight;
    const float k = scale;
    for (int i = 0; i < kHumanBoneCount; ++i)
        skel.bindWorldPos[(size_t)i] = Vec3(kHuman[i].x * k, kHuman[i].y * k, kHuman[i].z * k);
    plan = referencePlan(height);
    legScale = armScale = trunkScale = headScale = k;
    handScale = footScale = hipScale = shoulderScale = k;
    settle();
}

// ---------------------------------------------------------------------------
//  The same rig with the joints where a BodyPlan puts them.
// ---------------------------------------------------------------------------
static_assert(kPlanRefHeight == kRefHeight, "BodyPlan and Physique must share the reference height");

void HumanRig::build(const BodyPlan& p) {
    lay();
    Vec3* at = skel.bindWorldPos.data();
    placeJoints(p, at);
    placeMarkers(p, at);
    height = p.height;
    scale  = p.height / kRefHeight;
    plan   = p;

    legScale   = (p.hipY - p.ankleY) / refUp(bFootR, bThighR);
    armScale   = (p.upperArm + p.forearm) / refUp(bHandR, bUpperR);
    trunkScale = (p.headY - p.hipY) / refUp(bThighR, bHead);
    headScale  = p.headSize;
    handScale  = handSize(p);
    footScale  = p.ballZ / kHuman[bToeR].z;
    hipScale   = p.hipX / kHuman[bThighR].x;
    shoulderScale = p.shoulderX / kHuman[bUpperR].x;
    settle();
}

} // namespace pm
