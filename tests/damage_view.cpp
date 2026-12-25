// =============================================================================
//  damage_view.cpp - looking at the damage engine, on its own.
//
//  `damage_engine.cpp` checks the numbers. This checks the picture: that a
//  folded wing actually folds in the mesh, that a door that has come off is
//  drawn where the debris solver put it and not back on the car, that a burst
//  pane stops being drawn and its glass is on the road, and that a fence the
//  car drove through is in pieces.
//
//  It deliberately links NOTHING from src/anim, src/game (beyond CarBody) or
//  src/world: no crowd, no locomotion, no weather. A visual test that shares a
//  process with half the engine tells you the engine ran, not that the thing
//  you are testing works - and when somebody else's module is mid-edit it tells
//  you nothing at all.
//
//  It flies past on its own and writes numbered BMPs, so it needs no input and
//  can run from a script.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\damage_view.cpp src\core\Window.cpp src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp
//       src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp
//       src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp
//       src\game\CarBody.cpp src\damage\Deform.cpp src\damage\Debris.cpp
//       src\damage\VehicleDamage.cpp src\damage\Breakable.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       /Fobuild\tobj\ /Fe:build\damage_view.exe
//       /link user32.lib gdi32.lib
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/core/Window.h"
#include "../src/render/Renderer.h"
#include "../src/game/CarBody.h"
#include "../src/damage/Breakable.h"

using namespace pm;

// ------------------------------------------------------- scene geometry -----
// Built here rather than through MeshBuilder: a ground plane and a box are
// twenty lines each, and not linking the mesh builder is what keeps this test
// clear of the character rig and everything downstream of it.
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
        const uint32_t base = (uint32_t)out.verts.size();
        const Vec3 corner[4] = { c - u - v, c + u - v, c + u + v, c - u + v };
        for (int k = 0; k < 4; ++k) {
            SimpleVertex sv;
            sv.pos = corner[k];
            sv.nrm = faces[f].n;
            sv.col = Vec3(1, 1, 1);
            sv.uv[0] = dot(corner[k], faces[f].u);
            sv.uv[1] = dot(corner[k], faces[f].v);
            sv.tan[0] = 127; sv.tan[1] = 0; sv.tan[2] = 0; sv.tan[3] = 127;
            out.verts.push_back(sv);
        }
        // Same winding rule as the rest of the engine (src/render/MeshOrient.h):
        // the geometric cross product of a front facing triangle points OUT of
        // the solid, along the normal. (0,1,2) has cross u x v.
        if (dot(cross(faces[f].u, faces[f].v), faces[f].n) > 0.0f) {
            out.idx.push_back(base); out.idx.push_back(base + 1); out.idx.push_back(base + 2);
            out.idx.push_back(base); out.idx.push_back(base + 2); out.idx.push_back(base + 3);
        } else {
            out.idx.push_back(base); out.idx.push_back(base + 2); out.idx.push_back(base + 1);
            out.idx.push_back(base); out.idx.push_back(base + 3); out.idx.push_back(base + 2);
        }
    }
}

// ---------------------------------------------------------------- the car ---
// The drawing half of CarPlay, without CarPlay: it drags in the crowd, the
// character and the seated driver, none of which this test wants to be told
// about when a pane fails to disappear.
struct CarView {
    Vehicle       car;
    VehicleDamage dmg;
    DeformMesh    shell;
    DeformMesh    panel[PanelCount];
    DeformMesh    pane[GlassCount];
    DeformMesh    lamp[LampCount];
    GpuMesh       wheel;
    bool          lightsOn = false;
    float         brake = 0.0f;
    DebrisSystem* debris = nullptr;
    int           piece[PanelCount];
    int           wheelPiece[WheelCount];

