// tex_vary.h - the same material several times on one sheet: a knob stepped from
// one value to another, two knobs as columns and rows, or one seed after another.
//
//   forge textures sample --vary joint=.004..0.012 x5
//   forge textures sample --vary joint=.004..0.012 --vary worn=0..1 x4
//   forge textures sample --vary joint=.004..0.012 --at .5,.5    each cut out at true pixel size
//   forge textures brick --seeds 6
//   forge textures sample --vary joint=.004..0.012 --seeds 3     rows are seeds
//
// vary.png (or seeds.png) in the material's folder; with --light also
// vary_light.png, the same in the game's day.
#pragma once
#include "tex_show.h"
#include "tex_scene.h"

namespace tex {

struct Variant { int seed; std::string knobs; std::vector<std::string> keys; };

inline std::vector<Variant> variants(const Options& o, int& cols) {
    auto steps = [&](size_t which) {
        std::vector<float> v;
        for (int i = 0; which < o.vary.size() && i < o.steps; ++i) v.push_back(lerpf(o.vary[which].from, o.vary[which].to, i / (float)(o.steps - 1)));
        return v;
    };
    auto set = [](const Vary& v, float value) { char b[96]; snprintf(b, sizeof b, " -set %s=%g", v.key.c_str(), value); return std::string(b); };
    std::vector<Variant> rows, all;
    for (int s = 1; s <= std::max(1, o.seeds); ++s) {
        const int seed = o.seeds ? s : o.seed;
        if (o.vary.size() < 2) rows.push_back({ seed, o.knobs, {} });
        else for (float value : steps(1)) rows.push_back({ seed, o.knobs + set(o.vary[1], value), { o.vary[1].key } });
    }
    if (o.vary.empty()) { cols = std::min(4, (int)rows.size()); return rows; }
    for (const Variant& r : rows) for (float value : steps(0)) {
        Variant v = r;
        v.knobs += set(o.vary[0], value);
        v.keys.insert(v.keys.begin(), o.vary[0].key);
        all.push_back(v);
    }
    cols = o.steps;
    return all;
}

inline int vary(const Options& o, const std::vector<TileRecipe>& chosen, const std::string& root) {
    int cols = 1;
    const std::vector<Variant> all = variants(o, cols);
    Scene scene;
    for (const TileRecipe& recipe : chosen) {
        const std::string dir = root + "\\" + recipe.name;
        mkdirs(dir);
        Sheet sheet, day;
        sheet.cols = day.cols = cols;
        sheet.tileW = sheet.tileH = std::max(320, std::min(512, 2000 / cols));
        day.tileW = sheet.tileW; day.tileH = day.tileW * 500 / 760;
        printf("%s\n", recipe.name);
        std::vector<Param> knobs;
        for (const Variant& v : all) {
            Baked b;
            std::string error;
            if (!bake(recipe, o.size ? o.size : recipe.size, v.seed, v.knobs, b, error)) { fprintf(stderr, "%s: %s\n", recipe.name, error.c_str()); return 1; }
            if (!knobsKnown(recipe.name, b)) return 1;
            // The value it really got: whole numbers are rounded, limits hold.
            std::string label;
            for (const std::string& k : v.keys) for (const Param& p : b.knobs) if (p.key == shortKey(recipe.name, k)) {
                char t[64];
                snprintf(t, sizeof t, "%s%s=%.4g", label.empty() ? "" : " ", p.key.c_str(), p.value);
                label += t;
            }
            if (o.seeds) label += (label.empty() ? "seed " : " s") + std::to_string(v.seed);
            const Checked c = check(recipe, b, true);
            const TileMaps seen = shown(b.maps, recipe.name);
            const int worst = c.report.worst();
            std::string bad;
            for (const CheckLine& l : c.report.lines) if (l.level >= kWarn) bad += (bad.empty() ? "" : ", ") + std::string(l.level == kFail ? "FAIL " : "") + l.name;
            const bool turn = stands(recipe.name);
            const Image view = o.close ? crop(seen.lit, turn ? 1 - o.atU : o.atU, turn ? 1 - o.atV : o.atV, sheet.tileW, sheet.tileW) : repeats(seen.lit, isPanel(recipe.name) ? 1 : 2, sheet.tileW);
            sheet.add(view, label + (worst == kFail ? "  FAIL" : worst == kWarn ? "  warn" : ""));
            char line[256];
            snprintf(line, sizeof line, "%-24s repeat %.2f  colour %3.0f %3.0f %3.0f  roughness %.2f  %s", label.c_str(), c.found.repeat, meanColour(b.maps.color).x, meanColour(b.maps.color).y, meanColour(b.maps.color).z,
                     meanOf(b.maps.roughness), bad.c_str());
            printf("  %s\n", line);
            fflush(stdout);
            sheet.notes.push_back(line);
            sheet.noteLevel.push_back(std::max((int)kOk, worst));
            knobs = b.knobs;
            if (!o.light) continue;
            mkdirs(root + "\\_scratch");
            Image im;
            if (!b.maps.write(root + "\\_scratch") || !scene.open(error) || !scene.load(root + "\\_scratch", recipe.metres, error) || !scene.shot(sceneShots()[0], im)) {
                fprintf(stderr, "light: %s\n", error.c_str());
                return 1;
            }
            day.add(im, label);
        }
        const std::string file = dir + (o.vary.empty() ? "\\seeds" : "\\vary");
        if (!writePng(file + ".png", sheet.compose()) || (o.light && !writePng(file + "_light.png", day.compose()))) return 1;
        if (!o.vary.empty()) for (const Param& p : knobs) printf("  knob %s\n", knobLine(p).c_str());
        printf("  sheet: %s%s\n", shortPath(file + ".png").c_str(), o.light ? "   (and _light.png)" : "");
    }
    return 0;
}

} // namespace tex
