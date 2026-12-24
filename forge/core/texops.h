// texops.h - whole-picture operations for tileable materials.
//
// A paint sees one texel at a time, so it can only tint noise. These see the
// finished picture: where the edges are, what lies in a hollow, where water
// runs. Build the shape first, look at it with an operation, then colour it:
//
//   TileRecipe wall{"wall", 2.4f, 2048, [](int size, int seed) {
//       Swatch s = tex::canvas(2.4f, size);
//       tex::each(s, [&](float u, float v, int i, Swatch::Px& p) { p.h = ...; });   // 1. shape
//       tex::Map h = tex::height(s);
//       tex::Curve wear = tex::curvature(h, .006f);                                 // 2. look at it
//       tex::Map leak = tex::drips(h, wear.cavity, {});
//       tex::each(s, [&](float u, float v, int i, Swatch::Px& p) {                  // 3. colour it
//           p.c = p.c * (1 - .4f*wear.cavity[i]) * (1 - .3f*leak[i]); });
//       s.finish(.02f);
//       return s; }};
//
// What holds for every operation here:
//   - everything wraps: the result tiles if the input does;
//   - lengths are METRES (radius, width, spacing), so a 512 bake and a 2048
//     bake of one seed show the same material;
//   - the same seed gives the same picture, whatever the number of threads;
//   - u runs right, v runs along the rows. On a WALL IN THE GAME +V IS UP: the
//     first row of the PNG is the bottom of the wall. Water, dirt and rust run
//     towards smaller v and seem to climb when the PNG is opened as it is.
//
// Contents: maps, filters, reading the shape, scatter, lines that grow, layers,
// erosion, less repetition. Flat noise with two periods, cells with borders in
// metres and round marks are in noise.h, also in namespace tex.
#pragma once
#include "swatch.h"
#include "noise.h"

