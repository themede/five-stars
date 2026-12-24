// Hair as it lies: locks that swell, narrow and slide over one another, each
// made of strands that run its whole length and gather where it narrows.
#pragma once
#include "organic_tools.h"

namespace materials {
namespace grown {

// A smooth wave along the tile: whole numbers of periods, so it closes.
inline float sway(float v, int id, int k, int seed) {
    float s = 0;
    for (int n = 1; n <= 3; ++n) s += std::sin(2*kPi*(n*v + rnd(id, k*8 + n, seed)))*rndIn(id, k*8 + n + 4, seed, .5f, 1.f)/n;
    return s*.62f;
}

inline void drawHair(Swatch& sw, float L, int seed) {
    const int layers[3] = { 9, 8, 6 };
    struct Lock { float centre, half, z; int id; };
    // The course of every lock is a function of v alone, so work row by row.
    const int rows = sw.Ny;
    std::vector<std::vector<Lock>> at(rows);
    forge::parallelFor(rows, [&](int y) {
        const float v = (y + .5f)/rows;
        for (int l = 0; l < 3; ++l) for (int i = 0; i < layers[l]; ++i) {
            Lock k;
            k.id = l*32 + i;
            const float pitch = 1.f/layers[l];
            k.centre = (i + rnd(k.id, 1, seed))*pitch + .030f*sway(v, k.id, 0, seed + 20);
            k.half = pitch*(l ? .52f : .80f)*(1 + .34f*sway(v, k.id, 1, seed + 21));
            k.z = .00030f*l + .00026f*sway(v, k.id, 2, seed + 22);
            at[y].push_back(k);
        }
    });
    sw.field([&](float x, float y, Pixel& p) {
        const float u = x/L, v = y/L;
        const int row = std::min(rows - 1, (int)(v*rows));
        float best = -1, across = 0, second = -1; int id = 0; float half = .1f;
        for (const Lock& k : at[row]) {
            float d = u - k.centre; d -= std::floor(d + .5f);
            const float t = d/k.half;
            if (std::fabs(t) >= 1) continue;
            const float h = k.z + .00062f*std::sqrt(1 - t*t);
            if (h > best) { second = best; best = h; across = t; id = k.id; half = k.half; }
            else second = std::max(second, h);
        }
        // Strands keep their place in the lock: they gather where it narrows.
        const int s = seed*13 + id;
        const float place = std::asin(clampf(across, -1, 1))*.64f;
        const float n = 34 + 20*rnd(id, 3, seed);
        const float strand = gn(place*n, v*2, 0, 2, s + 1);
        const float fine = gn(place*n*2.3f, v*3, 0, 3, s + 2);
        const float ribbon = gn(place*n*.22f, v*1.f, 0, 1, s + 3);
        const float rim = sst(.55f, 1.f, std::fabs(across));
        const float tone = rndIn(id, 5, seed, -.07f, .07f);
        const float under = sst(.00030f, .0f, best - second)*rim;
        p.c = Vec3(.545f,.525f,.504f)*(1 + tone + .20f*strand + .13f*fine + .13f*ribbon - .30f*rim - .10f*under);
        p.h = best + .000045f*strand + .000025f*fine + .00005f*ribbon;
        p.r = .40f - .05f*strand - .05f*ribbon + .12f*rim;
        p.k = tone;
        (void)half;
    });
    // Single hairs that left their lock and cross over the rest.
    const float thin = std::max(.000055f, sw.texel()*.9f);
    for (int i = 0; i < 46; ++i) {
        std::vector<Vec3> path;
        const float x0 = rnd(i, 1, seed + 40), y0 = rnd(i, 2, seed + 40), len = rndIn(i, 3, seed + 40, .35f, .95f);
        const float lean = rndIn(i, 4, seed + 40, -.11f, .11f), lift = rndIn(i, 5, seed + 40, .00055f, .00125f);
        for (int k = 0; k <= 14; ++k) {
            const float t = k/14.f;
            path.push_back(Vec3((x0 + lean*t + .012f*std::sin(t*5 + i))*L, (y0 + len*t)*L,
                                lift - .0007f*sq(2*t - 1)));
        }
        const float tone = rndIn(i, 6, seed + 40, .92f, 1.22f);
        sw.tube(path, thin, .6f, [&](float, float a, Pixel& q, float&) {
            q.c = Vec3(.545f,.525f,.504f)*tone*(1 - .18f*a*a); q.r = .38f;
        }, i);
    }
}

} // namespace grown
} // namespace materials
