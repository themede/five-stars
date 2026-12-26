// QueensHighUnder.cpp - what people have made of the strip under the viaduct: ball
// courts against the piers, allotments, a car park, boules, a yard to climb about in, a
// stone mason's stock, ramps for skates, pigeons. A path is left along both sides, so
// one can walk from street to street behind the houses.
#include "QueensElKit.h"

namespace pm {
namespace queenspart {
namespace rail {
namespace {
const Vec3 kEarth(.20f, .145f, .10f), kLineWhite(.68f, .67f, .62f);
const Vec3 kBright[7] = { { .60f, .10f, .07f }, { .08f, .28f, .50f }, { .64f, .48f, .07f }, { .10f, .38f, .22f }, { .62f, .28f, .06f },
    { .44f, .14f, .36f }, { .10f, .42f, .46f } };

struct Lot {
    const HighBay& b;
    Layers& k;
    mutable uint32_t rng;
    float mid() const { return .5f * (b.x0 + b.x1); }
    float half() const { return .5f * (b.x1 - b.x0); }
    Vec3 p(float u, float y, float o) const { return Vec3(mid() + u, y, kHighZ + o); }
    NyPart& base(const Vec3& a) const { return k.base.at(a); }
    NyPart& fine(const Vec3& a) const { return k.fine.at(a); }
    NyPart& close(const Vec3& a) const { return k.close.at(a); }
    void ground(float u0, float u1, float o0, float o1, NySkin s, const Vec3& col, float y = .018f) const {
        const Vec3 a = p(u0, 0, o0), e = p(u1, 0, o1);
        mat(k.base.at((a + e) * .5f).of(s), a.x, a.z, e.x, e.z, y, col);
    }
    // A painted line on a court.
    void stripe(float u0, float o0, float u1, float o1, float w = .025f, const Vec3& col = kLineWhite) const {
        const Vec3 a = p(u0, .034f, o0), e = p(u1, .034f, o1), s = normalizeSafe(cross(Y, e - a), X) * w;
        facing(fine((a + e) * .5f).of(NySkin::Plaster), Y, a - s, e - s, e + s, a + s, col);
    }
    void arc(float u, float o, float r, float a0, float a1, int n, const Vec3& col = kLineWhite) const {
        for (int i = 0; i < n; ++i) {
            const float a = lerpf(a0, a1, (float)i / (float)n), e = lerpf(a0, a1, (float)(i + 1) / (float)n);
            stripe(u + r * std::sin(a), o + r * std::cos(a), u + r * std::sin(e), o + r * std::cos(e), .025f, col);
        }
    }
    void frame(float u0, float u1, float o0, float o1) const { stripe(u0, o0, u1, o0); stripe(u0, o1, u1, o1); stripe(u0, o0, u0, o1);
        stripe(u1, o0, u1, o1); }
    void seat(float u, float o, float yaw, const Vec3& wood = kPlank) const { bench(k.out, close(p(u, 0, o)), p(u, 0, o), yaw, wood, kIron);
        place(k.out, NyUse::Seat, p(u, 0, o) + heading(yaw) * .62f, "a bench under the arches", yaw, 0, 1.0f); }

