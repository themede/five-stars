// tex_show.h - the sheets of one material: how it is turned for the eye, the
// sheet itself, was / now / difference, and the folders of kept bakes.
#pragma once
#include "tex_options.h"
#include "tex_pictures.h"
#include "tex_store.h"
#include "tex_check.h"

namespace tex {

// What stands in the game (walls, trunks) has v running up and u to the left:
// the image hangs there turned by half a turn, its first row at the foot. So
// that water runs down in the pictures too, maps are turned before they are
// drawn. The files keep the game's order.
inline bool stands(const std::string& name) {
    static const std::vector<TileRecipe> walls = [] { std::vector<TileRecipe> w; materials::addWalls(w); return w; }();
    for (const TileRecipe& t : walls) if (name == t.name) return true;
    if (name == "sample") return true;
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

// Everything about one bake that needs no renderer: kept, compared, checked and
// drawn into the material's folder.
struct Study { Checked checked; Kept kept; TileMaps seen; std::string caption; };
inline std::string captionOf(const TileRecipe& recipe, const TileMaps& m) {
    char b[128];
    snprintf(b, sizeof b, "%s  %.4g m  %d px", recipe.name, recipe.metres, m.color.w);
    return b;
}
inline bool study(const TileRecipe& recipe, const Baked& b, const Options& o, const std::string& dir, Study& s) {
    const std::string name = recipe.name;
    s.seen = shown(b.maps, name);
    s.caption = captionOf(recipe, b.maps);
    Options at = o;                 // the crop is asked for in the coordinates of the files
    if (stands(name)) { at.atU = 1 - o.atU; at.atV = 1 - o.atV; }
    mkdirs(dir);
    if (o.maps.empty()) s.kept = keepAndCompare(dir, b.maps, s.seen, name, at);
    else s.kept.now = o.maps == "game" ? gameDir(name) : slotDir(dir, o.maps.c_str(), o.seed);
    s.checked = check(recipe, b, o.maps != "game");
    std::string numbers = s.caption + "\n";
    for (const CheckLine& l : s.checked.report.lines) numbers += lineOf(l) + "\n";
    for (const Param& p : b.knobs) numbers += "knob " + knobLine(p) + "\n";
    return writePng(dir + "\\sheet.png", tileSheet(s.seen, at, s.caption, s.checked)) &&
           writePng(dir + "\\crop.png", crop(s.seen.lit, at.atU, at.atV, 1024, 1024)) &&
           writePng(dir + "\\repeat.png", repeats(s.seen.lit, 4, 1536)) &&
           writeText(dir + "\\numbers.txt", numbers);
}

} // namespace tex
