// =============================================================================
//  skeleton_stage.h - people of any size side by side, with a tape measure.
//
//  Header only. Every skeleton session photographs the same row of people with
//  the same camera, so two sheets made a week apart can be laid on each other.
//  The camera is a long lens (nearly no perspective): a pixel is the same
//  number of centimetres for everybody in the picture.
//
//      SkeletonStage st;
//      if (!st.open()) return 0;                                   // hidden window; no GPU = no pictures
//      for (const RowPerson& w : skeletonRow()) { HumanRig r; r.build(planFor(w.spec)); st.add(r, w.name); }
//      st.look(StageFrame::Bodies, StageView::Front); st.shot("row_front");
//      st.look(StageFrame::Heads,  StageView::Side);  st.shot("row_heads");
//
//  writes <exe's folder>\shots\row_front.bmp and .png. No mouse, no clock: the
//  same people give the same file, byte for byte.
//
//  What can be in front of the lens:
//      StageFrame  Bodies   everybody, feet on the floor, tape measure on the left
//                  Heads    all the heads at one scale, chins on one line
//                  Hands    all the right hands, wrists on one line
//                  Feet     all the right feet
//      StageView   Front, Side (they face right), Back, Quarter
//
//  add() takes a pose too: st.add(rig, name, &pose). The pose is centred on its
//  root, so a walker who is 40 m down the street still stands in the row.
//  Without one a person stands with the arms 14 degrees out (st.armsOut).
//  add() returns the StagePerson, and everything on it may be changed:
//      p.bones = ...        your own skinning palette for the body mesh. Without
//                           it the stage stretches every zone by plan.flesh.
//      p.mesh  = st.addMesh(data);      your own mesh instead of the usual body
//      p.note(L"рука 51 см");           a line under the name
//      p.ghost = true;      outline of the 1.79 m adult behind this person
//      p.mark(pos, colour)  a dot of your own, in the pose's space
//  and on the stage: showMesh, showBones, showJoints, showSockets, showHeads
//  (the scale of heads next to each person), showRuler, showGrid.
//  st.turn turns everybody, st.marginRight keeps room for a panel.
//  st.only(i) keeps one person in the picture, st.only(-1) brings all back.
//  A sheet of several pictures: st.sheetBegin(2); st.shot(...) ...; st.sheetEnd("name").
//
//  cl line for a test that uses it (tests\skeleton_view.cpp has it whole):
//      /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//      /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//      src\anim\Skeleton.cpp src\anim\BodyPlan.cpp
//      src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp
//      src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp src\render\Textures.cpp
//      src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//      src\render\MeshBuilder.cpp src\render\DevUI.cpp
//      /link user32.lib gdi32.lib gdiplus.lib
//  A test with Cyrillic in L"..." has to be saved as UTF-8 WITH a BOM, or the
//  compiler reads it in the system code page and the picture shows rubbish.
//  The exe must not live under build\ (a stale copy of the shaders is there)
//  nor in a folder with "-person" in its path.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include "../src/anim/Skeleton.h"
#include "../src/anim/BodyPlan.h"
#include "../src/core/Window.h"
#include "../src/render/Renderer.h"
#include "../src/render/MeshBuilder.h"
#include "../src/render/Shadows.h"
#include "../src/render/DevUI.h"
#pragma warning(push, 0)
#include <objidl.h>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#pragma warning(pop)

namespace pm {

enum class StageFrame { Bodies, Heads, Hands, Feet };
enum class StageView { Front, Side, Back, Quarter };

// ---------------------------------------------------------------------------
//  The row of docs/skeleton/PLAN.md, section 4: the people everybody checks on.
// ---------------------------------------------------------------------------
struct RowPerson { BodySpec spec; const wchar_t* name; };

inline const std::vector<RowPerson>& skeletonRow() {
    static const std::vector<RowPerson> row = [] {
        std::vector<RowPerson> r;
        const auto who = [&](float age, float height, float female, const wchar_t* name) {
            BodySpec s;
            s.age = age; s.height = height; s.female = female;
            r.push_back({ s, name });
        };
        who(2, 0, 0, L"2 г");    who(4, 0, 1, L"4 г");    who(6, 0, 0, L"6 л");    who(8, 0, 1, L"8 л");
        who(10, 0, 0, L"10 л");  who(12, 0, 1, L"12 л");  who(14, 0, 0, L"14 л");  who(16, 0, 1, L"16 л");
        who(30, 1.50f, 1, L"Ж 1.50"); who(30, 1.50f, 0, L"М 1.50");
        who(30, 1.63f, 1, L"Ж 1.63"); who(30, 1.63f, 0, L"М 1.63");
        who(30, 1.76f, 1, L"Ж 1.76"); who(30, 1.76f, 0, L"М 1.76");
        who(30, 1.90f, 1, L"Ж 1.90"); who(30, 1.90f, 0, L"М 1.90");
        who(30, 2.05f, 1, L"Ж 2.05"); who(30, 2.05f, 0, L"М 2.05");
        who(75, 0, 1, L"Ж 75 л"); who(75, 0, 0, L"М 75 л");
        return r;
    }();
    return row;
}

// Chin and crown of the authored head, from the head joint (MeshBuilder's
// sculptHeadPoint: chin 1.584, top of the skull 1.816, joint 1.620).
constexpr float kStageChin = -0.036f, kStageSkullTop = 0.196f;
constexpr float kStageHead = kStageSkullTop - kStageChin;          // 23.2 cm at 1.79 m

// How tall this person's head is, metres, and how many of them make the person.
inline float stageHeadHeight(const HumanRig& r) { return kStageHead * r.plan.headSize; }
inline float stageHeads(const HumanRig& r) { return r.height / std::max(stageHeadHeight(r), 0.01f); }

// The skinning palette of the ordinary body mesh for a rig of any proportions:
// each vertex goes into its bone's frame of the reference rig, is stretched by
// that zone's flesh, and is put where the pose has the bone.
inline void stageSkin(const Skeleton& meshBind, const HumanRig& rig, const Pose& pose, std::vector<Mat4>& out) {
    const size_t n = std::min((size_t)kHumanSkinBoneCount, pose.worldPos.size());
    out.resize(n);
    for (size_t i = 0; i < n; ++i) {
        const BodyZone z = zoneOfBone((int)i);
        Vec3 k = rig.plan.at(z);
        if (z == BodyZone::Head) k.y = rig.plan.headSize;         // its bone ends under the crown of the mesh
        out[i] = meshBind.invBind[i] * matScale(k) * matFromQuatPos(pose.worldRot[i], pose.worldPos[i]);
    }
}

// The bind pose with the arms a little away from the body: hanging straight down
// the hands of the engine's body are inside its trousers.
inline Pose stageStand(const HumanRig& rig, float armsOutDeg = 14.0f) {
    Pose p;
    p.init(rig.skel);
    // An old back is bent, and the head comes up again to look ahead.
    const float old = rig.plan.stoop;
    p.localRot[(size_t)rig.spine2] = Quat::rotX(0.45f * old);
    p.localRot[(size_t)rig.chest] = Quat::rotX(0.55f * old);
    p.localRot[(size_t)rig.neck] = Quat::rotX(-0.35f * old);
    p.localRot[(size_t)rig.head] = Quat::rotX(-0.65f * old);
    for (int i = 0; i < 2; ++i)
        p.localRot[(size_t)rig.upperarm[i]] = Quat::rotX(-old) * Quat::rotZ((i == 0 ? -1.0f : 1.0f) * armsOutDeg * DEG2RAD);   // arms hang straight down whatever the back does
    p.computeWorld(rig.skel);
    return p;
}

struct StagePerson {
    HumanRig rig;
    Pose     pose;
    std::vector<Mat4> bones;                    // empty = stageSkin()
    int      mesh = 0;                          // 0 = the engine's own body
    int      mesh2 = -1;                        // a second part on the same bones: forge's people keep the head apart
    float    room = 0.0f;                       // at least this much either side, metres: a walker's stride does not shake the row
    Vec3     tint = Vec3(1, 1, 1);
    std::wstring name;
    std::vector<std::wstring> notes;
    bool     ghost = false;                     // outline of the 1.79 m adult
    struct Mark { Vec3 at, colour; float px; };
    std::vector<Mark> marks;

