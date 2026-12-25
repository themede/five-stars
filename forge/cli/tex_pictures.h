// tex_pictures.h - pictures of a tile for the eye: repeats, crops at true pixel
// size, was / now / difference. Plain image work, no renderer.
#pragma once
#include "../core/tile.h"

namespace tex {

// The tile repeated `times` x `times` in a square picture `side` pixels wide,
// shifted by half a tile so every seam runs inside the picture, one of them
// across the middle. Filtered once, before repeating.
inline Image repeats(const Image& src, int times, int side) {
    const int n = std::max(1, side / times);
    const Image tile = n == src.w ? src : resized(src, n, n);
    Image out(side, side, src.ch);
    forge::parallelFor(side, [&](int y) {
        for (int x = 0; x < side; ++x) {
            const uint8_t* p = tile.at((x + n / 2) % n, (y + n / 2) % n);
            for (int c = 0; c < src.ch; ++c) out.at(x, y)[c] = p[c];
        }
    });
    return out;
}

// w x h texels around (u,v), 0..1 of the tile, one picture pixel per texel.
// `zoom` above 1 enlarges with hard pixel edges. The tile wraps.
inline Image crop(const Image& src, float u, float v, int w, int h, int zoom = 1) {
    Image out(w, h, src.ch);
    const int cx = (int)std::floor(u * src.w), cy = (int)std::floor(v * src.h);
    auto wrap = [](int a, int n) { return (a % n + n) % n; };
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        const int sx = cx + (int)std::floor((x - w / 2) / (float)zoom);
        const int sy = cy + (int)std::floor((y - h / 2) / (float)zoom);
        const uint8_t* p = src.at(wrap(sx, src.w), wrap(sy, src.h));
        for (int c = 0; c < src.ch; ++c) out.at(x, y)[c] = p[c];
    }
    return out;
}

struct Difference { Image picture; double mean = 0; double changed = 0; };  // mean of 255, % of pixels moved by more than 8

inline Difference difference(const Image& was, const Image& now, int gain = 4) {
    Difference d;
    d.picture = Image(now.w, now.h, 3);
    if (was.w != now.w || was.h != now.h || was.ch != now.ch) return d;
    double sum = 0;
    size_t moved = 0;
    for (int y = 0; y < now.h; ++y) for (int x = 0; x < now.w; ++x) {
        const uint8_t *a = was.at(x, y), *b = now.at(x, y);
        uint8_t* o = d.picture.at(x, y);
        int most = 0;
        for (int c = 0; c < 3; ++c) {
            const int k = std::min(c, now.ch - 1), delta = std::abs((int)a[k] - (int)b[k]);
            o[c] = (uint8_t)std::min(255, delta * gain);
            most = std::max(most, delta);
        }
        sum += most;
        moved += most > 8;
    }
    d.mean = sum / ((double)now.w * now.h);
    d.changed = 100.0 * moved / ((double)now.w * now.h);
    return d;
}

} // namespace tex
