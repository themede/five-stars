// The metals of the street. Until now all of them were one grey sheet of painted iron,
// told apart by tint alone. Each of these brings its own colour; the game's tint only
// makes it a little darker or lighter.
#pragma once
#include "stones.h"

namespace materials {
namespace metal {
inline Vec3 rust(float u, float v, float t, int seed) {
    using namespace kit;
    static const Vec3 stops[5] = { Vec3(.205f,.120f,.085f), Vec3(.300f,.160f,.095f), Vec3(.400f,.215f,.115f), Vec3(.500f,.290f,.150f), Vec3(.580f,.375f,.215f) };
    return ramp(stops, .45f + .5f*t + .35f*fbm2(u,v, 60,60,4,seed+91))*(1 + .16f*fbm2(u,v, 300,300,2,seed+92));
}
} // namespace metal

// Ironwork: rails, stairs and fire escapes under a dozen coats of black. The coats lift
// in scales, and what shows under the last one is the grey one before it, then rust.
struct Ironwork {
    float L; int seed;
    Ironwork(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float weak = fbm2(u,v, 36,30,5,seed+1);
        const float bare = sst(.50f,.53f, weak), under = sst(.42f,.44f, weak), scab = spots(u,v, 70,70,seed+3, .05f, .08f,.26f);
        const float drip = std::pow(saturate(.5f+.5f*noise2(u,v, 90,5,seed+4)), 5.f);      // the brush ran
        float h = .00022f*fbm2(u,v, 34,60,4,seed+5) + .00025f*drip - .00026f*under - .00030f*bare + .00055f*bare*fbm2(u,v, 220,220,3,seed+6) + .0005f*sst(0.f,.7f,scab);
        h += .00016f*sst(-.05f,.0f, weak-.50f)*(1-bare);                      // a scale curls up at its edge
        b.h = h; b.m[0] = bare; b.m[1] = under; b.m[2] = sst(.25f,.8f,scab); b.m[3] = weak;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.232f,.236f,.242f)*(1 + .06f*fbm2(u,v, 7,7,4,seed+20) + .05f*fbm2(u,v, 90,90,3,seed+21));
        c = lerp(c, Vec3(.330f,.345f,.335f), .8f*b.m[1]);
        c = lerp(c, metal::rust(u,v, .45f*fbm2(u,v, 90,90,3,seed+22), seed), std::max(b.m[0], .85f*b.m[2]));
        const float bleed = sst(.34f,.50f, b.m[3])*(1-b.m[0]); c = lerp(c, Vec3(.300f,.215f,.160f), .16f*bleed);
        p.c = c*(1 - kShade*saturate(-around.relief/.0006f)); p.r = lerpf(.46f + .10f*fbm2(u,v, 30,30,3,seed+23), .92f, std::max(b.m[0], b.m[2]));
    }
};

// Copper after sixty winters: sheets folded together over a batten, blue green, brown
// where the rain does not reach and black under the folds.
struct Patina {
    float L; int seed;
    Patina(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    static constexpr int kCols = 4;
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*kCols; const int col = wrapi((int)std::floor(x),kCols); const float W = L/kCols, side = W*std::min(fr(x),1-fr(x));
        const float cross = L*std::fabs(fr(v - .13f - .27f*col + .5f) - .5f);                  // one flat seam in each strip
        const int id = col*7 + (fr(v - .13f - .27f*col) < .5f) + seed*61;
        const float seam = sst(.0085f,.0060f, side);
        float h = .012f*seam + .0016f*noise2(u,v, 6,9,seed+col) + .0007f*fbm2(u,v, 16,16,3,seed+3) + .00012f*fbm2(u,v, 300,300,2,seed+4) + .0011f*sst(.013f,.011f,cross)*(1-seam) - .0011f*sst(.0016f,.0004f,std::fabs(cross-.013f))*(1-seam);
        b.h = h; b.id = id; b.m[0] = seam; b.m[1] = side; b.m[2] = cross;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 green[4] = { Vec3(.330f,.480f,.430f), Vec3(.415f,.580f,.520f), Vec3(.490f,.655f,.590f), Vec3(.590f,.735f,.665f) };
        const float run = noise2(u,v, 120,3,seed+20)*.5f + .5f*noise2(u,v, 46,2,seed+21);            // everything runs down
        Vec3 c = ramp(green, .45f + .28f*fbm2(u,v, 8,4,4,seed+22) + .22f*run + .10f*(rnd(b.id,1)-.5f) + .14f*fbm2(u,v, 80,80,3,seed+23));
        const float brown = sst(-.05f,.60f, fbm2(u,v, 24,7,4,seed+24) + .30f*run + .16f*sst(.04f,.008f,b.m[1]));
        c = lerp(c, Vec3(.345f,.345f,.290f), .34f*brown);
        c = c*(1 - .45f*sst(.0125f,.0080f,b.m[1])*(1-b.m[0])) *(1 - .30f*sst(.0026f,.0006f,std::fabs(b.m[2]-.013f))*(1-b.m[0]));
        c = c*(1 + .08f*fbm2(u,v, 260,260,2,seed+25) + .14f*b.m[0]);
        p.c = c*(1 - kShade*saturate(-around.relief/.0040f)); p.r = .74f + .08f*fbm2(u,v, 40,40,3,seed+26) - .10f*brown;
    }
};

