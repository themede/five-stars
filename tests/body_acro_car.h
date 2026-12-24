// =============================================================================
//  body_acro_car.h - the car part of tests/body_acro.cpp (included by it):
//  over a bonnet, and out of a door on the move.
// =============================================================================
#pragma once
#include "../src/body/HoodSlide.h"

struct HoodTry {
    int   gait = 2;
    float angle = 0.0f;              // of the car, degrees off square
    float car = 0.0f;                // m/s
    float at = 1.15f;                // feet to the metal
    float top = 0.86f;
    float wide = 1.80f;
    float brakeAt = -1.0f;           // the car starts hard at this time
    Vec3  origin;
};
struct HoodRun {
    Watch watch;
    bool  began = false;
    HoodEnd end = HoodEnd::None;
    float in = 0, out = 0, seconds = 0;
    float sunk = 0; int sunkPart = 0; float sunkAt = 0;       // skin in the metal
    float hipGap = 0, handGap = 0;   // highest the lowest skin of the seat / the hand rides
    float handTime = 0;              // s the hand was on the metal
    float carried = 0;               // sideways, of the way the car went meanwhile
    float slip = 0;                  // of the landing foot
    std::vector<Vec3> hip;
};

static HoodRun runHood(const BodyRow& b, float fps, const HoodTry& c) {
    HoodRun r;
    Someone who;
    who.init(b.h, b.m);
    who.go(1.63f, Vec3(0, 0, 1), c.gait);
    const Vec3 ran = who.ctrl.state().pos;
    acro::shift(who.pose, who.rig, c.origin - Vec3(ran.x, 0, ran.z));
    const Vec3 v = who.ctrl.state().velocity;
    Bonnet bon;
    bon.half = Vec3(0.5f * c.wide, 0.5f * (c.top - 0.2f), 0.75f);
    bon.yaw = HALF_PI + c.angle * DEG2RAD;
    bon.vel = acro::yawFwd(bon.yaw) * c.car;
    const float lead = (c.at + 0.3f) / std::max(v.z, 1.0f);
    bon.centre = c.origin + Vec3(0, c.top - bon.half.y, c.at + 0.5f * c.wide) - bon.vel * lead;
    AcroWorld w;
    HoodSlide sl;
    sl.init(&who.rig, who.phys);
    const BonnetOffer o = findBonnet(c.origin, v, 0.0f, who.rig, bon, w);
    if (!sl.begin(o, bon, who.pose, v)) return r;
    r.began = true;
    r.in = lengthXZ(v);
    r.watch.init(g_mesh, who.rig);
    Pose p = who.pose;
    const float dt = 1.0f / fps;
    float t = 0.0f, nextHip = 0.1f;
    Vec3 hip0; bool haveHip0 = false;
    while (t < 3.0f && sl.active()) {
        t += dt;
        if (c.brakeAt >= 0.0f && t > c.brakeAt) bon.vel += acro::yawFwd(bon.yaw) * (14.0f * dt);
        bon.centre += bon.vel * dt;
        sl.update(dt, bon, w, p);
        r.watch.frame(p, dt, w, 5);
        // Skin against the bonnet, in its own frame.
        const Vec3 ax = acro::yawRight(bon.yaw), az = acro::yawFwd(bon.yaw);
        std::vector<Mat4> mats;
        p.skinningMatrices(g_mesh.rig.skel, who.rig.scale, mats);
        float seat = 1e9f, hand = 1e9f, sunk = 0; int sp = 0;
        const int d = sl.side();
        for (size_t i = 0; i < g_mesh.mesh.verts.size(); i += 2) {
            const SkinVertex& sv = g_mesh.mesh.verts[i];
            Vec3 q;
            for (int k = 0; k < 4; ++k)
                if (sv.weight[k]) q += transformPoint(mats[sv.bone[k]], sv.pos) * ((float)sv.weight[k] / 255.0f);
            const Vec3 e = q - bon.centre;
            const float x = dot(e, ax), z = dot(e, az), dx = bon.half.x - std::fabs(x), dz = bon.half.z - std::fabs(z), dy = bon.half.y - e.y;
            if (dx <= 0 || dz <= 0) continue;
            const int part = g_mesh.part[i];
            if (part == idx(Part::Pelvis) || part == idx(Part::ThighL) || part == idx(Part::ThighR)) seat = std::min(seat, -dy);
            if (part == idx(sided(Part::HandL, d))) hand = std::min(hand, -dy);
            const float in = std::min({ dx, dz, dy });
            if (in > sunk) { sunk = in; sp = part; }
        }
        if (sunk > r.sunk) { r.sunk = sunk; r.sunkPart = sp; r.sunkAt = t; }
        const Vec3 hp = p.worldPos[(size_t)who.rig.pelvis];
        if (sl.stage() == HoodStage::Slide) {
            if (!haveHip0) { hip0 = hp - bon.centre; haveHip0 = true; }
            r.hipGap = std::max(r.hipGap, seat);
            r.carried = std::max(r.carried, std::fabs(dot(hp - bon.centre - hip0, az) - 0.0f));
            if (hand < 0.02f) r.handTime += dt;
        }
        if (t + 1e-4f >= nextHip) { r.hip.push_back(hp - c.origin); nextHip += 0.1f; }
        if (g_trace) {
            std::printf("%.3f %-6s hip %.3f %.3f %.3f  sunk %.3f %-9s seat %.3f hand %.3f ground %.3f %-8s pop %.3f %-10s", t, hoodStageName(sl.stage()), hp.x, hp.y, hp.z,
                        sunk, sunk > 0.004f ? partName((Part)sp) : "", seat > 9 ? 9 : seat, hand > 9 ? 9 : hand, r.watch.lowestNow, "",
                        r.watch.popNow, r.watch.popNow > 0.01f ? who.rig.skel.bones[(size_t)r.watch.popBoneNow].name.c_str() : "");
            if (g_leg >= 0) {
                const int i = g_leg & 1;
                for (int q : { g_leg < 2 ? who.rig.thigh[i] : who.rig.upperarm[i], g_leg < 2 ? who.rig.calf[i] : who.rig.lowerarm[i], g_leg < 2 ? who.rig.foot[i] : who.rig.hand[i] }) {
                    const Vec3 u = p.worldPos[(size_t)q];
                    std::printf(" | %.3f %.3f %.3f", u.x, u.y, u.z);
                }
            }
            std::printf("\n");
        }
    }
    r.seconds = t;
    r.end = sl.consumeFinished() ? sl.end() : HoodEnd::None;
    r.out = lengthXZ(sl.velocity());
    return r;
}

