// Roofs and facades of the ordinary buildings of New York: sound, inside their
// budgets, standing on something, out of the road, off the windows. Then pictures.
//   bash build_ny/part.sh ny_roofs src/world/Ny{Roofs,RoofsKit,RoofsPlant,RoofsSigns,RoofsTowers,Facades,FacadesItems}.cpp
#include "ny_view.h"
#include "../src/world/NyRoofs.h"
#include "../src/world/NyFacades.h"
#include "../src/world/NyRoofsKit.h"
#include "../src/world/Roads.h"
#include <cstdio>
#include <cstring>
#include <numeric>
#include <unordered_map>
using namespace pm;
using namespace pm::nyhouse;

namespace {
int failed = 0;
void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }

Vec3 lowest(const Vec3& a, const Vec3& b) { return Vec3(std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)); }
Vec3 highest(const Vec3& a, const Vec3& b) { return Vec3(std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)); }

// Every face the builders made: four corners (a triangle repeats its last one).
struct Quad { Vec3 v[4], n, lo, hi; };
template <class F> void eachMesh(const NyPart& p, F&& f) {
    for (const SimpleMeshData& m : p.skin) f(m, false);
    f(p.glass, false); f(p.paint, false); f(p.glow, true);
}
std::vector<Quad> facesOf(const NyDetail& d) {
    std::vector<Quad> out;
    for (const NyPart& p : d.parts)
        eachMesh(p, [&](const SimpleMeshData& m, bool) {
            // By triangle: round things share their corners, so four points in a row are not a face.
            // Two that make one flat sheet are taken together, as the makers wrote them.
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                Quad q;
                q.v[0] = m.verts[m.idx[i]].pos; q.v[1] = m.verts[m.idx[i + 1]].pos; q.v[2] = q.v[3] = m.verts[m.idx[i + 2]].pos;
                q.n = normalizeSafe(cross(q.v[1] - q.v[0], q.v[2] - q.v[0]), m.verts[m.idx[i]].nrm);
                if (i + 5 < m.idx.size() && m.idx[i + 3] == m.idx[i] && m.idx[i + 4] == m.idx[i + 2]) {
                    const Vec3 d = m.verts[m.idx[i + 5]].pos;
                    if (std::fabs(dot(d - q.v[0], q.n)) < .002f) { q.v[3] = d; i += 3; }
                }
                q.lo = q.hi = q.v[0];
                for (int k = 1; k < 4; ++k) { q.lo = lowest(q.lo, q.v[k]); q.hi = highest(q.hi, q.v[k]); }
                out.push_back(q);
            }
        });
    return out;
}

// Faces by the cube of space they pass through.
struct Space {
    static constexpr float kCell = 1.5f;
    std::unordered_map<uint64_t, std::vector<int>> cells;
    static uint64_t key(int x, int y, int z) { return ((uint64_t)(x + 4096) << 40) | ((uint64_t)(y + 4096) << 20) | (uint64_t)(z + 4096); }
    template <class F> static void over(const Vec3& lo, const Vec3& hi, F&& f) {
        for (int x = (int)std::floor(lo.x / kCell); x <= (int)std::floor(hi.x / kCell); ++x)
            for (int y = (int)std::floor(lo.y / kCell); y <= (int)std::floor(hi.y / kCell); ++y)
                for (int z = (int)std::floor(lo.z / kCell); z <= (int)std::floor(hi.z / kCell); ++z) f(key(x, y, z));
    }
};
bool touch(const Vec3& alo, const Vec3& ahi, const Vec3& blo, const Vec3& bhi, float e) {
    return alo.x < bhi.x + e && ahi.x > blo.x - e && alo.y < bhi.y + e && ahi.y > blo.y - e && alo.z < bhi.z + e && ahi.z > blo.z - e;
}

