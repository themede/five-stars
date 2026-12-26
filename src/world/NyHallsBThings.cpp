// What stands in the rooms: seats, desks, cases, lights. A thing is drawn once, on a
// Face at its foot that looks the way the thing looks.
#include "NyHallsBKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;

namespace {
const Vec3 kSpines[8] = { { .24f, .05f, .04f }, { .05f, .12f, .08f }, { .06f, .08f, .20f }, { .30f, .20f, .10f }, { .14f, .08f, .05f }, { .34f, .28f, .18f }, { .10f, .10f, .11f }, { .20f, .10f, .16f } };
}

// ================================== seats =====================================
void Inner::chair(const Vec3& p, const Vec3& dir, const Vec3& frame, const Vec3& pad, bool arms) {
    const Face f(p, dir);
    Mesh& w = tinyAt(p, NySkin::Wood);
    bit(w, f, 0, .44f, 0, .22f, .025f, .22f, frame);
    bit(tinyAt(p, NySkin::Plaster), f, 0, .475f, .01f, .19f, .015f, .18f, pad);
    for (float q : { -.19f, .19f }) {
        beam(w, f.at(q, 0, .19f), f.at(q, .42f, .19f), .02f, frame);
        beam(w, f.at(q, 0, -.22f), f.at(q, .92f, -.25f), .02f, frame);
        if (arms) { beam(w, f.at(q * 1.12f, .64f, -.22f), f.at(q * 1.12f, .64f, .18f), .02f, frame); beam(w, f.at(q * 1.12f, .44f, .16f), f.at(q * 1.12f, .64f, .16f), .016f, frame); }
    }
    bit(w, f, 0, .84f, -.245f, .19f, .055f, .014f, frame);
    bit(w, f, 0, .64f, -.235f, .19f, .025f, .012f, frame);
}

void Inner::stool(const Vec3& p, float h, const Vec3& pad) {
    Mesh& m = tinyAt(p, NySkin::Metal);
    lathe(m, p, { { .19f, 0 }, { .19f, .02f }, { .03f, .05f }, { .03f, h - .06f }, { .15f, h - .05f } }, kSteelGrey, 8);
    lathe(tinyAt(p, NySkin::Plaster), p, { { .17f, h - .05f }, { .18f, h - .01f }, { .15f, h + .02f }, { 0, h + .025f } }, pad, 10);
}

void Inner::pew(const Vec3& p, const Vec3& dir, float hw, const Vec3& col) {
    const Face f(p, dir);
    Mesh& w = tinyAt(p, NySkin::Wood);
    Mesh& far_ = fineAt(p, NySkin::Wood);                  // a church full of them is seen from its door
    bit(w, f, 0, .44f, 0, hw, .02f, .20f, col);
    bit(far_, f, 0, .70f, -.22f, hw, .24f, .018f, col * 1.08f);
    bit(w, f, 0, .95f, -.23f, hw, .02f, .045f, col * 1.25f);
    bit(w, f, 0, .13f, -.36f, hw - .05f, .03f, .07f, kLeather);           // the kneeler of the row behind
    for (float q : { -hw, hw }) {
        const Face e = f.by(q, 0);
        bit(far_, e, 0, .48f, -.02f, .028f, .48f, .24f, col * .9f);
        lathe(w, e.at(0, .95f, -.2f), { { .03f, 0 }, { .055f, .07f }, { 0, .17f } }, col * 1.2f, 4);       // a poppy head
    }
}

void Inner::bench(const Vec3& p, const Vec3& dir, float hw, const Vec3& pad, bool solidToo) {
    const Face f(p, dir);
    Mesh& w = tinyAt(p, NySkin::Wood);
    bit(w, f, 0, .40f, 0, hw, .035f, .24f, kWalnut);
    bit(tinyAt(p, NySkin::Plaster), f, 0, .46f, 0, hw - .02f, .03f, .23f, pad);
    for (float q = -hw + .16f; q < hw; q += std::max(.5f, hw - .16f)) for (float d : { -.18f, .18f }) lathe(w, f.at(q, 0, d), { { .03f, 0 }, { .05f, .12f }, { .03f, .2f }, { .05f, .37f } }, kWalnut, 6);
    if (solidToo) solid(f, -hw, hw, 0, .48f, -.24f, .24f, Surface::Wood);
}

