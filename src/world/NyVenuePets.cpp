// NyVenuePets.cpp - Fin, Fur and Feather: puppies in one window, a parrot with opinions,
// hamsters going nowhere at speed, a dark blue room of fish behind, and at the back a
// parlour where a large dog is being washed against his will.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHigh = 3.8f, kShopB = 9.4f, kFishA = 9.75f, kFishB = 15.1f, kCareA = 15.45f;
const Vec3 kTealP(.07f, .33f, .34f), kSand(.60f, .47f, .29f), kCoral(.68f, .25f, .16f), kDeep(.035f, .08f, .16f), kStraw(.62f, .50f, .22f),
    kTan(.50f, .31f, .15f), kCream(.66f, .59f, .46f), kChoc(.18f, .09f, .05f);
// Tanks of the fish room: left wall two rows, back wall one great one.
const Tank kSide[4] = {
    { -2.3f, -.05f, .62f, 1.22f, .50f }, { .05f, 2.3f, .62f, 1.22f, .50f }, { -2.3f, -.05f, 1.52f, 2.10f, .50f }, { .05f, 2.3f, 1.52f, 2.10f, .50f }
};
const float kSideV = 12.4f;
const Tank kGreat{ -2.0f, 2.0f, .55f, 2.45f, .95f };
const Vec3 kGreatAt(4.0f, 0, kFishB);                              // stands on the back wall, looks to the front
const float kWheelV[3] = { 3.3f, 4.5f, 5.7f };                     // three hamster cages on the right wall
const Vec3 kPerch(7.0f, kFoot + 1.42f, 7.6f), kPen(2.3f, kFoot + .42f, 1.55f);

