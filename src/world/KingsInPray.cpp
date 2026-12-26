// KingsInPray.cpp - the synagogue on Fern Street with its painted ceiling and women's
// gallery, and the gospel church: a nave of trusses, a choir, a tower one can climb to
// the bell, and tables under the trees behind for after.
#include "KingsInYards.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
// Coloured glass in an arch, lit from the other side: a border, a field of panes, a rose.
void stained(
    House& w, const Face& f, float cx, float y0, float half, float spring, float rise, uint32_t seed, const Vec3& stone, bool casing_ = true) {
    static const Vec3 glass[7] = { { .52f, .07f, .06f }, { .06f, .16f, .56f }, { .62f, .42f, .06f }, { .06f, .34f, .16f }, { .38f, .10f, .42f },
        { .16f, .44f, .52f }, { .66f, .60f, .42f } };
    NyPart& q = w.h.forms.at(f.at(cx, 0, 0));
    Dice g(seed);
    const Arch a{ cx, half, y0, spring, rise };
    archSheet(q.glow, f, a, .010f, Vec3(.05f, .06f, .12f), 14);
    const int nx = half > .7f ? 6 : 4, ny = std::max(2, (int)((spring - y0) / .42f));
    const float px = 2 * half / (float)nx, py = (spring - y0) / (float)ny;
    for (int r = 0; r < ny; ++r)
        for (int i = 0; i < nx; ++i) {
            const bool edge = !i || i + 1 == nx || !r;
            const float x = cx - half + px * (float)i, y = y0 + py * (float)r;
            const Vec3 c = glass[edge ? (seed + (uint32_t)(r + i)) % 2 : (uint32_t)(std::abs(2 * i + 1 - nx) + r * 3 + (int)seed) % 7] *
                           g.in(.7f, 1.05f);
            panel(q.glow, f, x + .014f, x + px - .014f, y + .014f, y + py - .014f, .015f, c);
            if (!edge && (r + i) % 3 == 1) {
                const Vec3 m = f.at(x + .5f * px, y + .5f * py, .020f);
                facing(q.glow, f.n, m - f.r * (.32f * px), m - kUp * (.36f * py), m + f.r * (.32f * px), m + kUp * (.36f * py),
                    glass[(uint32_t)(r + i + 3) % 7]);
            }
        }
    for (int k = 0; k < 8; ++k) {    // the fan above
        const float s0 = PI * ((float)k + .06f) / 8.0f, s1 = PI * ((float)k + .94f) / 8.0f;
        auto at = [&](float t, float z) { return f.at(cx - z * half * std::cos(t), spring + z * rise * std::sin(t), .015f); };
        facing(q.glow, f.n, at(s0, .34f), at(s1, .34f), at(s1, .94f), at(s0, .94f), glass[(uint32_t)(k + (int)seed) % 7] * .95f);
        tri(q.glow, f.n, f.at(cx, spring + .02f, .015f), at(s0, .30f), at(s1, .30f), glass[(k + 2) % 7]);
    }
    if (casing_) {
        archRing(q.of(K::Stone), f, a, .16f, .0f, .10f, stone, 12);
        crate(q.of(K::Stone), f, cx - half - .22f, cx + half + .22f, y0 - .14f, y0, .0f, .18f, stone * .95f, 0);
    }
}
void hexagram(Mesh& m, const Face& f, float x, float y, float r, float d, const Vec3& col) {
    for (int s = 0; s < 2; ++s)
        for (int i = 0; i < 3; ++i) {
            const float a = (s ? -.5f : .5f) * PI + TWO_PI * (float)i / 3.0f, b = a + TWO_PI / 3.0f;
            const Vec3 p = f.at(x + r * std::cos(a), y + r * std::sin(a), d + .012f * (float)s),
                       q = f.at(x + r * std::cos(b), y + r * std::sin(b), d + .012f * (float)s);
            beam(m, p, q, .045f * r + .004f, col);
        }
}
void candlestick(NyPart& q, const Vec3& o, float high, int arms) {
    lathe(q.of(K::Metal), o,
        { { .5f * .16f * high, 0 }, { .06f * high, .05f * high }, { .02f * high, .10f * high }, { .03f * high, .40f * high },
            { .015f * high, .5f * high }, { .012f * high, high }, { 0, high } },
        kBrass, 9);
    const Vec3 r(1, 0, 0);
    for (int k = 1; k <= arms; ++k)
        for (float s : { -1.0f, 1.0f }) {
            const float reach = .15f * high * (float)k;
            for (int i = 0; i < 6; ++i) {
                const float a = .5f * PI * (float)i / 6.0f, b = .5f * PI * (float)(i + 1) / 6.0f;
                beam(q.of(K::Metal), o + kUp * (.96f * high - reach * 1.1f * std::cos(a)) + r * (s * reach * std::sin(a)),
                    o + kUp * (.96f * high - reach * 1.1f * std::cos(b)) + r * (s * reach * std::sin(b)), .011f * high, kBrass);
            }
            rod(q.of(K::Plaster), o + kUp * (.96f * high) + r * (s * reach), o + kUp * (1.08f * high) + r * (s * reach), .014f * high, .014f * high,
                kPaper, 6);
            ball(q.glow, o + kUp * (1.11f * high) + r * (s * reach), Vec3(.012f, .026f, .012f) * high, kWarm, 3, 5);
        }
    rod(q.of(K::Paper), o + kUp * high, o + kUp * (1.10f * high), .014f * high, .014f * high, kPaper, 6);
    ball(q.glow, o + kUp * (1.13f * high), Vec3(.012f, .026f, .012f) * high, kWarm, 3, 5);
}
void scroll(NyPart& q, const Face& f, float x, float y, const Vec3& mantle) {
    // Rolled and dressed: two rollers, a velvet coat, a breastplate, a crown.
    for (float s : { -.075f, .075f }) {
        rod(q.of(K::Wood), f.at(x + s, y, 0), f.at(x + s, y + .82f, 0), .013f, .013f, kOak * 1.4f, 6);
        lathe(q.of(K::Chrome), f.at(x + s, y + .72f, 0), { { .035f, 0 }, { .045f, .05f }, { .02f, .09f }, { 0, .13f } }, kChrome, 8);
    }
    lathe(q.of(K::Plaster), f.at(x, y + .08f, 0), { { .16f, 0 }, { .155f, .50f }, { .12f, .57f }, { 0, .57f } }, mantle, 12);
    panel(q.of(K::Chrome), f, x - .06f, x + .06f, y + .36f, y + .52f, .164f, kChrome);
}
void hymnBoard(House& w, const Face& f, float x, float y, const char* const n[4]) {
    NyPart& q = w.h.things.at(f.at(x, 0, 0));
    crate(q.of(K::Varnished), f, x - .30f, x + .30f, y, y + .95f, 0, .035f, kWalnut * 1.4f, 0);
    for (int i = 0; i < 4; ++i) {
        crate(q.of(K::Paper), f, x - .22f, x + .22f, y + .74f - .21f * (float)i, y + .90f - .21f * (float)i, .035f, .042f, kPaper, 0);
        written(q.of(K::Moulded), f, x, y + .765f - .21f * (float)i, .11f, .4f, n[i], .048f, kBlack);
    }
}
}

