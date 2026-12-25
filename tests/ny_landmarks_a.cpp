// The five landmarks of NyLandmarksA: sound geometry, budgets, nothing on a
// roadway, stairs that can be climbed, the same twice; then pictures.
//   bash build_ny/part.sh ny_landmarks_a src/world/NyLandmarksA*.cpp
//   build_ny/ny_landmarks_a.exe spire        only that building, its pictures
#include "ny_view.h"
#include "../src/world/NyLandmarksA.h"
#include "../src/world/NyLandmarksAKit.h"
#include "../src/world/Roads.h"
#include <cstring>
#include <string>
using namespace pm;

namespace {
struct Shot { const char* name; Vec3 eye, look; float fov; };       // in the plan: u, y, v
struct Mark {
    const char* name;
    NySite site;
    nya::Plan::Side side;
    void (*build)(const NyBlock&, NyDetail&);
    float low, high;              // its height has to be between these
    std::vector<Shot> shots;
};
const Mark kMarks[] = {
    { "spire", NySite::SpireTower, nya::Plan::West, nya::spireTower, 290, 330, {
        { "spawn", { 140, 1.7f, -21.5f }, { 20, 75, 45 }, 75 }, { "pavement", { 40, 1.7f, -21 }, { 31, 9, 0 }, 70 }, { "door", { 27, 1.7f, -10 }, { 32, 5, 0 }, 70 },
        { "across", { -40, 1.7f, -24 }, { 30, 120, 40 }, 90 }, { "above", { 190, 190, -140 }, { 30, 110, 70 }, 62 }, { "back", { -60, 60, 300 }, { 30, 50, 120 }, 65 },
        { "side", { -7, 1.7f, 70 }, { 10, 9, 140 }, 75 }, { "top", { 90, 285, -40 }, { 31, 262, 65 }, 60 }, { "yard", { 60, 5, 138 }, { 10, 3, 150 }, 80 }, { "dock", { 58, 2.2f, 226 }, { 20, 2.5f, 218 }, 85 } } },
    { "terminal", NySite::Terminal, nya::Plan::West, nya::terminal, 34, 60, {
        { "pavement", { 8, 1.7f, -3.2f }, { 34, 9, 12 }, 75 }, { "across", { 34, 1.7f, -23 }, { 30, 15, 12 }, 85 }, { "spawn", { -22, 1.7f, -21 }, { 30, 14, 20 }, 70 }, { "base", { 14, 1.7f, 9 }, { 24, 6, 14 }, 80 }, { "group", { 22, 26, -10 }, { 30, 33, 12 }, 60 },
        { "above", { 130, 85, -70 }, { 30, 8, 90 }, 60 }, { "side", { -8, 1.7f, 20 }, { 6, 9, 90 }, 75 }, { "back", { -50, 45, 290 }, { 30, 8, 170 }, 60 }, { "yard", { 64, 1.7f, 236 }, { 30, 6, 195 }, 75 } } },
    { "library", NySite::Library, nya::Plan::East, nya::library, 24, 45, {
        { "pavement", { 12, 1.7f, -3 }, { 34, 7, 14 }, 75 }, { "across", { 34, 1.7f, -23 }, { 31, 9, 15 }, 85 }, { "lion", { 14.2f, 2.6f, -4.2f }, { 18, 3, 2.5f }, 55 }, { "statues", { 42, 12, -14 }, { 32, 17, 17 }, 55 }, { "porch", { 34, 2.9f, 10 }, { 25, 7, 22 }, 85 },
        { "above", { 130, 85, -70 }, { 30, 6, 80 }, 60 }, { "side", { -7, 1.7f, 60 }, { 5, 9, 110 }, 75 }, { "garden", { 8, 1.7f, 160 }, { 35, 3, 200 }, 80 }, { "back", { -50, 50, 300 }, { 30, 5, 170 }, 60 } } },
    { "crown", NySite::CrownTower, nya::Plan::West, nya::crownTower, 235, 265, {
        { "pavement", { 45, 1.7f, -4 }, { 28, 8, 1 }, 80 }, { "across", { 70, 1.7f, -22 }, { 31, 100, 31 }, 95 }, { "door", { 34, 1.7f, -14 }, { 31, 7, 0 }, 65 }, { "crown", { 85, 205, -45 }, { 31, 205, 31 }, 60 },
        { "above", { 180, 190, -150 }, { 31, 100, 60 }, 62 }, { "back", { -60, 55, 270 }, { 31, 30, 120 }, 65 }, { "side", { -7, 1.7f, 60 }, { 10, 8, 130 }, 75 }, { "hawk", { 62, 171, -4 }, { 48, 165, 14 }, 60 }, { "yard", { 58, 1.7f, 203.6f }, { 30, 3, 194 }, 80 }, { "theatre", { 70, 1.7f, 88 }, { 60, 8, 106 }, 80 }, { "court", { 6, 1.7f, 64 }, { 34, 3, 72 }, 80 } } },
    { "plaza", NySite::GlassPlaza, nya::Plan::East, nya::glassPlaza, 150, 175, {
        { "pavement", { 10, 1.7f, -3 }, { 34, 7, 30 }, 80 }, { "across", { 75, 1.7f, -22 }, { 28, 50, 30 }, 95 }, { "door", { 30, 2.2f, 22 }, { 34, 5, 45 }, 80 }, { "sculpture", { 30, 1.7f, 6 }, { 48, 5, 20 }, 75 },
        { "above", { 170, 130, -120 }, { 30, 50, 60 }, 62 }, { "court", { 3.5f, 1.7f, 102.5f }, { 34, 3, 118 }, 80 }, { "bays", { 56, 1.7f, 238 }, { 22, 3, 224 }, 80 }, { "back", { -60, 60, 310 }, { 30, 10, 150 }, 62 }, { "deck", { -20, 30, -28 }, { 34, 0, 18 }, 60 } } },
};

bool same(const NyDetail& a, const NyDetail& b) {
    if (a.parts.size() != b.parts.size() || a.solids.size() != b.solids.size() || a.lamps.size() != b.lamps.size() || a.trees.size() != b.trees.size()) return false;
    auto mesh = [](const SimpleMeshData& x, const SimpleMeshData& y) {
        return x.idx == y.idx && x.verts.size() == y.verts.size() && (x.verts.empty() || !std::memcmp(x.verts.data(), y.verts.data(), x.verts.size() * sizeof(SimpleVertex)));
    };
    for (size_t i = 0; i < a.parts.size(); ++i) {
        for (int s = 0; s < (int)NySkin::Count; ++s) if (!mesh(a.parts[i].skin[s], b.parts[i].skin[s])) return false;
        if (!mesh(a.parts[i].glow, b.parts[i].glow)) return false;
    }
    return true;
}

// The picture gets the ground, the kerbs and stand-ins for the trees.
NyDetail dressed(const NyDetail& d, const NyBlock& b) {
    NyDetail v = d;
    NyPart g;
    auto flat = [&](NySkin s, float x0, float x1, float z0, float z1, float y, const Vec3& c) {
        nymesh::facing(g.of(s), Vec3(0, 1, 0), Vec3(x0, y, z0), Vec3(x1, y, z0), Vec3(x1, y, z1), Vec3(x0, y, z1), c);
    };
    flat(NySkin::Asphalt, b.x0 - 300, b.x1 + 300, b.z0 - 300, b.z1 + 300, -0.02f, Vec3(.8f, .8f, .8f));
    flat(NySkin::Pavement, b.px0, b.px1, b.pz0, b.pz1, 0.012f, Vec3(.30f, .30f, .29f));
    for (const NyTree& t : d.trees) {
        nymesh::rod(g.of(NySkin::Wood), t.pos, t.pos + Vec3(0, .5f * t.height, 0), .13f, .08f, Vec3(.2f, .14f, .1f), 6);
        nymesh::ball(g.of(NySkin::Grass), t.pos + Vec3(0, .68f * t.height, 0), Vec3(t.radius, .34f * t.height, t.radius), Vec3(.9f, .9f, .9f), 6, 9);
    }
    v.parts.push_back(g);
    return v;
}
}

