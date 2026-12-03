// =============================================================================
//  wanted.cpp - does a shot in a square stick, and a shot in a field fade?
//
//  The town already knew how to fire, punch and crash. Nothing remembered
//  any of it. These checks are numbers, not a screenshot: who heard, how
//  many stars, whether a wall hides the bang, whether hiding actually
//  cools the heat.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\wanted.cpp ^
//         src\game\Wanted.cpp src\audio\Hearing.cpp ^
//         /Fobuild\tobj\ /Fe:build\wanted.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <algorithm>
#include "../src/game/Wanted.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.3f\n", what, got);
}

static void step(Wanted& w, float seconds, bool hidden) {
    const float dt = 1.0f / 60.0f;
    int n = (int)(seconds / dt + 0.5f);
    for (int i = 0; i < n; ++i) w.update(dt, hidden);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    std::printf("[empty field]\n");
    Wanted field;
    field.reset();
    int heard = field.report(Crime::Discharge, Vec3(0, 1, 0), nullptr, 0);
    check(heard == 0, "nobody in a field heard the shot", (double)heard);
    check(field.heat() > 0.02f && field.heat() < 0.08f,
          "an unheard shot still happened, a little", field.heat());
    check(field.stars() == 0, "a field shot is not a star", (double)field.stars());

    std::printf("[a crowded square]\n");
    Wanted square;
    square.reset();
    Witness crowd[8];
    for (int i = 0; i < 8; ++i) {
        float a = (float)i * 0.785f;
        crowd[i].pos = Vec3(std::cos(a) * 8.0f, 1.6f, std::sin(a) * 8.0f);
    }
    heard = square.report(Crime::Discharge, Vec3(0, 1, 0), crowd, 8);
    check(heard == 8, "eight people around the shot all heard it", (double)heard);
    check(square.heat() > field.heat() * 4.0f,
          "a square shot is much hotter than a field shot", square.heat());
    check(square.stars() >= 1, "the square earns at least a star",
          (double)square.stars());
    check(square.lastCrime() == Crime::Discharge, "last crime is the shot",
          (double)square.lastCrime());
    check(length(square.lastKnown() - Vec3(0, 1, 0)) < 0.01f,
          "last known is the muzzle", length(square.lastKnown()));

    std::printf("[a shed wall]\n");
    Wanted hid;
    hid.reset();
    HearWall wall;
    wall.center = Vec3(0, 1.5f, 0);
    wall.half   = Vec3(6.0f, 1.5f, 0.30f);
    wall.absorb = 0.90f;
    hid.setWalls(&wall, 1);
    Witness ears[2];
    ears[0].pos = Vec3(0, 1.6f,  8);   // same side as the bang
    ears[1].pos = Vec3(0, 1.6f, -8);   // behind the shed
    heard = hid.report(Crime::Discharge, Vec3(0, 1, 8), ears, 2);
    check(heard == 1, "the wall eats the ear behind the shed", (double)heard);

    std::printf("[murder is worse than a shot]\n");
    Wanted a, b;
    a.reset(); b.reset();
    a.report(Crime::Discharge, Vec3(), crowd, 8);
    b.report(Crime::Murder,    Vec3(), crowd, 8);
    check(b.heat() > a.heat(), "dropping someone outranks a bang", b.heat());
    check(crimeHeat(Crime::Murder) > crimeHeat(Crime::Assault) * 1.8f,
          "the table itself says so", crimeHeat(Crime::Murder));

    std::printf("[stars have hysteresis]\n");
    Wanted hys;
    hys.reset();
    // Push just over one star, then bleed a little: must stay at 1.
    while (hys.stars() < 1)
        hys.report(Crime::Property, Vec3(), crowd, 2, 0.35f);
    check(hys.stars() == 1, "crossed the first star", (double)hys.stars());
    const float peak = hys.heat();
    hys.cfg.hold = 0.0f;
    step(hys, 0.6f, false);
    check(hys.stars() == 1, "a flicker does not drop the star", (double)hys.stars());
    check(hys.heat() < peak, "heat did fall a little", hys.heat());

    std::printf("[decay]\n");
    Wanted cool;
    cool.reset();
    cool.report(Crime::Discharge, Vec3(), crowd, 8);
    cool.cfg.hold = 0.0f;
    const int hotStars = cool.stars();
    step(cool, 40.0f, false);
    check(cool.heat() < 0.08f, "forty seconds in the open cools a shot", cool.heat());
    check(cool.stars() < hotStars, "and the stars come down", (double)cool.stars());

    Wanted hide;
    hide.reset();
    hide.report(Crime::Murder, Vec3(), crowd, 8);
    hide.cfg.hold = 0.0f;
    Wanted stay = hide;
    step(hide, 4.0f, true);
    step(stay, 4.0f, false);
    check(hide.heat() < stay.heat() * 0.70f,
          "hiding cools faster than standing in the square", hide.heat());

    std::printf("[search]\n");
    Wanted hunt;
    hunt.reset();
    hunt.report(Crime::Murder, Vec3(10, 0, 0), crowd, 8);
    check(hunt.inSearch(Vec3(10, 0, 4)), "still inside the search",
          hunt.searchRadius());
    check(!hunt.inSearch(Vec3(10, 0, 400)), "four hundred metres is gone",
          lengthXZ(Vec3(10, 0, 400) - hunt.lastKnown()));
    hunt.spotted(Vec3(40, 0, 0));
    check(lengthXZ(hunt.lastKnown() - Vec3(40, 0, 0)) < 0.01f,
          "a spotting snaps last known", length(hunt.lastKnown()));
    check(hunt.sinceCrime() < 0.01f, "and restarts the hold", hunt.sinceCrime());

    std::printf("[severity]\n");
    Wanted tap, drop;
    tap.reset(); drop.reset();
    tap.report(Crime::Assault, Vec3(), crowd, 4, 0.25f);
    drop.report(Crime::Assault, Vec3(), crowd, 4, 1.00f);
    check(drop.heat() > tap.heat(), "a knockout outranks a tap", drop.heat());

    std::printf("[cops arrive with the stars]\n");
    Wanted pack;
    pack.reset();
    pack.report(Crime::Murder, Vec3(), crowd, 8);
    pack.setPursuit(Vec3(0, 0, 0), Vec3(), 0.0f, false);
    pack.update(1.0f / 30.0f, false);
    check(pack.copCount() >= 2, "two stars put officers on the ring",
          (double)pack.copCount());
    float minD = 1.0e9f;
    for (int i = 0; i < pack.copCount(); ++i)
        minD = std::min(minD, lengthXZ(pack.cop(i).pos));
    check(minD >= pack.cfg.spawnMin * 0.80f, "they do not pop under the camera",
          minD);

    std::printf("[a cop looking at you sees you]\n");
    Wanted eye;
    eye.reset();
    eye.cfg.autoSpawn = false;
    eye.report(Crime::Murder, Vec3(), crowd, 8);
    eye.placeCop(Vec3(0, 0, 12), PI);
    eye.setPursuit(Vec3(0, 0, 0), Vec3(), 0.0f, false);
    eye.update(1.0f / 30.0f, false);
    check(eye.seen(), "open ground, facing the body, they have a look",
          eye.seen() ? 1.0 : 0.0);

    std::printf("[a shed wall is cover]\n");
    Wanted cover;
    cover.reset();
    cover.cfg.autoSpawn = false;
    HearWall shed;
    shed.center = Vec3(0, 1.5f, 6);
    shed.half   = Vec3(4.0f, 1.5f, 0.30f);
    shed.absorb = 0.90f;
    cover.setWalls(&shed, 1);
    cover.report(Crime::Murder, Vec3(), crowd, 8);
    cover.placeCop(Vec3(0, 0, 12), PI);
    cover.setPursuit(Vec3(0, 0, 0), Vec3(), 0.0f, false);
    cover.update(1.0f / 30.0f, true);
    check(!cover.seen(), "the wall eats the look", cover.seen() ? 1.0 : 0.0);

    std::printf("[a grab in reach is BUSTED]\n");
    Wanted grab;
    grab.reset();
    grab.cfg.autoSpawn = false;
    grab.report(Crime::Murder, Vec3(), crowd, 8);
    grab.placeCop(Vec3(0, 0, 0.55f), PI);
    grab.setStations(Vec3(3, 0, 3), Vec3(-12, 0, 4));
    grab.setPursuit(Vec3(0, 0, 0), Vec3(), 0.0f, false);
    grab.update(1.0f / 30.0f, false);
    check(grab.busted(), "a cop on your chest arrests you",
          grab.busted() ? 1.0 : 0.0);
    step(grab, grab.cfg.endHold + 0.05f, false);
    check(grab.endingReady(), "the card holds for a couple of seconds",
          grab.endingReady() ? 1.0 : 0.0);
    check(std::fabs(grab.respawnPoint().x + 12.0f) < 0.01f,
          "busted sends you to the precinct", grab.respawnPoint().x);
    grab.finishEnding();
    check(grab.stars() == 0 && !grab.ending(), "and the heat is gone afterwards",
          (double)grab.stars());

    std::printf("[a rolling car slips the grab]\n");
    Wanted car;
    car.reset();
    car.cfg.autoSpawn = false;
    car.report(Crime::Murder, Vec3(), crowd, 8);
    car.placeCop(Vec3(0, 0, 0.55f), PI);
    car.setPursuit(Vec3(0, 0, 0), Vec3(0, 0, 12.0f), 0.0f, true);
    car.update(1.0f / 30.0f, false);
    check(!car.busted(), "they cannot pull you out at 40 km/h",
          car.busted() ? 1.0 : 0.0);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