// Things that hang together, by the boxes round their faces, and whether each lot
// of them touches a box of the layout or the ground. Returns how many do not.
int floating(std::vector<Quad> q, const Town& town) {
    // CityRender's iron balconies are not boxes of the layout, but stairs hang from them.
    const size_t items = q.size();
    for (const House& h : town.houses()) {
        const Side w = town.side(h, 0, 0);
        const Bays b = baysOf(h.tiers[0], 0);
        for (int r = 0; b.balcony < 1e8f && r < b.floors; ++r) {
            const Vec3 a = w.f.at(b.balcony - 1.15f, b.y(r) - b.h - .14f, 0), c = w.f.at(b.balcony + 1.15f, b.y(r) - b.h - .01f, 1.1f);
            q.push_back({ {}, {}, lowest(a, c), highest(a, c) });
        }
    }
    std::vector<int> up(q.size() + 1);
    std::iota(up.begin(), up.end(), 0);
    auto root = [&](int i) { while (up[(size_t)i] != i) i = up[(size_t)i] = up[(size_t)up[(size_t)i]]; return i; };
    const int ground = (int)q.size();
    Space s;
    const Vec3 e(.035f, .035f, .035f), g(.08f, .08f, .08f);
    for (int i = 0; i < ground; ++i) {
        const Quad& a = q[(size_t)i];
        if (i >= (int)items || a.lo.y < 0.03f || !town.clear(a.lo - g, a.hi + g)) up[(size_t)root(i)] = root(ground);
        Space::over(a.lo - e, a.hi + e, [&](uint64_t k) {
            for (int j : s.cells[k]) {
                const int x = root(i), y = root(j);
                if (x != y && touch(a.lo, a.hi, q[(size_t)j].lo, q[(size_t)j].hi, .035f)) up[(size_t)x] = y;
            }
            s.cells[k].push_back(i);
        });
    }
    // Boxes are drawn without the faces nobody sees, so a lid touches its wall with its
    // whole body rather than with any one face: once more, by the box round each lot.
    struct Lot { Vec3 lo, hi; int faces; };
    for (int pass = 0; pass < 3; ++pass) {
        std::unordered_map<int, Lot> body;
        for (int i = 0; i < (int)items; ++i) {
            if (root(i) == root(ground)) continue;
            const Quad& a = q[(size_t)i];
            Lot& l = body.emplace(root(i), Lot{ a.lo, a.hi, 0 }).first->second;
            l.lo = lowest(l.lo, a.lo); l.hi = highest(l.hi, a.hi);
        }
        for (const auto& l : body) {
            if (!town.clear(l.second.lo - e, l.second.hi + e)) { up[(size_t)root(l.first)] = root(ground); continue; }
            Space::over(l.second.lo - e, l.second.hi + e, [&](uint64_t k) {
                for (int j : s.cells[k])
                    if (root(j) != root(l.first) && touch(l.second.lo, l.second.hi, q[(size_t)j].lo, q[(size_t)j].hi, .035f)) up[(size_t)root(l.first)] = root(j);
            });
        }
    }
    std::unordered_map<int, Lot> loose;
    for (int i = 0; i < ground; ++i) {
        if (root(i) == root(ground)) continue;
        const Quad& a = q[(size_t)i];
        Lot& l = loose.emplace(root(i), Lot{ a.lo, a.hi, 0 }).first->second;
        l.lo = lowest(l.lo, a.lo); l.hi = highest(l.hi, a.hi); ++l.faces;
    }
    int shown = 0;
    for (const auto& l : loose)
        if (shown++ < 14) {
            std::printf("        loose at %.2f %.2f %.2f to %.2f %.2f %.2f, %d faces\n", l.second.lo.x, l.second.lo.y, l.second.lo.z, l.second.hi.x, l.second.hi.y, l.second.hi.z, l.second.faces);
            for (const House& h : town.houses())
                for (const Tier& t : h.tiers)
                    if (touch(l.second.lo, l.second.hi, Vec3(t.lo.x, -9, t.lo.z), Vec3(t.hi.x, 900, t.hi.z), .5f)) std::printf("            by kind %d, %.2f high\n", (int)h.kind, t.hi.y);
        }
    return (int)loose.size();
}

