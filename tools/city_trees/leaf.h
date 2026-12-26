// leaf.h - painted leaf, flower and blade atlases.
// A leaf is a function of its own two coordinates (base at the origin, tip at
// y = 1): signed distance, relief, veins, colour. A twig is a pile of leaves,
// each one tilted out of the card so that a flat card carries many normals.
#pragma once
#include "util.h"
#include "../../src/world/TreeKinds.h"

static const int LN = 1024;                     // final slice
static const int LS = 2048;                     // painted at twice the size
enum { sPlane = 0, sElm, sLocust, sGinkgo, sPrivet, sAzalea, sIvy, sFlowers, sGrass, sLitter, sOak, sPear, sBed, sCount };      // TreeKinds.h knows sLitter and sBed by number
static const char* kLeafName[sCount] = { "leaf_plane", "leaf_elm", "leaf_locust", "leaf_ginkgo", "leaf_privet", "leaf_azalea", "leaf_ivy", "flowers", "blades", "litter", "leaf_oak", "leaf_pear", "leaf_bed" };
static_assert(sLitter == kLeafCells && sBed == kLeafBed, "slices");

enum { kPlaneLeaf, kElmLeaf, kLocustLeaf, kGinkgoLeaf, kOval, kIvyLeaf, kStem, kPetal, kDisc, kBlade, kHeart, kFern, kRound, kSeedBall, kBlossom, kOakLeaf, kPearLeaf };

struct LE { float sd = -1, h = 0, vein = 0, rough = .5f, trans = .8f, tint = 0, ao = 1; Vec3 c; };
struct Item {
    int kind = kOval; float x = 0, y = 0, ang = 0, len = .1f, pitch = 0, roll = 0; int seed = 0;
    float hue = 0, age = 0, wid = .4f, shade = 1; Vec3 col = Vec3(.3f, .42f, .16f);
    float x1 = 0, y1 = 0, r0 = .003f, r1 = .002f;               // stems
    int petals = 5; float par = 0; bool holes = true;
    float id = 0;               // > 0: this leaf's own number, by which it turns and falls alone
    bool grey = false;          // painted without a colour: whoever lays it brings one
};

// ------------------------------------------------------------ leaf shapes ---
struct LobeHit { float sd = -9, t = 0, l = 0, len = 1; };
static LobeHit lobe(float x, float y, float ang, float len, float wid, int teeth, int seed, float toothAmp) {
    LobeHit r; float dx = std::sin(ang), dy = std::cos(ang); r.len = len;
    r.t = (x * dx + y * dy) / len; r.l = (x * dy - y * dx) / len;
    float p = r.t < .28f ? mixf(.72f, 1.f, sst(-.05f, .28f, r.t)) : std::pow(saturate((1 - r.t) / .72f), .72f);
    float w = wid * p; int side = r.l > 0 ? 1 : 0;
    for (int k = 0; k < teeth; ++k) {
        float tk = mixf(.34f, .82f, teeth > 1 ? k / (float)(teeth - 1) : .5f) + .05f * (hashf(k, side, seed) - .5f), d = r.t - tk;
        float b = d < 0 ? saturate(1 + d / .11f) : saturate(1 - d / .030f);
        w += toothAmp * b * b * (1 - .5f * tk) * (.7f + .6f * hashf(k, side + 3, seed));
    }
    r.sd = r.t < -.12f ? -9 : r.t > 1 ? -std::max(std::fabs(r.l), r.t - 1) * len - .004f : (w - std::fabs(r.l)) * len * .80f; return r;
}
static float veinLine(float d, float w) { return 1 - sst(w * .5f, w * 1.6f, std::fabs(d)); }

