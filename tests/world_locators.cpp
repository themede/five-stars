// =============================================================================
//  world_locators.cpp - named support points on animals, crowd, weapons and
//                       leaning posts. Hero and car locators are owned elsewhere.
//
//  Build (from the repo root, VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\world_locators.cpp
//          src\anim\Locator.cpp src\anim\AnimalRig.cpp src\anim\Skeleton.cpp
//          src\anim\Attach.cpp
//          src\weapon\WeaponLocators.cpp src\weapon\WeaponSpecs.cpp
//          src\damage\BreakableLocators.cpp
//          /Fobuild\tobj\ /Fe:build\world_locators.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstring>
#include <algorithm>
#include "../src/anim/Locator.h"
#include "../src/anim/AnimalLocators.h"
#include "../src/anim/AnimalRig.h"
#include "../src/anim/Attach.h"
#include "../src/game/CrowdLocators.h"
#include "../src/weapon/WeaponLocators.h"
#include "../src/damage/BreakableLocators.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-56s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-56s %.4f\n", what, got);
}

static float xzDist(const Vec3& a, const Vec3& b) {
    return lengthXZ(a - b);
}

static const char* kDogDeform[] = {
    "root", "pelvis", "loin", "chest", "withers"
};

// ---------------------------------------------------------------------------
static void testAnimalLocators() {
    std::printf("[animals: plants, look, com, sockets]\n");
    AnimalRig dog;
    dog.build(AnimalProportions{}, 1.0f);

    check(dog.skel.skinCount() < dog.skel.count(),
          "animal locators sit after the deform chain",
          (double)dog.skel.skinCount());
    int wrong = 0;
    for (int i = 0; i < 5; ++i)
        if (dog.skel.bones[(size_t)i].name != kDogDeform[i] || !dog.skel.bones[(size_t)i].isDeform())
            ++wrong;
    check(wrong == 0, "first five deform names unchanged", (double)wrong);

    check(dog.sockPlant[LegFL] >= 0 && dog.skel.bones[(size_t)dog.sockPlant[LegFL]].locator,
          "plant_fl is a locator bone", (double)dog.sockPlant[LegFL]);
    check(dog.skel.find("look") == dog.sockLook && dog.sockLook >= 0,
          "look locator", (double)dog.sockLook);
    check(dog.skel.find("com") == dog.sockCom && dog.sockCom >= 0,
          "com locator", (double)dog.sockCom);
    check(dog.skel.find("socket_saddle") == dog.sockSaddle,
          "saddle still present", (double)dog.sockSaddle);

    Pose pose;
    pose.init(dog.skel);
    pose.computeWorld(dog.skel);

    LocatorSet set;
    bindAnimalLocators(set, dog);
    evaluateAnimalLocators(set, pose);

    const char* must[] = {
        "plant_fl", "plant_fr", "plant_hl", "plant_hr",
        "look", "com",
        "socket_saddle", "socket_rider", "socket_pack",
        "socket_harness", "socket_mouth"
    };
    int missing = 0;
    for (const char* n : must)
        if (!set.get(n) || !set.get(n)->valid) ++missing;
    check(missing == 0, "dog locator names all present", (double)missing);

    const LocatorXform* fl = set.get("plant_fl");
    const int toe = dog.contactBone(LegFL);
    check(fl && std::fabs(fl->pos.y) < 0.02f, "front-left plant on the ground",
          fl ? fl->pos.y : 99.0);
    check(fl && toe >= 0 && xzDist(fl->pos, dog.skel.bindWorldPos[toe]) < 0.08f,
          "front-left plant under the contact bone",
          fl && toe >= 0 ? xzDist(fl->pos, dog.skel.bindWorldPos[toe]) : 99.0);

    const LocatorXform* look = set.get("look");
    const LocatorXform* com  = set.get("com");
    check(look && look->pos.y > dog.skel.bindWorldPos[dog.chest].y,
          "look sits up on the head", look ? look->pos.y : 0.0);
    check(look && xzDist(look->pos, dog.skel.bindWorldPos[dog.nose]) <
                 xzDist(look->pos, dog.skel.bindWorldPos[dog.pelvis]),
          "look is nearer the muzzle than the hip",
          look ? xzDist(look->pos, dog.skel.bindWorldPos[dog.nose]) : 99.0);
    check(com && com->pos.y > 0.05f && com->pos.y < dog.shoulderHeight,
          "COM is inside the trunk", com ? com->pos.y : 0.0);

    Mat4 m;
    check(set.worldMatrix("plant_fl", m) &&
          std::fabs(m.m[3][0] - fl->pos.x) < 1e-5f &&
          std::fabs(m.m[3][1] - fl->pos.y) < 1e-5f,
          "world matrix translation matches pos", m.m[3][1]);

    const float z0 = fl->pos.z;
    const int parent = dog.skel.bones[(size_t)dog.sockPlant[LegFL]].parent;
    pose.localPos[(size_t)parent].z += 0.20f;
    pose.computeWorld(dog.skel);
    evaluateAnimalLocators(set, pose);
    const LocatorXform* fl2 = set.get("plant_fl");
    check(fl2 && fl2->pos.z > z0 + 0.10f,
          "plant follows the posed contact bone",
          fl2 ? fl2->pos.z - z0 : 0.0);

    std::printf("[animals: winged skips front plants, grows wingtips]\n");
    AnimalProportions wing;
    wing.winged = true;
    wing.wingSpan = 0.65f;
    wing.wingChord = 0.12f;
    AnimalRig bird;
    bird.build(wing, 1.0f);
    LocatorSet birdSet;
    bindAnimalLocators(birdSet, bird);
    Pose birdPose;
    birdPose.init(bird.skel);
    birdPose.computeWorld(bird.skel);
    evaluateAnimalLocators(birdSet, birdPose);
    check(bird.sockPlant[LegFL] < 0 && bird.sockPlant[LegFR] < 0,
          "pigeon has no front plants", (double)bird.sockPlant[LegFL]);
    check(birdSet.get("plant_hl") && birdSet.get("plant_hl")->valid,
          "pigeon still plants the hind feet", 1.0);
    check(birdSet.get("wingtip_l") && birdSet.get("wingtip_l")->valid,
          "pigeon wingtip_l", 1.0);
    check(bird.skel.find("socket_saddle") >= 0, "pigeon still has attach sockets", 1.0);
}

