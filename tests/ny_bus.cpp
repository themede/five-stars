// The bus, as geometry and as a picture.
//   bash build_ny/part.sh ny_bus src/world/NyBus.cpp
#include "ny_view.h"
#include "../src/world/NyBus.h"
using namespace pm;

int main() {
    int failed = 0;
    auto check = [&](bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; };
    NyDetail d;
    auto put = [&](NyPart p, const Vec3& at, bool turned = false) {
        for (SimpleMeshData* m : { &p.skin[(int)NySkin::Metal], &p.skin[(int)NySkin::Plaster], &p.glow })
            for (SimpleVertex& v : m->verts) {
                if (turned) { v.pos.x = -v.pos.x; v.pos.z = -v.pos.z; v.nrm.x = -v.nrm.x; v.nrm.z = -v.nrm.z; }
                v.pos += at;
            }
        d.parts.push_back(std::move(p));
    };
    put(makeBusBody(), Vec3());
    put(makeBusSign("M10", "EIGHTH AV"), Vec3());
    put(makeBusLights(false), Vec3());
    for (float z : { nybus::kFrontAxle, nybus::kRearAxle }) {
        put(makeBusWheel(), Vec3(nybus::kWide - .10f, nybus::kWheel, z));
        put(makeBusWheel(), Vec3(-nybus::kWide + .10f, nybus::kWheel, z), true);
    }
    for (float z : { nybus::kDoorFront, nybus::kDoorRear }) put(makeBusLeaf(), Vec3(nybus::kWide - .03f, 0, z - nybus::kDoorHalf));
    const NyFaults f = nyCheck(d);
    check(f.all() == 0, "geometry is sound");
    check(f.tris < 16000, "cheap enough for a street of them");
    check(nyPicture(d, Vec3(6.5f, 1.8f, 10.5f), Vec3(0, 1.4f, 0.8f), 55, "build_ny/ny_bus0.bmp"), "kerb side");
    check(nyPicture(d, Vec3(-7, 2.6f, -10), Vec3(0, 1.4f, -0.5f), 55, "build_ny/ny_bus1.bmp"), "back");
    check(nyPicture(d, Vec3(0.1f, 2.0f, 3.4f), Vec3(0, 1.5f, -4), 75, "build_ny/ny_bus2.bmp"), "inside");
    std::printf("%d failed\n", failed);
    return failed != 0;
}