static LE palmate(float x, float y, const Item& it, bool ivy) {
    LE e; int n = 5; float A[5] = { 0, .82f, -.82f, 1.62f, -1.62f }, L[5] = { 1, .86f, .86f, .56f, .56f }, W[5] = { .235f, .225f, .225f, .25f, .25f };
    if (ivy) { A[1] = .95f; A[2] = -.95f; A[3] = 2.0f; A[4] = -2.0f; L[1] = L[2] = .70f; L[3] = L[4] = .42f; for (float& w : W) w = .36f; }
    float jx = .04f * (hashf(it.seed, 1, 5) - .5f); x += jx * y; y += .02f;
    LobeHit best; int bi = 0;
    for (int i = 0; i < n; ++i) {
        float ja = .10f * (hashf(it.seed, i, 9) - .5f), jl = 1 + .12f * (hashf(it.seed, i, 11) - .5f);
        LobeHit h = lobe(x, y, A[i] + ja, L[i] * jl, W[i], ivy ? 0 : (i < 3 ? 3 : 2), it.seed * 7 + i, ivy ? 0.f : .085f);
        if (h.sd > best.sd) { best = h; bi = i; }
    }
    float bx = x / (ivy ? .46f : .42f), by = (y - .14f) / (ivy ? .36f : .30f), base = (1 - std::sqrt(bx * bx + by * by)) * .30f;
    e.sd = std::max(best.sd, base);
    float notch = std::sqrt(x * x + sqr(y + .06f)) - .07f; e.sd = std::min(e.sd, notch + (std::fabs(x) > .02f ? .03f : 0));
    float v = 0; for (int i = 0; i < n; ++i) { float ja = .10f * (hashf(it.seed, i, 9) - .5f); float dx = std::sin(A[i] + ja), dy = std::cos(A[i] + ja), t = (x * dx + y * dy) / L[i], l = x * dy - y * dx; if (t > 0 && t < .98f) v = std::max(v, veinLine(l + .012f * std::sin(t * 9 + i), .018f * (1.15f - t))); }
    float s = best.t - std::fabs(best.l) * .62f, sv = 0; { float k = s / .125f, d = (fr(k) - .5f) * .125f; if (best.t > .05f) sv = veinLine(d, .0075f) * sst(.0f, .05f, std::fabs(best.l)) * .75f; }
    Cell c = pw(x * 26 + 100, y * 26 + 100, 999, 999, it.seed + 3); float tert = (1 - sst(.02f, .14f, c.f2 - c.f1)) * .35f;
    e.vein = std::max(v, std::max(sv, tert * .6f));
    float bulge = std::sin(kPi * fr(s / .125f + .5f));
    e.h = -.016f * v - .007f * sv + .010f * bulge - .003f * tert - .14f * x * x - .05f * y * y + .020f * noise3(Vec3(x * 3.2f, y * 3.2f, it.seed * 1.7f));
    (void)bi; return e;
}
static LE pinnate(float x, float y, const Item& it, float wid, int pairs, float toothAmp, float tipPow, float basePow) {
    LE e; float t = y, asym = (x > 0 ? 1.f : 0.f) * .05f; float tb = saturate((t - asym * .6f) / (1 - asym * .6f));
    float prof = std::pow(std::max(0.f, tb), basePow) * std::pow(std::max(0.f, 1 - tb), tipPow); float mxT = basePow / (basePow + tipPow), mx = std::pow(mxT, basePow) * std::pow(1 - mxT, tipPow); prof /= mx;
    float s = t - std::fabs(x) * .55f, k = s * pairs; float side = x > 0 ? .37f : 0; float w = wid * prof;
    if (toothAmp > 0) { float a = fr(k * 1.0f + side), b = fr(k * 2.7f + side * 1.7f); w += (toothAmp * a + toothAmp * .55f * b) * sst(.0f, .12f, t) * sst(1.f, .85f, t); }
    e.sd = (t < -.01f || t > 1.02f) ? -std::max(-t, t - 1) - .01f : (w - std::fabs(x)) * .85f;
    float mid = veinLine(x, .020f * (1.15f - t)), d = (fr(k + side) - .5f) / pairs, sv = veinLine(d, .008f) * sst(.0f, .03f, std::fabs(x)) * .8f;
    e.vein = std::max(mid, sv); float bulge = std::sin(kPi * fr(k + side + .5f));
    e.h = -.018f * mid - .008f * sv + .012f * bulge * sst(0, .08f, std::fabs(x)) - .35f * x * x * .5f + .045f * std::fabs(x) - .06f * sqr(y - .4f) + .015f * noise3(Vec3(x * 4, y * 4, it.seed * 1.3f)); return e;
}
// Pin oak: a thin body with three pairs of arms, cut almost to the rib, every arm ending in points.
static LE oakLeaf(float x, float y, const Item& it) {
    LE e; x += .05f * (hashf(it.seed, 1, 6) - .5f) * std::sin(y * 3);
    static const float arm[4][4] = { { .15f, 1.25f, .29f, .235f }, { .34f, 1.02f, .43f, .215f }, { .56f, .80f, .35f, .235f }, { .52f, 0, .48f, .250f } };      // where, angle, length, width
    e.sd = y < 0 || y > .80f ? -1.f : (.060f + .055f * sst(.05f, .5f, y)) - std::fabs(x);
    float v = y > 0 && y < .97f ? veinLine(x, .020f * (1.15f - y)) : 0.f, bulge = 0;
    for (int k = 0; k < 4; ++k) for (int sd = 0; sd < (k < 3 ? 2 : 1); ++sd) {
        float j = hashf(it.seed, k * 2 + sd, 9) - .5f, a = (sd ? -1.f : 1.f) * (arm[k][1] + .16f * j), at = arm[k][0] + .03f * j + (sd ? .02f : 0), l = arm[k][2] * (1 + .22f * (hashf(it.seed, k * 2 + sd, 11) - .5f));
        LobeHit h = lobe(x, y - at, a, l, arm[k][3], k == 0 ? 1 : 2, it.seed * 5 + k * 2 + sd, .15f);
        if (h.sd > e.sd) { e.sd = h.sd; bulge = h.l; }
        if (h.t > 0 && h.t < .95f) v = std::max(v, veinLine(h.l * l, .013f * (1.1f - h.t)));
    }
    e.vein = v; e.h = -.014f * v + .05f * std::fabs(bulge) - .10f * x * x - .06f * sqr(y - .5f) + .018f * noise3(Vec3(x * 4, y * 4, it.seed * 1.9f)); return e;
}
static LE locustLeaf(float x, float y, const Item& it) {
    LE e; float bend = .16f * std::sin(it.seed * 1.7f); float xc = bend * y * y; float px = x - xc; int n = 13; e.sd = .011f - std::fabs(px); if (y < 0 || y > .97f) e.sd = -1; e.sd *= .9f; e.c = Vec3(.48f, .50f, .24f); e.vein = e.sd > 0 ? 1.f : 0.f; e.h = .02f;
    for (int k = std::max(0, (int)((y - .30f) * n)); k <= std::min(n - 1, (int)((y + .14f) * n)); ++k) for (int sd = 0; sd < 2; ++sd) {
        float ty = .075f + k * (.90f / n) + (sd ? .022f : 0) + .006f * (hashf(k, sd, it.seed) - .5f), tx = bend * ty * ty; float ll = .155f * (1 - .45f * sqr(2 * ty - .9f)) * (.88f + .24f * hashf(k, sd + 5, it.seed));
        if (hashf(k, sd + 9, it.seed) < .05f) continue;
        float an = (sd ? -1.f : 1.f) * (1.15f + .22f * (hashf(k, sd + 2, it.seed) - .5f)) * mixf(1.f, .75f, ty), ca = std::cos(an), sa = std::sin(an); float dx = x - tx, dy = y - ty; float u = (dx * ca - dy * sa) / ll, v = (dx * sa + dy * ca) / ll;
        if (v < -.05f || v > 1.05f) continue; float w = .205f * std::pow(std::max(0.f, std::sin(kPi * saturate(v * .97f + .015f))), .62f), s = (w - std::fabs(u)) * ll * .9f;
        if (s > e.sd) { e.sd = s; float mid = veinLine(u, .05f); e.vein = mid * .6f; e.h = (-.02f * mid + (sd ? -.16f : .16f) * u + (hashf(k, sd + 4, it.seed) - .5f) * .9f * u + (hashf(k, sd + 6, it.seed) - .5f) * .35f * v) * ll; e.ao = .80f + .20f * sst(0, .25f, v); e.c = it.col * (.90f + .22f * hashf(k, sd + 8, it.seed)); }
    }
    if (y > .93f) { float v = (y - .93f) / .12f, u = (x - bend * y * y) / .12f, w = .2f * std::sin(kPi * saturate(v)), s = (w - std::fabs(u)) * .1f; if (s > e.sd) { e.sd = s; e.c = it.col; e.vein = 0; e.h = 0; } }
    return e;
}
static LE ginkgoLeaf(float x, float y, const Item& it) {
    LE e; float r = std::sqrt(x * x + y * y), a = std::atan2(x, y), half = .92f + .16f * (hashf(it.seed, 2, 3) - .5f);
    float na = a / half, wave = .035f * std::sin(a * 11 + it.seed) + .02f * std::sin(a * 23 + it.seed * 3), notch = .30f * (.4f + .8f * hashf(it.seed, 4, 3)) * std::exp(-sqr((a + .06f * (hashf(it.seed, 5, 3) - .5f)) / .07f));
    float R = 1 - .10f * sqr(std::fabs(na)) + wave - notch; float side = (half - std::fabs(a)) * r * (1 - .18f * sst(.2f, .9f, r)); e.sd = std::min(R - r, side) * .9f; if (y < 0) e.sd = -1;
    float f = a * (20 + 22 * sst(.1f, .9f, r)); float fan = std::fabs(fr(f / 2.2f) - .5f) * 2; e.vein = (1 - sst(.0f, .5f, fan)) * .45f; e.h = .006f * fan * r + .05f * std::sin(a * 5 + it.seed) * r * r - .05f * x * x; return e;
}
static LE leafEval(float x, float y, const Item& it);
static LE petalShape(float x, float y, const Item& it) {       // obovate, base narrow, tip round or pointed by par
    LE e; float t = y; float prof = t <= 0 ? 0 : std::pow(saturate(t), .55f) * std::pow(saturate(1 - t), .28f + it.par * .55f); float w = it.wid * prof * 1.25f + .02f * std::sin(t * 17 + it.seed) * t; e.sd = (t < 0 || t > 1) ? -.1f : (w - std::fabs(x)) * .8f;
    float st = pf((x / std::max(.05f, w)) * 8 + 50, y * 3 + 50, 999, 999, it.seed, 3); e.h = .02f * st + .20f * x * x - .10f * sqr(y - .5f); e.c = it.col * (1 + .22f * st) * mixf(.82f, 1.f, sst(0, .4f, t)); e.vein = 0; e.tint = 1; e.trans = .9f; e.rough = .55f; return e;
}
static LE discShape(float x, float y, const Item& it) {
    LE e; float r = std::sqrt(x * x + y * y); e.sd = 1 - r; Cell c = pw(x * 9 + 50, y * 9 + 50, 999, 999, it.seed, .7f); e.h = .25f * (1 - r * r) + .10f * (1 - c.f1); e.c = it.col * (.72f + .5f * (1 - c.f1)); e.rough = .8f; e.trans = .1f; return e;
}
static LE stemShape(float, float, const Item&) { return LE(); }
static LE fernShape(float x, float y, const Item& it) {
    LE e; e.sd = (y < 0 || y > 1) ? -1 : .010f - std::fabs(x); e.c = it.col * .9f; int n = 18;
    for (int k = std::max(0, (int)((y - .25f) * n)); k <= std::min(n - 1, (int)((y + .1f) * n)); ++k) for (int s = 0; s < 2; ++s) { float ty = .05f + k * .93f / n, ll = .30f * std::sin(kPi * saturate(ty * .92f + .08f)) + .02f, an = (s ? -1 : 1) * 1.15f, ca = std::cos(an), sa = std::sin(an), dx = x, dy = y - ty, u = (dx * ca - dy * sa) / ll, v = (dx * sa + dy * ca) / ll; if (v < 0 || v > 1) continue; float w = .12f * std::pow(1 - v, .6f) * (.75f + .25f * std::fabs(std::sin(v * 22))), sd = (w - std::fabs(u)) * ll; if (sd > e.sd) { e.sd = sd; e.c = it.col * (.9f + .2f * hashf(k, s, it.seed)); e.h = .03f * u; e.vein = veinLine(u, .03f) * .4f; } }
    return e;
}
static LE blossom(float x, float y, const Item& it) {           // open five-petal flower seen from above, centred at the origin
    LE e; float best = -1; for (int k = 0; k < it.petals; ++k) { float a = 2 * kPi * k / it.petals + it.seed, ca = std::cos(a), sa = std::sin(a); Item p = it; p.seed = it.seed * 5 + k; p.kind = kPetal; LE q = petalShape(x * ca - y * sa, x * sa + y * ca, p); if (q.sd > best) { best = q.sd; float z = k * .01f; q.h += z; e = q; e.ao = mixf(.70f, 1.f, sst(.1f, .5f, std::sqrt(x * x + y * y))); } }
    float r = std::sqrt(x * x + y * y); if (it.par >= 0 && r < .10f) { e.c = Vec3(.82f, .72f, .30f); e.tint = 0; e.h += .05f; e.sd = std::max(e.sd, .10f - r); } e.sd = std::max(e.sd, .06f - r);
    // a blotch towards the middle
    float bl = sst(.45f, .15f, r); e.c = mixv(e.c, e.c * .62f, bl); return e;
}
static LE leafEval(float x, float y, const Item& it) {
    LE e;
    switch (it.kind) {
    case kPlaneLeaf: e = palmate(x, y, it, false); e.rough = .52f; e.trans = .85f; break;
    case kIvyLeaf:   e = palmate(x, y, it, true); e.rough = .36f; e.trans = .45f; break;
    case kElmLeaf:   e = pinnate(x, y, it, .250f, 13, .028f, .92f, .56f); e.rough = .58f; e.trans = .75f; break;
    case kOval:      e = pinnate(x, y, it, it.wid, 7, 0, .55f, .50f); e.vein *= .55f; e.rough = .36f; e.trans = .55f; break;
    case kHeart:     e = pinnate(x, y, it, it.wid, 6, 0, .60f, .34f); e.rough = .45f; e.trans = .7f; break;
    case kRound:     { float r = std::sqrt(x * x + sqr(y - .5f)), a = std::atan2(x, y - .5f); e.sd = .48f + .02f * std::sin(a * 9 + it.seed) + .012f * std::sin(a * 23) - r; if (std::fabs(a) > 2.75f) e.sd = std::min(e.sd, r - .12f); float v = std::fabs(fr(a * 1.25f) - .5f); e.vein = (1 - sst(.0f, .09f, v)) * .6f; e.h = .03f * std::sin(a * 8) * r - .2f * r * r; e.rough = .6f; break; }
    case kOakLeaf:   e = oakLeaf(x, y, it); e.rough = .42f; e.trans = .75f; break;
    case kPearLeaf:  e = pinnate(x, y, it, .335f, 8, .010f, .66f, .46f); e.vein *= .6f; e.rough = .30f; e.trans = .60f; break;
    case kLocustLeaf: e = locustLeaf(x, y, it); if (it.grey) { float n = noise3(Vec3(x * 9, y * 9, it.seed * 1.3f)); e.c = Vec3(.55f, .55f, .55f) * (1 + .25f * n + .25f * e.vein); } return e;
    case kGinkgoLeaf: e = ginkgoLeaf(x, y, it); e.rough = .50f; e.trans = .95f; break;
    case kPetal:     return petalShape(x, y, it);
    case kBlossom:   return blossom(x, y, it);
    case kDisc:      return discShape(x, y, it);
    case kFern:      e = fernShape(x, y, it); e.trans = .8f; e.rough = .55f; return e;
    case kBlade:     { float w = it.wid * std::pow(saturate(1 - y), .55f) * mixf(.75f, 1.f, sst(0, .25f, y)); e.sd = (y < 0 || y > 1) ? -.1f : (w - std::fabs(x)) * .9f; float g = std::sin(x / std::max(it.wid, .01f) * 26) * .5f + .5f; e.vein = std::max(veinLine(x, .012f), g * .25f); e.h = .010f * g + .35f * std::fabs(x) - .5f * x * x; e.rough = .52f; e.trans = .75f; break; }
    case kSeedBall:  { float r = std::sqrt(x * x + y * y); e.sd = 1 - r; Cell c = pw(x * 7 + 50, y * 7 + 50, 999, 999, it.seed, .8f); e.h = .7f * std::sqrt(std::max(0.f, 1 - r * r)) + .12f * (1 - c.f1); e.c = it.col * (.62f + .5f * (1 - c.f1)) * mixf(.6f, 1.f, sst(1.f, .3f, r)); e.trans = .0f; e.rough = .9f; return e; }
    default: return e;
    }
    if (it.grey) {                                              // the shape's own light and dark, around .55
        float n = fbm3(Vec3(x * 4 + it.seed * 3.1f, y * 4, it.seed * 1.1f), 4), n2 = noise3(Vec3(x * 22, y * 22, it.seed * 2.3f)), edge = sst(.06f, .0f, e.sd);
        float g = .55f * (1 + .30f * n + .10f * n2) * (1 + .28f * e.vein) * (1 - .22f * edge), a = saturate(it.age + .8f * n - .3f * e.vein + .35f * edge);
        e.c = mixv(Vec3(g, g, g), Vec3(g * .72f, g * .60f, g * .56f), sst(.45f, .95f, a));
        float sp = sst(.42f, .56f, noise3(Vec3(x * 9 + 7, y * 9, it.seed * 4.7f))); e.c = mixv(e.c, Vec3(.26f, .22f, .20f), sp * .55f);
        if (it.holes) for (int k = 0; k < 3; ++k) { if (hashf(it.seed, k, 91) > .16f) continue; float hx = (hashf(it.seed, k, 92) - .5f) * .6f, hy = .2f + .6f * hashf(it.seed, k, 93), hr = .015f + .05f * sqr(hashf(it.seed, k, 94)); e.sd = std::min(e.sd, std::sqrt(sqr(x - hx) + sqr(y - hy)) * (1 + .35f * noise3(Vec3(x * 14, y * 14, k + 3.f))) - hr); }
        e.rough += .10f + .12f * e.vein; e.trans *= .6f; return e;
    }
    // colour of a green leaf
    float n = fbm3(Vec3(x * 4 + it.seed * 3.1f, y * 4, it.seed * 1.1f), 4), n2 = noise3(Vec3(x * 22, y * 22, it.seed * 2.3f));
    Vec3 c = it.col; c = c * (1 + .20f * n + .07f * n2);
    c = mixv(c, Vec3(c.x * 1.30f, c.y * 1.12f, c.z * .72f), saturate(it.hue)); c = mixv(c, Vec3(c.x * .74f, c.y * .86f, c.z * .95f), saturate(-it.hue));
    Vec3 vc = it.kind == kIvyLeaf ? Vec3(.46f, .54f, .34f) : mixv(c, Vec3(.60f, .64f, .34f), .55f); c = mixv(c, vc, e.vein * (it.kind == kIvyLeaf ? .85f : .60f));
    float edge = sst(.05f, .0f, e.sd); c = mixv(c, Vec3(c.x * 1.15f, c.y * 1.08f, c.z * .9f), edge * .5f);
    // autumn and damage
    if (it.age > 0) { float a = saturate(it.age * 1.25f + .7f * n - .25f * e.vein + edge * .30f); Vec3 yel(.72f, .60f, .16f), br(.42f, .27f, .12f); c = mixv(c, yel * (1 + .2f * n), sst(.15f, .55f, a)); c = mixv(c, br * (1 + .3f * n2), sst(.72f, 1.05f, a)); }
    float sp = sst(.50f, .60f, noise3(Vec3(x * 9 + 7, y * 9, it.seed * 4.7f))); c = mixv(c, Vec3(.34f, .25f, .12f), sp * .45f);
    if (it.holes) for (int k = 0; k < 4; ++k) { if (hashf(it.seed, k, 91) > .10f) continue; float hx = (hashf(it.seed, k, 92) - .5f) * .7f, hy = .15f + .7f * hashf(it.seed, k, 93), hr = .018f + .05f * sqr(hashf(it.seed, k, 94)); float d = std::sqrt(sqr(x - hx) + sqr(y - hy)) * (1 + .35f * noise3(Vec3(x * 14, y * 14, k + 3.f))) - hr; e.sd = std::min(e.sd, d); c = mixv(c, Vec3(.36f, .25f, .12f), sst(.03f, .0f, d) * .8f); }
    e.c = c; e.trans *= 1 - .45f * e.vein; e.rough += .10f * n2 * .5f + .12f * e.vein; return e;
}

