// Boards sawn out of a trunk. Each board has its own place in its own log, so
// the figure on its face is the figure that cut would give: arches where the
// saw ran along the side of the trunk, straight grain with silver rays where
// it ran through the middle, and lines that part around a knot.
#pragma once
#include "organic_tools.h"

namespace materials {
namespace grown {

struct Boards {
    int rows = 10;                  // boards across the tile
    int joints = 2;                 // butt joints along a row
    float gap = .0028f;             // metres between two boards
    float edge = .0025f;            // how far a board's edge is rounded
    float ring = .0036f;            // a year's growth, metres
    float knots = .22f;             // knots on a board, on average
    int checks = 0;                 // long drying cracks on the face of a board
};

// A point on a board: metres from the board's left end and its centre line.
struct OnBoard { int id = 0; float x = 0, y = 0, len = 1, width = .1f; float toEnd = 1, toEdge = 1; };

inline OnBoard boardAt(const Boards& b, float u, float v, float L, int seed) {
    OnBoard o;
    o.width = L/b.rows;
    const float r = v*b.rows;
    const int row = wrapi((int)std::floor(r), b.rows);
    o.y = (fr(r) - .5f)*o.width;
    // Joints step along from row to row, so no two neighbours line up.
    const float shift = (fr(row*.618f) + .10f*rnd(row, 3, seed))/b.joints;
    float x = fr(u + shift), start = 0;
    int k = 0;
    for (; k < b.joints; ++k) {
        const float end = k + 1 == b.joints ? 1.f : (k + 1 + .5f*(rnd(row, k + 11, seed) - .5f))/b.joints;
        if (x < end) { o.x = (x - start)*L; o.len = (end - start)*L; break; }
        start = end;
    }
    o.id = row*16 + k;
    o.toEnd = std::min(o.x, o.len - o.x);
    o.toEdge = o.width*.5f - std::fabs(o.y);
    return o;
}

struct Grain {
    float late = 0;                 // 0 spring wood .. 1 the dark end of the year
    float early = 0;                // the porous band at the start of a year
    float pore = 0, ray = 0, fleck = 0, fibre = 0, streak = 0;
    float knot = 0, knotRim = 0, halo = 0;
    float crack = 0;                // drying checks at the ends and in the knots
};

inline Grain grainAt(const Boards& b, const OnBoard& o, int seed) {
    Grain g;
    const int id = o.id, s = seed*31 + id*7;
    auto R = [&](int k, float lo, float hi) { return rndIn(id, k, seed + 400, lo, hi); };

    // Knots first: they push the grain aside. Lines of the flow round a
    // cylinder are what growth rings do around a branch.
    float y = o.y;
    const float count = b.knots*o.len/.8f;
    for (int k = 0; k < 2; ++k) {
        if (R(20 + k, 0, 1) > count*(k ? .45f : 1.f)) continue;
        const float kx = R(22 + k, .12f, .88f)*o.len, ky = R(24 + k, -.34f, .34f)*o.width;
        const float a = R(26 + k, .0045f, .0135f), stretch = R(28 + k, 1.25f, 1.7f);
        const float dx = (o.x - kx)/stretch, dy = o.y - ky;
        const float wob = 1 + .13f*gn(std::atan2(dy, dx)*1.3f, (float)k, 0, 0, s + 5);
        const float d = std::sqrt(dx*dx + dy*dy)/(a*wob);
        const float reach = 1.9f;                    // the swelling is wider than the branch
        const float q = sq(reach)/std::max(d*d, sq(reach)*.55f);
        y -= dy*q*std::exp(-d*.10f)*.92f;
        g.halo = std::max(g.halo, std::exp(-sq(std::max(0.f, d - 1)/1.3f)));
        if (d < 1.12f) {
            g.knot = std::max(g.knot, sst(1.10f, .98f, d));
            g.late = .5f + .5f*std::sin(d*17.f + 1.5f*gn(dx*160, dy*160, 0, 0, s + 6));
            g.knotRim = std::max(g.knotRim, sst(.72f, .95f, d));
            const float ang = std::atan2(dy, dx) + .3f*gn(d*3, 0, 0, 0, s + 8);
            const float split = std::fabs(std::sin(ang*1.5f + R(30 + k, 0, 6)));
            g.crack = std::max(g.crack, sst(.10f/(d*2 + .3f), .02f, split)*sst(.95f, .55f, d));
        }
    }

    // Where this board lay in its log: the pith below the face and to a side,
    // the saw a little off the axis of the trunk.
    const bool quarter = R(1, 0, 1) < .30f;
    const float side = R(2, 0, 1) < .5f ? -1.f : 1.f;
    const float y0 = quarter ? side*R(3, .11f, .20f) : side*R(3, .0f, .055f);
    const float z0 = quarter ? R(4, .004f, .03f) : R(4, .022f, .085f);
    const float tilt = (R(5, 0, 1) < .5f ? -1.f : 1.f)*R(6, .012f, .040f);
    const float x = o.x - o.len*R(7, .2f, .8f);
    const float bow = .007f*gn(o.x*1.7f, .5f, 0, 0, s + 11) + .0025f*gn(o.x*5.1f, .5f, 0, 0, s + 12);
    const float py = y - y0 + bow, pz = z0 + tilt*x + .008f*gn(o.x*1.3f, 7.5f, 0, 0, s + 13);
    float r = std::sqrt(py*py + pz*pz);
    r *= 1 + .05f*gn(std::atan2(pz, py)*2.2f, o.x*.9f, 0, 0, s + 14);
    r += .0011f*gn(o.x*9, y*38, 0, 0, s + 15);
    // Good years and lean years: the width of a ring drifts from ring to ring.
    const float width = b.ring*R(8, .75f, 1.35f);
    const float t = r/width + 1.5f*gn(r/width*.23f, .5f, 0, 0, s + 16);
    const float f = t - std::floor(t), year = rnd((int)std::floor(t), id, seed + 90);
    if (g.knot < .5f) g.late = sst(.12f, .95f, f)*sst(1.f, .955f, f)*(.65f + .5f*year);
    g.early = std::max(sst(.38f, .10f, f), sst(.93f, .99f, f));

    // Vessels cut lengthwise read as short dark dashes, thick in spring wood.
    const float dash = gn(o.x/.018f, y/.00085f, 0, 0, s + 17) + .5f*gn(o.x/.009f, y/.0017f, 0, 0, s + 18);
    g.pore = sst(.28f, .75f, dash)*(.22f + .78f*g.early);
    // Rays: hair lines on a flat cut, silver ribbons on a radial one.
    const float radial = std::fabs(py)/std::max(r, 1e-4f);
    g.ray = sst(.52f, .80f, gn(o.x/.016f, y/.0008f, 0, 0, s + 19))*(1 - sst(.75f, .95f, radial));
    const float ribbon = gn(o.x/.0085f + 1.4f*gn(o.x*30, y*45, 0, 0, s + 20), y/.024f + o.x*16.f, 0, 0, s + 21);
    g.fleck = sst(.30f, .52f, ribbon)*sst(.93f, .985f, radial)*(.6f + .4f*gn(o.x*20, y*20, 0, 0, s + 22));
    g.fibre = fb(o.x/.11f, y/.0034f, 0, 0, 3, s + 23);
    g.streak = fb(o.x/.55f, y/.021f, 0, 0, 2, s + 24);

    // Ends dry first and split along the grain.
    for (int e = 0; e < 2; ++e) for (int k = 0; k < 2; ++k) {
        if (R(40 + e*2 + k, 0, 1) > .45f) continue;
        const float reach = R(44 + e*2 + k, .02f, .11f), from = e ? o.len - o.x : o.x;
        if (from > reach) continue;
        const float yc = R(48 + e*2 + k, -.4f, .4f)*o.width + .003f*gn(from*45, (float)k, 0, 0, s + 26 + e);
        const float half = .0010f*(1 - from/reach) + .0002f;
        g.crack = std::max(g.crack, sst(half + .0009f, half*.4f, std::fabs(y - yc))*sst(reach, reach*.7f, from));
    }
    // And along the face, once the sun has been at it.
    for (int k = 0; k < b.checks; ++k) {
        if (R(60 + k, 0, 1) > .62f) continue;
        const float reach = R(64 + k, .035f, .19f), cx = R(68 + k, .1f, .9f)*o.len, d = std::fabs(o.x - cx)/reach;
        if (d >= 1) continue;
        const float yc = R(72 + k, -.42f, .42f)*o.width + .0035f*gn(o.x*21, k*3.f, 0, 0, s + 28);
        const float half = R(76 + k, .0004f, .0013f)*std::sqrt(1 - d)*(1 + .4f*gn(o.x*70, k*5.f, 0, 0, s + 29));
        g.crack = std::max(g.crack, sst(half + .0007f, half*.4f, std::fabs(y - yc))*sst(1.f, .8f, d));
    }
    return g;
}

inline void oak(float u, float v, int seed, Pixel& p, float L) {
    static const Boards kind;
    const OnBoard o = boardAt(kind, u, v, L, seed);
    const Grain g = grainAt(kind, o, seed);
    const int id = o.id;
    const float tone = 1 + rndIn(id, 60, seed, -.075f, .075f), warm = rndIn(id, 61, seed, -1, 1);

    Vec3 light = Vec3(.575f,.510f,.440f), dark = Vec3(.455f,.388f,.325f);
    Vec3 c = mix(light, dark, saturate(.85f*g.late + .10f));
    c = c*(1 + .055f*g.fibre + .075f*g.streak - .24f*g.pore - .10f*g.ray + .13f*g.fleck);
    c = mix(c, mix(Vec3(.40f,.31f,.24f), Vec3(.27f,.20f,.155f), g.late), g.knot);
    c = mix(c, Vec3(.20f,.15f,.12f), g.knotRim*.65f);
    c = c*(1 - .16f*g.halo*(1 - g.knot));
    c = mulv(c, Vec3(1 + .012f*warm, 1, 1 - .026f*warm))*tone;

    const float edge = std::min(o.toEdge, o.toEnd), half = kind.gap*.5f;
    const float gap = sst(half + .0006f, half - .0006f, edge), round = sst(half + kind.edge, half, edge);
    const float grime = sst(.012f, .001f, edge)*(.6f + .4f*g.fibre);
    c = c*(1 - .13f*grime)*(1 - .62f*g.crack);
    c = mix(c, Vec3(.10f,.085f,.075f), gap*.92f);
    p.c = c;
    p.h = rndIn(id, 62, seed, -.0005f, .0005f) + o.y*rndIn(id, 63, seed, -.008f, .008f)
        + .00013f*g.late - .00020f*g.pore + .00006f*g.fibre - .0010f*g.crack + .0004f*g.knot
        - .0012f*round*round - .0045f*gap;
    p.r = .56f - .05f*g.late + .13f*g.pore + .05f*g.streak - .10f*g.fleck + .06f*g.knot + .10f*grime + .20f*std::max(g.crack, gap);
}

// The gap between boards, the round of their edges and the dirt beside it.
struct Seam { float gap = 0, round = 0, grime = 0; };
inline Seam seamAt(const Boards& b, const OnBoard& o, float reach, float rag) {
    const float edge = std::min(o.toEdge, o.toEnd), half = b.gap*.5f;
    return { sst(half + .0006f, half - .0006f, edge), sst(half + b.edge, half, edge), sst(reach, .001f, edge)*(.6f + .4f*rag) };
}

// Nails hold a board near each end, two by two. Distance to the nearest one,
// metres, and where it lies from here.
struct Nail { float d = 1, dx = 0, dy = 0; int id = 0; };
inline Nail nailAt(const OnBoard& o, int seed) {
    Nail n;
    for (int e = 0; e < 2; ++e) for (int k = 0; k < 2; ++k) {
        const int id = o.id*4 + e*2 + k;
        const float nx = (e ? o.len - .032f : .032f) + rndIn(id, 1, seed + 500, -.006f, .006f);
        const float ny = (k ? .30f : -.30f)*o.width + rndIn(id, 2, seed + 500, -.005f, .005f);
        const float dx = o.x - nx, dy = o.y - ny, d = std::sqrt(dx*dx + dy*dy);
        if (d < n.d) n = { d, dx, dy, id };
    }
    return n;
}

// Boards left outside: the sun turns them silver and rain washes the soft
// spring wood out from between the hard rings. Boardwalks, fences, roof tanks.
struct Grey { Vec3 c; float h, r; Grain g; Seam m; OnBoard o; Nail n; };
inline Grey greyWood(const Boards& kind, float u, float v, int seed, float L) {
    Grey w;
    w.o = boardAt(kind, u, v, L, seed);
    w.g = grainAt(kind, w.o, seed);
    const OnBoard& o = w.o; const Grain& g = w.g;
    const int id = o.id;
    w.m = seamAt(kind, o, .016f, g.fibre);
    w.n = nailAt(o, seed);
    const float tone = 1 + rndIn(id, 60, seed, -.085f, .085f), brown = rndIn(id, 61, seed, .05f, .42f);
    const float patch = fbUV(u, v, 7, 9, 3, seed + 70);
    const float washed = saturate(.70f*g.early + .18f - .30f*g.fibre);       // how much is gone here
    Vec3 c = mix(Vec3(.565f,.548f,.520f), Vec3(.470f,.445f,.412f), saturate(.55f*g.late + .55f*washed*washed));
    c = mix(c, mulv(c, Vec3(1.03f,.955f,.855f)), saturate(brown + .35f*patch));
    c = c*(1 + .10f*g.fibre + .08f*g.streak + .06f*patch - .22f*g.pore)*tone;
    c = mix(c, Vec3(.36f,.315f,.27f), .75f*g.knot); c = mix(c, Vec3(.25f,.21f,.18f), .5f*g.knotRim);
    c = c*(1 - .66f*g.crack)*(1 - .20f*w.m.grime);
    // Iron bleeds black into wet wood and runs along the grain.
    const float bleed = std::exp(-std::fabs(w.n.dx)/.026f - std::fabs(w.n.dy + .001f*g.fibre)/.0042f);
    c = c*(1 - .50f*bleed);
    float h = rndIn(id, 62, seed, -.0010f, .0010f) + o.y*rndIn(id, 63, seed, -.014f, .014f)
            - .00070f*washed + .00016f*g.late - .00025f*g.pore + .00016f*g.fibre - .0016f*g.crack + .0008f*g.knot
            - .0020f*w.m.round*w.m.round - .0060f*w.m.gap;
    float r = .82f + .05f*g.fibre - .05f*g.late + .08f*g.crack;
    const float head = sst(.0046f, .0038f, w.n.d);
    if (head > 0) {
        const float pit = gn(w.n.dx*1400, w.n.dy*1400, 0, 0, seed + w.n.id);
        c = mix(c, Vec3(.345f,.285f,.245f)*(1 + .25f*pit), head); h += head*(.00025f + .00006f*pit); r = lerpf(r, .68f, head);
    }
    h -= .0006f*sst(.0072f, .0046f, w.n.d)*(1 - head);
    c = mix(c, Vec3(.105f,.095f,.085f), w.m.gap*.92f);
    w.c = c; w.h = h; w.r = r;
    return w;
}
inline Boards deckBoards() { Boards b; b.rows = 11; b.joints = 1; b.gap = .0055f; b.edge = .0040f; b.ring = .0042f; b.knots = .34f; b.checks = 4; return b; }

inline void greyBoards(float u, float v, int seed, Pixel& p, float L) {
    const Grey w = greyWood(deckBoards(), u, v, seed, L);
    p.c = w.c; p.h = w.h; p.r = w.r;
}

// Painted long ago: the film cracks along the grain, lifts at the cracks, and
// comes away first over hard rings, knots, nails and board ends. Under the last
// coat an older one shows round every bare place.
inline void paintedBoards(float u, float v, int seed, Pixel& p, float L) {
    Boards kind; kind.rows = 14; kind.joints = 1; kind.gap = .0030f; kind.edge = .0030f; kind.ring = .0040f; kind.knots = .30f; kind.checks = 3;
    const Grey w = greyWood(kind, u, v, seed, L);
    const Grain& g = w.g; const OnBoard& o = w.o;
    const float x = o.x, y = o.y; const int s = seed*17 + o.id*5;
    const float broad = fbUV(u, v, 5, 6, 3, seed + 80), tongue = fb(x/.120f, y/.0140f, 0, 0, 3, s + 81), chip = fb(x/.026f, y/.0085f, 0, 0, 2, s + 82);
    float hold = .34f + rndIn(o.id, 64, seed, -.14f, .14f) - .55f*broad + .42f*tongue + .17f*chip - .16f*g.late - .55f*g.crack - .35f*g.knot;
    hold -= .40f*sst(.018f, .002f, std::min(o.toEdge*1.6f, o.toEnd*.7f)) + .30f*sst(.013f, .003f, w.n.d);
    const float film = sst(-.012f, .012f, hold), old = sst(-.110f, -.085f, hold + .05f*chip);
    // Cracks in what still holds: long ones with the grain, short ones between.
    const float line = std::fabs(gn(x/.055f, y/.0042f, 0, 0, s + 83) + .25f*g.fibre), cross = std::fabs(gn(x/.0065f, y/.0085f, 0, 0, s + 84));
    const float tired = sst(.42f, .02f, hold);
    const float craze = std::max(sst(.055f, .012f, line), .6f*sst(.045f, .010f, cross)*sst(.30f, .10f, line))*(.06f + .94f*tired*tired);
    const float lift = sst(.10f, .012f, hold)*film;                       // the lip along a loss stands off the wood
    const float dirt = fbUV(u, v, 9, 11, 3, seed + 85), brush = gn(x/.16f, y/.0016f, 0, 0, s + 86);

    const Vec3 coat = Vec3(.690f,.680f,.645f)*(1 + .035f*brush + .055f*dirt + rndIn(o.id, 65, seed, -.025f, .025f));
    const Vec3 under = Vec3(.505f,.535f,.485f)*(1 + .06f*chip);
    Vec3 c = mix(w.c, under, old*.92f); c = mix(c, coat*(1 - .42f*craze)*(1 - .16f*w.m.grime), film);
    c = c*(1 - .22f*sst(-.055f, -.005f, hold)*(1 - film));                 // the shade under the lip
    p.c = mix(c, Vec3(.13f,.12f,.105f), w.m.gap*.9f);
    // Paint fills the grain, so the relief of the wood shows through it weakly.
    const float smooth = rndIn(o.id, 62, seed, -.0010f, .0010f) + o.y*rndIn(o.id, 63, seed, -.014f, .014f) - .0020f*w.m.round*w.m.round - .0060f*w.m.gap;
    p.h = lerpf(w.h + .00012f*old, lerpf(w.h, smooth, .72f) + .00036f + .00030f*lift - .00030f*craze + .000035f*brush, film);
    p.r = lerpf(lerpf(w.r, .80f, old), .56f + .10f*craze + .05f*dirt, film);
}

// Dark boards under varnish: the inside of a bar, a front door, a counter. The
// varnish fills the pores, so the figure lies under a nearly flat gloss that
// hands and elbows have dulled.
inline void varnished(float u, float v, int seed, Pixel& p, float L) {
    Boards kind; kind.rows = 8; kind.joints = 1; kind.gap = .0009f; kind.edge = .0011f; kind.ring = .0062f; kind.knots = .02f;
    const OnBoard o = boardAt(kind, u, v, L, seed);
    const Grain g = grainAt(kind, o, seed);
    const Seam m = seamAt(kind, o, .006f, g.fibre);
    const int id = o.id, s = seed*19 + id*3;
    const float ink = fb(o.x/.70f, (o.y + .004f*g.streak)/.0125f, 0, 0, 3, s + 90);      // the smoky veins of walnut
    const float curl = gn(o.x/.032f + 1.2f*g.streak, o.y/.11f, 0, 0, s + 91)*rndIn(id, 66, seed, 0.f, 1.f);
    Vec3 c = mix(Vec3(.430f,.300f,.215f), Vec3(.275f,.180f,.128f), saturate(.60f*g.late + .20f + .42f*ink));
    c = c*(1 + rndIn(id, 60, seed, -.085f, .085f) + .09f*g.fibre + .07f*g.streak + .06f*curl - .30f*g.pore);
    c = mix(c, Vec3(.16f,.105f,.08f), .8f*std::max(g.knot*.7f, g.knotRim));
    const float worn = fbUV(u, v, 4, 5, 4, seed + 92), smear = fbUV(u, v, 13, 21, 3, seed + 93);
    p.c = mix(c*(1 - .12f*m.grime), Vec3(.085f,.06f,.05f), m.gap*.8f);
    p.h = .000018f*g.fibre - .00005f*g.pore + .00012f*fbUV(u, v, 12, 19, 2, seed + 94) + rndIn(id, 62, seed, -.00015f, .00015f)
        - .0006f*m.round*m.round - .0011f*m.gap;
    p.r = clampf(.27f + .09f*sst(-.1f, .6f, worn) + .05f*smear + .10f*g.pore + .20f*m.gap, .16f, .9f);
}

} // namespace grown
} // namespace materials
