// =============================================================================
//  hearing.cpp - does a wall actually stop a bang?
//
//  The rest of the game already knew how loud a source was. This is the bit
//  that was missing: the path from the bang to the ear. Everything measured
//  here is a number, not a screenshot.
//
//  Build (from the repo root, inside a VS x64 developer prompt).
//  The two Hearing.cpp names collide on a case-insensitive /Fo, so the
//  objects are named explicitly:
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\hearing.cpp ^
//         /Fobuild\tobj\hearing_test.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\audio\Hearing.cpp ^
//         /Fobuild\tobj\Hearing_mod.obj
//      cl /nologo build\tobj\hearing_test.obj build\tobj\Hearing_mod.obj ^
//         /Fe:build\hearing.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/audio/Hearing.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-50s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-50s %.3f\n", what, got);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    std::printf("[open air]\n");
    check(hearOcclusion(Vec3(0, 1, 0), Vec3(0, 1, 20), nullptr, 0) > 0.99f,
          "no walls is a clear path",
          hearOcclusion(Vec3(0, 1, 0), Vec3(0, 1, 20), nullptr, 0));
    check(hearOcclusion(Vec3(0, 1, 0), Vec3(0, 1, 0), nullptr, 0) > 0.99f,
          "standing on the bang is open",
          hearOcclusion(Vec3(0, 1, 0), Vec3(0, 1, 0), nullptr, 0));

    HearWall wall;
    wall.center = Vec3(0, 1.5f, 0);
    wall.half   = Vec3(4.0f, 1.5f, 0.25f);
    wall.absorb = 0.86f;

    std::printf("[a shed wall]\n");
    const float through = hearOcclusion(Vec3(0, 1, 8), Vec3(0, 1, -8), &wall, 1);
    const float beside  = hearOcclusion(Vec3(8, 1, 8), Vec3(8, 1, -8), &wall, 1);
    check(through < 0.20f, "through the wall is muffled", through);
    check(beside  > 0.95f, "around the wall is still open", beside);

    std::printf("[same room]\n");
    HearWall room;
    room.center = Vec3(0, 1.5f, 0);
    room.half   = Vec3(5.0f, 1.5f, 5.0f);
    room.absorb = 0.90f;
    const float indoor = hearOcclusion(Vec3(-1, 1, -1), Vec3(1, 1, 1), &room, 1);
    check(indoor > 0.99f, "two ears in the same box share a room", indoor);

    std::printf("[a kerb]\n");
    HearWall kerb;
    kerb.center = Vec3(0, 0.08f, 0);
    kerb.half   = Vec3(2.0f, 0.08f, 0.15f);
    kerb.absorb = 0.90f;
    const float over = hearOcclusion(Vec3(0, 1, 4), Vec3(0, 1, -4), &kerb, 1);
    check(over > 0.99f, "a kerb does not stop a sound", over);

    std::printf("[two walls]\n");
    HearWall two[2];
    two[0] = wall;
    two[1] = wall;
    two[1].center.z = 3.0f;
    const float stacked = hearOcclusion(Vec3(0, 1, 8), Vec3(0, 1, -8), two, 2);
    check(stacked < through * 0.30f, "a second wall eats what the first left", stacked);

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
