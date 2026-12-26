// The park's buildings and its water: pond and bridge, boathouse, carousel house,
// bandstand, conservatory, folly.
#include "NyParkPlan.h"

namespace pm {
namespace nypark {
namespace {
// An upright regular polygon's corner.
Vec3 corner(const Vec3& c, float r, int i, int n, float y = 0) { return c + heading(TWO_PI * ((float)i + .5f) / (float)n) * r + kUp * y; }

// A ring of roof between two polygons, seen from both sides.
void skirt(SimpleMeshData& m, const Vec3& c, float r0, float y0, float r1, float y1, int n, const Vec3& col, const Vec3& under) {
    for (int i = 0; i < n; ++i) {
        const Vec3 a = corner(c, r0, i, n, y0), b = corner(c, r0, i + 1, n, y0), e = corner(c, r1, i + 1, n, y1), f = corner(c, r1, i, n, y1);
        const Vec3 out = (a + b - c * 2.0f) * .1f + kUp * (y0 > y1 ? -4.0f : 4.0f), sink = kUp * -.05f;
        if (r1 < .01f) { tri(m, kUp, a, b, c + kUp * y1, col); tri(m, -kUp, a + sink, b + sink, c + kUp * y1 + sink, under); }
        else { facing(m, out, a, b, e, f, col); facing(m, -out, a + sink, b + sink, e + sink, f + sink, under); }
    }
}

// The bow bridge: twelve treads up, a level crown, twelve down.
void bowBridge(Lawn& l) {
    const Vec3 c = kPond;
    const float half = 13.0f, crown = 2.4f, flat = 3.0f, wide = 1.9f;
    const int n = 12;
    const Vec3 cream(.60f, .58f, .50f), plank(.40f, .30f, .20f);
    SimpleMeshData& m = l.of(c, NySkin::Metal);
    SimpleMeshData& w = l.of(c, NySkin::Wood);
    auto top = [&](float z) {                                          // the treads' height at z from the middle
        const float a = std::fabs(z);
        if (a <= flat) return crown;
        return crown * (float)std::max(0, n - (int)std::floor((a - flat) / (half - flat) * (float)n) - 1) / (float)n;
    };
    const float going = (half - flat) / (float)n;
    for (float s : { -1.0f, 1.0f })
        for (int i = 0; i < n; ++i) {
            const float a = flat + going * (float)i, y = crown * (float)(n - 1 - i) / (float)n;
            if (y < .01f) continue;
            const Vec3 t = c + Vec3(0, y, s * (a + .5f * going));
            for (int k = 0; k < 3; ++k) {
                const float p = a + going * (float)k / 3 + .01f, q = a + going * (float)(k + 1) / 3 - .01f;
                facing(w, kUp, c + Vec3(-wide, y, s * p), c + Vec3(wide, y, s * p), c + Vec3(wide, y, s * q), c + Vec3(-wide, y, s * q), plank * pick(l.rng, .85f, 1.12f));
            }
            facing(w, Vec3(0, 0, s), c + Vec3(-wide, y - .2f, s * (a + going)), c + Vec3(wide, y - .2f, s * (a + going)), c + Vec3(wide, y, s * (a + going)), c + Vec3(-wide, y, s * (a + going)), plank * .6f);
            const float low = y > 1.0f ? y - .35f : 0.0f;
            l.d.solid(Vec3(t.x, .5f * (y + low), t.z), Vec3(wide + .2f, .5f * (y - low), .5f * going + .02f), Surface::Wood);   // lapped, so no foot finds a seam
        }
    for (int k = 0; k < 20; ++k) {
        const float a = -flat + 2 * flat * (float)k / 20 + .01f, b = a + 2 * flat / 20 - .02f;
        facing(w, kUp, c + Vec3(-wide, crown, a), c + Vec3(wide, crown, a), c + Vec3(wide, crown, b), c + Vec3(-wide, crown, b), plank * pick(l.rng, .85f, 1.12f));
    }
    l.d.solid(c + kUp * (crown - .18f), Vec3(wide + .2f, .18f, flat), Surface::Wood);
    // Its sides: the bow, the arch under it, and rings in the space between, larger to the ends.
    auto bow = [&](float z) { const float t = std::fabs(z) / half; return crown * (1 - t * t * (1.6f - .6f * t)) + .06f; };
    auto arch = [&](float z) { return (crown - .55f) * (1 - sq(z / (half - 1.6f))) - .05f; };
    const int seg = 26;
    for (float s : { -1.0f, 1.0f }) {
        const float x = c.x + s * (wide + .10f);
        for (int i = 0; i < seg; ++i) {
            const float a = -half + 2 * half * (float)i / seg, b = -half + 2 * half * (float)(i + 1) / seg;
            block(m, Vec3(x, .5f * (bow(a) + bow(b)) - .10f, c.z + .5f * (a + b)), Vec3(.07f, 0, 0), kUp * .13f, Vec3(0, .5f * (bow(b) - bow(a)), .5f * (b - a)), cream);
            const float e = std::max(-half + 1.6f, a), f = std::min(half - 1.6f, b);
            if (f > e) block(m, Vec3(x, .5f * (arch(e) + arch(f)), c.z + .5f * (e + f)), Vec3(.09f, 0, 0), kUp * .10f, Vec3(0, .5f * (arch(f) - arch(e)), .5f * (f - e)), cream * .92f);
            const float z = .5f * (a + b), gap = bow(z) - .23f - arch(z) - .10f, r = .5f * std::min(gap, b - a);
            if (std::fabs(z) < half - 2.2f && r > .06f)
                for (int k = 0; k < 10; ++k) {
                    auto p = [&](int j) { const float t = TWO_PI * (float)j / 10; return Vec3(x, arch(z) + .10f + .5f * gap + r * std::cos(t), c.z + z + r * std::sin(t)); };
                    beam(m, p(k), p(k + 1), .028f, cream);
                }
        }
        // The balustrade: a rail that follows the bow, crossed hoops under it, posts with balls.
        const int posts = 13;
        for (int i = 0; i < posts; ++i) {
            const float a = -half + .3f + (2 * half - .6f) * (float)i / (posts - 1);
            const Vec3 p(x, bow(a), c.z + a);
            box(m, p + kUp * .5f, Vec3(.06f, .56f, .06f), cream);
            ball(m, p + kUp * 1.14f, Vec3(.10f, .10f, .10f), cream, 5, 8);
            if (i + 1 == posts) break;
            const float b = -half + .3f + (2 * half - .6f) * (float)(i + 1) / (posts - 1);
            const Vec3 q(x, bow(b), c.z + b);
            for (float y : { .16f, .94f }) beam(m, p + kUp * y, q + kUp * y, y > .5f ? .05f : .035f, cream);
            for (int h = 0; h < 4; ++h) {
                const Vec3 o = lerp(p, q, ((float)h + .5f) / 4) + kUp * .55f, along = (q - p) * (.5f / 4 * 1.35f);
                for (int k = 0; k < 10; ++k) {
                    const float t = TWO_PI * (float)k / 10, u = TWO_PI * (float)(k + 1) / 10;
                    beam(m, o + along * std::sin(t) + kUp * (.36f * std::cos(t)), o + along * std::sin(u) + kUp * (.36f * std::cos(u)), .018f, cream);
                }
            }
        }
        for (int i = 0; i < 6; ++i) {                                 // to lean on, in steps
            const float a = -half + 2 * half * (float)i / 6, b = -half + 2 * half * (float)(i + 1) / 6, y0 = std::min(top(a + .1f), top(b - .1f)), y1 = std::max(bow(a), std::max(bow(b), bow(.5f * (a + b)))) + 1.0f;
            l.d.solid(Vec3(x + s * .05f, .5f * (y0 + y1), c.z + .5f * (a + b)), Vec3(.09f, .5f * (y1 - y0), .5f * (b - a)), Surface::Metal);
        }
        // Stone at each end, an urn of flowers on it.
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 q(c.x + s * (wide + .55f), 0, c.z + e * (half - .5f));
            box(l.of(c, NySkin::Stone), q + kUp * .6f, Vec3(.40f, .6f, .8f), kStone);
            box(l.of(c, NySkin::Stone), q + kUp * 1.24f, Vec3(.44f, .06f, .87f), kStone * 1.1f);
            lathe(m, q + kUp * 1.3f, { { .20f, 0 }, { .10f, .10f }, { .12f, .22f }, { .34f, .55f }, { .38f, .62f }, { 0, .58f } }, kBronze, 14);
            ball(l.of(c, NySkin::Grass), q + kUp * 2.0f, Vec3(.40f, .26f, .40f), kLeaf, 4, 9);
            l.d.solid(q + kUp * .65f, Vec3(.42f, .65f, .82f));
        }
    }
}
}

void buildPond(Lawn& l) {
    const Vec3 c = kPond;
    const int n = 64;
    std::vector<float> r((size_t)n);
    for (int i = 0; i < n; ++i) {
        const Vec3 d = heading(TWO_PI * (float)i / n);
        r[(size_t)i] = 1.0f / std::sqrt(sq(d.x / kPondX) + sq(d.z / kPondZ));
        // Drawn in at the waist, where the bridge crosses, and never quite regular.
        r[(size_t)i] *= (1 - .36f * std::exp(-sq(std::asin(clampf(d.x, -1, 1)) / .42f))) * (1 + .045f * std::sin(3 * TWO_PI * (float)i / n + 1));
        // A tree at the edge keeps its roots: the bank goes round in front of it.
        while (r[(size_t)i] > 6 && l.toTree(c + d * r[(size_t)i]) < 2.2f) r[(size_t)i] -= .4f;
    }
    for (int pass = 0; pass < 5; ++pass) {
        std::vector<float> q = r;
        for (int i = 0; i < n; ++i) r[(size_t)i] = std::min(q[(size_t)i], .25f * q[(size_t)((i + n - 1) % n)] + .5f * q[(size_t)i] + .25f * q[(size_t)((i + 1) % n)]);
    }
    l.shore.clear();
    for (int i = 0; i < n; ++i) l.shore.push_back(c + heading(TWO_PI * (float)i / n) * r[(size_t)i]);
    SimpleMeshData& st = l.of(c, NySkin::Stone);
    SimpleMeshData& w = l.of(c, NySkin::Metal);
    SimpleMeshData& g = l.of(c, NySkin::Pavement);
    const Vec3 deep(.022f, .040f, .036f), shallow(.045f, .070f, .055f);
    for (int i = 0; i < n; ++i) {
        const Vec3 p = l.shore[(size_t)i], q = l.shore[(size_t)((i + 1) % n)];
        const Vec3 a = heading(TWO_PI * (float)i / n), b = heading(TWO_PI * (float)(i + 1) / n);
        // Water in three rings, darker to the middle.
        const float ring[4] = { 1, .86f, .5f, 0 };
        for (int k = 0; k < 3; ++k) {
            const Vec3 y = kUp * kPondY, p0 = lerp(c, p, ring[k]) + y, q0 = lerp(c, q, ring[k]) + y, p1 = lerp(c, p, ring[k + 1]) + y, q1 = lerp(c, q, ring[k + 1]) + y;
            if (k == 2) tri(w, kUp, p0, q0, c + y, deep);
            else facing(w, kUp, p0, q0, q1, p1, k ? deep * 1.2f : shallow);
        }
        // The kerb, a stone to each length, and gravel outside it.
        const Vec3 col = kStone * pick(l.rng, .72f, 1.05f);
        const float y = .24f, t = .42f;
        facing(st, kUp, p + kUp * y, q + kUp * y, q + b * t + kUp * y, p + a * t + kUp * y, col);
        facing(st, -(a + b), p, q, q + kUp * y, p + kUp * y, col * .8f);
        facing(st, a + b, p + a * t, q + b * t, q + b * t + kUp * y, p + a * t + kUp * y, col * .9f);
        facing(g, kUp, p + a * t + kUp * .034f, q + b * t + kUp * .034f, q + b * 1.5f + kUp * .034f, p + a * 1.5f + kUp * .034f, kGravel);
    }
    // Reeds, lilies and a few boulders along the bank.
    for (int i = 0; i < n; i += 1) {
        const Vec3 d = heading(TWO_PI * (float)i / n), p = l.shore[(size_t)i];
        if (std::fabs(p.x - c.x) < 4.5f || (p.x > c.x && std::fabs(p.z - kBoathouse.z) < 6)) continue;
        if (i % 9 < 3)
            for (int k = 0; k < 9; ++k) {
                const Vec3 o = p - d * pick(l.rng, .25f, 1.4f) + cross(kUp, d) * pick(l.rng, -.9f, .9f), lean(pick(l.rng, -.18f, .18f), pick(l.rng, .8f, 1.5f), pick(l.rng, -.18f, .18f));
                const Vec3 side = heading(pick(l.rng, 0, 6)) * .022f, up = kUp * kPondY;
                for (float s : { -1.0f, 1.0f }) tri(l.small(o, NySkin::Grass), cross(side, kUp) * s, o + up - side, o + up + side, o + up + lean, kLeaf * pick(l.rng, .7f, 1.1f));
                if (k % 4 == 0) rod(l.small(o, NySkin::Wood), o + up + lean * .86f, o + up + lean * 1.06f, .025f, .025f, Vec3(.20f, .11f, .06f), 5);
            }
        else if (i % 9 == 5)
            for (int k = 0; k < 6; ++k) {
                const Vec3 o = p - d * pick(l.rng, 1.2f, 3.2f) + cross(kUp, d) * pick(l.rng, -1.2f, 1.2f);
                const float s = pick(l.rng, .16f, .30f), y = kPondY + .012f + .004f * (float)k;
                for (int e = 0; e < 7; ++e) tri(l.small(o, NySkin::Grass), kUp, o + kUp * y, o + heading(.8f * (float)e) * s + kUp * y, o + heading(.8f * (float)(e + 1)) * s + kUp * y, kLeaf * .8f);
                if (k % 3 == 0) ball(l.small(o, NySkin::Plaster), o + kUp * (y + .06f), Vec3(.08f, .06f, .08f), Vec3(.68f, .42f, .50f), 3, 7);
            }
        else if (i % 9 == 7) crag(l.of(p, NySkin::Stone), p + d * .5f, Vec3(pick(l.rng, .5f, .9f), pick(l.rng, .35f, .65f), pick(l.rng, .5f, .9f)), 77u + (uint32_t)i, kSchist, 8);
    }
    bowBridge(l);
}

void buildBoathouse(Lawn& l) {
    const Vec3 c = kBoathouse;
    const float hx = 6.2f, hz = 4.4f, high = 3.6f;
    const Vec3 brick(.42f, .20f, .14f), trim(.60f, .57f, .47f);
    NyPart& p = l.big.at(c);
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& m = p.of(NySkin::Metal);
    l.paving(Vec3(c.x - 1.0f, 0, c.z), hx + 1.6f, hz + 1.0f, Vec3(.50f, .47f, .40f));
    // Arches toward the water, a door to the path behind.
    wall(l.d, p.of(NySkin::Brick), c + Vec3(-hx, 0, -hz), Vec3(0, 0, 1), 2 * hz, high, .36f, { { .8f, 2.8f, 0, 2.7f }, { 3.4f, 5.4f, 0, 2.7f }, { 6.0f, 8.0f, 0, 2.7f } }, brick, Surface::Stone);
    wall(l.d, p.of(NySkin::Brick), c + Vec3(hx, 0, -hz), Vec3(0, 0, 1), 2 * hz, high, .36f, { { 1.0f, 2.4f, 1.0f, 2.6f }, { 3.5f, 5.3f, 0, 2.6f }, { 6.4f, 7.8f, 1.0f, 2.6f } }, brick, Surface::Stone);
    for (float s : { -1.0f, 1.0f }) wall(l.d, p.of(NySkin::Brick), c + Vec3(-hx + .18f, 0, s * hz), Vec3(1, 0, 0), 2 * hx - .36f, high, .36f, { { 1.6f, 3.4f, 1.0f, 2.6f }, { 5.1f, 6.9f, 1.0f, 2.6f }, { 8.6f, 10.4f, 1.0f, 2.6f } }, brick, Surface::Stone);
    for (float z : { 1.8f, 4.4f, 7.0f }) {                            // voussoirs over the arches
        const Vec3 o = c + Vec3(-hx - .20f, 2.7f, -hz + z);
        for (int i = 0; i < 7; ++i) {
            const float t = -1.2f + .4f * (float)i;
            const Vec3 e(0, std::cos(t), std::sin(t)), f(0, -std::sin(t), std::cos(t));
            block(p.of(NySkin::Stone), o + Vec3(0, -.45f, 0) + e * 1.0f, Vec3(.05f, 0, 0), e * .20f, f * .19f, trim * (i == 3 ? 1.15f : 1.0f));
        }
    }
    for (float x : { -hx, hx }) for (float s : { -hz, hz }) box(p.of(NySkin::Stone), c + Vec3(x, .5f * high, s), Vec3(.26f, .5f * high, .26f), trim);
    // Hipped roof with deep eaves on brackets, a cupola with a clock-weathervane.
    const float ex = hx + 1.1f, ez = hz + 1.1f, y0 = high - .1f, y1 = high + 2.6f, rx = 2.6f;
    const Vec3 slate(.17f, .19f, .20f);
    for (float dy : { 0.0f, -.07f }) {
        const Vec3 q = c + kUp * dy;
        const float k = dy < 0 ? -1.0f : 1.0f;
        const Vec3 col = dy < 0 ? trim * .8f : slate;
        for (float s : { -1.0f, 1.0f }) {
            facing(w, Vec3(0, 1, s) * k, q + Vec3(-ex, y0, s * ez), q + Vec3(ex, y0, s * ez), q + Vec3(rx, y1, 0), q + Vec3(-rx, y1, 0), col);
            tri(w, Vec3(s, 1, 0) * k, q + Vec3(s * ex, y0, -ez), q + Vec3(s * ex, y0, ez), q + Vec3(s * rx, y1, 0), col);
        }
    }
    l.d.solid(c + kUp * (high + .8f), Vec3(hx, .8f, hz), Surface::Wood);
    for (float s : { -1.0f, 1.0f }) for (float x = -hx; x <= hx + .1f; x += 2 * hx / 6) beam(w, c + Vec3(x, high - 1.0f, s * (hz + .2f)), c + Vec3(x, high - .1f, s * (hz + .95f)), .05f, trim);
    box(w, c + kUp * (y1 + .5f), Vec3(.75f, .7f, .75f), trim);
    skirt(m, c, 1.35f, y1 + 1.2f, 0, y1 + 2.3f, 4, kCopper, trim);
    rod(m, c + kUp * (y1 + 2.2f), c + kUp * (y1 + 3.3f), .03f, .02f, kIron, 6);
    beam(m, c + Vec3(-.4f, y1 + 3.0f, 0), c + Vec3(.4f, y1 + 3.0f, 0), .02f, kGilt);
    text(m, c + Vec3(-hx - 1.05f, high + .22f, 0), Vec3(-1, 0, 0), .5f, "BOATS FOR HIRE", kGilt, .03f);
    text(m, c + Vec3(hx + 1.05f, high + .22f, 0), Vec3(1, 0, 0), .5f, "THE BOATHOUSE", kGilt, .03f);
    // Inside: a counter, oars on the wall, tables on the terrace.
    box(w, c + Vec3(2.6f, .55f, -1.8f), Vec3(1.8f, .55f, .35f), kOak);
    box(w, c + Vec3(2.6f, 1.12f, -1.8f), Vec3(1.95f, .03f, .45f), kOak * 1.3f);
    l.d.solid(c + Vec3(2.6f, .57f, -1.8f), Vec3(1.9f, .57f, .42f), Surface::Wood);
    for (int i = 0; i < 7; ++i) {
        const Vec3 o = c + Vec3(-2.2f + .45f * (float)i, .1f, hz - .30f);
        rod(w, o, o + kUp * 2.2f, .02f, .02f, kOak * 1.4f, 5);
        box(w, o + kUp * 2.5f, Vec3(.07f, .35f, .015f), kOak * 1.4f);
    }
    {
        const Vec3 o = c + Vec3(0, 2.9f, 0);
        lathe(p.glow, o, { { .05f, 0 }, { .2f, .1f }, { .2f, .3f }, { .05f, .4f } }, Vec3(.85f, .68f, .42f), 10);
        beam(m, o + kUp * .4f, o + kUp * 2.0f, .015f, kIron);
        l.d.lamps.push_back({ o, Vec3(1, .80f, .52f), 200, 12, 78, 22 });
    }
    // The landing stage: over the kerb and out on the water, boats nosed up to it.
    const Vec3 s(c.x - 11.4f, 0, c.z);
    box(w, s + kUp * .30f, Vec3(3.4f, .06f, 1.2f), kOak * .9f);
    l.d.solid(s + kUp * .18f, Vec3(3.4f, .18f, 1.2f), Surface::Wood);
    box(w, s + Vec3(3.7f, .10f, 0), Vec3(.3f, .10f, 1.2f), kOak);
    l.d.solid(s + Vec3(3.7f, .10f, 0), Vec3(.3f, .10f, 1.2f), Surface::Wood);
    for (float x : { -3.2f, -1.0f, 1.2f }) for (float z : { -1.3f, 1.3f }) {
        rod(w, s + Vec3(x, 0, z), s + Vec3(x, .95f, z), .08f, .08f, kOak * .6f, 7);
        ball(w, s + Vec3(x, .97f, z), Vec3(.10f, .08f, .10f), kWhite, 4, 7);
    }
    for (float z : { -5.2f, 5.2f }) bench(l.d, l.fine.at(c), c + Vec3(hx + 1.0f, 0, z * .62f), HALF_PI, kOak, kIron);
}

void buildCarousel(Lawn& l) {
    // What stands still: the round floor, a step, the railing and the ticket box.
    const Vec3 c = kCarousel;
    const float R = kCarouselR;
    NyPart& p = l.big.at(c);
    l.disc(c, 11.6f, Vec3(.50f, .44f, .36f));
    lathe(p.of(NySkin::Stone), c, { { R + .75f, 0 }, { R + .75f, .19f }, { R + .1f, .19f } }, kStone, 40);
    lathe(p.of(NySkin::Wood), c, { { R + .1f, .19f }, { R + .1f, kCarouselY - .06f }, { 0, kCarouselY - .06f } }, Vec3(.30f, .08f, .06f), 40);
    // Round it is not, for a body: an octagon out of three boxes, twice.
    for (int k = 0; k < 2; ++k) {
        const float r = k ? R : R + .7f, top = k ? kCarouselY : .19f;
        for (const Vec3& h : { Vec3(r * .38f, 0, r * .98f), Vec3(r * .72f, 0, r * .72f), Vec3(r * .98f, 0, r * .38f) }) l.d.solid(c + kUp * (.5f * top), Vec3(h.x, .5f * top, h.z), Surface::Wood);
    }
    l.d.solid(c + kUp * 2.2f, Vec3(1.7f, 1.8f, 1.7f), Surface::Wood);
    const int n = 24;
    for (int i = 0; i < n; ++i) {
        if (i == 5 || i == 6) continue;                               // the gate, to the east
        const Vec3 a = c + heading(TWO_PI * (float)i / n) * 9.4f, b = c + heading(TWO_PI * (float)(i + 1) / n) * 9.4f;
        railing(l.small(a, NySkin::Ironwork), a, b, 1.05f, .42f, kIron, 2, .016f);
        ball(l.small(a, NySkin::GoldLeaf), a + kUp * 1.14f, Vec3(.07f, .08f, .07f), kGilt, 4, 7);
        const Vec3 m = (a + b) * .5f;
        l.d.solid(m + kUp * .55f, Vec3(.5f * std::fabs(b.x - a.x) + .06f, .55f, .5f * std::fabs(b.z - a.z) + .06f), Surface::Metal);
    }
    const Vec3 t = c + Vec3(10.4f, 0, -3.4f);
    SimpleMeshData& w = l.small(t, NySkin::Wood);
    lathe(w, t, { { .85f, 0 }, { .85f, 1.05f }, { .95f, 1.08f }, { .95f, 1.14f }, { .5f, 1.14f } }, Vec3(.36f, .08f, .06f), 8);
    for (int i = 0; i < 8; ++i) beam(w, corner(t, .82f, i, 8, 1.1f), corner(t, .82f, i, 8, 2.25f), .04f, kWhite);
    skirt(l.small(t, NySkin::Enamel), t, 1.2f, 2.25f, 0, 3.1f, 8, Vec3(.36f, .08f, .06f), kWhite);
    ball(l.small(t, NySkin::GoldLeaf), t + kUp * 3.15f, Vec3(.11f, .14f, .11f), kGilt, 5, 8);
    text(l.small(t, NySkin::GoldLeaf), t + Vec3(.97f, .55f, 0), Vec3(1, 0, 0), .20f, "RIDES", kGilt);
    l.d.solid(t + kUp * 1.3f, Vec3(.8f, 1.3f, .8f), Surface::Wood);
    l.d.lamps.push_back({ c + kUp * 4.0f, Vec3(1, .76f, .46f), 380, 18, 80, 22 });
    for (float z : { -5.6f, 5.6f }) bench(l.d, l.fine.at(c), c + Vec3(11.2f, 0, z * 1.15f), -HALF_PI, kOak, kIron);
}

void buildBandstand(Lawn& l) {
    const Vec3 c = kBandstand;
    const float r = 4.6f, deck = .95f;
    const Vec3 cream(.62f, .59f, .48f), roof(.20f, .33f, .30f);
    NyPart& p = l.big.at(c);
    SimpleMeshData& m = p.of(NySkin::Metal);
    SimpleMeshData& st = p.of(NySkin::Stone);
    l.disc(c, 9.6f, Vec3(.50f, .45f, .37f));
    for (int i = 0; i < 8; ++i) {
        const Vec3 a = corner(c, r, i, 8), b = corner(c, r, i + 1, 8), out = heading(TWO_PI * (float)(i + 1) / 8);
        facing(st, out, a, b, b + kUp * deck, a + kUp * deck, kStone);
        facing(st, out, a + out * .06f + kUp * (deck - .14f), b + out * .06f + kUp * (deck - .14f), b + out * .06f + kUp * (deck + .001f), a + out * .06f + kUp * (deck + .001f), kStone * 1.15f);
        tri(p.of(NySkin::Wood), kUp, a + kUp * deck, b + kUp * deck, c + kUp * deck, kOak * (i & 1 ? 1.0f : .88f));
        // Slender twin columns, a bracketed frieze, rails on every side but the south.
        const Vec3 q = corner(c, r - .25f, i, 8), e = corner(c, r - .25f, i + 1, 8);
        lathe(m, q, { { .16f, deck }, { .16f, deck + .3f }, { .08f, deck + .4f }, { .07f, deck + 3.0f }, { .17f, deck + 3.2f }, { .17f, deck + 3.3f } }, cream, 10);
        l.d.solid(q + kUp * (deck + 1.6f), Vec3(.12f, 1.6f, .12f), Surface::Metal);
        beam(m, q + kUp * (deck + 3.35f), e + kUp * (deck + 3.35f), .11f, cream);
        const Vec3 u = normalize(e - q);
        for (float s : { 0.0f, 1.0f }) {
            const Vec3 o = s > 0 ? e : q, v = s > 0 ? -u : u;
            Vec3 last = o + kUp * (deck + 2.35f);
            for (int k = 1; k <= 5; ++k) { const float t = HALF_PI * (float)k / 5; const Vec3 now = o + v * (.95f * (1 - std::cos(t))) + kUp * (deck + 2.35f + .95f * std::sin(t)); beam(m, last, now, .025f, cream); last = now; }
        }
        const Vec3 mid = (q + e) * .5f;
        if (dot(out, Vec3(0, 0, -1)) < .9f) {
            railing(m, q + kUp * deck, e + kUp * deck, .95f, .24f, cream, 1, .018f);
            l.d.solid(mid + kUp * (deck + .5f), Vec3(.5f * std::fabs(e.x - q.x) + .05f, .5f, .5f * std::fabs(e.z - q.z) + .05f), Surface::Metal);
        }
    }
    for (const Vec3& h : { Vec3(r * .38f, 0, r * .92f), Vec3(r * .70f, 0, r * .70f), Vec3(r * .92f, 0, r * .38f) }) l.d.solid(c + kUp * (.5f * deck), Vec3(h.x, .5f * deck, h.z), Surface::Wood);
    stairs(l.d, st, c + Vec3(0, 0, -r * .92f - 1.6f), Vec3(0, 0, 1), 2.6f, deck, 1.62f, 5, kStone * 1.05f, 0);
    // An ogee roof: three pitches, a finial, bulbs under the eave.
    skirt(m, c, r + .9f, deck + 3.4f, r - 1.0f, deck + 4.2f, 8, roof, cream);
    skirt(m, c, r - 1.0f, deck + 4.2f, 1.5f, deck + 5.4f, 8, roof * 1.1f, cream);
    skirt(m, c, 1.5f, deck + 5.4f, .3f, deck + 7.1f, 8, roof, cream);
    lathe(m, c + kUp * (deck + 7.0f), { { .3f, 0 }, { .12f, .3f }, { .24f, .6f }, { .05f, .95f }, { .03f, 1.8f }, { 0, 1.8f } }, kGilt, 10);
    for (int i = 0; i < 8; ++i) for (int k = 0; k < 5; ++k) {
        const Vec3 b = lerp(corner(c, r + .75f, i, 8, deck + 3.36f), corner(c, r + .75f, i + 1, 8, deck + 3.36f), ((float)k + .5f) / 5);
        lathe(p.glow, b, { { 0, -.12f }, { .05f, -.07f }, { .03f, 0 } }, Vec3(.85f, .68f, .42f), 5);
    }
    l.d.lamps.push_back({ c + kUp * (deck + 3.3f), Vec3(1, .80f, .52f), 320, 16, 80, 22 });
    // Music stands and chairs left out, benches facing the stage.
    for (int i = -2; i <= 2; ++i) {
        const Vec3 o = c + heading(.5f * (float)i) * 2.4f + kUp * deck, q = c + heading(.5f * (float)i) * 1.7f + kUp * deck;
        rod(l.small(c, NySkin::Ironwork), q, q + kUp * 1.0f, .015f, .015f, kIron, 5);
        block(l.small(c, NySkin::Ironwork), q + kUp * 1.12f, cross(kUp, heading(.5f * (float)i)) * .24f, Vec3(0, .15f, 0) + heading(.5f * (float)i) * -.06f, heading(.5f * (float)i) * .01f, kIron);
        box(l.small(c, NySkin::Wood), o + kUp * .45f, Vec3(.2f, .02f, .2f), kOak);
        box(l.small(c, NySkin::Wood), o + heading(.5f * (float)i) * .2f + kUp * .72f, Vec3(.2f, .16f, .02f), kOak);
        for (float x : { -.17f, .17f }) for (float z : { -.17f, .17f }) beam(l.small(c, NySkin::Ironwork), o + Vec3(x, 0, z), o + Vec3(x, .44f, z), .012f, kIron);
    }
    for (int row = 0; row < 2; ++row) for (float a : { -.62f, .62f })
        bench(l.d, l.fine.at(c), c + Vec3((row ? 4.2f : 3.2f) * (a < 0 ? -1.0f : 1.0f), 0, -7.1f - 1.3f * (float)row), 0, kOak, kIron);
}

void buildGlasshouse(Lawn& l) {
    // Iron and glass. Glass by day is mostly what is behind it, and there is no such
    // material here: so the walls are their bars, close together, and only the roof has panes.
    const Vec3 c = kGlasshouse;
    const float hx = 12.0f, hz = 5.0f, eave = 3.4f, dome = 5.6f;
    const Vec3 white(.66f, .68f, .65f), pane(.20f, .30f, .30f);
    NyPart& p = l.big.at(c);
    SimpleMeshData& m = p.of(NySkin::Metal);
    SimpleMeshData& st = p.of(NySkin::Stone);
    l.paving(c, hx + 1.4f, hz + 2.0f, Vec3(.50f, .47f, .40f));
    const float door = 1.3f;
    auto side = [&](const Vec3& a, const Vec3& r, float len, bool gate) {
        const Vec3 out = cross(kUp, r);
        // A dwarf wall, bars from it to the eave, two rails; a door in the middle of the long sides.
        const int n = (int)std::lround(len / .75f);
        const float mid = .5f * len;
        auto piece = [&](float u0, float u1) {
            const Vec3 o = a + r * (.5f * (u0 + u1));
            block(st, o + kUp * .35f, r * (.5f * (u1 - u0)), kUp * .35f, out * .16f, kStone);
            l.d.solid(o + kUp * (.5f * eave), Vec3(std::fabs(r.x) * .5f * (u1 - u0) + std::fabs(out.x) * .16f, .5f * eave, std::fabs(r.z) * .5f * (u1 - u0) + std::fabs(out.z) * .16f), Surface::Glass);
        };
        if (gate) { piece(0, mid - door); piece(mid + door, len); } else piece(0, len);
        for (int i = 0; i <= n; ++i) {
            const float u = len * (float)i / (float)n;
            const bool gap = gate && std::fabs(u - mid) < door - .05f;
            beam(m, a + r * u + kUp * (gap ? 2.6f : .7f), a + r * u + kUp * eave, i % 4 == 0 ? .05f : .022f, white);
        }
        for (float y : { 1.7f, 2.6f }) {
            if (gate && y < 2.5f) { beam(m, a + kUp * y, a + r * (mid - door) + kUp * y, .02f, white); beam(m, a + r * (mid + door) + kUp * y, a + r * len + kUp * y, .02f, white); }
            else beam(m, a + kUp * y, a + r * len + kUp * y, .025f, white);
        }
        beam(m, a + kUp * eave, a + r * len + kUp * eave, .09f, white);
        if (gate) for (float s : { -1.0f, 1.0f }) {
            box(m, a + r * (mid + s * door) + kUp * 1.3f, Vec3(.07f, 1.3f, .07f), white);
            // The leaf, folded back against the wall outside.
            const Vec3 h = a + r * (mid + s * (door + .65f)) + out * .24f;
            for (float u : { -.6f, 0.0f, .6f }) beam(m, h + r * u + kUp * .1f, h + r * u + kUp * 2.5f, .025f, white);
            for (float y : { .1f, .8f, 2.5f }) beam(m, h - r * .6f + kUp * y, h + r * .6f + kUp * y, .03f, white);
        }
    };
    side(c + Vec3(-hx, 0, -hz), Vec3(1, 0, 0), 2 * hx, true);
    side(c + Vec3(hx, 0, hz), Vec3(-1, 0, 0), 2 * hx, true);
    side(c + Vec3(-hx, 0, hz), Vec3(0, 0, -1), 2 * hz, false);
    side(c + Vec3(hx, 0, -hz), Vec3(0, 0, 1), 2 * hz, false);
    // Curved vaults over the wings, panes between the ribs, a drum and dome over the middle.
    auto arc = [&](float t) { const float a = PI * t; return Vec3(0, eave + 2.7f * std::sin(a), -hz * std::cos(a)); };
    for (float s : { -1.0f, 1.0f })
        for (int i = 0; i < 8; ++i) {
            const float x0 = s * lerpf(dome - .6f, hx, (float)i / 8), x1 = s * lerpf(dome - .6f, hx, (float)(i + 1) / 8);
            for (int k = 0; k < 10; ++k) {
                const Vec3 a = c + arc((float)k / 10), b = c + arc((float)(k + 1) / 10), out = normalize((a + b) * .5f - c - kUp * (eave - .8f));
                const Vec3 X0(x0, 0, 0), X1(x1, 0, 0);
                facing(m, out, a + X0, a + X1, b + X1, b + X0, pane);
                facing(m, -out, a + X0 - out * .02f, a + X1 - out * .02f, b + X1 - out * .02f, b + X0 - out * .02f, pane * 1.8f);
                beam(m, a + X1, b + X1, .035f, white);
                if (i == 0) beam(m, a + X0, b + X0, .06f, white);
                if (k % 2 == 0) beam(m, a + X0, a + X1, .022f, white);
            }
            if (i == 7) for (int k = 1; k < 10; ++k) { const Vec3 a = c + arc((float)k / 10) + Vec3(x1, 0, 0); beam(m, Vec3(a.x, eave, a.z), a, .022f, white); }
        }
    const int n = 16;
    for (int i = 0; i < n; ++i) {
        const Vec3 a = corner(c, dome, i, n), b = corner(c, dome, i + 1, n);
        beam(m, a + kUp * (eave + 2.3f), a + kUp * (eave + 4.0f), .05f, white);
        for (float y : { 2.3f, 3.2f, 4.0f }) beam(m, a + kUp * (eave + y), b + kUp * (eave + y), .05f, white);
        for (int k = 0; k < 7; ++k) {
            const float t0 = HALF_PI * (float)k / 7, t1 = HALF_PI * (float)(k + 1) / 7;
            const float r0 = dome * std::cos(t0), r1 = std::max(.5f, dome * std::cos(t1)), y0 = eave + 4.0f + 4.4f * std::sin(t0), y1 = eave + 4.0f + 4.4f * std::sin(t1);
            const Vec3 q0 = corner(c, r0, i, n, y0), q1 = corner(c, r0, i + 1, n, y0), q2 = corner(c, r1, i + 1, n, y1), q3 = corner(c, r1, i, n, y1);
            const Vec3 out = normalize((q0 + q1 + q2 + q3) * .25f - c - kUp * (eave + 3));
            facing(m, out, q0, q1, q2, q3, pane);
            facing(m, -out, q0 - out * .02f, q1 - out * .02f, q2 - out * .02f, q3 - out * .02f, pane * 1.8f);
            beam(m, q0, q3, .035f, white);
            if (k % 2 == 0) beam(m, q0, q1, .025f, white);
        }
    }
    lathe(m, c + kUp * (eave + 8.3f), { { .6f, 0 }, { .6f, .9f }, { .75f, 1.0f }, { .2f, 1.6f }, { .04f, 2.0f }, { .03f, 3.0f }, { 0, 3.0f } }, white, 12);
    for (float x : { -3.6f, 3.6f }) for (float z : { -3.6f, 3.6f }) {
        rod(m, c + Vec3(x, 0, z), c + Vec3(x, eave + 2.4f, z), .10f, .09f, white, 10);
        l.d.solid(c + Vec3(x, 2.5f, z), Vec3(.1f, 2.5f, .1f), Surface::Metal);
    }
    // Planting: beds along the walls, palms under the dome, a round tank in the middle.
    for (float s : { -1.0f, 1.0f })
        for (float z : { -1.0f, 1.0f }) {
            const Vec3 b = c + Vec3(s * 6.9f, 0, z * 3.5f);
            box(st, b + kUp * .22f, Vec3(4.6f, .22f, 1.0f), kStone * .9f, &kOak);
            l.d.solid(b + kUp * .3f, Vec3(4.6f, .3f, 1.0f));
            for (int i = 0; i < 9; ++i) {
                const Vec3 o = b + Vec3(-4.1f + 1.02f * (float)i, .40f, pick(l.rng, -.4f, .4f));
                SimpleMeshData& g = l.small(o, NySkin::Grass);
                if (i % 3 == 1) {                                      // a palm: a ringed stem and drooping fronds
                    const float h = pick(l.rng, 1.3f, 2.2f);
                    rod(l.small(o, NySkin::Wood), o, o + kUp * h, .10f, .07f, Vec3(.26f, .18f, .11f), 6);
                    for (int k = 0; k < 9; ++k) {
                        const Vec3 f = heading(TWO_PI * (float)k / 9 + (float)i), sd = cross(kUp, f) * .13f, a = o + kUp * h, e = a + f * .7f + kUp * .32f, t = a + f * 1.25f - kUp * .2f;
                        for (float u : { 1.0f, -1.0f }) { facing(g, kUp * u, a, e - sd, e + kUp * .001f, e + sd, kLeaf * .8f); tri(g, kUp * u, e - sd, e + sd, t, kLeaf * .9f); }
                    }
                } else ball(g, o + kUp * .25f, Vec3(pick(l.rng, .35f, .6f), pick(l.rng, .3f, .65f), pick(l.rng, .35f, .6f)), kLeaf * pick(l.rng, .6f, 1.1f), 4, 7);
                if (i % 3 == 2) for (int k = 0; k < 5; ++k) ball(l.small(o, NySkin::Plaster), o + heading((float)k * 1.3f) * .38f + kUp * .55f, Vec3(.07f, .06f, .07f), k & 1 ? Vec3(.60f, .12f, .16f) : Vec3(.66f, .50f, .12f), 3, 5);
            }
        }
    lathe(st, c, { { 1.5f, 0 }, { 1.5f, .5f }, { 1.3f, .55f }, { 1.3f, .42f } }, kStone, 20);
    lathe(m, c, { { 1.32f, .42f }, { 0, .43f } }, Vec3(.03f, .06f, .05f), 20);
    lathe(st, c, { { .2f, .4f }, { .1f, .8f }, { .12f, 1.0f }, { .5f, 1.25f }, { .52f, 1.3f }, { 0, 1.24f } }, kStone, 14);
    l.d.solid(c + kUp * .4f, Vec3(1.2f, .4f, 1.2f));
    for (float x : { -7.0f, 7.0f }) {
        const Vec3 o = c + Vec3(x, 3.6f, 0);
        lathe(p.glow, o, { { .05f, 0 }, { .18f, .1f }, { .18f, .3f }, { .05f, .4f } }, Vec3(.80f, .80f, .66f), 10);
        beam(m, o + kUp * .4f, o + kUp * 2.4f, .012f, white);
        l.d.lamps.push_back({ o, Vec3(.95f, .95f, .80f), 260, 14, 80, 22 });
    }
    for (float x : { -4.4f, 4.4f }) for (float z : { -1.0f, 1.0f }) bench(l.d, l.fine.at(c), c + Vec3(x, 0, z * (hz + 1.2f)), z < 0 ? PI : 0, kOak, kIron);
}

void buildFolly(Lawn& l) {
    // A ruin that was never anything else: a pointed arch, a stump of tower, fallen drums.
    const Vec3 c = kFolly, stone(.40f, .38f, .34f);
    SimpleMeshData& st = l.of(c, NySkin::Stone);
    l.disc(c + Vec3(0, 0, -1), 5.2f, Vec3(.42f, .39f, .33f));
    auto course = [&](float x, float from, float to, float half, float deep) {   // laid blocks, ragged at the head
        for (float y = from; y < to; y += .42f)
            for (int i = 0; i < 2; ++i) {
                const float w = half * (((int)(y / .42f) + i) & 1 ? .58f : .42f), u = x + (i ? half - w : -half + w);
                box(st, c + Vec3(u, y + .205f, 0), Vec3(w - .008f, .203f, deep * pick(l.rng, .93f, 1.05f)), stone * pick(l.rng, .75f, 1.15f));
            }
    };
    course(-2.1f, 0, 2.7f, .62f, .55f);
    course(2.1f, 0, 2.7f, .62f, .55f);
    for (float s : { -1.0f, 1.0f }) {
        l.d.solid(c + Vec3(s * 2.1f, 1.8f, 0), Vec3(.62f, 1.8f, .55f));
        for (int i = 0; i < 6; ++i) {                                  // two arcs that lean on a keystone
            const float a = .17f + .175f * (float)i, r = 2.98f;
            const Vec3 o(s * -1.15f, 2.7f, 0), e(s * std::cos(a), std::sin(a), 0), f(-s * std::sin(a), std::cos(a), 0);
            block(st, c + o + e * r, e * .36f, f * .26f, Vec3(0, 0, .5f), stone * pick(l.rng, .8f, 1.15f));
        }
        course(s * 2.75f, 2.7f, s < 0 ? 5.6f : 3.9f, .42f, .5f);
    }
    block(st, c + kUp * 5.42f, Vec3(.26f, 0, 0), kUp * .38f, Vec3(0, 0, .53f), stone * 1.1f);
    // The tower's stump: a ring of wall, tallest at the back, a doorway to the arch side.
    const Vec3 t = c + Vec3(5.4f, 0, 1.6f);
    const int n = 14;
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / n;
        if (i == 10 || i == 11) continue;
        const Vec3 o = heading(a), r = cross(kUp, o);
        const float high = 2.2f + 1.9f * std::max(0.0f, std::sin(a * .5f + .6f)) + pick(l.rng, -.3f, .3f);
        for (float y = 0; y < high; y += .42f) block(st, t + o * 2.1f + r * (((int)(y / .42f) & 1) ? .12f : -.12f) + kUp * (y + .205f), r * .47f, kUp * .203f, o * .28f, stone * pick(l.rng, .75f, 1.15f));
        l.d.solid(t + o * 2.1f + kUp * (.5f * high), Vec3(.34f, .5f * high, .34f));
    }
    for (int i = 0; i < 5; ++i) {
        const Vec3 o = c + Vec3(-4.6f + pick(l.rng, -.6f, .6f), 0, -2.8f + 1.35f * (float)i);
        const Vec3 f = heading(pick(l.rng, 0, 3)) * .42f;
        if (i % 2) lathe(st, o, { { .42f, 0 }, { .40f, .7f + .3f * (float)(i % 3) }, { 0, .74f + .3f * (float)(i % 3) } }, stone, 12);
        else rod(st, o - f + kUp * .38f, o + f + kUp * .38f, .40f, .40f, stone * .9f, 12);
        l.d.solid(o + kUp * .4f, Vec3(.42f, .4f, .42f));
    }
    for (int i = 0; i < 40; ++i) {                                    // ivy up the taller pier
        const Vec3 o = c + Vec3(pick(l.rng, -3.2f, -1.5f), pick(l.rng, .1f, 5.0f), pick(l.rng, 0, 1) < .5f ? -.58f : .58f);
        if (o.y > 2.7f && o.x > -2.4f) continue;
        ball(l.small(o, NySkin::Grass), o, Vec3(pick(l.rng, .14f, .3f), pick(l.rng, .14f, .3f), .07f), kLeaf * pick(l.rng, .45f, .8f), 3, 6);
    }
    crag(st, c + Vec3(-3.0f, 0, 4.6f), Vec3(3.4f, 1.5f, 2.2f), 4411u, kSchist);
    l.d.solid(c + Vec3(-3.0f, .65f, 4.6f), Vec3(2.4f, .65f, 1.5f));
}
}
} // namespace pm
