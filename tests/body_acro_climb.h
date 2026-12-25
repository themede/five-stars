// =============================================================================
//  body_acro_climb.h - the wall part of tests/body_acro.cpp (included by it).
//
//  Measured on the skin, like the rest: how far anything goes into the wall,
//  whether the palms stay on the lip, whether the feet that push are against
//  something. Hands are left out of the depth: the character has no fingers,
//  so a paddle over an edge is what a grip is.
// =============================================================================
#pragma once
#include "../src/body/Climb.h"

struct ClimbTry {
    float wall = 1.30f;              // of stature
    int   gait = 2;                  // -1 stand, 0 walk, 1 jog, 2 sprint
    float at = 0.55f;                // feet to the wall
    float depth = 3.0f;
    float half = 2.0f;               // of the wall's width
    float bottom = 0.0f;
    float hangFor = 0.0f;            // s before asking to go up
    bool  up = true;
    float along = 0.0f, alongFor = 0.0f;
    float dropAt = -1.0f;
    ClimbFitness fit;
    Vec3  origin;
    float upTo = 60.0f;
};

struct ClimbRun {
    Watch  watch;
    LedgeOffer offer;
    bool   began = false;
    ClimbEnd end = ClimbEnd::None;
    float  seconds = 0, hung = 0;
    float  grip = 0;                 // farthest a holding palm was from its place
    float  inWall = 0; int inPart = 0; float inAt = 0;
    float  onTop = 0; int topPart = 0; float topAt = 0;       // deepest into the top
    float  ground = 1e9f;
    bool   knee = false;             // a knee was over the top before standing
    float  settle = 0;               // s after the catch until the swing is under a centimetre
    float  dip = 0;                  // how far the swing went
    Vec3   feet, vel, hipAt1;
    float  left = 0, right = 0;      // hands, how far along
    float  popLimb = 0; int popBone = 0; float popAt = 0;
    std::vector<Vec3> hip;           // every 1/6 s
};

// Skin against one box: how far in, by the nearest face, hands left out.
struct SkinBox { float wall = 0, top = 0; int wallPart = 0, topPart = 0; };
static SkinBox skinInBox(const HumanRig& rig, const Pose& p, const VaultBox& b) {
    SkinBox r;
    std::vector<Mat4> mats;
    p.skinningMatrices(g_mesh.rig.skel, rig.scale, mats);
    for (size_t i = 0; i < g_mesh.mesh.verts.size(); i += 2) {
        const int part = g_mesh.part[i];
        if (part == idx(Part::HandL) || part == idx(Part::HandR)) continue;
        const SkinVertex& v = g_mesh.mesh.verts[i];
        Vec3 q;
        for (int k = 0; k < 4; ++k)
            if (v.weight[k]) q += transformPoint(mats[v.bone[k]], v.pos) * ((float)v.weight[k] / 255.0f);
        const float dx = b.half.x - std::fabs(q.x - b.center.x), dy = b.half.y - std::fabs(q.y - b.center.y),
                    dz = b.half.z - std::fabs(q.z - b.center.z);
        if (dx <= 0 || dy <= 0 || dz <= 0) continue;
        if (dy < dz) { if (dy > r.top) { r.top = dy; r.topPart = part; } }
        else if (std::min(dx, dz) > r.wall) { r.wall = std::min(dx, dz); r.wallPart = part; }
    }
    return r;
}

