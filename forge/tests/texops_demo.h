// Every operation of texops.h on a small example, for looking at and for
// copying from. Included by tests/texops.cpp.
#pragma once
#include "../core/texops.h"
#include "../core/tile.h"
#include <direct.h>

using Px = Swatch::Px;
static Image greyOf(const tex::Map& m, bool stretch = true) {
    const tex::Map k = stretch ? tex::norm(m, .001f) : m; Image o(m.n, m.n); for (size_t i = 0; i < k.v.size(); ++i) o.px[3*i] = o.px[3*i+1] = o.px[3*i+2] = (uint8_t)(saturate(k.v[i])*255 + .5f); return o;
}
static Image flipped(const Image& a) { Image o = a; for (int y = 0; y < a.h; ++y) std::copy(a.at(0, a.h - 1 - y), a.at(0, a.h - 1 - y) + a.w*a.ch, o.at(0, y)); return o; }
static Image litOf(Swatch s, float ao) {
    s.finish(ao); TileRecipe r{ "demo", s.Lx, s.Nx, [&](int, int) { return s; } }; TileMaps m; std::string e; if (!bakeTile(r, s.Nx, 1, m, e)) { printf("%s\n", e.c_str()); return Image(64, 64); } return m.lit;
}

// Brickwork: chipped by slopeBlur, cracked along the joints, stained by drips, worn on the edges.
static Swatch demoBrick(int n, int seed) {
    const float L = 1.2f; Swatch s = tex::canvas(L, n); const int cols = 5, rows = 16;
    auto unit = [=](float u, float v, int& c, int& r) { const float y = v*rows; r = wrapi((int)std::floor(y), rows); const float x = u*cols + .5f*(r & 1); c = wrapi((int)std::floor(x), cols);
        return std::min((.5f - std::fabs(fr(x) - .5f))*L/cols, (.5f - std::fabs(fr(y) - .5f))*L/rows); };
    tex::Map h = tex::make(n, L, [&](float u, float v) { int c, r; const float d = unit(u, v, c, r) - .005f; return .008f*sst(-.0015f, .004f, d) + .0015f*hf(c, r, seed); });
    const tex::Map joints = tex::make(n, L, [&](float u, float v) { int c, r; return sst(.012f, .005f, unit(u, v, c, r)); });
    h = tex::slopeBlur(h, tex::make(n, L, [&](float u, float v) { return tex::fbm2(u, v, 50, 50, 3, seed); }), .006f, tex::Low);
    tex::Crack k; k.count = 1; k.length = 1.6f; k.width = .010f; k.fork = 2; k.angle = 1.1f; k.spread = .3f; k.weak = &joints; k.pull = 2; const tex::Map cr = tex::cracks(n, L, k, seed);
    tex::each(h, [&](float u, float v, int i, float& x) { x += .0006f*tex::fbm2(u, v, 90, 90, 3, seed + 5) - .012f*cr[i]; });
    const tex::Curve w = tex::curvature(h, .004f); tex::Drip d; d.length = .5f; d.seed = seed;
    const tex::Map leak = tex::drips(h, tex::make(n, L, [&](float u, float v) { return tex::marks(u, v, 7, 7, seed + 9, .22f, .1f, .3f); }), d);
    tex::each(s, [&](float u, float v, int i, Px& p) { int c, r; const float face = sst(.0035f, .0055f, h[i] + .010f*cr[i]); unit(u, v, c, r); const float grit = tex::fbm2(u, v, 120, 120, 3, seed + 6);
        const Vec3 brick = lerp(Vec3(.46f,.25f,.19f), Vec3(.60f,.37f,.27f), hf(c, r, seed + 1))*(1 + .25f*grit);
        p.c = lerp(Vec3(.62f,.58f,.51f)*(1 + .15f*grit), brick, face); p.c = lerp(p.c, p.c*1.35f, .7f*sst(.3f, .8f, w.edge[i] + .4f*grit)); p.c = p.c*(1 - .45f*w.cavity[i])*(1 - .5f*leak[i])*(1 - .6f*cr[i]); p.h = h[i]; p.r = .85f; });
    return s;
}
// Crushed stone of mixed sizes, each stone cut by planes.
static Swatch demoGravel(int n, int seed) {
    const float L = .5f; Swatch s = tex::canvas(L, n, Vec3(.10f,.095f,.09f)); const std::vector<tex::Spot> at = tex::pack(L, 2600, .004f, .022f, 1.6f, seed, .92f);
    const tex::Cover st = tex::scatter(n, L, at, 1.15f, [](float x, float y, const tex::Spot& o) { float h = o.r*(.75f + .3f*o.rnd(20)) + .35f*(o.rnd(21) - .5f)*x + .35f*(o.rnd(22) - .5f)*y;
        for (int k = 0; k < 6; ++k) { const float a = (k + .6f*(o.rnd(k) - .5f))*kPi/3; h = std::min(h, (o.r*(.8f + .3f*o.rnd(k + 8)) - x*std::cos(a) - y*std::sin(a))*(1.2f + o.rnd(k + 14))); } return h > 0 ? h : tex::none; });
    tex::each(s, [&](float u, float v, int i, Px& p) { if (st.who[i] < 0) return; const tex::Spot& o = at[(size_t)st.who[i]]; const float g = tex::fbm2(u, v, 100, 100, 3, seed);
        p.h = st.h[i] + .0004f*g; p.c = lerp(Vec3(.42f,.40f,.38f), Vec3(.62f,.58f,.52f), o.rnd(30))*(.8f + .3f*o.rnd(31) + .25f*g); });
    return s;
}
// Leaves: overlapping by height, the veins drawn from the leaf's own x and y.
static Swatch demoLeaves(int n, int seed) {
    const float L = .6f; Swatch s = tex::canvas(L, n, Vec3(.16f,.13f,.10f)); const std::vector<tex::Spot> at = tex::spots(L, .030f, seed);
    const tex::Cover c = tex::scatter(n, L, at, 2.f, [](float x, float y, const tex::Spot& o) { const float l = o.r*(1.4f + .5f*o.rnd(0)), t = x/l; if (std::fabs(t) >= 1) return tex::none; const float w = l*.45f*(1 - t*t)*(1 - .35f*t), d = std::fabs(y + .15f*l*t*t)/w;
        return d < 1 ? .004f*o.rnd(1) + .003f*(1 - d*d) + .006f*t*(o.rnd(2) - .3f) + .003f : tex::none; });
    tex::each(s, [&](float u, float v, int i, Px& p) { if (c.who[i] < 0) return; const tex::Spot& o = at[(size_t)c.who[i]]; const float l = o.r*(1.4f + .5f*o.rnd(0)), y = c.y[i] + .15f*sq(c.x[i])/l, mid = sst(.0009f, .0002f, std::fabs(y)), side = sst(.8f, 1.f, std::cos(2*kPi*(c.x[i] - std::fabs(y)*.8f)/.0065f));
        p.h = c.h[i] - .0006f*mid; p.c = lerp(Vec3(.42f,.24f,.10f), Vec3(.62f,.50f,.18f), o.rnd(5))*(.75f + .4f*o.rnd(6) + .2f*mid + .10f*side + .2f*tex::fbm2(u, v, 60, 60, 3, seed)); });
    return s;
}
// Dried mud: cells with a joint of true width, warped so the plates are not polygons.
static Swatch demoMud(int n, int seed) {
    const float L = 1; Swatch s = tex::canvas(L, n); tex::Map e = tex::make(n, L, [&](float u, float v) { return tex::cells(u, v, 9, 9, L, .9f, seed).edge; });
    e = tex::warp(e, tex::make(n, L, [&](float u, float v) { return tex::fbm2(u, v, 14, 14, 4, seed + 1); }), tex::make(n, L, [&](float u, float v) { return tex::fbm2(u, v, 14, 14, 4, seed + 2); }), .03f);
    tex::each(s, [&](float u, float v, int i, Px& p) { const float d = e[i], g = tex::fbm2(u, v, 70, 70, 4, seed + 3); p.h = .012f*sst(.001f, .012f, d) + .004f*sst(.01f, .05f, d) + .0012f*g; p.c = Vec3(.52f,.43f,.33f)*(1 + .25f*g + .12f*tex::fbm2(u,v,6,6,3,seed+4))*(.45f + .55f*sst(.001f, .007f, d)); });
    return s;
}
// Concrete with cracks that fork and stop at each other, then the dirt around them.
static Swatch demoConcrete(int n, int seed) {
    const float L = 2; Swatch s = tex::canvas(L, n); tex::Crack c; c.count = 5; c.length = 1.6f; c.width = .008f; const tex::Map k = tex::cracks(n, L, c, seed), halo = tex::blur(k, .012f);
    tex::each(s, [&](float u, float v, int i, Px& p) { const float g = tex::fbm2(u, v, 160, 160, 3, seed), m = tex::fbm2(u, v, 7, 7, 4, seed + 1); p.h = .0012f*g - .01f*k[i]; p.c = Vec3(.52f,.51f,.48f)*(1 + .14f*m + .16f*g)*(1 - .75f*k[i])*(1 - 1.1f*std::min(.3f, halo[i])); });
    return s;
}
// Painted steel plates: paint gone from the edges, scratches, brushed metal below. Metalness goes with it.
static Swatch demoSteel(int n, int seed) {
    const float L = .8f; Swatch s = tex::canvas(L, n); const tex::Map h = tex::make(n, L, [&](float u, float v) { const float d = std::min(.5f - std::fabs(fr(u*2) - .5f), .5f - std::fabs(fr(v*2) - .5f))*L/2; float b = 0; for (int k = 0; k < 4; ++k) { const float x = fr(u*2) - (k & 1 ? .9f : .1f), y = fr(v*2) - (k & 2 ? .9f : .1f); b = std::max(b, sst(.03f, .02f, std::hypot(x, y))); } return .004f*sst(.002f, .006f, d) + .003f*b; });
    const tex::Curve w = tex::curvature(h, .004f); tex::Scratch q; q.count = 260; q.length = .15f; q.width = .0012f; const tex::Map sc = tex::scratches(n, L, q, seed); const tex::Map brushed = tex::blurAlong(tex::make(n, L, [&](float u, float v) { return hf((int)(u*n), (int)(v*n), seed) - .5f; }), .3f, .05f);
    tex::each(s, [&](float u, float v, int i, Px& p) { const float g = tex::fbm2(u, v, 45, 45, 4, seed + 2), bare = sst(.42f, .52f, w.edge[i] + .55f*g + .7f*sc[i]); p.c = lerp(Vec3(.20f,.34f,.36f)*(1 + .15f*g), Vec3(.60f,.59f,.57f)*(1 + 1.6f*brushed[i]), bare)*(1 - .5f*w.cavity[i]); p.h = h[i] - .0004f*bare; p.r = lerpf(.45f, .32f, bare); p.m = bare; });
    return s;
}
// Eroded ground with silt in the gullies.
static Swatch demoErosion(int n, int seed) {
    const float L = 2; Swatch s = tex::canvas(L, n); const tex::Map h = tex::make(n, L, [&](float u, float v) { return .16f*tex::fbm2(u, v, 4, 4, 6, seed); }); tex::Weather e; e.wash = .8f; e.scale = .004f; const tex::Worn w = tex::erode(h, e, seed);
    tex::each(s, [&](float u, float v, int i, Px& p) { const float g = tex::fbm2(u, v, 150, 150, 3, seed + 1); p.h = w.h[i] + .001f*g; p.c = lerp(Vec3(.45f,.36f,.27f), Vec3(.66f,.57f,.45f), w.silt[i])*(1 - .25f*w.path[i])*(1 + .18f*g); });
    return s;
}
// Cobbles, sand poured between them, then moss that grows only where it is low and shaded.
static Swatch demoCobbles(int n, int seed) {
    const float L = 1.2f; Swatch s = tex::canvas(L, n); tex::Map h = tex::make(n, L, [&](float u, float v) { const tex::Cell c = tex::cells(u, v, 11, 13, L, .75f, seed); return .016f*std::sqrt(sst(0, .035f, c.edge)) + .004f*c.rnd(1) + .0006f*tex::fbm2(u, v, 90, 90, 3, seed + 2); });
    const tex::Map sand = tex::fill(h, tex::quantile(h, .24f), .0015f), sky = tex::occlusion(h, .03f);
    tex::each(s, [&](float u, float v, int i, Px& p) { const tex::Cell c = tex::cells(u, v, 11, 13, L, .75f, seed); const float g = tex::fbm2(u, v, 110, 110, 3, seed + 2), moss = sst(.35f, .6f, 1 - sky[i] + .55f*tex::fbm2(u, v, 5, 5, 3, seed + 4) + .3f*g);
        p.c = lerp(lerp(Vec3(.36f,.36f,.37f), Vec3(.52f,.49f,.45f), c.rnd(2))*(1 + .3f*g), Vec3(.55f,.47f,.36f)*(1 + .4f*g), sand[i]); p.c = lerp(p.c, Vec3(.25f,.32f,.12f)*(1 + .5f*g), moss); p.h = h[i] + .0015f*moss; p.r = lerpf(.7f, .95f, std::max(sand[i], moss)); });
    return s;
}
// Two finished swatches laid over each other: what is left of the old render, longest in the joints.
static Swatch demoOver(int n, int seed) {
    Swatch s = demoBrick(n, seed), top = tex::canvas(s.Lx, n); const tex::Map soft = tex::blur(tex::height(s), .0008f); tex::each(top, [&](float u, float v, int i, Px& p) { const float g = tex::fbm2(u, v, 70, 70, 3, seed + 31); p.h = .006f + .35f*(soft[i] - .006f) + .0005f*g; p.c = Vec3(.74f,.73f,.68f)*(1 + .06f*g); p.r = .5f; });
    tex::over(s, top, tex::make(n, s.Lx, [&](float u, float v) { return .42f + .75f*tex::fbm2(u, v, 4, 4, 6, seed + 30); }), .0008f); return s;
}
static int demoSheet(const std::string& dir, int seed) {
    Sheet sh; sh.cols = 4; sh.tileW = sh.tileH = 512; const int n = 512; const float L = 1;
    auto add = [&](const Image& m, const char* t) { sh.add(m, t); }; double t0 = forge::now(); auto time = [&](const char* what) { const double t = forge::now(); printf("%-12s %.2fs\n", what, t - t0); t0 = forge::now(); };
    add(flipped(litOf(demoBrick(1024, seed), .012f)), "slopeBlur cracks drips curvature"); time("brick"); add(litOf(demoGravel(1024, seed), .012f), "pack scatter"); time("gravel"); add(litOf(demoLeaves(1024, seed), .008f), "spots scatter"); time("leaves"); add(litOf(demoMud(n, seed), .02f), "cells warp"); time("mud");
    add(litOf(demoConcrete(1024, seed), .01f), "cracks blur"); time("concrete"); add(litOf(demoSteel(1024, seed), .006f), "curvature scratches blurAlong"); time("steel");
    add(litOf(demoErosion(1024, seed), .03f), "erode"); time("erosion"); add(litOf(demoCobbles(1024, seed), .02f), "fill occlusion"); time("cobbles"); add(flipped(litOf(demoOver(1024, seed), .012f)), "over"); time("over");
    { Swatch f = tex::finer(.02f, 512, 4, .0004f, [&](Swatch& q) { std::vector<tex::Stroke> k; for (int i = 0; i < 260; ++i) { tex::Stroke o; const float x = hf(i, 1, seed)*.02f, y = hf(i, 2, seed)*.02f, d = 6.28f*hf(i, 3, seed), bend = 90*(hf(i, 4, seed) - .5f); for (int p = 0; p < 24; ++p) { const float t = p*.0004f; o.p.push_back(Vec3(x + std::cos(d + bend*t)*t, y + std::sin(d + bend*t)*t, .00012f)); } k.push_back(o); }
        const tex::Map h = tex::draw(q.Nx, .02f, k); tex::each(q, [&](float, float, int i, Px& p) { p.h = .00006f*std::sqrt(h[i]); p.c = lerp(Vec3(.16f,.17f,.2f), Vec3(.75f,.7f,.62f), sst(0, .1f, h[i])); }); }); TileRecipe r{ "f", .02f, 512, [&](int, int) { return f; } }; TileMaps m; std::string e; bakeTile(r, 512, 1, m, e); add(m.lit, "finer draw"); time("finer"); }
    // Plaster with one yellow stain among its ordinary grey ones, before and after.
    for (int k = 0; k < 2; ++k) {
        Swatch f = tex::canvas(L, n);
        tex::each(f, [&](float u, float v, int, Px& p) {
            const float grey = tex::marks(u, v, 9, 9, seed + 40, .5f, .2f, .7f), g = tex::fbm2(u, v, 60, 60, 3, seed + 41), d = std::hypot(u - .62f, v - .4f);
            p.c = lerp(Vec3(.66f,.63f,.58f)*(1 + .08f*g - .16f*grey), Vec3(.60f,.42f,.20f), sst(.10f, .03f, d + .03f*g)); p.h = .0004f*g; });
        if (k) tex::calm(f);
        add(litOf(f, .01f), k ? "calm after" : "calm before");
    }
    time("calm");
    // The same bricks with tones by chance and dealt out.
    for (int k = 0; k < 2; ++k) {
        const int cols = 14, rows = 42;
        auto whose = [&](float u, float v) { const int r = std::min(rows - 1, (int)(v*rows)); return r*cols + (int)std::floor(u*cols + .5f*(r & 1)) % cols; };
        std::vector<float> tone(rows*cols);
        for (int i = 0; i < rows*cols; ++i) tone[i] = 2*hf(i, 3, seed + 50) - 1;
        if (k) tone = tex::deal(rows*cols, whose, seed);
        Swatch f = tex::canvas(3, n);
        tex::each(f, [&](float u, float v, int, Px& p) {
            const float x = u*cols + .5f*((int)(v*rows) & 1), y = v*rows, d = std::min((.5f - std::fabs(fr(x) - .5f))*3/cols, (.5f - std::fabs(fr(y) - .5f))*3/rows);
            p.c = lerp(Vec3(.60f,.57f,.52f), Vec3(.56f,.34f,.26f)*(1 + .28f*tone[whose(u, v)]), sst(.003f, .009f, d)); p.h = .006f*sst(.002f, .009f, d); });
        add(litOf(f, .01f), k ? "deal" : "tones by chance");
    }
    time("deal");
    // Round slabs with upright edges, finished as usual and with settle().
    for (int k = 0; k < 2; ++k) {
        const std::vector<tex::Spot> at = tex::pack(L, 60, .04f, .12f, 1.2f, seed + 60, .9f);
        const tex::Cover st = tex::scatter(n, L, at, 1, [](float x, float y, const tex::Spot& o) { return std::hypot(x, y) < o.r ? .02f + .01f*o.rnd(1) + .06f*(o.rnd(2) - .5f)*x : tex::none; });
        Swatch f = tex::canvas(L, n);
        tex::each(f, [&](float, float, int i, Px& p) { p.h = st.who[i] < 0 ? 0 : st.h[i]; p.c = st.who[i] < 0 ? Vec3(.35f,.32f,.28f) : Vec3(.62f,.60f,.56f); });
        if (k) tex::settle(f, .03f, 1); else f.finish(.03f);
        TileRecipe r{ "slabs", L, n, [&](int, int) { return f; } }; TileMaps maps; std::string error;
        bakeTile(r, n, 1, maps, error);
        add(maps.lit, k ? "settle" : "finish");
    }
    time("settle");
    const tex::Map a = tex::make(n, L, [&](float u, float v) { return tex::fbm2(u, v, 5, 5, 5, seed); }), b = tex::make(n, L, [&](float u, float v) { return tex::fbm2(u, v, 5, 5, 5, seed + 9); });
    add(greyOf(a), "fbm2"); add(greyOf(tex::make(n, L, [&](float u, float v) { return tex::fbm2(u, v, 60, 5, 3, seed); })), "fbm2 60 by 5 cells"); add(greyOf(tex::make(n, L, [&](float u, float v) { return tex::ridge2(u, v, 6, 6, 3, seed); })), "ridge2");
    const tex::Map m = tex::make(n, L, [&](float u, float v) { return tex::marks(u, v, 8, 8, seed, .6f); }); add(greyOf(m), "marks"); add(greyOf(tex::warp(m, a, b, .12f)), "warp"); add(greyOf(tex::blurAlong(m, .5f, .12f)), "blurAlong");
    add(greyOf(tex::slopeBlur(m, a, .04f, tex::High)), "slopeBlur High"); add(greyOf(tex::slopeBlur(m, a, .04f)), "slopeBlur Average"); add(greyOf(tex::even(a, .12f)), "even"); add(greyOf(tex::make(n, L, [&](float u, float v) { return tex::cells(u, v, 12, 5, L, .8f, seed).edge; })), "cells 12 by 5"); time("maps");
    for (size_t i = 1; i < dir.size(); ++i) if (dir[i] == '\\' || dir[i] == '/') _mkdir(dir.substr(0, i).c_str()); _mkdir(dir.c_str());
    if (!writePng(dir + "\\sheet.png", sh.compose())) { printf("cannot write to %s\n", dir.c_str()); return 1; } printf("%s\\sheet.png\n", dir.c_str()); return 0;
}
