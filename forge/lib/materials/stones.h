// The stones of New York beside its limestone: granite three ways, marble, travertine,
// glazed terracotta, and the two concretes of the sixties. One limestone used to stand
// for all of them.
#pragma once
#include "bricks.h"

namespace materials {
namespace rock {

// Granite is three minerals grown into each other. What tells one quarry from another
// is the colour of the feldspar and how much black mica there is.
struct Granite {
    Vec3  spar[3];                  // feldspar, dull to clear
    Vec3  quartz, mica;
    float grain = 9.f;              // the feldspar, millimetres
    float black = .20f;             // share of mica
};
struct Mineral { Vec3 c; float mica = 0, quartz = 0, edge = 0; int id = 0; };

inline Mineral grown(const Granite& g, float u, float v, float metres, int seed) {
    using namespace kit;
    const int big = std::max(8, (int)std::lround(metres*1000/g.grain)), small = big*2, fleck = (int)(big*2.6f);
    // crystals are not round: every border is pushed about by its neighbours
    const float wu = u + .30f/big*noise2(u,v, big,big,seed+1) + .10f/big*noise2(u,v, big*3,big*3,seed+3);
    const float wv = v + .30f/big*noise2(u,v, big,big,seed+2) + .10f/big*noise2(u,v, big*3,big*3,seed+4);
    const Cell a = cells(wu,wv, big,big,seed+5, .95f), q = cells(wu,wv, small,small,seed+6, .95f), m = cells(wu,wv, fleck,fleck,seed+7, .95f);
    Mineral out; out.id = a.id;
    out.c = ramp(g.spar, rnd(a.id,1));
    // cleavage: one side of a crystal catches more light than the other
    out.c = out.c*(1 + .09f*(a.dx*(rnd(a.id,2)-.5f) + a.dy*(rnd(a.id,3)-.5f))*2 + .05f*noise2(u,v, big*5,big*5,a.id));
    out.edge = sst(.10f,.0f, a.d2-a.d1);
    out.c = out.c*(1 - .10f*out.edge);
    out.quartz = (rnd(q.id,4) < .30f ? 1.f : 0.f)*sst(.0f,.14f, q.d2-q.d1);
    out.c = lerp(out.c, g.quartz*(1 + .16f*(rnd(q.id,5)-.5f)), .85f*out.quartz);
    // mica gathers: there are handfuls of it, and clear places
    const float where = g.black*(1 + 1.5f*fbm2(u,v, big/6+2,big/6+2,3,seed+8));
    out.mica = (rnd(m.id,6) < where ? 1.f : 0.f)*sst(.0f,.12f, m.d2-m.d1);
    out.c = lerp(out.c, g.mica*(1 + .5f*rnd(m.id,7)), .92f*out.mica);
    return out;
}

inline const Granite& grey()  { static const Granite g = { { Vec3(.555f,.545f,.530f), Vec3(.640f,.630f,.612f), Vec3(.730f,.720f,.700f) }, Vec3(.470f,.468f,.462f), Vec3(.150f,.148f,.150f), 8.f, .20f }; return g; }
inline const Granite& warm()  { static const Granite g = { { Vec3(.540f,.525f,.500f), Vec3(.605f,.588f,.560f), Vec3(.672f,.655f,.622f) }, Vec3(.485f,.478f,.465f), Vec3(.250f,.243f,.238f), 8.f, .13f }; return g; }
inline const Granite& pink()  { static const Granite g = { { Vec3(.560f,.470f,.425f), Vec3(.640f,.535f,.480f), Vec3(.720f,.625f,.570f) }, Vec3(.500f,.480f,.460f), Vec3(.165f,.150f,.148f), 11.f, .17f }; return g; }
inline const Granite& red()   { static const Granite g = { { Vec3(.360f,.170f,.135f), Vec3(.455f,.222f,.172f), Vec3(.545f,.300f,.235f) }, Vec3(.300f,.255f,.245f), Vec3(.120f,.104f,.102f), 13.f, .17f }; return g; }

// A joint filled flush and struck with a wet finger.
inline Vec3 pointing(float u, float v, int seed, Vec3 c) {
    using namespace kit;
    return c*(1 + .12f*noise2(u,v,860,860,seed+23) + .12f*fbm2(u,v,120,120,3,seed+22));
}
} // namespace rock

// Rock faced granite: foundations, the walls round a park, the feet of bridges. The
// margin was cut to a line, and what is inside it was struck off with a hammer.
struct RockFace : Ashlar {
    RockFace(Tile spec, int, int s) : Ashlar(spec, 4, 8, .011f, s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u, v, 1.5f); const int id = a.id;
        const float in = sst(.006f,.060f, a.d + .010f*fbm2(u,v, 40,40,3,id+5));
        // conchoidal hollows: each blow took a shell, and two shells meet in a ridge
        const Cell blow = cells(u + .012f*noise2(u,v,14,14,id+6), v + .012f*noise2(u,v,14,14,id+7), 26,26,id+8, 1.f);
        const float shell = blow.d1*blow.d1*(.6f + .8f*rnd(blow.id,1));
        const float lie = (rnd(blow.id,2)-.5f)*blow.dx + (rnd(blow.id,3)-.5f)*blow.dy;
        float face = in*(.0105f + .0035f*rnd(id,1) + .0085f*fbm2(u,v, 13,15,3,id+9) + .0060f*shell + .0075f*lie)
                   + .0011f*fbm2(u,v, 150,150,3,id+10) + .0005f*noise2(u,v, 560,560,seed+6) + arris(a.d, .003f);
        if (a.d < 0) face += 2.f*a.d;
        const float bed = -.0040f - .0030f*sst(.15f,.45f, fbm2(u,v, 30,30,3,seed+14)) + .0007f*fbm2(u,v,230,230,2,seed+15) - under(a.d);
        b.h = std::max(face, bed); b.id = id; b.m[0] = sst(-.0002f,.0008f, face-bed); b.m[1] = in; b.m[2] = a.d;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u, v, 0); const float t = tone(a.row,a.col), q = tint(a.row,a.col);
        const rock::Mineral g = rock::grown(rock::warm(), u, v, L, seed + 100*(a.id&7));
        Vec3 c = mulv(g.c, lerp(Vec3(.972f,.992f,1.012f), Vec3(1.028f,.997f,.962f), q))*(.965f + .06f*t);
        c = c*(1 + .10f*fbm2(u,v, 14,14,4,seed+20));
        // iron in the stone has coloured whole faces of it, most where the split followed an old seam
        const float seam = sst(.16f,.55f, fbm2(u,v, 16,20,5,a.id+21) + .34f*(rnd(a.id,8)-.62f));
        c = lerp(c, mulv(c, Vec3(1.06f,.98f,.86f)), .40f*seam);
        c = lerp(c, c*1.22f, .55f*sst(.0006f,.0030f,around.edge));     // a fresh crest is crushed white
        c = lerp(rock::pointing(u, v, seed, Vec3(.470f,.455f,.420f)), c, b.m[0]);
        p.c = c*(1 - kit::kShade*saturate(-around.relief/.0060f)); p.r = lerpf(.95f, .80f - .10f*g.quartz + .05f*seam, b.m[0]);
    }
};

