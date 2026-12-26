// bark.h - the tiling bark, wood, iron and mulch sets. A tile is 0.75 x 1.5 m.
// Every set is painted as layers of height first; colour, roughness, normal and
// occlusion all follow from where a texel sits in that stack.
#pragma once
#include "util.h"

static const int BW = 1024, BH = 2048;
static const float kTileU = .75f, kTileV = 1.5f;
enum { bPlane = 0, bElm, bLocust, bGinkgo, bWood, bIron, bMulch, bCount };
static const char* kBarkName[bCount] = { "london_plane", "elm", "honey_locust", "ginkgo", "stake_wood", "cast_iron", "mulch" };

struct BarkTexel { Vec3 c; float h = 0, r = .9f, ao = 1; };       // h in metres
struct BarkSet { Img colour, normal, data; };                       // data: roughness, ao, height 0..1

static BarkTexel paintPlane(float x, float y) {
    BarkTexel t;
    float wx = pf(x * 5, y * 10, 5, 10, 11, 4) * .055f + pf(x * 24, y * 48, 24, 48, 12, 2) * .008f;
    float wy = pf(x * 5, y * 10, 5, 10, 21, 4) * .045f + pf(x * 24, y * 48, 24, 48, 22, 2) * .006f;
    float X = x + wx, Y = y + wy;
    Cell a = pw(X * 8, Y * 13, 8, 13, 31), b = pw(X * 19, Y * 30, 19, 30, 33), d = pw(X * 47, Y * 70, 47, 70, 35);
    float lf = pf(x * 2, y * 4, 2, 4, 41, 3), clump = pf(x * 4, y * 5, 4, 5, 45, 2);
    float A = .50f + .62f * lf + .34f * clump + .40f * (idf(a.id, 1) - .5f) + .20f * (idf(b.id, 1) - .5f) + .06f * (idf(d.id, 1) - .5f);
    float edgeA = a.f2 - a.f1;
    int layer = A < .30f ? 0 : A < .47f ? 1 : A < .68f ? 2 : 3;
    static const Vec3 col[4] = { Vec3(.765f, .735f, .600f), Vec3(.545f, .540f, .425f), Vec3(.515f, .480f, .405f), Vec3(.370f, .325f, .270f) };
    float sub = saturate((A - (layer == 0 ? .10f : layer == 1 ? .30f : layer == 2 ? .47f : .68f)) / .20f);
    t.c = col[layer]; if (layer < 3) t.c = mixv(t.c, col[layer + 1], .28f * sub);
    t.c = t.c * (1 + .13f * (idf(a.id, 2) - .5f) + .10f * (idf(b.id, 3) - .5f));
    float f1 = pf(x * 36, y * 60, 36, 60, 51, 4), f2 = pf(x * 90, y * 150, 90, 150, 53, 3), green = pf(x * 3, y * 5, 3, 5, 57, 3);
    t.c = t.c * (1 + .17f * f1 + .16f * f2);
    if (layer == 1) t.c = mixv(t.c, Vec3(.45f, .48f, .33f), saturate(.40f * green + .10f));
    if (layer == 0) t.c = mixv(t.c, Vec3(.72f, .66f, .46f), saturate(.5f + f1) * .30f);
    t.h = layer * .0013f + .0007f * lf + .0005f * f1 + (layer >= 2 ? .0006f : .00018f) * f2;
    // old bark checks into small scales, vertical first
    if (layer >= 2) {
        float k = (layer == 3 ? 1.f : .40f), e1 = d.f2 - d.f1, e2 = b.f2 - b.f1; float open = sst(-.25f, .35f, pf(x * 11, y * 17, 11, 17, 65, 2));
        float c1 = (1 - sst(.015f, .11f, e1 + .04f * f2)) * k * open, c2 = (1 - sst(.01f, .06f, e2 + .03f * f2)) * k, c = std::max(c1, c2);
        t.h += k * (.0007f * (idf(d.id, 4) - .5f) + .0005f * sst(.0f, .30f, e1)) - .0011f * c; t.c = t.c * (1 - .40f * c) * (1 + k * .14f * (idf(d.id, 5) - .5f));
        float curl = sst(.10f, .02f, edgeA) * .5f; t.h += .0005f * curl; t.c = mixv(t.c, Vec3(.60f, .56f, .48f), curl * .20f);
    }
    // the dark line where a plate broke away
    float rim = sst(.030f, .0f, edgeA + .02f * f2) * (layer >= 1 ? .45f : .15f); t.c = t.c * (1 - .28f * rim); t.h -= .0003f * rim;
    // lenticels
    Cell l = pw(x * 60, y * 190, 60, 190, 71, 1); float le = (idf(l.id, 1) > .90f ? 1 : 0) * sst(.30f, .10f, l.f1) * sst(-.1f, .2f, f1); t.c = t.c * (1 - .20f * le); t.h += .0003f * le;
    float st = sst(.18f, .45f, pf(x * 7, y * 3, 7, 3, 81, 4)); t.c = mixv(t.c, Vec3(.30f, .27f, .22f), st * .30f);    // run-off stains
    t.r = .80f + .06f * layer * .5f + .08f * f2; if (layer == 0) t.r = .70f;
    return t;
}
static BarkTexel paintElm(float x, float y) {
    BarkTexel t;
    float w1 = pf(x * 3, y * 4, 3, 4, 101, 3), w2 = pf(x * 9, y * 9, 9, 9, 103, 3), w3 = pf(x * 4, y * 3, 4, 3, 105, 2);
    float a = std::sin(2 * kPi * (6 * x + 2 * y) + 5.2f * w1 + 1.7f * w2), b = std::sin(2 * kPi * (7 * x - 2 * y) + 5.0f * w3 + 1.8f * w2);
    float da = .55f + .75f * pf(x * 5, y * 4, 5, 4, 107, 2), db = .55f + .75f * pf(x * 5, y * 4, 5, 4, 109, 2);
    float fa = (1 - sst(.10f, .52f, std::fabs(a))) * saturate(da + .15f), fb = (1 - sst(.10f, .52f, std::fabs(b))) * saturate(db + .15f);
    float fur = std::max(fa, fb), fine = pf(x * 42, y * 34, 42, 34, 113, 4), grit = pf(x * 120, y * 200, 120, 200, 115, 2);
    float crk = 1 - sst(.02f, .13f, std::fabs(pn(x * 30 + w2 * 1.2f, y * 13, 30, 13, 117)));
    float brk = 1 - sst(.02f, .10f, std::fabs(pn(x * 15 + w2, y * 34 + w2 * 1.2f, 15, 34, 119)));
    float top = 1 - fur;
    t.h = .0125f * std::pow(top, .75f) + .0016f * fine + .0004f * grit - top * (.0026f * crk + .0020f * brk);
    float n = pf(x * 4, y * 6, 4, 6, 121, 3);
    Vec3 ridge = mixv(Vec3(.465f, .425f, .370f), Vec3(.520f, .495f, .450f), saturate(.5f + n)), deep(.185f, .150f, .118f);
    t.c = mixv(deep, ridge, sst(.02f, .62f, top)); t.c = t.c * (1 + .24f * fine + .16f * grit); t.c = t.c * (1 - top * (.34f * crk + .28f * brk));
    t.c = mixv(t.c, Vec3(.43f, .31f, .22f), .30f * sst(.2f, .55f, fur) * saturate(.5f + fine));            // fresh reddish inside
    float li = sst(.16f, .30f, pf(x * 11, y * 18, 11, 18, 123, 4)) * sst(.4f, .8f, top); t.c = mixv(t.c, Vec3(.56f, .58f, .50f), li * .40f);
    float al = sst(.05f, .35f, pf(x * 2, y * 3, 2, 3, 125, 3)); t.c = mixv(t.c, t.c * Vec3(.86f, .94f, .74f), al * .45f);
    t.r = .93f + .05f * grit; return t;
}
static BarkTexel paintLocust(float x, float y) {
    // Long plates with furrows between them that open and close, broken across here and there,
    // one edge of a plate lifting off. Never a net: a furrow runs up the stem, a break does not.
    BarkTexel t;
    float w = pf(x * 4, y * 3, 4, 3, 201, 3), w2 = pf(x * 17, y * 13, 17, 13, 203, 3), fine = pf(x * 44, y * 26, 44, 26, 215, 4), grit = pf(x * 110, y * 160, 110, 160, 217, 2), lines = pf(x * 60, y * 9, 60, 9, 219, 3);
    float a = pn(x * 11 + 1.3f * w + .22f * w2, y * 3 + .25f * w2, 11, 3, 207), b = pn(x * 23 + 1.1f * w + .30f * w2, y * 7 + .3f * w2, 23, 7, 209);
    float open = saturate(.55f + 1.5f * pn(x * 6, y * 5, 6, 5, 211));
    float fa = (1 - sst(.03f, .20f, std::fabs(a))) * mixf(.35f, 1.f, open), fb = (1 - sst(.02f, .13f, std::fabs(b))) * .42f * saturate(1.2f - open), fur = std::max(fa, fb);
    Cell c = pw(x * 8 + .8f * w + .16f * w2, y * 7 + .5f * w + .30f * w2, 8, 7, 213, .95f); float brk = (1 - sst(.01f, .07f, c.f2 - c.f1)) * sst(.30f, .8f, idf(c.id, 5)) * (1 - fur) * .55f;
    float curl = sst(.34f, .14f, a) * sst(.05f, .15f, a) * open;
    t.h = .0095f * std::pow(1 - fur, .8f) + .0022f * idf(c.id, 3) + .0034f * curl + .0012f * fine + .0008f * lines + .0004f * grit - .0030f * brk;
    Vec3 base = mixv(Vec3(.420f, .385f, .340f), Vec3(.350f, .315f, .272f), saturate(.5f + .8f * w + .3f * (idf(c.id, 2) - .5f)));
    t.c = base * (1 + .20f * fine + .14f * grit + .12f * lines); t.c = mixv(t.c, Vec3(.50f, .475f, .435f), curl * .34f);
    t.c = mixv(t.c, Vec3(.195f, .150f, .118f), saturate(fur * .92f + brk) * .80f);
    t.c = mixv(t.c, Vec3(.40f, .285f, .205f), sst(.35f, .7f, fur) * (1 - sst(.75f, .95f, fur)) * .30f);      // reddish where it has just opened
    float li = sst(.18f, .34f, pf(x * 9, y * 14, 9, 14, 223, 4)) * (1 - fur); t.c = mixv(t.c, Vec3(.52f, .55f, .47f), li * .32f);
    t.r = .88f + .06f * fine; return t;
}
static BarkTexel paintGinkgo(float x, float y) {
    BarkTexel t;
    float w = pf(x * 4, y * 5, 4, 5, 301, 3), fine = pf(x * 46, y * 28, 46, 28, 303, 4), grit = pf(x * 130, y * 180, 130, 180, 305, 2);
    float a = pn(x * 13 + 1.4f * w, y * 5, 13, 5, 307), b = pn(x * 29 + 1.2f * w, y * 11, 29, 11, 309);
    float fa = (1 - sst(.02f, .11f, std::fabs(a))) * saturate(.6f + 1.2f * pn(x * 5, y * 3, 5, 3, 311)), fb = (1 - sst(.02f, .14f, std::fabs(b))) * .55f, f = std::max(fa, fb);
    t.h = -.0048f * f + .0010f * fine + .0004f * grit + .0012f * w;
    t.c = mixv(Vec3(.535f, .490f, .425f), Vec3(.455f, .415f, .355f), saturate(.5f + w)) * (1 + .20f * fine + .14f * grit);
    t.c = mixv(t.c, Vec3(.25f, .205f, .165f), f * .72f); t.r = .90f; return t;
}
static BarkTexel paintWood(float x, float y) {
    BarkTexel t;
    float w = pf(x * 2, y * 2, 2, 2, 401, 2), g = std::sin(2 * kPi * (14 * x) + 4 * w + 1.4f * pf(x * 6, y * 3, 6, 3, 403, 2)), fib = pf(x * 220, y * 6, 220, 6, 405, 3);
    float crk = (1 - sst(.004f, .03f, std::fabs(pn(x * 16, y * 2, 16, 2, 407)))) * sst(.0f, .3f, pn(x * 8, y * 3, 8, 3, 409));
    t.h = .0004f * g + .0006f * fib - .004f * crk; float gr = saturate(.45f + .8f * pf(x * 3, y * 4, 3, 4, 411, 3));
    t.c = mixv(Vec3(.56f, .43f, .29f), Vec3(.52f, .49f, .44f), gr) * (1 + .10f * g + .22f * fib); t.c = t.c * (1 - .6f * crk);
    float dirt = sst(.1f, .4f, pf(x * 7, y * 9, 7, 9, 413, 4)); t.c = mixv(t.c, Vec3(.31f, .26f, .20f), dirt * .35f); t.r = .84f; return t;
}
static BarkTexel paintIron(float x, float y) {
    BarkTexel t;
    float n = pf(x * 40, y * 80, 40, 80, 501, 4), g = pf(x * 150, y * 300, 150, 300, 503, 2), big = pf(x * 6, y * 12, 6, 12, 505, 4);
    t.c = Vec3(.155f, .150f, .148f) * (1 + .3f * n + .2f * g); t.h = .0005f * n + .0003f * g; t.r = .58f + .12f * n;
    float ru = sst(.06f, .26f, big + .25f * n); t.c = mixv(t.c, mixv(Vec3(.355f, .205f, .115f), Vec3(.24f, .135f, .085f), saturate(.5f + g * 1.5f)), ru * .85f); t.r = mixf(t.r, .92f, ru); t.h += .0005f * ru * (.5f + n); return t;
}
static BarkTexel paintMulch(float x, float y) {
    // wood chips: a handful of rotated slabs per cell, the highest one wins
    BarkTexel t; float best = -1e9f; Vec3 bc(.13f, .10f, .075f); float bh = -.006f, br = 1; float n0 = pf(x * 60, y * 120, 60, 120, 601, 3); bc = bc * (1 + .5f * n0); bh += .002f * n0; best = -1;
    for (int L = 0; L < 3; ++L) {
        int nx = L == 0 ? 26 : L == 1 ? 18 : 14, ny = nx * 2; float gx = x * nx, gy = y * ny; int ix = (int)std::floor(gx), iy = (int)std::floor(gy);
        for (int j = -2; j <= 2; ++j) for (int i = -2; i <= 2; ++i) {
            int a = wrapi(ix + i, nx), b = wrapi(iy + j, ny); float h1 = hashf(a, b, 611 + L), h2 = hashf(a, b, 621 + L), h3 = hashf(a, b, 631 + L), h4 = hashf(a, b, 641 + L), h5 = hashf(a, b, 651 + L);
            if (h5 < .12f + .10f * L) continue;
            float dx = (gx - (ix + i + h1)) / nx * kTileU, dy = (gy - (iy + j + h2)) / ny * kTileV, an = h3 * 2 * kPi, ca = std::cos(an), sa = std::sin(an);
            float u = dx * ca + dy * sa, v = -dx * sa + dy * ca, hl = .010f + .020f * h4, hw = .0035f + .0060f * hashf(a, b, 661 + L);
            u += .004f * std::sin(v * 260 + h1 * 9); float k = std::max(std::fabs(u) / hl, std::fabs(v) / hw); if (k > 1) continue;
            float z = L * .0028f + h5 * .0024f + .0012f * std::sin(u / hl * 1.5f + h2 * 6) + (h1 - .5f) * u * .10f + (h2 - .5f) * v * .35f; if (z <= best) continue;
            best = z; float fib = noise3(Vec3(u * 90, v * 1400, h3 * 50)); Vec3 c = mixv(Vec3(.335f, .225f, .145f), Vec3(.46f, .37f, .28f), h4 * h4); if (h1 > .8f) c = Vec3(.23f, .16f, .115f);
            bc = c * (1 + .30f * fib) * (1 - .35f * sst(.7f, 1.f, k)); bh = z + .0005f * fib - .0008f * sst(.75f, 1.f, k); br = .9f;
        }
    }
    t.c = bc; t.h = bh; t.r = br; return t;
}

