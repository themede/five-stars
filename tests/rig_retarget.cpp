// =============================================================================
//  rig_retarget.cpp - an adult's pose on a child, a child's on an adult.
//
//  Copying rotations is not enough when the proportions differ: the hands leave
//  the hips and the soles leave the floor. transferPose() is asked for what an
//  eye would check: soles where they were over the floor, palms on the same
//  spot of the same part and as deep in the skin of the drawn body, knees bent
//  the same, the same person given back unchanged, there and back again the
//  pose it started from, and a walk that goes through it without a jerk or a
//  sliding foot.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\rig_retarget.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\anim\BodyFit.cpp src\anim\BoneMap.cpp
//        src\anim\Retarget.cpp src\anim\Locomotion.cpp src\game\Character.cpp src\game\Physique.cpp
//        src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\rig_retarget.exe
// =============================================================================
#include <chrono>
#include <cstdio>
#include <string>
#include "rig_poses.h"
#include "../src/anim/Locomotion.h"
#include "../src/anim/RigCheck.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.5f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

struct Worst {
    float v = 0.0f; std::string who;
    void take(float x, const std::string& w) { if (x > v) { v = x; who = w; } }
};
static void check(const Worst& w, float limit, const char* what) {
    check(w.v <= limit, what, w.v);
    if (!w.who.empty()) std::printf("            worst: %s\n", w.who.c_str());
}

static float angleBetween(const Quat& a, const Quat& b) {
    const Quat d = conjugate(a) * b;
    return 2.0f * std::atan2(std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z), std::fabs(d.w)) * RAD2DEG;
}
static float bendOf(const Pose& p, int a, int b, int c) {
    const Vec3 u = p.worldPos[(size_t)b] - p.worldPos[(size_t)a], v = p.worldPos[(size_t)c] - p.worldPos[(size_t)b];
    return std::atan2(length(cross(u, v)), dot(u, v)) * RAD2DEG;
}

// ---------------------------------------------------------------------------
static void testSamePerson() {
    std::printf("[a pose given to the same person is the same pose]\n");
    Worst pos, rot;
    for (const RigPerson& w : { rigPeople()[0], rigPeople()[13] }) {
        HumanRig r; r.build(planFor(w.spec));
        for (const RigPose& q : rigPoses()) {
            const Pose a = q.make(r);
            Pose b; b.init(r.skel);
            transferPose(r, a, r, b);
            Pose c = a;                              // and in place
            transferPose(r, c, r, c);
            for (int i = 0; i < kHumanBoneCount; ++i) {
                const std::string n = std::string(w.name) + ", " + q.name + ", " + r.skel.bones[(size_t)i].name;
                pos.take(length(a.worldPos[(size_t)i] - b.worldPos[(size_t)i]), n);
                pos.take(length(a.worldPos[(size_t)i] - c.worldPos[(size_t)i]), n + " (in place)");
                rot.take(angleBetween(a.worldRot[(size_t)i], b.worldRot[(size_t)i]), n);
            }
        }
    }
    check(pos, 1.0e-4f, "a joint moved by, m");
    check(rot, 0.1f, "a bone turned by, degrees");
}

// Where a point is on a part of a body, as metres of the reference body: how
// far along the bone, and how far off it with the thickness of this person
// taken off.
static Vec3 placeOn(const HumanRig& r, const Pose& p, int bone, const Vec3& at) {
    const Vec3 l = rotate(conjugate(p.worldRot[(size_t)bone]), at - p.worldPos[(size_t)bone]);
    int next = bone + 1;                                // the next bone along is the next row for all of these
    Vec3 mine = r.skel.bones[(size_t)next].bindLocalPos;
    if (bone == r.head) mine = mine * (r.headScale / r.plan.at(BodyZone::Head).y);      // the skull, not the mark in it
    const HumanBone& a = humanBone(bone), &b = humanBone(next);
    const float t = saturate(dot(l, mine) / dot(mine, mine));
    const Vec3 side = l - mine * t;
    const Vec3& f = r.plan.at(zoneOfBone(bone));
    return Vec3(b.x - a.x, b.y - a.y, b.z - a.z) * t + Vec3(side.x / f.x, side.y / std::min(f.x, f.z), side.z / f.z);
}

