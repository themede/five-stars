// What lies on a floor or on a roof, made in rolls or poured: terrazzo, carpet,
// linoleum, roofing felt; and the sand of a beach. All are neutral: the game divides the map by its
// mean and multiplies by the colour of the object. None has joints of its own,
// because the geometry lays the checks and the borders.
#pragma once
#include "walls_kit.h"

namespace materials {

// Marble chips in cement, ground flat and polished. Three sizes of chip, thrown
// in one after another; a chip that lands on a bigger one is not seen.
struct Terrazzo {
    float L; int seed; kit::Plane crack;
    Terrazzo(Tile spec, int size, int s) : L(spec.metres), seed(s), crack(size) {
        std::fill(crack.v.begin(), crack.v.end(), -.01f);
        for (int i = 0; i < 4; ++i)
            kit::stroke(crack, L, L*fr(.37f*i + .2f*hf(i,1,s)), L*fr(.61f*i + .3f*hf(i,2,s)), 6.28f*hf(i,3,s), .25f + .45f*hf(i,4,s), .00045f, .34f, s*31+i, 1, .008f);
    }
    // 1 inside a chip `mm` across. `gap`: how much cement is left round it, in cells.
    float chip(float u, float v, float mm, float share, float gap, int z, int& id) const {
        using namespace kit;
        const int n = std::max(4, (int)std::lround(L*1000/mm));
        const float wu = u + .22f/n*noise2(u,v, n,n,z+1), wv = v + .22f/n*noise2(u,v, n,n,z+2);    // sides are broken, not cut
        const Cell c = cells(wu,wv, n,n,z, .95f);
        if (rnd(c.id,1) > share) return 0;
        id = c.id; const float own = gap*(.6f + 1.2f*rnd(c.id,2));
        return sst(own, own + .10f, c.d2 - c.d1)*sst(.95f,.80f,c.d1);
    }
    void shape(float u, float v, kit::Body& b) const {
        int id = 0; float in = 0; int hit = 0;
        for (int k = 0; k < 3; ++k) {
            static const float mm[3] = { 15.f, 8.5f, 4.2f }, share[3] = { .46f, .62f, .70f }, gap[3] = { .20f, .20f, .24f };
            int own = 0; const float c = chip(u,v, mm[k], share[k], gap[k], seed + 40*k, own);
            if (c > in + .02f) { in = c; hit = own; }
        }
        id = hit;
        const float line = sst(-.0004f,.0003f, crack.sample(u,v));
        // the grinder's dish, and cement worn a hair lower than the marble
        b.h = .00035f*kit::fbm2(u,v, 4,4,3,seed+7) - .00012f*(1-in) - .0006f*line; b.id = id; b.m[0] = in; b.m[1] = line;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        static const Vec3 marble[7] = { Vec3(.36f,.34f,.325f), Vec3(.52f,.47f,.42f), Vec3(.64f,.60f,.54f), Vec3(.73f,.70f,.655f),
                                        Vec3(.80f,.78f,.745f), Vec3(.86f,.85f,.83f), Vec3(.90f,.89f,.87f) };
        const float fine = fbm2(u,v, 700,700,2,seed+20), pour = fbm2(u,v, 5,5,4,seed+21);
        const Vec3 cement = Vec3(.645f,.628f,.592f)*(1 + .09f*fine + .05f*pour);
        Vec3 stone = ramp(marble, sq(rnd(b.id,5))*.35f + .65f*rnd(b.id,6));
        const float vein = ridge2(u,v, 150,150,2,b.id+3);
        stone = stone*(1 + .06f*fbm2(u,v, 260,260,2,b.id+4) - .10f*sst(.72f,.95f,vein)*rnd(b.id,7));
        Vec3 c = lerp(cement, stone, b.m[0]);
        c = lerp(c, Vec3(.27f,.25f,.225f), .8f*b.m[1]);
        // wax walked off in places, and the mop's film between them
        const float walked = saturate(.5f + 1.1f*fbm2(u,v, 6,6,4,seed+22)), mop = saturate(.5f + .9f*fbm2(u,v, 14,40,3,seed+23));
        const float speck = spots(u,v, 190,190,seed+24, .010f, .08f,.26f);
        c = c*(1 - .035f*walked - .35f*sst(0.f,.5f,speck));
        p.c = c; p.r = lerpf(.30f,.235f,b.m[0]) + .11f*walked + .05f*mop + .02f*fine + .35f*b.m[1] + .2f*sst(0.f,.5f,speck);
    }
};

// A woven carpet, looped and cut: every tuft is a short thick end of twisted
// yarn. A trellis one shade off the ground runs through it, as it does through
// the carpets of hotels and picture houses.
struct Carpet {
    static constexpr int tufts = 340, lattice = 6;
    float L; int seed;
    Carpet(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    // 1 on the bars of the trellis and on the small flower inside each opening
    static float figure(float u, float v) {
        const float a = fr((u+v)*lattice*.5f + .25f) - .5f, b = fr((u-v)*lattice*.5f + .25f) - .5f;
        const float bar = std::min(std::fabs(a), std::fabs(b)), cx = std::fabs(a) - .5f, cy = std::fabs(b) - .5f, r = std::sqrt(cx*cx + cy*cy);
        const float petal = .105f + .035f*std::cos(4*std::atan2(cy,cx));
        const float line = sst(.050f,.034f,bar)*(1 - .8f*sst(.018f,.008f,bar));
        return std::max(line, sst(petal+.012f, petal-.012f, r)*(1 - sst(.045f,.030f,r)));
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        // rows of the loom one way, tufts pushed about in them
        const float row = std::floor(v*tufts); const float shift = .5f*((int)row & 1);
        const float su = u + shift/tufts + .10f/tufts*noise2(u,v, 90,90,seed+1), sv = v + .16f/tufts*noise2(u,v, 120,120,seed+2);
        const Cell c = cells(su,sv, tufts,tufts,seed+3, .42f);
        const float lean = fbm2(u,v, 5,6,4,seed+4), tread = saturate(.5f + 1.2f*fbm2(u,v, 4,4,3,seed+5));
        const float dome = std::sqrt(std::max(0.f, 1 - sq(std::min(1.f, c.d1/.72f))));
        const float yarn = std::sin(18.f*(c.dx*.7f + c.dy) + 6.28f*rnd(c.id,1));
        const float low = rnd(c.id,2);
        b.h = .0030f*dome*(1 - .35f*tread) + .0006f*low + .00022f*yarn*dome + .0005f*lean; b.id = c.id;
        // which wool the weaver took is decided for the whole tuft
        const float tu = u - 0*shift + c.dx/tufts, tv = v + c.dy/tufts;
        b.m[0] = figure(fr(tu), fr(tv)); b.m[1] = dome; b.m[2] = tread; b.m[4] = yarn;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float heather = rnd(b.id,3) - .5f, lean = fbm2(u,v, 5,6,4,seed+4), broad = fbm2(u,v, 13,11,3,seed+6), fibre = noise2(u,v, 900,900,seed+7);
        Vec3 c = lerp(Vec3(.600f,.592f,.578f), Vec3(.745f,.735f,.712f), b.m[0]);
        c = c*(1 + .15f*heather + .07f*lean + .045f*broad + .08f*fibre + .05f*b.m[4]);
        c = c*(.52f + .48f*sst(.0f,.75f,b.m[1]));                          // it is dark down between the tufts
        // trodden pile is flat, grey and a little shinier
        c = lerp(c, Vec3(.55f,.535f,.51f), .16f*b.m[2]);
        const float crumb = spots(u,v, 170,170,seed+8, .006f, .06f,.20f); c = lerp(c, Vec3(.86f,.83f,.76f), .6f*sst(0.f,.4f,crumb));
        const float spill = sst(.40f,.62f, fbm2(u,v, 7,7,4,seed+9)); c = c*(1 - .10f*spill);
        p.c = c; p.r = .97f - .06f*b.m[2];
    }
};

// Linseed, cork and pigment rolled together: streaks of two other colours pulled
// along the sheet. Heels leave black arcs, chairs leave scratches, and the
// polish survives only where nobody walks.
struct Linoleum {
    float L; int seed; kit::Plane scratch, heel;
    Linoleum(Tile spec, int size, int s) : L(spec.metres), seed(s), scratch(size), heel(size) {
        std::fill(scratch.v.begin(), scratch.v.end(), -.01f); std::fill(heel.v.begin(), heel.v.end(), -.03f);
        for (int i = 0; i < 46; ++i)
            kit::stroke(scratch, L, L*hf(i,1,s), L*hf(i,2,s), 6.28f*hf(i,3,s), .04f + .22f*sq(hf(i,4,s)), .00032f, .10f, s*41+i, 0);
        for (int i = 0; i < 15; ++i)
            kit::stroke(heel, L, L*fr(.618f*i + .1f*hf(i,5,s)), L*fr(.382f*i*1.7f + .1f*hf(i,6,s)), 6.28f*hf(i,7,s), .03f + .07f*hf(i,8,s), .0016f + .0030f*hf(i,9,s), .16f, s*43+i, 0);
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float s = sst(-.0003f,.0002f, scratch.sample(u,v));
        const float dent = spots(u,v, 34,34,seed+1, .05f, .05f,.12f);        // a table stood here
        b.h = .0009f*fbm2(u,v, 3,3,3,seed+2) + .00005f*fbm2(u,v, 420,420,2,seed+3) - .00010f*s - .0007f*sst(0.f,.5f,dent); b.m[0] = s; b.m[1] = dent;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        // the calender drew every blob of colour out along v and curled its sides
        const float wu = u + .026f*fbm2(u,v, 11,7,3,seed+10), wv = v + .018f*fbm2(u,v, 9,9,3,seed+11);
        const float dark = sst(.0f,.50f, fbm2(wu,wv, 74,20,4,seed+12)), light = sst(.02f,.52f, fbm2(wu,wv, 88,24,4,seed+13));
        const float thread = fbm2(wu,wv, 190,26,2,seed+14), fine = noise2(u,v, 850,850,seed+15), broad = fbm2(u,v, 5,5,3,seed+16);
        Vec3 c = Vec3(.700f,.690f,.668f)*(1 + .07f*thread + .035f*fine + .025f*broad);
        c = lerp(c, Vec3(.500f,.485f,.462f), .60f*dark); c = lerp(c, Vec3(.835f,.828f,.808f), .62f*light);
        const float worn = saturate(.5f + 1.15f*fbm2(u,v, 5,5,4,seed+17)), film = saturate(.5f + fbm2(u,v, 16,34,3,seed+18));
        const float mark = sst(-.0016f,.0012f, heel.sample(u,v))*saturate(.45f + 1.3f*fbm2(u,v, 120,120,2,seed+19));
        c = lerp(c, Vec3(.60f,.585f,.555f), .16f*worn);
        c = lerp(c, Vec3(.20f,.19f,.185f), .55f*mark); c = lerp(c, Vec3(.80f,.79f,.77f), .30f*b.m[0]);
        c = c*(1 - .10f*sst(0.f,.5f,b.m[1]));
        p.c = c; p.r = .300f + .17f*worn + .05f*film + .03f*thread + .12f*b.m[0] + .10f*mark;
    }
};

// Felt soaked in bitumen and rolled out over the roof, a metre wide, each roll
// lapped over the last. Slate grit protects it, until the grit washes off; tar
// is squeezed out of the laps, the sun raises blisters, and water that has
// nowhere to go leaves its silt.
struct RoofFelt {
    static constexpr int rolls = 6;
    float L, W; int seed; kit::Plane crack;
    RoofFelt(Tile spec, int size, int s) : L(spec.metres), W(spec.metres/rolls), seed(s), crack(size) {
        std::fill(crack.v.begin(), crack.v.end(), -.05f);
        for (int i = 0; i < 34; ++i)
            kit::stroke(crack, L, L*fr(.618f*i + .1f*hf(i,1,s)), L*fr(.381f*i*1.7f + .1f*hf(i,2,s)), 6.28f*hf(i,3,s), .10f + .26f*hf(i,4,s), .0026f, .34f, s*37+i, 1, .02f);
    }
    struct At { int roll; float side, end, x; };      // metres above the lap at its side, and past the lap at its end
    At locate(float u, float v) const {
        using namespace kit;
        At a; const float y = v*rolls + .010f*fbm2(u,v, 5,3,2,seed+1); a.roll = wrapi((int)std::floor(y), rolls);
        a.side = fr(y)*W; a.x = fr(u + .618f*a.roll + .13f*hf(a.roll,1,seed)); a.end = a.x*L; return a;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u,v); const float rag = .010f*fbm2(u,v, 70,70,3,seed+2);
        const float grit = noise2(u,v, 900,900,seed+3), rough = fbm2(u,v, 260,260,2,seed+4);
        float h = .0040f*sst(.0f,.012f,a.side)*sst(W*1.0f, W*.90f, a.side) + .0030f*sst(.0f,.012f,a.end)*sst(.30f,.12f,a.end);
        h += .010f*fbm2(u,v, 5,5,3,seed+5) + .0026f*fbm2(u,v, 26,40,3,seed+6);
        const float blister = spots(u + .004f*noise2(u,v,30,30,seed+7),v, 13,13,seed+8, .26f, .10f,.34f);
        h += .011f*sst(0.f,.8f,blister);
        // tar squeezed out along the laps, in a ragged bead
        const float width = .016f + .030f*saturate(.5f + 1.3f*fbm2(u,v, 44,6,3,seed+9)) , lap = std::min(a.side + .006f, W - a.side + .02f);
        const float edge = std::min(lap, a.end < .25f ? std::fabs(a.end) + .004f : 9.f);
        const float tar = sst(width, width*.55f, edge + rag);
        h += .0024f*tar;
        const float line = sst(-.0040f,.0020f, crack.sample(u,v)); h -= .0030f*line*(1-tar);
        b.h = h + (.00045f*grit + .0004f*rough)*(1 - .85f*tar); b.id = a.roll;
        b.m[0] = tar; b.m[1] = line*(1-tar); b.m[4] = blister;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float tar = b.m[0], grit = noise2(u,v, 900,900,seed+3), salt = noise2(u,v, 640,640,seed+20), tone = rnd(b.id,2) - .5f;
        const float broad = fbm2(u,v, 5,5,4,seed+21), streak = fbm2(u,v, 5,60,3,seed+22);
        Vec3 c = Vec3(.520f,.512f,.500f)*(1 + .10f*tone + .20f*grit + .12f*salt + .08f*broad + .07f*streak);
        // where the grit is gone the bitumen looks through
        const float bald = sst(.12f,.44f, fbm2(u,v, 30,30,4,seed+23) + .20f*sst(0.f,.7f,b.m[4]));
        c = lerp(c, Vec3(.300f,.293f,.288f)*(1 + .10f*grit), .42f*bald);
        // silt of the puddles: pale, with a tide line round it
        const float pond = fbm2(u,v, 9,9,4,seed+24) - 9.f*std::max(0.f, around.relief), wet = sst(.10f,.26f,pond), tide = sst(.045f,.0f, std::fabs(pond - .13f));
        c = lerp(c, Vec3(.640f,.615f,.565f)*(1 + .06f*salt), .30f*wet); c = lerp(c, Vec3(.42f,.40f,.365f), .20f*tide);
        c = lerp(c, Vec3(.205f,.200f,.200f)*(1 + .05f*salt), .90f*tar);
        c = lerp(c, Vec3(.17f,.165f,.16f), .75f*b.m[1]);
        // moss and leaf rot keep to the cracks and the north side of the laps
        const float moss = sst(.26f,.52f, fbm2(u,v, 54,54,4,seed+25) + .22f*b.m[1])*(1-tar);
        c = lerp(c, Vec3(.330f,.345f,.235f), .34f*moss);
        p.c = c; p.r = lerpf(.93f - .10f*wet + .02f*grit, .40f + .22f*saturate(.5f + fbm2(u,v, 40,40,3,seed+26)), tar);
    }
};

// Dry sand people walk on all day: the wind draws ripples, feet break them into
// soft hollows, and what the sea left lies between, broken small.
struct Sand {
    float L; int seed;
    Sand(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    // Prints thrown over an n by n grid, `half` long and `wide` across, metres. They add up, so
    // one trodden into another has no edge between them.
    float feet(float u, float v, int n, float half, float wide, float deep, int z) const {
        using namespace kit;
        const int x = (int)std::floor(u*n), y = (int)std::floor(v*n); float sum = 0;
        for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) {
            const int id = wrapi(y + j, n)*n + wrapi(x + i, n) + z*4099;
            if (rnd(id,1) > .80f) continue;
            const float dx = (u*n - (x + i + rnd(id,2)))*L/n, dy = (v*n - (y + j + rnd(id,3)))*L/n, a = 6.2831853f*rnd(id,4), c = std::cos(a), s = std::sin(a);
            const float along = (dx*c + dy*s)/half, across = (dy*c - dx*s)/(wide*(1 + .22f*along)), d = along*along + across*across;
            if (d > 6) continue;
            const float r = std::sqrt(d), own = .30f + .42f*rnd(id,5);
            sum += deep*own*(.30f*std::exp(-7.f*sq(r - 1.30f)) - std::exp(-1.1f*d*d)*(1 + .22f*along));
        }
        return sum;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float bend = fbm2(u,v, 4,4,3,seed+1), trod = sst(-.16f,.20f, fbm2(u,v, 5,5,3,seed+2));
        const float s = std::sin(6.2831853f*(6*u + 34*v + 1.5f*bend + .25f*noise2(u,v, 22,22,seed+3)));
        float h = .0034f*(1 - trod)*(s + .30f*s*s)*(.7f + .5f*fbm2(u,v, 9,9,2,seed+4));
        // feet: long soft hollows, most of them old and half filled, each with the sand it pushed up
        const float wu = u + .006f*fbm2(u,v, 26,26,2,seed+10), wv = v + .006f*fbm2(u,v, 26,26,2,seed+12);
        h += (.35f + .65f*trod)*(feet(wu,wv, 13, .125f,.050f, .0130f, seed+14) + feet(wu,wv, 19, .085f,.046f, .0085f, seed+15));
        h += .0040f*fbm2(u,v, 14,14,3,seed+5) + .0011f*fbm2(u,v, 90,90,3,seed+6) + .00045f*noise2(u,v, 900,900,seed+7);
        const float shell = spots(u,v, 170,170,seed+8, .030f, .12f,.40f), stone = spots(u,v, 260,260,seed+9, .030f, .12f,.36f);
        h += .0022f*sst(0.f,.5f,shell) + .0014f*sst(0.f,.5f,stone);
        b.h = h; b.m[0] = sst(.02f,.25f,shell); b.m[1] = sst(.02f,.25f,stone); b.m[2] = trod;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float grain = noise2(u,v, 1000,1000,seed+20), salt = noise2(u,v, 760,760,seed+21), broad = fbm2(u,v, 7,7,4,seed+22);
        Vec3 c = Vec3(.655f,.600f,.505f)*(1 + .13f*grain + .10f*salt + .05f*broad);
        // heavy dark grains stay in the hollows, the pale light ones on the crests
        const float low = sst(.001f,-.010f, around.relief), high = sst(.000f,.007f, around.relief);
        c = lerp(c, Vec3(.50f,.445f,.365f)*(1 + .12f*grain), .42f*low); c = lerp(c, Vec3(.735f,.690f,.600f)*(1 + .08f*salt), .34f*high);
        const int id = (int)std::floor(u*170)*131 + (int)std::floor(v*170)*17;
        c = lerp(c, lerp(Vec3(.80f,.77f,.70f), Vec3(.42f,.40f,.40f), sst(.62f,.70f,rnd(id,3))), .85f*b.m[0]);
        c = lerp(c, Vec3(.36f,.33f,.30f), .70f*b.m[1]);
        p.c = c; p.r = .93f - .10f*b.m[0] - .03f*salt;
    }
};

inline void addFloors(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    auto flat = [](float ao, Vec3 mean, float even) { kit::Finish f; f.ao = ao; f.mean = mean; f.even = even; return f; };
    kit::Finish felt = flat(.020f, Vec3(.470f,.462f,.448f), .55f); felt.fine = .012f; felt.wide = .12f; felt.patch = .60f;
    kit::Finish dune = flat(.030f, Vec3(.640f,.585f,.490f), .70f); dune.fine = .008f; dune.wide = .10f; dune.patch = .50f;
    out.insert(out.end(), {
        kit::built<Terrazzo>(terrazzo, flat(.002f, Vec3(.670f,.650f,.615f), .9f)),
        kit::built<Carpet>(carpet, flat(.004f, Vec3(.560f,.551f,.535f), .7f)),
        kit::built<Linoleum>(linoleum, flat(.002f, Vec3(.668f,.657f,.634f), .8f)),
        kit::built<RoofFelt>(roofing, felt),
        kit::built<Sand>(sand, dune),
    });
}
} // namespace materials
