// What a shop puts behind its glass in December. The panes of the district are flat and
// painted with a room; a scene is a shallow stage set before them: a painted back, a floor,
// a frame of small lamps, and figures between, each a little nearer than the last. The
// maker works from the left end to the right one, so a wide window has more in it, not
// larger things. x along the glass, z out of the shop, y 0 the bottom of the pane.
#include "NySeasonsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
constexpr float kBack = .015f, kDeep = .30f;

struct Stage {
    Kit& k;
    float h, y;                   // half its width, its height
    uint32_t& rng;
    SimpleMeshData& m() const { return k[S::Plaster]; }
};

// Back, floor and frame. The back is lit from below, as such windows are: a paler band
// at the foot is the cheapest way to say so.
void shell(Stage& s, const Vec3& high, const Vec3& low, const Vec3& floor, const Vec3& frame) {
    Kit& k = s.k;
    for (int i = 0; i < 4; ++i) {
        const float a = s.y * (float)i / 4.0f, b = s.y * (float)(i + 1) / 4.0f;
        k.sheet(s.m(), Vec3(0, 0, 1), Vec3(-s.h, a, kBack), Vec3(s.h, a, kBack), Vec3(s.h, b, kBack), Vec3(-s.h, b, kBack),
                lerp(low, high, (float)i / 3.0f));
    }
    k.box(s.m(), 0, .03f, .5f * kDeep, s.h, .03f, .5f * kDeep, floor, nystreet::Top | nystreet::Front | nystreet::Under);
    for (float e : { -1.0f, 1.0f }) k.box(k[S::Wood], e * (s.h - .025f), .5f * s.y, .5f * kDeep, .025f, .5f * s.y, .5f * kDeep, frame);
    k.box(k[S::Wood], 0, s.y - .03f, .5f * kDeep, s.h, .03f, .5f * kDeep, frame, nystreet::Whole);
    std::vector<Vec3> l = { { -s.h + .03f, .08f, kDeep + .012f },
                            { -s.h + .03f, s.y - .03f, kDeep + .012f },
                            { s.h - .03f, s.y - .03f, kDeep + .012f },
                            { s.h - .03f, .08f, kDeep + .012f } };
    bulbs(k, l, .13f, .014f, 0, 0);
}
void hills(Stage& s, float y, float high, float z, const Vec3& col, float every) {
    float x = -s.h, was = y + high * rnd(s.rng);
    while (x < s.h - .01f) {
        const float e = std::min(s.h, x + every), to = y + high * rnd(s.rng);
        s.k.sheet(s.m(), Vec3(0, 0, 1), Vec3(x, .05f, z), Vec3(e, .05f, z), Vec3(e, to, z), Vec3(x, was, z), col);
        x = e; was = to;
    }
}
void drops(Stage& s, int n, float r, const Vec3& col) {            // flakes or stars on threads
    for (int i = 0; i < n; ++i) {
        const Vec3 c(pick(s.rng, -s.h * .93f, s.h * .93f), pick(s.rng, s.y * .55f, s.y * .93f), pick(s.rng, .05f, .27f));
        star(s.k, s.m(), c, r * pick(s.rng, .7f, 1.3f), .32f, 6, .004f, col, rnd(s.rng));
        s.k.pipe(s.m(), c, Vec3(c.x, s.y - .05f, c.z), .0025f, kWhite * .6f, 3);
    }
}

