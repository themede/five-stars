// Bark. A trunk grows under a coat that cannot: the coat splits, the splits
// become furrows, and the plates between them shed in thin layers.
#pragma once
#include "organic_tools.h"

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
    float split = 0;
    for (int i = 0; i < small.n; ++i) {
        const Border& b = small.at[i];
        const float open = sst(.45f, .85f, rnd(b.pair, 2, seed + 11) + .22f*(1 - b.side));
        split = std::max(split, open*sst(.0030f, .0004f, b.d + .0009f*micro + .0008f*ragged));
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

} // namespace grown
} // namespace materials
