// NyCarsList.cpp - the cars themselves: the small ones, the saloons, the estates and
// what is driven for pleasure. NyCarsWork.cpp has everything that earns its keep.
//
// Numbers are metres; z runs forward from the middle of the car. A shoulder line that
// falls to the front is a modern car, a level one a car of the seventies.
#include "NyCarsList.h"

namespace pm {
namespace nycars {

const Vec3 paint::white(.58f, .58f, .56f), paint::black(.012f, .012f, .014f), paint::silver(.36f, .37f, .39f), paint::graphite(.075f, .08f, .088f);
const Vec3 paint::red(.36f, .018f, .016f), paint::wine(.13f, .012f, .018f), paint::navy(.014f, .028f, .10f), paint::blue(.03f, .12f, .34f), paint::sky(.24f, .40f, .50f);
const Vec3 paint::green(.02f, .075f, .042f), paint::mint(.30f, .50f, .40f), paint::cream(.56f, .49f, .34f), paint::tan(.30f, .215f, .125f), paint::brown(.085f, .045f, .024f);
const Vec3 paint::gold(.34f, .25f, .10f), paint::orange(.56f, .15f, .015f), paint::yellow(.60f, .40f, .025f), paint::cab(.66f, .37f, .012f), paint::lime(.30f, .42f, .05f), paint::teal(.02f, .20f, .22f);

Shape start(const char* make, const char* name, int year, NyCarSort sort, float len, float wide, float high, float axleF, float axleR, float wheel, float mass, float common,
            const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
    Shape s;
    s.info = { make, name, year, sort, len, wide, high, axleF, axleR, wheel, .5f * wide - .035f, mass, common, { a, b, c, d } };
    s.tub.front = .5f * len; s.tub.rear = -.5f * len; s.tub.half = .5f * wide;
    s.tub.axleF = axleF; s.tub.axleR = axleR;
    return s;
}
void screens(Shape& s, float z0, float z1, float z2, float z3, float roofHalf) { s.z0 = z0; s.z1 = z1; s.z2 = z2; s.z3 = z3; s.roofHalf = roofHalf; }
// What was left off or put on by the decade.
void chrome(Shape& s, Bumper b) {
    s.chromed = true;
    s.bumper = b;
    s.rim = Rim::Cap; s.rimCol = ink::chrome;
    s.pillarF = .07f;
    s.tuck = .05f; s.nose = .02f; s.tail = .03f; s.under = .05f; s.tailUnder = .05f;
    s.trimCol = ink::chrome;
    s.gapR = .06f; s.flare = .006f;
}
void seventies(Shape& s) {                               // slab sides, sharp edges
    chrome(s, Bumper::Big);
    s.round = .032f; s.bone = .010f; s.crease = .70f; s.lean = .022f; s.shoulder = .035f;
    s.tub.cfx = .10f; s.tub.cfz = .10f; s.tub.crx = .10f; s.tub.crz = .08f;
    s.tub.bowF = .05f; s.tub.bowR = .03f; s.tub.taperF = .03f; s.tub.taperR = .035f;
    s.bow0 = .10f; s.bow1 = .06f; s.belly = .012f; s.roofRound = .035f;
    s.frontBench = 1; s.crownF = .025f; s.crownR = .02f;
}
void eighties(Shape& s) {
    s.bumper = Bumper::Plastic;
    s.round = .032f; s.bone = .006f; s.crease = .66f; s.lean = .022f;
    s.tub.cfx = .13f; s.tub.cfz = .13f; s.tub.crx = .12f; s.tub.crz = .10f; s.tub.bowF = .06f;
    s.nose = .05f; s.bow0 = .11f; s.belly = .014f; s.roofRound = .04f; s.crownF = .025f; s.crownR = .02f;
    s.rim = Rim::Steel; s.head = Head::Square; s.tailLamp = Tail::Block; s.grille = Grille::Bars;
}
void modern(Shape& s) {
    s.bumper = Bumper::Body;
    s.round = .06f; s.bone = .006f; s.flare = .018f; s.gapR = .045f;
    s.tub.cfx = .34f; s.tub.cfz = .36f; s.tub.crx = .26f; s.tub.crz = .28f; s.tub.bowF = .16f; s.tub.bowR = .08f; s.tub.taperF = .09f; s.tub.taperR = .07f;
    s.tub.hipF = .012f; s.tub.hipR = .018f;
    s.trimCol = Vec3(.2f, .2f, .2f);
    s.head = Head::Slim; s.tailLamp = Tail::Swept; s.rim = Rim::Star5; s.tread = .22f;
}

// =============================== small cars ==================================
static Shape pip() {                                     // a round little three-door of 1994
    Shape s = start("Tarn", "Pip", 1994, NyCarSort::Small, 3.62f, 1.60f, 1.42f, 1.14f, -1.14f, .275f, 840, 5, paint::red, paint::white, paint::teal, paint::silver);
    s.tub.cfx = .34f; s.tub.cfz = .36f; s.tub.crx = .26f; s.tub.crz = .24f; s.tub.bowF = .14f; s.tub.bowR = .08f; s.tub.taperF = .10f; s.tub.taperR = .08f;
    s.top = { { 1.81f, .68f }, { 1.45f, .78f }, { .75f, .885f }, { -.3f, .92f }, { -1.2f, .93f }, { -1.81f, .90f } };
    s.low = { { 1.81f, .22f }, { 1.3f, .19f }, { -1.3f, .20f }, { -1.81f, .28f } };
    screens(s, .92f, .22f, -1.16f, -1.70f, .54f);
    s.win = { { .60f, .02f }, { -.36f, -.38f }, { -1.22f, -.98f } };
    s.doors = { .74f, -.38f };
    s.round = .07f; s.crownF = .06f; s.roofCrown = .045f; s.roofRound = .07f;
    s.head = Head::Round; s.headY = .60f; s.headX = .68f; s.headH = .095f;
    s.tailLamp = Tail::Tall; s.tailY = .74f; s.tailH = .13f;
    s.grille = Grille::Slot; s.grilleY = .53f; s.grilleH = .025f; s.grilleX = .34f;
    s.bumper = Bumper::Plastic; s.bumpY = .37f; s.bumpH = .065f;
    s.rim = Rim::Steel; s.rimCol = ink::alloy * .85f; s.tread = .16f; s.handle = .78f;
    s.rows = { .02f, -.74f }; s.seatCol = Vec3(.10f, .13f, .18f); s.rubStrip = .46f;
    return s;
}
static Shape minnow() {                                  // the five-door everybody's aunt has
    Shape s = start("Shirogane", "Minnow", 2009, NyCarSort::Small, 4.08f, 1.72f, 1.50f, 1.28f, -1.26f, .305f, 1120, 9, paint::silver, paint::blue, paint::white, paint::graphite);
    modern(s);
    s.top = { { 2.04f, .70f }, { 1.62f, .82f }, { .95f, .94f }, { 0, .975f }, { -1.1f, 1.02f }, { -2.04f, 1.02f } };
    s.low = { { 2.04f, .21f }, { 1.4f, .185f }, { -1.4f, .20f }, { -2.04f, .30f } };
    screens(s, 1.22f, .34f, -1.34f, -1.92f, .57f);
    s.win = { { .84f, .12f }, { -.10f, -.14f }, { -.98f, -.90f }, { -1.40f, -1.16f } };
    s.doors = { .92f, -.12f, -1.02f };
    s.head = Head::Swept; s.headY = .72f; s.headX = .62f; s.headH = .075f; s.headW = .19f;
    s.tailLamp = Tail::Tall; s.tailY = .86f; s.tailH = .15f;
    s.grille = Grille::Mesh; s.grilleY = .60f; s.grilleH = .045f; s.grilleX = .36f;
    s.bumpY = .42f; s.rim = Rim::Multi; s.tread = .19f; s.handle = .85f; s.spoiler = true;
    s.rows = { .16f, -.70f }; s.seatCol = Vec3(.11f, .11f, .12f);
    return s;
}
static Shape wisp() {                                    // two seats and a battery
    Shape s = start("Volta Works", "Wisp", 2021, NyCarSort::Small, 2.74f, 1.54f, 1.54f, .85f, -.85f, .275f, 760, 3, paint::white, paint::mint, paint::yellow, paint::black);
    modern(s);
    s.tub.cfx = .34f; s.tub.cfz = .20f; s.tub.crx = .30f; s.tub.crz = .18f; s.tub.bowF = .12f; s.tub.bowR = .08f; s.tub.hipF = .02f; s.tub.hipR = .02f;
    s.top = { { 1.37f, .78f }, { 1.05f, .90f }, { .5f, .97f }, { -.5f, 1.00f }, { -1.37f, .98f } };
    s.low = { { 1.37f, .24f }, { .9f, .20f }, { -.9f, .20f }, { -1.37f, .28f } };
    screens(s, 1.02f, .30f, -.86f, -1.26f, .54f);
    s.win = { { .68f, .10f }, { -.46f, -.40f }, { -.80f, -.68f } };
    s.doors = { .60f, -.50f };
    s.roofRound = .08f; s.roofCrown = .05f; s.roofCol = ink::plastic;
    s.head = Head::Bug; s.headY = .70f; s.headX = .62f; s.headH = .085f;
    s.tailLamp = Tail::Round; s.tailY = .80f; s.tailX = .66f; s.tailH = .07f;
    s.grille = Grille::None; s.bumpY = .42f; s.flushHandles = true; s.handle = .86f; s.tub.taperF = .08f;
    s.rim = Rim::Turbine; s.rimCol = ink::white * .9f; s.tread = .16f; s.aerial = false;
    s.rows = { -.12f }; s.seatCol = Vec3(.26f, .27f, .26f); s.floorY = .34f;
    return s;
}
static Shape errand() {                                  // folded from one sheet in 1983
    Shape s = start("Castellan", "Errand", 1983, NyCarSort::Small, 3.76f, 1.62f, 1.40f, 1.24f, -1.12f, .285f, 860, 5, paint::tan, paint::sky, paint::red, paint::cream);
    eighties(s);
    s.top = { { 1.88f, .76f }, { 1.3f, .85f }, { .75f, .90f }, { -.6f, .91f }, { -1.88f, .90f } };
    s.low = { { 1.88f, .24f }, { 1.3f, .20f }, { -1.3f, .21f }, { -1.88f, .27f } };
    screens(s, .82f, .24f, -1.28f, -1.80f, .58f);
    s.win = { { .52f, .06f }, { -.24f, -.26f }, { -.94f, -.92f }, { -1.34f, -1.12f } };
    s.doors = { .66f, -.26f, -.92f };
    s.headY = .635f; s.headX = .70f; s.headW = .15f; s.headH = .072f;
    s.tailY = .70f; s.tailX = .70f; s.tailW = .16f; s.tailH = .085f;
    s.grille = Grille::Bars; s.grilleY = .635f; s.grilleH = .072f; s.grilleX = .48f;
    s.bumpY = .42f; s.bumpH = .065f; s.tread = .15f; s.handle = .76f; s.rubStrip = .52f; s.rimCol = ink::alloy * .7f;
    s.rows = { .04f, -.72f }; s.seatCol = Vec3(.20f, .12f, .07f);
    return s;
}

// ================================ saloons ====================================
static Shape halden() {                                  // what a firm leases by the hundred
    Shape s = start("Halden", "H4", 2016, NyCarSort::Saloon, 4.76f, 1.84f, 1.44f, 1.42f, -1.40f, .335f, 1540, 10, paint::black, paint::graphite, paint::white, paint::navy);
    modern(s);
    s.top = { { 2.38f, .70f }, { 1.9f, .81f }, { 1.1f, .925f }, { .2f, .955f }, { -1.3f, 1.00f }, { -2.38f, 1.01f } };
    s.low = { { 2.38f, .20f }, { 1.7f, .175f }, { -1.7f, .19f }, { -2.38f, .30f } };
    screens(s, 1.14f, .22f, -.92f, -1.78f, .56f);
    s.win = { { .78f, .00f }, { -.16f, -.18f }, { -1.02f, -.72f }, { -1.26f, -.765f } };
    s.doors = { .88f, -.18f, -1.10f };
    s.headY = .70f; s.headX = .62f; s.headW = .22f; s.headH = .06f; s.tailY = .84f; s.tailX = .56f; s.tailW = .18f; s.tailH = .06f;
    s.grille = Grille::Split; s.grilleY = .60f; s.grilleH = .095f; s.grilleX = .32f;
    s.bumpY = .43f; s.rim = Rim::Multi; s.handle = .82f; s.exhausts = true;
    s.rows = { .16f, -.76f }; s.seatCol = Vec3(.04f, .038f, .036f);
    return s;
}
static Shape civility() {                                // beige, 1996, runs for ever
    Shape s = start("Shirogane", "Civility", 1996, NyCarSort::Saloon, 4.62f, 1.74f, 1.41f, 1.40f, -1.28f, .305f, 1230, 10, paint::tan, paint::silver, paint::green, paint::wine);
    s.tub.cfx = .24f; s.tub.cfz = .26f; s.tub.crx = .20f; s.tub.crz = .20f; s.tub.bowF = .10f;
    s.top = { { 2.31f, .67f }, { 1.8f, .77f }, { 1.0f, .875f }, { .1f, .905f }, { -1.2f, .93f }, { -2.31f, .92f } };
    s.low = { { 2.31f, .21f }, { 1.7f, .18f }, { -1.7f, .19f }, { -2.31f, .28f } };
    screens(s, 1.04f, .26f, -.92f, -1.52f, .55f);
    s.win = { { .72f, .05f }, { -.14f, -.16f }, { -.94f, -.74f }, { -1.10f, -.775f } };
    s.doors = { .84f, -.16f, -1.00f };
    s.head = Head::Swept; s.headY = .635f; s.headX = .66f; s.headW = .19f; s.headH = .062f;
    s.tailY = .75f; s.tailX = .60f; s.tailW = .20f; s.tailH = .065f;
    s.grille = Grille::Mesh; s.grilleY = .625f; s.grilleH = .040f; s.grilleX = .40f;
    s.bumpY = .42f; s.rim = Rim::Steel; s.rimCol = ink::alloy; s.handle = .76f; s.rubStrip = .52f; s.trimCol = Vec3(.2f, .2f, .2f);
    s.rows = { .08f, -.78f }; s.seatCol = Vec3(.25f, .21f, .16f);
    return s;
}
static Shape cordelia() {                                // six metres of 1976
    Shape s = start("Monmouth", "Cordelia", 1976, NyCarSort::Large, 5.86f, 2.02f, 1.38f, 1.78f, -1.58f, .350f, 2150, 3, paint::gold, paint::brown, paint::green, paint::cream);
    seventies(s);
    s.top = { { 2.93f, .84f }, { 2.0f, .885f }, { .9f, .90f }, { -.6f, .90f }, { -1.3f, .945f }, { -2.93f, .88f } };
    s.low = { { 2.93f, .30f }, { 2.2f, .22f }, { -2.0f, .22f }, { -2.93f, .34f } };
    screens(s, .86f, .18f, -.92f, -1.38f, .63f);
    s.win = { { .60f, .02f }, { -.62f, -.60f } };
    s.doors = { .76f, -.70f };
    s.pillarR = .16f; s.roofCol = Vec3(.085f, .050f, .032f); // a vinyl roof
    s.head = Head::Twin; s.headY = .665f; s.headX = .74f; s.headH = .078f;
    s.tailLamp = Tail::Bar; s.tailY = .72f; s.tailH = .05f;
    s.grille = Grille::Crest; s.grilleY = .665f; s.grilleH = .125f; s.grilleX = .30f;
    s.bumpY = .475f; s.bumpH = .075f; s.whitewall = true; s.tread = .21f; s.handle = .76f; s.rubStrip = .60f; s.skirt = true;
    s.rows = { -.02f, -.90f }; s.seatCol = Vec3(.26f, .055f, .045f); s.bulge = .02f;
    return s;
}
static Shape baronet() {                                 // the upright saloon of 1986
    Shape s = start("Brandt", "Baronet", 1986, NyCarSort::Saloon, 4.70f, 1.76f, 1.43f, 1.44f, -1.36f, .315f, 1420, 6, paint::navy, paint::black, paint::silver, paint::wine);
    eighties(s);
    s.top = { { 2.35f, .79f }, { 1.6f, .87f }, { .95f, .915f }, { -.5f, .925f }, { -1.5f, .94f }, { -2.35f, .915f } };
    s.low = { { 2.35f, .25f }, { 1.7f, .20f }, { -1.7f, .21f }, { -2.35f, .30f } };
    screens(s, .90f, .32f, -.94f, -1.38f, .58f);
    s.win = { { .62f, .13f }, { -.18f, -.20f }, { -.96f, -.76f }, { -1.08f, -.785f } };
    s.doors = { .76f, -.20f, -1.02f };
    s.head = Head::Twin; s.headY = .675f; s.headX = .70f; s.headH = .070f;
    s.tailY = .74f; s.tailX = .64f; s.tailW = .23f; s.tailH = .070f;
    s.grille = Grille::Split; s.grilleY = .68f; s.grilleH = .085f; s.grilleX = .20f; s.chromed = true;
    s.bumper = Bumper::Plastic; s.bumpY = .45f; s.bumpH = .06f; s.rim = Rim::Multi; s.handle = .79f; s.rubStrip = .55f; s.tread = .19f;
    s.rows = { .06f, -.76f }; s.seatCol = Vec3(.24f, .17f, .10f);
    return s;
}

// ============================ estates and tall ones ==========================
static Shape homestead() {                               // with timber printed on its sides
    Shape s = start("Monmouth", "Homestead", 1979, NyCarSort::Estate, 5.50f, 2.00f, 1.46f, 1.66f, -1.36f, .345f, 1980, 3, paint::cream, paint::brown, paint::gold, paint::sky);
    seventies(s);
    s.top = { { 2.75f, .82f }, { 1.9f, .88f }, { .9f, .91f }, { -1, .92f }, { -2.75f, .92f } };
    s.low = { { 2.75f, .30f }, { 2.0f, .22f }, { -1.9f, .23f }, { -2.75f, .33f } };
    screens(s, .90f, .30f, -2.20f, -2.62f, .64f);
    s.win = { { .62f, .12f }, { -.20f, -.22f }, { -1.00f, -1.02f }, { -2.38f, -2.06f } };
    s.doors = { .78f, -.22f, -1.06f };
    s.head = Head::SquareTwin; s.headY = .655f; s.headX = .70f; s.headW = .17f; s.headH = .058f;
    s.tailLamp = Tail::Tall; s.tailY = .74f; s.tailH = .13f;
    s.grille = Grille::Egg; s.grilleY = .655f; s.grilleH = .080f; s.grilleX = .46f;
    s.bumpY = .465f; s.bumpH = .070f; s.woody = true; s.handle = .80f; s.tread = .20f;
    s.rows = { .02f, -.86f, -1.60f }; s.seatCol = Vec3(.23f, .13f, .06f);
    return s;
}
static Shape outfield() {                                // for a dog, a kayak and muddy boots
    Shape s = start("Tarn", "Outfield", 2003, NyCarSort::Estate, 4.72f, 1.76f, 1.55f, 1.40f, -1.26f, .335f, 1480, 6, paint::green, paint::silver, paint::navy, paint::white);
    s.tub.cfx = .24f; s.tub.cfz = .24f; s.tub.crx = .18f; s.tub.crz = .16f; s.tub.bowF = .10f;
    s.top = { { 2.36f, .76f }, { 1.8f, .86f }, { 1.0f, .955f }, { 0, .975f }, { -1.4f, .99f }, { -2.36f, .98f } };
    s.low = { { 2.36f, .28f }, { 1.7f, .24f }, { -1.6f, .25f }, { -2.36f, .34f } };
    screens(s, 1.02f, .28f, -1.84f, -2.24f, .57f);
    s.win = { { .70f, .08f }, { -.16f, -.18f }, { -1.00f, -.98f }, { -1.88f, -1.68f } };
    s.doors = { .82f, -.18f, -1.04f };
    s.head = Head::Swept; s.headY = .70f; s.headX = .64f; s.headW = .19f; s.headH = .075f;
    s.tailLamp = Tail::Tall; s.tailY = .82f; s.tailH = .15f;
    s.grille = Grille::Mesh; s.grilleY = .70f; s.grilleH = .055f; s.grilleX = .36f;
    s.bumper = Bumper::Plastic; s.bumpY = .46f; s.bumpH = .085f; s.trimCol = Vec3(.09f, .092f, .095f); s.rubStrip = .44f; s.flare = .022f;
    s.rim = Rim::Star5; s.handle = .82f; s.tread = .20f; s.rows = { .08f, -.78f }; s.seatCol = Vec3(.15f, .15f, .14f);
    s.extra = [](Build& b) {                             // roof rails, always there
        if (b.lod == 2) return;
        const Shape& q = b.s;
        for (int i = 0; i < 3; ++i) {
            const float za = lerpf(q.z1 - .15f, q.z2 + .15f, (float)i / 3.0f), zb = lerpf(q.z1 - .15f, q.z2 + .15f, (float)(i + 1) / 3.0f);
            b.rod(b.m.trim, Vec3(q.roofHalf - .06f, b.roofY + .012f, za), Vec3(q.roofHalf - .06f, b.roofY + .012f, zb), .014f, ink::iron, 5);
        }
        for (float z : { q.z1 - .15f, q.z2 + .15f }) b.box(b.m.trim, Vec3(q.roofHalf - .06f, b.roofY - .02f, z), Vec3(.018f, .035f, .05f), ink::plastic);
    };
    return s;
}
static Shape tamarack() {                                // the family's second home, 2019
    Shape s = start("Halden", "Tamarack", 2019, NyCarSort::Tall, 4.66f, 1.88f, 1.69f, 1.40f, -1.30f, .365f, 1690, 10, paint::white, paint::graphite, paint::blue, paint::red);
    modern(s);
    s.top = { { 2.33f, .84f }, { 1.85f, .96f }, { 1.1f, 1.06f }, { 0, 1.09f }, { -1.3f, 1.13f }, { -2.33f, 1.14f } };
    s.low = { { 2.33f, .28f }, { 1.6f, .25f }, { -1.6f, .26f }, { -2.33f, .38f } };
    screens(s, 1.16f, .36f, -1.62f, -2.20f, .60f);
    s.win = { { .80f, .14f }, { -.12f, -.16f }, { -.98f, -.96f }, { -1.62f, -1.42f } };
    s.doors = { .90f, -.14f, -1.04f };
    s.headY = .84f; s.headX = .62f; s.headW = .20f; s.headH = .058f; s.tailLamp = Tail::Swept; s.tailY = .98f; s.tailX = .60f; s.tailH = .07f; s.tailW = .20f;
    s.grille = Grille::Mesh; s.grilleY = .72f; s.grilleH = .13f; s.grilleX = .40f;
    s.bumpY = .52f; s.tread = .24f; s.handle = .93f; s.exhausts = true; s.floorY = .34f;
    s.rows = { .12f, -.78f }; s.seatCol = Vec3(.07f, .065f, .06f);
    s.extra = [](Build& b) {                             // unpainted cladding along the sills
        if (b.lod) return;
        const float R = b.s.info.wheel + b.s.gapR + .03f;
        b.band(b.m.trim, b.tub().uz(b.s.info.axleF - R), b.tub().uz(b.s.info.axleR + R), .345f, .075f, .012f, ink::plastic, 6);
    };
    return s;
}
static Shape escarpment() {                              // takes up a bay and a half
    Shape s = start("Monmouth", "Escarpment", 2006, NyCarSort::Tall, 5.26f, 2.02f, 1.90f, 1.62f, -1.38f, .400f, 2550, 5, paint::black, paint::white, paint::silver, paint::wine);
    s.tub.cfx = .16f; s.tub.cfz = .16f; s.tub.crx = .14f; s.tub.crz = .10f; s.tub.bowF = .08f; s.tub.taperF = .05f; s.tub.taperR = .04f;
    s.top = { { 2.63f, 1.05f }, { 1.9f, 1.13f }, { 1.1f, 1.18f }, { -1, 1.20f }, { -2.63f, 1.19f } };
    s.low = { { 2.63f, .34f }, { 1.9f, .31f }, { -1.9f, .32f }, { -2.63f, .42f } };
    screens(s, 1.12f, .52f, -2.30f, -2.55f, .68f);
    s.win = { { .84f, .34f }, { -.04f, -.08f }, { -1.00f, -1.02f }, { -2.26f, -2.14f } };
    s.doors = { .96f, -.06f, -1.06f };
    s.round = .045f; s.tuck = .05f; s.nose = .03f; s.roofRound = .06f; s.crease = .60f; s.bulge = .03f; s.flare = .024f;
    s.head = Head::Square; s.headY = .93f; s.headX = .72f; s.headW = .20f; s.headH = .085f;
    s.tailLamp = Tail::Tall; s.tailY = 1.00f; s.tailH = .17f;
    s.grille = Grille::Egg; s.grilleY = .90f; s.grilleH = .14f; s.grilleX = .50f;
    s.bumper = Bumper::Body; s.bumpY = .60f; s.rim = Rim::Star5; s.rimCol = ink::chrome; s.tread = .27f; s.handle = 1.03f; s.trimCol = Vec3(.2f, .2f, .2f);
    s.rows = { .24f, -.68f, -1.50f }; s.seatCol = Vec3(.27f, .22f, .15f); s.floorY = .48f;
    s.extra = [](Build& b) {                             // a running board
        if (b.lod == 2) return;
        const float R = b.s.info.wheel + .10f, z = .5f * (b.s.info.axleF + b.s.info.axleR);
        b.box(b.m.trim, Vec3(b.tub().half - .01f, .34f, z), Vec3(.085f, .022f, .5f * (b.s.info.axleF - b.s.info.axleR) - R), ink::plastic);
    };
    return s;
}
static Shape drover() {                                  // drawn with a ruler in 1981
    Shape s = start("Castellan", "Drover", 1981, NyCarSort::Tall, 4.30f, 1.80f, 1.86f, 1.28f, -1.20f, .385f, 1850, 3, paint::cream, paint::green, paint::tan, paint::sky);
    eighties(s);
    s.tub.cfx = .08f; s.tub.cfz = .07f; s.tub.crx = .07f; s.tub.crz = .06f; s.tub.bowF = .02f; s.tub.bowR = .015f; s.tub.taperF = .02f; s.tub.taperR = .015f;
    s.top = { { 2.15f, 1.08f }, { 1, 1.12f }, { -2.15f, 1.12f } };
    s.low = { { 2.15f, .42f }, { 1.5f, .38f }, { -1.5f, .38f }, { -2.15f, .46f } };
    screens(s, .80f, .52f, -1.98f, -2.10f, .72f);
    s.bow0 = .03f; s.bow1 = .03f; s.bow2 = .02f; s.bow3 = .02f; s.pillarF = .06f; s.pillarR = .07f; s.nose = .01f; s.under = .02f; s.tuck = .03f; s.belly = .006f;
    s.win = { { .64f, .43f }, { -.10f, -.12f }, { -.94f, -.95f }, { -1.94f, -1.88f } };
    s.doors = { .80f, -.12f, -1.00f };
    s.roofCol = ink::white; s.dropF = s.dropR = .008f; s.roofCrown = .02f;
    s.head = Head::Round; s.headY = .92f; s.headX = .70f; s.headH = .090f;
    s.tailLamp = Tail::Small; s.tailY = .88f; s.tailX = .86f; s.tailW = .045f; s.tailH = .11f;
    s.grille = Grille::Rods; s.grilleY = .92f; s.grilleH = .10f; s.grilleX = .50f;
    s.bumper = Bumper::Blade; s.bumpY = .57f; s.bumpH = .065f; s.rim = Rim::Van; s.rimCol = ink::white * .8f; s.tread = .22f; s.handle = .99f; s.gapR = .075f; s.flare = .03f;
    s.rows = { .06f, -.74f }; s.seatCol = Vec3(.16f, .11f, .06f); s.floorY = .50f;
    s.extra = [](Build& b) {                             // the spare on the tailgate, a shovel would not be out of place
        if (b.lod == 2) return;
        b.both = false;
        const Vec3 back(0, 0, -1), at(.22f, .93f, b.tub().rear - .20f);
        b.ringOf(b.m.trim, at, back, .22f, .36f, .19f, ink::rubber, b.lod ? 8 : 16);
        b.disc(b.m.trim, at - back * .02f, back, .23f, .05f, ink::white * .8f, b.lod ? 8 : 14);
        b.rod(b.m.trim, at + Vec3(0, 0, .19f), at + Vec3(0, 0, .02f), .05f, ink::iron, 6);
        b.both = true;
    };
    return s;
}

// =========================== driven for pleasure =============================
static Shape evensong() {                                // a fastback with a long bonnet, 1967
    Shape s = start("Brandt", "Evensong", 1967, NyCarSort::Coupe, 4.52f, 1.72f, 1.29f, 1.34f, -1.18f, .320f, 1210, 2, paint::silver, paint::red, paint::green, paint::sky);
    chrome(s, Bumper::Blade);
    s.tub.cfx = .30f; s.tub.cfz = .30f; s.tub.crx = .26f; s.tub.crz = .30f; s.tub.bowF = .16f; s.tub.bowR = .10f; s.tub.taperF = .12f; s.tub.taperR = .13f; s.tub.hipR = .035f; s.tub.hipF = .02f;
    s.top = { { 2.26f, .66f }, { 1.5f, .82f }, { .7f, .84f }, { -.2f, .82f }, { -1.15f, .90f }, { -1.8f, .80f }, { -2.26f, .70f } };
    s.low = { { 2.26f, .28f }, { 1.6f, .19f }, { -1.5f, .19f }, { -2.26f, .30f } };
    s.round = .09f; s.crease = .52f; s.lean = .06f; s.crownF = .07f; s.valley = .018f; s.bulge = .03f; s.crownR = .05f;
    screens(s, .46f, -.12f, -.66f, -1.72f, .47f);
    s.roofRound = .08f; s.roofCrown = .05f; s.pillarR = .14f; s.taperT = .10f;
    s.win = { { .20f, -.26f }, { -.58f, -.52f } };
    s.post = .02f; s.doors = { .34f, -.68f };
    s.head = Head::Bug; s.headY = .60f; s.headX = .68f; s.headH = .088f;
    s.tailLamp = Tail::Round; s.tailY = .60f; s.tailX = .66f; s.tailH = .055f;
    s.grille = Grille::Egg; s.grilleY = .46f; s.grilleH = .055f; s.grilleX = .38f;
    s.bumpY = .40f; s.bumpH = .035f; s.rim = Rim::Wire; s.rimCol = ink::chrome; s.tread = .17f; s.handle = .72f; s.exhausts = true;
    s.rows = { -.30f }; s.seatCol = Vec3(.17f, .05f, .03f); s.floorY = .22f;
    return s;
}
static Shape quillon() {                                 // 1970, seven litres, eleven miles to the gallon
    Shape s = start("Monmouth", "Quillon", 1970, NyCarSort::Coupe, 4.92f, 1.92f, 1.31f, 1.52f, -1.32f, .345f, 1640, 3, paint::orange, paint::lime, paint::black, paint::blue);
    chrome(s, Bumper::Blade);
    s.tub.cfx = .16f; s.tub.cfz = .16f; s.tub.crx = .14f; s.tub.crz = .12f; s.tub.bowF = .08f; s.tub.taperF = .06f; s.tub.taperR = .06f; s.tub.hipR = .030f;
    s.top = { { 2.46f, .80f }, { 1.5f, .87f }, { .5f, .87f }, { -.4f, .86f }, { -1.3f, .94f }, { -2.46f, .90f } };
    s.low = { { 2.46f, .26f }, { 1.8f, .20f }, { -1.8f, .22f }, { -2.46f, .34f } };
    s.round = .05f; s.crease = .64f; s.bone = .010f; s.lean = .05f; s.bulge = .05f; s.nose = .015f;
    screens(s, .56f, -.12f, -.86f, -1.62f, .55f);
    s.pillarR = .20f; s.roofRound = .06f;
    s.win = { { .30f, -.26f }, { -.64f, -.58f } };
    s.doors = { .46f, -.76f };
    s.head = Head::Twin; s.headY = .665f; s.headX = .70f; s.headH = .072f;
    s.tailLamp = Tail::Bar; s.tailY = .74f; s.tailH = .040f;
    s.grille = Grille::Slot; s.grilleY = .665f; s.grilleH = .085f; s.grilleX = .92f;
    s.bumpY = .49f; s.bumpH = .045f; s.rim = Rim::Mag; s.rimCol = ink::chrome; s.tread = .25f; s.handle = .77f; s.exhausts = true; s.spoiler = true;
    s.rows = { -.22f, -.92f }; s.seatCol = Vec3(.035f, .034f, .034f); s.floorY = .24f;
    s.extra = [](Build& b) {                             // two stripes from lamp to lamp, and a scoop
        if (b.lod == 2) return;
        const Vec3 col = ink::plastic;
        const Shape& q = b.s;
        const int k = b.lod ? 3 : 8;
        auto run = [&](float z0, float z1) {
            for (int i = 0; i < k; ++i) {
                const float a = lerpf(z0, z1, (float)i / (float)k), c = lerpf(z0, z1, (float)(i + 1) / (float)k);
                b.quad(b.m.trim, Vec3(0, 1, 0), b.lid(.09f, a, .005f), b.lid(.09f, c, .005f), b.lid(.30f, c, .005f), b.lid(.30f, a, .005f), col);
            }
        };
        run(q.tub.front - .13f, q.z0 - .02f);
        run(q.z3 + .02f, q.tub.rear + .12f);
        const float zr0 = q.z1 - .02f, zr1 = q.z2 + .02f;
        b.quad(b.m.trim, Vec3(0, 1, 0), Vec3(.09f, b.roofY + .004f, zr0), Vec3(.09f, b.roofY + .004f, zr1), Vec3(.30f, b.roofY - .003f, zr1), Vec3(.30f, b.roofY - .003f, zr0), col);
        const Vec3 at = b.lid(0, 1.15f);
        b.quad(b.m.paint, Vec3(0, 1, .1f), at + Vec3(0, .07f, .16f), at + Vec3(.19f, .055f, .14f), at + Vec3(.22f, -.01f, -.34f), at + Vec3(0, 0, -.38f), ink::body);
        b.quad(b.m.trim, Vec3(0, 0, 1), at + Vec3(0, .07f, .16f), at + Vec3(.19f, .055f, .14f), at + Vec3(.21f, -.03f, .14f), at + Vec3(0, -.03f, .16f), ink::dark);
        b.quad(b.m.paint, Vec3(1, .2f, 0), at + Vec3(.19f, .055f, .14f), at + Vec3(.21f, -.04f, .14f), at + Vec3(.22f, -.02f, -.34f), at + Vec3(.22f, -.01f, -.34f), ink::body);
    };
    return s;
}
static Shape razorbill() {                               // a doorstop with a radio, 1985
    Shape s = start("Vantaggio", "Razorbill", 1985, NyCarSort::Sports, 4.28f, 1.90f, 1.15f, 1.18f, -1.20f, .320f, 1290, 1, paint::red, paint::white, paint::black, paint::yellow);
    eighties(s);
    s.tub.bowF = .12f; s.tub.taperF = .10f; s.tub.hipR = .05f; s.tub.cfx = .16f; s.tub.cfz = .20f;
    s.top = { { 2.14f, .50f }, { 1.6f, .62f }, { .9f, .73f }, { 0, .78f }, { -.9f, .87f }, { -2.14f, .86f } };
    s.low = { { 2.14f, .20f }, { 1.5f, .16f }, { -1.5f, .18f }, { -2.14f, .28f } };
    s.round = .035f; s.bone = .012f; s.crease = .48f; s.nose = .05f; s.lean = .05f;
    screens(s, 1.02f, .02f, -.48f, -1.02f, .50f);
    s.bow0 = .16f; s.dropF = .02f; s.pillarR = .16f;
    s.win = { { .62f, -.16f }, { -.58f, -.34f } };
    s.doors = { .68f, -.62f };
    s.head = Head::Popup; s.headY = .46f; s.headX = .72f; s.headW = .13f; s.headH = .035f;
    s.tailLamp = Tail::Bar; s.tailY = .70f; s.tailH = .045f;
    s.grille = Grille::None; s.bumpY = .36f; s.bumpH = .05f; s.rim = Rim::Star5; s.tread = .26f; s.handle = .70f; s.exhausts = true; s.spoiler = true; s.aerial = false;
    s.rows = { -.14f }; s.seatCol = Vec3(.30f, .23f, .15f); s.floorY = .20f;
    s.extra = [](Build& b) {                             // slats over the engine, gills in front of the rear wheels, eyelids
        if (b.lod) return;
        for (int i = 0; i < 6; ++i) { const float z = -1.12f - .11f * (float)i; b.box(b.m.trim, b.lid(.24f, z, .012f), Vec3(.24f, .007f, .040f), ink::plastic, -.25f); }
        for (int i = 0; i < 4; ++i) { const float y = .42f + .06f * (float)i; b.patch(b.m.trim, { b.tub().uz(-.44f), y }, { b.tub().uz(-.76f), y }, { b.tub().uz(-.76f), y + .030f }, { b.tub().uz(-.44f), y + .030f }, .004f, ink::dark); }
        const float x0 = .46f, x1 = .74f, z0 = 1.76f, z1 = 1.50f;
        const Vec3 p[4] = { b.lid(x0, z0, .004f), b.lid(x1, z0, .004f), b.lid(x1, z1, .004f), b.lid(x0, z1, .004f) };
        for (int i = 0; i < 4; ++i) {
            const Vec3 a = p[i], c = p[(i + 1) & 3], e = normalize(cross(Vec3(0, 1, 0), c - a)) * .004f;
            b.quad(b.m.trim, Vec3(0, 1, 0), a - e, c - e, c + e, a + e, ink::gap);
        }
    };
    return s;
}
static Shape cormorant() {                               // low, wide, and never out of second gear in this town
    Shape s = start("Vantaggio", "Cormorant", 2018, NyCarSort::Sports, 4.54f, 1.96f, 1.24f, 1.30f, -1.26f, .350f, 1520, 1, paint::yellow, paint::graphite, paint::red, paint::white);
    modern(s);
    s.tub.hipF = .04f; s.tub.hipR = .06f; s.tub.taperF = .12f; s.tub.taperR = .10f; s.tub.cfx = .42f; s.tub.cfz = .46f;
    s.top = { { 2.27f, .56f }, { 1.75f, .74f }, { 1.3f, .80f }, { .5f, .80f }, { -.4f, .85f }, { -1.25f, .95f }, { -2.27f, .86f } };
    s.low = { { 2.27f, .15f }, { 1.5f, .13f }, { -1.5f, .14f }, { -2.27f, .30f } };
    s.round = .09f; s.crease = .50f; s.lean = .07f; s.valley = .035f; s.crownF = .035f; s.tuck = .09f;
    screens(s, .92f, -.06f, -.62f, -1.76f, .47f);
    s.roofRound = .08f; s.roofCrown = .045f; s.pillarR = .16f; s.taperT = .10f;
    s.win = { { .50f, -.22f }, { -.66f, -.47f } };
    s.post = .02f; s.doors = { .62f, -.62f };
    s.headY = .60f; s.headX = .66f; s.headW = .16f; s.headH = .07f; s.tailLamp = Tail::Round; s.tailY = .70f; s.tailX = .66f; s.tailH = .062f;
    s.grille = Grille::Slot; s.grilleY = .33f; s.grilleH = .06f; s.grilleX = .50f;
    s.bumpY = .36f; s.rim = Rim::Multi; s.rimCol = ink::alloy * .5f; s.tread = .29f; s.gapR = .035f; s.handle = .74f; s.flushHandles = true; s.exhausts = true; s.spoiler = true;
    s.rows = { -.22f }; s.seatCol = Vec3(.22f, .03f, .025f); s.floorY = .18f;
    return s;
}
static Shape promenade() {                               // 1964: top down, radio on
    Shape s = start("Monmouth", "Promenade", 1964, NyCarSort::Open, 5.34f, 1.98f, 1.36f, 1.62f, -1.44f, .340f, 1820, 2, paint::sky, paint::red, paint::white, paint::mint);
    chrome(s, Bumper::Blade);
    s.tub.cfx = .13f; s.tub.cfz = .13f; s.tub.crx = .12f; s.tub.crz = .12f; s.tub.bowF = .05f; s.tub.taperF = .05f; s.tub.taperR = .05f;
    s.top = { { 2.67f, .85f }, { 1.6f, .90f }, { .7f, .89f }, { -.8f, .88f }, { -1.6f, .93f }, { -2.67f, .90f } };
    s.low = { { 2.67f, .28f }, { 2.0f, .21f }, { -1.9f, .22f }, { -2.67f, .32f } };
    s.crease = .72f; s.bone = .012f; s.round = .04f; s.lean = .03f;
    screens(s, .82f, .20f, -.90f, -1.46f, .66f);
    s.hat = Hat::Folded; s.bow1 = .12f;
    s.win = { { .56f, .05f }, { -.62f, -.60f } };
    s.doors = { .72f, -.62f }; s.mirrorZ = .56f;
    s.head = Head::Twin; s.headY = .70f; s.headX = .74f; s.headH = .075f;
    s.tailLamp = Tail::Twin; s.tailY = .74f; s.tailX = .80f; s.tailH = .062f;
    s.grille = Grille::Bars; s.grilleY = .70f; s.grilleH = .085f; s.grilleX = .46f;
    s.bumpY = .49f; s.bumpH = .055f; s.whitewall = true; s.handle = .78f; s.rubStrip = .73f; s.tread = .19f;
    s.rows = { -.02f, -.86f }; s.seatCol = Vec3(.55f, .52f, .45f); s.frontBench = 1;
    return s;
}
static Shape skylight() {                                // a roadster with its hood up, 1992
    Shape s = start("Shirogane", "Skylight", 1992, NyCarSort::Open, 3.96f, 1.68f, 1.23f, 1.14f, -1.12f, .295f, 960, 3, paint::red, paint::green, paint::blue, paint::black);
    s.tub.cfx = .36f; s.tub.cfz = .38f; s.tub.crx = .32f; s.tub.crz = .30f; s.tub.bowF = .16f; s.tub.bowR = .10f; s.tub.taperF = .10f; s.tub.taperR = .10f; s.tub.hipR = .02f;
    s.top = { { 1.98f, .58f }, { 1.4f, .72f }, { .6f, .79f }, { -.4f, .79f }, { -1.1f, .84f }, { -1.98f, .74f } };
    s.low = { { 1.98f, .20f }, { 1.4f, .165f }, { -1.4f, .175f }, { -1.98f, .27f } };
    s.round = .09f; s.lean = .05f; s.crownF = .06f; s.crownR = .06f; s.crease = .52f;
    screens(s, .54f, .00f, -.62f, -1.02f, .49f);
    s.hat = Hat::Cloth; s.roofRound = .07f; s.roofCrown = .04f; s.pillarR = .16f;
    s.win = { { .26f, -.15f }, { -.54f, -.44f } };
    s.doors = { .42f, -.60f };
    s.head = Head::Popup; s.headY = .50f; s.headX = .66f; s.headW = .10f; s.headH = .035f;
    s.tailLamp = Tail::Swept; s.tailY = .60f; s.tailX = .60f; s.tailW = .16f; s.tailH = .055f;
    s.grille = Grille::Slot; s.grilleY = .33f; s.grilleH = .055f; s.grilleX = .44f;
    s.bumper = Bumper::Body; s.bumpY = .38f; s.rim = Rim::Star5; s.tread = .19f; s.handle = .70f; s.trimCol = Vec3(.2f, .2f, .2f);
    s.rows = { -.26f }; s.seatCol = Vec3(.05f, .05f, .052f); s.floorY = .20f;
    return s;
}
static Shape moonliner() {                               // the year everybody wanted a rocket
    Shape s = start("Monmouth", "Moonliner", 1957, NyCarSort::Large, 5.36f, 1.98f, 1.50f, 1.58f, -1.38f, .350f, 1790, 2, paint::mint, paint::sky, paint::cream, paint::red);
    chrome(s, Bumper::Blade);
    s.tub.cfx = .22f; s.tub.cfz = .22f; s.tub.crx = .18f; s.tub.crz = .16f; s.tub.bowF = .08f; s.tub.bowR = .06f; s.tub.taperF = .05f; s.tub.taperR = .07f;
    s.top = { { 2.68f, .92f }, { 1.8f, .985f }, { .8f, .98f }, { -.4f, .95f }, { -1.5f, .93f }, { -2.68f, .88f } };
    s.low = { { 2.68f, .30f }, { 2.0f, .23f }, { -1.9f, .24f }, { -2.68f, .33f } };
    s.round = .085f; s.crease = .60f; s.valley = .045f; s.crownF = .05f; s.crownR = .05f; s.lean = .035f;
    screens(s, .92f, .38f, -.92f, -1.50f, .60f);
    s.bow0 = .26f; s.bow1 = .16f; s.bow2 = .10f; s.bow3 = .16f; s.roofRound = .09f; s.roofCrown = .05f; s.pillarF = .06f;
    s.win = { { .52f, .13f }, { -.20f, -.21f }, { -.98f, -.72f } };
    s.doors = { .66f, -.20f, -1.02f }; s.roofCol = ink::white;
    s.head = Head::Bug; s.headY = .82f; s.headX = .77f; s.headH = .098f;
    s.tailLamp = Tail::Fin; s.tailY = .92f; s.tailX = .84f; s.tailH = .058f;
    s.grille = Grille::Egg; s.grilleY = .655f; s.grilleH = .080f; s.grilleX = .66f;
    s.bumpY = .485f; s.bumpH = .070f; s.whitewall = true; s.skirt = true; s.handle = .82f; s.rubStrip = .76f; s.tread = .18f;
    s.rows = { .06f, -.80f }; s.seatCol = Vec3(.34f, .42f, .36f); s.frontBench = 1;
    s.extra = [](Build& b) {                             // a second colour in the dart along the flank
        if (b.lod == 2) return;
        const Loop& l = b.tub();
        for (int i = 0; i < 8; ++i) {
            const float z0 = lerpf(-.55f, l.zR(), (float)i / 8.0f), z1 = lerpf(-.55f, l.zR(), (float)(i + 1) / 8.0f), h0 = .075f * (float)i / 8.0f, h1 = .075f * (float)(i + 1) / 8.0f;
            b.patch(b.m.trim, { l.uz(z0), .765f }, { l.uz(z1), .765f }, { l.uz(z1), .775f + h1 }, { l.uz(z0), .775f + h0 }, .006f, ink::white);
        }
        if (b.lod) return;
        const Vec3 at = b.lid(.30f, 2.28f, .02f);        // gun sights on the bonnet
        b.rod(b.m.gloss, at, at - Vec3(0, -.012f, .34f), .014f, ink::chrome, 6);
    };
    return s;
}

Shape nyCarShape(NyCarId id) {
    static Shape (*const make[kNyCars])() = {
        pip, minnow, wisp, errand, halden, civility, cordelia, baronet, homestead, outfield, evensong, quillon, razorbill, cormorant,
        promenade, skylight, moonliner, tamarack, escarpment, drover, haymaker, stevedore, packhorse, longshore, tallboy, breadbox,
        lollop, fareway, embassy, requiem, trestle, pip };
    return make[(int)id]();
}

} // namespace nycars
} // namespace pm
