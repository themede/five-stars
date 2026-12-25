// =============================================================================
//  tests/ny_roads.cpp - the New York roads: ramps, stacked decks and the traffic
//  that uses them. No renderer. See docs/city/NEW_YORK.md.
//
//    ny_roads.exe            layout, decks, clearances
//    ny_roads.exe traffic N  N seeds of three minutes of traffic
// =============================================================================
#include "../src/game/Traffic.h"
#include "../src/world/NewYork.h"
#include "../src/world/Sidewalks.h"
#include "../src/world/Water.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>

using namespace pm;

static int g_fail = 0, g_run = 0;
static bool g_where = false;      // print every crash
static bool check(bool ok, const char* what) {
    ++g_run;
    if (!ok) ++g_fail;
    std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    return ok;
}

static void layout(const RoadNet& net) {
    std::printf("the graph\n");
    int dead = 0, gap = 0, bent = 0, step = 0, lanes = 0;
    std::set<int> seen;
    std::vector<int> open{ 0 };
    for (int li = 0; li < net.linkCount(); ++li)
        for (int d = 0; d < 2; ++d)
            for (int i = 0; i < net.link(li).lanes[d]; ++i) {
                const LaneRef in{ li, d, i };
                ++lanes;
                uint32_t rng = 7u + (uint32_t)li;
                for (int k = 0; k < 8; ++k) {
                    const LaneRef out = net.chooseExit(in, rng);
                    if (!out.valid() || out.link == li) {
                        if (k == 0) {
                            ++dead;
                            const Vec3 p = net.lanePoint(in, net.laneLength(in));
                            std::printf("     nowhere to go: %s lane %d at %.0f %.0f\n", net.streetName(li), i, p.x, p.z);
                        }
                        break;
                    }
                    const PathSpan c = net.connector(in, out);
                    if (length(c.at(0) - net.lanePoint(in, net.laneLength(in))) > 0.02f ||
                        length(c.at(c.length) - net.lanePoint(out, 0)) > 0.02f) ++gap;
                    if (net.node(net.nodeAhead(in)).freeFlow) {
                        const Vec3 a = net.laneDirAt(in, net.laneLength(in)), b = net.laneDirAt(out, 0);
                        if (dot(a, b) < 0.95f || c.length > 13.0f) {
                            if (!bent) std::printf("     %s -> %s: %.3f, %.1f m\n", net.streetName(li),
                                                   net.streetName(out.link), dot(a, b), c.length);
                            ++bent;
                        }
                        if (std::fabs(c.p0.y - c.p2.y) > 0.8f) ++step;
                    }
                }
            }
    check(dead == 0, "every lane leads somewhere");
    check(gap == 0, "every junction curve meets both lanes");
    check(bent == 0, "a lane runs straight on through a highway node");
    check(step == 0, "... and level");
    // Everything can be reached from anywhere, going the way the lanes go.
    std::set<int> reach;
    std::vector<int> stack{ 0 };
    while (!stack.empty()) {
        const int id = stack.back(); stack.pop_back();
        if (!reach.insert(id).second) continue;
        const RoadLink& L = net.link(id / 2);
        for (int i = 0; i < L.lanes[id & 1]; ++i) {
            uint32_t rng = 99u;
            for (int k = 0; k < 24; ++k) {
                const LaneRef o = net.chooseExit(LaneRef{ id / 2, id & 1, i }, rng);
                if (o.valid()) stack.push_back(o.link * 2 + o.dir);
            }
        }
    }
    int ways = 0;
    for (int li = 0; li < net.linkCount(); ++li) for (int d = 0; d < 2; ++d) ways += net.link(li).lanes[d] > 0;
    std::printf("     %d nodes, %d links, %d lanes; %d of %d one-way stretches reached\n",
                net.nodeCount(), net.linkCount(), lanes, (int)reach.size(), ways);
    check((int)reach.size() == ways, "any road can be driven to from any other");
}

