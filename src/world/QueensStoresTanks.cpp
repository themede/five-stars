// QueensStoresTanks.cpp - behind the last warehouses: a tank farm with walls round it to
// hold what might run out, a pump house one can walk into, the frame of a gas holder, a
// flare, a cement works, and the stone tower the bridge's last truss comes down on.
//
// World coordinates throughout: every Hand here looks north, so x is east and z north.
#include "QueensRepairKit.h"

namespace pm { namespace queenspart { namespace works {
void tankFarm(Sheets& s);
void cementWorks(Sheets& s);
void abutment(Sheets& s);
namespace {
const Vec3 kPipeGrey(.36f, .38f, .38f), kSafety(.68f, .50f, .06f), kStone(.40f, .37f, .32f);
Hand at(Sheets& s, float x, float z, int q = 0) { return Hand(s, Frame::facing(Vec3(x, 0, z), Vec3(0, 0, 1))).in(0, 0, 0, q); }

// A round thing for bodies and lorries to run into: seven boxes, none outside the circle.
void roundSolid(Hand& h, float x, float z, float r, float y0, float y1, Surface k) {
    for (int i = 0; i < 7; ++i) { const float a = (.08f + .14f * (float)i) * HALF_PI, c = r * std::cos(a), d = r * std::sin(a);
        h.solid(x - c, x + c, y0, y1, z - d, z + d, k); }
}
// A rail round a circle, from angle a to b.
void hoop(Pen& p, float x, float y, float z, float r, float a, float b, int n, const Vec3& col, bool posts) {
    for (int i = 0; i < n; ++i) {
        const float u = lerpf(a, b, (float)i / (float)n), v = lerpf(a, b, (float)(i + 1) / (float)n);
        const Vec3 q(x + r * std::cos(u), y, z + r * std::sin(u)), w(x + r * std::cos(v), y, z + r * std::sin(v));
        for (float up : { 1.05f, .55f }) p.pipe(K::Metal, q + kUp * up, w + kUp * up, .022f, col, 3);
        if (posts) p.pipe(K::Metal, q, q + kUp * 1.05f, .025f, col, 3);
    }
}

// A tank: courses of plate, a shallow cone on it, a stair winding up its side. Only one
// that is `open` can be climbed; the others have a gate across the first step.
void tank(Hand h, float r, float high, const Vec3& col, const char* mark, bool open, uint32_t seed) {
    Pen &b = h.bulk, &t = h.trim, &k = h.kit;
    b.turnedOn(K::Metal, 0, .05f, 0, { { r + .25f, 0 }, { r + .25f, .18f }, { r, .18f }, { r, high * .5f }, { r + .02f, high * .5f }, { r + .02f,
                high }, { r - .1f, high }, { 0, high + r * .07f } }, col, 28);
    for (int i = 1; i < 5; ++i) t.turnedOn(K::Metal, 0, high * (float)i / 5.0f, 0, { { r + .03f, 0 }, { r + .05f, .04f }, { r + .03f, .08f } },
        col * .82f, 28);
    roundSolid(h, 0, 0, r, 0, high + .05f, Surface::Metal);
    // Rust where rain stands and runs.
    for (int i = 0; i < 12; ++i) {
        const float a = pick(seed, 0, TWO_PI), l = pick(seed, .8f, 3.0f), w = pick(seed, .008f, .025f),
            y = high * (float)(1 + dice(seed, 4)) / 5.0f;
        auto on = [&](float q, float v) { return Vec3((r + .06f) * std::cos(q), v, (r + .06f) * std::sin(q)); };
        t.sheet(t.of(K::Metal), Vec3(std::cos(a), 0, std::sin(a)), on(a - w, y), on(a + w, y), on(a + .2f * w, y - l), on(a - .2f * w, y - l),
            lerp(col, kRust, pick(seed, .3f, .7f))); }
    // The stair climbs a sixth of a circle for every three metres; it begins on the north side.
    const int n = (int)(high / .195f) + 1; const float rise = (high + .02f) / (float)n, go = .30f / (r + .6f), a0 = HALF_PI - .5f * go * (float)n;
    for (int i = 0; i < n; ++i) {
        const float a = a0 + go * (float)i, c = std::cos(a), d = std::sin(a), y = rise * (float)(i + 1);
        const Vec3 in(r + .03f, 0, 0), e(-d * .19f, 0, c * .19f), p0(c * (r + .04f), y, d * (r + .04f)), p1(c * (r + 1.15f), y, d * (r + 1.15f));
        k.sheet(k.of(K::Metal), kUp, p0 - e, p1 - e, p1 + e, p0 + e, kPipeGrey, true);
        k.sheet(k.of(K::Metal), Vec3(c, 0, d), p1 - e, p1 + e, p1 + e - kUp * .16f, p1 - e - kUp * .16f, kSafety);
        if (i % 3 == 0) { k.pipe(K::Metal, p1, p1 + kUp * 1.0f, .022f, kSafety, 3);
            k.pipe(K::Metal, p1 - kUp * .1f, p0 - kUp * .9f, .03f, kPipeGrey, 3); }
        if (i + 3 < n && i % 3 == 0) { const float a2 = a0 + go * (float)(i + 3);
            k.pipe(K::Metal, p1 + kUp * 1.0f, Vec3(std::cos(a2) * (r + 1.15f), y + 3 * rise + 1.0f, std::sin(a2) * (r + 1.15f)), .025f, kSafety,
                3); }
        if (open) h.solid(.5f * (p0.x + p1.x) - .52f, .5f * (p0.x + p1.x) + .52f, std::max(0.0f, y - .32f), y, .5f * (p0.z + p1.z) - .5f,
            .5f * (p0.z + p1.z) + .5f, Surface::Metal);
    }
    if (open) { const float a = a0 + go * (float)n;
        for (float q : { r - .1f, r - 1.7f }) h.solid(q * std::cos(a) - 1, q * std::cos(a) + 1, high - .3f, high + .03f, q * std::sin(a) - 1,
            q * std::sin(a) + 1, Surface::Metal); }
    if (!open) { const Vec3 g(std::cos(a0 - go) * (r + .6f), 0, std::sin(a0 - go) * (r + .6f));
        k.slab(K::Metal, g.x - .06f, g.x + .06f, .1f, 2.2f, g.z - .55f, g.z + .55f, kSafety, fAll);
        h.solid(g.x - .5f, g.x + 1.6f, 0, 2.2f, g.z - .7f, g.z + .7f, Surface::Metal); }
    hoop(t, 0, high, 0, r - .15f, a0 + go * (float)n + .10f, a0 + go * (float)n + TWO_PI - .16f, 26, kSafety, true);
    // On top a hatch, a vent like a mushroom; on the side its number, and a manhole.
    k.turnedOn(K::Metal, 0, high + r * .07f - .1f, 0, { { .2f, 0 }, { .2f, .7f }, { .5f, .75f }, { .1f, 1.0f }, { 0, 1.0f } }, kPipeGrey, 9);
    for (int q : { 0, 2 }) { Pen f = t.in(0, 0, 0, q); const float hh = 1.9f; for (int i = 0; mark[i]; ++i) { const char one[2] = { mark[i], 0 };
            const float a = ((float)std::strlen(mark) * .5f - (float)i - .5f) * 1.5f / r;
            Pen g = f.turned(std::sin(a) * (r + .09f), 0, std::cos(a) * (r + .09f), a);
            letters(g, one, 0, high * .70f, 0, hh, 1.4f, ink::blue * .6f, .2f); } }
    k.pipe(K::Metal, Vec3(r - .1f, 1.0f, 2.2f), Vec3(r + .35f, 1.0f, 2.2f), .42f, col * .8f, 10);
    k.disc(k.of(K::Metal), Vec3(r + .35f, 1.0f, 2.2f), Vec3(1, 0, 0), .5f, kPipeGrey, 10);
}

// Walls of poured concrete round a group, waist high, with stiles to climb over.
void bund(Sheets& s, float x0, float x1, float z0, float z1, float stile) {
    const float t = .22f, high = 1.25f; const Vec3 c = kConcrete * .92f;
    const float mx = .5f * (x0 + x1), mz = .5f * (z0 + z1);
    Hand h = at(s, mx, mz); const float w = mx - x0, d = mz - z0;
    for (float q : { -1.0f, 1.0f }) {
        for (int i = 0; i < 4; ++i) at(s, x0 + .5f * w * ((float)i + .5f), mz + q * d).bulk.slab(K::Pavement, -.25f * w, .25f * w, 0, high, -t, t,
            c); h.solid(-w, w, 0, high, q * d - t, q * d + t, Surface::Concrete);
        h.bulk.slab(K::Pavement, q * w - t, q * w + t, 0, high, -d + t, d - t, c, fR | fL | fT);
        h.solid(q * w - t, q * w + t, 0, high, -d + t, d - t, Surface::Concrete);
        for (float x = -w + 4; x < w; x += 8) at(s, mx + x, mz + q * d).kit.slab(K::Pavement, -.15f, .15f, 0, .9f, q > 0 ? t : -t - .35f,
            q > 0 ? t + .35f : -t, c * .85f);
    }
    for (float q : { -1.0f, 1.0f }) for (int i = 0; i < 7; ++i) {                                          // over the north wall and down again
        const float y = high * (float)(7 - i) / 7.0f, a = d + (q > 0 ? t : -t), z0_ = a + q * .29f * (float)i, z1_ = z0_ + q * .29f;
        h.kit.slab(K::Metal, stile - mx - .5f, stile - mx + .5f, 0, y, std::min(z0_, z1_), std::max(z0_, z1_), kPipeGrey, fStand);
        h.solid(stile - mx - .5f, stile - mx + .5f, 0, y, std::min(z0_, z1_), std::max(z0_, z1_), Surface::Metal);
    }
    h.kit.slab(K::Metal, stile - mx - .5f, stile - mx + .5f, high, high + .04f, d - t, d + t, kPipeGrey, fAll);
    for (float e : { -.5f, .5f }) {
        h.kit.pipe(K::Metal, Vec3(stile - mx + e, high, d - .3f), Vec3(stile - mx + e, high + 1, d - .3f), .025f, kSafety, 4);
        h.kit.pipe(K::Metal, Vec3(stile - mx + e, high, d + .3f), Vec3(stile - mx + e, high + 1, d + .3f), .025f, kSafety, 4);
        h.kit.pipe(K::Metal, Vec3(stile - mx + e, high + 1, d - .3f), Vec3(stile - mx + e, high + 1, d + .3f), .025f, kSafety, 4);
        h.kit.pipe(K::Metal, Vec3(stile - mx + e, high + 1, d + .3f), Vec3(stile - mx + e, .95f, d + 2.2f), .025f, kSafety, 4); }
}

// Pipes on trestles from x0 to x1. High enough to drive under.
void rack(Sheets& s, float x0, float x1, float z, uint32_t seed) {
    static const Vec3 tint[5] = { { .50f, .50f, .48f }, { .16f, .32f, .20f }, { .56f, .40f, .06f }, { .42f, .10f, .07f }, { .10f, .24f, .44f } };
    float r[9]; Vec3 c[9]; for (int i = 0; i < 9; ++i) { r[i] = pick(seed, .10f, .27f); c[i] = tint[dice(seed, 5)] * pick(seed, .8f, 1.1f); }
    const int n = (int)((x1 - x0) / 9.0f); const float step = (x1 - x0) / (float)n;
    for (int i = 0; i < n; ++i) {
        Hand h = at(s, x0 + step * ((float)i + .5f), z); const float w = .5f * step;
        for (float q : { -1.9f, 1.9f }) { h.trim.slab(K::Metal, -.13f, .13f, 0, 7.6f, q - .13f, q + .13f, kPipeGrey, fSides);
            h.solid(-.13f, .13f, 0, 7.6f, q - .13f, q + .13f, Surface::Metal); }
        for (float y : { 5.5f, 7.2f }) h.trim.slab(K::Metal, -.12f, .12f, y, y + .25f, -2.3f, 2.3f, kPipeGrey, fAll);
        h.kit.pipe(K::Metal, Vec3(0, 3.0f, -1.9f), Vec3(0, 5.5f, 0), .05f, kPipeGrey, 4);
        h.kit.pipe(K::Metal, Vec3(0, 3.0f, 1.9f), Vec3(0, 5.5f, 0), .05f, kPipeGrey, 4);
        for (int j = 0; j < 9; ++j) { const float y = j < 5 ? 5.75f : 7.45f, q = j < 5 ? -1.8f + .9f * (float)j : -1.5f + 1.0f * (float)(j - 5);
            (r[j] > .16f ? h.trim : h.kit).pipe(K::Metal, Vec3(-w, y + r[j], q), Vec3(w, y + r[j], q), r[j], c[j], 7);
            if ((i + j) % 4 == 0) h.kit.pipe(K::Metal, Vec3(.3f, y + r[j], q), Vec3(.42f, y + r[j], q), r[j] * 1.5f, c[j] * .7f, 8); }
        if (i % 4 == 2) { h.trim.slab(K::Metal, -.5f, .5f, 7.5f, 7.6f, 2.0f, 2.6f, kPipeGrey, fAll); h.street(0, 7.3f, 2.9f, kCool, 170, 16); }
    }
}
// A riser from a tank to the rack, with a wheel to turn.
void riser(Sheets& s, float x, float z, float z1, const Vec3& col) {
    Hand h = at(s, x, z); const float d = z1 - z;
    h.trim.pipe(K::Metal, Vec3(0, .7f, 0), Vec3(0, .7f, d), .18f, col, 7); h.trim.pipe(K::Metal, Vec3(0, .7f, d), Vec3(0, 6.0f, d), .18f, col, 7);
    const float v = .55f * d; h.kit.slab(K::Enamel, -.26f, .26f, .4f, 1.0f, v - .2f, v + .2f, ink::red * .8f, fAll);
    h.kit.pipe(K::Ironwork, Vec3(0, 1.0f, v), Vec3(0, 1.45f, v), .03f, ink::iron, 4);
    for (int i = 0; i < 9; ++i) { const float a = TWO_PI * (float)i / 9.0f, b = TWO_PI * (float)(i + 1) / 9.0f;
        h.kit.pipe(K::Metal, Vec3(.28f * std::cos(a), 1.45f, v + .28f * std::sin(a)), Vec3(.28f * std::cos(b), 1.45f, v + .28f * std::sin(b)),
            .025f, ink::red, 3);
        if (i % 3 == 0) h.kit.pipe(K::Enamel, Vec3(0, 1.45f, v), Vec3(.28f * std::cos(a), 1.45f, v + .28f * std::sin(a)), .015f, ink::red, 3); }
    h.solid(-.26f, .26f, 0, 1.4f, v - .2f, v + .2f, Surface::Metal);
}

// The pump house: brick, tall windows, four pumps in a row on a tiled floor, a gantry over them.
void pumpHouse(Hand h) {
    const Coat out{ K::Brick, Vec3(.40f, .19f, .14f) }, in{ K::Plaster, Vec3(.50f, .52f, .44f) };
    const float w = 9.0f, d = 5.5f, high = 6.4f; Pen &p = h.bulk, &t = h.trim, &k = h.kit;
    std::vector<Way> front{ { -7.6f, -5.6f, 1.2f, 5.0f, .9f, 1 }, { -4.2f, -2.2f, 1.2f, 5.0f, .9f, 1 }, { -1.1f, 1.1f, .02f, 3.4f, .9f, 1 }, {
            2.2f, 4.2f, 1.2f, 5.0f, .9f, 1 }, { 5.6f, 7.6f, 1.2f, 5.0f, .9f, 1 } }, back;
    for (float x : { -6.6f, -3.2f, 0.0f, 3.2f, 6.6f }) back.push_back({ x - 1, x + 1, 1.2f, 5.0f, .9f, 1 });
    wallAt(p, -w, w, 0, high, d - .4f, d, front, out, in); wallAt(p, -w, w, 0, high, -d, -d + .4f, back, in, out);
    for (float s : { -1.0f, 1.0f }) { flank(p, s, s * w, -d + .4f, d - .4f, 0, high, .4f, {}, out, in, Surface::Stone, true, fT); }
    for (const auto* l : { &front, &back }) for (const Way& o : *l) if (o.y0 > 1) { const float z = l == &front ? d - .2f : -d + .2f;
        for (float s : { 1.0f, -1.0f }) t.face(t.of(K::Metal), o.a, o.b, o.y0, 4.1f, z + .01f * s, kPane * 1.8f, s);
        for (float x : { o.a + .66f, o.b - .66f }) k.slab(K::Enamel, x - .03f, x + .03f, o.y0, 4.9f, z - .04f, z + .04f, ink::white);
        for (float y : { 2.1f, 3.1f, 4.1f }) k.slab(K::Enamel, o.a, o.b, y - .03f, y + .03f, z - .04f, z + .04f, ink::white, fAll); }
    gableEnd(p, -w, w, high, .0f, -d, d, out, in);
    for (float s : { -1.0f, 1.0f }) {
        t.sheet(t.of(K::Metal), Vec3(0, 1, s * .5f), Vec3(-w - .3f, high - .05f, s * (d + .4f)), Vec3(w + .3f, high - .05f, s * (d + .4f)),
            Vec3(w + .3f, high + 2.4f, 0), Vec3(-w - .3f, high + 2.4f, 0), kPitch * 1.8f, true);
        for (float q : { 1.0f, -1.0f }) nymesh::tri(p.of(K::Brick), p.f.x * s * q, p.at(Vec3(s * (w - (q > 0 ? 0 : .4f)), high, -d)),
            p.at(Vec3(s * (w - (q > 0 ? 0 : .4f)), high, d)), p.at(Vec3(s * (w - (q > 0 ? 0 : .4f)), high + 2.3f, 0)), out.col); }
    h.solid(-w, w, high, high + .9f, -d, d); h.solid(-w, w, high + .9f, high + 1.8f, -2.4f, 2.4f);
    chequer(k, K::Plaster, -w + .4f, w - .4f, -d + .4f, d - .4f, .04f, 1.2f, Vec3(.36f, .13f, .10f), Vec3(.50f, .47f, .38f));
    t.floor(K::Pavement, -1.1f, 1.1f, d - .4f, d + 2.5f, .035f, kConcrete);
    t.slab(K::Stone, -w - .06f, w + .06f, 5.55f, 5.75f, d, d + .08f, kLime, fAll & ~fB);
    letters(t, "PUMP HOUSE No 2", 0, 6.05f, d + .02f, .42f, 8, ink::cream);
    t.slab(K::Stone, -1.4f, 1.4f, 3.4f, 3.6f, d, d + .1f, kLime, fAll & ~fB);
    h.room(-w + .4f, w - .4f, 0, high, -d + .4f, d - .4f, "Pump House No 2", .26f, .4f);
    for (int i = 0; i < 4; ++i) {
        const float x = -6.3f + 4.2f * (float)i; Pen q = k.in(x, 0, -1.8f); const Vec3 green(.08f, .26f, .18f);
        q.slab(K::Pavement, -1.0f, 1.0f, .04f, .42f, -1.5f, 1.5f, kConcrete);
        q.pipe(K::Metal, Vec3(0, 1.0f, -1.3f), Vec3(0, 1.0f, -.1f), .48f, green, 12);
        for (float z : { -1.3f, -.1f }) q.disc(q.of(K::Metal), Vec3(0, 1.0f, z), Vec3(0, 0, z < -1 ? -1.0f : 1.0f), .48f, green * .8f, 12);
        for (int j = 0; j < 8; ++j) { const float a = TWO_PI * (float)j / 8.0f;
            h.bits.pipe(K::Metal, Vec3(x + .49f * std::cos(a), 1.0f + .49f * std::sin(a), -3.0f),
                Vec3(x + .49f * std::cos(a), 1.0f + .49f * std::sin(a), -2.0f), .035f, green * 1.2f, 3); }
        q.pipe(K::Chrome, Vec3(0, 1.0f, -.1f), Vec3(0, 1.0f, .5f), .09f, ink::chrome, 7);
        q.ball(K::Enamel, 0, 1.0f, .85f, .62f, .62f, .38f, i == 2 ? ink::red * .8f : ink::blue, 7, 12);
        q.pipe(K::Metal, Vec3(-.35f, 1.0f, .85f), Vec3(-.35f, 5.2f, .85f), .16f, ink::blue, 8);
        q.pipe(K::Metal, Vec3(.35f, .04f, .85f), Vec3(.35f, 1.0f, .85f), .2f, ink::blue, 8);
        q.pipe(K::Metal, Vec3(-.35f, 5.2f, .85f), Vec3(-.35f, 5.2f, -3.6f), .16f, ink::blue, 8);
        q.solid(-1.0f, 1.0f, 0, 1.6f, -1.5f, 1.5f, Surface::Metal);
        for (float s : { -.3f, .3f }) { h.bits.disc(h.bits.of(K::Moulded), Vec3(x + s, 1.75f, -.55f), Vec3(0, .2f, 1), .13f, ink::white, 10);
            h.bits.pipe(K::Bronze, Vec3(x + s, 1.2f, -.6f), Vec3(x + s, 1.65f, -.6f), .02f, ink::brass, 4); }
    }
    for (float z : { -3.4f, 1.2f }) t.slab(K::Metal, -w + .4f, w - .4f, 5.5f, 5.75f, z - .08f, z + .08f, kSafety, fF | fB | fU | fT);
    t.slab(K::Metal, 1.4f, 1.8f, 5.75f, 6.1f, -3.6f, 1.4f, kSafety, fAll);
    k.slab(K::Enamel, 1.35f, 1.85f, 5.2f, 5.7f, -1.4f, -.8f, ink::red * .8f, fAll);
    k.pipe(K::Ironwork, Vec3(1.6f, 3.2f, -1.1f), Vec3(1.6f, 5.2f, -1.1f), .015f, ink::iron, 3);
    k.slab(K::Metal, 1.5f, 1.7f, 2.95f, 3.2f, -1.17f, -1.03f, kSafety, fAll);
    // Whoever watches: a desk, a board of dials, a kettle, a chair turned to the pumps.
    Hand o = h.in(-7.0f, 0, 3.9f, 2); o.kit.slab(K::Wood, -.7f, .7f, .72f, .78f, -.4f, .3f, ink::oak, fAll);
    for (float x : { -.65f, .57f }) o.kit.slab(K::Wood, x, x + .08f, .04f, .72f, -.35f, .25f, ink::oak * .7f);
    o.solid(-.7f, .7f, 0, .78f, -.4f, .3f, Surface::Wood); o.bits.slab(K::Moulded, -.4f, 0, .78f, .80f, -.2f, .1f, ink::white);
    nyshop::cup(o.bits, .3f, .78f, 0, ink::red); nyshop::chair(o.kit.in(0, .04f, .75f, 2), ink::walnut, false);
    o.seat(0, 0, .8f, 0, 1, "Sit and listen to the pumps");
    Pen b = beside(k, -1, w - .4f); b.slab(K::Brushed, 1.0f - .0f - 3.6f, .9f, 1.0f, 2.9f, .02f, .14f, ink::steel * .7f, fAll & ~fB);
    for (int i = 0; i < 10; ++i) { const float x = -2.2f + .65f * (float)(i % 5), y = 1.5f + .8f * (float)(i / 5);
        b.disc(b.of(K::Moulded), Vec3(x, y, .145f), Vec3(0, 0, 1), .24f, ink::cream, 14);
        nymesh::tri(b.of(K::Plaster), b.f.z, b.at(Vec3(x - .02f, y, .15f)), b.at(Vec3(x + .02f, y, .15f)),
            b.at(Vec3(x + .16f * std::sin((float)i * 1.3f), y + .16f * std::cos((float)i * 1.3f), .15f)), ink::black); }
    for (float x : { -4.5f, 4.5f }) hangingTube(h, x, 5.1f, 1.8f, 2.4f, true, 110);
    h.look(4.2f, 0, 1.3f, "Pump 3. Named after somebody's mother-in-law"); h.street(0, 4.2f, d + .9f, kWarm, 120, 12);
}

// The frame a gas holder rose and fell in, its bell at half height, twenty years empty.
void gasHolder(Hand h) {
    const float r = 23, high = 31; const int n = 16; const Vec3 iron(.13f, .24f, .22f); Pen &b = h.bulk, &t = h.trim;
    auto on = [&](int i, float y, float q) { const float a = TWO_PI * ((float)i + .5f) / (float)n;
        return Vec3(q * std::cos(a), y, q * std::sin(a)); };
    for (int i = 0; i < n; ++i) {
        for (float q : { r - .35f, r + .35f }) b.pipe(K::Metal, on(i, 0, q), on(i, high, q), .16f, iron, 5);
        for (int j = 0; j < 12; ++j) t.pipe(K::Metal, on(i, high * (float)j / 12, r + (j & 1 ? .35f : -.35f)),
            on(i, high * (float)(j + 1) / 12, r + (j & 1 ? -.35f : .35f)), .05f, iron, 3);
        for (float y : { 10.0f, 20.5f, high }) { b.pipe(K::Metal, on(i, y - .45f, r), on(i + 1, y - .45f, r), .12f, iron, 4);
            b.pipe(K::Metal, on(i, y + .45f, r), on(i + 1, y + .45f, r), .12f, iron, 4);
            for (int q = 0; q < 4; ++q) {
                const Vec3 a = lerp(on(i, y, r), on(i + 1, y, r), (float)q / 4), c = lerp(on(i, y, r), on(i + 1, y, r), (float)(q + 1) / 4);
                t.pipe(K::Metal, a + kUp * (q & 1 ? .45f : -.45f), c + kUp * (q & 1 ? -.45f : .45f), .05f, iron, 3); } }
        for (int j = 0; j < 3; ++j) { const float y0 = j == 0 ? .5f : j == 1 ? 10.4f : 20.9f, y1 = j == 0 ? 9.5f : j == 1 ? 20.0f : high - .5f;
            t.pipe(K::Metal, on(i, y0, r), on(i + 1, y1, r), .045f, iron, 3); t.pipe(K::Metal, on(i + 1, y0, r), on(i, y1, r), .045f, iron, 3); }
        const Vec3 f = on(i, 0, r); t.slab(K::Pavement, f.x - .8f, f.x + .8f, 0, .7f, f.z - .8f, f.z + .8f, kConcrete);
        h.solid(f.x - .5f, f.x + .5f, 0, high, f.z - .5f, f.z + .5f, Surface::Metal);
    }
    b.turnedOn(K::Metal, 0, 0, 0, { { r - 1.0f, 0 }, { r - 1.0f, 2.4f }, { r - 1.3f, 2.4f }, { r - 1.3f, 9.6f }, { r - 2.2f, 10.0f }, { 0,
                11.8f } }, kRust * .9f, 32); roundSolid(h, 0, 0, r - 1.2f, 0, 10.5f, Surface::Metal);
    for (int i = 0; i < 32; ++i) { const float a = TWO_PI * (float)i / 32, q = r - 1.25f;
        t.pipe(K::Metal, Vec3(q * std::cos(a), 2.4f, q * std::sin(a)), Vec3(q * std::cos(a), 9.6f, q * std::sin(a)), .08f, kRust * .7f, 3); }
}

void flare(Hand h) {
    Pen &b = h.bulk, &t = h.trim; const float high = 44;
    b.pipe(b.of(K::Brushed), Vec3(0, 0, 0), Vec3(0, high, 0), .75f, .36f, ink::steel * .9f, 9);
    for (int i = 0; i < 4; ++i) b.pipe(K::Metal, Vec3(0, 31.0f + 3.0f * (float)i, 0), Vec3(0, 32.5f + 3.0f * (float)i, 0), .60f,
        i & 1 ? ink::white : ink::red, 9);
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3.0f + .4f; const Vec3 f(9 * std::cos(a), 0, 9 * std::sin(a));
        t.pipe(K::Ironwork, f, Vec3(0, high * .72f, 0), .03f, ink::iron, 3);
        t.slab(K::Pavement, f.x - .5f, f.x + .5f, 0, .5f, f.z - .5f, f.z + .5f, kConcrete);
        h.solid(f.x - .5f, f.x + .5f, 0, .5f, f.z - .5f, f.z + .5f, Surface::Concrete); }
    b.turnedOn(K::Ironwork, 0, high, 0, { { .45f, 0 }, { .62f, .8f }, { .5f, .8f }, { 0, .3f } }, ink::iron, 9);
    // A flame leaning with the wind: two skins, the inner one white.
    b.pipe(b.glow(), Vec3(0, high + .6f, 0), Vec3(.6f, high + 2.4f, .2f), .42f, .60f, Vec3(1.0f, .42f, .08f), 7);
    b.pipe(b.glow(), Vec3(.6f, high + 2.4f, .2f), Vec3(1.7f, high + 5.0f, .6f), .60f, .05f, Vec3(1.0f, .30f, .05f), 7);
    b.pipe(b.glow(), Vec3(.35f, high + .7f, .5f), Vec3(.8f, high + 2.6f, .6f), .30f, .12f, Vec3(1, .85f, .45f), 6);
    h.solid(-.6f, .6f, 0, high, -.6f, .6f, Surface::Metal); ladder(t, 0, .85f, 2.5f, high - 2, ink::steel, 1, true);
    h.street(0, high + 1, 0, Vec3(1, .5f, .2f), 900, 60);
}

// A roof over two lanes where the tankers fill, a control box on legs in the middle.
void loadingBay(Hand h) {
    Pen &b = h.bulk, &t = h.trim, &k = h.kit;
    b.slab(K::Enamel, -11, 11, 6.2f, 6.9f, -7, 7, ink::white * .9f, fAll);
    t.slab(K::Enamel, -11.05f, 11.05f, 6.4f, 6.7f, -7.05f, 7.05f, ink::red, fSides); h.solid(-11, 11, 6.2f, 6.9f, -7, 7, Surface::Metal);
    for (int q : { 0, 2 }) { Pen f = t.in(0, 0, 0, q); f.slab(K::Enamel, -4.4f, 4.4f, 6.9f, 8.3f, 6.6f, 6.8f, ink::white * .85f, fAll);
        letters(f, "SALTWATER FUELS", 0, 7.6f, 6.815f, .8f, 8.0f, ink::red); }
    for (float x : { -8.0f, 0.0f, 8.0f }) { t.slab(K::Pavement, x - .7f, x + .7f, 0, .22f, -6, 6, kConcrete);
        h.solid(x - .7f, x + .7f, 0, .22f, -6, 6, Surface::Concrete);
        for (float z : { -5.0f, 5.0f }) { t.slab(K::Enamel, x - .15f, x + .15f, .22f, 6.2f, z - .15f, z + .15f, ink::white, fSides);
            h.solid(x - .15f, x + .15f, 0, 6.2f, z - .15f, z + .15f, Surface::Metal); }
        // Arms that swing over a tanker's hatches, meters below.
        for (float s : { -1.0f, 1.0f }) if (std::fabs(x + s * 3) < 9) for (float z : { -1.6f, 1.2f }) {
            k.pipe(K::Metal, Vec3(x + s * .3f, .22f, z), Vec3(x + s * .3f, 4.4f, z), .07f, kPipeGrey, 6);
            k.pipe(K::Metal, Vec3(x + s * .3f, 4.4f, z), Vec3(x + s * 2.8f, 4.6f, z + .5f), .06f, kPipeGrey, 6);
            k.pipe(K::Metal, Vec3(x + s * 2.8f, 4.6f, z + .5f), Vec3(x + s * 3.3f, 3.5f, z + .5f), .06f, kSafety, 6);
            k.slab(K::Enamel, x + s * .3f - .2f, x + s * .3f + .2f, 1.0f, 1.7f, z - .2f, z + .2f, ink::white, fAll); }
        k.slab(k.glow(), x - .2f, x + .2f, 6.14f, 6.19f, -3, 3, kCool, fAll); h.street(x, 5.9f, 0, kCool, 160, 13); }
    lorry(h.in(-4.0f, 0, -.6f), Load::Tank, ink::white, ink::red, "SALTWATER");
    lorry(h.in(4.0f, 0, .8f, 2), Load::Tank, ink::red, ink::white, "SALTWATER");
}
} // namespace

void tankFarm(Sheets& s) {
    const Vec3 white(.60f, .60f, .57f), cream(.58f, .53f, .40f), green(.34f, .44f, .38f);
    // Two rows of four, each row in its own walls; the rack between them.
    bund(s, 1998, 2168, 1812, 1850, 2005); bund(s, 1998, 2168, 1866, 1904, 2005);
    struct T { float x, z, r, high; Vec3 col; const char* mark; bool open; };
    const T all[] = { { 2020, 1831, 14.0f, 11.4f, white, "11", true }, { 2061, 1831, 14.5f, 13.2f, white, "12", false }, {
            2103, 1831, 13.0f, 10.8f, cream, "14", false }, { 2146, 1831, 15.0f, 13.2f, white, "15", false },
                      { 2019, 1885, 13.0f, 12.0f, cream, "21", false }, { 2060, 1885, 15.0f, 10.8f, green, "22", false }, {
                          2103, 1885, 14.5f, 13.8f, white, "23", false }, { 2146, 1885, 14.0f, 11.4f, white, "24", false } };
    for (const T& q : all) tank(at(s, q.x, q.z), q.r, q.high, q.col, q.mark, q.open, seedAt(q.x, q.z, 51));
    place(s.out, NyUse::Look, Vec3(2020, 11.6f, 1836), "Tank 11: the ferries, the runway, the towers");
    rack(s, 1992, 2208, 1858, 88);
    for (const T& q : all) { const bool n = q.z > 1858;
        riser(s, q.x + 4, n ? q.z - q.r + .6f : q.z + q.r - .6f, n ? 1859.2f : 1856.8f, n ? Vec3(.42f, .10f, .07f) : Vec3(.16f, .32f, .20f)); }
    pumpHouse(at(s, 2193, 1840));
    loadingBay(at(s, 2212, 1812, 1)); gasHolder(at(s, 2252, 1888)); flare(at(s, 2012, 1962));
    // Small upright tanks and drums by the water; long ones on saddles.
    for (int i = 0; i < 5; ++i) { Hand h = at(s, 2050 + 11.0f * (float)i, 1938);
        h.trim.turnedOn(K::Metal, 0, 0, 0, { { 2.6f, 0 }, { 2.6f, 9 }, { 1.2f, 10.2f }, { 0, 10.4f } }, i % 2 ? cream : white, 14);
        roundSolid(h, 0, 0, 2.6f, 0, 9.5f, Surface::Metal); ladder(h.kit, 0, 2.75f, .3f, 9.5f, ink::steel, 1, true);
        if (i) h.trim.pipe(K::Metal, Vec3(-11, 9.0f, 0), Vec3(0, 9.0f, 0), .12f, kPipeGrey, 6); }
    for (int i = 0; i < 4; ++i) { Hand h = at(s, 2126 + 6.0f * (float)i, 1938);
        h.trim.pipe(K::Metal, Vec3(0, 2.6f, -6), Vec3(0, 2.6f, 6), 1.6f, white, 14);
        for (float z : { -6.0f, 6.0f }) h.trim.ball(K::Metal, 0, 2.6f, z, 1.6f, 1.6f, .7f, white, 6, 14);
        for (float z : { -4.0f, 4.0f }) h.trim.slab(K::Pavement, -1.3f, 1.3f, 0, 1.6f, z - .3f, z + .3f, kConcrete);
        h.solid(-1.5f, 1.5f, 0, 4.1f, -6.5f, 6.5f, Surface::Metal); }
    uint32_t seed = 990;
    for (int i = 0; i < 3; ++i) { Hand h = at(s, 2182 + 9.0f * (float)i, 1930);
        for (int q = 0; q < 18; ++q) barrelDrum(h.kit, -2.0f + .68f * (float)(q % 6), q < 12 || rnd(seed) < .5f ? 0.0f : 0.0f,
            -.7f + .68f * (float)(q / 6), rnd(seed) < .4f ? ink::blue : rnd(seed) < .5f ? ink::red : kRust);
        h.solid(-2.3f, 1.7f, 0, .9f, -1, 1, Surface::Metal); }
    // Wire along the west side and the yard's road, with a gate standing open.
    { Hand h = at(s, 1981.5f, 1850, 3); mesh(h, -50, -8, 0, 2.6f, kPipeGrey, true); mesh(h, 2, 30, 0, 2.6f, kPipeGrey, true);
        board(h.trim, "SALTWATER FUELS", 15, 2.0f, .06f, 9, 1.5f, ink::white, ink::red, "NO SMOKING - NOT EVEN YOU");
        h.kit.slab(K::Moulded, 3.0f, 5.2f, .0f, 2.6f, -4.4f, -2.2f, ink::white * .8f);
        h.kit.face(h.kit.of(K::Metal), 3.3f, 4.9f, 1.1f, 2.1f, -2.18f, kPane);
        h.kit.slab(K::Moulded, 2.8f, 5.4f, 2.6f, 2.75f, -4.6f, -2.0f, ink::red, fAll); h.solid(3.0f, 5.2f, 0, 2.7f, -4.4f, -2.2f);
        h.look(6.4f, 0, 1.2f, "Saltwater Fuels: no smoking, not even you"); }
}

void cementWorks(Sheets& s) {
    Hand h = at(s, 2380, 1850); Pen &b = h.bulk, &t = h.trim, &k = h.kit; const Vec3 grey(.47f, .46f, .44f), dust(.40f, .39f, .37f);
    // Eight silos poured as one, a long house on top of them, the elevator tower at the end.
    for (int i = 0; i < 8; ++i) { const float x = -16.5f + 11.0f * (float)(i % 4), z = i < 4 ? -5.4f : 5.4f;
        b.turnedOn(K::Pavement, x, 0, z, { { 5.5f, 0 }, { 5.5f, 27 }, { 5.3f, 27.4f }, { 0, 27.4f } }, grey * (1 + .03f * (float)(i % 3)), 20);
        for (int j = 0; j < 7; ++j) t.turnedOn(K::Pavement, x, 3.5f * (float)(j + 1), z, { { 5.51f, 0 }, { 5.54f, .03f }, { 5.51f, .06f } }, dust,
            20); }
    h.solid(-21.4f, 21.4f, 0, 27.4f, -10, 10, Surface::Concrete); b.slab(K::Brushed, -21, 21, 27.4f, 31.5f, -4, 4, kSteel * 1.1f);
    h.solid(-21, 21, 27.4f, 31.6f, -4, 4, Surface::Metal);
    for (int i = 0; i < 14; ++i) for (float q : { 1.0f, -1.0f }) t.face(t.of(K::Metal), -19.6f + 2.9f * (float)i, -18.2f + 2.9f * (float)i, 29,
        30.6f, q * 4.02f, kPane, q); 
    for (int q : { 0, 2 }) { Pen f = t.in(0, 0, 0, q); const char* w[4] = { "GRAN", "ITE &", "SONS", "CEMENT" };
        for (int i = 0; i < 4; ++i) letters(f, w[i], 16.5f - 11.0f * (float)i, 21.5f, 10.93f, 2.8f, 7.0f, ink::red * .75f, .2f); }
    b.slab(K::Pavement, 21.4f, 28.5f, 0, 39, -4.5f, 4.5f, grey * .93f); h.solid(21.4f, 28.5f, 0, 39, -4.5f, 4.5f, Surface::Concrete);
    for (int i = 0; i < 9; ++i) { t.face(t.of(K::Metal), 24.0f, 26.0f, 4 + 3.8f * (float)i, 5.6f + 3.8f * (float)i, 4.52f, kPane);
        t.face(t.of(K::Metal), 24.0f, 26.0f, 4 + 3.8f * (float)i, 5.6f + 3.8f * (float)i, -4.52f, kPane, -1);
    } t.slab(t.glow(), 24.8f, 25.2f, 39.0f, 39.5f, -.2f, .2f, ink::red * 1.6f, fAll);
    // The gallery that carries stone up from the heaps, on legs that get longer.
    const Vec3 a(66, 2.5f, 0), e(28.4f, 34, 0); const int n = 10;
    for (int i = 0; i < n; ++i) {
        const Vec3 u = lerp(a, e, (float)i / n), v = lerp(a, e, (float)(i + 1) / n), y(0, 2.3f, 0);
        for (float q : { -1.0f, 1.0f }) { const Vec3 w(0, 0, q * 1.3f);
            b.sheet(b.of(K::Brushed), Vec3(0, 0, q), u + w, v + w, v + w + y, u + w + y, kSteel * (i & 1 ? 1.0f : .93f));
            t.sheet(t.of(K::Metal), Vec3(0, 0, q), lerp(u, v, .3f) + w * 1.01f + kUp * 1.1f, lerp(u, v, .7f) + w * 1.01f + kUp * 1.1f,
                lerp(u, v, .7f) + w * 1.01f + kUp * 1.8f, lerp(u, v, .3f) + w * 1.01f + kUp * 1.8f, kPane); }
        const Vec3 l(0, 0, 1.3f); b.sheet(b.of(K::Brushed), kUp, u + y - l, v + y - l, v + y + l, u + y + l, kSteel * .8f);
        b.sheet(b.of(K::Brushed), -kUp, u - l, v - l, v + l, u + l, kSteel * .5f);
        if (i % 3 == 1) { for (float q : { -2.0f, 2.0f }) b.pipe(K::Brushed, Vec3(u.x, 0, q), Vec3(u.x, u.y, q * .6f), .16f, kSteel, 5);
            for (int j = 0; j < (int)(u.y / 3.4f); ++j) t.pipe(K::Metal, Vec3(u.x, 3.4f * (float)j, j & 1 ? 1.7f : -1.7f),
                Vec3(u.x, 3.4f * (float)(j + 1), j & 1 ? -1.6f : 1.6f), .06f, kSteel, 4);
            h.solid(u.x - .2f, u.x + .2f, 0, u.y, -2.0f, 2.0f, Surface::Metal); }
    }
    // Heaps of sand and stone in stalls of heavy blocks; the hopper the belt starts from.
    static const Vec3 heap[4] = { { .52f, .43f, .28f }, { .36f, .35f, .34f }, { .44f, .30f, .22f }, { .55f, .53f, .50f } };
    for (int i = 0; i < 4; ++i) { const float x = 46 + 13.0f * (float)i, z = -32;
        nymesh::heap(t.of(K::Pavement), h.at(x, 0, z + 1), Vec3(5.4f, 4.2f, 5.2f), 60u + (uint32_t)i, heap[i]);
        h.solid(x - 3.6f, x + 3.6f, 0, 2.4f, z - 3, z + 4, Surface::Dirt); t.slab(K::Pavement, x - 6.8f, x - 6.2f, 0, 3, z - 6, z + 7, kConcrete);
        h.solid(x - 6.8f, x - 6.2f, 0, 3, z - 6, z + 7, Surface::Concrete); }
    t.slab(K::Pavement, 39.8f, 92, 0, 3, -38.6f, -38, kConcrete); h.solid(39.8f, 92, 0, 3, -38.6f, -38, Surface::Concrete);
    for (float q : { -1.0f, 1.0f }) {
        t.sheet(t.of(K::Metal), Vec3(0, .5f, q), Vec3(63, 5.2f, q * 3), Vec3(70, 5.2f, q * 3), Vec3(67.5f, 2.2f, q * .9f), Vec3(65, 2.2f, q * .9f),
            kSafety * .8f, true);
        t.sheet(t.of(K::Metal), Vec3(q, .5f, 0), Vec3(66.5f + q * 3.5f, 5.2f, -3), Vec3(66.5f + q * 3.5f, 5.2f, 3),
            Vec3(66.25f + q * 1.25f, 2.2f, .9f), Vec3(66.25f + q * 1.25f, 2.2f, -.9f), kSafety * .75f, true);
        for (float x : { 63.2f, 69.8f }) t.pipe(K::Brushed, Vec3(x, 0, q * 2.8f), Vec3(x, 5.2f, q * 2.8f), .12f, kSteel, 5);
    } h.solid(63, 70, 0, 5.2f, -3, 3, Surface::Metal);
    // Mixers under the silos' spouts, one being hosed down; the office; the way out over a scale.
    for (int i = 0; i < 4; ++i) lorry(h.in(-16.5f + 11.0f * (float)i, 0, i == 2 ? 20.0f : 17.0f, i & 1 ? 2 : 0), Load::Mixer,
        i & 1 ? ink::white : ink::red * .85f, i & 1 ? ink::red * .85f : grey * 1.2f, "GRANITE & SONS");
    for (int i = 0; i < 4; ++i) { const float x = -16.5f + 11.0f * (float)i;
        t.pipe(t.of(K::Brushed), Vec3(x, 5.4f, 10.5f), Vec3(x, 4.2f, 13.6f), .8f, .35f, kSteel, 8); h.street(x, 6, 11.4f, kCool, 170, 14); }
    Hand o = at(s, 2352, 1888, 2); o.bulk.slab(K::Brick, -8, 8, 0, 6.6f, -4, 4, Vec3(.42f, .36f, .28f)); o.solid(-8, 8, 0, 6.6f, -4, 4);
    o.trim.slab(K::BoardConcrete, -8.1f, 8.1f, 6.6f, 7.0f, -4.1f, 4.1f, kConcrete, fAll);
    for (float y : { 1.0f, 4.1f }) for (int i = 0; i < 6; ++i) { const float x = -6.6f + 2.64f * (float)i;
        if (y < 2 && i == 3) { o.trim.slab(K::SignBoard, x - .55f, x + .55f, 0, 2.3f, 4, 4.06f, ink::red * .7f, fAll & ~fB); continue;
        } for (float q : { 1.0f, -1.0f }) o.trim.face(o.trim.of(K::Metal), x - .7f, x + .7f, y, y + 1.4f, q * 4.02f, kPane, q);
        o.kit.slab(K::Stone, x - .8f, x + .8f, y - .14f, y, 4, 4.12f, kLime, fAll & ~fB); }
    letters(o.trim, "GRANITE & SONS", 0, 3.35f, 4.03f, .6f, 9, ink::cream); parked(o, 6, 7.5f, HALF_PI, nystreet::Car::Pickup, ink::white * .9f);
    parked(o, -5, 7.5f, -HALF_PI, nystreet::Car::Saloon, Vec3(.10f, .14f, .26f));
    o.look(.9f, 0, 5.4f, "Granite & Sons. The sons left; the granite stayed");
    for (int i = 0; i < 3; ++i) {
        lorry(at(s, 2440 + 6.0f * (float)i, 1910, i & 1 ? 2 : 0), i == 1 ? Load::Tank : Load::Mixer, i == 1 ? ink::red : ink::white,
            ink::cream * .8f, i == 1 ? "SALTWATER" : "GRANITE & SONS"); }
    for (int i = 0; i < 6; ++i) puddle(k, -22 + 8.0f * (float)i, 14.5f + 5 * std::sin((float)i * 2), 1.4f, 700u + (uint32_t)i, .05f);
    { Hand f = at(s, 2380, 1811);
        for (int i = 0; i < 12; ++i) at(s, 2324.0f + 12.0f * (float)i, 1811).trim.slab(K::Pavement, -6, 5.7f, 0, 2.4f, -.1f, .1f,
            kConcrete * (i & 1 ? .9f : .97f)); f.solid(-62, 82, 0, 2.4f, -.1f, .1f, Surface::Concrete);
        letters(f.trim, "WE LAID THE KERB YOU TRIP ON", 0, 1.35f, .115f, .9f, 40, ink::cream * .8f); }
}

// What is left of the approach nobody finished: a tower of dressed stone in the shallows
// with its arch bricked up, and the truss resting on its lip.
void abutment(Sheets& s) {
    Hand h = at(s, 1938.5f, 1850); Pen &b = h.bulk, &t = h.trim, &k = h.kit; const float w = 14, d = 13; uint32_t seed = 1929;
    b.slab(K::Stone, -w - 2.5f, w + 2.5f, -7, 2.2f, -d - 3, d + 3, kStone * .82f, fStand); h.solid(-w - 2.5f, w + 2.5f, -7, 2.2f, -d - 3, d + 3);
    b.slab(K::Stone, -w - 1.2f, w + 1.2f, 2.2f, 5.0f, -d - 1.5f, d + 1.5f, kStone * .9f, fStand);
    h.solid(-w - 1.2f, w + 1.2f, 2.2f, 5.0f, -d - 1.5f, d + 1.5f);
    b.slab(K::Stone, -w, w, 5.0f, 27.6f, -d, d, kStone, fStand); h.solid(-w, w, 5.0f, 27.6f, -d, d);
    b.slab(K::Stone, -w - .6f, w + .6f, 27.6f, 28.5f, -d - .6f, d + .6f, kLime * .8f, fAll);
    b.slab(K::Stone, -w - 1.6f, w + 1.2f, 28.5f, 29.9f, -d - 1.2f, d + 1.2f, kStone, fAll);
    h.solid(-w - 1.6f, w + 1.2f, 27.6f, 29.9f, -d - 1.2f, d + 1.2f);
    // corbels
    for (float q : { -1.0f, 1.0f }) for (int i = 0; i < 14; ++i) { const float u = -w + .9f + 2.02f * (float)i;
        t.slab(K::Stone, u - .3f, u + .3f, 26.5f, 27.6f, q > 0 ? d : -d - .55f, q > 0 ? d + .55f : -d, kLime * .75f, fAll); }
    // Every other stone of the corners stands out; string courses; a blind arch on each long side.
    for (int i = 0; i < 16; ++i) for (float q : { -1.0f, 1.0f }) for (float e : { -1.0f, 1.0f }) {
        const float l = i & 1 ? 1.5f : 2.3f, y = 5.05f + 1.4f * (float)i, o = .10f;
        t.slab(K::Stone, q > 0 ? w - l : -w - o, q > 0 ? w + o : -w + l, y, y + 1.28f, e > 0 ? d - (i & 1 ? 2.3f : 1.5f) : -d - o,
            e > 0 ? d + o : -d + (i & 1 ? 2.3f : 1.5f), kStone * pick(seed, .86f, 1.12f), fAll); }
    for (float q : { 1.0f, -1.0f }) {
        Pen f = t.in(0, 0, 0, q > 0 ? 0 : 2); const Way arch{ -5, 5, 6.5f, 22, 5, 1 };
        wallAt(f, -w + 2.4f, w - 2.4f, 5.0f, 25.5f, d, d + .3f, { arch }, { K::Stone, kStone * 1.07f }, { K::Stone, kStone }, Surface::Stone,
            false); f.face(f.of(K::Brick), -5.2f, 5.2f, 6.4f, 22.2f, d + .02f, Vec3(.30f, .16f, .12f));
        for (int i = 0; i < 40; ++i) { const float x = pick(seed, -4.6f, 4.2f), y = 6.8f + .4f * (float)dice(seed, 26);
            f.face(f.of(K::Brick), x, x + .9f, y, y + .36f, d + .03f + .0006f * (float)i, Vec3(.30f, .16f, .12f) * pick(seed, .75f, 1.3f)); }
        for (int i = 0; i < 11; ++i) for (int j = 0; j < 9; ++j) if (rnd(seed) < .25f) {
            const float x = -w + 2.6f + .8f * (float)i * (i < 6 ? 1.0f : 1.0f) + (i > 5 ? 14.0f : 0), y = 5.3f + 2.2f * (float)j;
            if (x < -5.4f || (x > 5.4f && x < 10.2f)) f.face(f.of(K::Stone), x, x + 1.4f, y, y + .9f, d + .31f + .0004f * (float)(i + 11 * j),
                kStone * pick(seed, .8f, 1.25f)); }
        // Ivy up one corner; what a climber with a tin of paint had to say.
        for (int i = 0; i < 46; ++i) { const float y = 5 + 17 * rnd(seed) * rnd(seed), x = 11.6f - pick(seed, 0, 3.2f) * (1 - (y - 5) / 18);
            f.ball(K::Grass, x, y, d + .12f, pick(seed, .4f, .9f), pick(seed, .35f, .8f), .22f, kHedge * pick(seed, .5f, .9f), 3, 6); }
        if (q > 0) letters(f, "ALMOST", 0, 24.0f, d + .33f, 1.3f, 9, ink::cream * .8f, .2f);
    }
    // Above the truss: two gate towers and the wall between them, its opening stopped with brick.
    for (float q : { -1.0f, 1.0f }) { const float z = q * 10.4f; b.slab(K::Stone, -4.5f, 10, 29.9f, 50, z - 3, z + 3, kStone, fStand);
        h.solid(-4.5f, 10, 29.9f, 50, z - 3, z + 3); b.slab(K::Stone, -5.0f, 10.5f, 50, 51, z - 3.5f, z + 3.5f, kLime * .8f, fAll);
        b.slab(K::Stone, -4.2f, 9.7f, 51, 52.6f, z - 2.7f, z + 2.7f, kStone * .9f, fStand);
        for (int i = 0; i < 4; ++i) for (float e : { -1.0f, 1.0f }) t.slab(K::Stone, -4.6f + 4.1f * (float)i, -2.6f + 4.1f * (float)i, 52.6f,
            53.9f, z + e * 2.4f - .5f, z + e * 2.4f + .5f, kStone, fStand);
        Pen f = t.in(-4.5f, 0, z, 3); for (float y : { 35.0f, 42.0f }) { f.face(f.of(K::Moulded), -.45f, .45f, y, y + 3.2f, .02f, ink::black * 2);
            f.slab(K::Stone, -.75f, .75f, y - .3f, y, 0, .2f, kLime * .8f, fAll & ~fB);
            f.slab(K::Stone, -.75f, .75f, y + 3.2f, y + 3.6f, 0, .2f, kLime * .8f, fAll & ~fB); } }
    { Hand f = h.in(-2.5f, 0, 0, 3);
        wallAt(f.bulk, -7.4f, 7.4f, 29.9f, 48, -3, 0, { { -5.6f, 5.6f, 29.9f, 45, 5.6f, 1 } }, { K::Stone, kStone * .95f }, { K::Stone,
                kStone * .95f }, Surface::Stone, false);
        f.bulk.face(f.bulk.of(K::Brick), -5.8f, 5.8f, 29.9f, 45.2f, -1.2f, Vec3(.32f, .17f, .13f));
        f.bulk.face(f.bulk.of(K::Brick), -5.8f, 5.8f, 29.9f, 45.2f, -1.8f, Vec3(.32f, .17f, .13f), -1); f.solid(-7.4f, 7.4f, 29.9f, 48, -3, 0);
        f.trim.slab(K::Stone, -7.4f, 7.4f, 48, 48.8f, -3.3f, .3f, kLime * .8f, fAll);
        letters(f.trim, "19  THE OTHER HALF TO FOLLOW  31", 0, 46.6f, .02f, .8f, 13, ink::cream * .7f, .2f); }
    // Iron shoes the truss sits in, a door at the foot that nobody has the key to, a lamp for boats.
    for (float z : { -11.2f, 11.2f }) { t.slab(K::Ironwork, -15.4f, -9.5f, 29.9f, 30.6f, z - .9f, z + .9f, ink::iron, fAll);
        t.slab(K::Metal, -14.6f, -10.3f, 30.6f, 31.1f, z - .6f, z + .6f, kRust, fAll); }
    Hand g = h.in(w, 0, 0, 1); g.kit.slab(K::Metal, -.7f, .7f, 5.0f, 7.4f, 0, .1f, kRust, fAll & ~fB);
    g.kit.slab(K::Stone, -1.0f, 1.0f, 7.4f, 7.8f, 0, .25f, kLime * .8f, fAll & ~fB);
    for (int i = 0; i < 25; ++i) { const float y = 5.0f - .20f * (float)i, o = 1.2f + .30f * (float)i;      // down to the grass
        g.kit.slab(K::Stone, -1.2f, 1.2f, 0, y, o, o + .30f, kStone * (i & 1 ? .87f : .93f), fStand);
        g.solid(-1.2f, 1.2f, 0, y, o - .05f, o + .30f); }
    k.slab(k.glow(), -w - 1.5f, -w - 1.2f, 27.0f, 27.4f, -.2f, .2f, ink::red * 1.5f, fAll);
    g.look(0, 5.0f, .9f, "The Far Crossing, begun 1929. The other half to follow");
}
}}} // namespace pm::queenspart::works