namespace tex {

// ---------------------------------------------------------------- maps ---
// A square picture of one number per texel. m[i] takes the same i that each()
// hands to a paint; at(u,v) reads it anywhere, smoothly.
struct Map {
    int n = 0; float L = 1; std::vector<float> v;      // n texels across (a power of two), L metres
    Map() {}
    Map(int size, float metres, float fill = 0) : n(size), L(metres), v((size_t)size*size, fill) {}
    float  operator[](size_t i) const { return v[i]; }
    float& operator[](size_t i) { return v[i]; }
    float  texel() const { return L/n; }
    size_t idx(int x, int y) const { return (size_t)(y & (n-1))*n + (size_t)(x & (n-1)); }
    float  px(int x, int y) const { return v[idx(x, y)]; }
    float  texelAt(float fx, float fy) const {         // bilinear, in texels (centres at whole numbers)
        const float bx = std::floor(fx), by = std::floor(fy); const int x = (int)bx, y = (int)by; const float a = fx - bx, b = fy - by;
        return lerpf(lerpf(px(x,y), px(x+1,y), a), lerpf(px(x,y+1), px(x+1,y+1), a), b);
    }
    float  at(float u, float w) const { return texelAt(u*n - .5f, w*n - .5f); }
};

// An empty swatch of `metres`, exactly `size` texels across.
Swatch canvas(float metres, int size, Vec3 c = Vec3(.5f,.5f,.5f), float rough = .8f);

// Runs f(u, v, i, px) on every texel, on every thread. i indexes any Map of the
// same size, which is how a paint reads the results of the operations.
//   tex::each(s, [&](float u, float v, int i, Swatch::Px& p) { p.c = p.c*(1 - .5f*dirt[i]); });
template<class F> void each(Swatch& s, F f) {
    Swatch::Level& A = s.lv[0]; const int nx = s.Nx, ny = s.Ny;
    forge::parallelFor(ny, [&](int y) { for (int x = 0; x < nx; ++x) { const int i = y*nx + x;
        Swatch::Px p; p.c = A.c[i]; p.h = A.h[i]; p.r = A.r[i]; p.k = A.k[i]; p.m = A.m[i];
        f((x + .5f)/nx, (y + .5f)/ny, i, p);
        A.c[i] = p.c; A.h[i] = p.h; A.r[i] = p.r; A.k[i] = p.k; A.m[i] = p.m; } });
}
// The same over a map: f(u, v, i, value).
//   tex::each(m, [&](float u, float v, int i, float& x) { x *= .5f + tex::fbm2(u,v,8,8,3,seed); });
template<class F> void each(Map& m, F f) {
    const int n = m.n; forge::parallelFor(n, [&](int y) { for (int x = 0; x < n; ++x) { const int i = y*n + x; f((x + .5f)/n, (y + .5f)/n, i, m.v[i]); } });
}
// A map from a formula of (u, v).
//   tex::Map damp = tex::make(size, L, [&](float u, float v) { return tex::fbm2(u, v, 5, 5, 4, seed+3); });
template<class F> Map make(int n, float L, F f) { Map m(n, L); each(m, [&](float u, float v, int, float& x) { x = f(u, v); }); return m; }

Map  height(const Swatch& s);                  // copies of a swatch's channels
Map  mask(const Swatch& s);                    // k
Map  tone(const Swatch& s);                    // brightness of the colour
void setHeight(Swatch& s, const Map& h);

float mean(const Map& m);
float quantile(const Map& m, float q);         // the value that a share q (0..1) of the texels lies below
// Stretched so that the lowest `cut` of the texels becomes 0 and the highest 1:
// brings any map to 0..1 before it serves as a mask.
//   tex::Map k = tex::norm(tex::make(...));   p.c = lerp(clean, dirty, sst(.6f, .8f, k[i]));
Map norm(const Map& m, float cut = .005f);

// ------------------------------------------------------------- filters ---
// Gaussian blur, `radius` is its standard deviation. Costs the same at any radius.
//   tex::Map soft = tex::blur(tex::height(s), .03f);
Map blur(const Map& m, float radius);
// Smears along one direction over `length` metres (angle 0 is along u, radians):
// brushed metal, wiped dirt, plaster washed by rain.
//   tex::Map brushed = tex::blurAlong(grain, 0, .05f);
Map blurAlong(const Map& m, float angle, float length);
// Takes every texel from (dx, dy)*metres away, dx and dy being maps around zero:
// straight joints become hand laid, round spots become ragged.
//   tex::Map wob = tex::warp(joints, noiseA, noiseB, .004f);
Map  warp(const Map& m, const Map& dx, const Map& dy, float metres);
void warp(Swatch& s, const Map& dx, const Map& dy, float metres);
// Slides from every texel about `metres` down the slopes of `by` and keeps the
// average, the lowest or the highest value it met. With noise as `by`, Low eats
// ragged bites out of edges (chipped brick, broken concrete), High lets raised
// parts creep outwards, Average smears like wet paint.
//   tex::Map bite = tex::make(size, L, [&](float u, float v) { return tex::fbm2(u,v,60,60,3,seed); });
//   h = tex::slopeBlur(h, bite, .008f, tex::Low);
enum Slide { Average, Low, High };
Map slopeBlur(const Map& m, const Map& by, float metres, Slide keep = Average, int steps = 8);

// --------------------------------------------------- reading the shape ---
// Edges that stick out (worn, chipped and polished first) and hollows (where
// dirt, moss and water stay), both 0..1, both 0 on a flat. `radius` is how wide
// a band they make.
//   tex::Curve w = tex::curvature(tex::height(s), .005f);
//   float bare = sst(.35f, .6f, w.edge[i] + .5f*tex::fbm2(u,v,40,40,3,seed));   // worn in patches, not a neat outline
struct Curve { Map edge, cavity; };
Curve curvature(const Map& h, float radius);

// How much of the sky each point sees, 1 in the open, falling in joints, pits
// and under ledges up to `radius` away. The same map bakeTile makes from the
// radius given to finish(); ask for it earlier to put soot where light and rain
// do not reach.
//   tex::Map sky = tex::occlusion(tex::height(s), .03f);     p.c = lerp(sooty, p.c, sst(.5f, .9f, sky[i]));
Map occlusion(const Map& h, float radius);

// Stains that water leaves under a source. It runs down (towards v = 0, see the
// top), turns aside round what sticks out, gathers in upright joints and fades.
// `source` is how much water starts at each texel, 0 = none. Result 0..1.
//   tex::Map src = tex::make(size, L, [&](float u, float v) { return tex::marks(u,v,9,9,seed,.3f); });
//   tex::Drip d; d.length = .6f;
//   tex::Map rust = tex::drips(tex::height(s), src, d);       p.c = lerp(p.c, rusty, .5f*rust[i]);
struct Drip {
    float length = .5f;         // metres until a stain fades to a third; every streak has its own share of it
    float aside = 1;            // how strongly the relief turns the water, 0 = dead straight
    float wander = .06f;        // metres of sideways drift per metre of fall
    bool  up = false;           // true: towards larger v
    int   seed = 1;
};
Map drips(const Map& h, const Map& source, const Drip& d);

// ------------------------------------------------------------- scatter ---
// A place for a stone, leaf, chip or stain. r is its radius in metres; rnd(k)
// gives as many random numbers of its own as you need (k = 0, 1, 2 ...).
struct Spot { float u, v, r, turn; int id; float rnd(int k) const { return hf(id, k, 40503); } };
// Places at least `spacing` apart and evenly spread: no rows, no clumps, no
// holes. r = spacing/2. `keep` drops some at random, `where` (0..1) drops them
// by place, so that leaves gather along a kerb.
//   auto at = tex::spots(L, .03f, seed);
std::vector<Spot> spots(float L, float spacing, int seed, float keep = 1, const Map* where = nullptr);
// Places of mixed sizes, big ones first and small ones into the gaps: gravel,
// aggregate, cobbles. `count` radii from rmax down to rmin; `skew` above 1 makes
// small ones more common; `gap` 1 lets them just touch, below 1 overlap.
//   auto at = tex::pack(L, 4000, .004f, .02f, 2, seed);
std::vector<Spot> pack(float L, int count, float rmin, float rmax, float skew, int seed, float gap = 1);

// Draws a shape on every spot; where two overlap the higher one is on top.
// shape(x, y, spot) gets metres from the spot's centre, already turned with it,
// and returns the height there, or tex::none outside. It may reach `reach` times
// the spot's r. Colour it afterwards, reading who lies on top of each texel:
//   tex::Cover st = tex::scatter(size, L, at, 1, [](float x, float y, const tex::Spot& o) {
//       float d = (x*x + 1.6f*y*y)/(o.r*o.r); return d < 1 ? .6f*o.r*std::sqrt(1 - d) : tex::none; });
//   tex::each(s, [&](float u, float v, int i, Swatch::Px& p) {
//       if (st.who[i] >= 0) { p.h += st.h[i]; p.c = stone*(.8f + .4f*at[st.who[i]].rnd(0)); } });
const float none = -1e9f;
struct Cover {
    Map h;                      // height of the shape on top, 0 where there is none
    std::vector<int> who;       // index into the spots, -1 where there is none
    std::vector<float> x, y;    // metres from that spot's centre, turned with it (veins of a leaf, the grain of a stone)
};
struct Blocks { int side = 64, across = 0; std::vector<std::vector<int>> of; };       // which shapes may touch which block of texels
Blocks blocksOf(int n, const std::vector<Spot>& at, float L, float reach);
template<class F> Cover scatter(int n, float L, const std::vector<Spot>& at, float reach, F shape) {
    Cover o; o.h = Map(n, L); const size_t T = (size_t)n*n; o.who.assign(T, -1); o.x.assign(T, 0); o.y.assign(T, 0);
    const Blocks B = blocksOf(n, at, L, reach); const float t = L/n;
    forge::parallelFor((int)B.of.size(), [&](int b) { const int bx = (b % B.across)*B.side, by = (b/B.across)*B.side;
        for (int k : B.of[(size_t)b]) { const Spot& s = at[(size_t)k]; const float r = s.r*reach/t, cs = std::cos(s.turn), sn = std::sin(s.turn);
            for (int oy = -1; oy <= 1; ++oy) for (int ox = -1; ox <= 1; ++ox) {
                const float cx = (s.u + ox)*n - .5f, cy = (s.v + oy)*n - .5f;
                const int x0 = std::max(bx, (int)std::ceil(cx - r)), x1 = std::min(bx + B.side - 1, (int)std::floor(cx + r));
                const int y0 = std::max(by, (int)std::ceil(cy - r)), y1 = std::min(by + B.side - 1, (int)std::floor(cy + r));
                for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
                    const float dx = (x - cx)*t, dy = (y - cy)*t, lx = dx*cs + dy*sn, ly = dy*cs - dx*sn, h = shape(lx, ly, s);
                    const size_t i = (size_t)y*n + x; if (h <= .5f*none || (o.who[i] >= 0 && h <= o.h.v[i])) continue;
                    o.h.v[i] = h; o.who[i] = k; o.x[i] = lx; o.y[i] = ly; } } } });
    return o;
}