    void note(const std::wstring& s) { notes.push_back(s); }
    void notef(const wchar_t* fmt, ...) {
        wchar_t b[128];
        va_list a;
        va_start(a, fmt);
        _vsnwprintf_s(b, _TRUNCATE, fmt, a);
        va_end(a);
        notes.push_back(b);
    }
    void mark(const Vec3& at, const Vec3& colour, float px = 5.0f) { marks.push_back({ at, colour, px }); }
};

class SkeletonStage {
public:
    bool showMesh = true, showBones = true, showJoints = true, showSockets = false;
    bool showHeads = true, showRuler = true, showGrid = true, showNames = true;
    bool backdrop = true;
    float gap = 0.12f;                          // between two people, metres
    float armsOut = 14.0f;                      // degrees, for people added without a pose; 0 = bind pose
    float turn = 0.0f;                          // everybody turned further than the view has them, radians
    float marginRight = 20.0f;                  // pixels kept free on the right: a viewer's panel
    // The soft shade in creases. Off: it reads a depth of 16 bits, which from as
    // far as this lens stands comes in steps of up to 16 mm, and every body gets
    // rings like a sawn log.
    bool occlusion = false;
    // Called with the overlay open, after everything of the stage's own: a
    // viewer puts its panel here.
    std::function<void(DevUI&)> panel;

    std::vector<StagePerson> people;