void Inner::sofa(const Vec3& p, const Vec3& dir, float hw, const Vec3& pad) {
    const Face f(p, dir);
    Mesh& m = midAt(p, NySkin::Plaster);
    bit(m, f, 0, .20f, 0, hw, .12f, .36f, pad * .8f);
    const int n = std::max(1, (int)std::lround(hw / .32f));
    for (int i = 0; i < n; ++i) {
        const float u = -hw + 2 * hw * ((float)i + .5f) / (float)n, w = hw / (float)n - .015f;
        bit(m, f, u, .38f, .06f, w, .07f, .30f, pad);
        bit(m, f, u, .62f, -.28f, w, .20f, .08f, pad * 1.08f);
    }
    for (float q : { -hw - .08f, hw + .08f }) { bit(m, f, q, .30f, 0, .09f, .22f, .36f, pad * .9f); rod(m, f.at(q, .54f, -.36f), f.at(q, .54f, .37f), .11f, .11f, pad, 8); }
    for (float q : { -hw, hw }) for (float d : { -.28f, .28f }) lathe(tinyAt(p, NySkin::Wood), f.at(q, 0, d), { { .025f, 0 }, { .045f, .09f } }, kWalnut, 6);
    solid(f, -hw - .18f, hw + .18f, 0, .46f, -.38f, .38f, Surface::Wood);
}

// ================================== tables ====================================
void Inner::table(const Vec3& p, const Vec3& dir, float hw, float hd, float h, const Vec3& col, bool solidToo) {
    const Face f(p, dir);
    Mesh& w = tinyAt(p, NySkin::Wood);
    bit(w, f, 0, h - .025f, 0, hw, .025f, hd, col);
    bit(w, f, 0, h - .10f, 0, hw - .08f, .05f, hd - .08f, col * .8f);
    for (float q : { -1.0f, 1.0f }) for (float e : { -1.0f, 1.0f })
        lathe(w, f.at(q * (hw - .12f), 0, e * (hd - .12f)), { { .035f, 0 }, { .055f, .08f }, { .035f, .16f }, { .05f, .55f * h }, { .04f, h - .15f } }, col * .9f, 6);
    if (solidToo) solid(f, -hw, hw, 0, h, -hd, hd, Surface::Wood);
}

void Inner::roundTable(const Vec3& p, float r, const Vec3& top, bool solidToo) {
    Mesh& m = tinyAt(p, NySkin::Metal);
    lathe(m, p, { { .24f, 0 }, { .22f, .04f }, { .045f, .1f }, { .035f, .66f }, { .09f, .72f } }, kIron * 1.6f, 8);
    lathe(tinyAt(p, NySkin::Stone), p, { { r - .02f, .715f }, { r, .725f }, { r, .75f }, { 0, .752f } }, top, 14);
    if (solidToo) out.solid(p + kUpY * .375f, Vec3(.72f * r, .375f, .72f * r), Surface::Wood);
}

void Inner::desk(const Vec3& p, const Vec3& dir, float hw, const Vec3& col, bool solidToo) {
    // The one who works here sits behind it, at minus d.
    const Face f(p, dir);
    Mesh& w = tinyAt(p, NySkin::Wood);
    bit(w, f, 0, .745f, 0, hw, .02f, .38f, col);
    facing(tinyAt(p, NySkin::Plaster), kUpY, f.at(-.55f * hw, .775f, -.3f), f.at(.55f * hw, .775f, -.3f), f.at(.55f * hw, .775f, .2f), f.at(-.55f * hw, .775f, .2f), kLeatherGreen * 1.6f);
    bit(w, f, 0, .50f, .33f, hw - .03f, .23f, .012f, col * .85f);
    for (float q : { -1.0f, 1.0f }) {
        bit(w, f, q * (hw - .21f), .37f, 0, .19f, .36f, .33f, col * .92f);
        const Face back(f.at(q * (hw - .21f), 0, -.33f), -f.n);
        for (int i = 0; i < 3; ++i) { slab(w, back, -.165f, .165f, .08f + .22f * (float)i, .27f + .22f * (float)i, 0, .015f, col * 1.15f); bit(tinyAt(p, NySkin::Bronze), back, 0, .175f + .22f * (float)i, .025f, .04f, .01f, .01f, kBrass); }
    }
    if (solidToo) solid(f, -hw, hw, 0, .77f, -.36f, .36f, Surface::Wood);
}

