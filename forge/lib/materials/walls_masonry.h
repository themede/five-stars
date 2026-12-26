// Brick, painted brick and cut stone.
#pragma once
#include "walls_kit.h"

namespace materials {

// American common bond: five courses of stretchers, then one of headers tying
// the wall together. Every brick is its own: how it was fired, how it sits,
// how blunt its arrises are, what is chipped off it. Mortar is pressed between
// them, struck concave and then washed out by a century of rain.
struct Brickwork {
    static constexpr int cols = 10, rows = 30;
    float L, H; int size, seed; bool painted;
    kit::Scattered fired, hue;
    Brickwork(Tile spec, int n, int s, bool paint = false) : L(spec.metres), H(spec.metres/rows), size(n), seed(s), painted(paint) {
        std::vector<int> count; for (int r = 0; r < rows; ++r) count.push_back(header(r) ? 2*cols : cols);
        fired = kit::Scattered(count, seed+1); hue = kit::Scattered(count, seed+2);
    }
    static bool header(int row) { return row % 6 == 5; }
    struct At { int row, col, id; float lx, ly, W; };
    At locate(float u, float v) const {
        At a; const float y = v*rows; a.row = wrapi((int)std::floor(y), rows);
        const int n = header(a.row) ? 2*cols : cols; const float x = u*n + .5f*(a.row & 1);
        a.col = wrapi((int)std::floor(x), n); a.W = L/n; a.lx = (fr(x)-.5f)*a.W; a.ly = (fr(y)-.5f)*H;
        a.id = (a.row*64 + a.col + 1)*13 + seed*30011;
        return a;
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u, v); const int id = a.id;
        const float t = fired(a.row, a.col);
        const float lx = a.lx + .0030f*(rnd(id,1)-.5f), ly = a.ly + .0022f*(rnd(id,2)-.5f) + .010f*(rnd(id,3)-.5f)*a.lx;
        const float joint = .0095f, hx = .5f*(a.W-joint) + .0018f*(rnd(id,4)-.5f), hy = .5f*(H-joint) + .0016f*(rnd(id,5)-.5f);
        const float blunt = rnd(id,6), radius = .0016f + .0050f*blunt*blunt;
        // distance in from the rim of a box with soft corners, then roughened
        const float rc = .002f + .005f*blunt, qx = std::fabs(lx)-(hx-rc), qy = std::fabs(ly)-(hy-rc);
        float d = rc - std::sqrt(sq(std::max(qx,0.f)) + sq(std::max(qy,0.f))) - std::min(std::max(qx,qy), 0.f);
        const float rag = .4f + 1.2f*rnd(id,7);
        d += .0016f*rag*fbm2(u,v, 70,70,2,id) + .0011f*rag*fbm2(u,v, 300,300,2,id+1);
        const float chipN = fbm2(u,v, 85,85,3,id+2);
        const float chip = sst(.30f-.16f*rnd(id,8), .52f, chipN)*sst(.017f,.002f,d);
        d -= .0065f*chip;
        if (rnd(id,9) < .07f) {                     // a corner knocked off
            const float sx = rnd(id,10) < .5f ? -1.f : 1.f, sy = rnd(id,11) < .5f ? -1.f : 1.f;
            d = std::min(d, .8f*((hx - sx*lx) + (hy - sy*ly)*.9f) - .011f - .016f*rnd(id,12) + .008f*fbm2(u,v,90,90,3,id+3));
        }
        const float wu = u + .0012f*noise2(u,v,240,240,id+4), wv = v + .0012f*noise2(u,v,240,240,id+5);
        const float open = rnd(id,13);              // most bricks are dense, a few are full of holes
        const float pit = spots(wu,wv, 330,330,id+6, .015f+.22f*open*open*open, .12f,.46f);
        const float gouge = spots(wu,wv, 90,90,id+7, .02f+.05f*rnd(id,14), .10f,.36f);
        const float drag = fbm2(u,v, 26,380,2,id+8), grain = noise2(u,v,880,880,seed+9);
        const float fold = rnd(id,15) < .22f ? pow4(ridge2(u,v, 9,60,3,id+10))*sst(0.f,.3f,noise2(u,v,16,40,id+12)) : 0;
        float face = .0026f*(rnd(id,16)-.5f) + .012f*(rnd(id,17)-.5f)*a.lx + .02f*(rnd(id,18)-.5f)*a.ly
                   + arris(d, radius) + .00045f*drag + .00022f*grain + .0009f*fbm2(u,v, 34,34,2,id+11)
                   - .0015f*sst(0,.7f,pit) - .0030f*sst(0,.8f,gouge) - .0010f*fold - .0012f*chip;
        if (d < 0) face += 2.4f*d;
        // the mortar: struck concave, sandy, eaten away in places
        const float washed = saturate(.5f + 1.1f*fbm2(u,v, 5,5,4,seed+20));
        const float hole = sst(.24f,.46f, fbm2(u,v, 46,46,3,seed+21) + .12f*(washed-.5f));
        const float across = saturate(1 + d/(.5f*joint));   // 0 in the middle of the joint
        const float bed = -.0026f - .0034f*washed - .0042f*hole + .0018f*across*across
                        + .0009f*fbm2(u,v, 190,190,3,seed+22) + .0004f*noise2(u,v,900,900,seed+23) - .5f*std::max(d,0.f);
        b.h = std::max(face, bed); b.id = id;
        b.m[0] = sst(-.0002f, .0007f, face-bed); b.m[1] = std::max(sst(0,.6f,pit), std::max(sst(0,.6f,gouge), .8f*fold)); b.m[2] = d;
        b.m[3] = t;
    }
    static float pow4(float x) { x *= x; return x*x; }