// ----------------------------------------------------------------- canvas ---
struct Canvas { Img colour, normal, data; };        // colour rgba (sRGB), normal xyz, data rough/trans/ao/tint
struct Region { int x, y, w, h; float mw, mh; };     // pixels at LS, and the metres they span; origin bottom centre

static void render(Canvas& C, const Region& R, std::vector<Item> items, bool aoFromAbove = true) {
    float ppm = R.w / R.mw; int n = (int)items.size();
    struct Box { float x0, y0, x1, y1; }; std::vector<Box> bx(n);
    for (int i = 0; i < n; ++i) { const Item& t = items[i]; if (t.kind == kStem) { float r = std::max(t.r0, t.r1) + .004f; bx[i] = { std::min(t.x, t.x1) - r, std::min(t.y, t.y1) - r, std::max(t.x, t.x1) + r, std::max(t.y, t.y1) + r }; } else { float r = t.len * 1.25f; bx[i] = { t.x - r, t.y - r, t.x + r, t.y + r }; } }
    auto eval = [&](const Item& t, float mx, float my, LE& e, Vec3& N, bool full) {
        if (t.kind == kStem) {
            float dx = t.x1 - t.x, dy = t.y1 - t.y, L2 = dx * dx + dy * dy, s = L2 > 0 ? saturate(((mx - t.x) * dx + (my - t.y) * dy) / L2) : 0; float px = mx - (t.x + dx * s), py = my - (t.y + dy * s), d = std::sqrt(px * px + py * py), r = mixf(t.r0, t.r1, s);
            e = LE(); e.sd = r - d; if (e.sd < -.01f || !full) return; float k = saturate(d / r), z = std::sqrt(std::max(0.f, 1 - k * k)); N = normalizeSafe(Vec3(d > 1e-6f ? px / d * k : 0, d > 1e-6f ? -py / d * k : 0, z + .15f), Vec3(0, 0, 1));
            float nz = noise3(Vec3(mx * 900, my * 300, t.seed * 1.f)); e.c = t.col * (1 + .25f * nz) * mixf(.75f, 1.f, z); e.rough = .75f; e.trans = .0f; e.ao = .8f; return;
        }
        float ca = std::cos(t.ang), sa = std::sin(t.ang), dx = mx - t.x, dy = my - t.y; float cp = std::cos(t.pitch), cr = std::cos(t.roll);
        // into the leaf: undo the in-plane turn, then the foreshortening
        auto toLeaf = [&](float X, float Y, float& u, float& v) { float a = X * ca - Y * sa, b = X * sa + Y * ca; u = a / (t.len * cr); v = b / (t.len * cp); };
        float u, v; toLeaf(dx, dy, u, v); e = leafEval(u, v, t); e.sd *= t.len * std::min(cp, cr); if (!full || e.sd < -.01f) return;
        float ep = .012f; LE ex = leafEval(u + ep, v, t), ey = leafEval(u, v + ep, t); float gx = clampf((ex.h - e.h) / ep, -1.2f, 1.2f), gy = clampf((ey.h - e.h) / ep, -1.2f, 1.2f);
        Vec3 nl = normalize(Vec3(-gx, -gy, 1));                                    // leaf space, y to the tip
        float sr = std::sin(t.roll), sp = std::sin(t.pitch); nl = Vec3(nl.x * cr + nl.z * sr, nl.y, -nl.x * sr + nl.z * cr); nl = Vec3(nl.x, nl.y * cp + nl.z * sp, -nl.y * sp + nl.z * cp);
        Vec3 nc(nl.x * ca + nl.y * sa, -nl.x * sa + nl.y * ca, nl.z);              // card space, y up
        N = Vec3(nc.x, -nc.y, std::max(nc.z, .12f)); N = normalize(N);             // texture space, v down
        e.c = e.c * t.shade; if (t.id > 0) e.tint = t.id;
    };
    par(R.h, [&](int py) { for (int px = 0; px < R.w; ++px) {
        float mx = (px + .5f) / ppm - R.mw * .5f, my = (R.h - py - .5f) / ppm; float ao = 1; int hit = -1; LE he; Vec3 hn; int under = 0;
        for (int i = 0; i < n; ++i) {
            const float mg = .012f; if (mx < bx[i].x0 - mg || mx > bx[i].x1 + mg || my < bx[i].y0 - mg || my > bx[i].y1 + mg) continue;
            LE e; Vec3 N(0, 0, 1);
            if (hit < 0) {
                eval(items[i], mx, my, e, N, true);
                if (e.sd * ppm > -.5f) { hit = i; he = e; hn = N; }
                else if (aoFromAbove && e.sd > -.011f && items[i].kind != kStem) ao *= mixf(.52f, 1.f, saturate(-e.sd / .011f));
            } else { eval(items[i], mx, my, e, N, false); if (e.sd > 0 && ++under >= 3) break; }
        }
        float* c = C.colour.px(R.x + px, R.y + py); float* nn = C.normal.px(R.x + px, R.y + py); float* d = C.data.px(R.x + px, R.y + py);
        if (hit < 0) { c[3] = 0; nn[0] = nn[1] = 0; nn[2] = 1; d[0] = .6f; d[1] = .5f; d[2] = 1; d[3] = 0; continue; }
        float a = saturate(he.sd * ppm + .5f); float aa = ao * he.ao * (under ? 1.f : 1.f); Vec3 cc = he.c * mixf(.62f, 1.f, aa);
        c[0] = clampf(cc.x, .015f, .97f); c[1] = clampf(cc.y, .015f, .97f); c[2] = clampf(cc.z, .015f, .97f); c[3] = a; nn[0] = hn.x; nn[1] = hn.y; nn[2] = hn.z; d[0] = clampf(he.rough, .08f, 1.f); d[1] = saturate(he.trans * (under == 0 ? 1.f : under == 1 ? .50f : .30f)); d[2] = saturate(aa); d[3] = he.tint;
    } });
}