// --------------------------------------------------- lines that grow ---
// A line through points: x, y in metres (any value, it wraps), z the full width there.
struct Stroke { std::vector<Vec3> p; };
// Draws strokes as grooves: 1 on the axis falling to 0 at the edge. A line
// thinner than a texel gets fainter instead of breaking into dots.
Map draw(int n, float L, const std::vector<Stroke>& s);

// Cracks that start somewhere, wander, fork and thin out to nothing, and stop
// where they meet an older one. Result 0..1, 1 at the bottom of the crack.
//   tex::Crack c; c.count = 5; c.length = 1.2f; c.width = .006f;
//   tex::Map cr = tex::cracks(size, L, c, seed);     p.h -= .006f*cr[i];   p.c = p.c*(1 - .7f*cr[i]);
struct Crack {
    int   count = 6;
    float length = .8f, width = .004f;          // metres, of the longest and at the widest
    float fork = 1.5f;                          // side branches per crack
    float wander = .6f;                         // 0 straight .. 1 all over the place
    float angle = 0, spread = kPi;              // main direction and how far from it they may start, radians
    const Map* weak = nullptr;                  // where the material is weak (0..1). With the joints of a
    float pull = 1;                             // wall here a crack climbs through the brickwork in steps
};
std::vector<Stroke> growCracks(float L, const Crack& c, int seed);
Map cracks(int n, float L, const Crack& c, int seed);
// Nearly straight scratches, thin at both ends, mostly along `angle`.
//   tex::Scratch q; q.count = 200; q.length = .06f;   tex::Map sc = tex::scratches(size, L, q, seed);   p.r += .2f*sc[i];
struct Scratch { int count = 100; float length = .05f, width = .0006f, angle = 0, spread = kPi, bend = .15f; };
Map scratches(int n, float L, const Scratch& c, int seed);

