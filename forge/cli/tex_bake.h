// tex_bake.h - the program `forge textures --watch` rebuilds on every save: the
// materials and nothing else, so it is compiled and linked in a few seconds.
//
//   bake.exe <folder> <the names and options of `forge textures`>
//
// Maps go to <folder>\<name>\, and <folder>\list.txt says what was baked: for
// every material a line `tile`, then a line `knob` for each knob.
#pragma once
#include "tex_options.h"
#include "tex_baked.h"

int main(int argc, char** argv) {
    tex::Options o;
    std::vector<TileRecipe> chosen;
    if (argc < 3 || !tex::parse(argc, argv, o) || !tex::choose(o, chosen)) return 1;
    const std::string dir = argv[1];
    std::string list;
    char line[320];
    for (const TileRecipe& recipe : chosen) {
        tex::Baked b;
        std::string error;
        if (!tex::bake(recipe, o.size ? o.size : recipe.size, o.seed, o.knobs, b, error)) { fprintf(stderr, "error: %s: %s\n", recipe.name, error.c_str()); return 1; }
        if (chosen.size() == 1 && !tex::knobsKnown(recipe.name, b)) return 1;
        const std::string to = dir + "\\" + recipe.name;
        CreateDirectoryA(to.c_str(), nullptr);
        if (!b.maps.write(to)) { fprintf(stderr, "error: could not write %s\n", to.c_str()); return 1; }
        snprintf(line, sizeof line, "tile %s %.6g %d %.4f %.4f\n", recipe.name, recipe.metres, recipe.size, b.wall, b.cpu);
        list += line;
        for (const Param& p : b.knobs) {
            snprintf(line, sizeof line, "knob %s %g %g %g %d %s\n", p.key.c_str(), p.value, p.lo, p.hi, (int)p.set, p.label.c_str());
            list += line;
        }
    }
    FILE* f = nullptr;
    if (fopen_s(&f, (dir + "\\list.txt").c_str(), "wb") || !f) return 1;
    fwrite(list.data(), 1, list.size(), f);
    return fclose(f) ? 1 : 0;
}
