// The rooms of the shops: sound geometry, a way in and out of every one, nothing
// where people walk or cars drive, budgets, and pictures on request.
//   bash build_ny/part.sh ny_shops src/world/NyShops*.cpp
//   build_ny/ny_shops.exe pics [kind ...]     pictures of the first shop of each kind
//   build_ny/ny_shops.exe list                where each shop is
#include "ny_walk.h"
#include "../src/game/Shops.cpp"                                 // for the names of the kinds; not on the command line
#include "../src/world/NyShops.h"
#include "../src/world/Roads.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
using namespace pm;

namespace {
struct Seen {                                                   // one shop as the outside sees it
    NyShopLot lot;
    Vec3 in, right, edge;                                       // from the middle of the lot's street edge
    float W = 0, D = 0;
    const NyPlace* counter = nullptr;
    int solids = 0, lamps = 0, seats = 0, roomTris = 0, frontTris = 0;
    Vec3 at(float x, float y, float z) const { return edge + right * x + in * z + Vec3(0, y, 0); }
    Vec3 local(const Vec3& p) const { const Vec3 q = p - edge; return Vec3(dot(q, right), p.y, dot(q, in)); }
    bool holds(const Vec3& p, float more = 0.0f) const { return p.x > lot.at.x0 - more && p.x < lot.at.x1 + more && p.z > lot.at.z0 - more && p.z < lot.at.z1 + more; }
};
Seen look(const NyShopLot& l) {
    Seen s;
    s.lot = l;
    s.in = l.out * -1.0f;
    s.right = cross(Vec3(0, 1, 0), s.in);
    const bool ew = l.out.x != 0.0f;
    s.W = ew ? l.at.z1 - l.at.z0 : l.at.x1 - l.at.x0;
    s.D = ew ? l.at.x1 - l.at.x0 : l.at.z1 - l.at.z0;
    s.edge = Vec3(.5f * (l.at.x0 + l.at.x1), 0, .5f * (l.at.z0 + l.at.z1)) - s.in * (.5f * s.D);
    return s;
}
template <class F> void eachVert(const NyPart& p, F&& f) {
    for (const SimpleMeshData& m : p.skin) for (const auto& v : m.verts) f(v.pos);
    for (const auto& v : p.glass.verts) f(v.pos);
    for (const auto& v : p.glow.verts) f(v.pos);
}
float away(const NyPart& p, const Vec3& eye) {
    Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
    p.bounds(lo, hi);
    return std::hypot(std::max({ lo.x - eye.x, 0.0f, eye.x - hi.x }), std::max({ lo.z - eye.z, 0.0f, eye.z - hi.z }));
}
}