// ---- 0: a town under snow, with a train that goes round it ----
void town(Stage& s) {
    shell(s, Vec3(.03f, .05f, .14f), Vec3(.16f, .20f, .34f), kSnow, Vec3(.28f, .05f, .05f));
    hills(s, .28f, .20f, .035f, Vec3(.34f, .40f, .52f), .22f);
    for (float x = -s.h + .16f; x < s.h - .14f; x += pick(s.rng, .23f, .32f)) {
        const float w = pick(s.rng, .07f, .11f), y = pick(s.rng, .16f, .34f), z = pick(s.rng, .08f, .13f);
        const Vec3 wall = Vec3(.50f, .30f, .16f) * pick(s.rng, .7f, 1.4f);
        Kit& k = s.k;
        if (dice(s.rng, 6) == 0) {                                 // the church has a spire
            k.box(s.m(), x, .06f + .22f, z, .045f, .22f, .045f, kWhite);
            k.lathe(s.m(), x, .50f, z, { { .062f, 0 }, { 0, .26f } }, Vec3(.12f, .20f, .20f), 4);
            k.box(k.glow(), x, .40f, z + .047f, .014f, .028f, .002f, kWarm, nystreet::Front);
            continue;
        }
        k.box(s.m(), x, .06f + .5f * y, z, w, .5f * y, .05f, wall);
        k.sheet(s.m(), Vec3(0, 1, 1), Vec3(x - w - .015f, .055f + y, z + .065f), Vec3(x + w + .015f, .055f + y, z + .065f),
                Vec3(x + w + .015f, .055f + y + .09f, z), Vec3(x - w - .015f, .055f + y + .09f, z), kSnow);
        k.tri(s.m(), Vec3(1, 0, 0), Vec3(x + w, .06f + y, z + .05f), Vec3(x + w, .06f + y, z - .05f), Vec3(x + w, .145f + y, z), wall * .8f);
        k.tri(s.m(), Vec3(-1, 0, 0), Vec3(x - w, .06f + y, z + .05f), Vec3(x - w, .06f + y, z - .05f), Vec3(x - w, .145f + y, z), wall * .8f);
        for (int r = 0; r < (y > .25f ? 2 : 1); ++r)
            for (float e : { -.45f, .45f })
                k.box(k.glow(), x + e * w, .06f + y * (.36f + .36f * (float)r), z + .052f, .017f, .024f, .002f, kWarm, nystreet::Front);
        k.box(s.m(), x + w * .5f, .15f + y, z - .02f, .014f, .05f, .014f, wall * .6f);
    }
    // Rails right along the front, and the train somewhere on them.
    for (float z : { .215f, .245f }) s.k.pipe(s.k[S::Brushed], Vec3(-s.h, .066f, z), Vec3(s.h, .066f, z), .004f, kSteel, 3);
    for (float x = -s.h + .05f; x < s.h; x += .07f) s.k.box(s.k[S::Wood], x, .062f, .23f, .010f, .003f, .028f, kWood, nystreet::Top);
    const float at = pick(s.rng, -s.h * .3f, s.h * .5f);
    static const Vec3 paint[4] = { { .04f, .16f, .08f }, { .50f, .06f, .05f }, { .60f, .42f, .08f }, { .06f, .15f, .36f } };
    for (int i = 0; i < 5; ++i) {
        const float x = at - .165f * (float)i; if (x < -s.h + .12f) break;
        s.k.box(s.m(), x, .115f, .23f, .070f, .030f, .026f, paint[i % 4], nystreet::Whole);
        if (!i) {
            s.k.pipe(s.m(), Vec3(x + .06f, .15f, .23f), Vec3(x - .02f, .15f, .23f), .022f, kDark, 7);
            s.k.box(s.m(), x - .045f, .165f, .23f, .025f, .03f, .026f, paint[1], nystreet::Whole);
            s.k.pipe(s.m(), Vec3(x + .035f, .16f, .23f), Vec3(x + .035f, .205f, .23f), .008f, kDark, 5);
            bulb(s.k, Vec3(x + .076f, .135f, .23f), .010f, kWarm);
        } else
            for (float e : { -.035f, 0.0f, .035f }) s.k.box(s.k.glow(), x + e, .125f, .257f, .012f, .010f, .001f, kWarm, nystreet::Front);
        for (float e : { -.045f, .045f }) s.k.disc(s.m(), Vec3(x + e, .080f, .258f), Vec3(0, 0, 1), .014f, kDark, 7);
    }
    drops(s, (int)(s.h * 5), .030f, kWhite);
}

