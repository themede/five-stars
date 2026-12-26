// tex_options.h - what `forge textures` was asked for, and which materials exist.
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
#include "tex_sample.h"
#include <charconv>

namespace tex {

struct Vary { std::string key; float from = 0, to = 0; };
struct Options {
    std::vector<std::string> names;             // materials and families as typed
    int size = 0, seed = 1;
    int seeds = 0, steps = 5;                   // --seeds N: seeds 1..N; xN: how many values --vary shows
    bool publish = false, pin = false, light = false, check = false, watch = false, grab = false;
    std::string knobs;                          // " -set key=value ..." as setParams reads it
    std::vector<Vary> vary;                     // one knob, or two: columns and rows
    std::string maps;                           // look at these maps instead of baking: game, pin, prev
    std::string base;                           // prev, pin, game; empty: pin if there is one, else prev
    float atU = .5f, atV = .5f;                 // centre of the crop
    bool close = false;                         // --at was given: --vary shows that crop, not the 2x2 repeat
};

struct Family { const char* name; std::vector<TileRecipe> tiles; };
inline std::vector<Family> families() {
    std::vector<Family> f = { { "walls", {} }, { "ground", {} }, { "organic", {} }, { "floors", {} }, { "bricks", {} }, { "stones", {} }, { "walks", {} }, { "timber", {} }, { "metals", {} }, { "works", {} }, { "rooms", {} }, { "goods", {} }, { "street", {} }, { "coats", {} }, { "halls", {} }, { "lofts", {} }, { "outer", {} } };
    materials::addWalls(f[0].tiles);
    materials::addGround(f[1].tiles);
    materials::addOrganic(f[2].tiles);
    materials::addFloors(f[3].tiles);
    materials::addBricks(f[4].tiles);
    materials::addStones(f[5].tiles);
    materials::addWalks(f[6].tiles);
    materials::addTimber(f[7].tiles);
    materials::addMetals(f[8].tiles);
    materials::addWorks(f[9].tiles);
    materials::addRooms(f[10].tiles);
    materials::addGoods(f[11].tiles);
    materials::addStreet(f[12].tiles);
    materials::addCoats(f[13].tiles);
    materials::addHalls(f[14].tiles);
    materials::addLofts(f[15].tiles);
    materials::addOuter(f[16].tiles);
    return f;
}

inline bool wholeNumber(const char* s, int& value) {
    const char* end = s + strlen(s);
    const auto parsed = std::from_chars(s, end, value);
    return parsed.ec == std::errc() && parsed.ptr == end && s != end;
}

inline bool number(const std::string& s, float& value) {
    char* end = nullptr;
    value = strtof(s.c_str(), &end);
    return !s.empty() && end && !*end && std::isfinite(value);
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
        else if (arg == "--watch") o.watch = true;
        else if (arg == "--grab") o.grab = true;
        else if (arg == "--maps") {
            o.maps = next();
            if (o.maps != "now" && o.maps != "prev" && o.maps != "pin" && o.maps != "game") return fail(arg, "now, prev, pin or game");
        }
        else if (arg == "--set") {
            const std::string kv = next();
            const size_t eq = kv.find('=');
            float value;
            if (eq == std::string::npos || eq == 0 || !number(kv.substr(eq + 1), value)) return fail(arg, "knob=number, for example joint=0.004");
            o.knobs += " -set " + kv;
        }
        else if (arg == "--vary") {
            const std::string kv = next();
            const size_t eq = kv.find('='), dots = kv.find("..", eq == std::string::npos ? 0 : eq);
            Vary v;
            if (eq == std::string::npos || eq == 0 || dots == std::string::npos || !number(kv.substr(eq + 1, dots - eq - 1), v.from) || !number(kv.substr(dots + 2), v.to))
                return fail(arg, "knob=from..to, for example joint=.004..0.012");
            v.key = kv.substr(0, eq);
            o.vary.push_back(v);
            if (o.vary.size() > 2) return fail(arg, "one knob or two");
        }
        else if (arg.size() > 1 && arg[0] == 'x' && isdigit((unsigned char)arg[1])) { if (!wholeNumber(arg.c_str() + 1, o.steps) || o.steps < 2 || o.steps > 12) return fail(arg, "from 2 to 12 values"); }
        else if (arg == "--seeds") { if (!wholeNumber(next(), o.seeds) || o.seeds < 2 || o.seeds > 24) return fail(arg, "how many, 2 to 24"); }
        else if (arg == "--size") { if (!wholeNumber(next(), o.size) || !tileSizeValid(o.size)) return fail(arg, "a power of two from 64 to 2048"); }
        else if (arg == "--seed") { if (!wholeNumber(next(), o.seed) || o.seed < 0 || o.seed > 65535) return fail(arg, "an integer from 0 to 65535"); }
        else if (arg == "--base") {
            o.base = next();
            if (o.base != "prev" && o.base != "pin" && o.base != "game") return fail(arg, "prev, pin or game");
        } else if (arg == "--at") {
            char tail = 0;
            if (sscanf_s(next(), "%f,%f%c", &o.atU, &o.atV, &tail, 1) != 2) return fail(arg, "u,v from 0 to 1, for example 0.25,0.7");
            o.close = true;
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
    // What the game gets must come out of the source as it stands.
    if (o.publish && !o.knobs.empty()) { fprintf(stderr, "--export takes no --set: write the value into the material, then export\n"); return false; }
    if (o.watch && (o.names.empty() || o.check || !o.vary.empty() || o.seeds || o.publish || !o.maps.empty())) { fprintf(stderr, "--watch needs a name and takes --set, --size, --seed and --at\n"); return false; }
    if (!o.maps.empty() && (!o.knobs.empty() || !o.vary.empty() || o.publish)) { fprintf(stderr, "--maps looks at finished files: no --set, --vary or --export\n"); return false; }
    return true;
}

// Materials for the typed names, in the baker's order. False: a name is unknown.
inline bool choose(const Options& o, std::vector<TileRecipe>& out) {
    const auto groups = families();
    const std::vector<TileRecipe> all = materialRecipes();
    std::vector<bool> take(all.size(), o.names.empty());
    for (const std::string& n : o.names) {
        bool known = n == "all" || n == "sample";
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
    for (const std::string& n : o.names) if (n == "sample") { out.push_back(sampleRecipe()); break; }
    return true;
}

} // namespace tex
