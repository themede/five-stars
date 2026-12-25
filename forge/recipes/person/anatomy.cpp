// anatomy.cpp - looks at a person from the inside out.
//   forge look anatomy                      bones and muscles
//   forge look anatomy --set layer=0        bones only        --set layer=2: skin
//   ... --set female=1  --set muscle=0..200  --set fat=0..200  --set figure=1..7 (thin, runner, athlete, bodybuilder, strongman, stout, obese)
//   ... --set seed=1..9999                  another person: skull, face, build, age (0 the typical one)
//   ... --set tense=0..100                  every muscle pulled tight
//   ... --set region=1..5                   skull, trunk, arm, leg, face alone (0 all)
#include "../../lib/anatomy/person.h"
using namespace anat;
static Body B; static int LAYER = 1, REGION = 0;
struct Made { TriMesh m; int bone; Vec3 c; bool skin; };
static std::vector<Made> MESHES;                         // made once: every level simplifies the same mesh

static Vec3 colourOf(Layer l) {
    switch (l) {
        case Layer::Bone: return Vec3(.86f,.81f,.70f);
        case Layer::Cartilage: return Vec3(.70f,.78f,.80f);
        case Layer::Tendon: return Vec3(.88f,.86f,.80f);
        case Layer::Fat: return Vec3(.90f,.78f,.45f);
        case Layer::Skin: return Vec3(.70f,.55f,.47f);
        case Layer::Tooth: return Vec3(.90f,.89f,.84f);
        case Layer::Eye: return Vec3(.88f,.88f,.88f);
        default: return Vec3(.62f,.20f,.17f);
    }
}
static TriMesh meshOf(const Field& f, Vec3 lo, Vec3 hi, float h, float err) {
    TriMesh m; surfaceNets(f, lo, hi, h, m); DecOpt o; o.err = err; o.maxEdge = .02f; decimate(&f, m, o); m.compact(); for (FV& q : m.v) q.p = uneven(B, q.p); return m;
}
static void makeMeshes() {
    for (const Part& p : B.parts) {
        if (LAYER == 0 && p.layer != Layer::Bone && p.layer != Layer::Cartilage && p.layer != Layer::Tooth) continue;
        const Vec3 d = p.hi - p.lo; const float h0 = clampf(std::min(d.x, std::min(d.y, d.z))/14, .0007f, .0025f);   // a finger bone needs a finer grid than a femur
        const float h = p.thin > 0 ? std::min(h0, std::max(.0005f, p.thin*.5f)) : h0;                                 // a sheet thinner than the grid tears into scales
        Made q; q.m = meshOf(p.f, p.lo, p.hi, h, h0*.08f); q.bone = p.bone; q.c = colourOf(p.layer); q.skin = false;
        if (q.m.tris()) MESHES.push_back(std::move(q)); else printf("[anatomy] EMPTY %s\n", p.name.c_str());
    }
}
static void makeSkin() {
    Vec3 lo(1e9f,1e9f,1e9f), hi = lo*-1.f; for (const Part& p : B.parts) { lo = minV(lo, p.lo); hi = maxV(hi, p.hi); }
    const Vec3 pad(.03f,.03f,.03f); Made q;
    q.m = meshOf(skin::surface(B), lo - pad, hi + pad, REGION ? .002f : .004f, .0004f); q.bone = B.rig.pelvis; q.c = colourOf(Layer::Skin); q.skin = true;
    MESHES.push_back(std::move(q));
}

static Recipe anatomy() {
    Recipe r; r.name = "anatomy";
    r.setup = [] {
        LAYER = iparam("layer", 1, 0, 2, "0 кости, 1 кости и мышцы, 2 кожа"); REGION = iparam("region", 0, 0, 5, "0 всё, 1 череп, 2 туловище, 3 рука, 4 нога, 5 лицо");
        const int seed = iparam("seed", 0, 0, 9999, "номер человека, 0 обычный"); Who w = personWho((uint32_t)seed, iparam("female", 0, 0, 1, "0 мужчина, 1 женщина") != 0);
        const int fig = iparam("figure", 0, 0, (int)Figure::Count - 1, "0 как есть, 1 худой, 2 бегун, 3 атлет, 4 бодибилдер, 5 силач, 6 полный, 7 очень полный"); if (fig) w.shape = figureShape((Figure)fig);
        const int mu = iparam("muscle", -1, -1, 200, "мышцы, %, -1 как есть"), fa = iparam("fat", -1, -1, 200, "жир, %, -1 как есть"); if (mu >= 0) w.shape.setMuscle(mu*.01f); if (fa >= 0) w.shape.fat = fa*.01f;
        const int age = iparam("age", 0, 0, 90, "возраст, 0 как есть"); if (age) w.age = (float)std::max(18, age);
        const int tense = iparam("tense", 0, 0, 100, "напряжение мышц, %"); for (float& t : w.tense) t = tense*.01f;
        double t0 = forge::now(); B = person(w, REGION); MESHES.clear(); if (LAYER < 2) makeMeshes(); else makeSkin();
        printf("[anatomy] %zu parts, %zu landmarks, meshed in %.1f s\n", B.parts.size(), B.marks.size(), forge::now() - t0);
    };
    r.build = [] {
        for (const Made& q : MESHES) {
            With k; G.w = rigid(q.bone); G.shade = q.skin ? kShadeSkin : kShadeMaps; const Vec3 c = q.c;
            G.paint = [c](const S&, M& m) { m.c = c; m.r = .6f; };
            ChartOptions co; co.lodErr[1] = .0008f; co.lodErr[2] = .003f; addTriMesh(q.m, co);
        }
    };
    r.ao.sees = [](int) { return 1; }; r.ao.radius = [](const Piece&) { return .04f; };
    r.atlases = { {4096, 2048, "tex_anatomy", "anatomy"} }; r.meshFile = "anatomy.mesh"; r.partNames = { "body" };
    r.view.title = "anatomy"; r.view.poses = 2;
    r.view.pose = [](int, ViewPose& vp) { Pose p; p.init(B.rig.skel); p.resetToBind(B.rig.skel); p.computeWorld(B.rig.skel); p.skinningMatrices(B.rig.skel, vp.bones); };
    r.view.shots = { {"b0_front",1,0.f,.02f,4.0f,.92f,28}, {"b1_three",1,-.7f,.04f,4.0f,.92f,28}, {"b2_side",1,1.5707f,.02f,4.0f,.92f,28}, {"b3_back",1,3.1416f,.02f,4.0f,.92f,28},
                     {"h_front",1,0.f,.02f,.95f,1.65f,24}, {"h_side",1,1.5707f,.02f,.95f,1.65f,24}, {"t_front",1,-.3f,.05f,1.7f,1.25f,26}, {"l_side",1,.9f,.05f,1.9f,.48f,30} };
    return r;
}
FORGE_MAIN(anatomy)
