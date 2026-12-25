// CityScreensFashion.cpp - what the city is told to wear, smell of and put on its face.
#include "CityScreensShow.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityscreen {
namespace {

// A walk seen from the side: the coat swings a beat behind the legs.
Pose stride(float beat, float reach) {
    Pose p;
    const float s = std::sin(beat), c = std::cos(beat);
    p.legL = reach * s; p.legR = -reach * s;
    p.shinL = -.75f * reach * std::max(0.0f, c); p.shinR = -.75f * reach * std::max(0.0f, -c);
    p.armL = -.75f * reach * s; p.armR = .75f * reach * s;
    p.foreL = .35f; p.foreR = .35f;
    p.lean = .04f;
    return p;
}

void coats(const Scene& s) {
    Canvas& c = s.c;
    const Vec3 sand = hex(0xE8DCC8), rust = hex(0xA8432A), ink = hex(0x241A16);
    c.fill(Paint::slope(sand, hex(0xD2BFA2), { 0, 0 }, { 0, c.H() }));
    const float floor = c.H() * .90f;
    c.disc(c.W() * .5f, floor - .42f, c.tall() ? .44f : .40f, rust);
    c.rect(0, floor, c.W(), c.H() - floor, hex(0xC7B08F));
    const int n = c.tall() ? 2 : 3;
    static const Vec3 coat[3] = { hex(0x1F3A4A), hex(0xE3B23C), hex(0x5A2A3C) };
    for (int i = 0; i < n; ++i) {
        const float go = std::fmod(s.t * .16f + (float)i / (float)n, 1.0f), x = lerpf(-.25f, c.W() + .25f, go), beat = s.t * 5.2f + (float)i * 1.7f;
        const float h = (c.tall() ? .82f : .64f) + .03f * std::fabs(std::sin(beat)), sway = .05f * std::sin(beat - .9f);
        figure(c, x, floor + .01f, h, stride(beat, .42f), i == 1 ? hex(0x6B4430) : hex(0xD9A98A), coat[i], ink);
        // The coat itself: from the shoulders to the shin, opened by the stride.
        c.blob({ { x - .055f * h, floor - .83f * h }, { x + .065f * h, floor - .83f * h }, { x + .10f * h, floor - .55f * h },
            { x + (.17f + sway) * h, floor - .20f * h }, { x + sway * h * .5f, floor - .17f * h }, { x - (.19f - sway) * h, floor - .19f * h },
            { x - .09f * h, floor - .55f * h } },
               Paint::slope(coat[i], coat[i] * .72f, { x - .1f, 0 }, { x + .15f, 0 }));
        c.line({ { x + .012f * h, floor - .80f * h }, { x + (.03f + sway * .5f) * h, floor - .22f * h } }, .006f, coat[i] * .5f);
        c.rect(x - .085f * h, floor - .565f * h, .18f * h, .022f * h, coat[i] * .55f);
    }
    const float up = c.tall() ? .24f : .20f;
    c.fitted("MAREN VALE", c.W() * .5f, up, c.W() * .86f, .20f, Look::Didone, Paint(ink, s.in(.2f)));
    c.text("COATS FOR A LONG WINTER", c.W() * .5f, up + .075f, .045f, Look::Light, Paint(ink, s.in(.8f)));
    c.text("FIFTH AVENUE AT 8TH STREET", c.W() * .5f, c.H() - .03f, .034f, Look::Light, Paint(ink, s.in(2.0f)));
}

void denim(const Scene& s) {
    Canvas& c = s.c;
    const Vec3 blue = hex(0x1E3F73);
    c.fill(blue);
    for (int i = 0; i < 40; ++i) { const float x = c.W() * (float)i / 40.0f;
        c.line({ { x, 0 }, { x - .3f, c.H() } }, .003f, Paint(hex(0x5C82B8), .30f)); }
    // One big word a beat, then the pocket with its label.
    static const char* const word[4] = { "CUT", "SEWN", "WORN", "OUT" };
    const float beat = 1.05f;
    const int k = (int)(s.t / beat);
    if (k < 4) {
        const float in = bounce((s.t - beat * (float)k) / .28f);
        auto h = c.turned(c.W() * .5f, c.H() * .5f, (k & 1 ? .05f : -.05f), in);
        c.fitted(word[k], 0, .16f, c.W() * .92f, .46f, Look::Heavy, k == 3 ? hex(0xE59B2E) : hex(0xF3EFE4));
        return;
    }
    const float t = s.t - 4 * beat, in = swing(t / .5f), x = c.W() * .5f, y = c.H() * .46f;
    const std::vector<Pt> pocket{ { x - .28f, y - .30f }, { x + .28f, y - .30f }, { x + .28f, y + .18f }, { x, y + .34f * in },
        { x - .28f, y + .18f } };
    c.poly(pocket, hex(0x274F8D));
    std::vector<Pt> seam;
    for (const Pt& p : pocket) seam.push_back({ x + (p.x - x) * .92f, y + (p.y - y) * .92f });
    for (size_t i = 0; i < seam.size(); ++i) {                      // stitches run round it
        const Pt a = seam[i], b = seam[(i + 1) % seam.size()];
        const int n = (int)(std::hypot(b.x - a.x, b.y - a.y) / .035f);
        for (int j = 0; j < n; ++j) if ((float)(j + (int)i * 14) < t * 60) c.line({
            { lerpf(a.x, b.x, ((float)j + .15f) / (float)n), lerpf(a.y, b.y, ((float)j + .15f) / (float)n) },
            { lerpf(a.x, b.x, ((float)j + .75f) / (float)n), lerpf(a.y, b.y, ((float)j + .75f) / (float)n) } }, .009f, hex(0xE59B2E));
    }
    c.pill(x - .22f, y - .20f, .44f, .20f, .015f, hex(0x9C5A2B));
    c.text("KOBOLD", x, y - .085f, .075f, Look::Slab, hex(0x2A160A));
    c.text("WORK DENIM", x, y - .03f, .032f, Look::Grotesk, hex(0x2A160A));
    c.text("GETS BETTER. UNLIKE MOST OF US.", c.W() * .5f, c.H() - .07f,
        signtype::fit("GETS BETTER. UNLIKE MOST OF US.", signtype::face(Look::Grotesk), c.W() * .9f, .058f), Look::Grotesk,
        Paint(hex(0xF3EFE4), s.in(4 * beat + .8f)));
}

void eyewear(const Scene& s) {
    Canvas& c = s.c;
    c.fill(Paint::slope(hex(0xFF8A4C), hex(0xF7C948), { 0, 0 }, { c.W(), c.H() }));
    const float x = c.W() * .5f, y = c.H() * (c.tall() ? .40f : .42f), r = c.tall() ? .20f : .24f, in = bounce(s.in(0, .7f));
    auto h = c.turned(x, y + .02f * std::sin(s.t * 1.3f), .06f * std::sin(s.t * .8f), in);
    c.line({ { -r * .25f, -.03f }, { 0, -.055f }, { r * .25f, -.03f } }, .032f, hex(0x101014));
    for (int e = -1; e <= 1; e += 2) {
        const float cx = (float)e * r * 1.18f;
        c.line({ { cx + (float)e * r * .8f, -.07f }, { cx + (float)e * r * 1.35f, -.10f } }, .035f, hex(0x101014));
        c.oval(cx, 0, r, r * .86f, hex(0x101014));
        c.oval(cx, 0, r * .87f, r * .73f, Paint::slope(hex(0x2B1B5A), hex(0xE2506B), { 0, -r }, { 0, r }));
        // The avenue goes by in each glass, a sun between the houses.
        auto w = c.window(cx - r * .86f, -r * .7f, r * 1.72f, r * 1.4f);
        c.disc(cx, r * .22f, r * .24f, hex(0xFFD36B));
        for (int i = -5; i < 6; ++i) {
            const float q = cx + std::fmod((float)i * .09f + s.t * .10f + 9.0f, .99f) - .45f, top = r * (.05f + .5f * spread(i + 40)),
                hang = std::sqrt(std::max(0.0f, 1 - sq((q + .03f - cx) / (r * .80f))));
            if (hang > .1f) c.rect(q, std::max(-top, -.6f * r * hang), .055f, std::min(top, .6f * r * hang) + .6f * r * hang, hex(0x1A1030));
        }
        c.line({ { cx - r * .45f, -r * .50f }, { cx - r * .62f, -r * .20f } }, .02f, Paint(Vec3(1, 1, 1), .75f));
    }
    h.back();
    lockup(c, x, c.H() * (c.tall() ? .74f : .83f), c.W() * (c.tall() ? .84f : .62f), "HALCYON", "LOOK AT THE SUN. SIDEWAYS.", Look::Wide,
        hex(0x101014), s.in(1.0f));
}

void perfume(const Scene& s) {
    Canvas& c = s.c;
    c.fill(Paint::round(hex(0x6B2048), hex(0x14060F), { c.W() * .5f, c.H() * .45f }, .9f));
    const float x = c.tall() ? c.W() * .5f : c.W() * .30f, y = c.H() * (c.tall() ? .60f : .84f), glow = .5f + .5f * std::sin(s.t * .9f);
    for (int i = 0; i < 14; ++i) {                                  // breath of the thing itself, rising
        const float a = std::fmod(s.t * .11f + spread(i), 1.0f), r = .06f + .22f * a;
        c.disc(x + .10f + .5f * a + .12f * std::sin(s.t * .7f + (float)i * 2.1f), y - .62f - .30f * a * std::cos((float)i), r,
            Paint::glow(hex(0xE79BB8), { x + .10f + .5f * a + .12f * std::sin(s.t * .7f + (float)i * 2.1f),
            y - .62f - .30f * a * std::cos((float)i) }, r, .22f * (1 - a) * s.in(.4f, 2)));
    }
    c.disc(x, y - .28f, .5f, Paint::glow(hex(0xF2A65A), { x, y - .28f }, .5f, .35f + .15f * glow));
    c.blob({ { x - .20f, y }, { x + .20f, y }, { x + .235f, y - .20f }, { x + .15f, y - .42f }, { x + .05f, y - .46f }, { x - .05f, y - .46f },
        { x - .15f, y - .42f }, { x - .235f, y - .20f } },
           Paint::slope(hex(0xF9D7A0), hex(0xB3552E), { x - .2f, y - .45f }, { x + .2f, y }));
    c.blob({ { x - .17f, y - .03f }, { x + .17f, y - .03f }, { x + .195f, y - .19f }, { x, y - .24f + .008f * std::sin(s.t * 2) },
        { x - .195f, y - .19f } }, Paint(hex(0xD9702F), .75f));
    c.rect(x - .05f, y - .54f, .10f, .09f, hex(0xE8C27A));
    c.disc(x, y - .60f, .085f, Paint::round(hex(0xFFF3D0), hex(0xA9772E), { x - .03f, y - .63f }, .13f));
    c.line({ { x - .135f, y - .10f }, { x - .16f, y - .24f }, { x - .11f, y - .36f } }, .016f, Paint(Vec3(1, 1, 1), .7f));
    c.text("SOLENNE", x, y - .115f, .042f, Look::Didone, hex(0x3A1020));
    const float tx = c.tall() ? c.W() * .5f : c.W() * .70f, ty = c.tall() ? c.H() * .80f : c.H() * .46f;
    lockup(c, tx, ty, c.tall() ? .86f : .82f, "SOLENNE", u8"L'HEURE BLEUE EST PASS\u00C9E", Look::Didone, hex(0xF6E3D0), s.in(1.2f, 1.2f));
    c.vignette(.7f);
}

void hats(const Scene& s) {
    Canvas& c = s.c;
    const Vec3 paper = hex(0xF0E2BE), ink = hex(0x2A1A14), red = hex(0xB23A2A);
    c.fill(paper);
    const int n = c.tall() ? 2 : 4;
    static const Vec3 skin[4] = { hex(0xE7B99A), hex(0x7A4B32), hex(0xC98E63), hex(0x4E2F20) };
    static const Vec3 felt[4] = { hex(0x2F4858), hex(0xB23A2A), hex(0x3C5A3C), hex(0x8A6A3A) };
    const float ground = c.H() * (c.tall() ? .70f : .68f);
    c.rect(0, 0, c.W(), ground, hex(0xE7CF9A));
    for (int i = 0; i < n; ++i) {                                   // heads in a row; a hat falls on each and it nods
        const float x = c.W() * ((float)i + .5f) / (float)n, drop = s.t - .5f - .7f * (float)i, fall = saturate(drop / .45f),
            nod = drop > .45f ? .05f * std::exp(-4 * (drop - .45f)) * std::sin(20 * (drop - .45f)) : 0;
        const float y = ground - .20f + nod;
        c.blob({ { x - .24f, ground + .02f }, { x - .16f, ground - .08f }, { x, ground - .12f }, { x + .16f, ground - .08f },
            { x + .24f, ground + .02f } }, i & 1 ? ink : hex(0x55463A));
        c.rect(x - .045f, y + .08f, .09f, .09f, skin[i] * .85f);
        c.oval(x, y, .115f, .145f, skin[i]);
        c.oval(x - .04f, y - .01f, .013f, .02f, ink); c.oval(x + .05f, y - .01f, .013f, .02f, ink);
        c.line({ { x - .035f, y + .07f }, { x + .01f, y + .085f + .02f * fall }, { x + .055f, y + .065f } }, .010f, ink);
        const float hy = lerpf(-.35f, y - .085f, fall * fall);
        auto h = c.turned(x, hy, (1 - fall) * 1.2f * (i & 1 ? 1.0f : -1.0f));
        c.oval(0, 0, .20f, .042f, felt[i] * .8f);
        if (i % 3 == 0) c.poly(Canvas::smooth({ { -.115f, 0 }, { -.10f, -.15f }, { -.03f, -.135f }, { .05f, -.155f }, { .105f, -.13f }, { .115f, 0 }
            }, false), felt[i]);
        else if (i % 3 == 1) c.poly(Canvas::smooth({ { -.12f, 0 }, { -.11f, -.12f }, { 0, -.17f }, { .11f, -.12f }, { .12f, 0 } }, false), felt[i]);
        else c.rect(-.105f, -.21f, .21f, .21f, felt[i]);
        c.rect(-.115f, -.040f, .23f, .032f, i == 1 ? paper : red);
    }
    lockup(c, c.W() * .5f, (ground + c.H()) * .5f, c.W() * (c.tall() ? .84f : .52f), "DOLLOWAY", "HATS FOR ALL HEADS", Look::Slab, ink, s.in(2.6f));
}

void sneakers(const Scene& s) {
    Canvas& c = s.c;
    static const Vec3 grounds[3] = { hex(0xFF4F3A), hex(0x18B6A4), hex(0xFFC52E) };
    const float beat = .62f;
    const int k = (int)(s.t / beat);
    const float in = std::fmod(s.t, beat) / beat;
    c.fill(grounds[k % 3]);
    for (int i = -2; i < 9; ++i) {                                  // slanting bars run under it
        const float x = ((float)i + std::fmod(s.t * 1.2f, 1.0f)) * .30f;
        c.poly({ { x, 0 }, { x + .14f, 0 }, { x - .30f, c.H() }, { x - .44f, c.H() } }, Paint(Vec3(1, 1, 1), .16f));
    }
    const float hop = 4 * in * (1 - in), scale = c.tall() ? 1.0f : 1.25f, y = c.H() * .58f - .17f * hop;
    c.oval(c.W() * .5f, c.H() * .58f + .20f * scale, .34f * scale * (1 - .3f * hop), .03f, Paint(Vec3(0, 0, 0), .28f));
    auto h = c.turned(c.W() * .5f, y, -.22f * hop, scale, scale * (hop < .15f ? .86f + .9f * hop : 1.0f));
    const Vec3 white(1, 1, 1), dark = hex(0x17171C);
    c.blob({ { -.38f, .16f }, { .38f, .16f }, { .43f, .10f }, { .36f, .03f }, { -.36f, .03f }, { -.41f, .10f } }, white);
    c.rect(-.37f, .095f, .75f, .018f, dark);
    c.poly(Canvas::smooth({ { -.36f, .06f }, { -.38f, -.10f }, { -.33f, -.20f }, { -.20f, -.17f }, { -.10f, -.19f }, { .05f, -.08f },
        { .22f, -.05f }, { .38f, .0f }, { .40f, .06f } }, false), dark);
    c.poly({ { -.28f, .05f }, { -.20f, .05f }, { .02f, -.11f }, { -.05f, -.15f } }, grounds[(k + 1) % 3]);
    c.poly({ { -.14f, .05f }, { -.06f, .05f }, { .12f, -.075f }, { .06f, -.09f } }, white);
    for (int i = 0; i < 4; ++i) c.line({ { -.12f + .07f * (float)i, -.17f + .035f * (float)i }, { -.05f + .07f * (float)i, -.13f + .033f * (float)i }
        }, .014f, white);
    c.poly(Canvas::smooth({ { .20f, .055f }, { .24f, -.01f }, { .38f, .005f }, { .40f, .06f } }, false), white);
    h.back();
    c.fitted("TREADWELL", c.W() * .5f, c.H() * .25f, c.W() * .92f, .27f, Look::Heavy, white);
    c.text(k % 6 < 3 ? "RUN FOR THE TRAIN" : "CATCH IT, TOO", c.W() * .5f, c.H() - .06f, c.tall() ? .072f : .085f, Look::Heavy, dark);
}

void lipstick(const Scene& s) {
    Canvas& c = s.c;
    const Vec3 red = hex(0xC8102E);
    c.fill(hex(0xF6C9C4));
    const float y = c.H() * (c.tall() ? .36f : .46f), x = c.W() * (c.tall() ? .5f : .28f), draw = s.in(.4f, 1.8f),
        open = .02f + .05f * std::max(0.0f, std::sin((s.t - 2.4f) * 2.2f)) * s.in(2.4f);
    // The lips are drawn on as the stick passes over them, then they say the name.
    auto w = c.window(0, 0, x - .46f + .95f * draw, c.H());
    const float r = .40f;
    const std::vector<Pt> up = Canvas::smooth({ { x - r, y }, { x - .22f, y - .14f }, { x - .07f, y - .19f }, { x, y - .155f },
        { x + .07f, y - .19f }, { x + .22f, y - .14f }, { x + r, y } }, false);
    std::vector<Pt> top = up;
    for (const Pt& p : Canvas::smooth({ { x + r, y }, { x + .15f, y - .035f - open }, { x, y - .02f - open }, { x - .15f, y - .035f - open },
        { x - r, y } }, false)) top.push_back(p);
    c.poly(top, Paint::slope(red, red * .72f, { 0, y - .2f }, { 0, y }));
    std::vector<Pt> low = Canvas::smooth({ { x - r, y }, { x - .2f, y + .15f + open }, { x, y + .19f + open }, { x + .2f, y + .15f + open },
        { x + r, y } }, false);
    for (const Pt& p : Canvas::smooth({ { x + r, y }, { x + .15f, y + .01f + open }, { x, y + .02f + open }, { x - .15f, y + .01f + open },
        { x - r, y } }, false)) low.push_back(p);
    c.poly(low, Paint::slope(red * 1.1f, red * .65f, { 0, y }, { 0, y + .2f }));
    c.oval(x - .06f, y + .09f + open, .13f, .022f, Paint(Vec3(1, .85f, .85f), .5f));
    w.back();
    if (draw < 1) {
        auto h = c.turned(x - .44f + .95f * draw, y - .05f + .10f * std::sin(draw * 14), .5f);
        c.poly({ { -.045f, .02f }, { .045f, -.05f }, { .045f, .16f }, { -.045f, .16f } }, red);
        c.rect(-.055f, .15f, .11f, .10f, hex(0xD9B25E)); c.rect(-.07f, .24f, .14f, .30f, hex(0x1A1418));
    }
    lockup(c, c.W() * (c.tall() ? .5f : .77f), c.H() * (c.tall() ? .74f : .5f), c.tall() ? .82f : .68f, "LISSOM", "SAY IT IN NO. 9", Look::Didone,
        hex(0x3A0A14), s.in(2.2f));
}

void parkas(const Scene& s) {
    Canvas& c = s.c;
    c.fill(Paint::slope(hex(0x0E2A47), hex(0x6FA8C9), { 0, 0 }, { 0, c.H() }));
    const float h = c.H();
    c.poly({ { 0, h }, { 0, h * .70f }, { c.W() * .22f, h * .44f }, { c.W() * .38f, h * .60f }, { c.W() * .62f, h * .34f }, { c.W(), h * .66f },
        { c.W(), h } }, hex(0xC9DDE8));
    c.poly({ { c.W() * .62f, h * .34f }, { c.W(), h * .66f }, { c.W(), h }, { c.W() * .72f, h }, { c.W() * .56f, h * .62f } }, hex(0x93B4C8));
    const float x = c.W() * .5f + .02f * std::sin(s.t), y = h * 1.02f, size = c.tall() ? 1.0f : .92f;
    // Hood, fur, breath: only the eyes are out.
    c.blob({ { x - .42f * size, y }, { x - .34f * size, y - .32f * size }, { x - .15f * size, y - .42f * size },
        { x + .15f * size, y - .42f * size }, { x + .34f * size, y - .32f * size }, { x + .42f * size, y } },
        Paint::slope(hex(0xF26B21), hex(0xA83A0C), { x - .4f, 0 }, { x + .4f, 0 }));
    c.disc(x, y - .50f * size, .235f * size, hex(0xD9560F));
    for (int i = 0; i < 26; ++i) { const float a = TWO_PI * (float)i / 26.0f + .05f * std::sin(s.t * 3 + (float)i);
        c.disc(x + std::cos(a) * .175f * size, y - .48f * size + std::sin(a) * .185f * size, .045f * size, i & 1 ? hex(0x8A6A4C) : hex(0xB8946C)); }
    c.oval(x, y - .48f * size, .145f * size, .155f * size, hex(0x8A5A3C));
    c.rect(x - .15f * size, y - .44f * size, .30f * size, .15f * size, hex(0x20313F));
    for (float e : { -1.0f, 1.0f }) {
        c.oval(x + e * .055f * size, y - .50f * size, .024f * size, std::fmod(s.t, 3.1f) < .12f ? .003f : .016f * size, Vec3(1, 1, 1));
        c.disc(x + e * .055f * size, y - .50f * size, .010f * size, hex(0x1A0F08)); }
    const float breath = std::fmod(s.t, 2.4f) / 2.4f;
    c.disc(x + .10f + .22f * breath, y - .40f * size - .08f * breath, .05f + .12f * breath,
        Paint::glow(Vec3(.8f, .9f, 1), { x + .10f + .22f * breath, y - .40f * size - .08f * breath }, .05f + .12f * breath, .5f * (1 - breath)));
    for (int i = 0; i < 70; ++i) {
        const float d = .4f + spread(i), fall = std::fmod(spread(i + 200) + s.t * .22f * d, 1.0f),
            q = std::fmod(spread(i + 400) + s.t * .16f * d + .02f * std::sin(s.t * 2 + (float)i), 1.0f);
        c.disc(q * c.W(), fall * h, .004f + .006f * d, Paint(Vec3(1, 1, 1), .85f));
    }
    c.fitted("NORTHING", c.W() * .5f, h * (c.tall() ? .17f : .21f), c.W() * .9f, .16f, Look::Wide, Vec3(1, 1, 1));
    c.text("THERE IS NO BAD WEATHER HERE", c.W() * .5f, h * (c.tall() ? .17f : .21f) + .075f, c.tall() ? .044f : .050f, Look::Grotesk,
        Paint(Vec3(1, 1, 1), s.in(1)));
}

void laundry(const Scene& s) {                                      // shirts, dancing on a line
    Canvas& c = s.c;
    c.fill(Paint::slope(hex(0x7EC8E3), hex(0xE8F6FA), { 0, 0 }, { 0, c.H() }));
    skyline(c, c.H(), .34f, hex(0xBFDCE6), 12);
    static const Vec3 cloth[5] = { hex(0xFFFFFF), hex(0xF2B8B0), hex(0xF7E08A), hex(0xFFFFFF), hex(0xA9C7F0) };
    const float y = c.H() * .30f;
    c.line({ { 0, y - .02f }, { c.W() * .5f, y + .02f }, { c.W(), y - .02f } }, .008f, hex(0x5B4A3A));
    const int n = c.tall() ? 3 : 5;
    for (int i = 0; i < n; ++i) {
        const float x = c.W() * ((float)i + .5f) / (float)n,
            blow = .10f * std::sin(s.t * 2.3f - (float)i * .8f) + .05f * std::sin(s.t * 5.1f + (float)i);
        auto h = c.turned(x, y, -.6f * blow);
        const float r = c.W() / (float)n * .36f, L = r * 1.7f;
        const Vec3 k = cloth[(i + s.turn) % 5];
        c.poly({ { -r * .5f, 0 }, { r * .5f, 0 }, { r * .56f + blow * .4f, L }, { -r * .56f + blow * .4f, L } },
            Paint::slope(k, k * .82f, { -r * .5f, 0 }, { r * .6f, L * .4f }));
        for (float e : { -1.0f, 1.0f }) c.poly({ { e * r * .5f, 0 }, { e * r * .98f + blow * .3f, r * (.55f + blow) },
            { e * r * .72f + blow * .3f, r * (.75f + blow) }, { e * r * .5f, r * .42f } }, k * .90f);
        c.poly({ { -r * .2f, 0 }, { 0, r * .22f }, { r * .2f, 0 } }, hex(0x9CC9DA));
        c.line({ { 0, r * .22f }, { blow * .3f, L * .98f } }, .004f, k * .6f);
        for (float e : { -.4f, .4f }) c.rect(e * r - .008f, -.035f, .016f, .055f, hex(0xC98E4E));
    }
    lockup(c, c.W() * .5f, c.H() * .80f, c.W() * .88f, "PRESSMAN & DAUGHTERS", "SHIRTS CUT WHILE YOU ARGUE", Look::Roman, hex(0x1E3A4C), s.in(.6f));
}
} // namespace

void listFashion(std::vector<Listing>& l) {
    l.push_back({ "Maren Vale coats", Sort::Advert, Wide | Tall, 9, coats });
    l.push_back({ "Kobold denim", Sort::Advert, Wide | Tall, 9, denim });
    l.push_back({ "Halcyon eyewear", Sort::Advert, Wide | Tall, 8, eyewear });
    l.push_back({ "Solenne perfume", Sort::Advert, Wide | Tall, 9, perfume });
    l.push_back({ "Dolloway hats", Sort::Advert, Wide | Tall, 8, hats });
    l.push_back({ "Treadwell sneakers", Sort::Advert, Wide | Tall, 7, sneakers });
    l.push_back({ "Lissom lipstick", Sort::Advert, Wide | Tall, 8, lipstick });
    l.push_back({ "Northing parkas", Sort::Advert, Wide | Tall, 8, parkas });
    l.push_back({ "Pressman shirts", Sort::Advert, Wide | Tall, 8, laundry });
}

} // namespace cityscreen
} // namespace pm
