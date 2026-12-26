// See NyTowerFlat.h: what stands in the rooms of a flat, and who is in them when.
// Everything asks Fit for its place; what finds none is left out.
#include "NyTowerFlat.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm { namespace nytower { namespace homes {
using namespace nymesh;

namespace {
// Where a point of a room lies between 0 and 1, for Fit::stand.
void shareOf(const Fit& f, const Vec3& at, float& tu, float& tv) {
    const Vec3 p = f.k.t.inPlan(at);
    tu = clampf((p.x - f.b.u0) / (f.b.u1 - f.b.u0), 0.0f, 1.0f); tv = clampf((p.z - f.b.v0) / (f.b.v1 - f.b.v0), 0.0f, 1.0f);
}
void shadeOf(NyPart& q, const Vec3& foot, float high, float r, const Vec3& shade) {
    lathe(q.of(K::Bronze), foot, { { .42f * r, 0 }, { .40f * r, .02f }, { .012f, .035f }, { .012f, .62f * high } }, kBrass, 7);
    lathe(q.of(K::Plaster), foot, { { r, .62f * high }, { .62f * r, high } }, shade, 10);
    lathe(q.glow, foot, { { 0, .63f * high }, { .92f * r, .63f * high } }, kWarm * .8f, 10);
    lathe(q.glow, foot, { { .55f * r, .985f * high }, { 0, .985f * high } }, kWarm * .5f, 10);
}
}

