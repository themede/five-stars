// NyVenueBooks.cpp - Quillfeather: old books on two floors, a hole in the upper one to look
// down through, ladders, a cat that owns the counter and a clock nobody has set.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kUpper = 4.45f, kLow = 3.95f, kTopY = 8.1f, kBackV = 25.6f;
const Vec3 kShelfWood(.23f, .12f, .06f), kMoss(.16f, .22f, .13f), kOldGold(.52f, .37f, .14f);
const Vec3 kClock(8.95f, kFoot, 11.0f), kCatOn(3.0f, kFoot + 1.08f, 4.55f), kGlobe(2.6f, kUpper, 4.0f);

void heap(Mesh& m, const Vec3& o, Dice& g, int n, float r) {       // books lying on each other, each a little askew
    static const Vec3 cloth[7] = { { .36f, .07f, .05f }, { .07f, .15f, .11f }, { .10f, .12f, .26f }, { .46f, .32f, .13f },
                                   { .22f, .13f, .08f }, { .56f, .49f, .36f }, { .13f, .13f, .13f } };
    float y = 0;
    for (int i = 0; i < n; ++i) {
        const float a = g.in(-.45f, .45f), h = g.in(.018f, .035f), w = r * g.in(.7f, 1.05f);
        const Vec3 x(std::cos(a), 0, std::sin(a)), z(-std::sin(a), 0, std::cos(a)), c = o + kUp * (y + h);
        block(m, c, x * w, kUp * h, z * (w * .72f), cloth[g.n(7)]);
        facing(m, z, c + z * (w * .72f + .008f) - x * (w * .96f) - kUp * (h * .7f), c + z * (w * .72f + .008f) + x * (w * .96f) - kUp * (h * .7f),
               c + z * (w * .72f + .008f) + x * (w * .96f) + kUp * (h * .7f), c + z * (w * .72f + .008f) - x * (w * .96f) + kUp * (h * .7f), kPaper);
        y += 2 * h;
    }
}
void wallOfBooks(VenueHouse& w, const Face& f, float a, float b, int shelves) {
    const float x0 = std::min(a, b), x1 = std::max(a, b);
    books(w.h, f, x0, x1, 0, shelves, .40f, .075f, kShelfWood);
    solidOn(w.s, f, x0, x1, 0, .40f * (float)shelves + .1f, 0, .37f);
}
// Two backs together, a sign on the end, heaps on top.
void stack(VenueHouse& w, const Face& f, float len, int shelves, const char* what, uint32_t seed) {
    for (const Face& s : { f, turnedBack(f) }) books(w.h, s, -.5f * len, .5f * len, 0, shelves, .38f, .08f, kShelfWood);
    const float h = .38f * (float)shelves + .12f;
    solidOn(w.s, f, -.5f * len, .5f * len, 0, h, -.36f, .36f);
    NyPart& q = w.thing(f);
    Dice g(seed);
    crate(q.of(K::Wood), f, -.5f * len, .5f * len, h, h + .03f, -.37f, .37f, kShelfWood * 1.2f, 0);
    for (float x = -.5f * len + .3f; x < .5f * len - .2f; x += .62f)
        if (g.chance(.7f)) heap(q.of(K::Plaster), f.at(x, h + .03f, g.in(-.12f, .12f)), g, 1 + g.n(4), .13f);
    for (float e : { -1.0f, 1.0f }) {
        const Face s{ f.at(.5f * len * e, 0, 0), f.n * -e, f.r * e, 0 };
        crate(q.of(K::Wood), s, -.36f, .36f, 0, h, 0, .03f, kShelfWood * 1.1f, kNoFoot);
        crate(q.of(K::Wood), s, -.30f, .30f, h - .34f, h - .12f, .03f, .045f, kMoss, 0);
        written(q.of(K::Plaster), s, 0, h - .28f, .10f, .52f, what, .05f, kOldGold * 1.2f);
    }
    w.person(f, .18f * len, .72f, Act::Look, "reading what he will not buy", true);
    w.person(turnedBack(f), .2f * len, .72f, Act::Look, "looking for volume three", true);
}
void ladder(VenueHouse& w, const Face& f, float x) {
    NyPart& q = w.h.things.at(f.at(x, 0, 0));
    for (float s : { -.22f, .22f }) beam(q.of(K::Wood), f.at(x + s, 0, .95f), f.at(x + s, 2.75f, .42f), .022f, kOak * 1.2f);
    for (int i = 0; i < 9; ++i) {
        const float t = (.2f + .27f * (float)i) / 2.75f;
        beam(q.of(K::Wood), f.at(x - .22f, 2.75f * t, .95f - .53f * t), f.at(x + .22f, 2.75f * t, .95f - .53f * t), .015f, kOak * 1.3f);
    }
    solidOn(w.s, f, x - .22f, x + .22f, 0, 2.0f, .5f, .92f);
}
void barrow(VenueHouse& w, const Face& f, float x, uint32_t seed, const char* price) {      // the penny boxes on the pavement
    NyPart& q = w.s.fine.at(f.at(x, 0, 0));
    Dice g(seed);
    static const Vec3 cloth[6] = { { .42f, .08f, .06f }, { .08f, .18f, .13f }, { .12f, .14f, .32f },
                                   { .52f, .36f, .14f }, { .26f, .15f, .09f }, { .58f, .52f, .40f } };
    crate(q.of(K::Wood), f, x - 1.0f, x + 1.0f, .55f, .62f, .15f, .85f, kMoss * 1.5f, 0);
    for (float a : { -.95f, .95f }) crate(q.of(K::Wood), f, x + a - .03f, x + a + .03f, 0, .85f, .15f, .85f, kMoss * 1.5f, kNoFoot);
    for (int r = 0; r < 2; ++r) for (float u = x - .9f; u < x + .86f;) {
        const float t = g.in(.03f, .06f), h = g.in(.18f, .26f);
        crate(q.of(K::Plaster), f, u, u + t, .62f, .62f + h, .20f + .32f * (float)r, .46f + .32f * (float)r, cloth[g.n(6)]);
        u += t + .006f;
    }
    priceCard(q.of(K::Plaster), f, x, .62f, .86f, .3f, kPaper);
    solidOn(w.s, f, x - 1.0f, x + 1.0f, 0, .85f, .15f, .85f);
    w.person(f, x + .3f, 1.3f, Act::Look, price, true);
}
}

