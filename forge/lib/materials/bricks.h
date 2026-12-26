// The other bricks of New York. One red brick used to stand for four million square
// metres of wall. They share the shapes of walls_masonry.h; what makes a kind is the
// clay, how hard it was fired, the mortar and the size.
#pragma once
#include "walls_masonry.h"

namespace materials {
namespace clay {

// What came out of one kiln.
struct Firing {
    Vec3  fire[5];                  // softest to hardest
    float from = .1f, span = .8f;   // how much of that ramp one wall uses
    Vec3  mortar[2];
    Vec3  raw;                      // where an edge is rubbed or knocked off
    float cloud = .16f, body = .14f, fine = .13f;
    float iron = .04f;              // specks that melted out
    float smear = .20f;             // mortar the trowel left on the face
    float rough = .86f;
};
struct Mark { float ironed = 0; };

// Glaze shrinks more than the clay under it and cracks into a net of small plates.
inline float crazing(float u, float v, float metres, float mm, int id) {
    using namespace kit;
    const int n = (int)std::lround(metres*1000/mm); const float push = .35f/n;
    const float wu = u + push*fbm2(u,v, n,n,2,id+1), wv = v + push*fbm2(u,v, n,n,2,id+2);
    const Cell a = cells(wu,wv, n,n,id+3, 1.f); const float line = (a.d2-a.d1)*mm*.001f;
    return sst(.0011f,.0002f, line)*saturate(.62f + 1.1f*noise2(u,v, n/3,n/3,id+4));
}

inline Vec3 face(const Firing& f, float u, float v, int id, int seed, float t, float q, Mark& mark) {
    using namespace kit;
    Vec3 c = ramp(f.fire, saturate(f.from + f.span*t)) + Vec3(.014f,.000f,-.014f)*(2*q-1);
    c = c*(1 + f.cloud*fbm2(u,v, 13,20,3,id+30) + f.body*fbm2(u,v, 70,110,3,id+31) + f.fine*fbm2(u,v, 420,420,2,seed+32));
    const float spot = spots(u,v, 300,300,id+33, f.iron*(.4f + 2.2f*sq(rnd(id,21))), .10f,.36f);
    mark.ironed = sst(0.f,.5f,spot);
    return c*(1 - .50f*mark.ironed);
}
inline Vec3 joint(const Firing& f, float u, float v, int seed) {
    using namespace kit;
    return lerp(f.mortar[0], f.mortar[1], saturate(.5f + .9f*fbm2(u,v, 9,9,3,seed+35)))
         * (1 + .10f*noise2(u,v,900,900,seed+23) + .14f*fbm2(u,v,190,190,3,seed+22));
}
} // namespace clay

// The brick of the first tenements: wine red to brown, and every second header went
// into the hottest place of the kiln and came out blue black with a skin of glass.
struct BurntBrick : Brickwork {
    BurntBrick(Tile spec, int n, int s) : Brickwork(spec, n, s) {}
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const clay::Firing f = { { Vec3(.455f,.300f,.255f), Vec3(.400f,.252f,.215f), Vec3(.345f,.216f,.192f), Vec3(.292f,.190f,.178f), Vec3(.245f,.176f,.172f) },
                                        .05f,.86f, { Vec3(.470f,.430f,.375f), Vec3(.585f,.540f,.475f) }, Vec3(.58f,.37f,.29f), .22f,.15f,.14f, .05f,.26f,.88f };
        const At a = locate(u, v); clay::Mark mark;
        Vec3 c = clay::face(f, u, v, a.id, seed, fired(a.row, a.col), hue(a.row, a.col), mark);
        // the burnt heads: not one flat colour, the glass ran and thinned to the clay at the rims
        const bool head = header(a.row) && (a.col & 1);
        const float glass = head ? sst(-.32f,.10f, fbm2(u,v, 30,44,3,a.id+40) + .25f*(rnd(a.id,41)-.3f))*sst(.0005f,.0045f,b.m[2]) : 0;
        const Vec3 blue = lerp(Vec3(.215f,.215f,.232f), Vec3(.290f,.262f,.258f), saturate(.5f + fbm2(u,v, 90,90,3,a.id+42)));
        c = lerp(c, blue, .92f*glass);
        c = c*(1 - .34f*b.m[1]);
        c = lerp(c, f.raw, .50f*sst(.00035f,.0013f,around.edge)*sst(.012f,.001f,b.m[2])*(1-.6f*glass));
        const float smear = sst(.10f,.42f, fbm2(u,v, 60,90,3,seed+34) + .22f*sst(.012f,0.f,b.m[2]))*sst(.022f,.002f,b.m[2])*(1-.5f*glass);
        c = lerp(c, f.mortar[1], f.smear*smear);
        p.c = lerp(clay::joint(f, u, v, seed), c, b.m[0])*(1 - kit::kShade*saturate(-around.relief/.0045f));
        p.r = lerpf(.95f, lerpf(f.rough, .34f + .10f*b.m[1], .85f*glass), b.m[0]) + .04f*smear;
    }
};