// ---- 1: a workshop where toys are made ----
void workshop(Stage& s) {
    Kit& k = s.k;
    shell(s, Vec3(.20f, .10f, .045f), Vec3(.42f, .24f, .10f), kWood, Vec3(.05f, .16f, .07f));
    for (int r = 0; r < 2; ++r) {                                  // shelves full of what is finished
        const float y = s.y * (.56f + .22f * (float)r);
        k.box(k[S::Wood], 0, y, .06f, s.h - .05f, .012f, .045f, kWood * .8f, nystreet::Whole);
        for (float x = -s.h + .12f; x < s.h - .09f; x += pick(s.rng, .10f, .17f)) {
            const Vec3 c = kSix[dice(s.rng, 6)];
            switch (dice(s.rng, 5)) {
            case 0: k.ball(s.m(), x, y + .052f, .06f, .040f, .040f, .035f, c, 4, 8); break;
            case 1: { Doll d; d.high = .16f; d.coat = c; d.hat = c * .7f; d.skirt = .24f; doll(k, Vec3(x, y + .012f, .06f), d); break; }
            case 2: k.lathe(s.m(), x, y + .012f, .06f, { { .010f, 0 }, { .040f, .05f }, { .012f, .075f }, { .004f, .10f } }, c, 9); break; // a top
            case 3:
                k.box(s.m(), x, y + .042f, .06f, .045f, .018f, .025f, c, nystreet::Whole);
                k.box(s.m(), x - .01f, y + .072f, .06f, .022f, .014f, .022f, c * .8f, nystreet::Whole);
                for (float e : { -.028f, .028f }) k.disc(s.m(), Vec3(x + e, y + .026f, .087f), Vec3(0, 0, 1), .014f, kDark, 7);
                break;
            default:
                for (int j = 0; j < 3; ++j)
                    k.box(s.m(), x, y + .032f + .036f * (float)j, .06f, .018f, .017f, .018f, kSix[(j + dice(s.rng, 6)) % 6], nystreet::Whole);
                break;
            }
        }
    }
    // The bench, and whoever works at it with a small hammer.
    k.box(k[S::Wood], 0, .33f, .20f, s.h - .12f, .016f, .055f, kWood, nystreet::Whole);
    for (float x = -s.h + .2f; x < s.h - .1f; x += .5f) k.box(k[S::Wood], x, .19f, .20f, .016f, .13f, .04f, kWood * .7f);
    for (float x = -s.h + .28f; x < s.h - .2f; x += .46f) {
        Doll d;
        d.high = .44f;
        d.coat = dice(s.rng, 2) ? Vec3(.05f, .24f, .08f) : kRibbon;
        d.hat = d.coat * 1.2f;
        d.arm[0] = 1.1f;
        d.arm[1] = pick(s.rng, 1.2f, 2.5f);
        doll(k, Vec3(x, .13f, .11f), d);
        k.pipe(k[S::Wood], Vec3(x + .17f, .44f, .18f), Vec3(x + .20f, .52f, .19f), .005f, kWood, 4);
        const Vec3 c = kSix[dice(s.rng, 6)];
        k.box(s.m(), x + .14f, .375f, .21f, .05f, .028f, .03f, c, nystreet::Whole);
    }
    for (float x = -s.h + .3f; x < s.h; x += .55f) {
        k.pipe(k[S::Metal], Vec3(x, s.y - .06f, .2f), Vec3(x, s.y - .26f, .2f), .003f, kDark, 3);
        k.lathe(k[S::Metal], x, s.y - .32f, .2f, { { .06f, 0 }, { .015f, .06f } }, Vec3(.05f, .20f, .10f), 9);
        bulb(k, Vec3(x, s.y - .325f, .2f), .022f, kWarm);
    }
}

// ---- 2: skaters on a mirror ----
void pond(Stage& s) {
    Kit& k = s.k;
    shell(s, Vec3(.10f, .16f, .30f), Vec3(.46f, .42f, .46f), kIceBlue, Vec3(.60f, .61f, .62f));
    hills(s, .22f, .12f, .03f, Vec3(.50f, .54f, .62f), .30f);
    for (float x = -s.h + .12f; x < s.h - .08f; x += pick(s.rng, .14f, .30f)) {
        Fir f;
        f.high = pick(s.rng, .28f, .62f);
        f.wide = f.high * .28f;
        f.tiers = 4;
        f.sides = 6;
        f.snow = .6f;
        f.stem = .1f;
        fir(k, Vec3(x, .06f, .065f), f, s.rng);
    }
    k.box(k[S::Metal], 0, .062f, .20f, s.h - .06f, .003f, .085f, Vec3(.62f, .70f, .78f), nystreet::Top);
    for (float x = -s.h + .24f; x < s.h - .18f; x += pick(s.rng, .30f, .42f)) {
        Doll d;
        d.high = pick(s.rng, .30f, .40f);
        d.coat = kSix[dice(s.rng, 6)];
        d.hat = kSix[dice(s.rng, 6)];
        d.skirt = dice(s.rng, 2) ? .22f : 0.0f;
        d.arm[0] = pick(s.rng, .8f, 1.7f);
        d.arm[1] = pick(s.rng, .8f, 2.3f);
        doll(k, Vec3(x, .066f, pick(s.rng, .16f, .24f)), d, pick(s.rng, -1.2f, 1.2f));
    }
    lie(k, s.m(), { -s.h + .05f, s.h - .05f, .27f, .30f, .06f, .04f, .5f, .12f, .6f, 2 }, s.rng);
    drops(s, (int)(s.h * 7), .024f, kWhite);
    k.ball(k.glow(), s.h * .55f, s.y * .80f, .04f, .075f, .075f, .012f, Vec3(.8f, .85f, 1.0f), 5, 12);
}