    // bare brick and mortar
    void bare(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u, v); const int id = a.id; const float t = b.m[3], q = hue(a.row, a.col), d = b.m[2];
        static const Vec3 fire[7] = { Vec3(.400f,.280f,.240f), Vec3(.465f,.292f,.230f), Vec3(.520f,.316f,.240f), Vec3(.560f,.340f,.255f),
                                      Vec3(.590f,.368f,.278f), Vec3(.635f,.405f,.300f), Vec3(.690f,.480f,.370f) };
        Vec3 c = ramp(fire, .14f + .66f*(t + .10f*(1-t)*(1-t)));
        c = c + Vec3(.018f,-.002f,-.018f)*(2*q-1);
        // the fire reached one side of the brick more than the other
        const float flash = fbm2(u,v, 13,20,3,id+30), body = fbm2(u,v, 70,110,3,id+31), fine = fbm2(u,v, 420,420,2,seed+32);
        c = c*(1 + .20f*flash + .16f*body + .15f*fine);
        c = lerp(c, Vec3(.335f,.250f,.222f), .42f*sst(.20f,.55f, flash + .55f*(rnd(id,20)-.55f) - .5f*t));
        const float spot = spots(u,v, 260,260,id+33, .02f+.16f*sq(rnd(id,21)), .10f,.34f);  // iron in the clay
        c = c*(1 - .40f*sst(0,.5f,spot));
        c = c*(1 - .34f*b.m[1]);
        // rubbed arrises show the raw, lighter clay
        c = lerp(c, Vec3(.70f,.47f,.36f), .55f*sst(.00035f,.0013f,around.edge)*sst(.012f,.001f,d));
        // a film of mortar left on the face by the trowel
        const float smear = sst(.10f,.42f, fbm2(u,v, 60,90,3,seed+34) + .22f*sst(.012f,0.f,d))*sst(.022f,.002f,d);
        c = lerp(c, Vec3(.66f,.59f,.51f), .42f*smear);
        const float sand = noise2(u,v,900,900,seed+23), lump = fbm2(u,v,190,190,3,seed+22);
        Vec3 m = lerp(Vec3(.60f,.545f,.465f), Vec3(.70f,.645f,.56f), saturate(.5f + .9f*fbm2(u,v, 9,9,3,seed+35)));
        m = m*(1 + .10f*sand + .16f*lump);
        p.c = lerp(m, c, b.m[0]);
        // soot keeps to the recesses, and lies thicker in some parts of the wall
        const float air = fbm2(u,v, 4,4,4,seed+36);
        const float deep = saturate(-around.relief/.0045f), film = saturate(.45f + .7f*air);
        p.c = mulv(p.c, lerp(Vec3(1,1,1), Vec3(.60f,.575f,.56f), saturate(.75f*deep*film + .10f*film)));
        // salts that bled out of the mortar
        const float salt = sst(.22f,.50f, fbm2(u,v, 11,15,4,seed+37))*sst(-.1f,.45f, fbm2(u,v,120,120,3,seed+38));
        p.c = lerp(p.c, Vec3(.76f,.72f,.67f), .20f*salt);
        p.r = lerpf(.95f, .86f - .16f*sst(.22f,.0f,t) + .10f*fine + .08f*b.m[1], b.m[0]) + .05f*smear;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const { bare(u, v, b, around, p); }
};

