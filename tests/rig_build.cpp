// =============================================================================
//  rig_build.cpp - is the skeleton right for everybody, from two years to a
//                  tall adult, and is every socket where it belongs on them?
//
//  Four questions. Does checkRig find nothing wrong with the whole row of
//  people - and does it find something when a rig is spoiled on purpose? Are
//  the sockets as deep under (or over) the skin of the real body mesh as they
//  are on the adult it was made for? Is the arm solve the old one to the bit
//  for every adult and a sane one for a child? Is a rig built in under 20 us
//  without touching the heap?
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include tests\rig_build.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\anim\BodyFit.cpp src\anim\BoneMap.cpp
//        src\anim\Retarget.cpp src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\rig_build.exe
//
//  rig_build -v also prints the row: every joint and marker, as shares.
// =============================================================================
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include "body_fit_row.h"
#include "rig_poses.h"
#include "../src/anim/RigCheck.h"

using namespace pm;

// Every allocation of the program is counted, to show that some code makes none.
static long g_allocs = 0;
void* operator new(size_t n) { ++g_allocs; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.5f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

// ---------------------------------------------------------------------------
static void testRow(bool verbose) {
    std::printf("[everybody in the row is sound]\n");
    for (const RigPerson& w : rigPeople()) {
        HumanRig r; r.build(planFor(w.spec));
        const RigReport rep = checkRig(r);
        const Skeleton& s = r.skel;
        const auto Y = [&](int b) { return s.bindWorldPos[(size_t)b].y / r.height; };
        std::printf("  %s  %-12s %.3f m  com %.3f  eyes %.3f  hip %.3f  leg %.2f arm %.2f head %.2f hand %.2f foot %.2f\n",
                    rep.ok() ? "ok  " : "FAIL", w.name, r.height, Y(r.locCom), Y(r.sockEye[0]), Y(r.thigh[0]),
                    r.legScale, r.armScale, r.headScale, r.handScale, r.footScale);
        if (!rep.ok()) { ++g_fail; std::printf("        %s\n", rep.text().c_str()); }
        if (verbose)
            for (int i = 1; i < kHumanBoneCount; ++i)
                std::printf("        %-18s %7.4f %7.4f %7.4f\n", s.bones[(size_t)i].name.c_str(),
                            s.bindWorldPos[(size_t)i].x, s.bindWorldPos[(size_t)i].y, s.bindWorldPos[(size_t)i].z);
    }
    int bad = 0;
    for (float h = 1.20f; h <= 2.301f; h += 0.05f) {
        HumanRig a, b; a.build(h); b.build(referencePlan(h));
        for (const HumanRig* r : { &a, &b })
            if (const RigReport rep = checkRig(*r); !rep.ok()) { ++bad; std::printf("        %.2f m: %s\n", h, rep.text().c_str()); }
    }
    check(bad == 0, "rigs of build(height) and of the reference plan that are not", bad);

    // Anybody at all: 20 000 people nobody chose.
    uint32_t rng = 0x5EE1u;
    int worse = 0;
    for (int i = 0; i < 20000; ++i) {
        HumanRig r; r.build(planFor(anyBody(rng)));
        const RigReport rep = checkRig(r);
        if (!rep.ok() && worse++ < 5) std::printf("        #%d %.1f y %.2f m: %s\n", i, r.plan.age, r.height, rep.text().c_str());
    }
    check(worse == 0, "of 20000 random people, not sound", worse);
}

// ---------------------------------------------------------------------------
//  A check that never says no is no check.
static void testCheckBites() {
    std::printf("[a spoiled rig is caught, and by name]\n");
    BodySpec child; child.age = 6.0f;
    const BodyPlan good = planFor(child);
    const auto plan = [&](const char* what, RigFaultKind want, void (*spoil)(BodyPlan&)) {
        BodyPlan p = good; spoil(p);
        HumanRig r; r.build(p);
        const RigReport rep = checkRig(r);
        check(rep.has(want), what, (double)rep.faults.size());
    };
    plan("knee over the hip", RigFaultKind::Order, [](BodyPlan& p) { p.kneeY = p.hipY + 0.01f; });
    plan("no forearm", RigFaultKind::Length, [](BodyPlan& p) { p.forearm = 0.005f; });
    plan("flesh that does not follow the thigh", RigFaultKind::Flesh, [](BodyPlan& p) { p.at(BodyZone::Thigh).y *= 1.1f; });
    plan("eyes on the forehead", RigFaultKind::Shape, [](BodyPlan& p) { p.eyeY = lerpf(p.headY, p.height, 0.8f); });
    plan("arms to the ankles", RigFaultKind::Shape, [](BodyPlan& p) { p.upperArm *= 1.6f; p.at(BodyZone::UpperArm).y *= 1.6f; });
    plan("a joint that is not a number", RigFaultKind::Number, [](BodyPlan& p) { p.chestY = std::sqrt(-1.0f * p.height); });

    const auto rig = [&](const char* what, RigFaultKind want, void (*spoil)(HumanRig&)) {
        HumanRig r; r.build(good); spoil(r);
        r.skel.finalize();
        for (Bone& b : r.skel.bones) {
            const size_t i = (size_t)(&b - r.skel.bones.data());
            b.bindLocalPos = b.parent >= 0 ? r.skel.bindWorldPos[i] - r.skel.bindWorldPos[(size_t)b.parent] : r.skel.bindWorldPos[i];
        }
        const RigReport rep = checkRig(r);
        check(rep.has(want), what, (double)rep.faults.size());
    };
    rig("left hand moved alone", RigFaultKind::Mirror, [](HumanRig& r) { r.skel.bindWorldPos[(size_t)r.hand[0]].z += 0.01f; });
    rig("sole 2 mm under the floor", RigFaultKind::Floor, [](HumanRig& r) { for (int p : r.locPlant) r.skel.bindWorldPos[(size_t)p].y = -0.002f; });
    rig("belt at the knees", RigFaultKind::OffBody, [](HumanRig& r) { r.skel.bindWorldPos[(size_t)r.sockBelt].y -= 0.2f; });
    rig("a bone renamed", RigFaultKind::List, [](HumanRig& r) { r.skel.bones[16].name = "RightHand"; });
    HumanRig r; r.build(good); r.skel.bones[(size_t)r.calf[1]].bindLocalPos.y += 0.001f;
    check(checkRig(r).has(RigFaultKind::Bind), "an offset that is not the place", 1);
}

struct Worst {
    float v = 0.0f; std::string who;
    void take(float x, const std::string& w) { if (x > v) { v = x; who = w; } }
};
static void check(const Worst& w, float limit, const char* what) {
    check(w.v <= limit, what, w.v);
    std::printf("            worst: %s\n", w.who.c_str());
}

// ---------------------------------------------------------------------------
//  The skin itself: the body mesh as BodyFit puts it on a person, and how far
//  each socket is from it. On the adult the mesh was made for that distance is
//  right by definition; on a child it has to be the same share of the same part.
static void testSocketsOnSkin() {
    std::printf("[sockets are as deep in the body as on the adult the mesh was made for]\n");
    const RigBody body;
    const HumanRig& ref = body.rig;
    std::vector<HumanRig> rigs;
    std::vector<RigSkin> skins;
    for (const RigPerson& w : rigPeople()) {
        HumanRig r; r.build(planFor(w.spec));
        rigs.push_back(r);
        skins.push_back(body.on(r));
    }
    const RigSkin adult = body.on(ref);

    const int socks[] = { ref.sockWeapon[1], ref.sockHolster[1], ref.sockBack, ref.sockSling, ref.sockBelt,
                          ref.sockChestRig, ref.sockProp[1], ref.sockShoulder[1], ref.locPlant[1] };
    float worstAll = 0.0f; std::string worstWho;
    for (int b : socks) {
        // A holster hangs on the thigh; the hem of the shirt next to it is not
        // what it is measured from.
        std::function<bool(int)> use;
        if (b == ref.sockHolster[1]) use = [&ref](int bone) { return bone == ref.thigh[1]; };
        const float was = adult.distance(ref.skel.bindWorldPos[(size_t)b], use);
        std::printf("      %-18s adult %+6.1f mm  row", ref.skel.bones[(size_t)b].name.c_str(), was * 1000.0f);
        for (size_t who = 0; who < rigs.size(); ++who) {
            const HumanRig& r = rigs[who];
            const float d = skins[who].distance(r.skel.bindWorldPos[(size_t)b], use);
            Vec3 f = r.plan.at(zoneOfBone(humanBone(b).parent));
            if (use) f = (f + r.plan.at(zoneOfBone(ref.thigh[1]))) * 0.5f;     // the top of a thigh is half hip
            const float want = was * 0.5f * (f.x + f.z);           // thick, not long
            const float e = std::fabs(d - want) / r.scale;
            std::printf(" %+5.1f", d * 1000.0f);
            if (e > worstAll) { worstAll = e; worstWho = std::string(ref.skel.bones[(size_t)b].name) + ", " + rigPeople()[who].name; }
        }
        std::printf("\n");
    }
    std::printf("      worst: %s\n", worstWho.c_str());
    check(worstAll < 0.010f, "worst socket off its depth, m at adult size", worstAll);

    // Depth alone lets a grip slide along the fingers. So glue each socket to
    // the mesh of the adult, let BodyFit carry it with the skin, and compare.
    std::printf("[and on the same spot of the skin]\n");
    Worst glued;
    for (int b : socks) {
        if (b == ref.locPlant[1]) continue;             // under the sole and on the floor, see RigCheck
        std::printf("      %-18s", ref.skel.bones[(size_t)b].name.c_str());
        for (size_t who = 0; who < rigs.size(); ++who) {
            BodyFit fit; fit.build(ref, rigs[who], body.marks);
            const uint8_t bone[4] = { (uint8_t)ref.skel.bones[(size_t)b].parent, 0, 0, 0 }, all[4] = { 255, 0, 0, 0 };
            const Vec3 d = rigs[who].skel.bindWorldPos[(size_t)b] - fit.point(ref.skel.bindWorldPos[(size_t)b], bone, all);
            std::printf(" %4.1f", length(d) * 1000.0f);
            glued.take(length(d) / rigs[who].scale, std::string(ref.skel.bones[(size_t)b].name) + ", " + rigPeople()[who].name);
        }
        std::printf(" mm\n");
    }
    check(glued, 0.015f, "worst socket off its spot on the skin, m at adult size");
}

// The face. The heads that are made to be looked at are forge's people, a man
// and a woman; an adult of the row wearing them says how deep a socket is, and
// the drawn eye says where the eyes are.
static void testSocketsOnFace() {
    std::printf("[the sockets of the face, on the heads of assets/character/man and woman]\n");
    FitMesh file[2];
    if (!residentMesh("assets/character", "man", 0, file[0]) || !residentMesh("assets/character", "woman", 0, file[1])) {
        // Made by forge and not in git, so a fresh copy of the project has none.
        std::printf("  NOT CHECKED: no assets/character/man or woman here\n");
        return;
    }
    const RigBody body[2] = { RigBody(file[0].head, file[0].marks), RigBody(file[1].head, file[1].marks) };
    const HumanRig& ref = body[0].rig;
    const int socks[] = { ref.sockHair, ref.sockHat, ref.sockFace, ref.sockEye[1] };
    HumanRig grown[2]; float depth[2][4];
    for (int s = 0; s < 2; ++s) {
        grown[s].build(planFor(rigPeople()[s ? 10 : 13].spec));
        const RigSkin skin = body[s].on(grown[s]);
        for (int i = 0; i < 4; ++i) depth[s][i] = i ? skin.distance(grown[s].skel.bindWorldPos[(size_t)socks[i]])
                                                   : std::fabs(skin.distance(grown[s].skel.bindWorldPos[(size_t)socks[i]]));
        std::printf("      %-11s hair %+5.1f  hat %+5.1f  face %+5.1f  eye %+5.1f mm off the skin\n", s ? "woman 1.63" : "man 1.76",
                    depth[s][0] * 1000.0f, depth[s][1] * 1000.0f, depth[s][2] * 1000.0f, depth[s][3] * 1000.0f);
    }
    const uint8_t bone[4] = { (uint8_t)ref.head, 0, 0, 0 }, full[4] = { 255, 0, 0, 0 };
    float off = 0.0f, in = 0.0f, eyes = 0.0f; std::string whoOff, whoEyes;
    for (const RigPerson& w : rigPeople()) {
        const int s = w.spec.female > 0.5f ? 1 : 0;
        HumanRig r; r.build(planFor(w.spec));
        const RigSkin skin = body[s].on(r);
        const float k = r.headScale / grown[s].headScale;
        std::printf("      %-11s", w.name);
        for (int i = 0; i < 4; ++i) {
            float d = skin.distance(r.skel.bindWorldPos[(size_t)socks[i]]);
            if (i == 0) d = std::fabs(d);               // the middle of the skull: as far from the inside as from the outside
            const float e = std::fabs(d - depth[s][i] * k) / r.headScale;
            std::printf(" %+5.1f", d * 1000.0f);
            if (i < 2) in = std::max(in, e);
            else if (e > off) { off = e; whoOff = std::string(w.name) + ", " + ref.skel.bones[(size_t)socks[i]].name; }
        }
        BodyFit fit; fit.build(ref, r, body[s].marks);
        const HeadMarks& m = body[s].marks;
        const Vec3 eye = fit.point(Vec3(m.eyeX, m.eyeY, m.eyeZ), bone, full), at = r.skel.bindWorldPos[(size_t)r.sockEye[1]];
        std::printf("   the drawn eye is %+5.1f across, %+5.1f up\n", (eye.x - at.x) * 1000.0f, (eye.y - at.y) * 1000.0f);
        const float e = std::max(std::fabs(eye.y - at.y), std::fabs(eye.x - at.x));
        if (e > eyes) { eyes = e; whoEyes = w.name; }
    }
    // Hair and hat are points in the middle of the skull, where "how deep" is
    // half the width of the head and says less about the place.
    check(in < 0.020f, "hair and hat off their depth in the skull, m at adult size", in);
    check(off < 0.010f, "worst socket of a face off its depth, m at adult size", off);
    std::printf("            worst: %s\n", whoOff.c_str());
    check(eyes < 0.010f, "eye socket from the drawn eye, m", eyes);
    std::printf("            worst: %s\n", whoEyes.c_str());
}

// ---------------------------------------------------------------------------
//  solveTwoBoneIK as it was before a limb could be a child's.
static void oldIK(Pose& pose, const Skeleton& sk, int boneA, int boneB, const Vec3& target, const Vec3& poleHint,
                  float L1, float L2, float weight) {
    Vec3 root = pose.worldPos[(size_t)boneA];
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
    int pa = sk.bones[(size_t)boneA].parent;
    Quat parentA = (pa >= 0) ? pose.worldRot[(size_t)pa] : Quat::identity();
    pose.localRot[(size_t)boneA] = slerp(pose.localRot[(size_t)boneA], conjugate(parentA) * wa, weight);
    pose.worldRot[(size_t)boneA] = parentA * pose.localRot[(size_t)boneA];
    pose.localRot[(size_t)boneB] = slerp(pose.localRot[(size_t)boneB], conjugate(pose.worldRot[(size_t)boneA]) * wb, weight);
    pose.worldRot[(size_t)boneB] = pose.worldRot[(size_t)boneA] * pose.localRot[(size_t)boneB];
}

static void testIK() {
    std::printf("[the arm and leg solve]\n");
    uint32_t rng = 0xB17Eu;
    long differs = 0, n = 0;
    for (float h = 1.20f; h <= 2.30f; h += 0.01f) {
        HumanRig r; r.build(h);
        for (int i = 0; i < 400; ++i) {
            Pose a; a.init(r.skel);
            a.localRot[(size_t)r.chest] = Quat::rotY(rand01(rng) - 0.5f) * Quat::rotX(rand01(rng) - 0.5f);
            a.computeWorld(r.skel);
            Pose b = a;
            const int s = i & 1; const bool leg = (i & 2) != 0;
            const int A = leg ? r.thigh[s] : r.upperarm[s], B = leg ? r.calf[s] : r.lowerarm[s];
            const float L1 = leg ? r.thighLen : r.upperArmLen, L2 = leg ? r.calfLen : r.forearmLen;
            // Half the targets right at the joint, where the limit is felt.
            const float span = (i & 4) ? 0.09f : 1.1f;
            const Vec3 t = a.worldPos[(size_t)A] + Vec3(rand01(rng) - 0.5f, rand01(rng) - 0.5f, rand01(rng) - 0.5f) * (2.0f * span);
            const Vec3 pole(rand01(rng) - 0.5f, rand01(rng) - 0.5f, rand01(rng) - 0.5f);
            const float w = (i & 8) ? 1.0f : rand01(rng);
            solveTwoBoneIK(a, r.skel, A, B, t, pole, L1, L2, w);
            oldIK(b, r.skel, A, B, t, pole, L1, L2, w);
            ++n;
            if (std::memcmp(a.localRot.data(), b.localRot.data(), a.localRot.size() * sizeof(Quat)) != 0) ++differs;
        }
    }
    std::printf("      %ld solves on rigs of 1.20 to 2.30 m\n", n);
    check(differs == 0, "solves that are not the old one bit for bit", (double)differs);

    // A child brings the wrist to every place its elbow allows (0.31 of the arm
    // and further) and it arrives there.
    float worst = 0.0f;
    for (const RigPerson& w : rigPeople()) {
        HumanRig r; r.build(planFor(w.spec));
        for (float share = 0.31f; share < 0.99f; share += 0.02f) {
            Pose p; p.init(r.skel); p.computeWorld(r.skel);
            const Vec3 dir = normalize(Vec3(0.3f, 0.1f, 1.0f));
            const Vec3 t = p.worldPos[(size_t)r.upperarm[1]] + dir * (share * r.armReach);
            solveTwoBoneIK(p, r.skel, r.upperarm[1], r.lowerarm[1], t, Vec3(0.4f, -1, -0.3f), r.upperArmLen, r.forearmLen, 1.0f);
            p.computeWorld(r.skel);
            worst = std::max(worst, length(p.worldPos[(size_t)r.hand[1]] - t));
        }
        if (ikMinReach(r.upperArmLen, r.forearmLen) > 0.25f * r.armReach)
            check(false, w.name, ikMinReach(r.upperArmLen, r.forearmLen) / r.armReach);
    }
    check(worst < 2.0e-5f, "wrist off a place the elbow allows, m", worst);
}

// ---------------------------------------------------------------------------
static void testScales() {
    std::printf("[the part scales and the version]\n");
    int bad = 0;
    for (float h = 1.20f; h <= 2.30f; h += 0.01f) {
        HumanRig r; r.build(h);
        for (float v : { r.legScale, r.armScale, r.trunkScale, r.headScale, r.handScale, r.footScale, r.hipScale, r.shoulderScale })
            if (std::memcmp(&v, &r.scale, 4) != 0) ++bad;
    }
    check(bad == 0, "part scales of build(height) that are not `scale` to the bit", bad);

    BodySpec who; who.age = 7.0f;
    const BodyPlan p = planFor(who);
    HumanRig a, b; a.build(p); b.build(1.79f); const uint64_t adult = b.version; b.build(p);
    check(a.version == b.version && a.version != adult && a.version != 0, "the same person has the same version", 1);
    int same = 0;
    for (int i = 0; i < 22; ++i) {
        BodyPlan q = p;
        float* const f[] = { &q.ankleY, &q.kneeY, &q.hipY, &q.pelvisY, &q.spine1Y, &q.spine2Y, &q.chestY, &q.neckY, &q.headY,
                             &q.clavicleY, &q.shoulderY, &q.eyeY, &q.hipX, &q.clavicleX, &q.clavicleZ, &q.shoulderX,
                             &q.upperArm, &q.forearm, &q.hand, &q.ballZ, &q.ballY, &q.headSize };
        *f[i] += 1.0e-5f;
        b.build(q);
        if (b.version == a.version) ++same;
    }
    BodyPlan q = p; q.at(BodyZone::Belly).x += 1.0e-5f; b.build(q);
    if (b.version == a.version) ++same;
    check(same == 0, "changes of a hundredth of a millimetre it did not notice", same);
}

static void testSpeed() {
    std::printf("[a crowd builds hundreds of these]\n");
    std::vector<BodyPlan> plans;
    for (const RigPerson& w : rigPeople()) plans.push_back(planFor(w.spec));
    const auto run = [&](auto&& body, int times) {
        double best = 1.0e9;
        for (int k = 0; k < 7; ++k) {
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < times; ++i) body(i);
            best = std::min(best, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / times);
        }
        return best;
    };
    float sink = 0.0f;
    const double fresh = run([&](int i) { HumanRig r; r.build(plans[(size_t)i % plans.size()]); sink += r.legReach; }, 2000);
    const double height = run([&](int i) { HumanRig r; r.build(1.5f + 0.001f * (float)(i % 500)); sink += r.legReach; }, 2000);
    HumanRig live; live.build();
    const double again = run([&](int i) { live.build(plans[(size_t)i % plans.size()]); sink += live.legReach; }, 5000);
    check(fresh < 20.0, "a new rig from a plan, us", fresh);
    check(height < 20.0, "a new rig from a height, us", height);
    check(again < 20.0, "a living rig moved to another plan, us", again);
    const long before = g_allocs;
    for (int i = 0; i < 1000; ++i) live.build(plans[(size_t)i % plans.size()]);
    live.build(1.7f);
    check(g_allocs == before, "allocations while a living rig is moved 1001 times", (double)(g_allocs - before));
    if (sink == 0.123f) std::printf("%f\n", sink);
}

int main(int argc, char** argv) {
    const bool verbose = argc > 1 && std::strcmp(argv[1], "-v") == 0;
    testRow(verbose);
    testCheckBites();
    testSocketsOnSkin();
    testSocketsOnFace();
    testIK();
    testScales();
    testSpeed();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
