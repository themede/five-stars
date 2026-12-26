// QueensMarket.cpp - the Lantern Market: six rows of stalls, the hall of tables under the
// bridge, the ways in, the lorries that cook, and what people sell from a blanket.
#include "QueensMarketKit.h"

namespace pm { namespace queenspart { namespace lanterns { namespace {
const Vec3 kStrings[4] = { ink::warm, kLampRed, { 1.0f, .62f, .14f }, { .95f, .40f, .55f } };

int shopOf(Ware w) {
    switch (w) {
    case Ware::Cane: case Ware::Ice: case Ware::Tea: return (int)ShopKind::Coffee;
    case Ware::Cases:   return (int)ShopKind::Electronics;
    case Ware::Knives: case Ware::Lamps: return (int)ShopKind::Hardware;
    case Ware::Socks:   return (int)ShopKind::Clothes;
    case Ware::Plants:  return (int)ShopKind::Flowers;
    case Ware::Records: return (int)ShopKind::Records;
    case Ware::Watches: return (int)ShopKind::Pawn;
    default:            return (int)ShopKind::Diner;
    }
}

void rows(Sheets& shell, Sheets& fine, NyDetail& out) {
    static const char* const said[(int)Ware::Count] = { "Skewers over charcoal", "Dumplings by the eight", "Corn cakes with cheese",
        "Sugar cane, pressed here", "Noodles in broth", "Momo and chili", "Shaved ice", "Meat off the spit",
        "Fried in front of you", "Milk tea", "Toys", "Phone cases", "Knives, and knives ground", "Ten pairs of socks", "Plants in pots",
            "Old records", "Watches", "Lamps and lanterns" };
    bool told[(int)Ware::Count] = {};
    for (int r = 0; r < 6; ++r) {
        const float look = kRows[r].look, z = frontZ(r), back = kRows[r].back;
        for (int i = 0; i < kStalls; ++i) {
            const Vec3 at(stallX(i), 0, z);
            const Ware w = wareOf(r, i);
            Pen a = penAt(shell.at(at), out, at, Vec3(0, 0, look)), b = penAt(fine.at(at), out, at, Vec3(0, 0, look));
            stall(a, b, out, w, (int)(seedAt(at.x, at.z, 3) % 9973u));
            // One counter of every trade where F buys something.
            if (r >= 1 && r <= 5 && !told[(int)w] && w != Ware::Toys) { told[(int)w] = true; spot(b, out, NyUse::Shop, 0, .62f, 0, -1, said[(int)w],
                shopOf(w)); }
        }
        // What a body meets: the counters of a group in one, the cloth behind, a side at each end.
        for (int g = 0; g < kGroups; ++g) {
            const float hx = .5f * kPitch * (float)kEach, x = groupX0(g) + hx;
            out.solid(Vec3(x, .5f * kCounter, z - look * .30f), Vec3(hx - .06f, .5f * kCounter, .32f), Surface::Wood);
            if (r != 1 && r != 5) out.solid(Vec3(x, 1.25f, back + look * .04f), Vec3(hx, 1.25f, .06f), Surface::Wood);
            for (float s : { -1.0f, 1.0f }) {
                out.solid(Vec3(x + s * (hx - .03f), 1.25f, back + look * .85f), Vec3(.04f, 1.25f, .85f), Surface::Wood);
                Pen p = penAt(shell.at(Vec3(x, 0, z)), out, Vec3(x + s * (hx - .03f), 0, z), Vec3(0, 0, look));
                p.sheet(p.of(S::Plaster), Vec3(1, 0, 0), Vec3(0, .05f, -kDeep + .05f), Vec3(0, .05f, -.70f), Vec3(0, 2.50f, -.70f),
                    Vec3(0, 2.60f, -kDeep + .05f), kLoud[(r * 3 + g * 5) % 8] * .6f, true);
            }
        }
    }
}

// Long tables down the hall, round ones in the alleys; under the bulbs.
void tables(Sheets& fine, NyDetail& out) {
    int n = 0;
    for (float x = 2007.5f; x < 2117.0f; x += 5.1f, ++n) {
        const Vec3 at(x, 0, 1240);
        if (length(at - kBigCat) < 4.6f) continue;
        Pen p = penAt(fine.at(at), out, at, Vec3(0, 0, 1));
        Dice g(seedAt(x, 1240, 21));
        const Vec3 top = n & 1 ? Vec3(.60f, .10f, .06f) : Vec3(.07f, .26f, .34f);
        p.slab(S::Plaster, -1.5f, 1.5f, .70f, .74f, -.42f, .42f, top, Whole);
        for (float e : { -1.2f, 1.2f }) { p.slab(S::Brushed, e - .03f, e + .03f, 0, .70f, -.03f, .03f, ink::steel, Standing);
            p.slab(S::Brushed, e - .03f, e + .03f, 0, .04f, -.34f, .34f, ink::steel, OnWall); }
        for (int i = 0; i < 3; ++i) for (float s : { -1.0f, 1.0f }) lowStool(p, -1.0f + 1.0f * (float)i + g.in(-.08f, .08f), s * g.in(.66f, .86f),
            kLoud[(n + i) % 4]);
        for (int i = 0; i < 4; ++i) {
            const float u = -1.1f + .72f * (float)i, v = g.in(-.24f, .24f);
            if (g.chance(.55f)) bowl(p, u, .74f, v, i & 1 ? ink::white : ink::blue * 1.6f, kFruit[g.n(8)]);
            else p.turnedOn(S::Moulded, u, .74f, v, { { .035f, 0 }, { .05f, .13f }, { 0, .12f } }, g.of(kLoud), 6);
        }
        p.slab(S::Chrome, -.09f, .09f, .74f, .88f, -.06f, .06f, ink::chrome, OnWall);            // napkins
        for (int i = 0; i < 2; ++i) p.turnedOn(S::Plaster, .16f + .09f * (float)i, .74f, 0, { { .03f, 0 }, { .03f, .12f }, { .01f, .17f },
            { 0, .18f } }, i ? kLoud[1] : kLoud[0], 5);
        p.solid(-1.5f, 1.5f, 0, .74f, -.42f, .42f, Surface::Metal);
        if (n % 3 == 0) spot(p, out, NyUse::Seat, 0, -.76f, 0, 1, "A stool in the Lantern Market");
    }
    for (float z : { 1224.4f, 1255.7f }) {
        n = 0;
        for (float x = 2010.0f; x < 2100.0f; x += 6.3f, ++n) {
            const Vec3 at(x, 0, z);
            Dice g(seedAt(x, z, 22));
            stoolTable(penAt(fine.at(at), out, at, Vec3(0, 0, 1)), g, .46f, n % 3 ? ink::steel : kLoud[(n * 5) % 12], kLoud[(n * 3 + 1) % 12],
                3 + n % 2, true);
            if (n % 5 == 2) { Pen p = penAt(fine.at(at), out, at, Vec3(0, 0, 1)); spot(p, out, NyUse::Seat, 0, -.84f, 0, 1,
                "A table behind the stalls"); }
        }
    }
}

// Poles between the groups, wires from them to the bridge's columns, and bulbs on all of it.
void strings(Sheets& shell, NyDetail& out) {
    auto poleAt = [&](float x, float z) {
        NyPart& p = shell.at(Vec3(x, 0, z));
        nymesh::rod(p.of(S::Varnished), Vec3(x, 0, z), Vec3(x, 4.5f, z), .07f, .05f, ink::walnut * 1.4f, 5);
        out.solid(Vec3(x, 2.2f, z), Vec3(.07f, 2.2f, .07f), Surface::Wood);
    };
    const float xs[4] = { 2006.6f, 2037.7f, 2069.2f, 2100.6f }, zs[4] = { 1208.6f, 1224.4f, 1255.7f, 1271.4f };
    for (float z : zs) for (float x : xs) poleAt(x, z);
    int k = 0;
    auto hang = [&](const Vec3& a, const Vec3& b, int n) { bulbs(shell.at((a + b) * .5f), out, a, b, .06f * length(b - a), n, .055f,
        kStrings + (k++ % 3 == 0 ? 0 : 1), k % 3 == 1 ? 1 : 3); };
    for (float z : zs) for (int i = 0; i < 3; ++i) hang(Vec3(xs[i], 4.4f, z), Vec3(xs[i + 1], 4.4f, z), 18);
    for (int i = 0; i < 4; ++i) {
        const float bx = kBent0 + kBentStep * (float)(i == 3 ? 4 : i + (i > 1));
        for (int s = 0; s < 2; ++s) {
            hang(Vec3(xs[i], 4.4f, zs[s ? 2 : 1]), Vec3(bx, 6.2f, s ? 1245.7f : 1234.3f), 10);
            hang(Vec3(xs[i], 4.4f, zs[s ? 2 : 1]), Vec3(xs[i], 4.4f, zs[s ? 3 : 0]), 14);
        }
    }
    // Under the deck: a paper lantern of its own at every column, and light on the tables.
    for (int i = 0; i < 6; ++i) {
        const float x = kBent0 + kBentStep * (float)i;
        for (float z : { 1235.6f, 1244.4f }) { Pen p = penAt(shell.at(Vec3(x, 0, z)), out, Vec3(x, 0, z), Vec3(0, 0, 1));
            p.pipe(S::Enamel, Vec3(0, 6.3f, 0), Vec3(0, 7.3f, 0), .01f, ink::black, 3); lantern(p, 0, 6.3f, 0, .55f, kLampRed); }
        out.lamps.push_back({ Vec3(x, 6.6f, 1240), Vec3(1.0f, .56f, .30f), 260, 14, 80, 26 });
    }
}

// Two posts wrapped in bulbs, a double roof, the name in light. The pen looks at whoever comes in.
void arch(Pen& p, NyDetail& out, float half, float high, const char* name, const char* under, bool great) {
    const Vec3 red(.50f, .05f, .035f), tile(.05f, .20f, .15f);
    for (float s : { -1.0f, 1.0f }) {
        const float x = s * half;
        p.slab(S::Stone, x - .42f, x + .42f, 0, .55f, -.42f, .42f, ink::stone, Standing);
        p.slab(S::Wood, x - .27f, x + .27f, .55f, high - 1.3f, -.27f, .27f, red, Standing);
        for (int i = 0; i < 3; ++i) p.slab(S::Metal, x - .29f, x + .29f, .9f + 1.2f * (float)i, 1.0f + 1.2f * (float)i, -.29f, .29f, kGoldPaint,
            Whole);
        for (int k : { 0, 2 }) { Pen q = p.in(x, 0, 0, k); column(q, q.glow(), great ? "EAT WELL" : "NIGHTLY", 0, high - 1.6f, .285f, .26f, .34f,
            Vec3(1.0f, .62f, .10f)); }
        p.solid(x - .42f, x + .42f, 0, high, -.42f, .42f, Surface::Wood);
        lantern(p, x - s * .85f, high - 1.35f, .1f, .34f, kLampRed);
    }
    p.slab(S::Wood, -half - .6f, half + .6f, high - 1.3f, high - .30f, -.20f, .20f, red * .8f, Whole);
    for (int k : { 0, 2 }) {
        Pen q = p.in(0, 0, 0, k);
        q.slab(S::Moulded, -half + .5f, half - .5f, high - 1.22f, high - .38f, .20f, .26f, ink::black * 1.5f, Whole);
        neon(q, name, 0, high - .74f, .265f, .46f, 2 * half - 1.5f, kNeon[4]);
        line(q, q.of(S::Moulded), under, 0, high - 1.10f, .268f, .15f, 2 * half - 2.0f, ink::cream);
        const int n = (int)(half * 5);
        for (int i = 0; i <= n; ++i) for (float y : { high - 1.27f, high - .33f }) nymesh::ball(q.glow(),
            q.f.at(lerpf(-half + .35f, half - .35f, (float)i / (float)n), y, .25f), Vec3(.045f, .045f, .045f), i & 1 ? ink::warm : kLampRed, 2, 4);
    }
    // The roof: turned up at its ends as if it had been carried here by the corners.
    for (int i = 0; i < 6; ++i) {
        const float a = lerpf(-half - 1.1f, half + 1.1f, (float)i / 6), b = lerpf(-half - 1.1f, half + 1.1f, (float)(i + 1) / 6),
            ua = .30f * sq(a / (half + 1.1f)), ub = .30f * sq(b / (half + 1.1f));
        for (float s : { -1.0f, 1.0f }) p.sheet(p.of(S::Metal), Vec3(0, 1, s * .4f), Vec3(a, high + ua, 0), Vec3(b, high + ub, 0),
            Vec3(b, high - .30f + ub, s * .85f), Vec3(a, high - .30f + ua, s * .85f), tile * (i & 1 ? 1.12f : 1.0f), true);
    }
    out.lamps.push_back({ p.f.at(0, high - 1.5f, .4f), Vec3(1.0f, .55f, .25f), great ? 420.0f : 200.0f, 13, 78, 24 });
}

// A kitchen with wheels under it. The window looks along the pen.
void lorry(Pen& p, NyDetail& out, Dice& g, const char* name, const char* menu, const Vec3& paint, const Vec3& other) {
    SimpleMeshData& m = p.of(S::Metal);
    p.slab(m, -2.9f, 1.9f, .45f, 2.95f, -2.2f, 0, paint, Whole);
    p.slab(m, 1.9f, 3.2f, .45f, 1.35f, -2.1f, -.1f, paint * .8f, Whole);
    p.sheet(m, Vec3(1, .5f, 0), Vec3(3.1f, 1.35f, -2.05f), Vec3(3.1f, 1.35f, -.15f), Vec3(2.2f, 2.35f, -.2f), Vec3(2.2f, 2.35f, -2.0f), ink::pane,
        true);
    p.slab(m, 1.9f, 2.25f, 1.35f, 2.42f, -2.05f, -.15f, paint * .8f, Whole);
    for (float x : { -1.9f, 2.4f }) for (float z : { -2.05f, -.17f }) { p.pipe(p.of(S::Plaster), Vec3(x, .40f, z - .13f), Vec3(x, .40f, z + .13f),
        .40f, .40f, ink::black, 12); for (float s : { -1.0f, 1.0f }) p.disc(m, Vec3(x, .40f, z + s * .135f), Vec3(0, 0, s), .21f, ink::steel, 9); }
    for (float z : { -1.9f, -.4f }) p.slab(p.glow(), 3.2f, 3.22f, .75f, .95f, z, z + .22f, ink::warm, Whole);
    // The hole in its side, the flap over it, the shelf before it.
    p.face(p.glow(), -2.3f, .9f, 1.25f, 2.25f, .012f, ink::warm * .30f);
    nyshop::goods(p, g, Stock::Bottles, -2.2f, .8f, 1.25f, .20f, .18f, .30f);
    for (int i = 0; i < 4; ++i) p.slab(m, -2.1f + .75f * (float)i, -1.6f + .75f * (float)i, 1.86f, 2.08f, .014f, .03f,
        i & 1 ? ink::chrome : ink::steel, Whole);
    p.slab(m, -2.4f, 1.0f, 1.18f, 1.24f, .0f, .42f, ink::chrome, Whole);
    p.sheet(m, Vec3(0, 1, .3f), Vec3(-2.4f, 2.32f, .01f), Vec3(1.0f, 2.32f, .01f), Vec3(1.0f, 2.62f, 1.05f), Vec3(-2.4f, 2.62f, 1.05f), other, true);
    p.slab(p.glow(), -2.2f, .8f, 2.36f, 2.40f, .20f, .25f, ink::cool, Whole);
    p.slab(m, -2.6f, 1.5f, 2.97f, 3.50f, -.30f, -.22f, other, Whole);
    line(p, p.of(S::Plaster), name, -.55f, 3.23f, -.21f, .34f, 3.8f, inkOn(other));
    p.face(p.of(S::Plaster), -2.9f, 1.9f, .62f, .78f, .014f, other);
    nyshop::menuBoard(p.in(0, 0, .01f), g, 1.40f, 1.75f, .74f, 1.0f, menu, ink::black, ink::cream);
    p.slab(m, -1.6f, -.4f, 2.95f, 3.25f, -1.6f, -.8f, ink::steel, Whole);
    p.solid(-2.9f, 1.9f, 0, 2.95f, -2.2f, 0, Surface::Metal);
    p.solid(1.9f, 3.2f, 0, 1.6f, -2.1f, -.1f, Surface::Metal);
    spot(p, out, NyUse::Shop, -.7f, 1.0f, 0, -1, name, (int)ShopKind::Diner);
    out.lamps.push_back({ p.f.at(-.7f, 2.3f, .7f), ink::cool, 120, 9, 76, 22 });
}
void picnic(Pen& p) {
    const Vec3 wood = ink::pine * .75f;
    for (int i = 0; i < 4; ++i) p.slab(S::Wood, -.95f, .95f, .72f, .755f, -.40f + .205f * (float)i, -.22f + .205f * (float)i,
        wood * (.9f + .06f * (float)i), Whole);
    for (float s : { -1.0f, 1.0f }) { p.slab(S::Wood, -.95f, .95f, .42f, .455f, s * .72f - .13f, s * .72f + .13f, wood, Whole);
        for (float x : { -.7f, .7f }) p.pipe(S::Wood, Vec3(x, 0, s * .66f), Vec3(x, .72f, s * .16f), .04f, wood * .8f, 4); }
    for (float x : { -.7f, .7f }) p.slab(S::Wood, x - .04f, x + .04f, .38f, .42f, -.80f, .80f, wood * .8f, Whole);
    p.solid(-.95f, .95f, 0, .75f, -.40f, .40f, Surface::Wood);
}

// Everything from one flat, on one sheet: this week's.
void pitch(Pen& p, Dice& g, int kind) {
    p.floor(S::Plaster, -1.5f, 1.5f, -.9f, .9f, .014f, kLoud[g.n(8)] * .7f);
    if (kind % 4 == 0) {                               // clothes on a rail, shoes beneath
        for (float x : { -1.3f, 1.3f }) { p.pipe(S::Brushed, Vec3(x, 0, -.5f), Vec3(x, 1.6f, -.5f), .018f, ink::steel, 4);
            p.pipe(S::Brushed, Vec3(x, .02f, -.75f), Vec3(x, .02f, -.25f), .018f, ink::steel, 4); }
        p.pipe(S::Brushed, Vec3(-1.3f, 1.6f, -.5f), Vec3(1.3f, 1.6f, -.5f), .018f, ink::steel, 4);
        for (int i = 0; i < 9; ++i) { const float x = -1.15f + .28f * (float)i; p.slab(S::Plaster, x - .035f, x + .035f, g.in(.6f, .85f), 1.52f,
            -.72f, -.28f, g.of(kLoud), Whole); }
        for (int i = 0; i < 7; ++i) nyshop::shoe(p, -1.2f + .4f * (float)i, .015f, .45f, .28f, g.of(kLoud), false);
    } else if (kind % 4 == 1) {                        // boxes of records, a lamp, a chair nobody will buy
        for (int i = 0; i < 4; ++i) nyshop::carton(p, g, -1.1f + .72f * (float)i, .015f, -.35f, .28f, .17f, .22f);
        nyshop::chair(p.turned(.9f, 0, .45f, g.in(-.8f, .8f)), g.of(kLoud), false);
        p.pipe(S::Bronze, Vec3(-.7f, .015f, .4f), Vec3(-.7f, 1.35f, .4f), .015f, ink::brass, 4);
        nymesh::lathe(p.of(S::Moulded), p.f.at(-.7f, 1.25f, .4f), { { .24f, 0 }, { .12f, .28f } }, ink::cream, 8);
    } else if (kind % 4 == 2) {                        // a folding table of radios, a television on the ground
        p.slab(S::Softwood, -1.2f, 1.2f, .70f, .74f, -.65f, -.10f, ink::pine * .7f, Whole);
        for (float x : { -1.1f, 1.1f }) p.slab(S::Brushed, x - .02f, x + .02f, 0, .70f, -.55f, -.2f, ink::steel, Standing);
        nyshop::goods(p, g, Stock::Gadgets, -1.15f, 1.15f, .74f, -.14f, .4f, .34f);
        p.slab(S::Wood, -.35f, .35f, .015f, .55f, .15f, .60f, ink::walnut, Standing); p.face(p.of(S::Metal), -.27f, .18f, .12f, .47f, .605f,
            ink::pane);
        p.solid(-1.2f, 1.2f, 0, .74f, -.65f, -.10f, Surface::Wood);
    } else {                                           // hats, vases, books, a globe
        for (int i = 0; i < 5; ++i) p.turnedOn(S::Plaster, -1.2f + .6f * (float)i, .015f, -.5f, { { .10f, 0 }, { .15f, .16f }, { .06f, .30f },
            { .09f, .36f } , { 0, .30f } }, g.of(kLoud), 8);
        for (int i = 0; i < 5; ++i) p.turnedOn(S::Plaster, -1.1f + .55f * (float)i, .015f, .05f, { { .19f, 0 }, { .12f, .02f }, { .11f, .13f },
            { 0, .15f } }, g.of(kLoud), 8);
        nyshop::goods(p, g, Stock::Books, -1.4f, 1.2f, .015f, .62f, .2f, .26f);
    }
    lowStool(p, 1.75f, -.5f, g.of(kLoud));
}

// Where one asks. Two roofs, a bell, a map that is mostly noodles.
void booth(Pen p, NyDetail& out) {
    const Vec3 red(.52f, .06f, .04f), tile(.05f, .20f, .15f);
    p.slab(S::Stone, -1.9f, 1.9f, 0, .16f, -1.9f, 1.9f, ink::stone, Whole);
    for (float x : { -1.4f, 1.4f }) for (float z : { -1.4f, 1.4f }) p.slab(S::Wood, x - .09f, x + .09f, .16f, 2.75f, z - .09f, z + .09f, red,
        Standing);
    for (int k = 0; k < 4; ++k) {
        Pen q = p.in(0, 0, 0, k);
        q.slab(S::Wood, -1.31f, 1.31f, .16f, 1.02f, 1.30f, 1.40f, k ? red * .7f : ink::oak, Standing);
        q.slab(S::Varnished, -1.45f, 1.45f, 1.02f, 1.08f, 1.18f, 1.52f, ink::walnut, Whole);
        q.slab(S::SignBoard, -1.4f, 1.4f, 2.42f, 2.72f, 1.34f, 1.42f, ink::black * 1.5f, Whole);
        line(q, q.glow(), k & 1 ? "LOST THINGS" : "ASK HERE", 0, 2.57f, 1.432f, .20f, 2.4f, Vec3(1.0f, .62f, .10f));
        for (float x : { -1.75f, 1.75f }) if (k % 2 == 0) lantern(q, x, 2.62f, 1.75f, .20f, kLampRed);
        if (k) { q.face(q.of(S::Moulded), -1.1f, 1.1f, .28f, .92f, 1.412f, ink::cream); for (int i = 0; i < 9;
            ++i) { const float x = -.95f + .23f * (float)i; q.face(q.of(S::Plaster), x, x + .13f, .36f + .05f * (float)(i % 4),
            .60f + .06f * (float)(i % 5), 1.420f, kLoud[(i * 5 + k) % 12]); } }
    }
    hip(p.of(S::Metal), p.f.at(0, 2.75f, 0), 1.5f, 1.5f, .70f, .75f, tile);
    p.slab(S::Wood, -.55f, .55f, 3.10f, 3.80f, -.55f, .55f, red, Standing);
    for (int k = 0; k < 4; ++k) { Pen q = p.in(0, 0, 0, k); q.face(q.glow(), -.38f, .38f, 3.40f, 3.72f, .565f, ink::warm * .7f); }
    hip(p.of(S::Metal), p.f.at(0, 3.80f, 0), .60f, .60f, .75f, .45f, tile * 1.1f);
    p.turnedOn(S::Metal, 0, 4.50f, 0, { { .10f, 0 }, { .16f, .14f }, { .06f, .30f }, { 0, .62f } }, kGoldPaint, 8);
    p.solid(-1.42f, 1.42f, 0, 2.7f, -1.42f, 1.42f, Surface::Wood);
    spot(p, out, NyUse::Look, 0, 2.0f, 0, -1, "Lantern Market: six rows, a hundred and twenty six stalls. Follow the smoke.");
    out.lamps.push_back({ p.f.at(0, 2.5f, 1.8f), ink::warm, 170, 10, 78, 24 });
}

// By day it is where cars stand: tarred, with their bays still painted under the tables.
void ground(Sheets& s, NyDetail& out) {
    const Vec3 tar(.155f, .155f, .16f), white(.52f, .52f, .50f), worn(.44f, .33f, .10f);
    for (int i = 0; i < 4; ++i) for (int k = 0; k < 4; ++k) {
        const float x0 = 1999.5f + 34.4f * (float)i, z0 = 1180.0f + 33.7f * (float)k;
        SimpleMeshData& m = s.at(Vec3(x0 + 17, 0, z0 + 16)).of(S::Asphalt);
        mat(m, x0, z0, x0 + 34.4f, z0 + 33.7f, .008f, tar * (1.0f + .06f * (float)((i * 3 + k * 5) % 4)));
    }
    for (float z : { 1196.5f, 1290.0f }) for (int i = 0; i < 46; ++i) { const float x = 2001.0f + 3.0f * (float)i;
        mat(s.at(Vec3(x, 0, z)).of(S::Plaster), x - .05f, z - 5.0f, x + .05f, z + 5.0f, .0125f, white); }
    for (float z : { 1231.6f, 1248.4f }) for (int i = 0; i < 26; ++i) { const float x = 2003.0f + 5.2f * (float)i;
        mat(s.at(Vec3(x, 0, z)).of(S::Plaster), x, z + (z < 1240 ? .9f : -1.0f), x + 3.0f, z + (z < 1240 ? 1.0f : -.9f), .0125f, worn); }
    uint32_t rng = seedAt(2067, 1290, 71);
    for (int i = 0; i < 9; ++i) out.trees.push_back({ Vec3(2004.0f + 15.6f * (float)i + (i == 4 ? 4.0f : 0.0f), 0, i % 2 ? 1311.0f : 1276.5f),
        pick(rng, 7, 10), pick(rng, 2.2f, 3.0f), dice(rng, 1000) });
}
// Three booths where everybody wins something: rings over bottles, darts, a tub of ducks.
void games(Sheets& s, NyDetail& out) {
    static const char* const name[3] = { "RING A BOTTLE", "THREE DARTS", "HOOK A DUCK" };
    for (int n = 0; n < 3; ++n) {
        const Vec3 at(2059.8f + 7.2f * (float)n, 0, 1296.5f);
        Pen p = penAt(s.at(at), out, at, Vec3(0, 0, 1));
        Dice g(seedAt(at.x, at.z, 72));
        const Vec3 a = kLoud[(n * 5) % 12], b = ink::cream;
        for (float x : { -2.3f, 2.3f }) for (float z : { -2.6f, 0.0f }) p.slab(S::Wood, x - .05f, x + .05f, 0, 2.7f, z - .05f, z + .05f, b, Standing);
        for (int i = 0; i < 10; ++i) p.face(p.of(S::Plaster), -2.3f + .46f * (float)i, -1.84f + .46f * (float)i, .04f, .95f, .06f, i & 1 ? b : a);
        p.slab(S::Wood, -2.35f, 2.35f, .95f, 1.0f, -.45f, .10f, ink::oak, Whole);
        p.face(p.of(S::Plaster), -2.3f, 2.3f, 0, 2.7f, -2.62f, a * .5f); p.face(p.of(S::Plaster), -2.3f, 2.3f, 0, 2.7f, -2.66f, a * .6f, -1.0f);
        for (float x : { -2.3f, 2.3f }) p.sheet(p.of(S::Plaster), Vec3(1, 0, 0), Vec3(x, 0, -2.6f), Vec3(x, 0, -.05f), Vec3(x, 2.7f, -.05f),
            Vec3(x, 2.7f, -2.6f), a * .7f, true);
        hip(p.of(S::Plaster), p.f.at(0, 2.7f, -1.3f), 2.3f, 1.35f, 1.1f, .35f, a);
        p.slab(S::SignBoard, -2.1f, 2.1f, 2.55f, 3.05f, .34f, .42f, ink::black * 1.5f, Whole);
        line(p, p.glow(), name[n], 0, 2.80f, .43f, .32f, 3.9f, kNeon[(n * 2 + 3) % 5]);
        for (int i = 0; i < 12; ++i) nymesh::ball(p.glow(), p.f.at(-2.2f + .4f * (float)i, 2.50f, .38f), Vec3(.05f, .05f, .05f),
            i & 1 ? ink::warm : kLampRed, 2, 4);
        // The prizes: bears by the dozen, all of one mould.
        for (int i = 0; i < 9; ++i) { const float x = -1.9f + .475f * (float)i, y = 1.75f + .06f * (float)(i % 2); const Vec3 c = g.of(kLoud);
            dome(p, p.of(S::Plaster), x, y, -2.35f, .17f, .21f, .15f, c); dome(p, p.of(S::Plaster), x, y + .30f, -2.33f, .13f, .13f, .13f, c * 1.1f);
            for (float e : { -.10f, .10f }) dome(p, p.of(S::Plaster), x + e, y + .42f, -2.33f, .05f, .05f, .04f, c); }
        if (n == 0) for (int i = 0; i < 24; ++i) p.turnedOn(S::Plaster, -1.4f + .4f * (float)(i % 8), .55f, -1.9f + .4f * (float)(i / 8),
            { { .07f, 0 }, { .07f, .2f }, { .025f, .3f }, { 0, .34f } }, i % 5 ? Vec3(.05f, .20f, .10f) : kGoldPaint, 6);
        if (n == 0) p.slab(S::Varnished, -1.7f, 1.7f, 0, .55f, -2.1f, -.9f, ink::walnut, Standing);
        if (n == 1) for (int i = 0; i < 24; ++i) dome(p, p.of(S::Plaster), -1.75f + .5f * (float)(i % 8), .55f + .36f * (float)(i / 8), -2.5f, .14f,
            .17f, .12f, g.of(kLoud));
        if (n == 2) { p.turnedOn(S::Metal, 0, 0, -1.25f, { { .95f, 0 }, { 1.0f, .62f }, { .94f, .62f }, { .92f, .5f } }, kLoud[3], 16);
            p.disc(p.of(S::Metal), Vec3(0, .52f, -1.25f), kUp, .93f, Vec3(.10f, .30f, .40f), 16); for (int i = 0; i < 9;
            ++i) { const float t = 2.4f * (float)i, r = .25f + .07f * (float)i, x = r * std::sin(t), z = -1.25f + r * std::cos(t);
            p.ball(S::Moulded, x, .57f, z, .09f, .06f, .07f, ink::yellow, 3, 6); p.ball(S::Moulded, x + .05f, .66f, z, .045f, .045f, .045f,
            ink::yellow, 3, 5); } }
        p.solid(-2.35f, 2.35f, 0, 1.0f, -.45f, .12f, Surface::Wood);
        p.solid(-2.35f, 2.35f, 0, 2.7f, -2.68f, -2.58f, Surface::Wood);
        for (float x : { -2.3f, 2.3f }) p.solid(x - .05f, x + .05f, 0, 2.7f, -2.6f, -.45f, Surface::Wood);
        out.lamps.push_back({ p.f.at(0, 2.45f, -.2f), ink::warm, 150, 9, 78, 24 });
    }
}
} // namespace
} // namespace lanterns

void market(const Here& h, NyDetail& out) {
    using namespace lanterns;
    const size_t from = out.parts.size();
    Sheets shell(40.0f, 150.0f), fine(8.0f, 20.0f), near_(18.0f, 44.0f);
    rows(shell, fine, out);
    tables(fine, out);
    strings(shell, out);
    { Pen p = penAt(shell.at(Vec3(kArchX, 0, 1240)), out, Vec3(kArchX, 0, 1240), Vec3(1, 0, 0)); arch(p, out, kArchHalf, 6.6f, "LANTERN MARKET",
        "OPEN WHEN THE LAMPS ARE", true); }
    { const Vec3 at(2067, 0, 1316.4f); Pen p = penAt(shell.at(at), out, at, Vec3(0, 0, 1)); arch(p, out, 4.2f, 5.6f, "NIGHT MARKET", "MERIDIAN GATE",
        false); }
    { const Vec3 at(1996.4f, 0, 1240); Pen p = penAt(shell.at(at), out, at, Vec3(-1, 0, 0)); arch(p, out, 4.4f, 5.6f, "THIS WAY TO DINNER", "RIVER GATE", false); }
    {   // The mast beside the arch; the box that turns on it is marketRide's.
        NyPart& p = shell.at(kPylon);
        nymesh::rod(p.of(S::Ironwork), kPylon, kPylon + kUp * (kPylonHigh - 1.3f), .20f, .13f, ink::iron * 1.5f, 8);
        nymesh::box(p.of(S::Stone), kPylon + kUp * .25f, Vec3(.55f, .25f, .55f), ink::stone);
        out.solid(kPylon + kUp * 3.0f, Vec3(.30f, 3.0f, .30f), Surface::Metal);
    }
    {   // Luck, three metres of it, on a drum of red and gold.
        Pen p = penAt(near_.at(kBigCat), out, kBigCat, Vec3(1, 0, 0));
        p.turnedOn(S::Wood, 0, 0, 0, { { 1.7f, 0 }, { 1.7f, .30f }, { 1.5f, .34f }, { 1.5f, .62f }, { 0, .62f } }, Vec3(.50f, .05f, .035f), 16);
        p.turnedOn(S::Metal, 0, .40f, 0, { { 1.52f, 0 }, { 1.54f, .06f }, { 1.52f, .12f } }, kGoldPaint, 16);
        luckyCat(p, 0, .62f, 0, kCatHigh, ink::cream);
        for (int i = 0; i < 26; ++i) { const float a = 2.399f * (float)i; p.pipe(S::Metal, Vec3(1.6f * std::sin(a), .30f, 1.6f * std::cos(a)),
            Vec3(1.6f * std::sin(a), .315f, 1.6f * std::cos(a)), .05f, kGoldPaint, 6); }
        p.solid(-1.4f, 1.4f, 0, 2.4f, -1.4f, 1.4f, Surface::Stone);
        spot(p, out, NyUse::Look, 0, 2.6f, 0, -1, "She has waved at every train since the bridge was opened.");
        out.lamps.push_back({ kBigCat + Vec3(2.6f, 5.6f, 0), ink::warm, 220, 10, 70, 22 });
    }
    {   // South: three lorries, tables before them, and trees nobody planted in a row.
        static const char* const names[3] = { "SEOUL ON WHEELS", "TIO CHUY TACOS", "THE BIRYANI BUS" };
        static const Vec3 paint[3][2] = { { { .05f, .16f, .30f }, { .66f, .26f, .34f } }, { { .60f, .10f, .05f }, { .74f, .46f, .04f } },
            { { .04f, .30f, .26f }, { .72f, .56f, .06f } } };
        for (int i = 0; i < 3; ++i) {
            const Vec3 at(2014.0f + 13.5f * (float)i, 0, 1186.0f);
            Pen p = penAt(near_.at(at), out, at, Vec3(0, 0, 1));
            Dice g(seedAt(at.x, at.z, 31));
            lorry(p, out, g, names[i], i == 1 ? "TACOS" : "PLATES", paint[i][0], paint[i][1]);
            for (int k = 0; k < 4; ++k) {
                const Vec3 t = at + Vec3(-4.0f + 6.0f * (float)(k % 2), 0, 6.5f + 5.2f * (float)(k / 2));
                Pen q = penAt(near_.at(t), out, t, Vec3(0, 0, 1));
                picnic(q);
                if (k == 1) { parasol(q, 0, 0, 1.4f, 2.5f, paint[i][0], ink::cream); spot(q, out, NyUse::Seat, 0, -.75f, 0, 1,
                    "A picnic table by the lorries"); }
            }
            out.trees.push_back({ at + Vec3(6.6f, 0, 14.5f), 8.0f + g.in(0, 2), 2.6f, 300 + i });
        }
        int n = 0;
        for (float z = 1183.5f; z < 1209.0f; z += 5.6f) for (float x = 2062.0f; x < 2134.0f; x += 5.7f, ++n) {
            Dice g(seedAt(x, z, 33));
            if (g.chance(.12f)) continue;
            const Vec3 at(x, 0, z);
            Pen p = penAt(fine.at(at), out, at, Vec3(0, 0, n % 2 ? 1.0f : -1.0f));
            pitch(p, g, (int)(g.f() * 4) + n);
            if (n % 5 == 0) parasol(p, -1.75f, -.6f, 1.2f, 2.4f, g.of(kLoud), ink::cream);
        }
        for (int i = 0; i < 3; ++i) { const float x = 2061.0f + 24.0f * (float)i; NyPart& q = near_.at(Vec3(x, 0, 1197));
            lampPost(out, q, Vec3(x, 0, 1197.2f), 5.0f, ink::iron); }
    }
    { const Vec3 at(2085, 0, 1285); booth(penAt(near_.at(at), out, at, Vec3(0, 0, 1)), out); }
    stage(shell, near_, out);
    ground(shell, out);
    games(near_, out);
    // Edges: what people came on, what will carry the dinners out, and bins.
    for (int i = 0; i < 9; ++i) {
        const Vec3 at(2137.6f, 0, 1254.5f + 1.25f * (float)i), b(1997.6f, 0, 1200.0f + 1.6f * (float)i);
        Dice g(seedAt(at.x, at.z, 41));
        Pen p = penAt(fine.at(at), out, at, Vec3(0, 0, 1)), q = penAt(fine.at(b), out, b, Vec3(0, 0, 1));
        static const char* const firm[3] = { "ZIP", "CHOW", "GO GO" };
        scooter(p, g.of(kLoud), kLoud[(i % 3) * 5], firm[i % 3]);
        for (float x : { -.4f, .4f }) q.pipe(S::Brushed, Vec3(x, 0, .55f), Vec3(x, .85f, .55f), .024f, ink::steel, 5);
        q.pipe(S::Brushed, Vec3(-.4f, .85f, .55f), Vec3(.4f, .85f, .55f), .024f, ink::steel, 5);
        if (g.chance(.75f)) nyshop::bicycle(q.turned(0, 0, .36f, HALF_PI), g.of(kLoud));
    }
    out.solid(Vec3(1997.6f, .43f, 1206.9f), Vec3(.6f, .43f, 7.2f), Surface::Metal);
    for (int i = 0; i < 10; ++i) {
        const Vec3 at(i < 5 ? 2038.4f + 31.3f * (float)(i % 3) : 2000.8f + 24.0f * (float)(i - 5), 0, i < 5 ? (i < 3 ? 1229.6f : 1250.4f) : 1274.0f);
        Pen p = penAt(near_.at(at), out, at, Vec3(0, 0, 1));
        bin(p, 0, 0, i & 1 ? Vec3(.05f, .20f, .12f) : ink::iron * 2);
        if (i % 3 == 0) for (int k = 0; k < 2; ++k) p.ball(S::Moulded, .55f + .4f * (float)k, .20f, .1f, .24f, .22f, .22f, ink::black * 1.6f, 3, 6);
    }
    green(h, out);
    shell.into(out);
    fine.into(out);
    near_.into(out);
    tame(out, from);
}
} } // namespace pm::queenspart
