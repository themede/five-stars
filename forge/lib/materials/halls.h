// What the rooms and halls are floored and lined with, and the last of the small things:
// polished concrete, two marbles, quarry tiles, a figured carpet, new copper, rubber, straw, baize, wainscot.
#pragma once
#include "coats.h"

namespace materials {
// Concrete poured and ground smooth: clouds, hair cracks, a saw cut every 1.8 m.
struct Screed {
    float L; int seed; kit::Plane crack;
    Screed(Tile spec, int size, int s) : L(spec.metres), seed(s), crack(size) {
        std::fill(crack.v.begin(), crack.v.end(), -1.f);
        for (int i = 0; i < 5; ++i) kit::stroke(crack, L, L*kit::rnd(s+i,1), L*kit::rnd(s+i,2), 6.28f*kit::rnd(s+i,3), .5f + .6f*kit::rnd(s+i,4), .0009f, .16f, s*7+i, 1, .010f);
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*2, y = v*2, cut = L/2*std::min(std::min(fr(x),1-fr(x)), std::min(fr(y),1-fr(y))) - .0022f, c = crack.sample(u,v);
        b.h = .0004f*fbm2(u,v, 7,7,4,seed+1) - .0028f*sst(.0006f,-.0006f,cut) - .0006f*sst(-.0006f,.0004f,c); b.m[0] = sst(.0006f,-.0006f,cut); b.m[1] = sst(-.0008f,.0004f,c); b.id = wrapi((int)std::floor(x),2)*2 + wrapi((int)std::floor(y),2) + 9;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float cloud = fbm2(u + .05f*noise2(u,v,7,7,seed+9),v, 9,9,6,seed+20), sand = cells(u,v, 700,700,seed+21).d1;
        Vec3 c = Vec3(.560f,.552f,.535f)*(1 + .13f*cloud + .05f*(rnd(b.id,2)-.5f) - .05f*sst(.30f,.10f,sand)); c = lerp(c, Vec3(.250f,.243f,.232f), .75f*std::max(b.m[0], .7f*b.m[1]));
        p.c = c; p.r = lerpf(.36f + .10f*saturate(.5f+cloud), .85f, std::max(b.m[0],b.m[1]));
    }
};

// Polished stone in slabs. Black: a net of white and gold threads. Green: broken and healed again, serpentine.
template<bool Green> struct DarkMarble {
    static constexpr int kN = 2;
    float L; int seed;
    DarkMarble(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*kN, y = v*kN, e = L/kN*std::min(std::min(fr(x),1-fr(x)), std::min(fr(y),1-fr(y))) - .0008f;
        b.id = wrapi((int)std::floor(x),kN)*3 + wrapi((int)std::floor(y),kN) + 5; b.h = arris(e,.0010f)*.7f; b.m[0] = sst(-.0002f,.0003f,e);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float U = u + .37f*rnd(b.id,1), V = v + .37f*rnd(b.id,2), wu = U + .06f*noise2(U,V, 5,5,seed+1) + .018f*noise2(U,V, 17,17,seed+2), wv = V + .06f*noise2(U,V, 5,5,seed+3); Vec3 c;
        const float veil = .45f + .55f*sst(-.35f,.45f, noise2(U,V, 7,7,seed+5));
        if (Green) {
            const Cell k = cells(wu,wv, 23,23,seed+6); const float seam = sst(.10f,.0f,k.d2-k.d1);
            static const Vec3 stones[4] = { Vec3(.180f,.280f,.232f), Vec3(.200f,.308f,.255f), Vec3(.165f,.258f,.216f), Vec3(.220f,.332f,.276f) };
            c = ramp(stones, rnd(k.id,3))*(1 + .22f*fbm2(wu,wv, 30,30,5,seed+7)); c = lerp(c, Vec3(.560f,.650f,.590f), (.45f*seam + .28f*sst(.93f,1.f,ridge2(wu,wv,14,14,4,seed+8)))*veil);
        } else {
            c = Vec3(.178f,.175f,.180f)*(1 + .12f*fbm2(wu,wv, 14,14,5,seed+7)); const float a = sst(.955f,.997f, ridge2(wu,wv, 13,10,4,seed+8)), d = sst(.965f,.998f, ridge2(wu,wv, 21,16,4,seed+9));
            c = lerp(c, Vec3(.640f,.622f,.590f), .70f*a*veil); c = lerp(c, Vec3(.560f,.420f,.240f), .65f*d*(1-.6f*veil));
        }
        p.c = lerp(Vec3(.070f,.070f,.070f), c, b.m[0]); p.r = lerpf(.60f, .17f + .05f*fbm2(u,v, 8,8,4,seed+22), b.m[0]);
    }
};

// Clay tiles 15 cm square, pressed and hard burnt; kitchens, bakeries, bathhouses.
struct QuarryTile {
    static constexpr int kN = 8;
    float L; int seed; kit::Scattered tone;
    QuarryTile(Tile spec, int, int s) : L(spec.metres), seed(s), tone(std::vector<int>(kN,kN), s+3) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*kN, y = v*kN; const int i = wrapi((int)std::floor(x),kN), j = wrapi((int)std::floor(y),kN), id = j*kN + i + 11 + seed*61; const float cell = L/kN;
        const float e = cell*std::min(std::min(fr(x),1-fr(x)), std::min(fr(y),1-fr(y))) - .0032f + .0006f*fbm2(u,v, 60,60,3,seed+1), lean = .0011f*((fr(x)-.5f)*(rnd(id,4)-.5f) + (fr(y)-.5f)*(rnd(id,5)-.5f));
        const float bed = -.0026f + .0004f*fbm2(u,v, 200,200,2,seed+2); b.h = std::max(bed, arris(e,.0028f) + .0008f*(rnd(id,1)-.5f) + lean + .00016f*fbm2(u,v, 130,130,3,seed+3) + (e < 0 ? 3*e : 0.f)); b.id = id; b.m[0] = sst(-.0002f,.0006f,b.h-bed); b.m[1] = tone(j,i);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 clay[4] = { Vec3(.480f,.240f,.174f), Vec3(.500f,.252f,.182f), Vec3(.520f,.266f,.192f), Vec3(.490f,.252f,.190f) };
        Vec3 c = ramp(clay, b.m[1])*(1 + .08f*fbm2(u,v, 40,40,4,b.id+3) + .05f*sst(.0001f,.0008f,around.edge)); c = lerp(Vec3(.400f,.385f,.360f)*(1 + .10f*fbm2(u,v,60,60,3,seed+20)), c, b.m[0]);
        p.c = c; p.r = lerpf(.92f, .52f + .06f*fbm2(u,v, 12,12,3,seed+21), b.m[0]);
    }
};