static void testHood() {
    std::printf("== over a bonnet\n");
    Worst sunk(true), seat(true), hand(false), popT(true), popL(true), ground(false), keep(false), spread(true), secs(true), knee(true);
    int runs = 0, over = 0;
    for (const BodyRow& b : kBodies)
        for (int gait : { 1, 2 })
            for (float angle : { -25.0f, 0.0f, 25.0f })
                for (float car : { 0.0f, 3.0f }) {
                    std::vector<Vec3> ref;
                    for (float fps : kFps) {
                        HoodTry c; c.gait = gait; c.angle = angle; c.car = car;
                        const HoodRun r = runHood(b, fps, c);
                        char t[200];
                        std::snprintf(t, sizeof t, "%s, %.0f fps, %s, car %.0f m/s at %.0f deg", b.name, fps, gait == 1 ? "jog" : "sprint", car, angle);
                        ++runs;
                        if (!r.began || r.end != HoodEnd::Running) { std::printf("    %s: %s\n", t, r.began ? "thrown" : "refused"); continue; }
                        ++over;
                        const std::string who = t;
                        sunk.add(r.sunk, inPart(who, r.sunkPart, r.sunkAt));
                        seat.add(r.hipGap, who); hand.add(r.handTime, who);
                        ground.add(r.watch.deepest, inPart(who, r.watch.deepestPart, r.watch.deepestAt));
                        keep.add(r.out / r.in, who); secs.add(r.seconds, who); knee.add(r.watch.kneeMost / DEG2RAD, who);
                        if (fps == 144.0f) {
                            popT.add(r.watch.popTrunk, who + " bone " + g_mesh.rig.skel.bones[(size_t)r.watch.popTrunkBone].name + " t " + std::to_string(r.watch.popTrunkAt));
                            popL.add(r.watch.pop, who + " bone " + g_mesh.rig.skel.bones[(size_t)r.watch.popBone].name + " t " + std::to_string(r.watch.popAt));
                        }
                        if (ref.empty()) ref = r.hip;
                        else for (size_t i = 0; i < std::min(ref.size(), r.hip.size()); ++i) spread.add(length(ref[i] - r.hip[i]), who + " i " + std::to_string(i));
                    }
                }
    check(over == runs, "crossed and running, share", (double)over / runs);
    sunk.show("deepest skin into the metal, m", sunk.v <= 0.05);
    seat.show("the hip is on the metal while it slides, m over it", seat.v <= 0.02);
    hand.show("the hand is on it for, s", hand.v >= 0.10);
    ground.show("deepest skin into the road, m", ground.v >= -0.04);
    keep.show("speed left of the run", keep.v >= 0.60);
    secs.show("longest, s", secs.v <= 1.6);
    knee.show("knee folds to, degrees", knee.v <= 160.0);
    popT.show("trunk: biggest jump in one frame at 144 fps, m", popT.v <= 0.025);
    popL.show("limb: biggest jump in one frame at 144 fps, m", popL.v <= 0.08);
    spread.show("30 against 60 and 144 fps, m", spread.v <= 0.09);
    const BodyRow& m = kBodies[1];
    { HoodTry c; c.car = 8.0f; check(!runHood(m, 60, c).began, "a car at 8 m/s is not slid over", 0); }
    { HoodTry c; c.gait = 0; check(!runHood(m, 60, c).began, "nor any at a walk", 0); }
    { HoodTry c; c.top = 1.35f; check(!runHood(m, 60, c).began, "nor a van", 0); }
    { HoodTry c; c.brakeAt = 0.2f; const HoodRun r = runHood(m, 60, c); check(r.end == HoodEnd::Thrown, "the car starts hard: thrown off, to the physics", r.seconds); }
    { HoodTry c; const HoodRun a = runHood(m, 60, c); c.origin = Vec3(1000, 0, 1000); const HoodRun k = runHood(m, 60, c);
      float e = 0; for (size_t i = 0; i < std::min(a.hip.size(), k.hip.size()); ++i) e = std::max(e, length(a.hip[i] - k.hip[i]));
      check(k.end == HoodEnd::Running && e < 0.003f, "a kilometre from the origin the same, m", e); }
}