// ---- 3: animals at a table in the wood ----
void wood(Stage& s) {
    Kit& k = s.k;
    shell(s, Vec3(.02f, .06f, .05f), Vec3(.07f, .17f, .12f), kSnow, kBark);
    for (float x = -s.h + .06f; x < s.h; x += pick(s.rng, .11f, .22f)) {
        const float w = pick(s.rng, .012f, .028f);
        k.box(k[S::Wood], x, .5f * s.y, .045f, w, .5f * s.y - .03f, .008f, Vec3(.30f, .28f, .25f) * pick(s.rng, .5f, 1.2f),
              nystreet::Front | nystreet::Right | nystreet::Left);
    }
    table(k, 0, .17f, s.h * .55f, .06f, .24f, &kRibbon);
    for (float x = -s.h * .45f; x < s.h * .5f; x += .16f) {
        k.lathe(k[S::Moulded], x, .247f, .18f, { { .012f, 0 }, { .022f, .03f }, { .018f, .035f } }, kWhite, 8);
        if (dice(s.rng, 2)) {
            k.pipe(s.m(), Vec3(x + .07f, .247f, .18f), Vec3(x + .07f, .32f, .18f), .006f, kCream, 5);
            bulb(k, Vec3(x + .07f, .335f, .18f), .012f, kFlame);
        }
    }
    // A bear, a fox, a hare, an owl, by turns: the same body, other ears and other coats.
    int who = dice(s.rng, 4);
    for (float x = -s.h + .24f; x < s.h - .16f; x += .34f, ++who) {
        const int w = who % 4;
        const Vec3 coat = w == 0   ? Vec3(.20f, .12f, .07f)
                          : w == 1 ? Vec3(.55f, .20f, .05f)
                          : w == 2 ? Vec3(.48f, .42f, .36f)
                                   : Vec3(.30f, .24f, .18f);
        const float r = w == 0 ? .095f : .072f, z = .10f, y = .07f;
        k.ball(s.m(), x, y + r * 1.35f, z, r, r * 1.35f, r * .8f, coat, 6, 9);
        const float hy = y + r * 3.25f;
        k.ball(s.m(), x, hy, z + .012f, r * .74f, r * .70f, r * .70f, coat * 1.1f, 6, 9);
        k.ball(s.m(), x, hy - r * .15f, z + r * .72f, r * .30f, r * .24f, r * .22f, w == 1 ? kWhite : coat * 1.5f, 4, 7);
        k.ball(s.m(), x, hy - r * .06f, z + r * .95f, r * .10f, r * .08f, r * .07f, kDark, 3, 5);
        for (float e : { -1.0f, 1.0f }) {
            k.ball(s.m(), x + e * r * .28f, hy + r * .14f, z + r * .68f, r * .08f, r * .09f, r * .05f, kDark, 3, 5);
            if (w == 0) k.ball(s.m(), x + e * r * .55f, hy + r * .60f, z, r * .22f, r * .22f, r * .12f, coat, 3, 6);
            else if (w == 2) k.ball(s.m(), x + e * r * .30f, hy + r * 1.25f, z, r * .14f, r * .72f, r * .10f, coat, 4, 6);
            else k.lathe(s.m(), x + e * r * .50f, hy + r * .45f, z, { { r * .24f, 0 }, { 0, r * .55f } }, coat * .9f, 5);
        }
        k.lathe(s.m(), x, hy - r * .95f, z, { { r * .72f, 0 }, { r * .78f, r * .16f }, { r * .66f, r * .34f } }, kSix[(who * 5 + 1) % 6],
                9); // a scarf
    }
    lie(k, s.m(), { -s.h + .05f, s.h - .05f, .02f, .10f, .06f, .05f, .3f, .14f, .7f, 3 }, s.rng);
    drops(s, (int)(s.h * 4), .022f, kWhite);
}

