// The rooms inside the five landmarks of NyLandmarksB. A flood of steps starts on the
// avenue and has to get into every one of them, up the stairs and through the lifts,
// and back out again; furniture, lamps and places are checked against the boxes; every
// room has a camera spot, and a picture is made from it.
//   bash build_ny/part.sh ny_halls_b src/world/NyLandmarksB*.cpp src/world/NyHallsB*.cpp
//   build_ny/ny_halls_b.exe <0..4>                               one building only; with a v after it, camera spots too
//   build_ny/ny_halls_b.exe <0..4> a w y  a w y  fov file.bmp    one more picture: eye and
//                                    target, metres from the block's west line and middle
#include "ny_walk.h"
#include "../src/world/NyLandmarksB.h"
#include "../src/world/NyHallsB.h"
#include "../src/world/Roads.h"
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
using namespace pm;

namespace {
struct Building {
    const char* name;
    NySite site;
    void (*shell)(const NewYork&, NyDetail&);
    void (*rooms)(const NewYork&, NyDetail&);
    size_t atLeast, most;                    // rooms, triangles of them in range at one place
};
const Building kAll[5] = {
    { "cathedral", NySite::Cathedral, nyb::cathedral, nyb::cathedralRooms, 10, 88000 },
    { "wedge", NySite::Wedge, nyb::wedge, nyb::wedgeRooms, 3, 64000 },
    { "museum", NySite::Museum, nyb::museum, nyb::museumRooms, 9, 64000 },
    { "courthouse", NySite::Courthouse, nyb::courthouse, nyb::courthouseRooms, 8, 64000 },
    { "market", NySite::Market, nyb::market, nyb::marketRooms, 4, 64000 } };

// Where to stand for a look at each room: feet under the eye, a w y, then the target.
struct Spot { int building; const char* tag; Vec3 eye, to; float fov = 74; };
const Spot kSpots[] = {
    { 0, "nave", { 25.5f, 0, 2.7f }, { 60, 0, 9.5f }, 80 },
    { 0, "nave_west", { 90, 0, 2.7f }, { 40, 0, 11 }, 80 },
    { 0, "aisle", { 28, 11.8f, 2.7f }, { 60, 11.2f, 5 } },
    { 0, "aisle_south", { 88, -10.6f, 2.7f }, { 62, -13, 4 } },
    { 0, "crossing", { 97, -3, 2.7f }, { 104, 16, 12 }, 84 },
    { 0, "choir", { 112, 0, 3.15f }, { 128, 0, 6 }, 78 },
    { 0, "altar", { 122.9f, 1.2f, 3.6f }, { 129, -.6f, 4.6f }, 78 },
    { 0, "ambulatory", { 133, -11.2f, 2.7f }, { 142, -4, 4.4f }, 80 },
    { 0, "stair_tower", { 21.2f, -10.4f, 2.7f }, { 15, -16, 6 }, 84 },
    { 0, "stair_top", { 21.4f, -10.6f, 15.45f }, { 15, -17, 8 }, 84 },
    { 0, "baptistery", { 21.3f, 11.6f, 2.7f }, { 16.5f, 15, 4 }, 84 },
    { 0, "ringers", { 21.2f, 10.4f, 15.45f }, { 15.5f, 15.5f, 15.4f }, 80 },
    { 0, "loft", { 21.6f, -3.4f, 15.45f }, { 16, 1.5f, 17 }, 84 },
    { 0, "loft_view", { 21.9f, 1.5f, 15.45f }, { 70, 0, 10 }, 78 },
    { 0, "triforium", { 40, 10.2f, 15.45f }, { 62, 9, 15.6f }, 80 },
    { 1, "lobby", { 86, -21.6f, 1.65f }, { 101, -21.5f, 2.2f }, 80 },
    { 1, "lobby_prow", { 99, -18.5f, 1.65f }, { 80, -25, 1.8f }, 80 },
    { 1, "lobby_door", { 94.5f, -24.8f, 1.65f }, { 90, -14, 2 }, 84 },
    { 1, "office", { 100, -23.6f, 18.9f }, { 80, -24.4f, 18.2f }, 80 },
    { 1, "office_east", { 107, -13, 18.9f }, { 118, -19, 18.2f }, 80 },
    { 1, "office_editor", { 113, -23.8f, 18.9f }, { 120, -25.6f, 18.4f }, 80 },
    { 1, "office_clocks", { 109, -21.6f, 18.9f }, { 104, -22.3f, 19 }, 84 },
    { 1, "office_lane", { 87, -18.6f, 18.9f }, { 102, -13, 18.5f }, 80 },
    { 1, "bar", { 91, -20.5f, 83.95f }, { 105, -19, 83.7f }, 80 },
    { 1, "bar_west", { 100, -19, 83.95f }, { 82, -22.8f, 83.5f }, 80 },
    { 1, "terrace", { 74.5f, -26.7f, 83.95f }, { 100, -27.3f, 83.4f }, 80 },
    { 1, "terrace_lane", { 104, -8.8f, 83.95f }, { 90, -14.5f, 83.5f }, 80 },
    { 2, "great_hall", { 33.4f, -1.5f, 5.65f }, { 55, 1.5f, 10 }, 88 },
    { 2, "great_back", { 60, 9.5f, 5.65f }, { 38, -3, 9 }, 86 },
    { 2, "stair", { 64, 6.5f, 5.65f }, { 78, -2, 9 }, 84 },
    { 2, "landing", { 78, 5.5f, 12.65f }, { 60, -2, 10 }, 84 },
    { 2, "court", { 86.5f, 4.6f, 5.65f }, { 108, -2.5f, 8.5f }, 86 },
    { 2, "court_bridge", { 121, 2, 12.65f }, { 98, -1, 8 }, 84 },
    { 2, "arms", { 66, -14.2f, 5.65f }, { 82, -19.5f, 6.4f }, 80 },
    { 2, "arms_east", { 91.5f, -14, 5.65f }, { 104, -20, 6 }, 80 },
    { 2, "river", { 72.5f, 17, 5.65f }, { 95, 18.6f, 7 }, 80 },
    { 2, "river_temple", { 88.8f, 16.8f, 5.95f }, { 98, 18.8f, 6.4f }, 84 },
    { 2, "river_east", { 107.4f, 21.5f, 5.65f }, { 117, 17, 6.2f }, 84 },
    { 2, "pots", { 35.5f, 23.9f, 5.65f }, { 48, 21, 5.4f }, 80 },
    { 2, "shop", { 42.4f, -20.4f, 5.65f }, { 52, -22.6f, 5.4f }, 84 },
    { 2, "portraits", { 81.5f, -14, 12.65f }, { 66, -21, 12.9f }, 80 },
    { 2, "landscapes", { 84.5f, -14.5f, 12.65f }, { 98, -21, 12.9f }, 80 },
    { 2, "modern", { 105, -14.5f, 12.65f }, { 120, -20.5f, 12.9f }, 80 },
    { 2, "sea", { 81.5f, 14, 12.65f }, { 66, 20, 12.9f }, 80 },
    { 2, "still", { 84.5f, 14.5f, 12.65f }, { 98, 21, 12.9f }, 80 },
    { 2, "weavings", { 105, 14.5f, 12.65f }, { 120, 20.5f, 12.9f }, 80 },
    { 2, "passage", { 126, 1, 5.65f }, { 146, -1, 2 }, 80 },
    { 2, "glass_hall", { 152, -3, 1.8f }, { 180, 2, 4 }, 84 },
    { 2, "glass_cafe", { 176.5f, -3, 1.8f }, { 188, -14, 1.6f }, 80 },
    { 3, "vestibule", { 61.2f, 0, 6.15f }, { 71, -3, 6.4f }, 90 },
    { 3, "rotunda", { 74, -1.5f, 6.15f }, { 88, 2, 10.5f }, 95 },
    { 3, "dome", { 78.5f, 0, 6.15f }, { 85.5f, 0.2f, 30 }, 80 },
    { 3, "gallery", { 74, 6, 12.65f }, { 88, -5, 12.5f }, 92 },
    { 3, "court", { 76, -13.5f, 6.15f }, { 90, -18.5f, 6.6f }, 84 },
    { 3, "court_bench", { 87.8f, -17.2f, 6.15f }, { 76, -18, 6.4f }, 90 },
    { 3, "court_dock", { 84.2f, -17.4f, 6.15f }, { 91, -14.4f, 6 }, 84 },
    { 3, "library", { 96.8f, -1, 6.15f }, { 106, 6, 6 }, 92 },
    { 3, "library_south", { 106, 1, 6.15f }, { 98, -9, 6 }, 90 },
    { 3, "clerk", { 76, 12.8f, 6.15f }, { 83, 18, 5.8f }, 90 },
    { 3, "clerk_desks", { 85.4f, 15.5f, 6.15f }, { 77, 20, 5.6f }, 88 },
    { 3, "jury", { 92.8f, 13, 6.15f }, { 89.5f, 20, 5.6f }, 88 },
    { 3, "cells", { 94.2f, -12.8f, 6.15f }, { 99, -16, 5.6f }, 88 },
    { 3, "cells_in", { 97.8f, -14.6f, 6.15f }, { 96.2f, -18, 5.6f }, 90 },
    { 3, "stair", { 71.2f, 11.5f, 6.15f }, { 63, 11.7f, 8 }, 90 },
    { 3, "stair_top", { 71, 13.4f, 12.65f }, { 62, 10.5f, 10 }, 90 },
    { 3, "chambers", { 71, 1.2f, 12.65f }, { 62, -2, 12.4f }, 92 },
    { 4, "nave", { 20, 0, 1.67f }, { 50, -1, 4.2f }, 88 },
    { 4, "nave_mid", { 52.5f, .5f, 1.67f }, { 72, -4, 2 }, 86 },
    { 4, "nave_east", { 112, -1, 1.67f }, { 85, 1, 4.6f }, 86 },
    { 4, "fish", { 29, -.4f, 1.67f }, { 26, -4.5f, 1.2f }, 80 },
    { 4, "oysters", { 40.6f, -1.2f, 1.67f }, { 36, -5.5f, 1.4f }, 80 },
    { 4, "butcher", { 50, -.6f, 1.67f }, { 47.5f, -4.8f, 1.5f }, 80 },
    { 4, "cheese", { 59.4f, -.6f, 1.67f }, { 57, -4.8f, 1.4f }, 80 },
    { 4, "spices", { 78.2f, -.6f, 1.67f }, { 76, -4.8f, 1.4f }, 80 },
    { 4, "coffee", { 38.6f, .6f, 1.67f }, { 36.5f, 4.8f, 1.4f }, 80 },
    { 4, "south_aisle", { 32, -12, 1.67f }, { 50, -15.5f, 2 }, 86 },
    { 4, "dock_aisle", { 27.5f, 15.6f, 1.67f }, { 50, 15, 2 }, 86 },
    { 4, "dock_door", { 73.5f, 14.5f, 1.67f }, { 73, 21, 2.2f }, 84 },
    { 4, "gallery", { 29.6f, 13.6f, 6.55f }, { 48, 14, 6.4f }, 86 },
    { 4, "gallery_view", { 53.5f, 10.1f, 6.55f }, { 72, -4, 3.5f }, 88 },
    { 4, "kitchen", { 66.5f, 12, 6.55f }, { 59.5f, 15.8f, 6 }, 84 },
    { 4, "cellar", { 99.5f, -16.2f, -2.03f }, { 86, -17.5f, -2.5f }, 86 },
    { 4, "cellar_stair", { 96, -11.6f, -2.03f }, { 104, -14, -2.4f }, 90 },
    { 2, "glass_back", { 198, 8, 1.8f }, { 170, 2, 5 }, 84 },
};

struct Built { NyDetail d; size_t shellParts = 0, shellSolids = 0; };
void make(const NewYork& city, const Building& b, Built& x) {
    b.shell(city, x.d);
    x.shellParts = x.d.parts.size();
    x.shellSolids = x.d.solids.size();
    b.rooms(city, x.d);
}
bool inside(const NewYork::Solid& s, const Vec3& p, float grow) {
    return std::fabs(p.x - s.center.x) < s.half.x + grow && std::fabs(p.y - s.center.y) < s.half.y && std::fabs(p.z - s.center.z) < s.half.z + grow;
}
double fingerprint(const NyDetail& d) {
    double sum = 0;
    size_t i = 0;
    auto add = [&](const SimpleMeshData& m) { for (const SimpleVertex& v : m.verts) sum += (double)(v.pos.x + 3.1f * v.pos.y + 7.7f * v.pos.z) * (double)(1 + (i++ % 97)); };
    for (const NyPart& p : d.parts) { for (const SimpleMeshData& m : p.skin) add(m); add(p.glow); }
    for (const NewYork::Solid& s : d.solids) sum += s.center.x * s.half.z + s.half.y;
    for (const NyPlace& p : d.places) sum += p.pos.x + p.yaw;
    return sum;
}
} // namespace

