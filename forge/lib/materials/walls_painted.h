// Things under a coat: render, painted iron, painted brick.
#pragma once
#include "walls_masonry.h"

namespace materials {
namespace kit {
// Old paint does not come off along a smooth line, it breaks into flakes.
// Moves (u,v) most of the way to the middle of its flake, so a field looked up
// there changes in flat pieces with straight sides. `n` flakes per tile. The
// pull lets go at the border, so neighbours meet without a stair of texels.
inline void flake(float& u, float& v, int n, int z, float amount) {
    const Cell c = cells(u, v, n, n, z); const float a = amount*sst(0.f, .30f, c.d2-c.d1)/n; u += a*c.dx; v += a*c.dy;
}
// Separate blots, as a distance: how far inside the nearest one this point is,
// in units of the cell; negative outside. Radii from `least` to `most`.
inline float blot(float u, float v, int n, int z, float share, float least, float most) {
    const Cell c = cells(u, v, n, n, z, .75f);
    if (rnd(c.id,1) > share) return -1;
    const float q = rnd(c.id,2); return lerpf(least, most, q*q*q) - c.d1;
}
} // namespace kit

// Sand and lime render, floated by hand and painted. Large walls wear it, so
// nothing in it may stand out in the repeat: many quiet marks, no loud one.
struct Render {
    int seed; float L; kit::Plane crack;
    Render(Tile spec, int size, int s) : seed(s), L(spec.metres), crack(size) {
        std::fill(crack.v.begin(), crack.v.end(), -.01f);
        for (int i = 0; i < 7; ++i)                  // spread by thirds, so they never bunch up
            kit::stroke(crack, L, L*fr(.33f*i + .3f*hf(i,1,s)), L*fr(.61f*i + .3f*hf(i,2,s)), 6.28f*hf(i,3,s), .25f + .75f*hf(i,4,s), .0008f, .55f, s*17+i);
    }
    // The float went round in overlapping arcs; each patch of wall has its own centre.
    float sweep(float u, float v, float& k) const {
        const kit::Cell c = kit::cells(u + .02f*kit::noise2(u,v,9,9,seed+1), v + .02f*kit::noise2(u,v,9,9,seed+2), 7, 7, seed+3);
        const float r = c.d1 + .35f*kit::rnd(c.id,4); k = sst(0.f,.18f, c.d2-c.d1);
        const float turn = std::atan2(c.dy, c.dx)/(2*kPi) + .5f;       // each stroke covers a part of the circle
        return kit::noise2(r*.5f, kit::rnd(c.id,5), 46, 16, seed+4)*k*sst(.08f,.35f,c.d1)*sst(.0f,.45f, kit::noise2(turn, r*.25f + kit::rnd(c.id,6), 5, 12, seed+30));
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        float k; const float arc = sweep(u,v,k);
        const float mid = fbm2(u,v, 300,300,2,seed+6); const Cell g = cells(u,v, 1000,1000,seed+5); const float big = rnd(g.id,1), sand = b.m[4] = 1.7f*big*big*saturate(1 - 1.7f*g.d1*g.d1) - .30f;   // a few grains stand proud of the bed
        const float smooth = saturate(.5f + 1.1f*fbm2(u,v, 8,8,4,seed+7));         // where the sand was closed up
        const float wave = fbm2(u,v, 5,5,3,seed+8), hand = fbm2(u,v, 26,20,3,seed+9);
        const float line = crack.sample(u,v);
        b.m[0] = sst(-.0009f, .0004f, line); b.m[1] = smooth;
        const float pore = spots(u + .0008f*mid, v + .0008f*sand, 230,230,seed+10, .035f, .06f,.40f); b.m[2] = sst(0,.9f,pore);
        b.h = .0030f*wave + .0007f*hand + .00030f*arc + (.00042f-.00030f*smooth)*sand + (.00055f-.00025f*smooth)*mid
            - .0012f*b.m[0] - .0012f*b.m[2] + .0005f*sst(-.012f,0.f,line)*(1-b.m[0]);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        float k; const float arc = sweep(u,v,k);
        const float tone = fbm2(u,v, 6,6,5,seed+20), roll = fbm2(u,v, 34,26,3,seed+21), fine = b.m[4];
        const float drip = fbm2(u + .004f*noise2(u,v,9,14,seed+22), v, 90,4,3,seed+23)*saturate(.4f + 1.2f*noise2(u,v,5,3,seed+24));
        Vec3 c = Vec3(.79f,.752f,.682f)*(1 + .055f*tone + .035f*roll + .020f*arc + .042f*fine - .050f*std::max(0.f,drip));
        // repairs: a patch of the same paint that dried another shade
        const float patch = sst(.10f,.24f, fbm2(u,v, 9,11,3,seed+25)); c = c*(1 + .028f*patch);
        // dust settles in the open sand and in every pit
        const float low = saturate(-around.edge/.0007f), deep = saturate(-around.relief/.0016f);
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.80f,.775f,.74f), saturate(.55f*low + .40f*deep)));
        c = lerp(c, Vec3(.43f,.40f,.355f), .62f*b.m[0]);
        c = lerp(c, Vec3(.52f,.485f,.43f), .45f*b.m[2]);
        // small flakes where the paint let go of the sand
        float fu = u, fv = v; flake(fu, fv, 420, seed+26, .8f);
        const float bald = blot(fu + .009f*fbm2(u,v,44,44,2,seed+27), fv + .009f*fbm2(u,v,44,44,2,seed+31), 34,seed+28, .40f, .02f,.17f) + .20f*fbm2(fu,fv,80,95,3,seed+29);
        c = lerp(c, Vec3(.700f,.655f,.580f)*(1+.18f*fine), .65f*sst(0.f,.03f,bald));
        p.h -= .00035f*sst(0.f,.02f,bald);
        p.c = c; p.r = .86f + .05f*fine + .05f*low - .05f*b.m[1];
    }
};