// ======================= the sons of Fern Street =============================
void synagogue(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Shul);
    const float W = plan.w, h0 = 5.0f, h1 = W - 5.0f, up = 3.72f, top = 8.1f;
    const Vec3 brick(.44f, .25f, .15f), stone = kLime * 1.05f;
    const int v = w.volume({ 0, W, 0, 9.6f, .30f, 17.0f }, K::Brick, brick, .8f);
    w.base(v, K::Stone, kLimeDark, 1.0f);
    Finish porch = finish(kCream, 1.3f, kOak * 1.1f, Ground::Checks, kMarble, kSlate * 1.6f);
    porch.grain = .5f;
    porch.dress.crown = .15f;
    porch.dress.crownOut = .1f;
    Finish hallF = finish(Vec3(.52f, .44f, .30f), 1.5f, kWalnut * 1.8f, Ground::Carpet, Vec3(.26f, .05f, .06f), Vec3(.23f, .045f, .055f));
    hallF.ceiling = Vec3(.05f, .10f, .27f);
    hallF.dress.crown = .45f;
    Finish study = finish(kSage * 1.4f, 1.0f, kWalnut * 1.7f, Ground::Boards, kOak * 1.2f, kOak);
    study.dress.crown = .1f;
    study.dress.crownOut = .08f;
    Finish stairF = finish(kCream, 1.1f, kOak, Ground::Boards, kOak * 1.2f, kOak);
    const int porchS = w.space({ .30f, W - .30f, kFoot, 3.40f, .62f, 3.60f }, porch, "The porch of the Fern Street shul", .2f, .6f);
    const int hall = w.space({ h0, h1, kFoot, top, 3.90f, 16.70f }, hallF, "The Fern Street shul", .22f, .75f);
    const int books_ = w.space({ .30f, h0 - .30f, kFoot, 3.40f, 3.90f, 16.70f }, study, "The study house", .2f, .7f);
    const int stairs = w.space({ h1 + .30f, W - .30f, kFoot, top, 3.90f, 9.60f }, stairF, "The gallery stair", .18f, .65f);
    const int kitchen = w.space({ h1 + .30f, W - .30f, kFoot, 3.40f, 9.90f, 16.70f }, porch, "The herring kitchen", .18f, .6f);
    const int gallery = w.space({ .30f, W - .30f, up, top, .62f, 3.60f }, stairF, "The women's gallery", .2f, .7f);
    const Vec3 leaf = kWalnut * 1.7f;
    w.door(porchS, 0, .5f * W - 1.35f, .5f * W + 1.35f, 2.75f, stone, .16f);
    w.door(porchS, 2, .5f * W - 1.10f, .5f * W + 1.10f, 2.5f, leaf);
    w.door(porchS, 2, 2.0f, 3.2f, 2.2f, leaf);
    w.door(porchS, 2, W - 2.0f, W - .75f, 2.2f, leaf);
    w.door(stairs, 2, W - 2.0f, W - .75f, 2.2f, leaf);
    w.door(hall, 1, 12.6f, 13.8f, 2.2f, leaf);
    w.door(hall, 3, 12.6f, 13.8f, 2.2f, leaf);
    w.door(books_, 2, 1.9f, 3.1f, 2.2f, leaf);
    w.door(gallery, 2, h1 + .45f, h1 + 1.65f, 2.2f, leaf);
    w.hatch(gallery, 2, h0 + .4f, h1 - .4f, up + .95f, 7.5f, leaf, .16f);
    w.raise();
    // ---- the street side
    const Face f = w.outer(v, 0);
    NyPart& q = w.h.shells.at(f.at(.5f * W, 0, 0));
    course(w, f, 0, W, 3.55f, .22f, .16f, stone);
    course(w, f, 0, W, 9.1f, .30f, .24f, stone);
    for (float s : { -1.0f, 1.0f }) {
        quoins(w, f, .5f * W + s * (.5f * W - .35f), 1.0f, 9.0f, .5f, stone, s > 0);
        pilasterOn(w, f, .5f * W + s * 5.6f, .32f, .9f, 9.1f, .12f, brick * .8f);
    }
    {
        const Arch a{ .5f * W, 1.42f, .0f, 2.85f, .60f };
        archRing(q.of(K::Stone), f, a, .32f, 0, .26f, stone, 14);
        archSheet(q.glow, f, Arch{ .5f * W, 1.36f, 2.80f, 2.86f, .54f }, .02f, Vec3(.42f, .34f, .18f), 14);
    }
    for (float s : { -1.0f, 0.0f, 1.0f })
        stained(w, f, .5f * W + 3.7f * s, 4.4f, s == 0 ? 1.0f : .72f, s == 0 ? 6.9f : 6.7f, s == 0 ? 1.0f : .72f, s == 0 ? 3u : 5u, stone);
    for (float s : { -1.0f, 1.0f })
        for (int k = 0; k < 2; ++k) stained(w, f, .5f * W + s * (7.3f + 2.4f * (float)k), 4.4f, .5f, 6.4f, .5f, 9u + (uint32_t)k, stone);
    {
        for (int i = 0; i < 3; ++i)
            crate(q.of(K::Stone), f, .5f * W - 4.2f + 1.1f * (float)i, .5f * W + 4.2f - 1.1f * (float)i, 9.6f + .75f * (float)i,
                10.35f + .75f * (float)i, -.45f, .14f, i & 1 ? stone : brick, i ? 0 : kNoFoot);
        lathe(q.of(K::Stone), f.at(.5f * W, 11.85f, -.15f), { { .75f, 0 }, { .75f, .10f }, { .20f, .20f }, { 0, .24f } }, stone, 14);
        hexagram(q.of(K::GoldLeaf), f, .5f * W, 12.85f, .62f, -.17f, kGold * 1.4f);
        beam(q.of(K::GoldLeaf), f.at(.5f * W, 12.05f, -.15f), f.at(.5f * W, 12.3f, -.15f), .04f, kGold);
    }
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 o = f.at(.5f * W + s * (.5f * W - 1.5f), 9.6f, -1.45f);
        lathe(q.of(K::Stone), o, { { 1.25f, 0 }, { 1.25f, 1.3f }, { 1.36f, 1.35f }, { 1.36f, 1.5f }, { 1.2f, 1.5f } }, brick * 1.1f, 8);
        lathe(q.of(K::Metal), o + kUp * 1.5f,
            { { 1.22f, 0 }, { 1.42f, .45f }, { 1.30f, 1.0f }, { .85f, 1.55f }, { .22f, 2.0f }, { .08f, 2.4f }, { 0, 2.7f } }, kCopper, 14);
        for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * ((float)i + .5f) / 8.0f;
            const Face k = facingTo(o + Vec3(std::sin(a), 0, std::cos(a)) * 1.155f, Vec3(std::sin(a), 0, std::cos(a)));
            archSheet(q.glow, k, Arch{ 0, .22f, .25f, .85f, .22f }, .012f, Vec3(.50f, .36f, .14f), 8);
        }
    }
    named(q.of(K::GoldLeaf), f, .5f * W, 3.62f, .15f, 6.5f, "CONGREGATION SONS OF FERN STREET  1904", .165f, kGold * 1.3f);
    for (float s : { -1.0f, 1.0f }) {
        lantern(w.s, f, .5f * W + 2.2f * s, 2.4f, .5f, kIron);
        bill(w, f, .5f * W + 3.6f * s, 1.1f, .7f, 1.0f, s > 0 ? 901u : 902u);
    }
    // ---- the porch: coats, the names of the dead with a small bulb each, a tin for coins
    const Face Y = w.wallAt(porchS, 2, 7.0f);
    crate(w.thing(Y).of(K::Bronze), Y, -2.2f, 1.6f, 1.45f, 2.75f, 0, .04f, kBronze * 1.6f, 0);
    for (int r = 0; r < 6; ++r)
        for (int i = 0; i < 8; ++i) {
            const float a = -2.1f + .455f * (float)i, y = 1.52f + .20f * (float)r;
            crate(w.thing(Y).of(K::Bronze), Y, a, a + .37f, y, y + .14f, .04f, .048f, kBrass * w.g.in(.7f, .95f), 0);
            ball(w.thing(Y).glow, Y.at(a + .41f, y + .07f, .055f), Vec3(.013f, .013f, .013f),
                (i * 5 + r) % 7 == 0 ? Vec3(1, .55f, .2f) : Vec3(.18f, .10f, .05f), 3, 5);
        }
    look(w, Y, -.3f, .95f, "The names. A lamp is lit on the day");
    hangCoats(w, w.wallAt(porchS, 2, 15.6f), -1.1f, 1.1f, 7);
    bench(w, w.wallAt(porchS, 0, 4.6f), -1.3f, 1.3f, kOak, false);
    w.person(w.wallAt(porchS, 0, 4.6f), 0, .24f, Act::Sit, "gives a sweet to every child", true);
    {
        const Vec3 o = w.h.at(8.8f, kFoot, 1.4f);
        lathe(w.h.things.at(o).of(K::Varnished), o, { { .15f, 0 }, { .12f, .05f }, { .05f, .10f }, { .05f, .82f }, { .13f, .88f }, { 0, .88f } }, kWalnut,
            9);
        lathe(w.h.things.at(o).of(K::Bronze), o + kUp * .88f, { { .09f, 0 }, { .10f, .16f }, { .05f, .20f }, { 0, .20f } }, kBrass, 11);
    }
    for (float u : { 4.5f, .5f * W, W - 4.5f }) globe(w, u, 3.40f, 2.1f, .15f, 46, .45f);
    // ---- the hall. The ark: three steps, four columns, a curtain, the tables of the law, two lions
    const Face A = w.wallAt(hall, 2, .5f * W);
    NyPart& a = w.h.forms.at(A.o);
    for (int i = 0; i < 3; ++i) {
        crate(a.of(K::Stone), A, -3.0f + .3f * (float)i, 3.0f - .3f * (float)i, .17f * (float)i, .17f * (float)(i + 1), 0, 2.45f - .32f * (float)i,
            kMarble * (1.0f - .06f * (float)i), kNoFoot);
        solidOn(w.s, A, -3.0f + .3f * (float)i, 3.0f - .3f * (float)i, .17f * (float)i, .17f * (float)(i + 1), 0, 2.45f - .32f * (float)i,
            Surface::Stone);
    }
    crate(a.of(K::Varnished), A, -2.1f, 2.1f, .51f, 4.35f, 0, .55f, kWalnut * 1.7f, kNoFoot);
    solidOn(w.s, A, -2.1f, 2.1f, .51f, 4.35f, 0, .56f);
    for (float x : { -1.85f, -1.15f, 1.15f, 1.85f }) column(a.of(K::Marble), A.at(x, .51f, .78f), 3.2f, .13f, Capital::Leaves, kMarble, 10);
    crate(a.of(K::Varnished), A, -2.25f, 2.25f, 3.71f, 4.05f, .55f, 1.02f, kWalnut * 2.0f, 0);
    moulding(a.of(K::GoldLeaf), A, -2.25f, 2.25f, 4.06f, { { .55f, 0 }, { 1.05f, .02f }, { 1.10f, .14f }, { .55f, .16f } }, kGold, 2, 2);
    archRing(a.of(K::GoldLeaf), shifted(A, 0, .55f), Arch{ 0, .92f, .51f, 2.75f, .60f }, .12f, 0, .05f, kGold, 14);
    curtain(a.of(K::Velvet), A, -.84f, .84f, .56f, 3.05f, .60f, .035f, .17f, Vec3(.34f, .03f, .07f));
    hexagram(a.of(K::GoldLeaf), A, 0, 2.1f, .28f, .665f, kGold * 1.4f);
    for (int s = 0; s < 2; ++s) {
        const Arch t{ s ? .27f : -.27f, .24f, 4.36f, 4.95f, .24f };
        archWall(a.of(K::Marble), A, t.cx - .26f, t.cx + .26f, 5.24f, Arch{ t.cx, .02f, 4.36f, 4.37f, .01f }, .48f, .3f, kMarble, 4);
        for (int i = 0; i < 5; ++i)
            panel(a.of(K::GoldLeaf), A, t.cx - .16f, t.cx + .16f, 4.48f + .13f * (float)i, 4.53f + .13f * (float)i, .486f, kGold);
    }
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 o = A.at(1.05f * s, 4.36f, .30f);
        Mesh& m = a.of(K::Metal);
        blob(m, o + kUp * .24f + A.r * (.12f * s), A.r * .26f, kUp * .13f, A.n * .11f, kGold, 5, 9);
        ball(m, o + kUp * .50f - A.r * (.10f * s), Vec3(.15f, .15f, .15f), kGold * 1.2f, 6, 9);
        ball(m, o + kUp * .50f - A.r * (.20f * s), Vec3(.07f, .07f, .07f), kGold * .8f, 4, 7);
        for (float x : { -.06f, .28f }) beam(m, o + A.r * (s * x), o + kUp * .22f + A.r * (s * x), .035f, kGold);
        for (int i = 0; i < 5; ++i)
            beam(m, o + kUp * (.26f + .05f * (float)i) + A.r * (s * (.34f + .03f * (float)i)),
                o + kUp * (.31f + .05f * (float)i) + A.r * (s * (.37f + .03f * (float)i)), .02f, kGold);
    }
    {
        const Vec3 o = A.at(0, 5.6f, 1.6f);
        for (int i = 0; i < 3; ++i) {
            const float k = 2.1f * (float)i;
            beam(a.of(K::Bronze), o + Vec3(.10f * std::sin(k), -1.0f, .10f * std::cos(k)), o + kUp * 2.3f, .005f, kBrass);
        }
        lathe(a.of(K::Bronze), o - kUp * 1.18f, { { 0, 0 }, { .10f, .08f }, { .13f, .18f }, { .11f, .20f } }, kBrass, 11);
        lathe(a.glow, o - kUp * 1.0f, { { .07f, 0 }, { .09f, .08f }, { .06f, .18f }, { 0, .20f } }, Vec3(1.0f, .22f, .10f), 9);
        w.s.out.lamps.push_back({ o - kUp * 1.4f, Vec3(1.0f, .45f, .25f), 26, 6, 0, 0 });
    }
    for (float s : { -1.0f, 1.0f }) {
        candlestick(a, A.at(2.62f * s, .17f, 1.35f), 1.55f, 3);
        solidOn(w.s, A, 2.62f * s - .12f, 2.62f * s + .12f, .17f, 1.7f, 1.23f, 1.47f, Surface::Metal);
    }
    look(w, A, 0, 2.85f, "The ark. The curtain was a wedding dress");
    // The platform in the middle, where it is read.
    const float bu = .5f * W, bv = 9.4f;
    for (int i = 0; i < 2; ++i) {
        const float e = 1.95f - .3f * (float)i;
        w.s.box(w.h.form(bu, bv).of(K::Wood), bu - e, bu + e, kFoot + .18f * (float)i, kFoot + .18f * (float)(i + 1), bv - e, bv + e,
            kWalnut * (1.6f + .2f * (float)i));
        w.s.solid(bu - e, bu + e, kFoot, kFoot + .18f * (float)(i + 1), bv - e, bv + e, Surface::Wood);
    }
    const float by = kFoot + .36f, e = 1.55f;
    for (float s : { -1.0f, 1.0f }) {
        railing(w.h, w.h.at(bu + s * e, by, bv - e), w.h.at(bu + s * e, by, bv - .6f), .95f, Rail::Iron);
        railing(w.h, w.h.at(bu + s * e, by, bv + .6f), w.h.at(bu + s * e, by, bv + e), .95f, Rail::Iron);
    }
    railing(w.h, w.h.at(bu - e, by, bv - e), w.h.at(bu + e, by, bv - e), .95f, Rail::Iron);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 o = w.h.at(bu + s * e, by, bv + e);
        lathe(w.h.things.at(o).of(K::Bronze), o, { { .06f, 0 }, { .03f, .1f }, { .03f, 1.6f }, { .09f, 1.7f }, { 0, 1.72f } }, kBrass, 8);
        ball(w.h.things.at(o).glow, o + kUp * 1.84f, Vec3(.12f, .13f, .12f), kWarm, 6, 9);
        w.s.out.lamps.push_back({ o + kUp * 2.05f, kWarm, 34, 7, 0, 0 });
    }
    const Face R = w.free(bu, bv + .45f, kToBack, by);
    NyPart& t = w.thing(R);
    crate(t.of(K::Varnished), R, -.80f, .80f, 0, .88f, -.40f, .40f, kWalnut * 1.9f, kNoFoot);
    block(t.of(K::Moulded), R.at(0, .94f, 0), R.r * .86f, kUp * .02f - R.n * .008f, R.n * .46f + kUp * .02f, kNavy * 3.0f);
    solidOn(w.s, R, -.80f, .80f, 0, .95f, -.42f, .42f);
    facing(t.of(K::Paper), kUp, R.at(-.5f, .975f, -.25f), R.at(.5f, .975f, -.25f), R.at(.5f, .995f, .25f), R.at(-.5f, .995f, .25f), kPaper);
    for (int i = 0; i < 4; ++i)
        for (int r = 0; r < 9; ++r)
            facing(t.of(K::Plaster), kUp, R.at(-.46f + .24f * (float)i, .981f + .0021f * (float)r, -.21f + .046f * (float)r),
                R.at(-.28f + .24f * (float)i, .981f + .0021f * (float)r, -.21f + .046f * (float)r),
                R.at(-.28f + .24f * (float)i, .982f + .0021f * (float)r, -.19f + .046f * (float)r),
                R.at(-.46f + .24f * (float)i, .982f + .0021f * (float)r, -.19f + .046f * (float)r), kSlate);
    for (float s : { -.56f, .56f }) rod(t.of(K::Wood), R.at(s, 1.03f, -.36f), R.at(s, 1.05f, .36f), .05f, .05f, kPaper * .95f, 9);
    w.person(R, 0, -.75f, Act::Work, "reads with a silver pointer", true);
    w.person(R, 1.1f, -.1f, Act::Stand, "corrects under the breath");
    look(w, R, -1.12f, -.1f, "The scroll, open at the river crossing");
    // Pews to the ark on both sides, everybody's in the family since the first roof.
    static const char* const who[7] = { "sways, and is somewhere else", "has the tune but not the words", "argues in whispers about a comma",
        "sleeps upright, from long practice", "turns a page for a neighbour", "came for the first time in years", "keeps a finger in two books" };
    for (int r = 0; r < 6; ++r)
        for (float s : { -1.0f, 1.0f }) {
            const Face p = w.free(bu + s * 4.45f, 5.1f + 1.14f * (float)r, kToBack, kFoot);
            pewRow(w, p, -1.95f, 1.95f, kWalnut * 1.9f);
            for (int i = 0; i < 3; ++i) {
                const int k = r * 5 + i * 3 + (s > 0);
                if (k % 5 < 2) w.person(p, -1.2f + 1.2f * (float)i, .12f, Act::Sit, who[k % 7], true);
            }
            if (r == 3 && s < 0) sit(w, p, .3f, .12f, "A place in the fourth row");
        }
    for (int i = 0; i < 90; ++i) {
        const Vec3 o = w.h.at(lerpf(h0 + .9f, h1 - .9f, w.g.f()), top - .012f, lerpf(4.8f, 15.8f, w.g.f()));
        const float r = w.g.in(.03f, .075f);
        for (int s = 0; s < 2; ++s)
            tri(w.h.forms.at(o).of(K::Metal), kUp * -1.0f, o - kUp * (.004f * (float)s) + Vec3(0, 0, s ? -r : r),
                o - kUp * (.004f * (float)s) + Vec3(.87f * r, 0, s ? .5f * r : -.5f * r),
                o - kUp * (.004f * (float)s) + Vec3(-.87f * r, 0, s ? .5f * r : -.5f * r), kGold * 1.5f);
    }
    pendant(w.h, w.h.at(bu, top, bv), 2.6f, .95f, Light::Tiers, 190);
    for (float s : { -1.0f, 1.0f }) pendant(w.h, w.h.at(bu + s * 4.4f, top, 7.4f), 2.4f, .45f, Light::Rings, 105);
    for (float s : { -1.0f, 1.0f })
        for (int i = 0; i < 6; ++i) {    // twelve tribes in roundels along the walls
            const int wall = s < 0 ? 3 : 1;
            const Face m = w.wallAt(hall, wall, 5.0f + 1.95f * (float)i, 0);
            NyPart& k = w.h.forms.at(m.o);
            static const Vec3 field[6] = { { .44f, .06f, .05f }, { .08f, .26f, .14f }, { .10f, .16f, .42f }, { .52f, .38f, .08f },
                { .32f, .10f, .34f }, { .12f, .34f, .38f } };
            for (int j = 0; j < 18; ++j) {
                const float x = TWO_PI * (float)j / 18.0f, y = TWO_PI * (float)(j + 1) / 18.0f;
                tri(k.of(K::Plaster), m.n, m.at(0, 4.9f, .012f), m.at(.62f * std::cos(x), 4.9f + .62f * std::sin(x), .012f),
                    m.at(.62f * std::cos(y), 4.9f + .62f * std::sin(y), .012f), field[(i + (s > 0 ? 3 : 0)) % 6]);
                facing(k.of(K::Metal), m.n, m.at(.62f * std::cos(x), 4.9f + .62f * std::sin(x), .02f),
                    m.at(.70f * std::cos(x), 4.9f + .70f * std::sin(x), .02f), m.at(.70f * std::cos(y), 4.9f + .70f * std::sin(y), .02f),
                    m.at(.62f * std::cos(y), 4.9f + .62f * std::sin(y), .02f), kGold);
            }
            const int sign = i + (s > 0 ? 6 : 0);    // a ship, a tower, a tree, waves, a tent, a sun
            Mesh& g = k.of(K::Metal);
            auto bit = [&](float x0, float y0, float x1, float y1, float r) {
                beam(g, m.at(x0, 4.9f + y0, .035f), m.at(x1, 4.9f + y1, .035f), r, kGold * 1.35f);
            };
            if (sign % 6 == 0) {
                bit(-.3f, -.15f, .3f, -.15f, .035f);
                bit(-.3f, -.15f, -.38f, .0f, .03f);
                bit(.3f, -.15f, .38f, 0, .03f);
                bit(0, -.15f, 0, .38f, .02f);
                bit(0, .36f, .26f, -.02f, .018f);
                bit(0, -.02f, .26f, -.02f, .018f);
            }
            if (sign % 6 == 1) {
                bit(-.18f, -.34f, -.18f, .2f, .035f);
                bit(.18f, -.34f, .18f, .2f, .035f);
                bit(-.26f, .24f, .26f, .24f, .035f);
                for (float x : { -.22f, 0.0f, .22f }) bit(x, .24f, x, .36f, .035f);
                bit(0, -.34f, 0, -.05f, .05f);
            }
            if (sign % 6 == 2) {
                bit(0, -.38f, 0, .05f, .03f);
                for (int j = 0; j < 7; ++j) {
                    const float x = PI * (float)j / 6.0f;
                    bit(0, -.02f, .32f * std::cos(x), .02f + .34f * std::sin(x), .018f);
                }
            }
            if (sign % 6 == 3)
                for (int r = 0; r < 3; ++r)
                    for (int j = 0; j < 6; ++j)
                        bit(-.36f + .12f * (float)j, -.2f + .18f * (float)r + (j & 1 ? .08f : 0), -.24f + .12f * (float)j,
                            -.2f + .18f * (float)r + (j & 1 ? 0 : .08f), .02f);
            if (sign % 6 == 4) {
                bit(-.36f, -.25f, 0, .32f, .025f);
                bit(.36f, -.25f, 0, .32f, .025f);
                bit(-.36f, -.25f, .36f, -.25f, .025f);
                bit(-.08f, -.25f, 0, .05f, .018f);
                bit(.08f, -.25f, 0, .05f, .018f);
            }
            if (sign % 6 == 5) {
                ball(g, m.at(0, 4.9f, .035f), Vec3(.13f, .13f, .13f), kGold * 1.3f, 6, 11);
                for (int j = 0; j < 10; ++j) {
                    const float x = TWO_PI * (float)j / 10.0f;
                    bit(.19f * std::cos(x), .19f * std::sin(x), .36f * std::cos(x), .36f * std::sin(x), .017f);
                }
            }
        }
    // ---- upstairs, behind the lattice that nobody minds any more
    flight(w.h, w.h.form(h1 + 1, 7).of(K::Wood), w.free(h1 + 1.02f, 9.35f, kToFront, kFoot), 1.36f, up - kFoot, 18, .26f, 0, kOak * 1.3f, kOak);
    w.s.box(w.h.form(h1 + 1, 4).of(K::Wood), h1 + .31f, h1 + 1.72f, up - .20f, up, 3.91f, 4.68f, kOak * 1.2f);
    w.s.solid(h1 + .30f, h1 + 1.72f, up - .20f, up, 3.60f, 4.68f, Surface::Wood);
    railing(w.h, w.h.at(h1 + 1.74f, up, 3.95f), w.h.at(h1 + 1.74f, up, 4.68f), 1.0f, Rail::Iron);
    railing(w.h, w.h.at(h1 + 1.74f, kFoot + 1.0f, 8.0f), w.h.at(h1 + 1.74f, up, 4.72f), .9f, Rail::Iron, false);
    globe(w, h1 + 3.2f, top, 6.6f, .17f, 60, 2.6f);
    pictures(w, w.wallAt(stairs, 1, 6.6f), -1.8f, 1.8f, 1.7f, 7, 905);
    radiator(w, w.wallAt(stairs, 1, 8.4f), -.5f, .5f);
    {
        const Face p = w.free(bu, 2.35f, kToBack, up);
        pewRow(w, p, -5.6f, 5.6f, kWalnut * 1.9f);
        for (int i = 0; i < 6; ++i)
            if (i != 3) {
                static const char* const g[6] = { "sees everything and says so", "fans with a prayer book", "hums the alto", "",
                    "knows whose son that is", "waves at somebody below" };
                w.person(p, -4.6f + 1.85f * (float)i, .12f, Act::Sit, g[i], true);
            }
        sit(w, p, .95f, .12f, "The gallery: best view of the ceiling");
    }
    for (float u : { 3.0f, 9.0f, 14.2f, W - 2.6f }) globe(w, u, top, 2.1f, .15f, 42, 1.3f);
    shelving(w, w.wallAt(gallery, 3, 2.1f), -1.2f, 1.2f, 2.1f, .3f, 5, Stock::Books, Stock::Books, kWalnut * 1.6f);
    // ---- the study house: books to the ceiling, a table that has had the same quarrel since 1911
    for (float c : { 5.9f, 9.0f, 15.2f }) {
        books(w.h, w.wallAt(books_, 3, c), -1.3f, 1.3f, .1f, 7, .36f, .045f, kWalnut * 1.5f);
        solidOn(w.s, w.wallAt(books_, 3, c), -1.35f, 1.35f, 0, 2.7f, 0, .34f);
    }
    squareTable(w, w.free(2.75f, 8.8f, kToRight, kFoot), 3.4f, .95f, kOak * 1.2f, 0);
    for (int i = 0; i < 6; ++i) {
        const Vec3 c = w.h.at(2.55f + .4f * (float)(i % 2), kFoot + .757f + .001f * (float)i, 7.5f + 1.1f * (float)(i / 2));
        const Vec3 in = plan.in;
        for (float s : { -1.0f, 1.0f })
            facing(w.h.things.at(c).of(K::Plaster), kUp, c, c + in * (.17f * s) + kUp * .025f, c + in * (.17f * s) + kUp * .025f + plan.r * .22f,
                c + plan.r * .22f, kPaper);
    }
    for (int i = 0; i < 5; ++i) {
        const Face c = w.free(i < 3 ? 1.95f : 3.55f, 7.6f + 1.2f * (float)(i % 3), i < 3 ? kToRight : kToLeft, kFoot);
        chair(w.thing(c), c, Seat::Slat, kWalnut * 1.8f);
        static const char* const g[5] = { "says: on the other hand", "says: there is no other hand", "looks it up", "has been wrong since Tuesday",
            nullptr };
        if (g[i]) w.person(c, 0, 0, Act::Sit, g[i], true);
        else sit(w, c, 0, 0, "A chair at the argument");
    }
    look(w, w.wallAt(books_, 3, 9.0f), 0, .85f, "Books that came in a trunk, by ship");
    dish(w, 2.6f, 3.40f, 8.8f, 60, kBottle, .5f);
    dish(w, 2.6f, 3.40f, 14.4f, 44, kBottle, .5f);
    {
        const Face k = w.wallAt(books_, 1, 6.6f);
        nyshop::clock(w.pen(k), 0, 2.0f, 0, .17f);
        painting(w.h, w.wallAt(books_, 1, 9.4f), 0, 1.4f, 1.1f, .9f, Picture::Harbour, kWalnut);
    }
    // ---- the kitchen: a barrel of herring, a samovar, honey cake under a net
    const Face H = w.wallAt(kitchen, 1, 13.4f);
    counterTop(w, shifted(H, 0, .69f), -1.9f, 1.9f, .92f, .66f, K::Wood, kMint * .7f, kMarble);
    sinkUnit(w, w.wallAt(kitchen, 2, W - 3.4f), -.7f, .7f, kMint * .8f);
    {
        NyPart& k = w.thing(H);
        const Vec3 o = H.at(-1.2f, .94f, .34f);
        lathe(k.of(K::Bronze), o, { { .10f, 0 }, { .06f, .06f }, { .14f, .14f }, { .15f, .34f }, { .08f, .42f }, { .05f, .50f }, { 0, .52f } }, kBrass,
            13);
        beam(k.of(K::Bronze), o + kUp * .16f + H.n * .13f, o + kUp * .16f + H.n * .22f, .012f, kBrass);
        lathe(k.of(K::Plaster), H.at(.55f, .94f, .34f), { { .17f, 0 }, { .16f, .09f }, { 0, .11f } }, Vec3(.40f, .20f, .06f), 12);
        for (int i = 0; i < 6; ++i)
            lathe(k.of(K::Metal), H.at(1.05f + .1f * (float)(i % 3), .94f, .28f + .12f * (float)(i / 3)),
                { { .025f, 0 }, { .035f, .09f }, { .03f, .085f }, { 0, .01f } }, Vec3(.42f, .48f, .50f), 7);
    }
    barrel(w, w.free(h1 + .85f, 15.6f, kToRight, kFoot), .34f, .9f, kOak);
    barrel(w, w.free(h1 + .85f, 14.8f, kToRight, kFoot), .34f, .9f, kOak * .8f);
    fridge(w, w.wallAt(kitchen, 3, 10.8f), 0, kWhitewash);
    w.person(H, -.4f, 1.05f, Act::Work, "cuts honey cake into forty");
    serve(w, H, .7f, 1.0f, NyUse::Work, kParcels, "Carry a tray to old Mrs Adler");
    globe(w, h1 + 2.5f, 3.40f, 13.2f, .16f, 56, .45f);
    w.label("The Fern Street shul", .5f * W, 9);
}

