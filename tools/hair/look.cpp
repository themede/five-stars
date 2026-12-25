// look.cpp - strand hair on one of our people, through the game's own renderer.
//   tools\hair\hair.bat look <what> [-hair f] [-body dir] [-out dir] [-share .5] [-bald] [-size w h] [-vkvalidate]
//   what: still    front, three quarter, side, back, close, against the light, by a lamp
//         turn     the head turned quickly from side to side      a strip, and -film every frame
//         run      a run that starts and stops                    ''
//         wind     a gusty wind from the side, 9 m/s              ''
//         check    the guides on the card against the same motion on the processor
//         time     milliseconds with the hair and without it, at 1920 x 1080; set PM_FULL_LOAD=1
//   -body: a folder with anatomy_skin.mesh, tex_anatomy_skin and tex_anatomy_skin_head
//   (forge_anatomy_skin -export --set female=1 --set map=4). docs/anatomy/HAIR.md, section 6.
#include "../../forge/core/image.h"
#include "../../src/anim/Locomotion.h"
#include "../../src/core/Window.h"
#include "../../src/anim/Hands.h"
#include "../../src/hair/HairKernel.h"
#include "../../src/render/Lighting.h"
#include "../../src/render/MeshBuilder.h"
#include "../../src/render/StrandHair.h"
#include <cstdio>
#include <cstring>
#include <functional>
using namespace pm;

struct Cam { float yaw = 0, pitch = .03f, dist = 1.15f, fov = 24; Vec3 off = Vec3(0, .015f, 0); };
enum Light { Day, Against, Lamp };

// The mesh forge wrote, posed on the processor and drawn with its own maps as the forge
// draws it: the game's skin shader still moves and shades a face for the old head.
struct Person {
    std::vector<SkinVertex> v[2]; std::vector<uint32_t> ix[2]; SimpleMeshData posed[2]; GpuMesh mesh[2]; SurfaceTexture maps[2];
    bool load(Renderer& gfx, const std::string& dir, std::string& err) {
        FILE* f = nullptr; const std::string path = dir + "/anatomy_skin.mesh"; if (fopen_s(&f, path.c_str(), "rb") || !f) { err = path + " is missing"; return false; }
        uint32_t h[4], n[2]; bool ok = fread(h, 4, 4, f) == 4 && h[2] == sizeof(SkinVertex);
        for (int p = 0; p < 2 && ok; ++p) { ok = fread(n, 4, 2, f) == 2 && n[0] < 2000000 && n[1] < 12000000; if (!ok) break; v[p].resize(n[0]); ix[p].resize(n[1]); ok = fread(v[p].data(), sizeof(SkinVertex), n[0], f) == n[0] && fread(ix[p].data(), 4, n[1], f) == n[1]; for (uint32_t i : ix[p]) ok = ok && i < n[0]; }
        fclose(f); if (!ok) { err = path + " is damaged or of another build"; return false; }
        for (int p = 0; p < 2; ++p) { SurfaceMaps m; if (!findSurfaceMaps(dir + (p ? "/tex_anatomy_skin_head" : "/tex_anatomy_skin"), m, err)) return false; m.tilesPerMetre = -1; if (!maps[p].load(gfx.device(), gfx.device(), m, err)) return false;
            posed[p].idx = ix[p];      // the body is tinted: a dark shirt
            for (const SkinVertex& s : v[p]) { SimpleVertex q; q.pos = s.pos; q.nrm = s.nrm; q.col = p ? Vec3(1,1,1) : Vec3(.16f,.21f,.30f); q.uv[0] = s.uv[0]; q.uv[1] = s.uv[1]; for (int k = 0; k < 4; ++k) q.tan[k] = s.tan[k]; posed[p].verts.push_back(q); } }
        return true;
    }
    void pose(Renderer& gfx, const std::vector<Mat4>& b) {
        for (int p = 0; p < 2; ++p) { for (size_t i = 0; i < v[p].size(); ++i) { const SkinVertex& s = v[p][i]; Vec3 at, n, t; const Vec3 t0((float)s.tan[0], (float)s.tan[1], (float)s.tan[2]);
                for (int k = 0; k < 4; ++k) if (s.weight[k]) { const Mat4& m = b[(size_t)rigBone(s.bone[k])]; const float w = s.weight[k]/255.f; at = at + transformPoint(m, s.pos)*w; auto dir = [&](const Vec3& d) { return Vec3(d.x*m.m[0][0] + d.y*m.m[1][0] + d.z*m.m[2][0], d.x*m.m[0][1] + d.y*m.m[1][1] + d.z*m.m[2][1], d.x*m.m[0][2] + d.y*m.m[1][2] + d.z*m.m[2][2]); }; n = n + dir(s.nrm)*w; t = t + dir(t0)*w; }
                SimpleVertex& q = posed[p].verts[i]; q.pos = at; q.nrm = normalizeSafe(n, Vec3(0,1,0)); t = normalizeSafe(t, Vec3(1,0,0)); q.tan[0] = (int8_t)(t.x*127); q.tan[1] = (int8_t)(t.y*127); q.tan[2] = (int8_t)(t.z*127); }
            gfx.updateDynamicMesh(mesh[p], posed[p].verts, posed[p].idx); } }
    void draw(Renderer& gfx, bool depth) { Material m; m.roughness = .8f; gfx.setMaterial(m); for (int p = 0; p < 2; ++p) { gfx.setSurface(p ? &maps[p] : nullptr); gfx.drawStatic(mesh[p], Mat4::identity(), Vec3(1,1,1), depth); } gfx.setSurface(nullptr); }
    void release() { for (int p = 0; p < 2; ++p) { mesh[p].release(); maps[p].release(); } }
};