static BarkSet makeBark(int k) {
    int W = BW, H = BH; std::vector<BarkTexel> T((size_t)W * H);
    par(H, [&](int y) { for (int x = 0; x < W; ++x) { float u = (x + .5f) / W, v = (y + .5f) / H; BarkTexel t; switch (k) { case bPlane: t = paintPlane(u, v); break; case bElm: t = paintElm(u, v); break; case bLocust: t = paintLocust(u, v); break; case bGinkgo: t = paintGinkgo(u, v); break; case bWood: t = paintWood(u, v); break; case bIron: t = paintIron(u, v); break; default: t = paintMulch(u, v); } T[(size_t)y * W + x] = t; } });
    auto at = [&](const std::vector<float>& a, int x, int y) { return a[(size_t)wrapi(y, H) * W + wrapi(x, W)]; };
    std::vector<float> h((size_t)W * H); for (size_t i = 0; i < h.size(); ++i) h[i] = T[i].h;
    { std::vector<float> s = h; par(H, [&](int y) { for (int x = 0; x < W; ++x) { float a = 0; for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) a += at(s, x + i, y + j) * (i || j ? (i && j ? 1 : 2) : 4); h[(size_t)y * W + x] = a / 16; } }); }
    // cavity at three scales
    std::vector<float> ao((size_t)W * H, 1);
    for (int L = 0; L < 3; ++L) {
        int R = L == 0 ? 4 : L == 1 ? 12 : 32; std::vector<float> a((size_t)W * H), b((size_t)W * H);
        par(H, [&](int y) { double s = 0; for (int x = -R; x <= R; ++x) s += at(h, x, y); for (int x = 0; x < W; ++x) { a[(size_t)y * W + x] = (float)(s / (2 * R + 1)); s += at(h, x + R + 1, y) - at(h, x - R, y); } });
        par(W, [&](int x) { double s = 0; for (int y = -R; y <= R; ++y) s += at(a, x, y); for (int y = 0; y < H; ++y) { b[(size_t)y * W + x] = (float)(s / (2 * R + 1)); s += at(a, x, y + R + 1) - at(a, x, y - R); } });
        float px = kTileU / W, k2 = 1.f / (R * px * .55f);
        for (size_t i = 0; i < ao.size(); ++i) ao[i] *= 1 - .62f * saturate((b[i] - h[i]) * k2);
    }
    float lo = 1e9f, hi = -1e9f; for (float v : h) { lo = std::min(lo, v); hi = std::max(hi, v); }
    BarkSet s; s.colour = Img(W, H, 3); s.normal = Img(W, H, 3); s.data = Img(W, H, 3);
    float sx = kTileU / W, sy = kTileV / H;
    par(H, [&](int y) { for (int x = 0; x < W; ++x) {
        size_t o = (size_t)y * W + x; const BarkTexel& t = T[o]; float gx = (at(h, x + 1, y) - at(h, x - 1, y)) / (2 * sx), gy = (at(h, x, y + 1) - at(h, x, y - 1)) / (2 * sy);
        gx = clampf(gx, -2.2f, 2.2f); gy = clampf(gy, -2.2f, 2.2f); float il = 1 / std::sqrt(1 + gx * gx + gy * gy); float* n = s.normal.px(x, y); n[0] = -gx * il; n[1] = -gy * il; n[2] = il;
        float a = saturate(ao[o] * t.ao); float* c = s.colour.px(x, y); Vec3 cc = t.c * mixf(.72f, 1.f, a); c[0] = clampf(cc.x, .02f, .95f); c[1] = clampf(cc.y, .02f, .95f); c[2] = clampf(cc.z, .02f, .95f);
        float* d = s.data.px(x, y); d[0] = clampf(t.r, .05f, 1.f); d[1] = a; d[2] = saturate((h[o] - lo) / std::max(1e-6f, hi - lo));
    } });
    return s;
}
