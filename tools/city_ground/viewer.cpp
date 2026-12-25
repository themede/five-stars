// =============================================================================
//  viewer.cpp - the park, the lots and the beach through the engine's renderer.
//
//      ground_view [-only n] [-w 1920 -h 1080] [-out dir] [-bench] [-nograss]
//                  [-frames n] [-tex]
//
//  Everything the game would do is done here: the same city layout, roads, sea,
//  weather and clock, shadow passes, prepass, scene, post. The trees and the
//  houses are stand-ins; the soldier is the real one.
// =============================================================================
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "../../src/render/Renderer.h"
#include "../../src/render/MeshBuilder.h"
#include "../../src/render/Lighting.h"
#include "../../src/anim/Skeleton.h"
#include "../../src/game/Soldier.h"
#include "../../src/world/City.h"
#include "../../src/world/Ground.h"
#include "../../src/world/Roads.h"
#include "../../src/world/Sidewalks.h"
#include "../../src/world/Terrain.h"
#include "../../src/world/Water.h"
#include "../../src/world/Weather.h"
#ifdef WITH_GRASS
#include "../../src/world/Grass.h"
#endif
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

using namespace pm;

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcW(h, m, w, l); }

struct Timer {                       // GPU timestamps, a few frames behind
    static const int kRing = 5, kMarks = 12;
    ID3D11Query* dis[kRing] = {};
    ID3D11Query* ts[kRing][kMarks] = {};
    int frame = 0, used[kRing] = {};
    void init(ID3D11Device* d) {
        for (int i = 0; i < kRing; ++i) {
            D3D11_QUERY_DESC q = { D3D11_QUERY_TIMESTAMP_DISJOINT, 0 };
            d->CreateQuery(&q, &dis[i]);
            q.Query = D3D11_QUERY_TIMESTAMP;
            for (int k = 0; k < kMarks; ++k) d->CreateQuery(&q, &ts[i][k]);
        }
    }
    void begin(ID3D11DeviceContext* c) { c->Begin(dis[frame % kRing]); used[frame % kRing] = 0; }
    void mark(ID3D11DeviceContext* c) { const int f = frame % kRing; if (used[f] < kMarks) c->End(ts[f][used[f]++]); }
    // Returns the marks of an old frame in milliseconds from its first one.
    bool end(ID3D11DeviceContext* c, std::vector<double>& out) {
        c->End(dis[frame % kRing]);
        ++frame;
        if (frame < kRing) return false;
        const int f = frame % kRing;
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT d;
        while (c->GetData(dis[f], &d, sizeof(d), 0) == S_FALSE) Sleep(0);
        if (d.Disjoint) return false;
        std::vector<UINT64> t((size_t)used[f]);
        for (int k = 0; k < used[f]; ++k) while (c->GetData(ts[f][k], &t[(size_t)k], 8, 0) == S_FALSE) Sleep(0);
        out.clear();
        for (int k = 0; k < used[f]; ++k) out.push_back((double)(t[(size_t)k] - t[0]) * 1000.0 / (double)d.Frequency);
        return true;
    }
};

struct Shot {
    const char* name;
    Vec3  eye, at;
    float fov;
    float hour;
    float wet = 0, snow = 0, wind = 2.5f;
    int   soldier = 0;               // 1 = stands at `at` on the ground
    bool  faceSun = false;           // turn the view to the sun, keep the eye
    WeatherKind kind = WeatherKind::Clear;
};

