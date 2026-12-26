// =============================================================================
//  city_map.cpp - the camera of the model of the city (src/game/CityMap).
//
//  What the hand does has to agree with what the eye sees: a point and its place
//  on the screen are each other's inverse at every tilt, what is under the cursor
//  stays there while zooming and dragging, and the drawing keeps working.
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\city_map.cpp
//       src\game\CityMap.cpp src\world\Roads.cpp
//       /Fobuild\tobj\ /Fe:build\city_map.exe
// =============================================================================
#include "../src/game/CityMap.h"
#include "../src/world/Roads.h"
#include <cmath>
#include <cstdio>

using namespace pm;

static int failed = 0;
static void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failed;
}
static MapInput still(float x = 800, float y = 450) {
    MapInput in;
    in.screenW = 1600; in.screenH = 900; in.mouseX = x; in.mouseY = y;
    return in;
}
static float off(const CityMap& m, const Vec3& w, float x, float y) {
    float a, b;
    m.toScreen(w, a, b);
    return std::fabs(a - x) + std::fabs(b - y);
}
static float hill(float x, float z) { return 9.0f * std::exp(-(x * x + z * z) / 40000.0f); }

int main() {
    const Vec3 player(100, 0, -50);
    auto fresh = [&](bool model) {
        CityMap m;
        m.setBounds(-700, -1000, 2900, 1000);
        m.setModel(model);
        m.open(player);
        for (int i = 0; i < 240; ++i) m.update(still(), player);
        return m;
    };

    float worst = 0;
    for (float pitch : { .5f, .8f, 1.2f, 1.5f })
        for (float yaw : { 0.0f, 1.0f, -2.6f }) {
            CityMap m = fresh(true);
            m.look(Vec3(300, 0, 100), 1.4f, yaw, pitch);
            for (float x : { 40.0f, 800.0f, 1500.0f })
                for (float y : { 45.0f, 450.0f, 860.0f }) worst = std::max(worst, off(m, m.toWorld(x, y), x, y));
        }
    std::printf("     worst %.4f pixels\n", worst);
    check(worst < 0.5f, "a point of the ground and its pixel are each other's inverse");

    for (bool model : { false, true }) {
        CityMap m = fresh(model);
        std::printf("%s\n", model ? "the model" : "the drawing");
        if (model) check(off(m, player, 800, 450) < 1.0f, "opens on the player");     // the drawing stops at the edge of the land

        MapInput in = still(1100, 300);
        const Vec3 under = m.toWorld(1100, 300);
        in.wheel = 2;
        m.update(in, player);
        in.wheel = 0;
        float slip = 0;
        for (int i = 0; i < 90; ++i) { m.update(in, player); slip = std::max(slip, off(m, under, 1100, 300)); }
        std::printf("     slipped %.3f pixels\n", slip);
        check(slip < 1.5f, "what is under the cursor stays there while zooming");

        in = still(700, 500);
        const Vec3 held = m.toWorld(700, 500);
        in.mouseClicked = in.mouseDown = true;
        m.update(in, player);
        in.mouseClicked = false;
        for (int i = 1; i <= 20; ++i) { in.mouseX = 700 + 6.0f * i; in.mouseY = 500 - 4.0f * i; m.update(in, player); }
        std::printf("     slipped %.3f pixels\n", off(m, held, in.mouseX, in.mouseY));
        check(off(m, held, in.mouseX, in.mouseY) < 12.0f, "the ground follows the hand that drags it");
        in.mouseDown = false;
        m.update(in, player);
        check(!m.hasMarker(), "a drag sets no marker");

        in = still(900, 400);
        in.mouseClicked = in.mouseDown = true;
        m.update(in, player);
        in.mouseClicked = in.mouseDown = false;
        m.update(in, player);
        check(m.hasMarker() && off(m, m.marker(), 900, 400) < 1.0f, "a click sets the marker where it was made");
    }

    {
        CityMap m = fresh(true);
        MapInput in = still(800, 450);
        in.turnDown = true;
        m.update(in, player);
        in.mouseX = 1100; in.mouseY = 5000;
        m.update(in, player);
        in.turnDown = false;
        for (int i = 0; i < 90; ++i) m.update(in, player);
        const MapCamera c = m.camera();
        check(c.fwd.y < -.9f && c.fwd.y > -1.0f, "tilting stops before straight down");
        check(off(m, c.centre, 800, 450) < 1.0f, "turning keeps the middle of the screen");
        in = still();
        in.north = true;
        m.update(in, player);
        in.north = false;
        for (int i = 0; i < 90; ++i) m.update(in, player);
        check(std::fabs(m.camera().right.x - 1) < 1e-3f, "R puts north up again");
        float x, y;
        m.toScreen(m.camera().eye - m.camera().fwd * 50.0f, x, y);
        check(x < -1000 && y < -1000, "what is behind the eye is off the screen");
    }
    {
        CityMap m = fresh(true);
        m.ground = hill;
        m.look(Vec3(0, 0, 0), 2.0f, .4f, .6f);
        const Vec3 p = m.toWorld(700, 380);
        check(std::fabs(p.y - hill(p.x, p.z)) < .2f && off(m, p, 700, 380) < 1.0f, "a click lands on the hill, not on the plane under it");
        m.setMarker(p);
        check(std::fabs(m.marker().y - hill(p.x, p.z)) < 1e-3f, "the marker stands on it");
    }
    {
        // Two streets and an avenue between them: out along one, down, and back along the other.
        RoadNet net;
        const int a = net.addNode(Vec3(0, 0, 0)), b = net.addNode(Vec3(200, 0, 0)), c = net.addNode(Vec3(200, 0, 150)), d = net.addNode(Vec3(0, 0, 150));
        net.addLink(a, b); net.addLink(b, c); net.addLink(c, d);
        net.finish();
        CityMap m = fresh(true);
        m.setRoads(&net);
        m.setMarker(Vec3(20, 0, 150));
        m.updateRoute(Vec3(20, 0, 0), PI * .5f, true);
        check(m.corners().size() == 2, "a way round the block has its two turns");
        if (m.corners().size() == 2) {
            check(lengthXZ(m.corners()[0].pos - Vec3(200, 0, 0)) < 1 && m.corners()[0].after.z > 5, "the first is at the corner and points up the avenue");
            check(m.corners()[0].side == m.corners()[1].side, "both turn the same way");
        }
        m.updateRoute(Vec3(200, 0, 60), 0, true);
        check(m.corners().size() == 1, "a turn that was made is off the map");
        m.dropMarker();
        check(m.corners().empty() && m.route().empty(), "no marker, no turns");
    }
    std::printf("%d failed\n", failed);
    return failed;
}
