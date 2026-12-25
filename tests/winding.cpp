// =============================================================================
//  winding.cpp - is every procedural mesh drawn from the outside?
//
//  The rule (src/render/MeshOrient.h): cross(b - a, c - a) points the way the
//  vertex normals point, and for a solid that is OUTWARD. The renderer turns
//  every triangle to agree with its normals on upload, so what has to be true
//  of a generator is only that its NORMALS point out of the solid.
//
//  Measured per piece: the mesh is welded by position (0.1 mm) and split into
//  connected pieces. For each piece the area weighted facing of the triangles,
//  as seen from the piece's own centre, says whether it faces out (+) or in (-):
//    by winding  - the triangles' own cross products, which is what the
//                  rasterizer sees before orientation
//    by normals  - the vertex normals, which is what lighting sees and what
//                  orientation will make the winding follow.
//  A piece that faces in by normals is inside out whatever the upload does.
//  Flat two-sided cards have both layers welded into one piece and read ~0.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\winding.cpp src\render\MeshBuilder.cpp src\render\AnimalMesh.cpp
//       src\anim\Skeleton.cpp src\anim\AnimalRig.cpp src\anim\AnimalGait.cpp src\game\Animal.cpp
//       src\game\CarBody.cpp src\damage\Deform.cpp src\damage\VehicleDamage.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp src\render\ShaderUtil.cpp src\render\PostFX.cpp
//       src\render\IBL.cpp src\render\Textures.cpp src\render\SSAO.cpp
//       src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp src\core\Window.cpp
//       /Fobuild\tobj\ /Fe:build\winding.exe
//       /link user32.lib gdi32.lib
//  Run: build\winding.exe [-v|-vv]   -v: inward pieces and pieces with triangles
//       against their normals; -vv: also every piece wound inward
// =============================================================================
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include "../src/render/MeshOrient.h"
#include "../src/render/MeshBuilder.h"
#include "../src/render/AnimalMesh.h"
#include "../src/game/Animal.h"
#include "../src/game/CarBody.h"

using namespace pm;

static int  g_fail = 0;
static int  g_verbose = 0;

static int sliceOf(const SkinVertex& v) { return v.mat[3]; }
static int sliceOf(const SimpleVertex&) { return -1; }

struct Piece {
    int   tris = 0;
    int   against = 0;        // triangles wound against their own normals
    int   slice = -1;         // detail slice of its first vertex (skinned only)
    float area = 0.0f;
    float byWinding = 0.0f;   // -1 .. 1
    float byNormals = 0.0f;
    Vec3  center;
};

// Union-find over welded vertex ids.
struct Dsu {
    std::vector<int> p;
    explicit Dsu(size_t n) : p(n) { for (size_t i = 0; i < n; ++i) p[i] = (int)i; }
    int find(int x) { while (p[x] != x) { p[x] = p[p[x]]; x = p[x]; } return x; }
    void join(int a, int b) { a = find(a); b = find(b); if (a != b) p[a] = b; }
};

