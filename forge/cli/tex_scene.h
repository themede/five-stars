// tex_scene.h - a tile in honest light: the game's own renderer draws it on a
// wall, a ground plane, a ball and a column, by day, at night under a lamp and
// in the rain. Roughness, relief and repetition can be judged here and nowhere
// else: the CPU preview knows only colour and slope.
//
// Everything is fixed (cameras, sun, lamp, exposure), so two pictures of the
// scene differ only by the maps. Exposure is locked on purpose: with the
// game's automatic exposure asphalt and plaster come out the same grey.
// Three small cards stand by the wall, 4 %, 18 % and 80 % reflectance.
#pragma once
#include "../core/tile.h"
#include "../../src/core/Window.h"
#include "../../src/render/Renderer.h"
#include "../../src/render/Lighting.h"
#include "../../src/render/Surface.h"

namespace tex {

enum class Light { Day, Night };
struct SceneShot {
    const char* name;
    Vec3 eye, look;
    float fov;
    Light light;
    float wet;
    bool sunAhead;      // low sun in front of the camera, for the shine of the ground
};

// The first four are the ones compared in was / now.
inline const std::vector<SceneShot>& sceneShots() {
    static const std::vector<SceneShot> shots = {
        { "day",               Vec3(.1f, 1.70f, -6.4f), Vec3(.1f, 1.25f, 0),      42, Light::Day,   0,    false },
        { "day, wall close",   Vec3(-4.6f, 1.55f, -1.7f), Vec3(-4.0f, 1.45f, 0),  42, Light::Day,   0,    false },
        { "day, ground, sun ahead", Vec3(0, 1.65f, -30), Vec3(0, .55f, -36),      50, Light::Day,   0,    true  },
        { "night, one lamp",   Vec3(.1f, 1.70f, -6.4f), Vec3(.1f, 1.25f, 0),      42, Light::Night, 0,    false },
        { "wall from far",     Vec3(-6, 1.70f, -15), Vec3(-6, 3.6f, 0),           50, Light::Day,   0,    false },
        { "wet, day",          Vec3(.1f, 1.70f, -6.4f), Vec3(.1f, 1.25f, 0),      42, Light::Day,   .75f, false },
        { "ground from above", Vec3(6, 1.70f, -7), Vec3(6, 0, -5.2f),             50, Light::Day,   0,    false },
        { "wet, night",        Vec3(.1f, 1.70f, -6.4f), Vec3(.1f, 1.25f, 0),      42, Light::Night, .75f, false },
    };
    return shots;
}

class Scene {
public:
    ~Scene() { close(); }

    bool open(std::string& error, bool visible = false) {
        if (m_open) return true;
        if (!m_win.create(L"forge textures", 760, 500)) { error = "cannot open the window"; return false; }
        // Sheets are read back from the swap chain; the window itself is only
        // wanted by --watch. Several sessions share this desktop.
        if (!visible) ShowWindow(m_win.hwnd(), SW_HIDE);
        m_win.setClickToCapture(false);
        if (!m_gfx.init(m_win.hwnd(), m_win.width(), m_win.height())) { error = "renderer: " + m_gfx.lastError(); m_win.destroy(); return false; }
        PostSettings& p = m_gfx.post();
        p.motionBlur = p.dof = false;
        p.grain = 0;
        p.autoExposure = false;
        p.contrast = p.saturation = 1;
        buildStage();
        m_open = true;
        return true;
    }
    void close() {
        if (!m_open) return;
        m_surface.release();
        for (GpuMesh* g : { &m_wall, &m_ground, &m_ball, &m_column, &m_cards[0], &m_cards[1], &m_cards[2] }) g->release();
        m_gfx.shutdown();
        m_win.destroy();
        m_open = false;
    }

    // Maps from a folder with the game's names. `metres` is the tile's period.
    bool load(const std::string& folder, float metres, std::string& error) { return load(folder, metres, m_surface, error); }
    bool load(const std::string& folder, float metres, SurfaceTexture& to, std::string& error) {
        SurfaceMaps maps;
        if (!findSurfaceMaps(folder, maps, error)) return false;
        // Cloth, skin and hair are seen from a step away, walls from across a
        // street: small tiles get the same stage at a quarter of the size.
        m_scale = metres < .2f ? .25f : 1.f;
        maps.tilesPerMetre = m_scale / metres;
        return to.load(m_gfx.device(), m_gfx.device(), maps, error);
    }
    float scale() const { return m_scale; }
    // The line under a sheet that says how big and how far things are.
    std::string sizes() const {
        char b[200];
        snprintf(b, sizeof b, "wall %.1f m away, close %.1f, far %.1f; ball %.1f m across; cards 4 / 18 / 80 %%. Squares on wet ground are the game's puddles.",
                 6.4f * m_scale, 1.7f * m_scale, 15 * m_scale, 1.7f * m_scale);
        return b;
    }

