// NyVenueAuction.cpp - Hammer and Daughters: an auction house. What will be sold stands
// about in the front room to be poked at; behind, a pulpit, a turntable with the lot of
// the moment on it, and sixty chairs of people keeping their hands very still.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHigh = 5.4f, kViewB = 8.8f, kSaleA = 9.15f, kSaleB = 20.6f, kBackA = 20.95f;
const Vec3 kDamask(.34f, .05f, .07f), kGreenBaize(.07f, .22f, .12f), kMahog(.22f, .08f, .045f), kGiltA(.60f, .42f, .14f), kIvoryA(.68f, .64f, .52f),
    kDelft(.10f, .20f, .46f);
const Vec3 kTable(7.6f, kFoot + 1.02f, 18.9f);                    // the turntable
const int kLotsMade = 6;
const char* const kLotName[kLotsMade] = { "A VASE", "A CLOCK", "A HORSE", "A GRAMOPHONE", "A SHIP", "A BUST" };
struct Tall { float v, beat; };
const Tall kClocks[4] = { { 2.0f, 1.0f }, { 2.95f, 1.13f }, { 3.9f, .91f }, { 4.85f, 1.05f } };

void lotVase(NyPart& q, const Vec3& o, float s, const Vec3& a, const Vec3& b) {
    Mesh& m = q.of(K::Stone);
    const size_t from = m.verts.size();
    lathe(m, o,
          { { .07f * s, 0 },
            { .06f * s, .04f * s },
            { .14f * s, .22f * s },
            { .16f * s, .32f * s },
            { .11f * s, .43f * s },
            { .05f * s, .50f * s },
            { .05f * s, .57f * s },
            { .085f * s, .62f * s },
            { .06f * s, .61f * s },
            { 0, .52f * s } },
          a, 16);
    smooth(m, from, .5f);
    for (int i = 0; i < 8; ++i) {
        const float t = TWO_PI * (float)i / 8, r = .158f * s;
        const Vec3 d(std::cos(t), .1f, std::sin(t)), x(-std::sin(t), 0, std::cos(t));
        blob(m, o + Vec3(d.x * r, .29f * s, d.z * r), x * (.035f * s), kUp * (.055f * s), d * (.008f * s), b, 3, 8);
    }
}
void lotClock(NyPart& q, const Vec3& o, const Vec3& r, const Vec3& n) {
    Mesh& m = q.of(K::Metal);
    block(m, o + kUp * .05f, r * .24f, kUp * .05f, n * .11f, kGiltA);
    block(m, o + kUp * .25f, r * .13f, kUp * .16f, n * .09f, kGiltA * .85f);
    rod(m, o + kUp * .50f - n * .08f, o + kUp * .50f + n * .08f, .145f, .145f, kGiltA, 18);
    rod(q.of(K::Paper), o + kUp * .50f + n * .08f, o + kUp * .50f + n * .088f, .12f, .12f, kPaper, 18);
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12;
        const Vec3 d = r * std::sin(a) + kUp * std::cos(a);
        beam(q.of(K::Moulded), o + kUp * .5f + n * .091f + d * .085f, o + kUp * .5f + n * .091f + d * .108f, .003f, kBlack);
    }
    beam(q.of(K::Moulded), o + kUp * .5f + n * .095f, o + kUp * .58f + n * .095f, .004f, kBlack);
    beam(q.of(K::Moulded), o + kUp * .5f + n * .095f, o + kUp * .5f + n * .095f + r * .05f, .005f, kBlack);
    ball(m, o + kUp * .69f, Vec3(.04f, .06f, .04f), kGiltA * 1.2f, 5, 8);
    for (float e : { -1.0f, 1.0f }) {
        ball(m, o + r * (.2f * e) + kUp * .20f, Vec3(.045f, .09f, .045f), kGiltA, 5, 8);
        ball(m, o + r * (.2f * e) + kUp * .32f, Vec3(.032f, .035f, .032f), kGiltA, 4, 7);
    }
}
void lotHorse(NyPart& q, const Vec3& o, const Vec3& r, const Vec3& n) {      // clay, with a green glaze over the saddle
    Mesh& m = q.of(K::Stone);
    const Vec3 c = kIvoryA * .85f;
    const size_t from = m.verts.size();
    blob(m, o + kUp * .34f, r * .19f, kUp * .095f, n * .085f, c, 6, 11);
    for (float x : { -.13f, .13f })
        for (float z : { -.05f, .05f }) {
            rod(m, o + r * x + n * z + kUp * .30f, o + r * (x + (z > 0 ? .02f : -.02f)) + n * z + kUp * .14f, .032f, .020f, c, 7);
            rod(m, o + r * (x + (z > 0 ? .02f : -.02f)) + n * z + kUp * .14f, o + r * x + n * z + kUp * .02f, .018f, .024f, c, 7);
        }
    rod(m, o + r * .13f + kUp * .36f, o + r * .24f + kUp * .56f, .065f, .042f, c, 9);
    blob(m, o + r * .29f + kUp * .56f, r * .085f - kUp * .045f, kUp * .036f + r * .018f, n * .034f, c, 5, 9);
    rod(m, o - r * .18f + kUp * .38f, o - r * .25f + kUp * .20f, .022f, .012f, c * .7f, 6);
    smooth(m, from, .4f);
    blob(m, o + kUp * .41f, r * .085f, kUp * .045f, n * .09f, kBottle * 2.2f, 5, 10);
    for (int i = 0; i < 6; ++i) {
        const float t = (float)i / 5;
        ball(m, o + r * (.115f + .10f * t) + kUp * (.44f + .17f * t), Vec3(.022f, .034f, .022f), Vec3(.36f, .17f, .08f), 3, 6);
    }
    block(m, o + kUp * .01f, r * .24f, kUp * .01f, n * .10f, c * .7f);
}
void lotHorn(NyPart& q, const Vec3& o, const Vec3& r, const Vec3& n) {
    block(q.of(K::Varnished), o + kUp * .09f, r * .19f, kUp * .09f, n * .19f, kMahog * 1.7f);
    rod(q.of(K::Moulded), o + kUp * .19f, o + kUp * .20f, .155f, .155f, kBlack, 18);
    rod(q.of(K::Plaster), o + kUp * .20f, o + kUp * .203f, .05f, .05f, kDamask * 1.4f, 12);
    Mesh& m = q.of(K::Metal);
    beam(m, o - n * .17f + kUp * .18f, o - n * .19f + kUp * .42f, .014f, kGiltA);
    const Vec3 a = normalize(n * .8f + kUp * .5f), x = r, y = cross(a, x), b = o - n * .19f + kUp * .42f;
    const float rad[5] = { .018f, .035f, .07f, .14f, .27f }, at[5] = { 0, .12f, .24f, .36f, .46f };
    for (int k = 0; k < 4; ++k) for (int i = 0; i < 14; ++i) {
        const float t = TWO_PI * (float)i / 14, e = TWO_PI * (float)(i + 1) / 14;
        const Vec3 d = x * std::cos(t) + y * std::sin(t), f = x * std::cos(e) + y * std::sin(e);
        for (float s : { 1.0f, -1.0f })
            facing(m, (d + f) * s, b + a * at[k] + d * rad[k], b + a * at[k] + f * rad[k], b + a * at[k + 1] + f * rad[k + 1],
                   b + a * at[k + 1] + d * rad[k + 1], (i & 1 ? kGiltA * 1.15f : kGiltA * .95f) * (s > 0 ? 1.0f : .75f));
    }
    beam(m, o + r * .19f + kUp * .08f, o + r * .27f + kUp * .08f, .009f, kChrome);
    beam(m, o + r * .27f + kUp * .08f, o + r * .27f + kUp * .01f, .009f, kChrome);
}
void lotShip(NyPart& q, const Vec3& o, const Vec3& r, const Vec3& n) {
    Mesh& w = q.of(K::Wood);
    for (float x : { -.16f, .16f }) block(w, o + r * x + kUp * .035f, r * .015f, kUp * .035f, n * .06f, kOak);
    const Vec3 c = o + kUp * .13f;
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 bow = c + r * .36f + kUp * .05f, stern = c - r * .30f + kUp * .07f, side = c + n * (.065f * s) + kUp * .03f;
        facing(w, n * s, c - r * .26f - kUp * .06f, c + r * .24f - kUp * .06f, side + r * .20f, side - r * .28f, kMahog * 1.8f);
        tri(w, n * s + r * .3f, c + r * .24f - kUp * .06f, bow, side + r * .20f, kMahog * 1.6f);
        tri(w, n * s - r * .3f, c - r * .26f - kUp * .06f, side - r * .28f, stern, kMahog * 1.5f);
        tri(w, kUp, side + r * .20f, bow, c + r * .1f + kUp * .035f, kOak * 1.6f);
        facing(w, kUp, c + kUp * .03f - r * .28f, c + kUp * .03f + r * .20f, side + r * .20f, side - r * .28f, kOak * 1.6f);
    }
    for (int i = 0; i < 3; ++i) {
        const float x = -.18f + .18f * (float)i, h = i == 1 ? .50f : .42f;
        beam(w, c + r * x + kUp * .03f, c + r * x + kUp * (h + .06f), .006f, kOak);
        for (int k = 0; k < 3; ++k) {
            const float y = .10f + .125f * (float)k, a = .10f - .02f * (float)k;
            for (float s : { 1.0f, -1.0f })
                facing(q.of(K::Plaster), r * s, c + r * (x + .012f) + n * a + kUp * y, c + r * (x + .012f) - n * a + kUp * y,
                       c + r * (x + .012f) - n * (a - .015f) + kUp * (y + .11f), c + r * (x + .012f) + n * (a - .015f) + kUp * (y + .11f), kIvoryA);
        }
        if (i < 2) beam(q.of(K::Moulded), c + r * x + kUp * (h + .05f), c + r * (x + .18f) + kUp * .06f, .002f, kBlack);
    }
    beam(w, c + r * .34f + kUp * .05f, c + r * .50f + kUp * .11f, .006f, kOak);
}
void lotBust(NyPart& q, const Vec3& o, const Vec3& r, const Vec3& n) {
    Mesh& m = q.of(K::Stone);
    const Vec3 c = Vec3(.67f, .66f, .62f);
    block(m, o + kUp * .06f, r * .12f, kUp * .06f, n * .10f, kSlate * 2);
    const size_t from = m.verts.size();
    blob(m, o + kUp * .20f, r * .20f, kUp * .10f, n * .11f, c, 6, 13);
    rod(m, o + kUp * .26f, o + kUp * .38f, .058f, .052f, c, 11);
    blob(m, o + kUp * .47f, r * .085f, kUp * .12f, n * .10f, c, 8, 13);
    blob(m, o + kUp * .46f + n * .098f, r * .014f, kUp * .03f, n * .024f, c, 4, 7);
    blob(m, o + kUp * .39f + n * .06f, r * .06f, kUp * .07f, n * .045f, c * .95f, 5, 9);
    for (int i = 0; i < 12; ++i) {
        const float a = 1.3f * (float)i;
        blob(m, o + kUp * (.53f + .018f * (float)(i % 3)) + r * (.065f * std::cos(a)) + n * (.06f * std::sin(a) - .02f), r * .032f, kUp * .028f,
             n * .03f, c * .92f, 4, 6);
    }
    smooth(m, from, .35f);
}
void lot(NyPart& q, int kind, const Vec3& o, const Vec3& r, const Vec3& n) {
    switch (kind) {
    case 0: lotVase(q, o, 1.25f, kIvoryA, kDelft); break;
    case 1: lotClock(q, o, r, n); break;
    case 2: lotHorse(q, o, r, n); break;
    case 3: lotHorn(q, o, r, n); break;
    case 4: lotShip(q, o, r, n); break;
    default: lotBust(q, o, r, n); break;
    }
}
void ticket(Mesh& m, const Vec3& p, const Vec3& r, const Vec3& n, int no) {        // the lot's number, on a card leaning
    const Face f{ p, r, normalize(n + kUp * .35f), 0 };
    crate(m, f, -.05f, .05f, 0, .07f, -.003f, .003f, kPaper, 0);
    char t[5]; std::snprintf(t, sizeof t, "%d", no);
    written(m, f, 0, .018f, .035f, .085f, t, .006f, kDamask);
}
void chestOf(VenueHouse& w, const Face& f, float wide, float high, int rows) {
    NyPart& q = w.thing(f);
    const float h = .5f * wide;
    crate(q.of(K::Varnished), f, -h, h, .10f, high, 0, .5f, kMahog * 1.5f, 0);
    crate(q.of(K::Varnished), f, -h - .03f, h + .03f, high, high + .03f, 0, .54f, kMahog * 1.9f, 0);
    for (float x : { -h + .04f, h - .04f })
        for (float d : { .05f, .45f }) rod(q.of(K::Varnished), f.at(x, 0, d), f.at(x, .10f, d), .02f, .035f, kMahog, 6);
    for (int i = 0; i < rows; ++i) {
        const float y0 = .13f + (high - .16f) * (float)i / (float)rows, y1 = .11f + (high - .16f) * (float)(i + 1) / (float)rows;
        bar(q.of(K::Varnished), f, -h + .03f, h - .03f, y0, y1, .5f, .515f, kMahog * (1.9f + .1f * (float)(i % 2)), 0);
        for (float x : { -.5f * h, .5f * h }) ball(q.of(K::Metal), f.at(x, .5f * (y0 + y1), .53f), Vec3(.016f, .016f, .016f), kGiltA, 3, 6);
    }
    solidOn(w.s, f, -h, h, 0, high, 0, .52f);
}
void showroom(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2);
    int no = 101;
    for (const Tall& k : kClocks) {                                // four long clocks which agree about nothing; the pendulums swing (moves)
        const Face f = shifted(l, w.x(room, 3, k.v), .05f);
        NyPart& q = w.thing(f);
        const Vec3 wood = kMahog * (1.2f + .5f * k.beat);
        crate(q.of(K::Wood), f, -.24f, .24f, 0, .55f, 0, .30f, wood, kNoFoot);
        for (float x : { -.19f, .15f }) crate(q.of(K::Wood), f, x, x + .04f, .55f, 1.55f, 0, .24f, wood, 0);
        panel(q.of(K::Wood), f, -.15f, .15f, .55f, 1.55f, .02f, wood * .5f);
        crate(q.of(K::Wood), f, -.25f, .25f, 1.55f, 2.08f, 0, .30f, wood, 0);
        for (int i = 0; i < 3; ++i)
            crate(q.of(K::Wood), f, -.20f + .06f * (float)i, .20f - .06f * (float)i, 2.08f + .05f * (float)i, 2.13f + .05f * (float)i, .02f, .28f,
                  wood * 1.2f, 0);
        dial(q.of(K::Metal), q.glow, f.at(0, 1.81f, .305f), f.r, f.n, .19f, kGiltA);
        solidOn(w.s, f, -.25f, .25f, 0, 2.1f, 0, .32f);
        ticket(q.of(K::Plaster), f.at(.12f, .56f, .28f), f.r, f.n, no++);
    }
    w.person(shifted(l, w.x(room, 3, 3.4f)), 0, 1.25f, Act::Look, "checking his own watch against four liars", true);
    look(w, l, w.x(room, 3, 2.5f), 1.25f, "Four clocks, five opinions");
    for (int i = 0; i < 3; ++i) {                                  // chests with something on each
        const Face f = shifted(r, w.x(room, 1, 2.1f + 1.7f * (float)i), .05f);
        chestOf(w, f, 1.2f, .82f + .1f * (float)(i % 2), 3 + i % 2);
        const float top = .85f + .1f * (float)(i % 2);
        if (i == 0) {
            lotVase(w.thing(f), f.at(-.3f, top, .27f), .9f, kDelft * 1.3f, kIvoryA);
            lotVase(w.thing(f), f.at(.3f, top, .27f), .9f, kDelft * 1.3f, kIvoryA);
        } else
            lot(w.thing(f), i + 1, f.at(0, top, .27f), f.r, f.n);
        ticket(w.thing(f).of(K::Plaster), f.at(.48f, top, .42f), f.r, f.n, no++);
        painting(w.h, r, w.x(room, 1, 2.1f + 1.7f * (float)i), 1.9f, 1.1f, .85f,
                 i == 1 ? Picture::Portrait
                 : i    ? Picture::Harbour
                        : Picture::Chart,
                 kGiltA);
        painting(w.h, r, w.x(room, 1, 2.1f + 1.7f * (float)i), 3.1f, 1.2f, .9f, i == 1 ? Picture::Harbour : Picture::Portrait, kGiltA);
    }
    w.person(shifted(r, w.x(room, 1, 3.8f)), .2f, 1.3f, Act::Look, "opening every drawer", true);
    {   // a glass case of rings; two porters' tables of silver and china; a suit of armour that sees all
        const Face c = w.stand(5.6f, kFoot, 3.4f, kToFront);
        NyPart& q = w.thing(c);
        for (float x : { -.75f, .70f })
            for (float d : { -.35f, .30f }) crate(q.of(K::Varnished), c, x, x + .05f, 0, .78f, d, d + .05f, kMahog * 1.4f, kNoFoot);
        crate(q.of(K::Varnished), c, -.80f, .80f, .78f, .84f, -.40f, .40f, kMahog * 1.7f, 0);
        facing(q.of(K::Plaster), kUp, c.at(-.76f, .845f, -.36f), c.at(.76f, .845f, -.36f), c.at(.76f, .845f, .36f), c.at(-.76f, .845f, .36f),
               kGreenBaize);
        for (float x : { -.79f, .77f }) for (float d : { -.39f, .37f }) crate(q.of(K::Metal), c, x, x + .02f, .84f, 1.05f, d, d + .02f, kGiltA, 0);
        for (float d : { -.38f, .38f }) beam(q.of(K::Metal), c.at(-.78f, 1.05f, d), c.at(.78f, 1.05f, d), .011f, kGiltA);
        for (float x : { -.78f, .78f }) beam(q.of(K::Metal), c.at(x, 1.05f, -.38f), c.at(x, 1.05f, .38f), .011f, kGiltA);
        for (int i = 0; i < 18; ++i) {
            const Vec3 p = c.at(-.65f + .26f * (float)(i % 6), .85f, -.24f + .24f * (float)(i / 6));
            lathe(q.of(K::Chrome), p, { { .028f, 0 }, { .034f, .008f }, { .028f, .016f } }, i % 3 ? kGiltA * 1.3f : kChrome, 9);
            ball(q.glow, p + Vec3(.0f, .022f, .03f), Vec3(.012f, .010f, .012f),
                 i % 4 == 0   ? kNeonRed * .8f
                 : i % 4 == 1 ? kNeonBlue * .8f
                 : i % 4 == 2 ? kNeonGreen * .7f
                              : kDay,
                 3, 5);
        }
        solidOn(w.s, c, -.80f, .80f, 0, 1.05f, -.40f, .40f, Surface::Glass);
        w.person(c, -.4f, .85f, Act::Look, "breathing on the glass", true);
        w.person(c, .4f, -.85f, Act::Work, "with a loupe in one eye and no expression");
        w.h.lamp(c.at(0, 2.6f, 0), 60, 6);
        const Face t = w.stand(5.6f, kFoot, 6.4f, kToFront);
        crate(w.thing(t).of(K::Varnished), t, -1.2f, 1.2f, .70f, .75f, -.42f, .42f, kMahog * 1.5f, 0);
        for (float x : { -1.1f, 1.1f })
            for (float d : { -.33f, .33f }) rod(w.thing(t).of(K::Varnished), t.at(x, 0, d), t.at(x, .70f, d), .025f, .045f, kMahog, 7);
        solidOn(w.s, t, -1.2f, 1.2f, 0, .75f, -.42f, .42f);
        Dice g(31);
        for (int i = 0; i < 11; ++i) {
            const Vec3 p = t.at(-1.05f + .21f * (float)i, .75f, g.in(-.25f, .25f));
            if (i % 3 == 0)
                plateAt(w.of3(p, K::Stone), p, .12f, kDelft * 1.6f);
            else if (i % 3 == 1)
                lathe(w.of3(p, K::Chrome), p, { { .04f, 0 }, { .015f, .03f }, { .015f, .16f }, { .035f, .19f }, { .03f, .22f }, { 0, .21f } }, kChrome,
                      9);
            else
                mugAt(w.of3(p, K::Stone), p, kIvoryA);
        }
        w.person(t, .5f, -.9f, Act::Look, "turning a plate over to read its back");
        const Face k = w.stand(9.7f, kFoot, 7.9f, kToFront);
        NyPart& a = w.thing(k);
        Mesh& m = a.of(K::Metal);
        crate(a.of(K::Varnished), k, -.35f, .35f, 0, .12f, -.3f, .3f, kMahog, kNoFoot);
        for (float e : { -.11f, .11f }) {
            rod(m, k.at(e, .16f, 0), k.at(e, .55f, 0), .055f, .07f, kSteel, 9);
            ball(m, k.at(e, .56f, .02f), Vec3(.075f, .07f, .075f), kSteel, 5, 9);
            rod(m, k.at(e, .58f, 0), k.at(e * .9f, .98f, 0), .075f, .09f, kSteel, 9);
            blob(m, k.at(e, .16f, .06f), k.r * .05f, kUp * .045f, k.n * .13f, kSteel, 4, 8);
        }
        blob(m, k.at(0, 1.26f, 0), k.r * .21f, kUp * .27f, k.n * .16f, kChrome * .9f, 8, 14);
        lathe(m, k.at(0, .92f, 0), { { .23f, 0 }, { .17f, .14f } }, kSteel * .9f, 13);
        for (float e : { -1.0f, 1.0f }) {
            ball(m, k.at(.25f * e, 1.46f, 0), Vec3(.10f, .09f, .10f), kSteel, 5, 10);
            rod(m, k.at(.27f * e, 1.42f, 0), k.at(.31f * e, 1.10f, .03f), .055f, .05f, kSteel, 8);
            rod(m, k.at(.31f * e, 1.08f, .03f), k.at(.24f * e, .88f, .20f), .05f, .045f, kSteel, 8);
            ball(m, k.at(.24f * e, .87f, .21f), Vec3(.05f, .05f, .05f), kSteelDark * 2, 4, 7);
        }
        blob(m, k.at(0, 1.70f, 0), k.r * .115f, kUp * .15f, k.n * .135f, kChrome * .9f, 7, 12);
        bar(a.of(K::Moulded), k, -.09f, .09f, 1.71f, 1.735f, .10f, .137f, kBlack, 0);
        for (int i = 0; i < 5; ++i)
            blob(a.of(K::Plaster), k.at(0, 1.86f + .05f * (float)(i % 3), -.04f - .05f * (float)i), k.r * .025f, kUp * .07f, k.n * .06f,
                 kDamask * 1.7f, 4, 7);
        solidOn(w.s, k, -.36f, .36f, 0, 1.9f, -.3f, .3f, Surface::Metal);
        look(w, k, 0, .95f, "Lot 113. The visor moved. It did not");
    }
    rug(w, 3.0f, 8.2f, 4.5f, 8.2f, kFoot, kDamask, kGiltA * .7f);
    pendant(w.h, w.h.at(5.9f, kHigh, 4.8f), 1.3f, .55f, nya::Light::Tiers, 190);
    for (float v : { 2.6f, 7.2f }) for (float u : { 2.6f, 9.0f }) w.h.lamp(w.h.at(u, 3.4f, v), 45, 6);
    signOver(w, b, w.x(room, 2, 5.9f), 3.3f, .20f, "THE SALE IS THIS WAY", kMahog, kGiltA * 1.3f);
    w.person(3.0f, kFoot, 6.0f, kToRight, Act::Stand, "a dealer pretending not to know the other one");
    w.person(8.6f, kFoot, 6.0f, kToLeft, Act::Stand, "the other dealer");
}
void saleroom(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), r = w.wallOf(room, 1), b = w.wallOf(room, 2);
    // The stage: one step up along the back wall.
    const Face p = w.stand(5.9f, kFoot, 19.2f, kToFront);
    crate(w.h.form(5.9f, 19).of(K::Varnished), p, -5.45f, 5.45f, 0, .18f, -1.35f, 1.35f, kMahog * 1.5f, kNoFoot);
    solidOn(w.s, p, -5.45f, 5.45f, 0, .18f, -1.35f, 1.35f);
    const float up = .18f;
    {   // the pulpit, its lamp, the daughter who has the hammer
        const Face f = w.stand(3.2f, kFoot + up, 18.7f, kToFront);
        NyPart& q = w.thing(f);
        const float a = .62f;
        crate(q.of(K::Varnished), f, -a, a, 0, 1.15f, -.05f, .05f, kMahog * 1.8f, kNoFoot);
        for (float e : { -1.0f, 1.0f })
            crate(q.of(K::Varnished), f, e < 0 ? -a : a - .08f, e < 0 ? -a + .08f : a, 0, 1.0f, -.85f, -.05f, kMahog * 1.6f, kNoFoot);
        crate(q.of(K::Varnished), f, -a - .06f, a + .06f, 1.15f, 1.20f, -.34f, .12f, kMahog * 2.1f, 0);
        for (int i = 0; i < 3; ++i) {
            bar(q.of(K::Varnished), f, -.54f + .37f * (float)i, -.20f + .37f * (float)i, .18f, 1.0f, .05f, .068f, kMahog * 2.2f, 0);
        }
        written(q.of(K::Metal), f, 0, 1.055f, .07f, 1.0f, "HAMMER AND DAUGHTERS", .055f, kGiltA * 1.4f);
        deskLamp(q, f.at(-.45f, 1.20f, -.1f), f.r, kGreenBaize * 1.6f);
        rod(q.of(K::Varnished), f.at(.28f, 1.20f, -.08f), f.at(.28f, 1.23f, -.08f), .06f, .06f, kMahog, 12);
        solidOn(w.s, f, -a, a, 0, 1.2f, -.30f, .1f);
        solidOn(w.s, f, -a, -a + .1f, 0, 1.0f, -.85f, -.3f); solidOn(w.s, f, a - .1f, a, 0, 1.0f, -.85f, -.3f);
        w.person(f, 0, -.62f, Act::Work, "going once, looking straight at you");
        look(w, f, 0, .7f, "Do not scratch your nose");
    }
    {   // the turntable in its light; the porters in aprons on either side
        const Vec3 o = w.h.at(kTable.x, kFoot + up, kTable.z);
        lathe(w.of3(o, K::Wood), o, { { .42f, 0 }, { .42f, .06f }, { .16f, .14f }, { .13f, .55f }, { .30f, .70f }, { .46f, .74f }, { .46f, .80f } },
              kMahog * 1.6f, 18);
        w.s.solid(kTable.x - .42f, kTable.x + .42f, kFoot, kTable.y, kTable.z - .42f, kTable.z + .42f);
        w.person(kTable.x + 1.0f, kFoot + up, kTable.z + .1f, kToFront, Act::Work, "a porter, holding his breath");
        w.person(kTable.x - 1.0f, kFoot + up, kTable.z + .3f, kToFront, Act::Work, "a porter with the next lot ready");
        spotlight(w, w.h.at(kTable.x - 1.6f, kHigh - .3f, 15.4f), w.h.at(kTable.x, kTable.y + .3f, kTable.z), kWarm, 1.0f);
        spotlight(w, w.h.at(kTable.x + 1.6f, kHigh - .3f, 15.4f), w.h.at(kTable.x, kTable.y + .3f, kTable.z), kWarm, 1.0f);
        w.h.lamp(w.h.at(kTable.x, 3.2f, kTable.z - .9f), 80, 7);
        curtain(w.h.form(7, 20).of(K::Velvet), b, w.x(room, 2, 2.2f), w.x(room, 2, 9.0f), .02f, 4.4f, .16f, .07f, .28f, kDamask, false);
        swag(w.h.form(7, 20).of(K::Velvet), b, w.x(room, 2, 2.2f), w.x(room, 2, 9.0f), 4.5f, .55f, 4, .28f, kDamask * 1.4f, kGiltA);
    }
    {   // telephones: a long desk on the right with five people whispering abroad
        const Face f = shifted(r, w.x(room, 1, 15.0f), 1.25f);
        crate(w.thing(f).of(K::Varnished), f, -2.3f, 2.3f, 0, 1.0f, -.35f, 0, kMahog * 1.5f, kNoFoot);
        crate(w.thing(f).of(K::Varnished), f, -2.36f, 2.36f, 1.0f, 1.04f, -.45f, .05f, kMahog * 2, 0);
        solidOn(w.s, f, -2.3f, 2.3f, 0, 1.04f, -.4f, .03f);
        for (int i = 0; i < 5; ++i) {
            const float x = -1.9f + .95f * (float)i;
            crate(w.thing(f).of(K::Moulded), f, x - .10f, x + .10f, 1.04f, 1.09f, -.34f, -.14f, i & 1 ? kBlack * 1.6f : kIvoryA, 0);
            rod(w.thing(f).of(K::Moulded), f.at(x - .11f, 1.13f, -.24f), f.at(x + .11f, 1.13f, -.24f), .022f, .022f, i & 1 ? kBlack * 1.6f : kIvoryA,
                7);
            if (i % 2 == 0)
                w.person(f, x, -.75f, Act::Work,
                         i == 0   ? "whispering a number to Geneva"
                         : i == 2 ? "shaking her head slowly"
                                  : "one finger in the other ear");
        }
    }
    int seat = 0;
    for (int row = 0; row < 5; ++row) for (int i = 0; i < 9; ++i) {   // gilt chairs in two blocks with a way between
        if (i == 4) continue;
        const Face c = w.stand(1.5f + .66f * (float)i + (i > 4 ? .15f : 0.0f), kFoot, 10.9f + 1.12f * (float)row, kToBack);
        chair(w.thing(c), c, Seat::Slat, kGiltA * .9f);
        if (++seat % 3 != 0)
            w.person(c, 0, .04f, Act::Sit,
                     seat % 5 == 0   ? "raising a paddle with his eyes shut"
                     : seat % 5 == 1 ? "sitting on her hands"
                     : seat % 5 == 2 ? "writing down every price"
                     : seat % 5 == 3 ? "here for the warmth"
                                     : "smiling at the back of a rival's head");
    }
    for (int row = 0; row < 5; ++row)
        for (int k = 0; k < 2; ++k) {
            const float u = k ? 1.5f + .66f * 6.5f + .15f : 1.5f + .66f * 1.5f;
            w.s.solid(u - 1.2f, u + 1.2f, kFoot, kFoot + .44f, 10.7f + 1.12f * (float)row, 11.1f + 1.12f * (float)row);
        }
    sit(w, w.stand(4.1f, kFoot, 11.5f, kToBack), 0, 0, "Bid with your eyebrows");
    {   // the board: what is up and what is bid (the figures change, moves)
        const Face f = shifted(b, w.x(room, 2, 9.95f), .05f);
        crate(w.thing(f).of(K::Enamel), f, -1.05f, 1.05f, 2.3f, 4.1f, 0, .10f, kBlack * 1.4f, 0);
        neonBox(w.thing(f), f, -1.0f, 1.0f, 2.35f, 4.05f, .115f, kGiltA, .012f);
        written(w.thing(f).of(K::Paper), f, 0, 3.72f, .17f, 1.7f, "BID", .105f, kPaper);
    }
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < 4; ++i) {
            const Face& f = side ? r : l;
            painting(w.h, f, w.x(room, side ? 1 : 3, 10.6f + 2.1f * (float)i), 2.5f, 1.4f, 1.1f,
                     (i + side) % 3 == 0   ? Picture::Portrait
                     : (i + side) % 3 == 1 ? Picture::Harbour
                                           : Picture::Chart,
                     kGiltA);
        }
    for (int i = 0; i < 3; ++i) {
        const Face c = shifted(l, w.x(room, 3, 10.0f + .9f * (float)i), .05f);
        if (i == 1) continue;
        chair(w.thing(c), c, Seat::Club, kDamask * 1.5f);
        solidOn(w.s, c, -.36f, .36f, 0, .42f, 0, .6f, Surface::Default);
    }
    pendant(w.h, w.h.at(4.6f, kHigh, 12.6f), 1.1f, .7f, nya::Light::Tiers, 200);
    for (float v : { 10.4f, 14.6f }) for (float u : { 2.2f, 8.8f }) w.h.lamp(w.h.at(u, 3.6f, v), 52, 7);
    w.person(8.9f, kFoot, 10.4f, kToBack, Act::Stand, "leaning by the door, buying everything");
}
void backStore(VenueHouse& w, int room) {
    const Face b = w.wallOf(room, 2), r = w.wallOf(room, 1);
    parcels(w, shifted(b, 0, .05f), w.x(room, 2, 1.0f), w.x(room, 2, 5.6f), .7f, 2.2f, 1200);
    for (int i = 0; i < 3; ++i) {
        const Face f = shifted(b, w.x(room, 2, 6.7f + 1.15f * (float)i), .05f);
        crates(w, f, 0, .30f, 1, 2, kOak * 1.4f, 90u + (uint32_t)i);
        lot(w.thing(f), (i * 2 + 1) % 6, f.at(0, .68f, .30f), f.r, f.n);
    }
    const Face d = shifted(r, w.x(room, 1, 22.9f), 1.75f);
    desk(w, d, 1.4f, Desk::Clerk, false);
    w.person(d, 0, -.95f, Act::Work, "taking the money and wrapping the horse");
    serve(w, d, .1f, .75f, NyUse::Work, kParcels, "Deliver the horse. It is older than the city");
    for (float u : { 3.2f, 8.4f }) dish(w, u, 3.6f, 23.0f, 85, kGreenBaize * 1.4f, .8f);
    w.person(4.2f, kFoot, 23.4f, kToBack, Act::Work, "looking for lot ninety, softly swearing");
    const Face c = w.stand(5.6f, kFoot, 22.4f, kToRight);
    trolley(w, c, kSteelDark * 1.6f, 1);
}
}

