// NyCivicGear.cpp - what a hospital, a stage, a school and a fire house work with.
#include "NyCivicThings.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nyciv {
using namespace nymesh;
using Dice = nyshop::Dice;

// ----------------------------------------------------------------- hospital ---
void drip(Works& w, const Face& f, float x, float d) {
    NyPart& q = w.h.things.at(f.at(x, 0, d));
    Mesh& m = q.of(K::Metal);
    const Vec3 o = f.at(x, 0, d);
    for (int i = 0; i < 4; ++i) {
        const float a = HALF_PI * (float)i + .4f;
        beam(m, o + kUp * .06f, o + Vec3(std::sin(a), 0, std::cos(a)) * .24f + kUp * .04f, .012f, kChrome);
    }
    rod(m, o + kUp * .05f, o + kUp * 1.95f, .012f, .010f, kChrome, 5);
    beam(m, o + kUp * 1.93f - f.r * .13f, o + kUp * 1.93f + f.r * .13f, .008f, kChrome);
    lathe(q.of(K::Plaster), o + f.r * .12f, { { .02f, 1.62f }, { .055f, 1.68f }, { .055f, 1.86f }, { .015f, 1.92f } }, Vec3(.60f, .66f, .66f), 8);
    beam(q.of(K::Paper), o + f.r * .12f + kUp * 1.62f, o - f.r * .10f + kUp * .95f, .004f, kPaper);
}
void vitals(Works& w, const Face& f, float x, float d) {
    const Face g = shifted(f, x, d);
    Mesh& m = w.thing(g).of(K::Metal);
    lathe(m, g.o, { { .24f, 0 }, { .22f, .05f }, { .03f, .08f }, { .03f, 1.22f } }, kWhitewash, 9);
    crate(m, g, -.24f, .24f, 1.20f, 1.52f, -.14f, .0f, kWhitewash * .9f, 0);
    monitorOn(w, g, 0, 1.22f, .44f, .02f, 2);
    crate(m, g, -.20f, .20f, .72f, .80f, -.14f, .14f, kWhitewash, 0);
}
void trolley(Works& w, const Face& f, const Vec3& col, int load) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    for (float x : { -.34f, .34f })
        for (float d : { -.2f, .2f }) {
            rod(m, f.at(x, .08f, d), f.at(x, .92f, d), .012f, .012f, kChrome, 5);
            ball(m, f.at(x, .05f, d), Vec3(.04f, .05f, .04f), kBlack, 3, 6);
        }
    for (float y : { .30f, .86f }) crate(m, f, -.37f, .37f, y, y + .025f, -.24f, .24f, col, 0);
    Dice g((uint32_t)load * 77u + 5u);
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 4; ++i) {
            const float x = -.27f + .18f * (float)i, y = k ? .885f : .325f;
            if (load == 1)
                lathe(p, f.at(x, y, g.in(-.1f, .1f)), { { .045f, 0 }, { .045f, .10f }, { .02f, .13f }, { .02f, .16f }, { 0, .16f } },
                        i & 1 ? Vec3(.30f, .14f, .04f) : kPaper, 7);
            else if (load == 2)
                crate(p, f, x - .07f, x + .07f, y, y + g.in(.05f, .14f), -.15f, .12f, i & 1 ? kMint : kLinen);
            else
                lathe(p, f.at(x, y, 0), { { .02f, .01f }, { .085f, .02f }, { .08f, .012f }, { 0, .008f } }, kTileWhite, 9);
        }
    solidOn(w.s, f, -.36f, .36f, 0, .9f, -.23f, .23f, Surface::ThinMetal);
}
void wheelchair(Works& w, const Face& f) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    crate(c, f, -.21f, .21f, .46f, .50f, -.20f, .22f, kNavy * 2.0f, 0);
    crate(c, f, -.21f, .21f, .55f, .92f, -.24f, -.21f, kNavy * 2.0f, 0);
    for (float e : { -.27f, .27f }) {
        Vec3 last = f.at(e, .60f, -.08f);
        for (int i = 1; i <= 12; ++i) {
            const float a = TWO_PI * (float)i / 12.0f;
            const Vec3 p = f.at(e, .30f + .30f * std::cos(a), -.08f + .30f * std::sin(a));
            beam(m, last, p, .014f, kBlack);
            if (i % 3 == 0) beam(m, f.at(e, .30f, -.08f), p, .004f, kChrome);
            last = p;
        }
        rod(m, f.at(e * .8f, .30f, -.22f), f.at(e * .8f, .98f, -.24f), .012f, .012f, kChrome, 5);
        beam(m, f.at(e * .8f, .98f, -.24f), f.at(e * .8f, .98f, -.38f), .014f, kBlack);
        beam(m, f.at(e * .85f, .70f, -.22f), f.at(e * .85f, .70f, .16f), .018f, kSlate);
        beam(m, f.at(e * .8f, .46f, .22f), f.at(e * .7f, .14f, .42f), .012f, kChrome);
        crate(m, f, e < 0 ? -.23f : .05f, e < 0 ? -.05f : .23f, .11f, .13f, .36f, .54f, kSlate, 0);
        ball(m, f.at(e * .8f, .07f, .24f), Vec3(.03f, .07f, .07f), kBlack, 4, 7);
    }
}
void theatreLamp(Works& w, const Vec3& from, float drop) {
    NyPart& q = w.h.things.at(from);
    Mesh& m = q.of(K::Metal);
    const Vec3 c = from - kUp * drop, side = w.s.plan.r;
    rod(m, from, from - kUp * (.45f * drop), .04f, .04f, kWhitewash, 8);
    beam(m, from - kUp * (.45f * drop), c + side * .55f + kUp * .28f, .03f, kWhitewash);
    beam(m, c + side * .55f + kUp * .28f, c + kUp * .10f, .025f, kWhitewash);
    lathe(m, c, { { .46f, -.04f }, { .48f, .02f }, { .30f, .12f }, { 0, .15f } }, kWhitewash, 16);
    lathe(m, c, { { 0, -.05f }, { .46f, -.04f } }, kSteel, 16);
    for (int i = 0; i < 7; ++i) {
        const float a = TWO_PI * (float)i / 6.0f, r = i == 6 ? 0.0f : .29f;
        ball(q.glow, c + Vec3(std::sin(a) * r, -.055f, std::cos(a) * r), Vec3(.10f, .025f, .10f), kDay, 3, 9);
    }
    w.h.lamp(c - kUp * .25f, 170, 9, kDay);
}
void operatingTable(Works& w, const Face& f) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    crate(m, f, -.30f, .30f, 0, .08f, -.45f, .45f, kSteel);
    crate(m, f, -.13f, .13f, .08f, .78f, -.18f, .18f, kChrome);
    crate(m, f, -.28f, .28f, .78f, .84f, -1.0f, 1.0f, kSteel, 0);
    crate(c, f, -.27f, .27f, .84f, .92f, -1.0f, .55f, kSlate * 1.3f, 0);
    crate(c, f, -.27f, .27f, .84f, .92f, .58f, 1.0f, kSlate * 1.3f, 0);
    const size_t from = c.verts.size();
    crate(c, f, -.42f, .42f, .55f, .95f, -.6f, .5f, Vec3(.20f, .42f, .40f), 0);
    smooth(c, from, .2f);
    solidOn(w.s, f, -.32f, .32f, 0, .92f, -1.0f, 1.0f, Surface::Metal);
}