// ---------------------------------------------------------------------------
//  Everybody gets everybody's pose: an adult's on the row, and each of the row
//  on the adult.
static void testContacts(const RigBody& body, bool verbose) {
    std::printf("[soles and palms, an adult's pose on the row and the row's on an adult]\n");
    HumanRig man; man.build(planFor(rigPeople()[13].spec));
    HumanRig hero; hero.build(1.79f);                   // the one the game's poses are made on

    Worst sole, spot, skin, knee, floorPalm, meet, deepest;
    for (const RigPerson& w : rigPeople()) {
        HumanRig other; other.build(planFor(w.spec));
        for (int way = 0; way < 4; ++way) {
            const bool back = way & 1;
            const HumanRig& adult = way < 2 ? man : hero;
            const HumanRig& from = back ? other : adult;
            const HumanRig& to = back ? adult : other;
            for (const RigPose& q : rigPoses()) {
                const std::string n = std::string(q.name) + (way < 2 ? "" : ", the hero's") + (back ? ", from " : ", on ") + w.name;
                const Pose a = q.make(from);
                Pose b; b.init(to.skel);
                transferPose(from, a, to, b);

                for (int i = 0; i < 2; ++i) {
                    if (q.feet) sole.take(std::fabs(soleHeight(to, b, i) - soleHeight(from, a, i)), n);
                    else sole.take(std::max(0.0f, -soleHeight(to, b, i) + std::min(0.0f, soleHeight(from, a, i))), n);
                    if (q.feet) knee.take(std::fabs(bendOf(a, from.thigh[i], from.calf[i], from.foot[i]) -
                                                    bendOf(b, to.thigh[i], to.calf[i], to.foot[i])), n);
                }
                for (int i = 0; i < 2; ++i) {
                    const int t = q.touches(from, i);
                    const Vec3 pa = palmOf(from, a, i), pb = palmOf(to, b, i);
                    if (t >= 0) {
                        const Vec3 na = placeOn(from, a, t, pa), nb = placeOn(to, b, t, pb);
                        spot.take(length(na - nb), n);
                        if (verbose) std::printf("      %-34s side %d off %.1f mm\n", n.c_str(), i, length(na - nb) * 1000.0f);
                    } else if (t == -2) {
                        meet.take(std::fabs(length(palmOf(to, b, 0) - palmOf(to, b, 1)) / to.handScale -
                                            length(palmOf(from, a, 0) - palmOf(from, a, 1)) / from.handScale), n);
                    } else if (t == -3) {
                        floorPalm.take(std::fabs(pb.y / to.handScale - pa.y / from.handScale), n);
                    }
                }
                // Nothing of the body in the floor that was not.
                float low = 0.0f, lowWas = 0.0f;
                for (int i = 1; i < kHumanSkinBoneCount; ++i) {
                    low = std::min(low, b.worldPos[(size_t)i].y); lowWas = std::min(lowWas, a.worldPos[(size_t)i].y);
                }
                deepest.take(lowWas - low, n);
            }
        }
    }
    check(sole, 1.0e-4f, "a sole off its height over the floor, m");
    check(knee, 2.0f, "a knee bent differently, degrees");
    check(spot, 0.010f, "a palm off its spot on the body, m at adult size");
    check(meet, 0.010f, "clapping hands further apart, m at adult size");
    check(floorPalm, 0.010f, "a palm on the floor off its height, m at adult size");
    check(deepest, 1.0e-3f, "a joint deeper in the floor than it was, m");

    // The same palms against the skin that is drawn.
    for (size_t k : { size_t(0), size_t(1), size_t(2), size_t(4), size_t(5), size_t(7), size_t(12), size_t(18) }) {
        HumanRig kid; kid.build(planFor(rigPeople()[k].spec));
        for (const RigPose& q : rigPoses()) {
            if (q.touches(man, 1) < 0) continue;
            const Pose a = q.make(man);
            Pose b; b.init(kid.skel);
            transferPose(man, a, kid, b);
            static std::vector<RigSkin> mans;                   // the man's are the same for everybody
            const size_t pose = (size_t)(&q - rigPoses().data());
            if (mans.size() < rigPoses().size()) mans.resize(rigPoses().size());
            if (mans[pose].p.empty()) mans[pose] = body.on(man, a);
            const RigSkin& sa = mans[pose];
            const RigSkin sb = body.on(kid, b);
            for (int i = 0; i < 2; ++i) {
                const int t = q.touches(man, i);
                if (t < 0) continue;
                const auto notThisArm = [&](int bone) { return bone < man.clav[i] || bone > man.handEnd[i]; };
                const float da = sa.distance(palmOf(man, a, i), notThisArm), db = sb.distance(palmOf(kid, b, i), notThisArm);
                std::printf("      %-16s %s %-7s palm to skin: man %+6.1f mm, child %+6.1f mm\n", q.name, i ? "r" : "l",
                            rigPeople()[k].name, da * 1000.0f, db * 1000.0f);
                skin.take(std::fabs(db / kid.handScale - da / man.handScale), std::string(q.name) + ", " + rigPeople()[k].name);
            }
        }
    }
    check(skin, 0.015f, "a palm deeper in or further off the skin, m at adult size");
}