template <class V>
static std::vector<Piece> pieces(const std::vector<V>& v, const std::vector<uint32_t>& idx) {
    // Weld by position.
    std::unordered_map<long long, int> weld;
    std::vector<int> wid(v.size());
    for (size_t i = 0; i < v.size(); ++i) {
        const long long qx = (long long)std::llround(v[i].pos.x * 1e4);
        const long long qy = (long long)std::llround(v[i].pos.y * 1e4);
        const long long qz = (long long)std::llround(v[i].pos.z * 1e4);
        const long long key = (qx * 73856093LL) ^ (qy * 19349663LL) ^ (qz * 83492791LL);
        auto it = weld.find(key);
        if (it == weld.end()) { const int id = (int)weld.size(); weld.emplace(key, id); wid[i] = id; }
        else wid[i] = it->second;
    }
    Dsu d(weld.size());
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        d.join(wid[idx[t]], wid[idx[t + 1]]);
        d.join(wid[idx[t]], wid[idx[t + 2]]);
    }
    std::unordered_map<int, int> slot;
    std::vector<Piece> out;
    std::vector<int> triPiece(idx.size() / 3);
    std::vector<Vec3> sum;
    std::vector<float> wsum;
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        const int root = d.find(wid[idx[t]]);
        auto it = slot.find(root);
        int s;
        if (it == slot.end()) { s = (int)out.size(); slot.emplace(root, s); out.push_back(Piece()); sum.push_back(Vec3()); wsum.push_back(0.0f); }
        else s = it->second;
        triPiece[t / 3] = s;
        const V& a = v[idx[t]]; const V& b = v[idx[t + 1]]; const V& c = v[idx[t + 2]];
        const float ar = 0.5f * length(cross(b.pos - a.pos, c.pos - a.pos));
        sum[s] += (a.pos + b.pos + c.pos) * (ar / 3.0f);
        wsum[s] += ar;
        out[s].tris++;
        out[s].area += ar;
        if (out[s].slice < 0) out[s].slice = sliceOf(a);
        if (triangleFacing(a, b, c) < kOrientFlipCos) out[s].against++;
    }
    for (size_t s = 0; s < out.size(); ++s) out[s].center = wsum[s] > 0 ? sum[s] / wsum[s] : Vec3();
    std::vector<float> den(out.size(), 0.0f);
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        Piece& P = out[triPiece[t / 3]];
        const V& a = v[idx[t]]; const V& b = v[idx[t + 1]]; const V& c = v[idx[t + 2]];
        const Vec3 g = cross(b.pos - a.pos, c.pos - a.pos);
        const Vec3 r = (a.pos + b.pos + c.pos) / 3.0f - P.center;
        const float gl = length(g), rl = length(r);
        if (gl < 1e-14f || rl < 1e-9f) continue;
        const Vec3 n = normalize(a.nrm + b.nrm + c.nrm);
        P.byWinding += dot(g, r) / rl;            // area weighted cos
        P.byNormals += dot(n * gl, r) / rl;
        den[triPiece[t / 3]] += gl;
    }
    for (size_t s = 0; s < out.size(); ++s)
        if (den[s] > 0) { out[s].byWinding /= den[s]; out[s].byNormals /= den[s]; }
    return out;
}

struct Tally { int pieces = 0, inWinding = 0, inNormals = 0, cards = 0; };