    bool shot(const SceneShot& s, Image& out, int frames = 12) {
        PostSettings& p = m_gfx.post();
        const float feedback = p.taaFeedback;
        m_gfx.postfx().resetHistory();
        for (int f = 0; f < frames; ++f) {
            if (!m_win.pumpMessages()) return false;
            p.taaFeedback = std::min(feedback, 1.f - 1.f / (f + 1));    // a plain average of the jittered frames
            draw(s);
        }
        p.taaFeedback = feedback;
        std::vector<uint8_t> rgba;
        gpu::Device* dev = m_gfx.device();
        if (!dev->backbuffer() || !dev->readPixels(dev->backbuffer(), rgba)) return false;
        out = Image((int)dev->backbuffer()->width(), (int)dev->backbuffer()->height(), 3);
        for (size_t i = 0, n = (size_t)out.w * out.h; i < n; ++i) for (int c = 0; c < 3; ++c) out.px[i * 3 + c] = rgba[i * 4 + c];
        return true;
    }

protected:
    Window m_win;
    Renderer m_gfx;
    SurfaceTexture m_surface;
    SurfaceTexture* m_shown = &m_surface;       // what the stage is made of
    GpuMesh m_wall, m_ground, m_ball, m_column, m_cards[3];
    float m_scale = 1;
    bool m_open = false;