int main(int argc, char** argv) {
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);

    if (argc == 10) {
        const Building& b = kAll[std::atoi(argv[1])];
        const NyBlock& k = city.site(b.site);
        Built x;
        make(city, b, x);
        auto at = [&](int i) { return Vec3(k.x0 + (float)std::atof(argv[i]), (float)std::atof(argv[i + 2]), k.centre().z + (float)std::atof(argv[i + 1])); };
        return nyPicture(x.d, at(2), at(5), (float)std::atof(argv[8]), argv[9]) ? 0 : 1;
    }

    int failed = 0;
    auto check = [&](bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; };
    for (int n = 0; n < 5; ++n) {
        if (argc > 1 && std::atoi(argv[1]) != n) continue;
        const Building& b = kAll[n];
        const NyBlock& k = city.site(b.site);
        const Vec3 o(k.x0, 0, k.centre().z);
        auto plan = [&](const Vec3& p) { return p - o; };                       // back to a, y, w
        auto spotAt = [&](const Vec3& v) { return o + Vec3(v.x, v.z, v.y); };
        Built x, again;
        make(city, b, x);
        make(city, b, again);
        const NyDetail& d = x.d;
        std::printf("%s: ", b.name);

        // ---- geometry, of the rooms alone
        const std::vector<NyPart> rooms(d.parts.begin() + (std::ptrdiff_t)x.shellParts, d.parts.end());
        const NyFaults f = nyCheck(rooms);
        int shown = 0;
        for (const NyPart& p : rooms)
            for (const SimpleMeshData& m : p.skin)
                for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                    const SimpleVertex &v = m.verts[m.idx[i]], &q = m.verts[m.idx[i + 1]], &r = m.verts[m.idx[i + 2]];
                    if (dot(cross(q.pos - v.pos, r.pos - v.pos), v.nrm) < 0.0f && shown++ < 6) std::printf("  inside out at a %.2f, w %.2f, y %.2f\n", v.pos.x - o.x, v.pos.z - o.z, v.pos.y);
                }
        check(f.all() == 0, "geometry is sound");
        bool ranged = true;
        for (const NyPart& p : rooms) ranged = ranged && p.range >= 12.0f && p.range <= 120.0f;
        check(ranged, "nothing of the rooms is drawn from more than 120 m off");
        auto drawnAt = [&](const Vec3& eye) {
            size_t t = 0;
            for (const NyPart& p : rooms) {
                Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
                p.bounds(lo, hi);
                const Vec3 q(clampf(eye.x, lo.x, hi.x), clampf(eye.y, lo.y, hi.y), clampf(eye.z, lo.z, hi.z));
                if (length(q - eye) < p.range) t += p.tris();
            }
            return t;
        };
        size_t most = 0;
        const char* where = "";
        if (argc > 2) for (const Spot& s : kSpots) if (s.building == n) {
            const Vec3 e = spotAt(s.eye), l = spotAt(s.to);     // for the game: stand here, look there
            std::printf("  %-14s %.1f,%.2f,%.1f looking at %.1f,%.1f,%.1f  (%zu triangles)\n", s.tag, e.x, e.y, e.z, l.x, l.y, l.z, drawnAt(e));
        }
        for (const Spot& s : kSpots) if (s.building == n) { const size_t t = drawnAt(spotAt(s.eye)); if (t > most) { most = t; where = s.tag; } }
        for (const NyPlace& p : d.places) { const size_t t = drawnAt(p.pos + Vec3(0, 1.67f, 0)); if (t > most) { most = t; where = p.name; } }
        std::printf("  %zu solids (%zu of the shell), %zu rooms, %zu places, %zu lamps; at most %zu triangles of the rooms in range (%s)\n", d.solids.size(), x.shellSolids, d.rooms.size(), d.places.size(), d.lamps.size(), most, where);
        check(most > 0 && most <= b.most, "few enough triangles in range at any spot");
        check(d.solids.size() <= 450, "at most 450 boxes with the shell");
        check(d.rooms.size() >= b.atLeast, "all the rooms are there");
        check(fingerprint(d) == fingerprint(again.d) && d.parts.size() == again.d.parts.size(), "the same twice running");

        // ---- lamps
        int buried = 0, dark = 0;
        for (const CityLamp& l : d.lamps) for (const NewYork::Solid& s : d.solids) if (inside(s, l.pos, 0.02f)) { if (buried++ < 5) { const Vec3 q = plan(l.pos); std::printf("  lamp in a box at a %.1f w %.1f y %.1f\n", q.x, q.z, q.y); } }
        for (const NyRoom& r : d.rooms) {
            bool lit = false;
            for (const CityLamp& l : d.lamps) { const Vec3 q(clampf(l.pos.x, r.lo.x, r.hi.x), clampf(l.pos.y, r.lo.y, r.hi.y), clampf(l.pos.z, r.lo.z, r.hi.z)); lit = lit || length(q - l.pos) < 0.5f; }
            if (!lit && r.hi.y - r.lo.y < 16) { ++dark; std::printf("  no lamp in %s\n", r.name); }
        }
        check(buried == 0, "no lamp inside a box");
        check(dark == 0, "a lamp in every room");

        // ---- walking. The street is boxes too, so that holes in the pavement are holes.
        NyDetail w;
        w.solids = d.solids;
        for (const NyRect& r : nyWithout({ k.px0 - 12, k.pz0 - 12, k.px1 + 12, k.pz1 + 12 }, d.cuts)) {
            NewYork::Solid s;
            s.center = Vec3(.5f * (r.x0 + r.x1), -.5f, .5f * (r.z0 + r.z1));
            s.half = Vec3(.5f * (r.x1 - r.x0), .5f, .5f * (r.z1 - r.z0));
            w.solids.push_back(s);
        }
        const Vec3 lo(k.px0 - 6, -6, k.pz0 - 6), hi(k.px1 + 6, 0, k.pz1 + 6), start(k.x0 - 4.0f, 0, o.z + 8.0f);
        std::vector<std::unique_ptr<NyWalker>> walks;                          // one flood for each floor a lift opens
        auto goes = [&](const Vec3& from) {
            auto v = std::make_unique<NyWalker>(city, w, lo, hi);
            v->landX = -1e9f;
            const int cells = v->flood(from);
            walks.push_back(std::move(v));
            return cells;
        };
        auto there = [&](const Vec3& p, float loose) { for (auto& v : walks) if (v->reached(p, loose)) return true; return false; };
        std::printf("  a walk from the avenue covers %d cells\n", goes(start));
        bool more = true, back = true;
        while (more && walks.size() < 8) {
            more = false;
            for (const NyPlace& p : d.places) {
                if (p.use != NyUse::Lift || !there(p.pos, .4f) || there(p.to, .4f)) continue;
                const size_t at = walks.size();
                const int cells = goes(p.to);
                std::printf("  lift \"%s\" to y %.1f: %d cells\n", p.name, p.to.y, cells);
                bool down = false;                                              // from there some lift returns to what was known
                for (const NyPlace& r : d.places) if (r.use == NyUse::Lift && walks[at]->reached(r.pos, .4f)) for (size_t i = 0; i < at; ++i) down = down || walks[i]->reached(r.to, .4f);
                back = back && cells > 20 && down;
                more = true;
            }
        }
        check(back, "what a lift reaches, a lift leaves");
        int lost = 0;
        for (const NyRoom& r : d.rooms) {
            if (std::strstr(r.name, "high ")) continue;                         // only air
            int in = 0, all = 0;
            for (float px = r.lo.x + .8f; px < r.hi.x - .6f; px += 1.0f) for (float pz = r.lo.z + .8f; pz < r.hi.z - .6f; pz += 1.0f) { ++all; in += there(Vec3(px, r.lo.y, pz), .2f); }
            if (in * 100 < all * 12) { ++lost; std::printf("  %s: %d of %d metres can be stood on\n", r.name, in, all); }
        }
        check(lost == 0, "every room is walked into, and out by the same steps");
        int far_ = 0, stuck = 0, hang = 0;
        for (const NyPlace& p : d.places) {
            const Vec3 q = plan(p.pos);
            bool body = false, floor = false;
            for (const NewYork::Solid& s : w.solids) {
                const float top = s.center.y + s.half.y;
                if (inside(s, p.pos, 0) || std::fabs(top - p.pos.y) < .06f) floor = floor || (std::fabs(p.pos.x - s.center.x) <= s.half.x && std::fabs(p.pos.z - s.center.z) <= s.half.z && std::fabs(top - p.pos.y) < .06f);
                if (top > p.pos.y + .3f && s.center.y - s.half.y < p.pos.y + 1.75f && std::fabs(p.pos.x - s.center.x) < s.half.x + .2f && std::fabs(p.pos.z - s.center.z) < s.half.z + .2f) body = true;
            }
            if (!there(p.pos, .3f)) { ++far_; std::printf("  not reached: \"%s\" a %.1f w %.1f y %.2f\n", p.name, q.x, q.z, q.y); }
            if (body) { ++stuck; std::printf("  in a box: \"%s\" a %.1f w %.1f y %.2f\n", p.name, q.x, q.z, q.y); }
            if (!floor) { ++hang; std::printf("  no floor: \"%s\" a %.1f w %.1f y %.2f\n", p.name, q.x, q.z, q.y); }
            if (p.use == NyUse::Lift && !there(p.to, .4f)) { ++far_; std::printf("  lift \"%s\" ends nowhere\n", p.name); }
        }
        check(far_ == 0, "every place is reached");
        check(stuck == 0 && hang == 0, "places stand on floors, clear of boxes");
        int off = 0;
        for (const Spot& s : kSpots) {
            if (s.building != n) continue;
            bool on = false;
            for (float e = 1.35f; e < 1.95f; e += .1f) on = on || there(spotAt(s.eye) - Vec3(0, e, 0), .5f);
            if (!on) { ++off; std::printf("  spot %s is not on a floor\n", s.tag); }
        }
        check(off == 0, "every camera spot is somewhere a person can stand");

        bool wrote = true;
        for (const Spot& s : kSpots) {
            if (s.building != n) continue;
            const std::string file = std::string("build_ny/nhb_") + b.name + "_" + s.tag + ".bmp";
            wrote = nyPicture(d, spotAt(s.eye), spotAt(s.to), s.fov, file.c_str()) && wrote;
        }
        check(wrote, "pictures written");
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
