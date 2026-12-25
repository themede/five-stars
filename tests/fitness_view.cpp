// =============================================================================
//  fitness_view.cpp - the story of one man on the body the game wears today.
//
//  Writes <exe's folder>\shots\fitness_*.png: the same man thin, stout, a
//  bodybuilder and thin again. The joints and the thickness come out of
//  Fitness -> BodySpec -> planFor(). Today's body knows only mass over height,
//  so the bodybuilder looks like a stout man of his weight: that is what the new
//  body (docs/anatomy/PLAN.md) is for, and the numbers under the names say it.
//
//  Build (never into build\):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MP /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//        tests\fitness_view.cpp src\game\Fitness.cpp src\game\Person.cpp src\game\Physique.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp
//        src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//        src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//        src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//        src\render\MeshBuilder.cpp src\render\DevUI.cpp
//        /Fobuild_fitness\tobj\ /Fe:build_fitness\fitness_view.exe
//        /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#include "skeleton_stage.h"
#include "../src/game/Fitness.h"

using namespace pm;

int main() {
    SkeletonStage st;
    if (!st.open()) return 0;

    BodySpec who;
    who.age = 25; who.height = 1.80f;
    FitBody b = fitFromShape(who, figureShape(Figure::Thin));
    beyondNature(b, true);
    const auto stand = [&](const wchar_t* name) {
        HumanRig r;
        r.build(personOf(b, who).plan);
        const FigureShape s = shapeOf(b);
        StagePerson& p = st.add(r, name);
        p.notef(L"%.0f kg", massOf(b));
        p.notef(L"fat %.0f%%", 100 * fatShare(b));
        p.notef(L"muscle %.0f kg", muscleOf(b));
        p.notef(L"shape %.1f / %.1f", s.muscle[kChestMuscles], s.fat);
    };
    const auto months = [&](int n, const Routine& r) { for (int w = 0; w < n * 30 / 7; ++w) live(b, 7 * kDay, routine(b, r)); };

    stand(L"thin");
    Routine r;
    r.surplus = 550; r.day = .8f;             months(24, r); stand(L"2 years: ate");
    r = Routine(); r.surplus = -600; r.sets = 14; r.protein = 1.8f; r.cardio = 2;
                                              months(12, r); stand(L"3: diet, gym");
    r.surplus = 90; r.sets = 20; r.cardio = 0; months(48, r); stand(L"7: trained");
    r = Routine(); r.surplus = -150;          months(48, r); stand(L"11: stopped");

    st.look(StageFrame::Bodies, StageView::Front); st.shot("fitness_front");
    st.look(StageFrame::Bodies, StageView::Side);  st.shot("fitness_side");
    return 0;
}