void oldBooks(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Books, out, plan, 661, 20, 40);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 9.0f, .4f, D }, K::Brick, kBrick * .9f, .8f);
    w.base(house, K::Stone, kLimeDark, .5f);
    Finish room = finish(Vec3(.50f, .42f, .28f), 0, kShelfWood, Ground::Boards, Vec3(.24f, .14f, .07f), Vec3(.20f, .115f, .06f));
    room.grain = .18f; room.dress.trim = kShelfWood * 1.3f; room.dress.crown = .18f; room.ceiling = Vec3(.52f, .47f, .36f);
    Finish upper = room;
    upper.dress.wall = kMoss * 1.7f;
    const int low = w.space({ .4f, R, kFoot, kLow, .8f, kBackV }, room, "Quillfeather Books", .2f, .8f);
    const int up = w.space({ .4f, R, kUpper, kTopY, .8f, kBackV }, upper, "Quillfeather, upstairs", .22f, .85f);
    const Box3 light{ 3.0f, 6.4f, kLow, kUpper, 7.6f, 13.4f }, well{ 7.75f, R, kLow, kUpper, 14.9f, 19.7f };
    for (const Box3* h : { &light, &well }) { w.at(low).above.push_back(*h); w.at(up).holes.push_back(*h); w.carve(*h); }
    guard(w, light, kUpper, nya::Rail::Iron);
    w.entrance(house, low, 0, 3.9f, 5.4f, 2.4f, kMoss * 1.4f);
    w.glass(low, 0, .8f, 3.4f, .7f, 3.1f, 4, 3, kMoss * 1.4f);
    w.glass(low, 0, 6.0f, 8.7f, .7f, 3.1f, 4, 3, kMoss * 1.4f);
    w.glass(up, 0, 1.6f, 7.9f, kUpper + .6f, kTopY - .5f, 7, 3, kMoss * 1.4f);
    w.raise();

    // ---- the front: a great arch of small panes over a shop painted green, an open book in gold
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(4, 0, 0));
    for (float x : { .3f, 3.55f, 5.7f, W - .3f }) pilasterOn(w, o, x, .17f, .1f, 3.3f, .14f, kMoss * 1.4f);
    bar(s.of(K::Wood), o, 0, W, 3.3f, 3.95f, 0, .2f, kMoss * 1.2f, 0);
    named(s.of(K::Metal), o, .5f * W, 3.42f, .42f, 7.6f, "QUILLFEATHER BOOKS", .22f, kOldGold * 1.3f);
    course(w, o, 0, W, 3.95f, .15f, .34f, kMoss);
    course(w, o, 0, W, 8.5f, .45f, .45f, kLimeDark);
    quoins(w, o, 0, 4.2f, 8.4f, .5f, kLimeDark, false);
    quoins(w, o, W, 4.2f, 8.4f, .5f, kLimeDark, true);
    for (float e : { -1.0f, 1.0f }) {                              // the sign: a book hung open over the street
        const Vec3 c = o.at(1.0f, 5.5f, 1.0f), n = o.n * (.5f * e) + kUp * .06f;
        for (int k = 0; k < 2; ++k)
            facing(s.of(K::Plaster), o.r * (k ? 1.0f : -1.0f), c, c + n * 1.3f + o.r * .10f, c + n * 1.3f + o.r * .10f + kUp * .8f, c + kUp * .72f,
                   k ? kOldGold * 1.2f : kPaper);
        for (int i = 0; i < 4; ++i)
            beam(s.of(K::Plaster), c + n * .25f + kUp * (.15f + .13f * (float)i) - o.r * .0f,
                 c + n * 1.1f + o.r * .07f + kUp * (.17f + .14f * (float)i), .012f, kSlate);
    }
    rod(s.of(K::Ironwork), o.at(1.0f, 6.4f, 0), o.at(1.0f, 6.4f, 1.7f), .025f, .025f, kIron, 6);
    for (float d : { .5f, 1.5f }) rod(s.of(K::Ironwork), o.at(1.05f, 6.4f, d), o.at(1.05f, 6.25f, d), .01f, .01f, kIron, 5);
    barrow(w, o, 2.0f, 5, "turning over the penny books");
    barrow(w, o, 7.6f, 9, "reading in the street");
    w.s.lamp(o.at(4.6f, 2.9f, .8f), 60, 7);
    awning(w, o, .7f, 3.5f, 3.3f, 1.2f, .5f, kMoss * 1.5f, kPaper, 9);
    awning(w, o, 5.9f, 8.8f, 3.3f, 1.2f, .5f, kMoss * 1.5f, kPaper, 9);
    for (float u : { 2.1f, 7.35f }) {                              // what is in the window
        const Face f = w.stand(u, kFoot, 1.15f, kToFront);
        crate(w.thing(f).of(K::Wood), f, -1.2f, 1.2f, 0, .55f, -.3f, .3f, kShelfWood, kNoFoot);
        Dice g((uint32_t)(u * 10));
        for (int i = 0; i < 6; ++i) heap(w.thing(f).of(K::Plaster), f.at(-1.0f + .4f * (float)i, .55f, g.in(-.1f, .1f)), g, 1 + g.n(7), .15f);
        solidOn(w.s, f, -1.2f, 1.2f, 0, .9f, -.3f, .3f);
    }

    // ---- downstairs: the counter by the door, stacks across, a stair up the right wall
    {
        const Face l = w.wallOf(low, 3), r = w.wallOf(low, 1), b = w.wallOf(low, 2);
        wallOfBooks(w, l, w.x(low, 3, 2.0f), w.x(low, 3, 24.8f), 8);
        wallOfBooks(w, r, w.x(low, 1, 2.0f), w.x(low, 1, 10.2f), 8);
        wallOfBooks(w, r, w.x(low, 1, 12.0f), w.x(low, 1, 14.6f), 8);
        wallOfBooks(w, b, w.x(low, 2, .8f), w.x(low, 2, 7.2f), 8);
        const Face c = w.stand(2.7f, kFoot, 4.8f, kToRight);
        buffet(w, c, -1.5f, 1.5f, 1.05f, .6f, K::Wood, kShelfWood * 1.4f, kMoss, 5);
        NyPart& q = w.thing(c);
        Dice g(44);
        till(q, turnedBack(c), -.9f, 1.05f, .3f);
        heap(q.of(K::Plaster), c.at(1.15f, 1.05f, -.3f), g, 6, .14f);
        heap(q.of(K::Plaster), c.at(-.85f, 1.05f, -.2f), g, 3, .13f);
        deskLamp(q, c.at(.75f, 1.05f, -.35f), c.r * -1.0f, kMoss * 2);
        serve(w, c, 0, .75f, NyUse::Shop, (int)ShopKind::Books, "Quillfeather Books");
        w.person(c, -.2f, -.95f, Act::Work, "pencilling a price inside the cover");
        w.person(c, .7f, .7f, Act::Stand, "buying back his own book", true);
        stack(w, w.stand(5.4f, kFoot, 9.9f, kToRight), 3.8f, 5, "POETRY", 1);
        stack(w, w.stand(3.4f, kFoot, 13.9f, kToRight), 3.6f, 5, "TRAVEL", 2);
        stack(w, w.stand(5.7f, kFoot, 15.4f, kToRight), 3.8f, 5, "HISTORY", 3);
        stack(w, w.stand(3.4f, kFoot, 19.3f, kToRight), 3.8f, 5, "NOVELS A TO M", 4);
        stack(w, w.stand(5.7f, kFoot, 20.6f, kToRight), 3.4f, 5, "NOVELS N TO Z", 5);
        ladder(w, l, w.x(low, 3, 8.6f));
        ladder(w, b, w.x(low, 2, 5.2f));
        steps(w, w.stand(.5f * (7.75f + R), kFoot, 22.4f, kToFront), R - 7.75f - .02f, kUpper - kFoot, .31f, kShelfWood * 1.7f, kShelfWood, 1);
        railing(w.h, w.h.at(7.70f, kUpper, 14.95f), w.h.at(7.70f, kUpper, 19.7f), 1.05f, nya::Rail::Iron);
        railing(w.h, w.h.at(7.72f, kUpper, 19.76f), w.h.at(R, kUpper, 19.76f), 1.05f, nya::Rail::Iron);
        for (int i = 0; i < 12; ++i)
            heap(w.of3(w.h.at(8.8f, 0, 21), K::Plaster), w.h.at(8.95f, kFoot + .1865f * (float)(i + 1), 22.25f - .31f * (float)i), g, 1 + g.n(4),
                 .11f);    // on every step somebody has put some down
        for (int i = 0; i < 7; ++i)
            heap(w.of3(w.h.at(6.8f, 0, 23), K::Plaster), w.h.at(6.0f + .32f * (float)(i % 4), kFoot, 23.5f + .4f * (float)(i / 4)), g, 6 + g.n(12),
                 .15f);
        w.s.solid(5.8f, 7.15f, kFoot, kFoot + .7f, 23.3f, 24.1f, Surface::Default);
        chair(w.thing(w.stand(7.5f, kFoot, 7.4f, kToLeft)), w.stand(7.5f, kFoot, 7.4f, kToLeft), Seat::Club, kLeather);
        w.person(w.stand(7.5f, kFoot, 7.4f, kToLeft), 0, .05f, Act::Sit, "asleep over chapter two");
        // The long clock between the shelves: its pendulum swings (moves).
        const Face k = shifted(r, w.x(low, 1, 11.1f), .03f);
        NyPart& t = w.thing(k);
        crate(t.of(K::Wood), k, -.26f, .26f, 0, .5f, 0, .32f, kShelfWood * 1.7f, kNoFoot);
        for (float x : { -.22f, .18f }) crate(t.of(K::Wood), k, x, x + .04f, .5f, 1.6f, 0, .26f, kShelfWood * 1.7f, 0);
        panel(t.of(K::Wood), k, -.18f, .18f, .5f, 1.6f, .02f, kShelfWood * .7f);
        crate(t.of(K::Wood), k, -.28f, .28f, 1.6f, 2.15f, 0, .32f, kShelfWood * 1.7f, 0);
        for (int i = 0; i < 3; ++i)
            crate(t.of(K::Wood), k, -.22f + .07f * (float)i, .22f - .07f * (float)i, 2.15f + .06f * (float)i, 2.21f + .06f * (float)i, .02f, .30f,
                  kShelfWood * 1.9f);
        dial(t.of(K::Metal), t.glow, k.at(0, 1.88f, .325f), k.r, k.n, .21f, kOldGold);
        solidOn(w.s, k, -.28f, .28f, 0, 2.15f, 0, .34f);
        look(w, k, 0, .95f, "The clock is right twice a day");
        for (float v : { 3.4f, 16.6f, 22.8f }) pendant(w.h, w.h.at(4.6f, kLow, v), .55f, .28f, nya::Light::Dish, 80);
        pendant(w.h, w.h.at(4.7f, kTopY, 10.5f), 4.3f, .55f, nya::Light::Rings, 140);
        for (float v : { 8.0f, 20.0f }) globe(w, 7.2f, kLow, v, .13f, 45, .5f);
        extinguisher(w, r, w.x(low, 1, 24.6f));
    }
    // ---- upstairs: maps, prints and the good chairs
    {
        const Face l = w.wallOf(up, 3), r = w.wallOf(up, 1), b = w.wallOf(up, 2);
        wallOfBooks(w, l, w.x(up, 3, 5.0f), w.x(up, 3, 24.8f), 8);
        wallOfBooks(w, r, w.x(up, 1, 3.0f), w.x(up, 1, 13.8f), 8);
        wallOfBooks(w, b, w.x(up, 2, .8f), w.x(up, 2, 8.8f), 8);
        stack(w, w.stand(4.8f, kUpper, 16.7f, kToRight), 3.8f, 5, "SCIENCE", 6);
        stack(w, w.stand(4.8f, kUpper, 21.2f, kToRight), 3.4f, 5, "THE SEA", 7);
        ladder(w, l, w.x(up, 3, 15.0f));
        ladder(w, r, w.x(up, 1, 7.0f));
        rug(w, 2.4f, 7.2f, 1.6f, 6.6f, kUpper, Vec3(.32f, .07f, .06f), kOldGold);
        const Face a = w.stand(6.3f, kUpper, 2.4f, kToLeft), c = w.stand(6.3f, kUpper, 5.6f, kToLeft);
        for (const Face& f : { a, c }) {
            chair(w.thing(f), f, Seat::Club, kLeather * 1.3f);
            w.person(f, 0, .05f, Act::Sit, "reading as if at home");
            solidOn(w.s, f, -.35f, .35f, 0, .42f, -.38f, .25f, Surface::Default);
        }
        sit(w, a, 0, .75f, "The good chair, by the window");
        roundTable(w.h.thing(6.3f, 4.0f), w.h.at(6.3f, kUpper, 4.0f), .36f, kShelfWood * 1.6f, false);
        Dice g(71);
        heap(w.of3(w.h.at(6.3f, 0, 4), K::Plaster), w.h.at(6.3f, kUpper + .75f, 4.0f), g, 5, .13f);
        w.s.solid(6.05f, 6.55f, kUpper, kUpper + .75f, 3.75f, 4.25f);
        // Maps in a wide chest of drawers, one open on top; a globe in its cradle (it turns).
        const Face m = w.stand(4.6f, kUpper, 14.1f, kToFront);
        NyPart& q = w.thing(shifted(l, w.x(up, 3, 3.2f), 0));
        const Face chest = shifted(l, w.x(up, 3, 3.4f), .05f);
        crate(q.of(K::Wood), chest, -1.2f, 1.2f, 0, .95f, 0, .8f, kShelfWood * 1.5f, kNoFoot);
        for (int i = 0; i < 7; ++i) {
            bar(q.of(K::Wood), chest, -1.14f, 1.14f, .08f + .12f * (float)i, .18f + .12f * (float)i, .8f, .82f, kShelfWood * 1.9f, 0);
            for (float x : { -.6f, .6f })
                bar(q.of(K::Metal), chest, x - .07f, x + .07f, .115f + .12f * (float)i, .14f + .12f * (float)i, .82f, .845f, kOldGold, 0);
        }
        facing(q.of(K::Plaster), kUp, chest.at(-.9f, .955f, .08f), chest.at(.6f, .955f, .08f), chest.at(.6f, .955f, .7f), chest.at(-.9f, .955f, .7f),
               Vec3(.60f, .52f, .36f));
        for (int i = 0; i < 6; ++i)
            blob(q.of(K::Plaster), chest.at(-.6f + .21f * (float)i, .957f, .3f + .1f * (float)(i % 3)), chest.r * .13f, kUp * .002f, chest.n * .08f,
                 i & 1 ? kMoss * 2 : Vec3(.44f, .34f, .20f), 2, 8);
        solidOn(w.s, chest, -1.2f, 1.2f, 0, .95f, 0, .82f);
        look(w, chest, 0, 1.4f, "A map with a coast that is no longer there");
        w.person(chest, -.7f, 1.25f, Act::Look, "following a river with a finger", true);
        (void)m;
        const Vec3 gl = w.h.at(kGlobe.x, kGlobe.y, kGlobe.z + 1.6f);
        for (int i = 0; i < 3; ++i) {
            const float t = 2.09f * (float)i;
            beam(w.of3(gl, K::Wood), gl + Vec3(.3f * std::sin(t), 0, .3f * std::cos(t)), gl + Vec3(.4f * std::sin(t), .72f, .4f * std::cos(t)), .025f,
                 kShelfWood * 1.6f);
        }
        lathe(w.of3(gl, K::Wood), gl + kUp * .72f, { { .40f, 0 }, { .50f, 0 }, { .50f, .04f }, { .40f, .04f } }, kShelfWood * 1.7f, 18);
        w.s.solid(kGlobe.x - .38f, kGlobe.x + .38f, kUpper, kUpper + 1.1f, kGlobe.z + 1.22f, kGlobe.z + 1.98f);
        for (int i = 0; i < 4; ++i)
            painting(w.h, r, w.x(up, 1, 20.2f + 1.35f * (float)i), 1.3f, .8f, 1.0f, i & 1 ? Picture::Chart : Picture::Portrait, kOldGold);
        const Face d = shifted(r, w.x(up, 1, 22.4f), 1.7f);
        desk(w, d, 1.5f, Desk::Clerk, false);
        deskChair(w, shifted(d, 0, -1.15f), kLeather);
        w.person(shifted(d, 0, -1.15f), 0, 0, Act::Sit, "mending a spine with glue");
        serve(w, d, 0, .65f, NyUse::Work, kFinds, "Find the missing volume");
        for (float v : { 4.0f, 19.0f, 23.6f }) pendant(w.h, w.h.at(4.7f, kTopY, v), .7f, .3f, nya::Light::Globe, 75);
        w.person(6.9f, kUpper, 10.4f, kToLeft, Act::Look, "leaning over to see who came in");
        w.person(2.4f, kUpper, 11.6f, kToRight, Act::Look, "whispering over the rail");
    }
    w.label("Quillfeather Books", .5f * W, 14);
}

