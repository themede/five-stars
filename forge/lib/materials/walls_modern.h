// The newer city: cast concrete, glazed tile, sheet metal.
#pragma once
#include "walls_painted.h"

namespace materials {

// Concrete poured between plywood forms, 1.2 m sheets held by ties. The sheets
// print their grain and their joints, air leaves holes, the ties leave cones.
struct CastConcrete {
    static constexpr float side = 1.2f;
    int seed; float L; kit::Plane crack;
    CastConcrete(Tile spec, int size, int s) : seed(s), L(spec.metres), crack(size) {
        std::fill(crack.v.begin(), crack.v.end(), -.01f);
        for (int i = 0; i < 5; ++i)
            kit::stroke(crack, L, L*fr(.41f*i + .3f*hf(i,1,s)), L*fr(.63f*i + .3f*hf(i,2,s)), 1.57f + 1.1f*(hf(i,3,s)-.5f), .25f + .6f*hf(i,4,s), .0007f, .42f, s*29+i, 1, .006f);
    }
    struct At { float x, y, joint, tie, tx; int sheet, hole; };  // x, y within the sheet
    At locate(float u, float v) const {
        At a; const float X = u*L/side + .27f, Y = v*L/side + .31f;     // no joint of the forms on the edge of the tile
        const int across = (int)std::lround(L/side), i = wrapi((int)std::floor(X), across), j = wrapi((int)std::floor(Y), across);
        a.x = fr(X)*side; a.y = fr(Y)*side; a.sheet = (i*7 + j*13 + 1)*17 + seed*911;
        a.joint = std::min(std::min(a.x, side-a.x), std::min(a.y, side-a.y));
        const float tx = fr(X*2)*.6f - .3f, ty = fr(Y*2)*.6f - .3f; a.tie = std::sqrt(tx*tx + ty*ty); a.tx = tx;
        a.hole = a.sheet*4 + (fr(X) > .5f ? 1 : 0) + (fr(Y) > .5f ? 2 : 0);
        return a;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u,v); const int id = a.sheet;
        const float wavy = u + .010f*fbm2(u,v, 5,4,3,id);            // the grain of the veneer stands upright
        const float ply = fbm2(wavy, v, 210,7,3,id+1), sand = fbm2(u,v, 760,760,1,seed+2), mid = fbm2(u,v, 90,90,3,seed+3);
        const float edge = a.joint + .0009f*fbm2(u,v, 160,160,2,seed+4);
        const float leak = saturate(.45f + 1.3f*fbm2(u,v, 26,26,3,seed+5));     // grout squeezed into the joint, then broken off
        float h = .0010f*(rnd(id,1)-.5f)*sst(0.f,.012f,a.joint) + .00013f*ply + .00016f*sand + .00035f*mid + .0011f*fbm2(u,v,6,6,3,seed+6)
                + .0012f*leak*sst(.0030f,.0006f,edge) - .0010f*(1-leak)*sst(.0024f,.0008f,edge);
        // air: many pinholes, few big ones, more of them towards the top of a lift
        const float rise = .5f + .9f*a.y/side, wu = u + .0010f*mid, wv = v + .0010f*sand;
        const float fine = spots(wu,wv, 330,330,seed+7, .045f*rise, .10f,.42f), big = spots(wu,wv, 92,92,seed+8, .050f*rise, .05f,.28f);
        const float air = std::max(sst(0.f,.55f,fine)*.5f, sst(0.f,.45f,big));
        h -= .0011f*sst(0.f,.55f,fine) + .0032f*sst(0.f,.6f,big);
        // the grout ran out here and left the stones showing
        const float lost = sst(.02f,.16f, fbm2(u,v, 26,26,3,seed+9) - .56f + .30f*sst(.06f,0.f,a.joint)*saturate(.5f+1.4f*noise2(u,v,6,6,seed+12)));
        const Cell stone = cells(u,v, 210,210,seed+10, .9f); h -= lost*(.0018f - .0014f*sst(.55f,.15f,stone.d1));
        // the tie: a cone, open or filled with a dab of mortar
        const bool filled = rnd(a.hole,2) < .45f; const float t = a.tie + .0006f*mid;
        const float cone = sst(.0165f,.0125f,t); h -= filled ? cone*(.0018f - .0008f*mid) : cone*(.0110f + .004f*sst(.012f,.0f,t));
        h -= .0010f*sst(-.0009f,.0003f, crack.sample(u,v));
        b.h = h; b.id = id; b.m[0] = air; b.m[1] = lost; b.m[2] = filled ? -cone : cone;
        const float line = a.y < .006f ? sst(.10f,.45f, noise2(u,.3f,40,1,seed+11)) : 0;
        b.m[3] = std::max(!filled ? sst(.018f,.012f,a.tie)*(.45f + .55f*rnd(a.hole,3)) : 0.f, .8f*line);
        b.m[4] = leak*sst(.0040f,.0010f,edge);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u,v); const int id = a.sheet;
        const float wavy = u + .010f*fbm2(u,v, 5,4,3,id), ply = fbm2(wavy, v, 210,7,3,id+1);
        const float cloud = fbm2(u,v, 7,9,5,seed+20), mottle = fbm2(u,v, 40,34,4,id+21), fine = fbm2(u,v, 620,620,1,seed+22);
        Vec3 c = Vec3(.592f,.578f,.548f)*(1 + .045f*(rnd(id,4)-.5f) + .10f*cloud + .085f*mottle + .045f*ply + .07f*fine);
        // the skin is darker where the form was tight against the mix
        c = c*(1 - .05f*sst(.035f,.004f,a.joint)*saturate(.5f+2*cloud));
        c = lerp(c, Vec3(.66f,.645f,.61f), .5f*b.m[4]);
        c = c*(1 - .42f*b.m[0]);
        const Cell stone = cells(u,v, 210,210,seed+10, .9f);
        const Vec3 pebble = lerp(Vec3(.47f,.44f,.40f), Vec3(.64f,.60f,.54f), rnd(stone.id,5));
        c = lerp(c, lerp(Vec3(.47f,.455f,.43f), pebble, sst(.5f,.35f,stone.d1)), .65f*b.m[1]);
        if (b.m[2] < 0) c = lerp(c, Vec3(.655f,.640f,.600f)*(1+.08f*fine), -b.m[2]);
        else c = lerp(c, Vec3(.24f,.225f,.205f), .8f*b.m[2]);
        c = c*(1 - .45f*sst(-.0009f,.0002f, crack.sample(u,v)));
        // rain: grey tracks everywhere, a little rust out of the open ties
        const float track = saturate(around.run)*saturate(.55f + .95f*fbm2(u,v, 190,8,3,seed+23));
        const float rusty = b.m[2] >= 0 ? sst(.030f,.004f, std::fabs(a.tx))*track : 0;
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.80f,.785f,.76f), .7f*track)); c = mulv(c, lerp(Vec3(1,1,1), Vec3(1.03f,.86f,.68f), .50f*rusty));
        const float lime = sst(.12f,.45f, fbm2(u,v, 60,5,3,seed+24))*sst(.05f,.4f, fbm2(u,v, 8,6,3,seed+25));
        c = lerp(c, Vec3(.71f,.70f,.675f), .22f*lime);
        const float deep = saturate(-around.relief/.0020f); c = c*(1 - .16f*deep);
        p.c = c; p.r = .80f + .06f*fine - .07f*sst(-.2f,.3f,mottle)*(1-b.m[1])*sst(.004f,.05f,a.joint) + .10f*b.m[0] + .05f*track;
    }
};