// ---- 4: a house of gingerbread, and what it is made from ----
void sweets(Stage& s) {
    Kit& k = s.k;
    const Vec3 cake(.36f, .17f, .06f);
    shell(s, Vec3(.60f, .36f, .40f), Vec3(.72f, .56f, .52f), kWhite, kRibbon);
    for (float x = -s.h + .34f; x < s.h - .26f; x += .78f) {
        const float y = pick(s.rng, .34f, .46f), w = .21f;
        k.box(s.m(), x, .06f + .5f * y, .14f, w, .5f * y, .07f, cake);
        for (float e : { -1.0f, 1.0f }) {
            k.sheet(s.m(), Vec3(e, 1, 0), Vec3(x + e * (w + .05f), .02f + y, .04f), Vec3(x + e * (w + .05f), .02f + y, .24f), Vec3(x, .26f + y, .24f),
                    Vec3(x, .26f + y, .04f), cake * 1.2f, true);
            for (int i = 0; i <= 5; ++i)
                k.ball(s.m(), x + e * (w + .05f) * (1.0f - .2f * (float)i), .03f + y + .048f * (float)i, .245f, .022f, .022f, .012f, kWhite * 1.1f, 3,
                       6); // icing along the gable
            k.box(k.glow(), x + e * .11f, .06f + y * .58f, .212f, .036f, .046f, .002f, kWarm, nystreet::Front);
            k.box(s.m(), x + e * .11f, .06f + y * .58f, .214f, .004f, .046f, .002f, kWhite, nystreet::Front);
            k.box(s.m(), x + e * .11f, .06f + y * .58f, .214f, .036f, .004f, .002f, kWhite, nystreet::Front);
        }
        k.tri(s.m(), Vec3(0, 0, 1), Vec3(x - w, .06f + y, .21f), Vec3(x + w, .06f + y, .21f), Vec3(x, .25f + y, .21f), cake);
        k.box(s.m(), x, .06f + .10f, .212f, .042f, .10f, .003f, Vec3(.10f, .30f, .20f), nystreet::Front);
        k.ball(s.m(), x + .028f, .16f, .217f, .007f, .007f, .005f, kGold, 3, 5);
        for (int i = 0; i < 7; ++i) k.ball(s.m(), x - .18f + .06f * (float)i, .07f + y, .216f, .013f, .013f, .009f, kSix[i % 6], 3, 6);
    }
    for (float x = -s.h + .08f; x < s.h - .05f; x += .39f) {       // sugar sticks and lollies
        for (int j = 0; j < 7; ++j)
            k.pipe(s.m(), Vec3(x, .06f + .06f * (float)j, .25f), Vec3(x, .12f + .06f * (float)j, .25f), .013f, j & 1 ? kRibbon : kWhite, 6);
        k.disc(s.m(), Vec3(x, .54f, .255f), Vec3(0, 0, 1), .060f, kSix[dice(s.rng, 6)], 12);
        k.hoop(s.m(), Vec3(x, .54f, .258f), Vec3(0, 0, 1), .022f, .040f, kWhite, 10);
    }
    garland(k, hanging(Vec3(-s.h + .04f, s.y - .08f, .14f), Vec3(s.h - .04f, s.y - .08f, .14f), .16f, 8), .040f, s.rng, 2, .3f);
}

