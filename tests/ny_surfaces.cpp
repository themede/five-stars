// What New York is made of: square metres of every surface, in the parts made by hand and in the
// blocks; and that no surface is made for nothing. `ny_surfaces rooms [word]` lists the rooms and `ny_surfaces blocks` the blocks, to find a place for a photograph;
// `ny_surfaces where plaster` says in which part of the city, and how high, a surface lies flat.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include "../src/world/NyParts.h"
#include "../src/world/NyKinds.h"
#include "../src/world/NyWalks.h"
#include "../src/world/NyEdges.h"
#include "../src/world/Roads.h"
using namespace pm;

static const char* names[] = { "brick", "stone", "plaster", "metal", "wood", "pavement", "asphalt", "grass",
                              "terrazzo", "carpet", "lino", "walltile", "roofing", "brownstone", "facebrick", "hexes", "sand", "soil",
                              "burnt", "orange", "white", "ironspot", "roman", "granite", "redgranite", "rockface", "marble", "travertine", "terracotta", "board", "pebbled",
                              "old walk", "dark walk", "bluestone", "clapboard", "shingles", "vinyl", "planks", "staves", "ironwork", "patina", "bronze", "spangled", "zinc sheet", "tread plate",
    "kerbstone", "silver roof", "ballast", "stucco", "cinder block", "hoarding", "awning cloth", "enamel", "sign board", "sheet lino", "herringbone", "pressed tin", "drop ceiling", "hex mosaic",
    "varnished", "softwood", "brushed steel", "chrome", "gold leaf", "paper", "linen", "hide", "roof shingle", "brick paving", "moulded",
    "steel paint", "wall paint", "striped paper", "damask", "rust", "velvet", "slates", "pier timber", "road slab", "wet sand", "setts", "roll gate",
    "screed", "black marble", "green marble", "quarry tile", "figured carpet", "bright copper", "black rubber", "wicker", "wainscot", "dressed stone", "brush paint",
    "floor strip", "rug field", "baize", "slate board", "burlap", "siena marble", "rose marble", "plywood", "tarpaulin",
    "woods", "rivet plate", "quilted steel", "black bag", "pavers", "gravel", "corrugated" };

void coats(const NyDetail& d, int s, size_t most) {
    struct Coat { double area = 0, best = 0; Vec3 at; };
    std::map<int, Coat> all;
    for (const NyPart& p : d.parts) {
        const SimpleMeshData& m = p.skin[s];
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const SimpleVertex& a = m.verts[m.idx[i]];
            const double area = .5 * length(cross(m.verts[m.idx[i + 1]].pos - a.pos, m.verts[m.idx[i + 2]].pos - a.pos));
            auto step = [](float v) { return (int)(std::sqrt(std::max(v, 0.0f)) * 12 + .5f); };
            Coat& c = all[step(a.col.x) * 10000 + step(a.col.y) * 100 + step(a.col.z) + (a.nrm.y > .7f ? 1000000 : 0)];
            c.area += area;
            if (area > c.best) c.best = area, c.at = a.pos;
        }
    }
    std::vector<std::pair<double, int>> order;
    for (const auto& c : all) order.push_back({ -c.second.area, c.first });
    std::sort(order.begin(), order.end());
    auto back = [](int v) { return v * v / 144.0f; };
    for (size_t i = 0; i < order.size() && i < most; ++i) {
        const int k = order[i].second; const Coat& c = all[k];
        std::printf("  %-10s %8.0f m2 %s  %.2f %.2f %.2f   at %.0f %.1f %.0f\n", names[s], c.area, k >= 1000000 ? "up  " : "wall", back(k / 10000 % 100), back(k / 100 % 100), back(k % 100), c.at.x, c.at.y, c.at.z);
    }
}

// What the triangles of a thing add up to that a car can knock out of the mesh: how many, and where they lie.
static std::map<std::pair<float, float>, Vec3> ofThings(NyPart& p, size_t& tris) {
    std::map<std::pair<float, float>, Vec3> sum;
    for (const NyPart::Own& o : p.owned) {
        const SimpleMeshData& m = p.sheet(o.sheet);
        for (uint32_t i = o.first; i < o.first + o.count; ++i)
            sum[{ o.foot.x, o.foot.z }] += i < m.idx.size() ? m.verts[m.idx[i]].pos - Vec3(o.foot.x, 0, o.foot.z) : Vec3(1e6f, 0, 0);
        tris += o.count / 3;
    }
    return sum;
}

