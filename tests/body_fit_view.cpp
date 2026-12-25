// =============================================================================
//  body_fit_view.cpp - the row of people, each wearing one of the two meshes
//  there are, drawn by the shaders textures.md proposes.
//
//  body_fit_logic has the numbers; this is for the eye. Sheets go to
//  build_skel_mesh\shots\fit_*.png. One subject at a time, so they can run side
//  by side:
//
//    body_fit_view row        everybody from the front, the side and in a stride
//    body_fit_view faces      every head at one size, front, three quarters, side
//    body_fit_view plain      the same heads without beard, creases and pores: a
//                             child in a grown face's paint cannot be judged
//    body_fit_view limbs      hands and feet close up
//    body_fit_view checker    the row and the heads in a numbered checker, and
//                             the checker itself: build_skel_mesh\checker\...
//    body_fit_view zones      a two year old, an eight year old and a grown one in
//                             that checker, drawn the same height
//    body_fit_view paths      matrices beside the refitted mesh, and what differs
//
//  Needs the patched copy of the shaders beside the exe first:
//    node tests\body_fit_shaders.js
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MP /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        /DPM_SHADER_DIR=L\"C:/projects/person/build_skel_mesh/shaders/\"
//        tests\body_fit_view.cpp src\anim\BodyFit.cpp src\anim\Skeleton.cpp src\anim\BodyPlan.cpp
//        src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//        src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//        src\render\SSAO.cpp src\render\Shadows.cpp src\render\Surface.cpp src\render\Png.cpp
//        src\render\Jpeg.cpp src\render\MeshBuilder.cpp src\render\DevUI.cpp
//        /Fobuild_skel_mesh\tobj\ /Fe:build_skel_mesh\body_fit_view.exe
//        /link user32.lib gdi32.lib gdiplus.lib
// =============================================================================
#include <algorithm>
#include <cstring>
#include <memory>
#include "body_fit_row.h"
#include "body_fit_zones.h"
#include "../src/core/Window.h"
#include "../src/render/Renderer.h"
#include "../src/render/Shadows.h"
#include "../src/render/Surface.h"
#include "../src/render/Png.h"
#pragma warning(push, 0)
#include <objidl.h>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#pragma warning(pop)

using namespace pm;

static std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
static const CLSID kPng = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };

// ---------------------------------------------------------------------------
struct Look {                       // one resident, ready to draw
    FitMesh cpu;                    // the level of detail it is drawn at
    GpuMesh body, head;
    SurfaceTexture bodyMaps, headMaps, bodyCheck, headCheck;
    SurfaceTexture plain;           // the head without what only a grown one has: beard, creases, pores
};
enum class Skin { Own, Checker, Plain };

class Scene {
public:
    int width = 0, height = 0;
    bool open(int w, int h) {
        width = w; height = h;
        if (!m_win.create(L"body fit", w, h)) return false;
        ShowWindow(m_win.hwnd(), SW_HIDE);
        if (!gfx.init(m_win.hwnd(), m_win.width(), m_win.height())) {
            std::printf("  no pictures: %s\n", gfx.lastError().c_str());
            return false;
        }
        Gdiplus::GdiplusStartupInput in;
        Gdiplus::GdiplusStartup(&m_gdi, &in, nullptr);
        ref.build();
        SimpleMeshData md;
        MeshBuilder::buildBox(Vec3(0.5f), Vec3(1, 1, 1), md);
        m_box = gfx.createSimpleMesh(md.verts, md.idx);
        CreateDirectoryA(shots().c_str(), nullptr);
        m_open = true;
        return true;
    }
    ~Scene() {
        if (!m_open) return;
        for (auto& l : m_looks) if (l) { l->body.release(); l->head.release(); l->bodyMaps.release(); l->headMaps.release(); l->bodyCheck.release(); l->headCheck.release(); l->plain.release(); }
        for (GpuMesh& m : m_own) m.release();
        m_box.release();
        gfx.shutdown();
        m_win.destroy();
        Gdiplus::GdiplusShutdown(m_gdi);
    }
    static std::string shots() { return "build_skel_mesh\\shots"; }