// ------------------------------------------------------------------ pieces ---
void clothesOn(Storey& k, const Face& f, float x, float d, float y, uint32_t seed) {
    Dice g(seed + 3u);
    static const Vec3 c[6] = { { .46f, .08f, .07f }, { .10f, .16f, .34f }, { .62f, .58f, .50f }, { .12f, .26f, .16f }, { .30f, .20f, .30f }, { .08f, .08f, .09f } };
    Mesh& m = k.part(f).of(K::Plaster);
    const size_t from = m.verts.size();
    for (int i = 0; i < 4; ++i) {
        const float a = g.in(0, PI);
        const Vec3 r = f.r * std::cos(a) + f.n * std::sin(a);
        blob(m, f.at(x + g.in(-.12f, .12f), y + .03f + .035f * (float)i, d + g.in(-.12f, .12f)), r * g.in(.16f, .28f), kUp * .045f, cross(r, kUp) * g.in(.10f, .18f), g.of(c), 4, 8);
    }
    smooth(m, from, .2f);
}
void kitchenRun(Storey& k, const Face& f, float wide, const Vec3& doors, const Vec3& top, bool act) {
    const float a = -.5f * wide, b = .5f * wide, stove = .64f, cold = .68f, deep = .60f;
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &w = q.of(K::Wood), &p = q.of(K::Plaster);
    // The stove at one end, the refrigerator at the other, water between them.
    const float s0 = a + .02f, s1 = s0 + stove, c0 = b - cold;
    bar(m, f, s0, s1, .06f, .90f, .02f, deep, kWhitewash, kNoFoot);
    bar(m, f, s0, s1, .90f, 1.10f, .02f, .07f, kWhitewash * .95f, 0);
    bar(m, f, s0 + .07f, s1 - .07f, .24f, .66f, deep, deep + .02f, kWhitewash * .85f, 0);
    bar(m, f, s0 + .15f, s1 - .15f, .34f, .56f, deep + .02f, deep + .024f, kBlack, 0);
    rod(m, f.at(s0 + .10f, .70f, deep + .045f), f.at(s1 - .10f, .70f, deep + .045f), .011f, .011f, kChrome, 6);
    for (int i = 0; i < 4; ++i) {
        const Vec3 o = f.at(s0 + .17f + .30f * (float)(i & 1), .90f, .20f + .25f * (float)(i >> 1));
        lathe(m, o, { { .10f, 0 }, { .10f, .014f }, { .05f, .014f }, { .05f, .006f }, { 0, .006f } }, kBlack * 1.4f, 9);
        rod(m, f.at(s0 + .11f + .14f * (float)i, .80f, deep), f.at(s0 + .11f + .14f * (float)i, .80f, deep + .03f), .02f, .017f, kBlack, 7);
    }
    lathe(m, f.at(s0 + .17f, .914f, .45f), { { .09f, 0 }, { .115f, .02f }, { .115f, .15f }, { .10f, .15f }, { .09f, .03f }, { 0, .03f } }, k.g.chance(.5f) ? kRed * .8f : kSteel, 12);
    if (c0 - s1 > .5f) {
        const int n = std::max(1, (int)std::lround((c0 - s1) / .55f));
        bar(w, f, s1 + .01f, c0 - .02f, .09f, .86f, .02f, deep - .03f, doors, kNoFoot);
        bar(q.of(K::Stone), f, s1 + .005f, c0 - .01f, .86f, .90f, .0f, deep + .01f, top, 0);
        bar(q.of(K::Stone), f, s1 + .005f, c0 - .01f, .90f, 1.42f, 0, .012f, kTileWhite * .95f, 0);
        for (int i = 0; i < n; ++i) {
            const float x0 = lerpf(s1, c0, (float)i / (float)n) + .02f, x1 = lerpf(s1, c0, (float)(i + 1) / (float)n) - .02f;
            bar(w, f, x0, x1, .13f, .70f, deep - .03f, deep - .012f, doors * 1.12f, 0);
            bar(w, f, x0, x1, .72f, .84f, deep - .03f, deep - .012f, doors * 1.12f, 0);
            for (float y : { .60f, .78f }) bar(m, f, .5f * (x0 + x1) - .05f, .5f * (x0 + x1) + .05f, y - .006f, y + .006f, deep - .012f, deep + .012f, kChrome, 0);
            // Cupboards over it, to where a hand still reaches.
            bar(w, f, x0, x1, 1.44f, 2.10f, .0f, .32f, doors, 0);
            bar(w, f, x0 + .02f, x1 - .02f, 1.47f, 2.07f, .32f, .335f, doors * 1.12f, 0);
        }
        const float sx = lerpf(s1, c0, .5f);
        bar(m, f, sx - .24f, sx + .24f, .901f, .909f, .10f, .50f, kSteel * .55f, 0);
        rod(m, f.at(sx, .90f, .07f), f.at(sx, 1.14f, .07f), .013f, .013f, kChrome, 6);
        rod(m, f.at(sx, 1.14f, .07f), f.at(sx, 1.10f, .24f), .011f, .011f, kChrome, 6);
        for (int i = 0; i < 3; ++i) lathe(p, f.at(sx + .33f + .02f * (float)i, .90f, .22f + .09f * (float)i), { { .05f, 0 }, { .085f, .02f }, { .06f, .012f }, { 0, .012f } }, kPaper, 9);
        if (act) k.act(f, sx, .60f + .42f, TowerAct::Wash, "Drink a glass of water", 1, .5f);
    }
    bar(p, f, c0, b - .02f, .05f, 1.66f, .02f, .62f, kWhitewash, kNoFoot);
    bar(m, f, c0 + .04f, b - .06f, 1.20f, 1.206f, .62f, .625f, kSteel * .4f, 0);
    bar(m, f, c0 + .05f, c0 + .075f, .84f, 1.14f, .62f, .655f, kChrome, 0);
    k.solid(f, a, c0, 0, .90f, 0, deep + .02f, Surface::Metal);
    k.solid(f, c0, b, 0, 1.66f, 0, .62f, Surface::Metal);
    if (act) k.act(f, .5f * (s0 + s1), .60f + .42f, TowerAct::Cook, "See what is in the pot", 2, .6f);
}
void wardrobe(Storey& k, const Face& f, float wide, const Vec3& wood) {
    NyPart& q = k.part(f);
    Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
    const float h = .5f * wide, deep = .56f, high = 2.05f;
    bar(w, f, -h, h, .10f, high, .02f, deep, wood, kNoFoot);
    bar(w, f, -h - .04f, h + .04f, high, high + .08f, .0f, deep + .05f, wood * 1.2f, 0);
    bar(w, f, -h - .02f, h + .02f, 0, .12f, .02f, deep + .03f, wood * .85f, kNoFoot);
    const int doors = wide > 1.5f ? 3 : 2;
    for (int i = 0; i < doors; ++i) {
        const float x0 = lerpf(-h, h, (float)i / (float)doors) + .025f, x1 = lerpf(-h, h, (float)(i + 1) / (float)doors) - .025f;
        bar(w, f, x0, x1, .16f, high - .04f, deep, deep + .018f, wood * 1.15f, 0);
        if (i == 1 && doors == 3) panel(m, f, x0 + .06f, x1 - .06f, .40f, high - .14f, deep + .021f, Vec3(.30f, .35f, .38f));
        else for (float y : { .24f, 1.10f }) bar(w, f, x0 + .08f, x1 - .08f, y, y + .72f, deep + .018f, deep + .026f, wood * .95f, 0);
        ball(m, f.at(i == 0 ? x1 - .05f : x0 + .05f, 1.02f, deep + .035f), Vec3(.018f, .018f, .018f), kBrass, 4, 6);
    }
    k.solid(f, -h, h, 0, high, 0, deep + .02f);
}
void chest(Storey& k, const Face& f, float wide, const Vec3& wood, bool mirror) {
    NyPart& q = k.part(f);
    Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
    const float h = .5f * wide, deep = .44f;
    bar(w, f, -h, h, .10f, .82f, .02f, deep, wood, kNoFoot);
    bar(w, f, -h - .03f, h + .03f, .82f, .86f, .0f, deep + .03f, wood * 1.2f, 0);
    for (float x : { -h + .05f, h - .05f }) for (float d : { .07f, deep - .05f }) beam(w, f.at(x, 0, d), f.at(x, .10f, d), .025f, wood * .8f);
    for (int i = 0; i < 3; ++i) {
        const float y = .14f + .225f * (float)i;
        bar(w, f, -h + .04f, h - .04f, y, y + .20f, deep, deep + .015f, wood * 1.14f, 0);
        for (float x : { -.5f * h, .5f * h }) ball(m, f.at(x, y + .10f, deep + .03f), Vec3(.02f, .02f, .02f), kBrass, 4, 6);
    }
    if (mirror) mirrorOn(k.w, f, -.36f, .36f, 1.02f, 1.85f, wood);
    k.solid(f, -h, h, 0, .86f, 0, deep + .02f);
}
void bookcase(Storey& k, const Face& f, float wide, int shelves, const Vec3& wood) {
    books(k.w.h, f, -.5f * wide, .5f * wide, 0, shelves, .36f, .036f, wood);
    const float high = .36f * (float)shelves + .12f;
    k.solid(f, -.5f * wide, .5f * wide, 0, high, 0, .36f);
}
void nightTable(Storey& k, const Face& f, float x, const Vec3& wood, bool lamp) {
    NyPart& q = k.part(shifted(f, x));
    Mesh& w = q.of(K::Wood);
    bar(w, f, x - .20f, x + .20f, .30f, .54f, .03f, .38f, wood, 0);
    bar(w, f, x - .22f, x + .22f, .54f, .57f, .02f, .40f, wood * 1.2f, 0);
    for (float e : { -.17f, .17f }) for (float d : { .06f, .35f }) beam(w, f.at(x + e, 0, d), f.at(x + e, .30f, d), .018f, wood * .8f);
    if (lamp) shadeOf(q, f.at(x, .57f, .17f), .40f, .13f, kLinen);
    else lathe(q.of(K::Metal), f.at(x, .57f, .18f), { { .05f, 0 }, { .055f, .09f }, { 0, .10f } }, kRed * .7f, 9);      // an alarm clock
}
void television(Storey& k, const Face& f, const Vec3& wood) {
    NyPart& q = k.part(f);
    Mesh &w = q.of(K::Wood), &m = q.of(K::Metal), &p = q.of(K::Plaster);
    bar(w, f, -.50f, .50f, .10f, .46f, .04f, .44f, wood, 0);
    for (float x : { -.44f, .44f }) for (float d : { .08f, .40f }) beam(w, f.at(x, 0, d), f.at(x, .10f, d), .02f, wood * .7f);
    bar(w, f, -.05f, .46f, .15f, .41f, .44f, .455f, wood * 1.2f, 0);
    bar(p, f, -.36f, .36f, .47f, 1.00f, .06f, .44f, Vec3(.07f, .06f, .055f), 0);
    bar(q.glow, f, -.31f, .20f, .53f, .94f, .44f, .447f, Vec3(.16f, .22f, .28f), 0);
    for (float y : { .86f, .74f }) rod(m, f.at(.28f, y, .44f), f.at(.28f, y, .465f), .03f, .026f, kChrome, 8);
    for (float e : { -1.0f, 1.0f }) rod(m, f.at(.02f * e, 1.0f, .22f), f.at(.26f * e, 1.38f, .16f), .005f, .003f, kChrome, 4);
    k.solid(f, -.50f, .50f, 0, 1.0f, 0, .46f);
}
void gramophone(Storey& k, const Face& f, const Vec3& wood) {
    NyPart& q = k.part(f);
    Mesh &w = q.of(K::Wood), &p = q.of(K::Plaster), &m = q.of(K::Metal);
    bar(w, f, -.55f, .55f, .12f, .74f, .03f, .42f, wood, 0);
    for (float x : { -.48f, .48f }) for (float d : { .08f, .37f }) beam(w, f.at(x, 0, d), f.at(x, .12f, d), .022f, wood * .7f);
    for (int s = 0; s < 2; ++s) for (int i = 0; i < 20; ++i) {     // records on edge, some pulled half out
        const float x = -.50f + (float)s * .54f + .022f * (float)i;
        static const Vec3 c[5] = { { .50f, .10f, .06f }, { .08f, .15f, .30f }, { .58f, .52f, .40f }, { .07f, .07f, .08f }, { .12f, .28f, .18f } };
        bar(p, f, x, x + .017f, .22f, .53f, .10f, .425f + (k.g.chance(.1f) ? .06f : 0.0f), c[k.g.n(5)], 0);
    }
    bar(p, f, -.24f, .22f, .74f, .82f, .06f, .38f, kBlack * 1.5f, 0);
    lathe(m, f.at(-.04f, .82f, .22f), { { .15f, 0 }, { .15f, .012f }, { .05f, .013f }, { .05f, .016f }, { 0, .016f } }, kBlack, 16);
    rod(m, f.at(.16f, .86f, .12f), f.at(.02f, .845f, .27f), .006f, .006f, kChrome, 5);
    k.solid(f, -.55f, .55f, 0, .80f, 0, .44f);
}
void floorLamp(Storey& k, const Vec3& foot, const Vec3& shade, float power) {
    NyPart& q = k.w.h.thing(foot);
    lathe(q.of(K::Bronze), foot, { { .15f, 0 }, { .14f, .025f }, { .014f, .05f }, { .014f, 1.30f } }, kBrass, 8);
    lathe(q.of(K::Plaster), foot, { { .23f, 1.28f }, { .13f, 1.58f } }, shade, 12);
    lathe(q.glow, foot, { { 0, 1.30f }, { .21f, 1.30f } }, kWarm * .8f, 12);
    lathe(q.glow, foot, { { .12f, 1.565f }, { 0, 1.565f } }, kWarm * .6f, 12);
    if (power > 0) k.w.h.lamp(foot + kUp * 1.45f, power, 8.0f, kWarm);
}
void convector(Storey& k, int room) {
    const TowerBody& b = k.t.bodies[(size_t)std::max(k.plan.body, 0)];
    const Box3 r = k.box(room);
    if (k.plan.body < 0) return;
    for (int w = 0; w < 4; ++w) {
        const float edge = w == 0 ? k.V0 : w == 1 ? k.U1 : w == 2 ? k.V1 : k.U0, mine = w == 0 ? r.v0 : w == 1 ? r.u1 : w == 2 ? r.v1 : r.u0;
        if (std::fabs(edge - mine) > .05f) continue;
        const Face f = k.wall(room, w);
        for (int i = 0; i < b.panes[w]; ++i) {
            const float x = k.x(room, w, b.pane(w, i)), h = b.half[w] - .18f;
            if (x - h < .1f || x + h > f.len - .1f) continue;
            Mesh& m = k.part(shifted(f, x)).of(K::Metal);
            bar(m, f, x - h, x + h, .07f, .33f, .02f, .11f, kWhitewash * .9f, 0);
            for (int s = 0; s < 14; ++s) { const float e = lerpf(x - h + .05f, x + h - .05f, (float)s / 13.0f); bar(m, f, e - .02f, e + .02f, .10f, .30f, .11f, .122f, kWhitewash, 0); }
            rod(m, f.at(x + h, .12f, .06f), f.at(x + h + .07f, .12f, .06f), .014f, .014f, kSteel, 5);
        }
    }
}
void fireplace(Storey& k, const Face& f, const Vec3& stone) {
    NyPart& q = k.part(f);
    Mesh &s = q.of(K::Stone), &m = q.of(K::Metal), &p = q.of(K::Plaster);
    for (float e : { -1.0f, 1.0f }) bar(s, f, e < 0 ? -.80f : .50f, e < 0 ? -.50f : .80f, 0, 1.08f, 0, .28f, stone, kNoFoot);
    bar(s, f, -.50f, .50f, .82f, 1.08f, 0, .24f, stone * .95f, 0);
    bar(s, f, -.88f, .88f, 1.08f, 1.16f, 0, .36f, stone * 1.05f, 0);
    bar(s, f, -.85f, .85f, 0, .03f, 0, .62f, kBlack * 1.8f, kNoFoot);
    panel(m, f, -.50f, .50f, .03f, .82f, .012f, kBlack * .7f);
    for (int i = 0; i < 3; ++i) rod(q.of(K::Wood), f.at(-.26f + .02f * (float)i, .13f + .08f * (float)(i == 2), .10f + .08f * (float)(i & 1)), f.at(.26f, .13f + .08f * (float)(i == 2), .15f), .045f, .04f, kWalnut * .5f, 7);
    for (int i = 0; i < 6; ++i) {                                // it is lit
        const float x = -.20f + .08f * (float)i, h = .14f + .07f * (float)((i * 5) % 3);
        facing(q.glow, f.n, f.at(x - .035f, .20f, .19f), f.at(x + .035f, .20f, .19f), f.at(x + .01f, .20f + h, .17f), f.at(x - .01f, .20f + h, .17f), Vec3(1.0f, .42f, .10f));
    }
    lathe(p, f.at(-.62f, 1.16f, .18f), { { .05f, 0 }, { .08f, .10f }, { .04f, .22f }, { .05f, .25f }, { 0, .25f } }, kNavy * 2.5f, 10);
    lathe(p, f.at(.62f, 1.16f, .18f), { { .05f, 0 }, { .08f, .10f }, { .04f, .22f }, { .05f, .25f }, { 0, .25f } }, kNavy * 2.5f, 10);
    clockOn(k.w, shifted(f, 0, .20f), 0, 1.30f, .11f);
    k.solid(f, -.85f, .85f, 0, 1.16f, 0, .34f, Surface::Stone);
    k.w.h.lamp(f.at(0, .55f, .75f), 26, 5, Vec3(1.0f, .50f, .20f));
}
void pram(Storey& k, const Face& f, const Vec3& col) {
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    for (float x : { -.30f, .30f }) for (float d : { .10f, .52f }) {
        const Vec3 o = f.at(x, .22f, d);
        rod(m, o - f.n * .012f, o + f.n * .012f, .21f, .21f, kRubber, 14);
        rod(m, o - f.n * .016f, o + f.n * .016f, .17f, .17f, kChrome * .7f, 14);
    }
    const size_t from = c.verts.size();
    crate(c, f, -.42f, .40f, .46f, .74f, .12f, .50f, col, 0);
    for (int i = 0; i < 4; ++i) {                                // the hood, folded over in ribs
        const float a = HALF_PI * (float)i / 4.0f, b = HALF_PI * (float)(i + 1) / 4.0f;
        const Vec3 p0 = f.at(.40f - .36f + .36f * std::cos(a), .74f + .34f * std::sin(a), .12f), p1 = f.at(.04f + .36f * std::cos(b), .74f + .34f * std::sin(b), .12f);
        const Vec3 out = normalize(f.r * std::cos(.5f * (a + b)) + kUp * std::sin(.5f * (a + b)));
        facing(c, out, p0, p0 + f.n * .38f, p1 + f.n * .38f, p1, col * .85f);
        facing(c, -out, p0 - out * .01f, p0 + f.n * .38f - out * .01f, p1 + f.n * .38f - out * .01f, p1 - out * .01f, col * .5f);
    }
    smooth(c, from, .5f);
    rod(m, f.at(-.40f, .66f, .14f), f.at(-.66f, .98f, .14f), .010f, .010f, kChrome, 5);
    rod(m, f.at(-.40f, .66f, .48f), f.at(-.66f, .98f, .48f), .010f, .010f, kChrome, 5);
    rod(m, f.at(-.66f, .98f, .12f), f.at(-.66f, .98f, .50f), .014f, .014f, kPaper, 6);
    k.solid(f, -.52f, .44f, 0, .95f, .06f, .56f, Surface::Default);
}
void bicycle(Storey& k, const Face& f, const Vec3& col) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    const float d = .20f, r = .33f;
    for (float x : { -.52f, .52f }) {
        const Vec3 o = f.at(x, r, d);
        for (int i = 0; i < 16; ++i) {
            const float a = TWO_PI * (float)i / 16.0f, b = TWO_PI * (float)(i + 1) / 16.0f;
            beam(m, o + f.r * (r * std::cos(a)) + kUp * (r * std::sin(a)), o + f.r * (r * std::cos(b)) + kUp * (r * std::sin(b)), .014f, kRubber);
            if (i % 2 == 0) beam(m, o, o + f.r * (r * std::cos(a)) + kUp * (r * std::sin(a)), .0025f, kSteel);
        }
    }
    const Vec3 crank = f.at(-.06f, .29f, d), seat = f.at(-.20f, .80f, d), head = f.at(.36f, .82f, d), rear = f.at(-.52f, r, d), ahead = f.at(.52f, r, d);
    for (const auto& s : { std::make_pair(crank, seat), std::make_pair(seat, head), std::make_pair(crank, head - kUp * .10f), std::make_pair(rear, crank), std::make_pair(rear, seat - kUp * .06f), std::make_pair(head, ahead) })
        rod(m, s.first, s.second, .015f, .015f, col, 6);
    rod(m, head, head + kUp * .12f, .012f, .012f, kChrome, 6);
    rod(m, head + kUp * .12f - f.n * .24f, head + kUp * .12f + f.n * .24f, .012f, .012f, kChrome, 6);
    ball(q.of(K::Plaster), seat + kUp * .06f, Vec3(.12f, .035f, .09f), kLeather, 5, 9);
    rod(m, crank - f.n * .06f, crank + f.n * .06f, .09f, .09f, kSteel, 10);
    k.solid(f, -.84f, .84f, 0, .95f, .0f, .42f, Surface::Metal);
}
void crib(Storey& k, const Face& f, const Vec3& wood) {
    NyPart& q = k.part(f);
    Mesh &w = q.of(K::Wood), &c = q.of(K::Plaster);
    for (float x : { -.60f, .60f }) for (float d : { .05f, .63f }) beam(w, f.at(x, 0, d), f.at(x, 1.02f, d), .022f, wood);
    for (float d : { .05f, .63f }) {
        for (float y : { .36f, .98f }) beam(w, f.at(-.60f, y, d), f.at(.60f, y, d), .018f, wood);
        for (int i = 1; i < 12; ++i) beam(w, f.at(-.60f + .1f * (float)i, .36f, d), f.at(-.60f + .1f * (float)i, .98f, d), .008f, wood * 1.1f);
    }
    for (float x : { -.60f, .60f }) crate(w, f, x - .012f, x + .012f, .36f, 1.02f, .06f, .62f, wood * 1.1f, 0);
    crate(c, f, -.57f, .57f, .38f, .50f, .07f, .61f, kLinen, 0);
    crate(c, f, -.30f, .57f, .50f, .53f, .08f, .60f, Vec3(.36f, .48f, .56f), 0);
    k.solid(f, -.62f, .62f, 0, 1.0f, .03f, .66f);
}

