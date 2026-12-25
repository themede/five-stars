// Painted things: the pictures of the museum, which nobody has painted before, and
// the coloured windows of the cathedral. Both are flat shapes laid over each other,
// a centimetre apart so that none flickers through the next.
#include "NyHallsBKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;

namespace {
// A canvas: x and y run from -1 to 1 over the picture, layers count outwards.
struct Canvas {
    Mesh& m;
    Face f;
    float hw, hh;
    uint32_t seed;
    float rnd() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; }
    float d(int layer) const { return .03f + .009f * (float)layer; }
    void area(float x0, float x1, float y0, float y1, int layer, const Vec3& c) { panel(m, f, std::max(x0, -1.0f) * hw, std::min(x1, 1.0f) * hw, std::max(y0, -1.0f) * hh, std::min(y1, 1.0f) * hh, d(layer), c); }
    void round(float x, float y, float r, int layer, const Vec3& c, int n = 16) { ellipse(m, f, x * hw, y * hh, r * hh, r * hh, d(layer), c, n); }
    void oval(float x, float y, float rx, float ry, int layer, const Vec3& c, int n = 14) { ellipse(m, f, x * hw, y * hh, rx * hh, ry * hh, d(layer), c, n); }
    void shape(int layer, std::vector<P2> p, const Vec3& c) { for (P2& q : p) { q.x *= hw; q.y *= hh; } patch(m, f, d(layer), p, c); }
    void stroke(float x0, float y0, float x1, float y1, float thick, int layer, const Vec3& c) { bar(m, f, x0 * hw, y0 * hh, x1 * hw, y1 * hh, thick * hh, d(layer) - .004f, d(layer), c); }
    // From one colour to the other in bands, upwards.
    void wash(float y0, float y1, const Vec3& low, const Vec3& high, int n, int layer) { for (int i = 0; i < n; ++i) area(-1, 1, lerpf(y0, y1, (float)i / (float)n), lerpf(y0, y1, (float)(i + 1) / (float)n), layer, lerp(low, high, ((float)i + .5f) / (float)n)); }
};

