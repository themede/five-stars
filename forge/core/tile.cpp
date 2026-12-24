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
// Fall of the height across a texel, per metre, from the five heights along a
// row or a column (h2 is the texel itself).
//
// On a gentle surface all five count: relief two to four texels wide keeps its
// full slope. A cliff is another matter: the edge of a leaf or a stone is one
// texel wide, its face cannot be seen from above, and a difference taken across
// it would draw a black line on one side and a white one on the other. There
// each texel keeps the slope of the side it belongs to. A bevel two or more
// texels wide is steep on both sides, so it stays.
float fall(float h0, float h1, float h2, float h3, float h4, float inv) {
    const float a = (h1 - h2)*inv, b = (h2 - h3)*inv, o = (h0 - h1)*inv, q = (h3 - h4)*inv;
    const float A = std::fabs(a), B = std::fabs(b), top = std::max(A, B), all = std::max(top, std::max(std::fabs(o), std::fabs(q)));
    const float wide = (7*(a + b) - (o + q)) * (1/12.f);
    if (all < .6f) return wide;
    const float low = a*b <= 0 ? 0 : (A < B ? a : b);
    const float cliff = sst(.9f, 1.8f, top) * sst(.5f, .9f, 1 - std::min(A, B)/std::max(top, 1e-6f));
    return lerp(wide, lerp(.5f*(a + b), low, cliff), sst(.6f, 1.2f, all));
}
struct Slopes { std::vector<float> x, y; };
Slopes slopesOf(const std::vector<float>& h, int size, float texel) {
    Slopes s;
    s.x.resize(h.size());
    s.y.resize(h.size());
    const int m = size - 1;
    const float inv = 1.f / texel;
    auto row = [&](int y) { return h.data() + (size_t)(y & m)*size; };
    forge::parallelFor(size, [&](int y) {
        const float *h0 = row(y-2), *h1 = row(y-1), *h2 = row(y), *h3 = row(y+1), *h4 = row(y+2);
        for (int x = 0; x < size; ++x) {
            s.x[(size_t)y*size + x] = fall(h2[(x-2)&m], h2[(x-1)&m], h2[x], h2[(x+1)&m], h2[(x+2)&m], inv);
            s.y[(size_t)y*size + x] = fall(h0[x], h1[x], h2[x], h3[x], h4[x], inv);
        }
    });
    // What is still about 60 degrees or steeper lies on the face of a cliff that
    // crosses the grid at an angle. It takes the slope of the calm texel nearby
    // that is closest in height. A real bevel (a slat, a groove) is as steep one
    // step further up or down, and stays.
    const float steep = 1.3f*1.3f;
    const Slopes was = s;
    auto calm = [&](size_t i) { return was.x[i]*was.x[i] + was.y[i]*was.y[i] < steep; };
    forge::parallelFor(size, [&](int y) {
        for (int x = 0; x < size; ++x) {
            const size_t i = (size_t)y*size + x;
            if (calm(i)) continue;
            size_t from = i;
            for (int r = 1; r <= 2 && from == i; ++r) {
                float best = 1e9f;
                for (int b = -r; b <= r; ++b) for (int a = -r; a <= r; ++a) {
                    const size_t j = (size_t)((y+b)&m)*size + ((x+a)&m);
                    if (!calm(j)) continue;
                    const float d = std::fabs(h[j] - h[i]) + .3f*texel*(a*a + b*b);
                    if (d < best) { best = d; from = j; }
                }
            }
            const float gx = was.x[i], gy = was.y[i], g = std::sqrt(gx*gx + gy*gy);
            const int dx = (int)std::lround(gx/g), dy = (int)std::lround(gy/g);
            const size_t up = (size_t)((y+dy)&m)*size + ((x+dx)&m), down = (size_t)((y-dy)&m)*size + ((x-dx)&m);
            const float bevel = std::max(gx*was.x[up] + gy*was.y[up], gx*was.x[down] + gy*was.y[down]) / (g*g);
            const float k = sst(1.3f, 1.9f, g) * sst(.8f, .4f, bevel);
            s.x[i] = lerp(was.x[i], was.x[from], k);
            s.y[i] = lerp(was.y[i], was.y[from], k);
        }
    });
    return s;
}
// Whether a channel stays within one step of 8 bits over the whole tile. It is
// meant to be plain then, and stirring it would draw a grain nobody painted.
template<class Get> bool plain(size_t n, Get get) {
    float lo = get(0), hi = lo;
    for (size_t i = 1; i < n; ++i) { const float v = get(i); lo = std::min(lo, v); hi = std::max(hi, v); }
    return hi - lo < 1/255.f;
}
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
    bool still[5] = {};
    forge::parallelFor(5, [&](int k) {
        const Vec3* c = level.c.data();
        still[k] = k == 3 ? plain(pixels, [&](size_t i) { return level.r[i]; })
                 : k == 4 ? plain(pixels, [&](size_t i) { return ao[i]; })
                 : plain(pixels, [&](size_t i) { return k == 0 ? c[i].x : k == 1 ? c[i].y : c[i].z; });
    });
    const float peak = recipe.depth > 0 ? *std::max_element(level.h.begin(), level.h.end()) : 0;
    if (recipe.depth > 0) out.height = Image(size, size, 1);
    const Slopes slope = slopesOf(level.h, size, sw.texel());
    const Vec3 light = normalize(Vec3(-.65f, -.55f, .62f));
    std::atomic<bool> invalid{ false };
    forge::parallelFor(size, [&](int y) {

        for (int x = 0; x < size; ++x) {
            const size_t i = (size_t)y * size + x;
            const Vec3 c = level.c[i];
            // The same NormalDX convention as the atlas.
            const float nx = slope.x[i], ny = slope.y[i];
            if (!std::isfinite(nx) || !std::isfinite(ny) || !std::isfinite(c.x) ||
                !std::isfinite(c.y) || !std::isfinite(c.z) || !std::isfinite(level.r[i]) ||
                !std::isfinite(ao[i])) {
                invalid = true;
                return;
            }
            const Vec3 n = normalize(Vec3(nx, ny, 1));
            const Vec3 e = n * .5f + Vec3(.5f,.5f,.5f);
            uint8_t* p = out.color.at(x,y);
            p[0] = still[0] ? byteOf(c.x) : spread(c.x, dither.at(x,y,0));
            p[1] = still[1] ? byteOf(c.y) : spread(c.y, dither.at(x,y,1));
            p[2] = still[2] ? byteOf(c.z) : spread(c.z, dither.at(x,y,2));
            // Polished things (glass) mirror every step of the normal, so there
            // the steps must not be stirred; a true flat is left alone as well.
            uint8_t* q = out.normal.at(x,y);
            if (level.r[i] > .25f && (nx != 0 || ny != 0)) {
                q[0] = spread(e.x, dither.at(x,y,3));
                q[1] = spread(e.y, dither.at(x,y,4));
                q[2] = byteOf(e.z);
            } else putRGB(q, e);
            out.roughness.px[i] = still[3] ? byteOf(level.r[i]) : spread(level.r[i], dither.at(x,y,5));
            out.occlusion.px[i] = still[4] ? byteOf(ao[i]) : spread(ao[i], dither.at(x,y,6));
            if (metal) out.metallic.px[i] = byteOf(level.m[i]);
            if (recipe.depth > 0) out.height.px[i] = spread(1 - (peak - level.h[i])/recipe.depth, dither.at(x,y,7));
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
    // that no longer uses it must not leave the old file behind. The name of the
    // height map matches none of the game's keys (findSurfaceMaps).
    if (metallic.w == 0) std::remove((prefix + "Metallic.png").c_str());
    else if (!writePng(prefix + "Metallic.png", metallic)) return false;
    if (height.w == 0) std::remove((prefix + "Height.png").c_str());
    else if (!writePng(prefix + "Height.png", height)) return false;
    return color.w > 0 && writePng(prefix + "Color.png", color)
        && writePng(prefix + "NormalDX.png", normal)
        && writePng(prefix + "Roughness.png", roughness)
        && writePng(prefix + "AmbientOcclusion.png", occlusion);
}