static ClimbRun runClimb(const BodyRow& b, float fps, const ClimbTry& c) {
    ClimbRun r;
    Someone who;
    who.init(b.h, b.m);
    who.go(1.63f, c.gait >= 0 ? Vec3(0, 0, 1) : Vec3(), std::max(c.gait, 0));
    const Vec3 ran = who.ctrl.state().pos;
    acro::shift(who.pose, who.rig, c.origin - Vec3(ran.x, 0, ran.z));
    const float top = c.wall * b.h;
    VaultBox box;
    box.half = Vec3(c.half, 0.5f * (top - c.bottom), 0.5f * c.depth);
    box.center = c.origin + Vec3(0, 0.5f * (top + c.bottom), c.at * who.rig.legScale + 0.5f * c.depth);
    AcroWorld w; w.boxes = &box; w.count = 1;
    AcroWorld bare;                                  // the ground alone, for the Watch
    Climb cl;
    cl.init(&who.rig, who.phys);
    cl.setFitness(c.fit);
    const Vec3 v = who.ctrl.state().velocity;
    r.offer = findLedge(c.origin, 0.0f, 0.0f, std::max(v.z, 0.0f), who.rig, who.phys, w, c.fit);
    if (!cl.begin(r.offer, who.pose, v)) return r;
    r.began = true;
    Pose p = who.pose, shown = p;
    r.watch.init(g_mesh, who.rig);
    Watch still;
    const float dt = 1.0f / fps;
    float caught = -1.0f, t = 0.0f, lastMove = 0.0f;
    Vec3 hang0;
    bool fresh = true;
    float nextHip = 0.5f;
    Climb::Sizes z; z.from(who.rig);
    const float slack = 0.062f * z.ka;
    r.left = 1e9f; r.right = -1e9f;
    Vec3 p1[2], hipWas = who.pose.worldPos[(size_t)who.rig.pelvis];
    while (t < c.upTo && cl.active()) {
        t += dt;
        ClimbInput in;
        if (caught < 0.0f && cl.stage() != ClimbStage::Leap) caught = t;
        const float held = caught < 0.0f ? -1.0f : t - caught;
        in.up = c.up && held >= c.hangFor && held >= 0.0f;
        if (c.hangFor <= 0.0f) in.up = c.up;
        in.along = held >= 0.0f && held < c.alongFor ? c.along : 0.0f;
        in.drop = c.dropAt >= 0.0f && held >= c.dropAt;
        const ClimbStage was = cl.stage();
        cl.update(dt, in, p);
        // Watched at the origin: the skin is checked against the box itself.
        shown = p;
        r.watch.frame(shown, dt, bare, 5);
        const Vec3 hip = p.worldPos[(size_t)who.rig.pelvis];
        const SkinBox s = skinInBox(who.rig, p, box);
        // Somebody who arrives at a run may have a foot in the wall already.
        if (s.wall < 0.03f) fresh = false;
        if (!(fresh && t < 0.15f) && s.wall > r.inWall) { r.inWall = s.wall; r.inPart = s.wallPart; r.inAt = t; }
        if (s.top > r.onTop) { r.onTop = s.top; r.topPart = s.topPart; r.topAt = t; }
        r.ground = std::min(r.ground, r.watch.lowestNow);
        for (int i = 0; i < 2; ++i) {
            const Vec3 knee = p.worldPos[(size_t)who.rig.calf[i]], foot = p.worldPos[(size_t)who.rig.foot[i]];
            if (knee.y > top + 0.02f && knee.z > box.center.z - box.half.z && foot.y < top + 0.30f && cl.stage() == ClimbStage::Pull &&
                hip.y < top + 0.75f * who.rig.hipHeight) r.knee = true;
            if (cl.gripping(i) && cl.active()) {
                const Vec3 g = cl.grip(i), wr = p.worldPos[(size_t)who.rig.hand[i]];
                r.grip = std::max(r.grip, length(wr - g) - slack);
                r.left = std::min(r.left, g.x - c.origin.x);
                r.right = std::max(r.right, g.x - c.origin.x);
            }
        }
        if (cl.stage() == ClimbStage::Hang) {
            if (was != ClimbStage::Hang) hang0 = hip;
            r.hung += dt;
            if (length(hip - hipWas) / dt > 0.03f) lastMove = r.hung;
            r.dip = std::max(r.dip, length(hip - hang0));
        }
        hipWas = hip;
        if (t + 1e-4f >= nextHip) { r.hip.push_back(hip - c.origin); nextHip += 1.0f / 6.0f; }
        if (g_trace) {
            std::printf("%.3f %-5s hip %.3f %.3f %.3f  wall %.3f %-10s top %.3f %-10s grip %.3f pop %.3f %-10s", t, climbStageName(cl.stage()),
                        hip.x, hip.y - top, box.center.z - box.half.z - hip.z, s.wall, s.wall > 0.004f ? partName((Part)s.wallPart) : "",
                        s.top, s.top > 0.004f ? partName((Part)s.topPart) : "", r.grip, r.watch.popNow,
                        r.watch.popNow > 0.01f ? who.rig.skel.bones[(size_t)r.watch.popBoneNow].name.c_str() : "");
            if (g_leg >= 0) {
                const int i = g_leg & 1;
                const int a0 = g_leg < 2 ? who.rig.thigh[i] : who.rig.upperarm[i], a1 = g_leg < 2 ? who.rig.calf[i] : who.rig.lowerarm[i],
                          a2 = g_leg < 2 ? who.rig.foot[i] : who.rig.hand[i];
                for (int q : { a0, a1, a2 }) {
                    const Vec3 u = p.worldPos[(size_t)q];
                    std::printf(" | %.3f %.3f %.3f", u.x, u.y - top, box.center.z - box.half.z - u.z);
                }
            }
            std::printf("\n");
        }
    }
    (void)p1;
    r.seconds = t;
    r.settle = lastMove;
    r.end = cl.consumeFinished() ? cl.end() : ClimbEnd::None;
    r.feet = cl.feet() - c.origin;
    r.vel = cl.velocity();
    return r;
}