// ------------------------------------------------------------------ twigs ---
struct Twig { std::vector<Item> top; };              // painted back to front, reversed at the end
static void stem(std::vector<Item>& v, float x0, float y0, float x1, float y1, float r0, float r1, Vec3 c, int seed) { Item s; s.kind = kStem; s.x = x0; s.y = y0; s.x1 = x1; s.y1 = y1; s.r0 = r0; s.r1 = r1; s.col = c; s.seed = seed; v.push_back(s); }
static Item leafAt(Rng& g, int kind, float x, float y, float ang, float len, Vec3 col, float yellow) {
    Item t; t.kind = kind; t.x = x; t.y = y; t.ang = ang; t.len = len; t.seed = (int)(g.next() & 4095); t.pitch = g.r(-.95f, .80f); t.roll = g.r(-.75f, .75f); t.hue = g.g() * .8f; t.col = col * g.r(.88f, 1.12f); t.age = g.f() < yellow ? g.r(.25f, .8f) : 0; return t;
}
// keeps a leaf inside its card
static void fit(Item& t, const Region& R, float spread) { for (int k = 0; k < 8; ++k) { float tx = t.x + std::sin(t.ang) * t.len, ty = t.y + std::cos(t.ang) * t.len, m = R.mw * .5f - .004f; float w = t.len * spread; float mx = std::max(std::fabs(tx) + w * std::fabs(std::cos(t.ang)), std::fabs(t.x + std::sin(t.ang) * t.len * .6f) + w * std::fabs(std::cos(t.ang))); if (mx < m && ty + w * std::fabs(std::sin(t.ang)) < R.mh - .004f && std::min(t.y, ty) - w * std::fabs(std::sin(t.ang)) > .003f) return; t.len *= .90f; t.ang *= .93f; } }

