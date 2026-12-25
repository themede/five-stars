// =============================================================================
//  showcase.cpp - the engine's basics on one small stage, through the real
//  pipeline.
//
//  A park bench from the forge, the forge's plane tree (or a street tree from
//  the city tree generator), a
//  person walking on the engine's own rig and gait (the forge's civilian when
//  it is there, otherwise the lofted body), and the forge's taxi (or a car
//  built by CarBody), standing on a paved plaza. Lit by the sun and the sky the way the
//  game lights itself (cascaded shadow maps, image based light, SSAO and
//  contact shadows, the car's headlights as shadowed spots at night) and
//  finished by the post chain (eye adaptation, bloom, TAA, depth of field,
//  screen space reflections, tone mapping).
//
//  The panel on the left frames each thing, plays and pauses the animation,
//  moves the sun through the day and turns the renderer's knobs one at a time:
//  switch a pass off and what it was adding is what disappears.
//
//  It is an example to build on, so it uses only the public Renderer API and
//  DevUI - it runs on whichever backend the renderer is compiled for - and it
//  links only the modules the four things are made of: no world, no crowd, no
//  game loop (tests/damage_view.cpp says why a visual test must not drag the
//  whole engine in).
//
//  Controls:
//    left drag   orbit              right drag   pan
//    wheel       zoom               1 .. 5       frame all/bench/tree/person/car
//    Space       play / pause       Tab          hide the panel
//    F5          reload shaders     F12          screenshot    Esc  quit
//
//  showcase.exe [-shot <seconds>]
//    -shot runs <seconds> of fixed 1/60 s steps, then writes
//    showcase_overview.bmp, _bench, _tree, _person and _car into the working
//    directory, and showcase.log with what was loaded, and quits.
//
//  What it reads, from the project root (the first folder above the exe with
//  assets, src and shaders in it):
//    build_showcase\bench\   park_bench.mesh and tex_park_bench\ - the forge's
//                            bench, exported on the first run by
//                            build\forge\forge_park_bench.exe -hi -export
//    build_showcase\plane_tree\  plane_tree.mesh, tex_plane_tree\ and
//                            tex_plane_tree_leaf\ - the forge's plane tree, the
//                            default tree (forge_plane_tree)
//    build_showcase\sedan\   sedan.mesh, tex_sedan\ and tex_sedan_wheel\ - the
//                            forge's taxi, exported the same way (forge_sedan)
//    build_showcase\civilian\  civilian.mesh and tex_civilian\ - the forge's
//                            civilian, the default look (forge_civilian)
//    assets\city\trees\trees.pmtm   bark and leaf cards, city tree generator
//    assets\character\soldier\      the player's modelled body (the soldier look)
//    assets\pavingstones070, grass001, bark001   scans, tools\fetch_assets.ps1
//  Anything missing is reported on the panel; the rest still draws.
//
//  Build (project root, vcvars64 shell). The exe goes to build_showcase\, not
//  under build\: the renderer takes the first shaders\ it finds going up from
//  the exe, and build\shaders is CMake's copy, which can be stale.
//    mkdir build_showcase\obj
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /MP /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\showcase.cpp src\core\Window.cpp
//       src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp src\render\ShaderUtil.cpp src\render\PostFX.cpp
//       src\render\IBL.cpp src\render\Textures.cpp src\render\SSAO.cpp
//       src\render\Shadows.cpp src\render\Surface.cpp src\render\Png.cpp
//       src\render\Jpeg.cpp src\render\DevUI.cpp src\render\Lighting.cpp
//       src\render\MeshBuilder.cpp src\anim\Skeleton.cpp src\anim\Locomotion.cpp
//       src\game\Character.cpp src\game\Physique.cpp src\game\Soldier.cpp
//       src\game\CarBody.cpp src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp
//       src\vehicle\Engine.cpp src\damage\VehicleDamage.cpp src\damage\Deform.cpp
//       /Fobuild_showcase\obj\ /Fe:build_showcase\showcase.exe
//       /link user32.lib gdi32.lib
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>
#include "../src/core/Window.h"
#include "../src/render/Renderer.h"
#include "../src/render/DevUI.h"
#include "../src/render/Lighting.h"
#include "../src/render/MeshBuilder.h"
#include "../src/anim/Skeleton.h"
#include "../src/anim/Locomotion.h"
#include "../src/game/Character.h"
#include "../src/game/Soldier.h"
#include "../src/game/CarBody.h"

using namespace pm;

