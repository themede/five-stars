// Floors, boards and cloths a room is known by: strip oak, a woven rug, baize, a blackboard, sacking,
// two coloured marbles, plywood and tarpaulin.
#pragma once
#include "halls.h"

namespace materials {
// Oak strips 57 mm wide, laid with broken joints, varnished and walked on. The length runs along u.
struct FloorStrip {
    static constexpr int kRows = 28;
    float L; int seed;
    FloorStrip(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float y = v*kRows, W = L/kRows; const int row = wrapi((int)std::floor(y),kRows); const float t = fr(y);
        // Two to three strips a row, their ends where the row says.
        float ends[3]; const int n = 2 + (rnd(row*13+seed,1) > .45f); const float shift = rnd(row*7+seed,2); for (int i = 0; i < n; ++i) ends[i] = fr(shift + ((float)i + .55f*(rnd(row*31+i+seed,3)-.5f))/(float)n);
        float left = 9, right = 9; int id = 0; for (int i = 0; i < n; ++i) { const float a = fr(u-ends[i]), c = fr(ends[i]-u); if (a < left) left = a, id = row*5 + i + 11 + seed*97; right = std::min(right, c); }
        const float e = std::min(W*std::min(t,1-t), L*std::min(left,right)), lift = .00030f*(rnd(id,4)-.5f), cup = .00016f*sq(2*t-1);
        const float bow = rnd(id,5)*1.6f - .3f, x = 5*sq((t-bow)*1.3f) + 1.6f*noise2(u,v, 4,kRows,id+2) + 3.2f*rnd(id,6), r = fr(x);
        b.m[0] = r < .7f ? r/.7f : (1-r)/.3f; b.m[1] = sst(.25f,.60f, noise2(u,v, 90,900,id+4)); b.m[2] = sst(.0007f,.0001f,e); b.id = id;
        b.h = lift + cup - .00010f*b.m[1] - .0011f*sst(.0009f,.0001f,e) + .00004f*noise2(u,v, 30,600,id+5);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        static const Vec3 oak[4] = { Vec3(.610f,.440f,.290f), Vec3(.560f,.395f,.250f), Vec3(.640f,.475f,.320f), Vec3(.520f,.360f,.225f) };
        Vec3 c = ramp(oak, rnd(b.id,1))*(1 - .13f*b.m[0]); c = c*(1 - .20f*b.m[1]); const float worn = sst(-.05f,.55f, fbm2(u,v, 5,5,5,seed+20)); c = lerp(c, c*1.10f + Vec3(.02f,.022f,.024f), .5f*worn); c = c*(1 - .55f*b.m[2]);
        p.c = c; p.r = .33f + .16f*worn + .08f*b.m[1] + .25f*b.m[2];
    }
};

// The field of a woven rug: rows of octagons and small stars, knots in rows, the dye in stripes. Near mid grey: the room gives the colour.
struct RugField {
    float L; int seed;
    RugField(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    static float step8(float x) { return (std::floor(x*9) + .5f)/9; }        // a weaver has no curves
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float n = 4, X = step8(std::fabs(fr(u*n)-.5f)*2), Y = step8(std::fabs(fr(v*n)-.5f)*2), oct = std::max(std::max(X,Y), (X+Y)*.70f), X2 = step8(std::fabs(fr(u*n+.5f)-.5f)*2), Y2 = step8(std::fabs(fr(v*n+.5f)-.5f)*2), star = std::min(std::max(X2,Y2) + .5f*std::min(X2,Y2), 1.f);
        int k = 0; if (oct < .80f) k = 1; if (oct < .66f) k = 2; if (oct < .44f) k = (X+Y) < .34f ? 1 : 3; if (oct < .12f) k = 3; if (star < .50f) k = 3; if (star < .28f) k = 1;
        const float knots = std::fabs(std::sin(3.14159f*u*240))*std::fabs(std::sin(3.14159f*v*200)); b.id = k; b.m[0] = knots; b.h = .0014f*knots + .0008f*fbm2(u,v, 200,170,2,seed+1);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        static const Vec3 wool[4] = { Vec3(.470f,.462f,.455f), Vec3(.300f,.300f,.310f), Vec3(.640f,.615f,.560f), Vec3(.520f,.500f,.480f) };
        const float dye = noise2(u,v, 3,60,seed+20), q = rnd(cells(u,v, 240,200,seed+21,.2f).id,1); p.c = wool[b.id & 3]*(.76f + .32f*b.m[0])*(1 + .05f*dye + .08f*(q-.5f)); p.r = .88f + .08f*b.m[0];
    }
};

// Baize, felt: pressed wool, hairs every way.
struct Baize {
    float L; int seed;
    Baize(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const { using namespace kit; const float a = noise2(u,v, 60,300,seed+1), c = noise2(u,v, 300,60,seed+2), d = fbm2(u,v, 210,210,2,seed+3); b.m[0] = std::max(a,c); b.h = .00030f*b.m[0] + .00030f*d; }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit; p.c = Vec3(.500f,.500f,.495f)*(1 + .10f*b.m[0] + .035f*fbm2(u,v, 6,6,5,seed+20)); p.r = .93f + .04f*b.m[0];
    }
};

// A blackboard wiped with a dry cloth: the haze of old chalk in sweeps, words that did not quite go.
struct SlateBoard {
    float L; int seed; kit::Plane marks;
    SlateBoard(Tile spec, int size, int s) : L(spec.metres), seed(s), marks(size) {
        std::fill(marks.v.begin(), marks.v.end(), -1.f);
        for (int i = 0; i < 46; ++i) kit::stroke(marks, L, L*kit::rnd(s+i,1), L*kit::rnd(s+i,2), 6.28f*kit::rnd(s+i,3), .05f + .10f*kit::rnd(s+i,4), .0016f, .5f, s*7+i, 1, .006f);
    }
    void shape(float u, float v, kit::Body& b) const { using namespace kit; b.m[0] = marks.sample(u,v); b.h = .00010f*fbm2(u,v, 300,300,2,seed+1); }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float w = v + .05f*noise2(u,v, 3,2,seed+2), sweep = sst(-.45f,.75f, noise2(u,w, 4,11,seed+20) + .35f*noise2(u,w, 7,90,seed+24)), dust = .5f + .5f*noise2(u,v, 330,330,seed+21), ghost = sst(-.0022f,.0004f, b.m[0]);
        Vec3 c = lerp(Vec3(.205f,.215f,.212f), Vec3(.345f,.353f,.347f), .30f*sweep*(.6f + .5f*dust)); p.c = lerp(c, Vec3(.520f,.525f,.515f), .22f*ghost*dust); p.r = .74f + .10f*sweep;
    }
};

