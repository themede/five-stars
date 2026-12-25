// folk_streets.cpp - the crowd on the pavements: is it a crowd, does everybody stand
// where a person could, do they keep off the asphalt and to the lights, what does it cost?
//   bash build_ny/part.sh folk_streets $(bash build_ny/folk_list.sh)
#include "folk_city.h"
#include "../src/game/Folk.h"
#include "../src/world/Sidewalks.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
static std::string fmt(const char* f, double a, double b = 0, double c = 0) { char t[160]; std::snprintf(t, sizeof(t), f, a, b, c); return t; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int main() {
    RoadNet roads; NewYork city; NyDetail detail; StandTops tops; WalkNet walk;
    NewYork::layRoads(roads);
    city.build(roads);
    buildNyParts(city, roads, detail);
    city.addSolids(detail.solids);
    city.addUnder(detail.cuts, detail.vaults);
    city.standTops(tops);
    walk.build(roads);
    HumanRig rig;
    rig.build();
    auto folk = std::make_unique<Folk>();
    folk->reach = 125.0f; folk->farOff = 85.0f; folk->cap = 320;
    const double t0 = now();
    folk->surveyStreets(city, tops, walk, roads);
    const double survey = now() - t0;
    folk->init(rig);
    auto props = folk->makeProps();
    const FolkPlan& plan = folk->plan();
    int gates = 0;
    for (const FolkPath& p : plan.paths) gates += (int)p.way.gates.size();
    std::printf("%d ways, %d places, %d crossings used of %d, found in %.2f s\n", (int)plan.paths.size(), (int)plan.spots.size(), gates, walk.crossingCount(), survey);
    check(survey < 2.0, "the pavements are read quickly", fmt("%.2f s", survey));
    check(gates > 100, "people cross the streets", fmt("%.0f crossings on their ways", gates));

    struct Place { const char* name; Vec3 at; };
    const Place kPlaces[] = {
        { "midtown", { -68, 1.7f, 40 } }, { "terminal", { -68, 1.7f, 320 } }, { "third avenue", { 192, 1.7f, -200 } }, { "by the park", { -338, 1.7f, 480 } },
        { "downtown", { -68, 1.7f, -700 } }, { "west side", { -592, 1.7f, 120 } }, { "a side street", { 60, 1.7f, 86 } }, { "Kings", { 2100, 1.7f, 0 } } };
    std::map<std::string, int> bad;
    double cost = 0; int frames = 0, seen = 0, inSolid = 0, onRoad = 0, jumps = 0, close = 0, red = 0, crossed = 0, stuck = 0, moving = 0, walkers = 0;
    float worst = 0.0f;
    int least = 9999, leastNight = 9999, mostNight = 0;
    struct Last { Vec3 p; int frame = -9; };
    std::map<uint32_t, Last> was;
    std::map<std::string, int> road;
    std::vector<NewYork::Solid> near_;
    for (const Place& pl : kPlaces)
        for (float hour : { 8.5f, 13.0f, 20.0f, 3.5f }) {
            FolkFeed f;
            f.eye = pl.at; f.player = pl.at - Vec3(0, 1.7f, 0); f.hour = hour; f.seconds = 1000.0 * hour + pl.at.x; f.fwd = Vec3(0, 0, 1);
            f.afoot = true;
            folk->refill();
            was.clear();
            const float dt = 1.0f / 30.0f;
            const int n = 30 * 12;
            for (int i = 0; i < n; ++i) {
                f.seconds += dt;
                roads.updateSignals(dt); walk.decay(dt);
                const double a = now();
                folk->update(f, dt);
                if (i > 5) { cost += now() - a; ++frames; }
                for (const auto& o : folk->people()) {
                    const Folk::Person& p = *o;
                    if (p.walks) {
                        const FolkWay& way = plan.paths[(size_t)p.path].way;
                        bool over = false;
                        for (const FolkWay::Gate& g : way.gates) over |= p.s > g.a && p.s < g.b;
                        const auto w = was.find(p.key * 1024u + (p.life & 1023u));
                        if (w != was.end() && w->second.frame == i - 1) {
                            const float d = lengthXZ(p.pos - w->second.p);
                            worst = std::max(worst, d / dt);
                            if (d > 2.6f * dt) ++jumps;
                        }
                        was[p.key * 1024u + (p.life & 1023u)] = { p.pos, i };
                        if (i % 15 == 0) {
                            ++walkers; if (p.speed > 0.2f) ++moving;
                            if (p.stuck > 2.0f) ++stuck;
                            bool paved = false;
                            for (const auto* all : { &city.blocks(), &city.kings() })
                                for (const NyBlock& b : *all) paved |= p.pos.x > b.px0 - 0.1f && p.pos.x < b.px1 + 0.1f && p.pos.z > b.pz0 - 0.1f && p.pos.z < b.pz1 + 0.1f;
                            if (!over && !paved) { ++onRoad; ++road[fmt("%.0f, %.0f", 8 * std::floor(p.pos.x / 8), 8 * std::floor(p.pos.z / 8))]; }
                            if (over) ++crossed;
                            if (over) for (const FolkWay::Gate& g : way.gates) if (p.s > g.a && p.s < g.b && roads.light(walk.crossing(g.crossing).node, walk.crossing(g.crossing).link) == Light::Green) ++red;
                        }
                    }
                    if (i % 60 == 30) {
                        ++seen;
                        city.solidsNear(p.pos, 1.0f, near_);
                        for (const NewYork::Solid& s : near_)
                            if (s.center.y - s.half.y < 1.65f && s.center.y + s.half.y > 0.45f && std::fabs(p.pos.x - s.center.x) < s.half.x + 0.08f && std::fabs(p.pos.z - s.center.z) < s.half.z + 0.08f) {
                                ++inSolid; char t[90]; std::snprintf(t, sizeof(t), "%s solid %.1f %.1f %.1f", p.walks ? "walks" : "stands", s.half.x * 2, s.half.y * 2, s.half.z * 2); ++bad[t]; break;
                            }
                        for (const auto& q : folk->people()) if (q.get() < o.get() && lengthXZ(q->pos - p.pos) < 0.30f) ++close;
                    }
                }
            }
            std::printf("  %-14s %4.1f h: %3d people\n", pl.name, hour, folk->count());
            const bool kings = pl.at.x > 1900.0f;
            if (hour > 5.0f && !kings) least = std::min(least, folk->count());
            if (hour < 5.0f) { leastNight = std::min(leastNight, folk->count()); mostNight = std::max(mostNight, folk->count()); }
        }
    for (auto& b : bad) if (b.second > 3) std::printf("    %5d  %s\n", b.second, b.first.c_str());
    for (auto& b : road) if (b.second > 40) std::printf("    %5d on the road at %s\n", b.second, b.first.c_str());
    float kx0 = 1e9f, kx1 = -1e9f; int kb = 0;
    for (const NyBlock& b : city.kings()) if (b.px0 > 1500) { ++kb; kx0 = std::min(kx0, b.pz0); kx1 = std::max(kx1, b.pz1); if (kb < 4) std::printf("    block %.0f..%.0f %.0f..%.0f\n", b.px0, b.px1, b.pz0, b.pz1); }
    std::printf("    %d blocks over the river, z %.0f..%.0f\n", kb, kx0, kx1);
    check(least >= 110, "a crowd wherever one stands by day", fmt("fewest %.0f", least));
    check(leastNight > 0 && mostNight < 140, "few at half past three in the morning, but some", fmt("%.0f to %.0f", leastNight, mostNight));
    check(inSolid * 500 <= seen, "nobody inside anything solid", fmt("%.0f of %.0f", inSolid, seen));
    check(onRoad * 200 <= walkers, "nobody on the asphalt but on a crossing", fmt("%.0f of %.0f", onRoad, walkers));
    check(red * 20 <= crossed, "few are caught on a crossing by the green", fmt("%.0f of %.0f", red, crossed));
    check(jumps == 0, "nobody jumps", fmt("%.0f, fastest %.2f m/s", jumps, worst));
    check(close * 200 <= seen, "nobody inside anybody", fmt("%.0f of %.0f", close, seen));
    check(moving * 10 >= walkers * 6 && stuck * 50 <= walkers, "most of them get on", fmt("%.0f %% on the move, %.0f held up", 100.0 * moving / std::max(1, walkers), stuck));
    check(cost / frames < 0.0025, "it is cheap", fmt("%.2f ms a frame", 1000.0 * cost / frames));
    std::printf("folk_streets: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
