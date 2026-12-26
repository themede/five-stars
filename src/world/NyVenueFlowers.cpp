// NyVenueFlowers.cpp - Petal Hall: a flower market under an iron roof. Fourteen stalls of
// buckets on steps, a fountain where the aisles cross, a cold room full of roses waiting
// for a wedding, and a bench at the back where three people do nothing but wreaths.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHigh = 7.2f, kHallB = 21.4f, kBackA = 21.8f, kCross = 9.6f;
const Vec3 kIronG(.09f, .24f, .17f), kZinc(.36f, .40f, .42f), kStem(.10f, .28f, .08f), kLeafA(.12f, .36f, .11f), kRose(.62f, .05f, .10f),
    kBlush(.68f, .36f, .40f), kButter(.70f, .55f, .10f), kLilac(.42f, .26f, .58f), kWhiteP(.68f, .67f, .60f), kSky(.18f, .30f, .62f),
    kTanger(.70f, .28f, .05f), kPeony(.66f, .20f, .38f);
const Vec3 kHues[8] = { kRose, kBlush, kButter, kLilac, kWhiteP, kTanger, kPeony, kSky };

enum Flower { Roses, Tulips, Daisies, Suns, Spikes, Globes, Ferns, Mist };
void daisy(Mesh& m, const Vec3& c, const Vec3& n, float r, int petals, const Vec3& col, const Vec3& eye) {
    const Vec3 a = normalizeSafe(cross(n, Vec3(.3f, .2f, 1)), Vec3(1, 0, 0)), b = cross(n, a);
    for (int i = 0; i < petals; ++i) {
        const float t = TWO_PI * (float)i / (float)petals, w = 2.3f / (float)petals;
        const Vec3 d = a * std::cos(t) + b * std::sin(t), s = b * std::cos(t) - a * std::sin(t), p = c + d * r + n * (.18f * r);
        for (float e : { 1.0f, -1.0f }) tri(m, n * e, c, p + s * (w * r), p - s * (w * r), col * (e > 0 ? 1.0f : .75f));
    }
    ball(m, c + n * (.12f * r), Vec3(.34f * r, .34f * r, .34f * r), eye, 2, 5);
}
void frond(Mesh& m, const Vec3& foot, const Vec3& out, float len, const Vec3& col) {               // one bent leaf, seen from both sides
    const Vec3 s = normalizeSafe(cross(kUp, out), Vec3(1, 0, 0)) * (.09f * len + .008f);
    const Vec3 a = foot + (out * .35f + kUp * .8f) * (.55f * len), b = foot + (out * .9f + kUp * .95f) * (.85f * len);
    const Vec3 n = normalize(kUp + out * -.8f);
    for (float e : { 1.0f, -1.0f }) {
        tri(m, n * e, foot, a + s, a - s, col * (e > 0 ? 1.0f : .8f));
        tri(m, (n + kUp * .5f) * e, a + s, b, a - s, col * (e > 0 ? 1.12f : .85f));
    }
}
// A bucket's worth: green below, heads in a dome above. `foot` is the bucket's rim.
void bunch(NyPart& q, const Vec3& foot, float r, float high, Flower kind, const Vec3& col, Dice& g, int heads) {
    Mesh &p = q.of(K::Plaster), &l = q.of(K::Grass);
    rod(l, foot - kUp * .02f, foot + kUp * (.50f * high), .55f * r, .85f * r, kStem * g.in(.9f, 1.3f), 5);
    for (int i = 0; i < 5; ++i) {
        const float a = 1.257f * (float)i + g.in(-.4f, .4f);
        frond(l, foot, Vec3(std::cos(a), 0, std::sin(a)), high * g.in(.6f, .85f), kLeafA * g.in(.8f, 1.4f));
    }
    if (kind == Ferns) {
        for (int i = 0; i < 7; ++i) {
            const float a = .9f * (float)i;
            frond(l, foot + kUp * (.3f * high), Vec3(std::cos(a), 0, std::sin(a)) * 1.2f, high * g.in(.8f, 1.1f), kLeafA * g.in(.9f, 1.8f));
        }
        return;
    }
    for (int i = 0; i < heads; ++i) {
        const float t = std::sqrt(((float)i + .5f) / (float)heads), a = 2.4f * (float)i;
        const Vec3 o(std::cos(a) * t, 0, std::sin(a) * t), c = foot + o * (1.35f * r) + kUp * (high * (1.0f - .42f * t * t) + g.in(-.02f, .02f)),
                                                           n = normalize(kUp * 1.1f + o);
        const Vec3 h = col * g.in(.85f, 1.15f);
        if (kind == Roses) ball(p, c, Vec3(.052f, .046f, .052f), h, 2, 5);
        else if (kind == Tulips) lathe(p, c - kUp * .03f, { { .010f, 0 }, { .044f, .030f }, { .028f, .090f } }, h, 5);
        else if (kind == Daisies) daisy(p, c, n, .070f, 5, h, kButter);
        else if (kind == Suns) daisy(p, c, normalize(n + o * .8f), .092f, 7, kButter * g.in(.95f, 1.15f), Vec3(.12f, .06f, .03f));
        else if (kind == Spikes)
            for (int k = 0; k < 2; ++k)
                ball(p, c + kUp * (.07f * (float)k - .05f) + o * (.012f * (float)k), Vec3(.026f - .006f * (float)k, .048f, .026f - .006f * (float)k),
                     h * (1 + .15f * (float)k), 2, 5);
        else if (kind == Globes) ball(p, c, Vec3(.078f, .066f, .078f), h, 2, 6);
        else
            for (int k = 0; k < 3; ++k)
                ball(p, c + Vec3(g.in(-.05f, .05f), g.in(-.03f, .05f), g.in(-.05f, .05f)), Vec3(.016f, .016f, .016f), kWhiteP, 2, 3);
    }
}
void pail(NyPart& q, const Vec3& o, float r, float h, const Vec3& col) {
    lathe(q.of(K::Metal), o, { { .78f * r, 0 }, { 1.03f * r, h }, { .92f * r, h }, { .88f * r, h - .05f } }, col, 7);
}
struct StallLook { const char* name; Vec3 a, b; Flower pick[3]; int hue; const char* seller; };
// Steps of pails going up to the back, an awning of its own on two poles, a card in every third pail.
void flowerStall(VenueHouse& w, const Face& f, const StallLook& s, uint32_t seed) {
    const float half = 1.75f;
    Dice g(seed);
    NyPart& q = w.thing(f);
    for (int k = 0; k < 3; ++k) {
        crate(q.of(K::Wood), f, -half, half, 0, .16f + .27f * (float)k, -.50f - .46f * (float)k, -.04f - .46f * (float)k,
              kOak * (1.0f - .12f * (float)k), kNoFoot);
    }
    for (int k = 0; k < 3; ++k) for (int i = 0; i < 7; ++i) {
        const Vec3 o = f.at(-half + .27f + .495f * (float)i, .16f + .27f * (float)k, -.27f - .46f * (float)k);
        const float r = .150f + .012f * (float)(i % 3), h = .26f;
        pail(q, o, r, h, (i + k) % 4 == 0 ? s.a * 1.1f : kZinc * g.in(.8f, 1.1f));
        const Flower kind = s.pick[(i / 2 + k) % 3];
        bunch(q, o + kUp * (h - .04f), r, (k == 2 ? .52f : .36f) + g.in(-.03f, .05f), kind, kHues[(s.hue + i + 2 * k) % 8], g, kind == Suns ? 5 : 5);
        if ((i + k) % 3 == 0)
            priceCard(q.of(K::Plaster), shifted(f, 0, -.04f - .46f * (float)k), -half + .27f + .495f * (float)i, .03f + .27f * (float)k, .012f, .15f,
                      kPaper);
    }
    for (float x : { -half + .02f, half - .02f }) rod(q.of(K::Metal), f.at(x, 0, -1.44f), f.at(x, 2.85f, -1.44f), .028f, .024f, kIronG, 7);
    awning(w, shifted(f, 0, -1.46f), -half, half, 2.8f, 1.5f, .45f, s.a, s.b, 9);
    signOver(w, shifted(f, 0, -1.40f), 0, 2.02f, .17f, s.name, s.a * .8f, kPaper);
    crate(w.h.things.at(f.o).of(K::Wood), f, -half, half, 1.0f, 2.45f, -1.48f, -1.42f, kOak * .8f, 0);
    solidOn(w.s, f, -half, half, 0, 1.0f, -1.48f, -.02f);
    w.person(f, half + .62f, -.55f, Act::Work, s.seller);
}
void fountain(VenueHouse& w, float u, float v) {
    const Vec3 o = w.h.at(u, kFoot, v);
    NyPart& q = w.h.form(u, v);
    lathe(q.of(K::Stone), o,
          { { 1.45f, 0 },
            { 1.45f, .12f },
            { 1.36f, .16f },
            { 1.36f, .46f },
            { 1.48f, .50f },
            { 1.48f, .56f },
            { 1.24f, .56f },
            { 1.24f, .30f },
            { 0, .30f } },
          kLime * 1.1f, 24);
    rod(q.of(K::Plaster), o + kUp * .40f, o + kUp * .47f, 1.23f, 1.23f, Vec3(.10f, .26f, .28f), 24);
    lathe(q.of(K::Stone), o + kUp * .30f,
          { { .28f, 0 },
            { .14f, .20f },
            { .11f, .70f },
            { .20f, .84f },
            { .66f, .98f },
            { .70f, 1.05f },
            { .60f, 1.04f },
            { .10f, .95f },
            { .08f, 1.40f },
            { .16f, 1.46f },
            { .30f, 1.58f },
            { .27f, 1.59f },
            { 0, 1.50f } },
          kLime * 1.15f, 18);
    w.s.solid(u - 1.36f, u + 1.36f, kFoot, kFoot + .56f, v - 1.0f, v + 1.0f, Surface::Default);
    w.s.solid(u - 1.0f, u + 1.0f, kFoot, kFoot + .56f, v - 1.36f, v + 1.36f, Surface::Default);
    Dice g(5);
    for (int i = 0; i < 9; ++i) {
        const float a = .698f * (float)i, r = g.in(.5f, 1.05f);
        const Vec3 p = o + Vec3(r * std::cos(a), .477f, r * std::sin(a));
        rod(q.of(K::Grass), p, p + kUp * .006f, .11f, .11f, kLeafA * 1.2f, 9);
        if (i % 2) daisy(q.of(K::Plaster), p + kUp * .03f, kUp, .07f, 8, i % 4 == 1 ? kBlush : kWhiteP, kButter);
    }
    for (int i = 0; i < 8; ++i) {
        const float a = .785f * (float)i + .4f;
        const Vec3 p = o + Vec3(1.62f * std::cos(a), 0, 1.62f * std::sin(a));
        pail(q, p, .13f, .2f, kZinc);
        bunch(q, p + kUp * .16f, .13f, .28f, i & 1 ? Daisies : Tulips, kHues[i], g, 7);
    }
}
void hanging(VenueHouse& w, float u, float v, float y, uint32_t seed) {        // a basket on chains, spilling over
    const Vec3 o = w.h.at(u, y, v), top = w.h.at(u, kHigh - .9f, v);
    NyPart& q = w.h.things.at(o);
    Dice g(seed);
    lathe(q.of(K::Wood), o, { { .05f, 0 }, { .20f, .07f }, { .27f, .20f }, { .24f, .20f }, { 0, .17f } }, kCard, 11);
    for (int i = 0; i < 3; ++i) {
        const float a = 2.09f * (float)i;
        beam(q.of(K::Metal), o + Vec3(.26f * std::cos(a), .2f, .26f * std::sin(a)), o + kUp * .8f, .006f, kIronG);
    }
    beam(q.of(K::Metal), o + kUp * .8f, top, .006f, kIronG);
    for (int i = 0; i < 9; ++i) {
        const float a = 2.4f * (float)i, r = .24f + .10f * g.in(0, 1);
        const Vec3 d(std::cos(a), 0, std::sin(a));
        frond(q.of(K::Grass), o + d * (.6f * r) + kUp * .16f, d, .30f, kLeafA * g.in(.9f, 1.5f));
        if (i % 2 == 0)
            daisy(q.of(K::Plaster), o + d * r + kUp * g.in(.16f, .32f), normalize(d + kUp), .06f, 6, kHues[(seed + (uint32_t)i / 4) % 8], kButter);
    }
    for (int i = 0; i < 6; ++i) {
        const float a = 1.05f * (float)i;
        Vec3 p = o + Vec3(.26f * std::cos(a), .18f, .26f * std::sin(a));
        for (int k = 0; k < 4; ++k) {
            const Vec3 e = p + Vec3(.03f * std::cos(a), -.11f, .03f * std::sin(a));
            ball(q.of(K::Grass), (p + e) * .5f, Vec3(.030f, .062f, .030f), kLeafA * 1.4f, 2, 4);
            p = e;
        }
    }
}
void wreath(NyPart& q, const Face& f, float x, float y, float r, const Vec3& col, uint32_t seed) {
    Dice g(seed);
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16, b = TWO_PI * (float)(i + 1) / 16;
        auto at = [&](float t) { return f.at(x + r * std::cos(t), y + r * std::sin(t), .06f); };
        rod(q.of(K::Grass), at(a), at(b), .055f, .055f, kLeafA * g.in(.7f, 1.2f), 6);
        const Vec3 d = f.r * std::cos(a) + kUp * std::sin(a);
        frond(q.of(K::Grass), at(a) + f.n * .03f, normalize(d + f.n * .6f), .16f, kLeafA * 1.3f);
        if (i % 2) daisy(q.of(K::Plaster), at(a) + f.n * .07f, f.n, .05f, 7, col, kButter);
    }
}
void hallOfFlowers(VenueHouse& w, int room) {
    static const StallLook stalls[14] = {
        { "MAMA ORCHID", kPeony * .9f, kPaper, { Roses, Globes, Ferns }, 1, "stripping thorns with a thumb of leather" },
        { "THE EARLY TULIP", kTanger * .9f, kPaper, { Tulips, Tulips, Mist }, 5, "up since two and proud of it" },
        { "STEMS", kIronG * 1.6f, kPaper, { Ferns, Spikes, Daisies }, 3, "spraying everything, passers by too" },
        { "SUNNY SIDE", kButter, kPaper, { Suns, Daisies, Tulips }, 2, "arranging sunflowers so they face the money" },
        { "OLD GARDEN", kLilac * .8f, kPaper, { Spikes, Roses, Mist }, 3, "naming the smells for a blind lady" },
        { "BLOOM AND SON", kRose * .8f, kPaper, { Roses, Roses, Ferns }, 0, "the son, hiding from Bloom" },
        { "KERBSIDE ROSES", kRose, kBlush, { Roses, Mist, Roses }, 7, "wrapping three in a newspaper" },
        { "NINE PEONIES", kPeony, kPaper, { Globes, Globes, Tulips }, 6, "counting nine again" },
        { "GREEN THUMB", kIronG * 1.8f, kButter, { Ferns, Daisies, Suns }, 4, "watering her own shoes" },
        { "BLUE HOUR", kSky * .8f, kPaper, { Spikes, Globes, Mist }, 7, "dipping white ones in blue and denying it" },
        { "LADY MARIGOLD", kTanger, kButter, { Suns, Globes, Daisies }, 5, "shouting two for one" },
        { "PETALS BY WEIGHT", kLilac, kWhiteP, { Mist, Roses, Tulips }, 1, "weighing a lilac branch" },
        { "THE WEDDING STALL", kZinc, kPaper, { Roses, Mist, Globes }, 4, "talking a bride out of black" },
        { "FUNERALS TOO", kIronG, kZinc, { Ferns, Globes, Spikes }, 3, "cheerful as can be" }
    };
    int n = 0;
    for (float v : { 4.6f, kCross, 14.6f }) {
        flowerStall(w, w.stand(.4f + 1.62f, kFoot, v, kToRight), stalls[n], 300u + (uint32_t)n); ++n;
        flowerStall(w, w.stand(29.6f - 1.62f, kFoot, v, kToLeft), stalls[n], 300u + (uint32_t)n); ++n;
    }
    for (float u : { 9.6f, 20.4f })
        for (float v : { 4.6f, 14.6f })
            for (float t : { kToLeft, kToRight }) {    // islands: two stalls with their backs together
                flowerStall(w, w.stand(u + (t == kToRight ? 1.55f : -1.55f), kFoot, v, t), stalls[n], 300u + (uint32_t)n);
                ++n;
            }
    fountain(w, 15, kCross);
    sit(w, w.stand(15, kFoot, kCross - 2.0f, kToFront), 0, 0, "Throw a coin in. Ask for rain on a Monday");
    for (float u : { 5.0f, 15.0f, 25.0f })
        for (float v : { 6.6f, 17.6f }) {
            hanging(w, u - 1.2f, v, 3.3f, (uint32_t)(u + v));
            hanging(w, u + 1.2f, v + 1.6f, 3.0f, (uint32_t)(u * 3 + v));
        }
    // The roof: iron columns with leaves where they meet the trusses, glass between (painted light), lamps on strings.
    for (float u : { 7.0f, 23.0f })
        for (float v : { 1.9f, kCross, 18.2f }) {
            post(w, u, kFoot, kHigh, v, .13f, Post::Iron, kIronG);
            for (int i = 0; i < 4; ++i) {
                const float a = HALF_PI * (float)i;
                const Vec3 d = w.s.plan.r * std::cos(a) + w.s.plan.in * std::sin(a), o = w.h.at(u, kHigh - 1.5f, v);
                beam(w.h.form(u, v).of(K::Metal), o, o + d * .9f + kUp * 1.3f, .035f, kIronG);
                for (float e : { .35f, .7f }) frond(w.h.form(u, v).of(K::Metal), o + (d * .9f + kUp * 1.3f) * e, d, .28f, kIronG * 1.5f);
            }
        }
    for (float v : { 1.9f, 5.8f, kCross, 13.9f, 18.2f }) joist(w, .4f, v, 29.6f, v, kHigh, .8f, kIronG * 1.2f);
    for (int k = 0; k < 4; ++k) {
        const float v = 3.8f + 4.0f * (float)k + (k > 1 ? .2f : 0.0f);
        for (int i = 0; i < 9; ++i) {
            const float u = 2.2f + 3.2f * (float)i;
            facing(w.h.form(u, v).glow, kUp * -1, w.h.at(u - 1.35f, kHigh - .02f, v - 1.3f), w.h.at(u + 1.35f, kHigh - .02f, v - 1.3f),
                   w.h.at(u + 1.35f, kHigh - .02f, v + 1.3f), w.h.at(u - 1.35f, kHigh - .02f, v + 1.3f), kDay * .55f);
        }
    }
    for (float u : { 5.2f, 15.0f, 24.8f }) stringLights(w, w.h.at(u, 5.4f, 1.0f), w.h.at(u, 5.4f, 21.2f), .7f, 14, kWarm);
    for (float u : { 5.2f, 15.0f, 24.8f }) for (float v : { 4.2f, 11.4f, 18.4f }) w.h.lamp(w.h.at(u, 4.4f, v), 110, 11);
    {   // coffee for people who start work at two in the morning; the porter's table; the scales
        const Face c = w.stand(5.0f, kFoot, 19.4f, kToFront);
        barCounter(w, c, -1.6f, 1.6f, { 1.08f, .6f, kOak * 1.2f, kZinc, kIronG * 1.6f, 0, 0, .7f, false }, "pouring coffee without being asked");
        serve(w, c, .2f, .85f, NyUse::Shop, 3, "Petal Hall Coffee");
        w.person(c, -.9f, 1.2f, Act::Stand, "a porter, asleep on his feet", true);
        const Face p = w.stand(24.6f, kFoot, 19.2f, kToFront);
        buffet(w, p, -1.6f, 1.6f, .95f, .75f, K::Wood, kOak, kZinc, 4);
        Dice g(41);
        for (int i = 0; i < 4; ++i) {
            const Vec3 o = p.at(-1.2f + .55f * (float)i, 1.0f, -.35f);
            rod(w.of3(o, K::Plaster), o - p.n * .2f + kUp * .07f, o + p.n * .1f + kUp * .07f, .07f, .11f, i & 1 ? kPaper : kBlush, 9);
            for (int k = 0; k < 6; ++k)
                ball(w.of3(o, K::Plaster),
                     o + p.n * (.12f + .02f * (float)(k % 2)) + p.r * (.07f * std::cos(1.05f * (float)k)) +
                         kUp * (.08f + .06f * std::sin(1.05f * (float)k)),
                     Vec3(.034f, .034f, .034f), kHues[(i * 3 + k / 3) % 8], 3, 6);
        }
        const Vec3 o = p.at(1.15f, .95f, -.35f);
        lathe(w.of3(o, K::Metal), o, { { .16f, 0 }, { .14f, .05f }, { .05f, .08f }, { .04f, .30f }, { .22f, .34f }, { .24f, .38f }, { 0, .36f } },
              kBrass, 13);
        w.person(p, .4f, -1.1f, Act::Work, "tying ribbon with her teeth");
        serve(w, p, -.4f, .85f, NyUse::Shop, 14, "Petal Hall Bouquets");
        serve(w, p, .9f, .85f, NyUse::Work, kParcels, "Carry these across town. Do not breathe on them");
    }
    look(w, w.stand(12.0f, kFoot, 11.8f, kToLeft), 0, 0, "The names are longer than the flowers");
    for (int i = 0; i < 5; ++i)
        crates(w, w.stand(10.0f + 2.4f * (float)i + (i > 2 ? 1.6f : 0.0f), kFoot, 21.2f, kToFront), 0, 0, 1, 1 + i % 3, kCard, 60u + (uint32_t)i);
    static const char* const who[8] = { "choosing for somebody who will not notice",
                                        "smelling every rose in order",
                                        "sneezing",
                                        "an apprentice with forty stems in his arms",
                                        "haggling over a daisy",
                                        "buying one tulip, asking for a receipt",
                                        "waiting with a wet umbrella",
                                        "painting the stall in water colours" };
    const float at[8][3] = { { 5.4f, 5.2f, kToLeft },   { 6.4f, 13.8f, kToRight }, { 13.2f, 4.0f, kToLeft }, { 16.4f, 15.0f, kToRight },
                             { 16.8f, 5.6f, kToRight }, { 24.4f, 9.4f, kToRight }, { 25.0f, 4.2f, kToLeft }, { 12.6f, 11.9f, kToRight } };
    for (int i = 0; i < 8; ++i) w.person(at[i][0], kFoot, at[i][1], at[i][2], i == 3 ? Act::Work : Act::Look, who[i]);
    signOver(w, w.wallOf(room, 2), w.x(room, 2, 15.0f), 4.3f, .42f, "BUY THEM BEFORE YOU NEED THEM", kIronG, kButter);
}
void coldRoom(VenueHouse& w, int room) {
    const Face b = w.wallOf(room, 2), l = w.wallOf(room, 3);
    Dice g(77);
    for (int row = 0; row < 2; ++row) {
        const Face f = row ? shifted(l, w.x(room, 3, 25.6f), .75f) : shifted(b, w.x(room, 2, 8.2f), .75f);
        const float half = row ? 2.2f : 4.4f;
        for (int k = 0; k < 2; ++k) {
            crate(w.thing(f).of(K::ZincSheet), f, -half, half, .16f + 1.05f * (float)k, .20f + 1.05f * (float)k, -.70f, 0, kZinc, 0);
            for (int i = 0; i < (int)(half * 4.2f); ++i) {
                const Vec3 o = f.at(-half + .25f + .47f * (float)i, .20f + 1.05f * (float)k, -.35f);
                if (std::fabs(-half + .25f + .47f * (float)i) > half - .1f) continue;
                pail(w.h.things.at(o), o, .16f, .24f, kZinc * 1.1f);
                bunch(w.h.things.at(o), o + kUp * .2f, .17f, .42f,
                      k       ? Roses
                      : i % 3 ? Roses
                              : Globes,
                      k ? (i % 2 ? kRose : kWhiteP) : kHues[i % 7], g, 6);
            }
        }
        for (float x : { -half, half })
            for (float d : { -.68f, -.02f }) crate(w.thing(f).of(K::ZincSheet), f, x - .02f, x + .02f, 0, 2.3f, d - .02f, d + .02f, kZinc * .8f, kNoFoot);
        solidOn(w.s, f, -half, half, 0, 2.0f, -.72f, 0, Surface::Metal);
    }
    for (float u : { 5.0f, 10.0f }) { tubes(w, u, 3.6f, 25.0f, 2.4f, true, 75); }
    crate(w.h.form(8, 23).of(K::ZincSheet), w.wallOf(room, 0), w.x(room, 0, 11.6f), w.x(room, 0, 9.4f), 2.4f, 3.1f, .05f, .7f, kZinc * 1.2f, 0);
    trolley(w, w.stand(11.0f, kFoot, 24.6f, kToLeft), kZinc, 1);
    for (int i = 0; i < 3; ++i) crates(w, w.stand(2.4f + 1.3f * (float)i, kFoot, 22.4f, kToBack), 0, 0, 1, 2 + i % 2, kCard, 90u + (uint32_t)i);
    w.person(8.0f, kFoot, 25.4f, kToBack, Act::Work, "wearing two coats, counting six hundred roses");
    look(w, w.stand(6.4f, kFoot, 27.2f, kToBack), 0, 0, "Six hundred roses and one very nervous groom");
}
void wreathRoom(VenueHouse& w, int room) {
    const Face b = w.wallOf(room, 2), r = w.wallOf(room, 1);
    for (int i = 0; i < 7; ++i)
        wreath(w.h.things.at(b.at(w.x(room, 2, 16.2f + 1.85f * (float)i), 0, 0)), shifted(b, 0, .05f), w.x(room, 2, 16.2f + 1.85f * (float)i),
               2.0f + .35f * (float)(i % 2), .42f, kHues[(i * 3) % 8], 500u + (uint32_t)i);
    const Face t = w.stand(21.6f, kFoot, 25.4f, kToFront);
    crate(w.thing(t).of(K::Wood), t, -3.4f, 3.4f, .86f, .94f, -.6f, .6f, kOak * 1.2f, 0);
    for (float x : { -3.2f, 0.0f, 3.2f })
        for (float d : { -.5f, .5f }) crate(w.thing(t).of(K::Wood), t, x - .05f, x + .05f, 0, .86f, d - .05f, d + .05f, kOak, kNoFoot);
    solidOn(w.s, t, -3.4f, 3.4f, 0, .94f, -.6f, .6f);
    Dice g(81);
    for (int i = 0; i < 3; ++i) {
        const Vec3 c = t.at(-2.3f + 2.3f * (float)i, .94f, .1f);
        NyPart& q = w.h.things.at(c);
        for (int k = 0; k < 14; ++k) {
            const float a = .449f * (float)k;
            const Vec3 d = t.r * std::cos(a) + t.n * std::sin(a);
            rod(q.of(K::Grass), c + d * .3f + kUp * .05f, c + (t.r * std::cos(a + .45f) + t.n * std::sin(a + .45f)) * .3f + kUp * .05f, .05f, .05f,
                kLeafA * g.in(.7f, 1.2f), 6);
            if (k < 5 + 4 * i) daisy(q.of(K::Plaster), c + d * .3f + kUp * .12f, kUp, .06f, 7, kHues[(2 * i + k / 5) % 8], kButter);
        }
        w.person(t, -2.3f + 2.3f * (float)i, -.95f, Act::Work,
                 i == 0   ? "wiring moss to a ring"
                 : i == 1 ? "spelling a name in white carnations"
                          : "crying a little, every time");
    }
    for (int i = 0; i < 26; ++i) {
        const Vec3 p = t.at(g.in(-3.6f, 3.6f), .012f, g.in(-1.4f, 1.4f));
        frond(w.of3(p, K::Grass), p, Vec3(g.in(-1, 1), -.6f, g.in(-1, 1)), .12f, kLeafA);
    }
    for (int i = 0; i < 5; ++i) {
        const Vec3 c = r.at(w.x(room, 1, 24.0f + .7f * (float)i), 1.7f, .2f);
        rod(w.of3(c, K::Plaster), c - r.r * .22f, c + r.r * .22f, .11f, .11f, kHues[(i * 3 + 1) % 8], 13);
    }
    for (float u : { 18.4f, 24.8f }) dish(w, u, 3.8f, 25.2f, 105, kIronG * 1.6f, .8f);
    parcels(w, shifted(r, 0, .05f), w.x(room, 1, 29.4f), w.x(room, 1, 27.6f), .6f, 1.5f, 1500);
}
}

