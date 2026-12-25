// drivers_crash.cpp - what the crashes of the traffic among itself are made of.
#include "drivers_run.h"
#include <cstdlib>
#include <map>
using namespace pm;
int main(int argc, char** argv) {
    const Vec3 at[4] = { Vec3(-60, 0, 0), Vec3(430, 0, -400), Vec3(-330, 0, -240), Vec3(2200, 0, 0) };
    std::map<std::string, int> kinds; int shown = 0;
    for (int s = 0; s < (argc > 1 ? std::atoi(argv[1]) : 4); ++s) {
        DriversRun r; r.begin(at[s % 4], (uint32_t)(s + 1), 17.0f);
        for (int i = 0; i < 1800; ++i) {
            std::vector<TrafficCar> was; for (int k = 0; k < r.traffic->count(); ++k) was.push_back(r.traffic->car(k));
            r.step(1.0f / 30.0f);
            for (const TrafficImpact& m : r.traffic->impacts()) {
                if (m.other < 0 || m.car > m.other) continue;
                const TrafficCar& a = r.traffic->car(m.car); const TrafficCar& b = r.traffic->car(m.other);
                auto say = [&](const TrafficCar& c) { std::string t; const RoadLink& L = r.net.link(c.lane.link); t += L.fast() ? "fast " : "street "; t += c.inJunction ? "in junction " : "on lane ";
                    if (c.state == DriveState::Changing) t += "changing "; if (c.inJunction) t += c.intentTurn < 0 ? "left " : c.intentTurn > 0 ? "right " : "straight "; return t; };
                std::string x = say(a), y = say(b); if (x > y) std::swap(x, y);
                const float ang = dot(a.forward(), b.forward());
                x += "| " + y + (ang > 0.7f ? "| same way" : ang < -0.7f ? "| head on" : "| across") + (a.lane.sameLane(b.lane) ? ", same lane" : a.lane.link == b.lane.link ? ", same road" : "");
                x += a.wreckAge > 0.1f || b.wreckAge > 0.1f ? ", a wreck" : "";
                ++kinds[x];
                if (shown++ < 24) { std::printf("%s\n   closing %.1f\n", x.c_str(), m.speed); for (int q : { m.car, m.other }) if (q < (int)was.size()) { const TrafficCar& w = was[(size_t)q]; std::printf("   #%d v %.1f lat %.2f s %.1f of %.1f turn %d link %d.%d.%d lanes %d width %.1f node %.0f,%.0f lights %d hw %.2f hl %.2f state %d", q, w.speed, w.lateral, w.s, w.inJunction ? w.conn.length : r.net.laneLength(w.lane), w.intentTurn, w.lane.link, w.lane.dir, w.lane.index, r.net.link(w.lane.link).laneCount(), r.net.link(w.lane.link).laneWidth, w.pos.x, w.pos.z, (int)r.net.node(r.net.nodeAhead(w.lane)).signalled, w.halfWidth, w.halfLength, (int)w.state);
#ifndef DRIVERS_OFF
                    if (const Driver* d = r.drivers.driver(w.id)) std::printf(" %s, %s, lean %.2f shut %d", driverWays(d->kind).name, driverActName(d->act), d->will.lean, d->will.shut);
#endif
                    std::printf("\n"); } }
            }
        }
    }
    std::vector<std::pair<int, std::string>> l; for (auto& k : kinds) l.push_back({ k.second, k.first });
    std::sort(l.rbegin(), l.rend());
    for (auto& k : l) std::printf("%4d  %s\n", k.first, k.second.c_str());
}
