// =============================================================================
//  body_stage.h - one set of places to fall over in, and a camera to see it.
//
//  Header only. Every body test stands on the same stage, so a fall measured
//  by one session and photographed by another is the same fall:
//
//      flat        an open floor
//      kerb        15 cm up, 1.5 m ahead
//      steps       eight steps, 17 cm down and 29 cm along each, from a landing
//      wall        3 m high, its face 0.6 m ahead
//      rail        a hand rail 1 m up, 0.6 m ahead
//      slope35     a 35 degree slope down from 3.5 m
//      slope10     a 10 degree slope down from 1.2 m
//      drop15, drop35, drop80   platforms 1.5, 3.5 and 8 m high, edge 0.5 m ahead
//
//  Each is a Spot: where a person stands and which way they face (always +Z)
//  for the thing to be in front of them. The geometry is in a StaticWorld (the
//  kerb and the steps are in its edge list too) and the pictures draw that same
//  StaticWorld, so what is seen is what was collided with.
//
//  1. Numbers only - no window, no renderer, nothing extra to link:
//
//      #include "body_stage.h"
//      BodyStage st;                     // st.addBox(...) for anything of your own
//      st.build();                       // or st.build(Vec3(1000, 0, 1000))
//      ActiveBody b;  b.init(rig, phys, st.phys);
//      ... st.phys.step(1.0f / 60.0f);
//
//  2. With pictures: define BODY_STAGE_PICTURES before the include and add
//     these to the cl line in the test's header (body_core_view.cpp has it whole):
//
//        /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//        src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp
//        src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//        src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//        src\render\MeshBuilder.cpp
//        /link user32.lib gdi32.lib gdiplus.lib
//
//      StagePictures pic;
//      pic.open(st);                     // the window stays hidden
//      pic.begin("kerb_trip", 4);        // a sheet, four pictures across
//      loop at 1/60 s:  st.phys.step(dt); body.writePose(pose);
//          if (it is time) { pic.look(focus, 4.0f, 1.2f, 1.9f);
//                            pic.actor(pose, rig.scale);
//                            pic.shot("0.35 s, 4.1 m/s"); }
//      pic.end();
//
//     writes <exe's folder>\shots\kerb_trip_00.bmp, _01.bmp ... and
//     <exe's folder>\shots\kerb_trip.png, the contact sheet with the captions.
//     play() below does the loop as well.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
#include "../src/phys/World.h"
#include "../src/anim/Skeleton.h"
#include "../src/body/ActiveBody.h"

namespace pm {

struct Spot { Vec3 at; float yaw = 0.0f; };

class BodyStage {
public:
    StaticWorld world;
    PhysWorld   phys;
    Vec3 origin;
    Spot flat, kerb, stepsTop, stepsFoot, wall, rail, slope35, slope10, drop15, drop35, drop80;

    static constexpr float kKerbZ = 1.5f, kKerbH = 0.15f;          // from the kerb spot
    static constexpr int   kSteps = 8;
    static constexpr float kStepRise = 0.17f, kStepRun = 0.29f;
    static constexpr float kStepsHeight = kSteps * kStepRise;
    static constexpr float kStepsZ = 0.6f;                         // first edge, from stepsTop
    static constexpr float kWallZ = 0.6f, kWallTop = 3.0f;
    static constexpr float kRailZ = 0.6f, kRailY = 1.0f, kRailR = 0.022f;
    static constexpr float kEdgeZ = 0.5f;                          // slopes and drops, from their spots

    // Your own shapes, before build(): positions as if the stage were at the
    // origin, build() moves them with everything else.
    void addBox(const Vec3& centre, const Vec3& half) { m_own.push_back({ centre, half, Quat::identity() }); }
    void addTurnedBox(const Vec3& centre, const Vec3& half, const Quat& q) { m_own.push_back({ centre, half, q }); }
    void addEdge(const Vec3& a, const Vec3& b, float height) { m_edges.push_back({ a, b, height }); }

