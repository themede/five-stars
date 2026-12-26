// Plain things there are miles of: kerbs, flat roofs, rendered walls, concrete blocks,
// plywood round a building site.
#pragma once
#include "stones.h"

namespace materials {
// Granite kerb. Eight courses in the tile, one stone to a course: the stones are as long
// as the tile and lie with their joints apart. NyEdges takes one course for each length.
// Struck by wheels and ploughs, its upper edge is rounded and scarred.
struct KerbStone {
    static constexpr int kRows = 8;
    float L; int seed;
    KerbStone(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float y = v*kRows; const int row = wrapi((int)std::floor(y),kRows), id = row*23 + 9 + seed*71; const float t = fr(y);
        const float joint = L*std::fabs(fr(u - hf(row,1,seed) + .5f) - .5f) + .0016f*fbm2(u,v, 40,60,3,seed+1);
        const float chip = sst(.36f,.60f, fbm2(u,v, 30,40,4,seed+2))*sst(.05f,.0f,joint);
        float h = .0016f*fbm2(u,v, 12,20,4,seed+3) + .00075f*fbm2(u,v, 130,130,3,seed+4) + .0004f*fbm2(u,v, 420,420,2,seed+5) - .0022f*std::pow(saturate(ridge2(u,v, 10,60,2,seed+6)),9.f)*sst(.0f,.5f,noise2(u,v,9,16,seed+7));
        h -= .0075f*(1-sst(.0015f,.0055f,joint - .010f*chip)); b.h = h; b.id = id; b.m[0] = 1-sst(.0010f,.0040f,joint - .010f*chip); b.m[1] = t;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const Cell g = cells(u,v, 520,520,seed+20); const float q = rnd(g.id,1);
        const Vec3 base = lerp(Vec3(.520f,.520f,.522f), Vec3(.555f,.535f,.515f), rnd(b.id,2))*(1 + .10f*(rnd(b.id,3)-.5f));
        Vec3 c = base*(q < .16f ? .60f : q < .52f ? .92f : q < .86f ? 1.08f : 1.20f);
        c = lerp(base, c, .75f)*(1 + .07f*fbm2(u,v, 12,30,4,seed+21) + .10f*sst(.0002f,.0012f,around.edge));
        c = lerp(c, Vec3(.300f,.290f,.275f), .85f*b.m[0]);
        p.c = c*(1 - kShade*saturate(-around.relief/.0030f)); p.r = .80f + .05f*fbm2(u,v, 60,60,3,seed+22);
    }
};

// A roof painted with aluminium against the heat, as half the tenements are: laps of felt
// under it, roller marks, and dull places where a summer of puddles stood.
struct SilverRoof {
    float L; int seed;
    SilverRoof(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    static constexpr int kLaps = 6;
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float y = v*kLaps + .10f*noise2(u,v, 5,kLaps,seed+1); const int lap = wrapi((int)std::floor(y),kLaps); const float t = fr(y)*L/kLaps;
        const float cross = L*(fr(u - hf(lap,1,seed) + .5f) - .5f), ooze = .010f + .008f*noise2(u,v, 60,kLaps,seed+2);
        const float blister = spots(u,v, 11,11,seed+3,.30f,.12f,.42f), wrinkle = std::pow(saturate(ridge2(u,v, 5,16,2,seed+4)), 7.f)*sst(.1f,.5f,noise2(u,v,6,8,seed+5));
        b.h = .0030f*sst(.0f,.006f,t)*(1 - t*kLaps/L) + .0020f*sst(ooze,.0f,t) + .0022f*sst(-.001f,.004f,cross)*sst(.4f,.0f,cross) + .0070f*(blister*blister*(3-2*blister)) + .0032f*wrinkle + .00035f*fbm2(u,v, 200,200,3,seed+6) + .0016f*fbm2(u,v, 7,7,3,seed+7);
        b.m[0] = sst(ooze,.0f,t); b.m[1] = t; b.m[2] = blister; b.m[3] = std::fabs(cross); b.id = lap;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float roll = .6f*noise2(u,v, 40,7,seed+20) + .4f*noise2(u,v, 9,34,seed+21), old = fbm2(u,v, 9,9,5,seed+22);
        Vec3 c = Vec3(.640f,.645f,.650f)*(1 + .06f*roll + .10f*old + .05f*fbm2(u,v, 260,260,2,seed+23) + .05f*(hf(b.id,2,seed)-.5f));
        c = lerp(c, Vec3(.470f,.465f,.450f), .45f*sst(.12f,.45f, fbm2(u,v, 12,12,4,seed+24)));
        const float bare = sst(.50f,.58f, fbm2(u,v, 44,44,4,seed+25) + .10f*b.m[0]); c = lerp(c, Vec3(.330f,.326f,.320f), .75f*bare);
        p.c = c*(1 - kShade*saturate(-around.relief/.0040f)); p.r = .52f + .12f*old + .25f*bare;
    }
};

// Roof ballast: river gravel shovelled over the felt, thin in places.
struct Ballast {
    float L; int seed;
    Ballast(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        float best = -.004f + .0006f*fbm2(u,v,200,200,2,seed+1); int id = 0; float lit = 0;
        static const float mm[3] = { 46.f, 30.f, 17.f }, share[3] = { .62f, .84f, .92f };
        const float thin = fbm2(u,v, 7,7,4,seed+2);
        for (int k = 0; k < 3; ++k) {
            const int n = (int)std::lround(L*1000/mm[k]);
            const Cell c = cells(u + .20f/n*noise2(u,v,2*n,2*n,seed+3+k), v + .20f/n*noise2(u,v,2*n,2*n,seed+6+k), n,n,seed+9+k,.9f);
            if (rnd(c.id,1) > share[k] - .5f*sst(.15f,.5f,thin)) continue;
            const float r = .34f + .18f*rnd(c.id,4), a = rnd(c.id,6)*TWO_PI, sx = .75f + .25f*rnd(c.id,7), X = c.dx*std::cos(a) + c.dy*std::sin(a), Y = (c.dy*std::cos(a) - c.dx*std::sin(a))/sx, q = (X*X+Y*Y)/(r*r);
            if (q >= 1) continue;
            const float up = mm[k]*.001f*(.16f + .34f*std::sqrt(1-q)) + .003f*rnd(c.id,8)*(1-k*.3f); if (up > best) { best = up; id = c.id; lit = std::sqrt(1-q); }
        }
        b.h = best; b.id = id; b.m[0] = id ? 1.f : 0.f; b.m[1] = lit;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 stone[6] = { Vec3(.450f,.440f,.425f), Vec3(.520f,.505f,.480f), Vec3(.575f,.548f,.505f), Vec3(.615f,.598f,.570f), Vec3(.555f,.505f,.450f), Vec3(.675f,.660f,.635f) };
        Vec3 c = ramp(stone, rnd(b.id,2))*(1 + .10f*fbm2(u,v, 180,180,3,b.id+3) + .06f*(b.m[1]-.5f));
        c = lerp(Vec3(.300f,.294f,.286f), c, b.m[0]);
        p.c = c*(1 - .7f*kShade*saturate(-around.relief/.0100f)); p.r = lerpf(.93f, .74f + .10f*rnd(b.id,5), b.m[0]);
    }
};

// Stucco thrown on with a brush of twigs and painted over: the rendered houses.
struct Stucco {
    float L; int seed;
    Stucco(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float a = spots(u,v, 170,170,seed+1,.70f,.22f,.52f), c = spots(u,v, 95,95,seed+2,.55f,.20f,.50f), sweep = noise2(u,v, 9,7,seed+3);
        const float crack = .30f*std::pow(saturate(ridge2(u,v, 5,5,4,seed+4)), 40.f)*sst(-.2f,.5f, noise2(u,v,5,5,seed+5));
        b.h = .0014f*std::sqrt(std::max(a,0.f)) + .0026f*std::sqrt(std::max(c,0.f)) + .0020f*sweep + .0005f*fbm2(u,v, 300,300,2,seed+6) - .0024f*crack;
        b.m[0] = std::max(a,c); b.m[1] = crack;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.735f,.728f,.710f)*(1 + .06f*fbm2(u,v, 6,6,5,seed+20) + .05f*(b.m[0]-.4f) + .05f*fbm2(u,v, 280,280,2,seed+21));
        c = c*(1 - .40f*b.m[1]); p.c = c*(1 - 1.1f*kShade*saturate(-around.relief/.0028f)); p.r = .86f + .05f*fbm2(u,v, 40,40,3,seed+22);
    }
};