namespace {

const float kStep = 1.0f / 60.0f;

// ------------------------------------------------------------- the stage -----
// Where everything stands, in metres. The camera starts on +Z looking back
// towards -Z; the projection is left handed, so +X is on the left of the
// picture.
const Vec3  kBenchPos(-2.25f, 0.0f, 0.55f);
const float kBenchYaw = 0.30f;               // faces +Z, turned a little to the middle
const Vec3  kTreePos(-3.70f, 0.0f, -2.30f);
const Vec3  kCarPos(3.05f, 0.0f, -0.95f);    // centre of the turntable
const float kTableRadius = 2.75f, kTableHeight = 0.05f;
const Vec3  kWalkCentre(-0.40f, 0.0f, 3.90f); // the person walks a circle round this,
const float kWalkRadius = 1.30f;              // out of the bench's and the car's shots
const float kPlazaRadius = 7.2f;
const float kPersonView = 0.75f;             // the person's shot: yaw off their facing

// ------------------------------------------------------------- utilities -----
struct LeafRng {
    uint32_t s;
    explicit LeafRng(uint32_t seed) : s(seed ? seed : 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (float)(next() >> 8) * (1.0f / 16777216.0f); }
    float r(float a, float b) { return a + (b - a) * f(); }
};

int8_t snorm8(float x) { return (int8_t)clampf(x * 127.0f + (x < 0.0f ? -0.5f : 0.5f), -127.0f, 127.0f); }

void setTangent(SimpleVertex& v, const Vec3& t, float w) {
    v.tan[0] = snorm8(t.x); v.tan[1] = snorm8(t.y); v.tan[2] = snorm8(t.z);
    v.tan[3] = w < 0.0f ? -127 : 127;
}

std::string narrow(const std::wstring& w) {
    if (w.empty()) return std::string();
    const int n = WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s((size_t)std::max(n, 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}
std::wstring widen(const std::string& s) {
    if (s.empty()) return std::wstring();
    const int n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w((size_t)std::max(n, 0), L'\0');
    if (n > 0) MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

bool fileExists(const std::string& p) {
    const DWORD a = GetFileAttributesA(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
bool dirExists(const std::string& p) {
    const DWORD a = GetFileAttributesA(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

// The project root is the first folder above the exe that holds assets, src
// and shaders; everything is found from there, so the exe works from any
// working directory.
std::string projectRoot() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string d(path);
    for (int up = 0; up < 6; ++up) {
        const size_t cut = d.find_last_of('\\');
        if (cut == std::string::npos) break;
        d.resize(cut);
        if (dirExists(d + "\\assets") && dirExists(d + "\\src") && dirExists(d + "\\shaders")) return d + "\\";
    }
    return ".\\";
}

uint32_t triangles(const GpuMesh& m) { return m.indexCount / 3; }

// One quad, wound to agree with its normal (the engine's rule, MeshOrient.h).
void pushQuad(SimpleMeshData& d, const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3,
              const Vec3& n, const Vec3& col, float uScale = 1.0f) {
    const uint32_t b = (uint32_t)d.verts.size();
    const Vec3 ps[4] = { p0, p1, p2, p3 };
    const Vec3 t = normalizeSafe(p1 - p0, Vec3(1, 0, 0));
    const Vec3 bt = cross(n, t);
    for (int k = 0; k < 4; ++k) {
        SimpleVertex v;
        v.pos = ps[k]; v.nrm = n; v.col = col;
        v.uv[0] = dot(ps[k] - p0, t) * uScale;
        v.uv[1] = dot(ps[k] - p0, bt);
        setTangent(v, t, 1.0f);
        d.verts.push_back(v);
    }
    const bool front = dot(cross(p1 - p0, p2 - p0), n) > 0.0f;
    const uint32_t a[6] = { 0, 1, 2, 0, 2, 3 }, r[6] = { 0, 2, 1, 0, 3, 2 };
    for (int k = 0; k < 6; ++k) d.idx.push_back(b + (front ? a[k] : r[k]));
}

// A flat ring in the xz plane (r0 = 0 gives a disc), UVs in metres.
void buildRing(float r0, float r1, float y, int segs, int rings, const Vec3& col, SimpleMeshData& out) {
    out.verts.clear(); out.idx.clear();
    for (int j = 0; j <= rings; ++j) {
        const float t = (float)j / (float)rings;
        const float r = lerpf(r0, r1, t * t);           // finer near the middle
        for (int i = 0; i <= segs; ++i) {
            const float a = TWO_PI * (float)i / (float)segs;
            SimpleVertex v;
            v.pos = Vec3(std::sin(a) * r, y, std::cos(a) * r);
            v.nrm = Vec3(0, 1, 0);
            v.col = col;
            v.uv[0] = v.pos.x; v.uv[1] = v.pos.z;
            setTangent(v, Vec3(1, 0, 0), 1.0f);
            out.verts.push_back(v);
        }
    }
    for (int j = 0; j < rings; ++j)
        for (int i = 0; i < segs; ++i) {
            const uint32_t a = (uint32_t)(j * (segs + 1) + i), b = a + 1;
            const uint32_t c = a + (uint32_t)segs + 1, d = c + 1;
            const uint32_t tri[6] = { a, b, d, a, d, c };
            for (int k = 0; k < 6; k += 3) {
                const Vec3 g = cross(out.verts[tri[k + 1]].pos - out.verts[tri[k]].pos,
                                     out.verts[tri[k + 2]].pos - out.verts[tri[k]].pos);
                if (lengthSq(g) < 1e-12f) continue;          // the disc's centre fan
                const bool up = g.y > 0.0f;
                out.idx.push_back(tri[k]);
                out.idx.push_back(up ? tri[k + 1] : tri[k + 2]);
                out.idx.push_back(up ? tri[k + 2] : tri[k + 1]);
            }
        }
}

// A short upright band round a circle: the kerb, the turntable's rim.
void buildBand(float rIn, float rOut, float y0, float y1, int segs, const Vec3& col, SimpleMeshData& out) {
    out.verts.clear(); out.idx.clear();
    for (int i = 0; i < segs; ++i) {
        const float a0 = TWO_PI * (float)i / (float)segs, a1 = TWO_PI * (float)(i + 1) / (float)segs;
        const Vec3 d0(std::sin(a0), 0, std::cos(a0)), d1(std::sin(a1), 0, std::cos(a1));
        const Vec3 dm = normalize(d0 + d1);
        pushQuad(out, d0 * rOut + Vec3(0, y0, 0), d1 * rOut + Vec3(0, y0, 0),
                 d1 * rOut + Vec3(0, y1, 0), d0 * rOut + Vec3(0, y1, 0), dm, col);
        if (rIn <= 0.0f) continue;              // a rim round a disc that has its own top
        pushQuad(out, d1 * rIn + Vec3(0, y0, 0), d0 * rIn + Vec3(0, y0, 0),
                 d0 * rIn + Vec3(0, y1, 0), d1 * rIn + Vec3(0, y1, 0), dm * -1.0f, col);
        pushQuad(out, d0 * rIn + Vec3(0, y1, 0), d0 * rOut + Vec3(0, y1, 0), d1 * rOut + Vec3(0, y1, 0),
                 d1 * rIn + Vec3(0, y1, 0), Vec3(0, 1, 0), col);
    }
}

bool loadScan(Renderer& gfx, const std::string& dir, float tilesPerMetre, bool modulate,
              SurfaceTexture& out, std::string& err) {
    if (!dirExists(dir)) { err = dir + " is missing"; return false; }
    SurfaceMaps m;
    if (!findSurfaceMaps(dir, m, err)) return false;
    m.tilesPerMetre = tilesPerMetre;
    m.modulate = modulate;
    return out.load(gfx.device(), gfx.context(), m, err);
}

// ------------------------------------------------------------ the bench -----
// The forge's PMSK mesh file (forge/core/mesh.h): uint32 magic, version,
// sizeof(vertex), levels; then per level, per part: vertex count, index
// count, the vertices (byte for byte a SkinVertex) and the indices.
bool readForgeMesh(const std::string& path, int parts, int level, int part,
                   SimpleMeshData& out, std::string& err) {
    static_assert(sizeof(SkinVertex) == 60, "the forge writes 60 byte vertices");
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f) { err = path + " is missing"; return false; }
    uint32_t head[4] = {};
    if (fread(head, 4, 4, f) != 4 || head[0] != 0x4B534D50u || head[1] != 1u ||
        head[2] != (uint32_t)sizeof(SkinVertex) || head[3] < 1u || head[3] > 8u) {
        fclose(f); err = path + " is not a version 1 forge mesh"; return false;
    }
    bool found = false;
    for (int l = 0; l < (int)head[3] && !found; ++l)
        for (int p = 0; p < parts && !found; ++p) {
            uint32_t n[2] = {};
            if (fread(n, 4, 2, f) != 2 || n[0] > 4000000u || n[1] > 24000000u) break;
            std::vector<SkinVertex> v(n[0]);
            std::vector<uint32_t> idx(n[1]);
            if (fread(v.data(), sizeof(SkinVertex), n[0], f) != n[0] ||
                fread(idx.data(), 4, n[1], f) != n[1]) break;
            if (l != level || p != part) continue;
            out.verts.resize(v.size());
            for (size_t i = 0; i < v.size(); ++i) {
                SimpleVertex& s = out.verts[i];
                s.pos = v[i].pos; s.nrm = v[i].nrm; s.col = v[i].col;
                s.uv[0] = v[i].uv[0]; s.uv[1] = v[i].uv[1];
                for (int k = 0; k < 4; ++k) s.tan[k] = v[i].tan[k];
            }
            out.idx = idx;
            for (uint32_t i : out.idx)
                if (i >= n[0]) { fclose(f); err = path + ": index out of range"; return false; }
            found = true;
        }
    fclose(f);
    if (!found) err = path + " is truncated";
    return found;
}

// The bench, the taxi and the civilian are made by the forge, not by hand: if
// an export is not there yet, run its recipe once into our own folder (two to
// ten seconds each). The recipe writes its own forge.log there.
bool exportForge(const std::string& root, const std::string& recipe, const std::string& dir, std::string& err) {
    const std::string exe = root + "build\\forge\\forge_" + recipe + ".exe";
    if (!fileExists(exe)) { err = "no " + exe + " (build it: forge\\build.bat " + recipe + ")"; return false; }
    CreateDirectoryA((root + "build_showcase").c_str(), nullptr);
    CreateDirectoryA(dir.c_str(), nullptr);
    std::string cmd = "\"" + exe + "\" -hi -export";
    std::vector<char> line(cmd.begin(), cmd.end());
    line.push_back('\0');
    STARTUPINFOA si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessA(nullptr, line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                        nullptr, dir.c_str(), &si, &pi)) {
        err = "cannot start " + exe;
        return false;
    }
    const DWORD wait = WaitForSingleObject(pi.hProcess, 300000);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (wait != WAIT_OBJECT_0 || code != 0) {
        err = "forge_" + recipe + " -hi -export failed, see " + dir + "forge.log";
        return false;
    }
    return true;
}

struct Bench {
    GpuMesh mesh;
    SurfaceTexture maps;
    std::string status;
    bool ok() const { return mesh.indexCount > 0; }

    void load(Renderer& gfx, const std::string& root) {
        const std::string dir = root + "build_showcase\\bench\\";
        std::string err;
        if (!fileExists(dir + "park_bench.mesh") && !exportForge(root, "park_bench", dir, err)) { status = err; return; }
        SimpleMeshData md;
        if (!readForgeMesh(dir + "park_bench.mesh", 1, 0, 0, md, err)) { status = err; return; }
        if (!loadScan(gfx, dir + "tex_park_bench", -1.0f, false, maps, err)) { status = err; return; }
        mesh = gfx.createSimpleMesh(md.verts, md.idx);
        status = "forge park bench, " + std::to_string(triangles(mesh)) + " triangles";
    }
    void draw(Renderer& gfx, bool depthOnly) const {
        if (!ok()) return;
        Material m;
        m.roughness = 0.7f;            // the prepass reads it; the scene takes the maps'
        m.detailStrength = 0.0f;
        gfx.setMaterial(m);
        gfx.setSurface(&maps);
        gfx.drawStatic(mesh, matFromQuatPos(Quat::rotY(kBenchYaw), kBenchPos), Vec3(1, 1, 1), depthOnly);
        gfx.setSurface(nullptr);
    }
    void release() { mesh.release(); maps.release(); }
};

// ------------------------------------------------------------- the tree -----
// assets/city/trees/trees.pmtm, written by the city tree generator
// (tools/city_trees on the wip/city-sessions branch): a header, one record per
// plant, then one shared vertex and index array.
#pragma pack(push, 1)
struct TreeVertex { float pos[3]; int8_t nrm[4]; int8_t tan[4]; float uv[2]; uint8_t a[4]; uint8_t b[4]; };
struct TreeLod { uint32_t barkI, barkN, leafI, leafN; };
struct TreeRecord { char name[16]; uint32_t group; int32_t impostor; float height, radius, trunk, impSize; TreeLod lod[3]; };
#pragma pack(pop)
static_assert(sizeof(TreeVertex) == 36, "trees.pmtm vertex");
static_assert(sizeof(TreeRecord) == 88, "trees.pmtm record");

struct TreeFile {
    std::vector<TreeRecord> recs;
    std::vector<TreeVertex> verts;
    std::vector<uint32_t>   idx;
    bool load(const std::string& path, std::string& err) {
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "rb") != 0 || !f) { err = path + " is missing"; return false; }
        uint32_t hd[8] = {};
        bool ok = fread(hd, 4, 8, f) == 8 && hd[0] == 0x4D544D50u && hd[1] == 1u &&
                  hd[5] == (uint32_t)sizeof(TreeVertex) && hd[2] < 1000u && hd[3] < 20000000u && hd[4] < 60000000u;
        if (ok) {
            recs.resize(hd[2]); verts.resize(hd[3]); idx.resize(hd[4]);
            ok = fread(recs.data(), sizeof(TreeRecord), recs.size(), f) == recs.size() &&
                 fread(verts.data(), sizeof(TreeVertex), verts.size(), f) == verts.size() &&
                 fread(idx.data(), 4, idx.size(), f) == idx.size();
        }
        fclose(f);
        if (ok) for (uint32_t i : idx) if (i >= verts.size()) { ok = false; break; }
        if (!ok) { err = path + " is damaged or of another version"; recs.clear(); verts.clear(); idx.clear(); }
        return ok;
    }
};

struct Species { const wchar_t* name; Vec3 leaf; float leafLen, leafWidth; };
Species speciesOf(uint32_t group) {
    switch (group) {
    case 0:  return { L"Платан",   Vec3(0.150f, 0.235f, 0.055f), 0.15f, 0.13f };
    case 1:  return { L"Вяз",      Vec3(0.125f, 0.210f, 0.046f), 0.10f, 0.062f };
    case 2:  return { L"Гледичия", Vec3(0.200f, 0.270f, 0.060f), 0.060f, 0.030f };
    default: return { L"Гинкго",   Vec3(0.195f, 0.275f, 0.060f), 0.075f, 0.080f };
    }
}

// One leaf: a pointed oval fanned from its stalk, six corners, four triangles.
void addLeaf(SimpleMeshData& d, const Vec3& base, const Vec3& dir, const Vec3& n, const Vec3& shadeN,
             float len, float width, const Vec3& col) {
    const Vec3 side = normalizeSafe(cross(n, dir), Vec3(1, 0, 0));
    const Vec3 cup = n * (0.10f * len);          // the blade is not flat
    const Vec3 p[6] = {
        base,
        base + dir * (0.30f * len) + side * (0.50f * width) + cup,
        base + dir * (0.74f * len) + side * (0.33f * width) + cup * 0.6f,
        base + dir * len,
        base + dir * (0.74f * len) - side * (0.33f * width) + cup * 0.6f,
        base + dir * (0.30f * len) - side * (0.50f * width) + cup,
    };
    const uint32_t b = (uint32_t)d.verts.size();
    for (int k = 0; k < 6; ++k) {
        SimpleVertex v;
        v.pos = p[k]; v.nrm = shadeN; v.col = col;
        v.uv[0] = dot(p[k] - base, side); v.uv[1] = dot(p[k] - base, dir);
        setTangent(v, side, 1.0f);
        d.verts.push_back(v);
    }
    const bool front = dot(cross(p[1] - p[0], p[2] - p[0]), shadeN) > 0.0f;
    const uint32_t fan[12] = { 0, 1, 2, 0, 2, 3, 0, 3, 4, 0, 4, 5 };
    for (int k = 0; k < 12; k += 3) {
        d.idx.push_back(b + fan[k]);
        d.idx.push_back(b + (front ? fan[k + 1] : fan[k + 2]));
        d.idx.push_back(b + (front ? fan[k + 2] : fan[k + 1]));
    }
}

struct Tree {
    TreeFile file;
    std::vector<int> choices;                    // records that are trees
    std::vector<std::wstring> names;
    std::vector<const wchar_t*> namePtrs;
    int current = -1;
    GpuMesh bark, leaves;
    SurfaceTexture barkScan;
    bool haveScan = false;
    std::string status;
    float height = 0.0f, radius = 0.0f;
    uint32_t leafCount = 0;
    // The forge's plane tree (forge/recipes/nature/plane_tree.cpp), the first
    // choice when it is there: bark and leaves painted into their own atlases,
    // three levels picked by distance (the shadow maps take the coarsest).
    GpuMesh fBark[3], fLeaves[3];
    SurfaceTexture fBarkMaps, fLeafMaps;
    bool forge = false, useForge = false;
    float fHeight = 0.0f, fRadius = 0.0f;
    std::string forgeStatus;

    bool ok() const { return bark.indexCount > 0 || useForge; }
    uint32_t barkTris() const { return useForge ? triangles(fBark[0]) : triangles(bark); }
    uint32_t leafTris() const { return useForge ? triangles(fLeaves[0]) : triangles(leaves); }

    void loadForge(Renderer& gfx, const std::string& root) {
        const std::string dir = root + "build_showcase\\plane_tree\\", mesh = dir + "plane_tree.mesh";
        std::string err;
        if (!fileExists(mesh) && !exportForge(root, "plane_tree", dir, err)) { forgeStatus = "forge tree: " + err; return; }
        for (int l = 0; l < 3; ++l) {
            SimpleMeshData b, f;
            if (!readForgeMesh(mesh, 2, l, 0, b, err) || !readForgeMesh(mesh, 2, l, 1, f, err)) { forgeStatus = "forge tree: " + err; return; }
            if (l == 0) for (const SimpleVertex& v : b.verts) {
                fHeight = std::max(fHeight, v.pos.y);
                fRadius = std::max(fRadius, std::sqrt(v.pos.x * v.pos.x + v.pos.z * v.pos.z));
            }
            if (l == 0) for (const SimpleVertex& v : f.verts) {
                fHeight = std::max(fHeight, v.pos.y);
                fRadius = std::max(fRadius, std::sqrt(v.pos.x * v.pos.x + v.pos.z * v.pos.z));
            }
            fBark[l] = gfx.createSimpleMesh(b.verts, b.idx);
            fLeaves[l] = gfx.createSimpleMesh(f.verts, f.idx);
        }
        if (!loadScan(gfx, dir + "tex_plane_tree", -1.0f, false, fBarkMaps, err) ||
            !loadScan(gfx, dir + "tex_plane_tree_leaf", -1.0f, false, fLeafMaps, err)) { forgeStatus = "forge tree: " + err; return; }
        forge = true;
        forgeStatus = "forge plane tree, " + std::to_string((int)(fHeight * 10.0f + 0.5f) / 10) + "." +
                      std::to_string((int)(fHeight * 10.0f + 0.5f) % 10) + " m: bark " + std::to_string(triangles(fBark[0])) +
                      " tris, leaves " + std::to_string(triangles(fLeaves[0])) + " tris";
    }

    void init(Renderer& gfx, const std::string& root) {
        std::string err;
        haveScan = loadScan(gfx, root + "assets\\bark001", 1.2f, true, barkScan, err);
        loadForge(gfx, root);
        if (forge) {
            wchar_t nm[64];
            swprintf_s(nm, L"Платан из кузницы, %.1f м", fHeight);
            names.push_back(nm);
        }
        if (!file.load(root + "assets\\city\\trees\\trees.pmtm", err)) {
            status = err;
            if (forge) { namePtrs.push_back(names[0].c_str()); build(gfx, 0); }
            return;
        }
        int perGroup[4] = {};
        for (int i = 0; i < (int)file.recs.size(); ++i) {
            const TreeRecord& r = file.recs[(size_t)i];
            if (r.group > 3 || r.height < 3.0f) continue;   // hedges, bushes, flowers: not trees
            choices.push_back(i);
            wchar_t nm[64];
            const wchar_t* extra = std::strstr(r.name, "grille") ? L" в решётке" : L"";
            swprintf_s(nm, L"%ls %d%ls, %.1f м", speciesOf(r.group).name, ++perGroup[r.group], extra, r.height);
            names.push_back(nm);
        }
        for (const std::wstring& s : names) namePtrs.push_back(s.c_str());
        if (choices.empty() && !forge) { status = "trees.pmtm has no trees in it"; return; }
        build(gfx, 0);
    }

    void build(Renderer& gfx, int choice) {
        if (forge && choice == 0) {
            bark.release(); leaves.release();
            current = 0; useForge = true;
            height = fHeight; radius = fRadius; leafCount = 0;
            status = forgeStatus;
            return;
        }
        const int rc = choice - (forge ? 1 : 0);
        if (rc < 0 || rc >= (int)choices.size()) return;
        bark.release(); leaves.release();
        current = choice; useForge = false;
        const TreeRecord& r = file.recs[(size_t)choices[(size_t)rc]];
        height = r.height; radius = r.radius;
        const Species sp = speciesOf(r.group);

        // Bark: the generator's lofted branches as they are. The ambient
        // occlusion it baked through the crown rides in the vertex colour,
        // and the bark scan modulates it.
        SimpleMeshData md;
        std::unordered_map<uint32_t, uint32_t> remap;
        const Vec3 barkCol(0.36f, 0.31f, 0.26f);
        for (uint32_t k = 0; k < r.lod[0].barkN; ++k) {
            const uint32_t gi = file.idx[r.lod[0].barkI + k];
            auto it = remap.find(gi);
            if (it == remap.end()) {
                const TreeVertex& g = file.verts[gi];
                SimpleVertex v;
                v.pos = Vec3(g.pos[0], g.pos[1], g.pos[2]);
                v.nrm = normalizeSafe(Vec3(g.nrm[0], g.nrm[1], g.nrm[2]), Vec3(0, 1, 0));
                const float ao = saturate((float)g.nrm[3] / 127.0f);
                v.col = barkCol * lerpf(0.35f, 1.0f, ao);
                v.uv[0] = g.uv[0]; v.uv[1] = g.uv[1];
                for (int c = 0; c < 4; ++c) v.tan[c] = g.tan[c];
                it = remap.emplace(gi, (uint32_t)md.verts.size()).first;
                md.verts.push_back(v);
            }
            md.idx.push_back(it->second);
        }
        bark = gfx.createSimpleMesh(md.verts, md.idx);

        // Leaves. The generator's cards are meant for its own shader, which
        // cuts them out of a leaf texture by alpha; the public renderer has no
        // alpha test, so the card is used as a surface to grow leaves on:
        // each triangle of it gets real leaves, oriented in its plane with a
        // tilt and a droop, shaded with the card's bent normal (the crown's
        // own shape) and darkened by the occlusion the generator baked.
        md.verts.clear(); md.idx.clear();
        double area = 0.0;
        for (uint32_t k = 0; k + 2 < r.lod[0].leafN; k += 3) {
            const TreeVertex* t[3];
            for (int c = 0; c < 3; ++c) t[c] = &file.verts[file.idx[r.lod[0].leafI + k + (uint32_t)c]];
            const Vec3 a(t[0]->pos[0], t[0]->pos[1], t[0]->pos[2]), b(t[1]->pos[0], t[1]->pos[1], t[1]->pos[2]);
            const Vec3 c3(t[2]->pos[0], t[2]->pos[1], t[2]->pos[2]);
            area += 0.5 * (double)length(cross(b - a, c3 - a));
        }
        const float kCover = 0.85f;                 // of the card's area that is leaf
        const float kMaxLeaves = 60000.0f;
        float leafLen = sp.leafLen, leafWid = sp.leafWidth;
        const float leafArea = 0.55f * leafLen * leafWid;
        const float want = (float)area * kCover / leafArea;
        if (want > kMaxLeaves) {                    // fewer, bigger leaves
            const float s = std::sqrt(want / kMaxLeaves);
            leafLen *= s; leafWid *= s;
        }
        const float perArea = kCover / (0.55f * leafLen * leafWid);
        LeafRng rng(0x7EAF00u + (uint32_t)choices[(size_t)choice] * 7919u);
        leafCount = 0;
        for (uint32_t k = 0; k + 2 < r.lod[0].leafN; k += 3) {
            const TreeVertex* t[3];
            Vec3 p[3], nb[3];
            float ao[3], hue[3];
            for (int c = 0; c < 3; ++c) {
                t[c] = &file.verts[file.idx[r.lod[0].leafI + k + (uint32_t)c]];
                p[c] = Vec3(t[c]->pos[0], t[c]->pos[1], t[c]->pos[2]);
                nb[c] = normalizeSafe(Vec3(t[c]->nrm[0], t[c]->nrm[1], t[c]->nrm[2]), Vec3(0, 1, 0));
                ao[c] = saturate((float)t[c]->nrm[3] / 127.0f);
                hue[c] = (float)t[c]->b[1] / 255.0f;
            }
            Vec3 g = cross(p[1] - p[0], p[2] - p[0]);
            const float triArea = 0.5f * length(g);
            if (triArea < 1e-7f) continue;
            g = g / (2.0f * triArea);
            const float expect = triArea * perArea;
            int count = (int)expect;
            if (rng.f() < expect - (float)count) ++count;
            const Vec3 e0 = normalize(p[1] - p[0]);
            const bool fallen = (p[0].y + p[1].y + p[2].y) < 0.75f;   // the litter under the crown
            for (int q = 0; q < count; ++q) {
                float u = rng.f(), v = rng.f();
                if (u + v > 1.0f) { u = 1.0f - u; v = 1.0f - v; }
                const float w = 1.0f - u - v;
                const Vec3 at = p[0] * w + p[1] * u + p[2] * v;
                const Vec3 bent = normalizeSafe(nb[0] * w + nb[1] * u + nb[2] * v, Vec3(0, 1, 0));
                const float occl = ao[0] * w + ao[1] * u + ao[2] * v;
                const float h = hue[0] * w + hue[1] * u + hue[2] * v;
                Vec3 n = dot(g, bent) < 0.0f ? g * -1.0f : g;
                Vec3 dir;
                if (fallen) {
                    n = Vec3(0, 1, 0);
                    const float a = rng.r(0.0f, TWO_PI);
                    dir = Vec3(std::sin(a), 0.0f, std::cos(a));
                } else {
                    const Vec3 e1 = cross(n, e0);
                    const float a = rng.r(0.0f, TWO_PI);
                    dir = normalize(e0 * std::cos(a) + e1 * std::sin(a) + Vec3(0, -0.45f, 0));
                    n = normalizeSafe(projectOnPlane(n, dir), n);
                    n = normalizeSafe(rotate(Quat::axisAngle(dir, rng.r(-0.65f, 0.65f)), n), n);
                    if (dot(n, bent) < 0.0f) n = n * -1.0f;
                }
                const Vec3 shade = fallen ? Vec3(0, 1, 0) : normalize(bent * 0.62f + n * 0.38f);
                const float size = rng.r(0.75f, 1.2f);
                Vec3 col = sp.leaf * lerpf(0.78f, 1.22f, h) * rng.r(0.85f, 1.15f);
                if (rng.f() < 0.07f) col = col * Vec3(1.35f, 1.15f, 0.7f);       // a few turning
                if (fallen) col = Vec3(0.30f, 0.22f, 0.10f) * rng.r(0.7f, 1.2f);
                col = col * lerpf(0.45f, 1.0f, occl);
                addLeaf(md, at - dir * (0.2f * leafLen * size), dir, n, shade,
                        leafLen * size, leafWid * size, col);
                ++leafCount;
            }
        }
        leaves = gfx.createSimpleMesh(md.verts, md.idx);
        status = narrow(names[(size_t)choice]) + ": bark " + std::to_string(triangles(bark)) +
                 " tris, " + std::to_string(leafCount) + " leaves (" + std::to_string(triangles(leaves)) + " tris)";
    }

    void draw(Renderer& gfx, bool depthOnly, float camDist) const {
        if (!ok()) return;
        const Mat4 world = matFromQuatPos(Quat::rotY(0.4f), kTreePos);
        if (useForge) {
            // the prepass and the scene must draw the same level; the shadow maps take the coarsest
            const int l = (depthOnly && !gfx.inDepthPrepass()) ? 2 : (camDist < 9.0f ? 0 : camDist < 30.0f ? 1 : 2);
            Material m;
            m.roughness = 0.8f;        // the prepass reads it; the scene takes the maps'
            m.detailStrength = 0.0f;
            gfx.setMaterial(m);
            gfx.setSurface(&fBarkMaps);
            gfx.drawStatic(fBark[l], world, Vec3(1, 1, 1), depthOnly);
            m.roughness = 0.55f;
            gfx.setMaterial(m);
            gfx.setSurface(&fLeafMaps);
            gfx.drawStatic(fLeaves[l], world, Vec3(1, 1, 1), depthOnly);
            gfx.setSurface(nullptr);
            return;
        }
        Material b;
        b.roughness = 0.88f;
        b.detail = Detail::Leather;
        b.detailStrength = haveScan ? 0.0f : 0.6f;
        gfx.setMaterial(b);
        gfx.setSurface(haveScan ? &barkScan : nullptr);
        gfx.drawStatic(bark, world, Vec3(1, 1, 1), depthOnly);
        gfx.setSurface(nullptr);
        Material l;
        l.roughness = 0.58f;
        l.reflectance = 0.35f;
        l.detailStrength = 0.0f;
        gfx.setMaterial(l);
        gfx.drawStatic(leaves, world, Vec3(1, 1, 1), depthOnly);
    }
    void release() {
        bark.release(); leaves.release(); barkScan.release();
        for (int l = 0; l < 3; ++l) { fBark[l].release(); fLeaves[l].release(); }
        fBarkMaps.release(); fLeafMaps.release();
    }
};

// ----------------------------------------------------------- the person -----
// The engine's own: the human rig, the body lofted over it, the gait that
// plants the feet and derives the body from them. Walking a circle, which is
// a gait that never stops turning - the lean, the counter rotation of the
// chest and the stepping-in of the inside foot all show.
struct Person {
    HumanRig rig;
    Pose pose;
    Character ch;
    Locomotion loco;
    std::vector<Mat4> bones;
    GpuMesh body;
    Soldier soldier;
    Soldier civilian;                 // the forge's civilian: same rig, body only
    int variant = -1;
    std::string status, civilianStatus;

    void init(Renderer& gfx, const std::string& root) {
        rig.build();
        pose.init(rig.skel);
        ch.init(kWalkCentre + Vec3(kWalkRadius, 0, 0), PI);
        ch.applyPhysique(Physique());
        loco.init(&rig);
        loco.setSurface(Surface::Stone);
        loco.reset(ch.state());
        loco.update(ch.state(), kStep, pose);
        pose.skinningMatrices(rig.skel, bones);
        setLook(gfx, 0);
        std::string err;
        if (!soldier.load(gfx, root + "assets\\character\\soldier", err)) status = "soldier look: " + err;
        const std::string dir = root + "build_showcase\\civilian\\";
        ForgeLook cl;
        cl.mesh = "civilian.mesh"; cl.parts = 1; cl.bodyMaps = "tex_civilian";
        err.clear();
        if ((fileExists(dir + cl.mesh) || exportForge(root, "civilian", dir, err)) && civilian.load(gfx, dir, err, cl))
            civilianStatus = "forge civilian, " + std::to_string(civilian.triangles(0)) + " triangles";
        else
            civilianStatus = "civilian look: " + err;
    }
    void setLook(Renderer& gfx, int v) {
        if (v == variant || v >= 6) return;   // 6 the soldier, 7 the civilian: no mesh to build
        body.release();
        SkinMeshData md;
        MeshBuilder::buildCharacter(rig, md, bodyPalette(v));
        body = gfx.createSkinMesh(md.verts, md.idx);
        variant = v;
    }
    // gait: 0 stands, 1 walks, 2 jogs.
    void step(float dt, int gait) {
        const CharacterState& cs = ch.state();
        Vec3 move;
        if (gait > 0) {
            const Vec3 r = Vec3(cs.pos.x - kWalkCentre.x, 0, cs.pos.z - kWalkCentre.z);
            const float d = std::max(lengthXZ(r), 0.01f);
            const Vec3 radial = r / d;
            const Vec3 tangent(radial.z, 0, -radial.x);         // clockwise from above
            move = normalize(tangent + radial * ((kWalkRadius - d) * 1.6f));
        }
        ch.update(move, gait > 1 ? 1 : 0, dt);
        loco.update(ch.state(), dt, pose);
        pose.skinningMatrices(rig.skel, bones);
    }
    Vec3 position() const { return ch.state().pos; }
    float yaw() const { return ch.state().yaw; }
    void draw(Renderer& gfx, bool depthOnly, int look, float camDist) const {
        if (bones.empty()) return;
        gfx.setBones(bones.data(), (int)bones.size());
        if (const Soldier* f = forgeLook(look)) f->drawBody(gfx, camDist, depthOnly);
        else if (body.indexCount) gfx.drawSkinned(body, Vec3(1, 1, 1), depthOnly);
    }
    const Soldier* forgeLook(int look) const {
        if (look == 6 && soldier.valid()) return &soldier;
        if (look == 7 && civilian.valid()) return &civilian;
        return nullptr;
    }
    uint32_t tris(int look) const { const Soldier* f = forgeLook(look); return f ? f->triangles(0) : triangles(body); }
    void release() { body.release(); soldier.release(); civilian.release(); }
};

// -------------------------------------------------------------- the car -----
// CarBody's pieces around the very ChassisSpec the physics drives, the way the
// player's car builds itself: shell and bolted panels in the paint, chrome,
// glass, four lamps (emissive at night, the headlights also a shadowed spot)
// and the wheels where the static weight distribution puts them.
struct Car {
    int kind = -1;
    ChassisSpec spec;
    VehicleDamage dmg;
    Vec3 wheelLocal[WheelCount];
    GpuMesh body, glass, chrome, wheel, lamp[LampCount], table, tableRim;
    float yaw = 0.55f;
    // The forge's taxi (forge/recipes/vehicle/sedan.cpp), the last choice: a
    // modelled, unwrapped and painted car in place of CarBody's, wheels in place,
    // lamps and glass painted into the one surface. x right, y up from the
    // ground, z forward.
    GpuMesh taxiBody, taxiWheels;
    SurfaceTexture taxiMaps, taxiWheelMaps;
    std::string taxiStatus;
    static const int kTaxi = (int)CarKind::Count;
    bool taxiOk() const { return taxiBody.indexCount > 0; }
    bool showTaxi() const { return kind == kTaxi && taxiOk(); }

    void loadTaxi(Renderer& gfx, const std::string& root) {
        const std::string dir = root + "build_showcase\\sedan\\";
        std::string err;
        SimpleMeshData b, w;
        if ((!fileExists(dir + "sedan.mesh") && !exportForge(root, "sedan", dir, err)) ||
            !readForgeMesh(dir + "sedan.mesh", 2, 0, 0, b, err) || !readForgeMesh(dir + "sedan.mesh", 2, 0, 1, w, err) ||
            !loadScan(gfx, dir + "tex_sedan", -1.0f, false, taxiMaps, err) ||
            !loadScan(gfx, dir + "tex_sedan_wheel", -1.0f, false, taxiWheelMaps, err)) {
            taxiStatus = "taxi: " + err;
            return;
        }
        taxiBody = gfx.createSimpleMesh(b.verts, b.idx);
        taxiWheels = gfx.createSimpleMesh(w.verts, w.idx);
        taxiStatus = "forge taxi, " + std::to_string(triangles(taxiBody) + triangles(taxiWheels)) + " triangles";
    }

    void build(Renderer& gfx, int k) {
        if (k == kind) return;
        release();
        kind = k;
        spec = carChassis((CarKind)std::min(k, kTaxi - 1));   // the taxi borrows a chassis for the lamps' light
        const float wb = std::max(spec.wheelbase, 0.5f);
        const float fw = clampf(spec.frontWeight, 0.2f, 0.8f);
        const float toRear = fw * wb, toFront = wb - toRear;
        for (int i = 0; i < WheelCount; ++i) {
            const float track = wheelIsFront(i) ? spec.trackFront : spec.trackRear;
            wheelLocal[i] = Vec3((wheelIsLeft(i) ? -0.5f : 0.5f) * track, spec.tyre.radius - spec.cgHeight,
                                 wheelIsFront(i) ? toFront : -toRear);
        }
        dmg.init(spec, wheelLocal, 0xDA11A6E0u);
        const Vec3 paint = carPaint((CarKind)k);
        SimpleMeshData all, part;
        Vec3 pivot;
        auto append = [&](const SimpleMeshData& p) {
            const uint32_t base = (uint32_t)all.verts.size();
            all.verts.insert(all.verts.end(), p.verts.begin(), p.verts.end());
            for (uint32_t i : p.idx) all.idx.push_back(base + i);
        };
        CarBody::buildShell(spec, wheelLocal, paint, part); append(part);
        for (int i = 0; i < PanelCount; ++i) { CarBody::buildPanel(spec, i, dmg.panelGeom(i), paint, part, pivot); append(part); }
        body = gfx.createSimpleMesh(all.verts, all.idx);
        all.verts.clear(); all.idx.clear();
        for (int i = 0; i < GlassCount; ++i) { CarBody::buildPane(spec, i, part); append(part); }
        glass = gfx.createSimpleMesh(all.verts, all.idx);
        CarBody::buildChrome(spec, part);
        chrome = gfx.createSimpleMesh(part.verts, part.idx);
        for (int i = 0; i < LampCount; ++i) {
            CarBody::buildLamp(spec, dmg.lampGeom(i), part);
            lamp[i] = gfx.createSimpleMesh(part.verts, part.idx);
        }
        CarBody::buildWheel(spec.tyre.radius, spec.tyre.width, part);
        wheel = gfx.createSimpleMesh(part.verts, part.idx);
        buildRing(0.0f, kTableRadius, kTableHeight, 96, 6, Vec3(0.62f, 0.63f, 0.66f), part);
        table = gfx.createSimpleMesh(part.verts, part.idx);
        buildBand(0.0f, kTableRadius, 0.0f, kTableHeight, 96, Vec3(0.20f, 0.20f, 0.22f), part);
        tableRim = gfx.createSimpleMesh(part.verts, part.idx);
    }
    Quat rotation() const { return Quat::rotY(yaw); }
    Vec3 bodyOrigin() const { return kCarPos + Vec3(0, kTableHeight + spec.cgHeight, 0); }

    void draw(Renderer& gfx, bool depthOnly, float night) const {
        if (!body.indexCount) return;
        const Quat rot = rotation();
        const Mat4 world = matFromQuatPos(rot, bodyOrigin());
        // the turntable: polished metal, so SSR and the sky have something to show
        Material metal;
        metal.roughness = 0.22f; metal.metallic = 1.0f; metal.reflectance = 0.9f; metal.detailStrength = 0.0f;
        gfx.setMaterial(metal);
        const Mat4 tw = matFromQuatPos(rot, kCarPos);
        gfx.drawStatic(table, tw, Vec3(1, 1, 1), depthOnly);
        gfx.drawStatic(tableRim, tw, Vec3(1, 1, 1), depthOnly);
        if (showTaxi()) {
            const Mat4 cw = matFromQuatPos(rot, kCarPos + Vec3(0, kTableHeight, 0));
            Material m;
            m.roughness = 0.35f;       // the prepass reads it; the scene takes the maps'
            m.reflectance = 0.5f; m.detailStrength = 0.0f;
            gfx.setMaterial(m);
            gfx.setSurface(&taxiMaps);
            gfx.drawStatic(taxiBody, cw, Vec3(1, 1, 1), depthOnly);
            m.roughness = 0.7f;
            gfx.setMaterial(m);
            gfx.setSurface(&taxiWheelMaps);
            gfx.drawStatic(taxiWheels, cw, Vec3(1, 1, 1), depthOnly);
            gfx.setSurface(nullptr);
            return;
        }

        Material paint;
        paint.roughness = 0.26f; paint.reflectance = 0.52f; paint.detailStrength = 0.0f;
        gfx.setMaterial(paint);
        gfx.drawStatic(body, world, Vec3(1, 1, 1), depthOnly);
        Material ch;
        ch.roughness = 0.14f; ch.metallic = 1.0f; ch.reflectance = 0.92f; ch.detailStrength = 0.0f;
        gfx.setMaterial(ch);
        gfx.drawStatic(chrome, world, Vec3(1, 1, 1), depthOnly);
        Material gl;
        gl.roughness = 0.08f; gl.reflectance = 0.65f; gl.detailStrength = 0.0f;
        gfx.setMaterial(gl);
        gfx.drawStatic(glass, world, Vec3(1, 1, 1), depthOnly);
        for (int i = 0; i < LampCount; ++i) {
            const LampGeom& lg = dmg.lampGeom(i);
            Material m;
            m.roughness = 0.14f; m.reflectance = 0.6f; m.detailStrength = 0.0f;
            m.emissive = night * (lg.head ? 45.0f : 14.0f);
            gfx.setMaterial(m);
            gfx.drawStatic(lamp[i], world, lerp(Vec3(1, 1, 1), lg.color, 0.6f), depthOnly);
        }
        Material rubber;
        rubber.roughness = 0.88f; rubber.reflectance = 0.35f; rubber.detail = Detail::Leather; rubber.detailStrength = 0.4f;
        gfx.setMaterial(rubber);
        for (int i = 0; i < WheelCount; ++i)
            gfx.drawStatic(wheel, matFromQuatPos(rot, bodyOrigin() + rotate(rot, wheelLocal[i])), Vec3(1, 1, 1), depthOnly);
    }
    // At night the headlights are real lights: spots with a shadow tile each.
    void addLights(Renderer& gfx, float night) const {
        if (night < 0.02f || !body.indexCount) return;
        const Quat rot = rotation();
        for (int i = 0; i < LampCount; ++i) {
            const LampGeom& lg = dmg.lampGeom(i);
            if (!lg.head) continue;
            PunctualLight p;
            p.position = bodyOrigin() + rotate(rot, lg.pos + lg.dir * 0.06f);
            p.direction = normalizeSafe(rotate(rot, lg.dir) + Vec3(0, -0.12f, 0), Vec3(0, 0, 1));
            if (showTaxi()) {          // the taxi's lenses, read off its nose; the borrowed chassis's beam
                p.position = kCarPos + Vec3(0, kTableHeight, 0) + rotate(rot, Vec3(lg.pos.x < 0 ? -0.62f : 0.62f, 0.67f, 2.12f));
                p.direction = normalizeSafe(rotate(rot, Vec3(0, -0.12f, 1)), Vec3(0, 0, 1));
            }
            p.color = lg.color;
            p.intensity = lg.intensity * 2.2f * night;
            p.range = lg.range;
            p.outerDeg = lg.outerDeg > 0.0f ? lg.outerDeg : 38.0f;
            p.innerDeg = p.outerDeg * 0.45f;
            p.castsShadow = true;
            gfx.addLight(p);
        }
    }
    uint32_t tris() const {
        if (showTaxi()) return triangles(taxiBody) + triangles(taxiWheels);
        uint32_t t = triangles(body) + triangles(glass) + triangles(chrome) + 4 * triangles(wheel);
        for (const GpuMesh& m : lamp) t += triangles(m);
        return t;
    }
    void release() {
        body.release(); glass.release(); chrome.release(); wheel.release(); table.release(); tableRim.release();
        for (GpuMesh& m : lamp) m.release();
    }
    void releaseAll() { release(); taxiBody.release(); taxiWheels.release(); taxiMaps.release(); taxiWheelMaps.release(); }
};

// ------------------------------------------------------------ the ground ----
struct Stage {
    GpuMesh plaza, grass, kerb;
    SurfaceTexture paving, turf;
    bool havePaving = false, haveTurf = false;

    void init(Renderer& gfx, const std::string& root) {
        std::string err;
        havePaving = loadScan(gfx, root + "assets\\pavingstones070", 0.45f, false, paving, err);
        haveTurf   = loadScan(gfx, root + "assets\\grass001", 0.5f, false, turf, err);
        SimpleMeshData md;
        buildRing(0.0f, kPlazaRadius, 0.0f, 128, 12, Vec3(0.42f, 0.40f, 0.37f), md);
        plaza = gfx.createSimpleMesh(md.verts, md.idx);
        buildRing(kPlazaRadius + 0.18f, 60.0f, -0.03f, 128, 16, Vec3(0.20f, 0.27f, 0.10f), md);
        grass = gfx.createSimpleMesh(md.verts, md.idx);
        buildBand(kPlazaRadius, kPlazaRadius + 0.18f, -0.03f, 0.10f, 160, Vec3(0.56f, 0.55f, 0.52f), md);
        kerb = gfx.createSimpleMesh(md.verts, md.idx);
    }
    // The flat ground casts nothing, so it stays out of the shadow maps; the
    // prepass needs it, or the ambient occlusion has no floor to land on.
    void draw(Renderer& gfx, bool depthOnly, bool shadowMap) const {
        if (!shadowMap) {
            Material p = havePaving ? Material() : Materials::concrete();
            p.roughness = 0.80f;
            gfx.setMaterial(p);
            gfx.setSurface(havePaving ? &paving : nullptr);
            gfx.drawStatic(plaza, Mat4::identity(), Vec3(1, 1, 1), depthOnly);
            Material g = haveTurf ? Material() : Materials::dirt();
            g.roughness = 0.92f;
            gfx.setMaterial(g);
            gfx.setSurface(haveTurf ? &turf : nullptr);
            gfx.drawStatic(grass, Mat4::identity(), Vec3(1, 1, 1), depthOnly);
            gfx.setSurface(nullptr);
        }
        gfx.setMaterial(Materials::stone());
        gfx.drawStatic(kerb, Mat4::identity(), Vec3(1, 1, 1), depthOnly);
    }
    void release() { plaza.release(); grass.release(); kerb.release(); paving.release(); turf.release(); }
};

// ------------------------------------------------------------ the camera ----
struct OrbitCam {
    Vec3 target = Vec3(-0.5f, 1.6f, 0.0f);
    float yaw = 0.35f, pitch = 0.30f, dist = 16.0f, fov = 40.0f;
    // where a framing is taking it; the camera eases there
    Vec3 gTarget = Vec3(-0.5f, 1.6f, 0.0f);
    float gYaw = 0.35f, gPitch = 0.30f, gDist = 16.0f;
    bool easing = false;

    Vec3 eye() const {
        const Vec3 d(std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch));
        Vec3 e = target + d * dist;
        e.y = std::max(e.y, 0.12f);
        return e;
    }
    void snap() { target = gTarget; yaw = gYaw; pitch = gPitch; dist = gDist; easing = false; }
    void update(float dt) {
        if (!easing) return;
        const float k = 1.0f - std::exp(-dt * 5.0f);
        target = lerp(target, gTarget, k);
        yaw += wrapPi(gYaw - yaw) * k;
        pitch += (gPitch - pitch) * k;
        dist += (gDist - dist) * k;
        if (lengthSq(target - gTarget) < 1e-6f && std::fabs(wrapPi(gYaw - yaw)) < 1e-4f &&
            std::fabs(gDist - dist) < 1e-3f) easing = false;
    }
};

enum Framing { FrameAll = 0, FrameBench, FrameTree, FramePerson, FrameCar, FrameCount };

// Distance at which a sphere of radius r fills the shorter side of the view.
float fitDistance(float r, float fovDeg, float aspect) {
    const float half = 0.5f * fovDeg * DEG2RAD;
    const float tv = std::tan(half), th = tv * aspect;
    return r / std::sin(std::atan(std::min(tv, th))) * 1.05f;
}

// --------------------------------------------------------------- the app ----
struct App {
    Window win;
    Renderer gfx;
    DevUI ui;
    std::string root;
    Stage ground;
    Bench bench;
    Tree tree;
    Person person;
    Car car;
    OrbitCam cam;
    FILE* log = nullptr;

    // panel state
    bool panelOn = true;
    float panelX = 14.0f, panelY = 14.0f;
    int tab = 0;
    bool playing = true;
    float timeScale = 1.0f;
    int gait = 1;
    int look = 0;
    int carKind = (int)CarKind::Sports;
    bool turntable = true;
    int treeChoice = 0;
    // Mid afternoon. The clock's sun stands on the -Z side all day, which is
    // behind the stage as the camera first sees it, so the default turn swings
    // it round to the camera's right: lit faces towards the lens, shadows
    // falling away from it and to the left.
    float hours = 15.0f;
    float sunTurn = 100.0f;              // degrees round the vertical
    float sunBoost = 3.5f;               // x the clock's sun colour
    float skyLevel = 0.6f;               // x the clock's sky (image based) light
    bool wire = false;
    int tonemap = 0;
    int framing = FrameAll;
    bool follow = false;
    PostSettings postDefaults;
    AOSettings aoDefaults;

    // input
    bool dragOrbit = false, dragPan = false;
    float lastMX = -1.0f, lastMY = -1.0f;
    float frameMs = 16.7f;
    int shotIndex = 0;

    void logf(const char* fmt, const char* a = "") {
        if (!log) return;
        std::fprintf(log, fmt, a);
        std::fflush(log);
    }

    bool init() {
        if (!win.create(L"person - витрина движка", 1600, 900)) return false;
        win.setClickToCapture(false);
        if (!gfx.init(win.hwnd(), win.width(), win.height())) {
            MessageBoxA(win.hwnd(), gfx.lastError().c_str(), "renderer", MB_ICONERROR);
            return false;
        }
        if (!ui.init(gfx.device(), gfx.context(), gfx.shaderDir()))
            MessageBoxA(win.hwnd(), ui.lastError().c_str(), "DevUI", MB_ICONWARNING);
        gfx.setOverlay([](void* user, int w, int h) { static_cast<DevUI*>(user)->render(w, h); }, &ui);
        root = projectRoot();
        fopen_s(&log, "showcase.log", "w");
        logf("root %s\n", root.c_str());
        logf("shaders %s\n", narrow(gfx.shaderDir()).c_str());

        ground.init(gfx, root);
        logf("ground: paving %s", ground.havePaving ? "scan" : "plain");
        logf(", grass %s\n", ground.haveTurf ? "scan" : "plain");
        bench.load(gfx, root);
        logf("bench: %s\n", bench.status.c_str());
        tree.init(gfx, root);
        logf("tree: %s\n", tree.status.c_str());
        person.init(gfx, root);
        logf("person: lofted body %s", std::to_string(triangles(person.body)).c_str());
        logf(" tris; %s\n", person.soldier.valid() ? "soldier look loaded" : person.status.c_str());
        logf("person: %s\n", person.civilianStatus.c_str());
        if (person.civilian.valid()) look = 7;
        car.loadTaxi(gfx, root);
        logf("car: %s\n", car.taxiStatus.c_str());
        if (car.taxiOk()) carKind = Car::kTaxi;
        car.build(gfx, carKind);
        logf("car: %s", car.showTaxi() ? "forge taxi" : carName((CarKind)carKind));
        logf(" %s tris\n", std::to_string(car.tris()).c_str());

        postDefaults = gfx.post();
        aoDefaults = gfx.ao();
        frame(FrameAll, true);
        return true;
    }

    // Aims the camera at one of the things; `instant` skips the easing.
    void frame(int f, bool instant) {
        framing = f;
        follow = false;
        const float aspect = (float)win.width() / (float)std::max(1, win.height());
        switch (f) {
        case FrameBench:
            cam.gTarget = kBenchPos + Vec3(0, 0.46f, 0.05f);
            cam.gYaw = kBenchYaw - 0.45f; cam.gPitch = 0.22f;   // front left, clear of the walk
            cam.gDist = fitDistance(1.05f, cam.fov, aspect);
            break;
        case FrameTree: {
            const float h = tree.ok() ? tree.height : 8.0f, r = tree.ok() ? tree.radius : 3.0f;
            cam.gTarget = kTreePos + Vec3(0.6f, h * 0.5f, 0);
            cam.gYaw = 0.42f; cam.gPitch = 0.10f;
            cam.gDist = fitDistance(std::max(h * 0.52f, r * 1.05f), cam.fov, aspect);
            break;
        }
        case FramePerson:
            follow = true;
            cam.gTarget = person.position() + Vec3(0, 0.95f, 0);
            // Three quarters from the front, on the side the circle turns to:
            // the head looks into the turn, so from the other side you get
            // the back of it.
            cam.gYaw = person.yaw() + kPersonView; cam.gPitch = 0.12f;
            cam.gDist = fitDistance(1.0f, cam.fov, aspect);
            break;
        case FrameCar:
            cam.gTarget = kCarPos + Vec3(0, 0.75f, 0);
            cam.gYaw = 0.55f; cam.gPitch = 0.20f;
            cam.gDist = fitDistance(2.55f, cam.fov, aspect);
            break;
        default:
            cam.gTarget = Vec3(-0.2f, 1.9f, 0.1f);
            cam.gYaw = 0.30f; cam.gPitch = 0.30f;
            cam.gDist = fitDistance(7.6f, cam.fov, aspect);
            break;
        }
        cam.easing = true;
        if (instant) cam.snap();
    }

    float night() const {
        const LightingState lit = evaluateLighting(hours);
        return lit.lampDim;
    }

    // The clock's light, swung round by the panel's turn.
    LightingState lighting() const {
        LightingState lit = evaluateLighting(hours);
        lit.lightDir = rotate(Quat::rotY(sunTurn * DEG2RAD), lit.lightDir);
        return lit;
    }

    void buildPanel(const DevUIInput& in) {
        ui.begin(win.width(), win.height(), in);
        if (panelOn) {
            const float w = 372.0f * ui.scale();
            ui.beginPanel(L"Витрина движка  (Tab скрыть)", &panelX, &panelY, w);
            static const wchar_t* const kTabs[] = { L"Сцена", L"Свет", L"Рендер", L"Сведения" };
            ui.tabs(kTabs, 4, &tab);
            if (tab == 0) scenePage();
            else if (tab == 1) lightPage();
            else if (tab == 2) renderPage();
            else infoPage();
            ui.endPanel();
        }
        ui.end();
    }

    void scenePage() {
        ui.label(L"ЛКМ - вращать, ПКМ - сдвиг, колесо - ближе", true);
        static const wchar_t* const kFrames[] = { L"Всё", L"Скамья", L"Дерево", L"Человек", L"Машина" };
        const int pick = ui.buttons(kFrames, FrameCount);
        if (pick >= 0) frame(pick, false);
        ui.keyHint(L"1..5");
        // A dolly zoom: the distance follows the lens, so the thing keeps its
        // size on screen and only the perspective changes.
        const float oldFov = cam.fov;
        if (ui.slider(L"Угол обзора", &cam.fov, 20.0f, 75.0f, L"%.0f°", 1.0f)) {
            const float k = std::tan(0.5f * oldFov * DEG2RAD) / std::tan(0.5f * cam.fov * DEG2RAD);
            cam.dist *= k; cam.gDist *= k;
        }
        ui.separator();
        ui.checkbox(L"Анимация идёт", &playing);
        ui.keyHint(L"Пробел");
        ui.slider(L"Скорость времени", &timeScale, 0.05f, 2.0f, L"%.2f×");
        static const wchar_t* const kGaits[] = { L"стоит", L"шаг", L"трусца" };
        ui.option(L"Походка", &gait, kGaits, 3);
        static const wchar_t* const kLooks[] = { L"синяя рубашка", L"вариант 2", L"вариант 3", L"вариант 4",
                                                 L"вариант 5", L"вариант 6", L"боец", L"горожанин" };
        const int looks = person.civilian.valid() ? 8 : (person.soldier.valid() ? 7 : 6);
        if (ui.option(L"Облик", &look, kLooks, looks)) person.setLook(gfx, look);
        ui.separator();
        static const wchar_t* const kCars[] = { L"хэтчбек", L"горячий хэтч", L"спорткар", L"маскл-кар",
                                                L"раллийная", L"фургон", L"электро", L"такси" };
        static_assert(sizeof(kCars) / sizeof(kCars[0]) == Car::kTaxi + 1, "one name per car, and the taxi");
        if (ui.option(L"Машина", &carKind, kCars, car.taxiOk() ? Car::kTaxi + 1 : Car::kTaxi)) car.build(gfx, carKind);
        ui.checkbox(L"Поворотный стол", &turntable);
        if (!tree.namePtrs.empty() &&
            ui.option(L"Дерево", &treeChoice, tree.namePtrs.data(), (int)tree.namePtrs.size())) {
            tree.build(gfx, treeChoice);
            if (framing == FrameTree) frame(FrameTree, false);
        }
    }

    void lightPage() {
        const int hh = (int)hours % 24, mm = (int)((hours - std::floor(hours)) * 60.0f);
        wchar_t clock[16];
        swprintf_s(clock, L"%02d:%02d", hh, mm);
        ui.slider(L"Время суток", &hours, 0.0f, 24.0f, L"%.2f", 0.25f, clock);
        static const wchar_t* const kQuick[] = { L"Утро", L"Полдень", L"Закат", L"Ночь" };
        const int q = ui.buttons(kQuick, 4);
        if (q >= 0) { const float t[4] = { 7.5f, 12.5f, 18.6f, 23.0f }; hours = t[q]; }
        ui.slider(L"Солнце по кругу", &sunTurn, -180.0f, 180.0f, L"%.0f°", 5.0f);
        ui.slider(L"Сила солнца", &sunBoost, 0.0f, 8.0f, L"x%.2f", 0.1f);
        ui.slider(L"Свет неба", &skyLevel, 0.0f, 2.0f, L"x%.2f", 0.05f);
        const LightingState lit = evaluateLighting(hours);
        ui.valuef(L"Высота солнца", L"%.1f°", lit.sunAltitudeDeg);
        ui.valuef(L"Фары и луна", L"%ls", lit.lampDim > 0.02f ? L"ночь: фары светят" : L"день");
        ui.label(L"Ночью фары - прожекторы с тенями,", true);
        ui.label(L"а светит луна вместо солнца.", true);
    }

    void renderPage() {
        PostSettings& ps = gfx.post();
        AOSettings& ao = gfx.ao();
        ui.checkbox(L"Автоэкспозиция", &ps.autoExposure);
        ui.slider(L"Поправка, EV", &ps.exposureComp, -3.0f, 3.0f, L"%+.1f", 0.1f);
        ui.checkbox(L"Свечение (bloom)", &ps.bloom);
        ui.slider(L"  сила свечения", &ps.bloomStrength, 0.0f, 0.30f, L"%.3f", 0.005f);
        ui.checkbox(L"Затенение SSAO", &ao.enabled);
        ui.slider(L"  сила", &ao.intensity, 0.0f, 4.0f, L"%.2f", 0.1f);
        ui.slider(L"  радиус, м", &ao.radius, 0.1f, 2.0f, L"%.2f", 0.05f);
        ui.checkbox(L"Контактные тени", &ao.contact);
        ui.checkbox(L"Сглаживание TAA", &ps.taa);
        ui.checkbox(L"Глубина резкости", &ps.dof);
        ui.checkbox(L"Размытие движения", &ps.motionBlur);
        ui.checkbox(L"Отражения SSR", &ps.ssr);
        if (ui.checkbox(L"Каркас", &wire)) gfx.setWireframe(wire);
        static const wchar_t* const kTone[] = { L"ACES", L"Hable", L"Reinhard", L"без кривой" };
        if (ui.option(L"Тональная кривая", &tonemap, kTone, 4)) ps.tonemap = (Tonemapper)tonemap;
        ui.slider(L"Контраст", &ps.contrast, 0.8f, 1.4f, L"%.2f", 0.02f);
        ui.slider(L"Насыщенность", &ps.saturation, 0.0f, 1.6f, L"%.2f", 0.05f);
        ui.slider(L"Зерно", &ps.grain, 0.0f, 0.10f, L"%.3f", 0.005f);
        if (ui.button(L"Вернуть всё как было")) {
            ps = postDefaults; ao = aoDefaults; tonemap = (int)ps.tonemap;
            wire = false; gfx.setWireframe(false);
        }
    }

    void infoPage() {
        ui.valuef(L"Кадр", L"%.1f мс  (%.0f к/с)", frameMs, 1000.0f / std::max(frameMs, 0.1f));
        ui.valuef(L"Экспозиция", L"×%.2f", gfx.postfx().exposure());
        ui.valuef(L"Скамья", bench.ok() ? L"%u треуг." : L"нет", triangles(bench.mesh));
        ui.valuef(L"Дерево, кора", tree.ok() ? L"%u треуг." : L"нет", tree.barkTris());
        if (tree.useForge) ui.valuef(L"Дерево, листья", L"%u треуг.", tree.leafTris());
        else ui.valuef(L"Дерево, листья", L"%u (%u треуг.)", tree.leafCount, triangles(tree.leaves));
        ui.valuef(L"Человек", L"%u треуг., %d костей", person.tris(look), (int)person.bones.size());
        ui.valuef(L"Машина", L"%u треуг.", car.tris());
        ui.valuef(L"Шаг / каданс", L"%.2f м, %.2f Гц", person.loco.stride(), person.loco.cadence());
        ui.separator();
        if (!bench.ok()) ui.label(widen("скамья: " + bench.status).c_str(), true);
        if (!tree.ok()) ui.label(widen("дерево: " + tree.status).c_str(), true);
        if (!person.soldier.valid()) ui.label(widen(person.status).c_str(), true);
        if (!person.civilian.valid()) ui.label(widen(person.civilianStatus).c_str(), true);
        if (!car.taxiOk()) ui.label(widen(car.taxiStatus).c_str(), true);
        if (!ground.havePaving || !ground.haveTurf)
            ui.label(L"сканы земли: tools\\fetch_assets.ps1", true);
        ui.label(L"F5 - перечитать шейдеры, F12 - снимок", true);
    }

    void handleInput(float dt) {
        if (win.keyPressed(VK_ESCAPE)) PostQuitMessage(0);
        if (win.keyPressed(VK_TAB)) panelOn = !panelOn;
        if (win.keyPressed(VK_SPACE)) playing = !playing;
        for (int k = 0; k < FrameCount; ++k)
            if (win.keyPressed('1' + k)) frame(k, false);
        if (win.keyPressed(VK_F5)) { gfx.reloadShaders(); ui.reloadShaders(); }

        const float mx = win.mouseX(), my = win.mouseY();
        const float dx = lastMX < 0.0f ? 0.0f : mx - lastMX, dy = lastMY < 0.0f ? 0.0f : my - lastMY;
        lastMX = mx; lastMY = my;
        const bool overUI = panelOn && ui.wantsMouse();
        if (win.keyPressed(VK_LBUTTON) && !overUI) dragOrbit = true;
        if (!win.keyDown(VK_LBUTTON)) dragOrbit = false;
        if (win.keyPressed(VK_RBUTTON) && !overUI) dragPan = true;
        if (!win.keyDown(VK_RBUTTON)) dragPan = false;
        if (dragOrbit && (dx != 0.0f || dy != 0.0f)) {
            if (cam.easing) { cam.snap(); }
            cam.yaw -= dx * 0.0065f;
            cam.pitch = clampf(cam.pitch + dy * 0.005f, -0.05f, 1.45f);
            cam.gYaw = cam.yaw; cam.gPitch = cam.pitch;
        }
        if (dragPan && (dx != 0.0f || dy != 0.0f)) {
            if (cam.easing) { cam.snap(); }
            follow = false;
            const Vec3 fwd = normalize(cam.target - cam.eye());
            const Vec3 right = normalizeSafe(cross(Vec3(0, 1, 0), fwd), Vec3(1, 0, 0));
            const Vec3 up = cross(fwd, right);
            const float k = cam.dist * 0.0012f;
            cam.target = cam.target - right * (dx * k) + up * (dy * k);
            cam.gTarget = cam.target;
        }
        if (!overUI && win.wheel() != 0.0f) {
            cam.dist = clampf(cam.dist * std::pow(0.88f, win.wheel()), 0.6f, 80.0f);
            cam.gDist = cam.dist;
        }
        (void)dt;
    }

    void simulate(float dt) {
        if (!playing) return;
        const float sdt = dt * timeScale;
        person.step(sdt, gait);
        if (turntable) car.yaw += 0.22f * sdt;
    }

    void render(float dt, float time) {
        if (follow) {
            cam.gTarget = person.position() + Vec3(0, 0.95f, 0);
            if (!cam.easing) cam.target = cam.gTarget;
        }
        cam.update(dt);

        const float aspect = (float)win.width() / (float)std::max(1, win.height());
        const Vec3 eye = cam.eye();
        const Vec3 fwd = normalize(cam.target - eye);
        const Vec3 rgt = normalizeSafe(cross(Vec3(0, 1, 0), fwd), Vec3(1, 0, 0));
        const Vec3 upv = cross(fwd, rgt);
        const float fovY = cam.fov * DEG2RAD;
        const Mat4 view = matLookAtLH(eye, cam.target, Vec3(0, 1, 0));
        const Mat4 proj = matPerspectiveLH(fovY, aspect, 0.08f, 400.0f);

        // The clock owns the sun's direction, as in the game; the panel can
        // swing it round the vertical to put the shadows somewhere else.
        const LightingState lit = lighting();
        const float nightAmt = lit.lampDim;

        CascadeView cv;
        cv.camPos = eye; cv.camFwd = fwd; cv.camRight = rgt; cv.camUp = upv;
        cv.tanHalfFovY = std::tan(fovY * 0.5f);
        cv.aspect = aspect;
        cv.nearZ = 0.1f;
        cv.farZ = std::min(60.0f, lit.shadowFar);
        cv.lightDir = lit.lightDir;
        gfx.fitShadowCascades(cv);

        FrameConstants fc;
        fc.viewProj = view * proj;
        fc.camPos[0] = eye.x; fc.camPos[1] = eye.y; fc.camPos[2] = eye.z; fc.camPos[3] = time;
        fc.camRight[0] = rgt.x; fc.camRight[1] = rgt.y; fc.camRight[2] = rgt.z; fc.camRight[3] = cv.tanHalfFovY * aspect;
        fc.camUp[0] = upv.x; fc.camUp[1] = upv.y; fc.camUp[2] = upv.z; fc.camUp[3] = cv.tanHalfFovY;
        fc.camFwd[0] = fwd.x; fc.camFwd[1] = fwd.y; fc.camFwd[2] = fwd.z;
        applyLightingTo(fc.lightDir, fc.lightColor, fc.sky, fc.fog, lit);
        fc.fog[0] = std::max(fc.fog[0], 45.0f);       // a small stage: keep the haze off it
        fc.fog[1] = std::max(fc.fog[1], 260.0f);
        // An open plaza sees the whole sky; a street sees a strip of it between
        // the buildings. Lit as the game lights a street, the sky out here
        // drowns the sun and nothing casts a shadow you can see, so the stage
        // turns the sky down and the sun up (both on the light page).
        fc.lightColor[0] *= sunBoost; fc.lightColor[1] *= sunBoost; fc.lightColor[2] *= sunBoost;
        fc.lightDir[3] *= skyLevel;
        gfx.setFrameConstants(fc);
        gfx.setWeatherConstants(WeatherConstants());
        gfx.post().sceneEV = lit.exposureHint;
        gfx.post().focusDist = length(cam.target - eye);
        // The game's 9 m focus band suits a camera a few metres behind the
        // player; pulled back to frame the whole stage it would blur half of
        // it. Widen it with the distance so a wide shot stays a wide shot.
        gfx.post().focusRange = std::max(9.0f, cam.dist * 3.0f);

        gfx.clearLights();
        car.addLights(gfx, nightAmt);

        const float personDist = length(person.position() + Vec3(0, 1.0f, 0) - eye);
        const float treeDist = std::max(0.0f, length(kTreePos + Vec3(0, tree.height * 0.5f, 0) - eye) - tree.radius);
        // shadowMap: a shadow map pass (sun or spot); depthOnly: any depth pass.
        auto drawAll = [&](bool depthOnly, bool shadowMap) {
            ground.draw(gfx, depthOnly, shadowMap);
            bench.draw(gfx, depthOnly);
            tree.draw(gfx, depthOnly, treeDist);
            car.draw(gfx, depthOnly, nightAmt);
            person.draw(gfx, depthOnly, look, personDist);
        };

        for (int c = 0; c < kShadowCascades; ++c) {
            gfx.beginShadowPass(c);
            drawAll(true, true);
        }
        const int spots = gfx.prepareSpotShadows(eye);
        for (int s = 0; s < spots; ++s) {
            gfx.beginSpotShadowPass(s);
            drawAll(true, true);
        }
        const int points = gfx.preparePointShadows(eye);
        for (int s = 0; s < points; ++s)
            for (int f = 0; f < 6; ++f) {
                gfx.beginPointShadowPass(s, f);
                drawAll(true, true);
            }
        gfx.beginDepthPrepass();
        drawAll(true, false);
        gfx.endDepthPrepass();
        gfx.beginScenePass();
        gfx.drawSky();
        drawAll(false, false);
        gfx.present(false, dt);
    }

    DevUIInput uiInput() const {
        DevUIInput in;
        in.mouseX = win.mouseX();
        in.mouseY = win.mouseY();
        in.mouseDown = win.keyDown(VK_LBUTTON);
        in.mouseClicked = win.keyPressed(VK_LBUTTON);
        in.wheel = win.wheel();
        return in;
    }

    // ---- interactive -------------------------------------------------------
    int run() {
        LARGE_INTEGER freq, prev, now;
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&prev);
        float time = 0.0f;
        for (;;) {
            win.beginFrame();
            if (!win.pumpMessages()) break;
            if (win.resized()) gfx.resize(win.width(), win.height());
            QueryPerformanceCounter(&now);
            const float raw = (float)((double)(now.QuadPart - prev.QuadPart) / (double)freq.QuadPart);
            prev = now;
            const float dt = clampf(raw, 1.0f / 500.0f, 1.0f / 15.0f);
            frameMs = lerpf(frameMs, raw * 1000.0f, 0.08f);
            time += dt;

            buildPanel(uiInput());
            handleInput(dt);
            simulate(dt);
            render(dt, time);
            if (win.keyPressed(VK_F12)) {
                wchar_t name[64];
                swprintf_s(name, L"showcase_%03d.bmp", shotIndex++);
                gfx.saveScreenshot(name);
            }
        }
        return 0;
    }

    // ---- -shot: fixed steps, fixed framings, one picture each --------------
    int shots(float seconds) {
        struct Shot { const wchar_t* file; int framing; int tab; bool panel; };
        const Shot list[] = {
            { L"showcase_overview.bmp", FrameAll,    2, true  },
            { L"showcase_bench.bmp",    FrameBench,  0, false },
            { L"showcase_tree.bmp",     FrameTree,   0, false },
            { L"showcase_person.bmp",   FramePerson, 0, false },
            { L"showcase_car.bmp",      FrameCar,    0, false },
        };
        float time = 0.0f;
        int frameNo = 0;
        auto tick = [&](bool sim) -> bool {
            win.beginFrame();
            if (!win.pumpMessages()) return false;
            DevUIInput none;                            // no mouse: the same picture every run
            buildPanel(none);
            if (sim) simulate(kStep);
            time += kStep;
            render(kStep, time);
            ++frameNo;
            return true;
        };
        const int warm = std::max(1, (int)(seconds / kStep + 0.5f));
        for (const Shot& s : list) {
            panelOn = s.panel;
            tab = s.tab;
            // walk on for a while (the warm-up the first time), aimed at the thing...
            const int walk = (&s == &list[0]) ? warm : 36;
            for (int i = 0; i < walk; ++i) {
                frame(s.framing, true);
                if (!tick(true)) return 1;
            }
            // The walker is shot when the circle has brought them round to
            // face the sun (one lap is about six seconds), not against it.
            if (s.framing == FramePerson) {
                const Vec3 L = lighting().lightDir;
                const float sunYaw = std::atan2(L.x, L.z);
                for (int i = 0; i < 900 && std::fabs(wrapPi(person.yaw() + kPersonView - sunYaw)) > 0.2f; ++i) {
                    frame(s.framing, true);
                    if (!tick(true)) return 1;
                }
            }
            // The turntable has been going all along; stop it at the angle
            // that shows the car's sunlit flank, so the shot does not depend
            // on how long the walker took.
            if (s.framing == FrameCar) car.yaw = 1.75f;
            // ...then hold still so the eye adaptation and TAA settle on one pose
            for (int i = 0; i < 48; ++i) if (!tick(false)) return 1;
            const bool ok = gfx.saveScreenshot(s.file);
            if (log) std::fprintf(log, "%ls %s (frame %d, t %.2f s)\n", s.file, ok ? "written" : "FAILED", frameNo, time);
        }
        if (log) {
            std::fprintf(log, "person: stride %.2f m, cadence %.2f Hz, at (%.2f, %.2f)\n",
                         person.loco.stride(), person.loco.cadence(), person.position().x, person.position().z);
            std::fflush(log);
        }
        return 0;
    }

    void shutdown() {
        ground.release(); bench.release(); tree.release(); person.release(); car.releaseAll();
        ui.shutdown();
        gfx.shutdown();
        win.destroy();
        if (log) { std::fclose(log); log = nullptr; }
    }
};

} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    float shotSeconds = -1.0f;
    for (int i = 1; i < __argc; ++i)
        if (std::wcscmp(__wargv[i], L"-shot") == 0)
            shotSeconds = (i + 1 < __argc) ? (float)_wtof(__wargv[i + 1]) : 3.0f;

    App* app = new App();                // big: keep it off the stack
    if (!app->init()) return 1;
    const int rc = shotSeconds >= 0.0f ? app->shots(shotSeconds) : app->run();
    app->shutdown();
    delete app;
    return rc;
}
