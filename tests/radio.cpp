// =============================================================================
//  radio.cpp - do two cars on the first station hear the same chorus?
//
//  A playlist that starts when you sit is a cassette. These checks are why
//  the radio is a clock: the same world time is the same title, leaving the
//  car does not pause the city, stars duck the music, and a tune wrap lands
//  on a real station. Numbers, not a speaker.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\radio.cpp ^
//         src\game\Radio.cpp /Fobuild\tobj\ /Fe:build\radio.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/Radio.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.3f\n", what, got);
}

static bool same(const char* a, const char* b) {
    if (!a || !b) return a == b;
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static void step(Radio& r, float seconds, bool inCar, int stars) {
    const float dt = 1.0f / 60.0f;
    int n = (int)(seconds / dt + 0.5f);
    for (int i = 0; i < n; ++i) r.update(dt, inCar, stars);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    std::printf("[catalogue]\n");
    check(Radio::stationCount() >= 5, "enough stations to flip through",
          (double)Radio::stationCount());
    check(Radio::stationLoop(0) > 60.0f, "the first station is a minute-plus loop",
          Radio::stationLoop(0));
    check(!same(Radio::stationCallsign(0), Radio::stationCallsign(1)),
          "callsigns differ", 1.0);

    std::printf("[the clock is the show]\n");
    const char *t0 = nullptr, *t18 = nullptr, *t24 = nullptr, *t67 = nullptr;
    float o0 = -1, o18 = -1, o24 = -1, o67 = -1;
    bool m0 = false, m18 = true, m24 = false, m67 = false;
    Radio::locate(0, 0.0f,  &t0,  &o0,  &m0);
    Radio::locate(0, 18.0f, &t18, &o18, &m18);
    Radio::locate(0, 24.0f, &t24, &o24, &m24);
    Radio::locate(0, 67.0f, &t67, &o67, &m67);
    check(same(t0, "Palm Drift"), "t=0 is the opener", (double)t0[0]);
    check(o0 < 0.001f, "and it has just started", o0);
    check(m0, "Palm Drift is music", (double)m0);
    check(same(t18, "ad: City Air"), "t=18 is the first ad", (double)t18[0]);
    check(!m18, "an ad is not music", (double)m18);
    check(same(t24, "Neon Boardwalk"), "t=24 is the second song", (double)t24[0]);
    check(same(t67, "Palm Drift") && o67 < 0.001f,
          "the loop wraps onto the opener", o67);

    std::printf("[two cars, one city]\n");
    Radio a, b;
    a.reset(); b.reset();
    a.setClock(40.0f);
    b.setClock(40.0f);
    a.setStation(0);
    b.setStation(0);
    check(same(a.title(), b.title()), "same clock, same title", 1.0);
    check(std::fabs(a.offset() - b.offset()) < 1.0e-5f,
          "same clock, same bar", a.offset());

    b.setClock(40.0f + Radio::stationLoop(0));
    check(same(a.title(), b.title()), "one whole loop later is the same bar",
          b.offset());

    std::printf("[tuning]\n");
    Radio tune;
    tune.reset();
    tune.setStation(0);
    tune.next();
    check(tune.station() == 1, "next from the first is the second",
          (double)tune.station());
    tune.setStation(Radio::stationCount() - 1);
    tune.next();
    check(tune.station() == 0, "next wraps to the first", (double)tune.station());
    tune.prev();
    check(tune.station() == Radio::stationCount() - 1, "prev wraps the other way",
          (double)tune.station());
    tune.toggle();
    check(tune.off(), "toggle kills the speaker", (double)tune.off());
    check(same(tune.title(), "radio off"), "off has its own title", 1.0);
    check(tune.musicGain() < 0.001f, "off is silent",
          tune.musicGain());
    tune.toggle();
    check(tune.station() == Radio::stationCount() - 1,
          "toggle comes back to the last live station", (double)tune.station());

    std::printf("[cabin fade]\n");
    Radio cab;
    cab.reset();
    cab.setStation(0);
    check(cab.cabin() < 0.01f, "outside, the speaker is dead", cab.cabin());
    step(cab, 1.2f, true, 0);
    check(cab.cabin() > 0.95f, "a second in the seat fills the cabin",
          cab.cabin());
    check(cab.musicGain() > 0.90f, "and the music is up", cab.musicGain());
    const float liveClock = cab.clock();
    step(cab, 1.4f, false, 0);
    check(cab.cabin() < 0.05f, "leaving dumps the cabin", cab.cabin());
    check(cab.clock() > liveClock + 1.2f, "the city clock kept running",
          cab.clock() - liveClock);

    std::printf("[news flash]\n");
    Radio news;
    news.reset();
    news.setStation(0);
    step(news, 0.8f, true, 0);
    const float gainBefore = news.musicGain();
    news.update(1.0f / 60.0f, true, 3);
    check(news.news(), "three stars interrupt the show", (double)news.news());
    check(same(news.headline(), radioHeadline(3)), "the headline matches the heat",
          (double)news.headline()[0]);
    check(news.musicGain() < gainBefore * 0.25f, "the music ducks under the flash",
          news.musicGain());
    check(!news.music(), "music() is false while news talks",
          (double)news.music());
    const float clockAtFlash = news.clock();
    step(news, 3.6f, true, 3);
    check(!news.news(), "the flash ends", (double)news.news());
    check(news.clock() > clockAtFlash + 3.4f, "the station did not pause",
          news.clock() - clockAtFlash);
    const char *nowT = nullptr;
    float nowO = 0.0f;
    bool nowM = false;
    Radio::locate(0, news.clock(), &nowT, &nowO, &nowM);
    check(same(news.title(), nowT), "after news you are on the city's bar",
          news.offset());

    std::printf("[news is a cabin thing]\n");
    Radio street;
    street.reset();
    street.setStation(0);
    street.update(0.1f, false, 0);
    street.update(0.1f, false, 4);
    check(!street.news(), "stars on foot do not talk through the speaker",
          (double)street.news());

    std::printf("[tuning kills a flash]\n");
    Radio cut;
    cut.reset();
    step(cut, 0.5f, true, 0);
    cut.update(0.02f, true, 2);
    check(cut.news(), "flash started", (double)cut.news());
    cut.next();
    check(!cut.news(), "changing station drops the flash", (double)cut.news());

    std::printf("[gain is off when the radio is off]\n");
    Radio mute;
    mute.reset();
    mute.setStation(0);
    step(mute, 1.0f, true, 0);
    mute.toggle();
    step(mute, 0.4f, true, 0);
    check(mute.musicGain() < 0.01f, "off in the cabin is still silence",
          mute.musicGain());
    check(mute.cabin() > 0.8f, "but the cabin fade itself stays up",
          mute.cabin());

    std::printf("[prompt]\n");
    Radio p;
    p.reset();
    p.setStation(0);
    p.setClock(0.0f);
    step(p, 0.6f, true, 0);
    check(p.prompt()[0] == 'T', "playing prompt names The Fire Escape",
          (double)p.prompt()[0]);
    p.update(0.02f, true, 1);
    check(p.prompt()[0] == 'N', "a flash prompt says NEWS",
          (double)p.prompt()[0]);

    std::printf("\n--- demo: ten seconds in the sports car ---\n");
    Radio demo;
    demo.reset();
    demo.setStation(0);
    demo.setClock(24.0f);
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 600; ++i) {
        int stars = (i >= 240) ? 2 : 0;
        demo.update(dt, true, stars);
        if (i == 0 || i == 239 || i == 241 || i == 500) {
            std::printf("  t=%5.2f  %s  gain %.2f  %s\n",
                        demo.clock(), demo.prompt(), demo.musicGain(),
                        demo.news() ? "NEWS" : demo.music() ? "music" : "talk");
        }
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
