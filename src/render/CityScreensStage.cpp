// CityScreensStage.cpp - trailers, plays, concerts: what is on tonight. None of it exists.
#include "CityScreensShow.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityscreen {
namespace {

// The card every trailer ends on.
void card(const Scene& s, const char* title, const char* line, const char* when, Look face, const Vec3& ink, float from) {
    Canvas& c = s.c;
    const float x = c.W() * .5f, y = c.H() * .5f, k = s.in(from, .8f);
    if (k <= 0) return;
    float h = signtype::fit(title, signtype::face(face), c.W() * .88f, .22f);
    if (c.tall() && signtype::letters(title) > 9) {                 // a long title stands in lines on a tall screen
        const std::vector<std::string> l = signtype::wrap(title, signtype::face(face), .19f, .92f);
        float each = .19f;
        for (const std::string& one : l) each = std::min(each, signtype::fit(one.c_str(), signtype::face(face), .9f, .19f));
        for (size_t i = 0; i < l.size(); ++i) c.text(l[i], x, y + each * 1.35f * ((float)i - .5f * (float)l.size() + .6f), each * (.96f + .04f * k),
            face, Paint(ink, k));
        h = each * 1.35f * .5f * (float)l.size();
    } else c.text(title, x, y + .4f * h, h * (.96f + .04f * k), face, Paint(ink, k));
    c.text(line, x, y + h * .9f + .10f, signtype::fit(line, signtype::face(Look::Light), c.W() * .86f, .052f), Look::Light,
        Paint(ink, s.in(from + .6f)));
    c.text(when, x, c.H() - (c.tall() ? .07f : .115f), .050f, Look::Grotesk, Paint(ink, s.in(from + 1.0f)));
}
void bars(Canvas& c) { if (!c.tall()) { c.rect(0, 0, c.W(), .09f, Vec3()); c.rect(0, c.H() - .09f, c.W(), .09f, Vec3()); } }

void lastFerry(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), t = s.t;
    if (t < 3.4f) {                                                 // fog, a boat with its lamps lit
        c.fill(Paint::slope(hex(0x0C1A24), hex(0x35566A), { 0, 0 }, { 0, H * .62f }));
        const float x = lerpf(W * .95f, W * .45f, t / 3.4f), y = H * .62f;
        const Vec3 lamp = hex(0xFFC76B);
        skyline(c, H * .60f, .22f, hex(0x203844), 5, .02f * t);
        c.poly({ { x - .30f, y - .02f }, { x + .30f, y - .02f }, { x + .24f, y + .055f }, { x - .25f, y + .055f } }, hex(0x0A1014));
        c.rect(x - .22f, y - .09f, .44f, .07f, hex(0x141E24)); c.rect(x - .15f, y - .15f, .28f, .06f, hex(0x141E24));
        c.rect(x - .02f, y - .24f, .05f, .10f, hex(0x0A1014));
        for (int i = 0; i < 9; ++i) c.rect(x - .20f + .046f * (float)i, y - .07f, .024f, .024f, lamp);
        c.rect(0, y + .05f, W, H - y, Paint::slope(hex(0x1C3340), hex(0x060C10), { 0, y }, { 0, H }));
        for (int i = 0; i < 9; ++i) for (int k = 0; k < 5; ++k) c.rect(x - .20f + .046f * (float)i + .012f * std::sin(t * 3 + (float)(k * 2 + i)),
            y + .075f + .045f * (float)k, .024f, .008f, Paint(lamp, .5f - .09f * (float)k));
        for (int i = 0; i < 6; ++i) { const float q = std::fmod(spread(i) + t * .03f, 1.0f) * (W + 1) - .5f;
            c.oval(q, H * (.45f + .05f * (float)i), .5f, .05f, Paint(hex(0x9FB8C4), .10f)); }
        c.text("SHE MISSED IT BY A MINUTE.", W * .5f, H - .14f, c.tall() ? .055f : .060f, Look::Light, Paint(hex(0xE8EEF0), s.during(.8f, 3.3f)));
    } else if (t < 6.4f) {                                          // two people under one lamp on a pier
        c.fill(Paint::slope(hex(0x0A1218), hex(0x223A46), { 0, 0 }, { 0, H }));
        const float x = W * .5f, f = H * .82f, apart = lerpf(.30f, .11f, ease((t - 3.4f) / 2.6f));
        c.rect(0, f, W, H - f, hex(0x101A1E));
        c.poly({ { x - .02f, H * .20f }, { x + .02f, H * .20f }, { x + .40f, f }, { x - .40f, f } },
            Paint::slope(hex(0xFFD68A), hex(0xFFD68A), { 0, H * .2f }, { 0, f }, .55f, .10f));
        c.oval(x, f + .02f, .42f, .05f, Paint(hex(0xFFD68A), .25f));
        c.line({ { x + .30f, f }, { x + .30f, H * .18f }, { x, H * .16f } }, .012f, hex(0x05080A));
        Pose p; p.legL = .12f; p.legR = -.12f; p.armL = .1f;
        figure(c, x - apart, f + .015f, .46f, p, hex(0xB98A6A), hex(0x7A2430), hex(0x2A1418), true);
        p.armL = .5f * ease((t - 5.2f) / .8f); figure(c, x + apart, f + .015f, .50f, p, hex(0x7A503A), hex(0x25323A), hex(0x161C20));
        for (int i = 0; i < 40; ++i) { const float q = spread(i) * W, r = std::fmod(spread(i + 50) + t * 1.7f, 1.0f) * H;
            c.line({ { q, r }, { q - .012f, r + .05f } }, .003f, Paint(hex(0xB9CCD6), .4f)); }
        c.text("HE HAD THE TIDE TABLE.", x, H - .14f, c.tall() ? .055f : .060f, Look::Light, Paint(hex(0xE8EEF0), s.during(4.0f, 6.3f)));
    } else {
        c.fill(Paint::slope(hex(0x04080B), hex(0x16303C), { 0, 0 }, { 0, H }));
        card(s, "THE LAST FERRY", "NILA ORSETTI   TOBIAS WREN", "IN CINEMAS FRIDAY", Look::Roman, hex(0xF2E6CF), 6.3f);
    }
    bars(c);
    c.veil(Vec3(), std::max(1 - s.in(0, .5f), std::max(0.0f, 1 - std::fabs(t - 3.4f) * 5) + std::max(0.0f, 1 - std::fabs(t - 6.4f) * 5)));
}

