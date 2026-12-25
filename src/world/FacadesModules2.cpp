// =============================================================================
//  FacadesModules2.cpp - the rest of the module library: stoops, cornices,
//  services, fire escapes, shops, roofs, and what the institution and the
//  church need. The openings are in FacadesModules.cpp.
// =============================================================================
#include "FacadesMesh.h"

namespace pm {
namespace facademesh {

void reveal(B& b, bool top, FMat mat, FTint tint, float deep);
std::vector<PP> consoleProfile(float h, float d);
void knob(B& b, A x, A y, float z);
bool buildOpeningModule(FModule mod, B& b);

static const FMat kTrim2 = FMat::Trim;
constexpr float kReveal2 = 0.19f;

static std::vector<PP> console2(const B& b, float h, float d) {
    if (b.lod == 0) return consoleProfile(h, d);
    return { { 0, 0 }, { d, 0 }, { d, -h * .22f }, { d * .5f, -h * .5f }, { d * .22f, -h * .85f }, { 0, -h } };
}

// ------------------------------------------------------------------ stoop ---
static void stoop(B& b) {                 // half = the collision box; origin = its centre
    b.nom = Vec3(1.15f, .38f, 1.0f);
    const int n = 4;
    const float tr = .27f, ch = .20f;
    b.use(FMat::Granite, FTint::Steps); b.grain = gx;
    for (int i = 0; i < n; ++i) {
        const float a0 = -1 + 2.0f * i / n, a1 = -1 + 2.0f * (i + 1) / n, zf = -tr * i;
        const A back = i == n - 1 ? L() : R(zf - tr);
        b.face(P3{ L(ch), F(a0), R(zf) }, P3{ R(-ch), F(a0), R(zf) }, P3{ R(-ch), F(a1, -.045f), R(zf) }, P3{ L(ch), F(a1, -.045f), R(zf) }, gz, .7f, .7f, .8f, .8f);
        b.box(L(ch), R(-ch), F(a1, -.045f), F(a1), back, R(zf + .022f), .012f, PZ | PY | NY);
    }
    b.use(kTrim2, FTint::Trim);
    for (int s = -1; s <= 1; s += 2) {
        const A x0 = s < 0 ? L() : R(-ch), x1 = s < 0 ? L(ch) : R();
        b.grain = gz;
        b.box(x0, x1, L(), R(-.07f), L(), R(-.10f), .010f, PX | NX | PZ | PY);
        b.box(x0 - .02f, x1 + .02f, R(-.07f), R(0), L(), R(-.08f), .014f, ALL);
        b.grain = gy;
        b.box(x0 - .02f, x1 + .02f, L(), R(.02f), R(-.26f), R(.0f), .012f, ALL);
        b.box(x0 - .045f, x1 + .045f, R(.02f), R(.08f), R(-.285f), R(.025f), .014f, ALL);
        b.box(x0 - .045f, x1 + .045f, L(), L(.12f), R(-.285f), R(.02f), .010f, ALL);
    }
}
static void stoopRail(B& b) {             // same box
    b.nom = Vec3(1.15f, .38f, 1.0f);
    for (int s = -1; s <= 1; s += 2) {
        const A x = s < 0 ? L(.10f) : R(-.10f);
        const float h = .84f;
        b.use(FMat::Iron, FTint::Black); b.grain = gz;
        b.box(x - .026f, x + .026f, R(h - .028f), R(h), L(), R(-.16f), .010f);
        b.box(x - .012f, x + .012f, R(.10f), R(.115f), L(), R(-.16f), .003f);
        b.box(x - .012f, x + .012f, R(h - .16f), R(h - .145f), L(), R(-.16f), .003f);
        b.grain = gy;
        const int n = b.lod == 2 ? 6 : 13;
        for (int i = 0; i < n; ++i) {
            const float t = (i + .7f) / (n + .4f);
            const A z{ -1 + 2 * t, -.16f * t };
            b.box(x - .008f, x + .008f, R(0), R(h - .028f), z - .008f, z + .008f, .002f, PX | NX | PZ | NZ);
            if (b.lod != 0) continue;
            b.lathe(x, z, { { R(h * .50f - .05f), .008f }, { R(h * .50f), .022f }, { R(h * .50f + .05f), .008f } }, 8);
            if (i == n - 1) continue;
            for (int k = 0; k < 10; ++k) {
                const float a0 = TWO_PI * k / 10, a1 = TWO_PI * (k + 1) / 10, r = .052f;
                const A zc = z + .072f;
                b.bar(P3{ x, R(h - .087f + r * std::sin(a0)), zc + r * std::cos(a0) }, P3{ x, R(h - .087f + r * std::sin(a1)), zc + r * std::cos(a1) }, .005f, 5);
            }
        }
        b.lathe(x, R(-.13f), { { R(.08f), .060f }, { R(.12f), .060f }, { R(.14f), .042f }, { R(.20f), .036f }, { R(.24f), .050f }, { R(.28f), .038f },
                               { R(.70f), .032f }, { R(.74f), .052f }, { R(.78f), .040f }, { R(.86f), .040f }, { R(.90f), .058f }, { R(.93f), .046f },
                               { R(.95f), .030f }, { R(1.00f), .056f }, { R(1.06f), .052f }, { R(1.11f), .020f }, { R(1.13f), .0f } }, 16);
    }
}
static void areaHatch(B& b) {             // half = the cellar box; two steel leaves on a kerb
    b.nom = Vec3(.70f, .28f, .50f); b.use(FMat::Cement, FTint::Grey); b.grain = gx;
    const float t = .10f;
    for (int s = -1; s <= 1; s += 2) {
        const A x0 = s < 0 ? L() : R(-t), x1 = s < 0 ? L(t) : R();
        auto P = [&](const A& x, bool top, bool front) { return P3{ x, top ? (front ? C(-.02f) : R()) : L(), front ? R() : L() }; };
        b.poly(P(x0, false, false), P(x0, false, true), P(x0, true, true), P(x0, true, false), Vec3(-1, 0, 0));
        b.poly(P(x1, false, false), P(x1, false, true), P(x1, true, true), P(x1, true, false), Vec3(1, 0, 0));
        b.poly(P(x0, true, false), P(x1, true, false), P(x1, true, true), P(x0, true, true), Vec3(0, 1, .3f));
    }
    b.face(P3{ L(), L(), R() }, P3{ R(), L(), R() }, P3{ R(), C(-.02f), R() }, P3{ L(), C(-.02f), R() }, gz, .6f, .6f, 1, 1);
    const Vec3 n = normalize(Vec3(0, 1.0f, .30f));
    auto Q = [&](A x, float tt, float up) { return P3{ x, A{ 1 - tt, -.02f * tt - .012f + up }, A{ -1 + 2 * tt, 0 } }; };
    for (int s = 0; s < 2; ++s) {
        const A x0 = s ? C(.006f) : L(t - .02f), x1 = s ? R(-t + .02f) : C(-.006f);
        b.use(FMat::Metal, FTint::Steps);
        b.poly(Q(x0, .0f, 0), Q(x1, 0, 0), Q(x1, .985f, 0), Q(x0, .985f, 0), n);
        b.poly(Q(x0, .985f, 0), Q(x1, .985f, 0), Q(x1, .985f, -.04f), Q(x0, .985f, -.04f), gz);
        if (b.lod == 2) continue;
        const int nb = b.lod == 0 ? 9 : 5;
        for (int i = 0; i < nb; ++i) {
            const float tt = .06f + .88f * i / (nb - 1);
            b.poly(Q(x0 + .03f, tt - .006f, .004f), Q(x1 - .03f, tt - .006f, .004f), Q(x1 - .03f, tt + .006f, .004f), Q(x0 + .03f, tt + .006f, .004f), n);
        }
        const A hx = s ? C(.09f) : C(-.09f);
        b.use(FMat::Iron, FTint::Black);
        b.bar(P3{ hx, F(.1f, .0f), F(.4f, .02f) }, P3{ hx, F(.1f, .045f), F(.4f, .03f) }, .008f, 6);
        b.bar(P3{ hx, F(.1f, .045f), F(.4f, .03f) }, P3{ hx, F(-.02f, .035f), F(.7f, .02f) }, .008f, 6);
    }
}

// ---------------------------------------------------------------- cornice ---
static void corniceCrown(B& b) {
    b.nom = Vec3(5, 1, 1); b.use(FMat::WoodPaint, FTint::Cornice); b.grain = gx; b.wx0 = 0;
    if (b.lod == 2)
        b.profX({ { 0, .44f }, { .33f, .40f }, { .33f, .28f }, { .22f, .16f }, { .10f, .08f }, { .04f, 0 } }, L(), R(), C(0), C(0), 1, 1);
    else
        b.profX({ { -.05f, .45f }, { .30f, .425f }, { .325f, .415f }, { .335f, .385f }, { .330f, .370f }, { .315f, .358f }, { .300f, .335f },
                  { .292f, .305f }, { .280f, .285f }, { .262f, .275f }, { .258f, .205f }, { .205f, .195f }, { .195f, .170f }, { .160f, .150f },
                  { .120f, .135f }, { .095f, .105f }, { .085f, .060f }, { .070f, .050f }, { .062f, .020f }, { .040f, 0 } },
                L(), R(), C(0), C(0), 1, 1);
    b.wx0 = -1;
}
static void corniceBracket(B& b) {
    b.use(FMat::WoodPaint, FTint::Cornice); b.grain = gy;
    const float w = .075f;
    b.profX(console2(b, .66f, .235f), C(-w), C(w), C(0), C(0), 0, 0, .7f);
    if (b.lod == 2) return;
    b.box(C(-w - .018f), C(w + .018f), C(-.045f), C(0), C(0), C(.25f), .006f, ALL);
    b.box(C(-.035f), C(.035f), C(-.60f), C(-.10f), C(.02f), C(.075f), .006f, PZ | PX | NX);
    b.box(C(-w - .010f), C(w + .010f), C(-.70f), C(-.655f), C(0), C(.055f), .006f, ALL);
    b.lathe(C(0), C(.06f), { { C(-.80f), .002f }, { C(-.775f), .022f }, { C(-.74f), .030f }, { C(-.71f), .020f }, { C(-.70f), .032f } }, 10);
}
static void friezePanel(B& b) {           // half x: between brackets, half y
    b.nom = Vec3(.5f, .25f, 1); b.use(FMat::WoodPaint, FTint::Cornice); b.grain = gx;
    b.box(L(), R(), R(-.05f), R(), C(0), C(.035f), .006f, NOBACK);
    b.box(L(), R(), L(), L(.06f), C(0), C(.045f), .008f, NOBACK);
    b.face(P3{ L(), L(.06f), C(.006f) }, P3{ R(), L(.06f), C(.006f) }, P3{ R(), R(-.05f), C(.006f) }, P3{ L(), R(-.05f), C(.006f) }, gz, .8f, .8f, .55f, .55f);
    if (b.lod == 2) return;
    b.box(L(.10f), R(-.10f), L(.12f), R(-.11f), C(.006f), C(.026f), .008f, NOBACK);
    b.panel(L(.13f), R(-.13f), L(.15f), R(-.14f), C(.0262f), .012f, .012f, .026f);
}
static void brickCorbel(B& b) {           // half x; a corbel table in the wall's own brick
    b.nom = Vec3(5, 1, 1); b.use(FMat::Wall, FTint::Wall); b.grain = gx;
    const float c = .0677f;
    b.wx0 = 0;
    for (int i = 0; i < 3; ++i)
        b.box(L(-.012f * (i + 1)), R(.012f * (i + 1)), C(c * (i + 2)), C(c * (i + 3)), C(0), C(.028f * (i + 1)), .003f, NOBACK);
    b.wx0 = -1;
    const int n = b.lod == 2 ? 0 : 41;
    b.use(FMat::Brownstone, FTint::Wall);
    for (int i = 0; i < n; ++i) {
        const float a = -1 + 2 * (i + .5f) / n;
        b.extra = rnd(i, 3) * 2 - 1; b.ao = .85f + .15f * rnd(i, 4);
        b.box(F(a, -.05f), F(a, .05f), C(.0f), C(c * 2 - .004f), C(0), C(.028f), .003f, NOBACK);
    }
    b.extra = 0; b.ao = 1;
}
static void coping(B& b) {
    b.nom = Vec3(5, 1, 1); b.use(FMat::Limestone, FTint::Trim); b.grain = gx; b.wx0 = 0;
    b.profX(b.lod == 0 ? std::vector<PP>{ { -.34f, .085f }, { .030f, .060f }, { .046f, .056f }, { .050f, .046f }, { .050f, .008f }, { .044f, 0 },
                                          { .030f, 0 }, { .024f, .008f }, { .016f, 0 }, { 0, 0 } }
                       : std::vector<PP>{ { -.34f, .085f }, { .05f, .056f }, { .05f, 0 }, { 0, 0 } },
            L(), R(), C(0), C(0), 2, 2, .9f);
    b.face(P3{ L(.34f), C(.085f), C(-.34f) }, P3{ R(-.34f), C(.085f), C(-.34f) }, P3{ R(-.34f), C(0), C(-.34f) }, P3{ L(.34f), C(0), C(-.34f) }, -gz);
    b.wx0 = -1;
}
static void belt(B& b) {
    b.nom = Vec3(5, 1, 1); b.use(kTrim2, FTint::Trim); b.grain = gx; b.wx0 = 0;
    b.profX(b.lod == 2 ? std::vector<PP>{ { 0, .20f }, { .07f, .18f }, { .07f, .10f }, { .03f, 0 }, { 0, 0 } }
                       : std::vector<PP>{ { 0, .205f }, { .070f, .190f }, { .078f, .180f }, { .078f, .150f }, { .070f, .142f }, { .060f, .138f },
                                          { .056f, .118f }, { .044f, .098f }, { .034f, .088f }, { .030f, .020f }, { .024f, 0 }, { 0, 0 } },
            L(), R(), C(0), C(0), 1, 1);
    b.wx0 = -1;
}
static void quoin(B& b) {
    b.nom = Vec3(.22f, .16f, 1); b.use(kTrim2, FTint::Trim); b.grain = gx;
    b.box(L(), R(), L(.006f), R(-.006f), C(0), C(.030f), .014f, NOBACK);
}
static void waterTable(B& b) {            // half x, half y = half the plinth's height
    b.nom = Vec3(5, .38f, 1); b.use(kTrim2, FTint::Trim, FF_Ashlar); b.grain = gx;
    b.box(L(-.045f), R(.045f), L(), R(-.06f), C(0), C(.045f), .0f, PZ | PX | NX);
    b.use(kTrim2, FTint::Trim); b.wx0 = 0;
    b.profX({ { 0, .045f }, { .050f, .015f }, { .066f, .005f }, { .070f, -.010f }, { .070f, -.040f }, { .060f, -.055f }, { .045f, -.060f } }, L(), R(), R(), C(0), 1, 1);
    b.wx0 = -1;
}
static void pilaster(B& b) {              // half x, half y
    b.nom = Vec3(.2f, 3, 1); b.use(kTrim2, FTint::Trim); b.grain = gy;
    b.box(L(), R(), L(.30f), R(-.22f), C(0), C(.050f), .010f, NOBACK);
    b.grain = gx;
    b.box(L(-.03f), R(.03f), L(), L(.28f), C(0), C(.085f), .012f, NOBACK);
    b.box(L(-.015f), R(.015f), L(.28f), L(.32f), C(0), C(.068f), .010f, NOBACK);
    b.box(L(-.015f), R(.015f), R(-.24f), R(-.20f), C(0), C(.068f), .008f, NOBACK);
    b.box(L(-.03f), R(.03f), R(-.17f), R(), C(0), C(.085f), .010f, NOBACK);
    b.box(L(), R(), R(-.21f), R(-.17f), C(0), C(.06f), .006f, NOBACK);
}

// --------------------------------------------------------------- services ---
static void pipe(B& b) {
    b.nom = Vec3(1, 3, 1); b.use(FMat::Metal, FTint::Cornice);
    b.lathe(C(0), C(.075f), { { L(), .042f }, { R(), .042f } }, 14);
}
static void pipeHead(B& b) {
    b.use(FMat::Metal, FTint::Cornice); b.grain = gx;
    b.box(C(-.13f), C(.13f), C(.0f), C(.20f), C(.0f), C(.19f), .010f, ALL);
    b.box(C(-.15f), C(.15f), C(.17f), C(.21f), C(0), C(.21f), .008f, ALL);
    b.lathe(C(0), C(.085f), { { C(-.16f), .044f }, { C(-.10f), .060f }, { C(0), .10f } }, 12);
}
static void pipeShoe(B& b) {
    b.use(FMat::Metal, FTint::Cornice);
    b.bar(P3{ C(0), C(.18f), C(.075f) }, P3{ C(0), C(.07f), C(.13f) }, .044f, 12);
    b.bar(P3{ C(0), C(.08f), C(.12f) }, P3{ C(0), C(.04f), C(.24f) }, .044f, 12);
}
static void pipeClamp(B& b) {
    if (b.lod == 2) return;
    b.use(FMat::Metal, FTint::Cornice);
    b.lathe(C(0), C(.075f), { { C(-.035f), .043f }, { C(-.035f), .052f }, { C(.035f), .052f }, { C(.035f), .043f } }, 14);
    b.box(C(-.07f), C(.07f), C(-.018f), C(.018f), C(0), C(.016f), .003f, NOBACK);
    b.box(C(-.018f), C(.018f), C(-.018f), C(.018f), C(0), C(.04f), .003f, NOBACK);
}

static void escapePlatform(B& b) {        // half x; y = 0 is the deck
    b.nom = Vec3(1.15f, 1, 1); b.use(FMat::Iron, FTint::Black);
    const float d = .92f, z0 = .06f, h = .92f;
    b.grain = gx;
    b.box(L(), R(), C(-.05f), C(.012f), C(d - .02f), C(d), .003f);
    b.box(L(), R(), C(-.05f), C(.012f), C(z0), C(z0 + .02f), .003f);
    b.grain = gz;
    b.box(L(), L(.02f), C(-.05f), C(.012f), C(z0), C(d), .003f);
    b.box(R(-.02f), R(), C(-.05f), C(.012f), C(z0), C(d), .003f);
    const int n = b.lod == 0 ? 17 : b.lod == 1 ? 9 : 0;                  // the deck: flats
    const float fw = b.lod == 0 ? .016f : .03f;
    b.grain = gx;
    for (int i = 0; i < n; ++i) {
        const float z = z0 + .03f + (d - z0 - .06f) * i / (n - 1);
        b.box(L(.02f), R(-.02f), C(-.004f), C(.004f), C(z - fw), C(z + fw), 0, PY | NY | PZ | NZ);
    }
    if (n == 0) b.box(L(), R(), C(-.004f), C(.004f), C(z0), C(d), 0, PY | NY);
    b.grain = gz;
    for (float a : { -.5f, 0.0f, .5f }) b.box(F(a, -.012f), F(a, .012f), C(-.04f), C(-.004f), C(z0), C(d), .002f);
    b.grain = gx;
    for (float y : { h, h * .52f }) {
        const float t = y == h ? .016f : .010f;
        b.box(L(), R(), C(y - t), C(y + t * .4f), C(d - .02f), C(d + .004f), .003f);
    }
    b.grain = gz;
    for (int s = -1; s <= 1; s += 2) {
        const A x = s < 0 ? L(.01f) : R(-.01f);
        for (float y : { h, h * .52f }) b.box(x - .012f, x + .012f, C(y - .012f), C(y + .006f), C(z0), C(d), .003f);
    }
    b.grain = gy;
    const int nb = b.lod == 0 ? 19 : b.lod == 1 ? 10 : 5;
    for (int i = 0; i < nb; ++i) {
        const float a = -1 + 2.0f * i / (nb - 1), t = (i == 0 || i == nb - 1) ? .014f : .0065f;
        const A x = F(a, a < 0 ? .014f : a > 0 ? -.014f : 0);
        b.box(x - t, x + t, C(-.03f), C(h), C(d - .018f), C(d - .002f), .002f, PX | NX | PZ | NZ);
    }
    if (b.lod < 2)
        for (int s = -1; s <= 1; s += 2) for (int i = 1; i < 6; ++i) {
            const A x = s < 0 ? L(.01f) : R(-.01f);
            const float z = z0 + (d - z0) * i / 6;
            b.box(x - .006f, x + .006f, C(0), C(h), C(z - .006f), C(z + .006f), .002f, PX | NX | PZ | NZ);
        }
    for (float a : { -.82f, .82f }) {     // raking brackets, a plate on the wall
        b.bar(P3{ F(a), C(-.03f), C(d - .08f) }, P3{ F(a), C(-.72f), C(.0f) }, .016f, 8);
        b.box(F(a, -.03f), F(a, .03f), C(-.80f), C(-.62f), C(0), C(.012f), .003f, NOBACK);
        b.box(F(a, -.018f), F(a, .018f), C(-.05f), C(-.01f), C(0), C(d - .02f), .003f);
    }
}
static void escapeStair(B& b) {           // half y = half the rise; from the deck below to the one above
    b.nom = Vec3(1.0f, 1.55f, 1); b.use(FMat::Iron, FTint::Black);
    const float z0 = .46f, z1 = .84f;
    const int n = b.lod == 2 ? 6 : 12;
    for (float z : { z0, z1 }) {
        b.bar(P3{ C(-.75f), L(0), C(z) }, P3{ C(.75f), R(0), C(z) }, .022f, 6);
        if (b.lod == 2) continue;
        b.bar(P3{ C(-.75f), L(.80f), C(z) }, P3{ C(.75f), R(.80f), C(z) }, .012f, 6);
        for (int i = 0; i < 5; ++i) {
            const float t = (i + .5f) / 5;
            b.bar(P3{ C(-.75f + 1.5f * t), F(-1 + 2 * t), C(z) }, P3{ C(-.75f + 1.5f * t), F(-1 + 2 * t, .80f), C(z) }, .008f, 5);
        }
    }
    b.grain = gz;
    for (int i = 1; i < n; ++i) {
        const float t = (float)i / n;
        b.box(C(-.75f + 1.5f * t - .075f), C(-.75f + 1.5f * t + .075f), F(-1 + 2 * t, -.012f), F(-1 + 2 * t, .0f), C(z0), C(z1), .002f, ALL);
    }
}
static void escapeLadder(B& b) {
    b.use(FMat::Iron, FTint::Black);
    for (float x : { -.20f, .20f }) b.bar(P3{ C(x), C(-1.35f), C(.98f) }, P3{ C(x), C(1.0f), C(.98f) }, .015f, 8);
    const int n = b.lod == 2 ? 5 : 9;
    for (int i = 0; i < n; ++i) {
        const float y = -1.25f + 2.15f * i / (n - 1);
        b.bar(P3{ C(-.20f), C(y), C(.98f) }, P3{ C(.20f), C(y), C(.98f) }, .010f, 6);
    }
}

// ------------------------------------------------------------------ shops ---
static void shopFront(B& b) {             // half = the opening, reaching the ground
    b.nom = Vec3(1.15f, 1.45f, 1);
    const float r = .14f, bulk = .52f, tr = .55f;
    reveal(b, true, kTrim2, FTint::Trim, r);
    b.use(FMat::WoodPaint, FTint::Door); b.grain = gy;
    for (int s = -1; s <= 1; s += 2) {
        const A x0 = s < 0 ? L() : R(-.12f), x1 = s < 0 ? L(.12f) : R();
        b.box(x0, x1, L(), R(), C(-r - .05f), C(.01f), .010f, PZ | PX | NX);
        if (b.lod < 2) b.panel(x0 + .025f, x1 - .025f, L(.70f), R(-.20f), C(.0105f), .010f, .010f, .02f);
        b.box(x0 - .012f, x1 + .012f, L(), L(.16f), C(-.02f), C(.035f), .008f, PZ | PX | NX | PY);
    }
    b.grain = gx;
    b.box(L(.12f), R(-.12f), R(-.13f), R(), C(-r - .05f), C(.0f), .008f, PZ | NY);
    b.box(L(.12f), R(-.12f), L(), L(.14f), C(-r - .05f), C(-r + .09f), .010f, PZ | PY);
    b.box(L(.12f), R(-.12f), L(.14f), L(bulk), C(-r - .05f), C(-r + .05f), .004f, PZ);
    b.box(L(.12f), R(-.12f), L(bulk), L(bulk + .07f), C(-r - .05f), C(-r + .10f), .012f, PZ | PY | NY);
    for (int i = 0; i < 3 && b.lod < 2; ++i) {
        const float a0 = -1 + 2.0f * i / 3, a1 = -1 + 2.0f * (i + 1) / 3;
        b.panel(F(a0, i == 0 ? .16f : .05f), F(a1, i == 2 ? -.16f : -.05f), L(.18f), L(bulk - .05f), C(-r + .051f), .014f, .014f, .03f);
    }
    b.box(L(.12f), R(-.12f), R(-tr), R(-tr + .06f), C(-r - .05f), C(-r + .06f), .008f, PZ | PY | NY);
    b.grain = gy;
    b.box(C(-.025f), C(.025f), L(bulk + .07f), R(-tr), C(-r - .04f), C(-r + .04f), .006f, PZ | PX | NX);
    for (int i = 0; i < 5 && b.lod < 2; ++i) {
        const float a = -1 + 2.0f * (i + 1) / 6;
        b.box(F(a, -.013f), F(a, .013f), R(-tr + .06f), R(-.13f), C(-r - .03f), C(-r + .02f), .004f, PZ | PX | NX);
    }
    b.glass(L(.12f), C(-.025f), L(bulk + .07f), R(-tr), C(-r - .01f), FF_Shop, .1f);
    b.glass(C(.025f), R(-.12f), L(bulk + .07f), R(-tr), C(-r - .01f), FF_Shop, -.2f);
    b.glass(L(.12f), R(-.12f), R(-tr + .06f), R(-.13f), C(-r - .02f), FF_Shop, .4f);
}
static void signBoard(B& b) {             // half
    b.nom = Vec3(1.2f, .20f, 1); b.use(FMat::WoodPaint, FTint::Door); b.grain = gx;
    b.box(L(), R(), L(), R(), C(0), C(.05f), .008f, NOBACK);
    b.box(L(-.02f), R(.02f), R(-.03f), R(.015f), C(0), C(.085f), .008f, NOBACK);
    b.box(L(-.02f), R(.02f), L(-.015f), L(.02f), C(0), C(.075f), .008f, NOBACK);
    b.use(FMat::Sign, FTint::White);
    const Vec3 t(-1, 0, 0);
    // Seen from outside, +X is on the left: the text starts there.
    const float u[4][2] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 0, 0 } };
    const P3 p[4] = { { R(-.015f), L(.03f), C(.052f) }, { L(.015f), L(.03f), C(.052f) }, { L(.015f), R(-.03f), C(.052f) }, { R(-.015f), R(-.03f), C(.052f) } };
    uint32_t q[4];
    for (int i = 0; i < 4; ++i) q[i] = b.vertT(p[i], gz, t, 1, u[i]);
    b.quad(q[0], q[1], q[2], q[3]);
}
static void awning(B& b) {                // half x; origin: wall, top
    b.nom = Vec3(1.1f, 1, 1);
    const float d = .80f, drop = .42f, val = .17f;
    b.grain = gx; b.use(FMat::Canvas, FTint::Accent);
    const int n = b.lod == 2 ? 8 : 16;
    const Vec3 nT = normalize(Vec3(0, d, drop));
    for (int i = 0; i < n; ++i) {
        const float a0 = -1 + 2.0f * i / n, a1 = -1 + 2.0f * (i + 1) / n;
        b.extra = (i & 1) ? 1.0f : -1.0f;                                // stripes
        const float sag = b.lod == 0 ? .018f : 0;
        const int m = b.lod == 0 ? 4 : 1;
        for (int k = 0; k < m; ++k) {
            const float t0 = (float)k / m, t1 = (float)(k + 1) / m;
            auto Q = [&](float a, float t) { const float s = -sag * 4 * t * (1 - t); return P3{ F(a), C(-drop * t + s), C(.02f + d * t) }; };
            const Vec3 n0 = normalize(nT + Vec3(0, 0, -.12f * (1 - 2 * t0))), n1 = normalize(nT + Vec3(0, 0, -.12f * (1 - 2 * t1)));
            for (int sd = 0; sd < 2; ++sd) {
                const float f = sd ? -1.0f : 1.0f;
                b.ao = sd ? .55f : 1.0f;
                const uint32_t q0 = b.vert(Q(a0, t0), n0 * f), q1 = b.vert(Q(a1, t0), n0 * f), q2 = b.vert(Q(a1, t1), n1 * f), q3 = b.vert(Q(a0, t1), n1 * f);
                b.quad(q0, q1, q2, q3);
            }
            b.ao = 1;
        }
        const int e = b.lod == 0 ? 5 : 2;
        for (int k = 0; k < e; ++k) {
            const float u0 = (float)k / e, u1 = (float)(k + 1) / e, x0 = a0 + (a1 - a0) * u0, x1 = a0 + (a1 - a0) * u1;
            auto sc = [&](float u) { return val * (.72f + .28f * std::sin(PI * u)); };
            for (int s = 0; s < 2; ++s) {
                const float z = .02f + d + (s ? -.001f : .001f);
                b.face(P3{ F(x0), C(-drop), C(z) }, P3{ F(x1), C(-drop), C(z) }, P3{ F(x1), C(-drop - sc(u1)), C(z) }, P3{ F(x0), C(-drop - sc(u0)), C(z) }, s ? -gz : gz);
            }
        }
    }
    b.extra = -1;
    for (int s = -1; s <= 1; s += 2) {
        const A x = s < 0 ? L() : R();
        for (int k = 0; k < 2; ++k)
            b.face(P3{ x, C(0), C(.02f) }, P3{ x, C(-drop), C(.02f + d) }, P3{ x, C(-drop - val * .7f), C(.02f + d) }, P3{ x, C(-drop - val * .7f), C(.02f) }, Vec3(k ? 1.0f : -1.0f, 0, 0));
    }
    b.extra = 0;
    b.use(FMat::Iron, FTint::Black);
    for (int s = -1; s <= 1; s += 2) {
        const A x = s < 0 ? L(.04f) : R(-.04f);
        b.bar(P3{ x, C(-drop - .03f), C(d - .02f) }, P3{ x, C(-drop - .10f), C(0) }, .012f, 6);
    }
    b.bar(P3{ L(.02f), C(-drop - .02f), C(d - .01f) }, P3{ R(-.02f), C(-drop - .02f), C(d - .01f) }, .013f, 6);
}

