// =============================================================================
//  body_climb.cpp - does a body that climbs really hold on?
//
//  body_acro.cpp measures the climb as a whole. This one asks only what an eye
//  asks of a picture: a hand on the edge and a foot against the wall stay where
//  they are, touch what they are said to touch, and nothing goes through it.
//  Measured on the skin, against the box, on three bodies, at 15 to 144 frames
//  a second, at the origin and a kilometre from it.
//
//    body_climb.exe [body 0..2] [-v]
//    body_climb.exe -t <body> <wall> <gait> <fps> [hang s] [along] [yaw: down] [slab]   one climb, frame by frame
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\body_climb.cpp
//       src\body\Dive.cpp src\body\Climb.cpp src\body\BodyTypes.cpp src\anim\Vault.cpp src\anim\Skeleton.cpp
//       src\anim\Locomotion.cpp src\game\Character.cpp src\game\Physique.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp src\body\ActiveBody.cpp src\render\MeshBuilder.cpp
//       /Fobuild\tobj\ /Fe:build\body_climb.exe
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include "body_acro_lab.h"
#include "../src/body/Climb.h"

using namespace pm;

static int g_fail = 0;
static bool g_loud = false, g_trace = false;
static LabMesh g_mesh;
static const float kH[3] = { 1.55f, 1.79f, 1.96f }, kM[3] = { 46.0f, 73.7f, 108.0f };

