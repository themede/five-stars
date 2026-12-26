// What New York is made of: square metres of every surface, in the parts made by hand and in the
// blocks; and that no surface is made for nothing. `ny_surfaces rooms [word]` lists the rooms and `ny_surfaces blocks` the blocks, to find a place for a photograph;
// `ny_surfaces where plaster` says in which part of the city, and how high, a surface lies flat.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include "../src/world/NyParts.h"
#include "../src/world/NyWalks.h"
#include "../src/world/Roads.h"
using namespace pm;

static const char* names[] = { "brick", "stone", "plaster", "metal", "wood", "pavement", "asphalt", "grass",
                              "terrazzo", "carpet", "lino", "walltile", "roofing", "brownstone", "facebrick", "hexes", "sand", "soil",
                              "burnt", "orange", "white", "ironspot", "roman", "granite", "redgranite", "rockface", "marble", "travertine", "terracotta", "board", "pebbled",
                              "old walk", "dark walk", "bluestone", "clapboard", "shingles", "vinyl", "planks", "staves", "ironwork", "patina", "bronze", "spangled", "zinc sheet", "tread plate",
    "kerbstone", "silver roof", "ballast", "stucco", "cinder block", "hoarding", "awning cloth", "enamel", "sign board", "sheet lino", "herringbone", "pressed tin", "drop ceiling", "hex mosaic" };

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
    if (argc > 1) {
        for (const NyRoom& r : d.rooms)
            if (argc < 3 || std::strstr(r.name, argv[2]))
                std::printf("%-30s x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f\n", r.name, r.lo.x, r.hi.x, r.lo.y, r.hi.y, r.lo.z, r.hi.z);
        return 0;
    }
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
            if (k.roof) roofs += 4. * k.half.x * k.half.z, floor[(int)nyRoof(k).skin] += 4. * k.half.x * k.half.z;
        }
    // The pavements, the hatches in them and the kerbs, as NewYorkRender lays them.
    uint32_t id = 0;
    for (const NyBlock* b : city.allBlocks()) {
        const uint32_t n = id++;
        if (b->zone == NyZone::Shore) continue;
        floor[(int)NySkin::TreadPlate] += 1.65 * (double)nyHatches(*b).size();
        for (const NyEdges::Run& r : NyEdges(*b, net).runs()) floor[(int)NySkin::KerbStone] += .2 * r.len;
        const Vec3 c(0.5f * (b->px0 + b->px1), 0.012f, 0.5f * (b->pz0 + b->pz1));
        const std::vector<float> cx = nyStretches(b->px0, b->px1, 51u + n), cz = nyStretches(b->pz0, b->pz1, 52u + n);
        for (size_t i = 0; i + 1 < cx.size(); ++i)
            for (size_t k = 0; k + 1 < cz.size(); ++k) floor[(int)nyWalk(b->zone, c, Vec3(cx[i], 0, cz[k])).skin] += (cx[i + 1] - cx[i]) * (cz[k + 1] - cz[k]);
    }
    for (int s = 0; s < (int)NySkin::Count; ++s)
        std::printf("%-10s parts: up %9.0f  other %9.0f   blocks: walls %9.0f m2\n", names[s], floor[s], wall[s], boxes[s]);
    size_t meshes = 0;
    for (const NyPart& p : d.parts) for (const SimpleMeshData& m : p.skin) meshes += !m.idx.empty();
    std::printf("roofs of the blocks %.0f m2, %zu rooms, %zu parts of %zu meshes\n", roofs, d.rooms.size(), d.parts.size(), meshes);
    // A tile nothing wears is memory for nothing. Three thousand square metres is a station's floor;
    // the small tiles of things seen from a step away, from the metals on, need less.
    int idle = 0;
    for (int s = 0; s < (int)NySkin::Count; ++s) {
        const double worn = floor[s] + wall[s] + boxes[s], least = s < (int)NySkin::Ironwork ? 3000 : 400;
        if (worn < least && s != (int)NySkin::Soil) { ++idle;          // the soil is the tile of the ground, loaded anyway
            std::printf("  FAIL  hardly anything wears %s (%.0f m2)\n", names[s], worn); }
    }
    std::printf("%d failed\n", idle);
    return idle ? 1 : 0;
}
