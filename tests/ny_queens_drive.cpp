// ny_queens_drive - traffic in the third borough: it keeps moving, hardly ever hits
// anything, and uses the avenues, the side streets and the bridge. The same drivers as
// the game's, with the game's own numbers.
//
//   EXTRA="src/game/Traffic.cpp src/vehicle/Chassis.cpp src/vehicle/Drivetrain.cpp src/vehicle/Engine.cpp src/vehicle/VehicleDef.cpp" \
//   bash build_ny/queens/q.sh ny_queens_drive
#include "ny_queens_common.cpp"
#include "../src/game/Traffic.h"
#include <set>
using namespace qt;

int main() {
    RoadNet net;
    NewYork::layRoads(net);
    bool there = false;
    for (int i = 0; i < net.linkCount(); ++i) there = there || !std::strcmp(net.streetName(i), "Meridian Bridge");
    if (!there) { queens::layRoads(net); net.finish(0x4E5943u); }
    WalkNet walk;
    walk.build(net);
    const NewYorkSettings s;
    const struct { const char* name; Vec3 eye; float least; int cars; } at[] = {
        { "Kings, to compare with", Vec3(2372, 2, -100), 4, s.traffic },
        { "Meridian Avenue", Vec3(2750, 2, 1330), 4, s.traffic }, { "the plaza at the bridge", Vec3(2330, 2, 1240), 4, s.traffic },
        { "the terraces", Vec3(3000, 2, 1090), 4, s.traffic }, { "the airfield road", Vec3(3000, 2, 1750), 4, s.traffic },
        { "the yards", Vec3(2080, 2, 1560), 4, s.traffic }, { "the far streets", Vec3(3430, 2, 1240), 4, s.traffic },
        // Out here there is one road for all the cars: TrafficSettings::room keeps them to what it carries.
        { "Kings Bridge", Vec3(1400, 18, 0), 30, s.traffic }, { "on the bridge", Vec3(1400, 18, 1240), 30, s.traffic } };
    int crashes = 0, yard = 0;
    std::set<int> used;
    for (size_t k = 0; k < sizeof(at) / sizeof(at[0]); ++k) {
        Traffic t;
        t.init(&net, 11 + (uint32_t)k);
        t.setCrossings(&walk.crossings());
        t.cfg.maxCars = at[k].cars; t.cfg.room = s.trafficRoom;
        t.cfg.spawnMin = s.trafficMin; t.cfg.spawnMax = s.trafficMax;
        t.cfg.despawn = s.trafficDrop; t.cfg.behind = s.trafficMax + 20.0f; t.cfg.popDist = 220.0f;
        t.prime(at[k].eye);
        std::map<std::pair<int, int>, int> where;
        float speed = 0, n = 0;
        int hit = 0;
        for (float time = 0; time < 75; time += 1 / 30.0f) {
            t.update(1 / 30.0f, at[k].eye, Vec3(std::sin(.05f * time), 0, std::cos(.05f * time)));
            for (const TrafficImpact& im : t.impacts()) if (!im.soft && im.speed > 2.0f) {
                ++hit;
                where[{ (int)std::floor(im.point.x / 20) * 20, (int)std::floor(im.point.z / 20) * 20 }]++;
            }
            for (int i = 0; i < t.count(); ++i) { used.insert(t.car(i).lane.link); if (time > 20) { speed += t.car(i).speed; n += 1; } }
        }
        const float kmh = n > 0 ? 3.6f * speed / n : 0;
        std::printf("        %s: %d cars, %.0f km/h with the waiting at lights, %d crashes\n", at[k].name, t.count(), kmh, hit);
        for (const auto& [w, n2] : where) if (n2 > 3) std::printf("          %d of them about %d %d\n", n2, w.first, w.second);
        check(t.count() > 25, "cars about", t.count());
        check(kmh > at[k].least, "and they get on", kmh);
        if (!k) yard = hit;
        else crashes += hit;
    }
    int streets = 0, empty = 0;
    for (int i = 0; i < net.linkCount(); ++i) {
        const Vec3 p = (net.node(net.link(i).a).pos + net.node(net.link(i).b).pos) * .5f;
        if (!covers(p.x, p.z)) continue;
        ++streets;
        empty += !used.count(i);
    }
    std::printf("        %d of %d streets of the borough driven in\n", streets - empty, streets);
    check(empty < streets / 4, "streets nobody drove in while we looked", empty);
    // Drivers bump into each other in every borough. Not more in this one.
    check((float)crashes < 1.5f * 8 * (float)yard, "crashes, eight places against eight times Kings", crashes);
    return done();
}
