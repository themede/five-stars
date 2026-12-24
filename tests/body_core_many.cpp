// =============================================================================
//  body_core_many.cpp - the active body once the excitement is over, and in
//                       company.
//
//  Somebody lying down lies still and drops off, whatever their muscles were
//  told; so does a heap of eight, somebody across a kerb or stuck between two
//  boxes. A corpse stays where it is and costs nothing, and wakes when it is
//  kicked. Twenty people from two to seventy five years old have parts of
//  their own size. Sixteen bodies at once fit into 3 ms of one core.
//  Movement 1 of docs/body/PLAN.md.
//
//  Build: node tools\phys\ctest.js body_core_many --wx --dir build_body_core
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_core_many.cpp
//       src\body\ActiveBody.cpp src\body\BodyTypes.cpp src\anim\BodyPlan.cpp
//       src\anim\Skeleton.cpp src\anim\Locomotion.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\body_core_many.exe
// =============================================================================
#include <chrono>
#include <cstring>
#include <memory>
#include <vector>
#include "body_core_rig.h"
#include "rig_people.h"

// Shoves a standing body over: 2.2 m/s of its own mass at the chest.
static void shove(Run& r, const Vec3& dir, float dv = 2.2f) {
    r.body.impulse(Part::Chest, dir * (dv * r.phys.mass), r.body.sense().at(Part::Chest).pos);
}
static Vec3 away(float a) { return Vec3(std::sin(a), 0.0f, std::cos(a)); }

// ------------------------------------------------------------- lying down ----
static void testRest() {
    std::printf("[fallen, and told to: lie still, and drop off]\n");
    struct Told { const char* what; float slowest, creep; };
    const Told told[4] = { { "nothing (strength 0)", 5.0f, 0.005f },
                           { "a pose, at 0.2", 4.0f, 0.005f },
                           { "the pose it lay in at 2 s, at 0.3", 4.0f, 0.005f },
                           { "the pose it has, anew each frame, at 0.3", 8.0f, 0.10f } };
    for (int kind = 0; kind < 4; ++kind) {
        int runs = 0, slept = 0;
        float slowest = 0.0f, creep = 0.0f;
        for (const Vec3& origin : { Vec3(0, 0, 0), Vec3(1000, 0, 1000) }) {
            BodyStage st;
            st.build(origin);
            for (const BodySize& size : kBodies)
                for (int rate : kRates)
                    for (int k = 0; k < 8; ++k) {
                        const float dt = 1.0f / (float)rate;
                        const Spot& at = k < 6 ? st.flat : k == 6 ? st.kerb : st.slope10;
                        Run r;
                        r.init(st.phys, size);
                        const Pose p = standAt(r.rig, at);
                        const Vec3 d = k < 6 ? away(1.05f * (float)k + 0.2f) : Vec3(0, 0, 1);
                        r.take(p, movedBack(r.rig, p, d * (0.5f * (float)(k % 3)), dt), dt);
                        Pose lay = p;
                        Vec3 mark[kPartCount];
                        float asleep = -1.0f, moved = 0.0f;
                        for (int i = 0; i < 8 * rate; ++i) {
                            const float t = (float)i * dt;
                            if (i == 3) shove(r, d);
                            if (i == 2 * rate) lay = r.pose;
                            r.goal.reset(r.rig.skel);
                            r.goal.setStrength(kind == 0 ? 0.0f : t < 2.0f || kind > 1 ? 0.3f : 0.2f);
                            if (t >= 2.0f && kind >= 2) r.goal.pose.localRot = kind == 2 ? lay.localRot : r.pose.localRot;
                            r.step(dt);
                            if (!r.body.asleep()) asleep = -1.0f;
                            else if (asleep < 0.0f) asleep = t;
                            for (int q = 0; q < kPartCount; ++q) {
                                if (i == 5 * rate) mark[q] = r.body.sense().part[q].pos;
                                if (i == 6 * rate) moved = std::max(moved, length(r.body.sense().part[q].pos - mark[q]));
                            }
                        }
                        ++runs;
                        slept += asleep >= 0.0f ? 1 : 0;
                        slowest = std::max(slowest, asleep);
                        creep = std::max(creep, moved);
                    }
        }
        std::printf("  %s\n", told[kind].what);
        range(slept, runs, runs, "of them asleep within 8 s, from standing");
        range(slowest, 0.0, told[kind].slowest, "s, the last of them");
        range(creep, 0.0, told[kind].creep, "m, the most any part moved between 5 s and 6 s");
    }
}