// ---- 5: roofs by night, and somebody going down a chimney ----
void rooftops(Stage& s) {
    Kit& k = s.k;
    shell(s, Vec3(.012f, .018f, .06f), Vec3(.05f, .07f, .18f), Vec3(.10f, .10f, .16f), Vec3(.10f, .12f, .22f));
    for (int i = 0; i < (int)(s.h * 26); ++i)
        bulb(k, Vec3(pick(s.rng, -s.h * .95f, s.h * .95f), pick(s.rng, s.y * .55f, s.y * .95f), .022f), pick(s.rng, .004f, .009f),
             Vec3(.8f, .85f, 1));
    k.ball(k.glow(), -s.h * .5f, s.y * .78f, .03f, .11f, .11f, .012f, Vec3(1, .92f, .70f), 6, 16);
    for (int row = 0; row < 3; ++row) {
        const float z = .05f + .085f * (float)row, base = .50f - .16f * (float)row;
        for (float x = -s.h + .02f; x < s.h - .08f;) {
            const float w = std::min(pick(s.rng, .10f, .20f), .5f * (s.h - .02f - x)), y = base + pick(s.rng, -.08f, .14f);
            const Vec3 c = lerp(Vec3(.09f, .08f, .14f), Vec3(.20f, .10f, .08f), .5f * (float)row);
            k.box(s.m(), x + w, .5f * y + .03f, z, w, .5f * y - .02f, .02f, c, nystreet::Front | nystreet::Top | nystreet::Left | nystreet::Right);
            k.box(s.m(), x + w, y + .018f, z, w + .008f, .010f, .030f, kSnow, nystreet::Whole);
            for (float yy = .10f; yy < y - .05f; yy += .075f)
                for (float xx = .035f; xx < 2 * w - .02f; xx += .06f)
                    if (rnd(s.rng) < .34f) k.box(k.glow(), x + xx, yy, z + .021f, .012f, .017f, .001f, kWarm, nystreet::Front);
            if (w > .13f) {
                k.box(s.m(), x + w * .6f, y + .055f, z, .022f, .038f, .018f, c * 1.4f);
                k.box(s.m(), x + w * .6f, y + .097f, z, .027f, .007f, .022f, kSnow, nystreet::Whole);
            }
            x += 2 * w + .006f;
        }
    }
    const float x = s.h * .22f;                                    // the chimney everybody looks at
    k.box(s.m(), x, .40f, .235f, .085f, .34f, .035f, Vec3(.36f, .11f, .07f));
    k.box(s.m(), x, .75f, .235f, .10f, .022f, .048f, kSnow, nystreet::Whole);
    Doll d; d.high = .46f; d.arm[0] = 2.7f; d.arm[1] = 2.3f; doll(k, Vec3(x, .60f, .225f), d);
    k.ball(s.m(), x + .16f, .98f, .23f, .09f, .11f, .06f, Vec3(.30f, .20f, .10f), 5, 8);
}

// ---- 6: a row of wooden soldiers and a dancer ----
void soldiers(Stage& s) {
    Kit& k = s.k;
    shell(s, Vec3(.30f, .03f, .05f), Vec3(.55f, .10f, .10f), Vec3(.62f, .55f, .38f), kGold);
    for (float x = -s.h + .02f; x < s.h - .06f; x += .10f) {      // a drawn curtain, in folds
        const float e = std::min(x + .10f, s.h);
        k.sheet(s.m(), Vec3(0, 0, 1), Vec3(x, .06f, .03f), Vec3(.5f * (x + e), .06f, .055f), Vec3(.5f * (x + e), s.y - .06f, .055f),
                Vec3(x, s.y - .06f, .03f), Vec3(.42f, .03f, .06f));
        k.sheet(s.m(), Vec3(0, 0, 1), Vec3(.5f * (x + e), .06f, .055f), Vec3(e, .06f, .03f), Vec3(e, s.y - .06f, .03f),
                Vec3(.5f * (x + e), s.y - .06f, .055f), Vec3(.30f, .02f, .04f));
    }
    int i = 0;
    const float every = .30f;
    const int n = std::max(1, (int)((2 * s.h - .2f) / every));
    for (; i < n; ++i) {
        const float x = -.5f * every * (float)(n - 1) + every * (float)i;
        if (n > 2 && i == n / 2) {
            Doll d;
            d.high = .66f;
            d.coat = Vec3(.70f, .45f, .52f);
            d.skirt = .28f;
            d.hatKind = 0;
            d.arm[0] = 2.6f;
            d.arm[1] = 2.6f;
            doll(k, Vec3(x, .10f, .18f), d);
            k.lathe(s.m(), x, .06f, .18f, { { .11f, 0 }, { .11f, .035f }, { 0, .04f } }, kGold, 14);
            k.lathe(s.m(), x, .355f, .18f, { { .24f, 0 }, { .20f, .03f }, { .07f, .05f } }, Vec3(.78f, .60f, .65f), 14);
            continue;
        }
        const Vec3 coat = i & 1 ? Vec3(.05f, .12f, .36f) : kRibbon;
        k.box(s.m(), x, .085f, .16f, .075f, .025f, .055f, kFir * 1.6f, nystreet::Whole);
        Doll d; d.high = .70f; d.coat = coat; d.legs = kWhite; d.hatKind = 0; d.arm[0] = .1f; d.arm[1] = .1f; doll(k, Vec3(x, .11f, .16f), d);
        k.lathe(s.m(), x, .77f, .16f, { { .055f, 0 }, { .066f, .14f }, { 0, .15f } }, kDark, 10);                                    // the fur hat
        k.box(s.m(), x, .72f, .222f, .022f, .012f, .003f, kWhite, nystreet::Front);                                                  // teeth
        for (int b = 0; b < 3; ++b)
            for (float e : { -.026f, .026f }) k.ball(s.m(), x + e, .47f + .055f * (float)b, .245f, .008f, .008f, .005f, kGold, 3, 5);
        for (float e : { -.09f, .09f }) k.box(s.m(), x + e, .655f, .16f, .032f, .008f, .03f, kGold, nystreet::Whole);
        k.pipe(k[S::Wood], Vec3(x + .13f, .16f, .20f), Vec3(x + .13f, .74f, .20f), .007f, kWood, 4);
    }
    garland(k, hanging(Vec3(-s.h + .04f, s.y - .08f, .20f), Vec3(s.h - .04f, s.y - .08f, .20f), .12f, 8), .045f, s.rng, 0, .8f);
}

