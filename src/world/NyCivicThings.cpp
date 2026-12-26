// NyCivicThings.cpp - offices, washrooms, beds and cloth.
#include "NyCivicThings.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm { namespace nyciv {
using namespace nymesh;
namespace {
using Dice = nyshop::Dice;
void put(Works& w, const Vec3& p, const Vec3& looks, NyUse use, int id, const char* name, float radius) {
    NyPlace q;
    q.use = use;
    q.pos = p;
    q.radius = radius;
    q.yaw = std::atan2(looks.x, looks.z);
    q.id = id;
    std::snprintf(q.name, sizeof q.name, "%s", name);
    w.s.out.places.push_back(q);
}
}

void sit(Works& w, const Face& f, float x, float d, const char* name) { put(w, f.at(x, 0, d), f.n, NyUse::Seat, 0, name, 1.0f); }
void look(Works& w, const Face& f, float x, float d, const char* name) { put(w, f.at(x, 0, d), f.n * -1.0f, NyUse::Look, 0, name, 1.4f); }
void serve(Works& w, const Face& f, float x, float d, NyUse use, int id, const char* name) {
    put(w, f.at(x, 0, d), f.n * -1.0f, use, id, name, 1.3f);
}

// ------------------------------------------------------------------ office ---
void papers(Mesh& m, const Face& f, float x, float y, float d, int n, uint32_t seed) {
    Dice g(seed);
    for (int i = 0; i < n; ++i) {
        const float a = g.in(-.5f, .5f), px = x + g.in(-.18f, .18f), pd = d + g.in(-.10f, .10f), h = y + .010f + .008f * (float)i;
        const Vec3 r = f.r * std::cos(a) + f.n * std::sin(a), t = f.n * std::cos(a) - f.r * std::sin(a), c = f.at(px, h, pd);
        facing(m, kUp, c - r * .105f - t * .148f, c + r * .105f - t * .148f, c + r * .105f + t * .148f, c - r * .105f + t * .148f,
                i % 4 == 3 ? Vec3(.62f, .52f, .28f) : kPaper * g.in(.86f, 1.05f));
        for (int k = 0; k < 4; ++k) {
            const Vec3 l = c + t * (.09f - .05f * (float)k) + kUp * .0015f;
            if (i == n - 1)
                facing(m, kUp, l - r * .08f - t * .004f, l + r * g.in(.02f, .08f) - t * .004f, l + r * .02f + t * .004f, l - r * .08f + t * .004f,
                        kSlate);
        }
    }
}
void monitorOn(Works& w, const Face& f, float cx, float y, float wide, float d, int picture) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &g = q.glow;
    const float hh = wide * .62f, a = .5f * wide;
    crate(m, f, cx - a, cx + a, y, y + hh, d - .05f, d, kBlack, 0);
    const float x0 = cx - a + .02f, x1 = cx + a - .02f, y0 = y + .025f, y1 = y + hh - .02f, e = d + .004f;
    auto part = [&](float u0, float u1, float v0, float v1, const Vec3& c, float up) {
        panel(g, f, lerpf(x0, x1, u0), lerpf(x0, x1, u1), lerpf(y0, y1, v0), lerpf(y0, y1, v1), e + 2 * up, c);
    };
    Dice r((uint32_t)picture * 131u + 7u);
    switch (picture % 6) {
    case 0: // lines of a form
        part(0, 1, 0, 1, Vec3(.05f, .08f, .13f), 0);
        for (int i = 0; i < 7; ++i)
            part(.06f, r.in(.3f, .92f), .84f - .12f * (float)i, .89f - .12f * (float)i, i ? Vec3(.35f, .55f, .45f) : Vec3(.8f, .62f, .2f), .003f);
        break;
    case 1: // a street from above, cameras
        for (int i = 0; i < 4; ++i) {
            const float u = .5f * (float)(i & 1), v = .5f * (float)(i / 2);
            part(u + .01f, u + .49f, v + .01f, v + .49f, Vec3(.16f, .18f, .18f) * r.in(.7f, 1.3f), 0);
            part(u + r.in(.05f, .2f), u + r.in(.25f, .45f), v + .02f, v + r.in(.15f, .4f), Vec3(.34f, .36f, .34f), .003f);
        }
        break;
    case 2: // a trace
        part(0, 1, 0, 1, Vec3(.01f, .04f, .03f), 0);
        for (int k = 0; k < 3; ++k)
            for (int i = 0; i < 12; ++i) {
                const float v = .78f - .28f * (float)k, p = (i % 4) == 1 ? .15f : (i % 4) == 2 ? -.06f : 0;
                part((float)i / 12.0f, (float)(i + 1) / 12.0f, v + p, v + p + .03f,
                        k == 0   ? Vec3(.1f, .9f, .3f)
                        : k == 1 ? Vec3(.9f, .7f, .1f)
                                 : Vec3(.2f, .6f, 1.0f),
                        .003f);
            }
        break;
    case 3: // a face at a desk
        part(0, 1, 0, 1, Vec3(.10f, .16f, .34f), 0);
        part(0, 1, 0, .30f, Vec3(.40f, .14f, .06f), .003f);
        part(.36f, .64f, .28f, .56f, Vec3(.10f, .10f, .14f), .006f);
        part(.42f, .58f, .52f, .82f, Vec3(.62f, .40f, .28f), .009f);
        break;
    case 4: // a map
        part(0, 1, 0, 1, Vec3(.08f, .16f, .20f), 0);
        for (int i = 0; i < 5; ++i) {
            part(.1f + .18f * (float)i, .125f + .18f * (float)i, 0, 1, Vec3(.45f, .45f, .36f), .003f);
            part(0, 1, .1f + .18f * (float)i, .125f + .18f * (float)i, Vec3(.38f, .38f, .32f), .006f);
        }
        part(.44f, .50f, .55f, .65f, Vec3(1, .1f, .05f), .009f);
        break;
    default: // bars of colour
        for (int i = 0; i < 7; ++i)
            part((float)i / 7.0f, (float)(i + 1) / 7.0f, 0, 1, Vec3(i & 1 ? .1f : .7f, i & 2 ? .1f : .7f, i & 4 ? .1f : .7f), 0);
    }
}
void desk(Works& w, const Face& f, float wide, Desk kind, bool screen) {
    NyPart& q = w.thing(f);
    const float a = .5f * wide, deep = kind == Desk::Boss ? .95f : .78f, high = .76f;
    const Vec3 col = kind == Desk::Steel ? Vec3(.26f, .29f, .27f) : kind == Desk::Boss ? kWalnut * 1.5f : kOak;
    Mesh &b = q.of(kind == Desk::Steel ? K::Metal : K::Wood), &p = q.of(K::Plaster), &m = q.of(K::Metal);
    crate(b, f, -a - .03f, a + .03f, high - .04f, high, -deep - .02f, .03f, kind == Desk::Steel ? kLeather * .8f : col * 1.15f, 0);
    for (float e : { -1.0f, 1.0f }) { // pedestals of drawers, their pulls on the clerk's side
        const float x0 = e < 0 ? -a : a - .42f, x1 = x0 + .42f;
        crate(b, f, x0, x1, .06f, high - .04f, -deep, 0, col);
        const Face back = turnedBack(shifted(f, 0, -deep));
        for (int i = 0; i < 3; ++i) {
            bar(b, back, -x1 + .03f, -x0 - .03f, .10f + .205f * (float)i, .285f + .205f * (float)i, 0, .015f, col * 1.2f, 0);
            bar(m, back, -.5f * (x0 + x1) - .06f, -.5f * (x0 + x1) + .06f, .19f + .205f * (float)i, .205f + .205f * (float)i, .015f, .035f, kBrass,
                    0);
        }
    }
    bar(b, f, -a + .42f, a - .42f, .22f, high - .04f, -.05f, -.02f, col * .9f);
    crate(p, f, -.32f, .32f, high, high + .006f, -deep + .08f, -deep + .52f, kind == Desk::Boss ? kBottle : kSlate * 1.5f);
    papers(p, f, -.62f * a, high, -.5f * deep, 4, (uint32_t)(f.o.x * 13 + f.o.z * 7 + 9000));
    papers(p, f, .10f, high + .012f, -.5f * deep, 2, (uint32_t)(f.o.x * 5 + f.o.z * 3 + 9001));
    if (screen) {
        const Face k = turnedBack(shifted(f, 0, -.30f, high));
        crate(m, k, -.55f * a - .10f, -.55f * a + .10f, 0, .02f, -.10f, .08f, kBlack);
        crate(m, k, -.55f * a - .02f, -.55f * a + .02f, .02f, .16f, -.05f, -.02f, kBlack);
        monitorOn(w, k, -.55f * a, .14f, .50f, 0, (int)(f.o.x + f.o.z) & 1 ? 0 : 4);
        crate(p, k, -.55f * a - .21f, -.55f * a + .21f, 0, .022f, .16f, .30f, kWhitewash * .7f);
    } else
        deskLamp(q, f.at(.62f * a, high, -.32f), f.r, kBottle * 1.6f);
    // The telephone: a wedge, its receiver across it.
    {
        const Vec3 o = f.at(-.86f * a, high, -deep + .22f);
        block(p, o + kUp * .04f, f.r * .09f, kUp * .04f, f.n * .10f, kBlack);
        for (float e : { -.08f, .08f }) ball(p, o + f.r * e + kUp * .11f, Vec3(.035f, .03f, .035f), kBlack, 3, 6);
        rod(p, o - f.r * .08f + kUp * .12f, o + f.r * .08f + kUp * .12f, .016f, .016f, kBlack, 5);
    }
    lathe(p, f.at(.35f * a, high, -.14f), { { .038f, 0 }, { .04f, .09f }, { 0, .085f } }, kRed * .8f, 7);
    solidOn(w.s, f, -a, a, 0, high, -deep, 0);
}
void deskChair(Works& w, const Face& f, const Vec3& col) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    for (int i = 0; i < 5; ++i) {
        const float a = TWO_PI * (float)i / 5.0f;
        const Vec3 d = f.r * std::sin(a) + f.n * std::cos(a);
        beam(m, f.o + kUp * .10f, f.o + d * .27f + kUp * .06f, .018f, kSlate);
        ball(m, f.o + d * .27f + kUp * .03f, Vec3(.03f, .03f, .03f), kBlack, 3, 5);
    }
    rod(m, f.at(0, .10f, 0), f.at(0, .44f, 0), .025f, .025f, kSteel, 6);
    crate(c, f, -.23f, .23f, .43f, .50f, -.22f, .24f, col, 0);
    block(c, f.at(0, .78f, -.24f), f.r * .21f, kUp * .20f - f.n * .03f, f.n * .03f + kUp * .005f, col);
    beam(m, f.at(0, .44f, -.18f), f.at(0, .66f, -.27f), .02f, kSlate);
}
void cabinets(Works& w, const Face& f, float x0, int n, const Vec3& col) {
    NyPart& q = w.h.things.at(f.at(x0, 0, 0));
    Mesh& m = q.of(K::Metal);
    const float wide = .47f, high = 1.34f, deep = .62f;
    for (int i = 0; i < n; ++i) {
        const float a = x0 + wide * (float)i;
        bar(m, f, a + .004f, a + wide - .004f, 0, high, .02f, deep, col * (.92f + .04f * (float)(i % 3)), kNoFoot);
        for (int k = 0; k < 4; ++k) {
            const float y = .04f + .32f * (float)k;
            bar(m, f, a + .025f, a + wide - .025f, y, y + .30f, deep, deep + .014f, col * 1.15f, 0);
            bar(m, f, a + .15f, a + .32f, y + .13f, y + .15f, deep + .014f, deep + .04f, kChrome, 0);
            panel(q.of(K::Paper), f, a + .18f, a + .29f, y + .20f, y + .25f, deep + .018f, kPaper);
        }
    }
    solidOn(w.s, f, x0, x0 + wide * (float)n, 0, high, .02f, deep, Surface::Metal);
}
void lockers(Works& w, const Face& f, float x0, int n, const Vec3& col, float high) {
    const float wide = .36f, deep = .42f;
    for (int i = 0; i < n; ++i) {
        const float a = x0 + wide * (float)i;
        Mesh& m = w.h.things.at(f.at(a, 0, 0)).of(K::Metal);
        bar(m, f, a, a + wide, .08f, high, .02f, deep, col * (.9f + .05f * (float)((i * 5) % 4)),
                i && i + 1 < n ? kNoEnds
                : i            ? (unsigned)kNoLeft
                               : (unsigned)kNoRight);
        bar(m, f, a + .02f, a + wide - .02f, .11f, high - .03f, deep, deep + .012f, col * 1.12f, kNoFoot);
        for (int k = 0; k < 4; ++k)
            panel(m, f, a + .09f, a + wide - .09f, high - .16f - .045f * (float)k, high - .14f - .045f * (float)k, deep + .016f, col * .3f);
        bar(m, f, a + wide - .075f, a + wide - .045f, .5f * high, .5f * high + .13f, deep + .012f, deep + .035f, kChrome, 0);
    }
    solidOn(w.s, f, x0, x0 + wide * (float)n, 0, high, .02f, deep, Surface::ThinMetal);
}
void board(Works& w, const Face& f, float cx, float y, float wide, float high, bool strings) {
    NyPart& q = w.h.things.at(f.at(cx, 0, 0));
    Mesh &p = q.of(K::Plaster), &o = q.of(K::Wood);
    const float a = .5f * wide;
    crate(o, f, cx - a - .05f, cx + a + .05f, y - .05f, y + high + .05f, 0, .03f, kOak, 0);
    panel(p, f, cx - a, cx + a, y, y + high, .034f, Vec3(.42f, .28f, .15f));
    Dice g((uint32_t)(std::fabs(f.o.x) * 31 + std::fabs(f.o.z) * 17 + wide * 100));
    std::vector<Vec3> pins;
    const int cols = std::max(2, (int)(wide / .30f)), rows = std::max(2, (int)(high / .34f));
    for (int i = 0; i < cols; ++i)
        for (int k = 0; k < rows; ++k) {
            if (g.chance(.16f)) continue;
            const float x = cx - a + wide * ((float)i + .5f) / (float)cols + g.in(-.03f, .03f),
                        yy = y + high * ((float)k + .5f) / (float)rows + g.in(-.03f, .03f), hw = g.in(.07f, .115f), hh = g.in(.08f, .13f);
            static const Vec3 sheet_[5] = { { .72f, .70f, .62f }, { .66f, .58f, .30f }, { .52f, .62f, .66f }, { .70f, .52f, .48f },
                { .20f, .20f, .22f } };
            const Vec3 c = sheet_[g.n(5)];
            panel(p, f, x - hw, x + hw, yy - hh, yy + hh, .040f + .001f * (float)(i % 3), c);
            if (c.x < .3f)
                panel(p, f, x - .55f * hw, x + .55f * hw, yy - .7f * hh, yy + .6f * hh, .046f, Vec3(.40f, .31f, .26f)); // a photograph
            else
                for (int l = 0; l < 4; ++l)
                    panel(p, f, x - .7f * hw, x + hw * g.in(-.1f, .7f), yy + hh * (.6f - .35f * (float)l) - .006f, yy + hh * (.6f - .35f * (float)l),
                            .046f, kSlate);
            const Vec3 pin = f.at(x, yy + .85f * hh, .055f);
            ball(p, pin, Vec3(.011f, .011f, .011f), kRed, 2, 5);
            pins.push_back(pin);
        }
    if (strings)
        for (size_t i = 0; i + 3 < pins.size(); i += 2) beam(p, pins[i], pins[(i * 5 + 3) % pins.size()], .0025f, kRed);
}
void bench(Works& w, const Face& f, float x0, float x1, const Vec3& wood, bool back) {
    if (x0 > x1) std::swap(x0, x1);
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh& m = q.of(K::Wood);
    for (int i = 0; i < 3; ++i)
        crate(m, f, x0, x1, .42f, .455f, .06f + .14f * (float)i, .18f + .14f * (float)i, wood * (.94f + .06f * (float)(i & 1)), 0);
    if (back)
        for (int i = 0; i < 2; ++i) crate(m, f, x0, x1, .60f + .16f * (float)i, .71f + .16f * (float)i, .03f, .055f, wood, 0);
    const int n = std::max(1, (int)std::lround((x1 - x0) / 1.4f));
    for (int i = 0; i <= n; ++i) {
        const float x = lerpf(x0 + .06f, x1 - .06f, (float)i / (float)n);
        crate(m, f, x - .03f, x + .03f, 0, .42f, .08f, .44f, wood * .7f, kNoFoot);
        if (back) crate(m, f, x - .025f, x + .025f, .42f, .88f, .0f, .03f, wood * .7f, kNoFoot);
    }
    solidOn(w.s, f, x0, x1, 0, .45f, .02f, .48f);
}
void sofa(Works& w, const Face& f, float wide, const Vec3& col) {
    NyPart& q = w.thing(f);
    Mesh& c = q.of(K::Plaster);
    const size_t from = c.verts.size();
    const float a = .5f * wide;
    crate(c, f, -a + .02f, a - .02f, .10f, .34f, -.40f, .38f, col * .85f, 0);
    const int n = std::max(1, (int)std::lround((wide - .34f) / .68f));
    for (int i = 0; i < n; ++i) {
        const float x0 = lerpf(-a + .17f, a - .17f, (float)i / (float)n), x1 = lerpf(-a + .17f, a - .17f, (float)(i + 1) / (float)n);
        crate(c, f, x0 + .008f, x1 - .008f, .34f, .46f, -.24f, .42f, col * 1.1f);
        block(c, f.at(.5f * (x0 + x1), .64f, -.30f), f.r * (.5f * (x1 - x0) - .008f), kUp * .23f - f.n * .05f, f.n * .08f + kUp * .015f, col * 1.05f);
    }
    for (float e : { -1.0f, 1.0f }) crate(c, f, e < 0 ? -a : a - .17f, e < 0 ? -a + .17f : a, .20f, .60f, -.42f, .40f, col);
    crate(c, f, -a + .012f, a - .012f, .34f, .84f, -.46f, -.36f, col * .95f);
    smooth(c, from, .9f);
    for (float x : { -a + .08f, a - .08f })
        for (float d : { -.36f, .34f }) beam(q.of(K::Varnished), f.at(x, 0, d), f.at(x, .10f, d), .025f, kWalnut);
    solidOn(w.s, f, -a, a, 0, .45f, -.42f, .40f);
}
void rug(Works& w, float u0, float u1, float v0, float v1, float y, const Vec3& field, const Vec3& border) {
    Mesh& m = w.h.thing(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::Carpet);
    flat(w.h, m, u0, u1, v0, v1, y + .012f, true, border);
    flat(w.h, w.h.thing(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::RugField), u0 + .22f, u1 - .22f, v0 + .22f, v1 - .22f, y + .020f, true, field);
    const float cu = .5f * (u0 + u1), cv = .5f * (v0 + v1), a = .5f * (u1 - u0) - .5f, b = .5f * (v1 - v0) - .5f;
    if (a > .2f && b > .2f)
        for (int i = 0; i < 3; ++i) { // lozenges one in the other
            const float k = 1.0f - .3f * (float)i;
            facing(m, kUp, w.h.at(cu - a * k, y + .028f + .008f * (float)i, cv), w.h.at(cu, y + .028f + .008f * (float)i, cv - b * k),
                    w.h.at(cu + a * k, y + .028f + .008f * (float)i, cv), w.h.at(cu, y + .028f + .008f * (float)i, cv + b * k),
                    i & 1 ? field * 1.25f : border * (1.1f + .1f * (float)i));
        }
}
void ropeLine(Works& w, const std::vector<Vec3>& posts, const Vec3& rope) {
    stanchions(w.h, posts, rope);
    for (size_t i = 1; i < posts.size(); ++i) {
        const Vec3 a = posts[i - 1], b = posts[i], c = (a + b) * .5f;
        w.s.out.solid(c + kUp * .5f, Vec3(.5f * std::fabs(b.x - a.x) + .05f, .5f, .5f * std::fabs(b.z - a.z) + .05f), Surface::ThinMetal);
    }
}
void extinguisher(Works& w, const Face& f, float x) {
    Mesh& m = w.h.things.at(f.at(x, 0, 0)).of(K::Metal);
    lathe(m, f.at(x, .72f, .12f), { { 0, 0 }, { .075f, .01f }, { .08f, .05f }, { .08f, .38f }, { .03f, .46f }, { .02f, .52f }, { 0, .52f } }, kRed,
            9);
    bar(m, f, x - .05f, x + .05f, .95f, 1.0f, 0, .05f, kBlack);
    beam(m, f.at(x + .02f, 1.22f, .12f), f.at(x + .10f, .98f, .19f), .012f, kBlack);
    bar(w.h.things.at(f.at(x, 0, 0)).of(K::Moulded), f, x - .11f, x + .11f, 1.42f, 1.62f, 0, .012f, kRed, 0);
}
void clockOn(Works& w, const Face& f, float x, float y, float r) { nyshop::clock(w.pen(f).in(-x, y, 0), 0, 0, 0, r); }
void signOver(Works& w, const Face& f, float cx, float y, float size, const char* t, const Vec3& plate, const Vec3& ink, bool lit) {
    NyPart& q = w.h.things.at(f.at(cx, 0, 0));
    const float a = .5f * nya::textWidth(t, size) + .55f * size;
    crate(q.of(K::Metal), f, cx - a, cx + a, y - .45f * size, y + 1.45f * size, 0, .035f, plate, 0);
    print(lit ? q.glow : q.of(K::Plaster), f, cx - a + .55f * size, y, size, t, .040f, ink);
}
void bill(Works& w, const Face& f, float cx, float y, float wide, float high, uint32_t seed) {
    Dice g(seed * 7919u + 13u);
    nyshop::poster(w.pen(shifted(f, cx, .022f)), g, 0, y + .5f * high, wide, high, kBlack * 1.5f);
}
void bin(Works& w, const Face& f, const Vec3& col) {
    lathe(w.thing(f).of(K::Metal), f.o, { { .13f, 0 }, { .17f, .34f }, { .15f, .34f }, { .12f, .05f }, { 0, .05f } }, col, 10);
}
void buffet(Works& w, const Face& f, float x0, float x1, float high, float deep, K skin, const Vec3& body, const Vec3& top, int panels) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh& m = q.of(skin);
    crate(m, f, x0, x1, .11f, high - .05f, -deep, 0, body, kNoTop | kNoFoot);
    crate(q.of(K::Enamel), f, x0 + .05f, x1 - .05f, 0, .11f, -deep + .05f, -.05f, kBlack * 1.6f, kNoTop | kNoFoot);
    crate(q.of(K::Stone), f, x0 - .05f, x1 + .05f, high - .05f, high, -deep - .03f, .07f, top, 0);
    const float p = (x1 - x0) / (float)std::max(1, panels);
    for (int i = 0; i < panels; ++i) bar(m, f, x0 + p * (float)i + .08f, x0 + p * (float)(i + 1) - .08f, .20f, high - .18f, 0, .03f, body * 1.25f, 0);
    solidOn(w.s, f, x0, x1, 0, high, -deep, 0, skin == K::Stone ? Surface::Stone : skin == K::Metal ? Surface::Metal : Surface::Wood);
}
void guichet(Works& w, const Face& f, float x0, float x1, int places, const Vec3& wood, const Vec3& metal, const Vec3& top, float high) {
    buffet(w, f, x0, x1, 1.08f, .62f, K::Wood, wood, top, std::max(1, places * 2));
    const float step = (x1 - x0) / (float)places;
    for (int i = 0; i <= places; ++i) {
        const float x = clampf(x0 + step * (float)i, x0 + .05f, x1 - .05f);
        NyPart& q = w.h.things.at(f.at(x, 0, 0));
        crate(q.of(K::Wood), f, x - .05f, x + .05f, 1.08f, high, -.36f, -.10f, wood * 1.2f, kNoFoot);
        if (i == places) break;
        const float a = x0 + step * (float)i + .05f, b = a + step - .10f, c = .5f * (a + b), g = .30f;
        Mesh& m = q.of(K::Metal);
        // Bars over the counter, an arch of nothing in the middle to pass things through.
        const int n = std::max(4, (int)((b - a) / .085f));
        for (int k = 1; k < n; ++k) {
            const float bx = lerpf(a, b, (float)k / (float)n), lo = std::fabs(bx - c) < g ? 1.42f : 1.10f;
            for (float e : { 1.0f, -1.0f })
                facing(m, f.n * e, f.at(bx - .008f, lo, -.23f + .006f * e), f.at(bx + .008f, lo, -.23f + .006f * e),
                        f.at(bx + .008f, high - .22f, -.23f + .006f * e), f.at(bx - .008f, high - .22f, -.23f + .006f * e), metal);
        }
        for (float y : { 1.42f, 1.62f }) crate(m, f, a, b, y, y + .018f, -.24f, -.22f, metal, kNoEnds);
        crate(m, f, a, c - g, 1.10f, 1.118f, -.24f, -.22f, metal, 0);
        crate(m, f, c + g, b, 1.10f, 1.118f, -.24f, -.22f, metal, 0);
    }
    crate(w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Wood), f, x0 - .02f, x1 + .02f, high - .22f, high + .01f, -.38f, -.08f, wood, 0);
    solidOn(w.s, f, x0, x1, 1.08f, high, -.34f, -.14f, Surface::Metal);
}

