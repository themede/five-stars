// The pavements, kerbs and yards of New York.
//   bash build_ny/part.sh ny_street src/world/NyStreet{,Kit,Items,Fronts,Cars,Yards,Marks}.cpp
#include "ny_view.h"
#include "../src/world/NyStreet.h"
#include "../src/world/NySubway.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace pm;

namespace {
using Solid = NewYork::Solid;
struct Box { Vec3 lo, hi; };
Box boxOf(const Vec3& c, const Vec3& h) { return { c - h, c + h }; }
float deepest(const Box& a, const Box& b) {          // how far two boxes are into each other
    return std::min({ std::min(a.hi.x, b.hi.x) - std::max(a.lo.x, b.lo.x), std::min(a.hi.y, b.hi.y) - std::max(a.lo.y, b.lo.y),
                      std::min(a.hi.z, b.hi.z) - std::max(a.lo.z, b.lo.z) });
}
// Boxes by 20 m squares, so that asking what is near a point is cheap.
struct Shelf {
    std::vector<Box> all;
    std::vector<int> cell[200][200];
    static int at(float v) { return std::max(0, std::min(199, (int)((v + 1100.0f) / 20.0f))); }
    void add(const Box& b) {
        for (int x = at(b.lo.x); x <= at(b.hi.x); ++x) for (int z = at(b.lo.z); z <= at(b.hi.z); ++z) cell[x][z].push_back((int)all.size());
        all.push_back(b);
    }
    template <class F> void touching(const Box& b, F&& f) const {
        for (int x = at(b.lo.x); x <= at(b.hi.x); ++x) for (int z = at(b.lo.z); z <= at(b.hi.z); ++z)
            for (int i : cell[x][z]) if (deepest(all[(size_t)i], b) > 0.0f) f(i);
    }
};
template <class F> void everyVertex(const NyDetail& d, F&& f) {
    for (const NyPart& p : d.parts) {
        for (int s = 0; s < (int)NySkin::Count; ++s) for (const SimpleVertex& v : p.skin[s].verts) f(v, s);
        for (const SimpleVertex& v : p.paint.verts) f(v, 100);
        for (const SimpleVertex& v : p.glow.verts) f(v, 101);
    }
}
}