// Soft orange brick of the row houses behind the avenues, laid in a wide bed of pale
// lime that has been wiped over the face more than once.
struct OrangeBrick : Brickwork {
    OrangeBrick(Tile spec, int n, int s) : Brickwork(spec, n, s) {}
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const clay::Firing f = { { Vec3(.745f,.560f,.430f), Vec3(.705f,.480f,.345f), Vec3(.660f,.420f,.292f), Vec3(.605f,.370f,.258f), Vec3(.535f,.330f,.245f) },
                                        .04f,.90f, { Vec3(.690f,.655f,.590f), Vec3(.790f,.760f,.700f) }, Vec3(.80f,.60f,.46f), .15f,.15f,.13f, .02f,.42f,.90f };
        const At a = locate(u, v); clay::Mark mark;
        Vec3 c = clay::face(f, u, v, a.id, seed, fired(a.row, a.col), hue(a.row, a.col), mark);
        c = c*(1 - .28f*b.m[1]);
        c = lerp(c, f.raw, .55f*sst(.00035f,.0013f,around.edge)*sst(.012f,.001f,b.m[2]));
        // the lime wash that has nearly gone: it stays in the pores and along the joints
        const float wash = sst(.02f,.50f, fbm2(u,v, 44,70,4,seed+34) + .30f*sst(.016f,0.f,b.m[2]) + .20f*b.m[1] - .10f*(1-rnd(a.id,43)));
        c = lerp(c, f.mortar[1], f.smear*wash);
        p.c = lerp(clay::joint(f, u, v, seed), c, b.m[0])*(1 - kit::kShade*saturate(-around.relief/.0045f));
        p.r = lerpf(.96f, f.rough + .05f*wash, b.m[0]);
    }
};