void hoursOf(TowerSpot& s, float from, float to) {
    s.from = std::fmod(from + 24.0f, 24.0f); s.to = std::fmod(to + 24.0f, 24.0f);
}
Vec3 clothTone(int i) {
    static const Vec3 c[10] = { { .46f, .07f, .06f }, { .08f, .15f, .36f }, { .62f, .56f, .44f }, { .12f, .28f, .17f }, { .58f, .40f, .10f }, { .30f, .12f, .28f }, { .09f, .09f, .10f }, { .56f, .30f, .32f }, { .26f, .28f, .30f }, { .20f, .40f, .42f } };
    return c[((i % 10) + 10) % 10];
}
void boltOf(NyPart& q, const Vec3& a, const Vec3& b, float r, const Vec3& cloth) {
    const Vec3 d = normalize(b - a);
    rod(q.of(K::Plaster), a, b, r, r, cloth, 9);
    rod(q.of(K::Wood), a - d * .03f, b + d * .03f, .022f, .022f, kCard, 6);
}
void sewingTable(Storey& k, const Face& f, const Vec3& cloth) {
    NyPart& q = k.part(f);
    Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
    crate(w, f, -.52f, .52f, .71f, .75f, .02f, .55f, kOak * 1.2f, 0);
    for (float x : { -.44f, .44f }) { for (float d : { .08f, .48f }) beam(m, f.at(x, 0, d), f.at(x, .71f, d), .018f, kIron * 1.6f); beam(m, f.at(x, .12f, .08f), f.at(x, .12f, .48f), .014f, kIron * 1.6f); }
    crate(m, f, -.24f, .24f, .10f, .13f, .18f, .42f, kIron * 1.6f, 0);                 // the treadle and its wheel
    rod(m, f.at(.40f, .40f, .27f), f.at(.42f, .40f, .27f), .17f, .17f, kIron * 1.6f, 12);
    crate(m, f, -.22f, .22f, .75f, .79f, .20f, .36f, kBlack, 0);                     // the machine: bed, arm, head, wheel
    crate(m, f, .13f, .21f, .79f, 1.03f, .23f, .33f, kBlack, 0);
    crate(m, f, -.20f, .21f, .96f, 1.05f, .24f, .32f, kBlack, 0);
    crate(m, f, -.21f, -.13f, .84f, 1.05f, .23f, .33f, kBlack * 1.3f, 0);
    beam(m, f.at(-.17f, .79f, .28f), f.at(-.17f, .86f, .28f), .006f, kChrome);
    rod(m, f.at(.21f, 1.0f, .28f), f.at(.24f, 1.0f, .28f), .065f, .065f, kChrome, 10);
    rod(q.of(K::Plaster), f.at(.02f, 1.05f, .28f), f.at(.02f, 1.13f, .28f), .022f, .018f, cloth * 1.4f, 7);
    const size_t from = q.of(K::Plaster).verts.size();                              // what is under the needle, falling off the edge
    crate(q.of(K::Plaster), f, -.46f, -.06f, .755f, .775f, .10f, .56f, cloth, 0);
    curtain(q.of(K::Plaster), f, -.46f, -.10f, .36f, .77f, .57f, .025f, .11f, cloth, true);
    smooth(q.of(K::Plaster), from, .3f);
    k.solid(f, -.52f, .52f, 0, .78f, 0, .55f);
}
void dressForm(Storey& k, const Vec3& foot, const Vec3& cloth, int dressed) {
    NyPart& q = k.w.h.thing(foot);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3.0f; beam(m, foot + kUp * .14f, foot + Vec3(std::sin(a) * .22f, .02f, std::cos(a) * .22f), .012f, kIron * 1.8f); }
    rod(m, foot + kUp * .1f, foot + kUp * .86f, .014f, .014f, kSteel, 6);
    const size_t from = p.verts.size();
    const Vec3 body = dressed == 1 ? cloth : dressed == 2 ? cloth * 1.05f : kLinen * .8f;
    if (dressed == 2) lathe(p, foot, { { .34f, .10f }, { .30f, .40f }, { .20f, .84f }, { .125f, 1.06f } }, cloth, 14);
    lathe(p, foot, { { .13f, .82f }, { .165f, .92f }, { .118f, 1.08f }, { .150f, 1.26f }, { .165f, 1.34f }, { .12f, 1.42f }, { .055f, 1.46f } }, body, 14);
    smooth(p, from, .2f);
    lathe(p, foot, { { .052f, 1.45f }, { .048f, 1.53f }, { .02f, 1.55f }, { 0, 1.57f } }, kOak, 9);
    k.w.s.out.solid(foot + kUp * .6f, Vec3(.16f, .6f, .16f), Surface::Default);
}

