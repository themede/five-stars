// =============================================================================
//  street_view.cpp - the people of the street photographed without the street.
//
//  The renderer, the light and StreetPeople are the game's; only the city is left
//  out, so a sheet of faces takes seconds. Built and run by tools/street/view.sh.
//
//    street_view <out.png> <who,who..> <view,view..> [cell pixels] [old]
//  who: a member of the cast by name with _ for a space, name:3 another face and
//  dye of the same, name#1 the dress (0 warm 1 mild 2 cold 3 wet); * the whole cast,
//  *10-20 a part of it. A view is one of people_view's; +d8 from that many metres,
//  @21.5 the hour. Rows are people, or with * people fill the sheet, one view.
//  `old` draws the tailor's meshes instead.
// =============================================================================
#include "../src/anim/FaceMotion.h"
#include "../src/anim/Hands.h"
#include "../src/anim/Skeleton.h"
#include "../src/core/Window.h"
#include "../src/game/Soldier.h"
#include "../src/game/Townsfolk.h"
#include "../src/game/Wardrobe.h"
#include "../src/render/Lighting.h"
#include "../src/render/MeshBuilder.h"
#include "../src/render/Renderer.h"
#include "../src/render/Shadows.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
#pragma warning(push, 0)
#include <objidl.h>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#pragma warning(pop)
using namespace pm;

struct Shot { Vec3 eye, at; float fov; bool walk = false; int arm = 0; };
static const std::map<std::string, Shot> kShots = {
    { "front",   { Vec3( .00f,1.700f, 1.02f), Vec3(0,1.668f,.02f), 20 } },
    { "quarter", { Vec3( .66f,1.705f,  .78f), Vec3(0,1.668f,.01f), 20 } },
    { "left",    { Vec3(-.66f,1.705f,  .78f), Vec3(0,1.668f,.01f), 20 } },
    { "side",    { Vec3(1.02f,1.690f,  .03f), Vec3(0,1.668f,.00f), 20 } },
    { "back",    { Vec3(-.60f,1.760f, -.82f), Vec3(0,1.668f,.00f), 20 } },
    { "above",   { Vec3( .45f,2.180f,  .72f), Vec3(0,1.690f,.00f), 20 } },
    { "low",     { Vec3( .42f,1.420f,  .80f), Vec3(0,1.640f,.02f), 20 } },
    { "eyes",    { Vec3( .14f,1.695f,  .55f), Vec3(.012f,1.678f,.08f), 12 } },
    { "eye",     { Vec3( .13f,1.690f,  .42f), Vec3(.032f,1.678f,.09f), 7 } },
    { "mouth",   { Vec3( .22f,1.650f,  .52f), Vec3(.0f,1.618f,.08f), 11 } },
    { "ear",     { Vec3( .62f,1.690f, -.06f), Vec3(.07f,1.660f,-.01f), 12 } },
    { "bust",    { Vec3( .62f,1.620f, 1.45f), Vec3(0,1.470f,.0f), 28 } },
    { "neck",    { Vec3( .30f,1.600f,  .75f), Vec3(0,1.540f,.02f), 16 } },
    { "body",    { Vec3(1.00f,1.250f, 3.30f), Vec3(0,.925f,0), 33 } },
    { "bodyback",{ Vec3(-1.10f,1.350f,-3.30f), Vec3(0,.925f,0), 33 } },
    { "bodyside",{ Vec3(3.40f,1.150f, .10f), Vec3(0,.925f,0), 33 } },
    { "walk",    { Vec3(1.90f,1.300f, 2.90f), Vec3(0,.925f,0), 33, true } },
    { "hands",   { Vec3( .85f,1.020f,  .85f), Vec3(.20f,.860f,.10f), 17 } },
    { "palm",    { Vec3( .02f,.02f, .85f), Vec3(0,0,0), 17, false, 1 } },
    { "dorsum",  { Vec3( .06f,.10f, .85f), Vec3(0,0,0), 17, false, 2 } },
    { "thumb",   { Vec3(-.62f,.10f, .58f), Vec3(0,0,0), 17, false, 1 } },
    { "edge",    { Vec3( .66f,.08f, .54f), Vec3(0,0,0), 17, false, 1 } },
    { "tips",    { Vec3( .10f,.66f, .52f), Vec3(0,0,0), 17, false, 1 } },
    { "nails",   { Vec3( .10f,.30f, .55f), Vec3(0,.05f,0), 10, false, 2 } },
    { "knuckles",{ Vec3( .16f,.40f, .55f), Vec3(0,.0f,0), 11, false, 2 } },
    { "wrist",   { Vec3( .30f,.05f, .80f), Vec3(0,-.09f,0), 15, false, 2 } },
    { "shoes",   { Vec3( .80f,.620f, 1.00f), Vec3(0,.110f,.05f), 24 } },
    { "legs",    { Vec3( .80f,.900f, 1.90f), Vec3(0,.560f,0), 28 } },
    { "torso",   { Vec3( .60f,1.350f, 1.55f), Vec3(0,1.220f,0), 28 } },
    { "play",    { Vec3(-.55f,1.900f,-2.60f), Vec3(.15f,1.35f,1.0f), 50, true } },
    { "street",  { Vec3( .90f,1.650f, 3.00f), Vec3(0,1.450f,0), 22 } },
};