// ------------------------------------------------------------------- water ---
void basin(Works& w, const Face& f, float x, bool mirror) {
    NyPart& q = w.h.things.at(f.at(x, 0, 0));
    Mesh &c = q.of(K::Stone), &m = q.of(K::Metal);
    lathe(c, f.at(x, 0, .24f),
            { { .10f, .0f }, { .07f, .10f }, { .07f, .62f }, { .24f, .72f }, { .25f, .84f }, { .21f, .84f }, { .14f, .75f }, { 0, .73f } },
            kTileWhite, 14);
    bar(c, f, x - .25f, x + .25f, .74f, .86f, 0, .12f, kTileWhite, 0);
    for (float e : { -.1f, .1f }) rod(m, f.at(x + e, .86f, .07f), f.at(x + e, .93f, .07f), .016f, .012f, kChrome, 6);
    rod(m, f.at(x, .86f, .07f), f.at(x, .98f, .07f), .012f, .012f, kChrome, 6);
    rod(m, f.at(x, .98f, .07f), f.at(x, .95f, .19f), .012f, .010f, kChrome, 6);
    if (mirror) {
        bar(m, f, x - .24f, x + .24f, 1.18f, 1.86f, 0, .035f, kChrome, 0);
        panel(m, f, x - .22f, x + .22f, 1.20f, 1.84f, .040f, Vec3(.30f, .35f, .38f));
    }
    solidOn(w.s, f, x - .25f, x + .25f, 0, .84f, 0, .46f);
}
void toilet(Works& w, const Face& f, float x) {
    NyPart& q = w.h.things.at(f.at(x, 0, 0));
    Mesh& c = q.of(K::Stone);
    crate(c, f, x - .19f, x + .19f, .40f, .80f, .03f, .20f, kTileWhite, 0);
    lathe(c, f.at(x, 0, .44f), { { .14f, 0 }, { .11f, .12f }, { .19f, .36f }, { .20f, .40f }, { .14f, .40f }, { .08f, .28f }, { 0, .26f } },
            kTileWhite, 12);
    crate(c, f, x - .10f, x + .10f, .04f, .38f, .10f, .36f, kTileWhite);
    bar(q.of(K::Chrome), f, x - .16f, x - .10f, .72f, .74f, .20f, .23f, kChrome, 0);
    solidOn(w.s, f, x - .2f, x + .2f, 0, .42f, .03f, .64f);
}
void stall(Works& w, const Face& f, float x0, int n, float wide, const Vec3& col) {
    const float deep = 1.45f;
    for (int i = 0; i <= n; ++i) {
        const float x = x0 + wide * (float)i;
        Mesh& m = w.h.things.at(f.at(x, 0, 0)).of(K::Metal);
        crate(m, f, x - .02f, x + .02f, .18f, 1.95f, .02f, deep, col, 0);
        crate(m, f, x - .06f, x + .06f, 0, 2.05f, deep, deep + .04f, col * .8f);
        solidOn(w.s, f, x - .035f, x + .035f, 0, 1.95f, .02f, deep + .04f, Surface::ThinMetal);
        if (i == n) break;
        toilet(w, f, x + .5f * wide);
        // Doors stand ajar into the stall next to the partition.
        crate(m, f, x + .03f, x + .055f, .2f, 1.9f, deep - .68f, deep - .03f, col * 1.15f, 0);
    }
}
void bathtub(Works& w, const Face& f, float x0, float x1) {
    if (x0 > x1) std::swap(x0, x1);
    NyPart& q = w.h.things.at(f.at(x0, 0, 0));
    Mesh& c = q.of(K::Stone);
    const float d1 = .74f;
    bar(c, f, x0, x1, 0, .52f, .02f, d1, kTileWhite, kNoTop | kNoFoot);
    const float i0 = x0 + .09f, i1 = x1 - .09f, e0 = .10f, e1 = d1 - .09f, y = .16f;
    auto top = [&](float a, float b, float c0, float c1) {
        facing(c, kUp, f.at(a, .52f, c0), f.at(b, .52f, c0), f.at(b, .52f, c1), f.at(a, .52f, c1), kTileWhite * 1.05f);
    };
    top(x0, x1, .02f, e0);
    top(x0, x1, e1, d1);
    top(x0, i0, e0, e1);
    top(i1, x1, e0, e1);
    facing(c, kUp, f.at(i0, y, e0), f.at(i1, y, e0), f.at(i1, y, e1), f.at(i0, y, e1), kTileWhite * .8f);
    facing(c, f.n, f.at(i0, y, e0), f.at(i1, y, e0), f.at(i1, .52f, e0), f.at(i0, .52f, e0), kTileWhite * .9f);
    facing(c, -f.n, f.at(i0, y, e1), f.at(i1, y, e1), f.at(i1, .52f, e1), f.at(i0, .52f, e1), kTileWhite * .9f);
    facing(c, f.r, f.at(i0, y, e0), f.at(i0, y, e1), f.at(i0, .52f, e1), f.at(i0, .52f, e0), kTileWhite * .9f);
    facing(c, -f.r, f.at(i1, y, e0), f.at(i1, y, e1), f.at(i1, .52f, e1), f.at(i1, .52f, e0), kTileWhite * .9f);
    rod(q.of(K::Chrome), f.at(i0 + .1f, .70f, .03f), f.at(i0 + .1f, .66f, .20f), .014f, .014f, kChrome, 6);
    solidOn(w.s, f, x0, x1, 0, .52f, .02f, d1);
}
void shower(Works& w, const Face& f, float x) {
    Mesh& m = w.h.things.at(f.at(x, 0, 0)).of(K::Metal);
    rod(m, f.at(x, 1.0f, .03f), f.at(x, 2.15f, .03f), .012f, .012f, kChrome, 5);
    rod(m, f.at(x, 2.15f, .03f), f.at(x, 2.22f, .28f), .012f, .012f, kChrome, 5);
    lathe(m, f.at(x, 2.13f, .30f), { { .085f, 0 }, { .02f, .09f }, { 0, .09f } }, kChrome, 10);
    lathe(m, f.at(x, 2.13f, .30f), { { 0, -.002f }, { .085f, 0 } }, kSteel, 10);
    for (float e : { -.07f, .07f }) lathe(m, f.at(x + e, 1.02f, .06f), { { 0, 0 }, { .03f, .005f }, { .03f, .035f }, { 0, .04f } }, kChrome, 7);
}

