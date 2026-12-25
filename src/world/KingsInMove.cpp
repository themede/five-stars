// KingsInMove.cpp - what moves by itself in the insides and yards of Kings: washing on
// its lines, fans, records, hens with opinions, pigeons wheeling over a loft, a film
// about an eel. The builders write down in book().moving what stands where; here it is
// given a shape and a place in time. Only what is near the eye is laid out at all, and
// every position is a function of the time and of nothing else.
//
// A model is made on kOwn: x to the right of who looks at it, y up, its normal toward
// him; stood() puts that frame on a Face anywhere.
#include "KingsIn.h"
#include "KingsInKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace kingsin { namespace {
const Face kOwn{ Vec3(0, 0, 0), Vec3(1, 0, 0), Vec3(0, 0, -1), 0 };

Mat4 axes(const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& o) {
    Mat4 m;
    const Vec3* const row[4] = { &x, &y, &z, &o };
    for (int i = 0; i < 4; ++i) {
        m.m[i][0] = row[i]->x;
        m.m[i][1] = row[i]->y;
        m.m[i][2] = row[i]->z;
    }
    return m;
}
// Turned by a in the plane of the face (a wheel, a pendulum), sized along its three axes.
Mat4 rolled(const Face& f, const Vec3& o, float a, float sx, float sy, float sz) {
    const float c = std::cos(a), s = std::sin(a);
    return axes((f.r * c + kUp * s) * sx, (kUp * c - f.r * s) * sy, f.n * -sz, o);
}
Mat4 stood(const Face& f, const Vec3& o, float s = 1) { return rolled(f, o, 0, s, s, s); }
// Swung toward the viewer by a about the line it hangs from (a swing, a shirt).
Mat4 swung(const Face& f, const Vec3& o, float a) {
    const float c = std::cos(a), s = std::sin(a);
    return axes(f.r, kUp * c + f.n * s, f.n * -c + kUp * s, o);
}
// Spun about the upright by a (a fan, a record, a hen changing its mind).
Mat4 spun(const Face& f, const Vec3& o, float a, float s = 1, float high = 1) {
    const float c = std::cos(a), k = std::sin(a);
    return axes((f.r * c - f.n * k) * s, kUp * high, (f.n * -c - f.r * k) * s, o);
}
float frac(float x) { return x - std::floor(x); }
float ease(float x) {
    x = clampf(x, 0.0f, 1.0f);
    return x * x * (3 - 2 * x);
}
float chanceOf(uint32_t i) {    // the same number for the same question, 0..1
    i = (i ^ (i >> 7)) * 0x9E3779B1u;
    i ^= i >> 15;
    i *= 0x85EBCA77u;
    return (float)((i ^ (i >> 13)) & 0xffffff) / 16777216.0f;
}

enum Model {
    Blades,
    SmallFan,
    Stripes,
    Disc,
    Rakes,
    WashShirts,
    WashSheet,
    WashSocks,
    WashTrousers,
    Chains,
    Rope,
    WingsUp,
    WingsDown,
    Glints,
    Goldfish,
    Bob,
    Bell,
    Needle,
    HenUp,
    HenDown,
    RedBall,
    Paper,
    Drops,
    Spray,
    Jet,
    Spokes,
    Shade,
    Wisp,
    SparksA,
    SparksB,
    Tram,
    Models
};