    // False when there is no window or no GPU: the caller carries on without
    // pictures. `visible` is for a viewer, tests leave it off.
    bool open(int width = 1760, int height = 990, bool visible = false, const std::string& folder = std::string()) {
        if (!m_win.create(L"person: skeleton stage", width, height)) return false;
        if (!visible) ShowWindow(m_win.hwnd(), SW_HIDE);
        m_win.setClickToCapture(false);
        if (!m_gfx.init(m_win.hwnd(), m_win.width(), m_win.height())) {
            std::printf("  no pictures: %s\n", m_gfx.lastError().c_str());
            m_win.destroy();
            return false;
        }
        if (!m_ui.init(m_gfx.device(), m_gfx.context(), m_gfx.shaderDir(), visible ? 0.0f : 1.0f)) {
            std::printf("  no overlay: %s\n", m_ui.lastError().c_str());
            m_gfx.shutdown();
            m_win.destroy();
            return false;
        }
        m_gfx.setOverlay([](void* u, int w, int h) { static_cast<DevUI*>(u)->render(w, h); }, &m_ui);
        Gdiplus::GdiplusStartupInput in;
        Gdiplus::GdiplusStartup(&m_gdi, &in, nullptr);

        // Nothing that remembers the last frame, so a picture depends only on
        // what is in it.
        PostSettings& ps = m_gfx.post();
        ps.dof = ps.motionBlur = ps.taa = ps.ssr = ps.bloom = ps.autoExposure = false;
        ps.grain = 0.0f;
        ps.manualEV = 0.0f;
        m_gfx.ao().enabled = occlusion;

        m_ref.build();
        SkinMeshData body;
        BodyPalette grey;                       // a mannequin: dressed, and in nobody's colours
        grey.shirt = Vec3(0.44f, 0.50f, 0.58f); grey.shirtDark = Vec3(0.36f, 0.42f, 0.50f);
        grey.skin = Vec3(0.74f, 0.62f, 0.53f);  grey.hair = Vec3(0.30f, 0.25f, 0.21f);
        grey.pants = Vec3(0.33f, 0.35f, 0.39f); grey.pantsDark = Vec3(0.27f, 0.29f, 0.33f);
        grey.shoe = Vec3(0.20f, 0.20f, 0.21f);
        MeshBuilder::buildCharacter(m_ref, body, grey);
        addMesh(body);
        SimpleMeshData md;
        MeshBuilder::buildBox(Vec3(0.5f), Vec3(1, 1, 1), md);
        m_box = m_gfx.createSimpleMesh(md.verts, md.idx);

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
    ~SkeletonStage() { close(); }
    void close() {
        if (!m_open) return;
        m_open = false;
        for (Mesh& m : m_meshes) m.gpu.release();
        m_box.release();
        m_ui.shutdown();
        m_gfx.shutdown();
        m_win.destroy();
        Gdiplus::GdiplusShutdown(m_gdi);
    }

    // A skinned mesh of your own, bound to the same 26 bones.
    int addMesh(const SkinMeshData& d) {
        m_meshes.emplace_back();
        Mesh& m = m_meshes.back();
        m.gpu = m_gfx.createSkinMesh(d.verts, d.idx);
        m.cpu = d;
        if (m_meshes.size() == 1) {
            // Not the reference rig itself: its head sticks out 26 mm over the
            // height it is said to have.
            BodySpec grown;
            grown.height = kPlanRefHeight;
            m_grown.build(planFor(grown));
            Pose bind;
            bind.init(m_grown.skel);
            std::vector<Mat4> b;
            stageSkin(m_ref.skel, m_grown, bind, b);
            SkinMeshData g = d;
            bend(g, b);
            outline(g);
        }
        return (int)m_meshes.size() - 1;
    }
    // The body of the 1.79 m adult that `ghost` draws the outline of: a mesh that
    // already fits grownRig(), in its bind pose. Stands as everybody does, arms
    // out. The engine's own unless asked.
    const HumanRig& grownRig() const { return m_grown; }
    void outline(const SkinMeshData& d) {
        m_ghost.cpu = d;
        m_ghost.edges.clear();
        weld(m_ghost);
        std::vector<Mat4> b;
        m_ghostPose = stageStand(m_grown, armsOut);
        m_ghostPose.skinningMatrices(m_grown.skel, b);
        bend(m_ghost.cpu, b);
    }
    // A mesh moved by a palette, on the processor.
    static void bend(SkinMeshData& d, const std::vector<Mat4>& b) {
        for (SkinVertex& v : d.verts) {
            Vec3 p(0, 0, 0);
            float w = 0.0f;
            for (int k = 0; k < 4; ++k) {
                if (v.weight[k] == 0 || v.bone[k] >= b.size()) continue;
                p = p + transformPoint(b[v.bone[k]], v.pos) * (float)v.weight[k];
                w += (float)v.weight[k];
            }
            if (w > 0.0f) v.pos = p * (1.0f / w);
        }
    }
    // Painted maps for a mesh (null = its own vertex colours). They stay the caller's.
    void setMaps(int mesh, const SurfaceTexture* maps) { m_meshes[(size_t)mesh].maps = maps; }
    // The same mesh with its points somewhere else: a body that is growing. Same
    // number of them: written over the old ones, which costs a copy. New buffers
    // cost up to a fifth of a second, whenever the card has to catch up first.
    void setMesh(int i, const SkinMeshData& d) {
        Mesh& m = m_meshes[(size_t)i];
        if (m.gpu.vb && d.verts.size() == m.cpu.verts.size() && d.idx == m.cpu.idx)
            m_gfx.device()->updateBuffer(m.gpu.vb, d.verts.data(), d.verts.size() * sizeof(SkinVertex));
        else {
            m.gpu.release();
            m.gpu = m_gfx.createSkinMesh(d.verts, d.idx);
        }
        m.cpu = d;
    }
    int meshCount() const { return (int)m_meshes.size(); }
    const SkinMeshData& meshData(int i) const { return m_meshes[(size_t)i].cpu; }
    const HumanRig& meshRig() const { return m_ref; }           // what the body mesh was authored on

    void clear() { people.clear(); m_only = -1; }
    StagePerson& add(const HumanRig& rig, const std::wstring& name = std::wstring(), const Pose* pose = nullptr) {
        people.emplace_back();
        StagePerson& p = people.back();
        p.rig = rig;
        p.name = name;
        if (pose) p.pose = *pose;
        else p.pose = stageStand(rig, armsOut);
        return p;
    }
    void only(int i) { m_only = i; }

    void look(StageFrame f, StageView v) { m_frame = f; m_view = v; m_free = false; }
    // A camera of your own (a viewer's orbit): the people stay in their row.
    void camera(const Vec3& eye, const Vec3& at, float fovDeg) {
        m_eye = eye; m_at = at; m_fov = fovDeg * DEG2RAD; m_free = true;
    }
    void freeCamera(bool on) { m_free = on; }
    Vec3 focus() const { return m_at; }
    float viewHeight() const { return 2.0f * std::tan(m_fov * 0.5f) * length(m_at - m_eye); }

    // One frame with everybody in one line: what a viewer calls in its loop.
    void draw(const DevUIInput& in = DevUIInput()) {
        const std::vector<int> list = shown();
        const Fit f = lineUp(list, 0, list.size());
        if (m_free) { axes(); m_stripTop = 1.0e6f; }
        else aim(f, metresPerPixel(f));
        frame(in);
    }

    // The picture as <name>.bmp and <name>.png. A long row is broken into as
    // many lines as give the largest people, all of them at ONE scale, and the
    // empty sky over them is cut off.
    bool shot(const std::string& name, const std::wstring& title = std::wstring()) {
        if (!m_open || people.empty()) return false;
        m_win.beginFrame();
        m_win.pumpMessages();
        const int W = m_win.width(), H = m_win.height();
        const std::vector<int> list = shown();
        size_t best = 1;
        float scale = 1.0e9f;
        if (!m_free)
            for (size_t lines = 1; lines <= std::min<size_t>(4, list.size()); ++lines) {
                float mpp = 0.0f, tall = 0.0f, extra = 0.0f;
                for (size_t l = 0; l < lines; ++l) {
                    const Fit f = lineUp(list, list.size() * l / lines, list.size() * (l + 1) / lines);
                    mpp = std::max(mpp, metresPerPixel(f));
                    tall += f.up + f.down;
                    extra += kTop + strip();
                }
                mpp = std::max(mpp, tall / std::max((float)maxShotHeight - extra, 100.0f));
                if (mpp < scale * 0.97f) { scale = mpp; best = lines; }
            }
        std::vector<uint8_t> all, px;
        int rows = 0;
        for (size_t l = 0; l < best; ++l) {
            const Fit f = lineUp(list, list.size() * l / best, list.size() * (l + 1) / best);
            int from = 0;
            if (m_free) { axes(); m_stripTop = 1.0e6f; }
            else from = (int)aim(f, scale);
            m_title = l == 0 ? title : std::wstring();
            m_titleY = (float)from + 6.0f;
            for (int i = 0; i < (m_warm ? 3 : 8); ++i) frame(DevUIInput());      // the first frames build the sky light
            m_warm = true;
            if (!m_gfx.device()->readPixels(m_gfx.device()->backbuffer(), px) || px.size() < (size_t)W * (size_t)H * 4) return false;
            all.insert(all.end(), px.begin() + (std::ptrdiff_t)from * W * 4, px.begin() + (std::ptrdiff_t)W * H * 4);
            rows += H - from;
        }
        m_title.clear();
        m_titleY = 6.0f;
        const std::string bmp = m_dir + "\\" + name + ".bmp";
        if (!saveBmp(bmp, all, W, rows)) return false;
        savePng(wide(bmp), wide(m_dir + "\\" + name + ".png"));
        m_tiles.push_back({ bmp, W, rows });
        std::printf("  shot   %s\\%s.png\n", m_dir.c_str(), name.c_str());
        return true;
    }
    int maxShotHeight = 1500;

    void sheetBegin(int across = 2) { m_across = std::max(across, 1); m_tiles.clear(); }
    std::string sheetEnd(const std::string& name) {
        const std::string out = m_dir + "\\" + name + ".png";
        if (!m_open || m_tiles.empty()) return out;
        const int n = (int)m_tiles.size(), cols = std::min(m_across, n);
        int tw = 0, total = 0;
        std::vector<int> high((size_t)((n + cols - 1) / cols), 0);
        for (int i = 0; i < n; ++i) {
            tw = std::max(tw, m_tiles[(size_t)i].w);
            high[(size_t)(i / cols)] = std::max(high[(size_t)(i / cols)], m_tiles[(size_t)i].h);
        }
        for (int h : high) total += h;
        Gdiplus::Bitmap sheet(tw * cols, total, PixelFormat24bppRGB);
        {
            Gdiplus::Graphics g(&sheet);
            g.Clear(Gdiplus::Color(154, 158, 164));
            int y = 0;
            for (int i = 0; i < n; ++i) {
                Gdiplus::Bitmap pic(wide(m_tiles[(size_t)i].file).c_str());
                g.DrawImage(&pic, (i % cols) * tw, y, m_tiles[(size_t)i].w, m_tiles[(size_t)i].h);
                if (i % cols == cols - 1) y += high[(size_t)(i / cols)];
            }
        }
        const CLSID png = pngEncoder();
        sheet.Save(wide(out).c_str(), &png, nullptr);
        std::printf("  sheet  %s\n", out.c_str());
        m_tiles.clear();
        return out;
    }

    Window&   window() { return m_win; }
    Renderer& gfx() { return m_gfx; }
    DevUI&    ui() { return m_ui; }
    const std::string& folder() const { return m_dir; }

private:
    struct Edge { uint32_t a, b; int t0, t1; };
    struct Mesh { GpuMesh gpu; SkinMeshData cpu; std::vector<Edge> edges; const SurfaceTexture* maps = nullptr; };
    // Where a person of the list stands in this picture.
    struct Slot { int who; Vec3 at; float yaw; Mat4 m; float half; };
    // How one line of the picture is framed, in metres either side of its zero line.
    struct Fit { float width = 0, up = 0.1f, down = 0; };

    static std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
    static CLSID pngEncoder() {
        return CLSID{ 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
    }
    static void savePng(const std::wstring& bmp, const std::wstring& png) {
        Gdiplus::Bitmap b(bmp.c_str());
        const CLSID id = pngEncoder();
        b.Save(png.c_str(), &id, nullptr);
    }

    static bool saveBmp(const std::string& path, const std::vector<uint8_t>& rgba, int w, int h) {
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "wb") != 0 || !f) return false;
        const int stride = (w * 3 + 3) & ~3;
        const uint32_t bytes = (uint32_t)(stride * h), file = 54u + bytes, offset = 54, info = 40;
        const uint16_t planes = 1, bits = 24;
        uint8_t head[54] = { 'B', 'M' };
        std::memcpy(head + 2, &file, 4);    std::memcpy(head + 10, &offset, 4); std::memcpy(head + 14, &info, 4);
        std::memcpy(head + 18, &w, 4);      std::memcpy(head + 22, &h, 4);
        std::memcpy(head + 26, &planes, 2); std::memcpy(head + 28, &bits, 2);   std::memcpy(head + 34, &bytes, 4);
        std::fwrite(head, 1, sizeof head, f);
        std::vector<uint8_t> row((size_t)stride, 0);
        for (int y = h - 1; y >= 0; --y) {
            const uint8_t* s = rgba.data() + (size_t)y * (size_t)w * 4;
            for (int x = 0; x < w; ++x)
                for (int k = 0; k < 3; ++k) row[(size_t)(x * 3 + k)] = s[x * 4 + 2 - k];
            std::fwrite(row.data(), 1, row.size(), f);
        }
        std::fclose(f);
        return true;
    }

