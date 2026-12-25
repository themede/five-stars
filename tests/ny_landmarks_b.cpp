// The five named buildings of NyLandmarksB: sound geometry, budgets, nothing in the
// road, steps a person can climb, and pictures of each.
//   bash build_ny/part.sh ny_landmarks_b src/world/NyLandmarksB*.cpp src/world/NyHallsB*.cpp
//   build_ny/ny_landmarks_b.exe <0..4> a w y  a w y  fov file.bmp     one more picture:
//                                    eye and target, metres from the block's west line and middle
#include "ny_view.h"
#include "../src/world/NyLandmarksB.h"
#include "../src/world/Roads.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace pm;

namespace {
struct Building {
    const char* name;
    NySite site;
    void (*make)(const NewYork&, NyDetail&);
    float doorA, doorW, floor;          // where a walk up the front steps ends, and how high
};
const Building kAll[5] = {
    { "cathedral", NySite::Cathedral, nyb::cathedral, 10.0f, 0.0f, 1.05f },
    { "wedge", NySite::Wedge, nyb::wedge, 40.0f, 23.0f, 0.0f },
    { "museum", NySite::Museum, nyb::museum, 27.5f, 0.0f, 4.0f },
    { "courthouse", NySite::Courthouse, nyb::courthouse, 55.0f, 7.2f, 4.5f },
    { "market", NySite::Market, nyb::market, 11.0f, 0.0f, 0.0f } };

template <class F> void eachVertex(const NyDetail& d, F f) {
    for (const NyPart& p : d.parts) {
        for (const SimpleMeshData& m : p.skin) for (const SimpleVertex& v : m.verts) f(v.pos);
        for (const SimpleVertex& v : p.glow.verts) f(v.pos);
    }
}
bool inside(const NewYork::Solid& s, const Vec3& p, float grow) {
    return std::fabs(p.x - s.center.x) < s.half.x + grow && std::fabs(p.y - s.center.y) < s.half.y && std::fabs(p.z - s.center.z) < s.half.z + grow;
}
double fingerprint(const NyDetail& d) {
    double sum = 0;
    size_t i = 0;
    eachVertex(d, [&](const Vec3& p) { sum += (double)(p.x + 3.1f * p.y + 7.7f * p.z) * (double)(1 + (i++ % 97)); });
    for (const NewYork::Solid& s : d.solids) sum += s.center.x * s.half.z + s.half.y;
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
        NyDetail d;
        b.make(city, d);
        auto at = [&](int i) { return Vec3(k.x0 + (float)std::atof(argv[i]), (float)std::atof(argv[i + 2]), k.centre().z + (float)std::atof(argv[i + 1])); };
        return nyPicture(d, at(2), at(5), (float)std::atof(argv[8]), argv[9]) ? 0 : 1;
    }

    int failed = 0;
    auto check = [&](bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; };
    for (const Building& b : kAll) {
        const NyBlock& k = city.site(b.site);
        const float zc = k.centre().z;
        NyDetail d, again;
        b.make(city, d);
        b.make(city, again);
        std::printf("%s, %.1f x %.1f m: ", b.name, k.x1 - k.x0, k.z1 - k.z0);
        const NyFaults f = nyCheck(d);
        int shown = 0;
        for (const NyPart& p : d.parts)
            for (const SimpleMeshData& m : p.skin)
                for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                    const SimpleVertex &v = m.verts[m.idx[i]], &q = m.verts[m.idx[i + 1]], &r = m.verts[m.idx[i + 2]];
                    if (dot(cross(q.pos - v.pos, r.pos - v.pos), v.nrm) < 0.0f && shown++ < 6)
                        std::printf("  inside out at a %.2f, w %.2f, y %.2f\n", v.pos.x - k.x0, v.pos.z - zc, v.pos.y);
                }
        size_t always = 0, relief = 0, middle = 0, close = 0;
        for (const NyPart& p : d.parts) (p.range == 0.0f ? always : p.range > 200.0f ? relief : p.range > 100.0f ? middle : close) += p.tris();
        float top = 0;
        int road = 0, deck = 0;
        eachVertex(d, [&](const Vec3& p) {
            top = std::max(top, p.y);
            if ((p.x < k.px0 || p.x > k.px1 || p.z < k.pz0 || p.z > k.pz1) && p.y < 5.5f) ++road;
            if (city.decks().ceiling(p.x, p.z, 0.0f) < p.y) ++deck;
        });
        std::printf("  %zu triangles always drawn, %zu inside 250 m, %zu inside 160 m, %zu inside 90 m; %zu solids, %zu lamps, %zu trees, %.1f m high\n", always, relief, middle, close, d.solids.size(), d.lamps.size(), d.trees.size(), top);
        check(f.all() == 0, "geometry is sound");
        check(f.tris > 20000 && f.tris <= 150000, "a landmark's worth of triangles, inside the budget");
        check(d.solids.size() <= 330, "few enough boxes to share the pool");
        check(road == 0, "nothing low over a roadway");
        check(deck == 0, "nothing in or over a deck");
        check(k.boxes.empty(), "the site was empty");