// ------------------------------------------------------------- an audience ---
void tipSeats(Works& w, const Face& f, float x0, float x1, const Vec3& cloth, const Vec3& wood, bool up) {
    if (x0 > x1) std::swap(x0, x1);
    // Hundreds of these: a back with a rolled top, a seat, one arm between two.
    const int n = std::max(1, (int)std::lround((x1 - x0) / .56f));
    const float p = (x1 - x0) / (float)n;
    for (int i = 0; i <= n; ++i) {
        const float a = x0 + p * (float)i;
        NyPart& q = w.h.things.at(f.at(a, 0, 0));
        Mesh &c = q.of(K::Plaster), &o = q.of(K::Wood);
        bar(o, f, a - .025f, a + .025f, 0, .62f, -.22f, .18f, wood, kNoFoot);
        if (i == n) break;
        const float l = a + .03f, r = a + p - .03f;
        const Vec3 b0 = f.at(l, .30f, -.20f), b1 = f.at(r, .30f, -.20f), t0 = f.at(l, .92f, -.32f), t1 = f.at(r, .92f, -.32f), k = f.n * .07f;
        facing(c, f.n, b0 + k, b1 + k, t1 + k, t0 + k, cloth);
        facing(o, -f.n, b0, b1, t1, t0, wood);
        facing(c, kUp, t0, t1, t1 + k, t0 + k, cloth * 1.2f);
        if (up) {
            facing(c, f.n, f.at(l, .40f, -.05f), f.at(r, .40f, -.05f), f.at(r, .82f, -.16f), f.at(l, .82f, -.16f), cloth * .75f);
        } else {
            facing(c, kUp, f.at(l, .45f, .20f), f.at(r, .45f, .20f), f.at(r, .42f, -.14f), f.at(l, .42f, -.14f), cloth * 1.1f);
            facing(c, f.n, f.at(l, .36f, .20f), f.at(r, .36f, .20f), f.at(r, .45f, .20f), f.at(l, .45f, .20f), cloth * .8f);
        }
    }
    solidOn(w.s, f, x0, x1, 0, .62f, -.26f, .06f);
}
void pewRow(Works& w, const Face& f, float x0, float x1, const Vec3& wood) {
    if (x0 > x1) std::swap(x0, x1);
    Mesh& m = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Wood);
    crate(m, f, x0, x1, .42f, .46f, -.18f, .22f, wood, 0);
    block(m, f.at(.5f * (x0 + x1), .72f, -.24f), f.r * (.5f * (x1 - x0)), kUp * .24f - f.n * .03f, f.n * .018f + kUp * .003f, wood);
    crate(m, f, x0, x1, .95f, .99f, -.36f, -.22f, wood * 1.1f, 0);
    for (float x : { x0, x1 }) { crate(m, f, x - .03f, x + .03f, 0, 1.0f, -.32f, .22f, wood * .85f, kNoFoot); }
    solidOn(w.s, f, x0, x1, 0, .46f, -.30f, .22f);
    solidOn(w.s, f, x0, x1, .46f, .98f, -.32f, -.2f);
}
void spotlight(Works& w, const Vec3& at, const Vec3& to, const Vec3& light, float k) {
    NyPart& q = w.h.things.at(at);
    Mesh& m = q.of(K::Metal);
    const Vec3 d = normalize(to - at), x = normalizeSafe(cross(kUp, d), w.s.plan.r);
    rod(m, at - d * (.20f * k), at + d * (.16f * k), .10f * k, .12f * k, kBlack, 8);
    beam(m, at + x * (.14f * k), at + kUp * (.22f * k) + x * (.14f * k), .012f, kSlate);
    beam(m, at - x * (.14f * k), at + kUp * (.22f * k) - x * (.14f * k), .012f, kSlate);
    beam(m, at + kUp * (.22f * k) - x * (.14f * k), at + kUp * (.22f * k) + x * (.14f * k), .012f, kSlate);
    const Vec3 y = cross(d, x), c = at + d * (.21f * k), rim = at + d * (.165f * k);     // the lens is domed
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8.0f, b = TWO_PI * (float)(i + 1) / 8.0f;
        tri(q.glow, d, c, rim + (x * std::cos(a) + y * std::sin(a)) * (.10f * k), rim + (x * std::cos(b) + y * std::sin(b)) * (.10f * k), light * .9f);
    }
    for (float e : { -1.0f, 1.0f })
        facing(m, y * e + d, c + y * (e * .115f * k) - x * (.11f * k), c + y * (e * .115f * k) + x * (.11f * k),
                c + d * (.16f * k) + y * (e * .19f * k) + x * (.13f * k), c + d * (.16f * k) + y * (e * .19f * k) - x * (.13f * k), kBlack);
}
void piano(Works& w, const Face& f, bool grand) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Wood), &p = q.of(K::Plaster);
    const Vec3 lac(.022f, .020f, .020f);
    // The player sits at -d; keys along x at d = 0, the body beyond.
    crate(m, f, -.76f, .76f, .62f, .72f, 0, .30f, lac, 0);
    crate(p, f, -.62f, .62f, .72f, .735f, .02f, .17f, kLinen * 1.05f, 0);
    for (int i = 0; i < 35; ++i)
        if ((i % 7) != 2 && (i % 7) != 6)
            bar(p, turnedBack(f), -.62f + 1.24f * ((float)i + .85f) / 35.0f, -.62f + 1.24f * ((float)i + 1.2f) / 35.0f, .735f, .748f, -.17f, -.075f,
                    kBlack, 0);
    for (float e : { -.76f, .70f }) crate(m, f, e, e + .06f, .62f, .80f, 0, .30f, lac, 0);
    if (grand) {
        // The curve of a grand: long on the bass side.
        std::vector<Vec3> o;
        const float side[9][2] = { { -.76f, .30f }, { .76f, .30f }, { .76f, .72f }, { .60f, 1.05f }, { .30f, 1.25f }, { .02f, 1.45f },
            { -.22f, 1.72f }, { -.50f, 1.86f }, { -.76f, 1.74f } };
        for (auto& c : side) o.push_back(f.at(c[0], 0, c[1]));
        if (cross(o[1] - o[0], o[2] - o[1]).y > 0) std::reverse(o.begin(), o.end());
        const float y = f.o.y;
        prism(m, o, y + .66f, y + .95f, lac, &lac);
        Vec3 mid;
        for (const Vec3& a : o) mid += a * (1.0f / 9.0f);
        // The lid stands up on its prop, hinged on the bass side.
        std::vector<Vec3> lid;
        for (const Vec3& a : o) {
            const float x = dot(a - f.o, f.r) + .76f;
            lid.push_back(Vec3(a.x, y + .97f, a.z) - f.r * (x * .32f) + kUp * (x * .74f));
        }
        const Vec3 up = normalize(f.r * .74f + kUp * .68f);
        for (size_t i = 1; i + 1 < lid.size(); ++i) {
            tri(m, up, lid[0], lid[i], lid[i + 1], lac * 1.3f);
            tri(m, -up, lid[0] - up * .02f, lid[i] - up * .02f, lid[i + 1] - up * .02f, lac * 2.2f);
        }
        rod(m, f.at(.62f, .95f, .55f), f.at(.40f, 1.60f, .55f), .012f, .012f, kBrass, 5);
        for (int i = 0; i < 14; ++i) {
            const float x = -.66f + .09f * (float)i;
            beam(q.of(K::Bronze), f.at(x, .955f, .45f), f.at(x + .04f, .955f, 1.62f - .75f * std::max(0.0f, x + .5f)), .004f, kBrass);
        }
        for (const float* c : { side[0], side[1], side[7] })
            lathe(m, f.at(c[0] * .84f, 0, c[1] + (c[1] > 1 ? -.15f : .12f)), { { .035f, 0 }, { .03f, .06f }, { .06f, .55f }, { .075f, .66f } }, lac,
                    8);
        block(m, f.at(0, 1.06f, .42f), f.r * .36f, kUp * .13f + f.n * .04f, f.n * .012f, lac * 1.5f);
        papers(p, shifted(f, 0, .36f, .95f), 0, 0, 0, 1, 5);
        solidOn(w.s, f, -.76f, .76f, 0, 1.0f, .0f, 1.3f);
        solidOn(w.s, f, -.76f, .0f, 0, 1.0f, 1.3f, 1.8f);
    } else {
        crate(m, f, -.76f, .76f, 0, 1.28f, .30f, .62f, lac * 1.4f);
        crate(m, f, -.79f, .79f, 1.28f, 1.32f, .26f, .64f, lac, 0);
        for (float e : { -.70f, .70f }) beam(m, f.at(e, 0, .06f), f.at(e, .62f, .06f), .03f, lac);
        solidOn(w.s, f, -.76f, .76f, 0, 1.3f, .0f, .62f);
    }
    crate(m, f, -.42f, .42f, .44f, .52f, -.62f, -.28f, kLeather, 0);
    for (float x : { -.36f, .36f })
        for (float d : { -.57f, -.33f }) beam(m, f.at(x, 0, d), f.at(x, .44f, d), .02f, lac);
}
void drums(Works& w, const Face& f, const Vec3& shell) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    auto drum_ = [&](const Vec3& c, float r, float high) {
        lathe(m, c, { { r, 0 }, { r, high } }, shell, 14);
        lathe(m, c, { { r, high - .03f }, { r + .015f, high - .03f }, { r + .015f, high + .01f }, { r - .01f, high + .01f } }, kChrome, 14);
        lathe(p, c, { { r - .01f, high }, { 0, high + .004f } }, kLinen, 14);
    };
    rod(m, f.at(0, .28f, -.18f), f.at(0, .28f, .22f), .28f, .28f, shell, 18); // the bass drum on its side
    for (float d : { -.195f, .20f }) rod(m, f.at(0, .28f, d), f.at(0, .28f, d + .03f), .295f, .295f, kChrome, 18);
    rod(p, f.at(0, .28f, .23f), f.at(0, .28f, .236f), .27f, .27f, kLinen, 18);
    drum_(f.at(-.17f, .62f, .05f), .15f, .20f);
    drum_(f.at(.18f, .62f, .05f), .17f, .22f);
    drum_(f.at(.50f, .22f, -.40f), .21f, .40f);
    drum_(f.at(-.42f, .52f, -.38f), .18f, .14f);
    rod(m, f.at(-.42f, 0, -.38f), f.at(-.42f, .52f, -.38f), .012f, .012f, kChrome, 5);
    for (int i = 0; i < 3; ++i) {
        const Vec3 c = i == 0 ? f.at(-.72f, .88f, -.15f) : i == 1 ? f.at(-.45f, 1.18f, .28f) : f.at(.62f, 1.10f, .22f);
        rod(m, Vec3(c.x, f.o.y, c.z), c, .012f, .010f, kChrome, 5);
        for (int k = 0; k < 3; ++k) {
            const float a = TWO_PI * (float)k / 3.0f;
            beam(m, Vec3(c.x, f.o.y + .28f, c.z), Vec3(c.x + .2f * std::sin(a), f.o.y + .01f, c.z + .2f * std::cos(a)), .008f, kChrome);
        }
        lathe(m, c, { { i ? .25f : .19f, 0 }, { .05f, .02f }, { .03f, .045f }, { 0, .05f } }, kBrass * 1.2f, 16);
        lathe(m, c, { { 0, -.004f }, { i ? .25f : .19f, -.002f } }, kBrass, 16);
    }
    lathe(p, f.at(0, 0, -.72f), { { .17f, 0 }, { .02f, .05f }, { .02f, .44f }, { .18f, .46f }, { .18f, .53f }, { 0, .54f } }, kBlack, 10);
    solidOn(w.s, f, -.6f, .7f, 0, .9f, -.55f, .28f, Surface::ThinMetal);
}
void doubleBass(Works& w, const Face& f) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Wood);
    const Vec3 body(.30f, .115f, .04f);
    // A front and a back of one outline, a band between; leans a little back.
    const float shape[12][2] = { { 0, .18f }, { .24f, .20f }, { .33f, .34f }, { .33f, .52f }, { .22f, .68f }, { .22f, .78f }, { .27f, .92f },
        { .24f, 1.08f }, { .10f, 1.22f }, { .03f, 1.26f }, { 0, 1.26f }, { 0, 1.26f } };
    auto at = [&](int i, float side, float d) { return f.at(side * shape[i][0], shape[i][1], d - .12f * shape[i][1]); };
    const size_t from = m.verts.size();
    for (float e : { -1.0f, 1.0f })
        for (int i = 0; i < 9; ++i) {
            sheet(m, f.n, f.at(0, shape[i][1], .11f - .12f * shape[i][1]), at(i, e, .10f), at(i + 1, e, .10f),
                    f.at(0, shape[i + 1][1], .11f - .12f * shape[i + 1][1]), body);
            sheet(m, -f.n, f.at(0, shape[i][1], -.09f - .12f * shape[i][1]), at(i, e, -.08f), at(i + 1, e, -.08f),
                    f.at(0, shape[i + 1][1], -.09f - .12f * shape[i + 1][1]), body * .8f);
            facing(m,
                    f.r * e + kUp * (i < 3 ? -.4f
                                            : i > 6 ? .4f
                                                    : 0.0f),
                    at(i, e, -.08f), at(i, e, .10f), at(i + 1, e, .10f), at(i + 1, e, -.08f), body * .7f);
        }
    smooth(m, from, .8f);
    block(m, f.at(0, 1.28f, -.02f), f.r * .022f, kUp * .42f - f.n * .05f, f.n * .016f, kBlack);
    block(m, f.at(0, 1.78f, -.09f), f.r * .035f, kUp * .10f - f.n * .012f, f.n * .025f, body);
    for (float x : { -.018f, -.006f, .006f, .018f }) beam(q.of(K::Chrome), f.at(x, .45f, .115f), f.at(x * .6f, 1.72f, -.055f), .0025f, kChrome);
    bar(m, shifted(f, 0, .045f), -.07f, .07f, .60f, .70f, 0, .05f, kOak, 0);
    rod(q.of(K::Chrome), f.at(0, 0, .02f), f.at(0, .20f, .0f), .006f, .012f, kChrome, 5);
    for (float e : { -.10f, .10f }) block(m, f.at(e, .66f, .028f), f.r * .012f, kUp * .09f - f.n * .011f, f.n * .003f, kBlack);
    solidOn(w.s, f, -.3f, .3f, 0, 1.2f, -.2f, .14f);
}
void saxophone(Works& w, const Face& f) {
    Mesh& m = w.thing(f).of(K::Metal);
    const size_t from = m.verts.size();
    Vec3 last = f.at(-.10f, 1.02f, -.02f);
    float r0 = .012f;
    const float way[9][3] = { { -.06f, 1.06f, .014f }, { 0, 1.02f, .018f }, { .02f, .80f, .026f }, { .04f, .58f, .034f }, { .06f, .42f, .042f },
        { .12f, .34f, .048f }, { .19f, .38f, .054f }, { .23f, .52f, .064f }, { .26f, .66f, .10f } };
    for (auto& p : way) {
        const Vec3 e = f.at(p[0], p[1], 0);
        rod(m, last, e, r0, p[2], kBrass * 1.25f, 8);
        last = e;
        r0 = p[2];
    }
    smooth(m, from, .5f);
    for (int i = 0; i < 6; ++i) ball(m, f.at(.02f + .006f * (float)i, .92f - .075f * (float)i, .034f), Vec3(.018f, .018f, .012f), kBrass, 3, 6);
    for (int k = 0; k < 3; ++k) {
        const float a = TWO_PI * (float)k / 3.0f;
        beam(m, f.at(.08f, .30f, 0), f.at(.08f + .2f * std::sin(a), .01f, .2f * std::cos(a)), .010f, kBlack);
    }
}
void microphone(Works& w, const Face& f, float high) {
    Mesh& m = w.thing(f).of(K::Metal);
    lathe(m, f.o, { { .15f, 0 }, { .14f, .025f }, { .012f, .04f }, { .010f, high - .05f } }, kChrome, 10);
    const size_t from = m.verts.size();
    blob(m, f.at(0, high + .03f, 0), f.r * .045f, kUp * .075f, f.n * .038f, kChrome, 6, 9);
    smooth(m, from, .4f);
    for (int i = 0; i < 3; ++i) bar(m, f, -.046f, .046f, high - .01f + .035f * (float)i, high - .002f + .035f * (float)i, .0f, .041f, kSlate, 0);
}
void cloche(Works& w, const Face& f, float r, const Vec3& cloth, int chairs, const Vec3& wood, bool candle) {
    NyPart& q = w.thing(f);
    roundTable(q, f.o, r, cloth, true);
    w.s.out.solid(f.o + kUp * .37f, Vec3(.72f * r, .37f, .72f * r), Surface::Wood);
    for (int i = 0; i < chairs; ++i) {
        const float a = TWO_PI * (float)i / (float)chairs + .3f;
        const Vec3 d = f.r * std::sin(a) + f.n * std::cos(a);
        const Face c{ f.o + d * (r + .28f), cross(d * -1.0f, kUp), d * -1.0f, 0 };
        chair(q, c, Seat::Slat, wood);
        if (r > .5f) {
            lathe(q.of(K::Plaster), f.o + d * (r - .17f) + kUp * .755f, { { .06f, 0 }, { .12f, .014f }, { .06f, .006f }, { 0, .006f } }, kTileWhite,
                    9);
            lathe(q.of(K::Metal), f.o + d * (r - .30f) + c.r * .14f + kUp * .755f,
                    { { .03f, 0 }, { .005f, .01f }, { .005f, .07f }, { .035f, .10f }, { .03f, .15f } }, Vec3(.36f, .40f, .42f), 7);
        }
    }
    const Vec3 t = f.o + kUp * .755f;
    if (candle) {
        lathe(q.of(K::Enamel), t, { { .05f, 0 }, { .055f, .05f }, { .05f, .05f }, { 0, .02f } }, kRed * .7f, 8);
        lathe(q.glow, t, { { .012f, .05f }, { .018f, .075f }, { 0, .12f } }, Vec3(1.0f, .55f, .16f), 6);
    } else {
        lathe(q.of(K::Plaster), t, { { .05f, 0 }, { .06f, .06f }, { .03f, .12f }, { .04f, .16f } }, kTileWhite, 9);
        for (int i = 0; i < 6; ++i) {
            const float a = TWO_PI * (float)i / 6.0f;
            blob(q.of(K::Plaster), t + Vec3(.07f * std::sin(a), .24f + .02f * (float)(i & 1), .07f * std::cos(a)), Vec3(.04f, 0, 0), kUp * .035f,
                    Vec3(0, 0, .04f), i & 1 ? kRed : kLinen, 3, 6);
        }
    }
}

