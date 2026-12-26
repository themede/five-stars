// NyVenueGarage.cpp - Fourth Gear: a repair shop in the far west. Cars in the air, one going
// up as one looks, sparks from the corner, a dog that has seen it all.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kRoof = 6.6f, kSide = 6.1f;
const Vec3 kOil(.055f, .05f, .045f), kSafety(.70f, .50f, .05f), kToolRed(.50f, .05f, .035f), kBlueSteel(.10f, .18f, .30f);
struct Lift { float u, v; int car; Vec3 paint; float up; };        // up < 0: it moves
const Lift kLifts[3] = { { 9.6f, 10.4f, 0, Vec3(.36f, .05f, .04f), 1.85f },
                         { 9.6f, 18.8f, 3, Vec3(.08f, .24f, .30f), -1 },
                         { 18.6f, 18.8f, 1, Vec3(.55f, .50f, .36f), 1.62f } };
const Vec3 kWeld(20.6f, kFoot + .92f, 28.9f), kDog(7.6f, kFoot, 4.4f), kHoist(14.2f, kRoof - .5f, 25.4f);

void oilStain(VenueHouse& w, float u, float v, float r, uint32_t seed) {
    Dice g(seed);
    Mesh& c = w.h.things.at(w.h.at(u, 0, v)).of(K::Plaster);
    for (int i = 0; i < 4; ++i)
        blob(c, w.h.at(u + r * g.in(-.7f, .7f), kFoot + .003f + .002f * (float)i, v + r * g.in(-.7f, .7f)), Vec3(r * g.in(.4f, .9f), 0, 0),
             kUp * .002f, Vec3(0, 0, r * g.in(.3f, .8f)), kOil * (1.4f + .5f * (float)i), 2, 11);
}
void liftPosts(VenueHouse& w, const Lift& l) {
    for (float e : { -1.0f, 1.0f }) {
        const Face f = w.stand(l.u + 1.42f * e, kFoot, l.v, e > 0 ? kToLeft : kToRight);
        NyPart& q = w.h.form(l.u, l.v);
        Mesh& m = q.of(K::Metal);
        crate(m, f, -.17f, .17f, 0, 3.75f, -.26f, -.10f, kSafety, kNoFoot);
        for (float x : { -.17f, .12f }) crate(m, f, x, x + .05f, 0, 3.75f, -.10f, .02f, kSafety * .85f, kNoFoot);
        crate(m, f, -.35f, .35f, 0, .05f, -.42f, .12f, kSafety * .7f, kNoFoot);
        solidOn(w.s, f, -.18f, .18f, 0, 3.75f, -.28f, .02f, Surface::Metal);
    }
    const Face t = w.stand(l.u, kFoot, l.v, kToFront);
    crate(w.h.form(l.u, l.v).of(K::Metal), t, -1.42f, 1.42f, 3.75f, 3.92f, -.12f, .12f, kSafety, 0);
    for (float e : { -1.0f, 1.0f }) for (int i = 0; i < 6; ++i) {  // the hazard square on the floor
        const float z = -2.5f + 1.0f * (float)i;
        facing(w.h.things.at(t.o).of(K::Plaster), kUp, t.at(1.95f * e - .06f, .006f, z), t.at(1.95f * e + .06f, .006f, z),
               t.at(1.95f * e + .06f, .006f, z + .55f), t.at(1.95f * e - .06f, .006f, z + .55f), kSafety);
    }
}
void arms(Mesh& m, const Vec3& r, const Vec3& n, const Vec3& o) {  // the four arms under a car at height o.y
    for (float e : { -1.0f, 1.0f }) for (float k : { -1.0f, 1.0f }) {
        const Vec3 a = o + r * (1.30f * e), b = o + r * (.62f * e) + n * (1.05f * k);
        beam(m, a, b, .05f, kSafety * .9f);
        rod(m, b, b + kUp * .10f, .06f, .06f, kRubber, 8);
    }
    for (float e : { -1.0f, 1.0f }) block(m, o + r * (1.34f * e), r * .07f, kUp * .22f, n * .12f, kSafety * .8f);
}
void toolBoard(VenueHouse& w, const Face& f, float x0, float x1) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    panel(q.of(K::Wood), f, x0, x1, 1.15f, 2.35f, .02f, kCard);
    Mesh& m = q.of(K::Metal);
    int i = 0;
    for (float x = x0 + .12f; x < x1 - .1f; x += .15f, ++i) {      // spanners from great to small, hammers, a saw, each with its outline
        const float s = .16f + .012f * (float)(i % 9);
        const Vec3 p = f.at(x, 2.18f, .035f);
        beam(m, p, p - kUp * (2 * s), .011f, kChrome);
        for (float y : { 0.0f, 2 * s }) rod(m, p - kUp * y, p - kUp * y + f.n * .014f, .026f, .026f, kChrome, 7);
        const Vec3 h = f.at(x, 1.60f, .035f);
        if (i % 3 == 0) {
            beam(q.of(K::Wood), h, h - kUp * .32f, .014f, kOak * 1.6f);
            block(m, h + f.n * .01f, f.r * .055f, kUp * .02f, f.n * .02f, kSteelDark);
        } else if (i % 3 == 1) {
            beam(m, h, h - kUp * .2f, .006f, kChrome);
            beam(q.of(K::Moulded), h - kUp * .2f, h - kUp * .32f, .016f, i % 2 ? kToolRed : kSafety);
        } else
            for (float e : { -1.0f, 1.0f }) beam(m, h - f.r * (.012f * e), h - kUp * .28f + f.r * (.03f * e), .009f, kBlueSteel * 2);
    }
}
void toolChest(VenueHouse& w, const Face& f) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -.42f, .42f, .12f, 1.05f, -.24f, .24f, kToolRed, 0);
    for (int i = 0; i < 6; ++i) {
        bar(m, f, -.39f, .39f, .16f + .145f * (float)i, .29f + .145f * (float)i, .24f, .252f, kToolRed * 1.25f, 0);
        bar(m, f, -.30f, .30f, .255f + .145f * (float)i, .272f + .145f * (float)i, .252f, .27f, kChrome, 0);
    }
    for (float x : { -.34f, .34f }) for (float d : { -.17f, .17f }) ball(m, f.at(x, .06f, d), Vec3(.05f, .06f, .05f), kRubber, 4, 7);
    for (int i = 0; i < 5; ++i) beam(m, f.at(-.32f + .13f * (float)i, 1.062f, -.12f), f.at(-.26f + .13f * (float)i, 1.062f, .10f), .010f, kChrome);
    solidOn(w.s, f, -.42f, .42f, 0, 1.05f, -.24f, .27f, Surface::Metal);
}
void drumOf(VenueHouse& w, float u, float v, const Vec3& col, const char* mark) {
    const Vec3 o = w.h.at(u, kFoot, v);
    lathe(w.of3(o, K::Metal), o,
          { { .29f, 0 },
            { .30f, .02f },
            { .29f, .04f },
            { .29f, .29f },
            { .305f, .31f },
            { .29f, .33f },
            { .29f, .57f },
            { .305f, .59f },
            { .29f, .61f },
            { .29f, .86f },
            { .30f, .88f },
            { .27f, .88f },
            { .27f, .86f },
            { 0, .86f } },
          col, 16);
    (void)mark;
    w.s.solid(u - .28f, u + .28f, kFoot, kFoot + .88f, v - .28f, v + .28f, Surface::Metal);
}
void engine(Mesh& m, const Vec3& o, const Vec3& r, const Vec3& n) { // eight cylinders, hanging or on a stand
    block(m, o, r * .24f, kUp * .16f, n * .34f, kSteelDark * 1.6f);
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 up = normalize(kUp + r * (.8f * e)), s = cross(n, up);
        block(m, o + up * .27f, s * .10f, up * .12f, n * .33f, kBlueSteel * 1.5f);
        for (int i = 0; i < 4; ++i)
            rod(m, o + up * .24f + r * (.13f * e) + n * (-.24f + .16f * (float)i), o + up * .10f + r * (.34f * e) + n * (-.24f + .16f * (float)i),
                .028f, .028f, kSteel, 7);
    }
    rod(m, o + kUp * .30f, o + kUp * .42f, .16f, .15f, kChrome, 14);
    for (int k = 0; k < 3; ++k)
        rod(m, o + n * .35f + kUp * (.12f * (float)k - .08f) + r * (.08f * (float)(k - 1)),
            o + n * .40f + kUp * (.12f * (float)k - .08f) + r * (.08f * (float)(k - 1)), .09f - .015f * (float)k, .09f - .015f * (float)k,
            kIron * 1.5f, 11);
}
void bays(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2);
    for (const Lift& f : kLifts) {
        liftPosts(w, f);
        oilStain(w, f.u + .3f, f.v - .6f, .5f, (uint32_t)(f.u * 7 + f.v));
        if (f.up < 0) { w.s.solid(f.u - .92f, f.u + .92f, kFoot, kFoot + 1.4f, f.v - 2.3f, f.v + 2.3f, Surface::Metal); continue; }
        const Vec3 o = w.h.at(f.u, kFoot + f.up, f.v), ahead = w.s.plan.in * -1.0f;
        parkedCar(w, o, ahead, f.car, f.paint, false);
        arms(w.of3(o, K::Metal), w.s.plan.r, ahead, o + kUp * .16f);
        w.s.solid(f.u - .9f, f.u + .9f, kFoot + f.up + .2f, kFoot + f.up + 1.4f, f.v - 2.2f, f.v + 2.2f, Surface::Metal);
    }
    w.person(9.9f, kFoot, 10.8f, kToFront, Act::Work, "looking up at a gearbox");
    w.person(19.0f, kFoot, 18.2f, kToBack, Act::Work, "draining the oil");
    w.person(7.0f, kFoot, 18.6f, kToRight, Act::Work, "with his thumb on the lift button");
    look(w, w.stand(9.3f, kFoot, 9.6f, kToBack), 0, 0, "The bill is written in rust under there");
    drumOf(w, 18.6f, 19.7f, kBlueSteel * 1.6f, "OIL");
    // On its own wheels: a taxi with its bonnet's worth of trouble, a van nobody has fetched.
    parkedCar(w, w.h.at(18.8f, kFoot, 6.2f), w.s.plan.in * -1.0f, 5, kSafety, true);
    parkedCar(w, w.h.at(15.0f, kFoot, 13.2f), normalize(w.s.plan.in * -1.0f), 0, Vec3(.10f, .12f, .10f), true);
    w.person(16.9f, kFoot, 6.4f, kToRight, Act::Work, "wiping the taxi's lamp");
    w.person(16.8f, kFoot, 13.6f, kToLeft, Act::Stand, "explaining the noise it made");
    w.person(16.8f, kFoot, 12.4f, kToLeft, Act::Look, "not liking the sound of it");
    {   // the bench along the right wall: vices, a grinder, a board of tools over it
        const Face f = shifted(r, w.x(room, 1, 12.6f), .05f);
        NyPart& q = w.thing(f);
        crate(q.of(K::Wood), f, -2.6f, 2.6f, .82f, .90f, 0, .75f, kOak * .9f, 0);
        for (float x : { -2.5f, -.9f, .8f, 2.4f }) crate(q.of(K::Wood), f, x, x + .1f, 0, .82f, .05f, .70f, kOak * .7f, kNoFoot);
        crate(q.of(K::Wood), f, -2.4f, 2.4f, .22f, .26f, .05f, .68f, kOak * .7f, 0);
        toolBoard(w, shifted(f, 0, .03f), -2.5f, 2.5f);
        for (float x : { -1.6f, 1.3f }) {
            crate(q.of(K::Metal), f, x - .07f, x + .07f, .90f, 1.06f, .48f, .82f, kBlueSteel * 1.6f, 0);
            crate(q.of(K::Brushed), f, x - .10f, x + .10f, 1.00f, 1.14f, .84f, .90f, kSteel, 0);
            beam(q.of(K::Chrome), f.at(x - .14f, 1.02f, .95f), f.at(x + .14f, 1.02f, .95f), .010f, kChrome);
        }
        for (float e : { -.17f, .17f }) rod(q.of(K::Granite), f.at(.2f + e, 1.08f, .40f), f.at(.2f + e * 1.25f, 1.08f, .40f), .11f, .11f, kGranite, 14);
        crate(q.of(K::Metal), f, .06f, .34f, .98f, 1.18f, .32f, .48f, kSteelDark, 0);
        for (int i = 0; i < 7; ++i)
            lathe(q.of(K::Metal), f.at(-.7f + .16f * (float)(i % 4), .26f, .2f + .22f * (float)(i / 4)),
                  { { .07f, 0 }, { .07f, .20f }, { .02f, .23f }, { 0, .23f } }, i & 1 ? kToolRed : kSafety * .8f, 9);
        engine(q.of(K::Metal), f.at(-.35f, 1.16f, .40f), f.r, f.n);
        solidOn(w.s, f, -2.6f, 2.6f, 0, .95f, 0, .78f);
        w.person(f, 1.3f, 1.35f, Act::Work, "filing something held in the vice", true);
        serve(w, f, -.4f, 1.2f, NyUse::Work, kFinds, "Find the rattle in the taxi");
        tubes(w, 21.0f, 3.6f, 12.6f, 2.6f, false, 95);
        for (float x : { 11.6f, 13.6f }) beam(q.of(K::Ironwork), w.h.at(21.0f, 3.6f, x), w.h.at(21.0f, kRoof, x), .010f, kIron);
        toolChest(w, w.stand(19.9f, kFoot, 15.8f, kToLeft));
        toolChest(w, w.stand(12.2f, kFoot, 19.4f, kToRight));
    }
    {   // tyres on two rails along the back, more in heaps
        const Face f = shifted(b, w.x(room, 2, 9.6f), .05f);
        NyPart& q = w.thing(f);
        for (int k = 0; k < 2; ++k) {
            const float y = .4f + .95f * (float)k;
            for (float d : { .14f, .48f }) beam(q.of(K::Metal), f.at(-2.9f, y, d), f.at(2.9f, y, d), .02f, kSteelDark);
            for (int i = 0; i < 19; ++i) {
                if ((i + 5 * k) % 9 == 7) continue;
                const float x = -2.7f + .30f * (float)i;
                tyre(q, f.at(x, y + .29f, .31f), f.r, .34f, .21f);
            }
        }
        for (float x : { -2.9f, 0.0f, 2.9f })
            for (float d : { .1f, .52f }) crate(q.of(K::Metal), f, x - .025f, x + .025f, 0, 2.05f, d - .025f, d + .025f, kSteelDark, kNoFoot);
        solidOn(w.s, f, -2.95f, 2.95f, 0, 2.1f, 0, .66f, Surface::Default);
        named(w.h.form(9.6f, 30).of(K::Moulded), b, w.x(room, 2, 9.6f), 2.9f, .5f, 5.6f, "TYRES AND TRUTH", .03f, kSafety);
        for (int i = 0; i < 3; ++i)
            for (int k = 0; k < 3 + i; ++k)
                tyre(w.h.things.at(w.h.at(7.2f, 0, 26)),
                     w.h.at(7.0f + .03f * (float)(k % 3), kFoot + .11f + .215f * (float)k, 24.0f + .78f * (float)i), kUp, .35f, .21f);
        w.s.solid(6.6f, 7.4f, kFoot, kFoot + 1.0f, 23.6f, 25.95f, Surface::Default);
        const Face c = w.stand(12.9f, kFoot, 29.2f, kToRight);     // the balancing machine; its wheel turns (moves)
        crate(w.thing(c).of(K::Metal), c, -.45f, .45f, 0, .85f, -.75f, -.10f, kBlueSteel * 1.8f, kNoFoot);
        crate(w.thing(c).of(K::Metal), c, -.40f, .40f, .95f, 1.35f, -.70f, -.62f, kSteelDark, 0);
        panel(w.thing(c).glow, c, -.33f, .33f, 1.02f, 1.28f, -.615f, Vec3(.10f, .42f, .22f));
        rod(w.thing(c).of(K::Chrome), c.at(0, .80f, -.1f), c.at(0, .80f, .24f), .035f, .035f, kChrome, 9);
        solidOn(w.s, c, -.45f, .45f, 0, 1.0f, -.75f, .32f, Surface::Metal);
        w.person(c, -.75f, .3f, Act::Work, "sticking lead on a rim", true);
    }
    {   // the welding corner behind a red curtain, and its bottles
        const Face f = w.stand(kWeld.x, kFoot, kWeld.z, kToFront);
        NyPart& q = w.thing(f);
        crate(q.of(K::Metal), f, -.75f, .75f, .82f, .90f, -.45f, .45f, kSteelDark * 1.3f, 0);
        for (float x : { -.65f, .65f })
            for (float d : { -.36f, .36f }) crate(q.of(K::Metal), f, x - .03f, x + .03f, 0, .82f, d - .03f, d + .03f, kSteelDark, kNoFoot);
        beam(q.of(K::Metal), f.at(-.5f, .94f, 0), f.at(.45f, .94f, .1f), .03f, Vec3(.30f, .13f, .06f));
        solidOn(w.s, f, -.75f, .75f, 0, .92f, -.45f, .45f, Surface::Metal);
        w.person(f, 0, .85f, Act::Work, "welding a frame", true);
        curtain(q.of(K::Velvet), w.stand(18.7f, kFoot, 29.2f, kToRight), -1.9f, 1.9f, .2f, 2.2f, 0, .07f, .30f, kToolRed * 1.2f, true);
        beam(q.of(K::Brushed), w.h.at(18.7f, kFoot + 2.25f, 27.2f), w.h.at(18.7f, kFoot + 2.25f, 31.3f), .018f, kSteel);
        w.s.solid(18.6f, 18.8f, kFoot, kFoot + 2.2f, 27.3f, 31.1f, Surface::Default);
        for (int i = 0; i < 2; ++i) {
            const Vec3 o = w.h.at(21.7f, kFoot, 30.4f - .36f * (float)i);
            lathe(q.of(K::Metal), o, { { .14f, 0 }, { .14f, 1.15f }, { .10f, 1.30f }, { .04f, 1.36f }, { .04f, 1.44f }, { 0, 1.44f } },
                  i ? kToolRed : kBlueSteel * 2, 12);
        }
        w.s.solid(21.55f, 21.85f, kFoot, kFoot + 1.45f, 29.88f, 30.55f, Surface::Metal);
    }
    {   // the hoist: a gantry, a chain; the engine swings on it (moves). The compressor beside it.
        for (float u : { 12.9f, 15.5f }) {
            beam(w.of3(w.h.at(u, 0, 25.4f), K::Metal), w.h.at(u, kFoot, 24.8f), w.h.at(u, 3.3f, 25.4f), .045f, kSafety);
            beam(w.of3(w.h.at(u, 0, 25.4f), K::Metal), w.h.at(u, kFoot, 26.0f), w.h.at(u, 3.3f, 25.4f), .045f, kSafety);
            w.s.solid(u - .06f, u + .06f, kFoot, 3.3f, 24.75f, 26.05f, Surface::Metal);
        }
        beam(w.of3(w.h.at(14, 0, 25.4f), K::Metal), w.h.at(12.8f, 3.35f, 25.4f), w.h.at(15.6f, 3.35f, 25.4f), .07f, kSafety);
        w.person(14.2f, kFoot, 24.2f, kToBack, Act::Work, "steadying the engine");
        const Face c = w.stand(21.6f, kFoot, 24.4f, kToLeft);
        Mesh& m = w.thing(c).of(K::Metal);
        rod(m, c.at(-.8f, .62f, 0), c.at(.8f, .62f, 0), .30f, .30f, kToolRed, 18);
        for (float x : { -.8f, .8f })
            ball(m, c.at(x, .62f, 0), c.r.x * c.r.x > .5f ? Vec3(.14f, .30f, .30f) : Vec3(.30f, .30f, .14f), kToolRed, 6, 14);
        for (float x : { -.5f, .5f }) for (float d : { -.2f, .2f }) beam(m, c.at(x, 0, d * 1.3f), c.at(x, .45f, d), .03f, kSteelDark);
        crate(m, c, -.6f, -.15f, .95f, 1.3f, -.16f, .16f, kSteelDark * 1.5f, 0);
        gauge(w.thing(c), c, .62f, .80f, .30f, .08f);
        solidOn(w.s, c, -.95f, .95f, 0, 1.3f, -.32f, .32f, Surface::Metal);
        pipeRun(w, { c.at(.3f, .92f, 0), c.at(.3f, 3.0f, 0), w.h.at(21.6f, kFoot + 3.0f, 8.0f) }, .022f, kSafety);
    }
    {   // the dog's corner, the pin board, the clock, the coffee
        const Vec3 o = w.h.at(kDog.x, kFoot, kDog.z);
        lathe(w.of3(o, K::Plaster), o, { { .50f, .0f }, { .54f, .10f }, { .48f, .14f }, { .42f, .06f }, { 0, .06f } }, kToolRed * .8f, 16);
        lathe(w.of3(o, K::Metal), w.h.at(kDog.x + .15f, kFoot, kDog.z + .85f),
              { { .13f, 0 }, { .15f, .07f }, { .13f, .07f }, { .10f, .02f }, { 0, .02f } }, kChrome, 12);
        look(w, w.stand(kDog.x, kFoot, kDog.z, kToRight), 0, .95f, "Gasket. He bites tax inspectors");
        clockOn(w, l, w.x(room, 3, 9.6f), 3.6f, .28f);
        for (int i = 0; i < 4; ++i) bill(w, l, w.x(room, 3, 26.9f + 1.1f * (float)i), 1.9f, .7f, 1.0f, 1010u + (uint32_t)i);
    }
    for (int i = 0; i < 3; ++i) drumOf(w, 21.8f, 27.0f - .66f * (float)i, i == 1 ? kSafety * .8f : kBlueSteel * 1.5f, "");
    for (float v : { 5.2f, 11.4f, 17.6f, 23.8f, 29.0f }) joist(w, kSide + .35f, v, 22.5f, v, kRoof, .75f, kSteelDark * 1.4f);
    for (float v : { 8.0f, 14.6f, 21.0f, 27.4f }) for (float u : { 9.6f, 14.4f, 19.0f }) dish(w, u, kRoof, v, 80, kBlueSteel, 1.5f);
    named(w.h.form(21, 20).of(K::Moulded), r, w.x(room, 1, 20.6f), 4.4f, .7f, 14.0f, "WE FIX WHAT YOU FIXED", .03f, kSafety);
}
void office(VenueHouse& w, int room, int parts, int yard) {
    const Face l = w.wallOf(room, 3), b = w.wallOf(room, 2);
    const Face d = w.stand(3.4f, kFoot, 4.4f, kToFront);
    desk(w, d, 1.7f, Desk::Steel, true);
    deskChair(w, shifted(d, 0, -1.2f), kBlack * 2);
    w.person(shifted(d, 0, -1.2f), 0, 0, Act::Sit, "adding up, breathing in through his teeth");
    serve(w, d, .1f, .75f, NyUse::Work, kParcels, "A fan belt for a stranded driver");
    w.person(d, -.7f, .85f, Act::Stand, "reading the bill twice", true);
    cabinets(w, shifted(b, 0, .05f), w.x(room, 2, .7f), 3, kSage);
    for (int i = 0; i < 3; ++i) {
        const Face c = w.stand(.85f, kFoot, 2.0f + .7f * (float)i, kToRight);
        chair(w.thing(c), c, Seat::Shell, kSafety * .8f);
    }
    w.s.solid(.6f, 1.1f, kFoot, kFoot + .44f, 1.75f, 3.65f, Surface::Default);
    w.person(w.stand(.85f, kFoot, 2.7f, kToRight), 0, 0, Act::Sit, "waiting with somebody else's magazine");
    for (int i = 0; i < 3; ++i) bill(w, l, w.x(room, 3, 4.3f + .85f * (float)i), 1.4f, .6f, .85f, 1020u + (uint32_t)i);
    buffet(w, shifted(b, w.x(room, 2, 4.6f), .65f), -.7f, .7f, .9f, .6f, K::Wood, kOak, kPaper, 2);
    lathe(w.of3(b.at(w.x(room, 2, 4.6f), 0, 0), K::Metal), b.at(w.x(room, 2, 4.6f), .9f, .35f),
          { { .11f, 0 }, { .12f, .28f }, { .08f, .34f }, { .03f, .36f }, { 0, .37f } }, kChrome, 13);
    tubes(w, 3.2f, 3.4f, 3.6f, 1.8f, true, 85);
    {   // the store of parts: exhausts on hooks, boxes to the ceiling, a hatch into the shop
        const Face p = w.wallOf(parts, 3), q = w.wallOf(parts, 2);
        for (int k = 0; k < 2; ++k)
            parcels(w, shifted(p, 0, .05f), w.x(parts, 3, 8.2f + 4.6f * (float)k), w.x(parts, 3, 12.3f + 4.6f * (float)k), .6f, 2.6f,
                    1030u + (uint32_t)k);
        for (int i = 0; i < 6; ++i) {
            const float x = w.x(parts, 2, 5.4f - .7f * (float)i);
            const Vec3 a = q.at(x, 2.6f, .2f);
            beam(w.of3(a, K::Metal), a, a - kUp * 1.5f, .03f, Vec3(.30f, .13f, .06f));
            rod(w.of3(a, K::Brushed), a - kUp * .4f, a - kUp * 1.0f, .10f, .10f, kSteel, 11);
            beam(w.of3(a, K::Ironwork), a, q.at(x, 2.65f, 0), .02f, kIron);
        }
        const Face c = w.stand(4.0f, kFoot, 12.4f, kToRight);
        buffet(w, c, -2.0f, 2.0f, 1.0f, .7f, K::Wood, kOak * .9f, kCard, 5);
        for (int i = 0; i < 5; ++i)
            crate(w.thing(c).of(K::Plaster), c, -1.7f + .7f * (float)i, -1.3f + .7f * (float)i, 1.0f, 1.18f + .06f * (float)(i % 3), -.52f, -.2f,
                  i & 1 ? kCard : kToolRed, 0);
        w.person(c, .3f, .75f, Act::Work, "looking for a gasket by its number", true);
        w.person(c, -.4f, -1.1f, Act::Work, "saying they stopped making those");
        for (float v : { 9.6f, 15.0f }) tubes(w, 3.2f, 3.9f, v, 1.8f, true, 80);
    }
    {   // the spray booth: a car half one colour and half another
        const Face s = w.wallOf(yard, 2);
        parkedCar(w, w.h.at(3.2f, kFoot, 24.6f), w.s.plan.in * -1.0f, 0, Vec3(.60f, .24f, .06f), true);
        for (int i = 0; i < 4; ++i)
            crate(w.of3(s.at(0, 0, 0), K::Plaster), s, w.x(yard, 2, 5.6f) + 1.3f * (float)i, w.x(yard, 2, 5.6f) + 1.2f + 1.3f * (float)i, .5f, 2.9f,
                  .02f, .08f, i & 1 ? kPaper : kPaper * .85f, 0);
        w.person(5.25f, kFoot, 25.2f, kToLeft, Act::Work, "spraying the third coat");
        Dice g(3);
        for (int i = 0; i < 26; ++i) {
            const float r = g.in(.05f, .22f);
            blob(w.of3(w.h.at(3, 0, 28), K::Plaster), w.h.at(g.in(1.0f, 5.4f), kFoot + .004f + .0006f * (float)i, g.in(28.0f, 30.6f)), Vec3(r, 0, 0),
                 kUp * .002f, Vec3(0, 0, r * g.in(.4f, 1)),
                 i % 3 == 0   ? Vec3(.60f, .24f, .06f)
                 : i % 3 == 1 ? kBlueSteel * 2
                              : kPaper,
                 2, 8);
        }
        for (int i = 0; i < 8; ++i)
            lathe(w.of3(w.h.at(1, 0, 20), K::Metal), w.h.at(.75f + .36f * (float)(i % 4), kFoot + .26f * (float)(i / 4), 19.2f),
                  { { .13f, 0 }, { .13f, .24f }, { .11f, .24f }, { .11f, .22f }, { 0, .22f } }, i % 3 ? kChrome * .9f : kSafety, 11);
        w.s.solid(.6f, 2.0f, kFoot, kFoot + .5f, 19.05f, 19.35f, Surface::Metal);
        for (float v : { 21.0f, 28.0f }) for (float u : { 1.6f, 4.8f }) tubes(w, u, 3.9f, v, 2.4f, false, 90);
    }
}
}