// Sacking: thick threads, thin threads, gaps.
struct Burlap {
    static constexpr int kN = 40;
    float L; int seed;
    Burlap(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*kN + .10f*noise2(u,v, 8,3,seed+1), y = v*kN + .10f*noise2(u,v, 3,8,seed+2); const int i = wrapi((int)std::floor(x),kN), j = wrapi((int)std::floor(y),kN); const bool over = ((i+j)&1) != 0;
        const float wa = .30f + .14f*rnd(i+seed,3), wb = .30f + .14f*rnd(j+seed,4), a = std::fabs(fr(x)-.5f)/wa, c = std::fabs(fr(y)-.5f)/wb, A = std::sqrt(std::max(0.f,1-a*a)), C = std::sqrt(std::max(0.f,1-c*c)), up = .5f*std::sin(3.14159f*fr(y)), across = .5f*std::sin(3.14159f*fr(x));
        const float warp = A > 0 ? A*.6f + (over ? up : -up) : -.7f, weft = C > 0 ? C*.6f + (over ? -across : across) : -.7f; const bool top = warp > weft; b.m[0] = std::max(warp,weft); b.m[1] = top ? 1.f : 0.f; b.id = top ? i + 100 : j + 300; b.h = .0009f*b.m[0] + .00012f*noise2(u,v, top ? 500 : 60, top ? 60 : 500, seed+5);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float k = saturate(.55f + .5f*b.m[0]), fibre = noise2(u,v, b.m[1] > .5f ? 420 : 50, b.m[1] > .5f ? 50 : 420, seed+20); Vec3 c = lerp(Vec3(.610f,.500f,.350f), Vec3(.540f,.430f,.290f), rnd(b.id,1))*(.55f + .50f*k)*(1 + .10f*fibre); p.c = c; p.r = .92f;
    }
};