void Inner::counter(const Face& f, float u0, float u1, float h, float deep, const Vec3& front, const Vec3& top) {
    // Stands on the face from its front line back.
    const Vec3 c = f.at(.5f * (u0 + u1), 0);
    Mesh& w = midAt(c, NySkin::Wood);
    slab(w, f, u0, u1, .10f, h - .05f, -deep, 0, front);
    slab(w, f, u0 + .04f, u1 - .04f, 0, .10f, -deep, -.06f, front * .5f);
    panel(w, Face(f.at(0, 0, -deep), -f.n), -u1, -u0, 0, h - .05f, 0, front * .7f);
    bit(midAt(c, NySkin::Stone), f, .5f * (u0 + u1), h - .02f, -.5f * deep, .5f * (u1 - u0) + .05f, .03f, .5f * deep + .06f, top);
    const int n = std::max(1, (int)std::lround((u1 - u0) / .8f));
    for (int i = 0; i < n; ++i) { const float a = lerpf(u0, u1, (float)i / (float)n) + .07f, b = lerpf(u0, u1, (float)(i + 1) / (float)n) - .07f; slab(tinyAt(c, NySkin::Wood), f, a, b, .2f, h - .16f, 0, .025f, front * 1.2f); }
    solid(f, u0, u1, 0, h, -deep, 0, Surface::Wood);
}

void Inner::till(const Vec3& p, const Vec3& dir) {
    // Faces the clerk; the flag with the price looks at whoever pays.
    const Face f(p, dir);
    Mesh& m = tinyAt(p, NySkin::Metal);
    bit(m, f, 0, .07f, 0, .22f, .07f, .20f, kBrass * .7f);
    const Vec3 a[4] = { f.at(-.2f, .14f, .18f), f.at(.2f, .14f, .18f), f.at(.2f, .40f, -.06f), f.at(-.2f, .40f, -.06f) };
    facing(m, f.n + kUpY, a[0], a[1], a[2], a[3], kBrass);
    bit(m, f, 0, .27f, -.12f, .2f, .13f, .06f, kBrass * .85f);
    for (float q : { -1.0f, 1.0f }) tri(m, f.u * q, f.at(q * .2f, .14f, .18f), f.at(q * .2f, .40f, -.06f), f.at(q * .2f, .14f, -.06f), kBrass * .85f);
    for (int r = 0; r < 3; ++r) for (int i = 0; i < 5; ++i) ball(m, f.at(-.13f + .065f * (float)i, .20f + .065f * (float)r, .15f - .06f * (float)r), Vec3(.016f, .016f, .016f), kPaper, 2, 5);
    bit(m, f, 0, .45f, -.12f, .10f, .05f, .02f, kBrass);
    text(tinyAt(p, NySkin::Plaster), Face(f.at(0, 0, -.12f), -f.n), 0, .425f, .05f, "2.50", kPaper, .02f, .025f);
}

// ================================ cases, paper ================================
void Inner::bookcase(const Face& f, float u0, float u1, float y0, float y1, const Vec3& col, float deep) {
    const Vec3 c = f.at(.5f * (u0 + u1), y0);
    Mesh& w = midAt(c, NySkin::Wood);
    Mesh& b = tinyAt(c, NySkin::Plaster);
    const int bays = std::max(1, (int)std::lround((u1 - u0) / 1.1f)), rows = std::max(2, (int)std::lround((y1 - y0 - .2f) / .36f));
    const float bay = (u1 - u0) / (float)bays, row = (y1 - y0 - .2f) / (float)rows;
    panel(w, f, u0, u1, y0, y1, .02f, col * .45f);
    for (int i = 0; i <= bays; ++i) slab(w, f, u0 + bay * (float)i - .025f, u0 + bay * (float)i + .025f, y0, y1, .02f, deep, col);
    for (int r = 0; r <= rows; ++r) slab(w, f, u0, u1, y0 + .1f + row * (float)r - .015f, y0 + .1f + row * (float)r + .015f, .02f, deep - .02f, col);
    slab(w, f, u0 - .05f, u1 + .05f, y1 - .04f, y1 + .05f, 0, deep + .06f, col * 1.2f);
    for (int i = 0; i < bays; ++i) for (int r = 0; r < rows; ++r) {
        float u = u0 + bay * (float)i + .04f;
        const float end = u0 + bay * (float)(i + 1) - .06f, y = y0 + .115f + row * (float)r;
        while (u < end - .1f) {                            // sets of a kind, a gap here and there
            const float wide = std::min(end - u, .10f + .28f * rnd()), h = row * (.62f + .24f * rnd());
            if (rnd() > .12f) {
                const Vec3 spine = kSpines[(int)(rnd() * 7.99f)];
                const float out_ = deep - .06f - .05f * rnd();       // backs and tops; nobody sees between books
                panel(b, f, u, u + wide - .01f, y, y + h, out_, spine);
                facing(b, kUpY, f.at(u, y + h, .05f), f.at(u + wide - .01f, y + h, .05f), f.at(u + wide - .01f, y + h, out_), f.at(u, y + h, out_), kPaper * .8f);
                if (rnd() < .5f) panel(b, f, u, u + wide - .01f, y + .7f * h, y + .78f * h, deep - .045f, kGilt);
            }
            u += wide;
        }
    }
}