    // `workers` 0 = everything on this thread (what the budgets are measured on).
    void build(const Vec3& at = Vec3(0, 0, 0), int workers = 0) {
        origin = at;
        world.clear();
        world.setGround(at.y);
        const auto box = [&](const Vec3& c, const Vec3& h) { world.addBox(at + c, h); };
        const auto turned = [&](const Vec3& c, const Vec3& h, const Quat& q) { world.addOBox(at + c, h, q); };
        const auto edge = [&](const Vec3& a, const Vec3& b, float h) {
            StaticEdge e;
            e.a = at + a; e.b = at + b; e.height = h;
            world.addEdge(e);
        };
        flat.at = at;

        kerb.at = at + Vec3(10, 0, 0);
        box(Vec3(10, kKerbH * 0.5f, kKerbZ + 2.0f), Vec3(3, kKerbH * 0.5f, 2.0f));
        edge(Vec3(7, kKerbH, kKerbZ), Vec3(13, kKerbH, kKerbZ), kKerbH);

        // The landing, then a tread for every step but the last, which is the ground.
        stepsTop.at = at + Vec3(20, kStepsHeight, -kStepsZ);
        stepsFoot.at = at + Vec3(20, 0, kSteps * kStepRun + 0.8f);
        stepsFoot.yaw = PI;
        box(Vec3(20, kStepsHeight * 0.5f, -1.5f), Vec3(1.5f, kStepsHeight * 0.5f, 1.5f));
        edge(Vec3(18.5f, kStepsHeight, 0), Vec3(21.5f, kStepsHeight, 0), kStepRise);
        for (int i = 0; i + 1 < kSteps; ++i) {
            const float top = kStepsHeight - kStepRise * (float)(i + 1);
            box(Vec3(20, top * 0.5f, kStepRun * ((float)i + 0.5f)), Vec3(1.5f, top * 0.5f, kStepRun * 0.5f));
            edge(Vec3(18.5f, top, kStepRun * (float)(i + 1)), Vec3(21.5f, top, kStepRun * (float)(i + 1)), kStepRise);
        }

        wall.at = at + Vec3(30, 0, 0);
        box(Vec3(30, kWallTop * 0.5f, kWallZ + 0.15f), Vec3(2.5f, kWallTop * 0.5f, 0.15f));

        rail.at = at + Vec3(40, 0, 0);
        world.addCapsule(at + Vec3(38, kRailY, kRailZ), at + Vec3(42, kRailY, kRailZ), kRailR);
        for (int i = 0; i < 4; ++i) {
            const float x = 38.0f + 4.0f * (float)i / 3.0f;
            world.addCapsule(at + Vec3(x, 0, kRailZ), at + Vec3(x, kRailY, kRailZ), 0.018f);
        }

        const auto slope = [&](float x, float top, float deg, Spot& s) {
            const float a = deg * DEG2RAD, run = top / std::tan(a), len = top / std::sin(a);
            const Quat q = Quat::rotX(a);                       // +Z goes downhill
            const Vec3 mid(x, top * 0.5f, run * 0.5f);
            turned(mid - rotate(q, Vec3(0, 0.25f, 0)), Vec3(2.0f, 0.25f, len * 0.5f), q);
            box(Vec3(x, top * 0.5f, -1.5f), Vec3(2.0f, top * 0.5f, 1.5f));
            s.at = at + Vec3(x, top, -kEdgeZ);
        };
        slope(50, 3.5f, 35.0f, slope35);
        slope(60, 1.2f, 10.0f, slope10);

        const auto drop = [&](float x, float top, Spot& s) {
            box(Vec3(x, top * 0.5f, -2.5f), Vec3(2.0f, top * 0.5f, 2.5f));
            s.at = at + Vec3(x, top, -kEdgeZ);
        };
        drop(70, 1.5f, drop15);
        drop(80, 3.5f, drop35);
        drop(90, 8.0f, drop80);

        for (const Own& o : m_own) {
            if (std::fabs(o.q.w) > 0.999999f) box(o.c, o.h);
            else turned(o.c, o.h, o.q);
        }
        for (const OwnEdge& e : m_edges) edge(e.a, e.b, e.h);
        world.build();
        phys.init(&world, workers);
        // Six steps of 1/240 s, the world's own cap, are 25 ms: at 30 frames a
        // second a body would fall in slow motion. The game sets the same.
        phys.maxStepsPerFrame = 12;
    }

private:
    struct Own { Vec3 c, h; Quat q; };
    struct OwnEdge { Vec3 a, b; float h; };
    std::vector<Own> m_own;
    std::vector<OwnEdge> m_edges;
};

// A person standing at a spot in the bind pose, world transforms valid.
inline Pose standAt(const HumanRig& rig, const Spot& s) {
    Pose p;
    p.init(rig.skel);
    p.localPos[(size_t)rig.root] = s.at;
    p.localRot[(size_t)rig.root] = Quat::rotY(s.yaw);
    p.computeWorld(rig.skel);
    return p;
}

// The pose a frame of dt ago of someone moving at v: what takeOver() wants to
// see to start a body off with that speed.
inline Pose movedBack(const HumanRig& rig, const Pose& now, const Vec3& v, float dt) {
    Pose p = now;
    p.localPos[(size_t)rig.root] -= v * dt;
    p.computeWorld(rig.skel);
    return p;
}

} // namespace pm