static std::string named(const BodyRow& b, float fps, const char* what, float x) {
    char t[160];
    std::snprintf(t, sizeof t, "%s, %.0f fps, %s %.2f", b.name, fps, what, x);
    return t;
}
static std::string inPart(const std::string& who, int part, float at) {
    char t[64];
    std::snprintf(t, sizeof t, " %s t %.3f", partName((Part)part), at);
    return who + t;
}

static void testClimb() {
    std::printf("== a wall from the ground to standing on it\n");
    Worst wall(true), top(true), ground(false), grip(true), popT(true), popL(true), knee(true), secs(true), quick(false), back(true),
          stretch(true), spread(true), stand(true);
    int tops = 0, runs = 0, over = 0, overs = 0, knees = 0, kneeRuns = 0;
    bool finite = true;
    for (const BodyRow& b : kBodies)
        for (float h : { 0.60f, 0.80f, 0.95f, 1.10f, 1.25f, 1.34f })
            for (int gait : { -1, 1, 2 }) {
                std::vector<Vec3> ref;
                for (float fps : kFps) {
                    ClimbTry c; c.wall = h; c.gait = gait;
                    c.at = gait == 2 ? (h > 1.0f ? 0.95f : 0.55f) : 0.55f;
                    const ClimbRun r = runClimb(b, fps, c);
                    ++runs;
                    const std::string who = named(b, fps, gait < 0 ? "stand" : gait == 1 ? "jog" : "sprint", h);
                    if (r.end == ClimbEnd::Top) ++tops; else std::printf("    %s: %s%s\n", who.c_str(), climbEndName(r.end), r.began ? "" : " (refused)");
                    if (!r.began) continue;
                    wall.add(r.inWall, inPart(who, r.inPart, r.inAt));
                    top.add(r.onTop, inPart(who, r.topPart, r.topAt));
                    ground.add(r.watch.deepest, inPart(who, r.watch.deepestPart, r.watch.deepestAt));
                    grip.add(r.grip, who);
                    if (fps == 144.0f) {
                        popT.add(r.watch.popTrunk, who + " bone " + g_mesh.rig.skel.bones[(size_t)r.watch.popTrunkBone].name + " t " + std::to_string(r.watch.popTrunkAt));
                        popL.add(r.watch.pop, who + " bone " + g_mesh.rig.skel.bones[(size_t)r.watch.popBone].name + " t " + std::to_string(r.watch.popAt));
                    }
                    ++kneeRuns; if (r.knee) ++knees;
                    knee.add(r.watch.kneeMost / DEG2RAD, who);
                    back.add(r.watch.kneeBack, who);
                    stretch.add(r.watch.stretch, who);
                    secs.add(r.seconds, who); quick.add(r.seconds, who);
                    stand.add(std::fabs(r.feet.y - h * b.h), who);
                    finite = finite && r.watch.finite;
                    if (ref.empty()) ref = r.hip;
                    else for (size_t i = 0; i < std::min(ref.size(), r.hip.size()); ++i) spread.add(length(ref[i] - r.hip[i]), who + " i " + std::to_string(i));
                }
            }
    check(tops == runs, "walls of 0.60 to 1.34 of stature climbed, share", (double)tops / runs);
    for (const BodyRow& b : kBodies)
        for (float h : { 1.36f, 1.5f }) for (int gait : { -1, 2 }) {
            ClimbTry c; c.wall = h; c.gait = gait;
            ++overs;
            if (!runClimb(b, 60.0f, c).began) ++over;
        }
    check(over == overs, "walls over 1.35 of stature refused, share", (double)over / overs);
    check(knees == kneeRuns, "a knee goes over the top on the way, share", (double)knees / kneeRuns);
    wall.show("deepest skin into the face of the wall, m", wall.v <= 0.055);
    top.show("deepest skin into the top, m", top.v <= 0.05);
    ground.show("deepest skin into the ground, m", ground.v >= -0.04);
    grip.show("farthest a palm leaves its place on the lip, m", grip.v <= 0.012);
    popT.show("trunk: biggest jump in one frame at 144 fps, m", popT.v <= 0.025);
    popL.show("limb: biggest jump in one frame at 144 fps, m", popL.v <= 0.08);
    knee.show("knee folds to, degrees", knee.v <= 160.0);
    back.show("knee never bends the wrong way", back.v <= 0.2);
    stretch.show("bones keep their length, m", stretch.v <= 0.001);
    quick.show("shortest climb, s", quick.v >= 0.7);
    secs.show("longest climb, s", secs.v <= 2.8);
    stand.show("stands at the height of the top, m", stand.v <= 0.03);
    spread.show("30 against 60 and 144 fps, m", spread.v <= 0.09);
    check(finite, "no NaN", finite);
}

