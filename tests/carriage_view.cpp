// =============================================================================
//  carriage_view.cpp - the figures side by side in the new bodies, to look at.
//
//    carriage_view                              the six sheets of docs/anatomy/proof/carriage
//    carriage_view row walk_front               one of them: walk_front walk_side walk_back jog_side stand before_after
//    carriage_view film <motion> <view> <name> [-plain] figure:female:age ...
//                                               a strip of moments for each person, one under the other
//        motion: walk jog sprint start stop turn about up down crouch stand sit      view: front side back quarter
//        -plain: without the layer      -blind: letters for names, for a reviewer who must not know
//
//  Bodies come from build_carriage\bodies (carriage_bake); who is not there wears the
//  mesh of today. Writes <exe folder>\shots\<name>.png. In a row everybody is at the
//  same moment of the step.
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MP /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//        tests\carriage_view.cpp src\anim\Carriage.cpp src\anim\Alive.cpp src\anim\Locomotion.cpp src\anim\BodyFit.cpp
//        src\anim\Seated.cpp src\anim\SitDown.cpp src\anim\VehicleEntry.cpp src\anim\Swim.cpp src\anim\WeaponHold.cpp
//        src\game\Character.cpp src\game\Physique.cpp src\game\Fitness.cpp src\game\BodyMass.cpp src\game\Person.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\anim\Hands.cpp src\vehicle\Locators.cpp src\vehicle\Chassis.cpp
//        src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//        src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//        src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//        src\render\MeshBuilder.cpp src\render\DevUI.cpp
//        /Fobuild\tobj\ /Fe:build_carriage\carriage_view.exe
//        /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#include "skeleton_stage.h"
#include "carriage_walk.h"
#include "../src/anim/SitDown.h"
#include <map>
using namespace pm;

static const char* const kBodies = "build_carriage\\bodies";
constexpr int kPropBone = 0;                      // the root moves no skin: its slot carries the steps, the chair

struct Frame { Pose pose; std::vector<Mat4> bones; };

// Everything about the spot `at` on the ground, looked at along `yaw`.
static Frame take(FigureWalker& f, const Pose& p, const Vec3& at, float yaw) {
    Frame r; r.pose = p;
    f.w.fit.palette(p, r.bones);
    r.bones[kPropBone] = Mat4::identity();
    const Mat4 back = matTranslate(-at) * matFromQuatPos(Quat::rotY(-yaw), Vec3());
    for (Mat4& m : r.bones) m = m * back;
    for (Vec3& q : r.pose.worldPos) q = transformPoint(back, q);
    r.pose.worldPos[(size_t)f.w.rig.root] = Vec3();
    return r;
}
static Frame take(FigureWalker& f, float yaw) {
    Vec3 at = f.w.body.state().pos; at.y = f.w.loco.groundY();
    return take(f, f.w.pose, at, yaw);
}
static float yawOf(const FigureWalker& f) { return f.w.body.state().yaw; }

static SeatPlace chair() {
    SeatPlace s; s.at = Vec3(0, 0, 0); s.clear = Vec3(0, 0, 0.90f);
    return s;
}

