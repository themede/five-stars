// =============================================================================
//  phys_view.cpp - looking at the physics, on its own.
//
//  The module tests (phys_core and the ones after it) check the numbers. This
//  checks the picture: that a lattice that is supposed to be resting on a
//  step is on the step and not half through it, that a crumpled nose is
//  crumpled where the wall was, that a body lying on the ground lies like a
//  body.
//
//  Like damage_view it links nothing but the physics, the window and the
//  renderer: no crowd, no car game, no animation. Each scene runs on fixed
//  steps from a script, so the frames are the same on every run and can be
//  compared between builds.
//
//    phys_view.exe <scene>
//
//  writes pv_<scene>_<k>.bmp at the scene's shot times and pv_<scene>.log
//  with the numbers at each shot, into the working directory.
//
//  Scenes (one per stage that has something to look at):
//    cubes   F1  twenty lattice cubes thrown onto steps, a post and a ramp
//
//  Beams are drawn as thin rods coloured by how far they have flowed for good:
//  grey-blue = as built, yellow = 5% shorter or longer, red = 20% and more.
//  Broken beams are not drawn. Rigid bodies are drawn as their boxes.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\phys_view.cpp src\core\Window.cpp src\render\Renderer.cpp
//       src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp
//       src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp
//       src\render\Png.cpp src\render\Jpeg.cpp
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_view.exe
//       /link d3d11.lib dxgi.lib d3dcompiler.lib dxguid.lib user32.lib gdi32.lib
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "../src/core/Window.h"
#include "../src/render/Renderer.h"
#include "../src/phys/World.h"

using namespace pm;

// ------------------------------------------------------- scene geometry -----
// The same pair MeshBuilder.h calls SimpleMeshData, without including the
// mesh builder (and the character rig behind it).
struct SimpleMeshData {
    std::vector<SimpleVertex> verts;
    std::vector<uint32_t> idx;
};

static void buildPlane(float half, const Vec3& color, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    const int n = 24;
    for (int z = 0; z <= n; ++z) {
        for (int x = 0; x <= n; ++x) {
            SimpleVertex v;
            v.pos = Vec3(lerpf(-half, half, (float)x / (float)n), 0.0f,
                         lerpf(-half, half, (float)z / (float)n));
            v.nrm = Vec3(0, 1, 0);
            v.col = color;
            v.uv[0] = v.pos.x;
            v.uv[1] = v.pos.z;
            v.tan[0] = 127; v.tan[1] = 0; v.tan[2] = 0; v.tan[3] = 127;
            out.verts.push_back(v);
        }
    }
    for (int z = 0; z < n; ++z) {
        for (int x = 0; x < n; ++x) {
            const uint32_t a = (uint32_t)(z * (n + 1) + x);
            const uint32_t b = a + 1, c = a + (uint32_t)n + 2, d = a + (uint32_t)n + 1;
            out.idx.push_back(a); out.idx.push_back(d); out.idx.push_back(c);
            out.idx.push_back(a); out.idx.push_back(c); out.idx.push_back(b);
        }
    }
}

static void pushQuad(std::vector<SimpleVertex>& vs, std::vector<uint32_t>& is,
                     const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3,
                     const Vec3& n, const Vec3& col) {
    const uint32_t base = (uint32_t)vs.size();
    const Vec3 ps[4] = { p0, p1, p2, p3 };
    Vec3 tg = normalizeSafe(p1 - p0, Vec3(1, 0, 0));
    for (int k = 0; k < 4; ++k) {
        SimpleVertex sv;
        sv.pos = ps[k];
        sv.nrm = n;
        sv.col = col;
        sv.uv[0] = (k == 1 || k == 2) ? 1.0f : 0.0f;
        sv.uv[1] = (k >= 2) ? 1.0f : 0.0f;
        sv.tan[0] = (int8_t)(tg.x * 127.0f); sv.tan[1] = (int8_t)(tg.y * 127.0f);
        sv.tan[2] = (int8_t)(tg.z * 127.0f); sv.tan[3] = 127;
        vs.push_back(sv);
    }
    // The engine's winding rule (MeshOrient.h): the geometric cross product of
    // a front face points along its normal.
    if (dot(cross(p1 - p0, p2 - p0), n) > 0.0f) {
        is.push_back(base); is.push_back(base + 1); is.push_back(base + 2);
        is.push_back(base); is.push_back(base + 2); is.push_back(base + 3);
    } else {
        is.push_back(base); is.push_back(base + 2); is.push_back(base + 1);
        is.push_back(base); is.push_back(base + 3); is.push_back(base + 2);
    }
}

