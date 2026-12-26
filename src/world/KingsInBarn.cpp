// KingsInBarn.cpp - the Ropewalk car barn, where the last trolleys of Kings came home in
// 1956. Volunteers keep it on Saturdays: one car shines and can be walked through, one is
// down to its ribs, a third went to a diner and came back with the stools still in it.
#include "KingsInYards.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
const Vec3 kTrolleyGreen(.055f, .19f, .13f), kTrolleyCream(.62f, .54f, .36f);
enum class Car { Shining, Ribs, Diner };
const float kFloorY = .52f;    // of a car, over the barn's

void truck(NyPart& q, const Face& f, float x) {    // four wheels under a car, seen past the skirt
    Mesh& m = q.of(K::Metal);
    for (float e : { -.85f, .85f })
        for (float s : { -.72f, .72f }) {
            rod(m, f.at(x + e, .245f, s - .05f), f.at(x + e, .245f, s + .05f), .21f, .21f, kSteel * .7f, 14);
            rod(m, f.at(x + e, .245f, s * .9f), f.at(x + e, .245f, s * 1.13f), .08f, .09f, kIron * 1.6f, 8);
        }
    for (float s : { -.86f, .86f }) {
        crate(m, f, x - 1.25f, x + 1.25f, .20f, .30f, s - .04f, s + .04f, kIron * 1.8f, 0);
        for (int i = 0; i < 3; ++i)
            crate(m, f, x - .3f + .05f * (float)i, x + .3f - .05f * (float)i, .30f + .035f * (float)i, .33f + .035f * (float)i, s - .035f, s + .035f,
                kSteel * .6f, 0);
    }
}
// The car lies along f.r, `half` metres each way, its middle at d = 0. One gets in at the ends.
void trolleyCar(House& w, const Face& f, float half, Car kind) {
    NyPart& q = w.h.forms.at(f.o);
    NyPart& in = w.h.things.at(f.o);
    Mesh &wood = q.of(K::Wood), &metal = q.of(K::Metal);
    const float wide = 1.22f, roof_ = 2.95f, sill = 1.32f, head = 2.35f, end = half - 1.35f;
    truck(q, f, -half * .52f);
    truck(q, f, half * .52f);
    crate(wood, f, -half + .02f, half - .02f, kFloorY - .10f, kFloorY, -wide + .02f, wide - .02f, kind == Car::Ribs ? kPine * .8f : kOak, 0);
    solidOn(w.s, f, -half, half, 0, kFloorY, -wide, wide, Surface::Wood);
    const int n = (int)(2 * end / .86f);
    const float bay = 2 * end / (float)n;
    for (float s : { -1.0f, 1.0f }) {
        const float d0 = std::min(s * wide, s * (wide - .06f)), d1 = std::max(s * wide, s * (wide - .06f));
        for (int i = 0; i <= n; ++i) {
            const float x = -end + bay * (float)i;
            if (kind == Car::Ribs) {
                crate(wood, f, x - .035f, x + .035f, kFloorY, head + .12f, d0, d1, i % 4 == 1 ? kPine : kOldWood * 1.7f, kNoFoot);
                continue;
            }
            crate(wood, f, x - .045f, x + .045f, sill, head, d0 - .004f, d1 + .004f, kind == Car::Diner ? kChrome * .8f : kTrolleyCream, 0);
        }
        if (kind != Car::Ribs) {
            crate(metal, f, -end, end, kFloorY - .16f, sill - .05f, d0, d1, kind == Car::Diner ? kOxblood * 1.5f : kTrolleyGreen, 0);
            crate(wood, f, -end - .02f, end + .02f, sill - .05f, sill, d0 - .02f, d1 + .02f, kTrolleyCream, 0);
            crate(wood, f, -end, end, head, head + .16f, d0, d1, kTrolleyCream * .95f, 0);
            for (float y : { .66f, .92f })
                for (float g : { -1.0f, 1.0f })
                    if (g * s > 0)
                        crate(metal, f, -end + .1f, end - .1f, y, y + .02f, g > 0 ? d1 : d0 - .006f, g > 0 ? d1 + .006f : d0, kGold * 1.3f, 0);
            for (int i = 0; i < n; ++i) {
                const float x = -end + bay * (float)i;
                crate(wood, f, x + .045f, x + bay - .045f, 1.98f, 2.01f, d0 + .01f, d1 - .01f, kTrolleyCream, 0);
            }
        } else {
            for (int i = 0; i < 5; ++i)
                if (i != 2 || s > 0)
                    crate(metal, f, -end + bay * (float)(2 * i), -end + bay * (float)(2 * i + 1), kFloorY - .05f, sill - .12f, d0 + .01f, d1 - .01f,
                        i & 1 ? kRust * 1.5f : kTrolleyGreen * .8f, 0);
            for (float y : { sill, head }) crate(wood, f, -end, end, y, y + .07f, d0 + .008f, d1 - .008f, kOldWood * 1.8f, 0);
        }
        solidOn(w.s, f, -end, end, kFloorY, roof_ - .2f, d0, d1, Surface::Metal);
    }
    // The roof: a low arch with a raised deck of small lights along it, cut away on the one in pieces.
    for (int i = 0; i < 8; ++i) {
        const float a = PI * (float)i / 8.0f, b = PI * (float)(i + 1) / 8.0f;
        auto at = [&](float x, float t, float e) { return f.at(x, head + .15f + (.42f + e) * std::sin(t), -(wide + .06f + e) * std::cos(t)); };
        const Vec3 o = f.n * (-std::cos(.5f * (a + b))) + kUp * std::sin(.5f * (a + b));
        if (kind == Car::Ribs) {
            for (int k = 0; k <= n; k += 2) beam(wood, at(-end + bay * (float)k, a, 0), at(-end + bay * (float)k, b, 0), .03f, kPine * .9f);
            continue;
        }
        facing(metal, o, at(-half - .1f, a, .03f), at(half + .1f, a, .03f), at(half + .1f, b, .03f), at(-half - .1f, b, .03f),
            kind == Car::Diner ? kChrome * .75f : kSlate * 1.6f);
        facing(wood, o * -1.0f, at(-half, a, 0), at(half, a, 0), at(half, b, 0), at(-half, b, 0), kTrolleyCream * .9f);
    }
    if (kind != Car::Ribs) {
        crate(metal, f, -end, end, 2.92f, 3.16f, -.55f, .55f, kSlate * 1.5f, 0);
        for (int i = 0; i < n; ++i)
            for (float s : { -1.0f, 1.0f })
                panel(q.glow, s > 0 ? f : turnedBack(f), -end + bay * (float)i + .12f, -end + bay * (float)(i + 1) - .12f, 2.99f, 3.09f, .556f,
                    i % 3 ? Vec3(.30f, .20f, .08f) : Vec3(.12f, .26f, .20f));
        for (int i = 0; i < 4; ++i) {
            const float x = -end + 2 * end * ((float)i + .5f) / 4.0f;
            ball(in.glow, f.at(x, 2.58f, 0), Vec3(.07f, .08f, .07f), kWarm, 5, 8);
        }
        w.s.out.lamps.push_back({ f.at(-.45f * half, 2.35f, 0), kWarm, 30, 6, 0, 0 });
        w.s.out.lamps.push_back({ f.at(.45f * half, 2.35f, 0), kWarm, 30, 6, 0, 0 });
        beam(metal, f.at(-.6f, 3.18f, 0), f.at(end + .6f, 3.95f, 0), .022f, kIron * 1.4f);
        crate(metal, f, -.85f, -.35f, 3.16f, 3.24f, -.12f, .12f, kIron * 1.4f, 0);
        rod(metal, f.at(end + .58f, 3.95f, -.03f), f.at(end + .58f, 3.95f, .03f), .06f, .06f, kBrass, 9);
    }
    // The ends: a platform each, a dash with a lamp, a brass handle, a number over the glass.
    for (float s : { -1.0f, 1.0f }) {
        const Face e = facingTo(f.at(s * half, 0, 0), f.r * s);
        if (kind == Car::Ribs) {
            for (float x : { -.8f, 0.0f, .8f }) crate(wood, e, x - .04f, x + .04f, kFloorY, head + .1f, -.07f, 0, kPine * .85f, kNoFoot);
            solidOn(w.s, e, -.85f, .85f, kFloorY, head, -.07f, .02f, Surface::Wood);
            continue;
        }
        const Vec3 paint = kind == Car::Diner ? kOxblood * 1.5f : kTrolleyGreen;
        crate(metal, e, -wide + .1f, wide - .1f, .34f, 1.42f, -.05f, 0, paint, 0);
        crate(wood, e, -wide + .1f, wide - .1f, 1.42f, 1.50f, -.07f, .02f, kTrolleyCream, 0);
        for (float x : { -1.08f, -.36f, .36f, 1.08f }) crate(wood, e, x - .04f, x + .04f, 1.50f, 2.42f, -.05f, 0, kTrolleyCream, 0);
        crate(wood, e, -wide + .1f, wide - .1f, 2.42f, 2.66f, -.05f, .01f, kTrolleyCream, 0);
        solidOn(w.s, e, -wide + .1f, wide - .1f, 0, 2.6f, -.06f, .02f, Surface::Metal);
        rod(metal, e.at(0, 1.05f, 0), e.at(0, 1.05f, .10f), .15f, .17f, kBrass, 12);
        rod(q.glow, e.at(0, 1.05f, .102f), e.at(0, 1.05f, .108f), .14f, .14f, kWarm, 12);
        written(q.of(K::Plaster), e, 0, 2.47f, .15f, 1.7f,
            kind == Car::Diner ? "EATS"
            : s > 0            ? "41 ROPEWALK"
                               : "41 FERRY",
            .014f, kind == Car::Diner ? kRed : kNavy);
        written(metal, e, 0, .62f, .16f, .6f, kind == Car::Diner ? "219" : "307", .006f, kGold * 1.4f);
        crate(metal, e, -.9f, .9f, .20f, .30f, .0f, .28f, kIron * 1.6f, 0);
        const Face c = shifted(turnedBack(e), .5f, .22f);
        crate(in.of(K::Ironwork), c, -.14f, .14f, kFloorY, 1.45f, 0, .26f, kIron * 2.0f, kNoFoot);
        rod(in.of(K::Bronze), c.at(0, 1.45f, .13f), c.at(0, 1.50f, .13f), .12f, .12f, kBrass, 10);
        beam(in.of(K::Bronze), c.at(0, 1.53f, .13f), c.at(.18f, 1.53f, .22f), .016f, kBrass);
        solidOn(w.s, c, -.14f, .14f, kFloorY, 1.5f, 0, .26f, Surface::Metal);
    }
    if (kind == Car::Shining)
        for (int i = 0; i < 7; ++i)
            for (float s : { -1.0f, 1.0f }) {
                const float x = -end + .75f + (2 * end - 1.5f) * (float)i / 6.0f;
                for (int k = 0; k < 7; ++k) {
                    crate(in.of(K::Wood), f, x - .24f, x + .22f, kFloorY + .42f, kFloorY + .455f, s * .82f - .30f + .088f * (float)k,
                        s * .82f - .30f + .088f * (float)k + .07f, kPine * 1.2f, 0);
                    crate(in.of(K::Wood), f, x - .30f, x - .26f, kFloorY + .5f, kFloorY + .92f, s * .82f - .30f + .088f * (float)k,
                        s * .82f - .30f + .088f * (float)k + .07f, kPine * 1.2f, 0);
                }
                for (float e : { -.22f, .16f })
                    crate(in.of(K::Ironwork), f, x + e, x + e + .04f, kFloorY, kFloorY + .42f, s * .82f - .28f, s * .82f + .28f, kIron * 1.6f, kNoFoot);
                solidOn(w.s, f, x - .3f, x + .22f, kFloorY, kFloorY + .46f, s * .82f - .33f, s * .82f + .33f, Surface::Wood);
                beam(in.of(K::Bronze), f.at(x - .28f, kFloorY + .92f, s * .52f), f.at(x - .28f, 2.7f, s * .52f), .014f, kBrass);
            }
    if (kind == Car::Shining) {
        for (float s : { -1.0f, 1.0f }) {
            beam(in.of(K::Bronze), f.at(-end, 2.28f, s * .5f), f.at(end, 2.28f, s * .5f), .014f, kBrass);
            for (int i = 0; i < 14; ++i) {
                const float x = -end + .4f + (2 * end - .8f) * (float)i / 13.0f;
                beam(in.of(K::Hide), f.at(x, 2.28f, s * .5f), f.at(x, 2.06f, s * .5f), .008f, kLeather * 2.0f);
                crate(in.of(K::Plaster), f, x - .05f, x + .05f, 2.03f, 2.06f, s * .5f - .012f, s * .5f + .012f, kFoam, 0);
            }
            for (int i = 0; i < 9; ++i) {
                const Face k = s > 0 ? turnedBack(shifted(f, 0, wide - .06f)) : shifted(f, 0, -wide + .06f);
                const float x = -end + .5f + (2 * end - 1.0f) * (float)i / 8.0f;
                panel(in.of(K::Plaster), k, x - .34f, x + .34f, 2.37f, 2.62f, .02f, kCloths[(i + (s > 0)) % 6] * 1.2f);
                static const char* const ad[5] = { "SOAP", "HATS", "GUM", "TRUSSES", "SOUP" };
                written(in.of(K::Paper), k, x, 2.44f, .12f, .6f, ad[(i * 2 + (s > 0)) % 5], .026f, kPaper);
            }
        }
    }
    if (kind == Car::Diner) {
        crate(in.of(K::Chrome), f, -end + .6f, end - 1.3f, kFloorY, kFloorY + 1.0f, -1.14f, -.40f, kChrome * .7f, kNoFoot);
        crate(in.of(K::Stone), f, -end + .55f, end - 1.25f, kFloorY + 1.0f, kFloorY + 1.04f, -1.14f, -.32f, kRed, 0);
        solidOn(w.s, f, -end + .6f, end - 1.3f, kFloorY, kFloorY + 1.04f, -1.16f, -.36f, Surface::Metal);
        for (int i = 0; i < 6; ++i) {
            const float x = -end + 1.1f + 1.05f * (float)i;
            const Vec3 o = f.at(x, kFloorY, .12f);
            lathe(in.of(K::Chrome), o, { { .15f, 0 }, { .04f, .05f }, { .035f, .62f }, { .16f, .65f }, { 0, .65f } }, kChrome, 9);
            lathe(in.of(K::Hide), o + kUp * .65f, { { .17f, 0 }, { .18f, .05f }, { .12f, .10f }, { 0, .10f } }, kOxblood * 1.6f, 11);
            lathe(in.of(K::Stone), f.at(x, kFloorY + 1.04f, -.60f),
                { { .07f, 0 }, { .09f, .015f }, { .03f, .02f }, { .045f, .09f }, { .04f, .09f }, { 0, .03f } }, kFoam, 8);
        }
    }
}
void rails(House& w, float u, float v0, float v1) {
    Mesh& m = w.h.form(u, .5f * (v0 + v1)).of(K::Metal);
    for (float s : { -.72f, .72f }) { w.s.box(m, u + s - .035f, u + s + .035f, kFoot, kFoot + .03f, v0, v1, kSteel * .8f); }
}
}

