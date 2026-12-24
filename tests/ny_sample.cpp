// The smallest test of a part of New York; copy it to start another.
//   build_ny\t.bat ny_sample.cpp src\world\NyDetail.cpp src\world\NewYork.cpp src\world\Highway.cpp src\world\StandTops.cpp src\world\Roads.cpp src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp
#include "ny_view.h"
#include "../src/world/Roads.h"
#include <cstdio>
using namespace pm;

int main() {
    int failed = 0;
    auto check = [&](bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; };
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    NyDetail d;
    NyPatches at;
    using namespace nymesh;
    const NyBlock& b = city.site(NySite::SpireTower);
    const Vec3 c = b.centre();
    SimpleMeshData& s = at.at(c).of(NySkin::Stone);
    box(s, c + Vec3(0, 10, 0), Vec3(8, 10, 8), Vec3(.5f, .48f, .44f));
    rod(s, c + Vec3(16, 0, 0), c + Vec3(16, 12, 0), 1.0f, 0.7f, Vec3(.5f, .48f, .44f), 16);
    lathe(s, c + Vec3(-16, 0, 0), { { 2, 0 }, { 2, 1 }, { 1, 1.5f }, { 1, 6 }, { 2, 7 }, { 0, 9 } }, Vec3(.5f, .48f, .44f));
    ball(s, c + Vec3(24, 3, 0), Vec3(3, 3, 3), Vec3(.6f, .2f, .2f));
    block(s, c + Vec3(-24, 3, 0), Vec3(2, 0, 2), Vec3(0, 3, 0), Vec3(-1, 0, 1), Vec3(.2f, .3f, .6f));
    prism(s, { c + Vec3(28, 0, -4), c + Vec3(36, 0, -4), c + Vec3(32, 0, 6) }, 0, 5, Vec3(.4f, .4f, .4f));
    at.into(d);
    check(nyCheck(d).all() == 0, "geometry is sound");
    check(b.boxes.empty(), "nothing else was built on the site");
    check(nyPicture(d, c + Vec3(0, 14, -50), c + Vec3(0, 5, 0), 60, "build_ny/ny_sample.bmp"), "picture written");
    std::printf("%d failed\n", failed);
    return failed != 0;
}
