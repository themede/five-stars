// What lies over a thing rather than what it is made of: paint on steel and on the walls of
// a room, wallpaper, velvet, rust; and with them slates, tarred piles, a concrete roadway and wet sand.
#pragma once
#include "metals.h"
#include "street.h"

namespace materials {
// Steel under one good coat: the spray's orange peel, a few dents, scratches down to the primer.
struct SteelPaint {
    float L; int seed;
    SteelPaint(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float dent = spots(u,v, 7,7,seed+3, .30f, .10f,.34f), nick = spots(u,v, 26,26,seed+4, .10f, .05f,.16f)*sst(.0f,.3f,noise2(u,v,5,5,seed+6));
        const float line = sst(.90f,.99f, ridge2(u + .06f*noise2(u,v,3,3,seed+8),v, 5,31,2,seed+5))*sst(.05f,.45f,noise2(u,v,7,7,seed+7));
        b.h = .00005f*fbm2(u,v, 110,110,3,seed+1) + .0010f*fbm2(u,v, 3,3,3,seed+2) - .0009f*dent*dent*(3-2*dent) - .00016f*line - .00022f*sst(.1f,.5f,nick);
        b.m[0] = std::max(.55f*line, sst(.1f,.4f,nick)); b.m[1] = dent;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.560f,.562f,.565f)*(1 + .030f*fbm2(u,v, 5,5,5,seed+20) + .015f*fbm2(u,v, 60,60,3,seed+21));
        c = lerp(c, Vec3(.700f,.690f,.670f), .55f*b.m[0]);
        p.c = c; p.r = .43f + .05f*fbm2(u,v, 9,9,4,seed+22) + .22f*b.m[0] + .03f*fbm2(u,v, 120,120,2,seed+23);
    }
};

// A wall of a room: rolled paint, many coats of it. The roller leaves a fine nap, the brush a smooth
// band where it cut in; an old hole was filled and painted over. No crack: there is one only where one is wanted.
struct WallPaint {
    float L; int seed;
    WallPaint(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float lane = .5f + .5f*noise2(u,v, 13,3,seed+1), fill = spots(u + .03f*noise2(u,v,9,9,seed+8),v + .03f*noise2(u,v,9,9,seed+9), 5,5,seed+2, .30f, .08f,.22f);
        const float nap = fbm2(u,v, 380,300,2,seed+3)*(1 - .75f*sst(.0f,.5f,fill));
        b.h = .00034f*nap*(.7f + .5f*lane) + .00025f*sst(.0f,.25f,fill);      // no slow waves: eight bits turn them into rings b.m[0] = fill; b.m[1] = lane;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float lap = sst(.55f,.80f, b.m[1]); Vec3 c = Vec3(.800f,.797f,.786f)*(1 + .022f*fbm2(u,v, 5,5,5,seed+20) - .010f*lap + .004f*b.m[0]);
        p.c = c*(1 + .035f*clampf(around.edge/.0003f,-1,1)); p.r = .74f + .05f*fbm2(u,v, 8,8,4,seed+21) - .05f*lap;
    }
};

