// CityScreensTable.cpp - food and drink: the adverts that work best on an empty stomach.
#include "CityScreensShow.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityscreen {
namespace {

void steam(Canvas& c, float x, float y, float high, float t, const Vec3& col, float strong) {
    for (int i = -1; i <= 1; ++i) {
        std::vector<Pt> p;
        for (int k = 0; k <= 8; ++k) { const float u = (float)k / 8.0f;
            p.push_back({ x + .07f * (float)i + .035f * std::sin(u * 7 - t * 2.4f + (float)i * 1.9f) * (.3f + u), y - high * u }); }
        c.line(Canvas::smooth(p, false, 3), .020f, Paint(col, strong * (.65f + .35f * std::sin(t * 1.3f + (float)i))));
    }
}

void cola(const Scene& s) {
    Canvas& c = s.c;
    c.fill(Paint::round(hex(0xE8242B), hex(0x7C0A12), { c.W() * .5f, c.H() * .5f }, .95f));
    const float x = c.W() * (c.tall() ? .5f : .26f), base = c.H() * (c.tall() ? .93f : 1.02f), size = c.tall() ? 1.12f : .98f;
    for (int i = 0; i < 46; ++i) {                                  // bubbles, small ones slower
        const float r = .006f + .022f * sq(spread(i)), up = std::fmod(spread(i + 90) + s.t * (.10f + 5 * r), 1.0f),
            q = spread(i + 50) * c.W() + .02f * std::sin(s.t * 3 + (float)i);
        c.ring(q, c.H() * (1.05f - 1.1f * up), r, .004f, Paint(hex(0xFFC9B8), .65f));
    }
    auto h = c.turned(x, base, .05f * std::sin(s.t * 1.1f), swing(s.in(0, .8f)));
    bottle(c, 0, 0, size, hex(0x4A1A10), hex(0xF5EAD6), 1);
    c.text("ORVELLO", 0, -.375f * size, .040f * size, Look::Brush, hex(0xC8141E));
    // it has been on ice
    for (int i = 0; i < 16; ++i) c.oval((spread(i + 7) - .5f) * .26f * size, -(.04f + .5f * spread(i + 31)) * size, .008f, .011f,
        Paint(Vec3(1, 1, 1), .55f));
    h.back();
    const float tx = c.W() * (c.tall() ? .5f : .69f), ty = c.H() * (c.tall() ? .14f : .38f), w = c.tall() ? .9f : 1.05f;
    c.fitted("ORVELLO", tx, ty, w, .30f, Look::Brush, Paint(hex(0xF9EFDC), s.in(.4f)));
    c.line(Canvas::smooth({ { tx - w * .46f, ty + .06f }, { tx - w * .1f, ty + .10f }, { tx + w * .2f, ty + .05f },
        { tx - w * .46f + w * .92f * s.in(.8f, .9f), ty + .07f } }, false), .018f, Paint(hex(0xF9EFDC), s.in(.8f, .1f)));
    c.text("THE BIG COLD COLA", tx, ty + .19f, c.tall() ? .070f : .068f, Look::Heavy, Paint(hex(0xFFD9A8), s.in(1.6f)));
}

void coffee(const Scene& s) {
    Canvas& c = s.c;
    c.fill(Paint::slope(hex(0x2A150C), hex(0x5A2F1A), { 0, 0 }, { 0, c.H() }));
    const float x = c.W() * (c.tall() ? .5f : .30f), y = c.H() * (c.tall() ? .60f : .74f);
    c.disc(x, y - .30f, .55f, Paint::glow(hex(0xFFB35C), { x, y - .3f }, .55f, .45f));
    c.oval(x, y + .20f, .40f, .065f, hex(0xE9DCC5)); c.oval(x, y + .19f, .24f, .035f, hex(0xBFA98A));
    c.ring(x + .27f, y - .02f, .10f, .045f, hex(0xF3E8D4));
    c.blob({ { x - .27f, y - .17f }, { x + .27f, y - .17f }, { x + .24f, y + .06f }, { x + .13f, y + .19f }, { x - .13f, y + .19f },
        { x - .24f, y + .06f } }, Paint::slope(hex(0xFBF3E4), hex(0xC9B596), { x - .27f, 0 }, { x + .27f, 0 }));
    c.oval(x, y - .17f, .265f, .055f, hex(0xFBF3E4)); c.oval(x, y - .165f, .24f, .042f, hex(0x3A1C0E));
    c.ring(x + .05f * std::cos(s.t), y - .165f, .07f, .008f, Paint(hex(0xC98B52), .8f), s.t, s.t + 4);
    steam(c, x, y - .20f, .42f, s.t, hex(0xFFF1DE), .30f);
    const std::string now = clockText(s.feed.hour, std::fmod(s.t, 1.0f) < .5f);
    const float tx = c.W() * (c.tall() ? .5f : .72f), ty = c.H() * (c.tall() ? .84f : .42f);
    if (s.t < 3.6f) {
        c.text("IT IS", tx, ty - .20f, .06f, Look::Light, Paint(hex(0xF0D9B8), s.during(.2f, 3.6f)));
        c.text(now, tx, ty, .17f, Look::Grotesk, Paint(hex(0xFFF1DE), s.during(.5f, 3.6f)));
        c.text(s.feed.hour < 11 ? "THIS HAS TO STOP." : s.feed.hour < 17 ? "YOU ARE FADING." : "ONE MORE, THEN.", tx, ty + .10f, .052f, Look::Light,
            Paint(hex(0xF0D9B8), s.during(1.3f, 3.6f)));
    }
    lockup(c, tx, ty - .02f, c.tall() ? .86f : .84f, "FENWORTH", "COFFEE WORTH WAKING", Look::Slab, hex(0xFFE3B8), s.in(3.9f));
}

void soda(const Scene& s) {                                         // slices of fruit roll across like wheels
    Canvas& c = s.c;
    static const Vec3 ground[3] = { hex(0xFFE14D), hex(0xFF8FB1), hex(0xB6E34A) };
    static const Vec3 rind[3] = { hex(0xFF8A1E), hex(0xF2384A), hex(0x3FA535) };
    static const Vec3 meat[3] = { hex(0xFFC46B), hex(0xFFB3A8), hex(0xE9F9A8) };
    static const char* const taste[3] = { "ORANGE", "GRAPEFRUIT", "LIME" };
    const float beat = 2.6f;
    const int k = (int)(s.t / beat) % 3;
    const float t = std::fmod(s.t, beat);
    c.fill(ground[k]);
    const float r = c.tall() ? .44f : .52f, x = lerpf(-r, c.W() + r, saturate(t / beat)), y = c.H() * .52f;
    auto h = c.turned(x, y, x / r);
    c.disc(0, 0, r, rind[k]); c.disc(0, 0, r * .90f, hex(0xFFF7E0));
    for (int i = 0; i < 9; ++i) {
        const float a = TWO_PI * (float)i / 9.0f, b = a + TWO_PI / 9.0f, g = .07f;
        c.blob({ { std::cos((a + b) * .5f) * r * .10f, std::sin((a + b) * .5f) * r * .10f },
            { std::cos(a + g) * r * .78f, std::sin(a + g) * r * .78f }, { std::cos((a + b) * .5f) * r * .86f, std::sin((a + b) * .5f) * r * .86f },
            { std::cos(b - g) * r * .78f, std::sin(b - g) * r * .78f } }, meat[k]);
    }
    h.back();
    auto w = c.window(0, 0, std::max(0.0f, x), c.H());              // the name is uncovered as it passes
    c.fitted("KIKO", c.W() * .5f, y + .02f, c.W() * .86f, .46f, Look::Heavy, rind[k]);
    c.fitted(taste[k], c.W() * .5f, y + .18f, c.W() * .8f, .12f, Look::Wide, hex(0x2A2A2A));
    w.back();
    c.text("NOTHING IN IT BUT FRUIT AND NOISE", c.W() * .5f, c.H() - .055f,
        signtype::fit("NOTHING IN IT BUT FRUIT AND NOISE", signtype::face(Look::Grotesk), c.W() * .9f, .05f), Look::Grotesk, hex(0x2A2A2A));
}

void beer(const Scene& s) {
    Canvas& c = s.c;
    c.fill(Paint::slope(hex(0x123024), hex(0x07150F), { 0, 0 }, { 0, c.H() }));
    const float x = c.W() * (c.tall() ? .5f : .28f), y = c.H() * (c.tall() ? .90f : .95f), h = c.tall() ? .78f : .76f, level = swing(s.in(.3f, 2.6f));
    const float r0 = .13f, r1 = .19f, top = y - h * .92f * level;
    auto rim = [&](float yy) { return lerpf(r0, r1, (y - yy) / h); };
    if (level < 1) c.line({ { x + .06f, 0 }, { x + .05f, top } }, .03f, hex(0xE8A32A));
    c.poly({ { x - r0, y }, { x + r0, y }, { x + rim(top), top }, { x - rim(top), top } },
        Paint::slope(hex(0xF4B63A), hex(0xB8630F), { x - .15f, y - h }, { x + .1f, y }));
    for (int i = 0; i < 24; ++i) { const float u = std::fmod(spread(i) + s.t * (.15f + .2f * spread(i + 9)), 1.0f);
        if (y - u * h * .9f > top) c.disc(x + (spread(i + 60) - .5f) * .25f, y - u * h * .9f, .005f, Paint(hex(0xFFE9B0), .8f)); }
    const float foam = .05f + .06f * level;
    for (int i = 0; i < 7; ++i) c.disc(x + rim(top) * (-.85f + 1.7f * (float)i / 6.0f), top - foam * .4f + .012f * std::sin((float)i * 2.4f + s.t),
        foam * .72f, hex(0xFFF6E0));
    c.rect(x - rim(top) * .98f, top - foam * .4f, rim(top) * 1.96f, foam * .7f, hex(0xFFF6E0));
    c.line({ { x - r0, y }, { x - r1, y - h } }, .012f, Paint(Vec3(1, 1, 1), .55f));
    c.line({ { x + r0, y }, { x + r1, y - h } }, .012f, Paint(Vec3(1, 1, 1), .35f));
    c.rect(x - r0 - .01f, y - .02f, 2 * r0 + .02f, .035f, Paint(Vec3(1, 1, 1), .4f));
    const float tx = c.W() * (c.tall() ? .5f : .70f), ty = c.H() * (c.tall() ? .16f : .30f), k = c.tall() ? .75f : 1.0f;
    const Vec3 brass = hex(0xE3B352);
    c.ring(tx, ty - .15f * k, .035f * k, .014f * k, brass);
    c.line({ { tx, ty - .115f * k }, { tx, ty + .07f * k } }, .020f * k, brass);
    c.line({ { tx - .055f * k, ty - .075f * k }, { tx + .055f * k, ty - .075f * k } }, .016f * k, brass);
    c.ring(tx, ty - .03f * k, .095f * k, .018f * k, brass, .15f, PI - .15f);
    lockup(c, tx, ty + (c.tall() ? .17f : .27f), c.tall() ? .80f : .86f, "BRASS ANCHOR", "BREWED TWO STREETS FROM HERE", Look::High, brass, s.in(.8f));
}

void icecream(const Scene& s) {
    Canvas& c = s.c;
    c.fill(hex(0xBDEBE4));
    for (int i = 0; i < 12; ++i) c.rect(c.W() * (float)i / 6.0f, 0, c.W() / 12.0f, c.H(), hex(0xF9FCF7));
    static const Vec3 scoop[5] = { hex(0xF7A8B8), hex(0x7A4A2E), hex(0xFFF1C9), hex(0x9ED68A), hex(0xC7A3E0) };
    const float x = c.W() * (c.tall() ? .5f : .28f), base = c.H() * (c.tall() ? .92f : 1.0f);
    c.poly({ { x - .13f, base - .36f }, { x + .13f, base - .36f }, { x, base } }, hex(0xD9954A));
    for (int i = 0; i < 4; ++i) { c.line({ { x - .11f + .055f * (float)i, base - .36f }, { x + .02f + .02f * (float)i, base - .09f * (float)i } },
        .006f, hex(0xA8652A)); c.line({ { x + .11f - .055f * (float)i, base - .36f }, { x - .02f - .02f * (float)i, base - .09f * (float)i } },
        .006f, hex(0xA8652A)); }
    const int most = c.tall() ? 5 : 3;                              // one more scoop each second, and the pile sways
    float lean = 0;
    for (int i = 0; i < most; ++i) {
        const float in = s.in(.3f + .8f * (float)i, .4f);
        if (in <= 0) break;
        lean += .014f * std::sin(s.t * 2.2f) * (float)i;
        const float cy = base - .42f - .17f * (float)i - .5f * (1 - in) * (1 - in), q = x + lean;
        const Vec3 col = scoop[(i + s.turn) % 5];
        c.disc(q, cy, .148f, Paint::round(lerp(col, Vec3(1, 1, 1), .25f), col * .82f, { q - .05f, cy - .05f }, .22f));
        for (int k = 0; k < 6; ++k) c.disc(q - .125f + .05f * (float)k, cy + .085f, .034f, col * .93f);
        if (i == most - 1) { c.disc(q + .02f, cy - .17f, .038f, hex(0xD81E3A));
            c.line({ { q + .02f, cy - .2f }, { q + .06f, cy - .27f } }, .008f, hex(0x3A6A2A)); }
    }
    lockup(c, c.W() * (c.tall() ? .5f : .70f), c.H() * (c.tall() ? .11f : .46f), c.tall() ? .84f : .90f, "PICCOLO", "LICK FAST. WALK SLOW.",
        Look::Heavy, hex(0xD8344A), s.in(.5f));
}

void pasta(const Scene& s) {
    Canvas& c = s.c;
    c.fill(hex(0x8C1C1C));
    for (int i = 0; i < 24; ++i) for (int k = 0; k < 24; ++k) if ((i + k) & 1) c.rect((float)i * .12f, c.H() - .36f + (float)k * .12f, .12f, .12f,
        hex(0xF3E6D0));
    const float x = c.W() * (c.tall() ? .5f : .32f), y = c.H() * (c.tall() ? .62f : .66f), turn = s.t * 2.6f;
    c.oval(x, y + .05f, .43f, .24f, hex(0xFBF6EA)); c.oval(x, y + .04f, .34f, .18f, hex(0xE4D9C2));
    for (int i = 0; i < 11; ++i) {                                  // strands lie in loops; the middle ones follow the fork
        std::vector<Pt> p;
        const float r = .07f + .021f * (float)i, off = i < 5 ? turn : .6f * (float)i;
        for (int k = 0; k < 14; ++k) { const float a = off + TWO_PI * (float)k / 14.0f;
            p.push_back({ x + std::cos(a) * r * (1.15f + .2f * std::sin(3 * a + (float)i)), y + .02f + std::sin(a) * r * .55f }); }
        c.line(Canvas::smooth(p, true, 3), .018f, i & 1 ? hex(0xF0C869) : hex(0xE2AE48), true);
    }
    for (int i = 0; i < 5; ++i) c.oval(x - .13f + .062f * (float)i, y - .02f + .03f * std::sin((float)i * 2), .05f, .034f, hex(0xC22A1A));
    c.oval(x + .05f, y - .05f, .035f, .018f, hex(0x3F8A35), .5f);
    auto h = c.turned(x, y - .03f, .28f);
    const float tine = .055f * std::cos(turn);
    c.line({ { 0, -.24f }, { 0, c.tall() ? -.62f : -.85f } }, .030f, hex(0xD5DADF));
    for (int i = -1; i <= 1; ++i) c.line({ { tine * (float)i, .0f }, { tine * (float)i, -.17f }, { 0, -.26f } }, .014f, hex(0xE9EDF0));
    h.back();
    lockup(c, c.W() * (c.tall() ? .5f : .75f), c.H() * (c.tall() ? .11f : .28f), c.tall() ? .86f : .74f, "MAMA ROSSETTI", "SIT. EAT. THEN TALK.",
        Look::Roman, hex(0xFBEBCB), s.in(.6f));
}

void chips(const Scene& s) {
    Canvas& c = s.c;
    const float crack = std::fmod(s.t, 1.5f);
    const Vec3 a = hex(0xFFD400), b = hex(0x1B1B1B);
    c.fill(a);
    const float x = c.W() * .5f, y = c.H() * .5f, jolt = crack < .25f ? .02f * std::sin(crack * 90) : 0;
    if (crack < .5f) c.star(x + jolt, y, .75f + crack, .42f + .5f * crack, 14, hex(0xFF5A1F), s.t);
    for (int i = 0; i < 26; ++i) {                                  // crumbs from the last bite
        const float v = .4f + .9f * spread(i), ang = TWO_PI * spread(i + 40), d = crack * v * 1.2f;
        auto h = c.turned(x + std::cos(ang) * d, y + std::sin(ang) * d + .8f * crack * crack, ang + crack * 6, 1);
        c.poly({ { -.03f, -.02f }, { .035f, -.012f }, { .02f, .028f }, { -.02f, .02f } }, hex(0xE59A1C));
    }
    for (int e = -1; e <= 1; e += 2) {                              // the crisp in two halves, flying apart
        const float apart = .03f + .5f * swing(crack / .9f);
        auto h = c.turned(x + (float)e * apart, y + jolt, (float)e * (.1f + .8f * crack));
        std::vector<Pt> p;
        for (int i = 0; i <= 10; ++i) { const float q = -HALF_PI + PI * (float)i / 10.0f;
            p.push_back({ (float)e * std::cos(q) * .30f, std::sin(q) * .24f }); }
        for (int i = 0; i < 6; ++i) p.push_back({ (float)e * ((i & 1) ? .05f : -.02f), .20f - .075f * (float)i });
        c.poly(p, Paint::slope(hex(0xF7B733), hex(0xD9861A), { -.2f, -.2f }, { .2f, .2f }));
        for (int i = 0; i < 4; ++i) c.disc((float)e * (.08f + .06f * spread(i + 3)), -.12f + .07f * (float)i, .010f, hex(0xB0660F));
    }
    const float k = bounce(crack / .3f);
    auto h = c.turned(x, c.H() * (c.tall() ? .19f : .28f), -.05f, k);
    c.fitted("CRACKLE", 0, .08f, c.W() * .88f, .26f, Look::Heavy, b);
    h.back();
    c.text("THE WHOLE ROW CAN HEAR YOU", x, c.H() - .07f,
        signtype::fit("THE WHOLE ROW CAN HEAR YOU", signtype::face(Look::Heavy), c.W() * .92f, .075f), Look::Heavy, b);
}

void ramen(const Scene& s) {
    Canvas& c = s.c;
    c.fill(hex(0x12203A));
    const float x = c.W() * .5f, y = c.H() * (c.tall() ? .66f : .72f), pull = .5f - .5f * std::cos(s.t * 1.5f), top = y - .16f - .34f * pull;
    c.disc(x, y - .38f, c.tall() ? .40f : .33f, hex(0xE8412F));
    for (int i = 0; i < 9; ++i) {                                   // noodles hang from the sticks into the bowl
        const float q = x - .10f + .025f * (float)i;
        c.line(Canvas::smooth({ { q, top }, { q + .012f * std::sin(s.t * 4 + (float)i), lerpf(top, y - .14f, .5f) },
            { q + .02f * std::sin((float)i), y - .10f } }, false, 4), .015f, i & 1 ? hex(0xF6D98A) : hex(0xEBC462));
    }
    for (float e : { -.02f, .03f }) c.line({ { x - .16f, top + .02f + e * .5f }, { x + .62f, top - .20f + e } }, .018f, hex(0xA2502A));
    c.oval(x, y - .10f, .40f, .10f, hex(0xF4EFE2)); c.oval(x, y - .095f, .36f, .078f, hex(0xB8691E));
    for (int i = 0; i < 7; ++i) c.ring(x - .25f + .085f * (float)i, y - .09f + .025f * std::sin((float)i * 1.7f), .028f, .009f,
        Paint(hex(0xF5D37A), .9f));
    c.oval(x + .20f, y - .12f, .075f, .042f, hex(0xFFF8EA)); c.oval(x + .20f, y - .12f, .036f, .022f, hex(0xF29A1F));
    c.poly(Canvas::smooth({ { x - .40f, y - .10f }, { x - .33f, y + .10f }, { x - .16f, y + .20f }, { x + .16f, y + .20f }, { x + .33f, y + .10f },
        { x + .40f, y - .10f } }, false), hex(0xF4EFE2));
    c.poly(Canvas::smooth({ { x - .39f, y - .06f }, { x, y + .035f }, { x + .39f, y - .06f }, { x + .375f, y - .01f }, { x, y + .085f },
        { x - .375f, y - .01f } }, true), hex(0x24508A));
    c.rect(x - .15f, y + .19f, .30f, .04f, hex(0xD8D0BC));
    steam(c, x - .25f, y - .22f, .30f, s.t, Vec3(1, 1, 1), .25f);
    c.fitted("NOODLE DOCK", x, c.H() * (c.tall() ? .13f : .14f), c.W() * (c.tall() ? .84f : .52f), .15f, Look::Wide, Paint(hex(0xFFF4DC), s.in(.4f)));
    if (c.tall()) c.text("OPEN WHEN YOU ARE", x, c.H() - .05f, .062f, Look::Grotesk, Paint(hex(0xFFF4DC), s.in(1.2f)));
    else { c.text("OPEN WHEN", c.W() * .13f, c.H() * .52f, .055f, Look::Grotesk, Paint(hex(0xFFF4DC), s.in(1.2f)));
        c.text("YOU ARE", c.W() * .87f, c.H() * .52f, .055f, Look::Grotesk, Paint(hex(0xFFF4DC), s.in(1.2f))); }
}

void bread(const Scene& s) {                                        // a day at the baker's, told by the light in his window
    Canvas& c = s.c;
    const float dawn = s.in(0, 5), shelf = c.tall() ? .72f : .60f;
    c.fill(Paint::slope(lerp(hex(0x0B1230), hex(0x6FB3E0), dawn), lerp(hex(0x1C1C40), hex(0xFFD9A0), dawn), { 0, 0 }, { 0, c.H() }));
    c.disc(c.W() * .78f, c.H() * (1.0f - .62f * dawn), .13f, lerp(hex(0xFF7A3A), hex(0xFFF0B0), dawn));
    const Vec3 lamp = lerp(hex(0xFFC861), hex(0x9FBCCB), dawn);
    skyline(c, c.H() * (shelf + .02f), .42f, lerp(hex(0x080C1C), hex(0x8C8FA0), dawn), 31, 0, &lamp);
    c.rect(0, c.H() * shelf, c.W(), c.H() * (1 - shelf), hex(0x6A3D20)); c.rect(0, c.H() * shelf, c.W(), .02f, hex(0x9A6236));
    const int n = c.tall() ? 3 : 5;
    for (int i = 0; i < n; ++i) {
        const float in = bounce(s.in(.4f + .75f * (float)i, .4f)), x = c.W() * ((float)i + .5f) / (float)n, r = c.W() / (float)n * .42f,
            y = c.H() * (shelf + .01f);
        if (in <= 0) continue;
        c.blob({ { x - r, y }, { x - r * .92f, y - r * .55f * in }, { x - r * .4f, y - r * .92f * in }, { x + r * .4f, y - r * .92f * in },
            { x + r * .92f, y - r * .55f * in }, { x + r, y } }, Paint::slope(hex(0xE8A652), hex(0x9C571E), { x, y - r }, { x, y }));
        for (int k = -1; k <= 1; ++k) c.line({ { x + r * (.42f * (float)k - .13f), y - r * .32f * in },
            { x + r * (.42f * (float)k + .13f), y - r * .74f * in } }, r * .09f, hex(0xFBE2B0));
    }
    lockup(c, c.W() * .5f, c.H() * (shelf + 1.03f) * .5f, c.W() * (c.tall() ? .8f : .5f), "GRINDELL", "BREAD SINCE DAWN", Look::Slab, hex(0xFFE9C0),
        s.in(3.6f));
}
} // namespace

void listTable(std::vector<Listing>& l) {
    l.push_back({ "Orvello cola", Sort::Advert, Wide | Tall, 8, cola });
    l.push_back({ "Fenworth coffee", Sort::Advert, Wide | Tall, 8, coffee });
    l.push_back({ "Kiko soda", Sort::Advert, Wide | Tall, 7.8f, soda });
    l.push_back({ "Brass Anchor beer", Sort::Advert, Wide | Tall, 8, beer, 16, 3 });
    l.push_back({ "Piccolo ice cream", Sort::Advert, Wide | Tall, 8, icecream, 10, 23 });
    l.push_back({ "Mama Rossetti pasta", Sort::Advert, Wide | Tall, 8, pasta });
    l.push_back({ "Crackle crisps", Sort::Advert, Wide | Tall, 7.5f, chips });
    l.push_back({ "Noodle Dock", Sort::Advert, Wide | Tall, 8.4f, ramen });
    l.push_back({ "Grindell bread", Sort::Advert, Wide | Tall, 8, bread, 4, 13 });
}

} // namespace cityscreen
} // namespace pm