    // Edges with the two triangles they part, seams welded: what an outline is made of.
    static void weld(Mesh& m) {
        std::unordered_map<uint64_t, uint32_t> at;
        std::vector<uint32_t> id(m.cpu.verts.size());
        for (size_t i = 0; i < m.cpu.verts.size(); ++i) {
            const Vec3& p = m.cpu.verts[i].pos;
            const auto q = [](float v) { return (uint64_t)(int64_t)std::lround(v * 10000.0f) & 0x1FFFFFull; };
            const uint64_t key = q(p.x) | (q(p.y) << 21) | (q(p.z) << 42);
            id[i] = at.emplace(key, (uint32_t)i).first->second;
        }
        std::unordered_map<uint64_t, size_t> seen;
        for (size_t t = 0; t + 2 < m.cpu.idx.size(); t += 3)
            for (int k = 0; k < 3; ++k) {
                uint32_t a = id[m.cpu.idx[t + (size_t)k]], b = id[m.cpu.idx[t + (size_t)((k + 1) % 3)]];
                if (a == b) continue;
                if (a > b) std::swap(a, b);
                const auto r = seen.emplace(((uint64_t)a << 32) | b, m.edges.size());
                if (r.second) m.edges.push_back({ a, b, (int)(t / 3), -1 });
                else m.edges[r.first->second].t1 = (int)(t / 3);
            }
    }

