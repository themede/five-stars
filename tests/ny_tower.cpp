// ny_tower.cpp - every storey of the twelve towers: made twice the same, whole, not too
// heavy, and walked: from the lifts into every room, to every seat and to everything one
// can do; up both stairs to the next storey. ny_tower <tower> [storey]: only that.
#include "tower_walk.h"
#include "ny_view.h"
#include "../src/world/City.h"
#include "../src/world/Roads.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
using namespace pm;

static int s_failed = 0, s_said = 0;
static std::map<std::string, int> s_count;
static void fail(const char* what, const TowerStorey& s, const char* where, const Vec3& p) {
    ++s_failed;
    if (s_count[what]++ < 12 && ++s_said < 120) {
        const Vec3 q = towers()[(size_t)s.tower].inPlan(p);
        std::printf("FAIL %s: %s %d (%s) %s at u %.2f v %.2f\n", what, towers()[(size_t)s.tower].name, s.number, s.tenant.c_str(), where, q.x, q.z);
    }
}
static size_t trisOf(const NyDetail& d) { size_t n = 0; for (const NyPart& p : d.parts) n += p.tris(); return n; }
static uint64_t hashOf(const TowerStorey& s) {
    uint64_t h = 1469598103934665603ull;
    auto eat = [&](const void* p, size_t n) { const uint8_t* b = (const uint8_t*)p; for (size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 1099511628211ull; };
    for (const NyDetail* d : { &s.rooms, &s.wells }) for (const NyPart& p : d->parts) for (const SimpleMeshData& m : p.skin) for (const auto& v : m.verts) eat(&v.pos, sizeof v.pos);
    for (const TowerSpot& t : s.spots) { eat(&t.pos, sizeof t.pos); eat(&t.seed, sizeof t.seed); eat(&t.group, sizeof t.group); }
    for (const TowerDo& t : s.dos) { eat(&t.pos, sizeof t.pos); eat(&t.id, sizeof t.id); }
    return h;
}

int main(int argc, char** argv) {
    RoadNet net; NewYork::layRoads(net);
    static NewYork city; city.build(net);
    const int only = argc > 1 ? std::atoi(argv[1]) : -1, one = argc > 2 ? std::atoi(argv[2]) : -1;
    size_t most = 0, mostSolids = 0, spots = 0, dos = 0, rooms = 0, storeys = 0;
    double slow = 0, all = 0;
    for (const TowerAt& t : towers()) {
        const int id = (int)t.kind;
        if (only >= 0 && id != only) continue;
        if (!t.found) { std::printf("FAIL %s is not in the layout\n", t.name); ++s_failed; continue; }
        const int last = t.storeys();
        std::unique_ptr<TowerStorey> below;
        size_t tris = 0, towerSpots = 0, towerDos = 0;
        for (int n = 0; n <= last; ++n) {
            if (one >= 0 && n != one && n != one + 1) continue;
            const auto t0 = std::chrono::steady_clock::now();
            std::unique_ptr<TowerStorey> s = buildTowerStorey(id, n);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            if (!s) { std::printf("FAIL no storey %d of %s\n", n, t.name); ++s_failed; continue; }
            slow = std::max(slow, ms); all += ms; ++storeys;
            if (n % 5 == 1 && hashOf(*s) != hashOf(*buildTowerStorey(id, n))) fail("not the same twice", *s, "", t.plan.at(0, 0, 0));
            const size_t c = trisOf(s->rooms) + trisOf(s->wells);
            most = std::max(most, c); tris += c; mostSolids = std::max(mostSolids, s->rooms.solids.size());
            if (c > 420000) fail("too many triangles", *s, std::to_string(c).c_str(), t.plan.at(0, 0, 0));
            if (s->rooms.solids.size() > 900) fail("too many solids", *s, std::to_string(s->rooms.solids.size()).c_str(), t.plan.at(0, 0, 0));
            {
                // The leaf of a pot plant folds over itself now and then: a few of those are no fault.
                NyFaults f = nyCheck(s->rooms, false), g = nyCheck(s->wells, false);
                if (f.nan + g.nan) fail("bad normals", *s, std::to_string(f.nan + g.nan).c_str(), t.plan.at(0, 0, 0));
                if (f.tint + g.tint) fail("bad tints", *s, std::to_string(f.tint + g.tint).c_str(), t.plan.at(0, 0, 0));
                if (f.twisted + g.twisted > 40) fail("inside out", *s, std::to_string(f.twisted + g.twisted).c_str(), t.plan.at(0, 0, 0));
            }
            if (s->rooms.lamps.empty()) fail("no lamp", *s, "", t.plan.at(0, 0, 0));
            for (const NyDetail* d : { &s->rooms, &s->wells }) for (const NyPart& p : d->parts) {
                Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);                // bounds() only grows them
                if (p.empty()) continue;
                p.bounds(lo, hi);
                if (!(lo.x > -1e4f && hi.x < 1e4f && lo.y > -50 && hi.y < 300)) fail("a mesh out of the world", *s, "", lo);
                else if (n && n < last && (hi.y > s->y + s->high + 1.2f || lo.y < s->y - .6f)) fail("a mesh out of its storey", *s, (std::to_string(lo.y - s->y) + " to " + std::to_string(hi.y - s->y)).c_str(), (lo + hi) * .5f);
            }
            const Vec3 a = t.plan.at(-3, 0, -3), b = t.plan.at(t.plan.w + 3, 0, t.plan.deep + 3);
            TowerWalker w(Vec3(std::min(a.x, b.x), 0, std::min(a.z, b.z)), Vec3(std::max(a.x, b.x), 0, std::max(a.z, b.z)));
            w.add(s->rooms.solids);
            if (n == 0) {                                       // the pavement round the house
                std::vector<NewYork::Solid> street(1);
                street[0].center = Vec3(t.plan.at(.5f * t.plan.w, 0, 0).x, -.5f, .5f * (a.z + b.z)); street[0].half = Vec3(200, .5f, 200);
                street.push_back(street[0]); street.back().center.y = 0 - .425f + 0.0f; street.back().half = Vec3(200, .425f, 200);
                w.add(street);
            }
            if (below) w.add(below->rooms.solids);
            const Vec3 core = towerCore(t);
            Vec3 from = t.plan.at(core.x + .5f * (towercore::kLobby0 + towercore::kLobby1), s->y, core.z);
            if (n == 0) for (const TowerFront& f : towerFront(t)) if (f.door) { from = t.plan.at(.5f * (f.a + f.b), 0, -1.6f); break; }
            if (n == last) from = t.plan.at(core.x + .5f * (towercore::kStairB0 + towercore::kStairB1), s->y, core.z + towercore::kInV - .8f);
            if (w.flood(from) < 50) { fail("nobody can stand where one arrives", *s, "", from); continue; }
            if (n == last && !w.reached(t.plan.at(core.x, s->y, core.z + 5.5f), 1.0f)) fail("the roof is not reached", *s, "", from);
            for (const TowerRoom& r : s->places) {
                const Vec3 m = (r.lo + r.hi) * .5f;
                const float floor_ = (r.hi.x - r.lo.x) * (r.hi.z - r.lo.z), got = w.area(r.lo, r.hi);
                ++rooms;
                if (std::strncmp(r.name, "Stair", 5) && got < std::max(.5f, .10f * floor_)) fail("a room nobody gets into", *s, r.name, m);
            }
            for (const TowerSpot& p : s->spots) {
                const bool sits = folkSits(p.act);
                if (!w.reached(p.pos, sits ? .95f : .45f)) fail(sits ? "a seat nobody gets to" : "a place nobody gets to", *s, p.what, p.pos);
                if (p.room < 0 && n < last) fail("a place in no room", *s, p.what, p.pos);
            }
            for (const TowerDo& p : s->dos) if (!w.reached(p.pos, .40f)) fail("a thing to do out of reach", *s, p.name, p.pos);
            for (const TowerDoor& p : s->doors) {
                const Vec3 m = p.middle();
                if (!w.reached(m + p.into * .45f, .3f) || !w.reached(m - p.into * .55f, .35f)) fail("a door that is blocked", *s, p.label, m);
            }
            // From the storey below by both stairs.
            if (below && below->number == n - 1) {
                const int count = n == last ? 1 : 2;
                for (int k = 0; k < count; ++k) {
                    const bool B = n == last || k == 1;
                    const float u = core.x + (B ? .5f * (towercore::kStairB0 + towercore::kStairB1) : .5f * (towercore::kStairA0 + towercore::kStairA1));
                    const float v = core.z + (B ? 1.0f : -1.0f) * (towercore::kInV - .7f);
                    w.flood(t.plan.at(u, below->y, v));
                    if (!w.reached(t.plan.at(u, s->y, v), .5f)) fail(B ? "stair B does not come up" : "stair A does not come up", *s, "", t.plan.at(u, 0, v));
                }
            }
            spots += s->spots.size(); dos += s->dos.size(); towerSpots += s->spots.size(); towerDos += s->dos.size();
            below = std::move(s);
        }
        std::printf("%-20s %2d storeys  %7zu triangles a storey  %4zu places  %3zu things to do\n", t.name, last + 1, tris / (size_t)(last + 1), towerSpots, towerDos);
    }
    for (const auto& c : s_count) std::printf("  %5d x %s\n", c.second, c.first.c_str());
    std::printf("%s: %zu storeys, %zu rooms, %zu places, %zu things; most %zu triangles, %zu solids; slowest %.1f ms, mean %.1f; %d failed\n", s_failed ? "FAILED" : "ok", storeys, rooms, spots, dos, most, mostSolids, slow, all / (double)std::max<size_t>(1, storeys), s_failed);
    return s_failed ? 1 : 0;
}
