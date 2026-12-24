// Bark. A trunk grows under a coat that cannot: the coat splits, the splits
// become furrows, and the plates between them shed in thin layers.
#pragma once
#include "organic_hide.h"

namespace materials {
namespace grown {

// Deep, forked furrows between long plates: lime, oak, ash.
inline void furrowed(float u, float v, int seed, Pixel& p, float L) {
    // Nothing on a trunk is straight: the whole network leans and wanders, and
    // its edges are ragged down to the fibre.
    const float ragged = fbUV(u, v, 44, 22, 3, seed + 2);
    const float wu = u + .026f*fbUV(u, v, 6, 3, 3, seed + 1) + .0050f*ragged;
    const float wv = v + .055f*fbUV(u, v, 7, 4, 2, seed + 3) + .0060f*fbUV(u, v, 31, 19, 2, seed + 18);
    const Cell big = cellAt(wu, wv, 15, 3, L, .95f, seed + 4);
    const Cell small = cellAt(wu + .010f*fbUV(u, v, 23, 17, 2, seed + 5), wv, 24, 21, L, .95f, seed + 6);
    const float micro = fbUV(u, v, 150, 90, 3, seed + 7), fibre = fbUV(wu, v, 170, 12, 3, seed + 8);
    const float swell = fbUV(u, v, 9, 6, 3, seed + 9);

    // A furrow is wide where the trunk stretched most, and some only just
    // opened. Lying ones are cross cracks: narrow and shallow.
    float wall = 1, floorDepth = 0;
    const float jag = .0022f*fibre + .0030f*ragged;
    for (int i = 0; i < big.n; ++i) {
        const Border& b = big.at[i];
        if (b.d > .035f) continue;
        const float age = rnd(b.pair, 1, seed + 10), upright = sst(.30f, .85f, b.side);
        const float half = lerpf(.0010f, lerpf(.0022f, .0085f, age), upright)*(1 + .5f*swell);
        const float up = sst(-.001f, half*2.f + .0045f, b.d + jag);
        const float depth = lerpf(.35f, 1.f, upright*(.45f + .55f*age));
        wall = softMin(wall, 1 - depth*(1 - up), .18f);
        floorDepth = std::max(floorDepth, depth*(1 - up));
    }
    wall = saturate(wall);

    // Plates split again across the grain, and shed in leaves whose rims step
    // down towards the furrow.
    // Those cracks start at a furrow, where the plate is free to pull, and thin
    // out to nothing towards its middle.
    float split = 0;
    const float reach = big.edge + .0060f*swell + .0035f*ragged;
    for (int i = 0; i < small.n; ++i) {
        const Border& b = small.at[i];
        const float r = rnd(b.pair, 2, seed + 11), open = sst(.42f, .80f, r + .26f*(1 - b.side));
        const float left = open*sst(.010f + .022f*rnd(b.pair, 3, seed + 11), .004f, reach);
        const float half = .0005f + .0021f*left;
        split = std::max(split, sst(0.f, .35f, left)*(.45f + .55f*left)*sst(half, half*.15f, b.d + .0007f*micro + .0006f*ragged));
    }
    split *= sst(.45f, .9f, wall);
    // A chip's own height and tone fade out at its border, so a border that has
    // not cracked open leaves no line.
    const float chip = .5f + (rnd(small.i, small.j, seed + 15) - .5f)*sst(0.f, .0055f, small.edge);
    const float plate = .5f + (rnd(big.i, big.j, seed + 14) - .5f)*sst(0.f, .0055f, big.edge);
    const float level = 3.1f*wall + .9f*fbUV(u, v, 19, 9, 3, seed + 12) + .35f*(chip - .5f) + .18f*fibre;
    const float step = std::floor(level), into = level - step, ledge = step + sst(0.f, .22f, into);
    const float rim = sst(.20f, .04f, into)*sst(.35f, .7f, wall);

    p.h = .0125f*(wall - 1) + .0014f*ledge + .0024f*(chip - .5f)*wall*(1 - split)
        + .0012f*swell - .0028f*split + .00065f*fibre + .00045f*micro;

    const Vec3 deep = Vec3(.375f,.320f,.270f), mid = Vec3(.500f,.435f,.372f), top = Vec3(.590f,.535f,.472f);
    Vec3 c = mix(deep, mid, sst(.0f, .55f, wall));
    c = mix(c, top, sst(.45f, 1.f, wall)*saturate(.25f*ledge - .15f + .35f*(chip - .5f)));
    c = c*(1 + .07f*(plate - .5f) + .12f*fibre + .09f*micro + .07f*swell);
    c = c*(1 - .16f*rim)*(1 - .34f*split);
    // Lichen settles in blotches on the weathered faces.
    const float lichen = sst(.36f, .64f, fbUV(u, v, 13, 13, 4, seed + 16) + .16f*micro)*sst(.55f, 1.f, wall);
    c = mix(c, Vec3(.575f,.575f,.500f)*(1 + .12f*micro), .38f*lichen);
    p.c = c;
    p.r = .89f + .05f*micro - .04f*wall + .04f*lichen;
}

// Plane tree, the tree of the city's pavements. It never builds a thick coat:
// thin flakes drop off all year, and each scar shows how long it has been open,
// from fresh cream through green to the old grey brown.
struct Flake { float x, y, reach, rx, ry, turn, age; int id; };

inline void drawPlaneBark(Swatch& sw, float L, int seed) {
    under::Rng rng(seed, 83);
    std::vector<Flake> fall;
    const int count = 520;
    for (int i = 0; i < count; ++i) {
        Flake f; const float when = (i + .5f)/count, s = rng();
        const float r = lerpf(.013f, .062f, s*s);
        f.x = spreadU(i, seed + 84)*L; f.y = spreadV(i, seed + 84)*L; f.rx = r*rng.in(.75f, 1.f); f.ry = r*rng.in(1.05f, 1.75f); f.turn = rng.in(-.35f, .35f);
        f.reach = std::max(f.rx, f.ry)*1.5f; f.id = i;
        f.age = 1 - when;                                  // the last to fall is the freshest
        fall.push_back(f);
    }
    // k holds the age of the scar, 1 where nothing has fallen yet.
    std::fill(sw.lv[0].k.begin(), sw.lv[0].k.end(), 1.f);
    under::lay(sw, fall, [&](const Flake& f, float dx, float dy, under::Texel& q) {
        const float c = std::cos(f.turn), s = std::sin(f.turn), X = (dx*c + dy*s)/f.rx, Y = (dy*c - dx*s)/f.ry;
        const float d = std::sqrt(X*X + Y*Y);
        if (d > 1.5f) return;
        const float a = std::atan2(Y, X);
        // A flake breaks off along scallops, not along an oval.
        const float edge = 1 + .46f*gn(std::cos(a)*1.45f + f.id*3.7f, std::sin(a)*1.45f, 0, 0, seed + 3)
                             + .20f*std::fabs(gn(std::cos(a)*3.1f, std::sin(a)*3.1f + f.id*5.3f, 0, 0, seed + 4))
                             + .05f*gn((f.x + dx)*260, (f.y + dy)*260, 0, 0, seed + 14);
        const float in = (edge - d)*std::min(f.rx, f.ry);              // metres inside the scar
        if (in < -.0030f) return;
        if (in < 0) {                                                    // what stayed curls up at the rim
            q.h += .00055f*sst(-.0030f, 0.f, in); return;
        }
        // Under a flake lies one smooth layer: older rims inside it are gone.
        q.h = lerpf(q.h, -.0011f - .0013f*(1 - f.age), sst(0.f, .0013f, in));
        q.k = saturate(f.age + .10f*sst(.0060f, 0.f, in));
    });
    sw.field([&](float x, float y, Pixel& p) {
        static const Vec3 scale[6] = { Vec3(.620f,.595f,.510f), Vec3(.585f,.570f,.478f), Vec3(.540f,.533f,.448f),
                                       Vec3(.512f,.496f,.426f), Vec3(.490f,.464f,.408f), Vec3(.462f,.430f,.382f) };
        const float u = x/L, v = y/L, age = p.k;
        const float blotch = fbUV(u, v, 16, 12, 3, seed + 5), micro = fbUV(u, v, 280, 226, 3, seed + 6);
        // Weather does not age a scar evenly: it greys in clouds and from the rim.
        const float cloud = fbUV(u, v, 31, 20, 4, seed + 13);
        const float t = saturate(age*.98f + .08f*blotch + .16f*cloud)*4.999f; const int i = (int)t;
        Vec3 c = mix(scale[i], scale[i+1], t - i);
        // Old bark cracks into small scales; young bark only wrinkles across.
        const float old = sst(.45f, .85f, age);
        const Cell scales = cellAt(u + .0045f*blotch, v, 82, 61, L, .95f, seed + 7);
        const float crack = net(scales, .0011f, 0.f, seed + 8)*old;
        const float wrinkle = gn(u*35 + 1.5f*blotch, v*160, 35, 160, seed + 9);
        const Cell dot = cellAt(u, v, 93, 72, L, .95f, seed + 10);        // lenticels: small corky warts lying across
        const float wart = rnd(dot.i, dot.j, seed + 11) > .72f ? sst(1.f, .35f, std::sqrt(sq(dot.dx/.0026f) + sq(dot.dy/.0014f))) : 0;
        c = c*(1 + .07f*blotch + .075f*micro + .025f*wrinkle*(1 - old) - .30f*crack);
        c = mix(c, Vec3(.40f,.355f,.29f), .45f*wart);
        p.c = c;
        p.h += .0040f*fbUV(u, v, 7, 4, 2, seed + 12) + .00030f*micro*(.4f + old) + .00010f*wrinkle*(1 - old) - .0009f*crack + .0005f*wart;
        p.r = .68f + .16f*old + .05f*micro + .06f*crack;
    });
    under::even(sw, .30f, .75f, .5f);
}

} // namespace grown
} // namespace materials
