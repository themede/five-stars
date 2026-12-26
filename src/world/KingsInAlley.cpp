// KingsInAlley.cpp - behind the tenements of Ropewalk Avenue: washing over one's head, a
// court with two rings, iron stairs up to four roofs that are one roof; and the burnt
// lots of Elder Street, which grew.
#include "KingsInYards.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const float kRoof = 14.2f;

// Painted straight on a brick wall by the whole block, one summer: a sun, a bridge, faces.
void mural(House& w, const Face& f, float x0, float x1, float high, int theme) {
    Mesh& p = w.h.forms.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Plaster);
    float d = .012f;
    auto quad = [&](float a, float b, float y0, float y1, const Vec3& c) { panel(p, f, std::max(x0, a), std::min(x1, b), y0, y1, d, c); };
    auto disc = [&](float x, float y, float r, const Vec3& c, float from = 0, float to = TWO_PI) {
        const int n = 22;
        for (int i = 0; i < n; ++i) {
            const float a = lerpf(from, to, (float)i / (float)n), b = lerpf(from, to, (float)(i + 1) / (float)n);
            tri(p, f.n, f.at(x, y, d), f.at(x + r * std::cos(a), y + r * std::sin(a), d), f.at(x + r * std::cos(b), y + r * std::sin(b), d), c);
        }
    };
    auto next = [&]() { d += .004f; };
    const float W = x1 - x0;
    quad(x0, x1, .5f, high, theme ? Vec3(.07f, .11f, .26f) : Vec3(.62f, .30f, .12f));
    next();
    if (theme == 0) {
        const float sx = x0 + .34f * W, sy = .50f * high;    // a sun with a face, going down behind the bridge
        for (int i = 0; i < 18; ++i) {
            const float a = TWO_PI * (float)i / 18.0f, b = a + .16f;
            tri(p, f.n, f.at(sx, sy, d), f.at(sx + .48f * high * std::cos(a), sy + .48f * high * std::sin(a), d),
                f.at(sx + .48f * high * std::cos(b), sy + .48f * high * std::sin(b), d), Vec3(.78f, .52f, .08f));
        }
        next();
        disc(sx, sy, .29f * high, Vec3(.80f, .62f, .16f));
        next();
        for (float s : { -1.0f, 1.0f }) { disc(sx + s * .11f * high, sy + .06f * high, .045f * high, kFoam); }
        disc(sx, sy - .05f * high, .13f * high, Vec3(.56f, .10f, .07f), PI, TWO_PI);
        next();
        for (float s : { -1.0f, 1.0f }) disc(sx + s * .10f * high, sy + .055f * high, .022f * high, kBlack);
        next();
        quad(x0, x1, .5f, 1.35f, Vec3(.06f, .26f, .36f));
        next();
        for (int i = 0; i < 9; ++i) {
            const float a = x0 + W * ((float)i + .1f) / 9.0f;
            quad(a, a + .07f * W, .72f + .22f * (float)(i % 3), .77f + .22f * (float)(i % 3), Vec3(.40f, .62f, .66f));
        }
        next();
        const float t0 = x0 + .62f * W, t1 = x0 + .92f * W;    // the bridge
        for (float t : { t0, t1 }) quad(t - .05f * W * .5f, t + .05f * W * .5f, 1.0f, .86f * high, Vec3(.20f, .10f, .14f));
        next();
        quad(x0 + .45f * W, x1, 1.62f, 1.80f, Vec3(.20f, .10f, .14f));
        next();
        for (int i = 0; i < 14; ++i) {
            const float a = (float)i / 14.0f, b = (float)(i + 1) / 14.0f, ya = lerpf(.36f * high, .84f * high, (2 * a - 1) * (2 * a - 1)),
                        yb = lerpf(.36f * high, .84f * high, (2 * b - 1) * (2 * b - 1)), xa = lerpf(t0, t1, a), xb = lerpf(t0, t1, b);
            facing(p, f.n, f.at(xa, ya, d), f.at(xb, yb, d), f.at(xb, yb + .09f, d), f.at(xa, ya + .09f, d), kCream);
            if (i) {
                d += .004f;
                quad(xa - .015f, xa + .015f, 1.81f, ya - .01f, kCream);
                d -= .004f;
            }
        }
    } else {
        for (int i = 0; i < 34; ++i) disc(x0 + W * w.g.in(.03f, .97f), high * w.g.in(.35f, .96f), w.g.in(.02f, .06f), kCream);
        next();
        for (int k = 0; k < 4; ++k) {    // four neighbours, as large as they thought themselves
            static const Vec3 skin[4] = { { .30f, .16f, .09f }, { .62f, .42f, .30f }, { .44f, .27f, .16f }, { .20f, .11f, .07f } },
                              coat[4] = { { .62f, .10f, .08f }, { .12f, .42f, .34f }, { .66f, .48f, .10f }, { .44f, .22f, .52f } };
            const float c = x0 + W * (.14f + .24f * (float)k), y = .50f * high + .03f * high * (float)(k % 2), r = .105f * high;
            disc(c, .5f, .24f * high, coat[k], 0, PI);
            d += .004f;
            quad(c - .035f * high, c + .035f * high, .5f + .20f * high, y, skin[k] * .85f);
            d += .004f;
            disc(c, y + .03f * high, r * 1.28f, k % 2 ? kBlack * 1.3f : Vec3(.24f, .12f, .05f));
            d += .004f;
            disc(c, y, r, skin[k]);
            d += .004f;
            for (float s : { -1.0f, 1.0f }) disc(c + s * .4f * r, y + .15f * r, .13f * r, kFoam);
            disc(c, y - .32f * r, .34f * r, k == 2 ? kFoam : Vec3(.52f, .10f, .08f), PI, TWO_PI);
            d += .004f;
            for (float s : { -1.0f, 1.0f }) disc(c + s * .4f * r, y + .13f * r, .065f * r, kBlack);
            d -= .016f;
        }
    }
}

