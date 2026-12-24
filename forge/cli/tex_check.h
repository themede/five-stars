// tex_check.h - the checks of core/tilecheck.h on a baked material: the lines,
// the pictures that show what they found, and the table over many materials.
#pragma once
#include "../core/tilecheck.h"
#include "tex_pictures.h"
#include "tex_store.h"

namespace tex {

// One picture on one object. It does not repeat beside itself, so repetition
// does not matter; the edges still have to meet.
inline bool isPanel(const std::string& name) {
    for (const char* p : { "window", "storefront", "door", "manhole" }) if (name == p) return true;
    return false;
}

struct Baked { TileMaps maps; double wall = -1, cpu = -1; };
inline double processorTime() {
    FILETIME a, b, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &a, &b, &kernel, &user)) return 0;
    auto s = [](const FILETIME& f) { return (((uint64_t)f.dwHighDateTime << 32) | f.dwLowDateTime) * 1e-7; };
    return s(kernel) + s(user);
}
// A bake with its cost. The picture is lit from the finished maps.
inline bool bake(const TileRecipe& recipe, int size, int seed, Baked& out, std::string& error) {
    const double start = forge::now(), cpu = processorTime();
    if (!bakeTile(recipe, size, seed, out.maps, error)) return false;
    out.wall = forge::now() - start;
    out.cpu = processorTime() - cpu;
    out.maps.lit = litFromMaps(out.maps);
    return true;
}

struct Checked { std::string name; Report report; TileFindings found; };
inline Checked check(const TileRecipe& recipe, const Baked& b, bool againstGame) {
    Checked c;
    c.name = recipe.name;
    TileMaps game;
    TileCheckInfo info;
    info.metres = recipe.metres;
    info.panel = isPanel(c.name);
    info.wall = b.wall;
    info.cpu = b.cpu;
    const std::string dir = againstGame ? gameDir(c.name) : "";
    if (!dir.empty() && readMaps(dir, game)) info.game = &game;
    checkTile(c.report, b.maps, info, &c.found);
    return c;
}

inline std::string lineOf(const CheckLine& l) {
    char head[24];
    snprintf(head, sizeof head, "%-4s %-7s ", Report::levelName(l.level), l.name.c_str());
    return head + l.text;
}
inline std::string countsOf(const Report& r) {
    char b[80];
    snprintf(b, sizeof b, "%d ok, %d warn, %d FAIL", r.count(kOk), r.count(kWarn), r.count(kFail));
    return b;
}
inline void addLines(Sheet& sheet, const Report& r) {
    for (const CheckLine& l : r.lines) {
        while (sheet.noteLevel.size() < sheet.notes.size()) sheet.noteLevel.push_back(-2);
        sheet.notes.push_back(lineOf(l));
        sheet.noteLevel.push_back(l.level == kNA ? -1 : l.level);
    }
}

// The 4x4 repeat with a frame around every spot that has no double inside the
// tile: red where it stands out, yellow where it starts to.
inline Image spotsPicture(const Image& lit, const TileFindings& f, int side) {
    Image out = repeats(lit, 4, side);
    const int n = side / 4;
    for (const TileFindings::Spot& s : f.spots) {
        const uint8_t red[3] = { 255, 60, 40 }, yellow[3] = { 255, 210, 40 };
        const uint8_t* colour = s.strength >= 1.5f ? red : yellow;
        const int half = std::max(5, (int)(s.size * n * .5f) + 4);
        for (int ty = 0; ty < 4; ++ty) for (int tx = 0; tx < 4; ++tx) {
            const int cx = (int)((tx + s.u + .5f) * n), cy = (int)((ty + s.v + .5f) * n);   // repeats() starts half a tile in
            for (int k = -half; k <= half; ++k) for (int thick = 0; thick < 2; ++thick) {
                const int h = half - thick, x[4] = { cx + k, cx + k, cx - h, cx + h }, y[4] = { cy - h, cy + h, cy + k, cy + k };
                for (int e = 0; e < 4; ++e) memcpy(out.at((x[e] % side + side) % side, (y[e] % side + side) % side), colour, 3);
            }
        }
    }
    return out;
}
inline void addPictures(Sheet& sheet, const TileMaps& m, const TileFindings& f, int n) {
    char c[96];
    snprintf(c, sizeof c, "Spots without a double: %d", (int)f.spots.size());
    sheet.add(spotsPicture(m.lit, f, n), c);
    sheet.add(repeats(f.blur, 4, n), "Blotches alone, contrast x6, 4x4");
    sheet.add(resized(f.height, n, n), "Height behind the normal map");
}

// One row per material, one column per check, then every line that is not ok.
inline std::string table(const std::vector<Checked>& all) {
    std::string out;
    char b[64];
    if (all.empty()) return out;
    snprintf(b, sizeof b, "%-16s", "");
    out += b;
    for (const CheckLine& l : all[0].report.lines) { snprintf(b, sizeof b, " %-9s", l.name.c_str()); out += b; }
    int bad = 0, look = 0;
    for (const Checked& c : all) {
        snprintf(b, sizeof b, "\n%-16s", c.name.c_str());
        out += b;
        for (const CheckLine& l : c.report.lines) {
            const char* mark = l.level == kNA ? "-" : Report::levelName(l.level);
            const float number = l.name == "seam" ? c.found.seam : l.name == "repeat" ? c.found.repeat : -1;
            if (number >= 0 && l.level != kNA) snprintf(b, sizeof b, " %-4s %-4.2f", mark, number);
            else snprintf(b, sizeof b, " %-9s", mark);
            out += b;
        }
        bad += c.report.worst() == kFail;
        look += c.report.worst() == kWarn;
    }
    snprintf(b, sizeof b, "\n\n%d materials: %d fail, %d to look at\n", (int)all.size(), bad, look);
    out += b;
    for (const Checked& c : all) {
        if (c.report.worst() < kWarn) continue;
        out += "\n" + c.name + "\n";
        for (const CheckLine& l : c.report.lines) if (l.level >= kWarn) out += "  " + lineOf(l) + "\n";
    }
    return out;
}

} // namespace tex