// Courses of large thin-jointed blocks, faced by a mason.
struct Ashlar {
    int cols, rows; float L, W, H, joint; int seed;
    kit::Scattered tone, tint;
    static float under(float d) { return .5f*std::max(d,0.f); }     // mortar stays out of the block
    Ashlar(Tile spec, int c, int r, float j, int s) : cols(c), rows(r), L(spec.metres), W(L/c), H(L/r), joint(j), seed(s),
        tone(std::vector<int>((size_t)r, c), s+1), tint(std::vector<int>((size_t)r, c), s+2) {}
    struct At { int row, col, id; float lx, ly, d; };
    // d: in from the rim of the block, metres; `rag` roughens it
    At locate(float u, float v, float rag) const {
        using namespace kit;
        At a; const float y = v*rows; a.row = wrapi((int)std::floor(y), rows);
        const float x = u*cols + .5f*(a.row & 1); a.col = wrapi((int)std::floor(x), cols);
        a.lx = (fr(x)-.5f)*W; a.ly = (fr(y)-.5f)*H; a.id = (a.row*64 + a.col + 1)*13 + seed*30011;
        a.d = std::min(.5f*W - std::fabs(a.lx), .5f*H - std::fabs(a.ly)) - .5f*joint;
        if (rag > 0) {
            a.d += rag*(.0011f*fbm2(u,v, 90,90,2,a.id) + .0007f*fbm2(u,v, 420,420,2,a.id+1));
            const float n = fbm2(u,v, 44,44,4,a.id+2);
            a.d -= .010f*sst(.36f - .10f*rnd(a.id,1), .62f, n)*sst(.030f,.004f,a.d)*rag;
        }
        return a;
    }
};