static void buildUnitBox(SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    struct Face { Vec3 n, u, v; };
    const Face faces[6] = {
        { Vec3(0, 0,-1), Vec3(-1, 0, 0), Vec3(0, 1, 0) },
        { Vec3(0, 0, 1), Vec3( 1, 0, 0), Vec3(0, 1, 0) },
        { Vec3(-1, 0, 0), Vec3(0, 0, 1), Vec3(0, 1, 0) },
        { Vec3( 1, 0, 0), Vec3(0, 0,-1), Vec3(0, 1, 0) },
        { Vec3(0, 1, 0), Vec3( 1, 0, 0), Vec3(0, 0, 1) },
        { Vec3(0,-1, 0), Vec3( 1, 0, 0), Vec3(0, 0,-1) },
    };
    for (int f = 0; f < 6; ++f) {
        const Vec3 c = faces[f].n * 0.5f, u = faces[f].u * 0.5f, v = faces[f].v * 0.5f;
        pushQuad(out.verts, out.idx, c - u - v, c + u - v, c + u + v, c - u + v, faces[f].n, Vec3(1, 1, 1));
    }
}

// A mesh rebuilt from the simulation every frame: the beams of every soft
// body as thin square rods, and their skin triangles if they have any.
class DynMesh {
public:
    void release() { m_mesh.release(); m_vcap = m_icap = 0; }
    const GpuMesh& gpu() const { return m_mesh; }
    bool empty() const { return m_mesh.indexCount == 0; }

    void upload(Renderer& gfx, const std::vector<SimpleVertex>& vs, const std::vector<uint32_t>& is) {
        if (vs.empty() || is.empty()) { m_mesh.indexCount = 0; return; }
        if (vs.size() > m_vcap || is.size() > m_icap) {
            m_mesh.release();
            m_vcap = vs.size() * 2;
            m_icap = is.size() * 2;
            D3D11_BUFFER_DESC bd = {};
            bd.ByteWidth = (UINT)(m_vcap * sizeof(SimpleVertex));
            bd.Usage = D3D11_USAGE_DYNAMIC;
            bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
            bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
            gfx.device()->CreateBuffer(&bd, nullptr, &m_mesh.vb);
            D3D11_BUFFER_DESC ib = bd;
            ib.ByteWidth = (UINT)(m_icap * sizeof(uint32_t));
            ib.BindFlags = D3D11_BIND_INDEX_BUFFER;
            gfx.device()->CreateBuffer(&ib, nullptr, &m_mesh.ib);
            m_mesh.stride = sizeof(SimpleVertex);
        }
        D3D11_MAPPED_SUBRESOURCE map = {};
        if (SUCCEEDED(gfx.context()->Map(m_mesh.vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &map))) {
            std::memcpy(map.pData, vs.data(), vs.size() * sizeof(SimpleVertex));
            gfx.context()->Unmap(m_mesh.vb, 0);
        }
        if (SUCCEEDED(gfx.context()->Map(m_mesh.ib, 0, D3D11_MAP_WRITE_DISCARD, 0, &map))) {
            std::memcpy(map.pData, is.data(), is.size() * sizeof(uint32_t));
            gfx.context()->Unmap(m_mesh.ib, 0);
        }
        m_mesh.indexCount = (uint32_t)is.size();
    }

private:
    GpuMesh m_mesh;
    size_t m_vcap = 0, m_icap = 0;
};