// ===========================================================================
//  Pictures.
// ===========================================================================
#ifdef BODY_STAGE_PICTURES
#include "../src/core/Window.h"
#include "../src/render/Renderer.h"
#include "../src/render/MeshBuilder.h"
#include "../src/render/Shadows.h"
#pragma warning(push, 0)
#include <objidl.h>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#pragma warning(pop)

namespace pm {

class StagePictures {
public:
    int  width = 960, height = 720;         // of one picture
    bool drawParts = false;                 // the sixteen rigid parts instead of the skin
    bool drawProps = true;                  // rigid bodies that are nobody's part (a crate, a bonnet)

    // False when there is no window or no GPU to be had: the caller carries on
    // without pictures.
    bool open(BodyStage& stage, const std::string& folder = std::string()) {
        m_stage = &stage;
        if (!m_win.create(L"body stage", width, height)) return false;
        ShowWindow(m_win.hwnd(), SW_HIDE);
        if (!m_gfx.init(m_win.hwnd(), m_win.width(), m_win.height())) {
            std::printf("  no pictures: %s\n", m_gfx.lastError().c_str());
            m_win.destroy();
            return false;
        }
        Gdiplus::GdiplusStartupInput in;
        Gdiplus::GdiplusStartup(&m_gdi, &in, nullptr);

        m_ref.build();
        SkinMeshData body;
        MeshBuilder::buildCharacter(m_ref, body);
        m_skin = m_gfx.createSkinMesh(body.verts, body.idx);
        SimpleMeshData md;
        MeshBuilder::buildBox(Vec3(0.5f), Vec3(1, 1, 1), md);
        m_box = m_gfx.createSimpleMesh(md.verts, md.idx);
        ball(md);
        m_ball = m_gfx.createSimpleMesh(md.verts, md.idx);
        tube(md);
        m_tube = m_gfx.createSimpleMesh(md.verts, md.idx);
        tiles(md);
        m_tiles = m_gfx.createSimpleMesh(md.verts, md.idx);

        m_dir = folder;
        if (m_dir.empty()) {
            char exe[MAX_PATH] = {};
            GetModuleFileNameA(nullptr, exe, MAX_PATH);
            m_dir = exe;
            m_dir = m_dir.substr(0, m_dir.find_last_of("\\/")) + "\\shots";
        }
        CreateDirectoryA(m_dir.c_str(), nullptr);
        m_open = true;
        return true;
    }
    bool isOpen() const { return m_open; }

