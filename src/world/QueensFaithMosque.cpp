// QueensFaithMosque.cpp - a mosque on the avenue: a tall tiled portal, a court with a
// fountain between covered walks, a prayer hall under a green dome, a minaret at the
// corner, a garden in four parts and the community's own hall behind it.
//
// Bands of stars and knots where there would be writing: ornament that claims to say nothing.
#include "QueensRepairKit.h"

namespace pm { namespace queenspart {
using namespace works;
namespace {
const Vec3 kGold(.66f, .46f, .10f), kTurquoise(.07f, .42f, .44f), kCobalt(.04f, .12f, .40f), kIvory(.68f, .65f, .57f),
    kSandstone(.60f, .52f, .40f), kDome(.10f, .36f, .27f), kCarpet(.36f, .045f, .05f),
           kMarble(.66f, .65f, .62f);
const Coat kWallOut{ K::Stone, kSandstone }, kWallIn{ K::Plaster, kIvory };
const float kHalf = 13.0f, kCourt0 = 4.6f, kHall0 = 17.0f, kHall1 = 44.0f, kUpHall = .45f, kHigh = 8.6f, kDomeR = 7.2f, kDomeZ = -30.5f,
    kSpring = 12.0f;

Hand axis(Sheets& s) {
    const Lot l = site(Site::Mosque);
    return Hand(s, Frame::facing(Vec3(l.at.x0, 0, .5f * (l.at.z0 + l.at.z1) + 8.0f), l.out));
}
// Glazed tiles: a ground, and on every tile a star of eight points made of two squares.
void tiled(Pen& p, float x0, float x1, float y0, float y1, float z, float size, const Vec3& ground, const Vec3& a, const Vec3& b,
    float side = 1.0f) {
    SimpleMeshData& m = p.of(K::Plaster);
    p.face(m, x0, x1, y0, y1, z, ground, side);
    const int nx = std::max(1, (int)std::lround((x1 - x0) / size)), ny = std::max(1, (int)std::lround((y1 - y0) / size));
    const float sx = (x1 - x0) / (float)nx, sy = (y1 - y0) / (float)ny, r = .40f * std::min(sx, sy);
    for (int i = 0; i < nx; ++i) for (int k = 0; k < ny; ++k) {
        const float x = x0 + sx * ((float)i + .5f), y = y0 + sy * ((float)k + .5f), q = .72f * r;
        const Vec3& c = (i + k) & 1 ? a : b;
        p.face(m, x - q, x + q, y - q, y + q, z + side * .006f, c, side);
        p.sheet(m, Vec3(0, 0, side), Vec3(x - r, y, z + side * .010f), Vec3(x, y - r, z + side * .010f), Vec3(x + r, y, z + side * .010f),
            Vec3(x, y + r, z + side * .010f), c * 1.15f);
        p.face(m, x - .3f * r, x + .3f * r, y - .3f * r, y + .3f * r, z + side * .014f, ground, side);
    }
}
void crescent(Pen& p, float x, float y, float z, float r) {
    p.turnedOn(K::Metal, x, y, z, { { .30f * r, 0 }, { .12f * r, .5f * r }, { .42f * r, .95f * r }, { .12f * r, 1.4f * r }, { .28f * r, 1.7f * r },
            { .06f * r, 2.0f * r }, { .06f * r, 2.6f * r } }, kGold, 8);
    // Open at the top, thin at the horns, turned to be seen from the avenue.
    const Vec3 c(x, y + 3.5f * r, z);
    for (int i = 0; i < 12; ++i) {
        auto at = [&](int k) { const float a = -PI * .5f + PI * 1.62f * ((float)k / 12.0f - .5f);
            return c + Vec3(r * std::cos(a), r * std::sin(a), 0); };
        auto thick = [&](int k) { return .02f * r + .15f * r * std::sin(PI * (float)k / 12.0f); };
        p.pipe(p.of(K::GoldLeaf), at(i), at(i + 1), thick(i), thick(i + 1), kGold, 5);
    }
}
// Steps of little arches that carry a balcony or a cornice.
void merlons(Pen& p, float x0, float x1, float y, float z, float size, const Vec3& col) {
    const int n = std::max(2, (int)std::lround((x1 - x0) / size));
    const float w = (x1 - x0) / (float)n;
    for (int i = 0; i < n; ++i) {
        const float x = x0 + w * ((float)i + .5f), a = .36f * w;
        p.slab(K::Stone, x - a, x + a, y, y + .5f * size, z - .14f, z + .14f, col);
        for (float s : { 1.0f, -1.0f }) nymesh::tri(p.of(K::Stone), p.f.z * s, p.at(Vec3(x - a, y + .5f * size, z + s * .14f)),
            p.at(Vec3(x + a, y + .5f * size, z + s * .14f)), p.at(Vec3(x, y + 1.05f * size, z + s * .14f)), col);
        for (float s : { 1.0f, -1.0f }) p.sheet(p.of(K::Stone), Vec3(s, .8f, 0), Vec3(x + s * a, y + .5f * size, z - .14f),
            Vec3(x + s * a, y + .5f * size, z + .14f), Vec3(x, y + 1.05f * size, z + .14f), Vec3(x, y + 1.05f * size, z - .14f), col * .92f);
    }
}
void column(Pen& p, float x, float z, float y0, float y1, float r) {
    const float h = y1 - y0;
    p.turnedOn(K::Stone, x, y0, z, { { 1.5f * r, 0 }, { 1.5f * r, .12f }, { r, .26f }, { .92f * r, h - .55f }, { 1.1f * r, h - .5f }, { 1.7f * r,
                h - .10f }, { 1.7f * r, h } }, kMarble, 10);
    p.solid(x - r, x + r, y0, y1, z - r, z + r);
}

void portal(Hand& h) {
    // Three frames one inside the other; within the last the wall leans back into a tall arch of tiles.
    Hand t = h.in(0, 0, 0);
    const float w = 4.4f, high = 11.2f, z0 = -5.0f, z1 = -1.6f;
    wallAt(t.bulk, -w, w, 0, high, z0, z1, { { -2.7f, 2.7f, .02f, 9.2f, 3.4f, 3 } }, kWallOut, kWallOut);
    for (float s : { -1.0f, 1.0f }) {
        tiled(t.trim, s > 0 ? 2.95f : -4.2f, s > 0 ? 4.2f : -2.95f, .9f, 9.6f, z1 + .02f, .625f, kCobalt, kTurquoise, kIvory);
        t.trim.slab(K::Stone, s * w - .12f, s * w + .12f, 0, high + .9f, z1 - .1f, z1 + .12f, kIvory);
        t.trim.turnedOn(K::Metal, s * w, high + .9f, z1, { { .26f, 0 }, { .32f, .3f }, { .12f, .6f }, { 0, .95f } }, kDome, 8); }
    tiled(t.trim, -4.2f, 4.2f, 9.8f, 10.9f, z1 + .02f, .55f, kTurquoise, kIvory, kGold);
    merlons(t.trim, -w, w, high, z1 - .2f, .8f, kIvory);
    t.trim.floor(K::Stone, -w, w, z0, z1, high + .01f, kPitch);
    // The recess: tiles, a honeycomb under the arch, a lit lantern, the door.
    const float b = z0 + .02f;
    wallAt(t.bulk, -2.7f, 2.7f, 0, 9.2f, z0 - .4f, z0, { { -1.3f, 1.3f, .02f, 3.6f, 1.1f, 3 } }, { K::Plaster, kCobalt }, kWallIn);
    for (float s : { -1.0f, 1.0f }) {
        tiled(t.trim, s > 0 ? 1.45f : -2.68f, s > 0 ? 2.68f : -1.45f, .9f, 6.0f, b, .41f, kIvory, kTurquoise, kCobalt);
        Pen q = beside(t.trim, -s, s * 2.68f);
        tiled(q, s > 0 ? -4.9f : 1.7f, s > 0 ? -1.7f : 4.9f, .9f, 5.6f, .01f, .64f, kTurquoise, kIvory, kCobalt); }
    tiled(t.trim, -1.4f, 1.4f, 3.75f, 6.0f, b, .56f, kTurquoise, kIvory, kGold);
    for (int r = 0; r < 4; ++r) for (int i = 0; i <= 6 - r; ++i) {
        const float x = (-3.0f + (float)i + .5f * (float)r) * .80f, y = 6.25f + .66f * (float)r;
        if (std::fabs(x) > 2.7f * std::sqrt(std::max(0.0f, 1 - sq((y - 5.8f) / 3.4f))) - .25f) continue;
        t.trim.turnedOn(K::Plaster, x, y, z0 + .28f + .34f * (float)r, { { 0, 0 }, { .36f, .52f }, { .36f, .60f } },
            (i + r) & 1 ? kIvory : Vec3(.30f, .50f, .52f), 6);
    }
    for (float s : { -1.0f, 1.0f }) t.trim.slab(K::Wood, s * 1.26f - .05f, s * 1.26f + .05f, .05f, 2.6f, z0 - 1.75f, z0 - .4f,
        Vec3(.20f, .11f, .055f), fAll);
    letters(t.trim, "MOSQUE OF THE QUIET GARDEN", 0, 9.55f, z1 + .05f, .26f, 5.2f, kIvory, .2f);
    t.kit.pipe(K::GoldLeaf, Vec3(0, 5.2f, -3.4f), Vec3(0, 8.9f, -3.4f), .012f, kGold, 3);
    nymesh::lathe(t.trim.glow(), t.at(0, 4.6f, -3.4f), { { .12f, 0 }, { .24f, .2f }, { .24f, .45f }, { .08f, .62f } }, kWarm, 8);
    h.street(0, 4.4f, -3.4f, kWarm, 170, 13);
    t.solid(-w, w, 9.2f, high, z0, z1);
}

void court(Hand& h) {
    Pen &p = h.bulk, &t = h.trim, &k = h.kit;
    const float high = 5.0f, in = kHalf - 3.0f, z0 = -kCourt0, z1 = -kHall0;
    for (float s : { -1.0f, 1.0f }) {
        const float a = s > 0 ? 2.7f : -kHalf, b = s > 0 ? kHalf : -2.7f;
        wallAt(p, a, b, 0, high, z0 - .4f, z0, { { s > 0 ? 6.2f : -8.0f, s > 0 ? 8.0f : -6.2f, 1.6f, 3.9f, .9f, 3 }, { s > 0 ? 9.8f : -11.6f,
                    s > 0 ? 11.6f : -9.8f, 1.6f, 3.9f, .9f, 3 } }, kWallOut, kWallIn);
        flank(p, s, s * kHalf, kCourt0, kHall0, 0, high, .4f, {}, kWallOut, kWallIn, Surface::Stone, true, fT);
        for (float x : { 7.1f, 10.7f }) for (int i = 0; i < 5; ++i) t.slab(K::Metal, s * x - .72f + .36f * (float)i - .03f,
            s * x - .72f + .36f * (float)i + .03f, 1.6f, 3.85f, z0 - .22f, z0 - .18f, kGold * .6f, fSides);
        merlons(t, a + (s > 0 ? 1.8f : 0), b - (s > 0 ? 0 : 1.8f), high, z0 - .2f, .7f, kIvory);
        // The walk along each side: columns, keel arches, a flat roof with lamps under it.
        const std::vector<Way> arches{ { 5.8f, 8.2f, .15f, 4.2f, 1.4f, 3 }, { 8.7f, 11.1f, .15f, 4.2f, 1.4f, 3 }, {
                11.6f, 14.0f, .15f, 4.2f, 1.4f, 3 }, { 14.5f, 16.7f, .15f, 4.2f, 1.4f, 3 } };
        flank(p, -s, s * (in - .15f), 5.0f, kHall0, 2.7f, high, .3f, [&] { std::vector<Way> w = arches; for (Way& q : w) q.y0 = 2.7f; return w;
            }(), kWallIn, kWallIn, Surface::Stone, false, fT);
        for (float d : { 5.5f, 8.45f, 11.35f, 14.25f, 16.8f }) column(t, s * in, -d, .15f, 2.9f, .19f);
        p.slab(K::Stone, s > 0 ? in - .2f : -kHalf, s > 0 ? kHalf : -in + .2f, high - .02f, high + .2f, z1, z0 - .4f, kPitch * 2, fT | fU);
        h.solid(s > 0 ? in : -kHalf, s > 0 ? kHalf : -in, high, high + .2f, z1, z0);
        for (float d : { 7.0f, 12.8f }) { k.pipe(K::GoldLeaf, Vec3(s * 11.4f, 3.7f, -d), Vec3(s * 11.4f, high, -d), .01f, kGold, 3);
            nymesh::lathe(k.glow(), h.at(s * 11.4f, 3.3f, -d), { { .08f, 0 }, { .16f, .14f }, { .16f, .3f }, { .05f, .42f } }, kWarm, 7); }
        h.street(s * 11.4f, 3.2f, -10, kWarm, 80, 9);
    }
    h.solid(-kHalf, kHalf, 0, .15f, z1, z0 - .4f);
    chequer(t, K::Marble, -in + .1f, in - .1f, z1, z0 - .4f, .15f, 1.24f, kMarble * .95f, kMarble * .72f);
    for (float s : { -1.0f, 1.0f }) chequer(t, K::Stone, s > 0 ? in - .1f : -kHalf + .4f, s > 0 ? kHalf - .4f : -in + .1f, z1, z0 - .4f, .15f, .7f,
        Vec3(.50f, .38f, .28f), Vec3(.42f, .30f, .22f));
    stepsIn(h, t, -1.3f, 1.3f, z0 + .3f, 0, .15f, .35f, 1, K::Marble, kMarble * .8f);
    // The fountain: a low star of a basin; its water stands still, the sound is in the taps.
    const Vec3 c(0, .15f, -11.2f);
    t.turnedOn(K::Marble, 0, c.y, c.z, { { 1.75f, 0 }, { 1.75f, .45f }, { 1.5f, .45f }, { 1.5f, .28f } }, kMarble, 8);
    t.disc(t.of(K::Metal), c + Vec3(0, .30f, 0), Vec3(0, 1, 0), 1.6f, Vec3(.08f, .22f, .24f), 8);
    t.turnedOn(K::Stone, 0, c.y + .2f, c.z, { { .2f, 0 }, { .12f, .5f }, { .62f, .85f }, { .56f, .85f }, { .1f, .70f }, { .1f, 1.0f }, { .3f,
                1.15f }, { 0, 1.15f } }, kMarble, 10);
    h.solid(-1.45f, 1.45f, .15f, .6f, c.z - 1.45f, c.z + 1.45f);
    // The washing place in the right hand walk: stools of stone, taps, a channel.
    Hand w = h.in(kHalf - .42f, .15f, -10.8f, 3);
    tiled(w.trim, -4.4f, 4.4f, .15f, 2.0f, .02f, .44f, kIvory, kTurquoise, kCobalt);
    w.trim.pipe(K::Chrome, Vec3(-4.4f, .95f, .1f), Vec3(4.4f, .95f, .1f), .03f, ink::chrome, 6);
    w.trim.floor(K::Metal, -4.4f, 4.4f, .05f, .45f, .02f, Vec3(.16f, .20f, .21f));
    for (int i = 0; i < 7; ++i) {
        const float x = -3.9f + 1.3f * (float)i;
        w.kit.pipe(K::Chrome, Vec3(x, .95f, .1f), Vec3(x, .95f, .28f), .018f, ink::chrome, 5);
        w.kit.pipe(K::Chrome, Vec3(x, .95f, .28f), Vec3(x, .86f, .30f), .018f, ink::chrome, 5);
        w.kit.slab(K::Marble, x - .2f, x + .2f, 0, .40f, .68f, 1.05f, kMarble);
        w.bits.pipe(K::Chrome, Vec3(x + .4f, 1.4f, .02f), Vec3(x + .4f, 1.4f, .14f), .012f, ink::chrome, 4);
        if (i % 2) w.kit.slab(K::Moulded, x + .3f, x + .55f, 1.0f, 1.42f, .05f, .10f, i % 4 == 1 ? ink::white : kTurquoise * 1.2f);
    }
    w.solid(-4.4f, 4.4f, 0, .40f, .68f, 1.05f); w.seat(0, 0, 1.4f, 0, -1, "Sit at the washing place");
    // Shoes in the left hand walk, slippers for guests.
    Hand r = h.in(-kHalf + .42f, .15f, -11.0f, 1);
    uint32_t seed = 4411;
    r.kit.slab(K::Wood, -4.0f, 4.0f, 0, 1.55f, 0, .03f, ink::oak * .7f);
    for (int i = 0; i < 5; ++i) {
        r.kit.slab(K::Wood, -4.0f, 4.0f, .08f + .35f * (float)i, .11f + .35f * (float)i, .03f, .38f, ink::oak, fAll & ~fB);
        if (i < 4) for (int j = 0; j < 22; ++j) if (rnd(seed) < .55f) for (float q : { -.05f, .05f }) r.bits.ball(K::Plaster,
            -3.8f + .36f * (float)j + q, .15f + .35f * (float)i, .2f, .04f, .042f, .12f, j % 5 == 0 ? ink::white : j % 3 ? ink::black * 2 :
            ink::walnut, 3, 5);
    }
    for (int i = 0; i <= 4; ++i) r.kit.slab(K::Wood, -4.0f + 1.99f * (float)i, -3.96f + 1.99f * (float)i, 0, 1.51f, .03f, .39f, ink::oak * .8f);
    r.solid(-4.0f, 4.0f, 0, 1.55f, 0, .39f, Surface::Wood); r.look(0, 0, 1.3f, "Shoes. Slippers for guests are on the lowest shelf");
}

void hall(Hand& h) {
    Pen &p = h.bulk, &t = h.trim, &k = h.kit;
    const float z0 = -kHall0, z1 = -kHall1, y = kUpHall, mid = .5f * (z0 + z1);
    wallAt(p, -kHalf, kHalf, 0, kHigh, z0 - .5f, z0, { { -6.4f, -4.4f, y, 4.0f, 1.2f, 3 }, { -1.3f, 1.3f, y, 4.7f, 1.5f, 3 }, { 4.4f, 6.4f, y,
                4.0f, 1.2f, 3 } }, kWallOut, kWallIn);
    wallAt(p, -kHalf, kHalf, 0, kHigh, z1, z1 + .5f, {}, kWallIn, kWallOut);
    // What the court sees: a frame of tiles about each door, a band above them all.
    tiled(t, -kHalf + 3.2f, kHalf - 3.2f, 5.6f, 6.8f, z0 + .02f, .6f, kCobalt, kTurquoise, kIvory);
    for (float x : { -5.4f, 0.0f, 5.4f }) {
        const float w = x == 0 ? 1.3f : 1.0f, top = x == 0 ? 4.7f : 4.0f;
        wallAt(t, x - w - .55f, x + w + .55f, y, top + .5f, z0, z0 + .10f, { { x - w, x + w, y, top, x == 0 ? 1.5f : 1.2f, 3 } }, { K::Stone,
                kIvory }, { K::Stone, kIvory }, Surface::Stone, false);
        for (float s : { -1.0f, 1.0f }) tiled(t, s > 0 ? x + w + .1f : x - w - .45f, s > 0 ? x + w + .45f : x - w - .1f, .9f, top - .1f, z0 + .12f,
            .35f, kTurquoise, kIvory, kCobalt);
    }
    std::vector<Way> tall;
    for (int i = 0; i < 5; ++i) tall.push_back({ 19.2f + 5.0f * (float)i, 21.0f + 5.0f * (float)i, 1.7f, 6.4f, 1.3f, 3 });
    for (float s : { -1.0f, 1.0f }) {
        flank(p, s, s * kHalf, kHall0, kHall1, 0, kHigh, .5f, tall, kWallOut, kWallIn, Surface::Stone, true, 0);
        Pen q = beside(p, s, s * kHalf), f = beside(t, s, s * kHalf);
        for (Way w : tall) {
            if (s < 0) { const float a = w.a; w.a = -w.b; w.b = -a; }
            // Coloured panes behind a lattice, a hood of tiles outside.
            stained(q, w, -.3f, -1, (uint32_t)(w.a * 7 + 900));
            for (int i = 1; i < 5; ++i) f.slab(K::Plaster, w.a + .36f * (float)i - .025f, w.a + .36f * (float)i + .025f, w.y0, w.y1 - .1f, -.20f,
                -.15f, kIvory, fSides);
            for (int i = 1; i < 12; ++i) f.slab(K::Plaster, w.a, w.b, w.y0 + .38f * (float)i - .02f, w.y0 + .38f * (float)i + .02f, -.19f, -.14f,
                kIvory, fAll);
            tiled(f, w.a, w.b, 6.7f, 7.4f, .02f, .36f, kCobalt, kTurquoise, kIvory);
        }
        f.slab(K::Stone, s > 0 ? kHall0 : -kHall1, s > 0 ? kHall1 : -kHall0, kHigh - .6f, kHigh - .35f, 0, .14f, kIvory, fAll & ~fB);
        merlons(f, s > 0 ? kHall0 : -kHall1, s > 0 ? kHall1 : -kHall0, kHigh + .2f, -.25f, .9f, kIvory);
    }
    merlons(t, -kHalf, kHalf, kHigh + .2f, z0 - .25f, .9f, kIvory);
    p.slab(K::Stone, -kHalf, kHalf, kHigh, kHigh + .2f, z1, z0, kPitch * 2, fR | fL | fF | fB); h.solid(-kHalf, kHalf, kHigh, kHigh + .3f, z1, z0);
    // Roof and ceiling both leave a round hole for the dome: strips from the circle out to the walls.
    const int n = 32;
    auto rim = [&](int i, bool out, float yy) {
        const float a = TWO_PI * (float)i / (float)n, sx = std::sin(a), cz = std::cos(a);
        if (!out) return Vec3(kDomeR * sx, yy, kDomeZ + kDomeR * cz);
        const float ux = kHalf / std::max(std::fabs(sx), 1e-4f), uz = (cz > 0 ? z0 - kDomeZ : kDomeZ - z1) / std::max(std::fabs(cz), 1e-4f),
            u = std::min(ux, uz);
        return Vec3(u * sx, yy, kDomeZ + u * cz);
    };
    for (int i = 0; i < n; ++i) for (float s : { 1.0f, -1.0f }) {
        const float yy = s > 0 ? kHigh + .2f : kHigh;
        const Vec3 a = rim(i, true, yy), b = rim(i + 1, true, yy), c = rim(i + 1, false, yy), d = rim(i, false, yy),
            col = s > 0 ? kPitch * 2 : kIvory * .9f;
        // Where the strip turns a corner of the room there is a corner to fill.
        const bool turns = std::fabs(a.x - b.x) > .01f && std::fabs(a.z - b.z) > .01f;
        p.sheet(p.of(K::Plaster), Vec3(0, s, 0), a, b, c, d, col);
        if (turns) nymesh::tri(p.of(K::Plaster), kUp * s, p.at(a), p.at(Vec3(a.x > 0 ? kHalf : -kHalf, yy, a.z > kDomeZ ? z0 : z1)), p.at(b), col);
    }
    // The drum with its windows, the dome green without and starred within.
    p.turnedOn(K::Stone, 0, 0, kDomeZ, { { kDomeR + .45f, kHigh + .2f }, { kDomeR + .45f, kSpring - .3f }, { kDomeR + .75f, kSpring - .1f },
            { kDomeR + .75f, kSpring + .1f } }, kIvory, n);
    std::vector<nymesh::Ring> out, in;
    for (int i = 0; i <= 12; ++i) {
        const float a = HALF_PI * (float)i / 12.0f, r = std::cos(a) * (1 + .10f * std::sin(2 * a)), up = std::sin(a);
        out.push_back({ (kDomeR + .5f) * std::max(0.0f, i == 12 ? 0 : r), kSpring + .1f + 8.2f * up });
        in.insert(in.begin(), { (kDomeR - .02f) * (i == 12 ? 0 : std::cos(a)), kSpring + 7.2f * up });
    }
    in.push_back({ kDomeR - .02f, kHigh });
    p.turnedOn(K::Metal, 0, 0, kDomeZ, out, kDome, 36);
    // Listed from the top down, a profile faces inward.
    p.turnedOn(K::Plaster, 0, 0, kDomeZ, in, Vec3(.36f, .50f, .50f), n);
    crescent(p, 0, kSpring + 8.1f, kDomeZ, .8f);
    h.solid(-5.5f, 5.5f, kSpring, kSpring + 5, kDomeZ - 5.5f, kDomeZ + 5.5f);
    for (int k4 = 0; k4 < 4; ++k4) for (float q : { -1.0f, 1.0f }) h.solid(k4 & 1 ? (q * 7.3f - .3f) : -5.0f, k4 & 1 ? (q * 7.3f + .3f) : 5.0f,
        kHigh, kSpring, k4 & 1 ? kDomeZ - 5 : kDomeZ + q * 7.3f - .3f, k4 & 1 ? kDomeZ + 5 : kDomeZ + q * 7.3f + .3f);
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / 16.0f;
        for (float s : { 1.0f, -1.0f }) {
            const float r = s > 0 ? kDomeR + .47f : kDomeR - .10f;
            const Vec3 o(std::sin(a) * r, 0, kDomeZ + std::cos(a) * r), e(std::cos(a) * .42f, 0, -std::sin(a) * .42f),
                nn(std::sin(a) * s, 0, std::cos(a) * s);
            SimpleMeshData& m = s > 0 ? p.of(K::Metal) : p.glow();
            p.sheet(m, nn, o - e + Vec3(0, 9.4f, 0), o + e + Vec3(0, 9.4f, 0), o + e + Vec3(0, 10.9f, 0), o - e + Vec3(0, 10.9f, 0),
                s > 0 ? kPane : i & 1 ? Vec3(.10f, .42f, .44f) : Vec3(.60f, .46f, .16f));
            nymesh::tri(m, p.f.dir(nn.x, 0, nn.z), p.at(o - e + Vec3(0, 10.9f, 0)), p.at(o + e + Vec3(0, 10.9f, 0)), p.at(o + Vec3(0, 11.5f, 0)),
                s > 0 ? kPane : Vec3(.60f, .46f, .16f));
        }
        for (int j = 1; j < 5; ++j) {                             // gilded stars, smaller toward the crown
            const float b = HALF_PI * ((float)j + .15f) / 5.4f, r = (kDomeR - .12f) * std::cos(b), yy = kSpring + 7.1f * std::sin(b),
                sz = .34f - .055f * (float)j, t2 = a + (j & 1 ? .196f : 0);
            const Vec3 o(std::sin(t2) * r, yy, kDomeZ + std::cos(t2) * r),
                nn = normalize(Vec3(-std::sin(t2) * std::cos(b), -std::sin(b), -std::cos(t2) * std::cos(b))),
                u = normalize(cross(Vec3(0, 1, 0), nn)), v = cross(nn, u);
            for (int q = 0; q < 2; ++q) { const Vec3 A = q ? (u + v) * .7071f : u, B = q ? (v - u) * .7071f : v;
                p.sheet(p.of(K::Metal), nn, o + nn * (.02f + .01f * (float)q) + A * sz, o + nn * (.02f + .01f * (float)q) + B * sz,
                    o + nn * (.02f + .01f * (float)q) - A * sz, o + nn * (.02f + .01f * (float)q) - B * sz, kGold); }
        }
    }
    // The floor: carpet woven in rows, a place for each in the row, all toward the niche.
    h.solid(-kHalf, kHalf, 0, y, z1, z0);
    stepsIn(h, t, -9.7f, 9.7f, z0 + .32f, .15f, .15f, .32f, 1, K::Marble, kMarble * .85f, .15f);
    p.floor(K::Plaster, -kHalf + .5f, kHalf - .5f, z1 + .5f, z0 - .5f, y, kCarpet);
    const int rows = 17;
    for (int r = 0; r < rows; ++r) {
        const float z = z1 + 3.0f + 1.32f * (float)r;
        t.floor(K::Plaster, -kHalf + .6f, kHalf - .6f, z - .05f, z + .05f, y + .012f, kGold * .8f);
        for (int i = 0; i < 29; ++i) {
            const float x = -11.9f + .85f * (float)i, a = .27f;
            if (std::fabs(std::fabs(x) - 8.0f) < .55f && r % 5 == 2) continue;
            const Vec3 c = (i + r) & 1 ? Vec3(.10f, .09f, .20f) : Vec3(.46f, .20f, .10f);
            k.floor(K::Plaster, x - a, x + a, z + .22f, z + .95f, y + .012f, c);
            nymesh::tri(k.of(K::Plaster), kUp, k.at(Vec3(x - a, y + .012f, z + .95f - .73f)), k.at(Vec3(x + a, y + .012f, z + .22f)),
                k.at(Vec3(x, y + .012f, z + .09f)), c);
        }
    }
    // Four piers of marble bear the drum; arches between them only in paint.
    for (float s : { -1.0f, 1.0f }) for (float q : { -1.0f, 1.0f }) {
        const float x = s * 8.0f, z = kDomeZ + q * 8.0f;
        t.slab(K::Marble, x - .62f, x + .62f, y, kHigh - .7f, z - .62f, z + .62f, kMarble, fSides);
        t.slab(K::Stone, x - .85f, x + .85f, kHigh - .7f, kHigh, z - .85f, z + .85f, kIvory, fAll);
        t.slab(K::Marble, x - .74f, x + .74f, y, y + .4f, z - .74f, z + .74f, kMarble * .8f);
        for (int f = 0; f < 4; ++f) { Pen e = t.in(x, y, z, f); tiled(e, -.5f, .5f, .9f, 2.6f, .635f, .5f, kCobalt, kTurquoise, kGold); }
        h.solid(x - .62f, x + .62f, y, kHigh, z - .62f, z + .62f);
        // Books low round the pier, on stands.
        k.slab(K::Wood, x - .8f, x + .8f, y, y + .7f, z + .64f, z + .9f, ink::oak * .8f);
        for (int i = 0; i < 9; ++i) h.bits.slab(K::Plaster, x - .72f + .16f * (float)i, x - .60f + .16f * (float)i, y + .3f, y + .62f, z + .9f,
            z + .92f, i % 3 ? kDome * .8f : kCarpet, fAll & ~fB);
    }
    // The niche, in its frame of tiles, and the pulpit: a straight stair to a small pavilion.
    Hand m = h.in(0, y, z1 + .5f);
    tiled(m.trim, -3.4f, 3.4f, .0f, 6.6f, .02f, .55f, kCobalt, kTurquoise, kIvory);
    for (float s : { -1.0f, 1.0f }) m.trim.slab(K::Marble, s * 3.4f - .14f, s * 3.4f + .14f, 0, 6.8f, 0, .22f, kMarble, fAll & ~fB);
    m.trim.slab(K::Marble, -3.54f, 3.54f, 6.6f, 6.95f, 0, .26f, kMarble, fAll & ~fB);
    wallAt(m.trim, -2.1f, 2.1f, 0, 5.6f, .05f, .55f, { { -1.15f, 1.15f, 0, 4.4f, 1.6f, 3 } }, { K::Stone, kMarble }, { K::Stone, kMarble });
    tiled(m.trim, -1.15f, 1.15f, 0, 4.4f, .06f, .46f, kGold * .8f, kTurquoise, kCobalt);
    for (float s : { -1.0f, 1.0f }) m.trim.turnedOn(K::Stone, s * 1.32f, 0, .66f, { { .17f, 0 }, { .10f, .15f }, { .09f, 2.5f }, { .18f, 2.75f } },
        kGold * .8f, 8);
    m.lamp(0, 4.0f, 1.8f, kWarm, 75, 8); m.look(0, 0, 1.6f, "The niche: this way, whichever door you came in by");
    m.kit.slab(K::GoldLeaf, -.02f, .02f, 3.5f, 4.4f, .5f, .54f, kGold);
    nymesh::lathe(m.kit.glow(), m.at(0, 3.1f, .52f), { { .06f, 0 }, { .13f, .15f }, { .10f, .3f }, { .14f, .4f } }, kWarm, 7);
    Hand s2 = h.in(4.6f, y, z1 + 5.2f);
    stepsIn(s2, s2.trim, -.55f, .55f, 0, 0, .19f, .30f, 9, K::Wood, ink::oak * .8f);
    s2.trim.slab(K::Wood, -.55f, .55f, 0, 1.71f, -4.4f, -2.7f, ink::oak * .8f); s2.solid(-.55f, .55f, 0, 1.71f, -4.4f, -2.7f, Surface::Wood);
    for (float s : { -1.0f, 1.0f }) {
        s2.trim.sheet(s2.trim.of(K::Wood), Vec3(s, 0, 0), Vec3(s * .56f, .1f, 0), Vec3(s * .56f, .9f, 0), Vec3(s * .56f, 2.6f, -2.7f),
            Vec3(s * .56f, 1.6f, -2.7f), ink::walnut, true);
        for (float z : { -2.9f, -4.3f }) s2.trim.pipe(K::Varnished, Vec3(s * .5f, 1.7f, z), Vec3(s * .5f, 4.0f, z), .05f, ink::walnut, 6);
    }
    s2.trim.turnedOn(K::Wood, 0, 4.0f, -3.6f, { { .95f, 0 }, { .9f, .15f }, { .5f, .6f }, { .1f, 1.5f }, { 0, 1.5f } }, kDome * .8f, 8);
    crescent(s2.trim, 0, 5.4f, -3.6f, .16f);
    // Three rings of lamps, one above the other, under the middle of the dome.
    for (int r = 0; r < 3; ++r) {
        const float rr = 2.6f - .75f * (float)r, yy = 5.4f + .55f * (float)r;
        t.turnedOn(K::GoldLeaf, 0, yy, kDomeZ, { { rr, 0 }, { rr + .05f, .05f }, { rr, .10f } }, kGold, 28);
        t.turnedOn(K::GoldLeaf, 0, yy, kDomeZ, { { rr - .02f, .10f }, { rr - .04f, .05f }, { rr - .02f, 0 } }, kGold, 28);
        const int lamps = 20 - 5 * r;
        for (int i = 0; i < lamps; ++i) { const float a = TWO_PI * (float)i / (float)lamps;
            nymesh::lathe(k.glow(), h.at(rr * std::sin(a), yy + .11f, kDomeZ + rr * std::cos(a)), { { .05f, 0 }, { .08f, .10f }, { .05f, .2f } },
                kWarm, 6); }
        for (int i = 0; i < 4; ++i) { const float a = HALF_PI * (float)i + .4f;
            t.pipe(K::GoldLeaf, Vec3(rr * std::sin(a), yy + .08f, kDomeZ + rr * std::cos(a)), Vec3(0, 11.5f, kDomeZ), .010f, kGold, 3); }
    }
    t.pipe(K::GoldLeaf, Vec3(0, 11.5f, kDomeZ), Vec3(0, 19.1f, kDomeZ), .02f, kGold, 4);
    h.lamp(0, 5.0f, kDomeZ, kWarm, 260, 20);
    for (float s : { -1.0f, 1.0f }) for (float z : { z0 - 4.0f, z1 + 4.5f }) {
        k.pipe(K::GoldLeaf, Vec3(s * 10.4f, 5.2f, z), Vec3(s * 10.4f, kHigh, z), .012f, kGold, 3);
        nymesh::lathe(k.glow(), h.at(s * 10.4f, 4.7f, z), { { .10f, 0 }, { .2f, .2f }, { .2f, .4f }, { .06f, .55f } }, kWarm, 7);
        h.lamp(s * 10.4f, 4.4f, z, kWarm, 90, 11); }
    h.room(-kHalf + .5f, kHalf - .5f, y, kHigh, z1 + .5f, z0 - .5f, "Prayer hall", .28f, .6f);
    tiled(t, -kHalf + .6f, -1.6f, 5.4f, 6.4f, z0 - .515f, .62f, kCobalt, kTurquoise, kIvory, -1);
    tiled(t, 1.6f, kHalf - .6f, 5.4f, 6.4f, z0 - .515f, .62f, kCobalt, kTurquoise, kIvory, -1);
    // five hours of the day, by hand
    for (int i = 0; i < 5; ++i) { nyshop::clock(k, -10.5f + .95f * (float)i, 3.2f, z1 + .52f, .34f); }
    h.look(-8.6f, y, z1 + 1.6f, "Five clocks, set by hand every Friday"); h.seat(9.8f, y, mid, 0, -1, "Sit on the carpet");
}

void minaret(Hand& h) {
    Hand m = h.in(17.2f, 0, -7.2f);
    Pen &p = m.bulk, &t = m.trim;
    p.slab(K::Stone, -1.9f, 1.9f, 0, 7.0f, -1.9f, 1.9f, kSandstone); m.solid(-1.9f, 1.9f, 0, 7.0f, -1.9f, 1.9f);
    m.solid(-1.3f, 1.3f, 7, 36, -1.3f, 1.3f);
    for (int k = 0; k < 4; ++k) { Pen q = t.in(0, 0, 0, k); tiled(q, -1.5f, 1.5f, 3.6f, 6.0f, 1.92f, .6f, kTurquoise, kIvory, kCobalt);
        q.slab(K::Stone, -2.0f, 2.0f, 6.6f, 7.0f, 1.9f, 2.05f, kIvory, fAll & ~fB); q.slab(K::Stone, -2.0f, 2.0f, .0f, .5f, 1.9f, 2.02f, kIvory);
        if (k == 0) { q.slab(K::Wood, -.5f, .5f, .1f, 2.4f, 1.9f, 1.96f, Vec3(.20f, .11f, .055f));
            q.slab(K::Stone, -.65f, .65f, 2.4f, 2.65f, 1.9f, 2.02f, kIvory, fAll); } }
    auto shaft = [&](float r0, float r1, float y0, float y1) { p.turnedOn(K::Stone, 0, 0, 0, { { r0, y0 }, { r1, y1 } }, kSandstone * 1.06f, 12); };
    auto balcony = [&](float y, float r) {
        p.turnedOn(K::Stone, 0, y, 0, { { r, -1.3f }, { r + .25f, -.9f }, { r + .3f, -.6f }, { r + .75f, -.2f }, { r + .8f, 0 }, { 0, 0 } },
            kIvory, 12);
        for (int i = 0; i < 24; ++i) { const float a = TWO_PI * (float)i / 24.0f;
            t.pipe(K::Stone, Vec3((r + .7f) * std::sin(a), y, (r + .7f) * std::cos(a)),
                Vec3((r + .7f) * std::sin(a), y + .95f, (r + .7f) * std::cos(a)), .045f, kIvory, 4); }
        t.turnedOn(K::Stone, 0, y + .95f, 0, { { r + .62f, 0 }, { r + .78f, 0 }, { r + .78f, .12f }, { r + .62f, .12f } }, kIvory, 12);
    };
    p.turnedOn(K::Stone, 0, 0, 0, { { 2.2f, 7.0f }, { 1.5f, 8.2f } }, kIvory, 12);
    shaft(1.5f, 1.35f, 8.2f, 18.0f); balcony(18.0f, 1.35f); shaft(1.25f, 1.12f, 18.0f, 27.0f); balcony(27.0f, 1.12f);
    for (float y : { 10.0f, 13.0f, 16.0f, 20.5f, 24.0f }) t.turnedOn(K::Plaster, 0, y, 0, { { 1.62f - .011f * y, 0 }, { 1.62f - .011f * y,
                .55f } }, kTurquoise, 12);
    for (int i = 0; i < 8; ++i) { const float a = TWO_PI * (float)i / 8.0f;
        t.turnedOn(K::Stone, .85f * std::sin(a), 27.0f, .85f * std::cos(a), { { .13f, 0 }, { .10f, .2f }, { .10f, 2.6f }, { .16f, 2.9f } }, kIvory,
            6); }
    p.turnedOn(K::Stone, 0, 27, 0, { { .5f, 0 }, { .5f, 2.9f } }, kSandstone, 8);
    p.turnedOn(K::Metal, 0, 29.9f, 0, { { 1.3f, 0 }, { 1.3f, .25f }, { 1.05f, .4f }, { .55f, 2.6f }, { .06f, 5.6f }, { 0, 5.6f } }, kDome, 12);
    crescent(p, 0, 35.3f, 0, .5f);
    for (float a : { .8f, 2.4f, 3.9f, 5.5f }) t.pipe(p.of(K::Metal), Vec3(std::sin(a) * 1.5f, 28.4f, std::cos(a) * 1.5f),
        Vec3(std::sin(a) * 2.0f, 28.5f, std::cos(a) * 2.0f), .08f, .24f, ink::steel, 8);
    nymesh::ball(t.glow(), m.at(0, 28.9f, .75f), Vec3(.14f, .14f, .14f), Vec3(.3f, 1, .5f), 4, 7);
}

void garden(Hand& h) {
    // From the mosque's axis the lot runs from -42.8 to 26.8.
    const float a = -42.6f, b = 26.6f;
    Pen &t = h.trim, &k = h.kit;
    t.floor(K::Grass, a, b, -48.2f, -.5f, .035f, Vec3(.8f, .8f, .8f));
    t.floor(K::Pavement, -5.0f, 5.0f, -4.6f, 0, .06f, Vec3(.50f, .44f, .36f));
    railings(h, a, -5.0f, -.3f, 1.4f, kDome * .5f); railings(h, 5.0f, b, -.3f, 1.4f, kDome * .5f);
    Hand north = h.in(b, 0, 0, 1), south = h.in(a, 0, 0, 3);
    railings(north, .3f, 48, -.05f, 1.4f, kDome * .5f, .22f); railings(south, -48, -.3f, -.05f, 1.4f, kDome * .5f, .22f);
    // Four beds about a crossing of two channels.
    const float cx = -28.5f, cz = -11.5f;
    t.floor(K::Pavement, -39.5f, -17.5f, -21.0f, -2.0f, .055f, Vec3(.52f, .45f, .36f));
    t.floor(K::Pavement, -17.5f, -13.4f, -3.4f, -2.0f, .056f, Vec3(.52f, .45f, .36f));
    t.floor(K::Pavement, -13.4f, -5.0f, -3.4f, -2.0f, .057f, Vec3(.52f, .45f, .36f));
    Dice g(3021);
    for (float s : { -1.0f, 1.0f }) for (float q : { -1.0f, 1.0f }) {
        const float x0 = cx + (s > 0 ? 2.2f : -9.6f), z0 = cz + (q > 0 ? 2.0f : -8.2f);
        bed(k, g, x0, x0 + 7.4f, z0, z0 + 6.2f, s * q > 0 ? Vec3(.62f, .10f, .14f) : Vec3(.68f, .56f, .44f));
        cypress(h, x0 + (s > 0 ? .9f : 6.5f), z0 + (q > 0 ? .9f : 5.3f), 6.2f);
        h.solid(x0, x0 + 7.4f, 0, .16f, z0, z0 + 6.2f);
    }
    for (int d = 0; d < 2; ++d) { const float w = d ? .45f : 9.8f, l = d ? 8.4f : .45f;
        t.slab(K::Marble, cx - w - .15f, cx + w + .15f, 0, .10f + .004f * (float)d, cz - l - .15f, cz + l + .15f, kMarble * .9f);
        t.floor(K::Metal, cx - w, cx + w, cz - l, cz + l, .115f + .004f * (float)d, Vec3(.07f, .20f, .22f)); }
    t.turnedOn(K::Marble, cx, .1f, cz, { { 1.3f, 0 }, { 1.3f, .4f }, { 1.1f, .4f }, { 1.05f, .25f } }, kMarble, 8);
    t.disc(t.of(K::Metal), Vec3(cx, .38f, cz), Vec3(0, 1, 0), 1.12f, Vec3(.08f, .24f, .26f), 8);
    t.turnedOn(K::Marble, cx, .3f, cz, { { .14f, 0 }, { .08f, .5f }, { .4f, .75f }, { 0, .68f } }, kMarble, 8);
    h.solid(cx - 1.1f, cx + 1.1f, 0, .5f, cz - 1.1f, cz + 1.1f);
    NyPart& seats = h.s.at(Sheets::Things, h.at(cx, 0, cz));
    for (float s : { -1.0f, 1.0f }) { bench(h.s.out, seats, h.at(cx + s * 3.6f, 0, cz + 9.0f), h.yaw(0, -1), kPlank, kDome * .4f);
        h.seat(cx + s * 3.6f, 0, cz + 8.3f, 0, -1, "Sit in the quiet garden"); }
    h.look(cx, 0, cz + 2.3f, "The quiet garden. Four rivers, by the plumber Yusuf");
    // The community's hall: a kitchen, a school on Saturdays, a table tennis club.
    Hand c = h.in(-29.0f, 0, -24.5f);
    c.bulk.slab(K::Brick, -11.5f, 11.5f, 0, 7.0f, -21.5f, 0, Vec3(.50f, .40f, .30f)); c.solid(-11.5f, 11.5f, 0, 7.0f, -21.5f, 0);
    c.bulk.slab(K::Stone, -11.7f, 11.7f, 7.0f, 7.35f, -21.7f, .2f, kIvory, fAll); merlons(c.trim, -11.5f, 11.5f, 7.35f, 0, .8f, kIvory);
    for (int i = 0; i < 6; ++i) for (int f = 0; f < 2; ++f) {
        const float x = -9.8f + 3.92f * (float)i, y0 = f ? 4.3f : 1.1f;
        if (!f && (i == 2 || i == 3)) continue;
        c.trim.slab(K::Stone, x - .85f, x + .85f, y0 - .16f, y0, 0, .12f, kIvory);
        wallAt(c.trim, x - .85f, x + .85f, y0, y0 + 2.2f, 0, .10f, { { x - .6f, x + .6f, y0, y0 + 1.95f, .7f, 3 } }, { K::Stone, kIvory },
            { K::Stone, kIvory }, Surface::Stone, false); c.trim.face(c.trim.of(K::Metal), x - .6f, x + .6f, y0, y0 + 1.95f, .02f, kPane);
    }
    c.trim.slab(K::Wood, -1.0f, 1.0f, .1f, 2.6f, 0, .06f, kDome * .7f);
    c.trim.slab(K::SignBoard, -.015f, .015f, .1f, 2.6f, .06f, .075f, ink::black, fR | fL | fF);
    tiled(c.trim, -2.2f, 2.2f, 2.85f, 3.65f, .02f, .4f, kCobalt, kTurquoise, kIvory);
    board(c.trim, "COMMUNITY HALL", 0, 4.05f, .02f, 4.6f, .5f, kIvory, kDome * .6f);
    c.street(0, 2.75f, .9f, kWarm, 90, 9); c.trim.slab(K::Ironwork, -.2f, .2f, 2.62f, 2.8f, .0f, .5f, ink::iron, fAll);
    c.trim.floor(K::Metal, -.15f, .15f, .1f, .45f, 2.615f, kIvory, true);
    { Pen q = beside(c.trim, 1, 11.5f);
        for (int i = 0; i < 4; ++i) for (float yy : { 1.1f, 4.3f }) {
            q.face(q.of(K::Metal), 2.5f + 5 * (float)i, 3.9f + 5 * (float)i, yy, yy + 1.9f, .02f, kPane);
            q.slab(K::Stone, 2.35f + 5 * (float)i, 4.05f + 5 * (float)i, yy - .15f, yy, 0, .12f, kIvory); } }
    notice(h, 8.6f, -1.3f, "QUIET GARDEN", kDome * .6f); h.look(8.6f, 0, .9f, "Prayer times, Arabic on Saturdays, table tennis at eight");
    for (const Vec3& q : { Vec3(20.5f, 0, -20), Vec3(20.5f, 0, -33), Vec3(-41.0f, 0, -22.6f), Vec3(-15.6f, 0, -44),
            Vec3(23, 0, -44) }) h.s.out.trees.push_back({ h.at(q.x, 0, q.z), 8.0f, 2.8f, (int)(q.x * 11 + 600) });
    for (float x : { -11.0f, 9.0f }) lampPost(h.s.out, h.s.at(Sheets::Trim, h.f.o), h.at(x, 0, -2.9f), 3.6f, kIron);
    lampPost(h.s.out, h.s.at(Sheets::Trim, h.f.o), h.at(-20.6f, 0, -2.6f), 3.6f, kIron);
    bed(k, g, 14.2f, 16.6f, -42, -19, Vec3(.66f, .60f, .50f)); cypress(h, 9.8f, -2.8f, 5.5f); cypress(h, -7.2f, -2.6f, 5.5f);
}
} // namespace

void mosque(NyDetail& out) {
    Sheets s(out, .72f);
    Hand h = axis(s);
    portal(h); court(h); hall(h); minaret(h); garden(h);
}
void worship(const Here&, NyDetail& out) { church(out); temple(out); mosque(out); }
}} // namespace pm::queenspart
