// =============================================================================
//  touch_stage.h - two to six people who meet, and a camera to see it.
//
//  Header only. Every touch session stands its people on the same floor and
//  runs a frame in the same order as the game, so what one measured another
//  can photograph.
//
//  1. Numbers only:
//
//      #include "touch_stage.h"
//      TouchScene sc;                                  // sc.dt = 1/60
//      TouchPerson& me  = sc.add(1.79f, Vec3(0,0,0), 0.0f);
//      TouchPerson& him = sc.add(1.79f, Vec3(0.3f,0,5), PI);
//      me.walk(Vec3(0,0,1), 1);                        // 0 walk, 1 jog, 2 sprint; walk(Vec3(),0) = stand
//      for (int i = 0; i < 300; ++i) {
//          sc.step();
//          const TouchContact c = sc.nearest(0, 1);    // depth > 0 inside, < 0 a gap
//      }
//
//     A frame is: controllers -> parting (sc.parting) -> gait, fists or the
//     fall -> sc.layer(person, dt) for a pose layer of yours (Brush, Fist, Underfoot)
//     -> BodyParting::settle (feet) -> the BodyShape of everybody. Hooks, all optional:
//      sc.before = [&](float dt) { ... }               // goals, punches, blows
//      sc.layer  = [&](int i, float dt) { ... }        // write sc[i].pose, world transforms valid
//      sc.parting = TouchParting::Cylinders            // how the game was; Bodies is the default
//
//     needs: src\touch\BodyShape.cpp src\touch\BodyContact.cpp src\body\BodyTypes.cpp
//            src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//            src\anim\Skeleton.cpp src\game\Character.cpp src\game\Physique.cpp
//            src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\world\Roads.cpp
//
//  2. With pictures: define TOUCH_STAGE_PICTURES before the include, take the
//     cl line of tests\touch_contact_view.cpp and:
//
//      TouchPictures pic;
//      pic.open();                                     // the window stays hidden; false = no GPU
//      pic.begin("jog_into", 4);                       // a sheet, four across
//      ... sc.step(); when it is time:
//          pic.look(sc.middle(0, 1), 3.2f, 0.5f, 1.57f);   // focus, distance, lift, angle (0 = at a +Z face)
//          pic.capsules = true;                        // the sixteen capsules instead of the skin
//          pic.shot(sc, "0.35 s, arm 2 cm in");        // meets are red dots, the rest is drawn itself
//      pic.end();
//
//     writes <exe's folder>\shots\jog_into.png. Not under build\, and no
//     "-person" in the path of the exe.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "../src/anim/Knockdown.h"
#include "../src/anim/Locomotion.h"
#include "../src/anim/Melee.h"
#include "../src/anim/Skeleton.h"
#include "../src/game/Character.h"
#include "../src/touch/BodyContact.h"
#include "../src/touch/BodyShape.h"

namespace pm {

struct TouchPerson {
    Physique   phys;
    HumanRig   rig;
    Character  ctrl;
    Locomotion loco;
    Knockdown  fall;
    Melee      fists;
    Pose       pose;
    BodyShape  shape;                       // of the finished pose, after step()
    Vec3 wish;                              // where the feet are asked to go, unit or zero
    int  gait = 0;
    void walk(const Vec3& dir, int g) { wish = dir; gait = g; }
    Vec3 pos() const { return ctrl.state().pos; }
    Vec3 at(int bone) const { return pose.worldPos[(size_t)bone]; }
};

enum class TouchParting { None, Cylinders, Bodies };

class TouchScene {
public:
    float dt = 1.0f / 60.0f;
    float time = 0.0f;
    TouchParting parting = TouchParting::Bodies;
    std::function<void(float)> before;
    std::function<void(int, float)> layer;
    BodyParting contact;