void heist(const Scene& s) {                                        // cut on the beat, two colours and black
    Canvas& c = s.c;
    const Vec3 a = hex(0xFFB400), k = hex(0x0B0B0D);
    const float beat = .55f, W = c.W(), H = c.H(), in = std::fmod(s.t, beat) / beat;
    const int n = (int)(s.t / beat);
    if (n >= 10) { c.fill(a); card(s, "NINE TENTHS", "OF THE LAW", "OPENS THE 14TH", Look::Heavy, k, 10 * beat); return; }
    c.fill(n & 1 ? a : k);
    const Vec3 ink = n & 1 ? k : a;
    const float x = W * .5f, y = H * .5f;
    if (n < 9 && n % 3 == 0) {                                      // the crew, one after another
        const int who = n / 3;
        static const char* const name[3] = { "THE LOCK", "THE DRIVER", "THE AUNT" };
        auto h = c.turned(x + .05f * (in - .5f), 0, 0, 1);
        c.oval(0, y - .02f, .15f, .19f, ink);
        c.blob({ { -.36f, H + .02f }, { -.30f, y + .30f }, { 0, y + .20f }, { .30f, y + .30f }, { .36f, H + .02f } }, ink);
        if (who == 0) { c.oval(0, y - .16f, .24f, .035f, ink); c.rect(-.14f, y - .33f, .28f, .17f, ink);
            c.rect(-.14f, y - .20f, .28f, .03f, n & 1 ? a : k); }
        if (who == 1) { for (float e : { -.065f, .065f }) c.disc(e, y - .03f, .055f, n & 1 ? a : k);
            c.line({ { -.02f, y - .03f }, { .02f, y - .03f } }, .015f, n & 1 ? a : k); }
        if (who == 2) { c.disc(0, y - .22f, .08f, ink); c.line({ { -.05f, y + .08f }, { .05f, y + .08f } }, .012f, n & 1 ? a : k); }
        h.back();
        c.text(name[who], x, H - .13f, .10f, Look::Heavy, n & 1 ? a : k);
    } else if (n % 3 == 1) {                                        // a safe's dial, turned
        c.disc(x, y, .36f, ink);
        auto h = c.turned(x, y, 4 * swing(in) + (float)n);
        const Vec3 b = n & 1 ? a : k;
        for (int i = 0; i < 40; ++i) { const float q = TWO_PI * (float)i / 40.0f, u = i % 5 ? .31f : .28f;
            c.line({ { std::cos(q) * .34f, std::sin(q) * .34f }, { std::cos(q) * u, std::sin(q) * u } }, .008f, b); }
        c.disc(0, 0, .16f, b); c.rect(-.025f, -.15f, .05f, .30f, ink);
    } else {                                                        // a car, two lamps, coming
        const float z = .3f + .9f * in;
        for (float e : { -1.0f, 1.0f }) { c.disc(x + e * .20f * z, y, .055f * z, ink);
            c.disc(x + e * .20f * z, y, .28f * z, Paint::glow(a, { x + e * .20f * z, y }, .28f * z, .6f)); }
        c.pill(x - .32f * z, y - .10f * z, .64f * z, .22f * z, .05f * z, Paint(ink, .35f));
        c.poly({ { x - .20f * z, y - .10f * z }, { x - .13f * z, y - .24f * z }, { x + .13f * z, y - .24f * z }, { x + .20f * z, y - .10f * z } },
            Paint(ink, .35f));
    }
    bars(c);
}