// Glazed wall tile, 75 by 150 mm, as in the subway and in old kitchens and
// lobbies. No two lie in one plane, which is what the reflections show.
struct GlazedTile {
    static constexpr int cols = 8, rows = 16; static constexpr float joint = .0026f;
    float L; int seed; kit::Scattered tone;
    GlazedTile(Tile spec, int, int s) : L(spec.metres), seed(s), tone(std::vector<int>(rows, cols), s+1) {}
    struct At { int row, col, id; float lx, ly, d; };
    At locate(float u, float v) const {
        using namespace kit;
        At a; const float y = v*rows, H = L/rows, W = L/cols; a.row = wrapi((int)std::floor(y), rows);
        const float x = u*cols + .5f*(a.row&1); a.col = wrapi((int)std::floor(x), cols); a.id = (a.row*32 + a.col + 1)*11 + seed*7001;
        a.lx = (fr(x)-.5f)*W; a.ly = (fr(y)-.5f)*H;
        const float lx = a.lx + .0007f*(rnd(a.id,1)-.5f) + .006f*(rnd(a.id,2)-.5f)*a.ly, ly = a.ly + .0007f*(rnd(a.id,3)-.5f) + .004f*(rnd(a.id,4)-.5f)*a.lx;
        const float rc = .0016f, qx = std::fabs(lx)-(.5f*(W-joint)-rc), qy = std::fabs(ly)-(.5f*(H-joint)-rc);
        a.d = rc - std::sqrt(sq(std::max(qx,0.f)) + sq(std::max(qy,0.f))) - std::min(std::max(qx,qy),0.f) + .00016f*fbm2(u,v, 200,200,2,a.id);
        return a;
    }
    // how far into a knocked-off corner or edge, metres
    float chip(const At& a, float u, float v) const {
        using namespace kit;
        float d = -1;
        if (rnd(a.id,5) < .16f) { const float W = L/cols, H = L/rows, s = rnd(a.id,6) < .5f ? -1.f : 1.f, t = rnd(a.id,7) < .5f ? -1.f : 1.f;
            const float along = rnd(a.id,8) < .5f ? (rnd(a.id,9)-.5f)*W*.8f : s*.5f*W; const float r = .0022f + .0050f*sq(rnd(a.id,10));
            d = r - std::sqrt(sq(a.lx-along) + sq((a.ly - t*.5f*H)*1.3f)) + .0016f*fbm2(u,v, 120,120,3,a.id+1); }
        return d;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u,v); const float c = chip(a,u,v), off = sst(0.f,.0004f,c);
        float face = .0007f*(rnd(a.id,11)-.5f) + .011f*(rnd(a.id,12)-.5f)*a.lx + .016f*(rnd(a.id,13)-.5f)*a.ly + arris(a.d, .0030f)*.75f
                   + .000050f*fbm2(u,v, 34,34,2,a.id+2) - off*(.0006f + .10f*std::min(c,.010f) + .0003f*fbm2(u,v,260,260,2,seed+3));
        if (a.d < 0) face += 2.5f*a.d;
        const float worn = saturate(.5f + fbm2(u,v, 16,16,3,seed+4));
        const float grout = -.0012f - .0009f*worn + .00016f*fbm2(u,v, 420,420,2,seed+5) - .5f*std::max(a.d,0.f);
        b.h = std::max(face,grout); b.id = a.id; b.m[0] = sst(-.0001f,.0002f,face-grout); b.m[1] = off; b.m[2] = a.d;
        b.m[3] = std::fabs(a.ly) > .5f*L/rows - .003f ? sst(.22f,.62f, noise2(u,.5f,90,1,seed+6+a.row))*saturate(.35f+1.3f*noise2(u,v,6,8,seed+7)) : 0;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u,v); const int id = a.id; const float t = tone(a.row,a.col);
        const float pool = fbm2(u,v, 30,36,3,id+20), fine = fbm2(u,v, 500,500,2,seed+21), air = fbm2(u,v, 5,5,4,seed+22);
        Vec3 c = lerp(Vec3(.812f,.797f,.730f), Vec3(.855f,.842f,.785f), t); if (rnd(id,14) < .05f) c = Vec3(.846f,.842f,.803f);   // a later repair
        c = c*(1 + .025f*pool);
        // the glaze is thin on the arrises, the clay shows through
        c = lerp(c, Vec3(.70f,.60f,.47f), .34f*sst(.0022f,.0004f,b.m[2]));
        const float speck = spots(u,v, 300,300,id+23, .012f, .08f,.24f); c = c*(1 - .5f*sst(0.f,.6f,speck));
        // crazing: the glaze shrank more than the clay
        const float old = rnd(id,15) < .38f ? saturate(.4f + 1.4f*fbm2(u,v, 18,18,2,id+24)) : 0;
        const Cell z = cells(u + .003f*noise2(u,v,60,60,id+25), v + .003f*noise2(u,v,60,60,id+26), 110,110,id+27);
        const float craze = old*sst(.055f,.012f,z.d2-z.d1); c = lerp(c, Vec3(.50f,.43f,.33f), .42f*craze);
        const Vec3 clay = Vec3(.71f,.60f,.47f)*(1+.16f*fine); c = lerp(c, clay*(.85f+.15f*sst(.0f,.002f,around.edge+.0003f)), b.m[1]);
        const float black = saturate(.5f + .9f*fbm2(u,v, 22,22,4,seed+28));
        const Vec3 grout = lerp(Vec3(.46f,.43f,.385f), Vec3(.215f,.20f,.18f), black)*(1+.18f*fine);
        c = lerp(grout, c, b.m[0]);
        // a greasy film that thickens towards the joints and hangs below them
        const float film = saturate(.42f + .45f*air), rim = sst(.007f,.0f,b.m[2])*b.m[0];
        const float track = saturate(around.run)*saturate(.5f + .9f*fbm2(u,v, 260,10,2,seed+29));
        const float dirt = saturate((.16f*film + .34f*film*rim + .55f*track)*b.m[0]);
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.66f,.59f,.48f), dirt));
        p.c = c; p.r = lerpf(.92f, lerpf(.115f + .30f*dirt + .10f*craze + .03f*fine, .86f, b.m[1]), b.m[0]);
    }
};

