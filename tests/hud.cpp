// =============================================================================
//  hud.cpp - the play overlay is the weapon's spread, not a decoration.
//
//  A crosshair that does not grow when the cone opens is lying. A prompt that
//  is up while you are already driving is lying. These checks are the reason
//  the HUD is a module with numbers, not a pile of draw calls in main.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\hud.cpp src\game\Hud.cpp
//        /Fobuild\tobj\ /Fe:build\hud.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cwchar>
#include "../src/game/Hud.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

int main() {
    Hud hud;
    hud.reset();

    std::printf("[crosshair is the spread]\n");
    const float fov = 60.0f * DEG2RAD;
    const float tight = Hud::spreadPixels(0.003f, fov, 720.0f);
    const float wide  = Hud::spreadPixels(0.030f, fov, 720.0f);
    check(tight > 1.0f && wide > tight * 4.0f, "a wider cone opens more pixels",
          wide / std::max(tight, 0.01f));

    HudFeed f;
    f.screenW = 1280; f.screenH = 720; f.fovY = fov; f.dt = 1.0f / 60.0f;
    f.armed = true;
    f.spreadRad = 0.003f;
    f.ammo = 30; f.reserve = 90;
    f.weaponName = "rifle"; f.modeName = "auto";
    f.health = 100.0f;
    hud.update(f);
    check(hud.layout().showCrosshair, "armed on foot shows a crosshair",
          hud.layout().showCrosshair ? 1.0 : 0.0);
    // A cone this tight is smaller than a pixel pair, so the layout floors
    // the gap: ticks that sit on top of each other are not a crosshair.
    const float laid = std::max(tight, 3.0f);
    check(std::fabs(hud.layout().crosshairPx - laid) < 0.05f,
          "layout gap matches spreadPixels (floored)", hud.layout().crosshairPx);

    f.spreadRad = 0.030f;
    hud.update(f);
    check(hud.layout().crosshairPx > wide * 0.98f, "bloom opens the ticks",
          hud.layout().crosshairPx);

    std::printf("[hitmarker is a ShotResult]\n");
    f.shotHits = 2; f.shotDamage = 40.0f; f.shotHead = true;
    hud.update(f);
    check(hud.layout().hitmark > 0.99f && hud.layout().hitHead,
          "a scored pull lights the marker", hud.layout().hitmark);
    f.shotHits = 0; f.shotHead = false;
    for (int i = 0; i < 20; ++i) hud.update(f);
    check(hud.layout().hitmark < 0.05f, "and it dies in a fraction of a second",
          hud.layout().hitmark);

    std::printf("[prompt is the door, not a hint]\n");
    f.nearDoor = true; f.doorDist = 0.8f;
    for (int i = 0; i < 30; ++i) hud.update(f);
    check(hud.layout().prompt > 0.85f, "standing at the door fades the prompt in",
          hud.layout().prompt);
    f.driving = true;
    for (int i = 0; i < 30; ++i) hud.update(f);
    check(hud.layout().prompt < 0.15f, "driving kills it", hud.layout().prompt);
    check(hud.layout().showSpeedo && !hud.layout().showCrosshair,
          "in the seat the speedo replaces the crosshair",
          hud.layout().showSpeedo ? 1.0 : 0.0);

    std::printf("[the speed readout is the chassis]\n");
    Hud cluster;
    f.driving = true; f.armed = false; f.nearDoor = false;
    f.speedKmh = 0.0f; f.rpm = 0.0f; f.rpmMax = 7000.0f;
    f.gear = 0; f.absLit = false; f.tcsLit = false; f.escLit = false;
    cluster.update(f);
    check(cluster.layout().speedo01 == 0.0f, "0 km/h is an empty scale", cluster.layout().speedo01);
    check(wcsstr(cluster.layout().gear, L"N") != nullptr, "neutral is N", 1.0);
    f.speedKmh = Hud::kSpeedoMaxKmh * 0.5f;
    f.rpm = 3500.0f;
    f.gear = 3;
    cluster.update(f);
    check(std::fabs(cluster.layout().rpm01 - 0.5f) < 0.001f, "half redline is half the bar", cluster.layout().rpm01);
    check(std::fabs(cluster.layout().speedo01 - 0.5f) < 0.001f,
          "speedo01 is speed over the cluster scale", cluster.layout().speedo01);
    check(wcsstr(cluster.layout().gear, L"3") != nullptr, "third is 3", 1.0);
    f.speedKmh = 400.0f;
    f.rpm = 9000.0f;
    f.absLit = true; f.tcsLit = true; f.escLit = false;
    cluster.update(f);
    check(cluster.layout().speedo01 == 1.0f && cluster.layout().rpm01 == 1.0f, "past the scale is a full one", cluster.layout().speedo01);
    check(cluster.layout().absOn && cluster.layout().tcsOn && !cluster.layout().escOn,
          "the lamps are the aids, not decorations",
          cluster.layout().absOn && cluster.layout().tcsOn ? 1.0 : 0.0);
    f.driving = false;
    cluster.update(f);
    check(!cluster.layout().showSpeedo, "on foot the cluster is gone",
          cluster.layout().showSpeedo ? 1.0 : 0.0);

    std::printf("[health flash]\n");
    Hud hurt;
    f.driving = false; f.health = 100.0f; f.nearDoor = false;
    hurt.update(f);
    f.health = 40.0f;
    hurt.update(f);
    check(hurt.layout().flash > 0.9f, "losing health flashes the screen",
          hurt.layout().flash);
    check(hurt.layout().health01 > 0.35f && hurt.layout().health01 < 0.45f,
          "the bar is the actual health", hurt.layout().health01);

    std::printf("[ammo string]\n");
    f.health = 40.0f; f.reloading = true; f.empty = false;
    hud.update(f);
    check(wcsstr(hud.layout().ammo, L"Reload") != nullptr, "reload is written, not guessed",
          1.0);

    std::printf("[wanted stars are the heat]\n");
    Hud stars;
    f.reloading = false;
    f.wantedStars = 0;
    stars.update(f);
    check(!stars.layout().showWanted, "no heat, no stars",
          stars.layout().showWanted ? 1.0 : 0.0);
    f.wantedStars = 3;
    f.wantedSeen = true;
    stars.update(f);
    check(stars.layout().showWanted && stars.layout().stars == 3,
          "three stars is three stars", (double)stars.layout().stars);
    check(stars.layout().starFlash > 0.9f, "a new star flashes",
          stars.layout().starFlash);
    check(wcsstr(stars.layout().wanted, L"police see you") != nullptr, "and it says they see you",
          1.0);
    f.wantedSeen = false;
    f.wantedLose = 0.6f;
    stars.update(f);
    check(wcsstr(stars.layout().wanted, L"losing") != nullptr,
          "hiding says you are losing them", 1.0);
    f.wantedBusted = true;
    stars.update(f);
    check(wcsstr(stars.layout().wanted, L"arrest") != nullptr, "a catch is an arrest",
          1.0);

    std::printf("[online line is the session]\n");
    Hud net;
    f.wantedBusted = false;
    f.wantedStars = 0;
    f.onlineLive = true;
    f.onlineHost = true;
    f.onlinePeers = 2;
    f.onlineStatus = "host 127.0.0.1:27015";
    net.update(f);
    check(wcsstr(net.layout().online, L"Online") != nullptr, "live session writes Online",
          1.0);
    check(wcsstr(net.layout().online, L"host") != nullptr, "the host flag is host",
          1.0);
    f.onlineLive = false;
    f.onlineHost = false;
    f.onlineStatus = "joining 10.0.0.2:27015";
    net.update(f);
    check(wcsstr(net.layout().online, L"joining") != nullptr,
          "a join in progress is the status string", 1.0);

    std::printf("[quiet screen]\n");
    Hud calm;
    HudFeed q;
    q.calm = true; q.moneyOn = true; q.money = 750; q.placeName = "Third Avenue"; q.dt = 1.0f / 60.0f;
    calm.update(q);
    check(calm.layout().moneyShow > 0.99f && calm.layout().placeShow > 0.99f, "all of it is there at first", calm.layout().moneyShow);
    for (int i = 0; i < 700; ++i) calm.update(q);
    check(calm.layout().moneyShow < 0.01f && calm.layout().healthShow < 0.01f, "and steps back when nothing changes", calm.layout().moneyShow);
    q.money = 630;
    calm.update(q);
    check(calm.layout().moneyShow > 0.99f && calm.layout().moneyDelta == -120, "money that moves is shown, and by how much", calm.layout().moneyDelta);
    for (int i = 0; i < 180; ++i) calm.update(q);
    check(calm.layout().money == 630, "and ends at what he has", calm.layout().money);
    q.health = 60.0f;
    calm.update(q);
    check(calm.layout().healthShow > 0.99f, "a wound brings the bar back", calm.layout().healthShow);
    q.calm = false;
    for (int i = 0; i < 700; ++i) calm.update(q);
    check(calm.layout().moneyShow > 0.99f, "with the setting off nothing leaves", calm.layout().moneyShow);

    if (g_fail) {
        std::printf("\n%d check(s) failed\n", g_fail);
        return 1;
    }
    std::printf("\nall checks passed\n");
    return 0;
}