// ------------------------------------------------------------ in company ----
// How deep the parts of one person are in another's, roughly: by the largest
// sphere that fits each part. A bound, not a measurement of the solver.
static float inEachOther(const PhysWorld& w, const ActiveBody& a, const ActiveBody& b) {
    float worst = 0.0f;
    for (int i = 0; i < kPartCount; ++i)
        for (int j = 0; j < kPartCount; ++j) {
            const RigidBody& p = w.rigids().body(a.rigidOf((Part)i));
            const RigidBody& q = w.rigids().body(b.rigidOf((Part)j));
            const auto ball = [](const RigidBody& x) {
                return x.shape == RigidShapeKind::Capsule ? x.radius : std::min(x.half.x, std::min(x.half.y, x.half.z));
            };
            worst = std::max(worst, ball(p) + ball(q) - length(p.x - q.x));
        }
    return worst;
}

static void testPile() {
    std::printf("[eight people dropped on one spot, one every 0.3 s]\n");
    float slowest = 0, deep = 0, inside = 0, joint = 0, creep = 0, fast = 0;
    int asleep = 0, all = 0;
    for (int rate : kRates)
        for (int seed = 0; seed < 3; ++seed) {
            const float dt = 1.0f / (float)rate;
            BodyStage st;
            st.build(seed == 2 ? Vec3(1000, 0, 1000) : Vec3(0, 0, 0));
            std::vector<std::unique_ptr<Run>> who;
            for (int i = 0; i < 8; ++i) {
                who.push_back(std::make_unique<Run>());
                who.back()->init(st.phys, kBodies[i % 3]);
            }
            float down = -1.0f;
            Vec3 mark[8];
            for (int f = 0; f < 12 * rate; ++f) {
                const float t = (float)f * dt;
                for (int i = 0; i < 8; ++i) {
                    Run& r = *who[(size_t)i];
                    if (!r.body.active() && t >= 0.3f * (float)i) {
                        Spot s = st.flat;
                        s.yaw = 0.9f * (float)i + 2.0f * (float)seed;
                        s.at += away(s.yaw * 1.7f) * 0.15f + Vec3(0, 0.4f + 0.15f * (float)i, 0);
                        Pose p = standAt(r.rig, s);
                        r.take(p, movedBack(r.rig, p, away(s.yaw) * 1.5f, dt), dt);
                    }
                    r.goal.setStrength(0.0f);
                    if (r.body.active()) r.body.setGoal(r.goal);
                }
                st.phys.step(dt);
                bool quiet = true;
                for (int i = 0; i < 8; ++i) {
                    Run& r = *who[(size_t)i];
                    if (!r.body.active()) { quiet = false; continue; }
                    const BodySense& s = r.body.sense();
                    r.body.writePose(r.pose);
                    quiet = quiet && r.body.asleep();
                    if (f == 10 * rate) mark[i] = s.com;
                    if (t > 4.0f)
                        for (const PartSense& p : s.part) fast = std::max(fast, length(p.vel));
                    if (f == 11 * rate) creep = std::max(creep, length(s.com - mark[i]));
                }
                if (!quiet) down = -1.0f;
                else if (down < 0.0f) down = t;
            }
            for (int i = 0; i < 8; ++i) {
                Run& r = *who[(size_t)i];
                ++all;
                asleep += r.body.asleep() ? 1 : 0;
                deep = std::max(deep, r.body.deepest());
                joint = std::max(joint, r.body.worstJointError());
                for (int k = 0; k < i; ++k) inside = std::max(inside, inEachOther(st.phys, r.body, who[(size_t)k]->body));
            }
            slowest = std::max(slowest, down);
        }
    range(asleep, all, all, "of them asleep 12 s after the first");
    range(slowest, 2.1, 10.0, "s, when the last heap dropped off");
    range(creep, 0.0, 0.02, "m, the most anybody moved between 10 s and 11 s");
    range(fast, 0.0, 6.0, "m/s, the fastest part after 4 s");
    range(deep, 0.0, 0.02, "m, a part in the ground at the end");
    range(inside, 0.0, 0.03, "m, a part in somebody else's");
    range(joint * RAD2DEG, 0.0, 10.0, "deg, a joint past its limit at the end");
}