static Vec3 strainColour(float s) {
    const Vec3 cold(0.46f, 0.52f, 0.60f), warm(0.95f, 0.80f, 0.15f), hot(0.90f, 0.12f, 0.08f);
    if (s < 0.05f) return lerp(cold, warm, s / 0.05f);
    return lerp(warm, hot, saturate((s - 0.05f) / 0.15f));
}

static void addRod(std::vector<SimpleVertex>& vs, std::vector<uint32_t>& is,
                   const Vec3& a, const Vec3& b, float thick, const Vec3& col) {
    const Vec3 d = b - a;
    const float L = length(d);
    if (L < 1.0e-5f) return;
    const Vec3 ax = d / L;
    const Vec3 ref = std::fabs(ax.y) < 0.9f ? Vec3(0, 1, 0) : Vec3(1, 0, 0);
    const Vec3 u = normalize(cross(ax, ref)) * (thick * 0.5f);
    const Vec3 v = normalize(cross(ax, u)) * (thick * 0.5f);
    const Vec3 sides[4][2] = { { u, v }, { v, -1.0f * u }, { -1.0f * u, -1.0f * v }, { -1.0f * v, u } };
    for (int k = 0; k < 4; ++k) {
        const Vec3 s0 = sides[k][0] + sides[k][1] * -1.0f;   // one edge of the face
        const Vec3 s1 = sides[k][0] + sides[k][1];
        const Vec3 n = normalize(sides[k][0]);
        pushQuad(vs, is, a + s0, b + s0, b + s1, a + s1, n, col);
    }
}

static void buildSoftMesh(const std::vector<SoftBody*>& softs, float thick,
                          std::vector<SimpleVertex>& vs, std::vector<uint32_t>& is) {
    vs.clear();
    is.clear();
    for (const SoftBody* b : softs) {
        for (const Beam& bm : b->beams) {
            if (bm.broken) continue;
            const float s = std::fabs(bm.rest - bm.rest0) / bm.rest0;
            addRod(vs, is, b->x[bm.a], b->x[bm.b], thick, strainColour(s));
        }
        // Skin, both sides: a lattice has no inside the renderer could know.
        for (const SoftTri& t : b->tris) {
            const Vec3 p0 = b->x[t.a], p1 = b->x[t.b], p2 = b->x[t.c];
            const Vec3 n = normalizeSafe(cross(p1 - p0, p2 - p0), Vec3(0, 1, 0));
            const uint32_t base = (uint32_t)vs.size();
            for (const Vec3& p : { p0, p1, p2 }) {
                SimpleVertex sv;
                sv.pos = p; sv.nrm = n; sv.col = Vec3(0.62f, 0.10f, 0.08f);
                sv.uv[0] = p.x; sv.uv[1] = p.z;
                sv.tan[0] = 127; sv.tan[1] = 0; sv.tan[2] = 0; sv.tan[3] = 127;
                vs.push_back(sv);
            }
            is.push_back(base); is.push_back(base + 1); is.push_back(base + 2);
            for (const Vec3& p : { p0, p2, p1 }) {
                SimpleVertex sv;
                sv.pos = p; sv.nrm = -1.0f * n; sv.col = Vec3(0.30f, 0.30f, 0.32f);
                sv.uv[0] = p.x; sv.uv[1] = p.z;
                sv.tan[0] = 127; sv.tan[1] = 0; sv.tan[2] = 0; sv.tan[3] = 127;
                vs.push_back(sv);
            }
            is.push_back(base + 3); is.push_back(base + 4); is.push_back(base + 5);
        }
    }
}

// ---------------------------------------------------------------- scenes ----
struct Scene {
    std::string name;
    StaticWorld world;
    PhysWorld   pw;
    std::vector<std::unique_ptr<SoftBody>> softs;
    std::vector<float> shots;               // seconds
    float duration = 0.0f;
    // camera: orbit around `focus`
    Vec3  focus = Vec3(0, 0.5f, 0);
    float camDist = 7.0f, camHeight = 2.6f, camAng = 2.3f, camSpin = 0.0f;
    float rodThick = 0.012f;
    std::function<void(Scene&, float t)> tick;            // before each step
    std::function<void(Scene&, FILE*, float t)> report;   // at each shot

