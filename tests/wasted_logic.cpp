// =============================================================================
//  wasted_logic.cpp - does running out of blood actually send you to hospital?
//
//  Health hitting zero used to be a number that healed itself. The cut, the
//  bill and the pad are invisible in a screenshot at t=0, so they are tested
//  as numbers: when the word goes up, when the fade is black, whether the
//  wallet is charged once, whether a walk-in on the disc is a different
//  price from a forced visit.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\wasted_logic.cpp
//        src\game\Wasted.cpp /I src /Fobuild\tobj\ /Fe:build\wasted_logic.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstring>
#include "../src/game/Wasted.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

static void step(Wasted& w, float seconds, float health, const Vec3& pos) {
    const float dt = 1.0f / 60.0f;
    float t = 0.0f;
    while (t < seconds - 1.0e-5f) {
        w.update(dt, health, pos);
        t += dt;
    }
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const Vec3 pad(20.0f, 0.0f, -8.0f);
    const Vec3 yard(0.0f, 0.0f, 0.0f);

    {
        std::printf("[the invoice is a tenth, never more than you have]\n");
        WastedConfig cfg;
        check(hospitalBill(750, cfg) == 75, "750 dollars is a 75 bill",
              (double)hospitalBill(750, cfg));
        check(hospitalBill(30, cfg) == 30, "thirty is all of it",
              (double)hospitalBill(30, cfg));
        check(hospitalBill(0, cfg) == 0, "broke is free, not a debt",
              (double)hospitalBill(0, cfg));
        check(hospitalBill(400, cfg) == 40, "the floor is forty",
              (double)hospitalBill(400, cfg));
        check(treatCost(100.0f) == 0, "a full bar is not a visit",
              (double)treatCost(100.0f));
        check(treatCost(0.0f) == 80, "an empty bar is eighty",
              (double)treatCost(0.0f));
        check(treatCost(50.0f) == 40, "half is forty walk-in",
              (double)treatCost(50.0f));
    }

    {
        std::printf("[health at zero starts the cut, not a heal]\n");
        Wasted w;
        w.init(pad, 0.5f, 750);
        w.update(1.0f / 60.0f, 100.0f, yard);
        check(w.alive() && !w.locked(), "full health is ordinary",
              (double)w.phase());
        w.update(1.0f / 60.0f, 0.0f, yard);
        check(w.phase() == WastedPhase::Banner, "zero health raises WASTED",
              (double)w.phase());
        check(w.locked() && w.wasting(), "and the body is locked",
              w.locked() ? 1.0 : 0.0);
        check(!w.canHeal(), "the legs do not heal during the cut",
              w.canHeal() ? 1.0 : 0.0);
        check(std::strcmp(wastedPhaseName(w.phase()), "banner") == 0,
              "the name is banner", 1.0);
    }

    {
        std::printf("[the word holds, then the pad is offered once]\n");
        Wasted w;
        w.init(pad, 1.25f, 750);
        w.setDriving(true);
        w.update(1.0f / 60.0f, 0.0f, yard);
        WastedWarp early;
        check(!w.consumeWarp(early), "the banner is not a teleport", 0.0);
        step(w, w.cfg.bannerHold * 0.40f, 0.0f, yard);
        check(w.phase() == WastedPhase::Banner, "still on the glass",
              (double)w.phase());
        check(w.fade() < 0.55f, "the fade is only starting", w.fade());
        step(w, w.cfg.bannerHold, 0.0f, yard);
        check(w.phase() == WastedPhase::Warp, "then the warp is ready",
              (double)w.phase());
        check(w.fade() > 0.99f, "and the glass is black", w.fade());

        WastedWarp warp;
        check(w.consumeWarp(warp), "consume hands the pose over", 1.0);
        check(lengthXZ(warp.pos - pad) < 0.01f, "the pose is the hospital",
              (double)lengthXZ(warp.pos - pad));
        check(std::fabs(warp.yaw - 1.25f) < 1.0e-4f, "facing is the pad yaw",
              (double)warp.yaw);
        check(warp.bill == 75, "the bill is ten percent", (double)warp.bill);
        check(warp.eject, "a seat at death asks for an eject",
              warp.eject ? 1.0 : 0.0);
        check(w.cash() == 675, "the wallet is charged once", (double)w.cash());
        check(w.phase() == WastedPhase::Recover, "and we are on the pad",
              (double)w.phase());

        WastedWarp again;
        check(!w.consumeWarp(again), "a second consume is empty", 0.0);
        check(w.cash() == 675, "so the desk does not charge twice",
              (double)w.cash());
    }

    {
        std::printf("[recover unlocks, and a second death is a new bill]\n");
        Wasted w;
        w.init(pad, 0.0f, 500);
        w.update(1.0f / 60.0f, 0.0f, yard);
        step(w, w.cfg.bannerHold + 0.05f, 0.0f, yard);
        WastedWarp warp;
        check(w.consumeWarp(warp), "first visit", (double)warp.bill);
        check(w.cash() == 450, "500 billed to 450", (double)w.cash());
        step(w, w.cfg.recoverHold + 0.05f, 100.0f, pad);
        check(w.alive() && !w.locked(), "the lock ends",
              w.locked() ? 1.0 : 0.0);
        w.update(1.0f / 60.0f, 0.0f, pad);
        check(w.wasting(), "dying again starts a new cut",
              w.wasting() ? 1.0 : 0.0);
        step(w, w.cfg.bannerHold + 0.05f, 0.0f, pad);
        WastedWarp w2;
        check(w.consumeWarp(w2), "second visit", (double)w2.bill);
        check(w2.bill == 45, "ten percent of what is left", (double)w2.bill);
        check(w.cash() == 405, "450 minus 45", (double)w.cash());
    }

    {
        std::printf("[reset cancels a cut without charging]\n");
        Wasted w;
        w.init(pad, 0.0f, 750);
        w.update(1.0f / 60.0f, 0.0f, yard);
        check(w.wasting(), "cut is live", 1.0);
        w.reset();
        check(w.alive() && w.cash() == 750, "F9 keeps the wallet",
              (double)w.cash());
        WastedWarp warp;
        check(!w.consumeWarp(warp), "and there is no leftover warp", 0.0);
    }

    {
        std::printf("[the pad is a clinic you can walk into]\n");
        Wasted w;
        w.init(pad, 0.0f, 200);
        float hp = 50.0f;
        w.update(1.0f / 60.0f, hp, yard);
        check(!w.nearPad(), "spawn is not the hospital",
              w.nearPad() ? 1.0 : 0.0);
        check(!w.treat(hp), "so E does nothing out there", hp);
        check(hp == 50.0f && w.cash() == 200, "wallet and blood stay",
              (double)w.cash());

        w.update(1.0f / 60.0f, hp, pad);
        check(w.nearPad(), "standing on the disc", w.nearPad() ? 1.0 : 0.0);
        check(std::strstr(w.prompt(), "treatment") != nullptr,
              "the prompt is a price, not a guess",
              w.prompt()[0] ? 1.0 : 0.0);
        check(w.treat(hp), "E on the disc pays and fills the bar", hp);
        check(hp > 99.5f, "health is full", hp);
        check(w.cash() == 160, "walk-in at half is forty", (double)w.cash());
        check(!w.treat(hp), "a second E on a full bar is free and empty",
              (double)w.cash());
    }

    {
        std::printf("[broke on the pad cannot buy a heal]\n");
        Wasted w;
        w.init(pad, 0.0f, 5);
        float hp = 20.0f;
        w.update(1.0f / 60.0f, hp, pad);
        check(std::strstr(w.prompt(), "need") != nullptr,
              "the prompt says you cannot pay",
              w.prompt()[0] ? 1.0 : 0.0);
        check(!w.treat(hp), "treat refuses", hp);
        check(hp == 20.0f && w.cash() == 5, "nothing moved", (double)w.cash());
        check(w.pay(10) == false && w.cash() == 5, "pay is atomic",
              (double)w.cash());
        w.give(20);
        check(w.cash() == 25, "give stacks", (double)w.cash());
        w.setCash(-4);
        check(w.cash() == 0, "cash cannot go negative", (double)w.cash());
    }

    {
        std::printf("[a mid-cut treat is ignored]\n");
        Wasted w;
        w.init(pad, 0.0f, 750);
        float hp = 0.0f;
        w.update(1.0f / 60.0f, hp, pad);
        check(!w.treat(hp), "you do not buy your way out of WASTED",
              (double)w.phase());
        check(w.cash() == 750, "the walk-in till is closed", (double)w.cash());
    }

    if (g_fail) {
        std::printf("\n%d check(s) failed\n", g_fail);
        return 1;
    }
    std::printf("\nall checks passed\n");
    return 0;
}
