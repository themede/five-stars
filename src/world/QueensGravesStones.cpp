// QueensGravesStones.cpp - some thousands of stones, and the houses of the rich among them.
//
// A stone is a slab that is always drawn - from the train the hill bristles - and, for
// whoever walks by, its head, its foot and its words, in patches of their own that join
// on to the slab and never lie in it.
#include "QueensParkHill.h"

namespace pm { namespace queenspart { namespace qpark {
namespace {
struct Stone {
    Vec3 foot, r, u, o;                       // the frame it leans in
    float w, h, t;                            // half its width; its height; half its thickness
    Vec3 p(float x, float y, float z) const { return foot + r * x + u * y + o * z; }
    // Five sides: it stands on the sixth.
    void slab(Mesh& m, float x, float y0, float y1, float hx, float hz, const Vec3& col, float z = 0, float taper = 1) const {
        for (float s : { -1.0f, 1.0f }) {
            facing(m, o * s, p(x - hx, y0, z + s * hz), p(x + hx, y0, z + s * hz), p(x + hx * taper, y1, z + s * hz * taper),
                p(x - hx * taper, y1, z + s * hz * taper), col);
            facing(m, r * s, p(x + s * hx, y0, z - hz), p(x + s * hx, y0, z + hz), p(x + s * hx * taper, y1, z + hz * taper),
                p(x + s * hx * taper, y1, z - hz * taper), col * .88f);
        }
        facing(m, u, p(x - hx * taper, y1, z - hz * taper), p(x + hx * taper, y1, z - hz * taper), p(x + hx * taper, y1, z + hz * taper),
            p(x - hx * taper, y1, z + hz * taper), col * 1.08f);
    }
    // The end of a slab cut to a curve: y(-1..1) over the slab's top.
    template <class F> void head(Mesh& m, int n, const Vec3& col, F y) const {
        for (int i = 0; i < n; ++i) {                                           // a fan from the middle of the slab's top
            const float a = -1 + 2 * (float)i / (float)n, b = -1 + 2 * (float)(i + 1) / (float)n, ya = h + y(a) + .002f, yb = h + y(b) + .002f;
            for (float s : { -1.0f, 1.0f }) tri(m, o * s, p(0, h - .012f, s * (t + .004f)), p(a * w, ya, s * (t + .004f)),
                p(b * w, yb, s * (t + .004f)), col);
            facing(m, u * w + r * (ya - yb), p(a * w, ya, -t - .004f), p(b * w, yb, -t - .004f), p(b * w, yb, t + .004f), p(a * w, ya, t + .004f),
                col * 1.08f);
        }
    }
};
const Vec3 kStoneTint[7] = { { .46f, .45f, .43f }, { .55f, .53f, .49f }, { .36f, .35f, .35f }, { .62f, .61f, .57f }, { .13f, .13f, .14f },
    { .38f, .27f, .22f }, { .48f, .44f, .36f } };

void flowers(Grounds& g, const Vec3& at, uint32_t s) {
    static const Vec3 dye[5] = { { .60f, .07f, .06f }, { .66f, .48f, .08f }, { .68f, .66f, .60f }, { .60f, .26f, .40f }, { .40f, .18f, .50f } };
    s |= 1u;
    const Vec3 a = dye[dice(s, 5)], b = dye[dice(s, 5)];
    for (int i = 0; i < 4; ++i) ball(g.stones.at(at).of(S::Plaster), at + Vec3(pick(s, -.14f, .14f), .16f + pick(s, 0, .05f), pick(s, -.14f, .14f)),
        Vec3(.06f, .05f, .06f), i & 1 ? a : b, 2, 5);
    tuft(g.stones.at(at).of(S::Grass), at, .2f, .1f, kLeaf, s, 2);
}

// One of a dozen kinds. `out` is the way it is read from.
void headstone(Grounds& g, const Hill& hill, const Vec3& at, const Vec3& out, uint32_t s) {
    const int kind = dice(s, 26);
    const Vec3 col = kStoneTint[dice(s, 7)] * pick(s, .85f, 1.1f);
    Stone q;
    const Vec3 lean = normalize(kUp + out * pick(s, -.05f, .05f) + cross(kUp, out) * pick(s, -.035f, .035f));
    q.foot = hill.on(at.x, at.z, -.16f);
    q.u = lean; q.o = normalize(out - lean * dot(out, lean)); q.r = cross(q.u, q.o);
    q.w = pick(s, .27f, .44f); q.h = pick(s, .70f, 1.15f) + .16f; q.t = pick(s, .06f, .10f);
    Mesh& far_ = g.far_(at, S::Stone);
    Mesh& m = g.stones.at(at).of(S::Stone);
    const float base = .16f;
    bool plate = true;
    // round
    if (kind < 7) { q.slab(far_, 0, 0, q.h, q.w, q.t, col); q.head(m, 6, col,
        [&](float x) { return q.w * .8f * std::sqrt(std::max(0.0f, 1 - x * x)); }); }
    // a gable
    else if (kind < 9) { q.slab(far_, 0, 0, q.h, q.w, q.t, col); q.head(m, 2, col, [&](float x) { return q.w * .8f * (1 - std::fabs(x)); }); }
    // shoulders
    else if (kind < 12) { q.slab(far_, 0, 0, q.h, q.w, q.t, col);
        q.head(m, 7, col, [&](float x) { return std::fabs(x) > .55f ? .02f : .06f + q.w * .5f * std::sqrt(std::max(0.0f, 1 - sq(x / .56f))); }); }
    // family, capped
    else if (kind < 15) { q.w *= 1.25f; q.h *= .85f; q.slab(far_, 0, 0, q.h, q.w, q.t * 1.3f, col); q.slab(m, 0, q.h, q.h + .09f, q.w + .05f,
        q.t * 1.3f + .05f, col * 1.12f); q.slab(m, 0, 0, base + .16f, q.w + .10f, q.t * 1.3f + .10f, col * .85f); }
    else if (kind < 18) {                                                       // a cross on two steps
        q.h = .52f; q.slab(far_, 0, 0, q.h, q.w * .9f, q.w * .55f, col);
        const float H = pick(s, .9f, 1.4f);
        q.slab(far_, 0, q.h, q.h + H, .075f, .065f, col * 1.05f);
        q.slab(m, -.22f, q.h + H * .62f, q.h + H * .62f + .14f, .145f, .064f, col * 1.05f); q.slab(m, .22f, q.h + H * .62f, q.h + H * .62f + .14f,
            .145f, .064f, col * 1.05f);
        // ringed
        if (kind == 17) for (int i = 0; i < 10; ++i) { auto c = [&](int k) { const float a = TWO_PI * (float)k / 10;
            return q.p(.25f * std::cos(a), q.h + H * .62f + .07f + .25f * std::sin(a), 0); }; beam(m, c(i), c(i + 1), .035f, col); }
    }
    // slanted
    else if (kind < 20) { q.h = .38f; q.slab(far_, 0, 0, q.h, q.w * 1.2f, .20f, col); q.slab(m, 0, q.h, q.h + .16f, q.w * 1.2f, .10f, col * 1.05f,
        -.10f); facing(m, q.o + q.u, q.p(-q.w * 1.19f, q.h + .005f, .195f), q.p(q.w * 1.19f, q.h + .005f, .195f), q.p(q.w * 1.19f, q.h + .15f,
        .003f), q.p(-q.w * 1.19f, q.h + .15f, .003f), col * 1.15f); plate = false; }
    // a needle
    else if (kind < 22) { q.h = .55f; q.slab(far_, 0, 0, q.h, .34f, .34f, col); const float H = pick(s, 1.1f, 1.9f);
        q.slab(far_, 0, q.h, q.h + H, .19f, .19f, col * 1.05f, 0, .62f); q.slab(m, 0, q.h + H, q.h + H + .22f, .118f, .118f, col * 1.1f, 0, .02f);
        plate = false; }
    // a column, broken off
    else if (kind == 22) { q.h = .48f; q.slab(far_, 0, 0, q.h, .30f, .30f, col); const float H = pick(s, .6f, 1.2f);
        lathe(m, q.p(0, q.h, 0), { { .22f, 0 }, { .16f, .10f }, { .14f, H }, { .06f, H + .13f }, { 0, H + .03f } }, col * 1.1f, 8); plate = false; }
    // an urn
    else if (kind == 23) { q.h = .62f; q.slab(far_, 0, 0, q.h, .28f, .28f, col);
        lathe(m, q.p(0, q.h, 0), { { .14f, 0 }, { .07f, .08f }, { .20f, .36f }, { .17f, .46f }, { .21f, .50f }, { .05f, .62f }, { 0, .68f } },
        col * 1.1f, 9); plate = false; }
    // two, side by side
    else if (kind == 24) { q.slab(far_, -.24f, 0, q.h, .21f, q.t, col); q.slab(far_, .24f, 0, q.h, .21f, q.t, col);
        for (float x : { -.24f, .24f }) { Stone half = q; half.foot = q.p(x, 0, 0); half.w = .21f;
        half.head(m, 4, col, [&](float v) { return .17f * std::sqrt(std::max(0.0f, 1 - v * v)); }); } q.slab(m, 0, 0, base + .12f, .56f, .17f,
        col * .85f); plate = false; }
    // a ledger
    else { q.h = .30f; q.slab(far_, 0, 0, q.h, .42f, .95f, col, .7f); q.slab(m, 0, q.h, q.h + .05f, .36f, .88f, col * 1.12f, .7f); plate = false; }
    if (plate) {
        // What it says, from a pace away: a sunk panel, a name, a line, two dates.
        const bool dark = col.x < .2f;
        const float y = q.h - .10f, z = kind >= 15 && kind < 18 ? q.w * .55f : kind >= 12 && kind < 15 ? q.t * 1.3f : q.t,
            high = kind >= 15 && kind < 18 ? .22f : .38f, hw = q.w * (kind >= 15 && kind < 18 ? .72f : .78f);
        const Vec3 ink = dark ? kGilt : col * .5f;
        facing(m, q.o, q.p(-hw, y - high, z + .006f), q.p(hw, y - high, z + .006f), q.p(hw, y, z + .006f), q.p(-hw, y, z + .006f),
            dark ? col * 1.4f : col * .86f);
        for (int i = 0; i < 3; ++i) { const float l = hw * (i ? pick(s, .35f, .75f) : .82f), v = y - .07f - .11f * (float)i, k = i ? .014f : .026f;
            if (v - k < y - high) break; facing(m, q.o, q.p(-l, v - k, z + .012f), q.p(l, v - k, z + .012f), q.p(l, v + k, z + .012f),
            q.p(-l, v + k, z + .012f), ink); }
    }
    if (rnd(s) < .07f) { const Vec3 f = at + out * .42f; flowers(g, hill.on(f.x, f.z), s); }
    if (rnd(s) < .03f) { const Vec3 f = at + out * .55f + cross(kUp, out) * .3f, e = hill.on(f.x, f.z); beam(g.fine(e, S::Wood), e, e + kUp * .8f,
        .012f, kOak); const Vec3 r = cross(kUp, out) * .3f; cloth(g.fine(e, S::Plaster), e + kUp * .55f, e + kUp * .8f, e + kUp * .79f + r,
        e + kUp * .54f + r, s & 4 ? kRed : kBlue); }
}

const char* const kNames[14] = { "AMBERLEY", "DUNMORE", "KOSTRA", "VANTERPOOL", "OKONJO", "LEVANDER", "PETROSINI", "HALLORAN", "WEISSKOPF", "MARCHETTE", "ABELARD", "TREMAIN", "CASTELLAN", "SUNDQUIST" };

void mausoleum(Grounds& g, const Hill& hill, const Vec3& at, const Vec3& out, int i) {
    const Side f(hill.on(at.x, at.z), out);
    uint32_t s = seedAt(at.x, at.z, 3);
    const float w = pick(s, 1.6f, 2.2f), d = pick(s, 1.9f, 2.6f), h = pick(s, 2.9f, 3.5f);
    const Vec3 col = kStoneTint[(i * 3) % 4] * pick(s, .95f, 1.12f);
    float low = f.at.y, high = f.at.y;
    for (float a : { -w - .5f, w + .5f }) for (float b : { -d - .5f, d + 1.2f }) { const Vec3 p = f.p(a, 0, b);
        low = std::min(low, hill.at(p.x, p.z)); high = std::max(high, hill.at(p.x, p.z)); }
    const float y = high - f.at.y + .12f, under = low - f.at.y - .2f;           // the floor clears the highest corner
    NyPart& part = g.big.at(at);
    Mesh& m = part.of(S::Stone);
    f.box(m, 0, .5f * (y + under), .3f, w + .45f, .5f * (y - under), d + .75f, col * .8f);
    solidAt(g.d, f, 0, .5f * (y + under), .3f, w + .45f, .5f * (y - under), d + .75f, Surface::Stone);
    f.box(m, 0, y + .5f * h, -.15f, w, .5f * h, d - .15f, col);
    solidAt(g.d, f, 0, y + .5f * h + .3f, 0, w, .5f * h + .3f, d, Surface::Stone);
    const Vec3 top = f.p(0, y + h, .1f);
    f.box(m, 0, y + h + .16f, .15f, w + .2f, .16f, d + .3f, col * 1.1f);
    const int style = i % 3;
    if (style == 2) {                                                           // a dome on a drum
        lathe(m, top + kUp * .3f, { { w * .78f, 0 }, { w * .78f, .35f }, { w * .70f, .75f }, { w * .48f, 1.15f }, { w * .16f, 1.4f }, { .08f, 1.7f },
            { 0, 2.0f } }, i & 1 ? Vec3(.22f, .38f, .33f) : col * 1.05f, 16);
    } else {
        for (float e : { -1.0f, 1.0f }) {
            tri(m, out * e, f.p(-w - .2f, y + h + .32f, .15f + e * (d + .3f)), f.p(w + .2f, y + h + .32f, .15f + e * (d + .3f)),
                f.p(0, y + h + 1.15f, .15f + e * (d + .3f)), col);
            facing(m, kUp + f.right * e, f.p(e * (w + .2f), y + h + .32f, -d - .15f), f.p(e * (w + .2f), y + h + .32f, d + .45f),
                f.p(0, y + h + 1.15f, d + .45f), f.p(0, y + h + 1.15f, -d - .15f), col * .85f);
        }
        if (!style) { const Vec3 c = f.p(0, y + h + 1.1f, d + .3f); beam(m, c, c + kUp * .9f, .06f, col); beam(m, c + kUp * .62f - f.right * .25f,
            c + kUp * .62f + f.right * .25f, .06f, col); }
    }
    for (float x : style == 1 ? std::initializer_list<float>{ -w + .2f, -w * .42f, w * .42f, w - .2f } : std::initializer_list<float>{ -w + .22f,
        w - .22f })
        lathe(m, f.p(x, y, d + .12f), { { .19f, 0 }, { .19f, .10f }, { .14f, .18f }, { .12f, h - .2f }, { .19f, h - .06f }, { .19f, h } },
            col * 1.1f, 9);
    Mesh& b = g.of(at, S::Metal);
    f.box(b, 0, y + 1.05f, d - .27f, .52f, 1.05f, .03f, Vec3(.12f, .20f, .16f));   // bronze doors, pierced
    for (float x : { -.26f, .26f }) for (int k = 0; k < 4; ++k) f.box(b, x, y + .35f + .5f * (float)k, d - .23f, .17f, .17f, .015f,
        Vec3(.17f, .28f, .23f));
    f.box(b, 0, y + 1.05f, d - .22f, .02f, 1.05f, .02f, kIron);
    text(g.fine(at, S::Ironwork), f.p(0, y + h + .06f, d + .455f), out, .2f, kNames[i % 14], kIron);
    for (float x : { -w - .1f, w + .1f }) { lathe(g.fine(at, S::Stone), f.p(x, y, d + .75f), { { .14f, 0 }, { .08f, .1f }, { .22f, .4f },
        { .24f, .46f }, { 0, .42f } }, col * .9f, 9); ball(g.fine(at, S::Grass), f.p(x, y + .52f, d + .75f), Vec3(.22f, .16f, .22f), kLeaf * .8f, 3,
        7); }
    // Two steps up on the lowest side, if it is high over the grass.
    const float front = hill.at(f.p(0, 0, d + 1.4f).x, f.p(0, 0, d + 1.4f).z) - f.at.y;
    for (int k = 1; y - .17f * (float)k > front + .02f && k < 8; ++k) { f.box(m, 0, .5f * (y - .17f * (float)k + front - .1f),
        d + 1.05f + .15f * (float)k, 1.0f, .5f * (y - .17f * (float)k - front + .1f), .15f * (float)k, col * .9f);
        solidAt(g.d, f, 0, .5f * (y - .17f * (float)k + front - .1f), d + 1.05f + .15f * (float)k, 1.0f, .5f * (y - .17f * (float)k - front + .1f),
        .15f * (float)k, Surface::Stone); }
}

void angel(Grounds& g, const Hill& hill, const Vec3& at, const Vec3& out, int i) {
    const Side f(hill.on(at.x, at.z), out);
    uint32_t s = seedAt(at.x, at.z, 5);
    const Vec3 col = i % 3 == 2 ? Vec3(.20f, .33f, .28f) : kStoneTint[i % 2 ? 3 : 1];
    const float H = pick(s, 1.3f, 2.3f), k = pick(s, 1.0f, 1.35f);
    Mesh& m = g.far_(at, S::Stone);
    f.box(m, 0, .05f, 0, .85f, .35f, .85f, kGranite * .8f);
    f.box(m, 0, .4f + .5f * H, 0, .55f, .5f * H, .55f, kGranite);
    f.box(m, 0, .45f + H, 0, .66f, .07f, .66f, kGranite * 1.15f);
    solidAt(g.d, f, 0, .5f * H + .2f, 0, .7f, .5f * H + .3f, .7f, Surface::Stone);
    const float yaw = std::atan2(out.x, out.z);
    const Vec3 top = f.p(0, .52f + H, 0);
    NyPart who = figure(i % 2 ? Pose::Hold : Pose::Reach, col, col, col, col * .92f);
    // robed to the ground
    lathe(who.of(S::Plaster), Vec3(), { { .34f, 0 }, { .27f, .25f }, { .20f, .7f }, { .17f, 1.05f } }, col * .96f, 10);
    append(g.of(at, S::Metal), who.of(S::Plaster), nykit::pose(top, yaw, 0, 0, k));
    for (float e : { -1.0f, 1.0f }) {                                           // wings, half folded: feathers in three rows
        for (int r = 0; r < 3; ++r) for (int q = 0; q < 3; ++q) {
            const Vec3 a = f.p(e * (.10f + .07f * (float)q), .52f + H + k * (1.42f - .05f * (float)q - .12f * (float)r), -.16f - .04f * (float)q),
                b = f.p(e * (.22f + .12f * (float)q), .52f + H + k * (.95f - .20f * (float)r + (q == 2 ? .50f : .25f * (float)q)),
                -.34f - .05f * (float)q);
            beam(g.of(at, S::Metal), a, b, .055f - .008f * (float)r, col * (r & 1 ? 1.0f : 1.12f));
        }
    }
    text(g.fine(at, S::Stone), f.p(0, .55f + .42f * H, .556f), out, .15f, kNames[(i * 5 + 2) % 14], kIron);
    flowers(g, f.p(.2f, .42f, .75f) - kUp * .02f, s);
}

void obelisk(Grounds& g, const Hill& hill, const Vec3& at, float high, const Vec3& col, const char* name) {
    const Vec3 c = hill.on(at.x, at.z, -.3f);
    Mesh& m = g.far_(at, S::Stone);
    const float w = high * .085f;
    box(m, c + kUp * .35f, Vec3(w * 2.6f, .35f, w * 2.6f), kGranite * .8f);
    box(m, c + kUp * 1.1f, Vec3(w * 1.9f, .4f, w * 1.9f), col);
    box(m, c + kUp * 1.56f, Vec3(w * 2.05f, .06f, w * 2.05f), col * 1.1f);
    for (int i = 0; i < 4; ++i) {
        const Vec3 u = heading(HALF_PI * (float)i), r = cross(kUp, u), a = c + kUp * 1.62f, b = c + kUp * high, k = c + kUp * (high + w * 1.5f);
        facing(m, u, a + u * w - r * w + r * 0, a + u * w + r * w, b + (u + r) * (w * .62f), b + (u - r) * (w * .62f), col * (i & 1 ? .94f : 1.04f));
        tri(m, u + kUp, b + (u + r) * (w * .62f), b + (u - r) * (w * .62f), k, col * 1.1f);
        text(g.fine(at, S::Stone), c + u * (w * 1.9f + .01f) + kUp * 1.0f, u, std::min(.22f, w * 3.4f / ((float)std::strlen(name) * .95f)), name,
            kIron);
    }
    g.d.solid(c + kUp * (.5f * high), Vec3(w * 1.9f, .5f * high, w * 1.9f));
}
}

void monuments(Grounds& g, const Hill& hill) {
    // The summit: a column with a figure that looks to the river, benches round it.
    const Vec3 top = hill.on(2851, 1080);
    g.disc(top, 0, 5.6f, .05f, kFlag, S::Pavement, NyFinish::Flagstone, 28);
    Mesh& st = g.far_(top, S::Stone);
    for (int k = 0; k < 3; ++k) { const float h = 2.0f - .35f * (float)k, y = .17f * (float)(k + 1);
        box(st, top + kUp * (.5f * y), Vec3(h, .5f * y, h), kGranite * (1 + .1f * (float)(k & 1)));
        g.d.solid(top + kUp * (.5f * y), Vec3(h, .5f * y, h)); }
    box(st, top + kUp * 1.3f, Vec3(.85f, .8f, .85f), kLime); g.d.solid(top + kUp * 3, Vec3(.85f, 2.5f, .85f));
    lathe(st, top + kUp * 2.1f, { { .75f, 0 }, { .75f, .15f }, { .52f, .3f }, { .44f, 7.4f }, { .72f, 7.9f }, { .72f, 8.1f }, { 0, 8.1f } }, kLime,
        18);
    append(g.far_(top, S::Metal), nypark::person(Vec3(.20f, .33f, .28f), 1).of(S::Metal), nykit::pose(top + kUp * 10.2f, -HALF_PI, 0, 0, 1.5f));
    text(g.fine(top, S::Stone), top + Vec3(-.86f, 1.35f, 0), Vec3(-1, 0, 0), .16f, "THEY SEE IT ALL", kIron);
    place(g.d, NyUse::Look, top + Vec3(-3, .05f, 0), "The view from Hillrest", -HALF_PI);
    for (int i = 0; i < 4; ++i) { const float a = HALF_PI * ((float)i + .5f); const Vec3 p = top + heading(a) * 4.6f + kUp * .05f;
        bench(g.d, g.small.at(p), p, i < 2 ? HALF_PI : -HALF_PI, kOak, kIron);
        if (i > 1) { sitter(g, p + kUp * .46f, -HALF_PI, 3100u + (uint32_t)i); } }
    g.hold(top.x, top.z, 5.8f, 5.8f);
    // Mausoleums face the ways; angels and needles stand where families could pay.
    int houses = 0, angels = 0, needles = 0;
    for (int i = 0; i < 400 && (houses < 15 || angels < 14 || needles < 11); ++i) {
        uint32_t s = seedAt((float)i, 23, 41);
        const float t = pick(s, 0, .84f), a = pick(s, 0, TWO_PI);
        const Hill::Level l = Hill::level(t);
        const Vec3 p(l.x - .93f * l.a * std::cos(a), 0, l.z - .93f * l.b * std::sin(a));
        const int what = i % 3;
        const float room_ = what == 0 ? 4.3f : 1.8f;
        if (g.toWalk(p) < room_ || g.taken(p, room_)) continue;
        const Vec3 out = p.x < l.x ? Vec3(-1, 0, 0) : Vec3(1, 0, 0);
        if (what == 0 && houses < 15) { mausoleum(g, hill, p, out, houses++); g.hold(p.x, p.z, 4.0f, 3.2f); }
        else if (what == 1 && angels < 14) { angel(g, hill, p, out, angels++); g.hold(p.x, p.z, 1.3f, 1.3f); }
        else if (what == 2 && needles < 11) { obelisk(g, hill, p, pick(s, 4.5f, 8.5f), kStoneTint[needles % 4], kNames[(needles * 3 + 1) % 14]);
            ++needles; g.hold(p.x, p.z, 1.6f, 1.6f); }
    }
    // The columbarium: three walls of small doors round a court.
    const Vec3 c(2972, 0, 1045);
    g.slab(c.x - 11, c.z - 11, c.x + 11, c.z + 11, .046f, kFlag);
    for (int i = 0; i < 3; ++i) {
        const Vec3 out = i == 0 ? Vec3(-1, 0, 0) : Vec3(0, 0, i == 1 ? 1.0f : -1.0f);
        const Side f(c - out * 9.5f, out);
        const float half = i ? 9.0f : 10.3f;
        f.box(g.far_(c, S::Stone), 0, 1.5f, 0, half, 1.5f, .8f, kLime * .9f);
        f.box(g.far_(c, S::Granite), 0, 3.12f, 0, half + .2f, .12f, 1.05f, kGranite);
        solidAt(g.d, f, 0, 1.6f, 0, half, 1.6f, .85f, Surface::Stone);
        const int n = (int)(half * 2 / .62f);
        for (int x = 0; x < n; ++x) for (int y = 0; y < 5; ++y) {
            uint32_t s = seedAt((float)(x * 7 + i), (float)y, 61);
            const float u = -half + .31f + .62f * (float)x, v = .38f + .54f * (float)y;
            f.sheet(g.fine(f.p(u, 0, 0), S::Stone), u - .27f, u + .27f, v - .23f, v + .23f, .815f, kStoneTint[dice(s, 7)] * 1.05f);
            f.sheet(g.fine(f.p(u, 0, 0), S::GoldLeaf), u - .16f, u + .16f, v + .02f, v + .07f, .822f, kGilt);
            if (rnd(s) < .14f) ball(g.fine(f.p(u, 0, 0), S::Moulded), f.p(u + .12f, v - .12f, .88f), Vec3(.06f, .06f, .05f), s & 8 ? kRed : kWhite,
                3, 5);
        }
    }
    lathe(g.far_(c, S::Granite), c, { { 2.0f, 0 }, { 2.0f, .45f }, { 1.7f, .45f }, { 1.7f, .32f } }, kGranite, 20);
    g.disc(c, 0, 1.7f, .34f, Vec3(.05f, .09f, .09f), S::Pavement, NyFinish::Basin, 20);
    g.d.solid(c + kUp * .23f, Vec3(1.5f, .23f, 1.5f));
    for (float s : { -1.0f, 1.0f }) { const Vec3 p = c + Vec3(1.5f, 0, s * 5.2f); bench(g.d, g.small.at(p), p, -HALF_PI, kOak, kIron); }
    g.hold(c.x, c.z, 11.5f, 11.5f);
    g.walk({ Vec3(2957, 0, 1045), Vec3(2962, 0, 1045) }, 1.4f, Vec3(.47f, .42f, .33f));
    place(g.d, NyUse::Look, c + Vec3(-3, .05f, 0), "The columbarium, four hundred names", HALF_PI);
    // The next one: earth on a sheet, planks round the dark, the men who dug it at their ease.
    const Vec3 o(2690, 0, 1041);
    mat(g.of(o, S::Asphalt), o.x - .5f, o.z - 1.15f, o.x + .5f, o.z + 1.15f, .055f, Vec3(.03f, .028f, .025f));
    for (float s : { -1.0f, 1.0f }) { box(g.fine(o, S::Planks), o + Vec3(s * .72f, .07f, 0), Vec3(.22f, .05f, 1.6f), kPlank * (s > 0 ? 1.0f : .85f));
        box(g.fine(o, S::Planks), o + Vec3(0, .13f, s * 1.3f), Vec3(1.2f, .03f, .15f), kPlank * .9f); }
    nymesh::heap(g.of(o, S::Pavement), o + Vec3(2.7f, 0, .2f), Vec3(1.4f, .95f, 1.9f), 15u, Vec3(.24f, .16f, .10f));
    g.d.solid(o + Vec3(2.7f, .35f, .2f), Vec3(.95f, .35f, 1.3f), Surface::Dirt);
    for (int i = 0; i < 2; ++i) { const Vec3 h = o + Vec3(2.4f + .5f * (float)i, .6f, -.6f + 1.2f * (float)i);
        beam(g.fine(o, S::Wood), h, h + Vec3(.15f, 1.15f, .1f), .018f, kOak); }
    for (int i = 0; i < 2; ++i) append(g.small.at(o), anybody(i ? Pose::Stand : Pose::Hold, 58u + (uint32_t)i * 9u),
        nykit::pose(o + Vec3(-1.9f, 0, .4f + 1.1f * (float)i), HALF_PI + .5f * (float)i));
    const Vec3 k = o + Vec3(-7.5f, 0, 6.2f);                                    // and the keeper's cart, flowers in the back
    const Side f(k, Vec3(0, 0, 1));
    Mesh& m = g.of(k, S::Metal);
    f.box(m, 0, .55f, .85f, .62f, .22f, .55f, kParkGreen * 2.4f); f.box(m, 0, .50f, -.55f, .62f, .12f, .85f, kParkGreen * 2.4f);
    for (float s : { -.62f, .62f }) f.box(m, s, .72f, -.75f, .03f, .13f, .65f, kParkGreen * 2);
    f.box(m, 0, .62f, .05f, .52f, .06f, .22f, kIron); f.box(m, 0, .92f, -.2f, .52f, .24f, .04f, kIron);
    for (float s : { -.55f, .55f }) { beam(m, f.p(s, .75f, 1.1f), f.p(s, 1.85f, .8f), .02f, kWhite);
        beam(m, f.p(s, .6f, -.25f), f.p(s, 1.85f, -.25f), .02f, kWhite); }
    f.box(m, 0, 1.88f, .28f, .66f, .03f, .65f, kWhite);
    for (float s : { -.55f, .55f }) for (float z : { -.95f, .95f }) ball(m, f.p(s, .22f, z), Vec3(.10f, .22f, .22f), Vec3(.04f, .04f, .04f), 5, 8);
    for (int i = 0; i < 6; ++i) flowers(g, f.p(-.4f + .16f * (float)i, .62f, -.5f - .1f * (float)(i % 3)), 900u + (uint32_t)i * 77u);
    solidAt(g.d, f, 0, .6f, 0, .65f, .6f, 1.4f, Surface::Metal);
    g.hold(o.x + .6f, o.z, 4, 3); g.hold(k.x, k.z, 1.4f, 2.2f);
}

void headstones(Grounds& g, const Hill& hill) {
    // In rows across the hill that all look east, broken into sections by grass ways;
    // thin at the foot, shoulder to shoulder near the top.
    for (float x = 2684; x < 2985; x += 2.3f)
        for (float z = 1012.5f; z < 1150; z += 1.3f) {
            uint32_t s = seedAt(x, z, 7);
            const Vec3 p(x + pick(s, -.22f, .22f), 0, z + pick(s, -.16f, .16f));
            if (std::fabs(std::remainder(z - 1012, 21.3f)) < 1.2f || std::fabs(std::remainder(x - 2690, 33.15f)) < 1.2f) continue;
            const float y = hill.at(p.x, p.z),
                section = .5f + .5f * std::sin(std::floor((x - 2690) / 33.15f) * 2.3f + std::floor((z - 1012) / 21.3f) * 4.1f);
            if (rnd(s) > .44f + .28f * section + .05f * y) continue;
            if (g.toWalk(p) < .8f || g.taken(p, .7f) || g.toTree(p) < 1.0f) continue;
            headstone(g, hill, p, Vec3(1, 0, 0), s);
        }
}
}}} // namespace pm::queenspart::qpark
