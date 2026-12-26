// NyStreetYards.cpp - what the city does with the ground beside and under an
// expressway: courts, car parks, a used car lot, a skate spot, a garden, a scrap
// yard, food trucks, and one hole in the ground with a tower crane over it.
//
// A yard is drawn with its back to the houses: x along the block, z = 0 at the back
// wall and growing towards the highway, where its gate is.
#include "NyStreetKit.h"
#include <algorithm>

namespace pm {
namespace nystreet {
namespace {

// Chain link: posts, two rails and enough of the wire to read as wire.
void fence(Kit& k, const Vec3& a, const Vec3& b, float high, bool wire = true) {
    SimpleMeshData& m = k[S::Metal];
    const Vec3 run = b - a, u = normalize(run), n(u.z, 0, -u.x);
    const float len = length(run);
    const int posts = std::max(1, (int)std::lround(len / 3.2f));
    for (int i = 0; i <= posts; ++i) {
        const Vec3 p = a + u * (len * (float)i / (float)posts);
        k.pipe(m, p, p + Vec3(0, high + .05f, 0), .035f, ink::zinc * .8f, 4);
    }
    for (float y : { .08f, high }) k.pipe(m, a + Vec3(0, y, 0), b + Vec3(0, y, 0), .02f, ink::zinc * .8f, 3);
    if (wire) {
        const float step = .72f, t = .011f;
        for (int way = 0; way < 2; ++way)
            for (float s = -high; s < len; s += step) {
                float s0 = s, s1 = s + high, y0 = .08f, y1 = high;
                if (s0 < 0) { y0 -= s0; s0 = 0; }
                if (s1 > len) { y1 -= s1 - len; s1 = len; }
                if (y1 - y0 < .1f) continue;
                if (way) { s0 = len - s0; s1 = len - s1; }
                const Vec3 p = a + u * s0 + Vec3(0, y0, 0), q = a + u * s1 + Vec3(0, y1, 0), w(0, t, 0);
                k.sheet(m, n, p - w, q - w, q + w, p + w, ink::zinc * .9f, true);
            }
    }
    const Vec3 c = (a + b) * .5f;
    k.solid(c.x, .5f * high, c.z, std::max(.5f * std::fabs(run.x), .06f), .5f * high, std::max(.5f * std::fabs(run.z), .06f), Surface::ThinMetal);
}
// Round a yard, open for `gate` metres in the middle of the highway side.
void enclose(Kit& k, float w, float z0, float z1, float high, float gate, bool wire = true) {
    fence(k, Vec3(-w, 0, z0), Vec3(w, 0, z0), high, wire);
    for (float s : { -1.0f, 1.0f }) {
        fence(k, Vec3(s * w, 0, z0 + .12f), Vec3(s * w, 0, z1 - .12f), high, wire);
        fence(k, Vec3(s * w, 0, z1), Vec3(s * .5f * gate, 0, z1), high, wire);
    }
}

void bench(Kit k) {
    for (int i = 0; i < 3; ++i) k.box(k[S::Wood], 0, .45f, -.16f + .16f * (float)i, .9f, .025f, .065f, ink::wood, Whole);
    for (float s : { -1.0f, 1.0f }) k.box(k[S::BoardConcrete], s * .65f, .21f, 0, .05f, .21f, .20f, ink::concrete);
    k.solid(0, .24f, 0, .9f, .24f, .24f, Surface::Wood);
}

void line(Kit& k, float x0, float z0, float x1, float z1, float y, const Vec3& c, float half = .035f) {
    const Vec3 a(x0, y, z0), b(x1, y, z1), d = normalize(b - a) * half, e(d.z, 0, -d.x);
    k.sheet(k[S::Plaster], Vec3(0, 1, 0), a - d - e, a - d + e, b + d + e, b + d - e, c);
}
void arc(Kit& k, float x, float z, float r, float a0, float a1, float y, const Vec3& c, int n) {
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(a0, a1, (float)i / (float)n), b = lerpf(a0, a1, (float)(i + 1) / (float)n);
        auto at = [&](float t, float q) { return Vec3(x + q * std::cos(t), y, z + q * std::sin(t)); };
        k.sheet(k[S::Plaster], Vec3(0, 1, 0), at(a, r - .035f), at(b, r - .035f), at(b, r + .035f), at(a, r + .035f), c);
    }
}

// ------------------------------------------------------------------ courts --
void court(Kit& k, uint32_t& rng, float w, float d) {
    const bool cool = rnd(rng) < .5f;
    const Vec3 field = cool ? Vec3(.05f, .20f, .30f) : Vec3(.06f, .24f, .13f), key = cool ? Vec3(.42f, .30f, .08f) : Vec3(.38f, .09f, .06f);
    const float cz = .5f * d, L = std::min(w - 2.2f, 12.8f), B = std::min(.5f * d - 1.0f, 7.0f);
    k.flat(k[S::Plaster], -w + .3f, .3f, w - .3f, d - .3f, .024f, field);
    for (float s : { -1.0f, 1.0f }) k.flat(k[S::Plaster], std::min(s * L, s * (L - 5.8f)), cz - 1.8f, std::max(s * L, s * (L - 5.8f)), cz + 1.8f, .034f, key);
    const float y = .044f;
    const Vec3 c = ink::white;
    for (float s : { -1.0f, 1.0f }) {
        line(k, -L, cz + s * B, L, cz + s * B, y, c);
        line(k, s * L, cz - B, s * L, cz + B, y, c);
        for (float e : { -1.0f, 1.0f }) line(k, s * L, cz + e * 1.8f, s * (L - 5.8f), cz + e * 1.8f, y, c);
        line(k, s * (L - 5.8f), cz - 1.8f, s * (L - 5.8f), cz + 1.8f, y, c);
        const float mid = s > 0 ? PI : 0.0f, hoop = s * (L - 1.3f);
        arc(k, s * (L - 5.8f), cz, 1.8f, mid - HALF_PI, mid + HALF_PI, y, c, 8);
        arc(k, hoop, cz, 6.0f, mid - 1.38f, mid + 1.38f, y, c, 12);
        // The basket: a gooseneck pole, a steel board, a rim and what is left of its net.
        SimpleMeshData& m = k[S::Metal];
        const float px = s * (L + .75f), bx = s * (L - .95f);
        k.pipe(m, Vec3(px, 0, cz), Vec3(px, 2.9f, cz), .075f, ink::iron * 1.6f, 6);
        k.pipe(m, Vec3(px, 2.9f, cz), Vec3(bx, 3.45f, cz), .06f, ink::iron * 1.6f, 6);
        k.box(k[S::Moulded], bx, 3.42f, cz, .03f, .52f, .90f, ink::white, Whole);
        for (float e : { -1.0f, 1.0f }) {
            k.box(k[S::Moulded], bx - s * .034f, 3.32f, cz + e * .29f, .004f, .23f, .025f, ink::red, s > 0 ? Left : Right);
            k.box(k[S::Moulded], bx - s * .034f, 3.32f + e * .21f, cz, .004f, .025f, .30f, ink::red, s > 0 ? Left : Right);
        }
        k.hoop(m, Vec3(hoop, 3.05f, cz), Vec3(0, 1, 0), .225f, .26f, ink::orange, 10);
        for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * (float)i / 8.0f, b = a + .5f;
            k.pipe(k[S::Moulded], Vec3(hoop + .23f * std::cos(a), 3.04f, cz + .23f * std::sin(a)), Vec3(hoop + .13f * std::cos(b), 2.66f, cz + .13f * std::sin(b)), .006f, ink::white, 3);
        }
        k.solid(px, 1.45f, cz, .08f, 1.45f, .08f);
    }
    line(k, 0, cz - B, 0, cz + B, y, c);
    arc(k, 0, cz, 1.8f, 0, TWO_PI, y, c, 16);
    enclose(k, w, 0, d, 3.4f, 2.2f);
    for (float x : { -6.0f, 6.0f }) bench(k.in(x, 0, .62f));
}

// -------------------------------------------------------------- playground --
void playground(Kit& k, uint32_t& rng, float w, float d) {
    SimpleMeshData& p = k[S::Plaster];
    SimpleMeshData& m = k[S::Metal];
    k.flat(p, -w + .2f, .2f, w - .2f, d - .2f, .024f, Vec3(.10f, .16f, .24f));
    for (int i = 0; i < 3; ++i) k.disc(p, Vec3(-w * .55f + w * .55f * (float)i, .034f + .001f * (float)i, d * (i & 1 ? .33f : .62f)), Vec3(0, 1, 0), 2.4f, i & 1 ? Vec3(.42f, .22f, .06f) : Vec3(.10f, .28f, .14f), 16);
    // The tower: a platform on four posts, a tin roof, a ladder one side and a slide the other.
    Kit t = k.in(-w * .52f, 0, d * .60f);
    const Vec3 post = ink::red, deck = ink::blue * 1.3f;
    for (float x : { -.75f, .75f }) for (float z : { -.75f, .75f }) t.pipe(m, Vec3(x, 0, z), Vec3(x, 3.1f, z), .05f, post, 6);
    t.box(p, 0, 1.55f, 0, .80f, .05f, .80f, deck, Whole);
    for (int i = 0; i < 4; ++i) {
        const float a = HALF_PI * (float)i, b = a + HALF_PI;
        auto c = [&](float q) { return Vec3(1.28f * std::cos(q + PI / 4), 3.05f, 1.28f * std::sin(q + PI / 4)); };
        t.tri(p, (c(a) + c(b)) * .5f + Vec3(0, -2.2f, 0), c(a), c(b), Vec3(0, 3.95f, 0), ink::yellow);
        t.tri(p, Vec3(0, -1, 0), c(a), c(b), Vec3(0, 3.95f, 0), ink::yellow * .5f);
    }
    for (float z : { -.75f, .75f }) for (float y : { 1.95f, 2.35f }) t.pipe(m, Vec3(-.75f, y, z), Vec3(.75f, y, z), .025f, ink::yellow, 4);
    for (int i = 0; i < 5; ++i) t.pipe(m, Vec3(-.80f, .30f + .29f * (float)i, -.40f), Vec3(-.80f, .30f + .29f * (float)i, .40f), .025f, ink::yellow, 4);
    for (float z : { -.40f, .40f }) t.pipe(m, Vec3(-.80f, 0, z), Vec3(-.80f, 2.3f, z), .03f, post, 4);
    const int bends = 6;
    auto chute = [&](int i) { const float u = (float)i / (float)bends; return Vec3(.80f + 2.9f * u, 1.62f - 1.34f * (u * 1.25f - .25f * u * u * u), 0); };
    for (int i = 0; i < bends; ++i) {
        const Vec3 a = chute(i), b = chute(i + 1), z(0, 0, .28f), up(0, .22f, 0);
        t.sheet(m, Vec3(.3f, 1, 0), a - z, b - z, b + z, a + z, ink::zinc, true);
        for (float s : { -1.0f, 1.0f }) t.sheet(p, Vec3(0, 0, s), a + z * s, b + z * s, b + z * s + up, a + z * s + up, ink::yellow, true);
    }
    t.solid(0, .8f, 0, .82f, .8f, .82f);
    t.solid(2.2f, .45f, 0, 1.35f, .45f, .30f);
    // Swings.
    Kit s = k.in(w * .30f, 0, d * .72f);
    for (float x : { -2.2f, 2.2f }) for (float z : { -.9f, .9f }) s.pipe(m, Vec3(x, 0, z), Vec3(x * .96f, 2.5f, 0), .045f, ink::green * 2.0f, 6);
    s.pipe(m, Vec3(-2.15f, 2.5f, 0), Vec3(2.15f, 2.5f, 0), .05f, ink::green * 2.0f, 6);
    for (float x : { -1.2f, 0.0f, 1.2f }) {
        const float lean = pick(rng, -.25f, .25f);
        for (float e : { -.22f, .22f }) s.pipe(m, Vec3(x + e, 2.48f, 0), Vec3(x + e, .52f, lean), .010f, ink::zinc, 3);
        s.box(p, x, .50f, lean, .25f, .02f, .10f, ink::black, Whole);
    }
    for (float x : { -2.2f, 2.2f }) s.solid(x, 1.2f, 0, .07f, 1.2f, .75f);
    // A climbing dome of tube.
    const float dx = w * .50f, dz = d * .30f, R = 1.55f;
    auto node = [&](int ring, int i) {
        const float a = TWO_PI * ((float)i + .5f * (float)(ring & 1)) / 8.0f, q = (float)ring * .52f;
        return Vec3(dx + R * std::cos(q) * std::cos(a), R * std::sin(q), dz + R * std::cos(q) * std::sin(a));
    };
    for (int r = 0; r < 3; ++r)
        for (int i = 0; i < 8; ++i) {
            const int o = r & 1;
            if (r) k.pipe(m, node(r, i), node(r, i + 1), .022f, ink::orange, 3);
            if (r < 2) { k.pipe(m, node(r, i), node(r + 1, i + o), .022f, ink::orange, 3); k.pipe(m, node(r, i), node(r + 1, i + o - 1), .022f, ink::orange, 3); }
            else if (!(i & 1)) k.pipe(m, node(r, i), Vec3(dx, R, dz), .022f, ink::orange, 3);
        }
    k.solid(dx, .7f, dz, 1.15f, .7f, 1.15f);
    // Two beasts on springs.
    for (int i = 0; i < 2; ++i) {
        Kit b = k.in(-w * .12f + 1.9f * (float)i, 0, d * .28f, pick(rng, -.5f, .5f));
        const Vec3 c = i ? ink::sky : ink::orange;
        b.lathe(m, 0, 0, 0, { { .13f, 0 }, { .08f, .1f }, { .13f, .2f }, { .08f, .3f }, { .12f, .40f } }, ink::iron, 6);
        b.box(p, 0, .52f, 0, .10f, .12f, .36f, c, Whole);
        b.box(p, 0, .78f, .30f, .08f, .19f, .13f, c * 1.15f, Whole);
        b.box(p, 0, .86f, .46f, .06f, .07f, .09f, c, Whole);
        b.pipe(m, Vec3(-.20f, .78f, .24f), Vec3(.20f, .78f, .24f), .015f, ink::black, 4);
    }
    enclose(k, w, 0, d, 1.25f, 2.4f, false);
    for (float s2 : { -1.0f, 1.0f }) for (float z : { 0.0f, d })                // pickets, as low as a parent's arm
        for (float x = 1.4f; x < w - .1f; x += .32f) k.pipe(m, Vec3(s2 * x, .08f, z), Vec3(s2 * x, 1.25f, z), .010f, ink::zinc * .8f, 3);
    bench(k.in(-3.0f, 0, .60f));
    bench(k.in(3.0f, 0, .60f));
}

// ---------------------------------------------------------------- car parks --
Car anyCar(uint32_t& rng) {
    const float r = rnd(rng);
    return r < .46f ? Car::Saloon : r < .68f ? Car::Estate : r < .80f ? Car::Van : r < .92f ? Car::Pickup : Car::Taxi;
}
void park(Kit k, uint32_t& rng, Car c) {
    car(k, c, c == Car::Taxi ? Vec3(.72f, .42f, .02f) : c == Car::Van && rnd(rng) < .6f ? ink::white : carPaint(rng));
    carSolid(k, c);
}

void carPark(Kit& k, uint32_t& rng, float w, float d) {
    // Bays nose to the walls on both sides of one aisle, a third of them empty.
    const float bay = 2.75f, deep = 5.4f;
    const int n = (int)((2.0f * w - 1.2f) / bay);
    const float x0 = -.5f * bay * (float)n;
    for (int row = 0; row < 2; ++row) {
        const float a = row ? d - .5f - deep : .5f, b = a + deep;
        for (int i = 0; i <= n; ++i) {
            const float x = x0 + bay * (float)i;
            if (row && std::fabs(x) < 3.4f) continue;                // the way in
            line(k, x, a, x, b, .030f, ink::white, .05f);
            if (i == n || (row && std::fabs(x + bay) < 3.4f) || (row && x + .5f * bay > -3.4f - .5f * bay && x < 3.4f)) continue;
            k.box(k[S::BoardConcrete], x + .5f * bay, .06f, row ? b - .45f : a + .45f, .85f, .06f, .08f, ink::concrete);
            if (rnd(rng) < .5f) continue;
            const bool nose = rnd(rng) < .75f;
            const Car c = anyCar(rng);
            const float at = .5f * (a + b) + (row ? -.15f : .15f);
            park(k.in(x + .5f * bay + pick(rng, -.08f, .08f), 0, c == Car::Pickup || c == Car::Van ? .5f * (a + b) + (row ? -.25f : .25f) : at, (nose == (row == 1)) ? 0.0f : PI), rng, c);
        }
    }
    // The attendant's box, his board of prices, the arm across the gate.
    SimpleMeshData& p = k[S::Plaster];
    Kit h = k.in(-2.5f, 0, d - 1.6f);
    h.box(p, 0, .55f, 0, .62f, .55f, .75f, Vec3(.55f, .40f, .08f));
    h.box(h[S::Metal], 0, 1.55f, 0, .58f, .45f, .71f, ink::pane, Sides);
    for (float x : { -.6f, .6f }) for (float z : { -.73f, .73f }) h.box(p, x, 1.55f, z, .03f, .45f, .03f, Vec3(.55f, .40f, .08f), Sides);
    h.box(p, 0, 2.05f, 0, .75f, .06f, .88f, ink::iron, Whole);
    h.solid(0, 1.05f, 0, .64f, 1.05f, .77f, Surface::Wood);
    k.box(p, 2.75f, .50f, d - .6f, .14f, .50f, .14f, ink::orange);
    k.solid(2.75f, .5f, d - .6f, .14f, .5f, .14f);
    for (int i = 0; i < 6; ++i) k.box(p, 2.3f - .56f * .5f - .14f - .56f * (float)(i - 1), .95f, d - .6f, .28f, .045f, .025f, i & 1 ? ink::red : ink::white, Front | Back | Top | Under);
    enclose(k, w, 0, d, 2.2f, 6.4f);
    k.pipe(k[S::ZincSheet], Vec3(4.0f, 0, d + .25f), Vec3(4.0f, 3.9f, d + .25f), .06f, ink::zinc, 6);
    k.box(p, 4.0f, 3.2f, d + .25f, 1.0f, .85f, .07f, ink::blue, Whole);
    for (int s = 0; s < 2; ++s) {
        const float z = d + .25f + (s ? -.078f : .078f);
        k.sign("PARK", 4.0f, 3.68f, z, .40f, ink::white, s == 1);
        k.sign("ALL DAY 18", 4.0f, 3.10f, z, .17f, ink::yellow, s == 1);
        k.sign("NO HEIGHT LIMIT", 4.0f, 2.70f, z, .09f, ink::white, s == 1);
    }
    k.solid(4.0f, 1.95f, d + .25f, .07f, 1.95f, .07f);
}

void carLot(Kit& k, uint32_t& rng, float w, float d) {
    SimpleMeshData& p = k[S::Plaster];
    SimpleMeshData& m = k[S::Metal];
    // Two ranks for sale, each with its price in the windscreen.
    static const char* const price[6] = { "4995", "7400", "2999", "11500", "CLEAN", "1 OWNER" };
    for (int row = 0; row < 2; ++row) {
        const int n = (int)((2.0f * w - (row ? 3.0f : 11.0f)) / 3.0f);
        for (int i = 0; i < n; ++i) {
            const float x = row ? ((float)i - .5f * (float)(n - 1)) * 3.0f : w - 2.0f - 3.0f * (float)i;
            if (row && std::fabs(x) < 2.4f) continue;
            const Car c = rnd(rng) < .6f ? Car::Saloon : rnd(rng) < .5f ? Car::Estate : Car::Pickup;
            Kit at = k.in(x, 0, row ? d - 3.6f : 4.6f);
            park(at, rng, c);
            const float high = carSize(c).high;
            at.box(p, 0, high + .16f, .1f, .46f, .13f, .02f, i & 1 ? ink::yellow : ink::white, Whole);
            const char* tag = price[dice(rng, 6)];
            at.sign(tag, 0, high + .16f, .125f, .13f, ink::red);
        }
    }
    // A trailer for an office.
    Kit h = k.in(-w + 4.4f, 0, 2.4f);
    h.box(p, 0, 1.55f, 0, 3.4f, 1.15f, 1.25f, ink::cream, Whole);
    h.box(p, 0, 2.76f, 0, 3.5f, .06f, 1.35f, ink::steel, Whole);
    h.box(p, 0, .75f, 1.26f, 3.4f, .10f, .015f, ink::red, Sides);
    for (float x : { -2.2f, 1.6f }) h.box(m, x, 1.75f, 1.255f, .55f, .35f, .012f, ink::pane, Sides);
    h.box(p, -.3f, 1.45f, 1.26f, .45f, 1.02f, .02f, ink::sky * .7f, Sides);
    for (int i = 0; i < 2; ++i) { h.box(h[S::Softwood], -.3f, .10f + .20f * (float)i, 1.95f - .33f * (float)i, .6f, .10f + .20f * (float)i, .165f, ink::ply); }
    h.solid(0, 1.38f, 0, 3.4f, 1.38f, 1.25f, Surface::ThinMetal);
    h.box(p, 0, 3.35f, 1.0f, 3.0f, .42f, .05f, ink::red, Whole);
    h.sign("LUCKY AUTO", 0, 3.35f, 1.06f, .50f, ink::white);
    // Strings of pennants from mast to mast, sagging.
    const float span = 2.0f * w - 1.0f;
    static const Vec3 rag[4] = { ink::red, ink::white, ink::blue, ink::yellow };
    for (float z : { .55f * d, d - .8f }) {
        for (float s : { -1.0f, 1.0f }) { k.pipe(m, Vec3(s * .5f * span, 0, z), Vec3(s * .5f * span, 5.0f, z), .05f, ink::zinc, 5); k.solid(s * .5f * span, 2.5f, z, .06f, 2.5f, .06f); }
        const int n = (int)(span / 1.0f);
        auto sag = [&](int i) { const float u = (float)i / (float)n; return Vec3(lerpf(-.5f * span, .5f * span, u), 4.9f - 4.4f * u * (1 - u), z); };
        for (int i = 0; i < n; ++i) {
            const Vec3 a = sag(i), b = sag(i + 1), c = (a + b) * .5f - Vec3(0, .42f, 0), q = lerp(a, b, .75f), r = lerp(a, b, .25f);
            k.tri(p, Vec3(0, 0, 1), r, q, c, rag[i % 4]);
            k.tri(p, Vec3(0, 0, -1), r, q, c, rag[i % 4]);
            k.pipe(p, a, b, .008f, ink::black, 3);
        }
    }
    enclose(k, w, 0, d, 1.9f, 4.6f, false);
}

// --------------------------------------------------------------- skate spot --
void skate(Kit& k, uint32_t& rng, float w, float d) {
    SimpleMeshData& s = k[S::Stone];
    SimpleMeshData& p = k[S::Plaster];
    SimpleMeshData& m = k[S::Metal];
    static const Vec3 spray[5] = { ink::orange, ink::sky, { .60f, .10f, .35f }, { .25f, .50f, .12f }, ink::yellow };
    k.flat(s, -w + .1f, .1f, w - .1f, d - .1f, .024f, ink::concrete * .9f);
    // Quarter pipes facing each other: a curve in seven flats, a deck, steel coping.
    const float R = 2.1f, high = 1.45f;
    for (float e : { -1.0f, 1.0f }) {
        const float top = std::acos(1.0f - high / R), z0 = d * .28f, z1 = d * .82f, foot = w - 1.6f - R * std::sin(top);
        auto at = [&](int i) { const float a = top * (float)i / 7.0f; return Vec3(e * (foot + R * std::sin(a)), .03f + R * (1 - std::cos(a)), 0); };
        for (int i = 0; i < 7; ++i) {
            const Vec3 a = at(i), b = at(i + 1), A(0, 0, z0), B(0, 0, z1);
            k.sheet(p, Vec3(-e, .8f, 0), a + A, b + A, b + B, a + B, ink::concrete * 1.1f);
            for (float q : { z0, z1 }) k.sheet(p, Vec3(0, 0, q == z0 ? -1.0f : 1.0f), Vec3(a.x, 0, q), Vec3(b.x, 0, q), Vec3(b.x, b.y, q), Vec3(a.x, a.y, q), spray[(i + (e > 0)) % 5]);
            // Steps for whoever walks up it: a slope of boxes.
            if (a.y > .25f) k.solid(.5f * (a.x + b.x), .5f * a.y, .5f * (z0 + z1), .5f * std::fabs(b.x - a.x), .5f * a.y, .5f * (z1 - z0), Surface::Concrete);
        }
        const float x = at(7).x;
        k.pipe(m, Vec3(x, high + .04f, z0), Vec3(x, high + .04f, z1), .035f, ink::steel, 6);
        k.box(p, x + e * .70f, .5f * high + .015f, .5f * (z0 + z1), .70f, .5f * high + .015f, .5f * (z1 - z0), ink::concrete, Standing);
        k.solid(x + e * .70f, .5f * high, .5f * (z0 + z1), .70f, .5f * high, .5f * (z1 - z0), Surface::Concrete);
        const Vec3 back(x + e * 1.41f, .75f, .5f * (z0 + z1));
        for (float z : { z0 + .1f, z1 - .1f }) k.pipe(m, Vec3(back.x - e * .06f, high, z), Vec3(back.x - e * .06f, high + 1.0f, z), .025f, ink::steel);
        k.pipe(m, Vec3(back.x - e * .06f, high + 1.0f, z0 + .1f), Vec3(back.x - e * .06f, high + 1.0f, z1 - .1f), .025f, ink::steel);
    }
    // The box in the middle: two banks, a flat, a rail along it.
    const float cz = .55f * d, bw = 1.25f, h = .55f;
    k.box(p, 0, .5f * h, cz, 1.0f, .5f * h, bw, spray[2], Front | Back | Top);
    for (float e : { -1.0f, 1.0f }) {
        k.sheet(s, Vec3(e, 1, 0), Vec3(e * 1.0f, h, cz - bw), Vec3(e * 1.0f, h, cz + bw), Vec3(e * 2.6f, .03f, cz + bw), Vec3(e * 2.6f, .03f, cz - bw), ink::concrete);
        for (float z : { -bw, bw }) k.tri(p, Vec3(0, 0, z), Vec3(e, 0, cz + z), Vec3(e * 2.6f, 0, cz + z), Vec3(e, h, cz + z), spray[2] * .8f);
        k.pipe(m, Vec3(e * .8f, h, cz), Vec3(e * .8f, h + .38f, cz), .03f, ink::yellow);
        k.solid(e * 1.45f, .13f, cz, .44f, .13f, bw, Surface::Concrete);
    }
    k.pipe(m, Vec3(-1.4f, h + .38f, cz), Vec3(1.4f, h + .38f, cz), .035f, ink::yellow, 6);
    k.solid(0, .5f * h, cz, 1.0f, .5f * h, bw, Surface::Concrete);
    // A ledge, waxed black along its edge, and a wall for whoever has a can.
    k.box(s, 0, .22f, d * .24f, 2.6f, .22f, .30f, ink::concrete);
    k.box(m, 0, .435f, d * .24f + .295f, 2.6f, .015f, .02f, ink::black, Whole & ~Back);
    k.solid(0, .22f, d * .24f, 2.6f, .22f, .30f, Surface::Concrete);
    k.box(s, 0, 1.25f, .25f, w - .6f, 1.25f, .12f, ink::concrete * .85f);
    k.solid(0, 1.25f, .25f, w - .6f, 1.25f, .12f, Surface::Concrete);
    static const char* const tag[5] = { "ZEKO", "RISE", "MOB 9", "KAZ", "DUSK" };
    float x = -w + 2.4f;
    for (int i = 0; i < 5 && x < w - 2.2f; ++i) {
        const Vec3 c = spray[(i + 1) % 5];
        const float high2 = pick(rng, .85f, 1.25f), wide = k.text(p, tag[i], Vec3(), Vec3(-1, 0, 0), Vec3(0, 1, 0), high2, c, .26f, true);
        if (x + wide > w - .8f) break;
        k.text(p, tag[i], Vec3(x + .5f * wide + .05f, 1.20f, .378f), Vec3(-1, 0, 0), Vec3(0, 1, 0), high2, ink::black, .36f);
        k.text(p, tag[i], Vec3(x + .5f * wide, 1.24f, .386f), Vec3(-1, 0, 0), Vec3(0, 1, 0), high2, c, .24f);
        x += wide + .6f;
    }
}

// ------------------------------------------------------------------- garden --
void garden(Kit& k, uint32_t& rng, float w, float d) {
    static const Vec3 crop[5] = { { .45f, .75f, .30f }, { .60f, .85f, .40f }, { .30f, .55f, .30f }, { .55f, .60f, .25f }, { .70f, .80f, .45f } };
    SimpleMeshData& wood = k[S::Wood];
    k.flat(k[S::Plaster], -w + .1f, .1f, w - .1f, d - .1f, .024f, Vec3(.20f, .16f, .10f));
    // Raised beds in a grid with barrow-wide paths; no two gardeners agree.
    const int nx = (int)((2.0f * w - 6.5f) / 3.3f), nz = std::max(1, (int)((d - 5.5f) / 2.9f));
    for (int i = 0; i < nx; ++i)
        for (int j = 0; j < nz; ++j) {
            const float x = -w + 2.6f + 3.3f * (float)i, z = 2.2f + 2.9f * (float)j;
            k.box(wood, x, .19f, z, 1.10f, .19f, .75f, ink::wood * pick(rng, .7f, 1.1f), Sides);
            k.flat(k[S::Soil], x - 1.1f, z - .75f, x + 1.1f, z + .75f, .36f, ink::soil);
            const int kind = dice(rng, 4);
            const Vec3 c = crop[dice(rng, 5)];
            if (kind == 0) {                                          // beans up a wigwam of canes
                for (float cx : { -.6f, .4f })
                    for (int q = 0; q < 3; ++q) {
                        const float a = TWO_PI * (float)q / 3.0f;
                        k.pipe(wood, Vec3(x + cx + .30f * std::cos(a), .36f, z + .30f * std::sin(a)), Vec3(x + cx, 1.9f, z), .012f, ink::ply, 3);
                    }
                for (float cx : { -.6f, .4f }) k.lathe(k[S::Grass], x + cx, .4f, z, { { .28f, 0 }, { .20f, .6f }, { .05f, 1.35f } }, c, 6);
            } else {
                const int rows = kind == 1 ? 2 : 3;
                for (int r = 0; r < rows; ++r)
                    for (int q = 0; q < 4; ++q) {
                        const float px = x - .80f + .53f * (float)q, pz = z - .45f + .9f * ((float)r + .0f) / (float)(rows - 1), s = pick(rng, .13f, .2f);
                        k.ball(k[S::Grass], px, .38f + s * .7f, pz, s, s * (kind == 1 ? 1.7f : 1.0f), s, c, 2, 5);
                        if (kind == 1) k.box(k[S::Moulded], px, .50f, pz + s * .7f, .04f, .04f, .04f, ink::red);
                    }
            }
            k.solid(x, .20f, z, 1.12f, .20f, .77f, Surface::Wood);
        }
    // The shed, the water butt, sunflowers along the back.
    Kit h = k.in(w - 2.0f, 0, 2.2f);
    h.box(h[S::Wood], 0, 1.05f, 0, 1.2f, 1.05f, 1.0f, Vec3(.10f, .26f, .28f), Sides);
    for (float s : { -1.0f, 1.0f }) {
        h.sheet(h[S::Wood], Vec3(s, 1.5f, 0), Vec3(s * 1.4f, 1.98f, -1.15f), Vec3(s * 1.4f, 1.98f, 1.15f), Vec3(0, 2.75f, 1.15f), Vec3(0, 2.75f, -1.15f), Vec3(.16f, .13f, .11f), true);
        h.tri(h[S::Wood], Vec3(0, 0, s), Vec3(-1.2f, 2.1f, s), Vec3(1.2f, 2.1f, s), Vec3(0, 2.72f, s), Vec3(.10f, .26f, .28f));
    }
    h.box(h[S::Moulded], -.2f, .95f, 1.01f, .42f, .92f, .02f, ink::cream, Sides);
    h.solid(0, 1.1f, 0, 1.2f, 1.1f, 1.0f, Surface::Wood);
    k.lathe(k[S::Moulded], w - 3.8f, 0, 1.6f, { { .28f, 0 }, { .33f, .45f }, { .29f, .9f }, { 0, .91f } }, ink::blue, 10);
    k.solid(w - 3.8f, .45f, 1.6f, .30f, .45f, .30f);
    for (float x = -w + .8f; x < w - 5.0f; x += pick(rng, .7f, 1.5f)) {
        const float y = pick(rng, 1.5f, 2.3f);
        k.pipe(k[S::Grass], Vec3(x, 0, .6f), Vec3(x, y, .65f), .018f, crop[2], 3);
        k.disc(k[S::Moulded], Vec3(x, y, .69f), Vec3(0, .2f, 1), .19f, ink::yellow, 8);
        k.disc(k[S::Soil], Vec3(x, y, .705f), Vec3(0, .2f, 1), .09f, ink::soil, 6);
        k.sheet(k[S::Grass], Vec3(0, 1, .3f), Vec3(x, .55f * y, .62f), Vec3(x + .16f, .60f * y, .72f), Vec3(x + .34f, .55f * y, .66f), Vec3(x + .16f, .54f * y, .56f), crop[2], true);
    }
    // Picnic table under a pergola, and the name over the gate.
    Kit t = k.in(w - 2.6f, 0, d - 3.2f);
    t.box(t[S::Wood], 0, .74f, 0, .9f, .03f, .38f, ink::wood, Whole);
    for (float z : { -.68f, .68f }) t.box(t[S::Wood], 0, .44f, z, .9f, .025f, .14f, ink::wood, Whole);
    for (float x : { -.6f, .6f }) for (float e : { -1.0f, 1.0f }) t.pipe(t[S::Wood], Vec3(x, 0, e * .62f), Vec3(x, .72f, e * .18f), .035f, ink::wood * .8f);
    t.solid(0, .39f, 0, .9f, .39f, .80f, Surface::Wood);
    k.box(k[S::Wood], 0, 2.55f, d, 2.4f, .24f, .04f, Vec3(.12f, .26f, .14f), Whole);
    k.sign("COMMUNITY GARDEN", 0, 2.55f, d + .046f, .22f, ink::cream);
    for (float s : { -1.0f, 1.0f }) k.box(k[S::Wood], s * 1.3f, 1.35f, d, .06f, 1.35f, .06f, ink::wood * .7f);
    enclose(k, w, 0, d, 1.6f, 2.4f);
}

// ------------------------------------------------------------ recycling yard --
void scrap(Kit& k, uint32_t& rng, float w, float d) {
    SimpleMeshData& p = k[S::Plaster];
    SimpleMeshData& m = k[S::Metal];
    // Bays between blockwork walls, a heap in each.
    static const Vec3 stuff[4] = { { .30f, .14f, .07f }, { .36f, .36f, .37f }, { .40f, .33f, .24f }, { .12f, .22f, .17f } };
    const int bays = std::max(2, (int)((2.0f * w - 9.0f) / 6.0f));
    for (int i = 0; i <= bays; ++i) {
        const float x = -w + .6f + 6.0f * (float)i;
        k.box(k[S::BoardConcrete], x, 1.1f, 3.0f, .25f, 1.1f, 2.6f, ink::concrete);
        k.solid(x, 1.1f, 3.0f, .25f, 1.1f, 2.6f, Surface::Concrete);
        if (i == bays) break;
        const Vec3 c = stuff[i % 4];
        const float cx = x + 3.0f;
        for (int j = 0; j < 4; ++j)
            k.ball(p, cx + pick(rng, -1.0f, 1.0f), .25f, 2.6f + pick(rng, -.7f, .7f), pick(rng, 1.3f, 1.8f), pick(rng, 1.2f, 2.1f), pick(rng, 1.2f, 1.7f), c * pick(rng, .75f, 1.1f), 4, 7);
        for (int j = 0; j < 9; ++j) {                                  // pipes and sheet sticking out of it
            const Vec3 a(cx + pick(rng, -1.7f, 1.7f), pick(rng, .5f, 1.3f), 2.7f + pick(rng, -1.0f, 1.3f));
            k.pipe(m, a, a + Vec3(pick(rng, -1.0f, 1.0f), pick(rng, .4f, 1.1f), pick(rng, -.6f, .6f)), pick(rng, .025f, .07f), c * pick(rng, .7f, 1.6f), 4);
        }
        k.solid(cx, .85f, 2.6f, 2.2f, .85f, 1.9f, Surface::Metal);
    }
    // Pressed cars, three high, and bales of cans tied with wire.
    for (int i = 0; i < 3; ++i) {
        const float x = w - 4.4f, z = 6.4f + 2.3f * (float)i;
        if (z > d - 5.5f) break;
        const int n = 2 + dice(rng, 3);
        for (int j = 0; j < n; ++j) k.box(p, x + pick(rng, -.15f, .15f), .33f + .66f * (float)j, z, 2.1f, .30f, .85f, carPaint(rng) * pick(rng, .7f, 1.0f) + Vec3(.03f, .012f, .004f), Whole);
        k.solid(x, .33f * (float)n, z, 2.2f, .33f * (float)n, .88f);
    }
    const int row = (int)((w - 3.5f) / 1.45f);
    for (int i = 0; i < row; ++i) {
        const float x = -w + 1.6f + 1.45f * (float)i, z = d - 2.0f;
        const int n = 1 + dice(rng, 3);
        for (int j = 0; j < n; ++j) {
            const Vec3 c = rnd(rng) < .5f ? ink::zinc * .8f : ink::card * .9f;
            k.box(p, x, .52f + 1.02f * (float)j, z, .62f, .50f, .55f, c * pick(rng, .8f, 1.1f), Whole);
            for (float s : { -.3f, .3f }) k.box(m, x + s, .52f + 1.02f * (float)j, z + .555f, .012f, .50f, .006f, ink::black, Front);
        }
        k.solid(x, .51f * (float)n, z, .62f, .51f * (float)n, .55f);
    }
    // The grab: tracks, a cab, a boom with a five fingered claw.
    Kit g = k.in(-w * .15f, 0, .50f * d, .35f);
    const Vec3 body(.62f, .36f, .03f);
    for (float s : { -1.0f, 1.0f }) g.box(g[S::Enamel], s * .95f, .38f, 0, .26f, .36f, 1.6f, ink::black, Whole);
    g.box(p, 0, 1.25f, -.35f, 1.1f, .45f, 1.35f, body, Whole);
    g.box(m, .62f, 2.05f, .45f, .46f, .55f, .60f, ink::pane, Sides);
    g.box(p, .62f, 2.64f, .45f, .50f, .05f, .65f, body, Whole);
    g.pipe(m, Vec3(-.35f, 1.5f, .7f), Vec3(-.35f, 4.6f, 2.5f), .16f, body, 4);
    g.pipe(m, Vec3(-.35f, 4.6f, 2.5f), Vec3(-.35f, 3.3f, 4.6f), .12f, body, 4);
    for (int i = 0; i < 5; ++i) {
        const float a = TWO_PI * (float)i / 5.0f;
        const Vec3 c(-.35f, 2.9f, 4.7f), o(std::cos(a), 0, std::sin(a));
        g.pipe(m, c, c + o * .55f - Vec3(0, .35f, 0), .05f, ink::black, 4);
        g.pipe(m, c + o * .55f - Vec3(0, .35f, 0), c + o * .20f - Vec3(0, 1.05f, 0), .04f, ink::black, 4);
    }
    g.solid(0, 1.0f, 0, 1.25f, 1.0f, 1.8f);
    { Kit s = k.in(w - 7.8f, 0, d - 2.4f); skip(s, rng, 3.4f); }
    fence(k, Vec3(-w, 0, 0), Vec3(-w, 0, d), 2.6f);
    fence(k, Vec3(w, 0, 0), Vec3(w, 0, d), 2.6f);
    // Corrugated sheet to the road, lettered by hand.
    for (float s : { -1.0f, 1.0f }) {
        const float a = s > 0 ? 3.0f : -w + .15f, b = s > 0 ? w - .15f : -3.0f;
        const int n = (int)((b - a) / 1.1f);
        for (int i = 0; i < n; ++i)
            k.box(k[S::Corrugated], lerpf(a, b, ((float)i + .5f) / (float)n), 1.2f, d, .5f * (b - a) / (float)n - .015f, 1.2f, .03f, (i & 1 ? Vec3(.13f, .22f, .25f) : Vec3(.20f, .22f, .22f)) * pick(rng, .8f, 1.15f));
        k.solid(.5f * (a + b), 1.2f, d, .5f * (b - a), 1.2f, .06f, Surface::ThinMetal);
        k.sign(s > 0 ? "WE BUY" : "METAL", .5f * (a + b), 1.35f, d + .036f, .72f, ink::yellow);
    }
}

// ------------------------------------------------------------- food trucks --
void feast(Kit& k, uint32_t& rng, float w, float d) {
    // Trucks along the back with their hatches to the tables.
    const int n = std::max(2, (int)((2.0f * w - 2.0f) / 8.0f));
    for (int i = 0; i < n; ++i) { Kit t = k.in(lerpf(-w, w, ((float)i + .5f) / (float)n), 0, 2.0f, -HALF_PI); foodTruck(t, rng); }
    SimpleMeshData& wood = k[S::Wood];
    const int rows = std::max(1, (int)((d - 6.5f) / 3.6f)), cols = (int)((2.0f * w - 3.0f) / 3.6f);
    for (int j = 0; j < rows; ++j)
        for (int i = 0; i < cols; ++i) {
            if (rnd(rng) < .22f) continue;
            Kit t = k.in(lerpf(-w + 1.5f, w - 1.5f, ((float)i + .5f) / (float)cols), 0, 6.6f + 3.4f * (float)j);
            t.box(wood, 0, .74f, 0, .9f, .03f, .38f, ink::wood, Whole);
            for (float z : { -.68f, .68f }) t.box(wood, 0, .44f, z, .9f, .025f, .14f, ink::wood, Whole);
            for (float x : { -.6f, .6f }) t.box(wood, x, .36f, 0, .04f, .36f, .60f, ink::wood * .7f, Sides);
            if (rnd(rng) < .6f) parasol(t, 0, 0, 1.25f, 2.25f, rnd(rng) < .5f ? ink::red : ink::sky, ink::white);
            t.solid(0, .39f, 0, .9f, .39f, .80f, Surface::Wood);
        }
    // Bulbs on wires, post to post across the yard.
    for (float s : { -1.0f, 1.0f }) for (float z : { 4.6f, d - .5f }) { k.pipe(k[S::Ironwork], Vec3(s * (w - .3f), 0, z), Vec3(s * (w - .3f), 4.4f, z), .05f, ink::iron, 5); k.solid(s * (w - .3f), 2.2f, z, .06f, 2.2f, .06f); }
    const Vec3 post[4] = { { -w + .3f, 4.35f, 4.6f }, { w - .3f, 4.35f, 4.6f }, { w - .3f, 4.35f, d - .5f }, { -w + .3f, 4.35f, d - .5f } };
    for (int e = 0; e < 6; ++e) {
        const Vec3 a = post[e < 4 ? e : e - 4], b = post[e < 4 ? (e + 1) % 4 : e - 2];
        const int m = std::max(4, (int)(length(b - a) / 1.6f));
        auto sag = [&](int i) { const float u = (float)i / (float)m; return lerp(a, b, u) - Vec3(0, 3.2f * u * (1 - u), 0); };
        for (int i = 0; i < m; ++i) {
            k.pipe(k[S::Moulded], sag(i), sag(i + 1), .008f, ink::black, 3);
            const Vec3 q = sag(i);
            if (i) k.lathe(k.glow(), q.x, q.y - .14f, q.z, { { 0, 0 }, { .05f, .05f }, { .02f, .13f } }, Vec3(.80f, .60f, .32f), 5);
        }
    }
    k.lamp(0, 3.4f, .55f * d, Vec3(1.0f, .74f, .42f), 180, 18);
    k.box(k[S::Wood], 0, 3.3f, d - .5f, 3.6f, .38f, .05f, Vec3(.10f, .10f, .11f), Whole);
    k.sign("THE UNDERPASS KITCHEN", 0, 3.3f, d - .44f, .28f, ink::yellow);
    for (float s : { -1.0f, 1.0f }) { k.box(k[S::Wood], s * 3.5f, 1.85f, d - .5f, .07f, 1.85f, .07f, ink::wood * .6f); k.solid(s * 3.5f, 1.85f, d - .5f, .07f, 1.85f, .07f, Surface::Wood); }
}

// ------------------------------------------------------------- lorries -------
void depot(Kit& k, uint32_t& rng, float w, float d) {
    const int n = (int)((2.0f * w - 9.0f) / 3.6f);
    for (int i = 0; i < n; ++i) {
        const float x = -w + 2.2f + 3.6f * (float)i;
        line(k, x - 1.8f, 1.0f, x - 1.8f, 9.0f, .030f, ink::yellow, .05f);
        if (rnd(rng) < .22f) continue;
        Kit t = k.in(x, 0, 5.0f);
        const Car c = rnd(rng) < .7f ? Car::BoxTruck : Car::Van;
        car(t, c, c == Car::Van ? ink::white : carPaint(rng) + Vec3(.03f, .06f, .10f));
        carSolid(t, c);
    }
    // Steel boxes two high by the end wall, a loading gantry of pallets before them.
    static const Vec3 steel[4] = { { .34f, .09f, .05f }, { .06f, .18f, .28f }, { .30f, .30f, .28f }, { .08f, .24f, .14f } };
    for (int j = 0; j < 2; ++j) {
        const Vec3 c = steel[dice(rng, 4)];
        const float y = 1.31f + 2.62f * (float)j, x = w - 2.0f;
        k.box(k[S::Metal], x, y, 4.0f, 1.22f, 1.295f, 3.05f, c, Whole);
        for (float s : { -1.0f, 1.0f })
            for (int i = 0; i < 9; ++i) k.box(k[S::Metal], x + s * 1.245f, y, 1.35f + .66f * (float)i, .025f, 1.10f, .14f, c * 1.15f, Sides);
        for (float s : { -.6f, .6f }) k.box(k[S::ZincSheet], x + s, y, 7.07f, .02f, 1.2f, .02f, ink::zinc, Sides);
    }
    k.solid(w - 2.0f, 2.61f, 4.0f, 1.27f, 2.61f, 3.05f);
    for (int i = 0; i < 4; ++i) { Kit t = k.in(-w + 2.5f + 3.2f * (float)i, 0, d - 1.4f); kerbItem(i & 1 ? Kerb::Drum : Kerb::Pallets).make(t, rng, i & 1 ? 1.26f : 2.6f); }
    fence(k, Vec3(-w, 0, 0), Vec3(-w, 0, d), 2.4f);
    fence(k, Vec3(w, 0, 0), Vec3(w, 0, d), 2.4f);
}

// --------------------------------------------------------- the crane's site --
void crane(Kit& mast, float reach, float high, float yaw) {
    Kit k = mast;
    SimpleMeshData& m = k[S::Metal];
    const Vec3 c(.62f, .38f, .03f);
    const float h = .85f;
    k.box(k[S::BoardConcrete], 0, .35f, 0, 2.6f, .35f, 2.6f, ink::concrete);
    for (float x : { -h, h }) for (float z : { -h, h }) k.pipe(m, Vec3(x, .7f, z), Vec3(x, high, z), .075f, c, 4);
    const int bays = (int)(high / 1.8f);
    for (int i = 0; i < bays; ++i) {
        const float a = lerpf(.7f, high, (float)i / (float)bays), b = lerpf(.7f, high, (float)(i + 1) / (float)bays), s = (i & 1) ? h : -h;
        k.pipe(m, Vec3(-s, a, -h), Vec3(s, b, -h), .035f, c, 3); k.pipe(m, Vec3(s, a, h), Vec3(-s, b, h), .035f, c, 3);
        k.pipe(m, Vec3(-h, a, s), Vec3(-h, b, -s), .035f, c, 3); k.pipe(m, Vec3(h, a, -s), Vec3(h, b, s), .035f, c, 3);
        for (float e : { -h, h }) { k.pipe(m, Vec3(-h, b, e), Vec3(h, b, e), .03f, c, 3); k.pipe(m, Vec3(e, b, -h), Vec3(e, b, h), .03f, c, 3); }
    }
    // Slewing ring, cab, cat head, and the jib with its counterweight.
    k = mast.in(0, 0, 0, yaw);
    k.lathe(m, 0, high, 0, { { 1.25f, 0 }, { 1.25f, .5f }, { .9f, .8f }, { 0, .81f } }, ink::iron, 14);
    k.box(k[S::Moulded], 1.35f, high + 1.6f, 1.0f, .65f, .95f, .85f, ink::white, Whole);
    k.box(m, 1.35f, high + 1.75f, 1.87f, .55f, .60f, .02f, ink::pane, Sides);
    k.box(m, 2.02f, high + 1.75f, 1.05f, .02f, .60f, .60f, ink::pane, Sides);
    const float y = high + 1.4f, top = y + 6.2f;
    for (float x : { -.55f, .55f }) for (float z : { -.55f, .55f }) k.pipe(m, Vec3(x, high + .8f, z), Vec3(x * .15f, top, z * .15f), .07f, c, 4);
    const int cells = (int)(reach / 2.0f);
    for (float s : { -1.0f, 1.0f }) k.pipe(m, Vec3(s * .6f, y, .5f), Vec3(s * .6f, y, reach), .055f, c, 4);
    k.pipe(m, Vec3(0, y + 1.1f, .5f), Vec3(0, y + 1.1f, reach), .06f, c, 4);
    for (int i = 0; i < cells; ++i) {
        const float a = lerpf(.5f, reach, (float)i / (float)cells), b = lerpf(.5f, reach, (float)(i + 1) / (float)cells), q = .5f * (a + b);
        for (float s : { -.6f, .6f }) { k.pipe(m, Vec3(s, y, a), Vec3(0, y + 1.1f, q), .028f, c, 3); k.pipe(m, Vec3(0, y + 1.1f, q), Vec3(s, y, b), .028f, c, 3); }
        k.pipe(m, Vec3(-.6f, y, a), Vec3(.6f, y, b), .025f, c, 3);
    }
    for (float s : { -.6f, .6f }) k.box(m, s, y, -6.0f, .08f, .12f, 6.0f, c, Whole);
    for (int i = 0; i < 7; ++i) k.box(m, 0, y - .02f, -1.0f - 1.6f * (float)i, .55f, .04f, .08f, c, Whole);
    k.box(k[S::BoardConcrete], 0, y - 1.0f, -10.8f, .75f, 1.3f, 1.0f, ink::concrete, Whole);
    k.box(k[S::Plaster], 0, y + .85f, -7.6f, .55f, .65f, 1.1f, ink::iron * 1.5f, Whole);
    for (float z : { .62f * reach, .30f * reach }) k.pipe(m, Vec3(0, top, 0), Vec3(0, y + 1.15f, z), .03f, ink::iron, 3);
    k.pipe(m, Vec3(0, top, 0), Vec3(0, y + .12f, -10.5f), .03f, ink::iron, 3);
    k.box(k.glow(), 0, top + .15f, 0, .12f, .15f, .12f, Vec3(.80f, .05f, .03f), Whole);
    k.box(k.glow(), 0, y + 1.3f, reach, .10f, .12f, .10f, Vec3(.80f, .05f, .03f), Whole);
    // Trolley, falls, hook and a skip of blocks on its way up.
    const float t = .55f * reach, hang = high * .52f;
    k.box(m, 0, y - .20f, t, .62f, .12f, .55f, ink::iron, Whole);
    for (float s : { -.12f, .12f }) k.pipe(m, Vec3(s, y - .3f, t), Vec3(s, hang + .7f, t), .016f, ink::black, 3);
    k.box(m, 0, hang + .45f, t, .16f, .28f, .10f, ink::yellow, Whole);
    for (float x : { -.7f, .7f }) for (float z : { -.5f, .5f }) k.pipe(m, Vec3(0, hang + .2f, t), Vec3(x, hang - 1.3f, t + z), .012f, ink::black, 3);
    k.box(k[S::Softwood], 0, hang - 1.38f, t, .80f, .06f, .55f, ink::ply, Whole);
    k.box(k[S::Brick], 0, hang - 1.0f, t, .70f, .32f, .48f, Vec3(.42f, .17f, .12f), Whole);
    mast.solid(0, .35f, 0, 2.6f, .35f, 2.6f, Surface::Concrete);
    mast.solid(0, .5f * high + .36f, 0, .92f, .5f * high - .36f, .92f);
}

void site(Kit& k, uint32_t& rng, float w, float d) {
    SimpleMeshData& s = k[S::Stone];
    SimpleMeshData& p = k[S::Plaster];
    SimpleMeshData& m = k[S::Metal];
    k.flat(p, -w + .1f, .1f, w - .1f, d - .1f, .024f, Vec3(.23f, .18f, .12f));
    // The frame: columns and slabs, each storey less finished than the one below.
    const float x0 = -w + 3.0f, x1 = 2.0f, z0 = 2.0f, z1 = d - 7.0f, storey = 3.5f;
    const int floors = 6, nx = 5, nz = 3;
    for (int f = 0; f <= floors; ++f) {
        const float y = storey * (float)f, end = f == floors ? lerpf(x0, x1, .55f) : x1;
        const float X = .5f * (x0 + end), H = .5f * (end - x0) + .5f;
        if (f) {
            k.box(s, X, y - .13f, .5f * (z0 + z1), H, .13f, .5f * (z1 - z0) + .5f, ink::concrete * .95f, Whole);
            k.solid(X, y - .13f, .5f * (z0 + z1), H, .13f, .5f * (z1 - z0) + .5f, Surface::Concrete);
        }
        for (int i = 0; i < nx; ++i)
            for (int j = 0; j < nz; ++j) {
                const float x = lerpf(x0, x1, (float)i / (float)(nx - 1)), z = lerpf(z0, z1, (float)j / (float)(nz - 1));
                if (x > end + .1f) continue;
                if (f < floors - 1 || (f == floors - 1 && x < end)) {
                    const float topY = y + storey - .26f;
                    if (f == floors - 1 && x > lerpf(x0, x1, .56f)) {}
                    else k.box(s, x, .5f * (y + topY), z, .22f, .5f * (topY - y), .22f, ink::concrete, Sides);
                    if (f == 0) k.solid(x, .5f * topY, z, .22f, .5f * topY, .22f, Surface::Concrete);
                }
                // Starter bars wherever nothing has been poured on top yet.
                if (f == floors || (f == floors - 1 && x > lerpf(x0, x1, .56f)))
                    for (float a : { -.14f, .14f }) for (float b : { -.14f, .14f }) k.pipe(m, Vec3(x + a, y, z + b), Vec3(x + a * .9f, y + 1.3f, z + b * .9f), .014f, Vec3(.28f, .12f, .06f), 3);
            }
        // Rails and netting at the open edge.
        if (f && f < floors)
            for (float z : { z0 - .45f, z1 + .45f }) {
                for (float q : { .55f, 1.05f }) k.pipe(m, Vec3(x0 - .4f, y + q, z), Vec3(end + .4f, y + q, z), .018f, ink::orange, 3);
                if (f > 1 && z > z1) for (int i = 0; i < 4; ++i)
                    if (rnd(rng) < .5f) k.sheet(p, Vec3(0, 0, 1), Vec3(lerpf(x0, end, .25f * (float)i), y + .05f, z + .04f), Vec3(lerpf(x0, end, .25f * (float)(i + 1)), y + .05f, z + .04f),
                                                Vec3(lerpf(x0, end, .25f * (float)(i + 1)), y + 2.6f, z + .04f), Vec3(lerpf(x0, end, .25f * (float)i), y + 2.6f, z + .04f), Vec3(.70f, .28f, .04f), true);
            }
        // Two floors have their brick infill started.
        if (f < 2) for (int i = 0; i + 1 < nx; ++i) {
            const float a = lerpf(x0, x1, (float)i / (float)(nx - 1)) + .25f, b = lerpf(x0, x1, (float)(i + 1) / (float)(nx - 1)) - .25f, hh = pick(rng, .5f, 1.5f);
            k.box(k[S::Brick], .5f * (a + b), y + hh + .01f, z0, .5f * (b - a), hh, .11f, Vec3(.42f, .17f, .12f));
        }
    }
    // Stair tower of scaffold at the end of the slabs.
    for (float x : { x1 + .9f, x1 + 3.1f }) for (float z : { z0, z0 + 1.6f }) k.pipe(m, Vec3(x, 0, z), Vec3(x, storey * 5.0f + 1.0f, z), .035f, ink::zinc, 4);
    for (int f = 0; f < 5; ++f) {
        const float a = storey * (float)f, b = a + storey, e = (f & 1) ? -1.0f : 1.0f, cx = x1 + 2.0f;
        k.sheet(k[S::Softwood], Vec3(-e, 1, 0), Vec3(cx - e * 1.0f, a + .05f, z0 + .1f), Vec3(cx - e * 1.0f, a + .05f, z0 + 1.5f), Vec3(cx + e * 1.0f, b, z0 + 1.5f), Vec3(cx + e * 1.0f, b, z0 + .1f), ink::ply, true);
        for (float z : { z0, z0 + 1.6f }) k.pipe(m, Vec3(cx - e * 1.1f, a + 1.0f, z), Vec3(cx + e * 1.1f, b + 1.0f, z), .02f, ink::zinc, 3);
    }
    k.solid(x1 + 2.0f, 8.0f, z0 + .8f, 1.2f, 8.0f, .85f);
    Kit c = k.in(w - 5.5f, 0, 5.0f);
    crane(c, 34.0f, 38.0f, -.9f);
    // Site huts, a mixer lorry's worth of sand, bar stacks, a skip.
    for (int j = 0; j < 2; ++j) {
        k.box(p, w - 4.2f, 1.30f + 2.62f * (float)j, d - 2.6f, 3.0f, 1.28f, 1.2f, j ? ink::cream : ink::sky, Whole);
        for (float x : { -1.6f, 1.4f }) k.box(m, w - 4.2f + x, 1.55f + 2.62f * (float)j, d - 3.81f, .6f, .45f, .012f, ink::pane, Sides);
    }
    k.solid(w - 4.2f, 2.61f, d - 2.6f, 3.0f, 2.61f, 1.2f, Surface::ThinMetal);
    for (int i = 0; i < 3; ++i) k.ball(p, -w + 3.0f + 1.7f * (float)i, .05f, d - 3.2f, 1.7f, pick(rng, .8f, 1.4f), 1.4f, Vec3(.46f, .36f, .20f), 4, 8);
    k.solid(-w + 4.7f, .45f, d - 3.2f, 2.6f, .45f, 1.0f, Surface::Sand);
    for (int i = 0; i < 6; ++i) k.pipe(m, Vec3(-3.4f, .08f + .10f * (float)(i / 3), d - 3.6f + .13f * (float)(i % 3)), Vec3(2.8f, .08f + .10f * (float)(i / 3), d - 3.6f + .13f * (float)(i % 3)), .05f, Vec3(.28f, .12f, .06f), 4);
    { Kit t = k.in(w - 11.5f, 0, d - 2.4f); skip(t, rng, 3.4f); }
    // Hoarding all round, a gate, and who is doing this to you.
    const Vec3 board(.04f, .13f, .26f);
    auto hoard = [&](float ax, float az, float bx, float bz) {
        const Vec3 h(std::max(.5f * std::fabs(bx - ax), .04f), 1.2f, std::max(.5f * std::fabs(bz - az), .04f));
        k.box(k[S::Hoarding], .5f * (ax + bx), 1.2f, .5f * (az + bz), h.x, h.y, h.z, board);
        k.box(k[S::SignBoard], .5f * (ax + bx), 2.43f, .5f * (az + bz), h.x + .03f, .03f, h.z + .03f, ink::white, Whole);
        k.solid(.5f * (ax + bx), 1.2f, .5f * (az + bz), std::max(h.x, .06f), 1.2f, std::max(h.z, .06f), Surface::Wood);
    };
    hoard(-w, 0, w, 0); hoard(-w, .1f, -w, d - .1f); hoard(w, .1f, w, d - .1f);
    hoard(-w, d, -3.0f, d); hoard(3.0f, d, w, d);
    k.sign("HALVORSEN BUILD", -.5f * w - 1.5f, 1.45f, d + .046f, .62f, ink::white);
    k.sign("KEEP OUT", .5f * w + 1.5f, 1.45f, d + .046f, .62f, ink::yellow);
}

} // namespace

