// What stands in the rooms and on the counters, seen from a step away: polished and plain
// wood, chrome, gold leaf, paper, linen, hide and pile cloth. All take the tint of the thing.
#pragma once
#include "rooms.h"

namespace materials {
// Walnut and mahogany under shellac: boards glued side by side, cathedral figure, pores.
struct Varnished {
    static constexpr int kBoards = 6;
    float L; int seed;
    Varnished(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float y = v*kBoards; const int board = wrapi((int)std::floor(y),kBoards), id = board*31 + 5 + seed*17; const float t = fr(y), e = L/kBoards*std::min(t,1-t);
        const float bow = (rnd(id,1)-.5f)*.8f + .5f, q = (t-bow)*2.2f, x = 6*q*q + 3.0f*noise2(u,v, 3,kBoards,id+2) + .7f*noise2(u,v, 8,24,id+3), r = x - std::floor(x);
        b.m[0] = r < .75f ? r/.75f : (1-r)/.25f; b.m[1] = sst(.30f,.62f, noise2(u,v, 70,620,id+4)); b.m[2] = noise2(u,v, 5,170,id+5); b.id = id;
        b.h = .00006f*b.m[2] - .00010f*b.m[1] + .0004f*fbm2(u,v, 3,4,3,seed+6) - .00022f*sst(.0006f,.0001f,e); b.m[3] = sst(.0005f,.0001f,e);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        Vec3 c = lerp(Vec3(.500f,.345f,.235f), Vec3(.440f,.290f,.190f), rnd(b.id,2))*(1 - .20f*b.m[0] + .10f*b.m[2]); c = c*(1 - .30f*b.m[1]);
        c = c*(1 + .09f*noise2(u,v, 22,6,b.id+7)*(rnd(b.id,8) > .5f ? 1.f : .3f)); c = c*(1 - .35f*b.m[3]);
        p.c = c; p.r = .26f + .06f*saturate(.5f+fbm2(u,v, 7,7,5,seed+20)) + .10f*b.m[1];
    }
};

// Pine and other cheap boards, sawn or planed once: knots with their eddies, pale and dark rings.
struct Softwood {
    static constexpr int kBoards = 7;
    float L; int seed;
    Softwood(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float y = v*kBoards; const int board = wrapi((int)std::floor(y),kBoards), id = board*29 + 7 + seed*19; const float t = fr(y), e = L/kBoards*std::min(t,1-t);
        float swirl = 0, knot = 0;
        for (int k = 0; k < 3; ++k) { const float ku = (k + .15f + .7f*rnd(id,10+k))/3, kv = .25f + .5f*rnd(id,20+k), size = .006f + .004f*rnd(id,30+k);
            const float dx = L*(fr(u-ku+.5f)-.5f), dy = L/kBoards*(t-kv), q = std::sqrt(dx*dx*.45f + dy*dy); swirl += 2.6f*std::exp(-q/(size*1.6f)); knot = std::max(knot, sst(size,size*.75f,std::sqrt(dx*dx*.8f+dy*dy))); }
        const float x = 7*t + 1.5f*noise2(u,v, 3,kBoards*2,id+2) + swirl + rnd(id,3), r = x - std::floor(x);
        b.m[0] = std::pow(r, 2.2f)*(1 - sst(.94f,1.f,r)); b.m[1] = noise2(u,v, 10,420,id+4); b.m[2] = knot; b.m[3] = sst(.0011f,.0003f,e); b.id = id;
        b.h = .00022f*b.m[0] + .00012f*b.m[1] + .0008f*(rnd(id,5)-.5f) - .0005f*knot - .0016f*b.m[3];
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        Vec3 c = lerp(Vec3(.735f,.585f,.400f), Vec3(.690f,.530f,.350f), rnd(b.id,2)); c = lerp(c, Vec3(.560f,.365f,.200f), .55f*b.m[0]); c = c*(1 + .07f*b.m[1] + .04f*fbm2(u,v, 5,5,4,seed+20));
        c = lerp(c, Vec3(.480f,.300f,.175f), .62f*b.m[2]); p.c = c*(1 - .55f*b.m[3]); p.r = .68f + .06f*b.m[1] - .06f*b.m[2];
    }
};

// Chrome and polished nickel: wiped every morning, so the only marks are the wiping.
struct Chrome {
    float L; int seed;
    Chrome(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const { using namespace kit; b.h = .00012f*fbm2(u,v, 5,5,3,seed+1) + .000006f*fbm2(u,v, 240,240,2,seed+2); }
    void dress(float u, float v, const kit::Body&, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float smear = sst(.10f,.50f, fbm2(u + .04f*noise2(u,v,5,5,seed+20), v, 22,7,5,seed+21)), pit = sst(.60f,.68f, fbm2(u,v, 70,70,3,seed+22));
        p.c = Vec3(.780f,.785f,.795f)*(1 - .05f*smear - .35f*pit); p.m = 1 - .6f*pit; p.r = .10f + .09f*smear + .40f*pit;
    }
};

// Gold leaf: squares of eight centimetres laid over red clay, one lap thicker than the next.
struct GoldLeaf {
    static constexpr int kN = 8;
    float L; int seed;
    GoldLeaf(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*kN + .10f*noise2(u,v, 9,9,seed+1), y = v*kN + .10f*noise2(u,v, 9,9,seed+2); const int i = wrapi((int)std::floor(x),kN), j = wrapi((int)std::floor(y),kN); const float d = L/kN*std::min(fr(x),fr(y));
        b.id = i*kN + j + 3; b.m[0] = sst(.006f,.004f,d); b.m[1] = sst(.46f,.56f, fbm2(u,v, 34,34,5,seed+3) + .10f*sst(.003f,.0f,d));
        b.h = .0006f*fbm2(u,v, 11,11,5,seed+4) + .00005f*b.m[0] - .00005f*b.m[1] + .00012f*std::pow(saturate(ridge2(u,v, 26,26,2,seed+5)),6.f);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        Vec3 c = lerp(Vec3(.880f,.690f,.340f), Vec3(.865f,.670f,.315f), rnd(b.id,2))*(1 + .025f*b.m[0] + .04f*fbm2(u,v, 16,16,4,seed+20)); c = lerp(c, Vec3(.560f,.290f,.150f), .60f*b.m[1]);
        p.c = c; p.m = 1 - .85f*b.m[1]; p.r = .27f + .05f*rnd(b.id,3) + .06f*saturate(.5f+fbm2(u,v, 20,20,4,seed+21)) + .30f*b.m[1];
    }
};

// Paper and card: felt marks of the press, fibres, the ghost of a fold.
struct Paper {
    float L; int seed;
    Paper(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float fold = std::pow(saturate(ridge2(u,v, 4,4,2,seed+1)), 60.f)*sst(.0f,.4f,noise2(u,v,3,3,seed+2));
        b.h = .00008f*fbm2(u,v, 150,150,3,seed+3) + .0010f*fbm2(u,v, 4,4,3,seed+4) + .00025f*fold; b.m[0] = fold; b.m[1] = noise2(u,v, 180,34,seed+5)*.5f + noise2(u,v, 34,180,seed+6)*.5f;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        p.c = Vec3(.830f,.820f,.790f)*(1 + .030f*b.m[1] + .025f*fbm2(u,v, 9,9,5,seed+20) - .05f*b.m[0]); p.r = .84f + .04f*fbm2(u,v, 12,12,3,seed+21);
    }
};

// Linen and cotton sheets: a loose weave with thick and thin threads, soft creases.
struct Linen {
    float L; int seed;
    Linen(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const int n = 220; const float x = u*n + .25f*noise2(u,v, 40,11,seed+1), y = v*n + .25f*noise2(u,v, 11,40,seed+2); const bool over = (((int)std::floor(x) + (int)std::floor(y)) & 1) != 0;
        const float thread = over ? std::sin(PI*fr(x)) : std::sin(PI*fr(y)), slub = over ? noise2(u,v, n,9,seed+3) : noise2(u,v, 9,n,seed+4);
        const float crease = noise2(u + .05f*noise2(u,v,4,4,seed+7),v, 11,3,seed+5)*sst(-.2f,.5f,noise2(u,v,3,3,seed+8));
        b.h = .00022f*thread*(1 + .5f*slub) + .0026f*fbm2(u,v, 4,3,4,seed+6) + .0012f*crease; b.m[0] = thread; b.m[1] = slub; b.m[2] = crease;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        p.c = Vec3(.800f,.792f,.770f)*(1 + .08f*(b.m[0]-.6f) + .06f*b.m[1] + .03f*b.m[2] + .02f*fbm2(u,v, 6,6,4,seed+20)); p.r = .92f + .02f*b.m[1];
    }
};

// Hide on a seat: pebbled grain, stretched smooth where people sit, creases at the sides.
struct Hide {
    float L; int seed;
    Hide(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const Cell c = cells(u + .003f*noise2(u,v,60,60,seed+1), v + .003f*noise2(u,v,60,60,seed+2), 150,150,seed+3,.95f); const float grain = saturate(1 - 1.6f*(c.dx*c.dx+c.dy*c.dy)), worn = sst(.05f,.35f,fbm2(u,v, 4,4,4,seed+4));
        const float crease = sst(.80f,.98f, ridge2(u + .02f*noise2(u,v,9,9,seed+8),v, 46,17,2,seed+5))*sst(.02f,.40f,noise2(u,v,5,5,seed+6));
        b.h = .00030f*grain*(1 - .75f*worn) + .0014f*fbm2(u,v, 5,5,3,seed+7) - .0007f*crease; b.m[0] = grain; b.m[1] = worn; b.m[2] = crease;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        p.c = Vec3(.560f,.530f,.500f)*(1 + .10f*(b.m[0]-.5f)*(1-b.m[1]) + .04f*b.m[1] - .12f*b.m[2] + .05f*fbm2(u,v, 12,12,4,seed+20)); p.r = .50f - .12f*b.m[1] + .14f*b.m[2] + .06f*(1-b.m[0]);
    }
};

inline void addGoods(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<Varnished>(varnished, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<Softwood>(softwood, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<Chrome>(chrome, wall(.002f, 0, Vec3(0,0,0), .8f)),
        kit::built<GoldLeaf>(goldleaf, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<Paper>(paper, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<Linen>(linen, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<Hide>(hide, wall(.004f, 0, Vec3(0,0,0), .8f)),
    });
}
} // namespace materials