    ~StagePictures() { close(); }
    void close() {
        if (!m_open) return;
        m_open = false;
        m_skin.release(); m_box.release(); m_ball.release(); m_tube.release(); m_tiles.release();
        m_gfx.shutdown();
        m_win.destroy();
        Gdiplus::GdiplusShutdown(m_gdi);
    }

    // ---- a sheet ----
    void begin(const std::string& name, int across = 4) {
        m_name = name;
        m_across = across;
        m_tilesDone.clear();
        m_actors.clear();
    }

    // Camera: `dist` metres from the focus, `lift` metres above it, `angle`
    // round it (0 looks along -Z at a face, PI/2 from the person's right).
    void look(const Vec3& focus, float dist, float lift, float angle, float fovDeg = 42.0f) {
        m_focus = focus;
        m_eye = focus + Vec3(std::sin(angle) * dist, lift, std::cos(angle) * dist);
        m_fov = fovDeg * DEG2RAD;
    }

    // Somebody in the next picture. Cleared by shot().
    void actor(const Pose& p, float scale, const Vec3& tint = Vec3(1, 1, 1)) {
        Actor a;
        a.tint = tint;
        p.skinningMatrices(m_ref.skel, scale, a.bones);
        m_actors.push_back(std::move(a));
    }
    // A coloured dot, 5 cm: where a hand was sent, where it should have landed.
    void mark(const Vec3& at, const Vec3& colour, float size = 0.05f) { m_marks.push_back({ at, colour, size }); }

    // Draws it, writes the numbered BMP and keeps it for the sheet.
    bool shot(const std::string& caption) {
        if (!m_open) return false;
        m_win.beginFrame();
        m_win.pumpMessages();
        // A few frames of the same instant, for the exposure and the
        // antialiasing to settle: this is a photograph, not a film.
        m_gfx.post().dof = false;
        m_gfx.post().motionBlur = false;
        m_gfx.post().grain = 0.0f;
        for (int i = 0; i < (m_warm ? 6 : 40); ++i) draw();
        m_warm = true;
        char file[32];
        std::snprintf(file, sizeof file, "_%02d.bmp", (int)m_tilesDone.size());
        const std::string path = m_dir + "\\" + m_name + file;
        const bool ok = m_gfx.saveScreenshot(wide(path).c_str());
        m_tilesDone.push_back({ path, caption });
        m_actors.clear();
        m_marks.clear();
        return ok;
    }