// ---------------------------------------------------------------------------
static void testCrowdLocators() {
    std::printf("[crowd: shared human LocatorSet]\n");
    HumanRig rig;
    rig.build(1.79f);
    const int skin = rig.skel.skinCount();

    LocatorSet set;
    fillCrowdLocators(set, rig);
    Pose pose;
    pose.init(rig.skel);
    pose.computeWorld(rig.skel);
    evaluateCrowdLocators(set, pose);

    check(rig.skel.skinCount() == skin, "crowd fill does not add human bones",
          (double)rig.skel.skinCount());

    const char* must[] = {
        "plant_l", "plant_r", "look", "com", "sit", "grasp_l", "grasp_r",
        "socket_weapon_r", "socket_hair"
    };
    int missing = 0;
    for (const char* n : must)
        if (!set.get(n) || !set.get(n)->valid) ++missing;
    check(missing == 0, "crowd locator names all present", (double)missing);

    const LocatorXform* pl = set.get("plant_l");
    const LocatorXform* pr = set.get("plant_r");
    check(pl && std::fabs(pl->pos.y) < 0.04f, "crowd plant_l on the ground",
          pl ? pl->pos.y : 99.0);
    check(pr && std::fabs(pr->pos.y) < 0.04f, "crowd plant_r on the ground",
          pr ? pr->pos.y : 99.0);
    check(pl && pr && pl->pos.x < 0.0f && pr->pos.x > 0.0f,
          "plants sit left and right", pl && pr ? pr->pos.x - pl->pos.x : 0.0);
    check(pl && xzDist(pl->pos, rig.skel.bindWorldPos[rig.foot[0]]) < 0.20f,
          "plant_l under the left foot",
          pl ? xzDist(pl->pos, rig.skel.bindWorldPos[rig.foot[0]]) : 99.0);

    const LocatorXform* look = set.get("look");
    check(look && look->pos.y > 1.50f, "crowd look is at the head",
          look ? look->pos.y : 0.0);
    const LocatorXform* com = set.get("com");
    check(com && com->pos.y > 0.80f && com->pos.y < 1.20f,
          "crowd COM at the pelvis", com ? com->pos.y : 0.0);
}