// The free ground of every strip block, given out from one end to the other. The
// least used kind that fits goes next, so no two neighbours are alike.
void buildYards(const NewYork& city, Plan& plan, Sheets& sheets, NyDetail& out) {
    struct Use { void (*make)(Kit&, uint32_t&, float, float); float wide, deep, room; int most; bool tall; int made = 0; };
    Use uses[] = { { site, 40.0f, 25.0f, 1e8f, 1, true }, { court, 30.0f, 17.0f, 1e8f, 5, false }, { carPark, 34.0f, 17.5f, 5.0f, 2, false },
                   { playground, 21.0f, 17.0f, 1e8f, 3, false }, { scrap, 31.0f, 19.0f, 1e8f, 2, false }, { feast, 26.0f, 16.0f, 1e8f, 2, false },
                   { skate, 25.0f, 16.0f, 5.0f, 3, false }, { garden, 27.0f, 17.0f, 1e8f, 1, false }, { carLot, 27.0f, 18.0f, 1e8f, 1, false },
                   { depot, 28.0f, 16.0f, 5.4f, 2, false } };
    uint32_t rng = 0x7A11D5u;
    for (const NyBlock& b : city.blocks()) {
        if (b.zone != NyZone::Strip) continue;
        for (int s : { -1, 1 }) {
            const float back = ny::kCrossZ + (float)s * (.5f * (b.z1 - b.z0) - 29.2f);
            for (float x = b.x0 + 3.0f; x < b.x1 - 16.0f; ) {
                Use* best = nullptr;
                for (Use& u : uses) {
                    if (u.made >= u.most || x + u.wide > b.x1 - 3.0f || (best && best->made <= u.made)) continue;
                    const Rect r = Rect::of(Vec3(x, 0, back), Vec3(x + u.wide, 0, back - (float)s * (u.deep + .5f)));
                    if (!plan.clear(r, 0, 60, Plan::Old | Plan::Own, .3f) || plan.ceiling(r) < u.room) continue;
                    best = &u;
                }
                if (!best) { x += 1.5f; continue; }
                const Frame f = Frame::facing(Vec3(x + .5f * best->wide, 0, back), Vec3(0, 0, -(float)s));
                Kit k(((best->tall ? sheets.tall : sheets.large)).at(f.at(0, 0, .5f * best->deep)), out, f);
                best->make(k, rng, .5f * best->wide, best->deep);
                ++best->made;
                plan.add(Rect::of(Vec3(x, 0, back), Vec3(x + best->wide, 0, back - (float)s * (best->deep + .5f))), 0, 60, Plan::Own);
                x += best->wide + pick(rng, 12.0f, 26.0f);
            }
        }
        // Under the deck itself: whoever found a gap between two columns.
        for (float x = b.x0 + 8.0f; x < b.x1 - 8.0f; x += 2.9f)
            for (float z : { ny::kCrossZ - 5.2f, ny::kCrossZ + 5.2f }) {
                if (rnd(rng) < .93f) continue;
                const Rect r{ x - 1.25f, z - 3.0f, x + 1.25f, z + 3.0f };
                if (!plan.clear(r, 0, 4, Plan::Old | Plan::Own, .3f) || plan.ceiling(r) < 4.2f) continue;
                const Frame f = Frame::facing(Vec3(x, 0, z), Vec3(0, 0, rnd(rng) < .5f ? 1.0f : -1.0f));
                park(Kit(sheets.large.at(f.o), out, f), rng, anyCar(rng));
                plan.add(r, 0, 2.5f, Plan::Own);
            }
    }
}

} // namespace nystreet
} // namespace pm