struct Stage {
    Window win; Renderer gfx; StrandHairKit kit; StrandHair hair; Person body; GpuMesh ground; HumanRig rig; Character who; Locomotion loco; Pose pose; std::vector<Mat4> bones;
    bool bald = false; float share = 1, clock = 0, gust = 0; Vec3 wind; Light light = Day; float headYaw = 0, headPitch = 0; bool jump = true;
    Vec3 dir; int gait = 1;

    bool open(int w, int h, const std::string& bodyDir, const std::string& hairFile, std::string& err) {
        if (!win.create(L"hair", w, h)) { err = "no window"; return false; } win.setClickToCapture(false);
        if (!gfx.init(win.hwnd(), win.width(), win.height())) { err = "renderer: " + gfx.lastError(); return false; }
        PostSettings& p = gfx.post(); p.motionBlur = false; p.dof = false; p.grain = 0; p.autoExposure = true; p.exposureComp = .30f; p.contrast = 1; p.saturation = 1; gfx.ao().radius = .25f; gfx.ao().intensity = 1.2f; gfx.ao().contactLen = .06f;
        if (!body.load(gfx, bodyDir, err)) return false;
        HairAsset a; if (!a.load(hairFile, err) || !kit.init(gfx, err) || !hair.load(gfx, a, err)) return false;
        SimpleMeshData g; for (int k = 0; k < 4; ++k) { SimpleVertex v; v.pos = Vec3(k & 1 ? 60.f : -60.f, 0, k & 2 ? 60.f : -60.f); v.nrm = Vec3(0,1,0); v.col = Vec3(.36f,.36f,.37f); v.uv[0] = v.pos.x; v.uv[1] = v.pos.z; g.verts.push_back(v); } g.idx = {0,2,1,1,2,3}; ground = gfx.createSimpleMesh(g.verts, g.idx);
        rig.build(); start(); return true;
    }
    void close() { hair.release(); kit.shutdown(); body.release(); ground.release(); gfx.shutdown(); win.destroy(); }
    void start(Vec3 at = Vec3()) { pose.init(rig.skel); who.init(at, 0); loco.init(&rig); loco.reset(who.state()); headYaw = headPitch = 0; dir = Vec3(); jump = true; wind = Vec3(); gust = 0; gfx.postfx().resetHistory(); }
    Vec3 head() const { return pose.worldPos[(size_t)rig.head]; }
    void move(float dt) {
        who.update(dir, gait, dt); loco.update(who.state(), dt, pose);
        if (headYaw != 0 || headPitch != 0) {        // the neck takes a third of it, the chest a little
            auto turn = [&](int b, float k) { pose.setWorldRot(rig.skel, b, normalize(Quat::axisAngle(Vec3(0,1,0), headYaw*k)*Quat::axisAngle(rotate(pose.worldRot[(size_t)rig.chest], Vec3(1,0,0)), headPitch*k)*pose.worldRot[(size_t)b])); pose.computeWorld(rig.skel); };
            turn(rig.chest, .10f); turn(rig.neck, .35f); turn(rig.head, .55f); }
        pose.skinningMatrices(rig.skel, bones);
        clock += dt;
    }
    StrandHairFrame hairFrame(float dt, const Vec3& eye, const Vec3& sun) {
        StrandHairFrame f; auto turned = [&](int b) { return normalize(pose.worldRot[(size_t)b]*conjugate(rig.skel.bindWorldRot[(size_t)b])); };
        f.head = head(); f.chest = pose.worldPos[(size_t)rig.chest]; f.headRot = turned(rig.head); f.chestRot = turned(rig.chest); f.wind = wind; f.gust = gust; f.sun = sun; f.eye = eye; f.dt = dt; f.clock = clock; f.share = share; f.reset = jump; jump = false; return f;
    }
    bool draw(const Cam& c, const Vec3& foc0, float dt) {
        if (!win.pumpMessages()) return false; win.beginFrame();
        const Vec3 foc = foc0 + c.off, d(std::sin(c.yaw)*std::cos(c.pitch), std::sin(c.pitch), std::cos(c.yaw)*std::cos(c.pitch)), eye = foc + d*c.dist; const float asp = (float)win.width()/win.height(), tv = std::tan(c.fov*.5f*DEG2RAD);
        const Mat4 V = matLookAtLH(eye, foc, Vec3(0,1,0)), P = matPerspectiveLH(c.fov*DEG2RAD, asp, .05f, 300); const Vec3 fw = normalize(foc - eye), rg = normalize(cross(Vec3(0,1,0), fw)), up = cross(fw, rg);
        FrameConstants fc; fc.viewProj = V*P; auto put = [](float* o, const Vec3& v) { o[0] = v.x; o[1] = v.y; o[2] = v.z; }; put(fc.camPos, eye); put(fc.camRight, rg); fc.camRight[3] = tv*asp; put(fc.camUp, up); fc.camUp[3] = tv; put(fc.camFwd, fw);
        Vec3 sun; gfx.clearLights(); gfx.post().sceneEV = 0;
        if (light == Lamp) { LightingState L = evaluateLighting(23.f); applyLightingTo(fc.lightDir, fc.lightColor, fc.sky, fc.fog, L); gfx.post().sceneEV = L.exposureHint; sun = Vec3(fc.lightDir[0], fc.lightDir[1], fc.lightDir[2]); PunctualLight p; p.position = foc0 + Vec3(-1.3f, 1.5f, 1.1f); p.range = 9; p.color = Vec3(1,.76f,.50f); p.intensity = 9; gfx.addLight(p); }
        else { sun = light == Against ? normalize(Vec3(-d.x*.85f + .25f, .55f, -d.z*.85f)) : normalize(Vec3(.62f, .80f, .58f)); put(fc.lightDir, sun); fc.lightDir[3] = 1; fc.lightColor[0] = 1.9f; fc.lightColor[1] = 1.78f; fc.lightColor[2] = 1.60f; fc.lightColor[3] = .9f; put(fc.sky, Vec3(.46f,.52f,.60f)); }
        fc.fog[0] = 200; fc.fog[1] = 900; gfx.setFrameConstants(fc);
        CascadeView cv; cv.camPos = eye; cv.camFwd = fw; cv.camRight = rg; cv.camUp = up; cv.tanHalfFovY = tv; cv.aspect = asp; cv.nearZ = .1f; cv.farZ = 8; cv.lightDir = normalize(sun); gfx.fitShadowCascades(cv);
        if (!bald) hair.update(kit, gfx, hairFrame(dt, eye, normalize(sun)));
        body.pose(gfx, bones);
        auto all = [&](bool depth, bool floor) { if (floor) { Material m; m.roughness = .85f; gfx.setMaterial(m); gfx.drawStatic(ground, Mat4::identity(), Vec3(1,1,1), depth); } body.draw(gfx, depth); if (!bald) hair.draw(kit, gfx); };
        for (int k = 0; k < kShadowCascades; ++k) { gfx.beginShadowPass(k); all(true, false); }
        gfx.prepareSpotShadows(eye); gfx.preparePointShadows(eye);
        gfx.beginDepthPrepass(); all(true, true); gfx.endDepthPrepass(); gfx.beginScenePass(); gfx.drawSky(); all(false, true); gfx.present(false, dt); return true;
    }
    Image grab() { std::vector<uint8_t> px; gpu::Device* d = gfx.device(); if (!d->backbuffer() || !d->readPixels(d->backbuffer(), px)) return Image(); const int w = (int)d->backbuffer()->width(), h = (int)d->backbuffer()->height(); Image o(w, h, 3); for (size_t i = 0; i < (size_t)w*h; ++i) for (int k = 0; k < 3; ++k) o.px[i*3 + k] = px[i*4 + k]; return o; }
    // A picture that has settled: the eye adapted, the history an average.
    Image still(const Cam& c, int frames = 40) { PostSettings& p = gfx.post(); const float u = p.adaptUp, d = p.adaptDown; p.adaptUp = p.adaptDown = 400; gfx.postfx().resetHistory(); for (int i = 0; i < frames; ++i) { move(1/60.f); if (!draw(c, head(), 1/60.f)) break; } p.adaptUp = u; p.adaptDown = d; return grab(); }
};