// ------------------------------------------------------------------- school ---
void pupilDesk(Works& w, const Face& f, uint32_t seed) {
    // One piece: a sloping lid on an iron frame, the seat behind on the same rail.
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &o = q.of(K::Wood);
    const Vec3 wood(.40f, .25f, .12f);
    block(o, f.at(0, .70f, .30f), f.r * .29f, kUp * .012f + f.n * .002f, f.n * .21f - kUp * .025f, wood);
    crate(o, f, -.27f, .27f, .56f, .66f, .12f, .48f, wood * .7f, 0);
    crate(o, f, -.20f, .20f, .42f, .45f, -.44f, -.06f, wood, 0);
    block(o, f.at(0, .68f, -.45f), f.r * .20f, kUp * .10f - f.n * .02f, f.n * .012f, wood);
    for (float x : { -.22f, .22f }) {
        beam(m, f.at(x, 0, .14f), f.at(x, .58f, .20f), .014f, kSlate);
        beam(m, f.at(x, .03f, .38f), f.at(x, .03f, -.40f), .014f, kSlate);
        beam(m, f.at(x * .8f, 0, -.32f), f.at(x * .8f, .42f, -.26f), .014f, kSlate);
        beam(m, f.at(x * .8f, .43f, -.40f), f.at(x * .8f, .72f, -.46f), .012f, kSlate);
    }
    Dice g(seed);
    if (g.chance(.6f)) {
        block(q.of(K::Plaster), f.at(g.in(-.08f, .08f), .722f, .28f), f.r * .10f, kUp * .008f, f.n * .135f - kUp * .016f,
                g.chance(.5f) ? kNavy * 3.0f : kRed * .8f);
    }
    if (g.chance(.4f))
        block(q.of(K::Plaster), f.at(.1f, .10f, -.62f), f.r * .15f, kUp * .10f, f.n * .08f, g.chance(.5f) ? kMint * .5f : Vec3(.5f, .3f, .05f));
    solidOn(w.s, f, -.27f, .27f, 0, .70f, .12f, .50f);
}
void blackboard(Works& w, const Face& f, float cx, float wide, int lesson) {
    NyPart& q = w.h.things.at(f.at(cx, 0, 0));
    Mesh &p = q.of(K::Plaster), &o = q.of(K::Wood);
    const float a = .5f * wide, y0 = .92f, y1 = 2.12f, d = .045f;
    const Vec3 chalk(.66f, .67f, .62f);
    crate(o, f, cx - a - .07f, cx + a + .07f, y0 - .07f, y1 + .07f, 0, .035f, kOak, 0);
    panel(q.of(K::SlateBoard), f, cx - a, cx + a, y0, y1, .040f, Vec3(.03f, .065f, .05f));
    bar(o, f, cx - a, cx + a, y0 - .11f, y0 - .07f, 0, .12f, kOak, 0);
    for (int i = 0; i < 4; ++i)
        rod(p, f.at(cx - a + .3f + .2f * (float)i, y0 - .06f, .08f), f.at(cx - a + .37f + .2f * (float)i, y0 - .06f, .08f), .006f, .006f,
                i == 2 ? Vec3(.7f, .4f, .4f) : chalk, 5);
    crate(p, f, cx + a - .5f, cx + a - .36f, y0 - .07f, y0 - .03f, .04f, .10f, kNavy * 2.0f, 0);
    auto stroke = [&](float x0, float ya, float x1, float yb) { beam(p, f.at(cx + x0, ya, d), f.at(cx + x1, yb, d), .006f, chalk); };
    if (lesson == 0) { // sums
        const char* rows[4] = { "12 X 12", "7 X 8", "144 X 5", "36 X 25" };
        for (int i = 0; i < 4; ++i) {
            written(p, f, cx - .55f * a, y1 - .27f - .26f * (float)i, .15f, .8f * a, rows[i], d, chalk);
            stroke(-.12f * a, y1 - .23f - .26f * (float)i, .02f * a, y1 - .23f - .26f * (float)i);
            stroke(-.12f * a, y1 - .18f - .26f * (float)i, .02f * a, y1 - .18f - .26f * (float)i);
        }
        for (int i = 0; i < 24; ++i) {
            const float t = TWO_PI * (float)i / 24.0f, e = TWO_PI * (float)(i + 1) / 24.0f;
            stroke(.55f * a + .36f * std::cos(t), 1.5f + .36f * std::sin(t), .55f * a + .36f * std::cos(e), 1.5f + .36f * std::sin(e));
        }
        stroke(.55f * a, 1.5f, .55f * a + .36f, 1.5f);
        stroke(.55f * a, 1.5f, .55f * a + .18f, 1.81f);
        stroke(.55f * a, 1.5f, .55f * a - .3f, 1.3f);
    } else if (lesson == 1) { // the river, its tide and its bridges
        written(p, f, cx - .35f * a, y1 - .24f, .16f, 1.1f * a, "THE EAST RIVER", d, chalk);
        for (int i = 0; i < 16; ++i) {
            const float x0 = -a + 2 * a * (float)i / 16.0f + .05f, x1 = x0 + 2 * a / 16.0f - .01f;
            stroke(x0, 1.25f + .04f * std::sin(1.9f * (float)i), x1, 1.25f + .04f * std::sin(1.9f * (float)(i + 1)));
            if (i < 15) stroke(x0, 1.08f + .03f * std::sin(1.4f * (float)i), x1, 1.08f + .03f * std::sin(1.4f * (float)(i + 1)));
        }
        for (float t : { -.35f, .35f }) {
            stroke(t * a, 1.2f, t * a, 1.72f);
            stroke(t * a + .05f, 1.2f, t * a + .05f, 1.72f);
        }
        stroke(-.9f * a, 1.38f, .9f * a, 1.38f);
        for (int i = 0; i < 12; ++i) {
            auto dip = [&](int k) {
                const float s = -.35f + .7f * (float)k / 12.0f;
                return 1.42f + 2.3f * s * s;
            };
            stroke((-.35f + .7f * (float)i / 12.0f) * a, dip(i), (-.35f + .7f * (float)(i + 1) / 12.0f) * a, dip(i + 1));
            if (i) stroke((-.35f + .7f * (float)i / 12.0f) * a, dip(i), (-.35f + .7f * (float)i / 12.0f) * a, 1.38f);
        }
        stroke(-.35f * a, 1.7f, -.9f * a, 1.38f);
        stroke(.35f * a, 1.7f, .9f * a, 1.38f);
    } else { // staves and notes
        for (int s = 0; s < 2; ++s)
            for (int l = 0; l < 5; ++l)
                stroke(-.9f * a, 1.62f - .52f * (float)s + .06f * (float)l, .9f * a, 1.62f - .52f * (float)s + .06f * (float)l);
        for (int i = 0; i < 15; ++i) {
            const float x = (-.75f + .11f * (float)i) * a, y = 1.60f - .52f * (float)(i & 1) + .03f * (float)((i * 5) % 9);
            ball(p, f.at(cx + x, y, d), Vec3(.028f, .022f, .012f), chalk, 3, 7);
            stroke(x + .025f, y, x + .025f, y + .19f);
        }
    }
}
void terrestrial(Works& w, const Face& f, float y, float r) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    lathe(m, f.at(0, y, 0), { { .5f * r, 0 }, { .45f * r, .1f * r }, { .06f * r, .2f * r }, { .06f * r, .4f * r } }, kBrass, 9);
    const Vec3 c = f.at(0, y + 1.45f * r, 0);
    const size_t from = p.verts.size();
    ball(p, c, Vec3(r, r, r), Vec3(.08f, .22f, .36f), 9, 16);
    // Land: patches of the sphere, a little proud of it.
    for (int i = 0; i < 9; ++i)
        for (int k = 0; k < 16; ++k) {
            const float n = std::sin(1.7f * (float)i + .9f) + std::sin(.9f * (float)k + .6f * (float)i) + .6f * std::cos(1.9f * (float)k);
            if (n < .55f || i == 0 || i == 8) continue;
            auto at = [&](int a, int b) {
                const float u = PI * (float)a / 9.0f, v = TWO_PI * (float)b / 16.0f;
                return c + Vec3(std::sin(u) * std::sin(v), -std::cos(u), std::sin(u) * std::cos(v)) * (1.012f * r);
            };
            facing(p, at(i, k) + at(i + 1, k + 1) - c * 2.0f, at(i, k), at(i, k + 1), at(i + 1, k + 1), at(i + 1, k),
                    n > 1.4f ? Vec3(.50f, .40f, .20f) : Vec3(.20f, .36f, .14f));
        }
    smooth(p, from, .5f);
    Vec3 last = c - kUp * (1.12f * r);
    for (int i = 1; i <= 8; ++i) {
        const float a = PI * (float)i / 8.0f;
        const Vec3 e = c - kUp * (1.12f * r * std::cos(a)) + f.r * (1.12f * r * std::sin(a));
        beam(m, last, e, .03f * r, kBrass);
        last = e;
    }
}
void hoop(Works& w, const Face& f, float cx) {
    NyPart& t = w.h.things.at(f.at(cx, 0, 1.0f));
    Mesh &m = t.of(K::Metal), &p = t.of(K::Plaster);
    for (float x : { -.5f, .5f }) {
        beam(m, f.at(cx + x, 3.7f, 0), f.at(cx + x, 3.7f, 1.15f), .03f, kSteel);
        beam(m, f.at(cx + x, 2.7f, 0), f.at(cx + x, 3.7f, 1.1f), .025f, kSteel);
    }
    crate(p, f, cx - .9f, cx + .9f, 2.9f, 3.95f, 1.15f, 1.19f, kWhitewash, 0);
    for (float x : { -.29f, .27f }) bar(p, f, cx + x, cx + x + .025f, 3.08f, 3.5f, 1.19f, 1.195f, kRed, 0);
    for (float y : { 3.08f, 3.48f }) bar(p, f, cx - .29f, cx + .29f, y, y + .025f, 1.19f, 1.196f, kRed, 0);
    const Vec3 c = f.at(cx, 3.05f, 1.19f + .15f + .225f);
    Vec3 rim[13];
    for (int i = 0; i <= 12; ++i) {
        const float a = TWO_PI * (float)i / 12.0f;
        rim[i] = c + f.r * (.225f * std::sin(a)) + f.n * (.225f * std::cos(a));
        if (i) beam(m, rim[i - 1], rim[i], .010f, Vec3(.62f, .20f, .04f));
    }
    for (int i = 0; i < 12; ++i) {
        const Vec3 lo = c - kUp * .42f + (rim[(i + 2) % 12] - c) * .55f, l2 = c - kUp * .42f + (rim[(i + 10) % 12] - c) * .55f;
        beam(p, rim[i], lo, .004f, kLinen);
        beam(p, rim[i], l2, .004f, kLinen);
    }
    beam(m, f.at(cx, 3.05f, 1.19f), f.at(cx, 3.05f, 1.36f), .03f, kRed);
}
void wallBars(Works& w, const Face& f, float x0, float x1) {
    if (x0 > x1) std::swap(x0, x1);
    Mesh& m = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Wood);
    const int n = std::max(1, (int)std::lround((x1 - x0) / .95f));
    for (int i = 0; i <= n; ++i) {
        const float x = lerpf(x0, x1, (float)i / (float)n);
        crate(m, f, x - .02f, x + .02f, 0, 2.6f, 0, .16f, kOak, kNoFoot);
    }
    for (int k = 0; k < 14; ++k)
        rod(m, f.at(x0, .18f + .175f * (float)k, .11f), f.at(x1, .18f + .175f * (float)k, .11f), .018f, .018f, kOak * 1.4f, 5);
    solidOn(w.s, f, x0, x1, 0, 2.6f, 0, .16f);
}

