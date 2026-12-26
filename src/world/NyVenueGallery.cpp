// NyVenueGallery.cpp - Room Tone: a white room with few things in it on the ground floor, and
// over it the loft where they are made: paint on everything, a stove, a wheel, a bed on boxes.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kLoft = 5.35f, kLoftY = 9.7f, kEnd = 24.0f, kRoomY = 4.95f;
const Vec3 kWhite(.70f, .70f, .68f), kRust(.36f, .15f, .07f), kUltramarine(.05f, .09f, .50f), kOchre(.60f, .40f, .10f), kPlywood(.58f, .44f, .27f);
const Vec3 kTurner(2.6f, kFoot + 1.0f, 15.6f), kPot(6.4f, kLoft + .74f, 17.6f), kRecord(1.15f, kLoft + .80f, 13.0f), kMobile(4.05f, kRoomY, 8.6f);

void plinth(VenueHouse& w, const Face& f, float half, float high) {
    crate(w.thing(f).of(K::Moulded), f, -half, half, 0, high, -half, half, kWhite, kNoFoot);
    solidOn(w.s, f, -half, half, 0, high, -half, half, Surface::Wood);
}
// A canvas with its stretcher, of any size, of one of five hands.
void canvas(VenueHouse& w, const Face& f, float cx, float y, float wide, float high, int hand, uint32_t seed, float d = 0) {
    NyPart& q = w.h.things.at(f.at(cx, 0, 0));
    Mesh& c = q.of(K::Plaster);
    Dice g(seed);
    const float x0 = cx - .5f * wide, x1 = cx + .5f * wide, y1 = y + high, z = d + .045f;
    static const Vec3 ink[7] = { { .60f, .08f, .05f }, { .05f, .09f, .50f }, { .70f, .52f, .07f }, { .06f, .06f, .07f },
                                 { .10f, .36f, .26f }, { .68f, .36f, .40f }, { .62f, .60f, .54f } };
    crate(c, f, x0, x1, y, y1, d, z, hand == 3 ? ink[3] : kPaper * 1.02f, 0);
    if (hand == 0) for (int i = 0; i < 3; ++i) {                   // three bars of colour breathing over a ground
        const float a = lerpf(y, y1, .06f + .32f * (float)i), b = lerpf(y, y1, .33f + .32f * (float)i);
        const Vec3 k = ink[g.n(6)];
        panel(c, f, x0 + .07f * wide, x1 - .07f * wide, a, b, z + .004f, k * .7f);
        panel(c, f, x0 + .10f * wide, x1 - .10f * wide, a + .02f * high, b - .02f * high, z + .008f, k * 1.1f);
    } else if (hand == 1) for (int i = 0; i < 46; ++i) {           // thrown: long drips and full stops
        const Vec3 p = f.at(g.in(x0 + .1f, x1 - .1f), g.in(y + .1f, y1 - .1f), z + .004f + .0004f * (float)i);
        const float a = g.in(0, PI), l = g.in(.05f, .28f) * std::min(1.0f, high);
        const Vec3 t = f.r * (std::cos(a) * l) + kUp * (std::sin(a) * l), s = (kUp * std::cos(a) - f.r * std::sin(a)) * g.in(.004f, .016f);
        auto in = [&](Vec3 v) {
            const float x = clampf(dot(v - f.o, f.r), x0 + .01f, x1 - .01f), h = clampf(v.y - f.o.y, y + .01f, y1 - .01f);
            return f.at(x, h, dot(v - f.o, f.n));
        };
        const Vec3 e[4] = { in(p - t - s), in(p + t - s * .3f), in(p + t + s * .3f), in(p - t + s) };
        if (length(cross(e[1] - e[0], e[3] - e[0])) > 2e-4f && length(cross(e[2] - e[0], e[3] - e[0])) > 1e-4f)
            facing(c, f.n, e[0], e[1], e[2], e[3], ink[g.n(6)]);
    } else if (hand == 2) {                                        // hard edges
        for (int i = 0; i < 6; ++i)
            panel(c, f, lerpf(x0, x1, (float)i / 6), lerpf(x0, x1, (float)(i + 1) / 6), y, y1, z + .003f,
                  ink[(i * 3 + (int)seed) % 7] * (i & 1 ? .6f : 1.0f));
        panel(c, f, x0, x1, lerpf(y, y1, .44f), lerpf(y, y1, .52f), z + .007f, ink[3]);
    } else if (hand == 3) for (int r = 0; r < 5; ++r) {            // rings on black
        const float k = .44f * std::min(wide, high) * (1 - .19f * (float)r);
        rod(c, f.at(cx, .5f * (y + y1), z + .007f * (float)r), f.at(cx, .5f * (y + y1), z + .007f * (float)(r + 1)), k, k, ink[(r + (int)seed) % 7],
            22);
    } else {                                                       // somebody sitting by a window
        panel(c, f, x0 + .03f, x1 - .03f, y + .03f, y1 - .03f, z + .004f, ink[4] * .6f);
        panel(c, f, lerpf(x0, x1, .60f), lerpf(x0, x1, .90f), lerpf(y, y1, .45f), lerpf(y, y1, .90f), z + .008f, ink[6]);
        const Vec3 b = f.at(lerpf(x0, x1, .36f), lerpf(y, y1, .30f), z + .013f);
        blob(c, b, f.r * (.20f * wide), kUp * (.26f * high), f.n * .004f, ink[0], 5, 12);
        blob(c, b + kUp * (.36f * high) + f.n * .003f, f.r * (.085f * wide), kUp * (.105f * high), f.n * .004f, kSkinTone, 5, 12);
        blob(c, b + kUp * (.43f * high) + f.n * .005f, f.r * (.095f * wide), kUp * (.055f * high), f.n * .004f, ink[3], 4, 12);
    }
}
void label(VenueHouse& w, const Face& f, float x) {
    panel(w.h.things.at(f.at(x, 0, 0)).of(K::Paper), f, x - .06f, x + .06f, 1.35f, 1.43f, .02f, kPaper * 1.04f);
    for (int i = 0; i < 3; ++i)
        panel(w.h.things.at(f.at(x, 0, 0)).of(K::Plaster), f, x - .045f, x + .03f, 1.365f + .02f * (float)i, 1.372f + .02f * (float)i, .024f, kSlate);
}
void trackLight(VenueHouse& w, float u, float y, float v0, float v1, int n, float side) {
    Mesh& m = w.h.form(u, .5f * (v0 + v1)).of(K::Metal);
    beam(m, w.h.at(u, y - .05f, v0), w.h.at(u, y - .05f, v1), .02f, kWhite);
    for (int i = 0; i < n; ++i) {
        const Vec3 a = w.h.at(u, y - .16f, lerpf(v0, v1, ((float)i + .5f) / (float)n)), d = normalize(w.s.plan.r * side - kUp * 1.1f);
        rod(m, a, a + d * .18f, .045f, .06f, kWhite, 8);
        rod(w.h.form(u, .5f * (v0 + v1)).glow, a + d * .181f, a + d * .186f, .05f, .05f, kWarm, 8);
        beam(m, a, a + kUp * .1f, .01f, kWhite);
    }
}
void easel(VenueHouse& w, const Face& f, float wide, float high, int hand, uint32_t seed) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Wood);
    for (float x : { -.32f, .32f }) beam(m, f.at(x, 0, .1f), f.at(.4f * x, 1.95f, -.12f), .02f, kPlywood);
    beam(m, f.at(0, 0, -.6f), f.at(0, 1.9f, -.13f), .02f, kPlywood);
    beam(m, f.at(-.42f, .72f, .05f), f.at(.42f, .72f, .05f), .025f, kPlywood);
    canvas(w, f, 0, .75f, wide, high, hand, seed, .03f);
    solidOn(w.s, f, -.5f * wide, .5f * wide, 0, .75f + high, -.3f, .1f);
}
void pots(Mesh& m, const Vec3& o, const Vec3& r, int n, Dice& g) {       // tins and jars of brushes in a row
    for (int i = 0; i < n; ++i) {
        const Vec3 c = o + r * (.13f * (float)i) + Vec3(0, 0, g.in(-.03f, .03f));
        const float h = g.in(.09f, .16f);
        lathe(m, c, { { .045f, 0 }, { .045f, h }, { .040f, h }, { 0, .6f * h } }, i % 3 ? kPaper : g.chance(.5f) ? kUltramarine : kRust * 1.6f, 8);
        if (i % 2)
            for (int k = 0; k < 4; ++k)
                beam(m, c + kUp * (.05f), c + kUp * (h + .15f) + Vec3(g.in(-.05f, .05f), 0, g.in(-.05f, .05f)), .005f, k & 1 ? kOak : kRed);
    }
}
void whiteRoom(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2);
    struct Hung { bool left; float v, wide, high; int hand; };
    static const Hung hung[9] = { { true, 5.4f, 2.4f, 1.9f, 0 },   { true, 9.3f, 3.4f, 2.1f, 1 },   { true, 13.4f, 1.4f, 1.8f, 4 },
                                  { true, 17.2f, 2.6f, 2.0f, 2 },  { true, 21.2f, 1.8f, 1.8f, 3 },  { false, 7.6f, 1.6f, 2.0f, 3 },
                                  { false, 11.4f, 2.8f, 2.1f, 2 }, { false, 15.6f, 1.8f, 1.8f, 0 }, { false, 20.2f, 3.6f, 2.3f, 1 } };
    for (int i = 0; i < 9; ++i) {
        const Hung& h = hung[i];
        const Face& f = h.left ? l : r;
        const float x = w.x(room, h.left ? 3 : 1, h.v);
        canvas(w, f, x, 1.05f, h.wide, h.high, h.hand, 900u + (uint32_t)i * 7, .02f);
        label(w, f, x + .5f * h.wide + .25f);
        w.person(f, x + (i & 1 ? .4f : -.3f), 1.5f + .3f * (float)(i % 3), Act::Look,
                 i % 3 == 0   ? "head on one side"
                 : i % 3 == 1 ? "looking for the price"
                              : "pretending to understand",
                 true);
        if (i % 2 == 0) w.h.lamp(f.at(x, 3.9f, 1.8f), 62, 7, kDay);
    }
    trackLight(w, 2.7f, kRoomY, 3.0f, 23.0f, 12, -1);
    trackLight(w, 5.4f, kRoomY, 3.0f, 23.0f, 12, 1);
    look(w, l, w.x(room, 3, 9.3f), 1.9f, "Untitled, number eleven of eleven");
    {   // rusted plates leaning on each other
        const Face f = w.stand(5.2f, kFoot, 17.6f, kToFront);
        Mesh& m = w.thing(f).of(K::Metal);
        for (int i = 0; i < 4; ++i) {
            const float a = 1.571f * (float)i;
            const Vec3 d = f.r * std::cos(a) + f.n * std::sin(a), s = f.r * -std::sin(a) + f.n * std::cos(a);
            block(m, f.at(0, .72f, 0) + d * .42f, s * .62f, normalize(kUp - d * .22f) * .72f, normalize(d + kUp * .22f) * .025f,
                  kRust * (1 + .15f * (float)i));
        }
        solidOn(w.s, f, -.62f, .62f, 0, 1.4f, -.62f, .62f, Surface::Metal);
        look(w, f, 0, 1.4f, "Four Friends, steel. Please do not lean");
    }
    {   // a head in stone, an egg, a stack of televisions
        const Face a = w.stand(5.4f, kFoot, 12.9f, kToLeft), c = w.stand(2.6f, kFoot, 20.0f, kToRight);
        plinth(w, a, .26f, 1.0f);
        Mesh& m = w.thing(a).of(K::Stone);
        const size_t from = m.verts.size();
        rod(m, a.at(0, 1.0f, 0), a.at(0, 1.22f, 0), .10f, .085f, kLime, 12);
        blob(m, a.at(0, 1.42f, 0), a.r * .13f, kUp * .19f, a.n * .16f, kLime, 9, 13);
        blob(m, a.at(0, 1.42f, .15f), a.r * .022f, kUp * .07f, a.n * .04f, kLime, 5, 7);
        smooth(m, from, .3f);
        plinth(w, c, .30f, .5f);
        NyPart& q = w.thing(c);
        for (int i = 0; i < 3; ++i) {
            const Face t = shifted(c, i == 1 ? .04f : -.03f, 0, .5f + .44f * (float)i);
            crate(q.of(K::Enamel), t, -.27f, .27f, 0, .42f, -.24f, .22f, kBlack * (2 + (float)i), 0);
            panel(q.glow, t, -.21f, .21f, .06f, .36f, .226f,
                  i == 0   ? Vec3(.10f, .20f, .55f)
                  : i == 1 ? Vec3(.55f, .55f, .5f)
                           : Vec3(.50f, .10f, .16f));
        }
        w.person(c, .2f, 1.3f, Act::Look, "waiting for something to happen on the screens", true);
        const Face t = w.stand(kTurner.x, kFoot, kTurner.z, kToRight);
        plinth(w, t, .32f, .95f);                                  // what stands on this one turns (moves)
        w.person(t, 0, 1.2f, Act::Look, "watching it turn", true);
    }
    neon(w.h.things.at(b.at(4, 0, 0)), b, w.x(room, 2, 4.9f), 3.0f, .42f, "YOU ARE HERE", .06f, kNeonPink, .11f);
    const Face be = w.stand(4.1f, kFoot, 14.2f, kToFront);
    crate(w.thing(be).of(K::Softwood), be, -.8f, .8f, .38f, .45f, -.22f, .22f, kPlywood, 0);
    for (float x : { -.7f, .7f }) crate(w.thing(be).of(K::Softwood), be, x - .04f, x + .04f, 0, .38f, -.2f, .2f, kPlywood, kNoFoot);
    solidOn(w.s, be, -.8f, .8f, 0, .45f, -.22f, .22f);
    sit(w, be, .2f, .55f, "A bench to be moved on");
    w.person(be, -.4f, 0, Act::Sit, "resting her feet");
    {   // the desk, the wine of the opening
        const Face d = w.stand(5.9f, kFoot, 3.2f, kToLeft);
        crate(w.thing(d).of(K::Moulded), d, -.9f, .9f, 0, 1.05f, -.6f, 0, kWhite, kNoFoot);
        solidOn(w.s, d, -.9f, .9f, 0, 1.05f, -.6f, 0);
        for (int i = 0; i < 4; ++i)
            crate(w.thing(d).of(K::Plaster), d, -.6f + .2f * (float)i, -.46f + .2f * (float)i, 1.05f, 1.07f + .01f * (float)i, -.35f, -.15f,
                  i & 1 ? kNeonPink * .6f : kPaper);
        w.person(d, .2f, -1.05f, Act::Work, "not looking up from his list");
        serve(w, d, 0, .75f, NyUse::Work, kPhoto, "Pictures of the opening for the papers");
        const Face t = w.stand(2.0f, kFoot, 2.6f, kToRight);
        crate(w.thing(t).of(K::Linen), t, -.7f, .7f, 0, .85f, -.35f, .3f, kLinen, kNoFoot);
        solidOn(w.s, t, -.7f, .7f, 0, .85f, -.35f, .3f);
        for (int i = 0; i < 12; ++i)
            glassAt(w.thing(t).of(K::Metal), t.at(-.58f + .105f * (float)i, .85f, i & 1 ? .15f : -.02f), .13f,
                    i % 3 ? Vec3(.40f, .05f, .08f) : Vec3(.60f, .52f, .24f));
        for (int i = 0; i < 4; ++i)
            bottleAt(w.thing(t).of(K::Metal), t.at(-.4f + .25f * (float)i, .85f, -.22f), .31f,
                     i & 1 ? Vec3(.05f, .16f, .07f) : Vec3(.16f, .20f, .08f));
        w.person(t, -.2f, .85f, Act::Stand, "on his third free glass", true);
        w.person(4.0f, kFoot, 4.6f, kToFront, Act::Stand, "talking about himself");
        w.person(3.4f, kFoot, 3.9f, kToBack, Act::Stand, "nodding");
    }
}
void loft(VenueHouse& w, int room) {
    const float y = kLoft;
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1);
    Dice g(99);
    {   // years of paint on the boards
        Mesh& c = w.h.things.at(w.h.at(4, 0, 8)).of(K::Plaster);
        static const Vec3 ink[6] = { { .60f, .08f, .05f }, { .05f, .09f, .50f }, { .70f, .52f, .07f },
                                     { .10f, .36f, .26f }, { .70f, .69f, .64f }, { .06f, .06f, .07f } };
        for (int i = 0; i < 90; ++i) {
            const float s = g.in(.01f, .075f), u = g.in(1.0f, 7.2f), v = 3.0f + g.in(0, 9.0f), a = g.in(0, 3), h = y + .008f + .0002f * (float)i;
            const float cu = std::cos(a) * s, sv = std::sin(a) * s, k = g.in(.4f, 1.0f);
            facing(c, kUp, w.h.at(u - cu, h, v - sv), w.h.at(u + sv * k, h, v - cu * k), w.h.at(u + cu, h, v + sv), w.h.at(u - sv * k, h, v + cu * k),
                   ink[g.n(6)]);
        }
    }
    easel(w, w.stand(3.4f, y, 4.6f, kToBack), 1.5f, 1.4f, 4, 41);
    easel(w, w.stand(5.9f, y, 3.2f, kToLeft), .9f, 1.1f, 0, 43);
    easel(w, w.stand(5.8f, y, 11.2f, kToFront), 1.2f, 1.2f, 1, 47);
    w.person(w.stand(3.4f, y, 5.7f, kToFront), .3f, 0, Act::Work, "painting out what he did yesterday");
    w.person(w.stand(5.8f, y, 10.1f, kToBack), -.2f, 0, Act::Work, "standing back to look");
    canvas(w, r, w.x(room, 1, 7.4f), .35f, 4.2f, 2.7f, 1, 77, .02f);                        // the big one, still wet
    look(w, r, w.x(room, 1, 7.4f), 1.6f, "It is not finished. It says so in chalk");
    {   // the model's corner: a couch on a box, a cloth behind it
        const Face f = w.stand(2.0f, y, 9.0f, kToFront);
        crate(w.thing(f).of(K::Softwood), f, -1.2f, 1.2f, 0, .2f, -.7f, 1.15f, kPlywood, kNoFoot);
        solidOn(w.s, f, -1.2f, 1.2f, 0, .2f, -.7f, 1.15f);
        sofa(w, shifted(f, 0, .0f, .2f), 1.8f, kOchre);
        curtain(w.thing(f).of(K::Velvet), shifted(f, 0, -.65f, .2f), -1.1f, 1.1f, 0, 2.2f, 0, .06f, .28f, kUltramarine * .9f, true);
        w.person(shifted(f, .2f, 0, .2f), 0, .1f, Act::Sit, "sitting very still");
    }
    {   // the table: tubes, jars, rags
        const Face f = w.stand(4.3f, y, 7.4f, kToFront);
        NyPart& q = w.thing(f);
        crate(q.of(K::Softwood), f, -.9f, .9f, .72f, .77f, -.4f, .4f, kPlywood, 0);
        for (float x : { -.82f, .82f }) for (float d : { -.33f, .33f }) beam(q.of(K::Softwood), f.at(x, 0, d), f.at(x, .72f, d), .03f, kPlywood * .8f);
        solidOn(w.s, f, -.9f, .9f, 0, .77f, -.4f, .4f);
        pots(q.of(K::Plaster), f.at(-.75f, .77f, -.22f), f.r, 9, g);
        for (int i = 0; i < 16; ++i) {
            const Vec3 c = f.at(g.in(-.8f, .8f), .785f, g.in(-.05f, .33f));
            const float a = g.in(0, PI);
            rod(q.of(K::Metal), c, c + (f.r * std::cos(a) + f.n * std::sin(a)) * .12f, .016f, .010f,
                i % 4 == 0   ? kRed
                : i % 4 == 1 ? kUltramarine
                : i % 4 == 2 ? kOchre
                             : kChrome,
                6);
        }
    }
    {   // the stove and its pipe out through the wall
        const Vec3 c = w.h.at(1.2f, y, 17.6f);
        NyPart& q = w.h.things.at(c);
        for (int i = 0; i < 3; ++i) {
            const float a = 2.09f * (float)i;
            beam(q.of(K::Metal), c + Vec3(.2f * std::sin(a), 0, .2f * std::cos(a)), c + Vec3(.17f * std::sin(a), .25f, .17f * std::cos(a)), .025f,
                 kIron);
        }
        lathe(q.of(K::Ironwork), c, { { .26f, .22f }, { .30f, .35f }, { .27f, .62f }, { .30f, .90f }, { .22f, 1.02f }, { .07f, 1.05f } }, kIron * 1.4f,
              14);
        rod(q.of(K::Ironwork), c + kUp * 1.05f, c + kUp * 3.3f, .07f, .07f, kIron * 1.6f, 9);
        rod(q.of(K::Ironwork), c + kUp * 3.3f, Vec3(c.x, c.y + 3.3f, c.z) - w.s.plan.r * .75f, .07f, .07f, kIron * 1.6f, 9);
        for (int i = 0; i < 4; ++i)
            panel(q.glow, w.stand(1.2f, y, 17.6f, kToRight), -.12f + .065f * (float)i, -.08f + .065f * (float)i, .44f, .60f, .292f,
                  Vec3(1.0f, .36f, .06f));
        w.h.lamp(c + w.s.plan.r * .8f + kUp * .6f, 35, 5, Vec3(1.0f, .5f, .2f));
        solidOn(w.s, w.stand(1.2f, y, 17.6f, kToRight), -.3f, .3f, 0, 1.1f, -.3f, .3f, Surface::Metal);
        for (int i = 0; i < 9; ++i)
            rod(q.of(K::Wood), w.h.at(.52f, y + .08f + .14f * (float)(i / 3), 18.4f + .16f * (float)(i % 3)),
                w.h.at(1.05f, y + .08f + .14f * (float)(i / 3), 18.4f + .16f * (float)(i % 3)), .07f, .07f, kWalnut * 1.6f, 7);
    }
    {   // clay: a wheel, its potter, a shelf of what came of it
        const Face f = w.stand(kPot.x, y, kPot.z, kToLeft);
        NyPart& q = w.thing(f);
        crate(q.of(K::Softwood), f, -.45f, .45f, .10f, .62f, -.35f, .35f, kPlywood * .9f, 0);
        rod(q.of(K::Brushed), f.at(0, .62f, 0), f.at(0, .72f, 0), .04f, .04f, kSteel, 8);
        solidOn(w.s, f, -.45f, .45f, 0, .74f, -.35f, .35f);
        chair(w.thing(shifted(f, 0, .75f)), turnedBack(shifted(f, 0, .75f)), Seat::Stool, kRust);
        w.person(f, 0, .78f, Act::Sit, "pulling up the wall of a pot", true);
        for (int k = 0; k < 4; ++k) {
            bar(w.of3(r.at(w.x(room, 1, 20.4f), 0, 0), K::Wood), r, w.x(room, 1, 21.8f), w.x(room, 1, 19.0f), .5f + .5f * (float)k,
                .54f + .5f * (float)k, .02f, .36f, kPlywood, 0);
            for (int i = 0; i < 8; ++i) {
                const Vec3 o = r.at(w.x(room, 1, 21.6f) + .34f * (float)i, .54f + .5f * (float)k, .19f);
                const float s = g.in(.7f, 1.2f);
                lathe(w.of3(o, K::Stone), o,
                      { { .05f * s, 0 },
                        { .11f * s, .10f * s },
                        { .10f * s, .18f * s },
                        { .05f * s, .24f * s },
                        { .06f * s, .28f * s },
                        { 0, .27f * s } },
                      i % 3 == 0   ? kRust * 1.5f
                      : i % 3 == 1 ? Vec3(.52f, .44f, .34f)
                                   : kUltramarine * .8f,
                      9);
            }
        }
        solidOn(w.s, r, w.x(room, 1, 21.8f), w.x(room, 1, 19.0f), 0, 2.3f, 0, .38f);
    }
    for (int i = 0; i < 9; ++i) {
        const float x = w.x(room, 3, 22.8f - .34f * (float)i);
        const Face f{ l.at(x, 0, .06f + .05f * (float)i), normalize(l.r + l.n * .02f), l.n, 0 };
        crate(w.of3(f.o, K::Paper), f, -.5f, .5f + .1f * (float)(i % 3), 0, 1.1f + .12f * (float)(i % 4), 0, .03f, i & 1 ? kPaper : kPlywood,
              kNoFoot);
    }    // canvases, faces to the wall
    solidOn(w.s, l, w.x(room, 3, 23.4f), w.x(room, 3, 19.6f), 0, 1.3f, 0, .5f);
    {   // records on a crate by the couch
        const Face f = w.stand(kRecord.x, y, kRecord.z, kToRight);
        crate(w.thing(f).of(K::Softwood), f, -.45f, .45f, 0, .62f, -.3f, .3f, kPlywood, kNoFoot);
        crate(w.thing(f).of(K::Wood), f, -.25f, .25f, .62f, .78f, -.22f, .22f, kRust * 1.4f, 0);
        solidOn(w.s, f, -.45f, .45f, 0, .78f, -.3f, .3f);
        speaker(w, shifted(l, w.x(room, 3, 14.2f), .02f), 0, 0, .4f, .8f, .35f, 2);
        sit(w, w.stand(3.4f, y, 13.8f, kToLeft), 0, .0f, "The painter's chair");
        chair(w.thing(w.stand(3.4f, y, 13.8f, kToLeft)), w.stand(3.4f, y, 13.8f, kToLeft), Seat::Club, kLeather * .8f);
    }
    for (int i = 0; i < 6; ++i) {                                  // drawings pegged on a line
        const Vec3 a = w.h.at(1.0f, y + 2.9f, 15.4f), b = w.h.at(7.2f, y + 2.9f, 15.4f);
        if (i == 0) beam(w.of3(a, K::Brushed), a, b, .006f, kSteel);
        const Face f = w.stand(1.8f + .95f * (float)i, y, 15.4f, kToFront);
        for (const Face& e : { f, turnedBack(f) }) {
            panel(w.thing(f).of(K::Paper), e, -.28f, .28f, 2.1f, 2.88f, .002f, kPaper);
            blob(w.thing(f).of(K::Plaster), e.at(.04f * (float)(i % 3 - 1), 2.45f, .004f), e.r * .10f, kUp * .22f, e.n * .002f,
                 i & 1 ? kRust : kSlate * 1.4f, 4, 9);
        }
    }
    for (float v : { 5.0f, 11.0f, 17.5f, 22.0f }) dish(w, 4.0f, kLoftY, v, 90, kSteelDark * 1.5f, 1.3f);
    for (int i = 0; i < 4; ++i) beamAlong(w, .4f, 4.0f + 5.4f * (float)i, 7.7f, 4.0f + 5.4f * (float)i, kLoftY, .28f, .34f, K::Varnished, kWalnut * 1.5f);
    pipeRun(w, { w.h.at(7.45f, kLoftY - .3f, 1.0f), w.h.at(7.45f, kLoftY - .3f, 23.6f) }, .06f, kRust);
}
void livingEnd(VenueHouse& w, int room) {
    Dice g(5);
    const Face b = w.wallOf(room, 2), r = w.wallOf(room, 1), l = w.wallOf(room, 3);
    for (int i = 0; i < 6; ++i)
        crates(w, w.stand(5.0f + .55f * (float)(i % 3), kLoft, 36.2f - .9f * (float)(i / 3), kToFront), -.26f, .2f, 1, 1, kPlywood,
               5u + (uint32_t)i);    // a mattress on fruit boxes
    crate(w.of3(b.at(1, 0, 1), K::Linen), w.stand(5.7f, kLoft, 35.7f, kToFront), -.75f, .75f, .32f, .52f, -1.0f, 1.0f, kLinen, 0);
    crate(w.of3(b.at(1, 0, 1), K::Plaster), w.stand(5.7f, kLoft, 35.7f, kToFront), -.77f, .77f, .50f, .56f, -.3f, 1.02f, kUltramarine * .8f, 0);
    w.s.solid(4.9f, 6.5f, kLoft, kLoft + .55f, 34.7f, 36.9f, Surface::Default);
    buffet(w, shifted(r, w.x(room, 1, 27.6f), .62f), -1.7f, 1.7f, .92f, .6f, K::Softwood, kUltramarine, kPlywood, 4);
    basin(w, r, w.x(room, 1, 30.4f), true);
    bathtub(w, shifted(l, 0, .05f), w.x(room, 3, 33.6f), w.x(room, 3, 31.8f));
    pots(w.of3(r.at(w.x(room, 1, 27.6f), 0, 0), K::Plaster), r.at(w.x(room, 1, 28.8f), .92f, .3f), r.r, 9, g);
    TableLook t;
    t.hx = .5f; t.hz = .35f; t.top = kPlywood; t.chair = kRust * 1.3f; t.laid = true; t.perSide = 1; t.who = "arguing over soup";
    dinnerTable(w, w.stand(4.7f, kLoft, 28.2f, kToFront), t);
    for (int i = 0; i < 5; ++i) bill(w, l, w.x(room, 3, 26.2f + .9f * (float)i), 1.2f, .6f, .8f, 810u + (uint32_t)i);
    globe(w, 5.6f, 8.7f, 28.0f, .14f, 65, .5f);
    globe(w, 5.6f, 8.7f, 34.0f, .14f, 50, .5f);
    shrub(w, w.h.at(7.2f, kLoft, 32.6f), 1.3f, .27f, kRust * 1.4f, kLeafCol);
}
}

