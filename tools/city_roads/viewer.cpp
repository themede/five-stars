// =============================================================================
//  viewer.cpp - the street through the engine's own renderer, and nothing else.
//
//    roads_view.exe [-only name] [-size W H] [-frames N] [-bench] [-flat]
//
//  Builds the same graph City::installRoads builds, draws it with a plain ground
//  and a few plain blocks for context, and writes one BMP per shot. Links only
//  src/render, the road module and the soldier (for scale and as the bar).
// =============================================================================
#include "../../src/core/Window.h"
#include "../../src/render/Renderer.h"
#include "../../src/render/MeshBuilder.h"
#include "../../src/render/Lighting.h"
#include "../../src/world/Roads.h"
#include "../../src/world/RoadsVisual.h"
#include "../../src/game/Soldier.h"
#include "../../src/game/Physique.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <chrono>

using namespace pm;

static void village(RoadNet& net) {
    net.clear();
    const float xs[4] = { -112, -36, 36, 112 }, zs[3] = { -164, -100, -28 };
    int id[4][3];
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 3; ++j) id[i][j] = net.addNode(Vec3(xs[i], 0, zs[j]));
    const int lagB = net.addNode(Vec3(0, 0, -164)), lag4 = net.addNode(Vec3(0, 0, -100));
    auto ave = [&](int a, int b) { net.addLink(a, b, 2, 2, 3.5f, 15.0f); };
    auto st  = [&](int a, int b) { net.addLink(a, b, 1, 1, 3.5f, 11.0f); };
    ave(id[0][0], id[0][1]); ave(id[0][1], id[0][2]); st(id[1][0], id[1][1]); st(id[1][1], id[1][2]); st(id[2][0], id[2][1]); st(id[2][1], id[2][2]);
    ave(id[3][0], id[3][1]); ave(id[3][1], id[3][2]); st(lagB, lag4);
    st(id[0][0], id[1][0]); st(id[1][0], lagB); st(lagB, id[2][0]); st(id[2][0], id[3][0]); st(id[0][1], id[1][1]); st(id[1][1], lag4); st(lag4, id[2][1]); st(id[2][1], id[3][1]);
    st(id[0][2], id[1][2]); st(id[1][2], id[2][2]); st(id[2][2], id[3][2]); ave(id[0][0], id[1][1]);
    net.finish(0x5A9E0u);
}