// Zinc on steel. The zinc froze in flowers, then dulled; where the sheet was
// cut or drilled the steel underneath rusts and stains what is below it.
struct Corrugated {
    static constexpr int waves = 16;
    float L; int seed;
    Corrugated(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    float wave(float u, float v) const { return u*waves + .035f*kit::noise2(u,v, 4,3,seed+1); }
    struct At { float crest, lap, side, screw; bool head; int id; };
    At locate(float u, float v) const {
        using namespace kit;
        At a; const float w = wave(u,v); a.crest = .5f + .5f*std::cos(2*kPi*w);
        a.lap = (fr(v - .30f + .0015f*fbm2(u,v, 20,1,2,seed+2)))*L;                  // metres above the lower edge of the upper sheet
        a.side = fr(u*2 - .5f/waves*2 + .02f)*.5f*L;                                  // the same for sheets side by side
        const int k = wrapi((int)std::floor(w+.5f), waves); a.id = k;
        const float cx = (w - std::floor(w+.5f))*L/waves; a.screw = 9;
        for (float at : {.335f, .835f}) if ((k&1) == 0) a.screw = std::min(a.screw, std::sqrt(sq(cx - .002f*(rnd(k+seed,at > .5f ? 3 : 2)-.5f)) + sq((v-at)*L - .012f*(rnd(k+seed,at > .5f ? 5 : 4)-.5f))));
        a.head = a.screw < .0085f; return a;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u,v); const float dent = fbm2(u,v, 7,6,3,seed+3);
        float h = .0140f*a.crest*(1 + .10f*dent) + .0018f*dent;
        h += .0011f*sst(.16f*L,.0f,a.lap)*sst(-.0001f,.0006f,a.lap) + .0008f*sst(.10f*L,0.f,a.side)*sst(-.0001f,.0006f,a.side);
        h += .000022f*fbm2(u,v, 420,420,2,seed+4);
        if (a.screw < .0085f) h += .0016f*std::sqrt(std::max(0.f,1-sq(a.screw/.0085f)));
        if (a.screw < .0048f) h += .0034f + arris(.0048f-a.screw,.0012f);
        else h -= .0009f*sst(.024f,.009f,a.screw);                                    // the sheet pulled in under the washer
        const float cut = sst(.0016f,.0f,a.lap)*saturate(.35f + 1.4f*fbm2(u,v, 40,1,3,seed+5));
        b.h = h; b.m[0] = a.crest; b.m[1] = cut;
        b.m[3] = std::max(.9f*cut, a.screw < .0092f && a.screw > .0040f ? .45f + .40f*rnd(a.id + (v > .5f ? 50 : 0) + seed, 6) : 0.f);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u,v);
        // spangle: every flower has its own tilt, so its own brightness, and feathered arms
        const Cell z = cells(u + .003f*noise2(u,v,90,90,seed+10), v + .003f*noise2(u,v,90,90,seed+11), 96,96,seed+12);
        const float turn = 6.28f*rnd(z.id,1), along = std::cos(turn)*z.dx + std::sin(turn)*z.dy, across = -std::sin(turn)*z.dx + std::cos(turn)*z.dy;
        const float feather = std::sin(38*across + 9*std::fabs(along))*sst(.7f,.2f,z.d1), bright = rnd(z.id,2)-.5f;
        const float cloud = fbm2(u,v, 6,8,4,seed+13), fine = fbm2(u,v, 420,420,2,seed+14), dull = saturate(.50f + .55f*cloud - .30f*(b.m[0]-.5f));
        Vec3 c = Vec3(.655f,.668f,.670f)*(1 + (.17f*bright + .035f*feather)*(1-.55f*dull) + .05f*fine);
        c = lerp(c, Vec3(.590f,.598f,.592f)*(1+.05f*fine), .6f*dull);
        float r = .34f + .13f*(rnd(z.id,3)-.5f) + .20f*dull + .04f*fine, metal = 1 - .25f*dull;
        // white rust lies in the troughs where water stood
        const float white = sst(.12f,.46f, fbm2(u,v, 64,22,4,seed+15) + .22f*(1-b.m[0]) - .10f)*saturate(.6f+.9f*fbm2(u,v,170,170,2,seed+16));
        c = lerp(c, Vec3(.735f,.742f,.728f), .38f*white); r = lerpf(r,.78f,.8f*white); metal *= 1 - .8f*white;
        // and red rust starts at every cut edge and hole
        const float flecks = fbm2(u,v, 110,110,3,seed+17), run = saturate(around.run)*saturate(.50f + 1.0f*fbm2(u,v, 230,7,3,seed+18));
        const float ring = sst(.0135f,.0080f, a.screw + .0035f*flecks)*(a.screw > .0048f ? 1.f : .35f)*(.50f + .35f*rnd(a.id + (v > .5f ? 50 : 0) + seed,6));
        const float edge = sst(.012f,.0f, a.lap + .010f*flecks)*saturate(.30f + 1.5f*fbm2(u,v, 26,3,3,seed+19));
        const float rust = saturate(std::max(ring, edge) + .20f*b.m[1]);
        static const Vec3 oxide[4] = { Vec3(.255f,.160f,.120f), Vec3(.400f,.225f,.140f), Vec3(.555f,.320f,.175f), Vec3(.660f,.430f,.250f) };
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.98f,.74f,.52f), .75f*run)); r = lerpf(r,.80f,.7f*run); metal *= 1 - .75f*run;
        c = lerp(c, ramp(oxide, .45f + .8f*flecks), rust); r = lerpf(r,.92f,rust); metal *= 1-rust;
        if (a.screw < .0085f && a.screw > .0048f) { c = lerp(Vec3(.17f,.165f,.16f), c, .3f*rust); r = .8f; metal = 0; }
        const float deep = saturate(-around.relief/.0060f), soot = saturate(.5f*(1-b.m[0]) + .5f*deep)*saturate(.45f+.8f*cloud);
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.66f,.635f,.60f), soot)); r += .08f*soot;
        p.c = c; p.r = r; p.m = metal;
    }
};