void deepOne(const Scene& s) {                                      // something under the harbour
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), t = s.t;
    c.fill(Paint::slope(hex(0x0B4A55), hex(0x010608), { 0, 0 }, { 0, H * .9f }));
    for (int i = 0; i < 5; ++i) { const float q = W * (.1f + .2f * (float)i) + .05f * std::sin(t * .5f + (float)i);
        c.poly({ { q, 0 }, { q + .06f, 0 }, { q + .22f, H * .8f }, { q - .10f, H * .8f } },
        Paint::slope(hex(0x8FE3DF), hex(0x8FE3DF), { 0, 0 }, { 0, H * .8f }, .22f, 0)); }
    for (int i = 0; i < 40; ++i) c.disc(spread(i) * W, std::fmod(spread(i + 70) + t * .02f, 1.0f) * H, .003f, Paint(hex(0xBFEFEA), .5f));
    // An eye opens, too large for the picture.
    const float open = ease(s.in(3.2f, 1.4f)), x = W * .5f, y = H * .62f, r = c.tall() ? .40f : .46f, blink = s.t > 6 && s.t < 6.25f ? .1f : 1;
    if (open > 0) {
        c.oval(x, y, r * 1.5f, r * .80f * open * blink, hex(0x061014));
        c.oval(x, y, r * 1.35f, r * .66f * open * blink, Paint::round(hex(0xF2D24A), hex(0x7A3A08), { x, y }, r * 1.3f));
        c.oval(x + .05f * std::sin(t), y, r * .13f, r * .60f * open * blink, hex(0x020304));
        for (int i = 0; i < 26; ++i) { const float a = TWO_PI * (float)i / 26.0f;
            c.line({ { x + std::cos(a) * r * .3f, y + std::sin(a) * r * .3f * open * blink },
            { x + std::cos(a) * r * 1.2f, y + std::sin(a) * r * .58f * open * blink } }, .006f, Paint(hex(0x5A2A04), .5f)); }
    }
    // the diver, with a lamp and no idea
    const float dx = W * .5f + .35f * std::cos(t * .4f + 2), dy = H * .25f + .05f * t * .3f, up = 1 - s.in(5.0f, .4f);
    if (up > 0) {
        auto h = c.turned(dx, dy, .4f, .5f);
        c.poly({ { .1f, 0 }, { .7f, -.18f }, { .7f, .30f } }, Paint::slope(hex(0xFFF6C8), hex(0xFFF6C8), { .1f, 0 }, { .7f, 0 }, .5f * up, 0));
        c.disc(0, 0, .075f, Paint(hex(0xC9A24A), up)); c.disc(.03f, 0, .04f, Paint(hex(0x0A2A30), up));
        c.line({ { -.05f, .05f }, { -.22f, .16f }, { -.38f, .12f } }, .08f, Paint(hex(0x3A3A34), up));
        c.line({ { -.05f, .09f }, { .10f, .18f } }, .035f, Paint(hex(0x3A3A34), up));
    }
    if (t > 6.6f) { c.veil(Vec3(), s.in(6.6f, .3f));
        card(s, "PIER NINETEEN", "IT WAS THERE FIRST", "NOT FOR CHILDREN", Look::Narrow, hex(0xF2D24A), 6.8f); }
    bars(c);
}