// Statuary bronze of doors and lamps: nearly black in the hollows, gold where hands go.
struct Bronze {
    float L; int seed;
    Bronze(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        b.m[0] = fbm2(u,v, 13,9,4,seed+1); b.m[1] = noise2(u,v, 3,500,seed+2)*.6f + .4f*noise2(u,v, 7,900,seed+3);
        b.m[2] = spots(u,v, 80,80,seed+4,.10f,.06f,.26f);
        b.h = .00016f*fbm2(u,v, 9,9,3,seed+5) + .00003f*b.m[1] - .00022f*sst(0.f,.7f,b.m[2]);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        static const Vec3 tone[5] = { Vec3(.215f,.155f,.095f), Vec3(.330f,.240f,.140f), Vec3(.445f,.330f,.190f), Vec3(.560f,.425f,.250f), Vec3(.690f,.540f,.330f) };
        const float rub = .50f + .16f*b.m[0] + .09f*b.m[1] + .12f*fbm2(u,v, 40,40,3,seed+20);
        Vec3 c = ramp(tone, rub); c = lerp(c, Vec3(.330f,.330f,.250f), .18f*sst(.20f,.55f, fbm2(u,v, 30,16,4,seed+21)));
        c = c*(1 - .35f*sst(.1f,.7f,b.m[2])); p.c = c; p.m = .85f; p.r = .50f - .20f*saturate(rub) + .08f*fbm2(u,v, 60,60,3,seed+22);
    }
};

// Hot-dipped zinc: ducts, bins, poles, chain link. The crystals of it are as large as a
// coin and each throws the light its own way.
struct Galvanized {
    float L; int seed;
    Galvanized(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float bend = .30f; const int n = 52;
        const Cell c = cells(u + bend/n*noise2(u,v,n,n,seed+1), v + bend/n*noise2(u,v,n,n,seed+2), n,n,seed+3);
        const float a = rnd(c.id,1)*TWO_PI, feather = std::sin((c.dx*std::cos(a) + c.dy*std::sin(a))*34);
        b.h = .00007f*(rnd(c.id,2)*c.dx + rnd(c.id,3)*c.dy - .3f*c.d1) + .000006f*feather + .0009f*noise2(u,v, 3,4,seed+4) + .00002f*fbm2(u,v, 300,300,2,seed+5);
        b.id = c.id; b.m[0] = feather; b.m[1] = c.d2 - c.d1;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float white = sst(.20f,.50f, fbm2(u,v, 9,5,4,seed+20) + .25f*noise2(u,v, 70,3,seed+21));      // white rust where water stood
        Vec3 c = Vec3(.560f,.572f,.580f)*(1 + .16f*(rnd(b.id,5)-.5f) + .025f*b.m[0] + .05f*fbm2(u,v, 12,12,3,seed+22));
        c = lerp(c, Vec3(.660f,.665f,.660f)*(1+.08f*fbm2(u,v,200,200,2,seed+23)), .60f*white);
        c = c*(1 - .05f*sst(.05f,.0f,b.m[1])); p.c = c; p.m = lerpf(.80f, .25f, white); p.r = lerpf(.40f + .14f*(rnd(b.id,6)-.5f), .72f, white);
    }
};