static void testHang() {
    std::printf("== hanging, along the lip, letting go\n");
    Worst settle(true), dip(false), grip(true), wall(true), popT(true), popL(true), spread(true), go(false);
    for (const BodyRow& b : kBodies) {
        std::vector<Vec3> ref;
        for (float fps : kFps) {
            ClimbTry c; c.up = false; c.upTo = 4.0f; c.at = 0.95f;
            const ClimbRun r = runClimb(b, fps, c);
            const std::string who = named(b, fps, "hang", 0);
            settle.add(r.settle, who); dip.add(r.dip, who); grip.add(r.grip, who);
            wall.add(r.inWall, inPart(who, r.inPart, r.inAt));
            ClimbTry d; d.up = false; d.upTo = 5.0f; d.at = 0.95f; d.along = fps == 60.0f ? -1.0f : 1.0f; d.alongFor = 3.0f;
            const ClimbRun q = runClimb(b, fps, d);
            const float moved = d.along > 0 ? q.right : -q.left;
            go.add(moved, who);
            grip.add(q.grip, who + " shimmy"); wall.add(q.inWall, inPart(who + " shimmy", q.inPart, q.inAt));
            if (fps == 144.0f) { popT.add(q.watch.popTrunk, who); popL.add(q.watch.pop, who + " bone " + g_mesh.rig.skel.bones[(size_t)q.watch.popBone].name + " t " + std::to_string(q.watch.popAt)); }
            if (fps == 60.0f) continue;
            if (ref.empty()) ref = q.hip;
            else for (size_t i = 0; i < std::min(ref.size(), q.hip.size()); ++i) spread.add(length(ref[i] - q.hip[i]), who + " i " + std::to_string(i));
        }
    }
    settle.show("the swing has settled after, s", settle.v <= 1.6);
    dip.show("... and there was one, m", dip.v >= 0.03);
    grip.show("farthest a palm leaves its place on the lip, m", grip.v <= 0.012);
    wall.show("deepest skin into the wall, m", wall.v <= 0.045);
    go.show("three seconds along the lip take a hand, m", go.v >= 1.3);
    popT.show("trunk: biggest jump in one frame at 144 fps, m", popT.v <= 0.025);
    popL.show("limb: biggest jump in one frame at 144 fps, m", popL.v <= 0.08);
    spread.show("along the lip, 30 against 144 fps, m", spread.v <= 0.06);

    const BodyRow& m = kBodies[1];
    { ClimbTry c; c.up = false; c.along = 1; c.alongFor = 9; c.upTo = 9; c.half = 1.1f;
      const ClimbRun r = runClimb(m, 60, c); check(r.right <= 1.1f && r.right > 0.95f, "the hands stop at the end of the edge, m", r.right); }
    { ClimbTry c; c.up = false; c.dropAt = 1.0f;
      const ClimbRun r = runClimb(m, 60, c); check(r.end == ClimbEnd::LetGo && r.vel.z < -0.3f && r.vel.y < 0.1f, "let go: pushed off the wall, m/s", r.vel.z); }
    float fresh, tired, hurt;
    { ClimbTry c; c.up = false; const ClimbRun r = runClimb(m, 30, c); fresh = r.hung; check(r.end == ClimbEnd::Slipped && fresh > 20, "a sound body hangs for, s", fresh); }
    { ClimbTry c; c.up = false; c.fit.strain = 0.8f; const ClimbRun r = runClimb(m, 30, c); tired = r.hung; check(tired < 0.5f * fresh, "a spent one for, s", tired); }
    { ClimbTry c; c.up = false; c.fit.arm[0] = 0.3f; const ClimbRun r = runClimb(m, 30, c); hurt = r.hung; check(r.end == ClimbEnd::Slipped && hurt < 0.5f * fresh, "with a hurt arm for, s", hurt); }
    { ClimbTry c; c.fit.arm[1] = 0.1f; const ClimbRun r = runClimb(m, 30, c); check(r.end == ClimbEnd::Slipped, "a hurt arm does not pull the body up", (double)r.end); }
    { ClimbTry c; c.fit.leg[0] = 0.0f; c.fit.strain = 0.6f; c.wall = 1.34f; const ClimbRun r = runClimb(kBodies[2], 30, c); check(!r.began, "a lame, tired, heavy body does not reach 1.34", r.began); }
    { ClimbTry c; const ClimbRun a = runClimb(m, 60, c); c.origin = Vec3(1000, 0, 1000); const ClimbRun k = runClimb(m, 60, c);
      float e = 0; for (size_t i = 0; i < std::min(a.hip.size(), k.hip.size()); ++i) e = std::max(e, length(a.hip[i] - k.hip[i]));
      check(k.end == ClimbEnd::Top && e < 0.003f, "a kilometre from the origin the same, m", e); }
}