// What is kept on a roof: tar, a parapet, tanks, wires, chairs.
void roofs(House& w) {
    const float u0 = -18.6f, u1 = -.02f, v0 = 30.9f, v1 = 68.9f, y = kRoof;
    // The city draws the parapets; they stop a body here, but not where the iron stairs come up.
    for (const Box3& k :
        { Box3{ u1 - .24f, u1, y, y + .62f, v0, 45.6f }, Box3{ u1 - .24f, u1, y, y + .62f, 53.2f, v1 }, Box3{ u0, u0 + .24f, y, y + .95f, v0, v1 } })
        w.s.solid(k.u0, k.u1, k.y0, k.y1, k.v0, k.v1);
    for (int i = 0; i < 4; ++i)
        w.ground(K::Asphalt, u0 + .3f, u1 - .3f, v0 + 9.5f * (float)i + .1f, v0 + 9.5f * (float)(i + 1) - .1f,
            Vec3(.13f, .13f, .135f) * (i % 2 ? 1.0f : 1.5f), y + .03f);
    // The heads of the four stairs stand there already: each gets its door, and something kept beside it.
    const float head[4][3] = { { -5.51f, 55.93f, 0 }, { -10.60f, 42.99f, 1 }, { -7.29f, 64.72f, 2 }, { -9.42f, 34.26f, 3 } };
    for (const float* h : head) {
        static const Vec3 leaf[4] = { { .10f, .44f, .44f }, { .46f, .12f, .09f }, { .54f, .42f, .16f }, { .14f, .24f, .40f } };
        const Face f = w.free(h[0], h[1], kToRight, y);
        doorOn(w, f, -.35f, .02f, leaf[(int)h[2]]);
        bulkhead(w, f, .55f, 2.1f, 26);
        crate(w.thing(f).of(K::Softwood), f, .45f, 1.1f, .03f, .40f, .05f, .50f, kPine * .8f, 0);
        lathe(w.thing(f).of(K::Metal), f.at(.75f, .40f, .27f), { { .11f, 0 }, { .13f, .24f }, { .12f, .24f }, { 0, .06f } },
            leaf[((int)h[2] + 1) % 4] * 1.4f, 9);
        solidOn(w.s, f, .45f, 1.1f, 0, .42f, .05f, .50f);
    }
    // The lofts: two keepers, one sky, no words exchanged since 1961.
    for (int k = 0; k < 2; ++k) {
        const Face L = w.free(k ? -14.2f : -12.0f, k ? 56.4f : 52.4f, kToRight, y);
        pigeonLoft(w, L, k ? 3.0f : 3.6f);
        w.person(L, .4f, 1.5f, Act::Work, k ? "whistles two notes and they turn" : "holds one to the light, reads the ring");
        look(w, L, -.7f, 1.5f, k ? "Tumblers, and a stray that stayed" : "Homers. The best hen is on the nest");
    }
    w.moves(Mv::Flock, w.free(-6.0f, 52.0f, kToFront, y + 15.0f), 17.0f, 22, .20f);
    {
        const Vec3 a = w.h.at(-3.4f, y, 53.4f);
        beam(w.h.things.at(a).of(K::Softwood), a, a + kUp * 1.0f, .02f, kPine);
        const Vec3 t = w.h.at(-9.4f, y, 55.2f);
        beam(w.h.things.at(t).of(K::Softwood), t, t + kUp * 4.2f - w.s.plan.r * .8f, .022f, kPine);
        for (int i = 0; i < 4; ++i)
            facing(w.h.things.at(t).of(K::Plaster), w.s.plan.in * (i & 1 ? 1.0f : -1.0f), t + kUp * 4.15f - w.s.plan.r * .8f,
                t + kUp * 3.7f - w.s.plan.r * .72f, t + kUp * 3.6f - w.s.plan.r * 1.5f, t + kUp * 3.95f - w.s.plan.r * 1.6f, kRed);
    }
    // Tar beach.
    for (int i = 0; i < 3; ++i) {
        const Face f = w.free(-4.8f, 33.4f + 1.9f * (float)i, kToRight, y);
        lounger(w, f, i == 1 ? kSkyBlue : i ? kMustard : kRed);
        if (i != 1) w.person(f, 0, 0, Act::Sit, i ? "has fallen asleep on one side only" : "turns a page, and herself", true);
        else sit(w, f, 0, 0, "Tar beach: a lounger with a skyline");
    }
    parasol(w, -5.6f, y, 36.2f, 1.4f, kFoam, kSkyBlue);
    flat(w.h, w.h.thing(-7.4f, 33.6f).of(K::Plaster), -8.0f, -6.9f, 32.4f, 34.4f, y + .045f, true, Vec3(.60f, .24f, .34f));
    crate(w.h.thing(-6.4f, 32).of(K::Moulded), w.free(-6.2f, 32.2f, kToRight, y), -.30f, .30f, .04f, .36f, -.20f, .20f, kRed, 0);
    crate(w.h.thing(-6.4f, 32).of(K::Plaster), w.free(-6.2f, 32.2f, kToRight, y), -.31f, .31f, .36f, .42f, -.21f, .21f, kFoam, 0);
    for (float v : { 61.6f, 67.4f }) {
        const float vv = v;
        for (float u : { -5.8f, -2.6f }) {
            const Vec3 o = w.h.at(u, y, vv);
            rod(w.h.forms.at(o).of(K::Planks), o, o + kUp * 2.2f, .045f, .04f, kOldWood, 6);
            w.s.solid(u - .06f, u + .06f, y, y + 2.2f, vv - .06f, vv + .06f, Surface::Wood);
        }
    }
    for (float u : { -5.8f, -2.6f }) washing(w, { u, y + 2.1f, 61.6f }, { u, y + 2.1f, 67.4f }, 5);
    w.person(w.free(-4.2f, 65.0f, kToLeft, y), 0, 0, Act::Work, "takes in the sheets, looks at the clouds", true);
    // Half a farm in tubs, and aerials like a row of combs.
    for (int i = 0; i < 4; ++i) {
        const float u = -17.4f, v = 41.4f + 1.9f * (float)i;
        const Vec3 o = w.h.at(u, y, v);
        lathe(w.h.things.at(o).of(K::Metal), o, { { .42f, 0 }, { .48f, .42f }, { .46f, .42f }, { .44f, .36f }, { 0, .36f } },
            i % 2 ? kSteel : kSkyBlue * .8f, 13);
        w.s.solid(u - .42f, u + .42f, y, y + .42f, v - .42f, v + .42f, Surface::Metal);
        for (int k = 0; k < 14; ++k) {
            const float a = 2.4f * (float)k, h = .5f + .06f * (float)k;
            leafAt(w.h.things.at(o).of(K::Grass), o + Vec3(.18f * std::sin(a), h, .18f * std::cos(a)), normalize(Vec3(std::sin(a), .8f, std::cos(a))),
                .13f, a, kLeaf * w.g.in(.6f, 1.0f));
            if (k % 4 == 0)
                ball(w.h.things.at(o).of(K::Plaster), o + Vec3(.22f * std::sin(a + 1), h, .22f * std::cos(a + 1)), Vec3(.04f, .04f, .04f),
                    i % 2 ? kRed : kMustard, 3, 6);
        }
    }
    for (int i = 0; i < 6; ++i) {
        const Vec3 o = w.h.at(-16.2f + .9f * (float)(i % 3), y, 60.6f + 2.6f * (float)(i / 3) + .5f * (float)(i % 2));
        Mesh& m = w.h.things.at(o).of(K::Metal);
        const float h = 2.0f + .4f * (float)(i % 3);
        rod(m, o, o + kUp * h, .016f, .012f, kSteel, 5);
        const Vec3 d = normalize(w.s.plan.r + w.s.plan.in * (.4f * (float)(i % 3) - .3f)), e = cross(kUp, d);
        beam(m, o + kUp * (h - .1f) - d * .7f, o + kUp * (h - .1f) + d * .7f, .010f, kSteel);
        for (int k = 0; k < 7; ++k)
            beam(m, o + kUp * (h - .1f) + d * (-.65f + .21f * (float)k) - e * (.46f - .04f * (float)k),
                o + kUp * (h - .1f) + d * (-.65f + .21f * (float)k) + e * (.46f - .04f * (float)k), .006f, kSteel);
    }
    // Somebody plays up here at night, because downstairs there is a baby.
    {
        const Face c = w.free(-3.0f, 56.0f, kToRight, y);
        chair(w.thing(c), c, Seat::Slat, kPine);
        w.person(c, 0, 0, Act::Sit, "plays a horn at the river, softly", true);
        const Face d = w.free(-3.0f, 58.0f, kToRight, y);
        chair(w.thing(d), d, Seat::Shell, kMustard);
        sit(w, d, 0, 0, "The other chair on the roof");
    }
    look(w, w.free(-.6f, 60.0f, kToLeft, y), 0, .9f, "Yards, washing, the towers over the river");
    w.s.out.labels.push_back({ "The tenement roofs", w.h.at(-9, y, 50), 2 });
}