// -------------------------------------------------------------- layers ---
// Pours something loose or liquid over the shape: mortar into joints, sand and
// moss between stones, mud, snow. It fills what lies below `level` (metres, a
// number or a map), so stones stick out of it by themselves. Returns where it
// lies, 0..1, soft over `soft` metres of height; the height is changed in place.
//   tex::Map sand = tex::fill(h, tex::quantile(h, .3f), .001f);
//   ... p.h = h[i];   p.c = lerp(stone, sandy, sand[i]);
Map fill(Map& h, float level, float soft);
Map fill(Map& h, const Map& level, float soft);
// Lays one finished swatch over another: `where` 0..1 says how much of the top
// layer there is, and the relief of both decides the edge. At .5 the top shows
// only where it is higher: a flat coat of render over brick stays longest in the
// joints, grass comes up between the cobbles. All channels are blended.
//   Swatch wall = brick(...), coat = render(...);
//   tex::over(wall, coat, tex::norm(patches), .0008f);
void over(Swatch& base, const Swatch& top, const Map& where, float soft);
// Draws a swatch `k` times finer and filters it down: threads, blades, leaf
// edges and thin cracks get a smooth outline. Relief too fine for the map turns
// into roughness instead of glitter. Costs k*k times as much to paint.
//   return tex::finer(L, size, 2, .01f, [&](Swatch& s) { tex::each(s, ...); });       // begun and finished for you
Swatch finer(float metres, int size, int k, float reach, const std::function<void(Swatch&)>& draw);