    // `build` -1 slight .. +1 heavy: the mass. The drawn body follows the height.
    TouchPerson& add(float height, const Vec3& at, float yaw, float build = 0.0f) {
        return add(makePhysique(height, build), referencePlan(height), at, yaw);
    }
    // Anybody else: a child, a woman of 1.55 (planFor(spec)).
    TouchPerson& add(const Physique& phys, const BodyPlan& plan, const Vec3& at, float yaw) {
        m_men.push_back(std::make_unique<TouchPerson>());
        TouchPerson& p = *m_men.back();
        const uint32_t seed = 7u + 13u * (uint32_t)m_men.size();
        p.phys = phys;
        p.rig.build(plan);
        p.ctrl.init(at, yaw); p.ctrl.applyPhysique(p.phys);
        p.loco.init(&p.rig);  p.loco.reset(p.ctrl.state());
        p.fall.init(&p.rig, seed); p.fall.setBody(p.phys);
        p.fists.init(&p.rig, seed + 5u); p.fists.setBody(p.phys);
        p.pose.init(p.rig.skel);
        p.loco.update(p.ctrl.state(), dt, p.pose);
        shapeFromPose(p.rig, p.pose, p.shape);
        return p;
    }
    int count() const { return (int)m_men.size(); }
    TouchPerson& operator[](int i) { return *m_men[(size_t)i]; }
    const TouchPerson& operator[](int i) const { return *m_men[(size_t)i]; }

    void step() {
        if (before) before(dt);
        for (auto& p : m_men) p->ctrl.update(p->wish, p->gait, dt);
        part();
        for (size_t i = 0; i < m_men.size(); ++i) {
            TouchPerson& p = *m_men[i];
            if (p.fall.active()) {
                p.fists.reset();
                p.fall.update(dt, p.ctrl, p.pose);
                if (!p.fall.active()) p.loco.reset(p.ctrl.state());
            } else {
                p.loco.update(p.ctrl.state(), dt, p.pose);
                p.fists.update(dt, p.ctrl.state(), p.pose);
            }
        }
        for (size_t i = 0; layer && i < m_men.size(); ++i) layer((int)i, dt);
        if (parting == TouchParting::Bodies) contact.settle(dt);    // last: a layer may move the hips and feet
        for (auto& p : m_men) shapeFromPose(p->rig, p->pose, p->shape);
        time += dt;
    }

    TouchContact nearest(int a, int b) const { return nearestTouch((*this)[a].shape, (*this)[b].shape); }
    // The same without arms: what BodyParting alone answers for.
    TouchContact nearestCore(int a, int b) const {
        BodyShape x = (*this)[a].shape, y = (*this)[b].shape;
        for (int i = (int)Part::UpperArmL; i <= (int)Part::HandR; ++i) {
            x.cap[i].a = x.cap[i].b = Vec3(0, 900, 0);
            y.cap[i].a = y.cap[i].b = Vec3(0, -900, 0);
        }
        return nearestTouch(x, y);
    }
    Vec3 middle(int a, int b) const {
        return ((*this)[a].at((*this)[a].rig.spine2) + (*this)[b].at((*this)[b].rig.spine2)) * 0.5f;
    }

private:
    void part() {
        if (parting == TouchParting::Bodies) {
            contact.begin();
            for (auto& p : m_men) {
                const int who = contact.add(p->rig, p->pose, p->ctrl, p->fall.active());
                if (p->fall.phase() == FallPhase::Rising) contact.pin(who);
            }
            contact.solve(dt);
            for (size_t i = 0; i < m_men.size(); ++i) contact.apply((int)i, m_men[i]->ctrl);
        } else if (parting == TouchParting::Cylinders) {        // Crowd::pushApart, 24 December 2026
            for (int pass = 0; pass < 2; ++pass)
                for (size_t i = 0; i < m_men.size(); ++i)
                    for (size_t j = i + 1; j < m_men.size(); ++j) {
                        Character& a = m_men[i]->ctrl;
                        Character& b = m_men[j]->ctrl;
                        Vec3 d = b.state().pos - a.state().pos;
                        d.y = 0.0f;
                        const float dist = length(d), pen = m_men[i]->phys.radius() + m_men[j]->phys.radius() - dist;
                        if (pen <= 0.0f) continue;
                        const Vec3 n = dist > 1e-4f ? d * (1.0f / dist) : Vec3(1, 0, 0);
                        const float total = a.mass() + b.mass();
                        a.pushOut(n * (-pen * b.mass() / total), -n);
                        b.pushOut(n * (pen * a.mass() / total), n);
                    }
        }
    }
    std::vector<std::unique_ptr<TouchPerson>> m_men;
};

} // namespace pm

// ===========================================================================
//  Pictures.
// ===========================================================================
#ifdef TOUCH_STAGE_PICTURES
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

class TouchPictures {
public:
    int  width = 960, height = 720;         // of one picture
    bool capsules = false;                  // draw the BodyShape instead of the skin
    bool dots = true;                       // red where two people are inside each other