void ballCourt(House& w) {
    const float u0 = 12.4f, u1 = 27.4f, v0 = 42.6f, v1 = 70.6f;
    w.ground(K::Asphalt, u0 - 1.2f, u1 + 1.2f, v0 - 1.2f, v1 + 1.2f, Vec3(.17f, .20f, .19f), .034f);
    flat(w.h, w.h.form(20, 56).of(K::Plaster), u0 + 5.1f, u1 - 5.1f, v0, v0 + 5.6f, .042f, true, Vec3(.10f, .26f, .20f));
    flat(w.h, w.h.form(20, 56).of(K::Plaster), u0 + 5.1f, u1 - 5.1f, v1 - 5.6f, v1, .042f, true, Vec3(.10f, .26f, .20f));
    {
        Mesh& p = w.h.form(20, 56).of(K::Plaster);
        const Vec3 c = w.h.at(.5f * (u0 + u1), 0, .5f * (v0 + v1));
        for (int i = 0; i < 24; ++i) {
            const float a = TWO_PI * (float)i / 24.0f, b = TWO_PI * (float)(i + 1) / 24.0f;
            const Vec3 e(std::sin(a), 0, std::cos(a)), g(std::sin(b), 0, std::cos(b));
            facing(p, kUp, c + e * 1.74f + kUp * .050f, c + g * 1.74f + kUp * .050f, c + g * 1.80f + kUp * .050f, c + e * 1.80f + kUp * .050f, kFoam);
            tri(p, kUp, c + kUp * .042f, c + e * 1.7f + kUp * .042f, c + g * 1.7f + kUp * .042f, Vec3(.56f, .22f, .08f));
        }
    }
    for (int half = 0; half < 2; ++half) {
        const float v = half ? v1 : v0;
        hoopPost(w, w.free(.5f * (u0 + u1), half ? v + .1f : v - .1f, half ? kToFront : kToBack), true);
    }
    auto L = [&](float a, float b, float c, float d, float y) { line(w, a, b, c, d, .06f, kFoam, y); };
    L(u0, v0, u0, v1, .046f);
    L(u1, v0, u1, v1, .046f);
    L(u0, v0, u1, v0, .050f);
    L(u0, v1, u1, v1, .050f);
    L(u0, .5f * (v0 + v1), u1, .5f * (v0 + v1), .046f);
    for (int half = 0; half < 2; ++half) {
        const float v = half ? v1 : v0, s = half ? -1.0f : 1.0f;
        for (float u : { u0 + 5.1f, u1 - 5.1f }) L(u, v, u, v + s * 5.6f, .054f);
        L(u0 + 5.1f, v + s * 5.6f, u1 - 5.1f, v + s * 5.6f, .058f);
    }
    fence(w, u0 - 1.3f, v0 - 1.3f, u0 - 1.3f, v1 + 1.3f, 3.2f, Fence::Link, kSteel * .8f, 12.0f, 14.2f);
    fence(w, u1 + 1.3f, v0 - 1.3f, u1 + 1.3f, v1 + 1.3f, 3.2f, Fence::Link, kSteel * .8f);
    fence(w, u0 - 1.2f, v0 - 1.3f, u1 + 1.2f, v0 - 1.3f, 3.2f, Fence::Link, kSteel * .8f, 1.0f, 2.8f);
    static const char* const who[8] = { "calls for the ball, does not get it", "guards a cousin too closely", "has the best shoes on the block",
        "says that was a foul", "says that was no foul", "runs the break alone", "sets a screen like a wardrobe",
        "shoots, and does not watch it go in" };
    for (int i = 0; i < 8; ++i)
        w.person(w.free(20.0f + 5.4f * std::sin(2.4f * (float)i + .4f), 50.4f + 3.6f * std::cos(1.7f * (float)i), (i % 4) * .5f * PI), 0, 0,
            Act::Dance, who[i], true);
    w.moves(Mv::Ball, w.free(19.0f, 47.6f, kToFront, .13f), 3.0f, .12f, 1.7f);
    ball(w.h.thing(14, 60).of(K::Plaster), w.h.at(14.2f, .17f, 68.8f), Vec3(.12f, .12f, .12f), Vec3(.56f, .22f, .08f), 7, 11);
    // Boards on beer crates, two rows, along the fence outside.
    for (int r = 0; r < 2; ++r) {
        const float u = 9.4f - .8f * (float)r, h = .42f + .34f * (float)r;
        w.s.box(w.h.form(u, 58).of(K::Softwood), u - .17f, u + .17f, h - .05f, h, 57.4f, 63.4f, kPine * .8f);
        for (float v : { 57.7f, 60.4f, 63.1f })
            w.s.box(w.h.form(u, 58).of(K::Wood), u - .16f, u + .16f, 0, h - .05f, v - .2f, v + .2f, r ? kRust * 1.5f : kSkyBlue * .7f);
        w.s.solid(u - .17f, u + .17f, 0, h, 57.4f, 63.4f, Surface::Wood);
        for (int i = 0; i < 5; ++i)
            if (!r && i != 2)
                w.person(w.free(u, 58.0f + 1.15f * (float)i, kToRight), 0, 0, Act::Sit,
                    i % 2 ? "waits for the next game with a list" : "tells them what they should have done", true);
    }
    sit(w, w.free(9.4f, 60.3f, kToRight), 0, 0, "Next game after this one, they say");
    serve(w, w.free(14.4f, 52.0f, kToLeft), 0, 0, NyUse::Work, kGuide, "Show the visitors the real court");
    for (float v : { 42.0f, 71.6f }) lampPost(w, w.free(10.2f, v, kToRight));
}
}