// Concrete blocks sixteen inches by eight, painted or not: garages, yards, back walls.
struct CinderBlock {
    static constexpr int kCols = 6, kRows = 12;
    float L; int seed; kit::Scattered tone;
    CinderBlock(Tile spec, int, int s) : L(spec.metres), seed(s), tone(std::vector<int>(kRows, kCols), s+3) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float y = v*kRows; const int row = wrapi((int)std::floor(y),kRows); const float x = u*kCols + (row&1 ? .5f : 0); const int col = wrapi((int)std::floor(x),kCols), id = row*kCols + col + 5 + seed*89;
        const float ex = L/kCols*std::min(fr(x),1-fr(x)), ey = L/kRows*std::min(fr(y),1-fr(y)), d = std::min(ex,ey) - .0050f + .0011f*fbm2(u,v, 90,90,3,seed+1);
        const float pore = spots(u,v, 330,330,seed+2,.34f,.12f,.48f), big = spots(u,v, 120,120,seed+4,.10f,.10f,.40f);
        float h = .0022f*(rnd(id,1)-.5f) + arris(d,.0030f) - .0018f*sst(0.f,.7f,pore) - .0030f*sst(0.f,.7f,big) + .0006f*fbm2(u,v, 260,260,3,seed+5);
        const float bed = -.0034f - .0022f*saturate(1 - std::fabs(d+.005f)/.005f) + .0004f*fbm2(u,v,200,200,2,seed+6);
        if (d < 0) h += 3*d; b.h = std::max(h,bed); b.id = id; b.m[0] = sst(-.0002f,.0008f,h-bed); b.m[1] = std::max(pore,big); b.m[2] = tone(row,col);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.560f,.555f,.540f)*(.94f + .12f*b.m[2] + .07f*fbm2(u,v, 9,9,4,seed+20) + .08f*fbm2(u,v, 300,300,2,seed+21));
        const float q = rnd(cells(u,v,420,420,seed+22).id,1); c = c*(q < .15f ? .82f : q > .88f ? 1.12f : 1.f); c = c*(1 - .34f*sst(.1f,.7f,b.m[1]));
        c = lerp(Vec3(.500f,.492f,.470f)*(1+.10f*fbm2(u,v,240,240,2,seed+23)), c, b.m[0]);
        p.c = c*(1 - kShade*saturate(-around.relief/.0035f)); p.r = .89f + .06f*fbm2(u,v, 30,30,4,seed+24) + .03f*b.m[1];
    }
};