    // ---- the camera and the row -------------------------------------------
    // Whatever they are doing: the joint furthest to a side, and the flesh over it.
    float bodyHalf(const StagePerson& p, float yaw) const {
        const BodyPlan& b = p.rig.plan;
        const Quat q = Quat::rotY(yaw);
        const Vec3 at = anchor(p);
        float half = m_view == StageView::Side ? 0.0f : b.shoulderX + 0.10f * b.at(BodyZone::UpperArm).x;
        for (size_t i = 1; i < std::min(p.pose.worldPos.size(), (size_t)kHumanSkinBoneCount); ++i)
            half = std::max(half, std::fabs(rotate(q, p.pose.worldPos[i] - at).x) + 0.04f + 0.06f * b.headSize);
        return std::max(half, p.room);
    }
    // A close-up shows one part and nothing of the rest: which bones belong to it.
    bool inFrame(const HumanRig& r, size_t bone) const {
        const int b = (int)bone;
        switch (m_frame) {
        case StageFrame::Heads: return b == r.neck || b == r.head || b == r.headEnd;
        case StageFrame::Hands: return b == r.lowerarm[1] || b == r.hand[1] || b == r.handEnd[1];
        case StageFrame::Feet:  return b == r.calf[1] || b == r.foot[1] || b == r.toe[1];
        default:                return true;
        }
    }
    bool inFrame(const StagePerson& p, size_t bone) const { return inFrame(p.rig, bone); }
    bool inFrame(const SkinVertex& v) const {
        int k = 0;
        for (int i = 1; i < 4; ++i) if (v.weight[i] > v.weight[k]) k = i;
        return inFrame(m_grown, v.bone[k]);
    }
    int stump(const StagePerson& p) const {                       // where the rest of the body is folded into
        return m_frame == StageFrame::Heads ? p.rig.neck : m_frame == StageFrame::Hands ? p.rig.lowerarm[1] : p.rig.calf[1];
    }
    // The point of a person that a close-up lines everybody up on.
    Vec3 anchor(const StagePerson& p) const {
        const std::vector<Vec3>& w = p.pose.worldPos;
        const BodyPlan& b = p.rig.plan;
        switch (m_frame) {
        case StageFrame::Heads: return w[(size_t)p.rig.head] + Vec3(0, kStageChin * b.headSize, 0);
        case StageFrame::Hands: return w[(size_t)p.rig.hand[1]];
        case StageFrame::Feet:  return Vec3(w[(size_t)p.rig.foot[1]].x, w[(size_t)p.rig.root].y, w[(size_t)p.rig.foot[1]].z);
        default:                return w[(size_t)p.rig.root];
        }
    }

    std::vector<int> shown() const {
        std::vector<int> r;
        for (size_t i = 0; i < people.size(); ++i)
            if (m_only < 0 || (int)i == m_only) r.push_back((int)i);
        return r;
    }

    // Puts people list[from..to) into a line and says how much room they need.
    Fit lineUp(const std::vector<int>& list, size_t from, size_t to) {
        m_slots.clear();
        float yaw = 0.0f;
        if (m_view == StageView::Side) yaw = -PI * 0.5f;         // facing the right of the picture
        if (m_view == StageView::Back) yaw = PI;
        if (m_view == StageView::Quarter) yaw = -PI * 0.20f;
        yaw += turn;
        Fit f;
        float total = 0.0f, last = 0.0f;
        for (size_t n = from; n < to; ++n) {
            const StagePerson& p = people[(size_t)list[n]];
            const BodyPlan& b = p.rig.plan;
            Slot s;
            s.who = list[n];
            s.yaw = yaw;
            float g = gap;
            switch (m_frame) {
            case StageFrame::Heads:
                s.half = 0.120f * b.at(BodyZone::Head).x; g = 0.03f;
                f.up = std::max(f.up, (p.ghost ? std::max(kStageHead, stageHeadHeight(p.rig)) : stageHeadHeight(p.rig)) + 0.040f); f.down = std::max(f.down, 0.045f);
                break;
            case StageFrame::Hands:
                s.half = 0.075f * b.at(BodyZone::Hand).z; g = 0.02f;
                f.up = std::max(f.up, 0.05f); f.down = std::max(f.down, b.hand * 1.35f + 0.02f);
                break;
            case StageFrame::Feet:
                s.half = std::max(0.17f * b.at(BodyZone::Foot).z, 0.08f); g = 0.02f;
                f.up = std::max(f.up, b.ankleY + 0.10f); f.down = std::max(f.down, 0.012f);
                break;
            default:
                s.half = bodyHalf(p, yaw);
                if (p.ghost) s.half = std::max(s.half, 0.28f);
                f.up = std::max(f.up, (p.ghost ? std::max(p.rig.height, kRefHeight) : p.rig.height) * 1.02f);
                break;
            }
            total += m_slots.empty() ? s.half : last + g + s.half;
            s.at = Vec3(-total, 0, 0);                            // the first one on the left of the picture
            last = s.half;
            m_slots.push_back(s);
        }
        f.width = total + last;
        for (Slot& s : m_slots) {
            s.at.x += f.width * 0.5f;
            s.m = matTranslate(-anchor(people[(size_t)s.who])) * matFromQuatPos(Quat::rotY(s.yaw), s.at);
        }
        return f;
    }

    static constexpr float kLeft = 64.0f, kTop = 30.0f;
    float strip() const {                                         // names and numbers under the feet, pixels
        size_t lines = 0;
        for (const Slot& s : m_slots) lines = std::max(lines, people[(size_t)s.who].notes.size());
        return showNames ? 16.0f + m_ui.lineHeight() * (float)(1 + lines) : 14.0f;
    }

    // Aims the long lens so that one pixel is mpp metres and the zero line
    // sits just above the strip. Returns the first pixel row anything is on.
    float aim(const Fit& f, float mpp) {
        const float H = (float)m_win.height();
        m_fov = 7.0f * DEG2RAD;
        const float dist = 0.5f * H * mpp / std::tan(m_fov * 0.5f);
        m_stripTop = H - strip();
        m_at = Vec3((kLeft - marginRight) * 0.5f * mpp, -f.down - (H - m_stripTop) * mpp + 0.5f * H * mpp, 0);
        m_eye = m_at + Vec3(0, 0, dist);
        axes();
        return std::max(0.0f, std::floor(m_stripTop - (f.up + f.down) / mpp - kTop));
    }
    void axes() {
        m_fwd = normalize(m_at - m_eye);
        m_rgt = normalizeSafe(cross(Vec3(0, 1, 0), m_fwd), Vec3(1, 0, 0));
        m_up = cross(m_fwd, m_rgt);
    }
    float metresPerPixel(const Fit& f) const {
        const float W = (float)m_win.width(), H = (float)m_win.height();
        return std::max(f.width / std::max(W - kLeft - marginRight, 50.0f),
                        (f.up + f.down) / std::max(H - kTop - strip(), 50.0f));
    }

