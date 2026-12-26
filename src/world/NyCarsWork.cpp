// NyCarsWork.cpp - the cars that earn their keep: pickups, vans, lorries, the cab, the
// limousine, and the last one anybody rides in.
#include "NyCarsList.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nycars {

// Where the cabin's wall is at (z, y): what a painter of signs leans his ladder on.
static Vec3 panel(const Build& b, float z, float y, float lift) {
    const float ub = b.base.uz(z), ur = b.roof.uz(z), y0 = b.house(ub, ur, 0).y, y1 = b.house(ub, ur, 1).y;
    return b.house(ub, ur, clampf((y - y0) / (y1 - y0), 0, 1), lift);
}
// The same words on both sides, each to be read from its own.
static void signs(Build& b, const char* text, float z, float y, float high, const Vec3& col, float x = 0) {
    if (b.lod) return;
    const Vec3 lo = x > 0 ? Vec3(x, y - .1f, z) : panel(b, z, y - .1f, .006f), hi = x > 0 ? Vec3(x, y + .1f, z) : panel(b, z, y + .1f, .006f);
    const Vec3 at = (lo + hi) * .5f, up = normalizeSafe(hi - lo, Vec3(0, 1, 0));
    b.both = false;
    b.letters(text, at, Vec3(0, 0, 1), up, high, col);
    b.letters(text, Vec3(-at.x, at.y, at.z), Vec3(0, 0, -1), Vec3(-up.x, up.y, up.z), high, col);
    b.both = true;
}
// A stripe along the wall of a van.
static void stripe(Build& b, float z0, float z1, float y0, float y1, const Vec3& col) {
    if (b.lod == 2) return;
    const int k = b.lod ? 2 : 4;
    for (int i = 0; i < k; ++i) {
        const float a = lerpf(z0, z1, (float)i / (float)k), c = lerpf(z0, z1, (float)(i + 1) / (float)k);
        b.quad(b.m.trim, Vec3(1, 0, 0), panel(b, a, y0, .004f), panel(b, c, y0, .004f), panel(b, c, y1, .004f), panel(b, a, y1, .004f), col);
    }
}
// What a lorry's body stands on: two rails, the axle, a tank, flaps, lamps on the tail.
static void chassis(Build& b, float from) {
    const Shape& s = b.s;
    const float to = s.chassis;
    const Vec3 mid(0, 0, .5f * (from + to));
    b.box(b.m.trim, mid + Vec3(.36f, .66f, 0), Vec3(.04f, .09f, .5f * (from - to)), ink::iron * .5f);
    if (b.lod == 2) return;
    b.rod(b.m.trim, Vec3(0, s.info.wheel, s.info.axleR), Vec3(s.info.track - .1f, s.info.wheel, s.info.axleR), .06f, ink::iron * .5f, 6);
    b.box(b.m.trim, Vec3(s.info.track - .13f, s.info.wheel + .02f, s.info.axleR - s.info.wheel - .16f), Vec3(.15f, .24f, .008f), ink::rubber);
    const float zt = .5f * (from + s.info.axleR + s.info.wheel) + .1f;
    b.box(b.m.gloss, Vec3(.70f, .60f, zt), Vec3(.19f, .17f, .32f), ink::alloy * .8f);
    b.box(b.m.trim, Vec3(.42f, .52f, to + .03f), Vec3(.42f, .05f, .04f), ink::iron * .6f);
    const Vec3 back(0, 0, -1);
    const Vec3 lamp(.80f, .66f, to);
    b.box(b.m.trim, lamp, Vec3(.16f, .065f, .03f), ink::plastic);
    auto lens = [&](SimpleMeshData& m, float x0, float x1, float z, const Vec3& col) {
        b.quad(m, back, Vec3(x0, .61f, to - z), Vec3(x1, .61f, to - z), Vec3(x1, .71f, to - z), Vec3(x0, .71f, to - z), col);
    };
    lens(b.m.gloss, .74f, .95f, .032f, ink::red);
    lens(b.m.gloss, .65f, .735f, .032f, ink::amber);
    lens(b.m.lit[(int)NyCarLamp::Tail], .74f, .95f, .036f, ink::body);
    lens(b.m.lit[(int)NyCarLamp::Stop], .74f, .95f, .038f, ink::body);
    b.both = false;
    lens(b.m.lit[(int)NyCarLamp::TurnRight], .65f, .735f, .036f, ink::body);
    b.both = true;
    b.m.tailAt[1] = Vec3(.84f, .66f, to - .06f);
    b.m.tailAt[0] = Vec3(-.84f, .66f, to - .06f);
}

