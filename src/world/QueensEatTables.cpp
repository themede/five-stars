// QueensEatTables.cpp - the two of the five where one is brought a plate: a railway car of
// chrome that has never been on rails, and a dumpling house with a tank of fish.
#include "QueensEatKit.h"

namespace pm { namespace queenspart { namespace eat { namespace {
const Vec3 kRedSeat(.56f, .05f, .05f), kChrome(.58f, .60f, .62f), kMintTile(.40f, .58f, .50f);

// Two benches across the window and a table between; the aisle is at +z, the wall at z = 0.
void windowBooth(Pen p, Dice& g, float len) {
    const float h = .5f * len;
    for (float s : { -1.0f, 1.0f }) {
        p.slab(S::Chrome, s * (h - .26f) - .24f, s * (h - .26f) + .24f, 0, .34f, .04f, 1.08f, kChrome * .7f, Standing);
        p.slab(S::Plaster, s * (h - .27f) - .25f, s * (h - .27f) + .25f, .34f, .46f, .03f, 1.12f, kRedSeat, Whole);
        const float b0 = std::min(s * (h - .11f), s * h), b1 = std::max(s * (h - .11f), s * h);
        p.slab(S::Plaster, b0, b1, .46f, 1.02f, .03f, 1.12f, kRedSeat * .9f, Whole);
        p.slab(S::Chrome, b0 - .01f, b1 + .01f, 1.02f, 1.05f, .03f, 1.13f, kChrome, Whole);
        for (int i = 0; i < 4; ++i) { const float z = .20f + .24f * (float)i; p.slab(S::Plaster, s * (h - .125f) - .012f, s * (h - .125f) + .012f,
            .50f, .98f, z - .015f, z + .015f, ink::cream, Whole); }
        p.solid(std::min(s * (h - .5f), s * h), std::max(s * (h - .5f), s * h), 0, .46f, .03f, 1.12f, Surface::Wood);
        p.solid(b0, b1, .46f, 1.05f, .03f, 1.12f, Surface::Wood);
    }
    p.slab(S::Moulded, -.36f, .36f, .72f, .75f, .03f, 1.10f, ink::cream, Whole);
    p.slab(S::Chrome, -.37f, .37f, .715f, .755f, 1.10f, 1.115f, kChrome, Whole);
    p.slab(S::Chrome, -.04f, .04f, 0, .72f, .50f, .58f, kChrome, Standing);
    p.solid(-.36f, .36f, .60f, .75f, .03f, 1.10f, Surface::Wood);
    // Sugar, ketchup, napkins, a card that stands; two plates when somebody has just left.
    p.turnedOn(S::Moulded, -.14f, .75f, .12f, { { .035f, 0 }, { .04f, .12f }, { 0, .16f } }, ink::white, 6);
    p.turnedOn(S::Moulded, .02f, .75f, .12f, { { .032f, 0 }, { .032f, .13f }, { .012f, .19f }, { 0, .20f } }, kLoud[0], 6);
    p.slab(S::Chrome, .10f, .22f, .75f, .90f, .07f, .17f, kChrome, Standing);
    if (g.chance(.6f)) for (float s : { -1.0f, 1.0f }) { p.turnedOn(S::Plaster, s * .19f, .75f, .68f, { { .09f, 0 }, { .13f, .015f },
        { .11f, .012f }, { 0, .008f } }, ink::white, 10); p.ball(S::Moulded, s * .19f, .775f, .68f, .07f, .025f, .06f, s > 0 ? Vec3(.62f, .46f,
        .10f) : Vec3(.36f, .18f, .08f), 3, 6); nyshop::cup(p, s * .20f, .75f, .92f, ink::white); }
}
void jukebox(Pen p) {
    const float t[5] = { .48f, .46f, .40f, .28f, 0 };
    p.slab(S::Varnished, -.48f, .48f, 0, .95f, 0, .52f, ink::walnut, Standing);
    for (int i = 0; i < 4; ++i) { const float y0 = .95f + .15f * (float)i, y1 = y0 + (i == 3 ? .12f : .15f);
        for (float s : { -1.0f, 1.0f }) { const float a = t[i], b = t[i + 1]; p.sheet(p.glow(), Vec3(s * .8f, .5f, 0), Vec3(s * a, y0, 0),
        Vec3(s * a, y0, .52f), Vec3(s * b, y1, .52f), Vec3(s * b, y1, 0), kNeon[(i + (s > 0)) % 5]); }
        p.sheet(p.of(S::Metal), Vec3(0, 0, 1), Vec3(-t[i], y0, .52f), Vec3(t[i], y0, .52f), Vec3(t[i + 1] + .0005f, y1, .52f),
            Vec3(-t[i + 1] - .0005f, y1, .52f), kChrome); }
    p.face(p.glow(), -.33f, .33f, .92f, 1.22f, .526f, Vec3(1.0f, .55f, .16f));
    for (int i = 0; i < 6; ++i) p.face(p.of(S::Plaster), -.30f + .21f * (float)(i % 3), -.13f + .21f * (float)(i % 3), 1.0f + .10f * (float)(i / 3),
        1.07f + .10f * (float)(i / 3), .532f, ink::cream);
    for (float x : { -.42f, .36f }) p.slab(p.glow(), x, x + .06f, .12f, .92f, .52f, .56f, kNeon[3], OnWall | nyshop::Under);
    for (int i = 0; i < 5; ++i) p.slab(S::Metal, -.28f + .13f * (float)i, -.22f + .13f * (float)i, .18f, .78f, .52f, .54f, kGoldPaint,
        OnWall | nyshop::Under);
    p.solid(-.48f, .48f, 0, 1.5f, 0, .56f, Surface::Wood);
}
void pieCase(Pen& p, float x, float y, float z) {
    p.slab(S::Chrome, x - .42f, x + .42f, y, y + .05f, z - .22f, z + .22f, kChrome, Whole);
    for (float e : { -.40f, .40f }) for (float d : { -.20f, .20f }) p.slab(S::Metal, x + e - .012f, x + e + .012f, y + .05f, y + .68f, z + d - .012f,
        z + d + .012f, kChrome, Standing);
    p.slab(S::Chrome, x - .42f, x + .42f, y + .68f, y + .72f, z - .22f, z + .22f, kChrome, Whole);
    for (int r = 0; r < 2; ++r) for (int i = 0; i < 2; ++i) { const float yy = y + .06f + .32f * (float)r, xx = x - .20f + .40f * (float)i;
        if (i == 0) p.slab(S::Brushed, x - .39f, x + .39f, yy - .012f, yy, z - .19f, z + .19f, ink::steel, Whole);
        p.turnedOn(S::Plaster, xx, yy, z, { { .13f, 0 }, { .175f, .05f }, { .16f, .065f }, { 0, .085f + .03f * (float)r } },
        r ? (i ? ink::cream : Vec3(.60f, .44f, .14f)) : (i ? Vec3(.36f, .06f, .08f) : Vec3(.50f, .28f, .10f)), 11); }
}
void range(Pen p, float len, bool woks) {              // a cooking range on a wall, its hood, its flames
    const float h = .5f * len;
    p.slab(S::Brushed, -h, h, 0, .86f, .05f, .85f, ink::steel, Standing);
    p.slab(S::Chrome, -h, h, .86f, 1.35f, .02f, .07f, ink::chrome, Standing);
    p.sheet(p.of(S::Brushed), Vec3(0, .4f, 1), Vec3(-h, 1.95f, 1.0f), Vec3(h, 1.95f, 1.0f), Vec3(h, 2.6f, .45f), Vec3(-h, 2.6f, .45f), ink::steel,
        true);
    for (float x : { -h, h }) p.sheet(p.of(S::Metal), Vec3(1, 0, 0), Vec3(x, 1.95f, .02f), Vec3(x, 1.95f, 1.0f), Vec3(x, 2.6f, .45f),
        Vec3(x, 2.6f, .02f), ink::steel * .9f, true);
    const int n = (int)(len / .62f);
    for (int i = 0; i < n; ++i) {
        const float x = -h + len * ((float)i + .5f) / (float)n;
        p.turnedOn(S::Enamel, x, .86f, .45f, { { .16f, 0 }, { .16f, .03f }, { .10f, .03f } }, ink::black, 8);
        for (int k = 0; k < 5; ++k) { const float a = 1.257f * (float)k; nymesh::ball(p.glow(), p.f.at(x + .11f * std::sin(a), .90f,
            .45f + .11f * std::cos(a)), Vec3(.018f, .035f, .018f), Vec3(.15f, .40f, 1.0f), 2, 4); }
        if (woks) { p.turnedOn(S::Enamel, x, .92f, .45f, { { .08f, 0 }, { .26f, .13f }, { .25f, .13f }, { 0, .03f } }, ink::black * 1.5f, 10);
            if (i & 1) p.ball(S::Plaster, x, 1.0f, .45f, .16f, .05f, .15f, kFruit[(i * 3) % 8], 3, 7); }
        else if (i % 2) pot(p, x, .92f, .45f, .19f, .26f, ink::steel);
        else { p.turnedOn(S::Enamel, x, .92f, .45f, { { .17f, 0 }, { .19f, .05f }, { .17f, .045f }, { 0, .015f } }, ink::black * 1.4f, 10);
            p.pipe(S::Enamel, Vec3(x, .96f, .62f), Vec3(x, .99f, .98f), .014f, ink::black, 4); }
    }
    p.solid(-h, h, 0, .92f, .05f, .85f, Surface::Metal);
}
void fridge(Pen p) {
    p.slab(S::Chrome, -1.0f, 1.0f, 0, 2.1f, 0, .80f, ink::chrome, Standing);
    p.slab(S::Enamel, -.01f, .01f, .10f, 2.0f, .80f, .81f, ink::black, OnWall);
    for (float x : { -.10f, .06f }) p.slab(S::Brushed, x, x + .04f, .9f, 1.4f, .82f, .86f, ink::steel, Whole);
    p.solid(-1.0f, 1.0f, 0, 2.1f, 0, .80f, Surface::Metal);
}
void sinks(Pen p) {                                    // two, and the plates that wait for them
    p.slab(S::Brushed, -1.2f, 1.2f, .55f, .92f, .02f, .60f, ink::steel, Whole); for (float x : { -.55f, .55f }) { p.floor(S::Brushed, x - .42f, x + .42f,
        .10f, .52f, .925f, ink::iron); p.pipe(S::Chrome, Vec3(x, .92f, .08f), Vec3(x, 1.25f, .10f), .018f, ink::chrome, 5);
        p.pipe(S::Chrome, Vec3(x, 1.25f, .10f), Vec3(x, 1.18f, .30f), .016f, ink::chrome, 5); } for (float x : { -1.1f, 1.1f }) p.slab(S::Chrome,
        x - .03f, x + .03f, 0, .55f, .1f, .5f, ink::steel, Standing);
    for (int i = 0; i < 9; ++i) p.turnedOn(S::Plaster, -.95f, .925f + .02f * (float)i, .34f, { { .10f, 0 }, { .13f, .015f }, { 0, .015f } },
        ink::white, 9);
    p.solid(-1.2f, 1.2f, 0, .92f, .02f, .60f, Surface::Metal);
}
} // namespace

// ------------------------------------------------------------------ the diner ---
void diner(NyDetail& out) {
    const Plan plan = planOf(queens::Site::Diner);
    Works w(out, plan, 9404, 50.0f, 64.0f);
    const float a = 3.0f, b = 25.0f, C = 14.0f, f0 = 1.4f, f1 = 7.2f, top = 3.55f;
    civ::Finish car = civ::finish(Vec3(.66f, .62f, .52f), 1.0f, kMintTile, civ::Ground::Checks, Vec3(.62f, .62f, .58f), Vec3(.09f, .09f, .10f));
    car.dress.dadoSkin = S::Stone; car.dress.crown = .10f; car.grain = .42f; car.ceiling = Vec3(.66f, .64f, .56f);
    civ::Finish cook = civ::finish(Vec3(.66f, .67f, .64f), 1.7f, Vec3(.64f, .66f, .64f), civ::Ground::Tiles, Vec3(.40f, .16f, .11f), Vec3());
    cook.dress.dadoSkin = S::Stone;
    const int shell = w.volume({ a, b, 0, top, f0, f1 }, S::Chrome, kChrome * .92f, .05f);
    const int rear = w.volume({ 8.0f, 21.0f, 0, 3.9f, f1, 14.6f }, S::Brick, Vec3(.44f, .34f, .26f), .5f);
    const int room = w.space({ a + .25f, b - .25f, civ::kFoot, 3.05f, f0 + .25f, 6.95f }, car, "Meridian Diner", .34f, .45f);
    const int kitchen = w.space({ 8.3f, 20.7f, civ::kFoot, 3.3f, 7.4f, 14.3f }, cook, "Diner kitchen", .24f, .6f);
    w.door(room, 0, C - .70f, C + .70f, 2.35f, kChrome, .07f);
    const float bays[2][2] = { { a + .75f, C - 1.15f }, { C + 1.15f, b - .75f } };
    for (auto& o : bays) w.hatch(room, 0, o[0], o[1], 1.05f, 2.30f, kChrome, .05f);
    for (int wall : { 1, 3 }) w.hatch(room, wall, f0 + .8f, f0 + 3.4f, 1.05f, 2.30f, kChrome, .05f);
    w.hatch(room, 2, C - 3.0f, C + .6f, 1.30f, 2.0f, kChrome, .06f);          // plates come through here
    w.door(room, 2, 17.4f, 18.4f, 2.15f, kChrome, .06f);
    w.leafed(kitchen, 2, 10.0f, 11.1f, Vec3(.30f, .10f, .07f));
    w.windows(rear, 1, 9.0f, 13.6f, 2, 1.2f, 1.5f, 2.6f, 2, 2, ink::steel);
    w.raise();
    for (auto& o : bays) glaze(w, o[0], o[1], 1.05f, 2.30f, 4, kChrome, f0 + .10f);
    for (int s = 0; s < 2; ++s) { const float u = s ? b - .10f : a + .10f; w.s.solid(u - .04f, u + .04f, 1.05f, 2.30f, f0 + .8f, f0 + 3.4f,
        Surface::Glass); Pen q = in(w, u, f0 + 2.1f, s ? nya::kToRight : nya::kToLeft, 0); for (float x : { -1.27f, 0.0f, 1.27f }) q.slab(S::Metal,
        x - .03f, x + .03f, 1.05f, 2.30f, -.03f, .03f, kChrome, Whole); }

    // The skin: ribs all along, a red band and a green one, a roof in three steps like a railway car's.
    for (int k = 0; k < 4; ++k) {
        const nya::Face f = w.outer(shell, k);
        const float len = f.len;
        Pen p(w.s.fine.at(f.at(.5f * len, 0, 0)), out, { f.at(.5f * len, 0, 0), f.r * -1.0f, f.n });
        const float hx = .5f * len;
        auto strip = [&](float y0, float y1, float d, const Vec3& col, bool cut) {
            if (!cut || k == 2) { p.slab(S::Metal, -hx - d, hx + d, y0, y1, 0, d, col, Whole); return; }
            if (k == 0) { p.slab(S::Metal, .80f, hx + d, y0, y1, 0, d, col, Whole); p.slab(S::Metal, -hx - d, -.80f, y0, y1, 0, d, col, Whole); }
            else p.slab(S::Metal, -hx - d, hx + d, y0, y1, 0, d, col, Whole);
        };
        if (k == 2) continue;                          // the back is brick and bins: nobody polished it
        for (int i = 0; i < 6; ++i) strip(.16f + .125f * (float)i, .215f + .125f * (float)i, .035f, i == 5 ? kRedSeat : kChrome * 1.12f, true);
        strip(.93f, 1.0f, .05f, kRedSeat, true);
        strip(2.46f, 2.86f, .045f, kRedSeat, false);
        for (int i = 0; i < 4; ++i) strip(2.95f + .13f * (float)i, 3.01f + .13f * (float)i, .035f, kChrome * 1.12f, false);
        p.slab(p.glow(), -hx, hx, 2.875f, 2.905f, .02f, .06f, kNeon[4], Whole);
    }
    {
        Pen p = street(w, C, f0);
        const float h = .5f * (b - a);
        for (int i = 0; i < 3; ++i) { const float in = .35f + .55f * (float)i; p.slab(S::Metal, -h + in, h - in, top + .16f * (float)i,
            top + .16f * (float)(i + 1), -(f1 - f0) + in, -in, kChrome * (.80f - .10f * (float)i), Standing); }
        line(p, p.of(S::Moulded), "STEAKS - CHOPS - PIE", 6.0f, 2.66f, .050f, .24f, 7.6f, ink::cream); line(p, p.of(S::Moulded), "BREAKFAST ALL DAY",
            -6.0f, 2.66f, .050f, .24f, 7.6f, ink::cream);
        // The name in letters taller than the cook, on legs along the roof.
        for (int i = 0; i < 9; ++i) p.pipe(S::Metal, Vec3(-5.2f + 1.3f * (float)i, top + .3f, -1.35f), Vec3(-5.2f + 1.3f * (float)i, top + 1.75f,
            -1.35f), .03f, ink::iron, 4);
        for (float y : { top + .75f, top + 1.70f }) p.slab(S::Ironwork, -5.5f, 5.5f, y, y + .05f, -1.38f, -1.32f, ink::iron, Whole);
        neon(p, "MERIDIAN DINER", 0, top + 1.26f, -1.30f, .92f, 11.0f, kNeon[0]);
        // Over the door: a hood, a clock, a mat; tubs with small trees either side.
        p.slab(S::Chrome, -1.15f, 1.15f, 2.44f, 2.60f, .05f, 1.05f, kChrome, Whole); p.slab(p.glow(), -1.13f, 1.13f, 2.40f, 2.44f, .95f, 1.03f,
            kNeon[1], Whole);
        nyshop::clock(p, 0, 3.12f, .06f, .24f);
        p.floor(S::Plaster, -.8f, .8f, .06f, 1.1f, .012f, ink::black * 1.6f);
        for (float x : { -1.7f, 1.7f }) { p.turnedOn(S::Metal, x, 0, .55f, { { .24f, 0 }, { .30f, .45f }, { .26f, .45f }, { 0, .40f } }, kRedSeat,
            10); for (int i = 0; i < 3; ++i) p.ball(S::Grass, x, .62f + .27f * (float)i, .55f, .26f - .06f * (float)i, .19f, .26f - .06f * (float)i,
            Vec3(.36f, .58f, .28f), 4, 8); p.solid(x - .28f, x + .28f, 0, .5f, .27f, .83f, Surface::Metal); }
        out.lamps.push_back({ p.f.at(0, 2.35f, .8f), ink::warm, 160, 9, 76, 24 });
        out.lamps.push_back({ p.f.at(0, 4.0f, .6f), Vec3(1.0f, .30f, .22f), 200, 12, 80, 30 });
    }
    {   // The mast that the star turns on.
        Pen p = street(w, (plan.o.x - 2333.0f), 2.0f);
        p.pipe(p.of(S::Ironwork), Vec3(0, 0, 0), Vec3(0, 6.9f, 0), .16f, .10f, ink::iron * 1.6f, 8);
        p.slab(S::Stone, -.4f, .4f, 0, .4f, -.4f, .4f, ink::stone, Standing);
        p.solid(-.4f, .4f, 0, 3.0f, -.4f, .4f, Surface::Metal);
    }

    // ---- inside: booths on the window, stools on the counter, everything on the back bar
    Dice g(94044);
    g.grain = 1.5f;
    const float pitch = 2.15f;
    for (int s = 0; s < 2; ++s) for (int i = 0; i < 4; ++i) {
        const float u = s ? b - .30f - pitch * ((float)i + .5f) : a + .30f + pitch * ((float)i + .5f);
        Pen p = in(w, u, f0 + .25f, nya::kToBack);
        windowBooth(p, g, pitch - .02f);
        if (i % 2 == 0) spot(p, out, NyUse::Seat, .58f, 1.24f, -1, 0, "A booth in the Meridian Diner");
    }
    {
        const float u0 = 5.4f, u1 = 21.6f, mid = .5f * (u0 + u1), len = u1 - u0;
        Pen p = in(w, mid, 5.22f, nya::kToFront);
        nyshop::counter(p, g, len, .60f, 1.02f, nyshop::Counter::Steel, kChrome, ink::cream);
        for (int i = 0; i < 14; ++i) { const float x = -.5f * len + .65f + (len - 1.3f) * (float)i / 13; nyshop::stool(p, x, .98f, .74f, kRedSeat);
            if (i % 4 == 1) spot(p, out, NyUse::Seat, x, 1.0f, 0, -1, "A stool at the counter"); }
        for (int i = 0; i < 9; ++i) { const float x = -.5f * len + 1.2f + 1.75f * (float)i; if (std::fabs(x) < 1.0f) continue;
            p.turnedOn(S::Moulded, x, 1.02f, .30f, { { .09f, 0 }, { .13f, .015f }, { 0, .01f } }, ink::white, 9);
            nyshop::cup(p, x + .22f, 1.02f, .32f, ink::white); p.slab(S::Metal, x - .30f, x - .19f, 1.02f, 1.16f, .22f, .32f, kChrome, Standing); }
        pieCase(p, -3.6f, 1.02f, .28f); pieCase(p, 3.4f, 1.02f, .28f);
        nyshop::till(p, 0, 1.02f, .30f, kRedSeat);
        spot(p, out, NyUse::Shop, 0, 1.42f, 0, -1, "Meridian Diner", (int)ShopKind::Diner);
        // The back bar: steel, urns, a shake machine, cereal nobody has asked for since spring.
        Pen q = in(w, 10.6f, 6.94f, nya::kToFront);
        q.slab(S::Metal, -6.2f, 6.2f, 0, .92f, 0, .55f, kChrome * .85f, Standing); q.slab(S::Metal, -6.2f, 6.2f, .92f, .96f, 0, .57f, ink::steel,
            OnWall); q.solid(-6.2f, 6.2f, 0, .96f, 0, .57f, Surface::Metal);
        for (float x : { 3.9f, 4.6f }) { q.turnedOn(S::Chrome, x, .96f, .28f, { { .20f, 0 }, { .20f, .62f }, { .08f, .72f }, { 0, .74f } }, kChrome,
            12); q.pipe(S::Enamel, Vec3(x, 1.10f, .48f), Vec3(x, 1.10f, .56f), .02f, ink::black, 5); }
        for (int i = 0; i < 3; ++i) { const float x = -4.2f + .34f * (float)i; q.slab(S::Metal, x - .08f, x + .08f, .96f, 1.48f, .10f, .22f,
            kMintTile, Standing); q.turnedOn(S::Chrome, x, 1.0f, .32f, { { .05f, 0 }, { .065f, .20f }, { .06f, .20f } }, kChrome, 8);
            q.slab(S::Metal, x - .07f, x + .07f, 1.40f, 1.50f, .20f, .40f, kMintTile, Whole); }
        nyshop::goods(q, g, Stock::Packs, -6.1f, -4.7f, .96f, .42f, .3f, .34f);
        nyshop::goods(q, g, Stock::Bottles, 5.0f, 6.1f, .96f, .42f, .3f, .34f);
        for (int i = 0; i < 4; ++i) nyshop::menuBoard(in(w, 6.4f + 2.6f * (float)i + (i > 1 ? 2.8f : 0.0f), 6.94f, nya::kToFront), g, 0, 2.52f, 2.2f,
            .72f, i == 0 ? "EGGS" : i == 1 ? "GRIDDLE" : i == 2 ? "SHAKES" : "PIE", ink::black * 1.5f, ink::cream);
        // On the sill of the hatch: orders up.
        Pen t = in(w, C - 1.2f, 7.17f, nya::kToFront, 1.30f);
        for (int i = 0; i < 4; ++i) { const float x = -1.3f + .82f * (float)i; t.turnedOn(S::Plaster, x, .005f, 0, { { .09f, 0 }, { .14f, .02f },
            { 0, .012f } }, ink::white, 10); t.ball(S::Moulded, x, .04f, 0, .085f, .035f, .07f, kFruit[(i * 3) % 8], 3, 6); }
        for (int i = 0; i < 7; ++i) t.sheet(t.of(S::Plaster), Vec3(0, 0, 1), Vec3(-1.5f + .45f * (float)i, .50f, .08f),
            Vec3(-1.35f + .45f * (float)i, .50f, .08f), Vec3(-1.35f + .45f * (float)i, .69f, .08f), Vec3(-1.5f + .45f * (float)i, .69f, .08f),
            i % 3 ? ink::cream : ink::yellow, true);
    }
    jukebox(in(w, b - .28f, 5.9f, nya::kToLeft));
    { Pen p = in(w, a + .27f, 5.9f, nya::kToRight); for (int i = 0; i < 3; ++i) { p.pipe(S::Metal, Vec3(-.35f + .35f * (float)i, 1.75f, 0),
        Vec3(-.35f + .35f * (float)i, 1.78f, .13f), .012f, kChrome, 4); } nyshop::shirt(p, -.30f, 1.62f, .14f, .46f, .70f, ink::iron * 2, true);
        nyshop::poster(p, g, .35f, 2.1f, .5f, .65f, kChrome); }
    for (int i = 0; i < 8; ++i) { const float u = a + 1.6f + 2.69f * (float)i; dropIn(w, u, 3.05f, f0 + .95f, .62f, kRedSeat, ink::warm, 0,
        i % 2 ? 95.0f : 0.0f); if (i % 2 == 0) { civ::tubes(w, u + 1.0f, 3.05f, 4.9f, 2.2f, true); lampIn(w, u + 1.0f, 2.7f, 4.9f, ink::warm, 110,
        9); } }

    // ---- the kitchen
    range(in(w, 13.0f, 14.28f, nya::kToFront), 3.8f, false);
    { Pen p = in(w, 16.8f, 14.28f, nya::kToFront); p.slab(S::Brushed, -1.1f, 1.1f, .0f, .88f, .05f, .85f, ink::steel, Standing);
        p.slab(S::Metal, -1.05f, 1.05f, .88f, .92f, .10f, .80f, ink::black * 1.6f, OnWall); for (int i = 0; i < 6; ++i) p.ball(S::Plaster,
        -.8f + .32f * (float)i, .935f, .30f + .25f * (float)(i & 1), .10f, .025f, .09f, i % 3 ? Vec3(.34f, .16f, .07f) : Vec3(.70f, .60f, .20f), 2,
        7); p.solid(-1.1f, 1.1f, 0, .92f, .05f, .85f, Surface::Metal); }
    { Pen p = in(w, 12.6f, 10.4f, nya::kToFront); p.slab(S::Chrome, -1.5f, 1.5f, .86f, .90f, -.42f, .42f, ink::chrome, Whole);
        for (float x : { -1.4f, 1.4f }) p.slab(S::Brushed, x - .03f, x + .03f, 0, .86f, -.35f, .35f, ink::steel, Standing);
        p.solid(-1.5f, 1.5f, 0, .90f, -.42f, .42f, Surface::Metal); for (int i = 0; i < 5; ++i) p.turnedOn(S::Metal, -1.2f + .55f * (float)i, .90f,
        0, { { .12f, 0 }, { .17f, .12f }, { .15f, .12f }, { 0, .06f } }, i & 1 ? ink::steel : kFruit[i], 9); }
    fridge(in(w, 20.68f, 10.5f, nya::kToLeft));
    sinks(in(w, 8.32f, 10.8f, nya::kToRight));
    tubeIn(w, 11.5f, 3.3f, 11.0f, 1.8f, true, 140); tubeIn(w, 17.0f, 3.3f, 11.0f, 1.8f, true, 140);

    // ---- the yard: tar with bays on it, crates, bins, a fence along the back
    {
        const Vec3 at = plan.at(C, 0, 18.5f);
        SimpleMeshData& m = w.s.fine.at(at).of(S::Asphalt);
        auto rect = [&](SimpleMeshData& to, float u0, float u1, float v0, float v1, float y, const Vec3& c) { const Vec3 p = plan.at(u0, 0, v0),
            q = plan.at(u1, 0, v1); mat(to, std::min(p.x, q.x), std::min(p.z, q.z), std::max(p.x, q.x), std::max(p.z, q.z), y, c); };
        rect(m, .1f, 28.5f, 14.62f, 22.9f, .010f, Vec3(.15f, .15f, .155f)); rect(m, 21.02f, 28.5f, 7.25f, 14.62f, .010f, Vec3(.15f, .15f, .155f));
        rect(m, .1f, 7.98f, 7.25f, 14.62f, .010f, Vec3(.15f, .15f, .155f));
        for (int i = 0; i < 6; ++i) rect(w.s.fine.at(at).of(S::Plaster), 6.0f + 2.7f * (float)i, 6.1f + 2.7f * (float)i, 17.8f, 22.4f, .016f,
            ink::white * .8f);
        Pen p = in(w, 13.6f, 15.3f, nya::kToBack, 0);
        p.slab(S::Metal, -.9f, .9f, .15f, 1.25f, -.55f, .55f, Vec3(.06f, .20f, .12f), Whole); p.sheet(p.of(S::Metal), Vec3(0, 1, .2f),
            Vec3(-.92f, 1.40f, -.55f), Vec3(.92f, 1.40f, -.55f), Vec3(.92f, 1.26f, .58f), Vec3(-.92f, 1.26f, .58f), ink::black * 1.6f, true);
            p.solid(-.9f, .9f, 0, 1.3f, -.55f, .55f, Surface::Metal);
        { Pen q = in(w, 14.6f, 14.62f, nya::kToBack, 0); line(q, q.of(S::Plaster), "MERIDIAN DINER - DELIVERIES", 0, 3.2f, .012f, .34f, 9.0f,
            ink::cream); for (float x : { -3.0f, 4.6f }) { q.slab(S::Metal, x - .35f, x + .35f, 2.2f, 2.7f, 0, .30f, ink::steel, Whole);
            for (int i = 0; i < 4; ++i) q.face(q.of(S::Metal), x - .30f, x + .30f, 2.26f + .11f * (float)i, 2.31f + .11f * (float)i, .306f,
            ink::iron); } bottleOfGas(q, 5.6f, .3f, ink::blue * 1.5f); bottleOfGas(q, 5.98f, .3f, ink::orange); }
        { Pen q = in(w, 13.0f, 11.6f, nya::kToFront, 3.9f); q.slab(S::Brushed, -.9f, .9f, 0, .95f, -.7f, .7f, ink::steel, Standing);
            q.pipe(S::Brushed, Vec3(0, .95f, 0), Vec3(0, 1.9f, 0), .22f, ink::steel * .8f, 9); q.slab(S::Brushed, 3.2f, 4.7f, .1f, .8f, -.5f, .5f,
            ink::steel * .9f, Whole); q.disc(q.of(S::Brushed), Vec3(3.95f, .805f, 0), kUp, .36f, ink::iron, 12); }
        for (int i = 0; i < 7; ++i) p.slab(S::Plaster, 1.5f + .42f * (float)(i % 3), 1.88f + .42f * (float)(i % 3), .30f * (float)(i / 3),
            .28f + .30f * (float)(i / 3), -.5f, -.12f, i & 1 ? ink::blue * 1.4f : kLoud[0], Whole);
        NyPart& q = w.s.fine.at(plan.at(C, 0, 22.7f));
        rail(out, q.of(S::Ironwork), plan.at(.2f, 0, 22.8f), plan.at(24.0f, 0, 22.8f), ink::iron * 1.5f, 2.4f, 5);
    }
}

// ---------------------------------------------------------- the dumpling house ---
void dumplings(NyDetail& out) {
    const Plan plan = planOf(queens::Site::Dumplings);
    Works w(out, plan, 9505);
    const float W = plan.w, C = .5f * W;
    const Vec3 lacquer(.46f, .045f, .035f), gold = kGoldPaint;
    Trade t{ "GOLDEN CARP DUMPLINGS", "HAND FOLDED - SOUP - ROAST DUCK - TEA", "Dumpling house", "Dumpling kitchen", S::Brick,
        Vec3(.34f, .30f, .26f), 13.2f, 12.4f, 3.8f, 3.2f,
             civ::finish(Vec3(.62f, .46f, .28f), 1.1f, lacquer, civ::Ground::Tiles, Vec3(.34f, .12f, .08f), Vec3(.28f, .10f, .07f)),
             civ::finish(Vec3(.66f, .67f, .64f), 1.7f, Vec3(.62f, .64f, .62f), civ::Ground::Tiles, Vec3(.46f, .44f, .40f), Vec3()),
             lacquer, Vec3(.40f, .04f, .03f), Vec3(.70f, .50f, .14f), .70f, 12.6f, true };
    t.back.dress.dadoSkin = S::Stone;
    const Shell s = raise(w, t);
    (void)s;
    Dice g(95055);
    g.grain = 1.5f;
    // Outside: a tiled eave with turned up ends, lanterns under it, two boards of neon up the wall.
    {
        Pen p = street(w, C);
        const float h = .5f * W - .1f;
        for (int i = 0; i < 8; ++i) { const float x0 = lerpf(-h, h, (float)i / 8), x1 = lerpf(-h, h, (float)(i + 1) / 8), u0 = .28f * sq(sq(x0 / h)),
            u1 = .28f * sq(sq(x1 / h)); p.sheet(p.of(S::Metal), Vec3(0, 1, .5f), Vec3(x0, 4.28f, .13f), Vec3(x1, 4.28f, .13f),
            Vec3(x1, 3.92f + u1, 1.05f), Vec3(x0, 3.92f + u0, 1.05f), Vec3(.06f, .24f, .17f) * (i & 1 ? 1.15f : 1.0f), true);
            p.sheet(p.of(S::Metal), Vec3(0, 0, 1), Vec3(x0, 3.84f + u0, 1.055f), Vec3(x1, 3.84f + u1, 1.055f), Vec3(x1, 3.94f + u1, 1.055f),
            Vec3(x0, 3.94f + u0, 1.055f), gold, true); }
        for (float x : { -6.4f, -5.5f, 5.5f, 6.4f }) lantern(p, x, 4.0f, .82f, .26f, kLampRed);
        p.f.o.y = 4.9f;
        blade(p, p, -h + .7f, 0, 5.6f, .70f, "DUMPLINGS", lacquer, Vec3(1.0f, .62f, .10f), 1); blade(p, p, h - .7f, .4f, 4.4f, .60f, "SOUP",
            Vec3(.05f, .20f, .15f), kNeon[2], 1);
    }
    // The way in: a stand for the names of who waits, the cat, the tank.
    { Pen p = in(w, 6.2f, 2.0f, nya::kToLeft); p.slab(S::Wood, -.75f, .75f, 0, 1.05f, -.30f, .30f, lacquer, Standing);
        p.slab(S::Wood, -.80f, .80f, 1.05f, 1.10f, -.35f, .35f, ink::black * 1.5f, Whole); for (float x : { -.4f, .4f }) p.face(p.of(S::Metal),
        x - .28f, x + .28f, .2f, .88f, .306f, gold); luckyCat(p, .42f, 1.10f, 0, .42f, gold * 1.05f);
        nyshop::till(p, -.35f, 1.10f, 0, ink::black * 1.6f); p.solid(-.75f, .75f, 0, 1.1f, -.32f, .32f, Surface::Wood);
        spot(p, out, NyUse::Shop, 0, 1.0f, 0, -1, "Golden Carp Dumplings", (int)ShopKind::Diner); }
    { Pen p = in(w, 11.0f, .95f, nya::kToBack); p.slab(S::Varnished, -1.5f, 1.5f, 0, .72f, -.36f, .36f, ink::walnut, Standing);
        p.face(p.glow(), -1.45f, 1.45f, .76f, 1.62f, -.30f, Vec3(.06f, .34f, .42f)); p.face(p.glow(), -1.45f, 1.45f, .76f, 1.62f, -.31f,
        Vec3(.06f, .34f, .42f), -1.0f); p.floor(S::Plaster, -1.45f, 1.45f, -.30f, .33f, .76f, ink::stone * .7f);
      for (float x : { -1.48f, 1.48f }) for (float z : { -.34f, .34f }) p.slab(S::Metal, x - .02f, x + .02f, .72f, 1.66f, z - .02f, z + .02f,
          ink::steel, Standing); p.slab(S::Metal, -1.5f, 1.5f, 1.64f, 1.74f, -.36f, .36f, ink::black * 1.5f, Whole);
      for (int i = 0; i < 9; ++i) { Pen q = p.turned(-1.2f + .30f * (float)i, .95f + .07f * (float)((i * 5) % 8), -.08f + .10f * (float)(i % 3),
          i & 1 ? .4f : 2.8f); q.ball(S::Brushed, 0, 0, 0, .12f, .055f, .03f, i % 3 ? Vec3(.70f, .28f, .04f) : ink::steel, 4, 7);
          nymesh::tri(q.of(S::Metal), q.f.z, q.f.at(.10f, 0, 0), q.f.at(.20f, .06f, 0), q.f.at(.20f, -.06f, 0), Vec3(.62f, .24f, .04f));
          nymesh::tri(q.of(S::Metal), q.f.z * -1.0f, q.f.at(.10f, 0, 0), q.f.at(.20f, .06f, 0), q.f.at(.20f, -.06f, 0), Vec3(.62f, .24f, .04f)); }
      for (int i = 0; i < 6; ++i) p.pipe(p.of(S::Grass), Vec3(-1.3f + .5f * (float)i, .76f, -.15f), Vec3(-1.25f + .5f * (float)i,
          1.2f + .05f * (float)(i % 3), -.12f), .03f, .008f, Vec3(.30f, .60f, .28f), 4);
      p.solid(-1.5f, 1.5f, 0, 1.74f, -.36f, .36f, Surface::Glass); spot(p, out, NyUse::Look, 0, .95f, 0, -1,
          "The carp in the tank are not on the menu. Those are his friends."); }
    // Round tables, a turning tray in the middle of each, six chairs, tea.
    static const float place_[6][2] = { { 2.2f, 5.2f }, { 5.9f, 5.0f }, { 9.7f, 4.6f }, { 3.0f, 9.0f }, { 6.9f, 8.7f }, { 10.8f, 8.3f } };
    for (int i = 0; i < 6; ++i) {
        const float r = .72f;
        Pen p = in(w, place_[i][0], place_[i][1], nya::kToFront);
        nyshop::table(p, r, r, .74f, i & 1 ? Vec3(.60f, .10f, .07f) : ink::cream, true);
        p.turnedOn(S::Varnished, 0, .745f, 0, { { .30f, 0 }, { .32f, .035f }, { 0, .035f } }, ink::walnut, 14);
        const float turn0 = .3f + .5f * (float)i;
        for (int k = 0; k < 6; ++k) {
            const float an = turn0 + TWO_PI * (float)k / 6;
            nyshop::chair(p.turned(1.06f * std::sin(an), 0, 1.06f * std::cos(an), an + PI), k & 1 ? lacquer : ink::walnut, false);
            const float x = .52f * std::sin(an), z = .52f * std::cos(an);
            p.turnedOn(S::Moulded, x, .745f, z, { { .07f, 0 }, { .10f, .012f }, { 0, .01f } }, ink::white, 8);
            if (k % 2 == 0) bowl(p, x * .95f, .757f, z * .95f, ink::white, kFruit[(i + k) % 8]);
        }
        steamers(p, .10f, .78f, .08f, .13f, 1 + i % 3); p.turnedOn(S::Plaster, -.14f, .78f, -.06f, { { .05f, 0 }, { .09f, .06f }, { .05f, .13f },
            { 0, .15f } }, ink::white, 8);
        spot(p, out, NyUse::Seat, 1.06f * std::sin(turn0), 1.06f * std::cos(turn0), -std::sin(turn0), -std::cos(turn0), "A chair at a round table");
        // A big paper lamp over every table.
        Pen q = in(w, place_[i][0], place_[i][1], nya::kToFront, 0);
        q.pipe(S::Enamel, Vec3(0, 3.1f, 0), Vec3(0, 3.8f, 0), .01f, ink::black, 3); lantern(q, 0, 3.12f, 0, .34f, i & 1 ? kLampRed : Vec3(1.0f, .60f,
            .20f));
        lampIn(w, place_[i][0], 2.15f, place_[i][1], Vec3(1.0f, .64f, .36f), 105, 8);
    }
    // Four pillars of lacquer; a gate for the moon painted on the long wall; a carp in gold.
    for (float u : { 4.3f, 8.3f }) for (float v : { 6.9f, 10.9f }) { Pen p = in(w, u, v, nya::kToFront);
        p.turnedOn(S::Wood, 0, 0, 0, { { .20f, 0 }, { .20f, .20f }, { .14f, .24f }, { .14f, 3.40f }, { .22f, 3.46f }, { .22f, 3.65f } }, lacquer,
        12); p.turnedOn(S::Metal, 0, 1.2f, 0, { { .148f, 0 }, { .150f, .30f } }, gold, 12); p.solid(-.16f, .16f, 0, 3.4f, -.16f, .16f,
        Surface::Wood); }
    { Pen p = in(w, .33f, 7.4f, nya::kToRight); p.disc(p.of(S::Plaster), Vec3(0, 2.1f, .015f), Vec3(0, 0, 1), 1.15f, gold, 26);
        p.disc(p.of(S::Plaster), Vec3(0, 2.1f, .025f), Vec3(0, 0, 1), 1.03f, Vec3(.05f, .16f, .24f), 26);
        p.disc(p.of(S::Moulded), Vec3(.42f, 2.45f, .032f), Vec3(0, 0, 1), .30f, ink::cream, 16);
      for (int i = 0; i < 5; ++i) p.ball(S::Metal, -.45f + .2f * (float)i, 1.72f + .10f * std::sin(1.2f * (float)i), .05f, .17f - .02f * (float)i,
          .12f - .017f * (float)i, .04f, gold * (1.0f + .06f * (float)(i & 1)), 4, 8);
      for (float s2 : { -1.0f, 1.0f }) for (int i = 0; i < 3; ++i) nyshop::poster(p, g, s2 * (1.9f + .9f * (float)i), 2.1f, .6f, 1.1f, lacquer); }
    { Pen p = in(w, W - .33f, 5.4f, nya::kToLeft); for (int i = 0; i < 6; ++i) { const float x = -2.5f + 1.0f * (float)i;
        p.face(p.of(S::Moulded), x - .30f, x + .30f, 1.3f, 2.9f, .012f, i & 1 ? ink::cream : kLoud[0]);
        column(p, p.of(S::Moulded), i % 3 == 0 ? "SOUP" : i % 3 == 1 ? "DUCK" : "RICE", 0 + x, 2.8f, .020f, .26f, .34f, i & 1 ? kLoud[0] : gold); } }
    // The pass: steamers behind glass, ducks on a rail; the kitchen beyond.
    { Pen p = in(w, 7.2f, 11.5f, nya::kToFront); nyshop::counter(p, g, 6.4f, .62f, 1.05f, nyshop::Counter::Tiles, Vec3(.46f, .10f, .07f),
        ink::steel); for (int i = 0; i < 5; ++i) steamers(p, 2.7f - .56f * (float)i, 1.05f, .30f, .23f, 2 + (i * 2) % 4);
        ducks(p, -2.9f, -.2f, 2.35f, .28f, 7); for (float x : { -3.0f, -.1f }) p.pipe(S::Metal, Vec3(x, 1.05f, .28f), Vec3(x, 2.36f, .28f), .016f,
        ink::chrome, 4); p.slab(p.glow(), -2.9f, -.2f, 2.42f, 2.46f, .20f, .30f, Vec3(1.0f, .50f, .20f), Whole);
        lampIn(w, 7.2f, 2.9f, 10.8f, ink::warm, 130, 8); }
    range(in(w, 5.0f, 18.66f, nya::kToFront), 5.4f, true);
    { Pen p = in(w, 6.4f, 15.4f, nya::kToFront); p.slab(S::Softwood, -2.0f, 2.0f, .84f, .90f, -.50f, .50f, ink::pine, Whole);
        for (float x : { -1.8f, 1.8f }) p.slab(S::Brushed, x - .04f, x + .04f, 0, .84f, -.4f, .4f, ink::steel, Standing);
        p.solid(-2.0f, 2.0f, 0, .90f, -.50f, .50f, Surface::Wood); p.floor(S::Plaster, -1.5f, 1.4f, -.35f, .35f, .905f, ink::white);
      for (int i = 0; i < 40; ++i) p.turnedOn(S::Plaster, -1.75f + .155f * (float)(i % 10), .91f, -.30f + .15f * (float)(i / 10),
          { { .045f, 0 }, { .035f, .03f }, { 0, .055f } }, ink::cream, 5); p.pipe(S::SignBoard, Vec3(.4f, .935f, .2f), Vec3(1.0f, .935f, .32f), .03f,
          ink::oak, 6); }
    { Pen p = in(w, W - .34f, 16.6f, nya::kToLeft); nyshop::shelves(p, g, 3.4f, { 2.2f, .5f, 4, ink::steel, S::Brushed, .15f, false, false },
        Stock::Crates, Stock::Jars); }
    fridge(in(w, 10.2f, 18.66f, nya::kToFront)); sinks(in(w, .34f, 17.2f, nya::kToRight));
    { Pen p = in(w, 6.4f, 15.4f, nya::kToFront, 0); p.pipe(S::Brushed, Vec3(-1.8f, 2.25f, 0), Vec3(1.8f, 2.25f, 0), .02f, ink::steel, 5);
        for (float x : { -1.7f, 1.7f }) p.pipe(S::Brushed, Vec3(x, 2.25f, 0), Vec3(x, 3.0f, 0), .012f, ink::steel, 4);
      for (int i = 0; i < 9; ++i) { const float x = -1.6f + .40f * (float)i; if (i % 3 == 0) { p.pipe(S::Metal, Vec3(x, 1.75f, 0), Vec3(x, 2.23f, 0),
          .010f, ink::chrome, 4); p.ball(S::Chrome, x, 1.70f, 0, .07f, .06f, .05f, ink::chrome, 3, 7); }
          else { p.pipe(p.of(S::Ironwork), Vec3(x, 1.92f, -.02f), Vec3(x, 1.92f, .05f), .17f, .10f, ink::iron * 1.6f, 11);
          p.pipe(S::Enamel, Vec3(x, 2.05f, 0), Vec3(x, 2.23f, 0), .012f, ink::black, 4); } } }
    for (int i = 0; i < 5; ++i) { Pen p = in(w, 1.9f + .62f * (float)i, 12.95f, nya::kToBack); if (i < 3) nyshop::crate(p, g, 0, 0, 0, .27f, .22f,
        .30f, kFruit[(i * 3 + 3) % 8]); else p.turnedOn(S::Plaster, 0, 0, 0, { { .22f, 0 }, { .27f, .12f }, { .26f, .42f }, { .12f, .56f },
        { .14f, .62f }, { 0, .60f } }, ink::cream, 8); }
    w.s.solid(1.6f, 4.7f, 0, .5f, 12.7f, 13.2f, Surface::Wood);
    for (int i = 0; i < 4; ++i) { Pen p = in(w, 1.0f, 13.6f + .60f * (float)i, nya::kToRight); steamers(p, 0, 0, 0, .27f, 5 + i % 3); }
    w.s.solid(.72f, 1.28f, 0, .9f, 13.3f, 15.7f, Surface::Wood);
    tubeIn(w, 4.6f, 3.0f, 15.6f, 1.8f, true, 135); tubeIn(w, 9.4f, 3.0f, 15.6f, 1.8f, true, 135);
}
} } } // namespace pm::queenspart::eat