void flowerMarket(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::FlowerMarket, out, plan, 771, 17, 36);
    const float W = plan.w, D = plan.deep;
    const int house = w.volume({ 0, W, 0, 8.6f, .4f, D }, K::Brick, kBrickBuff, .5f);
    w.base(house, K::Stone, kLimeDark, .5f);
    Finish hall = finish(kWhitewash, 1.6f, kIronG * 1.7f, Ground::Tiles, kGranite * 1.5f, kGranite * 1.2f);
    hall.dress.skin = K::Brick; hall.dress.crown = 0; hall.dress.trim = kIronG * 1.4f; hall.ceiling = kIronG * 1.8f; hall.grain = .5f;
    Finish cold = finish(kZinc * 1.4f, 0, kZinc, Ground::Tiles, kZinc * 1.2f, kZinc);
    cold.dress.crown = 0;
    Finish shed = finish(Vec3(.60f, .54f, .42f), 1.0f, kIronG * 1.7f, Ground::Boards, kOak, kOak * .85f);
    shed.dress.crown = 0;
    const int a = w.space({ .4f, W - .4f, kFoot, kHigh, .8f, kHallB }, hall, "Petal Hall", .32f, .3f);
    const int c = w.space({ .4f, 13.6f, kFoot, 3.7f, kBackA, D - .4f }, cold, "Petal Hall cold room", .22f, .5f);
    const int d = w.space({ 14.0f, W - .4f, kFoot, 3.9f, kBackA, D - .4f }, shed, "Petal Hall wreaths", .2f, .7f);
    w.entrance(house, a, 0, 13.4f, 16.6f, 3.2f, kIronG * 1.4f);
    for (int i = 0; i < 4; ++i) {
        const float x = 1.6f + 5.9f * (float)i + (i > 1 ? 4.0f : 0.0f);
        w.glass(a, 0, x, x + 4.6f, 1.0f, 5.6f, 4, 4, kIronG * 1.4f);
    }
    w.door(a, 2, 7.0f, 8.6f, 2.4f, kZinc * 1.3f);
    w.door(a, 2, 19.4f, 21.2f, 2.4f, kIronG * 1.6f);
    w.raise();

    // ---- the front: arches of iron over the windows and a fan of glass over the door
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(15, 0, 0));
    for (int i = 0; i < 4; ++i) {
        const float x = 3.9f + 5.9f * (float)i + (i > 1 ? 4.0f : 0.0f);
        awning(w, o, x - 2.4f, x + 2.4f, 5.7f, 1.6f, .7f, i & 1 ? kPeony : kIronG * 1.8f, kPaper, 11);
        const Face p = w.stand(x, 0, .02f, kToFront);
        Dice g(600u + (uint32_t)i);
        for (int k = i ? 0 : 3; k < 8; ++k) {
            if (i == 3 && k > 3) break;
            const Vec3 b = p.at(-1.9f + .54f * (float)k, 0, .12f);
            pail(s, b, .16f, .30f, k % 3 ? kZinc : kPeony);
            bunch(s, b + kUp * .26f, .17f, .40f, (Flower)((i + k) % 6), kHues[(k * 3 + i) % 8], g, 7);
        }
    }
    for (float x : { .4f, 7.0f, 12.75f, 17.25f, 23.0f, W - .4f }) pilasterOn(w, o, x, .35f, .5f, 8.0f, .2f, kLimeDark);
    course(w, o, 0, W, 7.7f, .7f, .5f, kLimeDark);
    {
        const Vec3 c0 = o.at(15, 5.3f, .16f);                       // the sun over the door: rays of iron, and the name along the top
        for (int i = 0; i <= 12; ++i) {
            const float t = PI * (float)i / 12, t1 = PI * (float)(i + 1) / 12;
            const Vec3 e = o.r * std::cos(t) + kUp * std::sin(t), e1 = o.r * std::cos(t1) + kUp * std::sin(t1);
            beam(s.of(K::Metal), c0 + e * .3f, c0 + e * 1.65f, .025f, kIronG * 1.5f);
            if (i < 12) {
                beam(s.of(K::Metal), c0 + e * 1.65f, c0 + e1 * 1.65f, .05f, kIronG * 1.5f);
                facing(s.glow, o.n, c0 + e * .35f - o.n * .03f, c0 + e * 1.6f - o.n * .03f, c0 + e1 * 1.6f - o.n * .03f, c0 + e1 * .35f - o.n * .03f,
                       i & 1 ? kButter * .9f : kBlush * .9f);
            }
        }
        crate(s.of(K::Metal), o, 9.6f, 20.4f, 8.45f, 10.0f, -.1f, .12f, kIronG, 0);
        named(s.glow, o, 15, 8.75f, .95f, 10.0f, "PETAL HALL", .13f, kNeonGold);
    }
    for (float x : { 10.6f, 19.4f }) w.s.lamp(o.at(x, 3.4f, 1.0f), 70, 8);
    w.person(o, 11.6f, 1.3f, Act::Stand, "a barrow boy whistling at the wrong time");
    w.person(o, 4.4f, 1.6f, Act::Look, "choosing from the pails outside, where it is cheaper", true);
    w.person(o, 25.6f, 1.6f, Act::Look, "pretending to be lost near the lilies", true);
    hallOfFlowers(w, a);
    coldRoom(w, c);
    wreathRoom(w, d);
    w.label("Petal Hall Flower Market", 15, 15);
}

