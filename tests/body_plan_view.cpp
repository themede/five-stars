// =============================================================================
//  body_plan_view.cpp - the people of planFor(), for the eye.
//
//  Numbers are in body_plan.cpp; this is what they look like: the whole row
//  against a ruler, a child growing up at two-year steps, grown people of one
//  stature who differ by two standard deviations, and build from slight to
//  heavy. The body is a resident of forge's, clothed, put on by BodyFit.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MP /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//        tests\body_plan_view.cpp src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\anim\BodyFit.cpp
//        src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//        src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//        src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//        src\render\MeshBuilder.cpp src\render\DevUI.cpp
//        /Fobuild_skel_measure\tobj\ /Fe:build_skel_measure\body_plan_view.exe
//        /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#include "skeleton_stage.h"
#include "body_fit_row.h"

using namespace pm;

static SkeletonStage g_st;
static HumanRig g_ref;
static int g_mesh[2] = { 0, 0 };           // man, woman
static HeadMarks g_marks[2];

// Body and head of a resident as one mesh.
static void loadResident(const char* name, int slot) {
    FitMesh m;
    if (!residentMesh("C:/projects/person/assets/character", name, 1, m)) return;
    SkinMeshData d = m.body;
    const uint32_t base = (uint32_t)d.verts.size();
    d.verts.insert(d.verts.end(), m.head.verts.begin(), m.head.verts.end());
    for (uint32_t i : m.head.idx) d.idx.push_back(base + i);
    g_mesh[slot] = g_st.addMesh(d);
    g_marks[slot] = m.marks;
}

static StagePerson& put(const BodySpec& s, const wchar_t* name, bool manMesh = true) {
    HumanRig r;
    r.build(planFor(s));
    StagePerson& p = g_st.add(r, name);
    const int slot = manMesh ? 0 : 1;
    HumanRig meshRig = g_ref;
    if (!manMesh) {                                     // her mesh has her shape already
        const BodyPlan her = meshPlan(1.0f);
        meshRig.build(her);
    }
    BodyFit fit;
    fit.build(meshRig, r, g_marks[slot]);
    fit.palette(p.pose, p.bones);
    p.mesh = g_mesh[slot];
    p.notef(L"%.0f cm", r.height * 100.0f);
    p.notef(L"%.1f heads", r.height / (0.232f * r.plan.headSize));
    return p;
}

static BodySpec who(float age, float female, float height = 0.0f) {
    BodySpec s; s.age = age; s.female = female; s.height = height;
    return s;
}

int main() {
    if (!g_st.open()) return 0;
    g_ref.build();
    loadResident("ped_man", 0);
    loadResident("ped_woman", 1);

    for (const RowPerson& w : skeletonRow()) put(w.spec, w.name, w.spec.female < 0.5f || w.spec.age < 13.0f);
    g_st.look(StageFrame::Bodies, StageView::Front); g_st.shot("plan_row_front");
    g_st.look(StageFrame::Bodies, StageView::Side);  g_st.shot("plan_row_side");
    g_st.look(StageFrame::Heads, StageView::Front);  g_st.shot("plan_heads_front");
    g_st.look(StageFrame::Hands, StageView::Side);   g_st.shot("plan_hands");
    g_st.look(StageFrame::Feet, StageView::Side);    g_st.shot("plan_feet");

    g_st.clear();
    struct Way { const wchar_t* name; float BodySpec::*z; } ways[] = {
        { L"legs", &BodySpec::legs }, { L"arms", &BodySpec::arms }, { L"shoulders", &BodySpec::shoulders },
        { L"hips", &BodySpec::hips }, { L"head", &BodySpec::head } };
    for (const Way& w : ways)
        for (float z : { -2.0f, 2.0f }) {
            BodySpec s = who(30, 0, 1.76f);
            s.*w.z = z;
            put(s, (std::wstring(w.name) + (z < 0 ? L" -2" : L" +2")).c_str());
        }
    g_st.look(StageFrame::Bodies, StageView::Front); g_st.shot("plan_spread");

    g_st.clear();
    for (float age : { 8.0f, 30.0f })
        for (float b : { -1.0f, 0.0f, 1.0f }) {
            BodySpec s = who(age, 0);
            s.build = b;
            wchar_t n[48];
            swprintf_s(n, L"%.0f y, %+.0f", age, b);
            put(s, n);
        }
    { BodySpec s = who(30, 0); s.height = 1.40f; put(s, L"30 y, 1.40"); }
    { BodySpec s = who(8, 0); s.height = 1.40f; put(s, L"8 y, 1.40"); }
    g_st.look(StageFrame::Bodies, StageView::Front); g_st.shot("plan_build");
    g_st.look(StageFrame::Bodies, StageView::Side);  g_st.shot("plan_build_side");

    // The thinnest and the heaviest there are: a BMI of 16 to 47 is what 99 of
    // 100 grown people have, 13.5 to 22 what a child of six has.
    g_st.clear();
    for (float bmi : { 13.5f, 15.4f, 22.0f }) {
        BodySpec s = who(6, 1);
        s.bmi = bmi;
        wchar_t n[48];
        swprintf_s(n, L"6 y, BMI %.0f", bmi);
        put(s, n);                                      // the woman's mesh has a bust: not before thirteen
    }
    for (int g = 0; g < 2; ++g)
        for (float bmi : { 16.0f, 28.0f, 37.0f, 47.0f }) {
            BodySpec s = who(40, (float)g);
            s.bmi = bmi;
            wchar_t n[48];
            swprintf_s(n, L"%s BMI %.0f", g ? L"F" : L"M", bmi);
            put(s, n, g == 0);
        }
    g_st.look(StageFrame::Bodies, StageView::Front); g_st.shot("plan_weight");
    g_st.look(StageFrame::Bodies, StageView::Side);  g_st.shot("plan_weight_side");

    // The same on the engine's own body, which takes the flesh as it is told:
    // what BodyFit makes of the residents is to be held against these.
    g_st.clear();
    for (int g = 0; g < 2; ++g)
        for (float bmi : { 16.0f, 23.0f, 28.0f, 33.0f, 37.0f, 47.0f }) {
            BodySpec s = who(40, (float)g);
            s.bmi = bmi;
            HumanRig r;
            r.build(planFor(s));
            wchar_t n[48];
            swprintf_s(n, L"%s BMI %.0f", g ? L"F" : L"M", bmi);
            g_st.add(r, n).notef(L"%.0f kg", bmi * r.height * r.height);
        }
    g_st.look(StageFrame::Bodies, StageView::Front); g_st.shot("plan_weight_raw");
    g_st.look(StageFrame::Bodies, StageView::Side);  g_st.shot("plan_weight_raw_side");
    return 0;
}