    std::vector<SoftBody*> softList() const {
        std::vector<SoftBody*> v;
        for (auto& s : softs) v.push_back(s.get());
        return v;
    }
};

// A cube of n^3 nodes, spacing d, every neighbour within the diagonal joined
// (the same lattice phys_core rests and throws).
static void buildCube(SoftBody& b, const Vec3& corner, int n, float d, float nodeMass, float k,
                      float yieldF) {
    b.clear();
    for (int z = 0; z < n; ++z)
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x)
                b.addNode(corner + Vec3((float)x, (float)y, (float)z) * d, nodeMass, 0.03f, 0, NodeSurface);
    const float reach = d * 1.8f;
    for (int i = 0; i < b.nodeCount(); ++i)
        for (int j = i + 1; j < b.nodeCount(); ++j)
            if (length(b.x[(size_t)j] - b.x[(size_t)i]) < reach) {
                BeamSpec s; s.a = i; s.b = j; s.k = k; s.c = 40.0f;
                s.yieldC = yieldF; s.yieldT = yieldF * 1.5f;
                b.addBeam(s);
            }
    b.finalize();
}

static void sceneCubes(Scene& sc) {
    // phys_core's "threads" pile, to look at: steps, a post, a tilted plank.
    sc.world.setGround(0.0f);
    for (int i = 0; i < 6; ++i)
        sc.world.addBox(Vec3(-3.0f + (float)i, 0.15f * (float)(i + 1), 0.0f),
                        Vec3(0.5f, 0.15f * (float)(i + 1), 3.0f));
    sc.world.addCapsule(Vec3(1.5f, 0.0f, -1.5f), Vec3(1.5f, 2.0f, -1.5f), 0.08f);
    sc.world.addOBox(Vec3(-1.0f, 0.4f, 2.0f), Vec3(1.0f, 0.1f, 0.6f), Quat::rotZ(0.4f));
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    for (int i = 0; i < 20; ++i) {
        auto b = std::make_unique<SoftBody>();
        buildCube(*b, Vec3(-3.5f + 0.37f * (float)i, 2.0f + 0.13f * (float)(i % 5), -2.5f + 0.26f * (float)i),
                  3, 0.15f, 1.0f, 8.0e5f, 900.0f);
        b->setVelocity(Vec3(0.6f * (float)((i % 3) - 1), -2.0f, 1.1f), Vec3(0.0f, 1.0f, 2.0f),
                       b->centerOfMass());
        sc.pw.add(b.get());
        sc.softs.push_back(std::move(b));
    }
    sc.shots = { 0.25f, 0.6f, 1.2f, 3.0f };
    sc.focus = Vec3(-0.5f, 0.6f, 0.0f);
    sc.camDist = 7.5f; sc.camHeight = 3.4f; sc.camAng = 2.6f; sc.camSpin = 0.05f;
    sc.report = [](Scene& s, FILE* f, float t) {
        float lowest = 1e9f, work = 0.0f;
        int awake = 0, broken = 0;
        for (auto& b : s.softs) {
            for (const Vec3& p : b->x) lowest = std::min(lowest, p.y);
            work += b->plasticWork();
            awake += b->awake() ? 1 : 0;
            broken += b->brokenBeams();
        }
        std::fprintf(f, "t=%5.2f  lowest node %.3f m  awake %d/20  plastic work %.1f J  broken %d\n",
                     t, lowest, awake, work, broken);
    };
}

static bool makeScene(const std::string& name, Scene& sc) {
    sc.name = name;
    if (name == "cubes") { sceneCubes(sc); }
    else return false;
    sc.duration = sc.shots.empty() ? 1.0f : sc.shots.back();
    return true;
}

