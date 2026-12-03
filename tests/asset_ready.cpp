// =============================================================================
//  asset_ready.cpp - can a future mesh, haircut or weapon bind without the
//                    locomotion / combat code being rewritten?
//
//  The contract: the first 26 human bones keep their names and indices, sockets
//  hang off them under stable socket_* names, slots accept an asset id later,
//  and a foreign skeleton with Mixamo / Cesium / Unreal names remaps onto that
//  palette. Bind-pose retarget must be the identity, or a plugged-in mesh
//  would explode the moment it is skinned.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\asset_ready.cpp
//        src\anim\Skeleton.cpp src\anim\AnimalRig.cpp
//        src\anim\BoneMap.cpp src\anim\Attach.cpp src\anim\Locator.cpp
//        src\anim\Retarget.cpp
//        /Fobuild\tobj\ /Fe:build\asset_ready.exe
// =============================================================================
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include "../src/anim/Skeleton.h"
#include "../src/anim/AnimalRig.h"
#include "../src/anim/BoneMap.h"
#include "../src/anim/Attach.h"
#include "../src/anim/Locator.h"
#include "../src/anim/Retarget.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-56s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-56s %.4f\n", what, got);
}

static float identityError(const Mat4& m) {
    float worst = 0.0f;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            const float want = (i == j) ? 1.0f : 0.0f;
            worst = std::max(worst, std::fabs(m.m[i][j] - want));
        }
    return worst;
}

static const char* kHumanNames[kHumanSkinBoneCount] = {
    "root", "pelvis", "spine_01", "spine_02", "chest", "neck", "head", "head_end",
    "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "hand_end_l",
    "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r", "hand_end_r",
    "thigh_l", "calf_l", "foot_l", "toe_l",
    "thigh_r", "calf_r", "foot_r", "toe_r",
};

static void testDeformIndicesStayPut() {
    std::printf("[deform bones keep their names and indices]\n");
    HumanRig r;
    r.build();
    check(r.skel.skinCount() == kHumanSkinBoneCount, "skin palette is 26",
          (double)r.skel.skinCount());
    check(r.skel.count() > kHumanSkinBoneCount, "sockets were appended",
          (double)r.skel.count());
    int wrong = 0;
    for (int i = 0; i < kHumanSkinBoneCount; ++i) {
        if (r.skel.bones[(size_t)i].name != kHumanNames[i]) ++wrong;
        if (!r.skel.bones[(size_t)i].isDeform()) ++wrong;
        if (r.skel.find(kHumanNames[i]) != i) ++wrong;
    }
    check(wrong == 0, "first 26 names/indices unchanged", (double)wrong);
    check(r.hand[1] == 16 && r.skel.bones[16].name == "hand_r",
          "hand_r is still bone 16", (double)r.hand[1]);
}

static void testSocketsParented() {
    std::printf("[sockets hang off the right parents]\n");
    HumanRig r;
    r.build(1.79f);
    struct Expect { const char* name; const char* parent; };
    const Expect want[] = {
        { "socket_hair",      "head" },
        { "socket_hat",       "head" },
        { "socket_face",      "head" },
        { "socket_weapon_r",  "hand_r" },
        { "socket_weapon_l",  "hand_l" },
        { "socket_holster_r", "pelvis" },
        { "socket_back",      "chest" },
        { "socket_belt",      "pelvis" },
        { "socket_chest_rig", "chest" },
    };
    int missing = 0;
    for (const Expect& e : want) {
        const int b = r.skel.find(e.name);
        if (b < 0) { ++missing; continue; }
        const int p = r.skel.bones[(size_t)b].parent;
        if (p < 0 || r.skel.bones[(size_t)p].name != e.parent) ++missing;
        if (!r.skel.bones[(size_t)b].socket) ++missing;
    }
    check(missing == 0, "named sockets parented correctly", (double)missing);
}

static void testSocketsFollowPose() {
    std::printf("[sockets ride the pose]\n");
    HumanRig r;
    r.build();
    Pose pose;
    pose.init(r.skel);
    pose.computeWorld(r.skel);
    const Vec3 hair0 = pose.worldPos[(size_t)r.sockHair];
    const Vec3 head0 = pose.worldPos[(size_t)r.head];
    const Vec3 d0 = hair0 - head0;

    pose.localRot[(size_t)r.chest] = Quat::rotY(0.6f) * Quat::rotX(-0.4f);
    pose.computeWorld(r.skel);
    const Vec3 hair1 = pose.worldPos[(size_t)r.sockHair];
    const Vec3 head1 = pose.worldPos[(size_t)r.head];
    const Vec3 d1 = hair1 - head1;
    // Parented offset: rotating the chest moves the head, and the hair socket
    // stays the same vector from the head in the head's frame.
    const float keep = std::fabs(length(d1) - length(d0));
    check(keep < 0.001f, "hair socket keeps its bind offset, m", keep);
    check(length(hair1 - hair0) > 0.02f, "and it actually moved with the spine, m",
          length(hair1 - hair0));
}

