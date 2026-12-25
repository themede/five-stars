// CityScreensGoods.cpp - watches, tyres, telephones, flights: things to want on the way home.
#include "CityScreensShow.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityscreen {
namespace {

void watch(const Scene& s) {                                        // it tells the right time: people set theirs by it
    Canvas& c = s.c;
    c.fill(Paint::round(hex(0x2A2D38), hex(0x07080C), { c.W() * .4f, c.H() * .4f }, 1.1f));
    const float x = c.W() * (c.tall() ? .5f : .30f), y = c.H() * (c.tall() ? .36f : .5f), r = c.tall() ? .36f : .37f;
    const Vec3 gold = hex(0xD8B063);
    for (float e : { -1.0f, 1.0f }) c.poly({ { x - r * .45f, y + e * r * .8f }, { x + r * .45f, y + e * r * .8f },
        { x + r * .36f, y + e * r * 2.2f }, { x - r * .36f, y + e * r * 2.2f } }, hex(0x5A3320));
    c.rect(x + r * .98f, y - .035f, .05f, .07f, gold);
    c.disc(x, y, r * 1.08f, Paint::slope(hex(0xF6DFA6), hex(0x7A5A24), { x - r, y - r }, { x + r, y + r })); c.disc(x, y, r * .97f, hex(0x0D1B2A));
    for (int i = 0; i < 60; ++i) {
        const float a = TWO_PI * (float)i / 60.0f, o = r * .91f, u = r * (i % 5 ? .87f : i % 15 ? .76f : .70f);
        c.line({ { x + std::sin(a) * o, y - std::cos(a) * o }, { x + std::sin(a) * u, y - std::cos(a) * u } }, i % 5 ? .004f : .015f, gold);
    }
    c.text("OSTRADA", x, y - r * .36f, r * .115f, Look::Didone, gold);
    const float h = s.feed.hour, small = y + r * .42f;
    c.ring(x, small, r * .19f, .004f, gold); const float sec = std::fmod(s.t * 3, TWO_PI);
    c.line({ { x, small }, { x + std::sin(sec) * r * .16f, small - std::cos(sec) * r * .16f } }, .006f, gold);
    auto hand = [&](float turn, float reach, float thick, const Vec3& col) { const float a = TWO_PI * turn;
        c.line({ { x - std::sin(a) * r * .14f, y + std::cos(a) * r * .14f }, { x + std::sin(a) * reach * r, y - std::cos(a) * reach * r } }, thick,
        col); };
    hand(h / 12, .50f, .024f, hex(0xF3E9D2)); hand(h, .76f, .016f, hex(0xF3E9D2));
    hand(std::fmod(s.t, 60.0f) / 60.0f + s.ss() / 60.0f, .84f, .006f, hex(0xE24A3A));
    c.disc(x, y, .02f, gold);
    const float glint = std::fmod(s.t, 4.0f) - 1;
    if (glint > 0 && glint < 1) c.line({ { x - r + 2 * r * glint, y - r * .7f }, { x - r * 1.3f + 2 * r * glint, y + r * .7f } }, .05f,
        Paint(Vec3(1, 1, 1), .10f).lit());
    lockup(c, c.W() * (c.tall() ? .5f : .76f), c.H() * (c.tall() ? .80f : .5f), c.tall() ? .84f : .68f, "OSTRADA", "THE HOUR IS YOURS", Look::Didone,
        hex(0xF0DDB0), s.in(.8f, 1));
}

void tyres(const Scene& s) {
    Canvas& c = s.c;
    c.fill(hex(0xF2B705));
    const float road = c.H() * .80f, r = c.tall() ? .34f : .33f, x = c.W() * (c.tall() ? .5f : .28f), y = road - r;
    c.rect(0, road, c.W(), c.H() - road, hex(0x26262A));
    for (int i = -1; i < 9; ++i) c.rect(((float)i - std::fmod(s.t * 2.2f, 1.0f)) * .34f + .2f, road + .09f, .18f, .025f, hex(0xF2B705));
    for (int i = 0; i < 6; ++i) { const float q = std::fmod(spread(i) + s.t * 1.4f, 1.0f);
        c.line({ { c.W() * (1 - q), road - .06f - .7f * spread(i + 5) }, { c.W() * (1 - q) + .22f, road - .06f - .7f * spread(i + 5) } }, .009f,
        Paint(Vec3(1, 1, 1), .55f)); }
    auto h = c.turned(x, y + .006f * std::sin(s.t * 31), s.t * 7);
    c.disc(0, 0, r, hex(0x18181B));
    for (int i = 0; i < 30; ++i) { const float a = TWO_PI * (float)i / 30.0f;
        c.line({ { std::cos(a) * r * .985f, std::sin(a) * r * .985f }, { std::cos(a + .09f) * r * .84f, std::sin(a + .09f) * r * .84f } }, .013f,
        hex(0x3A3A40)); }
    c.ring(0, 0, r * .70f, .007f, hex(0xE8E8E8));
    c.disc(0, 0, r * .60f, hex(0xB9BFC6)); c.disc(0, 0, r * .52f, hex(0x5A6068));
    for (int i = 0; i < 5; ++i) { const float a = TWO_PI * (float)i / 5.0f;
        c.poly({ { std::cos(a - .22f) * r * .16f, std::sin(a - .22f) * r * .16f }, { std::cos(a + .22f) * r * .16f, std::sin(a + .22f) * r * .16f },
        { std::cos(a + .14f) * r * .56f, std::sin(a + .14f) * r * .56f }, { std::cos(a - .14f) * r * .56f, std::sin(a - .14f) * r * .56f } },
        hex(0xDDE2E6)); }
    c.disc(0, 0, r * .15f, hex(0x2A2D31));
    h.back();
    lockup(c, c.W() * (c.tall() ? .5f : .72f), c.H() * (c.tall() ? .17f : .36f), c.tall() ? .88f : .86f, "ZEFFRO", "TIRES THAT HOLD", Look::Heavy,
        hex(0x141416), s.in(.3f));
}

void telephone(const Scene& s) {
    Canvas& c = s.c;
    const Vec3 a = hex(0x5B3DF5), b = hex(0xF54EA2);
    c.fill(Paint::slope(a, b, { 0, 0 }, { c.W(), c.H() }));
    const float x = c.W() * (c.tall() ? .5f : .30f), y = c.H() * (c.tall() ? .42f : .52f), h = c.tall() ? .92f : .86f, w = h * .48f;
    auto t = c.turned(x, y + .02f * std::sin(s.t * 1.2f), -.10f + .04f * std::sin(s.t * .7f), swing(s.in(0, .6f)));
    c.pill(-w * .5f + .03f, -h * .5f + .04f, w, h, .07f, Paint(Vec3(0, 0, 0), .25f));
    c.pill(-w * .5f, -h * .5f, w, h, .07f, hex(0x0E0E14));
    c.pill(-w * .5f + .02f, -h * .5f + .02f, w - .04f, h - .04f, .055f, Paint::slope(hex(0x101B3A), hex(0x2B4C9B), { 0, -h * .5f }, { 0, h * .5f }));
    c.text(clockText(s.feed.hour, true), 0, -h * .27f, .085f, Look::Light, Vec3(1, 1, 1));
    static const char* const said[4] = { "WHERE ARE YOU", "ON THE BRIDGE", "WHICH ONE", "LOOK UP" };
    for (int i = 0; i < 4; ++i) {                                   // four messages come in, left and right
        const float in = bounce(s.in(1.0f + 1.1f * (float)i, .35f));
        if (in <= .01f) continue;
        const bool mine = (i & 1) != 0;
        const float bw = w * .66f, by = -h * .20f + .125f * (float)i, bx = mine ? w * .5f - .035f - bw : -w * .5f + .035f;
        auto p = c.turned(bx + (mine ? bw : 0), by, 0, in);
        c.pill(mine ? -bw : 0, 0, bw, .095f, .04f, mine ? b : hex(0xE9ECF5));
        c.text(said[i], mine ? -bw * .5f : bw * .5f, .063f, signtype::fit(said[i], signtype::face(Look::Grotesk), bw * .86f, .040f), Look::Grotesk,
            mine ? Vec3(1, 1, 1) : hex(0x20243A));
    }
    c.pill(-.05f, -h * .5f + .035f, .10f, .016f, .008f, Vec3(0, 0, 0));
    t.back();
    lockup(c, c.W() * (c.tall() ? .5f : .73f), c.H() * (c.tall() ? .84f : .48f), c.tall() ? .84f : .80f, "LUMEN 6", "HELLO, FROM RIGHT HERE",
        Look::Wide, Vec3(1, 1, 1), s.in(5.0f));
    c.text("LUMEN", c.W() * (c.tall() ? .5f : .73f), c.H() * (c.tall() ? .86f : .54f), c.tall() ? .16f : .18f, Look::Light,
        Paint(Vec3(1, 1, 1), s.during(.6f, 4.9f)));
}

void electric(const Scene& s) {                                     // the light runs over a car standing in the dark
    Canvas& c = s.c;
    c.fill(Paint::slope(hex(0x05070C), hex(0x18202C), { 0, 0 }, { 0, c.H() }));
    const float y = c.H() * .62f, w = c.tall() ? .90f : 1.25f, x = c.W() * .5f;
    auto h = c.turned(x, y, 0, w);
    const std::vector<Pt> body = Canvas::smooth({ { -.49f, .02f }, { -.48f, -.09f }, { -.34f, -.13f }, { -.18f, -.235f }, { .06f, -.245f },
        { .22f, -.15f }, { .43f, -.105f }, { .495f, -.04f }, { .48f, .03f } }, false);
    const float sweep = -.7f + 1.4f * std::fmod(s.t / 3.2f, 1.0f);
    c.oval(0, .07f, .52f, .025f, Paint(hex(0x3A6BFF), .35f));
    c.poly(body, Paint::slope(hex(0x1B2433), hex(0x0B0F16), { 0, -.25f }, { 0, .05f }));
    c.poly(body, Paint::glow(hex(0x9FD0FF), { sweep, -.14f }, .30f, .95f));
    c.line(body, .0045f, Paint(hex(0x7FB4FF), .75f));
    c.poly(Canvas::smooth({ { -.30f, -.135f }, { -.17f, -.215f }, { .05f, -.225f }, { .19f, -.14f } }, false), hex(0x05070B));
    c.rect(-.055f, -.225f, .012f, .095f, hex(0x1B2433));
    for (float q : { -.30f, .30f }) {
        c.disc(q, .02f, .092f, hex(0x05070C)); c.disc(q, .02f, .078f, hex(0x232B36)); c.ring(q, .02f, .062f, .006f, hex(0x8FA4BC));
        for (int i = 0; i < 7; ++i) { const float a = TWO_PI * (float)i / 7.0f;
            c.line({ { q, .02f }, { q + std::cos(a) * .058f, .02f + std::sin(a) * .058f } }, .008f, hex(0x8FA4BC)); }
    }
    const float on = s.in(1.2f, .2f);
    c.line({ { .40f, -.085f }, { .485f, -.05f } }, .012f, lerp(hex(0x333333), Vec3(1, 1, 1), on));
    c.disc(.48f, -.05f, .5f, Paint::glow(hex(0xCFE6FF), { .48f, -.05f }, .5f, .55f * on));
    c.line({ { -.488f, -.075f }, { -.475f, -.03f } }, .012f, lerp(hex(0x330000), hex(0xFF2A2A), on));
    h.back();
    c.fitted("VOLTA", x, c.H() * (c.tall() ? .18f : .22f), c.W() * .7f, .17f, Look::Wide, Paint(Vec3(1, 1, 1), s.in(1.6f)));
    c.text(std::to_string((int)(412 * swing(s.in(2.4f, 2)))) + " MILES. NO NOISE ABOUT IT.", x, c.H() * (c.tall() ? .84f : .90f),
        c.tall() ? .052f : .062f, Look::Grotesk, Paint(hex(0xBFD8FF), s.in(2.2f)));
}

void flights(const Scene& s) {
    Canvas& c = s.c;
    c.fill(Paint::slope(hex(0x1D5FA8), hex(0xF7C99A), { 0, 0 }, { 0, c.H() }));
    c.disc(c.W() * .75f, c.H() * .72f, .16f, hex(0xFFF0C4));
    for (int l = 0; l < 3; ++l)                                     // three depths of cloud
        for (int i = 0; i < 7; ++i) {
            const float v = .03f + .05f * (float)l, q = std::fmod(spread(i + l * 10) + 10 - s.t * v, 1.0f) * (c.W() + .6f) - .3f,
                y = c.H() * (.62f + .15f * (float)l) + .05f * spread(i + 30), r = .07f + .04f * (float)l;
            for (int k = 0; k < 4; ++k) c.disc(q + r * (.9f * (float)k - 1.3f), y - r * .35f * (float)(k == 1 || k == 2), r * (k == 1 ? 1.1f : .85f),
                lerp(hex(0xF9DDC2), Vec3(1, 1, 1), .33f * (float)l));
        }
    const float x = lerpf(-.4f, c.W() * .56f, swing(s.in(.2f, 3.2f))) + .02f * s.t, y = c.H() * .44f - .05f * std::sin(s.in(0, 6) * PI);
    auto h = c.turned(x, y, -.10f, c.tall() ? .85f : 1.05f);
    c.poly({ { -.34f, -.02f }, { -.45f, -.18f }, { -.38f, -.18f }, { -.22f, -.03f } }, hex(0xE2531F));
    c.poly({ { -.02f, -.01f }, { -.20f, -.21f }, { -.13f, -.21f }, { .12f, -.01f } }, hex(0xC9D2DC));
    c.poly(Canvas::smooth({ { -.42f, -.045f }, { -.36f, .035f }, { .25f, .05f }, { .37f, .02f }, { .38f, -.005f }, { .30f, -.045f } }, true),
        Vec3(1, 1, 1));
    c.rect(-.40f, .005f, .74f, .012f, hex(0xE2531F));
    for (int i = 0; i < 13; ++i) c.oval(-.28f + .043f * (float)i, -.018f, .008f, .011f, hex(0x24415E));
    c.poly({ { .02f, .02f }, { .14f, .02f }, { -.10f, .24f }, { -.20f, .24f } }, hex(0xE4E9EE));
    c.oval(-.05f, .125f, .055f, .026f, hex(0x9AA7B5));
    h.back();
    static const char* const place[6] = { "LISBON", "OAXACA", "TROMSO", "NAPLES", "KYOTO", "DAKAR" };
    lockup(c, c.W() * .5f, c.H() * (c.tall() ? .14f : .13f), c.W() * (c.tall() ? .86f : .6f), "TARNBY AIR", "TWICE DAILY WEST", Look::Wide, Vec3(1, 1, 1), s.in(.4f));
    const int k = (int)std::max(0.0f, (s.t - 3) / .9f);
    if (s.t > 3) c.text(std::string(place[(k + s.turn) % 6]) + (k % 2 ? "  WHY NOT" : "  TONIGHT"), c.W() * .5f, c.H() * .93f, .075f, Look::Grotesk,
        hex(0x173A5E));
}

void soap(const Scene& s) {
    Canvas& c = s.c;
    c.fill(Paint::slope(hex(0x12A0A8), hex(0x7FE0DC), { 0, c.H() }, { 0, 0 }));
    for (int i = 0; i < 26; ++i) {
        const float r = .03f + .13f * sq(spread(i)), up = std::fmod(spread(i + 60) + s.t * (.05f + .10f * (1 - spread(i))), 1.0f),
            x = spread(i + 20) * c.W() + .04f * std::sin(s.t + (float)i), y = c.H() * (1.15f - 1.3f * up);
        c.disc(x, y, r, Paint::round(Vec3(1, 1, 1), Vec3(1, 1, 1), { x, y }, r, .02f, .45f));
        c.ring(x, y, r, .005f, Paint(Vec3(1, 1, 1), .8f)); c.oval(x - r * .4f, y - r * .45f, r * .20f, r * .11f, Paint(Vec3(1, 1, 1), .9f), -.7f);
    }
    const float x = c.W() * .5f, y = c.H() * .5f, tilt = -.08f + .03f * std::sin(s.t * 1.4f);
    auto h = c.turned(x, y, tilt, bounce(s.in(.2f, .7f)));
    c.pill(-.40f, -.17f, .84f, .40f, .10f, Paint(hex(0x0A5A60), .35f));
    c.pill(-.42f, -.20f, .84f, .40f, .10f, Paint::slope(Vec3(1, 1, 1), hex(0xD5EEF0), { 0, -.2f }, { 0, .2f }));
    c.pill(-.36f, -.14f, .72f, .28f, .07f, hex(0xE6F6F7));
    c.fitted("BLUMEK", 0, .055f, .62f, .16f, Look::Heavy, hex(0x0F7F88));
    h.back();
    c.text("WHITE MEANS WHITE", x, c.H() * (c.tall() ? .80f : .90f), c.tall() ? .078f : .085f, Look::Heavy, Paint(Vec3(1, 1, 1), s.in(1.2f)));
}

void headphones(const Scene& s) {
    Canvas& c = s.c;
    c.fill(hex(0x101014));
    const float y = c.H() * .5f;
    for (int i = 0; i < 48; ++i) {                                  // the street as sound; put them on and it goes quiet
        const float q = ((float)i + .5f) / 48.0f, loud = lerpf(1, .06f, ease(s.in(3.6f, .8f))),
            v = .05f + loud * .36f * std::fabs(std::sin(s.t * 7 + (float)i * 1.3f) * std::sin(s.t * 2.1f + (float)i * .37f));
        c.pill(q * c.W() - .009f, y - v, .018f, 2 * v, .009f, lerp(hex(0xFF5A36), hex(0x35D0BA), ease(s.in(3.6f, .8f))));
    }
    const float k = bounce(s.in(3.2f, .5f));
    if (k > 0) {
        auto h = c.turned(c.W() * .5f, y + .02f - .5f * (1 - k), 0, c.tall() ? 1.0f : 1.05f);
        c.disc(0, .02f, .27f, hex(0x101014));
        c.ring(0, 0, .24f, .035f, hex(0xF2F2F2), PI, TWO_PI);
        for (float e : { -1.0f, 1.0f }) { c.pill(e * .24f - .055f, -.03f, .11f, .24f, .05f, hex(0xF2F2F2));
            c.pill(e * .185f - .03f, -.01f, .06f, .20f, .03f, hex(0x44444C)); }
    }
    c.text(s.t < 3.4f ? "THE 5.40 TO KINGS" : "THE 5.40 TO KINGS, WITHOUT IT", c.W() * .5f, c.H() * .15f,
        signtype::fit("THE 5.40 TO KINGS, WITHOUT IT", signtype::face(Look::Grotesk), c.W() * .92f, .065f), Look::Grotesk, hex(0xCFCFD6));
    lockup(c, c.W() * .5f, c.H() * .87f, c.W() * (c.tall() ? .7f : .45f), "ORBIT ONE", "HEAR LESS", Look::Wide, Vec3(1, 1, 1), s.in(4.4f));
}

void paints(const Scene& s) {
    Canvas& c = s.c;
    static const Vec3 tin[6] = { hex(0xE63946), hex(0xF4A261), hex(0xE9C46A), hex(0x2A9D8F), hex(0x26547C), hex(0x7B2D8B) };
    c.fill(hex(0xF4F1EA));
    const int n = c.tall() ? 5 : 9;
    for (int i = 0; i < n; ++i) {                                   // runs of paint, each at its own pace
        const float w = c.W() / (float)n, x = w * (float)i, go = swing(s.in(.10f * (float)((i * 5) % n), 2.6f)),
            len = go * c.H() * (.50f + .42f * spread(i + s.turn));
        c.rect(x - .002f, 0, w + .004f, len, tin[(i + s.turn) % 6]); c.disc(x + .5f * w, len, .5f * w, tin[(i + s.turn) % 6]);
        c.line({ { x + w * .24f, 0 }, { x + w * .24f, len } }, w * .07f, Paint(Vec3(1, 1, 1), .25f));
    }
    const float x = c.W() * .5f, y = c.H() * (c.tall() ? .5f : .52f), k = bounce(s.in(2.2f, .5f));
    if (k <= 0) return;
    auto h = c.turned(x, y, 0, k);
    c.pill(-.44f, -.20f, .88f, .40f, .02f, hex(0xF4F1EA)); c.pill(-.42f, -.18f, .84f, .36f, .015f, hex(0x1D2B5A));
    c.fitted("KUPPEL", 0, .02f, .74f, .19f, Look::Heavy, hex(0xF4F1EA));
    c.text("PAINTS \xC2\xB7 COVERS EVERYTHING", 0, .125f, .037f, Look::Grotesk, hex(0xE9C46A));
}

void wireless(const Scene& s) {
    Canvas& c = s.c;
    c.fill(hex(0xE9B44C));
    const float x = c.W() * (c.tall() ? .5f : .29f), y = c.H() * (c.tall() ? .40f : .54f);
    for (int i = 0; i < 6; ++i) { const float r = .30f + std::fmod(s.t * .35f + (float)i / 6.0f, 1.0f) * 1.3f;
        c.ring(x, y, r, .03f, Paint(hex(0x9B2915), .55f * (1 - (r - .3f) / 1.3f))); }
    c.pill(x - .38f, y - .24f, .76f, .50f, .10f, hex(0x5A2A16)); c.pill(x - .35f, y - .21f, .70f, .44f, .08f, hex(0x7C3F20));
    for (int i = 0; i < 9; ++i) c.rect(x - .31f + .034f * (float)i, y - .16f, .018f, .32f, hex(0x2B140A));
    c.disc(x + .17f, y - .03f, .135f, hex(0xF7E9C8));
    for (int i = 0; i < 11; ++i) { const float a = PI + PI * (float)i / 10.0f;
        c.line({ { x + .17f + std::cos(a) * .115f, y - .03f + std::sin(a) * .115f },
        { x + .17f + std::cos(a) * .095f, y - .03f + std::sin(a) * .095f } }, .006f, hex(0x5A2A16)); }
    const float a = PI + PI * (.5f + .42f * std::sin(s.t * .6f));
    c.line({ { x + .17f, y - .03f }, { x + .17f + std::cos(a) * .11f, y - .03f + std::sin(a) * .11f } }, .010f, hex(0xC0281C));
    for (float e : { .08f, .26f }) c.disc(x + e, y + .165f, .032f, hex(0xE9B44C));
    static const char* const mode[4] = { "JAZZ TILL TWO", "BOATS AND WEATHER", "THE FIGHT, LIVE", "NEWS EVERY HOUR" };
    const float tx = c.W() * (c.tall() ? .5f : .76f), ty = c.H() * (c.tall() ? .78f : .40f);
    lockup(c, tx, ty, c.tall() ? .86f : .66f, "WELTRIN", "HEAR THE WHOLE TOWN", Look::High, hex(0x3A1208), s.in(.4f));
    c.text(mode[(int)(s.t / 2) % 4], tx, ty + (c.tall() ? .24f : .28f), .052f, Look::Grotesk, Paint(hex(0x9B2915), s.in(1.2f)));
}

void chairs(const Scene& s) {                                       // a room is furnished, a thing on every beat
    Canvas& c = s.c;
    const Vec3 wall = hex(0xDFE5D8), dark = hex(0x2C3A33);
    c.fill(wall);
    const float f = c.H() * .74f, x = c.W() * .5f;
    c.rect(0, f, c.W(), c.H() - f, hex(0xC79A6B));
    for (int i = 0; i < 7; ++i) c.line({ { c.W() * (float)i / 6.0f, f }, { x + (c.W() * (float)i / 6.0f - x) * 1.7f, c.H() } }, .004f, hex(0xA97B4E));
    auto drop = [&](int i) { return bounce(s.in(.4f + .6f * (float)i, .35f)); };
    if (float k = drop(0); k > 0) c.oval(x, f + .09f, .44f * k, .055f * k, hex(0xB5473C));
    if (float k = drop(1); k > 0) {
        auto h = c.turned(x - .14f, f + .06f, 0, k);
        c.pill(-.23f, -.36f, .44f, .22f, .07f, hex(0x2F6F6A)); c.pill(-.24f, -.18f, .46f, .10f, .04f, hex(0x3C8A84));
        for (float e : { -.25f, .19f }) c.pill(e, -.25f, .07f, .19f, .03f, hex(0x2A625E));
        for (float e : { -.18f, .16f }) c.line({ { e, -.08f }, { e * 1.15f, 0 } }, .016f, dark);
    }
    if (float k = drop(2); k > 0) { auto h = c.turned(x + .27f, f + .05f, 0, k); c.line({ { 0, 0 }, { 0, -.52f } }, .012f, dark);
        c.oval(0, 0, .07f, .014f, dark); c.poly({ { -.06f, -.62f }, { .06f, -.62f }, { .11f, -.48f }, { -.11f, -.48f } }, hex(0xF0C94E));
        c.disc(0, -.48f, .3f, Paint::glow(hex(0xFFDFA0), { 0, -.48f }, .3f, .5f)); }
    if (float k = drop(3); k > 0) { auto h = c.turned(x - .10f, f - .44f, 0, k); c.rect(-.14f, -.09f, .28f, .18f, dark);
        c.rect(-.125f, -.075f, .25f, .15f, hex(0xF6EFE0)); c.disc(-.03f, .0f, .045f, hex(0xE0604C));
        c.poly({ { .0f, .05f }, { .05f, -.04f }, { .10f, .05f } }, hex(0x2F6F6A)); }
    if (float k = drop(4); k > 0) { auto h = c.turned(x + .13f, f + .09f, 0, k); c.oval(0, -.13f, .10f, .022f, hex(0x8A5A34));
        for (float e : { -.06f, .06f }) c.line({ { e, -.12f }, { e * 1.2f, 0 } }, .012f, hex(0x8A5A34));
        c.pill(-.02f, -.20f, .05f, .07f, .01f, hex(0xF6EFE0)); }
    c.fitted("HARROW & PLUM", x, c.H() * (c.tall() ? .14f : .13f), c.W() * (c.tall() ? .86f : .6f), .12f, Look::Roman, Paint(dark, s.in(3.4f)));
    c.text("SIT DOWN SOMEWHERE NICE", x, c.H() * .955f, .052f, Look::Grotesk, Paint(dark, s.in(4)));
}
} // namespace

void listGoods(std::vector<Listing>& l) {
    l.push_back({ "Ostrada watches", Sort::Advert, Wide | Tall, 9, watch });
    l.push_back({ "Zeffro tires", Sort::Advert, Wide | Tall, 7, tyres });
    l.push_back({ "Lumen telephone", Sort::Advert, Wide | Tall, 9, telephone });
    l.push_back({ "Volta electric car", Sort::Advert, Wide | Tall, 9, electric });
    l.push_back({ "Tarnby Air", Sort::Advert, Wide | Tall, 9, flights });
    l.push_back({ "Blumek soap", Sort::Advert, Wide | Tall, 7, soap });
    l.push_back({ "Orbit headphones", Sort::Advert, Wide | Tall, 8, headphones });
    l.push_back({ "Kuppel paints", Sort::Advert, Wide | Tall, 7, paints });
    l.push_back({ "Weltrin radio", Sort::Advert, Wide | Tall, 8, wireless });
    l.push_back({ "Harrow & Plum furniture", Sort::Advert, Wide | Tall, 8, chairs });
}

} // namespace cityscreen
} // namespace pm
