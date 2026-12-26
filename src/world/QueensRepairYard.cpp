// QueensRepairYard.cpp - the two noisy corners of the repair quarter: a car wash one can
// walk through, and a scrap yard with a crane over its heap.
//
// What turns in either is in QueensRepairRides.cpp; the Spots both halves use are here.
#include "QueensRepairKit.h"

namespace pm { namespace queenspart { namespace works {
Spot liftSpot() { return { Vec3(2451.0f + 1.8f, .04f, kRepairA.z0 + 13.0f), PI }; }
Spot craneSpot() { return { Vec3(2618.0f + 4.0f, 0, kRepairB.z1 - 15.0f), 0 }; }
Spot washSpot() { return { Vec3(2341, 0, 1063.4f), -HALF_PI }; }

void carWash(Hand h) {
    // x' to the north, z' out of the mouth to the west; the tunnel runs back from z = 0.
    Pen &p = h.bulk, &t = h.trim, &k = h.kit;
    const Vec3 blue(.04f, .26f, .52f), aqua(.10f, .52f, .56f), wet(.23f, .25f, .27f);
    const float w = 2.7f, high = 3.9f, L = kWashLong;
    for (float s : { -1.0f, 1.0f }) {
        std::vector<Way> panes;
        for (int i = 0; i < 6; ++i) panes.push_back({ 1.2f + 4.0f * (float)i, 4.2f + 4.0f * (float)i, 1.1f, 2.9f });
        flank(p, s, s * w, 0, L, 0, high, .16f, panes, { K::Moulded, ink::white * .9f }, { K::Moulded, aqua }, Surface::Concrete);
        Pen q = beside(t, s, s * w);
        for (Way o : panes) { const float a = s > 0 ? o.a : -o.b; q.face(q.of(K::Metal), a, a + 3, 1.1f, 2.9f, -.09f, Vec3(.08f, .17f, .22f));
            q.face(q.of(K::Metal), a, a + 3, 1.1f, 2.9f, -.10f, Vec3(.10f, .22f, .27f), -1); }
        q.face(q.of(K::Plaster), s > 0 ? 0.0f : -L, s > 0 ? L : 0.0f, 0, .7f, .012f, blue);
        q.face(q.of(K::Moulded), s > 0 ? 0.0f : -L, s > 0 ? L : 0.0f, .7f, .85f, .013f, ink::yellow);
        // guide rails for the wheels
        k.pipe(K::Enamel, Vec3(s * 1.55f, .12f, -.5f), Vec3(s * 1.55f, .12f, -L + .5f), .05f, ink::yellow, 6);
        // Arches of pipe with nozzles; under each, the colour of what it sprays.
        for (int i = 0; i < 4; ++i) k.pipe(K::Metal, Vec3(s * 2.35f, 0, -2.2f - 6.4f * (float)i), Vec3(s * 2.35f, 3.2f, -2.2f - 6.4f * (float)i),
            .06f, ink::chrome, 6);
    }
    p.slab(K::Metal, -w - .15f, w + .15f, high, high + .3f, -L - .1f, .5f, blue, fAll); h.solid(-w, w, high, high + .3f, -L, .5f, Surface::Metal);
    p.floor(K::Metal, -w + .16f, w - .16f, -L, 0, .035f, wet); p.floor(K::Pavement, -4.2f, 3.2f, 0, 7.5f, .03f, Vec3(.30f, .30f, .30f));
    static const Vec3 foam[4] = { { .66f, .34f, .44f }, { .66f, .58f, .20f }, { .26f, .50f, .64f }, { .70f, .70f, .70f } };
    uint32_t seed = 515;
    for (int i = 0; i < 4; ++i) {
        const float z = -2.2f - 6.4f * (float)i;
        k.pipe(K::Chrome, Vec3(-2.35f, 3.2f, z), Vec3(2.35f, 3.2f, z), .06f, ink::chrome, 6);
        for (int j = 0; j < 7; ++j) {
            k.pipe(K::Ironwork, Vec3(-1.8f + .6f * (float)j, 3.2f, z), Vec3(-1.8f + .6f * (float)j, 3.02f, z), .03f, ink::iron, 4);
            k.ball(K::Plaster, pick(seed, -2, 2), .03f, z + pick(seed, -1.2f, 1.2f), pick(seed, .15f, .4f), .05f, pick(seed, .15f, .35f), foam[i],
                3, 7); }
        k.slab(k.glow(), -2.0f, 2.0f, 3.74f, 3.80f, z - 1.6f, z - 1.5f, i & 1 ? kCool : foam[i] * 1.3f, fAll);
        h.lamp(0, 3.3f, z - 1.6f, i & 1 ? kCool : Vec3(1, .6f, .75f), 60, 8);
    }
    // the dryers
    for (float x : { -1.6f, 0.0f, 1.6f }) { k.pipe(K::Metal, Vec3(x, 3.4f, -1.0f), Vec3(x, 3.05f, -.7f), .30f, blue * 1.4f, 9);
        k.disc(k.of(K::Enamel), Vec3(x, 3.05f, -.7f), Vec3(0, -.76f, .65f), .30f, ink::black, 9); }
    // One in the middle, being washed by a frame that goes over it and back.
    parked(h, 0, -13.0f, 0, nystreet::Car::Saloon, Vec3(.30f, .025f, .02f), .03f);
    h.room(-w + .16f, w - .16f, 0, high, -L, 0, "Halfmoon Car Wash", .34f, .35f);
    h.look(1.9f, 0, -21.0f, "Do not brake. Do not accelerate. Do not sing"); h.look(0, 0, 3.2f, "Halfmoon Car Wash: basic, super, and the works");
    // The sign: a car under three drops, seen both along the street and across it.
    for (int q = 0; q < 2; ++q) {
        Hand g = q ? h.in(10.65f, 0, -10.0f, 1) : h.in(0, 0, .55f);
        const float y = q ? 5.2f : high + 1.3f, bw = q ? 7.0f : 6.4f;
        board(g.trim, "HALFMOON CAR WASH", 0, y, 0, bw, 1.5f, blue, ink::white, "BY HAND AND BY ROBOT");
        g.trim.slab(K::Enamel, -.5f * bw - .08f, .5f * bw + .08f, y - .83f, y - .75f, -.06f, .1f, ink::yellow, fAll);
        if (q) for (float x : { -2.4f, 2.4f }) { g.trim.pipe(K::Brushed, Vec3(x, 0, -.05f), Vec3(x, y + .7f, -.05f), .10f, ink::steel, 7);
            g.solid(x - .1f, x + .1f, 0, y, -.15f, .05f, Surface::Metal); }
        else for (float x : { -2.5f, 2.5f }) g.trim.pipe(K::Brushed, Vec3(x, high + .2f - .0f, -.4f), Vec3(x, y, -.04f), .05f, ink::steel, 5);
        for (int i = 0; i < 3; ++i) { const float x = -.9f + .9f * (float)i;
            g.trim.ball(K::Plaster, x, y + 1.2f, .05f, .20f, .20f, .06f, aqua * 1.2f, 4, 8);
            nymesh::tri(g.trim.of(K::Plaster), g.f.z, g.at(x - .15f, y + 1.33f, .10f), g.at(x + .15f, y + 1.33f, .10f), g.at(x, y + 1.72f, .10f),
                aqua * 1.2f); }
    }
    // The plant beside it, vacuums under a canopy by the street, a booth to pay in, cars that wait.
    p.slab(K::Brick, w + .1f, 10.4f, 0, 3.4f, -L, -3.0f, Vec3(.42f, .38f, .32f)); h.solid(w + .1f, 10.4f, 0, 3.4f, -L, -3.0f);
    for (int i = 0; i < 3; ++i) t.turnedOn(K::Plaster, 6.0f, 3.4f, -7.0f - 5.0f * (float)i, { { 1.1f, 0 }, { 1.1f, 2.0f }, { .5f, 2.4f }, { 0,
                2.45f } }, i ? blue : ink::white, 12);
    letters(t, "WATER WE USE TWICE", 6.5f, 2.2f, -2.985f, .32f, 6, ink::cream);
    for (int i = 0; i < 4; ++i) {
        Hand v = h.in(-7.4f, 0, -3.0f - 5.4f * (float)i, 1);
        v.kit.turnedOn(K::Metal, 0, 0, 0, { { .28f, 0 }, { .28f, 1.2f }, { .30f, 1.25f }, { .20f, 1.5f }, { 0, 1.55f } },
            i & 1 ? ink::yellow : aqua, 10); v.solid(-.28f, .28f, 0, 1.5f, -.28f, .28f, Surface::Metal);
        Vec3 last(.2f, 1.2f, .2f); for (int j = 1; j < 7; ++j) { const float a = (float)j / 6.0f;
            const Vec3 q(.2f + .8f * a, 1.2f + .9f * std::sin(PI * a) - 1.1f * a, .2f + .7f * a);
            v.kit.pipe(K::Moulded, last, q, .035f, ink::black * 2, 5); last = q; }
        if (i < 3) v.kit.pipe(K::Brushed, Vec3(2.7f, 0, 0), Vec3(2.7f, 3.0f, 0), .05f, ink::steel, 6);
    }
    t.slab(K::Plaster, -9.0f, -5.4f, 3.0f, 3.15f, -20.5f, -2.0f, blue, fAll);
    t.slab(K::Moulded, -9.05f, -5.35f, 2.95f, 3.2f, -20.55f, -20.4f, ink::yellow, fAll);
    letters(t, "VACUUM", -7.2f, 2.86f, -1.98f, .25f, 2, ink::white);
    parked(h, -4.6f, -19.0f, 0, nystreet::Car::Estate, Vec3(.60f, .60f, .59f));
    Hand b = h.in(-3.9f, 0, -L - 2.4f);
    b.trim.slab(K::Plaster, -.8f, .8f, 0, 1.0f, -.8f, .8f, ink::yellow); b.trim.slab(K::Metal, -.76f, .76f, 1.0f, 2.2f, -.76f, .76f, kPane);
    b.trim.slab(K::Plaster, -1.0f, 1.0f, 2.2f, 2.35f, -1.0f, 1.0f, blue, fAll); b.solid(-.8f, .8f, 0, 2.35f, -.8f, .8f);
    letters(b.trim, "PAY HERE", 0, 2.27f, 1.01f, .12f, 1.6f, ink::white);
    parked(h, 0, -L - 5.0f, 0, nystreet::Car::Van, Vec3(.08f, .16f, .10f));
    parked(h, .2f, -L - 11.2f, .06f, nystreet::Car::Saloon, Vec3(.34f, .35f, .37f));
    for (int i = 0; i < 6; ++i) puddle(h.bits, pick(seed, -3.5f, 2.5f), pick(seed, .8f, 7), pick(seed, .4f, 1.3f), seed, .045f + .002f * (float)i);
    bunting(k, Vec3(-9.2f, 4.2f, -1.5f), Vec3(-2.8f, high, 0), .5f, 77); h.street(0, 3.6f, 1.2f, kCool, 150, 13);
}

namespace {
// A heap: broken lumps under, and sheets, beams, drums and springs sticking out of it.
void heap(Hand& h, float x, float z, float rx, float rz, float high, uint32_t seed) {
    mound(h.trim.of(K::Metal), h.at(x, 0, z), Vec3(rx, high, rz), seed, Vec3(.23f, .145f, .10f), 13);
    for (int i = 0; i < 90; ++i) {
        const float a = pick(seed, 0, TWO_PI), u = std::sqrt(rnd(seed)), y = high * std::sqrt(1 - .85f * u * u) * pick(seed, .86f, 1.02f);
        const Vec3 c(x + rx * u * .92f * std::cos(a), y, z + rz * u * .92f * std::sin(a)),
            d = normalize(Vec3(pick(seed, -1, 1), pick(seed, -.3f, .8f), pick(seed, -1, 1)));
        const Vec3 col = rnd(seed) < .55f ? kRust * pick(seed, .6f, 1.2f) : i % 3 == 0 ? ink::steel * pick(seed, .5f, .9f) : i % 3 == 1 ?
            Vec3(.12f, .24f, .30f) : Vec3(.40f, .34f, .20f);
        Pen& k = i % 2 ? h.kit : h.trim;
        switch (dice(seed, 5)) {
        case 0: { const float l = pick(seed, .6f, 1.6f); k.pipe(K::Metal, c - d * l, c + d * l, pick(seed, .04f, .10f), col, 5); break; }
        case 1: { const Vec3 e = normalizeSafe(cross(d, kUp), Vec3(1, 0, 0)), g = cross(e, d);
            k.sheet(k.of(K::Metal), g, c - d * .7f - e * .5f, c + d * .7f - e * .5f, c + d * .7f + e * .5f, c - d * .7f + e * .5f, col, true);
            break; }
        case 2: k.pipe(K::Metal, c, c + d * .8f, .28f, col, 8); k.disc(k.of(K::Metal), c + d * .8f, d, .28f, col * .7f, 8); break;
        case 3: tyre(k, c, d, .33f, .2f, rnd(seed) < .5f); break;
        default: { Pen q = k.turned(c.x, c.y, c.z, a); q.slab(K::Metal, -.35f, .35f, -.3f, .35f, -.3f, .3f, col, fAll); break; }
        }
    }
    h.solid(x - .72f * rx, x + .72f * rx, 0, .45f * high, z - .72f * rz, z + .72f * rz, Surface::Metal);
    h.solid(x - .4f * rx, x + .4f * rx, 0, .85f * high, z - .4f * rz, z + .4f * rz, Surface::Metal);
}
}

void scrapYard(Hand h) {
    Pen &p = h.bulk, &t = h.trim, &k = h.kit;
    const float w = 26, deep = 31;
    uint32_t seed = 3373;
    t.floor(K::Pavement, -w, w, -deep, -.1f, .03f, Vec3(.22f, .17f, .125f));
    // A fence of whatever was at hand, the gate wide open on the street.
    auto fence = [&](Hand q, float a, float b, float high) { corrugated(q.trim, a, b, 0, high, .02f, Vec3(.24f, .30f, .27f), seed++, 1, .4f);
        corrugated(q.trim, a, b, 0, high, -.02f, Vec3(.24f, .22f, .20f), seed++, -1, .5f); q.solid(a, b, 0, high, -.06f, .06f, Surface::ThinMetal);
        for (float x = a; x < b; x += 4) q.kit.pipe(K::Planks, Vec3(x, 0, -.12f), Vec3(x, high + .3f, -.12f), .07f, kPlank * .5f, 5); };
    fence(h.in(0, 0, -.3f), -w, 7.0f, 3.0f); fence(h.in(0, 0, -.3f), 14.5f, w, 3.0f); fence(h.in(w - .1f, 0, 0, 1), .4f, deep, 3.0f);
    fence(h.in(-w + .1f, 0, 0, 3), -deep, -.4f, 3.0f); fence(h.in(0, 0, -deep, 2), -w, 3.0f, 2.6f); fence(h.in(0, 0, -deep, 2), 9.5f, w, 2.6f);
    letters(t, "IRONWOOD SCRAP METALS", -9.5f, 1.75f, -.20f, 1.15f, 29, ink::cream * .95f, .2f);
    letters(t, "CASH FOR CARS - COPPER - BRASS - NO QUESTIONS WE CANNOT PRINT", -9.5f, .62f, -.20f, .42f, 29, ink::yellow);
    for (float x : { 6.9f, 14.6f }) { t.pipe(K::Metal, Vec3(x, 0, -.3f), Vec3(x, 5.8f, -.3f), .16f, kRust, 8);
        h.solid(x - .16f, x + .16f, 0, 5.8f, -.46f, -.14f, Surface::Metal);
    } t.slab(K::Ironwork, 6.8f, 14.7f, 5.2f, 5.8f, -.38f, -.22f, ink::iron, fAll); letters(t, "IRONWOOD", 10.75f, 5.5f, -.20f, .42f, 6, ink::orange);
    parked(h, -.0f + 10.75f, 6.9f - 9.4f, 0, nystreet::Car::Pickup, Vec3(.10f, .20f, .30f), 0, true);
    // The heap under the crane, the lorry it fills; the crane's foot.
    const Vec3 c(4, 0, -15); const float r = kCraneReach;
    heap(h, c.x + r * std::sin(kCraneHeap), c.z + r * std::cos(kCraneHeap) - 1, 8.2f, 7.4f, 4.6f, 5); heap(h, -20.5f, -26.5f, 4.6f, 3.9f, 3.0f, 9);
    heap(h, 21.5f, -5.5f, 3.6f, 3.8f, 2.6f, 14);
    t.slab(K::Pavement, c.x - 1.9f, c.x + 1.9f, 0, .5f, c.z - 1.9f, c.z + 1.9f, kConcrete);
    t.turnedOn(K::Metal, c.x, .5f, c.z, { { 1.2f, 0 }, { 1.0f, .3f }, { .85f, 2.6f }, { 1.15f, 2.8f }, { 1.15f, 3.0f }, { 0, 3.0f } },
        ink::yellow * .85f, 12); h.solid(c.x - 1.4f, c.x + 1.4f, 0, 3.4f, c.z - 1.4f, c.z + 1.4f, Surface::Metal);
    const float lx = c.x + r * std::sin(kCraneLorry), lz = c.z + r * std::cos(kCraneLorry);
    Hand l = h.in(lx, 0, lz + 1.0f, 2); lorry(l, Load::Flat, ink::red * .8f, ink::steel, "");
    for (float s : { -1.0f, 1.0f }) l.kit.slab(K::Enamel, s * 1.15f - .04f, s * 1.15f + .04f, 1.08f, 2.3f, -3.8f, 1.7f, ink::red * .7f, fAll);
    l.kit.slab(K::Enamel, -1.15f, 1.15f, 1.08f, 2.3f, -3.85f, -3.78f, ink::red * .7f, fAll);
    mound(l.kit.of(K::Metal), l.at(0, 1.3f, -1.0f), Vec3(1.0f, 1.0f, 2.5f), 31, Vec3(.26f, .16f, .11f), 9);
    // Cars pressed flat and stacked like bread; cubes of what comes out of the press.
    for (int i = 0; i < 3; ++i) { const float x = -21.5f + 5.4f * (float)i; const int n = 4 - i % 2;
        for (int j = 0; j < n; ++j) wreck(h, x, .52f * (float)j, -4.2f, HALF_PI + pick(seed, -.07f, .07f), .36f,
            nystreet::carPaint(seed) * 1.2f + Vec3(.02f, .01f, 0), seed);
        h.solid(x - 2.3f, x + 2.3f, 0, .55f * (float)n, -5.2f, -3.2f, Surface::Metal); }
    for (int i = 0; i < 17; ++i) {
        const float x = 9.6f + 1.25f * (float)(i % 6), y = 1.02f * (float)(i / 6), z = -28.6f + pick(seed, -.08f, .08f);
        Pen q = k.turned(x, y, z, pick(seed, -.1f, .1f));
        q.slab(K::Brushed, -.55f, .55f, 0, 1.0f, -.5f, .5f, lerp(kRust, ink::steel, rnd(seed)) * .8f);
        for (int j = 0; j < 7; ++j) { const float u = pick(seed, -.45f, .35f), v = pick(seed, .1f, .8f);
            q.face(q.of(K::Metal), u, u + pick(seed, .08f, .25f), v, v + pick(seed, .03f, .14f), .505f + .001f * (float)j,
                nystreet::carPaint(seed) * 1.2f + Vec3(.03f, .02f, .01f)); }
    }
    h.solid(9.0f, 16.5f, 0, 3.0f, -29.2f, -28.0f, Surface::Metal);
    // The press, a weighbridge, the office on it, a gas set, a kettle barbecue made of a boiler.
    p.slab(K::Metal, 18.3f, 23.2f, .3f, 2.6f, -24.5f, -21.6f, ink::orange * .8f, fAll);
    t.slab(K::Ironwork, 17.9f, 23.6f, 0, .3f, -24.9f, -21.2f, ink::iron);
    t.slab(K::Metal, 18.6f, 20.9f, 2.6f, 4.2f, -24.0f, -22.1f, ink::orange * .7f, fAll);
    for (float z : { -23.6f, -22.5f }) t.pipe(K::Chrome, Vec3(19.7f, 4.2f, z), Vec3(19.7f, 5.6f, z), .2f, ink::chrome, 9);
    h.solid(17.9f, 23.6f, 0, 3.0f, -24.9f, -21.2f, Surface::Metal); letters(t, "KEEP HANDS OUT", 21, 1.7f, -21.58f, .4f, 4, ink::black);
    t.slab(K::Brushed, 7.6f, 13.9f, 0, .12f, -11.6f, -5.0f, ink::steel * .5f);
    Hand o = h.in(17.8f, 0, -12.8f, 3); for (int i = 0; i < 4; ++i) { Hand q = o.in(0, 0, 0, i);
        const float a = i & 1 ? 1.2f : 2.6f, d = i & 1 ? 2.6f : 1.2f;
        q.trim.slab(K::Metal, -a, a, .2f, 2.7f, d - .05f, d, Vec3(.44f, .42f, .34f), fF);
        if (i == 0) { q.trim.face(q.trim.of(K::Metal), -1.9f, .3f, 1.1f, 2.1f, d + .01f, kPane);
            q.trim.face(q.trim.of(K::Wood), .9f, 1.8f, .2f, 2.3f, d + .01f, ink::blue);
            letters(q.trim, "WEIGH IN", -.8f, 2.38f, d + .02f, .25f, 2.2f, ink::black);
        } } o.trim.slab(K::Ironwork, -2.7f, 2.7f, 2.7f, 2.8f, -1.3f, 1.3f, ink::iron, fAll);
    o.solid(-2.6f, 2.6f, 0, 2.8f, -1.2f, 1.2f, Surface::Metal);
    place(h.s.out, NyUse::Shop, o.at(1.4f, 0, 2.6f), "Ironwood Scrap: tools that still work", o.yaw(0, -1), (int)ShopKind::Surplus);
    h.look(8.2f, 0, -3.2f, "Ironwood. The crane is called Doris");
    for (float x : { -14.0f, 22.0f }) { t.pipe(K::Brushed, Vec3(x, 0, -14), Vec3(x, 9.0f, -14), .11f, ink::steel, 7);
        t.slab(K::Ironwork, x - .5f, x + .5f, 8.8f, 9.2f, -14.0f, -13.6f, ink::iron, fAll);
        t.face(t.glow(), x - .42f, x + .42f, 8.85f, 9.15f, -13.59f, kCool); h.street(x, 8.7f, -13.0f, kCool, 330, 24);
        h.solid(x - .11f, x + .11f, 0, 9, -14.11f, -13.89f, Surface::Metal); }
    for (int i = 0; i < 7; ++i) puddle(h.bits, pick(seed, -12, 14), pick(seed, -29, -24), pick(seed, .5f, 1.6f), seed, .04f + .002f * (float)i);
}
}}} // namespace pm::queenspart::works