// A hotel's carpet: a figure in two shades of whatever colour the house has; tufts in rows.
struct FigureCarpet {
    float L; int seed;
    FigureCarpet(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    static float figure(float u, float v) {
        using namespace kit;
        float on = 0; const float n = 3;
        for (int k = 0; k < 2; ++k) {
            const float x = fr(u*n + .5f*k) - .5f, y = fr(v*n + .5f*k) - .5f, r = std::sqrt(x*x + y*y), a = std::atan2(y,x);
            const float petals = .15f + .055f*std::cos(8*a), ring = std::fabs(r - .235f) - .012f; on = std::max(on, std::max(sst(.010f,-.010f, r - petals)*(1 - sst(.008f,-.008f, std::fabs(r - .070f) - .014f)), k ? 0.f : sst(.008f,-.008f, ring)));
        }
        const float x = fr(u*n)-.5f, y = fr(v*n)-.5f, lattice = std::fabs(std::fabs(x) + std::fabs(y) - .5f) - .018f; return std::max(on, sst(.010f,-.010f, lattice));
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float tufts = std::fabs(std::sin(3.14159f*u*190))*std::fabs(std::sin(3.14159f*v*150)); b.m[0] = figure(u,v); b.m[1] = tufts;
        b.h = .0016f*tufts + .0006f*fbm2(u,v, 220,220,2,seed+1) + .0010f*fbm2(u,v, 4,4,4,seed+2) + .0006f*b.m[0];
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float q = rnd(cells(u,v, 190,150,seed+20,.2f).id,1); Vec3 c = lerp(Vec3(.400f,.392f,.384f), Vec3(.640f,.610f,.545f), b.m[0]*(.86f + .14f*q));
        p.c = c*(.74f + .34f*b.m[1])*(1 + .10f*(q-.5f) + .05f*fbm2(u,v, 5,5,5,seed+21)); p.r = .90f + .07f*b.m[1] - .04f*b.m[0];
    }
};

// Copper somebody polishes: kettles, stills, the top of a bar. Brown where the hand does not go.
struct BrightCopper {
    float L; int seed;
    BrightCopper(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const Cell c = cells(u,v, 26,26,seed+1); b.h = .0006f*sst(0.f,.7f,c.d1) + .00002f*fbm2(u,v, 200,200,2,seed+2); b.m[0] = c.d1; b.id = c.id;      // the marks of the planishing hammer
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float dull = sst(-.10f,.60f, fbm2(u,v, 13,13,5,seed+20)), spot = spots(u,v, 60,60,seed+21, .10f, .08f,.26f), line = sst(.93f,1.f, ridge2(u,v, 5,60,2,seed+22));
        Vec3 c = lerp(Vec3(.925f,.560f,.400f), Vec3(.720f,.395f,.265f), .45f*dull)*(1 + .03f*(rnd(b.id,2)-.5f)); c = lerp(c, Vec3(.480f,.260f,.190f), .4f*sst(.1f,.7f,spot)); p.c = c*(1 + .03f*line); p.m = 1; p.r = .20f + .20f*dull + .10f*line + .25f*sst(.1f,.7f,spot);
    }
};

// Black rubber: tyres, mats, hoses, the edge of a counter. Fine ribs, a bloom of grey.
struct Rubber {
    float L; int seed;
    Rubber(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const { using namespace kit; const float rib = .5f + .5f*std::cos(6.2831853f*v*48); b.h = .0006f*sst(.25f,.75f,rib) + .00010f*fbm2(u,v, 160,160,3,seed+1); b.m[0] = rib; }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float bloom = sst(-.10f,.55f, fbm2(u,v, 7,7,5,seed+20)); p.c = lerp(Vec3(.192f,.192f,.195f), Vec3(.250f,.246f,.240f), .5f*bloom)*(1 - .16f*(1-sst(.2f,.6f,b.m[0]))); p.r = .74f + .14f*bloom;
    }
};

// Straw, cane, wicker: strips over and under.
struct Wicker {
    static constexpr int kN = 16;
    float L; int seed;
    Wicker(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*kN, y = v*kN*2; const int i = wrapi((int)std::floor(x),kN), j = wrapi((int)std::floor(y),kN*2); const bool over = ((i + j) & 1) != 0; const float a = fr(x), c = fr(y);
        const float strip = std::sqrt(std::max(0.f, 1 - sq(2*c-1))), bow = std::sin(3.14159f*a), stake = std::sqrt(std::max(0.f, 1 - sq((a-.5f)/.22f)));
        const float weft = over ? .0018f*bow + .0009f*strip : -.0005f + .0009f*strip - .0012f*bow, warp = .0008f*stake; const bool top = weft > warp || std::fabs(a-.5f) > .22f;
        b.h = std::max(weft, stake > 0 ? warp : -.01f) + .00020f*noise2(u,v, top ? 12 : 200, top ? 260 : 12, seed+1); b.id = (top ? j*3 + 7 : i*5 + 501) + seed*17; b.m[0] = top ? strip : stake; b.m[1] = top ? 1.f : 0.f;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = lerp(Vec3(.700f,.560f,.350f), Vec3(.560f,.420f,.245f), rnd(b.id,2))*(1 + .12f*noise2(u,v, b.m[1] > .5f ? 14 : 180, b.m[1] > .5f ? 220 : 14, seed+20)); p.c = c*(.62f + .38f*b.m[0])*(1 - 2.2f*kShade*saturate(-around.relief/.0014f)); p.r = .84f - .16f*b.m[0];
    }
};

// Boards on edge with a bead between: the lower half of a wall, painted many times.
struct Wainscot {
    static constexpr int kN = 14;
    float L; int seed;
    Wainscot(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*kN + .02f*noise2(u,v, 4,2,seed+1); const int i = wrapi((int)std::floor(x),kN); const float d = L/kN*fr(x), W = L/kN;
        const float bead = std::fabs(d - .0085f) - .0040f, groove = std::min(d, W-d); float h = bead < 0 ? .0022f*std::sqrt(std::max(0.f, 1 - sq((d-.0085f)/.0040f))) - .0006f : 0.f; h -= .0030f*sst(.0022f,.0004f,groove) + .0022f*sst(.0012f,.0002f,std::fabs(d-.0138f));
        const float runs = std::pow(saturate(.5f + .5f*noise2(u,v, 80,5,seed+2)), 6.f), chip = sst(.52f,.545f, fbm2(u,v, 30,22,5,seed+3));
        b.h = h + .00020f*fbm2(u,v, 90,8,3,seed+4) + .00030f*runs - .00045f*chip; b.id = i + 3 + seed*13; b.m[0] = chip;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.780f,.772f,.750f)*(1 + .03f*(rnd(b.id,2)-.5f) + .03f*fbm2(u,v, 5,5,5,seed+20)); c = lerp(c, Vec3(.560f,.500f,.410f), .8f*b.m[0]); p.c = c*(1 - 1.6f*kShade*saturate(-around.relief/.0016f)); p.r = .46f + .06f*fbm2(u,v, 30,14,3,seed+21) + .25f*b.m[0];
    }
};

