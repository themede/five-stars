// relief_shots.cpp - bullets meet the slope of Kiln Hill and not the plane under it.
//   tools/city/test.sh relief_shots src/weapon/Ballistics.cpp src/world/NyRelief.cpp
#include <chrono>
#include <cmath>
#include <cstdio>
#include "../src/weapon/Ballistics.h"
#include "../src/world/LandHeight.h"
#include "../src/world/NyRelief.h"
using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-58s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

int main() {
    TestWorld w;
    TraceHit h;

    // Every way down onto the hill ends on its surface.
    NyRelief::on(true);
    double worst = 0, tilt = 1; int missed = 0, n = 0;
    for (float z = 330; z < 870; z += 13.0f) for (float x = 220; x < 610; x += 17.0f) for (int k = 0; k < 8; ++k, ++n) {
        const float a = TWO_PI * (float)k / 8.0f;
        const Vec3 from(x, Land::streetAt(x, z) + 1.5f, z), to = from + Vec3(std::sin(a), -0.12f, std::cos(a)) * 60.0f;
        // Downhill the land may fall away as fast as the shot does: no hit is right then.
        if (!w.trace(from, to, -1, h)) { missed += to.y < Land::floorAt(to.x, to.z); continue; }
        worst = std::max(worst, (double)std::fabs(h.pos.y - Land::floorAt(h.pos.x, h.pos.z)));
        tilt = std::min(tilt, (double)h.normal.y);
    }
    check(missed == 0, "no shot gets under the land, of all shots", missed);
    check(worst < 0.01, "it stops on the surface, m off", worst);
    check(tilt > 0.98 && tilt < 0.9999, "the normal leans with the slope, least y", tilt);

    // Over the crest: the hill hides what is behind it.
    const Vec3 south(430, Land::streetAt(430, 340) + 1.6f, 340), north(430, Land::streetAt(430, 860) + 1.6f, 860);
    check(w.trace(south, north, -1, h) && h.pos.z < 640.0f, "the crest stops a shot from foot to foot, z", h.pos.z);
    check(!w.trace(Vec3(430, 30, 340), Vec3(430, 30, 860), -1, h), "one over the roofs passes", 0);
    check(!w.trace(Vec3(430, -5, 560), Vec3(430, -7, 640), -1, h), "in the subway there is no ground above", 0);
    w.addBox(Vec3(430, 11, 610), Vec3(2, 1.5f, .5f), Surface::Metal, 7);
    check(w.trace(Vec3(430, 11, 590), Vec3(430, 10.4f, 640), -1, h) && h.entity == 7, "what stands on the hill is hit before it", h.t);
    w.boxes.clear();

    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 20000; ++i) w.trace(Vec3(430, Land::streetAt(430, 420) + 1.6f, 420), Vec3(430.0f + (float)(i % 9), 9.0f, 480), -1, h);
    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 20000.0;
    check(us < 15.0, "a look up the slope, microseconds", us);

    // Off the hill and with no hill: the plane, to the bit.
    int differ = 0;
    for (int i = 0; i < 400; ++i) {
        const Vec3 a((float)(i * 7 % 180), 1.5f, (float)(i * 13 % 900)), b = a + Vec3(std::sin((float)i) * 30, -3.0f, std::cos((float)i) * 30);
        TraceHit p, q;
        NyRelief::on(false); const bool x = w.trace(a, b, -1, p);
        NyRelief::on(true);  const bool y = w.trace(a, b, -1, q);
        differ += x != y || (x && (p.t != q.t || p.pos.x != q.pos.x || p.pos.z != q.pos.z || p.normal.y != q.normal.y));
    }
    check(differ == 0, "beside the hill nothing changed, of 400", differ);

    std::printf("\n%s\n", g_fail ? "FAILED" : "all good");
    return g_fail;
}
