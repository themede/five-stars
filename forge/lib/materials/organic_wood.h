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

} // namespace grown
} // namespace materials