void pigeonPost(const Scene& s) {                                   // a drawn film, for Saturday mornings
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), t = s.t;
    c.fill(Paint::slope(hex(0x59C3E8), hex(0xFDEBB3), { 0, 0 }, { 0, H }));
    skyline(c, H, .40f, hex(0x8FB6C6), 22, t * .06f); skyline(c, H, .24f, hex(0x4D7D95), 77, t * .20f);
    const float x = W * (c.tall() ? .5f : .36f), y = H * (c.tall() ? .52f : .58f) + .05f * std::sin(t * 2.4f), flap = std::sin(t * 13);
    auto h = c.turned(x, y, -.10f + .08f * std::sin(t * 1.3f), 1.15f);
    c.poly({ { -.20f, .0f }, { -.40f, -.05f }, { -.42f, .04f }, { -.37f, .10f }, { -.18f, .09f } }, hex(0x6B7686));
    c.blob({ { -.22f, .02f }, { -.05f, -.12f }, { .14f, -.10f }, { .17f, .04f }, { .06f, .15f }, { -.12f, .14f } }, hex(0x9AA6B8));
    c.disc(.17f, -.13f, .10f, hex(0x6E7FA6)); c.ring(.12f, -.045f, .085f, .035f, hex(0x4FAF8E), .2f, 2.6f);
    c.poly({ { .26f, -.15f }, { .35f, -.11f }, { .26f, -.09f } }, hex(0xF2A03D));
    c.disc(.19f, -.15f, .036f, Vec3(1, 1, 1)); c.disc(.20f, -.15f, .018f, hex(0x1A1A22));
    c.line({ { .14f, -.20f }, { .22f, -.215f } }, .012f, hex(0x3A4560));
    c.poly({ { -.12f, -.02f }, { .06f, -.02f }, { -.02f, -.02f - .30f * flap }, { -.16f, -.02f - .26f * flap } }, hex(0x7F8CA0));
    // a postman's cap
    c.poly({ { .10f, -.23f }, { .25f, -.24f }, { .23f, -.31f }, { .12f, -.30f } }, hex(0x2B59C3)); c.rect(.20f, -.255f, .10f, .018f, hex(0x1A3A8A));
    auto l = c.turned(.02f, .20f, .1f * std::sin(t * 3)); c.rect(-.09f, 0, .18f, .12f, hex(0xFFFDF2));
    c.line({ { -.09f, 0 }, { 0, .065f }, { .09f, 0 } }, .007f, hex(0xC9B89A)); c.disc(0, .065f, .017f, hex(0xD8344A)); l.back();
    h.back();
    const char* const one = "PIGEON POST";
    const std::vector<std::string> each = signtype::split(one);
    const float size = signtype::fit(one, signtype::face(Look::Heavy), W * .9f, .20f);
    float pen = W * .5f - .5f * signtype::measure(one, signtype::face(Look::Heavy), size) - .02f;
    for (size_t i = 0; i < each.size(); ++i) {                      // letters bounce in like balls
        const float w = each[i] == " " ? size * .4f : signtype::measure(each[i].c_str(), signtype::face(Look::Heavy), size) + size * .12f,
            k = bounce(s.in(.5f + .08f * (float)i, .4f));
        static const Vec3 col[4] = { hex(0xE63946), hex(0xFFB703), hex(0xFFFFFF), hex(0x2B59C3) };
        if (k > 0 && each[i] != " ") c.text(each[i], pen + .5f * w, H * .22f + .2f * (1 - k) + .012f * std::sin(t * 3 + (float)i), size, Look::Heavy,
            col[i % 4]);
        pen += w;
    }
    c.text("NEITHER SNOW, NOR RAIN, NOR CATS", W * .5f, H - .045f,
        signtype::fit("NEITHER SNOW, NOR RAIN, NOR CATS", signtype::face(Look::Grotesk), W * .92f, .062f), Look::Grotesk, hex(0x16324A));
}