// ---- 7: a heap of parcels under a fir ----
void parcels(Stage& s) {
    Kit& k = s.k;
    shell(s, Vec3(.05f, .14f, .16f), Vec3(.12f, .30f, .30f), Vec3(.35f, .06f, .06f), kWhite);
    for (float y = .3f; y < s.y; y += .22f)
        for (float x = -s.h + .1f + .11f * (float)((int)(y / .22f) & 1); x < s.h - .06f; x += .22f)
            k.disc(s.m(), Vec3(x, y, .02f), Vec3(0, 0, 1), .020f, kGold, 6); // paper on the wall
    Fir f; f.high = std::min(1.28f, s.y - .12f); f.wide = .30f; f.tiers = 7; f.sides = 9; f.lights = 70; f.colour = 0; f.balls = 1; f.stem = .06f;
    fir(k, Vec3(0, .06f, .15f), f, s.rng);
    star(k, k.glow(), Vec3(0, .07f + f.high, .15f), .06f, .42f, 5, .012f, kGoldLight);
    for (int side = -1; side <= 1; side += 2) for (float x = .20f; x < s.h - .10f; x += pick(s.rng, .15f, .21f)) {
        float y = .06f; const int up = 1 + dice(s.rng, x < .5f ? 2 : 4);
        for (int i = 0; i < up; ++i) {
            const float hx = pick(s.rng, .05f, .095f), hy = pick(s.rng, .035f, .08f);
            giftBox(k, Vec3((float)side * x + pick(s.rng, -.02f, .02f), y, .17f), hx, hy, .06f, i & 1 ? kSix[dice(s.rng, 6)] : Vec3(.60f, .58f, .54f),
                    i & 1 ? kGold : kRibbon, pick(s.rng, -.2f, .2f));
            y += 2 * hy + .006f;
        }
    }
    if (s.h > .9f)
        for (float e : { -1.0f, 1.0f }) {
            Beast b;
            b.high = .40f;
            b.coat = kCream;
            b.antlers = false;
            beast(k, Vec3(e * (s.h - .28f), .13f, .22f), b, -e * HALF_PI);
            k.pipe(k[S::Wood], Vec3(e * (s.h - .28f) - .17f, .085f, .22f), Vec3(e * (s.h - .28f) + .17f, .085f, .22f), .014f, kRibbon, 5);
        }
}

