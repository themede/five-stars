// =============================================================================
//  car_asset.cpp - does a Kenney car sit on the chassis, facing the right way?
//
//  Build (from the repo root, VS x64 prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\car_asset.cpp
//       src\game\CarAsset.cpp src\render\Gltf.cpp src\render\Json.cpp
//       src\render\Png.cpp src\render\Jpeg.cpp
//       /Fobuild\tobj\ /Fe:build\car_asset.exe
// =============================================================================
#include "../src/game/CarAsset.h"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <string>

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-56s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-56s %.4f\n", what, got);
}

static void testKind(CarKind k, const char* root) {
    ChassisSpec spec;
    spec.wheelbase = 2.62f;
    spec.frontWeight = 0.60f;
    spec.cgHeight = 0.52f;
    spec.bodyLength = 4.32f;
    const std::string path = carAssetPath(k, root);
    CarAsset a;
    std::string err;
    std::printf("[%s]\n", carAssetFileName(k));
    const bool ok = loadCarAsset(path, spec, a, err);
    check(ok, "loads", ok ? 1.0 : 0.0);
    if (!ok) {
        std::printf("         %s\n", err.c_str());
        return;
    }
    check(a.valid(), "body has triangles", (double)a.body.idx.size() / 3.0);
    check(a.hasWheels, "four named wheels", a.hasWheels ? 1.0 : 0.0);
    if (!a.hasWheels) return;

    const Vec3 front = (a.wheelFit[WheelFL] + a.wheelFit[WheelFR]) * 0.5f;
    const Vec3 rear  = (a.wheelFit[WheelRL] + a.wheelFit[WheelRR]) * 0.5f;
    check(front.z > rear.z, "front axle is +Z", (double)(front.z - rear.z));
    check(a.wheelFit[WheelFL].x < 0.0f, "left wheel is -X", (double)a.wheelFit[WheelFL].x);
    check(a.wheelFit[WheelFR].x > 0.0f, "right wheel is +X", (double)a.wheelFit[WheelFR].x);

    const float wb = front.z - rear.z;
    check(std::fabs(wb - spec.wheelbase) < 0.05f, "wheelbase matches spec", (double)wb);

    const float wantFront = (1.0f - spec.frontWeight) * spec.wheelbase;
    check(std::fabs(front.z - wantFront) < 0.05f, "front axle on the weight split",
          (double)front.z);

    float minY = 1.0e9f;
    for (int i = 0; i < WheelCount; ++i)
        for (const SimpleVertex& v : a.wheel[i].verts)
            minY = std::min(minY, v.pos.y + a.wheelFit[i].y);
    check(std::fabs(minY + spec.cgHeight) < 0.08f, "tyres sit on the ground plane",
          (double)minY);
}

int main() {
    const char* root = "assets";
    testKind(CarKind::Hatchback, root);
    testKind(CarKind::Sports, root);
    testKind(CarKind::Muscle, root);
    testKind(CarKind::Rally, root);
    testKind(CarKind::Van, root);
    testKind(CarKind::EV, root);
    std::printf(g_fail ? "\n%d failed\n" : "\nall ok\n", g_fail);
    return g_fail ? 1 : 0;
}
