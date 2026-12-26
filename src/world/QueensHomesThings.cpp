// QueensHomesThings.cpp - what stands about in the gardens and yards: saints, lions
// and flamingos, tomatoes on canes and figs wrapped for the winter, pools, swings,
// washing, garages. Each a few dozen triangles: there are eleven hundred plots.
#include "QueensHomesKit.h"

namespace pm { namespace queenspart { namespace qhomes {

// ================================= green =====================================
void bush(Kit& k, float x, float y, float z, float r, const Vec3& col, int sides) { k.lathe(k[S::Grass], x, y, z,
    { { .9f * r, 0 }, { .82f * r, 1.05f * r }, { 0, 1.5f * r } }, col, sides); }
void rose(Kit& k, float x, float z, float high, const Vec3& bloom, uint32_t& rng) {
    const float r = .30f * high + .08f;
    k.ball(k[S::Grass], x, .55f * high, z, r, .45f * high, r, kLeafy * pick(rng, .7f, .95f), 2, 5);
    for (int i = 0; i < 3; ++i) {
        const float a = TWO_PI * ((float)i + rnd(rng)) / 3.0f, q = r * pick(rng, .55f, .95f);
        k.lathe(k[S::Plaster], x + q * std::sin(a), high * pick(rng, .60f, .92f), z + q * std::cos(a), { { .085f, 0 }, { 0, .07f } },
            bloom * pick(rng, .85f, 1.1f), 4);
    }
}
void bed(Kit& k, float x0, float x1, float z0, float z1, const Vec3& soil, const Vec3& edge) {
    if (x0 > x1) std::swap(x0, x1);
    k.flat(k[S::Soil], x0, z0, x1, z1, .06f, soil);
    for (float z : { z0, z1 }) k.box(k[S::Stone], .5f * (x0 + x1), .055f, z, .5f * (x1 - x0) + .05f, .055f, .05f, edge, Front | Back | Top);
    for (float x : { x0, x1 }) k.box(k[S::Stone], x, .055f, .5f * (z0 + z1), .05f, .050f, .5f * (z1 - z0), edge, Right | Left | Top);
}
void flowers(Kit& k, float x0, float x1, float z0, float z1, int n, uint32_t& rng) {
    const Vec3 a = kBloom[dice(rng, 7)], b = kBloom[dice(rng, 7)];
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(x0, x1, rnd(rng)), z = lerpf(z0, z1, rnd(rng)), h = pick(rng, .16f, .34f);
        k.sheet(k[S::Grass], Vec3(0, .3f, 1), Vec3(x - .05f, .03f, z), Vec3(x + .05f, .03f, z), Vec3(x + .02f, h, z), Vec3(x - .02f, h, z),
            kLeafy * .85f);
        k.lathe(k[S::Plaster], x, h, z, { { .085f, 0 }, { 0, .06f } }, i & 1 ? a : b, 4);
    }
}
void figWrapped(Kit& k, float x, float z, float high, const Vec3& wrap) {
    // Tied up in sacking and roofing felt against the frost, a bucket on its head.
    k.lathe(k[S::Plaster], x, 0, z, { { .20f, 0 }, { .34f, .4f }, { .30f, .55f * high }, { .12f, high } }, wrap, 6);
    for (float y : { .38f, .62f }) k.lathe(k[S::Moulded], x, y * high, z, { { .36f - .12f * y, -.03f }, { .355f - .13f * y, .03f } }, kWhite * .7f,
        6);
    k.lathe(k[S::Metal], x, high - .10f, z, { { .19f, 0 }, { .15f, .26f }, { 0, .27f } }, kCloth[2], 6);
}
void canes(Kit& k, float x0, float x1, float z0, float z1, int rows, uint32_t& rng) {
    if (x0 > x1) std::swap(x0, x1);
    k.flat(k[S::Soil], x0, z0, x1, z1, .035f, kEarth);
    const int n = std::max(2, (int)((x1 - x0) / .95f));
    for (int r = 0; r < rows; ++r) {
        const float z = lerpf(z0, z1, ((float)r + .5f) / (float)rows);
        for (int i = 0; i < n; ++i) {
            const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n), h = pick(rng, 1.15f, 1.5f);
            face(k, k[S::Softwood], x - .02f, x + .02f, h * .9f, h + .22f, z, kPine);
            k.ball(k[S::Grass], x, .60f * h, z, .25f, .44f * h, .22f, kLeafy * pick(rng, .75f, 1.0f), 2, 4);
            k.lathe(k[S::Plaster], x + pick(rng, -.14f, .14f), h * pick(rng, .45f, .65f), z + .19f, { { .07f, 0 }, { 0, .07f } },
                rnd(rng) < .75f ? kBloom[0] : Vec3(.42f, .48f, .10f), 3);
        }
    }
}

// =============================== ornaments ===================================
void saint(Kit& k, float x, float z) {
    // In a grotto made of half a bathtub, painted sky blue inside.
    Mesh &p = k[S::Plaster], &s = k[S::Stone];
    slab(k, s, x - .42f, x + .42f, 0, .14f, z - .36f, z + .34f, kGranite);
    Vec3 last[2];
    for (int i = 0; i <= 4; ++i) {
        const float a = PI * (float)i / 4;
        const Vec3 rim(x - .40f * std::cos(a), .14f + .62f + .40f * std::sin(a), z + .10f), back(x - .22f * std::cos(a),
            .14f + .62f + .24f * std::sin(a), z - .24f);
        if (i) {
            const Vec3 mid = Vec3(x, .76f, z) - (rim + last[0]) * .5f;
            k.sheet(p, mid, last[0], rim, back, last[1], Vec3(.22f, .42f, .60f));
            k.sheet(p, mid * -1.0f, last[0], rim, back, last[1], kWhite);
        }
        last[0] = rim; last[1] = back;
    }
    for (float q : { -1.0f, 1.0f }) k.sheet(p, Vec3(-q, 0, .3f), Vec3(x + q * .40f, .14f, z + .10f), Vec3(x + q * .22f, .14f, z - .24f),
        Vec3(x + q * .22f, .76f, z - .24f), Vec3(x + q * .40f, .76f, z + .10f), Vec3(.22f, .42f, .60f), true);
    face(k, p, x - .22f, x + .22f, .14f, .98f, z - .24f, Vec3(.22f, .42f, .60f));
    k.lathe(p, x, .14f, z, { { .13f, 0 }, { .12f, .46f }, { .05f, .56f } }, Vec3(.20f, .32f, .58f), 6);
    k.ball(p, x, .75f, z, .06f, .075f, .06f, kWhite, 3, 6);
    k.box(p, x, .50f, z + .10f, .035f, .09f, .03f, kWhite, kFace3 | Top);
}
void lion(Kit& k, float x, float y, float z, const Vec3& c) {
    Mesh& m = k[S::Stone];
    slab(k, m, x - .13f, x + .13f, y, y + .06f, z - .20f, z + .20f, c * .9f);
    k.ball(m, x, y + .19f, z - .08f, .10f, .15f, .13f, c, 3, 5);        // haunches, chest, mane, muzzle
    k.box(m, x, y + .17f, z + .07f, .075f, .12f, .05f, c, Sides);
    k.ball(m, x, y + .36f, z + .05f, .12f, .13f, .11f, c * .85f, 3, 5);
    k.box(m, x, y + .33f, z + .16f, .05f, .045f, .05f, c * 1.1f, kFace3 | Top);
    for (float s : { -.06f, .06f }) k.box(m, x + s, y + .09f, z + .15f, .03f, .03f, .05f, c * 1.05f, kFace3 | Top);
}
void flamingo(Kit& p, float x, float z, float yaw) {
    Kit k = p.in(x, 0, z, yaw);
    Mesh &m = k[S::Plaster], &w = k[S::Metal];
    for (float s : { -.04f, .04f }) k.sheet(w, Vec3(0, 0, 1), Vec3(s - .008f, 0, 0), Vec3(s + .008f, 0, 0), Vec3(s + .008f, .42f, 0),
        Vec3(s - .008f, .42f, 0), kIron, true);
    nymesh::ball(m, k.at(Vec3(0, .50f, -.03f)), Vec3(.14f, .12f, .16f), kPink, 2, 6);
    k.pipe(m, Vec3(0, .54f, .09f), Vec3(0, .74f, .17f), .028f, kPink, 3);
    k.pipe(m, Vec3(0, .74f, .17f), Vec3(0, .84f, .10f), .026f, kPink, 3);
    nymesh::ball(m, k.at(Vec3(0, .85f, .12f)), Vec3(.04f, .04f, .04f), kPink, 2, 4);
    k.pipe(m, Vec3(0, .85f, .14f), Vec3(0, .79f, .22f), .014f, ink::black, 3);
}
void gnome(Kit& k, float x, float z, const Vec3& hat) {
    Mesh& m = k[S::Plaster];
    k.lathe(m, x, 0, z, { { .10f, 0 }, { .12f, .12f }, { .07f, .26f } }, kCloth[2], 6);
    k.ball(m, x, .30f, z, .065f, .065f, .065f, Vec3(.60f, .38f, .28f), 2, 5);
    k.lathe(m, x, .32f, z, { { .085f, 0 }, { 0, .22f } }, hat, 6);
    k.box(m, x, .23f, z + .07f, .05f, .06f, .025f, kWhite, kFace3);
}
void flagOn(Kit& k, float x, float y, float z, const Vec3& a, const Vec3& b) {
    const Vec3 tip(x, y + .85f, z + 1.15f);
    k.pipe(k[S::Enamel], Vec3(x, y, z), tip, .016f, kWhite, 4);
    k.ball(k[S::GoldLeaf], tip.x, tip.y, tip.z, .035f, .035f, .035f, kGilt, 2, 4);
    // Three bands hanging from the pole's outer half, the far corner lower.
    for (int i = 0; i < 3; ++i) {
        const float t0 = .35f + .2f * (float)i, t1 = t0 + .2f;
        auto on = [&](float t, float d) { return Vec3(x + .05f * std::sin(9.0f * t + d), y + .85f * t - d, z + 1.15f * t); };
        k.sheet(k[S::Plaster], Vec3(1, 0, 0), on(t0, 0), on(t1, 0), on(t1, .95f), on(t0, .95f), i == 1 ? b : a, true);
    }
}

// =============================== furniture ===================================
void bin(Kit& k, float x, float z, const Vec3& col) {
    k.box(k[S::Plaster], x, .50f, z, .26f, .46f, .28f, col, Sides);
    k.sheet(k[S::Plaster], Vec3(0, 1, .2f), Vec3(x - .29f, 1.03f, z - .32f), Vec3(x + .29f, 1.03f, z - .32f), Vec3(x + .29f, .95f, z + .33f),
        Vec3(x - .29f, .95f, z + .33f), col * 1.15f, true);
    for (float s : { -.2f, .2f }) k.disc(k[S::Moulded], Vec3(x + s * 1.4f, .10f, z - .22f), Vec3(s, 0, 0), .10f, ink::black, 6);
}
void trashCan(Kit& k, float x, float z) {
    k.lathe(k[S::ZincSheet], x, 0, z, { { .22f, 0 }, { .26f, .58f }, { .285f, .60f }, { 0, .70f } }, kZinc * .75f, 6);
}
void gardenChair(Kit& p, float x, float z, float yaw, const Vec3& col) {
    Kit k = p.in(x, 0, z, yaw);                                         // one piece of plastic, with arms
    Mesh& m = k[S::Plaster];
    k.sheet(m, Vec3(0, 1, 0), Vec3(-.24f, .42f, -.22f), Vec3(.24f, .42f, -.22f), Vec3(.24f, .44f, .23f), Vec3(-.24f, .44f, .23f), col, true);
    k.sheet(m, Vec3(0, 0, 1), Vec3(-.23f, .42f, -.22f), Vec3(.23f, .42f, -.22f), Vec3(.20f, .84f, -.30f), Vec3(-.20f, .84f, -.30f), col, true);
    for (float s : { -.23f, .23f }) {
        k.sheet(m, Vec3(s, 0, 0), Vec3(s * 1.1f, 0, .26f), Vec3(s * 1.1f, 0, .19f), Vec3(s, .63f, .12f), Vec3(s, .63f, .22f), col * .95f, true);
        k.sheet(m, Vec3(s, 0, 0), Vec3(s * 1.1f, 0, -.28f), Vec3(s * 1.1f, 0, -.21f), Vec3(s, .60f, -.17f), Vec3(s, .60f, -.27f), col * .95f, true);
        k.sheet(m, Vec3(0, 1, 0), Vec3(s - .03f, .62f, -.26f), Vec3(s + .03f, .62f, -.26f), Vec3(s + .03f, .64f, .23f), Vec3(s - .03f, .64f, .23f),
            col);
    }
}
void lawnChair(Kit& p, float x, float z, float yaw, const Vec3& web) {
    Kit k = p.in(x, 0, z, yaw);
    Mesh &m = k[S::Metal], &c = k[S::Plaster];
    for (float s : { -.27f, .27f }) {
        k.pipe(m, Vec3(s, 0, .25f), Vec3(s, .90f, -.28f), .014f, kZinc * 1.3f, 3);
        k.pipe(m, Vec3(s, 0, -.25f), Vec3(s, .60f, .24f), .014f, kZinc * 1.3f, 3);
        k.sheet(c, Vec3(0, 1, 0), Vec3(s - .03f, .62f, -.24f), Vec3(s + .03f, .62f, -.24f), Vec3(s + .03f, .62f, .24f), Vec3(s - .03f, .62f, .24f),
            kVinyl);
    }
    k.sheet(c, Vec3(0, 1, 0), Vec3(-.26f, .40f, -.02f), Vec3(.26f, .40f, -.02f), Vec3(.26f, .43f, .26f), Vec3(-.26f, .43f, .26f), web, true);
    k.sheet(c, Vec3(0, .3f, 1), Vec3(-.26f, .42f, -.03f), Vec3(.26f, .42f, -.03f), Vec3(.26f, .88f, -.27f), Vec3(-.26f, .88f, -.27f), web, true);
    k.sheet(c, Vec3(0, .4f, 1), Vec3(-.09f, .43f, .27f), Vec3(.09f, .43f, .27f), Vec3(.09f, .42f, -.01f), Vec3(-.09f, .42f, -.01f), kVinyl);
    k.sheet(c, Vec3(0, .3f, 1), Vec3(-.09f, .44f, -.02f), Vec3(.09f, .44f, -.02f), Vec3(.09f, .88f, -.255f), Vec3(-.09f, .88f, -.255f), kVinyl);
}
void table(Kit& k, float x, float z, float hx, float hz, float y, const Vec3& col) {
    k.box(k[S::Plaster], x, y, z, hx, .02f, hz, col, Standing);
    for (float a : { -.86f, .86f }) k.sheet(k[S::Metal], Vec3(a, 0, 0), Vec3(x + a * hx, 0, z - .8f * hz), Vec3(x + a * hx, 0, z - .66f * hz),
        Vec3(x + a * hx, y, z + .8f * hz), Vec3(x + a * hx, y, z + .66f * hz), kZinc, true);
    for (float a : { -.86f, .86f }) k.sheet(k[S::Metal], Vec3(a, 0, 0), Vec3(x + a * hx, 0, z + .8f * hz), Vec3(x + a * hx, 0, z + .66f * hz),
        Vec3(x + a * hx, y, z - .8f * hz), Vec3(x + a * hx, y, z - .66f * hz), kZinc, true);
}
void barbecue(Kit& k, float x, float z, int look) {
    Mesh& m = k[S::Metal];
    if (look % 2) {                                                     // a kettle on three legs
        k.lathe(m, x, .52f, z, { { .06f, 0 }, { .25f, .14f }, { .29f, .26f }, { .25f, .42f }, { .06f, .52f }, { 0, .53f } },
            look % 3 ? ink::black * 1.6f : Vec3(.34f, .05f, .04f), 8);
        for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3; k.pipe(m, Vec3(x + .16f * std::sin(a), .60f, z + .16f * std::cos(a)),
            Vec3(x + .30f * std::sin(a), 0, z + .30f * std::cos(a)), .012f, kZinc, 3); }
    } else {                                                            // gas, with a shelf each side
        slab(k, m, x - .42f, x + .42f, .10f, .82f, z - .26f, z + .26f, kIron * 2.0f, Sides);
        k.lathe(k[S::Metal], x, .0f, z + .36f, { { .13f, .02f }, { .15f, .2f }, { .06f, .36f }, { 0, .38f } }, kVinyl, 6);
        k.box(m, x, .99f, z, .42f, .17f, .27f, kIron * 1.4f, Standing);
        k.box(k[S::Softwood], x, .84f, z, .78f, .02f, .24f, kPine, Whole);
    }
}
void washing(Kit& k, const Vec3& a, const Vec3& b, uint32_t& rng) {
    k.pipe(k[S::Metal], a, b, .007f, kVinyl, 3);
    const Vec3 d = normalizeSafe(b - a, Vec3(1, 0, 0));
    const float len = length(b - a);
    static const Vec3 kWash[6] = { { .70f, .69f, .66f }, { .66f, .64f, .62f }, { .20f, .32f, .52f }, { .58f, .16f, .14f }, { .62f, .54f, .30f },
        { .26f, .44f, .36f } };
    for (float s = .35f; s < len - .5f; s += pick(rng, .62f, 1.05f)) {
        const float w = pick(rng, .20f, .46f), h = w > .36f ? pick(rng, .8f, 1.2f) : pick(rng, .4f, .75f), blow = pick(rng, -.10f, .10f);
        const Vec3 p = a + d * s, q = p + d * w, n = cross(kUp, d) * blow;
        k.sheet(k[S::Plaster], cross(kUp, d), p, q, q - kUp * h + n, p - kUp * h + n, kWash[dice(rng, 6)], true);
    }
}
void pram(Kit& k, float x, float z, const Vec3& col) {
    Mesh &m = k[S::Metal], &c = k[S::Plaster];
    k.sheet(c, Vec3(0, 0, 1), Vec3(x - .30f, .42f, z + .19f), Vec3(x + .30f, .42f, z + .19f), Vec3(x + .42f, .74f, z + .21f),
        Vec3(x - .42f, .74f, z + .21f), col, true);
    k.sheet(c, Vec3(0, 0, -1), Vec3(x - .30f, .42f, z - .19f), Vec3(x + .30f, .42f, z - .19f), Vec3(x + .42f, .74f, z - .21f),
        Vec3(x - .42f, .74f, z - .21f), col, true);
    for (float s : { -1.0f, 1.0f }) k.sheet(c, Vec3(s, 0, 0), Vec3(x + s * .30f, .42f, z - .19f), Vec3(x + s * .30f, .42f, z + .19f),
        Vec3(x + s * .42f, .74f, z + .21f), Vec3(x + s * .42f, .74f, z - .21f), col, true);
    for (int i = 0; i < 2; ++i) {                                       // the hood, folding over one end
        const float a = HALF_PI * (float)i / 2, b = HALF_PI * (float)(i + 1) / 2;
        k.sheet(c, Vec3(std::cos(a), std::sin(a), 0), Vec3(x + .42f * std::cos(a), .74f + .36f * std::sin(a), z - .21f), Vec3(x + .42f * std::cos(a),
            .74f + .36f * std::sin(a), z + .21f), Vec3(x + .42f * std::cos(b), .74f + .36f * std::sin(b), z + .21f), Vec3(x + .42f * std::cos(b),
            .74f + .36f * std::sin(b), z - .21f), col * 1.2f, true);
    }
    for (float a : { -.28f, .28f }) for (float b : { -.22f, .22f }) k.disc(m, Vec3(x + a, .17f, z + b), Vec3(0, 0, b), .17f, kZinc * .6f, 6);
    k.pipe(m, Vec3(x - .40f, .72f, z), Vec3(x - .68f, .98f, z), .015f, kZinc, 3);
}
void letterBox(Kit& k, float x, float z, const Vec3& col) {
    slab(k, k[S::Softwood], x - .045f, x + .045f, 0, 1.0f, z - .045f, z + .045f, kPine * .8f, Sides);
    slab(k, k[S::Metal], x - .10f, x + .10f, 1.0f, 1.20f, z - .24f, z + .24f, col, Whole);
    k.box(k[S::Metal], x + .115f, 1.18f, z - .08f, .008f, .09f, .03f, kBloom[0], Right | Left | Front | Back);
}
void library(Kit& k, float x, float z, const Vec3& col, uint32_t& rng) {
    // Take a book, leave a book: a cupboard on a post with a roof of its own.
    Mesh& w = k[S::Wood];
    slab(k, w, x - .06f, x + .06f, 0, .95f, z - .06f, z + .06f, kPine * .8f, Sides);
    slab(k, w, x - .32f, x + .32f, .95f, 1.55f, z - .20f, z + .18f, col, Whole);
    folded(k, true, x, 1.55f, z - .01f, .32f, { { -.19f, 0 }, { 0, .20f }, { .19f, 0 } }, .08f, kShingle[1], S::SignBoard, col, kWhite);
    face(k, w, x - .27f, x + .27f, 1.0f, 1.50f, z + .185f, kPine * .35f);
    for (int s = 0; s < 2; ++s)
        for (float b = -.25f; b < .22f; ) { const float t = pick(rng, .035f, .07f), h = pick(rng, .14f, .20f);
            face(k, k[S::Plaster], x + b, x + b + t, 1.02f + .25f * (float)s, 1.02f + h + .25f * (float)s, z + .20f, kDoors[dice(rng, 9)] * 1.3f);
            b += t + .008f; }
}
void dish(Kit& p, float x, float y, float z, float yaw) {
    Kit k = p.in(x, y, z, yaw);
    Mesh& m = k[S::Metal];
    k.pipe(m, Vec3(0, 0, 0), Vec3(0, .42f, 0), .02f, kZinc, 3);
    const Vec3 c(0, .55f, .10f), n = normalize(Vec3(0, .55f, 1)), r(1, 0, 0), u = cross(n, r);
    for (int i = 0; i < 6; ++i) {
        const float a = TWO_PI * (float)i / 6, b = TWO_PI * (float)(i + 1) / 6;
        const Vec3 q = c + n * .09f + (r * std::cos(a) + u * std::sin(a)) * .36f, t = c + n * .09f + (r * std::cos(b) + u * std::sin(b)) * .36f;
        k.tri(m, n, c, q, t, kVinyl);
        k.tri(m, n * -1.0f, c, q, t, kVinyl * .7f);
    }
    k.pipe(m, c - u * .30f, c + n * .42f, .011f, kZinc, 3);
    k.box(m, c.x, c.y + n.y * .42f, c.z + n.z * .42f, .035f, .035f, .06f, kVinyl, Whole);
}