// Limestone cut to a shape and rubbed: a column, a sill, a step. No joints: the piece is the stone.
struct DressedStone {
    float L; int seed;
    DressedStone(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float pit = spots(u,v, 150,150,seed+1, .16f, .06f,.30f), tool = noise2(u + .10f*v,v, 34,420,seed+2), shell = spots(u,v + .02f*noise2(u,v,30,30,seed+3), 60,110,seed+4, .10f, .10f,.34f);
        b.h = .00022f*fbm2(u,v, 260,260,2,seed+5) + .00012f*tool - .0011f*sst(.1f,.7f,pit) + .00025f*sst(.1f,.6f,shell); b.m[0] = pit; b.m[1] = shell; b.m[2] = tool;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float bed = fbm2(u,v, 5,16,5,seed+20), grain = noise2(u,v, 520,520,seed+21), rust = sst(.30f,.62f, fbm2(u,v, 9,13,5,seed+22));
        Vec3 c = Vec3(.690f,.668f,.618f)*(1 + .055f*bed + .035f*grain + .02f*b.m[2]); c = lerp(c, Vec3(.690f,.610f,.490f), .22f*rust); c = lerp(c, Vec3(.755f,.742f,.705f), .45f*sst(.1f,.6f,b.m[1])); c = lerp(c, Vec3(.430f,.405f,.360f), .55f*sst(.1f,.7f,b.m[0]));
        p.c = c*(1 + .04f*clampf(around.edge/.0003f,-1,1)); p.r = .78f + .06f*bed;
    }
};

