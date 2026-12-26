// =============================================================================
//  people_view.cpp - the residents photographed in the game's own light.
//
//  The character class, the maps, the skin shader, sky light, shadows, ambient
//  occlusion and TAA are the game's; the city is not there, so a sheet takes
//  seconds. Used by tools/people_look/look.sh, which also builds it.
//
//    people_view <people dir> <out dir> <man,woman,ped_man,ped_woman> <view,view...>
//  A view is a name from the table below; name@21.5 is that view at 21.5 h,
//  name+t4.35 is the living face at that second, name+s1 while speaking.
//  Without them the face holds still: +b1 lids shut, +x20 +y-15 the gaze in
//  degrees, +j1 the jaw, +happy1 +effort1 +pain1 +wow1 what it feels.
//  name+h3 with the fingers in that HandShape (anim/Hands.h: 0 relaxed .. 3 fist, 4 grip,
//  5 trigger, 6 wheel, 7 flat, 10 point).
//  Hidden window, no clock: the same files give the same picture.
// ============================================================================
#include "../src/anim/FaceMotion.h"
#include "../src/anim/Hands.h"
#include "../src/anim/Skeleton.h"
#include "../src/core/Window.h"
#include "../src/game/Soldier.h"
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

// arm: 1 the right hand is held up with the palm to the camera, 2 with its back.
// Then eye and at are measured from the middle of that hand.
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
    { "seat",    { Vec3( -.45f,1.05f, -1.30f), Vec3(0,.96f,0), 24 } },
    { "flank",   { Vec3( 1.45f,1.250f, -.25f), Vec3(.15f,1.200f,0), 20 } },
    { "street",  { Vec3( .90f,1.650f, 3.00f), Vec3(0,1.450f,0), 22 } },
};