void shirt(Mesh& m, float x, const Vec3& col, float s) {    // pegged by the tails, arms down
    const float w = .23f * s, h = .62f * s;
    for (float e : { 1.0f, -1.0f }) {
        const Vec3 o = kOwn.n * e;
        auto at = [&](float a, float y) { return kOwn.at(x + a, y, .008f * e + .04f * (-y) * (1 + std::sin(9 * a))); };
        facing(m, o, at(-w, 0), at(w, 0), at(w, -h), at(-w, -h), col);
        for (float k : { -1.0f, 1.0f })
            facing(m, o, at(k * w, -h), at(k * w, -h + .2f * s), at(k * (w + .16f * s), -h - .26f * s), at(k * (w + .04f * s), -h - .32f * s),
                col * .92f);
    }
    for (float k : { -.8f, .8f }) crate(m, kOwn, x + k * w - .01f, x + k * w + .01f, -.05f, .035f, -.018f, .018f, kPine * 1.2f, 0);
}
void cloth(Mesh& m, float x0, float x1, float high, const Vec3& a, const Vec3& b, int stripes) {    // a sheet or a towel, its hem uneven
    for (float e : { 1.0f, -1.0f })
        for (int i = 0; i < stripes; ++i) {
            const float p = lerpf(x0, x1, (float)i / (float)stripes), q = lerpf(x0, x1, (float)(i + 1) / (float)stripes);
            auto at = [&](float x, float t) { return kOwn.at(x, -high * t * (1 + .03f * std::sin(7 * x)), .008f * e + .10f * t * std::sin(5 * x)); };
            for (int k = 0; k < 2; ++k)
                facing(m, kOwn.n * e, at(p, .5f * (float)k), at(q, .5f * (float)k), at(q, .5f * (float)(k + 1)), at(p, .5f * (float)(k + 1)),
                    i & 1 ? b : a);
        }
    for (float x : { x0 + .05f, .5f * (x0 + x1), x1 - .05f }) crate(m, kOwn, x - .01f, x + .01f, -.05f, .035f, -.018f, .018f, kPine * 1.2f, 0);
}
void trousers(Mesh& m, float x, const Vec3& col) {
    crate(m, kOwn, x - .19f, x + .19f, -.24f, 0, -.02f, .02f, col, 0);
    for (float k : { -1.0f, 1.0f })
        crate(m, kOwn, x + k * .10f - .085f, x + k * .10f + .085f, -.92f, -.241f, -.018f, .018f, col * (k > 0 ? .9f : 1.0f), 0);
    for (float k : { -.15f, .15f }) crate(m, kOwn, x + k - .01f, x + k + .01f, -.05f, .035f, -.024f, .024f, kPine * 1.2f, 0);
}
void sock(Mesh& m, float x, const Vec3& col) {
    crate(m, kOwn, x - .035f, x + .035f, -.24f, 0, -.012f, .012f, col, 0);
    crate(m, kOwn, x - .035f, x + .11f, -.30f, -.241f, -.012f, .012f, col * 1.15f, 0);
    crate(m, kOwn, x - .008f, x + .008f, -.04f, .03f, -.016f, .016f, kPine * 1.2f, 0);
}
void hen(Mesh& m, bool pecks) {    // looks toward the viewer
    const Vec3 body(.36f, .15f, .06f), red(.70f, .06f, .04f);
    blob(m, kOwn.at(0, .19f, -.02f), Vec3(.085f, 0, 0), kUp * .09f, kOwn.n * .13f, body, 5, 8);
    for (float s : { -.03f, 0.0f, .03f })
        block(m, kOwn.at(s, .29f, -.15f), Vec3(.012f, 0, 0), normalize(kUp + kOwn.n * -.7f) * .07f, normalize(kOwn.n + kUp * .7f) * .035f,
            body * (s == 0 ? .5f : .7f));
    const Vec3 neck = kOwn.at(0, .24f, .08f), head = pecks ? kOwn.at(0, .07f, .21f) : kOwn.at(0, .37f, .13f);
    rod(m, neck, head, .045f, .03f, body * 1.2f, 6);
    ball(m, head, Vec3(.035f, .035f, .04f), body * 1.3f, 4, 7);
    const Vec3 way = pecks ? normalize(kOwn.n * .5f - kUp) : kOwn.n;
    rod(m, head + way * .03f, head + way * .075f, .013f, .003f, kYellow, 5);
    block(m, head - way * .005f + (pecks ? kOwn.n : kUp) * .042f, Vec3(.006f, 0, 0), kUp * .018f, kOwn.n * .022f, red);
    for (float s : { -.035f, .035f }) {
        beam(m, kOwn.at(s, .12f, 0), kOwn.at(s, .012f, .01f), .006f, kYellow);
        crate(m, kOwn, s - .022f, s + .022f, 0, .012f, -.02f, .05f, kYellow, 0);
    }
}
void pigeon(Mesh& m, bool up) {
    const Vec3 grey(.20f, .22f, .27f);
    blob(m, Vec3(0, 0, 0), Vec3(.055f, 0, 0), kUp * .05f, kOwn.n * .15f, grey, 4, 7);
    ball(m, kOwn.at(0, .03f, .15f), Vec3(.035f, .035f, .04f), grey * .6f, 4, 6);
    block(m, kOwn.at(0, 0, -.18f), Vec3(.045f, 0, 0), kUp * .006f, kOwn.n * .07f, grey * .7f);
    for (float s : { -1.0f, 1.0f }) {
        const float y = up ? .16f : -.10f;
        for (float e : { 1.0f, -1.0f }) {
            const Vec3 o = kUp * e;
            const float l = .004f * e;
            facing(m, o, kOwn.at(s * .03f, .03f + l, .08f), kOwn.at(s * .03f, .03f + l, -.08f), kOwn.at(s * .19f, .03f + .6f * y + l, -.07f),
                kOwn.at(s * .19f, .03f + .6f * y + l, .09f), grey * 1.6f);
            facing(m, o, kOwn.at(s * .19f, .03f + .6f * y + l, .09f), kOwn.at(s * .19f, .03f + .6f * y + l, -.07f),
                kOwn.at(s * .35f, .03f + y + l, -.05f), kOwn.at(s * .35f, .03f + y + l, .01f), grey * .8f);
        }
    }
}
void wheel(Mesh& m, float r, int spokes, const Vec3& col) {
    const int n = 14;
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / (float)n, b = TWO_PI * (float)(i + 1) / (float)n;
        beam(m, kOwn.at(r * std::cos(a), r * std::sin(a), 0), kOwn.at(r * std::cos(b), r * std::sin(b), 0), .07f * r, col);
    }
    for (int i = 0; i < spokes; ++i) {
        const float a = PI * (float)i / (float)spokes;
        beam(m, kOwn.at(-r * std::cos(a), -r * std::sin(a), 0), kOwn.at(r * std::cos(a), r * std::sin(a), 0), .05f * r, i ? col : col * .4f);
    }
}

