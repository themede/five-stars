// NyWagonCycles.cpp - two wheels and three, and whoever rides them.
//
// Frames are tubes, bodies are small shells moved off the middle, riders are Figures.
// Whoever pedals has the legs apart from the body: poseWagon() bends them to the
// cranks. The front fork and its wheel turn together because both hang on the steering
// axis' foot; the few centimetres of trail are not worth a joint of their own.
#include "NyWagonKit.h"
#include <cmath>

namespace pm {
namespace nywagon {
using namespace nymesh;

namespace {
// Something with a paunch: rings along z, for tanks, seats, fairings and mudguards.
struct Slice { float z, y, x, h; };                       // centre height, half width, half height
void bulge(Kit& k, SimpleMeshData& m, const std::vector<Slice>& s, const Vec3& col) {
    const int n = k.fine ? 12 : 5;
    auto on = [&](size_t i, int j) {
        const float a = TWO_PI * (float)j / (float)n;
        return Vec3(std::sin(a) * s[i].x, s[i].y + std::cos(a) * s[i].h, s[i].z);
    };
    for (size_t i = 0; i + 1 < s.size(); ++i)
        for (int j = 0; j < n; ++j) {
            const Vec3 a = on(i, j), b = on(i, j + 1), c = on(i + 1, j + 1), d = on(i + 1, j);
            facing(m, (a + b + c + d) * .25f - Vec3(0, .5f * (s[i].y + s[i + 1].y), .5f * (s[i].z + s[i + 1].z)), a, b, c, d, col);
        }
    for (int e = 0; e < 2; ++e) {
        const size_t i = e ? s.size() - 1 : 0;
        const float f = s[i].z > s[e ? 0 : s.size() - 1].z ? 1.0f : -1.0f;
        for (int j = 0; j < n; ++j) tri(m, Vec3(0, 0, f), Vec3(0, s[i].y, s[i].z), on(i, j), on(i, j + 1), col);
    }
}
// A strip over a wheel.
void mudguard(Kit& k, const Vec3& hub, float r, float wide, float from, float to, const Vec3& col) {
    const int n = k.fine ? 9 : 3;
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(from, to, (float)i / (float)n), b = lerpf(from, to, (float)(i + 1) / (float)n);
        const Vec3 u(0, std::sin(a), std::cos(a)), v(0, std::sin(b), std::cos(b)), w(wide, 0, 0);
        facing(k.metal(), u + v, hub + u * r - w, hub + v * r - w, hub + v * r + w, hub + u * r + w, col);
        facing(k.metal(), -(u + v), hub + u * (r - .012f) - w, hub + v * (r - .012f) - w, hub + v * (r - .012f) + w, hub + u * (r - .012f) + w, col * .6f);
    }
}
void tube(Kit& k, const Vec3& a, const Vec3& b, float r, const Vec3& col) { if (k.fine) rod(k.metal(), a, b, r, r, col, 8); else beam(k.metal(), a, b, .9f * r, col); }

struct Kin { Vec3 coat, trousers, skin, hat; };
Kin kin(int look) {
    static const Kin k[wagon::kLooks] = { { ink::dark, ink::navy, ink::skin, ink::red }, { Vec3(.34f, .20f, .10f), ink::dark, ink::skinDark, ink::white },
                                          { Vec3(.16f, .25f, .22f), Vec3(.20f, .19f, .16f), ink::skin * .8f, ink::dark } };
    return k[look];
}
// A bicycle's frame and cranks, shared by the courier's and the front of the pedicab.
struct Frame { Vec3 seat, head, crank, rear, front; float wheel; };
void bicycle(Kit& k, const Frame& f, const Vec3& col, bool rearStays) {
    const float r = .017f;
    const Vec3 headLow = f.head - Vec3(0, .13f, -.035f), seatLow = lerp(f.crank, f.seat, .80f);
    tube(k, f.crank, f.seat, r, col);
    tube(k, seatLow, f.head, r, col);
    tube(k, f.crank, headLow, r * 1.25f, col);
    tube(k, f.head + Vec3(0, .05f, -.012f), headLow, r * 1.3f, col);
    if (rearStays) for (float e : { -1.0f, 1.0f }) {
        tube(k, f.crank + Vec3(e * .035f, 0, 0), f.rear + Vec3(e * .06f, 0, 0), .010f, col);
        tube(k, seatLow, f.rear + Vec3(e * .06f, 0, 0), .009f, col);
    }
    bulge(k, k.cloth(), { { f.seat.z + .15f, f.seat.y + .03f, .022f, .020f }, { f.seat.z, f.seat.y + .035f, .045f, .026f }, { f.seat.z - .11f, f.seat.y + .045f, .078f, .028f }, { f.seat.z - .15f, f.seat.y + .045f, .055f, .020f } }, ink::black);
    k.turned(f.crank + Vec3(.045f, 0, 0), { { 0, -.006f }, { .095f, -.006f }, { .095f, .006f }, { 0, .006f } }, ink::silver, k.fine ? 18 : 6);
    if (rearStays) for (float dy : { -.094f, .094f }) k.bar(f.crank + Vec3(.045f, dy, 0), f.rear + Vec3(.045f, dy * .38f, 0), .005f, ink::dark);
}
// Fork, bars and what is on them, about the steering axis at the hub's z.
void forkPiece(Maker& m, const Frame& f, const Vec3& col, float barHalf, float barY, float barBack, bool drop) {
    WagonPiece& p = m.piece(WagonMove::Fork, [&](Kit& k) {
        const Vec3 o = Vec3(0, 0, -f.front.z), top = f.head + o - Vec3(0, .13f, -.035f), hub = f.front + o;
        for (float e : { -1.0f, 1.0f }) { tube(k, top + Vec3(e * .045f, 0, .01f), hub + Vec3(e * .05f, 0, 0), .011f, col); tube(k, top, top + Vec3(e * .045f, 0, .01f), .012f, col); }
        const Vec3 stem(0, barY, f.head.z - f.front.z + .03f);
        tube(k, f.head + o, stem, .013f, ink::dark);
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 out(e * barHalf, barY + (drop ? .0f : .03f), stem.z - barBack);
            tube(k, stem, out, .012f, ink::dark);
            if (drop) { tube(k, out, out + Vec3(0, -.01f, .10f), .012f, ink::black); tube(k, out + Vec3(0, -.01f, .10f), out + Vec3(0, -.12f, .03f), .012f, ink::black); }
            else tube(k, out, out + Vec3(e * .03f, 0, -.09f), .016f, ink::black);
        }
        k.box(0, barY - .06f, stem.z + .06f, .035f, .03f, .03f, ink::black);
    }, 160.0f);
    p.at = { { Vec3(0, 0, f.front.z) } };
}
} // namespace

