// =============================================================================
//  vehicle_entry.cpp - getting in is a path, not a teleport.
//
//  The game used to press F and snap the body into the seat. This module is
//  the second and a half in between: the door opens because the hand pulls
//  it, one foot is always planted, and the last half of getting in IS the
//  seated pose so the handover cannot pop.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\vehicle_entry.cpp
//        src\anim\VehicleEntry.cpp src\anim\Seated.cpp src\anim\Skeleton.cpp
//        /Fobuild\tobj\ /Fe:build\vehicle_entry.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/anim/VehicleEntry.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}
static void checkRange(double v, double lo, double hi, const char* what) {
    check(v >= lo && v <= hi, what, v);
}
static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

static const float kCg = 0.44f;

static SeatRig sportsSeat(float yaw = 0.0f) {
    const Cockpit c = cockpitFor(kCg, 0.12f, 1.90f);
    SeatRig s;
    s.bodyRot = Quat::rotY(yaw);
    const Vec3 origin(0.0f, kCg, 0.0f);
    auto W = [&](const Vec3& local) { return origin + rotate(s.bodyRot, local); };
    s.hip = W(c.hip);
    s.wheelHub = W(c.wheelHub);
    s.wheelRot = s.bodyRot * c.wheelRot;
    s.wheelRadius = c.wheelRadius;
    s.pedal[0] = W(c.pedal[0]);
    s.pedal[1] = W(c.pedal[1]);
    return s;
}

// A left-hand door on the sports car, shut, in the same frame as sportsSeat().
static Doorway leftDoor(const SeatRig& s) {
    Doorway d;
    d.bodyRot = s.bodyRot;
    d.leftSide = true;
    d.groundY = 0.0f;
    d.openAngle = 1.05f;
    d.hingeAxis = Vec3(0, 1, 0);
    const Vec3 origin(0.0f, kCg, 0.0f);
    auto W = [&](const Vec3& local) { return origin + rotate(s.bodyRot, local); };
    d.hinge       = W(Vec3(-0.84f, 0.10f,  0.38f));
    d.handleOuter = W(Vec3(-0.96f, 0.18f, -0.02f));
    d.handleInner = W(Vec3(-0.68f, 0.18f, -0.02f));
    d.sill        = W(Vec3(-0.80f, -0.28f,  0.00f));
    d.roofGrab    = W(Vec3(-0.70f,  0.52f,  0.10f));
    d.standSpot   = Vec3(-1.55f, 0.0f, 0.10f);
    return d;
}

static void run(VehicleEntry& e, const Doorway& d, SeatedPose& sp, const SeatRig& s,
                Pose& seated, Pose& out, float seconds, float dt = 1.0f / 120.0f) {
    const int n = (int)(seconds / dt + 0.5f);
    for (int i = 0; i < n; ++i) {
        sp.update(s, dt, seated);
        e.update(dt, d, s, seated, out);
    }
}