void flowerMarketMoves(VenueMoves& m) {
    int wing[4], blade_, drop_, jet, needle;
    const Vec3 dye[4] = { kTanger * 1.2f, kButter * 1.2f, kSky * 1.4f, kWhiteP };
    for (int i = 0; i < 4; ++i) {                                  // one wing pair half, to be tilted; the other is the same turned round
        NyPart q;
        for (float s : { 1.0f, -1.0f }) {
            facing(q.of(K::Plaster), kUp * s, Vec3(0, .001f * s, -.020f), Vec3(.052f, .001f * s, -.048f), Vec3(.060f, .001f * s, -.020f),
                   Vec3(0, .001f * s, .004f), dye[i]);
            facing(q.of(K::Plaster), kUp * s, Vec3(0, .001f * s, .002f), Vec3(.050f, .001f * s, .002f), Vec3(.034f, .001f * s, .036f),
                   Vec3(0, .001f * s, .018f), dye[i] * .8f);
        }
        rod(q.of(K::Plaster), Vec3(0, 0, -.03f), Vec3(0, 0, .03f), .004f, .005f, kBlack, 5);
        wing[i] = m.add(std::move(q), 14);
    }
    {
        NyPart q;
        for (int i = 0; i < 4; ++i) {
            const float a = HALF_PI * (float)i;
            const Vec3 d(std::cos(a), 0, std::sin(a)), s(-d.z, 0, d.x);
            block(q.of(K::Wood), d * .72f, d * .52f, normalize(kUp * 1 + s * .18f) * .008f, normalize(s - kUp * .18f) * .075f, kOak * 1.3f);
        }
        lathe(q.of(K::Metal), Vec3(0, -.08f, 0), { { 0, 0 }, { .13f, .03f }, { .15f, .12f }, { .05f, .20f }, { .02f, .22f }, { .02f, .95f } },
              kIronG * 1.4f, 11);
        blade_ = m.add(std::move(q), 34);
    }
    { NyPart q; ball(q.glow, Vec3(), Vec3(.016f, .024f, .016f), Vec3(.42f, .60f, .66f), 3, 5); drop_ = m.add(std::move(q), 16, true); }
    {
        NyPart q;
        lathe(q.glow, Vec3(), { { .05f, 0 }, { .03f, .30f }, { .05f, .42f }, { .11f, .38f }, { .12f, .30f } }, Vec3(.34f, .52f, .58f), 9);
        jet = m.add(std::move(q), 24, true);
    }
    {
        NyPart q;
        rod(q.of(K::Plaster), Vec3(0, 0, .02f), Vec3(), .13f, .13f, kPaper, 14);
        beam(q.of(K::Plaster), Vec3(0, 0, -.006f), Vec3(0, .11f, -.006f), .005f, kRed);
        needle = m.add(std::move(q), 10);
    }
    m.each([=](VenueNow& n) {
        for (float u : { 5.2f, 15.0f, 24.8f }) for (float v : { 7.7f, 16.0f }) n.at(blade_, u, kHigh - .95f, v, 2.1f * n.t + u);
        n.at(jet, 15, kFoot + 1.86f, kCross, 0, .9f + .12f * std::sin(5 * n.t) + .06f * std::sin(11 * n.t));
        for (int i = 0; i < 28; ++i) {                             // threads of water off the bowl
            const float a = TWO_PI * (float)(i / 4) / 7 + .2f, p = frac(1.5f * n.t + .25f * (float)(i % 4) + .13f * (float)(i / 4)),
                        r = .70f + .16f * p;
            n.at(drop_, 15 + r * std::cos(a), kFoot + 1.33f - .86f * p * p, kCross + r * std::sin(a), 0, 1.0f + p);
        }
        n.spun(needle, 23.45f, kFoot + 1.52f, 19.40f, 2, .5f * std::sin(.6f * n.t) * std::sin(1.7f * n.t), 0, .8f);
        for (int i = 0; i < 16; ++i) {                             // butterflies that came in with the lilies: wander, rest, wander
            const float seat = (float)(i % 4), k = .16f + .07f * spread((uint32_t)i), t = n.t * k + 9.7f * (float)i;
            const float bu = (i % 2 ? 9.6f : 20.4f) + 2.0f * (spread((uint32_t)i + 40) - .5f), bv = (i % 4 < 2 ? 4.6f : 14.6f) + seat * .3f;
            const float rest = ease((std::sin(.21f * n.t + 2.3f * (float)i) - .35f) / .3f), go = 1 - rest;
            const float u = bu + go * 2.6f * std::sin(2.1f * t), v = bv + go * 2.2f * std::sin(1.3f * t + 1),
                        y = kFoot + 1.55f + go * (.5f + .45f * std::sin(5.3f * t) + .12f * std::sin(17 * t));
            const float yaw = std::atan2(2.1f * std::cos(2.1f * t), 1.3f * std::cos(1.3f * t + 1)),
                        flap = go > .2f ? 1.1f * std::sin(24 * n.t + (float)i) : .9f + .35f * std::sin(2 * n.t);
            n.spun(wing[i % 4], u, y, v, 2, flap, yaw); n.spun(wing[i % 4], u, y, v, 2, -flap, yaw + PI);
        }
    });
}

} } // namespace pm::nyven