// ------------------------------------------------------------------- roof ---
static void chimney(B& b) {
    b.nom = Vec3(.35f, .7f, .35f); b.use(FMat::Side, FTint::Side);
    b.box(L(), R(), L(-.4f), R(-.16f), L(), R(), .006f, ALL & ~NY);
    b.box(L(-.04f), R(.04f), R(-.16f), R(-.09f), L(-.04f), R(.04f), .004f);
    b.box(L(-.075f), R(.075f), R(-.09f), R(-.02f), L(-.075f), R(.075f), .004f);
    b.use(FMat::Cement, FTint::Grey);
    b.box(L(-.05f), R(.05f), R(-.02f), R(.04f), L(-.05f), R(.05f), .02f);
    b.use(FMat::Brownstone, FTint::Accent);
    for (int s = -1; s <= 1; s += 2)
        b.lathe(C(s * .16f), C(0), { { R(.04f), .13f }, { R(.10f), .12f }, { R(.12f), .10f }, { R(.42f), .088f }, { R(.44f), .105f }, { R(.50f), .105f }, { R(.50f), .078f }, { R(.40f), .074f } }, 14);
}
static void roofVent(B& b) {
    b.use(FMat::Metal, FTint::Galvanised);
    b.lathe(C(0), C(0), { { C(0), .13f }, { C(.04f), .10f }, { C(.06f), .075f }, { C(.75f), .075f }, { C(.75f), .16f }, { C(.80f), .16f }, { C(.94f), .02f }, { C(.95f), .0f } }, 14);
}
static void bulkhead(B& b) {              // half = 1.2 x 1.15 x 1.5; a stair house
    b.nom = Vec3(1.2f, 1.15f, 1.5f); b.use(FMat::Side, FTint::Side);
    b.box(L(), R(), L(), R(), L(), R(), .004f, ALL & ~(NY | PY));
    b.use(FMat::Roof, FTint::Tar);
    b.box(L(-.10f), R(.10f), R(), R(.07f), L(-.10f), R(.10f), .010f);
    b.use(FMat::Metal, FTint::Door);
    b.box(C(-.42f), C(.42f), L(.10f), L(2.0f), R(), R(.03f), .006f, NOBACK);
    b.use(FMat::Metal, FTint::Galvanised);
    b.box(C(-.48f), C(.48f), L(2.0f), L(2.06f), R(), R(.07f), .006f, NOBACK);
    knob(b, C(.34f), L(1.05f), 1.53f);
}
static void waterTank(B& b) {
    b.nom = Vec3(1.4f, 1.6f, 1.4f); b.use(FMat::WoodVarnish, FTint::Trim); b.grain = gy;
    const float r = 1.38f;
    const int seg = b.lod == 2 ? 14 : 36;
    for (int i = 0; i < seg; ++i) {
        const float a0 = TWO_PI * (i + .02f) / seg, a1 = TWO_PI * (i + .98f) / seg, am = .5f * (a0 + a1);
        b.extra = rnd(i, 2) * 2 - 1; b.ao = .8f + .2f * rnd(i, 3);
        b.face(P3{ C(std::cos(a0) * r), L(), C(std::sin(a0) * r) }, P3{ C(std::cos(a1) * r), L(), C(std::sin(a1) * r) },
               P3{ C(std::cos(a1) * r * .985f), R(), C(std::sin(a1) * r * .985f) }, P3{ C(std::cos(a0) * r * .985f), R(), C(std::sin(a0) * r * .985f) },
               Vec3(std::cos(am), 0, std::sin(am)), .8f, .8f, 1, 1);
    }
    b.extra = 0; b.ao = 1;
    b.use(FMat::Dark, FTint::Tar);        // what shows between the staves
    b.lathe(C(0), C(0), { { L(), r * .985f }, { R(), r * .97f } }, 24);
    b.use(FMat::Iron, FTint::Black);
    for (float a : { -.85f, -.5f, -.1f, .35f, .8f })
        b.lathe(C(0), C(0), { { F(a, -.014f), r * .98f }, { F(a, -.014f), r + .012f }, { F(a, .014f), r + .012f }, { F(a, .014f), r * .98f } }, 36);
    b.use(FMat::Roof, FTint::Tar);
    b.lathe(C(0), C(0), { { R(-.04f), r * .95f }, { R(-.04f), r + .10f }, { R(0), r + .11f }, { R(.62f), .10f }, { R(.70f), .0f } }, 24);
    b.lathe(C(0), C(0), { { L(-.10f), .01f }, { L(-.10f), r }, { L(0), r } }, 24);
    b.use(FMat::Iron, FTint::Black); b.grain = Vec3(0, 0, 0);
    for (int k = 0; k < 4; ++k) {
        const float a = TWO_PI * (k + .5f) / 4, a2 = TWO_PI * (k + 1.5f) / 4, x = std::cos(a) * 1.05f, z = std::sin(a) * 1.05f;
        b.box(C(x - .06f), C(x + .06f), L(-1.2f), L(-.10f), C(z - .06f), C(z + .06f), .006f);
        b.bar(P3{ C(x), L(-1.1f), C(z) }, P3{ C(std::cos(a2) * 1.05f), L(-.15f), C(std::sin(a2) * 1.05f) }, .02f, 6);
    }
    b.box(C(-1.2f), C(1.2f), L(-.18f), L(-.10f), C(-.10f), C(.10f), .006f);
    b.box(C(-.10f), C(.10f), L(-.18f), L(-.10f), C(-1.2f), C(1.2f), .006f);
}
static void skylight(B& b) {
    b.nom = Vec3(.7f, 1, .5f); b.use(FMat::Metal, FTint::Galvanised);
    b.box(L(), R(), C(-.05f), C(.25f), L(), R(), .006f, ALL & ~NY);
    const float h = .35f;
    for (int s = -1; s <= 1; s += 2) {
        const float f = (float)s;
        b.use(FMat::Glass, FTint::White, FF_Through);
        b.poly(P3{ L(), C(.25f), F(f) }, P3{ R(), C(.25f), F(f) }, P3{ R(), C(.25f + h), C(0) }, P3{ L(), C(.25f + h), C(0) }, Vec3(0, .8f, f));
        b.use(FMat::Metal, FTint::Galvanised);
        const A e = s < 0 ? L() : R();
        b.poly(P3{ e, C(.25f), L() }, P3{ e, C(.25f), R() }, P3{ e, C(.25f + h), C(0) }, P3{ e, C(.25f + h), C(0) }, Vec3(f, 0, 0));
        if (b.lod < 2) for (int i = 0; i < 5; ++i) { const float a = -1 + 2.0f * i / 4; b.bar(P3{ F(a), C(.25f), F(f) }, P3{ F(a), C(.26f + h), C(0) }, .018f, 4); }
    }
    b.bar(P3{ L(), C(.26f + h), C(0) }, P3{ R(), C(.26f + h), C(0) }, .03f, 6);
}
static void antenna(B& b) {
    b.use(FMat::Metal, FTint::Galvanised);
    b.bar(P3{ C(0), C(0), C(0) }, P3{ C(0), C(2.4f), C(0) }, .016f, 6);
    b.bar(P3{ C(-.7f), C(2.2f), C(0) }, P3{ C(.7f), C(2.2f), C(0) }, .010f, 5);
    for (int i = 0; i < 7; ++i) { const float x = -.6f + .2f * i, w = .42f - .035f * i; b.bar(P3{ C(x), C(2.2f), C(-w) }, P3{ C(x), C(2.2f), C(w) }, .006f, 4); }
}