// Stainless sheet, brushed one way: lift doors, kitchen fronts, kiosks.
struct BrushedSteel {
    float L; int seed; kit::Plane scratch;
    BrushedSteel(Tile spec, int size, int s) : L(spec.metres), seed(s), scratch(size) {
        std::fill(scratch.v.begin(), scratch.v.end(), -.01f);
        for (int i = 0; i < 34; ++i)
            kit::stroke(scratch, L, L*fr(.382f*i + .2f*hf(i,1,s)), L*fr(.294f*i + .2f*hf(i,2,s)), 6.28f*hf(i,3,s), .015f + .16f*sq(hf(i,4,s)), .00035f, .03f, s*37+i, 0);
    }
    float hair(float u, float v) const {            // strokes of three lengths laid over each other
        using namespace kit;
        return .5f*noise2(u,v, 5,900,seed+1) + .45f*noise2(u,v, 14,610,seed+2) + .35f*noise2(u,v, 40,980,seed+3);
    }
    void shape(float u, float v, kit::Body& b) const {
        const float line = scratch.sample(u,v);
        b.m[0] = hair(u,v); b.m[1] = sst(-.0004f,.0002f,line);
        b.h = .0000500f*b.m[0] + .00045f*kit::fbm2(u,v, 3,3,2,seed+4) - .00004f*b.m[1];
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float cloud = fbm2(u,v, 4,5,4,seed+10);
        // hands: soft smears wiped along with the grain, and the prints left since
        const float smear = sst(.02f,.45f, fbm2(u,v, 7,20,4,seed+11)), print = sst(.28f,.55f, fbm2(u,v, 26,32,3,seed+12))*sst(.0f,.35f,noise2(u,v,5,5,seed+13));
        const float drip = sst(.22f,.55f, fbm2(u,v, 130,4,3,seed+14))*sst(.05f,.45f,fbm2(u,v,6,5,2,seed+15));
        const float film = saturate(.45f*smear + .5f*print + .5f*drip);
        Vec3 c = Vec3(.640f,.632f,.612f)*(1 + .15f*b.m[0] + .03f*cloud);
        c = lerp(c, Vec3(.540f,.528f,.500f), .45f*film); c = lerp(c, Vec3(.74f,.735f,.72f), .55f*b.m[1]);
        p.c = c; p.r = .285f + .080f*b.m[0] + .13f*film + .02f*cloud + .08f*b.m[1]; p.m = 1 - .15f*film;
    }
};