    bool project(const Vec3& p, float& x, float& y) const {
        const Vec3 d = p - m_eye;
        const float z = dot(d, m_fwd);
        if (z < 0.05f) return false;
        const float W = (float)m_win.width(), H = (float)m_win.height(), k = 0.5f * H / (std::tan(m_fov * 0.5f) * z);
        x = 0.5f * W + dot(d, m_rgt) * k;
        y = 0.5f * H - dot(d, m_up) * k;
        return true;
    }

    void frame(const DevUIInput& in) {
        const float W = (float)m_win.width(), H = (float)m_win.height();
        m_ui.begin(m_win.width(), m_win.height(), in);
        for (const Slot& s : m_slots) drawPersonOverlay(s);
        if (m_stripTop < H) m_ui.fillRect(0, m_stripTop, W, H - m_stripTop, UiColor(0.72f, 0.74f, 0.77f, 1.0f));
        if (showRuler) drawRuler();
        if (showNames) for (const Slot& s : m_slots) drawName(s);
        if (panel) panel(m_ui);
        m_ui.end();
        drawScene();
    }

    // ---- drawing on the finished picture -----------------------------------
    void seg(float x0, float y0, float x1, float y1, const UiColor& c, float t) {
        UiColor soft = c;
        soft.a *= 0.35f;
        m_ui.line2(x0, y0, x1, y1, soft, t + 1.4f);              // the overlay has no antialiasing of its own
        m_ui.line2(x0, y0, x1, y1, c, t);
    }
    void seg3(const Vec3& a, const Vec3& b, const UiColor& c, float t) {
        float x0, y0, x1, y1;
        if (project(a, x0, y0) && project(b, x1, y1)) seg(x0, y0, x1, y1, c, t);
    }
    void dot3(const Vec3& a, const UiColor& c, float px) {
        float x, y;
        if (!project(a, x, y)) return;
        const UiColor edge(0.05f, 0.05f, 0.06f, 0.9f);
        const float r = px * 0.5f;
        for (int k = 0; k < 2; ++k) {                            // a disc out of slices
            const float R = k == 0 ? r + 1.2f : r;
            const int n = std::max(3, (int)(R * 2.0f));
            for (int i = 0; i < n; ++i) {
                const float yy = -R + 2.0f * R * ((float)i + 0.5f) / (float)n;
                const float w = std::sqrt(std::max(0.0f, R * R - yy * yy));
                m_ui.fillRect(x - w, y + yy - R / (float)n, w * 2.0f, 2.0f * R / (float)n + 0.3f, k == 0 ? edge : c);
            }
        }
    }
    void centred(float x, float y, const std::wstring& s, const UiColor& c) {
        const float w = m_ui.measureText(s.c_str());
        m_ui.textAt(std::floor(x - w * 0.5f), std::floor(y), s.c_str(), c);
    }

    void drawRuler() {
        if (m_slots.empty()) return;
        const float W = (float)m_win.width();
        float maxUp = 0.3f, step = 0.10f;
        int label = 5;
        if (m_frame == StageFrame::Bodies) {
            for (const Slot& s : m_slots) maxUp = std::max(maxUp, people[(size_t)s.who].rig.height);
            maxUp = std::ceil(maxUp * 10.0f) * 0.1f;
        } else { step = 0.01f; label = 5; }
        const float lo = m_frame == StageFrame::Hands ? -0.30f : 0.0f;
        const float x3 = m_slots.front().at.x + m_slots.front().half;      // the row's left end
        float ex, ey;
        if (!project(Vec3(x3, 0, 0), ex, ey)) return;
        const float x = m_free ? ex - 20.0f : std::min(56.0f, ex - 6.0f);
        const int n0 = (int)std::lround(lo / step), n1 = (int)std::lround(maxUp / step);
        const UiColor ink(0.10f, 0.11f, 0.13f, 0.95f);
        float yTop = 0, yBot = 0;
        for (int i = n0; i <= n1; ++i) {
            float px, py;
            if (!project(Vec3(x3, (float)i * step, 0), px, py) || py < 0.0f || py > m_stripTop + 1.0f) continue;
            if (yBot == 0.0f) yBot = py;
            yTop = py;
            const bool big = i % label == 0;
            m_ui.fillRect(x - (big ? 12.0f : 6.0f), py - 0.5f, big ? 12.0f : 6.0f, big ? 2.0f : 1.0f, ink);
            if (big) {
                wchar_t b[16];
                swprintf_s(b, L"%d", (int)std::lround((float)i * step * 100.0f));
                m_ui.textRight(x - 14.0f, std::floor(py - m_ui.lineHeight() * 0.5f), b, ink);
                if (showGrid && !m_free) m_ui.fillRect(x, py - 0.5f, W - x + 12.0f - marginRight, 1.0f, UiColor(0.05f, 0.06f, 0.08f, i == 0 ? 0.55f : 0.16f));
            }
        }
        m_ui.fillRect(x - 1.0f, yTop, 2.0f, yBot - yTop, ink);
        m_ui.textAt(6.0f, m_titleY, L"см", ink);
        if (!m_title.empty()) m_ui.textAt(kLeft, m_titleY, m_title.c_str(), ink);
    }