// Red granite, polished: the foot of a shop and of a bank. The grain is the whole
// picture, so the face is flat and only the joints and a few dulled places break it.
struct RedGranite : Ashlar {
    RedGranite(Tile spec, int, int s) : Ashlar(spec, 2, 4, .0040f, s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u, v, .12f); const int id = a.id;
        float face = .0012f*(rnd(id,4)-.5f) + .0008f*(rnd(id,5)-.5f)*a.lx + arris(a.d, .0018f) + .00012f*fbm2(u,v, 8,8,2,id+6);
        if (a.d < 0) face += 3.f*a.d;
        const float bed = -.0022f + .0003f*fbm2(u,v,260,260,2,seed+15) - under(a.d);
        b.h = std::max(face, bed); b.id = id; b.m[0] = sst(-.0002f,.0005f, face-bed); b.m[2] = a.d;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u, v, 0); const rock::Mineral g = rock::grown(rock::red(), u, v, L, seed + 100*(a.id&15));
        Vec3 c = g.c*(.93f + .14f*tone(a.row,a.col))*(1 + .10f*fbm2(u,v, 12,12,3,a.id+20));
        c = lerp(c, c*1.35f + Vec3(.02f,.02f,.02f), .4f*sst(.0002f,.0009f,around.edge));
        const float dull = saturate(.35f + 1.2f*fbm2(u,v, 7,9,4,seed+24));
        c = lerp(rock::pointing(u, v, seed, Vec3(.330f,.300f,.280f)), c, b.m[0]);
        p.c = c*(1 - kit::kShade*saturate(-around.relief/.0025f));
        p.r = lerpf(.88f, .13f + .08f*g.mica + .09f*dull, b.m[0]);
    }
};