// --------------------------------------------------------------- fittings ---
static void lamp(B& b) {                  // a lantern on a bracket
    b.use(FMat::Iron, FTint::Black); b.grain = gy;
    b.box(C(-.05f), C(.05f), C(-.12f), C(.12f), C(0), C(.018f), .004f, NOBACK);
    b.bar(P3{ C(0), C(.02f), C(.01f) }, P3{ C(0), C(.10f), C(.14f) }, .009f, 8);
    b.bar(P3{ C(0), C(.10f), C(.14f) }, P3{ C(0), C(.06f), C(.16f) }, .009f, 8);
    b.lathe(C(0), C(.16f), { { C(-.012f), .060f }, { C(-.012f), .085f }, { C(0), .085f }, { C(.03f), .050f }, { C(.05f), .002f } }, 6);
    b.lathe(C(0), C(.16f), { { C(-.21f), .0f }, { C(-.21f), .052f }, { C(-.195f), .058f }, { C(-.19f), .050f } }, 6);
    if (b.lod < 2) for (int i = 0; i < 6; ++i) { const float a = TWO_PI * i / 6; b.bar(P3{ C(std::cos(a) * .054f), C(-.20f), C(.16f + std::sin(a) * .054f) }, P3{ C(std::cos(a) * .078f), C(-.01f), C(.16f + std::sin(a) * .078f) }, .005f, 4); }
    b.use(FMat::Lamp, FTint::White, FF_NoWeather);
    b.lathe(C(0), C(.16f), { { C(-.185f), .046f }, { C(-.015f), .070f } }, 6);
}
static void meterBox(B& b) {
    b.use(FMat::Metal, FTint::Galvanised); b.grain = gx;
    for (int i = 0; i < 3; ++i) {
        const float x = -.28f + .28f * i;
        b.use(FMat::Metal, FTint::Galvanised);
        b.box(C(x - .11f), C(x + .11f), C(0), C(.34f), C(0), C(.11f), .008f, NOBACK);
        if (b.lod < 2) { b.use(FMat::Metal, FTint::Tar); b.box(C(x - .065f), C(x + .065f), C(.16f), C(.28f), C(.11f), C(.135f), .02f, NOBACK); b.use(FMat::Metal, FTint::Galvanised); }
        b.bar(P3{ C(x), C(.34f), C(.05f) }, P3{ C(x), C(.75f), C(.05f) }, .018f, 6);
    }
    b.bar(P3{ C(-.30f), C(.75f), C(.05f) }, P3{ C(.30f), C(.75f), C(.05f) }, .026f, 8);
    b.bar(P3{ C(0), C(.75f), C(.05f) }, P3{ C(0), C(3.2f), C(.05f) }, .024f, 8);
}
static void wallVent(B& b) {
    b.use(FMat::Metal, FTint::Galvanised); b.grain = gx;
    b.box(C(-.16f), C(.16f), C(-.12f), C(.12f), C(0), C(.03f), .006f, NOBACK);
    if (b.lod < 2) for (int i = 0; i < 6; ++i) { const float y = -.085f + .034f * i; b.poly(P3{ C(-.13f), C(y), C(.034f) }, P3{ C(.13f), C(y), C(.034f) }, P3{ C(.13f), C(y + .024f), C(.052f) }, P3{ C(-.13f), C(y + .024f), C(.052f) }, Vec3(0, -.6f, .8f)); }
}

