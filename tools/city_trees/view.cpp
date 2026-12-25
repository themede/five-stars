// view.cpp - a grove, a hedge, beds and a shore through the engine's own
// renderer: screenshots and timings.
//   city_trees_view.exe [-only name] [-w 1600 -h 900] [-bench plants.txt] [-city plants.txt]
// Run with the repository as the working directory; BMPs land in the current one.
#include "../../src/core/Window.h"
#include "../../src/render/Renderer.h"
#include "../../src/render/MeshBuilder.h"
#include "../../src/render/Lighting.h"
#include "../../src/world/Vegetation.h"
#include "../../src/world/Water.h"
#include "../../src/world/Wind.h"
#include <cstdio>
#include <string>
#include <vector>
#include <chrono>
using namespace pm;

static double nowMs() { using namespace std::chrono; return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count(); }

struct Shot {
    const char* name; Vec3 eye, at; float fov, hour, wind, wet, snow; int scene; float overcast; int frames;
};

// ---------------------------------------------------------------- gpu timer --
struct GpuTimer {
    ID3D11Query* dis[4] = {}; ID3D11Query* a[4][8] = {}; ID3D11Query* b[4][8] = {}; int n[4] = {}; int f = 0; double sum[8] = {}; int cnt = 0; ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr;
    void init(ID3D11Device* d, ID3D11DeviceContext* c) { dev = d; ctx = c; D3D11_QUERY_DESC q = { D3D11_QUERY_TIMESTAMP_DISJOINT, 0 }; D3D11_QUERY_DESC t = { D3D11_QUERY_TIMESTAMP, 0 }; for (int i = 0; i < 4; ++i) { d->CreateQuery(&q, &dis[i]); for (int k = 0; k < 8; ++k) { d->CreateQuery(&t, &a[i][k]); d->CreateQuery(&t, &b[i][k]); } } }
    void beginFrame() { ctx->Begin(dis[f & 3]); n[f & 3] = 0; }
    int  begin() { int k = n[f & 3]++; ctx->End(a[f & 3][k]); return k; }
    void end(int k) { ctx->End(b[f & 3][k]); }
    void endFrame(bool record) {
        ctx->End(dis[f & 3]); ++f; if (f < 4) return; int r = f & 3; D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj; while (ctx->GetData(dis[r], &dj, sizeof(dj), 0) == S_FALSE) {}
        if (!record || dj.Disjoint) return; for (int k = 0; k < n[r]; ++k) { UINT64 x, y; while (ctx->GetData(a[r][k], &x, 8, 0) == S_FALSE) {} while (ctx->GetData(b[r][k], &y, 8, 0) == S_FALSE) {} sum[k] += (double)(y - x) * 1000.0 / dj.Frequency; } ++cnt;
    }
    void reset() { for (double& s : sum) s = 0; cnt = 0; }
};