// Grey granite, flamed: steps, plinths, the ground floors of towers. A torch burst the
// surface off crystal by crystal.
struct FlamedGranite : Ashlar {
    FlamedGranite(Tile spec, int, int s) : Ashlar(spec, 2, 4, .0060f, s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u, v, .5f); const int id = a.id;
        const int n = (int)(L*1000/7);
        const Cell k = cells(u + .4f/n*noise2(u,v,n,n,id+3), v + .4f/n*noise2(u,v,n,n,id+4), n,n,seed+5, .95f);
        const float burst = (rnd(k.id,1)-.5f) + 1.2f*((rnd(k.id,2)-.5f)*k.dx + (rnd(k.id,3)-.5f)*k.dy);
        float face = .0014f*(rnd(id,4)-.5f) + arris(a.d, .0020f) + .0010f*burst + .0007f*fbm2(u,v, 90,90,3,id+6) + .0006f*fbm2(u,v, 26,26,2,id+7);
        if (a.d < 0) face += 2.4f*a.d;
        const float bed = -.0036f + .0005f*fbm2(u,v,240,240,2,seed+15) - under(a.d);
        b.h = std::max(face, bed); b.id = id; b.m[0] = sst(-.0002f,.0006f, face-bed); b.m[1] = burst; b.m[2] = a.d;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u, v, 0); const rock::Mineral g = rock::grown(rock::grey(), u, v, L, seed + 100*(a.id&15));
        Vec3 c = g.c*(.92f + .14f*tone(a.row,a.col))*(1 + .07f*fbm2(u,v, 12,12,4,seed+20) + .05f*b.m[1]);
        c = lerp(c, Vec3(.62f,.61f,.595f), .16f);                       // burst faces scatter, the grain is veiled
        c = lerp(rock::pointing(u, v, seed, Vec3(.420f,.412f,.395f)), c, b.m[0]);
        p.c = c*(1 - kit::kShade*saturate(-around.relief/.0030f)); p.r = lerpf(.94f, .76f - .12f*g.quartz, b.m[0]);
    }
};