    // Puts the sheet together. Returns its path.
    std::string end(int tileWidth = 480) {
        const std::string out = m_dir + "\\" + m_name + ".png";
        if (!m_open || m_tilesDone.empty()) return out;
        const int n = (int)m_tilesDone.size(), cols = std::min(m_across, n), rows = (n + cols - 1) / cols;
        const int tw = tileWidth, th = tileWidth * height / width;
        {
            Gdiplus::Bitmap sheet(tw * cols, th * rows, PixelFormat24bppRGB);
            Gdiplus::Graphics g(&sheet);
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
            Gdiplus::Font font(L"Consolas", 11.0f, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush ink(Gdiplus::Color(255, 255, 255)), back(Gdiplus::Color(150, 0, 0, 0));
            for (int i = 0; i < n; ++i) {
                const int x = (i % cols) * tw, y = (i / cols) * th;
                Gdiplus::Bitmap pic(wide(m_tilesDone[(size_t)i].file).c_str());
                g.DrawImage(&pic, x, y, tw - 2, th - 2);
                const std::wstring text = std::to_wstring(i) + L"  " + wide(m_tilesDone[(size_t)i].caption);
                g.FillRectangle(&back, x, y, tw - 2, 20);
                g.DrawString(text.c_str(), -1, &font, Gdiplus::PointF((float)x + 2.0f, (float)y + 1.0f), &ink);
            }
            const CLSID png = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
            sheet.Save(wide(out).c_str(), &png, nullptr);
        }
        std::printf("  sheet  %s\n", out.c_str());
        return out;
    }

    // The loop most tests want: fixed 1/60 s steps from 0 to the last of
    // `times`. `tick` runs before every step (goals, blows), `frame` before
    // every picture: it calls look() and actor() and returns the caption.
    void play(const std::string& name, const std::vector<float>& times, const std::function<void(float, float)>& tick,
              const std::function<std::string(float)>& frame, int across = 4) {
        begin(name, across);
        const float dt = 1.0f / 60.0f;
        size_t next = 0;
        for (int f = 0; next < times.size(); ++f) {
            const float t = (float)f * dt;
            while (next < times.size() && t >= times[next] - 1.0e-4f) {
                const std::string c = frame(t);
                shot(c);
                ++next;
            }
            if (next >= times.size()) break;
            tick(t, dt);
            m_stage->phys.step(dt);
        }
        end();
    }

    Renderer& gfx() { return m_gfx; }

private:
    struct Actor { std::vector<Mat4> bones; Vec3 tint; };
    struct Tile { std::string file, caption; };
    struct Mark { Vec3 at, colour; float size; };

    static std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

    static void tri(SimpleMeshData& m, const Vec3 p[3], const Vec3 n[3], const Vec3& col) {
        const uint32_t base = (uint32_t)m.verts.size();
        for (int k = 0; k < 3; ++k) {
            SimpleVertex v;
            v.pos = p[k]; v.nrm = n[k]; v.col = col;
            v.uv[0] = p[k].x; v.uv[1] = p[k].z;
            m.verts.push_back(v);
        }
        // A front face's geometric cross product points along its normal.
        const bool out = dot(cross(p[1] - p[0], p[2] - p[0]), n[0] + n[1] + n[2]) > 0.0f;
        m.idx.push_back(base); m.idx.push_back(base + (out ? 1u : 2u)); m.idx.push_back(base + (out ? 2u : 1u));
    }
    static void quad(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d,
                     const Vec3& na, const Vec3& nb, const Vec3& nc, const Vec3& nd, const Vec3& col) {
        const Vec3 p0[3] = { a, b, c }, n0[3] = { na, nb, nc }, p1[3] = { a, c, d }, n1[3] = { na, nc, nd };
        tri(m, p0, n0, col);
        tri(m, p1, n1, col);
    }
    static void ball(SimpleMeshData& m) {           // diameter 1
        m = SimpleMeshData();
        const int st = 10, sl = 16;
        const auto P = [&](int i, int j) {
            const float th = PI * (float)i / (float)st, ph = TWO_PI * (float)j / (float)sl;
            return Vec3(std::sin(th) * std::cos(ph), std::cos(th), std::sin(th) * std::sin(ph));
        };
        for (int i = 0; i < st; ++i)
            for (int j = 0; j < sl; ++j) {
                const Vec3 a = P(i, j), b = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1);
                if (i == 0) { const Vec3 p[3] = { a * 0.5f, b * 0.5f, c * 0.5f }, n[3] = { a, b, c }; tri(m, p, n, Vec3(1, 1, 1)); }
                else if (i == st - 1) { const Vec3 p[3] = { a * 0.5f, b * 0.5f, d * 0.5f }, n[3] = { a, b, d }; tri(m, p, n, Vec3(1, 1, 1)); }
                else quad(m, a * 0.5f, b * 0.5f, c * 0.5f, d * 0.5f, a, b, c, d, Vec3(1, 1, 1));
            }
    }
    static void tube(SimpleMeshData& m) {           // diameter 1, height 1
        m = SimpleMeshData();
        const int sl = 16;
        for (int j = 0; j < sl; ++j) {
            const float a0 = TWO_PI * (float)j / (float)sl, a1 = TWO_PI * (float)(j + 1) / (float)sl;
            const Vec3 n0(std::cos(a0), 0, std::sin(a0)), n1(std::cos(a1), 0, std::sin(a1)), h(0, 0.5f, 0);
            quad(m, n0 * 0.5f - h, n0 * 0.5f + h, n1 * 0.5f + h, n1 * 0.5f - h, n0, n0, n1, n1, Vec3(1, 1, 1));
        }
    }
    static void tiles(SimpleMeshData& m) {          // a floor of half metre squares: distances can be read off it
        m = SimpleMeshData();
        const int n = 48;
        const Vec3 up(0, 1, 0);
        for (int z = 0; z < n; ++z)
            for (int x = 0; x < n; ++x) {
                const Vec3 a((float)(x - n / 2) * 0.5f, 0, (float)(z - n / 2) * 0.5f);
                const float g = ((x + z) & 1) ? 0.30f : 0.36f;
                quad(m, a, a + Vec3(0.5f, 0, 0), a + Vec3(0.5f, 0, 0.5f), a + Vec3(0, 0, 0.5f), up, up, up, up,
                     Vec3(g, g * 1.02f, g * 1.06f));
            }
    }