// Hoarding: sheets of plywood four feet by eight, painted once, cut at the joints and
// screwed to posts. The grain of the face comes through the paint.
struct Hoarding {
    float L; int seed;
    Hoarding(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        v = 1 - v; const int col = (int)std::floor(u*2) & 1; const float x = L/2*std::min(fr(u*2),1-fr(u*2)), w = fr(v + .04f), y = L*std::min(w,1-w), d = std::min(x,y) + .0010f*fbm2(u,v,40,40,3,seed+1);
        const int id = col*7 + 3 + seed*47; const float ring = timber_ring(u,v,id), grain = noise2(u,v, 300,5,id+2)*.6f + .4f*noise2(u,v, 700,14,id+3);
        float screw = 0; for (int i = 0; i < 5; ++i) for (float e : { .030f, L/2-.030f }) { const float dx = fr(u*2)*L/2 - e, dy = L*(v - (i+.5f)/5); screw = std::max(screw, sst(.0060f,.0042f,std::sqrt(dx*dx+dy*dy))); }
        const float split = sst(.88f,1.f,ridge2(u,v, 60,2,2,id+4))*sst(.18f,.50f,fbm2(u,v, 14,4,3,id+5));
        b.h = .0030f*(rnd(id,1)-.5f)*(fr(u*2)-.5f) + .0025f*noise2(u,v,3,2,seed+6) + .00022f*grain - .00030f*(1-ring) - .0009f*split - .0010f*screw - .0100f*(1-sst(.0010f,.0030f,d));
        b.id = id; b.m[0] = ring; b.m[1] = grain; b.m[2] = split; b.m[3] = screw; b.m[4] = d;
    }
    static float timber_ring(float u, float v, int id) {
        using namespace kit; const float x = 13*u + 2.4f*noise2(u,v, 5,2,id+8) + .7f*noise2(u,v, 12,4,id+9), t = x - std::floor(x); return t < .7f ? t/.7f : (1-t)/.3f;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        v = 1 - v;
        Vec3 c = Vec3(.700f,.698f,.690f)*(1 + .05f*(rnd(b.id,2)-.5f) + .055f*(b.m[0]-.5f) + .05f*b.m[1] + .05f*noise2(u,v, 34,5,seed+20));
        const float raw = std::max(b.m[2], sst(.56f,.62f, fbm2(u,v, 34,16,4,seed+21) + .30f*sst(.020f,.0f,b.m[4])));
        c = lerp(c, Vec3(.560f,.450f,.320f)*(1+.12f*b.m[1]), .85f*raw); c = lerp(c, Vec3(.330f,.300f,.270f), .8f*b.m[3]);
        c = c*(1 - .80f*(1-sst(.0008f,.0030f,b.m[4])));
        p.c = c*(1 - kShade*saturate(-around.relief/.0025f)); p.r = lerpf(.62f + .07f*fbm2(u,v, 12,8,4,seed+22) + .03f*b.m[1], .88f, raw);
    }
};

inline void addWorks(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<KerbStone>(kerbstone, wall(.012f, 0, Vec3(0,0,0), .8f)),
        kit::built<SilverRoof>(silverroof, wall(.020f, 0, Vec3(0,0,0), .8f)),
        kit::built<Ballast>(ballast, wall(.020f, 0, Vec3(0,0,0), .8f)),
        kit::built<Stucco>(stucco, wall(.010f, 0, Vec3(0,0,0), .8f)),
        kit::built<CinderBlock>(cinderblock, wall(.010f, 0, Vec3(0,0,0), .8f)),
        kit::built<Hoarding>(hoarding, wall(.010f, 0, Vec3(0,0,0), .8f)),
    });
}
} // namespace materials
