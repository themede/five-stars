// QueensElStation.cpp - a stop on the elevated line. From each pavement a roofed stair
// climbs beside the columns to a ticket house slung under the tracks; past the
// turnstiles a second one goes on to the platform: a deck of planks, a wind screen of
// boards and coloured glass, a timber canopy with a scalloped edge.
#include "QueensElKit.h"

namespace pm {
namespace queenspart {
namespace rail {
namespace {
constexpr float kCanopy = 24.0f, kLeanY = 12.75f, kFrontY = 13.36f;     // half its length; the roof's back edge and its front one
const Vec3 kBoards(.38f, .31f, .23f), kLamp(1.0f, .78f, .50f);
// Glass, a scheme for each station: rays, ground, jewel.
const Vec3 kGlass[queensel::kStations][3] = { { { .50f, .30f, .05f }, { .05f, .24f, .22f }, { .46f, .06f, .04f } }, { { .46f, .10f, .12f },
    { .42f, .36f, .20f }, { .06f, .12f, .36f } },
                                              { { .10f, .32f, .14f }, { .44f, .38f, .12f }, { .42f, .16f, .04f } }, { { .08f, .20f, .42f },
                                                  { .40f, .42f, .40f }, { .52f, .30f, .04f } },
                                              { { .34f, .10f, .30f }, { .08f, .28f, .30f }, { .52f, .36f, .06f } } };

struct Stop {
    const ElStop& s;
    Layers& k;
    float side;                                    // -1 the south pavement, +1 the north
    Vec3 p(float t, float y, float o) const { return Vec3(s.x + s.w * t, y, kElZ + side * o); }        // along the climb
    Vec3 q(float u, float y, float o) const { return Vec3(queensel::kStationX[s.i] + u, y, kElZ + side * o); }  // along the platform
    Vec3 up() const { return X * s.w; }
    Vec3 in() const { return Z * -side; }          // to the tracks
    NyPart& base(const Vec3& a) const { return k.base.at(a); }
    NyPart& fine(const Vec3& a) const { return k.fine.at(a); }
    NyPart& close(const Vec3& a) const { return k.close.at(a); }

