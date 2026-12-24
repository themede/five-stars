// Bark. A trunk grows under a coat that cannot: the coat splits, the splits
// become furrows, and the plates between them shed in thin layers.
#pragma once
#include "organic_tools.h"

namespace materials {
namespace grown {

// Deep, forked furrows between long plates: lime, oak, ash.
inline void furrowed(float u, float v, int seed, Pixel& p, float L) {
    // Nothing on a trunk is straight: the whole network leans and wanders.
    const float wu = u + .020f*fbUV(u, v, 5, 3, 3, seed + 1) + .0045f*fbUV(u, v, 40, 14, 2, seed + 2);
    const float wv = v + .045f*fbUV(u, v, 6, 5, 2, seed + 3);
    const Cell big = cellAt(wu, wv, 13, 4, L, .95f, seed + 4);
    const Cell small = cellAt(wu + .008f*fbUV(u, v, 23, 17, 2, seed + 5), wv, 26, 15, L, .9f, seed + 6);
    const float micro = fbUV(u, v, 150, 90, 3, seed + 7), fibre = fbUV(wu, v, 190, 12, 3, seed + 8);
    const float swell = fbUV(u, v, 9, 6, 3, seed + 9);

    // A furrow between two plates is wide where the trunk stretched most, and
    // some only just opened. Lying ones are cross cracks: narrow and shallow.
    const float age = rnd(big.pair, 1, seed + 10), upright = sst(.35f, .85f, big.side);
    const float halfWidth = lerpf(.0012f, lerpf(.0030f, .0105f, age), upright)*(1 + .45f*swell);
    const float e = big.edge + .0016f*fibre;
    const float wall = sst(halfWidth*.35f, halfWidth*1.75f + .004f, e);   // 0 in the bottom, 1 on the plate
    const float depth = lerpf(.005f, .016f, upright*(.4f + .6f*age));

    // Plates split again, shallower, and shed in leaves whose rims step down.
    const float lesser = rnd(small.pair, 2, seed + 11);
    const float split = sst(.0030f, .0006f, small.edge + .0007f*micro)*sst(.25f, .6f, lesser)*wall;
    const float leaf = (e + .010f*fbUV(u, v, 17, 11, 3, seed + 12) + .006f*rnd(small.i, small.j, seed + 13))/.0062f;
    const float step = std::floor(leaf), rim = sst(.80f, 1.f, leaf - step);
    const float layers = clampf(step, 0.f, 4.f);

    const float plate = rnd(big.i, big.j, seed + 14), chip = rnd(small.i, small.j, seed + 15);
    p.h = depth*(wall - 1) + .0011f*layers*wall + .0009f*(rim*wall) + .0016f*(chip - .5f)*wall
        + .0035f*(plate - .5f)*wall + .0012f*swell - .0030f*split + .00055f*fibre + .00040f*micro;

    Vec3 deep = Vec3(.27f,.215f,.175f), mid = Vec3(.48f,.405f,.335f), top = Vec3(.625f,.575f,.515f);
    Vec3 c = mix(deep, mid, sst(0.f, .55f, wall));
    c = mix(c, top, sst(.45f, 1.f, wall)*(.42f + .13f*layers + .30f*(chip - .5f)));
    c = c*(1 + .10f*(plate - .5f) + .13f*fibre + .10f*micro + .10f*swell);
    c = c*(1 - .20f*rim*wall)*(1 - .42f*split);
    // Lichen settles in blotches on the weathered faces.
    const float lichen = sst(.34f, .62f, fbUV(u, v, 11, 11, 4, seed + 16) + .16f*micro)*sst(.55f, 1.f, wall);
    c = mix(c, Vec3(.60f,.61f,.53f)*(1 + .12f*micro), .42f*lichen);
    p.c = c;
    p.r = .88f + .05f*micro - .04f*wall + .04f*lichen;
}

} // namespace grown
} // namespace materials