void auction(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Auction, out, plan, 741, 22, 38);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 11.6f, .4f, D }, K::Stone, kLime * .95f, .9f);
    w.base(house, K::Stone, kSlate * 2, .6f);
    Finish show = finish(kDamask * 1.15f, 1.1f, kMahog * 1.8f, Ground::Boards, kOak * .95f, kOak * .8f);
    show.dress.skin = K::Damask; show.dress.crown = .3f; show.dress.trim = kMahog * 1.8f; show.grain = .15f;
    Finish sale = finish(kGreenBaize * 1.5f, 1.1f, kMahog * 1.8f, Ground::Figured, kDamask * .8f, kDamask * .7f);
    sale.dress.crown = .35f; sale.dress.trim = kGiltA;
    Finish back = finish(kInstitute, 0, kSlate, Ground::Plain, kConcrete, kConcrete);
    back.dress.crown = 0;
    const int a = w.space({ .4f, R, kFoot, kHigh, .8f, kViewB }, show, "Hammer and Daughters", .2f, .7f);
    const int s_ = w.space({ .4f, R, kFoot, kHigh, kSaleA, kSaleB }, sale, "Hammer and Daughters, the sale", .19f, .85f);
    const int c = w.space({ .4f, R, kFoot, 3.6f, kBackA, D - .4f }, back, "Hammer and Daughters, stores", .17f, .6f);
    w.entrance(house, a, 0, 5.0f, 6.8f, 2.7f, kMahog * 1.8f);
    w.glass(a, 0, 1.0f, 4.1f, .8f, 3.9f, 1, 1, kMahog * 1.8f);
    w.glass(a, 0, 7.7f, 10.8f, .8f, 3.9f, 1, 1, kMahog * 1.8f);
    w.door(a, 2, 5.0f, 6.8f, 2.6f, kMahog * 1.8f, .16f);
    w.door(s_, 2, .8f, 2.0f, 2.3f, kMahog * 1.8f);
    w.windows(house, 0, .7f, W - .7f, 4, 1.4f, 6.6f, 9.6f, 2, 4, kPaper, kLime);
    w.raise();

    const Face o = w.outer(house, 0);
    NyPart& q = w.s.fine.at(o.at(6, 0, 0));
    for (float x : { .45f, 4.55f, 7.25f, W - .45f }) pilasterOn(w, o, x, .26f, .5f, 10.2f, .16f, kLime);
    course(w, o, 0, W, 5.5f, .55f, .3f, kLime);
    course(w, o, 0, W, 10.3f, .9f, .7f, kLime);
    dentils(q.of(K::Stone), o, .1f, W - .1f, 10.05f, .22f, .2f, .18f, 0, .36f, kLime);
    named(q.of(K::Metal), o, .5f * W, 5.62f, .32f, 9.6f, "HAMMER AND DAUGHTERS", .32f, kGiltA * 1.3f);
    named(q.of(K::Metal), o, .5f * W, 4.55f, .3f, 3.4f, "AUCTIONS", .06f, kGiltA * 1.3f);
    {   // a hammer over the door as long as a man
        const Vec3 h = o.at(5.9f, 7.9f, 1.0f);
        rod(q.of(K::Varnished), h - o.r * .45f, h + o.r * .45f, .28f, .28f, kMahog * 2, 16);
        for (float e : { -.47f, .47f }) rod(q.of(K::Metal), h + o.r * (e - .05f), h + o.r * (e + .05f), .31f, .31f, kGiltA, 16);
        rod(q.of(K::Varnished), h - kUp * .25f, h - kUp * 1.6f, .06f, .09f, kMahog * 2, 9);
        beam(q.of(K::Ironwork), h + kUp * .28f, o.at(5.9f, 8.2f, 0), .03f, kIron);
    }
    for (float x : { 2.5f, 9.3f }) {
        const float y = 5.95f;
        rod(q.of(K::Ironwork), o.at(x, y + .4f, .05f), o.at(x, y + 1.7f, 1.5f), .03f, .03f, kIron, 6);
        const Vec3 p = o.at(x, y + 1.6f, 1.4f), u = o.n;
        for (float s : { 1.0f, -1.0f })
            facing(q.of(K::Plaster), o.r * s, p, p - u * 1.0f - kUp * .75f, p - u * 1.0f - kUp * 1.95f, p - kUp * 1.2f,
                   x < 5 ? kDamask * 1.5f : kGreenBaize * 1.8f);
    }
    w.s.lamp(o.at(5.9f, 3.1f, .9f), 75, 8);
    for (int i = 0; i < 2; ++i) {                                  // the windows: tonight's best on a stand
        const Face f = w.stand(2.55f + 6.7f * (float)i, kFoot, 1.35f, kToFront);
        crate(w.thing(f).of(K::Plaster), f, -.45f, .45f, 0, .75f, -.3f, .3f, kDamask, kNoFoot);
        lot(w.thing(f), i ? 5 : 3, f.at(0, .75f, 0), f.r, f.n);
        solidOn(w.s, f, -.45f, .45f, 0, 1.2f, -.3f, .3f);
        w.h.lamp(f.at(0, 2.7f, .1f), 30, 4);
        w.person(o, 2.55f + 6.7f * (float)i, .9f, Act::Look, i ? "nose to nose with a marble man" : "remembering that his aunt had one", true);
    }
    showroom(w, a);
    saleroom(w, s_);
    backStore(w, c);
    w.label("Hammer and Daughters", .5f * W, 14);
}

