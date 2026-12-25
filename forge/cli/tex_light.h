// tex_light.h - the sheets made with the renderer of the game (tex_scene.h).
#pragma once
#include "tex_show.h"
#include "tex_scene.h"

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

} // namespace tex