struct Coat { Vec3 body, mark; };
// A dog looking along n, standing on o. Size 1 is knee high; parts that move are left out when asked.
void dogAt(NyPart& q, const Vec3& o, const Vec3& r, const Vec3& n, float s, const Coat& c, bool sitting, bool tail) {
    Mesh& m = q.of(K::Plaster);
    const size_t from = m.verts.size();
    const Vec3 up = sitting ? normalize(kUp + n * .75f) : kUp, along = sitting ? normalize(n - kUp * .75f) : n;
    const Vec3 b = o + kUp * (s * (sitting ? .27f : .33f));
    blob(m, b, r * (.095f * s), up * (.10f * s), (sitting ? up : along) * (.20f * s), c.body, 7, 11);
    const Vec3 chest = b + n * (.13f * s) + kUp * (sitting ? .10f * s : .01f * s);
    blob(m, chest, r * (.10f * s), kUp * (.12f * s), n * (.10f * s), c.mark, 6, 10);
    for (float e : { -1.0f, 1.0f }) {
        rod(m, chest + r * (.055f * s * e) - kUp * (.05f * s), Vec3(chest.x, o.y + .03f * s, chest.z) + r * (.055f * s * e) + n * (.01f * s),
            .036f * s, .026f * s, c.body, 7);
        blob(m, Vec3(chest.x, o.y + .022f * s, chest.z) + r * (.055f * s * e) + n * (.03f * s), r * (.03f * s), kUp * (.022f * s), n * (.045f * s),
             c.mark, 4, 7);
        const Vec3 hip = b - n * (.13f * s) + r * (.07f * s * e) - kUp * (sitting ? .10f * s : 0.0f);
        blob(m, hip, r * (.045f * s), kUp * (.10f * s), n * (.08f * s), c.body, 5, 8);
        if (!sitting) rod(m, hip - kUp * (.05f * s), Vec3(hip.x, o.y + .03f * s, hip.z) - n * (.02f * s), .034f * s, .024f * s, c.body, 7);
        blob(m, Vec3(hip.x, o.y + .022f * s, hip.z) + n * ((sitting ? .09f : .01f) * s), r * (.03f * s), kUp * (.022f * s), n * (.05f * s), c.mark, 4,
             7);
    }
    const Vec3 h = chest + n * (.10f * s) + kUp * (.21f * s);
    rod(m, chest + kUp * (.04f * s), h, .075f * s, .06f * s, c.body, 9);
    blob(m, h, r * (.078f * s), kUp * (.075f * s), n * (.09f * s), c.body, 6, 10);
    blob(m, h + n * (.10f * s) - kUp * (.022f * s), r * (.042f * s), kUp * (.036f * s), n * (.065f * s), c.mark, 5, 8);
    smooth(m, from, .45f);
    ball(m, h + n * (.165f * s) - kUp * (.005f * s), Vec3(.016f, .013f, .016f) * s, kBlack, 3, 6);
    for (float e : { -1.0f, 1.0f }) {
        ball(m, h + n * (.078f * s) + r * (.036f * s * e) + kUp * (.022f * s), Vec3(.012f, .014f, .012f) * s, kBlack, 3, 6);
        blob(m, h + r * (.083f * s * e) - kUp * (.012f * s) - n * (.01f * s), r * (.016f * s), kUp * (.068f * s), n * (.038f * s), c.body * .7f, 4,
             7);
    }
    if (tail) {
        const Vec3 t = b - n * (.19f * s) - kUp * (sitting ? .08f * s : -.03f * s);
        rod(m, t, t - n * (.12f * s) + kUp * (.13f * s), .022f * s, .010f * s, c.body, 6);
    }
}
void catAsleep(NyPart& q, const Vec3& o, const Vec3& r, const Vec3& n, const Vec3& col) {
    Mesh& m = q.of(K::Plaster);
    const size_t from = m.verts.size();
    blob(m, o + kUp * .075f, r * .19f, kUp * .08f, n * .13f, col, 6, 12);
    blob(m, o + kUp * .075f + r * .15f + n * .08f, r * .065f, kUp * .055f, n * .06f, col * 1.1f, 5, 9);
    smooth(m, from, .4f);
    for (float e : { -.03f, .03f }) lathe(m, o + kUp * .115f + r * (.16f + e) + n * .07f, { { .018f, 0 }, { 0, .035f } }, col * .8f, 5);
    for (int i = 0; i < 7; ++i) {
        const float a = 2.6f + .28f * (float)i, b = a + .28f;
        rod(m, o + kUp * .035f + r * (.21f * std::cos(a)) + n * (.16f * std::sin(a) + .06f),
            o + kUp * .035f + r * (.21f * std::cos(b)) + n * (.16f * std::sin(b) + .06f), .026f, .024f, i % 2 ? col : col * .65f, 6);
    }
}
void cage(NyPart& q, const Face& f, float x0, float x1, float y0, float y1, float deep, const Vec3& tray) {       // wire on four sides, bars only
    Mesh& m = q.of(K::Metal);
    crate(q.of(K::Plaster), f, x0 - .02f, x1 + .02f, y0, y0 + .06f, .02f, deep + .02f, tray, 0);
    for (float d : { .03f, deep }) {
        for (int i = 0; i <= (int)((x1 - x0) / .07f); ++i) {
            const float x = x0 + (x1 - x0) * (float)i / (float)(int)((x1 - x0) / .07f);
            beam(m, f.at(x, y0 + .06f, d), f.at(x, y1, d), .0035f, kChrome);
        }
        beam(m, f.at(x0, y1, d), f.at(x1, y1, d), .008f, kChrome);
    }
    for (float x : { x0, x1 }) {
        for (int i = 1; i < 6; ++i) beam(m, f.at(x, y0 + .06f, deep * (float)i / 6), f.at(x, y1, deep * (float)i / 6), .0035f, kChrome);
        beam(m, f.at(x, y1, .03f), f.at(x, y1, deep), .008f, kChrome);
    }
    for (int i = 1; i < 6; ++i) beam(m, f.at(x0, y1, deep * (float)i / 6), f.at(x1, y1, deep * (float)i / 6), .0035f, kChrome);
}
void bagsOf(VenueHouse& w, const Face& f, float a, float b, uint32_t seed) {  // shelves: sacks below, tins above, toys on top
    const float x0 = std::min(a, b), x1 = std::max(a, b);
    Dice g(seed);
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    static const Vec3 col[6] = { { .60f, .10f, .08f }, { .08f, .30f, .50f }, { .66f, .48f, .06f },
                                 { .12f, .38f, .16f }, { .46f, .16f, .42f }, { .62f, .58f, .48f } };
    for (float y : { .08f, .85f, 1.35f, 1.80f }) crate(q.of(K::Wood), f, x0, x1, y, y + .035f, 0, y < .5f ? .5f : .36f, kSand, 0);
    for (float x : { x0 + .02f, x1 - .02f }) crate(q.of(K::Wood), f, x - .028f, x + .028f, 0, 2.2f, 0, .52f, kSand * .8f, kNoFoot);
    for (int i = 0; i < (int)((x1 - x0) / .42f); ++i) {
        const float x = x0 + .24f + .42f * (float)i;
        if (x > x1 - .2f) break;
        const Vec3 c = col[g.n(6)];
        crate(q.of(K::Plaster), f, x - .17f, x + .17f, .115f, .66f, .10f, .42f, c, kNoFoot);
        crate(q.of(K::Plaster), f, x - .18f, x + .18f, .66f, .74f, .24f, .28f, c * .8f, 0);
        panel(q.of(K::Paper), f, x - .10f, x + .10f, .32f, .52f, .425f, kPaper);
        blob(q.of(K::Plaster), f.at(x, .42f, .427f), f.r * .055f, kUp * .045f, f.n * .008f, c * .6f, 3, 8);
        for (int k = 0; k < 3; ++k) {
            const Vec3 t = f.at(x - .13f + .13f * (float)k, .885f, .2f), d = col[g.n(6)];
            rod(q.of(K::Metal), t, t + kUp * .12f, .052f, .052f, d, 9);
            if (g.chance(.7f)) rod(q.of(K::Metal), t + kUp * .125f, t + kUp * .24f, .052f, .052f, d, 9);
        }
        for (int k = 0; k < 2; ++k) {
            const Vec3 t = f.at(x - .09f + .19f * (float)k, 1.385f, .2f);
            if (g.chance(.5f))
                ball(q.of(K::Plaster), t + kUp * .06f, Vec3(.06f, .06f, .06f), col[g.n(6)], 5, 9);
            else {
                rod(q.of(K::Plaster), t + kUp * .03f - f.r * .06f, t + kUp * .03f + f.r * .06f, .018f, .018f, kCream, 6);
                for (float e : { -.06f, .06f })
                    for (float z : { -.015f, .015f })
                        ball(q.of(K::Plaster), t + kUp * .03f + f.r * e + f.n * z, Vec3(.022f, .022f, .022f), kCream, 3, 6);
            }
        }
        const Vec3 t = f.at(x, 1.835f, .19f);                       // baskets for sleeping in
        lathe(q.of(K::Wicker), t, { { .14f, 0 }, { .17f, .12f }, { .15f, .12f }, { .12f, .05f }, { 0, .05f } }, i & 1 ? kTan : kStraw, 11);
    }
    solidOn(w.s, f, x0, x1, 0, 2.2f, 0, .48f);
}
void shopFloor(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2);
    {   // the window pen: straw, a bowl, a blanket; the puppies are the mover's
        const Vec3 o = w.h.at(kPen.x, kFoot, kPen.z);
        const Face f = w.stand(kPen.x, kFoot, kPen.z, kToBack);
        NyPart& q = w.h.things.at(o);
        crate(q.of(K::Wood), f, -1.45f, 1.45f, 0, .40f, -.62f, .62f, kTealP * 1.2f, kNoFoot);
        facing(q.of(K::Plaster), kUp, f.at(-1.42f, .405f, -.60f), f.at(1.42f, .405f, -.60f), f.at(1.42f, .405f, .60f), f.at(-1.42f, .405f, .60f),
               kStraw);
        Dice g(3);
        for (int i = 0; i < 60; ++i) {
            const Vec3 p = f.at(g.in(-1.35f, 1.35f), .412f, g.in(-.54f, .54f)), d = Vec3(g.in(-1, 1), 0, g.in(-1, 1)) * .06f;
            beam(q.of(K::Plaster), p, p + d + kUp * .015f, .004f, kStraw * g.in(.8f, 1.4f));
        }
        for (float x : { -1.44f, 1.44f })
            for (float d : { -.61f, .61f }) crate(q.of(K::Chrome), f, x - .015f, x + .015f, .40f, .86f, d - .015f, d + .015f, kChrome, 0);
        for (float y : { .55f, .70f, .85f }) {
            beam(q.of(K::Chrome), f.at(-1.44f, y, .61f), f.at(1.44f, y, .61f), .008f, kChrome);
            for (float x : { -1.44f, 1.44f }) beam(q.of(K::Chrome), f.at(x, y, -.61f), f.at(x, y, .61f), .008f, kChrome);
        }
        lathe(q.of(K::Metal), f.at(1.05f, .41f, .2f), { { .13f, 0 }, { .10f, .05f }, { .085f, .05f }, { 0, .02f } }, kCoral, 11);
        dogAt(q, f.at(-1.05f, .41f, .25f), f.r, f.n * -1.0f, .62f, { kCream, kPaper }, true, true);
        solidOn(w.s, f, -1.46f, 1.46f, 0, .88f, -.63f, .63f);
        w.person(f, 0, 1.05f, Act::Look, "not going to buy one, just looking", true);
        look(w, f, .8f, .95f, "The small one has already chosen you");
        signOver(w, shifted(f, 0, .63f), 0, .14f, .13f, "FREE TO GOOD HOMES", kPaper, kCoral);
    }
    for (int i = 0; i < 3; ++i) {                                  // hamsters: cage, sawdust, bottle, little house; wheels are the mover's
        const Face f = shifted(r, w.x(room, 1, kWheelV[i]), .05f);
        NyPart& q = w.thing(f);
        crate(q.of(K::Wood), f, -.52f, .52f, 0, .80f, 0, .56f, kSand, kNoFoot);
        cage(q, shifted(f, 0, .03f, .80f), -.46f, .46f, 0, .56f, .48f, i & 1 ? kCoral : kTealP);
        for (int k = 0; k < 6; ++k)
            blob(q.of(K::Plaster), f.at(-.34f + .13f * (float)k, .87f, .20f + .06f * (float)(k % 3)), f.r * .11f, kUp * .03f, f.n * .10f,
                 kCream * .95f, 3, 7);
        crate(q.of(K::Wood), f, .20f, .38f, .86f, .98f, .10f, .28f, kTan, 0);
        rod(q.of(K::Plaster), f.at(-.38f, 1.02f, .52f), f.at(-.38f, 1.20f, .52f), .028f, .028f, Vec3(.35f, .5f, .6f), 8);
        solidOn(w.s, f, -.52f, .52f, 0, 1.4f, 0, .56f);
        if (i == 1) {
            w.person(f, 0, 1.1f, Act::Look, "counting the turns of a wheel", true);
            look(w, f, .5f, 1.0f, "He has run to the sea and back since Tuesday");
        }
    }
    {   // the parrot's stand, which nobody is allowed to lean on; bird cages from the ceiling
        const Vec3 o = w.h.at(kPerch.x, kFoot, kPerch.z);
        Mesh& m = w.of3(o, K::Metal);
        rod(m, o, o + kUp * .03f, .24f, .22f, kBrass, 14);
        rod(m, o + kUp * .03f, o + kUp * 1.38f, .022f, .018f, kBrass, 8);
        rod(w.of3(o, K::Wood), o + kUp * 1.38f - w.s.plan.r * .32f, o + kUp * 1.38f + w.s.plan.r * .32f, .020f, .020f, kTan, 8);
        for (float e : { -.32f, .32f })
            lathe(m, o + kUp * 1.40f + w.s.plan.r * e, { { .03f, 0 }, { .055f, .05f }, { .045f, .05f }, { 0, .02f } }, kBrass, 9);
        w.s.solid(kPerch.x - .2f, kPerch.x + .2f, kFoot, kFoot + 1.4f, kPerch.z - .2f, kPerch.z + .2f, Surface::Metal);
        w.person(kPerch.x - 1.0f, kFoot, kPerch.z - .3f, kToRight, Act::Look, "being corrected by a parrot");
        for (int i = 0; i < 3; ++i) {
            const Vec3 c = w.h.at(3.0f + 1.7f * (float)i, 2.35f, 5.2f + .5f * (float)(i % 2));
            Mesh& k = w.of3(c, K::Metal);
            rod(k, c, c + kUp * .04f, .20f, .20f, kBrass, 14);
            for (int s = 0; s < 14; ++s) {
                const float a = TWO_PI * (float)s / 14;
                const Vec3 d(std::cos(a), 0, std::sin(a));
                beam(k, c + d * .19f + kUp * .04f, c + d * .19f + kUp * .36f, .0035f, kBrass);
                beam(k, c + d * .19f + kUp * .36f, c + d * .02f + kUp * .52f, .0035f, kBrass);
            }
            beam(k, c + kUp * .52f, w.h.at(3.0f + 1.7f * (float)i, kHigh, 5.2f + .5f * (float)(i % 2)), .006f, kBrass);
            rod(w.of3(c, K::Wood), c + kUp * .17f - w.s.plan.r * .17f, c + kUp * .17f + w.s.plan.r * .17f, .008f, .008f, kTan, 6);
        }
    }
    bagsOf(w, shifted(l, 0, .05f), w.x(room, 3, 8.9f), w.x(room, 3, 3.0f), 11);
    {   // an island of beds with the shop's own cat in the most expensive
        const Face f = w.stand(4.1f, kFoot, 4.6f, kToFront);
        buffet(w, f, -.9f, .9f, .62f, .9f, K::Wood, kSand, kTealP * 1.4f, 3);
        for (int i = 0; i < 2; ++i)
            lathe(w.thing(f).of(K::Plaster), f.at(-.45f + .9f * (float)i, .62f, -.45f),
                  { { .33f, 0 }, { .40f, .08f }, { .36f, .15f }, { .27f, .10f }, { 0, .08f } }, i ? kCoral : kCream, 14);
        catAsleep(w.thing(f), f.at(.45f, .71f, -.45f), f.r, f.n, kTan * 1.3f);
        look(w, f, .3f, .85f, "Not for sale. He has made that clear");
    }
    const Face c = w.stand(3.6f, kFoot, 7.4f, kToFront);           // the till
    buffet(w, c, -1.0f, 1.0f, 1.0f, .55f, K::Wood, kTealP * 1.3f, kSand, 3);
    till(w.thing(c), turnedBack(c), -.55f, 1.0f, .28f);
    w.person(c, 0, -.85f, Act::Work, "with a chick asleep in his breast pocket");
    serve(w, c, .1f, .8f, NyUse::Work, kFinds, "A hamster is out. Find him before the cat does");
    w.person(c, .7f, .9f, Act::Stand, "a boy with a jar and a tadpole", true);

    signOver(w, b, w.x(room, 2, 7.6f), 2.75f, .16f, "TO THE DEEP", kDeep * 2, kNeonCyan, true);
    for (float v : { 2.4f, 6.6f }) for (float u : { 2.8f, 7.4f }) globe(w, u, kHigh, v, .17f, 58, .35f);
}
void fishRoom(VenueHouse& w, int room) {
    const Face f = w.stand(.4f + .05f, kFoot, kSideV, kToRight), g = w.stand(kGreatAt.x, kFoot, kGreatAt.z - .05f, kToFront), r = w.wallOf(room, 1);
    const Vec3 water[4] = { { .05f, .34f, .55f }, { .06f, .42f, .46f }, { .10f, .28f, .60f }, { .05f, .36f, .40f } };
    for (int i = 0; i < 4; ++i) aquarium(w, f, kSide[i], 120u + (uint32_t)i, water[i], i < 2);
    for (float x : { -2.36f, 0.0f, 2.36f }) crate(w.thing(f).of(K::Enamel), f, x - .025f, x + .025f, 1.33f, 1.46f, .06f, .46f, kBlack * 1.6f, 0);
    aquarium(w, g, kGreat, 140, Vec3(.03f, .30f, .62f), true);
    {   // in the great one a castle and the wreck of a very small ship
        const Vec3 o = g.at(-1.0f, .60f, .5f);
        Mesh& m = w.of3(o, K::Stone);
        for (int i = 0; i < 3; ++i) {
            const Vec3 p = o + g.r * (.26f * (float)i);
            const float h = i == 1 ? .75f : .48f;
            rod(m, p, p + kUp * h, .11f, .10f, kSand * 1.1f, 9);
            lathe(m, p + kUp * h, { { .14f, 0 }, { 0, .20f } }, kCoral, 9);
            panel(w.of3(o, K::Moulded), { p, g.r, g.n, 0 }, -.03f, .03f, .15f, .30f, .112f, kBlack);
        }
        const Vec3 s = g.at(1.1f, .72f, .5f);
        blob(w.of3(s, K::Wood), s, g.r * .42f + kUp * .10f, kUp * .13f, g.n * .15f, kTan * .8f, 5, 10);
        beam(w.of3(s, K::Wood), s, s + kUp * .75f + g.r * .25f, .018f, kTan);
        beam(w.of3(s, K::Wood), s + kUp * .45f + g.r * .02f, s + kUp * .38f + g.r * .32f, .012f, kTan);
    }
    w.person(g, .3f, 1.9f, Act::Look, "with her mouth open, like them", true);
    w.person(g, -1.1f, 1.9f, Act::Look, "a father explaining sharks wrongly", true);
    w.person(f, .8f, 1.25f, Act::Work, "feeding them with two fingers", true);
    look(w, g, .9f, 1.8f, "Something looked back");
    bench(w, w.stand(4.0f, kFoot, 11.1f, kToBack), -.9f, .9f, kTealP, false);
    sit(w, w.stand(4.0f, kFoot, 11.1f, kToBack), .4f, .72f, "The quietest bench in the city");
    for (int i = 0; i < 4; ++i) {                                  // lizards in lit boxes on the other wall
        const Face c = shifted(r, w.x(room, 1, 11.0f + .95f * (float)i), .03f);
        NyPart& q = w.thing(c);
        crate(q.of(K::Wood), c, -.42f, .42f, 0, .85f, 0, .42f, kDeep * 3, kNoFoot);
        for (float x : { -.42f, .39f }) crate(q.of(K::Wood), c, x, x + .03f, .85f, 1.45f, 0, .42f, kSand, 0);
        crate(q.of(K::Wood), c, -.42f, .42f, 1.45f, 1.50f, 0, .42f, kSand, 0);
        panel(q.glow, c, -.39f, .39f, .86f, 1.45f, .012f, i & 1 ? Vec3(.75f, .40f, .14f) : Vec3(.45f, .55f, .20f));
        facing(q.of(K::Wicker), kUp, c.at(-.39f, .862f, .015f), c.at(.39f, .862f, .015f), c.at(.39f, .862f, .41f), c.at(-.39f, .862f, .41f), kStraw);
        ball(q.of(K::Granite), c.at(.18f, .89f, .2f), Vec3(.13f, .09f, .10f), kGranite, 4, 8);
        const Vec3 p = c.at(-.10f, .90f, .24f);
        const Vec3 skin = i & 1 ? kCoral : Vec3(.16f, .42f, .10f);
        blob(q.of(K::Plaster), p, c.r * .10f, kUp * .022f, c.n * .032f, skin, 4, 8);
        blob(q.of(K::Plaster), p + c.r * .12f + kUp * .02f, c.r * .038f, kUp * .02f, c.n * .024f, skin, 4, 7);
        rod(q.of(K::Plaster), p - c.r * .08f, p - c.r * .24f + c.n * .05f - kUp * .015f, .016f, .005f, skin, 6);
        for (float e : { -.05f, .06f })
            for (float z : { -.05f, .05f }) beam(q.of(K::Plaster), p + c.r * e, p + c.r * (e + .02f) + c.n * z - kUp * .03f, .007f, skin * .8f);
        solidOn(w.s, c, -.42f, .42f, 0, 1.5f, 0, .42f);
    }
    w.h.lamp(w.h.at(4.0f, 1.8f, 13.4f), 34, 5, Vec3(.25f, .6f, 1.0f));
    w.h.lamp(w.h.at(1.6f, 1.6f, 12.4f), 26, 4.5f, Vec3(.25f, .7f, 1.0f));
    w.h.lamp(w.h.at(8.6f, 1.7f, 12.4f), 24, 4, Vec3(1.0f, .7f, .35f));
}
void parlour(VenueHouse& w, int room) {
    const Face b = w.wallOf(room, 2), r = w.wallOf(room, 1), l = w.wallOf(room, 3);
    const Face t = shifted(b, w.x(room, 2, 3.2f), .9f);            // the tub, a wet dog in it up to his pride
    bathtub(w, t, -.85f, .85f);
    dogAt(w.thing(t), t.at(-.1f, .34f, .34f), t.n * -1.0f, t.r, 1.55f, { kTan * .75f, kCream }, false, false);
    Dice g(9);
    for (int i = 0; i < 26; ++i)
        ball(w.thing(t).of(K::Plaster), t.at(g.in(-.68f, .68f), g.in(.52f, .62f), g.in(.12f, .60f)), Vec3(1, 1, 1) * g.in(.035f, .08f),
             kPaper * 1.05f, 3, 6);
    for (int i = 0; i < 3; ++i)
        ball(w.thing(t).of(K::Paper), t.at(.33f + .05f * (float)i, 1.10f + .02f * (float)(i % 2), .33f), Vec3(.06f, .05f, .06f), kPaper * 1.05f, 4,
             7);
    w.person(t, .1f, 1.15f, Act::Work, "wetter than the dog", true);
    w.person(t, -1.3f, .5f, Act::Look, "the owner, saying good boy, good boy");
    const Face c = w.stand(6.4f, kFoot, 18.2f, kToFront);          // the clipping table with a poodle half done
    crate(w.thing(c).of(K::Metal), c, -.6f, .6f, .82f, .88f, -.32f, .32f, kTealP * 1.5f, 0);
    rod(w.thing(c).of(K::Chrome), c.at(0, .05f, 0), c.at(0, .82f, 0), .07f, .05f, kChrome, 9);
    rod(w.thing(c).of(K::Metal), c.at(0, 0, 0), c.at(0, .05f, 0), .32f, .30f, kSteelDark * 2, 14);
    solidOn(w.s, c, -.6f, .6f, 0, .88f, -.32f, .32f);
    dogAt(w.thing(c), c.at(-.05f, .88f, 0), c.n * -1.0f, c.r, 1.2f, { kPaper, kPaper * .9f }, false, false);
    for (int i = 0; i < 9; ++i)
        ball(w.thing(c).of(K::Plaster), c.at(.12f + .05f * (float)(i % 3), 1.38f + .05f * (float)(i / 3), -.05f + .05f * (float)(i % 2)),
             Vec3(.06f, .055f, .06f), kPaper, 4, 7);
    for (float x : { -.22f, .10f })
        for (float d : { -.07f, .07f }) ball(w.thing(c).of(K::Paper), c.at(x, .95f, d), Vec3(.055f, .045f, .055f), kPaper, 4, 7);
    beam(w.thing(c).of(K::Chrome), c.at(.56f, .88f, -.25f), c.at(.56f, 1.9f, -.25f), .014f, kChrome);
    beam(w.thing(c).of(K::Chrome), c.at(.56f, 1.9f, -.25f), c.at(.2f, 1.9f, -.1f), .012f, kChrome);
    beam(w.thing(c).of(K::Metal), c.at(.2f, 1.9f, -.1f), c.at(.16f, 1.44f, 0), .006f, kCoral);
    w.person(c, 0, -.85f, Act::Work, "making a cloud into a poodle");
    for (int i = 0; i < 40; ++i)
        ball(w.thing(c).of(K::Paper), c.at(g.in(-1.1f, 1.1f), .012f, g.in(-1.0f, 1.0f)), Vec3(.035f, .014f, .03f), kPaper * .95f, 2, 5);
    const Face k = shifted(r, w.x(room, 1, 18.4f), .05f);          // kennels two high: who is being fetched at five
    for (int i = 0; i < 3; ++i) for (int y = 0; y < 2; ++y) {
        const Face p = shifted(k, -1.0f + .95f * (float)i, 0, .10f + .92f * (float)y);
        NyPart& q = w.thing(p);
        for (float x : { -.45f, .43f }) crate(q.of(K::Wood), p, x, x + .02f, 0, .88f, 0, .72f, kSand, 0);
        crate(q.of(K::Wood), p, -.45f, .45f, .88f, .91f, 0, .72f, kSand * .9f, 0);
        crate(q.of(K::Wood), p, -.43f, .43f, -.02f, .02f, 0, .71f, kSand * .9f, 0);
        for (int s = 0; s < 9; ++s)
            beam(q.of(K::Chrome), p.at(-.40f + .10f * (float)s, .02f, .70f), p.at(-.40f + .10f * (float)s, .88f, .70f), .006f, kChrome);
        if ((i + y) % 2 == 0)
            dogAt(q, p.at(0, .02f, .28f), p.r, p.n, .78f + .12f * (float)i,
                  { i == 0   ? kChoc
                    : i == 1 ? kTan
                             : kCream * .8f,
                    i == 1 ? kPaper : kTan },
                  true, false);
        else if (i == 1) catAsleep(q, p.at(0, .02f, .32f), p.r, p.n, kBlack * 2);
    }
    solidOn(w.s, k, -1.46f, 1.36f, 0, 1.95f, 0, .74f);
    cabinets(w, shifted(l, 0, .05f), w.x(room, 3, 17.9f), 2, kTealP * 2);
    for (int y = 0; y < 2; ++y) {                                  // soap for every kind of coat, and the champions, all of them his mother's
        const float x0 = w.x(room, 2, 5.2f), y0 = 1.75f + .42f * (float)y;
        crate(w.h.things.at(b.at(x0 + 1.4f, 0, 0)).of(K::Wood), b, x0, x0 + 3.0f, y0, y0 + .03f, .06f, .28f, kSand, 0);
        for (int i = 0; i < 19; ++i) {
            const Vec3 p = b.at(x0 + .12f + .152f * (float)i, y0 + .03f, .16f);
            const Vec3 col = (i / 3 + y) % 4 == 0 ? kCoral : (i / 3 + y) % 4 == 1 ? kStraw : (i / 3 + y) % 4 == 2 ? kTealP * 1.6f : kPaper;
            lathe(w.of3(p, K::Plaster), p, { { .042f, 0 }, { .042f, .14f }, { .016f, .17f }, { .016f, .21f }, { 0, .21f } }, col, 8);
        }
    }
    for (int i = 0; i < 3; ++i)
        painting(w.h, l, w.x(room, 3, 16.4f + 1.35f * (float)i), 1.95f, .9f, .75f, i == 1 ? Picture::Portrait : Picture::Discs, kBrass);
    {   // a blower on wheels, its hose lying where it was dropped
        const Vec3 o = w.h.at(4.9f, kFoot, 17.0f);
        lathe(w.of3(o, K::Metal), o + kUp * .10f, { { .16f, 0 }, { .20f, .04f }, { .20f, .42f }, { .12f, .52f }, { 0, .53f } }, kCoral, 13);
        for (int i = 0; i < 4; ++i)
            ball(w.of3(o, K::Plaster), o + Vec3(.15f * std::cos(HALF_PI * (float)i), .05f, .15f * std::sin(HALF_PI * (float)i)),
                 Vec3(.05f, .05f, .05f), kRubber, 3, 6);
        Vec3 a = o + kUp * .50f;
        for (int i = 1; i <= 14; ++i) {
            const float h = (float)i / 14;
            const Vec3 e = o + Vec3(.12f + 1.2f * h, std::max(.04f, .50f - 1.5f * h) + (h > .9f ? .02f : 0.0f), .28f * std::sin(7 * h));
            rod(w.of3(o, K::Plaster), a, e, .035f, .035f, kSlate, 7);
            a = e;
        }
        w.s.solid(4.7f, 5.1f, kFoot, kFoot + .6f, 16.8f, 17.2f, Surface::Metal);
    }
    look(w, k, 0, 1.45f, "Row two is dreaming about row one");
    for (float u : { 3.4f, 6.8f }) tubes(w, u, kHigh, 18.0f, 1.8f, true, 78);
    extinguisher(w, r, w.x(room, 1, 15.9f));
}
void bird(NyPart& q, const Vec3& body, const Vec3& wing, const Vec3& cheek, float eye) {   // on its perch at the origin, looking along -z
    Mesh& m = q.of(K::Plaster);
    const size_t from = m.verts.size();
    blob(m, Vec3(0, .10f, 0), Vec3(.052f, 0, 0), Vec3(0, .11f, .035f), Vec3(0, -.02f, .055f), body, 7, 10);
    blob(m, Vec3(0, .235f, -.035f), Vec3(.044f, 0, 0), Vec3(0, .046f, 0), Vec3(0, 0, .050f), body, 6, 9);
    smooth(m, from, .4f);
    for (float e : { -1.0f, 1.0f }) {
        blob(m, Vec3(.050f * e, .09f, .02f), Vec3(.014f, 0, 0), Vec3(0, .095f, .03f), Vec3(0, -.015f, .042f), wing, 5, 8);
        ball(m, Vec3(.036f * e, .240f, -.05f), Vec3(.014f, .018f, .02f), cheek, 3, 6);
        ball(m, Vec3(.046f * e, .245f, -.052f), Vec3(.8f, 1, 1) * eye, kBlack, 2, 4);
        beam(m, Vec3(.02f * e, .02f, 0), Vec3(.02f * e, -.015f, -.01f), .008f, kSlate);
    }
    lathe(m, Vec3(0, .205f, -.095f), { { 0, 0 }, { .014f, .018f }, { .020f, .04f }, { 0, .055f } }, kBlack * 2, 6);
    for (int i = 0; i < 3; ++i)
        blob(m, Vec3(-.014f + .014f * (float)i, -.10f, .06f), Vec3(.012f, 0, 0), Vec3(0, .13f, -.03f), Vec3(0, .002f, .008f), i == 1 ? wing : cheek,
             3, 6);
}
}

