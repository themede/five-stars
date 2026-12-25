// =============================================================================
//  rig_view.cpp - what rig_build, rig_retarget and rig_morph measure, to look at.
//
//  Three kinds of sheet, on the common stage (skeleton_stage.h):
//      rig_sockets_*   the row in the bind pose with every socket and locator
//      pose_*          one pose of an adult, then the same pose on children
//      morph_*         one person growing from two to thirty in a held pose
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MP /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//        tests\rig_view.cpp src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\anim\BodyFit.cpp
//        src\anim\BoneMap.cpp src\anim\Retarget.cpp src\anim\RigMorph.cpp
//        src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//        src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//        src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//        src\render\MeshBuilder.cpp src\render\DevUI.cpp
//        /Fobuild_skel_rig\tobj\ /Fe:build_skel_rig\rig_view.exe
//        /link user32.lib gdi32.lib gdiplus.lib
//
//  rig_view            everything
//  rig_view pose       only what starts with that word (sockets, pose, morph)
// =============================================================================
#include "skeleton_stage.h"
#include "rig_poses.h"
#include "../src/anim/RigMorph.h"

using namespace pm;

static std::string g_only;
static bool wanted(const char* what) { return g_only.empty() || g_only == what; }

static std::wstring wide(const char* s) { std::wstring w; while (*s) w += (wchar_t)*s++; return w; }

static Vec3 markColour(const HumanRig& r, int b) {
    const std::string& n = r.skel.bones[(size_t)b].name;
    if (n.rfind("socket_", 0) == 0) return Vec3(0.10f, 0.75f, 1.0f);
    if (n.rfind("plant", 0) == 0) return Vec3(1.0f, 0.45f, 0.1f);
    if (n == "com") return Vec3(1.0f, 0.1f, 0.1f);
    if (n == "sit") return Vec3(0.8f, 0.3f, 1.0f);
    if (n == "look") return Vec3(0.3f, 0.9f, 0.2f);
    return Vec3(1.0f, 0.3f, 0.7f);
}

static void sockets(SkeletonStage& st) {
    st.clear();
    const size_t row[] = { 0, 1, 2, 4, 6, 8, 13, 17, 18 };
    for (size_t k : row) {
        HumanRig r; r.build(planFor(rigPeople()[k].spec));
        Pose p; p.init(r.skel); p.computeWorld(r.skel);
        StagePerson& s = st.add(r, wide(rigPeople()[k].name), &p);
        for (int b = kHumanSkinBoneCount; b < kHumanBoneCount; ++b)
            s.mark(p.worldPos[(size_t)b], markColour(r, b), 4.0f);
    }
    st.showJoints = false;
    st.look(StageFrame::Bodies, StageView::Front); st.shot("rig_sockets_front");
    st.look(StageFrame::Bodies, StageView::Side);  st.shot("rig_sockets_side");
    st.look(StageFrame::Heads, StageView::Front);  st.shot("rig_sockets_heads");
    st.look(StageFrame::Heads, StageView::Side);   st.shot("rig_sockets_heads_side");
    st.showJoints = true;
}

static void poses(SkeletonStage& st) {
    HumanRig man; man.build(planFor(rigPeople()[13].spec));
    st.showBones = false; st.showJoints = false;
    for (const RigPose& q : rigPoses()) {
        st.clear();
        const Pose a = q.make(man);
        st.add(man, L"man 1.76", &a);
        for (size_t k : { size_t(6), size_t(4), size_t(2), size_t(0) }) {
            HumanRig kid; kid.build(planFor(rigPeople()[k].spec));
            Pose b; b.init(kid.skel);
            transferPose(man, a, kid, b);
            StagePerson& s = st.add(kid, wide(rigPeople()[k].name), &b);
            for (int i = 0; i < 2; ++i) s.mark(palmOf(kid, b, i), Vec3(1, 0.2f, 0.1f), 4.0f);
        }
        std::string n = q.name;
        for (char& c : n) if (c == ' ') c = '_';
        st.sheetBegin(2);
        st.look(StageFrame::Bodies, StageView::Front); st.shot("f", wide(q.name));
        st.look(StageFrame::Bodies, StageView::Side);  st.shot("s", wide(q.name));
        st.sheetEnd("pose_" + n);
    }
    st.showBones = true; st.showJoints = true;
}

static void morph(SkeletonStage& st) {
    HumanRig from; from.build(planFor(rigPeople()[0].spec));
    const BodyPlan to = planFor(rigPeople()[13].spec);
    for (size_t which : { size_t(1), size_t(4), size_t(2) }) {
        const RigPose& q = rigPoses()[which];
        st.clear();
        HumanRig r = from;
        Pose p = q.make(r);
        RigMorph m; m.to(r, to, 2.0f);
        for (int f = 0; f <= 120; ++f) {
            if (f % 20 == 0) {
                wchar_t t[32]; std::swprintf(t, 32, L"%.1f s", f / 60.0);
                st.add(r, t, &p);
            }
            m.step(1.0f / 60.0f, r, p);
        }
        std::string n = q.name;
        for (char& c : n) if (c == ' ') c = '_';
        st.sheetBegin(1);
        st.look(StageFrame::Bodies, StageView::Front); st.shot("f", wide(q.name));
        st.look(StageFrame::Bodies, StageView::Side);  st.shot("s", wide(q.name));
        st.sheetEnd("morph_" + n);
    }
}

int main(int argc, char** argv) {
    if (argc > 1) g_only = argv[1];
    SkeletonStage st;
    if (!st.open()) { std::printf("no window or no GPU: no pictures\n"); return 0; }
    if (wanted("sockets")) sockets(st);
    if (wanted("pose")) poses(st);
    if (wanted("morph")) morph(st);
    return 0;
}
