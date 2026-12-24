// textures.h - `forge textures`: bake tileable materials and look at them.
// Included once by forge.cpp, after its file helpers (ROOT, outDir, mkdirs).
//
//   forge textures                     every material on one sheet
//   forge textures brick,oak           those, each with its own folder of pictures
//   forge textures walls               a family: walls, ground, organic
//
// Pictures of <name> go to build\forge\look\textures\<name>\, the sheet of a
// run over several materials to build\forge\look\textures\sheet.png.
//
//   tex_options.h   the command line and the list of materials
//   tex_check.h     a bake, its checks, the table
//   tex_show.h      the sheets of one material, was / now
//   tex_store.h     kept bakes and the game's maps
//   tex_scene.h     the game's renderer on a wall, a ground, a ball and a column
//   tex_vary.h      one knob or seed after another on one sheet
//   tex_sample.h    a material to copy from
#pragma once
#include "tex_show.h"
#include "tex_scene.h"
#include "tex_vary.h"

namespace tex {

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
    if (o.maps.empty()) return bake(recipe, o.size ? o.size : recipe.size, o.seed, o.knobs, out, error);
    const std::string from = o.maps == "game" ? gameDir(recipe.name) : slotDir(dir, o.maps.c_str(), o.seed);
    return !from.empty() && readMaps(from, out.maps);
}

// --check: numbers alone, no pictures. Exit code 2 when something fails.
inline int checkOnly(const Options& o, const std::vector<TileRecipe>& chosen, const std::string& root) {
    std::vector<Checked> all;
    for (const TileRecipe& recipe : chosen) for (int s = 1; s <= std::max(1, o.seeds); ++s) {
        Options one = o;
        if (o.seeds) one.seed = s;
        Baked b;
        std::string error;
        if (!obtain(recipe, one, root + "\\" + recipe.name, b, error)) {
            if (error.empty()) { printf("%-20s no %s maps\n", recipe.name, o.maps.c_str()); continue; }
            fprintf(stderr, "%s: %s\n", recipe.name, error.c_str());
            return 1;
        }
        if (chosen.size() == 1 && !knobsKnown(recipe.name, b)) return 1;
        all.push_back(check(recipe, b, o.maps != "game"));
        if (o.seeds) all.back().name += " s" + std::to_string(s);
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
    if (!o.vary.empty() || o.seeds) return vary(o, chosen, root);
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
        if (chosen.size() == 1 && !knobsKnown(recipe.name, b)) return 1;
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
        for (const Param& p : b.knobs) if (chosen.size() == 1) printf("  knob %s\n", knobLine(p).c_str());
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
