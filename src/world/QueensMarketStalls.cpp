// QueensMarketStalls.cpp - one stall: a counter, a striped roof, a name, and one of
// eighteen ways to make a living on 3.7 metres of asphalt.
#include "QueensMarketKit.h"

namespace pm { namespace queenspart { namespace lanterns { namespace {
struct Sort { const char* names[3]; const char* menu; int cloth; };
const Sort kSorts[(int)Ware::Count] = {
    { { "SMOKY JOE SKEWERS", "XINJIANG CUMIN LAMB", "ANTICUCHOS TITO" }, "3 FOR 5", 0 },
    { { "PLEATS", "AUNTIE LIN DUMPLINGS", "MANTY HOUSE" }, "8 PCS 6", 1 },
    { { "MASA DORADA", "CORN CAKE LADY", "LAS CACHAPAS" }, "QUESO", 1 },
    { { "GREEN CANE", "JUGO DE CANA", "SUGAR PRESS" }, "FRESH", 10 },
    { { "TEN CENT NOODLE", "BOAT NOODLES", "LAKSA LAKSA" }, "HOT", 5 },
    { { "MOMO MOMO", "SUMMIT MOMO", "YAK AND CHILI" }, "SPICY", 3 },
    { { "SNOW MOUNTAIN", "RASPADO POLAR", "HALO HALO" }, "ICE 4", 11 },
    { { "THE SPIT", "AL PASTOR DON PEPE", "SHAWARMA STREET" }, "WRAPS", 6 },
    { { "TOFU WITH A PAST", "FRY BABY", "SQUID ON A STICK" }, "CRISPY", 0 },
    { { "BUBBLE STATE", "PEARL MILK TEA", "CHAI WALLAH" }, "TEA", 7 },
    { { "TOY COMET", "ROBOTS ROBOTS", "PLUSH RUSH" }, "ALL 5", 1 },
    { { "CASE CLOSED", "CHARGE IT", "SCREEN MACHINE" }, "2 FOR 9", 3 },
    { { "SHARP THINGS", "YUEN CUTLERY", "KNIVES GROUND" }, "SHARP", 9 },
    { { "SOCK EXCHANGE", "TEN PAIRS", "WARM FEET" }, "10 PR 10", 4 },
    { { "POCKET JUNGLE", "PLANT MOTHER", "VERDE" }, "GREEN", 2 },
    { { "NEEDLE DROP", "CRATE DIGGER", "WAX AND MARIA" }, "LPS", 6 },
    { { "TIME AFTER TIME", "GOOD TIMES", "SUN AND SECONDS" }, "WATCHES", 9 },
    { { "MR. FUSE LIGHTS", "PAPER MOONS", "LUZ" }, "LAMPS", 0 } };

void flame(Pen& p, float x0, float x1, float y, float z) {
    for (float x = x0; x < x1; x += .16f) nymesh::tri(p.glow(), p.f.z, p.f.at(x, y, z), p.f.at(x + .13f, y, z), p.f.at(x + .065f, y + .13f, z),
        x - x0 < .4f ? Vec3(1.0f, .35f, .05f) : Vec3(1.0f, .55f, .10f));
}
// A long box of coals on legs, its bed glowing.
void grill(Pen& p, float x0, float x1, float y, float z) {
    p.slab(S::Ironwork, x0, x1, y, y + .14f, z - .19f, z + .19f, ink::iron, OnWall | nyshop::Back);
    p.sheet(p.glow(), kUp, Vec3(x0 + .02f, y + .10f, z - .17f), Vec3(x1 - .02f, y + .10f, z - .17f), Vec3(x1 - .02f, y + .10f, z + .17f),
        Vec3(x0 + .02f, y + .10f, z + .17f), Vec3(1.0f, .24f, .04f));
    p.slab(S::Brushed, x0 - .02f, x1 + .02f, y + .14f, y + .155f, z - .21f, z - .19f, ink::steel, Whole);
}

void wares(Pen& p, Dice& g, Ware w, int look) {
    SimpleMeshData& m = p.of(S::Plaster);
    const float y = kCounter, x0 = -1.62f, x1 = 1.62f;
    switch (w) {
    case Ware::Skewers:
        grill(p, -1.55f, -.45f, y, kFireZ);
        skewers(p, g, -1.5f, -.5f, y + .17f, kFireZ, Vec3(.40f, .18f, .08f));
        p.slab(S::Chrome, -.30f, 1.55f, y, y + .03f, -.52f, -.08f, ink::chrome, OnWall);
        skewers(p, g, -.20f, .40f, y + .035f, -.30f, Vec3(.56f, .20f, .14f)); skewers(p, g, .90f, 1.45f, y + .035f, -.30f, Vec3(.60f, .46f, .30f));
        break;
    case Ware::Dumplings: case Ware::Momo:
        steamers(p, kFireX, y, kFireZ, .24f, w == Ware::Momo ? 5 : 4, true); steamers(p, kFireX + .60f, y, kFireZ, .24f, 3, true);
        for (int i = 0; i < 4; ++i) {
            const float x = .20f + .38f * (float)i;
            front(p, p.of(S::Softwood), x, y, -.30f, { { .17f, 0 }, { .17f, .05f }, { 0, .045f } }, ink::pine, 4);
            for (int k = 0; k < 4; ++k) front(p, p.of(S::Plaster), x + .09f * std::sin(1.26f * (float)k), y + .045f,
                -.30f + .09f * std::cos(1.26f * (float)k), { { .042f, 0 }, { .035f, .03f }, { 0, .055f } }, i == 2 ? Vec3(.40f, .56f,
                .30f) : ink::cream, 3);
        }
        break;
    case Ware::Cakes:
        front(p, p.of(S::Enamel), kFireX, y, kFireZ, { { .36f, 0 }, { .38f, .10f }, { 0, .10f } }, ink::black * 1.5f, 4);
        for (int k = 0; k < 5; ++k) front(p, p.of(S::Plaster), kFireX + .20f * std::sin(1.26f * (float)k), y + .10f,
            kFireZ + .20f * std::cos(1.26f * (float)k), { { .10f, 0 }, { .10f, .03f }, { 0, .035f } }, Vec3(.70f, .48f, .10f) * g.in(.7f, 1.05f), 3);
        for (int i = 0; i < 4; ++i) for (int k = 0; k < 3 - i % 2; ++k) front(p, p.of(S::Plaster), -.15f + .46f * (float)i, y + .05f * (float)k,
            -.30f, { { .15f, 0 }, { .15f, .045f }, { 0, .045f } }, Vec3(.72f, .52f, .14f) * g.in(.8f, 1.0f), 4);
        for (int i = 0; i < 3; ++i) front(p, p.of(S::Plaster), 1.32f - .02f * (float)i, y, -.50f + .20f * (float)i, { { .05f, 0 }, { .06f, .16f },
            { .02f, .22f }, { 0, .22f } }, i ? kLoud[1] : kLoud[0], 3);
        break;
    case Ware::Cane:
        // The press: two rollers and a wheel nobody lets the children turn.
        p.slab(S::Metal, kFireX - .28f, kFireX + .28f, y, y + .52f, kFireZ - .16f, kFireZ + .16f, kLoud[10], Whole);
        for (float e : { .16f, .36f }) p.pipe(S::Metal, Vec3(kFireX - .22f, y + e, kFireZ + .18f), Vec3(kFireX + .22f, y + e, kFireZ + .18f), .075f,
            ink::chrome, 7);
        p.pipe(p.of(S::Enamel), Vec3(kFireX + .29f, y + .3f, kFireZ), Vec3(kFireX + .33f, y + .3f, kFireZ), .24f, .24f, ink::red, 12);
        p.disc(p.of(S::Enamel), Vec3(kFireX + .335f, y + .3f, kFireZ), Vec3(1, 0, 0), .24f, ink::red, 12);
        for (int i = 0; i < 14; ++i) { const float x = 1.50f - .055f * (float)(i % 7), z = -2.0f + .10f * (float)(i / 7);
            p.pipe(S::Plaster, Vec3(x, 0, z), Vec3(x + g.in(-.12f, .04f), g.in(1.9f, 2.2f), z - .15f), .022f, i & 1 ? Vec3(.36f, .42f,
            .12f) : Vec3(.46f, .20f, .26f), 4); }
        for (int i = 0; i < 6; ++i) front(p, p.of(S::Plaster), -.35f + .28f * (float)i, y, -.28f, { { .055f, 0 }, { .075f, .20f }, { 0, .18f } },
            Vec3(.50f, .62f, .20f), 3);
        break;
    case Ware::Noodles:
        pot(p, kFireX, y, kFireZ, .22f, .34f, ink::chrome, true); pot(p, kFireX + .58f, y, kFireZ, .20f, .26f, ink::steel, true);
        for (int i = 0; i < 4; ++i) bowl(p, .15f + .40f * (float)i, y, -.28f, i & 1 ? ink::white : ink::blue * 1.6f,
            i & 1 ? ink::orange : ink::yellow);
        ducks(p, .1f, 1.5f, 2.16f, -.10f, 4);
        break;
    case Ware::Ice:
        p.slab(S::Metal, kFireX - .22f, kFireX + .22f, y, y + .16f, kFireZ - .2f, kFireZ + .2f, ink::sky, Whole);
        p.pipe(S::Chrome, Vec3(kFireX - .16f, y + .16f, kFireZ - .1f), Vec3(kFireX - .16f, y + .80f, kFireZ - .1f), .03f, ink::chrome, 5);
        p.slab(S::Plaster, kFireX - .13f, kFireX + .13f, y + .36f, y + .60f, kFireZ - .13f, kFireZ + .13f, Vec3(.62f, .72f, .76f), Whole);
        for (int i = 0; i < 5; ++i) { const float x = -.45f + .34f * (float)i; front(p, p.of(S::Plaster), x, y, -.26f, { { .05f, 0 }, { .10f, .10f },
            { .10f, .12f }, { 0, .32f } }, ink::white, 4); front(p, p.of(S::Moulded), x, y + .16f, -.26f, { { .088f, 0 }, { .045f, .08f },
            { 0, .17f } }, g.of(kLoud) * 1.1f, 4); }
        for (int i = 0; i < 7; ++i) front(p, p.of(S::Plaster), -.5f + .14f * (float)i, y, -.54f, { { .045f, 0 }, { .045f, .20f }, { .015f, .27f },
            { 0, .30f } }, kLoud[(i * 5) % 12], 3);
        break;
    case Ware::Spit:
        // The fire behind, the tray under; the meat itself turns: marketRide.
        p.slab(S::Chrome, kFireX - .34f, kFireX + .34f, y, y + .06f, kFireZ - .24f, kFireZ + .24f, ink::chrome, OnWall | nyshop::Back);
        p.slab(S::Brushed, kFireX - .30f, kFireX + .30f, y + .06f, y + .92f, kFireZ - .29f, kFireZ - .24f, ink::steel, Whole);
        for (float e = .14f; e < .85f; e += .18f) p.slab(p.glow(), kFireX - .24f, kFireX + .24f, y + e, y + e + .10f, kFireZ - .24f, kFireZ - .232f,
            Vec3(1.0f, .30f, .05f), nyshop::Front);
        p.slab(S::Chrome, kFireX - .34f, kFireX + .34f, y + .92f, y + .97f, kFireZ - .29f, kFireZ + .20f, ink::chrome, Whole);
        for (int i = 0; i < 5; ++i) { const float x = -.35f + .40f * (float)i; front(p, p.of(S::Metal), x, y, -.36f, { { .16f, 0 }, { .16f, .10f },
            { .14f, .10f }, { 0, .07f } }, ink::steel, 4); dome(p, p.of(S::Plaster), x, y + .08f, -.36f, .13f, .05f, .13f,
            kFruit[(i * 3 + look) % 8], 2, 3); }
        break;
    case Ware::Fry:
        for (int k = 0; k < 2; ++k) { front(p, p.of(S::Metal), kFireX + .58f * (float)k, y, kFireZ, { { .12f, 0 }, { .25f, .16f }, { .23f, .16f },
            { .0f, .10f } }, ink::black * 1.6f, 4); p.disc(p.of(S::Enamel), Vec3(kFireX + .58f * (float)k, y + .125f, kFireZ), kUp, .20f,
            Vec3(.46f, .28f, .05f), 9); }
        flame(p, kFireX - .15f, kFireX + .15f, y - .01f, kFireZ + .27f);
        p.slab(S::Chrome, 0, 1.55f, y, y + .03f, -.52f, -.08f, ink::chrome, OnWall);
        for (int i = 0; i < 18; ++i) dome(p, p.of(S::Plaster), .12f + .15f * (float)(i % 9) + g.in(-.03f, .03f), y + .06f,
            -.42f + .20f * (float)(i / 9), .065f, .04f, .055f, Vec3(.60f, .36f, .10f) * g.in(.75f, 1.15f), 2, 3);
        break;
    case Ware::Tea:
        for (int i = 0; i < 3; ++i) front(p, p.of(S::Metal), kFireX - .30f + .36f * (float)i, y, kFireZ, { { .15f, 0 }, { .15f, .42f },
            { .05f, .50f }, { 0, .52f } }, i & 1 ? ink::brass : ink::chrome, 4);
        for (int i = 0; i < 7; ++i) {
            const float x = .08f + .22f * (float)i;
            const Vec3 c = kFruit[(i * 3 + look) % 8] * .7f + Vec3(.20f, .16f, .12f);
            front(p, p.of(S::Plaster), x, y, -.26f, { { .055f, 0 }, { .075f, .19f }, { .06f, .21f }, { 0, .24f } }, c, 3);
            p.pipe(S::Moulded, Vec3(x, y + .22f, -.26f), Vec3(x + .02f, y + .36f, -.25f), .010f, g.of(kLoud), 4);
        }
        break;
    case Ware::Toys:
        for (int r = 0; r < 2; ++r) for (int i = 0; i < 6; ++i) {
            const float x = -1.36f + .54f * (float)i, z = -.48f + .30f * (float)r;
            const Vec3 c = g.of(kLoud);
            if ((i + r) % 3 == 0) { dome(p, p.of(S::Plaster), x, y + .12f, z, .10f, .12f, .09f, c, 3, 3); dome(p, p.of(S::Plaster), x, y + .28f, z,
                .075f, .07f, .07f, c, 3, 3); for (float e : { -.06f, .06f }) dome(p, p.of(S::Plaster), x + e, y + .35f, z, .03f, .03f, .02f, c, 2,
                3); }
            else if ((i + r) % 3 == 1) { p.slab(m, x - .07f, x + .07f, y + .08f, y + .24f, z - .05f, z + .05f, ink::steel, OnWall);
                p.slab(m, x - .05f, x + .05f, y + .25f, y + .34f, z - .04f, z + .04f, c, OnWall); for (float e : { -.05f, .05f }) p.slab(m,
                x + e - .02f, x + e + .02f, y, y + .08f, z - .03f, z + .04f, c, OnWall); }
            else { p.slab(m, x - .14f, x + .14f, y + .03f, y + .10f, z - .06f, z + .06f, c, OnWall); p.slab(m, x - .06f, x + .07f, y + .10f,
                y + .16f, z - .05f, z + .05f, ink::pane, OnWall); }
        }
        for (int i = 0; i < 7; ++i) { const float x = -1.4f + .46f * (float)i; p.pipe(S::Plaster, Vec3(x, 1.75f, .08f), Vec3(x, 2.3f, .08f), .004f,
            ink::white, 3); dome(p, p.of(S::Moulded), x, 1.68f, .08f, .13f, .13f, .12f, kLoud[(i * 5 + look) % 12], 4, 3); }
        break;
    case Ware::Cases: case Ware::Watches:
        // A wall of them behind, a tilted board of them in front.
        p.sheet(m, Vec3(0, .8f, .6f), Vec3(x0, y + .36f, -.60f), Vec3(x1, y + .36f, -.60f), Vec3(x1, y + .02f, -.05f), Vec3(x0, y + .02f, -.05f),
            ink::black * 2);
        for (int i = 0; i < 14; ++i) for (int r = 0; r < 3; ++r) {
            const float x = -1.5f + .23f * (float)i, t = .16f + .32f * (float)r;
            const Vec3 a(x, y + .37f - .34f * t, -.59f + .55f * t), dn(0, -.068f, .11f), n(0, .8f, .5f);
            if (w == Ware::Cases) p.sheet(m, n, a - Vec3(.055f, 0, 0), a + Vec3(.055f, 0, 0), a + Vec3(.055f, 0, 0) + dn, a - Vec3(.055f, 0, 0) + dn,
                g.of(kLoud));
            else { p.sheet(m, n, a - Vec3(.02f, 0, 0) - dn * .3f, a + Vec3(.02f, 0, 0) - dn * .3f, a + Vec3(.02f, 0, 0) + dn * 1.3f,
                a - Vec3(.02f, 0, 0) + dn * 1.3f, g.of(kLoud)); p.disc(p.of(S::Metal), a + dn * .5f + Vec3(0, .008f, .006f), n, .05f,
                r & 1 ? kGoldPaint : ink::chrome, 7); }
        }
        for (int i = 0; i < 10; ++i) for (int r = 0; r < 3; ++r) p.slab(m, -1.5f + .32f * (float)i, -1.36f + .32f * (float)i,
            1.15f + .38f * (float)r, 1.42f + .38f * (float)r, -2.28f, -2.25f, g.of(kLoud), nyshop::Front | nyshop::Top);
        break;
    case Ware::Knives:
        p.floor(S::Plaster, x0, x1, -.58f, -.04f, y + .006f, Vec3(.30f, .03f, .05f));
        for (int i = 0; i < 15; ++i) {
            const float x = -1.46f + .21f * (float)i, len = .20f + .10f * (float)(i % 3);
            p.sheet(p.of(S::Metal), kUp, Vec3(x - .025f, y + .02f, -.28f), Vec3(x + .025f, y + .02f, -.28f), Vec3(x + .015f, y + .02f, -.28f - len),
                Vec3(x - .022f, y + .02f, -.26f - len), ink::chrome * 1.1f);
            p.slab(S::Wood, x - .016f, x + .016f, y + .006f, y + .034f, -.28f, -.14f, i & 1 ? ink::walnut : ink::black, OnWall);
        }
        p.pipe(p.of(S::Stone), Vec3(1.30f, y + .28f, -.36f), Vec3(1.37f, y + .28f, -.36f), .17f, .17f, ink::stone, 12);      // the wheel
        for (float e : { 1.30f, 1.37f }) p.disc(p.of(S::Stone), Vec3(e, y + .28f, -.36f), Vec3(e < 1.33f ? -1.0f : 1.0f, 0, 0), .17f,
            ink::stone * .8f, 12);
        nyshop::shelves(p.in(0, 0, -2.34f), g, 3.1f, { 1.9f, .26f, 3, ink::walnut, S::Varnished, .5f, true, false }, Stock::Crates, Stock::Gadgets);
        break;
    case Ware::Socks:
        nyshop::goods(p, g, Stock::Folded, x0, x1, y, -.08f, .46f, .28f);
        for (int r = 0; r < 2; ++r) for (int i = 0; i < 13; ++i) {     // and pegged on two lines over it
            const float x = -1.5f + .25f * (float)i, top = 2.28f - .38f * (float)r, z = -.02f - .5f * (float)r;
            const Vec3 c = g.of(kLoud);
            p.sheet(m, Vec3(0, 0, 1), Vec3(x, top, z), Vec3(x + .09f, top, z), Vec3(x + .09f, top - .22f, z), Vec3(x, top - .22f, z), c, true);
            p.sheet(m, Vec3(0, 0, 1), Vec3(x, top - .22f, z), Vec3(x + .09f, top - .22f, z), Vec3(x + .18f, top - .30f, z),
                Vec3(x + .05f, top - .30f, z), c * .8f, true);
        }
        for (int r = 0; r < 2; ++r) p.slab(m, x0, x1, 2.28f - .38f * (float)r, 2.286f - .38f * (float)r, -.022f - .5f * (float)r,
            -.016f - .5f * (float)r, ink::white, OnWall);
        break;
    case Ware::Plants:
        for (int i = 0; i < 4; ++i) nyshop::plant(p, g, -1.3f + .82f * (float)i, y, -.32f, i & 1 ? .8f : 1.15f, kLoud[(i * 5 + look) % 12]);
        for (int i = 0; i < 2; ++i) nyshop::plant(p, g, -1.1f + 2.1f * (float)i, 0, .34f, 1.2f, ink::orange * .5f);
        for (int i = 0; i < 2; ++i) { const float x = -.7f + 1.4f * (float)i; p.pipe(S::Metal, Vec3(x, 1.9f, -.2f), Vec3(x, 2.4f, -.2f), .005f,
            ink::iron, 3); nyshop::plant(p, g, x, 1.68f, -.2f, .7f, ink::cream); }
        break;
    case Ware::Records:
        for (int i = 0; i < 6; ++i) {
            const float x = -1.35f + .54f * (float)i;
            p.slab(S::Softwood, x - .24f, x + .24f, y, y + .20f, -.60f, -.06f, ink::pine * .8f, OnWall | nyshop::Back);
            for (int k = 0; k < 7; ++k) { const float z = -.56f + .07f * (float)k; p.sheet(m, Vec3(0, .3f, 1), Vec3(x - .20f, y + .04f, z),
                Vec3(x + .20f, y + .04f, z), Vec3(x + .20f, y + .33f, z - .05f), Vec3(x - .20f, y + .33f, z - .05f), g.of(kLoud), k == 0); }
        }
        for (int i = 0; i < 6; ++i) { const float x = -1.35f + .54f * (float)i; p.slab(m, x - .19f, x + .19f, 1.55f, 1.93f, -2.28f, -2.26f,
            g.of(kLoud), nyshop::Front); p.disc(m, Vec3(x, 1.74f, -2.252f), Vec3(0, 0, 1), .13f, i & 1 ? ink::black : g.of(kLoud), 9); }
        break;
    case Ware::Lamps:
        for (int i = 0; i < 6; ++i) lantern(p, -1.35f + .54f * (float)i, 2.34f - .22f * (float)(i % 3), -.12f - .45f * (float)(i & 1),
            .13f + .03f * (float)(i % 3), i % 3 == 0 ? kLampRed : i % 3 == 1 ? Vec3(1.0f, .62f, .14f) : Vec3(.95f, .40f, .55f));
        for (int i = 0; i < 6; ++i) { const float x = -1.35f + .54f * (float)i; front(p, p.of(S::Metal), x, y, -.32f, { { .08f, 0 }, { .02f, .04f },
            { .02f, .22f } }, ink::brass, 3); nymesh::lathe(p.glow(), p.f.at(x, y + .20f, -.32f), { { .13f, 0 }, { .06f, .17f } },
            kNeon[(i + look) % 5] * .5f + ink::warm * .4f, 7); }
        break;
    default: break;
    }
}
} // namespace

void stall(Pen& b, Pen& p, NyDetail& out, Ware w, int look) {
    const Sort& t = kSorts[(int)w];
    Dice g((uint32_t)look * 2654435761u + 17u);
    g.grain = 4.0f;
    const float H = .5f * kPitch, back = -kDeep;
    const Vec3 a = kLoud[look % 4 ? t.cloth : (t.cloth + look) % 12], light = ink3(a) > .9f ? kLoud[0] : ink::cream;
    SimpleMeshData& cloth_ = b.of(S::Plaster);
    // The counter and its skirt; cloth behind and overhead; four poles.
    b.slab(S::Softwood, -H + .06f, H - .06f, kCounter - .05f, kCounter, -.64f, .04f, look & 1 ? ink::steel : ink::pine * .8f,
        nyshop::Front | nyshop::Top);
    b.face(cloth_, -H + .06f, H - .06f, .04f, kCounter - .05f, 0, a * .8f);
    b.face(cloth_, -H, H, .05f, 2.50f, back + .05f, a * .45f + Vec3(.03f, .03f, .03f));
    b.face(cloth_, -H, H, .05f, 2.50f, back + .03f, a * .5f, -1.0f);
    for (float x : { -H + .04f, H - .04f }) b.slab(S::Brushed, x - .022f, x + .022f, 0, 2.52f, -.022f, .022f, ink::steel,
        nyshop::Front | nyshop::Left | nyshop::Right);
    const int stripes = look % 3 == 0 ? 1 : 3;
    for (int i = 0; i < stripes; ++i) {
        const float x0 = lerpf(-H - .02f, H + .02f, (float)i / (float)stripes), x1 = lerpf(-H - .02f, H + .02f, (float)(i + 1) / (float)stripes);
        const Vec3 c = i & 1 ? light : a;
        b.sheet(cloth_, Vec3(0, 1, .1f), Vec3(x0, 2.76f, back), Vec3(x1, 2.76f, back), Vec3(x1, 2.44f, .58f), Vec3(x0, 2.44f, .58f), c, true);
        b.face(cloth_, x0, x1, 2.22f, 2.44f, .58f, c * .92f);
        b.face(cloth_, x0, x1, 2.22f, 2.44f, .57f, c * .5f, -1.0f);
    }
    // Its name over the lip, on a board or in tubes; a card with the price.
    const Vec3 ground = look % 4 == 1 ? ink::black * 1.6f : a * .75f;
    b.slab(S::Wood, -H + .25f, H - .25f, 2.46f, 2.92f, .50f, .56f, ground, nyshop::Front | nyshop::Top | nyshop::Back);
    if (look % 4 == 1) line(b, b.glow(), t.names[look % 3], 0, 2.69f, .570f, .27f, 2.85f, kNeon[look % 5]);
    else line(b, b.of(S::Plaster), t.names[look % 3], 0, 2.69f, .570f, .27f, 2.85f, inkOn(ground));
    p.face(p.of(S::Moulded), -.42f, .42f, .40f, .78f, .012f, ink::cream);
    line(p, p.of(S::Moulded), t.menu, 0, .59f, .020f, .20f, .74f, kLoud[look & 1 ? 0 : 3]);
    // Bulbs under the roof; a shelf, sacks and gas behind; an apron on a hook.
    for (float x : { -.9f, .9f }) { p.pipe(S::Enamel, Vec3(x, 2.18f, -.35f), Vec3(x, 2.52f, -.35f), .006f, ink::black, 3);
        nymesh::ball(p.glow(), p.f.at(x, 2.13f, -.35f), Vec3(.05f, .065f, .05f), ink::warm, 2, 5); }
    if (w <= Ware::Tea) {
        nyshop::menuBoard(p.in(0, 0, back + .06f), g, .75f, 1.72f, 1.3f, .62f, "MENU", look & 1 ? ink::black : kLoud[0], ink::cream);
        if (look % 3 == 0) bottleOfGas(p, -1.45f, -1.95f, look & 2 ? ink::blue * 1.5f : ink::orange);
        p.slab(S::Softwood, -.95f, 1.6f, .78f, .82f, back + .06f, back + .46f, ink::pine * .7f, Whole);
        if (look % 5 < 3) nyshop::goods(p, g, Stock::Jars, -.9f, 1.55f, .82f, back + .42f, .3f, .28f);
        for (int i = 0; i < 2; ++i) dome(p, p.of(S::Plaster), -.45f + .62f * (float)i, .22f, back + .32f, .24f, .24f, .18f, Vec3(.52f, .46f, .34f),
            3, 3);
        p.face(p.of(S::Moulded), -1.42f, -1.10f, 1.05f, 1.72f, back + .07f, ink::white);
    }
    lowStool(p, look & 4 ? .5f : -.3f, -1.35f, kLoud[(look / 2) % 7]);
    wares(p, g, w, look);
    if (look % 2 == 0) out.lamps.push_back({ b.f.at(0, 2.1f, .1f), ink::warm, 95, 7.5f, 76, 24 });
}
} } } // namespace pm::queenspart::lanterns
