// The insides of the five landmarks: walked by a body from the pavement into every
// room and out again, lifts included; then pictures from eye height.
//   bash build_ny/part.sh ny_halls_a src/world/NyLandmarksA*.cpp src/world/NyHallsA*.cpp
//   build_ny/ny_halls_a.exe terminal            only that building
//   build_ny/ny_halls_a.exe terminal hall       one of its pictures; "-" for none
#include "ny_walk.h"
#include "../src/world/NyHallsA.h"
#include "../src/world/NyLandmarksA.h"
#include "../src/world/NyLandmarksAKit.h"
#include "../src/world/Roads.h"
#include <cstring>
#include <map>
#include <string>
using namespace pm;

namespace {
// A room is proved by its spot, which has to be walked to; the picture is taken
// from eye height over it. Everything in the plan: u, y, v.
struct Spot { const char* name; Vec3 at, look; float fov = 75; };
struct Hall {
    const char* name;
    NySite site;
    nya::Plan::Side side;
    void (*build)(const NyBlock&, NyDetail&);
    void (*inside)(nya::Site&);
    std::vector<Spot> spots;
    std::vector<const char*> rooms;
};
const Hall kHalls[] = {
    { "terminal", NySite::Terminal, nya::Plan::West, nya::terminal, nya::terminalHalls, {
        { "hall", { 27.5f, 0, 25 }, { 30.25f, 11, 84 }, 80 }, { "back", { 30, 5.6f, 80 }, { 30, 8, 20 }, 80 }, { "gallery", { 7.5f, 5.6f, 40 }, { 6, 9, 84 }, 75 }, { "passage", { 8.2f, 0, 26 }, { 4.5f, 1.8f, 48 }, 75 },
        { "tickets", { 44, 0, 47 }, { 52, 2, 54 }, 75 }, { "shop", { 4.6f, 0, 34.6f }, { 3, 1.4f, 30 }, 85 }, { "stairs", { 24, 0, 62 }, { 14, 5, 80 }, 75 }, { "gates", { 24, 0, 87 }, { 50, 2.2f, 95 }, 80 }, { "waiting", { 12.4f, 0, 101.5f }, { 12.6f, 4, 139 }, 80 },
        { "platform", { 38.8f, 0, 101 }, { 31, 3, 140 }, 80 }, { "coach", { 31.3f, .05f, 123 }, { 31.4f, 1.3f, 108 }, 85 }, { "oyster", { 10, -5.2f, 52 }, { 30, -3.6f, 40 }, 80 }, { "oysterbar", { 27.5f, -5.2f, 50.4f }, { 24, -3.8f, 57 }, 80 }, { "down", { 4.2f, 0, 69.4f }, { 4.2f, -2, 60 }, 75 }, { "door", { 14.3f, 0, 9.5f }, { 25, 6, 40 }, 75 } },
      { "Harlan Terminal", "Gate concourse", "Waiting room", "Platforms", "Oyster Rooms", "Coach 4107", "BLOOMS" } },
    { "library", NySite::Library, nya::Plan::East, nya::library, nya::libraryHalls, {
        { "entry", { 31.5f, 3, 26 }, { 31.5f, 7.4f, 38 }, 85 }, { "treasures", { 22, 3, 40.4f }, { 36, 4, 51 }, 80 }, { "landing", { 21.8f, 8.1f, 37.2f }, { 34, 6.4f, 24 }, 80 }, { "cards", { 28, 8.1f, 40.4f }, { 42, 9.6f, 49 }, 80 },
        { "reading", { 30.5f, 8.1f, 54.4f }, { 32.5f, 13, 107 }, 80 }, { "loft", { 14.9f, 11.4f, 56 }, { 32, 10.5f, 90 }, 80 }, { "table", { 26, 8.1f, 69.2f }, { 18, 9.6f, 80 }, 75 }, { "maps", { 11.8f, 8.1f, 55 }, { 7, 9.6f, 70 }, 80 }, { "porch", { 31.5f, 3, 20.4f }, { 31.5f, 5.6f, 38 }, 80 } },
      { "Aldersey Library", "Treasures", "Catalogue room", "Reading room", "Map room" } },
    { "spire", NySite::SpireTower, nya::Plan::West, nya::spireTower, nya::spireHalls, {
        { "lobby", { 31.0f, 0, 5 }, { 31.6f, 7.0f, 34 }, 80 }, { "up", { 27.4f, 0, 27.5f }, { 33, 9, 4 }, 80 }, { "lifts", { 27, 0, 38 }, { 14, 2.4f, 52 }, 85 }, { "arcade", { 24, 0, 94.6f }, { 50, 1.6f, 92 }, 75 }, { "passage", { 31, 0, 88 }, { 32, 1.7f, 64 }, 75 }, { "lunch", { 36.6f, 0, 72.4f }, { 46, 1.3f, 76 }, 85 },
        { "lounge", { 25, 254, 57.4f }, { 33, 256, 66 }, 85 }, { "gifts", { 37.6f, 254, 71 }, { 30, 255.2f, 66 }, 85 }, { "deck", { 20.4f, 254, 52 }, { 24, 255.2f, 80 }, 80 }, { "view", { 36, 254, 50 }, { 22, 255.0f, 46 }, 80 }, { "door", { 31.5f, 0, -2.4f }, { 31.5f, 4, 30 }, 90 } },
      { "Vandermeer lobby", "Lift hall", "Vandermeer arcade", "Lunch room", "Observatory lounge" } },
    { "crown", NySite::CrownTower, nya::Plan::West, nya::crownTower, nya::crownHalls, {
        { "lobby", { 31.0f, 0, 4.4f }, { 31.6f, 5.4f, 24 }, 85 }, { "ceiling", { 31.5f, 0, 23.2f }, { 31.5f, 9, 4 }, 90 }, { "lifts", { 28, 0, 26.6f }, { 19, 1.9f, 42 }, 80 }, { "herons", { 31.5f, 0, 31 }, { 31.5f, 2.2f, 45 }, 75 },
        { "club", { 24, 163, 23 }, { 38, 165.4f, 40 }, 85 }, { "bar", { 26.4f, 163, 36.6f }, { 33, 164.8f, 29 }, 80 }, { "window", { 18.0f, 163.32f, 34.2f }, { 30, 165.6f, 44 }, 85 }, { "door", { 31.5f, 0, -2.4f }, { 31.5f, 3.4f, 20 }, 90 } },
      { "Castellane lobby", "Castellane lifts", "Cumulus Club" } },
    { "plaza", NySite::GlassPlaza, nya::Plan::East, nya::glassPlaza, nya::plazaHalls, {
        { "lobby", { 32.4f, .45f, 45.6f }, { 20, 2.6f, 54 }, 90 }, { "across", { 14.2f, .45f, 54.6f }, { 40, 2.4f, 47 }, 85 }, { "model", { 36.4f, .45f, 53.6f }, { 46, 1.2f, 50 }, 80 }, { "passage", { 30.2f, .45f, 57 }, { 30.2f, 2.0f, 72 }, 80 },
        { "show", { 24.6f, .45f, 67.3f }, { 32, 1.9f, 76 }, 90 }, { "end", { 43.3f, .45f, 67.2f }, { 34, 1.9f, 75 }, 85 }, { "birch", { 32.0f, 0, 83.0f }, { 24, 1.9f, 95 }, 90 }, { "bar", { 18.4f, 0, 95.6f }, { 9, 1.7f, 89.5f }, 80 }, { "tables", { 37.6f, 0, 96.4f }, { 52, 1.2f, 88 }, 85 },
        { "door", { 32.55f, .45f, 40.5f }, { 32.2f, 2.2f, 56 }, 85 }, { "back", { 27.6f, .45f, 78.6f }, { 31, 1.8f, 90 }, 85 } },
      { "Thorne Plaza lobby", "Exhibition room", "The Birch Room" } },
};

bool same(const NyDetail& a, const NyDetail& b) {
    if (a.parts.size() != b.parts.size() || a.solids.size() != b.solids.size() || a.lamps.size() != b.lamps.size() || a.places.size() != b.places.size() || a.rooms.size() != b.rooms.size()) return false;
    auto mesh = [](const SimpleMeshData& x, const SimpleMeshData& y) {
        return x.idx == y.idx && x.verts.size() == y.verts.size() && (x.verts.empty() || !std::memcmp(x.verts.data(), y.verts.data(), x.verts.size() * sizeof(SimpleVertex)));
    };
    for (size_t i = 0; i < a.parts.size(); ++i) {
        for (int s = 0; s < (int)NySkin::Count; ++s) if (!mesh(a.parts[i].skin[s], b.parts[i].skin[s])) return false;
        if (!mesh(a.parts[i].glow, b.parts[i].glow)) return false;
    }
    for (size_t i = 0; i < a.solids.size(); ++i) if (lengthSq(a.solids[i].center - b.solids[i].center) + lengthSq(a.solids[i].half - b.solids[i].half) > 0) return false;
    return true;
}
bool inRange(const NyPart& p, const Vec3& e) {
    if (p.range <= 0) return true;
    Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
    p.bounds(lo, hi);
    const float dx = std::max(std::max(lo.x - e.x, e.x - hi.x), 0.0f), dz = std::max(std::max(lo.z - e.z, e.z - hi.z), 0.0f);
    return dx * dx + dz * dz < p.range * p.range;
}
bool touches(const NewYork::Solid& s, const Vec3& p, float r, float lo, float hi) {
    return std::fabs(p.x - s.center.x) < s.half.x + r && std::fabs(p.z - s.center.z) < s.half.z + r && s.center.y - s.half.y < p.y + hi && s.center.y + s.half.y > p.y + lo;
}
}