void gallery(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Gallery, out, plan, 671, 24, 45);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 10.7f, .4f, D }, K::Metal, Vec3(.40f, .39f, .35f), .9f);
    Finish white = finish(kWhite, 0, kWhite, Ground::Plain, kConcrete * 1.1f, kConcrete * 1.1f);
    white.dress.crown = 0; white.dress.skirt = .02f; white.ceiling = kWhite * .95f;
    Finish studio = finish(kBrick * 1.05f, 0, kWalnut, Ground::Boards, kOak * 1.5f, kOak * 1.25f);
    studio.dress.skin = K::Brick; studio.dress.crown = 0; studio.ceiling = kPlywood * .9f; studio.grain = .22f;
    const Finish raw = finish(kConcrete * 1.2f, 0, kSlate, Ground::Plain, kConcrete * .8f, kConcrete * .8f);
    const int room = w.space({ .4f, R, kFoot, kRoomY, .8f, kEnd }, white, "Room Tone", .38f, .35f);
    const int stair = w.space({ .4f, 3.2f, kFoot, kLoftY, kEnd + .35f, 31.4f }, raw, "Room Tone stair", .2f, .4f);
    const int store = w.space({ 3.55f, R, kFoot, 4.4f, kEnd + .35f, D - .4f }, raw, "Room Tone store", .2f, .5f);
    const int loft_ = w.space({ .4f, R, kLoft, kLoftY, .8f, kEnd }, studio, "The painter's loft", .28f, .6f);
    const int home = w.space({ 3.55f, R, kLoft, 8.8f, kEnd + .35f, D - .4f }, studio, "Behind the loft", .22f, .75f);
    w.door(room, 0, 3.2f, 4.9f, 3.0f, kSteelDark);
    w.glass(room, 0, .8f, 2.9f, .5f, 4.2f, 1, 1, kSteelDark);
    w.glass(room, 0, 5.2f, 7.3f, .5f, 4.2f, 1, 1, kSteelDark);
    w.door(room, 2, .6f, 1.8f, 2.4f, kWhite);
    w.door(room, 2, 5.4f, 6.8f, 2.4f, kWhite);
    w.door(loft_, 2, .6f, 1.8f, 2.3f, kRust);
    w.door(loft_, 2, 4.4f, 6.0f, 2.4f, kRust);
    w.glass(loft_, 0, .9f, 3.8f, kLoft + .6f, kLoftY - .5f, 5, 5, kSteelDark);
    w.glass(loft_, 0, 4.3f, 7.2f, kLoft + .6f, kLoftY - .5f, 5, 5, kSteelDark);
    w.raise();

    // ---- the front: a cast-iron bay of 1870, painted white, and nothing written on it but this
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(4, 0, 0));
    for (float x : { .28f, 3.05f, 5.05f, W - .28f }) for (int k = 0; k < 2; ++k) {
        const float y = k ? kLoft : 0.0f, h = k ? 4.3f : 4.5f;
        lathe(s.of(K::Metal), o.at(x, y, .14f), { { .19f, 0 }, { .19f, .35f }, { .12f, .45f }, { .10f, h - .5f }, { .18f, h - .3f }, { .20f, h } },
              kWhite, 12);
        if (!k) w.s.out.solid(o.at(x, 1.5f, .12f), Vec3(.14f, 1.5f, .14f), Surface::Metal);
    }
    course(w, o, 0, W, 4.55f, .5f, .4f, kWhite);
    course(w, o, 0, W, 9.75f, .75f, .7f, kWhite);
    dentils(s.of(K::Enamel), o, .1f, W - .1f, 9.55f, .15f, .18f, .16f, 0, .3f, kWhite);
    named(s.of(K::Moulded), o, 1.85f, 4.66f, .22f, 2.6f, "ROOM TONE", .42f, kBlack);
    Mesh& m = s.of(K::Metal);                                     // the fire stair, as every such house has one
    crate(m, o, .4f, W - .4f, kLoft - .06f, kLoft, 0, 1.0f, kIron, 0);
    for (int i = 0; i <= 14; ++i)
        beam(m, o.at(.45f + .5f * (float)i * (W - .9f) / 7.0f, kLoft, .97f), o.at(.45f + .5f * (float)i * (W - .9f) / 7.0f, kLoft + .95f, .97f),
             .012f, kIron);
    beam(m, o.at(.4f, kLoft + .95f, .97f), o.at(W - .4f, kLoft + .95f, .97f), .02f, kIron);
    for (int i = 0; i < 9; ++i)
        beam(m, o.at(6.6f - .19f * (float)i, kLoft - .3f * (float)i, .5f), o.at(6.6f - .19f * (float)i, kLoft - .3f * (float)i, .95f), .02f, kIron);
    w.s.lamp(o.at(4, 2.8f, .8f), 60, 7);
    w.person(o, 2.0f, 1.1f, Act::Stand, "smoking outside his own opening");
    w.person(o, 6.4f, 1.2f, Act::Look, "looking in without going in", true);

    whiteRoom(w, room);
    w.dogleg({ .4f, 3.2f, kFoot, kLoftY, kEnd + .35f, 31.4f }, kFoot, kLoft, kSteelDark * 1.6f, kSteelDark, nya::Rail::Iron);
    globe(w, 1.8f, kLoftY, 28.0f, .15f, 80, 1.2f);
    w.h.lamp(w.h.at(1.8f, 2.6f, 25.2f), 45, 6);
    for (int i = 0; i < 4; ++i)
        bill(w, w.wallOf(stair, 3), w.x(stair, 3, 25.4f + 1.4f * (float)i), 1.4f + .7f * (float)i, .8f, 1.1f, 830u + (uint32_t)i);
    {   // behind: pictures in racks, crates marked with an arrow the right way up
        const Face r = w.wallOf(store, 1), b = w.wallOf(store, 2);
        for (int i = 0; i < 9; ++i) {
            const float x = w.x(store, 1, 30.0f - .55f * (float)i);
            crate(w.of3(r.at(x, 0, 0), K::Softwood), r, x - .03f, x + .03f, 0, 2.6f, 0, 1.3f, kPlywood, kNoFoot);
            for (int k = 0; k < 2; ++k)
                if (i < 8)
                    crate(w.of3(r.at(x, 0, 0), K::Plaster), r, x + .12f + .14f * (float)k, x + .17f + .14f * (float)k, .1f,
                          1.6f + .3f * (float)((i + k) % 3), .1f, 1.35f, (i + k) % 3 ? kPaper : kUltramarine * .7f);
        }
        solidOn(w.s, r, w.x(store, 1, 30.1f), w.x(store, 1, 25.5f), 0, 2.6f, 0, 1.36f);
        for (int i = 0; i < 3; ++i) {
            const Face f = shifted(b, w.x(store, 2, 4.4f) + 1.15f * (float)i, .05f);
            const float h = 1.3f + .3f * (float)(i % 2);
            crate(w.thing(f).of(K::Softwood), f, -.5f, .5f, 0, h, 0, .7f, kPlywood * (1 - .1f * (float)i), kNoFoot);
            for (float x : { -.46f, .38f }) bar(w.thing(f).of(K::Softwood), f, x, x + .08f, 0, h, .7f, .72f, kPlywood * .8f, 0);
            beam(w.thing(f).of(K::Moulded), f.at(0, .5f, .73f), f.at(0, .95f, .73f), .02f, kBlack);
            for (float e : { -1.0f, 1.0f }) beam(w.thing(f).of(K::Moulded), f.at(0, .95f, .73f), f.at(.12f * e, .82f, .73f), .02f, kBlack);
            solidOn(w.s, f, -.5f, .5f, 0, h, 0, .72f);
        }
        const Face t = w.stand(4.7f, kFoot, 32.6f, kToRight);
        buffet(w, t, -1.1f, 1.1f, .9f, .7f, K::Softwood, kPlywood, kPlywood * 1.1f, 2);
        w.person(t, 0, .8f, Act::Work, "packing Number Eleven in straw", true);
        serve(w, t, -.7f, .75f, NyUse::Work, kParcels, "A picture to be carried uptown, flat");
        tubes(w, 5.6f, 4.4f, 27.5f, 2.0f, false, 90);
        tubes(w, 5.6f, 4.4f, 33.5f, 2.0f, false, 90);
    }
    loft(w, loft_);
    livingEnd(w, home);
    w.label("Room Tone Gallery", .5f * W, 14);
}