    void carPark() const; void handball() const; void mural() const; void allotments() const; void hoops() const; void playYard() const;
    void boules() const; void mason() const; void skate() const; void pigeons() const; void tables() const; void nook() const;
    void underStreet() const;
};

// ================================ the car park ================================
void parked(Layers& k, const Vec3& at, float yaw, const Vec3& paint, int shape) {
    const Vec3 f = heading(yaw), r = cross(kUp, f);
    NyPart &b = k.fine.at(at), &c = k.close.at(at);
    SimpleMeshData& m = b.of(NySkin::Metal);
    const float L = shape == 1 ? 2.45f : 2.2f, W = .88f, belt = shape == 1 ? 1.10f : .92f, high = shape == 1 ? 1.95f : shape == 2 ? 1.62f : 1.42f;
    auto q = [&](float x, float y, float z) { return at + r * x + kUp * y + f * z; };
    // Side by side: a profile walked from the tail over the roof to the nose.
    const float cab0 = shape == 1 ? -2.38f : shape == 2 ? -1.95f : -1.45f, cab1 = shape == 1 ? 1.35f : .95f, in = .16f;
    block(m, q(0, .5f * (.30f + belt), 0), r * W, kUp * (.5f * (belt - .30f)), f * L, paint);
    const float t0 = cab0 + (shape == 0 ? .45f : .12f), t1 = cab1 - .62f;
    facing(m, kUp, q(-W + in, high, t0), q(W - in, high, t0), q(W - in, high, t1), q(-W + in, high, t1), paint * .95f);
    for (float s : { -1.0f, 1.0f }) {
        facing(m, r * s + kUp * .2f, q(s * (W - .03f), belt, cab0), q(s * (W - .03f), belt, cab1), q(s * (W - in), high, t1),
            q(s * (W - in), high, t0), kPane);
        for (float z : { lerpf(t0, t1, .48f) }) bar(c.of(NySkin::Metal), q(s * (W - .02f), belt, z), q(s * (W - in + .015f), high, z), f * .04f,
            r * .012f, paint);
        for (float z : { -L + .85f, L - .85f }) {
            rod(m, q(s * (W - .16f), .32f, z), q(s * (W + .02f), .32f, z), .32f, .32f, Vec3(.03f, .03f, .03f), 10);
            rod(c.of(NySkin::Metal), q(s * (W + .02f), .32f, z), q(s * (W + .035f), .32f, z), .19f, .17f, Vec3(.46f, .46f, .47f), 9);
        }
        box(c.of(NySkin::Metal), q(s * (W + .09f), belt + .10f, cab1 - .35f), Vec3(.08f, .06f, .08f), paint * .8f);
        rod(c.of(NySkin::Metal), q(s * .62f, .70f, L - .01f), q(s * .62f, .70f, L + .02f), .11f, .10f, Vec3(.66f, .66f, .62f), 8);
        block(c.of(NySkin::Metal), q(s * .70f, .74f, -L - .01f), r * .13f, kUp * .07f, f * .015f, Vec3(.45f, .03f, .025f));
    }
    facing(m, f + kUp * .5f, q(-W + .03f, belt, cab1), q(W - .03f, belt, cab1), q(W - in, high, t1), q(-W + in, high, t1), kPane);
    facing(m, -f + kUp * .5f, q(-W + .03f, belt, cab0), q(W - .03f, belt, cab0), q(W - in, high, t0), q(-W + in, high, t0), kPane);
    for (float e : { -1.0f, 1.0f }) {
        block(c.of(NySkin::Metal), q(0, .46f, e * (L + .03f)), r * (W - .05f), kUp * .07f, f * .05f, Vec3(.42f, .42f, .43f));
        block(c.of(NySkin::Plaster), q(0, .60f, e * (L + .012f)), r * .15f, kUp * .075f, f * .012f, Vec3(.62f, .52f, .20f));
    }
    k.out.solid(at + kUp * .75f, Vec3(std::fabs(f.x) * L + std::fabs(r.x) * W, .75f, std::fabs(f.z) * L + std::fabs(r.z) * W), Surface::Metal);
}
void Lot::carPark() const {
    const float H = half() - .8f;
    ground(-H, H, -12.2f, 12.2f, NySkin::Asphalt, Vec3(.62f, .62f, .62f));
    static const Vec3 paint[8] = { { .42f, .42f, .43f }, { .055f, .055f, .06f }, { .56f, .55f, .52f }, { .34f, .045f, .035f }, { .06f, .11f, .24f },
        { .10f, .19f, .14f }, { .40f, .33f, .20f }, { .22f, .23f, .25f } };
    const int n = (int)((2 * H - 1.0f) / 2.7f);
    for (float s : { -1.0f, 1.0f }) {
        for (int i = 0; i <= n; ++i) stripe(-H + .5f + 2.7f * (float)i, s * 6.4f, -H + .5f + 2.7f * (float)i, s * 11.6f, .05f);
        for (int i = 0; i < n; ++i) {
            const float u = -H + 1.85f + 2.7f * (float)i;
            box(close(p(u, 0, s * 11.8f)).of(NySkin::Stone), p(u, .07f, s * 11.75f), Vec3(.85f, .07f, .09f), kLineWhite * .8f);
            if (rnd(rng) < .74f) parked(k, p(u + pick(rng, -.15f, .15f), .02f, s * (9.1f + pick(rng, -.2f, .2f))),
                (rnd(rng) < .7f ? 0.0f : PI) + (s < 0 ? PI : 0.0f), paint[dice(rng, 8)], dice(rng, 3));
        }
        netting(k, p(-H, 0, s * 12.4f), p(H, 0, s * 12.4f), 2.1f);
    }
    // The way in is at the side of a pier: a hut, a pole that is up, the price.
    const Vec3 hut = p(-H + 1.6f, 0, 1.2f);
    NyPart& c = fine(hut);
    box(c.of(NySkin::Wood), hut + Y * .55f, Vec3(.9f, .55f, .9f), Vec3(.52f, .36f, .06f));
    box(c.of(NySkin::Metal), hut + Y * 1.6f, Vec3(.84f, .5f, .84f), kPane);
    box(c.glow, hut + Y * 1.95f, Vec3(.86f, .06f, .86f), Vec3(.9f, .75f, .45f));
    box(c.of(NySkin::Wood), hut + Y * 2.18f, Vec3(1.1f, .08f, 1.1f), Vec3(.52f, .36f, .06f));
    k.out.solid(hut + Y * 1.1f, Vec3(.9f, 1.1f, .9f), Surface::Wood);
    const Vec3 post = p(-H + .6f, 0, 3.4f);
    box(c.of(NySkin::Metal), post + Y * .5f, Vec3(.16f, .5f, .16f), kBright[2]);
    for (int i = 0; i < 6; ++i) beam(c.of(NySkin::Metal), post + Vec3(.05f + .06f * (float)i, .95f + .62f * (float)i, 0),
        post + Vec3(.05f + .06f * (float)(i + 1), .95f + .62f * (float)(i + 1), 0), .035f, i & 1 ? kLineWhite : kBright[0]);
    const Vec3 sign = p(-H + .25f, 2.9f, -1.6f);
    for (float g : { -.9f, .9f }) rod(c.of(NySkin::Ironwork), Vec3(sign.x, 0, sign.z + g), sign + Z * g, .04f, .04f, kIron, 6);
    box(c.of(NySkin::Metal), sign, Vec3(.03f, .55f, 1.1f), kBright[1] * .8f);
    for (float d : { -1.0f, 1.0f }) { text(c.of(NySkin::Metal), sign + X * (d * .045f) + Y * .14f, X * d, .30f, "PARKING", kLineWhite);
        text(c.of(NySkin::Metal), sign + X * (d * .045f) - Y * .34f, X * d, .22f, "4.00 A DAY", kBright[2]); }
}

// ================================= ball games =================================
void Lot::handball() const {
    const float w = 6.1f;
    for (float c : { -6.6f, 6.6f }) {                                  // two courts, a wall in the middle of each to play at from either side
        ground(c - w, c + w, -11.6f, 11.6f, NySkin::Pavement, c < 0 ? Vec3(.20f, .33f, .24f) : Vec3(.22f, .29f, .37f));
        const Vec3 wall_ = p(c, 2.45f, 0);
        box(base(wall_).of(NySkin::Stone), wall_, Vec3(w, 2.45f, .17f), Vec3(.55f, .53f, .48f));
        box(fine(wall_).of(NySkin::Ironwork), wall_ + Y * 2.5f, Vec3(w + .04f, .05f, .21f), kIron);
        k.out.solid(wall_, Vec3(w, 2.45f, .17f), Surface::Concrete);
        for (float s : { -1.0f, 1.0f }) {
            stripe(c - w + .3f, s * 5.0f, c + w - .3f, s * 5.0f); stripe(c - w + .3f, s * 10.4f, c + w - .3f, s * 10.4f);
            for (float e : { -1.0f, 1.0f }) stripe(c + e * (w - .3f), s * .2f, c + e * (w - .3f), s * 10.4f);
            // Paint on it, painted over, and painted on again.
            for (int i = 0; i < 5; ++i) {
                const Vec3 a = p(c + pick(rng, -4.6f, 4.6f), pick(rng, .7f, 2.2f), s * (.185f + .008f * (float)i)), hx = X * pick(rng, .5f, 1.5f),
                    hy = Y * pick(rng, .3f, .6f);
                facing(fine(wall_).of(NySkin::Plaster), Z * s, a - hx - hy, a + hx - hy, a + hx + hy, a - hx + hy, Vec3(.50f, .49f, .45f) * pick(rng,
                    .8f, 1.15f));
            }
            text(fine(wall_).of(NySkin::Plaster), p(c + pick(rng, -2.5f, 2.5f), 1.5f, s * .235f), Z * s, .75f,
                kingspart::word({ "ACE", "NO BLOCKERS", "KILLER 21", "LEFTY" }, dice(rng, 4)), kBright[dice(rng, 7)], 0);
        }
    }
    seat(-3.0f, 12.1f, PI); seat(3.6f, 12.1f, PI); seat(0.0f, -12.1f, 0);
}

void Lot::hoops() const {
    const float w = std::min(half() - 2.2f, 13.0f), d = 7.2f;
    ground(-w - 1, w + 1, -d - 1.6f, d + 1.6f, NySkin::Pavement, Vec3(.20f, .24f, .31f));
    ground(-w, w, -d, d, NySkin::Pavement, Vec3(.40f, .20f, .14f), .026f);
    frame(-w, w, -d, d);
    stripe(0, -d, 0, d);
    arc(0, 0, 1.8f, 0, TWO_PI, 20);
    for (float s : { -1.0f, 1.0f }) {
        ground(std::min(s * w, s * (w - 5.6f)), std::max(s * w, s * (w - 5.6f)), -1.9f, 1.9f, NySkin::Pavement, Vec3(.20f, .24f, .31f), .030f);
        stripe(s * (w - 5.6f), -1.9f, s * (w - 5.6f), 1.9f);
        arc(s * (w - 5.6f), 0, 1.8f, s > 0 ? PI : 0, s > 0 ? TWO_PI : PI, 10);
        arc(s * (w - 1.5f), 0, 6.2f, s > 0 ? PI + .15f : .15f, s > 0 ? TWO_PI - .15f : PI - .15f, 16);
        // A pole bent over the end line, a board, a ring and what is left of a net.
        const Vec3 foot = p(s * (w + .55f), 0, 0);
        SimpleMeshData &m = fine(foot).of(NySkin::Metal), &c = close(foot).of(NySkin::Metal);
        rod(m, foot, foot + Y * 3.0f, .085f, .075f, kIron * 2, 8);
        rod(m, foot + Y * 3.0f, foot + Vec3(-s * 1.0f, 3.5f, 0), .075f, .06f, kIron * 2, 8);
        const Vec3 b_ = foot + Vec3(-s * 1.05f, 3.45f, 0), ring = b_ + Vec3(-s * .42f, -.40f, 0);
        box(m, b_, Vec3(.03f, .54f, .90f), kLineWhite);
        for (float y : { -.38f, .06f }) box(c, b_ + Vec3(-s * .035f, y, 0), Vec3(.006f, .025f, .30f), kBright[0]);
        for (float z : { -.30f, .30f }) box(c, b_ + Vec3(-s * .035f, -.16f, z), Vec3(.006f, .22f, .025f), kBright[0]);
        hoop(c, ring, X, Z, .23f, 0, TWO_PI, 12, Y * .010f, .010f, kBright[4]);
        for (int i = 0; i < 9; ++i) {
            const float a = TWO_PI * (float)i / 9, e = a + .5f;
            strap(c, ring + Vec3(std::cos(a), 0, std::sin(a)) * .22f, ring + Vec3(.14f * std::cos(e), -.40f, .14f * std::sin(e)), Y * .006f,
                kLineWhite);
        }
        beam(c, b_ + Vec3(-s * .03f, -.40f, 0), ring + X * (s * .22f), .02f, kIron * 2);
        k.out.solid(foot + Y * 1.5f, Vec3(.10f, 1.5f, .10f), Surface::Metal);
        netting(k, p(-w - 1, 0, s * (d + 1.8f)), p(w + 1 - 3.0f, 0, s * (d + 1.8f)), 3.2f);
    }
    seat(-4.5f, d + 1.1f, PI); seat(4.0f, -d - 1.1f, 0);
    ball(close(p(3, 0, 2)).of(NySkin::Plaster), p(3.2f, .15f, 2.4f), Vec3(.12f, .12f, .12f), kBright[4], 7, 10);
}

void Lot::boules() const {
    const float w = std::min(half() - 2.0f, 13.8f);
    ground(-half() + .6f, half() - .6f, -12.0f, 12.0f, NySkin::Pavement, Vec3(.33f, .31f, .27f));
    for (float o : { -8.0f, 8.0f }) {
        ground(-w, w, o - 2.0f, o + 2.0f, NySkin::Pavement, Vec3(.52f, .42f, .27f), .028f);
        SimpleMeshData& m = fine(p(0, 0, o)).of(NySkin::Wood);
        for (float s : { -1.0f, 1.0f }) { box(m, p(0, .11f, o + s * 2.08f), Vec3(w + .16f, .11f, .08f), kPlank * .8f);
            box(m, p(s * (w + .08f), .16f, o), Vec3(.08f, .16f, 2.0f), kPlank * .8f); }
        const float u = pick(rng, 4.0f, 9.0f), v = o + pick(rng, -.8f, .8f);
        ball(close(p(u, 0, v)).of(NySkin::Metal), p(u, .055f, v), Vec3(.026f, .026f, .026f), kBright[4], 4, 6);
        for (int i = 0; i < 7; ++i) ball(close(p(u, 0, v)).of(NySkin::Metal), p(u + pick(rng, -1.6f, .9f), .068f, v + pick(rng, -.9f, .9f)),
            Vec3(.040f, .040f, .040f), i & 1 ? Vec3(.42f, .43f, .45f) : kBright[1] * .8f, 5, 8);
        seat(-w + 3.0f, o + (o > 0 ? 3.0f : -3.0f), o > 0 ? PI : 0); seat(w - 5.0f, o + (o > 0 ? 3.0f : -3.0f), o > 0 ? PI : 0);
    }
    // Between the lanes: tables for cards, an arbour with a vine, the score.
    for (float u : { -7.0f, 0.0f, 7.0f }) {
        const Vec3 t = p(u, 0, pick(rng, -.6f, .6f));
        NyPart& c = close(t);
        box(c.of(NySkin::BoardConcrete), t + Y * .74f, Vec3(.45f, .04f, .45f), kConcrete * 1.1f);
        rod(c.of(NySkin::BoardConcrete), t, t + Y * .72f, .16f, .12f, kConcrete, 8);
        for (int i = 0; i < 16; ++i) if ((i / 4 + i) & 1) mat(c.of(NySkin::Stone), t.x - .30f + .15f * (float)(i % 4),
            t.z - .30f + .15f * (float)(i / 4), t.x - .15f + .15f * (float)(i % 4), t.z - .15f + .15f * (float)(i / 4), .785f, kIron * 2);
        for (int i = 0; i < 4; ++i) { const Vec3 s = t + Vec3(std::sin(HALF_PI * (float)i), 0, std::cos(HALF_PI * (float)i)) * .85f;
            lathe(c.of(NySkin::BoardConcrete), s, { { .16f, 0 }, { .13f, .3f }, { .20f, .42f }, { .19f, .46f }, { 0, .46f } }, kConcrete, 9); }
        k.out.solid(t + Y * .4f, Vec3(.45f, .4f, .45f), Surface::Stone);
    }
    const Vec3 board = p(-3.5f, 0, 4.9f);
    for (float g : { -.6f, .6f }) bar(fine(board).of(NySkin::Planks), board + X * g, board + X * g + Y * 1.9f, X * .04f, Z * .04f, kPlank);
    box(fine(board).of(NySkin::Wood), board + Y * 1.45f, Vec3(.72f, .42f, .03f), Vec3(.05f, .10f, .08f));
    for (float d : { -1.0f, 1.0f }) { text(close(board).of(NySkin::Plaster), board + Vec3(0, 1.62f, d * .036f), Z * d, .13f, "HOME   AWAY",
        kLineWhite); text(close(board).of(NySkin::Plaster), board + Vec3(0, 1.22f, d * .036f), Z * d, .24f, "11  9", kLineWhite); }
    k.out.solid(board + Y * .95f, Vec3(.72f, .95f, .05f), Surface::Wood);
}

// ================================= the mural ==================================
// On both flanks of the pier at the lot's west end: a river, hills, a train with its smoke, a big sun.
void Lot::mural() const {
    ground(-half() + .5f, half() - .5f, -12, 12, NySkin::Pavement, Vec3(.40f, .385f, .355f));
    const float D = 5.05f, high = std::min(8.4f, highY(mid()) - 9.0f);
    for (float side : { -1.0f, 1.0f }) {
        const float x = side < 0 ? b.x0 + .035f : b.x1 - .035f;
        NyPart& f = fine(Vec3(x - side, 0, kHighZ));
        SimpleMeshData& m = f.of(NySkin::Plaster);
        auto at = [&](float u, float y, int layer) { return Vec3(x - side * .012f * (float)layer, y, kHighZ + side * u); };
        auto shape = [&](float u0, float u1, float a0, float a1, float b0, float b1, int layer, const Vec3& col) {
            facing(m, X * -side, at(u0, a0, layer), at(u1, a1, layer), at(u1, b1, layer), at(u0, b0, layer), col); };
        const float y0 = 1.55f;
        const Vec3 sky[5] = { { .66f, .42f, .16f }, { .62f, .30f, .17f }, { .46f, .20f, .28f }, { .22f, .17f, .38f }, { .08f, .12f, .32f } };
        for (int i = 0; i < 5; ++i) { const float a = lerpf(y0 + 1.6f, high, (float)i / 5), e = lerpf(y0 + 1.6f, high, (float)(i + 1) / 5);
            shape(-D, D, a, a, e, e, 0, sky[i]); }
        const float su = side * 1.6f, sy = y0 + 2.7f;
        for (int i = 0; i < 16; ++i) {             // the sun and its rays
            const float a = TWO_PI * (float)i / 16, e = TWO_PI * (float)(i + 1) / 16;
            tri(m, X * -side, at(su, sy, 2), at(su + 1.3f * std::cos(a), sy + 1.3f * std::sin(a), 2), at(su + 1.3f * std::cos(e),
                sy + 1.3f * std::sin(e), 2), Vec3(.72f, .58f, .16f));
            if (std::sin(.5f * (a + e)) > .1f && (i & 1)) tri(m, X * -side, at(su + 1.45f * std::cos(a), sy + 1.45f * std::sin(a), 1),
                at(su + 1.45f * std::cos(e), sy + 1.45f * std::sin(e), 1), at(clampf(su + 3.0f * std::cos(.5f * (a + e)), -D, D),
                std::min(high, sy + 3.0f * std::sin(.5f * (a + e))), 1), Vec3(.70f, .46f, .12f));
        }
        auto ridge = [&](float base, float amp, float phase, int layer, const Vec3& col) {
            for (int i = 0; i < 18; ++i) {
                const float u = lerpf(-D, D, (float)i / 18), v = lerpf(-D, D, (float)(i + 1) / 18);
                auto h = [&](float q) { return base + amp * (std::sin(q * .9f + phase) + .4f * std::sin(q * 2.3f + phase * 2)); };
                shape(u, v, y0, y0, h(u), h(v), layer, col);
            }
        };
        ridge(y0 + 2.5f, .42f, 1.0f + side, 3, Vec3(.20f, .16f, .34f));
        ridge(y0 + 1.9f, .36f, 2.6f, 4, Vec3(.08f, .28f, .30f));
        ridge(y0 + 1.1f, .10f, .4f, 5, Vec3(.07f, .30f, .48f));
        for (int i = 0; i < 9; ++i) { const float u = pick(rng, -D + .5f, D - 1.4f), y = y0 + pick(rng, .74f, 1.0f);
            shape(u, u + pick(rng, .4f, 1.1f), y, y, y + .05f, y + .05f, 6, Vec3(.50f, .62f, .66f)); }
        // Three houses on the bank, a viaduct like this one, and the train on it.
        for (int i = 0; i < 6; ++i) {
            const float u = -D + 1.75f * (float)i;
            shape(u, u + .38f, y0 + .9f, y0 + .9f, y0 + 2.1f, y0 + 2.1f, 7, Vec3(.56f, .50f, .42f));
            for (int j = 0; j < 5; ++j) { const float a = PI * (float)j / 5, e = PI * (float)(j + 1) / 5, m0 = u + 1.06f;
                if (m0 + .7f < D) shape(m0 - .69f * std::cos(a), m0 - .69f * std::cos(e), y0 + 2.1f + .5f * std::sin(a),
                y0 + 2.1f + .5f * std::sin(e), y0 + 2.75f, y0 + 2.75f, 7, Vec3(.56f, .50f, .42f)); }
        }
        for (int i = 0; i < 5; ++i) {
            const float u = -D + .5f + 1.45f * (float)i;
            shape(u, u + 1.3f, y0 + 2.85f, y0 + 2.85f, y0 + (i == 4 ? 3.35f : 3.6f), y0 + (i == 4 ? 3.35f : 3.6f), 8,
                i == 4 ? kIron * 1.4f : kBright[i]);
            for (int j = 0; j < 3 && i < 4; ++j) shape(u + .15f + .38f * (float)j, u + .40f + .38f * (float)j, y0 + 3.2f, y0 + 3.2f, y0 + 3.45f,
                y0 + 3.45f, 9, Vec3(.70f, .60f, .30f));
            for (float g : { .25f, 1.0f }) shape(u + g - .13f, u + g + .13f, y0 + 2.74f, y0 + 2.74f, y0 + 2.92f, y0 + 2.92f, 9, kIron);
        }
        for (int i = 0; i < 5; ++i) {              // smoke, back over the cars in balls
            const Vec3 c = at(D - 1.9f - .85f * (float)i, y0 + 4.05f + .28f * (float)i, 9);
            const float r = .22f + .11f * (float)i;
            for (int j = 0; j < 9; ++j) { const float a = TWO_PI * (float)j / 9, e = TWO_PI * (float)(j + 1) / 9;
                tri(m, X * -side, c, c + (Z * std::cos(a) + Y * std::sin(a)) * r, c + (Z * std::cos(e) + Y * std::sin(e)) * r,
                Vec3(.66f, .64f, .60f) * (1 - .06f * (float)i)); }
        }
        if (side < 0) text(m, at(0, y0 + .22f, 10), X * -side, .42f, "LONGARCH PAINTED THIS", Vec3(.70f, .66f, .50f));
        else text(m, at(0, y0 + .22f, 10), X * -side, .42f, "OUR ARCHES", Vec3(.70f, .66f, .50f));
        k.out.lamps.push_back({ Vec3(x - side * 2.2f, 5.2f, kHighZ), Vec3(1.0f, .86f, .66f), 150.0f, 13.0f, 70.0f, 0.0f });
    }
    // Tubs with small trees, and benches to look from.
    for (float o : { -8.5f, 8.5f }) for (float u : { -7.0f, 0.0f, 7.0f }) {
        const Vec3 t = p(u, 0, o);
        lathe(fine(t).of(NySkin::Stone), t, { { .62f, 0 }, { .80f, .55f }, { .86f, .60f }, { .76f, .62f }, { .72f, .52f }, { 0, .52f } },
            kBright[(int)(u + 7) % 5] * .9f, 12);
        k.out.trees.push_back({ t + Y * .5f, pick(rng, 3.0f, 4.0f), 1.0f, dice(rng, 1000) });
        k.out.solid(t + Y * .31f, Vec3(.72f, .31f, .72f), Surface::Stone);
    }
    for (float u : { -3.5f, 3.5f }) { seat(u, 0.7f, 0); seat(u, -.7f, PI); }
    place(k.out, NyUse::Look, Vec3(b.x0 + 1.9f, 0, kHighZ + 1.0f), "The Longarch mural: every hand on the block", -HALF_PI, 0, 1.6f);
}

// ================================= allotments =================================
void Lot::allotments() const {
    const float H = half() - 1.0f;
    ground(-H, H, -12, 12, NySkin::Pavement, Vec3(.30f, .25f, .18f));
    const int cols = 4;
    const float w = 2 * H / (float)cols;
    for (float s : { -1.0f, 1.0f }) {
        netting(k, p(-H, 0, s * 12.2f), p(H, 0, s * 12.2f), 1.25f, kTie * 1.6f);
        for (int i = 0; i < cols; ++i) {
            const float u = -H + w * ((float)i + .5f), hw = .5f * w - .55f;
            // A picket between neighbours, a shed at the back near the middle line, beds towards the path.
            const Vec3 shed = p(u + hw - 1.05f, 0, s * 4.0f);
            const Vec3 paint = kBright[dice(rng, 7)] * .75f;
            NyPart& q = fine(shed);
            const float dark = pick(rng, 1.9f, 2.2f);
            box(q.of(NySkin::Wood), shed + Y * (.5f * dark), Vec3(1.0f, .5f * dark, 1.1f), paint);
            gable(q, shed + Y * dark, Z, 1.1f, 1.0f, .55f, .14f, Vec3(.13f, .13f, .13f), NySkin::Wood, paint);
            for (int j = 0; j < 9; ++j) box(close(shed).of(NySkin::Wood), shed + Vec3(-1.0f + .25f * (float)j, .5f * dark, 0),
                Vec3(.012f, .5f * dark, 1.115f), paint * .7f);
            box(close(shed).of(NySkin::Wood), shed + Vec3(-.1f, .95f, s * 1.12f), Vec3(.38f, .95f, .02f), paint * 1.3f);
            box(close(shed).of(NySkin::Metal), shed + Vec3(.62f, 1.4f, s * 1.12f), Vec3(.20f, .20f, .02f), kPane);
            k.out.solid(shed + Y * (.5f * dark), Vec3(1.0f, .5f * dark, 1.1f), Surface::Wood);
            if (i) for (int j = 0; j < 22; ++j) box(close(p(u - .5f * w, 0, s * 7)).of(NySkin::Wood),
                p(u - .5f * w, .42f, s * (3.0f + .38f * (float)j)), Vec3(.012f, .42f, .045f), Vec3(.60f, .58f, .52f));
            for (int j = 0; j < 3; ++j) {
                const float o = s * (6.4f + 2.0f * (float)j);
                const Vec3 bed = p(u - .1f, 0, o);
                NyPart &g = fine(bed), &c = close(bed);
                box(g.of(NySkin::Planks), bed + Y * .13f, Vec3(hw, .13f, .68f), kPlank * .7f, &kEarth);
                const int crop = dice(rng, 5);
                const int n = (int)(2 * hw / (crop == 0 ? .48f : .55f));
                for (int e = 0; e < n; ++e) {
                    const Vec3 a = bed + Vec3(-hw + .3f + (2 * hw - .6f) * (float)e / (float)std::max(1, n - 1), .26f, 0);
                    if (crop == 0) {               // sunflowers, all looking south out from under the arch
                        const float high = pick(rng, 1.5f, 2.3f), z = pick(rng, -.4f, .4f);
                        const Vec3 top = a + Vec3(pick(rng, -.1f, .1f), high, z), face = normalize(Vec3(pick(rng, -.3f, .3f), .15f, -1));
                        beam(g.of(NySkin::Grass), a + Z * z, top, .016f, kHedge * .8f);
                        const Vec3 rx = normalize(cross(Y, face)), ry = cross(face, rx);
                        for (int v = 0; v < 9; ++v) {
                            const float t = TWO_PI * (float)v / 9, y = TWO_PI * ((float)v + .5f) / 9, x = TWO_PI * (float)(v + 1) / 9;
                            for (float d : { -1.0f, 1.0f }) tri(g.of(NySkin::Plaster), face * d, top + (rx * std::cos(t) + ry * std::sin(t)) * .09f,
                                top + (rx * std::cos(y) + ry * std::sin(y)) * .24f, top + (rx * std::cos(x) + ry * std::sin(x)) * .09f,
                                Vec3(.74f, .50f, .03f));
                        }
                        rod(g.of(NySkin::Plaster), top - face * .02f, top + face * .03f, .105f, .09f, Vec3(.10f, .055f, .025f), 9);
                        for (float v : { .4f, .62f }) for (float d : { -1.0f, 1.0f }) cloth(c.of(NySkin::Grass), lerp(a + Z * z, top, v),
                            lerp(a + Z * z, top, v) + Vec3(d * .16f, .10f, -.06f), lerp(a + Z * z, top, v) + Vec3(d * .30f, .04f, 0),
                            lerp(a + Z * z, top, v) + Vec3(d * .16f, .02f, .08f), kHedge);
                    } else if (crop == 1) {        // beans up a wigwam of canes
                        if (e % 3) continue;
                        for (int v = 0; v < 4; ++v) { const float t = HALF_PI * ((float)v + .5f);
                            beam(c.of(NySkin::Planks), a + Vec3(std::cos(t), 0, std::sin(t)) * .34f, a + Y * 1.75f, .012f, kPlank); }
                        lathe(g.of(NySkin::Grass), a, { { .34f, .05f }, { .26f, .6f }, { .12f, 1.35f }, { 0, 1.6f } }, kHedge * pick(rng, .8f, 1.1f),
                            6);
                    } else if (crop == 2) {        // cabbages, two and two
                        for (float z : { -.33f, .33f }) ball(g.of(NySkin::Grass), a + Vec3(0, .10f, z), Vec3(.20f, .14f, .20f),
                            Vec3(.42f, .66f, .46f) * pick(rng, .85f, 1.15f), 4, 7);
                    } else if (crop == 3) {        // tomatoes on stakes
                        beam(c.of(NySkin::Planks), a, a + Y * 1.15f, .014f, kPlank);
                        ball(g.of(NySkin::Grass), a + Y * .55f, Vec3(.24f, .48f, .28f), kHedge * .8f, 5, 7);
                        for (int v = 0; v < 3; ++v) ball(c.of(NySkin::Plaster), a + Vec3(pick(rng, -.24f, .24f), pick(rng, .25f, .8f), s * .24f),
                            Vec3(.045f, .042f, .045f), Vec3(.62f, .07f, .03f), 3, 5);
                    } else for (float z : { -.45f, -.15f, .15f, .45f })     // rows of something that has only just come up
                        ball(c.of(NySkin::Grass), a + Vec3(0, .05f, z), Vec3(.11f, .09f, .06f), kHedge * pick(rng, .8f, 1.2f), 3, 5);
                }
                k.out.solid(bed + Y * .13f, Vec3(hw, .13f, .68f), Surface::Dirt);
            }
            // A water butt, a can, and something to sit on.
            const Vec3 butt = shed + Vec3(-1.45f, 0, s * .5f);
            lathe(fine(butt).of(NySkin::Wood), butt, { { .28f, 0 }, { .34f, .45f }, { .29f, .90f }, { .27f, .90f }, { 0, .86f } }, kBright[1] * .6f,
                10);
            for (float y : { .2f, .7f }) hoop(close(butt).of(NySkin::Ironwork), butt + Y * y, X, Z, .33f, 0, TWO_PI, 10, Y * .02f, .008f, kIron);
        }
    }
    text(fine(p(-H, 0, 12)).of(NySkin::Wood), p(-H + 2.4f, 1.38f, 12.25f), Z, .24f, "ARCH GARDENS", kOxblood, .015f);
}

// ================================ climbing things ==============================
void Lot::playYard() const {
    const float H = std::min(half() - 1.2f, 14.5f);
    ground(-H, H, -11.5f, 11.5f, NySkin::Pavement, Vec3(.50f, .33f, .20f));
    for (float s : { -1.0f, 1.0f }) netting(k, p(-H, 0, s * 11.7f), p(H - 3.2f, 0, s * 11.7f), 1.3f, kBright[1]);
    {   // A fort of two towers, a hanging bridge between, a slide off one end.
        const Vec3 c = p(-H + 5.4f, 0, -5.6f);
        NyPart& f = fine(c);
        for (float t : { -2.1f, 2.1f }) {
            const Vec3 a = c + X * t;
            for (float i : { -.8f, .8f }) for (float j : { -.8f, .8f }) { bar(f.of(NySkin::Wood), a + Vec3(i, 0, j), a + Vec3(i, 3.0f, j), X * .06f,
                Z * .06f, kPlank); k.out.solid(a + Vec3(i, 1.5f, j), Vec3(.07f, 1.5f, .07f), Surface::Wood); }
            box(f.of(NySkin::Planks), a + Y * 1.42f, Vec3(.86f, .05f, .86f), kPlank * .9f);
            k.out.solid(a + Y * 1.40f, Vec3(.86f, .07f, .86f), Surface::Wood);
            hip(f.of(NySkin::Wood), a + Y * 3.0f, .8f, .8f, .9f, .22f, kBright[t < 0 ? 0 : 3]);
            for (float j : { -.8f, .8f }) for (int i = 0; i < 6; ++i) box(close(a).of(NySkin::Wood), a + Vec3(-.62f + .25f * (float)i, 1.80f, j),
                Vec3(.05f, .36f, .02f), kBright[(i + (int)t) & 1 ? 2 : 1]);
        }
        for (int i = 0; i < 9; ++i) { const float u = -1.15f + .287f * (float)i;
            box(f.of(NySkin::Planks), c + Vec3(u, 1.40f - .20f * (1 - sq(u / 1.2f)), 0), Vec3(.12f, .025f, .55f), kPlank); }
        for (float j : { -.6f, .6f }) for (int i = 0; i < 6; ++i) { auto y = [](float u) { return 2.2f - .35f * (1 - sq(u / 1.3f)); };
            const float u = -1.3f + .433f * (float)i, v = u + .433f; beam(close(c).of(NySkin::Wood), c + Vec3(u, y(u), j), c + Vec3(v, y(v), j),
            .018f, Vec3(.45f, .36f, .20f)); }
        SimpleMeshData& m = f.of(NySkin::Metal);
        const Vec3 s0 = c + Vec3(2.96f, 1.46f, 0), s1 = c + Vec3(5.3f, .32f, 0), s2 = c + Vec3(6.0f, .28f, 0);
        for (float j : { -.36f, .36f }) { bar(m, s0 + Vec3(0, .12f, j), s1 + Vec3(0, .12f, j), Y * .12f, Z * .02f, kBright[2]);
            bar(m, s1 + Vec3(0, .12f, j), s2 + Vec3(0, .12f, j), Y * .12f, Z * .02f, kBright[2]); }
        for (int i = 0; i < 2; ++i) { const Vec3 a = i ? s1 : s0, e = i ? s2 : s1; cloth(m, a - Z * .36f, e - Z * .36f, e + Z * .36f, a + Z * .36f,
            Vec3(.56f, .57f, .58f)); }
        for (int i = 0; i < 7; ++i) beam(m, c + Vec3(-2.98f, .2f + .2f * (float)i, -.35f), c + Vec3(-2.98f, .2f + .2f * (float)i, .35f), .02f,
            kBright[2]);
        for (float j : { -.36f, .36f }) beam(m, c + Vec3(-2.98f, 0, j), c + Vec3(-2.98f, 2.1f, j), .024f, kBright[2]);
        k.out.solid(c + Vec3(4.4f, .45f, 0), Vec3(1.3f, .45f, .40f), Surface::Metal);
    }
    {   // A dome of bars.
        const Vec3 c = p(H - 5.0f, 0, -5.4f);
        SimpleMeshData& m = fine(c).of(NySkin::Metal);
        auto at = [&](int i, int j) { const float a = HALF_PI * (float)i / 4.2f, e = TWO_PI * ((float)j + .5f * (float)(i & 1)) / 9;
            return c + Vec3(2.6f * std::cos(a) * std::cos(e), 2.5f * std::sin(a), 2.6f * std::cos(a) * std::sin(e)); };
        for (int i = 0; i < 4; ++i) for (int j = 0; j < 9; ++j) {
            rod(m, at(i, j), at(i + 1, j), .022f, .022f, kBright[(i + j) % 5], 5);
            rod(m, at(i, j), at(i + 1, i & 1 ? j + 1 : j - 1), .022f, .022f, kBright[(i + j) % 5], 5);
            if (i) rod(m, at(i, j), at(i, j + 1), .022f, .022f, kBright[(i + j + 2) % 5], 5);
        }
        k.out.solid(c + Y * .8f, Vec3(1.8f, .8f, 1.8f), Surface::Metal);
    }
    {   // Four swings, and a mat worn through under each.
        const Vec3 c = p(2.0f, 0, 6.0f);
        SimpleMeshData &m = fine(c).of(NySkin::Metal), &q = close(c).of(NySkin::Metal);
        for (float s : { -3.6f, 0.0f, 3.6f }) for (float j : { -1.0f, 1.0f }) rod(m, c + Vec3(s, 0, j * 1.1f), c + Vec3(s, 2.7f, 0), .04f, .04f,
            kBright[1], 6);
        rod(m, c + Vec3(-3.7f, 2.7f, 0), c + Vec3(3.7f, 2.7f, 0), .04f, .04f, kBright[1], 6);
        for (float u : { -2.6f, -1.1f, 1.1f, 2.6f }) {
            const float z = pick(rng, -.25f, .25f);
            for (float g : { -.22f, .22f }) beam(q, c + Vec3(u + g, 2.68f, 0), c + Vec3(u + g, .50f + z * z, z), .008f, Vec3(.4f, .4f, .4f));
            box(q, c + Vec3(u, .49f + z * z, z), Vec3(.26f, .018f, .10f), kIron);
            mat(fine(c).of(NySkin::Pavement), c.x + u - .4f, c.z - .8f, c.x + u + .4f, c.z + .8f, .03f, Vec3(.10f, .10f, .10f));
        }
        for (float s : { -3.6f, 0.0f, 3.6f }) k.out.solid(c + Vec3(s, .8f, 0), Vec3(.06f, .8f, 1.0f), Surface::Metal);
    }
    for (int i = 0; i < 3; ++i) {                  // creatures on springs
        const Vec3 c = p(-H + 3.0f + 2.4f * (float)i, 0, 5.6f + (i == 1 ? 1.2f : 0));
        NyPart& q = close(c);
        for (int j = 0; j < 14; ++j) { const float a = 1.2f * (float)j; beam(q.of(NySkin::Metal), c + Vec3(.11f * std::cos(a), .03f * (float)j,
            .11f * std::sin(a)), c + Vec3(.11f * std::cos(a + 1.2f), .03f * (float)(j + 1), .11f * std::sin(a + 1.2f)), .012f, kIron); }
        ball(q.of(NySkin::Plaster), c + Y * .60f, Vec3(.17f, .20f, .42f), kBright[2 * i], 6, 9);
        ball(q.of(NySkin::Plaster), c + Vec3(0, .88f, .36f), Vec3(.14f, .16f, .17f), kBright[2 * i], 5, 8);
        for (float g : { -1.0f, 1.0f }) { ball(q.of(NySkin::Plaster), c + Vec3(g * .09f, .93f, .49f), Vec3(.03f, .03f, .02f), kIron, 4, 6);
            rod(q.of(NySkin::Metal), c + Vec3(0, .82f, .20f), c + Vec3(g * .26f, .84f, .20f), .018f, .018f, kLineWhite, 5); }
        k.out.solid(c + Y * .45f, Vec3(.22f, .45f, .40f), Surface::Metal);
    }
    seat(-3.0f, -10.6f, 0, kBright[3]); seat(5.0f, 10.6f, PI, kBright[0]);
}

// ================================= trades, idlers ===============================
void Lot::mason() const {
    const float H = half() - 1.0f;
    ground(-H, H, -12, 12, NySkin::Pavement, Vec3(.36f, .34f, .30f));
    for (float s : { -1.0f, 1.0f }) netting(k, p(-H + (s > 0 ? 4.5f : 0), 0, s * 12.2f), p(H, 0, s * 12.2f), 2.0f);
    for (int i = 0; i < 9; ++i) {                  // stone in stacks, kerbs, drums of a column, a lintel with a lion begun on it
        const float s = i & 1 ? 1.0f : -1.0f;
        const Vec3 c = p(-H + 3.0f + (2 * H - 6) * (float)i / 8, 0, s * pick(rng, 7.2f, 9.6f));
        SimpleMeshData& m = fine(c).of(NySkin::Stone);
        const int kind = i % 4;
        if (kind == 2) {
            for (int j = 0; j < 3; ++j) lathe(m, c + Vec3(1.35f * ((float)j - 1), 0, 0), { { .58f, 0 }, { .58f, .8f }, { 0, .8f } },
                kLime * (1 - .08f * (float)j), 14);
            k.out.solid(c + Y * .4f, Vec3(1.9f, .4f, .55f), Surface::Stone);
            continue;
        }
        const int rows = 2 + dice(rng, 3), n = kind == 0 ? 3 : 2;
        const Vec3 h = kind == 0 ? Vec3(.42f, .17f, .30f) : kind == 1 ? Vec3(1.2f, .13f, .22f) : Vec3(.60f, .22f, .42f),
            tint = kind == 1 ? kGranite : kLime;
        for (int r = 0; r < rows; ++r) for (int q = 0; q < n; ++q) for (float z : { -1.0f, 1.0f }) {
            if (r == rows - 1 && rnd(rng) < .3f) continue;
            box(m, c + Vec3((2.06f * h.x) * ((float)q - .5f * (float)(n - 1)) * 1.02f, h.y * (1 + 2.05f * (float)r) + .08f, z * h.z * 1.04f), h,
                tint * pick(rng, .85f, 1.1f));
        }
        for (float z : { -1.0f, 1.0f }) box(close(c).of(NySkin::Planks), c + Vec3(0, .04f, z * h.z), Vec3(h.x * (float)n, .04f, .06f), kPlank);
        k.out.solid(c + Y * (h.y * (float)rows), Vec3(h.x * 1.05f * (float)n, h.y * (float)rows, h.z * 2.05f), Surface::Stone);
    }
    {   // A travelling hoist: two frames and a beam, a block hanging from it.
        const Vec3 c = p(0, 0, 0);
        SimpleMeshData& m = fine(c).of(NySkin::Metal);
        for (float u : { -4.0f, 4.0f }) for (float z : { -1.4f, 1.4f }) { bar(m, c + Vec3(u, 0, z), c + Vec3(u, 3.9f, z * .15f), X * .06f, Z * .06f,
            kBright[2]); k.out.solid(c + Vec3(u, .8f, z * .85f), Vec3(.08f, .8f, .2f), Surface::Metal); }
        bar(m, c + Vec3(-4.6f, 4.0f, 0), c + Vec3(4.6f, 4.0f, 0), Z * .10f, Y * .16f, kBright[2]);
        box(m, c + Vec3(1.2f, 3.66f, 0), Vec3(.28f, .18f, .20f), kIron * 2);
        beam(m, c + Vec3(1.2f, 3.5f, 0), c + Vec3(1.2f, 1.75f, 0), .015f, kIron);
        for (float u : { -.5f, .5f }) beam(m, c + Vec3(1.2f, 1.75f, 0), c + Vec3(1.2f + u, 1.3f, 0), .012f, kIron);
        box(fine(c).of(NySkin::Stone), c + Vec3(1.2f, .98f, 0), Vec3(.65f, .32f, .4f), kLime);
        k.out.solid(c + Vec3(1.2f, .98f, 0), Vec3(.65f, .32f, .4f), Surface::Stone);
        text(m, c + Vec3(0, 3.90f, .11f), Z, .20f, "HOLLIS AND SON STONE", kIron);
        text(m, c + Vec3(0, 3.90f, -.11f), -Z, .20f, "HOLLIS AND SON STONE", kIron);
    }
    const Vec3 hut = p(-H + 2.4f, 0, 4.2f);
    box(fine(hut).of(NySkin::Metal), hut + Y * 1.2f, Vec3(1.4f, 1.2f, 2.0f), Vec3(.16f, .27f, .24f));
    for (int j = 0; j < 14; ++j) box(close(hut).of(NySkin::Metal), hut + Vec3(1.41f, 1.2f, -1.9f + .29f * (float)j), Vec3(.02f, 1.15f, .04f),
        Vec3(.12f, .21f, .19f));
    k.out.solid(hut + Y * 1.2f, Vec3(1.4f, 1.2f, 2.0f), Surface::Metal);
}

void Lot::skate() const {
    const float H = std::min(half() - 1.5f, 14.0f);
    ground(-H, H, -9.5f, 9.5f, NySkin::Pavement, Vec3(.47f, .46f, .44f));
    // A quarter pipe at either end; from the lip one looks down four feet of curve.
    for (float s : { -1.0f, 1.0f }) {
        const float R = 2.4f, w = 5.4f, top = 1.45f, a1 = std::acos(1 - top / R), foot = H - 1.4f - R * std::sin(a1);
        NyPart& f = fine(p(s * H, 0, 0));
        const int n = 8;
        for (int i = 0; i < n; ++i) {
            const float a = a1 * (float)i / n, e = a1 * (float)(i + 1) / n, u0 = foot + R * std::sin(a), u1 = foot + R * std::sin(e),
                y0 = R * (1 - std::cos(a)) + .025f, y1 = R * (1 - std::cos(e)) + .025f;
            facing(f.of(NySkin::Wood), Vec3(-s * std::sin(.5f * (a + e)), std::cos(.5f * (a + e)), 0), p(s * u0, y0, -w), p(s * u1, y1, -w),
                p(s * u1, y1, w), p(s * u0, y0, w), Vec3(.44f, .36f, .26f) * (i & 1 ? 1.0f : .94f));
            for (float z : { -1.0f, 1.0f }) facing(f.of(NySkin::Wood), Z * z, p(s * u0, 0, z * w), p(s * u1, 0, z * w), p(s * u1, y1, z * w),
                p(s * u0, y0, z * w), kBright[s > 0 ? 6 : 4] * .8f);
        }
        slab(f.of(NySkin::Planks), p(s * (H - 1.4f), 0, -w), p(s * H, top + .02f, w), kBright[s > 0 ? 6 : 4] * .8f, &kPlank);
        rod(f.of(NySkin::Metal), p(s * (H - 1.42f), top + .03f, -w), p(s * (H - 1.42f), top + .03f, w), .03f, .03f, Vec3(.58f, .58f, .58f), 7);
        railing(f.of(NySkin::Ironwork), p(s * H, top, -w), p(s * H, top, w), 1.0f, 1.6f, kIron, 2);
        // Steps of a quarter metre or less under the curve, which is how a body gets up it.
        for (int i = 0; i < 7; ++i) {
            const float y1 = top * (float)(i + 1) / 7, u = foot + std::sqrt(std::max(0.0f, R * R - sq(R - y1 + .10f)));
            slabSolid(k.out, p(s * u, 0, -w), p(s * (H + .05f), y1, w), Surface::Wood);
        }
    }
    const Vec3 c = p(0, 0, -4.5f);                 // a box with an iron edge, a rail, a low bank
    box(fine(c).of(NySkin::Stone), c + Y * .22f, Vec3(2.2f, .22f, .55f), Vec3(.42f, .41f, .39f));
    for (float z : { -.55f, .55f }) bar(fine(c).of(NySkin::Metal), c + Vec3(-2.2f, .44f, z), c + Vec3(2.2f, .44f, z), Y * .025f, Z * .025f,
        Vec3(.55f, .55f, .55f));
    k.out.solid(c + Y * .22f, Vec3(2.2f, .22f, .55f), Surface::Stone);
    const Vec3 e = p(.5f, 0, 4.4f);
    rod(fine(e).of(NySkin::Metal), e + Vec3(-2.6f, .42f, 0), e + Vec3(2.6f, .42f, 0), .03f, .03f, kBright[2], 7);
    for (float u : { -2.4f, 0.0f, 2.4f }) rod(fine(e).of(NySkin::Metal), e + X * u, e + Vec3(u, .42f, 0), .025f, .025f, kBright[2], 6);
    k.out.solid(e + Y * .22f, Vec3(2.6f, .22f, .045f), Surface::Metal);
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 4; ++i)     // tags on the ends of the pipes
        text(fine(p(s * H, 0, 5)).of(NySkin::Plaster), p(s * (H - .7f), .25f + .32f * (float)i, 5.42f), Z, .26f,
            kingspart::word({ "ROLL", "KOZ", "ARCH 9", "SLAM" }, i), kBright[(i * 2 + (s > 0)) % 7]);
}

void Lot::pigeons() const {
    const float H = half() - 1.0f;
    ground(-H, H, -12, 12, NySkin::Pavement, Vec3(.37f, .35f, .31f));
    {   // A loft on legs, whitewashed, with a landing board all along and birds on it.
        const Vec3 c = p(-H + 6.0f, 0, 7.6f);
        NyPart &f = fine(c), &q = close(c);
        for (float u : { -2.8f, 0.0f, 2.8f }) for (float z : { -1.0f, 1.0f }) { bar(f.of(NySkin::Wood), c + Vec3(u, 0, z), c + Vec3(u, 1.3f, z),
            X * .06f, Z * .06f, kPlank); }
        box(f.of(NySkin::Wood), c + Y * 2.25f, Vec3(3.0f, .95f, 1.2f), kLineWhite * .95f);
        gable(f, c + Y * 3.2f, X, 3.0f, 1.2f, .7f, .25f, kBright[0] * .7f, NySkin::Wood, kLineWhite * .9f);
        box(f.of(NySkin::Planks), c + Vec3(0, 1.75f, -1.42f), Vec3(3.0f, .025f, .24f), kPlank);
        for (int i = 0; i < 11; ++i) box(q.of(NySkin::Ironwork), c + Vec3(-2.6f + .52f * (float)i, 1.95f, -1.205f), Vec3(.12f, .15f, .01f), kIron);
        for (int i = 0; i < 9; ++i) {
            const Vec3 b_ = c + Vec3(pick(rng, -2.8f, 2.8f), i < 6 ? 1.775f : 3.93f, i < 6 ? -1.5f : 0);
            const Vec3 col = Vec3(.34f, .35f, .39f) * pick(rng, .7f, 1.5f);
            ball(q.of(NySkin::Plaster), b_ + Y * .11f, Vec3(.07f, .075f, .12f), col, 4, 7);
            ball(q.of(NySkin::Plaster), b_ + Vec3(0, .21f, -.09f), Vec3(.036f, .04f, .042f), col * .7f, 4, 6);
        }
        k.out.solid(c + Y * 1.6f, Vec3(3.0f, 1.6f, 1.2f), Surface::Wood);
    }
    for (int i = 0; i < 3; ++i) {                  // armchairs somebody carried here, round an oil drum
        const float a = 2.1f * (float)i + .5f;
        const Vec3 o = p(5.5f, 0, -7.0f), c = o + Vec3(std::sin(a), 0, std::cos(a)) * 1.9f, f = normalize(o - c), r = cross(Y, f);
        const Vec3 col = kBright[(i * 3 + 1) % 7] * .6f;
        SimpleMeshData& m = close(c).of(NySkin::Plaster);
        block(m, c + Y * .27f, r * .42f, Y * .17f, f * .40f, col);
        block(m, c + Y * .62f - f * .36f, r * .42f, Y * .36f, f * .11f, col * .9f);
        for (float s : { -1.0f, 1.0f }) block(m, c + Y * .42f + r * (s * .48f), r * .10f, Y * .28f, f * .42f, col * 1.1f);
        k.out.solid(c + Y * .4f, Vec3(.42f, .4f, .42f), Surface::Wood);
        if (i == 0) {
            lathe(close(o).of(NySkin::Metal), o, { { .29f, 0 }, { .29f, .28f }, { .31f, .30f }, { .29f, .32f }, { .29f, .85f }, { .26f, .85f },
                { 0, .70f } }, kRust, 12);
            k.out.solid(o + Y * .42f, Vec3(.28f, .42f, .28f), Surface::Metal);
        }
    }
    // Timber merchant's racks on the other side: planks on edge, lengths of pipe, tyres in a heap.
    for (int i = 0; i < 2; ++i) {
        const Vec3 c = p(-H + 4.5f + 7.5f * (float)i, 0, -7.6f);
        SimpleMeshData &w = fine(c).of(NySkin::Wood), &m = fine(c).of(NySkin::Metal);
        for (float u : { -2.4f, 0.0f, 2.4f }) { bar(m, c + Vec3(u, 0, 0), c + Vec3(u, 2.6f, 0), X * .05f, Z * .05f, kBright[4] * .8f);
            for (float y : { .4f, 1.15f, 1.9f }) bar(m, c + Vec3(u, y, -.8f), c + Vec3(u, y, .8f), X * .035f, Y * .04f, kBright[4] * .8f); }
        for (float y : { .4f, 1.15f, 1.9f }) for (float s : { -1.0f, 1.0f }) for (int j = 0; j < 3; ++j) {
            const float e = pick(rng, 2.4f, 3.1f), t = pick(rng, .05f, .20f);
            box(w, c + Vec3(pick(rng, -.3f, .3f), y + .05f + t, s * (.20f + .22f * (float)j)), Vec3(e, t, .09f), kPlank * pick(rng, .7f, 1.35f));
        }
        k.out.solid(c + Y * 1.2f, Vec3(3.0f, 1.2f, .8f), Surface::Wood);
    }
    for (int i = 0; i < 11; ++i) {
        const Vec3 c = p(H - 2.6f + pick(rng, -.9f, .9f), .11f + .21f * (float)(i % 4), 7.6f + pick(rng, -1.0f, 1.0f));
        hoop(close(c).of(NySkin::Metal), c, X, Z, .26f, 0, TWO_PI, 11, Y * .10f, .08f, Vec3(.035f, .035f, .035f));
    }
    k.out.solid(p(H - 2.6f, .4f, 7.6f), Vec3(1.0f, .4f, 1.1f), Surface::Default);
}

void Lot::tables() const {
    const float H = half() - 1.0f;
    ground(-H, H, -12, 12, NySkin::Pavement, Vec3(.44f, .35f, .26f));
    for (int i = 0; i < 6; ++i) {                  // long tables, some laid; a brick grill between two of them
        const Vec3 c = p(-H + 4.5f + 7.0f * (float)(i % 3) * (2 * H - 9) / 14, 0, i < 3 ? 8.0f : -8.0f);
        NyPart &f = fine(c), &q = close(c);
        for (int j = 0; j < 4; ++j) box(f.of(NySkin::Planks), c + Vec3(0, .74f, -.30f + .2f * (float)j), Vec3(1.1f, .025f, .09f), kPlank);
        for (float z : { -.85f, .85f }) box(f.of(NySkin::Planks), c + Vec3(0, .44f, z), Vec3(1.1f, .025f, .13f), kPlank * .9f);
        for (float u : { -.8f, .8f }) for (float z : { -1.0f, 1.0f }) beam(f.of(NySkin::Wood), c + Vec3(u, 0, z * .75f), c + Vec3(u, .72f, z * .22f),
            .035f, kPlank * .8f);
        if (rnd(rng) < .6f) {
            const Vec3 cloth_ = kBright[dice(rng, 5)];
            for (int j = 0; j < 40; ++j) mat(q.of(NySkin::Plaster), c.x - 1.0f + .2f * (float)(j % 10), c.z - .39f + .195f * (float)(j / 10),
                c.x - .8f + .2f * (float)(j % 10), c.z - .195f + .195f * (float)(j / 10), .772f, (j + j / 10) & 1 ? cloth_ : kLineWhite);
            for (int j = 0; j < 5; ++j) { const Vec3 d = c + Vec3(pick(rng, -.9f, .9f), .772f, pick(rng, -.3f, .3f));
                lathe(q.of(NySkin::Plaster), d, { { .05f, 0 }, { .10f, .025f }, { .08f, .02f }, { 0, .012f } }, j & 1 ? kLineWhite : kBright[j], 8); }
        }
        k.out.solid(c + Y * .38f, Vec3(1.1f, .38f, .95f), Surface::Wood);
    }
    for (float u : { -5.0f, 5.0f }) {
        const Vec3 c = p(u, 0, 0);
        box(fine(c).of(NySkin::Brick), c + Y * .42f, Vec3(.85f, .42f, .45f), kBrickRed);
        box(fine(c).of(NySkin::Brick), c + Vec3(-.65f, 1.5f, 0), Vec3(.24f, .66f, .34f), kBrickRed);
        for (int j = 0; j < 9; ++j) bar(close(c).of(NySkin::Metal), c + Vec3(-.28f + .125f * (float)j, .89f, -.42f),
            c + Vec3(-.28f + .125f * (float)j, .89f, .42f), X * .012f, Y * .012f, kIron * 1.5f);
        box(close(c).glow, c + Vec3(.2f, .845f, 0), Vec3(.42f, .012f, .32f), Vec3(.75f, .20f, .04f));
        k.out.solid(c + Y * .8f, Vec3(.85f, .8f, .45f), Surface::Stone);
    }
    for (int i = 0; i < 2; ++i) {                  // strings of bulbs from pier to pier
        const float o = i ? 4.9f : -4.9f, w = half();
        for (int j = 0; j < 24; ++j) {
            auto at = [&](int n) { const float u = -1 + 2 * (float)n / 24, s = std::fabs(std::sin(HALF_PI * 3 * (u + 1)));
                return p(u * w, 4.4f - .8f * s, o); };
            const Vec3 a = at(j), e = at(j + 1);
            beam(close(a).of(NySkin::Ironwork), a, e, .008f, kIron);
            ball(fine(a).glow, a - Y * .07f, Vec3(.045f, .06f, .045f), j % 3 == 0 ? Vec3(1.0f, .35f, .15f) : j % 3 == 1 ? kWarm : Vec3(.35f, .75f,
                1.0f), 4, 6);
        }
        k.out.lamps.push_back({ p(0, 3.6f, o * .5f), kWarm, 120.0f, 13.0f, 80.0f, 0.0f });
    }
}

// East of the last street the houses come closer: two benches, and trees in tubs.
void Lot::nook() const {
    const float H = half() - 1.0f;
    ground(-H, H, -8.6f, 8.6f, NySkin::Pavement, Vec3(.40f, .37f, .32f));
    for (float u : { -.6f, 0.0f, .6f }) for (float o : { -6.6f, 6.6f }) {
        const Vec3 t = p(u * H, 0, o);
        lathe(fine(t).of(NySkin::Stone), t, { { .62f, 0 }, { .80f, .55f }, { .86f, .60f }, { .76f, .62f }, { .72f, .52f }, { 0, .52f } },
            kBright[(int)(u * 5 + 3)] * .9f, 12);
        k.out.trees.push_back({ t + Y * .5f, pick(rng, 2.8f, 3.6f), 1.0f, dice(rng, 1000) });
        k.out.solid(t + Y * .31f, Vec3(.72f, .31f, .72f), Surface::Stone);
    }
    seat(-.3f * H, .7f, 0); seat(.3f * H, -.7f, PI);
}

// Where the arch spans a street: a sign on the pier for tall lorries, bill posters' work, a lantern over each pavement.
void Lot::underStreet() const {
    uint32_t r = rng;
    for (float s : { -1.0f, 1.0f }) {
        const float x = s < 0 ? b.x0 : b.x1;
        const Vec3 out = X * -s;
        NyPart& c = close(Vec3(x - s, 0, kHighZ));
        for (int i = 0; i < 5; ++i) {
            const Vec3 a(x - s * .04f, 2.35f + pick(r, -.06f, .06f), kHighZ - 3.7f + 1.75f * (float)i);
            const Vec3 paper = kBright[dice(r, 7)] * pick(r, .7f, 1.1f), n = Z * (-s);
            block(c.of(NySkin::Plaster), a, Z * .72f, Y * .92f, X * .012f, paper);
            text(c.of(NySkin::Plaster), a + out * .02f + Y * .42f, out, .20f, kingspart::word({ "CIRCUS", "BOXING", "DANCE", "OPERA", "VOTE",
                "JAZZ" }, dice(r, 6)), kLineWhite);
            for (int j = 0; j < 4; ++j) strap(c.of(NySkin::Plaster), a + out * .02f + Y * (-.38f - .10f * (float)j) - n * .5f,
                a + out * .02f + Y * (-.38f - .10f * (float)j) + n * pick(r, 0, .5f), Y * .022f, kLineWhite * .9f);
            if (i & 1) ball(c.of(NySkin::Plaster), a + out * .015f + Y * .06f, Vec3(.012f, .26f, .30f), paper * .4f + kLineWhite * .35f, 5, 10);
            else hoop(c.of(NySkin::Plaster), a + out * .015f + Y * .06f, Z, Y, .24f, 0, TWO_PI, 12, X * .01f, .05f, kLineWhite * .8f);
        }
    }
}
} // namespace

void underArches(const std::vector<HighBay>& bays, Layers& k) {
    // Block by block from the bridge: what one passes going east. Everything by the houses' own hands, so no two blocks alike.
    using F = void (Lot::*)() const;
    static const F plan[9][5] = {
        { nullptr, nullptr, nullptr, nullptr, nullptr },
        { &Lot::carPark, &Lot::carPark, &Lot::mural, &Lot::boules, &Lot::allotments },
        { &Lot::handball, &Lot::allotments, &Lot::skate, &Lot::tables, &Lot::playYard },
        { &Lot::hoops, &Lot::playYard, &Lot::mural, &Lot::mason, &Lot::carPark },
        { &Lot::carPark, &Lot::pigeons, &Lot::allotments, &Lot::skate, &Lot::boules },
        { &Lot::boules, &Lot::tables, &Lot::handball, &Lot::allotments, &Lot::mason },
        { &Lot::skate, &Lot::hoops, &Lot::allotments, &Lot::pigeons, &Lot::mural },
        { &Lot::playYard, &Lot::mural, &Lot::allotments, &Lot::carPark, &Lot::tables },
        { &Lot::mason, &Lot::handball, &Lot::tables, &Lot::allotments, &Lot::hoops } };
    for (const HighBay& b : bays) {
        const Lot l{ b, k, seedAt(b.x0, 9, 6) };
        if (b.street) { l.underStreet(); continue; }
        if (b.block < 9) (l.*plan[b.block][std::min(b.n, 4)])();
        else if (b.n == 0) l.nook();                                 // east of the last street, between the ends of two rows
    }
}
} // namespace rail
} // namespace queenspart
} // namespace pm