static std::vector<Frame> film(const FigurePerson& p, bool layer, const std::string& what, int n) {
    FigureWalker f; f.init(p, layer); f.living = true;         // as in the game
    const float dt = 1.0f / 120.0f;
    std::vector<Frame> out;
    GaitCommand c; const Vec3 ahead(0, 0, 1);
    c.gait = what == "jog" || what == "stop" ? 1 : what == "sprint" ? 2 : 0;
    c.crouch = what == "crouch";
    const auto run = [&](float t) { for (int i = 0; i < (int)(t * 120); ++i) f.step(dt, c); };
    const auto phase = [&](float from, bool wrap) {
        for (int i = 0; wrap && i < 400 && f.w.loco.gaitPhase() < 0.9f; ++i) f.step(dt, c);
        for (int i = 0; wrap && i < 400 && f.w.loco.gaitPhase() > 0.5f; ++i) f.step(dt, c);
        for (int i = 0; i < 400 && f.w.loco.gaitPhase() < from; ++i) f.step(dt, c);
    };
    if (what == "stand") { run(3); for (int k = 0; k < n; ++k) { run(2); out.push_back(take(f, 0)); } return out; }
    if (what == "sit") {
        SitDown s; s.init(&f.w.rig);
        run(2);
        s.sit(chair(), Vec3(0, 0, 0.90f), PI, nullptr);
        Pose q = f.w.pose;
        // Turning takes its steps; the pictures begin when the back is to the seat.
        const auto shown = [&](float t) { for (int i = 0; i < (int)(t * 120); ++i) { s.update(dt, q); if (layer) f.carriage.seat(dt, q); } };
        for (int i = 0; i < 600 && s.feet().z > 0.62f; ++i) shown(1.01f / 120);
        for (int k = 0; k < n; ++k) { out.push_back(take(f, q, Vec3(0, 0, 0.35f), 0)); shown(k < n - 1 ? 0.26f : 0); }
        std::printf("  soles over the ground on the chair, %s%s: %.0f %.0f mm (standing %.0f)\n", p.name.c_str(), layer ? "" : " plain", 1000 * (q.worldPos[(size_t)f.w.rig.foot[0]].y), 1000 * q.worldPos[(size_t)f.w.rig.foot[1]].y, 1000 * f.w.pose.worldPos[(size_t)f.w.rig.foot[0]].y);
        return out;
    }
    if (what == "up" || what == "down") {
        f.useStairs(); c.dir = ahead;
        const float from = what == "up" ? 5.0f : 4.0f + 2.9f + 3.0f + 0.8f;
        for (int i = 0; i < 4000 && f.w.body.state().pos.z < from; ++i) f.step(dt, c);
        phase(0, true);
        for (int k = 0; k < n; ++k) { phase((float)k / (float)n, false); Vec3 at = f.w.body.state().pos; at.y = f.w.loco.groundY() - 0.22f;
            Frame q = take(f, f.w.pose, at, 0);
            // The mesh has four treads; they go to where this one stands.
            const float up = what == "up" ? 1.0f : -1.0f, first = what == "up" ? 4.0f : 4.0f + 2.9f + 3.0f;
            const float n0 = std::floor((f.w.body.state().pos.z - first) / 0.29f) - 1.0f;
            q.bones[kPropBone] = matTranslate(Vec3(0, (what == "up" ? 0.165f : 1.485f) + up * 0.165f * n0, first + 0.29f * n0)) * q.bones[kPropBone];
            out.push_back(q); }
        return out;
    }
    if (what == "start") { run(2); c.dir = ahead; for (int k = 0; k < n; ++k) { out.push_back(take(f, 0)); run(0.14f); } return out; }
    if (what == "about") { run(2); c.dir = -ahead; for (int k = 0; k < n; ++k) { out.push_back(take(f, 0)); run(0.13f); } return out; }
    c.dir = ahead; run(6);
    phase(0, true);
    if (what == "turn") { c.dir = Vec3(1, 0, 0); for (int k = 0; k < n; ++k) { out.push_back(take(f, 0)); run(0.13f); } return out; }
    if (what == "stop") { c.dir = Vec3(); for (int k = 0; k < n; ++k) { out.push_back(take(f, 0)); run(0.13f); } return out; }
    for (int k = 0; k < n; ++k) { phase((float)k / (float)n, false); out.push_back(take(f, yawOf(f))); }
    return out;
}