    // 0 = the man, 1 = the woman.
    Look& look(int i, int lod) {
        if (!m_looks[i]) {
            m_looks[i] = std::make_unique<Look>();
            Look& l = *m_looks[i];
            const std::string name = i ? "woman" : "man", dir = "assets\\character";
            if (!residentMesh(dir, name, lod, l.cpu)) { std::printf("  %s is not here\n", name.c_str()); return l; }
            l.body = gfx.createSkinMesh(l.cpu.body.verts, l.cpu.body.idx);
            l.head = gfx.createSkinMesh(l.cpu.head.verts, l.cpu.head.idx);
            maps(dir + "\\" + name + "\\body", l.bodyMaps);
            maps(dir + "\\" + name + "\\head", l.headMaps);
        }
        return *m_looks[i];
    }
    void maps(const std::string& dir, SurfaceTexture& out) {
        SurfaceMaps m; std::string err;
        m.tilesPerMetre = 1.0f;
        if (!findSurfaceMaps(dir, m, err)) { std::printf("  %s\n", err.c_str()); return; }
        m.tilesPerMetre = -1.0f;                    // its own unwrap, as Soldier::load has it
        if (!out.load(gfx.device(), gfx.context(), m, err)) std::printf("  %s\n", err.c_str());
    }

    struct Actor { const GpuMesh *body, *head; const SurfaceTexture *bodyMaps, *headMaps; std::vector<Mat4> bones; };
    std::vector<Actor> actors;
    void wear(int woman, int lod, const FitPerson& p, const Pose& pose, Skin skin = Skin::Own) {
        Look& l = look(woman, lod);
        BodyFit f;
        f.build(ref, p.rig, l.cpu.marks);
        Actor a = { &l.body, &l.head, skin == Skin::Checker ? &l.bodyCheck : &l.bodyMaps,
                    skin == Skin::Checker ? &l.headCheck : skin == Skin::Plain ? &l.plain : &l.headMaps, {} };
        f.palette(pose, a.bones);
        actors.push_back(std::move(a));
    }
    // The same person by the other path: the mesh moved, their own rig.
    void wearRefitted(int woman, int lod, const FitPerson& p, const Pose& pose) {
        Look& l = look(woman, lod);
        BodyFit f;
        f.build(ref, p.rig, l.cpu.marks);
        SkinMeshData b = l.cpu.body, h = l.cpu.head;
        refitMesh(f, b.verts, b.idx);
        refitMesh(f, h.verts, h.idx);
        m_own.push_back(gfx.createSkinMesh(b.verts, b.idx));
        m_own.push_back(gfx.createSkinMesh(h.verts, h.idx));
        Actor a = { &m_own[m_own.size() - 2], &m_own[m_own.size() - 1], &l.bodyMaps, &l.headMaps, {} };
        pose.skinningMatrices(p.rig.skel, a.bones);
        actors.push_back(std::move(a));
    }