void trolleyBarn(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Barn);
    const float W = plan.w, D = 26.6f, eave = 7.4f, g0 = 25.0f;
    const Vec3 brick(.42f, .20f, .12f), stone = kLimeDark * 1.1f, iron = kIron * 1.6f;
    const int v = w.volume({ .2f, W - .2f, 0, eave + .4f, .3f, D }, K::Brick, brick, 1.2f);
    w.base(v, K::Stone, stone, .7f);
    Finish shop = finish(kBrick * 1.05f, 0, kOak, Ground::Plain, kConcrete * .85f, kConcrete * .85f);
    shop.dress.skin = K::Brick;
    shop.dress.crown = 0;
    shop.ceiling = kOldWood * 1.2f;
    Finish office = finish(kCream, 1.2f, kTrolleyGreen * 2.0f, Ground::Boards, kOak * 1.3f, kOak);
    office.dress.crown = .08f;
    office.dress.crownOut = .05f;
    const int barn = w.space({ .6f, g0, kFoot, eave, .7f, D - .4f }, shop, "The Ropewalk car barn", .22f, .3f);
    const int desk_ = w.space({ g0 + .3f, W - .6f, kFoot, 3.5f, .7f, 9.2f }, office, "The dispatcher's room", .2f, .6f),
              smith = w.space({ g0 + .3f, W - .6f, kFoot, eave, 9.5f, 19.0f }, shop, "The smithy", .18f, .35f),
              rest = w.space({ g0 + .3f, W - .6f, kFoot, 3.5f, 19.3f, D - .4f }, office, "The motormen's room", .2f, .6f);
    for (int i = 0; i < 3; ++i) w.door(barn, 0, 2.3f + 7.6f * (float)i, 6.9f + 7.6f * (float)i, 4.6f, stone, .22f);
    w.door(barn, 1, 4.6f, 5.9f, 2.3f, kTrolleyGreen * 1.6f);
    w.door(barn, 1, 12.0f, 15.0f, 3.2f, stone, .16f);
    w.door(barn, 1, 21.0f, 22.3f, 2.3f, kTrolleyGreen * 1.6f);
    w.door(desk_, 0, 28.6f, 29.8f, 2.3f, stone);
    w.glass(desk_, 0, 26.0f, 28.0f, 1.0f, 2.8f, 3, 3, kTrolleyGreen * 1.6f);
    w.glass(desk_, 0, 30.4f, 32.0f, 1.0f, 2.8f, 2, 3, kTrolleyGreen * 1.6f);
    w.raise();
    // ---- the front: three great arches of brick, their doors folded, the year, a wheel in stone
    const Face f = w.outer(v, 0);
    NyPart& q = w.h.shells.at(f.at(.5f * f.len, 0, 0));
    auto X = [&](float u) { return w.on(v, 0, u); };
    for (int i = 0; i < 3; ++i) {
        const float x = X(4.6f + 7.6f * (float)i);
        archRing(q.of(K::Stone), f, Arch{ x, 2.35f, 0, 4.62f, 1.0f }, .42f, 0, .22f, stone, 14);
        archSheet(q.glow, f, Arch{ x, 2.3f, 4.60f, 4.63f, .93f }, .015f, Vec3(.26f, .18f, .09f), 14);
        for (int k = 1; k < 6; ++k)
            beam(q.of(K::Metal), f.at(x, 4.66f, .03f),
                f.at(x + 2.25f * std::cos(PI * (float)k / 6.0f), 4.63f + .9f * std::sin(PI * (float)k / 6.0f), .03f), .025f, iron);
        for (float s : { -1.0f, 1.0f }) {
            const Face l = facingTo(f.at(x + 2.28f * s, 0, .25f), f.r * -s);
            NyPart& p = w.h.forms.at(l.o);
            crate(p.of(K::Wood), l, 0, 1.85f, .06f, 4.5f, -.06f, 0, kTrolleyGreen * 1.5f, 0);
        }
        char n[2] = { (char)('1' + i), 0 };
        named(q.of(K::GoldLeaf), f, x, 5.95f, .5f, .6f, n, .10f, kGold * 1.3f);
    }
    course(w, f, 0, f.len, 6.75f, .34f, .24f, stone);
    named(q.of(K::Metal), f, X(12.2f), 7.32f, .70f, 20.0f, "KINGS SURFACE RAILWAY", .05f, stone * 1.3f);
    named(q.of(K::GoldLeaf), f, X(29.0f), 3.3f, .34f, 6.0f, "CAR MUSEUM  SATURDAYS", .05f, kGold * 1.3f);
    lantern(w.s, f, X(28.1f), 2.6f, .5f, kIron);
    lantern(w.s, f, X(30.3f), 2.6f, .5f, kIron);
    // Rails out of each arch and a little way over the pavement, where they were cut.
    for (int i = 0; i < 3; ++i) {
        const float u = 4.6f + 7.6f * (float)i;
        rails(w, u, .75f, D - 1.2f);
        for (float s : { -.72f, .72f }) w.s.box(w.h.form(u, -1.5f).of(K::Brushed), u + s - .035f, u + s + .035f, 0, .026f, -2.6f, .3f, kSteel * .8f);
        w.s.box(w.h.form(u, D - 1).of(K::Planks), u - .95f, u + .95f, kFoot, 1.1f, D - 1.2f, D - .8f, kOldWood * 1.6f);
        w.s.solid(u - .95f, u + .95f, kFoot, 1.1f, D - 1.2f, D - .8f, Surface::Wood);
    }
    // ---- the roof inside: trusses, wires, lamps in tin, pigeons' favourite beam
    for (int i = 0; i < 6; ++i) {
        const float z = 2.8f + 4.2f * (float)i;
        Mesh& m = w.h.form(12.8f, z).of(K::Metal);
        beam(m, w.h.at(.61f, 6.2f, z), w.h.at(g0 - .01f, 6.2f, z), .07f, iron);
        beam(m, w.h.at(.61f, 7.2f, z), w.h.at(g0 - .01f, 7.2f, z), .07f, iron);
        for (int k = 0; k < 12; ++k) {
            const float a = .7f + 2.02f * (float)k;
            beam(m, w.h.at(a, k & 1 ? 6.2f : 7.2f, z), w.h.at(a + 2.02f, k & 1 ? 7.2f : 6.2f, z), .04f, iron * 1.2f);
        }
    }
    for (int i = 0; i < 3; ++i) {
        beam(w.h.form(4.6f, 13).of(K::Metal), w.h.at(4.6f + 7.6f * (float)i, 4.16f, .8f), w.h.at(4.6f + 7.6f * (float)i, 4.16f, D - .5f), .012f,
            kCopper);
    }
    for (float u : { 8.4f, 16.0f, 22.8f })
        for (float z : { 5.0f, 13.4f, 21.8f }) dish(w, u, 6.1f, z, 105, kTrolleyGreen * 1.4f, .3f);
    // ---- the cars, and steps up to them
    const Face A = w.free(4.6f, 12.4f, kToRight, kFoot), B = w.free(12.2f, 13.6f, kToRight, kFoot), C = w.free(19.8f, 13.0f, kToRight, kFoot);
    trolleyCar(w, A, 6.2f, Car::Shining);
    trolleyCar(w, B, 5.4f, Car::Ribs);
    trolleyCar(w, C, 5.6f, Car::Diner);
    struct Step {
        Face f;
        float half;
    };
    for (const Step& s : { Step{ A, 6.2f }, Step{ B, 5.4f }, Step{ C, 5.6f } })
        for (float e : { -1.0f, 1.0f })
            for (int k = 0; k < 2; ++k) {
                const float x = e * (s.half - .70f), y = k ? .35f : .18f, d = 1.23f + (k ? 0.0f : .32f);
                crate(w.thing(s.f).of(K::Wood), s.f, x - .55f, x + .55f, y - .05f, y, d, d + .32f, kOak * 1.2f, 0);
                solidOn(w.s, s.f, x - .55f, x + .55f, 0, y, d, d + .32f, Surface::Wood);
            }
    {
        static const char* const t[5] = { "rides nowhere, very content", "tells how the pole came off on Ferry Street",
            "wants the bell, is told no, gets the bell", "holds a strap out of habit", "reads the soap advertisement aloud" };
        const float end = 4.85f;
        for (int i = 0; i < 5; ++i) {
            const float x = -end + .75f + (2 * end - 1.5f) * (float)(i + 1) / 6.0f;
            w.person(shifted(A, 0, 0, kFloorY), x, (i & 1 ? .82f : -.82f), Act::Sit, t[i], true);
        }
        const Face s = facingTo(A.at(-end + .75f, kFloorY, .82f), A.r);
        sit(w, s, 0, .0f, "Car 307, a window seat");
        const Face m = facingTo(A.at(5.1f, kFloorY, .55f), A.r);
        w.person(m, 0, 0, Act::Work, "drives it from memory, both hands", true);
        serve(w, m, .9f, -.45f, NyUse::Work, kGuide, "Punch tickets on a car that stays");
    }
    w.person(shifted(C, 0, 0, kFloorY), -1.0f, .12f, Act::Sit, "asks what pie there was");
    w.person(shifted(C, 0, 0, kFloorY), 1.1f, .12f, Act::Sit, "there was rhubarb, in 1961");
    look(w, shifted(C, 0, 0, kFloorY), 4.0f, .2f, "Car 219: a diner till the fire");
    w.person(shifted(B, 0, 0, kFloorY), -1.5f, .2f, Act::Work, "fits a rib a millimetre at a time");
    w.person(shifted(B, 0, 0, kFloorY), 2.4f, -.3f, Act::Work, "sands with the grain and with patience");
    // ---- between them: wheels on their axles, a jack, a pattern of brass handles, posters, a counter for tickets
    for (int i = 0; i < 4; ++i) {
        const float z = 2.4f + 1.05f * (float)i;
        const Face k = w.free(23.3f, z + 6.0f, kToRight, kFoot);
        Mesh& m = w.thing(k).of(K::Metal);
        for (float s : { -.6f, .6f }) rod(m, k.at(0, .33f, s - .05f), k.at(0, .33f, s + .05f), .33f, .33f, i & 1 ? kRust * 1.6f : kSteel * .8f, 16);
        rod(m, k.at(0, .33f, -.8f), k.at(0, .33f, .8f), .065f, .065f, kSteel, 8);
        solidOn(w.s, k, -.33f, .33f, 0, .66f, -.8f, .8f, Surface::Metal);
    }
    {
        const Face k = w.wallAt(barn, 3, 7.0f);
        for (int i = 0; i < 5; ++i) bill(w, shifted(k, -4.2f + 2.1f * (float)i, 0), 0, 1.0f, 1.2f, 1.7f, 991u + (uint32_t)i);
        const Face l = w.wallAt(barn, 3, 18.0f);
        NyPart& p = w.thing(l);
        crate(p.of(K::Wood), l, -3.4f, 3.4f, .4f, 2.3f, 0, .04f, kTrolleyGreen * 1.4f, 0);
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 11; ++i) {
                const float x = -3.1f + .62f * (float)i, y = .7f + .58f * (float)r;
                const int s = (i + r * 4) % 5;
                if (s == 0) {
                    rod(p.of(K::Bronze), l.at(x, y + .2f, .04f), l.at(x, y + .2f, .12f), .13f, .15f, kBrass, 11);
                    rod(p.of(K::Chrome), l.at(x, y + .2f, .12f), l.at(x, y + .2f, .14f), .10f, .10f, kChrome, 10);
                }
                if (s == 1) {
                    beam(p.of(K::Bronze), l.at(x - .1f, y + .05f, .07f), l.at(x + .1f, y + .38f, .07f), .022f, kBrass);
                    ball(p.of(K::Varnished), l.at(x + .1f, y + .4f, .09f), Vec3(.04f, .04f, .05f), kWalnut * 2.0f, 5, 8);
                }
                if (s == 2)
                    lathe(p.of(K::Metal), l.at(x, y + .08f, .13f), { { .12f, 0 }, { .10f, .05f }, { .06f, .17f }, { .02f, .2f }, { 0, .22f } },
                        kBrass, 10);
                if (s == 3) {
                    crate(p.of(K::Plaster), l, x - .22f, x + .22f, y + .05f, y + .3f, .04f, .06f, kFoam, 0);
                    char n[4] = { (char)('1' + (i * 3 + r) % 8), (char)('0' + (i * 7) % 9), 0, 0 };
                    written(p.of(K::Moulded), l, x, y + .10f, .15f, .4f, n, .065f, kNavy);
                }
                if (s == 4) {
                    for (int m = 0; m < 8; ++m) {
                        const float a = TWO_PI * (float)m / 8.0f, b = a + TWO_PI / 8.0f;
                        beam(p.of(K::Metal), l.at(x + .15f * std::cos(a), y + .2f + .15f * std::sin(a), .07f),
                            l.at(x + .15f * std::cos(b), y + .2f + .15f * std::sin(b), .07f), .02f, kIron * 2.0f);
                    }
                    for (int m = 0; m < 2; ++m)
                        beam(p.of(K::Metal), l.at(x - .15f * (float)(1 - m), y + .2f - .15f * (float)m, .07f),
                            l.at(x + .15f * (float)(1 - m), y + .2f + .15f * (float)m, .07f), .015f, kIron * 2.0f);
                }
            }
        look(w, l, 0, .95f, "Bells, handles, the 23, a gong that works");
        w.person(l, -2.2f, .95f, Act::Look, "finds the number of the car they met in");
    }
    {
        const Face k = w.free(8.4f, 22.6f, kToFront, kFoot);
        squareTable(w, k, 2.2f, 1.1f, kOak * 1.2f, 0);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 3; ++i) {
            crate(
                p.of(K::SignBoard), k, -.95f + .66f * (float)i, -.45f + .66f * (float)i, .80f, .94f, -.10f, .10f, i & 1 ? kRed : kTrolleyGreen * 1.6f, 0);
            crate(p.of(K::Wood), k, -.92f + .66f * (float)i, -.48f + .66f * (float)i, .94f, 1.02f, -.085f, .085f, kTrolleyCream, 0);
            crate(p.of(K::Metal), k, -.97f + .66f * (float)i, -.43f + .66f * (float)i, 1.02f, 1.05f, -.11f, .11f, kSlate, 0);
        }
        for (float s : { -.04f, .04f }) beam(p.of(K::Brushed), k.at(-1.05f, .775f, s * 1.6f), k.at(1.05f, .775f, s * 1.6f), .008f, kSteel);
        look(w, k, 0, .95f, "The whole line at a finger's scale");
        w.person(k, .7f, -.95f, Act::Dance, "makes the noise of the 41 perfectly", true);
        w.moves(Mv::Trolley, shifted(k, 0, .38f, .765f), .95f, 6.0f);
        for (float s : { .335f, .425f }) beam(p.of(K::Brushed), k.at(-1.05f, .772f, s), k.at(1.05f, .772f, s), .006f, kSteel);
    }
    // ---- the dispatcher: a board of lamps for the whole borough, a bell, a book of excuses
    {
        const Face k = w.wallAt(desk_, 1, 5.2f);
        NyPart& p = w.thing(k);
        crate(p.of(K::Wood), k, -2.6f, 2.6f, 1.25f, 3.0f, 0, .06f, kTrolleyGreen * 1.2f, 0);
        static const float path[4][6][2] = { { { -2.3f, 1.6f }, { -1.2f, 1.6f }, { -.4f, 2.1f }, { .8f, 2.1f }, { 1.6f, 2.6f }, { 2.3f, 2.6f } },
            { { -2.3f, 2.7f }, { -1.5f, 2.7f }, { -.6f, 1.8f }, { .3f, 1.8f }, { 1.1f, 1.45f }, { 2.3f, 1.45f } },
            { { -1.6f, 1.4f }, { -1.6f, 2.0f }, { -1.6f, 2.4f }, { -.9f, 2.85f }, { .2f, 2.85f }, { 1.4f, 2.85f } },
            { { .3f, 1.4f }, { .3f, 1.95f }, { .3f, 2.45f }, { 1.0f, 2.35f }, { 1.7f, 2.0f }, { 2.3f, 1.9f } } };
        for (int l = 0; l < 4; ++l)
            for (int i = 0; i < 6; ++i) {
                if (i)
                    beam(p.of(K::Metal), k.at(path[l][i - 1][0], path[l][i - 1][1], .066f + .004f * (float)l),
                        k.at(path[l][i][0], path[l][i][1], .066f + .004f * (float)l), .014f, kCloths[l] * 1.6f);
                ball(p.glow, k.at(path[l][i][0], path[l][i][1], .085f + .004f * (float)l), Vec3(.03f, .03f, .02f),
                    (i * 3 + l) % 4 ? Vec3(.30f, .16f, .05f) : Vec3(.12f, 1.0f, .30f), 4, 7);
            }
        look(w, k, 0, 1.5f, "The board: every car in Kings, once");
    }
    {
        const Face d = w.free(29.6f, 5.4f, kToLeft, kFoot);
        desk(w, d, 1.8f, Desk::Boss, false);
        w.person(d, 0, -1.2f, Act::Work, "sells tickets, a dime, or a story for free", true);
        serve(w, d, 0, .7f, NyUse::Work, kFinds, "Find car 288, last seen as a henhouse");
        NyPart& p = w.thing(d);
        crate(p.of(K::Enamel), d, .45f, .75f, .77f, .95f, -.5f, -.25f, kBlack * 1.8f, 0);
        lathe(
            p.of(K::Enamel), d.at(-.55f, .77f, -.3f), { { .08f, 0 }, { .02f, .02f }, { .02f, .24f }, { .06f, .27f }, { 0, .32f } }, kBlack * 1.8f, 8);
        cabinets(w, w.wallAt(desk_, 2, 31.4f), -.6f, 3, kTrolleyGreen * 1.8f);
        pictures(w, w.wallAt(desk_, 2, 28.0f), -1.5f, 1.5f, 1.55f, 7, 997);
        clockOn(w, w.wallAt(desk_, 3, 7.6f), 0, 2.5f, .26f);
        pendant(w.h, w.h.at(29.0f, 3.5f, 4.6f), .6f, .28f, Light::Globe, 78);
        hangCoats(w, w.wallAt(desk_, 3, 2.6f), -1.1f, 1.1f, 6);
    }
    // ---- the smithy: a hearth, a hammer that comes down by itself, tongs in order of temper
    {
        const Face k = w.wallAt(smith, 1, 14.4f);
        NyPart& p = w.h.forms.at(k.o);
        crate(p.of(K::Brick), k, -1.3f, 1.3f, 0, .85f, 0, 1.2f, kBrick * .8f, kNoFoot);
        solidOn(w.s, k, -1.3f, 1.3f, 0, 2.0f, 0, 1.2f, Surface::Stone);
        for (int i = 0; i < 26; ++i)
            ball(i % 3 ? p.glow : p.of(K::Stone), k.at(w.g.in(-.6f, .6f), .87f + .05f * w.g.f(), w.g.in(.35f, .95f)), Vec3(.07f, .05f, .07f),
                i % 3 ? Vec3(1.0f, .30f + .2f * w.g.f(), .06f) : kBlack, 4, 6);
        const Vec3 lo[4] = { k.at(-1.25f, 1.9f, 0), k.at(1.25f, 1.9f, 0), k.at(1.25f, 1.9f, 1.25f), k.at(-1.25f, 1.9f, 1.25f) },
                   hi[4] = { k.at(-.3f, 3.2f, 0), k.at(.3f, 3.2f, 0), k.at(.3f, 3.2f, .5f), k.at(-.3f, 3.2f, .5f) };
        const Vec3 o[4] = { k.n * -1.0f, k.r + kUp * .5f, k.n + kUp * .5f, k.r * -1.0f + kUp * .5f };
        for (int i = 1; i < 4; ++i) {
            const int j = (i + 1) % 4;
            facing(p.of(K::Metal), o[i], lo[i], lo[j], hi[j], hi[i], iron);
            facing(p.of(K::Metal), o[i] * -1.0f, lo[i] - normalize(o[i]) * .02f, lo[j] - normalize(o[i]) * .02f, hi[j] - normalize(o[i]) * .02f,
                hi[i] - normalize(o[i]) * .02f, iron * .7f);
        }
        crate(p.of(K::Metal), k, -.3f, .3f, 3.2f, 7.24f, .01f, .5f, iron, 0);
        w.s.out.lamps.push_back({ k.at(0, 1.5f, 1.5f), Vec3(1.0f, .42f, .12f), 85, 9, 0, 0 });
        w.moves(Mv::Steam, shifted(k, 0, .6f, .95f), .25f, 1.3f);
        const Face a = w.free(29.4f, 14.2f, kToRight, kFoot);
        NyPart& t = w.thing(a);
        lathe(t.of(K::Planks), a.o, { { .30f, 0 }, { .27f, .55f }, { 0, .55f } }, kOldWood * 1.5f, 10);
        crate(t.of(K::Metal), a, -.16f, .16f, .55f, .62f, -.14f, .14f, iron, 0);
        crate(t.of(K::Metal), a, -.09f, .09f, .62f, .72f, -.08f, .08f, iron, 0);
        crate(t.of(K::Brushed), a, -.30f, .22f, .72f, .86f, -.09f, .09f, kSteel * .7f, 0);
        rod(t.of(K::Brushed), a.at(-.30f, .80f, 0), a.at(-.55f, .83f, 0), .07f, .015f, kSteel * .7f, 8);
        beam(t.glow, a.at(-.2f, .875f, .02f), a.at(.3f, .875f, -.02f), .014f, Vec3(1.0f, .38f, .08f));
        solidOn(w.s, a, -.3f, .3f, 0, .88f, -.3f, .3f, Surface::Metal);
        w.person(a, 0, .72f, Act::Work, "hits it, turns it, hits it, hums");
        const Face r = w.wallAt(smith, 2, 29.0f);
        NyPart& u = w.thing(r);
        for (float y : { 1.25f, 1.9f }) beam(u.of(K::Metal), r.at(-2.6f, y, .08f), r.at(2.6f, y, .08f), .02f, iron);
        for (int i = 0; i < 20; ++i) {
            const float x = -2.5f + .26f * (float)i, y = i & 1 ? 1.9f : 1.25f, l_ = .55f + .02f * (float)(i % 5);
            for (float s : { -.02f, .02f })
                beam(u.of(K::Brushed), r.at(x + s, y + .04f, .11f), r.at(x - s * 2, y - l_, .11f), .009f, kSteel * (.5f + .05f * (float)(i % 4)));
        }
        bench(w, w.wallAt(smith, 0, 30.6f), -1.2f, 1.2f, kOak, false);
        barrel(w, w.free(27.4f, 11.0f, kToFront, kFoot), .38f, .8f, kOldWood * 1.4f);
        dish(w, 28.8f, eave - .1f, 12.4f, 80, iron, 2.2f);
        shelving(w, w.wallAt(smith, 3, 17.4f), -1.0f, 1.0f, 2.1f, .4f, 5, Stock::Gadgets, Stock::Paint, kSteel * .5f, K::Brushed);
    }
    // ---- the motormen: lockers with names still on, cards, a stove, a wall of long service
    lockers(w, w.wallAt(rest, 1, 22.8f), -2.8f, 15, kTrolleyGreen * 2.2f, 1.9f);
    {
        const Face t = w.free(28.6f, 22.8f, kToRight, kFoot);
        squareTable(w, t, 1.6f, 1.0f, kOak * 1.2f, 0);
        NyPart& p = w.thing(t);
        for (int i = 0; i < 11; ++i)
            crate(p.of(K::Plaster), t, -.6f + .22f * (float)(i % 6), -.5f + .22f * (float)(i % 6), .757f, .762f + .0005f * (float)i,
                -.25f + .24f * (float)(i / 6), -.10f + .24f * (float)(i / 6), i % 4 ? kPaper : kRed, 0);
        for (int i = 0; i < 4; ++i) {
            const Face c = w.free(28.6f + (i & 2 ? .85f : -.85f), 22.4f + .8f * (float)(i & 1), i & 2 ? kToLeft : kToRight, kFoot);
            chair(w.thing(c), c, Seat::Slat, kWalnut * 1.8f);
            static const char* const g[4] = { "drove the 41 for thirty years", "drove the bus that killed the 41", "keeps the peace between them",
                nullptr };
            if (g[i]) w.person(c, 0, 0, Act::Sit, g[i], true);
            else sit(w, c, 0, 0, "A hand of cards with the old line");
        }
        const Vec3 o = w.h.at(26.3f, kFoot, 25.2f);
        NyPart& s = w.h.things.at(o);
        lathe(s.of(K::Metal), o,
            { { .22f, .12f }, { .30f, .2f }, { .28f, .7f }, { .16f, .95f }, { .10f, 1.0f }, { .08f, 1.05f }, { .08f, 3.3f }, { 0, 3.3f } }, iron, 11);
        for (int i = 0; i < 3; ++i)
            beam(s.of(K::Metal), o + Vec3(.2f * std::cos(2.1f * (float)i), 0, .2f * std::sin(2.1f * (float)i)),
                o + Vec3(.2f * std::cos(2.1f * (float)i), .2f, .2f * std::sin(2.1f * (float)i)), .025f, iron);
        w.s.solid(26.0f, 26.6f, kFoot, 1.3f, 24.9f, 25.5f, Surface::Metal);
        lathe(s.of(K::Stone), o + kUp * 1.0f + plan.in * -.02f + plan.r * .19f,
            { { 0, 0 }, { .09f, .02f }, { .10f, .10f }, { .05f, .15f }, { 0, .17f } }, kSkyBlue, 9);
        pictures(w, w.wallAt(rest, 2, 29.8f), -2.2f, 2.2f, 1.6f, 10, 1003);
        pendant(w.h, w.h.at(28.8f, 3.5f, 22.8f), .7f, .26f, Light::Dish, 78);
    }
    // ---- what gathers in a barn: seats for a car that was scrapped, a ladder, drums of grease, sleepers, a pit lamp
    {
        const Face k = w.wallAt(barn, 2, 8.4f);
        shelving(w, k, -2.6f, 2.6f, 2.42f, .5f, 5, Stock::Cans, Stock::Gadgets, kOldWood * 1.7f, K::Planks, true);
        const Face l = w.wallAt(barn, 2, 16.0f);
        shelving(w, l, -2.2f, 2.2f, 2.5f, .5f, 5, Stock::Gadgets, Stock::Paint, kSteel * .5f, K::Brushed);
        for (int i = 0; i < 4; ++i)
            barrel(w, w.free(8.0f + .85f * (float)(i % 2), 19.0f + .85f * (float)(i / 2), kToFront, kFoot), .30f, .88f,
                i % 3 ? kTrolleyGreen * 1.6f : kRust * 1.4f);
        const Vec3 o = w.h.at(16.0f, kFoot, 21.6f);
        NyPart& p = w.h.forms.at(o);
        for (int r = 0; r < 4; ++r)
            for (int i = 0; i < 4; ++i) {
                const float a = -.66f + .44f * (float)i;
                if (r & 1)
                    w.s.box(p.of(K::Wood), 16.0f + a - .11f, 16.0f + a + .11f, kFoot + .16f * (float)r, kFoot + .16f * (float)r + .15f, 20.6f, 22.6f,
                        kOldWood * (1.0f + .1f * (float)i));
                else
                    w.s.box(p.of(K::Wood), 15.0f, 17.0f, kFoot + .16f * (float)r, kFoot + .16f * (float)r + .15f, 21.6f + a - .11f, 21.6f + a + .11f,
                        kOldWood * (1.1f + .1f * (float)i));
            }
        w.s.solid(15.0f, 17.0f, kFoot, kFoot + .64f, 20.6f, 22.6f, Surface::Wood);
        cat(w, o + kUp * .64f, kMustard);
        for (float s : { -.22f, .22f }) beam(p.of(K::Wood), w.h.at(8.2f + s, kFoot, 8.8f), w.h.at(8.2f + s, 3.5f, 10.3f), .035f, kYellow);
        for (float s : { -.22f, .22f }) beam(p.of(K::Wood), w.h.at(8.2f + s, kFoot, 11.8f), w.h.at(8.2f + s, 3.5f, 10.3f), .035f, kYellow);
        for (int i = 1; i < 11; ++i) {
            const float t = (float)i / 11.0f;
            beam(p.of(K::Wood), w.h.at(7.98f, lerpf(kFoot, 3.5f, t), 8.8f + 1.5f * t), w.h.at(8.42f, lerpf(kFoot, 3.5f, t), 8.8f + 1.5f * t), .02f,
                kYellow);
        }
        w.s.solid(7.95f, 8.45f, kFoot, 2.6f, 8.9f, 11.7f, Surface::Wood);
    }
    {
        const Face k = w.wallAt(barn, 0, 23.4f);
        hangCoats(w, k, -.9f, .9f, 5);
        const Face m = w.wallAt(barn, 1, 7.8f);
        menu(w, m, 0, 1.1f, 1.5f, 1.4f, "TODAY 307 RUNS", kBlack * 1.6f, kFoam);
        extinguisher(w, w.wallAt(barn, 1, 10.6f), 0);
    }
    {
        plantIn(w, w.free(26.0f, 1.4f, kToBack, kFoot), 1.3f, kRed);
        bench(w, w.wallAt(desk_, 3, 1.9f), -.6f, .6f, kOak, true);
        shelving(w, w.wallAt(desk_, 1, 1.8f), -.8f, .8f, 2.3f, .32f, 6, Stock::Books, Stock::Books, kOak);
        const Vec3 o = w.h.at(29.0f, kFoot + .006f, 5.0f);
        w.s.box(w.h.things.at(o).of(K::Hide), 27.0f, 31.2f, kFoot, kFoot + .014f, 3.6f, 6.6f, kOxblood);
        w.s.box(w.h.things.at(o).of(K::Plaster), 27.3f, 30.9f, kFoot, kFoot + .020f, 3.9f, 6.3f, kMustard * .8f);
        crates(w, w.free(31.4f, 7.4f, kToLeft, kFoot), 2, kOak, 37);
    }
    {
        squareTable(w, w.free(26.6f, 17.6f, kToRight, kFoot), 1.6f, .8f, kOldWood * 1.5f, 0);
        crates(w, w.free(31.2f, 11.4f, kToLeft, kFoot), 3, kOldWood * 1.7f, 31);
        const Face k = w.free(31.4f, 17.4f, kToLeft, kFoot);
        NyPart& p = w.thing(k);
        lathe(p.of(K::Brushed), k.o, { { .5f, 0 }, { .55f, .5f }, { .5f, .5f }, { .46f, .4f }, { 0, .4f } }, kSteel * .6f, 14);
        w.s.solid(30.9f, 31.9f, kFoot, .65f, 16.9f, 17.9f, Surface::Metal);
        for (int i = 0; i < 9; ++i)
            rod(p.of(K::Metal), k.at(-1.6f + .07f * (float)i, .02f, .3f), k.at(-1.5f + .07f * (float)i, 1.9f + .1f * (float)(i % 4), -.45f), .018f,
                .018f, i & 1 ? kRust * 1.6f : kSteel * .7f, 5);
    }
    {
        sofa(w, w.wallAt(rest, 3, 24.6f), 1.8f, kMustard * .7f);
        menu(w, shifted(w.wallAt(rest, 0, 28.6f), 0, .02f), 0, 1.4f, 1.8f, 1.1f, "SHIFTS 1956", kBottle, kFoam);
        counterTop(w, shifted(w.wallAt(rest, 0, 31.0f), 0, .62f), -.9f, .9f, .92f, .56f, K::Wood, kTrolleyGreen * 2.0f, kOak);
        w.s.box(w.h.thing(28.6f, 22.8f).of(K::Plaster), 26.9f, 30.3f, kFoot, kFoot + .014f, 21.0f, 24.6f, kTrolleyGreen * 1.3f);
    }
    w.person(w.free(8.4f, 3.4f, kToBack, kFoot), 0, 0, Act::Stand, "begins the tour with: as a boy, I", true);
    w.person(w.free(8.2f, 5.0f, kToFront, kFoot), 0, 0, Act::Look, "came in out of the rain", true);
    w.person(w.free(16.0f, 17.6f, kToRight, kFoot), 0, 0, Act::Look, "photographs a rivet", true);
    ropeLine(w, { w.h.at(10.4f, kFoot, 2.6f), w.h.at(10.4f, kFoot, 5.4f) }, kRed);
    w.moves(Mv::Flock, w.free(12.0f, -8.0f, kToFront, 15.0f), 9.0f, 8, .3f);
    w.label("The Ropewalk car barn", 12.8f, 12);
}
}}    // namespace pm::kingsin
