// =============================================================================
//  punch_view.cpp - the strikes on the residents' real meshes, frame by frame.
//
//    punch_view.exe <people dir> <out dir> <man,woman> <strike,...> <view,...> [every=2] [from=0] [tiles=16] [tile=300]
//      strike: jab|cross|hook|guard, +l / +r the hand, +g from the guard, +m at a man
//      view:   front side other back top play fist elbow shoulder
//  One sheet a person and strike: a row a view, a column a frame. The poses are
//  punch_lab.h's, so punch_anatomy.exe has the numbers of the same frames.
//
//  Build: tools/punch/build_view.bat <name>     (wants forge\build.bat libs once)
// =============================================================================
#include "punch_lab.h"
#include "../src/anim/Hands.h"
#include "../src/core/Window.h"
#include "../src/game/Soldier.h"
#include "../src/render/Lighting.h"
#include "../src/render/MeshBuilder.h"
#include "../src/render/Renderer.h"
#include "../src/render/Shadows.h"
#include <cstdlib>
#include <cstring>
#pragma warning(push, 0)
#include <objidl.h>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#pragma warning(pop)
using namespace pm;

static std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> o; size_t a = 0;
    while (a <= s.size()) { size_t b = std::min(s.find(',', a), s.size()); if (b > a) o.push_back(s.substr(a, b - a)); a = b + 1; }
    return o;
}
static std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
struct Drawn { std::vector<Mat4> me, foe; HandPalette hands; };

