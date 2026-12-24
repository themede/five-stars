// =============================================================================
//  skeleton_gait_logic.cpp - anybody's walk, in numbers.
//
//  The row of docs/skeleton/PLAN.md (a two year old to a 2.05 m man, two people
//  of 75) and eight odd adults walk, run, turn, stop, crouch and stand. What is
//  checked is what the eye would catch: a shoe that slides, a foot under the
//  floor, a knee or an elbow drawn into a string or bent the wrong way, an arm
//  inside the body - and that a child of two takes a child's steps.
//
//    skeleton_gait_logic            the checks
//    skeleton_gait_logic --table    every number for every person as well
//    skeleton_gait_logic walk box   only these parts; run several at once to be
//                                   quick. Parts: measured walk jog sprint turns
//                                   stops crouch stand sideways chair passenger
//                                   driver tread crawl glide box ready rifle pistol
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include
//        tests\skeleton_gait_logic.cpp src\anim\Locomotion.cpp src\anim\BodyFit.cpp
//        src\anim\Seated.cpp src\anim\Swim.cpp src\anim\WeaponHold.cpp
//        src\anim\BodyPlan.cpp src\anim\Skeleton.cpp src\render\MeshBuilder.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        /Fobuild\tobj\ /Fe:build\skeleton_gait_logic.exe
// =============================================================================
#include <cstring>
#include "skeleton_gait.h"

using namespace pm;

static int  failures = 0, checks = 0;
static bool table = false;
static std::vector<std::string> only;            // parts named on the command line; none = all
static bool wanted(const std::string& part) {
    return only.empty() || std::find(only.begin(), only.end(), part) != only.end();
}

static void check(bool ok, const char* what, double v, const std::string& who = std::string()) {
    ++checks;
    if (!ok) { ++failures; std::printf("  FAIL  %-52s %9.4f  %s\n", what, v, who.c_str()); }
    else if (who.empty()) std::printf("  ok    %-52s %9.4f\n", what, v);
}

// ---------------------------------------------------------------------------
static void testMeasuredWalk() {
    std::printf("[step length and cadence against the measured ones]\n");
    float worst = 0;
    for (const GaitStudy& s : gaitStudies()) {
        BodySpec who; who.age = s.age; who.height = s.height; who.female = s.female;
        HumanRig rig; rig.build(planFor(who));
        TestPace pace = paceOf(rig); pace.walk = s.speed;
        GaitWalker w; w.init(rig, &pace);
        const GaitMetrics g = measureGait(w, 60, 4.0f, 40.0f, [](float) { GaitCommand c; c.dir = Vec3(0, 0, 1); return c; }, false);
        const float off = g.step() / s.step - 1.0f;
        std::printf("      %4.1f y %.2f m, %.2f m/s: step %.3f (measured %.3f), %3.0f a minute (%3.0f), %+5.1f%%  width %.3f  down %.0f%%  %s\n",
                    s.age, rig.height, g.distance / g.time, g.step(), s.step, g.cadence(), 60.0f * s.speed / s.step, off * 100.0f,
                    g.width, g.stance * 100.0f, s.who);
        // The adult is what he was; his step is a little short of the measured
        // one and may not change here (motion.md says by how much).
        if (s.age < 18.0f) worst = std::max(worst, std::fabs(off));
    }
    check(worst < 0.10f, "a child's step and cadence are off by, share", worst);
}

// ---------------------------------------------------------------------------
struct Worst {
    float v = -999; std::string who;
    float adult = -999;
    void take(float x, const std::string& n) {
        if (n[0] == 'b' && n[1] == 'u') { adult = std::max(adult, x); return; }
        if (x > v) { v = x; who = n; }
    }
    // asAdult: nobody has to be better than the game's adult, only not worse.
    void say(const char* scene, const char* what, float limit, float sign = 1.0f, bool asAdult = false) const {
        if (who.empty()) return;
        char line[96]; std::snprintf(line, sizeof line, "%s: %s", scene, what);
        if (asAdult && adult > -900) limit = std::max(limit, adult * 1.25f);
        check(v < limit, line, sign * v);
        std::printf("            worst: %-28s", who.c_str());
        if (adult > -900) std::printf(" the adult of build(1.79), as he is: %.4f", sign * adult);
        std::printf("\n");
    }
};
static std::vector<GaitPerson> everybody() {
    std::vector<GaitPerson> r = gaitRow();
    r.insert(r.begin(), gaitAdult());
    return r;
}

