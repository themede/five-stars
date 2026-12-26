// QueensRepair.cpp - two blocks where the borough takes its cars: low workshops shoulder
// to shoulder round the edge, every trade with its own front, and through the middle of
// each block a lane of mud with whatever has not been mended yet.
//
// A shop is a wall with one or two roller doors standing open on a bay six metres deep:
// a body can step in off the forecourt; what is behind the bay is solid.
#include "QueensRepairKit.h"

namespace pm { namespace queenspart {
using namespace works;
namespace {
enum class Trade { Tyres, Mufflers, Gears, Glass, Coolers, Brakes, Radios, Seats, Parts, Dents, Count };
struct Kind { const char* sign; const char* under; Vec3 wall, board, paint; bool tin; };
const Kind kKinds[(int)Trade::Count] = {
    { "TIRES", "NEW AND USED - FLAT FIX - OPEN LATE", { .62f, .46f, .08f }, { .70f, .52f, .05f }, { .05f, .05f, .05f }, false },
    { "MUFFLERS", "WELDING - CUSTOM PIPES - 20 MINUTES", { .40f, .42f, .43f }, { .50f, .05f, .04f }, { .72f, .70f, .62f }, true },
    { "TRANSMISSIONS", "REBUILT WHILE YOU WORRY", { .16f, .26f, .38f }, { .05f, .12f, .32f }, { .72f, .70f, .62f }, true },
    { "AUTO GLASS", "WINDSHIELDS - MIRRORS - WE COME TO YOU", { .52f, .54f, .52f }, { .08f, .34f, .42f }, { .72f, .72f, .70f }, false },
    { "RADIATORS", "COOL HEADS SINCE 1981", { .40f, .20f, .13f }, { .62f, .60f, .52f }, { .46f, .06f, .04f }, true },
    { "BRAKES", "IF YOU CAN STOP YOU CAN COME IN", { .50f, .14f, .10f }, { .05f, .05f, .055f }, { .74f, .54f, .08f }, false },
    { "ALARMS & RADIOS", "LOUDER - TINTED WINDOWS - REMOTE START", { .20f, .14f, .30f }, { .22f, .06f, .34f }, { .20f, .66f, .60f }, false },
    { "UPHOLSTERY", "SEATS - ROOFS - BOATS TOO", { .42f, .32f, .20f }, { .10f, .26f, .16f }, { .70f, .62f, .44f }, false },
    { "USED PARTS", "DOORS - ENGINES - THAT ONE LITTLE CLIP", { .30f, .34f, .28f }, { .72f, .68f, .56f }, { .06f, .16f, .10f }, true },
    { "DENTS OUT", "INSURANCE JOBS - PAINT TO MATCH", { .10f, .32f, .30f }, { .72f, .30f, .04f }, { .74f, .72f, .66f }, true } };
const char* const kOwners[] = { "ROJAS", "KOWAL", "SINGH", "PAPPAS", "HUANG", "OKAFOR", "VARGA", "BEDOYA", "HADDAD", "PETROV", "NKEMA", "SALAZAR",
        "FARAH", "DOYLE", "TORRES", "QURESHI", "BAPTISTE",
                                "ILIEV", "MORA", "CHAUDHRY", "ESPINAL", "LINDQVIST", "YOO", "ARDITI", "ZAMORA", "TRAN", "GRECO", "MENSAH", "OSEI",
                                    "CASTANO", "BLAKE", "RAHMAN", "SOTO", "VIDAL", "KURT", "NOWAK" };

void exhausts(Pen& p, float x0, float x1, float y, float z, uint32_t& seed) {
    for (float x = x0; x < x1; x += .34f) {
        const float r = pick(seed, .07f, .13f), l = pick(seed, .5f, .9f);
        p.pipe(K::Brushed, Vec3(x, y - l, z), Vec3(x, y, z), r, rnd(seed) < .3f ? kRust : ink::steel, 7);
        p.disc(p.of(K::Ironwork), Vec3(x, y - l, z), Vec3(0, -1, 0), r, ink::iron, 7);
        p.pipe(K::Brushed, Vec3(x, y - l - .45f, z), Vec3(x, y - l, z), .025f, ink::steel, 4);
        p.pipe(K::Brushed, Vec3(x, y, z), Vec3(x, y + .25f, z), .025f, ink::steel, 4);
    }
}
// What one sees standing in the door: the trade's stock along the back and sides of the bay.
void bay(Hand& h, Trade t, float x0, float x1, float back, float front, uint32_t& seed) {
    Pen& k = h.bits; const float mid = .5f * (x0 + x1);
    Dice g(seed);
    switch (t) {
    case Trade::Tyres: tyreWall(k, x0 + .1f, x1 - .1f, .05f, 4, back + .02f);
    for (float z = back + .8f; z < front - 1.2f; z += .75f) tyreStack(k, x0 + .4f, z, 3 + dice(seed, 5));
    k.slab(K::Enamel, mid - .4f, mid + .4f, .04f, .95f, back + 1.6f, back + 2.4f, ink::red);
    tyre(k, Vec3(mid, 1.3f, back + 2.0f), Vec3(1, 0, 0), .34f, .22f, true); break;
    case Trade::Mufflers: exhausts(k, x0 + .4f, x1 - .3f, 3.4f, back + .25f, seed);
    k.slab(K::Metal, x1 - 1.0f, x1 - .3f, .04f, 1.0f, back + .8f, back + 1.6f, ink::blue);
    for (float z : { .9f, 1.35f }) k.pipe(K::Metal, Vec3(x0 + .3f, .3f, back + z), Vec3(x0 + .3f, 1.7f, back + z), .13f,
        z > 1 ? ink::red : ink::green, 8); break;
    case Trade::Gears: for (int i = 0; i < 6; ++i) { const float x = lerpf(x0 + .5f, x1 - .5f, (float)(i % 3) * .5f), y = i < 3 ? .1f : 1.2f;
        k.turnedOn(K::Metal, x, y, back + .5f, { { .34f, 0 }, { .32f, .22f }, { .20f, .5f }, { .12f, .85f }, { 0, .85f } },
            i & 1 ? ink::steel : Vec3(.24f, .22f, .20f), 9);
    } k.slab(K::Ironwork, x0 + .1f, x1 - .1f, 1.08f, 1.16f, back + .05f, back + .95f, ink::iron, fAll); break;
    case Trade::Glass: for (int i = 0; i < 9; ++i) { const float x = lerpf(x0 + .4f, x1 - 1.0f, (float)i / 8.0f);
        k.sheet(k.of(K::Metal), Vec3(.9f, .2f, .3f), Vec3(x, .15f, back + .2f), Vec3(x + .12f, .15f, back + 1.5f),
            Vec3(x + .3f, 1.15f, back + 1.35f), Vec3(x + .18f, 1.15f, back + .3f), Vec3(.20f, .30f, .32f), true);
    } k.slab(K::Planks, x0 + .2f, x1 - .3f, .04f, .16f, back + .1f, back + 1.6f, kPlank);
    k.face(k.of(K::Metal), x0 + .6f, x1 - .6f, 1.7f, 2.9f, back + .03f, ink::mirror); break;
    case Trade::Coolers: for (int i = 0; i < 10; ++i) { const float x = lerpf(x0 + .5f, x1 - .5f, (float)(i % 5) / 4.0f), y = i < 5 ? .1f : 1.35f;
        k.slab(K::Ironwork, x - .34f, x + .34f, y, y + .8f, back + .1f, back + .2f, i % 3 ? Vec3(.46f, .27f, .10f) : ink::iron, fAll);
        k.slab(K::Brushed, x - .36f, x + .36f, y + .8f, y + .92f, back + .08f, back + .24f, ink::steel, fAll);
        for (int q = 1; q < 5; ++q) k.face(k.of(K::Metal), x - .32f, x + .32f, y + .16f * (float)q, y + .16f * (float)q + .02f, back + .205f,
            ink::black); } break;
    case Trade::Brakes: for (int i = 0; i < 12; ++i) { const float x = lerpf(x0 + .4f, x1 - .4f, (float)(i % 6) / 5.0f), y = i < 6 ? 1.5f : 2.3f;
        k.disc(k.of(K::Brushed), Vec3(x, y, back + .08f), Vec3(0, 0, 1), .19f, ink::steel, 12);
        k.disc(k.of(K::Ironwork), Vec3(x, y, back + .10f), Vec3(0, 0, 1), .09f, ink::iron, 8);
    } nyshop::shelves(k.in(mid, 0, back), g, x1 - x0 - .8f, { 1.2f, .4f, 3, ink::red, K::Enamel, .1f, true, false }, nyshop::Stock::Packs,
        nyshop::Stock::Cans); break;
    case Trade::Radios: for (int i = 0; i < 10; ++i) {
        const float x = lerpf(x0 + .5f, x1 - .5f, (float)(i % 5) / 4.0f), y = i < 5 ? .7f : 1.6f, r = i & 1 ? .32f : .24f;
        k.slab(K::Moulded, x - .38f, x + .38f, y - .4f, y + .4f, back, back + .35f, ink::black * 2);
        k.disc(k.of(K::Plaster), Vec3(x, y, back + .36f), Vec3(0, 0, 1), r, ink::steel * .5f, 12);
        k.disc(k.of(K::Chrome), Vec3(x, y, back + .37f), Vec3(0, 0, 1), .4f * r, i % 3 ? ink::chrome : ink::brass, 10);
    } k.slab(k.glow(), x0 + .3f, x1 - .3f, 2.75f, 2.80f, back + .02f, back + .06f, ink::neonPink, fAll & ~fB); break;
    case Trade::Seats: for (int i = 0; i < 4; ++i) { const float x = lerpf(x0 + .6f, x1 - .6f, (float)i / 3.0f);
        const Vec3 c = i == 0 ? ink::wine : i == 1 ? ink::cream : i == 2 ? ink::black * 2 : ink::green;
        k.slab(K::Plaster, x - .28f, x + .28f, .15f, .42f, back + .3f, back + .85f, c, fAll);
        k.slab(K::Plaster, x - .27f, x + .27f, .42f, 1.05f, back + .2f, back + .38f, c * .9f, fAll);
    } for (int i = 0; i < 7; ++i) k.pipe(K::Plaster, Vec3(x0 + .4f, 1.7f + .19f * (float)(i % 4), back + .3f + .2f * (float)(i / 4)),
        Vec3(x1 - .4f, 1.7f + .19f * (float)(i % 4), back + .3f + .2f * (float)(i / 4)), .085f, i & 1 ? ink::wine * 1.4f : i % 4 == 0 ? ink::blue :
        ink::oak, 6); break;
    case Trade::Parts: for (int i = 0; i < 6; ++i) { const float x = lerpf(x0 + .4f, x1 - .9f, (float)i / 5.0f);
        k.sheet(k.of(K::Metal), Vec3(1, 0, .3f), Vec3(x, .1f, back + .2f), Vec3(x + .15f, .1f, back + 1.3f), Vec3(x + .3f, 1.15f, back + 1.2f),
            Vec3(x + .2f, 1.15f, back + .3f), i % 4 == 0 ? ink::red : i % 4 == 1 ? ink::white : i % 4 == 2 ? ink::sky : ink::steel, true);
    } nyshop::shelves(k.in(mid, 0, back), g, x1 - x0 - .5f, { 3.0f, .35f, 4, kRust, K::Metal, 1.5f, true, false }, nyshop::Stock::Crates,
        nyshop::Stock::Cans); break;
    default: for (int i = 0; i < 5; ++i) { const float x = lerpf(x0 + .5f, x1 - .5f, (float)i / 4.0f);
        k.ball(K::Metal, x, 2.2f, back + .1f, .32f, .5f, .09f, i % 3 == 0 ? ink::red : i % 3 == 1 ? ink::steel : ink::sky, 4, 8);
    } k.slab(K::Planks, x0 + .3f, x1 - .3f, .84f, .92f, back + .02f, back + .7f, kPlank, fAll);
    for (float x : { x0 + .4f, x1 - .5f }) k.slab(K::Planks, x, x + .1f, .04f, .84f, back + .1f, back + .6f, kPlank * .7f);
    barrelDrum(k, x1 - .5f, .03f, back + 1.2f, ink::blue); break;
    }
}

void shop(Hand h, float wide, Trade t, const char* owner, uint32_t seed) {
    const Kind& q = kKinds[(int)t];
    const float w = .5f * wide - .02f, front = -kForecourt, back = -kForecourt - kShopDeep, bayBack = front - 6.0f, high = pick(seed, 4.3f, 5.6f);
    const Vec3 wall = q.wall * pick(seed, .78f, 1.08f), plain = lerp(wall, Vec3(.34f, .31f, .28f), .5f);
    Pen &p = h.bulk, &t2 = h.trim, &k = h.kit;
    // Doors: two when there is room, and a small one or a window at the end.
    const int doors = wide > 12.5f ? 2 : 1;
    const float side = rnd(seed) < .5f ? 1.0f : -1.0f, dw = 1.85f, dh = 3.35f;
    std::vector<Way> ways;
    if (doors == 2) ways = { { side * -1.0f - .5f * w - dw + .4f, side * -1.0f - .5f * w + dw + .4f, .02f, dh }, {
            side * -1.0f + .4f * w - dw, side * -1.0f + .4f * w + dw, .02f, dh } };
    else ways = { { -side * .25f * w - dw - .3f, -side * .25f * w + dw + .3f, .02f, dh } };
    for (Way& o : ways) { o.a = std::max(o.a, -w + .3f); o.b = std::min(o.b, w - .3f); }
    const Coat out{ q.tin ? K::Metal : K::Brick, wall }, in{ K::Plaster, Vec3(.40f, .40f, .37f) };
    wallAt(p, -w, w, 0, high, front - .25f, front, ways, out, in);
    if (q.tin) {                                                  // corrugated iron over the front, cut round the doors
        float x = -w;
        for (const Way& o : ways) { corrugated(t2, x, o.a - .12f, 0, dh + .3f, front + .01f, wall, seed); x = o.b + .12f; }
        corrugated(t2, x, w, 0, dh + .3f, front + .01f, wall, seed); corrugated(t2, -w, w, dh + .3f, high, front + .01f, wall, seed + 9);
    } else t2.face(t2.of(K::Plaster), -w, ways[0].a - .15f, 0, 1.1f, front + .012f, q.board * .8f);
    for (float s : { -1.0f, 1.0f }) flank(p, s, s * w, -front + .25f, -back, 0, high, .22f, {}, { K::Brick, plain }, in);
    p.slab(K::Brick, -w + .22f, w - .22f, 0, high - .3f, back, bayBack, plain, fF | fB); h.solid(-w + .22f, w - .22f, 0, high, back, bayBack);
    p.floor(K::Metal, -w, w, back, front, high - .02f, kPitch * pick(seed, 1.2f, 2.6f));
    p.floor(K::Metal, -w + .2f, w - .2f, bayBack, front - .25f, high - .3f, Vec3(.20f, .19f, .18f), true);
    h.solid(-w, w, high - .3f, high, bayBack, front);
    p.floor(K::Pavement, -w + .2f, w - .2f, bayBack, front, .03f, Vec3(.26f, .25f, .24f));
    for (const Way& o : ways) {
        const float drop = pick(seed, 0, .7f);
        roller(t2, o.a, o.b, dh - .25f - drop * .4f, dh, front, ink::steel * .8f);
        bay(h, t, o.a - .2f, o.b + .2f, bayBack, front, seed);
        h.kit.slab(h.kit.glow(), .5f * (o.a + o.b) - .6f, .5f * (o.a + o.b) + .6f, high - .42f, high - .36f, front - 3.1f, front - 3.0f, kCool,
            fAll);
    }
    h.street(.5f * (ways[0].a + ways[0].b), high - .7f, front - 2.6f, kCool, 95, 10);
    // The name, as big as the wall lets it be, and what else can be said on a wall.
    char name[64];
    std::snprintf(name, sizeof name, rnd(seed) < .45f ? "%s & SONS %s" : "%s %s", owner, q.sign);
    const float bw = std::min(2 * w - .6f, 13.0f);
    const bool over = rnd(seed) < .4f;                            // on legs above the roof, or on the wall
    if (over) for (float x : { -.35f * bw, 0.0f, .35f * bw }) t2.pipe(K::Metal, Vec3(x, high - .1f, front - .9f), Vec3(x, high + .5f, front - .1f),
        .04f, ink::iron, 4);
    board(t2, name, 0, over ? high + .75f : high - .52f, front + (over ? 0 : .03f), bw, over ? 1.4f : .98f, q.board, q.paint, q.under);
    const float pier = side > 0 ? w - .5f : -w + .5f;
    k.slab(K::SignBoard, pier - .38f, pier + .38f, 1.3f, 2.5f, front + .05f, front + .08f, rnd(seed) < .5f ? ink::white : ink::yellow, fAll & ~fB);
    letters(k, kingspart::word({ "FLAT 10", "CASH", "24 HRS", "NO CREDIT", "ASK JOE", "OPEN" }, dice(seed, 6)), pier, 2.22f, front + .09f, .16f,
        .66f, ink::red);
    for (int i = 0; i < 5; ++i) k.face(k.of(K::Plaster), pier - .30f, pier + pick(seed, .0f, .30f), 1.4f + .13f * (float)i,
        1.44f + .13f * (float)i, front + .09f, ink::black * 2);
    // The roof: tyres to hold the tin down, a vent, a tank, a dish.
    for (int i = 0; i < 4; ++i) if (rnd(seed) < .6f) tyreStack(k, pick(seed, -w + 1, w - 1), pick(seed, back + 1, bayBack), 1, .33f, high);
    t2.turnedOn(K::Metal, pick(seed, -w + 1, w - 1), high - .02f, back + 4, { { .22f, 0 }, { .22f, .9f }, { .42f, 1.0f }, { .1f, 1.25f }, { 0,
                1.25f } }, ink::steel, 9);
    if (rnd(seed) < .35f) { const float x = pick(seed, -w + 2, w - 2);
        t2.turnedOn(K::Plaster, x, high - .02f, back + 7, { { .8f, 0 }, { .8f, 1.5f }, { .5f, 1.75f }, { 0, 1.8f } },
            rnd(seed) < .5f ? ink::blue : ink::black * 2, 12); }
    // The forecourt: what waits, what is sold, a string of flags from roof to post.
    static const nystreet::Car wait[5] = {
        nystreet::Car::Saloon, nystreet::Car::Saloon, nystreet::Car::Estate, nystreet::Car::Pickup, nystreet::Car::Van };
    const float cx = side * -.45f * w;
    if (rnd(seed) < .75f) parked(h, clampf(cx, -w + 2.9f, w - 2.9f), -1.75f, side * HALF_PI, wait[dice(seed, 5)], nystreet::carPaint(seed));
    const float heap = side * (w - .55f);
    if (t == Trade::Tyres) { for (int i = 0; i < 3; ++i) tyreStack(k, heap - side * .72f * (float)i, -3.9f, 7 - 2 * i);
        h.solid(std::min(heap, heap - side * 1.44f) - .33f, std::max(heap, heap - side * 1.44f) + .33f, 0, 1.2f, -4.23f, -3.57f, Surface::Wood); }
    else if (t == Trade::Mufflers) { Pen r = k.in(heap, 0, -3.4f); r.pipe(K::Ironwork, Vec3(0, 0, 0), Vec3(0, 2.6f, 0), .04f, ink::iron, 5);
        for (float y : { .5f, 1.1f, 1.7f, 2.3f }) r.pipe(K::Metal, Vec3(-.5f, y, .05f), Vec3(.5f, y, .05f), y < 1 ? .16f : .11f,
            y > 2 ? ink::yellow : ink::steel, 8); r.solid(-.4f, .4f, 0, 2.3f, -.1f, .2f, Surface::Metal); }
    else if (rnd(seed) < .6f) { barrelDrum(k, heap, 0, -3.8f, rnd(seed) < .5f ? ink::red : ink::blue);
        if (rnd(seed) < .5f) barrelDrum(k, heap - side * .65f, 0, -3.8f, ink::green);
        h.solid(heap - .3f, heap + .3f, 0, .9f, -4.1f, -3.5f, Surface::Metal); }
    if (rnd(seed) < .5f) bunting(k, Vec3(-w + .2f, high - .3f, front + .1f), Vec3(w - .2f, high - .1f + pick(seed, 0, .4f), front + .1f),
        pick(seed, .3f, .7f), seed + 3);
    if (rnd(seed) < .4f) { const float x = -side * (w - .4f); k.pipe(K::Enamel, Vec3(x, 0, -.4f), Vec3(x, 5.0f, -.4f), .035f, ink::white, 5);
        h.solid(x - .05f, x + .05f, 0, 5, -.45f, -.35f, Surface::Metal);
        k.sheet(k.of(K::Plaster), Vec3(1, 0, 0), Vec3(x, 1.7f, -.42f), Vec3(x, 1.7f, -1.05f), Vec3(x + .06f, 4.8f, -1.2f), Vec3(x, 4.9f, -.42f),
            q.board, true); }
    // Behind, to the lane: a door, bins, a way for the dog.
    Pen r = t2.in(0, 0, back, 2);
    r.slab(K::Metal, side * .3f * w - .5f, side * .3f * w + .5f, 0, 2.15f, 0, .06f, kRust * .9f);
    r.slab(K::Ironwork, -side * .4f * w - .7f, -side * .4f * w + .7f, 1.5f, 2.3f, 0, .05f, ink::iron, fAll & ~fB);
    r.slab(K::Brushed, -side * .6f * w - .3f, -side * .6f * w + .3f, 2.6f, 3.2f, 0, .45f, ink::steel, fAll);
    if (rnd(seed) < .5f) letters(r, owner, 0, 3.4f, .02f, .5f, w, ink::cream * .7f);
}

// A site office made of a freight container: a door, a window, steps, an aerial.
void container(Hand h, const Vec3& col, const char* name, uint32_t seed) {
    for (int k = 0; k < 4; ++k) { Hand q = h.in(0, 0, 0, k); const float w = k & 1 ? 1.22f : 3.0f, d = k & 1 ? 3.0f : 1.22f;
        corrugated(q.trim, -w, w, .15f, 2.7f, d - .04f, col, seed + (uint32_t)k, 1, .08f, .5f); }
    h.trim.slab(K::Metal, -3.04f, 3.04f, 2.7f, 2.78f, -1.26f, 1.26f, col * .7f, fAll);
    h.solid(-3.0f, 3.0f, 0, 2.78f, -1.22f, 1.22f, Surface::Metal);
    h.kit.slab(K::SignBoard, .9f, 1.8f, .3f, 2.35f, 1.2f, 1.26f, ink::white * .8f, fAll & ~fB);
    h.kit.slab(K::Metal, -1.9f, -.1f, 1.2f, 2.1f, 1.2f, 1.25f, ink::pane, fAll & ~fB);
    for (int i = 0; i < 5; ++i) h.kit.slab(K::Ironwork, -1.8f + .4f * (float)i, -1.77f + .4f * (float)i, 1.2f, 2.1f, 1.25f, 1.28f, ink::iron,
        fAll & ~fB);
    for (int i = 0; i < 2; ++i) h.kit.slab(K::Planks, .8f, 1.9f, 0, .30f - .15f * (float)i, 1.26f + .3f * (float)i, 1.56f + .3f * (float)i, kPlank);
    letters(h.kit, name, -1.0f, 2.38f, 1.27f, .24f, 2.2f, ink::cream);
    h.kit.pipe(K::Brushed, Vec3(-2.7f, 2.7f, -.9f), Vec3(-2.7f, 5.2f, -.9f), .02f, ink::steel, 4);
}
void kennel(Hand h, const char* dog, bool home) {
    Pen& k = h.kit; const Vec3 c(.34f, .10f, .07f);
    k.slab(K::Wood, -.5f, .5f, 0, .75f, -.65f, .55f, c); k.face(k.of(K::Plaster), -.24f, .24f, .06f, .58f, .556f, ink::black);
    slope(k, -.62f, .70f, 0, 1.15f, -.75f, .70f, .05f, { K::Wood, ink::iron }, { K::Wood, c });
    slope(k, .62f, .70f, 0, 1.15f, -.75f, .70f, .05f, { K::Wood, ink::iron }, { K::Wood, c });
    nymesh::tri(k.of(K::Wood), h.f.z, h.at(-.5f, .75f, .55f), h.at(.5f, .75f, .55f), h.at(0, 1.12f, .55f), c);
    letters(k, dog, 0, .83f, .565f, .13f, .7f, ink::cream); h.solid(-.5f, .5f, 0, .95f, -.65f, .55f, Surface::Wood);
    k.turnedOn(K::Brushed, .8f, 0, .8f, { { .12f, 0 }, { .16f, .09f }, { .12f, .05f }, { 0, .05f } }, ink::steel, 8);
    if (!home) return;                                            // asleep with his chin on his paws
    const Vec3 fur(.17f, .11f, .065f), tan_(.38f, .23f, .11f);
    k.ball(K::Plaster, .1f, .17f, 1.15f, .20f, .17f, .42f, fur, 6, 9); k.ball(K::Plaster, .1f, .17f, 1.66f, .12f, .12f, .15f, fur, 5, 8);
    k.ball(K::Plaster, .1f, .11f, 1.83f, .065f, .06f, .12f, tan_, 4, 7);
    for (float s : { -1.0f, 1.0f }) {
        k.pipe(k.of(K::Plaster), Vec3(.1f + s * .13f, .05f, 1.35f), Vec3(.1f + s * .10f, .04f, 1.85f), .05f, .035f, tan_, 5);
        k.sheet(k.of(K::Plaster), Vec3(s, .3f, 0), Vec3(.1f + s * .08f, .27f, 1.62f), Vec3(.1f + s * .11f, .26f, 1.72f),
            Vec3(.1f + s * .16f, .13f, 1.72f), Vec3(.1f + s * .15f, .14f, 1.62f), fur * .8f, true); }
    k.pipe(k.of(K::Plaster), Vec3(.1f, .12f, .75f), Vec3(-.35f, .04f, .85f), .035f, .012f, fur, 4);
}

// The lane through a block: x0..x1, about z. Mud, water, and the hopeless cases.
void lane(Sheets& s, const NyRect& r, uint32_t seed, float keep0, float keep1) {
    const float mid = .5f * (r.z0 + r.z1), half = .5f * (r.z1 - r.z0) - kForecourt - kShopDeep;
    int n = 0;
    for (float x = r.x0 + 9; x < r.x1 - 6; x += 15.5f, ++n) {
        if (x + 8 > keep0 && x - 8 < keep1) continue;             // somebody's yard
        Hand h(s, Frame::facing(Vec3(x, 0, mid), Vec3(0, 0, 1)));
        // Ground worn to mud in patches that overlap, each a hair above the last; two ruts through them all.
        for (int i = 0; i < 4; ++i) {
            std::vector<Vec3> o;
            const float cx = pick(seed, -5, 5), cz = pick(seed, -half + 5, half - 5), rx = pick(seed, 5, 8.5f), rz = pick(seed, 3, 5.5f),
                y = .022f + .004f * (float)(i + 4 * (n % 2));
            for (int j = 0; j < 14; ++j) { const float a = TWO_PI * (float)j / 14.0f, q = pick(seed, .8f, 1.12f);
                o.push_back(h.at(cx + rx * q * std::cos(a), y, cz + rz * q * std::sin(a))); }
            for (int j = 0; j < 14; ++j) nymesh::tri(h.trim.of(K::Pavement), kUp, h.at(cx, y, cz), o[(size_t)j], o[(size_t)((j + 1) % 14)],
                Vec3(.20f, .145f, .095f) * pick(seed, .94f, 1.05f));
        }
        for (float z : { -.85f, .85f }) for (int j = 0; j < 6; ++j) {
            const float a = -7.75f + 2.584f * (float)j, u = .25f * std::sin(.31f * (x + a)) + z, v = .25f * std::sin(.31f * (x + a + 2.584f)) + z;
            h.trim.sheet(h.trim.of(K::Pavement), Vec3(0, 1, 0), Vec3(a, .056f, u - .16f), Vec3(a + 2.584f, .056f, v - .16f),
                Vec3(a + 2.584f, .056f, v + .16f), Vec3(a, .056f, u + .16f), Vec3(.13f, .095f, .065f)); }
        for (int i = 0; i < 5; ++i) puddle(h.kit, pick(seed, -7, 7), pick(seed, -3.2f, 3.2f), pick(seed, .5f, 1.7f), seed + (uint32_t)i,
            .062f + .003f * (float)i);
        // Along both sides cars in every state; the middle five metres stay open.
        for (float side : { -1.0f, 1.0f }) {
            const float z = side * (half - 2.9f);
            for (float u : { -3.7f, 3.2f }) {
                const float roll = rnd(seed), yaw = pick(seed, -.16f, .16f) + (rnd(seed) < .5f ? PI : 0) + (rnd(seed) < .55f ? HALF_PI : .0f);
                const bool across = std::fabs(std::sin(yaw)) > .7f;
                if (roll < .26f) parked(h, u, z, yaw, rnd(seed) < .7f ? nystreet::Car::Saloon : nystreet::Car::Estate, nystreet::carPaint(seed));
                else if (roll < .78f) {                           // dead: rusting where it stopped, or one on another
                    const int high = roll > .62f ? 2 : 1;
                    for (int q = 0; q < high; ++q) wreck(h, u + pick(seed, -.1f, .1f), 1.12f * (float)q, z,
                        yaw + (q ? pick(seed, -.12f, .12f) : 0), q ? .85f : high > 1 ? .78f : .97f, nystreet::carPaint(seed) * 1.1f,
                        seed + (uint32_t)q);
                    h.solid(u - (across ? 2.3f : .95f), u + (across ? 2.3f : .95f), 0, 1.25f * (float)high, z - (across ? .95f : 2.3f),
                        z + (across ? .95f : 2.3f), Surface::ThinMetal);
                } else if (roll < .88f) {
                for (int q = 0; q < 6; ++q) tyreStack(h.kit, u - .75f + .75f * (float)(q % 3), z - .4f + .8f * (float)(q / 3), 3 + dice(seed, 6));
                h.solid(u - 1.1f, u + 1.1f, 0, 1.4f, z - .75f, z + .75f, Surface::Wood); }
                else { pallets(h.kit, u - .8f, z, 2 + dice(seed, 6), .1f); pallets(h.kit, u + .8f, z + .2f, 1 + dice(seed, 5), -.2f);
                    for (int q = 0; q < 3; ++q) barrelDrum(h.kit, u - .8f + .7f * (float)q, 0, z - side * 1.2f, q == 1 ? kRust : ink::blue);
                    h.solid(u - 1.5f, u + 1.5f, 0, .9f, z - 1.4f, z + 1.4f, Surface::Wood); }
            }
        }
        // Wires with bulbs from roof to roof.
        if (n % 2 == 0) { bulbs(h.kit, Vec3(-3, 5.0f, -half - .2f), Vec3(3, 5.2f, half + .2f), .7f, kWarm); h.street(0, 4.3f, 0, kWarm, 120, 14); }
    }
}

// Shops side by side from x0 to x1, looking north or south, but for the lot somebody else has.
int rows(Sheets& s, float x0, float x1, float z, float out, float skip0, float skip1, int nth, uint32_t seed) {
    float x = x0;
    int last = -1;
    while (x < x1 - 7) {
        if (x > skip0 - .5f && x < skip1) { x = skip1; continue; }
        const float end = x < skip0 ? std::min(skip0, x1) : x1;
        float w = pick(seed, 10.5f, 16.0f);
        if (end - x - w < 9.5f) w = end - x > 17.5f ? .5f * (end - x) : end - x;
        int t = dice(seed, (int)Trade::Count);
        while (t == last) t = dice(seed, (int)Trade::Count);
        last = t;
        shop(Hand(s, Frame::facing(Vec3(x + .5f * w, 0, z), Vec3(0, 0, out))), w, (Trade)t, kOwners[nth++ % 36], seedAt(x, z, 21));
        x += w;
    }
    return nth;
}
} // namespace

void repairs(const Here&, NyDetail& out) {
    Sheets s(out, .57f, .4f);
    const NyRect &a = kRepairA, &b = kRepairB;
    // The first block: the garage to the south, the wash to the north.
    int n = rows(s, a.x0, a.x1, a.z0, -1, 2440, 2462, 0, 11);
    n = rows(s, a.x0, a.x1, a.z1, 1, a.x0, 2383, n, 12);
    garage(Hand(s, Frame::facing(Vec3(2451, 0, a.z0), Vec3(0, 0, -1))));
    const Spot w = washSpot();
    carWash(Hand(s, Frame::facing(w.at, heading(w.yaw))));
    lane(s, a, 901, 0, 0);
    // The second: body shop to the south, and half its north side is a scrap yard.
    n = rows(s, b.x0, b.x1, b.z0, -1, 2540, 2562, n, 13);
    rows(s, b.x0, b.x1, b.z1, 1, 2592, 2644, n, 14);
    bodyShop(Hand(s, Frame::facing(Vec3(2551, 0, b.z0), Vec3(0, 0, -1))));
    scrapYard(Hand(s, Frame::facing(Vec3(2618, 0, b.z1), Vec3(0, 0, 1))));
    lane(s, b, 902, 2592, 2644);
    // In the lanes: offices in boxes, dogs, a truck with coffee where the welders eat.
    const float za = .5f * (a.z0 + a.z1);
    Hand c(s, Frame::facing(Vec3(2408, 0, za + .6f), Vec3(0, 0, -1)));
    uint32_t seed = 66;
    { nystreet::Kit k(s.at(Sheets::Things, c.f.o), out, nystreet::Frame::turned(c.at(0, 0, 0), HALF_PI)); nystreet::foodTruck(k, seed); }
    for (int i = 0; i < 3; ++i) { Hand t = c.in(-3.0f + 2.6f * (float)i, 0, 3.9f);
        t.kit.turnedOn(K::Planks, 0, 0, 0, { { .42f, 0 }, { .10f, .02f }, { .10f, .7f }, { .55f, .72f }, { .55f, .76f }, { 0, .76f } }, kPlank, 10);
        t.solid(-.4f, .4f, 0, .76f, -.4f, .4f, Surface::Wood);
        for (float q : { -.9f, .9f }) barrelDrum(t.kit, q, -.4f, .1f, i & 1 ? ink::green : ink::red);
        if (i == 1) t.seat(.9f, 0, .1f, -1, 0, "Sit on a drum with the welders"); }
    place(out, NyUse::Shop, c.at(-.5f, 0, 2.0f), "The truck in the lane: coffee, tacos", c.yaw(0, -1), (int)ShopKind::Coffee);
    container(Hand(s, Frame::facing(Vec3(2352, 0, za + 1.5f), Vec3(1, 0, 0))), ink::blue, "OFFICE", 41);
    container(Hand(s, Frame::facing(Vec3(2520, 0, .5f * (b.z0 + b.z1) + 1.5f), Vec3(1, 0, 0))), ink::orange * .8f, "LOST & TOWED", 43);
    kennel(Hand(s, Frame::facing(Vec3(2357.5f, 0, za + 3.4f), Vec3(1, 0, 0))), "TORQUE", true);
    kennel(Hand(s, Frame::facing(Vec3(2526, 0, .5f * (b.z0 + b.z1) - 2.6f), Vec3(1, 0, 0))), "BISCUIT", false);
    place(out, NyUse::Look, Vec3(2361.5f, 0, za + 3.4f), "Torque. Bites on weekdays");
    place(out, NyUse::Work, Vec3(2523.2f, 0, .5f * (b.z0 + b.z1) + .4f), "Lost & Towed: a car to bring in", -HALF_PI, (int)JobKind::Tow);
}
}} // namespace pm::queenspart