// Indiana limestone: sawn, then dressed with a toothed chisel inside a rubbed
// margin. Fine and even; what gives it away is the shell in it, the soot that
// rain never reaches and the paler tracks where it does.
struct Limestone : Ashlar {
    Limestone(Tile spec, int, int s) : Ashlar(spec, 4, 8, .0055f, s) {}
    float strokes(float u, float v, int id) const {
        const float bend = .55f*kit::fbm2(u,v, 12,9,2,id+3);
        const float line = std::sin(2*kPi*(300*u + bend) + 6.28f*kit::rnd(id,2));
        return line*saturate(.55f + 1.1f*kit::noise2(u,v, 300,34,id+4));
    }
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u, v, 1); const int id = a.id;
        const float worn = saturate(.45f + .9f*fbm2(u,v, 5,6,4,seed+5));
        const float inner = sst(.024f,.027f, a.d + .0008f*noise2(u,v,90,90,id+5));
        const float cut = inner*strokes(u,v,id)*(1-.75f*worn)*(.35f + .65f*rnd(id,3));
        const float grain = fbm2(u,v, 520,520,2,seed+6), mid = fbm2(u,v, 60,60,3,id+7);
        const float pit = spots(u + .001f*noise2(u,v,300,300,id+8), v, 210,210,id+9, .012f+.05f*rnd(id,6)*rnd(id,6), .08f,.36f);
        float face = .0016f*(rnd(id,4)-.5f) + arris(a.d, .0018f + .0022f*rnd(id,5)) + .00060f*cut - .0007f*inner
                   + .00026f*grain + .00055f*mid - .0014f*sst(0,.8f,pit);
        if (a.d < 0) face += 2.f*a.d;
        const float open = sst(.20f,.46f, fbm2(u,v, 30,30,3,seed+10));
        const float bed = -.0030f - .0035f*open + .0006f*fbm2(u,v,240,240,2,seed+11) - under(a.d);
        b.h = std::max(face, bed); b.id = id;
        b.m[0] = sst(-.0002f,.0006f, face-bed); b.m[1] = std::max(sst(0,.6f,pit), .30f*saturate(-cut)); b.m[2] = a.d;
        // water gathers along the bed joints and leaves them where they are open
        b.m[3] = std::fabs(a.ly) > .5f*H - .010f ? sst(.05f,.40f, fbm2(u,v, 34,3,3,seed+12)) : 0;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u, v, 0); const int id = a.id; const float t = tone(a.row,a.col), q = tint(a.row,a.col);
        Vec3 c = lerp(Vec3(.694f,.665f,.592f), Vec3(.743f,.711f,.630f), t) + Vec3(.010f,.001f,-.013f)*(2*q-1);
        const float cloud = fbm2(u,v, 16,24,4,id+20), bedding = fbm2(u + .010f*noise2(u,v,9,9,id+19),v + .006f*noise2(u,v,7,9,id+18), 9,90,4,id+21), fine = fbm2(u,v, 480,480,2,seed+22);
        c = c*(1 + .085f*cloud + .055f*bedding + .12f*fine);
        // broken shell: short pale and dark flecks lying along the bed
        const float shell = spots(u + .002f*noise2(u,v,150,150,id+23), v, 130,330,id+24, .20f, .12f,.48f);
        c = c*(1 + (rnd((int)(u*130)*977 + (int)(v*330), 5) < .5f ? .13f : -.12f)*sst(0,.5f,shell));
        const float vein = sst(.80f,.98f, ridge2(u,v, 3,5,4,id+25))*sst(-.05f,.3f, noise2(u,v,7,7,id+26));
        c = lerp(c, Vec3(.60f,.52f,.40f), .22f*vein);
        c = c*(1 - .35f*b.m[1]);
        const float lump = fbm2(u,v,240,240,2,seed+11);
        c = lerp(Vec3(.40f,.385f,.350f)*(1+.2f*lump), c, b.m[0]);
        c = lerp(c, Vec3(.80f,.775f,.70f), .5f*sst(.0003f,.0011f,around.edge)*sst(.010f,.001f,b.m[2]));
        const float air = fbm2(u,v, 9,11,4,seed+27), deep = saturate(-around.relief/.0030f);
        const float film = saturate(.38f + .3f*air);
        const float track = saturate(around.run)*saturate(.65f + .9f*fbm2(u,v, 160,14,3,seed+28));
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.70f,.69f,.68f), saturate(.48f*film*(1-.8f*track) + .60f*deep)));
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.80f,.77f,.71f), .55f*track*track));
        p.c = c; p.r = .80f + .08f*fine + .06f*b.m[1] + .10f*(1-b.m[0]) + .05f*film;
    }
};