void brass(const Scene& s) {                                        // the musical: a kick line in front of a sunburst
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), x = W * .5f, f = H * .84f;
    c.fill(hex(0x6B0F1A));
    for (int i = 0; i < 24; i += 2) { const float a = TWO_PI * ((float)i / 24.0f) + s.t * .15f, b = a + TWO_PI / 24.0f;
        c.poly({ { x, f - .1f }, { x + 2.2f * std::cos(a), f - .1f + 2.2f * std::sin(a) }, { x + 2.2f * std::cos(b), f - .1f + 2.2f * std::sin(b) }
        }, hex(0x9C1B2A)); }
    c.rect(0, f, W, H - f, hex(0x2A0508));
    const int n = c.tall() ? 4 : 7;
    for (int i = 0; i < n; ++i) {
        const float beat = s.t * 5.0f, kick = std::max(0.0f, std::sin(beat)), hop = .02f * std::fabs(std::sin(beat));
        Pose p;
        if ((int)(beat / TWO_PI) & 1) { p.legL = 1.9f * kick; p.shinL = -.2f * (1 - kick); }
            else { p.legR = 1.9f * kick; p.shinR = -.2f * (1 - kick); }
        p.armL = 1.2f; p.armR = -1.2f; p.foreL = .3f; p.foreR = -.3f; p.lean = -.12f * kick;
        const float q = W * ((float)i + .5f) / (float)n;
        figure(c, q, f + .02f - hop, .44f, p, i % 3 == 1 ? hex(0x6B4430) : i % 3 ? hex(0xE0AE8A) : hex(0xA8714E), hex(0xF2C14E), hex(0xF2C14E), true);
        c.oval(q - .02f, f + .02f - hop - .435f, .045f, .012f, hex(0x1A1A1A)); c.rect(q - .045f, f + .02f - hop - .495f, .05f, .06f, hex(0x1A1A1A));
    }
    for (int i = 0; i < 40; ++i) {                                  // bulbs round the frame, running
        const float u = (float)i / 40.0f * 2 * (W + H), m = .035f;
        const Pt p = u < W ? Pt{ u, m } : u < W + H ? Pt{ W - m, u - W } : u < 2 * W + H ? Pt{ 2 * W + H - u, H - m } : Pt{ m, 2 * (W + H) - u };
        c.disc(p.x, p.y, .016f, (i + (int)(s.t * 8)) % 3 ? hex(0x7A4A12) : hex(0xFFF1B8));
    }
    c.fitted("BRASS!", x, H * (c.tall() ? .28f : .29f), W * (c.tall() ? .80f : .62f), .20f, Look::Slab, hex(0xF9D976));
    c.text("THE LOUDEST SHOW BELOW 50TH", x, H * (c.tall() ? .34f : .38f), c.tall() ? .046f : .052f, Look::Grotesk, hex(0xFBE9C6));
    c.text("MERIDIAN THEATRE  \xC2\xB7  NIGHTLY AT 8", x, H - .075f,
        signtype::fit("MERIDIAN THEATRE  \xC2\xB7  NIGHTLY AT 8", signtype::face(Look::Grotesk), W * .86f, .05f), Look::Grotesk, hex(0xFBE9C6));
}

void lantern(const Scene& s) {                                      // the play: a stair, a door, somebody with a light
    Canvas& c = s.c;
    const float W = c.W(), H = c.H();
    c.fill(hex(0x0B0A12));
    const int steps = 11;
    const float go = s.in(.5f, 6.0f), at = go * (float)(steps - 1), rise = H * .60f / (float)steps, tread = W * .9f / (float)steps, x0 = W * .05f,
        y0 = H * .88f;
    const int k = (int)at;
    const Pt l{ x0 + tread * (at + .7f), y0 - rise * (at + 1) - .22f };
    for (int i = 0; i < steps; ++i) {
        const float x = x0 + tread * (float)i, y = y0 - rise * (float)(i + 1), lit = saturate(1 - std::fabs((float)i - at) * .22f);
        c.rect(x, y, tread + .003f, H - y, lerp(hex(0x14121E), hex(0x7A5630), lit * .7f));
        c.rect(x, y, tread + .003f, .010f, lerp(hex(0x1E1B2C), hex(0xFFC76B), lit));
    }
    c.disc(l.x, l.y, .55f, Paint::glow(hex(0xFFB24D), l, .55f, .75f + .1f * std::sin(s.t * 9)));
    Pose p; const float w = std::fmod(at, 1.0f) * PI; p.legL = .5f * std::sin(w); p.shinL = -.6f * std::sin(w); p.armL = 1.1f; p.foreL = .4f;
    figure(c, x0 + tread * (at + .4f), y0 - rise * (float)(k + 1) - rise * ease(std::fmod(at, 1.0f)) + .01f, .34f, p, hex(0xC98E63), hex(0x3A2A4A),
        hex(0x20182C), true);
    c.rect(l.x - .018f, l.y - .025f, .036f, .05f, hex(0xFFE9A8)); c.line({ { l.x, l.y - .025f }, { l.x, l.y - .05f } }, .006f, hex(0xFFE9A8));
    c.rect(W * .90f, y0 - rise * (float)steps - .34f, .16f, .34f, hex(0x2A1E16));
    c.rect(W * .90f, y0 - rise * (float)steps - .34f, .05f * go, .34f, hex(0xFFDFA0));
    const std::vector<std::string> t = c.tall() ? std::vector<std::string>{ "A LANTERN", "ON THE", "STAIR" } : std::vector<std::string>{ "A LANTERN", "ON THE STAIR" };
    for (size_t i = 0; i < t.size(); ++i) c.text(t[i], W * .06f, H * .15f + .135f * (float)i, c.tall() ? .095f : .11f, Look::Roman,
        Paint(hex(0xF3E3C3), s.in(.6f + .5f * (float)i)), At::Left);
    c.text("400TH NIGHT", W * .06f, H - .06f, .055f, Look::Grotesk, Paint(hex(0xFFB24D), s.in(2.2f)), At::Left);
}

