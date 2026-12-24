#include "tile.h"
#include "texops.h"

namespace {
uint8_t byteOf(float v) {
    return (uint8_t)(saturate(v) * 255.f + .5f);
}
void putRGB(uint8_t* p, Vec3 c) {
    p[0] = byteOf(c.x);
    p[1] = byteOf(c.y);
    p[2] = byteOf(c.z);
}

// Blue noise: 64 x 64 thresholds, each value 0..1 used once, neighbours as
// unlike as possible. Rounding by it instead of by one half spreads the error
// of 8 bits into grain finer than the eye and the mips can hold, where plain
// rounding cuts a slow gradient into steps.
struct Dither {
    static const int N = 64;
    float v[N*N];
    Dither() {
        std::vector<int> order(N*N);
        tex::Map m(N, (float)N);
        for (int i = 0; i < N*N; ++i) { m[i] = hf(i % N, i / N, 20011); order[i] = i; }
        for (int pass = 0; pass < 24; ++pass) {
            const tex::Map low = tex::blur(m, 1.6f);       // take the low frequencies out, then rank
            std::sort(order.begin(), order.end(), [&](int a, int b) {
                const float x = m[a] - low[a], y = m[b] - low[b];
                return x != y ? x < y : a < b;
            });
            for (int i = 0; i < N*N; ++i) m[order[i]] = (i + .5f) / (N*N);
        }
        std::copy(m.v.begin(), m.v.end(), v);
    }
    // A different place of the same pattern for every channel.
    float at(int x, int y, int channel) const {
        return v[((y + channel*23) & (N-1))*N + ((x + channel*41) & (N-1))];
    }
};
// A value that fits 8 bits exactly comes out as it is.
uint8_t spread(float v, float threshold) {
    return (uint8_t)std::min(255.f, std::floor(saturate(v)*255.f + .002f + .996f*threshold));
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
    if (std::any_of(level.h.begin(), level.h.end(), [](float h) { return !std::isfinite(h); })) {
        error = "non-finite swatch value";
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
    // finish() makes a quick occlusion for the paint to read; the map itself
    // comes from a finer search over the same reach.
    const tex::Map sky = sw.reach > 0 ? tex::occlusion(tex::height(sw), sw.reach) : tex::Map();
    const float* ao = sky.n ? sky.v.data() : level.ao.data();
    static const Dither dither;
    const float inv = 1.f / (12.f * sw.texel());
    const Vec3 light = normalize(Vec3(-.65f, -.55f, .62f));
    std::atomic<bool> invalid{ false };
    forge::parallelFor(size, [&](int y) {
        const float* H = level.h.data();
        const int m = size - 1;
        const float* row = H + (size_t)y*size;
        const float *up = H + (size_t)((y-1)&m)*size, *up2 = H + (size_t)((y-2)&m)*size;
        const float *dn = H + (size_t)((y+1)&m)*size, *dn2 = H + (size_t)((y+2)&m)*size;
        for (int x = 0; x < size; ++x) {
            const size_t i = (size_t)y * size + x;
            const Vec3 c = level.c[i];
            // The same NormalDX convention as the atlas. Five texels across
            // instead of three: relief two to four texels wide keeps its full
            // slope. The first texel's left neighbour is the last of the row.
            const float nx = (8*(row[(x-1)&m] - row[(x+1)&m]) - (row[(x-2)&m] - row[(x+2)&m])) * inv;
            const float ny = (8*(up[x] - dn[x]) - (up2[x] - dn2[x])) * inv;
            if (!std::isfinite(nx) || !std::isfinite(ny) || !std::isfinite(c.x) ||
                !std::isfinite(c.y) || !std::isfinite(c.z) || !std::isfinite(level.r[i]) ||
                !std::isfinite(ao[i])) {
                invalid = true;
                return;
            }
            const Vec3 n = normalize(Vec3(nx, ny, 1));
            const Vec3 e = n * .5f + Vec3(.5f,.5f,.5f);
            uint8_t* p = out.color.at(x,y);
            p[0] = spread(c.x, dither.at(x,y,0));
            p[1] = spread(c.y, dither.at(x,y,1));
            p[2] = spread(c.z, dither.at(x,y,2));
            // Polished things (glass) mirror every step of the normal, so there
            // the steps must not be stirred; a true flat is left alone as well.
            uint8_t* q = out.normal.at(x,y);
            if (level.r[i] > .25f && (nx != 0 || ny != 0)) {
                q[0] = spread(e.x, dither.at(x,y,3));
                q[1] = spread(e.y, dither.at(x,y,4));
                q[2] = byteOf(e.z);
            } else putRGB(q, e);
            out.roughness.px[i] = spread(level.r[i], dither.at(x,y,5));
            out.occlusion.px[i] = spread(ao[i], dither.at(x,y,6));
            if (metal) out.metallic.px[i] = byteOf(level.m[i]);
            // Approximate the display transfer on the light term only.
            // Swatch colours are already sRGB.
            const float diffuse = .32f + 1.15f * std::max(0.f, dot(n, light));
            putRGB(out.lit.at(x,y), c * std::sqrt(diffuse * saturate(ao[i])));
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