void motorcycle(Maker& m) {
    static const Vec3 paint[] = { Vec3(.50f, .06f, .05f), Vec3(.09f, .13f, .20f), Vec3(.56f, .34f, .06f) };
    const Vec3 col = paint[m.look];
    const Kin who = kin(m.look);
    const float zf = m.size.front, zr = m.size.rear, r = m.size.wheel;
    m.body([&](Kit& k) {
        // Engine, frame, exhaust.
        k.soft(Vec3(0, .42f, .06f), Vec3(.155f, .15f, .22f), .07f, ink::grey);
        if (k.fine) for (int i = 0; i < 5; ++i) block(k.metal(), Vec3(0, .60f + .032f * (float)i, .13f + .012f * (float)i), Vec3(.135f, 0, 0), Vec3(0, .008f, 0), Vec3(0, 0, .13f), ink::silver);
        for (float e : { -1.0f, 1.0f }) {
            tube(k, Vec3(e * .10f, .88f, .42f), Vec3(e * .16f, .42f, -.20f), .022f, ink::black);
            tube(k, Vec3(e * .12f, .42f, -.18f), Vec3(e * .12f, r, zr), .024f, ink::black);
            tube(k, Vec3(e * .14f, .72f, -.44f), Vec3(e * .15f, r + .02f, zr + .02f), .020f, ink::chrome);
        }
        tube(k, Vec3(.10f, .55f, .26f), Vec3(.17f, .27f, .22f), .024f, ink::chrome);
        tube(k, Vec3(.17f, .27f, .22f), Vec3(.17f, .27f, -.30f), .026f, ink::chrome);
        rod(k.metal(), Vec3(.18f, .28f, -.28f), Vec3(.21f, .40f, -.92f), .040f, .055f, ink::chrome, k.fine ? 12 : 5);
        // Tank, seat, tail; the headlamp cowl is on the body, for it hardly turns.
        bulge(k, k.metal(), { { .47f, .90f, .06f, .05f }, { .38f, .92f, .135f, .105f }, { .18f, .92f, .165f, .125f }, { -.02f, .87f, .125f, .09f }, { -.10f, .84f, .08f, .05f } }, col);
        bulge(k, k.cloth(), { { -.02f, .84f, .08f, .035f }, { -.20f, .81f, .135f, .045f }, { -.46f, .84f, .140f, .045f }, { -.56f, .90f, .115f, .05f }, { -.86f, .92f, .10f, .04f }, { -.92f, .92f, .06f, .025f } }, ink::black);
        bulge(k, k.metal(), { { -.40f, .77f, .10f, .04f }, { -.74f, .85f, .10f, .05f }, { -1.02f, .92f, .055f, .035f } }, col);
        mudguard(k, Vec3(0, r, zr), r + .05f, .085f, 1.3f, 2.9f, ink::black);
        k.box(.0f, .62f, -1.06f, .10f, .065f, .006f, Vec3(.60f, .48f, .16f));
        tube(k, Vec3(0, .92f, -.96f), Vec3(0, .66f, -1.05f), .015f, ink::black);
        Figure f;
        f.hip = Vec3(0, .93f, -.26f); f.chest = Vec3(0, 1.31f, -.02f); f.head = Vec3(0, 1.53f, .10f);
        f.hand[0] = Vec3(-.34f, 1.06f, .40f); f.hand[1] = Vec3(.34f, 1.06f, .40f);
        f.foot[0] = Vec3(-.21f, .40f, -.16f); f.foot[1] = Vec3(.23f, .40f, -.16f);
        f.coat = who.coat; f.trousers = who.trousers; f.skin = who.skin; f.hat = m.look == 1 ? ink::white : col; f.hatKind = 1; f.girth = 1.08f;
        WagonSitter sits; sits.steers = true; sits.forkZ = zf;
        m.person(k, f, sits);
    });
    WagonPiece& fork = m.piece(WagonMove::Fork, [&](Kit& k) {
        for (float e : { -1.0f, 1.0f }) {
            tube(k, Vec3(e * .10f, r, 0), Vec3(e * .10f, .62f, -.13f), .030f, ink::grey);
            tube(k, Vec3(e * .10f, .62f, -.13f), Vec3(e * .10f, 1.00f, -.29f), .022f, ink::chrome);
            tube(k, Vec3(e * .05f, 1.03f, -.29f), Vec3(e * .30f, 1.08f, -.31f), .013f, ink::chrome);
            tube(k, Vec3(e * .28f, 1.075f, -.31f), Vec3(e * .40f, 1.06f, -.37f), .018f, ink::black);
            tube(k, Vec3(e * .24f, 1.08f, -.30f), Vec3(e * .34f, 1.24f, -.30f), .007f, ink::black);
            bulge(k, k.metal(), { { -.285f, 1.26f, .06f, .035f }, { -.33f, 1.26f, .055f, .03f } }, ink::black);
        }
        rod(k.metal(), Vec3(0, .90f, -.20f), Vec3(0, .90f, -.06f), .06f, .105f, ink::chrome, 14);
        mudguard(k, Vec3(0, r, 0), r + .035f, .065f, .7f, 2.4f, col);
        k.box(0, 1.03f, -.24f, .07f, .03f, .03f, ink::black);
    }, 160.0f);
    fork.at = { { Vec3(0, 0, zf) } };
    m.wheels({ zf }, 0, .115f, Hub::Spoked, WagonMove::Steer);
    m.wheels({ zr }, 0, .165f, Hub::Spoked, WagonMove::Roll);
    m.lights({ 0, .90f, zf - .055f, 0, .92f, -1.03f, .085f, .085f, true });
}