// A shop's roll-down gate: painted slats hooked into each other. Paint goes
// where slat rubs on slat, and hands and boots have scuffed the rest.
struct RollGate {
    static constexpr int slats = 16;
    float L; int seed;
    RollGate(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    struct At { float y, bow; int row, id; };
    At locate(float u, float v) const {
        using namespace kit;
        At a; const float y = v*slats; a.row = wrapi((int)std::floor(y), slats); a.id = a.row*7 + seed*331;
        a.y = fr(y); a.bow = noise2(u,(a.row+.5f)/slats, 3,slats,seed+1); return a;
    }
    float loose(const At& a, float u, float v) const {
        using namespace kit;
        float fu = u, fv = v; flake(fu, fv, 260, seed+2, .85f);
        const float rub = std::max(sst(.10f,.0f,std::fabs(a.y-.80f)), sst(.10f,.01f,std::min(a.y,1-a.y)));
        return .50f*fbm2(fu,fv, 11,26,4,seed+3) + .40f*fbm2(fu,fv, 60,70,2,seed+4) + .15f*rub + .10f*(rnd(a.id,1)-.5f) - .335f;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u,v); const float t = a.y;
        // a shallow bow, a tight curl at the top, and the hook of the next slat
        const float body = .0075f*std::sqrt(std::max(0.f, 1 - sq((t-.42f)/.50f))), curl = .0088f*std::pow(std::max(0.f, 1 - sq((t-.885f)/.080f)), .7f);
        float h = std::max(body, curl) - .0036f*sst(.048f,.004f,std::min(t,1-t));
        const float dent = fbm2(u,v, 9,10,3,seed+5); h += .0009f*a.bow + .0011f*dent*sst(.0f,.25f,t)*sst(.8f,.6f,t);
        const float l = loose(a,u,v), off = sst(0.f,.006f,l);
        const float peel = fbm2(u,v, 160,160,2,seed+6);
        b.h = h + (1-off)*(.00022f + .00006f*peel); b.m[0] = l; b.m[1] = t;
        b.m[3] = std::max(off*sst(.02f,.05f,l)*.8f, t < .035f ? sst(.05f,.5f,noise2(u,.5f,60,1,a.id+2)) : 0.f);
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u,v); const float l = b.m[0], on = 1 - sst(0.f,.006f,l);
        const float cloud = fbm2(u,v, 6,6,4,seed+20), chalk = fbm2(u,v, 26,60,4,seed+21), fine = fbm2(u,v, 420,420,2,seed+22);
        // scuffs run across the slats' crowns and leave black rubber or bare streaks
        const float crown = sst(.0002f,.0022f,around.relief), scuff = sst(.18f,.50f, fbm2(u + .01f*noise2(u,v,5,5,seed+23),v, 9,120,3,seed+24))*crown;
        Vec3 c = Vec3(.515f,.520f,.500f)*(1 + .08f*cloud + .07f*chalk + .04f*fine + .05f*(rnd(a.id,3)-.5f));
        c = lerp(c, Vec3(.60f,.605f,.585f), .35f*scuff);
        const float deep = saturate(-around.relief/.0040f), low = saturate(-around.edge/.0009f);
        const float run = saturate(around.run)*saturate(.5f + .9f*fbm2(u,v, 200,12,2,seed+25));
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.46f,.435f,.40f), saturate(.75f*deep + .35f*low)));
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.82f,.72f,.60f), .55f*run));
        float r = .52f + .08f*chalk + .14f*deep + .08f*scuff, metal = 0;
        // under the paint is zinc, and where that wore out, rust
        const float flecks = fbm2(u,v, 90,90,3,seed+26), rust = sst(.055f,.085f, l + .05f*flecks);
        Vec3 bare = lerp(Vec3(.600f,.608f,.605f)*(1+.08f*fine), Vec3(.42f,.255f,.165f)*(1+.5f*flecks), rust); bare = bare*(1 - .45f*deep);
        c = lerp(bare, c, on); r = lerpf(lerpf(.46f,.90f,rust), r, on); metal = (1-on)*(1-rust);
        p.c = c; p.r = r; p.m = metal;
    }
};
} // namespace materials