    void fence(const Vec3& a, const Vec3& b, bool solid = true) const {
        railing(fine(a).of(NySkin::Enamel), a, b, 1.05f, 1.5f, kPaint, 2, .02f);
        const int n = std::max(1, (int)std::lround(length(b - a) / .17f));
        for (int i = 1; i < n; ++i) { const Vec3 c = lerp(a, b, (float)i / (float)n); strap(close(a).of(NySkin::Metal), c + Y * .06f, c + Y * .52f,
            normalizeSafe(b - a, X) * .009f, kPaintDark); }
        if (solid) slopeSolid(k.out, a, b, 1.05f);
    }
    // A flight's treads from (t, y): each a box that starts where the last one ends.
    void flight(float t, float y, int n, float rise) const {
        for (int i = 0; i < n; ++i) {
            const float top = y + rise * (float)(i + 1), a = t + kGoing * (float)i, e = a + kGoing;
            // a finger under the next, so that no gap opens between two boxes
            slabSolid(k.out, p(a, std::max(top - .34f, 0.0f), kStair0), p(e + .015f, top, kStair1), Surface::Wood);
            NyPart& f = fine(p(a, 0, kStair0));
            slab(f.of(NySkin::Wood), p(a - .025f, top - .045f, kStair0), p(e, top, kStair1), kBoards * (i & 1 ? 1.0f : 1.1f));
            facing(f.of(NySkin::Metal), up() * -1.0f, p(a, top - rise, kStair0), p(a, top - rise, kStair1), p(a, top - .045f, kStair1),
                p(a, top - .045f, kStair0), kPaintDark);
            facing(f.of(NySkin::Metal), up(), p(a + .01f, top - rise, kStair0), p(a + .01f, top - rise, kStair1), p(a + .01f, top - .045f, kStair1),
                p(a + .01f, top - .045f, kStair0), kPaintDark);
            slab(close(p(a, 0, kStair0)).of(NySkin::Metal), p(a - .03f, top - .012f, kStair0 + .1f), p(a + .03f, top + .006f, kStair1 - .1f),
                Vec3(.42f, .38f, .22f));
        }
    }
    // Both strings and railings of a flight or landing, and the little roof over it with its drops along the eaves.
    void cage(const Vec3& a, const Vec3& b, bool inner, bool roof) const {
        for (float o : { kStair0 - .07f, kStair1 + .07f }) {
            if (o < kStair1 && !inner) continue;
            const Vec3 at(0, 0, side * o), u = Vec3(a.x, a.y, kElZ) + at, v = Vec3(b.x, b.y, kElZ) + at;
            bar(base(u).of(NySkin::Enamel), u - Y * .06f, v - Y * .06f, Z * .035f, Y * .19f, kPaint);
            fence(u, v);
        }
        if (!roof) return;
        const float o0 = kStair0 - .20f, o1 = kStair1 + .20f, h = 2.50f, mid = .5f * (o0 + o1);
        auto at = [&](const Vec3& e, float o, float y) { return Vec3(e.x, e.y + y, kElZ + side * o); };
        SimpleMeshData &m = base(a).of(NySkin::Metal), &w = fine(a).of(NySkin::Wood);
        for (float d : { -1.0f, 1.0f }) {                              // a low ridge down the middle
            const float e = d < 0 ? o0 : o1;
            facing(m, Y + Z * (d * side * .2f), at(a, e, h), at(b, e, h), at(b, mid, h + .22f), at(a, mid, h + .22f), kEnamel * 1.6f);
            facing(w, -Y, at(a, e, h - .03f), at(b, e, h - .03f), at(b, mid, h + .19f), at(a, mid, h + .19f), kCream);
            const int n = std::max(2, (int)std::lround(lengthXZ(b - a) / .30f));
            for (int i = 0; i < n; ++i) {
                const Vec3 u = at(lerp(a, b, (float)i / (float)n), e, h), v = at(lerp(a, b, (float)(i + 1) / (float)n), e, h),
                    c = (u + v) * .5f - Y * .22f;
                for (float g : { 1.0f, -1.0f }) {
                    const Vec3 n_ = Z * (side * d * g), l = n_ * .008f;
                    facing(w, n_, u + l, v + l, lerp(v, c, .35f) - Y * .10f + l, lerp(u, c, .35f) - Y * .10f + l, kCream * (g > 0 ? 1.0f : .8f));
                    tri(w, n_, lerp(u, c, .35f) - Y * .10f + l, lerp(v, c, .35f) - Y * .10f + l, c + l, kCream * (g > 0 ? 1.0f : .8f));
                }
            }
        }
        const int posts = std::max(1, (int)std::lround(lengthXZ(b - a) / 2.4f));
        for (int i = 0; i <= posts; ++i)
            for (float o : { kStair0 - .07f, kStair1 + .07f }) {
                const Vec3 e = at(lerp(a, b, (float)i / (float)posts), o, 0);
                bar(fine(e).of(NySkin::Enamel), e + Y * 1.0f, e + Y * (h + .02f), X * .028f, Z * .028f, kPaint);
            }
    }
    // A floor outside the columns: planks, two joists, a post at each outer corner down to the pavement.
    void landing(float t0, float t1, float y, float o0) const {
        slabSolid(k.out, p(t0, y - .2f, o0), p(t1, y, kStair1 + .11f), Surface::Wood);
        slab(base(p(t0, 0, o0)).of(NySkin::Wood), p(t0, y - .07f, o0), p(t1, y, kStair1 + .11f), kBoards);
        for (float t : { t0 + .08f, t1 - .08f }) {
            SimpleMeshData& m = base(p(t, 0, o0)).of(NySkin::Metal);
            bar(m, p(t, y - .14f, o0), p(t, y - .14f, kStair1 + .11f), X * .06f, Y * .07f, kPaint);
            const Vec3 c = p(t, 0, kStair1 + .02f);
            bar(m, c + Y * .3f, c + Y * (y - .1f), X * .065f, Z * .065f, kPaint);
            hoop(m, p(t, y - .75f, kStair1 - .58f), Z * side, Y, .55f, 0, HALF_PI, 5, X * .03f, .022f, kPaint);
            box(base(c).of(NySkin::Stone), c + Y * .16f, Vec3(.15f, .16f, .15f), Vec3(.47f, .46f, .43f));
            k.out.solid(c + Y * (.5f * y - .1f), Vec3(.09f, .5f * y - .1f, .09f), Surface::Metal);
        }
    }
    void pendant(const Vec3& hook, float drop, bool light) const {
        NyPart& c = close(hook);
        const Vec3 at = hook - Y * drop;
        rod(c.of(NySkin::Metal), at + Y * .12f, hook, .012f, .012f, kPaintDark, 4);
        lathe(c.of(NySkin::Metal), at, { { .25f, 0 }, { .20f, .06f }, { .07f, .12f }, { .05f, .18f } }, kEnamel, 9);
        lathe(c.of(NySkin::Enamel), at, { { .18f, .058f }, { .245f, 0 } }, kWhite, 9);
        ball(c.glow, at - Y * .02f, Vec3(.085f, .10f, .085f), kLamp, 4, 7);
        if (light) k.out.lamps.push_back({ at - Y * .15f, Vec3(1.0f, .76f, .48f), 125.0f, 13.0f, 66.0f, 0.0f });
    }
    void board(const Vec3& c, const Vec3& out, float high, const char* words, float backing = .02f) const {
        const Vec3 r = cross(Y, out);
        const float w = .5f * textWidth(words, high) + .5f * high;
        block(fine(c).of(NySkin::Enamel), c, r * (w + .06f), Y * (high * .95f), out * backing, kCream);
        SimpleMeshData& m = fine(c).of(NySkin::Metal);
        const Vec3 f = c + out * (backing + .012f);
        facing(m, out, f - r * w - Y * (high * .85f), f + r * w - Y * (high * .85f), f + r * w + Y * (high * .85f), f - r * w + Y * (high * .85f),
            kEnamel);
        text(m, c + out * (backing + .026f) - Y * (.5f * high), out, high, words, kWhite);
    }