void harbour(Canvas& c) {
    c.wash(-.15f, 1, Vec3(.62f, .34f, .16f), Vec3(.14f, .20f, .36f), 7, 0);
    c.wash(-1, -.15f, Vec3(.04f, .09f, .14f), Vec3(.30f, .24f, .20f), 6, 0);
    const float sx = -.4f + .8f * c.rnd();
    c.round(sx, .08f, .17f, 1, Vec3(.80f, .52f, .18f));
    for (int i = 0; i < 9; ++i) { const float y = -.2f - .085f * (float)i, w = .05f + .035f * (float)i * c.rnd(); c.area(sx - w, sx + w, y, y + .03f, 1, Vec3(.74f, .48f, .20f)); }
    for (int i = 0; i < 4; ++i) {
        const float x = -.8f + .5f * (float)i + .2f * c.rnd(), y = -.2f - .4f * c.rnd(), s = .22f + .3f * -y;
        c.shape(2, { { x - .5f * s, y }, { x + .5f * s, y }, { x + .38f * s, y - .16f * s }, { x - .4f * s, y - .16f * s } }, Vec3(.05f, .04f, .05f));
        c.shape(2, { { x + .02f, y + .05f * s }, { x + .45f * s, y + .05f * s }, { x + .02f, y + 1.5f * s } }, Vec3(.68f, .60f, .46f));
        c.shape(2, { { x - .01f, y + .05f * s }, { x - .01f, y + 1.3f * s }, { x - .35f * s, y + .05f * s } }, Vec3(.50f, .36f, .26f));
    }
}
void circles(Canvas& c) {
    c.area(-1, 1, -1, 1, 0, Vec3(.68f, .63f, .52f));
    const Vec3 ink[5] = { { .56f, .07f, .04f }, { .05f, .10f, .30f }, { .66f, .44f, .06f }, { .05f, .05f, .055f }, { .10f, .32f, .30f } };
    for (int i = 0; i < 6; ++i) {
        const float r = .12f + .26f * c.rnd(), x = -.6f + 1.2f * c.rnd(), y = -.6f + 1.2f * c.rnd();
        c.round(x, y, r, 1 + i % 3, ink[i % 5], 20);
        if (i & 1) c.round(x, y, .6f * r, 4, ink[(i + 2) % 5], 16);
    }
    for (int i = 0; i < 7; ++i) { const float a = 2.2f * c.rnd(), x = -.6f + 1.2f * c.rnd(), y = -.5f + c.rnd(), l = .2f + .3f * c.rnd(); c.stroke(x - std::cos(a) * l, y - std::sin(a) * l, x + std::cos(a) * l, y + std::sin(a) * l, .012f + .02f * c.rnd(), 5, ink[(i * 3) % 5]); }
}
void portrait(Canvas& c) {
    const Vec3 skins[4] = { { .58f, .38f, .26f }, { .32f, .18f, .11f }, { .66f, .46f, .34f }, { .44f, .27f, .17f } }, coats[4] = { { .09f, .05f, .05f }, { .06f, .10f, .16f }, { .30f, .05f, .05f }, { .08f, .14f, .09f } }, hairs[4] = { { .06f, .035f, .02f }, { .40f, .38f, .34f }, { .24f, .11f, .04f }, { .03f, .03f, .03f } };
    const int k = (int)(c.rnd() * 3.99f), h = (int)(c.rnd() * 3.99f);
    const float lean = -.12f + .24f * c.rnd();
    const Vec3 skin = skins[k];
    c.wash(-1, 1, Vec3(.05f, .04f, .03f), Vec3(.15f, .11f, .07f), 5, 0);
    c.shape(1, { { -.9f, -1 }, { .9f, -1 }, { .72f, -.42f }, { .25f, -.18f }, { -.25f, -.18f }, { -.72f, -.42f } }, coats[(k + h) % 4]);
    c.oval(lean, .34f, .33f, .42f, 1, hairs[h]);
    c.shape(2, { { -.13f, -.3f }, { .13f, -.3f }, { .13f + .5f * lean, .1f }, { -.13f + .5f * lean, .1f } }, skin * .8f);
    c.shape(3, { { -.3f, -.2f }, { 0, -.52f }, { .3f, -.2f }, { .16f, -.14f }, { 0, -.3f }, { -.16f, -.14f } }, kPaper);
    c.oval(lean, .26f, .23f, .31f, 3, skin);
    c.oval(lean + .07f, .25f, .13f, .24f, 4, skin * 1.2f);
    for (float q : { -.10f, .10f }) { c.oval(lean + q * (c.hh / c.hw) + .02f, .30f, .035f, .02f, 5, Vec3(.04f, .03f, .03f), 8); c.stroke(lean + q * (c.hh / c.hw) - .03f, .37f, lean + q * (c.hh / c.hw) + .06f, .375f, .009f, 5, hairs[h]); }
    c.stroke(lean + .03f, .28f, lean + .05f, .19f, .012f, 5, skin * .75f);
    c.stroke(lean - .04f, .105f, lean + .10f, .11f, .014f, 5, Vec3(.40f, .10f, .08f));
    if (h & 1) c.shape(4, { { lean - .42f, .56f }, { lean + .42f, .56f }, { lean + .26f, .66f }, { lean + .2f, .92f }, { lean - .2f, .92f }, { lean - .26f, .66f } }, hairs[3]);   // a hat
}
void tableTop(Canvas& c) {
    c.wash(-.25f, 1, Vec3(.16f, .12f, .08f), Vec3(.07f, .06f, .05f), 4, 0);
    c.area(-1, 1, -1, -.25f, 0, Vec3(.30f, .17f, .09f));
    c.shape(1, { { -.75f, -.35f }, { .55f, -.3f }, { .8f, -.8f }, { -.55f, -.92f } }, Vec3(.66f, .64f, .58f));
    c.shape(2, { { -.55f, -.92f }, { -.2f, -.88f }, { -.1f, -.45f }, { -.3f, -.4f } }, Vec3(.50f, .49f, .46f));
    const Vec3 glass(.05f, .13f, .07f);
    c.area(-.55f, -.33f, -.5f, .15f, 3, glass); c.shape(3, { { -.55f, .15f }, { -.33f, .15f }, { -.40f, .34f }, { -.48f, .34f } }, glass); c.area(-.48f, -.40f, .34f, .62f, 3, glass);
    c.area(-.52f, -.49f, -.4f, .1f, 4, Vec3(.30f, .40f, .30f)); c.area(-.54f, -.34f, -.25f, 0, 4, Vec3(.60f, .54f, .40f));
    c.oval(.22f, -.40f, .46f, .15f, 3, Vec3(.12f, .20f, .36f)); c.oval(.22f, -.36f, .43f, .10f, 4, Vec3(.50f, .52f, .54f));
    const Vec3 fruit[4] = { { .62f, .10f, .05f }, { .68f, .36f, .05f }, { .38f, .48f, .10f }, { .26f, .06f, .14f } };
    for (int i = 0; i < 7; ++i) { const float x = -.06f + .1f * (float)i * .9f, y = -.26f + (i & 1 ? .16f : 0.0f); c.round(x, y, .125f, 5 + (i & 1), fruit[(i * 3 + (int)(c.rnd() * 2)) % 4], 12); c.round(x - .03f, y + .05f, .035f, 7, Vec3(.76f, .66f, .52f), 6); }
    c.round(-.12f, -.7f, .12f, 5, fruit[1], 12);
}
void mountains(Canvas& c) {
    c.wash(-.1f, 1, Vec3(.66f, .56f, .42f), Vec3(.22f, .36f, .50f), 6, 0);
    const Vec3 far_(.36f, .42f, .52f), close(.06f, .13f, .09f);
    for (int r = 0; r < 4; ++r) {
        const float base = .45f - .33f * (float)r, t = (float)r / 3.0f;
        float x = -1, y = base * .6f;
        while (x < 1) {
            const float nx = std::min(1.0f, x + .22f + .2f * c.rnd()), ny = base - .28f + .5f * c.rnd() * (1.0f - .4f * t);
            c.shape(1 + r, { { x, -1 }, { nx, -1 }, { nx, ny }, { x, y } }, lerp(far_, close, t) * (y < ny ? 1.12f : .9f));
            if (r == 0 && ny > .38f) c.shape(1, { { nx, ny }, { nx - .06f, ny - .12f }, { nx + .001f, ny - .16f } }, kWhite);
            x = nx; y = ny;
        }
    }
    c.shape(5, { { -.15f, -1 }, { .4f, -1 }, { .16f, -.62f }, { .22f, -.45f }, { .14f, -.45f }, { .02f, -.62f } }, Vec3(.40f, .50f, .56f));       // a river
}
void nightTown(Canvas& c) {
    c.wash(-1, 1, Vec3(.09f, .10f, .20f), Vec3(.02f, .03f, .09f), 5, 0);
    c.round(.55f, .62f, .13f, 1, Vec3(.74f, .70f, .52f));
    for (int r = 0; r < 2; ++r)
        for (float x = -1; x < 1;) {
            const float w = .13f + .16f * c.rnd(), top = -.3f + .8f * c.rnd() - .35f * (float)r;
            const Vec3 wallCol = r ? Vec3(.035f, .03f, .045f) : Vec3(.07f, .08f, .15f);
            c.area(x, x + w, -.8f, top, 1 + 2 * r, wallCol);
            for (float y = -.7f; y < top - .08f; y += .13f) for (float q = x + .03f; q < std::min(x + w, 1.0f) - .05f; q += .07f) if (c.rnd() < .34f) c.area(q, q + .035f, y, y + .07f, 2 + 2 * r, c.rnd() < .8f ? Vec3(.80f, .56f, .20f) : Vec3(.40f, .55f, .60f));
            x += w;
        }
    c.area(-1, 1, -1, -.8f, 5, Vec3(.05f, .06f, .10f));
    for (int i = 0; i < 9; ++i) { const float x = -.95f + .22f * (float)i; c.area(x, x + .03f, -1, -.82f, 6, Vec3(.52f, .36f, .14f)); }
}
void orchard(Canvas& c) {                                  // all dabs, no lines
    c.wash(-.05f, 1, Vec3(.60f, .62f, .52f), Vec3(.28f, .46f, .62f), 5, 0);
    c.wash(-1, -.05f, Vec3(.20f, .30f, .08f), Vec3(.46f, .48f, .16f), 5, 0);
    for (int t = 0; t < 5; ++t) {
        const float x = -.8f + .4f * (float)t, y = -.25f - .25f * (float)(t % 2), s = 1.0f + .35f * (float)(t % 2);
        c.area(x - .02f * s, x + .02f * s, y - .22f * s, y + .1f, 1, Vec3(.20f, .12f, .10f));
        c.oval(x, y - .23f * s, .22f * s, .05f * s, 1, Vec3(.12f, .18f, .14f), 8);
        for (int i = 0; i < 13; ++i) { const float a = TWO_PI * c.rnd(), r = .26f * s * std::sqrt(c.rnd()); c.round(x + std::cos(a) * r * c.hh / c.hw, y + .3f * s + std::sin(a) * r, .06f * s, 2 + i % 3, i % 4 ? Vec3(.16f + .2f * c.rnd(), .36f + .16f * c.rnd(), .08f) : Vec3(.70f, .40f, .36f), 6); }
    }
}
void fields(Canvas& c) {                                   // two soft-edged fields of one colour on another
    const Vec3 g[4][3] = { { { .34f, .05f, .03f }, { .58f, .14f, .04f }, { .12f, .02f, .03f } }, { { .06f, .09f, .20f }, { .12f, .26f, .44f }, { .62f, .56f, .40f } }, { { .52f, .36f, .05f }, { .70f, .54f, .16f }, { .38f, .14f, .04f } }, { { .05f, .12f, .10f }, { .14f, .32f, .24f }, { .04f, .05f, .06f } } };
    const Vec3* k = g[(int)(c.rnd() * 3.99f)];
    const float cut = -.1f + .35f * c.rnd();
    c.area(-1, 1, -1, 1, 0, k[0]);
    for (int i = 0; i < 4; ++i) { const float e = .20f - .035f * (float)i; c.area(-1 + e, 1 - e, cut + .5f * e, 1 - e, 1 + i, lerp(k[0], k[1], .25f * (float)(i + 1))); c.area(-1 + e, 1 - e, -1 + e, cut - .06f - .5f * e, 1 + i, lerp(k[0], k[2], .25f * (float)(i + 1))); }
}
void weave(Canvas& c) {                                    // a woven hanging: squares on their corners
    const Vec3 y[4] = { { .44f, .07f, .05f }, { .07f, .10f, .22f }, { .60f, .50f, .32f }, { .50f, .28f, .06f } };
    c.area(-1, 1, -1, 1, 0, y[1]);
    c.area(-.94f, .94f, -.95f, .95f, 1, y[2]);
    c.area(-.88f, .88f, -.91f, .91f, 2, y[0]);
    const int n = std::max(2, (int)std::lround(3 * c.hw / c.hh)), r = 3;
    for (int i = 0; i < n; ++i) for (int k = 0; k < r; ++k) {
        const float x = -.88f + 1.76f * ((float)i + .5f) / (float)n, v = -.91f + 1.82f * ((float)k + .5f) / (float)r, a = .84f / (float)n, b = .86f / (float)r;
        for (int l = 0; l < 4; ++l) { const float s = 1.0f - .25f * (float)l; c.shape(3 + l, { { x - a * s, v }, { x, v - b * s }, { x + a * s, v }, { x, v + b * s } }, y[(l + i + k + 2) % 4]); }
    }
}
void storm(Canvas& c) {
    c.wash(-1, 1, Vec3(.04f, .08f, .09f), Vec3(.16f, .17f, .18f), 6, 0);
    for (int i = 0; i < 16; ++i) { const float x = -1 + 1.7f * c.rnd(), y = .1f + .8f * c.rnd(), l = .10f + .2f * c.rnd(); c.stroke(x, y, x + l, y + .4f * l, .05f + .05f * c.rnd(), 1 + i % 3, lerp(Vec3(.10f, .11f, .13f), Vec3(.42f, .40f, .34f), c.rnd())); }
    for (int r = 0; r < 4; ++r) for (int i = 0; i < 6; ++i) {
        const float x = -1 + .333f * (float)i, y = -.15f - .22f * (float)r, h = .10f + .16f * c.rnd();
        c.shape(4 + r, { { x, -1 }, { x + .333f, -1 }, { x + .333f, y - .06f }, { x + .22f, y + h }, { x + .1f, y } }, lerp(Vec3(.16f, .28f, .28f), Vec3(.02f, .06f, .07f), (float)r / 3.0f));
        c.shape(4 + r, { { x + .22f, y + h + .02f }, { x + .10f, y + .02f }, { x + .16f, y + .3f * h } }, kWhite * .85f);
    }
    c.shape(5, { { -.12f, .02f }, { .32f, .14f }, { .24f, -.06f }, { -.04f, -.12f } }, Vec3(.06f, .035f, .02f));          // the ship, heeling
    for (float x : { .02f, .17f }) { c.stroke(x, .04f, x - .12f, .55f, .012f, 6, Vec3(.05f, .03f, .02f)); c.shape(6, { { x - .02f, .16f }, { x - .11f, .5f }, { x + .06f, .22f } }, Vec3(.56f, .50f, .38f)); }
}
} // namespace