void galleryMoves(VenueMoves& m) {
    int bar_, leafs[4], knot, clay, record;
    {
        NyPart q;
        beam(q.of(K::Enamel), Vec3(-1, 0, 0), Vec3(1, 0, 0), .010f, kBlack * 2);
        beam(q.of(K::Enamel), Vec3(), Vec3(0, .5f, 0), .004f, kBlack * 2);
        bar_ = m.add(std::move(q), 30);
    }
    static const Vec3 paint[4] = { { .62f, .06f, .04f }, { .05f, .09f, .50f }, { .70f, .52f, .07f }, { .05f, .05f, .055f } };
    for (int i = 0; i < 4; ++i) {                                  // sheets of steel cut like leaves, hung by their edge
        NyPart q;
        beam(q.of(K::Enamel), Vec3(0, .35f, 0), Vec3(0, 0, 0), .003f, kBlack * 2);
        blob(q.of(K::Metal), Vec3(.14f, -.06f, 0), Vec3(.34f, .05f, 0), Vec3(-.03f, .17f, 0), Vec3(0, 0, .008f), paint[i], 5, 14);
        leafs[i] = m.add(std::move(q), 30);
    }
    {
        NyPart q;                                                  // a knot of polished tube that closes on itself
        auto at = [](float t) {
            const float r = .20f + .085f * std::cos(3 * t);
            return Vec3(r * std::cos(2 * t), .32f + .13f * std::sin(3 * t), r * std::sin(2 * t));
        };
        for (int i = 0; i < 60; ++i)
            rod(q.of(K::Chrome), at(TWO_PI * (float)i / 60), at(TWO_PI * (float)(i + 1) / 60), .045f, .045f, i % 2 ? kChrome : kChrome * .9f, 7);
        knot = m.add(std::move(q), 24);
    }
    {
        NyPart q;                                                  // the clay on the wheel, not quite in the middle
        rod(q.of(K::Brushed), Vec3(0, -.02f, 0), Vec3(0, 0, 0), .19f, .19f, kSteel, 16);
        lathe(q.of(K::Stone), Vec3(.008f, 0, 0),
              { { .09f, 0 }, { .13f, .08f }, { .12f, .17f }, { .08f, .23f }, { .09f, .26f }, { .075f, .25f }, { 0, .10f } }, Vec3(.34f, .22f, .15f),
              14);
        for (int i = 0; i < 5; ++i) {
            const float a = 1.1f * (float)i;
            ball(q.of(K::Stone), Vec3(.125f * std::cos(a), .05f + .03f * (float)i, .125f * std::sin(a)), Vec3(.012f, .006f, .012f),
                 Vec3(.42f, .28f, .20f), 2, 5);
        }
        clay = m.add(std::move(q), 18);
    }
    {
        NyPart q;
        rod(q.of(K::Moulded), Vec3(), Vec3(0, .006f, 0), .15f, .15f, kBlack * 1.3f, 18);
        rod(q.of(K::Plaster), Vec3(0, .006f, 0), Vec3(0, .009f, 0), .05f, .05f, kOchre, 12);
        facing(q.of(K::Plaster), kUp, Vec3(.01f, .011f, -.01f), Vec3(.045f, .011f, -.01f), Vec3(.045f, .011f, .012f), Vec3(.01f, .011f, .012f),
               kBlack);
        record = m.add(std::move(q), 12);
    }
    m.each([=, &m](VenueNow& n) {
        if (n.eye.y < 5.2f) {
            // The mobile: each arm hangs from the end of the one above and answers later.
            Vec3 at(kMobile.x, kMobile.y - .55f, kMobile.z);
            float size = 1.25f;
            for (int i = 0; i < 4; ++i) {
                const float a =
                    .9f * (float)i + (.5f + .25f * (float)i) * std::sin(.21f * n.t + .7f * (float)i) + .13f * n.t * (i & 1 ? 1.0f : -1.0f);
                n.at(bar_, at.x, at.y, at.z, a, size);
                const Vec3 d(std::cos(a) * size, 0, -std::sin(a) * size);
                n.at(leafs[i], at.x - d.x, at.y - .35f * size, at.z - d.z, a + .6f * std::sin(.5f * n.t + (float)i), size);
                at = at + d - kUp * (.5f * size * .8f);
                size *= .8f;
            }
            n.at(leafs[0], at.x, at.y + .1f, at.z, .4f * n.t, .7f);
            n.at(knot, kTurner.x, kFoot + .95f, kTurner.z, .45f * n.t);
        } else {
            n.at(clay, kPot.x, kPot.y, kPot.z, 7.5f * n.t);
            n.at(record, kRecord.x, kRecord.y - .015f, kRecord.z, 3.49f * n.t);
            fanAt(m, n, 4.0f, kLoftY, 8.0f, 1.1f);
            fanAt(m, n, 4.0f, kLoftY, 20.0f, 1.1f);
        }
    });
}

} } // namespace pm::nyven