// Brownstone: a soft sandstone of the row houses. It was laid with its bed on
// edge, so it comes off in sheets, and each sheet leaves a step.
struct Brownstone : Ashlar {
    Brownstone(Tile spec, int, int s) : Ashlar(spec, 3, 6, .0045f, s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const At a = locate(u, v, 1.15f); const int id = a.id;
        const float lam = fbm2(u + .012f*noise2(u,v,11,13,id+9),v + .004f*noise2(u,v,9,12,id+10), 13,230,3,id+3), grain = fbm2(u,v, 560,560,2,seed+4);
        // how many sheets are gone here
        const float w = fbm2(u,v, 36,42,3,id+5);
        const float gone = .8f*fbm2(u,v, 9,12,3,id+6) + .16f*w + .34f*tint(a.row,a.col) - .50f + .20f*sst(.05f,0.f,a.d);
        float depth = 0;
        // each sheet breaks along its own ragged line, sharp in one place and worn to a slope in another
        float fu = u, fv = v; fu += .006f*fbm2(u,v, 70,90,3,id+15); fv += .004f*fbm2(u,v, 80,110,3,id+16);
        for (int k = 0; k < 2; ++k) {
            const float at = .11f*k, blunt = .008f + .060f*sst(-.1f,.45f, noise2(u,v,17,19,id+17+k));
            const float s = sst(at, at + blunt, gone + .13f*fbm2(fu,fv, 38+17*k,60+13*k,4,id+7+k)); depth += s*(k ? .8f : 1.2f);
        }
        const float raw = saturate(depth);
        float face = .0020f*(rnd(id,3)-.5f) + arris(a.d, .003f + .004f*rnd(id,4)) + .00030f*lam + (.00026f + .00030f*raw)*grain
                   + .0006f*fbm2(u,v, 40,40,3,id+12) - .0017f*depth + raw*(.0007f*fbm2(u,v,130,150,3,id+13) + .0004f*lam);
        if (a.d < 0) face += 2.f*a.d;
        const float bed = -.0032f - .0030f*sst(.15f,.45f, fbm2(u,v, 26,26,3,seed+14)) + .0005f*fbm2(u,v,260,260,2,seed+15) - under(a.d);
        b.h = std::max(face, bed); b.id = id; b.m[0] = sst(-.0002f,.0006f, face-bed); b.m[1] = depth; b.m[2] = a.d;
        b.m[3] = std::fabs(a.ly) > .5f*H - .010f ? sst(.05f,.40f, fbm2(u,v, 30,3,3,seed+16)) : 0;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u, v, 0); const int id = a.id; const float t = tone(a.row,a.col), q = tint(a.row,a.col), raw = saturate(b.m[1]);
        Vec3 c = lerp(Vec3(.416f,.306f,.243f), Vec3(.484f,.354f,.279f), t) + Vec3(.012f,.000f,-.010f)*(2*q-1);
        const float cloud = fbm2(u,v, 9,13,5,id+20), fine = fbm2(u,v, 520,520,2,seed+22);
        const float lam = fbm2(u + .014f*noise2(u,v,9,11,id+18),v + .007f*noise2(u,v,7,9,id+19), 11,110,4,id+21);
        c = c*(1 + .11f*cloud + .10f*lam + .20f*fine);
        // the skin is dark with a century of soot, the sandstone under it is not
        const Vec3 fresh = Vec3(.530f,.380f,.285f)*(1 + .14f*lam + .20f*fine + .10f*cloud);
        c = lerp(c, fresh, raw*(.40f + .18f*b.m[1]));
        const float mica = spots(u,v, 520,520,seed+23, .05f, .08f,.26f);
        c = c*(1 + .14f*sst(.1f,.6f,mica));
        c = lerp(Vec3(.300f,.250f,.215f)*(1 + .25f*fbm2(u,v,260,260,2,seed+15) + .22f*fbm2(u,v,12,12,4,seed+31)), c, b.m[0]);
        c = lerp(c, Vec3(.60f,.45f,.36f), .45f*sst(.0003f,.0012f,around.edge));
        const float air = fbm2(u,v, 9,11,4,seed+27), deep = saturate(-around.relief/.0032f), film = saturate(.42f + .4f*air)*(1-.5f*raw);
        const float track = saturate(around.run)*saturate(.6f + .9f*fbm2(u,v, 150,12,3,seed+28));
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.62f,.60f,.59f), saturate(.45f*film + .65f*deep)));
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.78f,.76f,.74f), .45f*track));
        const float salt = sst(.18f,.46f, fbm2(u,v, 10,13,4,seed+29))*sst(-.05f,.4f, fbm2(u,v,140,140,3,seed+30));
        p.c = lerp(c, Vec3(.66f,.59f,.53f), .22f*salt);
        p.r = .88f + .08f*fine + .05f*raw;
    }
};

