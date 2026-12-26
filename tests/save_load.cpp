// =============================================================================
//  save_load.cpp - does a day survive a quit?
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\save_load.cpp
//        src\game\Save.cpp /Fobuild\tobj\ /Fe:build\save_load.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <string>
#include "../src/game/Save.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-48s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-48s %.4f\n", what, got);
}

static WorldSave sample() {
    WorldSave s;
    s.feet = Vec3(12.5f, 0.0f, -4.25f);
    s.yaw = 1.15f;
    s.clockHours = 21.5f;
    s.weather = 6;                  // a storm, as an int
    s.windDirDeg = 200.0f;
    s.carKind = 2;
    s.carPos = Vec3(8.0f, 0.0f, 3.0f);
    s.carYaw = 0.4f;
    s.driving = true;
    s.weapon = 3;
    s.mag = 17;
    s.reserve = 64;
    s.health = 73.5f;
    for (int i = 0; i < 5; ++i) s.tan[1][i] = .1f * (i + 1);
    return s;
}

int main() {
    std::string err;
    const char* path = "build/test_person.sav";

    std::printf("[round trip]\n");
    WorldSave a = sample();
    check(saveWorld(path, a, err), "wrote the snapshot", err.empty() ? 1.0 : 0.0);
    WorldSave b;
    check(loadWorld(path, b, err), "read it back", err.empty() ? 1.0 : 0.0);
    check(length(b.feet - a.feet) < 1.0e-4f, "feet survived, m", length(b.feet - a.feet));
    check(std::fabs(b.yaw - a.yaw) < 1.0e-4f, "yaw survived, rad", b.yaw);
    check(std::fabs(b.clockHours - 21.5f) < 1.0e-4f, "clock survived, h", b.clockHours);
    check(b.weather == 6, "weather kind survived", (double)b.weather);
    check(std::fabs(b.windDirDeg - 200.0f) < 1.0e-3f, "wind dir survived", b.windDirDeg);
    check(b.carKind == 2 && length(b.carPos - a.carPos) < 1.0e-4f,
          "car pose survived", (double)b.carKind);
    check(b.driving && b.weapon == 3 && b.mag == 17 && b.reserve == 64,
          "cabin and kit survived", (double)b.mag);
    check(std::fabs(b.health - 73.5f) < 1.0e-3f, "health survived", b.health);
    check(b.tan[0][0] == -1.0f && std::fabs(b.tan[1][4] - .5f) < 1.0e-3f, "her tan survived, his was never written", b.tan[1][4]);

    std::printf("[forward compatible]\n");
    FILE* f = nullptr;
    fopen_s(&f, path, "wb");
    if (f) {
        std::fprintf(f, "person-save 1\n");
        std::fprintf(f, "feet 1 0 2\n");
        std::fprintf(f, "yaw 0.5\n");
        std::fprintf(f, "inventory shotgun 1\n");   // a future field
        std::fprintf(f, "clock 8.25\n");
        std::fclose(f);
    }
    WorldSave c;
    check(loadWorld(path, c, err), "unknown keys are skipped", err.empty() ? 1.0 : 0.0);
    check(std::fabs(c.feet.x - 1.0f) < 1.0e-4f && std::fabs(c.clockHours - 8.25f) < 1.0e-4f,
          "and the known ones still land", c.clockHours);
    check(c.tan[0][0] == -1.0f && c.tan[1][0] == -1.0f, "a snapshot without a tan says so", c.tan[0][0]);

    std::printf("[rejects garbage]\n");
    fopen_s(&f, path, "wb");
    if (f) { std::fprintf(f, "hello\n"); std::fclose(f); }
    WorldSave d;
    check(!loadWorld(path, d, err), "not a save is refused", err.empty() ? 0.0 : 1.0);

    fopen_s(&f, path, "wb");
    if (f) { std::fprintf(f, "person-save 99\nfeet 0 0 0\nyaw 0\n"); std::fclose(f); }
    check(!loadWorld(path, d, err), "a future version is refused", err.empty() ? 0.0 : 1.0);

    fopen_s(&f, path, "wb");
    if (f) { std::fprintf(f, "person-save 1\nyaw 0\n"); std::fclose(f); }
    check(!loadWorld(path, d, err), "missing feet is refused", err.empty() ? 0.0 : 1.0);

    check(!saveWorld("", a, err), "empty path cannot write", err.empty() ? 0.0 : 1.0);
    check(!loadWorld("build/no_such_person.sav", d, err),
          "missing file is refused", err.empty() ? 0.0 : 1.0);

    std::printf("[wraps the clock]\n");
    a.clockHours = 25.25f;
    saveWorld(path, a, err);
    loadWorld(path, b, err);
    check(std::fabs(b.clockHours - 1.25f) < 1.0e-3f, "25.25 h is 1.25 the next day",
          b.clockHours);

    std::printf("[default name]\n");
    check(std::string(defaultSaveName()) == "person.sav", "on-disk name", 1.0);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
