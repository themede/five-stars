// QueensMarketGreen.cpp - where people sit down: the market's stage and its wheel of lights,
// and Bridge Green, the plaza the bridge's road comes down through.
//
// The road crosses the green between z = 1229 and 1251 and belongs to the bridge; everything
// here keeps to the two lawns and the walks round them.
#include "QueensMarketKit.h"

namespace pm { namespace queenspart { namespace lanterns { namespace {
const Vec3 kBronze(.16f, .20f, .15f), kPaving(.47f, .44f, .39f), kLeafy(.10f, .26f, .07f);

void round(SimpleMeshData& m, const Vec3& c, float r, const Vec3& col, int n) {
    for (int i = 0; i < n; ++i) { const float a = TWO_PI * (float)i / (float)n, b = TWO_PI * (float)(i + 1) / (float)n;
        nymesh::tri(m, kUp, c, c + heading(a) * r, c + heading(b) * r, col); }
}

// Somebody in bronze, `h` tall: a coat, a head, a hat; one arm out toward `reach` in the pen.
void figure(Pen p, float h, bool skirt, const Vec3& reach) {
    p.turnedOn(S::Metal, 0, 0, 0, { { (skirt ? .20f : .13f) * h, 0 }, { .12f * h, .42f * h }, { .10f * h, .56f * h }, { .135f * h, .78f * h },
        { .05f * h, .84f * h }, { 0, .84f * h } }, kBronze, 9);
    p.ball(S::Bronze, 0, .90f * h, 0, .058f * h, .072f * h, .062f * h, kBronze * 1.15f, 5, 8);
    p.turnedOn(S::Metal, 0, .935f * h, 0, skirt ? std::vector<nymesh::Ring>{ { .075f * h, 0 }, { .06f * h, .04f * h }, { 0, .05f * h } }
        : std::vector<nymesh::Ring>{ { .11f * h, 0 }, { .066f * h, .012f * h }, { .06f * h, .07f * h }, { 0, .075f * h } }, kBronze * .9f, 9);
    const Vec3 a(.12f * h, .75f * h, 0), b = a + reach * (.36f * h);
    p.pipe(p.of(S::Bronze), a, b, .042f * h, .030f * h, kBronze, 6);
    p.ball(S::Bronze, b.x, b.y, b.z, .035f * h, .035f * h, .035f * h, kBronze * 1.15f, 3, 6);
    p.pipe(p.of(S::Bronze), Vec3(-.12f * h, .75f * h, 0), Vec3(-.17f * h, .44f * h, .05f * h), .042f * h, .030f * h, kBronze, 6);
}
void valise(Pen& p, float x, float y, float z, float w) {
    p.slab(S::Bronze, x - .5f * w, x + .5f * w, y, y + .66f * w, z - .16f * w, z + .16f * w, kBronze * .85f, Standing);
    for (float s : { -.28f, .28f }) p.slab(S::Bronze, x + s * w - .03f, x + s * w + .03f, y, y + .67f * w, z - .17f * w, z + .17f * w, kBronze * 1.2f,
        Standing);
    p.slab(S::Bronze, x - .12f * w, x + .12f * w, y + .70f * w, y + .76f * w, z - .02f, z + .02f, kBronze, Whole);
}

// Earth in a stone rim, and one colour at a time.
void bed(Sheets& s, NyDetail& out, float x0, float x1, float z0, float z1, const Vec3& bloom, const Vec3& edge) {
    const Vec3 c(.5f * (x0 + x1), 0, .5f * (z0 + z1));
    Pen p = penAt(s.at(c), out, c, Vec3(0, 0, 1));
    const float hx = .5f * (x1 - x0), hz = .5f * (z1 - z0);
    for (float e : { -1.0f, 1.0f }) { p.slab(S::Stone, -hx, hx, 0, .30f, e * hz - .12f, e * hz + .12f, kPaving, Standing);
        p.slab(S::Stone, e * hx - .12f, e * hx + .12f, 0, .295f, -hz + .12f, hz - .12f, kPaving, Standing); }
    p.floor(S::Plaster, -hx + .1f, hx - .1f, -hz + .1f, hz - .1f, .20f, Vec3(.12f, .08f, .05f));
    Dice g(seedAt(c.x, c.z, 51));
    const int nx = std::max(2, (int)(2 * hx / .52f)), nz = std::max(1, (int)(2 * hz / .52f));
    for (int i = 0; i < nx; ++i) for (int k = 0; k < nz; ++k) {
        const float x = lerpf(-hx + .22f, hx - .22f, ((float)i + .5f) / (float)nx) + g.in(-.05f, .05f), z = lerpf(-hz + .22f, hz - .22f,
            ((float)k + .5f) / (float)nz);
        const bool rim = i == 0 || k == 0 || i == nx - 1 || k == nz - 1;
        p.ball(S::Grass, x, .28f, z, .24f, .15f, .22f, Vec3(.40f, .62f, .30f), 2, 5);
        for (int j = 0; j < 3; ++j) { const float a = 2.1f * (float)j + (float)i; p.ball(S::Plaster, x + .12f * std::sin(a), .43f + .03f * (float)j,
            z + .12f * std::cos(a), .065f, .045f, .065f, (rim ? edge : bloom) * g.in(.8f, 1.15f), 2, 4); }
    }
    p.solid(-hx - .12f, hx + .12f, 0, .30f, -hz - .12f, hz + .12f, Surface::Stone);
}
// A stone board, two stone seats, a game that was left as it stands.
void chess(Pen p, NyDetail& out, Dice& g, bool seat) {
    p.turnedOn(S::Stone, 0, 0, 0, { { .28f, 0 }, { .12f, .12f }, { .12f, .66f }, { .30f, .70f } }, kPaving, 8);
    p.slab(S::Stone, -.45f, .45f, .70f, .76f, -.45f, .45f, kPaving * 1.1f, Whole);
    p.floor(S::Plaster, -.28f, .28f, -.28f, .28f, .765f, ink::cream);
    for (int i = 0; i < 8; ++i) for (int k = 0; k < 8; ++k) {
        const float x = -.245f + .07f * (float)i, z = -.245f + .07f * (float)k;
        if ((i + k) & 1) p.floor(S::Plaster, x - .035f, x + .035f, z - .035f, z + .035f, .772f, ink::walnut);
        if (g.chance(k < 3 || k > 4 ? .36f : .12f)) p.turnedOn(S::Plaster, x, .772f, z, { { .022f, 0 }, { .010f, .03f },
            { 0, .055f + .03f * g.f() } }, k < 4 ? ink::white : ink::black * 1.5f, 4);
    }
    for (float s : { -1.0f, 1.0f }) { p.turnedOn(S::Stone, 0, 0, s * .82f, { { .22f, 0 }, { .16f, .10f }, { .16f, .36f }, { .23f, .40f },
        { .23f, .46f }, { 0, .46f } }, kPaving * .9f, 8); }
    p.solid(-.45f, .45f, 0, .76f, -.45f, .45f, Surface::Stone);
    if (seat) spot(p, out, NyUse::Seat, 0, -.82f, 0, 1, "A chess table: white to move, for a week now");
}

// Coffee out of a copper-roofed box with eight sides, if one counts the shutters.
void kiosk(Pen p, NyDetail& out, Dice& g) {
    const Vec3 paint(.05f, .20f, .17f);
    p.slab(S::Stone, -1.9f, 1.9f, 0, .10f, -1.6f, 1.6f, kPaving, Whole);
    for (int k = 0; k < 4; ++k) {
        Pen q = p.in(0, 0, 0, k);
        const float hx = k & 1 ? 1.3f : 1.6f, z = k & 1 ? 1.6f : 1.3f;
        q.slab(S::Wood, -hx, hx, .10f, 1.05f, z - .08f, z, paint, OnWall);
        for (int i = 0; i < 4; ++i) q.slab(S::Wood, lerpf(-hx, hx, (float)i / 4) + .08f, lerpf(-hx, hx, (float)(i + 1) / 4) - .08f, .22f, .92f, z,
            z + .02f, paint * 1.5f, OnWall);
        for (float e : { -1.0f, 1.0f }) q.slab(S::Wood, e * (hx - .07f) - .07f, e * (hx - .07f) + .07f, 1.05f, 2.55f, z - .12f, z + .01f, paint,
            Standing);
        q.slab(S::Wood, -hx, hx, 2.45f, 2.80f, z - .10f, z + .03f, paint * .8f, Whole);
        line(q, q.of(S::Plaster), k & 1 ? "COFFEE" : "THE LAST STOP COFFEE", 0, 2.625f, z + .038f, .19f, 2 * hx - .3f, Vec3(.66f, .50f, .20f));
        if (k == 0) {
            q.slab(S::Wood, -1.5f, 1.5f, 1.05f, 1.11f, 1.0f, 1.62f, ink::oak, Whole);
            q.slab(S::Chrome, -1.2f, -.45f, 1.11f, 1.52f, 1.02f, 1.38f, ink::chrome, Whole);
            for (int i = 0; i < 3; ++i) q.pipe(S::Metal, Vec3(-1.05f + .22f * (float)i, 1.36f, 1.38f), Vec3(-1.05f + .22f * (float)i, 1.26f, 1.44f),
                .02f, ink::black, 5);
            for (int i = 0; i < 5; ++i) nyshop::cup(q, .05f + .13f * (float)i, 1.11f, 1.25f, i & 1 ? ink::white : kLoud[0]);
            q.slab(S::Brushed, .80f, 1.42f, 1.11f, 1.46f, 1.05f, 1.45f, ink::steel, Whole); q.face(q.glow(), .84f, 1.38f, 1.15f, 1.42f, 1.455f,
                ink::warm * .5f);
            for (int i = 0; i < 4; ++i) q.ball(S::Plaster, .92f + .13f * (float)i, 1.19f, 1.47f, .055f, .04f, .02f, Vec3(.56f, .34f, .12f), 2, 5);
            awning(q, -1.6f, 1.6f, 2.44f, 1.1f, .32f, ink::cream, paint * 2, 9, 1.32f);
        } else if (k == 2) { q.face(q.of(S::Wood), -hx + .14f, hx - .14f, 1.05f, 2.45f, z - .05f, paint * 1.3f);
        nyshop::poster(q, g, -.7f, 1.75f, .8f, 1.05f, ink::brass); nyshop::poster(q, g, .6f, 1.75f, .8f, 1.05f, ink::brass); }
        else q.face(q.glow(), -hx + .14f, hx - .14f, 1.05f, 2.45f, z - .06f, ink::warm * .28f);
    }
    p.face(p.glow(), -1.5f, 1.5f, 1.05f, 2.45f, .55f, ink::warm * .30f);
    nyshop::goods(p, g, Stock::Jars, -1.3f, 1.3f, 1.72f, .85f, .22f, .30f);
    p.slab(S::Wood, -1.35f, 1.35f, 1.68f, 1.72f, .56f, .86f, ink::oak, Whole);
    hip(p.of(S::Metal), p.f.at(0, 2.80f, 0), 1.65f, 1.35f, .95f, .45f, Vec3(.20f, .40f, .34f));
    p.turnedOn(S::Metal, 0, 3.62f, 0, { { .16f, 0 }, { .10f, .16f }, { .14f, .24f }, { 0, .55f } }, kGoldPaint, 8);
    p.solid(-1.62f, 1.62f, 0, 2.8f, -1.32f, 1.32f, Surface::Wood);
    spot(p, out, NyUse::Shop, 0, 2.15f, 0, -1, "The Last Stop coffee kiosk", (int)ShopKind::Coffee);
    out.lamps.push_back({ p.f.at(0, 2.35f, 1.9f), ink::warm, 130, 9, 76, 22 });
}

// Twelve metres of roof on three legs shaped like a Y: five buses turn here.
void loop(Pen p, NyDetail& out) {
    for (float x : { -5.0f, 0.0f, 5.0f }) {
        p.slab(S::Ironwork, x - .09f, x + .09f, 0, 2.3f, -.14f, .14f, ink::iron * 1.4f, Standing);
        for (float s : { -1.0f, 1.0f }) p.pipe(S::Ironwork, Vec3(x, 2.1f, 0), Vec3(x, 2.85f, s * 1.3f), .06f, ink::iron * 1.4f, 5);
        p.solid(x - .11f, x + .11f, 0, 2.3f, -.16f, .16f, Surface::Metal);
    }
    for (float s : { -1.0f, 1.0f }) p.sheet(p.of(S::Metal), Vec3(0, 1, -s * .2f), Vec3(-6.2f, 2.84f, 0), Vec3(6.2f, 2.84f, 0),
        Vec3(6.2f, 3.10f, s * 1.6f), Vec3(-6.2f, 3.10f, s * 1.6f), Vec3(.28f, .34f, .36f), true);
    for (int k : { 0, 2 }) {
        Pen q = p.in(0, 0, 0, k);
        q.slab(S::Metal, -6.2f, 6.2f, 3.0f, 3.24f, 1.56f, 1.62f, ink::blue, Whole);
        line(q, q.of(S::Moulded), "BRIDGE PLAZA  -  M41  Q9  B100  N7  K22", 0, 3.12f, 1.628f, .15f, 11.0f, ink::white);
        q.slab(q.glow(), -5.8f, 5.8f, 2.90f, 2.94f, .62f, .68f, ink::cool, Whole);
        q.slab(S::Wood, -4.6f, -.4f, .43f, .48f, .20f, .62f, ink::oak, Whole);
        q.slab(S::Wood, .4f, 4.6f, .43f, .48f, .20f, .62f, ink::oak, Whole);
        for (float x : { -4.3f, -.7f, .7f, 4.3f }) q.slab(S::Ironwork, x - .025f, x + .025f, 0, .43f, .24f, .58f, ink::iron, Standing);
        for (int i = 0; i < 3; ++i) { const float x = -5.0f + 5.0f * (float)i; q.slab(S::Metal, x - .22f, x + .22f, 1.35f, 2.0f, .145f, .17f,
            i == 1 ? kLoud[3] : ink::cream, OnWall); q.disc(q.of(S::Plaster), Vec3(x, 1.72f, .176f), Vec3(0, 0, 1), .14f, kLoud[(i * 4) % 12], 10); }
    }
    for (float x : { -4.6f, .4f }) p.solid(x, x + 4.2f, 0, .48f, -.62f, .62f, Surface::Wood);
    for (float x : { -2.5f, 2.5f }) spot(p, out, NyUse::Seat, x, .80f, 0, 1, "Bridge Plaza, five buses");
    out.lamps.push_back({ p.f.at(0, 2.8f, .9f), ink::cool, 150, 10, 78, 24 });
}

// A post, a clamp, a bicycle: the city's, all of one colour.
void dock(Pen& p, Dice& g, int n) {
    p.slab(S::Brushed, -.6f * (float)n - .3f, .6f * (float)n + .3f, 0, .05f, -.25f, .25f, ink::steel * .8f, OnWall);
    for (int i = 0; i < n; ++i) {
        const float x = 1.2f * ((float)i + .5f) - .6f * (float)n;
        p.slab(S::Brushed, x - .09f, x + .09f, .05f, .78f, -.16f, .16f, ink::steel, Standing);
        p.slab(p.glow(), x - .03f, x + .03f, .62f, .68f, .16f, .165f, g.chance(.7f) ? ink::neonGreen : ink::neonRed, nyshop::Front);
        if (g.chance(.65f)) nyshop::bicycle(p.turned(x, 0, .98f, HALF_PI), Vec3(.05f, .30f, .42f));
    }
    p.slab(S::Metal, .6f * (float)n + .5f, .6f * (float)n + 1.1f, 0, 1.95f, -.12f, .12f, ink::blue * 1.4f, Standing);
    p.face(p.glow(), .6f * (float)n + .56f, .6f * (float)n + 1.04f, 1.15f, 1.75f, .125f, Vec3(.20f, .42f, .60f));
    p.solid(-.6f * (float)n, .6f * (float)n, 0, .9f, -.2f, 1.3f, Surface::Metal);
    p.solid(.6f * (float)n + .5f, .6f * (float)n + 1.1f, 0, 1.95f, -.12f, .12f, Surface::Metal);
}
} // namespace

void stage(Sheets& far_, Sheets& near_, NyDetail& out) {
    {
        Pen p = penAt(far_.at(kStage), out, kStage, Vec3(0, 0, -1)), q = penAt(near_.at(kStage), out, kStage, Vec3(0, 0, -1));
        p.slab(S::Varnished, -4.8f, 4.8f, 0, .80f, -2.6f, 2.6f, ink::walnut, Standing);
        for (int i = 0; i < 24; ++i) { const float x = -4.6f + .4f * (float)i; nymesh::ball(q.glow(), q.f.at(x, .70f, 2.65f), Vec3(.05f, .05f, .05f),
            i % 3 ? ink::warm : kLampRed, 2, 4); }
        for (int i = 0; i < 11; ++i) { const float x = -4.8f + .8727f * (float)i; q.face(q.of(S::Plaster), x, x + .8727f, .05f, .60f, 2.612f,
            i & 1 ? ink::cream : kLoud[0]); }
        // Trusses, a painted sun behind, a curtain drawn to the sides.
        for (float x : { -4.6f, 4.6f }) for (float z : { -2.4f, 2.4f }) { p.slab(S::Metal, x - .10f, x + .10f, .80f, 5.0f, z - .10f, z + .10f,
            ink::steel, Standing); }
        for (float z : { -2.4f, 2.4f }) p.slab(S::Brushed, -4.7f, 4.7f, 5.0f, 5.25f, z - .12f, z + .12f, ink::steel, Whole);
        p.sheet(p.of(S::Plaster), Vec3(0, 1, 0), Vec3(-5.0f, 5.5f, -2.8f), Vec3(5.0f, 5.5f, -2.8f), Vec3(5.0f, 5.30f, 2.9f),
            Vec3(-5.0f, 5.30f, 2.9f), Vec3(.42f, .05f, .05f), true);
        p.face(p.of(S::Plaster), -4.6f, 4.6f, .80f, 5.0f, -2.38f, Vec3(.05f, .10f, .24f)); p.face(p.of(S::Plaster), -4.6f, 4.6f, .80f, 5.0f, -2.42f,
            Vec3(.10f, .10f, .11f), -1.0f);
        for (int i = 0; i < 9; ++i) { const float a = PI * ((float)i + .5f) / 9.0f, c = std::cos(a), s = std::sin(a), t = .09f;
            nymesh::tri(p.of(S::Plaster), p.f.z, p.f.at(1.35f * std::cos(a - t), 1.6f + 1.35f * std::sin(a - t), -2.35f),
            p.f.at(1.35f * std::cos(a + t), 1.6f + 1.35f * std::sin(a + t), -2.35f), p.f.at(3.1f * c, 1.6f + 3.0f * s, -2.35f), kLoud[1]); }
        p.disc(p.of(S::Moulded), Vec3(0, 1.75f, -2.34f), Vec3(0, 0, 1), 1.2f, kLoud[0], 18);
        for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 5; ++i) { const float x = s * (4.45f - .24f * (float)i);
            p.pipe(S::Plaster, Vec3(x, .82f, 2.2f), Vec3(x, 5.0f, 2.2f), .11f, Vec3(.46f, .04f, .05f) * (i & 1 ? 1.0f : .75f), 5); }
        p.slab(S::SignBoard, -3.2f, 3.2f, 5.35f, 6.15f, 2.55f, 2.68f, ink::black * 1.5f, Whole);
        neon(p, "TONIGHT", 0, 5.78f, 2.69f, .50f, 5.6f, kNeon[3]);
        for (int i = 0; i < 6; ++i) { const float x = -3.5f + 1.4f * (float)i; q.turnedOn(S::Metal, x, 4.62f, 2.2f, { { .13f, 0 }, { .09f, .24f },
            { 0, .24f } }, ink::black * 1.5f, 7); q.disc(q.glow(), Vec3(x, 4.615f, 2.2f), Vec3(0, -1, 0), .12f, kNeon[i % 5], 7); }
        // Loudspeakers, a drum, two microphones, a keyboard on its trestle.
        for (float s : { -1.0f, 1.0f }) for (int k = 0; k < 2; ++k) { const float y = .80f + .95f * (float)k;
            q.slab(S::SignBoard, s * 3.6f - .36f, s * 3.6f + .36f, y, y + .92f, 1.2f, 1.8f, ink::black * 1.6f, Standing);
            q.disc(q.of(S::Plaster), Vec3(s * 3.6f, y + .36f, 1.81f), Vec3(0, 0, 1), .26f, ink::steel * .6f, 12);
            q.disc(q.of(S::Plaster), Vec3(s * 3.6f, y + .76f, 1.81f), Vec3(0, 0, 1), .09f, ink::steel, 8); }
        q.pipe(q.of(S::Moulded), Vec3(.9f, 1.18f, -1.6f), Vec3(.9f, 1.18f, -1.0f), .36f, .36f, kLoud[0], 14);
        q.disc(q.of(S::Moulded), Vec3(.9f, 1.18f, -.995f), Vec3(0, 0, 1), .35f, ink::cream, 14);
        for (float x : { .35f, 1.5f }) { q.turnedOn(S::Moulded, x, 1.35f, -1.4f, { { .20f, 0 }, { .20f, .26f }, { 0, .26f } }, kLoud[0], 10);
            q.pipe(S::Chrome, Vec3(x, .8f, -1.4f), Vec3(x, 1.35f, -1.4f), .02f, ink::chrome, 4); q.pipe(S::Chrome, Vec3(x * 1.35f - .3f, .8f, -1.7f),
            Vec3(x * 1.35f - .3f, 1.95f, -1.7f), .012f, ink::chrome, 4); q.turnedOn(S::Chrome, x * 1.35f - .3f, 1.93f, -1.7f,
            { { .24f, 0 }, { 0, .05f } }, ink::brass, 10); }
        for (float x : { -1.4f, 0.0f }) { q.pipe(S::Enamel, Vec3(x, .82f, 1.0f), Vec3(x, 2.3f, 1.0f), .012f, ink::black, 4);
            q.ball(S::Brushed, x, 2.34f, 1.03f, .04f, .06f, .05f, ink::steel, 3, 6); q.turnedOn(S::Brushed, x, .80f, 1.0f, { { .15f, 0 }, { .14f, .03f },
            { 0, .03f } }, ink::black * 1.5f, 8); }
        q.slab(S::Plaster, -2.6f, -1.5f, 1.68f, 1.78f, -.9f, -.55f, ink::black * 1.4f, Whole); q.floor(S::Plaster, -2.55f, -1.55f, -.72f, -.57f,
            1.786f, ink::white);
        for (float x : { -2.4f, -1.7f }) q.pipe(S::Brushed, Vec3(x, .8f, -.7f), Vec3(x, 1.68f, -.7f), .02f, ink::steel, 4);
        p.solid(-4.8f, 4.8f, 0, .80f, -2.6f, 2.6f, Surface::Wood);
        p.solid(-4.6f, 4.6f, .80f, 5.0f, -2.5f, -2.36f, Surface::Wood);
        stairs(out, p.of(S::Wood), p.f.at(5.95f, 0, 0), p.f.dir(-1, 0, 0), 1.6f, .80f, 1.15f, 5, ink::oak, 0, Surface::Wood);
        for (int r = 0; r < 3; ++r) for (int i = 0; i < 3; ++i) {
            const float x = -3.3f + 3.3f * (float)i, z = 6.5f + 1.7f * (float)r;
            q.slab(S::Wood, x - 1.25f, x + 1.25f, .41f, .46f, z - .19f, z + .19f, kLoud[(i + r) % 6], Whole);
            for (float e : { -1.0f, 1.0f }) q.slab(S::Ironwork, x + e - .03f, x + e + .03f, 0, .41f, z - .16f, z + .16f, ink::iron, Standing);
            q.solid(x - 1.25f, x + 1.25f, 0, .46f, z - .19f, z + .19f, Surface::Wood);
            if ((i + r) % 3 == 1) spot(q, out, NyUse::Seat, x, z - .21f, 0, -1, "A bench before the stage");
        }
        out.lamps.push_back({ p.f.at(0, 4.6f, 1.0f), Vec3(1.0f, .50f, .55f), 420, 13, 78, 24 });
    }
    {   // The stand of the wheel of lights, its fence, and the man who takes the money's box.
        const Vec3 at(kLightWheel.x, 0, kLightWheel.z);
        Pen p = penAt(far_.at(at), out, at, Vec3(0, 0, -1)), q = penAt(near_.at(at), out, at, Vec3(0, 0, -1));
        for (float z : { -.95f, .95f }) for (float s : { -1.0f, 1.0f }) { p.pipe(p.of(S::Metal), Vec3(s * 2.5f, 0, z * 1.25f), Vec3(0, kLightWheel.y,
            z), .13f, .09f, kLoud[5], 6); q.slab(S::Stone, s * 2.5f - .3f, s * 2.5f + .3f, 0, .22f, z * 1.25f - .3f, z * 1.25f + .3f, ink::stone,
            Standing); }
        p.pipe(S::Brushed, Vec3(0, kLightWheel.y, -1.1f), Vec3(0, kLightWheel.y, 1.1f), .12f, ink::steel, 8);
        for (int i = 0; i < 9; ++i) for (float s : { -1.0f, 1.0f }) nymesh::ball(p.glow(), p.f.at(s * (2.25f - .25f * (float)i),
            .56f + .56f * (float)i, 1.30f), Vec3(.055f, .055f, .055f), i & 1 ? kNeon[4] : kNeon[3], 2, 4);
        for (float s : { -1.0f, 1.0f }) { rail(out, q.of(S::Metal), p.f.at(-5.6f, 0, s * 2.3f), p.f.at(5.6f, 0, s * 2.3f), kLoud[1], 1.4f, 3);
            rail(out, q.of(S::Metal), p.f.at(s * 5.6f, 0, -2.3f), p.f.at(s * 5.6f, 0, 2.3f), kLoud[1], 1.5f, 3); }
        Pen b = q.in(7.2f, 0, 2.4f);
        b.slab(S::Wood, -.7f, .7f, 0, 2.3f, -.7f, .7f, kLoud[0], Whole); b.face(b.glow(), -.5f, .5f, 1.1f, 1.85f, .712f, ink::warm * .4f);
        b.slab(S::Wood, -.6f, .6f, 1.0f, 1.06f, .70f, .90f, ink::oak, Whole);
        hip(b.of(S::Metal), b.f.at(0, 2.3f, 0), .75f, .75f, .8f, .25f, kLoud[1]); line(b, b.glow(), "TICKETS", 0, .72f, .716f, .20f, 1.2f, kNeon[4]);
        b.solid(-.7f, .7f, 0, 2.3f, -.7f, .7f, Surface::Wood);
        out.lamps.push_back({ p.f.at(0, 3.6f, 2.2f), Vec3(1.0f, .52f, .60f), 260, 12, 78, 24 });
    }
}

void green(const Here& h, NyDetail& out) {
    Sheets far_(60.0f, 200.0f), fine(24.0f, 58.0f);
    auto pen = [&](Sheets& s, float x, float z, const Vec3& look) { const Vec3 at(x, 0, z); return penAt(s.at(at), out, at, look); };
    const Vec3 north(0, 0, 1), south(0, 0, -1);
    const float mx = 2234.0f, mz = 1204.0f;            // the group on the south lawn, and the walks that lead to it
    {
        SimpleMeshData& m = far_.at(Vec3(mx, 0, mz)).of(S::Stone);
        round(m, Vec3(mx, .034f, mz), 9.0f, kPaving, 28);
        for (float sx : { -1.0f, 1.0f }) {              // two walks across, from the corners of the lawn
            const Vec3 a(mx + sx * 6.5f, .026f, mz - 4.0f), b(mx + sx * 66.0f, .026f, 1186.0f), w(0, 0, 1.6f);
            facing(m, kUp, a - w, b - w * .9f + Vec3(0, 0, 1.44f), b + w + Vec3(0, 0, 1.44f), a + w, kPaving * .95f);
            mat(m, mx + std::min(sx * 6.0f, sx * 66.0f), mz + 6.0f, mx + std::max(sx * 6.0f, sx * 66.0f), mz + 8.6f, .022f, kPaving * .95f);
        }
        mat(m, mx - 1.6f, 1186.0f, mx + 1.6f, mz - 8.5f, .029f, kPaving);
        mat(m, mx - 1.6f, mz + 8.5f, mx + 1.6f, 1222.0f, .029f, kPaving);
        SimpleMeshData& n = far_.at(Vec3(mx, 0, 1284)).of(S::Stone);
        mat(n, 2168, 1282.0f, 2300, 1285.4f, .022f, kPaving * .95f);
        for (float x : { 2190.0f, 2234.0f, 2278.0f }) mat(n, x - 1.5f, 1258, x + 1.5f, 1309, .027f, kPaving);
        round(n, Vec3(mx, .034f, 1283.7f), 7.5f, kPaving, 24);
    }
    {   // THE CROSSING: a family with everything they own, looking at the other side.
        Pen p = pen(far_, mx, mz, south), q = pen(fine, mx, mz, south);
        p.slab(S::Stone, -2.7f, 2.7f, 0, .32f, -2.3f, 2.3f, ink::stone * 1.1f, Standing);
        p.slab(S::Stone, -2.1f, 2.1f, .32f, .62f, -1.7f, 1.7f, ink::stone, Standing);
        p.slab(S::Stone, -1.75f, 1.75f, .62f, 1.85f, -1.35f, 1.35f, ink::stone * .9f, Standing);
        p.slab(S::Stone, -1.9f, 1.9f, 1.85f, 2.02f, -1.5f, 1.5f, ink::stone * 1.1f, Whole);
        for (int k : { 0, 2 }) { Pen t = q.in(0, 0, 0, k); line(t, t.of(S::Bronze), "THE CROSSING", 0, 1.40f, 1.362f, .27f, 3.0f, ink::brass); line(t, t.of(S::Bronze), k ? "PAID FOR IN NICKELS" : "WE CAME FOR A YEAR", 0, 1.02f, 1.362f, .15f, 3.0f, ink::brass); }
        figure(p.in(-.70f, 2.02f, .0f), 3.3f, false, Vec3(.55f, .55f, .60f));
        figure(p.in(.45f, 2.02f, -.15f), 3.0f, true, Vec3(.35f, -.55f, .35f));
        figure(p.in(1.25f, 2.02f, .40f), 1.9f, false, Vec3(-.25f, .75f, .35f));
        valise(p, -1.35f, 2.02f, .55f, .72f); valise(p, .25f, 2.02f, .85f, .62f); valise(p, .25f, 2.44f, .85f, .46f);
        p.solid(-2.7f, 2.7f, 0, .32f, -2.3f, 2.3f); p.solid(-2.1f, 2.1f, 0, 2.02f, -1.7f, 1.7f); p.solid(-1.1f, 1.4f, 2.02f, 5.2f, -.5f, .9f,
            Surface::Metal);
        spot(p, out, NyUse::Look, 0, 3.3f, 0, -1, "The Crossing. Bronze, 1931. Paid for in nickels by eleven parishes.");
        for (float s : { -1.0f, 1.0f }) { const float lx = mx + s * 3.6f; Pen l = pen(fine, lx, mz - 3.2f, north);
            l.turnedOn(S::Enamel, 0, .03f, 0, { { .14f, 0 }, { .10f, .20f }, { 0, .20f } }, ink::black * 1.5f, 7);
            out.lamps.push_back({ Vec3(lx, .5f, mz - 3.2f), ink::warm, 90, 7, 70, 24 }); }
    }
    static const Vec3 bloom[4] = { { .62f, .07f, .06f }, { .70f, .50f, .05f }, { .42f, .14f, .46f }, { .70f, .34f, .42f } };
    for (int i = 0; i < 4; ++i) {                      // four beds round the group, four benches between them
        const float sx = i & 1 ? 1.0f : -1.0f, sz = i & 2 ? 1.0f : -1.0f;
        const float bx = mx + sx * 6.2f, bz = mz + sz * 4.9f;
        bed(fine, out, bx - 1.9f, bx + 1.9f, bz - .8f, bz + .8f, bloom[i], bloom[(i + 1) % 4]);
        const Vec3 at(mx + sx * 7.7f, .03f, mz + sz * 1.7f);
        bench(out, fine.at(at), at, sx > 0 ? -HALF_PI : HALF_PI, ink::oak, ink::iron);
        { Pen p = pen(fine, at.x, at.z, Vec3(-sx, 0, 0)); if (i < 2) spot(p, out, NyUse::Seat, 0, .36f, 0, 1, "A bench round The Crossing"); }
        const float ex = i & 1 ? 2282.0f : 2186.0f, ez = i & 2 ? 1263.0f : 1303.0f;
        bed(fine, out, ex - 6.0f, ex - 2.4f, ez - 1.1f, ez + 1.1f, bloom[(i + 2) % 4], bloom[i]);
    }
    { Pen p = pen(fine, mx, 1283.7f, south); Dice g(seedAt(mx, 1283, 61)); kiosk(p, out, g); }
    for (int i = 0; i < 5; ++i) {                      // tables before the kiosk
        const float a = -1.15f + .575f * (float)i, x = mx + 5.6f * std::sin(a), z = 1283.7f - 5.6f * std::cos(a);
        if (i == 2) continue;                          // the way to the hatch
        Pen p = pen(fine, x, z, north);
        nyshop::table(p, .38f, .38f, .74f, ink::steel, true);
        for (int k = 0; k < 2; ++k) { const float t = 1.3f * a + PI * (float)k + .5f;
            nyshop::chair(p.turned(.72f * std::sin(t), 0, .72f * std::cos(t), t + PI), Vec3(.05f, .20f, .17f), true); }
        if (i & 1) parasol(p, 0, 0, 1.25f, 2.4f, Vec3(.05f, .24f, .20f), ink::cream);
    }
    for (int i = 0; i < 6; ++i) { Pen p = pen(fine, 2178.0f + 3.2f * (float)(i % 3), 1289.6f + 3.6f * (float)(i / 3), north);
        Dice g(seedAt(p.f.o.x, p.f.o.z, 62)); chess(p, out, g, i % 2 == 0); }
    { Pen p = pen(fine, 2262, 1311.2f, south); Dice g(seedAt(2262, 1311, 63)); dock(p, g, 10); }
    loop(pen(fine, 2266, 1181.4f, south), out);
    // Benches along the walks, lamps between them, a bin where the bench is.
    for (int i = 0; i < 6; ++i) {
        const float x = 2174.0f + 21.5f * (float)i + (i > 2 ? 12.0f : 0.0f);
        const Vec3 a(x, 0, mz + 5.2f), b(x, 0, 1281.2f), l(x + 6.0f, 0, mz + 5.2f), k(x + 6.0f, 0, 1286.2f);
        if (std::fabs(x - mx) > 10.5f) { bench(out, fine.at(a), a, 0, ink::oak, ink::iron); bench(out, fine.at(b), b, 0, ink::oak, ink::iron); }
        if (std::fabs(l.x - mx) > 10.5f && std::fabs(l.x - 2190) > 2.0f && std::fabs(l.x - 2278) > 2.0f) { lampPost(out, fine.at(l), l, 4.4f,
            ink::iron); lampPost(out, fine.at(k), k, 4.4f, ink::iron); }
        if (i % 2 == 0) { Pen p = pen(fine, x - 1.6f, mz + 5.1f, north); bin(p, 0, 0, ink::iron * 2); }
    }
    // Trees on the grass only, clear of the walks, the beds and the road above.
    uint32_t rng = seedAt(mx, 1240, 64);
    for (int i = 0; i < 26; ++i) {
        const bool up = i & 1;
        const float x = 2172.0f + 5.0f * (float)i + pick(rng, -1.0f, 1.0f), z = up ? (i % 4 == 1 ? 1296.5f : 1272.5f) + pick(rng, -2,
            2) : (i % 4 ? 1190.5f : 1198.0f) + pick(rng, -1, 1);
        const float walkZ = 1200.0f - 14.0f * std::min(1.0f, std::fabs(x - mx) / 66.0f);
        if (std::fabs(x - mx) < 12.0f || (up && (std::fabs(x - 2190) < 3 || std::fabs(x - 2278) < 3 || (x < 2190 && z > 1286))) || (!up && std::fabs(z - walkZ) < 2.6f)) continue;
        out.trees.push_back({ Vec3(x, 0, z), pick(rng, 8.5f, 12.5f), pick(rng, 2.7f, 3.8f), dice(rng, 1000) });
    }
    (void)h;
    far_.into(out);
    fine.into(out);
}
} } } // namespace pm::queenspart::lanterns