    void drawPersonOverlay(const Slot& s) {
        const StagePerson& p = people[(size_t)s.who];
        const Skeleton& sk = p.rig.skel;
        const auto W3 = [&](const Vec3& v) { return transformPoint(s.m, v); };
        const UiColor side[3] = { UiColor(0.98f, 0.80f, 0.22f), UiColor(0.25f, 0.72f, 1.0f), UiColor(1.0f, 0.42f, 0.36f) };
        const auto colour = [&](size_t i) {                      // the person's left blue, right red, middle yellow
            const std::string& n = sk.bones[i].name;
            const size_t k = n.size();
            if (k > 2 && n[k - 2] == '_' && n[k - 1] == 'l') return side[1];
            if (k > 2 && n[k - 2] == '_' && n[k - 1] == 'r') return side[2];
            return side[0];
        };
        if (p.ghost) drawGhost(s);
        const size_t nb = std::min(sk.bones.size(), p.pose.worldPos.size());
        if (showBones)
            for (size_t i = 2; i < std::min(nb, (size_t)kHumanSkinBoneCount); ++i)
                if (inFrame(p, i) && inFrame(p, (size_t)sk.bones[i].parent)) seg3(W3(p.pose.worldPos[(size_t)sk.bones[i].parent]), W3(p.pose.worldPos[i]), colour(i), 2.4f);
        if (showJoints)
            for (size_t i = 1; i < std::min(nb, (size_t)kHumanSkinBoneCount); ++i)
                if (inFrame(p, i)) dot3(W3(p.pose.worldPos[i]), colour(i), 6.0f);
        if (showSockets)
            for (size_t i = kHumanSkinBoneCount; i < nb; ++i)
                if (inFrame(p, (size_t)sk.bones[i].parent)) dot3(W3(p.pose.worldPos[i]), sk.bones[i].socket ? UiColor(0.45f, 0.95f, 0.45f) : UiColor(0.95f, 0.55f, 0.95f), 4.0f);
        for (const StagePerson::Mark& k : p.marks) dot3(W3(k.at), UiColor(k.colour.x, k.colour.y, k.colour.z), k.px);

        const UiColor ink(0.06f, 0.07f, 0.09f, 0.95f);
        if (showHeads && m_frame == StageFrame::Bodies && !m_free) {
            // The scale of heads: this person measured by their own head, from the crown down.
            const float hh = stageHeadHeight(p.rig), x = s.at.x - s.half - 0.02f, top = p.rig.height;
            for (int k = 0; k < 14 && top - hh * (float)k > 0.0f; ++k) {
                const float a = top - hh * (float)k, b = std::max(0.0f, a - hh);
                float x0, y0, x1, y1;
                if (!project(Vec3(x, a, 0), x0, y0) || !project(Vec3(x, b, 0), x1, y1)) break;
                m_ui.fillRect(x0, y0, 3.0f, y1 - y0, (k & 1) ? UiColor(0.95f, 0.95f, 0.95f, 0.9f) : UiColor(0.15f, 0.16f, 0.2f, 0.9f));
            }
        }
    }

    void drawName(const Slot& s) {
        const StagePerson& p = people[(size_t)s.who];
        float x, y;
        if (!project(s.at, x, y)) return;
        y = m_free ? y + 10.0f : m_stripTop + 6.0f;
        const UiColor ink(0.06f, 0.07f, 0.09f, 0.95f);
        centred(x, y, p.name, ink);
        for (size_t i = 0; i < p.notes.size(); ++i)
            centred(x, y + m_ui.lineHeight() * (float)(i + 1), p.notes[i], UiColor(0.12f, 0.14f, 0.20f, 0.9f));
    }

    // The outer contour of the reference adult: its triangles are filled into a
    // small mask, and an edge belongs to the contour when only one side of it is covered.
    void drawGhost(const Slot& s) {
        const Mesh& m = m_ghost;
        const int gw = m_win.width() / 2, gh = m_win.height() / 2;
        std::vector<Vec3> px(m.cpu.verts.size());
        const Vec3 base = anchorGhost();
        const Mat4 at = matTranslate(-base) * matFromQuatPos(Quat::rotY(s.yaw), s.at);
        for (size_t i = 0; i < px.size(); ++i) {
            float x = -1.0e4f, y = -1.0e4f;
            project(transformPoint(at, m.cpu.verts[i].pos), x, y);
            px[i] = Vec3(x, y, 0);
        }
        std::vector<uint8_t> mask((size_t)gw * (size_t)gh, 0);
        const auto side = [&](size_t t) {
            const Vec3 &a = px[m.cpu.idx[t * 3]], &b = px[m.cpu.idx[t * 3 + 1]], &c = px[m.cpu.idx[t * 3 + 2]];
            return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        };
        for (size_t t = 0; t < m.cpu.idx.size() / 3; ++t) {
            if (!inFrame(m.cpu.verts[m.cpu.idx[t * 3]])) continue;
            const Vec3 a = px[m.cpu.idx[t * 3]] * 0.5f, b = px[m.cpu.idx[t * 3 + 1]] * 0.5f, c = px[m.cpu.idx[t * 3 + 2]] * 0.5f;
            const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
            if (std::fabs(area) < 1.0e-6f) continue;
            const int x0 = std::max(0, (int)std::floor(std::min({ a.x, b.x, c.x }))), x1 = std::min(gw - 1, (int)std::ceil(std::max({ a.x, b.x, c.x })));
            const int y0 = std::max(0, (int)std::floor(std::min({ a.y, b.y, c.y }))), y1 = std::min(gh - 1, (int)std::ceil(std::max({ a.y, b.y, c.y })));
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) {
                    const float qx = (float)x + 0.5f, qy = (float)y + 0.5f;
                    const float u = ((b.x - a.x) * (qy - a.y) - (b.y - a.y) * (qx - a.x)) / area;
                    const float v = ((c.x - b.x) * (qy - b.y) - (c.y - b.y) * (qx - b.x)) / area;
                    const float w = ((a.x - c.x) * (qy - c.y) - (a.y - c.y) * (qx - c.x)) / area;
                    if (u >= -0.02f && v >= -0.02f && w >= -0.02f) mask[(size_t)y * (size_t)gw + (size_t)x] = 1;
                }
        }
        const auto covered = [&](float x, float y) {
            const int ix = (int)std::floor(x * 0.5f), iy = (int)std::floor(y * 0.5f);
            return ix >= 0 && iy >= 0 && ix < gw && iy < gh && mask[(size_t)iy * (size_t)gw + (size_t)ix] != 0;
        };
        for (const Edge& e : m.edges) {
            if (!inFrame(m.cpu.verts[e.a]) || !inFrame(m.cpu.verts[e.b])) continue;
            if (e.t1 >= 0 && (side((size_t)e.t0) > 0.0f) == (side((size_t)e.t1) > 0.0f)) continue;
            const Vec3 a = px[e.a], b = px[e.b], d = b - a;
            const float l = std::sqrt(d.x * d.x + d.y * d.y);
            if (l < 0.3f) continue;
            const float nx = -d.y / l * 3.5f, ny = d.x / l * 3.5f, mx = (a.x + b.x) * 0.5f, my = (a.y + b.y) * 0.5f;
            if (covered(mx + nx, my + ny) == covered(mx - nx, my - ny)) continue;
            seg(a.x, a.y, b.x, b.y, UiColor(0.10f, 0.12f, 0.16f, 0.65f), 1.5f);
        }
    }
    Vec3 anchorGhost() const {
        const std::vector<Vec3>& w = m_ghostPose.worldPos;
        switch (m_frame) {
        case StageFrame::Heads: return w[(size_t)m_grown.head] + Vec3(0, kStageChin, 0);
        case StageFrame::Hands: return w[(size_t)m_grown.hand[1]];
        case StageFrame::Feet:  return Vec3(w[(size_t)m_grown.foot[1]].x, 0, 0);
        default:                return Vec3();
        }
    }