    // A long lens: `tall` metres from the bottom of the picture to the top.
    // Close-ups from just under two metres: the depth the shadows and the
    // occlusion read is a half float, and at six metres it comes in 4 mm steps.
    void frame(const Vec3& focus, float tall, float angle, float lift = 0.0f) {
        const float dist = tall < 0.6f ? 1.95f : tall * 6.0f;
        m_focus = focus;
        m_eye = focus + Vec3(std::sin(angle) * dist, lift * dist, std::cos(angle) * dist);
        m_fov = 2.0f * std::atan(0.5f * tall / dist);
        m_dist = dist;
    }
    bool shot(const std::string& name) {
        m_win.beginFrame();
        m_win.pumpMessages();
        gfx.post().dof = false;
        gfx.post().motionBlur = false;
        gfx.post().grain = 0.0f;
        for (int i = 0; i < (m_warm ? 8 : 40); ++i) draw();
        m_warm = true;
        const std::string path = shots() + "\\" + name + ".bmp";
        const bool ok = gfx.saveScreenshot(wide(path).c_str());
        actors.clear();
        return ok;
    }
    bool floor = true;
    HumanRig ref;
    Renderer gfx;

private:
    void drawAll(bool depth) {
        if (floor && !gfx.inDepthPrepass() && depth) { /* the floor casts nothing */ }
        else if (floor) {
            if (!depth) gfx.setMaterial(Materials::concrete());
            gfx.setSurface(nullptr);
            gfx.drawStatic(m_box, matScale(Vec3(60, 0.02f, 60)) * matTranslate(Vec3(0, -0.01f, 0)), Vec3(0.42f, 0.43f, 0.45f), depth);
        }
        for (const Actor& a : actors) {
            gfx.setBones(a.bones.data(), (int)a.bones.size());
            gfx.setSurface(a.bodyMaps);
            gfx.drawSkinned(*a.body, Vec3(1, 1, 1), depth);
            gfx.setSurface(a.headMaps);
            gfx.drawSkinned(*a.head, Vec3(1, 1, 1), depth);
            gfx.setSurface(nullptr);
        }
    }
    void draw() {
        const float aspect = (float)m_win.width() / (float)std::max(1, m_win.height());
        const Vec3 fwd = normalize(m_focus - m_eye), rgt = normalizeSafe(cross(Vec3(0, 1, 0), fwd), Vec3(1, 0, 0)), up = cross(fwd, rgt);
        // The light comes with the camera, from over its left shoulder.
        const Vec3 sun = normalize(fwd * -0.62f - rgt * 0.50f + Vec3(0, 0.62f, 0));
        const float nearZ = std::max(0.1f, m_dist - (m_dist < 2.0f ? 1.0f : 4.0f)), farZ = m_dist + (m_dist < 2.0f ? 1.0f : 6.0f);
        CascadeView cv;
        cv.camPos = m_eye; cv.camFwd = fwd; cv.camRight = rgt; cv.camUp = up;
        cv.tanHalfFovY = std::tan(m_fov * 0.5f);
        cv.aspect = aspect; cv.nearZ = nearZ; cv.farZ = farZ; cv.lightDir = sun;
        gfx.fitShadowCascades(cv);
        FrameConstants fc;
        fc.viewProj = matLookAtLH(m_eye, m_focus, Vec3(0, 1, 0)) * matPerspectiveLH(m_fov, aspect, nearZ, 300.0f);
        fc.camPos[0] = m_eye.x; fc.camPos[1] = m_eye.y; fc.camPos[2] = m_eye.z; fc.camPos[3] = 0.1f;     // eyes open
        fc.lightDir[0] = sun.x; fc.lightDir[1] = sun.y; fc.lightDir[2] = sun.z; fc.lightDir[3] = 0.80f;
        fc.lightColor[0] = 1.05f; fc.lightColor[1] = 0.98f; fc.lightColor[2] = 0.90f; fc.lightColor[3] = 0.85f;
        fc.fog[0] = 400.0f; fc.fog[1] = 2200.0f;
        fc.sky[0] = 0.56f; fc.sky[1] = 0.62f; fc.sky[2] = 0.70f;
        fc.camRight[0] = rgt.x; fc.camRight[1] = rgt.y; fc.camRight[2] = rgt.z; fc.camRight[3] = cv.tanHalfFovY * aspect;
        fc.camUp[0] = up.x; fc.camUp[1] = up.y; fc.camUp[2] = up.z; fc.camUp[3] = cv.tanHalfFovY;
        fc.camFwd[0] = fwd.x; fc.camFwd[1] = fwd.y; fc.camFwd[2] = fwd.z;
        gfx.setFrameConstants(fc);
        gfx.clearLights();
        for (int c = 0; c < kShadowCascades; ++c) { gfx.beginShadowPass(c); drawAll(true); }
        gfx.beginDepthPrepass();
        drawAll(true);
        gfx.endDepthPrepass();
        gfx.beginScenePass();
        gfx.drawSky();
        drawAll(false);
        gfx.present(false, 1.0f / 60.0f);
    }

