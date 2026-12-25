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
    int joists = 0;                 // beams under the tile: joints and nails lie on them. 0 = a glued floor
    float gap = .0026f;             // metres between two rows of boards
    float butt = .0012f;            // metres between two boards of a row: ends are pushed tight
    float edge = .0025f;            // how far a board's edge is rounded
    float ring = .0036f;            // a year's growth, metres
    float knots = .22f;             // knots on a board, on average
    float knotLo = .0045f, knotHi = .0135f;     // their radius, metres
    int checks = 0;                 // long drying cracks on the face of a board
};

// The boards of one tile, laid once per bake. Tone, warmth and wear run evenly
// from -1 to 1 over all of them and are dealt out so that dark boards never
// gather: a heap of them is what the eye finds again in the next repeat.
struct Piece { int id = 0; float start = 0, len = 1; float tone = 0, warm = 0, wear = 0; };
struct Stack {
    Boards kind; float L = 1; int seed = 0;
    float tones = 1;                                // how far boards differ, 1 = as designed
    float bare = .5f;                               // how much of the paint has gone, 0..1
    std::vector<Piece> all;                         // rows after rows, `joints` in each
    const Piece* row(int r) const { return &all[(size_t)r*kind.joints]; }
};

inline void balance(Stack& st, float Piece::*what, int salt) {
    const int n = (int)st.all.size(), fine = 64, cells = 8, span = fine/cells;
    // How much of every piece lies in each square of an 8 by 8 grid, and of the same grid moved by half.
    std::vector<float> w((size_t)n*cells*cells*2, 0.f), sum((size_t)cells*cells*2, 0.f);
    for (int y = 0; y < fine; ++y) for (int x = 0; x < fine; ++x) {
        const int r = y*st.kind.rows/fine; const float at = (x + .5f)/fine*st.L; int own = 0;
        for (int k = 0; k < st.kind.joints; ++k) { const Piece& q = st.row(r)[k]; if (fr((at - q.start)/st.L)*st.L < q.len) own = r*st.kind.joints + k; }
        w[((size_t)(y/span)*cells + x/span)*n + own] += 1;
        w[((size_t)cells*cells + (size_t)(((y + span/2) % fine)/span)*cells + ((x + span/2) % fine)/span)*n + own] += 1;
    }
    under::Rng rng(st.seed, 300 + salt);
    for (int i = 0; i < n; ++i) st.all[(size_t)i].*what = (i + .5f)/n*2 - 1;
    for (int i = n - 1; i > 0; --i) std::swap(st.all[(size_t)i].*what, st.all[(size_t)(rng()*(i + .999f))].*what);
    for (size_t c = 0; c < sum.size(); ++c) for (int i = 0; i < n; ++i) sum[c] += w[c*n + i]*(st.all[(size_t)i].*what);
    for (int pass = 0; pass < 40*n; ++pass) {
        const int a = (int)(rng()*(n - .001f)), b = (int)(rng()*(n - .001f));
        const float d = st.all[(size_t)b].*what - st.all[(size_t)a].*what;
        float gain = 0;
        for (size_t c = 0; c < sum.size(); ++c) { const float m = (w[c*n + a] - w[c*n + b])*d; gain += m*(2*sum[c] + m); }
        if (gain >= 0) continue;
        for (size_t c = 0; c < sum.size(); ++c) sum[c] += (w[c*n + a] - w[c*n + b])*d;
        std::swap(st.all[(size_t)a].*what, st.all[(size_t)b].*what);
    }
}

inline Stack stackOf(const Boards& b, float L, int seed) {
    Stack st; st.kind = b; st.L = L; st.seed = seed;
    under::Rng rng(seed, 299);
    std::vector<int> cut, before;                   // the beams this row is cut on, and the row below it
    for (int r = 0; r < b.rows; ++r) {
        const float shift = fr(r*.618f) + .10f*rnd(r, 3, seed);     // joints step along from row to row
        cut.clear();
        for (int k = 0; k < b.joints; ++k) {
            Piece q; q.id = r*16 + k;
            q.start = fr((shift + k + (k ? .5f*(rnd(r, k + 10, seed) - .5f) : 0.f))/b.joints)*L;
            if (b.joists) {                         // no two neighbours are cut on the same beam
                int j = (int)(q.start/L*b.joists);
                for (int t = 0; t < b.joists; ++t, j = (j + 1) % b.joists) {
                    bool taken = false;
                    for (int o : cut) taken |= o == j || (b.joints*2 < b.joists && (o + 1) % b.joists == j);
                    for (int o : before) taken |= o == j;
                    if (!taken) break;
                }
                cut.push_back(j); q.start = (j + .5f)*L/b.joists;       // never on the seam of the tile
            }
            st.all.push_back(q);
        }
        Piece* row = &st.all[(size_t)r*b.joints];
        std::sort(row, row + b.joints, [](const Piece& x, const Piece& y) { return x.start < y.start; });
        for (int k = 0; k < b.joints; ++k) {
            const float next = k + 1 < b.joints ? row[k + 1].start : row[0].start + L;
            row[k].len = next - row[k].start; row[k].id = r*16 + k;
        }
        before = cut;
    }
    balance(st, &Piece::tone, 1); balance(st, &Piece::warm, 2); balance(st, &Piece::wear, 3);
    return st;
}

