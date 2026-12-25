// Shop awnings: heavy woven canvas on a frame, out in the street all year.
#pragma once
#include "walls_kit.h"

namespace materials {

// Plain weave of thick yarn, sewn from strips with a flat double-stitched seam.
// The colour belongs to the shop, so the tile stays a neutral grey: what it
// carries is the weave, the creases, the sun, the dust and the dried rain.
struct AwningCanvas {
    static constexpr int yarns = 400;               // 3 mm: the finest the map can hold
    float L; int seed;
    AwningCanvas(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float wu = u + .0009f*fbm2(u,v, 9,9,2,seed+1), wv = v + .0009f*fbm2(u,v, 9,9,2,seed+2);
        const float x = wu*yarns, y = wv*yarns; const int i = (int)std::floor(x), j = (int)std::floor(y);
        const float cx = 2*fr(x)-1, cy = 2*fr(y)-1; const bool over = ((i+j)&1) == 0;
        const float bump = over ? (1-cx*cx)*(1-.55f*cy*cy) : (1-cy*cy)*(1-.55f*cx*cx);
        // no yarn is as thick as the next
        const float thick = over ? hf(wrapi(i,yarns), 1, seed+3) : hf(wrapi(j,yarns), 2, seed+3);
        const float gap = 1 - saturate(bump*1.5f);
        // the cloth hangs between the ribs and keeps the folds it was rolled with
        const float sagged = fbm2(u,v, 3,4,3,seed+4), crease = std::pow(ridge2(u + .01f*sagged,v, 4,3,3,seed+5), 9.f)*sst(-.1f,.4f, noise2(u,v,3,3,seed+6));
        const float side = (fr(u + .37f) - .5f)*L, d = std::fabs(side);
        const float lap = sst(.0125f,.0112f, d), stitchRow = std::fabs(d - .0085f), along = fr(v*150);
        const float stitch = sst(.0011f,.0004f, stitchRow)*sst(.02f,.16f,along)*sst(.86f,.70f,along);
        const float pucker = sst(.030f,.010f,d)*noise2(u,v, 5,70,seed+7);
        b.h = .00034f*bump*(.75f + .5f*thick) + .0050f*sagged + .0011f*crease + .0009f*lap + .0005f*stitch - .0004f*sst(.0020f,.0008f,stitchRow)*(1-stitch) + .0007f*pucker;
        b.m[0] = gap; b.m[1] = stitch; b.m[2] = lap; b.m[4] = thick;
        b.m[3] = sst(.10f,.45f, noise2(u,v, 42,5,seed+8))*sst(.1f,.5f, noise2(u,v,5,4,seed+9));
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float sun = fbm2(u,v, 4,5,4,seed+20), dust = fbm2(u,v, 11,13,5,seed+21), fine = fbm2(u,v, 300,300,2,seed+22);
        float g = .640f*(1 + .05f*sun + .07f*(b.m[4]-.5f) + .05f*fine);
        g *= 1 - .34f*b.m[0];                       // between the yarns
        g *= 1 - .16f*saturate(-around.relief/.0010f) + .08f*saturate(around.relief/.0010f);
        Vec3 c(g*1.004f, g, g*.992f);
        c = c*(1 - .06f*b.m[2]);
        c = lerp(c, Vec3(.80f,.785f,.75f), .75f*b.m[1]);
        // soot settles in clouds with a hard drying edge, rain drags it down
        const float soiled = sst(-.02f,.42f,dust), ring = sst(.035f,.0f, std::fabs(dust-.12f))*sst(0.f,.3f, noise2(u,v,6,6,seed+23));
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.70f,.675f,.63f), saturate(.13f*soiled + .06f*ring)));
        const float run = saturate(around.run)*saturate(.5f + fbm2(u,v, 150,7,3,seed+24));
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.66f,.63f,.585f), .30f*run));
        // droppings and city spatter
        const float spot = spots(u + .004f*fine, v, 60,60,seed+25, .012f, .08f,.34f); c = lerp(c, Vec3(.80f,.79f,.75f), .55f*sst(.1f,.4f,spot));
        p.c = c; p.r = .84f + .06f*b.m[0] + .05f*soiled;
    }
};
} // namespace materials