// ---------------------------------------------------------------------------
//  Meshes. Painted as a shirt and trousers: these are pictures of a walk.
// ---------------------------------------------------------------------------
static void box(SkinMeshData& d, const Vec3& lo, const Vec3& hi, const Vec3& col) {
    for (int a = 0; a < 3; ++a) for (int s = 0; s < 2; ++s) {
        const uint32_t base = (uint32_t)d.verts.size();
        for (int k = 0; k < 4; ++k) {
            const float u = k == 1 || k == 2 ? 1.0f : 0.0f, v = k > 1 ? 1.0f : 0.0f;
            float q[3]; const float l[3] = { lo.x, lo.y, lo.z }, h[3] = { hi.x, hi.y, hi.z };
            q[a] = s ? h[a] : l[a]; q[(a + 1) % 3] = lerpf(l[(a + 1) % 3], h[(a + 1) % 3], u); q[(a + 2) % 3] = lerpf(l[(a + 2) % 3], h[(a + 2) % 3], v);
            float m[3] = { 0, 0, 0 }; m[a] = s ? 1.0f : -1.0f;
            SkinVertex x; x.pos = Vec3(q[0], q[1], q[2]); x.nrm = Vec3(m[0], m[1], m[2]); x.col = col; x.bone[0] = (uint8_t)kPropBone;
            d.verts.push_back(x);
        }
        for (uint32_t k : { 0u, 1u, 2u, 0u, 2u, 3u }) d.idx.push_back(base + (s ? k : (k == 1 ? 2u : k == 2 ? 1u : k)));
    }
}
static SkinMeshData dressed(const RealBody& b) {
    SkinMeshData d;
    for (uint32_t i = 0; i < (uint32_t)b.file.verts.size(); ++i) {
        const BakedVert& v = b.file.verts[i];
        SkinVertex x; x.pos = v.pos; x.nrm = v.nrm;
        for (int k = 0; k < 4; ++k) { x.bone[k] = v.bone[k]; x.weight[k] = v.weight[k]; }
        const float ax = std::fabs(v.pos.x), y = v.pos.y;
        int m = 0; for (int k = 1; k < 4; ++k) if (v.weight[k] > v.weight[m]) m = k;
        const bool arm = v.bone[m] >= 7 && v.bone[m] <= 17 && ax > 0.15f;
        const bool skin = y > 1.47f || (arm && y < 1.20f) || (!arm && y < 0.075f && y > 1);
        x.col = i >= b.file.skin ? Vec3(0.85f, 0.85f, 0.85f) : skin ? Vec3(0.72f, 0.52f, 0.42f)
              : !arm && y < 0.10f ? Vec3(0.09f, 0.08f, 0.08f) : !arm && y < 1.02f ? Vec3(0.16f, 0.18f, 0.24f) : Vec3(0.42f, 0.50f, 0.56f);
        d.verts.push_back(x);
    }
    d.idx = b.file.tris;
    return d;
}

struct Gallery {
    SkeletonStage st;
    std::map<std::shared_ptr<const RealBody>, int> mesh;      // keeps the body: its address is its name
    int steps = -1, seat = -1;
    int of(const FigurePerson& p) {
        if (!p.real) return 0;
        auto it = mesh.find(p.real);
        if (it == mesh.end()) it = mesh.emplace(p.real, st.addMesh(dressed(*p.real))).first;
        return it->second;
    }
    void add(const FigurePerson& p, const Frame& f, const std::string& name, const std::string& what) {
        StagePerson& s = st.add(p.rig, std::wstring(name.begin(), name.end()), &f.pose);
        s.bones = f.bones; s.mesh = of(p); s.room = what == "turn" || what == "about" || what == "sit" ? 0.42f : what == "up" || what == "down" ? 0.60f : 0.30f;
        const Vec3 grey(0.50f, 0.48f, 0.45f);
        if (what == "up" || what == "down") {
            if (steps < 0) {
                SkinMeshData d;
                for (int i = 0; i < 4; ++i) {
                    const float y = (what == "up" ? 0.165f : -0.165f) * (float)i, z = 0.29f * (float)i;
                    box(d, Vec3(-0.40f, y - 0.03f, z), Vec3(0.40f, y, z + 0.29f), grey);
                }
                steps = st.addMesh(d);
            }
            s.mesh2 = steps;
        }
        if (what == "sit") {
            if (seat < 0) {
                SkinMeshData d; const SeatPlace c = chair();
                box(d, Vec3(-0.22f, c.height - 0.04f, 0.0f), Vec3(0.22f, c.height, c.depth), grey);
                box(d, Vec3(-0.22f, 0.0f, -0.04f), Vec3(0.22f, 0.92f, 0.0f), grey);
                seat = st.addMesh(d);
            }
            s.mesh2 = seat;
        }
    }
};

static FigurePerson who(int f, float age = 30, float female = 0) {
    FigurePerson p = realOf(kBodies, f, age, female);
    return p.real ? p : figureOf(f, age, female);
}