void scooter(Maker& m) {
    static const Vec3 paint[] = { Vec3(.36f, .52f, .48f), ink::cream, Vec3(.50f, .09f, .07f) };
    const Vec3 col = paint[m.look];
    const Kin who = kin((m.look + 1) % wagon::kLooks);
    const float zf = m.size.front, zr = m.size.rear, r = m.size.wheel;
    m.body([&](Kit& k) {
        // The shield curves back into a flat floor; the tail is a fat drop under the seat.
        SimpleMeshData& b = k.metal();
        const P2 line[] = { { .47f, .98f }, { .50f, .74f }, { .47f, .46f }, { .40f, .30f }, { .22f, .245f }, { -.14f, .245f }, { -.22f, .34f } };
        const float half[] = { .13f, .215f, .235f, .20f, .175f, .175f, .16f };
        for (int i = 0; i + 1 < 7; ++i) {
            const Vec3 a(half[i], line[i].y, line[i].z), c(half[i + 1], line[i + 1].y, line[i + 1].z), ma(-a.x, a.y, a.z), mc(-c.x, c.y, c.z);
            const Vec3 out = i < 4 ? Vec3(0, -.2f, 1) : i < 5 ? Vec3(0, -1, 0) : Vec3(0, -1, -.4f), in = normalize(out) * -.03f;
            facing(b, out, ma, a, c, mc, col);
            facing(b, -out, ma + in, a + in, c + in, mc + in, i < 3 ? col * .85f : ink::dark);
            for (float e : { -1.0f, 1.0f }) facing(b, Vec3(e, 0, 0), Vec3(e * a.x, a.y, a.z), Vec3(e * c.x, c.y, c.z), Vec3(e * c.x, c.y, c.z) + in, Vec3(e * a.x, a.y, a.z) + in, ink::chrome);
        }
        bulge(k, b, { { -.10f, .52f, .10f, .16f }, { -.24f, .50f, .185f, .20f }, { -.46f, .49f, .225f, .21f }, { -.70f, .50f, .185f, .185f }, { -.86f, .54f, .09f, .10f }, { -.90f, .55f, .04f, .04f } }, col);
        bulge(k, k.cloth(), { { -.02f, .735f, .09f, .03f }, { -.18f, .755f, .145f, .045f }, { -.42f, .770f, .150f, .045f }, { -.62f, .775f, .135f, .04f }, { -.70f, .775f, .08f, .025f } }, m.look == 1 ? ink::leather : ink::black);
        if (m.look != 2) {                                  // the box dinner comes in
            k.soft(Vec3(0, 1.02f, -.80f), Vec3(.225f, .215f, .20f), .03f, m.look ? ink::red : ink::green);
            k.box(0, 1.245f, -.80f, .235f, .012f, .21f, ink::dark);
            k.letters(Vec3(0, 1.04f, -1.008f), Vec3(1, 0, 0), Vec3(0, 1, 0), .10f, m.look ? "PIZZA" : "WOK", ink::white);
            for (float e : { -1.0f, 1.0f }) k.letters(Vec3(e * .232f, 1.04f, -.80f), Vec3(0, 0, e), Vec3(0, 1, 0), .09f, m.look ? "PIZZA" : "WOK", ink::white);
            k.box(0, .795f, -.78f, .16f, .012f, .18f, ink::chrome);
        }
        rod(b, Vec3(.17f, .22f, -.40f), Vec3(.19f, .27f, -.82f), .035f, .045f, ink::grey, k.fine ? 10 : 4);
        k.box(0, .44f, -.925f, .085f, .055f, .005f, Vec3(.60f, .48f, .16f));
        Figure f;
        f.hip = Vec3(0, .88f, -.30f); f.chest = Vec3(0, 1.33f, -.21f); f.head = Vec3(0, 1.58f, -.15f);
        f.hand[0] = Vec3(-.27f, 1.03f, .30f); f.hand[1] = Vec3(.27f, 1.03f, .30f);
        f.foot[0] = Vec3(-.12f, .325f, .16f); f.foot[1] = Vec3(.12f, .325f, .16f);
        f.coat = m.look == 0 ? ink::red * .9f : who.coat; f.trousers = who.trousers; f.skin = who.skin; f.hat = who.hat; f.hatKind = 1;
        WagonSitter sits; sits.steers = true; sits.forkZ = zf;
        m.person(k, f, sits);
    });
    WagonPiece& fork = m.piece(WagonMove::Fork, [&](Kit& k) {
        tube(k, Vec3(.09f, r, 0), Vec3(.05f, .52f, -.10f), .024f, ink::grey);
        mudguard(k, Vec3(0, r, 0), r + .035f, .075f, .35f, 2.7f, col);
        bulge(k, k.metal(), { { -.02f, 1.02f, .075f, .06f }, { -.09f, 1.03f, .10f, .075f }, { -.22f, 1.03f, .06f, .05f } }, col);
        for (float e : { -1.0f, 1.0f }) {
            tube(k, Vec3(e * .08f, 1.04f, -.14f), Vec3(e * .24f, 1.06f, -.24f), .016f, ink::chrome);
            tube(k, Vec3(e * .22f, 1.058f, -.23f), Vec3(e * .32f, 1.05f, -.30f), .020f, ink::black);
            tube(k, Vec3(e * .20f, 1.06f, -.20f), Vec3(e * .27f, 1.24f, -.19f), .006f, ink::chrome);
            k.turned(Vec3(e * .27f, 1.27f, -.19f), { { 0, -.012f }, { .05f, -.012f }, { .05f, .012f }, { 0, .012f } }, ink::black, 10);
        }
    }, 160.0f);
    fork.at = { { Vec3(0, 0, zf) } };
    m.wheels({ zf }, 0, .10f, Hub::Moped, WagonMove::Steer, false, ink::silver);
    m.wheels({ zr }, 0, .10f, Hub::Moped, WagonMove::Roll, false, ink::silver);
    m.lights({ 0, 1.03f, zf - .008f, 0, .60f, -.905f, .06f, .05f, true });
}