// -------------------------------------------------------------------- beds ---
void bed(Works& w, const Face& f, Bed kind, const Vec3& blanket) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster), &o = q.of(K::Wood);
    const float a = kind == Bed::Hotel  ? .82f
                    : kind == Bed::Ward ? .48f
                                        : .43f,
                l = 2.02f, y = kind == Bed::Ward ? .62f : .46f, t = kind == Bed::Hotel ? .24f : .14f;
    auto mattress = [&](float base) {
        crate(c, f, -a, a, base, base + t, .08f, l, kLinen, 0);
        // The blanket turned back from the pillow, hanging a hand down each side.
        const size_t from = c.verts.size();
        crate(c, f, -a - .02f, a + .02f, base - .06f, base + t + .03f, .74f, l + .02f, blanket, 0);
        smooth(c, from, .2f);
        crate(c, f, -a - .022f, a + .022f, base + t + .03f, base + t + .045f, .60f, .82f, kLinen, 0);
        const int n = kind == Bed::Hotel ? 2 : 1;
        for (int i = 0; i < n; ++i) {
            const float x = n == 1 ? 0.0f : (i ? .5f : -.5f) * a;
            const size_t p = c.verts.size();
            blob(c, f.at(x, base + t + .07f, .32f), f.r * (n == 1 ? .30f : .34f), kUp * .075f, f.n * .20f, kLinen * 1.05f, 6, 10);
            smooth(c, p, .2f);
        }
    };
    if (kind == Bed::Ward) {
        crate(m, f, -a, a, y - .10f, y, .06f, l, kSteel);
        for (float d : { .06f, l }) { // the two ends, bowed tube and a panel
            for (float x : { -a, a }) rod(m, f.at(x, .08f, d), f.at(x, y + .45f, d), .018f, .018f, kChrome, 6);
            rod(m, f.at(-a, y + .45f, d), f.at(a, y + .45f, d), .018f, .018f, kChrome, 6);
            crate(c, f, -a + .06f, a - .06f, y + .08f, y + .40f, d - .012f, d + .012f, kMint * 1.1f, 0);
            for (float x : { -a, a }) ball(m, f.at(x, .06f, d), Vec3(.05f, .06f, .05f), kBlack, 4, 7);
        }
        for (float x : { -a - .02f, a + .02f })
            for (int i = 0; i < 3; ++i)
                rod(m, f.at(x, y + .10f + .10f * (float)i, .75f), f.at(x, y + .10f + .10f * (float)i, 1.45f), .010f, .010f, kChrome, 5);
        mattress(y);
        bar(c, shifted(f, 0, l), -.12f, .12f, y + .12f, y + .38f, .02f, .03f, kPaper, 0); // the chart
        solidOn(w.s, f, -a, a, 0, y + t, .04f, l + .04f);
    } else if (kind == Bed::Hotel) {
        crate(o, f, -a - .04f, a + .04f, .06f, y - .02f, .06f, l + .036f, kWalnut * 1.4f);
        mattress(y - .02f);
        crate(o, f, -a - .10f, a + .10f, .0f, 1.18f, .02f, .08f, kWalnut * 1.4f, 0);
        for (int i = 0; i < 6; ++i)
            for (int k = 0; k < 2; ++k) {
                const float x = lerpf(-a, a, (float)i / 6.0f);
                bar(c, f, x + .01f, x + 2 * a / 6.0f - .01f, .58f + .27f * (float)k, .83f + .27f * (float)k, .08f, .12f, blanket * .8f, 0);
            }
        crate(c, f, -a - .03f, a + .03f, y + t - .005f, y + t + .045f, l - .55f, l + .03f, kGold * .7f, 0);
        solidOn(w.s, f, -a, a, 0, y + t, .02f, l);
    } else {
        for (float x : { -a, a })
            for (float d : { .06f, l })
                crate(kind == Bed::Bunk ? m : o, f, x - .025f, x + .025f, 0, kind == Bed::Bunk ? 1.85f : y + .2f, d - .025f, d + .025f,
                        kind == Bed::Bunk ? kNavy * 2.0f : kOak, kNoFoot);
        for (int k = 0; k < (kind == Bed::Bunk ? 2 : 1); ++k) {
            const float b = k ? 1.42f : y - .06f;
            crate(kind == Bed::Bunk ? m : o, f, -a, a, b - .08f, b, .06f, l, kind == Bed::Bunk ? kNavy * 2.0f : kOak, 0);
            mattress(b);
        }
        if (kind == Bed::Bunk)
            for (int i = 0; i < 4; ++i)
                rod(m, f.at(a + .02f, .35f + .32f * (float)i, l - .45f), f.at(a + .02f, .35f + .32f * (float)i, l - .08f), .013f, .013f, kChrome, 5);
        solidOn(w.s, f, -a, a, 0, kind == Bed::Bunk ? 1.7f : y + t, .04f, l + .03f);
    }
}