    void init(Renderer& gfx, CarKind kind, const Vec3& at, float yaw, DebrisSystem* d) {
        debris = d;
        car.init(kind);
        car.place(at, yaw);

        Vec3 wheelLocal[WheelCount];
        for (int i = 0; i < WheelCount; ++i) wheelLocal[i] = car.wheelRestLocal(i);
        dmg.init(car.spec, wheelLocal, 0x1234u);
        for (int i = 0; i < PanelCount; ++i) piece[i] = -1;
        for (int i = 0; i < WheelCount; ++i) wheelPiece[i] = -1;

        const Vec3 paint = carPaint(kind);
        SimpleMeshData md;
        Vec3 pivot;
        CarBody::buildShell(car.spec, wheelLocal, paint, md);
        shell.create(gfx, md, Vec3());
        for (int i = 0; i < PanelCount; ++i) {
            CarBody::buildPanel(car.spec, i, dmg.panelGeom(i), paint, md, pivot);
            panel[i].create(gfx, md, pivot);
        }
        for (int i = 0; i < GlassCount; ++i) {
            CarBody::buildPane(car.spec, i, md);
            pane[i].create(gfx, md, dmg.paneGeom(i).center);
        }
        for (int i = 0; i < LampCount; ++i) {
            CarBody::buildLamp(car.spec, dmg.lampGeom(i), md);
            lamp[i].create(gfx, md, dmg.lampGeom(i).pos);
        }
        CarBody::buildWheel(car.spec.tyre.radius, car.spec.tyre.width, md);
        wheel = gfx.createSimpleMesh(md.verts, md.idx);
    }

    // What the lamp is putting out: 1 while it works and is switched on, 0 once
    // it is a hole in the front of the car. Same rule CarPlay uses.
    float lampOut(int i) const {
        if (dmg.lamp(i).broken) return 0.0f;
        if (dmg.lampGeom(i).head) return lightsOn ? 1.0f : 0.0f;
        return std::max(lightsOn ? 0.30f : 0.0f, brake);
    }

    int collectLights(PunctualLight* out, int maxOut) const {
        const Quat q = car.rotation();
        const Vec3 o = car.position();
        int n = 0;
        for (int i = 0; i < LampCount && n < maxOut; ++i) {
            const float lit = lampOut(i);
            if (lit <= 0.01f) continue;
            const LampGeom& lg = dmg.lampGeom(i);
            if (!lg.head && !lightsOn) continue;   // seen in daylight, not casting
            PunctualLight p;
            p.position = o + rotate(q, lg.pos + lg.dir * 0.12f);
            p.direction = rotate(q, lg.dir);
            p.color = lg.color;
            p.intensity = lg.intensity * lit;
            p.range = lg.range;
            p.innerDeg = lg.outerDeg * 0.45f;
            p.outerDeg = lg.outerDeg;
            p.castsShadow = lg.head;
            out[n++] = p;
        }
        return n;
    }

    void update(Renderer& gfx, float dt, const CarInput& in) {
        for (int i = 0; i < WheelCount; ++i) {
            car.setTyreInflation(i, dmg.tyre(i).inflation);
            car.setWheelCamber(i, dmg.tyre(i).camber);
            car.setWheelLost(i, dmg.tyre(i).lost);
        }
        brake = saturate(in.brake);
        CarInput use = in;
        use.throttle *= dmg.powerScale();
        car.update(dt, use);

        const Quat qi = conjugate(car.rotation());
        for (size_t i = 0; i < car.impacts().size(); ++i) {
            const BodyImpact& im = car.impacts()[i];
            dmg.impact(rotate(qi, im.point - car.position()), rotate(qi, im.dir),
                       im.energy, im.radius);
        }
        dmg.update(dt, Vec3(), std::fabs(car.speed()));
        drain();
        shell.refresh(gfx, dmg.dents());
        for (int i = 0; i < PanelCount; ++i)
            if (dmg.panel(i).state != PanelState::Detached) panel[i].refresh(gfx, dmg.dents());
        for (int i = 0; i < LampCount; ++i) lamp[i].refresh(gfx, dmg.dents());
    }

    void drain() {
        const Quat q = car.rotation();
        const Vec3 o = car.position();
        for (size_t e = 0; e < dmg.events().size(); ++e) {
            const DamageEvent& ev = dmg.events()[e];
            if (ev.type == DamageEventType::PanelLost && ev.index >= 0) {
                const int i = ev.index;
                panel[i].freeze();
                if (!debris) continue;
                const PanelGeom& g = dmg.panelGeom(i);
                DebrisPiece p;
                p.pos = o + rotate(q, g.center);
                p.rot = q;
                p.half = g.half;
                p.mass = g.mass;
                p.kind = DebrisKind::Panel;
                p.meshId = i;
                p.source = i;
                p.life = 40.0f;
                p.vel = car.velocity() + rotate(q, ev.dir) * clampf(ev.value, 0.5f, 6.0f) +
                        Vec3(0, 0.7f, 0);
                p.angVel = Vec3(1.5f, 2.0f, 3.0f);
                piece[i] = debris->spawn(p);
            } else if (ev.type == DamageEventType::WheelLost && ev.index >= 0 && debris) {
                const int i = ev.index;
                const WheelState& w = car.wheel(i);
                DebrisPiece p;
                p.pos = w.pos;
                p.rot = w.rot;
                p.half = Vec3(car.spec.tyre.width * 0.5f, car.spec.tyre.radius,
                              car.spec.tyre.radius);
                p.mass = 22.0f;
                p.restitution = 0.38f;
                p.kind = DebrisKind::Panel;
                p.source = PanelCount + i;
                p.meshId = PanelCount + i;
                p.life = 40.0f;
                p.vel = car.velocity() + Vec3(0.0f, 1.2f, 0.0f);
                p.angVel = Vec3(2.0f, 1.0f, 4.0f);
                wheelPiece[i] = debris->spawn(p);
            } else if (ev.type == DamageEventType::GlassShattered && ev.index >= 0 && debris) {
                const PaneGeom& pg = dmg.paneGeom(ev.index);
                debris->spawnShards(o + rotate(q, pg.center), rotate(q, pg.u), rotate(q, pg.v),
                                    rotate(q, pg.normal), 3.0f, 30, Vec3(0.72f, 0.82f, 0.86f));
            }
        }
        dmg.clearEvents();
    }

