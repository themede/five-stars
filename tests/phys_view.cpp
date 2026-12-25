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
//    phys_view.exe <scene> live      for eyes, not for files: at the pace of the
//                                    clock until a key says otherwise (tools/phys/live.js)
//
//  writes pv_<scene>_<k>.bmp at the scene's shot times and pv_<scene>.log
//  with the numbers at each shot, into the working directory.
//
//  Scenes (one per stage that has something to look at):
//    cubes   F1  twenty lattice cubes thrown onto steps, a post and a ramp
//    tower   F2  ten boxes stacked; at 3 s a heavy ball knocks them down
//    fall    F2  two bodies of sixteen parts: one dropped face down from a
//                metre, one pushed off the top of a flight of steps
//    city    F3  phys_city's thousand boxes, balls and capsules dropped on
//                the district, seen from over the plaza heap
//    crash30, crash60, crash100
//            F4  the hatchback's lattice into a rigid wall, as phys_car runs
//                it, seen from the side; crash60x is the same without the
//                skin, beams only
//    corner50
//            F5  the hatchback on its chassis, a quarter of the nose into a
//                wall at 50 km/h; the last shot is the wheels from above
//                (the chassis' tyres, drawn as blocks)
//    skin60, skin60q
//            F6  the hatchback built to its drawn body into the wall at
//                60 km/h, drawn as the game draws it: the lofted body carried
//                by the lattice (src/game/CarSkin), no beams; skin60 from the
//                side, skin60q from above the crushed corner
//
//  Beams are drawn as thin rods coloured by how far they have flowed for good:
//  grey-blue = as built, yellow = 5% shorter or longer, red = 20% and more.
//  Broken beams are not drawn. Rigid bodies are drawn as their shapes, orange
//  while awake and grey once asleep.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\phys_view.cpp src\core\Window.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//       src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp
//       src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp
//       src\render\Png.cpp src\render\Jpeg.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp
//       /I "%VULKAN_SDK%\Include"
//       src\phys\Static.cpp src\phys\Soft.cpp src\phys\Rigid.cpp src\phys\Collide.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       src\world\City.cpp src\world\Roads.cpp src\world\Sidewalks.cpp
//       src\world\Ground.cpp src\world\Water.cpp
//       src\phys\CarLattice.cpp src\phys\CarHybrid.cpp src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp
//       src\vehicle\Engine.cpp src\phys\SkinBind.cpp src\game\CarSkin.cpp src\game\CarBody.cpp
//       src\damage\VehicleDamage.cpp src\damage\Deform.cpp
//       /Fobuild\tobj\ /Fe:build\phys_view.exe
//       /link user32.lib gdi32.lib
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "../src/core/Window.h"
#include "../src/vehicle/VehicleFile.h"
#include "../src/render/Renderer.h"
#include "../src/phys/Hull.h"
#include "../src/phys/World.h"
#include "phys_human.h"
#include "phys_citydrop.h"
#include "phys_car.h"
#include "../src/game/CarSkin.h"

using namespace pm;

// ------------------------------------------------------- scene geometry -----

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

static void pushTri(SimpleMeshData& out, const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& n, const Vec3& col) {
    const uint32_t base = (uint32_t)out.verts.size();
    const Vec3 tg = normalizeSafe(p1 - p0, Vec3(1, 0, 0));
    for (const Vec3& p : { p0, p1, p2 }) {
        SimpleVertex sv;
        sv.pos = p;
        sv.nrm = n;
        sv.col = col;
        sv.uv[0] = dot(p, tg);
        sv.uv[1] = dot(p, cross(n, tg));
        sv.tan[0] = (int8_t)(tg.x * 127.0f); sv.tan[1] = (int8_t)(tg.y * 127.0f);
        sv.tan[2] = (int8_t)(tg.z * 127.0f); sv.tan[3] = 127;
        out.verts.push_back(sv);
    }
    const bool along = dot(cross(p1 - p0, p2 - p0), n) > 0.0f;      // pushQuad's winding
    out.idx.push_back(base);
    out.idx.push_back(base + (along ? 1 : 2));
    out.idx.push_back(base + (along ? 2 : 1));
}