void oldBooksMoves(VenueMoves& m) {
    int pendulum, cat, tail, world;
    {
        NyPart q;
        beam(q.of(K::Wood), Vec3(0, -.80f, 0), Vec3(), .008f, kOak * 1.4f);
        rod(q.of(K::Metal), Vec3(0, -.84f, -.012f), Vec3(0, -.84f, .012f), .075f, .075f, kOldGold * 1.3f, 14);
        pendulum = m.add(std::move(q), 18);
    }
    const Vec3 fur(.44f, .22f, .07f);
    {
        NyPart q;                                                  // asleep in a ring, its nose at +z; it breathes
        Mesh& c = q.of(K::Plaster);
        for (int i = 0; i < 9; ++i) {
            const float a = -.4f + .62f * (float)i, r = .115f - .006f * std::fabs((float)i - 4);
            ball(c, Vec3(.13f * std::cos(a), .075f, .13f * std::sin(a)), Vec3(r * .85f, .078f, r * .85f), i % 3 == 1 ? fur * 1.35f : fur, 5, 8);
        }
        const Vec3 h(.02f, .10f, .20f);
        ball(c, h, Vec3(.062f, .055f, .06f), fur, 5, 9);
        for (float e : { -1.0f, 1.0f })
            for (float k : { 1.0f, -1.0f })
                tri(c, Vec3(0, 0, k), h + Vec3(.02f * e, .04f, 0), h + Vec3(.058f * e, .03f, 0), h + Vec3(.05f * e, .09f, 0), fur * .8f);
        ball(c, h + Vec3(0, -.01f, .058f), Vec3(.010f, .008f, .008f), Vec3(.60f, .30f, .28f), 2, 5);
        cat = m.add(std::move(q), 14);
    }
    {
        NyPart q;                                                  // the tail hangs over the edge of the counter, swinging from its root
        Vec3 p;
        for (int i = 0; i < 7; ++i) {
            const float t = (float)(i + 1) / 7;
            const Vec3 n(0, -.30f * t, .05f * std::sin(5 * t));
            rod(q.of(K::Plaster), p, n, .021f - .0015f * (float)i, .020f - .0015f * (float)i, i & 1 ? fur * 1.35f : fur, 6);
            p = n;
        }
        ball(q.of(K::Plaster), p, Vec3(.014f, .02f, .014f), fur * 1.35f, 3, 6);
        tail = m.add(std::move(q), 14);
    }
    {
        NyPart q;                                                  // the world of an earlier century, brown seas
        Mesh& c = q.of(K::Plaster);
        ball(c, Vec3(), Vec3(.36f, .36f, .36f), Vec3(.42f, .38f, .26f), 12, 18);
        Dice g(12);
        for (int i = 0; i < 16; ++i) {
            const float a = g.in(0, TWO_PI), b = g.in(-1.1f, 1.1f);
            const Vec3 n(std::cos(b) * std::cos(a), std::sin(b), std::cos(b) * std::sin(a)), x = normalize(cross(kUp, n)), y = cross(n, x);
            blob(c, n * .352f, x * g.in(.05f, .13f), y * g.in(.04f, .11f), n * .012f, i & 1 ? kMoss * 2.2f : Vec3(.50f, .28f, .12f), 4, 9);
        }
        lathe(q.of(K::Metal), Vec3(), { { .366f, -.006f }, { .366f, .006f } }, kOldGold, 20);
        world = m.add(std::move(q), 20);
    }
    m.each([=, &m](VenueNow& n) {
        n.spun(pendulum, 8.90f, kClock.y + 1.56f, kClock.z + .1f, 0, .11f * std::sin(PI * n.t));
        const float breath = 1 + .025f * std::sin(1.6f * n.t);
        n.frame(cat, Vec3(1.15f, 0, 0), Vec3(0, 1.15f * breath, 0), Vec3(0, 0, 1.15f), Vec3(2.42f, kFoot + 1.052f, 5.1f));
        const float flick = .16f * std::sin(1.1f * n.t) + (std::fmod(n.t, 9.0f) < 1.2f ? .35f * std::sin(8 * n.t) : 0.0f);
        n.spun(tail, 2.73f, kFoot + 1.07f, 4.95f, 0, flick, 0);
        if (n.eye.y > 3) n.at(world, kGlobe.x, kUpper + .86f, kGlobe.z + 1.6f, .12f * n.t);
        for (float v : { 6.2f, 18.4f }) fanAt(m, n, 6.4f, kTopY, v, 1.3f);
    });
}

} } // namespace pm::nyven