// Cast iron and steel out of doors: mill skin, red lead, then coat upon coat of
// grey. A knock goes through all of it, rust creeps from the wound under the
// paint and the rain draws it down.
struct PaintedIron {
    int seed; float L; kit::Plane scratch;
    PaintedIron(Tile spec, int size, int s) : seed(s), L(spec.metres), scratch(size) {
        std::fill(scratch.v.begin(), scratch.v.end(), -.01f);
        for (int i = 0; i < 12; ++i)
            kit::stroke(scratch, L, L*fr(.382f*i + .2f*hf(i,1,s)), L*fr(.618f*i*.77f + .2f*hf(i,2,s)), 6.28f*hf(i,3,s), .02f + .07f*sq(hf(i,4,s)), .0004f + .0003f*hf(i,5,s), .06f, s*19+i, 0);
    }
    // metres inside the nearest wound; negative outside
    float wound(float u, float v) const {
        using namespace kit;
        float fu = u, fv = v; flake(fu, fv, 230, seed+1, .85f);
        // a round blot torn into the shape of a wound: pulled about at its own size
        const float x = fu + .022f*fbm2(fu,fv, 17,17,3,seed+2), y = fv + .022f*fbm2(fu,fv, 17,17,3,seed+3);   // tears of a few centimetres
        const float s = fu + .008f*fbm2(fu,fv, 60,60,2,seed+2), t = fv + .008f*fbm2(fu,fv, 60,60,2,seed+3);
        const float big = blot(x,y, 9,seed+4, .16f, .02f,.050f)*L/9, least = blot(s,t, 28,seed+5, .018f, .04f,.20f)*L/28;
        return std::max(big, least) + .0007f*noise2(fu,fv, 120,120,seed+6);
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float w = wound(u,v), cut = scratch.sample(u,v);
        const float cast = fbm2(u,v, 46,46,3,seed+7), peel = fbm2(u,v, 150,150,2,seed+8), brush = fbm2(u + .01f*noise2(u,v,6,9,seed+14),v + .006f*noise2(u,v,6,5,seed+15), 5,130,3,seed+9);
        // chips that were painted over: a soft step
        float ou = u, ov = v; flake(ou, ov, 70, seed+10, .7f);
        const float old = std::max(sst(-.02f,.03f, blot(ou,ov, 11,seed+11, .55f, .10f,.36f) + .12f*fbm2(ou,ov,40,40,2,seed+12)),
                                    sst(-.03f,.04f, blot(ou,ov, 29,seed+16, .30f, .10f,.40f) + .12f*noise2(ou,ov,90,90,seed+12)));
        // paint put on too thick sagged before it dried
        const float sag = sst(.16f,.42f, fbm2(u + .004f*noise2(u,v,9,9,seed+17), v, 46,4,2,seed+18))*sst(.0f,.4f, noise2(u,v,6,5,seed+19));
        const float gone = sst(-.0001f,.0003f, w), rust = sst(.0006f,.0020f, w);
        const float scale = fbm2(u,v, 190,190,3,seed+13);
        // rust lifts the paint around the wound before it breaks it
        const float blister = sst(-.0055f,-.0004f,w)*(1-gone);
        b.h = .00035f*cast + (.00014f*peel + .00007f*brush + .00022f*sag)*(1-gone) - .00020f*old + .00022f*blister
            - .00030f*gone + rust*(.00016f + .00045f*scale) - .00028f*sst(-.0004f,.0003f,cut)*(1-gone);
        b.m[0] = w; b.m[1] = cut; b.m[2] = old; b.m[3] = sst(.0004f,.0030f, w)*(.55f + .45f*rnd((int)(u*200),6));
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float w = b.m[0], cut = b.m[1];
        const float cloud = fbm2(u,v, 7,7,4,seed+20), chalk = fbm2(u,v, 34,15,5,seed+21), fine = fbm2(u,v, 420,420,2,seed+22);
        Vec3 paint = Vec3(.486f,.492f,.496f)*(1 + .045f*cloud + .045f*chalk + .02f*fine + .03f*b.m[2]);
        // dust and soot lie in the brush marks, the high spots are polished by hands
        paint = paint*(1 - .05f*saturate(-around.edge/.00008f) - .08f*saturate(-around.relief/.0004f) + .05f*saturate(around.relief/.0004f));
        const float grime = sst(-.05f,.5f, fbm2(u,v, 5,6,4,seed+23)); paint = mulv(paint, lerp(Vec3(1,1,1), Vec3(.90f,.875f,.83f), .5f*grime));
        // rust-stained water below each wound, and a halo around it
        const float halo = sst(-.0070f,-.0002f,w), run = saturate(around.run)*saturate(.55f + .9f*fbm2(u,v, 210,9,2,seed+24));
        paint = lerp(paint, mulv(paint, Vec3(1.04f,.82f,.64f)), saturate(.45f*halo*halo + .55f*run));
        const Vec3 primer = Vec3(.415f,.285f,.245f)*(1 + .12f*fine);
        const float scale = fbm2(u,v, 190,190,3,seed+13), flecks = fbm2(u,v, 70,70,3,seed+25);
        static const Vec3 oxide[4] = { Vec3(.235f,.180f,.155f), Vec3(.310f,.220f,.170f), Vec3(.390f,.272f,.195f), Vec3(.470f,.340f,.240f) };
        const Vec3 rust = ramp(oxide, .42f + .62f*flecks + .50f*scale)*(1 + .16f*fine);
        const float primerAt = sst(-.0001f,.0002f, w + .0002f*fine), rustAt = sst(.0004f,.0016f, w + .0012f*flecks);
        Vec3 c = lerp(lerp(paint, primer, primerAt), rust, rustAt);
        float metal = 0, r = .37f + .13f*chalk + .10f*cloud + .03f*fine + .10f*grime + .10f*halo + .18f*run;
        r = lerpf(lerpf(r, .72f, primerAt), .90f + .06f*scale, rustAt);
        // a fresh scratch is bright steel down its middle and red lead along its sides
        const float side = sst(-.0004f,.0001f,cut)*(1-rustAt), core = sst(.00005f,.00045f,cut)*(1-rustAt);
        c = lerp(c, primer, .8f*side); c = lerp(c, Vec3(.60f,.59f,.57f), core); metal = core; r = lerpf(lerpf(r,.68f,side), .36f, core);
        // an edge of paint standing over the wound catches the light
        c = c*(1 + .12f*sst(-.0009f,-.0002f,w)*(1-primerAt));
        p.c = c; p.r = r; p.m = metal;
    }
};