int main(int argc, char** argv) {
    RoadNet net; NewYork city; NewYork::layRoads(net); city.build(net);
    NyDetail d; buildNyParts(city, net, d);
    if (argc > 1 && !std::strcmp(argv[1], "blocks")) {
        for (const NyBlock* b : city.allBlocks()) std::printf("zone %2d  x %.0f..%.0f z %.0f..%.0f  top %.0f  boxes %zu\n", (int)b->zone, b->x0, b->x1, b->z0, b->z1, b->top, b->boxes.size());
        return 0;
    }
    if (argc > 1 && !std::strcmp(argv[1], "floors")) {
        // Square metres of floor in every room, by surface.
        std::map<std::pair<int, std::string>, double> in;
        for (const NyPart& p : d.parts)
            for (int s = 0; s < (int)NySkin::Count; ++s) {
                const SimpleMeshData& m = p.skin[s];
                for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                    const Vec3 &a = m.verts[m.idx[i]].pos, &b = m.verts[m.idx[i + 1]].pos, &c = m.verts[m.idx[i + 2]].pos;
                    if (m.verts[m.idx[i]].nrm.y < .9f) continue;
                    const Vec3 o = (a + b + c) * (1.0f / 3);
                    for (const NyRoom& r : d.rooms)
                        if (o.x > r.lo.x && o.x < r.hi.x && o.z > r.lo.z && o.z < r.hi.z && std::fabs(o.y - r.lo.y) < .2f) {
                            in[{ s, r.name }] += .5 * length(cross(b - a, c - a));
                            break;
                        }
                }
            }
        for (const auto& k : in) if (k.second > 12) std::printf("%-10s %7.0f  %s\n", names[k.first.first], k.second, k.first.second.c_str());
        return 0;
    }
    if (argc > 2 && !std::strcmp(argv[1], "where")) {
        std::map<std::pair<int, int>, std::pair<double, double>> at;       // cells of 400 m: near the ground, above it
        for (const NyPart& p : d.parts)
            for (int s = 0; s < (int)NySkin::Count; ++s) {
                if (std::strcmp(names[s], argv[2])) continue;
                const SimpleMeshData& m = p.skin[s];
                for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                    const Vec3 &a = m.verts[m.idx[i]].pos, &b = m.verts[m.idx[i + 1]].pos, &c = m.verts[m.idx[i + 2]].pos;
                    if (m.verts[m.idx[i]].nrm.y < .7f) continue;
                    auto& q = at[{ (int)std::floor(a.x / 400), (int)std::floor(a.z / 400) }];
                    (a.y < 2.5f ? q.first : q.second) += .5 * length(cross(b - a, c - a));
                    if (argc > 3 && (int)std::floor(a.x / 400) * 400 == std::atoi(argv[3]) && .5 * length(cross(b - a, c - a)) > 40) std::printf("  at %.0f %.2f %.0f  %.0f m2  tint %.2f %.2f %.2f\n", a.x, a.y, a.z, .5 * length(cross(b - a, c - a)), m.verts[m.idx[i]].col.x, m.verts[m.idx[i]].col.y, m.verts[m.idx[i]].col.z);
                }
            }
        for (const auto& k : at) std::printf("x %6d z %6d   below 2.5 m %8.0f   above %8.0f m2\n", k.first.first * 400, k.first.second * 400, k.second.first, k.second.second);
        return 0;
    }
    if (argc > 1 && std::strcmp(argv[1], "paint")) {
        for (const NyRoom& r : d.rooms)
            if (argc < 3 || std::strstr(r.name, argv[2]))
                std::printf("%-30s x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f\n", r.name, r.lo.x, r.hi.x, r.lo.y, r.hi.y, r.lo.z, r.hi.z);
        return 0;
    }
    // As the game does before a part goes to the card: see NyKinds.h.
    size_t before = 0, things = 0, astray = 0, trisWas = 0, trisNow = 0;
    for (NyPart& p : d.parts) {
        size_t in = 0, asked = 0;
        for (const SimpleMeshData& m : p.skin) {
            before += !m.idx.empty();
            for (size_t i = 0; i < m.verts.size(); i += 5) { ++asked; in += nyIndoors(d.rooms, m.verts[i].pos); }
        }
        const auto was = ofThings(p, trisWas);
        nySettle(p, p.clean || (asked && in * 10 > asked * 6));
        const auto now = ofThings(p, trisNow);
        for (const auto& t : was) { ++things; const auto n = now.find(t.first); astray += n == now.end() || length(n->second - t.second) > .05f; }
    }
    // paint <surface>: the colours it is worn in, the largest first, and where to look at each.
    if (argc > 1) { for (int s = 0; s < (int)NySkin::Count; ++s) if (argc > 2 && !std::strcmp(names[s], argv[2])) coats(d, s, 40); return 0; }
    double floor[(int)NySkin::Count] = {}, wall[(int)NySkin::Count] = {};
    for (const NyPart& p : d.parts)
        for (int s = 0; s < (int)NySkin::Count; ++s) {
            const SimpleMeshData& m = p.skin[s];
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const SimpleVertex& a = m.verts[m.idx[i]];
                const Vec3 n = cross(m.verts[m.idx[i + 1]].pos - a.pos, m.verts[m.idx[i + 2]].pos - a.pos);
                (a.nrm.y > .7f ? floor : wall)[s] += .5 * length(n);
            }
        }
    double boxes[(int)NySkin::Count] = {}, roofs = 0;
    for (const NyBlock* b : city.allBlocks())
        for (const NyBox& k : b->boxes) {
            if (!k.drawn) continue;
            boxes[(int)k.skin] += 8. * k.half.y * (k.half.x + k.half.z);
            if (k.half.y < .02f) { floor[(int)k.skin] += 4. * k.half.x * k.half.z; continue; }
            if (k.roof) roofs += 4. * k.half.x * k.half.z, floor[(int)nyRoof(k).skin] += 4. * k.half.x * k.half.z;
        }
    // The pavements, the hatches in them and the kerbs, as NewYorkRender lays them.
    uint32_t id = 0;
    for (const NyBlock* b : city.allBlocks()) {
        const uint32_t n = id++;
        if (b->zone == NyZone::Shore) continue;
        floor[(int)NySkin::TreadPlate] += 1.65 * (double)nyHatches(*b).size();
        const NyEdges edges(*b, net);
        for (const NyEdges::Run& r : edges.runs()) floor[(int)NySkin::KerbStone] += .2 * r.len;
        const Vec3 c(0.5f * (b->px0 + b->px1), 0.012f, 0.5f * (b->pz0 + b->pz1));
        const std::vector<float> cx = nyStretches(b->px0, b->px1, 51u + n), cz = nyStretches(b->pz0, b->pz1, 52u + n);
        for (size_t i = 0; i + 1 < cx.size(); ++i)
            for (size_t k = 0; k + 1 < cz.size(); ++k) floor[(int)nyWalk(b->zone, c, Vec3(cx[i], 0, cz[k])).skin] += (cx[i + 1] - cx[i]) * (cz[k + 1] - cz[k]);
    }
    for (int s = 0; s < (int)NySkin::Count; ++s)
        std::printf("%-10s parts: up %9.0f  other %9.0f   blocks: walls %9.0f m2\n", names[s], floor[s], wall[s], boxes[s]);
    size_t meshes = 0;
    for (const NyPart& p : d.parts) for (const SimpleMeshData& m : p.skin) meshes += !m.idx.empty();
    std::printf("roofs of the blocks %.0f m2, %zu rooms, %zu parts of %zu meshes (%zu as they were made)\n", roofs, d.rooms.size(), d.parts.size(), meshes, before);
    // A tile nothing wears is memory for nothing. Three thousand square metres is a station's floor;
    // the small tiles of floors and of things seen from a step away need less.
    int idle = 0;
    std::printf("%zu things to knock down, %zu triangles before the sorting, %zu after\n", things, trisWas, trisNow);
    if (!things || astray || trisWas != trisNow) { ++idle; std::printf("  FAIL  %zu things lost their own triangles in the sorting\n", astray); }
    for (int s = 0; s < (int)NySkin::Count; ++s) {
        const double worn = floor[s] + wall[s] + boxes[s], least = s < (int)NySkin::Ironwork ? 3000 : s < (int)NySkin::Varnished ? 180 :
            s == (int)NySkin::Wicker || s == (int)NySkin::SlateBoard || s == (int)NySkin::BlackBag || s == (int)NySkin::QuiltSteel ? 5 : 30;          // things one meets close by
        if (worn < least && s != (int)NySkin::Soil && s != (int)NySkin::SteelPaint) { ++idle;          // the soil is the tile of the ground, loaded anyway; all plain metal wears steel paint
            std::printf("  FAIL  hardly anything wears %s (%.0f m2)\n", names[s], worn); }
    }
    // What the plain surfaces are still worn for: the next to get one of their own.
    for (NySkin s : { NySkin::Plaster, NySkin::Stone, NySkin::Wood, NySkin::Pavement, NySkin::Asphalt, NySkin::Enamel, NySkin::Moulded, NySkin::Lino, NySkin::Grass }) coats(d, (int)s, 14);
    std::printf("%d failed\n", idle);
    return idle ? 1 : 0;
}
