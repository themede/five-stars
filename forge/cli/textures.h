// textures.h - `forge textures`: bake tileable materials and look at them.
// Included once by forge.cpp, after its file helpers (ROOT, outDir, mkdirs).
//
//   forge textures                     every material on one sheet
//   forge textures brick,oak           those, each with its own folder of pictures
//   forge textures walls               a family: walls, ground, organic
//
// Pictures of <name> go to build\forge\look\textures\<name>\, the sheet of a
// run over several materials to build\forge\look\textures\sheet.png.
#pragma once
// windows.h (forge.cpp has it) makes `near` and `far` empty words. Materials are
// written without knowing that, so the two are put aside while they are read.
#pragma push_macro("near")
#pragma push_macro("far")
#undef near
#undef far
#include "../lib/materials.h"
#pragma pop_macro("far")
#pragma pop_macro("near")
#include "tex_pictures.h"
#include "tex_store.h"
#include "tex_scene.h"
#include "tex_check.h"
#include <charconv>

namespace tex {

struct Options {
    std::vector<std::string> names;             // materials and families as typed
    int size = 0, seed = 1;
    bool publish = false, pin = false, light = false, check = false;
    std::string maps;                           // look at these maps instead of baking: game, pin, prev
    std::string base;                           // prev, pin, game; empty: pin if there is one, else prev
    float atU = .5f, atV = .5f;                 // centre of the crop
};

struct Family { const char* name; std::vector<TileRecipe> tiles; };
inline std::vector<Family> families() {
    std::vector<Family> f = { { "walls", {} }, { "ground", {} }, { "organic", {} } };
    materials::addWalls(f[0].tiles);
    materials::addGround(f[1].tiles);
    materials::addOrganic(f[2].tiles);
    return f;
}

inline bool wholeNumber(const char* s, int& value) {
    const char* end = s + strlen(s);
    const auto parsed = std::from_chars(s, end, value);
    return parsed.ec == std::errc() && parsed.ptr == end && s != end;
}

inline bool parse(int argc, char** argv, Options& o) {
    auto fail = [](const std::string& arg, const char* needs) {
        fprintf(stderr, "%s needs %s\n", arg.c_str(), needs);
        return false;
    };
    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        auto next = [&] { return ++i < argc ? argv[i] : ""; };
        if (arg == "--export") o.publish = true;
        else if (arg == "--pin") o.pin = true;
        else if (arg == "--light") o.light = true;
        else if (arg == "--check") o.check = true;
        else if (arg == "--maps") {
            o.maps = next();
            if (o.maps != "prev" && o.maps != "pin" && o.maps != "game") return fail(arg, "prev, pin or game");
        }
        else if (arg == "--size") { if (!wholeNumber(next(), o.size) || !tileSizeValid(o.size)) return fail(arg, "a power of two from 64 to 2048"); }
        else if (arg == "--seed") { if (!wholeNumber(next(), o.seed) || o.seed < 0 || o.seed > 65535) return fail(arg, "an integer from 0 to 65535"); }
        else if (arg == "--base") {
            o.base = next();
            if (o.base != "prev" && o.base != "pin" && o.base != "game") return fail(arg, "prev, pin or game");
        } else if (arg == "--at") {
            char tail = 0;
            if (sscanf_s(next(), "%f,%f%c", &o.atU, &o.atV, &tail, 1) != 2) return fail(arg, "u,v from 0 to 1, for example 0.25,0.7");
        } else if (!arg.empty() && arg[0] != '-') {
            for (size_t p = 0; p <= arg.size();) {
                size_t q = arg.find(',', p);
                if (q == std::string::npos) q = arg.size();
                if (q > p) o.names.push_back(arg.substr(p, q - p));
                p = q + 1;
            }
        } else {
            fprintf(stderr, "unexpected argument '%s'\n", arg.c_str());
            return false;
        }
    }
    return true;
}