// The pressed brick of flats and offices: hard, sharp, thin jointed, laid as
// plain stretchers. Wires cut its face, iron burnt through it in specks, and the
// kiln left some of it darker. Neutral, so the house says whether it is buff,
// white, grey or brown.
struct FaceBrick : Ashlar {
    FaceBrick(Tile spec, int, int s) : Ashlar(spec, 12, 36, .0080f, s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        At a = locate(u, v, .55f); const int id = a.id;
        // no two sit quite true
        a.d += .0009f*(rnd(id,10)-.5f) + .008f*(rnd(id,11)-.5f)*a.lx*(a.ly > 0 ? 1.f : -1.f);
        const float wire = fbm2(u + .002f*noise2(u,v,60,60,id+3), v, 420,40,2,id+4), grain = fbm2(u,v, 640,640,2,seed+6);
        const float pit = spots(u,v, 260,260,id+5, .03f, .08f,.34f);
        float face = .0018f*(rnd(id,4)-.5f) + .010f*(rnd(id,5)-.5f)*a.lx + .016f*(rnd(id,6)-.5f)*a.ly
                   + arris(a.d, .0016f) + .00034f*wire + .00020f*grain - .0012f*sst(0.f,.7f,pit);
        if (a.d < 0) face += 2.4f*a.d;
        const float worn = saturate(.45f + 1.0f*fbm2(u,v, 6,6,3,seed+7)), hole = sst(.34f,.54f, fbm2(u,v, 50,50,3,seed+8));
        const float across = saturate(1 + a.d/(.5f*joint));
        const float bed = -.0030f - .0016f*worn - .0032f*hole + .0014f*across*across + .0005f*fbm2(u,v, 260,260,2,seed+9) - under(a.d);
        b.h = std::max(face, bed); b.id = id; b.m[0] = sst(-.0002f,.0005f, face-bed); b.m[1] = sst(0.f,.6f,pit); b.m[2] = a.d;
        b.m[3] = b.m[0]*sst(.62f,.90f, noise2(u,.5f, 70,1,seed+30))*sst(.0f,.5f,noise2(u,v,5,7,seed+31))*.55f;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const At a = locate(u, v, 0); const int id = a.id; const float t = tone(a.row, a.col), q = tint(a.row, a.col);
        static const Vec3 kiln[5] = { Vec3(.430f,.392f,.345f), Vec3(.535f,.492f,.432f), Vec3(.585f,.545f,.482f), Vec3(.622f,.584f,.522f), Vec3(.690f,.655f,.592f) };
        const float cloud = fbm2(u,v, 16,30,3,id+20), fine = fbm2(u,v, 520,520,2,seed+21), wire = fbm2(u,v, 420,40,2,id+4);
        Vec3 c = ramp(kiln, .20f + .60f*t) + Vec3(.014f,0,-.014f)*(2*q-1);
        c = c*(1 + .10f*cloud + .09f*fine + .05f*wire);
        const float iron = spots(u,v, 330,330,id+22, .05f + .20f*sq(rnd(id,7)), .10f,.36f);
        c = c*(1 - .55f*sst(0.f,.5f,iron)); c = c*(1 - .30f*b.m[1]);
        c = lerp(c, Vec3(.74f,.70f,.63f), .35f*sst(.0003f,.0011f,around.edge)*sst(.008f,.001f,b.m[2]));
        const float sand = noise2(u,v, 880,880,seed+23);
        const Vec3 mortar = lerp(Vec3(.520f,.500f,.462f), Vec3(.640f,.620f,.578f), saturate(.5f + .9f*fbm2(u,v, 8,8,3,seed+24)))*(1 + .12f*sand);
        c = lerp(mortar, c, b.m[0]);
        const float air = saturate(.45f + .7f*fbm2(u,v, 4,4,4,seed+25)), deep = saturate(-around.relief/.0035f);
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.62f,.60f,.575f), saturate(.60f*deep*air + .08f*air)));
        c = mulv(c, lerp(Vec3(1,1,1), Vec3(.74f,.72f,.68f), .55f*saturate(around.run)));
        p.c = c; p.r = lerpf(.94f, .70f + .10f*(1-t) + .06f*fine + .10f*b.m[1] - .16f*sst(0.f,.5f,iron), b.m[0]);
    }
};
} // namespace materials