void courier(Maker& m) {
    static const Vec3 paint[] = { Vec3(.10f, .34f, .40f), Vec3(.50f, .10f, .07f), ink::silver }, bag[] = { ink::orange, ink::dark, Vec3(.10f, .32f, .22f) };
    const Vec3 col = paint[m.look];
    const Kin who = kin(m.look);
    const float r = m.size.wheel;
    const Frame f{ Vec3(0, .93f, -.27f), Vec3(0, .86f, .30f), Vec3(0, .275f, -.10f), Vec3(0, r, m.size.rear), Vec3(0, r, m.size.front), r };
    m.body([&](Kit& k) {
        bicycle(k, f, col, true);
        if (m.look == 1) { k.box(0, .74f, -.55f, .07f, .008f, .17f, ink::black); mudguard(k, f.rear, r + .03f, .025f, .9f, 2.9f, ink::black); }
        Figure g;
        g.hip = Vec3(0, 1.03f, -.27f); g.chest = Vec3(0, 1.38f, .05f); g.head = Vec3(0, 1.60f, .19f);
        g.hand[0] = Vec3(-.21f, 1.02f, .40f); g.hand[1] = Vec3(.21f, 1.02f, .40f);
        g.legs = false;
        g.coat = m.look == 2 ? ink::yellow : who.coat * 1.4f; g.trousers = who.trousers; g.skin = who.skin; g.hat = who.hat; g.hatKind = 2; g.girth = .95f;
        WagonSitter sits; sits.steers = true; sits.forkZ = f.front.z;
        sits.pedals = true; sits.crank = f.crank + Vec3(0, .06f, 0); sits.rise = sits.reach = .17f; sits.apart = .092f;
        m.person(k, g, sits);
        // The bag, square on the back.
        const Vec3 up = normalize(g.chest - g.hip), back = normalize(cross(up, Vec3(1, 0, 0)));
        const Vec3 at = lerp(g.hip, g.chest, .72f) + back * (dot(back, Vec3(0, 0, -1)) > 0 ? .27f : -.27f);
        const Vec3 deep = back * .135f;
        const float s = m.look == 1 ? .75f : 1.0f;
        block(k.cloth(), at, Vec3(.20f * s, 0, 0), up * (.23f * s), deep, bag[m.look]);
        if (k.fine) {
            const Vec3 out = back * (dot(back, Vec3(0, 0, -1)) > 0 ? 1.0f : -1.0f);
            block(k.cloth(), at + out * .138f, Vec3(.21f * s, 0, 0), up * .018f, out * .004f, ink::white);
            k.letters(at + out * .145f + up * .10f, Vec3(1, 0, 0), up, .085f, m.look == 0 ? "ZIPP" : m.look == 1 ? "MSG" : "EATS", ink::white);
            for (float e : { -1.0f, 1.0f }) limb(k, g.chest + Vec3(e * .12f, .05f, .02f) - out * .10f, g.chest + Vec3(e * .13f, -.24f, -.08f) - out * .10f, .018f, .018f, ink::black);
        }
        if (!k.fine) for (float e : { -1.0f, 1.0f }) {     // legs that do not move
            limb(k, g.hip + Vec3(e * .09f, 0, 0), Vec3(e * .10f, .72f + e * .08f, .16f), .075f, .055f, g.trousers);
            limb(k, Vec3(e * .10f, .72f + e * .08f, .16f), Vec3(e * .10f, .33f + e * .12f, -.06f), .055f, .04f, g.trousers);
        }
    });
    forkPiece(m, f, col, .20f, 1.02f, .02f, m.look != 1);
    legPieces(m.m, Vec3(0, 1.01f, -.27f), .092f, f.crank + Vec3(0, .06f, 0), .17f, .17f, .43f, .43f, who.trousers, m.look == 1 ? ink::white : ink::black);
    WagonPiece& cranks = m.piece(WagonMove::Drum, [&](Kit& k) {
        for (float e : { -1.0f, 1.0f }) {
            tube(k, Vec3(e * .06f, 0, 0), Vec3(e * .075f, 0, e * .17f), .010f, ink::silver);
            k.box(e * .115f, 0, e * .17f, .045f, .010f, .035f, ink::black);
        }
    }, 90.0f);
    cranks.at = { { f.crank } };
    m.wheels({ m.size.front }, 0, .034f, Hub::Spoked, WagonMove::Steer);
    m.wheels({ m.size.rear }, 0, .034f, Hub::Spoked, WagonMove::Roll);
    m.lamps(WagonMove::Head, [&](NyPart& p) {
        lensOne(p, Vec3(0, .97f, m.size.front - .10f), .025f, .025f, Vec3(0, 0, 1), ink::lampWhite);
        lensOne(p, Vec3(0, .80f, -.262f), .028f, .022f, Vec3(0, 0, -1), ink::lampRed);
    });
}