// White marble with grey veins, honed: lobbies, banks, the better doorways. The slabs
// were sawn from one block and set beside each other, so a vein runs on at a slant.
struct Marble : Ashlar {
    Marble(Tile spec, int, int s) : Ashlar(spec, 2, 4, .0028f, s) {}
    // The cloudy bands first, then hard dark threads inside them.
    float bands(float u, float v, int id, float& thread) const {
        using namespace kit;
        const float du = u + .050f*fbm2(u,v, 5,6,4,seed+30) + .13f*(rnd(id,9)-.5f), dv = v + .060f*fbm2(u,v, 6,5,4,seed+31) + .13f*(rnd(id,10)-.5f);
        // whole numbers, so that the slant closes over the tile
        const float x = 3*du + 5*dv + .55f*fbm2(du,dv, 4,4,3,seed+32), y = 5*du + 9*dv + .60f*fbm2(du,dv, 7,6,4,seed+36);
        const float body = sst(.50f,1.f, .5f + .5f*std::sin(2*kPi*x))*saturate(.55f + 1.1f*fbm2(u,v, 6,7,3,seed+33));
        // a thread runs along its band from one end to the other, thick here and nearly gone there
        const float fat = .010f + .030f*saturate(.35f + 1.2f*noise2(u,v,10,12,seed+34));
        const float at = std::fabs(fr(x - .20f + .05f*fbm2(u,v, 30,26,3,seed+35)) - .5f), at2 = std::fabs(fr(y) - .5f);
        thread = sst(fat, .25f*fat, at)*saturate(.62f + 1.3f*fbm2(u,v, 5,5,3,seed+37)) + .40f*sst(.030f,.006f, at2)*sst(.0f,.40f, fbm2(u,v, 6,7,3,seed+39));
        return body;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u, v, .10f); const int id = a.id;
        float face = .0010f*(rnd(id,4)-.5f) + arris(a.d, .0014f) + .00010f*fbm2(u,v, 9,9,2,id+6) + .00005f*fbm2(u,v,500,500,2,seed+7);
        if (a.d < 0) face += 3.f*a.d;
        const float bed = -.0016f + .0003f*fbm2(u,v,260,260,2,seed+15) - under(a.d);
        b.h = std::max(face, bed); b.id = id; b.m[0] = sst(-.0002f,.0005f, face-bed); b.m[2] = a.d;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u, v, 0); float thread = 0; const float body = bands(u, v, a.id, thread);
        const float t = tone(a.row,a.col), sugar = fbm2(u,v, 540,540,2,seed+20);
        Vec3 c = lerp(Vec3(.770f,.762f,.742f), Vec3(.812f,.806f,.788f), t)*(1 + .035f*fbm2(u,v, 14,14,4,seed+21) + .022f*sugar);
        c = lerp(c, Vec3(.600f,.606f,.612f), .52f*body);
        c = lerp(c, Vec3(.330f,.338f,.350f), .62f*saturate(thread));
        c = lerp(c, Vec3(.690f,.590f,.440f), .30f*sst(.25f,.60f, fbm2(u,v, 5,6,4,seed+38))*sst(.05f,.6f,body));    // a trace of rust along some bands
        c = lerp(rock::pointing(u, v, seed, Vec3(.560f,.548f,.520f)), c, b.m[0]);
        p.c = c*(1 - kit::kShade*saturate(-around.relief/.0020f));
        p.r = lerpf(.85f, .24f + .06f*sugar + .08f*saturate(.4f + fbm2(u,v, 6,6,4,seed+24)), b.m[0]);
    }
};

// Travertine, cut along its bed: the plazas and lobbies of the sixties. It was laid
// down by springs, in bands, with the holes of the reeds that rotted out of it.
struct Travertine : Ashlar {
    Travertine(Tile spec, int, int s) : Ashlar(spec, 2, 4, .0040f, s) {}
    // The water line: bands wander a little and never cross.
    float level(float u, float v, int id) const { return v + .010f*kit::fbm2(u,v, 5,7,4,seed+40) + .25f*(kit::rnd(id,9)-.5f); }
    float holes(float u, float v, int id) const {
        using namespace kit;
        const float y = level(u, v, id), rich = .30f + .70f*sst(-.20f,.30f, fbm2(u,y, 6,40,2,seed+41));
        const float a = spots(u + .004f*noise2(u,v,90,90,seed+42), y, 66,210,seed+43, .26f*rich, .12f,.42f);
        const float c = spots(u + .002f*noise2(u,v,160,160,seed+44), y, 190,400,seed+45, .30f*rich, .12f,.46f);
        return std::max(sst(0.f,.45f,a), .7f*sst(0.f,.5f,c));
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u, v, .5f); const int id = a.id; const float hole = holes(u, v, id);
        const float filled = rnd((int)(u*40)*131 + (int)(v*90), id) < .35f ? 1.f : 0.f;
        float face = .0012f*(rnd(id,4)-.5f) + arris(a.d, .0018f) + .00020f*fbm2(u,level(u,v,id), 12,160,3,seed+6) + .00012f*fbm2(u,v,480,480,2,seed+7)
                   - hole*(filled > .5f ? .0004f : .0036f);
        if (a.d < 0) face += 2.4f*a.d;
        const float bed = -.0026f + .0004f*fbm2(u,v,260,260,2,seed+15) - under(a.d);
        b.h = a.d > .002f ? face : std::max(face, bed); b.id = id; b.m[0] = a.d > .002f ? 1.f : sst(-.0002f,.0005f, face-bed); b.m[1] = hole; b.m[2] = a.d; b.m[4] = filled;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 band[6] = { Vec3(.560f,.465f,.350f), Vec3(.640f,.550f,.430f), Vec3(.700f,.620f,.505f), Vec3(.745f,.678f,.570f), Vec3(.775f,.720f,.625f), Vec3(.800f,.755f,.672f) };
        const At a = locate(u, v, 0); const float y = level(u, v, a.id);
        const float wide = fbm2(u,y, 2,18,3,seed+46), thin = fbm2(u,y, 4,95,3,seed+47), hair = fbm2(u,y, 10,330,2,seed+48);
        Vec3 c = ramp(band, saturate(.58f + .55f*wide + .42f*thin))*(.955f + .09f*tone(a.row,a.col));
        c = c*(1 + .055f*hair + .035f*fbm2(u,v, 420,420,2,seed+22));
        c = lerp(c, b.m[4] > .5f ? Vec3(.665f,.610f,.520f) : Vec3(.440f,.360f,.262f), (b.m[4] > .5f ? .50f : .72f)*b.m[1]);
        c = lerp(rock::pointing(u, v, seed, Vec3(.590f,.540f,.460f)), c, b.m[0]);
        p.c = c*(1 - kit::kShade*saturate(-around.relief/.0025f));
        p.r = lerpf(.90f, .42f + .08f*hair + .40f*b.m[1]*(1-.6f*b.m[4]), b.m[0]);
    }
};