static std::vector<Item> planeTwig(int seed, const Region& R, bool balls) {
    Rng g(seed); std::vector<Item> st, lv; Vec3 sc(.36f, .33f, .22f), col(.330f, .450f, .170f); float x = 0, y = .0f, dir = g.r(-.06f, .06f); int n = 9; float seg = .089f; int side = g.f() < .5f ? 1 : -1;
    for (int i = 0; i < n; ++i) {
        float nx = x + std::sin(dir) * seg, ny = y + std::cos(dir) * seg; stem(st, x, y, nx, ny, mixf(.0046f, .0018f, i / (float)n), mixf(.0046f, .0018f, (i + 1) / (float)n), sc, i); x = nx; y = ny; dir += side * -.13f + g.r(-.05f, .05f); side = -side;
        float an = side * mixf(1.25f, .70f, i / (float)n) + g.r(-.2f, .2f) + dir, pl = g.r(.045f, .075f); float qx = x + std::sin(an) * pl, qy = y + std::cos(an) * pl; stem(st, x, y, qx, qy, .0016f, .0012f, Vec3(.46f, .46f, .24f), 40 + i);
        Item t = leafAt(g, kPlaneLeaf, qx, qy, an + g.r(-.35f, .35f), g.r(.150f, .215f), col, .07f); fit(t, R, .42f); lv.push_back(t);
        if (i % 2 == 1 && i < 8) { float a2 = -side * g.r(.5f, .9f), x2 = x + std::sin(a2) * .07f, y2 = y + std::cos(a2) * .07f; stem(st, x, y, x2, y2, .0022f, .0015f, sc, 60 + i); for (int k = 0; k < 2; ++k) { Item q = leafAt(g, kPlaneLeaf, x2, y2, a2 + (k ? .55f : -.45f) + g.r(-.2f, .2f), g.r(.12f, .165f), col * .95f, .06f); fit(q, R, .42f); lv.push_back(q); } }
    }
    for (int k = -1; k <= 1; ++k) { Item t = leafAt(g, kPlaneLeaf, x, y, dir + k * .75f + g.r(-.15f, .15f), g.r(.11f, .17f), col * 1.08f, .02f); fit(t, R, .42f); lv.push_back(t); }
    std::vector<Item> all = lv; for (size_t i = all.size(); i > 1; --i) std::swap(all[i - 1], all[g.next() % i]);
    float depth = 1; for (Item& t : all) { t.shade = depth; depth = std::max(.72f, depth - .020f); }
    if (balls) for (int k = 0; k < 2; ++k) { Item b; b.kind = kSeedBall; b.x = g.r(-.13f, .13f); b.y = g.r(.18f, .45f); b.len = .016f; b.col = Vec3(.42f, .36f, .18f); b.seed = k + 3; b.holes = false; all.insert(all.begin() + (k * 4), b); }
    all.insert(all.begin() + all.size() / 2, st.begin(), st.end()); return all;
}
static std::vector<Item> elmTwig(int seed, const Region& R) {
    Rng g(seed); std::vector<Item> st, lv; Vec3 sc(.31f, .25f, .19f), col(.250f, .365f, .135f);
    auto spray = [&](float x, float y, float dir, float len, int leaves, float ls, float r0) {
        float seg = len / leaves; int side = g.f() < .5f ? 1 : -1; for (int i = 0; i < leaves; ++i) { float nx = x + std::sin(dir) * seg, ny = y + std::cos(dir) * seg; stem(st, x, y, nx, ny, r0 * (1 - .7f * i / leaves), r0 * (1 - .7f * (i + 1) / leaves), sc, i); x = nx; y = ny; dir += side * -.10f + g.r(-.06f, .06f); side = -side; Item t = leafAt(g, kElmLeaf, x, y, dir + side * g.r(.75f, 1.10f), ls * g.r(.8f, 1.12f) * mixf(.80f, 1.05f, i / (float)leaves), col, .05f); t.pitch *= .75f; fit(t, R, .30f); lv.push_back(t); }
        Item t = leafAt(g, kElmLeaf, x, y, dir + g.r(-.15f, .15f), ls * .95f, col * 1.06f, .02f); fit(t, R, .30f); lv.push_back(t);
    };
    float x = 0, y = 0, dir = g.r(-.05f, .05f); int side = 1; for (int i = 0; i < 8; ++i) { float seg = .092f, nx = x + std::sin(dir) * seg, ny = y + std::cos(dir) * seg; stem(st, x, y, nx, ny, mixf(.0042f, .0016f, i / 8.f), mixf(.0042f, .0016f, (i + 1) / 8.f), sc, 90 + i); x = nx; y = ny; dir += g.r(-.08f, .08f) - side * .05f; if (i < 7) spray(x, y, dir + side * g.r(.75f, 1.0f), mixf(.215f, .15f, i / 8.f), 6, .112f, .0018f); { Item q = leafAt(g, kElmLeaf, x, y, dir - side * g.r(.7f, 1.0f), g.r(.095f, .115f), col, .04f); fit(q, R, .30f); lv.push_back(q); } side = -side; }
    spray(x, y, dir, .14f, 5, .100f, .0014f);
    for (size_t i = lv.size(); i > 1; --i) std::swap(lv[i - 1], lv[g.next() % i]); float d = 1; for (Item& t : lv) { t.shade = d; d = std::max(.70f, d - .006f); }
    lv.insert(lv.begin() + lv.size() / 3, st.begin(), st.end()); return lv;
}
static std::vector<Item> locustTwig(int seed, const Region& R) {
    Rng g(seed); std::vector<Item> st, lv; Vec3 sc(.36f, .27f, .18f), col(.405f, .515f, .175f); float x = 0, y = 0, dir = g.r(-.08f, .08f); int side = 1; int n = 9;
    for (int i = 0; i < n; ++i) { float seg = .078f, nx = x + std::sin(dir) * seg, ny = y + std::cos(dir) * seg; stem(st, x, y, nx, ny, mixf(.0036f, .0014f, i / (float)n), mixf(.0036f, .0014f, (i + 1) / (float)n), sc, i); x = nx; y = ny; dir += -side * .16f + g.r(-.08f, .08f); side = -side; int c = i < 1 ? 2 : 3; for (int k = 0; k < c; ++k) { Item t = leafAt(g, kLocustLeaf, x, y, dir + side * (mixf(1.25f, .65f, i / (float)n) + (k ? (k == 1 ? -.55f : -1.6f) : 0)) + g.r(-.2f, .2f), g.r(.165f, .225f), col * g.r(.9f, 1.1f), 0); t.pitch *= .7f; t.roll *= .6f; t.holes = false; fit(t, R, .16f); lv.push_back(t); } }
    Item t = leafAt(g, kLocustLeaf, x, y, dir, .20f, col * 1.05f, 0); t.holes = false; fit(t, R, .16f); lv.push_back(t);
    for (size_t i = lv.size(); i > 1; --i) std::swap(lv[i - 1], lv[g.next() % i]); float d = 1; for (Item& q : lv) { q.shade = d; d = std::max(.75f, d - .015f); } lv.insert(lv.end(), st.begin(), st.end()); return lv;
}
static std::vector<Item> ginkgoTwig(int seed, const Region& R) {
    Rng g(seed); std::vector<Item> st, lv; Vec3 sc(.42f, .37f, .29f), col(.400f, .505f, .180f); float x = 0, y = 0, dir = g.r(-.04f, .04f); int side = 1; int n = 9;
    for (int i = 0; i < n; ++i) { float seg = .078f, nx = x + std::sin(dir) * seg, ny = y + std::cos(dir) * seg; stem(st, x, y, nx, ny, mixf(.0055f, .0024f, i / (float)n), mixf(.0055f, .0024f, (i + 1) / (float)n), sc, i); x = nx; y = ny; dir += g.r(-.05f, .05f); side = -side; float a = dir + side * g.r(.9f, 1.2f), sx = x + std::sin(a) * .014f, sy = y + std::cos(a) * .014f; stem(st, x, y, sx, sy, .0042f, .0036f, sc, 50 + i); int k = 4 + (int)(g.f() * 2.2f); for (int j = 0; j < k; ++j) { float la = a + (j - (k - 1) * .5f) * .62f + g.r(-.2f, .2f), pl = g.r(.040f, .065f), qx = sx + std::sin(la) * pl, qy = sy + std::cos(la) * pl; stem(st, sx, sy, qx, qy, .0011f, .0010f, Vec3(.50f, .54f, .26f), 70 + j); Item t = leafAt(g, kGinkgoLeaf, qx, qy, la + g.r(-.3f, .3f), g.r(.062f, .085f), col, .06f); t.holes = false; t.pitch *= .8f; fit(t, R, .75f); lv.push_back(t); } }
    for (int j = 0; j < 4; ++j) { float la = dir + (j - 1.5f) * .6f, qx = x + std::sin(la) * .03f, qy = y + std::cos(la) * .03f; Item t = leafAt(g, kGinkgoLeaf, qx, qy, la, g.r(.055f, .075f), col * 1.06f, .02f); t.holes = false; fit(t, R, .75f); lv.push_back(t); }
    for (size_t i = lv.size(); i > 1; --i) std::swap(lv[i - 1], lv[g.next() % i]); float d = 1; for (Item& q : lv) { q.shade = d; d = std::max(.74f, d - .006f); } lv.insert(lv.begin() + lv.size() * 2 / 3, st.begin(), st.end()); return lv;
}
static std::vector<Item> oakTwig(int seed, const Region& R) {
    Rng g(seed); std::vector<Item> st, lv; Vec3 sc(.33f, .27f, .19f), col(.265f, .390f, .130f); float x = 0, y = 0, dir = g.r(-.05f, .05f); int side = 1; const int n = 10;
    for (int i = 0; i < n; ++i) {
        float seg = .083f, nx = x + std::sin(dir) * seg, ny = y + std::cos(dir) * seg; stem(st, x, y, nx, ny, mixf(.0044f, .0017f, i / (float)n), mixf(.0044f, .0017f, (i + 1) / (float)n), sc, i); x = nx; y = ny; dir += side * -.09f + g.r(-.06f, .06f); side = -side;
        // short shoots, each with its fan of leaves
        float a = dir + side * g.r(.7f, 1.1f), sl = i < n - 2 ? g.r(.05f, .13f) : .02f, sx = x + std::sin(a) * sl, sy = y + std::cos(a) * sl; stem(st, x, y, sx, sy, .0020f, .0014f, sc, 40 + i);
        int k = i < 1 ? 2 : 3 + (int)(g.f() * 1.6f); for (int j = 0; j < k; ++j) { float la = a + (j - (k - 1) * .5f) * .62f + g.r(-.2f, .2f), pl = g.r(.018f, .038f), qx = sx + std::sin(la) * pl, qy = sy + std::cos(la) * pl; stem(st, sx, sy, qx, qy, .0011f, .0009f, Vec3(.46f, .42f, .20f), 70 + j); Item t = leafAt(g, kOakLeaf, qx, qy, la + g.r(-.2f, .2f), g.r(.115f, .165f), col, .03f); t.pitch *= .85f; fit(t, R, .36f); lv.push_back(t); }
        if (i > 0 && i < n - 1) { float a2 = dir - side * g.r(.6f, 1.2f), pl = g.r(.02f, .05f), qx = x + std::sin(a2) * pl, qy = y + std::cos(a2) * pl; stem(st, x, y, qx, qy, .0012f, .0010f, Vec3(.46f, .42f, .20f), 90 + i); for (int j = 0; j < 2; ++j) { Item t = leafAt(g, kOakLeaf, qx, qy, a2 + (j ? .55f : -.35f) + g.r(-.2f, .2f), g.r(.10f, .145f), col * .96f, 0); fit(t, R, .36f); lv.push_back(t); } }
    }
    for (int j = -2; j <= 2; ++j) { Item t = leafAt(g, kOakLeaf, x, y, dir + j * .5f + g.r(-.12f, .12f), g.r(.10f, .14f), col * 1.07f, .02f); fit(t, R, .36f); lv.push_back(t); }
    for (size_t i = lv.size(); i > 1; --i) std::swap(lv[i - 1], lv[g.next() % i]); float d = 1; for (Item& q : lv) { q.shade = d; d = std::max(.72f, d - .009f); }
    lv.insert(lv.begin() + lv.size() / 2, st.begin(), st.end()); return lv;
}
static std::vector<Item> pearTwig(int seed, const Region& R) {
    Rng g(seed); std::vector<Item> st, lv; Vec3 sc(.33f, .28f, .23f), col(.235f, .385f, .115f); float x = 0, y = 0, dir = g.r(-.04f, .04f); int side = 1; const int n = 10;
    for (int i = 0; i < n; ++i) {
        float seg = .070f, nx = x + std::sin(dir) * seg, ny = y + std::cos(dir) * seg; stem(st, x, y, nx, ny, mixf(.0046f, .0019f, i / (float)n), mixf(.0046f, .0019f, (i + 1) / (float)n), sc, i); x = nx; y = ny; dir += g.r(-.07f, .07f); side = -side;
        for (int w = 0; w < 2; ++w) {
            float a = dir + (w ? -side : side) * g.r(.75f, 1.2f), sl = w ? g.r(.01f, .03f) : g.r(.03f, .08f), sx = x + std::sin(a) * sl, sy = y + std::cos(a) * sl; stem(st, x, y, sx, sy, .0026f, .0019f, sc, 50 + i);
            int k = (w ? 2 : 3) + (int)(g.f() * 2); for (int j = 0; j < k; ++j) { float la = a + (j - (k - 1) * .5f) * .70f + g.r(-.25f, .25f), pl = g.r(.020f, .038f), qx = sx + std::sin(la) * pl, qy = sy + std::cos(la) * pl; stem(st, sx, sy, qx, qy, .0010f, .0008f, Vec3(.46f, .50f, .24f), 70 + j); Item t = leafAt(g, kPearLeaf, qx, qy, la + g.r(-.35f, .35f), g.r(.062f, .088f), col, .02f); fit(t, R, .36f); lv.push_back(t); }
        }
    }
    for (int j = -2; j <= 2; ++j) { Item t = leafAt(g, kPearLeaf, x, y, dir + j * .5f, g.r(.055f, .075f), col * 1.1f, 0); fit(t, R, .36f); lv.push_back(t); }
    for (size_t i = lv.size(); i > 1; --i) std::swap(lv[i - 1], lv[g.next() % i]); float d = 1; for (Item& q : lv) { q.shade = d; d = std::max(.66f, d - .005f); }
    lv.insert(lv.begin() + lv.size() * 2 / 3, st.begin(), st.end()); return lv;
}
// Every leaf of a twig gets a number. The wood keeps none: it neither turns nor falls.
static std::vector<Item> numbered(std::vector<Item> v) { for (size_t i = 0; i < v.size(); ++i) if (v[i].kind != kStem && v[i].kind != kSeedBall) v[i].age = 0, v[i].id = .06f + .94f * hashf(v[i].seed, (int)i, 5); return v; }