static void buildHullMesh(const Hull& h, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    for (const Hull::Face& fc : h.faces)
        for (int k = 1; k + 1 < (int)fc.count; ++k)
            pushTri(out, h.verts[h.loop[fc.first]], h.verts[h.loop[(size_t)(fc.first + k)]], h.verts[h.loop[(size_t)(fc.first + k + 1)]], fc.n, Vec3(1, 1, 1));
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

static void pushTri(SimpleMeshData& m, const Vec3& p0, const Vec3& p1, const Vec3& p2,
                    const Vec3& n0, const Vec3& n1, const Vec3& n2) {
    const uint32_t base = (uint32_t)m.verts.size();
    const Vec3 ps[3] = { p0, p1, p2 }, ns[3] = { n0, n1, n2 };
    for (int k = 0; k < 3; ++k) {
        SimpleVertex sv;
        sv.pos = ps[k];
        sv.nrm = ns[k];
        sv.col = Vec3(1, 1, 1);
        sv.uv[0] = ps[k].x; sv.uv[1] = ps[k].y;
        sv.tan[0] = 127; sv.tan[1] = 0; sv.tan[2] = 0; sv.tan[3] = 127;
        m.verts.push_back(sv);
    }
    // front face: the geometric cross product points along the normal
    if (dot(cross(p1 - p0, p2 - p0), n0 + n1 + n2) > 0.0f) {
        m.idx.push_back(base); m.idx.push_back(base + 1); m.idx.push_back(base + 2);
    } else {
        m.idx.push_back(base); m.idx.push_back(base + 2); m.idx.push_back(base + 1);
    }
}

// Diameter 1.
static void buildUnitSphere(SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    const int st = 12, sl = 20;
    auto P = [&](int i, int j) {
        const float th = PI * (float)i / (float)st, ph = 2.0f * PI * (float)j / (float)sl;
        return Vec3(std::sin(th) * std::cos(ph), std::cos(th), std::sin(th) * std::sin(ph));
    };
    for (int i = 0; i < st; ++i)
        for (int j = 0; j < sl; ++j) {
            const Vec3 a = P(i, j), b = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1);
            if (i > 0) pushTri(out, a * 0.5f, b * 0.5f, d * 0.5f, a, b, d);
            if (i < st - 1) pushTri(out, b * 0.5f, c * 0.5f, d * 0.5f, b, c, d);
        }
}

// Diameter 1, height 1, along Y, open ends (capsules put spheres there).
static void buildUnitCylinder(SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    const int sl = 20;
    for (int j = 0; j < sl; ++j) {
        const float a0 = 2.0f * PI * (float)j / (float)sl, a1 = 2.0f * PI * (float)(j + 1) / (float)sl;
        const Vec3 n0(std::cos(a0), 0, std::sin(a0)), n1(std::cos(a1), 0, std::sin(a1));
        const Vec3 b0 = n0 * 0.5f + Vec3(0, -0.5f, 0), b1 = n1 * 0.5f + Vec3(0, -0.5f, 0);
        const Vec3 t0 = n0 * 0.5f + Vec3(0, 0.5f, 0), t1 = n1 * 0.5f + Vec3(0, 0.5f, 0);
        pushTri(out, b0, t0, t1, n0, n0, n1);
        pushTri(out, b0, t1, b1, n0, n1, n1);
    }
}

// A mesh rebuilt from the simulation every frame: the beams of every soft
// body as thin square rods, and their skin triangles if they have any.
class DynMesh {
public:
    void release() { m_mesh.release(); }
    const GpuMesh& gpu() const { return m_mesh; }
    bool empty() const { return m_mesh.indexCount == 0; }