void Inner::books(const Vec3& p, const Vec3& dir, int n) {
    float y = 0;
    for (int i = 0; i < n; ++i) {
        const float h = .016f + .014f * rnd(), t = .5f * (rnd() - .5f);
        const Vec3 d = normalize(dir + rightOfDir(dir) * t);
        bit(tinyAt(p, NySkin::Plaster), Face(p + kUpY * y, d), 0, h, 0, .11f + .03f * rnd(), h, .08f, kSpines[(int)(rnd() * 7.99f)]);
        y += 2 * h;
    }
}
void Inner::papers(const Vec3& p, float turn, int n) {
    for (int i = 0; i < n; ++i) {
        const Vec3 d = turned(turn + .5f * (float)i), r = rightOfDir(d), c = p + d * (.07f * (float)(i % 3)) + r * (.05f * (float)((i * 2) % 3)) + kUpY * (.006f + .007f * (float)i);
        facing(tinyAt(p, NySkin::Plaster), kUpY, c - r * .105f - d * .14f, c + r * .105f - d * .14f, c + r * .105f + d * .14f, c - r * .105f + d * .14f, kPaper * (.86f + .05f * (float)(i % 4)));
    }
}
void Inner::typewriter(const Vec3& p, const Vec3& dir) {
    // dir is where the typist sits.
    const Face f(p, dir);
    Mesh& m = tinyAt(p, NySkin::Metal);
    bit(m, f, 0, .035f, 0, .16f, .035f, .16f, kBlack * 1.6f);
    bit(m, f, 0, .11f, -.05f, .15f, .05f, .08f, kBlack * 1.4f);
    rod(m, f.at(-.2f, .18f, -.06f), f.at(.2f, .18f, -.06f), .025f, .025f, kBlack * 2.0f, 8);
    for (int r = 0; r < 3; ++r) bit(m, f, 0, .075f + .015f * (float)r, .13f - .035f * (float)r, .115f, .005f, .012f, kPaper * .8f);
    const Vec3 a = f.at(-.10f, .19f, -.05f), b = f.at(.10f, .19f, -.05f), up = kUpY * .19f - f.n * .06f;
    facing(tinyAt(p, NySkin::Plaster), f.n, a, b, b + up, a + up, kPaper);
    facing(tinyAt(p, NySkin::Plaster), -f.n, a, b, b + up, a + up, kPaper * .9f);
}
void Inner::telephone(const Vec3& p, const Vec3& dir) {
    const Face f(p, dir);
    Mesh& m = tinyAt(p, NySkin::Metal);
    lathe(m, p, { { .08f, 0 }, { .075f, .03f }, { .02f, .06f }, { .018f, .24f }, { .03f, .26f }, { 0, .28f } }, kBlack * 1.6f, 8);
    rod(m, f.at(0, .27f, .02f), f.at(0, .29f, .09f), .018f, .038f, kBlack * 1.6f, 8);
    rod(m, f.at(.07f, .08f, 0), f.at(.07f, .24f, 0), .02f, .03f, kBlack * 1.6f, 7);
}
void Inner::cabinet(const Face& f, float u, int drawers, const Vec3& col) {
    const Vec3 p = f.at(u, 0);
    Mesh& m = tinyAt(p, NySkin::Metal);
    const float h = .33f * (float)drawers + .06f;
    slab(m, f, u - .23f, u + .23f, 0, h, 0, .56f, col);
    for (int i = 0; i < drawers; ++i) {
        const float y = .05f + .33f * (float)i, pull = rnd() < .08f ? .22f : 0.0f;       // somebody left one open
        slab(m, f, u - .205f, u + .205f, y, y + .30f, .56f, .575f + pull, col * 1.18f);
        bit(m, f, u, y + .20f, .59f + pull, .05f, .012f, .014f, kBrass);
        panel(tinyAt(p, NySkin::Plaster), f, u - .05f, u + .05f, y + .235f, y + .275f, .586f + pull, kPaper);
    }
}