static void testBoxes() {
    std::printf("[falling where there is no room: a bench, a corner, a gap 0.45 m wide]\n");
    const auto own = [](BodyStage& st) {
        st.addBox(Vec3(-10, 0.225f, 0.75f), Vec3(0.9f, 0.225f, 0.22f));             // a bench
        st.addBox(Vec3(-20, 1.0f, 0.65f), Vec3(1.2f, 1.0f, 0.1f));                  // a corner of two walls
        st.addBox(Vec3(-19.35f, 1.0f, -0.4f), Vec3(0.1f, 1.0f, 1.2f));
        st.addBox(Vec3(-30.0f - 0.525f, 0.6f, 1.2f), Vec3(0.3f, 0.6f, 0.9f));       // a gap ahead
        st.addBox(Vec3(-30.0f + 0.525f, 0.6f, 1.2f), Vec3(0.3f, 0.6f, 0.9f));
    };
    const char* name[3] = { "the bench", "the corner", "the gap" };
    for (int place = 0; place < 3; ++place) {
        int runs = 0, asleep = 0;
        float slowest = 0, deep = 0, held = 0, joint = 0;
        Part dp = Part::Pelvis;
        for (int far = 0; far < 2; ++far) {
            BodyStage st;
            own(st);
            st.build(far ? Vec3(1000, 0, 1000) : Vec3(0, 0, 0));
            for (const BodySize& size : kBodies)
                for (int rate : kRates)
                    for (int k = 0; k < 4; ++k) {
                        const float dt = 1.0f / (float)rate;
                        Run r;
                        r.init(st.phys, size);
                        Spot s;
                        s.at = st.origin + Vec3(-10.0f - 10.0f * (float)place, 0, 0);
                        s.yaw = HALF_PI * (float)k;
                        const Pose p = standAt(r.rig, s);
                        const Vec3 d = normalize(Vec3(place == 1 ? 0.5f : 0.12f * (float)(k - 1), 0, 1));
                        r.take(p, movedBack(r.rig, p, d * 1.5f, dt), dt);
                        float t0 = -1.0f;
                        for (int i = 0; i < 8 * rate; ++i) {
                            if (i == 2) shove(r, d);
                            r.goal.setStrength(i < rate / 2 ? 0.5f : 0.0f);
                            r.step(dt);
                            if (!r.body.asleep()) t0 = -1.0f;
                            else if (t0 < 0.0f) t0 = (float)i * dt;
                        }
                        ++runs;
                        asleep += t0 >= 0.0f ? 1 : 0;
                        slowest = std::max(slowest, t0);
                        deep = std::max(deep, r.deep.v);
                        const float now = r.body.deepest(&dp);
                        held = std::max(held, now);
                        joint = std::max(joint, r.body.worstJointError());
                    }
        }
        std::printf("  %s, %d falls\n", name[place], runs);
        range(asleep, runs, runs, "asleep within 8 s");
        range(slowest, 0.0, 7.5, "s, the last of them");           // propped in a corner, down the wall by inches
        range(deep, 0.0, 0.06, "m, the deepest any part went, for a frame");
        range(held, 0.0, 0.01, "m, ... and where it came to lie");
        range(joint * RAD2DEG, 0.0, 5.0, "deg, a joint past its limit, lying");
    }
}