// Glazed terracotta: the skins of the towers of 1910-1930. Hollow blocks pressed in a
// mould and glazed cream to look like stone. It gives itself away by being too even,
// by the fine net of cracks in the glaze, and by blocks that were changed later.
struct Terracotta : Ashlar {
    Terracotta(Tile spec, int, int s) : Ashlar(spec, 4, 8, .0060f, s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u, v, .35f); const int id = a.id;
        // pressed clay warps in the fire: every block bellies or sinks a little
        const float belly = (1 - sq(2*a.lx/W))*(1 - sq(2*a.ly/H));
        float face = .0020f*(rnd(id,4)-.5f) + .0020f*(rnd(id,5)-.4f)*belly + .004f*(rnd(id,6)-.5f)*a.lx + arris(a.d, .0050f)
                   + .00050f*fbm2(u,v, 24,28,3,id+7) + .00008f*fbm2(u,v,360,360,2,seed+7);
        if (a.d < 0) face += 2.f*a.d;
        const float bed = -.0044f - .0022f*sst(.20f,.46f, fbm2(u,v, 30,30,3,seed+10)) + .0005f*fbm2(u,v,240,240,2,seed+15) - under(a.d);
        b.h = std::max(face, bed); b.id = id; b.m[0] = sst(-.0002f,.0006f, face-bed); b.m[2] = a.d;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u, v, 0); const int id = a.id; const float t = tone(a.row,a.col), q = tint(a.row,a.col), d = b.m[2];
        Vec3 c = lerp(Vec3(.722f,.690f,.612f), Vec3(.756f,.727f,.652f), t) + Vec3(.006f,.001f,-.008f)*(2*q-1);
        c = c*(1 + .045f*fbm2(u,v, 20,22,4,id+20));
        // the glaze was sprayed: a fine speckle of darker drops
        const float drop = spots(u,v, 380,380,id+21, .16f, .10f,.36f); c = c*(1 - .16f*sst(0.f,.6f,drop));
        const float net = clay::crazing(u, v, L, 24.f, id+31)*sst(.35f,.95f, rnd(id,30));
        c = c*(1 - .20f*net);
        // corners knocked off to the biscuit
        const float lost = sst(.56f,.66f, fbm2(u,v, 46,46,4,id+33) + .40f*sst(.014f,.0005f,d) + .30f*(rnd(id,34)-.6f));
        c = lerp(c, Vec3(.640f,.470f,.345f)*(1 + .16f*fbm2(u,v, 240,240,3,seed+37)), lost);
        c = lerp(rock::pointing(u, v, seed, Vec3(.500f,.476f,.424f)), c, b.m[0]);
        p.c = c*(1 - kit::kShade*saturate(-around.relief/.0040f));
        p.r = lerpf(.92f, lerpf(.30f + .10f*sst(0.f,.6f,drop) + .10f*net, .86f, lost), b.m[0]);
    }
};

