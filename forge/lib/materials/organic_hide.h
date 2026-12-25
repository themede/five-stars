// Skin and leather: the same surface alive and tanned. Both are a net of
// grooves with pores in it; leather has been stretched, bent and rubbed since.
#pragma once
#include "organic_tools.h"

namespace materials {
namespace grown {

// Depth 0..1 of a net of grooves: every border has a depth of its own.
inline float net(const Cell& c, float width, float faintest, int seed, float slack = 0) {
    float g = 0;
    for (int i = 0; i < c.n; ++i) {
        const float own = rnd(c.at[i].pair, 1, seed), w = width*(.6f + .8f*own) + slack;
        if (c.at[i].d < w) g = std::max(g, lerpf(faintest, 1.f, own)*sst(w, w*.12f, c.at[i].d));
    }
    return g;
}

inline void drawLeather(Swatch& sw, float L, int seed) {
    sw.field([&](float x, float y, Pixel& p) {
        const float u = x/L, v = y/L;
        // Pebbles are not all one size: the hide is tight in one place and loose
        // in the next, and long the way it was stretched.
        const float su = u + .010f*fbUV(u, v, 7, 7, 3, seed + 5), sv = v + .010f*fbUV(u, v, 7, 7, 3, seed + 6);
        const Cell big = cellAt(su, sv, 52, 64, L, .98f, seed + 7);
        const Cell fine = cellAt(su, sv, 116, 131, L, .98f, seed + 8);
        const float loose = sst(-.45f, .45f, fbUV(u, v, 6, 5, 2, seed + 9));
        const float grain = net(big, .00022f, .25f, seed + 10, .00012f*loose);
        const float pebble = sst(0.f, .00050f, big.edge);
        const float small = net(fine, .00013f, .0f, seed + 11)*lerpf(.75f, .25f, loose);
        // Follicles, in loose rows.
        const Cell hole = cellAt(u, v + .004f*std::sin(2*kPi*u*9), 70, 44, L, .85f, seed + 12);
        const float d = std::sqrt(sq(hole.dx) + sq(hole.dy)*1.6f);
        const float pore = rnd(hole.i, hole.j, seed + 13) > .60f ? sst(.00016f, .00005f, d) : 0;
        const float own = rnd(big.i, big.j, seed + 14) - .5f, micro = fbUV(u, v, 220, 220, 2, seed + 15);

        // Rubbing polishes the tops and never reaches the grooves.
        const float top = saturate(pebble*(1 - .8f*grain)*(1 - pore));
        const float rubbed = sst(.05f, .60f, fbUV(u, v, 9, 9, 3, seed + 16))*top;
        p.h = .000090f*pebble*lerpf(.7f, 1.2f, loose) - .000085f*grain - .000034f*small
            + .000030f*own*pebble - .000070f*pore + .000006f*micro + .00011f*fbUV(u, v, 8, 13, 2, seed + 18);
        const float tone = 1.045f - .19f*grain - .06f*small - .20f*pore + .05f*own + .10f*rubbed + .03f*micro
                         + .05f*fbUV(u, v, 10, 10, 2, seed + 17);
        p.c = Vec3(.483f,.468f,.453f)*tone;
        p.r = .49f + .17f*grain + .12f*pore - .11f*rubbed + .04f*micro + .04f*small;
    });
    // Where the piece bent, it creased: long soft folds, all much the same way,
    // with short ones running off beside them.
    Tracer fold;
    for (int i = 0; i < 34; ++i) {
        const bool main = i < 12;
        const float x = spreadU(i, seed + 70)*L, y = spreadV(i, seed + 70)*L, len = main ? rndIn(i, 1, seed + 71, .018f, .040f) : rndIn(i, 1, seed + 71, .005f, .014f);
        const float a = rndIn(i, 2, seed + 71, -.30f, .30f), phase = rnd(i, 3, seed + 71)*9, deep = main ? rndIn(i, 4, seed + 71, .6f, 1.f) : rndIn(i, 4, seed + 71, .3f, .7f);
        std::vector<Vec3> path;
        for (int k = 0; k <= 48; ++k) {
            const float t = k/48.f, off = .0016f*gn(t*len*130 + phase, .5f, 0, 0, seed + 73) + .0030f*gn(t*len*38 + phase, 1.5f, 0, 0, seed + 73);
            path.push_back(Vec3(x + std::cos(a)*len*t - std::sin(a)*off, y + std::sin(a)*len*t + std::cos(a)*off, 0));
        }
        const float wide = main ? .0011f : .0007f;
        fold.line(sw, path, wide, [&](float s, float across, Pixel& q) {
            const float t = s/len, k = deep*sst(0.f, .3f, t)*sst(1.f, .7f, t), hollow = sq(1 - across*across), core = sst(.22f, 0.f, std::fabs(across));
            q.h -= (.000075f*hollow + .000045f*core)*k; q.c = q.c*(1 - (.035f*hollow + .085f*core)*k); q.r += .06f*core*k;
        });
    }
    // What it met on the way: light scratches, most of them the way it is worn.
    Tracer over;
    for (int i = 0; i < 26; ++i) {
        const float a = rndIn(i, 1, seed + 60, -.7f, .7f) + (rnd(i, 2, seed + 60) < .25f ? 1.4f : 0), len = rndIn(i, 3, seed + 60, .003f, .016f);
        const float x = rnd(i, 4, seed + 60)*L, y = rnd(i, 5, seed + 60)*L, bow = rndIn(i, 6, seed + 60, -.0012f, .0012f);
        std::vector<Vec3> path;
        for (int k = 0; k <= 10; ++k) {
            const float t = k/10.f, off = bow*4*t*(1 - t);
            path.push_back(Vec3(x + std::cos(a)*len*t - std::sin(a)*off, y + std::sin(a)*len*t + std::cos(a)*off, 0));
        }
        const float deep = rndIn(i, 7, seed + 60, .25f, .8f);
        over.line(sw, path, .00011f, [&](float s, float across, Pixel& q) {
            const float t = s/len, k = deep*sst(0.f, .3f, t)*sst(1.f, .6f, t)*(1 - across*across);
            q.c = mix(q.c, Vec3(.60f,.585f,.565f), .38f*k); q.h -= .000018f*k; q.r += .12f*k;
        });
    }
}

inline void drawSkin(Swatch& sw, float L, int seed) {
    sw.field([&](float x, float y, Pixel& p) {
        const float u = x/L, v = y/L;
        const float a = fbUV(u, v, 6, 6, 3, seed + 1), b = fbUV(u, v, 6, 6, 3, seed + 2);
        const float su = u + .009f*a, sv = v + .009f*b;
        // Furrows of two orders: plates of about 0.8 mm, each cut again into
        // little triangles, shallower.
        const Cell plate = cellAt(su, sv, 72, 84, L, .92f, seed + 3);
        const Cell tri = cellAt(su, sv, 151, 163, L, .95f, seed + 4);
        const float taut = sst(-.5f, .5f, fbUV(u, v, 7, 7, 2, seed + 5));      // stretched skin loses the finer net
        const float furrow = net(plate, .00015f, .30f, seed + 6), fine = net(tri, .00010f, .05f, seed + 7)*lerpf(.85f, .35f, taut);
        // Pores: most are pinpricks, few are wide.
        const Cell hole = cellAt(su, sv, 61, 61, L, .95f, seed + 8);
        const float has = rnd(hole.i, hole.j, seed + 9), size = lerpf(.00005f, .00013f, sq(sq(rnd(hole.i, hole.j, seed + 10))));
        const float d = std::sqrt(sq(hole.dx) + sq(hole.dy)), pore = has > .35f ? sst(size*1.5f, size*.4f, d) : 0;
        const float lip = has > .35f ? sst(size*4.5f, size*1.8f, d)*(1 - pore) : 0;
        const float own = rnd(plate.i, plate.j, seed + 11) - .5f, pillow = sst(0.f, .00040f, plate.edge);
        const float micro = fbUV(u, v, 230, 230, 2, seed + 12);

        p.h = .000020f*pillow - .000022f*furrow - .000010f*fine - .000050f*pore + .000009f*lip + .000006f*own*pillow
            + .0000035f*micro + .000030f*fbUV(u, v, 17, 17, 2, seed + 13);
        // Blood shows through in soft patches, pigment in small flecks.
        const float blood = fbUV(u, v, 9, 9, 3, seed + 14), fleck = sst(.42f, .72f, fbUV(u, v, 47, 47, 2, seed + 15));
        const float sallow = fbUV(u, v, 13, 13, 2, seed + 16);
        Vec3 c = Vec3(.728f,.708f,.698f)*(1 - .050f*furrow - .018f*fine - .13f*pore + .012f*lip + .022f*own + .012f*micro);
        c = mulv(c, Vec3(1 + .004f*blood, 1 - .020f*blood, 1 - .017f*blood - .008f*sallow));
        c = c*(1 - .050f*fleck);
        p.c = c;
        p.r = .425f + .085f*furrow + .035f*fine + .10f*pore - .030f*lip + .045f*fbUV(u, v, 11, 11, 3, seed + 17);
        p.k = pore;
    });
}

} // namespace grown
} // namespace materials
