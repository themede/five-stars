// Wood out of doors, and what stands in for it. The frame houses of the second borough,
// the boardwalk and the tanks on the roofs were all of one oak board; each of these is
// laid in its own way and grows old in its own way.
//
// Clapboard, Shingles and Vinyl are painted: near white, the house's own tint gives them
// their colour. Planks and Staves are bare wood and bring theirs with them.
//
// On a wall of the game v grows upwards, so a tile hangs there upside down. What has a top
// and a bottom is therefore painted with `v = 1 - v`, and looks wrong way up on its sheet.
#pragma once
#include "stones.h"

namespace materials {
namespace timber {
// Fibres along u: streaks, and the pores between them. About -1..1.
inline float fibre(float u, float v, int along, int across, int id) {
    using namespace kit;
    const float bend = .35f*noise2(u,v, std::max(2,along/2), std::max(3,across/14), id+1)/(float)across*6;
    return .62f*noise2(u,v+bend, along, across, id+2) + .38f*noise2(u,v+bend, along*3, across*3, id+3);
}
// Rings cut lengthwise: long flames that close over a knot now and then.
inline float rings(float u, float v, float tight, int id) {
    using namespace kit;
    const float x = tight*v + 1.7f*noise2(u,v, 2,5,id+4) + .5f*noise2(u,v, 5,14,id+5), t = x - std::floor(x);
    return t < .72f ? t/.72f : (1-t)/.28f;                                  // slow to darken, quick to lighten
}
// Bare wood after years of sun and rain: silver on top, brown where it is sheltered.
inline Vec3 silver(float grey, float t) {
    static const Vec3 fresh[4] = { Vec3(.300f,.225f,.160f), Vec3(.400f,.310f,.225f), Vec3(.480f,.385f,.285f), Vec3(.560f,.465f,.355f) };
    static const Vec3 old[4] = { Vec3(.285f,.275f,.262f), Vec3(.400f,.390f,.372f), Vec3(.485f,.475f,.455f), Vec3(.580f,.568f,.545f) };
    return lerp(kit::ramp(fresh, t), kit::ramp(old, t), grey);
}
} // namespace timber

// Lapped boards, painted by hand every ten years since 1910.
struct Clapboard {
    static constexpr int kRows = 20;                                          // twelve centimetres show
    float L; int seed;
    Clapboard(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit; v = 1 - v;
        const float sag = .0016f*noise2(u,v, 4,kRows/2,seed+1);               // no board is quite straight
        const float y = (v + sag/L)*kRows; const int row = wrapi((int)std::floor(y),kRows); const float t = fr(y), H = L/kRows;
        const float joint = .10f + .80f*hf(row,1,seed), x = fr(u - joint + 1.f), end = L*std::min(x, 1-x);        // where two boards meet
        const int id = row*31 + 7 + seed*101;
        const float down = (1-t)*H + .0009f*fbm2(u,v, 60,40,2,seed+2), lip = sst(0.f,.0022f,down);
        const float grain = timber::fibre(u, v, 5, 260, id);
        // Paint lies thick; where it has let go the wood is a hair lower.
        const float weak = fbm2(u,v, 22,70,4,seed+3) + .40f*sst(.022f,.002f,down) + .20f*sst(.04f,.0f,end);
        const float bare = sst(.70f,.74f, weak);
        float h = .0095f*t*lip + .0004f*grain*(.35f+.65f*bare) + .00022f*fbm2(u,v, 12,240,3,seed+4) - .00035f*bare;
        h -= .0030f*(1-sst(.0006f,.0016f,end));
        for (int k = 0; k < 6; ++k) {                                         // a nail in every stud
            const float dx = L*(fr(u - (k + .5f + .05f*(hf(row,k,seed+9)-.5f))/6.f + .5f) - .5f), dy = down - .022f, r = std::sqrt(dx*dx + dy*dy);
            h -= .0007f*sst(.0034f,.0018f,r);
        }
        b.h = h; b.id = id; b.m[0] = bare; b.m[1] = t; b.m[2] = down; b.m[3] = grain; b.m[4] = end;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit; v = 1 - v;
        const float grain = b.m[3];
        Vec3 c = Vec3(.800f,.795f,.780f)*(1 + .035f*(rnd(b.id,1)-.5f) + .030f*fbm2(u,v, 6,40,3,seed+20) + .022f*grain);
        c = c*(1 - .10f*sst(.020f,.0f,b.m[2]));                                // dust hangs on the lower edge
        // Old paint cracks along the wood before it falls.
        const float craze = ridge2(u,v, 16,420,2,seed+21)*sst(.30f,.62f, fbm2(u,v, 14,40,3,seed+22)+.28f);
        c = c*(1 - .16f*sst(.75f,1.f,craze));
        const Vec3 wood = timber::silver(.75f, .45f + .35f*grain + .2f*fbm2(u,v, 8,90,3,seed+23));
        c = lerp(c, wood*1.12f, b.m[0]);
        c = c*(1 - .55f*(1-sst(.0004f,.0018f,b.m[4])));
        p.c = c*(1 - .75f*kShade*saturate(-around.relief/.0040f)); p.r = lerpf(.56f + .05f*fbm2(u,v, 30,60,3,seed+24), .90f, b.m[0]);
    }
};

// Shingles of asbestos cement, two feet wide, their lower edge wavy and their face combed
// to look like cedar. Put over the clapboard in the forties, and there to this day.
struct Shingles {
    static constexpr int kRows = 9, kCols = 4;
    float L; int seed;
    Shingles(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit; v = 1 - v;
        const float H = L/kRows, W = L/kCols;
        // The wave belongs to the shingle and comes back on each: they left one press.
        auto wave = [&](float x) { return .0042f*std::sin(x*TWO_PI*3) + .0022f*std::sin(x*TWO_PI*7+1.3f) + .0012f*std::sin(x*TWO_PI*13+.4f); };
        int row = (int)std::floor(v*kRows); float x = u*kCols + (row & 1 ? .5f : 0);
        float edge = (row+1)*H - .010f + wave(fr(x));
        if (v*L > edge) ++row;                                                // the face of the next course shows under the wave
        x = u*kCols + (wrapi(row,kRows) & 1 ? .5f : 0) + (wrapi(row,kRows)*.37f);
        const int r = wrapi(row,kRows), col = wrapi((int)std::floor(x),kCols), id = r*kCols + col + 3 + seed*97; const float fx = fr(x);
        edge = (row+1)*H - .010f + wave(fr(u*kCols + (row & 1 ? .5f : 0)));
        const float down = edge - v*L, side = W*std::min(fx,1-fx);
        const float comb = .55f*noise2(u,v, 150,3,id+1) + .45f*noise2(u,v, 420,8,id+2);
        float h = .0062f*saturate(1 - down/H) + .0010f*comb + .0030f*(rnd(id,3)-.5f)*(fx-.5f) + .0011f*(rnd(id,4)-.5f);
        h -= .0042f*(1-sst(.0005f,.0018f,side)); h *= sst(-.0004f,.0008f,down);
        const float nail = [&]{ float s = 0; for (float at : { .08f, .92f }) { const float dx = (fx-at)*W, dy = down-.028f; s = std::max(s, sst(.0042f,.0026f,std::sqrt(dx*dx+dy*dy))); } return s; }();
        b.h = h + .0009f*nail; b.id = id; b.m[0] = comb; b.m[1] = nail; b.m[2] = down; b.m[3] = side;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit; v = 1 - v;
        Vec3 c = Vec3(.745f,.750f,.745f)*(1 + .11f*(rnd(b.id,1)-.5f) + .10f*b.m[0] + .06f*fbm2(u,v, 8,8,4,seed+20) + .05f*fbm2(u,v, 300,300,2,seed+21));
        c = c*(1 - .12f*sst(.018f,.0f,b.m[2]));
        const float chip = sst(.60f,.66f, fbm2(u,v, 30,30,3,seed+22) + .60f*sst(.016f,.0f,b.m[2]) + .35f*sst(.02f,0.f,b.m[3]));
        c = lerp(c, Vec3(.600f,.590f,.565f)*(1+.12f*fbm2(u,v,240,240,2,seed+23)), chip);
        c = lerp(c, Vec3(.430f,.420f,.410f), .8f*b.m[1]);
        c = c*(1 - .45f*(1-sst(.0004f,.0016f,b.m[3])));
        p.c = c*(1 - .85f*kShade*saturate(-around.relief/.0035f)); p.r = lerpf(.80f + .05f*b.m[0], .93f, chip);
    }
};

// Vinyl siding: pressed panels of two boards each, hung loose so that they can grow in the
// sun, and so never flat. The cheap answer of the eighties.
struct Vinyl {
    static constexpr int kPanels = 12;
    float L; int seed;
    Vinyl(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit; v = 1 - v;
        const float wave = .0018f*noise2(u,v, 5,kPanels,seed+1) + .0010f*noise2(u,v, 13,kPanels,seed+2);
        const float y = (v + .5f*wave/L)*kPanels*2; const int half = wrapi((int)std::floor(y),kPanels*2), panel = half/2; const float t = fr(y), H = L/(kPanels*2);
        const float down = (1-t)*H; const bool lock = (half & 1) != 0;
        // The fold between the two boards of a panel is soft; panels hook under one another.
        const float drop = lock ? sst(0.f,.0020f,down) : sst(-.004f,.0060f,down);
        const float joint = .12f + .76f*hf(panel,1,seed), x = L*(fr(u - joint + .5f) - .5f);
        const float grain = timber::fibre(u, v, 7, 150, seed+panel*13);
        float h = .0110f*std::pow(t,.85f)*drop + wave + .00022f*grain + .0014f*sst(-.0006f,.0006f,x)*sst(.30f,.0f,x);
        b.h = h; b.id = panel*19 + 5 + seed*131; b.m[0] = grain; b.m[1] = down; b.m[2] = std::fabs(x); b.m[3] = wave;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit; v = 1 - v;
        Vec3 c = Vec3(.785f,.785f,.775f)*(1 + .030f*(rnd(b.id,1)-.5f) + .018f*b.m[0] + .020f*fbm2(u,v, 5,12,3,seed+20));
        c = c*(1 + .035f*sst(.10f,.55f, fbm2(u,v, 4,6,3,seed+21)));             // chalked by the sun
        c = c*(1 - .10f*sst(.010f,.0f,b.m[1])); c = c*(1 - .30f*sst(.0014f,.0003f,b.m[2]));
        p.c = c*(1 - .80f*kShade*saturate(-around.relief/.0050f)); p.r = .50f + .05f*b.m[0] + .05f*fbm2(u,v, 5,12,3,seed+20);
    }
};

// The boardwalk: planks a hand and a half wide, worn hollow by feet, silver from salt.
struct Planks {
    static constexpr int kBoards = 15;
    float L; int seed; kit::Scattered tone;
    Planks(Tile spec, int, int s) : L(spec.metres), seed(s), tone(std::vector<int>(kBoards, 1), s+5) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float y = v*kBoards; const int n = wrapi((int)std::floor(y),kBoards); const float t = fr(y), W = L/kBoards;
        const int id = n*37 + 11 + seed*71;
        const float gap = .0065f + .0030f*(rnd(id,1)-.5f), ragged = .0010f*fbm2(u,v, 26,90,3,id+1) + .0024f*sst(.45f,.7f,noise2(u,v,16,kBoards,id+2));
        const float d = W*std::min(t,1-t) - .5f*gap - ragged;
        const float joist = fr(u*3 + (n%2)*.0f) - .5f;                        // three joists under a tile
        const float at = (rnd(id,2) < .34f ? 0.f : rnd(id,2) < .67f ? 1.f : 2.f)/3 + 1.f/6, end = L*std::fabs(fr(u - at + .5f) - .5f);
        const float grain = timber::fibre(u, v, 4, 330, id), ring = timber::rings(u, v, kBoards*(4.f + 3*rnd(id,3)), id);
        // Cracks run in from the ends and along the middle.
        const float check = sst(.90f,1.f, ridge2(u,v, 3,90,2,id+3))*sst(.10f,.50f, fbm2(u,v, 9,30,2,id+4) + .22f*sst(.25f,.0f,end));
        float h = -.0016f*(1 - sq(2*t-1))*(.4f+.9f*rnd(id,4)) + .0022f*(rnd(id,5)-.5f) + .00050f*grain - .00065f*(1-ring) - .0022f*check + arris(d,.0045f);
        if (d < 0) h -= .014f*sst(0.f,-.0018f,d);
        h -= .010f*(1-sst(.0010f,.0026f,end));
        const float dx = joist/3*L, dy = L/kBoards*(std::fabs(t-.5f) - .27f), r = std::sqrt(dx*dx+dy*dy), screw = sst(.0056f,.0044f,r);
        h -= .0011f*screw;
        b.h = h; b.id = id; b.m[0] = grain; b.m[1] = ring; b.m[2] = std::max(check, 1-sst(.0010f,.0026f,end)); b.m[3] = d; b.m[4] = screw*(1 + .5f*sst(.0012f,.0006f,std::fabs(dx))) + .6f*sst(.024f,.004f,r)*(1-screw)*(dx*joist >= 0 ? .35f : .35f);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const int n = wrapi((int)std::floor(v*kBoards),kBoards); const float q = tone(n,0);
        const float grey = saturate(.84f - .22f*sst(.60f,.95f,q) + .22f*fbm2(u,v, 5,30,3,b.id+20));
        Vec3 c = timber::silver(grey, .50f + .13f*(q-.5f) + .24f*b.m[0] + .20f*(b.m[1]-.5f) + .16f*fbm2(u,v, 6,40,3,b.id+21));
        c = c*(1 + .07f*fbm2(u,v, 240,900,2,seed+22)); c = c*(1 - .55f*b.m[2]);
        const float hole = sst(0.f,-.0016f,b.m[3]); c = lerp(c, Vec3(.115f,.105f,.092f), hole);
        const float screw = saturate(b.m[4]); c = lerp(c, Vec3(.300f,.240f,.195f), .75f*screw);
        p.c = c*(1 - kShade*saturate(-around.relief/.0035f)); p.r = lerpf(.82f - .05f*b.m[0], .96f, hole);
    }
};

