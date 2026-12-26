// The five lines and thirty stations: can one get from every street stair to every
// door and back, do the trains keep to their tracks and to their own times, is the
// moving stair where it says it is.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
#include "../src/world/NyUnder.h"
#include "../src/world/NyUnderWays.h"
#include "../src/world/NySubwayKit.h"
#include "../src/world/Roads.h"
using namespace pm;
static int g_bad = 0, g_all = 0;
#define CHECK(x, ...) do { ++g_all; if (!(x)) { ++g_bad; std::printf("FAIL %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static bool inside(const NewYork::Solid& s, const Vec3& p, float r) {
    return std::fabs(p.x - s.center.x) < s.half.x + r && std::fabs(p.y - s.center.y) < s.half.y + r && std::fabs(p.z - s.center.z) < s.half.z + r;
}

int main(int argc, char**) {
    static RoadNet net; static NewYork city;
    NewYork::layRoads(net); city.build(net);
    NyDetail d; buildNySubway(city, net, d);
    using namespace nysub;
    size_t verts = 0;
    for (const NyPart& p : d.parts) { for (const auto& s : p.skin) verts += s.verts.size(); verts += p.glow.verts.size(); }
    std::printf("parts %zu, vertices %.2f M, solids %zu, lamps %zu, rooms %zu\n", d.parts.size(), verts * 1e-6, d.solids.size(), d.lamps.size(), d.rooms.size());

    // ---- nothing of one line in the way of another: no solid where a train goes --------
    std::vector<int> blocks((size_t)trainCount(), 0);
    {
        std::vector<const NewYork::Solid*> low;
        for (const auto& s : d.solids) if (s.center.y < -1.0f) low.push_back(&s);
        for (int t = 0; t < trainCount(); ++t) {
            const Service& S = services()[(size_t)serviceOf(t)];
            if (t != S.first && t != S.first + 1) continue;          // the two that cross at different ends
            const double whole = cycleOf(serviceOf(t));
            for (double u = 0; u < whole; u += 1.1) {
                const Car c = car(u, t, 1);
                for (float z : { -6.0f, 0.0f, 6.0f }) for (float x : { -1.2f, 0.0f, 1.2f }) for (float y : { 0.4f, 2.0f }) {
                    const Vec3 p = nysub::inside(c, x, y, z);
                    for (const auto* s : low) if (std::fabs(s->center.z - p.z) < s->half.z + 0.1f && inside(*s, p, 0.0f)) {
                        if (!blocks[(size_t)t]++) std::printf("FAIL train %d of %s at %.1f %.1f %.1f in a solid %.2f %.2f %.2f half %.2f %.2f %.2f\n", t, S.name, p.x, p.y, p.z, s->center.x, s->center.y, s->center.z, s->half.x, s->half.y, s->half.z);
                    }
                }
            }
            CHECK(blocks[(size_t)t] == 0, "train %d touches %d times", t, blocks[(size_t)t]);
        }
    }
    // ---- two trains never in one place; they do not jump ---------------------------------
    for (int a = 0; a < trainCount(); ++a) {
        const double whole = cycleOf(serviceOf(a));
        Vec3 last;
        float jump = 0, least = 1e9f;
        for (double u = 0; u < std::min(whole, 700.0); u += 0.5) {
            const Car c = car(u, a, 0);
            if (u > 0) jump = std::max(jump, length(c.pos - last));
            last = c.pos;
            if (std::fmod(u, 2.0) > 0.1) continue;
            const int L = services()[(size_t)serviceOf(a)].line;
            const Way lw = wayOf(L);
            auto off = [&](const Vec3& p) { const Vec3 e = p - lw.o; return dot(e, lw.across()) - middle(L, dot(e, lw.along())); };        // from the middle of the tunnel: it bends
            const Car m = car(u, a, carsOf(a) / 2);
            for (int b = a + 1; b < trainCount(); ++b) {
                if (services()[(size_t)serviceOf(b)].line != L) continue;
                const Car q = car(u, b, carsOf(b) / 2);
                const float along = std::fabs(dot(q.pos - m.pos, lw.along())), across = std::fabs(off(q.pos) - off(m.pos));
                const float gap = along - 0.5f * kCarPitch * (float)(carsOf(a) + carsOf(b));
                if (gap > 5.0f) { if (across < 2.5f) least = std::min(least, gap); continue; }
                // Side by side somewhere: then car by car, for the tracks draw together at the ends.
                for (int i = 0; i < carsOf(a); ++i) for (int j = 0; j < carsOf(b); ++j) {
                    const Vec3 x = car(u, a, i).pos, y = car(u, b, j).pos;
                    if (std::fabs(dot(x - y, lw.along())) < kCarPitch && std::fabs(off(x) - off(y)) < 2.75f) least = std::min(least, -1.0f);
                }
            }
        }
        CHECK(jump < 11.0f, "train %d jumps %.1f m in half a second", a, jump);
        CHECK(least > 5.0f, "train %d comes within %.1f m of another", a, least);
    }
    // ---- every way -------------------------------------------------------------------------
    std::set<int> roots;
    for (int i = 0; i < stationCount(); ++i) roots.insert(UnderWays::root(i));
    double slowest = 0;
    size_t reached = 0;
    for (int r : roots) {
        const auto t0 = std::chrono::steady_clock::now();
        const auto w = UnderWays::build(r, d.solids);
        slowest = std::max(slowest, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
        const std::string name = stationAt(r).name;
        int streets = 0;
        for (const UnderLink& l : w->links) {
            CHECK(l.cellFoot >= 0 && (l.cellTop >= 0 || l.kind == UnderLink::Street), "%s: a stair (kind %d, station %d) ends in no floor: top %.1f %.1f %.1f %d foot %.1f %.1f %.1f %d", name.c_str(), l.kind, l.station, l.top.x, l.top.y, l.top.z, l.cellTop, l.foot.x, l.foot.y, l.foot.z, l.cellFoot);
            streets += l.kind == UnderLink::Street;
        }
        if (!stationAt(r).stops()) continue;
        CHECK(streets > 0, "%s has no way in", name.c_str());
        for (const UnderLink& l : w->links) {
            if (l.kind != UnderLink::Street || l.cellFoot < 0) continue;
            for (const UnderEdge& e : w->edges) for (int k = 0; k < e.goals; ++k) {
                const bool ok = w->left(e.firstGoal + k, l.cellFoot) < 65535;
                CHECK(ok, "%s: from street stair %d no way to %s (station %d) side %d, car %d", name.c_str(), l.stair, stationAt(e.station).name, e.station, e.side, k);
                reached += ok;
            }
        }
        // ... and out again, on foot, by the headings alone.
        for (const UnderEdge& e : w->edges) for (int k : { 0, e.goals - 1 }) {
            const Way lw = wayOf(stationAt(e.station).line);
            Vec3 p = lw.p(e.a + (float)e.side * 1.6f, stationAt(e.station).platformY(), lerpf(e.s0, e.s1, ((float)k + 0.5f) / (float)e.goals));
            const int goal = 0;
            bool out = false;
            float walked = 0;
            for (int n = 0; n < 6000 && !out; ++n) {
                int link;
                const Vec3 h = w->heading(goal, p, link);
                if (link >= 0) { const UnderLink& l = w->links[(size_t)link]; p = l.goes > 0 || (l.goes == 0 && w->left(goal, l.cellTop) < w->left(goal, l.cellFoot)) ? l.top : l.foot; walked += l.length(); continue; }
                if (w->left(goal, w->cellAt(p, 1.2f)) < 12) { out = true; break; }
                if (lengthSq(h) < 0.5f) break;
                p += h * 0.12f; walked += 0.12f;
            }
            CHECK(out, "%s: lost on the way out from station %d side %d car %d at %.1f %.1f %.1f after %.0f m", name.c_str(), e.station, e.side, k, p.x, p.y, p.z, walked);
        }
    }
    std::printf("ways: %zu pairs of stair and door, slowest station %.0f ms\n", reached, slowest * 1000);
    // ---- what the boards will say -------------------------------------------------------------
    for (int i = 0; i < stationCount(); ++i) {
        if (!stationAt(i).stops()) continue;
        for (double now : { 0.0, 333.0, 4321.0 }) {
            const auto v = arrivals(now, i, 1200.0);
            CHECK(!v.empty(), "no train ever comes to %d", i);
            for (size_t n = 0; n < v.size() && n < 4; ++n) {
                const Car c = car(std::max(v[n].at + 3.0, now + 0.01), v[n].train, 2);
                if (v[n].leaves < now + 4) continue;
                CHECK(c.station == i && c.door > 0.5f, "station %d: train %d was to be there and is not (%d, door %.1f)", i, v[n].train, c.station, c.door);
                CHECK(c.side == v[n].side, "station %d train %d: doors on the other side", i, v[n].train);
                CHECK(lastStation(v[n].leaves - 2.0, v[n].train) == v[n].bound, "station %d train %d bound for %d, not %d", i, v[n].train, lastStation(v[n].leaves - 2.0, v[n].train), v[n].bound);
            }
        }
    }
    // ---- a hold: nobody jumps, everybody is late by as much ------------------------------------
    setHolds(2, { { 200.0, 90.0 } });
    float most = 0;
    for (double u = 150; u < 400; u += 0.05) most = std::max(most, length(car(u + 0.05, 7, 0).pos - car(u, 7, 0).pos));
    CHECK(most < 0.05f * 14.0f, "a held train moves %.2f m in a twentieth", most);
    CHECK(held(240.0, 2) && !held(350.0, 2), "held at the wrong time");
    CHECK(length(car(250.0, 7, 0).pos - car(270.0, 7, 0).pos) < 0.01f, "a held train creeps");
    setHolds(2, {});
    // ---- moving stairs ---------------------------------------------------------------------------
    int lanes = 0;
    for (int i = 0; i < stationCount(); ++i) {
        const Shaft q = shaftOf(i);
        if (!q.any) continue;
        const Way w = wayOf(stationAt(i).line);
        int up = 0, down = 0;
        for (int lane : { 0, 1 }) {
            const float s = 0.5f * (q.top + q.foot);
            Vec3 p = w.p(q.mid + (lane ? kLaneMid : -kLaneMid), 0.5f * (q.yTop + q.yBot), s), v;
            CHECK(carriedBy(p, 5.0, v), "station %d lane %d does not carry", i, lane);
            CHECK((v.y > 0) == (laneGoes(i, lane, 5.0) > 0), "station %d lane %d the wrong way", i, lane);
            (v.y > 0 ? up : down)++; ++lanes;
        }
        CHECK(up == 1 && down == 1, "station %d: %d up %d down", i, up, down);
        Vec3 v;
        CHECK(!carriedBy(w.p(q.mid, 0.5f * (q.yTop + q.yBot), 0.5f * (q.top + q.foot)), 5.0, v), "the fixed stair moves");
    }
    CHECK(lanes == 26, "%d lanes", lanes);
    (void)argc;
    std::printf("%s %d of %d\n", g_bad ? "FAILED" : "ok", g_bad, g_all);
    return g_bad != 0;
}