// Faces that run deeper than a hand into a building, a tank or a stair head.
int buried(const std::vector<Quad>& q, const Town& town) {
    int bad = 0;
    std::vector<Town::Box> in;
    for (const Quad& a : q) {
        town.boxesIn(a.lo, a.hi, in);
        bool hit = false;
        for (const Town::Box& b : in) {
            const float d = b.body ? .16f : .22f;
            if (b.hi.x - b.lo.x < 1.0f || b.hi.z - b.lo.z < 1.0f || b.hi.y - b.lo.y < 1.0f) continue;      // parapets, legs
            for (int i = 0; i <= 6 && !hit; ++i)
                for (int k = 0; k <= 6 && !hit; ++k) {
                    const Vec3 p = lerp(lerp(a.v[0], a.v[1], (float)i / 6.0f), lerp(a.v[3], a.v[2], (float)i / 6.0f), (float)k / 6.0f);
                    if (b.round) {                              // a barrel, not a box
                        const Vec3 c = (b.lo + b.hi) * .5f;
                        hit = lengthXZ(p - c) < .5f * (b.hi.x - b.lo.x) / 1.12f - .12f && p.y > b.lo.y + d && p.y < b.hi.y - 1.2f;
                        continue;
                    }
                    hit = p.x > b.lo.x + d && p.x < b.hi.x - d && p.y > b.lo.y + d && p.y < b.hi.y - d && p.z > b.lo.z + d && p.z < b.hi.z - d;
                }
        }
        if (hit && bad++ < 12) std::printf("        buried at %.1f %.1f %.1f to %.1f %.1f %.1f, facing %.1f %.1f %.1f\n", a.lo.x, a.lo.y, a.lo.z, a.hi.x, a.hi.y, a.hi.z, a.n.x, a.n.y, a.n.z);
    }
    return bad;
}

// Upper halves of panes, and doors, with something flat close in front of them.
int covered(const std::vector<Quad>& q, const Town& town) {
    Space s;
    for (int i = 0; i < (int)q.size(); ++i)
        if (q[(size_t)i].hi.y - q[(size_t)i].lo.y > .05f) Space::over(q[(size_t)i].lo, q[(size_t)i].hi, [&](uint64_t k) { s.cells[k].push_back(i); });
    int bad = 0;
    auto look = [&](const Side& w, float x, float y, float hw, float hh) {
        const Vec3 a = w.f.at(x - hw, y - hh, .04f), b = w.f.at(x + hw, y + hh, .50f), lo = lowest(a, b), hi = highest(a, b);
        if (!town.clear(lo, hi)) return;                        // the layout itself stands there
        int hit = -1;
        Space::over(lo, hi, [&](uint64_t k) {
            const auto it = s.cells.find(k);
            if (it == s.cells.end() || hit >= 0) return;
            for (int i : it->second)
            {
                const Quad& a = q[(size_t)i];
                if (std::fabs(dot(a.n, w.f.n)) < .7f || !touch(lo, hi, a.lo, a.hi, 0.0f)) continue;
                // How much of the glass: a pipe beside a window is not a covered window.
                const Vec3 o = highest(lo, a.lo), e = lowest(hi, a.hi);
                const float wide = std::fabs(dot(e - o, w.f.r)), high = e.y - o.y;
                if (wide * high > .06f * 4.0f * hw * hh) { hit = i; return; }
            }
        });
        if (hit < 0) return;
        const Vec3 p = w.f.at(x, y, 0), a0 = q[(size_t)hit].lo, a1 = q[(size_t)hit].hi;
        if (bad++ < 12) std::printf("        covered at %.1f %.1f %.1f by %.2f %.2f %.2f to %.2f %.2f %.2f\n", p.x, p.y, p.z, a0.x, a0.y, a0.z, a1.x, a1.y, a1.z);
    };
    for (const House& h : town.houses())
        for (size_t t = 0; t < h.tiers.size(); ++t)
            for (int i = 0; i < 4; ++i) {
                const Side w = town.side(h, t, i);
                if (w.blind) continue;
                const Bays b = baysOf(h.tiers[t], i);
                for (int r = 0; r < b.floors; ++r)
                    for (int c = 0; c < b.cols; ++c) {
                        if (h.kind == Kind::Warehouse && i == 0 && r == 0 && std::fabs(b.x(c)) < 5.15f) continue;    // no window there
                        look(w, b.x(c), b.y(r) + b.h * .45f, b.w * .9f, b.h * .45f);
                    }
                if (t == 0 && i == 0 && h.kind != Kind::Warehouse) look(w, 0, 1.5f, .5f, .8f);
            }
    return bad;
}