// Wallpaper in lengths of half a metre. Stripes for a hall, ogees with a palmette for a parlour; near white, the room gives the colour.
template<bool Damask> struct RoomPaper {
    static constexpr int kLengths = 2;
    float L; int seed;
    RoomPaper(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    static float ogee(float x, float y) {                            // one motif in -.5...5, mirrored; 1 on the print
        using namespace kit;
        x = std::fabs(x); const float tau = 6.2831853f, line = .245f + .205f*std::cos(tau*y);
        const float leaf = .018f + .016f*std::fabs(std::sin(4.5f*tau*y)); float on = sst(.006f,-.006f, std::fabs(x-line) - leaf);
        const float px = x, py = y + .02f, r = std::sqrt(px*px + py*py), a = std::atan2(px, py);         // a palmette: seven fingers from one root
        const float finger = .5f + .5f*std::cos(7*a), reach = .30f*(.62f + .38f*finger)*(a < 2.0f ? 1.f - .22f*a : .56f - .30f*sst(2.f,3.f,a));
        on = std::max(on, sst(.006f,-.006f, r - reach)*(1 - sst(.004f,-.004f, std::fabs(r - .075f) - .010f)));
        on = std::max(on, sst(.005f,-.005f, std::sqrt(px*px + (y-.46f)*(y-.46f)) - .045f)); return on;
    }
    float print(float u, float v) const {
        using namespace kit;
        if (Damask) { const float x = u*4, y = v*3; const int col = (int)std::floor(x); return ogee(fr(x)-.5f, fr(y + (col&1 ? .5f : 0.f))-.5f); }
        const float x = fr(u*16), wide = sst(-.02f,.02f, .25f - std::fabs(x-.5f)), pin = sst(.012f,.0f, std::fabs(std::fabs(x-.5f)-.36f) - .010f); return std::max(wide, pin);
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*kLengths, join = L/kLengths*std::min(fr(x),1-fr(x)), on = print(u + .0006f*noise2(u,v,40,40,seed+6), v + .0006f*noise2(u,v,40,40,seed+7));
        b.h = .00012f*on + .00006f*fbm2(u,v, 260,260,2,seed+1) + .0008f*fbm2(u,v, 4,4,3,seed+2) - .00022f*sst(.0010f,.0002f,join); b.m[0] = on; b.m[1] = join; b.id = wrapi((int)std::floor(x),kLengths) + 5;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float on = b.m[0]*(.90f + .16f*fbm2(u,v, 120,120,3,seed+20)); Vec3 c = lerp(Vec3(.790f,.780f,.755f), Damask ? Vec3(.655f,.638f,.600f) : Vec3(.690f,.676f,.645f), on);
        c = c*(1 + .020f*fbm2(u,v, 5,5,4,seed+21) + .018f*(rnd(b.id,2)-.5f) - .10f*sst(.0012f,.0002f,b.m[1])); p.c = c; p.r = .80f - .16f*b.m[0] + .03f*fbm2(u,v, 30,30,3,seed+22);
    }
};

// Bare iron after years outside: scale in layers, pits, brighter where it has just let go.
struct RustPlate {
    float L; int seed;
    RustPlate(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float q = fbm2(u + .02f*noise2(u,v,9,9,seed+9),v, 11,11,6,seed+1), a = sst(-.02f,.02f,q-.08f), c = sst(-.02f,.02f,q+.16f), pit = spots(u,v, 90,90,seed+2, .35f, .10f,.36f);
        b.h = .0005f*a + .0005f*c + .0004f*fbm2(u,v, 120,120,4,seed+3) - .0007f*sst(0.f,.7f,pit); b.m[0] = a; b.m[1] = c; b.m[2] = pit; b.m[3] = q;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float run = noise2(u,v, 70,3,seed+20), t = -.15f + .13f*sst(-.16f,.22f,b.m[3]-.08f) - .15f*(1-sst(-.20f,.16f,b.m[3]+.16f)) + .20f*run + .26f*fbm2(u,v, 34,26,5,seed+21);
        Vec3 c = metal::rust(u,v, t, seed); c = lerp(c, Vec3(.620f,.360f,.170f), .10f*sst(.03f,.0f,std::fabs(b.m[3]-.08f)));      // tones run into each other: hard ones are camouflage
        p.c = c*(1 - .5f*sst(.2f,.8f,b.m[2]))*(1 - 2*kShade*saturate(-around.relief/.0009f)); p.r = .90f - .08f*b.m[0];
    }
};

// Velvet: the pile leans one way, a hand has turned it in places.
struct Velvet {
    float L; int seed;
    Velvet(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    float nap(float u, float v) const { using namespace kit; return fbm2(u + .05f*noise2(u,v,5,5,seed+4),v, 11,8,5,seed+1); }
    void shape(float u, float v, kit::Body& b) const { using namespace kit; b.m[0] = nap(u,v); b.h = .00016f*fbm2(u,v, 250,120,2,seed+2) + .0005f*b.m[0]; }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float lie = sst(-.55f,.55f,b.m[0]); Vec3 c = Vec3(.520f,.515f,.512f)*(.93f + .14f*lie)*(1 + .12f*fbm2(u,v, 240,110,2,seed+20));
        p.c = c; p.r = .94f - .12f*lie;
    }
};

// Slates, each split by hand: no two of one tone, a corner gone here and there.
struct SlateRoof {
    static constexpr int kAcross = 10, kCourses = 12;
    float L; int seed; kit::Scattered tone;
    SlateRoof(Tile spec, int, int s) : L(spec.metres), seed(s), tone(std::vector<int>(kCourses, kAcross), s+3) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        v = 1 - v; const float y = v*kCourses + .05f*noise2(u,v, 30,kCourses,seed+1); const int row = wrapi((int)std::floor(y),kCourses); const float t = fr(y);
        const float x = u*kAcross + (row&1 ? .5f : 0) + .10f*(rnd(row,2)-.5f); const int col = wrapi((int)std::floor(x),kAcross), id = row*kAcross + col + 7 + seed*61;
        const float side = L/kAcross*std::min(fr(x),1-fr(x)) - .0014f - .0012f*rnd(id,5), low = L/kCourses*(1-t);
        const float corner = rnd(id,4) > .90f ? side + low - (.018f + .030f*rnd(id,6)) + .006f*fbm2(u,v, 60,60,3,seed+8) : 1.f, on = std::min(side, corner);
        const float split = .0009f*fbm2(u + .3f*rnd(id,7),v, 26,40,4,seed+4) + .0007f*sst(-.03f,.03f, fbm2(u + .3f*rnd(id,7),v, 9,12,4,seed+5));
        b.h = (.0062f*t + .0016f*(rnd(id,1)-.5f) + split + .0010f*(fr(x)-.5f)*(rnd(id,8)-.5f))*sst(-.0008f,.0008f,on) - .0040f*sst(.0025f,.0f,low); b.id = id; b.m[0] = sst(.0008f,-.0008f,on); b.m[1] = t; b.m[2] = tone(row,col);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 kinds[4] = { Vec3(.452f,.464f,.484f), Vec3(.468f,.474f,.482f), Vec3(.462f,.476f,.470f), Vec3(.472f,.462f,.474f) };
        Vec3 c = kinds[(int)(rnd(b.id,2)*3.999f)]*(.88f + .24f*b.m[2])*(1 + .10f*fbm2(u + .3f*rnd(b.id,7),v, 14,50,4,seed+20) + .05f*sst(.0002f,.0010f,around.edge));
        c = c*(1 - .55f*b.m[0])*(1 - .34f*sst(.09f,.0f,b.m[1])); p.c = c*(1 - .8f*kShade*saturate(-around.relief/.0050f)); p.r = .62f + .10f*fbm2(u,v, 40,40,3,seed+21) + .2f*b.m[0];
    }
};