// A point on a board: metres from the board's left end and its centre line.
struct OnBoard { int id = 0; float x = 0, y = 0, len = 1, width = .1f; float toEnd = 1, toEdge = 1; Piece of; };

inline OnBoard boardAt(const Stack& st, float u, float v) {
    OnBoard o;
    const Boards& b = st.kind;
    o.width = st.L/b.rows;
    const float r = v*b.rows;
    const Piece* row = st.row(wrapi((int)std::floor(r), b.rows));
    o.y = (fr(r) - .5f)*o.width;
    for (int k = 0; k < b.joints; ++k) {
        const float x = fr(u - row[k].start/st.L)*st.L;
        if (x < row[k].len || k + 1 == b.joints) { o.of = row[k]; o.x = std::min(x, row[k].len); break; }
    }
    o.len = o.of.len; o.id = o.of.id;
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
        const float a = R(26 + k, b.knotLo, b.knotHi), stretch = R(28 + k, 1.25f, 1.7f);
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
        const float half = .0006f*(1 - from/reach) + .0001f;
        g.crack = std::max(g.crack, .8f*sst(half + .0009f, half*.4f, std::fabs(y - yc))*sst(reach, reach*.7f, from));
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

// The gap between boards, the round of their edges and the dirt beside it.
struct Seam { float gap = 0, round = 0, grime = 0; };
inline Seam seamAt(const Boards& b, const OnBoard& o, float reach, float rag) {
    const float in = std::min(o.toEdge - b.gap*.5f, o.toEnd - b.butt*.5f);      // metres into the board
    return { sst(.0006f, -.0006f, in), sst(b.edge, 0.f, in), sst(reach, 0.f, in)*(.6f + .4f*rag) };
}

inline Boards floorBoards() { Boards b; b.knots = .30f; b.knotLo = .0030f; b.knotHi = .0068f; return b; }
inline void oak(const Stack& st, float u, float v, Pixel& p) {
    const Boards& kind = st.kind; const int seed = st.seed;
    const OnBoard o = boardAt(st, u, v);
    const Grain g = grainAt(kind, o, seed);
    const int id = o.id;
    const float tone = 1 + .062f*st.tones*o.of.tone, warm = st.tones*o.of.warm;

    Vec3 light = Vec3(.575f,.510f,.440f), dark = Vec3(.455f,.388f,.325f);
    Vec3 c = mix(light, dark, saturate(.85f*g.late + .10f));
    c = c*(1 + .055f*g.fibre + .075f*g.streak - .24f*g.pore - .10f*g.ray + .13f*g.fleck);
    c = mix(c, mix(Vec3(.40f,.31f,.24f), Vec3(.27f,.20f,.155f), g.late), g.knot);
    c = mix(c, Vec3(.20f,.15f,.12f), g.knotRim*.65f);
    c = c*(1 - .16f*g.halo*(1 - g.knot));
    c = mulv(c, Vec3(1 + .012f*warm, 1, 1 - .026f*warm))*tone;

    const Seam m = seamAt(kind, o, .012f, g.fibre);
    const float gap = m.gap, round = m.round, grime = m.grime;
    c = c*(1 - .13f*grime)*(1 - .62f*g.crack);
    c = mix(c, Vec3(.10f,.085f,.075f), gap*.92f);
    p.c = c;
    p.h = rndIn(id, 62, seed, -.0005f, .0005f) + o.y*rndIn(id, 63, seed, -.008f, .008f)
        + .00013f*g.late - .00020f*g.pore + .00006f*g.fibre - .0010f*g.crack + .0004f*g.knot
        - .0012f*round*round - .0045f*gap;
    p.r = .56f - .05f*g.late + .13f*g.pore + .05f*g.streak - .10f*g.fleck + .06f*g.knot + .10f*grime + .20f*std::max(g.crack, gap);
}

// Two nails hold a board on every beam it crosses; where it ends on one, they
// stand back from the end. The nearest: metres to it, and where it lies.
struct Nail { float d = 1, dx = 0, dy = 0; int id = 0; };
inline Nail nailAt(const Stack& st, const OnBoard& o) {
    Nail n;
    const float beam = st.L/st.kind.joists;
    const int at = (int)std::lround(o.x/beam), last = (int)std::lround(o.len/beam);     // boards start on a beam
    for (int k = 0; k < 2; ++k) {
        const int id = o.id*64 + at*2 + k;
        const float nx = at*beam + (at == 0 ? .024f : at == last ? -.024f : 0.f) + rndIn(id, 1, st.seed + 500, -.006f, .006f);
        const float ny = (k ? .30f : -.30f)*o.width + rndIn(id, 2, st.seed + 500, -.005f, .005f);
        const float dx = o.x - nx, dy = o.y - ny, d = std::sqrt(dx*dx + dy*dy);
        if (d < n.d) n = { d, dx, dy, id };
    }
    return n;
}

// Boards left outside: the sun turns them silver and rain washes the soft
// spring wood out from between the hard rings. Boardwalks, fences, roof tanks.
struct Grey { Vec3 c; float h, r; Grain g; Seam m; OnBoard o; Nail n; };
inline Grey greyWood(const Stack& st, float u, float v) {
    Grey w;
    const Boards& kind = st.kind; const int seed = st.seed;
    w.o = boardAt(st, u, v);
    w.g = grainAt(kind, w.o, seed);
    const OnBoard& o = w.o; const Grain& g = w.g;
    const int id = o.id;
    w.m = seamAt(kind, o, .016f, g.fibre);
    w.n = nailAt(st, o);
    const float tone = 1 + .062f*st.tones*o.of.tone, brown = .235f + .185f*st.tones*o.of.warm;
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
inline Boards deckBoards() {
    Boards b; b.rows = 16; b.joints = 1; b.joists = 6; b.gap = .0055f; b.butt = .0022f; b.edge = .0040f; b.ring = .0042f; b.knots = .5f; b.knotLo = .0045f; b.knotHi = .0095f; b.checks = 4; return b;
}
inline void greyBoards(const Stack& st, float u, float v, Pixel& p) {
    const Grey w = greyWood(st, u, v);
    p.c = w.c; p.h = w.h; p.r = w.r;
}

// Painted long ago: the film cracks along the grain, lifts at the cracks, and
// comes away first over hard rings, knots, nails and board ends. Under the last
// coat an older one shows round every bare place.
inline Boards sidingBoards() {
    Boards b; b.rows = 20; b.joints = 1; b.joists = 6; b.gap = .0030f; b.butt = .0010f; b.edge = .0030f; b.ring = .0040f; b.knots = .4f; b.knotLo = .0045f; b.knotHi = .0085f; b.checks = 3; return b;
}
inline void paintedBoards(const Stack& st, float u, float v, Pixel& p) {
    const int seed = st.seed;
    const Grey w = greyWood(st, u, v);
    const Grain& g = w.g; const OnBoard& o = w.o;
    const float x = o.x, y = o.y; const int s = seed*17 + o.id*5;
    const float broad = fbUV(u, v, 5, 6, 3, seed + 80), tongue = fb(x/.120f, y/.0140f, 0, 0, 3, s + 81), chip = fb(x/.026f, y/.0085f, 0, 0, 2, s + 82);
    float hold = .33f + .9f*(.5f - st.bare) - .11f*o.of.wear - .13f*broad + .42f*tongue + .17f*chip - .16f*g.late - .55f*g.crack - .35f*g.knot;
    hold -= .40f*sst(.018f, .002f, std::min(o.toEdge*1.6f, o.toEnd*.7f)) + .30f*sst(.013f, .003f, w.n.d);
    const float film = sst(-.012f, .012f, hold), old = sst(-.110f, -.085f, hold + .05f*chip);
    // Cracks in what still holds: long ones with the grain, short ones between.
    const float line = std::fabs(gn(x/.055f, y/.0042f, 0, 0, s + 83) + .25f*g.fibre), cross = std::fabs(gn(x/.0065f, y/.0085f, 0, 0, s + 84));
    const float tired = sst(.42f, .02f, hold);
    const float craze = std::max(sst(.055f, .012f, line), .6f*sst(.045f, .010f, cross)*sst(.30f, .10f, line))*(.06f + .94f*tired*tired);
    const float lift = sst(.10f, .012f, hold)*film;                       // the lip along a loss stands off the wood
    const float dirt = fbUV(u, v, 9, 11, 3, seed + 85), brush = gn(x/.16f, y/.0016f, 0, 0, s + 86);

    const Vec3 coat = Vec3(.690f,.680f,.645f)*(1 + .035f*brush + .055f*dirt - .025f*o.of.warm);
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
inline Boards counterBoards() { Boards b; b.rows = 8; b.joints = 1; b.gap = b.butt = .0009f; b.edge = .0011f; b.ring = .0062f; b.knots = .02f; return b; }
inline void varnished(const Stack& st, float u, float v, Pixel& p) {
    const Boards& kind = st.kind; const int seed = st.seed;
    const OnBoard o = boardAt(st, u, v);
    const Grain g = grainAt(kind, o, seed);
    const Seam m = seamAt(kind, o, .006f, g.fibre);
    const int id = o.id, s = seed*19 + id*3;
    const float ink = fb(o.x/.70f, (o.y + .004f*g.streak)/.0125f, 0, 0, 3, s + 90);      // the smoky veins of walnut
    const float curl = gn(o.x/.032f + 1.2f*g.streak, o.y/.11f, 0, 0, s + 91)*rndIn(id, 66, seed, 0.f, 1.f);
    Vec3 c = mix(Vec3(.430f,.300f,.215f), Vec3(.275f,.180f,.128f), saturate(.60f*g.late + .20f + .42f*ink));
    c = c*(1 + .06f*st.tones*o.of.tone + .09f*g.fibre + .07f*g.streak + .06f*curl - .30f*g.pore);
    c = mix(c, Vec3(.16f,.105f,.08f), .8f*std::max(g.knot*.7f, g.knotRim));
    const float worn = fbUV(u, v, 4, 5, 4, seed + 92), smear = fbUV(u, v, 13, 21, 3, seed + 93);
    p.c = mix(c*(1 - .12f*m.grime), Vec3(.085f,.06f,.05f), m.gap*.8f);
    p.h = .000018f*g.fibre - .00005f*g.pore + .00012f*fbUV(u, v, 12, 19, 2, seed + 94) + rndIn(id, 62, seed, -.00015f, .00015f)
        - .0006f*m.round*m.round - .0011f*m.gap;
    p.r = clampf(.27f + .09f*sst(-.1f, .6f, worn) + .05f*smear + .10f*g.pore + .20f*m.gap, .16f, .9f);
}

// Sheets of plywood round a building site or over a window. The face is peeled
// off the log like paper off a roll, so the knife runs along the years and in
// and out of them: broad flames, islands and shores instead of straight grain.
inline void plywood(float u, float v, int seed, Pixel& p, float L) {
    u = fr(u + .23f); v = fr(v + .37f);                                    // no joint on the seam of the tile
    const float wide = L*.5f;                                              // two sheets of 4 by 8 feet, upright
    const int sheet = u < .5f ? 0 : 1, s = seed*37 + sheet*101;
    const float x = fr(u*2)*wide, y = v*L, toSide = std::min(x, wide - x), toEnd = std::min(y, L - y);
    // Knots and the plugs glued in where they fell out: boats laid along the grain.
    float push = 0, knot = 0, halo = 0, plug = 0, seam = 0; int boat = 0;
    for (int k = 0; k < 9; ++k) {
        const float kx = (.10f + .80f*spreadU(k, s + 1))*wide, ky = (.06f + .88f*spreadV(k, s + 1))*L;
        const float dx = x - kx, dy = y - ky;
        if (k < 4) {
            const float X = std::fabs(dx)/.021f, Y = std::fabs(dy)/.052f, d = X + Y*Y;     // pointed at both ends
            if (d < 1.06f) { plug = std::max(plug, sst(1.f, .98f, d)); seam = std::max(seam, sst(.045f, .010f, std::fabs(d - 1))); boat = k + 1; }
            continue;
        }
        const float a = rndIn(k, 3, s, .0045f, .0085f), d = std::sqrt(dx*dx + sq(dy/1.7f))/a;
        push += 1.6f*std::exp(-sq(d/3.4f)); knot = std::max(knot, sst(1.1f, .85f, d)); halo = std::max(halo, std::exp(-sq(std::max(0.f, d - 1)/1.6f)));
    }
    // A plug is cut from another sheet and shows other years.
    const float px = plug > .5f ? x + 3.1f*boat : x, py = plug > .5f ? y + 1.7f*boat : y;
    const float t = 5.6f*fb(px/.36f, py/1.55f, 0, 0, 2, s + 2) + 1.3f*fb(px/.085f, py/.62f, 0, 0, 2, s + 3) + .10f*fb(px/.012f, py/.10f, 0, 0, 2, s + 4) + px*7.f + push;
    const float f = fr(t), year = rnd((int)std::floor(t), 7, s);
    const float late = sst(.30f, .93f, f)*sst(1.f, .965f, f)*(.55f + .45f*year);
    const float fibre = fb(x/.0032f, y/.085f, 0, 0, 3, s + 5), streak = fb(x/.045f, y/.75f, 0, 0, 2, s + 6);
    const float check = sst(.50f, .80f, gn(x/.0026f, y/.048f, 0, 0, s + 7))*sst(-.1f, .5f, gn(x/.09f, y/.30f, 0, 0, s + 8));    // the knife opened the grain
    const float damp = sst(.075f, 0.f, std::min(toSide, toEnd) + .020f*streak), grey = sst(.1f, .75f, fbUV(u, v, 11, 7, 3, seed + 40));
    Vec3 c = mix(Vec3(.640f,.555f,.435f), Vec3(.520f,.410f,.290f), saturate(.80f*late + .06f));
    c = c*(1 + .065f*fibre + .050f*streak - .26f*check + (plug > .5f ? rndIn(boat, 9, s, -.08f, .08f) : 0.f));
    c = mix(c, Vec3(.505f,.475f,.425f)*(1 + .06f*fibre), .30f*grey + .42f*damp);
    c = c*(1 - .16f*halo); c = mix(c, Vec3(.300f,.210f,.145f), .85f*knot); c = c*(1 - .45f*seam);
    float h = .00016f*late + .00010f*fibre - .00045f*check - .00050f*seam + .0014f*fbUV(u, v, 4, 3, 2, seed + 41), r = .78f - .07f*late + .05f*fibre + .05f*damp;
    // Screws, a foot apart along the studs.
    const float stud = x < wide*.25f ? .018f : x < wide*.75f ? wide*.5f : wide - .018f;
    const int row = (int)std::floor(y/L*8); const float sy = (row + .5f)*L/8;
    const float jx = rndIn(row, 1 + (int)(stud*9), s + 9, -.007f, .007f), jy = rndIn(row, 2 + (int)(stud*9), s + 9, -.014f, .014f);
    const float dx = x - stud - jx, dy = y - sy - jy, d = std::sqrt(dx*dx + dy*dy), head = sst(.0046f, .0038f, d);
    c = c*(1 - .35f*sst(.0085f, .0045f, d)*(1 - head) - .20f*std::exp(-std::fabs(dx)/.004f - std::max(0.f, -dy)/.05f)*(dy < 0 ? 1.f : 0.f));   // rust runs down
    h -= .0007f*sst(.0070f, .0044f, d);
    if (head > 0) { c = mix(c, Vec3(.40f,.375f,.345f), head); r = lerpf(r, .52f, head); }
    const float gap = sst(.0022f, .0010f, std::min(toSide, toEnd)), round = sst(.0050f, .0010f, std::min(toSide, toEnd));
    c = mix(c, Vec3(.12f,.105f,.09f), .9f*gap); h -= .0006f*round*round + .0040f*gap;
    p.c = c; p.h = h; p.r = clampf(r + .1f*gap, .3f, .95f);
}

// Boards baked into a tile. `calm`: tones wider than so many metres are taken out.
using BoardPaint = void (*)(const Stack&, float u, float v, Pixel&);
inline TileRecipe laid(Tile spec, Boards kind, float radius, float calm, BoardPaint paint) {
    return {spec.name, spec.metres, spec.size, [=](int size, int seed) {
        const float L = spec.metres;
        Boards b = kind;
        b.rows = (int)(knob(spec, "rows", (float)kind.rows, 4, 40, "boards across the tile") + .5f);
        b.knots = knob(spec, "knots", kind.knots, 0, 2, "knots on 0.8 m of a board");
        Stack st = stackOf(b, L, seed);
        st.tones = knob(spec, "tones", 1, 0, 3, "how far boards differ in tone");
        if (paint == paintedBoards) st.bare = knob(spec, "bare", .5f, 0, 1, "how much of the paint has gone");
        Swatch s;
        s.begin(L, L, L/size);
        s.field([&](float x, float y, Pixel& p) { paint(st, x/L, y/L, p); });
        under::even(s, calm, .75f, 0, .7f);
        tex::calm(s);
        settle(s, radius, 1.15f);
        return s;
    }};
}

} // namespace grown
} // namespace materials
