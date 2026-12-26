// Pictures, and what stands in a kitchen.
#include "NyHomesKit.h"

namespace pm {
namespace nyhome {
namespace {
using K = NySkin;

// A canvas between x0..x1 and y0..y1 on which one paints in layers, back to front.
struct Canvas {
    Pen& p;
    float w, h, y0, z;
    int coats = 0;
    Vec3 at(float u, float v, float lift = 0) const { return Vec3((u - .5f) * w, y0 + v * h, z + lift); }
    void next() { ++coats; }
    float up() const { return .0007f * (float)coats; }
    void rect(float u0, float u1, float v0, float v1, const Vec3& col) { p.face(p.of(K::Plaster), (u0 - .5f) * w, (u1 - .5f) * w, y0 + v0 * h, y0 + v1 * h, z + up(), col); }
    // Four corners anywhere on the canvas.
    void quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
        auto q = [&](const Vec3& t) { return at(clampf(t.x, 0, 1), clampf(t.y, 0, 1), up()); };
        p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), q(a), q(b), q(c), q(d), col);
    }
    void line(float u0, float v0, float u1, float v1, float thick, const Vec3& col) {
        const float dx = (u1 - u0) * w, dy = (v1 - v0) * h, l = std::max(1e-4f, std::sqrt(dx * dx + dy * dy)), nx = -dy / l * thick * .5f / w, ny = dx / l * thick * .5f / h;
        quad(Vec3(u0 + nx, v0 + ny, 0), Vec3(u1 + nx, v1 + ny, 0), Vec3(u1 - nx, v1 - ny, 0), Vec3(u0 - nx, v0 - ny, 0), col);
    }
    void round(float u, float v, float r, const Vec3& col, int sides = 14) { p.disc(p.of(K::Plaster), at(u, v, up()), Vec3(0, 0, 1), r, col, sides); }
    void oval(float u, float v, float ru, float rv, const Vec3& col, int sides = 12) {
        for (int i = 0; i < sides / 2; ++i) {
            const float a = PI * (float)i / (float)(sides / 2), b = PI * (float)(i + 1) / (float)(sides / 2);
            quad(Vec3(u + ru * std::cos(a), v + rv * std::sin(a), 0), Vec3(u + ru * std::cos(b), v + rv * std::sin(b), 0), Vec3(u + ru * std::cos(b), v - rv * std::sin(b), 0), Vec3(u + ru * std::cos(a), v - rv * std::sin(a), 0), col);
        }
    }
    // From one colour below to another above, in bands as a brush leaves them.
    void sky(float v0, float v1, const Vec3& low, const Vec3& high, int bands) { for (int i = 0; i < bands; ++i) rect(0, 1, lerpf(v0, v1, (float)i / (float)bands), lerpf(v0, v1, (float)(i + 1) / (float)bands), lerp(low, high, ((float)i + .5f) / (float)bands)); }
};
Canvas framed(Pen& p, float w, float h, const Coat& c, float wide, bool mount) {
    frameOf(p, w, h, 0, wide, .035f, c);
    p.slab(K::Softwood, -.5f * w + .5f * wide, .5f * w - .5f * wide, .5f * wide, h - .5f * wide, .002f, .012f, ink::pine * .5f, Back);
    Canvas k{ p, w - 2 * wide, h - 2 * wide, wide, .014f };
    if (mount) { p.face(p.of(K::Paper), -.5f * k.w, .5f * k.w, wide, h - wide, .014f, ink::paper); const float m = .05f; return Canvas{ p, k.w - 2 * m, k.h - 2 * m, wide + m, .016f }; }
    return k;
}
}

