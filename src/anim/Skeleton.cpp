#include "Skeleton.h"
#include <algorithm>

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
    float d = clampf(length(toT), 0.06f, (L1 + L2) * 0.995f);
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
//  Humanoid rig. Left side is -X (the character faces +Z). The offsets below
//  are the reference body, 1.79 m to the crown; `k` takes the whole rig to
//  whatever height this person is. Proportions are shared, lengths are not.
// ---------------------------------------------------------------------------
void HumanRig::build(float bodyHeight) {
    Skeleton& s = skel;
    s = Skeleton();

    height = clampf(bodyHeight, 1.20f, 2.30f);
    scale  = height / kRefHeight;
    const float k = scale;
    auto P = [k](float x, float y, float z) { return Vec3(x * k, y * k, z * k); };

    root    = s.addBone("root",     -1,     P(0.000f, 0.000f, 0.000f));
    pelvis  = s.addBone("pelvis",   root,   P(0.000f, 0.980f, 0.000f));
    spine1  = s.addBone("spine_01", pelvis, P(0.000f, 1.100f, 0.000f));
    spine2  = s.addBone("spine_02", spine1, P(0.000f, 1.240f, 0.000f));
    chest   = s.addBone("chest",    spine2, P(0.000f, 1.380f, 0.000f));
    neck    = s.addBone("neck",     chest,  P(0.000f, 1.530f, 0.000f));
    head    = s.addBone("head",     neck,   P(0.000f, 1.620f, 0.000f));
    headEnd = s.addBone("head_end", head,   P(0.000f, 1.790f, 0.000f));

    const char* sideName[2] = { "_l", "_r" };
    for (int i = 0; i < 2; ++i) {
        float sx = (i == 0) ? -1.0f : 1.0f;             // 0 = left (-X), 1 = right (+X)
        std::string sn = sideName[i];

        clav[i]     = s.addBone(("clavicle"  + sn).c_str(), chest,       P(sx * 0.035f, 1.490f, 0.010f));
        upperarm[i] = s.addBone(("upperarm"  + sn).c_str(), clav[i],     P(sx * 0.175f, 1.450f, 0.000f));
        lowerarm[i] = s.addBone(("lowerarm"  + sn).c_str(), upperarm[i], P(sx * 0.175f, 1.170f, 0.000f));
        hand[i]     = s.addBone(("hand"      + sn).c_str(), lowerarm[i], P(sx * 0.175f, 0.920f, 0.000f));
        handEnd[i]  = s.addBone(("hand_end"  + sn).c_str(), hand[i],     P(sx * 0.175f, 0.780f, 0.000f));
    }
    for (int i = 0; i < 2; ++i) {
        float sx = (i == 0) ? -1.0f : 1.0f;
        std::string sn = sideName[i];

        thigh[i] = s.addBone(("thigh" + sn).c_str(), pelvis,   P(sx * 0.095f, 0.930f, 0.000f));
        calf[i]  = s.addBone(("calf"  + sn).c_str(), thigh[i], P(sx * 0.095f, 0.500f, 0.000f));
        foot[i]  = s.addBone(("foot"  + sn).c_str(), calf[i],  P(sx * 0.095f, 0.090f, 0.000f));
        toe[i]   = s.addBone(("toe"   + sn).c_str(), foot[i],  P(sx * 0.095f, 0.025f, 0.135f));
    }

    // Attach sockets go on AFTER the 26 deform bones. A replacement body mesh,
    // a shirt, a haircard set - they keep weighting the same indices the
    // procedural body already uses. The nodes themselves are empty: they exist
    // so an asset can be parented to a stable name later.
    auto sock = [&](const char* name, int parent, const Vec3& world) {
        return s.addBone(name, parent, world, true);
    };
    sockHair       = sock("socket_hair",       head,       P( 0.000f, 1.705f,  0.020f));
    sockHat        = sock("socket_hat",        head,       P( 0.000f, 1.740f,  0.000f));
    sockFace       = sock("socket_face",       head,       P( 0.000f, 1.698f,  0.108f));
    sockEye[0]     = sock("socket_eye_l",      head,       P(-0.030f, 1.700f,  0.103f));
    sockEye[1]     = sock("socket_eye_r",      head,       P( 0.030f, 1.700f,  0.103f));
    sockWeapon[0]  = sock("socket_weapon_l",   hand[0],    P(-0.175f, 0.850f,  0.030f));
    sockWeapon[1]  = sock("socket_weapon_r",   hand[1],    P( 0.175f, 0.850f,  0.030f));
    sockHolster[0] = sock("socket_holster_l",  pelvis,     P(-0.130f, 0.900f,  0.040f));
    sockHolster[1] = sock("socket_holster_r",  pelvis,     P( 0.130f, 0.900f,  0.040f));
    sockBack       = sock("socket_back",       chest,      P( 0.000f, 1.400f, -0.125f));
    sockSling      = sock("socket_sling",      chest,      P( 0.095f, 1.395f, -0.080f));
    sockBelt       = sock("socket_belt",       pelvis,     P( 0.000f, 1.005f,  0.100f));
    sockChestRig   = sock("socket_chest_rig",  chest,      P( 0.000f, 1.400f,  0.125f));
    sockProp[0]    = sock("socket_prop_l",     hand[0],    P(-0.175f, 0.870f,  0.045f));
    sockProp[1]    = sock("socket_prop_r",     hand[1],    P( 0.175f, 0.870f,  0.045f));
    sockShoulder[0]= sock("socket_shoulder_l", clav[0],    P(-0.055f, 1.500f,  0.010f));
    sockShoulder[1]= sock("socket_shoulder_r", clav[1],    P( 0.055f, 1.500f,  0.010f));

    // Support locators after sockets. Empty nodes: they ride a parent so a
    // plant stays under its foot and a look marker stays in front of the face
    // when the spine turns. grasp_l / grasp_r are aliases of the weapon
    // sockets, not extra bones.
    auto loc = [&](const char* name, int parent, const Vec3& world) {
        return s.addBone(name, parent, world, false, true);
    };
    // Sole contact: on the ground (y = 0), between heel and ball, same X as
    // the ankle. Parent is the foot so a planted step carries the marker.
    locPlant[0] = loc("plant_l", foot[0], P(-0.095f, 0.000f, 0.055f));
    locPlant[1] = loc("plant_r", foot[1], P( 0.095f, 0.000f, 0.055f));
    locCom      = loc("com",     pelvis,  P( 0.000f, 0.980f, 0.020f));
    locLook     = loc("look",    head,    P( 0.000f, 1.700f, 0.200f));
    locSit      = loc("sit",     pelvis,  P( 0.000f, 0.900f, -0.070f));
    locPoleKnee[0]  = loc("pole_knee_l",  thigh[0],     P(-0.095f, 0.500f,  0.220f));
    locPoleKnee[1]  = loc("pole_knee_r",  thigh[1],     P( 0.095f, 0.500f,  0.220f));
    locPoleElbow[0] = loc("pole_elbow_l", upperarm[0],  P(-0.175f, 1.170f, -0.180f));
    locPoleElbow[1] = loc("pole_elbow_r", upperarm[1],  P( 0.175f, 1.170f, -0.180f));

    s.finalize();

    thighLen    = s.boneLength(calf[0]);
    calfLen     = s.boneLength(foot[0]);
    legReach    = thighLen + calfLen;
    hipHeight   = s.bindWorldPos[thigh[0]].y;
    ankleHeight = s.bindWorldPos[foot[0]].y;
    hipHalfWidth = std::fabs(s.bindWorldPos[thigh[0]].x);
}

} // namespace pm