struct Load { size_t total = 0, always = 0, worst = 0; Vec3 at; size_t calls = 0; };
Load loadOf(const std::vector<const NyDetail*>& ds) {
    struct P { Vec3 lo, hi; float range; size_t tris, calls; };
    std::vector<P> ps;
    Load l;
    for (const NyDetail* d : ds)
        for (const NyPart& p : d->parts) {
            P q{ Vec3(1e9f, 1e9f, 1e9f), Vec3(-1e9f, -1e9f, -1e9f), p.range, p.tris(), 0 };
            p.bounds(q.lo, q.hi);
            eachMesh(p, [&](const SimpleMeshData& m, bool) { q.calls += !m.idx.empty(); });
            (p.range > 0 ? l.total : l.always) += q.tris;
            if (p.range > 0) ps.push_back(q);
        }
    for (float x = -640; x <= 700; x += 20) for (float z = -980; z <= 980; z += 20) {
        size_t n = 0, c = 0;
        for (const P& p : ps) {
            const float dx = std::max(std::max(p.lo.x - x, x - p.hi.x), 0.0f), dz = std::max(std::max(p.lo.z - z, z - p.hi.z), 0.0f);
            if (dx * dx + dz * dz < p.range * p.range) { n += p.tris; c += p.calls; }
        }
        if (n > l.worst) { l.worst = n; l.at = Vec3(x, 0, z); }
        l.calls = std::max(l.calls, c);
    }
    return l;
}

bool same(const NyDetail& a, const NyDetail& b) {
    if (a.parts.size() != b.parts.size() || a.solids.size() != b.solids.size()) return false;
    for (size_t i = 0; i < a.parts.size(); ++i)
        for (int s = 0; s < (int)NySkin::Count; ++s) {
            const SimpleMeshData &m = a.parts[i].skin[s], &n = b.parts[i].skin[s];
            if (m.verts.size() != n.verts.size() || m.idx != n.idx) return false;
            for (size_t k = 0; k < m.verts.size(); ++k)
                if (lengthSq(m.verts[k].pos - n.verts[k].pos) + lengthSq(m.verts[k].col - n.verts[k].col) != 0.0f) return false;
        }
    return true;
}

// ------------------------------- pictures ------------------------------------
// The plain buildings, their panes and the ground, as the far set of the game has them.
void addTown(std::vector<NyPart>& parts, const NewYork& city, const Town& town, const Vec3& eye, float reach) {
    using namespace nymesh;
    NyPart p;
    const Vec3 roof(.115f, .115f, .12f), pane(.55f, .55f, .55f);
    for (const NyBlock& b : city.blocks()) {
        if (b.away(eye) > reach) continue;
        const Frame g(b.centre(), Vec3(0, 0, 1));
        mat(p.of(NySkin::Pavement), g, 0, .0f, 0, .5f * (b.px1 - b.px0), .5f * (b.pz1 - b.pz0), Vec3(.30f, .30f, .29f));
        for (const NyBox& x : b.boxes) {
            if (!x.drawn || x.fence || x.half.y < .05f) continue;
            if (x.round) drum(p.of(x.skin), x.center, x.half.x, x.half.y, 1.1f, x.tint);
            else box(p.of(x.skin), x.center, x.half, x.tint, x.roof && x.half.x > 1.0f && x.half.z > 1.0f ? &roof : nullptr);
        }
    }
    for (const House& h : town.houses()) {
        if (city.blocks()[(size_t)h.block].away(eye) > reach) continue;
        for (size_t t = 0; t < h.tiers.size(); ++t)
            for (int i = 0; i < 4; ++i) {
                const Side w = town.side(h, t, i);
                if (w.blind) continue;
                const Bays b = baysOf(h.tiers[t], i);
                for (int r = 0; r < b.floors; ++r) for (int c = 0; c < b.cols; ++c) {
                    if (h.kind == Kind::Warehouse && i == 0 && r == 0 && std::fabs(b.x(c)) < 5.15f) continue;
                    sheet(p.glass, w.f, b.x(c), b.y(r), .033f, b.w, b.h, pane);
                }
                if (t == 0 && i == 0 && h.kind != Kind::Warehouse) sheet(p.of(NySkin::Wood), w.f, 0, 1.4f, .05f, .6f, 1.4f, Vec3(.10f, .05f, .03f));
                if (b.balcony < 1e8f)
                    for (int r = 0; r < b.floors; ++r) crate(p.of(NySkin::Metal), w.f, b.balcony, b.y(r) - b.h - .08f, .55f, 1.15f, .06f, .55f, Vec3(.055f, .067f, .075f), All);
            }
    }
    const Frame g(Vec3(), Vec3(0, 0, 1));
    mat(p.of(NySkin::Asphalt), g, 0, -.05f, 0, 700, 1100, Vec3(1, 1, 1));
    parts.push_back(std::move(p));
}