void frameOf(Pen& p, float w, float h, float y0, float wide, float deep, const Coat& c) {
    const float x = .5f * w;
    p.slab(K::Wood, -x, x, y0, y0 + wide, 0, deep, c.a, Whole);
    p.slab(K::Wood, -x, x, y0 + h - wide, y0 + h, 0, deep, c.a, Whole);
    for (float s : { -x, x - wide }) p.slab(K::Wood, s, s + wide, y0 + wide, y0 + h - wide, 0, deep, c.a, Whole);
    // A bead along the inner edge, in the second colour.
    const float in = x - wide, b = .006f;
    p.slab(K::Wood, -in, in, y0 + wide, y0 + wide + b, .010f, deep - .006f, c.b, Top | Front);
    p.slab(K::Wood, -in, in, y0 + h - wide - b, y0 + h - wide, .010f, deep - .006f, c.b, Under | Front);
    p.slab(K::Wood, -in, -in + b, y0 + wide + b, y0 + h - wide - b, .010f, deep - .006f, c.b, Right | Front);
    p.slab(K::Wood, in - b, in, y0 + wide + b, y0 + h - wide - b, .010f, deep - .006f, c.b, Left | Front);
}

void drawPicture(Pen p, int n, const Coat& c) {
    Dice g(0xA127u + (uint32_t)n * 97u);
    switch (n) {
    case 0: {                                                      // a bridge, seen from the water at dusk
        Canvas k = framed(p, 1.10f, .75f, c, .045f, false);
        k.sky(.34f, 1, Vec3(.70f, .32f, .12f), Vec3(.08f, .10f, .26f), 9);
        k.sky(0, .34f, Vec3(.03f, .05f, .10f), Vec3(.22f, .14f, .14f), 5); k.next();
        for (int i = 0; i < 17; ++i) { const float a = (float)i / 17.0f, h = g.in(.05f, .20f) * (1.1f - std::fabs(a - .6f)); k.rect(a, a + .062f, .34f, .34f + h, Vec3(.10f, .08f, .13f) * g.in(.8f, 1.2f)); }
        k.next();
        for (float u : { .27f, .73f }) { k.rect(u - .030f, u - .010f, .20f, .82f, Vec3(.05f, .035f, .04f)); k.rect(u + .010f, u + .030f, .20f, .82f, Vec3(.05f, .035f, .04f)); k.rect(u - .035f, u + .035f, .78f, .84f, Vec3(.05f, .035f, .04f)); k.rect(u - .010f, u + .010f, .60f, .64f, Vec3(.05f, .035f, .04f)); }
        k.rect(0, 1, .42f, .45f, Vec3(.05f, .035f, .04f)); k.next();
        auto cable = [](float u) { const float t = u < .27f ? (u + .19f) / .46f : u > .73f ? (u - .73f) / .46f + (u > .73f ? 0 : 0) : (u - .27f) / .46f; const float x = u < .27f ? t : t; return .46f + .36f * sq(2 * x - 1); };
        for (int i = 0; i < 20; ++i) { const float a = (float)i / 20.0f, b = (float)(i + 1) / 20.0f; k.line(a, cable(a), b, cable(b), .007f, Vec3(.06f, .04f, .05f)); if (i % 2) k.line(a, .45f, a, cable(a), .003f, Vec3(.07f, .05f, .05f)); }
        k.next();
        for (int i = 0; i < 12; ++i) { const float u = g.f() * .95f, v = .32f * g.f(); k.rect(u, u + g.in(.03f, .11f), v, v + .008f, Vec3(.62f, .32f, .13f) * g.in(.5f, 1)); }
        for (int i = 0; i < 9; ++i) k.rect(.05f + .11f * (float)i, .056f + .11f * (float)i, .45f, .465f, Vec3(.80f, .66f, .34f));
        break;
    }
    case 1: {                                                      // tanks on legs
        Canvas k = framed(p, .80f, .62f, c, .035f, true);
        k.sky(0, 1, Vec3(.62f, .56f, .42f), Vec3(.30f, .42f, .50f), 7); k.next();
        k.rect(0, .45f, 0, .16f, Vec3(.26f, .10f, .07f)); k.rect(.45f, 1, 0, .24f, Vec3(.18f, .08f, .07f)); k.next();
        static const float at[4][3] = { { .14f, .16f, .75f }, { .36f, .16f, 1.0f }, { .62f, .24f, .8f }, { .86f, .24f, 1.05f } };
        for (const auto& t : at) {
            const float s = t[2], y = t[1];
            for (float d : { -.05f, 0.0f, .05f }) k.line(t[0] + d * s, y, t[0] + d * .8f * s, y + .26f * s, .010f * s, ink::black);
            k.line(t[0] - .05f * s, y + .02f, t[0] + .045f * s, y + .22f * s, .004f, ink::black); k.line(t[0] + .05f * s, y + .02f, t[0] - .045f * s, y + .22f * s, .004f, ink::black);
            k.next();
            k.rect(t[0] - .070f * s, t[0] + .070f * s, y + .26f * s, y + .50f * s, Vec3(.30f, .17f, .09f)); k.next();
            k.rect(t[0] + .015f * s, t[0] + .070f * s, y + .26f * s, y + .50f * s, Vec3(.17f, .09f, .05f));
            k.quad(Vec3(t[0] - .080f * s, y + .50f * s, 0), Vec3(t[0] + .080f * s, y + .50f * s, 0), Vec3(t[0], y + .62f * s, 0), Vec3(t[0], y + .62f * s, 0), Vec3(.10f, .08f, .08f));
            for (int i = 0; i < 3; ++i) { k.next(); k.rect(t[0] - .071f * s, t[0] + .071f * s, y + (.31f + .07f * (float)i) * s, y + (.317f + .07f * (float)i) * s, ink::black); }
        }
        break;
    }
    case 2: {
        Canvas k = framed(p, .90f, .90f, c, .025f, false);
        k.rect(0, 1, 0, 1, Vec3(.62f, .59f, .50f)); k.next();
        k.rect(.07f, .44f, .50f, .92f, Vec3(.50f, .06f, .04f)); k.rect(.50f, .90f, .66f, .92f, Vec3(.05f, .11f, .30f)); k.rect(.50f, .66f, .10f, .60f, ink::black);
        k.rect(.72f, .92f, .34f, .60f, Vec3(.68f, .46f, .06f)); k.next();
        k.round(.36f, .30f, .20f, Vec3(.68f, .30f, .06f), 26); k.next(); k.round(.36f, .30f, .115f, Vec3(.62f, .59f, .50f), 22); k.next();
        k.line(.03f, .06f, .97f, .97f, .010f, ink::black); k.line(.70f, .04f, .96f, .28f, .022f, Vec3(.50f, .06f, .04f));
        break;
    }
    case 3: {                                                      // she has seen you come in late
        Canvas k = framed(p, .60f, .78f, c, .055f, false);
        k.sky(0, 1, Vec3(.09f, .055f, .035f), Vec3(.17f, .11f, .06f), 5); k.next();
        k.quad(Vec3(.12f, 0, 0), Vec3(.90f, 0, 0), Vec3(.70f, .38f, 0), Vec3(.32f, .38f, 0), Vec3(.045f, .05f, .07f)); k.next();
        k.quad(Vec3(.40f, .30f, 0), Vec3(.62f, .30f, 0), Vec3(.60f, .46f, 0), Vec3(.43f, .46f, 0), Vec3(.42f, .27f, .18f));
        k.oval(.51f, .66f, .205f, .225f, Vec3(.34f, .32f, .30f), 16); k.next();
        k.oval(.51f, .60f, .145f, .185f, Vec3(.50f, .33f, .23f), 16); k.next();
        k.oval(.51f, .86f, .10f, .07f, Vec3(.34f, .32f, .30f)); k.oval(.51f, .755f, .13f, .045f, Vec3(.34f, .32f, .30f));
        for (float s : { -1.0f, 1.0f }) { k.oval(.51f + s * .058f, .625f, .030f, .016f, ink::white, 8); k.line(.51f + s * .028f, .660f, .51f + s * .095f, .668f, .007f, Vec3(.20f, .17f, .15f)); }
        k.quad(Vec3(.505f, .635f, 0), Vec3(.520f, .635f, 0), Vec3(.535f, .555f, 0), Vec3(.495f, .555f, 0), Vec3(.40f, .24f, .17f)); k.line(.465f, .505f, .560f, .503f, .008f, Vec3(.36f, .07f, .06f)); k.next();
        for (float s : { -1.0f, 1.0f }) k.oval(.514f + s * .058f, .625f, .011f, .014f, ink::black, 8);
        for (int i = 0; i < 9; ++i) { const float a = PI * (.12f + .095f * (float)i); k.round(.51f + .13f * std::cos(a), .35f - .05f * std::sin(a), .010f, ink::white, 7); }
        k.round(.51f, .27f, .020f, Vec3(.40f, .06f, .05f), 8);
        break;
    }
    case 4: {
        Canvas k = framed(p, 1.18f, .60f, c, .040f, true);
        k.sky(0, 1, Vec3(.34f, .38f, .38f), Vec3(.58f, .59f, .56f), 8); k.next();
        static const float at[4][2] = { { .74f, .5f }, { .52f, .62f }, { .30f, .8f }, { .14f, 1.2f } };
        for (int i = 0; i < 4; ++i) {
            const float u = at[i][0], s = at[i][1], y = .52f - .30f * (s - .5f); const Vec3 col = lerp(Vec3(.48f, .50f, .49f), Vec3(.10f, .13f, .15f), (float)i / 3.0f);
            k.quad(Vec3(u - .09f * s, y + .05f * s, 0), Vec3(u + .10f * s, y + .06f * s, 0), Vec3(u + .07f * s, y, 0), Vec3(u - .07f * s, y, 0), col);
            k.line(u, y + .05f * s, u + .004f, y + .44f * s, .006f * s, col);
            k.quad(Vec3(u + .010f * s, y + .09f * s, 0), Vec3(u + .080f * s, y + .09f * s, 0), Vec3(u + .008f, y + .42f * s, 0), Vec3(u + .008f, y + .42f * s, 0), lerp(col, Vec3(.6f, .58f, .5f), .55f));
            k.next(); k.quad(Vec3(u - .07f * s, y - .010f, 0), Vec3(u + .07f * s, y - .010f, 0), Vec3(u + .04f * s, y - .10f * s, 0), Vec3(u - .04f * s, y - .10f * s, 0), lerp(col, Vec3(.40f, .43f, .43f), .6f));
        }
        for (int i = 0; i < 7; ++i) { const float u = .85f * g.f(), v = g.f(); k.next(); k.rect(u, u + .15f, v, std::min(1.0f, v + .012f), Vec3(.60f, .61f, .58f)); }
        break;
    }
    case 5: {                                                      // both shores, the parks, and where the coffee stood
        Canvas k = framed(p, 1.0f, .80f, c, .030f, false);
        k.rect(0, 1, 0, 1, Vec3(.64f, .57f, .42f)); k.next();
        k.rect(.03f, .97f, .04f, .96f, Vec3(.24f, .38f, .42f)); k.next();
        k.quad(Vec3(.09f, .14f, 0), Vec3(.40f, .10f, 0), Vec3(.46f, .90f, 0), Vec3(.12f, .90f, 0), Vec3(.60f, .55f, .41f));
        k.quad(Vec3(.60f, .08f, 0), Vec3(.93f, .08f, 0), Vec3(.93f, .82f, 0), Vec3(.64f, .70f, 0), Vec3(.58f, .51f, .38f)); k.next();
        k.rect(.20f, .30f, .48f, .72f, Vec3(.22f, .36f, .15f)); k.rect(.74f, .86f, .26f, .40f, Vec3(.22f, .36f, .15f));
        for (int i = 0; i < 6; ++i) { const float u = .14f + .05f * (float)i; k.line(u, .15f, u + .03f, .88f, .0035f, ink::red * .8f); const float v = .16f + .11f * (float)i; k.line(.12f, v, .41f, v + .01f, .0022f, Vec3(.40f, .34f, .24f)); }
        for (int i = 0; i < 5; ++i) { const float u = .66f + .055f * (float)i; k.line(u, .10f, u + .015f, .68f, .003f, ink::red * .8f); const float v = .13f + .12f * (float)i; k.line(.63f, v, .91f, v, .0022f, Vec3(.40f, .34f, .24f)); }
        k.next(); k.line(.40f, .34f, .63f, .30f, .010f, ink::black); k.line(.42f, .55f, .64f, .58f, .010f, ink::black);
        k.quad(Vec3(.20f, .48f, 0), Vec3(.30f, .48f, 0), Vec3(.30f, .72f, 0), Vec3(.20f, .72f, 0), Vec3(.22f, .36f, .15f));
        p.text(p.of(K::Plaster), "THE TWO BOROUGHS", 0, .735f, .020f, .024f, Vec3(.14f, .10f, .07f), { .14f });
        for (int i = 0; i < 16; ++i) { const float a = TWO_PI * (float)i / 16.0f, b = a + TWO_PI / 16.0f; k.line(.53f + .055f * std::cos(a), .22f + .068f * std::sin(a), .53f + .055f * std::cos(b), .22f + .068f * std::sin(b), .006f, Vec3(.28f, .17f, .08f)); }
        break;
    }
    case 6: {                                                      // yellow, two men, names
        Canvas k = framed(p, .56f, .80f, c, .018f, false);
        k.rect(0, 1, 0, 1, Vec3(.66f, .46f, .10f)); k.next();
        k.rect(0, 1, .80f, 1, ink::red); k.rect(0, 1, 0, .11f, ink::black); k.next();
        p.text(p.of(K::Plaster), "FRIDAY", 0, .71f, .0185f, .085f, ink::white, { .22f });
        p.text(p.of(K::Plaster), "EIGHT ROUNDS", 0, .062f, .0185f, .036f, ink::yellow, { .16f });
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 skin = s < 0 ? Vec3(.34f, .19f, .11f) : Vec3(.48f, .31f, .21f), trunks = s < 0 ? ink::red : ink::blue;
            const float u = .5f + s * .22f;
            k.oval(u, .68f, .062f, .055f, skin); k.quad(Vec3(u - .11f, .60f, 0), Vec3(u + .11f, .60f, 0), Vec3(u + .075f, .42f, 0), Vec3(u - .075f, .42f, 0), skin);
            k.line(u, .57f, u - s * .13f, .55f, .032f, skin); k.line(u + s * .09f, .58f, u + s * .04f, .50f, .032f, skin);
            for (float t : { -.045f, .055f }) k.line(u + t * .7f, .34f, u + t * 1.5f, .235f, .030f, skin);
            k.next(); k.rect(u - .085f, u + .085f, .325f, .43f, trunks); k.oval(u - s * .150f, .56f, .043f, .034f, ink::red * .8f); k.oval(u - s * .045f, .52f, .043f, .034f, ink::red * .8f);
        }
        p.text(p.of(K::Plaster), "DORY v. KANE", 0, .150f, .0185f, .048f, ink::black, { .19f });
        break;
    }
    case 7:                                                        // pears
        for (int i = 0; i < 3; ++i) {
            Pen q = p.in(-.395f + .395f * (float)i, 0, 0);
            Canvas k = framed(q, .345f, .46f, c, .022f, true);
            static const Vec3 kGround[3] = { { .34f, .44f, .42f }, { .50f, .26f, .16f }, { .52f, .47f, .32f } }, kPear[3] = { { .52f, .50f, .12f }, { .60f, .46f, .10f }, { .42f, .12f, .06f } };
            k.rect(0, 1, 0, 1, kGround[i]); k.next(); k.rect(0, 1, 0, .22f, kGround[i] * .6f); k.next();
            const float d = i == 1 ? -.05f : .04f;
            k.oval(.5f, .36f, .26f, .22f, kPear[i], 16); k.oval(.5f + d, .60f, .15f, .19f, kPear[i], 14); k.next();
            k.oval(.60f, .34f, .13f, .16f, kPear[i] * .7f, 12); k.line(.5f + d, .77f, .5f + 2.6f * d, .89f, .010f, Vec3(.14f, .08f, .04f));
            if (i == 2) k.oval(.62f, .83f, .11f, .035f, ink::leaf * 1.3f, 8);
        }
        break;
    case 8: {                                                      // paint off a stick
        Canvas k = framed(p, 1.38f, .80f, c, .018f, false);
        k.rect(0, 1, 0, 1, Vec3(.60f, .57f, .50f));
        static const Vec3 kPaint[5] = { { .03f, .03f, .03f }, { .50f, .08f, .04f }, { .68f, .50f, .08f }, { .08f, .20f, .32f }, { .70f, .69f, .64f } };
        for (int i = 0; i < 15; ++i) {
            const Vec3 col = kPaint[i % 5]; float u = g.f(), v = g.f(), a = TWO_PI * g.f(); const float turn = g.in(-.9f, .9f);
            k.next();
            for (int s = 0; s < 9; ++s) {
                const float u1 = clampf(u + .085f * std::cos(a), .01f, .99f), v1 = clampf(v + .13f * std::sin(a), .01f, .99f);
                k.line(u, v, u1, v1, g.in(.004f, .017f), col);
                if (g.chance(.45f)) k.round(clampf(u1 + g.in(-.02f, .02f), .03f, .97f), clampf(v1 + g.in(-.04f, .04f), .04f, .96f), g.in(.005f, .016f), col, 6);
                u = u1; v = v1; a += turn * g.f() + (u < .05f || u > .95f || v < .05f || v > .95f ? 1.9f : 0);
            }
        }
        break;
    }
    default:                                                       // a mirror
        p.disc(p.of(K::Metal), Vec3(0, .375f, .022f), Vec3(0, 0, 1), .335f, ink::mirror * 1.1f, 30);
        for (int i = 0; i < 30; ++i) {
            const float a = TWO_PI * (float)i / 30.0f, b = TWO_PI * (float)(i + 1) / 30.0f; auto at = [](float t, float r, float z) { return Vec3(r * std::cos(t), .375f + r * std::sin(t), z); };
            const Vec3 m(std::cos(.5f * (a + b)), std::sin(.5f * (a + b)), 0);
            p.sheet(p.of(K::Wood), m, at(a, .375f, 0), at(b, .375f, 0), at(b, .370f, .035f), at(a, .370f, .035f), c.a);
            p.sheet(p.of(K::Wood), Vec3(0, 0, 1), at(a, .370f, .035f), at(b, .370f, .035f), at(b, .345f, .050f), at(a, .345f, .050f), c.a * 1.1f);
            p.sheet(p.of(K::Wood), Vec3(0, 0, 1) - m * .7f, at(a, .345f, .050f), at(b, .345f, .050f), at(b, .330f, .023f), at(a, .330f, .023f), c.b);
        }
        for (int i = 0; i < 3; ++i) p.sheet(p.of(K::Metal), Vec3(0, 0, 1), Vec3(-.20f + .07f * (float)i, .30f - .04f * (float)i, .0228f), Vec3(-.17f + .07f * (float)i, .30f - .04f * (float)i, .0228f), Vec3(.03f + .07f * (float)i, .58f - .04f * (float)i, .0228f), Vec3(.0f + .07f * (float)i, .58f - .04f * (float)i, .0228f), ink::mirror * 1.35f);
    }
}