// Concrete cast against sawn boards: the year 1965. Each board left its own height, its
// grain and its knots, and between two of them the paste ran out in a fin.
struct BoardConcrete {
    static constexpr int boards = 20;            // a hand wide each, standing upright
    int seed; float L;
    BoardConcrete(Tile spec, int, int s) : seed(s), L(spec.metres) {}
    struct At { float x, d; int id; };
    At locate(float u, float v) const {
        At a; const float X = u*boards; const int i = wrapi((int)std::floor(X), boards); a.x = fr(X) - .5f;
        a.d = (.5f - std::fabs(a.x))*L/boards;
        const float cut = kit::rnd(i + seed*77, 1); const bool upper = fr(v + cut) > .5f;     // boards end somewhere, each at its own height
        a.d = std::min(a.d, L*std::min(std::min(fr(v+cut), 1-fr(v+cut)), std::fabs(fr(v+cut)-.5f)) + .0012f);
        a.id = i*4 + (upper ? 1 : 0) + seed*911 + 7;
        return a;
    }
    float wood(float u, float v, int id, float& knot) const {
        using namespace kit;
        const Cell k = cells(u + kit::rnd(id,5), v, boards,6,id+3, .7f); const bool has = rnd(k.id,2) < .22f;
        const float r = std::sqrt(sq(k.dx*L/boards) + sq(k.dy*L/6*.55f)); knot = has ? sst(.016f,.006f,r) : 0;
        const float push = has ? .30f*std::exp(-r/.022f) : 0;            // the grain flows round a knot
        return fbm2(u + push*.010f*(k.dx > 0 ? 1.f : -1.f), v, 260,9,3,id+4) + (has ? .8f*std::sin(r*900)*std::exp(-r/.012f) : 0);
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u, v); float knot = 0; const float grain = wood(u, v, a.id, knot);
        const float edge = a.d + .0008f*fbm2(u,v, 160,160,2,seed+4), fin = saturate(.35f + 1.5f*fbm2(u,v, 30,14,3,seed+5));
        const float air = spots(u + .001f*noise2(u,v,200,200,seed+7), v, 230,230,seed+8, .05f, .08f,.38f), big = spots(u,v, 80,80,seed+9, .035f, .05f,.26f);
        b.h = .0032f*(rnd(a.id,1)-.5f) + .004f*(rnd(a.id,2)-.5f)*a.x*.1f + .00055f*grain - .0006f*knot + .0006f*fbm2(u,v, 70,50,3,seed+3)
            + .0034f*fin*sst(.0026f,.0004f,edge) - .0014f*(1-fin)*sst(.0024f,.0006f,edge)
            - .0010f*sst(0.f,.55f,air) - .0026f*sst(0.f,.6f,big);
        b.id = a.id; b.m[0] = std::max(.5f*sst(0.f,.55f,air), sst(0.f,.45f,big)); b.m[1] = grain; b.m[2] = fin*sst(.0030f,.0006f,edge); b.m[4] = knot;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.575f,.560f,.528f)*(1 + .085f*(rnd(b.id,6)-.5f) + .09f*fbm2(u,v, 7,6,5,seed+20) + .06f*fbm2(u,v, 44,30,3,seed+21) + .055f*fbm2(u,v, 560,560,2,seed+22));
        c = c*(1 + .070f*b.m[1] - .10f*b.m[4]);
        c = lerp(c, Vec3(.645f,.628f,.590f), .55f*b.m[2]);
        c = c*(1 - .40f*b.m[0]);
        p.c = c*(1 - kit::kShade*saturate(-around.relief/.0030f)); p.r = .86f + .05f*b.m[1] + .04f*b.m[0];
    }
};