// ---------------------------------------------------- institution, church ---
static void column(B& b) {                // half y; fluted, entasis
    b.nom = Vec3(.28f, 3.1f, .28f); b.use(FMat::Limestone, FTint::Trim);
    b.box(L(-.06f), R(.06f), L(), L(.16f), L(-.06f), R(.06f), .012f);
    b.lathe(C(0), C(0), { { L(.16f), .34f }, { L(.20f), .36f }, { L(.25f), .35f }, { L(.28f), .31f }, { L(.32f), .30f }, { L(.36f), .315f }, { L(.40f), .30f } }, 28);
    const int seg = b.lod == 0 ? 120 : b.lod == 1 ? 24 : 12;
    const uint32_t base = (uint32_t)b.m.verts.size();
    const float ya[5] = { -1, -.5f, 0, .5f, 1 }, yo[5] = { .40f, .2f, 0, -.2f, -.46f }, rr[5] = { .285f, .287f, .282f, .268f, .248f };
    for (int j = 0; j < 5; ++j) for (int i = 0; i <= seg; ++i) {
        const float a = TWO_PI * i / seg;
        const float f = b.lod == 0 ? -.016f * std::fabs(std::sin(a * 10)) : 0;
        const float r = rr[j] + f;
        Vec3 n(std::cos(a), 0, std::sin(a));
        const Vec3 t(-std::sin(a), 0, std::cos(a));
        if (b.lod == 0) { const float df = -.16f * std::cos(a * 10) * (std::sin(a * 10) < 0 ? -1.0f : 1.0f); n = normalize(n - t * (df / r)); }
        const float uv[2] = { a * .28f, -(ya[j] * 3.1f + yo[j]) };
        b.ao = b.lod == 0 ? 1.0f + f * 14 : .9f;
        b.vertT(P3{ C(std::cos(a) * r), F(ya[j], yo[j]), C(std::sin(a) * r) }, n, t, 1, uv);
    }
    b.ao = 1;
    for (int j = 0; j < 4; ++j) for (int i = 0; i < seg; ++i) { const uint32_t q = base + (uint32_t)(j * (seg + 1) + i); b.quad(q, q + 1, q + seg + 2, q + seg + 1); }
    b.lathe(C(0), C(0), { { R(-.46f), .248f }, { R(-.44f), .270f }, { R(-.41f), .270f }, { R(-.39f), .250f }, { R(-.26f), .255f }, { R(-.22f), .29f }, { R(-.14f), .34f }, { R(-.11f), .35f } }, 28);
    b.box(L(-.07f), R(.07f), R(-.11f), R(), L(-.07f), R(.07f), .012f);
}
static void entablature(B& b) {           // half: a beam the columns carry
    b.nom = Vec3(5.1f, .28f, 1.15f); b.use(FMat::Limestone, FTint::Trim); b.grain = gx;
    b.box(L(), R(), L(), R(), L(), R(), .010f, ALL);
    b.box(L(-.03f), R(.03f), F(-.15f, -.02f), F(-.15f, .03f), L(), R(.03f), .008f, ALL);
    b.wx0 = 0;
    b.profX({ { 0, .30f }, { .30f, .27f }, { .33f, .255f }, { .335f, .22f }, { .31f, .20f }, { .28f, .19f }, { .275f, .13f }, { .20f, .115f },
              { .15f, .09f }, { .10f, .05f }, { .04f, .03f }, { 0, 0 } }, L(), R(), R(), R(), 1, 1);
    b.wx0 = -1;
    if (b.lod < 2) for (int i = 0; i < 41; ++i) { const float a = -1 + 2 * (i + .5f) / 41; b.box(F(a, -.07f), F(a, .07f), R(.03f), R(.11f), R(0), R(.12f), .008f, NOBACK); }
    b.box(L(), R(), R(), R(.27f), L(), R(0), 0, PY | PX | NX);
}
static void steps(B& b) {
    b.nom = Vec3(2.4f, .28f, .9f); b.use(FMat::Granite, FTint::Steps); b.grain = gx;
    for (int i = 0; i < 3; ++i) b.box(L(.16f * i), R(-.16f * i), L(), F(-1 + 2.0f * (i + 1) / 3), L(), R(-.30f * i), .012f, ALL & ~(NY | NZ));
}
static void buttress(B& b) {
    b.nom = Vec3(.35f, 4, 1); b.use(FMat::Wall, FTint::Wall);
    b.box(L(), R(), L(), F(.1f), C(0), C(.34f), .004f, PX | NX | PZ);
    b.box(L(.06f), R(-.06f), F(.1f), R(-.6f), C(0), C(.20f), .004f, PX | NX | PZ);
    b.use(kTrim2, FTint::Trim);
    b.poly(P3{ L(-.02f), F(.1f), C(.36f) }, P3{ R(.02f), F(.1f), C(.36f) }, P3{ R(.02f), F(.1f, .30f), C(.16f) }, P3{ L(-.02f), F(.1f, .30f), C(.16f) }, Vec3(0, .6f, .8f));
    b.poly(P3{ L(.04f), R(-.6f), C(.22f) }, P3{ R(-.04f), R(-.6f), C(.22f) }, P3{ R(-.04f), R(-.15f), C(.0f) }, P3{ L(.04f), R(-.15f), C(0) }, Vec3(0, .6f, .8f));
    for (int s = -1; s <= 1; s += 2) {
        const A x = s < 0 ? L(.04f) : R(-.04f), x2 = s < 0 ? L(-.02f) : R(.02f);
        b.poly(P3{ x, R(-.6f), C(0) }, P3{ x, R(-.6f), C(.22f) }, P3{ x, R(-.15f), C(0) }, P3{ x, R(-.15f), C(0) }, Vec3((float)s, 0, 0));
        b.poly(P3{ x2, F(.1f), C(0) }, P3{ x2, F(.1f), C(.36f) }, P3{ x2, F(.1f, .30f), C(.16f) }, P3{ x2, F(.1f, .30f), C(0) }, Vec3((float)s, 0, 0));
    }
}
static void roseWindow(B& b) {            // half x = half y = radius; a round hole in a square one
    b.nom = Vec3(1.15f, 1.15f, 1);
    const int n = b.lod == 2 ? 16 : 40;
    auto pt = [&](float t, float k, float o, float z) { const float a = TWO_PI * t; return P3{ A{ std::cos(a) * k, std::cos(a) * o }, A{ std::sin(a) * k, std::sin(a) * o }, C(z) }; };
    auto sq1 = [&](float t) { const float a = TWO_PI * t, c = std::cos(a), s = std::sin(a), k = 1 / std::max(std::fabs(c), std::fabs(s)); return P3{ A{ c * k, 0 }, A{ s * k, 0 }, C(0) }; };
    for (int i = 0; i < n; ++i) {
        const float t0 = (float)i / n, t1 = (float)(i + 1) / n, tm = .5f * (t0 + t1);
        const Vec3 nr(std::cos(TWO_PI * tm), std::sin(TWO_PI * tm), 0);
        b.use(FMat::Wall, FTint::Wall);
        b.face(pt(t0, .94f, 0, 0), pt(t1, .94f, 0, 0), sq1(t1), sq1(t0), gz);
        b.use(kTrim2, FTint::Trim);
        b.poly(pt(t0, .94f, 0, 0), pt(t1, .94f, 0, 0), pt(t1, .94f, 0, -kReveal2), pt(t0, .94f, 0, -kReveal2), -nr);
        b.face(pt(t0, .92f, 0, .03f), pt(t1, .92f, 0, .03f), pt(t1, .92f, .20f, .03f), pt(t0, .92f, .20f, .03f), gz);
        b.poly(pt(t0, .92f, .20f, .03f), pt(t1, .92f, .20f, .03f), pt(t1, .92f, .20f, 0), pt(t0, .92f, .20f, 0), nr);
        b.poly(pt(t0, .92f, 0, .03f), pt(t1, .92f, 0, .03f), pt(t1, .92f, 0, 0), pt(t0, .92f, 0, 0), -nr);
    }
    if (b.lod < 2) {
        for (int k = 0; k < 8; ++k) {
            const float a = TWO_PI * k / 8, am = a + TWO_PI / 16;
            b.bar(P3{ A{ std::cos(a) * .26f, 0 }, A{ std::sin(a) * .26f, 0 }, C(-.12f) }, P3{ A{ std::cos(a) * .94f, 0 }, A{ std::sin(a) * .94f, 0 }, C(-.12f) }, .035f, 8);
            for (int j = 0; j < 10; ++j) {
                const float q0 = TWO_PI * j / 10, q1 = TWO_PI * (j + 1) / 10;
                auto c = [&](float q) { return P3{ A{ std::cos(am) * .66f + .19f * std::cos(q), 0 }, A{ std::sin(am) * .66f + .19f * std::sin(q), 0 }, C(-.12f) }; };
                b.bar(c(q0), c(q1), .025f, 6);
            }
        }
        for (int j = 0; j < 20; ++j) { const float q0 = TWO_PI * j / 20, q1 = TWO_PI * (j + 1) / 20; b.bar(P3{ A{ std::cos(q0) * .26f, 0 }, A{ std::sin(q0) * .26f, 0 }, C(-.12f) }, P3{ A{ std::cos(q1) * .26f, 0 }, A{ std::sin(q1) * .26f, 0 }, C(-.12f) }, .035f, 8); }
    }
    b.glass(L(), R(), L(), R(), C(-kReveal2), FF_Through, 0);
}
static void finial(B& b) {
    b.use(FMat::Limestone, FTint::Trim);
    b.lathe(C(0), C(0), { { C(0), .34f }, { C(.12f), .34f }, { C(.14f), .24f }, { C(.34f), .18f }, { C(.40f), .26f }, { C(.46f), .22f }, { C(.60f), .12f }, { C(1.0f), .02f }, { C(1.05f), .0f } }, 16);
}
static void gableRoof(B& b) {             // half x, y = half the rise, z; ridge along z
    b.nom = Vec3(7, 1.2f, 6);
    for (int s = -1; s <= 1; s += 2) {
        const A e = s < 0 ? L(-.25f) : R(.25f), zf = s < 0 ? L(.3f) : R(-.3f);
        b.use(FMat::Roof, FTint::Tar); b.grain = gz;
        b.poly(P3{ e, L(-.1f), L() }, P3{ e, L(-.1f), R() }, P3{ C(0), R(), R() }, P3{ C(0), R(), L() }, Vec3((float)s * .5f, 1, 0));
        b.use(FMat::Wall, FTint::Wall); b.grain = Vec3(0, 0, 0);
        b.poly(P3{ L(), L(), zf }, P3{ R(), L(), zf }, P3{ C(0), R(-.05f), zf }, P3{ C(0), R(-.05f), zf }, Vec3(0, 0, (float)s));
    }
    b.use(FMat::Limestone, FTint::Trim);
    for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) {
        const A z0 = s < 0 ? L(-.02f) : R(-.34f), z1 = s < 0 ? L(.34f) : R(.02f), zf = s < 0 ? z0 : z1, x = e < 0 ? L(-.28f) : R(.28f);
        b.poly(P3{ x, L(-.02f), z0 }, P3{ x, L(-.02f), z1 }, P3{ C(0), R(.16f), z1 }, P3{ C(0), R(.16f), z0 }, Vec3((float)e * .4f, 1, 0));
        b.poly(P3{ x, L(-.02f), zf }, P3{ x, L(-.20f), zf }, P3{ C(0), R(-.02f), zf }, P3{ C(0), R(.16f), zf }, Vec3(0, 0, (float)s));
    }
}

