// What hangs before a shop and what lies in the rooms behind it: awning cloth, enamel and
// painted boards of signs, linoleum, parquet, pressed tin and mineral ceilings, tiles.
#pragma once
#include "works.h"

namespace materials {
// Awning canvas: a plain weave, seams where the widths are sewn, slack folds. Near white.
struct Canvas {
    float L; int seed;
    Canvas(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float n = 300, a = fr(u*n), c = fr(v*n); const bool over = (((int)std::floor(u*n) + (int)std::floor(v*n)) & 1) != 0;
        const float thread = over ? std::sin(PI*a) : std::sin(PI*c), slub = .7f*noise2(u,v, 300,16,seed+1)*(over ? 1.f : 0.f) + .7f*noise2(u,v, 16,300,seed+2)*(over ? 0.f : 1.f);
        const float seam = L*std::fabs(fr(u*2 + .37f) - .5f)/2, fold = noise2(u,v, 4,2,seed+3) + .5f*noise2(u,v, 9,3,seed+4);
        b.h = .00050f*thread + .00018f*slub + .0024f*fold + .0014f*sst(.011f,.009f,seam) - .0008f*sst(.0016f,.0006f,std::fabs(seam-.008f));
        b.m[0] = thread; b.m[1] = slub; b.m[2] = fold; b.m[3] = sst(.0016f,.0008f,std::fabs(seam-.008f))*sst(.35f,.55f,fr(v*150));
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.780f,.775f,.762f)*(1 + .07f*(b.m[0]-.6f) + .05f*b.m[1] + .03f*b.m[2] + .035f*fbm2(u,v, 7,5,5,seed+20));
        c = lerp(c, Vec3(.830f,.825f,.810f), .5f*b.m[3]); p.c = c*(1 - .5f*kShade*saturate(-around.relief/.0010f)); p.r = .90f + .04f*fbm2(u,v, 20,20,3,seed+21);
    }
};

// Vitreous enamel on a sheet of steel: glossy, faintly wavy as it came out of the kiln.
struct Enamel {
    float L; int seed;
    Enamel(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float chip = sst(.60f,.66f, fbm2(u,v, 24,24,4,seed+1));
        b.h = .0011f*fbm2(u,v, 6,6,3,seed+2) + .00016f*fbm2(u,v, 70,70,3,seed+3) - .0005f*chip; b.m[0] = chip;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.790f,.790f,.785f)*(1 + .025f*fbm2(u,v, 8,8,5,seed+20) + .02f*fbm2(u,v, 200,200,2,seed+21));
        const float hair = std::pow(saturate(ridge2(u,v, 26,26,3,seed+22)), 30.f)*sst(.1f,.5f,noise2(u,v, 6,6,seed+23));
        c = c*(1 - .14f*hair); c = lerp(c, Vec3(.330f,.220f,.160f), .75f*b.m[0]);
        p.c = c; p.r = lerpf(.20f + .06f*saturate(.5f+fbm2(u,v, 12,12,4,seed+24)) + .10f*hair, .85f, b.m[0]);
    }
};

// A painted sign board: strokes of a wide brush along it, joints of the boards drowned in paint.
struct SignBoard {
    float L; int seed;
    SignBoard(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float brush = .6f*noise2(u,v, 5,260,seed+1) + .4f*noise2(u,v, 9,520,seed+2), grain = noise2(u,v, 4,90,seed+3);
        const float crack = std::pow(saturate(ridge2(u,v, 6,70,3,seed+4)), 22.f)*sst(.05f,.5f,noise2(u,v,5,7,seed+5));
        b.h = .00022f*brush + .00030f*grain + .0012f*fbm2(u,v,3,5,3,seed+6) - .0006f*crack; b.m[0] = brush; b.m[1] = crack; b.m[2] = grain;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.760f,.757f,.748f)*(1 + .045f*b.m[0] + .035f*b.m[2] + .045f*fbm2(u,v, 5,7,5,seed+20)); c = c*(1 - .28f*b.m[1]);
        p.c = c; p.r = .46f + .08f*b.m[0] + .10f*fbm2(u,v, 9,14,4,seed+21) + .25f*b.m[1];
    }
};

// Sheet linoleum: marbled drags of two tones, a little worn in the middle of the way.
struct SheetLino {
    float L; int seed;
    SheetLino(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float wx = u + .06f*fbm2(u,v, 6,6,3,seed+1), wy = v + .06f*fbm2(u,v, 6,6,3,seed+2);
        b.m[0] = fbm2(wx,wy, 10,17,6,seed+3); b.m[1] = fbm2(wx,wy, 17,26,6,seed+4);
        const float dent = spots(u,v, 26,26,seed+5,.16f,.05f,.16f);
        b.h = .00012f*fbm2(u,v, 180,180,3,seed+6) + .0009f*fbm2(u,v, 4,4,3,seed+7) - .0006f*sst(0.f,.8f,dent);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.690f,.685f,.672f)*(1 + .10f*b.m[0]); c = c*(1 - .11f*sst(.16f,.30f,b.m[1])); c = c*(1 + .10f*sst(.20f,.34f,-b.m[1]));
        const float scuff = sst(.90f,1.f, ridge2(u,v, 26,9,2,seed+20))*sst(.15f,.5f,noise2(u,v, 8,8,seed+21));
        p.c = c*(1 - .10f*scuff); p.r = .36f + .10f*saturate(.5f+fbm2(u,v, 6,6,5,seed+22)) + .16f*scuff;
    }
};