void ladder(Storey& k, const Face& f) {
    Mesh& m = k.part(f).of(K::Wood);
    for (float e : { -1.0f, 1.0f }) for (float x : { -.24f, .24f }) beam(m, f.at(x, 0, .40f + .38f * e), f.at(x * .7f, 1.75f, .40f), .022f, kOak);
    for (int i = 1; i < 6; ++i) { const float y = .29f * (float)i, d = .40f + .38f * (1 - y / 1.75f); crate(m, f, -.22f, .22f, y, y + .025f, d - .05f, d + .05f, kOak * 1.1f, 0); }
    k.solid(f, -.26f, .26f, 0, 1.75f, .02f, .80f);
}
void pots(Storey& k, const Face& f, int n) {
    for (int i = 0; i < n; ++i) lathe(k.part(f).of(K::Metal), f.at(-.3f + .28f * (float)i, 0, .3f + .1f * (float)(i & 1)), { { .11f, 0 }, { .12f, .22f }, { .105f, .22f }, { .10f, .18f }, { 0, .18f } }, i & 1 ? kSteel : kWhitewash, 10);
}
// -------------------------------------------------------------- small parts ---
// Last of all, on what wall is left.
void hang(Fit& f, const Taste& t, int count) {
    Storey& k = f.k;
    const int sun = f.sun() < 0 ? 0 : f.sun();
    for (int i = 0; i < count; ++i) {
        const float w = k.g.in(.55f, t.fine ? 1.15f : .85f);
        const Fit::Put p = f.wall((sun + 1 + i % 3) & 3, w + .3f, .06f, 0, i < 3 ? .5f : .2f, 1.9f);
        if (p) painting(k.w.h, p.f, 0, 1.62f - .38f * w, w, w * (i & 1 ? 1.25f : .72f), (Picture)k.g.n(8), t.fine ? kGold : t.wood);
    }
}
void roomLamp(Fit& f, float power, const Taste& t) {
    const float cu = f.u(.5f), cv = f.v(.5f);
    if (t.fine) pendant(f.k.w.h, f.k.w.h.at(cu, f.b.y1, cv), .55f, f.area() > 22 ? .42f : .26f, f.k.g.chance(.5f) ? Light::Tiers : Light::Lantern, power);
    else if (f.k.g.chance(.5f)) dish(f.k.w, cu, f.b.y1, cv, power, t.cloth * .8f, .75f);
    else globe(f.k.w, cu, f.b.y1, cv, .15f, power, .42f);
}