// ================================ pickups ====================================
Shape haymaker() {
    Shape s = start("Halden", "Haymaker", 2013, NyCarSort::Pickup, 5.62f, 2.00f, 1.89f, 1.76f, -1.70f, .400f, 2250, 5, paint::white, paint::red, paint::graphite, paint::navy);
    s.tub.cfx = .15f; s.tub.cfz = .15f; s.tub.crx = .09f; s.tub.crz = .07f; s.tub.bowF = .09f; s.tub.bowR = .02f; s.tub.taperF = .05f; s.tub.taperR = .02f;
    s.top = { { 2.81f, 1.04f }, { 2.2f, 1.13f }, { 1.3f, 1.18f }, { -.8f, 1.19f }, { -2.81f, 1.20f } };
    s.low = { { 2.81f, .38f }, { 2.1f, .36f }, { -2.1f, .38f }, { -2.81f, .50f } };
    s.round = .05f; s.nose = .02f; s.bulge = .035f; s.flare = .028f; s.crease = .62f; s.crownR = .0f; s.gapR = .075f;
    screens(s, 1.42f, .80f, -.60f, -.74f, .66f);
    s.bow3 = .03f; s.bow2 = .03f; s.pillarR = .09f; s.roofRound = .06f;
    s.win = { { 1.10f, .60f }, { .20f, .16f }, { -.56f, -.48f } };
    s.doors = { 1.22f, .18f, -.64f };
    s.bed0 = -.86f; s.bed1 = -2.66f; s.bedY = .72f;
    s.head = Head::Square; s.headY = .90f; s.headX = .76f; s.headW = .16f; s.headH = .125f;
    s.tailLamp = Tail::Tall; s.tailY = .97f; s.tailH = .19f;
    s.grille = Grille::Bars; s.grilleY = .88f; s.grilleH = .15f; s.grilleX = .52f;
    s.bumper = Bumper::Blade; s.bumpY = .60f; s.bumpH = .085f; s.rim = Rim::Star5; s.tread = .26f; s.handle = 1.02f; s.trimCol = ink::plastic;
    s.rows = { .46f, -.20f }; s.seatCol = Vec3(.14f, .13f, .12f); s.floorY = .52f;
    s.extra = [](Build& b) {                             // a tool chest across the bed, and what was not put in it
        if (b.lod == 2 || !b.m.look) return;
        b.box(b.m.gloss, Vec3(0, 1.06f, -1.12f), Vec3(.80f, .14f, .20f), ink::alloy * .8f);
        if (b.lod) return;
        b.both = false;
        for (int i = 0; i < 4; ++i) b.box(b.m.trim, Vec3(-.35f + .17f * (float)i, .78f + .045f * (float)(i & 1), -1.98f), Vec3(.07f, .02f, .62f), ink::wood * (1.4f + .2f * (float)i));
        b.ringOf(b.m.trim, Vec3(.50f, .80f, -1.75f), Vec3(0, 1, 0), .10f, .20f, .06f, Vec3(.60f, .20f, .03f), 12);
        b.both = true;
    };
    return s;
}
Shape stevedore() {
    Shape s = start("Castellan", "Stevedore", 1972, NyCarSort::Pickup, 5.30f, 1.96f, 1.77f, 1.72f, -1.44f, .375f, 1780, 3, paint::sky, paint::green, paint::orange, paint::cream);
    chrome(s, Bumper::Blade);
    s.tub.cfx = .12f; s.tub.cfz = .12f; s.tub.crx = .08f; s.tub.crz = .06f; s.tub.bowF = .05f; s.tub.bowR = .015f; s.tub.taperF = .04f; s.tub.taperR = .015f;
    s.top = { { 2.65f, 1.04f }, { 1.7f, 1.10f }, { .9f, 1.12f }, { -2.65f, 1.12f } };
    s.low = { { 2.65f, .40f }, { 2, .36f }, { -2, .37f }, { -2.65f, .46f } };
    s.crease = .76f; s.bone = .012f; s.round = .045f; s.crownR = 0; s.gapR = .075f; s.crownF = .05f; s.valley = .012f;
    screens(s, 1.02f, .62f, -.34f, -.52f, .66f);
    s.bow3 = .02f; s.bow2 = .02f; s.bow0 = .16f; s.pillarR = .09f; s.roofRound = .08f; s.roofCol = ink::white;
    s.win = { { .74f, .42f }, { -.28f, -.22f } };
    s.doors = { .88f, -.36f };
    s.bed0 = -.68f; s.bed1 = -2.54f; s.bedY = .70f;
    s.head = Head::Round; s.headY = .84f; s.headX = .76f; s.headH = .095f;
    s.tailLamp = Tail::Small; s.tailY = .88f; s.tailX = .88f; s.tailW = .055f; s.tailH = .10f;
    s.grille = Grille::Egg; s.grilleY = .84f; s.grilleH = .11f; s.grilleX = .52f;
    s.bumpY = .57f; s.bumpH = .075f; s.rim = Rim::Dish; s.rimCol = ink::white * .8f; s.tread = .20f; s.handle = .97f; s.rubStrip = .905f;
    s.rows = { .22f }; s.frontBench = 1; s.seatCol = Vec3(.20f, .10f, .05f); s.floorY = .48f;
    s.extra = [](Build& b) {                             // rails of ash round the bed, crates in it
        if (b.lod == 2) return;
        const float y = 1.12f;
        for (float z : { -.80f, -1.60f, -2.42f }) b.box(b.m.trim, Vec3(.88f, y + .17f, z), Vec3(.018f, .18f, .03f), ink::wood * 1.5f);
        for (float h : { .18f, .31f }) b.box(b.m.trim, Vec3(.90f, y + h, -1.61f), Vec3(.012f, .035f, .86f), ink::wood * 1.7f);
        if (!b.m.look) return;
        b.both = false;
        for (int i = 0; i < 5; ++i) b.box(b.m.trim, Vec3(-.48f + .48f * (float)(i % 3), .88f + .32f * (float)(i / 3), -1.05f - .10f * (float)(i / 3)), Vec3(.21f, .15f, .16f), Vec3(.38f, .25f, .12f) * (.8f + .1f * (float)i));
        b.both = true;
    };
    return s;
}

// ================================== vans =====================================
static void vanEnd(Shape& s) { s.bow2 = .02f; s.bow3 = .02f; s.pillarR = .12f; s.taperT = .02f; s.belly = .012f; s.dropR = .02f; s.roofCrown = .04f; s.shoulder = .004f; }