void violet(const Scene& s) {                                       // a concert, or the noise of it
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), beat = std::fmod(s.t * 2.1f, 1.0f), hit = (1 - beat) * (1 - beat);
    c.fill(hex(0x120422));
    for (int i = 0; i < 14; ++i) {                                  // rows of a voice, one behind another
        const float y = H * (.40f + .045f * (float)i);
        std::vector<Pt> p{ { -.05f, H + .05f } };
        for (int k = 0; k <= 40; ++k) {
            const float q = (float)k / 40.0f, u = (q - .5f) * 2, bell = std::exp(-6 * u * u),
                v = bell * (.05f + .16f * std::fabs(std::sin(q * 31 + (float)i * 1.7f + s.t * 3) * std::sin(q * 13 - s.t * 2 + (float)i))
                + .05f * hit);
            p.push_back({ q * (W + .1f) - .05f, y - v });
        }
        p.push_back({ W + .05f, H + .05f });
        c.poly(p, hex(0x120422));
        p.erase(p.begin()); p.pop_back();
        c.line(p, .007f, lerp(hex(0x7A2BFF), hex(0xFF4FD8), (float)i / 13.0f));
    }
    const float jump = hit > .75f ? .014f : 0;
    c.fitted("VIOLET STATIC", W * .5f - jump, H * .20f, W * .90f, .20f, Look::Wide, Paint(hex(0x2BE8FF), .8f));
    c.fitted("VIOLET STATIC", W * .5f + jump, H * .20f, W * .90f, .20f, Look::Wide, Paint(hex(0xFFE8FF), .92f));
    c.text("PIER 40  \xC2\xB7  SATURDAY  \xC2\xB7  BRING NOTHING", W * .5f, H * .20f + .08f,
        signtype::fit("PIER 40  \xC2\xB7  SATURDAY  \xC2\xB7  BRING NOTHING", signtype::face(Look::Grotesk), W * .88f, .05f), Look::Grotesk,
        hex(0xFF9BEA));
}

void swans(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), f = H * .86f, x = W * (c.tall() ? .5f : .30f);
    c.fill(Paint::slope(hex(0x0E1E3A), hex(0x4F7FA8), { 0, 0 }, { 0, H }));
    c.disc(x, H * .42f, .36f, hex(0xE9F1F5)); c.oval(x, f + .02f, .6f, .05f, Paint(hex(0xBFD9E8), .5f));
    const float t = s.t * .9f, turn = std::cos(t * 3.4f), up = .035f * ease(.5f + .5f * std::sin(t * 1.1f));
    const Vec3 white = hex(0xFFFFFF), shade = hex(0xB9CAD8), skin = hex(0xE8C4AC);
    // On one toe, the other foot at the knee, arms up: turned about, everything narrows.
    const float y = f - up;
    c.line({ { x, y }, { x + .005f, y - .30f } }, .030f, skin);
    c.poly({ { x - .012f, y - .05f }, { x + .016f, y - .05f }, { x + .004f, f - up + .012f } }, hex(0xF3B7B7));
    c.line({ { x, y - .31f }, { x + .17f * turn, y - .22f }, { x + .01f, y - .15f } }, .030f, skin);
    for (int i = 0; i < 16; ++i) { const float a = PI * (float)i / 15.0f;
        c.line({ { x, y - .34f }, { x + std::cos(a) * .24f, y - .325f + .045f * std::sin(a) + .010f * std::sin(t * 9 + (float)i) } }, .045f,
        i & 1 ? white : shade); }
    c.blob({ { x - .05f, y - .52f }, { x + .05f, y - .52f }, { x + .035f, y - .36f }, { x - .035f, y - .36f } }, white);
    for (float e : { -1.0f, 1.0f }) c.line(Canvas::smooth({ { x + e * .045f, y - .51f }, { x + e * (.09f + .07f * std::fabs(turn)), y - .62f },
        { x + e * .03f, y - .74f } }, false), .021f, skin);
    c.line({ { x, y - .52f }, { x, y - .58f } }, .026f, skin); c.oval(x + .008f * turn, y - .61f, .034f, .043f, skin);
    c.oval(x - .012f * turn, y - .635f, .034f, .030f, hex(0x2A1A14));
    const float tx = c.tall() ? W * .5f : W * .77f;
    lockup(c, tx, H * (c.tall() ? .11f : .42f), c.tall() ? .84f : .70f, "SWAN, AGAIN", "THE LINDEN HALL BALLET", Look::Didone, white, s.in(.5f, 1));
    if (!c.tall()) c.text("SEATS FROM NINE DOLLARS", tx, H * .68f, .042f, Look::Light, Paint(white, s.in(1.6f)));
}

