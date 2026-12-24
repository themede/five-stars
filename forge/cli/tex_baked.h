// tex_baked.h - one bake: the maps, what it cost and the knobs it asked for.
// Used by forge.exe and by the small baker of --watch, so it needs neither the
// file helpers of forge.cpp nor the renderer.
#pragma once
#include "../core/param.h"
#include "../core/tile.h"
#include <windows.h>

namespace tex {

struct Baked {
    TileMaps maps;
    double wall = -1, cpu = -1;
    std::vector<Param> knobs;               // what the material asked for, with the values it got
    std::vector<std::string> unused;        // --set keys it never asked for
};
inline double processorTime() {
    FILETIME a, b, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &a, &b, &kernel, &user)) return 0;
    auto s = [](const FILETIME& f) { return (((uint64_t)f.dwHighDateTime << 32) | f.dwLowDateTime) * 1e-7; };
    return s(kernel) + s(user);
}
// A bake with its cost. `knobs` is " -set key=value ..."; every material starts
// from its own defaults.
inline bool bake(const TileRecipe& recipe, int size, int seed, const std::string& knobs, Baked& out, std::string& error) {
    resetParams();
    setParams(knobs);
    const double start = forge::now(), cpu = processorTime();
    if (!bakeTile(recipe, size, seed, out.maps, error)) return false;
    out.wall = forge::now() - start;
    out.cpu = processorTime() - cpu;
    out.knobs = params();
    out.unused = unusedParams();

    return true;
}

// "joint 0.006 (0.002 .. 0.02) joint width, m"
inline std::string knobLine(const Param& p) {
    char b[200];
    snprintf(b, sizeof b, "%-10s %g%s  (%g .. %g)  %s", p.key.c_str(), p.value, p.set ? " set" : "", p.lo, p.hi, p.label == p.key ? "" : p.label.c_str());
    return b;
}
// False when a key is not a knob of this material: says so and names the ones it has.
inline bool knobsKnown(const char* material, const Baked& b) {
    if (b.unused.empty()) return true;
    std::string keys, has;
    for (const std::string& k : b.unused) keys += " " + k;
    for (const Param& p : b.knobs) has += " " + p.key;
    fprintf(stderr, "%s has no knob%s. %s%s\n", material, keys.c_str(), has.empty() ? "It has none; forge/cli/tex_sample.h shows how to add one" : "It has:", has.c_str());
    return false;
}

} // namespace tex