void Inner::framed(const Face& f, float u, float y, float hw, float hh, int subject, const Vec3& frame) {
    const Vec3 p = f.at(u, y);
    Canvas c{ tinyAt(p, NySkin::Plaster), f.by(u, y), hw, hh, 0x7F4A7C15u ^ (uint32_t)(subject * 7919 + (int)(hw * 1000.0f) * 31 + (int)(std::fabs(u) * 100.0f)) };
    switch (subject % 10) {
    case 0: harbour(c); break;
    case 1: circles(c); break;
    case 2: portrait(c); break;
    case 3: tableTop(c); break;
    case 4: mountains(c); break;
    case 5: nightTown(c); break;
    case 6: orchard(c); break;
    case 7: fields(c); break;
    case 8: weave(c); break;
    default: storm(c); break;
    }
    Mesh& m = midAt(p, NySkin::Wood);
    const float t = std::min(.13f, .05f + .05f * hh);
    const Face g = f.by(u, y);
    for (float q : { -1.0f, 1.0f }) {
        slab(m, g, q > 0 ? hw : -hw - t, q > 0 ? hw + t : -hw, -hh - t, hh + t, 0, .12f, frame);
        slab(m, g, -hw, hw, q > 0 ? hh : -hh - t, q > 0 ? hh + t : -hh, 0, .12f, frame);
        slab(m, g, q > 0 ? hw + .3f * t : -hw - .6f * t, q > 0 ? hw + .6f * t : -hw - .3f * t, -hh - .6f * t, hh + .6f * t, .12f, .14f, frame * 1.25f);
        slab(m, g, -hw - .3f * t, hw + .3f * t, q > 0 ? hh + .3f * t : -hh - .6f * t, q > 0 ? hh + .6f * t : -hh - .3f * t, .12f, .14f, frame * 1.25f);
    }
    // The label, with two lines on it that nobody reads.
    const float x = hw + t + .24f;
    slab(c.m, g, x - .09f, x + .09f, std::max(-hh, 1.35f - y), std::max(-hh, 1.35f - y) + .11f, 0, .012f, kPaper);
}