Fit::Put singleBed(Fit& f, const Vec3& blanket, int first, const char* who, float from, float to, float prefer) {
    const Fit::Put p = f.any(first, .94f, 2.08f, .0f, prefer, .8f, -1);
    if (!p) return p;
    bed(f.k.w, p.f, Bed::Cot, blanket);
    if (who) hoursOf(f.k.spot(p.f, 0, 1.0f, FolkAct::SitDoze, TowerUse::Bed, who), from, to);
    return p;
}
Fit::Put doubleBed(Fit& f, const Taste& t, bool two, const People& p, int first) {
    Storey& k = f.k;
    Fit::Put q = f.any(first, 1.86f, 2.08f, .30f, .5f, 1.1f, .64f);
    if (!q) q = f.any(first, 1.86f, 2.08f, .30f, .5f, .8f, .64f);         // its head to a window, then
    if (!q) q = f.any(first, 1.86f, 2.08f, .62f, .02f, 1.1f, -1);        // or its side to a wall
    if (!q) {
        q = singleBed(f, t.blanket, first, p.a, p.bed, p.up);
        if (two && q) singleBed(f, t.blanket, first, p.b, p.bed - .5f, p.up);
        return q;
    }
    bed(k.w, q.f, Bed::Hotel, t.blanket);
    const bool both = q.f.len > 1.5f;
    const float side = both ? 1.0f : q.f.len;
    for (float e : { -1.17f, 1.17f }) if (both || e * side > 0) nightTable(k, q.f, e, t.wood, e > 0 || two);
    if (p.a) hoursOf(k.spot(q.f, .42f * side, 1.0f, FolkAct::SitDoze, TowerUse::Bed, p.a), p.bed, p.up);
    if (two) hoursOf(k.spot(q.f, -.40f * side, both ? 1.0f : 1.5f, FolkAct::SitDoze, TowerUse::Bed, p.b ? p.b : p.a), p.bed - .5f, p.up + .25f);
    if (!both) q.f.len = 1.3f * side;
    return q;
}
void supper(Fit& f, const Taste& t, const People& p, float tu, float tv) {
    Storey& k = f.k;
    const int heads = 1 + (p.b ? 1 : 0) + p.children, side = heads > 4 || t.fine ? 3 : heads > 2 ? 2 : 1;
    float hx = side == 3 ? .98f : side == 2 ? .62f : .40f;
    const float hz = side == 3 ? .46f : .38f;
    const float turn = f.longU() ? kToFront : kToRight;
    int n = side;
    Fit::Put q = f.stand(hx, hz + .55f, .16f, turn, tu, tv);
    if (!q) q = f.stand(hx, hz + .55f, .16f, turn + kToRight, tu, tv);
    if (!q && side > 1) { n = side - 1; hx = n == 2 ? .62f : .40f; q = f.stand(hx, hz + .50f, .12f, turn, tu, tv); if (!q) q = f.stand(hx, hz + .50f, .12f, turn + kToRight, tu, tv); }
    if (!q) return;
    NyPart& o = k.part(q.f);
    Mesh &w = o.of(K::Wood), &c = o.of(K::Plaster);
    crate(w, q.f, -hx, hx, .71f, .75f, -hz, hz, t.wood * 1.1f, 0);
    for (float x : { -hx + .07f, hx - .07f }) for (float d : { -hz + .07f, hz - .07f }) beam(w, q.f.at(x, 0, d), q.f.at(x, .71f, d), .03f, t.wood * .85f);
    if (!t.fine) crate(c, q.f, -hx - .01f, hx + .01f, .752f, .757f, -hz - .01f, hz + .01f, t.cloth * 1.3f, 0);
    k.solid(q.f, -hx, hx, 0, .75f, -hz, hz);
    const size_t from = k.out.spots.size();
    spotsAround(k, q.f, hx, hz, n, false, t.chairs, t.chairs == Seat::Slat ? t.wood : t.cloth2, FolkAct::SitEat, TowerUse::Home, p.a);
    const size_t have = k.out.spots.size() - from;
    for (size_t i = 0; i < have; ++i) {
        const float x = hx * (2 * ((float)(i % (size_t)n) + .5f) / (float)n - 1), d = i < (size_t)n ? -.6f * hz : .6f * hz;
        if ((int)i < heads || t.fine) plateAt(c, q.f.at(x, .758f, d), .11f, (int)i < heads ? Vec3(.42f, .26f, .10f) : kPaper);
        if ((int)i < heads) glassAt(o.of(K::Metal), q.f.at(x + .17f, .758f, d * .8f), .11f, Vec3(.40f, .36f, .28f));
    }
    // Together at table in the evening; those who go out have had their coffee here in the morning.
    size_t sit = 0;
    for (size_t i = 0; i < have && sit < (size_t)heads; ++i)
        if (f.reach(k.out.spots[from + i].pos)) { if (sit != i) std::swap(k.out.spots[from + sit], k.out.spots[from + i]); ++sit; }
    k.out.spots.resize(from + sit);
    for (size_t i = 0; i < sit; ++i) {
        TowerSpot& s = k.out.spots[from + i];
        s.what = i == 0 ? p.a : i == 1 && p.b ? p.b : "child";
        hoursOf(s, p.supper, p.supper + .75f);
    }
    for (size_t i = 0; i < std::min(sit, (size_t)2); ++i) {
        TowerSpot s = k.out.spots[from + i];
        s.act = i ? FolkAct::SitDrink : FolkAct::SitEat; s.seed += 77u;
        hoursOf(s, p.up + .35f, p.away - .1f);
        k.out.spots.push_back(s);
    }
    dish(k.w, k.t.inPlan(q.f.o).x, f.b.y1, k.t.inPlan(q.f.o).z, 45, t.cloth2, 1.15f);
}

// ------------------------------------------------------------------- rooms ---
void hallOf(Fit& f, const Taste& t) {
    Storey& k = f.k;
    if (const Fit::Put p = f.any(f.door() + 1, 1.0f, .30f, .60f, .5f, 1.9f)) {            // coats on hooks, boots under them
        NyPart& q = k.part(p.f);
        bar(q.of(K::Wood), p.f, -.48f, .48f, 1.62f, 1.72f, 0, .03f, t.wood, 0);
        bar(q.of(K::Wood), p.f, -.48f, .48f, 1.86f, 1.89f, 0, .26f, t.wood, 0);
        static const Vec3 c[5] = { { .30f, .22f, .12f }, { .06f, .07f, .10f }, { .34f, .07f, .06f }, { .16f, .20f, .14f }, { .44f, .40f, .34f } };
        const int n = 2 + k.g.n(3);
        for (int i = 0; i < n; ++i) {
            const float x = -.38f + .76f * ((float)i + .5f) / (float)n;
            Mesh& m = q.of(K::Plaster);
            const size_t from = m.verts.size();
            curtain(m, p.f, x - .10f, x + .10f, .70f + .1f * (float)(i % 3), 1.62f, .09f, .03f, .10f, c[k.g.n(5)], false);
            smooth(m, from, .1f);
            lathe(m, p.f.at(x, 1.89f, .13f), { { .14f, 0 }, { .145f, .012f }, { .08f, .025f }, { .07f, .10f }, { 0, .10f } }, c[k.g.n(5)] * .8f, 9);
        }
        for (int i = 0; i < 3; ++i) crate(q.of(K::Plaster), p.f, -.36f + .28f * (float)i, -.27f + .28f * (float)i, .0f, .10f, .05f, .28f, kLeather * (1.0f + .5f * (float)i), kNoFoot);
    }
    if (f.area() > 4.5f)
        if (const Fit::Put p = f.any(f.door() + 3, .80f, .34f, .60f, .5f, 1.6f)) {
            NyPart& q = k.part(p.f);
            Mesh& w = q.of(K::Wood);
            bar(w, p.f, -.40f, .40f, .72f, .76f, .01f, .32f, t.wood, 0);
            for (float x : { -.36f, .36f }) beam(w, p.f.at(x, 0, .28f), p.f.at(x, .72f, .28f), .018f, t.wood);
            block(q.of(K::Plaster), p.f.at(-.18f, .80f, .17f), p.f.r * .09f, kUp * .04f, p.f.n * .09f, kBlack);
            rod(q.of(K::Plaster), p.f.at(-.27f, .87f, .17f), p.f.at(-.09f, .87f, .17f), .018f, .018f, kBlack, 6);
            papers(q.of(K::Plaster), p.f, .15f, .76f, .17f, 3, (uint32_t)(k.n * 17 + f.room));
            mirrorOn(k.w, p.f, -.30f, .30f, 1.05f, 1.85f, t.wood);
            k.solid(p.f, -.40f, .40f, 0, .76f, 0, .33f);
            if (k.g.chance(.35f)) k.act(p.f, .1f, .75f, TowerAct::Read, "Look through the letters", 500 + k.n * 8 + f.room % 8, .6f);
        }
    if (f.area() > 9 && f.longU() == (f.sun() == 1 || f.sun() == 3))
        if (const Fit::Put p = f.wall(f.sun() < 0 ? 0 : f.sun(), .9f, .8f, .3f, .5f, .6f)) {      // at the window at its end
            const Face c = shifted(p.f, 0, .42f);
            chair(k.part(c), c, Seat::Club, t.cloth);
        }
    globe(k.w, f.u(.5f), f.b.y1, f.v(.5f), .12f, 45, .20f);
}