static std::string narrow(const wchar_t* w) {
    char b[512];
    WideCharToMultiByte(CP_UTF8, 0, w, -1, b, 512, nullptr, nullptr);
    return b;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR cmd, int) {
    const std::string args = std::string(" ") + narrow(cmd);
    auto num = [&](const char* k, float d) {
        const size_t p = args.find(std::string(" ") + k + " ");
        return p == std::string::npos ? d : (float)atof(args.c_str() + p + strlen(k) + 2);
    };
    auto has = [&](const char* k) { return args.find(k) != std::string::npos; };
    std::string out = "shots";
    {
        const size_t p = args.find(" -out ");
        if (p != std::string::npos) { out = args.substr(p + 6); out = out.substr(0, out.find(' ')); }
    }
    const int W = (int)num("-w", 1920), H = (int)num("-h", 1080), only = (int)num("-only", -1), frames = (int)num("-frames", 80);
    const int to = (int)num("-to", -1);
    const float sunK = num("-sun", 1.0f), ev = num("-ev", 0.0f);
    const bool bench = has("-bench"), noGrass = has("-nograss");
    CreateDirectoryA(out.c_str(), nullptr);
    FILE* lg = nullptr;
    fopen_s(&lg, (out + "\\view.log").c_str(), "w");
    if (!lg) return 1;

    WNDCLASSW wc = {};
    wc.lpfnWndProc = wndProc; wc.hInstance = inst; wc.lpszClassName = L"GroundView";
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"GroundView", L"ground", WS_POPUP, 0, 0, W, H, nullptr, nullptr, inst, nullptr);
    Renderer gfx;
    if (!gfx.init(hwnd, W, H)) { fprintf(lg, "init: %s\n", gfx.lastError().c_str()); fclose(lg); return 1; }

    const std::string root = "C:\\projects\\person\\";
    Water water;
    water.init(0x5EA0FFu);
    { Shore sh; sh.normal = Vec3(0, 0, 1); sh.distance = 26.0f; water.setShore(sh); }
    water.createMeshes(gfx);
    City village;
    village.buildGreenwichVillage();
    RoadNet roads;
    village.installRoads(roads);
    roads.createMeshes(gfx);
    WalkNet walk;
    walk.build(roads);
    Ground ground;
    ground.setWater(&water); ground.setWalk(&walk); ground.setRoads(&roads);
    village.installLawns(ground);
    village.installPaths(ground);
    Weather weather;
    weather.init(0x5EED1234u, WeatherKind::Clear);
    weather.setAutoCycle(false);
    weather.setGroundHeightFn(&Water::groundHeight, &water);
    weather.setLandingHeightFn(&Water::precipitationHeight, &water);

    // ---- our own things ----------------------------------------------------
    CityTerrain terrain;
    terrain.setWater(&water);
    terrain.setGround(&ground);
    terrain.setPlaza(village.fountain());
    for (const CityBox& b : village.boxes()) terrain.addSolid(b.center, b.half, b.yaw);
    for (const CityPlant& p : village.plants())
        if (p.kind == CityPlantKind::Sapling) terrain.addTree(p.pos, 2.1f, 0.22f);
    terrain.bake();
    std::string err;
    const std::string texDir = has(" -tex") ? "C:\\projects\\person\\build_ground\\tex" : root + "assets\\city\\ground";
    if (!terrain.createGpu(gfx, texDir, err)) { fprintf(lg, "terrain: %s\n", err.c_str()); fclose(lg); return 1; }
    fprintf(lg, "terrain bake %.3f s, load %.3f s (shaders %.3f)\n", terrain.bakeSeconds(), terrain.loadSeconds(), terrain.shaderSeconds());
#ifdef WITH_GRASS
    GrassField grass;
    if (!grass.create(gfx, terrain, err)) { fprintf(lg, "grass: %s\n", err.c_str()); fclose(lg); return 1; }
    fprintf(lg, "grass build %.3f s, %d tiles, %d scatter\n", grass.buildSeconds(), grass.tileCount(), grass.scatterCount());