// Oak strips of parquet laid as a herringbone; every stick its own tone, varnish over it.
struct Herringbone {
    static constexpr int kN = 24, kK = 6;                          // sticks of one by six cells
    float L; int seed;
    Herringbone(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float X = u*kN, Y = v*kN; const int i = (int)std::floor(X), j = (int)std::floor(Y);
        const int d = wrapi(i - j, 2*kK); const bool lies = d < kK;    // in a row the first six cells belong to a stick lying along u
        const float along = lies ? (d + fr(X)) : (float)(wrapi(j - i - 1, 2*kK) ) + fr(Y), across = lies ? fr(Y) : fr(X);
        const int id = lies ? wrapi(i-d,kN)*37 + wrapi(j,kN) + 11 : wrapi(i,kN)*41 + wrapi(j-wrapi(j-i-1,2*kK),kN)*3 + 977;
        const float cell = L/kN, dx = cell*std::min(along, kK - along), dy = cell*std::min(across,1-across), e = std::min(dx,dy);
        const float s = along/kK, grain = noise2(fr(s*.5f + rnd(id,3)), fr(across*.25f + rnd(id,4)), 6,160,id+2), ring = noise2(fr(s*.5f + rnd(id,5)), fr(across*.25f + rnd(id,6)), 3,26,id+7);
        b.h = .00030f*(rnd(id,1)-.5f) + arris(e - .0003f, .0009f)*.5f + .00010f*grain - .0010f*(1-sst(.0001f,.0006f,e)); b.id = id; b.m[0] = grain; b.m[1] = ring; b.m[2] = e; b.m[3] = along;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        static const Vec3 oak[5] = { Vec3(.575f,.422f,.273f), Vec3(.595f,.440f,.288f), Vec3(.620f,.465f,.306f), Vec3(.588f,.430f,.277f), Vec3(.560f,.408f,.262f) };
        Vec3 c = ramp(oak, rnd(b.id,2))*(1 + .13f*b.m[1] + .09f*b.m[0]); c = c*(1 - .16f*sst(.35f,.7f,noise2(u,v, 260,260,b.id+3)));
        c = c*(1 - .62f*(1-sst(.0002f,.0009f,b.m[2]))); p.c = c*(1 + .04f*fbm2(u,v, 5,5,4,seed+20));
        p.r = .34f + .07f*b.m[0] + .10f*saturate(.4f+fbm2(u,v, 5,5,5,seed+21));
    }
};

// Pressed tin ceiling: squares of two feet, a rosette in a frame of beads, coats of paint.
struct PressedTin {
    static constexpr int kN = 2;
    float L; int seed;
    PressedTin(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = fr(u*kN) - .5f, y = fr(v*kN) - .5f, ax = std::fabs(x), ay = std::fabs(y), m = std::max(ax,ay), r = std::sqrt(x*x+y*y), a = std::atan2(y,x);
        auto ridge = [](float d, float w) { const float t = saturate(1 - std::fabs(d)/w); return t*t*(3-2*t); };
        float h = .0060f*ridge(m-.455f,.022f) + .0040f*ridge(m-.375f,.012f);
        const float run = fr(std::min(ax,ay)*15 + .5f) - .5f; h = std::max(h, .0050f*std::sqrt(saturate(1 - (run*run + std::pow((m-.415f)*15,2.f))/.14f)));
        const float leaf = .20f + .055f*std::cos(8*a); h += .0055f*sst(0.f,.05f, leaf - r)*(.65f + .35f*std::fabs(std::cos(4*a))) + .0050f*std::sqrt(saturate(1 - r*r/.0036f)) + .0035f*ridge(r-.29f,.012f);
        const float cx = .33f-ax, cy = .33f-ay, cr = std::sqrt(cx*cx+cy*cy); h += .0040f*sst(.055f,.03f,cr)*sst(0.f,.02f,.36f-m);
        const float seam = L/kN*(.5f - m); b.h = h*(1 + .10f*fbm2(u,v,30,30,3,seed+1)) + .0011f*fbm2(u,v, 5,5,3,seed+2) - .0022f*sst(.0022f,.0006f,seam); b.m[0] = h; b.m[1] = sst(.0028f,.0008f,seam);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.760f,.755f,.738f)*(1 + .03f*fbm2(u,v, 8,8,5,seed+20) + .05f*sst(.0004f,.0020f,around.edge)); c = c*(1 - .38f*b.m[1]);
        p.c = c*(1 - .9f*kShade*saturate(-around.relief/.0045f)); p.r = .44f + .08f*fbm2(u,v, 14,14,4,seed+21) + .2f*b.m[1];
    }
};

