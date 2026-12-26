// The lawns, shrubs and hedges of the whole city, without a graphics card: that every
// green ball and box out of doors was found, that the soil closes the edge of every lawn
// and stays off what is laid across it, and that a block is painted fast enough to be
// asked for while somebody drives past.
// `ny_lawns where` lists the places with most of them, for a photograph;
// `ny_lawns map x z [blocks]` writes what is painted there as pictures (ny_lawns_*.ppm).
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include "../src/world/NyLawns.h"
#include "../src/world/NyLandmarksB.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
using namespace pm;

namespace {
int failed = 0;
void check(bool ok, const char* what, const char* more = "") { std::printf("  %s  %s %s\n", ok ? "ok  " : "FAIL", what, more); failed += !ok; }
double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
}

int main(int argc, char** argv) {
    RoadNet net; NewYork city; NewYork::layRoads(net); city.build(net);
    NyDetail d; buildNyParts(city, net, d);
    char s[256];

    size_t before = 0, after = 0;
    for (const NyPart& p : d.parts) before += p.skin[(int)NySkin::Grass].idx.size() / 3;
    double t0 = now();
    NyGreenery g; g.take(d);
    const double tookGreen = now() - t0;
    for (const NyPart& p : d.parts) after += p.skin[(int)NySkin::Grass].idx.size() / 3;
    std::snprintf(s, sizeof s, "(%zu shrubs, %zu hedges, %zu sheets of lawn; %zu green triangles, %zu left; %.2f s)", g.shrubs.size(), g.rows.size(), g.sheets.size(), before, after, tookGreen);
    check(g.shrubs.size() > 12000 && g.rows.size() > 500, "green balls and boxes are found", s);
    {
        NyGreenery again; again.take(d);
        check(again.shrubs.empty() && again.rows.empty(), "and none is left behind");
        bool good = true;
        for (const NyShrub& q : g.shrubs) good = good && q.half.x > 0.04f && q.half.x < 3.3f && q.half.y < 4.5f && std::isfinite(q.c.x + q.c.y + q.c.z) && q.tint.x > 0.4f;
        for (const NyGreenery::Row& r : g.rows) good = good && r.high > 0.2f && r.half > 0.05f && lengthXZ(r.b - r.a) > 0.15f;
        check(good, "each of a size a plant can have");
        bool room = false;
        for (const NyShrub& q : g.shrubs) room = room || nyIndoors(d.rooms, q.c);
        check(!room, "none of them in a room");
    }

    if (argc > 1 && !std::strcmp(argv[1], "where")) {
        std::map<std::pair<int, int>, std::pair<int, Vec3>> at;
        auto cell = [](const Vec3& p) { return std::make_pair((int)std::floor(p.x / 50), (int)std::floor(p.z / 50)); };
        for (const NyShrub& q : g.shrubs) { auto& c = at[cell(q.c)]; ++c.first; c.second = q.c; }
        for (const auto& c : at) if (c.second.first > 14) std::printf("shrubs %3d about %.1f %.2f %.1f\n", c.second.first, c.second.second.x, c.second.second.y, c.second.second.z);
        at.clear();
        for (const NyGreenery::Row& q : g.rows) { auto& c = at[cell(q.a)]; ++c.first; c.second = q.a; }
        for (const auto& c : at) if (c.second.first > 3) std::printf("rows %3d about %.1f %.2f %.1f\n", c.second.first, c.second.second.x, c.second.second.y, c.second.second.z);
        std::map<std::pair<int, int>, std::pair<float, Vec3>> lawn;
        for (const NyGreenery::Sheet& q : g.sheets) { auto& c = lawn[cell(q.p[0])]; c.first += 0.5f * length(cross(q.p[1] - q.p[0], q.p[2] - q.p[0])); c.second = q.p[0]; }
        for (const auto& c : lawn) if (c.second.first > 60) std::printf("lawn %5.0f m2 about %.1f %.2f %.1f\n", c.second.first, c.second.second.x, c.second.second.y, c.second.second.z);
        return 0;
    }

    NyLawns lawns;
    lawns.build(city, d, g.sheets, d.greens.empty() ? NyRect{ 0, 0, 0, 0 } : d.greens[0].lawn);
    std::snprintf(s, sizeof s, "(%.0f m2, %.1f MB kept, %.2f s; %s)", lawns.area(), (double)lawns.bytes() / 1048576.0, lawns.buildSeconds(), lawns.times().c_str());
    check(lawns.area() > 700000 && lawns.bytes() < 60u << 20, "the lawns are known", s);

    if (argc > 3 && !std::strcmp(argv[1], "map")) {
        const int n = argc > 4 ? std::atoi(argv[4]) : 3, bx = (int)std::floor(std::atof(argv[2]) / 16.0) - n / 2, bz = (int)std::floor(std::atof(argv[3]) / 16.0) - n / 2;
        const int W = n * NyLawns::kCells;
        std::vector<uint8_t> a((size_t)W * W * 3, 0), b(a);
        NyLawns::Block o;
        for (int z = 0; z < n; ++z) for (int x = 0; x < n; ++x) {
            lawns.bake(bx + x, bz + z, o);
            for (int j = 0; j < 64; ++j) for (int i = 0; i < 64; ++i) {
                const size_t q = ((size_t)(W - 1 - z * 64 - j) * W + (size_t)(x * 64 + i)) * 3, k = (size_t)(j * 64 + i) * 4;
                const float path = o.c0[k] / 32767.0f * 1.5f, ds = o.c0[k + 2] / 32767.0f * 2.0f, high = o.c0[k + 3] / 32767.0f * 16.0f;
                const float in = path > -0.03f ? 1.0f : 0.0f, turf = o.c1[k] / 255.0f;
                a[q] = (uint8_t)(255 * (in ? lerpf(0.40f, 0.20f, turf) + 0.4f * (ds < 0.15f) : 0.7f)); a[q + 1] = (uint8_t)(255 * (in ? lerpf(0.27f, 0.55f, turf) : 0.7f)); a[q + 2] = (uint8_t)(255 * (in ? 0.12f + 0.5f * o.c1[k + 3] / 255.0f : 0.7f));
                b[q] = b[q + 1] = b[q + 2] = (uint8_t)clampf(high * 1000.0f + 100.0f, 0.0f, 255.0f);
                const int t = (j / 8) * 8 + i / 8;
                if ((i % 8 == 0 || j % 8 == 0)) b[q + (o.kind[t] == NyLawns::Kind::Edge ? 0 : o.kind[t] == NyLawns::Kind::Whole ? 1 : 2)] = 255;
            }
        }
        const char* names[2] = { "ny_lawns_cover.ppm", "ny_lawns_height.ppm" };
        for (int k = 0; k < 2; ++k)
            if (FILE* f = std::fopen(names[k], "wb")) { std::fprintf(f, "P6\n%d %d\n255\n", W, W); std::fwrite(k ? b.data() : a.data(), 1, a.size(), f); std::fclose(f); }
        return 0;
    }

    // ---- every block there is
    size_t blocks = 0, whole = 0, edge = 0, bad = 0, high = 0, low = 0, gaps = 0, rims = 0, inside = 0, over = 0;
    double grown = 0, worst = 0, spent = 0;
    NyLawns::Block o;
    for (int bz = -120; bz < 150; ++bz) for (int bx = -60; bx < 300; ++bx) {
        if (!lawns.has(bx, bz)) continue;
        t0 = now();
        lawns.bake(bx, bz, o);
        const double t = now() - t0;
        spent += t; worst = std::max(worst, t);
        ++blocks;
        for (int k = 0; k < 64; ++k) { whole += o.kind[k] == NyLawns::Kind::Whole; edge += o.kind[k] == NyLawns::Kind::Edge; }
        for (int j = 0; j < 64; ++j) for (int i = 0; i < 64; ++i) {
            const size_t k = (size_t)(j * 64 + i) * 4;
            const float path = o.c0[k] / 32767.0f * 1.5f, land = o.c0[k + 3] / 32767.0f * 16.0f, turf = o.c1[k] / 255.0f;
            const float x = ((float)bx + ((float)i + 0.5f) / 64.0f) * 16.0f, z = ((float)bz + ((float)j + 0.5f) / 64.0f) * 16.0f;
            const NyLawns::Kind kind = o.kind[(j / 8) * 8 + i / 8];
            float y = 0;
            const bool on = lawns.on(x, z, &y);
            if (on) {
                ++inside; grown += turf;
                gaps += path < -0.05f || kind == NyLawns::Kind::None;
                bad += std::fabs(land - y) > 0.13f;
                high += land > y + 0.05f;
                low += path > 0.05f && land < y;
            } else {
                over += turf > 0.05f && path < -0.02f;
                rims += path > 0.0f;
                if (path > 0.42f) ++bad;
            }
        }
    }
    std::snprintf(s, sizeof s, "(%zu blocks, %.2f ms each, the worst %.1f)", blocks, 1000 * spent / (double)blocks, 1000 * worst);
    check(spent / (double)blocks < 0.006, "a block is painted while it is still far off", s);
    std::snprintf(s, sizeof s, "(%zu of %zu places on a lawn)", gaps, inside);
    check(gaps < inside / 500, "the grown ground covers the sheet under it", s);
    std::snprintf(s, sizeof s, "(%zu of %zu places)", low, inside);
    check(low < inside / 2000, "nowhere does the sheet show through it", s);
    std::snprintf(s, sizeof s, "(%zu places; %zu higher than the lawn)", bad, high);
    check(bad < inside / 1000 && high == 0, "it lies at the height of the lawn and creeps no further than a foot", s);
    std::snprintf(s, sizeof s, "(%.0f%% of a lawn, %zu tufts where there is no soil)", 100 * grown / (double)inside, over);
    check(grown / (double)inside > 0.55 && over == 0, "and grass grows on most of it, on the soil only", s);
    std::snprintf(s, sizeof s, "(%zu flat tiles, %zu that follow an edge, %.0f m2 of pavement grown over)", whole, edge, (double)rims * 0.0625);
    check(whole > edge && rims > 1000, "most of a lawn is one square", s);

    std::printf(failed ? "%d failed\n" : "all passed\n", failed);
    return failed != 0;
}