// ================================ for showing =================================
void Inner::vitrine(const Vec3& p, const Vec3& dir, float hw, float hd, float base, float h, const Vec3& wood) {
    // The panes are left to the imagination; their brass edges are there.
    const Face f(p, dir);
    Mesh& w = midAt(p, NySkin::Wood);
    Mesh& m = tinyAt(p, NySkin::Metal);
    bit(w, f, 0, .5f * base, 0, hw, .5f * base, hd, wood);
    bit(w, f, 0, .05f, 0, hw + .03f, .05f, hd + .03f, wood * .6f);
    bit(tinyAt(p, NySkin::Plaster), f, 0, base + .006f, 0, hw - .03f, .012f, hd - .03f, Vec3(.30f, .27f, .22f));
    const float top = base + h;
    for (float q : { -1.0f, 1.0f }) {
        for (float e : { -1.0f, 1.0f }) beam(m, f.at(q * (hw - .012f), base, e * (hd - .012f)), f.at(q * (hw - .012f), top, e * (hd - .012f)), .012f, kBrass);
        beam(m, f.at(-hw, top, q * (hd - .012f)), f.at(hw, top, q * (hd - .012f)), .014f, kBrass);
        beam(m, f.at(q * (hw - .012f), top, -hd), f.at(q * (hw - .012f), top, hd), .014f, kBrass);
    }
    solid(f, -hw, hw, 0, top, -hd, hd, Surface::Glass);
}
void Inner::plinth(const Vec3& p, float half2, float h, const Vec3& col) {
    Mesh& m = midAt(p, NySkin::Stone);
    const std::vector<Vec3> r = rect(p - Vec3(half2, 0, half2), p + Vec3(half2, 0, half2));
    sweep(m, r, true, p.y, { { .05f, 0 }, { .05f, .12f * h }, { 0, .16f * h }, { 0, .88f * h }, { .05f, .92f * h }, { .05f, h } }, col);
    lid(m, offset(r, true, .05f), p.y + h, col);
}
void Inner::bust(const Vec3& p, const Vec3& dir, float h, const Vec3& col, int who) {
    const Face f(p, dir);
    Mesh& m = midAt(p, NySkin::Stone);
    lathe(m, p, { { .16f * h, 0 }, { .15f * h, .06f * h }, { .07f * h, .1f * h }, { .08f * h, .2f * h } }, col, 10);
    // Shoulders cut off as sculptors cut them, a neck, a head with hair or without.
    lathe(m, p, { { .07f * h, .2f * h }, { .24f * h, .36f * h }, { .28f * h, .46f * h }, { .12f * h, .56f * h }, { .085f * h, .68f * h } }, col, 12);
    ball(m, f.at(0, .82f * h, .02f * h), Vec3(.115f, .16f, .115f) * h, col, 7, 10);
    ball(m, f.at(0, .80f * h, .135f * h), Vec3(.022f, .045f, .022f) * h, col, 3, 5);                 // nose
    for (float q : { -1.0f, 1.0f }) ball(m, f.at(q * .115f * h, .81f * h, 0), Vec3(.02f, .04f, .025f) * h, col, 3, 5);
    if (who % 3 == 0) ball(m, f.at(0, .88f * h, -.03f * h), Vec3(.13f, .13f, .13f) * h, col * .92f, 6, 9);
    if (who % 3 == 1) { ball(m, f.at(0, .71f * h, .09f * h), Vec3(.08f, .09f, .05f) * h, col * .92f, 5, 7); ball(m, f.at(0, .89f * h, -.02f * h), Vec3(.12f, .10f, .12f) * h, col * .92f, 5, 8); }
    if (who % 3 == 2) for (int i = 0; i < 9; ++i) { const float a = TWO_PI * (float)i / 9.0f; ball(m, f.at(std::sin(a) * .10f * h, .90f * h, std::cos(a) * .10f * h), Vec3(.045f, .045f, .045f) * h, col * .92f, 3, 5); }
}
void Inner::ropes(const std::vector<Vec3>& posts, const Vec3& rope, bool solidToo) {
    for (size_t i = 0; i < posts.size(); ++i) {
        lathe(tinyAt(posts[i], NySkin::Bronze), posts[i], { { .15f, 0 }, { .14f, .03f }, { .025f, .06f }, { .022f, .86f }, { .045f, .9f }, { .03f, .95f }, { 0, .97f } }, kBrass, 8);
        if (i + 1 == posts.size()) break;
        std::vector<Vec3> sag;
        for (int k = 0; k <= 6; ++k) { const float t = (float)k / 6.0f; sag.push_back(lerp(posts[i], posts[i + 1], t) + kUpY * (.86f - .9f * t * (1 - t))); }
        bent(tinyAt(posts[i], NySkin::Plaster), sag, .022f, rope, 5);
        if (!solidToo) continue;
        const Vec3 lo = minV(posts[i], posts[i + 1]), hi = maxV(posts[i], posts[i + 1]);
        out.solid((lo + hi) * .5f + kUpY * .45f, Vec3(std::max(.5f * (hi.x - lo.x), .05f), .45f, std::max(.5f * (hi.z - lo.z), .05f)), Surface::Metal);
    }
}
void Inner::palm(const Vec3& p, float h, const Vec3& pot) {
    lathe(tinyAt(p, NySkin::Stone), p, { { .22f, 0 }, { .24f, .05f }, { .20f, .1f }, { .34f, .5f }, { .36f, .56f }, { .30f, .56f }, { 0, .5f } }, pot, 12);
    Mesh& g = midAt(p, NySkin::Grass);
    const Vec3 crown = p + kUpY * (.62f * h);
    rod(midAt(p, NySkin::Wood), p + kUpY * .5f, crown, .06f, .045f, Vec3(.24f, .17f, .10f), 7);
    for (int i = 0; i < 13; ++i) {                        // fronds: a rib that bends over, a blade either side
        const float a = TWO_PI * ((float)i * .382f) + .3f * rnd(), reach = h * (.26f + .14f * rnd()), lift2 = h * (.38f - .016f * (float)i);
        const Vec3 d = turned(a), r = rightOfDir(d);
        Vec3 last = crown;
        for (int k = 1; k <= 4; ++k) {
            const float t = (float)k / 4.0f, w0 = .10f * h * .3f * (1.0f - std::fabs(t - .75f)), w1 = k == 4 ? .004f : .10f * h * .3f * (1.0f - std::fabs(t - .5f));
            const Vec3 to = crown + d * (reach * t) + kUpY * (lift2 * (t * 1.9f - t * t * 1.75f));
            const Vec3 col = Vec3(.22f, .46f, .14f) * (.8f + .3f * t), low(0, -.35f, 0);
            for (float s : { -1.0f, 1.0f }) {
                const Vec3 e0 = last + (r * s + low) * w0, e1 = to + (r * s + low) * w1;
                facing(g, kUpY + r * (s * .5f), last, to, e1, e0, col);
                facing(g, -kUpY - r * (s * .5f), last, to, e1, e0, col * .7f);
            }
            last = to;
        }
    }
    out.solid(p + kUpY * .8f, Vec3(.28f, .8f, .28f), Surface::Foliage);
}
void Inner::radiator(const Face& f, float u, float y, float hw) {
    Mesh& m = tinyAt(f.at(u, y), NySkin::Metal);
    const int n = (int)(hw / .055f);
    for (int i = 0; i < n; ++i) bit(m, f, u - hw + 2 * hw * ((float)i + .5f) / (float)n, y + .42f, .12f, .036f, .32f, .075f, kCreamPaint * .8f);
    for (float h : { .15f, .69f }) rod(m, f.at(u - hw, y + h, .12f), f.at(u + hw, y + h, .12f), .03f, .03f, kCreamPaint * .7f, 6);
    for (float q : { -.9f, .9f }) beam(m, f.at(u + q * hw, y, .12f), f.at(u + q * hw, y + .12f, .12f), .025f, kCreamPaint * .7f);
}
void Inner::wallClock(const Face& f, float u, float y, float r, float hour, const Vec3& rim) {
    const Vec3 p = f.at(u, y);
    Mesh& m = tinyAt(p, NySkin::Metal);
    disc(tinyAt(p, NySkin::Plaster), f, u, y, r, .05f, kPaper, 18);
    ring(m, f, u, y, r, r * 1.14f, 0, .09f, rim, 18);
    for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12.0f; bar(m, f, u + std::sin(a) * r * .8f, y + std::cos(a) * r * .8f, u + std::sin(a) * r * .92f, y + std::cos(a) * r * .92f, r * .03f, .05f, .06f, kBlack); }
    auto hand = [&](float t, float len, float thick) { const float a = TWO_PI * t; bar(m, f, u, y, u + std::sin(a) * len * r, y + std::cos(a) * len * r, thick * r, .05f, .072f, kBlack); };
    hand(hour / 12.0f, .5f, .04f); hand(hour - std::floor(hour), .78f, .025f);
}
void Inner::sign(const Face& f, float u, float y, float h, const char* words, const Vec3& board, const Vec3& letters, float d) {
    const float w = .5f * textWidth(words, h) + .6f * h;
    Mesh& b = tinyAt(f.at(u, y), NySkin::Wood);
    slab(b, f, u - w, u + w, y - .5f * h, y + 1.5f * h, 0, d, board);
    text(tinyAt(f.at(u, y), NySkin::Plaster), f, u, y, h, words, letters, d, d + .012f);
}