        int narrow = 0, buried = 0, blocked = 0;
        for (const NewYork::Solid& s : d.solids) {
            // The pavement stays free to walk: 0.6 m past the building line at most.
            if (s.center.x - s.half.x < k.x0 - 0.6f || s.center.x + s.half.x > k.x1 + 0.6f ||
                s.center.z - s.half.z < k.z0 - 0.6f || s.center.z + s.half.z > k.z1 + 0.6f) ++narrow;
            for (const CityLamp& l : d.lamps) if (inside(s, l.pos, -0.05f)) ++buried;
            for (const NyTree& t : d.trees) if (inside(s, t.pos + Vec3(0, 1.5f, 0), 0.2f)) ++blocked;
        }
        check(narrow == 0, "solids stay on the block");
        check(buried == 0, "no lamp inside a wall");
        check(blocked == 0, "no tree through anything solid");
        check(d.labels.size() == 1 && d.labels[0].rank == 1, "a name for the map");
        check(fingerprint(d) == fingerprint(again) && d.parts.size() == again.parts.size(), "the same twice running");

        // A walk in a straight line: no rise over 0.2 m, nothing in the way.
        auto walk = [&](const Vec3& from, const Vec3& to, const char* where) {
            float y = 0.0f, worst = 0.0f;
            bool clear = true;
            const int n = (int)(lengthXZ(to - from) / 0.05f);
            for (int i = 0; i <= n; ++i) {
                const Vec3 p = Vec3(k.x0, 0, zc) + lerp(from, to, (float)i / (float)n);
                float ground = 0.0f;
                for (const NewYork::Solid& s : d.solids) {
                    if (std::fabs(p.x - s.center.x) > s.half.x || std::fabs(p.z - s.center.z) > s.half.z) continue;
                    const float hi = s.center.y + s.half.y, lo = s.center.y - s.half.y;
                    if (hi <= y + 0.25f) ground = std::max(ground, hi);
                    else if (lo < y + 1.8f) clear = false;
                }
                worst = std::max(worst, ground - y);
                y = ground;
            }
            std::printf("  %s: ends %.2f m up, tallest step %.2f m\n", where, y, worst);
            check(clear && worst <= 0.201f && std::fabs(y - to.y) < 0.06f, "it can be walked");
        };
        walk(Vec3(-4, 0, b.doorW), Vec3(b.doorA, b.floor, b.doorW), "from the avenue to the front");
        if (b.site == NySite::Cathedral) walk(Vec3(101, 0, 30), Vec3(101, 1.05f, 24.4f), "from the side street to the transept door");
        if (b.site == NySite::Market) walk(Vec3(29, 0, 22.4f), Vec3(60, 1.1f, 22.6f), "up the end of the loading dock and along it");
        if (b.site == NySite::Museum) walk(Vec3(-4, 0, 0), Vec3(30.5f, 4.0f, 0), "through the columns to the middle door");

        const float L = k.x1 - k.x0;
        struct View { const char* tag; Vec3 eye, to; float fov; };
        const View views[3] = {
            { "eye", Vec3(-9.5f, 1.7f, -9.0f), Vec3(16.0f, 13.0f, 2.0f), 74 },
            { "across", Vec3(-26.0f, 1.7f, 20.0f), Vec3(20.0f, 21.0f, 0.0f), 80 },
            { "above", Vec3(-50.0f, 95.0f, -115.0f), Vec3(0.44f * L, 12.0f, 0.0f), 62 } };
        bool wrote = true;
        for (const View& v : views) {
            const std::string file = std::string("build_ny/nlb_") + b.name + "_" + v.tag + ".bmp";
            const Vec3 o(k.x0, 0, zc);
            wrote = nyPicture(d, o + v.eye, o + v.to, v.fov, file.c_str()) && wrote;
        }
        check(wrote, "pictures written");
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