// ================================= yards =====================================
void shed(Kit& k, float x, float z, float hx, float hz, const Vec3& col) {
    slab(k, k[S::Wood], x - hx, x + hx, 0, 1.9f, z - hz, z + hz, col, Sides);
    folded(k, true, x, 1.9f, z, hx, { { -hz, 0 }, { -hz * .55f, .42f }, { hz * .55f, .42f }, { hz, 0 } }, .08f, kShingle[3], S::Wood, col,
        kWhite * .85f);
    slab(k, k[S::SignBoard], x - .55f, x + .55f, .05f, 1.75f, z - hz - .03f, z - hz, kWhite * .8f, Right | Left | Top | Back);
    k.sheet(k[S::Wood], Vec3(0, 0, -1), Vec3(x - .02f, .05f, z - hz - .04f), Vec3(x + .02f, .05f, z - hz - .04f),
        Vec3(x + .02f, 1.75f, z - hz - .04f), Vec3(x - .02f, 1.75f, z - hz - .04f), kIron);
}
void arbour(Kit& k, float x0, float x1, float z0, float z1, uint32_t& rng) {
    // Pipes and wire with a vine over them, grapes under it, a table in the shade.
    const float y = 2.25f;
    for (float x : { x0, x1 }) for (float z : { z0, z1 }) k.pipe(k[S::ZincSheet], Vec3(x, 0, z), Vec3(x, y, z), .028f, kZinc * .8f, 3);
    for (int i = 0; i < 2; ++i) for (int j = 0; j < 2; ++j) {
        const float a = lerpf(x0, x1, .25f + .5f * (float)i), b = lerpf(z0, z1, .25f + .5f * (float)j);
        k.ball(k[S::Grass], a, y + pick(rng, .02f, .12f), b, .31f * (x1 - x0), .18f, .31f * (z1 - z0), kLeafy * pick(rng, .7f, 1.0f), 2, 6);
        if ((i + j) & 1) k.lathe(k[S::Plaster], a, y - .32f, b, { { 0, 0 }, { .08f, .16f }, { .05f, .24f } }, Vec3(.17f, .07f, .20f), 4);
    }
    table(k, .5f * (x0 + x1), .5f * (z0 + z1), .8f, .42f, .74f, kVinyl);
    gardenChair(k, .5f * (x0 + x1) + .4f, .5f * (z0 + z1) + .72f, PI, kVinyl);
}
void pool(Kit& k, float x, float z, float r) {
    // Above ground: a corrugated ring, a rim, a ladder over it.
    k.lathe(k[S::Metal], x, 0, z, { { r, 0 }, { r, 1.12f }, { r - .08f, 1.16f }, { r - .08f, .98f } }, Vec3(.52f, .60f, .64f), 12);
    k.disc(k[S::Metal], Vec3(x, 1.0f, z), Vec3(0, 1, 0), r - .06f, kPoolBlue, 12);
    for (float s : { -.2f, .2f }) k.pipe(k[S::Metal], Vec3(x + s, 0, z - r - .5f), Vec3(x + s, 1.65f, z - r - .02f), .018f, kVinyl, 3);
    for (int i = 1; i < 4; ++i) k.box(k[S::Plaster], x, .35f * (float)i, z - r - .5f + .14f * (float)i, .2f, .015f, .06f, kVinyl, Top | Back);
    k.hoop(k[S::Plaster], Vec3(x + .35f * r, 1.05f, z + .2f * r), Vec3(0, 1, 0), .22f, .44f, kBloom[5], 6);
}
void swing(Kit& k, float x, float z) {
    const Vec3 c = kCloth[2];
    for (float s : { -1.5f, 1.5f }) for (float q : { -.8f, .8f }) k.pipe(k[S::Metal], Vec3(x + s * 1.1f, 0, z + q), Vec3(x + s, 2.2f, z), .03f, c, 3);
    k.pipe(k[S::Metal], Vec3(x - 1.5f, 2.2f, z), Vec3(x + 1.5f, 2.2f, z), .032f, c, 3);
    for (float s : { -.7f, .55f }) {
        const float d = s > 0 ? .25f : 0;                               // somebody has just left
        for (float q : { -.2f, .2f }) k.sheet(k[S::Metal], Vec3(0, 0, 1), Vec3(x + s + q - .01f, .5f + .5f * d * d, z + d), Vec3(x + s + q + .01f,
            .5f + .5f * d * d, z + d), Vec3(x + s + q + .01f, 2.2f, z), Vec3(x + s + q - .01f, 2.2f, z), kZinc, true);
        k.sheet(k[S::Plaster], Vec3(0, 1, 0), Vec3(x + s - .24f, .5f + .5f * d * d, z + d - .1f), Vec3(x + s + .24f, .5f + .5f * d * d, z + d - .1f),
            Vec3(x + s + .24f, .5f + .5f * d * d, z + d + .1f), Vec3(x + s - .24f, .5f + .5f * d * d, z + d + .1f), kBloom[2], true);
    }
}
void trampoline(Kit& k, float x, float z, float r) {
    k.disc(k[S::Moulded], Vec3(x, .78f, z), Vec3(0, 1, 0), r - .2f, ink::black * 1.3f, 8);
    k.hoop(k[S::Plaster], Vec3(x, .80f, z), Vec3(0, 1, 0), r - .22f, r, kCloth[2], 8);
    for (int i = 0; i < 5; ++i) {
        const float a = TWO_PI * (float)i / 5, b = TWO_PI * (float)(i + 1) / 5;
        const Vec3 p(x + r * std::sin(a), 0, z + r * std::cos(a)), q(x + r * std::sin(b), 0, z + r * std::cos(b));
        k.pipe(k[S::ZincSheet], p, p + kUp * 2.4f, .025f, kZinc, 3);
        k.sheet(k[S::Enamel], (p + q) * .5f - Vec3(x, 0, z), p + kUp * 2.31f, q + kUp * 2.31f, q + kUp * 2.35f, p + kUp * 2.35f, ink::black * 1.5f,
            true);
    }
}
void treeHouse(Kit& k, float x, float z, float y, const Vec3& col) {
    Mesh& w = k[S::Wood];
    k.pipe(w, Vec3(x, 0, z), Vec3(x, y + 2.6f, z), .24f, Vec3(.20f, .15f, .11f), 7);
    slab(k, w, x - 1.15f, x + 1.15f, y - .10f, y, z - 1.0f, z + 1.0f, kPine, Whole);
    slab(k, w, x - .85f, x + .85f, y, y + 1.25f, z - .7f, z + .8f, col, Sides);
    folded(k, true, x, y + 1.25f, z + .05f, .85f, { { -.75f, 0 }, { 0, .6f }, { .75f, 0 } }, .16f, kShingle[2], S::Softwood, col, kPine);
    k.sheet(w, Vec3(0, 0, -1), Vec3(x - .3f, y, z - .715f), Vec3(x + .3f, y, z - .715f), Vec3(x + .3f, y + .95f, z - .715f), Vec3(x - .3f, y + .95f,
        z - .715f), kIron);
    for (float s : { -.2f, .2f }) k.pipe(w, Vec3(x + s - .7f, 0, z - 1.5f), Vec3(x + s - .7f, y + .25f, z - 1.02f), .025f, kPine, 3);
    for (float t = .3f; t < y; t += .34f) k.box(w, x - .7f, t, z - 1.5f + .48f * t / (y + .25f), .2f, .018f, .025f, kPine, Top | Back);
    for (int i = 0; i < 3; ++i) k.ball(k[S::Grass], x + 1.3f * std::sin(2.1f * (float)i), y + 3.1f, z + 1.3f * std::cos(2.1f * (float)i), 1.8f, 1.3f,
        1.8f, kLeafy * (.75f + .08f * (float)i), 4, 6);
}
void dogHouse(Kit& p, float x, float z, float yaw, const Vec3& col) {
    Kit k = p.in(x, 0, z, yaw);
    slab(k, k[S::Wood], -.36f, .36f, 0, .55f, -.45f, .45f, col, Sides);
    folded(k, false, 0, .55f, 0, .45f, { { -.36f, 0 }, { 0, .32f }, { .36f, 0 } }, .07f, kShingle[1], S::SignBoard, col, kWhite);
    face(k, k[S::Enamel], -.17f, .17f, .02f, .44f, .465f, ink::black);
    k.lathe(k[S::ZincSheet], .5f, 0, .75f, { { .13f, 0 }, { .10f, .07f }, { 0, .05f } }, kZinc, 6);
}
void slide(Kit& k, float x, float z) {
    Mesh& p = k[S::Plaster];
    const Vec3 a = kBloom[2], b = kBloom[0];
    k.sheet(p, Vec3(0, 1, .8f), Vec3(x - .24f, 1.5f, z), Vec3(x + .24f, 1.5f, z), Vec3(x + .24f, .18f, z + 1.9f), Vec3(x - .24f, .18f, z + 1.9f), a,
        true);
    for (float s : { -1.0f, 1.0f }) {
        k.sheet(p, Vec3(s, 0, 0), Vec3(x + s * .24f, 1.5f, z), Vec3(x + s * .24f, .18f, z + 1.9f), Vec3(x + s * .24f, .34f, z + 1.9f),
            Vec3(x + s * .24f, 1.66f, z), a * .9f, true);
        k.pipe(k[S::Metal], Vec3(x + s * .24f, 0, z - .75f), Vec3(x + s * .24f, 2.0f, z), .02f, b, 3);
    }
    for (float t = .3f; t < 1.5f; t += .3f) k.box(p, x, t, z - .75f + .375f * t, .24f, .015f, .05f, b, Top | Back);
}
void hoop(Kit& k, float x, float z, float y, bool pole) {
    if (pole) { k.pipe(k[S::Ironwork], Vec3(x, 0, z - .75f), Vec3(x, y + .3f, z - .75f), .055f, kIron * 1.6f, 6);
        k.pipe(k[S::Ironwork], Vec3(x, y + .3f, z - .75f), Vec3(x, y + .35f, z - .04f), .04f, kIron * 1.6f, 4); }
    slab(k, k[S::Plaster], x - .82f, x + .82f, y - .12f, y + .90f, z - .04f, z, kVinyl, Whole);
    for (int i = 0; i < 4; ++i) {                                       // the square over the ring
        const float hx = i < 2 ? .30f : .025f, hy = i < 2 ? .025f : .21f, cx = i < 2 ? 0 : i == 2 ? -.275f : .275f,
            cy = i < 2 ? (i ? .44f : .07f) : .255f;
        face(k, k[S::Plaster], x + cx - hx, x + cx + hx, y + cy - hy, y + cy + hy, z + .012f + .004f * (float)(i / 2), kBloom[0]);
    }
    k.hoop(k[S::Metal], Vec3(x, y, z + .33f), Vec3(0, 1, 0), .20f, .25f, kBloom[5], 8);
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8, b = TWO_PI * ((float)i + (i & 1 ? 1.0f : -1.0f)) / 8;
        const Vec3 p(x + .22f * std::sin(a), y, z + .33f + .22f * std::cos(a)), q(x + .13f * std::sin(b), y - .42f, z + .33f + .13f * std::cos(b)),
            s = Vec3(std::cos(a), 0, -std::sin(a)) * .012f;
        k.sheet(k[S::Moulded], Vec3(std::sin(a), 0, std::cos(a)), p - s, p + s, q + s, q - s, kWhite, true);
    }
}
void garage(Kit& k, float x0, float x1, float z0, float z1, const Vec3& wall, const Vec3& door, int look) {
    const float w = .5f * (x1 - x0), x = .5f * (x0 + x1), high = 2.35f;
    const S made = look % 5 < 2 ? S::Brick : look % 5 < 4 ? S::CinderBlock : S::Stucco;
    slab(k, k[made], x0, x1, 0, high, z0, z1, wall, Sides);
    if (look % 3 == 0) folded(k, false, x, high, .5f * (z0 + z1), .5f * (z1 - z0), { { -w, 0 }, { 0, .75f * w }, { w, 0 } }, .10f,
        kShingle[look % 6], S::SignBoard, kVinyl, kWhite * .85f);
    else {                                                              // a flat roof draining to the back
        k.sheet(k[S::Metal], Vec3(0, 1, 0), Vec3(x0, high + .02f, z0), Vec3(x1, high + .02f, z0), Vec3(x1, high + .02f, z1),
            Vec3(x0, high + .02f, z1), kPitch);
        slab(k, k[made], x0, x1, high, high + .28f, z1 - .22f, z1 + .02f, wall * .95f, Whole);
    }
    const float d = std::min(1.28f, w - .2f);
    face(k, k[S::SignBoard], x - d - .10f, x + d + .10f, 0, 2.16f, z1 + .015f, kWhite * .85f);
    for (int i = 0; i < 3; ++i) face(k, k[S::Metal], x - d, x + d, .02f + .69f * (float)i, .68f + .69f * (float)i, z1 + .03f,
        door * (.94f + .04f * (float)(i & 1)));
    if (look % 4 == 1) for (int i = 0; i < 4; ++i) { const float c = x + d * (-.75f + .5f * (float)i); face(k, k[S::Metal], c - .19f, c + .19f,
        1.62f, 1.88f, z1 + .045f, kPane); }
    // sprayed over, twice
    if (look % 4 == 2) { const Vec3 p = kDoors[look % 9]; face(k, k[S::Metal], x - .9f * d, x - .1f * d, .6f, 1.35f, z1 + .045f, p * 1.3f);
        face(k, k[S::Metal], x - .2f * d, x + .8f * d, .9f, 1.7f, z1 + .05f, kCloth[look % 8] * 1.3f); }
}
}}} // namespace pm::queenspart::qhomes