static void buildPart(FModule mod, B& b) {
    switch (mod) {
    case FModule::Stoop:            stoop(b); break;
    case FModule::StoopRail:        stoopRail(b); break;
    case FModule::AreaHatch:        areaHatch(b); break;
    case FModule::CorniceCrown:     corniceCrown(b); break;
    case FModule::CorniceBracket:   corniceBracket(b); break;
    case FModule::CorniceDentil:
        b.use(FMat::WoodPaint, FTint::Cornice);
        b.box(C(-.042f), C(.042f), C(-.10f), C(0), C(0), C(.085f), .006f, NOBACK);
        break;
    case FModule::FriezePanel:      friezePanel(b); break;
    case FModule::BrickCorbel:      brickCorbel(b); break;
    case FModule::Coping:           coping(b); break;
    case FModule::Belt:             belt(b); break;
    case FModule::Quoin:            quoin(b); break;
    case FModule::WaterTable:       waterTable(b); break;
    case FModule::Pilaster:         pilaster(b); break;
    case FModule::Pipe:             pipe(b); break;
    case FModule::PipeHead:         pipeHead(b); break;
    case FModule::PipeShoe:         pipeShoe(b); break;
    case FModule::PipeClamp:        pipeClamp(b); break;
    case FModule::EscapePlatform:   escapePlatform(b); break;
    case FModule::EscapeStair:      escapeStair(b); break;
    case FModule::EscapeLadder:     escapeLadder(b); break;
    case FModule::ShopFront:        shopFront(b); break;
    case FModule::SignBoard:        signBoard(b); break;
    case FModule::Awning:           awning(b); break;
    case FModule::Chimney:          chimney(b); break;
    case FModule::ChimneyPot:
    case FModule::RoofVent:         roofVent(b); break;
    case FModule::Bulkhead:         bulkhead(b); break;
    case FModule::WaterTank:        waterTank(b); break;
    case FModule::Skylight:         skylight(b); break;
    case FModule::Antenna:          antenna(b); break;
    case FModule::Lamp:             lamp(b); break;
    case FModule::MeterBox:         meterBox(b); break;
    case FModule::WallVent:         wallVent(b); break;
    case FModule::Column:           column(b); break;
    case FModule::Entablature:      entablature(b); break;
    case FModule::Steps:            steps(b); break;
    case FModule::Buttress:         buttress(b); break;
    case FModule::RoseWindow:       roseWindow(b); break;
    case FModule::Finial:           finial(b); break;
    case FModule::GableRoof:        gableRoof(b); break;
    default:                        break;
    }
}

} // namespace facademesh

void buildFacadeModule(FModule mod, int lod, FacadeMesh& out) {
    out.verts.clear();
    out.idx.clear();
    facademesh::B b(out, lod);
    if (!facademesh::buildOpeningModule(mod, b)) facademesh::buildPart(mod, b);
}

} // namespace pm