    void draw(Renderer& gfx, bool shadowPass) const {
        const Mat4 body = car.bodyMatrix();
        if (!shadowPass) {
            Material paint;
            paint.roughness = 0.38f;
            paint.reflectance = 0.52f;
            gfx.setMaterial(paint);
        }
        gfx.drawStatic(shell.gpu(), body, Vec3(1, 1, 1), shadowPass);
        for (int i = 0; i < PanelCount; ++i) {
            if (!panel[i].valid()) continue;
            const PanelDamage& pd = dmg.panel(i);
            if (pd.state == PanelState::Detached) {
                if (!debris || piece[i] < 0 || piece[i] >= debris->count()) continue;
                const DebrisPiece& pc = debris->piece(piece[i]);
                if (!pc.active || pc.source != i) continue;
                gfx.drawStatic(panel[i].gpu(),
                               matTranslate(dmg.panelGeom(i).center * -1.0f) * pc.matrix(),
                               Vec3(1, 1, 1), shadowPass);
            } else {
                Mat4 w = body;
                if (pd.hinge > 1.0e-4f) {
                    const Vec3 pv = panel[i].pivot();
                    w = matTranslate(pv * -1.0f) * matFromQuatPos(dmg.panelSwing(i), pv) * body;
                }
                gfx.drawStatic(panel[i].gpu(), w, Vec3(1, 1, 1), shadowPass);
            }
        }
        if (!shadowPass) {
            Material glass;
            glass.roughness = 0.11f;
            glass.reflectance = 0.65f;
            gfx.setMaterial(glass);
        }
        for (int i = 0; i < GlassCount; ++i) {
            if (dmg.glass(i).shattered || !pane[i].valid()) continue;
            gfx.drawStatic(pane[i].gpu(), body, Vec3(1, 1, 1), shadowPass);
        }
        for (int i = 0; i < LampCount; ++i) {
            if (!lamp[i].valid()) continue;
            const LampGeom& lg = dmg.lampGeom(i);
            const float lit = lampOut(i);
            if (!shadowPass) {
                Material m;
                m.roughness = dmg.lamp(i).broken ? 0.75f : 0.14f;
                m.reflectance = 0.6f;
                m.emissive = lit * (lg.head ? 45.0f : 14.0f);
                gfx.setMaterial(m);
            }
            const Vec3 tint = dmg.lamp(i).broken ? Vec3(0.16f, 0.16f, 0.17f)
                                                 : lerp(Vec3(1, 1, 1), lg.color, 0.6f);
            gfx.drawStatic(lamp[i].gpu(), body, tint, shadowPass);
        }

        if (!shadowPass) {
            Material rubber;
            rubber.roughness = 0.88f;
            rubber.reflectance = 0.35f;
            gfx.setMaterial(rubber);
        }
        for (int i = 0; i < WheelCount; ++i) {
            if (dmg.tyre(i).lost) {
                if (!debris || wheelPiece[i] < 0 || wheelPiece[i] >= debris->count()) continue;
                const DebrisPiece& pc = debris->piece(wheelPiece[i]);
                if (!pc.active || pc.source != PanelCount + i) continue;
                gfx.drawStatic(wheel, pc.matrix(), Vec3(1, 1, 1), shadowPass);
                continue;
            }
            const float infl = car.tyreInflation(i);
            const float squash = car.tyreRadius(i) / std::max(car.spec.tyre.radius, 0.01f);
            const Mat4 w = (infl > 0.995f)
                ? car.wheelMatrix(i)
                : matScale(Vec3(lerpf(1.22f, 1.0f, infl), squash, squash)) * car.wheelMatrix(i);
            gfx.drawStatic(wheel, w, Vec3(1, 1, 1), shadowPass);
        }
    }