void larry(const Scene& s) {                                        // the late show, from behind the desk
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), x = W * .5f, y = H * .80f;
    const Vec3 lamp = hex(0xFFD479);
    c.fill(hex(0x14204A)); skyline(c, y, .50f, hex(0x0A1130), 40, 0, &lamp);
    for (float e : { -1.0f, 1.0f }) c.poly({ { x + e * W * .5f, 0 }, { x + e * W * .30f, 0 }, { x + e * W * .38f, H * .5f },
        { x + e * W * .5f, H * .8f } }, hex(0x8A1C2B));
    const float laugh = std::fabs(std::sin(s.t * 9)) * (std::fmod(s.t, 2.6f) > 1.6f ? 1.0f : .15f);
    c.blob({ { x - .26f, y }, { x - .22f, y - .20f }, { x, y - .28f }, { x + .22f, y - .20f }, { x + .26f, y } }, hex(0x3A3F55));
    c.poly({ { x - .07f, y - .27f }, { x + .07f, y - .27f }, { x, y - .08f } }, Vec3(1, 1, 1));
    c.poly({ { x - .02f, y - .24f }, { x + .02f, y - .24f }, { x + .03f, y - .10f }, { x, y - .07f }, { x - .03f, y - .10f } }, hex(0xD8344A));
    c.oval(x, y - .40f + .008f * laugh, .115f, .145f, hex(0xE6B592));
    c.blob({ { x - .12f, y - .42f }, { x - .11f, y - .54f }, { x, y - .57f }, { x + .12f, y - .53f }, { x + .12f, y - .42f }, { x + .07f, y - .49f },
        { x - .05f, y - .50f } }, hex(0xC9C9C9));
    for (float e : { -.045f, .045f }) { c.oval(x + e, y - .42f, .016f, .012f * (1 - .5f * laugh), hex(0x1A1A22));
        c.ring(x + e, y - .42f, .036f, .007f, hex(0x1A1A22)); }
    c.oval(x, y - .335f, .042f, .010f + .026f * laugh, hex(0x5A1418));
    c.rect(x - .42f, y - .03f, .84f, .28f, hex(0x6A3D20)); c.rect(x - .45f, y - .05f, .90f, .035f, hex(0x9A6236));
    c.pill(x + .22f, y - .13f, .07f, .085f, .01f, hex(0xF2F2F2));
    c.fitted("LATE WITH LARRY", x, H * .15f, W * (c.tall() ? .86f : .7f), .13f, Look::High, hex(0xFFE08A));
    c.text("CHANNEL SEVENTEEN  \xC2\xB7  11.30", x, H - .05f, .050f, Look::Grotesk, Vec3(1, 1, 1));
}

void circus(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), x = W * .5f;
    for (int i = 0; i < 16; ++i) { const float a = PI * (float)i / 16.0f, b = PI * (float)(i + 1) / 16.0f;
        c.poly({ { x, H * .04f }, { x + 2.4f * std::cos(a), H * .04f + 2.4f * std::sin(a) },
        { x + 2.4f * std::cos(b), H * .04f + 2.4f * std::sin(b) } }, i & 1 ? hex(0xF6E7C1) : hex(0xC8352B)); }
    c.rect(0, H * .84f, W, H * .16f, hex(0xE0B060)); c.oval(x, H * .86f, .55f, .07f, hex(0xF0CC84));
    const float swingA = .75f * std::sin(s.t * 2.1f);
    auto h = c.turned(x, 0, swingA * .8f);                          // the one on the trapeze
    for (float e : { -.09f, .09f }) c.line({ { e, 0 }, { e, H * .42f } }, .006f, hex(0x3A2A1A));
    c.line({ { -.12f, H * .42f }, { .12f, H * .42f } }, .014f, hex(0x3A2A1A));
    { auto u = c.turned(0, H * .42f, PI); Pose p; p.armL = 2.9f; p.armR = -2.9f; p.legL = .25f; p.legR = -.10f; p.shinL = -1.5f;
        figure(c, 0, .20f, .36f, p, hex(0xD9A98A), hex(0x2A7A9A), hex(0x1D5A74)); }
    h.back();
    for (int i = 0; i < 5; ++i) {                                   // and a bear who can juggle
        const float a = s.t * 3.2f + TWO_PI * (float)i / 5.0f;
        static const Vec3 ball[5] = { hex(0xE63946), hex(0x2A9D8F), hex(0xFFB703), hex(0x26547C), hex(0xFFFFFF) };
        c.disc(x + .20f * std::cos(a), H * .68f - .16f + .15f * std::sin(a) * (std::sin(a) < 0 ? 1.3f : .3f), .030f, ball[i]);
    }
    const float by = H * .87f; const Vec3 fur = hex(0x5A3A22);
    c.oval(x, by - .11f, .12f, .13f, fur); c.disc(x, by - .27f, .075f, fur);
    for (float e : { -1.0f, 1.0f }) { c.disc(x + e * .06f, by - .33f, .028f, fur);
        c.line({ { x + e * .09f, by - .16f }, { x + e * .18f, by - .24f - .03f * std::sin(s.t * 6.4f + e) } }, .05f, fur);
        c.oval(x + e * .07f, by, .05f, .025f, fur); c.disc(x + e * .025f, by - .28f, .008f, Vec3()); }
    c.oval(x, by - .25f, .032f, .024f, hex(0xC99A6A)); c.disc(x, by - .258f, .010f, Vec3());
    c.poly({ { x - .05f, by - .335f }, { x + .05f, by - .335f }, { x, by - .42f } }, hex(0xE63946));
    c.pill(x - W * .43f, H * .10f, W * .86f, .19f, .03f, hex(0x26305A));
    c.fitted("CIRCUS PALOMAR", x, H * .10f + .14f, W * .80f, .11f, Look::Slab, hex(0xFFD76B));
}