// Leaves as they lie when nobody rakes: a square metre that repeats, several deep, the lowest
// dark and wet. The colours are those of a mixed street; whoever lays it tints it.
static std::vector<Item> leafBed(int seed, int count) {
    Rng g(seed); std::vector<Item> v;
    static const Vec3 paint[6] = { Vec3(.50f, .36f, .23f), Vec3(.43f, .30f, .20f), Vec3(.66f, .52f, .25f), Vec3(.60f, .38f, .17f), Vec3(.72f, .60f, .24f), Vec3(.46f, .21f, .15f) };
    static const int kinds[6] = { kPlaneLeaf, kPlaneLeaf, kElmLeaf, kOakLeaf, kPearLeaf, kElmLeaf };
    for (int i = 0; i < count; ++i) {
        const int k = kinds[g.next() % 6]; const float deep = i / (float)count;
        Item t; t.kind = k; t.x = g.r(-.5f, .5f); t.y = g.r(0, 1); t.ang = g.r(-kPi, kPi); t.len = (k == kPlaneLeaf ? .145f : k == kOakLeaf ? .125f : .085f) * g.r(.75f, 1.2f); t.seed = (int)(g.next() & 4095);
        t.pitch = g.r(-.75f, .75f); t.roll = g.r(-.75f, .75f); t.col = paint[std::min(5, (int)(g.f() * g.f() * 7))] * g.r(.82f, 1.15f); t.hue = g.g() * .4f; t.holes = false; t.shade = mixf(1.05f, .42f, std::sqrt(deep)); t.id = .06f + .94f * g.f();
        for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) { Item q = t; q.x += (float)a; q.y += (float)b; float r = q.len * 1.3f; if (q.x > -.5f - r && q.x < .5f + r && q.y > -r && q.y < 1 + r) v.push_back(q); }
    }
    return v;
}
// short dense shoots for the clipped things
static std::vector<Item> shootCluster(int seed, const Region& R, Vec3 col, float leaf, float wid, int shoots, int pairs, int flowers) {
    Rng g(seed); std::vector<Item> st, lv; Vec3 sc(.33f, .27f, .19f);
    for (int s = 0; s < shoots; ++s) { float x = g.r(-.35f, .35f) * R.mw * .45f, y = R.mh * g.r(.0f, .22f), dir = x / R.mw * 2.2f + g.r(-.45f, .45f), len = R.mh * g.r(.50f, .78f), seg = len / pairs; for (int i = 0; i < pairs; ++i) { float nx = x + std::sin(dir) * seg, ny = y + std::cos(dir) * seg; if (ny > R.mh * .93f || std::fabs(nx) > R.mw * .46f) break; stem(st, x, y, nx, ny, .0016f, .0012f, sc, i); x = nx; y = ny; dir += g.r(-.12f, .12f); for (int k = -1; k <= 1; k += 2) { Item t = leafAt(g, kOval, x, y, dir + k * g.r(.65f, 1.15f), leaf * g.r(.75f, 1.15f), col, .04f); t.wid = wid; fit(t, R, wid); lv.push_back(t); } } Item t = leafAt(g, kOval, x, y, dir, leaf * .8f, col * 1.25f, 0); t.hue = .5f; t.wid = wid; fit(t, R, wid); lv.push_back(t); }
    for (size_t i = lv.size(); i > 1; --i) std::swap(lv[i - 1], lv[g.next() % i]);
    float d = 1.06f; for (Item& q : lv) { q.shade = d; d = std::max(.55f, d - .6f / lv.size()); }
    for (int f = 0; f < flowers; ++f) { Item b; b.kind = kBlossom; b.x = g.r(-.36f, .36f) * R.mw; b.y = R.mh * g.r(.22f, .82f); b.len = R.mw * g.r(.085f, .115f); b.ang = g.r(-3, 3); b.pitch = g.r(-.6f, .6f); b.roll = g.r(-.6f, .6f); b.col = Vec3(.93f, .88f, .90f) * g.r(.86f, 1.03f); b.seed = (int)(g.next() & 1023); b.petals = 5; b.wid = .50f; b.par = .12f; b.holes = false; lv.insert(lv.begin() + (g.next() % 6), b); }
    lv.insert(lv.end(), st.begin(), st.end()); return lv;
}
static std::vector<Item> ivyVine(int seed, const Region& R) {
    Rng g(seed); std::vector<Item> st, lv; Vec3 sc(.30f, .24f, .17f), col(.150f, .255f, .115f);
    for (int v = 0; v < 3; ++v) { float x = (v - 1) * R.mw * .22f + g.r(-.03f, .03f), y = .0f, dir = g.r(-.2f, .2f); int n = v == 1 ? 14 : 10, side = 1; for (int i = 0; i < n; ++i) { float seg = R.mh * .062f, nx = x + std::sin(dir) * seg, ny = y + std::cos(dir) * seg; if (ny > R.mh * .9f) break; stem(st, x, y, nx, ny, .0026f, .0022f, sc, i); x = nx; y = ny; dir = clampf(dir + g.r(-.35f, .35f), -.5f, .5f); if (std::fabs(x) > R.mw * .34f) dir = -signf(x) * .3f; side = -side; float a = side * g.r(.6f, 1.4f), px = x + std::sin(a) * .03f, py = y + std::cos(a) * .03f; stem(st, x, y, px, py, .0010f, .0009f, Vec3(.36f, .34f, .18f), 30 + i); Item t = leafAt(g, kIvyLeaf, px, py, a * 1.2f + g.r(-.5f, .5f), g.r(.055f, .090f), col, .02f); t.pitch *= .6f; t.roll *= .6f; fit(t, R, .5f); lv.push_back(t); } }
    for (size_t i = lv.size(); i > 1; --i) std::swap(lv[i - 1], lv[g.next() % i]); float d = 1; for (Item& q : lv) { q.shade = d; d = std::max(.68f, d - .010f); } lv.insert(lv.end(), st.begin(), st.end()); return lv;
}

