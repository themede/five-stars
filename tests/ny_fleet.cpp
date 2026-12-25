// The cab and the buses of New York over half an hour: every line is a round trip,
// every bus keeps moving, nobody drives through anybody, the cab comes when called.
//   bash build_ny/part.sh ny_fleet src/game/CityFleet.cpp src/game/LaneRider.cpp src/game/CityMap.cpp
#include "../src/game/CityFleet.h"
#include "../src/game/CityMap.h"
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
    static CityFleet fleet;
    NewYork::layRoads(net);
    map.setRoads(&net);
    fleet.build(net, map);
    for (const BusLine& l : fleet.lines())
        std::printf("line %s: %zu stops, %.0f m round, first %s\n", l.name.c_str(), l.stops.size(), l.length, l.stops[0].name.c_str());
    check(fleet.lines().size() == 3, "three lines", (float)fleet.lines().size());
    float longest = 0;
    for (const BusLine& l : fleet.lines()) longest = std::max(longest, l.length);
    check(longest < 5200.0f, "no line wanders, m round", longest);

    const float dt = 1.0f / 30.0f;
    std::vector<int> served(fleet.buses().size(), 0);
    std::vector<bool> stood(fleet.buses().size(), true);
    std::vector<Vec3> was;
    std::vector<float> still(fleet.buses().size(), 0.0f);
    for (const FleetPose& p : fleet.poses()) was.push_back(p.pos);
    float jump = 0, longestStill = 0;
    int overlaps = 0;
    for (int f = 0; f < 30 * 60 * 30; ++f) {
        net.updateSignals(dt);
        fleet.update(dt);
        const auto& p = fleet.poses();
        for (size_t i = 1; i < p.size(); ++i) {
            const float leap = length(p[i].pos - was[i]) - p[i].speed * dt - 0.12f; if (leap > 0.05f && leap > jump) std::printf("jump %.2f bus %zu t %.1f at %.1f %.1f gone %.1f next %d v %.1f\n", leap, i, (float)f * dt, was[i].x, was[i].z, fleet.buses()[i-1].ride.gone(), fleet.buses()[i-1].next, p[i].speed);
            jump = std::max(jump, leap);
            was[i] = p[i].pos;
            const auto& b = fleet.buses()[i - 1];
            if (b.atStop && !stood[i - 1]) ++served[i - 1];
            stood[i - 1] = b.atStop;
            still[i - 1] = p[i].speed < 0.05f ? still[i - 1] + dt : 0.0f;
            longestStill = std::max(longestStill, still[i - 1]);
            for (size_t j = i + 1; j < p.size(); ++j) {
                BoxTouch t;
                if (boxesTouch(p[i].pos, p[i].forward(), 6, 1.2f, p[j].pos, p[j].forward(), 6, 1.2f, t) && t.depth > 0.3f) ++overlaps;
            }
        }
    }
    int least = 1 << 20;
    for (int s : served) least = std::min(least, s);
    check(least > 20, "stops served by the slowest bus in 30 min", (float)least);
    check(jump < 0.05f, "no bus jumps, m", jump);
    check(longestStill < 60.0f, "none stands still for long, s", longestStill);
    check(overlaps == 0, "none drives through another, frames", (float)overlaps);

    const Vec3 player(-70, 0, -148);
    Vec3 stand;
    check(fleet.callCab(player, player + Vec3(0, 0, -90), stand), "the cab hears the call", lengthXZ(stand - player));
    check(lengthXZ(stand - player) < 12.0f, "and pulls up by the player, m", lengthXZ(stand - player));
    float t = 0;
    for (; t < 240 && !fleet.cab().arrived(); t += dt) { net.updateSignals(dt); fleet.update(dt); }
    check(fleet.cab().arrived() && lengthXZ(fleet.cab().pos() - stand) < 2.0f, "in a while, s", t);
    Vec3 to(560, 0, 700);
    float yaw;
    LaneRider::kerb(net, to, to, yaw);
    check(fleet.sendCab(to), "takes a fare", fleet.cab().left());
    for (t = 0; t < 600 && !fleet.cab().arrived(); t += dt) { net.updateSignals(dt); fleet.update(dt); }
    check(fleet.cab().arrived() && lengthXZ(fleet.cab().pos() - to) < 2.0f, "and gets there, s", t);

    BoxTouch q;
    check(!boxesTouch(Vec3(0, 0, 0), Vec3(0, 0, 1), 2, 1, Vec3(2.1f, 0, 0), Vec3(0, 0, 1), 2, 1, q), "boxes side by side do not touch", 0);
    check(boxesTouch(Vec3(1.8f, 0, 0), Vec3(0, 0, 1), 2, 1, Vec3(0, 0, 0), Vec3(0, 0, 1), 2, 1, q) && q.normal.x > 0.9f, "overlapping ones do, normal towards the first", q.depth);
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