// ============================ Mount Olive Temple =============================
void church(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Church);
    const float W = plan.w, c = .5f * W, top = 9.4f;
    const Vec3 brick(.36f, .12f, .09f), stone = kLimeDark * 1.1f;
    const int nave = w.volume({ 0, W, 0, 9.8f, 5.2f, 41.0f }, K::Brick, brick, .0f);
    const int front = w.volume({ 5.4f, W, 0, 7.2f, 1.6f, 5.2f }, K::Brick, brick * 1.05f, .6f);
    const int tower = w.volume({ 0, 5.4f, 0, 15.2f, .4f, 5.2f }, K::Brick, brick * .95f, .0f);
    Finish hallF = finish(Vec3(.60f, .53f, .40f), 1.2f, kOak * 1.2f, Ground::Boards, kOak * 1.25f, kOak * 1.05f);
    hallF.ceiling = kOak * .9f;
    hallF.dress.crown = .25f;
    hallF.dress.crownOut = .15f;
    Finish plain = finish(kCream, 1.1f, kOak, Ground::Checks, kTileWhite * .8f, kRust);
    plain.grain = .4f;
    plain.dress.crown = .1f;
    plain.dress.crownOut = .08f;
    Finish towerF = finish(kBrick * .9f, 0, kOak, Ground::Boards, kOldWood * 1.5f, kOldWood);
    towerF.dress.skin = K::Brick;
    towerF.dress.crown = 0;
    towerF.dress.skirt = .05f;
    const int porch = w.space({ 5.7f, W - .3f, kFoot, 4.6f, 1.9f, 4.9f }, plain, "The porch of Mount Olive", .22f, .55f);
    const int hall = w.space({ .3f, W - .3f, kFoot, top, 5.5f, 35.2f }, hallF, "Mount Olive Temple", .24f, .8f);
    const int up = w.space({ .3f, 5.1f, kFoot, 11.0f, .7f, 4.9f }, towerF, "The bell tower", .16f, .6f);
    const int bell = w.space({ .3f, 5.1f, 11.4f, 14.8f, .7f, 4.9f }, towerF, "The belfry of Mount Olive", .4f, .1f);
    const int supper = w.space({ .3f, 12.4f, kFoot, 3.5f, 35.5f, 40.7f }, plain, "The supper kitchen", .2f, .6f);
    const int robes = w.space({ 12.7f, W - .3f, kFoot, 3.5f, 35.5f, 40.7f }, plain, "The robing room", .18f, .65f);
    w.door(porch, 0, 12.2f, 15.0f, 2.9f, stone, .18f);
    w.door(porch, 2, 9.3f, 11.5f, 2.7f, kOak);
    w.door(porch, 2, 15.2f, 17.0f, 2.7f, kOak);
    w.door(porch, 3, 2.6f, 3.8f, 2.2f, kOak);
    w.door(hall, 2, 1.0f, 2.2f, 2.2f, kOak);
    w.door(hall, 2, W - 2.2f, W - 1.0f, 2.2f, kOak);
    w.door(supper, 2, 5.4f, 7.0f, 2.3f, kOak);
    w.door(supper, 1, 38.6f, 39.8f, 2.2f, kOak);
    // The stair well goes right through the belfry's floor: a hatch in one corner.
    const Box3 hole{ .3f, 4.05f, 11.0f, 11.4f, .7f, 2.1f };
    const Box3 over{ .3f, 2.2f, 11.0f, 11.4f, 2.1f, 4.9f };    // headroom above the last landing, and the bell hangs in it
    for (const Box3& b : { hole, over }) {
        w.at(up).above.push_back(b);
        w.at(bell).holes.push_back(b);
        w.carve(b);
    }
    w.hatch(bell, 0, 1.5f, 3.9f, 12.4f, 14.2f, stone, .14f);
    w.hatch(bell, 3, 1.8f, 3.8f, 12.4f, 14.2f, stone, .14f);
    w.hatch(bell, 1, 1.8f, 3.8f, 12.4f, 14.2f, stone, .14f);
    w.hatch(bell, 2, 1.5f, 3.9f, 12.4f, 14.2f, stone, .14f);
    w.raise();
    // ---- outside: a gable with a rose, a hood over the doors, a cap on the tower
    const Face N = w.outer(nave, 0), F = w.outer(front, 0), T = w.outer(tower, 0);
    NyPart& q = w.h.shells.at(F.at(5, 0, 0));
    for (float s : { -1.0f, 1.0f }) {
        const float e = s < 0 ? .02f : W - .02f;
        const Vec3 n = normalize(kUp * (.5f * W) + plan.r * (s * 4.4f));
        for (float z : { 1.0f, -1.0f })
            facing(q.of(K::Asphalt), n * z, w.h.at(e, 9.70f + .05f * z, 4.9f), w.h.at(e, 9.70f + .05f * z, 41.3f), w.h.at(c, 14.1f + .05f * z, 41.3f),
                w.h.at(c, 14.1f + .05f * z, 4.9f), z > 0 ? kSlate * 1.5f : kOldWood);
    }
    beam(q.of(K::Metal), w.h.at(c, 14.16f, 4.9f), w.h.at(c, 14.16f, 41.3f), .09f, kCopper);
    tri(q.of(K::Brick), N.n, w.h.at(0, 9.8f, 5.21f), w.h.at(W, 9.8f, 5.21f), w.h.at(c, 14.0f, 5.21f), brick);
    tri(q.of(K::Brick), N.n * -1.0f, w.h.at(0, 9.8f, 40.99f), w.h.at(W, 9.8f, 40.99f), w.h.at(c, 14.0f, 40.99f), brick);
    {
        const float x = c, y = 11.3f;
        const Face r = shifted(N, w.on(nave, 0, x), .0f);
        for (int i = 0; i < 16; ++i) {
            const float a = TWO_PI * (float)i / 16.0f, b = TWO_PI * ((float)i + .92f) / 16.0f;
            static const Vec3 g[4] = { { .50f, .07f, .06f }, { .06f, .16f, .52f }, { .60f, .42f, .08f }, { .06f, .32f, .18f } };
            auto at = [&](float t, float z, float d) { return r.at(z * std::cos(t), y + z * std::sin(t), d); };
            facing(q.glow, r.n, at(a, .35f, .02f), at(b, .35f, .02f), at(b, 1.05f, .02f), at(a, 1.05f, .02f), g[i % 4]);
            tri(q.glow, r.n, r.at(0, y, .02f), at(a, .31f, .02f), at(b, .31f, .02f), g[(i / 2 + 1) % 4]);
            const float b2 = TWO_PI * (float)(i + 1) / 16.0f;
            facing(q.of(K::Stone), r.n, at(a, 1.08f, .06f), at(b2, 1.08f, .06f), at(b2, 1.36f, .06f), at(a, 1.36f, .06f), stone);
            facing(
                q.of(K::Stone), at(a, 1, 0) - r.at(0, y, 0), at(a, 1.36f, .0f), at(b2, 1.36f, .0f), at(b2, 1.36f, .06f), at(a, 1.36f, .06f), stone);
        }
    }
    const float dx = w.on(front, 0, 13.6f);
    archRing(q.of(K::Stone), F, Arch{ dx, 1.45f, 0, 3.02f, .95f }, .34f, 0, .22f, stone, 14);
    archSheet(q.glow, F, Arch{ dx, 1.40f, 2.98f, 3.04f, .88f }, .015f, Vec3(.40f, .30f, .16f), 14);
    for (float s : { -1.0f, 1.0f }) {
        stained(w, F, dx + 4.3f * s, 1.5f, .55f, 3.4f, .55f, s > 0 ? 21u : 22u, stone);
        lantern(w.s, F, dx + 2.25f * s, 2.5f, .5f, kIron);
    }
    course(w, F, 0, F.len, 6.6f, .22f, .16f, stone);
    named(q.of(K::GoldLeaf), F, dx, 5.35f, .46f, 9.6f, "MOUNT OLIVE TEMPLE", .05f, kGold * 1.4f);
    written(q.of(K::Plaster), F, dx, 4.72f, .24f, 6.5f, "ALL WELCOME, ALL MEAN ALL", .03f, kCream);
    for (int i = 0; i < 3; ++i) {
        const float y = 5.0f + 3.0f * (float)i;
        course(w, T, 0, 5.4f, y, .16f, .10f, stone);
        if (i < 2) stained(w, T, 2.7f, y + .55f, .4f, y + 1.7f, .4f, 25u + (uint32_t)i, stone);
    }
    {
        const Vec3 o = w.h.at(2.7f, 15.2f, 2.8f);
        Mesh& m = q.of(K::Metal);
        const Vec3 e[4] = { plan.r * -2.95f + plan.in * -2.65f, plan.r * 2.95f + plan.in * -2.65f, plan.r * 2.95f + plan.in * 2.65f,
            plan.r * -2.95f + plan.in * 2.65f };
        for (int i = 0; i < 4; ++i) {
            const Vec3 a = o + e[i], b = o + e[(i + 1) % 4], tip = o + kUp * 5.2f;
            tri(m, normalize((e[i] + e[(i + 1) % 4]) * .5f + kUp * 1.5f), a, b, tip, kCopper * (i & 1 ? 1.0f : .85f));
            facing(m, kUp * -1.0f, a, b, o + e[(i + 1) % 4] * .5f, o + e[i] * .5f, kCopper * .5f);
        }
        beam(q.of(K::GoldLeaf), o + kUp * 5.0f, o + kUp * 6.9f, .06f, kGold * 1.3f);
        beam(q.of(K::GoldLeaf), o + kUp * 6.25f - plan.r * .5f, o + kUp * 6.25f + plan.r * .5f, .055f, kGold * 1.3f);
    }
    {
        const Face s = w.free(8.0f, .9f, kToFront);
        NyPart& k = w.thing(s);
        for (float x : { -.85f, .85f }) beam(k.of(K::Planks), s.at(x, 0, 0), s.at(x, 1.95f, 0), .05f, kOldWood);
        crate(k.of(K::Wood), s, -.80f, .80f, .75f, 1.85f, -.04f, .04f, kFoam, 0);
        written(k.of(K::Moulded), s, 0, 1.60f, .13f, 1.4f, "SUNDAY", .046f, kNavy);
        written(k.of(K::Moulded), s, 0, 1.33f, .115f, 1.45f, "THE CHOIR AT TEN", .046f, kNavy);
        written(k.of(K::Moulded), s, 0, 1.10f, .115f, 1.45f, "THE CHICKEN AT ONE", .046f, kNavy);
        written(k.of(K::Moulded), s, 0, .87f, .10f, 1.4f, "DO NOT PARK IN GRACE", .046f, kRed);
        solidOn(w.s, s, -.9f, .9f, .7f, 1.95f, -.05f, .05f);
        look(w, s, 0, .75f, "What is on at Mount Olive");
    }
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < 5; ++i) {    // the long windows, seen from the yards and from the pews
            const float v = 19.6f + 3.3f * (float)i;
            if (v > 34) continue;
            stained(w, shifted(w.outer(nave, side ? 1 : 3), w.on(nave, side ? 1 : 3, v), .02f), 0, 2.4f, .72f, 6.2f, .72f,
                30u + (uint32_t)(i + side * 5), stone);
        }
    for (int side = 0; side < 2; ++side)
        for (int i = 0; i < 8; ++i)
            stained(
                w, w.wallAt(hall, side ? 1 : 3, 7.6f + 3.45f * (float)i), 0, 2.3f, .72f, 6.1f, .72f, 30u + (uint32_t)(i * 3 + side * 7), kOak * 1.2f);
    // ---- the nave: trusses, fans, two blocks of pews, red carpet to the front
    for (int i = 0; i < 8; ++i) {
        const float v = 7.4f + 3.7f * (float)i;
        Mesh& m = w.h.form(c, v).of(K::Wood);
        beam(m, w.h.at(.32f, 7.7f, v), w.h.at(W - .32f, 7.7f, v), .12f, kWalnut * 1.4f);
        beam(m, w.h.at(c, 7.7f, v), w.h.at(c, top, v), .10f, kWalnut * 1.4f);
        for (float s : { -1.0f, 1.0f }) {
            beam(m, w.h.at(c + s * 9.6f, 6.3f, v), w.h.at(c + s * 7.4f, 7.64f, v), .08f, kWalnut * 1.3f);
            beam(m, w.h.at(c + s * 5.2f, 7.7f, v), w.h.at(c + s * .1f, top - .05f, v), .08f, kWalnut * 1.3f);
            beam(m, w.h.at(c + s * 5.2f, 7.7f, v), w.h.at(c + s * 9.6f, top - .05f, v), .08f, kWalnut * 1.3f);
        }
        if (i % 2 == 0)
            for (float s : { -1.0f, 1.0f }) {
                if (i % 4) ceilingFan(w, c + s * 5.0f, 7.58f, v + 1.8f, .85f);
                pendant(w.h, w.h.at(c + s * 5.0f, 7.58f, v), 1.9f, .32f, Light::Lantern, 120);
            }
    }
    flat(w.h, w.h.form(c, 18).of(K::Plaster), c - .75f, c + .75f, 5.6f, 28.3f, kFoot + .012f, true, Vec3(.40f, .04f, .05f));
    static const char* const flock[8] = { "claps on the second beat", "says: well!", "fans with a funeral parlour's fan", "has the good hat on",
        "holds up one hand", "wipes the eyes, is fine", "shushes twins", "sings the bass line" };
    for (int r = 0; r < 11; ++r)
        for (float s : { -1.0f, 1.0f }) {
            const Face p = w.free(c + s * 4.75f, 7.4f + 1.55f * (float)r, kToBack, kFoot);
            pewRow(w, p, -3.7f, 3.7f, kOak * 1.3f);
            for (int i = 0; i < 5; ++i) {
                const int k = r * 7 + i * 3 + (s > 0 ? 2 : 0);
                if (k % 7 < 2 + r / 4)
                    w.person(p, -2.9f + 1.45f * (float)i, k % 4 ? .12f : .42f, k % 4 ? Act::Sit : Act::Dance, flock[(k + r) % 8], true);
            }
            if (r == 6 && s > 0) sit(w, p, 3.2f, .12f, "The end of a pew, on the aisle");
            if (r == 2 && s < 0) sit(w, p, -3.2f, .12f, "The back, near the door, just in case");
        }
    // ---- the front: a stage in steps, the choir in three rows, organ, drums, a pulpit like a ship
    for (int i = 0; i < 3; ++i) {
        const float v = 28.4f + .34f * (float)i, y = kFoot + .17f * (float)(i + 1);
        w.s.box(w.h.form(c, 31).of(K::Wood), 2.4f, W - 2.4f, y - .17f, y, v, 35.18f, kOak * (1.2f - .1f * (float)i));
        w.s.solid(2.4f, W - 2.4f, kFoot, y, v, 35.2f, Surface::Wood);
    }
    const float S = kFoot + .51f;
    for (int r = 0; r < 3; ++r) {
        const float v = 32.0f + .95f * (float)r, y = S + .19f * (float)(r + 1);
        w.s.box(w.h.form(c, 33).of(K::Wood), 5.4f, W - 5.4f, y - .19f, y, v, 35.17f, kOak * 1.05f);
        w.s.solid(5.4f, W - 5.4f, S, y, v, 35.2f, Surface::Wood);
        for (int i = 0; i < 7 - r % 2; ++i)
            w.person(w.free(6.5f + 1.32f * (float)i + (r % 2 ? .66f : 0), v + .45f, kToFront, y), 0, 0, Act::Dance,
                (i + r) % 3 == 0   ? "takes the high line"
                : (i + r) % 3 == 1 ? "sways left when the rest sway left"
                                   : "holds the note a bar longer",
                true);
    }
    w.person(w.free(c, 30.9f, kToBack, S), 0, 0, Act::Dance, "conducts with the whole back", true);
    {
        const Face P = w.free(4.6f, 29.9f, kToFront, S);
        NyPart& k = w.thing(P);
        lathe(k.of(K::Wood), P.o,
            { { .40f, 0 }, { .34f, .10f }, { .30f, .30f }, { .55f, .55f }, { .62f, 1.08f }, { .66f, 1.12f }, { .56f, 1.12f }, { .50f, .70f },
                { 0, .66f } },
            kWalnut * 1.9f, 10);
        block(k.of(K::Wood), P.at(0, 1.22f, .30f), P.r * .30f, normalize(kUp + P.n * -.5f) * .014f, normalize(P.n + kUp * .5f) * -.20f, kOak * 1.3f);
        solidOn(w.s, P, -.58f, .58f, 0, 1.15f, -.55f, .58f);
        microphone(w, w.free(5.6f, 29.7f, kToFront, S), 1.4f);
        w.person(P, 0, -.95f, Act::Dance, "is only getting started", true);
        beam(k.of(K::GoldLeaf), P.at(-.52f, .85f, .38f), P.at(.52f, .85f, .38f), .02f, kGold);
    }
    {
        const Face G = w.free(W - 4.4f, 31.0f, kToLeft, S);
        NyPart& k = w.thing(G);
        crate(k.of(K::Varnished), G, -.75f, .75f, 0, 1.05f, -.45f, .0f, kWalnut * 1.8f, kNoFoot);
        for (int m = 0; m < 2; ++m) {
            crate(k.of(K::Plaster), G, -.60f, .60f, .72f + .12f * (float)m, .74f + .12f * (float)m, .0f, .30f - .10f * (float)m, kCream, 0);
            for (int i = 0; i < 26; ++i)
                if (i % 7 != 2 && i % 7 != 6)
                    crate(k.of(K::Plaster), G, -.585f + .0455f * (float)i, -.562f + .0455f * (float)i, .74f + .12f * (float)m,
                        .753f + .12f * (float)m, .01f, .16f - .06f * (float)m, kBlack, 0);
        }
        for (int i = 0; i < 9; ++i)
            crate(k.of(K::Moulded), G, -.40f + .1f * (float)i, -.33f + .1f * (float)i, .93f, .955f, .0f, .06f, i % 3 ? kCream : kRed, 0);
        for (float x : { -.72f, .66f }) crate(k.of(K::Varnished), G, x, x + .06f, 0, .72f, .0f, .30f, kWalnut * 1.8f, kNoFoot);
        crate(k.of(K::Varnished), G, -.45f, .45f, .44f, .50f, .55f, .85f, kWalnut * 1.6f, 0);
        for (float x : { -.40f, .34f }) crate(k.of(K::Varnished), G, x, x + .06f, 0, .44f, .58f, .82f, kWalnut * 1.6f, kNoFoot);
        solidOn(w.s, G, -.75f, .75f, 0, 1.05f, -.45f, .30f);
        solidOn(w.s, G, -.45f, .45f, 0, .5f, .55f, .85f);
        w.person(G, 0, .72f, Act::Sit, "answers the preacher on the organ");
        w.moves(Mv::Fan, { G.at(1.35f, .55f, -.2f), G.r, G.n, 0 }, .22f, 6.0f);
        crate(k.of(K::Varnished), G, 1.0f, 1.7f, 0, 1.1f, -.45f, .05f, kWalnut * 1.7f, kNoFoot);
        for (int i = 0; i < 6; ++i) crate(k.of(K::Moulded), G, 1.06f, 1.64f, .20f + .13f * (float)i, .26f + .13f * (float)i, .05f, .056f, kBlack, 0);
        solidOn(w.s, G, 1.0f, 1.7f, 0, 1.1f, -.45f, .06f);
    }
    drums(w, w.free(W - 4.1f, 33.9f, kToLeft, S), kChrome);
    w.person(w.free(W - 3.3f, 33.9f, kToLeft, S), 0, 0, Act::Dance, "holds it back, holds it back", true);
    piano(w, w.free(3.5f, 33.0f, kToLeft, S), false);
    {
        const Face k = w.wallAt(hall, 2, c);
        NyPart& p = w.h.forms.at(k.o);
        archRing(p.of(K::Varnished), k, Arch{ 0, 3.2f, .9f, 5.2f, 2.2f }, .3f, 0, .14f, kWalnut * 1.6f, 18);
        archSheet(p.of(K::Plaster), k, Arch{ 0, 3.15f, 1.4f, 5.2f, 2.15f }, .012f, Vec3(.10f, .20f, .40f), 18);
        for (int i = 0; i < 13; ++i) {
            const float a = PI * (float)i / 12.0f;
            beam(p.of(K::Metal), k.at(.75f * std::cos(a), 4.6f + .75f * std::sin(a), .03f), k.at(2.5f * std::cos(a), 4.6f + 2.0f * std::sin(a), .03f),
                .02f, kGold * 1.3f);
        }
        crate(p.of(K::Wood), k, -.11f, .11f, 2.6f, 6.1f, .03f, .16f, kOak * 1.6f, 0);
        crate(p.of(K::Wood), k, -.95f, .95f, 4.9f, 5.12f, .025f, .165f, kOak * 1.6f, 0);
        written(p.of(K::GoldLeaf), k, 0, 8.0f, .38f, 9.0f, "MAKE A JOYFUL NOISE", .04f, kGold * 1.4f);
    }
    {
        static const char* const n[2][4] = { { "121", "46", "308", "7" }, { "LAST WEEK", "212 SOULS", "ROOF FUND", "41.75" } };
        hymnBoard(w, w.wallAt(hall, 2, 3.4f), 0, 2.0f, n[0]);
        hymnBoard(w, w.wallAt(hall, 2, W - 3.4f), 0, 2.0f, n[1]);
    }
    for (float u : { 6.2f, c, W - 6.2f }) spotlight(w, w.h.at(u, 7.5f, 25.6f), w.h.at(u, 1.8f, 32.0f), kWarm, .9f);
    serve(w, w.free(c, 27.6f, kToFront, kFoot), 0, 0, NyUse::Work, kGuide, "Walk the elders home after");
    // ---- the tower: round and round, then the bell
    for (int k = 0; k < 3; ++k) {
        const float y0 = kFoot + 3.75f * (float)k, mid = y0 + 1.875f,
                    y1 = y0 + 3.75f;    // along the back wall going right, along the front going left
        flight(w.h, w.h.form(2, 4).of(K::Planks), w.free(4.05f, 4.20f, kToLeft, y0), 1.25f, 1.875f, 10, .25f, -.12f, kOldWood * 1.7f, kOldWood);
        w.s.box(w.h.form(1, 3).of(K::Planks), .32f, 1.55f, mid - .12f, mid, .72f, 4.88f, kOldWood * 1.6f);
        w.s.solid(.30f, 1.55f, mid - .12f, mid, .70f, 4.90f, Surface::Wood);
        flight(w.h, w.h.form(2, 1).of(K::Planks), w.free(1.55f, 1.40f, kToRight, mid), 1.25f, 1.875f, 10, .25f, -.12f, kOldWood * 1.7f, kOldWood);
        if (k < 2) {
            w.s.box(w.h.form(4.5f, 3).of(K::Planks), 4.05f, 5.08f, y1 - .12f, y1, .72f, 4.88f, kOldWood * 1.6f);
            w.s.solid(4.05f, 5.10f, y1 - .12f, y1, .70f, 4.90f, Surface::Wood);
            railing(w.h, w.h.at(4.07f, y1, 2.05f), w.h.at(4.07f, y1, 3.55f), 1.0f, Rail::Iron);
        }
        railing(w.h, w.h.at(1.53f, mid, 2.05f), w.h.at(1.53f, mid, 3.55f), 1.0f, Rail::Iron);
        bulkhead(w, w.wallAt(up, 3, 2.8f), 0, mid + 1.45f - kFoot, 40);
    }
    w.label("Mount Olive Temple", c, 20);
    // The bell itself, green, with a rope that goes down through everything.
    const Vec3 B = w.h.at(1.22f, 13.85f, 3.5f);
    beam(w.h.forms.at(B).of(K::Planks), w.h.at(.32f, 14.1f, 3.5f), w.h.at(5.08f, 14.1f, 3.5f), .11f, kOldWood * 1.4f);
    w.moves(Mv::Pendulum, facingTo(B, plan.in * -1.0f), 1.1f, 2.4f, 1.0f);
    lathe(w.h.forms.at(B).of(K::Metal), B - kUp * 1.10f,
        { { .62f, 0 }, { .58f, .06f }, { .42f, .34f }, { .34f, .70f }, { .26f, .90f }, { .08f, .98f }, { 0, .99f } }, kCopper, 16);
    lathe(w.h.forms.at(B).of(K::Metal), B - kUp * 1.10f, { { .60f, 0 }, { .38f, .34f }, { .30f, .7f }, { 0, .85f } }, kCopper * .4f, 16);
    w.s.solid(.62f, 1.82f, 12.7f, 14.0f, 2.9f, 4.1f, Surface::Metal);
    look(w, w.free(2.9f, 3.6f, kToRight, 11.4f), 0, 0, "The bell: GIVEN BY THE DOCKERS, 1922");
    w.s.out.lamps.push_back({ w.h.at(4.4f, 14.3f, 4.2f), kWarm, 34, 7, 0, 0 });
    ball(w.h.forms.at(B).glow, w.h.at(4.4f, 14.5f, 4.2f), Vec3(.09f, .10f, .09f), kWarm, 5, 8);
    railing(w.h, w.h.at(2.28f, 11.4f, 2.18f), w.h.at(3.98f, 11.4f, 2.18f), 1.0f, Rail::Iron);
    railing(w.h, w.h.at(2.28f, 11.4f, 2.18f), w.h.at(2.28f, 11.4f, 4.86f), 1.0f, Rail::Iron);
    // ---- behind: the kitchen that feeds two hundred, robes on a rail
    const Face R = w.wallAt(supper, 2, 10.0f);
    for (int i = 0; i < 2; ++i) kitchenRange(w, shifted(R, -.9f + .95f * (float)i), 0, kFoam);
    hoodOver(w, R, -.95f, 1.0f, 3.35f);
    w.person(R, 0, 1.15f, Act::Work, "will not say what is in the greens");
    w.moves(Mv::Steam, shifted(R, .3f, .35f, 1.05f), .2f, .9f);
    counterTop(w, turnedBack(shifted(w.wallAt(supper, 0, 6.6f), 0, 1.75f)), -2.6f, 2.6f, .92f, .7f, K::Wood, kMint * .7f, kSteel);
    w.person(w.wallAt(supper, 0, 6.6f), 0, .62f, Act::Work, "serves with a hand on the ladle", true);
    serve(w, turnedBack(shifted(w.wallAt(supper, 0, 6.6f), 0, 1.75f)), .8f, .95f, NyUse::Shop, 1, "The one o'clock chicken");
    sinkUnit(w, w.wallAt(supper, 2, 3.2f), -1.2f, 1.2f, kFoam);
    shelving(w, w.wallAt(supper, 3, 37.6f), -1.3f, 1.3f, 2.1f, .4f, 5, Stock::Cans, Stock::Jars, kPine);
    fridge(w, w.wallAt(supper, 1, 36.6f), 0, kFoam);
    for (float u : { 3.6f, 9.0f }) tubes(w, u, 3.5f, 38.2f, 1.5f, true, 70);
    rail(w, w.wallAt(robes, 1, 38.0f), -1.8f, 1.8f, 16, 77);
    mirrorOn(w, w.wallAt(robes, 0, 16.4f), -.8f, .8f, .3f, 2.3f, kGold);
    bench(w, w.wallAt(robes, 2, 16.6f), -1.6f, 1.6f, kOak, false);
    w.person(w.wallAt(robes, 0, 16.4f), 0, .9f, Act::Look, "does up forty small buttons");
    w.person(w.wallAt(robes, 2, 16.6f), .6f, .24f, Act::Sit, "warms up on one vowel", true);
    tubes(w, 16.4f, 3.5f, 38.2f, 1.5f, true, 60);
    look(w, w.wallAt(porch, 1, 3.4f), 0, .9f, "Photographs: the choir, 1919 to now");
    pictures(w, w.wallAt(porch, 1, 3.4f), -1.2f, 1.2f, 1.7f, 6, 916);
    for (float u : { 8.4f, 13.6f, 18.0f }) globe(w, u, 4.6f, 3.4f, .16f, 52, .7f);
    w.person(w.free(11.6f, 3.0f, kToFront, kFoot), 0, 0, Act::Stand, "ushers in white gloves", true);
    // ---- and under the trees the tables
    const Vec3 lawn = kLeaf * .9f;
    w.ground(K::Grass, -.6f, W + .4f, 41.1f, 72.9f, lawn, .03f);
    for (int i = 0; i < 12; ++i)
        flat(w.h, w.h.form(6.2f, 45).of(K::Stone), 5.6f, 6.8f, 41.2f + 1.3f * (float)i, 42.35f + 1.3f * (float)i, .038f, true,
            kLime * w.g.in(.7f, .92f));
    for (int r = 0; r < 3; ++r)
        for (int i = 0; i < 2; ++i) {
            const float u = 10.4f + 4.8f * (float)i, v = 45.6f + 4.2f * (float)r;
            picnic(w, u, v, kToRight, (r + i) % 2 ? kPine : kFoam);
            for (int k = 0; k < 4; ++k)
                if ((k + r + i) % 3) {
                    static const char* const g[4] = { "has gone back for thirds", "blesses it and picks up a fork", "hears about Birmingham",
                        "holds court over pie" };
                    w.person(w.free(u + (k & 1 ? .68f : -.68f), v + (k & 2 ? .5f : -.5f), k & 1 ? kToLeft : kToRight), 0, 0, Act::Sit, g[k], true);
                }
            if (r == 1 && !i) sit(w, w.free(u - .68f, v + .5f, kToRight), 0, 0, "They have kept you a plate");
        }
    tree(w, 7.6f, 60.4f, 9.0f, 4.0f);
    tree(w, 17.4f, 62.0f, 8.0f, 3.6f);
    tree(w, 2.2f, 68.0f, 7.0f, 2.9f);
    tyre(w, 1.0f, .10f, 58.0f, .36f);
    w.moves(Mv::Swing, w.free(9.6f, 60.4f, kToFront, 3.6f), 3.0f, .4f, .2f);
    beam(w.h.form(9, 60).of(K::Planks), w.h.at(7.6f, 3.7f, 60.4f), w.h.at(10.2f, 3.7f, 60.4f), .07f, kOldWood);
    bedOf(w, 1.0f, 3.4f, 44.0f, 54.0f, .3f, Crop::Cabbage);
    bedOf(w, W - 1.6f, W - .4f, 44.0f, 58.0f, .3f, Crop::Beans);
    bench(w, w.free(14.0f, 66.6f, kToFront), -1.0f, 1.0f, kFoam, true);
    w.person(w.free(14.0f, 66.6f, kToFront), 0, .22f, Act::Sit, "naps in the good hat", true);
    stringLights(w, { 6.0f, 3.4f, 43.8f }, { 19.6f, 3.4f, 58.0f }, .7f, 20);
    w.s.out.lamps.push_back({ w.h.at(12.8f, 3.0f, 50.0f), kWarm, 85, 12, 76, 30 });
    fence(w, W + .5f, 41.2f, W + .5f, 72.8f, 1.8f, Fence::Boards, kFoam);
}
}}    // namespace pm::kingsin
