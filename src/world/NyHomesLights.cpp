// Lamps, rugs and plants.
#include "NyHomesKit.h"

namespace pm {
namespace nyhome {
namespace {
using K = NySkin;
const Vec3 kWarm(1.0f, .76f, .46f);

// A shade seen from outside: cloth, with the light in its mouths above and below.
void shade(Pen& p, float x, float y, float z, float r0, float r1, float h, const Vec3& col, const Vec3& trim, int sides = 14) {
    p.turnedOn(K::Plaster, x, y, z, { { r0, 0 }, { r1, h } }, col * 1.15f, sides);
    p.turnedOn(K::Metal, x, y, z, { { r0 + .004f, 0 }, { r0 + .004f, .012f } }, trim, sides);
    p.turnedOn(K::Metal, x, y, z, { { r1 + .004f, h - .010f }, { r1 + .004f, h } }, trim, sides);
    p.disc(p.glow(), Vec3(x, y + .025f, z), Vec3(0, -1, 0), r0 * .93f, kWarm, sides);
    p.disc(p.glow(), Vec3(x, y + h - .02f, z), Vec3(0, 1, 0), r1 * .90f, kWarm, sides);
}
// A blade of three corners, seen from both sides.
void blade(Pen& p, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& col) {
    const Vec3 A = p.at(a), B = p.at(b), C = p.at(c), n = cross(B - A, C - A);
    if (length(n) < 1e-7f) return;
    nymesh::tri(p.of(K::Grass), n, A, B, C, col); nymesh::tri(p.of(K::Grass), -n, A, B, C, col * .8f);
}
void leafAt(Pen& p, const Vec3& root, const Vec3& tip, float w, const Vec3& col, float droop = .06f) {
    const Vec3 d = tip - root, side = normalizeSafe(cross(Vec3(0, 1, 0), d), Vec3(1, 0, 0)) * w, mid = lerp(root, tip, .5f) + Vec3(0, droop, 0);
    blade(p, root, mid - side, mid, col); blade(p, root, mid, mid + side, col * .85f); blade(p, mid - side, tip, mid, col); blade(p, mid, tip, mid + side, col * .85f);
}
void pot(Pen& p, float x, float y, float z, float r, float h, const Coat& c) {
    p.turnedOn(K::Stone, x, y, z, { { .68f * r, 0 }, { .92f * r, .80f * h }, { r, .82f * h }, { r, h }, { .86f * r, h }, { .80f * r, .90f * h }, { 0, .90f * h } }, c.a, 11);
    p.disc(p.of(K::Wood), Vec3(x, y + .905f * h, z), Vec3(0, 1, 0), .80f * r, Vec3(.05f, .035f, .025f), 9);
    p.turnedOn(K::Stone, x, y + .55f * h, z, { { .845f * r, 0 }, { .885f * r, .10f * h } }, c.b, 11);
}
// Something woven, lying flat: rings of colour from the edge in.
void woven(Pen& p, float x0, float x1, float z0, float z1, float y, const Vec3& col) { p.floor(K::Carpet, x0, x1, z0, z1, y, col); }
void fringe(Pen& p, float x, float z0, float z1, float s, const Vec3& col) {
    const int n = (int)((z1 - z0) / .06f);
    for (int i = 0; i < n; ++i) { const float z = z0 + (z1 - z0) * ((float)i + .5f) / (float)n; p.floor(K::Plaster, std::min(x, x + s * .05f), std::max(x, x + s * .05f), z - .012f, z + .012f, .010f, col); }
}
}

void drawLamp(Pen p, int n, const Coat& c) {
    switch (n) {
    case 0:                                                        // a standing lamp with a fringe
        p.turnedOn(K::Metal, 0, 0, 0, { { .14f, 0 }, { .14f, .02f }, { .05f, .05f }, { .020f, .10f }, { .016f, .70f }, { .030f, .74f }, { .014f, .80f }, { .012f, 1.36f } }, c.b, 10);
        shade(p, 0, 1.30f, 0, .22f, .13f, .29f, c.a, c.b);
        for (int i = 0; i < 28; ++i) { const float a = TWO_PI * (float)i / 28.0f; p.pipe(p.of(K::Plaster), Vec3(.220f * std::sin(a), 1.30f, .220f * std::cos(a)), Vec3(.220f * std::sin(a), 1.235f, .220f * std::cos(a)), .005f, .003f, c.b, 3); }
        bar(p, Vec3(.08f, 1.32f, .02f), Vec3(.08f, 1.17f, .02f), .002f, ink::brass, K::Bronze, 3); p.ball(K::Bronze, .08f, 1.165f, .02f, .008f, .008f, .008f, ink::brass, 3, 4);
        p.solid(-.13f, .13f, 0, 1.6f, -.13f, .13f);
        break;
    case 1:                                                        // an arc from a block of marble
        p.slab(K::Stone, -.29f, -.05f, 0, .14f, -.29f, -.05f, Vec3(.50f, .49f, .46f), Standing);
        for (int i = 0; i < 9; ++i) { const float a = PI * .62f * (float)i / 9.0f, b = PI * .62f * (float)(i + 1) / 9.0f; auto at = [](float t) { const float r = .17f * (1 - std::cos(t)) * 1.18f; return Vec3(-.17f + r, .14f + 1.80f * std::sin(std::min(t, HALF_PI)) - .20f * std::max(0.0f, t - HALF_PI) * 2.0f, -.17f + r); }; bar(p, at(a), at(b), .011f, c.a, K::Metal, 6); }
        p.turnedOn(K::Metal, .095f, 1.56f, .095f, { { .145f, 0 }, { .13f, .06f }, { .08f, .12f }, { .02f, .15f }, { 0, .15f } }, c.a, 14);
        bar(p, Vec3(.095f, 1.70f, .095f), Vec3(.095f, 1.87f, .095f), .008f, c.a);
        p.disc(p.glow(), Vec3(.095f, 1.565f, .095f), Vec3(0, -1, 0), .125f, kWarm, 12);
        p.solid(-.29f, -.05f, 0, 1.8f, -.29f, -.05f);
        break;
    case 2: {                                                      // paper on wire
        p.turnedOn(K::Ironwork, 0, 0, 0, { { .13f, 0 }, { .13f, .012f }, { .010f, .025f }, { .009f, 1.06f } }, ink::iron, 9);
        p.turnedOn(K::Plaster, 0, 1.04f, 0, { { .05f, 0 }, { .16f, .06f }, { .222f, .16f }, { .222f, .28f }, { .16f, .39f }, { .05f, .45f } }, Vec3(.78f, .72f, .58f), 14);
        for (int i = 0; i < 6; ++i) { const float y = .05f + .07f * (float)i, r = .004f + (y < .06f ? lerpf(.05f, .16f, y / .06f) : y < .16f ? lerpf(.16f, .222f, (y - .06f) / .10f) : y < .28f ? .222f : y < .39f ? lerpf(.222f, .16f, (y - .28f) / .11f) : lerpf(.16f, .05f, (y - .39f) / .06f)); p.turnedOn(K::Softwood, 0, 1.04f + y, 0, { { r, 0 }, { r, .005f } }, ink::pine, 14); }
        p.disc(p.glow(), Vec3(0, 1.486f, 0), Vec3(0, 1, 0), .05f, kWarm, 9); p.disc(p.glow(), Vec3(0, 1.045f, 0), Vec3(0, -1, 0), .05f, kWarm, 9);
        for (int i = 0; i < 4; ++i) { const float a = HALF_PI * (float)i; Pen q = p.turned(0, 0, 0, a); q.sheet(q.glow(), Vec3(0, 0, 1), Vec3(-.05f, 1.20f, .2225f), Vec3(.05f, 1.20f, .2225f), Vec3(.05f, 1.32f, .2225f), Vec3(-.05f, 1.32f, .2225f), kWarm * .75f); }
        p.solid(-.11f, .11f, 0, 1.48f, -.11f, .11f);
        break;
    }
    case 3:                                                        // three legs and a studio's drum
        for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3.0f + .5f; bar(p, Vec3(.285f * std::sin(a), .01f, .285f * std::cos(a)), Vec3(.04f * std::sin(a), 1.20f, .04f * std::cos(a)), .015f, ink::oak, K::Wood, 6); }
        p.turnedOn(K::Bronze, 0, 1.16f, 0, { { .05f, 0 }, { .06f, .05f }, { .03f, .10f }, { .012f, .13f } }, ink::brass, 9);
        shade(p, 0, 1.28f, 0, .26f, .235f, .36f, c.a, c.b, 18);
        p.solid(-.18f, .18f, 0, 1.6f, -.18f, .18f);
        break;
    case 4:                                                        // from here on things for a shelf, their backs at z = 0
        p.turnedOn(K::Plaster, 0, 0, .15f, { { .07f, 0 }, { .07f, .015f }, { .035f, .03f }, { .075f, .10f }, { .075f, .15f }, { .03f, .22f }, { .012f, .25f } }, c.a * .8f, 10);
        shade(p, 0, .245f, .15f, .145f, .085f, .20f, ink::cream * 1.05f, c.b, 16);
        break;
    case 5:                                                        // springs
        p.turnedOn(K::Metal, -.06f, 0, .11f, { { .085f, 0 }, { .085f, .02f }, { .02f, .035f } }, c.a, 12);
        for (float z : { -.012f, .012f }) { bar(p, Vec3(-.06f, .03f, .11f + z), Vec3(-.13f, .27f, .12f + z), .006f, c.b); bar(p, Vec3(-.13f, .27f, .12f + z), Vec3(.04f, .44f, .16f + z), .006f, c.b); }
        p.ball(K::Metal, -.13f, .27f, .12f, .016f, .016f, .022f, c.a, 4, 6);
        { const Vec3 a(.04f, .44f, .16f), b(.10f, .34f, .19f); p.pipe(p.of(K::Metal), a, b, .028f, .070f, c.a, 12); p.disc(p.glow(), b, b - a, .062f, kWarm, 10); }
        break;
    case 6: {                                                      // coloured glass in lead
        p.turnedOn(K::Bronze, 0, 0, .17f, { { .085f, 0 }, { .08f, .015f }, { .03f, .03f }, { .022f, .10f }, { .035f, .16f }, { .012f, .24f } }, ink::brass * .55f, 9);
        static const Vec3 kGlass[5] = { { .10f, .42f, .34f }, { .62f, .30f, .05f }, { .10f, .22f, .50f }, { .55f, .10f, .08f }, { .60f, .52f, .16f } };
        const float r[4] = { .165f, .15f, .10f, .03f }, y[4] = { .25f, .31f, .40f, .47f };
        for (int j = 0; j < 3; ++j) for (int i = 0; i < 12; ++i) {
            const float a = TWO_PI * (float)i / 12.0f, b = TWO_PI * (float)(i + 1) / 12.0f;
            auto at = [&](float t, int k, float in) { return Vec3((r[k] - in) * std::sin(t), y[k], .17f + (r[k] - in) * std::cos(t)); };
            const Vec3 col = kGlass[j == 2 ? 0 : j == 1 ? (i % 2 ? 2 : 4) : (i % 3 == 0 ? 3 : i % 3)];
            p.sheet(p.glow(), Vec3(std::sin(.5f * (a + b)), .5f, std::cos(.5f * (a + b))), at(a + .03f, j, 0), at(b - .03f, j, 0), at(b - .03f, j + 1, 0), at(a + .03f, j + 1, 0), col * 1.1f);
            bar(p, at(a, j, .002f), at(a, j + 1, .002f), .005f, ink::black, K::Enamel, 3);
        }
        p.turnedOn(K::Bronze, 0, .465f, .17f, { { .034f, 0 }, { .02f, .015f }, { .008f, .03f }, { 0, .032f } }, ink::brass, 8);
        p.disc(p.glow(), Vec3(0, .255f, .17f), Vec3(0, -1, 0), .15f, kWarm, 12);
        break;
    }
    case 7:                                                        // the glass; its bubbles are the mover's
        p.turnedOn(K::Chrome, 0, 0, .07f, { { .065f, 0 }, { .035f, .07f }, { .055f, .13f } }, ink::chrome, 12);
        p.turnedOn(K::Chrome, 0, 0, .07f, { { .034f, .34f }, { .022f, .41f }, { 0, .415f } }, ink::chrome, 12);
        for (int i = 0; i < 12; ++i) {                             // half the glass stays open to the eye, half glows behind
            const float a = TWO_PI * (float)i / 12.0f, b = TWO_PI * (float)(i + 1) / 12.0f;
            if (std::cos(.5f * (a + b)) > -.1f) continue;
            p.sheet(p.glow(), Vec3(-std::sin(.5f * (a + b)), 0, -std::cos(.5f * (a + b))), Vec3(.054f * std::sin(a), .13f, .07f + .054f * std::cos(a)), Vec3(.054f * std::sin(b), .13f, .07f + .054f * std::cos(b)), Vec3(.033f * std::sin(b), .34f, .07f + .033f * std::cos(b)), Vec3(.033f * std::sin(a), .34f, .07f + .033f * std::cos(a)), Vec3(c.a.x, c.a.y, c.a.z) * .55f + Vec3(.05f, .03f, .08f));
        }
        break;
    case 8: {
        p.slab(K::Enamel, -.52f, .52f, 0, .42f, 0, .02f, ink::black, Whole);
        const Vec3 tube = c.a * (1.0f / std::max({ c.a.x, c.a.y, c.a.z }));
        p.text(p.glow(), "OPEN", 0, .21f, .055f, .20f, tube, { .10f, .10f, 1.05f, .34f });
        p.slab(p.glow(), -.47f, .47f, .035f, .047f, .05f, .06f, ink::neonBlue, Whole); p.slab(p.glow(), -.47f, .47f, .373f, .385f, .05f, .06f, ink::neonBlue, Whole);
        for (float x : { -.47f, .458f }) p.slab(p.glow(), x, x + .012f, .047f, .373f, .05f, .06f, ink::neonBlue, Whole);
        p.slab(K::Ironwork, .36f, .50f, .002f, .03f, .02f, .07f, ink::iron, Whole);
        break;
    }
    default:
        for (int i = 0; i < 12; ++i) {
            const float u0 = (float)i / 12.0f, u1 = (float)(i + 1) / 12.0f;
            auto at = [](float u) { const float v = std::fmod(u * 3.0f, 1.0f); return Vec3(-.58f + 1.16f * u, .46f - .26f * 4 * v * (1 - v), .025f); };
            bar(p, at(u0), at(u1 > .999f ? .9999f : u1), .004f, ink::black, K::Moulded, 3);
            const Vec3 m = at(lerpf(u0, u1, .5f));
            p.pipe(p.of(K::Enamel), m, m - Vec3(0, .03f, 0), .010f, .012f, ink::black, 5);
            if (i == 7) p.ball(K::Metal, m.x, m.y - .052f, m.z, .021f, .028f, .021f, ink::mirror, 4, 6);
            else nymesh::ball(p.glow(), p.f.at(m.x, m.y - .052f, m.z), Vec3(.021f, .028f, .021f), kWarm, 4, 6);
        }
    }
}

void drawRug(Pen p, int n, const Coat& c) {
    const Vec3 pale = c.b, deep = c.a;
    switch (n) {
    case 0:                                                        // plaited rings
        for (int i = 0; i < 9; ++i) {
            static const Vec3 kRag[4] = { { .45f, .20f, .12f }, { .16f, .22f, .32f }, { .50f, .46f, .36f }, { .20f, .26f, .16f } };
            const float r = .69f - .076f * (float)i;
            p.turnedOn(K::Plaster, 0, 0, 0, { { r, .004f }, { r, .010f + .0015f * (float)i }, { std::max(0.0f, r - .076f), .010f + .0015f * (float)i } }, i % 3 == 0 ? deep : i % 3 == 1 ? pale : kRag[i % 4], 22);
        }
        break;
    case 1: {                                                      // borders, a medallion and a field of small figures
        const float x = .95f, z = .74f;
        woven(p, -x, x, -z, z, .008f, deep * .55f);
        woven(p, -x + .05f, x - .05f, -z + .05f, z - .05f, .010f, pale);
        woven(p, -x + .08f, x - .08f, -z + .08f, z - .08f, .012f, deep * .7f);
        for (int i = 0; i < 26; ++i) for (float s : { -1.0f, 1.0f }) { const float a = -x + .15f + (2 * x - .30f) * (float)i / 25.0f; Pen q = p.turned(a, 0, s * (z - .13f), PI / 4); q.floor(K::Plaster, -.018f, .018f, -.018f, .018f, .0145f, i % 2 ? pale : ink::blue); }
        for (int i = 0; i < 16; ++i) for (float s : { -1.0f, 1.0f }) { const float a = -z + .21f + (2 * z - .42f) * (float)i / 15.0f; Pen q = p.turned(s * (x - .13f), 0, a, PI / 4); q.floor(K::Plaster, -.018f, .018f, -.018f, .018f, .0145f, i % 2 ? pale : ink::blue); }
        woven(p, -x + .18f, x - .18f, -z + .18f, z - .18f, .014f, pale);
        woven(p, -x + .20f, x - .20f, -z + .20f, z - .20f, .016f, deep);
        for (int i = 0; i < 4; ++i) { Pen q = p.turned(0, 0, 0, PI / 4); const float r = .36f - .08f * (float)i; q.floor(K::Plaster, -r, r, -r * .8f, r * .8f, .018f + .002f * (float)i, i % 2 ? deep * .6f : i ? ink::blue * 1.4f : pale); }
        for (int j = -2; j <= 2; ++j) for (int i = -4; i <= 4; ++i) { if (std::abs(i) * 2 + std::abs(j) * 2 < 5) continue; Pen q = p.turned(.165f * (float)i, 0, .20f * (float)j, PI / 4); q.floor(K::Plaster, -.026f, .026f, -.026f, .026f, .018f, (i + j) % 2 ? pale : deep * .5f); q.floor(K::Plaster, -.010f, .010f, -.010f, .010f, .020f, ink::red); }
        fringe(p, -x, -z, z, -1, pale); fringe(p, x, -z, z, 1, pale);
        break;
    }
    case 2:
        for (int i = 0; i < 17; ++i) woven(p, -.92f + 1.84f * (float)i / 17.0f, -.92f + 1.84f * (float)(i + 1) / 17.0f, -.37f, .37f, .012f, i % 4 == 0 ? pale : i % 4 == 2 ? deep * .55f : deep);
        fringe(p, -.92f, -.37f, .37f, -1, pale); fringe(p, .92f, -.37f, .37f, 1, pale);
        break;
    case 3:
        for (int j = 0; j < 6; ++j) for (int i = 0; i < 8; ++i) woven(p, -.96f + .24f * (float)i, -.72f + .24f * (float)i, -.72f + .24f * (float)j, -.48f + .24f * (float)j, .012f, (i + j) % 2 ? deep : pale);
        break;
    case 4: {                                                      // tufts
        p.turnedOn(K::Plaster, 0, 0, 0, { { .74f, .004f }, { .72f, .028f }, { 0, .032f } }, deep, 26);
        Dice g(0x5A6u);
        for (int i = 0; i < 90; ++i) { const float a = TWO_PI * g.f(), r = .69f * std::sqrt(g.f()); Pen q = p.turned(r * std::sin(a), .030f, r * std::cos(a), g.f() * PI); q.sheet(q.of(K::Plaster), Vec3(0, .5f, 1), Vec3(-.035f, 0, 0), Vec3(.035f, 0, 0), Vec3(.030f, .017f, -.03f), Vec3(-.030f, .017f, -.03f), g.chance(.3f) ? pale : deep * g.in(.8f, 1.3f)); }
        break;
    }
    default:                                                       // rays from one corner, steps round them
        woven(p, -1.0f, 1.0f, -.74f, .74f, .008f, ink::black * 2.0f);
        for (int i = 0; i < 11; ++i) {
            const float a = HALF_PI * ((float)i + .12f) / 11.0f, b = HALF_PI * ((float)i + .88f) / 11.0f;
            auto edge = [](float t) { const float s = std::sin(t), q = std::cos(t), r = std::min(1.88f / std::max(q, .01f), 1.36f / std::max(s, .01f)); return Vec3(-.94f + r * q, .011f, -.68f + r * s); };
            const Vec3 o(-.94f, .011f, -.68f);
            p.sheet(p.of(K::Plaster), Vec3(0, 1, 0), o, edge(a), edge(b), o, i % 2 ? deep : pale);
        }
        for (int k = 0; k < 3; ++k) { const float r = .50f - .14f * (float)k; for (int i = 0; i < 8; ++i) { const float a = HALF_PI * (float)i / 8.0f, b = HALF_PI * (float)(i + 1) / 8.0f; const Vec3 o(-.94f, .014f + .003f * (float)k, -.68f); p.sheet(p.of(K::Moulded), Vec3(0, 1, 0), o, o + Vec3(r * std::cos(a), 0, r * std::sin(a)), o + Vec3(r * std::cos(b), 0, r * std::sin(b)), o, k == 1 ? ink::black * 2.0f : k ? pale : deep * 1.2f); } }
    }
}

void drawPlant(Pen p, int n, const Coat& c) {
    Dice g(0x1EAFu + (uint32_t)n * 77u);
    const Vec3 green(.10f, .26f, .07f);
    switch (n) {
    case 0:                                                        // big glossy leaves up a stem
        pot(p, 0, 0, 0, .17f, .30f, c);
        bar(p, Vec3(0, .26f, 0), Vec3(.03f, 1.34f, .01f), .014f, Vec3(.16f, .13f, .07f), K::Wood);
        for (int i = 0; i < 13; ++i) { const float a = 2.4f * (float)i, y = .42f + .074f * (float)i, r = .25f - .008f * (float)i; leafAt(p, Vec3(.02f, y, 0), Vec3(r * std::sin(a), y + .11f, r * std::cos(a)), .062f, green * g.in(.6f, 1.0f), .04f); }
        leafAt(p, Vec3(.03f, 1.33f, 0), Vec3(.05f, 1.445f, .01f), .012f, Vec3(.36f, .12f, .08f), 0);
        p.solid(-.16f, .16f, 0, 1.2f, -.16f, .16f);
        break;
    case 1:                                                        // fronds
        pot(p, 0, 0, 0, .18f, .32f, c);
        for (int i = 0; i < 9; ++i) {
            const float a = TWO_PI * (float)i / 9.0f + g.in(-.2f, .2f), r = g.in(.20f, .27f), h = g.in(1.05f, 1.55f);
            auto at = [&](float t) { return Vec3(r * t * t * std::sin(a), .28f + (h - .28f) * std::sin(t * 1.9f) / .9463f * .97f, r * t * t * std::cos(a)); };
            for (int k = 0; k < 4; ++k) bar(p, at((float)k / 4.0f), at((float)(k + 1) / 4.0f), .007f, green * 1.2f, K::Grass, 3);
            for (int k = 2; k < 8; ++k) for (float s : { -1.0f, 1.0f }) { const Vec3 o = at((float)k / 8.0f), q(std::cos(a) * s, -.35f, -std::sin(a) * s); const Vec3 tip = o + q * .13f; const float far_ = std::max(std::fabs(tip.x), std::fabs(tip.z)); if (far_ < .30f) blade(p, o, o + Vec3(std::sin(a), 0, std::cos(a)) * .022f, tip, green * g.in(.8f, 1.2f)); }
        }
        p.solid(-.17f, .17f, 0, 1.3f, -.17f, .17f);
        break;
    case 2: {                                                      // arms up
        pot(p, 0, 0, 0, .16f, .26f, c);
        const Vec3 col(.13f, .24f, .11f);
        auto limb = [&](const Vec3& a, const Vec3& b, float r) { p.pipe(p.of(K::Grass), a, b, r, r, col, 8); p.pipe(p.of(K::Grass), b, b + Vec3(0, r * .8f, 0), r, r * .3f, col * 1.1f, 8); for (int i = 0; i < 8; ++i) { const float t = TWO_PI * (float)i / 8.0f; if (std::fabs(b.y - a.y) > .15f) bar(p, a + Vec3(r * std::cos(t), 0, r * std::sin(t)), b + Vec3(r * std::cos(t), 0, r * std::sin(t)), .006f, Vec3(.50f, .50f, .34f), K::Grass, 3); } };
        limb(Vec3(0, .22f, 0), Vec3(0, 1.44f, 0), .07f);
        for (float s : { -1.0f, 1.0f }) { const float y = s > 0 ? .62f : .82f; limb(Vec3(0, y, 0), Vec3(s * .19f, y + .001f, 0), .042f); limb(Vec3(s * .19f, y - .02f, 0), Vec3(s * .19f, y + .34f, 0), .045f); }
        p.ball(K::Plaster, .02f, 1.50f, .01f, .022f, .015f, .022f, ink::pink, 3, 6);
        p.solid(-.14f, .14f, 0, 1.45f, -.14f, .14f);
        break;
    }
    case 3:                                                        // a clipped ball, blossom and one lemon
        pot(p, 0, 0, 0, .19f, .34f, c);
        bar(p, Vec3(0, .30f, 0), Vec3(0, 1.10f, 0), .018f, Vec3(.22f, .16f, .09f), K::Wood);
        for (int i = 0; i < 54; ++i) { const float u = 2 * g.f() - 1, a = TWO_PI * g.f(), s = std::sqrt(1 - u * u); const Vec3 d(s * std::sin(a), u, s * std::cos(a)); const Vec3 at = Vec3(0, 1.27f, 0) + d * .22f; leafAt(p, at, at + d * .06f + Vec3(g.in(-.02f, .02f), .02f, g.in(-.02f, .02f)), .028f, green * g.in(.7f, 1.4f), .01f); }
        p.ball(K::Grass, 0, 1.27f, 0, .22f, .24f, .22f, green * .75f, 5, 9);
        p.ball(K::Moulded, .12f, 1.10f, .20f, .032f, .042f, .032f, ink::yellow, 5, 7);
        for (int i = 0; i < 6; ++i) { const float a = 1.1f * (float)i; p.ball(K::Moulded, .22f * std::sin(a), 1.30f + .05f * std::sin(3 * a), .22f * std::cos(a), .014f, .012f, .014f, ink::white, 2, 5); }
        p.solid(-.18f, .18f, 0, 1.3f, -.18f, .18f);
        break;
    case 4:                                                        // upright blades; for a shelf or a corner, back at z = 0
        pot(p, 0, 0, .15f, .11f, .15f, c);
        for (int i = 0; i < 9; ++i) { const float a = 2.4f * (float)i, r = .012f + .006f * (float)i, h = g.in(.26f, .38f), t = a + .8f; const Vec3 o(r * std::sin(a), .13f, .15f + r * std::cos(a)), w(.017f * std::cos(t), 0, .017f * std::sin(t)), tip = o + Vec3(.5f * r * std::sin(a), h, .5f * r * std::cos(a)); const Vec3 out(-w.z, 0, w.x); p.sheet(p.of(K::Grass), out, o - w, o + w, lerp(o, tip, .7f) + w, lerp(o, tip, .7f) - w, green, true); blade(p, lerp(o, tip, .7f) - w, lerp(o, tip, .7f) + w, tip, green * 1.2f); }
        break;
    case 5:
        pot(p, 0, 0, .15f, .10f, .14f, c);
        for (int i = 0; i < 12; ++i) { const float a = 2.4f * (float)i, r = .05f + .007f * (float)i; const Vec3 o(.02f * std::sin(a), .13f, .15f + .02f * std::cos(a)); leafAt(p, o, Vec3(r * std::sin(a), .19f + .010f * (float)(i % 4), .15f + r * .95f * std::cos(a)), .028f, green * g.in(.9f, 1.4f), .03f); }
        for (int i = 0; i < 5; ++i) { const float a = 1.3f * (float)i + .4f, r = .075f; const Vec3 top(r * std::sin(a), .26f + .015f * (float)(i % 3), .15f + r * std::cos(a)); bar(p, Vec3(0, .15f, .15f), top, .003f, green, K::Grass, 3); for (int k = 0; k < 5; ++k) { const float b = 1.256f * (float)k; p.ball(K::Plaster, top.x + .020f * std::sin(b), top.y + (k ? 0 : .012f), top.z + .020f * std::cos(b), .017f, .015f, .017f, ink::red * g.in(.9f, 1.2f), 3, 5); } }
        break;
    case 6:
        p.slab(K::Wood, -.255f, .255f, 0, .02f, .01f, .15f, ink::oak, Whole);
        for (int i = 0; i < 3; ++i) {
            const float x = -.17f + .17f * (float)i;
            pot(p, x, .02f, .08f, .062f, .10f, c);
            for (int k = 0; k < (i == 2 ? 5 : 13); ++k) { const float a = 2.4f * (float)k, r = .014f + .0028f * (float)k; const Vec3 o(x, .11f, .08f), tip(x + r * std::sin(a), .16f + (i == 1 ? .06f : .035f) * g.f() + .01f, .08f + r * std::cos(a)); leafAt(p, o, tip, i == 1 ? .005f : .012f, i == 2 ? Vec3(.34f, .24f, .10f) : i ? Vec3(.22f, .30f, .20f) : green * 1.6f, .01f); }
        }
        break;
    default: {                                                     // a bonsai: a leaning trunk and flat clouds
        p.slab(K::Stone, -.17f, .17f, .02f, .07f, .06f, .24f, c.a, Whole);
        for (float x : { -.14f, .11f }) p.slab(K::Stone, x, x + .03f, 0, .02f, .08f, .22f, c.a * .7f);
        p.floor(K::Grass, -.155f, .155f, .075f, .225f, .0715f, Vec3(.5f, .6f, .3f));
        const Vec3 t[5] = { { -.05f, .07f, .15f }, { .01f, .14f, .16f }, { -.02f, .20f, .14f }, { .05f, .27f, .15f }, { .04f, .33f, .15f } };
        for (int i = 0; i < 4; ++i) p.pipe(p.of(K::Wood), t[i], t[i + 1], .022f - .004f * (float)i, .018f - .004f * (float)i, Vec3(.20f, .13f, .08f), 6);
        const Vec3 cl[4] = { { .04f, .36f, .15f }, { .14f, .27f, .16f }, { -.12f, .23f, .15f }, { -.14f, .25f, .13f } };
        for (int i = 0; i < 4; ++i) { bar(p, t[std::min(i + 1, 3)], cl[i], .006f, Vec3(.20f, .13f, .08f), K::Wood, 4); p.ball(K::Grass, cl[i].x, cl[i].y, cl[i].z, i ? .075f : .09f, .026f, .07f, green * (.8f + .15f * (float)i), 4, 9); p.ball(K::Grass, cl[i].x + .03f, cl[i].y + .014f, cl[i].z + .02f, .04f, .020f, .04f, green * 1.2f, 3, 7); }
    } }
}

} // namespace nyhome
} // namespace pm