// Materials for the typed names, in the baker's order. False: a name is unknown.
inline bool choose(const Options& o, std::vector<TileRecipe>& out) {
    const auto groups = families();
    const std::vector<TileRecipe> all = materialRecipes();
    std::vector<bool> take(all.size(), o.names.empty());
    for (const std::string& n : o.names) {
        bool known = n == "all";
        for (size_t i = 0; i < all.size(); ++i) if (n == "all" || n == all[i].name) take[i] = known = true;
        for (const Family& g : groups) if (n == g.name) for (const TileRecipe& t : g.tiles)
            for (size_t i = 0; i < all.size(); ++i) if (!strcmp(all[i].name, t.name)) take[i] = known = true;
        if (known) continue;
        fprintf(stderr, "no texture '%s'. Available:", n.c_str());
        for (const Family& g : groups) {
            fprintf(stderr, "\n  %-8s", g.name);
            for (const TileRecipe& t : g.tiles) fprintf(stderr, " %s", t.name);
        }
        fprintf(stderr, "\n");
        return false;
    }
    for (size_t i = 0; i < all.size(); ++i) if (take[i]) out.push_back(all[i]);
    return true;
}

// What stands in the game (walls, trunks) has v running up and u to the left:
// the image hangs there turned by half a turn, its first row at the foot. So
// that water runs down in the pictures too, maps are turned before they are
// drawn. The files keep the game's order.
inline bool stands(const std::string& name) {
    static const std::vector<TileRecipe> walls = [] { std::vector<TileRecipe> w; materials::addWalls(w); return w; }();
    for (const TileRecipe& t : walls) if (name == t.name) return true;
    return name.find("bark") != std::string::npos;
}
inline Image turned(const Image& m, bool slopes = false) {
    Image out(m.w, m.h, m.ch);
    const size_t n = (size_t)m.w * m.h;
    for (size_t i = 0; i < n; ++i) for (int c = 0; c < m.ch; ++c) {
        const uint8_t v = m.px[(n - 1 - i) * m.ch + c];
        out.px[i * m.ch + c] = slopes && c < 2 ? (uint8_t)std::min(255, 256 - v) : v;      // 128 is flat
    }
    return out;
}
// The maps as they are seen, lit from the upper left.
inline TileMaps shown(const TileMaps& m, const std::string& name) {
    TileMaps out;
    if (!stands(name)) out = m;
    else {
        out.color = turned(m.color); out.normal = turned(m.normal, true); out.roughness = turned(m.roughness);
        out.occlusion = turned(m.occlusion); out.metallic = turned(m.metallic);
    }
    out.lit = litFromMaps(out);
    return out;
}
inline TileFindings shown(const TileFindings& f, const std::string& name) {
    if (!stands(name)) return f;
    TileFindings out = f;
    out.blur = turned(f.blur); out.height = turned(f.height);
    for (TileFindings::Spot& s : out.spots) { s.u = std::fmod(1.f - s.u, 1.f); s.v = std::fmod(1.f - s.v, 1.f); }
    return out;
}

inline float meanOf(const Image& m) {
    double s = 0;
    for (uint8_t v : m.px) s += v;
    return (float)(s / m.px.size() / 255);
}
inline std::string describe(const TileMaps& m) {
    const Vec3 c = meanColour(m.color);
    char b[160];
    snprintf(b, sizeof b, "%d px, mean colour %.0f %.0f %.0f, roughness %.2f, occlusion %.2f", m.color.w, c.x, c.y, c.z, meanOf(m.roughness), meanOf(m.occlusion));
    return b;
}

// was / now / difference: the whole tile, the 4x4 repeat and a crop at true
// pixel size, then the normal and roughness maps.
inline Image diffSheet(const TileMaps& was, const TileMaps& now, const Options& o, std::vector<std::string>& lines) {
    Sheet sh;
    sh.cols = 3;
    sh.tileW = sh.tileH = 480;
    const int n = sh.tileW, big = std::max(was.color.w, now.color.w);
    auto row = [&](const char* what, const Image& a, const Image& b) {
        const Difference d = difference(a, b);
        sh.add(a, std::string("was ") + what);
        sh.add(b, std::string("now ") + what);
        sh.add(d.picture, "difference x4");
        char l[160];
        snprintf(l, sizeof l, "%-10s mean difference %.1f of 255, %.0f%% of pixels moved by more than 8", what, d.mean, d.changed);
        lines.push_back(l);
    };
    row("tile", resized(was.lit, n, n), resized(now.lit, n, n));
    row("4x4", repeats(was.lit, 4, n), repeats(now.lit, 4, n));
    row("crop 1:1", crop(was.lit, o.atU, o.atV, n, n, big / was.color.w), crop(now.lit, o.atU, o.atV, n, n, big / now.color.w));
    row("normal", resized(was.normal, n, n), resized(now.normal, n, n));
    row("roughness", resized(was.roughness, n, n), resized(now.roughness, n, n));
    if (!was.metallic.px.empty() && !now.metallic.px.empty()) row("metal", resized(was.metallic, n, n), resized(now.metallic, n, n));
    lines.push_back("was: " + describe(was));
    lines.push_back("now: " + describe(now));
    sh.notes = lines;
    return sh.compose();
}

