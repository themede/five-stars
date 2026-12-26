// NyWagonCars.cpp - a patrol car, a patrol van, a food truck; and the plain saloon a
// tow truck takes away.
#include "NyWagonKit.h"
#include <cmath>

namespace pm {
namespace nywagon {
using namespace nymesh;

namespace {
struct Saloon { Shell body, cabin; };
// The one shape both the patrol car and the towed one are cut from.
Saloon saloonShape(const Vec3& low, const Vec3& roof) {
    Saloon s;
    const WagonSize& z = wagonSize(WagonKind::PoliceCar);
    Shell& b = s.body;
    b.top = { { 2.48f, .60f }, { 2.42f, .72f }, { 2.10f, .84f }, { 1.02f, .97f }, { .85f, 1.00f }, { -1.62f, 1.03f }, { -2.32f, .98f }, { -2.46f, .86f } };
    b.bottom = { { 2.48f, .34f }, { 2.20f, .22f }, { -2.15f, .24f }, { -2.46f, .40f } };
    b.wide = .94f; b.belt = .68f; b.tuck = .07f; b.lean = .05f; b.crown = .05f; b.nose = .26f; b.tail = .20f; b.round = .62f;
    b.arches = { { z.front, z.wheel, z.wheel + .055f }, { z.rear, z.wheel, z.wheel + .055f } };
    b.bands = { { .30f, ink::dark } };
    b.col = low; b.roof = low;
    Shell& c = s.cabin;
    c.top = { { 1.04f, .96f }, { .24f, 1.38f }, { -.02f, 1.45f }, { -.70f, 1.46f }, { -1.04f, 1.40f }, { -1.80f, 1.01f } };
    c.bottom = { { 1.04f, .94f }, { -1.80f, .94f } };
    c.wide = .86f; c.belt = .96f; c.lean = .23f; c.crown = .05f; c.col = low; c.roof = roof; c.closed = false;
    return s;
}
void saloonTrim(Kit& k, const Saloon& s, bool plain) {
    const Shell &b = s.body, &c = s.cabin;
    k.screen(c, { 1.02f, .97f }, { .24f, 1.38f }, .02f);
    k.slope(c, { -1.72f, 1.05f }, { -1.08f, 1.385f }, .05f, ink::glass, .010f);
    k.window(c, 0, { .80f, 1.03f }, { -.26f, 1.03f }, { -.26f, 1.365f }, { .16f, 1.365f });
    k.window(c, 0, { -.36f, 1.03f }, { -1.40f, 1.05f }, { -1.02f, 1.335f }, { -.36f, 1.365f });
    for (float z : { .92f, -.31f }) k.seam(b, 0, z, .32f, .98f);
    k.seam(b, 0, -1.20f, .68f, .98f);
    if (k.fine) {
        for (float z : { -.14f, -1.08f }) k.pair(b.width(z, .86f) + .010f, .86f, z, .012f, .018f, .08f, plain ? b.col * .9f : ink::black);
        k.patch(b, 0, { 1.05f, .295f }, { -.98f, .295f }, { -.98f, .325f }, { 1.05f, .325f }, ink::black, .008f);
        for (float e : { -1.0f, 1.0f }) block(k.metal(), Vec3(e * 1.00f, 1.02f, .78f), Vec3(.09f, 0, 0), Vec3(0, .055f, 0), Vec3(0, 0, .05f), plain ? b.col : ink::black);
        k.box(0, .47f, 2.495f, .52f, .075f, .014f, ink::black);
        for (int i = 0; i < 3; ++i) k.box(0, .43f + .04f * (float)i, 2.51f, .50f, .006f, .008f, ink::grey);
        k.box(0, .62f, 2.488f, .36f, .025f, .010f, ink::chrome);
        k.box(0, .52f, -2.475f, .62f, .07f, .012f, ink::black);
        for (float x : { -.52f, .52f }) k.bar(Vec3(x, .27f, -2.30f), Vec3(x, .27f, -2.50f), .032f, ink::chrome);
    } else k.pair(.98f, 1.02f, .78f, .07f, .05f, .04f, ink::black);
}
void saloonLamps(Maker& m) { m.lights({ .66f, .635f, 2.455f, .68f, .74f, -2.472f, .15f, .055f }); }
} // namespace

void saloon(Kit& k, const Vec3& paint) {
    const Saloon s = saloonShape(paint, paint);
    k.shell(s.body);
    k.shell(s.cabin);
    saloonTrim(k, s, true);
    const WagonSize& z = wagonSize(WagonKind::PoliceCar);
    k.pair(.66f, .68f, 2.40f, .16f, .055f, .05f, ink::chrome);
    k.pair(.66f, .78f, -2.42f, .16f, .055f, .04f, ink::red);
    for (float at : { z.front, z.rear }) for (float e : { -1.0f, 1.0f }) {
        const size_t from = k.metal().verts.size();
        wheel(k, z.wheel, .22f, Hub::Car);
        for (size_t i = from; i < k.metal().verts.size(); ++i) {
            SimpleVertex& v = k.metal().verts[i];
            if (e < 0) { v.pos.x = -v.pos.x; v.pos.z = -v.pos.z; v.nrm.x = -v.nrm.x; v.nrm.z = -v.nrm.z; }
            v.pos += Vec3(e * .80f, z.wheel, at);
        }
    }
    k.plate(.52f, -2.49f, -1, "KLR 402");
}

void patrolCar(Maker& m) {
    static const char* const unit[] = { "1147", "2903", "4418" };
    m.body([&](Kit& k) {
        const Saloon s = saloonShape(ink::white, ink::white);
        k.shell(s.body);
        k.shell(s.cabin);
        // Two blue lines that sweep up over the back wheel.
        k.stripe(s.body, 0, 2.10f, -2.28f, .755f, .815f, ink::blue);
        k.stripe(s.body, 0, 1.05f, -.95f, .835f, .855f, ink::lampBlue * .55f);
        saloonTrim(k, s, false);
        k.sides(.945f, .60f, -.02f, .185f, "CITY POLICE", ink::blue);
        k.sides(.935f, .60f, -1.98f, .10f, unit[m.look], ink::navy);
        k.letters(Vec3(0, 1.472f, -.36f), Vec3(1, 0, 0), Vec3(0, 0, 1), .36f, unit[m.look], ink::navy);
        k.letters(Vec3(0, .80f, -2.478f), Vec3(1, 0, 0), Vec3(0, 1, 0), .10f, "POLICE", ink::blue);
        k.box(0, 1.50f, -.02f, .58f, .02f, .13f, ink::black);
        k.box(0, 1.555f, -.02f, .10f, .045f, .11f, ink::dark);
        k.plate(.53f, -2.495f, -1, "PD 1147");
        if (k.fine) {
            k.bars(Vec3(.30f, .30f, 2.56f), Vec3(.30f, .74f, 2.56f), .028f, ink::black);      // the push bar
            k.bar(Vec3(-.42f, .62f, 2.57f), Vec3(.42f, .62f, 2.57f), .024f, ink::black);
            k.bar(Vec3(-.42f, .40f, 2.57f), Vec3(.42f, .40f, 2.57f), .024f, ink::black);
            rod(k.metal(), Vec3(-.90f, 1.10f, .84f), Vec3(-.90f, 1.10f, .96f), .05f, .07f, ink::chrome, 10);   // the spotlight
            k.bar(Vec3(.42f, 1.02f, -1.95f), Vec3(.40f, 1.55f, -2.05f), .006f, ink::black);
        }
    });
    m.wheels({ m.size.front }, .915f, .23f, Hub::Car, WagonMove::Steer);
    m.wheels({ m.size.rear }, .915f, .23f, Hub::Car, WagonMove::Roll);
    saloonLamps(m);
    for (float e : { -1.0f, 1.0f })
        m.lamps(e < 0 ? WagonMove::FlashA : WagonMove::FlashB, [&](NyPart& p) {
            const Vec3 col = e < 0 ? ink::lampRed : ink::lampBlue;
            lensBox(p, Vec3(e * .36f, 1.565f, -.02f), Vec3(.22f, .05f, .12f), col);
            lensOne(p, Vec3(e * .20f, .50f, 2.525f), .06f, .025f, Vec3(0, 0, 1), col);
            lensOne(p, Vec3(e * .34f, 1.17f, -1.56f), .10f, .025f, normalize(Vec3(0, .6f, -1)), col);
        });
}

void patrolVan(Maker& m) {
    static const char* const unit[] = { "8032", "8117", "8240" };
    m.body([&](Kit& k) {
        Shell s;
        s.top = { { 2.90f, .92f }, { 2.82f, 1.08f }, { 1.98f, 1.30f }, { 1.36f, 2.18f }, { 1.10f, 2.36f }, { -2.70f, 2.36f }, { -2.90f, 2.26f } };
        s.bottom = { { 2.90f, .44f }, { 2.62f, .32f }, { -2.90f, .34f } };
        s.wide = 1.01f; s.belt = .95f; s.tuck = .05f; s.lean = .13f; s.crown = .08f; s.nose = .20f; s.tail = .05f; s.round = .5f;
        s.arches = { { m.size.front, m.size.wheel, m.size.wheel + .07f }, { m.size.rear, m.size.wheel, m.size.wheel + .07f } };
        s.bands = { { .46f, ink::dark } };
        k.shell(s);
        k.stripe(s, 0, 2.50f, -2.86f, 1.12f, 1.20f, ink::blue);
        k.stripe(s, 0, 2.40f, -2.86f, 1.05f, 1.075f, ink::lampBlue * .55f);
        k.screen(s, { 1.98f, 1.30f }, { 1.36f, 2.18f }, .02f);
        k.window(s, 0, { 1.62f, 1.36f }, { .72f, 1.36f }, { .72f, 2.05f }, { 1.22f, 2.05f });
        for (float z : { .46f, -1.02f }) k.window(s, 0, { z, 1.40f }, { z - 1.22f, 1.40f }, { z - 1.22f, 2.02f }, { z, 2.02f });
        for (float z : { 1.52f, .60f, -.88f }) k.seam(s, 0, z, .48f, 2.16f);
        k.sides(1.01f, .78f, .12f, .25f, "CITY POLICE", ink::blue);
        k.sides(1.01f, .78f, -2.36f, .13f, unit[m.look], ink::navy);
        k.letters(Vec3(0, 2.372f, -1.0f), Vec3(1, 0, 0), Vec3(0, 0, 1), .5f, unit[m.look], ink::navy);
        k.grille(.56f, .84f, .48f, 2.905f, 4, ink::grey);
        k.soft(Vec3(0, .44f, 2.90f), Vec3(.94f, .10f, .08f), .06f, ink::dark);
        k.soft(Vec3(0, .44f, -2.92f), Vec3(.98f, .09f, .07f), .04f, ink::dark);
        k.mirror(.97f, 1.50f, 1.66f, .28f);
        for (float e : { -1.0f, 1.0f }) k.box(e * .44f, 1.72f, -2.905f, .33f, .30f, .010f, ink::glass);
        if (k.fine) {
            k.box(0, 1.42f, -2.905f, .008f, .86f, .006f, ink::black);
            for (float e : { -1.0f, 1.0f }) k.box(e * .08f, 1.16f, -2.915f, .025f, .08f, .016f, ink::black);
            for (int i = 0; i < 5; ++i) for (float e : { -1.0f, 1.0f }) k.bar(Vec3(e * 1.005f, 1.44f + .13f * (float)i, .42f), Vec3(e * .985f, 1.44f + .13f * (float)i, -2.18f), .008f, ink::silver);
        }
        k.letters(Vec3(0, 2.15f, -2.912f), Vec3(1, 0, 0), Vec3(0, 1, 0), .13f, "POLICE", ink::blue);
        k.plate(.66f, -2.915f, -1, "PD 8032");
        k.box(0, 2.42f, .86f, .72f, .03f, .15f, ink::black);
    });
    m.wheels({ m.size.front }, .97f, .24f, Hub::Van, WagonMove::Steer);
    m.wheels({ m.size.rear }, .97f, .24f, Hub::Van, WagonMove::Roll);
    m.lights({ .74f, .80f, 2.905f, .90f, 1.10f, -2.918f, .13f, .08f });
    for (float e : { -1.0f, 1.0f })
        m.lamps(e < 0 ? WagonMove::FlashA : WagonMove::FlashB, [&](NyPart& p) {
            const Vec3 col = e < 0 ? ink::lampRed : ink::lampBlue;
            lensBox(p, Vec3(e * .40f, 2.50f, .86f), Vec3(.28f, .055f, .14f), col);
            lensOne(p, Vec3(e * .84f, 2.20f, -2.912f), .06f, .05f, Vec3(0, 0, -1), col);
        });
}

void foodTruck(Maker& m) {
    static const Vec3 paint[] = { Vec3(.58f, .14f, .09f), Vec3(.10f, .36f, .36f), Vec3(.62f, .44f, .10f) }, stripe[] = { ink::cream, ink::white, Vec3(.40f, .10f, .08f) };
    static const char* const name[] = { "TACO COMET", "NOODLE DOCK", "WAFFLE WAGON" };
    static const char* const line[] = { "TACOS - ELOTE", "RAMEN - BUNS", "SWEET & SAVORY" };
    const Vec3 col = paint[m.look], two = stripe[m.look];
    const float x = m.size.wide - .02f;
    const float z0 = 1.05f, z1 = -1.75f, y0 = 1.42f, y1 = 2.30f;       // the hatch, on the kerb side
    m.body([&](Kit& k) {
        // A step van: flat face, tall box, the two in one. The hatch is a hole in its side.
        Shell s;
        s.top = { { 3.40f, 1.02f }, { 3.30f, 1.30f }, { 2.92f, 2.44f }, { 2.70f, 2.74f }, { -3.40f, 2.74f } };
        s.bottom = { { 3.40f, .46f }, { 3.0f, .40f }, { -3.40f, .44f } };
        s.wide = x; s.belt = 1.0f; s.tuck = .03f; s.lean = .02f; s.crown = .07f; s.nose = .16f; s.round = .4f;
        s.arches = { { m.size.front, m.size.wheel, m.size.wheel + .09f }, { m.size.rear, m.size.wheel, m.size.wheel + .09f } };
        s.bands = { { .52f, ink::dark }, { 1.02f, two } };
        s.col = col; s.roof = ink::silver;
        k.shell(s);
        k.screen(s, { 3.28f, 1.34f }, { 2.94f, 2.40f }, .02f);
        k.window(s, 0, { 2.86f, 1.42f }, { 2.10f, 1.42f }, { 2.10f, 2.20f }, { 2.70f, 2.20f });
        for (float z : { 2.98f, 1.98f }) k.seam(s, 0, z, .56f, 2.42f);
        // Behind the hatch: a lit kitchen, painted a hand's breadth in.
        const float h = x + .010f;
        k.box(h, .5f * (y0 + y1), .5f * (z0 + z1), .012f, .5f * (y1 - y0) + .05f, .5f * (z0 - z1) + .05f, ink::silver);
        k.box(h + .014f, .5f * (y0 + y1), .5f * (z0 + z1), .004f, .5f * (y1 - y0), .5f * (z0 - z1), Vec3(.16f, .125f, .09f));
        if (k.fine) {
            for (int i = 0; i < 6; ++i) k.box(h + .022f, 2.10f, z0 - .32f - .43f * (float)i, .006f, .12f, .10f, i % 3 == 0 ? ink::silver : i % 3 == 1 ? ink::wood : ink::red);
            k.box(h + .022f, 1.95f, .5f * (z0 + z1), .008f, .012f, .5f * (z0 - z1), ink::silver);
            k.box(h + .020f, 1.60f, -.95f, .006f, .18f, .42f, ink::silver);
        }
        k.box(h + .16f, y0 - .04f, .5f * (z0 + z1), .17f, .022f, .5f * (z0 - z1), ink::silver);        // the counter
        if (k.fine) for (int i = 0; i < 4; ++i) rod(k.metal(), Vec3(h + .20f, y0 - .02f, .8f - .10f * (float)i), Vec3(h + .20f, y0 + .13f, .8f - .10f * (float)i), .030f, .018f, i % 2 ? ink::red : ink::yellow, 8);
        k.letters(Vec3(x + .010f, 2.52f, -.35f), Vec3(0, 0, 1), Vec3(0, 1, 0), .27f, name[m.look], two, 2.7f);
        k.letters(Vec3(x + .012f, 1.18f, -.35f), Vec3(0, 0, 1), Vec3(0, 1, 0), .15f, line[m.look], ink::white, 2.6f);
        k.letters(Vec3(-x - .012f, 2.05f, -.70f), Vec3(0, 0, -1), Vec3(0, 1, 0), .52f, name[m.look], two, 4.4f);
        k.letters(Vec3(-x - .012f, 1.42f, -.70f), Vec3(0, 0, -1), Vec3(0, 1, 0), .24f, line[m.look], ink::white);
        k.letters(Vec3(0, 2.16f, -3.412f), Vec3(1, 0, 0), Vec3(0, 1, 0), .20f, name[m.look], two, 1.7f);
        // The board with what there is to eat, beside the hatch.
        k.box(h, 1.78f, -2.42f, .012f, .42f, .30f, ink::dark);
        if (k.fine) for (int i = 0; i < 6; ++i) { k.box(h + .014f, 2.08f - .12f * (float)i, -2.38f, .003f, .016f, .20f, ink::cream); k.box(h + .014f, 2.08f - .12f * (float)i, -2.62f, .003f, .016f, .035f, ink::yellow); }
        k.grille(.62f, .92f, .50f, 3.405f, 4, ink::chrome);
        k.soft(Vec3(0, .50f, 3.42f), Vec3(1.05f, .11f, .08f), .06f, ink::chrome * .8f);
        k.soft(Vec3(0, .48f, -3.42f), Vec3(1.10f, .08f, .10f), .04f, ink::dark);
        k.box(0, 1.50f, -3.408f, .40f, .92f, .008f, col * .88f);
        k.plate(.72f, -3.42f, -1, "FT 30 118");
        k.mirror(1.05f, 1.86f, 3.00f, .40f);
        // The roof: a fan, a flue, the gas.
        k.soft(Vec3(-.35f, 2.86f, .4f), Vec3(.34f, .13f, .34f), .08f, ink::silver);
        rod(k.metal(), Vec3(.45f, 2.72f, -1.3f), Vec3(.45f, 3.06f, -1.3f), .10f, .10f, ink::silver, k.fine ? 12 : 5);
        if (k.fine) lathe(k.metal(), Vec3(.45f, 3.06f, -1.3f), { { .16f, .02f }, { .18f, .05f }, { 0, .13f } }, ink::silver, 12);
        for (float e : { -1.0f, 1.0f }) rod(k.metal(), Vec3(e * .28f, .72f, -3.56f), Vec3(e * .28f, 1.18f, -3.56f), .13f, .12f, ink::white, k.fine ? 12 : 5);
        k.box(0, .66f, -3.60f, .56f, .03f, .20f, ink::dark);
        if (k.fine) for (float z : { m.size.rear, m.size.front }) k.bar(Vec3(-.8f, m.size.wheel, z), Vec3(.8f, m.size.wheel, z), .06f, ink::black, 6);
    });
    // The flap: shut it is the wall, open it is an awning with a striped skirt.
    WagonPiece& flap = m.piece(WagonMove::Hinge, [&](Kit& k) {
        const float w = .5f * (z0 - z1), d = y1 - y0;
        k.box(0, -.5f * d, 0, .014f, .5f * d, w, col);
        for (int i = 0; i < 12; ++i) k.box(.016f, -.5f * d, -w + 2 * w * ((float)i + .5f) / 12.0f, .003f, .5f * d - .02f, w / 12.0f, i % 2 ? two : col);
        for (int i = 0; i < 12; ++i) block(k.metal(), Vec3(.05f, -d - .012f, -w + 2 * w * ((float)i + .5f) / 12.0f), Vec3(.09f, 0, 0), Vec3(0, .008f, 0), Vec3(0, 0, w / 12.0f), i % 2 ? two : col);
    });
    flap.at = { { Vec3(x + .040f, y1 + .03f, .5f * (z0 + z1)) } };
    flap.axis = Vec3(0, 0, 1); flap.from = 0.0f; flap.to = 1.45f;
    // The cook, at the hatch while it is open; and a string of bulbs.
    m.piece(WagonMove::Aside, [&](Kit& k) {
        Figure f;
        f.hip = Vec3(.90f, 1.18f, .15f); f.chest = Vec3(1.06f, 1.62f, .15f); f.head = Vec3(1.13f, 1.90f, .15f);
        f.foot[0] = Vec3(.8f, .7f, .05f); f.foot[1] = Vec3(.8f, .7f, .25f); f.legs = false;
        f.hand[0] = Vec3(1.34f, 1.46f, -.05f); f.hand[1] = Vec3(1.34f, 1.46f, .32f);
        f.coat = ink::white * .95f; f.hat = ink::red; f.hatKind = 4; f.skin = ink::skinDark * 1.3f;
        WagonSitter who; who.stands = true; who.part = 1;
        m.person(k, f, who, WagonMove::Aside);
    }, 90.0f);
    m.lamps(WagonMove::Aside, [&](NyPart& p) {
        for (int i = 0; i < 9; ++i) lensBox(p, Vec3(x + .42f, y1 + .06f, z0 - .15f - .31f * (float)i), Vec3(.03f, .03f, .03f), Vec3(1.0f, .72f, .32f));
        lensOne(p, Vec3(x + .030f, 2.26f, .5f * (z0 + z1)), .5f * (z0 - z1) - .1f, .025f, Vec3(1, 0, 0), Vec3(1.0f, .86f, .62f));
    }).part.range = 160.0f;
    m.wheels({ m.size.front }, 1.06f, .24f, Hub::Van, WagonMove::Steer);
    m.wheels({ m.size.rear }, 1.10f, .44f, Hub::Dual, WagonMove::Roll);
    m.lights({ .80f, .80f, 3.41f, .94f, .92f, -3.412f, .11f, .08f });
}

} // namespace nywagon
} // namespace pm