// ---------------------------------------------------------------------------
struct Scene {
    const char* name; float settle, seconds;
    std::function<GaitCommand(float)> drive;
    bool still;                              // hardly anything moves: no step checks
};

static std::vector<Scene> scenes() {
    std::vector<Scene> s;
    const auto ahead = [](int gait) { return [gait](float) { GaitCommand c; c.dir = Vec3(0, 0, 1); c.gait = gait; return c; }; };
    s.push_back({ "walk", 3, 5, ahead(0), false });
    s.push_back({ "jog", 3, 4, ahead(1), false });
    s.push_back({ "sprint", 4, 4, ahead(2), false });
    s.push_back({ "turns", 1, 9, [](float t) {
        GaitCommand c; c.gait = t < 6 ? 0 : 1;
        const float a = t < 3 ? 0.9f * t : (t < 6 ? 2.7f - 1.4f * (t - 3) : (std::fmod(t, 2.0f) < 1 ? 1.5f : -0.4f));
        c.dir = Vec3(std::sin(a), 0, std::cos(a)); return c; }, false });
    s.push_back({ "stops", 0.5f, 9, [](float t) {
        GaitCommand c; const float u = std::fmod(t, 3.0f);
        c.gait = t < 3 ? 0 : (t < 6 ? 1 : 2);
        if (u < 1.7f) c.dir = Vec3(0, 0, 1);
        return c; }, false });
    s.push_back({ "crouch", 0.5f, 7, [](float t) {
        GaitCommand c; c.crouch = t > 0.8f && t < 6.0f;
        if (t > 2.4f && t < 4.8f) c.dir = Vec3(0, 0, 1);
        return c; }, false });
    s.push_back({ "stand", 1, 12, [](float) { return GaitCommand(); }, true });
    return s;
}

static void testRow() {
    std::printf("[the row: walk, jog, sprint, turns, stops, crouch, stand at 30, 60 and 144 fps]\n");
    const std::vector<GaitPerson> row = everybody();
    std::vector<const GaitPerson*> all;
    for (const GaitPerson& p : row) all.push_back(&p);

    for (const Scene& sc : scenes()) {
        if (!wanted(sc.name)) continue;
        Worst slip, sink, back, str, elbStr, elbBack, arm, miss, drop, air;
        if (table) std::printf("  %-7s %-12s   fps  slip   sink   knee min..max back   elbow min..max   arm in      miss   drop   step  /min  width down shake swing hand  hipX headX headY\n", sc.name, "");
        for (const GaitPerson* p : all)
            for (int hz : { 30, 60, 144 }) {
                GaitWalker w; w.init(p->rig);
                const GaitMetrics g = measureGait(w, hz, sc.settle, sc.seconds, sc.drive);
                char tag[64]; std::snprintf(tag, sizeof tag, "%s at %d fps", p->name.c_str(), hz);
                const float k = p->rig.legScale;
                if (table)
                    std::printf("          %-12s   %3d %.4f %.4f   %4.0f %4.0f %.4f   %4.0f %4.0f   %+.4f @%-2d %.4f %.3f  %.3f %4.0f  %.3f %2.0f%% %5.2f %.3f %+.2f %.3f %.3f %.3f\n",
                                p->name.c_str(), hz, g.slip, g.sink, g.kneeMin * RAD2DEG, g.kneeMax * RAD2DEG, g.kneeBack,
                                g.elbowMin * RAD2DEG, g.elbowMax * RAD2DEG, g.armIn, g.armWhere, g.ankleMiss, g.dropMax / p->rig.hipHeight,
                                g.step(), g.cadence(), g.width, g.stance * 100, g.shake, g.swing, g.handHigh, g.hipX, g.headX, g.headY);
                check(g.finite, "every joint is a number", 0, g.finite ? "all" : tag);
                slip.take(g.slip, tag); sink.take(g.sink / k, tag); back.take(g.kneeBack / k, tag);
                str.take(-g.kneeMin * RAD2DEG, tag); elbStr.take(-g.elbowMin * RAD2DEG, tag); elbBack.take(g.elbowBack, tag);
                arm.take(g.armIn / p->rig.armScale, tag); miss.take(g.ankleMiss, tag); air.take(g.airMiss / p->rig.legScale, tag); drop.take(g.dropMax / p->rig.hipHeight, tag);
            }
        const auto say = [&](const char* what, const Worst& b, float limit, float sign = 1.0f) { b.say(sc.name, what, limit, sign); };
        say("a sole slides per stance, m", slip, 0.04f);
        say("a sole goes under the floor, m by leg", sink, 0.012f);
        say("a knee bends backwards, m by leg", back, 0.004f);
        say("the straightest knee, deg", str, -3.0f, -1.0f);
        say("the straightest elbow, deg", elbStr, -5.0f, -1.0f);
        say("an elbow bends backwards, sine", elbBack, 0.02f);
        say("an arm is inside the body, m by arm", arm, 0.05f);
        say("a standing ankle misses its place, m", miss, 0.01f);
        say("a foot in the air falls short of its path, m by leg", air, 0.05f);
        say("the hips come down, share of the leg", drop, sc.name[0] == 'c' ? 0.52f : 0.30f);
    }
}