static void plane(SimpleMeshData& m, float x0, float z0, float x1, float z1, float y, int n, const Vec3& c) {
    uint32_t b = (uint32_t)m.verts.size();
    for (int j = 0; j <= n; ++j) for (int i = 0; i <= n; ++i) { SimpleVertex v; v.pos = Vec3(lerpf(x0, x1, i / (float)n), y, lerpf(z0, z1, j / (float)n)); v.nrm = Vec3(0, 1, 0); v.col = c; v.uv[0] = v.pos.x; v.uv[1] = v.pos.z; v.tan[0] = 127; v.tan[1] = v.tan[2] = 0; v.tan[3] = -127; m.verts.push_back(v); }
    for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) { uint32_t A = b + j * (n + 1) + i, B = A + 1, C = A + n + 2, D = A + n + 1; for (uint32_t k : { A, D, C, A, C, B }) m.idx.push_back(k); }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR cmd, int) {
    char args[2048]; WideCharToMultiByte(CP_UTF8, 0, cmd, -1, args, 2048, nullptr, nullptr); std::string a = args;
    auto val = [&](const char* k, const char* def) { size_t p = a.find(k); if (p == std::string::npos) return std::string(def); p += strlen(k); while (p < a.size() && a[p] == ' ') ++p; size_t e = a.find(' ', p); return a.substr(p, e == std::string::npos ? std::string::npos : e - p); };
    int W = atoi(val("-w ", "1600").c_str()), H = atoi(val("-h ", "900").c_str()); std::string only = val("-only ", ""), city = val("-city ", ""); bool bench = a.find("-bench") != std::string::npos; std::string root = val("-assets ", "");
    FILE* lg = fopen("view.log", "w");
    Window win; if (!win.create(L"city trees", 1280, 720)) return 1;
    Renderer gfx; if (!gfx.init(win.hwnd(), W, H, 4)) { fprintf(lg, "init: %s\n", gfx.lastError().c_str()); fclose(lg); return 1; }

    SurfaceTexture grass, paving; std::string e;
    auto load = [&](SurfaceTexture& t, const char* dir, float tiles) { SurfaceMaps m; if (findSurfaceMaps(dir, m, e)) { m.tilesPerMetre = tiles; if (!t.load(gfx.device(), gfx.context(), m, e)) fprintf(lg, "%s\n", e.c_str()); } };
    load(grass, "assets/grass001", .5f); load(paving, "assets/pavingstones070", .6f);
    SimpleMeshData gm, pm2; plane(gm, -160, -160, 160, 160, 0, 8, Vec3(.55f, .60f, .45f)); plane(pm2, -60, 3.0f, 60, 6.2f, .006f, 4, Vec3(.6f, .6f, .6f)); GpuMesh ground = gfx.createSimpleMesh(gm.verts, gm.idx), path = gfx.createSimpleMesh(pm2.verts, pm2.idx);
    SimpleMeshData bx; MeshBuilder::buildBox(Vec3(.5f, .5f, .5f), Vec3(1, 1, 1), bx); for (size_t i = 0; i + 2 < bx.idx.size(); i += 3) { Vec3 g = cross(bx.verts[bx.idx[i + 1]].pos - bx.verts[bx.idx[i]].pos, bx.verts[bx.idx[i + 2]].pos - bx.verts[bx.idx[i]].pos); if (dot(g, bx.verts[bx.idx[i]].nrm) < 0) std::swap(bx.idx[i + 1], bx.idx[i + 2]); } GpuMesh box = gfx.createSimpleMesh(bx.verts, bx.idx);

    // ---- scenes: 0 grove, 1 shore, 2 the game's own plants
    Vegetation veg[3]; Water sea; sea.init(4u); Wind wind; wind.init(777u);
    for (Vegetation& v : veg) { v.init(0x51A71u); v.settings.maxPlants = 4000; if (!root.empty()) v.setAssetRoot(root); }
    auto put = [&](Vegetation& v, PlantKind k, float x, float z, float yaw, float h, float r) { int i = v.plant(k, Vec3(x, 0, z), yaw); if (i >= 0) { v.at(i).height = h; v.at(i).radius = r; v.at(i).base.y = 0; } };
    {
        Vegetation& v = veg[0];
        const float T[][3] = { { 0, 0, 4.8f }, { -9.5f, 1.5f, 4.6f }, { 9, -1, 5.2f }, { -4, -9.5f, 4.9f }, { 6.5f, -10.5f, 4.4f }, { 15.5f, -9, 4.7f }, { -14.5f, -8, 5.0f }, { -19, 2, 4.5f }, { 19.5f, 2.5f, 4.6f }, { -9, -18, 5.0f }, { 2, -20, 4.7f }, { 12, -19, 5.1f }, { -20, -20, 4.6f }, { 24, -14, 4.9f }, { 30, 1, 4.5f }, { -30, 0, 4.7f }, { -28, -14, 4.9f }, { 22, -25, 5.0f }, { -2, -32, 4.8f } };
        for (auto& t : T) put(v, PlantKind::Sapling, t[0], t[1], 0, t[2], 1.2f);
        for (int i = 0; i < 4; ++i) put(v, PlantKind::Sapling, -9.f + i * 6.0f, 8.6f, 0, 2.2f + .1f * i, .45f);
        for (int i = 0; i < 9; ++i) put(v, PlantKind::Hedge, -6.5f + .8f * i, 2.2f, HALF_PI, 1.05f, .44f);
        for (int i = 0; i < 5; ++i) put(v, PlantKind::Hedge, 4.5f + 1.9f * i, 2.0f, 0, 1.0f, .43f);
        for (int i = 0; i < 12; ++i) put(v, PlantKind::Grass, -10.f + 1.45f * i, 7.2f, .3f * i, i & 1 ? .40f : .38f, i & 1 ? .16f : .14f);
        for (int i = 0; i < 40; ++i) put(v, PlantKind::Grass, -24.f + 1.23f * i, -2.f - 3.1f * ((i * 7) % 5), .7f * i, .25f + .02f * (i % 10), .15f);
        for (int i = 0; i < 4; ++i) v.addStreetTree(Vec3(5.f + i * 6.0f, 0.006f, 9.9f), 0);
    }
    {
        Vegetation& v = veg[1]; v.setWater(&sea); v.settings.grassChance = .30f; v.settings.hedgeChance = 0; v.settings.treeChance = .006f; v.settings.reedChance = .55f; v.settings.grassStep = 1.2f; v.populate(Vec3(0, 0, 26), 24);
        fprintf(lg, "shore: reeds %d grass %d\n", v.countOf(PlantKind::Reed), v.countOf(PlantKind::Grass));
    }
    if (!city.empty()) {
        FILE* f = fopen(city.c_str(), "r"); int k, n = 0; float x, y, z, yaw, h, r; if (f) { while (fscanf(f, "%d %f %f %f %f %f %f", &k, &x, &y, &z, &yaw, &h, &r) == 7) { int i = veg[2].plant((PlantKind)k, Vec3(x, y, z), yaw); if (i >= 0) { veg[2].at(i).height = h; veg[2].at(i).radius = r; veg[2].at(i).base.y = y; ++n; } } fclose(f); } fprintf(lg, "city: %d plants\n", n);
    }
    double t0 = nowMs(); if (!veg[0].createMeshes(gfx)) return 1; fprintf(lg, "createMeshes %.1f ms %s\n", nowMs() - t0, veg[0].lastError().c_str()); fflush(lg);
    if (!veg[0].lastError().empty()) { fclose(lg); return 1; }
    veg[1].createMeshes(gfx); if (!city.empty()) veg[2].createMeshes(gfx);

    gfx.post().motionBlur = false; gfx.post().dof = false; gfx.post().grain = 0;
    std::vector<Shot> shots = {
        { "under",    Vec3(-2.6f, 1.75f, 3.0f), Vec3(1.2f, 6.2f, -1.6f), 70, 15.f, 3, 0, 0, 0, 0, 70 },
        { "trunk",    Vec3(1.05f, 1.45f, .55f), Vec3(0, 1.35f, 0), 55, 10.5f, 3, 0, 0, 0, 0, 60 },
        { "trunk2",   Vec3(-9.0f, 1.35f, 2.6f), Vec3(-9.5f, 1.2f, 1.5f), 55, 10.5f, 3, 0, 0, 0, 0, 60 },
        { "trunk3",   Vec3(9.9f, 1.35f, -.2f), Vec3(9.f, 1.2f, -1.f), 55, 10.5f, 3, 0, 0, 0, 0, 60 },
        { "back",     Vec3(8.5f, 1.7f, 9.5f), Vec3(-3.f, 5.0f, -6.f), 55, 14.2f, 3, 0, 0, 0, 0, 60 },
        { "d15",      Vec3(-4.f, 1.75f, 15.f), Vec3(0.f, 4.8f, 0.f), 55, 10.f, 3, 0, 0, 0, 0, 60 },
        { "d60",      Vec3(14.f, 2.2f, 58.f), Vec3(0.f, 5.0f, 0.f), 40, 10.5f, 3, 0, 0, 0, 0, 60 },
        { "windy",    Vec3(-4.f, 1.75f, 15.f), Vec3(0.f, 4.8f, 0.f), 55, 10.f, 17, 0, 0, 0, 0, 90 },
        { "hedge",    Vec3(-4.4f, 1.55f, 4.1f), Vec3(-2.4f, .65f, 2.1f), 55, 10.5f, 3, 0, 0, 0, 0, 60 },
        { "bush",     Vec3(5.6f, 1.45f, 4.6f), Vec3(7.2f, .55f, 1.8f), 55, 10.5f, 3, 0, 0, 0, 0, 60 },
        { "beds",     Vec3(-6.2f, 1.35f, 8.9f), Vec3(-4.4f, .25f, 6.6f), 55, 10.5f, 3, 0, 0, 0, 0, 60 },
        { "young",    Vec3(-1.6f, 1.6f, 12.2f), Vec3(-3.2f, 1.9f, 8.3f), 60, 10.5f, 3, 0, 0, 0, 0, 60 },
        { "grille",   Vec3(6.5f, 1.5f, 11.6f), Vec3(5.0f, .5f, 9.8f), 55, 10.5f, 3, 0, 0, 0, 0, 60 },
        { "shore",    Vec3(-3.0f, 1.6f, 21.5f), Vec3(2.0f, .5f, 29.0f), 55, 15.f, 5, 0, 0, 1, 0, 60 },
        { "rain",     Vec3(-6.f, 1.75f, 11.f), Vec3(0.f, 3.6f, 0.f), 60, 13.f, 8, .9f, 0, 0, .8f, 60 },
        { "snow",     Vec3(-6.f, 1.75f, 11.f), Vec3(0.f, 3.6f, 0.f), 60, 13.f, 3, 0, .8f, 0, .5f, 60 },
        { "dusk",     Vec3(8.5f, 1.7f, 9.5f), Vec3(-3.f, 5.0f, -6.f), 55, 17.6f, 3, 0, 0, 0, 0, 60 },
        { "grove",    Vec3(-22.f, 1.8f, 17.f), Vec3(0.f, 4.6f, -6.f), 60, 10.f, 4, 0, 0, 0, 0, 60 },
        { "crown",    Vec3(3.6f, 1.7f, 5.6f), Vec3(-.4f, 5.6f, 0.f), 34, 15.f, 3, 0, 0, 0, 0, 60 },
    };
    if (!city.empty()) { shots.push_back({ "city", Vec3(0, 1.8f, -34.f), Vec3(0, 4.0f, -66.f), 60, 15.f, 4, 0, 0, 2, 0, 60 }); shots.push_back({ "city2", Vec3(-17.f, 1.8f, -50.f), Vec3(4.f, 4.0f, -74.f), 60, 10.f, 4, 0, 0, 2, 0, 60 }); }
    GpuTimer gt; gt.init(gfx.device(), gfx.context());
    float time = 10; const float dt = 1 / 60.f; bool first = true;
    for (const Shot& s : shots) {
        if (!only.empty() && only.find(s.name) == std::string::npos) continue;
        if (!only.empty()) { bool hit = false; size_t p = 0; std::string o = only + ","; while (p < o.size()) { size_t q = o.find(',', p); if (o.substr(p, q - p) == s.name) hit = true; p = q + 1; } if (!hit) continue; }
        Vegetation& v = veg[s.scene]; WindParams wp; wp.speed = s.wind; wp.directionDeg = 60; wp.gustiness = .5f; wp.turbulence = .3f; wind.forceParams(wp);
        for (int k = 0; k < 240; ++k) { wind.update(dt, s.eye); v.update(dt, wind, s.eye); }
        gt.reset(); double cpu = 0; int cpuN = 0; int frames = bench ? 260 : s.frames + (first ? 60 : 0); first = false;
        for (int f = 0; f < frames; ++f) {
            if (!win.pumpMessages()) return 0; win.beginFrame(); time += dt; wind.update(dt, s.eye); v.update(dt, wind, s.eye);
            float asp = (float)W / H; Mat4 V = matLookAtLH(s.eye, s.at, Vec3(0, 1, 0)), PJ = matPerspectiveLH(s.fov * DEG2RAD, asp, .1f, 600); Vec3 fw = normalize(s.at - s.eye), rg = normalize(cross(Vec3(0, 1, 0), fw)), up = cross(fw, rg);
            AtmosphereIn at; at.wetness = s.wet; at.snowCover = s.snow; at.fogStart = 60; at.fogEnd = 420; at.skyColor = lerp(at.skyColor, Vec3(.42f, .46f, .50f), s.overcast); at.sunColor = at.sunColor * (1 - .75f * s.overcast); LightingState L = evaluateLighting(s.hour, at); L.sunColor = L.sunColor * (float)atof(val("-sun ", "3.0").c_str()); L.shadowFar = 120;
            CascadeView cv; cv.camPos = s.eye; cv.camFwd = fw; cv.camRight = rg; cv.camUp = up; cv.tanHalfFovY = std::tan(s.fov * .5f * DEG2RAD); cv.aspect = asp; cv.nearZ = .25f; cv.farZ = L.shadowFar; cv.lightDir = L.lightDir; gfx.fitShadowCascades(cv);
            FrameConstants fc; fc.viewProj = V * PJ; fc.camPos[0] = s.eye.x; fc.camPos[1] = s.eye.y; fc.camPos[2] = s.eye.z; fc.camPos[3] = time; applyLightingTo(fc.lightDir, fc.lightColor, fc.sky, fc.fog, L); fc.camRight[0] = rg.x; fc.camRight[1] = rg.y; fc.camRight[2] = rg.z; fc.camRight[3] = cv.tanHalfFovY * asp; fc.camUp[0] = up.x; fc.camUp[1] = up.y; fc.camUp[2] = up.z; fc.camUp[3] = cv.tanHalfFovY; fc.camFwd[0] = fw.x; fc.camFwd[1] = fw.y; fc.camFwd[2] = fw.z;
            gfx.setFrameConstants(fc); WeatherConstants wc; wc.wet[0] = s.wet; wc.wet[1] = s.snow; Vec3 m = wind.mean(); wc.wind[0] = m.x; wc.wind[1] = m.y; wc.wind[2] = m.z; wc.wind[3] = wind.gust(); wc.atmos[1] = s.snow > 0 ? -4.f : 18.f; gfx.setWeatherConstants(wc); WaterConstants none; gfx.setWaterConstants(s.scene == 1 ? sea.constants() : none); gfx.clearLights();
            auto solids = [&](bool depth) { Material d = Materials::dirt(); gfx.setMaterial(d); gfx.setSurface(grass.valid() ? &grass : nullptr); gfx.drawStatic(ground, Mat4::identity(), Vec3(1, 1, 1), depth); if (s.scene == 0) { gfx.setSurface(paving.valid() ? &paving : nullptr); gfx.setMaterial(Materials::stone()); gfx.drawStatic(path, Mat4::identity(), Vec3(1, 1, 1), depth); } gfx.setSurface(nullptr); };
            auto blocks = [&](bool depth) { if (s.scene != 0) return; gfx.setMaterial(Materials::concrete()); gfx.setSurface(nullptr); gfx.drawStatic(box, matScale(Vec3(.42f, 1.80f, .30f)) * matTranslate(Vec3(-1.2f, .9f, 4.6f)), Vec3(.55f, .50f, .45f), depth); gfx.drawStatic(box, matScale(Vec3(90, 16, 8)) * matTranslate(Vec3(0, 8, -52)), Vec3(.52f, .40f, .34f), depth); };
            gt.beginFrame(); double c0 = nowMs(), c = 0; int q;
            for (int k = 0; k < kShadowCascades; ++k) { gfx.beginShadowPass(k); blocks(true); q = gt.begin(); c0 = nowMs(); v.draw(gfx, true, s.eye); c += nowMs() - c0; gt.end(q); }
            gfx.prepareSpotShadows(s.eye); gfx.beginDepthPrepass(); solids(true); blocks(true); q = gt.begin(); c0 = nowMs(); v.draw(gfx, true, s.eye); c += nowMs() - c0; gt.end(q); gfx.endDepthPrepass();
            gfx.beginScenePass(); gfx.drawSky(); solids(false); blocks(false); q = gt.begin(); c0 = nowMs(); v.draw(gfx, false, s.eye); c += nowMs() - c0; gt.end(q); gt.endFrame(f > 60); if (f > 60) { cpu += c; ++cpuN; } gfx.present(false, dt);
        }
        if (gt.cnt) { double n = gt.cnt, sh = (gt.sum[0] + gt.sum[1] + gt.sum[2] + gt.sum[3]) / n; fprintf(lg, "%-8s gpu ms: cascades %.2f+%.2f+%.2f+%.2f prepass %.2f scene %.2f = %.2f   cpu %.3f ms   draws %u inst %u tris %llu\n", s.name, gt.sum[0] / n, gt.sum[1] / n, gt.sum[2] / n, gt.sum[3] / n, gt.sum[4] / n, gt.sum[5] / n, sh + (gt.sum[4] + gt.sum[5]) / n, cpuN ? cpu / cpuN : 0, v.stats().draws, v.stats().instances, (unsigned long long)v.stats().triangles); fflush(lg); }
        if (!bench) { std::wstring nm = L"t_"; for (const char* c = s.name; *c; ++c) nm += (wchar_t)*c; nm += L".bmp"; gfx.saveScreenshot(nm.c_str()); }
    }
    fclose(lg); for (Vegetation& v : veg) v.releaseMeshes(); win.destroy(); return 0;
}
