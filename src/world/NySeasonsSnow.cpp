// Snow after it has fallen: what the ploughs heap along the kerbs, what lies on things, what
// melts and freezes at the eaves, and what children make of it. The even cover on the
// ground itself is the weather's (Weather::snowCover); here is only what has a shape.
//
// Everything in these layers comes and goes by degrees: the whole patch is lowered into
// the ground or into the thing it lies on (SeasonPatch::drop), so no maker may leave
// something floating that would show when it is sunk.
#include "NySeasonsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
const Vec3 kDirty(.42f, .41f, .39f), kGrit(.16f, .15f, .14f);

// x along the kerb, z from the gutter (0) to the pavement (size.z), size.y high. The road
// side is a cut face, grey and gritty to the height a wheel throws; the top is still white.
void kerbRidge(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.x, y = p.size.y, z = p.size.z;
    SimpleMeshData& m = k[S::Plaster];
    const int n = std::max(3, (int)(h * 2.0f / (k.rough ? 1.9f : 1.15f)));
    Vec3 was[6], now[6];
    float body = pick(rng, .7f, 1.0f);
    for (int i = 0; i <= n; ++i) {
        const float x = -h + 2 * h * (float)i / (float)n, end = saturate(std::min((float)i, (float)(n - i)) * .42f + .06f);
        body = clampf(body + pick(rng, -.26f, .26f), .55f, 1.12f);
        const float t = y * body * end, w = z * (.80f + .20f * body);
        now[0] = Vec3(x, -.02f, pick(rng, -.05f, .05f));
        now[1] = Vec3(x, t * .52f, z * .11f + pick(rng, -.03f, .03f));
        now[2] = Vec3(x + pick(rng, -.08f, .08f), t * pick(rng, .92f, 1.08f), w * .34f);
        now[3] = Vec3(x + pick(rng, -.08f, .08f), t * pick(rng, .78f, .98f), w * .58f);
        now[4] = Vec3(x, t * .36f, w * .84f);
        now[5] = Vec3(x, -.02f, w * pick(rng, .95f, 1.05f));
        static const float dirt[5] = { 1.0f, .62f, .10f, .05f, .16f };
        if (i) for (int j = 0; j < 5; ++j) {
            const float d = saturate(dirt[j] * pick(rng, .65f, 1.2f)); const Vec3 c = lerp(kSnow, kDirty, d) * pick(rng, .95f, 1.04f);
            const Vec3 out(0, .6f, j < 2 ? -1.0f : j == 2 ? .2f : 1.0f);
            k.sheet(m, out, was[j], now[j], now[j + 1], was[j + 1], c);
        }
        for (int j = 0; j < 6; ++j) was[j] = now[j];
    }
    for (int i = 0; i < (int)(h * 1.3f); ++i) {                    // lumps the plough has turned over, and grit
        const bool lump = i % 3 == 0;
        const float x = pick(rng, -h * .92f, h * .92f), s = lump ? pick(rng, .06f, .15f) : pick(rng, .015f, .035f),
                    zz = lump ? pick(rng, -.10f, z * .8f) : pick(rng, 0, z * .30f);
        const float on = lump ? (zz < .05f ? 0.0f : y * .45f) : y * .3f * rnd(rng);
        k.ball(m, x, on + s * .3f, zz, s, s * .75f, s, lump ? lerp(kSnow, kDirty, rnd(rng) * .5f) : kGrit, 3, 6);
    }
}
void cornerHeap(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Where two ploughs meet: a small mountain, with somebody's shovel in it.
    const float r = p.size.x, y = p.size.y; SimpleMeshData& m = k[S::Plaster];
    heap(k, m, Vec3(0, -.03f, 0), r, r * .82f, y, lerp(kSnow, kDirty, .18f), rng, 11, 5, .34f);
    heap(k, m, Vec3(r * .55f, -.03f, r * .15f), r * .62f, r * .55f, y * .60f, kSnow, rng, 9, 3, .4f);
    heap(k, m, Vec3(-r * .50f, -.03f, -r * .30f), r * .60f, r * .50f, y * .48f, kDirty * 1.3f, rng, 9, 3, .4f);
    for (int i = 0; i < 12; ++i) {
        const Vec3 c = circle(rnd(rng) * 6.28f, r * pick(rng, .65f, 1.0f));
        const float s = pick(rng, .06f, .16f);
        k.ball(m, c.x, s * .3f, c.z * .8f, s, s * .7f, s, lerp(kSnow, kDirty, rnd(rng)), 3, 6);
    }
    if (p.seed & 1) {
        const Vec3 a(r * .25f, y * .70f, r * .35f), b = a + Vec3(.22f, 1.02f, .20f);
        k.pipe(k[S::Wood], a, b, .016f, kWood, 5);
        k.pipe(k[S::Plaster], b - Vec3(.07f, 0, 0), b + Vec3(.07f, 0, 0), .018f, Vec3(.50f, .06f, .05f), 5);
        k.sheet(k[S::Metal], Vec3(0, .3f, 1), a + Vec3(-.17f, .10f, 0), a + Vec3(.17f, .10f, 0), a + Vec3(.15f, -.32f, -.08f),
                a + Vec3(-.15f, -.32f, -.08f), Vec3(.05f, .15f, .40f), true);
    }
    if (p.seed & 6) k.solid(0, .28f * y, 0, r * .52f, .28f * y, r * .42f, Surface::Stone);
}
// Against a wall, x along it, z out of it. Left where nobody walks.
void wallDrift(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    lie(k, k[S::Plaster], { -p.size.x, p.size.x, 0, p.size.z, -.01f, p.size.y, .0f, .55f, .45f, 4, kSnow, 1 }, rng);
}
void stepSnow(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // The stoop is swept down the middle and left white at the sides, under the railings.
    SimpleMeshData& m = k[S::Plaster];
    for (int i = 0; i < 4; ++i) {
        const float y = .76f - .19f * (float)i, z0 = i ? .97f + .36f * (float)(i - 1) + .05f : .14f, z1 = i ? z0 + .30f : .92f;
        for (float e : { -1.0f, 1.0f }) {
            const float w = pick(rng, .26f, .46f);
            lie(k, m, { e > 0 ? 1.13f - w : -1.13f, e > 0 ? 1.13f : -1.13f + w, z0, z1, y, .075f + .03f * rnd(rng), .5f, .2f, .4f, 3, kSnow, 0 },
                rng);
        }
        if ((p.seed >> i) & 1) lie(k, m, { -.60f, .55f, z1 - .10f, z1, y, .022f, .5f, .28f, .7f, 2, kSnow * .93f, 1 }, rng);
    }
    for (float e : { -1.0f, 1.0f }) {
        lie(k, m, { e * 1.01f - .035f, e * 1.01f + .035f, .06f, .88f, 1.555f, .045f, .5f, .07f, .3f, 5, kSnow, 0 }, rng);
        heap(k, m, Vec3(e * 1.45f, -.02f, pick(rng, .9f, 1.6f)), .36f, .5f, pick(rng, .22f, .42f), kSnow, rng, 8, 3);
    }
}
void sillSnow(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // size.x half a wall, size.y the step between floors, size.z the step between windows;
    // the seed's low bits say how many rows. One place dresses a whole house front.
    const int rows = 1 + (int)(p.seed % 5u), cols = std::max(1, (int)std::lround(2 * p.size.x / p.size.z)); SimpleMeshData& m = k[S::Plaster];
    for (int r = 0; r < rows; ++r) for (int c = 0; c < cols; ++c) {
        if (rnd(rng) < .12f) continue;
        const float x = p.size.z * ((float)c - .5f * (float)(cols - 1)), y = p.size.y * (float)r, w = std::min(p.size.z * .335f, .60f) + .08f,
                    h = pick(rng, .05f, .11f), a = pick(rng, .75f, 1.0f);
        const Vec3 t0(x - w * a, y + h, .02f), t1(x + w, y + h * .85f, .02f), f0(x - w * a, y + h * .8f, .15f), f1(x + w, y + h * .65f, .15f),
            b0(x - w * a, y - .005f, .185f), b1(x + w, y - .005f, .185f);
        k.sheet(m, Vec3(0, 1, 0), t0, t1, f1, f0, kSnow); k.sheet(m, Vec3(0, .3f, 1), f0, f1, b1, b0, kSnow * .93f);
    }
}
void awningSnow(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // On the slope of a shop's awning: from the wall, size.y above the foot, down to z size.z.
    const float h = p.size.x, z = p.size.z, y = p.size.y; SimpleMeshData& m = k[S::Plaster]; const int n = std::max(3, (int)(h * 2 / .45f));
    Vec3 was[4], now[4];
    for (int i = 0; i <= n; ++i) {
        const float x = -h + 2 * h * (float)i / (float)n, t = pick(rng, .05f, .10f) * saturate(std::min((float)i, (float)(n - i)) + .3f),
                    e = pick(rng, .86f, .99f);
        now[0] = Vec3(x, y + .02f, .02f);
        now[1] = Vec3(x, y + t, .06f);
        now[2] = Vec3(x, y * (1.0f - e * .92f) + t, z * e * .92f);
        now[3] = Vec3(x, y * (1.0f - e), z * e);
        if (i)
            for (int j = 0; j < 3; ++j)
                k.sheet(m, Vec3(0, 1, j == 2 ? 1.0f : .3f), was[j], now[j], now[j + 1], was[j + 1], kSnow * pick(rng, .94f, 1.02f));
        for (int j = 0; j < 4; ++j) was[j] = now[j];
    }
}
// The snow on a car is made from the car: src/game/NySeasonsLifeCars. Here is only where one may stand.
void carSnow(Kit&, const SeasonPlace&, uint32_t&) {}
void capSnow(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A cushion on whatever stands about: a bin, a post box, a bench. size: half x, high, half z.
    const Vec3 s = p.size; SimpleMeshData& m = k[S::Plaster]; const int n = s.x > .5f ? 6 : 3;
    if (s.x < .24f && s.z < .24f) { heap(k, m, Vec3(0, -.01f, 0), s.x, s.z, s.y, kSnow, rng, 8, 3, .12f); return; }
    lie(k, m, { -s.x, s.x, -s.z, s.z, -.01f, s.y, .5f, 2 * s.x / (float)n, .25f, 4, kSnow, 1 }, rng);
}
void crownSnow(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Along the boughs of a bare tree: white upper edges, longer near the stem.
    SimpleMeshData& m = k[S::Plaster]; const float r = p.size.x, h = p.size.y;
    for (int i = 0; i < 26; ++i) {
        const float a = 2.39996f * (float)i, v = rnd(rng), from = r * pick(rng, .05f, .35f), to = std::min(r, from + r * pick(rng, .3f, .6f)),
                    y0 = h * (.42f + .30f * v), y1 = y0 + h * pick(rng, .04f, .13f);
        const Vec3 d(std::sin(a), 0, std::cos(a)), s(std::cos(a), 0, -std::sin(a)), A = d * from + Vec3(0, y0, 0), B = d * to + Vec3(0, y1, 0);
        const float w = pick(rng, .03f, .055f);
        k.sheet(m, Vec3(0, 1, 0), A - s * w, A + s * w, B + s * w * .4f, B - s * w * .4f, kSnow, true);
        k.tri(m, s, A - s * w + Vec3(0, .001f, 0), A + Vec3(0, .06f, 0), B, kSnow * .95f);
        k.tri(m, -s, A + s * w, A + Vec3(0, .06f, 0), B, kSnow * .95f);
    }
}
void icicles(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Under an edge at y 0, along x. They come in runs, longest in the middle of a run.
    SimpleMeshData& m = k[S::Metal]; const float h = p.size.x, most = p.size.y; float x = -h;
    while (x < h) {
        const float run = std::min(pick(rng, .5f, 1.4f), h - x + .01f), big = most * pick(rng, .4f, 1.0f);
        const int n = std::max(2, (int)(run / .085f));
        for (int i = 0; i < n; ++i) {
            const float t = ((float)i + .5f) / (float)n, l = big * std::sin(PI * t) * pick(rng, .35f, 1.0f) + .03f, r = .010f + l * .040f,
                        at = x + run * t;
            const Vec3 tip(at + pick(rng, -.01f, .01f), -l, 0);
            for (int q = 0; q < 3; ++q) {
                const Vec3 a = circle(TWO_PI * (float)q / 3.0f, r), b = circle(TWO_PI * (float)(q + 1) / 3.0f, r);
                k.tri(m, a + b, Vec3(at, .01f, 0) + a, Vec3(at, .01f, 0) + b, tip, Vec3(.66f, .76f, .83f));
            }
        }
        x += run + pick(rng, .1f, .9f);
    }
}
void slush(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Two brown ruts and what they have pushed aside, at the crossing where everyone stands.
    SimpleMeshData& m = k[S::Plaster]; const float h = p.size.x, z = p.size.z;
    for (int s = 0; s < 3; ++s)
        lie(k, m,
            { -h * pick(rng, .7f, 1.0f), h * pick(rng, .7f, 1.0f), -z + 2 * z * ((float)s + .1f) / 3.0f,
              -z + 2 * z * ((float)s + pick(rng, .6f, .95f)) / 3.0f, .0f, pick(rng, .05f, .085f), .5f, .45f, .9f, 3, lerp(kSlush, kDirty, rnd(rng)),
              1 },
            rng);
    for (int i = 0; i < (int)(h * 6); ++i) {
        const float r = pick(rng, .03f, .10f);
        k.ball(m, pick(rng, -h, h), .03f, pick(rng, -z, z), r, r * .5f, r, lerp(kDirty, kSnow, rnd(rng)), 3, 6);
    }
    k.sheet(k[S::Metal], Vec3(0, 1, 0), Vec3(-h * .6f, .047f, -z * .3f), Vec3(h * .55f, .047f, -z * .4f), Vec3(h * .7f, .047f, z * .25f),
            Vec3(-h * .5f, .047f, z * .35f), Vec3(.10f, .11f, .12f)); // the puddle between
}