    // A grid of nu x nv cells; at(a, b) with a, b in 0..1 fills a vertex.
    GpuMesh grid(int nu, int nv, const std::function<void(float a, float b, SimpleVertex& v, Vec3& tangent)>& at) {
        std::vector<SimpleVertex> v;
        std::vector<uint32_t> ix;
        for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) {
            SimpleVertex q;
            q.col = Vec3(1, 1, 1);
            Vec3 t(1, 0, 0);
            at(i / (float)nu, j / (float)nv, q, t);
            // The shader rescales the UVs by the length of the packed tangent,
            // which is only 1 to within half a percent: at 4 m of UV that bends
            // a row of bricks by 2 cm. Undone here, vertex by vertex.
            const Vec3 packed(std::round(t.x * 127) / 127, std::round(t.y * 127) / 127, std::round(t.z * 127) / 127);
            q.uv[0] /= length(packed);
            q.uv[1] /= length(cross(q.nrm, packed));
            q.tan[0] = (int8_t)std::lround(t.x * 127);
            q.tan[1] = (int8_t)std::lround(t.y * 127);
            q.tan[2] = (int8_t)std::lround(t.z * 127);
            q.tan[3] = 127;
            v.push_back(q);
        }
        for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) {
            const uint32_t a = j * (nu + 1) + i, b = a + 1, c = a + nu + 1, d = c + 1;
            for (uint32_t k : { a, b, d, a, d, c }) ix.push_back(k);
        }
        return m_gfx.createSimpleMesh(v, ix);
    }
    // UVs are metres, laid as the game lays them (MeshBuilder buildBox): on what
    // stands, v runs up and u to the left, so the first row of an image is at the
    // foot of the wall; the ground is seen the way its image is stored. In both
    // cross(normal, tangent) points along +v.
    void buildStage() {
        m_wall = grid(24, 12, [](float a, float b, SimpleVertex& v, Vec3& t) {
            v.pos = Vec3(lerp(-18, 18, a), lerp(12, 0, b), 0);
            v.nrm = Vec3(0, 0, -1);
            v.uv[0] = -v.pos.x; v.uv[1] = v.pos.y;
            t = Vec3(-1, 0, 0);
        });
        m_ground = grid(40, 40, [](float a, float b, SimpleVertex& v, Vec3&) {
            v.pos = Vec3(lerp(-60, 60, a), 0, lerp(0, -140, b));
            v.nrm = Vec3(0, 1, 0);
            v.uv[0] = v.pos.x; v.uv[1] = -v.pos.z;
        });
        auto round = [](float R, float phi, float& s, float& c, Vec3& t) {
            s = std::sin(phi); c = std::cos(phi);
            t = Vec3(-c, 0, -s);
            (void)R;
        };
        m_ball = grid(96, 48, [round](float a, float b, SimpleVertex& v, Vec3& t) {
            const float R = .85f, phi = lerp(-kPi, kPi, a), th = lerp(kPi / 2, -kPi / 2, b);
            float s, c;
            round(R, phi, s, c, t);
            v.nrm = Vec3(s * std::cos(th), std::sin(th), -c * std::cos(th));
            v.pos = Vec3(-1.55f, R, -1.75f) + v.nrm * R;
            v.uv[0] = -phi * R; v.uv[1] = th * R;
        });
        m_column = grid(96, 12, [round](float a, float b, SimpleVertex& v, Vec3& t) {
            const float R = .55f, phi = lerp(-kPi, kPi, a);
            float s, c;
            round(R, phi, s, c, t);
            v.nrm = Vec3(s, 0, -c);
            v.pos = Vec3(1.75f + R * s, lerp(4.2f, 0, b), -1.35f - R * c);
            v.uv[0] = -phi * R; v.uv[1] = v.pos.y;
        });
        for (int k = 0; k < 3; ++k) m_cards[k] = grid(1, 1, [k](float a, float b, SimpleVertex& v, Vec3&) {
            v.pos = Vec3(-2.75f + .22f * k + .2f * a, 2.62f - .2f * b, -.9f);
            v.nrm = Vec3(0, 0, -1);
        });
    }

    void draw(const SceneShot& s, bool vsync = false) {
        m_win.beginFrame();
        const float aspect = (float)m_win.width() / m_win.height(), tanV = std::tan(s.fov * .5f * DEG2RAD);
        const Vec3 fwd = normalize(s.look - s.eye), right = normalize(cross(Vec3(0, 1, 0), fwd)), up = cross(fwd, right);
        FrameConstants fc;
        fc.viewProj = matLookAtLH(s.eye, s.look, Vec3(0, 1, 0)) * matPerspectiveLH(s.fov * DEG2RAD, aspect, .1f, 300);
        auto put = [](float* d, const Vec3& v, float w) { d[0] = v.x; d[1] = v.y; d[2] = v.z; d[3] = w; };
        put(fc.camPos, s.eye, 0);
        put(fc.camRight, right, tanV * aspect);
        put(fc.camUp, up, tanV);
        put(fc.camFwd, fwd, 0);

        AtmosphereIn air;
        air.wetness = s.wet;
        if (s.wet > 0) { air.skyColor = Vec3(.52f, .55f, .60f); air.sunColor = Vec3(.54f, .57f, .62f); }    // the game's rain; the defaults are its clear day
        const LightingState sky = evaluateLighting(s.light == Light::Night ? 23.f : 14.f, air);
        applyLightingTo(fc.lightDir, fc.lightColor, fc.sky, fc.fog, sky);
        fc.fog[0] = 200; fc.fog[1] = 900;
        Vec3 sun(fc.lightDir[0], fc.lightDir[1], fc.lightDir[2]);
        if (s.light == Light::Day) {
            // From the upper left and across the wall, so relief throws light and shade.
            sun = normalize(s.sunAhead ? Vec3(-.22f, .38f, -.9f) : Vec3(-.80f, .62f, -.48f));
            put(fc.lightDir, sun, fc.lightDir[3]);
        }
        m_gfx.post().manualEV = s.light == Light::Night ? -1.f : -1.1f;
        m_gfx.setFrameConstants(fc);
        WeatherConstants weather;
        weather.wet[0] = s.wet;
        m_gfx.setWeatherConstants(weather);

        m_gfx.clearLights();
        if (s.light == Light::Night) {
            PunctualLight lamp;
            lamp.position = Vec3(-.35f, 4.3f, -3.0f);
            lamp.direction = Vec3(0, -1, 0);
            lamp.range = 16;
            lamp.color = Vec3(1, .78f, .52f);
            lamp.intensity = 42;
            lamp.innerDeg = 38; lamp.outerDeg = 78;
            lamp.castsShadow = true;
            m_gfx.addLight(lamp);
        }

        CascadeView view;
        view.camPos = s.eye; view.camFwd = fwd; view.camRight = right; view.camUp = up;
        view.tanHalfFovY = tanV; view.aspect = aspect; view.nearZ = .25f; view.farZ = 40; view.lightDir = sun;
        m_gfx.fitShadowCascades(view);

        auto stage = [&](bool depthOnly) {
            Material m;
            m.roughness = .8f;
            m_gfx.setMaterial(m);
            m_gfx.setSurface(m_shown);
            for (const GpuMesh* g : { &m_wall, &m_ground, &m_ball, &m_column }) m_gfx.drawStatic(*g, Mat4::identity(), Vec3(1, 1, 1), depthOnly);
            m_gfx.setSurface(nullptr);
            const float card[3] = { .04f, .18f, .80f };
            for (int k = 0; k < 3; ++k) m_gfx.drawStatic(m_cards[k], Mat4::identity(), Vec3(card[k], card[k], card[k]), depthOnly);
        };
        for (int c = 0; c < kShadowCascades; ++c) { m_gfx.beginShadowPass(c); stage(true); }
        const int spots = m_gfx.prepareSpotShadows(s.eye);
        for (int k = 0; k < spots; ++k) { m_gfx.beginSpotShadowPass(k); stage(true); }
        m_gfx.beginDepthPrepass();
        stage(true);
        m_gfx.endDepthPrepass();
        m_gfx.beginScenePass();
        m_gfx.drawSky();
        stage(false);
        m_gfx.present(vsync, 1 / 60.f);
    }
};

} // namespace tex