int main(int argc, char** argv) {
    int failed = 0;
    auto check = [&](bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; };
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    const std::string only = argc > 1 ? argv[1] : "", shot = argc > 2 ? argv[2] : "";
    for (const Hall& k : kHalls) {
        if (!only.empty() && only != k.name) continue;
        const NyBlock& b = city.site(k.site);
        const nya::Plan plan(b, k.side);
        NyDetail d, twice;
        k.build(b, d);
        k.build(b, twice);
        auto at = [&](const Vec3& q) { return plan.at(q.x, q.y, q.z); };
        auto say = [&](const char* what, const Vec3& w) { const Vec3 r = w - plan.o; std::printf("    %s: u %.2f y %.2f v %.2f\n", what, dot(r, plan.r), w.y, dot(r, plan.in)); };
        std::printf("%s: %.1f x %.1f, %zu solids, %zu rooms, %zu places, %zu lamps\n", k.name, plan.w, plan.deep, d.solids.size(), d.rooms.size(), d.places.size(), d.lamps.size());
        const NyFaults f = nyCheck(d);
        if (f.twisted + f.tint + f.nan) for (const NyPart& p : d.parts) for (int q = 0; q <= (int)NySkin::Count; ++q) {
            const SimpleMeshData& m = q == (int)NySkin::Count ? p.glow : p.skin[q];
            int shown = 0;
            for (size_t i = 0; i + 2 < m.idx.size() && shown < 3; i += 3) {
                const SimpleVertex &x = m.verts[m.idx[i]], &y = m.verts[m.idx[i + 1]], &z = m.verts[m.idx[i + 2]];
                const float top = std::max(x.col.x, std::max(x.col.y, x.col.z));
                if (dot(cross(y.pos - x.pos, z.pos - x.pos), x.nrm) < 0 || top > 1.01f || top < .004f || std::fabs(length(x.nrm) - 1) > .02f) { ++shown; std::printf("    skin %d tint %.3f", q, top); say("fault", x.pos); }
            }
        }
        check(f.all() == 0, "geometry is sound");
        check(same(d, twice), "the same twice running");
        check(d.solids.size() <= 450, "at most 450 solids");

        // What is drawn of the inside from any of its rooms.
        size_t most = 0, body = 0;
        std::map<int, size_t> parts;
        const char* where = "";
        NyDetail inner;
        { nya::Site s(inner, plan, 1); k.inside(s); }
        for (const Spot& s : k.spots) {
            size_t n = 0;
            std::map<int, size_t> by;
            for (const NyPart& p : inner.parts) {
                Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
                p.bounds(lo, hi);
                const Vec3 e = at(s.at);
                const float dx = std::max(std::max(lo.x - e.x, e.x - hi.x), 0.0f), dz = std::max(std::max(lo.z - e.z, e.z - hi.z), 0.0f);
                if (dx * dx + dz * dz < p.range * p.range) { n += p.tris(); by[(int)p.range] += p.tris(); }
            }
            if (n > most) { most = n; where = s.name; parts = by; }
        }
        for (const NyPart& p : d.parts) if (p.range <= 0) body += p.tris();
        std::printf("  inside: at most %zu triangles in range at once (%s); always drawn %zu\n", most, where, body);
        for (const auto& x : parts) std::printf("    range %d: %zu\n", x.first, x.second);
        // The terminal has a cellar under its hall and a train shed behind it, the
        // library a hall of books behind three rooms: range is measured in plan, so
        // what lies above and below counts as well. The others stay near 60,000.
        const size_t limit = k.site == NySite::Terminal || k.site == NySite::Library ? 120000 : 65000;
        std::printf("  limit here: %zu\n", limit);
        check(most <= limit, "triangles of the inside in range within the limit");
        int thin = 0;
        for (const NyPart& p : inner.parts) for (int q = 0; q <= (int)NySkin::Count; ++q) {
            const SimpleMeshData& m = q == (int)NySkin::Count ? p.glow : p.skin[q];
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) if (length(cross(m.verts[m.idx[i + 1]].pos - m.verts[m.idx[i]].pos, m.verts[m.idx[i + 2]].pos - m.verts[m.idx[i]].pos)) < 1e-7f && ++thin < 6) say("sliver", m.verts[m.idx[i]].pos);
        }
        check(thin == 0, "no slivers inside");

        bool lamps = true, stand = true, floor = true, inRoom = true;
        for (const CityLamp& l : d.lamps) for (const NewYork::Solid& s : d.solids) if (touches(s, l.pos, 0, 0, 0)) { lamps = false; say("lamp in a solid", l.pos); break; }
        auto ground = [&](const Vec3& p) { for (const NyRect& c : d.cuts) if (c.has(p.x, p.z)) return false; if (p.y < -.6f) for (const NyRect& c : d.vaults) if (c.has(p.x, p.z)) return false; return true; };
        auto good = [&](const Vec3& p, const char* name) {
            bool on = ground(p) && std::fabs(p.y) < .06f;
            for (const NewYork::Solid& s : d.solids) {
                if (touches(s, p, .28f, .16f, 1.8f)) { stand = false; say(name, p); say("  has a solid at", s.center); }
                on |= touches(s, p, 0, -.10f, .06f) && std::fabs(s.center.y + s.half.y - p.y) < .10f;
            }
            if (!on) { floor = false; say(name, p); }
        };
        for (const NyPlace& p : d.places) { good(p.pos, p.name); if (p.use == NyUse::Lift) good(p.to, "far end of a lift"); }
        check(lamps, "no lamp inside a solid");
        check(stand, "places are clear of solids");
        check(floor, "places have a floor");

        // The walk: ground is a solid here, less the holes in it.
        NyDetail walk;
        walk.solids = d.solids;
        for (const NyRect& r : nyWithout({ b.px0, b.pz0, b.px1, b.pz1 }, d.cuts)) walk.solid(Vec3(.5f * (r.x0 + r.x1), -.25f, .5f * (r.z0 + r.z1)), Vec3(.5f * (r.x1 - r.x0), .25f, .5f * (r.z1 - r.z0)));
        NyWalker feet(city, walk, Vec3(b.px0, -10, b.pz0), Vec3(b.px1, 400, b.pz1));
        feet.landX = -1e9f;
        const Vec3 pavement = plan.at(.3f * plan.w, 0, -2.5f);
        std::vector<Vec3> starts{ pavement };
        std::vector<bool> been(k.spots.size()), used(d.places.size());
        std::vector<bool> placed(d.places.size());
        for (size_t i = 0; i < starts.size(); ++i) {
            const int n = feet.flood(starts[i]);
            std::printf("  walk %zu: %d cells\n", i, n);
            for (size_t j = 0; j < k.spots.size(); ++j) if (feet.reached(at(k.spots[j].at), .5f)) been[j] = true;
            for (size_t j = 0; j < d.places.size(); ++j) {
                if (!feet.reached(d.places[j].pos, .5f)) continue;
                placed[j] = true;
                if (d.places[j].use == NyUse::Lift && !used[j]) { used[j] = true; starts.push_back(d.places[j].to); }
            }
        }
        bool all = true;
        for (size_t j = 0; j < k.spots.size(); ++j) if (!been[j]) { all = false; say(k.spots[j].name, at(k.spots[j].at)); }
        check(all, "every room is reached from the pavement");
        all = true;
        for (size_t j = 0; j < d.places.size(); ++j) if (!placed[j]) { all = false; say(d.places[j].name, d.places[j].pos); }
        check(all, "every place is reached");
        all = true;
        for (const Spot& s : k.spots) {                             // and back, by lift where one must
            std::vector<Vec3> way{ at(s.at) };
            std::vector<bool> rode(d.places.size());
            bool home = false;
            for (size_t i = 0; i < way.size() && !home && i < 6; ++i) {
                feet.flood(way[i]);
                home = feet.reached(pavement);
                for (size_t j = 0; j < d.places.size() && !home; ++j)
                    if (d.places[j].use == NyUse::Lift && !rode[j] && feet.reached(d.places[j].pos, .5f)) { rode[j] = true; way.push_back(d.places[j].to); }
            }
            if (!home) { all = false; say(s.name, at(s.at)); }
        }
        check(all, "and left again");
        for (const NyRoom& r : d.rooms) inRoom &= r.hi.x > r.lo.x && r.hi.y > r.lo.y && r.hi.z > r.lo.z && r.lo.x >= b.px0 && r.hi.x <= b.px1 && r.lo.z >= b.pz0 && r.hi.z <= b.pz1;
        for (const char* name : k.rooms) {
            bool have = false;
            for (const NyRoom& r : d.rooms) have |= !std::strcmp(r.name, name);
            if (!have) { inRoom = false; std::printf("    no room called %s\n", name); }
        }
        check(inRoom, "rooms are named and lie inside the block");
        if (shot == "-") continue;
        for (const Spot& s : k.spots) {
            if (!shot.empty() && shot != s.name) continue;
            const Vec3 e = at(s.at) + Vec3(0, 1.65f, 0), t = at(s.look);
            const std::string file = std::string("build_ny/hla_") + k.name + "_" + s.name + ".bmp";
            NyDetail seen;                                          // only what the game would draw from there
            for (const NyPart& p : d.parts) if (inRange(p, e)) seen.parts.push_back(p);
            check(nyPicture(seen, e, t, s.fov, file.c_str()), file.c_str());
            std::printf("  camera %s: %.1f,%.1f,%.1f looking at %.1f,%.1f,%.1f\n", s.name, e.x, e.y, e.z, t.x, t.y, t.z);
        }
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