NyPart shape(int which) {
    NyPart q;
    Mesh& p = q.of(K::Plaster);
    Mesh& w = q.of(K::Wood);
    Mesh& i = q.of(K::Metal);
    Dice g(500u + (uint32_t)which);
    switch (which) {
    case Blades:
        for (int k = 0; k < 4; ++k) {
            const float a = .5f * PI * (float)k;
            const Vec3 d(std::cos(a), 0, std::sin(a)), s = cross(kUp, d);
            block(w, d * .56f, d * .42f, normalize(kUp + s * .22f) * .010f, normalize(s - kUp * .22f) * .085f, kWalnut * 1.8f);
            beam(w, d * .06f, d * .2f, .012f, kBrass);
        }
        break;
    case SmallFan:
        for (int k = 0; k < 3; ++k) {
            const float a = TWO_PI * (float)k / 3.0f;
            const Vec3 d(std::cos(a), std::sin(a), 0), s = cross(kOwn.n, d);
            block(i, d * .56f, d * .38f, normalize(kOwn.n + s * .4f) * .02f, normalize(s - kOwn.n * .4f) * .24f, kSkyBlue);
        }
        break;
    case Stripes:
        for (int k = 0; k < 12; ++k)
            for (int l = 0; l < 10; ++l) {
                const float a = TWO_PI * (float)k / 12.0f, b = TWO_PI * (float)(k + 1) / 12.0f, y0 = .08f * (float)l, y1 = y0 + .08f;
                const Vec3 c(std::cos(a), 0, std::sin(a)), d(std::cos(b), 0, std::sin(b));
                facing(p, c + d, c * .085f + kUp * y0, d * .085f + kUp * y0, d * .085f + kUp * y1, c * .085f + kUp * y1,
                    (k + l) % 6 < 2    ? kRed * 1.2f
                    : (k + l) % 6 == 3 ? kNavy * 3.0f
                                       : kFoam);
            }
        break;
    case Disc:
        rod(p, Vec3(0, .001f, 0), Vec3(0, .007f, 0), 1, 1, kBlack * 1.3f, 20);
        rod(p, Vec3(0, .007f, 0), Vec3(0, .010f, 0), .34f, .34f, kRed, 14);
        for (int k = 0; k < 2; ++k) block(p, Vec3(k ? .66f : -.7f, .009f, 0), Vec3(.24f, 0, 0), kUp * .002f, Vec3(0, 0, .035f), kSlate * 2.6f);
        block(p, Vec3(.17f, .012f, 0), Vec3(.09f, 0, 0), kUp * .002f, Vec3(0, 0, .05f), kPaper);
        break;
    case Rakes:
        for (int k = 0; k < 3; ++k) {
            const float a = TWO_PI * (float)k / 3.0f;
            const Vec3 d(std::cos(a), 0, std::sin(a));
            beam(i, kUp * .09f, d * .92f + kUp * .09f, .035f, kSteel);
            for (int l = 0; l < 4; ++l)
                block(i, d * (.24f + .21f * (float)l) + kUp * .035f, normalize(d + cross(kUp, d) * .6f) * .085f, kUp * .05f,
                    normalize(cross(kUp, d) - d * .6f) * .012f, kSteel * .8f);
        }
        rod(i, Vec3(0, 0, 0), kUp * .24f, .10f, .07f, kBrass, 9);
        break;
    case WashShirts:
        shirt(p, -.85f, kFoam, 1);
        shirt(p, -.05f, kSkyBlue, 1.05f);
        shirt(p, .75f, kRed, .7f);
        break;
    case WashSheet:
        cloth(p, -1.05f, .45f, 1.15f, kFoam, kFoam * .92f, 6);
        cloth(p, .60f, 1.05f, .75f, kSkyBlue, kFoam, 5);
        break;
    case WashSocks:
        for (int k = 0; k < 7; ++k) sock(p, -1.05f + .2f * (float)k, kCloths[(k * 5 / 2) % 6] * 1.2f);
        cloth(p, .45f, .95f, .5f, kYellow, kRed, 4);
        break;
    case WashTrousers:
        trousers(p, -.75f, kNavy * 2.2f);
        trousers(p, -.15f, kMustard * .8f);
        shirt(p, .60f, kSage * 1.5f, .95f);
        break;
    case Chains:
        for (float s : { -.23f, .23f }) beam(i, kOwn.at(s, -1.96f, 0), kOwn.at(s, 0, 0), .009f, kSteel);
        crate(w, kOwn, -.26f, .26f, -2.0f, -1.955f, -.09f, .09f, kRed, 0);
        break;
    case Rope:
        beam(p, kOwn.at(0, -2.3f, 0), kOwn.at(0, 0, 0), .016f, kLinen);
        for (int k = 0; k < 14; ++k) {
            const float a = TWO_PI * (float)k / 14.0f, b = TWO_PI * (float)(k + 1) / 14.0f;
            rod(p, kOwn.at(.29f * std::cos(a), -2.62f + .29f * std::sin(a), 0), kOwn.at(.29f * std::cos(b), -2.62f + .29f * std::sin(b), 0), .09f,
                .09f, kBlack * 1.8f, 7);
        }
        break;
    case WingsUp: pigeon(p, true); break;
    case WingsDown: pigeon(p, false); break;
    case Glints:
        for (int k = 0; k < 70; ++k) {
            const Vec3 c(g.in(-.93f, .93f), .0003f * (float)k, g.in(-.93f, .93f));
            const float l = g.in(.012f, .045f), t = l * .22f;
            for (float s : { -1.0f, 1.0f }) tri(p, kUp, c - Vec3(l, 0, 0), c + Vec3(l, 0, 0), c + Vec3(0, 0, t * s), Vec3(.50f, .66f, .70f));
        }
        break;
    case Goldfish:
        blob(p, Vec3(0, 0, 0), Vec3(.065f, 0, 0), kUp * .026f, kOwn.n * .016f, Vec3(.85f, .26f, .03f), 5, 8);
        for (float e : { 1.0f, -1.0f })
            tri(p, kOwn.n * e, kOwn.at(-.055f, 0, .002f * e), kOwn.at(-.115f, .035f, .002f * e), kOwn.at(-.115f, -.035f, .002f * e),
                Vec3(.90f, .42f, .10f));
        break;
    case Bob:
        beam(i, kOwn.at(0, -.93f, 0), kOwn.at(0, 0, 0), .010f, kBrass);
        rod(i, kOwn.at(0, -.88f, -.02f), kOwn.at(0, -.88f, .025f), .12f, .12f, kBrass * 1.2f, 14);
        break;
    case Bell:
        lathe(i, Vec3(0, -.92f, 0), { { .50f, 0 }, { .54f, .03f }, { .40f, .22f }, { .31f, .60f }, { .24f, .78f }, { .08f, .86f }, { 0, .86f } },
            kBrass * .9f, 18);
        lathe(i, Vec3(0, -.92f, 0), { { 0, .75f }, { .22f, .70f }, { .38f, .2f }, { .50f, 0 } }, kBrass * .4f, 18);
        ball(i, Vec3(0, -.90f, 0), Vec3(.08f, .09f, .08f), kIron * 1.6f, 5, 8);
        beam(i, Vec3(0, -.84f, 0), Vec3(0, -.2f, 0), .02f, kIron);
        crate(w, kOwn, -.6f, .6f, -.08f, .06f, -.09f, .09f, kOldWood * 1.4f, 0);
        break;
    case Needle:
        beam(i, Vec3(0, 0, 0), Vec3(0, .20f, 0), .003f, kChrome);
        block(i, Vec3(0, .15f, 0), Vec3(.012f, 0, 0), kUp * .010f, Vec3(0, 0, .005f), kBrass);
        break;
    case HenUp: hen(p, false); break;
    case HenDown: hen(p, true); break;
    case RedBall:
        ball(p, Vec3(0, 0, 0), Vec3(1, 1, 1), Vec3(.62f, .20f, .05f), 8, 12);
        for (int k = 0; k < 14; ++k) {
            const float a = TWO_PI * (float)k / 14.0f, b = TWO_PI * (float)(k + 1) / 14.0f;
            beam(p, Vec3(1.005f * std::cos(a), 1.005f * std::sin(a), 0), Vec3(1.005f * std::cos(b), 1.005f * std::sin(b), 0), .03f, kBlack);
        }
        break;
    case Paper:
        lathe(q.glow, Vec3(0, -1, 0), { { .3f, .05f }, { .75f, .35f }, { 1, 1 }, { .75f, 1.65f }, { .3f, 1.95f } }, Vec3(.95f, .52f, .20f), 10);
        for (float y : { .97f, -.97f }) rod(w, Vec3(0, y - .03f, 0), Vec3(0, y + .03f, 0), .33f, .33f, kRed, 9);
        beam(w, Vec3(0, 1, 0), Vec3(0, 2.2f, 0), .025f, kBlack);
        break;
    case Drops:
        for (int k = 0; k < 9; ++k)
            ball(p, Vec3(g.in(-.045f, .045f), -.045f * (float)k, g.in(-.045f, .045f)), Vec3(.007f, .024f, .007f), Vec3(.52f, .70f, .76f), 3, 5);
        break;
    case Spray:
        for (int k = 0; k < 17; ++k) {
            const float t = ((float)k + .5f) / 17.0f;
            ball(p, kOwn.at(g.in(-.08f, .08f) * t, 1.35f * t * (1 - t) - .12f * t, t), Vec3(.007f, .010f, .012f), Vec3(.56f, .74f, .80f), 3, 5);
        }
        break;
    case Jet: {
        Vec3 a(0, 0, 0);
        for (int k = 1; k <= 8; ++k) {
            const float t = (float)k / 8.0f;
            const Vec3 b = kOwn.at(0, .5f * t - .62f * t * t, t);
            rod(p, a, b, .012f + .025f * t, .012f + .025f * (t + .1f), Vec3(.50f, .68f, .74f), 6);
            a = b;
        }
        for (int k = 0; k < 14; ++k)
            ball(p, kOwn.at(g.in(-.12f, .12f), g.in(-.12f, .04f), g.in(.82f, 1.12f)), Vec3(.014f, .012f, .014f), Vec3(.66f, .80f, .84f), 3, 5);
        break;
    }
    case Spokes: wheel(i, 1, 3, kChrome * .8f); break;
    case Shade: rod(p, kOwn.at(0, 0, 0), kOwn.at(0, 0, .02f), 1, 1, kBlack, 14); break;
    case Wisp:
        for (int k = 0; k < 7; ++k) {
            const float t = (float)k / 6.0f;
            ball(p, Vec3(.55f * std::sin(4.2f * t), t, .55f * std::cos(3.1f * t) * t),
                Vec3(1, .16f, 1) * (.20f + .22f * std::sin(PI * (.15f + .8f * t))), kFoam * (.95f - .12f * t), 4, 7);
        }
        break;
    case SparksA:
    case SparksB:
        for (int k = 0; k < 16; ++k) {
            const float a = g.in(0, TWO_PI), e = g.in(-.5f, 1.2f), l = g.in(.12f, .5f);
            const Vec3 d = normalize(Vec3(std::cos(a), e, std::sin(a)));
            beam(q.glow, d * l, d * (l + .07f) - kUp * .02f, .0045f, Vec3(1.0f, .62f, .22f));
        }
        ball(q.glow, Vec3(0, 0, 0), Vec3(.035f, .035f, .035f), Vec3(.85f, .92f, 1.0f), 4, 7);
        break;
    default:
        crate(p, kOwn, -.11f, .11f, .02f, .075f, -.035f, .035f, Vec3(.055f, .19f, .13f) * 1.4f, 0);
        crate(p, kOwn, -.105f, .105f, .075f, .115f, -.032f, .032f, kLinen, 0);
        crate(p, kOwn, -.115f, .115f, .115f, .128f, -.038f, .038f, kSlate * 1.4f, 0);
        break;
    }
    q.lit = !q.glow.idx.empty();
    return q;
}
float reach(Mv k) {    // how far off a thing still moves
    switch (k) {
    case Mv::Flock: return 150;
    case Mv::Cloth: return 55;
    case Mv::Swing:
    case Mv::Pole:
    case Mv::Sprinkler: return 48;
    case Mv::Pendulum:
    case Mv::Water:
    case Mv::Lantern:
    case Mv::Neon: return 36;
    case Mv::Hen:
    case Mv::Ball:
    case Mv::Steam: return 32;
    default: return 22;
    }
}