int main() {
    HumanRig rig;
    rig.build();
    Pose seated, out;
    seated.init(rig.skel);
    out.init(rig.skel);

    SeatedPose sp;
    sp.init(&rig);
    VehicleEntry entry;
    entry.init(&rig);

    SeatRig s = sportsSeat();
    Doorway d = leftDoor(s);
    const Vec3 start(-2.4f, 0.0f, 0.35f);

    // --------------------------------------------------------------- enter --
    std::printf("[enter is a path]\n");
    entry.beginEnter(d, start, 0.40f);
    check(entry.active(), "starts active", entry.active() ? 1.0 : 0.0);
    check(!entry.inSeat(), "not in the seat on the first frame", entry.inSeat() ? 1.0 : 0.0);
    check(entry.entering(), "the move is an enter", entry.entering() ? 1.0 : 0.0);

    run(entry, d, sp, s, seated, out, 0.08f);
    check(entry.stage() == EntryStage::OpenDoor, "still opening the door", (double)entry.stage());
    check(entry.doorAngle() < 0.20f, "door has barely moved", entry.doorAngle());
    check(lengthXZ(entry.feet() - start) > 0.04f, "feet have started walking in",
          lengthXZ(entry.feet() - start));

    // Through the open, into the cabin.
    run(entry, d, sp, s, seated, out, entry.cfg.openTime);
    check(entry.stage() == EntryStage::GetIn, "then steps in", (double)entry.stage());
    checkRange(entry.doorAngle(), 0.85f, 1.15f, "door is open while stepping in");

    run(entry, d, sp, s, seated, out, entry.cfg.getInTime);
    check(entry.inSeat(), "in the seat before the door is shut", entry.inSeat() ? 1.0 : 0.0);
    check(entry.active(), "still pulling the door", entry.active() ? 1.0 : 0.0);

    run(entry, d, sp, s, seated, out, entry.cfg.pullTime + 0.05f);
    check(!entry.active(), "enter finishes", entry.active() ? 1.0 : 0.0);
    check(entry.inSeat(), "and leaves the body in the seat", entry.inSeat() ? 1.0 : 0.0);
    check(entry.doorAngle() < 0.05f, "door is shut", entry.doorAngle());
    check(entry.consumeFinished(), "one finished pulse", 1.0);
    check(!entry.consumeFinished(), "which clears itself", 0.0);

    std::printf("[handover is the seated pose]\n");
    const float hipErr = length(out.worldPos[rig.pelvis] - s.hip);
    check(hipErr < 0.08f, "pelvis is on the seat at the end", hipErr);
    check(length(out.worldPos[rig.hand[1]] - sp.gripPoint(s, false)) < 0.08f,
          "right hand is on the rim",
          length(out.worldPos[rig.hand[1]] - sp.gripPoint(s, false)));

    // ---------------------------------------------------------- the door --
    std::printf("[the door follows the hand]\n");
    entry.reset();
    entry.beginEnter(d, d.standSpot, 1.57f);
    run(entry, d, sp, s, seated, out, entry.cfg.openTime * 0.70f);
    const Vec3 handle = d.hinge + rotate(Quat::axisAngle(d.hingeAxis, entry.doorAngle()),
                                         d.handleOuter - d.hinge);
    const float handErr = length(out.worldPos[rig.hand[0]] - handle);
    check(handErr < 0.12f, "left palm sits on the moving handle", handErr);
    check(entry.doorAngle() > 0.35f, "and the door has actually opened", entry.doorAngle());

    // ----------------------------------------------- one foot at a time --
    std::printf("[one foot at a time]\n");
    entry.reset();
    entry.beginEnter(d, d.standSpot, 1.57f);
    run(entry, d, sp, s, seated, out, entry.cfg.openTime + entry.cfg.getInTime * 0.25f);
    const Vec3 lead = out.worldPos[rig.foot[1]];    // right foot goes in first
    const Vec3 trail = out.worldPos[rig.foot[0]];
    const float leadIn = lead.x - d.standSpot.x;
    const float trailIn = trail.x - d.standSpot.x;
    check(leadIn > trailIn + 0.08f, "lead foot is further into the car",
          leadIn - trailIn);
    check(std::fabs(trail.x - d.standSpot.x) < 0.28f,
          "trail foot is still planted outside",
          std::fabs(trail.x - d.standSpot.x));

    // --------------------------------------------------------------- exit --
    std::printf("[exit puts the body back outside]\n");
    entry.reset();
    entry.beginEnter(d, d.standSpot, 1.57f);
    run(entry, d, sp, s, seated, out,
        entry.cfg.openTime + entry.cfg.getInTime + entry.cfg.pullTime + 0.05f);
    check(entry.inSeat(), "starting the exit from the seat", entry.inSeat() ? 1.0 : 0.0);

    entry.beginExit(d);
    check(entry.active(), "exit starts", entry.active() ? 1.0 : 0.0);
    check(!entry.inSeat(), "and the seat is free immediately", entry.inSeat() ? 1.0 : 0.0);
    check(!entry.entering(), "the move is an exit", entry.entering() ? 1.0 : 0.0);

    run(entry, d, sp, s, seated, out,
        entry.cfg.pushTime + entry.cfg.getOutTime + entry.cfg.shutTime + 0.08f);
    check(!entry.active(), "exit finishes", entry.active() ? 1.0 : 0.0);
    check(!entry.inSeat(), "body is not in the seat", entry.inSeat() ? 1.0 : 0.0);
    check(lengthXZ(entry.feet() - d.standSpot) < 0.25f, "feet are at the stand spot",
          lengthXZ(entry.feet() - d.standSpot));
    check(entry.doorAngle() < 0.05f, "door is shut behind them", entry.doorAngle());
    check(entry.consumeFinished(), "finished pulse on the way out", 1.0);

    // ----------------------------------------------------------- no door --
    std::printf("[no door, still gets in]\n");
    Doorway bare = d;
    bare.openAngle = 0.0f;
    entry.reset();
    entry.beginEnter(bare, d.standSpot, 1.57f);
    run(entry, bare, sp, s, seated, out, entry.cfg.openTime + entry.cfg.getInTime + 0.05f);
    check(entry.inSeat(), "in the seat without a door to pull", entry.inSeat() ? 1.0 : 0.0);
    check(entry.doorAngle() < 0.01f, "door angle stays at zero", entry.doorAngle());

    // --------------------------------------------------- doorway helper --
    std::printf("[doorwayFor matches the cockpit]\n");
    const Doorway built = doorwayFor(Vec3(0.0f, kCg, 0.0f), Quat::identity(),
                                     kCg, 0.12f, 1.90f, 4.32f, true);
    check(built.leftSide && built.openAngle > 0.5f, "left door, opens", built.openAngle);
    check(built.standSpot.x < -1.2f, "stand spot is outside the left sill", built.standSpot.x);
    check(built.handleOuter.x < built.handleInner.x,
          "outer handle is further left than the inner",
          built.handleOuter.x - built.handleInner.x);
    check(std::fabs(built.groundY) < 0.01f, "ground is at the tyres", built.groundY);

    // --------------------------------------------------------- timestep --
    std::printf("[frame rate]\n");
    auto fullEnter = [&](float dt) {
        VehicleEntry e;
        e.init(&rig);
        SeatedPose p;
        p.init(&rig);
        Pose a, b;
        a.init(rig.skel);
        b.init(rig.skel);
        e.beginEnter(d, start, 0.40f);
        const float total = e.cfg.openTime + e.cfg.getInTime + e.cfg.pullTime + 0.10f;
        run(e, d, p, s, a, b, total, dt);
        return e.inSeat() && !e.active() && e.doorAngle() < 0.06f;
    };
    check(fullEnter(1.0f / 30.0f), "30 Hz still sits and shuts the door", 1.0);
    check(fullEnter(1.0f / 144.0f), "144 Hz does the same", 1.0);

    bool allFinite = true;
    for (int i = 0; i < rig.skel.count(); ++i)
        allFinite = allFinite && finite3(out.worldPos[i]);
    check(allFinite, "every bone is a number", allFinite ? 1.0 : 0.0);

    if (g_fail) {
        std::printf("\n%d FAILED\n", g_fail);
        return 1;
    }
    std::printf("\nall passed\n");
    return 0;
}
