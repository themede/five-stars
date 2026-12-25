// street_scenes_things.cpp - every model of the small scenes, looked over and painted.
//   bash build_ny/scenes/go.sh street_scenes_things
#include "ny_view.h"
#include "../src/world/NyScenesThings.h"
#include "../src/world/NyHarbourKit.h"
using namespace pm;

int main() {
    NyScenesThings all;
    std::vector<NyPart> parts;
    int empty = 0, unranged = 0, heavy = 0, skins = 0;
    for (int i = 0; i < kSceneThings; ++i) {
        const NyPart& p = all.models[(size_t)i].part;
        if (p.empty()) { ++empty; std::printf("  nothing made for %d\n", i); }
        unranged += p.range < 10 || p.range > 200;
        if (p.tris() > 12000) { ++heavy; std::printf("  %d has %zu triangles\n", i, p.tris()); }
        int n = !p.glow.idx.empty();
        for (const SimpleMeshData& m : p.skin) n += !m.idx.empty();
        skins += n > 4;
        parts.push_back(p);
    }
    const NyFaults f = nyCheck(parts);
    // Sheets of twenty, big things apart from what is held.
    std::vector<std::pair<float, int>> order;
    for (int i = 0; i < kSceneThings; ++i) { Vec3 lo, hi; parts[(size_t)i].bounds(lo, hi); order.push_back({ std::max({ hi.x - lo.x, hi.y - lo.y, hi.z - lo.z }), i }); }
    std::sort(order.begin(), order.end());
    for (size_t s = 0; s * 20 < order.size(); ++s) {
        std::vector<NyPart> sheet(1);
        for (size_t k = 0; k < 20 && s * 20 + k < order.size(); ++k) {
            const NyPart& p = parts[(size_t)order[s * 20 + k].second];
            Vec3 lo, hi; p.bounds(lo, hi);
            const float g = 1.7f / std::max(order[s * 20 + k].first, .01f);
            const Vec3 c = (lo + hi) * .5f, to(-4.0f + 2.0f * (float)(k % 5), 3.0f - 2.0f * (float)(k / 5), 0);
            Mat4 m = matFromQuatPos(Quat::rotX(.35f) * Quat::rotY(.5f), Vec3());
            for (int r = 0; r < 3; ++r) for (int q = 0; q < 3; ++q) m.m[r][q] *= g;
            const Vec3 at = to - transformPoint(m, c);
            m.m[3][0] = at.x; m.m[3][1] = at.y; m.m[3][2] = at.z;
            nykit::append(sheet[0], p, m);
        }
        char file[80];
        std::snprintf(file, 80, "build_ny/scenes/things_%zu.bmp", s);
        nyPicture(sheet, Vec3(0, .2f, 14), Vec3(0, 0, 0), 34, file);
        std::printf("  %s:", file);
        for (size_t k = 0; k < 20 && s * 20 + k < order.size(); ++k) std::printf(" %d", order[s * 20 + k].second);
        std::printf("\n");
    }
    const int failed = (empty > 0) + (unranged > 0) + (heavy > 0) + (f.all() > 0) + (skins > 0);
    std::printf("%d models; empty %d, without a range %d, too heavy %d, too many draws %d, faults %d\n5 checks, %d failed\n", kSceneThings, empty, unranged, heavy, skins, f.all(), failed);
    return failed != 0;
}
