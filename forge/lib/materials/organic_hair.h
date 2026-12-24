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
    const Vec3 colour(.556f,.536f,.515f);
    const int layers[3] = { 13, 11, 7 };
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
            k.centre = (i + rnd(k.id, 1, seed))*pitch + .017f*sway(v, k.id, 0, seed + 20);
            k.half = pitch*(l ? rndIn(k.id, 2, seed, .30f, .62f) : .85f)*(1 + .36f*sway(v, k.id, 1, seed + 21));
            k.z = .00014f*l + .00007f*sway(v, k.id, 2, seed + 22);
            at[y].push_back(k);
        }
    });
    sw.field([&](float x, float y, Pixel& p) {
        const float u = x/L, v = y/L;
        float best = -1, across = 0, second = -1; int id = 0;
        for (const Lock& k : at[std::min(rows - 1, (int)(v*rows))]) {
            float d = u - k.centre; d -= std::floor(d + .5f);
            const float t = d/k.half;
            if (std::fabs(t) >= 1) continue;
            const float h = k.z + .00028f*std::sqrt(1 - t*t);
            if (h > best) { second = best; best = h; across = t; id = k.id; }
            else second = std::max(second, h);
        }
        // Strands keep their place in the lock: they gather where it narrows.
        // Each runs the whole tile and only its shine changes on the way.
        const int s = seed*13 + id;
        const float place = std::asin(clampf(across, -1, 1))*.64f;
        const float n = (id < 32 ? 26.f : 19.f)*(.8f + .4f*rnd(id, 3, seed));
        const float strand = gn(place*n, v*2, 0, 2, s + 1);
        const float fine = gn(place*n*2.1f + .35f*strand, v*3, 0, 3, s + 2);
        const float tress = gn(place*n*.27f, v, 0, 1, s + 3);
        const float rim = sst(.62f, 1.f, std::fabs(across));
        const float tone = rndIn(id, 5, seed, -.05f, .05f);
        p.c = colour*(1 + tone + .24f*strand + .20f*fine + .10f*tress - .14f*rim);
        p.h = best + .000034f*strand + .000022f*fine + .00006f*tress;
        p.r = .40f - .05f*strand - .04f*tress + .10f*rim;
    });
    // Single hairs that left their lock and cross over the rest.
    Tracer over;
    for (int i = 0; i < 70; ++i) {
        std::vector<Vec3> path;
        const float x0 = rnd(i, 1, seed + 40), y0 = rnd(i, 2, seed + 40), len = rndIn(i, 3, seed + 40, .5f, 1.4f);
        const float lean = rndIn(i, 4, seed + 40, -.09f, .09f), bend = rndIn(i, 7, seed + 40, 3.f, 7.f);
        for (int k = 0; k <= 40; ++k) {
            const float t = k/40.f;
            path.push_back(Vec3((x0 + lean*t + .010f*std::sin(t*bend + i))*L, (y0 + len*t)*L, 0));
        }
        const float tone = rndIn(i, 6, seed + 40, .88f, 1.26f);
        over.line(sw, path, .000050f, [&](float s, float a, Pixel& q) {
            const float t = s/(len*L), here = sst(0.f, .12f, t)*sst(1.f, .88f, t)*(1 - a*a);
            q.c = mix(q.c, colour*tone, .85f*here); q.h += .000045f*here; q.r = lerpf(q.r, .37f, here);
        });
    }
    // A pale lock would stand as a stripe in every repeat.
    under::even(sw, .016f, .85f, 0, .5f);
}

} // namespace grown
} // namespace materials