// ---------------------------------------------------------------------------
static void testWeaponLocators() {
    std::printf("[weapons: muzzle, breech, optic, mag, eject, grip]\n");
    const WeaponSpec rifle = makeAssaultRifle();
    WeaponLocatorTable set;
    fillWeaponLocators(set, rifle);
    check(set.count() == kWeaponLocatorCount, "seven weapon locators",
          (double)set.count());

    WeaponPose pose;
    pose.pos = Vec3(2.0f, 1.0f, 4.0f);
    pose.rot = Quat::identity();
    evaluateWeaponLocators(set, pose);

    int missing = 0;
    for (int i = 0; i < kWeaponLocatorCount; ++i)
        if (!set.get(kWeaponLocatorNames[i]) || !set.get(kWeaponLocatorNames[i])->valid)
            ++missing;
    check(missing == 0, "weapon names all present", (double)missing);

    const LocatorXform* muz = set.get("muzzle");
    const LocatorXform* grip = set.get("grip");
    const LocatorXform* breech = set.get("breech");
    const LocatorXform* mag = set.get("mag");
    check(muz && std::fabs((muz->pos - pose.pos - rifle.muzzleOffset).x) < 1e-5f &&
          std::fabs((muz->pos - pose.pos - rifle.muzzleOffset).z) < 1e-5f,
          "muzzle = pose + spec offset", muz ? muz->pos.z : 0.0);
    check(muz && grip && muz->pos.z > grip->pos.z,
          "muzzle is forward of the grip",
          muz && grip ? muz->pos.z - grip->pos.z : 0.0);
    check(breech && grip && muz &&
          breech->pos.z > grip->pos.z && breech->pos.z < muz->pos.z,
          "breech sits on the bore between grip and muzzle",
          breech ? breech->pos.z : 0.0);
    check(mag && mag->pos.y < grip->pos.y,
          "mag hangs under the receiver",
          mag && grip ? mag->pos.y - grip->pos.y : 0.0);

    pose.rot = Quat::rotY(HALF_PI);
    evaluateWeaponLocators(set, pose);
    const LocatorXform* muz2 = set.get("muzzle");
    const Vec3 want = pose.pos + rotate(pose.rot, rifle.muzzleOffset);
    check(muz2 && length(muz2->pos - want) < 1e-4f,
          "muzzle follows a rotated weapon pose",
          muz2 ? length(muz2->pos - want) : 99.0);
}

// ---------------------------------------------------------------------------
static void testBreakableLocators() {
    std::printf("[breakable posts: plant, top, com follow the lean]\n");
    Breakable b;
    b.spec.center = Vec3(3.0f, 0.6f, -1.0f);
    b.spec.half   = Vec3(0.06f, 0.6f, 0.06f);
    b.lean = 0.0f;
    b.leanAxis = Vec3(1, 0, 0);

    BreakableLocatorTable set;
    evaluateBreakableLocators(set, b);

    const LocatorXform* plant = set.get("plant");
    const LocatorXform* top   = set.get("top");
    const LocatorXform* com   = set.get("com");
    check(plant && length(plant->pos - (b.spec.center - Vec3(0, b.spec.half.y, 0))) < 1e-5f,
          "plant is the base", plant ? plant->pos.y : 99.0);
    check(top && std::fabs(top->pos.y - (b.spec.center.y + b.spec.half.y)) < 1e-5f,
          "top is the crown", top ? top->pos.y : 0.0);
    check(com && std::fabs(com->pos.y - b.spec.center.y) < 1e-5f,
          "COM is the mid-post", com ? com->pos.y : 0.0);

    const float topY = top->pos.y;
    const float plantY = plant->pos.y;
    b.lean = 0.40f;
    evaluateBreakableLocators(set, b);
    check(set.get("top") && set.get("top")->pos.y < topY - 0.02f,
          "a leaned top drops", topY - set.get("top")->pos.y);
    check(set.get("plant") && std::fabs(set.get("plant")->pos.y - plantY) < 1e-5f,
          "the base stays put while it leans", set.get("plant")->pos.y);
}

int main() {
    testAnimalLocators();
    testCrowdLocators();
    testWeaponLocators();
    testBreakableLocators();
    std::printf("\n%s  %d failed\n", g_fail ? "FAILED" : "ok", g_fail);
    return g_fail ? 1 : 0;
}
