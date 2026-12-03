// =============================================================================
//  locators.cpp - named support points on the human, not extra deform bones.
//
//  Sockets stay the attach layer. Locators are the rigger markers: plants under
//  the feet, a COM / sit pair on the pelvis, a look aim on the head, IK poles,
//  and grasp_* as aliases of the weapon sockets. One LocatorSet lists them all.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\locators.cpp
//        src\anim\Skeleton.cpp src\anim\AnimalRig.cpp
//        src\anim\Attach.cpp src\anim\Locator.cpp
//        /Fobuild\tobj\ /Fe:build\locators.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstring>
#include "../src/anim/Skeleton.h"
#include "../src/anim/Attach.h"
#include "../src/anim/Locator.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-56s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-56s %.4f\n", what, got);
}

static const char* kLocatorNames[] = {
    "plant_l", "plant_r",
    "grasp_l", "grasp_r",
    "com", "look", "sit",
    "pole_knee_l", "pole_knee_r",
    "pole_elbow_l", "pole_elbow_r",
};

static const char* kSocketInTable[] = {
    "socket_hair", "socket_hat", "socket_face",
    "socket_weapon_l", "socket_weapon_r",
    "socket_holster_l", "socket_holster_r",
    "socket_back", "socket_belt", "socket_chest_rig",
};

static void testNamesAndParents() {
    std::printf("[locator names and parents]\n");
    HumanRig r;
    r.build(1.79f);
    check(r.skel.skinCount() == kHumanSkinBoneCount, "skin palette still 26",
          (double)r.skel.skinCount());
    check(r.skel.find("hand_r") == 16, "hand_r still bone 16",
          (double)r.skel.find("hand_r"));

    struct Expect { const char* name; const char* parent; bool locator; };
    const Expect want[] = {
        { "plant_l",      "foot_l",     true },
        { "plant_r",      "foot_r",     true },
        { "com",          "pelvis",     true },
        { "look",         "head",       true },
        { "sit",          "pelvis",     true },
        { "pole_knee_l",  "thigh_l",    true },
        { "pole_knee_r",  "thigh_r",    true },
        { "pole_elbow_l", "upperarm_l", true },
        { "pole_elbow_r", "upperarm_r", true },
    };
    int missing = 0;
    for (const Expect& e : want) {
        const int b = r.skel.find(e.name);
        if (b < 0) { ++missing; continue; }
        const Bone& bone = r.skel.bones[(size_t)b];
        const int p = bone.parent;
        if (p < 0 || r.skel.bones[(size_t)p].name != e.parent) ++missing;
        if (bone.locator != e.locator) ++missing;
        if (bone.socket || bone.isDeform()) ++missing;
        if (b < kHumanSkinBoneCount) ++missing;
    }
    check(missing == 0, "locator bones parented and flagged", (double)missing);

    LocatorSet set;
    set.bindHuman(r);
    int missTab = 0;
    for (const char* n : kLocatorNames)
        if (set.find(n) < 0) ++missTab;
    for (const char* n : kSocketInTable)
        if (set.find(n) < 0) ++missTab;
    check(missTab == 0, "LocatorSet lists sockets + locators + grasp",
          (double)missTab);

    check(set.locs[(size_t)set.find("grasp_r")].bone == r.sockWeapon[1],
          "grasp_r is the weapon_r socket bone",
          (double)set.locs[(size_t)set.find("grasp_r")].bone);
    check(set.locs[(size_t)set.find("grasp_l")].kind == LocatorKind::Grasp,
          "grasp_l kind is Grasp", 1.0);
    check(set.locs[(size_t)set.find("plant_l")].kind == LocatorKind::Plant,
          "plant_l kind is Plant", 1.0);
}