Shape packhorse() {
    Shape s = start("Halden", "Packhorse", 2008, NyCarSort::Van, 5.08f, 1.94f, 2.00f, 1.62f, -1.46f, .335f, 1950, 8, paint::white, paint::white, paint::silver, paint::blue);
    s.tub.cfx = .26f; s.tub.cfz = .24f; s.tub.crx = .12f; s.tub.crz = .10f; s.tub.bowF = .12f; s.tub.bowR = .02f; s.tub.taperF = .06f; s.tub.taperR = .02f;
    s.top = { { 2.54f, .82f }, { 2.2f, .98f }, { 1.7f, 1.08f }, { .8f, 1.10f }, { -2.54f, 1.12f } };
    s.low = { { 2.54f, .26f }, { 1.9f, .23f }, { -1.9f, .24f }, { -2.54f, .34f } };
    s.lean = .02f; s.round = .02f; s.crownF = .05f; s.nose = .10f;
    screens(s, 1.98f, 1.06f, -2.36f, -2.52f, .76f);
    vanEnd(s);
    s.pillarF = .10f; s.win = { { 1.60f, .90f }, { .62f, .58f } };
    s.doors = { 1.66f, .58f, -.62f }; s.sliding = true; s.rearLow = .30f;
    s.head = Head::Swept; s.headY = .78f; s.headX = .64f; s.headW = .17f; s.headH = .10f;
    s.tailLamp = Tail::Tall; s.tailY = .93f; s.tailH = .17f;
    s.grille = Grille::Mesh; s.grilleY = .66f; s.grilleH = .06f; s.grilleX = .40f;
    s.bumper = Bumper::Pipe; s.bumpY = .44f; s.bumpH = .10f; s.rim = Rim::Van; s.rimCol = ink::alloy * .8f; s.handle = .98f; s.rubStrip = .52f; s.tread = .20f;
    s.rows = { .82f }; s.seatCol = Vec3(.10f, .11f, .13f); s.floorY = .40f;
    s.extra = [](Build& b) {
        if (!b.m.look) { stripe(b, .30f, -2.2f, 1.30f, 1.36f, paint::blue * 2); signs(b, "HALLORAN GLASS", -.95f, 1.55f, .20f, paint::navy * 1.5f); }
        else { signs(b, "WE FIX BOILERS", -.95f, 1.58f, .17f, ink::plastic); signs(b, "DAY OR NIGHT", -.95f, 1.36f, .11f, paint::red); }
    };
    return s;
}
Shape longshore() {
    Shape s = start("Brandt", "Longshore", 2015, NyCarSort::Van, 5.94f, 2.02f, 2.66f, 2.02f, -1.64f, .350f, 2400, 6, paint::white, paint::graphite, paint::white, paint::yellow);
    s.tub.cfx = .30f; s.tub.cfz = .26f; s.tub.crx = .10f; s.tub.crz = .08f; s.tub.bowF = .13f; s.tub.bowR = .02f; s.tub.taperF = .06f; s.tub.taperR = .015f;
    s.top = { { 2.97f, .94f }, { 2.6f, 1.14f }, { 2.1f, 1.26f }, { 1.2f, 1.28f }, { -2.97f, 1.28f } };
    s.low = { { 2.97f, .30f }, { 2.3f, .27f }, { -2.3f, .28f }, { -2.97f, .38f } };
    s.lean = .02f; s.round = .02f; s.nose = .10f;
    screens(s, 2.42f, 1.38f, -2.86f, -2.95f, .82f);
    vanEnd(s);
    s.pillarF = .10f; s.dropF = .16f; s.glass1 = .74f; s.win = { { 2.04f, 1.42f }, { 1.02f, .98f } };
    s.doors = { 2.10f, .98f, -.38f }; s.sliding = true; s.rearLow = .20f;
    s.head = Head::Swept; s.headY = .88f; s.headX = .68f; s.headW = .16f; s.headH = .13f;
    s.tailLamp = Tail::Tall; s.tailY = 1.04f; s.tailH = .20f;
    s.grille = Grille::Bars; s.grilleY = .74f; s.grilleH = .085f; s.grilleX = .42f;
    s.bumper = Bumper::Pipe; s.bumpY = .48f; s.bumpH = .11f; s.rim = Rim::Van; s.rimCol = ink::alloy * .75f; s.handle = 1.12f; s.rubStrip = .58f; s.tread = .22f;
    s.rows = { 1.24f }; s.seatCol = Vec3(.09f, .09f, .10f); s.floorY = .48f;
    s.extra = [](Build& b) {
        const Vec3 teal(.02f, .24f, .26f), plum(.24f, .035f, .13f);
        const Vec3& c = b.m.look ? plum : teal;
        stripe(b, .80f, -2.75f, 1.36f, 1.62f, c);
        if (!b.m.look) { signs(b, "BRIGHT LINEN CO", -1.0f, 2.02f, .26f, c); signs(b, "HOTELS - TABLES - TOWELS", -1.0f, 1.49f, .11f, ink::white); }
        else { signs(b, "PARCEL PIGEON", -1.0f, 2.02f, .29f, c); signs(b, "IT ALWAYS COMES HOME", -1.0f, 1.49f, .12f, ink::white); }
    };
    return s;
}
Shape breadbox() {
    Shape s = start("Castellan", "Breadbox", 1988, NyCarSort::Van, 6.10f, 2.10f, 2.78f, 2.02f, -1.52f, .390f, 3100, 3, paint::white, paint::cream, paint::brown, paint::white);
    s.tub.cfx = .14f; s.tub.cfz = .12f; s.tub.crx = .07f; s.tub.crz = .06f; s.tub.bowF = .06f; s.tub.bowR = .01f; s.tub.taperF = .02f; s.tub.taperR = .01f;
    s.top = { { 3.05f, 1.20f }, { 2.6f, 1.24f }, { -3.05f, 1.24f } };
    s.low = { { 3.05f, .46f }, { 2.4f, .42f }, { -2.4f, .42f }, { -3.05f, .48f } };
    s.lean = .004f; s.round = .012f; s.tuck = .02f; s.nose = .04f; s.crownF = .02f; s.bone = 0; s.crownR = 0;
    screens(s, 2.90f, 2.56f, -3.01f, -3.03f, .97f);
    vanEnd(s);
    s.pillarF = .11f; s.pillarR = .07f; s.bow0 = .05f; s.bow1 = .05f; s.shoulder = 0; s.dropF = .03f; s.roofRound = .06f; s.glass1 = .76f; s.glass0 = .02f;
    s.win = { { 2.62f, 2.42f }, { 1.72f, 1.72f } }; s.splitScreen = true;
    s.doors = { 2.60f, 1.70f }; s.rearLow = .25f;
    s.head = Head::Round; s.headY = .84f; s.headX = .76f; s.headH = .095f;
    s.tailLamp = Tail::Small; s.tailY = .92f; s.tailX = .90f; s.tailW = .05f; s.tailH = .12f;
    s.grille = Grille::Bars; s.grilleY = .85f; s.grilleH = .12f; s.grilleX = .48f;
    s.bumper = Bumper::Pipe; s.bumpY = .56f; s.bumpH = .10f; s.rim = Rim::Van; s.rimCol = ink::white * .8f; s.tread = .24f; s.handle = 1.10f; s.gapR = .08f; s.aerial = false;
    s.rows = { 1.96f }; s.seatCol = Vec3(.05f, .05f, .055f); s.floorY = .62f;
    s.extra = [](Build& b) {
        const Vec3 crust(.36f, .15f, .035f), blue(.03f, .09f, .28f);
        const Vec3& c = b.m.look ? blue : crust;
        stripe(b, 1.50f, -2.9f, 1.34f, 1.46f, c);
        stripe(b, 1.50f, -2.9f, 1.52f, 1.56f, c);
        if (!b.m.look) { signs(b, "OVENBIRD", -.75f, 2.10f, .44f, crust); signs(b, "BREAD SINCE BEFORE BREAKFAST", -.75f, 1.72f, .12f, ink::plastic); }
        else { signs(b, "TWO BRIDGES LAUNDRY", -.75f, 2.10f, .26f, blue); signs(b, "WE KNOW WHAT YOU SPILLED", -.75f, 1.76f, .12f, ink::plastic); }
        if (b.lod) return;
        for (int i = 1; i < 6; ++i) {                    // riveted seams of the aluminium
            const float z = 1.4f - .72f * (float)i;
            b.quad(b.m.trim, Vec3(1, 0, 0), panel(b, z + .012f, 1.26f, .002f), panel(b, z - .012f, 1.26f, .002f), panel(b, z - .012f, 2.60f, .002f), panel(b, z + .012f, 2.60f, .002f), Vec3(.36f, .36f, .35f));
        }
    };
    return s;
}
Shape lollop() {                                         // a loaf on wheels: slow, cheerful, warm at the back where the engine is
    Shape s = start("Tarn", "Lollop", 1966, NyCarSort::Special, 4.36f, 1.74f, 1.95f, 1.18f, -1.22f, .325f, 1150, 2, paint::teal, paint::red, paint::orange, paint::mint);
    chrome(s, Bumper::Blade);
    s.tub.cfx = .40f; s.tub.cfz = .30f; s.tub.crx = .30f; s.tub.crz = .20f; s.tub.bowF = .20f; s.tub.bowR = .08f; s.tub.taperF = .02f; s.tub.taperR = .02f;
    s.top = { { 2.18f, 1.13f }, { 0, 1.13f }, { -2.18f, 1.13f } };
    s.low = { { 2.18f, .32f }, { 1.6f, .27f }, { -1.6f, .28f }, { -2.18f, .36f } };
    s.crease = .80f; s.bone = .004f; s.lean = .010f; s.round = .012f; s.nose = .015f; s.under = .10f; s.tuck = .04f; s.crownF = 0; s.crownR = 0; s.tail = .01f;
    screens(s, 2.15f, 1.66f, -1.98f, -2.15f, .66f);
    s.shoulder = .004f; s.pillarF = .34f; s.pillarR = .26f; s.bow0 = .20f; s.bow1 = .16f; s.bow2 = .06f; s.bow3 = .08f; s.belly = .03f; s.roofRound = .13f; s.roofCrown = .05f; s.taperT = .02f;
    s.glass0 = .10f; s.glass1 = .84f; s.post = .09f; s.rearLow = .20f;
    s.win = { { 1.58f, 1.24f }, { .76f, .72f }, { -.10f, -.10f }, { -.92f, -.90f }, { -1.68f, -1.60f } };
    s.doors = { 1.66f, .76f, -.10f, -.92f }; s.splitScreen = true; s.roofCol = ink::cream * 1.1f; s.mirrorZ = 1.62f;
    s.head = Head::Bug; s.headY = .80f; s.headX = .66f; s.headH = .100f;
    s.tailLamp = Tail::Round; s.tailY = .86f; s.tailX = .74f; s.tailH = .050f;
    s.grille = Grille::None; s.bumpY = .46f; s.bumpH = .055f; s.rim = Rim::Dish; s.rimCol = ink::cream; s.tread = .15f; s.whitewall = true; s.handle = .93f; s.rubStrip = 1.055f;
    s.rows = { 1.10f, .20f, -.62f }; s.seatCol = Vec3(.42f, .36f, .25f); s.frontBench = 1; s.floorY = .46f; s.dashY = 1.12f;
    s.extra = [](Build& b) {                             // the front comes down in a cream V to the bumper
        if (b.lod == 2) return;
        const int k = b.lod ? 3 : 8;
        for (int i = 0; i < k; ++i) {
            const float a = 1.9f * (float)i / (float)k, c = 1.9f * (float)(i + 1) / (float)k;
            auto low = [](float u) { return .56f + .50f * std::pow(u / 1.9f, .8f); };
            b.patch(b.m.trim, { a, low(a) }, { c, low(c) }, { c, 1.115f }, { a, 1.115f }, .005f, ink::cream * 1.1f);
        }
        if (b.lod) return;
        const Vec3 c = b.face(0, .86f, false, .012f);     // a hare, at a distance, in a ring
        b.both = false;
        b.ringOf(b.m.gloss, c, Vec3(0, 0, 1), .105f, .125f, .02f, ink::chrome, 18);
        for (float e : { -1.0f, 1.0f }) b.rod(b.m.gloss, c + Vec3(e * .018f, .015f, .004f), c + Vec3(e * .045f, .085f, .004f), .011f, ink::chrome, 5);
        b.disc(b.m.gloss, c + Vec3(0, -.02f, .004f), Vec3(0, 0, 1), .045f, .02f, ink::chrome, 10);
        b.both = true;
        for (int i = 0; i < 6; ++i) { const float z = -1.62f - .035f * (float)i; b.patch(b.m.trim, { b.tub().uz(z), .92f }, { b.tub().uz(z - .018f), .92f }, { b.tub().uz(z - .018f), 1.02f }, { b.tub().uz(z), 1.02f }, .003f, ink::dark); }
    };
    return s;
}