// move (any view, `+m`): 2 a running stride, 3 sitting on a chair; 0 and 1 are standing and walking.
static Vec3 pose(const HumanRig& rig, bool walk, std::vector<Mat4>& bones, int arm = 0, int move = 0) {
    Pose p; const Skeleton& sk = rig.skel;
    p.init(sk); p.resetToBind(sk); p.computeWorld(sk);
    p.localPos[rig.pelvis] = sk.bones[rig.pelvis].bindLocalPos + Vec3(0, move == 3 ? -.42f : move == 2 ? -.045f : walk ? -.030f : -.008f, 0);
    p.computeWorld(sk);
    auto leg = [&](int i, Vec3 ankle, float pitch, float yaw, float toe) {
        solveTwoBoneIK(p, sk, rig.thigh[i], rig.calf[i], ankle, Vec3(i ? .12f : -.12f, 0, 1), rig.thighLen, rig.calfLen, 1);
        p.computeWorld(sk);
        p.setWorldRot(sk, rig.foot[i], Quat::rotY(yaw) * Quat::rotX(pitch));
        p.localRot[rig.toe[i]] = Quat::rotX(toe);
        p.computeWorld(sk);
    };
    if (move == 3)      { leg(0, Vec3(-.130f,.088f,.440f), 0, -.10f, 0); leg(1, Vec3(.140f,.088f,.400f), 0, .14f, 0); }
    else if (move == 2) { leg(0, Vec3(-.080f,.330f,.330f), -.30f, 0, 0); leg(1, Vec3(.085f,.360f,-.520f), 1.15f, 0, -.30f); }
    else if (walk) { leg(0, Vec3(-.090f,.100f,.300f), -.22f, -.06f, 0); leg(1, Vec3(.095f,.180f,-.300f), .62f, .08f, -.45f); }
    else      { leg(0, Vec3(-.120f,.088f,.050f), 0, -.14f, 0);     leg(1, Vec3(.125f,.088f,-.040f), 0, .18f, 0); }
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.f : -1.f, sw = walk ? (i ? .30f : -.26f) : .02f;
        if (move) {
            const float f = move == 3 ? .45f : i ? .55f : -.75f;
            p.setWorldRot(sk, rig.upperarm[i], boneLook(normalize(Vec3(s * .20f, -1, f)), Vec3(0,0,1))); p.computeWorld(sk);
            p.setWorldRot(sk, rig.lowerarm[i], boneLook(normalize(Vec3(s * -.10f, move == 3 ? -.35f : i ? .45f : -.30f, 1)), Vec3(0,1,0))); p.computeWorld(sk); continue;
        }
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
// WEAR="tee_crew:2,jeans_straight" dresses the person from the wardrobe in
// WARDROBE (assets/character/wardrobe); a list with | between is one outfit per column.
static Outfit outfit(const std::string& text) {
    Outfit o; for (const std::string& w : split(text)) { const size_t c = w.find(':'); const int i = findWearItem(w.substr(0, c).c_str()); if (i < 0) { std::printf("no item %s\n", w.c_str()); continue; } o.item[wearItem(i).slot] = (int16_t)i; o.dye[wearItem(i).slot] = (uint8_t)(c == std::string::npos ? 0 : std::atoi(w.c_str() + c + 1)); }
    return o;
}
static std::string envOr(const char* k, const char* d) { char* v = nullptr; size_t n = 0; std::string r = d; if (!_dupenv_s(&v, &n, k) && v) r = v; free(v); return r; }
static std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

int main(int argc, char** argv) {
    if (argc < 5) { std::printf("people_view <people dir> <out dir> <who,who> <view,view>\n"); return 1; }
    const std::string dir = argv[1], out = argv[2];
    const std::vector<std::string> who = split(argv[3]), views = split(argv[4]);
    const int S = argc > 5 ? std::atoi(argv[5]) : 1000, T = 620;
    Window win; Renderer gfx;
    if (!win.create(L"people view", S, S)) return 1;
    ShowWindow(win.hwnd(), SW_HIDE); win.setClickToCapture(false);
    if (!gfx.init(win.hwnd(), win.width(), win.height())) { std::printf("renderer: %s\n", gfx.lastError().c_str()); return 1; }
    PostSettings& ps = gfx.post(); ps.motionBlur = false; ps.dof = false; ps.grain = 0;
    HumanRig rig; rig.build();
    std::vector<Mat4> stand, walk, run, sit; pose(rig, true, run, 0, 2); pose(rig, false, sit, 0, 3); std::vector<Mat4> raised[2]; Vec3 held[2]; pose(rig, false, stand); pose(rig, true, walk);
    for (int i = 0; i < 2; ++i) held[i] = pose(rig, false, raised[i], i + 1);
    SimpleMeshData md; MeshBuilder::buildBox(Vec3(.5f), Vec3(1,1,1), md); GpuMesh box = gfx.createSimpleMesh(md.verts, md.idx);
    ULONG_PTR tok; Gdiplus::GdiplusStartupInput in; Gdiplus::GdiplusStartup(&tok, &in, nullptr);
    CLSID png; { UINT n = 0, sz = 0; Gdiplus::GetImageEncodersSize(&n, &sz); std::vector<uint8_t> b(sz); auto* e = (Gdiplus::ImageCodecInfo*)b.data(); Gdiplus::GetImageEncoders(n, sz, e);
        for (UINT i = 0; i < n; ++i) if (!wcscmp(e[i].MimeType, L"image/png")) png = e[i].Clsid; }
    int bad = 0;
    {
        Gdiplus::Bitmap sheet((INT)(T * views.size()), (INT)(T * who.size()), PixelFormat24bppRGB); Gdiplus::Graphics g(&sheet); g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        for (size_t w = 0; w < who.size(); ++w) {
            Soldier person; std::string err; ForgeLook look; const bool ped = who[w].compare(0, 3, "ped") == 0; look.crowd = ped;
            if (!person.load(gfx, dir + "\\" + who[w], err, look)) { std::printf("%s\n", err.c_str()); ++bad; continue; }
            Wardrobe wear; std::vector<std::string> outfits; const std::string wearing = envOr("WEAR", "");
            if (!wearing.empty()) {
                size_t a = 0; while (a <= wearing.size()) { const size_t b = std::min(wearing.find('|', a), wearing.size()); outfits.push_back(wearing.substr(a, b - a)); a = b + 1; }
                if (!wear.load(gfx, envOr("WARDROBE", "assets/character/wardrobe"), who[w].compare(0, 4, "new_") ? who[w] : who[w].substr(4), dir + "\\" + who[w], err)) { std::printf("%s\n", err.c_str()); ++bad; continue; }
            }
            for (size_t v = 0; v < views.size(); ++v) {
                if (!outfits.empty()) { if (!wear.wear(gfx, outfit(outfits[v % outfits.size()]), err)) { std::printf("%s\n", err.c_str()); ++bad; } std::printf("%s: %u/%u/%u triangles, %.1f MB, fitted in %.0f ms\n", who[w].c_str(), wear.triangles(0), wear.triangles(1), wear.triangles(2), wear.gpuBytes()/1048576.f, wear.fitMs()); }
                const size_t cut = views[v].find_first_of("@+"); const std::string name = views[v].substr(0, cut);
                auto num = [&](const char* k, float d) { size_t a = views[v].find(k); return a == std::string::npos ? d : (float)std::atof(views[v].c_str() + a + strlen(k)); };
                const float hour = num("@", 13.6f), time = num("+t", 1.7f), speech = num("+s", 0), range = num("+d", 0);
                FacePose face; {
                    FaceMood mood; mood.smile = num("+happy", 0); mood.effort = num("+effort", 0); mood.pain = num("+pain", 0); mood.surprise = num("+wow", 0);
                    // +t, +s: the living face at that moment. Otherwise a still one, with the lids and the gaze as told.
                    face = views[v].find("+t") != std::string::npos || speech > 0 ? FaceMotion::idle(time, 0, speech, mood) : FaceMotion::expression(mood);
                    face.shut[0] = std::max(face.shut[0], num("+b", 0)); face.shut[1] = std::max(face.shut[1], num("+b", 0));
                    if (views[v].find("+x") != std::string::npos) face.yaw = num("+x", 0) * DEG2RAD;
                    if (views[v].find("+y") != std::string::npos) face.pitch = num("+y", 0) * DEG2RAD;
                    if (views[v].find("+j") != std::string::npos) face.jaw = num("+j", 0);
                    face.converge = .02f; face.pupil = hour < 6.5f || hour > 19.5f ? .8f : 0;
                }
                auto it = kShots.find(name); if (it == kShots.end()) { std::printf("no view %s\n", name.c_str()); ++bad; continue; }
                Shot s = it->second; const LightingState L = evaluateLighting(hour);
                if (s.fov == 20) {                         // a head is judged from two metres, as a portrait and as the game sees it
                    s.eye = s.at + (s.eye - s.at) * 2.f; s.fov = 2 * std::atan(std::tan(10 * DEG2RAD) * .5f) / DEG2RAD;
                }
                Vec3 eye = s.eye; if (range > 0) eye = s.at + normalize(s.eye - s.at) * range;
                if (s.arm) { eye = eye + held[s.arm - 1]; s.at = s.at + held[s.arm - 1]; }
                const HandPose& hp = handPose((HandShape)(int)num("+h", s.walk ? 1.f : 0.f)); static HandPalette hands; handPalette(hp, hp, hands);
                const int move = (int)num("+m", 0); const std::vector<Mat4>& now = move == 3 ? sit : move == 2 ? run : move == 1 ? walk : s.arm ? raised[s.arm - 1] : s.walk ? walk : stand;
                const float far_ = length(eye - Vec3(0, 1.1f, 0));
                gfx.setBones(now.data(), (int)now.size(), nullptr, &hands, &face);
                std::vector<uint8_t> px;
                for (int f = 0; f < 26; ++f) {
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
                    auto body = [&](bool depth) { gfx.setBones(now.data(), (int)now.size(), nullptr, &hands, &face);
                        if (wear.valid()) { wear.draw(gfx, far_, depth); const GpuMesh* h[3] = { wear.hair(0), wear.hair(1), wear.hair(2) }; person.drawHead(gfx, far_, depth, h); }
                        else if (ped) person.drawPedestrian(gfx, far_, depth, (int)num("+o", 1), (int)num("+c", 0)); else person.drawBody(gfx, far_, depth); };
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
                }
                const int W = win.width(), H = win.height();
                if (!gfx.device()->readPixels(gfx.device()->backbuffer(), px)) { ++bad; continue; }
                for (size_t i = 0; i + 3 < px.size(); i += 4) { std::swap(px[i], px[i + 2]); px[i + 3] = 255; }
                Gdiplus::Bitmap im(W, H, W * 4, PixelFormat32bppRGB, px.data());
                im.Save(wide(out + "\\" + who[w] + "_" + (outfits.size() > 1 ? std::to_string(v) + "_" : std::string()) + views[v] + ".png").c_str(), &png, nullptr);
                g.DrawImage(&im, Gdiplus::Rect((INT)(v * T), (INT)(w * T), T, T));
            }
            person.release(); wear.release();
        }
        sheet.Save(wide(out + "\\sheet.png").c_str(), &png, nullptr);
    }
    Gdiplus::GdiplusShutdown(tok); box.release(); gfx.shutdown(); win.destroy();
    return bad ? 2 : 0;
}
