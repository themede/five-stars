// =============================================================================
//  person_row.cpp - the row of people as a contact sheet, nothing else.
//
//  The shortest program that uses skeleton_stage.h: copy it to start a sheet of
//  your own. Writes build_skel_lab\shots\row_*.png.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MP /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//        tests\person_row.cpp src\anim\Skeleton.cpp src\anim\BodyPlan.cpp
//        src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//        src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//        src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//        src\render\MeshBuilder.cpp src\render\DevUI.cpp
//        /Fobuild_skel_lab\tobj\ /Fe:build_skel_lab\person_row.exe
//        /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#include "skeleton_stage.h"

using namespace pm;

int main() {
    SkeletonStage st;
    if (!st.open()) return 0;
    for (const RowPerson& w : skeletonRow()) {
        HumanRig r;
        r.build(planFor(w.spec));
        StagePerson& p = st.add(r, w.name);
        p.notef(L"%.0f см", r.height * 100.0f);
        p.notef(L"%.1f гол", stageHeads(r));
    }
    st.look(StageFrame::Bodies, StageView::Front); st.shot("row_front");
    st.look(StageFrame::Bodies, StageView::Side);  st.shot("row_side");
    st.look(StageFrame::Heads, StageView::Front);  st.shot("row_heads");
    st.look(StageFrame::Heads, StageView::Side);   st.shot("row_heads_side");
    st.look(StageFrame::Hands, StageView::Side);   st.shot("row_hands");
    st.look(StageFrame::Feet, StageView::Side);    st.shot("row_feet");
    return 0;
}