// Marble with colour. Siena: yellow, violet threads. Rose: pink, cloudy, white seams.
template<bool Rose> struct WarmMarble {
    static constexpr int kN = 2;
    float L; int seed;
    WarmMarble(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*kN, y = v*kN, e = L/kN*std::min(std::min(fr(x),1-fr(x)), std::min(fr(y),1-fr(y))) - .0008f; b.id = wrapi((int)std::floor(x),kN)*3 + wrapi((int)std::floor(y),kN) + 7; b.h = arris(e,.0010f)*.7f; b.m[0] = sst(-.0002f,.0003f,e);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float U = u + .41f*rnd(b.id,1), V = v + .41f*rnd(b.id,2), wu = U + .05f*noise2(U,V, 7,7,seed+1) + .016f*noise2(U,V, 19,19,seed+2), wv = V + .05f*noise2(U,V, 7,7,seed+3), cloud = fbm2(wu,wv, 12,12,6,seed+7); Vec3 c;
        if (Rose) { c = lerp(Vec3(.660f,.440f,.390f), Vec3(.760f,.590f,.540f), saturate(.5f + .8f*cloud)); const float s = sst(.955f,.998f, ridge2(wu,wv, 13,11,4,seed+8)), d = sst(.10f,.02f, cells(wu,wv, 26,26,seed+9).d2 - cells(wu,wv, 26,26,seed+9).d1); c = lerp(c, Vec3(.860f,.800f,.770f), .55f*s); c = lerp(c, Vec3(.520f,.300f,.270f), .22f*d); }
        else { c = lerp(Vec3(.760f,.610f,.360f), Vec3(.830f,.720f,.510f), saturate(.5f + .8f*cloud)); const float s = sst(.945f,.997f, ridge2(wu,wv, 15,12,5,seed+8)), d = sst(.960f,.998f, ridge2(wu,wv, 24,20,4,seed+9)); c = lerp(c, Vec3(.440f,.300f,.300f), .55f*s); c = lerp(c, Vec3(.620f,.440f,.230f), .45f*d); }
        p.c = lerp(c*.72f, c, b.m[0]); p.r = lerpf(.60f, .19f + .05f*cloud, b.m[0]);
    }
};

// Sheets of plywood 1.2 by 2.4 m: rings cut round, so the figure runs in long flames; nails along the edges.
struct Plywood {
    float L; int seed;
    Plywood(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*2; const int i = wrapi((int)std::floor(x),2), id = i*7 + 3 + seed*19; const float d = L/2*std::min(fr(x),1-fr(x)), top = L*std::min(v,1-v), e = std::min(d,top);
        const float w = 7*fbm2(u + .3f*rnd(id,1),v, 5,2,4,id+1) + 3*u*2, r = fr(w); b.m[0] = r < .8f ? r/.8f : (1-r)/.2f; b.m[1] = noise2(u,v, 420,14,id+2); b.id = id;
        const float nail = std::hypot(d - .020f, L/12*(fr(v*12)-.5f)) - .0035f, plug = spots(u,v*.9f + .1f*v, 7,5,seed+4, .20f, .05f,.09f); b.m[2] = sst(.0008f,-.0004f,nail); b.m[3] = plug;
        b.h = .00010f*b.m[1] + .00014f*b.m[0] - .0022f*sst(.0022f,.0006f,e) - .0008f*b.m[2];
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        Vec3 c = lerp(Vec3(.700f,.570f,.400f), Vec3(.650f,.510f,.340f), rnd(b.id,1)); c = c*(1 - .13f*b.m[0] + .05f*b.m[1] + .03f*fbm2(u,v, 4,4,5,seed+20)); c = lerp(c, c*.80f, .6f*sst(.1f,.4f,b.m[3])); p.c = lerp(c, Vec3(.330f,.310f,.290f), .8f*b.m[2]); p.r = .80f - .2f*b.m[2];
    }
};

// Tarpaulin: woven tape under film, the squares it was folded in, wrinkles.
struct Tarpaulin {
    float L; int seed;
    Tarpaulin(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        auto fold = [&](float t, int n, int k) { const float d = L/(float)n*(fr(t*n)-.5f); return (rnd((int)std::floor(t*n)+k+seed,1) > .5f ? 1.f : -1.f)*std::exp(-std::fabs(d)/.006f); };
        const float wr = fbm2(u + .03f*noise2(u,v,5,5,seed+1),v, 7,11,3,seed+2), tape = std::sin(6.2832f*u*220)*std::sin(6.2832f*v*220);
        b.m[0] = fold(u + .004f*noise2(u,v,3,9,seed+3),4,0) + fold(v + .004f*noise2(u,v,9,3,seed+4),4,40); b.h = .0014f*b.m[0] + .0090f*wr + .00010f*tape; b.m[1] = tape;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit; p.c = Vec3(.600f,.600f,.598f)*(1 + .035f*b.m[1] + .05f*clampf(around.relief/.0012f,-1,1) + .03f*fbm2(u,v, 6,6,4,seed+20)); p.r = .42f + .05f*b.m[1] + .10f*std::fabs(b.m[0]);
    }
};

inline void addLofts(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    const auto room = wall(.004f, 0, Vec3(0,0,0), .8f);
    out.insert(out.end(), {
        kit::built<FloorStrip>(floorstrip, room), kit::built<RugField>(rugfield, room), kit::built<Baize>(baize, room), kit::built<SlateBoard>(slateboard, room), kit::built<Burlap>(burlap, room),
        kit::built<WarmMarble<false>>(sienamarble, room), kit::built<WarmMarble<true>>(rosemarble, room), kit::built<Plywood>(plysheet, room), kit::built<Tarpaulin>(tarpaulin, room),
    });
}
} // namespace materials