// White glazed brick of the sixties, and of every light well: a skin of glass over
// buff clay. It crazes, and where a corner went the clay shows, and rusts.
struct WhiteBrick : FaceBrick {
    WhiteBrick(Tile spec, int n, int s) : FaceBrick(spec, n, s) {}
    // most of a wall is whole; the losses keep to a few bricks
    static float worn(int id) { return sst(.62f,.97f, kit::rnd(id,39)); }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        At a = locate(u, v, .30f); const int id = a.id;
        a.d += .0008f*(rnd(id,10)-.5f) + .006f*(rnd(id,11)-.5f)*a.lx*(a.ly > 0 ? 1.f : -1.f);
        // glass pulls itself smooth: long soft waves, a fat rounded arris
        float face = .0018f*(rnd(id,4)-.5f) + .010f*(rnd(id,5)-.5f)*a.lx + .016f*(rnd(id,6)-.5f)*a.ly
                   + arris(a.d, .0030f) + .00040f*fbm2(u,v, 26,40,2,id+4) + .00004f*fbm2(u,v, 500,500,2,seed+6);
        if (a.d < 0) face += 2.4f*a.d;
        const float bed = -.0030f - .0016f*saturate(.45f + fbm2(u,v, 6,6,3,seed+7)) - .0026f*sst(.36f,.56f, fbm2(u,v, 50,50,3,seed+8))
                        + .0005f*fbm2(u,v, 260,260,2,seed+9) - under(a.d);
        b.h = std::max(face, bed); b.id = id; b.m[0] = sst(-.0002f,.0005f, face-bed); b.m[1] = 0; b.m[2] = a.d;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u, v, 0); const int id = a.id; const float t = tone(a.row, a.col), q = tint(a.row, a.col), d = b.m[2];
        Vec3 c = lerp(Vec3(.700f,.692f,.655f), Vec3(.772f,.768f,.738f), t) + Vec3(.008f,.001f,-.010f)*(2*q-1);
        c = c*(1 + .030f*fbm2(u,v, 18,26,3,id+20) + .018f*fbm2(u,v, 300,300,2,seed+21));
        // hair cracks in the glaze, grey with a century of soot; most bricks have none
        const float crazed = sst(.55f,.95f, rnd(id,30)), hair = crazed > 0 ? clay::crazing(u, v, L, 17.f, id+31) : 0;
        c = c*(1 - .26f*crazed*hair);
        // glaze lost: at the arrises, and in a few round spalls
        const float lost = std::max(sst(.50f,.62f, fbm2(u,v, 80,80,3,id+33) + .34f*sst(.007f,.0004f,d) + .30f*(worn(id)-.55f)),
                                    worn(id)*sst(0.f,.6f, spots(u,v, 60,60,id+35, .04f, .10f,.30f)));
        const Vec3 body = Vec3(.560f,.470f,.360f)*(1 + .16f*fbm2(u,v, 260,260,3,seed+37));
        c = lerp(c, body, lost);
        c = lerp(c, Vec3(.500f,.360f,.235f), .30f*sst(.05f,.6f,lost)*(1-lost));      // rust creeps out from under it
        const Vec3 mortar = lerp(Vec3(.430f,.422f,.402f), Vec3(.545f,.535f,.510f), saturate(.5f + .9f*fbm2(u,v, 8,8,3,seed+24)))*(1 + .12f*noise2(u,v, 880,880,seed+23));
        p.c = lerp(mortar, c, b.m[0])*(1 - kit::kShade*saturate(-around.relief/.0035f));
        p.r = lerpf(.93f, lerpf(.20f + .05f*fbm2(u,v, 40,60,3,id+38) + .10f*crazed*hair, .84f, lost), b.m[0]);
    }
};

// Ironspot, the dark brick of new houses: manganese in the clay, fired until it shines
// like graphite, brown and violet where it did not. Jointed as dark as itself.
struct IronBrick : FaceBrick {
    IronBrick(Tile spec, int n, int s) : FaceBrick(spec, n, s) {}
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const clay::Firing f = { { Vec3(.345f,.282f,.255f), Vec3(.285f,.250f,.242f), Vec3(.248f,.232f,.238f), Vec3(.222f,.216f,.226f), Vec3(.196f,.194f,.204f) },
                                        .12f,.86f, { Vec3(.232f,.226f,.220f), Vec3(.300f,.292f,.284f) }, Vec3(.40f,.33f,.30f), .20f,.12f,.12f, .22f,.05f,.62f };
        const At a = locate(u, v, 0); clay::Mark mark;
        const float t = tone(a.row, a.col);
        Vec3 c = clay::face(f, u, v, a.id, seed, t, tint(a.row, a.col), mark);
        const float sheen = sst(-.15f,.35f, fbm2(u,v, 22,34,3,a.id+44) + .5f*(t-.45f));    // where the fire closed the surface
        c = lerp(c, Vec3(.262f,.258f,.282f), .30f*sheen);
        c = c*(1 - .30f*b.m[1]);
        c = lerp(c, f.raw, .45f*sst(.0003f,.0011f,around.edge)*sst(.008f,.001f,b.m[2]));
        p.c = lerp(clay::joint(f, u, v, seed), c, b.m[0])*(1 - kit::kShade*saturate(-around.relief/.0035f));
        p.r = lerpf(.93f, f.rough - .24f*sheen - .10f*mark.ironed + .12f*b.m[1], b.m[0]);
    }
};

