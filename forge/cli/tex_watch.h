// tex_watch.h - `forge textures brick --watch`: a window with the material on
// the stage of tex_scene.h that follows the source. On every save the baker
// (tex_bake.h) is compiled and run on the side; the picture changes when the new
// maps are there and stays as it was when they are not. Checks and the usual
// sheets are made after that, without stopping the window.
#pragma once
#include "../../src/render/DevUI.h"
#include "tex_light.h"
#include <set>

namespace tex {

class LiveScene : public Scene {
public:
    ~LiveScene() { if (m_open) { m_before.release(); m_ui.shutdown(); } }

    bool openLive(std::string& error) {
        if (!open(error, true)) return false;
        SetWindowPos(m_win.hwnd(), nullptr, 0, 0, 1140, 790, SWP_NOMOVE | SWP_NOZORDER);
        m_uiReady = m_ui.init(m_gfx.device(), m_gfx.device(), m_gfx.shaderDir());
        stand(0);
        return true;
    }
    bool show(const std::string& folder, const std::string& before, float metres, std::string& error) {
        m_shown = &m_surface;
        m_loaded = load(folder, metres, error);
        m_hasBefore = m_loaded && !before.empty() && load(before, metres, m_before, error);
        return m_loaded;
    }
    // A key that went down in the last frame.
    bool hit(int key) const { return std::find(m_hits.begin(), m_hits.end(), key) != m_hits.end(); }
    bool grab(Image& out) {
        std::vector<uint8_t> rgba;
        gpu::Device* dev = m_gfx.device();
        if (!dev->backbuffer() || !dev->readPixels(dev->backbuffer(), rgba)) return false;
        out = Image((int)dev->backbuffer()->width(), (int)dev->backbuffer()->height(), 3);
        for (size_t i = 0, n = (size_t)out.w * out.h; i < n; ++i) for (int c = 0; c < 3; ++c) out.px[i * 3 + c] = rgba[i * 4 + c];
        return true;
    }
    // Sheets are drawn by the same window, without the words on it.
    void plain() { m_gfx.setOverlay(nullptr, nullptr); m_shown = &m_surface; }

    struct Words { std::vector<std::string> status, checks, errors; std::vector<int> levels; };
    bool frame(const Words& w) {
        if (!m_win.pumpMessages()) return false;
        m_hits.clear();
        for (int k = 1; k < 256; ++k) if (m_win.keyPressed(k)) m_hits.push_back(k);
        if (m_win.resized()) m_gfx.resize(m_win.width(), m_win.height());
        move();
        m_shown = m_hasBefore && m_win.keyDown(VK_SPACE) ? &m_before : &m_surface;
        words(w);
        if (m_loaded) draw(m_view, true);
        else { m_win.beginFrame(); m_gfx.beginScenePass(); m_gfx.drawSky(); m_gfx.present(true, 1 / 60.f); }
        return true;
    }

private:
    SurfaceTexture m_before;
    DevUI m_ui;
    SceneShot m_view{};
    std::vector<int> m_hits;
    bool m_uiReady = false, m_loaded = false, m_hasBefore = false;
    float m_lastX = 0, m_lastY = 0;

