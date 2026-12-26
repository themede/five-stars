// =============================================================================
//  skin_state.cpp - does the skin follow what the body goes through, slowly?
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\skin_state.cpp ^
//         src\game\SkinState.cpp src\game\Fitness.cpp src\game\BodyMass.cpp src\game\Person.cpp ^
//         src\anim\MuscleWork.cpp src\anim\BodyPlan.cpp src\anim\SoftFlesh.cpp src\game\BodyHeat.cpp ^
//         src\game\Physique.cpp /Fobuild\tobj\ /Fe:build\skin_state.exe
// =============================================================================
#include <cmath>
#include <cstdio>
#include "../src/game/BodyHeat.h"
#include "../src/game/SkinState.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, float got) {
    std::printf("%s  %-66s %.4g\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}
static SkinState after(const SkinDrive& d, float seconds, float fps = 60, const FigureShape& s = FigureShape()) {
    SkinState k; k.init(3);
    for (int i = 0; i < (int)(seconds * fps); ++i) k.update(1 / fps, d, s);
    return k;
}

int main() {
    SkinDrive calm, hard, cold, afraid;
    hard.effort = 1; hard.coreC = 38.2f; hard.skinC = 35; hard.sweat = .8f;
    cold.skinC = 21; cold.coreC = 35.4f; cold.shiver = .8f;
    afraid.fear = 1;

    std::puts("-- what shows");
    const SkinState a = after(calm, 60), b = after(hard, 90), c = after(cold, 120), d = after(afraid, 10);
    check(a.blush() + a.pallor() + a.blue() + a.goose() + a.sweat() < .01f, "a calm person has nothing on the skin", a.blush() + a.sweat());
    check(b.blush() > .85f && b.sweat() > .7f && b.run() > .4f, "after a hard run: red, wet, running", b.run());
    check(b.goose() < .01f && b.pallor() < .01f, "and neither pale nor goosebumps", b.goose());
    check(c.pallor() > .6f && c.blue() > .6f && c.goose() > .7f, "in the cold: pale, blue lips, goosebumps", c.blue());
    check(c.sweat() < .05f && c.blush() < .05f, "and dry", c.sweat());
    check(d.pallor() > .7f && d.blush() < .1f, "afraid: pale at once", d.pallor());
    SkinDrive both = hard; both.fear = 1;
    check(after(both, 90).blush() < .5f * b.blush(), "fear wins over the blush", after(both, 90).blush());

    std::puts("-- slow, and the same at every frame rate");
    for (float fps : { 15.0f, 36.0f, 144.0f }) {
        const float same = std::fabs(after(hard, 12, fps).blush() - after(hard, 12, 60).blush());
        check(same < .01f, "blush after 12 s against 60 fps", same);
    }
    float fastest = 0;
    {
        SkinState k; k.init(1); float was = 0; SkinDrive wild; wild.shame = 1;
        for (int i = 0; i < 600; ++i) { k.update(1 / 60.0f, i % 120 < 60 ? hard : wild, FigureShape()); fastest = std::max(fastest, std::fabs(k.blush() - was) * 60); was = k.blush(); }
    }
    check(fastest < .12f, "nobody flashes red: the most in a second", fastest);
    SkinState rest = b; for (int i = 0; i < 60 * 300; ++i) rest.update(1 / 60.0f, calm, FigureShape());
    check(rest.blush() < .01f && rest.sweat() < .03f, "five minutes of rest take it away", rest.sweat());
    SkinState sea = b; SkinDrive swim = calm; swim.rinse = 1; for (int i = 0; i < 60 * 15; ++i) sea.update(1 / 60.0f, swim, FigureShape());
    check(sea.sweat() < .05f, "the sea washes the sweat off", sea.sweat());

    std::puts("-- sun");
    SkinDrive beach; beach.sun = 1; beach.days = .25f / 360; skinCover("tank", false, "shorts_swim", beach.cover);
    SkinState t; t.init(1, .1f); float day1 = 0;
    for (int day = 0; day < 21; ++day) { for (int i = 0; i < 360; ++i) t.update(1, beach, FigureShape()); if (!day) day1 = t.tan(kSkinForearm) - .1f; }
    check(day1 > .04f && day1 < .25f, "a day on the beach: a little", day1);
    check(t.tan(kSkinForearm) > .8f, "three weeks: brown", t.tan(kSkinForearm));
    check(t.tan(kSkinTrunk) < .1f, "but not under the shirt", t.tan(kSkinTrunk));
    SkinDrive winter = calm; winter.days = 1.0f / 360;
    for (int i = 0; i < 360 * 60; ++i) t.update(1, winter, FigureShape());
    check(t.tan(kSkinForearm) < .2f, "two months indoors: gone", t.tan(kSkinForearm));

    {
        float legs[kSkinRegions]; skinCover("tee_crew", false, "skirt_mini", legs); const float mini = legs[kSkinLeg]; skinCover("tee_crew", false, "skirt_midi", legs);
        check(mini == 0 && legs[kSkinLeg] == .5f, "a short skirt lets the legs tan, a midi half", mini);
        // Ten seconds of sprint, then standing: the face is redder a little later than at the end.
        SkinState k; k.init(1); SkinDrive dash; dash.effort = 1; for (int i = 0; i < 1200; ++i) k.update(1 / 60.0f, dash, FigureShape());
        const float end = k.blush(); dash.effort = 0; for (int i = 0; i < 600; ++i) k.update(1 / 60.0f, dash, FigureShape());
        check(end > .3f && k.blush() > end, "the red still grows after he has stopped", k.blush());
    }
    {
        SkinState k; k.init(1); SkinDrive bad; bad.skinC = std::nanf(""); for (int i = 0; i < 60; ++i) k.update(1 / 60.0f, bad, FigureShape());
        for (int i = 0; i < 60; ++i) k.update(1 / 60.0f, calm, FigureShape());
        check(k.pallor() >= 0 && k.goose() >= 0 && k.pallor() < .1f, "a broken number does not stay in him", k.pallor());
    }
    std::puts("-- veins");
    const float strong = after(hard, 90, 30, figureShape(Figure::Bodybuilder)).veins(), run = after(hard, 90, 30, figureShape(Figure::Runner)).veins(),
                plain = after(hard, 90, 30).veins(), fat = after(hard, 90, 30, figureShape(Figure::Stout)).veins();
    check(strong > .85f, "a bodybuilder at work", strong);
    check(run > .1f && run < strong, "a runner, less", run);
    check(plain > .12f && plain < .45f && plain < strong, "an ordinary fit man at work: some on the forearm", plain);
    check(fat < .08f, "a stout one: next to none", fat);

    std::puts("-- people differ, and age");
    {
        float lo[2] = { 9, 9 }, hi[2] = {};
        for (uint32_t who = 1; who <= 40; ++who) { SkinState k; k.init(who); k.setNature(who, 30); for (int i = 0; i < 1200; ++i) k.update(1 / 30.0f, hard, FigureShape()); const float v[2] = { k.blush(), k.sweat() }; for (int j = 0; j < 2; ++j) { lo[j] = std::min(lo[j], v[j]); hi[j] = std::max(hi[j], v[j]); } }
        check(hi[0] - lo[0] > .2f && lo[0] > .4f, "forty people after the same run: the reddest against the palest", hi[0] - lo[0]);
        check(hi[1] - lo[1] > .2f && lo[1] > .3f, "and the wettest against the driest", hi[1] - lo[1]);
        SkinState o, y; o.init(1); y.init(1); o.setNature(5, 78); y.setNature(5, 25); for (int i = 0; i < 1800; ++i) { o.update(1 / 30.0f, hard, FigureShape()); y.update(1 / 30.0f, hard, FigureShape()); }
        check(o.sweat() < .85f * y.sweat() && o.veins() > 1.3f * y.veins(), "at 78 less sweat and more veins than at 25", o.veins() / y.veins());
        SkinState w; w.init(1); w.setNature(5, 25, 1); for (int i = 0; i < 1800; ++i) w.update(1 / 30.0f, hard, FigureShape());
        check(w.sweat() < .85f * y.sweat() && w.sweat() > .5f * y.sweat(), "a woman at the most sweats less than a man, share", w.sweat() / y.sweat());
        SkinState n; n.init(1); n.setNature(1, std::nanf("")); n.update(1, hard, FigureShape()); check(n.blush() >= 0, "an age that is not a number", n.blush());
    }

    std::puts("-- joined to BodyHeat");
    {
        BodyHeat h; h.init(makePhysique(1.8f, 0)); SkinState k; k.init(1); ThermalWork w; w.gait = 2; w.effort = .8f; h.setWork(w);
        float t37 = 0;
        for (int i = 0; i < 60 * 15 * 8; ++i) {
            h.update(1 / 15.0f, thermalStreet(24, 1)); SkinDrive s; s.effort = .8f; s.coreC = h.coreC(); s.skinC = h.skinC(); s.sweat = h.sweat(); s.shiver = h.shiver();
            k.update(1 / 15.0f, s, FigureShape()); if (t37 == 0 && k.sweat() > .5f) t37 = i / 15.0f;
        }
        check(k.sweat() > .6f && t37 > 5, "eight minutes of sprinting at 24 C, wet after s", t37);
        BodyHeat f; f.init(makePhysique(1.8f, 0)); SkinState n; n.init(1); ThermalEnv sea_; sea_.airC = 8; sea_.immersed = 1; sea_.waterC = 8;
        for (int i = 0; i < 60 * 15 * 6; ++i) { f.update(1 / 15.0f, sea_); SkinDrive s; s.coreC = f.coreC(); s.skinC = f.skinC(); s.sweat = f.sweat(); s.shiver = f.shiver(); n.update(1 / 15.0f, s, FigureShape()); }
        check(n.blue() > .5f && n.pallor() > .5f, "six minutes in water of 8 C: blue lips", n.blue());
    }
    const SkinDrive street = skinInAir(18, 0, 0), frost = skinInAir(-10, 0, 0), heat = skinInAir(36, .2f, 0);
    check(after(street, 60).goose() < .02f, "a passer-by at 18 C", after(street, 60).goose());
    check(after(frost, 60).goose() > .3f && after(heat, 90).sweat() > .5f, "at -10 goosebumps, at 36 sweat", after(heat, 90).sweat());

    std::puts("-- names");
    float cover[kSkinRegions]; skinCover("tee_crew", false, "jeans_straight", cover);
    check(!cover[kSkinForearm] && cover[kSkinUpperArm] && cover[kSkinLeg], "a T-shirt and jeans", cover[kSkinUpperArm]);
    skinCover("tee_long", false, "shorts_chino", cover);
    check(cover[kSkinForearm] && !cover[kSkinLeg], "long sleeves and shorts", cover[kSkinForearm]);
    SkinState held; const bool knew = held.stage("cold,sweat=.5,tan=1"); held.init(9); held.update(1, hard, FigureShape());
    check(knew && std::fabs(held.sweat() - .5f) < .01f && held.blue() > .89f && held.tan(kSkinForearm) == 1.0f, "a staged skin stays as it was asked", held.sweat());
    check(!held.stage("purple"), "and an unknown word is refused", 0);
    { SkinState s; const float was[kSkinRegions] = { .9f, .8f, .3f, .05f, .1f }, broken[kSkinRegions] = { .9f, NAN, 0, 0, 0 }; s.setTan(was); s.setTan(broken); s.init(3); s.update(1, SkinDrive(), FigureShape());
      check(s.tan(kSkinForearm) == .8f && s.look().tan[kSkinHead] == 230, "a tan from a saved game stays, a damaged one is not taken", s.tan(kSkinForearm)); }
    const FigureShape thin = shapeOfBody(physiqueFor(30, 0, 1.8f, 0, 19), 0), stout = shapeOfBody(physiqueFor(30, 0, 1.8f, 0, 34), 0);
    check(thin.fat < .3f && stout.fat > .8f, "the figure of a thin man and of a stout one, fat", stout.fat);

    std::printf("\n%s, %d failed\n", g_fail ? "RED" : "GREEN", g_fail);
    return g_fail != 0;
}