static void testPlantsSitUnderFeet() {
    std::printf("[plant points sit under the feet]\n");
    HumanRig r;
    r.build(1.79f);
    Pose pose;
    pose.init(r.skel);
    pose.computeWorld(r.skel);
    LocatorSet set;
    set.bindHuman(r);
    set.evaluate(pose);

    int bad = 0;
    for (int i = 0; i < 2; ++i) {
        const char* name = (i == 0) ? "plant_l" : "plant_r";
        const LocatorXform* x = set.get(name);
        if (!x || !x->valid) { ++bad; continue; }
        const Vec3& foot = pose.worldPos[(size_t)r.foot[i]];
        const Vec3& toe  = pose.worldPos[(size_t)r.toe[i]];
        // On the ground, same side as the ankle, between heel and ball.
        if (x->pos.y > 0.02f) ++bad;
        if (std::fabs(x->pos.x - foot.x) > 0.02f) ++bad;
        if (x->pos.z < foot.z - 0.02f || x->pos.z > toe.z + 0.02f) ++bad;
        if (x->pos.y > foot.y - 0.04f) ++bad;
    }
    check(bad == 0, "plants on the ground under each foot", (double)bad);

    const LocatorXform* com = set.get("com");
    check(com && std::fabs(com->pos.y - pose.worldPos[(size_t)r.pelvis].y) < 0.05f,
          "com sits at the pelvis", com ? (double)com->pos.y : -1.0);
    const LocatorXform* look = set.get("look");
    check(look && look->pos.z > pose.worldPos[(size_t)r.head].z + 0.05f,
          "look is in front of the head", look ? (double)look->pos.z : -1.0);
    const LocatorXform* sit = set.get("sit");
    check(sit && sit->pos.z < pose.worldPos[(size_t)r.pelvis].z,
          "sit is behind the pelvis", sit ? (double)sit->pos.z : 1.0);
}

static void testQueryAndOverride() {
    std::printf("[query, matrices, kit override]\n");
    HumanRig r;
    r.build();
    Pose pose;
    pose.init(r.skel);
    pose.computeWorld(r.skel);

    AssetKit kit;
    kit.bindHuman(r);
    kit.evaluate(pose);

    LocatorSet set;
    set.bindHuman(r);
    set.evaluate(pose, &kit);

    const LocatorXform* g0 = set.get("grasp_r");
    const LocatorXform* w0 = set.get("socket_weapon_r");
    check(g0 && w0 && length(g0->pos - w0->pos) < 1e-5f,
          "grasp_r matches socket_weapon_r",
          (g0 && w0) ? (double)length(g0->pos - w0->pos) : 99.0);

    Mat4 m;
    check(set.worldMatrix("plant_l", m), "world matrix for plant_l", 1.0);
    check(std::fabs(m.m[3][0] - set.get("plant_l")->pos.x) < 1e-5f,
          "matrix translation is the locator pos", (double)m.m[3][0]);

    const Vec3 grip(1.2f, 1.1f, 0.4f);
    const Quat gripR = Quat::rotY(0.3f);
    kit.overrideSocket("socket_weapon_r", grip, gripR);
    set.evaluate(pose, &kit);
    const LocatorXform* g1 = set.get("grasp_r");
    check(g1 && length(g1->pos - grip) < 1e-5f,
          "aimed grip reaches grasp_r through the kit",
          g1 ? (double)length(g1->pos - grip) : 99.0);
}

static void testFollowPose() {
    std::printf("[locators ride the pose]\n");
    HumanRig r;
    r.build();
    Pose pose;
    pose.init(r.skel);
    pose.computeWorld(r.skel);
    LocatorSet set;
    set.bindHuman(r);
    set.evaluate(pose);
    const Vec3 look0 = set.get("look")->pos;
    const Vec3 head0 = pose.worldPos[(size_t)r.head];
    const float d0 = length(look0 - head0);

    pose.localRot[(size_t)r.chest] = Quat::rotY(0.6f) * Quat::rotX(-0.4f);
    pose.computeWorld(r.skel);
    set.evaluate(pose);
    const Vec3 look1 = set.get("look")->pos;
    const Vec3 head1 = pose.worldPos[(size_t)r.head];
    check(std::fabs(length(look1 - head1) - d0) < 0.001f,
          "look keeps its bind offset, m", std::fabs(length(look1 - head1) - d0));
    check(length(look1 - look0) > 0.02f, "and it moved with the spine, m",
          length(look1 - look0));
}

int main() {
    testNamesAndParents();
    testPlantsSitUnderFeet();
    testQueryAndOverride();
    testFollowPose();

    std::printf("\n%s  %d failed\n", g_fail ? "FAILED" : "ok", g_fail);
    return g_fail ? 1 : 0;
}
