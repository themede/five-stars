// cost.cpp - how much geometry all the parts of New York hold, and how much of it is drawn
// from a few places. Links with a library made by tools/shapes/tests.sh lib <name>:
//   bash tools/shapes/tests.sh cost <name>
#include "../../src/world/NewYork.h"
#include "../../src/world/NyParts.h"
#include "../../src/world/Roads.h"
#include <cstdio>
using namespace pm;


int main(int argc, char**) {
    RoadNet net; NewYork city; NewYork::layRoads(net); city.build(net);
    NyDetail d; buildNyParts(city, net, d);
    struct Place { const char* name; Vec3 at; size_t tris, verts, meshes; } place[] = {
        { "row houses", { -500, 2, -801 } }, { "tenements", { 500, 2, -641 } }, { "under the drive", { 700, 2, -380 } },
        { "midtown", { -62, 2, -60 } }, { "Kings beach", { 2200, 2, -820 } }, { "Kings houses", { 2260, 2, 672 } },
        { "Meridian Avenue", { 2280, 2, 1330 } }, { "the airfield", { 2640, 2, 1830 } } };
    size_t bySkin[(int)NySkin::Count] = {};
    size_t verts = 0, idx = 0, meshes = 0;
    for (const NyPart& p : d.parts) {
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
        size_t v = 0, t = 0, n = 0;
        auto add = [&](const SimpleMeshData& m) {
            if (m.idx.empty()) return;
            ++n; v += m.verts.size(); t += m.idx.size() / 3;
            for (const SimpleVertex& q : m.verts) { lo = minV(lo, q.pos); hi = maxV(hi, q.pos); }
        };
        for (int s = 0; s < (int)NySkin::Count; ++s) { add(p.skin[s]); bySkin[s] += p.skin[s].idx.size() / 3; }
        add(p.glow);
        verts += v; idx += 3 * t; meshes += n;
        for (Place& q : place) {
            const Vec3 c(clampf(q.at.x, lo.x, hi.x), clampf(q.at.y, lo.y, hi.y), clampf(q.at.z, lo.z, hi.z));
            if (n && (p.range <= 0 || length(c - q.at) < p.range)) { q.tris += t; q.verts += v; q.meshes += n; }
        }
    }
    std::printf("all parts: %zu vertices, %zu triangles, %zu meshes, %.1f MB\n", verts, idx / 3, meshes, (verts * sizeof(SimpleVertex) + idx * 4) / 1048576.0);
    for (const Place& q : place) std::printf("  %-16s %8.0f thousand triangles in %zu meshes within their range\n", q.name, q.tris / 1000.0, q.meshes);
    if (argc > 1) for (int s = 0; s < (int)NySkin::Count; ++s) std::printf("skin %3d %9zu\n", s, bySkin[s]);
    return 0;
}