void garage(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Garage, out, plan, 701, 25, 45);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 7.8f, .4f, D }, K::Brick, kBrick * .75f, .8f);
    w.base(house, K::Moulded, kSafety * .9f, 1.2f);
    Finish shopF = finish(kConcrete * 1.2f, 1.6f, kBlueSteel * 1.5f, Ground::Plain, kConcrete * .7f, kConcrete * .7f);
    shopF.dress.dadoSkin = K::Plaster; shopF.dress.crown = 0; shopF.dress.trim = kSafety; shopF.ceiling = kSteelDark * 1.4f;
    Finish desk_ = finish(kMint, 1.0f, kSage, Ground::Checks, kPaper * .8f, kSage);
    desk_.dress.crown = .06f;
    Finish booth = finish(kTileWhite, 0, kSlate, Ground::Plain, kConcrete * 1.2f, kConcrete);
    booth.dress.crown = 0;
    const int off = w.space({ .4f, 5.7f, kFoot, 3.4f, .8f, 7.0f }, desk_, "Fourth Gear, office", .22f, .6f);
    const int parts = w.space({ .4f, 5.7f, kFoot, 3.9f, 7.35f, 18.2f }, desk_, "Fourth Gear, parts", .18f, .65f);
    const int spray = w.space({ .4f, 5.7f, kFoot, 3.9f, 18.6f, D - .4f }, booth, "Fourth Gear, paint", .30f, .4f);
    const int shopS = w.space({ kSide, R, kFoot, kRoof, .8f, D - .4f }, shopF, "Fourth Gear Motors", .24f, .35f);
    w.door(shopS, 0, 7.6f, 11.6f, 3.9f, kSafety, .16f);
    w.door(shopS, 0, 16.8f, 20.8f, 3.9f, kSafety, .16f);
    w.entrance(house, off, 0, 1.0f, 2.3f, 2.3f, kSteelDark);
    w.glass(off, 0, 2.8f, 5.4f, 1.0f, 2.9f, 3, 2, kSteelDark);
    w.door(off, 1, 4.6f, 5.9f, 2.2f, kSage);
    w.hatch(parts, 1, 10.6f, 14.2f, 1.25f, 2.6f, kSage);
    w.door(parts, 1, 15.8f, 17.2f, 2.2f, kSage);
    w.door(spray, 1, 20.6f, 23.8f, 3.2f, kSafety, .14f);
    w.windows(house, 0, 6.4f, W - .6f, 4, 2.9f, 5.0f, 6.5f, 5, 2, kSteelDark, kLimeDark);
    w.raise();

    // ---- the front: two mouths with the doors rolled up, a car's tail coming out over them
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(12, 0, 0));
    for (float x : { 9.6f, 18.8f }) {
        rod(s.of(K::Brushed), o.at(x - 2.1f, 4.35f, .22f), o.at(x + 2.1f, 4.35f, .22f), .24f, .24f, kSteel, 14);
        for (float e : { -2.18f, 2.18f }) { crate(s.of(K::Metal), o, x + e - .06f, x + e + .06f, 0, 4.6f, 0, .14f, kSafety, kNoFoot); }
        w.s.lamp(o.at(x, 3.9f, 1.0f), 75, 9);
    }
    bar(s.of(K::Plaster), o, .5f, 5.9f, 3.5f, 4.6f, 0, .12f, kBlueSteel, 0);
    named(s.of(K::Moulded), o, 3.2f, 3.78f, .52f, 5.0f, "FOURTH GEAR", .13f, kSafety);
    named(s.of(K::Paper), o, 14.2f, 6.75f, .6f, 15.0f, "BRAKES CLUTCHES HONESTY", .03f, kPaper);
    tyre(s, o.at(14.2f, 5.75f, .62f), o.r, .52f, .30f);
    beam(s.of(K::Ironwork), o.at(14.2f, 6.25f, .62f), o.at(14.2f, 6.6f, .04f), .02f, kIron);
    course(w, o, 0, W, 7.25f, .4f, .3f, kLimeDark);
    for (int i = 0; i < 3; ++i) tyre(s, o.at(12.6f, .11f + .215f * (float)i, .55f), kUp, .35f, .21f);
    solidOn(w.s, o, 12.25f, 12.95f, 0, .66f, .2f, .9f, Surface::Default);
    w.person(o, 14.6f, 1.0f, Act::Stand, "having his sandwich on the pavement");
    w.person(o, 13.6f, 1.1f, Act::Look, "waiting for his car with his arms folded", true);

    bays(w, shopS);
    office(w, off, parts, spray);
    w.label("Fourth Gear Motors", 14, 14);
}