// Wood somebody painted with a brush, more than once: the hairs of the brush along the piece, the grain under them.
struct BrushPaint {
    float L; int seed;
    BrushPaint(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float w = v + .004f*noise2(u,v, 5,9,seed+1), hair = noise2(u,w, 9,230,seed+2) + .6f*noise2(u,w, 17,410,seed+3), grain = noise2(u,w, 6,70,seed+4), chip = sst(.58f,.60f, fbm2(u,v, 22,34,5,seed+5)), drip = sst(.80f,.95f, noise2(u,v, 26,60,seed+6));
        b.h = .00016f*hair + .00012f*grain + .00022f*drip - .00040f*chip; b.m[0] = chip; b.m[1] = hair;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.780f,.776f,.764f)*(1 + .030f*fbm2(u,v, 7,12,5,seed+20) + .018f*b.m[1]); c = lerp(c, Vec3(.590f,.505f,.400f), .75f*b.m[0]); p.c = c*(1 + .05f*clampf(around.edge/.0003f,-1,1)); p.r = .42f + .05f*b.m[1] + .28f*b.m[0];
    }
};

inline void addHalls(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<Screed>(screed, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<DarkMarble<false>>(blackmarble, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<DarkMarble<true>>(greenmarble, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<QuarryTile>(quarrytile, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<FigureCarpet>(figurecarpet, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<BrightCopper>(brightcopper, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<Rubber>(blackrubber, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<Wicker>(wicker, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<Wainscot>(wainscot, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<DressedStone>(dressedstone, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<BrushPaint>(brushpaint, wall(.004f, 0, Vec3(0,0,0), .8f)),
    });
}
} // namespace materials