// Precast panels with the stones washed out: towers and garages of the sixties and
// seventies. River pebbles, half in the paste, as many colours as the river had.
struct PebblePanel {
    static constexpr float side = 1.2f;
    int seed; float L;
    PebblePanel(Tile spec, int, int s) : seed(s), L(spec.metres) {}
    float joint(float u, float v) const {        // to the nearest edge of a panel
        const float x = fr(u*L/side + .27f)*side, y = fr(v*L/side + .31f)*side;
        return std::min(std::min(x, side-x), std::min(y, side-y));
    }
    struct Stone { float up = 0; int id = 0; };
    Stone stone(float u, float v) const {
        using namespace kit; Stone s;
        static const float mm[2] = { 19.f, 10.f }, share[2] = { .62f, .80f };
        for (int k = 0; k < 2; ++k) {
            const int n = (int)std::lround(L*1000/mm[k]);
            const Cell c = cells(u + .25f/n*noise2(u,v,n,n,seed+k+1), v + .25f/n*noise2(u,v,n,n,seed+k+3), n,n,seed+k+5, .8f);
            if (rnd(c.id,1) > share[k]) continue;
            // each lies its own way
            const float w = 6.28f*rnd(c.id,2), cs = std::cos(w), sn = std::sin(w), ex = (c.dx*cs + c.dy*sn), ey = (-c.dx*sn + c.dy*cs)*(1.15f + .5f*rnd(c.id,3));
            const float r = .30f + .15f*rnd(c.id,4), q = (ex*ex + ey*ey)/(r*r); if (q >= 1) continue;
            const float up = std::sqrt(1 - q)*r*mm[k]*.001f*(.55f + .35f*rnd(c.id,5)); if (up > s.up) { s.up = up; s.id = c.id; }
        }
        return s;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const Stone s = stone(u, v); const float d = joint(u, v);
        const float rim = sst(.016f,.020f, d + .0010f*noise2(u,v,120,120,seed+9));      // a smooth margin was left round every panel
        const float paste = .0004f*fbm2(u,v, 300,300,3,seed+10) + .0006f*fbm2(u,v, 40,40,3,seed+11);
        float h = lerpf(.0022f + .3f*paste, paste + s.up, rim) + .0020f*(rnd((int)(fr(u+.135f)*2)*7 + (int)(fr(v+.155f)*2), seed)-.5f);
        h -= .0085f*sst(.0056f,.0044f, d);
        b.h = h; b.id = s.id; b.m[0] = rim*sst(.0002f,.0010f, s.up); b.m[1] = rim; b.m[2] = sst(.0058f,.0046f, d);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 river[7] = { Vec3(.330f,.310f,.290f), Vec3(.450f,.400f,.340f), Vec3(.545f,.470f,.380f), Vec3(.600f,.555f,.490f), Vec3(.560f,.545f,.525f), Vec3(.680f,.640f,.570f), Vec3(.760f,.735f,.690f) };
        const float own = rnd(b.id,6);
        Vec3 paste = Vec3(.590f,.565f,.515f)*(1 + .10f*fbm2(u,v, 420,420,2,seed+20) + .06f*fbm2(u,v, 9,9,4,seed+21));
        Vec3 pebble = ramp(river, own)*(1 + .10f*fbm2(u,v, 260,260,2,b.id+22) + .08f*(rnd(b.id,7)-.5f));
        if (rnd(b.id,8) < .12f) pebble = pebble*(1 + .22f*sst(.0f,.5f, noise2(u,v, 190,190,b.id+23)));     // a quartz vein through some
        Vec3 c = lerp(paste, pebble, b.m[0]);
        c = lerp(c, Vec3(.215f,.212f,.205f)*(1 + .10f*noise2(u,v,300,300,seed+24)), b.m[2]);                // the sealant between panels
        p.c = c*(1 - kit::kShade*saturate(-around.relief/.0040f));
        p.r = lerpf(lerpf(.93f, .58f + .14f*own, b.m[0]), .62f, b.m[2]);
    }
};

inline void addStones(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<RockFace>(rockface, wall(.024f, 0, Vec3(0,0,0), .8f)),
        kit::built<RedGranite>(redgranite, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<FlamedGranite>(flamed, wall(.010f, 0, Vec3(0,0,0), .8f)),
        kit::built<Marble>(marble, wall(.004f, 0, Vec3(0,0,0), .6f)),
        kit::built<Travertine>(travertine, wall(.006f, 0, Vec3(0,0,0), .6f)),
        kit::built<Terracotta>(terracotta, wall(.014f, 0, Vec3(0,0,0), .8f)),
        kit::built<BoardConcrete>(boardmarked, wall(.010f, 0, Vec3(0,0,0), .7f)),
        kit::built<PebblePanel>(pebbled, wall(.012f, 0, Vec3(0,0,0), .8f)),
    });
}
} // namespace materials