    bool open(const std::string& folder = std::string()) {
        if (!m_win.create(L"touch stage", width, height)) return false;
        ShowWindow(m_win.hwnd(), SW_HIDE);
        if (!m_gfx.init(m_win.hwnd(), m_win.width(), m_win.height())) {
            std::printf("  no pictures: %s\n", m_gfx.lastError().c_str());
            m_win.destroy();
            return false;
        }
        Gdiplus::GdiplusStartupInput in;
        Gdiplus::GdiplusStartup(&m_gdi, &in, nullptr);
        m_ref.build();
        const Vec3 shirt[6] = { Vec3(0.62f, 0.24f, 0.18f), Vec3(0.20f, 0.36f, 0.58f), Vec3(0.30f, 0.50f, 0.28f),
                                Vec3(0.66f, 0.52f, 0.20f), Vec3(0.44f, 0.28f, 0.52f), Vec3(0.45f, 0.45f, 0.47f) };
        for (int i = 0; i < 6; ++i) {
            BodyPalette pal;
            pal.shirt = shirt[i]; pal.shirtDark = shirt[i] * 0.75f;
            SkinMeshData d;
            MeshBuilder::buildCharacter(m_ref, d, pal);
            m_skin[i] = m_gfx.createSkinMesh(d.verts, d.idx);
            m_tint[i] = shirt[i];
        }
        SimpleMeshData md;
        ball(md);  m_ball = m_gfx.createSimpleMesh(md.verts, md.idx);
        tube(md);  m_tube = m_gfx.createSimpleMesh(md.verts, md.idx);
        floorOf(md); m_floor = m_gfx.createSimpleMesh(md.verts, md.idx);
        PostSettings& ps = m_gfx.post();
        ps.dof = ps.motionBlur = false;
        ps.grain = 0.0f;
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
    ~TouchPictures() { close(); }
    void close() {
        if (!m_open) return;
        m_open = false;
        for (GpuMesh& m : m_skin) m.release();
        m_ball.release(); m_tube.release(); m_floor.release();
        m_gfx.shutdown();
        m_win.destroy();
        Gdiplus::GdiplusShutdown(m_gdi);
    }

    void begin(const std::string& name, int across = 4) { m_name = name; m_across = across; m_tiles.clear(); }
    // `dist` metres from the focus, `lift` above it, `angle` round it: 0 looks
    // along -Z at the face of somebody with yaw 0, PI/2 from their right.
    void look(const Vec3& focus, float dist, float lift, float angle, float fovDeg = 34.0f) {
        m_focus = focus;
        m_eye = focus + Vec3(std::sin(angle) * dist, lift, std::cos(angle) * dist);
        m_fov = fovDeg * DEG2RAD;
    }
    // A dot of your own in the next picture.
    void mark(const Vec3& at, const Vec3& colour, float size = 0.04f) { m_marks.push_back({ at, colour, size }); }

    bool shot(const TouchScene& sc, const std::string& caption) {
        if (!m_open) return false;
        m_bones.resize((size_t)sc.count());
        for (int i = 0; i < sc.count(); ++i) {
            const TouchPerson& p = sc[i];
            m_bones[(size_t)i].resize(kHumanSkinBoneCount);
            for (size_t b = 0; b < (size_t)kHumanSkinBoneCount; ++b) {
                const BodyZone z = zoneOfBone((int)b);
                Vec3 k = p.rig.plan.at(z);
                if (z == BodyZone::Head) k.y = p.rig.plan.headSize;
                m_bones[(size_t)i][b] = m_ref.skel.invBind[b] * matScale(k)
                                      * matFromQuatPos(p.pose.worldRot[b], p.pose.worldPos[b]);
            }
            for (int j = i + 1; dots && j < sc.count(); ++j) {
                TouchContact c[8];
                const int n = touchBodies(p.shape, sc[j].shape, 0.0f, c, 8);
                for (int k = 0; k < n; ++k)
                    if (c[k].depth > 0.02f) mark(c[k].point, Vec3(0.95f, 0.05f, 0.05f), 0.03f + c[k].depth * 0.5f);
            }
        }
        m_win.beginFrame();
        m_win.pumpMessages();
        for (int i = 0; i < (m_warm ? 6 : 40); ++i) draw(sc);   // exposure and antialiasing settle
        m_warm = true;
        char file[32];
        std::snprintf(file, sizeof file, "_%02d.bmp", (int)m_tiles.size());
        const std::string path = m_dir + "\\" + m_name + file;
        const bool ok = m_gfx.saveScreenshot(wide(path).c_str());
        m_tiles.push_back({ path, caption });
        m_marks.clear();
        return ok;
    }

    std::string end(int tileWidth = 480) {
        const std::string out = m_dir + "\\" + m_name + ".png";
        if (!m_open || m_tiles.empty()) return out;
        const int n = (int)m_tiles.size(), cols = std::min(m_across, n), rows = (n + cols - 1) / cols;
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
                {
                    Gdiplus::Bitmap pic(wide(m_tiles[(size_t)i].file).c_str());
                    g.DrawImage(&pic, x, y, tw - 2, th - 2);
                }
                DeleteFileA(m_tiles[(size_t)i].file.c_str());
                const std::wstring text = std::to_wstring(i) + L"  " + wide(m_tiles[(size_t)i].caption);
                g.FillRectangle(&back, x, y, tw - 2, 20);
                g.DrawString(text.c_str(), -1, &font, Gdiplus::PointF((float)x + 2.0f, (float)y + 1.0f), &ink);
            }
            const CLSID png = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
            sheet.Save(wide(out).c_str(), &png, nullptr);
        }
        std::printf("  sheet  %s\n", out.c_str());
        return out;
    }
    Renderer& gfx() { return m_gfx; }