    // ---- the scene -----------------------------------------------------------
    void drawThings(bool depthOnly) {
        if (backdrop) {
            if (!depthOnly) {
                Material m;
                m.roughness = 0.95f;
                m_gfx.setMaterial(m);
            }
            const Vec3 grey(0.50f, 0.51f, 0.53f);
            const float floorY = m_frame == StageFrame::Bodies || m_frame == StageFrame::Feet ? -0.05f : -6.0f;
            m_gfx.drawStatic(m_box, matScale(Vec3(60, 0.1f, 40)) * matTranslate(Vec3(0, floorY, 0)), grey, depthOnly);
            if (!m_free) m_gfx.drawStatic(m_box, matScale(Vec3(60, 30, 0.2f)) * matTranslate(Vec3(0, 5, -3.2f)), grey, depthOnly);       // no shadow reaches it
        }
        if (!showMesh) return;
        std::vector<Mat4> b;
        for (const Slot& s : m_slots) {
            const StagePerson& p = people[(size_t)s.who];
            if (p.bones.empty()) stageSkin(m_ref.skel, p.rig, p.pose, b);
            else b = p.bones;
            // BodyFit::palette may carry two more matrices after the bones: the shape
            // of a child's head. They are numbers, not places.
            const size_t nb = std::min(b.size(), (size_t)kHumanSkinBoneCount);
            if (m_frame != StageFrame::Bodies)
                for (size_t i = 0; i < nb; ++i)
                    if (!inFrame(p, i)) b[i] = matScale(Vec3(0.0f)) * matTranslate(p.pose.worldPos[(size_t)stump(p)]);
            for (size_t i = 0; i < nb; ++i) b[i] = b[i] * s.m;
            m_gfx.setBones(b.data(), (int)b.size());
            for (int part : { p.mesh, p.mesh2 }) {
                if (part < 0 || part >= (int)m_meshes.size()) continue;
                m_gfx.setSurface(m_meshes[(size_t)part].maps);
                m_gfx.drawSkinned(m_meshes[(size_t)part].gpu, p.tint, depthOnly);
            }
            m_gfx.setSurface(nullptr);
        }
    }

    void drawScene() {
        const float aspect = (float)m_win.width() / (float)std::max(1, m_win.height());
        const float dist = length(m_at - m_eye), th = std::tan(m_fov * 0.5f);
        const Vec3 sun = normalize(Vec3(0.55f, 0.75f, 0.85f));
        CascadeView cv;
        cv.camPos = m_eye; cv.camFwd = m_fwd; cv.camRight = m_rgt; cv.camUp = m_up;
        cv.tanHalfFovY = th;
        cv.aspect = aspect;
        cv.nearZ = std::max(0.05f, dist - 3.0f);
        cv.farZ = dist + 4.0f;
        cv.lightDir = sun;
        m_gfx.fitShadowCascades(cv);
        FrameConstants fc;
        fc.viewProj = matLookAtLH(m_eye, m_at, Vec3(0, 1, 0)) *
                      matPerspectiveLH(m_fov, aspect, std::max(0.05f, dist * 0.25f), dist + 80.0f);
        fc.camPos[0] = m_eye.x; fc.camPos[1] = m_eye.y; fc.camPos[2] = m_eye.z; fc.camPos[3] = 1.0f;
        fc.lightDir[0] = sun.x; fc.lightDir[1] = sun.y; fc.lightDir[2] = sun.z; fc.lightDir[3] = 0.90f;
        fc.lightColor[0] = 1.45f; fc.lightColor[1] = 1.40f; fc.lightColor[2] = 1.32f; fc.lightColor[3] = 0.80f;
        fc.fog[0] = 900.0f; fc.fog[1] = 2000.0f;
        fc.sky[0] = 0.70f; fc.sky[1] = 0.74f; fc.sky[2] = 0.80f;
        fc.camRight[0] = m_rgt.x; fc.camRight[1] = m_rgt.y; fc.camRight[2] = m_rgt.z; fc.camRight[3] = th * aspect;
        fc.camUp[0] = m_up.x; fc.camUp[1] = m_up.y; fc.camUp[2] = m_up.z; fc.camUp[3] = th;
        fc.camFwd[0] = m_fwd.x; fc.camFwd[1] = m_fwd.y; fc.camFwd[2] = m_fwd.z;
        m_gfx.setFrameConstants(fc);
        m_gfx.clearLights();
        for (int c = 0; c < kShadowCascades; ++c) { m_gfx.beginShadowPass(c); drawThings(true); }
        m_gfx.beginDepthPrepass();
        drawThings(true);
        m_gfx.endDepthPrepass();
        m_gfx.beginScenePass();
        m_gfx.drawSky();
        drawThings(false);
        m_gfx.present(false, 1.0f / 60.0f);
    }

    Window   m_win;
    Renderer m_gfx;
    DevUI    m_ui;
    ULONG_PTR m_gdi = 0;
    HumanRig m_ref;
    std::vector<Mesh> m_meshes;
    Mesh m_ghost;                               // never on the card
    Pose m_ghostPose;
    HumanRig m_grown;                           // who the outline is: a real man of 1.79 m
    GpuMesh  m_box;
    std::vector<Slot> m_slots;
    struct Tile { std::string file; int w, h; };
    std::vector<Tile> m_tiles;
    std::string  m_dir;
    std::wstring m_title;
    float m_titleY = 6.0f, m_stripTop = 1.0e6f;
    StageFrame m_frame = StageFrame::Bodies;
    StageView  m_view = StageView::Front;
    int   m_only = -1, m_across = 2;
    bool  m_open = false, m_warm = false, m_free = false;
    Vec3  m_eye = Vec3(0, 1, 20), m_at = Vec3(0, 1, 0), m_fwd, m_rgt, m_up;
    float m_fov = 7.0f * DEG2RAD;
};

} // namespace pm