static void testThereAndBack() {
    std::printf("[there and back]\n");
    HumanRig man; man.build(planFor(rigPeople()[13].spec));
    Worst w, plain;
    for (size_t k = 0; k < rigPeople().size(); ++k) {
        HumanRig kid; kid.build(planFor(rigPeople()[k].spec));
        for (const RigPose& q : rigPoses()) {
            const Pose a = q.make(man);
            Pose b, c; b.init(kid.skel); c.init(man.skel);
            transferPose(man, a, kid, b);
            transferPose(kid, b, man, c);
            // Arms too short for the knees bend the back, and the way back does
            // not know that they did.
            if (angleBetween(a.localRot[(size_t)man.spine1], b.localRot[(size_t)kid.spine1]) > 0.1f) continue;
            // On the floor a palm or a heel comes down where the limb of that
            // body has it, so of a crawler only the trunk is asked for.
            for (int i = 0; i < (q.feet ? kHumanSkinBoneCount : man.clav[0]); ++i)
                w.take(length(a.worldPos[(size_t)i] - c.worldPos[(size_t)i]),
                       std::string(q.name) + ", " + rigPeople()[k].name + ", " + man.skel.bones[(size_t)i].name);
        }
    }
    check(w, 0.030f, "a joint not back where it was, m");
}