// Down over an edge, facing it or with the back to it.
static void testLower() {
    std::printf("== down over an edge into a hang, thin walls, a slab\n");
    Worst wall(true), top(true), popT(true), popL(true), grip(true), knee(true);
    int hung = 0, runs = 0;
    for (const BodyRow& b : kBodies)
        for (float yaw : { PI, 0.0f, 2.3f, -2.6f })
            for (float edge : { 0.20f, 0.40f }) {
                if (yaw == 0.0f && edge > 0.3f) continue;
                Someone who;
                who.init(b.h, b.m, Vec3(), yaw);
                who.go(1.0f, Vec3(), 0);
                const float H = 1.9f * b.h;
                VaultBox box;
                box.half = Vec3(2, 0.5f * H, 1.5f);
                box.center = Vec3(0, 0.5f * H, 1.5f - edge);
                acro::shift(who.pose, who.rig, Vec3(0, H, 0));
                AcroWorld w; w.boxes = &box; w.count = 1;
                Climb cl;
                cl.init(&who.rig, who.phys);
                ++runs;
                const LedgeOffer o = findLowering(Vec3(0, H, 0), yaw, H, who.rig, w);
                char t[160];
                std::snprintf(t, sizeof t, "%s, facing %.1f, %.2f from the edge", b.name, yaw, edge);
                if (!cl.begin(o, who.pose, Vec3())) { std::printf("    %s: refused\n", t); continue; }
                Watch wa; wa.init(g_mesh, who.rig);
                Pose p = who.pose;
                Climb::Sizes z; z.from(who.rig);
                float time = 0;
                AcroWorld bare; bare.groundY = -100.0f;
                while (time < 3.2f && cl.active()) {
                    time += 1.0f / 144.0f;
                    cl.update(1.0f / 144.0f, ClimbInput(), p);
                    wa.frame(p, 1.0f / 144.0f, bare, 5);
                    const SkinBox s = skinInBox(who.rig, p, box);
                    wall.add(s.wall, inPart(t, s.wallPart, time)); top.add(s.top, inPart(t, s.topPart, time));
                    for (int i = 0; i < 2; ++i)
                        if (cl.gripping(i)) grip.add(length(p.worldPos[(size_t)who.rig.hand[i]] - cl.grip(i)) - 0.062f * z.ka, t);
                }
                if (cl.stage() == ClimbStage::Hang) ++hung;
                popT.add(wa.popTrunk, std::string(t) + " t " + std::to_string(wa.popTrunkAt));
                popL.add(wa.pop, std::string(t) + " bone " + g_mesh.rig.skel.bones[(size_t)wa.popBone].name + " t " + std::to_string(wa.popAt));
                knee.add(wa.kneeMost / DEG2RAD, t);
            }
    check(hung == runs, "ends hanging, share", (double)hung / runs);
    wall.show("deepest skin into the wall, m", wall.v <= 0.055);
    top.show("deepest skin into the top, m", top.v <= 0.05);
    grip.show("farthest a palm leaves its place on the lip, m", grip.v <= 0.012);
    popT.show("trunk: biggest jump in one frame at 144 fps, m", popT.v <= 0.025);
    popL.show("limb: biggest jump in one frame at 144 fps, m", popL.v <= 0.08);
    knee.show("knee folds to, degrees", knee.v <= 160.0);
    Worst thin(true), slab(true), out(false);
    int over = 0, on = 0, all = 0;
    for (const BodyRow& b : kBodies) {
        ClimbTry c; c.wall = 1.2f; c.depth = 0.22f; c.at = 0.95f;
        const ClimbRun r = runClimb(b, 60, c);
        ++all;
        if (r.end == ClimbEnd::Top) ++over;
        out.add(r.vel.z, b.name);
        thin.add(std::max(r.inWall, r.onTop), inPart(b.name, r.inWall > r.onTop ? r.inPart : r.topPart, r.inWall > r.onTop ? r.inAt : r.topAt));
        ClimbTry d; d.wall = 1.3f; d.bottom = 1.0f * b.h; d.at = 0.95f; d.hangFor = 1.0f;
        const ClimbRun q = runClimb(b, 60, d);
        if (q.end == ClimbEnd::Top) ++on;
        slab.add(std::max(q.inWall, q.onTop), inPart(b.name, q.inWall > q.onTop ? q.inPart : q.topPart, q.inWall > q.onTop ? q.inAt : q.topAt));
    }
    check(over == all, "a wall 22 cm thick is climbed, share", (double)over / all);
    out.show("... and left forwards at, m/s", out.v >= 1.4);
    thin.show("... skin in it, m", thin.v <= 0.055);
    check(on == all, "a slab with nothing under it is climbed, share", (double)on / all);
    slab.show("... skin in it, m", slab.v <= 0.055);
}
