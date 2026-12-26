// KingsInGarden.cpp - the Dogwood Street garden: a lot where a house fell down in the
// fifties, twenty beds each kept by somebody with opinions, a glasshouse, bees, hens, a
// shelter with a domino table, and a gate that is open whenever anyone is in.
#include "KingsInYards.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
void hive(House& w, const Face& f, const Vec3& paint) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Wood);
    for (float x : { -.2f, .2f }) crate(m, f, x - .04f, x + .04f, 0, .32f, -.24f, .24f, kOldWood, kNoFoot);
    for (int i = 0; i < 3; ++i) {
        crate(m, f, -.28f, .28f, .32f + .25f * (float)i, .56f + .25f * (float)i, -.30f, .30f, paint * (i & 1 ? .88f : 1.0f), 0);
        crate(m, f, -.09f, .09f, .46f + .25f * (float)i, .49f + .25f * (float)i, .30f, .315f, kOldWood, 0);
    }
    crate(m, f, -.32f, .32f, 1.07f, 1.14f, -.34f, .34f, kSteel, 0);
    crate(m, f, -.2f, .2f, .34f, .37f, .30f, .42f, paint, 0);
    solidOn(w.s, f, -.32f, .32f, 0, 1.14f, -.34f, .34f, Surface::Wood);
    for (int i = 0; i < 7; ++i)
        ball(w.small.at(f.o).of(K::Plaster), f.at(w.g.in(-.4f, .4f), w.g.in(.4f, 1.6f), w.g.in(.4f, 1.0f)), Vec3(.011f, .009f, .014f),
            i & 1 ? kYellow : kBlack, 3, 5);
}
void nameStake(House& w, float u, float v, const char* who) {
    const Face f = w.free(u, v, kToFront);
    NyPart& q = w.small.at(f.o);
    beam(q.of(K::Softwood), f.o, f.at(0, .62f, 0), .014f, kPine);
    crate(q.of(K::Wood), f, -.27f, .27f, .50f, .70f, .01f, .03f, kFoam, 0);
    written(q.of(K::Moulded), f, 0, .555f, .09f, .48f, who, .035f, kNavy);
}
void scarecrow(House& w, const Face& f) {    // in somebody's old doorman's coat
    NyPart& q = w.thing(f);
    beam(q.of(K::Planks), f.o, f.at(0, 1.95f, 0), .03f, kOldWood);
    beam(q.of(K::Planks), f.at(-.75f, 1.42f, 0), f.at(.75f, 1.42f, 0), .025f, kOldWood);
    Mesh& m = q.of(K::Plaster);
    lathe(m, f.at(0, .72f, 0), { { .30f, 0 }, { .22f, .40f }, { .24f, .72f }, { .08f, .80f } }, kOxblood * 1.5f, 9);
    for (float s : { -1.0f, 1.0f }) {
        rod(m, f.at(.18f * s, 1.42f, 0), f.at(.66f * s, 1.38f, 0), .10f, .085f, kOxblood * 1.5f, 7);
        for (int i = 0; i < 4; ++i)
            beam(m, f.at(.66f * s, 1.38f, 0), f.at((.80f + .02f * (float)i) * s, 1.32f + .05f * (float)i, .04f * (float)(i - 1)), .007f, kMustard);
    }
    for (int i = 0; i < 4; ++i) ball(m, f.at(0, .92f + .14f * (float)i, .245f), Vec3(.02f, .02f, .012f), kGold, 3, 6);
    ball(m, f.at(0, 1.72f, 0), Vec3(.17f, .19f, .17f), kLinen, 6, 10);
    for (float s : { -.06f, .06f }) {
        beam(m, f.at(s - .02f, 1.73f, .17f), f.at(s + .02f, 1.77f, .165f), .008f, kBlack);
        beam(m, f.at(s + .02f, 1.73f, .17f), f.at(s - .02f, 1.77f, .165f), .008f, kBlack);
    }
    lathe(m, f.at(0, 1.84f, 0), { { .26f, 0 }, { .15f, .02f }, { .14f, .16f }, { 0, .18f } }, kNavy * 1.6f, 10);
    solidOn(w.s, f, -.12f, .12f, 0, 1.9f, -.12f, .12f, Surface::Wood);
}
void glasshouse(House& w, float u0, float u1, float v0, float v1) {    // made of old windows; one walks through it
    Mesh& m = w.h.form(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::Wood);
    const float e = 2.05f, r = 2.9f, c = .5f * (u0 + u1);
    const int n = 5;
    const Vec3 col = kFoam;
    for (int s = 0; s < 2; ++s) {
        const float u = s ? u1 : u0;
        w.s.box(m, u - .06f, u + .06f, 0, .62f, v0, v1, kBrick);
        w.s.solid(u - .06f, u + .06f, 0, e, v0, v1, Surface::Glass);
        for (int i = 0; i <= n; ++i) {
            const float z = lerpf(v0, v1, (float)i / (float)n);
            beam(m, w.h.at(u, .62f, z), w.h.at(u, e, z), .03f, col);
            beam(m, w.h.at(u, e, z), w.h.at(c, r, z), .03f, col);
        }
        for (float y : { 1.35f, e }) beam(m, w.h.at(u, y, v0), w.h.at(u, y, v1), .025f, col);
        beam(m, w.h.at(.5f * (u + c), .5f * (e + r), v0), w.h.at(.5f * (u + c), .5f * (e + r), v1), .02f, col);
    }
    beam(m, w.h.at(c, r, v0), w.h.at(c, r, v1), .035f, col);
    for (float v : { v0, v1 })
        for (float s : { -1.0f, 1.0f }) {
            const float a = c + s * .65f, b = s < 0 ? u0 : u1;
            w.s.box(m, std::min(a, b), std::max(a, b), 0, .62f, v - .05f, v + .05f, kBrick);
            w.s.solid(std::min(a, b), std::max(a, b), 0, 2.3f, v - .05f, v + .05f, Surface::Glass);
            beam(m, w.h.at(a, .62f, v), w.h.at(a, 2.55f, v), .035f, col);
            beam(m, w.h.at(a, 1.35f, v), w.h.at(b, 1.35f, v), .02f, col);
        }
    for (float v : { v0, v1 }) beam(m, w.h.at(c - .65f, 2.3f, v), w.h.at(c + .65f, 2.3f, v), .03f, col);
    for (float s : { -1.0f, 1.0f }) {    // staging with pots, a vine under the ridge
        const float a = c + s * .68f, b = s < 0 ? u0 + .08f : u1 - .08f;
        w.s.box(m, std::min(a, b), std::max(a, b), .78f, .84f, v0 + .3f, v1 - .3f, kPine * .8f);
        w.s.solid(std::min(a, b), std::max(a, b), .3f, .84f, v0 + .3f, v1 - .3f, Surface::Wood);
        for (int i = 0; i < 9; ++i)
            for (int j = 0; j < 2; ++j) {
                const Vec3 o = w.h.at(lerpf(a, b, .28f + .44f * (float)j), .84f, lerpf(v0 + .5f, v1 - .5f, (float)i / 8.0f));
                NyPart& q = w.small.at(o);
                rod(q.of(K::Brick), o, o + kUp * .13f, .055f, .07f, Vec3(.46f, .20f, .11f), 8);
                const int k = (i * 3 + j) % 4;
                for (int l = 0; l < 4; ++l)
                    leafAt(q.of(K::Grass),
                        o + Vec3(.05f * std::cos(1.7f * (float)l), .17f + .05f * (float)(l * k % 5), .05f * std::sin(1.7f * (float)l)),
                        normalize(kUp + Vec3(std::cos(1.7f * (float)l), 0, std::sin(1.7f * (float)l)) * .7f), .06f, 1.7f * (float)l,
                        kLeaf * (.8f + .1f * (float)k));
                if (!k) ball(q.of(K::Plaster), o + kUp * .34f, Vec3(.05f, .05f, .05f), kCloths[(i + j) % 6] * 1.3f, 4, 7);
            }
    }
    for (int i = 0; i < 26; ++i) {
        const float z = lerpf(v0 + .3f, v1 - .3f, (float)i / 25.0f);
        const Vec3 o = w.h.at(c + .4f * std::sin(2.3f * (float)i), 2.52f - .08f * (float)(i % 3), z);
        leafAt(w.small.at(o).of(K::Grass), o, kUp * -1.0f, .11f, (float)i, kLeaf * .9f);
        if (i % 4 == 0)
            for (int g = 0; g < 7; ++g)
                ball(w.small.at(o).of(K::Plaster),
                    o - kUp * (.08f + .035f * (float)g) + Vec3(.03f * std::cos(2.2f * (float)g), 0, .03f * std::sin(2.2f * (float)g)),
                    Vec3(.025f, .025f, .025f), Vec3(.20f, .05f, .22f), 3, 6);
    }
}
}