void auctionMoves(VenueMoves& m) {
    int lots[kLotsMade], names[kLotsMade], digit[10], dish_, swing, paddle, ham;
    for (int i = 0; i < kLotsMade; ++i) {
        NyPart q;
        lot(q, i, Vec3(), Vec3(1, 0, 0), Vec3(0, 0, 1));
        lots[i] = m.add(std::move(q), 30);
        NyPart t;
        named(t.glow, { Vec3(), Vec3(1, 0, 0), Vec3(0, 0, -1), 0 }, 0, 0, .2f, 1.8f, kLotName[i], .01f, kNeonGold);
        names[i] = m.add(std::move(t), 30, true);
    }
    for (int i = 0; i < 10; ++i) {
        NyPart q;
        const char t[2] = { (char)('0' + i), 0 };
        letters(q.glow, { Vec3(), Vec3(1, 0, 0), Vec3(0, 0, -1), 0 }, 0, 0, .44f, t, .01f, kNeonGold, .13f);
        digit[i] = m.add(std::move(q), 30, true);
    }
    {
        NyPart q;
        rod(q.of(K::Wood), Vec3(0, -.05f, 0), Vec3(), .44f, .44f, kGreenBaize * 1.6f, 24);
        rod(q.of(K::Metal), Vec3(0, -.06f, 0), Vec3(0, -.01f, 0), .455f, .455f, kGiltA, 24);
        dish_ = m.add(std::move(q), 26);
    }
    {
        NyPart q;
        beam(q.of(K::Wood), Vec3(0, -.72f, 0), Vec3(), .006f, kOak * 1.6f);
        rod(q.of(K::Metal), Vec3(-.01f, -.75f, 0), Vec3(.01f, -.75f, 0), .06f, .06f, kGiltA * 1.3f, 13);
        swing = m.add(std::move(q), 16);
    }
    {
        NyPart q;
        beam(q.of(K::Wood), Vec3(), Vec3(0, .22f, 0), .012f, kOak);
        rod(q.of(K::Paper), Vec3(0, .32f, -.006f), Vec3(0, .32f, .006f), .12f, .12f, kPaper, 14);
        paddle = m.add(std::move(q), 24);
    }
    {
        NyPart q;
        rod(q.of(K::Varnished), Vec3(0, .02f, -.06f), Vec3(0, .02f, .06f), .035f, .035f, kMahog * 2, 10);
        rod(q.of(K::Varnished), Vec3(), Vec3(.17f, .02f, 0), .010f, .013f, kMahog * 2, 7);
        ham = m.add(std::move(q), 18);
    }
    m.each([=](VenueNow& n) {
        for (const Tall& k : kClocks) {                             // these hang in the plane of their own faces: along v
            const float a = .13f * std::sin(PI * n.t * k.beat);
            n.frame(swing, Vec3(1, 0, 0), Vec3(0, std::cos(a), std::sin(a)), Vec3(0, -std::sin(a), std::cos(a)),
                    Vec3(.4f + .05f + .10f, kFoot + 1.53f, k.v));
        }
        if (n.eye.z < 5) return;
        // One lot lasts 24 seconds: brought in, bid up in jumps, and a blow of the hammer.
        const float s = n.t / 24, p = frac(s);
        const int which = (int)std::fmod(whole(s), (float)kLotsMade), bids = (int)(ease(std::min(1.0f, p / .78f)) * 11);
        n.at(dish_, kTable.x, kTable.y + .02f, kTable.z, .5f * n.t);
        const float in = ease(p / .05f) * (1 - ease((p - .95f) / .05f));
        if (in > .1f) n.at(lots[which], kTable.x, kTable.y + .02f, kTable.z, .5f * n.t, in);
        int price = (which * 7 + 3) * 50;
        for (int i = 0; i < bids; ++i) price += price < 1000 ? 50 : 100;
        n.at(names[which], 9.95f, kFoot + 2.55f, kSaleB - .165f);
        for (int i = 0, rest = price; rest > 0; ++i, rest /= 10) n.at(digit[rest % 10], 9.95f + .72f - .42f * (float)i, kFoot + 3.0f, kSaleB - .165f);
        const uint32_t who = (uint32_t)(which * 31 + bids);         // whoever bids holds up a number
        if (p < .8f && p > .06f) {
            const int row = (int)(5 * spread(who)), i = (int)(8 * spread(who + 5)), c = i + (i > 3);
            n.at(paddle, 1.72f + .66f * (float)c + (c > 4 ? .15f : 0.0f), kFoot + 1.32f + .1f * std::sin(9 * n.t), 10.95f + 1.12f * (float)row);
        }
        const float knock = p > .84f && p < .90f ? std::fabs(std::sin((p - .84f) / .06f * PI * 3)) : 0;
        n.spun(ham, 2.92f, kFoot + 1.42f + .16f * knock, 18.78f, 2, .7f * knock);
    });
}

} } // namespace pm::nyven