void museum(const Scene& s) {                                       // squares of colour that breathe: the picture is the advert
    Canvas& c = s.c;
    const float W = c.W(), H = c.H();
    c.fill(hex(0xEDE8DE));
    const int nx = c.tall() ? 4 : 7, ny = c.tall() ? 6 : 4;
    const float d = std::min(W * .92f / (float)nx, H * .74f / (float)ny), x0 = .5f * (W - d * (float)nx), y0 = H * .04f;
    static const Vec3 pal[7] = { hex(0x1D3557), hex(0xE63946), hex(0xF1C453), hex(0x457B9D), hex(0xEFA48B), hex(0x2A6F4E), hex(0x222222) };
    for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) {
        const int k = i + j * 9 + s.turn * 31;
        const float p = s.t * .35f + spread(k) * 4, q = p - std::floor(p), now = ease((q - .8f) / .2f), x = x0 + d * (float)i, y = y0 + d * (float)j,
            m = d * .04f, w = d - 2 * m;
        const Vec3 a = pal[(int)(spread(k * 7 + (int)p) * 7) % 7], b = pal[(int)(spread(k * 7 + (int)p + 1) * 7) % 7];
        c.rect(x + m, y + m, w, w, a);
        if (now > 0) c.rect(x + m, y + m, w * now, w, b);
        const int look = (int)(spread(k + 3) * 4);
        const Vec3 f = pal[(int)(spread(k * 5 + 2) * 7) % 7];
        if (look == 0) c.disc(x + .5f * d, y + .5f * d, w * .36f, f);
            else if (look == 1) c.poly({ { x + m, y + m + w }, { x + m + w, y + m + w }, { x + m + w, y + m } }, f);
            else if (look == 2) c.ring(x + .5f * d, y + .5f * d, w * .30f, w * .14f, f, s.t * .4f, s.t * .4f + PI);
    }
    c.fitted("ORDINARY COLOURS", W * .5f, H * .89f, W * .9f, .085f, Look::Grotesk, hex(0x222222));
    c.text("THE HAMILTON MUSEUM  \xC2\xB7  FREE ON THURSDAYS", W * .5f, H * .96f,
        signtype::fit("THE HAMILTON MUSEUM  \xC2\xB7  FREE ON THURSDAYS", signtype::face(Look::Light), W * .9f, .045f), Look::Light, hex(0x222222));
}
} // namespace

void listStage(std::vector<Listing>& l) {
    l.push_back({ "The Last Ferry", Sort::Show, Wide | Tall, 10, lastFerry });
    l.push_back({ "Nine Tenths", Sort::Show, Wide | Tall, 10, heist });
    l.push_back({ "Pier Nineteen", Sort::Show, Wide | Tall, 11, deepOne, 19, 5 });
    l.push_back({ "Pigeon Post", Sort::Show, Wide | Tall, 9, pigeonPost, 6, 21 });
    l.push_back({ "Brass!", Sort::Show, Wide | Tall, 9, brass });
    l.push_back({ "A Lantern on the Stair", Sort::Show, Wide | Tall, 9, lantern });
    l.push_back({ "Violet Static", Sort::Show, Wide | Tall, 8, violet, 12, 5 });
    l.push_back({ "Swan, Again", Sort::Show, Wide | Tall, 9, swans });
    l.push_back({ "Late with Larry", Sort::Show, Wide | Tall, 8, larry, 17, 2 });
    l.push_back({ "Circus Palomar", Sort::Show, Wide | Tall, 9, circus, 7, 22 });
    l.push_back({ "Ordinary Colours", Sort::Art, Wide | Tall, 10, museum });
}

} // namespace cityscreen
} // namespace pm