// Fists up or a gun at the shoulder, the body faces one way and goes another. The
// foot a man pushes off with is a hip's breadth behind before he moves at all, and
// that was once taken for a leg at its reach. The other foot, just landing, then made
// room for a step not yet taken: 20 cm in one frame, and the hips fell after it.
static void testSideways() {
    if (!wanted("sideways")) return;
    std::printf("[sideways, the body held facing ahead, at a walk and a jog]\n");
    Worst foot, hips;
    for (const GaitPerson& p : everybody())
        for (int gait : { 0, 1 }) for (float side : { -1.0f, 1.0f }) for (int hz : { 30, 60, 144 }) {
            GaitWalker w; w.init(p.rig);
            w.body.setAimLock(true, 0.0f);
            char tag[64]; std::snprintf(tag, sizeof tag, "%s, gait %d to the %s at %d fps", p.name.c_str(), gait, side < 0 ? "left" : "right", hz);
            Vec3 was[2]; float y1 = 0;
            for (int i = 0; i < 5 * hz; ++i) {
                GaitCommand g; g.gait = gait;
                if (i > hz / 2) g.dir = Vec3(side, 0, 0);
                w.step(1.0f / (float)hz, g);
                const float y = w.pose.worldPos[(size_t)w.rig.pelvis].y;
                for (int s = 0; s < 2; ++s) {
                    const Vec3 c = w.loco.legDebug(s).contact;
                    if (i > 2) foot.take(lengthXZ(c - was[s]) * (float)hz / std::sqrt(w.rig.legScale), tag);
                    was[s] = c;
                }
                if (i > 2) hips.take(std::fabs(y - y1) * (float)hz / std::sqrt(w.rig.legScale), tag);
                y1 = y;
            }
        }
    foot.say("sideways", "the fastest foot, m/s by the root of the leg", 8.0f);
    hips.say("sideways", "the hips rise or fall, m/s by the root of the leg", 2.0f);
}

static void sayJoints(const char* scene, const Worst& kb, const Worst& ks, const Worst& eb, const Worst& es, const Worst& arm, bool asAdult = false) {
    kb.say(scene, "a knee bends backwards, sine", 0.02f);
    ks.say(scene, "the straightest knee, deg", -3.0f, -1.0f);
    eb.say(scene, "an elbow bends backwards, sine", 0.02f);
    es.say(scene, "the straightest elbow, deg", -5.0f, -1.0f);
    arm.say(scene, "an arm is inside the body, m by arm", 0.03f, 1.0f, asAdult);
}