inline Image tileSheet(const TileMaps& m, const Options& o, const std::string& title, const Checked& c) {
    Sheet sh;
    sh.cols = 3;
    sh.tileW = sh.tileH = 512;
    const int n = sh.tileW;
    char at[64];
    snprintf(at, sizeof at, "crop 1:1 at %.2g,%.2g", stands(c.name) ? 1 - o.atU : o.atU, stands(c.name) ? 1 - o.atV : o.atV);
    sh.add(resized(m.lit, n, n), title);
    sh.add(repeats(m.lit, 2, n), "Repeat 2x2, seams in the middle");
    sh.add(repeats(m.lit, 4, n), "Repeat 4x4");
    sh.add(crop(m.lit, o.atU, o.atV, n, n), at);
    sh.add(crop(m.lit, 0, 0, n, n), "crop 1:1 on the seams");
    sh.add(resized(m.color, n, n), "Color");
    sh.add(resized(m.normal, n, n), "NormalDX");
    sh.add(resized(m.roughness, n, n), "Roughness");
    sh.add(resized(m.occlusion, n, n), "Ambient occlusion");
    addPictures(sh, m, shown(c.found, c.name), n);
    if (!m.metallic.px.empty()) sh.add(resized(m.metallic, n, n), "Metalness");
    sh.notes.push_back(describe(m) + (stands(c.name) ? "; shown as it hangs in the game, the files are half a turn round" : ""));
    addLines(sh, c.report);
    return sh.compose();
}

// Keeps the bake and compares it with the reference.
struct Kept { std::vector<std::string> lines; std::string now, base, baseName; };   // folders of maps; base empty: nothing to compare with
inline Kept keepAndCompare(const std::string& dir, const TileMaps& maps, const TileMaps& seen, const std::string& name, const Options& o) {
    Kept out;
    const std::string now = slotDir(dir, "now", o.seed), prev = slotDir(dir, "prev", o.seed), pin = slotDir(dir, "pin", o.seed);
    out.now = now;
    TileMaps last;
    const bool had = readMaps(now, last), same = had && sameMaps(last, maps);
    if (!same) {
        if (had) { removeDir(prev); MoveFileA(now.c_str(), prev.c_str()); }
        mkdirs(now);
        if (!maps.write(now)) out.lines.push_back("could not keep the maps in " + shortPath(now));
    }
    if (o.pin) {
        mkdirs(pin);
        out.lines.push_back(maps.write(pin) ? "pinned: later runs with this seed compare with this bake (--base prev for the last one)" : "could not write " + shortPath(pin));
        return out;
    }
    std::string base = o.base;
    if (base.empty()) base = exists(pin + "\\tile_Color.png") ? "pin" : "prev";
    const std::string from = base == "game" ? gameDir(name) : base == "pin" ? pin : prev;
    TileMaps was;
    if (from.empty() || !readMaps(from, was)) {
        if (!o.base.empty()) out.lines.push_back("nothing to compare with: no " + base + " maps for seed " + std::to_string(o.seed));
        return out;
    }
    out.base = from;
    out.baseName = base;
    std::vector<std::string> lines;
    const std::string file = dir + "\\diff.png";
    lines.push_back("compared with " + (base == "game" ? "the game's maps" : base == "pin" ? std::string("the pinned bake") : std::string("the bake before")) + (sameMaps(was, maps) ? ": identical" : ""));
    if (!writePng(file, diffSheet(shown(was, name), seen, o, lines))) return out;
    out.lines.insert(out.lines.end(), lines.begin(), lines.end());
    out.lines.push_back("diff: " + shortPath(file));
    return out;
}