static Image smaller(const Image& a, int k) { Image o(a.w/k, a.h/k, 3); for (int y = 0; y < o.h; ++y) for (int x = 0; x < o.w; ++x) for (int c = 0; c < 3; ++c) { int s = 0; for (int j = 0; j < k; ++j) for (int i = 0; i < k; ++i) s += a.px[((size_t)(y*k + j)*a.w + x*k + i)*3 + c]; o.px[((size_t)y*o.w + x)*3 + c] = (uint8_t)(s/(k*k)); } return o; }

int main(int argc, char** argv) {
    std::string what = argc > 1 ? argv[1] : "still", hairFile = "build/forge/hair/bob.hair", bodyDir = "build/forge/hair/woman", out = "build/forge/hair/shots"; int W = 1000, H = 1250; bool film = false; Stage s;
    for (int i = 2; i < argc; ++i) { auto next = [&] { return i + 1 < argc ? argv[++i] : (char*)"0"; }; const std::string a = argv[i];
        if (a == "-hair") hairFile = next(); else if (a == "-body") bodyDir = next(); else if (a == "-out") out = next(); else if (a == "-share") s.share = (float)atof(next()); else if (a == "-bald") s.bald = true; else if (a == "-film") film = true; else if (a == "-size") { W = atoi(next()); H = atoi(next()); } }
    if (what == "time") { W = 1920; H = 1080; }
    CreateDirectoryA(out.c_str(), nullptr); std::string err; if (!s.open(W, H, bodyDir, hairFile, err)) { printf("%s\n", err.c_str()); return 1; }
    printf("window %d x %d, hair takes %.1f MB on the card\n", s.win.width(), s.win.height(), s.hair.bytes()/1048576.0);
    auto save = [&](const std::string& n, const Image& im) { const std::string f = out + "/" + n + ".png"; if (im.w) { writePng(f, im); printf("%s\n", f.c_str()); } };
    auto settle = [&](float t) { for (float x = 0; x < t; x += 1/60.f) { s.move(1/60.f); if (!s.draw(Cam(), s.head(), 1/60.f)) return; } };
    int rc = 0;
    if (what == "still") {
        struct V { const char* n; float yaw, pitch, dist, fov; Light l; }; settle(1.5f); Sheet sh; sh.cols = 4; sh.tileW = 480; sh.tileH = 480*s.win.height()/s.win.width();
        for (const V& v : { V{"front",0,.03f,1.15f,24,Day}, V{"front34",.65f,.05f,1.15f,24,Day}, V{"side",1.5708f,.03f,1.15f,24,Day}, V{"back",2.75f,.10f,1.15f,24,Day}, V{"close",.55f,.12f,.62f,20,Day}, V{"against",.45f,.02f,1.15f,24,Against}, V{"lamp",-.45f,.05f,1.15f,24,Lamp}, V{"top",.3f,.80f,1.05f,24,Day} }) {
            Cam c; c.yaw = v.yaw; c.pitch = v.pitch; c.dist = v.dist; c.fov = v.fov; if (!strcmp(v.n, "close")) c.off = Vec3(.03f, .055f, 0); s.light = v.l; const Image im = s.still(c); if (!im.w) break; save(v.n, im); sh.add(im.w >= 960 ? smaller(im, 2) : im, v.n); }
        save("sheet", sh.compose());
    } else if (what == "turn" || what == "run" || what == "wind") {
        settle(1.0f); Sheet sh; sh.cols = 6; sh.tileW = 320; sh.tileH = 320*s.win.height()/s.win.width(); const float secs = what == "run" ? 3.6f : what == "turn" ? 2.4f : 3.0f; const int every = what == "run" ? 9 : what == "turn" ? 6 : 8; int n = 0; if (film) CreateDirectoryA((out + "/" + what).c_str(), nullptr);
        for (float t = 0; t < secs; t += 1/60.f, ++n) { Cam c; c.dist = 1.35f; c.yaw = what == "run" ? .75f : .25f;
            if (what == "turn") s.headYaw = t < .2f || t > 1.9f ? 0 : 1.15f*std::sin((t - .2f)/1.7f*6.2831853f*1.5f)*(t > 1.6f ? (1.9f - t)/.3f : 1);
            if (what == "run") { s.dir = t < 2.6f ? Vec3(0,0,1) : Vec3(); s.gait = 2; }
            if (what == "wind") { s.wind = Vec3(-8.f, 0, -3.f)*smoothstep01(t/.5f); s.gust = 1; }
            s.move(1/60.f); if (!s.draw(c, s.head(), 1/60.f)) break; const bool tile = n % every == 0 && (int)sh.tiles.size() < 24; if (!tile && !(film && n % 2 == 0)) continue;
            const Image im = s.grab(), half = smaller(im, 2); char b[64]; if (tile) { snprintf(b, sizeof b, "%.2f s", t); sh.add(half, b); } if (film && n % 2 == 0) { snprintf(b, sizeof b, "/%s/f%03d.png", what.c_str(), n/2); writePng(out + b, half); } if (n == (int)(secs*30)) save(what + "_mid", im); }
        save(what, sh.compose());
    } else if (what == "check") {
        // The same guides, the same frames, on both sides.
        HairAsset a; a.load(hairFile, err); std::vector<float> solid = a.head.d; solid.insert(solid.end(), a.trunk.d.begin(), a.trunk.d.end()); hairk::solids() = solid.data(); std::vector<HairF4> card; s.hair.readGuides(s.kit, s.gfx, card);
        const int G = a.guides(), N = kHairPoints; std::vector<hairk::float3> p((size_t)G*N), v((size_t)G*N); StrandHairFrame was; bool first = true; Cam c;
        for (int n = 0; n < 90; ++n) { s.headYaw = .8f*std::sin(n*.12f); s.wind = Vec3(6,0,2); s.gust = .5f; s.move(1/60.f); const bool j = s.jump; const float ck = s.clock; StrandHairFrame f = s.hairFrame(1/60.f, Vec3(), Vec3(0,1,0)); s.jump = j; if (!s.draw(c, s.head(), 1/60.f)) break; if (first) was = f;
            using namespace hairk; HairMove m; auto q = [](const Quat& r) { return float4(r.x,r.y,r.z,r.w); }; auto e = [](const Vec3& r, float w) { return float4(r.x,r.y,r.z,w); }; auto box = [](const HairSolid& g, uint32_t at) { HairSolidBox b; b.lo = float4(g.lo.x,g.lo.y,g.lo.z,g.cell); b.size.x = (uint32_t)g.n[0]; b.size.y = (uint32_t)g.n[1]; b.size.z = (uint32_t)g.n[2]; b.size.w = at; return b; };
            m.headRot0 = q(was.headRot); m.headRot1 = q(f.headRot); m.travel = e(f.head - was.head, 1/60.f); m.trunkRot0 = q(was.chestRot); m.trunkRot1 = q(f.chestRot); m.trunkPos0 = e(was.chest - was.head, 0); m.trunkPos1 = e(f.chest - f.head, 0); m.air = e(f.wind, ck); m.gravity = float4(0,-9.81f,0,f.gust); m.bend = hairBendDefault(); m.loss = hairLossDefault(); m.count.x = (uint32_t)G; m.count.y = 2; m.count.z = first; m.head = box(a.head, 0); m.trunk = box(a.trunk, (uint32_t)a.head.d.size());
            for (int g = 0; g < G; ++g) { float3 P[HAIR_N], V[HAIR_N]; float4 R[HAIR_N], A[HAIR_N]; for (int i = 0; i < N; ++i) { const size_t k = (size_t)g*N + i; P[i] = p[k]; V[i] = v[k]; R[i] = float4(a.rest[k].x,a.rest[k].y,a.rest[k].z,a.rest[k].w); A[i] = float4(a.aim[k].x,a.aim[k].y,a.aim[k].z,a.aim[k].w); } hairGuide(m, P, V, R, A, a.seg[g], a.phase[g]); for (int i = 0; i < N; ++i) { p[(size_t)g*N + i] = P[i]; v[(size_t)g*N + i] = V[i]; } }
            was = f; first = false; }
        s.hair.readGuides(s.kit, s.gfx, card); double sum = 0; float worst = 0; for (size_t i = 0; i < p.size() && i < card.size(); ++i) { const float d = std::sqrt(sq(p[i].x - card[i].x) + sq(p[i].y - card[i].y) + sq(p[i].z - card[i].z)); sum += d; worst = std::max(worst, d); }
        const float mean = card.empty() ? 9 : (float)(sum/p.size()); rc = mean < .0005f ? 0 : 1; printf("%s after 90 frames the card and the processor differ by %.3f mm on average, %.2f mm at most (%d guides)\n", rc ? "FAIL" : "ok", mean*1000, worst*1000, G);
    } else if (what == "time") {
        for (const float d : { .75f, 2.f, 5.f, 12.f }) { float ms[2][4] = {}; Cam c; c.dist = d; c.fov = 45; s.hair.look = StrandHairLook();
            for (int b = 0; b < 2; ++b) { s.bald = b == 1; for (int n = 0; n < 150; ++n) { s.move(1/60.f); if (!s.draw(c, s.head(), 1/60.f)) break; } const GpuProfiler& p = s.gfx.profiler(); ms[b][0] = p.gpuMs(GpuPass::Shadow); ms[b][1] = p.gpuMs(GpuPass::Prepass); ms[b][2] = p.gpuMs(GpuPass::Scene); ms[b][3] = p.gpuTotalMs(); }
            printf("%5.2f m: compute %.2f ms, shadow maps +%.2f, prepass +%.2f, scene +%.2f, whole frame %.2f -> %.2f ms (%d hairs)\n", d, s.hair.computeMs(), ms[0][0] - ms[1][0], ms[0][1] - ms[1][1], ms[0][2] - ms[1][2], ms[1][3], ms[0][3], s.hair.drawn()); }
    } else { printf("still, turn, run, wind, check or time\n"); rc = 2; }
    if (const int n = s.gfx.validationMessages()) { printf("%d validation messages\n", n); rc = 1; }
    s.close(); return rc;
}