static void testAssetSlots() {
    std::printf("[slots accept a later asset without renaming bones]\n");
    HumanRig r;
    r.build();
    AssetKit kit;
    kit.bindHuman(r);
    Pose pose;
    pose.init(r.skel);
    pose.computeWorld(r.skel);
    kit.evaluate(pose);

    check(kit.findSocket("socket_weapon_r") >= 0, "weapon socket exists",
          (double)kit.findSocket("socket_weapon_r"));
    check(kit.slot(SlotKind::Hair) && kit.slot(SlotKind::Hair)->asset == AssetKind::Empty,
          "hair starts empty", 1.0);
    check(kit.slot(SlotKind::Body) && kit.slot(SlotKind::Body)->asset == AssetKind::Skinned,
          "body is the skinned default", 1.0);

    const bool ok = kit.attach(SlotKind::Hair, "assets/hair/short.glb", AssetKind::Rigid);
    check(ok && kit.slot(SlotKind::Hair)->assetId == "assets/hair/short.glb",
          "attach writes the id, not a bone index", ok ? 1.0 : 0.0);
    check(r.skel.find("hand_r") == 16, "attaching hair did not shuffle bones",
          (double)r.skel.find("hand_r"));

    kit.detach(SlotKind::Hair);
    check(kit.slot(SlotKind::Hair)->asset == AssetKind::Empty,
          "detach clears the slot", 1.0);

    const Vec3 grip(1.2f, 1.1f, 0.4f);
    const Quat gripR = Quat::rotY(0.3f);
    kit.overrideSocket("socket_weapon_r", grip, gripR);
    const SocketXform* w = kit.slotWorld(SlotKind::WeaponR);
    check(w && length(w->pos - grip) < 1e-5f, "aimed grip overrides weapon_r, m",
          w ? length(w->pos - grip) : 99.0);

    Mat4 mw;
    check(kit.rigidWorld(SlotKind::WeaponR, mw), "rigid world matrix for a slot", 1.0);
}

static void testNameAliases() {
    std::printf("[imported names resolve to engine bones]\n");
    HumanRig r;
    r.build();
    struct Pair { const char* in; const char* out; };
    const Pair pairs[] = {
        { "mixamorig:RightHand", "hand_r" },
        { "mixamorig:LeftUpLeg", "thigh_l" },
        { "Hips", "pelvis" },
        { "spine_03", "chest" },
        { "hand_r", "hand_r" },
        { "Skeleton_arm_joint_R__3_", "hand_r" },
        { "leg_joint_L_1", "thigh_l" },
        { "upper_arm.L", "upperarm_l" },
        { "ball_r", "toe_r" },
    };
    int bad = 0;
    for (const Pair& p : pairs) {
        const int id = findEngineBone(r, p.in);
        if (id < 0 || r.skel.bones[(size_t)id].name != p.out) {
            std::printf("    miss  %s -> %s (got %s)\n", p.in, p.out,
                        id < 0 ? "-" : r.skel.bones[(size_t)id].name.c_str());
            ++bad;
        }
    }
    check(bad == 0, "alias table covers mixamo/unreal/cesium/rigify", (double)bad);

    const std::vector<std::string> cesium = {
        "Skeleton_torso_joint_1", "Skeleton_torso_joint_2", "torso_joint_3",
        "Skeleton_neck_joint_1", "Skeleton_neck_joint_2",
        "Skeleton_arm_joint_R", "Skeleton_arm_joint_R__2_", "Skeleton_arm_joint_R__3_",
        "Skeleton_arm_joint_L__4_", "Skeleton_arm_joint_L__3_", "Skeleton_arm_joint_L__2_",
        "leg_joint_R_1", "leg_joint_R_2", "leg_joint_R_3", "leg_joint_R_5",
        "leg_joint_L_1", "leg_joint_L_2", "leg_joint_L_3", "leg_joint_L_5",
    };
    BoneRemap map = mapJointsToHuman(cesium, r);
    check(map.mapped == 19, "CesiumMan's 19 joints all map", (double)map.mapped);
    BoneRemap unused;
    ForeignSkeleton fake;
    fake.joints.resize(cesium.size());
    for (size_t i = 0; i < cesium.size(); ++i) fake.joints[i].name = cesium[i];
    check(retargetToRig(fake, r, unused), "retargetToRig accepts Cesium names", 1.0);
}

static void testWeightRemap() {
    std::printf("[skin weights remap onto the engine palette]\n");
    HumanRig r;
    r.build();
    const std::vector<std::string> names = { "Hips", "mixamorig:RightHand", "unknown_twist" };
    BoneRemap map = mapJointsToHuman(names, r);
    int parents[3] = { -1, 0, 1 };
    uint8_t bone[4] = { 1, 2, 0, 0 };
    uint8_t weight[4] = { 180, 75, 0, 0 };
    remapJointWeights(bone, weight, map, parents, r.pelvis);
    // Joint 1 is RightHand -> hand_r; joint 2 is unknown and walks to 1.
    check(bone[0] == (uint8_t)r.hand[1] || bone[1] == (uint8_t)r.hand[1],
          "RightHand weight lands on hand_r", (double)bone[0]);
    const int sum = (int)weight[0] + (int)weight[1] + (int)weight[2] + (int)weight[3];
    check(sum == 255, "weights still sum to 255", (double)sum);
}

