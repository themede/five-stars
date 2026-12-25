// A cab and a bus on the roads of New York: they go where they are sent, along the
// lanes, without a jump, and never over a red light or into the car in front.
//   build_ny\t.bat ny_rider.cpp src\game\LaneRider.cpp src\game\CityMap.cpp src\world\NyDetail.cpp src\world\NewYork.cpp src\world\Highway.cpp src\world\StandTops.cpp src\world\Roads.cpp src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp
#include "../src/game/CityMap.h"
#include "../src/game/LaneRider.h"
#include "../src/world/NewYork.h"
#include "../src/world/Roads.h"
#include <cstdio>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, float got) {
    std::printf("  %s  %-58s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}

int main() {
    static RoadNet net;
    static CityMap map;
    NewYork::layRoads(net);
    map.setRoads(&net);
    const float dt = 1.0f / 60.0f;

    uint32_t rng = 77u;
    auto rnd = [&]() { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 8) / 16777216.0f; };
    float jump = 0, side = 0, offLane = 0, yawRate = 0, top = 0, high = 0, worstTime = 0, climbJolt = 0;
    int trips = 0, arrived = 0, noWay = 0;
    float metres = 0;
    for (int t = 0; t < 60; ++t) {
        LaneRider r;
        const Vec3 a(lerpf(-600, 640, rnd()), 0, lerpf(-950, 950, rnd()));
        Vec3 b(lerpf(-600, 640, rnd()), 0, lerpf(-950, 950, rnd()));
        if (t % 6 == 0) b = Vec3(1400, 12, 240);                   // over the bridge
        if (!r.place(net, a)) continue;
        if (t % 6 != 0) { float y; LaneRider::kerb(net, b, b, y); }
        ++trips;
        if (!r.go(map, b)) { ++noWay; continue; }
        const float whole = r.left();
        float time = 0;
        Vec3 was = r.pos();
        float wasYaw = r.yaw();
        while (!r.arrived() && time < 900.0f) {
            net.updateSignals(dt);
            const float before = r.speed();
            r.update(dt);
            time += dt;
            const float step = length(r.pos() - was);
            jump = std::max(jump, step - before * dt - 3.0f * dt);
            const float turn = std::fabs(std::remainder(r.yaw() - wasYaw, TWO_PI)) / dt;
            yawRate = std::max(yawRate, turn);
            side = std::max(side, turn * r.speed());
            climbJolt = std::max(climbJolt, std::fabs(r.pitch()));
            top = std::max(top, r.speed());
            high = std::max(high, r.pos().y);
            was = r.pos();
            wasYaw = r.yaw();
            // On the asphalt: within the lanes of some road, or inside a junction.
            const int li = net.nearestLink(r.pos(), 30.0f);
            if (li >= 0) {
                float s, d;
                net.project(li, r.pos(), s, d);
                const RoadLink& L = net.link(li);
                bool junction = s < L.trim[0] + 3.0f || s > L.length - L.trim[1] - 3.0f;
                if (!junction) offLane = std::max(offLane, std::fabs(d) + 0.9f - L.halfWidth());
            } else offLane = std::max(offLane, 30.0f);

        }
        if (r.arrived()) { ++arrived; metres += whole; worstTime = std::max(worstTime, time / std::max(whole, 1.0f)); }
    }
    std::printf("%d trips, %.1f km\n", trips, metres * 0.001f);
    check(noWay == 0, "every address has a way to it", (float)noWay);
    check(arrived == trips - noWay, "every trip arrives", (float)arrived);
    check(jump < 0.02f, "never jumps, m in a frame", jump);
    check(yawRate < 1.6f, "turns no faster than a car can, rad/s", yawRate);
    check(side < 5.0f, "sideways, m/s^2", side);
    check(offLane < 0.8f, "stays on the asphalt, m over the edge", offLane);
    check(top > 18.0f, "uses the highway, m/s", top);
    check(high > 9.0f, "and the bridge, m up", high);
    check(climbJolt < 0.12f, "slope of the steepest ramp, rad", climbJolt);

    // Red lights: count the times a front bumper passes a line on red.
    {
        int crossed = 0, stops = 0;
        for (int t = 0; t < 20; ++t) {
            LaneRider r;
            r.place(net, Vec3(-330, 0, -900.0f + 40.0f * (float)t));
            Vec3 to(430, 0, 900.0f - 60.0f * (float)t);
            float yaw;
            LaneRider::kerb(net, to, to, yaw);
            r.go(map, to);
            bool held = false;
            for (float time = 0; !r.arrived() && time < 600.0f; time += dt) {
                net.updateSignals(dt);
                const Vec3 nose0 = r.pos() + Vec3(std::sin(r.yaw()), 0, std::cos(r.yaw())) * 2.3f;
                r.update(dt);
                const Vec3 nose1 = r.pos() + Vec3(std::sin(r.yaw()), 0, std::cos(r.yaw())) * 2.3f;
                if (r.heldByLight() && r.speed() < 0.1f && !held) { held = true; ++stops; }
                if (r.speed() > 2.0f) held = false;
                const int li = net.nearestLink(r.pos(), 3.0f);
                if (li < 0) continue;
                const RoadLink& L = net.link(li);
                float s0, s1, d;
                net.project(li, nose0, s0, d);
                net.project(li, nose1, s1, d);
                for (int e = 0; e < 2; ++e) {
                    const int n = e ? L.b : L.a;
                    if (!net.node(n).signalled) continue;
                    const float line = e ? L.length - L.trim[1] : L.trim[0];
                    const bool over = e ? s0 < line && s1 >= line : s0 > line && s1 <= line;
                    if (over && net.light(n, li) == Light::Red) ++crossed;
                }
            }
        }
        check(stops > 10, "stops at red lights", (float)stops);
        check(crossed == 0, "never over the line on red", (float)crossed);
    }
    // Behind a car that stops, then goes.
    {
        LaneRider r;
        r.place(net, Vec3(-60, 0, -700));
        r.go(map, Vec3(-60, 0, -300));
        float closest = 1e9f;
        bool stood = false;
        const Vec3 block = r.aheadAt(70.0f);
        for (float time = 0; time < 40.0f; time += dt) {
            net.updateSignals(dt);
            if (time < 25.0f) { r.watch(block, Vec3(), 2.2f, 0.9f); closest = std::min(closest, length(block - r.pos()) - 4.5f); }
            if (time > 20.0f && time < 25.0f) stood = r.speed() < 0.05f;
            r.update(dt);
        }
        check(stood, "waits behind a stopped car", closest);
        check(closest > 0.8f && closest < 6.0f, "at a sensible distance, m", closest);
        check(length(r.pos() - block) > 3.0f && r.gone() > 75.0f, "and goes on when it has gone, m", r.gone());
    }
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