// A pile or a balk that has stood in the harbour: tar gone grey, checked along the grain (upright).
struct PierTimber {
    float L; int seed;
    PierTimber(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float w = u + .010f*noise2(u,v, 4,3,seed+7), grain = fbm2(w,v, 90,5,4,seed+1), soft = noise2(w,v, 34,2,seed+2);
        float check = 0;                                       // a check is a lens along the grain, never a wandering line
        for (int k = 0; k < 3; ++k) { const Cell c = cells(w + .004f*noise2(u,v, 5,9,seed+40+k),v + .37f*k, 11+4*k,3+k,seed+3+k,.9f); if (rnd(c.id,1) > .62f) continue;
            const float half = .30f + .18f*rnd(c.id,2), q = 1 - sq(c.dy/half); if (q > 0) check = std::max(check, sst(0.f,.45f, 1 - std::fabs(c.dx)/((.020f + .035f*rnd(c.id,3))*q + .001f))); }
        b.h = .0016f*grain + .0022f*soft - .0085f*check; b.m[0] = check; b.m[1] = grain; b.m[2] = soft;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 stops[4] = { Vec3(.250f,.215f,.185f), Vec3(.350f,.310f,.270f), Vec3(.445f,.405f,.360f), Vec3(.540f,.505f,.455f) };
        Vec3 c = ramp(stops, .46f + .42f*b.m[1] + .22f*b.m[2] + .22f*fbm2(u,v, 7,4,4,seed+20)); c = lerp(c, Vec3(.130f,.115f,.105f), .85f*sst(.1f,.7f,b.m[0]));
        p.c = c*(1 - 1.5f*kShade*saturate(-around.relief/.0040f)); p.r = .86f - .12f*sst(.1f,.6f,b.m[2]);
    }
};

