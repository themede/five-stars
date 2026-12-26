// The other pavements of New York. In this city the owner of a house lays the pavement in
// front of it, so a street is never of one kind: beside the common pale concrete there is
// the old one worn to its stones, the dark one of the office avenues that glitters, and
// the bluestone the row houses came with.
#pragma once
#include "stones.h"

namespace materials {
namespace walk {
// Flags in a square grid: distance in from the rim, and which one.
struct Flag { float d, lx, ly; int id; };
inline Flag flag(float u, float v, float L, int n, float joint, int seed) {
    Flag f; const float S = L/n, x = u*n, y = v*n; const int i = wrapi((int)std::floor(x), n), j = wrapi((int)std::floor(y), n);
    f.lx = (fr(x)-.5f)*S; f.ly = (fr(y)-.5f)*S; f.id = (j*n + i + 1)*17 + seed*911;
    f.d = .5f*S - std::max(std::fabs(f.lx), std::fabs(f.ly)) - .5f*joint;
    return f;
}
inline Vec3 filling(float u, float v, int seed) {          // what has blown into a joint
    using namespace kit;
    return Vec3(.262f,.246f,.222f)*(1 + .30f*fbm2(u,v, 420,420,3,seed+61) + .18f*fbm2(u,v, 22,22,3,seed+62));
}
} // namespace walk

// Concrete of the thirties. Ninety years of soles have taken the paste, and the pea gravel
// stands out like the scales of a fish. It has settled, and it has cracked.
struct OldWalk {
    float L; int seed; kit::Plane crack;
    OldWalk(Tile spec, int size, int s) : L(spec.metres), seed(s), crack(size) {
        std::fill(crack.v.begin(), crack.v.end(), -.02f);
        for (int i = 0; i < 9; ++i)                        // one to a flag, each starts at an edge of its flag
            kit::stroke(crack, L, L*((i%3) + .15f + .7f*hf(i,1,s))/3, L*((i/3) + (i&1 ? .02f : .98f))/3, (i&1 ? 1.f : -1.f)*(1.1f + .9f*hf(i,3,s)), .25f + .55f*hf(i,4,s), .0016f, .30f, s*31+i, 1, .010f);
    }
    struct Pebble { float up = 0; int id = 0; };
    Pebble pebble(float u, float v) const {
        using namespace kit; Pebble p;
        static const float mm[2] = { 13.f, 7.5f }, share[2] = { .72f, .80f };
        for (int k = 0; k < 2; ++k) {
            const int n = (int)std::lround(L*1000/mm[k]);
            const Cell c = cells(u + .25f/n*noise2(u,v,n,n,seed+k+1), v + .25f/n*noise2(u,v,n,n,seed+k+3), n,n,seed+k+5, .85f);
            if (rnd(c.id,1) > share[k]) continue;
            const float r = .28f + .20f*rnd(c.id,4), q = c.d1*c.d1/(r*r); if (q >= 1) continue;
            const float up = (1 - q*q)*(.6f + .4f*rnd(c.id,5)); if (up > p.up) { p.up = up; p.id = c.id; }
        }
        return p;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        walk::Flag f = walk::flag(u, v, L, 3, .009f, seed); f.d += .0016f*fbm2(u,v, 70,70,3,seed+9) + .0012f*fbm2(u,v, 260,260,2,seed+10);
        const float n = fbm2(u,v, 30,30,3,seed+11);
        f.d -= .014f*sst(.32f,.60f, n)*sst(.040f,.004f,f.d);                  // corners and edges bitten off
        const float worn = saturate(.62f + 1.0f*fbm2(u,v, 9,9,4,seed+12));    // how far the paste is gone
        const Pebble p = pebble(u, v);
        float h = .0020f*(rnd(f.id,1)-.5f) + .006f*(rnd(f.id,2)-.5f)*f.lx + .006f*(rnd(f.id,3)-.5f)*f.ly + .0010f*fbm2(u,v, 14,14,3,seed+13)
                + .00030f*fbm2(u,v, 480,480,2,seed+14) + arris(f.d, .006f) + p.up*(.0004f + .0012f*worn);
        const float split = sst(-.0006f,.0006f, crack.sample(u,v)); h -= .0034f*split;
        if (f.d < 0) h += 2.f*f.d;
        const float bed = -.0070f + .0011f*fbm2(u,v,240,240,3,seed+15);
        b.h = std::max(h, bed); b.id = p.id; b.m[0] = sst(-.0002f,.0010f, h-bed); b.m[1] = p.up*sst(.15f,.75f,worn); b.m[2] = split; b.m[4] = worn;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 gravel[6] = { Vec3(.335f,.320f,.305f), Vec3(.430f,.400f,.360f), Vec3(.500f,.455f,.395f), Vec3(.540f,.520f,.490f), Vec3(.590f,.560f,.510f), Vec3(.660f,.640f,.600f) };
        const walk::Flag f = walk::flag(u, v, L, 3, .009f, seed);
        Vec3 paste = Vec3(.490f,.474f,.442f)*(1 + .06f*(rnd(f.id,4)-.5f) + .10f*fbm2(u,v, 9,9,4,seed+12) + .09f*fbm2(u,v, 60,60,3,seed+20) + .12f*fbm2(u,v, 500,500,2,seed+21));
        const Vec3 stone = ramp(gravel, rnd(b.id,6))*(1 + .08f*fbm2(u,v, 300,300,2,b.id+7));
        Vec3 c = lerp(paste, stone, sst(.12f,.50f, b.m[1])*.86f);
        c = c*(1 - .50f*b.m[2]);
        c = lerp(walk::filling(u, v, seed), c, b.m[0]);
        p.c = c*(1 - kShade*saturate(-around.relief/.0035f)); p.r = lerpf(.95f, .86f - .16f*sst(.3f,.8f,b.m[1]), b.m[0]);
    }
};

// The dark pavement of the office avenues: lamp black in the mix, carborundum thrown on
// the wet top, so that it glitters under the lamps. Sawn joints, big flags, always swept.
struct DarkWalk {
    float L; int seed;
    DarkWalk(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        walk::Flag f = walk::flag(u, v, L, 3, .0055f, seed); f.d += .0006f*fbm2(u,v, 300,300,2,seed+9);
        const float grit = spots(u,v, 700,700,seed+3, .40f, .14f,.46f), pit = spots(u,v, 200,200,seed+4, .03f, .06f,.24f);
        float h = .0012f*(rnd(f.id,1)-.5f) + arris(f.d, .0028f) + .00050f*sst(0.f,.7f,grit) + .00025f*fbm2(u,v, 240,240,3,seed+5) + .0005f*fbm2(u,v, 12,12,3,seed+6) - .0011f*sst(0.f,.6f,pit);
        if (f.d < 0) h += 3.f*f.d;
        const float bed = -.0075f + .0006f*fbm2(u,v,300,300,2,seed+15);
        b.h = std::max(h, bed); b.id = f.id; b.m[0] = sst(-.0002f,.0009f, h-bed); b.m[1] = grit; b.m[2] = sst(0.f,.6f,pit);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        Vec3 c = Vec3(.352f,.355f,.364f)*(1 + .09f*(rnd(b.id,4)-.5f) + .07f*fbm2(u,v, 8,8,4,seed+20) + .06f*fbm2(u,v, 40,40,3,seed+21) + .14f*fbm2(u,v, 560,560,2,seed+22));
        const float grain = sst(.05f,.5f,b.m[1]), id = rnd((int)(u*700)*911 + (int)(v*700), 3);
        c = lerp(c, id < .5f ? Vec3(.225f,.228f,.240f) : Vec3(.470f,.472f,.480f), .55f*grain);
        const float glint = id > .82f ? grain : 0;                            // a flat face of carborundum
        c = lerp(c, Vec3(.62f,.63f,.66f), .55f*glint); c = c*(1 - .35f*b.m[2]);
        c = lerp(walk::filling(u, v, seed)*.86f, c, b.m[0]);
        p.c = c*(1 - kShade*saturate(-around.relief/.0030f)); p.r = lerpf(.94f, .80f + .06f*fbm2(u,v, 40,40,3,seed+21) - .48f*glint, b.m[0]);
    }
};

// Bluestone: a sandstone of the river upstate, split along its bed and set as it came, no
// two flags of a width. Blue when it is dry, violet and green in places, rust at the edges.
struct Bluestone {
    float L; int seed;
    Bluestone(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    struct At { float d; int id; };
    At locate(float u, float v) const {
        static const float cut[3][4] = { { 0, .44f, 1, 1 }, { 0, .27f, .69f, 1 }, { 0, .58f, 1, 1 } }, row[4] = { 0, .30f, .66f, 1 };
        const float y = fr(v + .07f); int j = 0; while (j < 2 && y >= row[j+1]) ++j;
        const float x = fr(u + .31f*j + .11f); int i = 0; while (i < 2 && x >= cut[j][i+1]) ++i;
        At a; a.d = L*std::min(std::min(x - cut[j][i], cut[j][i+1] - x), std::min(y - row[j], row[j+1] - y)) - .006f; a.id = (j*4 + i + 1)*19 + seed*911;
        return a;
    }
    // It splits into sheets: flat places, and small steps between them that run along the bed.
    float cleft(float u, float v, int id) const {
        using namespace kit;
        const float x = 2.6f*fbm2(u,v, 5,8,4,id+3) + .35f*fbm2(u,v, 40,60,3,id+4), k = std::floor(x), t = x - k;
        return k + sst(.80f,1.f, t);
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        At a = locate(u, v); a.d += .0030f*fbm2(u,v, 46,46,3,a.id+1) + .0012f*fbm2(u,v, 240,240,2,a.id+2);
        const float n = fbm2(u,v, 22,22,3,a.id+7); a.d -= .016f*sst(.36f,.62f, n)*sst(.050f,.004f,a.d);
        const float sheets = cleft(u, v, a.id);
        float h = .0030f*(rnd(a.id,1)-.5f) + .0011f*sheets + .0011f*fbm2(u,v, 12,14,3,a.id+5) + .00028f*fbm2(u,v, 420,420,2,seed+6) + arris(a.d, .007f);
        if (a.d < 0) h += 2.f*a.d;
        const float bed = -.0080f + .0013f*fbm2(u,v,240,240,3,seed+15);
        b.h = std::max(h, bed); b.id = a.id; b.m[0] = sst(-.0002f,.0010f, h-bed); b.m[1] = sheets; b.m[2] = a.d;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const int id = b.id; const float q = rnd(id,5);
        Vec3 c = lerp(Vec3(.408f,.436f,.462f), Vec3(.446f,.452f,.468f), q)*(1 + .07f*(rnd(id,6)-.5f));
        // each sheet is a day of the river: a shade of its own
        const float sheet = std::floor(b.m[1] + .5f); c = c*(1 + .055f*(hf((int)sheet, id, 77)-.5f)*2);
        c = c*(1 + .07f*fbm2(u,v, 9,12,4,id+20) + .05f*fbm2(u,v, 60,60,3,id+21) + .09f*fbm2(u,v, 520,520,2,seed+22));
        c = lerp(c, Vec3(.440f,.415f,.440f), .40f*sst(.10f,.45f, fbm2(u,v, 5,6,3,id+23)));      // violet clouds
        c = lerp(c, Vec3(.470f,.400f,.320f), .42f*sst(.10f,.48f, fbm2(u,v, 8,8,4,id+24) + .22f*sst(.10f,.0f,b.m[2])));     // iron coming in from the rim
        c = c*(1 + .10f*sst(.0002f,.0011f,around.edge));
        c = lerp(walk::filling(u, v, seed), c, b.m[0]);
        p.c = c*(1 - kShade*saturate(-around.relief/.0040f)); p.r = lerpf(.95f, .78f + .05f*fbm2(u,v, 60,60,3,id+21), b.m[0]);
    }
};

inline void addWalks(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<OldWalk>(walkold, wall(.014f, 0, Vec3(0,0,0), .8f)),
        kit::built<DarkWalk>(walkdark, wall(.010f, 0, Vec3(0,0,0), .8f)),
        kit::built<Bluestone>(bluestone, wall(.014f, 0, Vec3(0,0,0), .6f)),
    });
}
} // namespace materials