// ================================= lorries ===================================
static Shape lorry(const char* name, int year, float len, float high, float axleR, float mass, float common, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
    Shape s = start("Castellan", name, year, NyCarSort::Lorry, len, 2.16f, high, .5f * len - 1.02f, axleR, .420f, mass, common, a, b, c, d);
    const float f = .5f * len;
    s.chassis = -f; s.cabHigh = 2.18f;
    s.tub.half = 1.02f; s.tub.rear = f - 2.42f;
    s.tub.cfx = .14f; s.tub.cfz = .14f; s.tub.crx = .06f; s.tub.crz = .05f; s.tub.bowF = .08f; s.tub.bowR = .01f; s.tub.taperF = .07f; s.tub.taperR = 0;
    s.top = { { f, 1.08f }, { f - .5f, 1.20f }, { f - 1.0f, 1.27f }, { f - 2.42f, 1.29f } };
    s.low = { { f, .50f }, { f - .6f, .46f }, { f - 2.42f, .46f } };
    s.round = .045f; s.nose = .03f; s.lean = .02f; s.crownR = 0; s.gapR = .08f; s.flare = .03f; s.tuck = .03f;
    screens(s, f - .82f, f - 1.24f, f - 2.30f, f - 2.36f, .76f);
    s.bow2 = .01f; s.bow3 = .01f; s.pillarR = .07f; s.roofRound = .07f; s.taperT = .02f;
    s.win = { { f - 1.12f, f - 1.42f }, { f - 2.10f, f - 2.10f } };
    s.doors = { f - 1.06f, f - 2.20f };
    s.head = Head::Square; s.headY = .90f; s.headX = .74f; s.headW = .16f; s.headH = .09f;
    s.grille = Grille::Bars; s.grilleY = .90f; s.grilleH = .13f; s.grilleX = .50f;
    s.bumper = Bumper::Pipe; s.bumpY = .60f; s.bumpH = .11f; s.rim = Rim::Van; s.rimCol = ink::white * .75f; s.tread = .28f; s.handle = 1.10f; s.aerial = false;
    s.rows = { f - 1.86f }; s.frontBench = 1; s.seatCol = Vec3(.07f, .07f, .08f); s.floorY = .70f; s.rearGlass = false;
    s.info.track = 1.03f;
    return s;
}
Shape tallboy() {
    Shape s = lorry("Tallboy", 2001, 6.90f, 3.26f, -1.86f, 3900, 4, paint::white, paint::yellow, paint::white, paint::blue);
    s.extra = [](Build& b) {
        const float zf = b.tub().rear - .06f, zr = b.s.chassis + .02f, y0 = .92f, y1 = b.s.info.high, x = 1.08f;
        const Vec3 white(.56f, .56f, .54f), up(0, 1, 0);
        const Vec3 stripes[2] = { paint::red, Vec3(.03f, .22f, .13f) };
        chassis(b, zf);
        SimpleMeshData& t = b.m.trim;
        const float c = b.lod ? 0 : .045f;               // the edges are cut off, and shine
        b.quad(t, Vec3(1, 0, 0), Vec3(x, y0, zf), Vec3(x, y0, zr), Vec3(x, y1 - c, zr), Vec3(x, y1 - c, zf), white);
        b.quad(t, up, Vec3(0, y1, zf), Vec3(x - c, y1, zf), Vec3(x - c, y1, zr), Vec3(0, y1, zr), white * .9f);
        b.quad(t, Vec3(0, 0, 1), Vec3(0, y0, zf), Vec3(x, y0, zf), Vec3(x, y1 - c, zf), Vec3(0, y1, zf), white);
        b.quad(t, Vec3(0, 0, -1), Vec3(0, y0, zr), Vec3(x, y0, zr), Vec3(x, y1 - c, zr), Vec3(0, y1, zr), white * .92f);
        b.quad(t, -up, Vec3(0, y0, zf), Vec3(x, y0, zf), Vec3(x, y0, zr), Vec3(0, y0, zr), ink::dark);
        const Vec3& col = stripes[b.m.look];
        if (b.lod < 2) b.quad(t, Vec3(1, 0, 0), Vec3(x + .006f, y0 + .10f, zf - .06f), Vec3(x + .006f, y0 + .10f, zr + .06f), Vec3(x + .006f, y0 + .46f, zr + .06f), Vec3(x + .006f, y0 + .32f, zf - .06f), col);
        if (b.lod) return;
        b.quad(b.m.gloss, Vec3(1, 1, 0), Vec3(x, y1 - c, zf), Vec3(x, y1 - c, zr), Vec3(x - c, y1, zr), Vec3(x - c, y1, zf), ink::alloy);
        for (float z : { zf, zr }) b.box(b.m.gloss, Vec3(x - .012f, .5f * (y0 + y1) - .02f, z), Vec3(.02f, .5f * (y1 - y0) - .02f, .02f), ink::alloy);
        for (int i = 1; i < 7; ++i) { const float z = lerpf(zf, zr, (float)i / 7.0f); b.quad(t, Vec3(1, 0, 0), Vec3(x + .003f, y0 + .5f, z + .008f), Vec3(x + .003f, y0 + .5f, z - .008f), Vec3(x + .003f, y1 - .06f, z - .008f), Vec3(x + .003f, y1 - .06f, z + .008f), white * .7f); }
        for (int i = 1; i < 8; ++i) { const float y = lerpf(y0, y1 - .2f, (float)i / 8.0f); b.box(t, Vec3(.47f, y, zr - .004f), Vec3(.47f, .008f, .006f), white * .6f); }           // the slats of the shutter
        b.box(b.m.gloss, Vec3(0, y0 + .08f, zr - .03f), Vec3(.09f, .025f, .02f), ink::chrome * .7f);
        const float zm = .5f * (zf + zr);
        signs(b, b.m.look ? "KOWALCZYK & DAUGHTERS" : "ELBOW ROOM", zm, 2.55f, b.m.look ? .25f : .50f, col, x + .008f);
        signs(b, b.m.look ? "FRUIT AND VEGETABLES" : "MOVERS WHO CARE A LITTLE", zm, 2.02f, .16f, ink::plastic, x + .008f);
    };
    return s;
}
Shape trestle() {
    Shape s = lorry("Trestle", 1994, 6.70f, 2.30f, -1.74f, 3300, 2, paint::green, paint::red, paint::white, paint::orange);
    s.extra = [](Build& b) {
        const float zf = b.tub().rear - .08f, zr = b.s.chassis + .02f, y = 1.02f, x = 1.08f, zm = .5f * (zf + zr);
        chassis(b, zf);
        SimpleMeshData& t = b.m.trim;
        b.box(t, Vec3(0, y - .05f, zm), Vec3(x, .05f, .5f * (zf - zr)), ink::iron * .7f);
        b.box(t, Vec3(0, y + .62f, zf - .02f), Vec3(x, .60f, .025f), ink::iron);                          // the headboard
        if (b.lod == 2) { b.box(t, Vec3(0, y + .22f, zm), Vec3(.75f, .2f, 1.5f), ink::wood * 1.6f); return; }
        for (int i = 0; i < (b.lod ? 3 : 7); ++i) { const int k = b.lod ? 3 : 7; b.box(t, Vec3(x * ((float)i + .5f) / (float)k, y + .012f, zm), Vec3(.47f * x / (float)k, .012f, .5f * (zf - zr) - .02f), ink::wood * (1.1f + .1f * (float)(i % 3))); }
        for (int i = 0; i < 4; ++i) b.box(t, Vec3(x - .03f, y + .22f, lerpf(zf - .35f, zr + .12f, (float)i / 3.0f)), Vec3(.022f, .22f, .03f), ink::iron * .8f);
        for (float h : { .16f, .34f }) b.box(t, Vec3(x - .028f, y + h, zm - .1f), Vec3(.010f, .045f, .5f * (zf - zr) - .18f), ink::wood * 1.3f);
        b.both = false;
        if (!b.m.look) {                                 // planks for a scaffold, strapped
            const int rows = b.lod ? 1 : 3;
            for (int r = 0; r < rows; ++r) for (int i = 0; i < 5; ++i) b.box(t, Vec3(-.62f + .31f * (float)i, y + .08f + .10f * (float)r, zm + .05f * (float)((i + r) % 3)), Vec3(.145f, b.lod ? .15f : .045f, 1.55f), ink::wood * (1.5f + .15f * (float)((i * 2 + r) % 4)));
            for (float z : { zm - .8f, zm + .8f }) b.box(t, Vec3(0, y + .345f, z), Vec3(.80f, .006f, .025f), Vec3(.60f, .20f, .03f));
        } else {                                         // a boiler nobody could mend, and pipes
            for (int i = 0; i < 5; ++i) b.rod(t, Vec3(-.62f + .16f * (float)i, y + .11f, zr + .15f), Vec3(-.62f + .16f * (float)i, y + .11f, zf - .15f), .070f, Vec3(.20f, .12f, .08f), b.lod ? 5 : 8);
            b.rod(t, Vec3(.50f, y + .42f, zm - .55f), Vec3(.50f, y + .42f, zm + .65f), .38f, Vec3(.08f, .13f, .12f), b.lod ? 8 : 16);
            for (float z : { zm - .35f, zm + .45f }) b.box(t, Vec3(.50f, y + .06f, z), Vec3(.34f, .06f, .05f), ink::wood);
        }
        b.both = true;
    };
    return s;
}