// A roadway of concrete: slabs, a tarred joint, the grooves of the rake across it.
struct RoadSlab {
    float L; int seed;
    RoadSlab(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u + .0010f*noise2(u,v, 9,9,seed+1), across = L*std::min(fr(x),1-fr(x)), along = L*std::fabs(fr(v + .0010f*noise2(u,v, 9,9,seed+2)) - .5f), e = std::min(across, along) - .0065f;
        const float rake = sst(.55f,.95f, std::cos(6.2831853f*(u*160 + .35f*noise2(u,v, 12,30,seed+3))))*sst(-.55f,.20f, noise2(u,v, 5,5,seed+4)), stones = sst(.10f,.45f, fbm2(u,v, 9,9,5,seed+5));
        const Cell c = cells(u,v, 230,230,seed+6); const float stone = stones*sst(.50f,.28f,c.d1)*(rnd(c.id,1) > .35f ? 1.f : 0.f);
        b.h = (-.0011f*rake*(1-.7f*stones) + .0006f*fbm2(u,v, 220,220,3,seed+7) + .0007f*stone)*sst(-.001f,.004f,e) - .0022f*sst(.0015f,-.0015f,e); b.m[0] = sst(.0015f,-.0015f,e); b.m[1] = stone; b.id = c.id; b.m[2] = e;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 river[4] = { Vec3(.500f,.480f,.455f), Vec3(.590f,.565f,.525f), Vec3(.660f,.640f,.605f), Vec3(.545f,.510f,.465f) };
        Vec3 c = Vec3(.625f,.615f,.590f)*(1 + .06f*fbm2(u,v, 6,6,6,seed+20) + .06f*fbm2(u,v, 240,240,2,seed+21)); c = lerp(c, ramp(river, rnd(b.id,3)), .75f*b.m[1]);
        c = c*(1 - .8f*kShade*saturate(-around.relief/.0012f)); p.c = lerp(c, Vec3(.115f,.113f,.112f), .93f*b.m[0]); p.r = lerpf(.90f - .10f*b.m[1], .55f, b.m[0]);
    }
};

// Sand the last wave has just left: flat, dark, with the lines of its edge and what it dropped.
struct WetSand {
    float L; int seed;
    WetSand(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float y = v*3 + .10f*noise2(u,v, 4,3,seed+1) + .04f*noise2(u,v, 11,3,seed+2), k = fr(y), edge = sst(.10f,.0f,k)*sst(-.35f,.35f, noise2(u,v, 5,3,seed+3)), shell = spots(u + .004f*noise2(u,v,60,60,seed+8),v, 70,48,seed+4, .035f, .07f,.24f), hole = 0.f;
        b.h = .0016f*fbm2(u,v, 5,8,4,seed+6) + .0016f*edge + .0004f*fbm2(u,v, 300,300,2,seed+7) + .0022f*sst(0.f,.5f,shell) - .0025f*sst(0.f,.5f,hole); b.m[0] = edge; b.m[1] = shell; b.m[2] = hole; b.id = cells(u + .004f*noise2(u,v,60,60,seed+8),v, 70,48,seed+4,.8f).id;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.470f,.405f,.315f)*(1 + .09f*fbm2(u,v, 5,7,5,seed+20) + .10f*fbm2(u,v, 420,420,2,seed+21) - .13f*b.m[0] + .05f*fbm2(u,v, 3,26,4,seed+23));
        c = lerp(c, lerp(Vec3(.640f,.600f,.530f), Vec3(.340f,.305f,.285f), rnd(b.id,6) > .6f ? 1.f : 0.f), sst(.05f,.25f,b.m[1])); c = c*(1 - .6f*sst(0.f,.5f,b.m[2]));
        p.c = c*(1 - kShade*saturate(-around.relief/.0020f)); p.r = .46f + .16f*b.m[0] + .06f*fbm2(u,v, 9,9,3,seed+22);
    }
};

inline void addCoats(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<SteelPaint>(steelpaint, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<WallPaint>(wallpaint, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<RoomPaper<false>>(stripepaper, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<RoomPaper<true>>(damask, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<RustPlate>(rustplate, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<Velvet>(velvet, wall(.004f, 0, Vec3(0,0,0), .8f)),
        kit::built<SlateRoof>(slateroof, wall(.012f, 0, Vec3(0,0,0), .8f)),
        kit::built<PierTimber>(piertimber, wall(.014f, 0, Vec3(0,0,0), .8f)),
        kit::built<RoadSlab>(roadslab, wall(.006f, 0, Vec3(0,0,0), .8f)),
        kit::built<WetSand>(wetsand, wall(.008f, 0, Vec3(0,0,0), .8f)),
    });
}
} // namespace materials