    Window m_win;
    ULONG_PTR m_gdi = 0;
    GpuMesh m_box;
    std::vector<GpuMesh> m_own;
    std::unique_ptr<Look> m_looks[2];
    Vec3 m_focus, m_eye;
    float m_fov = 0.2f, m_dist = 6.0f;
    bool m_open = false, m_warm = false;
};

// ---------------------------------------------------------------------------
struct Tile { std::string file, caption; };
static void sheet(const std::string& name, const std::vector<Tile>& tiles, int across, int tw, int th) {
    const int rows = ((int)tiles.size() + across - 1) / across;
    Gdiplus::Bitmap out(tw * across, th * rows, PixelFormat24bppRGB);
    Gdiplus::Graphics g(&out);
    g.Clear(Gdiplus::Color(40, 40, 44));
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
    Gdiplus::Font font(L"Consolas", 10.5f, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush ink(Gdiplus::Color(255, 255, 255)), back(Gdiplus::Color(140, 0, 0, 0));
    for (size_t i = 0; i < tiles.size(); ++i) {
        const int x = ((int)i % across) * tw, y = ((int)i / across) * th;
        Gdiplus::Bitmap pic(wide(Scene::shots() + "\\" + tiles[i].file + ".bmp").c_str());
        g.DrawImage(&pic, x, y, tw - 2, th - 2);
        if (tiles[i].caption.empty()) continue;
        g.FillRectangle(&back, x, y, tw - 2, 18);
        g.DrawString(wide(tiles[i].caption).c_str(), -1, &font, Gdiplus::PointF((float)x + 2.0f, (float)y), &ink);
    }
    const std::string path = Scene::shots() + "\\" + name + ".png";
    out.Save(wide(path).c_str(), &kPng, nullptr);
    std::printf("  sheet  %s\n", path.c_str());
}

static bool isWoman(const FitPerson& p) { return p.who.female > 0.5f; }

// Arms a little out of the trousers.
static Pose standPose(const HumanRig& r, const Vec3& at, float yaw = 0.0f) {
    Pose p = bindPose(r, at, yaw);
    for (int i = 0; i < 2; ++i) p.localRot[(size_t)r.upperarm[i]] = Quat::rotZ((i == 0 ? -1.0f : 1.0f) * 10.0f * DEG2RAD);
    p.computeWorld(r.skel);
    return p;
}

// ---------------------------------------------------------------------------
// The checker, on the unwrap itself: painted, saved for the eye, and loaded.
static void checkerFor(Scene& s, int woman, int lod) {
    Look& l = s.look(woman, lod);
    for (int part = 0; part < 2; ++part) {
        const std::string who = woman ? "woman" : "man", p = part ? "head" : "body";
        SurfaceMaps m; std::string err; PngImage png;
        if (!findSurfaceMaps("assets\\character\\" + who + "\\" + p, m, err) || !loadPng(m.albedo, png, err)) { std::printf("  %s\n", err.c_str()); return; }
        std::vector<uint8_t> px;
        const SkinMeshData& d = part ? l.cpu.head : l.cpu.body;
        paintZones(d.verts, d.idx, png.width, png.height, 64, px);
        for (size_t i = 0; i < px.size(); i += 4) std::swap(px[i], px[i + 2]);
        const std::string dir = "build_skel_mesh\\checker\\" + who + "_" + p + "_lod" + std::to_string(lod);
        CreateDirectoryA("build_skel_mesh\\checker", nullptr);
        CreateDirectoryA(dir.c_str(), nullptr);
        {
            Gdiplus::Bitmap b(png.width, png.height, png.width * 4, PixelFormat32bppRGB, px.data());
            b.Save(wide(dir + "\\zones_Color.png").c_str(), &kPng, nullptr);
        }
        std::printf("  checker %s\\zones_Color.png, %d x %d, squares of 64\n", dir.c_str(), png.width, png.height);
        s.maps(dir, part ? l.headCheck : l.bodyCheck);
    }
}

// The head's own unwrap painted plain: one skin, lips, thin brows; eyes, mouth
// and hair keep what they had. Only to judge the shape by.
static void plainFor(Scene& s, int woman) {
    Look& l = s.look(woman, 0);
    const std::string who = woman ? "woman" : "man";
    SurfaceMaps m; std::string err; PngImage png;
    if (!findSurfaceMaps("assets\\character\\" + who + "\\head", m, err) || !loadPng(m.albedo, png, err)) { std::printf("  %s\n", err.c_str()); return; }
    std::vector<uint8_t> px = png.rgba;
    const std::vector<uint8_t> was = png.rgba;
    const HeadMarks& mk = l.cpu.marks;
    const float kx = woman ? 0.900f : 0.950f, k = woman ? 1.030f : 1.085f;     // stretch() in forge/lib/portrait/head.h
    const SkinMeshData& d = l.cpu.head;
    for (size_t t = 0; t + 2 < d.idx.size(); t += 3) {
        const SkinVertex* v[3] = { &d.verts[d.idx[t]], &d.verts[d.idx[t + 1]], &d.verts[d.idx[t + 2]] };
        if (v[0]->mat[3] != 104 && v[0]->mat[3] != 105 && v[0]->mat[3] != 107 && v[0]->mat[3] != 108) continue;
        float x[3], y[3];
        for (int i = 0; i < 3; ++i) { x[i] = v[i]->uv[0] * (float)png.width - 0.5f; y[i] = v[i]->uv[1] * (float)png.height - 0.5f; }
        const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
        if (std::fabs(area) < 1.0e-6f) continue;
        const int x0 = std::max(0, (int)std::min({ x[0], x[1], x[2] }) - 1), x1 = std::min(png.width - 1, (int)std::max({ x[0], x[1], x[2] }) + 2);
        const int y0 = std::max(0, (int)std::min({ y[0], y[1], y[2] }) - 1), y1 = std::min(png.height - 1, (int)std::max({ y[0], y[1], y[2] }) + 2);
        for (int py = y0; py <= y1; ++py) for (int pxl = x0; pxl <= x1; ++pxl) {
            const float fx = (float)pxl, fy = (float)py;
            const float b0 = ((x[1] - fx) * (y[2] - fy) - (x[2] - fx) * (y[1] - fy)) / area, b1 = ((x[2] - fx) * (y[0] - fy) - (x[0] - fx) * (y[2] - fy)) / area;
            const float b2 = 1.0f - b0 - b1;
            if (std::min({ b0, b1, b2 }) < -0.6f) continue;
            const Vec3 p = v[0]->pos * b0 + v[1]->pos * b1 + v[2]->pos * b2;
            const Vec3 q((std::fabs(p.x)) * 1000.0f / kx, (p.y - mk.eyeY) * 1000.0f / k, p.z * 1000.0f / k);     // mm from the eye line
            const size_t o = ((size_t)py * (size_t)png.width + (size_t)pxl) * 4;
            const Vec3 old((float)was[o], (float)was[o + 1], (float)was[o + 2]);
            const float dx = (q.x - 31.7f) / 17.0f, dy = q.y / 8.0f;
            const bool eye = dx * dx + dy * dy < 1.0f && q.z > 55.0f;
            const bool inside = p.z < 0.080f * k && std::fabs(q.y + 62.0f) < 16.0f && q.x < 26.0f && q.z > 20.0f;   // teeth and tongue
            const bool scalp = dot(old, Vec3(0.33f)) < 70.0f && q.y > 25.0f;
            if (eye || inside || scalp) continue;
            Vec3 c(214, 164, 140);
            if (q.z > 30.0f) c = lerp(c, Vec3(222, 142, 122), 0.35f * std::exp(-sq((q.x - 42.0f) / 17.0f) - sq((q.y + 36.0f) / 17.0f)));
            const float seam = -63.5f, up = q.y - seam;
            const float half = 25.0f, lx = q.x / half;
            const float edge = up > 0.0f ? 7.0f * (1.0f - lx * lx) : -8.5f * (1.0f - lx * lx);
            if (lx < 1.0f && q.z > 60.0f) c = lerp(c, Vec3(196, 112, 108), smoothstep01(1.25f - std::fabs(up / (edge + (up > 0 ? 0.01f : -0.01f)))));
            const float bx = (q.x - 34.0f) / 20.0f, by = (q.y - (17.0f + 3.0f * (1.0f - bx * bx))) / 2.6f;
            if (std::fabs(bx) < 1.2f && q.z > 45.0f) c = lerp(c, Vec3(140, 96, 74), 0.75f * std::exp(-by * by) * smoothstep01((1.2f - std::fabs(bx)) * 3.0f));
            px[o] = (uint8_t)c.x; px[o + 1] = (uint8_t)c.y; px[o + 2] = (uint8_t)c.z;
        }
    }
    for (size_t i = 0; i < px.size(); i += 4) std::swap(px[i], px[i + 2]);
    const std::string dir = "build_skel_mesh\\plain_" + who;
    CreateDirectoryA(dir.c_str(), nullptr);
    {
        Gdiplus::Bitmap b(png.width, png.height, png.width * 4, PixelFormat32bppRGB, px.data());
        b.Save(wide(dir + "\\plain_Color.png").c_str(), &kPng, nullptr);
    }
    s.maps(dir, l.plain);
}

// ---------------------------------------------------------------------------
static void rowSheet(Scene& s, const std::vector<FitPerson>& row, const std::string& name, bool checker) {
    std::vector<FitPerson> sorted;
    for (int w = 0; w < 2; ++w) for (const FitPerson& p : row) if (isWoman(p) == (w == 1)) sorted.push_back(p);
    const size_t half = sorted.size() / 2;
    const float tall = 2.25f, across = tall * (float)s.width / (float)s.height, gap = across / (float)half;
    for (int view = 0; view < (checker ? 1 : 3); ++view) {       // front, side, stride from the side
        std::vector<Tile> tiles;
        for (int w = 0; w < 2; ++w) {
            for (size_t i = 0; i < half; ++i) {
                const FitPerson& p = sorted[(size_t)w * half + i];
                const Vec3 at((((float)i + 0.5f) / (float)half - 0.5f) * across * -1.0f, 0, 0);
                const float yaw = view == 0 ? 0.0f : -PI * 0.5f;
                s.wear(w, 1, p, view == 2 ? stridePose(p.rig, 1.0f, at, yaw) : standPose(p.rig, at, yaw), checker ? Skin::Checker : Skin::Own);
            }
            (void)gap;
            s.frame(Vec3(0, tall * 0.5f - 0.10f, 0), tall, 0.0f);
            const char* v[3] = { "front", "side", "stride" };
            const std::string file = name + "_" + v[view] + (w ? "_f" : "_m");
            s.shot(file);
            std::string who = w ? "women " : "men ";
            for (size_t i = 0; i < half; ++i) who += "| " + sorted[(size_t)w * half + i].name + " ";
            tiles.push_back({ file, who });
        }
        const char* v[3] = { "front", "side", "stride" };
        sheet(name + "_" + v[view], tiles, 1, s.width, s.height);
    }
}

static Vec3 headCentre(const HumanRig& r) { return Vec3(0, lerpf(r.plan.headY, r.plan.height, 0.42f), 0.01f); }

static void facesSheet(Scene& s, const std::vector<FitPerson>& row, Skin skin) {
    const bool checker = skin == Skin::Checker;
    const std::string kind = checker ? "checker_faces_" : skin == Skin::Plain ? "plain_" : "faces_";
    for (int w = 0; w < 2; ++w) {
        std::vector<Tile> tiles;
        std::vector<FitPerson> who;
        for (const FitPerson& p : row) if (isWoman(p) == (w == 1) && (p.who.age < 20.0f || std::fabs(p.rig.height - 1.76f) < 0.01f)) who.push_back(p);
        for (int view = 0; view < (checker ? 1 : 3); ++view)
            for (const FitPerson& p : who) {
                s.wear(w, 0, p, bindPose(p.rig), skin);
                const float angle[3] = { 0.0f, 0.65f, PI * 0.5f };
                // Every head the same size in the picture: a face, not a height.
                s.frame(headCentre(p.rig), 1.55f * (p.rig.height - p.rig.plan.headY), angle[view]);
                std::string file = "fit_" + kind + p.name + std::to_string(view);
                std::replace(file.begin(), file.end(), ' ', '_');
                s.shot(file);
                tiles.push_back({ file, p.name });
            }
        sheet("fit_" + kind + (w ? "f" : "m"), tiles, (int)who.size(), 220, 260);
    }
}

// The checker close enough to read: a small child and a grown person drawn the
// same height, so squares can be compared, with the number of the zone in each.
static void zonesSheet(Scene& s, const std::vector<FitPerson>& row) {
    std::vector<Tile> tiles;
    std::vector<FitPerson> who;
    for (const char* n : { "2 y m", "8 y m", "1.76 m", "2 y f", "8 y f", "1.76 f" }) for (const FitPerson& p : row) if (p.name == n) who.push_back(p);
    for (int view = 0; view < 2; ++view)
        for (const FitPerson& p : who) {
            s.wear(isWoman(p) ? 1 : 0, 1, p, bindPose(p.rig), Skin::Checker);
            s.frame(Vec3(0, p.rig.height * 0.5f, 0), p.rig.height * 1.06f, view ? PI : 0.0f);
            std::string file = "fit_zones_" + p.name + std::to_string(view);
            std::replace(file.begin(), file.end(), ' ', '_');
            s.shot(file);
            tiles.push_back({ file, p.name });
        }
    sheet("fit_zones", tiles, (int)who.size(), 440, 860);
}
static void limbsSheet(Scene& s, const std::vector<FitPerson>& row) {
    std::vector<Tile> tiles;
    std::vector<FitPerson> who;
    for (const FitPerson& p : row) if (p.name == "2 y m" || p.name == "4 y f" || p.name == "8 y m" || p.name == "12 y f" || p.name == "1.50 f" || p.name == "1.76 m" || p.name == "2.05 m") who.push_back(p);
    for (int view = 0; view < 4; ++view)
        for (const FitPerson& p : who) {
            const HumanRig& r = p.rig;
            const Pose pose = view == 3 ? stridePose(r, 1.0f) : standPose(r, Vec3(0, 0, 0));
            s.wear(isWoman(p) ? 1 : 0, 0, p, pose);
            const float hand = r.plan.hand, foot = r.plan.ballZ;
            if (view < 2) s.frame((pose.worldPos[(size_t)r.hand[1]] + pose.worldPos[(size_t)r.handEnd[1]]) * 0.5f, hand * 2.9f, view ? PI * 0.5f : 0.0f);
            else s.frame(Vec3(pose.worldPos[(size_t)r.foot[1]].x * (view == 3 ? 0.0f : 0.5f), foot * 0.55f, view == 3 ? 0.0f : foot * 0.4f), foot * (view == 3 ? 9.0f : 3.6f), view == 3 ? PI * 0.5f : 0.6f, view == 3 ? 0.02f : 0.25f);
            std::string file = "fit_limb_" + p.name + std::to_string(view);
            std::replace(file.begin(), file.end(), ' ', '_');
            s.shot(file);
            tiles.push_back({ file, p.name });
        }
    sheet("fit_limbs", tiles, (int)who.size(), 280, 330);
}

static void pathsSheet(Scene& s, const std::vector<FitPerson>& row) {
    std::vector<Tile> tiles;
    std::vector<FitPerson> who;
    for (const FitPerson& p : row) if (p.name == "2 y m" || p.name == "6 y f" || p.name == "12 y m" || p.name == "1.50 f") who.push_back(p);
    for (int view = 0; view < 2; ++view)
        for (const FitPerson& p : who) {
            const Pose pose = stridePose(p.rig, 1.0f);
            std::string file[2];
            for (int k = 0; k < 2; ++k) {
                if (k) s.wearRefitted(isWoman(p) ? 1 : 0, 0, p, pose); else s.wear(isWoman(p) ? 1 : 0, 0, p, pose);
                if (view) s.frame(pose.worldPos[(size_t)p.rig.neck] + Vec3(0, 0.02f, 0), 0.45f * p.rig.plan.at(BodyZone::Head).y, 0.8f);
                else s.frame(Vec3(0, p.rig.height * 0.5f, 0), p.rig.height * 1.15f, 0.8f);
                file[k] = "fit_path_" + p.name + std::to_string(view) + (k ? "_mesh" : "_card");
                std::replace(file[k].begin(), file[k].end(), ' ', '_');
                s.shot(file[k]);
                tiles.push_back({ file[k], p.name + (k ? ", refitted mesh" : ", matrices") });
            }
            // What differs, as a share of the pixels that differ visibly.
            Gdiplus::Bitmap a(wide(Scene::shots() + "\\" + file[0] + ".bmp").c_str()), b(wide(Scene::shots() + "\\" + file[1] + ".bmp").c_str());
            int bad = 0, all = 0;
            for (UINT y = 0; y < a.GetHeight(); ++y) for (UINT x = 0; x < a.GetWidth(); ++x) {
                Gdiplus::Color c, d;
                a.GetPixel((INT)x, (INT)y, &c); b.GetPixel((INT)x, (INT)y, &d);
                ++all;
                if (std::abs((int)c.GetG() - (int)d.GetG()) > 24) ++bad;
            }
            std::printf("  %-8s %s: %.2f%% of the picture differs\n", p.name.c_str(), view ? "head and neck" : "whole body   ", 100.0 * bad / all);
        }
    sheet("fit_paths", tiles, (int)who.size() * 2, 230, 300);
}

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "all";
    const auto want = [&](const char* s) { return what == "all" || what == s; };
    const std::vector<FitPerson> row = fitRow();
    if (want("row")) { Scene s; if (!s.open(1680, 460)) return 0; rowSheet(s, row, "fit_row", false); }
    if (want("faces")) { Scene s; if (!s.open(440, 520)) return 0; s.floor = false; facesSheet(s, row, Skin::Own); }
    if (want("plain")) { Scene s; if (!s.open(440, 520)) return 0; s.floor = false; for (int w = 0; w < 2; ++w) plainFor(s, w); facesSheet(s, row, Skin::Plain); }
    if (want("limbs")) { Scene s; if (!s.open(560, 660)) return 0; limbsSheet(s, row); }
    if (want("paths")) { Scene s; if (!s.open(460, 600)) return 0; pathsSheet(s, row); }
    if (want("checker")) {
        { Scene s; if (!s.open(1680, 460)) return 0; for (int w = 0; w < 2; ++w) checkerFor(s, w, 1); rowSheet(s, row, "fit_checker_row", true); }
        { Scene s; if (!s.open(440, 520)) return 0; s.floor = false; for (int w = 0; w < 2; ++w) checkerFor(s, w, 0); facesSheet(s, row, Skin::Checker); }
    }
    if (want("zones")) { Scene s; if (!s.open(600, 1170)) return 0; s.floor = false; for (int w = 0; w < 2; ++w) checkerFor(s, w, 1); zonesSheet(s, row); }
    return 0;
}
