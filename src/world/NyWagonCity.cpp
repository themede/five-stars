// NyWagonCity.cpp - what the city itself sends out: the refuse lorry, the sweeper,
// the fire engine and the ambulance.
#include "NyWagonKit.h"
#include <cmath>

namespace pm {
namespace nywagon {
using namespace nymesh;

namespace {
void treads(Kit& k, float x0, float x1, float y, float z0, float z1) {      // chequer plate, as fine bars
    if (!k.fine) return;
    for (float z = z0 + .05f; z < z1; z += .11f) k.box(.5f * (x0 + x1), y, z, .5f * (x1 - x0), .006f, .014f, ink::silver);
}
// Alternate slanting bars, as on the back of everything that stops where it should not.
void chevrons(Kit& k, float half, float y0, float y1, float z, const Vec3& a, const Vec3& b) {
    k.box(0, .5f * (y0 + y1), z, half, .5f * (y1 - y0), .008f, a);
    if (!k.fine) return;
    const float w = .14f, h = y1 - y0;
    for (float e : { -1.0f, 1.0f })
        for (float x = .05f; x + .5f * h + w < half + .01f; x += 2 * w)
            facing(k.metal(), Vec3(0, 0, -1), Vec3(e * (x + .5f * h), y0, z - .013f), Vec3(e * (x + .5f * h + w), y0, z - .013f), Vec3(e * (x + w), y1, z - .013f), Vec3(e * x, y1, z - .013f), b);
}
void lockers(Kit& k, float x, float y0, float y1, const std::vector<float>& z, const Vec3& door) {
    // Roller shutters between each pair of z, with a bar handle.
    if (!k.fine) return;
    for (size_t i = 0; i + 1 < z.size(); ++i) {
        const float a = z[i] - .04f, b = z[i + 1] + .04f, mid = .5f * (a + b), h = .5f * (a - b);
        k.pair(x + .004f, .5f * (y0 + y1), mid, .006f, .5f * (y1 - y0), h, ink::dark);
        k.pair(x + .010f, .5f * (y0 + y1), mid, .006f, .5f * (y1 - y0) - .03f, h - .03f, door);
        for (float y = y0 + .12f; y < y1 - .05f; y += .10f) k.pair(x + .017f, y, mid, .003f, .006f, h - .03f, door * .6f);
        k.pair(x + .025f, y0 + .08f, mid, .012f, .014f, h * .5f, ink::chrome);
    }
}
} // namespace

void refuse(Maker& m) {
    static const Vec3 paint[] = { ink::white, Vec3(.11f, .30f, .20f), Vec3(.58f, .55f, .46f) };
    static const char* const name[] = { "CITY SANITATION", "FERRYMAN CARTING", "FIVE BRIDGES WASTE" };
    const Vec3 col = paint[m.look], word = m.look == 1 ? ink::white : ink::green;
    const float tail = -m.size.half + .55f;              // where the hopper's mouth is
    m.body([&](Kit& k) {
        k.pair(.42f, .84f, -.9f, .05f, .12f, 3.1f, ink::black);
        const Shell s = cab(k, { 4.52f, 2.46f, .52f, 1.78f, 2.74f, 1.16f, 0, 0, m.size.front, m.size.wheel, col, col });
        k.grille(.88f, 1.50f, .66f, 4.53f, 5, ink::silver);
        k.soft(Vec3(0, .60f, 4.50f), Vec3(1.18f, .14f, .09f), .06f, ink::dark);
        k.mirror(s.width(3.8f, 2.1f), 2.18f, 4.12f, .56f);
        k.plate(.62f, 4.60f, 1, "SN 25 077");
        k.letters(Vec3(0, 1.62f, 4.535f), Vec3(-1, 0, 0), Vec3(0, 1, 0), .13f, "25S 077", word);
        k.rung(1.02f, 1.18f, .50f, 2.60f, ink::dark);
        k.sides(s.width(3.0f, 1.3f), 1.26f, 2.98f, .12f, "SANITATION", word);
        // The hold: bowed sides between ribs, a sloping shoulder in front.
        Shell b;
        b.top = { { 2.30f, 2.70f }, { 2.02f, 3.30f }, { -2.55f, 3.38f }, { -3.05f, 3.30f } };
        b.bottom = { { 2.30f, 1.02f }, { -3.05f, 1.02f } };
        b.wide = 1.21f; b.belt = 2.0f; b.tuck = .06f; b.lean = .12f; b.crown = .10f; b.col = col;
        k.shell(b);
        if (k.fine) for (float z = 1.75f; z > -3.0f; z -= .78f) {
            k.patch(b, 0, { z + .045f, 1.06f }, { z - .045f, 1.06f }, { z - .045f, 3.24f }, { z + .045f, 3.24f }, col * .86f, .035f);
            k.box(0, 3.40f, z, 1.0f, .03f, .045f, col * .86f);
        }
        k.box(0, .96f, -.4f, 1.16f, .07f, 2.7f, ink::dark);
        k.sides(1.245f, 2.46f, -.55f, .34f, name[m.look], word, 4.6f);
        k.sides(1.245f, 1.78f, -.55f, .17f, "KEEP YOUR STREET CLEAN", word, 4.0f);
        // The tailgate: cheeks round an open trough, a roof over it, the loader's step.
        for (float e : { -1.0f, 1.0f }) {
            SimpleMeshData& t = k.metal();
            const P2 cheek[] = { { -3.05f, .92f }, { tail - .10f, .88f }, { tail - .40f, 1.18f }, { tail - .10f, 1.52f }, { tail + .32f, 2.96f }, { -3.05f, 3.34f } };
            const float x = e * 1.22f, in = e * 1.15f;
            for (int i = 1; i + 1 < 6; ++i) {
                tri(t, Vec3(e, 0, 0), Vec3(x, cheek[0].y, cheek[0].z), Vec3(x, cheek[i].y, cheek[i].z), Vec3(x, cheek[i + 1].y, cheek[i + 1].z), col);
                tri(t, Vec3(-e, 0, 0), Vec3(in, cheek[0].y, cheek[0].z), Vec3(in, cheek[i].y, cheek[i].z), Vec3(in, cheek[i + 1].y, cheek[i + 1].z), ink::dark);
            }
            for (int i = 0; i + 1 < 6; ++i) {
                const Vec3 a(x, cheek[i].y, cheek[i].z), c(x, cheek[i + 1].y, cheek[i + 1].z);
                const Vec3 out(0, -(c.z - a.z), c.y - a.y);
                facing(t, dot(out, (a + c) * .5f - Vec3(x, 2.0f, -3.3f)) < 0 ? -out : out, a, c, c + Vec3(in - x, 0, 0), a + Vec3(in - x, 0, 0), i > 0 && i < 4 ? ink::orange : col);
            }
            if (k.fine) k.box(e * 1.10f, 1.95f, tail + .06f, .022f, .32f, .022f, ink::yellow);
        }
        const Vec3 metal_(.20f, .205f, .21f);
        auto across = [&](P2 a, P2 b, const Vec3& out, const Vec3& c) { facing(k.metal(), out, Vec3(-1.15f, a.y, a.z), Vec3(1.15f, a.y, a.z), Vec3(1.15f, b.y, b.z), Vec3(-1.15f, b.y, b.z), c); };
        across({ tail - .36f, 1.16f }, { -3.30f, .96f }, Vec3(0, 1, -.1f), metal_);              // the trough
        across({ -3.30f, .96f }, { -3.12f, 1.9f }, Vec3(0, .2f, -1), metal_ * .6f);
        across({ -3.12f, 1.9f }, { -3.30f, 2.7f }, Vec3(0, -.2f, -1), metal_ * .5f);
        across({ tail - .40f, 1.18f }, { tail - .10f, .88f }, Vec3(0, -.6f, -1), col);
        across({ -3.05f, 3.34f }, { tail + .32f, 2.96f }, Vec3(0, 1, -.3f), col);
        across({ tail + .32f, 2.96f }, { tail + .12f, 2.30f }, Vec3(0, .2f, -1), col);
        across({ tail + .12f, 2.30f }, { -3.30f, 2.62f }, Vec3(0, -1, 0), ink::dark);
        k.letters(Vec3(0, 2.66f, tail + .235f), Vec3(1, 0, 0), Vec3(0, .957f, .29f), .17f, "KEEP BACK", ink::red);
        if (k.fine) {
            // What the last stop left in it.
            for (int i = 0; i < 6; ++i) ball(k.cloth(), Vec3(-.85f + .34f * (float)i, 1.20f + .05f * (float)(i % 3), -3.52f - .10f * (float)(i % 2)), Vec3(.22f, .19f, .20f), i == 3 ? ink::white * .7f : i == 5 ? ink::blue * .6f : ink::dark, 5, 8);
            for (float z : { -3.32f, -3.6f }) k.bars(Vec3(1.24f, 1.2f, z), Vec3(1.24f, 2.7f, z + .2f), .024f, ink::silver);
        }
        k.pair(.92f, .56f, tail + .02f, .26f, .025f, .20f, ink::yellow);
        k.pair(.92f, .72f, tail + .20f, .04f, .17f, .03f, ink::dark);
        chevrons(k, .60f, .60f, .78f, tail + .10f, ink::red, ink::white);
        k.plate(.98f, tail - .28f, -1, "SN 25 077");
        for (float z : { m.size.rear + .60f, m.size.rear - .60f, m.size.front }) if (k.fine) k.bar(Vec3(-.95f, m.size.wheel, z), Vec3(.95f, m.size.wheel, z), .08f, ink::black, 8);
    });
    // The blade that sweeps the trough into the hold.
    WagonPiece& blade = m.piece(WagonMove::Hinge, [&](Kit& k) {
        block(k.metal(), Vec3(0, -.44f, 0), Vec3(1.12f, 0, 0), Vec3(0, .44f, 0), Vec3(0, 0, .035f), ink::orange * .8f);
        block(k.metal(), Vec3(0, -.92f, .10f), Vec3(1.12f, 0, 0), Vec3(0, .05f, .02f), Vec3(0, -.04f, .13f), ink::silver);
        k.pair(.7f, -.30f, -.07f, .05f, .30f, .04f, ink::dark);
    });
    blade.at = { { Vec3(0, 2.36f, -3.52f) } };
    blade.from = .62f; blade.to = -.36f;
    // Two men: on the step while it drives, at the trough while it eats.
    auto man = [&](Kit& k, const Vec3& at, bool working, bool dark) {
        Figure f;
        f.hip = at + Vec3(0, .92f, 0); f.chest = f.hip + Vec3(0, .46f, working ? .10f : .03f); f.head = f.chest + Vec3(0, .27f, .03f);
        f.foot[0] = at + Vec3(-.11f, .08f, .04f); f.foot[1] = at + Vec3(.11f, .08f, working ? -.14f : -.02f);
        f.hand[0] = f.chest + (working ? Vec3(-.14f, -.12f, .46f) : Vec3(-.20f, .02f, .33f));
        f.hand[1] = f.chest + (working ? Vec3(.16f, -.16f, .46f) : Vec3(.22f, -.10f, .30f));
        f.coat = ink::orange * 1.05f; f.trousers = ink::navy; f.skin = dark ? ink::skinDark : ink::skin; f.hat = ink::green; f.hatKind = dark ? 4 : 0;
        WagonSitter who; who.stands = true; who.part = dark ? 1 : 2;
        m.person(k, f, who, WagonMove::Aside, !working);
        if (k.fine) box(k.cloth(), f.chest + Vec3(0, -.22f, -.128f), Vec3(.15f, .025f, .008f), ink::white);
        if (working) ball(k.cloth(), f.chest + Vec3(.01f, -.30f, .55f), Vec3(.25f, .27f, .23f), ink::dark, 6, 10);
    };
    m.piece(WagonMove::Aside, [&](Kit& k) { for (float e : { -1.0f, 1.0f }) man(k, Vec3(e * .92f, .50f, tail - .06f), false, e > 0); }, 160.0f).absent = true;
    m.piece(WagonMove::Aside, [&](Kit& k) { man(k, Vec3(.62f, 0, tail - 1.02f), true, true); man(k, Vec3(-.55f, 0, tail - .98f), true, false); }, 160.0f);
    m.wheels({ m.size.front }, 1.19f, .30f, Hub::Lorry, WagonMove::Steer, false, ink::white);
    m.wheels({ m.size.rear + .60f, m.size.rear - .60f }, 1.22f, .56f, Hub::Dual, WagonMove::Roll, false, ink::white);
    m.lights({ .90f, 1.02f, 4.535f, 1.02f, 2.16f, tail - .02f, .13f, .08f });
    m.lamps(WagonMove::FlashA, [&](NyPart& p) { lensBox(p, Vec3(-.62f, 3.44f, -2.9f), Vec3(.10f, .06f, .10f), ink::lampAmber); lensBox(p, Vec3(-.5f, 2.80f, 3.6f), Vec3(.16f, .05f, .09f), ink::lampAmber); });
    m.lamps(WagonMove::FlashB, [&](NyPart& p) { lensBox(p, Vec3(.62f, 3.44f, -2.9f), Vec3(.10f, .06f, .10f), ink::lampAmber); lensBox(p, Vec3(.5f, 2.80f, 3.6f), Vec3(.16f, .05f, .09f), ink::lampAmber); });
}

void sweeper(Maker& m) {
    const Vec3 col = m.look == 1 ? Vec3(.56f, .40f, .06f) : ink::white, two = m.look == 2 ? Vec3(.09f, .28f, .36f) : ink::green;
    m.body([&](Kit& k) {
        // A glass box in front, the hopper behind it with its hump.
        Shell c;
        c.top = { { 2.60f, 1.14f }, { 2.34f, 2.46f }, { 2.12f, 2.56f }, { .62f, 2.56f } };
        c.bottom = { { 2.60f, .60f }, { 2.40f, .44f }, { .62f, .44f } };
        c.wide = 1.08f; c.belt = 1.10f; c.tuck = .05f; c.lean = .10f; c.crown = .05f; c.nose = .10f; c.round = .25f; c.col = col;
        c.bands = { { .62f, ink::dark }, { 1.04f, two } };
        c.arches = { { m.size.front, m.size.wheel, m.size.wheel + .07f } };
        k.shell(c);
        k.screen(c, { 2.60f, 1.14f }, { 2.34f, 2.46f }, .02f);
        k.window(c, 0, { 2.34f, 1.20f }, { .84f, 1.20f }, { .84f, 2.32f }, { 2.16f, 2.32f });
        k.seam(c, 0, .78f, .66f, 2.42f);
        Shell b;
        b.top = { { .56f, 2.36f }, { .30f, 2.66f }, { -1.90f, 2.66f }, { -2.60f, 2.02f } };
        b.bottom = { { .56f, .74f }, { -1.7f, .74f }, { -2.60f, .98f } };
        b.wide = 1.13f; b.belt = 1.5f; b.tuck = .06f; b.lean = .10f; b.crown = .08f; b.tail = .08f; b.col = col;
        b.arches = { { m.size.rear, m.size.wheel, m.size.wheel + .09f } };
        b.bands = { { 1.02f, two } };
        k.shell(b);
        k.sides(1.135f, 1.86f, -.62f, .19f, "CLEAN STREETS", two);
        k.sides(1.135f, 1.52f, -.62f, .13f, m.look == 0 ? "SWEEPER 14" : m.look == 1 ? "SWEEPER 31" : "SWEEPER 08", ink::dark);
        k.box(0, .62f, -.6f, .90f, .12f, 1.8f, ink::black);
        if (k.fine) {
            for (int i = 0; i < 6; ++i) k.pair(1.128f, 2.02f + .055f * (float)i, -1.72f, .010f, .014f, .30f, ink::dark);
            k.bar(Vec3(-.80f, 2.70f, -.5f), Vec3(-.80f, 2.98f, -.5f), .05f, ink::dark);
            k.box(.42f, 2.72f, -.9f, .34f, .07f, .46f, ink::silver);
            k.pair(.55f, .98f, -2.66f, .16f, .10f, .05f, ink::dark);
        }
        // The nozzle in the middle, and the wide brush across.
        k.box(0, .26f, .12f, .92f, .14f, .30f, ink::orange * .8f);
        rod(k.metal(), Vec3(-.86f, .24f, -.34f), Vec3(.86f, .24f, -.34f), .22f, .22f, ink::dark, k.fine ? 14 : 6);
        k.box(0, .60f, 2.60f, .95f, .10f, .07f, ink::dark);
        chevrons(k, 1.00f, .76f, .96f, -2.63f, ink::yellow, ink::black);
        k.box(0, 1.60f, -2.44f, .5f, .26f, .10f, ink::dark);
        k.mirror(1.03f, 1.94f, 2.34f, .40f);
        k.plate(.62f, 2.68f, 1, "SW 14");
        if (!k.fine) k.pair(.98f, .10f, 1.9f, .34f, .07f, .34f, ink::yellow);
    });
    // A brush on either side, bristles to the road, turning towards the nozzle.
    WagonPiece& brush = m.piece(WagonMove::Drum, [&](Kit& k) {
        lathe(k.metal(), Vec3(), { { 0, -.04f }, { .30f, -.02f }, { .30f, .06f }, { .12f, .12f }, { 0, .12f } }, ink::yellow, 16);
        for (int i = 0; i < 26; ++i) {
            const float a = TWO_PI * (float)i / 26.0f;
            const Vec3 d(std::sin(a), 0, std::cos(a)), q(d.z, 0, -d.x);
            block(k.cloth(), d * .38f + Vec3(0, -.08f, 0), q * .030f, normalize(d * .9f + Vec3(0, -.5f, 0)) * .13f, normalize(cross(q, d * .9f + Vec3(0, -.5f, 0))) * .010f, i % 2 ? ink::dark : ink::blue * .7f);
        }
        k.box(0, .20f, 0, .07f, .10f, .07f, ink::grey);
    });
    brush.at = { { Vec3(-.92f, .16f, 2.02f), true }, { Vec3(.92f, .16f, 2.02f), false } };
    brush.axis = Vec3(0, 1, 0);
    m.wheels({ m.size.front }, 1.02f, .24f, Hub::Lorry, WagonMove::Steer, false, col);
    m.wheels({ m.size.rear }, 1.08f, .30f, Hub::Lorry, WagonMove::Roll, false, col);
    m.lights({ .84f, .84f, 2.615f, .84f, 1.18f, -2.635f, .10f, .07f });
    m.lamps(WagonMove::FlashA, [&](NyPart& p) { lensBox(p, Vec3(-.7f, 2.63f, 1.5f), Vec3(.10f, .07f, .10f), ink::lampAmber); });
    m.lamps(WagonMove::FlashB, [&](NyPart& p) { lensBox(p, Vec3(.7f, 2.74f, -1.6f), Vec3(.10f, .07f, .10f), ink::lampAmber); });
}

void fireEngine(Maker& m) {
    static const char* const number[] = { "LADDER 9", "LADDER 22", "LADDER 41" };
    const Vec3 col = ink::red, trim = m.look == 1 ? ink::white : ink::cream;
    const float bed = 2.30f;                              // the top of the body, where the ladder lies
    const Vec3 table(0, bed + .28f, -3.35f);
    m.body([&](Kit& k) {
        k.pair(.42f, .84f, -1.2f, .05f, .12f, 3.4f, ink::black);
        const Shell s = cab(k, { 4.84f, 1.42f, .50f, 1.72f, 2.72f, 1.20f, 0, 0, m.size.front, m.size.wheel, col, col, 2 });
        // White above the windows, a pale stripe along everything.
        k.stripe(s, 0, 4.55f, 1.46f, 2.60f, 2.665f, trim);
        k.stripe(s, 0, 4.70f, 1.46f, 1.18f, 1.34f, trim);
        k.grille(.92f, 1.44f, .56f, 4.85f, 5, ink::chrome);
        k.letters(Vec3(0, 1.56f, 4.855f), Vec3(-1, 0, 0), Vec3(0, 1, 0), .13f, number[m.look], trim);
        k.soft(Vec3(0, .62f, 4.86f), Vec3(1.22f, .16f, .13f), .08f, ink::chrome * .8f);
        k.mirror(s.width(4.2f, 2.1f), 2.16f, 4.46f, .56f);
        k.plate(.62f, 4.995f, 1, "FD 09 22");
        // A bell and a horn, as they should have.
        if (k.fine) {
            lathe(k.metal(), Vec3(-.62f, .80f, 4.90f), { { .02f, .22f }, { .06f, .20f }, { .08f, .10f }, { .12f, .02f }, { .11f, 0 } }, ink::yellow, 14);
            k.bars(Vec3(.42f, 2.79f, 4.0f), Vec3(.42f, 2.79f, 4.42f), .035f, ink::chrome);
        }
        // The body: shutters, a pump panel behind the cab, a step at the tail.
        Shell b;
        b.top = { { 1.34f, bed }, { -4.72f, bed } };
        b.bottom = { { 1.34f, .56f }, { -3.3f, .56f }, { -4.72f, .74f } };
        b.wide = 1.24f; b.belt = 1.3f; b.col = col; b.roof = ink::silver; b.crown = .03f;
        b.arches = { { m.size.rear, m.size.wheel, m.size.wheel + .11f } };
        b.bands = { { .64f, ink::dark } };
        k.shell(b);
        k.stripe(b, 0, 1.30f, -4.70f, 1.18f, 1.34f, trim);
        k.box(0, 1.52f, 1.38f, 1.16f, .72f, .04f, ink::dark);
        lockers(k, 1.24f, 1.40f, 2.20f, { .42f, -.72f, -1.86f, -3.10f, -4.50f }, ink::silver);
        lockers(k, 1.24f, .70f, 1.14f, { .42f, -.72f, -1.80f }, ink::silver);
        if (k.fine) {
            k.pair(1.248f, 1.44f, .88f, .008f, .72f, .40f, ink::silver);
            for (int i = 0; i < 6; ++i) for (float e : { -1.0f, 1.0f }) k.turned(Vec3(e * 1.262f, 1.98f - .20f * (float)(i / 3), .68f + .20f * (float)(i % 3)), { { 0, -.012f }, { .062f, -.012f }, { .062f, .012f }, { 0, .012f } }, i % 2 ? ink::black : ink::white, 10);
            for (int i = 0; i < 2; ++i) for (float e : { -1.0f, 1.0f }) k.turned(Vec3(e * 1.29f, 1.06f - .28f * (float)i, .72f + .30f * (float)i), { { 0, -.07f }, { .085f, -.07f }, { .085f, .07f }, { 0, .07f } }, ink::chrome, 12);
            k.bars(Vec3(1.30f, 2.26f, 1.2f), Vec3(1.30f, 2.26f, -4.6f), .02f, ink::chrome);
        }
        k.sides(s.width(2.9f, 1.0f), 1.02f, 2.74f, .16f, number[m.look], trim);
        k.sides(1.245f, .96f, -3.60f, .30f, "FIRE", trim);
        // On top: a rail round the bed, a deck gun, the turntable.
        k.pair(1.16f, bed + .12f, -1.3f, .03f, .12f, 2.55f, ink::silver);
        treads(k, -1.1f, 1.1f, bed + .006f, -2.7f, 1.2f);
        rod(k.metal(), table - Vec3(0, .28f, 0), table + Vec3(0, .02f, 0), .62f, .56f, ink::silver, k.fine ? 20 : 8);
        if (k.fine) for (int i = 0; i < 4; ++i) rod(k.metal(), Vec3(-1.02f, bed + .10f + .012f * (float)i, .7f - .5f * (float)i), Vec3(-1.02f, bed + .10f + .012f * (float)i, .30f - .5f * (float)i), .09f, .09f, ink::yellow, 8);
        k.box(0, .60f, -4.80f, 1.18f, .04f, .16f, ink::silver);
        k.box(0, 1.60f, -4.73f, .52f, .56f, .012f, ink::silver);
        chevrons(k, 1.16f, .74f, 1.00f, -4.735f, ink::red, ink::yellow);
        k.letters(Vec3(0, 1.96f, -4.752f), Vec3(1, 0, 0), Vec3(0, 1, 0), .13f, "KEEP BACK", ink::red);
        k.plate(.88f, -4.752f, -1, "FD 09 22");
        // The bar of lamps, unlit; what lights it is laid over it.
        k.box(0, 2.76f, 3.92f, .82f, .05f, .16f, ink::dark);
        if (k.fine) for (float z : { m.size.rear, m.size.front }) k.bar(Vec3(-.95f, m.size.wheel, z), Vec3(.95f, m.size.wheel, z), .08f, ink::black, 8);
        if (!k.fine) {
            k.pair(.36f, bed + .52f, .35f, .04f, .16f, 3.5f, ink::silver);
            k.box(0, bed + .42f, .35f, .34f, .02f, 3.5f, ink::grey);
        }
    });
    // Three sections, one in another, lying forward over the cab.
    for (int i = 0; i < 3; ++i) {
        WagonPiece& lad = m.piece(WagonMove::Ladder, [&](Kit& k) {
            const float half = .46f - .07f * (float)i, len = 7.1f - .16f * (float)i, y = .10f + .055f * (float)i, tall = .34f - .06f * (float)i;
            for (float e : { -1.0f, 1.0f }) {
                k.box(e * half, y, .5f * len - .3f, .026f, .04f, .5f * len, ink::silver);
                k.box(e * half, y + tall, .5f * len - .3f, .020f, .020f, .5f * len, ink::silver);
                const int n = 12;
                for (int q = 0; q < n; ++q) {
                    const float z0 = -.28f + (len - .04f) * (float)q / (float)n, z1 = -.28f + (len - .04f) * (float)(q + 1) / (float)n;
                    k.bar(Vec3(e * half, y, q & 1 ? z1 : z0), Vec3(e * half, y + tall, q & 1 ? z0 : z1), .013f, ink::silver);
                }
            }
            for (float z = 0; z < len - .3f; z += .34f) k.bar(Vec3(-half, y, z), Vec3(half, y, z), .014f, ink::silver);
            if (i == 0) { k.box(0, .02f, 0, .52f, .12f, .34f, ink::dark); k.pair(.26f, -.02f, .9f, .05f, .05f, .9f, ink::chrome); }
            if (i == 2) k.box(0, y + .12f, len - .34f, half, .10f, .05f, ink::red);
        }, 420.0f);
        lad.at = { { table + Vec3(0, .12f, 0) } };
        lad.from = (float)i; lad.to = 4.6f;
    }
    m.wheels({ m.size.front }, 1.20f, .32f, Hub::Lorry, WagonMove::Steer, false, ink::chrome * .9f);
    m.wheels({ m.size.rear }, 1.23f, .58f, Hub::Dual, WagonMove::Roll, false, ink::chrome * .9f);
    m.lights({ .88f, 1.18f, 4.86f, 1.06f, 1.44f, -4.735f });
    auto flash = [&](WagonMove move, float e) {
        m.lamps(move, [&](NyPart& p) {
            lensBox(p, Vec3(e * .55f, 2.86f, 3.92f), Vec3(.25f, .06f, .14f), ink::lampRed);
            lensBox(p, Vec3(e * .16f, 2.86f, 3.92f), Vec3(.09f, .05f, .12f), ink::lampWhite);
            lensOne(p, Vec3(e * .88f, 1.00f, 4.865f), .10f, .06f, Vec3(0, 0, 1), ink::lampRed);
            lensOne(p, Vec3(e * 1.02f, 2.16f, -4.735f), .10f, .07f, Vec3(0, 0, -1), ink::lampRed);
            lensOne(p, Vec3(e * 1.255f, 2.245f, -2.0f), .16f, .035f, Vec3(e, 0, 0), ink::lampRed);
        });
    };
    flash(WagonMove::FlashA, -1); flash(WagonMove::FlashB, 1);
}

void ambulance(Maker& m) {
    static const char* const name[] = { "CITY HOSPITAL", "ST BRENDAN", "RIVERSIDE EMS" };
    const Vec3 band = m.look == 2 ? ink::blue : m.look == 1 ? ink::green : ink::orange;
    m.body([&](Kit& k) {
        k.pair(.40f, .62f, -.4f, .05f, .09f, 2.6f, ink::black);
        const Shell s = cab(k, { 3.26f, 1.02f, .40f, 1.34f, 2.08f, .98f, .66f, 1.22f, m.size.front, m.size.wheel, ink::white, ink::white });
        k.stripe(s, 0, 2.62f, 1.06f, 1.06f, 1.20f, band);
        k.grille(.70f, 1.00f, .52f, 3.27f, 4, ink::dark * 2.0f);
        k.soft(Vec3(0, .50f, 3.24f), Vec3(1.0f, .12f, .09f), .06f, ink::grey);
        k.mirror(s.width(2.3f, 1.6f), 1.58f, 2.50f, .32f);
        k.plate(.52f, 3.345f, 1, "MD 7731");
        // Read in a mirror, so written the other way round.
        k.letters(Vec3(0, 1.245f, 2.80f), Vec3(1, 0, 0), Vec3(0, .26f, -.965f), .16f, "ECNALUBMA", band);
        Shell b;
        b.top = { { 1.00f, 2.62f }, { .84f, 2.78f }, { -3.22f, 2.78f } };
        b.bottom = { { 1.00f, .52f }, { -3.22f, .52f } };
        b.wide = 1.09f; b.belt = 1.3f; b.crown = .05f; b.col = ink::white;
        b.arches = { { m.size.rear, m.size.wheel, m.size.wheel + .09f } };
        b.bands = { { .62f, ink::grey } };
        k.shell(b);
        k.stripe(b, 0, .98f, -3.20f, 1.06f, 1.34f, band);
        k.stripe(b, 0, .98f, -3.20f, 1.38f, 1.42f, ink::navy);
        k.window(b, 0, { .62f, 1.72f }, { -.12f, 1.72f }, { -.12f, 2.22f }, { .62f, 2.22f });
        for (float z : { .84f, -.30f }) k.seam(b, 1, z, .66f, 2.40f);
        k.sides(1.09f, 2.44f, -1.62f, .25f, "AMBULANCE", band);
        k.sides(1.09f, 1.62f, -2.05f, .13f, name[m.look], ink::navy, 1.5f);
        // Six bars crossed: a star nobody owns.
        for (float e : { -1.0f, 1.0f }) for (int i = 0; i < 3; ++i) {
            const float a = PI * (float)i / 3.0f;
            block(k.metal(), Vec3(e * 1.098f, 1.94f, -2.0f), Vec3(.004f + .001f * (float)i, 0, 0), Vec3(0, std::cos(a), std::sin(a)) * .19f, Vec3(0, -std::sin(a), std::cos(a)) * .05f, ink::blue);
        }
        if (k.fine) {
            for (float z : { -.46f, -1.16f, -2.62f }) { k.pair(1.092f, .84f, z, .005f, .17f, .30f, ink::silver); k.pair(1.104f, .90f, z + .2f, .008f, .03f, .05f, ink::dark); }
            k.box(0, 2.81f, -1.2f, .40f, .05f, .5f, ink::silver);
        }
        // Back doors and the step.
        for (float e : { -1.0f, 1.0f }) {
            k.box(e * .48f, 1.60f, -3.226f, .46f, .96f, .008f, ink::white * .94f);
            k.box(e * .48f, 2.04f, -3.236f, .30f, .28f, .008f, ink::glass);
            if (k.fine) k.box(e * .08f, 1.46f, -3.25f, .02f, .12f, .02f, ink::dark);
        }
        k.box(0, 1.60f, -3.236f, .010f, .96f, .004f, ink::black);
        k.box(0, 1.20f, -3.238f, 1.0f, .09f, .006f, band);
        k.letters(Vec3(0, 2.60f, -3.24f), Vec3(1, 0, 0), Vec3(0, 1, 0), .15f, "AMBULANCE", band);
        k.box(0, .46f, -3.32f, 1.02f, .05f, .12f, ink::dark);
        k.plate(.66f, -3.25f, -1, "MD 7731");
        k.box(0, 2.84f, .74f, .78f, .05f, .10f, ink::dark);
        if (k.fine) for (float z : { m.size.rear, m.size.front }) k.bar(Vec3(-.8f, m.size.wheel, z), Vec3(.8f, m.size.wheel, z), .06f, ink::black, 6);
    });
    m.wheels({ m.size.front }, 1.00f, .24f, Hub::Van, WagonMove::Steer);
    m.wheels({ m.size.rear }, 1.05f, .44f, Hub::Dual, WagonMove::Roll);
    m.lights({ .78f, .88f, 3.275f, .92f, .82f, -3.236f, .12f, .08f });
    auto flash = [&](WagonMove move, float e) {
        m.lamps(move, [&](NyPart& p) {
            lensBox(p, Vec3(e * .52f, 2.93f, .74f), Vec3(.24f, .05f, .09f), e < 0 ? ink::lampRed : ink::lampBlue);
            lensOne(p, Vec3(e * .94f, 2.60f, -3.236f), .09f, .06f, Vec3(0, 0, -1), ink::lampRed);
            lensOne(p, Vec3(e * 1.10f, 2.64f, -.2f), .13f, .045f, Vec3(e, 0, 0), ink::lampRed);
            lensOne(p, Vec3(e * .48f, .94f, 3.29f), .06f, .04f, Vec3(0, 0, 1), ink::lampRed);
        });
    };
    flash(WagonMove::FlashA, -1); flash(WagonMove::FlashB, 1);
}

} // namespace nywagon
} // namespace pm