struct Shot { const char* name; Vec3 eye, at; float fov; float hour; float wet, rain; int soldier; Vec3 sp; float syaw; };

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR cmd, int) {
    char args[2048]; WideCharToMultiByte(CP_UTF8, 0, cmd, -1, args, 2048, nullptr, nullptr);
    std::string a = args, only; int W = 1600, H = 900, frames = 70; bool bench = a.find("-bench") != std::string::npos;
    { size_t p = a.find("-only "); if (p != std::string::npos) { only = a.substr(p + 6); only = only.substr(0, only.find(' ')); } }
    { size_t p = a.find("-size "); if (p != std::string::npos) sscanf_s(a.c_str() + p + 6, "%d %d", &W, &H); }
    { size_t p = a.find("-frames "); if (p != std::string::npos) frames = atoi(a.c_str() + p + 8); }
    FILE* lg = nullptr; fopen_s(&lg, "view.log", "w"); if (!lg) return 1;

    Window win; if (!win.create(L"roads", W, H)) return 1;
    win.setClickToCapture(false);
    Renderer gfx; if (!gfx.init(win.hwnd(), win.width(), win.height())) { fprintf(lg, "init: %s\n", gfx.lastError().c_str()); fclose(lg); return 1; }
    fprintf(lg, "window %dx%d\n", win.width(), win.height());

    RoadNet net; village(net); net.setPaving(Vec3(0, 0, -66), 2);
    net.setAssetRoot("C:\\projects\\person\\assets");
    auto t0 = std::chrono::steady_clock::now();
    net.createMeshes(gfx);
    fprintf(lg, "createMeshes %.0f ms  error '%s'\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(), net.visualError().c_str());
    if (const RoadsVisual* v = net.visual()) { const RoadsVisual::Stats& s = v->stats(); fprintf(lg, "layout %.0f ms decode %.0f encode %.0f shaders %.0f  %.1f MB vram  %d verts %d tris %d decals\n", s.layoutMs, s.decodeMs, s.encodeMs, s.shaderMs, s.textureMB, s.verts, s.tris, s.decals); }
    fflush(lg);

    SimpleMeshData gd; MeshBuilder::buildGround(190.0f, 190, Vec3(.20f, .17f, .13f), gd); GpuMesh ground = gfx.createSimpleMesh(gd.verts, gd.idx);
    SimpleMeshData bd; MeshBuilder::buildBox(Vec3(.5f, .5f, .5f), Vec3(1, 1, 1), bd); GpuMesh box = gfx.createSimpleMesh(bd.verts, bd.idx);
    struct Blk { Vec3 c, h, t; }; std::vector<Blk> blocks;
    {   // plain blocks behind every sidewalk: something to throw a shadow and be reflected
        const float cx[3] = { -74, 0, 74 }, cz[2] = { -132, -64 };
        for (int i = 0; i < 3; ++i) for (int j = 0; j < 2; ++j) { if (i == 1 && j == 1) continue; const float hx = (i == 1) ? 10.0f : 25.0f, hz = (j == 0) ? 19.0f : 23.0f;
            if (i == 0 && j == 0) continue;
            for (int k = 0; k < 4; ++k) { float w = hz * 2 / 4; for (int s : { -1, 1 }) blocks.push_back({ Vec3(cx[i] + s * (hx - 5), 7.0f + (float)((k * 7 + i * 3 + j + s) % 4) * 1.3f, cz[j] - hz + w * (k + .5f)), Vec3(5, 7.0f + (float)((k * 7 + i * 3 + j + s) % 4) * 1.3f, w * .5f - .02f), Vec3(.30f + .06f * (k & 1), .20f + .04f * (k & 1), .16f) }); } }
        for (int k = 0; k < 16; ++k) blocks.push_back({ Vec3(-112.0f + k * 15.0f, 8.0f + (k % 3) * 1.5f, -14.0f), Vec3(7.4f, 8.0f + (k % 3) * 1.5f, 5.0f), Vec3(.34f, .25f - .02f * (k % 3), .19f) });
        for (int k = 0; k < 16; ++k) blocks.push_back({ Vec3(-112.0f + k * 15.0f, 7.0f + (k % 4) * 1.5f, -178.0f), Vec3(7.4f, 7.0f + (k % 4) * 1.5f, 5.0f), Vec3(.30f, .24f, .20f + .02f * (k % 3)) });
    }
    HumanRig rig; rig.build(); Soldier soldier; { std::string e; if (!soldier.load(gfx, "C:\\projects\\person\\assets\\character\\soldier", e)) fprintf(lg, "%s\n", e.c_str()); }
    std::vector<Mat4> bones(kHumanSkinBoneCount, Mat4::identity());

    gfx.post().motionBlur = false; gfx.post().dof = false; gfx.post().grain = 0;
    const float day = 15.0f, night = 21.5f;
    std::vector<Shot> shots = {
        { "01_driver",      Vec3(-34.2f, 1.25f, -62), Vec3(-34.6f, 1.0f, -100), 62, day, 0, 0, 0 },
        { "02_avenue",      Vec3(-110.2f, 1.35f, -66), Vec3(-110.6f, 0.8f, -100), 62, day, 0, 0, 0 },
        { "03_ped",         Vec3(-30.8f, 1.68f, -90), Vec3(-38, 0.2f, -102), 62, day, 0, 0, 0 },
        { "04_soldier",     Vec3(-33.6f, 1.45f, -93.2f), Vec3(-31.2f, 0.75f, -96.2f), 52, day, 0, 0, 1, Vec3(-31.2f, 0.012f, -96.2f), 0.6f },
        { "05_close_asph",  Vec3(-34.0f, 0.95f, -80), Vec3(-34.2f, 0.0f, -80.9f), 50, day, 0, 0, 0 },
        { "06_close_kerb",  Vec3(-33.6f, 0.62f, -72), Vec3(-32.3f, 0.0f, -71.2f), 50, day, 0, 0, 0 },
        { "07_close_walk",  Vec3(-30.6f, 1.10f, -74), Vec3(-30.1f, 0.0f, -74.9f), 50, day, 0, 0, 0 },
        { "08_wet_driver",  Vec3(-34.2f, 1.25f, -62), Vec3(-34.6f, 1.0f, -100), 62, day, 1, 0.7f, 0 },
        { "09_wet_ped",     Vec3(-30.8f, 1.68f, -90), Vec3(-38, 0.2f, -102), 62, day, 0.75f, 0, 0 },
        { "10_wet_close",   Vec3(-33.6f, 0.62f, -72), Vec3(-32.3f, 0.0f, -71.2f), 50, day, 0.8f, 0, 0 },
        { "11_night",       Vec3(-34.2f, 1.45f, -78), Vec3(-35.6f, 0.9f, -106), 62, night, 0, 0, 0 },
        { "12_night_wet",   Vec3(-34.2f, 1.45f, -78), Vec3(-35.6f, 0.9f, -106), 62, night, 0.9f, 0.5f, 0 },
        { "13_high60",      Vec3(-70, 60, -150), Vec3(-40, 0, -100), 55, day, 0, 0, 0 },
        { "14_park",        Vec3(-28.6f, 1.65f, -40), Vec3(-30.4f, 0.2f, -52), 60, day, 0, 0, 0 },
        { "15_crosswalk",   Vec3(-112.5f, 1.5f, -88.5f), Vec3(-113, 0, -97), 58, day, 0, 0, 0 },
        { "16_manhole",     Vec3(0, 1.1f, 0), Vec3(0, 0, 0), 45, day, 0, 0, 0 },
        { "17_drain",       Vec3(0, 0.9f, 0), Vec3(0, 0, 0), 50, day, 0, 0, 0 },
        { "18_low_sun",     Vec3(-34.2f, 1.1f, -44), Vec3(-34.9f, 0.6f, -90), 62, 17.3f, 0, 0, 0 },
        { "19_signals",     Vec3(-34.3f, 1.9f, -86), Vec3(-36.5f, 3.2f, -104), 60, day, 0, 0, 0 },
        { "20_signals_close", Vec3(-34.0f, 2.6f, -99.0f), Vec3(-31.5f, 3.0f, -104.8f), 40, day, 0, 0, 0 },
        { "21_top",         Vec3(-36, 34, -100.1f), Vec3(-36, 0, -100), 55, day, 0, 0, 0 },
        { "22_hatch",       Vec3(0, 1.7f, 0), Vec3(0, 0, 0), 50, day, 0, 0, 0 },
        { "23_ramp",        Vec3(-34.3f, 1.2f, -94.6f), Vec3(-32.2f, 0.0f, -96.4f), 55, day, 0, 0, 0 },
    };
    if (const RoadsVisual* v = net.visual()) {       // aim the close ups at something real
        for (Shot& s : shots) {
            const int want = std::string(s.name) == "16_manhole" ? (int)RoadMark::Cover : (std::string(s.name) == "17_drain" || std::string(s.name) == "22_hatch") ? (int)RoadMark::Plate : -1;
            if (want < 0) continue;
            for (const RoadDecal& d : v->layout().decals) {
                if ((int)(d.kind & 255u) != want) continue;
                if (std::string(s.name) == "17_drain" && d.p[0] != 12.0f) continue;
                if (std::string(s.name) == "22_hatch" && d.p[0] != 13.0f) continue;
                if (std::fabs(d.x + 36) > 12 || std::fabs(d.z + 70) > 26) continue;
                s.at = Vec3(d.x, 0, d.z); s.eye = s.at + Vec3(0.55f, s.eye.y, 0.75f); if (want == (int)RoadMark::Plate) s.eye = s.at + Vec3(d.dz * 1.3f, s.eye.y, -d.dx * 1.3f) * (d.x > -36 ? 1.0f : 1.0f); if (d.p[0] == 12.0f) s.eye = s.at + Vec3((d.x > -36 ? -1.5f : 1.5f), 0.9f, 0.7f);
                break;
            }
        }
    }

    // GPU timers for -bench
    ID3D11Query* qd = nullptr; ID3D11Query* qa = nullptr; ID3D11Query* qb = nullptr;
    { D3D11_QUERY_DESC q = {}; q.Query = D3D11_QUERY_TIMESTAMP_DISJOINT; gfx.device()->CreateQuery(&q, &qd); q.Query = D3D11_QUERY_TIMESTAMP; gfx.device()->CreateQuery(&q, &qa); gfx.device()->CreateQuery(&q, &qb); }

    float t = 0; const float step = 1 / 60.f;
    for (size_t si = 0; si < shots.size(); ++si) {
        const Shot& s = shots[si];
        if (!only.empty() && std::string(s.name).find(only) == std::string::npos) continue;
        double gpuScene = 0, gpuPre = 0, cpu = 0; int cnt = 0;
        for (int f = 0; f < frames; ++f) {
            if (!win.pumpMessages()) return 0;
            win.beginFrame(); t += step; net.updateSignals(step);
            AtmosphereIn at; at.wetness = s.wet; at.fogStart = 60; at.fogEnd = 420;
            if (s.wet > 0.5f) { at.skyColor = Vec3(.42f, .47f, .54f); at.sunColor = Vec3(.50f, .50f, .50f); at.shadowStrength = .45f; }
            LightingState lit = evaluateLighting(s.hour, at);
            const float asp = (float)win.width() / (float)win.height();
            const Vec3 fw = normalize(s.at - s.eye), upRef = std::fabs(fw.y) > .985f ? Vec3(0, 0, 1) : Vec3(0, 1, 0), rg = normalize(cross(upRef, fw)), up = cross(fw, rg);
            Mat4 V = matLookAtLH(s.eye, s.eye + fw, upRef), P = matPerspectiveLH(s.fov * DEG2RAD, asp, 0.1f, 400.0f);
            CascadeView cv; cv.camPos = s.eye; cv.camFwd = fw; cv.camRight = rg; cv.camUp = up; cv.tanHalfFovY = std::tan(s.fov * .5f * DEG2RAD); cv.aspect = asp; cv.nearZ = .25f; cv.farZ = lit.shadowFar; cv.lightDir = lit.lightDir; gfx.fitShadowCascades(cv);
            FrameConstants fc; fc.viewProj = V * P; fc.camPos[0] = s.eye.x; fc.camPos[1] = s.eye.y; fc.camPos[2] = s.eye.z; fc.camPos[3] = t;
            fc.camRight[0] = rg.x; fc.camRight[1] = rg.y; fc.camRight[2] = rg.z; fc.camRight[3] = cv.tanHalfFovY * asp; fc.camUp[0] = up.x; fc.camUp[1] = up.y; fc.camUp[2] = up.z; fc.camUp[3] = cv.tanHalfFovY; fc.camFwd[0] = fw.x; fc.camFwd[1] = fw.y; fc.camFwd[2] = fw.z;
            applyLightingTo(fc.lightDir, fc.lightColor, fc.sky, fc.fog, lit);
            gfx.post().sceneEV = lit.exposureHint; gfx.post().focusDist = length(s.at - s.eye);
            gfx.clearLights();
            if (lit.lampDim > .001f) {
                const float lx[8] = { -31.4f, -31.4f, -40.6f, -31.4f, -40.6f, -31.4f, -24, -48 }, lz[8] = { -70, -86, -78, -105.5f, -94.5f, -54, -95.4f, -104.6f };
                for (int i = 0; i < 8; ++i) { PunctualLight L; L.position = Vec3(lx[i], 4.6f, lz[i]); L.color = (i & 1) ? Vec3(.62f, .76f, 1.f) : Vec3(1, .78f, .52f); L.intensity = 160 * lit.lampDim; L.range = 16; L.direction = Vec3(0, -1, 0); L.outerDeg = 54; L.innerDeg = 24; L.castsShadow = true; gfx.addLight(L); }
                for (float sx : { -.65f, .65f }) { PunctualLight L; L.position = s.eye + Vec3(sx, -.7f, 0); L.color = Vec3(1, .95f, .85f); L.intensity = 520; L.range = 45; L.direction = normalize(fw + Vec3(0, -.10f, 0)); L.outerDeg = 26; L.innerDeg = 8; gfx.addLight(L); }
            }
            WeatherConstants wc; wc.wet[0] = s.wet; wc.atmos[2] = s.rain; wc.wet[3] = s.rain;
            gfx.setFrameConstants(fc); gfx.setWeatherConstants(wc);
            if (s.soldier) gfx.setBones(bones.data(), (int)bones.size());
            auto things = [&](bool sh) {
                Material m; m.roughness = .85f; gfx.setMaterial(m); gfx.setSurface(nullptr);
                for (const Blk& b : blocks) gfx.drawStatic(box, matScale(b.h * 2.0f) * matTranslate(b.c), b.t, sh);
                if (s.soldier && soldier.valid()) {
                    std::vector<Mat4> pal(bones.size(), matFromQuatPos(Quat::rotY(s.syaw), s.sp)); gfx.setBones(pal.data(), (int)pal.size()); soldier.drawBody(gfx, 1.0f, sh);
                }
            };
            auto tick = [&](auto fn) -> double {
                gfx.context()->Begin(qd); gfx.context()->End(qa); fn(); gfx.context()->End(qb); gfx.context()->End(qd);
                D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj; while (gfx.context()->GetData(qd, &dj, sizeof(dj), 0) == S_FALSE) Sleep(0);
                UINT64 x = 0, y = 0; while (gfx.context()->GetData(qa, &x, 8, 0) == S_FALSE) {} while (gfx.context()->GetData(qb, &y, 8, 0) == S_FALSE) {}
                return dj.Disjoint ? -1 : (double)(y - x) * 1000.0 / (double)dj.Frequency;
            };
            for (int c = 0; c < kShadowCascades; ++c) { gfx.beginShadowPass(c); things(true); net.drawSignals(gfx, true); }
            const int ss = gfx.prepareSpotShadows(s.eye); for (int i = 0; i < ss; ++i) { gfx.beginSpotShadowPass(i); things(true); net.drawSignals(gfx, true); }
            gfx.beginDepthPrepass();
            { Material m; m.roughness = .95f; gfx.setMaterial(m); gfx.setSurface(nullptr); gfx.drawGround(ground); }
            auto c0 = std::chrono::steady_clock::now();
            if (bench && f > 10) gpuPre += tick([&] { net.draw(gfx, true); net.drawSignals(gfx, true); }); else { net.draw(gfx, true); net.drawSignals(gfx, true); }
            things(true); gfx.endDepthPrepass();
            gfx.beginScenePass(); gfx.drawSky();
            { Material m; m.roughness = .95f; gfx.setMaterial(m); gfx.setSurface(nullptr); gfx.drawStatic(ground, Mat4::identity(), Vec3(1, 1, 1), false); }
            if (bench && f > 10) { gpuScene += tick([&] { net.draw(gfx, false); net.drawSignals(gfx, false); }); ++cnt; }
            else { auto a0 = std::chrono::steady_clock::now(); net.draw(gfx, false); net.drawSignals(gfx, false); cpu = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a0).count(); }
            (void)c0;
            things(false);
            gfx.present(false, step);
        }
        std::wstring nm; for (const char* c = s.name; *c; ++c) nm += (wchar_t)*c; nm += L".bmp"; gfx.saveScreenshot(nm.c_str());
        if (bench && cnt) fprintf(lg, "%-16s prepass %.3f ms  scene %.3f ms gpu   cpu %.3f ms\n", s.name, gpuPre / cnt, gpuScene / cnt, cpu); else fprintf(lg, "%s\n", s.name);
        fflush(lg);
    }
    net.releaseMeshes();
    fclose(lg); win.destroy(); return 0;
}