#endif
    fflush(lg);

    // ---- stand-ins ---------------------------------------------------------
    SimpleMeshData bd;
    MeshBuilder::buildBox(Vec3(0.5f, 0.5f, 0.5f), Vec3(1, 1, 1), bd);
    auto outward = [](SimpleMeshData& m) {            // buildBox used to be wound inside out
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const SimpleVertex &a = m.verts[m.idx[i]], &b = m.verts[m.idx[i + 1]], &c = m.verts[m.idx[i + 2]];
            if (dot(cross(b.pos - a.pos, c.pos - a.pos), a.nrm) < 0) std::swap(m.idx[i + 1], m.idx[i + 2]);
        }
    };
    outward(bd);
    GpuMesh box = gfx.createSimpleMesh(bd.verts, bd.idx);
    GpuMesh tree;
    {
        SimpleMeshData t;
        auto add = [&](const Vec3& c, const Vec3& h, const Quat& q, const Vec3& col) {
            SimpleMeshData b;
            MeshBuilder::buildBox(h, col, b);
            const uint32_t base = (uint32_t)t.verts.size();
            for (SimpleVertex v : b.verts) { v.pos = rotate(q, v.pos) + c; v.nrm = rotate(q, v.nrm); t.verts.push_back(v); }
            for (uint32_t i : b.idx) t.idx.push_back(base + i);
        };
        add(Vec3(0, 1.5f, 0), Vec3(0.13f, 1.5f, 0.13f), Quat(), Vec3(0.16f, 0.12f, 0.09f));
        uint32_t s = 7;
        auto rnd = [&] { s = s * 1664525u + 1013904223u; return (float)(s >> 8) / 16777216.0f; };
        for (int i = 0; i < 900; ++i) {
            const Vec3 d(rnd() * 2 - 1, rnd() * 2 - 1, rnd() * 2 - 1);
            if (length(d) > 1) continue;
            const Vec3 c = Vec3(d.x * 2.0f, 4.3f + d.y * 1.5f, d.z * 2.0f);
            add(c, Vec3(0.11f, 0.008f, 0.085f), Quat::rotY(rnd() * 6.28f) * Quat::rotX(rnd() * 2 - 1), Vec3(0.10f, 0.17f, 0.04f) * (0.7f + 0.6f * rnd()));
        }
        outward(t);
        tree = gfx.createSimpleMesh(t.verts, t.idx);
    }
    Soldier soldier;
    HumanRig rig;
    rig.build();
    std::vector<Mat4> bones;
    if (!soldier.load(gfx, root + "assets\\character\\soldier", err)) fprintf(lg, "soldier: %s\n", err.c_str());
    {
        Pose p;
        p.init(rig.skel);
        p.resetToBind(rig.skel);
        p.computeWorld(rig.skel);
        p.skinningMatrices(rig.skel, bones);
    }

    const std::vector<Shot> shots = {
        { "00_eye",        Vec3(13.0f, 1.70f, -46.5f), Vec3(3.0f, 0.5f, -58.0f), 62, 15.0f },
        { "01_close",      Vec3(11.6f, 0.95f, -52.2f), Vec3(10.9f, 0.0f, -53.0f), 45, 15.0f },
        { "02_backlit",    Vec3(12.5f, 0.75f, -49.0f), Vec3(0, 0, 0), 55, 17.15f, 0, 0, 3.0f, 0, true },
        { "03_far",        Vec3(22.0f, 2.30f, -88.0f), Vec3(-12.0f, 0.0f, -44.0f), 58, 14.0f },
        { "04_windy",      Vec3(13.0f, 1.10f, -46.5f), Vec3(7.0f, 0.2f, -51.5f), 58, 15.0f, 0, 0, 12.0f },
        { "05_wet",        Vec3(13.0f, 1.60f, -46.5f), Vec3(6.0f, 0.2f, -56.0f), 60, 15.0f, 0.85f, 0, 4.0f, 0, false, WeatherKind::Rain },
        { "06_snow",       Vec3(13.0f, 1.60f, -46.5f), Vec3(4.0f, 0.3f, -56.5f), 60, 13.0f, 0.0f, 0.55f, 4.0f, 0, false, WeatherKind::Overcast },
        { "07_player",     Vec3(16.2f, 2.05f, -50.6f), Vec3(13.0f, 1.0f, -54.0f), 60, 15.6f, 0, 0, 3.0f, 1 },
        { "08_plaza",      Vec3(5.6f, 1.60f, -73.5f), Vec3(0.5f, 0.0f, -66.0f), 62, 15.0f },
        { "09_lot",        Vec3(62.0f, 1.70f, -60.0f), Vec3(80.0f, 0.6f, -52.0f), 62, 15.0f },
        { "10_beach",      Vec3(-26.0f, 1.70f, 9.0f), Vec3(-12.0f, -0.4f, 26.0f), 62, 16.0f },
        { "11_edge",       Vec3(4.6f, 0.55f, -47.6f), Vec3(2.6f, 0.0f, -48.6f), 45, 15.5f },
        { "12_night",      Vec3(13.0f, 1.70f, -46.5f), Vec3(17.0f, 0.2f, -42.5f), 60, 22.5f },
        { "13_top",        Vec3(0.0f, 34.0f, -66.1f), Vec3(0.0f, 0.0f, -66.0f), 80, 13.0f },
        { "14_macro",      Vec3(10.6f, 0.16f, -51.0f), Vec3(10.0f, 0.03f, -51.6f), 40, 15.0f },
        { "15_fence",      Vec3(21.5f, 1.2f, -58.0f), Vec3(25.2f, 0.1f, -62.0f), 55, 15.0f },
        { "17_litter",     Vec3(21.6f, 0.75f, -61.4f), Vec3(22.9f, 0.0f, -62.6f), 48, 15.0f },
        { "18_weeds",      Vec3(21.0f, 0.60f, -45.5f), Vec3(23.6f, 0.05f, -47.0f), 50, 16.0f },
        { "19_shore",      Vec3(-20.0f, 1.10f, 21.5f), Vec3(-14.0f, -0.4f, 30.0f), 55, 16.0f },
        { "16_backlitfar", Vec3(20.0f, 1.8f, -80.0f), Vec3(0, 0, 0), 55, 17.3f, 0, 0, 3.0f, 0, true },
    };

    Timer tm;
    tm.init(gfx.device());
    const float step = 1.0f / 60.0f;
    float t = 20.0f;
    gfx.post().motionBlur = false;
    gfx.post().dof = false;
    gfx.post().grain = 0.0f;
    gfx.post().adaptUp = gfx.post().adaptDown = 12.0f;        // a still does not wait for the eye

    for (size_t si = 0; si < shots.size(); ++si) {
        if (only >= 0 && (to >= 0 ? ((int)si < only || (int)si > to) : (int)si != only)) continue;
        const Shot& s = shots[si];
        weather.forceKind(s.kind);
        WindParams wpm;
        wpm.speed = s.wind; wpm.directionDeg = 60.0f; wpm.gustiness = 0.35f; wpm.turbulence = 0.25f;
        weather.update(step, s.eye, Vec3(0, 0, 1));
        const WeatherOutput& wo = weather.out();
        AtmosphereIn at;
        at.skyColor = wo.skyColor; at.sunColor = wo.sunColor; at.ambient = wo.ambient; at.shadowStrength = wo.shadowStrength;
        at.fogStart = wo.fogStart; at.fogEnd = wo.fogEnd; at.wetness = s.wet; at.snowCover = s.snow;
        const LightingState lit = evaluateLighting(s.hour, at);
        Vec3 eye = s.eye, foc = s.at;
        if (s.faceSun) {
            const Vec3 d = normalize(Vec3(lit.lightDir.x, 0, lit.lightDir.z));
            foc = eye + d * 8.0f + Vec3(0, -0.55f, 0);
        }
        fprintf(lg, "%s  sun alt %.1f dir %.2f %.2f %.2f\n", s.name, lit.sunAltitudeDeg, lit.lightDir.x, lit.lightDir.y, lit.lightDir.z);
        std::vector<double> best(16, 1e9), sum(16, 0.0);
        int got = 0;
        double cpu = 0;
        const int nf = bench ? 400 : frames;
        for (int fr = 0; fr < nf; ++fr) {
            MSG m;
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
            t += step;
            Wind& wind = weather.windField();
            wind.forceParams(wpm);
            wind.update(step, eye);
            water.update(step, eye);
            const float asp = (float)W / (float)H;
            const Mat4 V = matLookAtLH(eye, foc, Vec3(0, 1, 0)), P = matPerspectiveLH(s.fov * DEG2RAD, asp, 0.1f, 500.0f);
            const Vec3 fw = normalize(foc - eye), rg = normalize(cross(Vec3(0, 1, 0), fw)), up = cross(fw, rg);
            CascadeView cv;
            cv.camPos = eye; cv.camFwd = fw; cv.camRight = rg; cv.camUp = up;
            cv.tanHalfFovY = std::tan(s.fov * 0.5f * DEG2RAD);
            cv.aspect = asp; cv.nearZ = 0.25f; cv.farZ = lit.shadowFar; cv.lightDir = lit.lightDir;
            gfx.fitShadowCascades(cv);
            FrameConstants fc;
            fc.viewProj = V * P;
            fc.camPos[0] = eye.x; fc.camPos[1] = eye.y; fc.camPos[2] = eye.z; fc.camPos[3] = t;
            fc.camRight[0] = rg.x; fc.camRight[1] = rg.y; fc.camRight[2] = rg.z; fc.camRight[3] = cv.tanHalfFovY * asp;
            fc.camUp[0] = up.x; fc.camUp[1] = up.y; fc.camUp[2] = up.z; fc.camUp[3] = cv.tanHalfFovY;
            fc.camFwd[0] = fw.x; fc.camFwd[1] = fw.y; fc.camFwd[2] = fw.z;
            weather.applyTo(fc);
            applyLightingTo(fc.lightDir, fc.lightColor, fc.sky, fc.fog, lit);
            for (int k = 0; k < 3; ++k) fc.lightColor[k] *= sunK;
            gfx.post().sceneEV = lit.exposureHint + (lit.lampDim > 0.5f ? 0.0f : ev);
            gfx.setFrameConstants(fc);
            WeatherConstants wc2 = weather.constants();
            wc2.wet[0] = s.wet; wc2.wet[1] = s.snow;
            wc2.wind[0] = wind.mean().x; wc2.wind[2] = wind.mean().z;
            wc2.atmos[2] = s.wet > 0.5f ? 0.7f : 0.0f;
            if (s.snow > 0) wc2.atmos[1] = -4.0f;
            gfx.setWeatherConstants(wc2);
            gfx.setWaterConstants(water.constants());
            gfx.clearLights();
            if (lit.lampDim > 0.001f)
                for (const CityLamp& L : village.lamps()) {
                    PunctualLight p;
                    p.position = L.pos; p.color = L.color; p.intensity = L.intensity * lit.lampDim; p.range = L.range;
                    p.direction = Vec3(0, -1, 0); p.outerDeg = L.outerDeg; p.innerDeg = L.outerDeg * 0.45f; p.castsShadow = true;
                    gfx.addLight(p);
                }
            const Vec3 stand(s.at.x, 0.0f, s.at.z);
            tm.begin(gfx.context());
            const auto c0 = std::chrono::steady_clock::now();
#ifdef WITH_GRASS
            if (s.soldier) {
                const GrassPusher ps[2] = { { stand + Vec3(-0.12f, 0, 0), 0.20f }, { stand + Vec3(0.12f, 0, 0.1f), 0.20f } };
                grass.setPushers(ps, 2);
            } else {
                grass.setPushers(nullptr, 0);
            }
            grass.update(step, wind, eye, fw, s.fov * DEG2RAD, asp);
#endif
            const auto c1 = std::chrono::steady_clock::now();
            auto solids = [&](bool depth) {
                for (const CityBox& b : village.boxes()) {
                    Material mt;
                    mt.roughness = 0.8f; mt.detail = Detail::Concrete; mt.detailStrength = 0.7f;
                    gfx.setMaterial(mt);
                    gfx.setSurface(nullptr);
                    gfx.drawStatic(box, matScale(b.half * 2.0f) * matFromQuatPos(Quat::rotY(b.yaw), b.center), b.tint, depth);
                }
                for (const CityPlant& p : village.plants())
                    if (p.kind == CityPlantKind::Sapling) {
                        Material mt;
                        mt.roughness = 0.75f;
                        gfx.setMaterial(mt);
                        gfx.drawStatic(tree, matFromQuatPos(Quat::rotY(p.yaw), p.pos), Vec3(1, 1, 1), depth);
                    }
                if (s.soldier && soldier.valid()) {
                    std::vector<Mat4> b2 = bones;
                    const Mat4 place = matFromQuatPos(Quat::rotY(0.9f), stand);
                    for (Mat4& q : b2) q = q * place;
                    gfx.setBones(b2.data(), (int)b2.size());
                    soldier.drawBody(gfx, length(eye - stand), depth);
                }
            };
            double cpuDraw = 0;
            auto timed = [&](auto fn) {
                const auto a = std::chrono::steady_clock::now();
                fn();
                cpuDraw += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
            };
            for (int c = 0; c < kShadowCascades; ++c) {
                gfx.beginShadowPass(c);
                solids(true);
#ifdef WITH_GRASS
                if (!noGrass) timed([&] { grass.drawShadow(gfx, c); });
#endif
            }
            const int spots = gfx.prepareSpotShadows(eye);
            for (int q = 0; q < spots; ++q) { gfx.beginSpotShadowPass(q); solids(true); }
            gfx.beginDepthPrepass();
            solids(true);
            roads.draw(gfx, true);
            tm.mark(gfx.context());                                   // 0
            timed([&] { terrain.draw(gfx, true); });
            tm.mark(gfx.context());                                   // 1
#ifdef WITH_GRASS
            if (!noGrass) timed([&] { grass.draw(gfx, true); });
#endif
            tm.mark(gfx.context());                                   // 2
            gfx.endDepthPrepass();
            gfx.beginScenePass();
            gfx.drawSky();
            solids(false);
            gfx.setSurface(nullptr);
            roads.draw(gfx, false);
            tm.mark(gfx.context());                                   // 3
            timed([&] { terrain.draw(gfx, false); });
            tm.mark(gfx.context());                                   // 4
#ifdef WITH_GRASS
            if (!noGrass) timed([&] { grass.draw(gfx, false); });
#endif
            tm.mark(gfx.context());                                   // 5
            if (lit.lampDim > 0.001f)
                for (const CityLamp& L : village.lamps()) {
                    Material mt;
                    mt.roughness = 0.35f; mt.emissive = L.fixture * lit.lampDim;
                    gfx.setMaterial(mt);
                    gfx.drawStatic(box, matScale(Vec3(0.3f, 0.2f, 0.3f)) * matTranslate(L.pos), L.color, false);
                }
            water.renderSurface(gfx, eye);
            water.render(gfx);
            gfx.lineClear();
            gfx.present(false, step);
            std::vector<double> ms;
            if (tm.end(gfx.context(), ms) && fr > 30 && ms.size() >= 6) {
                const double v[4] = { ms[1] - ms[0], ms[2] - ms[1], ms[4] - ms[3], ms[5] - ms[4] };
                for (int k = 0; k < 4; ++k) { best[(size_t)k] = std::min(best[(size_t)k], v[k]); sum[(size_t)k] += v[k]; }
                cpu += std::chrono::duration<double, std::milli>(c1 - c0).count() + cpuDraw;
                ++got;
            }
        }
        if (got) fprintf(lg, "   GPU ms (min / avg): terrain pre %.3f/%.3f  grass pre %.3f/%.3f  terrain %.3f/%.3f  grass %.3f/%.3f   CPU %.3f\n",
                         best[0], sum[0] / got, best[1], sum[1] / got, best[2], sum[2] / got, best[3], sum[3] / got, cpu / got);
#ifdef WITH_GRASS
        fprintf(lg, "   blades %d, scatter drawn %d\n", grass.lastBlades(), grass.lastScatter());
#endif
        fflush(lg);
        std::wstring nm;
        for (char c : out + "\\" + s.name + ".bmp") nm += (wchar_t)c;
        gfx.saveScreenshot(nm.c_str());
    }
    fprintf(lg, "done\n");
    fclose(lg);
    return 0;
}
