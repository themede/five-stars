// NyWagonBuses.cpp - a school bus and a long distance coach.
#include "NyWagonKit.h"
#include <cmath>

namespace pm {
namespace nywagon {
using namespace nymesh;

namespace {
// Heads at the windows: a few ovals behind the glass is all a passer-by sees of people.
void faces(Kit& k, float x, float y, float z0, float step, int n, uint32_t which) {
    if (!k.fine) return;
    for (int i = 0; i < n; ++i) {
        if (!(which & (1u << i))) continue;
        const float z = z0 - step * (float)i;
        for (float e : { -1.0f, 1.0f }) {
            if (((i * 7 + (e > 0)) % 3) == 0) continue;
            const Vec3 skin = (i + (e > 0)) % 2 ? ink::skin * .55f : ink::skinDark * .7f;
            const Vec3 c(e * (x + .002f), y, z), out(e, 0, 0);
            const int s = 8;
            for (int q = 0; q < s; ++q) {
                const float a = TWO_PI * (float)q / (float)s, b = TWO_PI * (float)(q + 1) / (float)s;
                tri(k.metal(), out, c, c + Vec3(0, std::sin(a) * .11f, std::cos(a) * .085f), c + Vec3(0, std::sin(b) * .11f, std::cos(b) * .085f), skin);
            }
            facing(k.metal(), out, c + Vec3(0, -.24f, -.17f), c + Vec3(0, -.24f, .17f), c + Vec3(0, -.10f, .09f), c + Vec3(0, -.10f, -.09f), i % 3 ? ink::blue * .5f : ink::red * .4f);
        }
    }
}
} // namespace

void schoolBus(Maker& m) {
    static const char* const number[] = { "114", "207", "338" };
    const Vec3 col = ink::yellow;
    const float doorA = 3.05f, doorB = 2.27f;             // on the kerb side, behind the front wheel
    m.body([&](Kit& k) {
        k.pair(.42f, .70f, -.4f, .05f, .10f, 4.4f, ink::black);
        Shell s;
        s.top = { { 5.24f, 1.04f }, { 5.14f, 1.22f }, { 3.86f, 1.46f }, { 3.66f, 2.60f }, { 3.40f, 3.02f }, { 2.6f, 3.12f }, { -4.6f, 3.12f }, { -5.22f, 2.88f } };
        s.bottom = { { 5.24f, .62f }, { 4.9f, .52f }, { -5.22f, .62f } };
        s.wide = 1.21f; s.belt = 1.30f; s.lean = .16f; s.crown = .10f; s.nose = .22f; s.tail = .10f; s.round = .6f; s.tuck = .02f;
        s.arches = { { m.size.front + .32f, m.size.wheel, m.size.wheel + .10f }, { m.size.rear, m.size.wheel, m.size.wheel + .10f } };
        s.bands = { { .66f, ink::black } };
        s.col = col; s.roof = Vec3(.60f, .58f, .50f);
        k.shell(s);
        // Three black rails the length of it, windows in pairs of sashes, the name over them.
        for (float y : { .92f, 1.20f, 1.44f }) k.stripe(s, 0, 3.74f, -5.1f, y - .022f, y + .022f, ink::black);
        k.screen(s, { 3.86f, 1.50f }, { 3.66f, 2.58f }, .04f);
        const int n = 10;
        for (int i = 0; i < n; ++i) {
            const float a = 1.98f - .68f * (float)i, b = a - .60f;
            for (int e : { -1, 1 }) {
                k.window(s, e, { a, 1.58f }, { b, 1.58f }, { b, 2.46f }, { a, 2.46f });
                if (k.fine) k.patch(s, e, { a, 2.00f }, { b, 2.00f }, { b, 2.035f }, { a, 2.035f }, ink::silver, .018f);
            }
        }
        k.window(s, -1, { 3.20f, 1.58f }, { 2.20f, 1.58f }, { 2.20f, 2.46f }, { 3.20f, 2.46f });
        k.patch(s, 1, { doorA, .60f }, { doorB, .60f }, { doorB, 2.56f }, { doorA, 2.56f }, ink::black, .008f);
        faces(k, 1.155f, 1.82f, 1.68f, .68f, n, 0x5B7);
        for (float e : { -1.0f, 1.0f }) k.letters(Vec3(e * (s.width(-.6f, 2.70f) + .014f), 2.70f, -.6f), Vec3(0, 0, e), Vec3(0, 1, 0), .20f, "KINGS UNION SCHOOLS", ink::black);
        k.sides(s.width(3.0f, 1.06f), 1.32f, -4.55f, .17f, number[m.look], ink::black);
        // Over the screen and over the back door: the words everybody knows.
        for (float f : { 1.0f, -1.0f }) {
            const Vec3 at = f > 0 ? Vec3(0, 2.83f, 3.545f) : Vec3(0, 2.72f, -5.236f), up = f > 0 ? normalize(Vec3(0, .42f, -.26f)) : Vec3(0, 1, 0);
            const Vec3 out = f > 0 ? normalize(Vec3(0, .26f, .42f)) : Vec3(0, 0, -1);
            k.letters(at + out * .012f, Vec3(-f, 0, 0), up, .19f, "SCHOOL BUS", ink::black);
        }
        k.grille(.72f, 1.04f, .52f, 5.25f, 5, ink::black * 2.2f);
        k.box(0, .62f, 5.30f, 1.14f, .13f, .06f, ink::black);
        k.box(0, .66f, -5.30f, 1.18f, .13f, .07f, ink::black);
        k.mirror(s.width(3.7f, 1.9f), 1.98f, 3.86f, .46f);
        if (k.fine) {
            // The round mirrors on stalks over the bonnet, and the arm that swings out in front.
            for (float e : { -1.0f, 1.0f }) { k.bar(Vec3(e * .86f, 1.18f, 5.0f), Vec3(e * 1.04f, 1.66f, 5.22f), .014f, ink::black); ball(k.metal(), Vec3(e * 1.04f, 1.74f, 5.24f), Vec3(.11f, .13f, .06f), ink::black, 5, 10); }
            k.box(0, 1.70f, -5.225f, .40f, .92f, .012f, col * .92f);
            k.box(0, 2.12f, -5.24f, .32f, .30f, .010f, ink::glass);
            k.box(.30f, 1.50f, -5.25f, .02f, .05f, .02f, ink::black);
            k.box(0, 3.15f, .5f, .32f, .04f, .32f, ink::cream);
            k.box(0, 3.15f, -3.0f, .32f, .04f, .32f, ink::cream);
            for (float x : { -.86f, .86f }) k.box(x, 2.10f, -5.225f, .20f, .34f, .010f, ink::glass);
            for (float z : { m.size.rear, m.size.front }) k.bar(Vec3(-.9f, m.size.wheel, z), Vec3(.9f, m.size.wheel, z), .07f, ink::black, 6);
        } else k.box(0, 2.10f, -5.225f, .9f, .32f, .010f, ink::glass);
        // Eight lamps in black boxes, four at either end.
        for (float x : { .62f, .92f }) { k.pair(x, 2.90f, 3.50f, .12f, .10f, .04f, ink::black); k.pair(x, 2.74f, -5.23f, .12f, .10f, .03f, ink::black); }
        k.plate(.92f, -5.25f, -1, "SB 57 114");
        for (float e : { -1.0f, 1.0f }) k.box(e * .72f, 1.02f, 5.235f, .17f, .09f, .02f, ink::chrome);
    });
    // Two leaves that fold in; the red sign that folds out on the other side.
    for (int leaf = 0; leaf < 2; ++leaf) {
        WagonPiece& p = m.piece(WagonMove::Hinge, [&](Kit& k) {
            const float w = .5f * (doorA - doorB) - .015f, f = leaf ? -1.0f : 1.0f;
            k.box(.0f, 1.54f, f * -.5f * w, .016f, .96f, .5f * w, col * .92f);
            k.box(.018f, 1.95f, f * -.5f * w, .006f, .46f, .5f * w - .05f, ink::glass);
            k.box(.018f, 1.04f, f * -.5f * w, .006f, .30f, .5f * w - .05f, ink::glass);
        });
        p.at = { { Vec3(1.225f, 0, leaf ? doorB : doorA) } };
        p.axis = Vec3(0, 1, 0); p.to = leaf ? -1.35f : 1.35f;
    }
    WagonPiece& stop = m.piece(WagonMove::Hinge, [&](Kit& k) {
        // Eight sided, hinged at its back edge.
        const float r = .23f;
        for (float f : { -1.0f, 1.0f }) {
            for (int i = 0; i < 8; ++i) {
                const float a = TWO_PI * ((float)i + .5f) / 8.0f, b = TWO_PI * ((float)i + 1.5f) / 8.0f;
                const Vec3 c(f * .012f, 0, .27f);
                tri(k.metal(), Vec3(f, 0, 0), c, c + Vec3(0, std::sin(a), std::cos(a)) * r, c + Vec3(0, std::sin(b), std::cos(b)) * r, ink::red);
            }
            k.letters(Vec3(f * .018f, 0, .27f), Vec3(0, 0, f), Vec3(0, 1, 0), .13f, "STOP", ink::white);
        }
        k.box(0, 0, .03f, .02f, .06f, .04f, ink::black);
    });
    stop.at = { { Vec3(-1.255f, 1.34f, 2.62f) } };
    stop.axis = Vec3(0, 1, 0); stop.to = -HALF_PI;
    m.wheels({ m.size.front + .32f }, 1.17f, .28f, Hub::Lorry, WagonMove::Steer, false, ink::dark * 1.6f);
    m.wheels({ m.size.rear }, 1.19f, .54f, Hub::Dual, WagonMove::Roll, false, ink::dark * 1.6f);
    m.lights({ .72f, 1.02f, 5.262f, .98f, 1.20f, -5.245f, .13f, .07f });
    for (float e : { -1.0f, 1.0f })
        m.lamps(e < 0 ? WagonMove::FlashA : WagonMove::FlashB, [&](NyPart& p) {
            lensOne(p, Vec3(e * .92f, 2.90f, 3.545f), .085f, .075f, Vec3(0, 0, 1), ink::lampRed);
            lensOne(p, Vec3(e * .92f, 2.74f, -5.265f), .085f, .075f, Vec3(0, 0, -1), ink::lampRed);
        });
}

void coach(Maker& m) {
    static const Vec3 paint[] = { Vec3(.62f, .63f, .64f), Vec3(.05f, .10f, .22f), Vec3(.36f, .08f, .12f) }, wave[] = { Vec3(.05f, .28f, .34f), Vec3(.60f, .46f, .14f), ink::cream };
    static const char* const name[] = { "SEABOARD EXPRESS", "NIGHT OWL COACHES", "HUDSON & CAPE" };
    const Vec3 col = paint[m.look], two = wave[m.look];
    m.body([&](Kit& k) {
        Shell s;
        s.top = { { 6.00f, 1.42f }, { 5.86f, 2.30f }, { 5.52f, 3.24f }, { 5.18f, 3.46f }, { -5.6f, 3.50f }, { -6.00f, 3.30f } };
        s.bottom = { { 6.00f, .48f }, { 5.7f, .34f }, { -5.3f, .36f }, { -6.00f, .60f } };
        s.wide = 1.26f; s.belt = 1.45f; s.lean = .10f; s.crown = .12f; s.nose = .16f; s.tail = .10f; s.round = .7f; s.tuck = .04f;
        s.arches = { { m.size.front, m.size.wheel, m.size.wheel + .08f }, { m.size.rear, m.size.wheel, m.size.wheel + .08f }, { m.size.rear - 1.28f, m.size.wheel, m.size.wheel + .08f } };
        s.bands = { { .46f, ink::dark } };
        s.col = col;
        k.shell(s);
        k.screen(s, { 5.99f, 1.46f }, { 5.53f, 3.20f }, .03f);
        // One dark band of glass, thin joints in it, sweeping down behind the driver.
        k.patch(s, 0, { 5.10f, 1.72f }, { -5.40f, 2.02f }, { -5.40f, 2.98f }, { 5.10f, 2.98f }, ink::black, .006f);
        const int n = 7;
        for (int i = 0; i < n; ++i) {
            const float a = 5.02f - 1.48f * (float)i, b = a - 1.43f;
            k.patch(s, 0, { a, 1.95f }, { b, 2.02f }, { b, 2.92f }, { a, 2.92f }, ink::glass, .012f);
            if (k.fine) k.patch(s, 0, { a - .25f, 2.40f }, { a - .55f, 2.40f }, { a - .85f, 2.90f }, { a - .55f, 2.90f }, ink::glass * 1.8f, .015f);
        }
        faces(k, s.width(1, 2.2f) + .014f, 2.24f, 4.35f, .84f, 11, 0x2DD);
        // The livery: three sweeps of colour rising to the back.
        for (int i = 0; i < 3; ++i) {
            const float z = -1.1f - .9f * (float)i;
            k.patch(s, 0, { z, .86f }, { z - .62f, .86f }, { z - 1.72f, 1.94f }, { z - 1.10f, 1.94f }, i == 1 ? two * .75f : two, .007f);
        }
        k.sides(s.width(1.2f, 1.4f), 1.42f, 1.30f, .30f, name[m.look], two, 4.0f);
        k.stripe(s, 0, 5.4f, -5.8f, .70f, .74f, two);
        // Luggage doors, the way in, the flaps at the back.
        for (float z : { 2.75f, 1.40f, .05f, -1.30f }) k.seam(s, 0, z, .48f, 1.16f);
        if (k.fine) for (float z : { 2.08f, .72f, -.62f }) k.pair(s.width(z, .70f) + .008f, .84f, z, .010f, .018f, .08f, ink::dark);
        k.patch(s, 1, { 5.42f, .46f }, { 4.52f, .46f }, { 4.52f, 2.66f }, { 5.32f, 2.66f }, ink::black, .008f);
        for (float f : { 1.0f, -1.0f }) {
            const Vec3 at = f > 0 ? Vec3(0, 3.35f, 5.365f) : Vec3(0, 2.62f, -6.012f);
            k.letters(at + (f > 0 ? Vec3(0, .012f, .02f) : Vec3()), Vec3(-f, 0, 0), f > 0 ? normalize(Vec3(0, .54f, -.84f)) : Vec3(0, 1, 0), f > 0 ? .17f : .20f, name[m.look], two, 1.8f);
        }
        k.box(0, 3.02f, -6.005f, .84f, .20f, .012f, ink::glass);
        if (k.fine) for (int i = 0; i < 6; ++i) k.box(0, 1.10f + .10f * (float)i, -6.008f, .66f, .025f, .010f, ink::dark);
        k.soft(Vec3(0, .52f, 5.98f), Vec3(1.10f, .15f, .08f), .07f, col * .85f);
        k.soft(Vec3(0, .58f, -5.98f), Vec3(1.14f, .13f, .08f), .06f, ink::dark);
        k.letters(Vec3(0, 1.12f, 6.012f), Vec3(-1, 0, 0), Vec3(0, 1, 0), .15f, m.look == 0 ? "SEABOARD" : m.look == 1 ? "NIGHT OWL" : "H & C", two);
        k.plate(.84f, 6.012f, 1, "IC 30 551");
        k.plate(.88f, -6.02f, -1, "IC 30 551");
        k.soft(Vec3(0, 3.58f, -3.2f), Vec3(.80f, .08f, 1.2f), .12f, col * .95f);
        // Mirrors that hang down like a beetle's horns.
        for (float e : { -1.0f, 1.0f }) {
            k.bar(Vec3(e * 1.06f, 3.22f, 5.56f), Vec3(e * 1.24f, 3.10f, 6.12f), .035f, ink::black);
            k.bar(Vec3(e * 1.24f, 3.10f, 6.12f), Vec3(e * 1.27f, 2.72f, 6.22f), .035f, ink::black);
            k.soft(Vec3(e * 1.27f, 2.48f, 6.22f), Vec3(.10f, .24f, .055f), .04f, ink::black);
        }
        if (k.fine) for (float z : { m.size.rear, m.size.rear - 1.28f, m.size.front }) k.bar(Vec3(-.9f, m.size.wheel, z), Vec3(.9f, m.size.wheel, z), .07f, ink::black, 6);
    });
    WagonPiece& door = m.piece(WagonMove::Slide, [&](Kit& k) {       // out and forwards along the side
        k.box(0, 1.56f, 0, .018f, 1.06f, .43f, col);
        k.box(.022f, 1.90f, 0, .006f, .64f, .35f, ink::glass);
        k.bar(Vec3(.03f, .95f, .30f), Vec3(.03f, 1.15f, .30f), .012f, ink::chrome);
    });
    door.at = { { Vec3(1.265f, 0, 4.96f) } };
    door.axis = Vec3(.10f, 0, .86f); door.to = 1.0f;
    m.wheels({ m.size.front }, 1.21f, .30f, Hub::Lorry, WagonMove::Steer, false, ink::chrome * .9f);
    m.wheels({ m.size.rear, m.size.rear - 1.28f }, 1.22f, .50f, Hub::Dual, WagonMove::Roll, false, ink::chrome * .9f);
    m.lights({ .92f, .92f, 6.005f, 1.02f, 1.36f, -6.012f, .15f, .08f });
    m.lamps(WagonMove::Head, [&](NyPart& p) {
        for (float e : { -1.0f, 1.0f }) for (float z : { 4.0f, 0.0f, -4.6f }) lensOne(p, Vec3(e * 1.275f, 1.30f, z), .05f, .02f, Vec3(e, 0, 0), ink::lampAmber * .7f);
    });
}

} // namespace nywagon
} // namespace pm