static void decks(const RoadNet& net, const NewYork& city) {
    std::printf("the decks\n");
    const Decks& D = city.decks();
    float worst = 0.0f, steep = 0.0f, over = 0.0f;
    int hole = 0, low = 0, blocked = 0, shown = 0;
    std::vector<NewYork::Solid> close;
    for (int li = 0; li < net.linkCount(); ++li)
        for (int d = 0; d < 2; ++d)
            for (int i = 0; i < net.link(li).lanes[d]; ++i) {
                const LaneRef r{ li, d, i };
                const float len = net.laneLength(r);
                const bool fast = net.fast(r);
                for (float s = 0; s < len; s += fast ? 2.0f : 9.0f) {
                    const Vec3 p = net.lanePoint(r, s), side = net.laneRightAt(r, s), dir = net.laneDirAt(r, s);
                    if (fast) {
                        (p.x > 1400.0f ? over : steep) = std::max(p.x > 1400.0f ? over : steep, std::fabs(net.laneGrade(r, s)));
                        for (float u : { -1.2f, 0.0f, 1.2f }) {
                            DeckHit h;
                            const Vec3 q = p + side * u;
                            if (!D.below(q.x, q.z, p.y + 0.65f, h)) { ++hole; continue; }
                            worst = std::max(worst, std::fabs(h.y - p.y));
                        }
                    }
                    if (D.ceiling(p.x, p.z, p.y + 0.5f) - p.y < 5.0f) {
                        if (!low) std::printf("     low: %s at %.0f %.0f, %.2f m\n", net.streetName(li), p.x, p.z,
                                              D.ceiling(p.x, p.z, p.y + 0.5f) - p.y);
                        ++low;
                    }
                    // Nothing stands where a car goes.
                    city.solidsNear(p, 4.0f, close);
                    for (const NewYork::Solid& b : close) {
                        if (b.rail) continue;
                        if (b.center.y - b.half.y > p.y + 2.2f || b.center.y + b.half.y < p.y + 0.25f) continue;
                        const Vec3 rel = b.center - p;
                        const float ex = std::fabs(side.x) * 1.15f + std::fabs(dir.x) * 0.5f;
                        const float ez = std::fabs(side.z) * 1.15f + std::fabs(dir.z) * 0.5f;
                        if (std::fabs(rel.x) < b.half.x + ex && std::fabs(rel.z) < b.half.z + ez) {
                            if (shown++ < 6)
                                std::printf("     in the way: %s lane %d at %.0f %.1f %.0f (box %.1f %.1f %.1f half %.1f %.1f %.1f)\n",
                                            net.streetName(li), i, p.x, p.y, p.z, b.center.x, b.center.y, b.center.z, b.half.x, b.half.y, b.half.z);
                            ++blocked;
                            break;
                        }
                    }
                }
            }
    std::printf("     surface against lane: %.3f m; steepest %.1f %%, east of the rock %.1f %%; %d columns, %d rails, %d solids\n",
                worst, steep * 100.0f, over * 100.0f, (int)D.bents().size(), (int)D.rails().size(), (int)D.solids().size());
    check(hole == 0, "there is road under every lane, a car's width of it");
    check(worst < 0.06f, "... at the height the lane says");
    check(steep < 0.085f, "no ramp is steeper than 8.5 %");
    check(over < 0.07f, "... and none to the second borough steeper than 7 %");
    check(low == 0, "at least 5 m clear under every deck");
    check(blocked == 0, "no lane, up or down, has anything standing in it");

    // Three roads one above another, and each body gets its own.
    GroundProbe probe;
    probe.decks = &D;
    probe.refY = 0.5f;
    const float a = probe.height(705, 240);
    probe.refY = 7.4f;
    const float b = probe.height(705, 240);
    probe.refY = 15.4f;
    const float c = probe.height(705, 240);
    std::printf("     where the crosstown passes over the drive: %.2f, %.2f, %.2f\n", a, b, c);
    check(a == 0.0f && b > 6.5f && b < 7.5f && c > 14.0f, "one place, three levels, three answers");

    // A car leant against the parapet all the way along: held, and smoothly.
    float jump = 0.0f, out = 0.0f;
    for (int li = 0; li < net.linkCount(); ++li) {
        const RoadLink& L = net.link(li);
        if (!L.fast()) continue;
        for (int d = 0; d < 2; ++d) {
            if (!L.lanes[d]) continue;
            const LaneRef r{ li, d, L.lanes[d] - 1 };
            float last = -1.0f;
            for (float s = 0; s < net.laneLength(r); s += 0.4f) {
                const Vec3 dir = net.laneDirAt(r, s), side = net.laneRightAt(r, s);
                Vec3 p = net.lanePoint(r, s) + side * 1.0f;
                if (p.y < 0.6f) { last = -1; continue; }
                Decks::Contact t;
                const float yaw = std::atan2(dir.x, dir.z);
                const float push = D.hold(p, yaw, 0.95f, 2.2f, p.y + 0.15f, t) ? -dot(t.push, side) : 0.0f;
                if (last >= 0) jump = std::max(jump, std::fabs(push - last));
                last = push;
                // Shoved half out over the edge it has to come back in.
                Vec3 q = p + side * 0.6f;
                for (int k = 0; k < 4 && D.hold(q, yaw, 0.95f, 2.2f, p.y + 0.15f, t); ++k) q += t.push;
                DeckHit h;
                if (!D.below(q.x, q.z, p.y + 0.6f, h)) out += 1.0f;
            }
        }
    }
    std::printf("     along the parapets the push changes by at most %.3f m in 0.4 m\n", jump);
    check(jump < 0.35f, "a car scraping along a parapet meets no corner");
    check(out == 0.0f, "... and cannot be pushed through it");
}