    void stand(size_t shot) { if (shot < sceneShots().size()) { m_view = sceneShots()[shot]; m_gfx.postfx().resetHistory(); } }
    void move() {
        for (int k = 0; k < 8; ++k) if (hit('1' + k)) stand(k);
        if (hit('L')) m_view.light = m_view.light == Light::Day ? Light::Night : Light::Day;
        if (hit('W')) m_view.wet = m_view.wet > 0 ? 0 : .75f;
        const float dx = m_win.mouseX() - m_lastX, dy = m_win.mouseY() - m_lastY;
        m_lastX = m_win.mouseX(); m_lastY = m_win.mouseY();
        Vec3 dir = normalize(m_view.look - m_view.eye);
        const Vec3 side = normalize(cross(Vec3(0, 1, 0), dir));
        float yaw = std::atan2(dir.x, dir.z), pitch = std::asin(clampf(dir.y, -1, 1));
        if (m_win.keyDown(VK_LBUTTON)) { yaw -= dx * .003f; pitch = clampf(pitch + dy * .003f, -1.5f, 1.5f); }
        if (m_win.keyDown(VK_RBUTTON)) m_view.eye = m_view.eye - side * (dx * .006f) + Vec3(0, dy * .006f, 0);
        dir = Vec3(std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch));
        m_view.eye = m_view.eye + dir * (m_win.wheel() * .35f);
        m_view.eye.y = std::max(.08f, m_view.eye.y);
        m_view.eye.z = std::min(-.12f, m_view.eye.z);       // the wall stands at 0
        m_view.look = m_view.eye + dir;
    }
    static std::wstring wide(const std::string& s) {
        std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size());
        return w;
    }
    void words(const Words& w) {
        if (!m_uiReady) return;
        DevUIInput in;
        in.mouseX = m_win.mouseX(); in.mouseY = m_win.mouseY();
        m_ui.begin(m_win.width(), m_win.height(), in);
        const float high = m_ui.lineHeight() + 2;
        float y = 8;
        auto block = [&](const std::vector<std::string>& lines, UiColor back, const std::function<UiColor(size_t)>& colour) {
            if (lines.empty()) return;
            float width = 0;
            for (const std::string& s : lines) width = std::max(width, m_ui.measureText(wide(s).c_str()));
            m_ui.fillRect(4, y - 4, width + 12, high * lines.size() + 8, back);
            for (size_t i = 0; i < lines.size(); ++i) { m_ui.textAt(10, y, wide(lines[i]).c_str(), colour(i)); y += high; }
            y += 12;
        };
        const bool before = m_shown == &m_before;
        std::vector<std::string> status = w.status;
        if (before) status.push_back("BEFORE");
        block(status, UiColor(0, 0, 0, .55f), [&](size_t i) { return before && i + 1 == status.size() ? UiColor(1, .82f, .3f) : UiColor(.92f, .94f, .98f); });
        block(w.errors, UiColor(.25f, 0, 0, .8f), [](size_t) { return UiColor(1, .55f, .5f); });
        block(w.checks, UiColor(0, 0, 0, .55f), [&](size_t i) { return w.levels[i] == kFail ? UiColor(1, .45f, .4f) : UiColor(.95f, .82f, .35f); });
        m_ui.textAt(10, m_win.height() - high - 6, L"left look  right slide  wheel go  1-8 views  L lamp  W wet  Space before  P keep before  Tab next  S light sheet  R rebuild  Esc quit", UiColor(.80f, .83f, .88f));
        m_ui.end();
        m_gfx.setOverlay([](void* u, int ww, int hh) { ((DevUI*)u)->render(ww, hh); }, &m_ui);
    }
};

struct LiveTile { std::string name; float metres = 1; int size = 0; double wall = -1, cpu = -1; std::vector<Param> knobs; };
inline std::vector<LiveTile> readList(const std::string& path) {
    std::vector<LiveTile> out;
    const std::string text = readText(path);
    for (size_t p = 0; p < text.size();) {
        size_t e = text.find('\n', p);
        if (e == std::string::npos) e = text.size();
        const std::string l = text.substr(p, e - p);
        char name[64] = "";
        LiveTile t;
        Param k;
        int set = 0, at = 0;
        if (sscanf_s(l.c_str(), "tile %63s %f %d %lf %lf", name, (unsigned)sizeof name, &t.metres, &t.size, &t.wall, &t.cpu) == 5) { t.name = name; out.push_back(t); }
        else if (!out.empty() && sscanf_s(l.c_str(), "knob %63s %f %f %f %d %n", name, (unsigned)sizeof name, &k.value, &k.lo, &k.hi, &set, &at) == 5) { k.key = name; k.set = set != 0; k.label = l.substr(at); out.back().knobs.push_back(k); }
        p = e + 1;
    }
    return out;
}

// Compiles the baker when a material is newer than it.
inline bool buildBaker(const std::string& dir, std::vector<std::string>& errors, double& seconds, const std::function<void()>& idle) {
    const double start = forge::now();
    std::string err, out;
    errors.clear();
    seconds = 0;
    if (!vcEnv(err)) { errors.push_back(err); return false; }
    const std::string core = ROOT + "\\forge\\core", lib = BUILD + "\\forge_core.lib", engine = BUILD + "\\forge_engine.lib";
    if (mtime(lib) < std::max(newestIn(core, "*.cpp"), newestIn(core, "*.h"))) {
        if (run("cmd.exe /d /s /c \"\"" + ROOT + "\\forge\\build.bat\" libs\"", ROOT, nullptr, out, 600000, idle) != 0) { errors = errorLines(out); return false; }
    }
    const std::string src = dir + "\\bake.cpp", obj = dir + "\\bake.obj", exe = dir + "\\bake.exe";
    if (!exists(src)) writeText(src, "#include \"" + ROOT + "\\forge\\cli\\tex_bake.h\"\n");
    const std::string cl = tool("cl.exe") + " /nologo /c /std:c++17 /EHsc /O2 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /W3 /fp:fast \"" + src + "\" /Fo\"" + obj + "\"";
    int rc = run(cl, ROOT, &g_env, out, 300000, idle);
    if (rc == 0) rc = run(tool("link.exe") + " /nologo /SUBSYSTEM:CONSOLE \"" + obj + "\" \"" + lib + "\" \"" + engine + "\" /OUT:\"" + exe + "\" user32.lib gdi32.lib", ROOT, &g_env, out, 300000, idle);
    if (rc != 0) errors = rc == -1 ? std::vector<std::string>{ "the compiler did not start" } : errorLines(out);
    seconds = forge::now() - start;
    return rc == 0;
}