static void testRetargetBindIsIdentity() {
    std::printf("[retarget of a bind pose is the identity]\n");
    HumanRig r;
    r.build();
    ForeignSkeleton fs = foreignFromHuman(r);
    BoneRemap map;
    check(retargetToRig(fs, r, map), "self-map is a valid human", 1.0);
    check(map.mapped == kHumanSkinBoneCount, "every deform bone mapped",
          (double)map.mapped);

    Pose pose;
    pose.init(r.skel);
    pose.computeWorld(r.skel);
    std::vector<Mat4> pal;
    foreignSkinningMatrices(r, pose, fs, map, pal);
    float worst = 0.0f;
    for (const Mat4& m : pal) worst = std::max(worst, identityError(m));
    check(worst < 1e-4f, "bind retarget |M - I|", worst);

    pose.localRot[(size_t)r.upperarm[1]] = Quat::rotX(-0.8f);
    pose.computeWorld(r.skel);
    foreignSkinningMatrices(r, pose, fs, map, pal);
    const float moved = identityError(pal[(size_t)r.upperarm[1]]);
    check(moved > 0.05f, "a raised arm is no longer the identity", moved);
}

static void testSkinningPaletteIgnoresSockets() {
    std::printf("[skinning palette stays the deform bones]\n");
    HumanRig r;
    r.build();
    Pose pose;
    pose.init(r.skel);
    pose.computeWorld(r.skel);
    std::vector<Mat4> pal;
    pose.skinningMatrices(r.skel, pal);
    check((int)pal.size() == kHumanSkinBoneCount, "palette length",
          (double)pal.size());
}

static void testAnimalSockets() {
    std::printf("[animal sockets]\n");
    AnimalRig a;
    a.build(AnimalProportions{}, 1.0f);
    check(a.skel.find("socket_saddle") == a.sockSaddle && a.sockSaddle >= 0,
          "saddle socket", (double)a.sockSaddle);
    check(a.skel.find("socket_pack") >= 0, "pack socket", 1.0);
    check(a.skel.find("socket_mouth") >= 0, "mouth socket", 1.0);
    const int deform = a.skel.skinCount();
    check(deform >= 24 && deform < a.skel.count(),
          "animal deform count unchanged by sockets", (double)deform);

    AssetKit kit;
    kit.bindAnimal(a);
    Pose pose;
    pose.init(a.skel);
    pose.computeWorld(a.skel);
    kit.evaluate(pose);
    check(kit.slot(SlotKind::Saddle) != nullptr, "saddle slot", 1.0);
    check(kit.attach(SlotKind::Pack, "assets/animals/saddlebag.glb", AssetKind::Rigid),
          "animal pack accepts an asset id", 1.0);
}

static void testHumanLocators() {
    std::printf("[locators sit next to sockets, not in the palette]\n");
    HumanRig r;
    r.build(1.79f);
    check(r.skel.skinCount() == kHumanSkinBoneCount, "locators did not grow the palette",
          (double)r.skel.skinCount());
    check(r.skel.find("plant_l") == r.locPlant[0] && r.locPlant[0] >= 0,
          "plant_l exists", (double)r.locPlant[0]);
    check(r.skel.bones[(size_t)r.locPlant[0]].locator, "plant_l is a locator", 1.0);
    check(!r.skel.bones[(size_t)r.locPlant[0]].socket, "and not a socket", 1.0);

    const int p = r.skel.bones[(size_t)r.locPlant[0]].parent;
    check(p == r.foot[0], "plant_l parented to foot_l", (double)p);

    Pose pose;
    pose.init(r.skel);
    pose.computeWorld(r.skel);
    LocatorSet set;
    set.bindHuman(r);
    set.evaluate(pose);
    const LocatorXform* plant = set.get("plant_l");
    const Vec3& foot = pose.worldPos[(size_t)r.foot[0]];
    check(plant && plant->pos.y < 0.02f && plant->pos.y < foot.y,
          "plant_l is on the ground under the foot",
          plant ? (double)plant->pos.y : 99.0);
    check(set.find("socket_weapon_r") >= 0 && set.find("grasp_r") >= 0,
          "sockets live in the same locator table", 1.0);
    check(set.get("grasp_r") && set.get("socket_weapon_r") &&
          length(set.get("grasp_r")->pos - set.get("socket_weapon_r")->pos) < 1e-5f,
          "grasp_r aliases socket_weapon_r", 1.0);
}

int main() {
    testDeformIndicesStayPut();
    testSocketsParented();
    testSocketsFollowPose();
    testAssetSlots();
    testNameAliases();
    testWeightRemap();
    testRetargetBindIsIdentity();
    testSkinningPaletteIgnoresSockets();
    testAnimalSockets();
    testHumanLocators();

    std::printf("\n%s  %d failed\n", g_fail ? "FAILED" : "ok", g_fail);
    return g_fail ? 1 : 0;
}