static Vec3 pose(const HumanRig& rig, bool walk, std::vector<Mat4>& bones, int arm = 0) {
    Pose p; const Skeleton& sk = rig.skel;
    p.init(sk); p.resetToBind(sk); p.computeWorld(sk);
    p.localPos[rig.pelvis] = sk.bones[rig.pelvis].bindLocalPos + Vec3(0, walk ? -.030f : -.008f, 0);
    p.computeWorld(sk);
    auto leg = [&](int i, Vec3 ankle, float pitch, float yaw, float toe) {
        solveTwoBoneIK(p, sk, rig.thigh[i], rig.calf[i], ankle, Vec3(i ? .12f : -.12f, 0, 1), rig.thighLen, rig.calfLen, 1);
        p.computeWorld(sk);
        p.setWorldRot(sk, rig.foot[i], Quat::rotY(yaw) * Quat::rotX(pitch));
        p.localRot[rig.toe[i]] = Quat::rotX(toe);
        p.computeWorld(sk);
    };
    if (walk) { leg(0, Vec3(-.090f,.100f,.300f), -.22f, -.06f, 0); leg(1, Vec3(.095f,.180f,-.300f), .62f, .08f, -.45f); }
    else      { leg(0, Vec3(-.120f,.088f,.050f), 0, -.14f, 0);     leg(1, Vec3(.125f,.088f,-.040f), 0, .18f, 0); }
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.f : -1.f, sw = walk ? (i ? .30f : -.26f) : .02f;
        p.setWorldRot(sk, rig.upperarm[i], boneLook(normalize(Vec3(s * .16f, -1, sw)), Vec3(0,0,1))); p.computeWorld(sk);
        p.setWorldRot(sk, rig.lowerarm[i], boneLook(normalize(Vec3(s * .07f, -1, sw + (walk ? .30f : .16f))), Vec3(0,0,1))); p.computeWorld(sk);
    }
    if (arm) {
        const Vec3 x(0, 0, arm == 1 ? -1.f : 1.f), y(0, -1, 0), z = cross(x, y);
        p.setWorldRot(sk, rig.upperarm[1], boneLook(normalize(Vec3(.50f, -.80f, .42f)), Vec3(0,0,1))); p.computeWorld(sk);
        p.setWorldRot(sk, rig.lowerarm[1], boneLook(normalize(Vec3(.16f, .95f, .22f)), z)); p.computeWorld(sk);
        p.setWorldRot(sk, rig.hand[1], quatFromBasis(x, y, z)); p.computeWorld(sk);
    }
    p.skinningMatrices(sk, bones);
    return p.worldPos[rig.hand[1]] + rotate(p.worldRot[rig.hand[1]], Vec3(-.01f, -.085f, .008f));
}