void petShop(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::PetShop, out, plan, 781, 18, 34);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 11.2f, .4f, D }, K::Brick, kBrickDark, .8f);
    w.base(house, K::Wood, kTealP * 1.2f, 4.1f);
    Finish shop = finish(kCream, 1.0f, kTealP * 1.8f, Ground::Checks, kCream, kTealP * 1.25f);
    shop.dress.crown = .1f; shop.dress.dadoSkin = K::Plaster; shop.grain = .45f;
    Finish deep = finish(kDeep * 1.6f, 0, kDeep, Ground::Carpet, kDeep * 1.6f, kDeep * 1.3f);
    deep.dress.crown = 0; deep.ceiling = kDeep;
    Finish care = finish(kTealP * 1.5f, 1.5f, kPaper, Ground::Tiles, kPaper * .95f, kTealP * 1.7f);
    care.dress.dadoSkin = K::Stone; care.dress.crown = 0; care.grain = .3f;
    const int a = w.space({ .4f, R, kFoot, kHigh, .8f, kShopB }, shop, "Fin, Fur and Feather", .24f, .4f);
    const int f = w.space({ .4f, R, kFoot, kHigh, kFishA, kFishB }, deep, "Fin, Fur and Feather, the fish", .10f, .8f);
    const int c = w.space({ .4f, R, kFoot, kHigh, kCareA, D - .4f }, care, "Fin, Fur and Feather, the parlour", .26f, .5f);
    w.entrance(house, a, 0, 4.6f, 6.2f, 2.5f, kTealP * 1.5f);
    w.glass(a, 0, .8f, 4.0f, .5f, 3.1f, 1, 1, kTealP * 1.5f);
    w.glass(a, 0, 6.8f, 10.0f, .8f, 3.1f, 1, 1, kTealP * 1.5f);
    w.door(a, 2, 6.8f, 8.4f, 2.4f, kTealP * 1.5f);
    w.door(f, 2, 7.0f, 8.2f, 2.3f, kTealP * 1.5f);
    for (int k = 0; k < 2; ++k) w.windows(house, 0, .7f, W - .7f, 3, 1.5f, 5.0f + 3.0f * (float)k, 7.1f + 3.0f * (float)k, 2, 2, kPaper, kLimeDark);
    w.raise();

    const Face o = w.outer(house, 0);
    NyPart& q = w.s.fine.at(o.at(5.4f, 0, 0));
    course(w, o, 0, W, 4.1f, .25f, .3f, kTealP * 1.5f);
    course(w, o, 0, W, 10.5f, .6f, .5f, kLimeDark);
    named(q.of(K::Metal), o, .5f * W, 3.36f, .46f, 9.6f, "FIN FUR AND FEATHER", .06f, kStraw * 1.3f);
    awning(w, o, .5f, W - .5f, 3.28f, 1.3f, .4f, kCoral, kCream, 13);
    {   // a fish as long as a car, hung out over the door
        const Vec3 h = o.at(.5f * W, 7.55f, .95f);
        Mesh& m = q.of(K::Metal);
        blob(m, h, o.r * 1.25f, kUp * .55f, o.n * .26f, kCoral * 1.2f, 9, 18);
        for (float e : { 1.0f, -1.0f }) {
            tri(m, o.n * e, h - o.r * 1.05f, h - o.r * 1.85f + kUp * .6f, h - o.r * 1.6f, kCoral);
            tri(m, o.n * e, h - o.r * 1.05f, h - o.r * 1.6f, h - o.r * 1.85f - kUp * .6f, kCoral);
            tri(m, o.n * e, h + o.r * .5f + kUp * .45f, h - o.r * .5f + kUp * .95f, h - o.r * .6f + kUp * .40f, kCoral * .85f);
            rod(m, h + o.r * .85f + kUp * .12f + o.n * (.17f * e), h + o.r * .85f + kUp * .12f + o.n * (.22f * e), .10f, .09f, kPaper, 11);
            rod(m, h + o.r * .85f + kUp * .12f + o.n * (.22f * e), h + o.r * .85f + kUp * .12f + o.n * (.24f * e), .045f, .04f, kBlack, 9);
            for (int i = 0; i < 3; ++i)
                beam(q.glow, h + o.r * (.35f - .4f * (float)i) + kUp * .38f + o.n * (.21f * e),
                     h + o.r * (.30f - .4f * (float)i) - kUp * .38f + o.n * (.21f * e), .018f, kNeonCyan);
        }
        for (float x : { -.6f, .6f }) beam(m, h + o.r * x + kUp * .45f, o.at(.5f * W + x, 8.9f, 0), .02f, kIron);
    }
    w.s.lamp(o.at(5.4f, 2.7f, .8f), 60, 7);
    w.person(o, 2.3f, .9f, Act::Look, "a child with both hands on the glass", true);
    w.person(o, 8.4f, .9f, Act::Stand, "outside, holding four leads");
    shopFloor(w, a);
    fishRoom(w, f);
    parlour(w, c);
    w.label("Fin, Fur and Feather", .5f * W, 11);
}

