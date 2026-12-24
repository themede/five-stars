// A city sidewalk: concrete cast in squares, brushed across the way people
// walk, trowelled smooth along the edges, then years of feet and gum.
#pragma once
#include "ground_stone.h"
#include "ground_road.h"

namespace materials { namespace under {

inline void sidewalkTile(Swatch& sw, int seed) {
    const float L = sw.Lx, S = L/3;                          // three flags of 1.2 m
    const int sand = (int)(L/.0038f), mott = (int)(L/.045f), cloud = (int)(L/.30f);
    const int strokeX = (int)(L/.34f), strokeY = (int)(L/.0062f), swayX = (int)(L/.42f), swayY = (int)(L/.10f);
    sw.field([&](float x, float y, Swatch::Px& p) {
        float u = x/L, v = y/L;
        int i = std::min(2, (int)(x/S)), j = std::min(2, (int)(y/S)), id = j*3 + i;
        float dx = x - (i + .5f)*S, dy = y - (j + .5f)*S, wob = .0010f*noise2(u*mott, v*mott, mott, mott, seed + 2);
        // Across the walk every third joint is wider and holds a strip of tarred
        // felt. One way only: where two would cross, the eye counts the repeats.
        bool feltX = (i == 0 && dx < 0) || (i == 2 && dx > 0), feltY = false;
        float ex = S*.5f - std::fabs(dx) - (feltX ? .0050f : .0036f), ey = S*.5f - std::fabs(dy) - (feltY ? .0050f : .0036f);
        float d = std::min(std::min(ex, ey), ex + ey > .010f ? 9.f : .7071f*(ex + ey) - .0012f) + wob;
        bool felt = ex < ey ? feltX : feltY;
        float g = noise2(u*sand, v*sand, sand, sand, seed + 3), m = fbmTile(u, v, mott, 2, seed + 4.f), c = fbmTile(u, v, cloud, 4, seed + 5.f);
        // The brush: long shallow grooves, a little wavy, lifted at the border.
        float sway = .7f*noise2(u*swayX, v*swayY, swayX, swayY, seed + 6);
        float broom = noise2(u*strokeX, v*strokeY + sway, strokeX, strokeY, seed + 8) + .55f*noise2(u*strokeX*3, v*strokeY*.5f + sway, strokeX*3, strokeY/2, seed + 9);
        float inner = sst(.040f, .052f, d + .004f*m);        // the trowelled frame is five centimetres wide
        float worn = sst(-.10f, .45f, c + .5f*m);            // where feet took the paste off, the sand shows
        float tone = .945f + .055f*hf(id, 3, seed);
        Vec3 paste = Vec3(.585f, .574f, .552f)*tone;
        paste = paste*(1 + .08f*c + .07f*m + (.05f + .07f*worn)*g + .055f*broom*inner*(1 - .45f*worn) - .035f*(1 - inner));
        float round = 1 - sq(1 - sst(0.f, .0095f, d));       // the edging tool leaves a round shoulder
        p.c = paste*(1 - .16f*sst(.030f, .0f, d)*(.8f + 1.2f*m));
        p.h = -.0055f*(1 - round) + inner*(.00042f*broom*(1 - .55f*worn)) + .00022f*g*(.5f + worn) + .00035f*m;
        p.r = .84f + .05f*worn - .07f*(1 - inner) + .04f*g;
        if (d < 0) {
            Swatch::Px q; jointSand(u, v, L, seed, felt ? Vec3(.225f, .218f, .212f) : Vec3(.27f, .252f, .228f), q, felt ? -.0060f : -.0085f);
            float in = sst(0.f, -.0016f, d); p.c = lerp(p.c, q.c, in); p.h = lerpf(p.h, q.h, in); p.r = lerpf(p.r, felt ? .86f : .95f, in);
        }
    });
    // Sand grains and pebbles the wear has reached; pinholes left by air.
    struct Grain : Rock { Vec3 c; bool hole; };
    Rng rng(seed, 53);
    std::vector<Grain> grains;
    for (const Place& p : pack(L, sizes((int)(2600*L*L), .0014f, .0042f, 2.2f, rng), 1.1f, 6, rng)) {
        Grain k; (Rock&)k = rock(p, .5f, 1.4f, .1f, rng); k.hole = rng.chance(.42f); float t = rng.in(.36f, .66f);
        k.c = Vec3(t*1.02f, t, t*.96f); if (k.hole) k.R = std::min(k.R, .0022f); grains.push_back(k);
    }
    lay(sw, grains, [&](const Grain& k, float dx, float dy, Texel& q) {
        if (k.hole) { float t = 1 - (dx*dx + dy*dy)/sq(k.R); if (t > 0) { q.h -= .0011f*t; q.c = q.c*(1 - .30f*t); } return; }
        float a = k.at(dx, dy); if (a <= 0) return;
        float m = sst(0.f, k.H*.6f, a)*.62f; q.c = lerp(q.c, k.c, m); q.r = lerpf(q.r, .70f, m); q.h += .00018f*m;
    });
    // Bites out of the edges: broken concrete shows its pebbles.
    std::vector<Blot> bites;
    for (int i = 0; i < 54; ++i) {                           // nine along every joint, spread out: a cluster would show in the repeat
        float line = (float)(i%6/2)*S, along = L*(i/6 + rng.in(.15f, .85f))/9, off = rng.in(-.006f, .006f); bool flip = i%2 != 0;
        Blot b = blot(flip ? line + off : along, flip ? along : line + off, lerpf(.005f, .0135f, sq(rng())), .55f, rng); b.id = i; bites.push_back(b);
    }
    const int rub = (int)(L/.009f);
    lay(sw, bites, [&](const Blot& b, float dx, float dy, Texel& q) {
        float in = inBlot(b, dx, dy); if (in <= 0) return;
        float n = noise2((b.x + dx)/L*rub, (b.y + dy)/L*rub, rub, rub, seed + 14), h = -b.r*.30f*sst(0.f, .7f, in)*(1 + .5f*n);
        h = std::max(h, -.0075f); if (h >= q.h) return;
        float m = sst(0.f, .25f, in); q.h = h; q.c = lerp(q.c, Vec3(.475f, .455f, .425f)*(1 + .28f*n), m); q.r = lerpf(q.r, .94f, m);
    });
    // Spills, long dried: soft and hardly darker, or the eye would count them.
    std::vector<Blot> spill;
    for (const Place& p : pack(L, sizes(22, .03f, .11f, 1.4f, rng), 1.1f, 20, rng)) { Blot b = blot(p.x, p.y, p.r, .5f, rng); b.a = rng.in(.02f, .055f); spill.push_back(b); }
    lay(sw, spill, [&](const Blot& b, float dx, float dy, Texel& q) {
        float in = inBlot(b, dx, dy); if (in <= 0) return;
        q.c = q.c*(1 - b.a*sst(0.f, .55f, in));
    });
    gum(sw, seed, 8.f);
    roadCracks(sw, seed, 3, .40f, .0021f, .0020f, .50f);
    even(sw, 1.0f, .8f, 0.f, .7f);
}

} } // namespace materials::under