struct Run { int crashes = 0, exits = 0, enters = 0, still = 0; float kmh = 0, streetKmh = 0, carSeconds = 0; };

static Run drive(uint32_t seed, float seconds) {
    RoadNet net;
    NewYork::layRoads(net);
    WalkNet walk;
    walk.build(net);
    Traffic t;
    t.init(&net, seed);
    t.setCrossings(&walk.crossings());
    const NewYorkSettings s;
    t.cfg.maxCars = s.traffic;
    t.cfg.spawnMin = s.trafficMin; t.cfg.spawnMax = s.trafficMax;
    t.cfg.despawn = s.trafficDrop; t.cfg.behind = s.trafficMax + 20.0f; t.cfg.popDist = 220.0f;
    const Vec3 views[4] = { Vec3(700, 8, -160), Vec3(60, 8, 240), Vec3(690, 8, 200), Vec3(700, 8, 420) };
    // Seeds from 100 up: the bridge's second reach and the borough behind it.
    const Vec3 kings[4] = { Vec3(1800, 14, 240), Vec3(2100, 5, 240), Vec3(2372, 2, -100), Vec3(2300, 2, 400) };
    const Vec3 eye = seed >= 100 ? kings[seed % 4] : views[seed % 4];
    t.prime(eye);
    Run r;
    std::vector<int> cls;
    float fastV = 0, fastN = 0, slowV = 0, slowN = 0;
    const float dt = 1.0f / 30.0f;
    for (float time = 0; time < seconds; time += dt) {
        const int before = t.count();
        std::vector<int> was((size_t)before);
        std::vector<Vec3> at((size_t)before);
        for (int i = 0; i < before; ++i) { was[(size_t)i] = (int)net.link(t.car(i).lane.link).cls; at[(size_t)i] = t.car(i).pos; }
        const float a = 0.05f * time;
        t.update(dt, eye, Vec3(std::sin(a), 0, std::cos(a)));
        for (const TrafficImpact& im : t.impacts()) if (!im.soft && im.speed > 2.0f) {
            ++r.crashes;
            if (g_where)
                std::printf("     crash %.0f %.1f %.0f  t %.0f  %s %.1f m/s\n", im.point.x, im.point.y, im.point.z, time,
                            net.streetName(t.car(im.car).lane.link), im.speed);
        }
        for (int i = 0; i < t.count(); ++i) {
            const TrafficCar& c = t.car(i);
            const RoadClass k = net.link(c.lane.link).cls;
            if (time > 20.0f) {
                if (k == RoadClass::Highway) { fastV += c.speed; fastN += 1; }
                else if (k == RoadClass::Street || k == RoadClass::Avenue) { slowV += c.speed; slowN += 1; }
            }
            r.carSeconds += dt;
            if (i < before && length(at[(size_t)i] - c.pos) < 3.0f) {
                if (was[(size_t)i] == (int)RoadClass::Highway && k == RoadClass::Ramp) ++r.exits;
                if (was[(size_t)i] == (int)RoadClass::Ramp && k == RoadClass::Highway) ++r.enters;
            }
        }
    }
    r.kmh = fastN > 0 ? 3.6f * fastV / fastN : 0;
    r.streetKmh = slowN > 0 ? 3.6f * slowV / slowN : 0;
    for (int i = 0; i < t.count(); ++i) r.still += t.car(i).speed < 0.3f;
    std::printf("     seed %-4u  %5.0f car-seconds  crashes %d  on %d  off %d  highway %.0f km/h  street %.0f km/h  still %d of %d\n",
                seed, r.carSeconds, r.crashes, r.enters, r.exits, r.kmh, r.streetKmh, r.still, t.count());
    return r;
}