void drawKitchen(Pen p, int n, const Coat& c) {
    Dice g(0xC00Cu + (uint32_t)n);
    switch (n) {
    case 0:                                                        // eight sides, waisted
        p.turnedOn(K::Metal, 0, 0, .08f, { { .060f, 0 }, { .058f, .07f }, { .040f, .115f }, { .043f, .125f }, { .058f, .20f }, { .050f, .212f }, { .012f, .235f }, { .012f, .25f }, { 0, .255f } }, c.a, 8);
        p.pipe(p.of(K::Metal), Vec3(-.045f, .175f, .08f), Vec3(-.088f, .205f, .08f), .022f, .009f, c.a, 6);
        bar(p, Vec3(.052f, .195f, .08f), Vec3(.108f, .190f, .08f), .009f, ink::black, K::Moulded); bar(p, Vec3(.108f, .195f, .08f), Vec3(.100f, .085f, .08f), .009f, ink::black, K::Moulded);
        break;
    case 1:
        pad(p, -.15f, .15f, .015f, .205f, .02f, .18f, .035f, c.a, K::Metal);
        p.slab(K::Enamel, -.152f, .152f, 0, .018f, .018f, .182f, ink::black, Whole);
        p.slab(K::Chrome, -.151f, .151f, .05f, .062f, .018f, .182f, ink::chrome, Left | Right | Front | Back);
        for (float z : { .055f, .115f }) p.slab(K::Enamel, -.105f, .105f, .2055f, .207f, z, z + .032f, ink::black, Top);
        p.slab(K::Plaster, -.075f, .07f, .19f, .238f, .061f, .080f, Vec3(.52f, .32f, .13f), Whole);
        p.slab(K::Metal, .150f, .168f, .12f, .14f, .085f, .115f, ink::black, Whole); p.disc(p.of(K::Metal), Vec3(.09f, .09f, .1815f), Vec3(0, 0, 1), .014f, ink::chrome, 9);
        break;
    case 2:                                                        // a rail of copper
        bar(p, Vec3(-.54f, .59f, .04f), Vec3(.54f, .59f, .04f), .009f, ink::iron, K::Ironwork, 6);
        for (float x : { -.50f, .50f }) bar(p, Vec3(x, .59f, 0), Vec3(x, .59f, .04f), .008f, ink::iron);
        for (int i = 0; i < 5; ++i) {
            const float r = .125f - .017f * (float)i, x = -.41f + .235f * (float)i - .012f * (float)(i * i), y = .59f - .20f + .012f * (float)i - r;
            const Vec3 copper = Vec3(.56f, .24f, .10f) * g.in(.85f, 1.1f);
            for (int k = 0; k < 14; ++k) { const float a = TWO_PI * (float)k / 14.0f, b = TWO_PI * (float)(k + 1) / 14.0f; p.sheet(p.of(K::Metal), Vec3(std::cos(a), std::sin(a), 0), Vec3(x + r * std::cos(a), y + r * std::sin(a), .012f), Vec3(x + r * std::cos(b), y + r * std::sin(b), .012f), Vec3(x + r * .93f * std::cos(b), y + r * .93f * std::sin(b), .075f), Vec3(x + r * .93f * std::cos(a), y + r * .93f * std::sin(a), .075f), copper); }
            p.disc(p.of(K::Metal), Vec3(x, y, .075f), Vec3(0, 0, 1), r * .93f, copper * 1.2f, 14); p.disc(p.of(K::Metal), Vec3(x, y, .0757f), Vec3(0, 0, 1), r * .5f, copper * .9f, 12);
            bar(p, Vec3(x, y + r * .9f, .03f), Vec3(x, .572f, .03f), .009f, ink::iron); hoop(p, x, .585f, .034f, .016f, .004f, ink::iron, K::Ironwork, 6);
        }
        break;
    case 3:                                                        // a mixer
        pad(p, -.10f, .10f, 0, .045f, .02f, .32f, .02f, c.a, K::Metal);
        pad(p, -.055f, .055f, .04f, .25f, .02f, .11f, .03f, c.a, K::Metal);
        { const float y = .305f; p.pipe(p.of(K::Chrome), Vec3(0, y, .03f), Vec3(0, y, .29f), .068f, .060f, c.a, 10); p.pipe(p.of(K::Chrome), Vec3(0, y, .29f), Vec3(0, y, .318f), .045f, .03f, ink::chrome, 9); p.turnedOn(K::Chrome, 0, 0, 0, {}, c.a); }
        p.turnedOn(K::Chrome, 0, .046f, .215f, { { .045f, 0 }, { .09f, .035f }, { .108f, .10f }, { .112f, .145f }, { .104f, .145f }, { .08f, .035f }, { 0, .02f } }, ink::chrome, 14);
        bar(p, Vec3(0, .25f, .215f), Vec3(0, .16f, .215f), .010f, ink::steel); for (float s : { -.03f, .03f }) bar(p, Vec3(0, .17f, .215f), Vec3(s, .11f, .215f), .004f, ink::steel);
        p.slab(K::Enamel, -.069f, .069f, .300f, .310f, .06f, .26f, c.b, Left | Right); p.ball(K::Enamel, .075f, .30f, .12f, .014f, .014f, .014f, ink::black, 3, 6);
        break;
    case 4:                                                        // fruit; round its middle, set forward by who puts it on a shelf
        p.turnedOn(K::Plaster, 0, 0, 0, { { .06f, 0 }, { .055f, .02f }, { .12f, .06f }, { .165f, .11f }, { .155f, .112f }, { .10f, .06f }, { 0, .045f } }, c.a, 16);
        for (int i = 0; i < 7; ++i) { const float a = 2.4f * (float)i, r = i ? .075f : 0; const Vec3 col = i % 3 == 0 ? ink::orange : i % 3 == 1 ? Vec3(.46f, .08f, .04f) : Vec3(.36f, .44f, .09f); p.ball(K::Plaster, r * std::sin(a), (i ? .115f : .155f), r * std::cos(a), .040f, .038f, .040f, col, 5, 8); }
        for (int i = 0; i < 3; ++i) for (int k = 0; k < 4; ++k) { const float t0 = -.9f + .45f * (float)k, t1 = t0 + .45f, z = -.04f + .035f * (float)i; auto at = [&](float t) { return Vec3(.115f * std::sin(t), .230f - .10f * (1 - std::cos(t)) - .012f * std::fabs((float)i - 1), z + .02f * t); }; p.pipe(p.of(K::Moulded), at(t0), at(t1), k ? .016f : .007f, k == 3 ? .006f : .016f, ink::yellow, 6); }
        break;
    case 5: {                                                      // knives
        const Vec3 d = normalize(Vec3(0, 1, .45f)), s = cross(Vec3(1, 0, 0), d);
        nymesh::block(p.of(K::Wood), p.at(Vec3(0, .115f, .105f)), p.f.dir(.055f, 0, 0), p.f.dir(0, d.y * .09f, d.z * .09f), p.f.dir(0, s.y * .055f, s.z * .055f), c.a);
        p.slab(K::Wood, -.06f, .06f, 0, .025f, .01f, .18f, c.b, Whole);
        for (int i = 0; i < 6; ++i) {
            if (i == 4) { continue; }
            const Vec3 o = Vec3(-.032f + .032f * (float)(i % 3), .115f, .105f) + d * .09f + s * (i / 3 ? -.028f : .026f);
            const float l = .055f + .012f * (float)((i * 2) % 3);
            nymesh::block(p.of(K::Moulded), p.at(o + d * (.5f * l + .008f)), p.f.dir(.008f, 0, 0), p.f.dir(0, d.y * .5f * l, d.z * .5f * l), p.f.dir(0, s.y * .012f, s.z * .012f), ink::black);
            nymesh::block(p.of(K::Chrome), p.at(o + d * .004f), p.f.dir(.009f, 0, 0), p.f.dir(0, d.y * .004f, d.z * .004f), p.f.dir(0, s.y * .013f, s.z * .013f), ink::chrome);
        }
        break;
    }
    default:                                                       // a clock; its hands are the mover's
        for (int i = 0; i < 24; ++i) { const float a = TWO_PI * (float)i / 24.0f, b = a + TWO_PI / 24.0f; auto at = [](float t, float r, float z) { return Vec3(r * std::cos(t), .18f + r * std::sin(t), z); }; const Vec3 m(std::cos(a), std::sin(a), 0); p.sheet(p.of(K::Metal), m, at(a, .178f, 0), at(b, .178f, 0), at(b, .178f, .045f), at(a, .178f, .045f), c.a); p.sheet(p.of(K::Metal), Vec3(0, 0, 1), at(a, .178f, .045f), at(b, .178f, .045f), at(b, .150f, .045f), at(a, .150f, .045f), c.a); }
        p.disc(p.of(K::Moulded), Vec3(0, .18f, .040f), Vec3(0, 0, 1), .150f, ink::white, 24);
        for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12.0f, r0 = i % 3 ? .125f : .108f; const Vec3 d(std::sin(a), std::cos(a), 0), s(d.y, -d.x, 0), o(0, .18f, .0408f); p.sheet(p.of(K::Moulded), Vec3(0, 0, 1), o + d * r0 - s * .004f, o + d * r0 + s * .004f, o + d * .140f + s * .004f, o + d * .140f - s * .004f, i % 3 ? ink::black : c.b * .6f); }
    }
}

} // namespace nyhome
} // namespace pm