// ================================== lights ====================================
void Inner::pendant(const Vec3& c, float drop, float r, const Vec3& metal, const Vec3& glass) {
    const Vec3 p = c - kUpY * drop;
    Mesh& m = tinyAt(p, NySkin::Metal);
    rod(m, p + kUpY * (1.1f * r), c, .018f, .018f, metal, 5);
    lathe(m, c - kUpY * .08f, { { .04f, 0 }, { .13f, .05f }, { .13f, .08f } }, metal, 8);
    lathe(m, p, { { .55f * r, .85f * r }, { .60f * r, 1.0f * r }, { .2f * r, 1.2f * r }, { .1f * r, 1.6f * r } }, metal, 10);
    lathe(mid.at(p).glow, p, { { 0, -r }, { .5f * r, -.87f * r }, { .87f * r, -.5f * r }, { r, 0 }, { .87f * r, .5f * r }, { .55f * r, .85f * r } }, glass, 12);
}
void Inner::chandelier(const Vec3& c, float drop, float r, int arms, const Vec3& metal, bool candles) {
    const Vec3 p = c - kUpY * drop;
    Mesh& m = r > 1.0f ? fineAt(p, NySkin::Metal) : midAt(p, NySkin::Metal);
    rod(m, p + kUpY * .5f, c, .025f, .025f, metal, 4);
    lathe(m, p - kUpY * .35f, { { 0, 0 }, { .10f, .08f }, { .05f, .2f }, { .16f, .38f }, { .06f, .55f }, { .05f, .85f } }, metal, 6);
    for (int i = 0; i < arms; ++i) {                      // a hoop hung on chains, or arms with globes
        const Vec3 d = turned(TWO_PI * (float)i / (float)arms), e = turned(TWO_PI * (float)(i + 1) / (float)arms), tip = p + d * r;
        if (candles) {
            beam(m, tip, p + e * r, .045f, metal);
            if (i % 2 == 0) rod(m, tip, p + kUpY * .5f, .012f, .012f, metal, 4);
            lathe(tinyAt(p, NySkin::Metal), tip, { { .03f, .03f }, { .07f, .07f }, { .06f, .08f } }, metal, 5);
            rod(midAt(p, NySkin::Plaster), tip + kUpY * .06f, tip + kUpY * .24f, .022f, .022f, kPaper, 4);
            lathe(mid.at(p).glow, tip + kUpY * .24f, { { .028f, 0 }, { 0, .15f } }, kFlame, 4);
        } else {
            bent(m, { p - kUpY * .02f, p + d * (.5f * r) - kUpY * .16f, tip - kUpY * .06f, tip + kUpY * .05f }, .02f, metal);
            ball(mid.at(p).glow, tip + kUpY * .17f, Vec3(.13f, .13f, .13f), kMilkGlass, 5, 8);
        }
    }
}
void Inner::sconce(const Face& f, float u, float y, const Vec3& metal, bool two) {
    const Vec3 p = f.at(u, y);
    Mesh& m = tinyAt(p, NySkin::Metal);
    ellipse(m, f, u, y, .07f, .16f, .02f, metal, 8);
    for (float q : { -1.0f, 1.0f }) {
        if (!two && q > 0) break;
        const float x = two ? q * .17f : 0.0f;
        bent(m, { f.at(u, y - .05f, .02f), f.at(u + .7f * x, y - .1f, .12f), f.at(u + x, y, .19f) }, .014f, metal);
        lathe(mid.at(p).glow, f.at(u + x, y + .01f, .19f), { { .04f, 0 }, { .085f, .10f }, { .07f, .19f }, { 0, .2f } }, kMilkGlass, 7);
    }
}
void Inner::deskLamp(const Vec3& p, const Vec3& dir, const Vec3& shade) {
    const Face f(p, dir);
    Mesh& m = tinyAt(p, NySkin::Metal);
    lathe(m, p, { { .09f, 0 }, { .08f, .02f }, { .015f, .04f }, { .012f, .30f } }, kBrass, 8);
    // A half round of green glass along the desk, and what it throws down.
    for (int i = 0; i < 5; ++i) {
        const float a = PI * ((float)i / 5.0f - .5f), b = PI * ((float)(i + 1) / 5.0f - .5f);
        const Vec3 A = f.at(-.14f, .30f + .07f * std::cos(a), .09f * std::sin(a)), B = f.at(-.14f, .30f + .07f * std::cos(b), .09f * std::sin(b)), r = f.u * .28f;
        facing(m, kUpY + f.n * std::sin(.5f * (a + b)), A, A + r, B + r, B, shade);
    }
    facing(tiny.at(p).glow, -kUpY, f.at(-.13f, .302f, -.08f), f.at(.13f, .302f, -.08f), f.at(.13f, .302f, .08f), f.at(-.13f, .302f, .08f), kMilkGlass);
}
void Inner::candle(const Vec3& p, float h, float r) {
    rod(tinyAt(p, NySkin::Plaster), p, p + kUpY * h, r, r * .9f, kPaper, 5);
    lathe(mid.at(p).glow, p + kUpY * h, { { .9f * r, 0 }, { 0, 6.0f * r } }, kFlame, 4);
}
void Inner::votives(const Vec3& p, const Vec3& dir, int rows, int across) {
    const Face f(p, dir);
    Mesh& m = tinyAt(p, NySkin::Metal);
    const float hw = .06f * (float)across;
    for (float q : { -hw, hw }) { beam(m, f.at(q, 0, .16f), f.at(q, .72f, .16f), .018f, kIron); beam(m, f.at(q, 0, -.3f), f.at(q, .72f + .13f * (float)rows, -.3f), .018f, kIron); }
    for (int r = 0; r < rows; ++r) {
        const float y = .72f + .12f * (float)r, d = .12f - .16f * (float)r;
        bit(m, f, 0, y, d, hw + .03f, .012f, .07f, kIron * 1.3f);
        for (int i = 0; i < across; ++i) {
            const Vec3 c = f.at(-hw + 2 * hw * ((float)i + .5f) / (float)across, y + .012f, d);
            const bool lit = rnd() < .7f;
            lathe(lit ? tiny.at(p).glow : tinyAt(p, NySkin::Plaster), c, { { .026f, 0 }, { .032f, .06f }, { 0, .055f } }, lit ? Vec3(.85f, .16f, .05f) : Vec3(.30f, .04f, .03f), 5);
            if (lit) lathe(tiny.at(p).glow, c + kUpY * .055f, { { .014f, 0 }, { 0, .06f } }, kFlame, 3);
        }
    }
    solid(f, -hw, hw, 0, .9f, -.3f, .2f, Surface::Metal);
}

} // namespace nyb
} // namespace pm