// ------------------------------------------------------------------- cloth ---
void curtain(Mesh& m, const Face& f, float x0, float x1, float y0, float y1, float d, float fold, float pitch, const Vec3& col, bool both) {
    const size_t from = m.verts.size();
    const int n = std::max(2, (int)std::lround((x1 - x0) / (.25f * pitch)));
    auto at = [&](int i, float y) {
        const float x = lerpf(x0, x1, (float)i / (float)n), t = HALF_PI * (float)i;
        return f.at(x, y, d + fold * std::sin(t) + .3f * fold * std::sin(.37f * t));
    };
    for (int i = 0; i < n; ++i) {
        const float shade = .88f + .12f * std::sin(HALF_PI * ((float)i + .5f));
        facing(m, f.n, at(i, y0), at(i + 1, y0), at(i + 1, y1), at(i, y1), col * shade);
        if (both)
            facing(m, -f.n, at(i, y0) - f.n * .012f, at(i + 1, y0) - f.n * .012f, at(i + 1, y1) - f.n * .012f, at(i, y1) - f.n * .012f,
                    col * (.8f * shade));
    }
    smooth(m, from, -.2f);
}
void swag(Mesh& m, const Face& f, float x0, float x1, float y, float drop, int loops, float d, const Vec3& col, const Vec3& fringe) {
    const int seg = 8;
    const size_t from = m.verts.size();
    for (int l = 0; l < loops; ++l) {
        const float a = lerpf(x0, x1, (float)l / (float)loops), b = lerpf(x0, x1, (float)(l + 1) / (float)loops);
        for (int i = 0; i < seg; ++i) {
            auto low = [&](int k) {
                const float t = (float)k / (float)seg;
                return drop * (.35f + .65f * std::sin(PI * t));
            };
            auto out = [&](int k) {
                const float t = (float)k / (float)seg;
                return d + .16f * std::sin(PI * t);
            };
            const float p = lerpf(a, b, (float)i / (float)seg), q = lerpf(a, b, (float)(i + 1) / (float)seg);
            facing(m, f.n, f.at(p, y - low(i), out(i)), f.at(q, y - low(i + 1), out(i + 1)), f.at(q, y, d), f.at(p, y, d), col);
            facing(m, f.n, f.at(p, y - low(i) - .12f, out(i) + .01f), f.at(q, y - low(i + 1) - .12f, out(i + 1) + .01f),
                    f.at(q, y - low(i + 1), out(i + 1) + .01f), f.at(p, y - low(i), out(i) + .01f), fringe);
        }
    }
    smooth(m, from, .5f);
}
void rail(Works& w, const Face& f, float x0, float x1, int hung, uint32_t seed) {
    if (x0 > x1) std::swap(x0, x1);
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh& m = q.of(K::Metal);
    for (float x : { x0, x1 }) {
        rod(m, f.at(x, .06f, 0), f.at(x, 1.72f, 0), .015f, .015f, kChrome, 6);
        beam(m, f.at(x, .06f, -.25f), f.at(x, .06f, .25f), .018f, kChrome);
    }
    rod(m, f.at(x0, 1.72f, 0), f.at(x1, 1.72f, 0), .015f, .015f, kChrome, 6);
    static const Vec3 cloth[8] = { { .46f, .05f, .06f }, { .10f, .16f, .38f }, { .60f, .46f, .14f }, { .14f, .32f, .18f }, { .62f, .58f, .50f },
        { .34f, .10f, .34f }, { .05f, .05f, .06f }, { .56f, .30f, .32f } };
    Dice g(seed);
    for (int i = 0; i < hung; ++i) { // each seen edge on, so across the rail
        const Face e = { f.at(lerpf(x0 + .12f, x1 - .12f, ((float)i + .5f) / (float)hung), 0, 0), f.n * -1.0f, f.r, 0 };
        nyshop::shirt(nyshop::Pen(q, w.s.out, { e.o, e.r * -1.0f, e.n }), 0, 1.63f, 0, .40f, g.in(.75f, 1.35f), cloth[g.n(8)], g.chance(.6f));
    }
    solidOn(w.s, f, x0, x1, 0, 1.7f, -.18f, .18f);
}