static void testSitting() {
    std::printf("[sitting: a chair, a passenger's seat, the driver's]\n");
    const char* const names[3] = { "chair", "passenger", "driver" };
    const std::vector<GaitPerson> row = everybody();
    const GaitMesh& m = gaitMesh();
    for (int kind = 0; kind < 3; ++kind) {
        if (!wanted(names[kind])) continue;
        Worst kb, ks, eb, es, arm, sink, seat, lift, back, off, grip, rest, door;
        for (const GaitPerson& p : row) {
            if (kind == 2 && p.child()) continue;
            for (int hz : { 30, 60, 144 }) {
                char tag[64]; std::snprintf(tag, sizeof tag, "%s at %d fps", p.name.c_str(), hz);
                GaitWalker w; w.init(p.rig);
                SeatedPose sp; sp.init(&w.rig);
                PoseCheck c; float under = 0, behind = 0, away = 0, hang = 0, miss = 0, foot = 0, knee = 0;
                const int n = 6 * hz;
                for (int i = 0; i < n; ++i) {
                    const Sitting k = sittingOn((SitOn)kind, w.rig, (float)i / (float)hz);
                    sp.update(k.seat, 1.0f / (float)hz, w.pose);
                    if (i < hz || i % std::max(1, hz / 10)) continue;
                    c.take(w);
                    // The skin against the cushion and the backrest.
                    float lowest = 9, last = 9;
                    for (int v : m.trunk) {
                        const Vec3 q = w.skinned(v);
                        if (q.y < k.cushion + 0.25f) lowest = std::min(lowest, q.y);
                        last = std::min(last, q.z - k.back + (q.y - k.cushion) * std::tan(k.seat.recline));
                    }
                    const float front = k.back + 0.115f + k.seat.edge;      // past it nothing holds the thigh
                    for (int s = 0; s < 2; ++s) for (int v : m.thigh[s]) {
                        const Vec3 q = w.skinned(v);
                        if (q.z < front) lowest = std::min(lowest, q.y);
                    }
                    under = std::max(under, k.cushion - lowest); away = std::max(away, lowest - k.cushion);
                    behind = std::max(behind, -last); hang = std::max(sp.dangling(0), sp.dangling(1));
                    if (kind == 2) for (int s = 0; s < 2; ++s)
                        miss = std::max(miss, length(w.pose.worldPos[(size_t)w.rig.hand[s]] - sp.gripPoint(k.seat, s == 0)));
                    if (kind == 2) for (int s = 0; s < 2; ++s) knee = std::max(knee, std::fabs(w.pose.worldPos[(size_t)w.rig.calf[s]].x - k.seat.hip.x));
                    if (hang <= 0.0f) foot = std::max(foot, length(w.pose.worldPos[(size_t)w.rig.foot[0]] - k.seat.pedal[0]));
                    sink.take(k.floor - c.low, tag);
                }
                check(c.finite, "every joint is a number", 0, c.finite ? "all" : tag);
                if (table && hz == 60)
                    std::printf("          %-9s %-12s hangs %.2f  knee %4.0f elbow %4.0f  arm in %+.4f @%d  under seat %+.3f above %+.3f behind %+.3f  sole %+.3f  grip %.3f foot %.3f  knee out %.3f\n",
                                names[kind], p.name.c_str(), hang, c.kneeMin * RAD2DEG, c.elbowMin * RAD2DEG, c.armIn, c.armWhere, under, away, behind,
                                sittingOn((SitOn)kind, w.rig).floor - c.low, miss, foot, knee);
                kb.take(c.kneeBack, tag); ks.take(-c.kneeMin * RAD2DEG, tag); eb.take(c.elbowBack, tag); es.take(-c.elbowMin * RAD2DEG, tag);
                arm.take(c.armIn / p.rig.armScale, tag); seat.take(under / std::max(p.rig.scale, 1.0f), tag); lift.take(away, tag); back.take(behind, tag);
                if (kind == 2) { grip.take(miss, tag); door.take(knee, tag); }
                if (kind != 2) rest.take(foot, tag);          // a driver's heel is on it, not the ankle
                // Who is short enough hangs, who is tall enough does not.
                if (kind == 0) off.take(p.rig.height < 1.30f ? 1.0f - hang : (p.rig.legScale > 1.0f ? hang : 0.0f), tag);
            }
        }
        const char* s = names[kind];
        sayJoints(s, kb, ks, eb, es, arm, kind != 0);
        sink.say(s, "a sole goes under the floor, m", 0.025f);
        seat.say(s, "sunk into the cushion, m", 0.035f, 1.0f, true);
        lift.say(s, "floats over the cushion, m", 0.020f);
        back.say(s, "sunk into the backrest, m", 0.035f);
        rest.say(s, "a resting foot misses its place, m", 0.010f);
        off.say(s, "short legs hang and long ones do not, off by", 0.05f);
        grip.say(s, "a hand misses the rim, m", 0.020f);
        door.say(s, "a knee is out towards the door, m", 0.375f);
    }
}