struct Worst {
    float v = 0.0f;
    std::string who = "-";
    void add(float x, const std::string& w) { if (x > v) { v = x; who = w; } }
    void show(const char* what, float most) const {
        const bool ok = v <= most;
        std::printf("  %s %-52s %.4f (%.3f)  %s\n", ok ? "ok  " : "FAIL", what, v, most, who.c_str());
        if (!ok) ++g_fail;
    }
};
static void check(const char* what, bool ok, float got) {
    std::printf("  %s %-52s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

// One limb against the box. A contact begins with the skin that touches; as long
// as any of that skin still does, the one point of it that moved least says how
// far the limb has slid. A foot that rolls or a palm that turns slides nothing.
struct Contact {
    std::vector<Vec3> at;
    std::vector<char> on;
    bool  held = false;
    float since = 0.0f;
    float slid = 0.0f;               // of the contact that is on now
    void frame(const std::vector<Vec3>& q, const std::vector<float>& d, float touch, float dt) {
        float least = 1.0e9f;
        if (held)
            for (size_t i = 0; i < q.size(); ++i) if (on[i] && d[i] < touch) least = std::min(least, length(q[i] - at[i]));
        if (least < 1.0e8f) { slid = least; since += dt; return; }
        on.assign(q.size(), 0);
        held = false;
        for (size_t i = 0; i < q.size(); ++i) if (d[i] < touch) { on[i] = 1; held = true; }
        at = q; since = 0.0f; slid = 0.0f;
    }
};

// Out of the box: how far. In it: minus the way out.
static float gapTo(const VaultBox& b, const Vec3& q) {
    const Vec3 d(std::fabs(q.x - b.center.x) - b.half.x, std::fabs(q.y - b.center.y) - b.half.y, std::fabs(q.z - b.center.z) - b.half.z);
    const float in = std::max(d.x, std::max(d.y, d.z));
    if (in <= 0.0f) return in;
    return length(Vec3(std::max(d.x, 0.0f), std::max(d.y, 0.0f), std::max(d.z, 0.0f)));
}

struct Try {
    int   body = 1;
    float wall = 1.2f;               // of stature
    int   gait = -1;
    float fps = 60.0f, far_ = 0.0f, hang = 0.0f, along = 0.0f, depth = 3.0f, at = 0.55f;
    bool  lower = false;             // from the top, turned this way from the edge
    float yaw = PI;
    bool  worn = false, steady = false;     // hands good for a second only, tired; the player holds on all the same
    float slab = 0.0f;               // so thick, with nothing under it; 0: a wall to the ground
    std::string name() const {
        char s[160];
        std::snprintf(s, sizeof s, "%.2f m, wall %.2f, gait %d, %.0f fps%s%s", kH[body], wall, gait, fps, far_ > 0 ? ", far" : "", along != 0 ? ", along" : lower ? ", down" : slab > 0 ? ", slab" : "");
        return s;
    }
};

struct Sums {
    Worst handSlide, handGap, handIn, footSlide, footIn, armIn, legIn, trunkIn, ground, jump, rush;
    Worst swing, out, settle;             // hands to ankles off the plumb line, degrees
    int runs = 0, tops = 0;
    bool finite = true;
};

static void climb(const Try& c, Sums& s) {
    Someone who;
    who.init(kH[c.body], kM[c.body], Vec3(), c.lower ? c.yaw : 0.0f);
    who.go(1.63f, c.gait >= 0 ? Vec3(0, 0, 1) : Vec3(), std::max(c.gait, 0));
    const Vec3 org(c.far_, 0, 0.7f * c.far_), ran = who.ctrl.state().pos;
    const float top = c.wall * kH[c.body];
    acro::shift(who.pose, who.rig, org + Vec3(-ran.x, c.lower ? top : 0.0f, -ran.z));
    VaultBox b;
    b.half = Vec3(3.0f, 0.5f * top, 0.5f * c.depth);
    b.center = org + Vec3(0, 0.5f * top, (c.lower ? -0.30f : c.at) * who.rig.legScale + 0.5f * c.depth);
    if (c.slab > 0.0f) { b.half.y = 0.5f * c.slab; b.center.y = org.y + top - b.half.y; }
    AcroWorld w; w.boxes = &b; w.count = 1;
    Climb cl;
    cl.init(&who.rig, who.phys);
    cl.cfg.steady = c.steady;
    const Vec3 v = who.ctrl.state().velocity;
    const std::string id = c.name();
    ++s.runs;
    const LedgeOffer o = c.lower ? findLowering(org + Vec3(0, top, 0), c.yaw, top, who.rig, w)
                                 : findLedge(org, 0.0f, 0.0f, std::max(v.z, 0.0f), who.rig, who.phys, w);
    if (c.worn) {
        ClimbFitness f; f.strain = 0.9f; f.arm[0] = f.arm[1] = 0.6f;
        cl.cfg.hold = 8.0f;
        cl.setFitness(f);
    }
    if (!cl.begin(o, who.pose, v)) return;
    bool struck = false;

    std::vector<int> of[5];          // hands, feet, everything else
    const auto limb = [](int part) {
        return part == idx(Part::HandL) ? 0 : part == idx(Part::HandR) ? 1 : part == idx(Part::FootL) ? 2 : part == idx(Part::FootR) ? 3 : 4;
    };
    for (size_t i = 0; i < g_mesh.mesh.verts.size(); ++i) {
        const int l = limb(g_mesh.part[i]);
        if (l < 4 || i % 3 == 0) of[l].push_back((int)i);
    }
    Contact on[4];
    Pose p = who.pose;
    std::vector<Vec3> p1 = p.worldPos, p2 = p.worldPos;
    std::vector<Mat4> mats;
    const float dt = 1.0f / c.fps;
    float t = 0.0f, caught = -1.0f, gone[2] = { 0, 0 };
    int n = 0;
    while (t < (c.lower ? 4.0f : 9.0f) && cl.active()) {
        t += dt;
        if (caught < 0.0f && cl.stage() != ClimbStage::Leap) caught = t;
        ClimbInput in;
        in.up = !c.lower && caught >= 0.0f && t - caught >= c.hang;
        in.along = caught >= 0.0f && t - caught > 0.3f && t - caught < c.hang - 0.5f ? c.along : 0.0f;
        // Somebody runs into him: he swings from it and holds on.
        if (c.worn && !struck && caught >= 0.0f && t - caught > 1.5f) { struck = true; cl.jolt(Vec3(2.0f, 0, -2.0f)); }
        cl.update(dt, in, p);
        for (const Vec3& q : p.worldPos) s.finite = s.finite && std::isfinite(q.x + q.y + q.z);
        char when[32]; std::snprintf(when, sizeof when, " t %.3f ", t);
        const std::string at = id + when;
        // What a bone does this frame beyond what it was doing already, as an
        // acceleration: the same number at every frame rate.
        if (++n > 2 && c.fps > 50.0f)
            for (int k = 0; k < kHumanSkinBoneCount; ++k) {
                const float a = length((p.worldPos[(size_t)k] - p1[(size_t)k]) - (p1[(size_t)k] - p2[(size_t)k]));
                (c.gait == 2 && t < 0.25f ? s.rush : s.jump).add(a / (dt * 60.0f), at + who.rig.skel.bones[(size_t)k].name);
            }
        p2 = p1; p1 = p.worldPos;
        p.skinningMatrices(g_mesh.rig.skel, who.rig.scale, mats);
        if (c.slab > 0.0f && cl.stage() == ClimbStage::Hang) {
            // The whole of him is one pendulum: it never swings out further than it
            // came in, and it comes to rest hanging straight down.
            const HumanRig& r = who.rig;
            const Vec3 up = (p.worldPos[(size_t)r.hand[0]] + p.worldPos[(size_t)r.hand[1]]) * 0.5f, low = (p.worldPos[(size_t)r.foot[0]] + p.worldPos[(size_t)r.foot[1]]) * 0.5f;
            const float deg = std::atan2(up.z - low.z, up.y - low.y) * 180.0f / PI;
            if (g_trace) std::printf("%.3f lean %.1f\n", t, deg);
            s.swing.add(std::fabs(deg), at);
            if (t - caught > 0.5f) s.out.add(deg, at);
            if (t - caught > 4.5f) s.settle.add(std::fabs(deg), at);
        }
        for (int l = 0; l < 5; ++l) {
            std::vector<Vec3> q(of[l].size());
            std::vector<float> d(of[l].size());
            float close = 1.0e9f;
            for (size_t i = 0; i < q.size(); ++i) {
                const SkinVertex& sv = g_mesh.mesh.verts[(size_t)of[l][i]];
                Vec3 at0;
                for (int k = 0; k < 4; ++k)
                    if (sv.weight[k]) at0 += transformPoint(mats[sv.bone[k]], sv.pos) * ((float)sv.weight[k] / 255.0f);
                q[i] = at0;
                d[i] = gapTo(b, at0);
                close = std::min(close, d[i]);
                if (t > 0.15f) {
                    const int part = g_mesh.part[(size_t)of[l][i]];
                    Worst& into = l < 2 ? s.handIn : l < 4 ? s.footIn : part == idx(Part::ThighL) || part == idx(Part::ThighR) || part == idx(Part::ShinL) || part == idx(Part::ShinR) ? s.legIn
                                : part == idx(Part::UpperArmL) || part == idx(Part::UpperArmR) || part == idx(Part::ForearmL) || part == idx(Part::ForearmR) ? s.armIn : s.trunkIn;
                    if (-d[i] > into.v) into.add(-d[i], at + partName((Part)part));
                }
                if (-at0.y > s.ground.v) s.ground.add(-at0.y, at + partName((Part)g_mesh.part[(size_t)of[l][i]]));
            }
            if (l == 4) continue;
            const bool holds = l < 2 && cl.active() && cl.gripping(l);
            if (l < 2 && !holds) on[l] = Contact();
            on[l].frame(q, d, 0.012f, dt);
            if (g_trace) {
                // Hip or shoulder, knee or elbow, ankle or wrist: up from the lip, out from the wall, to the side.
                const HumanRig& r = who.rig;
                const int k = l & 1, bone[3] = { l < 2 ? r.upperarm[k] : r.thigh[k], l < 2 ? r.lowerarm[k] : r.calf[k], l < 2 ? r.hand[k] : r.foot[k] };
                std::printf("%.3f %-5s %s%c", t, climbStageName(cl.stage()), l < 2 ? "arm" : "leg", k ? 'R' : 'L');
                for (int j : bone) std::printf("  %6.3f %6.3f %6.3f", p.worldPos[(size_t)j].y - top, b.center.z - b.half.z - p.worldPos[(size_t)j].z, p.worldPos[(size_t)j].x - org.x);
                std::printf("  gap %.3f slid %.3f\n", close, on[l].slid);
            }
            if (l < 2) {
                gone[l] = holds ? gone[l] + dt : 0.0f;
                // A hand that holds is on the lip, and stays on its spot.
                if (gone[l] > 0.05f) {
                    s.handGap.add(close, at + (l ? "R" : "L"));
                    s.handSlide.add(on[l].slid, at + (l ? "R" : "L"));
                }
            } else if (on[l].since > 0.05f) s.footSlide.add(on[l].slid, at + (l == 3 ? "R" : "L"));
        }
    }
    if (cl.end() == ClimbEnd::Top || (c.lower && cl.stage() == ClimbStage::Hang)) ++s.tops; else std::printf("    %s: %s at %.2f s\n", id.c_str(), climbEndName(cl.end()), t);
    if (g_loud) std::printf("    %s: %.2f s\n", id.c_str(), t);
}

static void show(const char* what, const Sums& s) {
    std::printf("== %s, %d runs\n", what, s.runs);
    check("got there, share", s.tops == s.runs, (float)s.tops / (float)std::max(s.runs, 1));
    s.handGap.show("holding palm off the edge, m", 0.02f);
    s.handSlide.show("holding hand slides, m", 0.02f);
    s.footSlide.show("planted foot slides, m", 0.02f);
    s.handIn.show("hand in the wall, m", 0.02f);
    s.footIn.show("foot in the wall, m", 0.02f);
    s.armIn.show("sleeve in the wall, m", 0.025f);
    s.legIn.show("leg in the wall, m", 0.02f);
    s.trunkIn.show("trunk or head in the wall, m", 0.02f);
    s.ground.show("skin in the ground, m", 0.02f);
    s.jump.show("a bone jumps in a 60th of a second, m", 0.12f);
    if (s.rush.v > 0.0f) s.rush.show("... or in the first moment out of a sprint, m", 0.18f);
    if (s.swing.v > 0.0f) { s.swing.show("a free hang swings, degrees", 35.0f); s.out.show("... back out, degrees", 25.0f); s.settle.show("... and after 4.5 s, degrees", 10.0f); }
    check("no NaN", s.finite, 1.0f);
}

int main(int argc, char** argv) {
    int only = -1;
    for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], "-v")) g_loud = true; else only = std::atoi(argv[i]);
    g_mesh.build();
    if (argc > 5 && !std::strcmp(argv[1], "-t")) {
        Try c; c.body = std::atoi(argv[2]); c.wall = (float)std::atof(argv[3]); c.gait = std::atoi(argv[4]); c.fps = (float)std::atof(argv[5]);
        if (argc > 6) c.hang = (float)std::atof(argv[6]);
        if (argc > 7) c.along = (float)std::atof(argv[7]);
        if (argc > 8) { c.lower = true; c.yaw = (float)std::atof(argv[8]); }
        if (argc > 9) { c.lower = false; c.slab = (float)std::atof(argv[9]); }
        c.at = c.gait == 2 && c.wall > 1.0f ? 1.30f : c.gait < 0 && c.fps > 100.0f ? 0.90f : 0.55f;
        Sums s; g_trace = true;
        climb(c, s);
        show("one", s);
        return 0;
    }
    for (int body = 0; body < 3; ++body) {
        if (only >= 0 && only != body) continue;
        Sums up, hang, thin, down, slab, steady;
        for (float wall : { 0.80f, 0.95f, 1.10f, 1.25f, 1.34f })
            for (int gait : { -1, 1, 2 })
                for (float fps : { 20.0f, 60.0f, 144.0f }) {
                    Try c; c.body = body; c.wall = wall; c.gait = gait; c.fps = fps;
                    c.at = gait == 2 && wall > 1.0f ? 1.30f : gait < 0 && fps > 100.0f ? 0.90f : 0.55f;
                    climb(c, up);
                }
        for (float fps : { 15.0f, 30.0f, 60.0f, 144.0f }) for (float along : { -1.0f, 0.0f, 1.0f }) {
            Try c; c.body = body; c.wall = 1.28f; c.hang = 2.6f; c.along = along; c.fps = fps; c.far_ = fps == 60.0f ? 1000.0f : 0.0f;
            climb(c, hang);
        }
        for (float wall : { 1.0f, 1.3f }) for (float depth : { 0.10f, 0.25f }) {
            Try c; c.body = body; c.wall = wall; c.depth = depth;
            climb(c, thin);
        }
        for (float fps : { 20.0f, 60.0f, 144.0f }) for (int gait : { -1, 1 }) {
            Try c; c.body = body; c.wall = 1.25f; c.slab = 0.30f; c.hang = 5.5f; c.gait = gait; c.fps = fps;
            climb(c, slab);
        }
        for (float fps : { 15.0f, 30.0f, 60.0f, 144.0f }) {
            Try c; c.body = body; c.wall = 1.28f; c.hang = 4.0f; c.fps = fps; c.worn = c.steady = true;
            climb(c, steady);
        }
        for (float yaw : { PI, 0.0f, 2.4f }) for (float fps : { 20.0f, 60.0f, 144.0f }) {
            Try c; c.body = body; c.wall = 1.9f; c.lower = true; c.yaw = yaw; c.fps = fps; c.far_ = fps == 60.0f ? 1000.0f : 0.0f;
            climb(c, down);
        }
        char s[64];
        std::snprintf(s, sizeof s, "%.2f m: up a wall", kH[body]); show(s, up);
        std::snprintf(s, sizeof s, "%.2f m: hanging, along the edge, up", kH[body]); show(s, hang);
        std::snprintf(s, sizeof s, "%.2f m: a fence of 10 and 25 cm", kH[body]); show(s, thin);
        std::snprintf(s, sizeof s, "%.2f m: a slab with nothing under it", kH[body]); show(s, slab);
        std::snprintf(s, sizeof s, "%.2f m: the player, worn out and knocked", kH[body]); show(s, steady);
        // Anybody else lets go when the hands are done.
        Try n; n.body = body; n.wall = 1.28f; n.hang = 8.0f; n.worn = true;
        Sums let; climb(n, let);
        check("somebody else slips off", let.tops == 0, (float)let.tops);
        std::snprintf(s, sizeof s, "%.2f m: down over the edge", kH[body]); show(s, down);
    }
    std::printf("%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
