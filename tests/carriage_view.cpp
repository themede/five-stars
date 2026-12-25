// =============================================================================
//  carriage_view.cpp - the figures walking side by side, to look at.
//
//    carriage_view                   every sheet
//    carriage_view walk_front        one: walk_front walk_side walk_back jog_side stand before_after
//
//  Writes <exe folder>\shots\<sheet>.png. In a row everybody is at the same moment
//  of the step. before_after: the obese, the bodybuilder and the old man through a
//  whole cycle, without the layer above and with it below.
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MP /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//        tests\carriage_view.cpp src\anim\Carriage.cpp src\anim\Locomotion.cpp src\anim\BodyFit.cpp
//        src\anim\Seated.cpp src\anim\Swim.cpp src\anim\WeaponHold.cpp
//        src\game\Character.cpp src\game\Physique.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp
//        src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//        src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//        src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//        src\render\MeshBuilder.cpp src\render\DevUI.cpp
//        /Fobuild\tobj\ /Fe:build_carriage\carriage_view.exe
//        /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#include "skeleton_stage.h"
#include "carriage_walk.h"
using namespace pm;

struct Frame { Pose pose; std::vector<Mat4> bones; };

static Frame take(FigureWalker& f) {
    Frame r; r.pose = f.w.pose;
    const size_t root = (size_t)f.w.rig.root;
    r.pose.localPos[root] = Vec3(0, r.pose.localPos[root].y, 0);
    r.pose.localRot[root] = Quat::identity();
    r.pose.computeWorld(f.w.rig.skel);
    f.w.fit.palette(r.pose, r.bones);
    return r;
}

// `n` moments of one cycle, or of ten seconds of standing.
static std::vector<Frame> film(const FigurePerson& p, bool layer, int gait, int n) {
    FigureWalker f; f.init(p, layer);
    GaitCommand c; c.gait = std::max(gait, 0); if (gait >= 0) c.dir = Vec3(0, 0, 1);
    const float dt = 1.0f / 120.0f;
    std::vector<Frame> out;
    for (int i = 0; i < 720; ++i) f.step(dt, c);
    if (gait < 0) { for (int k = 0; k < n; ++k) { for (int i = 0; i < 240; ++i) f.step(dt, c); out.push_back(take(f)); } return out; }
    for (int i = 0; i < 400 && f.w.loco.gaitPhase() < 0.9f; ++i) f.step(dt, c);
    for (int i = 0; i < 400 && f.w.loco.gaitPhase() > 0.5f; ++i) f.step(dt, c);
    for (int k = 0; k < n; ++k) {
        for (int i = 0; i < 400 && f.w.loco.gaitPhase() < (float)k / (float)n; ++i) f.step(dt, c);
        out.push_back(take(f));
    }
    return out;
}

int main(int argc, char** argv) {
    const std::string only = argc > 1 ? argv[1] : "";
    SkeletonStage st;
    if (!st.open(1760, 700)) return 0;
    st.showBones = st.showHeads = st.showRuler = st.showJoints = false;
    st.gap = 0.10f;
    st.maxShotHeight = 420;

    std::vector<FigurePerson> row;
    for (int f : { 1, 2, 0, 3, 4, 5, 6, 7 }) row.push_back(figureOf(f));
    row.push_back(figureOf(0, 78)); row.push_back(figureOf(7, 35, 1));

    const struct { const char* name; int gait; StageView view; } sheets[] = {
        { "walk_front", 0, StageView::Front }, { "walk_side", 0, StageView::Side }, { "walk_back", 0, StageView::Back },
        { "jog_side", 1, StageView::Side }, { "stand", -1, StageView::Front } };
    for (const auto& sh : sheets) {
        if (!only.empty() && only != sh.name) continue;
        const int n = sh.gait < 0 ? 1 : 4;
        std::vector<std::vector<Frame>> f;
        for (const FigurePerson& p : row) f.push_back(film(p, true, sh.gait, n));
        st.sheetBegin(1);
        for (int k = 0; k < n; ++k) {
            st.clear();
            for (size_t i = 0; i < row.size(); ++i) {
                StagePerson& s = st.add(row[i].rig, k ? std::wstring() : std::wstring(row[i].name.begin(), row[i].name.end()), &f[i][(size_t)k].pose);
                s.bones = f[i][(size_t)k].bones;
            }
            st.look(StageFrame::Bodies, sh.view);
            st.shot(std::string("tile_") + sh.name + std::to_string(k));
        }
        st.sheetEnd(sh.name);
    }
    if (only.empty() || only == "before_after") {
        st.sheetBegin(1);
        for (const FigurePerson& p : { row[7], row[4], row[8] }) for (int layer = 0; layer < 2; ++layer) {
            const std::vector<Frame> f = film(p, layer != 0, 0, 8);
            st.clear();
            for (size_t i = 0; i < f.size(); ++i) {
                const std::string n = i ? "" : p.name + (layer ? ": now" : ": without");
                StagePerson& s = st.add(p.rig, std::wstring(n.begin(), n.end()), &f[i].pose);
                s.bones = f[i].bones;
            }
            st.look(StageFrame::Bodies, p.phys.age > 50 ? StageView::Side : StageView::Front);
            st.shot("tile_ba_" + p.name.substr(0, 4) + std::to_string(layer));
        }
        st.sheetEnd("before_after");
    }
    return 0;
}