// `allowInward` is the number of pieces allowed to read inward by normals: a
// bowl or a shell can face its own centre honestly (an ear seen from its
// cavity). Everything listed is printed with -v.
template <class V>
static void report(const char* name, const std::vector<V>& verts, std::vector<uint32_t> idx,
                   int allowInward = 0) {
    std::vector<Piece> raw = pieces(verts, idx);
    Tally t;
    for (const Piece& p : raw) {
        ++t.pieces;
        if (std::fabs(p.byNormals) < 0.05f) { ++t.cards; continue; }
        if (p.byWinding < 0.0f) ++t.inWinding;
        if (p.byNormals < 0.0f) ++t.inNormals;
    }
    const OrientReport o = orientToNormals(verts.data(), verts.size(), idx.data(), idx.size());
    // After orientation the winding has to agree with the normals everywhere.
    int againstAfter = 0;
    for (size_t i = 0; i + 2 < idx.size(); i += 3) {
        const float f = triangleFacing(verts[idx[i]], verts[idx[i + 1]], verts[idx[i + 2]]);
        if (f < kOrientFlipCos) ++againstAfter;
    }
    std::vector<Piece> after = pieces(verts, idx);
    int inAfter = 0;
    for (const Piece& p : after)
        if (std::fabs(p.byNormals) >= 0.05f && p.byWinding < 0.0f) ++inAfter;

    printf("  %-28s tris %7u  pieces %4d (cards %3d)  inward by winding %4d  by normals %3d"
           "  | flipped %6u unclear %4u  inward after %3d\n",
           name, o.triangles, t.pieces, t.cards, t.inWinding, t.inNormals,
           o.flipped, o.unclear, inAfter);
    if (g_verbose) {
        for (const Piece& p : raw)
            if ((std::fabs(p.byNormals) >= 0.05f && p.byNormals < 0.0f) ||
                (g_verbose > 1 && p.byWinding < 0.0f) || p.against > 0)
                printf("      piece at (%.3f %.3f %.3f) slice %d tris %d against %d area %.5f"
                       "  winding %+.2f normals %+.2f\n",
                       p.center.x, p.center.y, p.center.z, p.slice, p.tris, p.against, p.area,
                       p.byWinding, p.byNormals);
    }
    const bool ok = againstAfter == 0 && t.inNormals <= allowInward && inAfter <= allowInward;
    if (!ok) {
        printf("  FAIL %s: against after %d, inward by normals %d (allowed %d), inward after %d\n",
               name, againstAfter, t.inNormals, allowInward, inAfter);
        ++g_fail;
    }
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-v"))  g_verbose = 1;
        if (!std::strcmp(argv[i], "-vv")) g_verbose = 2;
    }

    // The orientation itself, on a quad wound the wrong way round.
    {
        std::vector<SimpleVertex> v(4);
        v[0].pos = Vec3(0, 0, 0); v[1].pos = Vec3(1, 0, 0); v[2].pos = Vec3(1, 0, 1); v[3].pos = Vec3(0, 0, 1);
        for (auto& x : v) x.nrm = Vec3(0, 1, 0);
        std::vector<uint32_t> idx = { 0, 2, 1, 0, 1, 2, 0, 0, 0 };   // right, wrong, degenerate
        OrientReport r = orientToNormals(v.data(), v.size(), idx.data(), idx.size());
        const bool ok = r.triangles == 3 && r.flipped == 1 && r.unclear == 1 &&
                        idx[3] == 0 && idx[4] == 2 && idx[5] == 1 && idx[1] == 2;
        printf("%s orientToNormals on a hand-made quad: flipped %u unclear %u\n",
               ok ? "ok  " : "FAIL", r.flipped, r.unclear);
        if (!ok) ++g_fail;
    }

    printf("simple meshes\n");
    {
        SimpleMeshData m;
        MeshBuilder::buildBox(Vec3(0.5f, 0.5f, 0.5f), Vec3(1, 1, 1), m);
        report("box", m.verts, m.idx);
        MeshBuilder::buildGround(10.0f, 8, Vec3(1, 1, 1), m);
        report("ground", m.verts, m.idx);
    }

    printf("people\n");
    {
        HumanRig rig;
        rig.build();
        SkinMeshData m;
        MeshBuilder::buildCharacter(rig, m, bodyPalette(0));
        // Three pieces face their own centre honestly: the inner layer of each
        // ear (two-layer shells, one layer each way) and the lower lip roll,
        // a forward-facing strip that curves back at the corners.
        report("character", m.verts, m.idx, 3);
    }

    printf("animals\n");
    for (int s = 0; s < (int)Species::Count; ++s) {
        AnimalRig rig;
        rig.build(animalSpec((Species)s).body, 1.0f);
        AnimalLook look;
        SkinMeshData m;
        buildAnimalMesh(rig, look, m);
        char name[64];
        snprintf(name, sizeof(name), "animal %d", s);
        report(name, m.verts, m.idx);
    }

    printf("cars\n");
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        Vehicle car;
        car.init((CarKind)k);
        Vec3 wheelLocal[WheelCount];
        for (int i = 0; i < WheelCount; ++i) wheelLocal[i] = car.wheelRestLocal(i);
        VehicleDamage dmg;
        dmg.init(car.spec, wheelLocal, 0x1234u);
        SimpleMeshData m, all;
        auto add = [&](const SimpleMeshData& p) {
            const uint32_t base = (uint32_t)all.verts.size();
            all.verts.insert(all.verts.end(), p.verts.begin(), p.verts.end());
            for (uint32_t i : p.idx) all.idx.push_back(base + i);
        };
        char name[64];
        CarBody::buildShell(car.spec, wheelLocal, Vec3(1, 1, 1), m);
        snprintf(name, sizeof(name), "car %d shell", k);
        report(name, m.verts, m.idx);
        all.verts.clear(); all.idx.clear();
        Vec3 pivot;
        for (int p = 0; p < PanelCount; ++p) { CarBody::buildPanel(car.spec, p, dmg.panelGeom(p), Vec3(1, 1, 1), m, pivot); add(m); }
        snprintf(name, sizeof(name), "car %d panels", k);
        report(name, all.verts, all.idx);
        all.verts.clear(); all.idx.clear();
        for (int g = 0; g < GlassCount; ++g) { CarBody::buildPane(car.spec, g, m); add(m); }
        snprintf(name, sizeof(name), "car %d glass", k);
        report(name, all.verts, all.idx);
        all.verts.clear(); all.idx.clear();
        for (int l = 0; l < LampCount; ++l) { CarBody::buildLamp(car.spec, dmg.lampGeom(l), m); add(m); }
        snprintf(name, sizeof(name), "car %d lamps", k);
        report(name, all.verts, all.idx);
        CarBody::buildChrome(car.spec, m);
        snprintf(name, sizeof(name), "car %d chrome", k);
        report(name, m.verts, m.idx);
        CarBody::buildWheel(car.spec.tyre.radius, car.spec.tyre.width, m);
        snprintf(name, sizeof(name), "car %d wheel", k);
        report(name, m.verts, m.idx);
        CarBody::buildSteeringWheel(0.19f, m);
        snprintf(name, sizeof(name), "car %d steering", k);
        report(name, m.verts, m.idx);
    }

    printf(g_fail ? "\n%d FAILED\n" : "\nall ok\n", g_fail);
    return g_fail ? 1 : 0;
}