struct Life : NyMover {
    std::vector<Moving> jobs;
    Life() {
        if (book().moving.empty())
            for (int i = 0; i < (int)Place::Count; ++i) {
                NyDetail waste;
                raise((Place)i, waste);
            }
        jobs = book().moving;
        for (Moving& j : jobs) {
            if (j.kind == Mv::Cloth) j.f.n = cross(kUp, j.f.r);
            else j.f.r = cross(j.f.n, kUp);
        }    // a turn, never a mirror
        models.resize(Models);
        for (int i = 0; i < Models; ++i) models[(size_t)i].part = shape(i);
    }
    void put(int m, const Mat4& at) { models[(size_t)m].at.push_back(at); }

    void washing(const Moving& j, float t) {    // three pieces to a model: a line full is two or three draws
        const int n = std::max(1, (int)(j.b / 3 + .5f));
        const float gust = .10f + .09f * std::sin(.31f * t + j.c) + .05f * std::sin(.83f * t);
        for (int i = 0; i < n; ++i) {
            const float s = ((float)i + .5f) / (float)n, drop = 4 * j.a * s * (1 - s), slope = -4 * j.a * (1 - 2 * s) / std::max(1.0f, j.f.len);
            Face f = j.f;
            f.r = normalize(j.f.r + kUp * slope);
            const float a = gust + .10f * std::sin(1.7f * t + 1.3f * (float)i + j.c);
            const Vec3 up = normalize(cross(f.r, f.n) * -1.0f), y = up * std::cos(a) + f.n * std::sin(a);
            put(WashShirts + (int)(chanceOf((uint32_t)(j.c * 7.0f) + 31u * (uint32_t)i) * 3.99f),
                axes(f.r, y, cross(f.r, y), j.f.o + j.f.r * (j.f.len * s) - kUp * (drop + .02f)));
        }
    }
    void hens(const Moving& j, double seconds, float hour) {    // walk a little, stop, peck, look scandalised
        if (hour < 6 || hour > 20) return;    // on the perch
        for (int i = 0; i < (int)j.b; ++i) {
            const double beat = seconds / 4.6 + j.a + .37 * i;
            const uint32_t k = (uint32_t)(int64_t)std::floor(beat), id = 977u * (uint32_t)i + (uint32_t)(j.a * 100);
            auto spot = [&](uint32_t s) {
                const float a = TWO_PI * chanceOf(s * 13u + id), r = j.c * std::sqrt(chanceOf(s * 29u + id + 5u));
                return Vec3(r * std::cos(a), 0, r * std::sin(a));
            };
            const float u = (float)(beat - std::floor(beat)), go = ease(u / .34f);
            const Vec3 a = spot(k), b = spot(k + 1), way = b - a, d = length(way) > .05f ? normalize(way) : Vec3(1, 0, 0);
            const bool pecks = u > .42f && frac(u * 7 + .2f * (float)i) < .45f;
            put(pecks ? HenDown : HenUp,
                stood({ j.f.o, cross(d, kUp), d, 0 }, j.f.o + a + way * go + kUp * (u < .34f ? .008f * std::fabs(std::sin(40 * u)) : 0)));
        }
    }
    void flock(const Moving& j, float t, float hour) {
        if (hour < 6.5f || hour > 19.5f) return;
        for (int i = 0; i < (int)j.b; ++i) {
            const float lag = .055f * (float)i + .3f * chanceOf((uint32_t)i + 71u), a = j.c * t - lag,
                        r = j.a * (.84f + .16f * std::sin(.23f * t + 2.1f * chanceOf((uint32_t)i))) + 1.1f * (chanceOf((uint32_t)i * 3u) - .5f);
            const Vec3 d(-std::sin(a), 0, std::cos(a));
            const float beat = 3.3f * t + chanceOf((uint32_t)i * 11u);
            const Vec3 at = j.f.o + Vec3(r * std::cos(a), .07f * j.a * std::sin(.41f * t - 2 * lag) + 1.2f * (chanceOf((uint32_t)i * 7u) - .5f),
                                        r * std::sin(a));
            const Face f{ at, cross(d, kUp), d, 0 };
            const float bank = std::fmod(.09f * t + .1f * lag, 1.0f) < .35f ? .25f : .0f;    // now and then they only glide
            put(bank > 0 || frac(beat) < .5f ? WingsUp : WingsDown, rolled(f, at, .32f, 1, 1, 1));
        }
    }
    void film(const Moving& j, float t) {    // THE EEL OF CANAL STREET, reel two, on a lit sheet
        int layer = 0;
        auto disc = [&](float x, float y, float r) {
            r = std::min(r, std::min(j.a - std::fabs(x), j.b - std::fabs(y)));
            if (r > .02f) put(Shade, rolled(j.f, j.f.at(x, y, .004f + .003f * (float)layer), 0, r, r, .1f));
            ++layer;
        };
        const float s = std::fmod(t, 24.0f);
        if (s < 12)
            for (int i = 0; i < 9; ++i) {
                const float x = -3.0f + .5f * s - .21f * (float)i;
                if (std::fabs(x) < j.a) disc(x, .32f * std::sin(2.4f * x + 1.5f * t) - .1f, .20f - .017f * (float)i);
            }    // it crosses, left to right
        else if (s < 18) {
            const float o = ease((s - 12) / 2.5f);
            disc(0, 0, .95f * o);
        }    // its open mouth
        else
            for (int i = 0; i < 3; ++i) {
                const float x = 2.2f - .55f * (s - 18) + .62f * (float)i, hop = .05f * std::fabs(std::sin(6 * t + (float)i));
                if (std::fabs(x) < j.a) {
                    disc(x, .30f + hop, .13f);
                    disc(x, .02f + hop, .19f);
                    disc(x - .06f, -.32f, .10f);
                    disc(x + .08f, -.34f + .06f * std::sin(9 * t), .09f);
                }
            }    // everybody runs
    }