// Sheet zinc and terne on cornices and flat roofs: soldered in squares, dented by a
// century of boots and ladders, dull as lead.
struct ZincSheet {
    float L; int seed;
    ZincSheet(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const int row = wrapi((int)std::floor(v*4),4); const float x = u*3 + (row&1 ? .5f : 0), y = v*4;
        const int id = row*3 + wrapi((int)std::floor(x),3) + 1 + seed*53; const float ex = L/3*std::min(fr(x),1-fr(x)), ey = L/4*std::min(fr(y),1-fr(y)), e = std::min(ex,ey) + .0012f*fbm2(u,v,40,40,3,seed+1);
        const float dent = spots(u,v, 9,9,seed+2,.45f,.15f,.46f), solder = sst(.0085f,.0035f,e);
        b.h = .0022f*(rnd(id,1)-.5f)*(fr(x)-.5f) + .0020f*noise2(u,v,5,5,seed+3) - .0022f*sst(0.f,1.f,dent) + .0010f*solder*(1+.35f*noise2(u,v,120,120,seed+4)) + .00006f*fbm2(u,v,240,240,2,seed+5);
        b.id = id; b.m[0] = solder; b.m[1] = e; b.m[2] = dent;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.445f,.458f,.468f)*(1 + .10f*(rnd(b.id,2)-.5f) + .10f*fbm2(u,v, 7,7,5,seed+20) + .06f*noise2(u,v, 60,4,seed+21) + .05f*fbm2(u,v, 200,200,2,seed+22));
        c = lerp(c, Vec3(.560f,.565f,.560f), .55f*b.m[0]);
        c = lerp(c, metal::rust(u,v,.1f,seed), .55f*sst(.52f,.62f, fbm2(u,v, 26,26,4,seed+23) + .28f*sst(.02f,.0f,b.m[1])));
        p.c = c*(1 - kShade*saturate(-around.relief/.0025f)); p.m = .30f; p.r = .60f + .09f*fbm2(u,v, 30,30,3,seed+24) - .12f*b.m[0];
    }
};

// Tread plate: hatches of the cellars, steps, ramps. Raised lozenges worn bright.
struct TreadPlate {
    float L; int seed;
    TreadPlate(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const int n = 20; const float x = u*n, y = v*n; const int i = (int)std::floor(x), j = (int)std::floor(y);
        const float dx = fr(x)-.5f, dy = fr(y)-.5f, s = ((i+j)&1) ? 1.f : -1.f, a = (dx + s*dy)*.7071f, c = (dx - s*dy)*.7071f;
        const float q = sq(a/.46f) + sq(c/.13f), rise = saturate(1.35f*(1-q));
        const float worn = saturate(.62f + .6f*fbm2(u,v, 7,7,4,seed+1));
        b.h = .0017f*std::min(rise, 1 - .25f*worn) + .0010f*noise2(u,v,3,3,seed+2) + .00010f*fbm2(u,v, 160,160,3,seed+3);
        b.m[0] = sst(.15f,.9f,rise); b.m[1] = worn; b.m[2] = rise;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float old = saturate(.30f + .8f*fbm2(u,v, 26,26,5,seed+20));
        Vec3 c = lerp(Vec3(.330f,.328f,.325f), metal::rust(u,v,-.35f,seed)*.86f, .38f*old)*(1 + .08f*fbm2(u,v,90,90,3,seed+21));
        const float bright = b.m[0]*sst(.35f,.80f,b.m[1]); c = lerp(c, Vec3(.520f,.515f,.505f), .72f*bright);
        p.c = c*(1 - kShade*saturate(-around.relief/.0012f)); p.m = lerpf(.25f,.80f,bright); p.r = lerpf(.76f, .34f, bright);
    }
};

inline void addMetals(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<Ironwork>(ironwork, wall(.004f, 0, Vec3(0,0,0), .6f)),
        kit::built<Patina>(patina, wall(.020f, 0, Vec3(0,0,0), .6f)),
        kit::built<Bronze>(bronze, wall(.004f, 0, Vec3(0,0,0), .4f)),
        kit::built<Galvanized>(spangled, wall(.004f, 0, Vec3(0,0,0), .6f)),
        kit::built<ZincSheet>(zincsheet, wall(.012f, 0, Vec3(0,0,0), .6f)),
        kit::built<TreadPlate>(treadplate, wall(.006f, 0, Vec3(0,0,0), .6f)),
    });
}
} // namespace materials