// ---------------------------------------------------------------------------
//  A real walk of the engine, frame by frame.
static void testWalk() {
    std::printf("[a walking adult's gait on a child]\n");
    HumanRig man; man.build();
    Character ctrl; Locomotion loco; Pose pose;
    ctrl.init(Vec3(0, 0, 0), 0.0f);
    ctrl.applyPhysique(makePhysique(man.height, 0.0f));
    loco.init(&man); loco.reset(ctrl.state()); pose.init(man.skel);

    const size_t who[3] = { 0, 2, 5 };
    HumanRig kid[3]; Pose kp[3];
    Vec3 was[3][2][kHumanSkinBoneCount], wasMan[2][kHumanSkinBoneCount], anchor[3][2];
    bool stood[3][2] = {};
    Vec3 anchorMan[2]; bool stoodMan[2] = {};
    Worst jerk, slide, under; float jerkMan = 0.0f, slideMan = 0.0f;
    for (int i = 0; i < 3; ++i) { kid[i].build(planFor(rigPeople()[who[i]].spec)); kp[i].init(kid[i].skel); }

    const float dt = 1.0f / 120.0f;
    for (int f = 0; f < 1500; ++f) {
        ctrl.update(Vec3(f > 700 ? 0.6f : 0.0f, 0, f < 1200 ? 1.0f : 0.0f), f > 900 ? 2 : 1, dt);
        loco.update(ctrl.state(), dt, pose);
        pose.computeWorld(man.skel);
        float jerkNow = 0.0f;
        for (int b = 0; b < kHumanSkinBoneCount; ++b) {
            const Vec3 now = pose.worldPos[(size_t)b];
            jerkNow = std::max(jerkNow, length(now - wasMan[0][b] * 2.0f + wasMan[1][b]));
            wasMan[1][b] = wasMan[0][b]; wasMan[0][b] = now;
        }
        if (f > 250) jerkMan = std::max(jerkMan, jerkNow);
        const auto flatOn = [&](int s) {
            return !loco.legDebug(s).swinging && std::fabs(pose.worldPos[(size_t)man.foot[s]].y - man.ankleHeight) < 0.002f;
        };
        for (int s = 0; s < 2; ++s) {
            const Vec3 a = pose.worldPos[(size_t)man.foot[s]];
            if (flatOn(s) && !stoodMan[s]) anchorMan[s] = a;
            if (flatOn(s) && f > 250) slideMan = std::max(slideMan, lengthXZ(a - anchorMan[s]));
            stoodMan[s] = flatOn(s);
        }
        for (int i = 0; i < 3; ++i) {
            const float leg = kid[i].legReach / man.legReach;
            transferPose(man, pose, kid[i], kp[i]);
            // The child covers the ground its own legs cover.
            const Vec3 root = kp[i].localPos[(size_t)kid[i].root];
            kp[i].localPos[(size_t)kid[i].root] = Vec3(root.x * leg, root.y, root.z * leg);
            kp[i].computeWorld(kid[i].skel);
            for (int b = 0; b < kHumanSkinBoneCount; ++b) {
                const Vec3 now = kp[i].worldPos[(size_t)b];
                if (f > 250) jerk.take(length(now - was[i][0][b] * 2.0f + was[i][1][b]) - jerkNow,
                                       std::string(rigPeople()[who[i]].name) + ", " + man.skel.bones[(size_t)b].name + ", frame " + std::to_string(f));
                was[i][1][b] = was[i][0][b]; was[i][0][b] = now;
            }
            for (int s = 0; s < 2; ++s) {
                under.take(-soleHeight(kid[i], kp[i], s) + std::min(0.0f, soleHeight(man, pose, s)), rigPeople()[who[i]].name);
                const Vec3 a = kp[i].worldPos[(size_t)kid[i].foot[s]];
                const bool flat = flatOn(s);
                if (flat && !stood[i][s]) anchor[i][s] = a;
                if (flat && f > 250) slide.take(lengthXZ(a - anchor[i][s]), std::string(rigPeople()[who[i]].name) + ", frame " + std::to_string(f));
                stood[i][s] = flat;
            }
        }
    }
    std::printf("      the adult's own: jerkiest joint %.2f mm a frame a frame, a standing foot slides %.1f mm\n",
                jerkMan * 1000.0f, slideMan * 1000.0f);
    check(jerk, 0.001f, "a joint of the child jerks more than any of the adult's, m a frame a frame");
    check(slide, slideMan + 0.001f, "a standing foot slides by, m");
    check(under, 1.0e-3f, "a sole deeper in the floor than the adult's, m");
}

static void testSpeed() {
    HumanRig man, kid; man.build(); kid.build(planFor(rigPeople()[2].spec));
    const Pose a = rigPoses()[4].make(man);
    Pose b; b.init(kid.skel);
    double best = 1.0e9;
    for (int k = 0; k < 7; ++k) {
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 2000; ++i) transferPose(man, a, kid, b);
        best = std::min(best, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 2000);
    }
    check(best < 20.0, "one transfer, us", best);
}

int main(int argc, char** argv) {
    const RigBody body;
    testSamePerson();
    testContacts(body, argc > 1 && std::string(argv[1]) == "-v");
    testThereAndBack();
    testWalk();
    testSpeed();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