// ---- made by hand ------------------------------------------------------------------------
void snowman(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    SimpleMeshData& m = k[S::Plaster]; const float s = p.size.y / 1.55f; const uint32_t look = p.seed;
    const float r[3] = { .42f * s, .30f * s, .20f * s }; const float lean = pick(rng, -.05f, .05f) * s; float y = -.05f;
    Vec3 c[3];
    for (int i = 0; i < 3; ++i) {
        y += r[i] * .92f;
        c[i] = Vec3(lean * (float)i, y, 0);
        k.ball(m, c[i].x, c[i].y, c[i].z, r[i], r[i] * .94f, r[i], kSnow * (1.0f - .02f * (float)i), 7, 11);
        y += r[i] * .72f;
    }
    const Vec3 head = c[2], face = head + Vec3(0, 0, r[2]);
    k.pipe(m, head + Vec3(0, 0, r[2] * .9f), face + Vec3(.02f, -.02f, .20f * s), .026f * s, Vec3(.72f, .24f, .03f), 6);
    for (float e : { -1.0f, 1.0f }) k.ball(m, head.x + e * .075f * s, head.y + .055f * s, r[2] * .92f, .022f * s, .024f * s, .015f * s, kDark, 3, 6);
    for (int i = 0; i < 5; ++i) {
        const float a = -.5f + .25f * (float)i;
        k.ball(m, head.x + .11f * s * std::sin(a), head.y - .075f * s - .025f * s * std::cos(a * 2.4f), r[2] * .92f, .012f * s, .012f * s, .010f * s,
               kDark, 3, 5);
    }
    for (int i = 0; i < 3; ++i)
        k.ball(m, c[1].x, c[1].y - .12f * s + .12f * s * (float)i, r[1] * (i == 1 ? 1.0f : .93f), .022f * s, .022f * s, .014f * s, kDark, 3, 6);
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 a = c[1] + Vec3(e * r[1] * .85f, .06f * s, 0), b = a + Vec3(e * .46f * s, pick(rng, .05f, .36f) * s, .05f * s);
        k.pipe(k[S::Wood], a, b, .013f, kBark, 4);
        for (float f : { -.09f, .08f })
            k.pipe(k[S::Wood], lerp(a, b, .75f), lerp(a, b, .75f) + Vec3(e * .13f * s, .09f * s + f * s, f * s), .008f, kBark, 3);
    }
    const Vec3 wool = kSix[look % 6u];
    k.lathe(m, c[2].x, c[2].y - r[2] * .92f, 0, { { r[2] * .92f, 0 }, { r[2] * 1.08f, .04f * s }, { r[2] * .90f, .09f * s } }, wool, 11);
    k.sheet(m, Vec3(0, 0, 1), Vec3(.05f * s, c[2].y - r[2] * .8f, r[2] * 1.02f), Vec3(.14f * s, c[2].y - r[2] * .8f, r[2] * .98f),
            Vec3(.17f * s, c[1].y - .02f * s, r[1] * 1.04f), Vec3(.08f * s, c[1].y - .02f * s, r[1] * 1.10f), wool * .9f, true);
    const float top = c[2].y + r[2] * .74f;
    switch ((look >> 3) % 4u) {
    case 0:
        k.lathe(m, c[2].x, top, 0, { { .24f * s, 0 }, { .24f * s, .02f * s }, { .15f * s, .025f * s }, { .16f * s, .24f * s }, { 0, .245f * s } },
                kDark, 11);
        break;
    case 1:
        k.lathe(m, c[2].x, top - .06f * s, 0, { { .20f * s, 0 }, { .18f * s, .10f * s }, { .04f * s, .20f * s }, { 0, .21f * s } },
                kSix[(look >> 5) % 6u], 10);
        k.ball(m, c[2].x, top + .17f * s, 0, .05f * s, .05f * s, .05f * s, kWhite, 3, 6);
        break;
    case 2:
        k.lathe(k[S::Brushed], c[2].x, top - .02f * s, 0, { { .19f * s, 0 }, { .14f * s, .22f * s }, { 0, .22f * s } }, kSteel, 10);
        break; // a bucket
    default:
        k.box(m, c[2].x, top + .04f * s, 0, .16f * s, .055f * s, .16f * s, Vec3(.10f, .13f, .22f), nystreet::Whole);
        k.box(m, c[2].x, top + .005f * s, .20f * s, .12f * s, .010f, .08f * s, kDark, nystreet::Whole);
        break;
    }
    lie(k, m, { -.75f * s, .7f * s, -.55f * s, .60f * s, -.01f, .06f, .5f, .3f, .7f, 5, kSnow, 1 }, rng);
    k.solid(0, .5f * s, 0, .34f * s, .5f * s, .34f * s, Surface::Stone);
}
void sledTrack(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Runners' marks down a white strip, and one sledge at the end of it. z along the run.
    SimpleMeshData& m = k[S::Plaster]; const float z = p.size.z;
    k.sheet(m, Vec3(0, 1, 0), Vec3(-.75f, .046f, -z), Vec3(.75f, .046f, -z), Vec3(.6f, .046f, z), Vec3(-.6f, .046f, z), kSnow);
    for (int t = 0; t < 3; ++t)
        for (float e : { -.17f, .17f }) {
            const float x = -.4f + .4f * (float)t + e;
            k.sheet(m, Vec3(0, 1, 0), Vec3(x - .02f, .051f, -z * .95f), Vec3(x + .02f, .051f, -z * .95f),
                    Vec3(x * .8f + .02f, .051f, z * pick(rng, .6f, .95f)), Vec3(x * .8f - .02f, .051f, z * .9f), kSnow * .72f);
        }
    Kit q = k.in(.2f, .05f, z - .7f, pick(rng, -.5f, .5f)); const Vec3 c = kSix[p.seed % 6u];
    for (float e : { -.17f, .17f }) {
        q.box(q[S::Brushed], e, .012f, 0, .012f, .012f, .52f, kSteel, nystreet::Whole);
        q.pipe(q[S::Brushed], Vec3(e, .015f, .52f), Vec3(e, .20f, .66f), .013f, kSteel, 4);
        for (float zz : { -.35f, 0.0f, .35f }) q.box(q[S::Wood], e, .085f, zz, .015f, .07f, .025f, kWood);
    }
    for (int i = -2; i <= 2; ++i) q.box(q[S::Wood], .085f * (float)i, .165f, 0, .037f, .010f, .56f, i == 0 ? c : kWood, nystreet::Whole);
    q.pipe(q[S::Plaster], Vec3(-.17f, .19f, .66f), Vec3(.17f, .19f, .66f), .012f, c, 4);
    q.pipe(q[S::Plaster], Vec3(0, .18f, .66f), Vec3(.15f, .03f, 1.05f), .007f, c, 3);
}
void snowFort(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A wall of blocks in a half moon, a flag, a store of balls behind it.
    SimpleMeshData& m = k[S::Plaster]; const float r = p.size.x; const int n = 9;
    for (int row = 0; row < 3; ++row) for (int i = 0; i < n; ++i) {
        if (row == 2 && (i & 1)) continue;
        const float a = -1.25f + 2.5f * ((float)i + (row & 1 ? .5f : 0.0f)) / (float)n; Kit q = k.in(r * std::sin(a), 0, r * (std::cos(a) - .55f), a);
        q.box(m, 0, .13f + .245f * (float)row, 0, r * .135f, .12f, .14f, kSnow * pick(rng, .90f, 1.0f), nystreet::Whole);
    }
    for (int i = 0; i < 14; ++i) {
        const int lay = i < 9 ? 0 : i < 13 ? 1 : 2;
        const float g = .15f;
        k.ball(m, -.15f + g * (float)((i - (lay ? 9 : 0)) % (lay ? 2 : 3)), .07f + .11f * (float)lay,
               -.35f * r + g * (float)((i - (lay ? 9 : 0)) / (lay ? 2 : 3)), .065f, .065f, .065f, kSnow, 4, 6);
    }
    k.pipe(k[S::Wood], Vec3(.5f * r, 0, -.05f), Vec3(.5f * r, 1.55f, -.05f), .014f, kWood, 4);
    k.sheet(m, Vec3(0, 0, 1), Vec3(.5f * r, 1.52f, -.05f), Vec3(.5f * r + .46f, 1.48f, -.02f), Vec3(.5f * r + .44f, 1.22f, -.09f),
            Vec3(.5f * r, 1.20f, -.05f), kSix[p.seed % 6u], true);
    k.solid(0, .3f, r * .38f, r * .75f, .3f, .16f, Surface::Stone);
}

