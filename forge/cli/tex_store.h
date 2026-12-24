// tex_store.h - the bakes `forge textures` keeps to compare with.
//
// build\forge\look\textures\<name>\
//   now\   maps of the last bake
//   prev\  maps of the bake before it that looked different
//   pin\   maps kept with --pin, the fixed reference of a round of work
// Seed 1 has these names; other seeds add _s<seed>, so every seed is compared
// with itself. The maps are ordinary PNG files with the game's names.
#pragma once
#include "../core/tile.h"
#include "../../src/render/Png.h"

namespace tex {

inline bool readMap(const std::string& path, int channels, Image& out) {
    PngImage png;
    std::string error;
    if (!exists(path) || !loadPng(path, png, error)) return false;
    out = Image(png.width, png.height, channels);
    for (size_t i = 0, n = (size_t)out.w * out.h; i < n; ++i)
        for (int c = 0; c < channels; ++c) out.px[i * channels + c] = png.rgba[i * 4 + c];
    return true;
}

// The picture of a tile lit from the upper left, made from the finished maps,
// so an old bake read from disk and a new one are drawn the same way.
inline Image litFromMaps(const TileMaps& m) {
    Image out(m.color.w, m.color.h);
    const Vec3 light = normalize(Vec3(-.65f, -.55f, .62f));
    forge::parallelFor(out.h, [&](int y) {
        for (int x = 0; x < out.w; ++x) {
            const uint8_t *c = m.color.at(x, y), *n = m.normal.at(x, y);
            const Vec3 nn = Vec3(n[0], n[1], n[2]) * (2.f / 255) - Vec3(1, 1, 1);
            const float ao = m.occlusion.at(x, y)[0] / 255.f;
            const float k = std::sqrt((.32f + 1.15f * std::max(0.f, dot(nn, light))) * ao);
            for (int i = 0; i < 3; ++i) out.at(x, y)[i] = (uint8_t)std::min(255.f, c[i] * k + .5f);
        }
    });
    return out;
}

inline bool readMaps(const std::string& dir, TileMaps& out) {
    out = {};
    Image* target[4] = { &out.color, &out.normal, &out.roughness, &out.occlusion };
    const char* file[4] = { "Color", "NormalDX", "Roughness", "AmbientOcclusion" };
    std::atomic<bool> ok{ true };
    forge::parallelFor(4, [&](int i) {
        if (!readMap(dir + "\\tile_" + file[i] + ".png", i < 2 ? 3 : 1, *target[i])) ok = false;
    });
    if (!ok || out.normal.px.size() != out.color.px.size() || out.roughness.w != out.color.w || out.occlusion.w != out.color.w) { out = {}; return false; }
    out.lit = litFromMaps(out);
    return true;
}

inline bool sameMaps(const TileMaps& a, const TileMaps& b) {
    return a.color.px == b.color.px && a.normal.px == b.normal.px && a.roughness.px == b.roughness.px && a.occlusion.px == b.occlusion.px;
}

inline std::string slotDir(const std::string& dir, const char* slot, int seed) {
    return dir + "\\" + slot + (seed == 1 ? "" : "_s" + std::to_string(seed));
}

// The maps the game has now. A git worktree has no assets\materials of its own,
// so the main checkout, named in the worktree's .git file, is read instead.
inline std::string gameDir(const std::string& name) {
    const std::string here = ROOT + "\\assets\\materials\\" + name;
    if (exists(here + "\\tile_Color.png")) return here;
    std::string link = readText(ROOT + "\\.git");
    const size_t at = link.find("gitdir: "), end = link.find("/.git/");
    if (at == std::string::npos || end == std::string::npos || end < at + 8) return "";
    std::string main = link.substr(at + 8, end - at - 8);
    for (char& c : main) if (c == '/') c = '\\';
    main += "\\assets\\materials\\" + name;
    return exists(main + "\\tile_Color.png") ? main : "";
}

} // namespace tex