int main(int argc, char** argv) {
    int failed = 0;
    auto check = [&](bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; };
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    const std::string only = argc > 1 ? argv[1] : "", shot = argc > 2 ? argv[2] : "";
    for (const Mark& k : kMarks) {
        if (!only.empty() && only != k.name) continue;
        const NyBlock& b = city.site(k.site);
        const nya::Plan plan(b, k.side);
        NyDetail d, twice;
        k.build(b, d);
        k.build(b, twice);
        std::printf("%s: site %.1f x %.1f\n", k.name, plan.w, plan.deep);
        const NyFaults f = nyCheck(d);
        size_t always = 0, near_ = 0;
        float top = 0;
        bool clear = true, decks = true;
        for (const NyPart& p : d.parts) {
            (p.range > 0 ? near_ : always) += p.tris();
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            p.bounds(lo, hi);
            top = std::max(top, hi.y);
            auto look = [&](const SimpleMeshData& m) {
                for (const SimpleVertex& v : m.verts) {
                    if (v.pos.y < 5.5f && (v.pos.x < b.px0 || v.pos.x > b.px1 || v.pos.z < b.pz0 || v.pos.z > b.pz1)) clear = false;
                    if (city.decks().ceiling(v.pos.x, v.pos.z, 0) < 1e8f) decks = false;
                }
            };
            for (const SimpleMeshData& m : p.skin) look(m);
            look(p.glow);
        }
        std::printf("  %zu triangles: %zu always, %zu in patches; %zu solids, %zu lamps, %zu trees, top %.1f m\n",
                    f.tris, always, near_, d.solids.size(), d.lamps.size(), d.trees.size(), top);
        if (f.twisted) for (const NyPart& p : d.parts) for (int q = 0; q <= (int)NySkin::Count + 1; ++q) { const SimpleMeshData& m = q == (int)NySkin::Count ? p.glow : q > (int)NySkin::Count ? p.paint : p.skin[q]; int shown = 0;
            for (size_t i = 0; i + 2 < m.idx.size() && shown < 3; i += 3) { const SimpleVertex &a = m.verts[m.idx[i]], &e = m.verts[m.idx[i+1]], &c = m.verts[m.idx[i+2]];
                if (dot(cross(e.pos - a.pos, c.pos - a.pos), a.nrm) < 0) { ++shown; const Vec3 r = a.pos - plan.o; std::printf("    twisted skin %d u %.2f y %.2f v %.2f\n", q, dot(r, plan.r), a.pos.y, dot(r, plan.in)); } } }
        check(f.all() == 0, "geometry is sound");
        check(f.tris <= 280000, "at most 280000 triangles, rooms included");
        check(d.solids.size() <= 450, "at most 450 solids");
        check(top >= k.low && top <= k.high, "as high as it should be");
        check(b.boxes.empty(), "nothing else stands on the site");
        check(clear, "nothing over a roadway lower than 5.5 m");
        check(decks, "clear of every highway deck");
        check(same(d, twice), "the same twice running");
        check(d.labels.size() == 1 && d.labels[0].rank == 1, "one name on the map");
        check(!d.lamps.empty(), "lit at night");
        bool walk = true, thin = false, road = false;
        for (const NewYork::Solid& s : d.solids) {
            thin |= std::min(s.half.x, std::min(s.half.y, s.half.z)) < 0.03f;
            road |= s.center.y - s.half.y < 5.5f && (s.center.x - s.half.x < b.px0 || s.center.x + s.half.x > b.px1 || s.center.z - s.half.z < b.pz0 || s.center.z + s.half.z > b.pz1);
        }
        // A strip 2 m wide along every kerb that a person can walk, less the thin
        // posts of its own there.
        for (const NewYork::Solid& s : d.solids) {
            if (s.center.y - s.half.y > 2.2f) continue;
            const float x0 = s.center.x - s.half.x, x1 = s.center.x + s.half.x, z0 = s.center.z - s.half.z, z1 = s.center.z + s.half.z;
            if (x0 < b.px0 + 2.0f || x1 > b.px1 - 2.0f || z0 < b.pz0 + 2.0f || z1 > b.pz1 - 2.0f) walk = false;
        }
        check(!thin, "no solid thinner than 6 cm");
        check(!road, "no solid on a roadway");
        check(walk, "2 m of pavement left to walk all round");
        const NyDetail v = dressed(d, b);
        for (const Shot& s : k.shots) {
            if (!shot.empty() && shot != s.name) continue;
            const std::string file = std::string("build_ny/lma_") + k.name + "_" + s.name + ".bmp";
            if (!nyPicture(v, plan.at(s.eye.x, s.eye.y, s.eye.z), plan.at(s.look.x, s.look.y, s.look.z), s.fov, file.c_str())) check(false, file.c_str());
        }
    }
    // The library's stairs: walk in from the pavement, never a rise over 0.2 m.
    if (only.empty()) {
        const NyBlock& b = city.site(NySite::Library);
        const nya::Plan plan(b, nya::Plan::East);
        NyDetail d;
        nya::library(b, d);
        float y = 0, worst = 0;
        for (float v = -2.0f; v < 17.0f; v += 0.05f) {
            const Vec3 p = plan.at(0.5f * plan.w, 0, v);
            float at = 0;
            for (const NewYork::Solid& s : d.solids)
                if (std::fabs(p.x - s.center.x) <= s.half.x + .001f && std::fabs(p.z - s.center.z) <= s.half.z + .001f && s.center.y - s.half.y < y + 1.0f) at = std::max(at, s.center.y + s.half.y);
            worst = std::max(worst, at - y);
            y = at;
        }
        std::printf("library stairs: up to %.2f m, highest step %.2f m\n", y, worst);
        check(y > 2.0f && worst <= 0.2f, "the library's stairs can be climbed to the portico");
        NyDetail all;
        buildNyLandmarksA(city, net, all);
        size_t most = 0;
        for (float x = -330; x <= 430; x += 20) for (float z = -490; z <= 10; z += 20) {
            size_t n = 0;
            for (const NewYork::Solid& s : all.solids) {
                const float dx = std::max(std::fabs(s.center.x - x) - s.half.x, 0.0f), dz = std::max(std::fabs(s.center.z - z) - s.half.z, 0.0f);
                n += dx * dx + dz * dz < 95.0f * 95.0f;
            }
            most = std::max(most, n);
        }
        std::printf("together: %zu parts, %zu solids, at most %zu within 95 m of a player\n", all.parts.size(), all.solids.size(), most);
        check(most <= 600, "at most 600 of the 1400 solids of the pool in its reach");
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