// light.png: every shot of the scene. light_diff.png: was / now / difference
// of the first four, when there is something to compare with.
inline bool lightSheets(Scene& scene, const std::string& dir, const Kept& kept, float metres, const std::string& title, std::vector<Image>& now) {
    std::string error;
    const double start = forge::now();
    now.clear();
    auto render = [&](const std::string& maps, size_t count, std::vector<Image>& out) {
        if (!scene.open(error) || !scene.load(maps, metres, error)) return false;
        for (size_t i = 0; i < count; ++i) {
            out.emplace_back();
            if (!scene.shot(sceneShots()[i], out.back())) { error = "the window was closed"; return false; }
        }
        return true;
    };
    if (!render(kept.now, sceneShots().size(), now)) { fprintf(stderr, "light: %s\n", error.c_str()); return false; }
    Sheet sh;
    sh.cols = 2;
    sh.tileW = now[0].w; sh.tileH = now[0].h;
    for (size_t i = 0; i < now.size(); ++i) sh.add(now[i], std::string(sceneShots()[i].name));
    sh.notes.push_back(title + "   " + scene.sizes());
    if (!writePng(dir + "\\light.png", sh.compose())) return false;
    printf("  light: %s", shortPath(dir + "\\light.png").c_str());
    std::vector<Image> was;
    if (!kept.base.empty() && render(kept.base, 4, was)) {
        Sheet d;
        d.cols = 3;
        d.tileW = 520; d.tileH = 520 * now[0].h / now[0].w;
        for (size_t i = 0; i < was.size(); ++i) {
            const Difference x = difference(was[i], now[i]);
            const std::string what = sceneShots()[i].name;
            d.add(was[i], "was " + what);
            d.add(now[i], "now " + what);
            d.add(x.picture, "difference x4");
            char l[160];
            snprintf(l, sizeof l, "%-24s mean difference %.1f of 255, %.0f%% of pixels moved by more than 8", what.c_str(), x.mean, x.changed);
            d.notes.push_back(l);
        }
        if (!writePng(dir + "\\light_diff.png", d.compose())) return false;
        printf("   was / now: light_diff.png");
    }
    printf("   (%.1f s)\n", forge::now() - start);
    return true;
}

// The day view and the far wall of one material, for the sheets of a run over
// many. The maps go through a scratch folder: the renderer reads files.
inline bool quickLight(Scene& scene, const std::string& scratch, const TileMaps& maps, float metres, std::vector<Image>& now) {
    std::string error;
    mkdirs(scratch);
    now.assign(5, Image());
    if (maps.write(scratch) && scene.open(error) && scene.load(scratch, metres, error) &&
        scene.shot(sceneShots()[0], now[0]) && scene.shot(sceneShots()[4], now[4])) return true;
    fprintf(stderr, "light: %s\n", error.empty() ? "no picture" : error.c_str());
    return false;
}

// The maps to look at: a fresh bake, or the ones named by --maps. False with
// an empty error: there are none, go on without this material.
inline bool obtain(const TileRecipe& recipe, const Options& o, const std::string& dir, Baked& out, std::string& error) {
    if (o.maps.empty()) return bake(recipe, o.size ? o.size : recipe.size, o.seed, out, error);
    const std::string from = o.maps == "game" ? gameDir(recipe.name) : slotDir(dir, o.maps.c_str(), o.seed);
    return !from.empty() && readMaps(from, out.maps);
}

// --check: numbers alone, no pictures. Exit code 2 when something fails.
inline int checkOnly(const Options& o, const std::vector<TileRecipe>& chosen, const std::string& root) {
    std::vector<Checked> all;
    for (const TileRecipe& recipe : chosen) {
        Baked b;
        std::string error;
        if (!obtain(recipe, o, root + "\\" + recipe.name, b, error)) {
            if (error.empty()) { printf("%-16s no %s maps\n", recipe.name, o.maps.c_str()); continue; }
            fprintf(stderr, "%s: %s\n", recipe.name, error.c_str());
            return 1;
        }
        all.push_back(check(recipe, b, o.maps != "game"));
    }
    const std::string text = table(all), path = root + "\\checks.txt";
    printf("%s", text.c_str());
    writeText(path, text);
    printf("table: %s\n", shortPath(path).c_str());
    for (const Checked& c : all) if (c.report.worst() == kFail) return 2;
    return 0;
}