    void drawBody(const RigidBody& b, const Vec3& tint, bool shadow) {
        const float d = b.radius * 2.0f;
        if (b.shape == RigidShapeKind::Box) { m_gfx.drawStatic(m_box, matScale(b.half * 2.0f) * b.matrix(), tint, shadow); return; }
        if (b.shape == RigidShapeKind::Sphere) { m_gfx.drawStatic(m_ball, matScale(Vec3(d)) * b.matrix(), tint, shadow); return; }
        m_gfx.drawStatic(m_tube, matScale(Vec3(d, b.half.y * 2.0f, d)) * b.matrix(), tint, shadow);
        for (float s : { -1.0f, 1.0f })
            m_gfx.drawStatic(m_ball, matScale(Vec3(d)) * matFromQuatPos(b.q, b.toWorld(Vec3(0, s * b.half.y, 0))), tint, shadow);
    }

    void drawWorld(bool shadow, bool floor) {
        if (floor) {
            if (!shadow) m_gfx.setMaterial(Materials::concrete());
            const Vec3 at((std::floor(m_focus.x)), m_stage->origin.y, std::floor(m_focus.z));
            m_gfx.drawStatic(m_tiles, matTranslate(at), Vec3(1, 1, 1), shadow);
        }
        if (!shadow) m_gfx.setMaterial(Materials::stone());
        const Vec3 stone(0.62f, 0.60f, 0.56f);
        const StaticWorld& w = m_stage->world;
        for (int i = 0; i < w.count(); ++i) {
            if (!w.enabled(i)) continue;
            const StaticShape& s = w.shape(i);
            if (lengthXZ((s.lo + s.hi) * 0.5f - m_focus) > 25.0f) continue;
            if (s.kind == StaticKind::Box) m_gfx.drawStatic(m_box, matScale(s.h * 2.0f) * matTranslate(s.c), stone, shadow);
            else if (s.kind == StaticKind::OBox) m_gfx.drawStatic(m_box, matScale(s.h * 2.0f) * matFromQuatPos(s.q, s.c), stone, shadow);
            else if (s.kind == StaticKind::Capsule) {
                RigidBody c;
                c.shape = RigidShapeKind::Capsule;
                c.x = (s.c + s.h) * 0.5f;
                c.half = Vec3(0, length(s.h - s.c) * 0.5f, 0);
                c.radius = s.r;
                c.q = fromTo(Vec3(0, 1, 0), normalizeSafe(s.h - s.c, Vec3(0, 1, 0)));
                drawBody(c, Vec3(0.75f, 0.62f, 0.20f), shadow);
            }
        }
        const RigidSet& rs = m_stage->phys.rigids();
        if (!shadow) m_gfx.setMaterial(Materials::polymer());
        for (int i = 0; i < rs.bodyCount(); ++i) {
            const RigidBody& b = rs.body(i);
            if (!b.alive) continue;
            const bool part = ActiveBody::isPart(b.user);
            if (part ? !drawParts : !drawProps) continue;
            drawBody(b, part ? (b.awake ? Vec3(0.80f, 0.55f, 0.35f) : Vec3(0.45f, 0.45f, 0.5f)) : Vec3(0.30f, 0.42f, 0.55f), shadow);
        }
        for (const Mark& k : m_marks) m_gfx.drawStatic(m_ball, matScale(Vec3(k.size)) * matTranslate(k.at), k.colour, shadow);
        if (drawParts) return;
        for (const Actor& a : m_actors) {
            m_gfx.setBones(a.bones.data(), (int)a.bones.size());
            m_gfx.drawSkinned(m_skin, a.tint, shadow);
        }
    }