int main(int argc, char** argv) {
    int failed = 0;
    auto check = [&](bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; };
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    static NyDetail d;
    buildNyShops(city, net, d);
    std::vector<Seen> shops;
    for (const NyShopLot& l : city.shopLots()) shops.push_back(look(l));
    for (const NyPlace& p : d.places)
        for (Seen& s : shops) if (s.holds(p.pos)) { if (p.use == NyUse::Shop) s.counter = &p; else ++s.seats; }

    if (argc > 1 && !std::strcmp(argv[1], "list")) {
        for (const Seen& s : shops) if (s.counter) {
            const Vec3 a = s.at(0, 1.7f, -7.0f), b = s.at(0, 1.7f, 4.0f);
            std::printf("%-12s %-22s W %4.1f D %4.1f  from %.1f,%.1f,%.1f to %.1f,%.1f,%.1f\n", shopKindName((ShopKind)s.counter->id), s.counter->name, s.W, s.D, a.x, a.y, a.z, b.x, b.y, b.z);
        }
        return 0;
    }
    if (argc > 1 && !std::strcmp(argv[1], "pics")) {
        std::set<int> want, done;
        for (int i = 2; i < argc; ++i) want.insert(std::atoi(argv[i]));
        static const std::vector<NyPart> town = nyStandIn(city);
        for (const Seen& s : shops) {
            if (!s.counter || (!want.empty() && !want.count(s.counter->id % 100)) || !done.insert(s.counter->id).second) continue;
            std::vector<NyPart> outside = town, room;
            for (const NyPart& p : d.parts) { const float q = away(p, s.at(0, 0, 2)); if (q < 40) outside.push_back(p); if (p.range == 0.0f || away(p, s.at(0, 0, .5f * s.D)) < .4f * s.D) room.push_back(p); }
            char file[96];
            const float back = std::min(11.0f, std::max(7.5f, s.W * .8f));
            std::snprintf(file, sizeof file, "build_ny/shop_%02d_a.bmp", s.counter->id);
            nyPicture(outside, s.at(-1.5f, 1.7f, -back), s.at(0, 1.9f, 0), 62, file);
            const Vec3 c = s.local(s.counter->pos);
            const float turn = c.x > 0 ? 1.0f : -1.0f;          // from just inside, and from the far end
            std::snprintf(file, sizeof file, "build_ny/shop_%02d_b.bmp", s.counter->id);
            nyPicture(room, s.at(-turn * (.5f * s.W - 1.5f), 1.75f, 1.2f), s.at(turn * .12f * s.W, 1.15f, 9.0f), 78, file);
            std::snprintf(file, sizeof file, "build_ny/shop_%02d_c.bmp", s.counter->id);
            float zp = s.D - 4;                                   // the partition, from the room's box
            for (const NyRoom& r : d.rooms) if (!std::strcmp(r.name, "Back room") && s.holds((r.lo + r.hi) * .5f)) zp = std::min(s.local(r.lo).z, s.local(r.hi).z);
            nyPicture(room, s.at(-turn * .3f * s.W, 1.75f, zp - .6f), s.at(turn * .2f * s.W, 1.1f, zp - 8.0f), 78, file);
            std::snprintf(file, sizeof file, "build_ny/shop_%02d_d.bmp", s.counter->id);
            nyPicture(room, s.at(-turn * (.5f * s.W - 1.4f), 1.75f, zp + .6f), s.at(turn * .2f * s.W, 1.0f, s.D - 1.0f), 78, file);
        }
        return 0;
    }

    check(nyCheck(d).all() == 0, "geometry is sound");
    {   // where the bad ones are, as far as there are any
        int told = 0;
        for (const NyPart& p : d.parts) for (int k = 0; k < (int)NySkin::Count; ++k) for (const auto& v : p.skin[k].verts) {
            const bool nan = !(std::fabs(length(v.nrm) - 1.0f) < .02f) || !(std::fabs(v.pos.x) < 1e5f), tint = std::min({ v.col.x, v.col.y, v.col.z }) < .004f || std::max({ v.col.x, v.col.y, v.col.z }) > 1.01f;
            if ((!nan && !tint) || told++ % 37) continue;
            for (const Seen& s : shops) if (s.counter && s.holds(v.pos, 1.5f)) { const Vec3 l = s.local(v.pos); std::printf("    %s in %s at %.2f %.2f %.2f: tint %.3f %.3f %.3f\n", nan ? "bad normal" : "bad tint", shopKindName((ShopKind)s.counter->id), l.x, l.y, l.z, v.col.x, v.col.y, v.col.z); break; }
            if (told > 1200) break;
        }
    }
    int served = 0;
    std::set<int> kinds;
    for (const Seen& s : shops) if (s.counter) { ++served; kinds.insert(s.counter->id); }
    std::printf("  %d lots, %d with a counter, %d kinds, %d places, %d rooms\n", (int)shops.size(), served, (int)kinds.size(), (int)d.places.size(), (int)d.rooms.size());
    check(served == (int)shops.size() && served >= 59, "a counter in every lot");
    check(kinds.size() >= 14, "at least fourteen kinds");
    { std::set<std::string> names; for (const Seen& s : shops) if (s.counter) names.insert(s.counter->name); check((int)names.size() == served, "no two shops share a name"); }

    // Who is whose.
    int stray = 0;
    for (const NewYork::Solid& o : d.solids) { bool in = false; for (Seen& s : shops) if (s.holds(o.center)) { ++s.solids; in = true; } stray += !in; }
    for (const CityLamp& l : d.lamps) for (Seen& s : shops) if (s.holds(l.pos)) ++s.lamps;
    int most = 0, few = 99, many = 0;
    for (const Seen& s : shops) {
        if (s.solids > most) most = s.solids;
        few = std::min(few, s.lamps); many = std::max(many, s.lamps);
        if (s.solids > 60) std::printf("    %s: %d solids\n", s.counter ? s.counter->name : "?", s.solids);
    }
    std::printf("  solids at most %d a shop, lamps %d..%d\n", most, few, many);
    check(stray == 0 && most <= 60, "solids stay in their shop, sixty at the most");
    check(few >= 1 && many <= 3, "one to three lamps a shop");
    int thin = 0;
    for (const NewYork::Solid& o : d.solids) if (std::min(o.half.x, o.half.z) < .0295f) { ++thin; for (const Seen& s : shops) if (thin < 12 && s.counter && s.holds(o.center)) { const Vec3 l = s.local(o.center); std::printf("    thin: %s at %.2f %.2f %.2f, %.3f x %.3f\n", shopKindName((ShopKind)s.counter->id), l.x, l.y, l.z, o.half.x, o.half.z); } }
    check(thin == 0, "no solid thinner than a hand");

    // Nothing stands in the way outside, and nothing grows up into the flat above.
    int low = 0, wide = 0, high = 0;
    float reach = 0;
    for (const NyPart& p : d.parts) {
        eachVert(p, [&](const Vec3& v) {
            const Seen* s = nullptr;
            for (const Seen& q : shops) if (q.holds(v, 2.5f)) { const Vec3 l = q.local(v); if (l.z > -2.5f && std::fabs(l.x) < .5f * q.W + .02f) { s = &q; break; } }
            if (!s) { if (++wide < 200 && wide % 20 == 1) for (const Seen& q : shops) if (q.counter && q.holds(Vec3(v.x, 1, v.z), 2)) { const Vec3 l = q.local(v); std::printf("    beyond: %s %.2f %.2f %.2f, range %.0f\n", shopKindName((ShopKind)q.counter->id), l.x, l.y, l.z, p.range); }; return; }
            const Vec3 l = s->local(v);
            if (l.z < -.03f) { reach = std::max(reach, -l.z); if (v.y < 2.38f) ++low; }
            if (l.z > .10f && v.y > s->lot.high + .01f) ++high;
        });
    }
    std::printf("  signs and awnings reach %.2f m over the pavement\n", reach);
    check(low == 0, "nothing over the pavement below 2.4 m");
    check(wide == 0, "nothing beyond the lot but over its own pavement");
    check(high == 0, "nothing in the house above");
    check(reach < 1.75f, "nothing over the roadway");

    // The walk: from the pavement to the counter, the seats and the back room, and out.
    int shut = 0, trapped = 0, seatless = 0, noBack = 0, inside = 0, floorless = 0;
    for (const Seen& s : shops) {
        if (!s.counter) continue;
        const Vec3 a = s.at(-.5f * s.W - 3, 0, -4), b = s.at(.5f * s.W + 3, 0, s.D + 1);
        NyWalker w(city, d, Vec3(std::min(a.x, b.x), -1, std::min(a.z, b.z)), Vec3(std::max(a.x, b.x), 4, std::max(a.z, b.z)));
        Vec3 from = s.at(0, .15f, -1.6f);
        for (float x : { 0.0f, 2.0f, -2.0f, 4.0f, -4.0f }) { from = s.at(x, .15f, -1.6f); if (w.flood(from) > 200) break; }
        const char* n = s.counter->name;
        if (!w.reached(s.counter->pos, .3f)) { ++shut; std::printf("    %s (%s): no way to the counter\n", n, shopKindName((ShopKind)s.counter->id)); }
        for (const NyPlace& p : d.places) if (p.use == NyUse::Seat && s.holds(p.pos) && !w.reached(p.pos, .45f)) { ++seatless; const Vec3 l = s.local(p.pos); std::printf("    %s (%s): no way to '%s' at %.2f %.2f\n", n, shopKindName((ShopKind)s.counter->id), p.name, l.x, l.z); }
        if (!w.reached(s.at(0, s.counter->pos.y, s.D - 1.9f), 1.0f)) { ++noBack; std::printf("    %s (%s): no way to the back room\n", n, shopKindName((ShopKind)s.counter->id)); }
        w.flood(s.counter->pos);
        if (!w.reached(from, .5f)) { ++trapped; std::printf("    %s: no way out\n", n); }
    }
    for (const NyPlace& p : d.places) {
        bool on = false;
        for (const NewYork::Solid& o : d.solids) {
            const float dx = std::fabs(p.pos.x - o.center.x) - o.half.x, dz = std::fabs(p.pos.z - o.center.z) - o.half.z, top = o.center.y + o.half.y, bottom = o.center.y - o.half.y;
            if (dx < 0 && dz < 0 && std::fabs(top - p.pos.y) < .03f) on = true;
            if (dx < .22f && dz < .22f && top > p.pos.y + .25f && bottom < p.pos.y + 1.7f) { ++inside; for (const Seen& s : shops) if (s.holds(p.pos)) { const Vec3 l = s.local(p.pos); std::printf("    %s: '%s' at %.2f %.2f stands in something\n", s.counter ? s.counter->name : "?", p.name, l.x, l.z); } break; }
        }
        if (!on && std::fabs(p.pos.y) > .03f) ++floorless;
    }
    check(shut == 0, "from the pavement to every counter");
    check(trapped == 0, "and out again");
    check(noBack == 0, "every back room can be entered");
    check(seatless == 0, "every seat can be walked to");
    check(inside == 0, "nobody stands inside the furniture");
    check(floorless == 0, "places are on the floor");

    // Triangles: a room, a front, and all in range of any one place.
    size_t room = 0, front = 0, shell = 0, all = 0;
    for (const NyPart& p : d.parts) {
        all += p.tris();
        if (p.range == 0.0f) shell += p.tris();
        else if (p.range > 100.0f) front = std::max(front, p.tris());
    }
    size_t worst = 0;
    Vec3 where;
    for (const Seen& s : shops) for (float z : { -1.5f, -12.0f, 5.0f }) for (float x : { -12.0f, 0.0f, 12.0f }) {
        const Vec3 eye = s.at(x, 1.7f, z);
        size_t n = 0;
        for (const NyPart& p : d.parts) if (p.range == 0.0f ? away(p, eye) < 400.0f : away(p, eye) < p.range) n += p.tris();
        if (n > worst) { worst = n; where = eye; }
    }
    std::vector<size_t> filled(shops.size());
    for (const NyPart& p : d.parts) if (p.range > 0 && p.range < 100) {
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
        p.bounds(lo, hi);
        for (size_t i = 0; i < shops.size(); ++i) if (shops[i].holds((lo + hi) * .5f)) filled[i] += p.tris();
    }
    for (size_t i = 0; i < shops.size(); ++i) { room = std::max(room, filled[i]); if (filled[i] > 18000) std::printf("    %s: %zu triangles in the rooms\n", shops[i].counter ? shops[i].counter->name : "?", filled[i]); }
    std::printf("  %zu triangles in all; the fullest room %zu, front %zu, shells %zu; worst place %zu at %.0f %.0f\n", all, room, front, shell, worst, where.x, where.z);
    if (worst > 45000) for (const NyPart& p : d.parts) if (away(p, where) < (p.range > 0 ? p.range : 400.0f)) std::printf("      %zu at %.0f m, range %.0f\n", p.tris(), away(p, where), p.range);
    check(worst <= 45000, "at most 45000 triangles in range of any place");

    static NyDetail e;
    buildNyShops(city, net, e);
    bool same = e.parts.size() == d.parts.size() && e.solids.size() == d.solids.size() && e.places.size() == d.places.size();
    for (size_t i = 0; same && i < d.parts.size(); ++i)
        for (int k = 0; same && k < (int)NySkin::Count; ++k) {
            const auto& a = d.parts[i].skin[k].verts; const auto& b = e.parts[i].skin[k].verts;
            same = a.size() == b.size() && (a.empty() || !std::memcmp(a.data(), b.data(), a.size() * sizeof a[0]));
        }
    check(same, "the same every time");
    std::printf("%d failed\n", failed);
    return failed != 0;
}