// A tank on a roof: cedar staves set on end, held by steel hoops and by nothing else.
// The water swells them tight. Hoops are half a metre apart in the tile.
struct Staves {
    static constexpr int kBoards = 14, kHoops = 3;
    float L; int seed; kit::Scattered tone;
    Staves(Tile spec, int, int s) : L(spec.metres), seed(s), tone(std::vector<int>(kBoards, 1), s+5) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit; v = 1 - v;
        const float x = u*kBoards; const int n = wrapi((int)std::floor(x),kBoards); const float t = fr(x), W = L/kBoards; const int id = n*41 + 13 + seed*83;
        const float d = W*std::min(t,1-t) - .0011f - .0007f*fbm2(u,v, 90,20,3,id+1);
        const float grain = timber::fibre(v, u, 4, 300, id), ring = timber::rings(v, u, kBoards*(4.f+3*rnd(id,3)), id);
        float h = .0016f*(rnd(id,5)-.5f) + .00055f*grain - .0006f*(1-ring) + arris(d,.0035f); if (d < 0) h -= .005f*sst(0.f,-.0012f,d);
        const float q = v*kHoops, lie = L/kHoops*(fr(q)-.5f) + .0014f*noise2(u,v,6,kHoops,seed+7), rod = std::fabs(lie)/.0080f;
        const float hoop = rod < 1 ? std::sqrt(1-rod*rod) : 0;
        b.m[1] = hoop > 0 ? 1.f : 0.f; b.h = std::max(h, hoop > 0 ? .002f + .0095f*hoop : -1.f); b.id = id; b.m[0] = grain; b.m[2] = d; b.m[3] = ring; b.m[4] = lie;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit; v = 1 - v;
        const int n = wrapi((int)std::floor(u*kBoards),kBoards); const float q = tone(n,0);
        // Wet and brown under each hoop, dried silver above the next.
        const float wet = sst(.16f,.0f, b.m[4] < 0 ? b.m[4] + L/kHoops : b.m[4])*(.5f + .6f*noise2(u,v, 60,kHoops,seed+9));
        const float grey = saturate(.52f + .30f*(q-.5f)*2 + .30f*fbm2(u,v, 30,4,3,b.id+20) - .5f*wet);
        Vec3 c = timber::silver(grey, .36f + .20f*(q-.5f) + .22f*b.m[0] + .18f*(b.m[3]-.5f) - .16f*wet + .14f*fbm2(u,v, 40,5,3,b.id+21));
        c = c*(1 + .07f*fbm2(u,v, 900,200,2,seed+22)); c = c*(1 - .60f*sst(.0008f,-.0008f,b.m[2]));
        const float rust = sst(-.10f,.35f, fbm2(u,v, 24,24,4,seed+24));
        const Vec3 steel = lerp(Vec3(.330f,.335f,.340f), Vec3(.300f,.175f,.110f), rust)*(1 + .15f*fbm2(u,v, 260,260,2,seed+25));
        c = lerp(c, steel, b.m[1]);
        p.c = c*(1 - kShade*saturate(-around.relief/.0045f)); p.r = lerpf(.86f, .52f + .36f*rust, b.m[1]);
    }
};

inline void addTimber(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<Clapboard>(clapboard, wall(.014f, 0, Vec3(0,0,0), .8f)),
        kit::built<Shingles>(shingles, wall(.012f, 0, Vec3(0,0,0), .8f)),
        kit::built<Vinyl>(vinyl, wall(.014f, 0, Vec3(0,0,0), .8f)),
        kit::built<Planks>(planks, wall(.014f, 0, Vec3(0,0,0), .6f)),
        kit::built<Staves>(staves, wall(.012f, 0, Vec3(0,0,0), .6f)),
    });
}
} // namespace materials