    void draw() {
        const float aspect = (float)m_win.width() / (float)std::max(1, m_win.height());
        const Vec3 fwd = normalize(m_focus - m_eye);
        const Vec3 rgt = normalizeSafe(cross(Vec3(0, 1, 0), fwd), Vec3(1, 0, 0));
        const Vec3 up = cross(fwd, rgt);
        const Vec3 sun = normalize(Vec3(0.45f, 0.78f, 0.30f));
        CascadeView cv;
        cv.camPos = m_eye; cv.camFwd = fwd; cv.camRight = rgt; cv.camUp = up;
        cv.tanHalfFovY = std::tan(m_fov * 0.5f);
        cv.aspect = aspect;
        cv.nearZ = 0.1f;
        cv.farZ = 30.0f;
        cv.lightDir = sun;
        m_gfx.fitShadowCascades(cv);
        FrameConstants fc;
        fc.viewProj = matLookAtLH(m_eye, m_focus, Vec3(0, 1, 0)) * matPerspectiveLH(m_fov, aspect, 0.1f, 300.0f);
        fc.camPos[0] = m_eye.x; fc.camPos[1] = m_eye.y; fc.camPos[2] = m_eye.z; fc.camPos[3] = 1.0f;
        fc.lightDir[0] = sun.x; fc.lightDir[1] = sun.y; fc.lightDir[2] = sun.z; fc.lightDir[3] = 0.80f;
        fc.lightColor[0] = 1.05f; fc.lightColor[1] = 0.98f; fc.lightColor[2] = 0.88f; fc.lightColor[3] = 0.85f;
        fc.fog[0] = 40.0f; fc.fog[1] = 220.0f;
        fc.sky[0] = 0.56f; fc.sky[1] = 0.69f; fc.sky[2] = 0.86f;
        fc.camRight[0] = rgt.x; fc.camRight[1] = rgt.y; fc.camRight[2] = rgt.z; fc.camRight[3] = cv.tanHalfFovY * aspect;
        fc.camUp[0] = up.x; fc.camUp[1] = up.y; fc.camUp[2] = up.z; fc.camUp[3] = cv.tanHalfFovY;
        fc.camFwd[0] = fwd.x; fc.camFwd[1] = fwd.y; fc.camFwd[2] = fwd.z;
        m_gfx.setFrameConstants(fc);
        m_gfx.clearLights();
        for (int c = 0; c < kShadowCascades; ++c) { m_gfx.beginShadowPass(c); drawWorld(true, false); }
        m_gfx.beginDepthPrepass();
        drawWorld(true, true);
        m_gfx.endDepthPrepass();
        m_gfx.beginScenePass();
        m_gfx.drawSky();
        drawWorld(false, true);
        m_gfx.present(false, 1.0f / 60.0f);
    }

    BodyStage* m_stage = nullptr;
    Window   m_win;
    Renderer m_gfx;
    ULONG_PTR m_gdi = 0;
    HumanRig m_ref;
    GpuMesh  m_skin, m_box, m_ball, m_tube, m_tiles;
    bool     m_open = false, m_warm = false;
    std::string m_dir, m_name;
    int      m_across = 4;
    std::vector<Tile> m_tilesDone;
    std::vector<Actor> m_actors;
    std::vector<Mark> m_marks;
    Vec3     m_focus, m_eye = Vec3(0, 1, -4);
    float    m_fov = 42.0f * DEG2RAD;
};

} // namespace pm
#endif // BODY_STAGE_PICTURES