// The same brick under two generations of paint. It holds on the flat of the
// brick and lets go from the arrises and the joints, where the wall is damp.
struct PaintedBrick : Brickwork {
    PaintedBrick(Tile spec, int n, int s) : Brickwork(spec, n, s, true) {}
    // > 0: the top coat is off; > `under`: the older one is off too
    static constexpr float under = .050f;
    float loose(float u, float v, const kit::Body& b) const {
        using namespace kit;
        const At a = locate(u,v); const float share = hue(a.row, a.col);        // spread, so bald bricks do not gather
        float fu = u, fv = v; flake(fu, fv, 330, seed+60, .85f);
        const float damp = fbm2(fu,fv, 6,8,3,seed+61), local = fbm2(fu,fv, 30,42,3,b.id+62), bits = fbm2(fu,fv, 150,150,2,seed+63);
        return .08f*damp + .46f*local + .28f*bits + .18f*(share-.52f) + .105f*sst(.010f,.0005f,b.m[2]) - .055f*(1-b.m[0]) - .165f;
    }
    void shape(float u, float v, kit::Body& b) const {
        Brickwork::shape(u, v, b);
        const float l = b.m[4] = loose(u,v,b), on = 1 - sst(-.010f,.014f, l), older = 1 - sst(under-.010f,under+.014f, l);
        const float peel = kit::fbm2(u,v, 210,210,2,seed+64);
        // the coats fill the pits and round off everything they lie on
        b.h += older*(.00030f + .0009f*b.m[1]) + on*(.00045f + .0006f*b.m[1] + .00016f*peel);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        bare(u, v, b, around, p);
        const float l = b.m[4], on = 1 - sst(-.010f,.014f,l), older = 1 - sst(under-.010f,under+.014f,l);
        const float cloud = fbm2(u,v, 6,6,5,seed+65), chalk = fbm2(u,v, 60,46,3,b.id+66), fine = fbm2(u,v, 420,420,2,seed+67);
        const float low = saturate(-around.edge/.0011f), deep = saturate(-around.relief/.0045f);
        const Vec3 soot = lerp(Vec3(1,1,1), Vec3(.64f,.60f,.55f), saturate(.60f*low + .60f*deep));
        const Vec3 white = mulv(Vec3(.800f,.780f,.725f)*(1 + .055f*cloud + .06f*chalk + .045f*fine + .03f*(rnd(b.id,61)-.5f)), soot);
        const Vec3 green = mulv(Vec3(.500f,.535f,.485f)*(1 + .10f*chalk + .08f*fine), soot);
        // what was under paint is cleaner, with a chalky film left on it
        p.c = lerp(p.c, Vec3(.74f,.66f,.59f), .16f + .20f*sst(under+.06f,under,l)); 
        p.c = lerp(lerp(p.c, green, older), white, on);
        p.c = p.c*(1 - .34f*sst(.022f,.006f,l)*(1-on));                                 // shadow of the edge
        const float yellow = sst(-.030f,-.004f,l)*on; p.c = mulv(p.c, lerp(Vec3(1,1,1), Vec3(.93f,.88f,.79f), yellow));
        p.r = lerpf(lerpf(p.r, .80f, older), .66f + .08f*chalk + .10f*low, on);
    }
};
} // namespace materials
