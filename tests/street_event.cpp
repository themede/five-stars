// =============================================================================
//  street_event.cpp - does a mugging actually start, and does walking
//                     past it pay nothing?
//
//  The crowd already walked. Nothing started a scene. These checks are
//  the director, not a screenshot: cooldown, night weights, heat
//  suppressing a purse-snatch, a walk-in that notices you, a punch
//  that pays once, and an ignored crash that dies broke.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\street_event.cpp ^
//         src\game\StreetEvent.cpp /Fobuild\tobj\sev.obj ^
//         /Fe:build\street_event.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstring>
#include "../src/game/StreetEvent.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.3f\n", what, got);
}

static void step(StreetDirector& d, float seconds, const Vec3& player, int stars) {
    const float dt = 1.0f / 60.0f;
    int n = (int)(seconds / dt + 0.5f);
    for (int i = 0; i < n; ++i) d.update(dt, player, stars);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const Vec3 here(0, 0, 0);

    std::printf("[a quiet start]\n");
    StreetDirector d;
    d.reset(0xA11u);
    check(!d.live(), "the street is empty on reset", (double)d.kind());
    check(d.cool() > 3.0f, "and the first wait is still running", d.cool());
    step(d, 1.0f, here, 0);
    check(!d.live(), "one second is not enough", (double)d.live());

    std::printf("[the dice, pinned]\n");
    StreetDirector pin;
    pin.reset(1);
    check(pin.force(StreetBeat::Mugging, Vec3(8, 0, 0)), "force plants a mugging", 1.0);
    check(pin.kind() == StreetBeat::Mugging, "kind stuck", (double)pin.kind());
    check(!pin.force(StreetBeat::Crash, Vec3(4, 0, 0)), "a second beat is refused",
          (double)pin.kind());
    check(lengthXZ(pin.scene().a - Vec3(8, 0, 0)) < 0.01f, "it sat where we put it",
          lengthXZ(pin.scene().a));
    check(std::strcmp(streetBeatName(StreetBeat::Crash), "crash") == 0,
          "the word is crash", 1.0);

    std::printf("[walking past pays nothing]\n");
    StreetDirector miss;
    miss.reset(2);
    miss.cfg.lifeCrash = 1.20f;
    miss.force(StreetBeat::Crash, Vec3(30, 0, 0));
    step(miss, 1.40f, here, 0);
    check(!miss.live(), "an ignored crash expires", (double)miss.live());
    check(miss.consumeReward() == 0, "and the till did not move",
          (double)miss.consumeReward());

    std::printf("[walking in, then a punch]\n");
    StreetDirector hero;
    hero.reset(3);
    hero.force(StreetBeat::Mugging, Vec3(3, 0, 0));
    check(!hero.scene().witnessed, "force does not auto-notice",
          (double)hero.scene().witnessed);
    check(hero.notice(here), "the walk-in notices you", 1.0);
    check(hero.scene().witnessed, "and stays noticed", 1.0);
    check(!hero.notice(here), "a second notice is not a second scene", 0.0);
    check(hero.intervene(), "a punch collects", 1.0);
    check(!hero.intervene(), "once", 0.0);
    const int mugPay = hero.consumeReward();
    check(mugPay == 80, "a mugging is eighty dollars", (double)mugPay);
    check(hero.consumeReward() == 0, "the envelope is empty after", 0.0);

    std::printf("[you cannot rob a scene you have not seen]\n");
    StreetDirector far;
    far.reset(4);
    far.force(StreetBeat::Race, Vec3(40, 0, 0));
    check(!far.intervene(), "forty metres is not a punch", 0.0);
    check(far.consumeReward() == 0, "no cash", 0.0);

    std::printf("[cooldown after a death]\n");
    StreetDirector gap;
    gap.reset(5);
    gap.cfg.cooldown = 2.0f;
    gap.cfg.lifeBrawl = 0.40f;
    gap.force(StreetBeat::Brawl, Vec3(6, 0, 0));
    step(gap, 0.50f, here, 0);
    check(!gap.live(), "the brawl ended", (double)gap.live());
    check(gap.cool() > 1.4f, "cooldown is armed", gap.cool());
    step(gap, 1.0f, here, 0);
    check(!gap.live(), "still cooling", (double)gap.live());

    std::printf("[heat kills a purse-snatch]\n");
    StreetDirector heat;
    heat.cfg.firstWait = 0.0f;
    heat.cfg.cooldown = 0.0f;
    heat.reset(0xC0C0u);
    heat.setClock(14.0f);
    int mugs = 0, races = 0, other = 0;
    for (int i = 0; i < 40; ++i) {
        StreetDirector roll;
        roll.cfg.firstWait = 0.0f;
        roll.cfg.cooldown = 0.0f;
        roll.reset(0xC0C0u + (uint32_t)i * 17u);
        roll.setClock(14.0f);
        step(roll, 0.05f, here, 5);
        if (!roll.live()) continue;
        if (roll.kind() == StreetBeat::Mugging) ++mugs;
        else if (roll.kind() == StreetBeat::Race) ++races;
        else ++other;
    }
    check(mugs == 0, "five stars spawn no mugging", (double)mugs);
    check(races == 0, "and no street race", (double)races);
    check(other > 0, "but a crash or a brawl still can", (double)other);

    std::printf("[night still has a street]\n");
    StreetDirector night;
    night.cfg.firstWait = 0.0f;
    night.reset(0x1111u);
    night.setClock(23.0f);
    step(night, 0.05f, here, 0);
    check(night.live(), "night starts a beat", (double)night.kind());

    std::printf("[the clock wraps]\n");
    StreetDirector clock;
    clock.reset(7);
    clock.setClock(25.5f);
    check(std::fabs(clock.clock() - 1.5f) < 0.01f, "25.5 hours is 1.5",
          clock.clock());

    std::printf("\n-- demo: force a mugging, walk in, collect --\n");
    StreetDirector demo;
    demo.reset(9);
    demo.force(StreetBeat::Mugging, Vec3(4, 0, 1));
    std::printf("  live %s at (%.1f, %.1f)  $%d  %s\n",
                streetBeatName(demo.kind()), demo.scene().a.x, demo.scene().a.z,
                demo.scene().reward, demo.prompt());
    demo.notice(here);
    demo.intervene();
    std::printf("  after the punch: %s  cash %d\n",
                demo.prompt(), demo.consumeReward());

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
