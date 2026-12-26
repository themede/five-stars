// NyStreetItems.cpp - what stands along a kerb. Every maker draws round the origin,
// x along the kerb, facing +z, which is the pavement. Behind it, at -z, is the road,
// so nothing here reaches further back than half its depth.
#include "NyShapes.h"
#include "NyStreetKit.h"
#include <algorithm>

namespace pm {
namespace nystreet {

void parasol(Kit& k, float x, float z, float r, float y, const Vec3& a, const Vec3& b) {
    SimpleMeshData& cloth = k[S::Plaster];
    k.pipe(k[S::ZincSheet], Vec3(x, 0, z), Vec3(x, y + 0.42f, z), 0.022f, ink::zinc);
    auto rim = [&](int i, float dy) { const float t = TWO_PI * (float)i / 8.0f; return Vec3(x + r * std::sin(t), y + dy, z + r * std::cos(t)); };
    for (int i = 0; i < 8; ++i) {
        const Vec3 p = rim(i, 0), q = rim(i + 1, 0), top(x, y + 0.45f, z), out = (p + q) * 0.5f - Vec3(x, y - 0.6f, z);
        const Vec3 col = (i & 1) ? a : b;
        k.tri(cloth, out, p, q, top, col);
        k.tri(cloth, -out, p, q, top, col * 0.6f);
        k.sheet(cloth, Vec3(out.x, 0, out.z), p, q, rim(i + 1, -0.13f), rim(i, -0.13f), col, true);
    }
}

void bicycle(Kit& k, const Vec3& paint) {
    SimpleMeshData& m = k[S::Metal];
    const Vec3 rear(0, 0.33f, -0.52f), front(0, 0.33f, 0.53f), crank(0, 0.30f, -0.08f), seat(0, 0.80f, -0.26f), stem(0, 0.82f, 0.36f);
    for (const Vec3& hub : { rear, front }) {
        k.tyre(k[S::Moulded], hub, Vec3(1, 0, 0), 0.305f, 0.337f, 0.034f, ink::black, 14);
        k.hoop(m, hub, Vec3(1, 0, 0), 0.292f, 0.310f, ink::steel, 12);
        k.pipe(m, hub - Vec3(.05f, 0, 0), hub + Vec3(.05f, 0, 0), 0.022f, ink::steel, 3);
        // Spokes in crossing pairs, each a hair's breadth: a wheel is not a hole.
        for (int i = 0; i < 5; ++i) {
            const float t = PI * (float)i / 5.0f;
            const Vec3 o(0, std::cos(t) * 0.295f, std::sin(t) * 0.295f);
            k.sheet(m, Vec3(1, 0, 0), hub - o + Vec3(0, .003f * std::sin(t), -.003f * std::cos(t)), hub - o - Vec3(0, .003f * std::sin(t), -.003f * std::cos(t)),
                    hub + o - Vec3(0, .003f * std::sin(t), -.003f * std::cos(t)), hub + o + Vec3(0, .003f * std::sin(t), -.003f * std::cos(t)), ink::zinc, true);
        }
    }
    // The chain and what it runs on.
    k.disc(m, crank + Vec3(.045f, 0, 0), Vec3(1, 0, 0), 0.085f, ink::steel, 8);
    k.pipe(m, crank + Vec3(.045f, .082f, 0), rear + Vec3(.045f, .035f, 0), 0.006f, ink::black, 3);
    k.pipe(m, crank + Vec3(.045f, -.082f, 0), rear + Vec3(.045f, -.035f, 0), 0.006f, ink::black, 3);
    for (float s : { -1.0f, 1.0f }) {
        k.pipe(m, crank + Vec3(0, 0, 0), crank + Vec3(.09f * s, -.12f * s, .10f * s), 0.010f, ink::steel, 3);
        k.box(k[S::Moulded], .13f * s, crank.y - .13f * s, crank.z + .10f * s, 0.045f, 0.010f, 0.030f, ink::black, Whole);
        k.pipe(m, Vec3(.045f * s, rear.y, rear.z), crank + Vec3(.03f * s, 0, 0), 0.010f, paint, 3);
    }
    k.pipe(m, rear, seat, 0.012f, paint, 4);
    k.pipe(m, crank, seat, 0.017f, paint, 5);
    k.pipe(m, crank, stem, 0.019f, paint, 5);
    k.pipe(m, seat, stem, 0.017f, paint, 5);
    k.pipe(m, front, Vec3(0, 1.0f, 0.31f), 0.015f, paint, 4);
    k.pipe(m, seat, Vec3(0, 0.88f, -0.285f), 0.012f, ink::steel, 4);
    // A saddle: broad behind, a nose in front.
    k.ball(k[S::Moulded], 0, 0.89f, -0.33f, 0.075f, 0.030f, 0.085f, ink::black, 3, 6);
    k.ball(k[S::Moulded], 0, 0.895f, -0.22f, 0.028f, 0.022f, 0.090f, ink::black, 3, 4);
    k.pipe(m, Vec3(-.27f, 1.0f, 0.31f), Vec3(.27f, 1.0f, 0.31f), 0.012f, ink::steel, 4);
    for (float s : { -1.0f, 1.0f }) k.pipe(k[S::Moulded], Vec3(.17f * s, 1.0f, 0.31f), Vec3(.285f * s, 1.0f, 0.31f), 0.017f, ink::black, 5);
}

namespace {

void meter(Kit& k, uint32_t&, float) {
    SimpleMeshData& m = k[S::Metal];
    k.pipe(m, Vec3(0, 0, 0), Vec3(0, 1.08f, 0), 0.034f, ink::steel, 7);
    k.dressed(m, 0, 1.25f, 0, 0.095f, 0.18f, 0.065f, 0.030f, Vec3(.13f, .14f, .15f), true);
    k.sheet(k[S::Plaster], Vec3(0, 0, 1), Vec3(-.055f, 1.23f, .069f), Vec3(.055f, 1.23f, .069f), Vec3(.055f, 1.32f, .069f), Vec3(-.055f, 1.32f, .069f), Vec3(.30f, .36f, .31f));
    k.solid(0, 0.7f, 0, 0.09f, 0.7f, 0.07f);
}

void payBox(Kit& k, uint32_t&, float) {
    SimpleMeshData& p = k[S::Plaster];
    k.dressed(k[S::Ironwork], 0, 0.05f, 0, 0.24f, 0.05f, 0.20f, 0.02f, ink::iron);
    k.dressed(p, 0, 0.88f, 0, 0.19f, 0.78f, 0.15f, 0.025f, Vec3(.30f, .33f, .35f));
    k.box(p, 0, 1.40f, 0.151f, 0.17f, 0.20f, 0.012f, ink::blue);
    k.sheet(k[S::Metal], Vec3(0, 0, 1), Vec3(-.10f, 1.36f, .168f), Vec3(.10f, 1.36f, .168f), Vec3(.10f, 1.50f, .168f), Vec3(-.10f, 1.50f, .168f), ink::pane);
    k.sign("PAY", 0, 1.27f, 0.168f, 0.07f, ink::white);
    k.pipe(k[S::Ironwork], Vec3(0, 1.66f, 0), Vec3(0, 1.95f, 0), 0.02f, ink::iron);
    // The panel that runs it, tipped to the south sky.
    k.sheet(k[S::Metal], Vec3(0, 1, .4f), Vec3(-.2f, 2.03f, -.14f), Vec3(.2f, 2.03f, -.14f), Vec3(.2f, 1.93f, .14f), Vec3(-.2f, 1.93f, .14f), Vec3(.03f, .05f, .11f), true);
    k.solid(0, 0.83f, 0, 0.22f, 0.83f, 0.18f);
}

// Free papers in a row of steel boxes, no two the same colour.
void papers(Kit& k, uint32_t& rng, float len) {
    static const Vec3 paint[6] = { ink::red, ink::blue, ink::yellow, ink::green, Vec3(.30f, .31f, .32f), ink::orange };
    static const char* const title[6] = { "NEWS", "WEEK", "POST", "JOBS", "HOMES", "ARTS" };
    const int n = std::max(1, (int)(len / 0.52f));
    const int first = dice(rng, 6);
    for (int i = 0; i < n; ++i) {
        const float x = ((float)i - 0.5f * (float)(n - 1)) * 0.52f, lean = pick(rng, -0.03f, 0.03f);
        const int c = (first + i) % 6;
        const float h = 0.47f + 0.05f * (float)(c % 3);
        SimpleMeshData& p = k[S::Plaster];
        k.box(k[S::Ironwork], x, 0.09f, lean, 0.17f, 0.09f, 0.14f, ink::iron, Front | Back);
        k.dressed(p, x, 0.16f + h, lean, 0.225f, h, 0.20f, 0.022f, paint[c]);
        // The handle of the door, and the slot the coins used to go in.
        k.box(k[S::Ironwork], x, 0.16f + 2.0f * h - .535f, lean + .212f, .07f, .010f, .012f, ink::iron, Front | Top | Under);
        k.dressed(k[S::Ironwork], x + .15f, 0.16f + 2.0f * h + .035f, lean - .06f, .045f, .045f, .06f, .010f, ink::iron);
        const float top = 0.16f + 2.0f * h;
        k.sheet(k[S::Metal], Vec3(0, 0, 1), Vec3(x - .18f, top - .50f, lean + .204f), Vec3(x + .18f, top - .50f, lean + .204f), Vec3(x + .18f, top - .17f, lean + .204f), Vec3(x - .18f, top - .17f, lean + .204f), ink::pane);
        k.sheet(p, Vec3(0, 0, 1), Vec3(x - .13f, top - .47f, lean + .209f), Vec3(x + .13f, top - .47f, lean + .209f), Vec3(x + .13f, top - .23f, lean + .209f), Vec3(x - .13f, top - .23f, lean + .209f), Vec3(.60f, .58f, .53f));
        if (i == n / 2) k.sign(title[c], x, top - 0.085f, lean + 0.207f, 0.085f, c == 2 ? ink::black : ink::white);
    }
    k.solid(0, 0.58f, 0, 0.26f * (float)n, 0.58f, 0.21f);
}

void bikes(Kit& k, uint32_t& rng, float len) {
    static const Vec3 paint[5] = { ink::red, ink::sky, Vec3(.55f, .55f, .52f), ink::green, Vec3(.10f, .10f, .11f) };
    const int n = std::max(1, (int)(len / 1.9f));
    for (int i = 0; i < n; ++i) {
        const float x = ((float)i - 0.5f * (float)(n - 1)) * 1.9f;
        SimpleMeshData& m = k[S::Metal];
        // The city's round hoop on a post, one bicycle to it.
        k.pipe(m, Vec3(x - .28f, 0, 0), Vec3(x - .28f, 0.82f, 0), 0.026f, ink::iron);
        k.pipe(m, Vec3(x + .28f, 0, 0), Vec3(x + .28f, 0.82f, 0), 0.026f, ink::iron);
        k.pipe(m, Vec3(x - .28f, 0.82f, 0), Vec3(x + .28f, 0.82f, 0), 0.026f, ink::iron);
        if (rnd(rng) < 0.75f) {
            Kit b = k.in(x + pick(rng, -.1f, .1f), 0, 0.17f, rnd(rng) < 0.5f ? HALF_PI : -HALF_PI);
            bicycle(b, paint[dice(rng, 5)]);
            k.solid(x, 0.5f, 0.1f, 0.80f, 0.5f, 0.14f);
        } else k.solid(x, 0.41f, 0, 0.31f, 0.41f, 0.06f);
    }
}

// Two telephones back to back under one hood; some still work.
void phone(Kit& k, uint32_t& rng, float) {
    SimpleMeshData& m = k[S::Metal];
    SimpleMeshData& p = k[S::Plaster];
    k.box(m, 0, 0.55f, 0, 0.10f, 0.55f, 0.10f, ink::steel);
    k.box(m, 0, 1.58f, 0, 0.44f, 0.50f, 0.03f, ink::steel, Whole);
    for (int s : { -1, 1 }) {
        k.box(m, 0.43f * (float)s, 1.58f, 0, 0.018f, 0.50f, 0.36f, ink::zinc, Whole);
        const float z = 0.13f * (float)s;
        k.box(p, 0, 1.52f, z, 0.17f, 0.26f, 0.095f, ink::black, Whole);
        k.box(p, -0.12f, 1.56f, z + 0.11f * (float)s, 0.032f, 0.13f, 0.03f, Vec3(.06f, .06f, .065f), Sides);
        k.box(m, 0.06f, 1.55f, z + 0.10f * (float)s, 0.055f, 0.07f, 0.006f, ink::zinc, s > 0 ? Front : Back);
        if (rnd(rng) < 0.7f) k.pipe(m, Vec3(-.12f, 1.43f, z + .11f * (float)s), Vec3(.02f, 1.20f, z + .09f * (float)s), 0.008f, ink::zinc, 3);
    }
    k.dressed(p, 0, 2.20f, 0, 0.47f, 0.12f, 0.38f, 0.03f, ink::blue, true);
    k.sign("PHONE", 0, 2.20f, 0.386f, 0.13f, ink::white);
    k.solid(0, 1.16f, 0, 0.45f, 1.16f, 0.37f);
}

// The slab that took the telephones' place: a screen each side, a call button, a charger.
void screen(Kit& k, uint32_t& rng, float) {
    static const Vec3 light[4] = { { .10f, .32f, .70f }, { .70f, .25f, .10f }, { .12f, .55f, .30f }, { .60f, .12f, .45f } };
    static const char* const word[4] = { "GO SEE IT", "FRESH", "HOLD ON", "TONIGHT" };
    SimpleMeshData& m = k[S::Metal];
    k.box(m, 0, 1.47f, 0, 0.43f, 1.47f, 0.13f, Vec3(.10f, .11f, .12f));
    for (int s : { -1, 1 }) {
        const float z = 0.136f * (float)s;
        const int c = dice(rng, 4);
        const Vec3 out(0, 0, (float)s);
        k.sheet(k.glow(), out, Vec3(-.36f, 1.55f, z), Vec3(.36f, 1.55f, z), Vec3(.36f, 2.80f, z), Vec3(-.36f, 2.80f, z), light[c]);
        const float z2 = z + 0.012f * (float)s;
        k.sheet(k.glow(), out, Vec3(-.30f, 1.62f, z2), Vec3(.30f, 1.62f, z2), Vec3(.30f, 1.86f, z2), Vec3(-.30f, 1.86f, z2), Vec3(.75f, .72f, .62f));
        if (s > 0) k.text(k.glow(), word[c], Vec3(0, 2.45f, z2), Vec3(-1, 0, 0), Vec3(0, 1, 0), 0.10f, Vec3(.80f, .80f, .78f));
        k.box(m, 0, 1.22f, z, 0.16f, 0.12f, 0.02f, ink::steel, s > 0 ? Front | Top : Back | Top);
        k.sheet(k[S::Moulded], out, Vec3(.04f, 1.16f, z + .024f * (float)s), Vec3(.12f, 1.16f, z + .024f * (float)s), Vec3(.12f, 1.24f, z + .024f * (float)s), Vec3(.04f, 1.24f, z + .024f * (float)s), ink::red);
    }
    k.solid(0, 1.47f, 0, 0.43f, 1.47f, 0.13f);
}

void alarmPost(Kit& k, uint32_t&, float) {
    SimpleMeshData& p = k[S::Plaster];
    k.lathe(p, 0, 0, 0, { { .19f, 0 }, { .19f, .08f }, { .10f, .19f }, { .075f, .32f }, { .070f, .88f }, { .10f, .94f } }, ink::red, 9);
    k.dressed(p, 0, 1.23f, 0, 0.155f, 0.28f, 0.115f, 0.030f, ink::red, true);
    k.lathe(p, 0, 1.51f, 0, { { .115f, 0 }, { .10f, .035f }, { .03f, .12f }, { .045f, .165f }, { 0, .24f } }, ink::red, 7);
    k.box(p, 0, 1.27f, 0.12f, 0.11f, 0.15f, 0.008f, ink::white, Front);
    k.box(k[S::ZincSheet], 0, 1.21f, 0.135f, 0.035f, 0.05f, 0.012f, ink::zinc, Front | Top | Left | Right);
    k.solid(0, 0.87f, 0, 0.17f, 0.87f, 0.15f);
}

// Where a carrier leaves the next bag: a mailbox with no slot in it.
void relayBox(Kit& k, uint32_t&, float) {
    const Vec3 olive(.10f, .12f, .055f);
    SimpleMeshData& p = k[S::Plaster];
    for (int s : { -1, 1 }) k.box(p, 0.30f * (float)s, 0.08f, 0, 0.03f, 0.08f, 0.26f, olive * 0.7f, Sides);
    const size_t body = p.verts.size();
    k.box(p, 0, 0.68f, 0, 0.36f, 0.52f, 0.30f, olive, Sides | Under);
    // A rounded lid in four flats.
    const float z[5] = { -.30f, -.21f, 0, .21f, .30f }, y[5] = { 1.20f, 1.34f, 1.40f, 1.34f, 1.20f };
    for (int i = 0; i < 4; ++i) {
        k.sheet(p, Vec3(0, y[i] + y[i + 1] - 2.3f, z[i] + z[i + 1]), Vec3(-.36f, y[i], z[i]), Vec3(.36f, y[i], z[i]), Vec3(.36f, y[i + 1], z[i + 1]), Vec3(-.36f, y[i + 1], z[i + 1]), olive);
        for (float s : { -1.0f, 1.0f }) k.tri(p, Vec3(s, 0, 0), Vec3(.36f * s, 1.20f, 0), Vec3(.36f * s, y[i], z[i]), Vec3(.36f * s, y[i + 1], z[i + 1]), olive);
    }
    nymesh::soften(p, body, 45.0f);
    k.box(p, 0, 0.75f, 0.305f, 0.29f, 0.36f, 0.008f, olive * 1.25f, Sides);
    k.box(k[S::ZincSheet], 0.22f, 0.78f, 0.32f, 0.025f, 0.05f, 0.012f, ink::zinc, Sides | Top);
    k.solid(0, 0.70f, 0, 0.36f, 0.70f, 0.30f);
}

// A plant in a tub: leaves that arch out of one root, and flower heads on stalks among them.
void clump(Kit& k, float x, float y, float z, float r, float h, const Vec3& petal, uint32_t s) {
    const Vec3 kUp(0, 1, 0);
    s = s * 2654435761u + 0x9e3779b9u;
    if (!s) s = 1;
    SimpleMeshData &g = k[S::Grass], &b = k[S::Plaster];
    const int leaves = 15;
    for (int i = 0; i < leaves; ++i) {
        const float a = TWO_PI * ((float)i * .382f + .05f * rnd(s)), low = (float)i / (float)leaves;     // the outer ones lie down, the inner stand
        const float reach = r * (1.25f - .85f * low) * pick(s, .85f, 1.15f), top = h * (.75f + 1.05f * low) * pick(s, .85f, 1.15f), wide = pick(s, .030f, .046f);
        const Vec3 o(std::sin(a), 0, std::cos(a)), side(o.z, 0, -o.x), root(x + .03f * o.x, y - .01f, z + .03f * o.z);
        const Vec3 mid = root + o * (.55f * reach) + kUp * (.86f * top), tip = root + o * reach + kUp * (top * (.55f + .4f * low));
        const Vec3 green = Vec3(.30f, .46f, .20f) * pick(s, .75f, 1.2f), up = normalizeSafe(kUp + o * .4f, kUp);
        const Vec3 l = mid - side * wide, q = mid + side * wide;
        k.tri(g, up, root, l, q, green * .8f); k.tri(g, up, l, tip, q, green);
        k.tri(g, -up, root, l, q, green * .55f); k.tri(g, -up, l, tip, q, green * .6f);
    }
    for (int i = 0; i < 4; ++i) {
        const float a = TWO_PI * (.25f * (float)i + .12f * rnd(s)), q = r * pick(s, .15f, .75f), high = h * pick(s, 1.35f, 1.95f), w = pick(s, .030f, .044f);
        const Vec3 c(x + q * std::sin(a), y + high, z + q * std::cos(a));
        k.lathe(b, c.x, c.y - .5f * w, c.z, { { .2f * w, 0 }, { w, .5f * w }, { 0, 1.0f * w } }, petal * pick(s, .8f, 1.0f), 6);
        k.pipe(g, Vec3(x + .3f * (c.x - x), y, z + .3f * (c.z - z)), c, .005f, Vec3(.26f, .40f, .18f), 3);
    }
}

void planter(Kit& k, uint32_t& rng, float len) {
    SimpleMeshData& s = k[S::Stone];
    const float w = 0.5f * len;
    // Cast in one piece: a foot that stands back, a body, a rim with a rounded edge.
    k.box(s, 0, 0.035f, 0, w - .05f, 0.035f, 0.34f, ink::concrete * .7f, Sides);
    k.dressed(s, 0, 0.305f, 0, w, 0.245f, 0.40f, 0.035f, ink::concrete, true);
    for (float e : { -1.0f, 1.0f }) {
        k.dressed(s, 0, 0.595f, 0.385f * e, w + 0.04f, 0.055f, 0.055f, 0.016f, ink::concrete * 1.12f, true);
        k.dressed(s, (w - 0.015f) * e, 0.595f, 0, 0.055f, 0.055f, 0.33f, 0.016f, ink::concrete * 1.12f, true);
    }
    k.flat(k[S::Soil], -w + 0.04f, -.34f, w - 0.04f, .34f, 0.60f, ink::soil);
    static const Vec3 bloom[4] = { { .62f, .10f, .20f }, { .70f, .52f, .08f }, { .45f, .14f, .48f }, { .70f, .68f, .62f } };
    const Vec3 petal = bloom[dice(rng, 4)];
    const int n = std::max(2, (int)(len / 0.6f));
    for (int i = 0; i < n; ++i) {
        const float x = ((float)i + 0.5f) / (float)n * 2.0f * w - w, r = pick(rng, 0.20f, 0.28f), h = pick(rng, 0.22f, 0.42f);
        const float z = pick(rng, -.06f, .06f);
        clump(k, x, .60f, z, r, h, petal, (uint32_t)i * 7919u + (uint32_t)(int32_t)std::lround((r + h) * 1.0e5f));
        for (int j = 0; j < 4; ++j) rnd(rng);              // what the old flowers drew: the street goes on as it was
    }
    k.solid(0, 0.33f, 0, w, 0.33f, 0.42f, Surface::Concrete);
}

void bollards(Kit& k, uint32_t&, float len) {
    const int n = std::max(2, (int)std::lround(len / 1.5f));
    for (int i = 0; i < n; ++i) {
        const float x = ((float)i - 0.5f * (float)(n - 1)) * 1.5f;
        k.lathe(k[S::ZincSheet], x, 0, 0, { { .125f, 0 }, { .10f, .05f }, { .097f, .80f }, { .109f, .82f }, { .088f, .90f }, { 0, .96f } }, ink::zinc, 9);
        k.solid(x, 0.48f, 0, 0.10f, 0.48f, 0.10f);
    }
}

void bag(Kit& k, float x, float y, float z, float r, float h, const Vec3& col) { k.sack(k[S::BlackBag], x, y, z, r, h * .92f, col); }

// Collection night. Black for refuse, clear blue for bottles, and a chair nobody wants.
void bags(Kit& k, uint32_t& rng, float len) {
    const int n = 3 + dice(rng, 2);
    for (int i = 0; i < n; ++i) {
        const bool up = i >= n - n / 3;
        const float x = up ? pick(rng, -.3f, .3f) * len : ((float)i / (float)(n - n / 3) - 0.42f) * len * 0.92f;
        const float r = pick(rng, .24f, .33f);
        const Vec3 col = rnd(rng) < 0.72f ? Vec3(.022f, .022f, .025f) : rnd(rng) < 0.5f ? Vec3(.10f, .22f, .40f) : Vec3(.45f, .46f, .44f);
        bag(k, x, up ? 0.36f : 0.0f, up ? 0.02f : ((i & 1) ? .12f : -.12f), r, pick(rng, .55f, .78f), col);
    }
    if (rnd(rng) < 0.45f) k.box(k[S::Plaster], 0.42f * len, 0.05f, 0, 0.22f, 0.05f, 0.34f, ink::card);
    k.solid(0, 0.42f, 0, 0.5f * len, 0.42f, 0.38f, Surface::Default);
}

void cans(Kit& k, uint32_t& rng, float len) {
    const int n = std::max(2, (int)(len / 0.66f));
    for (int i = 0; i < n; ++i) {
        const float x = ((float)i - 0.5f * (float)(n - 1)) * 0.66f;
        const int kind = dice(rng, 3);
        if (kind < 2) {                                     // galvanised, with its lid on askew
            const Vec3 c = ink::zinc * (kind ? 0.8f : 1.0f);
            SimpleMeshData& z = k[S::ZincSheet];
            k.lathe(z, x, 0, 0, { { .235f, 0 }, { .262f, .36f }, { .285f, .72f } }, c, 10);
            const float a = 2.3f * x + (float)kind, ox = .022f * std::sin(a), oz = .022f * std::cos(a);
            k.lathe(z, x + ox, 0, oz, { { .305f, .700f }, { .308f, .748f }, { 0, .828f } }, c * 1.08f, 10);
            // The lid's handle, and one on each side.
            k.pipe(z, Vec3(x + ox - .07f, .81f, oz), Vec3(x + ox - .05f, .865f, oz), .009f, c * .8f, 3);
            k.pipe(z, Vec3(x + ox - .05f, .865f, oz), Vec3(x + ox + .05f, .865f, oz), .009f, c * .8f, 3);
            k.pipe(z, Vec3(x + ox + .05f, .865f, oz), Vec3(x + ox + .07f, .81f, oz), .009f, c * .8f, 3);
            for (float s : { -1.0f, 1.0f }) k.box(z, x + s * .278f, .56f, 0, .022f, .012f, .06f, c * .8f, Whole);
        } else {
            const Vec3 c = rnd(rng) < 0.5f ? ink::green : Vec3(.07f, .07f, .08f);
            SimpleMeshData& p = k[S::Plaster];
            // Blown in a mould: it widens upwards and has no sharp corner. On two wheels.
            static const float cx[8] = { -.72f, .72f, 1, 1, .72f, -.72f, -1, -1 }, cz[8] = { 1, 1, .72f, -.72f, -1, -1, -.72f, .72f };
            const size_t body = p.verts.size();
            for (int j = 0; j < 8; ++j) {
                const int l = (j + 1) & 7;
                auto low = [&](int q) { return Vec3(x + .22f * cx[q], .06f, .22f * cz[q]); };
                auto top = [&](int q) { return Vec3(x + .275f * cx[q], .93f, .01f + .285f * cz[q]); };
                k.sheet(p, Vec3(cx[j] + cx[l], 0, cz[j] + cz[l]), low(j), low(l), top(l), top(j), c);
            }
            nymesh::soften(p, body, 50.0f);
            k.dressed(p, x, 0.915f, 0.01f, 0.293f, 0.022f, 0.303f, 0.012f, c * 1.1f, true);
            k.dressed(p, x, 0.970f, 0.01f, 0.30f, 0.035f, 0.315f, 0.024f, c * 1.4f, true);
            k.dressed(p, x, 0.985f, 0.33f, 0.09f, 0.018f, 0.02f, 0.008f, c * 1.4f, true);
            for (float s : { -1.0f, 1.0f }) k.tyre(k[S::Moulded], Vec3(x + .235f * s, .095f, -.20f), Vec3(1, 0, 0), .045f, .095f, .05f, ink::black, 8);
        }
    }
    k.solid(0, 0.46f, 0, 0.33f * (float)n, 0.46f, 0.30f);
}

// Steam from the mains, led up out of the way of the windscreens.
void steam(Kit& k, uint32_t&, float) {
    SimpleMeshData& p = k[S::Plaster];
    k.box(k[S::Ironwork], 0, 0.05f, 0, 0.42f, 0.05f, 0.42f, ink::iron);
    for (int i = 0; i < 5; ++i)
        k.lathe(p, 0, 0.10f + 0.52f * (float)i, 0, { { .29f, 0 }, { .29f, .52f } }, (i & 1) ? ink::white : ink::orange, 10);
    k.disc(p, Vec3(0, 2.70f, 0), Vec3(0, 1, 0), 0.29f, ink::orange, 10);
    k.disc(p, Vec3(0, 2.712f, 0), Vec3(0, 1, 0), 0.24f, ink::black, 10);
    k.solid(0, 1.35f, 0, 0.29f, 1.35f, 0.29f);
}

// A jeweller's clock on a cast post: two faces, a crown, stopped at ten past ten.
void clock(Kit& k, uint32_t&, float) {
    SimpleMeshData& m = k[S::Metal];
    const Vec3 iron(.045f, .10f, .075f), gold(.55f, .38f, .10f);
    k.lathe(m, 0, 0, 0, { { .34f, 0 }, { .34f, .22f }, { .22f, .32f }, { .20f, .95f }, { .25f, 1.02f }, { .11f, 1.15f }, { .08f, 3.0f }, { .16f, 3.1f }, { .09f, 3.2f }, { .09f, 3.32f } }, iron, 10);
    k.lathe(m, 0, 4.52f, 0, { { .30f, 0 }, { .14f, .12f }, { .06f, .20f }, { .11f, .32f }, { 0, .55f } }, gold, 8);
    // The case is a drum on its side.
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16.0f, b = TWO_PI * (float)(i + 1) / 16.0f;
        const Vec3 p(.62f * std::cos(a), 3.92f + .62f * std::sin(a), 0), q(.62f * std::cos(b), 3.92f + .62f * std::sin(b), 0), d(0, 0, .19f);
        k.sheet(m, p + q - Vec3(0, 7.84f, 0), p - d, q - d, q + d, p + d, iron);
    }
    for (int s : { -1, 1 }) {
        const float z = (float)s;
        const Vec3 out(0, 0, z), c(0, 3.92f, 0);
        k.disc(m, c + out * .19f, out, .62f, gold, 16);
        k.disc(k.glow(), c + out * .20f, out, .54f, Vec3(.80f, .74f, .58f), 16);
        auto hand = [&](float turn, float r0, float r1, float w) {
            const Vec3 d(-z * std::sin(turn), std::cos(turn), 0), e(d.y, -d.x, 0), at = c + out * .215f;
            k.sheet(m, out, at + d * r0 - e * w, at + d * r0 + e * w, at + d * r1 + e * w, at + d * r1 - e * w, ink::black);
        };
        for (int h = 0; h < 12; ++h) hand(TWO_PI * (float)h / 12.0f, h % 3 ? .45f : .40f, .51f, .017f);
        hand(TWO_PI * 10.17f / 12.0f, -.06f, .28f, .024f);
        hand(TWO_PI * 10.0f / 60.0f + 0.012f, -.08f, .43f, .016f);
    }
    k.solid(0, 0.5f, 0, 0.30f, 0.5f, 0.30f);
    k.solid(0, 2.16f, 0, 0.10f, 1.15f, 0.10f);
}

void drumOfCable(Kit& k, uint32_t& rng, float) {
    SimpleMeshData& w = k[S::Wood];
    const float r = 0.62f, half = 0.36f;
    const Vec3 cable = rnd(rng) < 0.5f ? ink::black : ink::orange * 0.8f;
    for (int i = 0; i < 11; ++i) {
        const float a = TWO_PI * (float)i / 11.0f, b = TWO_PI * (float)(i + 1) / 11.0f;
        auto p = [&](float t, float q, float z) { return Vec3(q * std::cos(t), r + q * std::sin(t), z); };
        const Vec3 out(std::cos(a) + std::cos(b), std::sin(a) + std::sin(b), 0);
        for (float s : { -1.0f, 1.0f }) k.sheet(w, out, p(a, r, s * half), p(b, r, s * half), p(b, r, s * (half - .07f)), p(a, r, s * (half - .07f)), ink::wood);
        k.sheet(k[S::Plaster], out, p(a, .42f, -half + .07f), p(b, .42f, -half + .07f), p(b, .42f, half - .07f), p(a, .42f, half - .07f), cable);
    }
    for (float s : { -1.0f, 1.0f }) {
        k.disc(w, Vec3(0, r, s * half), Vec3(0, 0, s), r, ink::ply, 11);
        k.disc(w, Vec3(0, r, s * (half - .07f)), Vec3(0, 0, -s), r, ink::ply * 0.8f, 11);
        k.disc(k[S::Enamel], Vec3(0, r, s * (half + .012f)), Vec3(0, 0, s), .10f, ink::black, 8);
    }
    for (float s : { -1.0f, 1.0f }) k.box(w, s * .5f, 0.05f, 0, 0.07f, 0.05f, 0.34f, ink::wood);
    k.solid(0, r, 0, 0.55f, r, half, Surface::Wood);
}

// Somebody is moving in: boxes, a lamp, a rolled carpet.
void boxes(Kit& k, uint32_t& rng, float len) {
    SimpleMeshData& p = k[S::Plaster];
    float x = -0.5f * len + 0.05f;
    while (x < 0.5f * len - 0.45f) {
        const float w = pick(rng, .20f, .32f), h = pick(rng, .16f, .28f), d = pick(rng, .22f, .34f);
        const Vec3 c = ink::card * pick(rng, .85f, 1.15f);
        k.box(p, x + w, h, 0, w, h, d, c);
        k.flat(p, x + w - .03f, -d, x + w + .03f, d, 2.0f * h + .006f, Vec3(.62f, .55f, .40f));
        if (rnd(rng) < 0.65f) {
            const float w2 = w * pick(rng, .7f, .95f), h2 = pick(rng, .13f, .22f);
            k.box(p, x + w, 2.0f * h + h2 + .008f, pick(rng, -.04f, .04f), w2, h2, d * .85f, ink::card * pick(rng, .8f, 1.2f), Whole);
        }
        x += 2.0f * w + 0.05f;
    }
    k.pipe(k[S::Plaster], Vec3(-.42f * len, .10f, .40f), Vec3(.35f * len, .10f, .40f), .09f, rnd(rng) < 0.5f ? Vec3(.40f, .10f, .08f) : Vec3(.12f, .20f, .34f), 6);
    k.solid(0, 0.36f, 0, 0.5f * len, 0.36f, 0.34f, Surface::Default);
}

// A bus stop: glass at the back and one end, an advert at the other, a seat, a
// post with the routes. It opens to the road, where the bus is.
void shelter(Kit& whole, uint32_t& rng, float len) {
    Kit k = whole.in(.28f, 0, 0);                   // the route post takes the other end
    static const char* const route[6] = { "N7", "N12", "C3", "C40", "R9", "R21" };
    static const Vec3 poster[4] = { { .55f, .12f, .08f }, { .08f, .22f, .45f }, { .62f, .44f, .06f }, { .06f, .30f, .20f } };
    SimpleMeshData& m = k[S::Metal];
    const float w = 0.5f * (len - .60f), z = 0.40f;
    k.box(m, 0, 2.46f, -.02f, w + .05f, .07f, .50f, ink::steel, Whole);
    k.box(k[S::Moulded], 0, 2.46f, -.525f, w - .1f, .055f, .008f, ink::white, Whole);
    k.text(k[S::Plaster], "BUS STOP", Vec3(0, 2.46f, -.536f), Vec3(1, 0, 0), Vec3(0, 1, 0), .075f, ink::black);
    const int n = 3;
    for (int i = 0; i <= n; ++i) k.pipe(m, Vec3(lerpf(-w + .05f, w - .05f, (float)i / n), 0, z), Vec3(lerpf(-w + .05f, w - .05f, (float)i / n), 2.40f, z), .035f, ink::steel);
    for (float y : { .32f, 1.35f, 2.2f }) k.pipe(m, Vec3(-w + .06f, y, z), Vec3(w - .06f, y, z), .02f, ink::steel, 3);
    // Etched dots for glass: seen through between them would need blending, so the
    // lower pane is dark and the upper half is left open.
    k.sheet(m, Vec3(0, 0, 1), Vec3(-w + .09f, .34f, z), Vec3(w - .09f, .34f, z), Vec3(w - .09f, 1.33f, z), Vec3(-w + .09f, 1.33f, z), Vec3(.12f, .16f, .18f), true);
    k.box(m, w - .08f, 1.28f, -.05f, .07f, 1.02f, .42f, Vec3(.08f, .09f, .10f), Whole);
    for (float s : { -1.0f, 1.0f }) {
        const int c = dice(rng, 4);
        const float x = w - .08f + s * .075f;
        auto panel = [&](SimpleMeshData& to, float y0, float y1, float z0, float z1, float off, const Vec3& col) {
            k.sheet(to, Vec3(s, 0, 0), Vec3(x + s * off, y0, z0), Vec3(x + s * off, y0, z1), Vec3(x + s * off, y1, z1), Vec3(x + s * off, y1, z0), col);
        };
        panel(k.glow(), .40f, 2.18f, -.42f, .32f, 0, Vec3(.62f, .62f, .58f));
        panel(k.glow(), .85f, 2.10f, -.37f, .27f, .010f, poster[c]);
        panel(k.glow(), 1.05f, 1.55f, -.25f, .15f, .020f, poster[(c + 1) % 4]);
        k.text(k.glow(), c & 1 ? "SODA" : "SHOW", Vec3(x + s * .020f, 1.82f, -.05f), Vec3(0, 0, s), Vec3(0, 1, 0), .17f, Vec3(.78f, .76f, .70f));
    }
    k.box(k[S::Wood], -.25f * w, .46f, .20f, .50f * w, .025f, .16f, ink::wood, Whole);
    for (float s : { -.62f, .12f }) k.box(m, s * w, .22f, .20f, .03f, .22f, .12f, ink::steel, Sides);
    const float px = -w - .30f;
    k.pipe(m, Vec3(px, 0, 0), Vec3(px, 3.0f, 0), .035f, ink::steel, 5);
    k.box(k[S::Moulded], px, 2.62f, 0, .22f, .34f, .014f, ink::blue, Whole);
    for (float s : { -1.0f, 1.0f }) {
        const int r = dice(rng, 6);
        k.text(k[S::Plaster], "BUS", Vec3(px, 2.83f, s * .02f), Vec3(-s, 0, 0), Vec3(0, 1, 0), .11f, ink::white);
        k.text(k[S::Plaster], route[r], Vec3(px, 2.62f, s * .02f), Vec3(-s, 0, 0), Vec3(0, 1, 0), .12f, ink::white);
        if (s > 0) k.text(k[S::Plaster], route[(r + 2) % 6], Vec3(px, 2.43f, s * .02f), Vec3(-s, 0, 0), Vec3(0, 1, 0), .12f, ink::white);
    }
    k.solid(0, 1.2f, z, w, 1.2f, .05f, Surface::Glass);
    k.solid(w - .08f, 1.15f, -.05f, .07f, 1.15f, .39f, Surface::Glass);
    k.solid(-.25f * w, .24f, .20f, .50f * w, .24f, .13f, Surface::Wood);
    k.solid(px, 1.5f, 0, .06f, 1.5f, .06f);
}

void pallets(Kit& k, uint32_t& rng, float len) {
    SimpleMeshData& w = k[S::Wood];
    const int piles = std::max(1, (int)(len / 1.3f));
    for (int j = 0; j < piles; ++j) {
        const float x = ((float)j - 0.5f * (float)(piles - 1)) * 1.3f;
        const int n = 2 + dice(rng, 4);
        for (int i = 0; i < n; ++i) {
            const float y = .145f * (float)i, off = pick(rng, -.03f, .03f);
            k.box(w, x + off, y + .05f, 0, .55f, .05f, .38f, ink::ply * .25f, Sides);
            k.box(w, x + off, y + .12f, 0, .60f, .022f, .44f, ink::ply * pick(rng, .8f, 1.05f), i + 1 == n ? Standing : Sides);
        }
        k.solid(x, .0725f * (float)n, 0, .60f, .0725f * (float)n, .44f, Surface::Wood);
    }
}

// A pushcart: griddle, umbrella, prices. Sells to the pavement.
void cart(Kit& k, uint32_t& rng, float) {
    static const char* const menu[3] = { "HOT PRETZELS", "FRANKS 3", "HOT NUTS" };
    static const Vec3 cloth[3] = { ink::red, ink::blue, ink::orange };
    const int c = dice(rng, 3);
    SimpleMeshData& m = k[S::Metal];
    k.box(m, 0, .72f, 0, .88f, .36f, .38f, ink::zinc, Whole);
    k.box(m, 0, 1.10f, 0, .94f, .025f, .43f, ink::steel, Whole);
    k.box(k[S::Plaster], 0, .74f, .385f, .80f, .20f, .008f, cloth[c], Sides);
    k.sign(menu[c], 0, .74f, .396f, .15f, ink::white);
    for (float s : { -1.0f, 1.0f })
        for (float z : { -1.0f, 1.0f }) {
            k.disc(m, Vec3(.62f * s, .24f, .41f * z), Vec3(0, 0, z), .24f, ink::black, 9);
            k.disc(m, Vec3(.62f * s, .24f, .42f * z), Vec3(0, 0, z), .13f, ink::zinc, 6);
        }
    k.box(m, -.45f, 1.27f, -.10f, .36f, .15f, .22f, ink::pane, Whole);
    for (int i = 0; i < 4; ++i) k.box(k[S::Moulded], .22f + .13f * (float)i, 1.22f, -.12f, .045f, .10f, .045f, i & 1 ? ink::red : ink::yellow);
    for (int i = 0; i < 5; ++i) k.box(k[S::Wood], .20f + .13f * (float)i, 1.15f, .18f, .05f, .022f, .14f, Vec3(.50f, .26f, .09f));
    parasol(k, .55f, 0, .48f, 2.12f, cloth[c], ink::white);
    k.solid(0, .62f, 0, .92f, .62f, .42f);
}

void coneAt(Kit& k, float x, float z) {
    k.thing(StreetKind::Cone, x, z, [&] {
        SimpleMeshData& p = k[S::Plaster];
        k.box(p, x, .025f, z, .17f, .025f, .17f, ink::black);
        k.lathe(p, x, .05f, z, { { .12f, 0 }, { .035f, .62f }, { 0, .64f } }, ink::orange, 7);
        k.lathe(p, x, .29f, z, { { .096f, 0 }, { .078f, .14f } }, ink::white, 7);
    });
}

// An open cover with its lid off, fenced in: the quick kind of works.
void cones(Kit& k, uint32_t&, float len) {
    SimpleMeshData& p = k[S::Plaster];
    const float w = .5f * len;
    k.disc(k[S::Enamel], Vec3(0, .026f, 0), Vec3(0, 1, 0), .31f, ink::black, 12);
    k.hoop(k[S::Brushed], Vec3(0, .032f, 0), Vec3(0, 1, 0), .30f, .37f, ink::steel, 12);
    k.disc(k[S::Brushed], Vec3(.68f, .05f, .02f), Vec3(0, 1, 0), .33f, ink::steel * .6f, 12);
    for (float z : { -.40f, .40f }) {
        k.thing(StreetKind::Barrier, -.55f, z, [&] {
            for (float y : { .52f, .92f })
                for (int i = 0; i < 4; ++i)
                    k.box(p, -.55f + (.32f * (float)i - .48f) * .9f, y, z, .144f, .07f, .014f, (i & 1) ? ink::white : ink::orange, Front | Back);
            for (float x : { -1.08f, -.02f }) k.pipe(k[S::Brushed], Vec3(x, 0, z), Vec3(x, 1.02f, z), .02f, ink::steel);
        });
        k.thingSolid(-.55f, .5f, z, .54f, .5f, .04f, Surface::Wood);
    }
    coneAt(k, -w + .20f, 0);
    coneAt(k, w - .20f, 0);
}

} // namespace

const Item& kerbItem(Kerb i) {
    static const Item all[(int)Kerb::Count] = {
        { meter, .22f, .18f, 1.5f, 0 },      { payBox, .50f, .40f, 2.1f, 0 },    { papers, 2.08f, .46f, 1.35f, 0 },
        { bikes, 1.95f, .62f, 1.2f, 0 },     { phone, .96f, .80f, 2.4f, 1 },     { screen, .88f, .30f, 3.0f, 1 },
        { alarmPost, .40f, .40f, 1.8f, 0 },  { relayBox, .76f, .66f, 1.45f, 0 }, { planter, 1.7f, .90f, 1.5f, 0 },
        { bollards, 4.5f, .28f, 1.0f, 0 },   { bags, 1.9f, .86f, 1.2f, 0 },      { cans, 1.98f, .66f, 1.05f, 0 },
        { steam, .86f, .86f, 2.8f, 1 },      { clock, 1.30f, .72f, 5.1f, 2 },    { drumOfCable, 1.26f, .78f, 1.3f, 1 },
        { boxes, 1.9f, .90f, 1.0f, 0 },      { shelter, 5.0f, 1.0f, 3.05f, 1 },  { pallets, 2.6f, .90f, 1.0f, 1 },
        { cart, 2.0f, .98f, 2.6f, 1 },       { cones, 2.6f, .88f, 1.05f, 0 } };
    return all[(int)i];
}

} // namespace nystreet
} // namespace pm