    void upload(Renderer& gfx, const std::vector<SimpleVertex>& vs, const std::vector<uint32_t>& is) {
        gfx.updateDynamicMesh(m_mesh, vs, is);
    }

private:
    GpuMesh m_mesh;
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

static void buildSoftMesh(const std::vector<SoftBody*>& softs, float thick, bool skin,
                          std::vector<SimpleVertex>& vs, std::vector<uint32_t>& is) {
    vs.clear();
    is.clear();
    for (const SoftBody* b : softs) {
        for (const Beam& bm : b->beams) {
            if (bm.broken) continue;
            const float s = std::fabs(bm.rest - bm.rest0) / bm.rest0;
            addRod(vs, is, b->pos(bm.a), b->pos(bm.b), thick, strainColour(s));
        }
        // Skin, both sides: a lattice has no inside the renderer could know.
        if (skin) for (const SoftTri& t : b->tris) {
            const Vec3 p0 = b->pos(t.a), p1 = b->pos(t.b), p2 = b->pos(t.c);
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
    bool  skin = true;                      // draw the soft bodies' triangles
    float groundHalf = 60.0f;               // the drawn ground plane
    Vec3  groundAt = Vec3();
    std::function<void(Scene&, float t)> tick;            // before each step
    std::function<void(Scene&, FILE*, float t)> report;   // at each shot
    std::shared_ptr<CarHybrid> hybrid;      // after pw: leaves the world before it goes
    // A lattice drawn as the game draws the car (F6): its drawn body, skinned.
    SoftBody* skinCar = nullptr;
    std::shared_ptr<CarLattice> skinLat;
    std::vector<Vec3> skinRest;
    CarKind skinKind = CarKind::Hatchback;
    bool rods = true;                       // draw the soft bodies at all
    bool ownWheels = false;                 // gfxDraw draws them, on the car and off it
    bool bodies = true;                     // draw the rigid ones as their shapes
    // A scene with meshes of its own (tests/view/*.inl): made once the
    // renderer is up, refreshed after every physics frame, drawn in every
    // pass (shadow = depth only), let go at the end.
    std::function<void(Scene&, Renderer&)> gfxInit, gfxFrame, gfxDone;
    std::function<void(Scene&, Renderer&, bool shadow)> gfxDraw;

    std::vector<SoftBody*> softList() const {
        std::vector<SoftBody*> v;
        for (auto& s : softs) v.push_back(s.get());
        if (hybrid) v.push_back(&hybrid->body);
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

static float worstTilt(const RigidSet& rs, int first, int count) {
    float w = 0.0f;
    for (int k = first; k < first + count; ++k) {
        const Vec3 up = rotate(rs.body(k).q, Vec3(0, 1, 0));
        w = std::max(w, std::acos(clampf(up.y, -1.0f, 1.0f)) * RAD2DEG);
    }
    return w;
}

static void sceneTower(Scene& sc) {
    // phys_rigid's tower, then knocked down.
    sc.world.setGround(0.0f);
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    RigidSet& rs = sc.pw.rigids();
    const float s = 0.2f;
    for (int i = 0; i < 10; ++i) {
        RigidBody b;
        b.shape = RigidShapeKind::Box;
        b.half = Vec3(s);
        b.x = Vec3(0.0f, s + 2.0f * s * (float)i, 0.0f);
        b.friction = 0.6f;
        b.restitution = 0.0f;
        rigidSetMass(b, 20.0f);
        rs.addBody(b);
    }
    RigidBody ball;
    ball.shape = RigidShapeKind::Sphere;
    ball.radius = 0.25f;
    ball.x = Vec3(-8.0f, 0.25f, 0.0f);       // waits out of the way
    ball.friction = 0.5f;
    ball.restitution = 0.2f;
    rigidSetMass(ball, 80.0f);
    rs.addBody(ball);
    sc.tick = [](Scene& z, float t) {
        if (t < 3.0f - 1.0e-4f || t > 3.0f + 1.0f / 120.0f) return;
        RigidSet& r = z.pw.rigids();
        RigidBody& b = r.body(10);
        r.wakeGroup(b.group);
        b.x = Vec3(-2.0f, 1.3f, 0.05f);
        b.v = Vec3(9.0f, 1.2f, 0.0f);
        b.w = Vec3();
    };
    sc.shots = { 1.0f, 2.9f, 3.25f, 3.6f, 4.5f, 8.0f };
    sc.focus = Vec3(0.3f, 1.6f, 0.0f);
    sc.camDist = 7.0f; sc.camHeight = 1.4f; sc.camAng = 0.35f;
    sc.report = [](Scene& z, FILE* f, float t) {
        const RigidSet& r = z.pw.rigids();
        int awake = 0;
        for (int k = 0; k < 10; ++k) awake += r.body(k).awake ? 1 : 0;
        float top = 0.0f;
        for (int k = 0; k < 10; ++k) top = std::max(top, r.body(k).x.y);
        std::fprintf(f, "t=%5.2f  highest box %.3f m  worst tilt %.2f deg  awake %d/10  ball x %.2f y %.2f\n",
                     t, top, worstTilt(r, 0, 10), awake, r.body(10).x.x, r.body(10).x.y);
    };
}

static void sceneFall(Scene& sc) {
    sc.world.setGround(0.0f);
    // A flight of five steps going down towards +X, 18 cm each, top at 0.9 m.
    for (int i = 0; i < 5; ++i) {
        const float hgt = 0.18f * (float)(5 - i);
        sc.world.addBox(Vec3(1.2f + 0.3f * (float)i, hgt * 0.5f, 2.0f), Vec3(0.15f, hgt * 0.5f, 1.0f));
    }
    sc.world.addBox(Vec3(0.3f, 0.45f, 2.0f), Vec3(0.75f, 0.45f, 1.0f));   // the landing at the top
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    RigidSet& rs = sc.pw.rigids();
    // One face down from a metre, as phys_rigid drops it.
    buildHuman(rs, Quat::rotX(0.5f * PI + 0.25f) * Quat::rotZ(0.3f), Vec3(0, 1.0f, -1.2f));
    // One standing at the top edge of the steps, facing them, given a shove.
    const int first = rs.bodyCount();
    buildHuman(rs, Quat::rotY(0.5f * PI), Vec3(0.75f, 0.92f, 2.0f));
    for (int k = first; k < rs.bodyCount(); ++k) {
        RigidBody& b = rs.body(k);
        b.v = Vec3(1.6f, 0.0f, 0.0f) * clampf((b.x.y - 0.9f) / 1.7f, 0.0f, 1.0f);   // shoulders first
    }
    sc.shots = { 0.3f, 0.7f, 1.1f, 1.6f, 2.5f, 5.0f };
    sc.focus = Vec3(1.0f, 0.6f, 0.5f);
    sc.camDist = 5.6f; sc.camHeight = 2.2f; sc.camAng = 2.35f;
    sc.report = [](Scene& z, FILE* f, float t) {
        const RigidSet& r = z.pw.rigids();
        int awake = 0;
        float lowest = 1e9f, gap = 0.0f;
        for (int k = 0; k < r.bodyCount(); ++k) {
            const RigidBody& b = r.body(k);
            awake += b.awake ? 1 : 0;
            if (b.shape != RigidShapeKind::Box) {
                const float e = b.shape == RigidShapeKind::Capsule ? std::fabs(rotate(b.q, Vec3(0, b.half.y, 0)).y) : 0.0f;
                lowest = std::min(lowest, b.x.y - e - b.radius);
            } else {
                for (int c = 0; c < 8; ++c)
                    lowest = std::min(lowest, b.toWorld(Vec3((c & 1) ? b.half.x : -b.half.x, (c & 2) ? b.half.y : -b.half.y,
                                                             (c & 4) ? b.half.z : -b.half.z)).y);
            }
        }
        for (int i = 0; i < r.jointCount(); ++i) {
            const Joint& j = r.joint(i);
            const RigidBody& a = r.body(j.a);
            const Vec3 pa = a.x + rotate(a.q, j.pa);
            const Vec3 pb = j.b >= 0 ? r.body(j.b).x + rotate(r.body(j.b).q, j.pb) : j.pb;
            gap = std::max(gap, length(pa - pb));
        }
        std::fprintf(f, "t=%5.2f  awake parts %d/32  lowest point %.3f m  worst joint gap %.4f m\n",
                     t, awake, lowest, gap);
    };
}

static void sceneCity(Scene& sc) {
    City city;
    city.buildGreenwichVillage();
    Vec3 lo, hi;
    citydrop::loadCity(city, sc.world, lo, hi);
    sc.world.build();
    sc.pw.init(&sc.world, -1);
    citydrop::Rng rng;
    citydrop::dropThousand(sc.world, lo, hi, sc.pw.rigids(), rng);
    sc.shots = { 0.8f, 1.6f, 3.0f, 6.0f, 15.0f, 25.0f };
    sc.focus = citydrop::heapCentre() + Vec3(0.0f, 2.0f, 0.0f);
    sc.camDist = 22.0f; sc.camHeight = 11.0f; sc.camAng = 0.6f;
    sc.groundHalf = 0.5f * std::max(hi.x - lo.x, hi.z - lo.z) + 20.0f;
    sc.groundAt = (lo + hi) * 0.5f;
    sc.groundAt.y = 0.0f;
    sc.report = [](Scene& z, FILE* f, float t) {
        const RigidSet& r = z.pw.rigids();
        int awake = 0, inside = 0;
        float lowest = 1e9f;
        std::vector<int> cand;
        for (int k = 0; k < r.bodyCount(); ++k) {
            const RigidBody& b = r.body(k);
            awake += b.awake ? 1 : 0;
            lowest = std::min(lowest, citydrop::lowestPoint(b));
            cand.clear();
            z.world.query(b.x, b.x, cand);
            for (int si : cand) inside += citydrop::sdStatic(z.world.shape(si), b.x) < -0.02f ? 1 : 0;
        }
        std::fprintf(f, "t=%5.2f  awake %d/%d  lowest point %.4f m  centres inside a block %d\n",
                     t, awake, r.bodyCount(), lowest, inside);
    };
}

static void sceneCrash(Scene& sc, float kmh, bool drawn = false) {
    // phys_car's crash: the same car, wall, settling and speed.
    const CarDims d = drawn ? skinnedCarDims(CarKind::Hatchback) : carDimsOf(CarKind::Hatchback);
    auto car = std::make_unique<SoftBody>();
    auto lat = std::make_shared<CarLattice>();
    buildCarLattice(d, *car, *lat);
    if (drawn) {
        sc.skinRest = car->x;
        sc.skinLat = lat;
        sc.skinCar = car.get();
        sc.rods = false;
    }
    car->transform(Quat::identity(), Vec3(0.0f, d.cgHeight, 0.0f));
    car->canSleep = false;
    float front = -1e9f;
    for (int i = 0; i < car->nodeCount(); ++i) front = std::max(front, car->pos(i).z + car->radius[(size_t)i]);
    const float wallZ = front + 0.01f;
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(0.0f, 1.5f, wallZ + 0.5f), Vec3(4.0f, 1.5f, 0.5f));
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    sc.pw.add(car.get());
    for (int i = 0; i < 120; ++i) sc.pw.stepOnce();
    car->setVelocity(Vec3(0.0f, 0.0f, kmh / 3.6f));
    const float nose0 = front;
    SoftBody* cp = car.get();
    sc.softs.push_back(std::move(car));
    sc.shots = { 1.0f / 30.0f, 2.0f / 30.0f, 3.0f / 30.0f, 5.0f / 30.0f, 8.0f / 30.0f, 0.6f };
    sc.focus = Vec3(0.0f, 0.6f, wallZ - 1.2f);
    sc.camDist = 3.6f; sc.camHeight = 0.6f; sc.camAng = 0.5f * PI + 0.30f;
    sc.groundHalf = 20.0f;
    sc.rodThick = 0.010f;
    sc.report = [cp, lat, nose0](Scene&, FILE* f, float t) {
        float nose = -1e9f;
        for (int i = 0; i < cp->nodeCount(); ++i)
            if (!(cp->flags[(size_t)i] & NodeHub)) nose = std::max(nose, cp->pos(i).z + cp->radius[(size_t)i]);
        float gap = 1e9f, hood = -1e9f;
        for (int c = 0; c < 4; ++c) gap = std::min(gap, cp->x[(size_t)lat->engine[(size_t)c]].z - cp->x[(size_t)lat->bulkhead].z);
        for (int i : lat->hood) hood = std::max(hood, cp->pos(i).y);
        const float bz = 0.5f * (cp->x[(size_t)lat->pillarB[0]].z + cp->x[(size_t)lat->pillarB[1]].z);
        std::fprintf(f, "t=%5.3f  nose at %.3f (moved %.3f)  B pillar z %.3f  engine to bulkhead %.3f m  highest hood node %.3f m"
                        "  plastic %.1f kJ  torn %d\n",
                     t, nose, nose - nose0, bz, gap, hood, cp->plasticWork() / 1000.0f, cp->brokenBeams());
    };
}

// F5: the hatchback on its chassis with the lattice asleep, a quarter of its
// nose into a wall at 50 km/h, as phys_hybrid runs it. It drives up from 70 m
// out; the shots are timed from the moment the lattice wakes: the hit, the
// nose folding, the car at rest, and the wheels from above without the skin.
static void sceneCorner(Scene& sc) {
    sc.world.setGround(0.0f);
    sc.world.addBox(Vec3(-3.225f, 1.0f, 30.5f), Vec3(2.775f, 1.0f, 0.5f));   // x -6 .. -0.45
    sc.world.build();
    sc.pw.init(&sc.world, 0);
    sc.hybrid = std::make_shared<CarHybrid>();
    CarHybrid* h = sc.hybrid.get();
    h->init(CarKind::Hatchback, sc.pw);
    h->place(Vec3(0.0f, 0.0f, -40.0f), 0.0f);
    sc.shots = { 100.0f, 101.0f, 102.0f, 103.0f, 104.0f };   // set at the hit
    sc.camDist = 4.2f; sc.camHeight = 0.9f; sc.camAng = -0.5f * PI - 0.45f;
    sc.groundHalf = 80.0f;
    sc.rodThick = 0.010f;
    auto hit = std::make_shared<float>(-1.0f);
    sc.tick = [h, hit](Scene& s, float t) {
        CarInput& in = h->input;
        if (h->car.pt().gear() == 0) in.gearRequest = 1;
        else if (!h->car.pt().spec().gearbox.automatic) {
            const float rpm = h->car.out().engineRpm;
            if (rpm > 6300.0f && h->car.pt().gear() < h->car.pt().gearCount()) in.shiftUp = true;
            else if (rpm < 1250.0f && h->car.pt().gear() > 1) in.shiftDown = true;
        }
        if (*hit < 0.0f) {
            in.throttle = h->car.speedKmh() < 50.0f ? 1.0f : 0.0f;
            s.focus = h->car.position() + Vec3(0.0f, 0.2f, 0.0f);
            if (h->latticeAwake()) {
                *hit = t;
                s.shots = { t + 0.02f, t + 0.06f, t + 0.15f, t + 1.5f, t + 2.5f };
                s.focus = h->car.position() + Vec3(-0.6f, 0.2f, 1.2f);
            }
        } else {
            in.throttle = 0.0f;
            if (t > *hit + 2.0f) {
                // straight down, lined up with the car, beams only: the
                // wheels as the chassis now holds them
                const Vec3 fw = h->car.forward();
                s.focus = h->car.position();
                s.skin = false;
                s.camHeight = 6.5f; s.camDist = 0.4f; s.camAng = std::atan2(-fw.x, -fw.z);
            }
        }
    };
    sc.report = [h, hit](Scene&, FILE* f, float t) {
        std::fprintf(f, "t=%5.3f (%.3f after the hit)  %.1f km/h  lattice %s  plastic %.1f kJ  torn %d |", t, t - *hit,
                     h->car.speedKmh(), h->latticeAwake() ? "awake" : "asleep", h->body.plasticWork() / 1000.0f,
                     h->body.brokenBeams());
        const char* n[4] = { "fl", "fr", "rl", "rr" };
        for (int k = 0; k < 4; ++k)
            std::fprintf(f, " %s camber %+.1f toe %+.1f%s", n[k], h->wheel(k).camber / DEG2RAD, h->wheel(k).toe / DEG2RAD,
                         h->wheel(k).lost ? " OFF" : "");
        std::fprintf(f, "\n");
    };
}

// One file of scenes per part of the car, so the people working on them do
// not meet in this one. Each defines  static bool view<Part>(name, sc)  and
// says what it shows in its own header; //@src lines there name sources.
#include "view/kit.inl"
#include "view/lattice.inl"
#include "view/parts.inl"
#include "view/contact.inl"
#include "view/running.inl"
#include "view/solid.inl"
#include "view/joints.inl"
#include "view/props.inl"
#include "view/breaks.inl"

// A wheel, its axle along the box's X: four slabs an eighth of a turn apart,
// solid from the side as well (the cylinder has no ends), and one spoke
// proud of them so its turning shows.
static void drawWheel(Renderer& gfx, const GpuMesh& box, const Quat& q, const Vec3& at, float r, float width, const Vec3& tint, bool shadowPass) {
    for (int k = 0; k < 4; ++k)
        gfx.drawStatic(box, matScale(Vec3(width, 1.96f * r, 0.812f * r)) * matFromQuatPos(q * Quat::rotX(0.25f * PI * (float)k), at), tint, shadowPass);
    gfx.drawStatic(box, matScale(Vec3(width * 1.06f, 1.2f * r, 0.2f * r)) * matFromQuatPos(q, at), tint * 2.2f, shadowPass);
}

static bool makeScene(const std::string& name, Scene& sc) {
    sc.name = name;
    if (name == "cubes") { sceneCubes(sc); }
    else if (name == "tower") { sceneTower(sc); }
    else if (name == "fall") { sceneFall(sc); }
    else if (name == "city") { sceneCity(sc); }
    else if (name == "crash30") { sceneCrash(sc, 30.0f); }
    else if (name == "crash60") { sceneCrash(sc, 60.0f); }
    else if (name == "crash60x") { sceneCrash(sc, 60.0f); sc.skin = false; }
    else if (name == "crash100") { sceneCrash(sc, 100.0f); }
    else if (name == "crash30x") { sceneCrash(sc, 30.0f); sc.skin = false; }
    else if (name == "crash60top") { sceneCrash(sc, 60.0f); sc.skin = false; sc.camHeight = 3.2f; sc.camDist = 1.6f; sc.camAng = 0.5f * PI; }
    else if (name == "corner50") { sceneCorner(sc); }
    else if (name == "skin60") { sceneCrash(sc, 60.0f, true); sc.shots.push_back(1.0f); }
    else if (name == "skin60q") {
        sceneCrash(sc, 60.0f, true);
        sc.shots = { 1.0f / 60.0f, 0.6f, 1.0f };
        sc.camHeight = 1.9f; sc.camDist = 3.4f; sc.camAng = 0.5f * PI - 0.35f;
        sc.focus = sc.focus + Vec3(0.0f, -0.2f, 0.9f);
    }
    else if (name == "crash30top") { sceneCrash(sc, 30.0f); sc.skin = false; sc.camHeight = 3.2f; sc.camDist = 1.6f; sc.camAng = 0.5f * PI; }
    else if (viewKit(name, sc) || viewLattice(name, sc) || viewParts(name, sc) || viewContact(name, sc) ||
             viewRunning(name, sc) || viewSolid(name, sc) || viewJoints(name, sc) || viewProps(name, sc) ||
             viewBreaks(name, sc)) {}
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
    const bool live = __argc > 2 && std::wcscmp(__wargv[2], L"live") == 0;
    int leave = 0;                          // live: what the next scene is to be (see live.js)
    if (!win.create(live ? L"Space - next   Backspace - back   R - again   S - slow   arrows, wheel - camera   Esc - quit" : L"phys view", 1280, 720)) return 1;
    Renderer gfx;
    if (!gfx.init(win.hwnd(), win.width(), win.height())) {
        MessageBoxA(win.hwnd(), gfx.lastError().c_str(), "renderer", MB_ICONERROR);
        return 1;
    }

    SimpleMeshData md;
    buildPlane(sc.groundHalf, Vec3(0.36f, 0.40f, 0.32f), md);
    GpuMesh ground = gfx.createSimpleMesh(md.verts, md.idx);
    buildUnitBox(md);
    GpuMesh box = gfx.createSimpleMesh(md.verts, md.idx);
    buildUnitSphere(md);
    GpuMesh sphere = gfx.createSimpleMesh(md.verts, md.idx);
    buildUnitCylinder(md);
    GpuMesh cylinder = gfx.createSimpleMesh(md.verts, md.idx);
    // The triangles of the static world, as they are when the scene starts.
    md.verts.clear(); md.idx.clear();
    for (int i = 0; i < sc.world.count(); ++i) {
        const StaticShape& s = sc.world.shape(i);
        if (s.kind == StaticKind::Tri)
            pushTri(md, s.c, s.h, s.t, normalizeSafe(cross(s.h - s.c, s.t - s.c), Vec3(0, 1, 0)), Vec3(1, 1, 1));
    }
    GpuMesh tris;
    if (!md.idx.empty()) tris = gfx.createSimpleMesh(md.verts, md.idx);
    std::map<const Hull*, GpuMesh> hulls;           // made as they turn up
    DynMesh softMesh;
    std::vector<SimpleVertex> vs;
    std::vector<uint32_t> is;
    CarSkin carSkin;
    if (sc.skinCar) carSkin.create(gfx, sc.skinKind, *sc.skinCar, *sc.skinLat, sc.skinRest);
    if (sc.gfxInit) sc.gfxInit(sc, gfx);
    std::vector<Vec3> skinX;
    Quat skinQ = Quat::identity();
    Mat4 skinWorld = Mat4::identity();

    FILE* log = nullptr;
    fopen_s(&log, ("pv_" + sc.name + ".log").c_str(), "w");

    const float kFrame = 1.0f / 60.0f;
    size_t nextShot = 0;
    float t = 0.0f;
    const std::vector<SoftBody*> softs = sc.softList();

    float turned = 0.0f;
    LARGE_INTEGER hz, due;
    QueryPerformanceFrequency(&hz);
    QueryPerformanceCounter(&due);
    while (live || nextShot < sc.shots.size()) {
        win.beginFrame();
        if (!win.pumpMessages()) break;
        float dt = kFrame;
        if (live) {
            if (win.keyDown(VK_ESCAPE)) break;
            if (win.keyPressed(VK_SPACE)) leave = 10;
            if (win.keyPressed(VK_BACK)) leave = 11;
            if (win.keyPressed('R')) leave = 12;
            if (leave) break;
            if (win.keyDown('S')) dt *= 0.2f;
            turned += (win.keyDown(VK_RIGHT) ? 0.025f : 0.0f) - (win.keyDown(VK_LEFT) ? 0.025f : 0.0f);
            sc.camHeight = std::max(0.2f, sc.camHeight + (win.keyDown(VK_UP) ? 0.05f : 0.0f) - (win.keyDown(VK_DOWN) ? 0.05f : 0.0f));
            sc.camDist = std::min(60.0f, std::max(1.0f, sc.camDist * (1.0f - 0.1f * win.wheel())));
            if (win.resized() && win.width() > 0 && win.height() > 0) gfx.resize(win.width(), win.height());
            // Sixty frames a second, and no catching up after a slow one.
            due.QuadPart += hz.QuadPart / 60;
            LARGE_INTEGER now;
            QueryPerformanceCounter(&now);
            if (now.QuadPart > due.QuadPart) due = now;
            while (now.QuadPart < due.QuadPart) {
                if (due.QuadPart - now.QuadPart > hz.QuadPart / 400) Sleep(1);
                QueryPerformanceCounter(&now);
            }
        }
        if (sc.tick) sc.tick(sc, t);
        sc.pw.step(dt);
        t += dt;

        if (sc.rods) {
            buildSoftMesh(softs, sc.rodThick, sc.skin, vs, is);
            softMesh.upload(gfx, vs, is);
        }
        if (carSkin.valid()) {
            Vec3 c, c0;
            carSpaceNodes(*sc.skinCar, sc.skinLat->cabin, sc.skinRest, skinX, &skinQ, &c, &c0);
            carSkin.update(gfx, skinX);
            skinWorld = matTranslate(c0 * -1.0f) * matFromQuatPos(skinQ, c);
        }

        if (sc.gfxFrame) sc.gfxFrame(sc, gfx);

        const Vec3 focus = sc.focus;
        const float ang = sc.camAng + turned + t * sc.camSpin;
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
            if (tris.vb) gfx.drawStatic(tris, Mat4::identity(), Vec3(0.72f, 0.70f, 0.66f), shadowPass);
            if (!shadowPass) gfx.setMaterial(Materials::gunmetal());
            const RigidSet& rs = sc.pw.rigids();
            for (int i = 0; sc.bodies && i < rs.bodyCount(); ++i) {
                const RigidBody& b = rs.body(i);
                if (!b.alive) continue;
                const Vec3 tint = b.awake ? Vec3(0.75f, 0.55f, 0.35f) : Vec3(0.45f, 0.45f, 0.50f);
                const float d = b.radius * 2.0f;
                switch (b.shape) {
                case RigidShapeKind::Box:
                    gfx.drawStatic(box, matScale(b.half * 2.0f) * b.matrix(), tint, shadowPass);
                    break;
                case RigidShapeKind::Sphere:
                    gfx.drawStatic(sphere, matScale(Vec3(d)) * b.matrix(), tint, shadowPass);
                    break;
                case RigidShapeKind::Capsule:
                    gfx.drawStatic(cylinder, matScale(Vec3(d, b.half.y * 2.0f, d)) * b.matrix(), tint, shadowPass);
                    gfx.drawStatic(sphere, matScale(Vec3(d)) * matFromQuatPos(b.q, b.toWorld(Vec3(0, b.half.y, 0))),
                                   tint, shadowPass);
                    gfx.drawStatic(sphere, matScale(Vec3(d)) * matFromQuatPos(b.q, b.toWorld(Vec3(0, -b.half.y, 0))),
                                   tint, shadowPass);
                    break;
                case RigidShapeKind::Hull:
                case RigidShapeKind::Compound:
                    if (!b.shapes) break;
                    for (const RigidShape& p : b.shapes->list) {
                        const Quat q = b.q * p.q;
                        const Vec3 at = b.toWorld(p.c), end = rotate(q, Vec3(0, p.half.y, 0));
                        const float w = p.radius * 2.0f;
                        if (p.hull) {
                            GpuMesh& m = hulls[p.hull.get()];
                            if (!m.vb) { SimpleMeshData hd; buildHullMesh(*p.hull, hd); m = gfx.createSimpleMesh(hd.verts, hd.idx); }
                            gfx.drawStatic(m, matFromQuatPos(q, at), tint, shadowPass);
                        } else if (p.kind == RigidShapeKind::Box) {
                            gfx.drawStatic(box, matScale(p.half * 2.0f) * matFromQuatPos(q, at), tint, shadowPass);
                        } else if (p.kind == RigidShapeKind::Sphere) {
                            gfx.drawStatic(sphere, matScale(Vec3(w)) * matFromQuatPos(q, at), tint, shadowPass);
                        } else {
                            gfx.drawStatic(cylinder, matScale(Vec3(w, p.half.y * 2.0f, w)) * matFromQuatPos(q, at), tint, shadowPass);
                            gfx.drawStatic(sphere, matScale(Vec3(w)) * matFromQuatPos(q, at + end), tint, shadowPass);
                            gfx.drawStatic(sphere, matScale(Vec3(w)) * matFromQuatPos(q, at - end), tint, shadowPass);
                        }
                    }
                    break;
                case RigidShapeKind::Wheel:
                    if (!sc.ownWheels) drawWheel(gfx, box, b.q, b.x, b.radius, 2.0f * b.half.x, tint, shadowPass);
                    break;
                }
            }
            if (sc.hybrid && !sc.ownWheels) {
                // The chassis' tyres, as it holds them: the lattice has hubs
                // and no tyres, and a wheel knocked out of line shows here.
                const CarHybrid& h = *sc.hybrid;
                if (!shadowPass) gfx.setMaterial(Materials::gunmetal());
                for (int k = 0; k < h.lat.wheels; ++k) {
                    if (h.wheel(k).gone) continue;
                    const WheelState& w = h.car.wheel(k);
                    const TyreSpec& ty = h.car.axle(k / 2).tyre;
                    drawWheel(gfx, box, w.rot, w.pos, ty.radius, ty.width, Vec3(0.18f, 0.18f, 0.20f), shadowPass);
                }
            }
            if (sc.rods && !softMesh.empty()) {
                if (!shadowPass) gfx.setMaterial(Materials::polymer());
                gfx.drawStatic(softMesh.gpu(), Mat4::identity(), Vec3(1, 1, 1), shadowPass);
            }
            if (sc.gfxDraw) sc.gfxDraw(sc, gfx, shadowPass);
            // The drawn body, in CarPlay's materials: paint, chrome, glass, lamps.
            for (int i = 0; i < carSkin.partCount(); ++i) {
                const SkinPart& p = carSkin.part(i);
                Material m;
                switch (p.kind) {
                case SkinPartKind::Shell:
                case SkinPartKind::Panel: m.roughness = 0.26f; m.reflectance = 0.52f; break;
                case SkinPartKind::Chrome: m.roughness = 0.14f; m.metallic = 1.0f; m.reflectance = 0.92f; break;
                case SkinPartKind::Pane: m.roughness = 0.11f; m.reflectance = 0.65f; break;
                case SkinPartKind::Lamp: m.roughness = 0.14f; m.reflectance = 0.6f; break;
                }
                if (!shadowPass) gfx.setMaterial(m);
                gfx.drawStatic(carSkin.gpu(i), skinWorld, Vec3(1, 1, 1), shadowPass);
            }
        };

        for (int c = 0; c < kShadowCascades; ++c) {
            gfx.beginShadowPass(c);
            drawScene(true);
        }
        gfx.beginDepthPrepass();
        if (sc.world.hasGround()) {
            gfx.setMaterial(Materials::dirt());
            gfx.drawStatic(ground, matTranslate(sc.groundAt), Vec3(1, 1, 1), true);
        }
        drawScene(true);
        gfx.endDepthPrepass();

        gfx.beginScenePass();
        gfx.drawSky();
        if (sc.world.hasGround()) {
            gfx.setMaterial(Materials::dirt());
            gfx.drawStatic(ground, matTranslate(sc.groundAt), Vec3(1, 1, 1), false);
        }
        drawScene(false);
        gfx.present(false, kFrame);

        if (!live && t >= sc.shots[nextShot] - 1.0e-4f) {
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
    if (sc.gfxDone) sc.gfxDone(sc, gfx);
    softMesh.release();
    carSkin.release();
    ground.release();
    box.release();
    sphere.release();
    cylinder.release();
    tris.release();
    for (auto& h : hulls) h.second.release();
    gfx.shutdown();
    win.destroy();
    return leave;
}
