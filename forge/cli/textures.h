// textures.h - `forge textures`: bake tileable materials and look at them.
// Included once by forge.cpp, after its file helpers (ROOT, outDir, mkdirs).
#pragma once
#include "../lib/materials.h"
#include <charconv>

// Place both wrap boundaries across the centre of the preview, where a
// mismatch between the edges is easy to see. Filter once before repeating.
static Image repeatPreview(const Image& src, int side) {
    Image tile = resized(src, side / 2, side / 2);
    Image out(side, side);
    for (int y : {0, tile.h}) for (int x : {0, tile.w}) blit(out, tile, x, y);
    return out;
}

static int cmdTextures(int argc, char** argv) {
    std::string name;
    bool publish = false;
    int size = 0, seed = 1;
    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--export") publish = true;
        else if (arg == "--seed" || arg == "--size") {
            const char* s = ++i < argc ? argv[i] : "";
            const char* end = s + strlen(s);
            int value = 0;
            const auto parsed = std::from_chars(s, end, value);
            const bool isSize = arg == "--size";
            if (parsed.ec != std::errc() || parsed.ptr != end ||
                (isSize ? !tileSizeValid(value) : (value < 0 || value > 65535))) {
                fprintf(stderr, "%s needs %s\n", arg.c_str(),
                        isSize ? "a power of two from 64 to 2048" : "an integer from 0 to 65535");
                return 1;
            }
            if (isSize) size = value;
            else seed = value;
        } else if (name.empty() && !arg.empty() && arg[0] != '-') name = arg;
        else {
            fprintf(stderr, "unexpected argument '%s'\n", arg.c_str());
            return 1;
        }
    }
    const auto all = materialRecipes();
    Sheet sheet;
    sheet.cols = name.empty() ? 4 : 3;
    sheet.tileW = sheet.tileH = 512;
    for (const TileRecipe& recipe : all) {
        if (!name.empty() && name != recipe.name) continue;
        const int n = size ? size : recipe.size;
        const double start = forge::now();
        TileMaps maps;
        std::string error;
        if (!bakeTile(recipe, n, seed, maps, error)) {
            fprintf(stderr, "%s: %s\n", recipe.name, error.c_str());
            return 1;
        }
        if (publish) {
            const std::string dir = ROOT + "\\assets\\materials\\" + recipe.name;
            mkdirs(dir);
            if (!maps.write(dir)) {
                fprintf(stderr, "could not write maps to %s\n", dir.c_str());
                return 1;
            }
        }
        char caption[128];
        snprintf(caption, sizeof caption, "%s  %.4g m  %d px", recipe.name, recipe.metres, n);
        printf("%-40s  seed %d  %.2fs%s\n", caption, seed, forge::now() - start, publish ? "  exported" : "");
        if (name.empty()) {
            sheet.add(repeatPreview(maps.lit, sheet.tileW), caption);
        } else {
            sheet.add(resized(maps.lit, sheet.tileW, sheet.tileH), caption);
            sheet.add(repeatPreview(maps.lit, sheet.tileW), "Repeat 2x2");
            sheet.add(resized(maps.color, sheet.tileW, sheet.tileH), "Color");
            sheet.add(resized(maps.normal, sheet.tileW, sheet.tileH), "NormalDX");
            sheet.add(resized(maps.roughness, sheet.tileW, sheet.tileH), "Roughness");
            sheet.add(resized(maps.occlusion, sheet.tileW, sheet.tileH), "Ambient occlusion");
        }
    }
    if (sheet.tiles.empty()) {
        fprintf(stderr, "no texture '%s'. Available:", name.c_str());
        for (const TileRecipe& recipe : all) fprintf(stderr, " %s", recipe.name);
        fprintf(stderr, "\n");
        return 1;
    }
    sheet.notes.push_back("Seed " + std::to_string(seed) + (name.empty() ? "   /   2x2 repeats" : ""));
    const std::string path = outDir("textures") + "\\sheet.png";
    if (!writePng(path, sheet.compose())) return 1;
    printf("sheet: %s\n", shortPath(path).c_str());
    return 0;
}