    void stairs() const;
    void platform() const;
    void screen(float u0, float u1, int first) const;
    void canopy() const;
    void trackSteps(float e) const;
};

void Stop::stairs() const {
    const float half = s.half, foot = s.footA(), rise = kMezzY / kRisesA, riseB = (kElFloorY - kMezzY) / kRisesB;
    const float rest = foot + 15 * kGoing, on = rest + kRest, yRest = 16 * rise;
    // ---- pavement to ticket house, with a wide tread half way to rest on ----
    flight(foot, 0, 15, rise);
    slabSolid(k.out, p(rest, yRest - .3f, kStair0), p(on + .015f, yRest, kStair1), Surface::Wood);
    slab(fine(p(rest, 0, kStair0)).of(NySkin::Wood), p(rest - .025f, yRest - .05f, kStair0), p(on, yRest, kStair1), kBoards);
    flight(on, yRest, kRisesA - 17, rise);
    cage(p(foot, 0, 0), p(rest, yRest, 0), true, true);
    cage(p(rest, yRest, 0), p(on, yRest, 0), true, true);
    cage(p(on, yRest, 0), p(-half, kMezzY, 0), true, true);
    // ---- the landing at its door; the one at the other door ----
    landing(-half, -half + kLanding, kMezzY, 6.98f);
    cage(p(-half, kMezzY, 0), p(-half + kLanding, kMezzY, 0), false, true);
    fence(p(-half + .03f, kMezzY, 7.1f), p(-half + .03f, kMezzY, kStair0 - .08f));
    fence(p(-half + kLanding - .03f, kMezzY, 7.1f), p(-half + kLanding - .03f, kMezzY, kStair1 + .05f));
    landing(half - kLanding, half, kMezzY, 6.98f);
    cage(p(half - kLanding, kMezzY, 0), p(half, kMezzY, 0), false, true);
    fence(p(half - .03f, kMezzY, 7.1f), p(half - .03f, kMezzY, kStair0 - .08f));
    fence(p(half - kLanding + .03f, kMezzY, 7.1f), p(half - kLanding + .03f, kMezzY, kStair1 + .05f));
    // ---- on to the platform ----
    const float top = s.topB();
    flight(half, kMezzY, kRisesB - 1, riseB);
    cage(p(half, kMezzY, 0), p(top, kElFloorY, 0), true, true);
    landing(top, top + 1.6f, kElFloorY, kBack - .02f);
    cage(p(top, kElFloorY, 0), p(top + 1.6f, kElFloorY, 0), false, true);
    fence(p(top + .03f, kElFloorY, kBack + .1f), p(top + .03f, kElFloorY, kStair0 - .08f));
    fence(p(top + 1.57f, kElFloorY, kBack + .1f), p(top + 1.57f, kElFloorY, kStair1 + .05f));

    // ---- what one sees from the pavement: two green globes, a board across ----
    for (float o : { kStair0 - .07f, kStair1 + .07f }) {
        const Vec3 at = p(foot - .12f, 0, o);
        NyPart& f = fine(at);
        lathe(f.of(NySkin::Metal), at, { { .10f, 0 }, { .10f, .25f }, { .055f, .34f }, { .055f, 2.9f }, { .09f, 2.96f }, { .05f, 3.02f },
            { .04f, 3.12f } }, kPaintDark, 8);
        ball(f.glow, at + Y * 3.30f, Vec3(.17f, .19f, .17f), Vec3(.18f, .85f, .42f), 6, 10);
        k.out.solid(at + Y * 1.5f, Vec3(.08f, 1.5f, .08f), Surface::Metal);
    }
    k.out.lamps.push_back({ p(foot - .4f, 2.40f, 9.0f), Vec3(1.0f, .80f, .55f), 110.0f, 11.0f, 70.0f, 0.0f });
    const Vec3 c = p(foot - .12f, 2.72f, .5f * (kStair0 + kStair1));
    const char* name = queensel::stationName(s.i);
    board(c, up() * -1.0f, std::min(.17f, 1.25f / (.95f * (float)std::strlen(name))), name);
    // ... and along its flank, for somebody across the avenue.
    const Vec3 flank = lerp(p(foot, 0, kStair1 + .12f), p(rest, yRest, kStair1 + .12f), .72f) + Y * .62f;
    board(flank, Z * side, .20f, "TRAINS");
}

// Boards to the hip, three lights of dark glass, and over them a sunrise in coloured glass.
void Stop::screen(float u0, float u1, int first) const {
    const int n = std::max(1, (int)std::lround((u1 - u0) / 2.4f));
    const float y = kElFloorY, o = kBack - .02f, w = (u1 - u0) / (float)n, dado = .95f, mid = 1.96f, top = 2.62f;
    slabSolid(k.out, q(u0, y, o - .05f), q(u1, y + top, o + .05f), Surface::Wood);
    slab(base(q(u0, 0, o)).of(NySkin::SignBoard), q(u0, y - .25f, o - .04f), q(u1, y + dado, o + .04f), kPaint);
    slab(base(q(u0, 0, o)).of(NySkin::Metal), q(u0, y + dado, o - .012f), q(u1, y + mid, o + .012f), Vec3(.075f, .10f, .105f));
    for (float v : { dado + .03f, mid, top }) slab(fine(q(u0, 0, o)).of(NySkin::Wood), q(u0, y + v - .035f, o - .06f),
        q(u1, y + v + .035f, o + .06f), kCream);
    const Vec3* glass = kGlass[s.i];
    for (int i = 0; i <= n; ++i) {
        const float u = u0 + w * (float)i;
        bar(fine(q(u, 0, o)).of(NySkin::SignBoard), q(u, y - .2f, o), q(u, y + top + .03f, o), X * .055f, Z * .075f, kCream);
        if (i == n) break;
        NyPart &f = fine(q(u, 0, o)), &c = close(q(u, 0, o));
        const float m = u + .5f * w;
        // Ray ends round the light, from its lower left over the top to its lower right.
        const float ends[7][2] = { { 0, 0 }, { 0, .62f }, { .24f, 1 }, { .5f, 1 }, { .76f, 1 }, { 1, .62f }, { 1, 0 } };
        for (float d : { -1.0f, 1.0f }) {
            const Vec3 out = Z * (side * d);
            auto at = [&](float a, float b, float off) { return q(u + .055f + (w - .11f) * a, y + lerpf(mid + .035f, top - .035f, b), o + d * off); };
            for (int j = 0; j < 6; ++j) tri(f.glow, out, at(.5f, 0, .012f), at(ends[j][0], ends[j][1], .012f), at(ends[j + 1][0], ends[j + 1][1],
                .012f), glass[(j + first + i) & 1]);
            for (int j = 0; j < 5; ++j) {                              // the sun itself
                const float a = PI * (float)j / 5.0f, b = PI * (float)(j + 1) / 5.0f;
                tri(f.glow, out, at(.5f, 0, .020f), at(.5f - .13f * std::cos(a), .42f * std::sin(a), .020f), at(.5f - .13f * std::cos(b),
                    .42f * std::sin(b), .020f), glass[2]);
            }
            for (int j = 1; j < 3; ++j) strap(c.of(NySkin::Wood), q(u + w * (float)j / 3.0f, y + dado, o + d * .03f), q(u + w * (float)j / 3.0f,
                y + mid, o + d * .03f), X * .022f, kCream);
            const Vec3 g = q(m, y + .5f * (dado + mid), o + d * .02f);  // a jewel in the middle light
            facing(c.of(NySkin::Metal), out, g - X * .16f, g - Y * .24f, g + X * .16f, g + Y * .24f, glass[(i + 1) % 3]);
            for (int j = 0; j < 8; ++j) strap(c.of(NySkin::Wood), q(u + w * ((float)j + .5f) / 8.0f, y + .05f, o + d * .048f),
                q(u + w * ((float)j + .5f) / 8.0f, y + dado - .03f, o + d * .048f), X * .008f, kPaintDark);
        }
    }
}

void Stop::canopy() const {
    const float o0 = 3.36f, o1 = 7.62f;
    auto roofY = [&](float o) { return lerpf(kFrontY, kLeanY, (o - o0) / (o1 - o0)); };
    for (float a = -kCanopy; a < kCanopy - .1f; a += 12.0f) {
        const float e = a + 12.0f;
        const Vec3 n = normalize(Vec3(0, o1 - o0, side * (kFrontY - kLeanY)));
        facing(base(q(a, 0, 5)).of(NySkin::Metal), n, q(a, kFrontY, o0), q(e, kFrontY, o0), q(e, kLeanY, o1), q(a, kLeanY, o1), kEnamel * 1.5f);
        facing(base(q(a, 0, 5)).of(NySkin::Wood), -n, q(a, kFrontY - .07f, o0), q(e, kFrontY - .07f, o0), q(e, kLeanY - .07f, o1),
            q(a, kLeanY - .07f, o1), kCream);
        for (float u = a + .75f; u < e; u += 1.5f) bar(close(q(u, 0, 5)).of(NySkin::Wood), q(u, roofY(o0) - .11f, o0), q(u, roofY(o1) - .11f, o1),
            X * .03f, Y * .045f, kCream * .8f);
        for (float o : { o0, 5.4f, o1 }) bar(base(q(a, 0, 5)).of(NySkin::Wood), q(a, roofY(o) - .10f, o), q(e, roofY(o) - .10f, o), Z * .05f,
            Y * .10f, kPaint);
        bar(fine(q(a, 0, 5)).of(NySkin::Metal), q(a, kLeanY + .02f, o1 + .07f), q(e, kLeanY + .02f, o1 + .07f), Z * .06f, Y * .05f, kPaintDark);
    }
    for (float u : { -kCanopy, kCanopy }) for (float d : { -1.0f, 1.0f })
        facing(base(q(u, 0, 5)).of(NySkin::Wood), X * d, q(u + .02f * d, kFrontY - .3f, o0), q(u + .02f * d, kFrontY, o0), q(u + .02f * d, kLeanY,
            o1), q(u + .02f * d, kLeanY - .3f, o1), kPaint);
    // The scallops: a board with a round tongue every hand and a half, a pierced heart in each.
    for (int i = 0; i < 150; ++i) {
        const float a = -kCanopy + .32f * (float)i, r = .15f, y = kFrontY - .19f;
        NyPart& f = fine(q(a, 0, o0));
        for (float d : { -1.0f, 1.0f }) {
            const Vec3 out = Z * (side * d);
            auto at = [&](float u, float v) { return q(a + .16f + u, y + v, o0 - .06f + d * .015f); };
            facing(f.of(NySkin::SignBoard), out, at(-.16f, 0), at(.16f, 0), at(.16f, .20f), at(-.16f, .20f), kCream);
            for (int j = 0; j < 4; ++j) {
                const float b = PI * (float)j / 4.0f, c = PI * (float)(j + 1) / 4.0f;
                tri(f.of(NySkin::SignBoard), out, at(0, 0), at(-r * std::cos(b), -r * std::sin(b)), at(-r * std::cos(c), -r * std::sin(c)), kCream);
            }
            const Vec3 c = at(0, -.02f) + out * .012f;
            facing(close(q(a, 0, o0)).of(NySkin::Wood), out, c - X * .035f, c - Y * .05f, c + X * .035f, c + Y * .05f, kOxblood);
        }
    }
    for (int i = 0; i <= 10; ++i) {                                    // brackets off the back posts, a ring in each corner
        const float u = -kCanopy + 4.8f * (float)i, uu = clampf(u, -kCanopy + .1f, kCanopy - .1f);
        SimpleMeshData& f = fine(q(uu, 0, 7)).of(NySkin::Metal);
        bar(f, q(uu, kElFloorY + 2.5f, kBack - .10f), q(uu, kLeanY + .02f, kBack - .10f), X * .05f, Z * .05f, kPaint);
        hoop(f, q(uu, 11.72f, 5.70f), Z * side, Y, 1.44f, .06f, HALF_PI * .86f, 7, X * .032f, .03f, kPaint);
        hoop(f, q(uu, 12.56f, 6.86f), Z * side, Y, .17f, 0, TWO_PI, 7, X * .02f, .016f, kPaint);
    }
    for (float u : { -20.0f, -13.0f, -6.5f, .8f, 7.5f, 14.0f, 20.0f }) pendant(q(u, roofY(5.0f) - .1f, 5.0f), .62f,
        u == -13.0f || u == .8f || u == 14.0f);
    // The clock, its two faces along the platform. The hands are elTrains' business.
    const Vec3 c = elClock(s.i, side);
    NyPart& f = fine(c);
    rod(f.of(NySkin::Metal), c + Y * .3f, Vec3(c.x, roofY(5.3f) - .05f, c.z), .02f, .02f, kPaintDark, 5);
    rod(f.of(NySkin::Metal), c - X * .085f, c + X * .085f, .33f, .33f, kPaintDark, 18);
    for (float d : { -1.0f, 1.0f }) {
        rod(f.glow, c + X * (d * .08f), c + X * (d * .096f), .29f, .29f, Vec3(.80f, .76f, .62f), 18);
        for (int i = 0; i < 12; ++i) {
            const Vec3 r = Y * std::cos(TWO_PI * (float)i / 12.0f) + Z * std::sin(TWO_PI * (float)i / 12.0f);
            strap(close(c).of(NySkin::Metal), c + X * (d * .103f) + r * .21f, c + X * (d * .103f) + r * .26f, cross(X, r) * (i % 3 ? .007f : .014f),
                kIron);
        }
    }
}

void Stop::platform() const {
    const float L = queensel::kPlatformHalf, y = kElFloorY;
    const char* name = queensel::stationName(s.i);
    slabSolid(k.out, q(-L, y - .24f, kEdge), q(L, y, kBack + .06f), Surface::Wood);
    for (float a = -L; a < L - .1f; a += 20.5f) {
        slab(base(q(a, 0, 5)).of(NySkin::Wood), q(a, y - .12f, kEdge), q(a + 20.5f, y, kBack + .06f), kBoards);
        for (float o : { kEdge + .15f, 5.3f, kBack - .12f }) bar(base(q(a, 0, 5)).of(NySkin::Metal), q(a, y - .30f, o), q(a + 20.5f, y - .30f, o),
            Z * .05f, Y * .18f, kPaintDark);
        slab(fine(q(a, 0, 4)).of(NySkin::Wood), q(a, y - .02f, kEdge - .01f), q(a + 20.5f, y + .014f, kEdge + .52f), Vec3(.60f, .46f, .08f));
        for (int i = 0; i < 9; ++i) slab(close(q(a, 0, 5)).of(NySkin::Wood), q(a, y - .01f, kEdge + .60f + .36f * (float)i), q(a + 20.5f, y + .006f,
            kEdge + .61f + .36f * (float)i), kBoards * .45f);
    }
    // Held up over the side girders: a post, a beam and a brace every four metres.
    for (float u = -L + 1; u < L; u += 4.0f) {
        SimpleMeshData &m = base(q(u, 0, 5)).of(NySkin::Metal), &f = fine(q(u, 0, 5)).of(NySkin::Metal);
        bar(m, q(u, 9.56f, kEdge + .1f), q(u, 9.56f, kBack), X * .05f, Y * .07f, kPaint);
        bar(m, q(u, 8.80f, kFascia), q(u, 9.52f, kFascia), X * .05f, Z * .05f, kPaint);
        bar(f, q(u, 8.72f, kFascia + .05f), q(u, 9.50f, kBack - .12f), X * .035f, normalize(Vec3(0, 1, -side * .28f)) * .035f, kPaint);
    }
    // ---- the back: glass under the canopy, railings past it, a gap where the stair comes in ----
    const float d0 = s.x - queensel::kStationX[s.i] + s.w * (s.topB() + .12f), d1 = d0 + s.w * 1.36f, a = std::min(d0, d1), b = std::max(d0, d1);
    screen(-kCanopy, a, 0);
    screen(b, kCanopy, 1);
    slab(fine(q(a, 0, 7)).of(NySkin::SignBoard), q(a, y + 2.36f, kBack - .08f), q(b, y + 2.65f, kBack + .04f), kCream);
    text(close(q(a, 0, 7)).of(NySkin::Metal), q(.5f * (a + b), y + 2.43f, kBack - .10f), in(), .13f, "TO STREET", kOxblood);
    for (float e : { -1.0f, 1.0f }) {
        fence(q(e * kCanopy, y, kBack - .02f), q(e * (L - .04f), y, kBack - .02f));
        fence(q(e * (L - .04f), y, kEdge + 1.1f), q(e * (L - .04f), y, kBack - .02f));
        // Steps for the track walkers at either end; a chain and a board to say who may.
        trackSteps(e);
        const Vec3 post = q(e * 33.0f, y, kBack - .22f);
        for (float g : { -1.35f, 1.35f }) rod(fine(post).of(NySkin::Metal), post + X * g, post + X * g + Y * 2.7f, .045f, .04f, kPaintDark, 7);
        board(post + Y * 2.3f, in(), .24f, name);
        board(post + Y * 2.3f - in() * .06f, in() * -1.0f, .24f, name);
        rod(fine(post).of(NySkin::Metal), post + Y * 2.7f, post + Y * 3.5f, .04f, .035f, kPaintDark, 6);
        pendant(post + Y * 3.5f + in() * .8f, .25f, true);
        beam(fine(post).of(NySkin::Metal), post + Y * 3.5f, post + Y * 3.5f + in() * .85f, .02f, kPaintDark);
    }
    for (float u : { -16.8f, 1.2f, 17.0f }) if (u < a - 2 || u > b + 2) board(q(u, y + 1.62f, kBack - .11f), in(), .20f, name);
    // ---- where one waits ----
    const float yaw = side > 0 ? PI : 0.0f;
    for (float u : { -21.0f, -11.0f, 6.0f, 21.5f }) {
        if (u > a - 1.4f && u < b + 1.4f) continue;
        bench(k.out, close(q(u, 0, 6)), q(u, y, kBack - .55f), yaw, Vec3(.40f, .24f, .13f), kPaintDark);
        place(k.out, NyUse::Seat, q(u + .4f, y, kBack - .95f), "a platform bench", yaw, 0, 1.0f);
    }
    uint32_t r = seedAt(s.x, side, 3);
    for (float u : { -14.2f, 9.6f }) {                                 // litter bins of slats
        if (u > a - .8f && u < b + .8f) continue;
        const Vec3 c = q(u, y, kBack - .42f);
        lathe(close(c).of(NySkin::Metal), c, { { .22f, .02f }, { .25f, .72f }, { .28f, .74f }, { .27f, .79f }, { .20f, .79f } }, kEnamel * 1.8f, 10);
        k.out.solid(c + Y * .4f, Vec3(.22f, .4f, .22f), Surface::Metal);
    }
    {   // A machine that sold gum for a cent and still stands there; a list of trains in a frame.
        const float u = a > 4 || b < 2 ? 3.4f : -3.4f;
        const Vec3 c = q(u, y, kBack - .30f);
        NyPart& f = close(c);
        box(f.of(NySkin::Metal), c + Y * .75f, Vec3(.20f, .75f, .15f), kOxblood * 1.4f);
        for (int i = 0; i < 4; ++i) box(f.of(NySkin::Metal), c + Vec3(-.12f + .08f * (float)i, 1.05f, 0) + in() * .15f, Vec3(.028f, .28f, .02f),
            kGlass[i][i % 3] * 1.3f);
        ball(f.of(NySkin::Metal), c + Y * .55f + in() * .17f, Vec3(.05f, .05f, .03f), Vec3(.55f, .45f, .20f), 4, 7);
        k.out.solid(c + Y * .75f, Vec3(.20f, .75f, .15f), Surface::Metal);
        const Vec3 b_ = q(u - 1.7f, y + 1.5f, kBack - .10f);
        block(f.of(NySkin::Wood), b_, X * .42f, Y * .55f, Z * .02f, kOxblood);
        facing(f.of(NySkin::Plaster), in(), b_ + in() * .03f - X * .36f - Y * .49f, b_ + in() * .03f + X * .36f - Y * .49f,
            b_ + in() * .03f + X * .36f + Y * .49f, b_ + in() * .03f - X * .36f + Y * .49f, Vec3(.66f, .63f, .54f));
        for (int i = 0; i < 13; ++i) { const Vec3 l = b_ + in() * .045f + Y * (.36f - .06f * (float)i); strap(f.of(NySkin::Metal), l - X * .30f,
            l + X * pick(r, .02f, .30f), Y * .008f, kIron); }
        text(f.of(NySkin::Metal), b_ + in() * .045f + Y * .41f, in(), .06f, "TRAINS EVERY 3 MIN", kOxblood);
        place(k.out, NyUse::Look, q(u - 1.7f, y, kBack - .95f), "Meridian Avenue Line: every three minutes, all day", side > 0 ? 0.0f : PI);
    }
}

// Seven steps from the footway up to a platform's end.
void Stop::trackSteps(float e) const {
    const float L = queensel::kPlatformHalf, y = kElFloorY, foot = kTieTop, run = 7 * .27f;
    nykit::stairs(k.out, fine(q(e * L, 0, 4)).of(NySkin::Wood), q(e * (L + run), foot, kEdge + .55f), X * -e, .9f, y - foot, run, 7, kBoards, 8.5f,
        Surface::Wood);
    const Vec3 c = q(e * (L - .04f), y + .8f, kEdge + .55f);
    beam(close(c).of(NySkin::Metal), c + in() * .5f, c - in() * .5f, .012f, kRust);
    for (float d : { -1.0f, 1.0f }) {
        const Vec3 b = c + X * (d * .02f) - Y * .12f;
        facing(close(c).of(NySkin::Metal), X * d, b - Z * .30f - Y * .12f, b + Z * .30f - Y * .12f, b + Z * .30f + Y * .12f, b - Z * .30f + Y * .12f,
            kWhite);
        text(close(c).of(NySkin::Metal), b + X * (d * .012f) - Y * .03f, X * d, .07f, "STAFF ONLY", kOxblood * 1.4f);
    }
}
} // namespace

// The ticket house, across the avenue under the tracks: boards, windows with coloured heads, a booth
// in the middle, turnstiles either side of it, and doors at both ends of both long walls.
static void ticketHouse(const ElStop& s, Layers& k) {
    const float y = kMezzY, H = s.half, W = 7.0f, high = kMezzTop - y;
    const Vec3 mid(s.x, 0, kElZ);
    auto p = [&](float t, float u, float o) { return Vec3(s.x + s.w * t, y + u, kElZ + o); };
    NyPart &b = k.base.at(mid), &f = k.fine.at(mid), &c = k.close.at(mid);
    SimpleMeshData &w = b.of(NySkin::Wood), &m = c.of(NySkin::Metal);
    // ---- floor, ceiling, the beams it hangs from ----
    slabSolid(k.out, p(-H, -.2f, -W), p(H, 0, W), Surface::Wood);
    slab(w, p(-H, -.2f, -W), p(H, 0, W), Vec3(.34f, .30f, .25f));
    slabSolid(k.out, p(-H, high - .02f, -W), p(H, high + .09f, W), Surface::Wood);
    slab(w, p(-H, high - .02f, -W - .15f), p(H, high + .05f, W + .15f), kCream);
    for (int i = 0; i < 7; ++i) for (int j = 0; j < 14; ++j)           // a chequered floor, worn pale by the turnstiles
        if ((i + j) & 1) mat(f.of(NySkin::Stone), std::min(p(-H + 2 * H * (float)i / 7, 0, 0).x, p(-H + 2 * H * (float)(i + 1) / 7, 0, 0).x) + .01f,
            kElZ - W + .1f + .985f * (float)j,
                             std::max(p(-H + 2 * H * (float)i / 7, 0, 0).x, p(-H + 2 * H * (float)(i + 1) / 7, 0, 0).x) - .01f,
                                 kElZ - W + .1f + .985f * (float)(j + 1), y + .008f, i == 3 || i == 4 ? Vec3(.46f, .44f, .39f) : Vec3(.40f, .36f,
                                 .30f));
    // ---- walls: windows are holes, as wide as the boards between them ----
    auto span = [&](float t0, float t1) { const float a = H + s.w * t0, e = H + s.w * t1; return Hole{ std::min(a, e), std::max(a, e), 0, 0 }; };
    auto dress = [&](const Vec3& at, const Vec3& r, const Hole& h, bool door) {
        const Vec3 n = cross(r, Y);
        for (float x : { h.x0, h.x1 }) block(f.of(NySkin::Wood), at + r * x + Y * (.5f * (h.y0 + h.y1)), r * .045f, Y * (.5f * (h.y1 - h.y0) + .05f),
            n * .085f, kCream);
        block(f.of(NySkin::SignBoard), at + r * (.5f * (h.x0 + h.x1)) + Y * (h.y1 + .02f), r * (.5f * (h.x1 - h.x0) + .10f), Y * .055f, n * .10f, kCream);
        if (door) return;
        block(f.of(NySkin::SignBoard), at + r * (.5f * (h.x0 + h.x1)) + Y * (h.y0 - .02f), r * (.5f * (h.x1 - h.x0) + .10f), Y * .04f, n * .13f, kCream);
        const int cols = std::max(2, (int)std::lround((h.x1 - h.x0) / .55f));
        const float bar_ = h.y1 - .30f;
        for (int i = 1; i < cols; ++i) block(c.of(NySkin::Wood), at + r * lerpf(h.x0, h.x1, (float)i / (float)cols) + Y * (.5f * (h.y0 + h.y1)),
            r * .018f, Y * (.5f * (h.y1 - h.y0)), n * .03f, kCream);
        block(c.of(NySkin::SignBoard), at + r * (.5f * (h.x0 + h.x1)) + Y * bar_, r * (.5f * (h.x1 - h.x0)), Y * .018f, n * .028f, kCream);
        for (int i = 0; i < cols; ++i) for (float d : { -1.0f, 1.0f }) {
            const Vec3 a = at + r * (lerpf(h.x0, h.x1, (float)i / (float)cols) + .02f) + n * (d * .006f),
                e = at + r * (lerpf(h.x0, h.x1, (float)(i + 1) / (float)cols) - .02f) + n * (d * .006f);
            facing(f.glow, n * d, a + Y * (bar_ + .02f), e + Y * (bar_ + .02f), e + Y * h.y1, a + Y * h.y1, kGlass[s.i][i % 3] * .8f);
        }
    };
    for (float o : { -1.0f, 1.0f }) {
        const Vec3 at(s.x - H, y, kElZ + o * W);
        std::vector<Hole> holes{ span(-H + .42f, -H + 1.62f), span(H - 1.62f, H - .42f), span(-H + 2.5f, -.6f), span(.6f, H - 2.5f) };
        for (size_t i = 0; i < 4; ++i) { holes[i].y0 = i < 2 ? 0.0f : .95f; holes[i].y1 = i < 2 ? 2.05f : 1.98f; }
        for (size_t i = 0; i < 4; ++i) dress(at, X, holes[i], i < 2);
        std::sort(holes.begin(), holes.end(), [](const Hole& a, const Hole& e) { return a.x0 < e.x0; });
        wall(k.out, w, at, X, 2 * H, high - .02f, .11f, holes, kPaint, Surface::Wood);
        const Vec3 out = Z * o;
        text(f.of(NySkin::Enamel), Vec3(s.x, y + .34f, kElZ + o * (W + .07f)), out, .34f, queensel::stationName(s.i), kCream);
        const Vec3 start(o < 0 ? s.x - H + .055f : s.x + H - .055f, y, kElZ - W + .055f);
        std::vector<Hole> side{ { .7f, 3.1f, .95f, 1.98f }, { 4.0f, 6.4f, .95f, 1.98f }, { 7.5f, 9.9f, .95f, 1.98f }, { 10.8f, 13.2f, .95f, 1.98f } };
        for (const Hole& h : side) dress(start, Z, h, false);
        wall(k.out, w, start, Z, 2 * W - .11f, high - .02f, .11f, side, kPaint, Surface::Wood);
    }
    // ---- the booth and its clerk's window, lit ----
    const float t0 = -.5f, t1 = 1.9f, bw = 1.65f;
    slabSolid(k.out, p(t0, 0, -bw), p(t1, 2.2f, bw), Surface::Wood);
    slab(f.of(NySkin::Wood), p(t0, 0, -bw), p(t1, 1.02f, bw), kOxblood);
    slab(f.of(NySkin::SignBoard), p(t0 - .16f, 1.02f, -bw - .1f), p(t1, 1.07f, bw + .1f), kCream);
    slab(f.of(NySkin::Wood), p(t0 - .06f, 1.98f, -bw - .06f), p(t1, 2.2f, bw + .06f), kOxblood);
    slab(f.glow, p(t0 + .04f, 1.07f, -bw + .04f), p(t1 - .04f, 1.98f, bw - .04f), Vec3(.62f, .47f, .26f));
    for (int i = 0; i <= 6; ++i) for (float t : { t0 + .02f, t1 - .02f }) bar(c.of(NySkin::Wood),
        p(t, 1.05f, lerpf(-bw + .02f, bw - .02f, (float)i / 6)), p(t, 2.0f, lerpf(-bw + .02f, bw - .02f, (float)i / 6)), X * .022f, Z * .022f,
        kCream);
    for (int i = 0; i < 9; ++i) bar(m, p(t0 - .01f, 1.07f, -.36f + .09f * (float)i), p(t0 - .01f, 1.62f, -.36f + .09f * (float)i), X * .006f,
        Z * .006f, Vec3(.55f, .45f, .20f));
    text(m, p(t0 - .075f, 2.04f, 0), X * -s.w, .10f, "TOKENS", kCream);
    // ---- turnstiles: a box of oak and three arms each; a gate beyond, shut ----
    for (float o : { -1.0f, 1.0f }) {
        for (int i = 0; i < 4; ++i) {
            const float z = o * (1.90f + 1.17f * (float)i);
            slabSolid(k.out, p(.2f, 0, z - .13f), p(1.3f, 1.0f, z + .13f), Surface::Wood);
            slab(f.of(NySkin::Wood), p(.2f, 0, z - .13f), p(1.3f, .94f, z + .13f), Vec3(.34f, .19f, .10f));
            slab(c.of(NySkin::Metal), p(.18f, .94f, z - .145f), p(1.32f, 1.0f, z + .145f), Vec3(.50f, .42f, .20f));
            if (i == 3) continue;
            const Vec3 hub = p(.75f, .84f, z + o * .16f);
            for (int j = 0; j < 3; ++j) {
                const float a = TWO_PI * (float)j / 3 + .3f;
                rod(m, hub, hub + normalize(Vec3(s.w * .75f * std::cos(a), .75f * std::sin(a), o * .62f)) * .62f, .018f, .018f,
                    Vec3(.56f, .56f, .55f), 6);
            }
        }
        const Vec3 a = p(.75f, 0, o * 5.55f), e = p(.75f, 0, o * (W - .06f));
        railing(f.of(NySkin::Metal), a, e, 1.1f, .30f, kPaintDark, 3);
        slopeSolid(k.out, a, e, 1.1f);
        // ---- a bench, a radiator and the map, on the way in ----
        const Vec3 seat = p(-H + 3.6f, 0, o * (W - .50f));
        bench(k.out, c, seat, o > 0 ? PI : 0.0f, Vec3(.42f, .25f, .13f), kPaintDark);
        for (int i = 0; i < 8; ++i) box(m, p(2.6f + .11f * (float)i, .42f, o * (W - .16f)), Vec3(.04f, .32f, .07f), Vec3(.48f, .47f, .42f));
        const Vec3 lamp = p(-H * .45f, high - .03f, o * 3.6f), other = p(H * .5f, high - .03f, o * 3.6f);
        for (const Vec3& l : { lamp, other }) {
            lathe(m, l - Y * .12f, { { .24f, 0 }, { .10f, .10f }, { .05f, .12f } }, kEnamel, 10);
            ball(c.glow, l - Y * .13f, Vec3(.12f, .08f, .12f), kLamp, 4, 8);
        }
        roomLamp(k.out, lamp - Y * .3f, kLamp, 75.0f, 10.0f);
    }
    {   // The line on the end wall: a green band, five stops, a red ring round this one.
        const float t = -H + .13f, d = s.w;
        const Vec3 at = p(t, 1.45f, 0), out = X * d, r = Z * -d;
        block(m, at, r * .42f, Y * .46f, out * .015f, kOxblood);
        facing(m, out, at + out * .02f - r * .38f - Y * .42f, at + out * .02f + r * .38f - Y * .42f, at + out * .02f + r * .38f + Y * .42f,
            at + out * .02f - r * .38f + Y * .42f, Vec3(.68f, .65f, .56f));
        strap(m, at + out * .03f - Y * .34f, at + out * .03f + Y * .34f, r * .02f, Vec3(.08f, .34f, .26f));
        for (int i = 0; i < queensel::kStations; ++i) {
            const Vec3 q = at + out * .036f + Y * (.30f - .15f * (float)i);
            rod(m, q, q + out * .006f, i == s.i ? .038f : .024f, i == s.i ? .038f : .024f, i == s.i ? Vec3(.60f, .06f, .04f) : kIron, 10);
            text(m, q + r * .20f - Y * .02f, out, .034f, queensel::stationName(i), kIron);
        }
        place(k.out, NyUse::Look, p(-H + .9f, 0, 0), "The Meridian Avenue Line, Gantry St to Pavilion St", d > 0 ? -HALF_PI : HALF_PI);
    }
    char name[32];
    std::snprintf(name, sizeof(name), "%s ticket house", queensel::stationName(s.i));
    room(k.out, Vec3(s.x - H + .1f, y, kElZ - W + .1f), Vec3(s.x + H - .1f, y + high - .02f, kElZ + W - .1f), name, .34f, .40f);
}

void elStation(const ElStop& s, Layers& k) {
    ticketHouse(s, k);
    for (float side : { -1.0f, 1.0f }) {
        const Stop st{ s, k, side };
        st.stairs();
        st.platform();
        st.canopy();
    }
}
} // namespace rail
} // namespace queenspart
} // namespace pm