void shoot(const NewYork& city, const Town& town, const std::vector<const NyDetail*>& ds, const char* name, const Vec3& eye, const Vec3& target, float fov, float reach) {
    std::vector<NyPart> parts;
    for (const NyDetail* d : ds)
        for (const NyPart& p : d->parts) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            p.bounds(lo, hi);
            const float dx = std::max(std::max(lo.x - eye.x, eye.x - hi.x), 0.0f), dz = std::max(std::max(lo.z - eye.z, eye.z - hi.z), 0.0f);
            if (std::sqrt(dx * dx + dz * dz) < (p.range > 0 ? p.range : reach)) parts.push_back(p);
        }
    addTown(parts, city, town, eye, reach);
    char file[96];
    std::snprintf(file, sizeof file, "build_ny/ny_roofs_%s.bmp", name);
    if (!nyPicture(parts, eye, target, fov, file)) check(false, "picture written");
}
} // namespace

int main(int argc, char** argv) {
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    const Town town(city);
    NyDetail roofs, fronts;
    buildNyRoofs(city, net, roofs);
    buildNyFacades(city, net, fronts);

    std::printf("%zu houses\n", town.houses().size());
    check(town.houses().size() > 4000, "the layout's boxes were read as houses");
    check(nyCheck(roofs).all() == 0, "roofs: geometry is sound");
    check(nyCheck(fronts).all() == 0, "facades: geometry is sound");
    int bright = 0;
    for (const NyDetail* d : { &roofs, &fronts })
        for (const NyPart& p : d->parts)
            eachMesh(p, [&](const SimpleMeshData& m, bool glow) {
                if (!glow) for (const SimpleVertex& v : m.verts) bright += std::max(v.col.x, std::max(v.col.y, v.col.z)) > .86f;
            });
    check(bright == 0, "no tint over 0.85");

    // What it costs.
    const Load a = loadOf({ &roofs }), b = loadOf({ &fronts }), all = loadOf({ &roofs, &fronts });
    for (const auto& l : { std::make_pair("roofs", &a), std::make_pair("facades", &b), std::make_pair("both", &all) })
        std::printf("  %-8s in patches %zu, always %zu; worst in range %zu at (%.0f, %.0f), %zu meshes\n", l.first, l.second->total, l.second->always,
                    l.second->worst, l.second->at.x, l.second->at.z, l.second->calls);
    check(all.always < 150000, "tower tops under 150,000 triangles");
    check(all.total < 1000000, "everything else under 1,000,000 triangles");               // the copings are stones: docs/city/shapes.md
    check(all.worst < 80000, "under 80,000 triangles in range of any one place");

    std::vector<NewYork::Solid> solids = roofs.solids;
    solids.insert(solids.end(), fronts.solids.begin(), fronts.solids.end());
    size_t most = 0;
    int onRoad = 0;
    for (float x = -640; x <= 700; x += 20) for (float z = -980; z <= 980; z += 20) {
        size_t n = 0;
        for (const NewYork::Solid& s : solids) n += sq(std::max(std::fabs(s.center.x - x) - s.half.x, 0.0f)) + sq(std::max(std::fabs(s.center.z - z) - s.half.z, 0.0f)) < sq(95.0f);
        most = std::max(most, n);
    }
    for (const NewYork::Solid& s : solids)
        for (float i : { -1.0f, 1.0f }) for (float k : { -1.0f, 1.0f }) onRoad += Town::roadway(s.center.x + i * s.half.x, s.center.z + k * s.half.z);
    std::printf("  %zu solids, at most %zu within 95 m\n", solids.size(), most);
    check(most < 200, "solids leave room in the pool");
    check(onRoad == 0, "nothing solid on a roadway");

    // Where it is.
    std::vector<Quad> q = facesOf(roofs);
    { const std::vector<Quad> w = facesOf(fronts); q.insert(q.end(), w.begin(), w.end()); }
    int road = 0, deck = 0, low = 0;
    for (const Quad& f : q)
        for (const Vec3& v : f.v) {
            if (Town::roadway(v.x, v.z) && road++ < 5) std::printf("        over the road at %.1f %.1f %.1f\n", v.x, v.y, v.z);
            deck += city.decks().ceiling(v.x, v.z, -5.0f) < v.y;
            low += v.y < -0.02f;
        }
    check(road == 0, "nothing hangs over a roadway");
    check(deck == 0, "nothing in or over a highway deck");
    check(low == 0, "nothing under the ground");
    check(buried(q, town) == 0, "nothing inside a building, a tank or a stair head");
    check(floating(q, town) == 0, "everything is held up by a roof, a wall or the ground");
    check(covered(q, town) == 0, "no window or door is covered");
    int reserved = 0;
    for (const Quad& f : q)
        for (const NyBlock& k : city.blocks())
            if ((k.zone == NyZone::Park || k.zone == NyZone::Shore || k.zone == NyZone::Landmark) &&
                f.lo.x > k.x0 && f.hi.x < k.x1 && f.lo.z > k.z0 && f.hi.z < k.z1) ++reserved;
    check(reserved == 0, "park, shore and named sites are left alone");
    {
        NyDetail r2, f2;
        buildNyRoofs(city, net, r2);
        buildNyFacades(city, net, f2);
        check(same(roofs, r2) && same(fronts, f2), "the same twice running");
    }

    if (argc < 2 || std::strcmp(argv[1], "-nopic")) {
        const std::vector<const NyDetail*> ds = { &roofs, &fronts };
        struct Shot { const char* name; Vec3 eye, at; float fov, reach; };
        const Shot shots[] = {
            { "tenements", Vec3(425, 42, -900), Vec3(480, 14, -835), 60, 260 },
            { "brownstones", Vec3(-460, 32, -885), Vec3(-430, 11, -835), 60, 220 },
            { "midrise", Vec3(195, 86, -640), Vec3(265, 48, -585), 60, 320 },
            { "warehouses", Vec3(-475, 48, -565), Vec3(-440, 18, -505), 60, 260 },
            { "expressway", Vec3(-215, 9.0f, 239), Vec3(-120, 11, 250), 65, 400 },
            { "lantern", Vec3(-190, 150, -60), Vec3(80, 130, -60), 16, 900 },
            { "billboard", Vec3(-186, 20, 252), Vec3(-160, 16, 273), 60, 300 },
            { "avenue", Vec3(440.5f, 1.7f, -330), Vec3(446, 9, -285), 70, 420 },
            { "street", Vec3(-470, 1.7f, -802.5f), Vec3(-445, 8, -790), 70, 300 },
            { "loading", Vec3(-450, 1.7f, -477), Vec3(-436, 5, -488), 70, 300 },
            { "fifth", Vec3(-51.5f, 1.7f, -90), Vec3(-60, 22, -20), 70, 700 },
            { "uptown", Vec3(208, 1.7f, 660), Vec3(214, 12, 710), 70, 400 },
            { "crowns", Vec3(-190, 150, -60), Vec3(80, 95, -110), 50, 900 },
            { "skyline", Vec3(1100, 25, -100), Vec3(100, 75, -60), 36, 1700 },
            { "blind", Vec3(-560, 27, 188), Vec3(-500, 12, 180), 60, 260 } };
        for (const Shot& s : shots) if (argc < 2 || !std::strcmp(argv[1], s.name)) shoot(city, town, ds, s.name, s.eye, s.at, s.fov, s.reach);
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