void alley(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Alley, 34.0f, 60.0f);
    w.ground(K::Pavement, .05f, 8.65f, .2f, 17.0f, Vec3(.27f, .26f, .25f), .033f);
    w.ground(K::Pavement, .05f, 30.2f, 17.0f, 41.2f, Vec3(.29f, .28f, .26f), .033f);
    w.ground(K::Pavement, .05f, 11.0f, 41.2f, 73.0f, Vec3(.29f, .28f, .26f), .033f);
    w.ground(K::Pavement, 11.0f, 30.2f, 72.0f, 73.0f, Vec3(.29f, .28f, .26f), .033f);
    w.ground(K::Pavement, 28.7f, 30.2f, 41.2f, 72.0f, Vec3(.29f, .28f, .26f), .033f);
    w.ground(K::Pavement, .05f, 7.95f, 73.0f, 89.8f, Vec3(.27f, .26f, .25f), .033f);
    NyPart& q = w.h.form(4, 40);
    for (int i = 0; i < 30; ++i)
        flat(w.h, w.h.form(4, 1.5f + 2.98f * (float)i).of(K::Stone), 4.05f, 4.55f, .5f + 2.98f * (float)i, 3.36f + 2.98f * (float)i, .038f, true,
            kConcrete * w.g.in(.6f, .8f));    // the gutter
    for (float v : { 14.0f, 38.0f, 66.0f }) {
        flat(w.h, q.of(K::Ironwork), 4.0f, 4.6f, v, v + .6f, .043f, true, kIron);
        for (int k = 0; k < 5; ++k)
            flat(w.h, q.of(K::Moulded), 4.06f, 4.54f, v + .07f + .11f * (float)k, v + .11f + .11f * (float)k, .047f, true, kBlack);
    }
    const Face T = facingTo(w.h.at(0, 0, 0), w.s.plan.r);    // the backs of the tenements: x is v
    // Iron stairs all the way up to the roofs.
    fireStairs(w, T, 47.1f, 51.7f, { 3.5f, 7.0f, 10.6f, 14.2f }, Vec3(.20f, .055f, .04f));
    roofs(w);
    // Windows by the stairs with something on every sill, doors, pipes, meters.
    static const Vec3 leaf[5] = { { .10f, .20f, .13f }, { .36f, .10f, .07f }, { .12f, .20f, .32f }, { .40f, .32f, .14f }, { .20f, .20f, .20f } };
    int n = 0;
    for (float v : { 5.4f, 14.6f, 26.0f, 35.6f, 43.4f, 56.2f, 68.6f, 80.2f }) {
        doorOn(w, T, v, .03f, leaf[n % 5]);
        bulkhead(w, T, v + .9f, 2.4f, 30, n % 3 ? kWarm : kDay);
        NyPart& p = w.h.forms.at(T.at(v, 0, 0));
        rod(p.of(K::Brushed), T.at(v - 1.5f, .1f, .09f), T.at(v - 1.5f, 13.6f, .09f), .05f, .05f, kSteel * .55f, 7);
        for (int k = 0; k < 3; ++k) {
            crate(p.of(K::Brushed), T, v + 1.25f + .36f * (float)k, v + 1.53f + .36f * (float)k, 1.0f, 1.42f, .02f, .16f, kSteel * .7f, 0);
            rod(p.of(K::Plaster), T.at(v + 1.39f + .36f * (float)k, 1.27f, .16f), T.at(v + 1.39f + .36f * (float)k, 1.27f, .165f), .085f, .085f,
                kPaper, 11);
            beam(p.of(K::Brushed), T.at(v + 1.39f + .36f * (float)k, 0, .07f), T.at(v + 1.39f + .36f * (float)k, 1.0f, .07f), .015f, kSteel * .6f);
        }
        if (n % 2 == 0) dustbins(w, shifted(T, v - 3.0f, .42f), 3);
        ++n;
    }
    for (int i = 0; i < 26; ++i) {    // sills: geraniums, milk, a cat, a radio
        const float v = 24.0f + 3.1f * (float)(i % 13) + .7f, y = i < 13 ? 4.5f : 8.1f;
        if (v > 44.6f && v < 53.9f) continue;
        NyPart& p = w.h.things.at(T.at(v, 0, 0));
        crate(p.of(K::Stone), T, v - .55f, v + .55f, y - .09f, y, .02f, .24f, kLimeDark, 0);
        for (float x : { -.50f, .45f }) crate(p.of(K::SignBoard), T, v + x, v + x + .05f, y, y + 1.55f, .015f, .06f, kWhitewash, 0);
        for (float h : { 0.0f, .75f, 1.50f }) crate(p.of(K::SignBoard), T, v - .45f, v + .45f, y + h, y + h + .05f, .015f, .055f, kWhitewash, 0);
        panel(i % 4 == 1 ? p.glow : p.of(K::Metal), T, v - .45f, v + .45f, y + .05f, y + 1.50f, .010f,
            i % 4 == 1 ? Vec3(.8f, .56f, .26f) : kSlate * 1.5f);
        if (i % 3 == 0) {
            crate(p.of(K::Wood), T, v - .42f, v + .42f, y + .002f, y + .16f, .08f, .22f, kRust * 1.4f, 0);
            for (int k = 0; k < 7; ++k) {
                leafAt(p.of(K::Grass), T.at(v - .36f + .12f * (float)k, y + .20f, .16f), normalize(kUp + T.n), .09f, (float)k, kLeaf * .8f);
                ball(p.of(K::Plaster), T.at(v - .36f + .12f * (float)k, y + .27f, .17f), Vec3(.04f, .04f, .04f),
                    k % 2 ? kRed : Vec3(.72f, .34f, .44f), 3, 5);
            }
        }
        if (i % 3 == 1)
            for (float x : { -.2f, -.06f })
                lathe(p.of(K::Plaster), T.at(v + x, y, .15f), { { .045f, 0 }, { .045f, .15f }, { .022f, .22f }, { .022f, .25f }, { 0, .25f } }, kFoam,
                    8);
        if (i % 7 == 2) cat(w, T.at(v, y, .21f), i % 2 ? kSlate : kRust * 1.7f, true);
    }
    // The lines: tenement to pole, pole to house, over the heads of everybody.
    for (int i = 0; i < 6; ++i) {
        const float v = 25.0f + 3.6f * (float)i;
        const float y = 3.4f + 1.3f * (float)(i % 3);
        washing(w, { .05f, y, v }, { 9.9f, y - .2f, v }, 7);
    }
    for (int i = 0; i < 4; ++i)
        washing(w, { .05f, 4.6f + 1.6f * (float)(i % 2), 6.6f + 2.6f * (float)i }, { 8.7f, 4.6f + 1.6f * (float)(i % 2), 6.6f + 2.6f * (float)i }, 6);
    for (int i = 0; i < 6; ++i) washPole(w, 10.0f, 25.0f + 3.6f * (float)i, 6.6f);
    for (int i = 0; i < 3; ++i)
        w.moves(
            Mv::Cloth, { w.h.at(1.2f, 3.2f + 1.2f * (float)i, 26.8f + 3.6f * (float)i), w.s.plan.r, w.s.plan.in, 8.0f }, .25f, 6, 7.0f + (float)i);
    // Down here: dominoes, a hydrant somebody opened, a wall for a ball, a car seat for a throne.
    mural(w, T, 57.9f, 66.6f, 3.6f, 1);
    look(w, T, 62.2f, 2.8f, "Four neighbours, painted from memory");
    mural(w, facingTo(w.h.at(16.0f, 0, 17.0f), w.s.plan.in), -6.4f, 5.8f, 4.6f, 0);
    look(w, facingTo(w.h.at(16.0f, 0, 17.0f), w.s.plan.in), 0, 4.0f, "The sun going down behind the bridge");
    tableFor(w, 6.6f, 0, 33.4f, .46f, kLime, 0, 0, Seat::Slat, kPine);
    {
        NyPart& t = w.h.thing(6.6f, 33.4f);
        for (int i = 0; i < 9; ++i) {
            const float a = -.32f + .08f * (float)i;
            crate(t.of(K::Plaster), w.free(6.6f, 33.4f, i % 3 == 1 ? kToRight : kToFront, .766f), i % 3 == 1 ? .05f : a, i % 3 == 1 ? .09f : a + .07f,
                0, .012f, i % 3 == 1 ? a : -.02f, i % 3 == 1 ? a + .07f : .02f, kFoam, 0);
        }
    }
    for (int i = 0; i < 4; ++i) {
        const float a = .5f * PI * (float)i;
        const Face c = w.free(6.6f + .92f * std::sin(a), 33.4f + .92f * std::cos(a), a);
        const Face in = facingTo(c.o, normalize(w.h.at(6.6f, 0, 33.4f) - c.o));
        if (i % 2) crates(w, shifted(in, 0, .25f), 1, kSkyBlue * .7f, 820u + (uint32_t)i);
        else chair(w.thing(in), in, Seat::Slat, i ? kMint : kMustard);
        static const char* const who[4] = { "slams the double six", "counts what is out", nullptr, "suspects the partner" };
        if (who[i]) w.person(in, 0, 0, Act::Sit, who[i], true);
        else sit(w, in, 0, 0, "Dominoes: fourth chair is yours");
    }
    {
        const Vec3 o = w.h.at(24.6f, 0, 26.0f);
        lathe(w.h.things.at(o).of(K::Metal), o,
            { { .17f, 0 }, { .17f, .06f }, { .12f, .08f }, { .12f, .52f }, { .16f, .55f }, { .14f, .68f }, { .05f, .78f }, { 0, .80f } }, kRed, 11);
        for (float s : { -1.0f, 1.0f })
            rod(w.h.things.at(o).of(K::Brushed), o + kUp * .42f + w.s.plan.r * (.10f * s), o + kUp * .42f + w.s.plan.r * (.20f * s), .06f, .06f, kSteel,
                8);
        w.s.solid(24.43f, 24.77f, 0, .8f, 25.83f, 26.17f, Surface::Metal);
        w.moves(Mv::Sprinkler, w.free(24.6f, 26.0f, kToLeft, .5f), 3.6f, 1);
    }
    flat(w.h, w.h.form(22, 27).of(K::Plaster), 18.4f, 24.0f, 23.6f, 28.8f, .042f, true, Vec3(.10f, .12f, .13f));
    for (int i = 0; i < 5; ++i)
        w.person(w.free(19.6f + 1.1f * (float)i, 25.0f + 1.5f * (float)(i % 2), (float)i * 1.3f), 0, 0, Act::Dance,
            i % 2 ? "shrieks under the hydrant" : "keeps one shoe dry", true);
    {
        const Face s = w.free(14.0f, 36.0f, kToFront);
        sofa(w, s, 1.9f, Vec3(.20f, .30f, .24f));
        w.person(s, -.4f, 0, Act::Sit, "is asleep under a newspaper", true);
        sit(w, s, .45f, 0, "A sofa between two addresses");
    }
    {
        const Face f = w.free(27.4f, 36.4f, kToLeft);
        squareTable(w, f, 2.0f, .8f, kPine, 0);
        for (int i = 0; i < 6; ++i) {
            const Vec3 c = f.at(-.8f + .32f * (float)i, .752f, -.05f);
            if (i % 2)
                lathe(w.thing(f).of(K::Stone), c, { { .05f, 0 }, { .07f, .12f }, { .03f, .18f }, { .04f, .22f }, { 0, .20f } },
                    i == 1 ? kSkyBlue : kMustard, 9);
            else
                crate(w.thing(f).of(K::Plaster), { c, f.r, f.n, 0 }, -.11f, .11f, 0, .20f + .03f * (float)i, -.08f, .08f,
                    i ? kRed * .8f : kTeal * 2.5f, 0);
        }
        w.person(f, 0, -.9f, Act::Work, "sells what the last tenant left", true);
        serve(w, f, .3f, .9f, NyUse::Shop, 16, "A table of other people's things");
    }
    for (int i = 0; i < 3; ++i) bikeAt(w, w.free(29.6f, 19.6f + .9f * (float)i, kToLeft), leaf[i + 1] * 1.6f);
    crates(w, w.free(7.8f, 20.6f, kToLeft), 3, kPine, 830);
    crates(w, w.free(7.8f, 21.4f, kToLeft), 2, kSkyBlue * .7f, 831);
    hoopPost(w, shifted(T, 21.0f, .02f), false);
    w.person(w.free(3.4f, 21.0f, kToLeft), 0, 0, Act::Dance, "practises for the big court, alone", true);
    ballCourt(w);
    fence(w, 30.3f, 41.4f, 30.3f, 72.9f, 1.9f, Fence::Boards, kOldWood * 1.4f, 14.0f, 15.4f);
    w.label("Ropewalk alley", 4, 30);
    w.label("The cage", 20, 56);
}