static void testCorpse() {
    std::printf("[a corpse]\n");
    BodyStage st;
    st.build(Vec3(1000, 0, 1000));
    Run dead, other;
    dead.init(st.phys, kBodies[1]);
    other.init(st.phys, kBodies[2]);
    const float dt = 1.0f / 60.0f;
    const Pose p = standAt(dead.rig, st.flat);
    dead.take(p, movedBack(dead.rig, p, Vec3(0, 0, 1.4f), dt), dt);
    dead.goal.setStrength(0.0f);
    for (int i = 0; i < 5 * 60; ++i) dead.step(dt);
    range(dead.body.asleep() ? 1 : 0, 1, 1, "asleep 5 s after it was let go of");
    Pose lay = dead.pose;
    using Clock = std::chrono::high_resolution_clock;
    const auto t0 = Clock::now();
    for (int i = 0; i < 60 * 60; ++i) dead.step(dt);
    const double us = std::chrono::duration<double, std::micro>(Clock::now() - t0).count() / 3600.0;
    range(worstBone(dead.pose, lay), 0.0, 0.0001, "m, the most a bone moved in the minute after");
    range(us, 0.0, 60.0, "us a frame it costs, sense, pose and this test's own looking");
    dead.body.impulse(Part::Chest, Vec3(40, 10, 0), dead.body.sense().at(Part::Chest).pos);
    float moved = 0;
    for (int i = 0; i < 60; ++i) { dead.step(dt); moved = std::max(moved, worstBone(dead.pose, lay)); }
    range(moved, 0.02, 1.0, "m it moves when it is kicked");
    for (int i = 0; i < 3 * 60; ++i) dead.step(dt);
    range(dead.body.asleep() ? 1 : 0, 1, 1, "and it is asleep again 4 s later");
    // Somebody falls on it.
    lay = dead.pose;
    Spot s;
    s.at = Vec3(dead.body.sense().com.x, st.flat.at.y + 0.5f, dead.body.sense().com.z);
    const Pose q = standAt(other.rig, s);
    other.take(q, q, dt);
    other.goal.setStrength(0.0f);
    bool woke = false;
    for (int i = 0; i < 6 * 60; ++i) {
        dead.body.setGoal(dead.goal);
        other.body.setGoal(other.goal);
        st.phys.step(dt);
        dead.body.sense(); other.body.sense();
        woke = woke || !dead.body.asleep();
    }
    range(woke ? 1 : 0, 1, 1, "wakes when somebody falls on it");
    range((dead.body.asleep() ? 1 : 0) + (other.body.asleep() ? 1 : 0), 2, 2, "both asleep 6 s later");
    range(inEachOther(st.phys, dead.body, other.body), -9.0, 0.03, "m, one in the other");
    // Getting up and lying down for ever makes nothing new.
    const int bodies = st.phys.rigids().bodyCount(), joints = st.phys.rigids().jointCount();
    for (int i = 0; i < 100; ++i) {
        other.body.release();
        other.take(q, q, dt);
        for (int k = 0; k < 3; ++k) st.phys.step(dt);
    }
    range(st.phys.rigids().bodyCount() - bodies + st.phys.rigids().jointCount() - joints, 0, 0,
          "new bodies and joints after 100 takeovers");
}

// -------------------------------------------------------------- everybody ----
static void testPeople() {
    std::printf("[twenty people of 2 to 75 years, and forty of any make]\n");
    BodyStage st;
    st.build();
    float bindJoint = 0, bindDeep = 0, mass = 0, slim = 9, stretch = 0, drawn = 0, deep = 0, slowest = 0, joint = 0, com = 0;
    int down = 0, slept = 0, n = 0;
    std::vector<RigPerson> all = rigPeople();
    uint32_t rng = 77;
    for (int i = 0; i < 40; ++i) all.push_back({ anyBody(rng), "anybody" });
    for (const RigPerson& who : all) {
        Run r;
        r.rig.build(planFor(who.spec));
        r.phys = makePhysique(r.rig.height, who.spec.build);
        r.body.init(r.rig, r.phys, st.phys);
        r.pose.init(r.rig.skel);
        r.goal.reset(r.rig.skel);
        const float dt = 1.0f / 60.0f;
        const Pose p = standAt(r.rig, st.flat);
        r.take(p, movedBack(r.rig, p, away((float)n), dt), dt);
        const RigidSet& rs = st.phys.rigids();
        float m = 0;
        for (int i = 0; i < kPartCount; ++i) {
            const RigidBody& b = rs.body(r.body.rigidOf((Part)i));
            m += b.mass();
            slim = std::min(slim, b.shape == RigidShapeKind::Capsule ? b.radius : std::min(b.half.x, std::min(b.half.y, b.half.z)));
        }
        mass = std::max(mass, std::fabs(m / r.phys.mass - 1.0f));
        const float j = r.body.poseExcess(p) * RAD2DEG, d = r.body.deepest();
        if (j > 0.0f || d > 0.002f) std::printf("        %s, %.2f m: bind pose %.1f deg past a limit, %.4f m deep\n", who.name, r.rig.height, j, d);
        bindJoint = std::max(bindJoint, j);
        bindDeep = std::max(bindDeep, d);
        com = std::max(com, std::fabs(r.body.sense().com.x - st.flat.at.x));
        float asleep = -1;
        for (int i = 0; i < 7 * 60; ++i) {
            if (i == 6) shove(r, away((float)n), 2.4f);
            r.goal.setStrength(i < 20 ? 0.7f : i < 60 ? 0.3f : 0.0f);
            r.step(dt);
            if (!r.body.asleep()) asleep = -1;
            else if (asleep < 0) asleep = (float)i * dt;
        }
        ++n;
        down += r.body.sense().at(Part::Chest).pos.y < 0.45f * r.rig.height ? 1 : 0;
        slept += asleep >= 0 ? 1 : 0;
        slowest = std::max(slowest, asleep);
        stretch = std::max(stretch, r.follow.stretch);
        drawn = std::max(drawn, r.drawn.v);
        joint = std::max(joint, r.jointErr.v);
        deep = std::max(deep, r.deep.v);
        if (r.jointErr.v * RAD2DEG > 5.0f)
            std::printf("        %s of %.0f, %.2f m, %.0f kg: %s %.1f deg past at %.2f s\n", who.name, who.spec.age, r.rig.height,
                        r.phys.mass, r.jointErr.who, r.jointErr.v * RAD2DEG, r.jointErr.at);
    }
    range(bindJoint, 0.0, 0.0, "deg, the bind pose outside a limit");
    range(bindDeep, 0.0, 0.002, "m, the bind pose in the ground");
    range(mass, 0.0, 0.001, "of their mass the parts miss");
    range(slim, 0.004, 0.05, "m, the thinnest part's half thickness");
    range(com, 0.0, 0.03, "m, the centre of mass off the middle, standing");
    range(down, n, n, "of them on the ground after 2.4 m/s");
    range(slept, n, n, "of them asleep within 7 s");
    range(slowest, 0.0, 5.0, "s, the last of them");
    range(stretch, 0.0, 0.001, "m, a bone's length changed");
    range(joint * RAD2DEG, 0.0, 5.0, "deg, a joint past its limit");
    range(drawn * RAD2DEG, 0.0, 5.0, "deg, a joint drawn past its limit");
    range(deep, 0.0, 0.03, "m, a part in the ground");
}