void livingOf(Fit& f, const Taste& t, const People& p, bool eats, bool cooks, bool sleeps) {
    Storey& k = f.k;
    const int sun = f.sun() < 0 ? 0 : f.sun();
    if (cooks) {
        const float len = f.area() > 16 ? 2.5f : 2.15f;
        Fit::Put q = f.any(f.door(), len, .64f, .85f, .0f, 2.1f);
        if (q) {
            kitchenRun(k, q.f, len, t.doors, kSlate * 1.8f, true);
            TowerSpot& s = k.spot(q.f, -.5f * len + .34f, 1.0f, FolkAct::Cook, TowerUse::Home, p.cook ? p.cook : p.b ? p.b : p.a, true);
            s.table = .9f; hoursOf(s, p.supper - .8f, p.supper);
        }
    }
    if (sleeps) doubleBed(f, t, p.b != nullptr, p, sun + 1);
    // What the seats look at, and the seats across from it.
    const int show = k.g.n(4);
    const float wide = clampf(.42f * std::sqrt(f.area()), 1.5f, t.fine ? 2.5f : 2.1f);
    Fit::Put sofa_ = f.any(sun + (k.g.chance(.5f) ? 1 : 3), wide, .92f, .80f, .5f, 1.4f);
    if (!sofa_) sofa_ = f.any(sun, wide > 1.6f ? 1.6f : 1.5f, .92f, .60f, .5f, .8f);
    if (sofa_) {
        const Face s = shifted(sofa_.f, 0, .48f);
        const float w = std::min(sofa_.f.len, wide);
        sofa(k.w, s, w, t.cloth);
        const float after = p.supper + .85f;
        hoursOf(k.spot(s, -.25f * w, .10f, k.g.chance(.5f) ? FolkAct::SitPaper : FolkAct::SitBook, TowerUse::Home, p.a), after, p.bed);
        if (p.b) hoursOf(k.spot(s, .25f * w, .10f, FolkAct::SitCrossed, TowerUse::Home, p.b), after, p.bed - .6f);
        if (p.stays) hoursOf(k.spot(s, .22f * w, .10f, FolkAct::SitDrink, TowerUse::Home, p.b ? p.b : p.a), 14.0f, p.supper - 1.0f);
        if (k.g.chance(.8f) && sofa_.wall != sun) painting(k.w.h, sofa_.f, 0, 1.25f, .55f * w, .42f * w, t.picture, t.fine ? kGold : t.wood);
        float tu, tv;
        shareOf(f, s.at(0, 0, .95f), tu, tv);
        const bool aside = (sofa_.wall & 1) != 0;
        const float a = .28f * w, c = .26f;
        if (const Fit::Put m = f.stand(aside ? c : a, aside ? a : c, .30f, kToFront, tu, tv)) {
            const Vec3 o = k.t.inPlan(m.f.o);
            lowTable(k, o.x, o.z, aside ? c : a, aside ? a : c, t.wood * 1.1f);
        }
        const int over = across(sofa_.wall);
        auto facing_ = [&](float wide_, float deep, float high) { Fit::Put q = f.wall(over, wide_, deep, .6f, .5f, high); return q ? q : f.any(over, wide_, deep, .6f, .5f, high); };
        if (t.fine && f.area() > 20) { if (const Fit::Put q = facing_(1.76f, .40f, 1.3f)) { fireplace(k, q.f, kMarble * .9f); painting(k.w.h, q.f, 0, 1.55f, .95f, .75f, k.g.chance(.5f) ? Picture::Portrait : t.picture, kGold); } }
        else if (show < 3) { if (const Fit::Put q = facing_(1.04f, .50f, .85f)) television(k, q.f, t.wood); }
        else if (const Fit::Put q = facing_(1.14f, .46f, .8f)) gramophone(k, q.f, t.wood);
    }
    if (eats) supper(f, t, p, sun == 1 ? .8f : sun == 3 ? .2f : .3f, sun == 0 ? .25f : sun == 2 ? .75f : .5f);
    for (int i = 0; i < t.books; ++i) if (const Fit::Put q = f.any(sun + 2 + i, t.fine ? 1.6f : 1.1f, .37f, .60f, i ? .15f : .85f, 2.0f)) bookcase(k, q.f, t.fine ? 1.6f : 1.1f, t.fine ? 6 : 5, t.wood);
    // A deep chair by the window with a lamp over it.
    if (f.area() > 12)
        if (const Fit::Put q = f.wall(sun, 1.3f, .95f, .40f, k.g.chance(.5f) ? .08f : .92f, .6f)) {
            const Face c = shifted(q.f, .18f, .48f);
            chair(k.part(c), c, Seat::Club, t.cloth2 * 1.3f);
            floorLamp(k, q.f.at(-.45f, 0, .30f), kLinen, 30);
            k.solid(c, -.40f, .40f, 0, .45f, -.38f, .38f);
            hoursOf(k.spot(c, 0, .08f, FolkAct::SitRead, TowerUse::Home, p.children ? "grandmother" : p.a), p.children || p.stays ? 9.5f : p.home, p.children ? 12.5f : p.supper - .1f);
        }
    if (const Fit::Put q = f.any(sun, .5f, .5f, .56f, .97f, .6f)) {
        shrub(k.w, q.f.at(0, 0, .25f), t.fine ? 1.5f : 1.0f, .24f, t.cloth2, kLeafCol);
        k.act(q.f, 0, .85f, TowerAct::Water, "Water the plant", k.g.n(1000), .6f);
    }
    rug(k.w, f.u(.5f) - .30f * (f.b.u1 - f.b.u0), f.u(.5f) + .30f * (f.b.u1 - f.b.u0), f.v(.5f) - .28f * (f.b.v1 - f.b.v0), f.v(.5f) + .28f * (f.b.v1 - f.b.v0), k.y + .004f, t.field, t.border);
    roomLamp(f, f.area() > 20 ? 95.0f : 70.0f, t);
    hang(f, t, t.fine ? 4 : 2);
}