// ====================== the garden where two houses burnt ====================
void emptyLot(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Empty);
    const float W = plan.w;
    w.ground(K::Grass, .02f, W - .02f, .25f, 16.95f, kLeaf * .9f, .03f);
    fence(w, .05f, .25f, W - .05f, .25f, 1.5f, Fence::Iron, kIron, 5.5f, 7.9f);
    // The gate: brass bedsteads welded in a bow, and a name in kitchen spoons.
    const Face F = w.s.plan.wall(0, 0, W, .25f, 1);
    Mesh& m = w.h.form(6.7f, .3f).of(K::Metal);
    for (float s : { -1.0f, 1.0f }) {
        beam(m, F.at(6.7f + 1.35f * s, 0, 0), F.at(6.7f + 1.35f * s, 2.5f, 0), .035f, kBrass);
        ball(m, F.at(6.7f + 1.35f * s, 2.58f, 0), Vec3(.075f, .075f, .075f), kBrass, 6, 9);
        w.s.solid(6.7f + 1.35f * s - .05f, 6.7f + 1.35f * s + .05f, 0, 2.5f, .20f, .30f, Surface::Metal);
    }
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 12; ++i) {
            const float a = PI * (float)i / 12.0f, b = PI * (float)(i + 1) / 12.0f;
            beam(m, F.at(6.7f - 1.35f * std::cos(a), 2.45f + (.35f + .55f * (float)k) * std::sin(a), 0),
                F.at(6.7f - 1.35f * std::cos(b), 2.45f + (.35f + .55f * (float)k) * std::sin(b), 0), .022f, kBrass);
            if (k && i % 2)
                beam(m, F.at(6.7f - 1.35f * std::cos(a), 2.45f + .35f * std::sin(a), 0),
                    F.at(6.7f - 1.35f * std::cos(a), 2.45f + .90f * std::sin(a), 0), .012f, kBrass * .8f);
        }
    named(m, F, 6.7f, 2.92f, .20f, 2.1f, "THE BURNT LOTS", .03f, kCream);
    // A path of broken plates set in cement, wandering through to the commons behind.
    for (int i = 0; i < 260; ++i) {
        const float v = .5f + 16.3f * w.g.f(), c = 6.7f + 1.3f * std::sin(.42f * v), u = c + w.g.in(-.62f, .62f), r = w.g.in(.05f, .11f),
                    a = w.g.in(0, TWO_PI);
        static const Vec3 glaze[6] = { { .70f, .70f, .66f }, { .10f, .22f, .48f }, { .60f, .14f, .10f }, { .62f, .48f, .12f }, { .14f, .40f, .34f },
            { .56f, .62f, .66f } };
        const Vec3 o = w.h.at(u, .050f + .0032f * (float)(i % 9), v);
        facing(w.h.things.at(o).of(K::Stone), kUp, o + Vec3(std::sin(a), 0, std::cos(a)) * r,
            o + Vec3(std::sin(a + 1.4f), 0, std::cos(a + 1.4f)) * (r * .9f), o + Vec3(std::sin(a + 3.0f), 0, std::cos(a + 3.0f)) * r,
            o + Vec3(std::sin(a + 4.6f), 0, std::cos(a + 4.6f)) * (r * .8f), glaze[i % 6]);
    }
    for (int i = 0; i < 16; ++i) {
        const float v = .4f + 1.03f * (float)i, a = 6.7f + 1.3f * std::sin(.42f * v), b = 6.7f + 1.3f * std::sin(.42f * (v + 1.03f));
        facing(w.h.form(6.7f, 8).of(K::Pavement), kUp, w.h.at(a - .75f, .040f, v), w.h.at(a + .75f, .040f, v), w.h.at(b + .75f, .040f, v + 1.03f),
            w.h.at(b - .75f, .040f, v + 1.03f), kConcrete);
    }
    // The party walls still have the ghosts of rooms on them: paper, a flue, a stair going nowhere.
    for (int s = 0; s < 2; ++s) {
        const Face P = facingTo(w.h.at(s ? W - .02f : .02f, 0, 10.85f), w.s.plan.r * (s ? -1.0f : 1.0f));
        NyPart& q = w.h.forms.at(P.o);
        static const Vec3 paper[6] = { { .56f, .36f, .34f }, { .34f, .48f, .44f }, { .60f, .52f, .30f }, { .36f, .42f, .56f }, { .62f, .56f, .46f },
            { .46f, .32f, .44f } };
        for (int fl = 0; fl < 3; ++fl)
            for (int r = 0; r < 2; ++r) {
                const float x0 = -5.6f + 5.8f * (float)r, y0 = .7f + 3.05f * (float)fl;
                const Vec3 c = paper[(fl * 2 + r + s * 3) % 6];
                panel(q.of(K::Plaster), P, x0, x0 + 5.4f, y0, y0 + 2.75f, .012f, c);
                for (int k = 0; k < 13; ++k)
                    panel(q.of(K::Plaster), P, x0 + .2f + .41f * (float)k, x0 + .27f + .41f * (float)k, y0 + .1f, y0 + 2.70f, .016f, c * 1.18f);
                for (int k = 0; k < 4; ++k) {
                    const float a = x0 + w.g.in(.2f, 4.2f), h = y0 + w.g.in(.3f, 1.6f);
                    panel(q.of(K::Brick), P, a, a + w.g.in(.4f, 1.0f), h, h + w.g.in(.3f, .9f), .020f + .004f * (float)k, kBrick);
                }
                crate(q.of(K::Planks), P, x0, x0 + 5.4f, y0 + 2.76f, y0 + 2.94f, .005f, .10f, kOldWood, 0);
            }
        crate(q.of(K::Brick), P, -.35f, .55f, 0, 10.6f, .04f, .34f, kBrickDark, kNoFoot);
        solidOn(w.s, P, -.35f, .55f, 0, 10.6f, 0, .34f);
        if (s)
            for (int i = 0; i < 9; ++i)
                crate(q.of(K::Wood), P, 2.0f + .30f * (float)i, 2.32f + .30f * (float)i, 3.75f + .19f * (float)i, 3.94f + .19f * (float)i, .034f,
                    .16f, kOldWood * 1.3f, 0);
        vines(w, shifted(P, 0, .06f), -5.6f, -1.2f, 0, 7.5f, kHedge, s ? Vec3(.52f, .20f, .56f) : Vec3(), 190);
        bill(w, shifted(P, 1.2f, .03f), 0, 1.0f, .55f, .8f, 840u + (uint32_t)s);
        look(w, P, 1.3f, 1.2f, s ? "A stair to a floor that is air" : "Four kitchens, one above the other");
    }
    // Baths, beds, a bottle tree, a piano that is a planter.
    for (int i = 0; i < 3; ++i) {
        const Face f = w.free(2.0f, 3.4f + 2.5f * (float)i, kToRight);
        lathe(w.thing(f).of(K::Metal), f.at(0, .12f, 0), { { .28f, 0 }, { .46f, .22f }, { .52f, .46f }, { .56f, .48f }, { .50f, .44f }, { 0, .40f } },
            i == 1 ? kMint : kTileWhite, 13);
        for (float a : { .8f, 2.4f, 3.9f, 5.5f })
            ball(w.thing(f).of(K::Bronze), f.o + Vec3(.26f * std::sin(a), .07f, .26f * std::cos(a)), Vec3(.05f, .07f, .05f), kBrass, 4, 6);
        solidOn(w.s, f, -.5f, .5f, 0, .6f, -.5f, .5f, Surface::Metal);
        for (int k = 0; k < 16; ++k) {
            const float a = 2.4f * (float)k, r = .10f * std::sqrt((float)k);
            const Vec3 o = f.o + Vec3(r * std::sin(a), .56f, r * std::cos(a));
            leafAt(w.thing(f).of(K::Grass), o + kUp * .06f, normalize(Vec3(std::sin(a), 1.4f, std::cos(a))), .12f, a, kLeaf * w.g.in(.7f, 1.05f));
            if (k % 2)
                ball(w.thing(f).of(K::Plaster), o + kUp * w.g.in(.16f, .30f), Vec3(.05f, .045f, .05f),
                    i == 1 ? kMustard
                    : i    ? Vec3(.52f, .30f, .62f)
                           : kRed,
                    3, 6);
        }
    }
    look(w, w.free(2.0f, 5.9f, kToRight), 0, 1.1f, "Three baths, all taken by petunias");
    bedOf(w, 9.6f, 12.4f, 2.0f, 4.0f, .30f, Crop::Tomatoes);
    bedOf(w, 9.6f, 12.4f, 5.2f, 7.2f, .30f, Crop::Herbs);
    bedOf(w, 9.0f, 12.4f, 13.4f, 15.6f, .30f, Crop::Sunflowers);
    const Face B = w.free(10.9f, 10.2f, kToLeft);
    piano(w, B, false);
    for (int i = 0; i < 26; ++i) {
        const Vec3 o = B.at(w.g.in(-.66f, .66f), 1.33f, w.g.in(.34f, .56f));
        leafAt(w.thing(B).of(K::Grass), o + kUp * .08f, normalize(Vec3(w.g.in(-1, 1), 1, w.g.in(-1, 1))), .13f, (float)i, kLeaf * w.g.in(.6f, 1.0f));
        if (i % 3 == 0) ball(w.thing(B).of(K::Plaster), o + kUp * .17f, Vec3(.05f, .045f, .05f), kCream, 3, 6);
    }
    w.person(B, 0, -.75f, Act::Look, "tries the keys that still answer");
    {
        const Vec3 o = w.h.at(3.3f, 0, 11.4f);
        Mesh& t = w.h.things.at(o).of(K::Wood);
        rod(t, o, o + kUp * 2.3f, .06f, .04f, kOldWood, 7);
        static const Vec3 glassy[4] = { { .04f, .12f, .40f }, { .05f, .26f, .10f }, { .34f, .14f, .03f }, { .30f, .44f, .46f } };
        for (int i = 0; i < 17; ++i) {
            const float a = 2.4f * (float)i, h = .8f + .10f * (float)i, r = .75f - .028f * (float)i;
            const Vec3 d = normalize(Vec3(std::sin(a), .55f, std::cos(a))), p = o + kUp * h;
            beam(t, p, p + d * r, .013f, kOldWood);
            rod(w.h.things.at(o).of(K::Metal), p + d * (r - .16f), p + d * (r + .04f), .042f, .042f, glassy[i % 4], 8);
            rod(w.h.things.at(o).of(K::Metal), p + d * (r - .24f), p + d * (r - .16f), .016f, .038f, glassy[i % 4], 8);
        }
        w.s.solid(3.2f, 3.4f, 0, 2.3f, 11.3f, 11.5f, Surface::Wood);
        look(w, facingTo(o, w.s.plan.r), 0, 1.2f, "A tree of bottles, for catching spirits");
    }
    bench(w, w.free(3.0f, 14.8f, kToFront), -1.0f, 1.0f, kSkyBlue, true);
    w.person(w.free(3.0f, 14.8f, kToFront), -.4f, .22f, Act::Sit, "lived on the third floor, points at it", true);
    sit(w, w.free(3.0f, 14.8f, kToFront), .5f, .22f, "The bench where the parlour was");
    w.person(w.free(9.0f, 6.2f, kToLeft), 0, 0, Act::Work, "waters with a coffee pot", true);
    w.person(w.free(4.2f, 2.0f, kToFront), 0, 0, Act::Stand, "gives cuttings to anybody who stops", true);
    stringLights(w, { .3f, 3.4f, 5.0f }, { W - .3f, 3.4f, 7.0f }, .6f, 18);
    stringLights(w, { .3f, 3.4f, 13.0f }, { W - .3f, 3.4f, 11.0f }, .6f, 18, Vec3(.9f, .6f, 1.0f));
    w.s.out.lamps.push_back({ w.h.at(6.7f, 2.7f, 6.5f), kWarm, 60, 9, 76, 30 });
    w.s.out.lamps.push_back({ w.h.at(6.7f, 2.7f, 12.5f), kWarm, 60, 9, 76, 30 });
    w.label("The burnt lots", .5f * W, 8);
}
}}    // namespace pm::kingsin