static std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> o; size_t a = 0;
    while (a <= s.size()) { size_t b = std::min(s.find(',', a), s.size()); if (b > a) o.push_back(s.substr(a, b - a)); a = b + 1; }
    return o;
}

int main(int argc, char** argv) {
    if (argc < 4) { std::printf("street_view <out.png> <who,..> <view,..> [cell] [old]\n"); return 1; }
    const std::string out = argv[1]; const std::vector<std::string> views = split(argv[3]);
    const int T = argc > 4 ? std::atoi(argv[4]) : 480; const bool old = argc > 5 && std::string(argv[5]) == "old";
    Window win; Renderer gfx;
    if (!win.create(L"street view", 1000, 1000)) return 1;
    ShowWindow(win.hwnd(), SW_HIDE); win.setClickToCapture(false);
    if (!gfx.init(win.hwnd(), win.width(), win.height())) { std::printf("renderer: %s\n", gfx.lastError().c_str()); return 1; }
    PostSettings& ps = gfx.post(); ps.motionBlur = false; ps.dof = false; ps.grain = 0;
    HumanRig rig; rig.build(); std::vector<Mat4> stand, walk; pose(rig, false, stand); pose(rig, true, walk);
    SimpleMeshData md; MeshBuilder::buildBox(Vec3(.5f), Vec3(1,1,1), md); GpuMesh box = gfx.createSimpleMesh(md.verts, md.idx);
    // PEOPLE: a folder with new_man, new_woman and wardrobe_new, when it is not assets/character.
    static const char* kWho[2] = { "man", "woman" }; const char* env = std::getenv("PEOPLE"); const std::string from = env ? env : "assets\\character";
    Soldier heads[2]; Wardrobe shelf[2]; std::string err; StreetPeople::Lent lent; lent.wardrobeDir = from + "\\wardrobe_new";
    for (int w = 0; w < 2; ++w) {
        lent.resident[w] = from + "\\new_" + kWho[w];
        if (!heads[w].load(gfx, lent.resident[w], err) || !shelf[w].load(gfx, lent.wardrobeDir, kWho[w], lent.resident[w], err)) { std::printf("%s\n", err.c_str()); return 1; }
        lent.head[w] = &heads[w]; lent.wardrobe[w] = &shelf[w];
    }
    Townsfolk town; town.build(rig); if (!town.init(gfx) || (!old && !town.dress(gfx, rig, lent, err))) { std::printf("town: %s\n", err.c_str()); return 1; }

    std::vector<int> looks; bool all = false; const std::vector<Townsfolk::Member>& cast = town.members();
    for (std::string w : split(argv[2])) {
        int face = 0, dress = -1; size_t c;
        if ((c = w.find('#')) != std::string::npos) { dress = std::atoi(w.c_str() + c + 1); w = w.substr(0, c); }
        if ((c = w.find(':')) != std::string::npos) { face = std::atoi(w.c_str() + c + 1); w = w.substr(0, c); }
        std::replace(w.begin(), w.end(), '_', ' ');
        int a = 0, b = -1; if (w[0] == '*') { all = true; b = (int)cast.size() - 1; if (w.size() > 1) { a = std::atoi(w.c_str() + 1); const size_t m = w.find('-'); b = m == std::string::npos ? a : std::min(b, std::atoi(w.c_str() + m + 1)); } }
        for (int k = 0; k < (int)cast.size(); ++k) if (w[0] == '*' ? k >= a && k <= b : w == cast[(size_t)k].name) {
            int d = dress; if (d < 0 || !cast[(size_t)k].has[d]) for (int t : { 1, 0, 2, 3 }) if (cast[(size_t)k].has[t]) { d = t; break; }
            looks.push_back(face << 16 | (cast[(size_t)k].model[d] * Townsfolk::kTints + face % town.looksOf(cast[(size_t)k].model[d])));
        }
    }
    if (looks.empty()) { std::printf("nobody of that name\n"); return 1; }
    const int cols = all ? (int)std::ceil(std::sqrt((double)looks.size() * 1.6)) : (int)views.size(), rows = all ? ((int)looks.size() + cols - 1) / cols : (int)looks.size();
    ULONG_PTR tok; Gdiplus::GdiplusStartupInput in; Gdiplus::GdiplusStartup(&tok, &in, nullptr);
    CLSID png; { UINT n = 0, sz = 0; Gdiplus::GetImageEncodersSize(&n, &sz); std::vector<uint8_t> b(sz); auto* e = (Gdiplus::ImageCodecInfo*)b.data(); Gdiplus::GetImageEncoders(n, sz, e);
        for (UINT i = 0; i < n; ++i) if (!wcscmp(e[i].MimeType, L"image/png")) png = e[i].Clsid; }
    { Gdiplus::Bitmap sheet(T * cols, T * rows, PixelFormat24bppRGB); Gdiplus::Graphics g(&sheet); g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        for (size_t w = 0; w < looks.size(); ++w) for (size_t v = 0; v < (all ? 1 : views.size()); ++v) {
            const int look = looks[w]; const size_t cut = views[v].find_first_of("@+"); const std::string name = views[v].substr(0, cut);
            auto num = [&](const char* k, float d) { size_t a = views[v].find(k); return a == std::string::npos ? d : (float)std::atof(views[v].c_str() + a + strlen(k)); };
            const float hour = num("@", 13.6f), range = num("+d", 0), time = 1.7f; auto it = kShots.find(name); if (it == kShots.end()) { std::printf("no view %s\n", name.c_str()); return 1; }
            Shot s = it->second; const LightingState L = evaluateLighting(hour); const float tall = town.stature(look, 1);
            if (s.fov == 20) { s.eye = s.at + (s.eye - s.at) * 2.f; s.fov = 2 * std::atan(std::tan(10 * DEG2RAD) * .5f) / DEG2RAD * 1.25f; s.at.y -= .02f; }
            s.eye.y *= tall; s.at.y *= tall; Vec3 eye = s.eye; if (range > 0) { eye = s.at + normalize(s.eye - s.at) * range; s.fov *= length(s.eye - s.at) / range; }
            std::vector<Mat4> now = s.walk ? walk : stand; for (Mat4& m : now) m = m * matScale(Vec3(tall, tall, tall));
            const float far_ = length(eye - Vec3(0, 1.1f, 0)); std::vector<uint8_t> px;
            auto body = [&](bool depth) { gfx.setBones(now.data(), (int)now.size()); town.draw(gfx, look, far_, depth); };
            int wait = 0; for (int f = 0; f < 26; ++f) {
                    win.beginFrame(); win.pumpMessages();
                    const Vec3 fw = normalize(s.at - eye), rg = normalize(cross(Vec3(0,1,0), fw)), up = cross(fw, rg);
                    const float th = std::tan(s.fov * .5f * DEG2RAD), asp = (float)win.width() / win.height();
                    FrameConstants fc; fc.viewProj = matLookAtLH(eye, s.at, Vec3(0,1,0)) * matPerspectiveLH(s.fov * DEG2RAD, asp, .08f, 300);
                    const Vec3 ax[4] = { eye, rg, up, fw }; float* to[4] = { fc.camPos, fc.camRight, fc.camUp, fc.camFwd };
                    const float ws[4] = { time + (f - 25) / 60.f, th * asp, th, .22f };
                    for (int k = 0; k < 4; ++k) { to[k][0] = ax[k].x; to[k][1] = ax[k].y; to[k][2] = ax[k].z; to[k][3] = ws[k]; }
                    applyLightingTo(fc.lightDir, fc.lightColor, fc.sky, fc.fog, L);
                    gfx.post().sceneEV = L.exposureHint; gfx.clearLights();
                    if (L.lampDim > .001f) {               // a street lamp and a shop window
                        PunctualLight P; P.position = Vec3(1.7f, 4.2f, 1.9f); P.range = 12; P.color = Vec3(1,.80f,.56f); P.intensity = 26 * L.lampDim; gfx.addLight(P);
                        P.position = Vec3(-2.8f, 1.9f, 1.2f); P.color = Vec3(.62f,.76f,1); P.intensity = 7 * L.lampDim; gfx.addLight(P);
                    }
                    gfx.setFrameConstants(fc);
                    CascadeView cv; cv.camPos = eye; cv.camFwd = fw; cv.camRight = rg; cv.camUp = up; cv.tanHalfFovY = th; cv.aspect = asp; cv.nearZ = .1f; cv.farZ = 16;
                    cv.lightDir = Vec3(fc.lightDir[0], fc.lightDir[1], fc.lightDir[2]); gfx.fitShadowCascades(cv);
                    town.tend(gfx);
                    auto set = [&](bool depth) {
                        Material m; m.roughness = .85f; m.detailStrength = 0; gfx.setMaterial(m);
                        gfx.drawStatic(box, matScale(Vec3(24,.1f,24)) * matTranslate(Vec3(0,-.05f,0)), Vec3(.30f,.30f,.31f), depth);
                        const Vec3 b = normalizeSafe(Vec3(fw.x, 0, fw.z), Vec3(0,0,1)) * 7.0f;
                        gfx.drawStatic(box, matScale(Vec3(18,5.5f,.3f)) * matFromQuatPos(Quat::rotY(std::atan2(b.x, b.z)), Vec3(0,0,0)) * matTranslate(b + Vec3(0,2.7f,0)), Vec3(.34f,.33f,.32f), depth);
                    };
                    for (int c = 0; c < kShadowCascades; ++c) { gfx.beginShadowPass(c); body(true); }
                    gfx.prepareSpotShadows(eye);
                    gfx.beginDepthPrepass(); set(true); body(true); gfx.endDepthPrepass();
                    gfx.beginScenePass(); gfx.drawSky(); set(false); body(false);
                    gfx.present(false, f < 12 ? .25f : 1 / 60.f);
                    if (f == 3 && town.people() && !town.people()->settled() && ++wait < 900) { Sleep(3); f = 2; }
            }
            const int W = win.width(), H = win.height();
            if (!gfx.device()->readPixels(gfx.device()->backbuffer(), px)) return 1;
            for (size_t i = 0; i + 3 < px.size(); i += 4) { std::swap(px[i], px[i + 2]); px[i + 3] = 255; }
            Gdiplus::Bitmap im(W, H, W * 4, PixelFormat32bppRGB, px.data()); const int cell = all ? (int)w : (int)(w * views.size() + v);
            g.DrawImage(&im, Gdiplus::Rect(cell % cols * T, cell / cols * T, T, T));
            if (v == 0 && town.people()) std::printf("%-28s %d: %d / %d / %d / %d triangles\n", town.memberOf(look).name, (int)w, town.people()->triangles(look, 0), town.people()->triangles(look, 1), town.people()->triangles(look, 2), town.people()->triangles(look, 3));
        }
        std::wstring wout(out.begin(), out.end()); sheet.Save(wout.c_str(), &png, nullptr);
        if (town.people()) std::printf("%d people, %.1f MB, cooked in %.0f ms each\n", town.people()->people(), town.people()->bytesUp() / 1048576.0, town.people()->cookMs());
    }
    Gdiplus::GdiplusShutdown(tok); town.release(); for (auto& h : heads) h.release(); for (auto& w : shelf) w.release(); box.release(); gfx.shutdown(); win.destroy();
    return 0;
}