void gardens(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Garden);
    const float W = plan.w, D = 43.2f;
    w.ground(K::Grass, .2f, W - .2f, .6f, D, kLeaf * .92f, .026f);
    // The fence is what was there: iron in front, doors and boards elsewhere; an arch with letters over the gate.
    fence(w, .2f, .4f, W - .2f, .4f, 1.7f, Fence::Iron, kBottle * 1.6f, 9.0f, 11.6f);
    fence(w, .2f, .5f, .2f, D, 2.2f, Fence::Boards, kOldWood * 1.3f);
    fence(w, W - .2f, .5f, W - .2f, D, 2.2f, Fence::Link, kSteel);
    fence(w, .2f, D, W - .2f, D, 2.2f, Fence::Boards, kOldWood * 1.5f);
    {
        const float a = 9.1f, b = 11.9f;
        const Face f = w.free(.5f * (a + b), .4f, kToFront);
        Mesh& m = w.h.form(10.5f, .4f).of(K::Metal);
        for (float x : { -1.45f, 1.45f })
            for (float d : { -.2f, .2f }) { rod(m, f.at(x, 0, d), f.at(x, 2.5f, d), .03f, .03f, kBottle * 1.6f, 6); }
        for (int i = 0; i < 12; ++i)
            for (float d : { -.2f, .2f }) {
                const float p = PI * (float)i / 12.0f, q = PI * (float)(i + 1) / 12.0f;
                rod(m, f.at(1.45f * std::cos(p), 2.5f + .9f * std::sin(p), d), f.at(1.45f * std::cos(q), 2.5f + .9f * std::sin(q), d), .028f, .028f,
                    kBottle * 1.6f, 6);
                if (d < 0)
                    beam(m, f.at(1.45f * std::cos(p), 2.5f + .9f * std::sin(p), -.2f), f.at(1.45f * std::cos(p), 2.5f + .9f * std::sin(p), .2f),
                        .014f, kBottle * 1.6f);
            }
        for (int i = 0; i < 46; ++i) {
            const float p = PI * w.g.f(), e = w.g.in(.86f, 1.1f);
            const Vec3 o = f.at(1.5f * e * std::cos(p), 2.45f + .95f * e * std::sin(p), w.g.in(-.28f, .28f));
            leafAt(w.small.at(o).of(K::Grass), o, w.g.chance(.5f) ? f.n : f.n * -1.0f, .11f, (float)i, kLeaf);
            if (i % 3 == 0) ball(w.small.at(o).of(K::Moulded), o + f.n * .08f, Vec3(.06f, .06f, .05f), kRed * 1.2f, 4, 7);
        }
        const Face s = w.free(15.4f, .30f, kToFront);
        NyPart& p = w.thing(s);
        crate(p.of(K::Wood), s, -2.5f, 2.5f, 1.15f, 2.05f, .03f, .08f, kFoam, 0);
        written(p.of(K::Plaster), s, 0, 1.62f, .28f, 4.6f, "DOGWOOD STREET GARDEN", .086f, kBottle * 1.8f);
        written(p.of(K::Moulded), s, 0, 1.28f, .19f, 4.6f, "COME IN AND BRING A SPADE", .086f, kRed);
    }
    // Paths of brick and cinder: one down the middle, two across.
    for (int i = 0; i < 40; ++i)
        for (int j = 0; j < 4; ++j)
            flat(w.h, w.h.form(10.4f, 1.0f + (float)i).of(K::Brick), 9.7f + .43f * (float)j, 10.09f + .43f * (float)j, .8f + 1.05f * (float)i,
                1.8f + 1.05f * (float)i, .034f + .002f * (float)((i + j) % 2), true, kBrick * w.g.in(.75f, 1.2f));
    for (float z : { 11.6f, 24.2f }) w.ground(K::Pavement, .6f, W - .6f, z, z + 1.5f, kSlate * 2.2f, .040f);
    // Beds with the names on them. No two alike, no two of the same mind.
    static const char* const who[12] = { "ODESSA", "MR LIU", "BIG TONY", "THE TWINS", "CARMEN", "PASTOR", "ROOM 2", "OLD PETE", "SHIRLEY", "KEEP OFF",
        "NOBODY", "IDA" };
    static const Crop crop[12] = { Crop::Cabbage, Crop::Beans, Crop::Tomatoes, Crop::Pumpkins, Crop::Herbs, Crop::Corn, Crop::Carrots, Crop::Lettuce,
        Crop::Flowers, Crop::Tomatoes, Crop::Sunflowers, Crop::Beans };
    for (int i = 0; i < 12; ++i) {
        const int col = i % 2, row = i / 2;
        const float u0 = col ? 12.6f + .4f * (float)(row % 2) : 1.6f, u1 = u0 + (col ? 6.6f : 6.7f) - .5f * (float)(row % 2),
                    v0 = (row < 3 ? 2.2f : 14.4f) + 3.15f * (float)(row % 3), v1 = v0 + 1.9f;
        bedOf(w, u0, u1, v0, v1, .22f + .08f * (float)(i % 3), crop[i], i % 3 ? kOldWood * 1.2f : kBrick);
        nameStake(w, col ? u0 - .32f : u1 + .32f, v0 + .3f, who[i]);
    }
    {
        struct G {
            float u, v, t;
            Act a;
            const char* s;
        };
        static const G g[10] = { { 5.0f, 4.65f, kToFront, Act::Work, "talks to the cabbages in a stern voice" },
            { 14.9f, 4.65f, kToBack, Act::Work, "ties up a bean with a stocking" },
            { 6.6f, 7.9f, kToFront, Act::Work, "holds a tomato like a newborn" },
            { 17.4f, 7.8f, kToFront, Act::Stand, "gives advice nobody asked for" },
            { 3.0f, 16.85f, kToBack, Act::Work, "digs, stops, tells the story of the eel" },
            { 14.4f, 16.9f, kToFront, Act::Work, "counts carrots by the ears" },
            { 9.2f, 12.4f, kToRight, Act::Stand, "has too many courgettes, please take one" },
            { 11.0f, 12.3f, kToLeft, Act::Look, "hides from the courgettes" }, { 10.3f, 20.4f, kToBack, Act::Stand, "leads a tour of one" },
            { 17.0f, 20.0f, kToFront, Act::Work, "weeds the flowers, keeps the weeds" } };
        for (const G& p : g) w.person(w.free(p.u, p.v, p.t, p.v > 11.6f && p.v < 13.1f ? .04f : .03f), 0, 0, p.a, p.s, true);
    }
    serve(w, w.free(4.6f, 11.0f, kToFront, .03f), 0, 0, NyUse::Work, kFinds, "Weed a row for a bag of beans");
    look(w, w.free(8.9f, 24.9f, kToLeft, .04f), 0, 0, "NOBODY has the best sunflowers");
    scarecrow(w, w.free(11.8f, 9.9f, kToFront));
    barrow(w, w.free(8.9f, 6.4f, kToBack), kBottle * 2.0f);
    tools(w, w.free(.35f, 21.8f, kToRight), 0, 5);
    // The tap and its barrels, a sprinkler on a stick.
    {
        const Vec3 o = w.h.at(8.8f, 0, 13.6f);
        NyPart& q = w.h.things.at(o);
        rod(q.of(K::Brushed), o, o + kUp * .95f, .025f, .025f, kSteel, 6);
        beam(q.of(K::Bronze), o + kUp * .92f, o + kUp * .92f + plan.in * .14f, .018f, kBrass);
        lathe(q.of(K::Brushed), o + plan.in * .18f, { { .15f, 0 }, { .19f, .28f }, { .17f, .28f }, { 0, .05f } }, kSteel, 10);
        w.moves(Mv::Drip, facingTo(o + kUp * .9f + plan.in * .15f, plan.in), .62f);
        barrel(w, w.free(8.4f, 21.9f, kToFront), .34f, .95f, kSkyBlue);
        w.moves(Mv::Sprinkler, w.free(15.4f, 19.35f, kToFront, .6f), 1.7f);
        beam(w.h.things.at(o).of(K::Brushed), w.h.at(15.4f, 0, 19.35f), w.h.at(15.4f, .6f, 19.35f), .015f, kSteel);
    }
    // The back third: glasshouse, hens, bees, the shelter where the dominoes are.
    glasshouse(w, 1.4f, 5.2f, 27.4f, 33.6f);
    w.person(w.free(3.3f, 30.0f, kToLeft, .03f), 0, 0, Act::Work, "pinches out side shoots, forgives no one", true);
    look(w, w.free(3.3f, 32.0f, kToLeft, .03f), 0, 0, "Grapes, from a cutting in a coat pocket");
    {
        fence(w, 14.0f, 35.4f, W - .5f, 35.4f, 1.5f, Fence::Link, kSteel, .5f, 1.9f);
        fence(w, 14.0f, 35.4f, 14.0f, D - .1f, 1.5f, Fence::Link, kSteel);
        w.ground(K::Grass, 14.1f, W - .4f, 35.5f, D - .1f, Vec3(.85f, .56f, .40f), .032f);
        shed(w, w.free(18.6f, 40.6f, kToFront), 2.6f, 1.9f, kRed * .7f, kSlate * 2.0f);
        w.moves(Mv::Hen, w.free(16.8f, 37.8f, kToFront, .032f), 1.05f, 6, 1.7f);
        w.person(w.free(15.3f, 37.2f, kToRight, .032f), 0, 0, Act::Work, "scatters corn, names names", true);
        NyPart& q = w.h.things.at(w.h.at(16.0f, 0, 41.6f));
        const Face t = w.free(16.0f, 41.6f, kToFront);
        crate(q.of(K::Planks), t, -.6f, .6f, 0, .14f, -.15f, .15f, kOldWood, kNoFoot);
        serve(w, w.free(17.4f, 37.0f, kToBack, .032f), 0, 0, NyUse::Work, kFinds, "Look for eggs");
    }
    for (int i = 0; i < 3; ++i) hive(w, w.free(2.4f + 1.3f * (float)i, 41.4f, kToFront), i == 1 ? kSkyBlue * 1.3f : i ? kYellow : kFoam);
    w.person(w.free(5.9f, 40.2f, kToBack, .03f), 0, 0, Act::Look, "hums back at them", true);
    bedOf(w, 1.0f, 6.6f, 36.6f, 38.2f, .2f, Crop::Flowers);
    // The shelter: four posts and a tin roof, a table that has been slapped forty years.
    {
        const float u0 = 7.6f, u1 = 13.2f, v0 = 27.6f, v1 = 32.8f;
        w.ground(K::Planks, u0, u1, v0, v1, kOldWood * 1.6f, .045f);
        w.s.solid(u0, u1, -.05f, .045f, v0, v1, Surface::Wood);
        Mesh& m = w.h.form(10.4f, 30).of(K::Wood);
        for (float u : { u0 + .12f, u1 - .12f })
            for (float v : { v0 + .12f, v1 - .12f }) {
                w.s.box(m, u - .08f, u + .08f, 0, 2.6f, v - .08f, v + .08f, kOldWood * 1.4f);
                w.s.solid(u - .08f, u + .08f, 0, 2.6f, v - .08f, v + .08f, Surface::Wood);
            }
        for (float v : { v0 + .12f, v1 - .12f }) beam(m, w.h.at(u0, 2.6f, v), w.h.at(u1, 2.6f, v), .08f, kOldWood * 1.4f);
        Mesh& t = w.h.form(10.4f, 30).of(K::Metal);
        for (int i = 0; i < 14; ++i) {
            const float a = u0 - .3f + (u1 - u0 + .6f) * (float)i / 14.0f, b = u0 - .3f + (u1 - u0 + .6f) * (float)(i + 1) / 14.0f, c = .5f * (a + b);
            for (float s : { 1.0f, -1.0f }) {
                facing(t, kUp * s, w.h.at(a, 2.72f + .004f * s, v0 - .4f), w.h.at(c, 2.80f + .004f * s, v0 - .4f),
                    w.h.at(c, 3.25f + .004f * s, v1 + .4f), w.h.at(a, 3.17f + .004f * s, v1 + .4f), kRust * (i % 3 ? 1.5f : 1.1f));
                facing(t, kUp * s, w.h.at(c, 2.80f + .004f * s, v0 - .4f), w.h.at(b, 2.72f + .004f * s, v0 - .4f),
                    w.h.at(b, 3.17f + .004f * s, v1 + .4f), w.h.at(c, 3.25f + .004f * s, v1 + .4f), kRust * (i % 3 ? 1.35f : 1.0f));
            }
        }
        const Face d = w.free(10.4f, 30.2f, kToFront, .045f);
        squareTable(w, d, 1.0f, 1.0f, kBottle * 1.6f, 0);
        NyPart& q = w.thing(d);
        for (int i = 0; i < 13; ++i) {
            const float x = -.36f + .115f * (float)(i % 7), z = i < 7 ? .02f + .03f * (float)(i % 2) : -.20f - .02f * (float)(i % 3);
            crate(q.of(K::Paper), d, x - .045f, x + .045f, .755f, .772f, z - .022f, z + .022f, kPaper, 0);
            for (float e : { -.022f, .022f }) crate(q.of(K::Moulded), d, x + e - .006f, x + e + .006f, .772f, .776f, z - .006f, z + .006f, kBlack, 0);
        }
        static const char* const g[4] = { "slaps down the double six", "saw that coming since Tuesday", "keeps the tally on the post", nullptr };
        const float a4[4][3] = { { 0, -.85f, kToBack }, { .85f, 0, kToLeft }, { 0, .85f, kToFront }, { -.85f, 0, kToRight } };
        for (int i = 0; i < 4; ++i) {
            const Face c = w.free(10.4f + a4[i][0], 30.2f + a4[i][1], a4[i][2], .045f);
            chair(w.thing(c), c, Seat::Slat, kCloths[i]);
            if (g[i]) w.person(c, 0, 0, Act::Sit, g[i], true);
            else sit(w, c, 0, 0, "The fourth hand at dominoes");
        }
        stringLights(w, { u0 + .2f, 2.5f, v0 + .15f }, { u1 - .2f, 2.5f, v1 - .15f }, .25f, 10);
        w.s.out.lamps.push_back({ w.h.at(10.4f, 2.3f, 30.2f), kWarm, 60, 8, 0, 0 });
    }
    {
        const Face k = w.free(16.6f, 29.6f, kToFront, .03f);
        squareTable(w, k, 3.0f, .9f, kPine, 7);
        w.person(k, 0, -.9f, Act::Work, "serves callaloo to whoever holds a bowl", true);
        serve(w, k, .6f, .85f, NyUse::Shop, 0, "A bowl of what came up this week");
        grill(w, w.free(18.9f, 32.4f, kToLeft), true);
        w.person(w.free(18.0f, 32.4f, kToRight, .03f), 0, 0, Act::Work, "will not be hurried about corn", true);
    }
    tree(w, 17.8f, 26.3f, 6.5f, 2.7f);
    tree(w, 9.6f, 39.4f, 7.5f, 3.2f);
    {
        const Face b = w.free(9.6f, 37.4f, kToFront, .03f);
        bench(w, b, -1.0f, 1.0f, kOldWood * 1.6f, true);
        sit(w, b, .4f, .22f, "Pete's bench. Pete planted the tree");
        w.person(b, -.5f, .22f, Act::Sit, "shells peas into a hat", true);
    }
    compost(w, w.free(12.6f, 41.6f, kToFront));
    compost(w, w.free(11.2f, 41.6f, kToFront));
    {
        const Face m = w.free(.36f, 7.6f, kToRight);
        NyPart& q = w.h.forms.at(m.o);
        static const Vec3 col[5] = { { .60f, .30f, .06f }, { .50f, .09f, .07f }, { .10f, .32f, .36f }, { .58f, .44f, .08f }, { .30f, .14f, .34f } };
        for (int i = 0; i < 9; ++i) {
            const float x = -5.4f + 1.35f * (float)i;
            const Vec3 c = col[i % 5];
            for (int p = 0; p < 7; ++p) {
                const float a = TWO_PI * (float)p / 7.0f;
                blob(q.of(K::Plaster), m.at(x + .24f * std::cos(a), 1.4f + .24f * std::sin(a), .03f), m.r * (.17f * std::abs(std::cos(a)) + .10f),
                    kUp * (.17f * std::abs(std::sin(a)) + .10f), m.n * .035f, c, 4, 8);
            }
            ball(q.of(K::Moulded), m.at(x, 1.4f, .06f), Vec3(.05f, .14f, .14f), kYellow, 4, 9);
            beam(q.of(K::Plaster), m.at(x, .15f, .03f), m.at(x, 1.1f, .03f), .03f, kLeaf * .6f);
        }
    }
    w.moves(Mv::Flock, w.free(10.0f, 20.0f, kToFront, 19.0f), 11.0f, 9, .3f);
    w.label("Dogwood Street garden", 10.4f, 14);
}
}}    // namespace pm::kingsin