private:
    struct Tile { std::string file, caption; };
    struct Mark { Vec3 at, colour; float size; };
    static std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

    static void quad(SimpleMeshData& m, const Vec3 p[4], const Vec3 n[4], const Vec3& col) {
        const uint32_t base = (uint32_t)m.verts.size();
        for (int k = 0; k < 4; ++k) {
            SimpleVertex v;
            v.pos = p[k]; v.nrm = n[k]; v.col = col;
            v.uv[0] = p[k].x; v.uv[1] = p[k].z;
            m.verts.push_back(v);
        }
        const Vec3 side = cross(p[1] - p[0], p[2] - p[0]) + cross(p[2] - p[0], p[3] - p[0]);
        const bool out = dot(side, n[0] + n[1] + n[2] + n[3]) > 0.0f;
        const uint32_t a[6] = { 0, 1, 2, 0, 2, 3 }, b[6] = { 0, 2, 1, 0, 3, 2 };
        for (int k = 0; k < 6; ++k) m.idx.push_back(base + (out ? a[k] : b[k]));
    }
    static void ball(SimpleMeshData& m) {           // diameter 1
        m = SimpleMeshData();
        const int st = 12, sl = 20;
        const auto P = [&](int i, int j) {
            const float th = PI * (float)i / (float)st, ph = TWO_PI * (float)j / (float)sl;
            return Vec3(std::sin(th) * std::cos(ph), std::cos(th), std::sin(th) * std::sin(ph));
        };
        for (int i = 0; i < st; ++i)
            for (int j = 0; j < sl; ++j) {
                const Vec3 n[4] = { P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1) };
                const Vec3 p[4] = { n[0] * 0.5f, n[1] * 0.5f, n[2] * 0.5f, n[3] * 0.5f };
                quad(m, p, n, Vec3(1, 1, 1));
            }
    }
    static void tube(SimpleMeshData& m) {           // diameter 1, height 1
        m = SimpleMeshData();
        const int sl = 20;
        const Vec3 h(0, 0.5f, 0);
        for (int j = 0; j < sl; ++j) {
            const float a0 = TWO_PI * (float)j / (float)sl, a1 = TWO_PI * (float)(j + 1) / (float)sl;
            const Vec3 n0(std::cos(a0), 0, std::sin(a0)), n1(std::cos(a1), 0, std::sin(a1));
            const Vec3 n[4] = { n0, n0, n1, n1 }, p[4] = { n0 * 0.5f - h, n0 * 0.5f + h, n1 * 0.5f + h, n1 * 0.5f - h };
            quad(m, p, n, Vec3(1, 1, 1));
        }
    }
    static void floorOf(SimpleMeshData& m) {        // half metre squares
        m = SimpleMeshData();
        const Vec3 up(0, 1, 0), n[4] = { up, up, up, up };
        for (int z = -24; z < 24; ++z)
            for (int x = -24; x < 24; ++x) {
                const Vec3 a((float)x * 0.5f, 0, (float)z * 0.5f);
                const Vec3 p[4] = { a, a + Vec3(0.5f, 0, 0), a + Vec3(0.5f, 0, 0.5f), a + Vec3(0, 0, 0.5f) };
                const float g = ((x + z) & 1) ? 0.30f : 0.36f;
                quad(m, p, n, Vec3(g, g * 1.02f, g * 1.06f));
            }
    }

    void things(const TouchScene& sc, bool shadow, bool floor) {
        if (floor) {
            if (!shadow) m_gfx.setMaterial(Materials::concrete());
            m_gfx.drawStatic(m_floor, matTranslate(Vec3(std::floor(m_focus.x), 0, std::floor(m_focus.z))), Vec3(1, 1, 1), shadow);
        }
        if (!shadow) m_gfx.setMaterial(Materials::polymer());
        for (int i = 0; capsules && i < sc.count(); ++i)
            for (const TouchCap& c : sc[i].shape.cap) {
                const float d = c.r * 2.0f, l = length(c.b - c.a);
                const Quat q = fromTo(Vec3(0, 1, 0), normalizeSafe(c.b - c.a, Vec3(0, 1, 0)));
                m_gfx.drawStatic(m_tube, matScale(Vec3(d, l, d)) * matFromQuatPos(q, (c.a + c.b) * 0.5f), m_tint[i % 6], shadow);
                m_gfx.drawStatic(m_ball, matScale(Vec3(d)) * matTranslate(c.a), m_tint[i % 6], shadow);
                m_gfx.drawStatic(m_ball, matScale(Vec3(d)) * matTranslate(c.b), m_tint[i % 6], shadow);
            }
        // Pulled towards the lens: a dot inside a chest has to be seen.
        for (const Mark& k : m_marks) {
            const Vec3 to = normalizeSafe(m_eye - k.at, Vec3(0, 1, 0));
            m_gfx.drawStatic(m_ball, matScale(Vec3(k.size)) * matTranslate(k.at + to * 0.30f), k.colour, shadow);
        }
        if (capsules) return;
        for (int i = 0; i < sc.count(); ++i) {
            m_gfx.setBones(m_bones[(size_t)i].data(), kHumanSkinBoneCount);
            m_gfx.drawSkinned(m_skin[i % 6], Vec3(1, 1, 1), shadow);
        }
    }
    void draw(const TouchScene& sc) {
        const float aspect = (float)m_win.width() / (float)std::max(1, m_win.height());
        const Vec3 fwd = normalize(m_focus - m_eye);
        const Vec3 rgt = normalizeSafe(cross(Vec3(0, 1, 0), fwd), Vec3(1, 0, 0));
        const Vec3 up = cross(fwd, rgt), sun = normalize(Vec3(0.45f, 0.78f, 0.30f));
        CascadeView cv;
        cv.camPos = m_eye; cv.camFwd = fwd; cv.camRight = rgt; cv.camUp = up;
        cv.tanHalfFovY = std::tan(m_fov * 0.5f);
        cv.aspect = aspect; cv.nearZ = 0.1f; cv.farZ = 30.0f; cv.lightDir = sun;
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
        for (int c = 0; c < kShadowCascades; ++c) { m_gfx.beginShadowPass(c); things(sc, true, false); }
        m_gfx.beginDepthPrepass();
        things(sc, true, true);
        m_gfx.endDepthPrepass();
        m_gfx.beginScenePass();
        m_gfx.drawSky();
        things(sc, false, true);
        m_gfx.present(false, 1.0f / 60.0f);
    }

    Window   m_win;
    Renderer m_gfx;
    ULONG_PTR m_gdi = 0;
    HumanRig m_ref;
    GpuMesh  m_skin[6], m_ball, m_tube, m_floor;
    Vec3     m_tint[6];
    bool     m_open = false, m_warm = false;
    std::string m_dir, m_name;
    int      m_across = 4;
    std::vector<Tile> m_tiles;
    std::vector<Mark> m_marks;
    std::vector<std::vector<Mat4>> m_bones;
    Vec3     m_focus, m_eye = Vec3(0, 1, -4);
    float    m_fov = 34.0f * DEG2RAD;
};

} // namespace pm
#endif // TOUCH_STAGE_PICTURES