void pedicab(Maker& m) {
    static const Vec3 paint[] = { ink::green, Vec3(.46f, .07f, .10f), Vec3(.08f, .16f, .36f) };
    const Vec3 col = paint[m.look];
    const Kin who = kin((m.look + 2) % wagon::kLooks);
    const float r = m.size.wheel, zr = m.size.rear;
    const Frame f{ Vec3(0, .92f, .24f), Vec3(0, .86f, .80f), Vec3(0, .275f, .42f), Vec3(0, r, zr), Vec3(0, r, m.size.front), r };
    m.body([&](Kit& k) {
        bicycle(k, f, col, false);
        tube(k, f.crank, Vec3(0, .34f, -.30f), .026f, col);
        tube(k, lerp(f.crank, f.seat, .8f), Vec3(0, .46f, -.28f), .020f, col);
        // The carriage: a floor, a buttoned bench, sides, a hood on hoops.
        k.box(0, .40f, -.62f, .50f, .025f, .52f, ink::dark);
        k.box(0, .47f, -.16f, .50f, .07f, .02f, col);
        k.pair(.51f, .66f, -.82f, .022f, .24f, .36f, col);
        for (float e : { -1.0f, 1.0f }) mudguard(k, Vec3(e * .565f, r, zr), r + .045f, .06f, .35f, 2.8f, col);
        k.box(0, .66f, -.88f, .47f, .07f, .26f, ink::leather);
        block(k.cloth(), Vec3(0, 1.00f, -1.17f), Vec3(.47f, 0, 0), Vec3(0, .28f, -.05f), Vec3(0, .008f, .045f), ink::leather);
        if (k.fine) for (int i = 0; i < 5; ++i) for (int j = 0; j < 2; ++j) ball(k.cloth(), Vec3(-.36f + .18f * (float)i, .90f + .19f * (float)j, -1.115f - .034f * (float)j), Vec3(.018f, .018f, .014f), ink::yellow, 4, 6);
        const int n = k.fine ? 8 : 4;
        Vec3 was[2];
        for (int i = 0; i <= n; ++i) {
            // From behind the bench up and over.
            const float a = lerpf(-.25f, 1.75f, (float)i / (float)n);
            const Vec3 at(0, 1.18f + .66f * std::sin(a), -.78f - .52f * std::cos(a));
            if (i > 0) {
                const Vec3 out = (at + was[0]) * .5f - Vec3(0, 1.18f, -.78f);
                facing(k.cloth(), out, was[0] - Vec3(.54f, 0, 0), was[0] + Vec3(.54f, 0, 0), at + Vec3(.54f, 0, 0), at - Vec3(.54f, 0, 0), i % 2 ? col : col * .88f);
                facing(k.cloth(), -out, was[0] * .985f - Vec3(.53f, 0, .012f), was[0] * .985f + Vec3(.53f, 0, -.012f), at * .985f + Vec3(.53f, 0, -.012f), at * .985f - Vec3(.53f, 0, .012f), ink::cream);
                if (i <= n / 2 + 1) for (float e : { -1.0f, 1.0f }) {
                    tri(k.cloth(), Vec3(e, 0, 0), Vec3(e * .54f, 1.18f, -.86f), Vec3(e * .54f, was[0].y, was[0].z), Vec3(e * .54f, at.y, at.z), col);
                    tri(k.cloth(), Vec3(-e, 0, 0), Vec3(e * .53f, 1.18f, -.86f), Vec3(e * .53f, was[0].y, was[0].z), Vec3(e * .53f, at.y, at.z), ink::cream);
                }
            }
            was[0] = at;
        }
        k.bars(Vec3(.53f, .84f, -.86f), Vec3(.53f, 1.83f, -.70f), .012f, ink::chrome);
        k.letters(Vec3(0, .68f, -1.262f), Vec3(1, 0, 0), Vec3(0, 1, 0), .11f, "RIDES", ink::cream);
        k.box(0, .66f, -1.24f, .48f, .16f, .012f, col);
        if (m.look != 1) {                                  // somebody seeing the sights
            Figure p;
            p.hip = Vec3(-.20f, .80f, -.96f); p.chest = Vec3(-.20f, 1.24f, -1.04f); p.head = Vec3(-.20f, 1.50f, -1.00f);
            p.hand[0] = Vec3(-.34f, .90f, -.70f); p.hand[1] = Vec3(-.08f, .92f, -.68f);
            p.foot[0] = Vec3(-.28f, .50f, -.36f); p.foot[1] = Vec3(-.12f, .50f, -.34f);
            p.coat = m.look ? Vec3(.52f, .28f, .30f) : Vec3(.20f, .34f, .46f); p.trousers = ink::dark; p.skin = ink::skin; p.hat = m.look ? ink::leather : ink::black; p.girth = .92f;
            WagonSitter sits; sits.part = 1;
            m.person(k, p, sits);
        }
        Figure g;
        g.hip = Vec3(0, 1.02f, .24f); g.chest = Vec3(0, 1.44f, .44f); g.head = Vec3(0, 1.69f, .53f);
        g.hand[0] = Vec3(-.27f, 1.12f, .74f); g.hand[1] = Vec3(.27f, 1.12f, .74f);
        g.legs = false; g.coat = Vec3(.50f, .48f, .40f); g.trousers = who.trousers; g.skin = who.skin; g.hat = ink::wood; g.hatKind = m.look == 2 ? 2 : 4;
        WagonSitter sits; sits.steers = true; sits.forkZ = f.front.z;
        sits.pedals = true; sits.crank = f.crank + Vec3(0, .06f, 0); sits.rise = sits.reach = .17f; sits.apart = .092f;
        m.person(k, g, sits);
        if (!k.fine) for (float e : { -1.0f, 1.0f }) {
            limb(k, g.hip + Vec3(e * .09f, 0, 0), Vec3(e * .10f, .72f + e * .08f, .68f), .075f, .055f, g.trousers);
            limb(k, Vec3(e * .10f, .72f + e * .08f, .68f), Vec3(e * .10f, .33f + e * .12f, .46f), .055f, .04f, g.trousers);
        }
    });
    forkPiece(m, f, col, .26f, 1.10f, .16f, false);
    legPieces(m.m, Vec3(0, 1.00f, .24f), .092f, f.crank + Vec3(0, .06f, 0), .17f, .17f, .43f, .43f, who.trousers, ink::dark);
    m.wheels({ m.size.front }, 0, .045f, Hub::Spoked, WagonMove::Steer);
    m.wheels({ zr }, .59f, .045f, Hub::Spoked, WagonMove::Roll);
    m.lamps(WagonMove::Head, [&](NyPart& p) {
        lensOne(p, Vec3(0, 1.04f, .93f), .035f, .035f, Vec3(0, 0, 1), ink::lampWhite);
        lens(p, .42f, .56f, -1.256f, .035f, .025f, -1, ink::lampRed);
        for (int i = 0; i < 7; ++i) lensBox(p, Vec3(-.45f + .15f * (float)i, 1.845f, -.68f), Vec3(.014f, .014f, .014f), i % 2 ? Vec3(1.0f, .7f, .3f) : Vec3(.9f, .3f, .5f));
    });
}

} // namespace nywagon
} // namespace pm