// ------------------------------------------------------------- erosion ---
// Rain and frost on a finished height field. `wash` drops run downhill, take
// material from the slopes and leave it in the flats: gullies, rounded edges
// and silt in the hollows of soil, rock, old render and carved stone. `crumble`
// lets whatever is steeper than `rest` (rise over run) slide down: heaps of sand
// and gravel, broken plaster. The mass stays the same.
//   tex::Weather e; e.wash = .6f;   tex::Worn w = tex::erode(h, e, seed);
//   p.h = w.h[i];   p.c = lerp(rock, silt, w.silt[i]);
struct Weather { float wash = .5f, crumble = .3f, rest = .7f, scale = .004f; };        // strengths 0..1; scale: metres between grid points, a gully is about five
struct Worn { Map h, silt, path; };                 // the new height; where material settled and where water ran, 0..1
Worn erode(const Map& h, const Weather& e, int seed);

// A normal map holds slopes, not cliffs. bank() fills the foot of everything
// that stands upright with a bank of `slope` (rise over run; the last texel at
// the rim is a little steeper); what stands out keeps its shape. settle() is
// finish() for such a surface (leaves, boards, slabs): the shade is by the true
// depth, the slopes are by the bank.
// After tex-organic's gentle().
//   tex::settle(s, .02f, 1.2f);                   // instead of s.finish(.02f)
Map  bank(const Map& h, float slope);
void settle(Swatch& s, float reach, float slope);

// ----------------------------------------------------- less repetition ---
// Tones for the pieces of a tile (bricks, boards, slabs): `n` numbers spread
// evenly from -1 to 1 and dealt so that dark pieces never gather, large pieces
// counting for more. A heap of dark ones is what the eye finds again in the
// next repeat. `whose` tells which piece, 0..n-1, lies at u,v; -1 is a joint.
// After tex-organic's balance() for boards.
//   auto tone = tex::deal(rows*cols, [&](float u, float v) { return brickAt(u, v); }, seed);
//   p.c = clay*(1 + .15f*tone[brickAt(u, v)]);
std::vector<float> deal(int n, const std::function<int(float u, float v)>& whose, int seed);
// Takes out what is wider than `radius`: big light and dark areas are what the
// eye finds again in the next repeat. `keep` is the share of them that stays;
// the mean does not change. even() is for a mask or a height, evenTone() for
// the colour of a swatch, channel by channel.
//   tex::evenTone(s, .25f, .3f);                  // last step before finish()
Map  even(const Map& m, float radius, float keep = 0);
void evenTone(Swatch& s, float radius, float keep = .3f);
// The game tints brick, stone, wood and plaster by dividing the map by its own
// mean, so a new version should keep the mean colour of the old one:
//   tex::setMean(s, Vec3(.52f,.36f,.29f));
// Quietens what stands alone: one dark knot, one yellow board, one stain in a
// tile that has no others. The eye finds it in every repeat. Each patch of 1/21
// of the tile is compared with all the others; one without a double moves part
// of the way towards the patch most like it, `keep` of the oddness stays. The
// grain is not touched, nor is the relief. Not for a door or a window.
//   tex::calm(s);                                 // last step before finish()
void calm(Swatch& s, float keep = .1f);
Vec3 meanColour(const Swatch& s);
void setMean(Swatch& s, Vec3 srgb);
} // namespace tex