void garageMoves(VenueMoves& m) {
    int car_, wheel, belt, power, spark[2], chest, head, tail;
    {
        NyPart q;
        carInto(q, kLifts[1].car, kLifts[1].paint);
        arms(q.of(K::Metal), Vec3(1, 0, 0), Vec3(0, 0, 1), Vec3(0, .16f, 0));
        car_ = m.add(std::move(q), 45);
    }
    {
        NyPart q;                                                  // a wheel on the balancer, axis x: five spokes, so that it is seen to turn

        const int n = 22;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n, b = TWO_PI * (float)(i + 1) / (float)n;
            const Vec3 d(0, std::cos(a), std::sin(a)), e(0, std::cos(b), std::sin(b));
            facing(q.of(K::Plaster), d + e, d * .33f + Vec3(-.1f, 0, 0), e * .33f + Vec3(-.1f, 0, 0), e * .33f + Vec3(.1f, 0, 0),
                   d * .33f + Vec3(.1f, 0, 0), i % 2 ? kRubber : kRubber * 1.6f);
            for (float s : { -1.0f, 1.0f }) {
                facing(q.of(K::Plaster), Vec3(s, 0, 0), d * .33f + Vec3(.1f * s, 0, 0), e * .33f + Vec3(.1f * s, 0, 0),
                       e * .22f + Vec3(.1f * s, 0, 0), d * .22f + Vec3(.1f * s, 0, 0), kRubber);
                facing(q.of(K::Metal), Vec3(s, 0, 0) - (d + e) * .4f, d * .22f + Vec3(.1f * s, 0, 0), e * .22f + Vec3(.1f * s, 0, 0),
                       e * .19f + Vec3(.06f * s, 0, 0), d * .19f + Vec3(.06f * s, 0, 0), kChrome);
            }
        }
        for (int i = 0; i < 5; ++i) {
            const float a = TWO_PI * (float)i / 5;
            beam(q.of(K::Metal), Vec3(.05f, .03f * std::cos(a), .03f * std::sin(a)), Vec3(.05f, .20f * std::cos(a), .20f * std::sin(a)), .024f,
                 kChrome);
        }
        rod(q.of(K::Metal), Vec3(.0f, 0, 0), Vec3(.09f, 0, 0), .06f, .05f, kToolRed, 9);
        wheel = m.add(std::move(q), 24);
    }
    {
        NyPart q;                                                  // the compressor's flywheel, axis z
        for (int i = 0; i < 16; ++i) {
            const float a = TWO_PI * (float)i / 16, b = TWO_PI * (float)(i + 1) / 16;
            beam(q.of(K::Metal), Vec3(.21f * std::cos(a), .21f * std::sin(a), 0), Vec3(.21f * std::cos(b), .21f * std::sin(b), 0), .022f,
                 kSteelDark * 1.4f);
        }
        for (int i = 0; i < 4; ++i) {
            const float a = HALF_PI * (float)i;
            beam(q.of(K::Metal), Vec3(), Vec3(.2f * std::cos(a), .2f * std::sin(a), 0), .016f, kSafety);
        }
        belt = m.add(std::move(q), 20);
    }
    {
        NyPart q;                                                  // hung from the hook: chain, sling, eight cylinders
        for (int i = 0; i < 12; ++i)
            rod(q.of(K::Brushed), Vec3(0, -.09f * (float)i, 0), Vec3(0, -.09f * (float)i - .08f, 0), .018f, .018f, i & 1 ? kSteel : kSteelDark * 1.5f,
                5);
        for (float e : { -1.0f, 1.0f }) beam(q.of(K::Brushed), Vec3(0, -1.08f, 0), Vec3(0, -1.42f, .28f * e), .010f, kSteel);
        engine(q.of(K::Metal), Vec3(0, -1.72f, 0), Vec3(1, 0, 0), Vec3(0, 0, 1));
        power = m.add(std::move(q), 30);
    }
    for (int k = 0; k < 2; ++k) {
        NyPart q;                                                  // the arc and a spray of drops; two of them, changed about
        Dice g(41u + (uint32_t)k);
        ball(q.glow, Vec3(), Vec3(.045f, .045f, .045f), Vec3(.75f, .88f, 1.0f), 4, 7);
        for (int i = 0; i < 26; ++i) {
            const float a = g.in(0, TWO_PI), r = g.in(.10f, .75f), y = .32f * r + .25f * g.in(-.4f, 1) - 1.0f * r * r;
            const Vec3 d(std::cos(a), 0, std::sin(a)), p = d * r + kUp * y;
            beam(q.glow, p, p + d * .05f - kUp * (.05f * (.3f + 2 * r)), .0045f, i % 3 ? Vec3(1.0f, .62f, .18f) : Vec3(1.0f, .86f, .5f));
        }
        spark[k] = m.add(std::move(q), 40, true);
    }
    const Vec3 fur(.34f, .20f, .10f);
    {
        NyPart q;
        ball(q.of(K::Plaster), Vec3(0, .15f, 0), Vec3(.20f, .14f, .30f), fur, 7, 12);
        ball(q.of(K::Plaster), Vec3(.03f, .13f, -.22f), Vec3(.18f, .13f, .17f), fur * .9f, 6, 10);
        for (float e : { -1.0f, 1.0f }) {
            rod(q.of(K::Plaster), Vec3(.09f * e, .05f, .22f), Vec3(.11f * e, .035f, .50f), .035f, .030f, fur * 1.1f, 7);
        }
        chest = m.add(std::move(q), 20);
    }
    {
        NyPart q;                                                  // his head, turned to whoever comes
        ball(q.of(K::Plaster), Vec3(), Vec3(.085f, .08f, .10f), fur * 1.05f, 6, 10);
        ball(q.of(K::Plaster), Vec3(0, -.025f, .115f), Vec3(.045f, .04f, .07f), fur * 1.5f, 5, 8);
        ball(q.of(K::Moulded), Vec3(0, -.01f, .185f), Vec3(.018f, .014f, .012f), kBlack, 3, 6);
        for (float e : { -1.0f, 1.0f }) {
            blob(q.of(K::Plaster), Vec3(.085f * e, .02f, -.01f), Vec3(.018f, 0, 0), Vec3(.015f * e, .07f, 0), Vec3(0, 0, .035f), fur * .6f, 4, 7);
            ball(q.of(K::Moulded), Vec3(.035f * e, .03f, .085f), Vec3(.011f, .012f, .010f), kBlack, 3, 5);
        }
        rod(q.of(K::Plaster), Vec3(0, -.05f, -.05f), Vec3(0, -.10f, -.13f), .065f, .08f, kToolRed, 9);
        head = m.add(std::move(q), 20);
    }
    {
        NyPart q;
        rod(q.of(K::Plaster), Vec3(), Vec3(0, .02f, -.16f), .025f, .020f, fur, 6);
        rod(q.of(K::Plaster), Vec3(0, .02f, -.16f), Vec3(.03f, .06f, -.27f), .020f, .010f, fur * .8f, 6);
        tail = m.add(std::move(q), 18);
    }

    m.each([=, &m](VenueNow& n) {
        // The lift: up, a long look, down, a cup of coffee.
        const float p = std::fmod(n.t, 70.0f), up = p < 12 ? ease(p / 12) : p < 40 ? 1 : p < 50 ? 1 - ease((p - 40) / 10) : 0;
        n.at(car_, kLifts[1].u, kFoot + 1.75f * up, kLifts[1].v, PI);
        const float turn = std::fmod(n.t, 16.0f), fast = turn < 9 ? std::min(1.0f, .4f * turn) : std::max(0.0f, 1 - .3f * (turn - 9));
        n.spun(wheel, 13.24f, kFoot + .80f, 29.2f, 0, fast * 14.0f * turn);
        {
            const float a = 9 * n.t;
            n.frame(belt, Vec3(0, std::sin(a), std::cos(a)), Vec3(0, std::cos(a), -std::sin(a)), Vec3(-1, 0, 0), Vec3(21.40f, kFoot + 1.13f, 24.0f));
        }
        n.spun(power, kHoist.x, 3.3f, kHoist.z, 2, .035f * std::sin(1.9f * n.t), .25f * std::sin(.4f * n.t));
        const float w = std::fmod(n.t, 11.0f);
        if (w < 6.5f && frac(n.t * 13) < .82f)
            n.at(spark[(int)whole(n.t * 21) & 1], kWeld.x + .06f * w - .2f, kWeld.y + .13f, kWeld.z, 2.4f * whole(n.t * 21),
                 .8f + .3f * frac(n.t * 7));
        const float br = 1 + .03f * std::sin(2.2f * n.t);
        n.frame(chest, Vec3(br, 0, 0), Vec3(0, br, 0), Vec3(0, 0, 1), Vec3(kDog.x, kFoot + .05f, kDog.z));
        const Vec3 to = n.eye - Vec3(kDog.x, kFoot + .3f, kDog.z);
        const float near_ = length(to),
                    want = near_ < 7 ? clampf(std::atan2(to.x, to.z), -1.2f, 1.2f) : .3f * std::sin(.3f * n.t);    // he looks at who comes near
        n.spun(head, kDog.x, kFoot + (near_ < 7 ? .37f : .24f), kDog.z + .30f, 0, near_ < 7 ? 0.0f : -.25f, want);
        n.at(tail, kDog.x + .03f, kFoot + .17f, kDog.z - .36f, (near_ < 5 ? .6f * std::sin(11 * n.t) : .08f * std::sin(n.t)));
        fanAt(m, n, 3.2f, 3.4f, 5.6f, 1.7f);
    });
}

} } // namespace pm::nyven