// ---------------------------------------------------------------- the bill ----
static void testCost() {
    std::printf("[sixteen bodies on one core]\n");
    using Clock = std::chrono::high_resolution_clock;
    const auto ms = [](Clock::time_point a, Clock::time_point b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
    for (int kind = 0; kind < 3; ++kind) {
        double best = 1.0e9;
        for (int again = 0; again < 5; ++again) {           // other programs run too: the least of five
            BodyStage st;
            st.build();
            std::vector<std::unique_ptr<Run>> who;
            const float dt = 1.0f / 60.0f;
            for (int i = 0; i < 16; ++i) {
                who.push_back(std::make_unique<Run>());
                Run& r = *who.back();
                r.init(st.phys, kBodies[i % 3]);
                Spot s = st.flat;
                s.at += Vec3(1.4f * (float)(i % 4) - 2.0f, 0, 1.4f * (float)(i / 4) - 3.0f);
                s.yaw = 0.4f * (float)i;
                const Pose p = standAt(r.rig, s);
                r.take(p, movedBack(r.rig, p, away(s.yaw) * 2.0f, dt), dt);
            }
            std::vector<double> took;
            const int skip = kind == 2 ? 360 : 5, last = kind == 2 ? 480 : 120;
            for (int f = 0; f < last; ++f) {
                const auto t0 = Clock::now();
                for (auto& r : who) {
                    r->goal.setStrength(kind == 2 ? 0.0f : 0.5f);
                    if (kind == 1)
                        for (int l = 0; l < 2; ++l) {
                            r->goal.reach[l].weight = 1.0f;
                            r->goal.reach[l].at = r->body.sense().com + Vec3(l ? 0.2f : -0.2f, -0.2f, 0.4f);
                        }
                    if (kind < 2) r->body.wake();
                    r->body.setGoal(r->goal);
                }
                st.phys.step(dt);
                for (auto& r : who) { r->body.sense(); r->body.writePose(r->pose); }
                if (f >= skip) took.push_back(ms(t0, Clock::now()));
            }
            std::sort(took.begin(), took.end());
            best = std::min(best, took[took.size() / 2]);
        }
        range(best, 0.0, kind == 2 ? 0.2 : kind == 1 ? 3.5 : 3.0, kind == 0 ? "ms a frame, falling and lying, kept awake"
                                              : kind == 1 ? "ms a frame, and both hands reaching" : "ms a frame, asleep");
    }
}

int main(int argc, char** argv) {
    struct Row { const char* name; void (*run)(); };
    const Row rows[] = { { "rest", testRest }, { "pile", testPile }, { "boxes", testBoxes },
                         { "corpse", testCorpse }, { "people", testPeople }, { "cost", testCost } };
    bool any = false;
    for (int i = 1; i < argc; ++i)
        for (const Row& r : rows)
            if (!std::strcmp(argv[i], r.name)) { r.run(); any = true; }
    if (!any)
        for (const Row& r : rows) r.run();
    if (g_fail) std::printf("\nFAILED (%d failures)\n", g_fail);
    else std::printf("\nall good\n");
    return g_fail ? 1 : 0;
}