// ============================ hired by the hour ==============================
Shape fareway() {                                        // the cab everybody draws when they draw this town
    Shape s = start("Checkley", "Fareway", 1974, NyCarSort::Cab, 5.12f, 1.94f, 1.62f, 1.56f, -1.42f, .345f, 1750, 4, paint::cab, paint::cab, paint::cab, paint::cab);
    chrome(s, Bumper::Big);
    s.tub.cfx = .20f; s.tub.cfz = .20f; s.tub.crx = .18f; s.tub.crz = .16f; s.tub.bowF = .08f; s.tub.taperF = .06f; s.tub.taperR = .06f;
    s.top = { { 2.56f, .90f }, { 1.7f, .985f }, { .9f, 1.00f }, { -.6f, 1.00f }, { -1.6f, .99f }, { -2.56f, .90f } };
    s.low = { { 2.56f, .30f }, { 1.9f, .24f }, { -1.9f, .25f }, { -2.56f, .34f } };
    s.round = .085f; s.crease = .60f; s.crownF = .06f; s.valley = .025f; s.crownR = .05f;
    screens(s, .98f, .46f, -1.12f, -1.62f, .60f);
    s.roofRound = .10f; s.roofCrown = .05f; s.pillarR = .16f;
    s.win = { { .68f, .26f }, { -.20f, -.21f }, { -1.10f, -.86f } };
    s.doors = { .80f, -.20f, -1.16f };
    s.head = Head::Twin; s.headY = .725f; s.headX = .70f; s.headH = .072f;
    s.tailLamp = Tail::Twin; s.tailY = .72f; s.tailX = .76f; s.tailH = .055f;
    s.grille = Grille::Egg; s.grilleY = .725f; s.grilleH = .088f; s.grilleX = .42f;
    s.bumpY = .47f; s.bumpH = .070f; s.handle = .87f; s.tread = .19f;
    s.rows = { .16f, -.84f }; s.seatCol = Vec3(.045f, .045f, .048f); s.frontBench = 1;
    s.extra = [](Build& b) {
        const Vec3 at(0, b.roofY + .075f, .10f);
        b.both = false;
        b.box(b.m.gloss, at, Vec3(.30f, .085f, .085f), Vec3(.62f, .56f, .42f), 0);
        if (b.lod == 2) { b.both = true; return; }
        b.box(b.m.lit[(int)NyCarLamp::Head], at, Vec3(.304f, .078f, .089f), Vec3(.15f, .13f, .09f));      // opal over a small bulb: its number is read
        if (!b.lod) for (float e : { 1.0f, -1.0f }) b.letters("4C71", at + Vec3(0, 0, e * .092f), Vec3(-e, 0, 0), Vec3(0, 1, 0), .11f, ink::plastic);
        b.both = true;
        const Loop& l = b.tub();                         // two rows of squares below the windows
        const float z0 = 1.05f, step = .076f;
        for (int i = 0; i < (b.lod ? 1 : 32); ++i) for (int r = 0; r < 2; ++r) {
            if (b.lod) { if (!r) b.patch(b.m.trim, { l.uz(z0), .775f }, { l.uz(z0 - 32 * step), .775f }, { l.uz(z0 - 32 * step), .815f }, { l.uz(z0), .815f }, .004f, ink::plastic); continue; }
            if ((i + r) & 1) continue;
            const float z = z0 - step * (float)i, y = .765f + .038f * (float)r;
            b.patch(b.m.trim, { l.uz(z), y }, { l.uz(z - step), y }, { l.uz(z - step), y + .038f }, { l.uz(z), y + .038f }, .004f, ink::plastic);
        }
        if (b.lod) return;
        b.both = false;
        const Vec3 p = b.flank(-.55f, .56f, .006f), q = b.flank(-.55f, .62f, .006f), up = normalize(q - p);
        b.letters("CORNER CAB", p, Vec3(0, 0, 1), up, .10f, ink::plastic);
        b.letters("CORNER CAB", Vec3(-p.x, p.y, p.z), Vec3(0, 0, -1), Vec3(-up.x, up.y, up.z), .10f, ink::plastic);
        b.box(b.m.gloss, Vec3(.02f, .98f, .56f), Vec3(.055f, .04f, .04f), Vec3(.30f, .05f, .02f));             // the meter
        b.both = true;
    };
    return s;
}
Shape embassy() {                                        // the middle of a saloon, twice
    Shape s = start("Monmouth", "Embassy", 2004, NyCarSort::Special, 7.70f, 1.94f, 1.48f, 2.84f, -2.52f, .345f, 2900, 1, paint::black, paint::white, paint::black, paint::black);
    s.tub.cfx = .20f; s.tub.cfz = .20f; s.tub.crx = .18f; s.tub.crz = .16f; s.tub.bowF = .10f; s.tub.bowR = .06f; s.tub.taperF = .06f; s.tub.taperR = .06f;
    s.top = { { 3.85f, .78f }, { 3.1f, .88f }, { 2.4f, .94f }, { -2.2f, .95f }, { -2.9f, .97f }, { -3.85f, .92f } };
    s.low = { { 3.85f, .24f }, { 3.2f, .20f }, { -3.1f, .21f }, { -3.85f, .31f } };
    s.crownF = .05f; s.round = .06f; s.chromed = true; s.trimCol = ink::chrome;
    screens(s, 2.34f, 1.62f, -2.12f, -2.70f, .59f);
    s.win = { { 2.02f, 1.42f }, { 1.12f, 1.10f }, { .22f, .22f }, { -.70f, -.70f }, { -1.42f, -1.42f }, { -2.26f, -1.98f } };
    s.doors = { 2.16f, 1.12f, 1.02f, -1.42f, -2.30f };
    s.head = Head::Square; s.headY = .68f; s.headX = .72f; s.headW = .19f; s.headH = .070f;
    s.tailY = .76f; s.tailLamp = Tail::Bar; s.tailH = .05f;
    s.grille = Grille::Crest; s.grilleY = .68f; s.grilleH = .11f; s.grilleX = .30f;
    s.bumper = Bumper::Plastic; s.bumpY = .43f; s.bumpH = .075f; s.rim = Rim::Cap; s.rimCol = ink::chrome; s.tread = .20f; s.handle = .80f; s.rubStrip = .50f;
    s.rows = { 1.40f, -.10f, -1.55f }; s.seatCol = Vec3(.045f, .040f, .038f);
    s.extra = [](Build& b) {                             // a boomerang on the boot, which has not received anything for years
        if (b.lod) return;
        const float z = -3.30f, y = b.topY(0, z);
        b.rod(b.m.trim, Vec3(0, y, z), Vec3(0, y + .13f, z - .03f), .012f, ink::plastic, 5);
        b.rod(b.m.trim, Vec3(0, y + .13f, z - .03f), Vec3(.28f, y + .15f, z - .15f), .016f, ink::plastic, 5);
    };
    return s;
}
Shape requiem() {
    Shape s = start("Monmouth", "Requiem", 1998, NyCarSort::Special, 6.08f, 1.98f, 1.66f, 2.04f, -1.66f, .345f, 2400, 1, paint::black, paint::black, paint::graphite, paint::black);
    s.tub.cfx = .18f; s.tub.cfz = .18f; s.tub.crx = .14f; s.tub.crz = .12f; s.tub.bowF = .09f; s.tub.taperF = .06f; s.tub.taperR = .05f;
    s.top = { { 3.04f, .80f }, { 2.3f, .90f }, { 1.6f, .965f }, { -1, .98f }, { -3.04f, .98f } };
    s.low = { { 3.04f, .25f }, { 2.4f, .21f }, { -2.3f, .22f }, { -3.04f, .32f } };
    s.crownF = .05f; s.chromed = true; s.trimCol = ink::chrome;
    screens(s, 1.52f, .84f, -2.62f, -2.92f, .64f);
    s.roofCrown = .06f; s.roofRound = .08f; s.roofCol = ink::plastic; s.pillarR = .13f;
    s.win = { { 1.20f, .66f }, { .30f, .28f }, { -.46f, -.48f }, { -1.32f, -1.32f } };
    s.doors = { 1.34f, .29f, -.50f };
    s.head = Head::Square; s.headY = .70f; s.headX = .72f; s.headW = .19f; s.headH = .070f;
    s.tailLamp = Tail::Tall; s.tailY = .80f; s.tailH = .13f;
    s.grille = Grille::Crest; s.grilleY = .70f; s.grilleH = .115f; s.grilleX = .30f;
    s.bumper = Bumper::Plastic; s.bumpY = .45f; s.bumpH = .075f; s.rim = Rim::Cap; s.rimCol = ink::chrome; s.tread = .20f; s.handle = .83f; s.rubStrip = .52f;
    s.rows = { .56f }; s.seatCol = Vec3(.05f, .045f, .045f); s.frontBench = 1;
    s.extra = [](Build& b) {
        if (b.lod == 2) return;
        // Landau irons: a long S of chrome on the blind quarter.
        const int k = b.lod ? 4 : 12;
        auto on = [&](float t) { return panel(b, -1.55f - .78f * t, 1.29f + .12f * std::sin(t * TWO_PI + .6f) - .10f * t, .018f); };
        for (int i = 0; i < k; ++i) b.rod(b.m.gloss, on((float)i / (float)k), on((float)(i + 1) / (float)k), .013f, ink::chrome, 5);
        if (b.lod) return;
        // Curtains, and behind them the reason for the journey.
        for (float z0 : { -.52f, -1.28f }) for (int i = 0; i < 4; ++i) {
            const float z = z0 + (z0 > -1 ? -.045f : .045f) * (float)i;
            const Vec3 a = panel(b, z, 1.04f, -.045f - .012f * (float)(i & 1)), c = panel(b, z, 1.46f, -.045f - .012f * (float)(i & 1)), d(0, 0, z0 > -1 ? -.045f : .045f);
            b.quad(b.m.trim, Vec3(1, 0, 0), a, a + d, c + d, c, Vec3(.30f, .27f, .22f));
        }
        b.box(b.m.trim, Vec3(0, .76f, -1.45f), Vec3(.30f, .20f, 1.02f), ink::wood);
        b.box(b.m.trim, Vec3(0, .99f, -1.45f), Vec3(.24f, .035f, .98f), ink::wood * 1.2f);
        b.rod(b.m.gloss, Vec3(.325f, .78f, -.60f), Vec3(.325f, .78f, -2.30f), .013f, ink::chrome, 5);
        for (int i = 0; i < 9; ++i) { const float a = 2.4f * (float)i; b.disc(b.m.trim, Vec3(.13f * std::fabs(std::cos(a)), 1.06f, -1.2f + .16f * std::sin(a)), Vec3(0, 1, 0), .06f, .05f, i % 3 ? ink::white : Vec3(.10f, .22f, .07f), 6); }
    };
    return s;
}

} // namespace nycars
} // namespace pm