static Canvas makeLeafSlice(int k) {
    Canvas C; C.colour = Img(LS, LS, 4); C.normal = Img(LS, LS, 3); C.data = Img(LS, LS, 4);
    int H = LS / 2; auto two = [&](float mw) { return std::pair<Region, Region>(Region{ 0, 0, H, LS, mw, mw * 2 }, Region{ H, 0, H, LS, mw, mw * 2 }); };
    auto quad = [&](int i, float m) { return Region{ (i & 1) * H, (i >> 1) * H, H, H, m, m }; };
    switch (k) {
    case sPlane: { auto r = two(.5f); render(C, r.first, numbered(planeTwig(11, r.first, false))); render(C, r.second, numbered(planeTwig(29, r.second, true))); break; }
    case sElm: { auto r = two(.46f); render(C, r.first, numbered(elmTwig(41, r.first))); render(C, r.second, numbered(elmTwig(57, r.second))); break; }
    case sLocust: { auto r = two(.46f); render(C, r.first, numbered(locustTwig(61, r.first))); render(C, r.second, numbered(locustTwig(73, r.second))); break; }
    case sGinkgo: { auto r = two(.40f); render(C, r.first, numbered(ginkgoTwig(81, r.first))); render(C, r.second, numbered(ginkgoTwig(97, r.second))); break; }
    case sOak: { auto r = two(.5f); render(C, r.first, numbered(oakTwig(131, r.first))); render(C, r.second, numbered(oakTwig(149, r.second))); break; }
    case sPear: { auto r = two(.42f); render(C, r.first, numbered(pearTwig(113, r.first))); render(C, r.second, numbered(pearTwig(127, r.second))); break; }
    case sBed: { render(C, Region{ 0, 0, LS, LS, 1.f, 1.f }, leafBed(211, 430)); for (size_t i = 0; i < (size_t)LS * LS; ++i) { float* c = &C.colour.d[i * 4]; if (c[3] < .5f) { c[0] = .10f; c[1] = .075f; c[2] = .055f; } c[3] = 1; } break; }
    case sPrivet: for (int i = 0; i < 4; ++i) { Region r = quad(i, .24f); render(C, r, shootCluster(101 + i * 7, r, Vec3(.225f, .350f, .115f), .046f, .25f, 8, 5, 0)); } break;
    case sAzalea: for (int i = 0; i < 4; ++i) { Region r = quad(i, .26f); render(C, r, shootCluster(151 + i * 7, r, Vec3(.240f, .345f, .150f), .052f, .20f, 8, 5, i < 2 ? 0 : i == 2 ? 4 : 7)); } break;
    case sIvy: { auto r = two(.40f); render(C, r.first, ivyVine(171, r.first)); render(C, r.second, ivyVine(187, r.second)); break; }
    case sFlowers: {
        int q = LS / 4; auto cell = [&](int i) { return Region{ (i & 3) * q, (i >> 2) * q, q, q, 1.f, 1.f }; };
        auto one = [&](int i, std::vector<Item> v) { for (Item& t : v) t.holes = false; render(C, cell(i), v); };
        { Item p; p.kind = kPetal; p.y = .03f; p.len = .94f; p.wid = .36f; p.par = .35f; p.col = Vec3(.95f, .93f, .92f); one(0, { p }); }
        { std::vector<Item> v; Item d; d.kind = kDisc; d.y = .5f; d.len = .13f; d.col = Vec3(.88f, .66f, .10f); v.push_back(d); Rng g(5); for (int r = 0; r < 2; ++r) for (int i = 0; i < 17; ++i) { Item p; p.kind = kPetal; float a = 2 * kPi * (i + r * .5f) / 17 + g.r(-.06f, .06f); p.x = std::sin(a) * .09f; p.y = .5f + std::cos(a) * .09f; p.ang = a; p.len = g.r(.34f, .39f); p.wid = .13f; p.par = .1f; p.col = Vec3(.95f, .95f, .95f) * (r ? .86f : 1.f); p.seed = i + r * 20; v.push_back(p); } one(1, v); }
        { std::vector<Item> v; Rng g(7); for (int i = 0; i < 90; ++i) { float t = i / 90.f, y = .10f + .86f * t, w = .085f * (1 - .6f * t) + .01f; Item p; p.kind = kPetal; p.x = g.r(-w, w); p.y = y; p.ang = p.x / w * 1.1f + g.r(-.3f, .3f); p.len = g.r(.050f, .085f) * (1 - .35f * t); p.wid = .45f; p.par = .1f; p.col = Vec3(.92f, .90f, .95f) * g.r(.6f, 1.05f); p.seed = i; v.push_back(p); } std::reverse(v.begin(), v.end()); stem(v, 0, 0, 0, .9f, .010f, .006f, Vec3(.40f, .45f, .28f), 1); one(2, v); }
        { std::vector<Item> v; Rng g(9); for (int i = 0; i < 46; ++i) { float a = g.r(0, 2 * kPi), r = std::sqrt(g.f()) * .36f; Item b; b.kind = kBlossom; b.x = std::cos(a) * r; b.y = .5f + std::sin(a) * r; b.len = g.r(.095f, .125f); b.petals = 5; b.wid = .5f; b.par = .05f; b.col = Vec3(.95f, .92f, .94f) * mixf(1.05f, .68f, r / .36f); b.seed = i; b.pitch = std::sin(a) * r * -1.7f; b.roll = std::cos(a) * r * 1.7f; v.push_back(b); } std::sort(v.begin(), v.end(), [](const Item& a, const Item& b) { return sqr(a.x) + sqr(a.y - .5f) < sqr(b.x) + sqr(b.y - .5f); }); one(3, v); }
        { std::vector<Item> v; Rng g(13); for (int i = 0; i < 34; ++i) { float t = i / 34.f, y = .14f + .80f * t; Item p; p.kind = kPetal; float sd = (i & 1) ? 1.f : -1.f; p.x = sd * .012f; p.y = y; p.ang = sd * g.r(.5f, 1.1f); p.len = g.r(.11f, .16f) * (1 - .55f * t); p.wid = .26f; p.par = .2f; p.col = Vec3(.93f, .90f, .93f) * g.r(.75f, 1.05f); p.seed = i; v.push_back(p); } std::reverse(v.begin(), v.end()); stem(v, 0, 0, 0, .95f, .010f, .005f, Vec3(.30f, .36f, .20f), 1); one(4, v); }
        { Item b; b.kind = kBlossom; b.y = .5f; b.len = .47f; b.petals = 8; b.wid = .38f; b.par = .15f; b.col = Vec3(.96f, .93f, .95f); one(5, { b }); }
        { std::vector<Item> v; Rng g(17); for (int r = 0; r < 5; ++r) { int n = 8 + r * 4; for (int i = 0; i < n; ++i) { Item p; p.kind = kPetal; float a = 2 * kPi * (i + r * .37f) / n, r0 = .02f + r * .055f; p.x = std::sin(a) * r0; p.y = .5f + std::cos(a) * r0; p.ang = a; p.len = .16f + .025f * r; p.wid = .42f; p.par = .05f; p.col = Vec3(.95f, .92f, .90f) * mixf(.72f, 1.05f, r / 4.f) * g.r(.9f, 1.08f); p.seed = i + r * 40; v.push_back(p); } } one(6, v); }
        { std::vector<Item> v; float A[5] = { 2.5f, -2.5f, 1.15f, -1.15f, 0 }; Item d; d.kind = kDisc; d.y = .47f; d.len = .035f; d.col = Vec3(.90f, .78f, .20f); v.push_back(d); for (int i = 0; i < 3; ++i) { Item p; p.kind = kPetal; float a = i == 0 ? kPi : (i == 1 ? 2.0f : -2.0f); p.x = 0; p.y = .47f; p.ang = a; p.len = .14f; p.wid = .5f; p.col = Vec3(.20f, .10f, .20f); p.seed = 50 + i; v.push_back(p); } for (int i = 0; i < 5; ++i) { Item p; p.kind = kPetal; p.x = 0; p.y = .48f; p.ang = A[i]; p.len = .44f; p.wid = .62f; p.par = .0f; p.col = Vec3(.95f, .92f, .95f) * (i < 2 ? 1.f : .85f); p.seed = i; v.push_back(p); } one(7, v); }
        { Item b; b.kind = kBlade; b.len = .97f; b.y = .01f; b.wid = .24f; b.col = Vec3(.345f, .470f, .300f); one(8, { b }); }
        { Item b; b.kind = kBlade; b.len = .98f; b.y = .01f; b.wid = .075f; b.col = Vec3(.290f, .420f, .180f); one(9, { b }); }
        { Item b; b.kind = kRound; b.len = .96f; b.y = .02f; b.col = Vec3(.300f, .425f, .170f); one(10, { b }); }
        { std::vector<Item> v; Rng g(23); for (int i = 0; i < 36; ++i) { float y = .04f + i * .022f, sd = (i & 1) ? 1.f : -1.f; Item b; b.kind = kBlade; b.y = y; b.ang = sd * g.r(.25f, .75f); b.len = g.r(.17f, .25f); b.wid = .085f; b.col = Vec3(.43f, .50f, .40f) * g.r(.85f, 1.12f); b.seed = i; v.push_back(b); } stem(v, 0, 0, 0, .9f, .008f, .005f, Vec3(.42f, .45f, .30f), 1); one(11, v); }
        { Item b; b.kind = kHeart; b.len = .95f; b.y = .02f; b.wid = .34f; b.col = Vec3(.280f, .430f, .190f); one(12, { b }); }
        { Item b; b.kind = kFern; b.len = .96f; b.y = .02f; b.col = Vec3(.285f, .430f, .150f); one(13, { b }); }
        { std::vector<Item> v; Rng g(31); for (int i = 0; i < 18; ++i) { float y = .06f + i * .045f, sd = (i & 1) ? 1.f : -1.f; Item b; b.kind = kElmLeaf; b.y = y; b.ang = sd * g.r(.6f, 1.0f); b.len = g.r(.22f, .30f); b.col = Vec3(.275f, .400f, .170f) * g.r(.85f, 1.1f); b.seed = i; v.push_back(b); } stem(v, 0, 0, 0, .9f, .010f, .006f, Vec3(.36f, .42f, .22f), 1); one(14, v); }
        { Item b; b.kind = kOval; b.len = .9f; b.y = .05f; b.wid = .24f; b.col = Vec3(.36f, .47f, .22f); one(15, { b }); }
        break; }
    case sGrass: {
        // eight vertical strips; the geometry tapers the blades, so the first six are filled edge to edge
        int q = LS / 8; const Vec3 base[8] = { Vec3(.300f, .430f, .150f), Vec3(.360f, .470f, .180f), Vec3(.255f, .385f, .140f), Vec3(.640f, .560f, .340f), Vec3(.470f, .500f, .290f), Vec3(.330f, .430f, .170f), Vec3(.360f, .430f, .210f), Vec3(.590f, .510f, .330f) };
        par(LS, [&](int y) { for (int x = 0; x < LS; ++x) {
            int s = x / q; float u = (x - s * q + .5f) / q, v = 1 - (y + .5f) / LS; float* c = C.colour.px(x, y); float* n = C.normal.px(x, y); float* d = C.data.px(x, y);
            float rib = std::sin(u * 2 * kPi * 7), st = noise3(Vec3(u * 18, v * 3, s * 7.f)), st2 = noise3(Vec3(u * 60, v * 10, s * 3.f)), mid = 1 - sst(.0f, .07f, std::fabs(u - .5f));
            Vec3 k = base[s] * (1 + .10f * rib + .20f * st + .10f * st2); k = mixv(k, k * Vec3(.62f, .70f, .55f), sst(.35f, .0f, v)); if (s < 3 || s == 5) { k = mixv(k, Vec3(.60f, .55f, .28f), sst(.72f, 1.f, v + .18f * st) * .75f); k = mixv(k, base[s] * 1.35f, mid * .4f); } if (s == 4) k = mixv(k, Vec3(.66f, .60f, .42f), sst(.45f, .95f, v + .2f * st));
            float sp = sst(.42f, .55f, noise3(Vec3(u * 9, v * 40, s * 11.f))); k = mixv(k, Vec3(.40f, .30f, .17f), sp * .4f);
            c[0] = clampf(k.x, .02f, .95f); c[1] = clampf(k.y, .02f, .95f); c[2] = clampf(k.z, .02f, .95f); c[3] = 1; float nx = std::cos(u * 2 * kPi * 7) * -.22f + (u - .5f) * .9f; float l = 1 / std::sqrt(1 + nx * nx); n[0] = nx * l; n[1] = 0; n[2] = l; d[0] = .50f + .08f * st2; d[1] = s == 3 ? .35f : .70f; d[2] = mixf(.45f, 1.f, sst(0, .4f, v)); d[3] = 0;
            if (s == 6) {            // cattail: stalk, brown head, spike
                float X = (u - .5f), w = v > .60f && v < .90f ? .34f * std::pow(std::max(0.f, 1 - std::pow(std::fabs((v - .75f) / .15f), 6.f)), .5f) : v >= .90f ? .05f * (1 - (v - .9f) / .1f) : .085f; bool head = v > .60f && v < .90f; float r = std::fabs(X) / std::max(w, .001f); c[3] = saturate((w - std::fabs(X)) * q + .5f); if (head) { Vec3 h = Vec3(.30f, .175f, .095f) * (1 + .28f * noise3(Vec3(u * 120, v * 900, 1)) + .15f * st); c[0] = h.x; c[1] = h.y; c[2] = h.z; d[0] = .95f; d[1] = 0; } float z = std::sqrt(std::max(0.f, 1 - r * r)); n[0] = clampf(signf(X) * r, -.9f, .9f); n[1] = 0; n[2] = std::max(z, .3f); }
            if (s == 7) {            // feathery panicle
                float X = (u - .5f) * 2, w = v < .25f ? .05f : .85f * std::sin(kPi * saturate((v - .22f) / .80f)) * .9f; float f = noise3(Vec3(u * 16 + v * 10, v * 26, 5)) + .6f * noise3(Vec3(u * 44, v * 60 + u * 30, 9)); float a = w - std::fabs(X) + .45f * f - .12f; if (v < .25f) a = .06f - std::fabs(X); c[3] = saturate(a * 9 + .5f); Vec3 h = Vec3(.62f, .54f, .36f) * (1 + .4f * f); c[0] = clampf(h.x, .05f, .95f); c[1] = clampf(h.y, .05f, .95f); c[2] = clampf(h.z, .05f, .95f); d[0] = .9f; d[1] = .6f; }
        } });
        break; }
    case sLitter: {
        int q = LS / 4; auto cell = [&](int i, float m) { return Region{ (i & 3) * q, (i >> 2) * q, q, q, m, m }; };
        // grey ones: the colour comes with the leaf (TreeKinds.h says which cells are whose)
        auto one = [&](int i, int kind, float age, float len, int seed) { Region r = cell(i, 1.f); Item t; t.kind = kind; t.y = kind == kPlaneLeaf ? .22f : .06f; t.len = len; t.grey = true; t.age = age; t.seed = seed; t.pitch = .12f; t.roll = -.1f; std::vector<Item> v = { t }; stem(v, .02f, .01f, 0, t.y, .010f, .008f, Vec3(.50f, .47f, .42f), 2); render(C, r, v); };
        one(0, kPlaneLeaf, .10f, .72f, 3); one(1, kPlaneLeaf, .45f, .72f, 5); one(2, kPlaneLeaf, .75f, .72f, 8); one(15, kPlaneLeaf, .30f, .70f, 21);
        one(3, kOakLeaf, .25f, .90f, 4); one(12, kOakLeaf, .65f, .90f, 17); one(4, kElmLeaf, .20f, .90f, 9); one(5, kElmLeaf, .60f, .90f, 12);
        one(6, kGinkgoLeaf, .05f, .60f, 2); one(7, kGinkgoLeaf, .35f, .60f, 6); one(10, kLocustLeaf, 0, .92f, 3); one(11, kLocustLeaf, 0, .92f, 7);
        one(13, kPearLeaf, .15f, .90f, 6); one(14, kPearLeaf, .55f, .90f, 14);
        { Region r = cell(9, 1.f); std::vector<Item> v; stem(v, -.35f, .1f, .05f, .5f, .016f, .012f, Vec3(.34f, .26f, .18f), 1); stem(v, .05f, .5f, .38f, .85f, .012f, .006f, Vec3(.34f, .26f, .18f), 2); stem(v, .05f, .5f, -.2f, .85f, .008f, .004f, Vec3(.34f, .26f, .18f), 3); render(C, r, v); }
        { Region r = cell(8, 1.f); Item b; b.kind = kSeedBall; b.y = .5f; b.len = .42f; b.col = Vec3(.46f, .36f, .20f); std::vector<Item> v = { b }; render(C, r, v); }
        break; }
    }
    Canvas O; O.colour = halfAlpha(C.colour); dilate(O.colour);
    // normals and data follow the same coverage so the rim texels are the leaf's own
    { Img t(LS, LS, 8); for (size_t i = 0; i < (size_t)LS * LS; ++i) { float* p = &t.d[i * 8]; p[0] = C.normal.d[i * 3]; p[1] = C.normal.d[i * 3 + 1]; p[2] = C.normal.d[i * 3 + 2]; p[3] = C.colour.d[i * 4 + 3]; for (int c = 0; c < 4; ++c) p[4 + c] = C.data.d[i * 4 + c]; }
      t = halfAlpha(t); dilate(t); O.normal = Img(LN, LN, 3); O.data = Img(LN, LN, 4); for (size_t i = 0; i < (size_t)LN * LN; ++i) { const float* p = &t.d[i * 8]; for (int c = 0; c < 3; ++c) O.normal.d[i * 3 + c] = p[c]; for (int c = 0; c < 4; ++c) O.data.d[i * 4 + c] = p[4 + c]; } }
    return O;
}