int main(int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    Gallery g; SkeletonStage& st = g.st;
    if (!st.open(1760, 700)) return 0;
    st.showBones = st.showHeads = st.showRuler = st.showJoints = false;
    st.gap = 0.04f;

    if (mode == "film") {
        if (argc < 6) { std::printf("carriage_view film <motion> <view> <name> [-plain] figure:female:age ...\n"); return 2; }
        const std::string what = argv[2], view = argv[3];
        bool layer = true, blind = false;
        st.maxShotHeight = 330;
        char letter = 'A';
        st.sheetBegin(1);
        for (int i = 5; i < argc; ++i) {
            if (!std::strcmp(argv[i], "-plain")) { layer = false; continue; }
            if (!std::strcmp(argv[i], "-blind")) { blind = true; continue; }
            int f = 0, w = 0, age = 30; uint32_t seed = 0;
            if (argv[i][0] == 's') { sscanf_s(argv[i], "s%u:%d:%d", &seed, &f, &w); if (!std::strchr(argv[i], ':')) w = -1; }      // s12 of the street, s12:7:1 of a kind
            else if (sscanf_s(argv[i], "%d:%d:%d", &f, &w, &age) != 3) { std::printf("what is '%s'?\n", argv[i]); return 2; }
            const FigurePerson p = seed ? streetPerson(kBodies, seed, (Figure)f, (float)w) : who(f, (float)age, (float)w);
            const int n = what == "stand" ? 3 : what == "walk" || what == "jog" || what == "sprint" || what == "crouch" ? 8 : 10;
            const std::vector<Frame> strip = film(p, layer, what, n);
            st.clear();
            for (size_t k = 0; k < strip.size(); ++k) g.add(p, strip[k], k ? "" : blind ? std::string(1, letter) : p.name, what);
            ++letter;
            st.look(StageFrame::Bodies, view == "front" ? StageView::Front : view == "side" ? StageView::Side : view == "back" ? StageView::Back : StageView::Quarter);
            st.shot("tile_" + std::string(argv[4]) + std::to_string(i));
        }
        st.sheetEnd(argv[4]);
        return 0;
    }

    const std::string only = mode == "row" && argc > 2 ? argv[2] : "";
    st.maxShotHeight = 420;
    std::vector<FigurePerson> row;
    for (int f : { 1, 2, 0, 3, 4, 5, 6, 7 }) row.push_back(who(f));
    row.push_back(who(0, 75)); row.push_back(who(7, 30, 1));
    const struct { const char* name; const char* what; StageView view; } sheets[] = {
        { "walk_front", "walk", StageView::Front }, { "walk_side", "walk", StageView::Side }, { "walk_back", "walk", StageView::Back },
        { "jog_side", "jog", StageView::Side }, { "stand", "stand", StageView::Front } };
    for (const auto& sh : sheets) {
        if (!only.empty() && only != sh.name) continue;
        const int n = !std::strcmp(sh.what, "stand") ? 1 : 4;
        std::vector<std::vector<Frame>> f;
        for (const FigurePerson& p : row) f.push_back(film(p, true, sh.what, n));
        st.sheetBegin(1);
        for (int k = 0; k < n; ++k) {
            st.clear();
            for (size_t i = 0; i < row.size(); ++i) g.add(row[i], f[i][(size_t)k], k ? "" : row[i].name, sh.what);
            st.look(StageFrame::Bodies, sh.view);
            st.shot(std::string("tile_") + sh.name + std::to_string(k));
        }
        st.sheetEnd(sh.name);
    }
    if (only.empty() || only == "before_after") {
        st.sheetBegin(1);
        for (const FigurePerson& p : { row[7], row[4], row[8] }) for (int layer = 0; layer < 2; ++layer) {
            const std::vector<Frame> f = film(p, layer != 0, "walk", 8);
            st.clear();
            for (size_t i = 0; i < f.size(); ++i) g.add(p, f[i], i ? "" : p.name + (layer ? ": now" : ": without"), "walk");
            st.look(StageFrame::Bodies, p.phys.age > 50 ? StageView::Side : StageView::Front);
            st.shot("tile_ba_" + p.name.substr(0, 4) + std::to_string(layer));
        }
        st.sheetEnd("before_after");
    }
    return 0;
}
