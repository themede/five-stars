// =============================================================================
//  rig_morph.cpp - a person changes size while somebody is looking.
//
//  What a slider of the stature must not do is jump. So, step by step: every
//  rig on the way is a sound person; bones keep their rotations; a standing
//  foot stays where it is and its sole on the floor; the hips go up with the
//  legs; no joint moves more in a frame than the body grew in it, plus a
//  millimetre; and a slider dragged back and forth is as smooth as a clean run.
//  Then the same under a real walk, where the pose is written afresh each frame
//  and only the rig changes, and the price: no allocations, a few microseconds.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\rig_morph.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\anim\BodyFit.cpp src\anim\BoneMap.cpp
//        src\anim\Retarget.cpp src\anim\RigMorph.cpp src\anim\Locomotion.cpp
//        src\game\Character.cpp src\game\Physique.cpp src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\rig_morph.exe
// =============================================================================
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <string>
#include "rig_poses.h"
#include "../src/anim/Locomotion.h"
#include "../src/anim/RigCheck.h"
#include "../src/anim/RigMorph.h"

using namespace pm;

static long g_allocs = 0;
void* operator new(size_t n) { ++g_allocs; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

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
static BodyPlan planOf(float age, float height = 0.0f, float female = 0.0f) {
    BodySpec s; s.age = age; s.height = height; s.female = female;
    return planFor(s);
}

// How far growth alone may carry a joint of a body that stands on the floor:
// what the leg gained, and every bone from the hips to it.
static float grown(const HumanRig& a, const HumanRig& b, int joint) {
    float g = 0.0f;
    const auto gained = [&](int i) { return length(a.skel.bones[(size_t)i].bindLocalPos - b.skel.bones[(size_t)i].bindLocalPos); };
    for (int i = joint; i > a.pelvis; i = a.skel.bones[(size_t)i].parent) g += gained(i);
    for (int i : { a.thigh[0], a.calf[0], a.foot[0] }) g += gained(i);
    return g + std::fabs(a.ankleHeight - b.ankleHeight) + std::fabs(a.plan.ballZ - b.plan.ballZ);
}

struct Change { const char* name; BodyPlan from, to; float seconds; };
static std::vector<Change> changes() {
    HumanRig soldier; soldier.build(1.82f);
    return {
        { "2 to 30 years", planOf(2), planOf(30, 1.76f), 2.0f },
        { "30 back to 2", planOf(30, 1.76f), planOf(2), 2.0f },
        { "adult 1.50 to 2.05", planOf(30, 1.50f, 1), planOf(30, 2.05f), 0.5f },
        { "man to woman", planOf(30, 1.76f), planOf(30, 1.63f, 1), 0.5f },
        { "child of 6 to the soldier's rig", planOf(6), soldier.plan, 1.0f },
        { "at once", planOf(10), planOf(30, 1.90f), 0.0f },
    };
}

// ---------------------------------------------------------------------------
static void testHeldPoses() {
    std::printf("[a pose that is held while the body changes]\n");
    Worst sole, foot, turn, jump, second, hipsOff, knee, unsound; int steps = 0;
    for (const Change& c : changes())
        for (const RigPose& q : rigPoses())
            for (float hz : { 30.0f, 60.0f, 144.0f }) {
                HumanRig r; r.build(c.from);
                Pose p = q.make(r);
                // The pose somewhere in the world, turned, on a floor that is not zero.
                const float floorY = 2.0f;
                p.localPos[(size_t)r.root] = Vec3(100.0f, floorY + p.localPos[(size_t)r.root].y, -40.0f);
                p.localRot[(size_t)r.root] = Quat::rotY(0.7f) * p.localRot[(size_t)r.root];
                p.computeWorld(r.skel);
                const Pose first = p;
                const HumanRig rig0 = r;
                const Vec3 feet0[2] = { p.worldPos[(size_t)r.foot[0]], p.worldPos[(size_t)r.foot[1]] };
                Vec3 was[kHumanBoneCount], was2[kHumanBoneCount];
                RigMorph m; m.to(r, c.to, c.seconds);
                HumanRig before = r; float grewWas[kHumanSkinBoneCount] = {};
                bool pulled = false;
                for (int f = 0; f < 4000; ++f) {
                    for (int i = 0; i < kHumanBoneCount; ++i) { was2[i] = f ? was[i] : p.worldPos[(size_t)i]; was[i] = p.worldPos[(size_t)i]; }
                    const bool more = m.step(1.0f / hz, r, p, floorY);
                    ++steps;
                    const std::string n = std::string(c.name) + ", " + q.name + ", " + std::to_string((int)hz) + " Hz, step " + std::to_string(f);
                    for (int i = 0; i < kHumanSkinBoneCount; ++i) {
                        const float grew = grown(before, r, i);
                        jump.take(length(p.worldPos[(size_t)i] - was[i]) - grew, n + ", " + r.skel.bones[(size_t)i].name);
                        if (f) second.take(length(p.worldPos[(size_t)i] - was[i] * 2.0f + was2[i]) - std::fabs(grew - grewWas[i]), n + ", " + r.skel.bones[(size_t)i].name);
                        grewWas[i] = grew;
                    }
                    before = r;
                    for (int i = 0; i < 2 && q.feet; ++i) {
                        sole.take(std::fabs(soleHeight(r, p, i) - floorY), n);
                        // Shorter legs than the stance is wide pull the feet in.
                        for (int k = 0; k < 2; ++k)
                            pulled |= lengthXZ(p.worldPos[(size_t)r.foot[k]] - p.worldPos[(size_t)r.thigh[k]]) > 0.3999f * r.legReach;
                        if (!pulled) foot.take(lengthXZ(p.worldPos[(size_t)r.foot[i]] - feet0[i]), n);
                    }
                    if (const RigReport rep = checkRig(r); !rep.ok()) unsound.take((float)rep.faults.size(), n + ": " + rep.text());
                    if (!more) break;
                }
                const std::string n = std::string(c.name) + ", " + q.name;
                // Bones that are nobody's IK keep their local rotation exactly.
                for (int i : { r.spine1, r.spine2, r.chest, r.neck, r.head, r.upperarm[0], r.lowerarm[1], r.hand[0] })
                    turn.take(angleBetween(first.localRot[(size_t)i], p.localRot[(size_t)i]), n + ", " + r.skel.bones[(size_t)i].name);
                HumanRig want; want.build(c.to);
                if (want.version != r.version) unsound.take(99, n + ": did not arrive");
                if (q.feet) {
                    // The hips are as high as the legs under them hold them with
                    // the knees as bent as they were. (Not "at the same share of
                    // the leg": the same two spots on the floor are further
                    // apart for a child, so a squat gets lower between them.)
                    const auto ext = [&](const HumanRig& a, const Pose& at, int i) { return length(at.worldPos[(size_t)a.foot[i]] - at.worldPos[(size_t)a.thigh[i]]) / a.legReach; };
                    for (int i = 0; i < 2 && !pulled; ++i) knee.take(std::fabs(ext(r, p, i) - ext(rig0, first, i)), n);
                    if (q.name == std::string("stand")) hipsOff.take(std::fabs(
                        (p.worldPos[(size_t)r.thigh[0]].y - floorY) / r.hipHeight - (first.worldPos[(size_t)r.thigh[0]].y - floorY) / rig0.hipHeight), n);
                }
            }
    std::printf("      %d steps\n", steps);
    check(unsound, 0.5f, "rigs on the way that are not sound");
    check(sole, 1.0e-4f, "a standing sole off the floor, m");
    check(foot, 1.0e-4f, "a standing foot moved, m");
    check(turn, 0.05f, "a bone of the trunk or an arm turned, degrees");
    check(jump, 0.001f, "a joint moved more in a step than the body grew, m");
    check(second, 0.001f, "a joint changed its pace more than the growth did, m a step");
    check(knee, 0.01f, "a leg straighter or more bent, share of its length");
    check(hipsOff, 0.02f, "standing, the hips off their height, share of it");
}

// ---------------------------------------------------------------------------
//  Held by a chair, or by nothing: the hips stay, the legs grow from them.
static void testNotStanding() {
    std::printf("[on a chair and in the air]\n");
    Worst hips, under, bend, second, back; float dangled = 0.0f;
    for (const Change& c : changes())
        for (int chair = 0; chair < 2; ++chair)
            for (float hz : { 30.0f, 144.0f }) {
                HumanRig r; r.build(c.from);
                PoseMaker m(r);
                if (chair) {                                    // thighs level, shins down, soles on the floor
                    m.p.localPos[(size_t)r.pelvis] = Vec3();
                    m.p.localPos[(size_t)r.root] = Vec3(0, r.calfLen + r.ankleHeight - (r.hipHeight - r.plan.pelvisY), 0);
                    for (int i = 0; i < 2; ++i) {
                        m.rot(r.thigh[i]) = Quat::rotX(-HALF_PI);
                        m.rot(r.calf[i]) = Quat::rotX(HALF_PI);
                    }
                } else {
                    m.stand(0.05f, 0.2f, 0.1f, 0);
                    m.p.localPos[(size_t)r.root].y += 1.0f;
                }
                m.world();
                Pose p = m.p;
                const Pose first = p;
                const HumanRig rig0 = r;
                const std::string n = std::string(c.name) + (chair ? ", chair, " : ", air, ") + std::to_string((int)hz) + " Hz";
                Vec3 was[kHumanSkinBoneCount], was2[kHumanSkinBoneCount]; float grewWas[kHumanSkinBoneCount] = {};
                RigMorph go; HumanRig before = r;
                for (int leg = 0; leg < 2; ++leg) {
                    go.to(r, leg ? c.from : c.to, c.seconds);
                    for (int f = 0; f < 4000; ++f) {
                        for (int i = 0; i < kHumanSkinBoneCount; ++i) { was2[i] = f ? was[i] : p.worldPos[(size_t)i]; was[i] = p.worldPos[(size_t)i]; }
                        const bool more = go.step(1.0f / hz, r, p, 0.0f, chair != 0);
                        for (int i = 0; i < 2; ++i) {
                            hips.take(length(p.worldPos[(size_t)r.thigh[i]] - was[r.thigh[i]]) - std::fabs(r.hipHalfWidth - before.hipHalfWidth), n);
                            under.take(-soleHeight(r, p, i), n);
                            const auto ext = [&](const HumanRig& a, const Pose& q) { return length(q.worldPos[(size_t)a.foot[i]] - q.worldPos[(size_t)a.thigh[i]]) / a.legReach; };
                            bend.take(std::fabs(ext(r, p) - ext(rig0, first)), n + ", step " + std::to_string(f));
                            if (chair) dangled = std::max(dangled, soleHeight(r, p, i));
                        }
                        for (int i = 0; i < kHumanSkinBoneCount; ++i) {
                            const float grew = grown(before, r, i);
                            if (f) second.take(length(p.worldPos[(size_t)i] - was[i] * 2.0f + was2[i]) - std::fabs(grew - grewWas[i]), n + ", step " + std::to_string(f) + ", " + r.skel.bones[(size_t)i].name);
                            grewWas[i] = grew;
                        }
                        before = r;
                        if (!more) break;
                    }
                }
                for (int i = 0; i < kHumanSkinBoneCount; ++i)
                    back.take(length(p.worldPos[(size_t)i] - first.worldPos[(size_t)i]), n + ", " + r.skel.bones[(size_t)i].name);
            }
    check(hips, 1.0e-3f, "hip joints moved in a step more than they grew apart, m");
    check(under, 1.0e-3f, "a sole under the floor, m");
    check(bend, 0.003f, "a leg straighter or more bent, share of its length");
    check(second, 0.001f, "a joint changed its pace more than the growth did, m a step");
    check(back, 0.030f, "there and back: joint off, m");
    std::printf("      a child on an adult's chair has the soles %.0f mm over the floor\n", dangled * 1000.0f);
}

// ---------------------------------------------------------------------------
static void testSlider() {
    std::printf("[a slider dragged about: a new target every frame]\n");
    HumanRig r; r.build(planOf(12));
    Pose p = rigPoses()[0].make(r);
    const Vec3 feet0 = p.worldPos[(size_t)r.foot[1]];
    RigMorph m;
    Worst jerk, slide; float h1 = r.height, h2 = r.height, highest = 0.0f, lowest = 9.0f;
    float target = 0.0f;
    for (int f = 0; f < 900; ++f) {
        // Jerks of the hand: every third of a second somewhere else.
        const int k = f / 20;
        const float age = 2.0f + 28.0f * (0.5f + 0.5f * std::sin((float)k * 2.1f));
        const BodyPlan to = planOf(age);
        target = to.height;
        m.to(r, to, 0.25f);
        m.step(1.0f / 60.0f, r, p);
        jerk.take(std::fabs(r.height - 2.0f * h1 + h2), "frame " + std::to_string(f));
        h2 = h1; h1 = r.height;
        highest = std::max(highest, r.height); lowest = std::min(lowest, r.height);
        slide.take(lengthXZ(p.worldPos[(size_t)r.foot[1]] - feet0), "frame " + std::to_string(f));
        if (const RigReport rep = checkRig(r); !rep.ok()) { check(false, rep.text().c_str(), f); break; }
    }
    for (int f = 0; f < 60 && m.active(); ++f) m.step(1.0f / 60.0f, r, p);
    check(std::fabs(r.height - target) < 1.0e-6f, "and it arrives where the slider stopped, m off", std::fabs(r.height - target));
    check(jerk, 0.030f, "the stature changes its pace by, m a frame a frame");
    check(slide, 1.0e-4f, "the foot moved meanwhile, m");
    check(highest < planOf(30).height * 1.02f && lowest > planOf(2).height * 0.98f, "never taller than the tallest it was asked for, m", highest);

    // There and back leaves the pose as it was.
    HumanRig a; a.build(planOf(30, 1.76f));
    Worst w;
    for (const RigPose& q : rigPoses()) {
        r = a;
        const Pose s = q.make(r);
        p = s;
        m.to(r, planOf(2), 1.0f); while (m.step(1.0f / 60.0f, r, p)) {}
        m.to(r, a.plan, 1.0f);    while (m.step(1.0f / 60.0f, r, p)) {}
        if (std::string(q.name) == "stride") continue;     // its feet were pulled in, and stay so
        for (int i = 0; i < kHumanSkinBoneCount; ++i)
            w.take(length(p.worldPos[(size_t)i] - s.worldPos[(size_t)i]), std::string(q.name) + ", " + r.skel.bones[(size_t)i].name);
    }
    check(w, 0.030f, "an adult made a child and grown up again: joint off, m");
}

// ---------------------------------------------------------------------------
//  Walking, the pose is made from the rig every frame. Whoever reads lengths
//  afresh when `version` changes needs nothing else; Locomotion of today copies
//  one number in init(), so here init() is called for it.
static void testUnderAWalk() {
    std::printf("[growing from 10 to 30 years at a walk]\n");
    HumanRig r; r.build(planOf(10));
    Character ctrl; Locomotion loco; Pose pose;
    ctrl.init(Vec3(), 0.0f); ctrl.applyPhysique(makePhysique(r.height, 0.0f));
    loco.init(&r); loco.reset(ctrl.state()); pose.init(r.skel);
    RigMorph m; uint64_t seen = r.version; int told = 0;
    Worst jump, slide; Vec3 was[kHumanSkinBoneCount], anchor[2]; bool stood[2] = {};
    float calm = 0.0f;
    const float dt = 1.0f / 120.0f;
    for (int f = 0; f < 1500; ++f) {
        ctrl.update(Vec3(0, 0, 1), 1, dt);
        if (f == 600) m.to(r, planOf(30, 1.76f), 4.0f);
        m.step(dt, r);
        if (seen != r.version) { loco.init(&r); seen = r.version; ++told; }
        loco.update(ctrl.state(), dt, pose);
        pose.computeWorld(r.skel);
        for (int i = 0; i < kHumanSkinBoneCount; ++i) {
            const Vec3 now = pose.worldPos[(size_t)i];
            const float d = length(now - was[i]);
            if (f > 240 && f < 600) calm = std::max(calm, d);
            if (f >= 600) jump.take(d, "frame " + std::to_string(f) + ", " + r.skel.bones[(size_t)i].name);
            was[i] = now;
        }
        for (int s = 0; s < 2; ++s) {
            const bool on = !loco.legDebug(s).swinging;
            const Vec3 c = loco.legDebug(s).contact;
            if (on && stood[s] && f > 240) slide.take(lengthXZ(c - anchor[s]), "frame " + std::to_string(f));
            if (on && !stood[s]) anchor[s] = c;
            stood[s] = on;
        }
    }
    std::printf("      the version called %d times; before growing the fastest joint made %.1f mm a frame\n", told, calm * 1000.0f);
    check(jump, calm * 1.9f, "growing, the fastest joint makes, m a frame");
    check(slide, 1.0e-4f, "a planted contact moved, m");
}

static void testPrice() {
    std::printf("[the price]\n");
    HumanRig r; r.build(planOf(2));
    Pose p = rigPoses()[1].make(r);
    const BodyPlan to = planOf(30);
    RigMorph m;
    m.to(r, to, 1000.0f);
    double best = 1.0e9;
    long allocs = 0;
    for (int k = 0; k < 7; ++k) {
        const long before = g_allocs;
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 2000; ++i) m.step(0.01f, r, p);
        best = std::min(best, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 2000);
        allocs += g_allocs - before;
    }
    check(best < 20.0, "one step of rig and pose, us", best);
    check(allocs == 0, "allocations in 14000 steps", (double)allocs);
    const long before = g_allocs;
    for (int i = 0; i < 100; ++i) { m.to(r, to, 1.0f); m.step(0.01f, r, p); }
    check(g_allocs == before, "allocations in 100 turns of a slider", (double)(g_allocs - before));
}

int main() {
    testHeldPoses();
    testNotStanding();
    testSlider();
    testUnderAWalk();
    testPrice();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