void kitchenOf(Fit& f, const Taste& t, const People& p, bool eats) {
    Storey& k = f.k;
    const float most = std::max(f.b.u1 - f.b.u0, f.b.v1 - f.b.v0);
    Fit::Put q;
    for (float len = std::min(3.4f, most - .5f); !q && len > 1.94f; len -= .3f) {
        q = f.any(f.longU() ? 0 : 1, len, .64f, .75f, .0f, 2.1f);
        if (!q) continue;
        kitchenRun(k, q.f, len, t.doors, kSlate * 1.8f, true);
        TowerSpot& s = k.spot(q.f, -.5f * len + .34f, 1.0f, FolkAct::Cook, TowerUse::Home, p.cook ? p.cook : p.b ? p.b : p.a, true);
        s.table = .9f; hoursOf(s, p.supper - .9f, p.supper);
        if (p.stays) { TowerSpot& w = k.spot(q.f, .1f, 1.0f, FolkAct::Wipe, TowerUse::Home, p.cook ? p.cook : p.b ? p.b : p.a, true); w.table = .9f; hoursOf(w, 9.0f, 11.0f); }
    }
    if (eats) supper(f, t, p, .5f, .5f);
    else if (f.area() > 14) {                                        // a cook's kitchen: a block to work at, pans over it
        const float hu = f.longU() ? .95f : .42f, hv = f.longU() ? .42f : .95f;
        if (const Fit::Put s = f.stand(hu, hv, .80f)) {
            const Face o = f.longU() ? s.f : turnedBack(k.at(k.t.inPlan(s.f.o).x, k.t.inPlan(s.f.o).z, kToRight));
            NyPart& w = k.part(o);
            crate(w.of(K::Wood), o, -.95f, .95f, .84f, .92f, -.42f, .42f, kOak * 1.4f, 0);
            crate(w.of(K::Wood), o, -.88f, .88f, .12f, .84f, -.35f, .35f, t.doors, kNoFoot);
            for (int i = 0; i < 3; ++i) lathe(w.of(K::Metal), o.at(-.5f + .5f * (float)i, 1.86f - .03f * (float)i, 0), { { .10f, 0 }, { .13f + .02f * (float)i, .11f }, { .11f, .10f }, { 0, .02f } }, kCopper, 12);
            rod(w.of(K::Metal), o.at(-.75f, 2.15f, 0), o.at(.75f, 2.15f, 0), .012f, .012f, kSteel, 6);
            for (float x : { -.7f, .7f }) beam(w.of(K::Metal), o.at(x, 2.15f, 0), o.at(x, f.b.y1 - k.y, 0), .008f, kSteel);
            for (int i = 0; i < 3; ++i) beam(w.of(K::Metal), o.at(-.5f + .5f * (float)i, 1.95f, 0), o.at(-.5f + .5f * (float)i, 2.15f, 0), .006f, kSteel);
            plateAt(w.of(K::Plaster), o.at(.35f, .925f, .05f), .14f, Vec3(.46f, .28f, .10f));
            crate(w.of(K::Wood), o, -.5f, -.1f, .92f, .94f, -.15f, .12f, kOak, 0);
            for (int i = 0; i < 4; ++i) ball(w.of(K::Plaster), o.at(-.40f + .08f * (float)i, .97f, .02f * (float)(i & 1)), Vec3(.034f, .032f, .034f), i & 1 ? kRed : kBottle * 2.5f, 5, 7);
            k.solid(o, -.95f, .95f, 0, .92f, -.42f, .42f);
        }
    }
    if (const Fit::Put s = f.any(f.door() + 1, .9f, .32f, .55f, .8f, 1.8f)) rack(k, s.f, -.45f, .45f, 1.8f, .32f, 3, kWhitewash);
    if (f.area() > 8) tubes(k.w, f.u(.5f), f.b.y1, f.v(.5f), 1.2f, f.longU(), 75);
    else globe(k.w, f.u(.5f), f.b.y1, f.v(.5f), .14f, 60, .12f);
}
void diningOf(Fit& f, const Taste& t, const People& p) {
    Storey& k = f.k;
    supper(f, t, p, .5f, .5f);
    if (const Fit::Put q = f.any(f.door() + 1, 1.5f, .48f, .60f, .5f, 1.4f)) {
        chest(k, q.f, 1.5f, t.wood, false);
        painting(k.w.h, q.f, 0, 1.25f, 1.0f, .62f, t.picture, t.fine ? kGold : t.wood);
        for (float x : { -.5f, .5f }) shadeOf(k.part(q.f), q.f.at(x, .86f, .22f), .42f, .13f, kLinen);
    }
    if (const Fit::Put q = f.any(f.door() + 3, 1.0f, .40f, .55f, .5f, 2.0f)) {                // china behind glass
        stock(k.w.h, q.f, -.5f, .5f, .80f, 3, .36f, .30f, Goods::Tins, t.wood);
        bar(k.part(q.f).of(K::Wood), q.f, -.5f, .5f, 0, .80f, .02f, .38f, t.wood * 1.1f, kNoFoot);
        k.solid(q.f, -.5f, .5f, 0, 1.9f, 0, .38f);
    }
}
void bedroomOf(Fit& f, const Taste& t, const People& p, bool second) {
    Storey& k = f.k;
    f.reach(k.w.h.at(f.u(.5f), k.y, f.v(.5f)), .6f);              // a narrow one is walked down to its middle
    const int sun = f.sun() < 0 ? 0 : f.sun();
    const Fit::Put b = doubleBed(f, t, p.b != nullptr && !second, p, sun + (k.g.chance(.5f) ? 1 : 3));
    if (b) {
        k.act(b.f, b.f.len > 1.5f ? -1.25f : std::fabs(b.f.len) > 1.1f ? 1.0f * b.f.len : .87f * b.f.len, 1.15f, TowerAct::Bed, "Lie down on the bed", k.n * 100 + f.room, .9f);
        if (b.wall != sun) painting(k.w.h, b.f, 0, 1.45f, .7f, .5f, t.picture, t.wood);
    }
    const float robe = f.area() > 12 ? 1.7f : 1.1f;
    if (const Fit::Put q = f.any(f.door() + 1, robe, .60f, .65f, .9f, 2.1f)) wardrobe(k, q.f, robe, t.wood);
    else if (const Fit::Put r = f.any(f.door(), .9f, .60f, .60f, .9f, 2.1f)) wardrobe(k, r.f, .9f, t.wood);
    if (const Fit::Put q = f.any(sun + 2, .95f, .48f, .60f, .5f, 1.6f)) {
        chest(k, q.f, .95f, t.wood, true);
        if (p.b && p.stays) hoursOf(k.spot(q.f, 0, .85f, FolkAct::Counter, TowerUse::Home, p.b, true), 8.3f, 8.9f);
    }
    if (const Fit::Put q = f.any(sun, .5f, .5f, .3f, .9f, .6f)) {
        const Face c = shifted(q.f, 0, .26f);
        chair(k.part(c), c, Seat::Slat, t.wood);
        clothesOn(k, c, 0, .02f, .47f, (uint32_t)(k.n * 31 + f.room));
    }
    roomLamp(f, 55, t);
    if (t.fine) hang(f, t, 2);
}
void childOf(Fit& f, const Taste& t, int first, int count) {
    Storey& k = f.k;
    const int sun = f.sun() < 0 ? 0 : f.sun();
    static const Vec3 cover[4] = { { .52f, .12f, .08f }, { .10f, .28f, .46f }, { .60f, .46f, .12f }, { .16f, .38f, .24f } };
    int beds = 0;
    if (count > 1 && f.area() < 11)
        if (const Fit::Put q = f.any(sun + 1, .94f, 2.08f, .0f, .95f, 1.9f, -1)) {
            bed(k.w, q.f, Bed::Bunk, cover[(first + k.n) & 3]);
            for (int i = 0; i < 2; ++i) hoursOf(k.spot(q.f, 0, .8f + .4f * (float)i, FolkAct::SitDoze, TowerUse::Bed, "child"), 20.5f + .5f * (float)i, 7);
            beds = 2;
        }
    for (; beds < std::max(1, count) && beds < 3; ++beds) if (!singleBed(f, cover[(first + beds + k.n) & 3], sun + 1 + 2 * (beds & 1), count ? "child" : nullptr, 20.5f + .5f * (float)beds, 7.1f, .95f)) break;
    if (const Fit::Put q = f.any(sun, 1.0f, .52f, .75f, .5f, .8f)) {          // homework before the window
        NyPart& o = k.part(q.f);
        crate(o.of(K::Wood), q.f, -.5f, .5f, .66f, .70f, .02f, .52f, t.wood * 1.3f, 0);
        for (float x : { -.45f, .45f }) for (float d : { .06f, .48f }) beam(o.of(K::Wood), q.f.at(x, 0, d), q.f.at(x, .66f, d), .022f, t.wood);
        papers(o.of(K::Plaster), q.f, 0, .70f, .30f, 4, (uint32_t)(k.n + f.room));
        k.solid(q.f, -.5f, .5f, 0, .70f, 0, .52f);
        const Face c = turnedBack(shifted(q.f, 0, .86f));
        chair(k.part(c), c, Seat::Slat, cover[(first + 2) & 3]);
        if (count) { TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitTable, TowerUse::Home, "child"); s.table = .70f; hoursOf(s, 15.8f, 17.3f); }
    }
    if (const Fit::Put q = f.any(f.door() + 1, 1.1f, .37f, .5f, .5f, 1.2f)) {
        bookcase(k, q.f, 1.1f, 2, t.wood * 1.2f);
        NyPart& o = k.part(q.f);
        for (int i = 0; i < 4; ++i) {                            // a bear, a drum, blocks
            const float x = -.38f + .25f * (float)i;
            const Vec3 c = q.f.at(x, .84f, .18f);
            if (i == 0) { ball(o.of(K::Plaster), c + kUp * .10f, Vec3(.08f, .10f, .07f), kCard * 1.1f, 5, 9); ball(o.of(K::Plaster), c + kUp * .25f, Vec3(.065f, .06f, .06f), kCard * 1.15f, 5, 9); for (float e : { -.05f, .05f }) ball(o.of(K::Plaster), c + kUp * .31f + q.f.r * e, Vec3(.022f, .022f, .015f), kCard, 3, 6); }
            else if (i == 1) lathe(o.of(K::Plaster), c, { { .09f, 0 }, { .09f, .12f }, { 0, .12f } }, cover[k.n & 3], 12);
            else crate(o.of(K::Wood), shifted(q.f, x, .18f, .84f), -.05f, .05f, 0, .10f, -.05f, .05f, cover[(i + k.n) & 3], 0);
        }
        bill(k.w, q.f, 0, 1.3f, .5f, .7f, (uint32_t)(k.n * 5 + first));
    }
    if (count) if (const Fit::Put q = f.floor()) hoursOf(k.spot(q.f, 0, 0, FolkAct::Kneel, TowerUse::Home, "child"), 17.3f, 18.5f);
    globe(k.w, f.u(.5f), f.b.y1, f.v(.5f), .17f, 55, .35f);
}
void studyOf(Fit& f, const Taste& t, const People& p) {
    Storey& k = f.k;
    const int sun = f.sun() < 0 ? across(f.door()) : f.sun();
    const float wide = f.area() > 13 ? 1.7f : 1.25f;
    Fit::Put place = f.any(sun, wide, 1.98f, .75f, .5f, .8f, .5f);
    if (!place) place = f.any(sun, wide, 1.98f, .75f, .02f, .8f, -1);
    if (place) {          // the chair between the wall and the desk
        const Face d = shifted(place.f, 0, 1.95f);
        desk(k.w, d, wide, t.fine ? Desk::Boss : Desk::Clerk, false);
        const Face c = shifted(place.f, 0, .55f);
        deskChair(k.w, c, t.cloth2);
        if (f.reach(c.o)) {
            TowerSpot& s = k.spot(c, 0, 0, FolkAct::SitRead, TowerUse::Home, p.a);
            s.table = .76f; s.seat = .48f; hoursOf(s, p.supper + .8f, p.supper + 2.6f);
        }
        k.act(turnedBack(d), .2f, -.55f, TowerAct::Read, "Read what lies on the desk", 600 + k.n * 4 + f.room % 4, .8f);
    }
    for (int i = 0; i < 2 + (t.fine ? 1 : 0); ++i) if (const Fit::Put q = f.any(f.door() + 1 + 2 * i, 1.6f, .37f, .6f, i == 2 ? .1f : .5f, 2.1f)) bookcase(k, q.f, 1.6f, 6, t.wood);
    if (const Fit::Put q = f.any(sun, .9f, .9f, .4f, .95f, .8f)) {
        const Face c = shifted(q.f, 0, .46f);
        chair(k.part(c), c, Seat::Club, t.cloth2 * 1.4f);
        k.solid(c, -.40f, .40f, 0, .45f, -.38f, .38f);
    }
    roomLamp(f, 60, t);
}
void bathOf(Fit& f, const Taste& t) {
    Storey& k = f.k;
    const int away = across(f.door());
    Fit::Put tub;
    if (f.area() > 4.3f) tub = f.any(away, 1.70f, .76f, .60f, .5f, .5f);
    if (tub) {
        bathtub(k.w, tub.f, -.83f, .83f);
        k.act(tub.f, 0, 1.16f, TowerAct::Bath, "Take a bath", 0, .6f);
    } else if (const Fit::Put s = f.any(away, .86f, .84f, .60f, .02f, .5f)) {
        NyPart& q = k.part(s.f);
        crate(q.of(K::Stone), s.f, -.43f, .43f, 0, .09f, .01f, .84f, kTileWhite, kNoFoot);
        shower(k.w, s.f, 0);
        rod(q.of(K::Metal), s.f.at(-.43f, 2.0f, .82f), s.f.at(.43f, 2.0f, .82f), .012f, .012f, kChrome, 6);
        curtain(q.of(K::Plaster), s.f, -.43f, -.08f, .14f, 1.98f, .82f, .03f, .12f, t.cloth * 1.5f, true);
        k.act(s.f, 0, 1.24f, TowerAct::Bath, "Take a shower", 1, .6f);
    }
    Fit::Put p = f.any(away, .46f, .66f, .45f, .95f, .8f);
    if (!p) p = f.any(away, .44f, .66f, .30f, .5f, .8f);
    if (p) toilet(k.w, p.f, 0);
    Fit::Put w = f.any(away + 1, .56f, .47f, .60f, .5f, 1.8f);
    if (!w) w = f.any(away + 1, .52f, .47f, .56f, .5f, .8f);
    if (w) {
        basin(k.w, w.f, 0, w.wall != f.sun());
        k.act(w.f, 0, .84f, TowerAct::Wash, "Wash your face", 0, .5f);
    }
    if (const Fit::Put q = f.any(away, .6f, .12f, .5f, .5f, 1.5f)) {           // towels on a bar
        NyPart& o = k.part(q.f);
        rod(o.of(K::Metal), q.f.at(-.3f, 1.2f, .07f), q.f.at(.3f, 1.2f, .07f), .010f, .010f, kChrome, 6);
        for (float x : { -.14f, .14f }) bar(o.of(K::Plaster), q.f, x - .12f, x + .12f, .72f, 1.21f, .055f, .085f, x < 0 ? t.cloth * 1.4f : kLinen, 0);
    }
    globe(k.w, f.u(.5f), f.b.y1, f.v(.5f), .12f, 50, .12f);
}
void storeOf(Fit& f, const Taste& t) {
    Storey& k = f.k;
    for (int i = 0; i < 2; ++i) {
        const int w = i ? f.door() + 1 : across(f.door());
        const float len = std::min(2.2f, f.len(w & 3) - .3f);
        if (len < .8f) continue;
        if (const Fit::Put q = f.any(w, len, .42f, .60f, .5f, 2.0f)) rack(k, q.f, -.5f * len, .5f * len, 2.0f, .42f, i ? 1 : 0, t.wood);
    }
    globe(k.w, f.u(.5f), f.b.y1, f.v(.5f), .10f, 40, .10f);
}