static void testWater() {
    std::printf("[in the water: treading, crawl, glide]\n");
    const char* const names[3] = { "tread", "crawl", "glide" };
    const std::vector<GaitPerson> row = everybody();
    for (int how = 0; how < 3; ++how) {
        if (!wanted(names[how])) continue;
        Worst kb, ks, eb, es, arm, miss;
        for (const GaitPerson& p : row)
            for (int hz : { 30, 60, 144 }) {
                char tag[64]; std::snprintf(tag, sizeof tag, "%s at %d fps", p.name.c_str(), hz);
                GaitWalker w; w.init(p.rig);
                SwimPose sw; sw.init(&w.rig);
                PoseCheck c; float off = 0;
                for (int i = 0; i < 6 * hz; ++i) {
                    sw.update(swimAt(w.rig, how, (float)i / (float)hz), 1.0f / (float)hz, w.pose);
                    if (i < hz || i % std::max(1, hz / 15)) continue;
                    c.take(w);
                    for (int s = 0; s < 2; ++s) off = std::max(off, length(sw.handPoint(s) - w.pose.worldPos[(size_t)w.rig.hand[s]]));
                }
                check(c.finite, "every joint is a number", 0, c.finite ? "all" : tag);
                if (table && hz == 60)
                    std::printf("          %-9s %-12s knee %4.0f elbow %4.0f  arm in %+.4f @%d  hand off %.3f\n",
                                names[how], p.name.c_str(), c.kneeMin * RAD2DEG, c.elbowMin * RAD2DEG, c.armIn, c.armWhere, off);
                kb.take(c.kneeBack, tag); ks.take(-c.kneeMin * RAD2DEG, tag); eb.take(c.elbowBack, tag); es.take(-c.elbowMin * RAD2DEG, tag);
                arm.take(c.armIn / p.rig.armScale, tag); miss.take(off / p.rig.armReach, tag);
            }
        sayJoints(names[how], kb, Worst(), eb, es, arm);
        miss.say(names[how], "a hand is off its path, share of the arm", 0.08f);
    }
}

static void testHolding() {
    std::printf("[a thing in both hands: a box for everybody, a weapon for grown people only]\n");
    const std::vector<GaitPerson> row = everybody();
    const char* const names[4] = { "box", "rifle ready", "rifle aimed", "pistol aimed" };
    const char* const parts[4] = { "box", "ready", "rifle", "pistol" };
    for (int what = 0; what < 4; ++what) {
        if (!wanted(parts[what])) continue;
        Worst kb, ks, eb, es, arm, miss, slide;
        for (const GaitPerson& p : row) {
            if (what && p.child()) continue;
            for (int hz : { 30, 60, 144 }) {
                char tag[64]; std::snprintf(tag, sizeof tag, "%s at %d fps", p.name.c_str(), hz);
                GaitWalker w; w.init(p.rig);
                WeaponGrip g = what ? WeaponGrip() : WeaponGrip::thing(Vec3(0.11f, 0.09f, 0.09f));
                if (what == 3) { g.longGun = false; g.left = Vec3(-0.012f, -0.055f, -0.015f); g.leftAxis = Vec3(0, 1.0f, 0.28f); g.leftPalm = Vec3(1, 0, 0); }
                WeaponHold h; h.init(&w.rig);
                PoseCheck c; float off = 0, back = 0;
                for (int i = 0; i < 9 * hz; ++i) {
                    const float t = (float)i / (float)hz;
                    GaitCommand go; go.gait = t < 5 ? 0 : 1; go.crouch = t > 7;
                    if (t > 1.5f) go.dir = Vec3(0, 0, 1);
                    w.step(1.0f / (float)hz, go);
                    WeaponHoldInput in; in.armed = in.hands = true; in.aim = what > 1 ? 1.0f : 0.0f;
                    const float yaw = 0.5f * std::sin(t * 1.1f), pitch = 0.5f * std::sin(t * 0.7f);
                    in.aimDir = Vec3(std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch));
                    h.update(1.0f / (float)hz, in, g, w.pose);
                    if (t < 1 || i % std::max(1, hz / 10)) continue;
                    c.take(w); off = std::max(off, holdMiss(w.rig, w.pose, h, g)); back = std::max(back, h.leftSlide());
                }
                check(c.finite, "every joint is a number", 0, c.finite ? "all" : tag);
                if (table && hz == 60)
                    std::printf("          %-12s %-12s elbow %4.0f  arm in %+.4f @%d  hand off %.3f  slides %.3f\n",
                                names[what], p.name.c_str(), c.elbowMin * RAD2DEG, c.armIn, c.armWhere, off, back);
                eb.take(c.elbowBack, tag); es.take(-c.elbowMin * RAD2DEG, tag);
                arm.take(c.armIn / p.rig.armScale, tag); miss.take(off, tag);
            }
        }
        sayJoints(names[what], kb, ks, eb, es, arm, what > 0);
        miss.say(names[what], "a hand misses its place on it, m", 0.010f);
    }
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--table")) table = true;
        else only.push_back(argv[i]);
    }
    if (wanted("measured")) testMeasuredWalk();
    testRow();
    testSideways();
    testSitting();
    testWater();
    testHolding();
    std::printf("\n%s (%d failures of %d)\n", failures ? "FAILED" : "all good", failures, checks);
    return failures ? 1 : 0;
}