// ============================= coloured windows ===============================
void Inner::stained(const Face& f, const Open& o, int lights, int theme, const Vec3& stone, bool rich) {
    // Glass is in the glow mesh: by day a colour, by night a light. A dark sheet
    // behind the pieces is the lead between them.
    static const Vec3 kPot[5][5] = {
        { { .05f, .13f, .62f }, { .62f, .05f, .04f }, { .10f, .36f, .66f }, { .80f, .55f, .10f }, { .06f, .34f, .18f } },
        { { .50f, .04f, .05f }, { .06f, .12f, .55f }, { .78f, .40f, .06f }, { .34f, .08f, .40f }, { .74f, .64f, .34f } },
        { { .05f, .36f, .26f }, { .10f, .22f, .62f }, { .72f, .60f, .14f }, { .55f, .07f, .06f }, { .30f, .58f, .50f } },
        { { .28f, .07f, .46f }, { .08f, .16f, .60f }, { .70f, .16f, .20f }, { .80f, .58f, .16f }, { .12f, .40f, .54f } },
        { { .72f, .46f, .08f }, { .60f, .10f, .04f }, { .08f, .18f, .56f }, { .78f, .68f, .40f }, { .14f, .36f, .14f } } };
    const Vec3* pot = kPot[theme % 5];
    const Vec3 p = f.at(o.u, o.spring);
    infill(fineAt(p, NySkin::Metal), f, o, .0f, pot[0] * .22f + Vec3(.008f, .008f, .012f), 5);
    Mesh& g = fine.at(p).glow;                              // the big pieces, seen down the whole church
    Mesh& h = mid.at(p).glow;                               // what is painted on them
    const float each = 2.0f * o.w / (float)lights, spring = o.spring - .12f * o.w - .5f * each, high = spring - o.y0;
    for (int i = 0; i < lights; ++i) {
        const float u = o.u - o.w + each * ((float)i + .5f), hw = .5f * each - .10f, e = rich ? .085f : 0.0f, in = hw - e;
        if (rich) {                                         // a border of small panes in turn
            const int n = std::max(3, (int)(high / .42f));
            for (int k = 0; k < n; ++k) for (float q : { -1.0f, 1.0f }) panel(tiny.at(p).glow, f, u + q * (hw - .5f * e + .01f) - .5f * e + .01f, u + q * (hw - .5f * e + .01f) + .5f * e - .01f, o.y0 + high * (float)k / (float)n + .02f, o.y0 + high * (float)(k + 1) / (float)n, .012f, k & 1 ? pot[1] : pot[3]);
        }
        const int rows = std::max(2, (int)std::lround(high / (rich ? 1.7f : 2.6f) / each));
        const float step = high / (float)rows;
        for (int k = 0; k < rows; ++k) {
            const float y = o.y0 + step * ((float)k + .5f), hh = .5f * step - .02f;
            const Vec3 field = pot[(k + i) % 2 ? 0 : 2], corner = pot[(k + i) % 2 ? 1 : 4];
            for (float q : { -1.0f, 1.0f }) for (float v : { -1.0f, 1.0f }) tri(g, f.n, f.at(u + q * in, y + v * hh, .012f), f.at(u + q * .1f * in, y + v * hh, .012f), f.at(u + q * in, y + v * .15f * hh, .012f), corner);
            const float mw = .86f * in, mh = .86f * hh;
            patch(g, f, .012f, { { u - mw, y }, { u, y - mh }, { u + mw, y }, { u, y + mh } }, field);
            if (!rich || (k + i + theme) % 2) { patch(h, f, .022f, { { u - .4f * mw, y }, { u, y - .4f * mh }, { u + .4f * mw, y }, { u, y + .4f * mh } }, pot[3]); continue; }
            // Somebody in a robe on a gold ground, a halo, hands or a staff.
            const float r = std::min(.72f * in, .62f * hh);
            ellipse(h, f, u, y, r, r * 1.25f, .022f, pot[3] * .9f, 8);
            const Vec3 robe = pot[(k * 2 + i) % 3], skin(.78f, .52f, .34f);
            patch(h, f, .032f, { { u - .55f * r, y - r }, { u + .55f * r, y - r }, { u + .26f * r, y + .35f * r }, { u - .26f * r, y + .35f * r } }, robe);
            ellipse(h, f, u, y + .58f * r, .30f * r, .30f * r, .032f, Vec3(.85f, .74f, .36f), 8);
            ellipse(h, f, u, y + .56f * r, .17f * r, .20f * r, .042f, skin, 7);
            if ((k + theme) % 2) panel(h, f, u + .42f * r, u + .50f * r, y - .9f * r, y + .8f * r, .032f, Vec3(.80f, .72f, .50f));
            else patch(h, f, .042f, { { u - .2f * r, y - .1f * r }, { u + .2f * r, y - .1f * r }, { u, y + .25f * r } }, skin);
        }
        const Open head{ u, spring + .02f, spring + .02f, hw, 1.0f };
        infill(g, f, head, .012f, pot[(i + 1) % 2 + 1], 3);
        ellipse(h, f, u, spring + .55f * hw, .34f * hw, .34f * hw, .022f, pot[3], 6);
    }
    // The wheel in the head, and small ones beside it.
    const float R = o.w * (lights > 3 ? .44f : .40f), cy = o.spring + o.rise() * (o.point > .5f ? .50f : .46f);
    for (int k = 0; k < 8; ++k) {
        const float a = TWO_PI * (float)k / 8.0f, b = TWO_PI * (float)(k + 1) / 8.0f;
        tri(g, f.n, f.at(o.u + std::sin(a) * .2f * R, cy + std::cos(a) * .2f * R, .012f), f.at(o.u + std::sin(a) * .86f * R, cy + std::cos(a) * .86f * R, .012f), f.at(o.u + std::sin(b) * .86f * R, cy + std::cos(b) * .86f * R, .012f), k & 1 ? pot[1] : pot[0] * 1.2f);
    }
    ellipse(h, f, o.u, cy, .24f * R, .24f * R, .022f, pot[3], 8);
    // Stone bars before the glass, thinner than those outside.
    Mesh& t = midAt(p, NySkin::Stone);
    if (rich) surround(t, f, o, -.12f, 0, 0, .13f, stone, 4);
    for (int i = 1; i < lights; ++i) bar(t, f, o.u - o.w + each * (float)i, o.y0, o.u - o.w + each * (float)i, spring + .5f * each, .07f, 0, .13f, stone);
    for (int i = 0; i < lights; ++i) surround(t, f, Open{ o.u - o.w + each * ((float)i + .5f), o.y0, spring, .5f * each - .08f, 1.0f }, 0, .1f, .12f, .12f, stone, 2, false);
    ring(t, f, o.u, cy, .88f * R, 1.05f * R, .13f, .13f, stone, 10, false);
}

} // namespace nyb
} // namespace pm
