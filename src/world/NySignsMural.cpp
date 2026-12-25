// NySignsMural.cpp - street art: whole blind walls painted by somebody with a lift
// and a week. Fourteen pictures. Each is composed for any shape of wall: the ground
// fills it, the figure stands in the middle at the wall's own scale.
#include "NySignsHang.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
using S = NySkin;
namespace {
using Line = std::vector<Pt>;

// Layers of paint: every call lies over the one before it. `s` is the unit: the
// figure spans about -1..1 of it.
struct Paint {
    SimpleMeshData& m; const Wall& w; float hx, hy, s, z = .012f;
    void over() { z += .010f; }
    void fill(const Vec3& c) { sheet(m, w, 0, 0, z, hx, hy, c); over(); }
    void band(float y0, float y1, const Vec3& c) { sheet(m, w, 0, .5f * (y0 + y1), z, hx, .5f * (y1 - y0), c); over(); }
    // Corners inside the wall whatever its shape: nothing hangs over the edge.
    Pt keep(Pt p) const { return { std::max(-hx, std::min(hx, p.x * s)), std::max(-hy, std::min(hy, p.y * s)) }; }
    void shape(const Line& p, const Vec3& c, float x = 0, float y = 0, float k = 1, bool flip = false) {
        Line q; for (const Pt& a : p) { const Pt b = keep({ x + (flip ? -a.x : a.x) * k, y + a.y * k });
            if (q.empty() || std::hypot(b.x - q.back().x, b.y - q.back().y) > .004f) q.push_back(b); }
        while (q.size() > 1 && std::hypot(q[0].x - q.back().x, q[0].y - q.back().y) < .004f) q.pop_back();
        if (q.size() > 2) cut(m, w, q, 0, 0, z, 1, c);
        over();
    }
    void soft(const Line& p, const Vec3& c, float x = 0, float y = 0, float k = 1, bool flip = false, int each = 4) {
        shape(smooth(p, true, each), c, x, y, k, flip); }
    void disc(float x, float y, float r, const Vec3& c, int n = 20, float ry = 0) { Line p = arc(x, y, r, ry > 0 ? ry : r, 0, TWO_PI, n);
        p.pop_back(); shape(p, c); }
    void line(const Line& p, float thick, const Vec3& c, float x = 0, float y = 0, float k = 1, bool closed = false) { Line q;
        for (const Pt& a : p) { Pt b = keep({ x + a.x * k, y + a.y * k }); q.push_back(b); } stroke(m, w, q, 0, 0, z, 1, thick * s, c, closed);
        over(); }
    void word(const std::string& t, float x, float y, float high, Look look, const Vec3& c, float room = 0) { Letters l; l.look = look;
        l.high = high * s; l.room = room > 0 ? room * s : 1.9f * hx; text(m, w, t, x * s, y * s, z, l, c); over(); }
    float ux() const { return hx / s; }
    float uy() const { return hy / s; }
};

Line leaf(float len, float wide, float a) {
    const float c = std::cos(a), n = std::sin(a); Line p;
    for (const Pt& q : { Pt{ 0, 0 }, { .35f * len, wide }, { .75f * len, .7f * wide }, { len, 0 }, { .75f * len, -.7f * wide }, { .35f * len, -wide }
        }) p.push_back({ q.x * c - q.y * n, q.x * n + q.y * c });
    return p;
}

// 0: a woman's face among leaves, half in light.
void face(Paint& p, Dice& g) {
    p.fill(Vec3(.02f, .13f, .15f));
    for (int i = 0; i < 22; ++i) { const float a = TWO_PI * (float)i / 22;
        p.soft(leaf(g.in(.45f, .85f), .10f, a + g.in(-.2f, .2f)), i % 3 ? Vec3(.04f, .28f, .16f) * g.in(.6f, 1.3f) : hue::teal, std::cos(a) * .72f,
        .05f + std::sin(a) * .72f, 1, false, 2); }
    const Vec3 skin(.40f, .21f, .13f), light(.60f, .36f, .22f), hair(.05f, .025f, .05f);
    p.soft({ { -.55f, -.62f }, { -.66f, 0 }, { -.55f, .55f }, { 0, .84f }, { .55f, .55f }, { .66f, 0 }, { .55f, -.62f }, { .2f, -.75f },
        { -.2f, -.75f } }, hair);
    p.soft({ { -.16f, -.95f }, { .16f, -.95f }, { .18f, -.45f }, { -.18f, -.45f } }, skin * .7f);
    p.soft({ { 0, -.62f }, { .22f, -.50f }, { .38f, -.18f }, { .40f, .22f }, { .24f, .50f }, { 0, .56f }, { -.24f, .50f }, { -.40f, .22f },
        { -.38f, -.18f }, { -.22f, -.50f } }, skin);
    p.soft({ { .02f, -.61f }, { .21f, -.49f }, { .365f, -.18f }, { .385f, .22f }, { .23f, .48f }, { .04f, .54f }, { .10f, .25f }, { .03f, .05f },
        { .13f, -.12f }, { .04f, -.20f }, { .08f, -.40f } }, light);
    for (float e : { -1.0f, 1.0f }) {
        p.soft({ { -.13f, .02f }, { 0, .085f }, { .13f, .02f }, { 0, -.035f } }, hue::white, .19f * e, .10f);
        p.disc(.19f * e, .115f, .047f, hue::teal, 12); p.disc(.19f * e, .115f, .022f, hue::black, 8);
        p.line({ { -.14f, .02f }, { -.04f, .095f }, { .06f, .095f }, { .15f, .03f } }, .030f, hair, .19f * e, .105f);
        p.line({ { -.14f * e, .04f }, { 0, .10f }, { .15f * e, .02f } }, .045f, hair, .20f * e, .24f);
    }
    p.line({ { .02f, .06f }, { .055f, -.11f }, { 0, -.14f }, { -.04f, -.12f } }, .022f, skin * .6f);
    p.soft({ { -.16f, 0 }, { -.05f, .055f }, { 0, .035f }, { .05f, .055f }, { .16f, 0 }, { .06f, -.075f }, { -.06f, -.075f } },
        Vec3(.55f, .07f, .10f), 0, -.31f); p.line({ { -.15f, 0 }, { 0, -.012f }, { .15f, 0 } }, .014f, hue::wine, 0, -.31f);
    for (int i = 0; i < 9; ++i) { const float a = .25f * PI + .5f * PI * (float)i / 8, x = std::cos(a) * .55f, y = .10f + std::sin(a) * .60f;
        const Vec3 c = i % 3 == 0 ? hue::orange : i % 3 == 1 ? hue::pink : hue::yellow;
        for (int j = 0; j < 5; ++j) { const float b = TWO_PI * (float)j / 5 + (float)i;
        p.disc(x + std::cos(b) * .062f, y + std::sin(b) * .062f, .052f, c, 8); } p.disc(x, y, .035f, hue::wine, 8); }
}
// 1: a heron standing in the harbour under a red sun.
void heron(Paint& p, Dice&) {
    p.fill(Vec3(.60f, .40f, .24f)); p.disc(.30f, .30f, .52f, hue::red, 28);
    for (int i = 0; i < 6; ++i) p.band(-p.hy, -p.hy + p.hy * (.62f - .1f * (float)i), lerp(Vec3(.05f, .26f, .32f), hue::navy, (float)i / 6));
    const Vec3 body(.30f, .36f, .44f), dark(.05f, .07f, .12f);
    p.line({ { -.08f, -.40f }, { -.06f, -.98f } }, .028f, dark); p.line({ { .06f, -.40f }, { .14f, -.68f }, { .08f, -.98f } }, .028f, dark);
    p.soft({ { -.34f, -.02f }, { 0, .10f }, { .30f, -.06f }, { .62f, -.44f }, { .20f, -.42f }, { -.16f, -.36f } }, body);
    for (int i = 0; i < 5; ++i) p.soft({ { 0, 0 }, { .30f, -.05f }, { .55f, -.24f }, { .22f, -.17f } }, i & 1 ? body * .7f : dark * 2,
        -.14f + .07f * (float)i, .02f - .065f * (float)i, 1);
    p.line(smooth({ { -.26f, -.10f }, { -.44f, .16f }, { -.22f, .34f }, { -.30f, .62f } }, false, 6), .12f, hue::white);
    p.soft({ { -.42f, .60f }, { -.32f, .72f }, { -.18f, .68f }, { -.20f, .57f } }, hue::white);
    p.shape({ { -.40f, .69f }, { -.40f, .58f }, { -.98f, .56f } }, hue::yellow);
    p.line({ { -.36f, .69f }, { -.18f, .69f }, { .12f, .58f } }, .036f, dark); p.disc(-.34f, .655f, .020f, hue::black, 8);
    p.line({ { -.20f, -.84f }, { .28f, -.84f } }, .014f, hue::cream); p.line({ { -.34f, -.93f }, { .42f, -.93f } }, .014f, hue::cream);
}
// 2: the city itself, folded like paper, in six colours.
void skyline(Paint& p, Dice& g) {
    p.fill(hue::navy); p.disc(-.5f * p.ux(), .52f * p.uy(), .22f, hue::cream, 24);
    p.disc(-.5f * p.ux() + .09f, .52f * p.uy() + .05f, .20f, hue::navy, 24);
    static const Vec3 c[5] = { hue::violet, hue::blue, hue::teal, hue::orange, hue::pink };
    for (int layer = 0; layer < 3; ++layer) {
        for (float x = -p.ux(); x < p.ux(); ) {
            const float w = g.in(.14f, .28f), h = p.uy() * (g.in(.9f, 1.5f) - .38f * (float)layer), y0 = -p.uy();
            const Vec3 col = c[g.n(5)] * (.55f + .25f * (float)layer);
            const float x1 = std::min(x + w, p.ux());
            p.shape({ { x, y0 }, { .5f * (x + x1), y0 }, { .5f * (x + x1), y0 + h }, { x, y0 + h - .06f } }, col); p.z -= .010f;
            p.shape({ { .5f * (x + x1), y0 }, { x1, y0 }, { x1, y0 + h - .10f }, { .5f * (x + x1), y0 + h } }, col * .62f); p.z -= .010f;
            x = x1 + (layer ? g.in(0, .10f) : 0);
        }
        p.over(); p.over();
    }
}
// 3: two hands almost touching, a spark between them.
void hands(Paint& p, Dice&) {
    p.fill(hue::orange); for (int i = 0; i < 16; ++i) { const float a = TWO_PI * (float)i / 16, b = a + PI / 16, r = 3;
        p.shape({ { 0, 0 }, { std::cos(a) * r, std::sin(a) * r }, { std::cos(b) * r, std::sin(b) * r } }, hue::yellow); p.z -= .010f; }
    p.over();
    const Line hand{ { -1.35f, -.30f }, { -1.35f, .16f }, { -.95f, .20f }, { -.72f, .30f }, { -.50f, .27f }, { -.22f, .17f }, { -.09f, .10f },
        { -.12f, .05f }, { -.40f, .11f }, { -.44f, .07f }, { -.20f, -.02f }, { -.20f, -.08f }, { -.46f, -.03f }, { -.48f, -.08f }, { -.27f, -.17f },
        { -.29f, -.22f }, { -.56f, -.16f }, { -.60f, -.21f }, { -.42f, -.30f }, { -.46f, -.34f }, { -.78f, -.27f }, { -1.0f, -.30f } };
    const Vec3 one(.17f, .09f, .06f), two(.60f, .42f, .33f);
    p.shape(hand, one, 0, -.03f); p.shape(hand, two, 0, -.03f, 1, true);
    p.shape({ { -1.4f, -.36f }, { -1.12f, -.36f }, { -1.12f, .15f }, { -1.4f, .15f } }, hue::blue);
    p.shape({ { 1.4f, -.36f }, { 1.12f, -.36f }, { 1.12f, .15f }, { 1.4f, .15f } }, hue::red);
    Line star; for (int i = 0; i < 16; ++i) { const float a = TWO_PI * (float)i / 16, r = i & 1 ? .055f : i % 4 ? .13f : .21f;
        star.push_back({ std::cos(a) * r, .04f + std::sin(a) * r }); } p.shape(star, hue::white);
    p.word("CLOSER", 0, -.86f, .26f, Look::Wide, hue::navy, 1.9f);
}
// 4: a cat asleep along the whole wall.
void cat(Paint& p, Dice&) {
    p.fill(hue::teal); p.band(-p.hy, -.55f * p.s, hue::pink);
    const Vec3 fur(.62f, .30f, .08f), stripe(.34f, .12f, .03f);
    p.line(smooth({ { .72f, -.42f }, { 1.05f, -.35f }, { 1.08f, .10f }, { .88f, .22f } }, false, 6), .15f, fur);
    p.soft({ { -.75f, -.55f }, { -.70f, -.05f }, { -.20f, .28f }, { .40f, .26f }, { .82f, -.08f }, { .85f, -.55f } }, fur);
    for (int i = 0; i < 5; ++i) p.line(smooth({ { -.02f + .17f * (float)i, .26f - .05f * (float)(i > 2 ? i - 2 : 0) },
        { .04f + .17f * (float)i, .10f }, { .01f + .17f * (float)i, -.06f } }, false, 3), .055f, stripe);
    p.shape({ { -.98f, .06f }, { -.93f, .38f }, { -.70f, .22f } }, fur); p.shape({ { -.36f, .06f }, { -.36f, .38f }, { -.60f, .22f } }, fur);
    p.soft({ { -1.02f, -.20f }, { -.90f, .18f }, { -.66f, .27f }, { -.42f, .18f }, { -.32f, -.20f }, { -.52f, -.46f }, { -.82f, -.46f } },
        fur * 1.12f);
    for (float e : { -1.0f, 1.0f }) { p.line(arc(-.67f + .17f * e, -.06f, .075f, .055f, PI, TWO_PI, 7), .026f, stripe);
        for (float a : { -.06f, .03f }) p.line({ { -.67f + .13f * e, -.24f + a * .4f }, { -.67f + .46f * e, -.24f + a } }, .010f, hue::white); }
    p.shape({ { -.71f, -.17f }, { -.63f, -.17f }, { -.67f, -.22f } }, hue::pink);
    p.line(smooth({ { -.77f, -.27f }, { -.70f, -.29f }, { -.67f, -.23f }, { -.64f, -.29f }, { -.57f, -.27f } }, false, 3), .016f, stripe);
    p.soft({ { -.60f, -.58f }, { -.55f, -.42f }, { -.20f, -.42f }, { -.14f, -.55f } }, fur * 1.12f);
    for (int i = 0; i < 3; ++i) p.word("Z", -.18f + .22f * (float)i, .42f + .14f * (float)i, .10f + .05f * (float)i, Look::Heavy, hue::cream);
}
// 5: great flat letters: a word the street says.
void word(Paint& p, Dice& g) {
    static const char* const says[6][2] = { { "STILL", "HERE" }, { "BREATHE", "OUT" }, { "HELLO", "NEIGHBOR" }, { "BIGGER", "DREAMS" }, { "LOOK", "UP" }, { "BE", "LOUD" } };
    const int i = g.n(6); static const Vec3 c[5] = { hue::red, hue::blue, hue::orange, hue::violet, hue::teal }; const Vec3 a = c[g.n(5)];
    p.fill(hue::yellow);
    for (int k = 0; k < 7; ++k) { const float x = -1.6f * p.ux() + .52f * p.ux() * (float)k;
        p.shape({ { x, -p.uy() }, { x + .26f * p.ux(), -p.uy() }, { x + .26f * p.ux() + .5f * p.uy(), p.uy() }, { x + .5f * p.uy(), p.uy() } },
        hue::pink); p.z -= .010f; }
    p.over();
    for (int k = 0; k < 2; ++k) { const float y = k ? -.80f : .10f;
        for (int d = 4; d >= 0; --d) p.word(says[i][k], .035f * (float)d, y - .030f * (float)d, .68f, Look::Heavy,
        d ? hue::black : k ? hue::white : a, 1.85f * p.ux()); }
}
// 6: a jazz quartet as cut paper.
void band(Paint& p, Dice&) {
    p.fill(Vec3(.46f, .10f, .07f)); p.shape({ { -.6f, 1.4f }, { .1f, 1.4f }, { .95f, -1.4f }, { -1.5f, -1.4f } }, Vec3(.60f, .24f, .06f));
    static const Vec3 suit[3] = { hue::navy, hue::teal, hue::violet }; const float at[3] = { -.72f, .02f, .74f };
    for (int i = 0; i < 3; ++i) {
        const float x = at[i]; const Vec3 skin = i == 1 ? Vec3(.12f, .06f, .04f) : Vec3(.24f, .12f, .07f);
        p.shape({ { x - .20f, -1.0f }, { x - .04f, -1.0f }, { x, -.38f }, { x + .05f, -1.0f }, { x + .21f, -1.0f }, { x + .20f, .20f },
            { x + .10f, .32f }, { x - .12f, .32f }, { x - .22f, .18f } }, suit[i]);
        p.shape({ { x - .07f, .32f }, { x + .06f, .32f }, { x, .06f } }, hue::white); p.disc(x + (i - 1) * .03f, .49f, .125f, skin, 14, .16f);
        p.shape({ { x - .19f, .57f }, { x + .19f, .55f }, { x + .13f, .60f }, { x + .11f, .72f }, { x - .11f, .73f }, { x - .13f, .61f } },
            hue::black);
    }
    const Vec3 brass = hue::yellow;
    p.line(smooth({ { -.66f, .42f }, { -.50f, .36f }, { -.42f, -.10f }, { -.30f, -.22f }, { -.20f, -.08f }, { -.18f, .08f } }, false, 5), .085f,
        brass); p.shape({ { -.28f, .04f }, { -.06f, .16f }, { -.10f, .02f }, { -.22f, -.06f } }, brass);
    p.soft({ { .02f, -.92f }, { .34f, -.92f }, { .40f, -.62f }, { .28f, -.42f }, { .36f, -.22f }, { .20f, -.08f }, { .06f, -.22f }, { .10f, -.42f },
        { -.02f, -.62f } }, hue::timber * 1.6f); p.line({ { .20f, -.60f }, { .20f, .62f } }, .040f, hue::black);
        p.line({ { -.12f, -.30f }, { .44f, -.46f } }, .014f, hue::cream);
    p.line({ { .66f, .46f }, { 1.18f, .56f } }, .030f, brass);
    p.shape({ { 1.12f, .50f }, { 1.34f, .42f }, { 1.34f, .74f }, { 1.12f, .60f } }, brass); p.line({ { .78f, .16f }, { .88f, .46f } }, .08f, suit[2]);
}
// 7: fishes in a ring, in the manner of tiles.
void fishes(Paint& p, Dice&) {
    p.fill(hue::white); const float step = .5f;
    for (float x = -p.ux() + .25f; x < p.ux() - .1f; x += step) for (float y = -p.uy() + .25f; y < p.uy() - .1f; y += step) {
        p.shape({ { x, y + .20f }, { x + .20f, y }, { x, y - .20f }, { x - .20f, y } }, hue::sky); p.z -= .010f; }
    p.over(); p.disc(0, 0, .92f, hue::navy, 32); p.disc(0, 0, .84f, hue::white, 32); p.disc(0, 0, .80f, hue::blue, 32);
    for (int i = 0; i < 5; ++i) {
        const float a = TWO_PI * (float)i / 5, c = std::cos(a), n = std::sin(a); const Vec3 col = i & 1 ? hue::orange : hue::white;
        auto turn = [&](Line q) { for (Pt& v : q) { const float x = v.x, y = v.y + .50f; v = { x * c - y * n, x * n + y * c }; } return q; };
        p.shape(turn(smooth({ { -.28f, 0 }, { -.05f, .13f }, { .16f, .04f }, { .32f, .15f }, { .28f, 0 }, { .32f, -.13f }, { .16f, -.04f },
            { -.05f, -.13f } }, true, 3)), col);
        for (float x : { -.06f, .03f, .11f }) p.line(turn({ { x, .07f }, { x + .03f, 0 }, { x, -.07f } }), .018f, hue::navy);
            p.shape(turn({ { -.21f, .035f }, { -.18f, .055f }, { -.15f, .035f }, { -.18f, .015f } }), hue::navy);
    }
    p.disc(0, 0, .17f, hue::yellow, 16); p.disc(0, 0, .09f, hue::red, 14);
}
// 8: a whale over the roofs.
void whale(Paint& p, Dice& g) {
    p.fill(Vec3(.08f, .10f, .26f));
    for (int i = 0; i < 34; ++i) { p.disc(g.in(-.97f, .97f) * p.ux(), g.in(-.4f, .97f) * p.uy(), g.in(.008f, .022f), hue::cream, 5); p.z -= .010f; }
        p.over();
    p.soft({ { -1.02f, .02f }, { -.80f, .34f }, { -.20f, .46f }, { .40f, .26f }, { .80f, .16f }, { 1.02f, .46f }, { 1.14f, .40f }, { 1.04f, .14f },
        { 1.22f, -.06f }, { 1.10f, -.12f }, { .84f, .02f }, { .30f, -.20f }, { -.40f, -.30f }, { -.90f, -.20f } }, hue::blue * 1.3f);
    p.soft({ { -1.0f, -.02f }, { -.40f, -.08f }, { .30f, -.10f }, { .10f, -.22f }, { -.40f, -.29f }, { -.88f, -.19f } }, hue::white);
    for (int i = 0; i < 6; ++i) p.line(smooth({ { -.94f + .05f * (float)i, -.05f - .032f * (float)i }, { -.4f, -.11f - .032f * (float)i },
        { .16f - .08f * (float)i, -.12f - .030f * (float)i } }, false, 3), .010f, hue::navy);
    p.soft({ { -.30f, -.10f }, { -.05f, -.14f }, { .06f, -.52f }, { -.16f, -.40f } }, hue::navy * 2.4f); p.disc(-.68f, .06f, .035f, hue::white, 10);
    p.disc(-.68f, .06f, .020f, hue::black, 8);
    for (float x = -p.ux(); x < p.ux() - .1f; x += .30f) { const float h = g.in(.14f, .34f);
        p.shape({ { x, -p.uy() }, { x + .28f, -p.uy() }, { x + .28f, -p.uy() + h }, { x + .14f, -p.uy() + h + (g.chance(.4f) ? .10f : 0) },
        { x, -p.uy() + h } }, hue::black); p.z -= .010f; } p.over();
}
// 9: circles inside squares, a lesson in colour.
void circles(Paint& p, Dice& g) {
    static const Vec3 c[8] = { hue::red, hue::orange, hue::yellow, hue::teal, hue::blue, hue::pink, hue::cream, hue::navy };
    const int nx = std::max(2, (int)std::lround(p.hx / 1.3f)), ny = std::max(2, (int)std::lround(p.hy / 1.3f));
    const float w = p.hx / (float)nx, h = p.hy / (float)ny, r = std::min(w, h);
    for (int x = 0; x < nx; ++x) for (int y = 0; y < ny; ++y) {
        const float cx = -p.hx + w * (2 * (float)x + 1), cy = -p.hy + h * (2 * (float)y + 1); int k = g.n(8);
        sheet(p.m, p.w, cx, cy, p.z, w, h, c[k]);
        for (int i = 0; i < 3; ++i) { k = (k + 1 + g.n(6)) % 8;
            round(p.m, p.w, cx, cy, p.z + .010f * (float)(i + 1), r * (.90f - .27f * (float)i), r * (.90f - .27f * (float)i), c[k], 18); }
    }
}
// 10: a boy with a paper aeroplane that has become a bird.
void plane(Paint& p, Dice&) {
    p.fill(Vec3(.42f, .54f, .58f)); p.band(-p.hy, -.80f * p.s, hue::cream * .8f);
    p.shape({ { -.88f, -.86f }, { -.76f, -.86f }, { -.70f, -.44f }, { -.64f, -.86f }, { -.52f, -.86f }, { -.54f, -.32f }, { -.84f, -.32f } },
        hue::navy); p.shape({ { -.86f, -.34f }, { -.52f, -.34f }, { -.54f, .06f }, { -.84f, .06f } }, hue::red);
        p.line({ { -.58f, .02f }, { -.34f, .18f }, { -.20f, .40f } }, .085f, hue::red); p.disc(-.19f, .42f, .045f, Vec3(.30f, .17f, .10f), 10);
    p.disc(-.69f, .19f, .13f, Vec3(.30f, .17f, .10f), 16);
    p.soft({ { -.84f, .18f }, { -.82f, .34f }, { -.66f, .38f }, { -.54f, .26f }, { -.70f, .26f } }, hue::black);
    p.line({ { -.80f, .02f }, { -.92f, -.18f }, { -.86f, -.34f } }, .075f, hue::red * .8f);
    for (int i = 0; i < 9; ++i) p.disc(-.06f + .085f * (float)i, .50f + .05f * std::sin((float)i * .9f), .013f, hue::white, 6);
    p.shape({ { .66f, .42f }, { 1.02f, .60f }, { .84f, .36f } }, hue::white);
    p.shape({ { .66f, .42f }, { .84f, .36f }, { .78f, .24f } }, hue::steel * 1.4f);
    p.soft({ { .84f, .46f }, { .92f, .92f }, { 1.10f, 1.02f }, { 1.02f, .56f } }, hue::white);
    p.soft({ { .72f, .48f }, { .56f, .86f }, { .70f, .96f }, { .90f, .52f } }, hue::cream);
    p.shape({ { 1.0f, .62f }, { 1.14f, .60f }, { 1.02f, .54f } }, hue::orange);
}
// 11: fruit, five feet across: the market's own wall.
void fruit(Paint& p, Dice& g) {
    p.fill(hue::pink); p.disc(0, -1.55f * p.uy() + .1f, 1.15f * p.uy(), hue::cream, 28);
    for (int i = 0; i < 3; ++i) { const float x = (-.62f + .62f * (float)i) * p.ux(), y = -.12f + .12f * (float)(i & 1);
        const int k = (i + g.n(2)) % 3;
        if (k == 0) { p.disc(x, y, .40f, hue::green, 26); p.disc(x, y, .365f, hue::white, 26); p.disc(x, y, .33f, hue::red, 26);
            for (int s = 0; s < 9; ++s) { const float a = TWO_PI * (float)s / 9;
            p.soft(leaf(.06f, .018f, a), hue::black, x + std::cos(a) * .18f, y + std::sin(a) * .18f, 1, false, 2); } }
        else if (k == 1) { p.disc(x, y, .40f, hue::orange, 26); p.disc(x, y, .35f, hue::cream, 26);
            for (int s = 0; s < 9; ++s) { const float a = TWO_PI * (float)s / 9, b = a + .55f;
            p.shape({ { x + std::cos(a + .27f) * .03f, y + std::sin(a + .27f) * .03f }, { x + std::cos(a) * .31f, y + std::sin(a) * .31f },
            { x + std::cos(b) * .31f, y + std::sin(b) * .31f } }, hue::orange); } }
        else { p.soft({ { -.34f, .10f }, { -.10f, .40f }, { .12f, .36f }, { .34f, .06f }, { .22f, -.34f }, { 0, -.42f }, { -.24f, -.32f } },
            hue::lime, x, y); p.soft({ { -.27f, .08f }, { -.08f, .32f }, { .10f, .29f }, { .27f, .05f }, { .17f, -.28f }, { 0, -.34f },
            { -.18f, -.26f } }, Vec3(.60f, .62f, .24f), x, y); p.disc(x, y - .08f, .15f, hue::timber, 16);
            p.disc(x - .04f, y - .03f, .045f, hue::pine, 8); }
        p.soft(leaf(.26f, .07f, .9f), hue::green * 1.4f, x, y + .38f, 1, false, 3); }
}
// 12: a dragon made of one ribbon.
void dragon(Paint& p, Dice&) {
    p.fill(hue::wine); const float X = std::min(1.35f, p.ux() * .92f); Line spine;
    for (int i = 0; i <= 30; ++i) { const float t = (float)i / 30;
        spine.push_back({ X * (1 - 1.72f * t), .34f * std::sin(t * 9.0f) * (.6f + .4f * t) }); }
    for (int i = 0; i < 6; ++i) p.soft({ { -.18f, -.03f }, { -.08f, .06f }, { .02f, .02f }, { .10f, .08f }, { .20f, -.03f } }, hue::brick * 1.4f,
        X * (-.8f + .33f * (float)i), (i & 1 ? .66f : -.70f) * std::min(1.0f, p.uy()), 1.3f);
    p.line(spine, .24f, hue::gold); p.line(spine, .19f, hue::green * 1.6f);
    for (size_t i = 1; i + 2 < spine.size(); ++i) { const Pt a = spine[i], b = spine[i + 1];
        const float l = std::hypot(b.x - a.x, b.y - a.y), nx = (b.y - a.y) / l, ny = -(b.x - a.x) / l;
        p.shape({ { a.x + nx * .095f, a.y + ny * .095f }, { b.x + nx * .095f, b.y + ny * .095f },
        { .5f * (a.x + b.x) + nx * .20f, .5f * (a.y + b.y) + ny * .20f } }, hue::orange); p.z -= .010f;
        p.line({ { a.x - nx * .07f, a.y - ny * .07f }, { b.x - nx * .01f, b.y - ny * .01f } }, .016f, hue::yellow); p.z -= .010f; }
    p.over(); p.over(); const Pt h = spine.back();
    p.soft({ { .20f, .18f }, { -.05f, .22f }, { -.30f, .10f }, { -.40f, .10f }, { -.38f, .01f }, { -.12f, -.02f }, { -.32f, -.12f },
        { -.10f, -.18f }, { .18f, -.14f } }, hue::green * 1.6f, h.x, h.y);
        p.line({ { .04f, .18f }, { .20f, .34f }, { .34f, .32f } }, .035f, hue::gold, h.x, h.y);
        p.disc(h.x - .07f, h.y + .11f, .040f, hue::white, 10); p.disc(h.x - .08f, h.y + .11f, .020f, hue::black, 8);
    for (float e : { .05f, -.06f }) p.line(smooth({ { -.34f, .06f }, { -.44f, .06f + 3 * e }, { -.30f, .06f + 5 * e } }, false, 4), .014f,
        hue::yellow, h.x, h.y); for (int i = 0; i < 4; ++i) p.shape({ { -.28f + .055f * (float)i, .012f }, { -.24f + .055f * (float)i, .012f },
        { -.26f + .055f * (float)i, -.045f } }, hue::white, h.x, h.y);
}
// 13: waves of colour, edge to edge; a small house rides them.
void waves(Paint& p, Dice&) {
    static const Vec3 c[7] = { hue::cream, hue::yellow, hue::orange, hue::red, hue::violet, hue::blue, hue::navy }; p.fill(c[0]);
    for (int i = 1; i < 7; ++i) { Line q{ { -p.ux(), -p.uy() } };
        for (int j = 0; j <= 18; ++j) { const float x = p.ux() * (-1 + 2 * (float)j / 18);
        q.push_back({ x, p.uy() * (.80f - .27f * (float)i) + .13f * std::sin(2.6f * x + 1.3f * (float)i) }); } q.push_back({ p.ux(), -p.uy() });
        if (i == 3) { const float y = p.uy() * -.01f + .16f;
            p.shape({ { -.14f, y - .16f }, { .16f, y - .12f }, { .15f, y + .12f }, { -.15f, y + .08f } }, hue::white);
            p.shape({ { -.20f, y + .07f }, { .20f, y + .12f }, { -.02f, y + .29f } }, hue::teal);
            p.shape({ { -.03f, y - .14f }, { .05f, y - .13f }, { .05f, y + .02f }, { -.03f, y + .01f } }, hue::red); }
        p.shape(q, c[i]); }
}
} // namespace

void mural(const Inks& k, const Wall& w, int which, float half, float high, Dice& g) {
    // Figures fit the smaller side; wide ones may use more of a wide wall.
    static const float wide[kMurals] = { 1.0f, 1.0f, 1.0f, 1.42f, 1.15f, 1.0f, 1.36f, 1.0f, 1.25f, 1.0f, 1.16f, 1.0f, 1.42f, 1.0f };
    const int i = ((which % kMurals) + kMurals) % kMurals;
    Paint p{ skin(k.big, S::Plaster), w, half, high, std::min(high, half / wide[i]) };
    static void (*const all[kMurals])(Paint&, Dice&) = { face, heron, skyline, hands, cat, word, band, fishes, whale, circles, plane, fruit, dragon,
        waves };
    all[i](p, g);
}

} // namespace nysign
} // namespace pm
