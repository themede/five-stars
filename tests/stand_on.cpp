// =============================================================================
//  stand_on.cpp - is there a floor on top of a box and of a car?
//
//  Build (or node tools/phys/ctest.js stand_on --wx):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /DUNICODE /D_UNICODE tests\stand_on.cpp
//         src\game\StandOn.cpp src\game\Objects.cpp src\damage\Debris.cpp src\game\CarBody.cpp
//         src\damage\VehicleDamage.cpp src\damage\Deform.cpp src\render\Renderer.cpp src\render\RtEffects.cpp
//         src\gpu\RayScene.cpp src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp
//         src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp
//         src\render\Jpeg.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp src\vehicle\Chassis.cpp
//         src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//         /I "%VULKAN_SDK%\Include" /Fobuild\tobj\ /Fe:build\stand_on.exe
//         /link user32.lib gdi32.lib
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/StandOn.h"
#include "../src/vehicle/Chassis.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (!ok) ++g_fail;
    std::printf("  %s  %-58s %.3f\n", ok ? "ok  " : "FAIL", what, got);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("[a bench, a wall, a house]\n");
    std::vector<Obstacle> obs = {
        { Vec3(1000, 0.23f, 0), Vec3(1.2f, 0.23f, 0.30f) },         // bench .46
        { Vec3(1004, 0.60f, 0), Vec3(1.0f, 0.60f, 0.90f) },         // block 1.20
        { Vec3(1000, 3.00f, 8), Vec3(4.0f, 3.00f, 4.00f) },         // house
        { Vec3(1010, 0.17f, 0), Vec3(1.0f, 0.17f, 0.90f) },        // slab .34, through which a body is let
        { Vec3(1020, 2.05f, 0), Vec3(2.0f, 0.15f, 1.50f) },         // one with nothing under it, 1.9 to 2.2
        { Vec3(1030, 1.32f, 0), Vec3(2.0f, 1.32f, 1.50f) } };       // 2.64, the most a man of 1.96 m gets up on
    StandOn on;
    StandOn::Support s;
    on.begin(&obs, nullptr, Vec3(1000, 0, 0.8f));
    check(on.boxes().size() == 3, "all three can be climbed at", (double)on.boxes().size());
    check(on.boxes()[1].id == 1, "a box knows whose it is", on.boxes()[1].id);
    check(!on.groundAt(Vec3(1000, 0, 0.1f), s), "from the ground a bench is a wall", 0);
    on.begin(&obs, nullptr, Vec3(1000, 0.46f, 0));
    check(on.groundAt(Vec3(1000, 0.46f, 0), s) && std::fabs(s.y - 0.46f) < 1e-4f, "on it it is the floor", s.y);
    check(on.groundAt(Vec3(1000, 0.36f, 0), s), "and holds a foot that came a little short", s.y);
    check(on.groundAt(Vec3(1001.1f, 0.9f, 0.2f), s), "and catches one from above, near its edge", s.y);
    check(!on.groundAt(Vec3(1000, 0.46f, 0.31f), s), "past the edge it does not", 0);
    check(!on.lidAt(1004, 0, s), "a block over his head is no floor for a foot", 0);
    const Vec3 out = on.offEdge(Vec3(1000, 0.40f, 0.35f), 0.30f);
    check(out.z > 0.2f && out.z < 0.30f && std::fabs(out.x) < 1e-4f, "off the edge he goes out, m", out.z);

    on.begin(&obs, nullptr, Vec3(1000, 0.46f, 0.45f));
    check(!on.overEdge(Vec3(1000, 0.46f, 0.45f), 0.3f, 0.0f, s), "a bench is too high for a leg to reach down", 0.46f);
    check(on.overEdge(Vec3(1000, 0.46f, 0.45f), 0.3f, 0.15f, s) && s.box == 0, "a low edge holds him till his side is clear", s.y);
    check(!on.overEdge(Vec3(1000, 0.46f, 0.61f), 0.3f, 0.15f, s), "and then lets him down", 0);

    on.begin(&obs, nullptr, Vec3(1010, 0.34f, 0));
    check(on.groundAt(Vec3(1010, 0.34f, 0), s) && s.box == 3, "a slab too low to be a wall is a floor", s.y);
    on.begin(&obs, nullptr, Vec3(1010, 0, 0.8f));
    check(on.groundAt(Vec3(1010, 0, 0.8f), s), "and a stair for whoever walks into it", s.y);

    on.begin(&obs, nullptr, Vec3(1020, 2.20f, 0));
    check(on.groundAt(Vec3(1020, 2.20f, 0), s) && s.box == 4, "a slab that hangs in the air is a floor for who is on it", s.y);
    on.begin(&obs, nullptr, Vec3(1020, 0, 0));
    check(!on.groundAt(Vec3(1020, 0, 0), s), "and nothing for who walks under it", s.y);

    on.begin(&obs, nullptr, Vec3(1030, 2.64f, 0));
    check(on.groundAt(Vec3(1030, 2.64f, 0), s) && s.box == 5, "the highest edge he can climb is a floor too", s.y);

    std::printf("[cars]\n");
    static const char* name[] = { "hatchback", "hot hatch", "sports", "muscle", "rally", "van", "ev" };
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        const CarTop& c = CarTop::of((CarKind)k);
        float most = 0;
        for (float h : c.h) most = std::max(most, h);
        std::printf("  %-10s %.2f m long, top %.2f:", name[k], c.z1 - c.z0, most);
        for (const CarTop::Flat& f : c.flat) {
            float y = 0, slope = 0;
            c.at(0, 0.5f * (f.z0 + f.z1), y, slope);
            std::printf("  [%.2f..%.2f at %.2f, %.2f wide]", f.z0, f.z1, y, 2 * f.half);
        }
        std::printf("\n");
        const ChassisSpec spec = carChassis((CarKind)k);
        check(std::fabs(c.z1 - c.z0 - spec.bodyLength) < 0.5f, "as long as the car, m", c.z1 - c.z0);
        check(most > 0.9f && most < 2.8f, "as high, m", most);
        check(c.flat.size() >= 1, "with something flat to stand on", (double)c.flat.size());

        // Along the top there is no hole and no step that legs cannot follow.
        std::vector<Obstacle> none;
        const Vec3 at(500, 0, -700), fwd(std::sin(0.7f), 0, std::cos(0.7f));
        float y = 0; bool held = true;
        for (float z = c.flat[0].z0 + 0.1f; z < c.flat.back().z1 - 0.1f; z += 0.02f) {
            const Vec3 p = at + fwd * z;
            float want, slope;
            c.at(0, z, want, slope);
            on.begin(&none, nullptr, Vec3(p.x, want, p.z));
            on.car(3, (CarKind)k, at, fwd, Vec3(2, 0, 0), 0);
            held = held && on.groundAt(Vec3(p.x, want, p.z), s) && s.car == 3 && s.vel.x == 2.0f;
            y = std::max(y, s.y);
        }
        check(held, "held all along it, and carried", y);
        check(on.boxes().empty(), "a car that drives is not climbed on to", (double)on.boxes().size());
        on.begin(&none, nullptr, at + Vec3(1.5f, 0, 0));
        on.car(3, (CarKind)k, at, fwd, Vec3(), 0);
        check(on.boxes().size() == c.flat.size() && StandOn::carOf(on.boxes()[0].id) == 3, "one that stands is", (double)on.boxes().size());
    }
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