inline void copyMaps(const std::string& from, const std::string& to) {
    mkdirs(to);
    for (const char* may : { "Metallic", "Height" }) DeleteFileA((to + "\\tile_" + may + ".png").c_str());
    for (const std::string& f : listFiles(from, "tile_*.png")) CopyFileA(f.c_str(), (to + f.substr(f.find_last_of('\\'))).c_str(), FALSE);
}

inline int watch(const Options& o, int argc, char** argv) {
    const std::string root = outDir("textures"), dir = BUILD + "\\tex";
    std::string args;
    for (int i = 2; i < argc; ++i) if (strcmp(argv[i], "--watch") && strcmp(argv[i], "--grab")) args += std::string(" ") + argv[i];
    // Now, and before: what P kept, or else the last bake that looked different.
    const std::string bakes = dir + "\\new", nows = dir + "\\now", befores = dir + "\\before";
    for (const std::string& d : { bakes, nows, befores }) mkdirs(d);

    LiveScene scene;
    LiveScene::Words words;
    std::string error;
    if (!scene.openLive(error)) { fprintf(stderr, "%s\n", error.c_str()); return 1; }

    auto saved = [&] {
        uint64_t t = std::max(newestIn(ROOT + "\\forge\\lib\\materials", "*.h"), mtime(ROOT + "\\forge\\lib\\materials.h"));
        t = std::max(t, std::max(mtime(ROOT + "\\src\\render\\MaterialTiles.h"), newestIn(ROOT + "\\forge\\cli", "tex_*.h")));
        return std::max(t, std::max(newestIn(ROOT + "\\forge\\core", "*.h"), newestIn(ROOT + "\\forge\\core", "*.cpp")));
    };
    std::vector<LiveTile> tiles;
    size_t at = 0;
    std::set<std::string> kept, compared;        // names P was pressed for; names that have a before
    bool quit = false;

    // The checks and the sheets of the material on show, beside the window.
    struct Side { std::thread thread; std::atomic<bool> busy{ false }; Study study; bool ok = false; bool fresh = false; } side;
    auto startStudy = [&](const LiveTile& t) {
        if (side.thread.joinable()) side.thread.join();
        side.busy = side.fresh = true;
        side.study = Study();
        side.thread = std::thread([&side, t, nows, root, o] {
            Baked b;
            b.wall = t.wall; b.cpu = t.cpu; b.knobs = t.knobs;
            const TileRecipe recipe{ t.name.c_str(), t.metres, t.size, nullptr };
            side.ok = readMaps(nows + "\\" + t.name, b.maps) && study(recipe, b, o, root + "\\" + t.name, side.study);
            side.busy = false;
        });
    };
    auto headline = [&](const std::string& what) {
        words.status = { what };
        if (at < tiles.size()) {
            const LiveTile& t = tiles[at];
            char b[160];
            snprintf(b, sizeof b, "%s  %.4g m  seed %d  bake %.2f s%s", t.name.c_str(), t.metres, o.seed, t.wall, kept.count(t.name) ? "  (before is kept)" : "");
            words.status.insert(words.status.begin(), b);
            for (const Param& p : t.knobs) words.status.push_back("  " + knobLine(p));
        }
    };
    auto present = [&] {
        if (at >= tiles.size()) return;
        const LiveTile& t = tiles[at];
        if (!scene.show(nows + "\\" + t.name, compared.count(t.name) ? befores + "\\" + t.name : "", t.metres, error)) words.errors = { error };
        words.checks.clear(); words.levels.clear();
        startStudy(t);
    };
    // A child runs or the compiler does: the window goes on.
    auto idle = [&] { if (!quit && (!scene.frame(words) || scene.hit(VK_ESCAPE))) quit = true; };

    uint64_t seen = 0;
    double polled = 0, changed = forge::now();
    bool want = true;
    int grabIn = 0;
    printf("watching the materials (window: Esc quits)\n");
    fflush(stdout);
    while (!quit) {
        if (want) {
            want = false;
            // Editors save in several steps: take what is there a moment later.
            const double settle = forge::now() + .08;
            while (forge::now() < settle && !quit) idle();
            seen = saved();
            headline("building...");
            double compiled = 0;
            std::vector<std::string> errors;
            std::string out;
            bool ok = buildBaker(dir, errors, compiled, idle);
            if (ok && !quit) {
                DeleteFileA((bakes + "\\list.txt").c_str());
                const int rc = run("\"" + dir + "\\bake.exe\" \"" + bakes + "\"" + args, ROOT, nullptr, out, 120000, idle);
                if (rc != 0) { ok = false; errors = rc == -2 ? std::vector<std::string>{ "the bake ran for two minutes and was stopped" } : out.empty() ? std::vector<std::string>{ "the baker crashed" } : errorLines(out); }
            }
            if (quit) break;
            char b[160];
            if (!ok) {
                words.errors = errors;
                headline("does not build: this is the last good bake");
                printf("does not build:\n");
                for (const std::string& e : errors) printf("  %s\n", e.c_str());
            } else {
                words.errors.clear();
                if (side.thread.joinable()) side.thread.join();     // it reads the maps that are replaced now
                const std::string current = at < tiles.size() ? tiles[at].name : "";
                tiles = readList(bakes + "\\list.txt");
                at = 0;
                for (size_t i = 0; i < tiles.size(); ++i) {
                    const std::string &n = tiles[i].name, from = bakes + "\\" + n, now = nows + "\\" + n;
                    if (n == current) at = i;
                    TileMaps was, is;
                    if (!kept.count(n) && !current.empty() && readMaps(now, was) && readMaps(from, is) && !sameMaps(was, is)) { copyMaps(now, befores + "\\" + n); compared.insert(n); }
                    copyMaps(from, now);
                }
                present();
                snprintf(b, sizeof b, "%.1f s after the save (build %.1f)", forge::now() - changed, compiled);
                headline(b);
                printf("%s: %s\n", at < tiles.size() ? tiles[at].name.c_str() : "nothing", b);
            }
            fflush(stdout);
            if (o.grab) grabIn = 30;
        }
        if (!scene.frame(words)) break;
        if (side.fresh && !side.busy) {
            side.fresh = false;
            for (const CheckLine& l : side.study.checked.report.lines) if (l.level >= kWarn) { words.checks.push_back(lineOf(l)); words.levels.push_back(l.level); }
            const std::string counts = "checks: " + countsOf(side.study.checked.report);
            words.status.push_back(side.ok ? counts + ", sheet.png is fresh" : "the sheets could not be written");
            printf("  %s\n", words.status.back().c_str());
            for (const std::string& l : words.checks) printf("  %s\n", l.c_str());
            fflush(stdout);
            if (o.grab) grabIn = 3;
        }
        if (grabIn > 0 && --grabIn == 0) {
            Image im;
            if (scene.grab(im) && writePng(root + "\\window.png", im)) { printf("  window: %s\n", shortPath(root + "\\window.png").c_str()); fflush(stdout); }
        }
        if (scene.hit(VK_ESCAPE)) break;
        if (scene.hit('R')) { want = true; changed = forge::now(); }
        if (scene.hit(VK_TAB) && tiles.size() > 1) { at = (at + 1) % tiles.size(); present(); headline(""); }
        if (scene.hit('P') && at < tiles.size()) {
            const std::string n = tiles[at].name;
            if (kept.count(n)) kept.erase(n);
            else { kept.insert(n); compared.insert(n); copyMaps(nows + "\\" + n, befores + "\\" + n); present(); }
            headline("");
        }
        if (scene.hit('S') && at < tiles.size() && !side.busy) {
            std::vector<Image> shots;
            Kept k = side.study.kept;
            scene.plain();
            lightSheets(scene, root + "\\" + tiles[at].name, k, tiles[at].metres, side.study.caption, shots);
            present();
            headline("light.png is written");
        }
        if (forge::now() - polled > .1) {
            polled = forge::now();
            if (saved() > seen) { want = true; changed = polled; }
        }
    }
    if (side.thread.joinable()) side.thread.join();
    return 0;
}

} // namespace tex