// Roman brick: a foot long and barely four centimetres high, golden to tobacco, the
// fashion of about 1900 for good flats and small banks. Raked joints lie in shadow.
struct RomanBrick : Ashlar {
    RomanBrick(Tile spec, int, int s) : Ashlar(spec, 8, 48, .0070f, s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        At a = locate(u, v, .5f); const int id = a.id;
        a.d += .0008f*(rnd(id,10)-.5f) + .004f*(rnd(id,11)-.5f)*a.lx*(a.ly > 0 ? 1.f : -1.f);
        const float drag = fbm2(u + .002f*noise2(u,v,60,60,id+3), v, 40,460,2,id+4), grain = fbm2(u,v, 640,640,2,seed+6);
        const float pit = spots(u,v, 280,280,id+5, .04f, .08f,.34f);
        float face = .0022f*(rnd(id,4)-.5f) + .006f*(rnd(id,5)-.5f)*a.lx + .020f*(rnd(id,6)-.5f)*a.ly
                   + arris(a.d, .0015f) + .00042f*drag + .00022f*grain - .0012f*sst(0.f,.7f,pit);
        if (a.d < 0) face += 2.4f*a.d;
        const float bed = -.0052f - .0014f*saturate(.45f + fbm2(u,v, 6,6,3,seed+7)) - .0022f*sst(.34f,.54f, fbm2(u,v, 50,50,3,seed+8))
                        + .0005f*fbm2(u,v, 260,260,2,seed+9) - under(a.d);
        b.h = std::max(face, bed); b.id = id; b.m[0] = sst(-.0002f,.0005f, face-bed); b.m[1] = sst(0.f,.6f,pit); b.m[2] = a.d;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const clay::Firing f = { { Vec3(.725f,.625f,.455f), Vec3(.672f,.555f,.385f), Vec3(.620f,.494f,.335f), Vec3(.552f,.424f,.286f), Vec3(.462f,.350f,.245f) },
                                        .16f,.62f, { Vec3(.420f,.385f,.325f), Vec3(.530f,.490f,.420f) }, Vec3(.76f,.66f,.50f), .14f,.10f,.10f, .16f,.10f,.80f };
        const At a = locate(u, v, 0); clay::Mark mark;
        Vec3 c = clay::face(f, u, v, a.id, seed, tone(a.row, a.col), tint(a.row, a.col), mark);
        c = c*(1 + .05f*fbm2(u,v, 40,460,2,a.id+4) - .30f*b.m[1]);
        c = lerp(c, f.raw, .40f*sst(.0003f,.0011f,around.edge)*sst(.008f,.001f,b.m[2]));
        p.c = lerp(clay::joint(f, u, v, seed), c, b.m[0])*(1 - kit::kShade*saturate(-around.relief/.0042f));
        p.r = lerpf(.94f, f.rough - .10f*mark.ironed + .08f*b.m[1], b.m[0]);
    }
};

inline void addBricks(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<BurntBrick>(brickburnt, wall(.018f, 0, Vec3(0,0,0), .7f)),
        kit::built<OrangeBrick>(brickorange, wall(.018f, 0, Vec3(0,0,0), .7f)),
        kit::built<WhiteBrick>(brickwhite, wall(.012f, 0, Vec3(0,0,0), .8f)),
        kit::built<IronBrick>(brickiron, wall(.012f, 0, Vec3(0,0,0), .8f)),
        kit::built<RomanBrick>(brickroman, wall(.012f, 0, Vec3(0,0,0), .8f)),
    });
}
} // namespace materials