void petShopMoves(VenueMoves& m) {
    int pup[3], wheel, runner, parrot, wing, finch[2], tail;
    const Coat coat[3] = { { kTan, kCream }, { kChoc, kTan }, { kCream, kPaper } };
    for (int i = 0; i < 3; ++i) {
        NyPart q;
        dogAt(q, Vec3(), Vec3(1, 0, 0), Vec3(0, 0, 1), .60f, coat[i], false, true);
        pup[i] = m.add(std::move(q), 24);
    }
    {
        NyPart q;
        for (int i = 0; i < 18; ++i) {
            const float a = TWO_PI * (float)i / 18, b = TWO_PI * (float)(i + 1) / 18;
            const Vec3 d(0, std::sin(a), std::cos(a)), e(0, std::sin(b), std::cos(b));
            for (float x : { -.045f, .045f }) beam(q.of(K::Chrome), d * .15f + Vec3(x, 0, 0), e * .15f + Vec3(x, 0, 0), .004f, kChrome);
            beam(q.of(K::Chrome), d * .15f + Vec3(-.045f, 0, 0), d * .15f + Vec3(.045f, 0, 0), .004f, kChrome);
            if (i % 6 == 0) beam(q.of(K::Metal), Vec3(-.045f, 0, 0), d * .15f + Vec3(-.045f, 0, 0), .005f, kCoral);
        }
        wheel = m.add(std::move(q), 10);
    }
    {
        NyPart q;
        Mesh& c = q.of(K::Plaster);
        blob(c, Vec3(0, .035f, 0), Vec3(.030f, 0, 0), Vec3(0, .030f, 0), Vec3(0, 0, .048f), kStraw, 5, 9);
        blob(c, Vec3(0, .042f, .05f), Vec3(.022f, 0, 0), Vec3(0, .021f, 0), Vec3(0, 0, .024f), kCream, 4, 8);
        for (float e : { -.016f, .016f }) {
            ball(c, Vec3(e, .062f, .045f), Vec3(.008f, .009f, .005f), kCoral, 3, 5);
            ball(c, Vec3(e, .047f, .064f), Vec3(.0065f, .0065f, .0065f), kBlack, 2, 4);
            ball(c, Vec3(e, .008f, .025f), Vec3(.007f, .008f, .012f), kCream, 3, 5);
        }
        runner = m.add(std::move(q), 10);
    }
    { NyPart q; bird(q, Vec3(.62f, .07f, .05f), Vec3(.06f, .22f, .55f), Vec3(.70f, .55f, .08f), .011f); parrot = m.add(std::move(q), 20); }
    {
        NyPart q;
        for (float s : { 1.0f, -1.0f }) {
            facing(q.of(K::Plaster), kUp * s, Vec3(0, .002f * s, -.05f), Vec3(.17f, .002f * s, -.06f), Vec3(.26f, .002f * s, .03f),
                   Vec3(0, .002f * s, .07f), Vec3(.06f, .22f, .55f));
            facing(q.of(K::Plaster), kUp * s, Vec3(0, .004f * s, -.05f), Vec3(.15f, .004f * s, -.055f), Vec3(.17f, .004f * s, -.02f),
                   Vec3(0, .004f * s, 0), Vec3(.68f, .52f, .08f));
        }
        wing = m.add(std::move(q), 20);
    }
    for (int i = 0; i < 2; ++i) {
        NyPart q;
        bird(q, i ? Vec3(.66f, .55f, .10f) : Vec3(.20f, .50f, .22f), i ? kPaper : kTealP, i ? kCoral : kStraw, .020f);
        finch[i] = m.add(std::move(q), 16);
    }
    {
        NyPart q;
        rod(q.of(K::Plaster), Vec3(), Vec3(0, .20f, -.17f), .034f, .016f, kTan * .75f, 7);
        ball(q.of(K::Paper), Vec3(0, .20f, -.17f), Vec3(.03f, .03f, .03f), kPaper, 4, 7);
        tail = m.add(std::move(q), 16);
    }
    m.each([=, &m](VenueNow& n) {
        for (int i = 0; i < 3; ++i) {                              // the puppies: a run round the pen, a heap, a run again
            const float t = .55f * n.t + 2.1f * (float)i, run = ease((std::sin(.23f * n.t + .5f * (float)i) + .3f) / .5f),
                        a = t + .5f * std::sin(.9f * t);
            const float u = kPen.x + run * .85f * std::cos(a) + (1 - run) * (-.2f + .28f * (float)i),
                        v = kPen.z + run * .30f * std::sin(a) + (1 - run) * .08f * (float)(i % 2);
            const float hop = run * .045f * std::fabs(std::sin(9 * t)),
                        look_ = run > .3f ? std::atan2(-.85f * std::sin(a), .30f * std::cos(a)) : PI + .4f * std::sin(1.3f * n.t + (float)i);
            n.spun(pup[i], u, kPen.y - .01f + hop, v, 0, run * .16f * std::sin(9 * t), look_);
        }
        for (int i = 0; i < 3; ++i) {                              // hamsters: each runs, stops to think, runs
            const float s = n.t + 7.0f * (float)i, u = 10.4f - .05f - .30f, y = kFoot + .86f + .19f, go = std::sin(.5f * s) > -.4f ? 1.0f : 0.0f;
            n.spun(wheel, u, y, kWheelV[i] + .02f, 0, go * std::fmod(6.5f * s, TWO_PI));
            n.spun(runner, u, y - .142f + go * .006f * std::sin(26 * s), kWheelV[i] + .02f, 0, go * -.12f);
        }
        const float say = std::sin(.7f * n.t),
                    flap = ease((std::sin(.31f * n.t) - .8f) / .1f);    // the parrot bows, sidles, and now and then lets go with his wings
        const float pu = kPerch.x + .12f * std::sin(.4f * n.t), bow = .35f * std::max(0.0f, say) * std::sin(4.2f * n.t);
        n.spun(parrot, pu, kPerch.y, kPerch.z, 0, bow, .5f * std::sin(.27f * n.t));
        for (float yaw : { 0.0f, PI }) if (flap > .05f) n.spun(wing, pu, kPerch.y + .16f, kPerch.z + .01f, 2, flap * .9f * std::sin(17 * n.t), yaw);
        for (int i = 0; i < 3; ++i)
            for (int k = 0; k < 2; ++k) {
                const float h = whole(.8f * n.t + .37f * (float)(i * 2 + k)), p = frac(.8f * n.t + .37f * (float)(i * 2 + k)),
                            hop = .04f * std::max(0.0f, std::sin(PI * std::min(1.0f, 5 * p)));
                n.at(finch[(i + k) % 2], 3.0f + 1.7f * (float)i + (k ? .08f : -.08f), 2.35f + .185f + hop, 5.2f + .5f * (float)(i % 2),
                     2.2f * spread((uint32_t)h + (uint32_t)(i * 7 + k)) - 1.1f, .48f);
            }
        if (n.eye.z < 7) return;
        for (int i = 0; i < 4; ++i) swim(m, n, { .45f, kFoot, kSideV, kToRight, kSide[i] }, i == 1 ? 9 : 6, i == 1 ? .10f : .16f, 200u + (uint32_t)i);
        swim(m, n, { kGreatAt.x, kFoot, kGreatAt.z - .05f, kToFront, kGreat }, 11, .30f, 210);
        n.at(tail, 3.62f, kFoot + .34f + .62f, 19.36f, -HALF_PI + .5f * std::sin(11 * n.t) * ease(std::sin(.5f * n.t) + .3f));
    });
}

} } // namespace pm::nyven