    void update(double seconds, float hour, const Vec3& eye) override {
        for (NyModel& m : models) m.at.clear();
        const float t = (float)std::fmod(seconds, 7200.0);
        for (const Moving& j : jobs) {
            const Vec3 d = eye - j.f.o;
            const float far_ = reach(j.kind);
            if (dot(d, d) > far_ * far_) continue;
            const Face& f = j.f;
            switch (j.kind) {
            case Mv::Fan:
                if (j.b > 0) put(SmallFan, rolled(f, f.o, 9 * t, j.a, j.a, j.a));
                else put(Blades, spun(f, f.o, 3.6f * t + f.o.x, j.a, 1));
                break;
            case Mv::Pole: put(Stripes, spun(f, f.o, 1.5f * t, j.a / .085f, j.b / .80f)); break;
            case Mv::Record: put(Disc, spun(f, f.o, -3.49f * t + j.b, j.a, 1)); break;
            case Mv::Roaster: put(Rakes, spun(f, f.o, 1.1f * t, j.a, 1)); break;
            case Mv::Cloth: washing(j, t); break;
            case Mv::Swing: {
                const bool rope = j.a > 2.5f;
                const float a = j.b * std::sin(t * std::sqrt(9.8f / j.a) + j.c);
                put(rope ? Rope : Chains, swung(f, f.o, a));
                break;
            }
            case Mv::Flock: flock(j, t, hour); break;
            case Mv::Water:
                for (int i = 0; i < 2; ++i) {
                    const float a = .7f * t + PI * (float)i, e = .035f;
                    put(Glints,
                        axes(f.r * j.a * (i ? -.95f : .95f), kUp, f.n * (i ? .95f : -.95f) * j.b,
                            f.o + f.r * (e * j.a * std::cos(a)) + f.n * (e * j.b * std::sin(1.3f * a)) + kUp * (.5f * j.c * std::sin(1.1f * a))));
                }
                break;
            case Mv::Wheel: put(Spokes, rolled(f, f.o, -j.b * t, j.a, j.a, j.a)); break;
            case Mv::Neon: film(j, t); break;
            case Mv::Steam:
                for (int i = 0; i < 2; ++i) {
                    const float u = frac(.22f * t + .5f * (float)i + j.c), s = std::sin(PI * u);
                    if (s > .12f) put(Wisp, spun(f, f.o + kUp * (.35f * j.b * u), .8f * t + 2.4f * (float)i, .7f * j.a * s, .62f * j.b * s));
                }
                break;
            case Mv::Sparks: {
                const float s = frac(.11f * t);
                if (s < .6f)
                    put(frac(13 * t) < .5f ? SparksA : SparksB, spun(f, f.o, 9 * std::floor(26 * t), .7f + .5f * chanceOf((uint32_t)(26 * t))));
                break;
            }
            case Mv::Drip: {
                const float slow = 1 / (.46f * std::sqrt(j.a)), room = std::max(.02f, j.a - .4f);
                for (int i = 0; i < (j.a > .5f ? 3 : 1); ++i) {
                    const float u = frac(slow * t + (float)i / 3.0f);
                    put(Drops, spun(f, f.o - kUp * (room * u * u), (float)i, 1, std::min(1.0f, j.a / .45f)));
                }
                break;
            }
            case Mv::Ball: {
                const float u = frac(t / (2.2f + .5f * j.a)), go = u < .5f ? 2 * u : 2 - 2 * u, x = j.c > 0 ? go : ease(go);
                const Vec3 o = f.o + f.n * (j.a * x) + kUp * (j.c * std::fabs(std::sin(PI * 3 * go)));
                const float a = j.a * x / j.b, c = std::cos(a), s = std::sin(a);
                put(RedBall, axes(f.r * j.b, (kUp * c + f.n * s) * j.b, (f.n * -c + kUp * s) * j.b, o));
                break;
            }
            case Mv::Hen: hens(j, seconds, hour); break;
            case Mv::Fish:
                for (int i = 0; i < (int)j.b; ++i) {
                    const float w = .24f + .16f * chanceOf((uint32_t)i + 3u), a = w * t + 2.4f * (float)i;
                    const bool pond = j.c > 1;
                    const float x = .5f * j.a * .82f * std::cos(a), z = pond ? .5f * j.c * std::sin(a) : .07f * std::sin(a);
                    if (pond) {
                        const Vec3 way = normalize(f.r * (-.41f * j.a * std::sin(a)) + f.n * (.5f * j.c * std::cos(a)));
                        put(Goldfish, axes(way, kUp * .15f, cross(way, kUp), f.o + f.r * x + f.n * z + kUp * (.001f * (float)i)));
                    } else {
                        const float s = std::sin(a) > 0 ? -1.0f : 1.0f;
                        put(Goldfish, axes(f.r * s, kUp, f.n * -s, f.at(x, j.c * (.12f + .8f * ((float)i + .5f) / j.b), z)));
                    }
                }
                break;
            case Mv::Metronome: put(Needle, rolled(f, f.o, .42f * std::sin(TWO_PI * t / j.b), 1, j.a / .20f, 1)); break;
            case Mv::Sprinkler:
                if (hour > 7 && hour < 20) {
                    if (j.b > 0) put(Jet, spun(f, f.o, .12f * std::sin(2.1f * t), j.a, 1.6f));
                    else
                        for (int i = 0; i < 2; ++i) put(Spray, spun(f, f.o, 1.9f * t + PI * (float)i, j.a, 1.2f));
                }
                break;
            case Mv::Lantern: {
                const float a = .07f * std::sin(1.4f * t + j.c);
                put(Paper, rolled(f, f.o + f.r * (j.a * std::sin(a)) - kUp * (j.a * std::cos(a)), a, j.b, j.b, j.b));
                break;
            }
            case Mv::Trolley: {
                const float u = frac(t / (2 * j.b)), go = u < .5f ? ease(2.4f * u) : 1 - ease(2.4f * (u - .5f));
                put(Tram, stood(f, f.at((2 * go - 1) * (j.a - .12f), 0, 0)));
                break;
            }
            case Mv::Pendulum: {
                const float s = std::sin(TWO_PI * (t / j.b + j.c));
                if (j.b > 2.2f) put(Bell, rolled(f, f.o, .5f * s * clampf(3 * std::sin(TWO_PI * t / 90) - 1.5f, 0.0f, 1.0f), j.a, j.a, j.a));
                else put(Bob, rolled(f, f.o, .10f * s, 1, j.a, 1));
                break;
            }    // the bell rings a while and rests a while
            case Mv::Count: break;
            }
        }
    }
};
}}
std::unique_ptr<NyMover> makeKingsIn() { return std::make_unique<kingsin::Life>(); }
}
