// Sloped roofs, brick underfoot, and the moulded plastic half of the city's small things are made of.
#pragma once
#include "goods.h"

namespace materials {
// Strips of asphalt shingle, three tabs to a strip, faced with crushed stone. Near white.
struct RoofShingle {
    static constexpr int kTabs = 8, kCourses = 18;
    float L; int seed; kit::Scattered tone;
    RoofShingle(Tile spec, int, int s) : L(spec.metres), seed(s), tone(std::vector<int>(kCourses, kTabs), s+3) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        v = 1 - v; const float y = v*kCourses + .035f*noise2(u,v, 14,kCourses,seed+1); const int row = wrapi((int)std::floor(y),kCourses); const float t = fr(y);     // t runs down the slope
        const float x = u*kTabs + (row&1 ? .5f : 0) + .06f*(rnd(row,2)-.5f); const int col = wrapi((int)std::floor(x),kTabs), id = row*kTabs + col + 5 + seed*61;
        const float slot = L/kTabs*std::fabs(fr(x+.5f)-.5f) - .0030f, low = L/kCourses*(1-t);
        const float curl = rnd(id,3) > .82f ? .0022f*sst(.7f,1.f,t) : 0.f;
        b.h = .0032f*t + .0012f*(rnd(id,1)-.5f) + curl + .0007f*fbm2(u,v, 330,330,2,seed+4) - .0036f*sst(.0012f,-.0006f,slot)*sst(.0f,.12f,t) - .0030f*sst(.0028f,.0f,low);
        b.id = id; b.m[0] = sst(.0012f,-.0006f,slot)*sst(.0f,.12f,t); b.m[1] = t; b.m[2] = tone(row,col); b.m[3] = low;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float q = rnd(cells(u,v, 460,460,seed+20).id,1);
        Vec3 c = Vec3(.640f,.632f,.618f)*(.90f + .20f*b.m[2])*(q < .22f ? .78f : q > .80f ? 1.18f : 1.f); c = c*(1 + .05f*fbm2(u,v, 5,7,5,seed+21));
        c = c*(1 - .55f*b.m[0])*(1 - .32f*sst(.10f,.0f,b.m[1])); p.c = c*(1 - .8f*kShade*saturate(-around.relief/.0040f)); p.r = .93f;
    }
};

// Clay pavers on sand, herringbone: worn round at the edges, one or two always loose.
struct BrickPave {
    static constexpr int kN = 24, kK = 2;
    float L; int seed;
    BrickPave(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float X = u*kN + .03f*noise2(u,v,kN,kN,seed+1), Y = v*kN + .03f*noise2(u,v,kN,kN,seed+2); const int i = (int)std::floor(X), j = (int)std::floor(Y);
        const int d = wrapi(i - j, 2*kK), g = wrapi(j - i - 1, 2*kK); const bool lies = d < kK; const float along = lies ? d + fr(X) : g + fr(Y), across = lies ? fr(Y) : fr(X);
        const int id = lies ? wrapi(i-d,kN)*37 + wrapi(j,kN) + 11 : wrapi(i,kN)*41 + wrapi(j-g,kN)*3 + 977;
        const float cell = L/kN, dx = cell*std::min(along, kK - along), dy = cell*std::min(across,1-across), e = std::min(dx,dy) - .0022f + .0012f*fbm2(u,v, 70,70,3,seed+3);
        const float lean = (rnd(id,4)-.5f)*(along/kK-.5f)*.0040f, bed = -.0050f + .0010f*fbm2(u,v, 150,150,3,seed+5);
        b.h = std::max(bed, arris(e,.0050f) + .0026f*(rnd(id,1)-.5f) + lean + .0007f*fbm2(u,v, 120,120,3,seed+6) + (e < 0 ? 3*e : 0.f)); b.id = id; b.m[0] = sst(-.0002f,.0010f,b.h-bed); b.m[1] = e;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 clay[5] = { Vec3(.520f,.300f,.225f), Vec3(.560f,.330f,.245f), Vec3(.590f,.360f,.270f), Vec3(.545f,.315f,.240f), Vec3(.480f,.275f,.215f) };
        Vec3 c = ramp(clay, rnd(b.id,2))*(1 + .10f*fbm2(u,v, 60,60,4,b.id+3) + .06f*sst(.0002f,.0016f,around.edge)); c = lerp(Vec3(.430f,.395f,.345f)*(1 + .15f*fbm2(u,v,200,200,2,seed+20)), c, b.m[0]);
        p.c = c*(1 - kShade*saturate(-around.relief/.0045f)); p.r = .86f + .05f*fbm2(u,v, 30,30,3,seed+21);
    }
};

// Moulded plastic and thick gloss paint: a fine spark-eroded grain, handling in places.
struct Moulded {
    float L; int seed;
    Moulded(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const { using namespace kit; b.h = .00007f*fbm2(u,v, 170,170,3,seed+1) + .0005f*fbm2(u,v, 4,4,3,seed+2); }
    void dress(float u, float v, const kit::Body&, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float rub = sst(.12f,.50f, fbm2(u,v, 7,7,5,seed+20)), scratch = sst(.95f,1.f, ridge2(u,v, 13,38,2,seed+21))*sst(.10f,.45f,noise2(u,v,6,6,seed+22));
        p.c = Vec3(.780f,.778f,.772f)*(1 + .020f*fbm2(u,v, 6,6,4,seed+23) - .03f*rub + .05f*scratch); p.r = .44f - .10f*rub + .18f*scratch + .05f*fbm2(u,v, 90,90,2,seed+24);
    }
};

inline void addStreet(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<RoofShingle>(roofshingle, wall(.010f, 0, Vec3(0,0,0), .8f)),
        kit::built<BrickPave>(brickpave, wall(.012f, 0, Vec3(0,0,0), .8f)),
        kit::built<Moulded>(moulded, wall(.004f, 0, Vec3(0,0,0), .8f)),
    });
}
} // namespace materials