const Maker table_[] = {
    { SeasonItem::KerbRidge, "ploughed snow", SeasonLayer::Ridge, false, false, PM_ROOM(-s.x, s.x, 0, s.y * 1.25f, -.12f, s.z * 1.1f), kerbRidge },
    { SeasonItem::CornerHeap, "heap at a corner", SeasonLayer::Ridge, true, false, PM_ROOM(-s.x * 1.2f, s.x * 1.2f, 0, s.y * 1.6f, -s.x, s.x),
      cornerHeap },
    { SeasonItem::WallDrift, "drift by a wall", SeasonLayer::Ridge, false, false, PM_ROOM(-s.x, s.x, 0, s.y * 1.3f, 0, s.z), wallDrift },
    { SeasonItem::StepSnow, "snow on steps", SeasonLayer::Cap, false, false, PM_ROOM(-1.85f, 1.85f, 0, 1.7f, 0, 2.15f), stepSnow },
    { SeasonItem::SillSnow, "snow on sills", SeasonLayer::Cap, false, false, PM_ROOM(-s.x, s.x, 0, s.y * 5, 0, .2f), sillSnow },
    { SeasonItem::AwningSnow, "snow on an awning", SeasonLayer::Cap, false, false, PM_ROOM(-s.x, s.x, 0, s.y + .12f, 0, s.z), awningSnow },
    { SeasonItem::CarSnow, "snow on a car", SeasonLayer::Cap, false, true, PM_ROOM(-s.x, s.x, .7f, s.y + .2f, -s.z, s.z), carSnow },
    { SeasonItem::CapSnow, "snow on a thing", SeasonLayer::Cap, false, false, PM_ROOM(-s.x, s.x, 0, s.y, -s.z, s.z), capSnow },
    { SeasonItem::CrownSnow, "snow on boughs", SeasonLayer::Cap, false, false, PM_ROOM(-s.x, s.x, s.y * .4f, s.y, -s.x, s.x), crownSnow },
    { SeasonItem::Icicles, "icicles", SeasonLayer::Frost, false, false, PM_ROOM(-s.x, s.x, -s.y, .02f, -.08f, .08f), icicles },
    { SeasonItem::Slush, "slush", SeasonLayer::Ridge, false, true, PM_ROOM(-s.x, s.x, 0, .15f, -s.z, s.z), slush },
    { SeasonItem::Snowman, "snowman", SeasonLayer::Small, true, false, PM_ROOM(-.75f, .75f, 0, s.y * 1.2f, -.6f, .65f), snowman },
    { SeasonItem::SledTrack, "sledge run", SeasonLayer::Small, false, false, PM_ROOM(-.75f, .75f, 0, .35f, -s.z, s.z + .4f), sledTrack },
    { SeasonItem::SnowFort, "snow fort", SeasonLayer::Small, true, false, PM_ROOM(-s.x, s.x + .1f, 0, 1.6f, -.6f * s.x, s.x * .65f), snowFort },
};
} // namespace
Makers snowMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
