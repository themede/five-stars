// textures.h - `forge textures`: bake tileable materials and look at them.
// Included once by forge.cpp, after its file helpers (ROOT, outDir, mkdirs).
//
//   forge textures                     every material on one sheet
//   forge textures brick,oak           those, each with its own folder of pictures
//   forge textures walls               a family: walls, ground, organic, floors
//
// Pictures of <name> go to build\forge\look\textures\<name>\, the sheet of a
// run over several materials to build\forge\look\textures\sheet.png.
//
//   tex_options.h   the command line and the list of materials
//   tex_check.h     a bake, its checks, the table
//   tex_show.h      the sheets of one material, was / now
//   tex_store.h     kept bakes and the game's maps
//   tex_light.h     the sheets in the game light
//   tex_scene.h     the game's renderer on a wall, a ground, a ball and a column
//   tex_watch.h     the window that follows the source; tex_bake.h is the program it rebuilds
//   tex_vary.h      one knob or seed after another on one sheet
//   tex_sample.h    a material to copy from
#pragma once
#include "tex_show.h"
#include "tex_light.h"
#include "tex_vary.h"
#include "tex_watch.h"

namespace tex {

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
        if (o.publish) {
            const std::string to = ROOT + "\\assets\\materials\\" + recipe.name;
            mkdirs(to);
            if (!maps.write(to)) {
                fprintf(stderr, "could not write maps to %s\n", to.c_str());
                return 1;
            }
        }
        const std::string caption = captionOf(recipe, maps);
        char cost[32];
        snprintf(cost, sizeof cost, "%.2fs", b.wall);
        printf("%-40s  seed %d  %s%s\n", caption.c_str(), o.seed, o.maps.empty() ? cost : (o.maps + " maps").c_str(), o.publish ? "  exported" : "");
        std::vector<Image> lit;
        Study s;
        auto onSheets = [&](const TileMaps& seen) { sheet.add(repeats(seen.lit, 2, sheet.tileW), caption); four.add(repeats(seen.lit, 4, four.tileW), caption); };
        if (!each) {
            onSheets(shown(maps, recipe.name));
            if (o.light && !quickLight(scene, root + "\\_scratch", maps, recipe.metres, lit)) return 1;
            if (o.light) { day.add(lit[0], recipe.name); distant.add(lit[4], recipe.name); }
            continue;
        }
        if (!study(recipe, b, o, dir, s)) return 1;
        onSheets(s.seen);
        for (const CheckLine& l : s.checked.report.lines) if (chosen.size() == 1 || l.level >= kWarn) printf("  %s\n", lineOf(l).c_str());
        for (const Param& p : b.knobs) if (chosen.size() == 1) printf("  knob %s\n", knobLine(p).c_str());
        for (const std::string& l : s.kept.lines) printf("  %s\n", l.c_str());
        if (o.light && !lightSheets(scene, dir, s.kept, recipe.metres, caption, lit)) return 1;
        if (o.light) { day.add(lit[0], recipe.name); distant.add(lit[4], recipe.name); }
        printf("  checks: %s   sheet: %s\n", countsOf(s.checked.report).c_str(), shortPath(dir + "\\sheet.png").c_str());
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
    return o.watch ? tex::watch(o, argc, argv) : tex::look(o);
}
