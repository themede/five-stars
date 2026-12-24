#include "tile.h"

namespace {
uint8_t byteOf(float v) {
    return (uint8_t)(saturate(v) * 255.f + .5f);
}
void putRGB(uint8_t* p, Vec3 c) {
    p[0] = byteOf(c.x);
    p[1] = byteOf(c.y);
    p[2] = byteOf(c.z);
}
}

bool bakeTile(const TileRecipe& recipe, int size, int seed, TileMaps& out, std::string& error) {
    error.clear();
    out = {};
    if (!tileSizeValid(size) || !recipe.build || !(recipe.metres > 0) || !std::isfinite(recipe.metres)) {
        error = "invalid tile resolution, physical size or builder";
        return false;
    }

    const Swatch sw = recipe.build(size, seed);
    if (sw.Nx != size || sw.Ny != size || sw.lv.empty() ||
        sw.lv.back().nx != 1 || sw.lv.back().ny != 1 ||
        !(std::fabs(sw.Lx - recipe.metres) < 1e-5f * recipe.metres) ||
        !(std::fabs(sw.Ly - recipe.metres) < 1e-5f * recipe.metres)) {
        error = "expected a finished square swatch at the requested size and scale";
        return false;
    }
    const Swatch::Level& level = sw.lv.front();
    const size_t pixels = (size_t)size * size;
    if (level.c.size() != pixels || level.h.size() != pixels ||
        level.r.size() != pixels || level.ao.size() != pixels) {
        error = "incomplete swatch channels";
        return false;
    }

    out.color = Image(size, size);
    out.normal = Image(size, size);
    out.roughness = Image(size, size, 1);
    out.occlusion = Image(size, size, 1);
    out.lit = Image(size, size);
    const bool metal = level.m.size() == pixels &&
        std::any_of(level.m.begin(), level.m.end(), [](float m) { return m > .002f; });
    if (metal) out.metallic = Image(size, size, 1);
    const float invSpan = .5f / sw.texel();
    const Vec3 light = normalize(Vec3(-.65f, -.55f, .62f));
    std::atomic<bool> invalid{ false };
    forge::parallelFor(size, [&](int y) {
        for (int x = 0; x < size; ++x) {
            const size_t i = (size_t)y * size + x;
            const Vec3 c = level.c[i];
            // The same NormalDX convention as the atlas. The first texel's
            // left neighbour is the last texel of the previous repeat.
            const float nx = (level.h[sw.idx(x-1,y)] - level.h[sw.idx(x+1,y)]) * invSpan;
            const float ny = (level.h[sw.idx(x,y-1)] - level.h[sw.idx(x,y+1)]) * invSpan;
            if (!std::isfinite(nx) || !std::isfinite(ny) || !std::isfinite(c.x) ||
                !std::isfinite(c.y) || !std::isfinite(c.z) || !std::isfinite(level.r[i]) ||
                !std::isfinite(level.ao[i])) {
                invalid = true;
                return;
            }
            const Vec3 n = normalize(Vec3(nx, ny, 1));
            putRGB(out.color.at(x,y), c);
            putRGB(out.normal.at(x,y), n * .5f + Vec3(.5f,.5f,.5f));
            out.roughness.px[i] = byteOf(level.r[i]);
            out.occlusion.px[i] = byteOf(level.ao[i]);
            if (metal) out.metallic.px[i] = byteOf(level.m[i]);
            // Approximate the display transfer on the light term only.
            // Swatch colours are already sRGB.
            const float diffuse = .32f + 1.15f * std::max(0.f, dot(n, light));
            putRGB(out.lit.at(x,y), c * std::sqrt(diffuse * saturate(level.ao[i])));
        }
    });
    if (invalid) {
        out = {};
        error = "non-finite swatch value";
        return false;
    }
    return true;
}

bool TileMaps::write(const std::string& folder) const {
    const std::string prefix = folder + "\\tile_";
    // The game takes a metalness map whenever the folder has one, so a material
    // that no longer uses it must not leave the old file behind.
    if (metallic.w == 0) std::remove((prefix + "Metallic.png").c_str());
    else if (!writePng(prefix + "Metallic.png", metallic)) return false;
    return color.w > 0 && writePng(prefix + "Color.png", color)
        && writePng(prefix + "NormalDX.png", normal)
        && writePng(prefix + "Roughness.png", roughness)
        && writePng(prefix + "AmbientOcclusion.png", occlusion);
}