    void release() {
        shell.release();
        for (int i = 0; i < PanelCount; ++i) panel[i].release();
        for (int i = 0; i < GlassCount; ++i) pane[i].release();
        wheel.release();
    }
};

// ---------------------------------------------------------------------------
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    Window win;
    if (!win.create(L"damage view", 1280, 720)) return 1;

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

    DebrisSystem debris;
    debris.init(0xD00Du, 256);
    debris.setGround(0.0f);

    // A timber fence twelve metres ahead of the car, and a concrete block off to
    // one side that it is going to lose against.
    std::vector<SolidBox> blocks;
    BreakableWorld barriers;
    barriers.init(&debris, 0x99u);
    struct Piece { Vec3 c, h; BreakMaterial m; };
    std::vector<Piece> world;
    for (int i = 0; i < 5; ++i)
        world.push_back({ Vec3(-4.2f + (float)i * 2.1f, 0.62f, 12.0f),
                          Vec3(1.0f, 0.62f, 0.06f), BreakMaterial::Plank });
    // ... and a concrete wall behind it, which is the other half of the point:
    // the fence gives way and the wall does not, out of the same one number.
    // Offset, so the car clips it with one front corner rather than squarely:
    // a nose-on hit takes out both headlights and there is nothing left to look
    // at after dark, which is half of what this run is for.
    world.push_back({ Vec3(1.10f, 0.80f, 24.0f), Vec3(1.30f, 0.80f, 0.45f), BreakMaterial::Concrete });
    // A pane sitting just behind the fence, left of the car's line. The car
    // never touches it; the timber the fence throws is the only thing that can.
    world.push_back({ Vec3(-1.65f, 0.70f, 13.45f), Vec3(0.35f, 0.70f, 0.10f), BreakMaterial::Glass });
    for (size_t i = 0; i < world.size(); ++i) {
        blocks.push_back(SolidBox{ world[i].c, world[i].h });
        BreakableSpec s;
        s.center = world[i].c;
        s.half = world[i].h;
        s.material = world[i].m;
        s.block = (int)i;
        s.tint = breakMaterial(world[i].m).tint;
        barriers.add(s);
    }
    debris.setBlocks(&blocks);

    // The sink: a broken barrier leaves the collision list the instant it goes.
    struct Links { std::vector<SolidBox>* blocks; BreakableWorld* world; };
    Links links{ &blocks, &barriers };
    barriers.setSink([](void* user, int idx) {
        Links& L = *(Links*)user;
        const int b = L.world->at(idx).spec.block;
        if (b >= 0 && b < (int)L.blocks->size())
            (*L.blocks)[(size_t)b] = SolidBox{ Vec3(0.0f, -1000.0f, 0.0f), Vec3() };
    }, &links);

    CarView view;
    view.init(gfx, CarKind::Sports, Vec3(0, 0, 0), 0.0f, &debris);
    view.car.setBlocks(&blocks);
    view.car.setBarriers(&barriers);

    // The script. Fixed steps, so the run is identical every time and the
    // pictures can be compared between builds.
    const float kStep = 1.0f / 60.0f;
    const struct { float t; const wchar_t* name; } shots[] = {
        { 0.30f, L"dv0_intact.bmp" },
        { 1.60f, L"dv1_shot.bmp"   },   // glass out, tyre going down
        { 3.70f, L"dv2_fence.bmp"  },   // through the fence
        { 5.60f, L"dv3_wall.bmp"   },   // into the concrete
        { 9.00f, L"dv4_rest.bmp"   },   // everything settled
        { 12.0f, L"dv5_night.bmp"  },   // ... and after dark, on one headlight
    };
    const int shotCount = (int)(sizeof(shots) / sizeof(shots[0]));
    int nextShot = 0;
    float t = 0.0f;
    bool  firedGlass = false, firedTyre = false;
    int   cascadeHits = 0, cascadeBreaks = 0;

    FILE* log = nullptr;
    fopen_s(&log, "damage_view.log", "w");

    while (nextShot < shotCount) {
        win.beginFrame();
        if (!win.pumpMessages()) break;
        t += kStep;

        // ---- the script ----
        if (!firedGlass && t > 1.0f) {
            firedGlass = true;
            const PaneGeom& p = view.dmg.paneGeom(GlassSideL);
            const Quat q = view.car.rotation();
            for (int i = 0; i < 3; ++i) {
                const Vec3 at = view.car.position() +
                                rotate(q, p.center + p.u * (0.4f * (float)(i - 1)));
                view.dmg.bullet(rotate(conjugate(q), at - view.car.position()),
                                rotate(conjugate(q), p.normal * -1.0f), 1800.0f);
            }
            view.drain();
        }
        if (!firedTyre && t > 1.2f) {
            firedTyre = true;
            view.dmg.bullet(view.car.wheelRestLocal(WheelFL), Vec3(-1, 0, 0), 1900.0f);
            // One headlight, so that after dark the car drives on the other.
            view.dmg.bullet(view.dmg.lampGeom(LampHeadR).pos, Vec3(0, 0, -1), 900.0f);
            view.drain();
        }

        // The sun goes down for the last shot: everything above is about shapes,
        // and a headlight is the one part of the damage model you can only judge
        // in the dark.
        const float night = saturate((t - 9.6f) / 1.6f);
        view.lightsOn = night > 0.35f;

        CarInput in;
        in.gearRequest = (t < kStep * 2.0f) ? 1 : kGearKeep;
        // Straight at both of them, flat out, and then hands off: whatever the
        // car does after the wall is the damage talking.
        in.throttle = (t < 5.3f) ? 1.0f : 0.0f;
        in.brake = (t > 6.2f) ? 0.6f : 0.0f;

        view.update(gfx, kStep, in);
        debris.update(kStep);
        barriers.update(kStep);
        cascadeHits += barriers.lastDebrisStrikes();
        cascadeBreaks += barriers.lastDebrisBreaks();

        // ---- camera: a slow orbit, always looking at the car ----
        const Vec3 focus = view.car.position();
        const float ang = 2.3f + t * 0.16f;
        const Vec3 eye = focus + Vec3(std::sin(ang) * 7.0f, 2.6f, std::cos(ang) * 7.0f);
        const float aspect = (float)win.width() / (float)std::max(1, win.height());
        const Mat4 viewM = matLookAtLH(eye, focus, Vec3(0, 1, 0));
        const Mat4 projM = matPerspectiveLH(60.0f * DEG2RAD, aspect, 0.2f, 300.0f);
        const Vec3 fwd = normalize(focus - eye);
        const Vec3 rgt = normalizeSafe(cross(Vec3(0, 1, 0), fwd), Vec3(1, 0, 0));
        const Vec3 upv = cross(fwd, rgt);
        const Vec3 lightDir = normalize(Vec3(0.45f, 0.78f, 0.30f));

        CascadeView cv;
        cv.camPos = eye;
        cv.camFwd = fwd;
        cv.camRight = rgt;
        cv.camUp = upv;
        cv.tanHalfFovY = std::tan(30.0f * DEG2RAD);
        cv.aspect = aspect;
        cv.nearZ = 0.3f;
        cv.farZ = 60.0f;
        cv.lightDir = lightDir;
        gfx.fitShadowCascades(cv);

        FrameConstants fc;
        fc.viewProj = viewM * projM;
        fc.camPos[0] = eye.x; fc.camPos[1] = eye.y; fc.camPos[2] = eye.z; fc.camPos[3] = t;
        fc.lightDir[0] = lightDir.x; fc.lightDir[1] = lightDir.y; fc.lightDir[2] = lightDir.z;
        fc.lightDir[3] = lerpf(0.80f, 0.06f, night);          // ambient
        fc.lightColor[0] = 1.05f * (1.0f - night);
        fc.lightColor[1] = 0.98f * (1.0f - night);
        fc.lightColor[2] = 0.88f * (1.0f - night);
        fc.lightColor[3] = 0.85f * (1.0f - night);            // no sun, no sun shadow
        fc.fog[0] = 40.0f; fc.fog[1] = 220.0f;
        // A night sky is a very dark blue, never black: black meters as a void
        // and drags the exposure to its ceiling.
        fc.sky[0] = lerpf(0.56f, 0.011f, night);
        fc.sky[1] = lerpf(0.69f, 0.017f, night);
        fc.sky[2] = lerpf(0.86f, 0.034f, night);
        fc.camRight[0] = rgt.x; fc.camRight[1] = rgt.y; fc.camRight[2] = rgt.z;
        fc.camRight[3] = cv.tanHalfFovY * aspect;
        fc.camUp[0] = upv.x; fc.camUp[1] = upv.y; fc.camUp[2] = upv.z;
        fc.camUp[3] = cv.tanHalfFovY;
        fc.camFwd[0] = fwd.x; fc.camFwd[1] = fwd.y; fc.camFwd[2] = fwd.z;
        gfx.setFrameConstants(fc);
        gfx.clearLights();
        {
            PunctualLight lights[LampCount];
            const int n = view.collectLights(lights, LampCount);
            for (int i = 0; i < n; ++i) gfx.addLight(lights[i]);
        }
        gfx.post().focusDist = length(eye - focus);

        auto drawScene = [&](bool shadowPass) {
            if (!shadowPass) gfx.setMaterial(Materials::concrete());
            for (size_t i = 0; i < world.size(); ++i) {
                if (barriers.at((int)i).broken) continue;
                gfx.drawStatic(box, matScale(world[i].h * 2.0f) * matTranslate(world[i].c),
                               breakMaterial(world[i].m).tint, shadowPass);
            }
            for (int i = 0; i < debris.count(); ++i) {
                const DebrisPiece& d = debris.piece(i);
                if (!d.active || d.meshId >= 0) continue;
                gfx.drawStatic(box, matScale(d.half * 2.0f) * d.matrix(),
                               d.tint * d.fade(), shadowPass);
            }
            view.draw(gfx, shadowPass);
        };

        for (int c = 0; c < kShadowCascades; ++c) {
            gfx.beginShadowPass(c);
            drawScene(true);
        }
        // A headlight asks for a shadow, so the beam has to be stopped by what
        // is standing in it - which after dark is the only thing telling you
        // the wall is there.
        const int spots = gfx.prepareSpotShadows(eye);
        for (int sIdx = 0; sIdx < spots; ++sIdx) {
            gfx.beginSpotShadowPass(sIdx);
            drawScene(true);
        }
        gfx.beginDepthPrepass();
        gfx.setMaterial(Materials::dirt());
        gfx.drawStatic(ground, Mat4::identity(), Vec3(1, 1, 1), true);
        drawScene(true);
        gfx.endDepthPrepass();

        gfx.beginScenePass();
        gfx.drawSky();
        gfx.setMaterial(Materials::dirt());
        gfx.drawStatic(ground, Mat4::identity(), Vec3(1, 1, 1), false);
        drawScene(false);

        gfx.present(false, kStep);

        if (t >= shots[nextShot].t) {
            const bool ok = gfx.saveScreenshot(shots[nextShot].name);
            if (log) {
                int lost = 0, glassOut = 0, flats = 0, standing = 0, bent = 0, lit = 0;
                for (int i = 0; i < PanelCount; ++i)
                    if (view.dmg.panel(i).state != PanelState::Attached) ++lost;
                for (int i = 0; i < GlassCount; ++i)
                    if (view.dmg.glass(i).shattered) ++glassOut;
                for (int i = 0; i < WheelCount; ++i) {
                    if (view.dmg.tyre(i).inflation < 0.9f) ++flats;
                    if (view.dmg.tyre(i).lost || std::fabs(view.dmg.tyre(i).camber) > 0.02f) ++bent;
                }
                for (int i = 0; i < LampCount; ++i) if (view.lampOut(i) > 0.01f) ++lit;
                for (int i = 0; i < barriers.count(); ++i)
                    if (!barriers.at(i).broken) ++standing;
                const int glassPane = barriers.count() - 1;
                const float glassDmg = (glassPane >= 0) ? barriers.at(glassPane).damage() : 0.0f;
                const int glassUp = (glassPane >= 0 && !barriers.at(glassPane).broken) ? 1 : 0;
                fprintf(log, "%-16ls t=%5.2f ok=%d  dents %2d (%.2f m)  panels off/loose %d  "
                             "glass %d  flats %d  bent %d  lamps lit %d  barriers up %d  "
                             "cascade glass %s (%.2f) strikes %d  debris %d  speed %.1f km/h\n",
                        shots[nextShot].name, t, ok ? 1 : 0, view.dmg.dents().count(),
                        view.dmg.dents().total(), lost, glassOut, flats, bent, lit, standing,
                        glassUp ? "up" : "down", glassDmg, cascadeHits,
                        debris.live(), view.car.speedKmh());
                fflush(log);
            }
            ++nextShot;
        }
    }

    if (log) fclose(log);
    view.release();
    ground.release();
    box.release();
    gfx.shutdown();
    win.destroy();
    return 0;
}