int main(int argc, char** argv) {
    if (argc > 4) g_where = true;
    if (argc > 1 && !std::strcmp(argv[1], "traffic")) {
        const int n = argc > 2 ? std::atoi(argv[2]) : 4, first = argc > 3 ? std::atoi(argv[3]) : 1;
        Run sum;
        int bad = 0;
        for (int i = 0; i < n; ++i) {
            const Run r = drive((uint32_t)(first + i), 180.0f);
            sum.crashes += r.crashes; sum.exits += r.exits; sum.enters += r.enters;
            sum.carSeconds += r.carSeconds; sum.kmh += r.kmh / (float)n; sum.streetKmh += r.streetKmh / (float)n;
            bad += r.crashes > 0;
        }
        std::printf("  %d runs: %d crashes in %d of them, %.0f car-seconds; highway %.0f km/h, streets %.0f km/h\n",
                    n, sum.crashes, bad, sum.carSeconds, sum.kmh, sum.streetKmh);
        check(sum.kmh > (first >= 100 ? 52.0f : 60.0f), "traffic does highway speed on the highway");
        check(sum.exits > 5 * n && sum.enters > 5 * n, "it gets on and off");
        check((float)sum.crashes < sum.carSeconds / 6000.0f, "and hardly ever hits anything");
        std::printf("%d of %d failed\n", g_fail, g_run);
        return g_fail ? 1 : 0;
    }
    RoadNet net;
    NewYork::layRoads(net);
    NewYork city;
    city.build(net);
    size_t boxes = 0, houses = 0, trees = 0, fixtures = 0;
    for (const NyBlock& b : city.blocks()) { boxes += b.boxes.size(); houses += b.facades.size(); trees += b.trees.size(); fixtures += b.fixtures.size(); }
    std::printf("%d blocks, %d facades, %d boxes, %d trees, %d fixtures, %d lamps\n", (int)city.blocks().size(), (int)houses,
                (int)boxes, (int)trees, (int)fixtures, (int)city.lamps().size());
    layout(net);
    decks(net, city);
    std::printf("%d of %d failed\n", g_fail, g_run);
    return g_fail ? 1 : 0;
}
