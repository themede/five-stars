// The dirt of New York (NyGrime.h): every kind is laid somewhere, a piece is whole and no
// larger than its place, none hangs over a hole in the ground, and there is not too much.
#include <cstdio>
#include <cmath>
#include <map>
#include "../src/world/NewYorkRender.h"
#include "../src/world/NyGrime.h"
#include "../src/world/NyParts.h"
using namespace pm;

static int g_bad = 0;
static void check(bool ok, const char* what) { if (!ok) ++g_bad; std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); }

int main() {
    RoadNet net; NewYork city; NewYork::layRoads(net); city.build(net);
    // The felt of the roofs, by squares of 8 m: what lies under it nobody sees.
    NyDetail detail; buildNyParts(city, net, detail);
    std::map<std::pair<int, int>, std::vector<std::pair<Vec3, Vec3>>> felt;
    auto square = [](float x) { return (int)std::floor(x / 8.0f); };
    for (const NyPart& p : detail.parts) {
        const SimpleMeshData& m = p.skin[(int)NySkin::Roofing];
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const Vec3 &a = m.verts[m.idx[i]].pos, &b = m.verts[m.idx[i + 1]].pos, &c = m.verts[m.idx[i + 2]].pos;
            if (m.verts[m.idx[i]].nrm.y < .9f) continue;
            const Vec3 lo = minV(a, minV(b, c)), hi = maxV(a, maxV(b, c));
            if (std::min(hi.x - lo.x, hi.z - lo.z) < 2.6f) continue;          // tar along a lap, a patch: newer than the marks
            for (int x = square(lo.x); x <= square(hi.x); ++x) for (int z = square(lo.z); z <= square(hi.z); ++z) felt[{ x, z }].push_back({ lo, hi });
        }
    }
    size_t buried = 0;
    size_t kinds[7] = {}, whole = 0, all = 0, away = 0, overHole = 0, loud = 0, adrift = 0;
    auto count = [&](const SimpleMeshData& m, const NyBlock* b, const std::vector<NyRect>& holes) {
        if (m.verts.size() % 4 || m.idx.size() != m.verts.size() / 4 * 6) check(false, "pieces are quads");
        for (size_t i = 0; i + 3 < m.verts.size(); i += 4) {
            const SimpleVertex* v = &m.verts[i];
            const int k = (int)std::floor(v[0].col.x);
            ++all;
            if (k < 0 || k > 6) continue;
            ++kinds[k];
            const Vec3 across = v[1].pos - v[0].pos, down = v[3].pos - v[0].pos;
            const float w = length(across), h = length(down);
            whole += std::fabs(w - v[0].col.y) < .02f && std::fabs(h - v[0].col.z) < .02f && w > .05f && h > .05f && dot(cross(across, down), v[0].nrm) * dot(v[0].nrm, v[0].nrm) != 0;
            for (int c = 0; c < 4; ++c) loud += v[c].tan[0] < 0;
            if (!b) continue;
            for (int c = 0; c < 4; ++c)
                if (v[c].pos.x < b->px0 - 1.2f || v[c].pos.x > b->px1 + 1.2f || v[c].pos.z < b->pz0 - 1.2f || v[c].pos.z > b->pz1 + 1.2f) { ++away; break; }
            const Vec3 mid = (v[0].pos + v[2].pos) * .5f;
            if (k == (int)Grime::Skirt && mid.y < .02f) {
                // Dust on the pavement lies at the foot of something: its thick edge is not out in the open.
                float to = 1e9f;
                for (const NyBox& x : b->boxes) {
                    if (x.center.y - x.half.y > .1f || x.center.y + x.half.y < .1f) continue;
                    to = std::min(to, std::max(std::max(std::fabs(mid.x - x.center.x) - x.half.x, std::fabs(mid.z - x.center.z) - x.half.z), 0.0f));
                }
                const float rim = std::min(std::min(mid.x - b->px0, b->px1 - mid.x), std::min(mid.z - b->pz0, b->pz1 - mid.z));
                adrift += to > .5f && rim > .8f;
            }
            if (k == (int)Grime::Pond)
                for (const auto& f : felt[{ square(mid.x), square(mid.z) }])
                    if (mid.x > f.first.x && mid.x < f.second.x && mid.z > f.first.z && mid.z < f.second.z && f.first.y > mid.y && f.first.y < mid.y + .3f) { ++buried; break; }
            if (mid.y < .1f) for (const NyRect& r : holes) if (mid.x > r.x0 && mid.x < r.x1 && mid.z > r.z0 && mid.z < r.z1) { ++overHole; break; }
        }
    };
    int n = 0, washed = 0, blocks = 0;
    for (const NyBlock* b : city.allBlocks()) {
        std::vector<NyRect> holes;
        for (const NyRect& r : city.cuts()) if (r.x1 > b->px0 && r.x0 < b->px1 && r.z1 > b->pz0 && r.z0 < b->pz1) holes.push_back(r);
        NewYorkRender::Chunk made;
        NewYorkRender::bakeFar(*b, city.cuts(), net, n++, made);
        const SimpleMeshData& out = made.dirt;
        ++blocks; washed += out.verts.empty();
        if (g_bad > 5) break;
        const int before = g_bad;
        count(out, b, holes);
        if (g_bad == before) continue;
        std::printf("    block at %.0f %.0f\n", b->x0, b->z0);
    }
    SimpleMeshData oil;
    NyGrime::roads(net, [&](const Vec3&) -> SimpleMeshData& { return oil; });
    count(oil, nullptr, {});
    // A wall of its own: 12 by 9 m, standing on the ground, and one nobody can see.
    SimpleMeshData wall, seen, unseen;
    SimpleVertex v; v.nrm = Vec3(0, 0, -1);
    for (int c = 0; c < 4; ++c) { v.pos = Vec3(c == 1 || c == 2 ? 0.f : 12.f, c > 1 ? 9.f : 0.f, 5); wall.verts.push_back(v); }
    wall.idx = { 0, 1, 2, 0, 2, 3 };
    NyGrime(seen).walls(wall, [](const Vec3&) { return false; });
    NyGrime(unseen).walls(wall, [](const Vec3&) { return true; });
    float low = 1e9f, high = -1e9f;
    for (const SimpleVertex& q : seen.verts) if ((int)q.col.x == (int)Grime::Foot) { low = std::min(low, q.pos.y); high = std::max(high, q.pos.y); }
    check(!seen.verts.empty() && unseen.verts.empty(), "a wall in the open gets its splash, a hidden one nothing");
    check(std::fabs(low) < .01f && high < 1.0f, "the splash stands on the ground and stays under a metre");
    count(seen, nullptr, {});
    static const char* names[] = { "skirt", "foot", "streak", "oil", "gum", "stain", "pond" };
    for (int k = 0; k < 7; ++k) std::printf("        %-7s %7zu\n", names[k], kinds[k]);
    std::printf("        %zu pieces, %.1f MB on the card, %d of %d blocks have none\n", all, all * (4 * 40 + 24) / 1048576.0, washed, blocks);
    bool every = true;
    for (size_t k : kinds) every = every && k > 0;
    check(every, "every kind is laid somewhere");
    check(whole == all, "each piece knows its own size");
    check(away == 0, "a block's dirt stays on the block");
    check(overHole == 0, "none hangs over a hole in the ground");
    check(adrift == 0, "dust on the pavement lies at a wall, a step or a kerb");
    check(buried == 0, "no tide mark of a roof lies under its felt");
    check(loud == 0, "amounts are between nothing and full");
    check(all < 400000, "fewer than 400 thousand pieces");
    std::printf("%d failed\n", g_bad);
    return g_bad != 0;
}