void furnish(Storey& k, const Flat& f, const Taste& t, const People& p, const Before& before) {
    const bool kitchen = f.find(Part::Kitchen) >= 0, dining = f.find(Part::Dining) >= 0, bedroom = f.find(Part::Bedroom) >= 0;
    int nurseries = 0, seen = 0, slept = 0;
    for (const Cell& c : f.cells) nurseries += c.part == Part::Child;
    const Cell* cook = kitchen ? &f.cells[(size_t)f.find(Part::Kitchen)] : nullptr;
    const bool eatsIn = cook && (cook->u1 - cook->u0) * (cook->v1 - cook->v0) > 13 && std::min(cook->u1 - cook->u0, cook->v1 - cook->v0) > 2.6f;
    for (const Cell& c : f.cells) {
        Fit at(k, c);
        convector(k, c.room);
        if (before) before(at, c);
        switch (c.part) {
        case Part::Hall:    hallOf(at, t); break;
        case Part::Living:  livingOf(at, t, p, !dining && !eatsIn, !kitchen, !bedroom); break;
        case Part::Dining:  diningOf(at, t, p); break;
        case Part::Kitchen: kitchenOf(at, t, p, eatsIn && !dining); break;
        case Part::Bath:    bathOf(at, t); break;
        case Part::Bedroom: {
            People q = p;
            if (slept) { q.a = c.name && !std::strcmp(c.name, "Housekeeper") ? "housekeeper" : p.guest; q.stays = false; }
            bedroomOf(at, t, q, slept++ > 0);
            break;
        }
        case Part::Child: {
            // The children shared out among their rooms.
            const int rest = std::max(0, p.children - seen), n = nurseries > 1 ? (rest + 1) / 2 : rest;
            childOf(at, t, seen, n);
            seen += n;
            break;
        }
        case Part::Study:   studyOf(at, t, p); break;
        case Part::Work:    break;                              // whoever asked for it furnishes it, in `before`
        default:            storeOf(at, t); break;
        }
    }
}

} } } // namespace pm::nytower::homes
