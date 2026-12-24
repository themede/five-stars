// NyStreetFronts.cpp - what stands with its back to a building: sheds over the
// pavement, subway stairs, stalls, terraces, works. Makers draw round the origin,
// x along the wall, facing +z, which is the street; the shed alone faces the wall.
#include "NyStreetKit.h"
#include <algorithm>

namespace pm {
namespace nystreet {

// A sidewalk shed: two rows of posts, a plank roof that would stop a brick, green
// hoarding round it. `net` is how high the scaffold on top goes; 0 for none.
void shed(Kit& k, uint32_t& rng, float len, float deep, float net) {
    SimpleMeshData& m = k[S::Metal];
    SimpleMeshData& w = k[S::Wood];
    SimpleMeshData& p = k[S::Plaster];
    const float h = .5f * len, y = 3.0f, z0 = .06f, z1 = deep - .06f;
    const int bays = std::max(2, (int)std::lround(len / 3.1f));
    const Vec3 pipe = rnd(rng) < .6f ? ink::zinc * .8f : ink::green * 1.4f, board = rnd(rng) < .75f ? Vec3(.035f, .15f, .085f) : ink::blue * .8f;
    auto col = [&](int i) { return lerpf(-h + .08f, h - .08f, (float)i / (float)bays); };
    for (int i = 0; i <= bays; ++i) {
        for (float z : { z0, z1 }) {
            k.pipe(m, Vec3(col(i), 0, z), Vec3(col(i), y - .18f, z), .045f, pipe, 3);
            if (z == z0 || i == 0 || i == bays) k.solid(col(i), .5f * (y - .2f), z, .06f, .5f * (y - .2f), .06f);
        }
        k.box(m, col(i), y - .09f, .5f * deep, .035f, .09f, .5f * deep, pipe * .9f, Left | Right | Under);
        if (i < bays) {
            // Braces by the wall, crossed in every other bay; along the kerb only a rail up high.
            if (!(i & 1)) {
                k.pipe(m, Vec3(col(i), .35f, z1), Vec3(col(i + 1), 2.5f, z1), .022f, pipe, 3);
                k.pipe(m, Vec3(col(i), 2.5f, z1), Vec3(col(i + 1), .35f, z1), .022f, pipe, 3);
            } else if (rnd(rng) < .8f) {
                const float x = .5f * (col(i) + col(i + 1));
                k.box(k.glow(), x, y - .07f, .5f * deep, .055f, .065f, .055f, Vec3(.80f, .66f, .42f), Sides | Under);
            }
        }
    }
    for (float z : { z0, z1 }) k.pipe(m, Vec3(-h, 2.62f, z), Vec3(h, 2.62f, z), .025f, pipe, 3);
    // Seen from below it is joists and planks, from above a deck with a lip.
    const int boards = std::max(3, (int)(deep / 1.1f));
    for (int i = 0; i < boards; ++i) {
        const float a = lerpf(0, deep, (float)i / (float)boards), b = lerpf(0, deep, (float)(i + 1) / (float)boards);
        k.sheet(w, Vec3(0, -1, 0), Vec3(-h, y, a + .02f), Vec3(h, y, a + .02f), Vec3(h, y, b), Vec3(-h, y, b), ink::ply * (.62f + .10f * (float)(i % 3)));
    }
    k.flat(w, -h, 0, h, deep, y + .12f, ink::ply * .75f);
    const float lip = .60f;
    k.box(p, 0, y + lip - .06f, .03f, h, lip, .03f, board, Whole & ~(Left | Right));
    for (float s : { -1.0f, 1.0f }) k.box(p, s * (h - .03f), y + lip - .06f, .5f * deep + .03f, .03f, lip, .5f * deep - .035f, board, Left | Right | Top);
    for (int i = 0; i <= bays; ++i) k.box(p, lerpf(-h + .05f, h - .05f, (float)i / (float)bays), y + lip - .06f, -.012f, .035f, lip, .012f, board * 1.35f, Back);
    if (rnd(rng) < .22f) {
        const char* const words = rnd(rng) < .6f ? "POST NO BILLS" : "OPEN DURING WORKS";
        if (k.text(p, words, Vec3(), Vec3(1, 0, 0), Vec3(0, 1, 0), .24f, ink::white, .17f, true) < len - .6f)
            k.text(p, words, Vec3(0, y + lip, -.03f), Vec3(1, 0, 0), Vec3(0, 1, 0), .24f, ink::white);
    }
    k.solid(0, y + .06f, .5f * deep, h, .06f, .5f * deep, Surface::Wood);
    if (net < y + 4.0f) return;

    // The scaffold that needed the shed: standards, a lift of planks every two
    // metres, green net hung on the outside with a panel gone here and there.
    const float a = deep - 1.15f, b = deep - .12f, foot = y + .12f;
    const int lifts = std::max(2, (int)((net - foot) / 2.7f));
    const Vec3 mesh = rnd(rng) < .7f ? Vec3(.05f, .20f, .11f) : Vec3(.09f, .10f, .11f);
    const float lift = (net - foot) / (float)lifts;
    for (int i = 0; i <= bays; ++i) {
        k.pipe(m, Vec3(col(i), foot, a), Vec3(col(i), net + 1.0f, a), .028f, pipe, 3);
        k.pipe(m, Vec3(col(i), foot, b), Vec3(col(i), net, b), .028f, pipe, 3);
    }
    for (int j = 1; j <= lifts; ++j) {
        const float Y = foot + lift * (float)j;
        k.box(w, 0, Y, .5f * (a + b), h - .05f, .03f, .5f * (b - a) - .04f, ink::ply * .8f, Back | Top | Under);
        k.box(m, 0, Y - .05f, a - .035f, h, .022f, .022f, pipe, Back | Top | Under);
    }
    k.box(m, 0, net + 1.0f, a, h, .022f, .022f, pipe, Whole);
    for (int j = 0; j < lifts; ++j)
        for (int i = 0; i < bays; ++i) {
            if (rnd(rng) < .13f) continue;
            const float Y0 = foot + lift * (float)j + .04f, Y1 = Y0 + lift - .10f;
            const Vec3 c = mesh * pick(rng, .82f, 1.2f);
            k.sheet(p, Vec3(0, 0, -1), Vec3(col(i), Y0, a - .07f), Vec3(col(i + 1), Y0, a - .07f), Vec3(col(i + 1), Y1, a - .07f), Vec3(col(i), Y1, a - .07f), c, true);
        }
    for (float s : { -1.0f, 1.0f })
        k.sheet(p, Vec3(s, 0, 0), Vec3(s * (h - .02f), foot, a), Vec3(s * (h - .02f), foot, b), Vec3(s * (h - .02f), net, b), Vec3(s * (h - .02f), net, a), mesh * .9f, true);
}

void skip(Kit& k, uint32_t& rng, float len) {
    SimpleMeshData& p = k[S::Plaster];
    const float w = .5f * len, d = .78f, h = 1.15f;
    const Vec3 c = rnd(rng) < .5f ? ink::green * 1.3f : rnd(rng) < .5f ? ink::blue * .9f : Vec3(.40f, .20f, .06f);
    auto wall = [&](const Vec3& out, const Vec3& A, const Vec3& B, const Vec3& C, const Vec3& D) { k.sheet(p, out, A, B, C, D, c); k.sheet(p, -out, A, B, C, D, c * .55f); };
    for (float s : { -1.0f, 1.0f }) {
        wall(Vec3(0, 0, s), Vec3(-w + .45f, .06f, s * d), Vec3(w - .45f, .06f, s * d), Vec3(w, h, s * d), Vec3(-w, h, s * d));
        wall(Vec3(s, -.3f, 0), Vec3(s * (w - .45f), .06f, -d), Vec3(s * (w - .45f), .06f, d), Vec3(s * w, h, d), Vec3(s * w, h, -d));
        k.box(p, 0, h, s * d, w + .03f, .04f, .04f, c * 1.2f, Whole);
        k.box(p, s * w, h, 0, .04f, .04f, d - .04f, c * 1.2f, Right | Left | Top | Under);
        for (float x : { -.33f, .33f }) k.box(p, x * w, .60f, s * (d + .025f), .04f, .50f, .025f, c * 1.15f, Sides);
    }
    // Plaster, laths and half a door.
    const int n = 4 + (int)(len);
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(-w + .5f, w - .5f, ((float)i + .5f) / (float)n);
        k.ball(k[S::Stone], x, .85f, pick(rng, -.2f, .2f), pick(rng, .35f, .5f), pick(rng, .25f, .42f), .42f, ink::concrete * pick(rng, .6f, 1.05f), 3, 6);
    }
    for (int i = 0; i < 4; ++i)
        k.pipe(k[S::Wood], Vec3(pick(rng, -.6f, .6f) * w, .8f, pick(rng, -.3f, .3f)), Vec3(pick(rng, -.8f, .8f) * w, pick(rng, 1.4f, 1.7f), pick(rng, -.5f, .5f)), .035f, ink::ply);
    k.solid(0, .62f, 0, w, .62f, d + .04f);
}

namespace {

// There is nothing under the pavement, so the stair is a picture of one: treads that
// darken and close up towards a gate under a hood, behind a railing at which you stop.
void subway(Kit& k, uint32_t& rng, float len) {
    static const char* const line[6] = { "A", "K", "4", "7", "Q", "2" };
    static const Vec3 badge[6] = { ink::blue, ink::orange, ink::green * 2.4f, Vec3(.35f, .08f, .36f), ink::yellow, ink::red };
    const Vec3 iron(.02f, .10f, .055f);
    SimpleMeshData& m = k[S::Metal];
    SimpleMeshData& s = k[S::Stone];
    const float w = .5f * len, d = .72f, hood = w - 1.15f;
    for (float z : { -1.0f, 1.0f }) k.box(s, .06f, .09f, z * (d - .04f), w - .06f, .09f, .08f, ink::stone);
    k.box(s, w - .08f, .09f, 0, .08f, .09f, d - .12f, ink::stone, Left | Right | Top);
    const int steps = 9;
    float x = -w + .02f;
    for (int i = 0; i < steps; ++i) {
        const float run = (hood + w) * (.165f - .0135f * (float)i), dark = std::pow(.66f, (float)i);
        k.flat(s, x, -d + .12f, x + run * .84f, d - .12f, .030f, ink::concrete * (.62f * dark) + Vec3(.006f, .006f, .006f));
        k.flat(s, x + run * .84f, -d + .12f, x + run, d - .12f, .030f, Vec3(.60f, .42f, .06f) * (dark * .9f) + Vec3(.005f, .005f, .005f));
        x += run;
    }
    k.flat(s, x, -d + .12f, hood + .02f, d - .12f, .030f, Vec3(.006f, .006f, .006f));
    // The hood, its mouth black behind a folding gate.
    k.sheet(k[S::Plaster], Vec3(-1, 0, 0), Vec3(hood + .05f, .03f, -d + .1f), Vec3(hood + .05f, .03f, d - .1f), Vec3(hood + .05f, 1.12f, d - .1f), Vec3(hood + .05f, 1.12f, -d + .1f), Vec3(.007f, .007f, .008f));
    for (int i = 0; i < 6; ++i) {
        const float z0 = lerpf(-d + .14f, d - .14f, (float)i / 6.0f), z1 = lerpf(-d + .14f, d - .14f, (float)(i + 1) / 6.0f);
        k.pipe(m, Vec3(hood, .05f, z0), Vec3(hood, 1.08f, z1), .010f, ink::steel, 3);
        k.pipe(m, Vec3(hood, 1.08f, z0), Vec3(hood, .05f, z1), .010f, ink::steel, 3);
    }
    k.sheet(m, Vec3(-.2f, 1, 0), Vec3(hood - .12f, 1.16f, -d), Vec3(hood - .12f, 1.16f, d), Vec3(w, 1.36f, d), Vec3(w, 1.36f, -d), iron * 1.5f, true);
    for (float z : { -1.0f, 1.0f })
        k.sheet(m, Vec3(0, 0, z), Vec3(hood - .02f, .18f, z * d), Vec3(w, .18f, z * d), Vec3(w, 1.35f, z * d), Vec3(hood - .02f, 1.17f, z * d), iron, true);
    k.sheet(m, Vec3(1, 0, 0), Vec3(w, .18f, -d), Vec3(w, .18f, d), Vec3(w, 1.35f, d), Vec3(w, 1.35f, -d), iron);
    // Railings.
    for (float z : { -1.0f, 1.0f }) {
        for (float y : { .30f, 1.10f }) k.pipe(m, Vec3(-w + .05f, y, z * d), Vec3(hood, y, z * d), .025f, iron);
        const int bars = (int)((hood + w) / .27f);
        for (int i = 1; i < bars; ++i) k.pipe(m, Vec3(lerpf(-w + .05f, hood, (float)i / (float)bars), .18f, z * d), Vec3(lerpf(-w + .05f, hood, (float)i / (float)bars), 1.10f, z * d), .009f, iron, 3);
        k.lathe(m, -w + .10f, 0, z * d, { { .11f, 0 }, { .11f, .22f }, { .065f, .32f }, { .05f, 1.5f }, { .05f, 2.62f }, { .12f, 2.70f }, { .06f, 2.76f } }, iron, 8);
        k.ball(k.glow(), -w + .10f, 2.90f, z * d, .17f, .17f, .17f, Vec3(.10f, .62f, .26f), 6, 10);
    }
    // The board across the way in, read from both sides.
    k.box(k[S::Plaster], -w + .10f, 2.34f, 0, .035f, .17f, d - .05f, ink::black, Whole);
    for (float e : { -1.0f, 1.0f })
        k.text(k[S::Plaster], "SUBWAY", Vec3(-w + .10f + e * .042f, 2.34f, 0), Vec3(0, 0, e), Vec3(0, 1, 0), .17f, ink::white);
    // ... and along the side that people walk past, with the lines that stop here.
    k.box(k[S::Plaster], -.25f, .72f, d + .035f, .95f, .19f, .02f, ink::black, Whole & ~Back);
    k.sign("SUBWAY", .16f, .72f, d + .060f, .16f, ink::white);
    const int first = dice(rng, 6);
    for (int i = 0; i < 2; ++i) {
        const int j = (first + i) % 6;
        const float bx = -.68f - .32f * (float)i;
        k.disc(k[S::Plaster], Vec3(bx, .72f, d + .060f), Vec3(0, 0, 1), .13f, badge[j], 10);
        k.sign(line[j], bx, .72f, d + .070f, .13f, j == 4 ? ink::black : ink::white);
    }
    k.lamp(-w + .10f, 2.85f, d, Vec3(.35f, 1.0f, .55f), 60, 8);
    k.solid(0, .59f, 0, w, .59f, d + .04f, Surface::Metal);
}

// Greengrocer: two steps of crates under a striped awning on poles.
void fruit(Kit& k, uint32_t& rng, float len) {
    static const Vec3 crop[8] = { { .60f, .05f, .03f }, { .75f, .30f, .02f }, { .74f, .55f, .06f }, { .20f, .38f, .05f },
                                  { .28f, .05f, .16f }, { .10f, .22f, .04f }, { .66f, .16f, .05f }, { .48f, .30f, .14f } };
    const float w = .5f * len;
    const int n = std::max(3, (int)(len / .74f));
    SimpleMeshData& p = k[S::Plaster];
    SimpleMeshData& wood = k[S::Wood];
    for (int row = 0; row < 2; ++row) {
        const float y = row ? .82f : .50f, z = row ? -.27f : .26f;
        k.box(p, 0, .5f * y - .02f, z, w - .02f, .5f * y - .02f, .24f, Vec3(.06f, .16f, .09f), Front | Left | Right);
        for (int i = 0; i < n; ++i) {
            const float x = lerpf(-w, w, ((float)i + .5f) / (float)n);
            k.sheet(wood, Vec3(0, 1, 1), Vec3(x - .28f, y - .04f, z + .26f), Vec3(x + .28f, y - .04f, z + .26f), Vec3(x + .28f, y + .12f, z + .26f), Vec3(x - .28f, y + .12f, z + .26f), ink::ply);
            for (float s : { -1.0f, 1.0f }) k.sheet(wood, Vec3(s, 0, 0), Vec3(x + s * .28f, y - .04f, z + .26f), Vec3(x + s * .28f, y - .04f, z - .24f), Vec3(x + s * .28f, y + .22f, z - .24f), Vec3(x + s * .28f, y + .12f, z + .26f), ink::ply);
            const Vec3 c = crop[dice(rng, 8)];
            k.sheet(p, Vec3(0, 1, .3f), Vec3(x - .27f, y + .07f, z + .25f), Vec3(x + .27f, y + .07f, z + .25f), Vec3(x + .27f, y + .19f, z - .24f), Vec3(x - .27f, y + .19f, z - .24f), c * .6f);
            for (int j = 0; j < 3; ++j)
                k.ball(p, x + .17f * (float)(j - 1), y + .14f, z + (j & 1 ? -.08f : .07f), .11f, .10f, .15f, c * pick(rng, .8f, 1.15f), 2, 5);
        }
    }
    const Vec3 cloth = rnd(rng) < .5f ? ink::green * 1.5f : ink::red;
    const int stripes = 2 * (int)(len / 1.0f) + 1;
    for (int i = 0; i < stripes; ++i) {
        const float a = lerpf(-w, w, (float)i / (float)stripes), b = lerpf(-w, w, (float)(i + 1) / (float)stripes);
        const Vec3 c = (i & 1) ? ink::white : cloth;
        k.sheet(p, Vec3(0, 1, .4f), Vec3(a, 2.62f, -.52f), Vec3(b, 2.62f, -.52f), Vec3(b, 2.25f, .60f), Vec3(a, 2.25f, .60f), c, true);
        k.sheet(p, Vec3(0, 0, 1), Vec3(a, 2.25f, .60f), Vec3(b, 2.25f, .60f), Vec3(b, 2.06f, .60f), Vec3(a, 2.06f, .60f), c, true);
    }
    for (float s : { -1.0f, 1.0f })
        for (float z : { -.50f, .56f }) k.pipe(k[S::Metal], Vec3(s * (w - .03f), 0, z), Vec3(s * (w - .03f), z < 0 ? 2.58f : 2.24f, z), .022f, ink::zinc);
    k.sheet(p, Vec3(0, 0, 1), Vec3(-.16f, 1.02f, -.02f), Vec3(.16f, 1.02f, -.02f), Vec3(.16f, 1.26f, -.04f), Vec3(-.16f, 1.26f, -.04f), ink::white, true);
    k.sign(rnd(rng) < .5f ? "3/5" : "99", 0, 1.14f, -.018f, .13f, ink::red);
    k.solid(0, .47f, 0, w, .47f, .53f, Surface::Wood);
}

void chair(Kit k, const Vec3& col) {
    SimpleMeshData& m = k[S::Metal];
    k.box(m, 0, .45f, 0, .20f, .018f, .20f, col, Whole);
    k.box(m, 0, .74f, -.20f, .20f, .13f, .014f, col, Whole);
    for (float s : { -1.0f, 1.0f }) {
        k.pipe(m, Vec3(.18f * s, 0, -.22f), Vec3(.18f * s, .86f, -.20f), .013f, ink::iron, 3);
        k.pipe(m, Vec3(.18f * s, 0, .19f), Vec3(.18f * s, .45f, .17f), .013f, ink::iron, 3);
    }
}

void table(Kit& k, float x, float z, const Vec3& cloth) {
    k.lathe(k[S::Metal], x, 0, z, { { .22f, 0 }, { .04f, .05f }, { .03f, .72f } }, ink::iron, 6);
    k.lathe(k[S::Plaster], x, .72f, z, { { .32f, 0 }, { .33f, .035f }, { 0, .037f } }, cloth, 10);
    k.lathe(k[S::Plaster], x + .10f, .757f, z + .05f, { { .035f, 0 }, { .045f, .09f }, { 0, .085f } }, ink::white, 5);
    k.lathe(k[S::Plaster], x - .12f, .757f, z - .08f, { { .03f, 0 }, { .03f, .15f }, { .012f, .22f }, { 0, .225f } }, Vec3(.10f, .20f, .08f), 5);
}

// A terrace: tables behind a hedge in boxes, open in the middle.
void cafe(Kit& k, uint32_t& rng, float len) {
    static const Vec3 paint[4] = { ink::red, ink::green * 2.0f, ink::orange, ink::blue };
    const Vec3 c = paint[dice(rng, 4)];
    const float w = .5f * len, d = .82f;
    const int n = std::max(2, (int)(len / 2.3f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(-w + .25f, w - .25f, ((float)i + .5f) / (float)n);
        table(k, x, -.25f, ink::white);
        chair(k.in(x - .62f, 0, -.25f, HALF_PI), c);
        chair(k.in(x + .62f, 0, -.25f, -HALF_PI), c);
        if (!(i & 1)) parasol(k, x, -.25f, .55f, 2.2f, c, ink::cream);
        k.solid(x, .38f, -.25f, .80f, .38f, .30f);
    }
    for (float s : { -1.0f, 1.0f }) {
        const float half = .5f * (w - .75f), x = s * (.75f + half);
        k.box(k[S::Wood], x, .28f, d - .17f, half, .28f, .16f, ink::wood * .7f);
        k.flat(k[S::Plaster], x - half + .03f, d - .30f, x + half - .03f, d - .04f, .566f, ink::soil);
        const int hedge = std::max(1, (int)(half / .30f));
        for (int j = 0; j < hedge; ++j)
            k.ball(k[S::Grass], lerpf(x - half, x + half, ((float)j + .5f) / (float)hedge), .72f, d - .17f, half / (float)hedge * 1.05f, .24f, .17f, Vec3(.50f, .75f, .42f) * pick(rng, .85f, 1.1f), 3, 6);
        k.solid(x, .42f, d - .17f, half, .42f, .17f, Surface::Wood);
    }
    k.box(k[S::Wood], .52f, .58f, d - .16f, .20f, .32f, .02f, ink::wood * .6f, Whole);
    k.text(k[S::Plaster], "CAFE", Vec3(.52f, .74f, d - .135f), Vec3(-1, 0, 0), Vec3(0, 1, 0), .085f, ink::white);
    for (int i = 0; i < 3; ++i) k.box(k[S::Plaster], .52f, .60f - .08f * (float)i, d - .139f, .13f, .010f, .003f, ink::cream * .8f, Front);
}

// Hired bicycles in their docks, noses to the wall, a post to pay at.
void docks(Kit& k, uint32_t& rng, float len) {
    SimpleMeshData& m = k[S::Metal];
    const float w = .5f * len;
    const int n = (int)((len - .9f) / .68f);
    k.box(m, .3f, .03f, -.42f, w - .32f, .03f, .30f, Vec3(.20f, .22f, .23f));
    for (int i = 0; i < n; ++i) {
        const float x = -w + 1.15f + .68f * (float)i;
        k.box(m, x, .42f, -.56f, .10f, .38f, .07f, ink::steel);
        k.box(k[S::Plaster], x, .72f, -.485f, .07f, .06f, .006f, ink::sky, Sides);
        if (rnd(rng) < .72f) { Kit b = k.in(x - .10f, .03f, -.02f, PI + .45f); bicycle(b, ink::sky); }
    }
    k.box(m, -w + .30f, .95f, -.35f, .20f, .95f, .16f, Vec3(.16f, .18f, .19f));
    k.sheet(k.glow(), Vec3(0, 0, 1), Vec3(-w + .16f, 1.15f, -.186f), Vec3(-w + .44f, 1.15f, -.186f), Vec3(-w + .44f, 1.45f, -.186f), Vec3(-w + .16f, 1.45f, -.186f), Vec3(.25f, .45f, .60f));
    k.sign("BIKES", -w + .30f, 1.68f, -.186f, .09f, ink::white);
    k.solid(-w + .30f, .95f, -.35f, .20f, .95f, .16f);
    k.solid(.45f, .50f, -.05f, w - .47f, .50f, .72f);
}

// Cellar doors: two leaves of chequer plate on a slope.
void hatch(Kit& k, uint32_t&, float len) {
    SimpleMeshData& m = k[S::Metal];
    const float w = .5f * len;
    k.box(k[S::Stone], 0, .04f, 0, w, .04f, .42f, ink::concrete, Sides);
    k.sheet(k[S::Stone], Vec3(0, 1, 0), Vec3(-w, .08f, -.42f), Vec3(w, .08f, -.42f), Vec3(w, .08f, .42f), Vec3(-w, .08f, .42f), ink::concrete);
    for (float s : { -1.0f, 1.0f }) {
        const float a = s * .02f, b = s * (w - .06f);
        k.sheet(m, Vec3(0, 1, .2f), Vec3(a, .19f, -.38f), Vec3(b, .19f, -.38f), Vec3(b, .10f, .37f), Vec3(a, .10f, .37f), ink::steel * .55f);
        k.sheet(m, Vec3(s, 0, 0), Vec3(b, .08f, -.38f), Vec3(b, .08f, .37f), Vec3(b, .10f, .37f), Vec3(b, .19f, -.38f), ink::steel * .4f);
        k.pipe(m, Vec3(s * .10f, .185f, -.02f), Vec3(s * .10f, .165f, .16f), .012f, ink::zinc, 3);
        for (int i = 0; i < 3; ++i) k.sheet(m, Vec3(0, 1, .2f), Vec3(a, .186f - .024f * (float)i, -.26f + .2f * (float)i), Vec3(b, .186f - .024f * (float)i, -.26f + .2f * (float)i),
                                            Vec3(b, .182f - .024f * (float)i, -.23f + .2f * (float)i), Vec3(a, .182f - .024f * (float)i, -.23f + .2f * (float)i), ink::steel * .8f);
    }
}

void bins(Kit& k, uint32_t& rng, float len) { kerbItem(Kerb::Cans).make(k, rng, len); }

// The bin a lorry tips over its cab: sloped front, two lids, pockets for the forks.
void dumpster(Kit& k, uint32_t& rng, float len) {
    SimpleMeshData& p = k[S::Plaster];
    const float w = .5f * len;
    const Vec3 c = rnd(rng) < .6f ? ink::green * 1.2f : ink::blue * .7f;
    k.sheet(p, Vec3(0, 0, 1), Vec3(-w, .14f, .42f), Vec3(w, .14f, .42f), Vec3(w, 1.02f, .56f), Vec3(-w, 1.02f, .56f), c);
    k.sheet(p, Vec3(0, 0, -1), Vec3(-w, .14f, -.55f), Vec3(w, .14f, -.55f), Vec3(w, 1.36f, -.55f), Vec3(-w, 1.36f, -.55f), c);
    for (float s : { -1.0f, 1.0f }) {
        k.sheet(p, Vec3(s, 0, 0), Vec3(s * w, .14f, -.55f), Vec3(s * w, .14f, .42f), Vec3(s * w, 1.02f, .56f), Vec3(s * w, 1.36f, -.55f), c);
        k.box(p, s * (w + .05f), .72f, -.05f, .05f, .08f, .38f, c * .8f, Whole);
        const float a = s * .01f, b = s * w, lift = s > 0 && rnd(rng) < .5f ? .35f : 0.0f;
        k.sheet(p, Vec3(0, 1, .3f), Vec3(a, 1.37f, -.56f), Vec3(b, 1.37f, -.56f), Vec3(b, 1.02f + lift, .60f), Vec3(a, 1.02f + lift, .60f), Vec3(.03f, .032f, .035f), true);
        for (float z : { -.42f, .30f }) k.lathe(k[S::Metal], s * (w - .16f), .01f, z, { { .06f, 0 }, { .06f, .12f } }, ink::black, 6);
        k.box(p, s * .55f * w, .55f, .53f, .03f, .38f, .03f, c * .85f, Sides);
    }
    k.sheet(p, Vec3(0, 1, 0), Vec3(-w + .02f, .98f, -.50f), Vec3(w - .02f, .98f, -.50f), Vec3(w - .02f, .98f, .50f), Vec3(-w + .02f, .98f, .50f), Vec3(.03f, .03f, .03f));
    k.solid(0, .66f, 0, w + .09f, .66f, .57f);
}

void crates(Kit& k, uint32_t& rng, float len) {
    SimpleMeshData& w = k[S::Wood];
    float x = -.5f * len;
    while (x < .5f * len - .8f) {
        const float r = pick(rng, .36f, .46f), h = pick(rng, .32f, .45f);
        const int n = 1 + dice(rng, 3);
        for (int i = 0; i < n; ++i) {
            const float y = h * (2.0f * (float)i + 1.0f) + .012f * (float)i, s = pick(rng, -.04f, .04f);
            k.box(w, x + r + s, y, 0, r - .03f, h - .02f, .40f, ink::ply * pick(rng, .7f, 1.0f), i + 1 == n ? Standing : Sides);
            for (float e : { -1.0f, 1.0f })
                k.box(w, x + r + s, y + e * (h - .07f), .41f, r - .01f, .05f, .02f, ink::wood * .8f, Standing);
        }
        k.solid(x + r, h * (float)n, 0, r, h * (float)n, .42f, Surface::Wood);
        x += 2.0f * r + pick(rng, .06f, .3f);
    }
}

void board(Kit& k, uint32_t& rng, float) {
    static const char* const line[5][2] = { { "OPEN", "LATE" }, { "SOUP", "6.50" }, { "SHOES", "FIXED" }, { "KEYS", "CUT" }, { "HAIR", "CUTS" } };
    const int c = dice(rng, 5);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 a(0, .10f, s), up = normalize(Vec3(0, 1.0f, -s * .22f));
        k.sheet(k[S::Wood], a, Vec3(-.32f, 0, s * .24f), Vec3(.32f, 0, s * .24f), Vec3(.32f, 1.0f, s * .02f), Vec3(-.32f, 1.0f, s * .02f), ink::wood * .7f, true);
        k.sheet(k[S::Plaster], a, Vec3(-.27f, .10f, s * .230f), Vec3(.27f, .10f, s * .230f), Vec3(.27f, .94f, s * .046f), Vec3(-.27f, .94f, s * .046f), ink::black);
        for (int i = 0; i < 2; ++i)
            k.text(k[S::Plaster], line[c][i], Vec3(0, .70f - .28f * (float)i, s * (.110f + .0616f * (float)i)), Vec3(-s, 0, 0), up, .15f, i ? ink::yellow : ink::white);
    }
    k.solid(0, .5f, 0, .32f, .5f, .22f, Surface::Wood);
}

void siamese(Kit& k, uint32_t&, float) {
    SimpleMeshData& m = k[S::Metal];
    const Vec3 brass(.50f, .33f, .09f);
    k.pipe(m, Vec3(0, 0, 0), Vec3(0, .62f, 0), .06f, ink::red, 6);
    k.ball(m, 0, .66f, 0, .11f, .10f, .10f, brass, 4, 8);
    for (float s : { -1.0f, 1.0f }) {
        k.pipe(m, Vec3(.05f * s, .66f, .02f), Vec3(.17f * s, .66f, .16f), .055f, brass, 6);
        k.disc(m, Vec3(.17f * s, .66f, .16f), Vec3(.65f * s, 0, .75f), .075f, brass * .7f, 8);
    }
    k.solid(0, .38f, .03f, .20f, .38f, .13f);
}

// A pole on a weighted foot, higher than the shop, its flag half out in the wind.
void flag(Kit& k, uint32_t& rng, float) {
    static const Vec3 band[3][3] = { { ink::blue, ink::white, ink::orange }, { ink::green * 2.0f, ink::cream, ink::red }, { ink::red, ink::white, ink::blue } };
    const int c = dice(rng, 3);
    k.lathe(k[S::Stone], 0, 0, 0, { { .30f, 0 }, { .30f, .30f }, { .22f, .38f }, { 0, .39f } }, ink::stone, 8);
    k.pipe(k[S::Metal], Vec3(0, .36f, 0), Vec3(0, 9.0f, 0), .05f, ink::zinc, 6);
    k.ball(k[S::Metal], 0, 9.08f, 0, .11f, .11f, .11f, Vec3(.55f, .38f, .10f), 4, 6);
    auto wave = [](float u) { return .16f * std::sin(5.0f * u) * u; };
    for (int i = 0; i < 5; ++i)
        for (int j = 0; j < 3; ++j) {
            const float a = (float)i / 5.0f, b = (float)(i + 1) / 5.0f, y0 = 7.5f + .43f * (float)j;
            k.sheet(k[S::Plaster], Vec3(0, 0, 1), Vec3(.06f + 1.9f * a, y0 - .25f * a, wave(a)), Vec3(.06f + 1.9f * b, y0 - .25f * b, wave(b)),
                    Vec3(.06f + 1.9f * b, y0 + .43f - .25f * b, wave(b)), Vec3(.06f + 1.9f * a, y0 + .43f - .25f * a, wave(a)), band[c][j], true);
        }
    k.solid(0, .20f, 0, .29f, .20f, .29f, Surface::Stone);
    k.solid(0, 4.7f, 0, .06f, 4.25f, .06f);
}

void flowers(Kit& k, uint32_t& rng, float len) {
    static const Vec3 bloom[6] = { { .70f, .07f, .10f }, { .75f, .50f, .05f }, { .72f, .70f, .66f }, { .50f, .12f, .45f }, { .74f, .28f, .30f }, { .20f, .20f, .62f } };
    const float w = .5f * len;
    k.box(k[S::Wood], 0, .17f, -.17f, w, .17f, .20f, ink::wood * .7f);
    const int n = std::max(2, (int)(len / .46f));
    for (int row = 0; row < 2; ++row)
        for (int i = 0; i < n; ++i) {
            const float x = lerpf(-w + .05f, w - .05f, ((float)i + .5f) / (float)n), z = row ? -.17f : .18f, y = row ? .34f : 0.0f;
            k.lathe(k[S::Metal], x, y, z, { { .10f, 0 }, { .14f, .28f } }, ink::zinc, 6);
            const Vec3 c = bloom[dice(rng, 6)];
            k.ball(k[S::Grass], x, y + .32f, z, .13f, .12f, .13f, Vec3(.4f, .7f, .35f), 2, 6);
            for (int j = 0; j < 2; ++j) {
                const float a = PI * (float)j + (float)i, r = .08f;
                k.box(k[S::Plaster], x + r * std::sin(a), y + .46f + .03f * (float)(j & 1), z + r * std::cos(a), .075f, .05f, .06f, c, Standing);
            }
        }
    k.solid(0, .35f, 0, w, .35f, .36f, Surface::Wood);
}

// Somebody has the pavement up: a plate over the trench, spoil, a generator, barriers.
void dig(Kit& k, uint32_t& rng, float len) {
    SimpleMeshData& p = k[S::Plaster];
    SimpleMeshData& m = k[S::Metal];
    const float w = .5f * len, d = .76f;
    k.flat(k[S::Plaster], -w + 1.9f, -.50f, w - .9f, .42f, .026f, ink::soil * .8f);
    k.box(m, -w + 3.4f, .035f, -.04f, 1.15f, .016f, .58f, Vec3(.20f, .13f, .09f));
    k.box(k[S::Stone], w - 1.2f, .022f, -.04f, .06f, .022f, .50f, ink::concrete, Standing);
    for (int i = 0; i < 4; ++i)
        k.ball(k[S::Plaster], w - 1.7f + .42f * (float)i, .10f, pick(rng, -.35f, -.15f), .42f, pick(rng, .28f, .55f), .34f, ink::soil * pick(rng, 1.1f, 1.7f), 3, 6);
    // Generator, with its lamp mast down.
    const Vec3 amber(.60f, .33f, .03f);
    k.box(p, -w + .85f, .60f, -.12f, .62f, .38f, .38f, amber, Whole);
    k.box(m, -w + .85f, .16f, -.12f, .66f, .06f, .40f, ink::black);
    for (int i = 0; i < 5; ++i) k.box(m, -w + .55f + .15f * (float)i, .62f, .265f, .045f, .22f, .006f, ink::black, Front);
    k.pipe(m, Vec3(-w + 1.25f, .95f, -.2f), Vec3(-w + 1.25f, 1.25f, -.2f), .03f, ink::black, 6);
    k.pipe(p, Vec3(-w + 1.47f, .30f, 0), Vec3(-w + 2.6f, .05f, .1f), .018f, ink::orange, 3);
    // Boards on the street side and at the ends.
    auto barrier = [&](Kit b, float half) {
        SimpleMeshData& q = b[S::Plaster];
        for (float y : { .48f, .88f })
            for (int i = 0; i < 6; ++i)
                b.box(q, lerpf(-half, half, ((float)i + .5f) / 6.0f), y, 0, half / 6.0f, .09f, .014f, (i & 1) ? ink::white : ink::orange, Front | Back | Top | Under);
        for (float s : { -1.0f, 1.0f }) {
            b.pipe(b[S::Metal], Vec3(s * half * .9f, 0, -.0f), Vec3(s * half * .9f, 1.0f, 0), .022f, ink::steel);
            b.box(b.glow(), s * half * .9f, 1.07f, 0, .06f, .06f, .04f, Vec3(.80f, .36f, .03f), Whole);
        }
        b.solid(0, .5f, 0, half, .5f, .06f, Surface::Wood);
    };
    const int n = std::max(2, (int)(len / 2.2f));
    for (int i = 0; i < n; ++i) barrier(k.in(lerpf(-w, w, ((float)i + .5f) / (float)n), 0, d), w / (float)n - .06f);
    for (float s : { -1.0f, 1.0f }) barrier(k.in(s * (w - .08f), 0, 0, HALF_PI), .62f);
    k.pipe(k[S::Wood], Vec3(w - .75f, .05f, .25f), Vec3(w - .95f, 1.25f, -.55f), .02f, ink::ply, 4);
    k.solid(-w + .85f, .52f, -.12f, .62f, .52f, .40f);
    k.solid(w - 1.1f, .28f, -.25f, .8f, .28f, .35f, Surface::Dirt);
}

} // namespace

const Item& wallItem(Wall i) {
    static const Item all[(int)Wall::Count] = {
        { subway, 4.8f, 1.54f, 3.1f, 2 },   { fruit, 3.8f, 1.24f, 2.7f, 1 },  { cafe, 5.4f, 1.66f, 2.7f, 1 }, { docks, 6.4f, 1.66f, 2.0f, 1 },
        { hatch, 1.7f, .86f, .2f, 0 },      { bins, 1.98f, .66f, 1.1f, 0 },   { dumpster, 2.1f, 1.22f, 1.5f, 1 }, { crates, 2.8f, .88f, 2.8f, 1 },
        { board, .66f, .50f, 1.05f, 0 },    { siamese, .46f, .34f, .8f, 0 },  { flag, 4.2f, .64f, 9.2f, 2 }, { dig, 7.4f, 1.66f, 1.6f, 1 },
        { flowers, 2.4f, .74f, .95f, 1 } };
    return all[(int)i];
}

} // namespace nystreet
} // namespace pm
