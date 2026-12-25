// human.cpp - a person made from nothing earlier: head, face, body, clothes
// and every texture new. The head is anatomy in fields (lib/human/head.h).
// Run: forge look human
#include <array>
#include "../../core/forge.h"
#include "../../core/charts.h"
#include "../../core/swatch.h"
#include "../../../src/anim/Skeleton.h"
#include "../../lib/human/head.h"

static HumanRig RIG;
static hu::Head HD;
static int CLAY = 1;
enum { gHead = 1, gEye = 2, gBody = 4 };

static float headField(const Vec3& P) { return HD.field(hu::toHead(P))*.01f; }

// The head's mesh is made once (level 0); every level hands the same mesh to
// the charts, which simplify it inside each chart.
static TriMesh HEADMESH;
static void makeHeadMesh() {
    double t0 = forge::now(); TriMesh m; Field F = headField;
    surfaceNets(F, hu::toWorld(Vec3(-9.5f, -24.f, -11.5f)), hu::toWorld(Vec3(9.5f, 11.8f, 14.5f)), .0008f, m);
    size_t raw = m.tris(); double t1 = forge::now();
    m = clip(F, m, [](const Vec3& P) { return -21.f - hu::toHead(P).y; }, false);
    m.compact(); DecOpt o; o.err = 4e-5f; o.maxEdge = .006f; o.spread = .35f; decimate(&F, m, o);
    HEADMESH = m; printf("[human] head mesh %zu -> %zu tris, nets %.2fs, all %.2fs\n", raw, m.tris(), t1 - t0, forge::now() - t0);
}
static void head() {
    With k; G.group = gHead; G.atlas = 1; G.w = rigid(RIG.head); G.dens = 1.f; G.shade = kShadeSkin;
    if (HEADMESH.v.empty()) makeHeadMesh();
    G.paint = [](const S& s, M& mm) { mm.c = Vec3(.62f,.60f,.58f); mm.r = .55f; };
    ChartOptions co; co.edgeRadius = .002f; co.lodErr[1] = .0006f; co.lodErr[2] = .0025f;
    addTriMesh(HEADMESH, co);
}
static void eyes() {
    for (int side = 0; side < 2; ++side) {
        With k; G.group = gEye; G.atlas = 1; G.w = rigid(RIG.head); G.dens = 3.f; G.shade = kShadeEye;
        Vec3 c = hu::eyeCentre(side);
        // gaze: straight ahead, the two eyes turned in a little toward a point 2 m away
        Vec3 fw = normalize(Vec3(-c.x*.01f, -.02f, 2.f)), up(0, 1, 0), sx = normalize(cross(up, fw)); up = cross(fw, sx);
        Surf s = [=](float u, float v) {
            float th = v*kPi, ph = 2*kPi*u; Vec3 d = fw*std::cos(th) + (sx*std::cos(ph) + up*std::sin(ph))*std::sin(th);
            // the cornea: a smaller sphere standing out of the white
            Vec3 cc = fw*hu::kCorneaOff; float b = dot(d, cc), disc = b*b - (dot(cc, cc) - hu::kCorneaR*hu::kCorneaR);
            float r = hu::kEyeR; if (disc > 0) r = std::max(r, b + std::sqrt(disc));
            return hu::toWorld(c + d*r);
        };
        G.paint = [](const S& s, M& mm) { mm.c = Vec3(.8f,.8f,.8f); mm.r = .1f; };
        addGrid(lodDiv(48, 16), lodDiv(40, 12), 2*kPi*.012f, kPi*.012f, true, s, nullptr, 1);
        faceAwayFrom(hu::toWorld(c));
    }
}

static void setPose(Pose& p, int kind) {
    const Skeleton& sk = RIG.skel; p.init(sk); p.resetToBind(sk); p.computeWorld(sk);
    if (kind == 2) { p.localRot[RIG.head] = Quat::rotY(.29f) * Quat::rotX(.20f); p.computeWorld(sk); }
}

static Recipe human() {
    Recipe r; r.name = "human";
    r.setup = [] {
        RIG.build();
        CLAY = iparam("clay", 1, 0, 1, "серая глина вместо текстур");
        double t0 = forge::now(); HD.init(); printf("[human] head init %.2fs\n", forge::now() - t0);
    };
    r.build = [] { double t0 = forge::now(); head(); eyes(); if (LOD == 0) printf("[human] build %.2fs\n", forge::now() - t0); };
    r.ao.sees = [](int g) { return gHead | gEye | gBody; };
    r.ao.radius = [](const Piece& P) { return .03f; };
    r.atlases = { {4096, 2048, "tex_human", "human"}, {4096, 2048, "tex_human_head", "human_head"} };
    r.meshFile = "human.mesh"; r.partNames = { "body", "head" };
    r.view.title = "human"; r.view.poses = 3;
    r.view.pose = [](int k, ViewPose& vp) { Pose p; setPose(p, k); p.skinningMatrices(RIG.skel, vp.bones); };
    r.view.shots = { {"f0_front",1,0.f,.02f,.75f,1.67f,20}, {"f1_three",1,-.62f,.04f,.75f,1.67f,20}, {"f2_side",1,1.5707f,.02f,.75f,1.67f,20},
                     {"f3_back",1,2.6f,.10f,.80f,1.68f,20}, {"f4_low",1,-.35f,-.30f,.75f,1.66f,20}, {"f5_turn",2,-.15f,.05f,.75f,1.67f,20},
                     {"f6_eye",1,-.30f,.03f,.30f,1.69f,20}, {"f7_ear",1,1.5707f,0.f,.32f,1.68f,20} };
    return r;
}
FORGE_MAIN(human)