int main(int argc, char** argv) {
    if (argc < 6) { std::printf("punch_view <people> <out> <who> <strikes> <views> [every] [from] [tiles] [tile]\n"); return 1; }
    const std::string dir = argv[1], out = argv[2];
    const auto who = split(argv[3]), strikes = split(argv[4]), views = split(argv[5]);
    const int every = argc > 6 ? std::atoi(argv[6]) : 2, from = argc > 7 ? std::atoi(argv[7]) : 0;
    const int tiles = argc > 8 ? std::atoi(argv[8]) : 16, T = argc > 9 ? std::atoi(argv[9]) : 300;
    CreateDirectoryA(out.c_str(), nullptr);
    Window win; Renderer gfx;
    if (!win.create(L"punch view", 720, 720)) return 1;
    ShowWindow(win.hwnd(), SW_HIDE); win.setClickToCapture(false);
    if (!gfx.init(win.hwnd(), win.width(), win.height())) { std::printf("renderer: %s\n", gfx.lastError().c_str()); return 1; }
    PostSettings& ps = gfx.post(); ps.motionBlur = false; ps.dof = false; ps.grain = 0; ps.taaFeedback = 0.6f;
    HumanRig mesh; mesh.build();
    SimpleMeshData md; MeshBuilder::buildBox(Vec3(.5f), Vec3(1,1,1), md); GpuMesh box = gfx.createSimpleMesh(md.verts, md.idx);
    ULONG_PTR tok; Gdiplus::GdiplusStartupInput in; Gdiplus::GdiplusStartup(&tok, &in, nullptr);
    const CLSID png = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
    const LightingState L = evaluateLighting(13.6f);
    for (const std::string& w : who) {
        Soldier person, other; std::string err;
        if (!person.load(gfx, dir + "\\" + w, err) || !other.load(gfx, dir + "\\man", err)) { std::printf("%s\n", err.c_str()); return 1; }
        for (const std::string& st : strikes) {
            const auto has = [&](const char* k) { return st.find(k) != std::string::npos; };
            PunchCase c;
            c.kind = has("jab") ? PunchKind::Jab : has("hook") ? PunchKind::Hook : PunchKind::Cross;
            c.hand = has("+l") ? 0 : 1;
            c.guard = has("+g") || has("guard");
            c.foe = has("+m") ? (c.kind == PunchKind::Hook ? 0.62f : 0.70f) : 0.0f;
            c.look = has("+m") ? 0.12f : 0.0f;
            PunchFilm F = filmPunch(c);
            // The palettes of every frame, the fingers eased as in the game.
            std::vector<Drawn> d(F.f.size());
            HandMotion hm;
            for (size_t i = 0; i < F.f.size(); ++i) {
                F.f[i].pose.skinningMatrices(mesh.skel, F.rig.scale / mesh.scale, d[i].me);
                if (c.foe > 0) F.f[i].foe.skinningMatrices(mesh.skel, F.foeRig.scale / mesh.scale, d[i].foe);
                HandCue cue; for (int h = 0; h < 2; ++h) cue.fist[h] = F.f[i].clench[h];
                for (int r = 0; r < (i ? 1 : 60); ++r) hm.update(1 / 60.f, cue, d[i].me[(size_t)mesh.hand[0]], d[i].me[(size_t)mesh.hand[1]]);
                d[i].hands = hm.palette();
            }
            Gdiplus::Bitmap sheet(T * tiles, T * (INT)views.size(), PixelFormat24bppRGB); Gdiplus::Graphics g(&sheet);
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            Gdiplus::Font font(L"Consolas", 11.0f, Gdiplus::FontStyleBold); Gdiplus::SolidBrush ink(Gdiplus::Color(255, 220, 0));
            for (size_t v = 0; v < views.size(); ++v) for (int t = 0; t < tiles; ++t) {
                const int i = from + t * every;
                if (i >= (int)F.f.size()) break;
                const PunchFrame& f = F.f[(size_t)i];
                const int h = c.hand; const float sd = h ? 1.f : -1.f;
                Vec3 at(0, 1.32f, .22f), eye; float fov = 27;
                const Vec3 fist = atBone(f.pose, F.rig.hand[h]) * .5f + atBone(f.pose, F.rig.handEnd[h]) * .5f;
                const std::string& n = views[v];
                if (n == "front")      { eye = Vec3(.35f, 1.55f, 3.2f); at = Vec3(0, 1.25f, 0); fov = 32; }
                else if (n == "side")  eye = Vec3(sd * 2.9f, 1.45f, .22f);
                else if (n == "other") eye = Vec3(-sd * 2.9f, 1.45f, .22f);
                else if (n == "back")  { eye = Vec3(sd * -.25f, 1.7f, -2.8f); at.z = 0; }
                else if (n == "top")   { eye = Vec3(0, 4.2f, .20f); at = Vec3(0, 1.3f, .25f); }
                else if (n == "play")  { eye = Vec3(-.55f, 1.95f, -2.6f); at = Vec3(.15f, 1.35f, 1.0f); fov = 50; }
                else if (n == "body")  { eye = Vec3(sd * 2.6f, 1.2f, 2.2f); at = Vec3(0, .93f, .1f); fov = 34; }
                else if (n == "fist")  { at = fist; eye = fist + Vec3(sd * .75f, .16f, .42f); fov = 24; }
                else if (n == "fistin"){ at = fist; eye = fist + Vec3(-sd * .70f, .20f, .42f); fov = 24; }
                else if (n == "elbow") { at = atBone(f.pose, F.rig.lowerarm[h]); eye = at + Vec3(sd * 1.1f, .10f, -.35f); fov = 26; }
                else                   { at = atBone(f.pose, F.rig.upperarm[h]); eye = at + Vec3(sd * .7f, .35f, 1.0f); fov = 28; }
                const Drawn& D = d[(size_t)i];
                for (int k = 0; k < (t ? 7 : 24); ++k) {
                    win.beginFrame(); win.pumpMessages();
                    const bool down = n == "top";
                    const Vec3 fw = normalize(at - eye), upw = down ? Vec3(0, 0, 1) : Vec3(0, 1, 0), rg = normalize(cross(upw, fw)), up = cross(fw, rg);
                    const float th = std::tan(fov * .5f * DEG2RAD);
                    FrameConstants fc; fc.viewProj = matLookAtLH(eye, at, upw) * matPerspectiveLH(fov * DEG2RAD, 1, .08f, 300);
                    const Vec3 ax[4] = { eye, rg, up, fw }; float* to[4] = { fc.camPos, fc.camRight, fc.camUp, fc.camFwd };
                    const float ws[4] = { 1 + k / 60.f, th, th, .22f };
                    for (int q = 0; q < 4; ++q) { to[q][0] = ax[q].x; to[q][1] = ax[q].y; to[q][2] = ax[q].z; to[q][3] = ws[q]; }
                    applyLightingTo(fc.lightDir, fc.lightColor, fc.sky, fc.fog, L);
                    gfx.post().sceneEV = L.exposureHint; gfx.clearLights(); gfx.setFrameConstants(fc);
                    CascadeView cv; cv.camPos = eye; cv.camFwd = fw; cv.camRight = rg; cv.camUp = up; cv.tanHalfFovY = th; cv.aspect = 1; cv.nearZ = .1f; cv.farZ = 16;
                    cv.lightDir = Vec3(fc.lightDir[0], fc.lightDir[1], fc.lightDir[2]); gfx.fitShadowCascades(cv);
                    const auto people = [&](bool depth) {
                        if (c.foe > 0) { gfx.setBones(D.foe.data(), (int)D.foe.size()); other.drawBody(gfx, 1.0f, depth); }
                        gfx.setBones(D.me.data(), (int)D.me.size(), nullptr, &D.hands); person.drawBody(gfx, 1.0f, depth);
                    };
                    const auto set = [&](bool depth) {
                        Material m; m.roughness = .85f; m.detailStrength = 0; gfx.setMaterial(m);
                        gfx.drawStatic(box, matScale(Vec3(24, .1f, 24)) * matTranslate(Vec3(0, -.05f, 0)), Vec3(.30f, .30f, .31f), depth);
                        if (down) return;
                        const Vec3 b = normalizeSafe(Vec3(fw.x, 0, fw.z), Vec3(0, 0, 1)) * 7.0f;
                        gfx.drawStatic(box, matScale(Vec3(18, 5.5f, .3f)) * matFromQuatPos(Quat::rotY(std::atan2(b.x, b.z)), Vec3(0, 0, 0)) * matTranslate(b + Vec3(0, 2.7f, 0)), Vec3(.34f, .33f, .32f), depth);
                    };
                    for (int s = 0; s < kShadowCascades; ++s) { gfx.beginShadowPass(s); people(true); }
                    gfx.prepareSpotShadows(eye);
                    gfx.beginDepthPrepass(); set(true); people(true); gfx.endDepthPrepass();
                    gfx.beginScenePass(); gfx.drawSky(); set(false); people(false);
                    gfx.present(false, t == 0 && k < 14 ? .25f : 1 / 60.f);
                }
                std::vector<uint8_t> px;
                if (!gfx.device()->readPixels(gfx.device()->backbuffer(), px)) continue;
                for (size_t q = 0; q + 3 < px.size(); q += 4) { std::swap(px[q], px[q + 2]); px[q + 3] = 255; }
                Gdiplus::Bitmap im(win.width(), win.height(), win.width() * 4, PixelFormat32bppRGB, px.data());
                g.DrawImage(&im, Gdiplus::Rect(t * T, (INT)v * T, T - 2, T - 2));
                wchar_t s[64]; swprintf_s(s, L"%.0f ms %d%s", f.t * 1000, (int)f.phase[h], i == F.impact ? L" HIT" : L"");
                g.DrawString(s, -1, &font, Gdiplus::PointF((float)(t * T + 3), (float)((INT)v * T + 2)), &ink);
            }
            std::string file = st; for (char& ch : file) if (ch == '+') ch = '_';
            sheet.Save(wide(out + "\\" + w + "_" + file + ".png").c_str(), &png, nullptr);
            std::printf("%s %s thrown %d impact frame %d\n", w.c_str(), st.c_str(), F.thrown, F.impact);
        }
        person.release(); other.release();
    }
    Gdiplus::GdiplusShutdown(tok); box.release(); gfx.shutdown(); win.destroy();
    return 0;
}