// ----------------------------------------------------------------- parcels ---
void parcels(Works& w, const Face& f, float x0, float x1, float deep, float high, uint32_t seed) {
    if (x0 > x1) std::swap(x0, x1);
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh &p = q.of(K::Plaster), &o = q.of(K::Wood);
    Dice g(seed);
    float x = x0, top = 0;
    while (x < x1 - .15f) {
        const float wide = std::min(g.in(.28f, .55f), x1 - x);
        float y = 0;
        while (y < high * g.in(.6f, 1.0f)) {
            const float t = g.in(.14f, .34f), z = deep * g.in(.7f, 1.0f);
            const Vec3 c = Vec3(.44f, .31f, .18f) * g.in(.8f, 1.25f);
            crate(o, f, x + .01f, x + wide - .01f, y, y + t, .03f, .03f + z, c, y > 0 ? 0u : (unsigned)kNoFoot);
            bar(p, f, x + .5f * wide - .025f, x + .5f * wide + .025f, y, y + t, .03f + z, .034f + z, Vec3(.60f, .50f, .32f), kNoFoot);
            panel(p, f, x + .05f, x + .5f * wide - .04f, y + .4f * t, y + .8f * t, .036f + z, kPaper);
            y += t;
            top = std::max(top, y);
        }
        x += wide;
    }
    solidOn(w.s, f, x0, x1, 0, std::max(.3f, top), .02f, deep);
}
void sack(Works& w, const Face& f, float x, float d, float r, const Vec3& col, const char* mark) {
    NyPart& q = w.h.things.at(f.at(x, 0, 0));
    Mesh& c = q.of(K::Burlap);
    const size_t from = c.verts.size();
    lathe(c, f.at(x, 0, d),
            { { .8f * r, 0 }, { r, .35f * r }, { 1.05f * r, 1.0f * r }, { .8f * r, 1.9f * r }, { .28f * r, 2.35f * r }, { .36f * r, 2.7f * r },
                    { 0, 2.6f * r } },
            col, 11);
    smooth(c, from, .3f);
    rod(c, f.at(x, 2.33f * r, d), f.at(x, 2.42f * r, d), .32f * r, .32f * r, kOak, 8);
    if (mark) written(c, f, x, .9f * r, .35f * r, 1.1f * r, mark, d + 1.06f * r, kNavy);
}

}} // namespace pm::nyciv