// ---------------------------------------------------------------------------
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    std::string sceneName = "cubes";
    if (__argc > 1) {
        char buf[64] = {};
        size_t conv = 0;
        wcstombs_s(&conv, buf, __wargv[1], sizeof(buf) - 1);
        sceneName = buf;
    }
    Scene sc;
    if (!makeScene(sceneName, sc)) {
        MessageBoxA(nullptr, ("no such scene: " + sceneName).c_str(), "phys_view", MB_ICONERROR);
        return 2;
    }

    Window win;
    if (!win.create(L"phys view", 1280, 720)) return 1;
    Renderer gfx;
    if (!gfx.init(win.hwnd(), win.width(), win.height())) {
        MessageBoxA(win.hwnd(), gfx.lastError().c_str(), "renderer", MB_ICONERROR);
        return 1;
    }

    SimpleMeshData md;
    buildPlane(60.0f, Vec3(0.36f, 0.40f, 0.32f), md);
    GpuMesh ground = gfx.createSimpleMesh(md.verts, md.idx);
    buildUnitBox(md);
    GpuMesh box = gfx.createSimpleMesh(md.verts, md.idx);
    DynMesh softMesh;
    std::vector<SimpleVertex> vs;
    std::vector<uint32_t> is;

    FILE* log = nullptr;
    fopen_s(&log, ("pv_" + sc.name + ".log").c_str(), "w");

    const float kFrame = 1.0f / 60.0f;
    size_t nextShot = 0;
    float t = 0.0f;
    const std::vector<SoftBody*> softs = sc.softList();

    while (nextShot < sc.shots.size()) {
        win.beginFrame();
        if (!win.pumpMessages()) break;
        if (sc.tick) sc.tick(sc, t);
        sc.pw.step(kFrame);
        t += kFrame;

        buildSoftMesh(softs, sc.rodThick, vs, is);
        softMesh.upload(gfx, vs, is);

        const Vec3 focus = sc.focus;
        const float ang = sc.camAng + t * sc.camSpin;
        const Vec3 eye = focus + Vec3(std::sin(ang) * sc.camDist, sc.camHeight, std::cos(ang) * sc.camDist);
        const float aspect = (float)win.width() / (float)std::max(1, win.height());
        const Mat4 viewM = matLookAtLH(eye, focus, Vec3(0, 1, 0));
        const Mat4 projM = matPerspectiveLH(55.0f * DEG2RAD, aspect, 0.1f, 300.0f);
        const Vec3 fwd = normalize(focus - eye);
        const Vec3 rgt = normalizeSafe(cross(Vec3(0, 1, 0), fwd), Vec3(1, 0, 0));
        const Vec3 upv = cross(fwd, rgt);
        const Vec3 lightDir = normalize(Vec3(0.45f, 0.78f, 0.30f));

        CascadeView cv;
        cv.camPos = eye; cv.camFwd = fwd; cv.camRight = rgt; cv.camUp = upv;
        cv.tanHalfFovY = std::tan(27.5f * DEG2RAD);
        cv.aspect = aspect;
        cv.nearZ = 0.1f;
        cv.farZ = 40.0f;
        cv.lightDir = lightDir;
        gfx.fitShadowCascades(cv);

        FrameConstants fc;
        fc.viewProj = viewM * projM;
        fc.camPos[0] = eye.x; fc.camPos[1] = eye.y; fc.camPos[2] = eye.z; fc.camPos[3] = t;
        fc.lightDir[0] = lightDir.x; fc.lightDir[1] = lightDir.y; fc.lightDir[2] = lightDir.z;
        fc.lightDir[3] = 0.80f;
        fc.lightColor[0] = 1.05f; fc.lightColor[1] = 0.98f; fc.lightColor[2] = 0.88f; fc.lightColor[3] = 0.85f;
        fc.fog[0] = 40.0f; fc.fog[1] = 220.0f;
        fc.sky[0] = 0.56f; fc.sky[1] = 0.69f; fc.sky[2] = 0.86f;
        fc.camRight[0] = rgt.x; fc.camRight[1] = rgt.y; fc.camRight[2] = rgt.z;
        fc.camRight[3] = cv.tanHalfFovY * aspect;
        fc.camUp[0] = upv.x; fc.camUp[1] = upv.y; fc.camUp[2] = upv.z;
        fc.camUp[3] = cv.tanHalfFovY;
        fc.camFwd[0] = fwd.x; fc.camFwd[1] = fwd.y; fc.camFwd[2] = fwd.z;
        gfx.setFrameConstants(fc);
        gfx.clearLights();
        // A test picture wants everything sharp: no depth of field, no blur.
        gfx.post().dof = false;
        gfx.post().motionBlur = false;

        auto drawScene = [&](bool shadowPass) {
            if (!shadowPass) gfx.setMaterial(Materials::concrete());
            for (int i = 0; i < sc.world.count(); ++i) {
                if (!sc.world.enabled(i)) continue;
                const StaticShape& s = sc.world.shape(i);
                const Vec3 tint(0.72f, 0.70f, 0.66f);
                if (s.kind == StaticKind::Box)
                    gfx.drawStatic(box, matScale(s.h * 2.0f) * matTranslate(s.c), tint, shadowPass);
                else if (s.kind == StaticKind::OBox)
                    gfx.drawStatic(box, matScale(s.h * 2.0f) * matFromQuatPos(s.q, s.c), tint, shadowPass);
                else if (s.kind == StaticKind::Capsule) {
                    const Vec3 d = s.h - s.c;
                    const Quat q = fromTo(Vec3(0, 1, 0), normalizeSafe(d, Vec3(0, 1, 0)));
                    gfx.drawStatic(box, matScale(Vec3(s.r * 2.0f, length(d) + s.r * 2.0f, s.r * 2.0f)) *
                                            matFromQuatPos(q, (s.c + s.h) * 0.5f), tint, shadowPass);
                }
            }
            if (!shadowPass) gfx.setMaterial(Materials::gunmetal());
            const RigidSet& rs = sc.pw.rigids();
            for (int i = 0; i < rs.bodyCount(); ++i) {
                const RigidBody& b = rs.body(i);
                if (!b.alive) continue;
                Vec3 ext = b.half * 2.0f;
                if (b.shape != RigidShapeKind::Box)
                    ext = Vec3(b.radius * 2.0f, b.half.y * 2.0f + b.radius * 2.0f, b.radius * 2.0f);
                const Vec3 tint = b.awake ? Vec3(0.75f, 0.55f, 0.35f) : Vec3(0.45f, 0.45f, 0.50f);
                gfx.drawStatic(box, matScale(ext) * b.matrix(), tint, shadowPass);
            }
            if (!softMesh.empty()) {
                if (!shadowPass) gfx.setMaterial(Materials::polymer());
                gfx.drawStatic(softMesh.gpu(), Mat4::identity(), Vec3(1, 1, 1), shadowPass);
            }
        };

        for (int c = 0; c < kShadowCascades; ++c) {
            gfx.beginShadowPass(c);
            drawScene(true);
        }
        gfx.beginDepthPrepass();
        if (sc.world.hasGround()) {
            gfx.setMaterial(Materials::dirt());
            gfx.drawStatic(ground, Mat4::identity(), Vec3(1, 1, 1), true);
        }
        drawScene(true);
        gfx.endDepthPrepass();

        gfx.beginScenePass();
        gfx.drawSky();
        if (sc.world.hasGround()) {
            gfx.setMaterial(Materials::dirt());
            gfx.drawStatic(ground, Mat4::identity(), Vec3(1, 1, 1), false);
        }
        drawScene(false);
        gfx.present(false, kFrame);

        if (t >= sc.shots[nextShot] - 1.0e-4f) {
            wchar_t file[128];
            swprintf_s(file, L"pv_%hs_%d.bmp", sc.name.c_str(), (int)nextShot);
            const bool ok = gfx.saveScreenshot(file);
            if (log) {
                std::fprintf(log, "%-22ls ok=%d  ", file, ok ? 1 : 0);
                if (sc.report) sc.report(sc, log, t);
                else std::fprintf(log, "t=%5.2f\n", t);
                std::fflush(log);
            }
            ++nextShot;
        }
    }

    if (log) std::fclose(log);
    sc.pw.shutdown();
    softMesh.release();
    ground.release();
    box.release();
    gfx.shutdown();
    win.destroy();
    return 0;
}