// ------------------------------------------------------------------ on wheels ---
namespace {
struct Section {
    float d, y0, y1, half;
}; // a slice of a body: where along it, sill, top, half width
void hull(Mesh& m, const Face& f, const std::vector<Section>& s, const Vec3& col) {
    const size_t from = m.verts.size();
    auto ring = [&](const Section& k, int i) { // eight corners: a box with its edges taken off
        const float e = .10f * (k.y1 - k.y0), x = k.half;
        const float px[8] = { -x, -x, -x + .8f * e, x - .8f * e, x, x, x - e, -x + e },
                    py[8] = { k.y0 + e, k.y1 - e, k.y1, k.y1, k.y1 - e, k.y0 + e, k.y0, k.y0 };
        return f.at(px[i & 7], py[i & 7], -k.d);
    };
    for (size_t a = 0; a + 1 < s.size(); ++a)
        for (int i = 0; i < 8; ++i) {
            const Vec3 mid = f.at(0, .25f * (s[a].y0 + s[a].y1 + s[a + 1].y0 + s[a + 1].y1), -.5f * (s[a].d + s[a + 1].d)), p = ring(s[a], i),
                       q = ring(s[a], i + 1), r = ring(s[a + 1], i + 1), t = ring(s[a + 1], i);
            facing(m, (p + q + r + t) * .25f - mid, p, q, r, t, col);
        }
    for (int e = 0; e < 2; ++e) {
        const Section& k = e ? s.back() : s.front();
        for (int i = 1; i < 7; ++i) tri(m, f.n * (e ? -1.0f : 1.0f), ring(k, 0), ring(k, i), ring(k, i + 1), col);
    }
    smooth(m, from, .80f);
}
void wheel(NyPart& q, const Face& f, float x, float d, float r, float wide) {
    const float e = x < 0 ? -1.0f : 1.0f;
    rod(q.of(K::Moulded), f.at(x - e * wide, r, -d), f.at(x, r, -d), r, r, kRubber, 16);
    rod(q.of(K::Brushed), f.at(x, r, -d), f.at(x + e * .015f, r, -d), .62f * r, .55f * r, kSteel, 12);
    for (int i = 0; i < 5; ++i) {
        const float a = TWO_PI * (float)i / 5.0f;
        ball(q.of(K::Metal), f.at(x + e * .02f, r + .28f * r * std::cos(a), -d + .28f * r * std::sin(a)), Vec3(.02f, .02f, .02f), kSlate, 2, 5);
    }
}
}
void vehicle(Works& w, const Face& f, Wheels kind) {
    NyPart& q = w.h.form(inPlan(w.s.plan, f.o).x, inPlan(w.s.plan, f.o).z);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    const Vec3 glass(.045f, .06f, .075f);
    auto side = [&](float e) { return Face{ f.o, f.n * -e, f.r * e, 0 }; }; // a flank: x runs along the car, toward the nose on one side
    auto along_ = [&](float e, float d) { return e * d; };                  // f.n * -d in that frame
    auto flank = [&](Mesh& t, float e, float d0, float d1, float y0, float y1, float out, const Vec3& c) {
        const Face g = side(e);
        const float a = along_(e, d0), b = along_(e, d1);
        panel(t, g, std::min(a, b), std::max(a, b), y0, y1, out, c);
    };
    auto lampPair = [&](float d, float x, float y, const Vec3& c, float n) {
        for (float e : { -1.0f, 1.0f }) {
            rod(m, f.at(e * x, y, -d - .02f * n), f.at(e * x, y, -d + .02f * n), .10f, .10f, kChrome, 10);
            ball(q.glow, f.at(e * x, y, -d + .025f * n), Vec3(.075f, .075f, .075f), c * .5f, 4, 8);
        }
    };
    if (kind == Wheels::Patrol) {
        const Vec3 blue = kNavy * 1.6f, white = kWhitewash;
        hull(m, f,
                { { 0, .42f, .70f, .78f }, { .14f, .30f, .78f, .88f }, { 1.45f, .26f, .92f, .92f }, { 3.7f, .26f, .96f, .92f },
                        { 4.75f, .32f, .92f, .88f }, { 4.92f, .44f, .80f, .80f } },
                blue);
        hull(m, f, { { 1.45f, .90f, .96f, .80f }, { 2.10f, .90f, 1.40f, .68f }, { 3.35f, .92f, 1.42f, .68f }, { 4.02f, .92f, 1.00f, .78f } }, white);
        for (float e : { -1.0f, 1.0f }) {
            flank(m, e, 2.05f, 2.68f, .99f, 1.30f, .755f, glass);
            flank(m, e, 2.76f, 3.32f, .99f, 1.30f, .755f, glass);
            flank(m, e, 1.62f, 3.5f, .42f, .86f, .932f, white);
            written(p, side(e), along_(e, 2.55f), .56f, .20f, 1.2f, "PATROL", .94f, kNavy);
        }
        const Vec3 a = f.at(0, 1.16f, -1.74f), n = normalize(kUp * .65f + f.n * .5f), t = cross(n, f.r);
        block(m, a + n * .045f, f.r * .64f, t * .28f, n * .004f, glass);
        const Vec3 b = f.at(0, 1.20f, -3.70f), nb = normalize(kUp * .67f - f.n * .42f), tb = cross(nb, f.r);
        block(m, b + nb * .05f, f.r * .62f, tb * .30f, nb * .004f, glass);
        for (float d : { .95f, 3.95f })
            for (float e : { -.93f, .93f }) wheel(q, f, e, d, .33f, .20f);
        crate(m, f, -.55f, .55f, 1.42f, 1.46f, -2.85f, -2.60f, kSlate, 0);
        for (float e : { -1.0f, 1.0f })
            crate(q.glow, f, e < 0 ? -.52f : .12f, e < 0 ? -.12f : .52f, 1.46f, 1.56f, -2.82f, -2.63f,
                    e < 0 ? Vec3(1.0f, .06f, .04f) : Vec3(.06f, .15f, 1.0f), 0);
        lampPair(.010f, .62f, .58f, kWarm, 1);
        for (float e : { -.62f, .62f }) crate(q.glow, f, e - .12f, e + .12f, .62f, .74f, -4.95f, -4.90f, Vec3(.7f, .04f, .02f), 0);
        for (float y : { .36f, .80f }) crate(m, f, -.86f, .86f, y > .5f ? .50f : y, y > .5f ? .53f : y + .10f, .0f, .05f, kChrome, 0);
        solidOn(w.s, f, -.90f, .90f, 0, .95f, -4.9f, 0, Surface::ThinMetal);
        solidOn(w.s, f, -.72f, .72f, .95f, 1.5f, -3.9f, -1.6f, Surface::ThinMetal);
    } else if (kind == Wheels::Ambulance) {
        const Vec3 white(.70f, .70f, .67f), red = kRed;
        hull(m, f, { { 0, .50f, .95f, .82f }, { .15f, .38f, 1.05f, .94f }, { 1.05f, .36f, 1.20f, .98f }, { 2.3f, .36f, 1.22f, .98f } }, white);
        hull(m, f, { { 1.0f, 1.18f, 1.22f, .92f }, { 1.55f, 1.18f, 2.05f, .86f }, { 2.32f, 1.18f, 2.12f, .88f } }, white);
        crate(m, f, -1.08f, 1.08f, .52f, 2.72f, -5.75f, -2.30f, white, 0);
        for (float e : { -1.0f, 1.0f }) {
            flank(m, e, 2.32f, 5.73f, 1.28f, 1.46f, 1.088f, red);
            flank(m, e, 1.62f, 2.22f, 1.25f, 1.88f, .915f, glass);
            flank(m, e, 4.4f, 5.2f, 1.75f, 2.25f, 1.088f, glass);
            const Face g = side(e);
            for (int i = 0; i < 3; ++i) {
                const float a = PI * (float)i / 3.0f;
                const Vec3 c = g.at(along_(e, 3.35f), 2.0f, 1.10f), v = g.r * std::sin(a) + kUp * std::cos(a);
                block(p, c, v * .32f, cross(v, g.n) * .075f, g.n * .004f, kNavy * 2.5f);
            }
            written(p, g, along_(e, 3.9f), .82f, .24f, 2.4f, "AMBULANCE", 1.092f, red);
        }
        const Vec3 a = f.at(0, 1.62f, -1.28f), n = normalize(kUp * .5f + f.n * .75f), t = cross(n, f.r);
        block(m, a + n * .07f, f.r * .80f, t * .38f, n * .004f, glass);
        for (float d : { .95f, 4.55f })
            for (float e : { -1.0f, 1.0f }) wheel(q, f, e, d, .40f, .24f);
        for (int i = 0; i < 4; ++i) {
            const float x = -.82f + .55f * (float)i;
            crate(q.glow, f, x - .10f, x + .10f, 2.56f, 2.68f, -2.30f, -2.26f, i & 1 ? Vec3(1, .9f, .8f) : Vec3(1, .05f, .03f), 0);
        }
        const Face b = turnedBack(shifted(f, 0, -5.75f)); // its back: doors open on a lit inside
        panel(q.glow, b, -.80f, .80f, .72f, 2.42f, .01f, Vec3(.50f, .56f, .56f));
        for (float e : { -1.0f, 1.0f }) {
            crate(m, b, e < 0 ? -1.08f : .80f, e < 0 ? -.80f : 1.08f, .52f, 2.72f, 0, .02f, white, 0);
            crate(m, b, e * 1.08f - .025f, e * 1.08f + .025f, .60f, 2.55f, .02f, .82f, white, 0);
        }
        crate(m, b, -.80f, .80f, .52f, .72f, 0, .30f, kSlate, 0);
        crate(p, b, -.30f, .30f, 1.0f, 1.12f, .012f, .03f, kMint, 0);
        for (int i = 0; i < 3; ++i) crate(p, b, .42f, .74f, 1.0f + .42f * (float)i, 1.30f + .42f * (float)i, .012f, .03f, i & 1 ? kMint : kRed, 0);
        lampPair(.0f, .64f, .78f, kWarm, 1);
        crate(m, f, -.95f, .95f, .38f, .52f, .0f, .09f, kChrome, 0);
        solidOn(w.s, f, -1.05f, 1.05f, 0, 2.7f, -5.75f, -1.2f, Surface::ThinMetal);
        solidOn(w.s, f, -.95f, .95f, 0, 1.2f, -1.2f, .05f, Surface::ThinMetal);
    } else {
        const Vec3 red = kRed * 1.05f, white = kWhitewash;
        // A pumper: cab with a row of windows, the pump panel, lockers, hose bed, ladder.
        hull(m, f, { { 0, .62f, 1.45f, 1.10f }, { .10f, .50f, 2.00f, 1.20f }, { .30f, .48f, 2.55f, 1.22f }, { 3.0f, .48f, 2.65f, 1.22f } }, red);
        crate(m, f, -1.22f, 1.22f, .55f, 2.30f, -8.1f, -3.05f, red, 0);
        const Vec3 a = f.at(0, 1.98f, .0f), n = normalize(f.n + kUp * .25f), t = cross(n, f.r);
        for (float e : { -.56f, .56f }) block(m, a + n * .035f + f.r * e - f.n * .17f, f.r * .52f, t * .40f, n * .006f, glass);
        for (float e : { -1.0f, 1.0f }) {
            const Face g = side(e);
            for (int i = 0; i < 2; ++i) flank(m, e, .55f + 1.25f * (float)i, 1.45f + 1.25f * (float)i, 1.58f, 2.32f, 1.232f, glass);
            flank(m, e, .12f, 8.08f, 1.12f, 1.30f, 1.240f, white);
            flank(m, e, .12f, 8.08f, 1.185f, 1.235f, 1.246f, kGold);
            for (int i = 0; i < 4; ++i) {
                const float d = 4.25f + .96f * (float)i;
                if (i == 2) continue;
                const float c = along_(e, d + .46f);
                bar(m, g, c - .44f, c + .44f, 1.36f, 2.22f, 1.22f, 1.25f, kSteel, 0);
                for (int k = 0; k < 9; ++k) panel(m, g, c - .42f, c + .42f, 1.40f + .09f * (float)k, 1.415f + .09f * (float)k, 1.254f, kSlate);
            }
            const float c = along_(e, 3.62f); // gauges and the valves under them
            bar(m, g, c - .50f, c + .50f, .62f, 2.26f, 1.22f, 1.252f, kSteel * 1.1f, 0);
            for (int i = 0; i < 6; ++i) {
                const Vec3 o = g.at(c - .30f + .30f * (float)(i % 3), 1.95f - .28f * (float)(i / 3), 1.254f);
                rod(m, o, o + g.n * .03f, .10f, .10f, kBlack, 10);
                rod(p, o + g.n * .03f, o + g.n * .034f, .08f, .08f, kLinen, 10);
                beam(p, o + g.n * .038f, o + g.n * .038f + (kUp * .6f + g.r * (.5f - .2f * (float)i)) * .07f, .005f, kRed);
            }
            for (int i = 0; i < 3; ++i) {
                const Vec3 o = g.at(c - .30f + .30f * (float)i, .92f, 1.252f);
                rod(m, o, o + g.n * .14f, .085f, .075f, kBrass, 10);
                rod(m, o + g.n * .14f, o + g.n * .17f, .10f, .10f, kChrome, 8);
            }
            written(p, g, along_(e, 5.18f), .78f, .26f, 1.45f, "ENGINE 41", 1.236f, kGold);
            for (float d : { 1.75f, 6.75f }) wheel(q, f, e * 1.23f, d, .53f, .34f);
        }
        for (float e : { -.32f, .32f }) beam(m, f.at(e, 2.62f, -3.2f), f.at(e, 2.62f, -8.3f), .035f, kChrome);
        for (int i = 0; i < 14; ++i) beam(m, f.at(-.32f, 2.62f, -3.4f - .36f * (float)i), f.at(.32f, 2.62f, -3.4f - .36f * (float)i), .018f, kChrome);
        for (float d : { 3.6f, 7.8f })
            for (float e : { -.32f, .32f }) beam(m, f.at(e, 2.30f, -d), f.at(e, 2.60f, -d), .03f, kSlate);
        for (int i = 0; i < 5; ++i)
            crate(p, f, -1.12f + .30f * (float)i, -.86f + .30f * (float)i, 2.30f, 2.40f, -7.95f, -4.3f,
                    i & 1 ? kPaper * .8f : Vec3(.55f, .42f, .10f));
        crate(m, f, -.9f, .9f, 2.64f, 2.70f, -1.35f, -.95f, kSlate, 0);
        for (int i = 0; i < 4; ++i)
            lathe(q.glow, f.at(-.66f + .44f * (float)i, 2.70f, -1.15f), { { .13f, 0 }, { .12f, .13f }, { 0, .19f } },
                    i % 3 ? Vec3(1, .85f, .7f) : Vec3(1, .05f, .03f), 9);
        lampPair(-.02f, .82f, 1.02f, kWarm, 1);
        lampPair(.04f, .50f, 1.02f, Vec3(1, .1f, .05f), 1);
        crate(m, f, -.36f, .36f, .72f, 1.36f, 0, .06f, kChrome, 0);
        for (int i = 0; i < 7; ++i) panel(m, f, -.31f, .31f, .78f + .08f * (float)i, .81f + .08f * (float)i, .064f, kSlate);
        crate(m, f, -1.22f, 1.22f, .42f, .66f, .0f, .26f, kChrome, 0);
        lathe(m, f.at(.95f, .66f, .14f), { { .11f, 0 }, { .13f, .05f }, { .07f, .12f }, { .03f, .17f }, { 0, .18f } }, kBrass * 1.2f, 10);
        const Face b = turnedBack(shifted(f, 0, -8.1f));
        crate(m, b, -1.2f, 1.2f, .48f, .56f, 0, .45f, kSteel, 0);
        for (float e : { -1.0f, 1.0f }) crate(q.glow, b, e * 1.02f - .08f, e * 1.02f + .08f, 1.1f, 1.5f, 0, .03f, Vec3(.8f, .05f, .03f), 0);
        for (int i = 0; i < 6; ++i) {
            const float x = -.8f + .32f * (float)i;
            block(p, b.at(x, .95f, .012f), (b.r + kUp) * .16f, normalize(kUp - b.r) * .05f, b.n * .004f, i & 1 ? kGold * 1.3f : red);
        }
        solidOn(w.s, f, -1.22f, 1.22f, 0, 2.6f, -8.1f, .25f, Surface::ThinMetal);
    }
}

}} // namespace pm::nyciv