// Mineral boards of an office ceiling, two feet square, on a white grid of rails.
struct DropCeiling {
    static constexpr int kN = 4;
    float L; int seed;
    DropCeiling(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*kN, y = v*kN; const int id = wrapi((int)std::floor(x),kN)*kN + wrapi((int)std::floor(y),kN) + 7;
        const float d = L/kN*std::min(std::min(fr(x),1-fr(x)),std::min(fr(y),1-fr(y))), rail = sst(.0125f,.0115f,d);
        const float worm = sst(.86f,.96f, ridge2(u,v, 150,150,2,id))*sst(-.1f,.25f,noise2(u,v, 60,60,id+1)), hole = sst(.1f,.6f,spots(u,v, 260,260,id+2,.34f,.16f,.44f));
        const float pit = std::max(worm,hole)*(1-rail)*sst(.0140f,.0190f,d);
        b.h = lerpf(-.0035f + .0012f*(rnd(id,1)-.5f) - .0018f*pit + .00025f*fbm2(u,v,240,240,2,seed+3), .0f, rail); b.id = id; b.m[0] = rail; b.m[1] = pit; b.m[2] = d;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.765f,.760f,.742f)*(1 + .05f*(rnd(b.id,2)-.5f) + .03f*fbm2(u,v, 8,8,4,seed+20)); c = c*(1 - .42f*b.m[1]);
        c = lerp(c, Vec3(.815f,.815f,.808f), b.m[0]); c = c*(1 - .45f*sst(.0025f,.0003f,std::fabs(b.m[2]-.0128f)));
        p.c = c; p.r = lerpf(.93f, .48f, b.m[0]);
    }
};

// Small hexagons of unglazed porcelain, white with a black one here and there: bathrooms,
// lobbies, bars of the twenties.
struct HexMosaic {
    float L; int seed;
    HexMosaic(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    static constexpr int kCols = 40, kRows = 46;                   // hexagons an inch across
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float y = v*kRows; float best = 9, second = 9; int id = 0, bi = 0, bj = 0;
        for (int j = (int)std::floor(y)-1; j <= (int)std::floor(y)+2; ++j) { const float off = (j&1) ? .5f : 0.f; const float x = u*kCols - off; for (int i = (int)std::floor(x)-1; i <= (int)std::floor(x)+2; ++i) {
            const float dx = (x-i)/kCols*L, dy = (y-j)/kRows*L, q = std::sqrt(dx*dx+dy*dy); if (q < best) { second = best; best = q; bi = wrapi(i,kCols); bj = wrapi(j,kRows); id = bj*kCols + bi + 3; } else second = std::min(second,q); } }
        const float e = .5f*(second-best) - .0011f + .0002f*fbm2(u,v,90,90,2,seed+1);
        b.h = std::max(-.0010f + .0001f*fbm2(u,v,300,300,2,seed+2), .00025f*(rnd(id,1)-.5f) + arris(e,.0008f)*.8f); if (e < 0) b.h = std::min(b.h, -.0008f);
        b.id = id; b.m[0] = sst(-.0001f,.0003f,e); b.m[1] = (bj%8 == 2 && (bi + (bj%16 == 2 ? 0 : 4))%8 == 3) ? 1.f : 0.f;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.770f,.762f,.735f)*(1 + .09f*(rnd(b.id,2)-.5f)); if (b.m[1] > .5f) c = Vec3(.150f,.150f,.158f)*(1 + .2f*(rnd(b.id,2)-.5f));
        c = lerp(Vec3(.430f,.420f,.395f)*(1 + .12f*fbm2(u,v, 12,12,4,seed+20)), c, b.m[0]);
        p.c = c*(1 + .025f*fbm2(u,v, 6,6,4,seed+21)); p.r = lerpf(.90f, .38f + .08f*rnd(b.id,3), b.m[0]);
    }
};

inline void addRooms(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<Canvas>(awningcloth, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<Enamel>(enamel, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<SignBoard>(signboard, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<SheetLino>(sheetlino, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<Herringbone>(herringbone, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<PressedTin>(pressedtin, wall(.012f, 0, Vec3(0,0,0), .8f)),
        kit::built<DropCeiling>(dropceiling, wall(.008f, 0, Vec3(0,0,0), .8f)),
        kit::built<HexMosaic>(hexmosaic, wall(.004f, 0, Vec3(0,0,0), .8f)),
    });
}
} // namespace materials