int main(int argc, char** argv) {
    int failed = 0;
    auto check = [&](bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; };
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    NyDetail d;
    buildNyStreet(city, net, d);

    const NyFaults f = nyCheck(d);
    check(f.all() == 0, "geometry is sound");
    if (f.twisted) {                       // where to look
        int shown = 0;
        for (const NyPart& p : d.parts) for (int s = 0; s <= (int)NySkin::Count; ++s) {
            const SimpleMeshData& m = s < (int)NySkin::Count ? p.skin[s] : p.glow;
            for (size_t i = 0; i + 2 < m.idx.size() && shown < 10; i += 3) {
                const SimpleVertex &a = m.verts[m.idx[i]], &b = m.verts[m.idx[i + 1]], &c = m.verts[m.idx[i + 2]];
                if (dot(cross(b.pos - a.pos, c.pos - a.pos), a.nrm) < 0.0f && ++shown)
                    std::printf("    folded face, skin %d: (%.2f %.2f %.2f) (%.2f %.2f %.2f) (%.2f %.2f %.2f)\n", s, a.pos.x, a.pos.y, a.pos.z, b.pos.x, b.pos.y, b.pos.z, c.pos.x, c.pos.y, c.pos.z);
            }
        }
    }

    // ---- what it costs ------------------------------------------------------
    size_t kind[(int)NySkin::Count + 2] = {}, byRange[1000] = {};
    for (const NyPart& p : d.parts) {
        for (int s = 0; s < (int)NySkin::Count; ++s) kind[s] += p.skin[s].idx.size() / 3;
        kind[(int)NySkin::Count] += p.paint.idx.size() / 3;
        kind[(int)NySkin::Count + 1] += p.glow.idx.size() / 3;
        byRange[(int)p.range] += p.tris();
    }
    std::printf("  triangles by skin: brick %zu stone %zu plaster %zu metal %zu wood %zu asphalt %zu grass %zu paint %zu glow %zu\n", kind[0], kind[1], kind[2], kind[3], kind[4], kind[6], kind[7], kind[8], kind[9]);
    for (int r = 0; r < 1000; ++r) if (byRange[r]) std::printf("  range %d m: %zu triangles\n", r, byRange[r]);
    size_t district[2] = {};                               // the budget is a district's: the river parts two
    for (const NyPart& p : d.parts) {
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
        p.bounds(lo, hi);
        district[lo.x > kings::kBankX] += p.tris();
    }
    std::printf("  first district %zu triangles, Kings %zu\n", district[0], district[1]);
    check(district[0] <= 1350000 && district[1] <= 600000, "no more than 1,350,000 triangles in Manhattan, 600,000 in Kings");      // docs/city/shapes.md: what it costs
    size_t worst = 0;
    int crowd = 0;
    Vec3 worstAt, crowdAt;
    std::vector<Box> hull;
    for (const NyPart& p : d.parts) { Box b{ Vec3(1e9f, 1e9f, 1e9f), Vec3(-1e9f, -1e9f, -1e9f) }; p.bounds(b.lo, b.hi); hull.push_back(b); }
    auto away = [](const Vec3& p, const Box& b) {
        const float x = std::max({ b.lo.x - p.x, p.x - b.hi.x, 0.0f }), z = std::max({ b.lo.z - p.z, p.z - b.hi.z, 0.0f });
        return std::sqrt(x * x + z * z);
    };
    bool ranged = true;
    for (float x = -640; x <= 720; x += 20)
        for (float z = -980; z <= 980; z += 20) {
            const Vec3 p(x, 0, z);
            size_t n = 0;
            for (size_t i = 0; i < d.parts.size(); ++i) if (away(p, hull[i]) < d.parts[i].range) n += d.parts[i].tris();
            if (n > worst) { worst = n; worstAt = p; }
            int c = 0;
            for (const Solid& s : d.solids) c += away(p, boxOf(s.center, s.half)) < 95.0f;
            if (c > crowd) { crowd = c; crowdAt = p; }
        }
    for (const NyPart& p : d.parts) ranged = ranged && p.range > 0.0f;
    std::printf("  worst place for triangles (%.0f, %.0f): %zu in range; for solids (%.0f, %.0f): %d of %zu; %zu lamps\n",
                worstAt.x, worstAt.z, worst, crowdAt.x, crowdAt.z, crowd, d.solids.size(), d.lamps.size());
    check(worst <= 135000, "no more than 135,000 triangles in range of one place");                        // the lot under the crosstown, full of cars
    check(crowd <= 220, "no more than 220 solids within 95 m of one place");
    check(ranged, "every patch has a range");
    bool worthy = true;
    for (const Solid& s : d.solids) {
        const bool ok = std::min(s.half.x, s.half.z) >= 0.029f && s.center.y + s.half.y >= 0.249f;
        if (!ok && worthy) std::printf("    solid at (%.1f %.2f %.1f) half (%.3f %.3f %.3f)\n", s.center.x, s.center.y, s.center.z, s.half.x, s.half.y, s.half.z);
        worthy = worthy && ok;
    }
    check(worthy, "no solid too thin or too low to matter");

    // ---- what is in the way of what -------------------------------------------
    static Shelf old, mine;
    for (const NyBlock& b : city.blocks()) {
        for (const NyBox& x : b.boxes) if (x.center.y + x.half.y > 0.1f) old.add(boxOf(x.center, x.half));
        for (const NyTree& t : b.trees) old.add(boxOf(t.pos + Vec3(0, 1.5f, 0), Vec3(.17f, 1.5f, .17f)));
        for (const CityLamp& l : b.lamps) old.add(boxOf(Vec3(l.pos.x, .5f * l.pos.y, l.pos.z), Vec3(.09f, .5f * l.pos.y, .09f)));
        for (const CityFixture& x : b.fixtures) {
            Vec3 h;
            switch (x.kind) {
            case FixtureKind::Bench: h = Vec3(1.27f, .43f, .35f); break;
            case FixtureKind::Hydrant: h = Vec3(.22f, .42f, .24f); break;
            case FixtureKind::Bin: h = Vec3(.31f, .49f, .31f); break;
            case FixtureKind::Mailbox: h = Vec3(.35f, .59f, .31f); break;
            case FixtureKind::Newsstand: h = Vec3(1.57f, 1.32f, .85f); break;
            case FixtureKind::Cart: h = Vec3(1.20f, .79f, .62f); break;
            default: continue;
            }
            if (x.out.x != 0.0f) std::swap(h.x, h.z);
            old.add(boxOf(x.base + Vec3(0, h.y, 0), h));
        }
    }
    for (const Decks::Solid& s : city.decks().solids()) old.add(boxOf(s.center, s.half));
    int intoOld = 0, intoMine = 0, said = 0;
    for (const Solid& s : d.solids) {
        const Box b = boxOf(s.center, s.half);
        old.touching(b, [&](int i) { if (deepest(old.all[(size_t)i], b) > .02f) { if (++intoOld && said++ < 6) std::printf("    solid at (%.1f %.1f %.1f) half (%.2f %.2f %.2f) is in something that was there\n", s.center.x, s.center.y, s.center.z, s.half.x, s.half.y, s.half.z); } });
        mine.touching(b, [&](int i) { if (deepest(mine.all[(size_t)i], b) > .05f) { if (++intoMine && said++ < 12) std::printf("    solid at (%.1f %.1f %.1f) half (%.2f %.2f %.2f) is in another at (%.1f %.1f)\n", s.center.x, s.center.y, s.center.z, s.half.x, s.half.y, s.half.z, mine.all[(size_t)i].lo.x, mine.all[(size_t)i].lo.z); } });
        mine.add(b);
    }
    check(intoOld == 0, "no solid of ours in a building, tree, lamp, pier or fixture");
    check(intoMine == 0, "no two of our things in the same place");
    int inside = 0, overRoad = 0, inDeck = 0, onSite = 0, byRailway = 0;
    auto roadway = [&](const Vec3& p, float edge) {
        std::vector<int> ids;
        net.linksNear(p, 12.0f, ids);
        for (int li : ids) {
            const RoadLink& L = net.link(li);
            if (L.fast()) continue;
            const Vec3 a = net.node(L.a).pos;
            const float s = dot(p - a, L.dir), side = std::fabs(dot(p - a, L.right));
            if (s > 0 && s < L.length && side < L.halfWidth() - edge) return true;
        }
        return false;
    };
    everyVertex(d, [&](const SimpleVertex& v, int) {
        const Vec3& p = v.pos;
        if (p.y < 0.06f) return;
        old.touching({ p, p }, [&](int) {});
        for (int i : old.cell[Shelf::at(p.x)][Shelf::at(p.z)]) {
            const Box& b = old.all[(size_t)i];
            if (p.x > b.lo.x + .02f && p.x < b.hi.x - .02f && p.y > b.lo.y && p.y < b.hi.y - .01f && p.z > b.lo.z + .02f && p.z < b.hi.z - .02f)
                if (++inside && said++ < 18) std::printf("    a point (%.1f %.1f %.1f) is inside something that was there\n", p.x, p.y, p.z);
        }
        if (p.y < 5.5f && roadway(p, .02f) && ++overRoad && said++ < 24) std::printf("    a point (%.1f %.1f %.1f) hangs over a road\n", p.x, p.y, p.z);
        const float under = city.decks().ceiling(p.x, p.z, -2.0f);
        DeckHit hit;
        if (under < 100.0f && p.y > under - .05f && !(city.decks().below(p.x, p.z, 1e6f, hit) && p.y > hit.y + 5.5f)) ++inDeck;
        for (const NyBlock& b : city.blocks())
            if ((b.zone == NyZone::Landmark || b.zone == NyZone::Park) && p.x > b.x0 && p.x < b.x1 && p.z > b.z0 && p.z < b.z1) ++onSite;
        if (p.z > -930 && p.z < 150 && std::fabs(std::fabs(p.x - 430.0f) - 7.8f) < .6f && std::fabs(std::remainder(p.z, 80.0f)) > 12.0f) ++byRailway;
    });
    check(inside == 0, "nothing of ours through what was there");
    check(overRoad == 0, "nothing on a roadway or lower than 5.5 m over one");
    check(inDeck == 0, "nothing in a deck, and 5.5 m clear above one");
    check(onSite == 0, "sites and the park left alone");
    check(byRailway == 0, "1.2 m behind Third Avenue's kerbs left to the railway");
    int blocked = 0;
    for (const Solid& s : d.solids)
        for (float x : { -1.0f, 0.0f, 1.0f }) for (float z : { -1.0f, 0.0f, 1.0f })
            if (s.center.y - s.half.y < 5.5f && roadway(s.center + Vec3(x * s.half.x, 0, z * s.half.z), 0.0f)) ++blocked;
    check(blocked == 0, "no solid in a traffic lane");

    // The way down to the trains: its hole, its railing, and room to come up out of it.
    int inStairs = 0;
    everyVertex(d, [&](const SimpleVertex& v, int) { if (v.pos.y < 2.3f && nysub::covers(v.pos.x, v.pos.z, 0.0f) && !inStairs++) std::printf("    a point (%.1f %.1f %.1f) is in the subway's stairs\n", v.pos.x, v.pos.y, v.pos.z); });
    for (const Solid& s : d.solids) for (float x : { -1.0f, 0.0f, 1.0f }) for (float z : { -1.0f, 0.0f, 1.0f })
        if (s.center.y - s.half.y < 2.3f && nysub::covers(s.center.x + x * s.half.x, s.center.z + z * s.half.z, 0.0f)) ++inStairs;
    check(inStairs == 0, "the subway's stairs left clear");

    // ---- walking ----------------------------------------------------------------
    // Every pavement, every half metre: is there a gap two metres wide, and does it
    // join the one before it? Where the district itself left none, it is not ours.
    int stations = 0, tight = 0, was = 0;
    auto gaps = [&](const Vec3& from, const Vec3& along, const Vec3& in, float wide, float at, bool ours) {
        std::vector<std::pair<float, float>> taken, free;
        const Vec3 a = from + along * (at - .3f), b = from + along * (at + .3f) + in * wide;
        const Box strip{ Vec3(std::min(a.x, b.x), .2f, std::min(a.z, b.z)), Vec3(std::max(a.x, b.x), 1.95f, std::max(a.z, b.z)) };
        auto put = [&](const Box& q) { const float u = dot(q.lo - from, in), v = dot(q.hi - from, in); taken.push_back({ std::min(u, v), std::max(u, v) }); };
        old.touching(strip, [&](int i) { put(old.all[(size_t)i]); });
        if (ours) mine.touching(strip, [&](int i) { put(mine.all[(size_t)i]); });
        std::sort(taken.begin(), taken.end());
        float last = 0;
        for (auto& t : taken) { if (t.first - last >= 2.0f) free.push_back({ last, t.first }); last = std::max(last, t.second); }
        if (wide - last >= 2.0f) free.push_back({ last, wide });
        return free;
    };
    int fronts = 0;
    for (const NyBlock& b : city.blocks()) {
        for (const CityFacade& q : b.facades) fronts += !q.upper;
        if (b.zone == NyZone::Shore) continue;
        const Vec3 E(1, 0, 0), N(0, 0, 1);
        const struct { Vec3 from, along, in; float len, wide; } side[4] = {
            { Vec3(b.px0, 0, b.pz0), E, N, b.px1 - b.px0, b.z0 - b.pz0 }, { Vec3(b.px0, 0, b.pz1), E, -N, b.px1 - b.px0, b.pz1 - b.z1 },
            { Vec3(b.px0, 0, b.pz0), N, E, b.pz1 - b.pz0, b.x0 - b.px0 }, { Vec3(b.px1, 0, b.pz0), N, -E, b.pz1 - b.pz0, b.px1 - b.x1 } };
        for (const auto& s : side) {
            if (s.wide < 3.2f || s.len < 24.0f) continue;
            std::vector<std::pair<float, float>> before;
            for (float at = 4.0f; at < s.len - 4.0f; at += .5f) {
                ++stations;
                if (gaps(s.from, s.along, s.in, s.wide, at, false).empty()) { ++was; before.clear(); continue; }
                const auto now = gaps(s.from, s.along, s.in, s.wide, at, true);
                bool ok = !now.empty() && before.empty();
                for (auto& p : now) for (auto& q : before) ok = ok || std::min(p.second, q.second) - std::max(p.first, q.first) >= 2.0f;
                if (!ok && ++tight && said++ < 30) { const Vec3 p = s.from + s.along * at; std::printf("    too narrow at (%.1f, %.1f)\n", p.x, p.z); }
                before = now;
            }
        }
    }
    std::printf("  %d places on the pavements looked at; %d already too narrow without us\n", stations, was);
    check(tight == 0, "every pavement keeps a way two metres wide");
    WalkNet walk;
    walk.build(net);
    int onPath = 0;
    for (int i = 0; i < walk.edgeCount(); ++i) {
        const WalkEdge& e = walk.edge(i);
        const Vec3 a = walk.node(e.a).pos, b = walk.node(e.b).pos;
        const int n = std::max(1, (int)(e.length / .5f));
        for (int j = 0; j <= n; ++j) {
            const Vec3 p = lerp(a, b, (float)j / (float)n);
            mine.touching(boxOf(p + Vec3(0, 1.0f, 0), Vec3(.3f, .8f, .3f)), [&](int k) { if (++onPath && said++ < 36) std::printf("    on the walking line at (%.1f, %.1f): box from (%.1f %.1f %.1f)\n", p.x, p.z, mine.all[(size_t)k].lo.x, mine.all[(size_t)k].lo.y, mine.all[(size_t)k].lo.z); });
        }
    }
    check(onPath == 0, "nothing solid on the line people walk (WalkNet), 0.3 m either side");

    // ---- how much there is -------------------------------------------------------
    int sheds = 0;
    for (const Solid& s : d.solids) sheds += s.surface == Surface::Wood && std::fabs(s.center.y - 3.06f) < .005f && std::fabs(s.half.y - .06f) < .005f;
    std::printf("  %d frontages, %d with a shed: one in %.1f\n", fronts, sheds, (float)fronts / (float)std::max(1, sheds));
    check(sheds * 9 > fronts * .6f && sheds * 16 > fronts, "about one frontage in twelve is under a shed");
    int bare = 0, looked = 0;
    for (const NyBlock& b : city.blocks()) {
        if (b.zone == NyZone::Shore) continue;
        for (float x = b.px0 + 15; x < b.px1 - 15; x += 30) {
            int n = 0;
            mine.touching({ Vec3(x - 15, 0, b.pz0), Vec3(x + 15, 4, b.pz0 + 5) }, [&](int) { ++n; });
            ++looked; bare += n == 0;
        }
    }
    std::printf("  %d of %d pieces of side street, 30 m long, have nothing solid of ours\n", bare, looked);
    check(bare * 4 < looked, "few stretches are bare");

    NyDetail again;
    buildNyStreet(city, net, again);
    bool same = again.parts.size() == d.parts.size() && again.solids.size() == d.solids.size() && again.lamps.size() == d.lamps.size();
    for (size_t i = 0; same && i < d.parts.size(); ++i)
        for (int s = 0; same && s < (int)NySkin::Count; ++s) {
            const auto &p = d.parts[i].skin[s].verts, &q = again.parts[i].skin[s].verts;
            same = p.size() == q.size();
            for (size_t j = 0; same && j < p.size(); ++j) same = lengthSq(p[j].pos - q[j].pos) == 0.0f && lengthSq(p[j].col - q[j].col) == 0.0f;
        }
    check(same, "the same twice running");

    // ---- pictures ------------------------------------------------------------------
    // ny_street.exe pictures: with the district's own boxes standing in for its walls.
    if (argc > 1) {
        NyDetail v;
        v.parts = d.parts;
        NyPart set;
        using namespace nymesh;
        for (const NyBlock& b : city.blocks()) {
            const Vec3 c(.5f * (b.px0 + b.px1), 0, .5f * (b.pz0 + b.pz1));
            facing(set.of(NySkin::Pavement), Vec3(0, 1, 0), Vec3(b.px0, -.02f, b.pz0), Vec3(b.px1, -.02f, b.pz0), Vec3(b.px1, -.02f, b.pz1), Vec3(b.px0, -.02f, b.pz1), Vec3(.30f, .30f, .29f));
            for (const NyBox& x : b.boxes) if (x.drawn) {
                if (x.center.y + x.half.y < .05f) { const Vec3 h = x.half; facing(set.of(x.skin), Vec3(0, 1, 0), x.center + Vec3(-h.x, h.y, -h.z), x.center + Vec3(h.x, h.y, -h.z), x.center + Vec3(h.x, h.y, h.z), x.center + Vec3(-h.x, h.y, h.z), x.tint * .8f); }
                else box(set.of(x.skin), x.center, x.half, x.tint);
            }
            for (const NyTree& t : b.trees) { rod(set.of(NySkin::Wood), t.pos, t.pos + Vec3(0, .45f * t.height, 0), .15f, .1f, Vec3(.2f, .15f, .1f), 6); ball(set.of(NySkin::Grass), t.pos + Vec3(0, .68f * t.height, 0), Vec3(t.radius, .32f * t.height, t.radius), Vec3(.5f, .6f, .4f)); }
            for (const CityLamp& l : b.lamps) rod(set.of(NySkin::Metal), Vec3(l.pos.x, 0, l.pos.z), l.pos, .07f, .05f, Vec3(.1f, .1f, .1f), 6);
            for (const CityFixture& x : b.fixtures) if (x.kind != FixtureKind::Grate) {
                Vec3 h = x.kind == FixtureKind::Newsstand ? Vec3(1.5f, 1.3f, .8f) : x.kind == FixtureKind::Cart ? Vec3(1.2f, .8f, .6f) : x.kind == FixtureKind::Bench ? Vec3(1.27f, .4f, .35f) : Vec3(.28f, .45f, .28f);
                if (x.out.x != 0) std::swap(h.x, h.z);
                box(set.of(NySkin::Metal), x.base + Vec3(0, h.y, 0), h, x.kind == FixtureKind::Hydrant ? Vec3(.5f, .05f, .03f) : Vec3(.05f, .12f, .08f));
            }
        }
        for (int i = 0; i < net.linkCount(); ++i) {
            const RoadLink& L = net.link(i);
            if (L.fast()) continue;
            const Vec3 a = net.node(L.a).pos + Vec3(0, .02f, 0), b = net.node(L.b).pos + Vec3(0, .02f, 0), s = L.right * L.halfWidth();
            facing(set.of(NySkin::Asphalt), Vec3(0, 1, 0), a - s, a + s, b + s, b - s, Vec3(.5f, .5f, .5f));
        }
        for (const Decks::Strip& s : city.decks().strips())
            for (size_t i = 0; i + 1 < s.p.size(); ++i) {
                if (s.p[i].y < 1.2f) continue;
                const Vec3 a = s.p[i] - s.right[i] * s.l[i], b = s.p[i] + s.right[i] * s.r[i], c = s.p[i + 1] + s.right[i + 1] * s.r[i + 1], e = s.p[i + 1] - s.right[i + 1] * s.l[i + 1], t(0, 1, 0);
                facing(set.of(NySkin::Asphalt), t, a, b, c, e, Vec3(.8f, .8f, .8f));
                facing(set.of(NySkin::Stone), -t, a - t, b - t, c - t, e - t, Vec3(.3f, .3f, .3f));
            }
        for (const Decks::Solid& s : city.decks().solids()) if (s.kind == Decks::Kind::Pier || s.kind == Decks::Kind::Wall) box(set.of(NySkin::Stone), s.center, s.half, Vec3(.3f, .32f, .33f));
        v.parts.push_back(std::move(set));
        // name x y z, x y z of what is looked at, angle: one picture per nine arguments, or a file of them.
        FILE* in = nullptr;
        char name[64];
        float q[7];
        if (fopen_s(&in, argv[1], "r") || !in) return 1;
        while (fscanf_s(in, "%63s %f %f %f %f %f %f %f", name, (unsigned)sizeof name, &q[0], &q[1], &q[2], &q[3], &q[4], &q[5], &q[6]) == 8)
            nyPicture(v, Vec3(q[0], q[1], q[2]), Vec3(q[3], q[4], q[5]), q[6], (std::string("build_ny/street/") + name + ".bmp").c_str());
        std::fclose(in);
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