inline int look(const Options& o) {
    std::vector<TileRecipe> chosen;
    if (!choose(o, chosen)) return 1;
    const bool each = !o.names.empty();
    const std::string root = outDir("textures");
    if (o.check) return checkOnly(o, chosen, root);
    Scene scene;
    Sheet sheet, four, day, distant;
    four.cols = day.cols = distant.cols = sheet.cols = std::min(4, std::max(1, (int)chosen.size()));
    sheet.tileW = sheet.tileH = four.tileW = four.tileH = 512;
    day.tileW = distant.tileW = 512;
    day.tileH = distant.tileH = 512 * 500 / 760;
    for (const TileRecipe& recipe : chosen) {
        const std::string dir = root + "\\" + recipe.name;
        Baked b;
        std::string error;
        if (!obtain(recipe, o, dir, b, error)) {
            if (error.empty()) { printf("%-16s no %s maps\n", recipe.name, o.maps.c_str()); continue; }
            fprintf(stderr, "%s: %s\n", recipe.name, error.c_str());
            return 1;
        }
        const TileMaps& maps = b.maps;
        const TileMaps seen = shown(maps, recipe.name);
        Options at = o;                 // the crop is asked for in the coordinates of the files
        if (stands(recipe.name)) { at.atU = 1 - o.atU; at.atV = 1 - o.atV; }
        if (o.publish) {
            const std::string to = ROOT + "\\assets\\materials\\" + recipe.name;
            mkdirs(to);
            if (!maps.write(to)) {
                fprintf(stderr, "could not write maps to %s\n", to.c_str());
                return 1;
            }
        }
        char caption[128], cost[32];
        snprintf(caption, sizeof caption, "%s  %.4g m  %d px", recipe.name, recipe.metres, maps.color.w);
        snprintf(cost, sizeof cost, "%.2fs", b.wall);
        printf("%-40s  seed %d  %s%s\n", caption, o.seed, o.maps.empty() ? cost : (o.maps + " maps").c_str(), o.publish ? "  exported" : "");
        sheet.add(repeats(seen.lit, 2, sheet.tileW), caption);
        four.add(repeats(seen.lit, 4, four.tileW), caption);
        std::vector<Image> lit;
        if (!each) {
            if (o.light && !quickLight(scene, root + "\\_scratch", maps, recipe.metres, lit)) return 1;
            if (o.light) { day.add(lit[0], recipe.name); distant.add(lit[4], recipe.name); }
            continue;
        }
        mkdirs(dir);
        Kept kept;
        if (o.maps.empty()) kept = keepAndCompare(dir, maps, seen, recipe.name, at);
        else kept.now = o.maps == "game" ? gameDir(recipe.name) : slotDir(dir, o.maps.c_str(), o.seed);
        const Checked checked = check(recipe, b, o.maps != "game");
        std::string numbers = std::string(caption) + "\n";
        for (const CheckLine& l : checked.report.lines) {
            numbers += lineOf(l) + "\n";
            if (chosen.size() == 1 || l.level >= kWarn) printf("  %s\n", lineOf(l).c_str());
        }
        for (const std::string& l : kept.lines) printf("  %s\n", l.c_str());
        if (!writePng(dir + "\\sheet.png", tileSheet(seen, at, caption, checked)) ||
            !writePng(dir + "\\crop.png", crop(seen.lit, at.atU, at.atV, 1024, 1024)) ||
            !writePng(dir + "\\repeat.png", repeats(seen.lit, 4, 1536)) ||
            !writeText(dir + "\\numbers.txt", numbers)) return 1;
        if (o.light && !lightSheets(scene, dir, kept, recipe.metres, caption, lit)) return 1;
        if (o.light) { day.add(lit[0], recipe.name); distant.add(lit[4], recipe.name); }
        printf("  checks: %s   sheet: %s\n", countsOf(checked.report).c_str(), shortPath(dir + "\\sheet.png").c_str());
        fflush(stdout);
    }
    if ((each && chosen.size() == 1) || sheet.tiles.empty()) return 0;
    sheet.notes.push_back("Seed " + std::to_string(o.seed) + "   /   2x2 repeats");
    const std::string path = root + "\\sheet.png";
    if (!writePng(path, sheet.compose()) || !writePng(root + "\\repeat.png", four.compose())) return 1;
    printf("sheet: %s   (repeat.png: the same, 4x4)\n", shortPath(path).c_str());
    if (o.light) {
        if (!writePng(root + "\\light.png", day.compose()) || !writePng(root + "\\far.png", distant.compose())) return 1;
        printf("light: %s   (far.png: the same walls from far, where repeats show)\n", shortPath(root + "\\light.png").c_str());
    }
    return 0;
}

} // namespace tex

static int cmdTextures(int argc, char** argv) {
    tex::Options o;
    if (!tex::parse(argc, argv, o)) return 1;
    return tex::look(o);
}