// ---- 8: a whale over the rooftops: the shop that had a painter in ----
void whale(Stage& s) {
    Kit& k = s.k;
    shell(s, Vec3(.02f, .07f, .16f), Vec3(.05f, .24f, .30f), Vec3(.10f, .20f, .30f), Vec3(.70f, .66f, .55f));
    const float r = std::min(.24f, s.h * .26f), y = s.y * .56f;
    auto at = [&](float t, float a) {
        const float w = r * std::sin(PI * std::pow(t, .62f)) * (1 - .15f * t);
        return Vec3((t - .5f) * r * 5.0f, y + .30f * r * std::sin(3.4f * t) + w * std::cos(a), .15f + .10f / .24f * w * std::sin(a));
    };
    for (int i = 0; i < 14; ++i) for (int j = 0; j < 10; ++j) {
            const float t0 = .02f + .93f * (float)i / 14.0f, t1 = .02f + .93f * (float)(i + 1) / 14.0f, a0 = TWO_PI * (float)j / 10.0f,
                        a1 = TWO_PI * (float)(j + 1) / 10.0f;
            const Vec3 A = at(t0, a0), B = at(t1, a0), C = at(t1, a1), D = at(t0, a1), c = (at(t0, 0) + at(t0, PI)) * .5f;
            const bool belly = std::cos(.5f * (a0 + a1)) < -.45f;
            k.sheet(s.m(), (A + D) * .5f - c, A, B, C, D,
                    belly ? (j & 1 ? kWhite : kWhite * .8f) : Vec3(.10f, .22f, .36f) * (.9f + .2f * (float)(i & 1)));
    }
    const Vec3 tail = at(.95f, 0);
    for (float e : { -1.0f, 1.0f }) {
        k.tri(s.m(), Vec3(0, 0, 1), tail, tail + Vec3(r * .9f, r * (.55f + .5f * e), .05f), tail + Vec3(r * .35f, r * .3f * e, 0),
              Vec3(.12f, .26f, .42f));
        k.sheet(s.m(), Vec3(0, 1, 0), at(.30f, 1.9f), at(.42f, 1.9f), at(.45f, 1.9f) + Vec3(.03f, -r * .7f, .05f + .02f * e),
                at(.40f, 1.9f) + Vec3(0, -r * .8f, .05f), Vec3(.08f, .18f, .30f), true);
    }
    const Vec3 eye = at(.16f, 1.6f);
    k.ball(s.m(), eye.x, eye.y, eye.z + .004f, .016f, .016f, .010f, kWhite, 4, 7);
    k.ball(s.m(), eye.x, eye.y, eye.z + .012f, .008f, .009f, .006f, kDark, 3, 5);
    Doll d;
    d.high = .24f;
    d.coat = Vec3(.62f, .46f, .06f);
    d.hat = kRibbon;
    d.arm[1] = 2.4f;
    const Vec3 top = at(.34f, 0);
    doll(k, top - Vec3(0, .02f, 0), d, 0);
    neon(k, { at(.20f, 0) + Vec3(0, .02f, 0), at(.20f, 0) + Vec3(-.02f, .14f, 0), at(.20f, 0) + Vec3(-.10f, .12f, 0) }, .006f, kCool);
    neon(k, { at(.20f, 0) + Vec3(0, .02f, 0), at(.20f, 0) + Vec3(.02f, .14f, 0), at(.20f, 0) + Vec3(.09f, .13f, 0) }, .006f, kCool);
    for (float x = -s.h + .1f; x < s.h - .08f; x += .19f) {
        const float h = pick(s.rng, .10f, .26f);
        k.box(s.m(), x, .06f + .5f * h, .24f, .07f, .5f * h, .04f, Vec3(.30f, .25f, .30f) * pick(s.rng, .5f, 1.2f));
        for (float yy = .11f; yy < h; yy += .06f)
            k.box(k.glow(), x + pick(s.rng, -.04f, .04f), yy, .282f, .010f, .014f, .001f, kWarm, nystreet::Front);
    }
    for (int i = 0; i < (int)(s.h * 6); ++i)
        lantern(k, Vec3(pick(s.rng, -s.h * .9f, s.h * .9f), pick(s.rng, s.y * .72f, s.y * .92f), pick(s.rng, .06f, .24f)), .032f, .055f, kGold,
                kGoldLight, false);
}

void windowScene(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    static void (*const all[9])(Stage&) = { town, workshop, pond, wood, sweets, rooftops, soldiers, parcels, whale };
    Stage s{ k, p.size.x, p.size.y, rng };
    all[p.seed % 9u](s);
    k.lamp(0, p.size.y * .8f, .9f, Vec3(1, .72f, .42f), 1.3f, 6.5f);
}
const Maker table_[] = {
    { SeasonItem::WindowScene, "shop window scene", SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, 0, s.y, 0, kDeep + .03f), windowScene },
};
} // namespace
Makers windowMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
