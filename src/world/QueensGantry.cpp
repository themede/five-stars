// QueensGantry.cpp - Gantry Point, the edge of it: the promenade, the two black gantries
// that once lifted freight cars off barges, four piers on piles, the ferry.
// The river is at y = -.35 and the land stops at x = 1900; whatever goes out over the
// water brings its own floor.
#include "QueensParkKit.h"

namespace pm { namespace queenspart {
namespace qpark {
namespace {
constexpr float kEdge = 1900.0f, kRailX = 1900.55f, kFerryZ = 1662.0f, kPierEnd = 1848.0f, kDeck = .6f;
const Vec3 kBlack(.075f, .078f, .082f), kPile(.19f, .15f, .115f), kGrey(.40f, .35f, .29f);

// A floor of planks on piles, from x0 out to x1; `z` its middle.
void deck(Grounds& g, float x0, float x1, float z, float half, float y, float every = 6) {
    const Vec3 c(.5f * (x0 + x1), 0, z);
    box(g.far_(c, S::Wood), c + kUp * (y - .16f), Vec3(.5f * (x1 - x0), .14f, half), kGrey * .8f);
    g.d.solid(c + kUp * (y - .25f), Vec3(.5f * (x1 - x0), .25f, half), Surface::Wood);
    for (float x = x0; x < x1 - .1f; x += .42f) {                               // laid across, no two alike
        uint32_t s = seedAt(x, z, 2);
        mat(g.of(Vec3(x, 0, z), S::Wood), x + .012f, z - half, std::min(x + .41f, x1), z + half, y + .004f, kGrey * pick(s, .85f, 1.2f));
    }
    for (float x = x0 + .7f; x < x1; x += every)
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 p(x, 0, z + s * (half - .35f));
            rod(g.far_(p, S::PierTimber), p - kUp * 2.2f, p + kUp * (y - .3f), .21f, .19f, kPile, 7);
            // weed to the tide's mark
            rod(g.of(p, S::Wood), p + Vec3(0, -.42f, 0), p + Vec3(0, -.12f, 0), .225f, .225f, Vec3(.13f, .16f, .08f), 7);
        }
}
// A railing with its solid, stout posts far, thin bars near.
void guard(Grounds& g, const Vec3& a, const Vec3& b, const Vec3& col = kBlack * 1.6f) {
    if (length(b - a) < .3f) return;
    const int parts = std::max(1, (int)std::ceil(length(b - a) / 24));
    for (int i = 0; i < parts; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)parts), q = lerp(a, b, (float)(i + 1) / (float)parts), m = (p + q) * .5f, u = normalize(q - p);
        railing(g.of(m, S::Metal), p, q, 1.08f, 2.0f, col, 1, .03f);
        beam(g.of(m, S::Wood), p + kUp * 1.13f, q + kUp * 1.13f, .055f, kOak);
        const Side f(p, cross(u, kUp));
        const int n = (int)(length(q - p) / .20f);
        for (int k = 1; k < n; ++k) { const Vec3 o = p + u * (.2f * (float)k); f.slat(g.stones.at(o).of(S::Metal), dot(o - p, f.right), .10f, 1.04f,
            0, .011f, col); }
        beam(g.fine(m, S::Metal), p + kUp * .1f, q + kUp * .1f, .018f, col);
    }
    const Vec3 c = (a + b) * .5f;
    g.d.solid(c + kUp * .56f, Vec3(.5f * std::fabs(b.x - a.x) + .06f, .56f, .5f * std::fabs(b.z - a.z) + .06f), Surface::Metal);
}
void lattice(Mesh& m, const Vec3& a, const Vec3& b, const Vec3& wide, int bays, float half, const Vec3& col) {
    for (float s : { -1.0f, 1.0f }) beam(m, a + wide * s, b + wide * s, half, col);
    for (int i = 0; i < bays; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)bays), q = lerp(a, b, (float)(i + 1) / (float)bays);
        beam(m, p + wide * (i & 1 ? 1.0f : -1.0f), q + wide * (i & 1 ? -1.0f : 1.0f), half * .6f, col);
        beam(m, q - wide, q + wide, half * .6f, col);
    }
}

// A transfer bridge: two towers of lattice, a house for the winches across the top, and
// under it the span that rose and fell with the tide to meet a barge's rails.
void gantry(Grounds& g, float z, const char* river, const char* land) {
    const Side f(Vec3(1904.6f, 0, z), Vec3(-1, 0, 0));
    Mesh& m = g.far_(f.at, S::Metal);
    const float half = 7.2f, deep = 1.9f, high = 13.5f;
    for (float s : { -1.0f, 1.0f }) {
        for (float o : { -deep, deep }) {
            const Vec3 a = f.p(s * half, 0, o), b = f.p(s * (half - .5f), high, o);
            box(g.far_(f.at, S::BoardConcrete), a + kUp * .3f, Vec3(.6f, .3f, .7f), kConcrete * .8f);
            lattice(m, a, b, f.right * .32f, 9, .075f, kBlack);
            solidAt(g.d, f, s * (half - .1f), 3, o, .42f, 3, .16f, Surface::Metal);
        }
        for (int i = 0; i < 4; ++i) {                                           // braced fore and aft
            const float y0 = 3.0f + 2.6f * (float)i, y1 = y0 + 2.6f, r = s * (half - .04f * y0);
            beam(m, f.p(r, y0, -deep), f.p(r, y1, deep), .05f, kBlack); beam(m, f.p(r, y0, deep), f.p(r, y1, -deep), .05f, kBlack);
            beam(m, f.p(r, y0, -deep), f.p(r, y0, deep), .06f, kBlack);
        }
        // Counterweights on their cables, a sheave at the top.
        const Vec3 w = f.p(s * (half - 1.5f), 7.4f, 0);
        box(m, w, Vec3(.55f, 1.3f, .5f), kRust * .9f);
        for (float o : { -.25f, .25f }) beam(m, w + Vec3(o, 1.3f, 0), f.p(s * (half - 1.5f), high, 0) + Vec3(o, 0, 0), .025f, kIron);
        for (float o : { -deep - .2f, deep + .2f }) for (int k = 0; k < 14; ++k) { auto q = [&](int i) { const float a = TWO_PI * (float)i / 14;
            return f.p(s * (half - 2.6f) + .85f * std::cos(a), high + 2.9f + .85f * std::sin(a), o); }; beam(m, q(k), q(k + 1), .07f, kRust);
            if (k % 3 == 0) beam(m, q(k), f.p(s * (half - 2.6f), high + 2.9f, o), .035f, kRust); }
    }
    for (float o : { -deep, deep }) {                                           // the girder, plated: a board for the name
        f.box(m, 0, high - .9f, o, half, 1.45f, .10f, kBlack * 1.15f);
        for (int i = -6; i <= 6; ++i) f.box(m, 1.15f * (float)i, high - .9f, o, .05f, 1.45f, .16f, kBlack * .9f);
        for (float y : { high - 2.35f, high + .55f }) f.box(m, 0, y, o, half + .2f, .09f, .28f, kBlack);
        const Vec3 n = f.out * (o > 0 ? 1.0f : -1.0f);
        const char* const name = o > 0 ? river : land;                           // the two are read together, from either side
        const float size = std::min(2.0f, 12.6f / ((float)std::strlen(name) * .95f));
        letters(m, f.p(0, high - .9f - .5f * size, o) + n * .26f, cross(kUp, -n), kUp, n, size, name, Vec3(.74f, .09f, .06f), .115f, .06f);
        g.d.lamps.push_back({ f.p(0, high + 1.4f, o) + n * 3.0f, Vec3(1, .42f, .30f), 420, 16, 70, 25 });
    }
    f.box(m, 0, high + 1.45f, 0, half - 1.8f, 1.0f, deep - .15f, kRust * .8f);    // the winch house, tin, with panes gone
    for (int i = 0; i < 6; ++i) for (float o : { -1.0f, 1.0f }) { const Side w(f.p(-4.2f + 1.68f * (float)i, high + 1.6f, o * (deep - .15f)),
        f.out * o); w.sheet(m, -.5f, .5f, -.4f, .5f, .015f, (i * 5 + (o > 0)) % 4 ? kPane : kIron * .5f); }
    gable(g.big.at(f.at), f.p(0, high + 2.45f, 0), f.right, half - 1.8f, deep - .15f, .8f, .25f, kRust * .65f, S::Metal, kRust * .8f);
    railing(g.posts.at(f.at).of(S::Enamel), f.p(-half, high + .64f, deep + .25f), f.p(half, high + .64f, deep + .25f), 1, 1.2f, kBlack, 2);
    // Out over the water: the float bridge, resting nose down.
    const float x0 = kEdge, x1 = 1887.0f;
    for (int i = 0; i < 5; ++i) beam(m, Vec3(x0, .02f, z - 3.2f + 1.6f * (float)i), Vec3(x1, -.16f, z - 3.2f + 1.6f * (float)i), .17f, kBlack);
    for (int i = 0; i < 22; ++i) { const float u = ((float)i + .5f) / 22; box(g.of(f.at, S::Wood), Vec3(lerpf(x0, x1, u), .22f - .18f * u, z),
        Vec3(.22f, .05f, 3.5f), kPile * (i % 3 ? 1.5f : 1.9f)); }
    for (float s : { -1.0f, 1.0f }) { lattice(m, Vec3(x0, 1.1f, z + s * 3.7f), Vec3(x1, .9f, z + s * 3.7f), kUp * .75f, 7, .06f, kBlack);
        beam(m, Vec3(x1 + 1, 1.5f, z + s * 3.7f), f.p(-s * (half - 2.6f), high + 2.1f, deep + .2f), .03f, kIron); }
    g.d.solid(Vec3(.5f * (x0 + x1), -.1f, z), Vec3(.5f * (x0 - x1), .22f, 3.6f), Surface::Wood);
    // Rails: over the bridge, in the paving, away under the grass.
    Mesh& r = g.of(f.at + Vec3(30, 0, 0), S::Metal);
    for (float t : { -1.75f, 1.75f }) for (float s : { -.72f, .72f }) {
        beam(g.of(f.at, S::Metal), Vec3(x0, .30f, z + t + s), Vec3(x1, .12f, z + t + s), .035f, kRust);
        mat(r, x0 + 1.1f, z + t + s - .045f, 1958, z + t + s + .045f, .062f, kStainless * .7f);
    }
    for (float t : { -1.75f, 1.75f }) for (float x = 1901.5f; x < 1958; x += .9f) { uint32_t s = seedAt(x, z + t);
        mat(g.fine(Vec3(x, 0, z), S::Wood), x, z + t - 1.2f, x + .28f, z + t + 1.2f, .046f, kPile * pick(s, 1.0f, 1.7f)); }
    g.hold(1930, z, 30, 4.2f); g.hold(1904.6f, z, 3, 8.4f);
    for (float s : { -1.0f, 1.0f }) { f.box(m, s * 1.75f, .75f, -53.6f, 1.2f, .16f, .16f, kRed); for (float t : { -.7f, .7f }) beam(m,
        f.p(s * 1.75f + t, 0, -54.6f), f.p(s * 1.75f + t, .85f, -53.6f), .08f, kBlack); solidAt(g.d, f, s * 1.75f, .5f, -53.9f, 1.2f, .5f, .5f,
        Surface::Metal); }
}
// A flat car left on the rails, with a garden in it.
void gardenCar(Grounds& g, float x, float z, const Vec3& col) {
    const Side f(Vec3(x, 0, z), Vec3(0, 0, -1));
    Mesh& m = g.of(f.at, S::Metal);
    f.box(m, 0, .95f, 0, 5.6f, .16f, 1.35f, kBlack);
    for (float s : { -1.0f, 1.0f }) { f.box(m, 0, 1.45f, s * 1.33f, 5.6f, .36f, .05f, col); f.box(m, s * 5.55f, 1.45f, 0, .05f, .36f, 1.3f, col);
        for (int i = 0; i < 9; ++i) f.box(m, -5.2f + 1.3f * (float)i, 1.45f, s * 1.41f, .05f, .38f, .04f, col * .7f); }
    f.box(g.of(f.at, S::Grass), 0, 1.58f, 0, 5.5f, .06f, 1.28f, Vec3(.30f, .26f, .16f));
    for (float s : { -3.8f, 3.8f }) for (float a : { -.85f, .85f }) for (float o : { -.72f, .72f }) { const Vec3 c = f.p(s + a, .48f, o);
        for (int k = 0; k < 10; ++k) { auto q = [&](int i) { const float t = TWO_PI * (float)i / 10;
        return c + f.right * (.42f * std::cos(t)) + kUp * (.42f * std::sin(t)); }; for (float e : { -1.0f, 1.0f }) tri(m, f.out * e,
        c + f.out * (.06f * e), q(k) + f.out * (.06f * e), q(k + 1) + f.out * (.06f * e), kRust * .8f);
        facing(m, q(k) + q(k + 1) - c * 2, q(k) - f.out * .06f, q(k + 1) - f.out * .06f, q(k + 1) + f.out * .06f, q(k) + f.out * .06f,
        kStainless * .6f); } }
    uint32_t s = seedAt(x, z);
    static const Vec3 bloom[4] = { { .60f, .12f, .30f }, { .66f, .50f, .08f }, { .40f, .20f, .58f }, { .68f, .66f, .60f } };
    for (int i = 0; i < 34; ++i) { const Vec3 p = f.p(pick(s, -5.2f, 5.2f), 1.62f, pick(s, -1.1f, 1.1f));
        tuft(g.fine(p, S::Grass), p, pick(s, .4f, .9f), .15f, i & 1 ? kLeaf : kReed, s, 4); ball(g.fine(p, S::Plaster), p + kUp * pick(s, .3f, .8f),
        Vec3(.07f, .06f, .07f), bloom[dice(s, 4)], 3, 5); }
    text(m, f.p(0, 1.33f, 1.385f), f.out, .26f, "EAST SHORE LIGHTERAGE", kWhite);
    solidAt(g.d, f, 0, 1, 0, 5.6f, .85f, 1.4f, Surface::Metal);
}

void angler(Grounds& g, const Vec3& p, float yaw, uint32_t s) {
    append(g.small.at(p), anybody(Pose::Hold, s), nykit::pose(p, yaw));
    const Vec3 f = heading(yaw), a = p + f * .3f + kUp * 1.15f, b = a + f * 1.5f + kUp * 1.5f, c = p + f * 5.0f;
    rod(g.fine(p, S::Ironwork), a, b, .014f, .005f, kIron, 5);
    beam(g.fine(p, S::Enamel), b, Vec3(c.x, -.34f, c.z), .004f, kWhite);
    ball(g.fine(p, S::Moulded), Vec3(c.x, -.33f, c.z), Vec3(.05f, .06f, .05f), kRed, 4, 6);
    lathe(g.fine(p, S::Enamel), p - f * .5f + cross(kUp, f) * .5f, { { .13f, 0 }, { .16f, .3f }, { .14f, .3f }, { 0, .05f } }, s & 1 ? kBlue : kWhite,
        9);
}

void pier(Grounds& g, int i) {
    static const char* const name[4] = { "SUN PIER", "SUPPER PIER", "GARDEN PIER", "FISHING PIER" };
    const float z = kPierZ[i], half = i == 3 ? 5.0f : 7.0f, y = kDeck, x0 = kPierEnd, x1 = kEdge + .02f, foot = 1901.6f;
    deck(g, x0, x1, z, half, y);
    for (int k = 0; k < 3; ++k) box(g.far_(Vec3(1901, 0, z), S::Wood), Vec3(kEdge + .28f + .5f * .55f * (float)(2 - k), .1f * (float)(k + 1), z),
        Vec3(.28f + .5f * .55f * (float)(2 - k) - .004f * (float)k, .1f * (float)(k + 1), half - .4f - .004f * (float)k),
        kGrey * (k & 1 ? 1.1f : .95f));
    for (int k = 0; k < 2; ++k) g.d.solid(Vec3(kEdge + .28f + .5f * .55f * (float)(2 - k), .1f * (float)(k + 1), z),
        Vec3(.28f + .5f * .55f * (float)(2 - k), .1f * (float)(k + 1), half - .4f), Surface::Wood);
    g.d.solid(Vec3(kEdge + .28f, .3f, z), Vec3(.28f, .3f, half - .4f), Surface::Wood);
    for (float s : { -1.0f, 1.0f }) guard(g, Vec3(x0 + .1f, y, z + s * (half - .1f)), Vec3(x1 + .5f, y, z + s * (half - .1f)));
    guard(g, Vec3(x0 + .1f, y, z - half + .1f), Vec3(x0 + .1f, y, z + half - .1f));
    for (float x = x0 + 5; x < x1; x += 14) { const Vec3 p(x, y, z - half + .45f); lampPost(g.d, g.posts.at(p), p, 3.6f, kBlack,
        Vec3(1, .8f, .55f)); }
    const Vec3 board(foot + 1.3f, 0, z + half + 1.4f);
    poster(g, board, Vec3(1, 0, 0), name[i], "OPEN DAWN TO DUSK");
    g.d.labels.push_back({ i == 3 ? "Fishing pier" : i == 2 ? "Garden pier" : i ? "Supper pier" : "Sun pier", Vec3(x0 + 20, 0, z), 2 });
    place(g.d, NyUse::Look, Vec3(x0 + 1.3f, y, z), "The river and the towers beyond it", -HALF_PI);
    const Vec3 mid(x0 + 26, y, z);
    if (i == 0) {
        for (int k = 0; k < 5; ++k) lounger(g, Vec3(x0 + 9 + 9.0f * (float)k, y, z + (k & 1 ? 3.0f : -2.2f)), seedAt((float)k, z));
        for (int k = 0; k < 4; ++k) { const Vec3 p(x0 + 13.5f + 9.0f * (float)k, y, z + (k & 1 ? -3.2f : 3.4f));
            parasol(g.of(p, S::Moulded), p, 1.6f, 2.5f, kYellow, kWhite); }
    } else if (i == 1) {
        // A bar in a steel box, stools, tables under sails.
        const Side f(mid + Vec3(4, 0, -4), Vec3(0, 0, 1));
        Mesh& m = g.of(f.at, S::Metal);
        f.box(m, 0, 1.4f, -.9f, 3.0f, 1.4f, .06f, kRed * .8f); for (float s : { -1.0f, 1.0f }) f.box(m, s * 2.95f, 1.4f, .1f, .06f, 1.4f, 1.0f,
            kRed * .8f);
        f.box(m, 0, 2.85f, .15f, 3.1f, .06f, 1.15f, kRed * .7f); f.box(m, 0, .55f, 1.0f, 2.9f, .55f, .07f, kRed * .75f);
        f.box(g.fine(f.at, S::Wood), 0, 1.13f, 1.1f, 3.0f, .035f, .3f, kOak);
        text(m, f.p(0, 2.92f, 1.2f), f.out, .5f, "OYSTERS", kYellow, .03f);
        for (int k = 0; k < 14; ++k) lathe(g.fine(f.at, S::Plaster), f.p(-2.5f + .38f * (float)k, 1.75f, -.72f), { { .05f, 0 }, { .05f, .2f },
            { .018f, .28f }, { 0, .36f } }, k % 3 ? kParkGreen * 3 : kOak, 6);
        f.box(g.fine(f.at, S::Wood), 0, 1.7f, -.7f, 2.8f, .025f, .14f, kOak);
        append(g.small.at(f.at), anybody(Pose::Hold, 4242), nykit::pose(f.p(.4f, 0, .2f), 0));
        roomLamp(g.d, f.p(0, 2.6f, .2f), kWarm, 60, 6);
        solidAt(g.d, f, 0, 1.4f, -.9f, 3, 1.4f, .1f, Surface::Metal); solidAt(g.d, f, 0, .57f, 1.05f, 3, .57f, .3f, Surface::Wood);
        for (float s : { -1.0f, 1.0f }) solidAt(g.d, f, s * 2.95f, 1.4f, 0, .07f, 1.4f, .95f, Surface::Metal);
        place(g.d, NyUse::Shop, f.p(0, 0, 2), "Oyster bar on the pier", PI, 3);
        for (int k = 0; k < 6; ++k) { const Vec3 p = f.p(-2.4f + .95f * (float)k, 0, 1.75f);
            lathe(g.fine(p, S::Metal), p, { { .17f, 0 }, { .03f, .03f }, { .03f, .68f }, { .17f, .7f }, { .17f, .75f }, { 0, .75f } }, kStainless,
            9); if (k % 3 == 0) sitter(g, p + kUp * .76f, PI, 80u + (uint32_t)k); }
        for (int k = 0; k < 6; ++k) { const Vec3 p(x0 + 6 + 6.5f * (float)k, y, z + (k & 1 ? 3.8f : 2.0f)); table(g, p, true, seedAt(p.x, p.z));
            if (k & 1) parasol(g.of(p, S::Moulded), p, 1.7f, 2.6f, kRed, kWhite); }
        for (float x = x0 + 4; x < x1 - 4; x += 8) { const Vec3 a(x, y + 3.3f, z - half + .45f), b(x + 8, y + 3.3f, z + half - .4f);
            for (int k = 0; k < 7; ++k) ball(g.fine(a, S::Plaster),
            lerp(a, b, ((float)k + .5f) / 7) - kUp * (.5f * std::sin(PI * ((float)k + .5f) / 7)), Vec3(.05f, .07f, .05f), kWarm * .8f, 3, 5);
            beam(g.fine(b, S::Enamel), b - kUp * 3.3f, b, .03f, kBlack); }
    } else if (i == 2) {
        // Grass over the water: beds edged in oak, birches of iron-grey, a path that winds.
        for (int k = 0; k < 4; ++k) {
            const float s = k & 1 ? 1.0f : -1.0f, cx = x0 + 8 + 11.0f * (float)k;
            const Vec3 b(cx, y, z + s * 2.9f);
            box(g.of(b, S::Wood), b + kUp * .22f, Vec3(4.4f, .22f, 2.6f), kOak * .8f);
            box(g.of(b, S::Grass), b + kUp * .45f, Vec3(4.25f, .03f, 2.45f), kTurf * .7f);
            g.d.solid(b + kUp * .24f, Vec3(4.4f, .24f, 2.6f), Surface::Grass);
            for (float o : { -2.4f, 2.0f }) { NyTree t{ b + Vec3(o, .45f, .3f * o), 6.5f + .5f * (float)k, 1.9f, 40 + k * 7 };
                g.d.trees.push_back(t); }
            uint32_t q = seedAt(cx, z);
            for (int n = 0; n < 22; ++n) { const Vec3 p = b + Vec3(pick(q, -4, 4), .48f, pick(q, -2.2f, 2.2f));
                tuft(g.fine(p, S::Grass), p, pick(q, .3f, .8f), .14f, n % 3 ? kReed : kLeaf, q, 4); }
            sitter(g, b + Vec3(.6f, .47f, -s * 2.45f), s > 0 ? PI : 0, seedAt(cx, 3));
        }
    } else {
        const Side f(mid, Vec3(0, 0, 1));                                       // a table to clean the catch, with a tap
        f.box(g.fine(mid, S::Metal), 0, .9f, 0, 1.8f, .04f, .45f, kStainless); for (float r : { -1.6f, 1.6f }) f.box(g.fine(mid, S::Metal), r, .44f,
            0, .06f, .44f, .35f, kStainless * .7f);
        solidAt(g.d, f, 0, .47f, 0, 1.8f, .47f, .45f, Surface::Metal);
        for (int k = 0; k < 3; ++k) { const Vec3 p = f.p(-1.2f + .55f * (float)k, .97f, .05f); ball(g.fine(p, S::Metal), p, Vec3(.24f, .035f, .07f),
            kStainless * .9f, 4, 7); tri(g.fine(p, S::Metal), kUp, p + Vec3(.2f, .01f, 0), p + Vec3(.36f, .01f, .08f), p + Vec3(.36f, .01f, -.08f),
            kStainless * .7f); }
        text(g.fine(mid, S::Enamel), f.p(0, .6f, .46f), f.out, .18f, "MIND THE GULLS", kRed);
        for (int k = 0; k < 7; ++k) { const float s = k & 1 ? 1.0f : -1.0f; const Vec3 p(x0 + 5 + 6.0f * (float)k, y, z + s * (half - .62f));
            angler(g, p, s > 0 ? 0 : PI, seedAt(p.x, p.z)); }
        for (int k = 0; k < 4; ++k) { const Vec3 p(x0 + 9 + 11.0f * (float)k, y, z); bench(g.d, g.small.at(p), p, k & 1 ? 0 : PI, kOak, kIron); }
        const Vec3 h(x0 + 2.6f, y, z + 2.6f);                                   // a hut, a light on it for boats
        box(g.of(h, S::SignBoard), h + kUp * 1.25f, Vec3(1.1f, 1.25f, 1.1f), kWhite); hip(g.of(h, S::SignBoard), h + kUp * 2.5f, 1.1f, 1.1f, .9f, .2f,
            kRed * .8f); rod(g.of(h, S::Enamel), h + kUp * 3.3f, h + kUp * 5.2f, .05f, .05f, kWhite, 6); lathe(g.posts.at(h).glow, h + kUp * 5.2f,
            { { .14f, 0 }, { .14f, .3f }, { 0, .42f } }, kRed * 1.2f, 8);
        g.d.solid(h + kUp * 1.25f, Vec3(1.1f, 1.25f, 1.1f), Surface::Wood); g.d.lamps.push_back({ h + kUp * 5.4f, Vec3(1, .2f, .12f), 150, 14, 85,
            20 });
    }
}

// The ferry: a pontoon that rides the tide, a bridge to it, a shelter with the hours.
void ferry(Grounds& g) {
    const float z = kFerryZ, x0 = 1863, x1 = 1881, y = .20f;
    Mesh& m = g.far_(Vec3(1872, 0, z), S::Metal);
    box(m, Vec3(.5f * (x0 + x1), -.2f, z), Vec3(.5f * (x1 - x0), .45f, 6), kBlue * 1.1f);
    mat(m, x0 + .1f, z - 5.9f, x1 - .1f, z + 5.9f, y + .012f, kConcrete);
    for (float s : { -1.0f, 1.0f }) mat(m, x0 + .3f, z + s * 5.6f - .1f, x1 - .3f, z + s * 5.6f + .1f, y + .024f, kYellow);
    g.d.solid(Vec3(.5f * (x0 + x1), -.2f, z), Vec3(.5f * (x1 - x0), .45f, 6), Surface::Metal);
    for (float x : { x0 + 1, x1 - 1 }) for (float s : { -1.0f, 1.0f }) { const Vec3 p(x, 0, z + s * 6.5f); rod(m, p - kUp * 2.2f, p + kUp * 3.6f,
        .32f, .32f, kSteel, 10); lathe(m, p + kUp * 3.6f, { { .34f, 0 }, { 0, .5f } }, kWhite, 10); }
    deck(g, x1 - .1f, kEdge + .3f, z, 1.6f, y, 5);
    for (float s : { -1.0f, 1.0f }) { guard(g, Vec3(x1, y, z + s * 1.5f), Vec3(kEdge + .2f, y, z + s * 1.5f), kSteel);
        guard(g, Vec3(x1 - .2f, y, z + s * 1.7f), Vec3(x1 - .2f, y, z + s * 5.8f), kSteel); lattice(m, Vec3(x1, y + .5f, z + s * 1.75f),
        Vec3(kEdge, y + .5f, z + s * 1.75f), kUp * .5f, 9, .05f, kSteel); }
    guard(g, Vec3(x0 + .2f, y, z + 5.8f), Vec3(x1 - .2f, y, z + 5.8f), kSteel); guard(g, Vec3(x0 + .2f, y, z - 5.8f), Vec3(x1 - .2f, y, z - 5.8f),
        kSteel);
    const Side f(Vec3(1874, y, z + 3.4f), Vec3(0, 0, -1));                      // glass against the wind
    for (float r : { -3.4f, 0.0f, 3.4f }) f.box(m, r, 1.3f, -1.4f, .05f, 1.3f, .05f, kSteel);
    f.box(m, 0, 2.7f, -.4f, 3.8f, .08f, 1.5f, kWhite);
    f.box(g.posts.at(f.at).glass, 0, 1.4f, -1.4f, 3.35f, 1.0f, .02f, Vec3(.30f, .40f, .42f));
    solidAt(g.d, f, 0, 1.3f, -1.4f, 3.5f, 1.3f, .07f, Surface::Glass);
    f.box(m, 0, 2.95f, 1.0f, 2.6f, .25f, .04f, kBlue * 1.3f); text(m, f.p(0, 2.82f, 1.05f), f.out, .28f, "GANTRY POINT", kWhite);
    for (float r : { -1.6f, 1.6f }) { const Vec3 p = f.p(r, 0, -.7f); bench(g.d, g.small.at(p), p, PI, kOak, kSteel);
        sitter(g, p + Vec3(.4f, .46f, 0), PI, 300u + (uint32_t)(r > 0) * 7u); }
    for (int k = 0; k < 3; ++k) { const Vec3 p(1866.5f + 1.1f * (float)k, y, z - 1.0f);
        append(g.small.at(p), anybody(Pose::Stand, 611u + (uint32_t)k * 31u), nykit::pose(p, -HALF_PI + .3f * (float)k)); }
    place(g.d, NyUse::Look, Vec3(1868, y, z + .6f), "Ferry: next boat in a while", -HALF_PI);
    // On the promenade: a portal, tickets.
    const Side q(Vec3(1903.4f, 0, z), Vec3(1, 0, 0));
    for (float r : { -2.6f, 2.6f }) { q.box(m, r, 1.9f, 0, .14f, 1.9f, .14f, kSteel); solidAt(g.d, q, r, 1.9f, 0, .14f, 1.9f, .14f, Surface::Metal); }
    q.box(m, 0, 3.6f, 0, 2.9f, .34f, .12f, kBlue * 1.3f); text(m, q.p(0, 3.42f, .13f), q.out, .42f, "FERRY", kWhite);
    text(m, q.p(0, 3.42f, -.13f), -q.out, .42f, "FERRY", kWhite);
    for (float r : { 3.6f, 4.5f }) { q.box(g.fine(q.at, S::Metal), r, .8f, 0, .3f, .8f, .25f, kBlue * 1.2f); q.sheet(g.small.at(q.at).glow, r - .2f,
        r + .2f, 1.0f, 1.35f, .26f, Vec3(.30f, .46f, .56f)); solidAt(g.d, q, r, .8f, 0, .3f, .8f, .25f, Surface::Metal); }
    g.hold(1903.4f, z, 1, 6);
    g.d.labels.push_back({ "Ferry landing", Vec3(1880, 0, z), 2 });
}

// Stone seats down to nothing in particular: people come and sit, and look west.
void seats(Grounds& g) {
    const float z = 1530, half = 11;
    Mesh& m = g.far_(Vec3(1925, 0, z), S::Stone);
    for (int k = 0; k < 4; ++k) {
        const float x0 = 1919.0f + 1.5f * (float)k, x1 = 1931, y = .42f * (float)(k + 1);
        const size_t first = m.verts.size();
        for (float s : { -1.0f, 1.0f }) { box(m, Vec3(.5f * (x0 + x1) + .002f * (float)k, .5f * y, z + s * (.5f * half + .7f)),
            Vec3(.5f * (x1 - x0) - .002f * (float)k, .5f * y, .5f * half - .7f - .003f * (float)k), kGranite * (k & 1 ? 1.12f : 1.0f));
            g.d.solid(Vec3(.5f * (x0 + x1), .5f * y, z + s * (.5f * half + .7f)), Vec3(.5f * (x1 - x0), .5f * y, .5f * half - .7f), Surface::Stone); }
        nyFinish(m, first, NyFinish::Ashlar);
        for (int i = 0; i < 3; ++i) { uint32_t s = seedAt((float)k, (float)i, 71); const Vec3 p(x0 + .35f, y, z + (i & 1 ? 1.0f : -1.0f) * pick(s, 2,
            half - 1)); if (rnd(s) < .75f) sitter(g, p, -HALF_PI, s); }
    }
    stairs(g.d, m, Vec3(1918.4f, 0, z), Vec3(1, 0, 0), 2.79f, 1.68f, 5.4f, 9, kGranite * 1.2f, 0);
    g.d.solid(Vec3(1927.4f, .84f, z), Vec3(3.6f, .84f, 1.4f), Surface::Stone); box(m, Vec3(1927.4f, .836f, z), Vec3(3.6f, .836f, 1.39f),
        kGranite * 1.15f);
    guard(g, Vec3(1930.8f, 1.68f, z - half), Vec3(1930.8f, 1.68f, z + half));
    for (float s : { -5.0f, 5.0f }) {                                           // telescopes for a coin
        const Vec3 p(1929.6f, 1.68f, z + s);
        lathe(g.fine(p, S::Metal), p, { { .2f, 0 }, { .07f, .1f }, { .07f, 1.1f }, { .12f, 1.15f }, { 0, 1.15f } }, kStainless, 9);
        rod(g.fine(p, S::Metal), p + Vec3(.25f, 1.35f, 0), p + Vec3(-.35f, 1.30f, 0), .10f, .14f, kStainless, 10);
        g.d.solid(p + kUp * .7f, Vec3(.14f, .7f, .14f), Surface::Metal);
        place(g.d, NyUse::Look, p + Vec3(.6f, 0, 0), "Telescope: one coin", -HALF_PI);
    }
    g.hold(1925, z, 7, half + 1);
}

void promenade(Grounds& g) {
    // The rail along the wall, open where one can go out.
    std::vector<std::pair<float, float>> gap = { { 948.0f, 968.0f }, { kFerryZ - 1.55f, kFerryZ + 1.55f }, { 1385 - 3.6f, 1385 + 3.6f },
        { 1425 - 3.6f, 1425 + 3.6f } };
    for (int i = 0; i < 4; ++i) gap.push_back({ kPierZ[i] - (i == 3 ? 5.0f : 7.0f), kPierZ[i] + (i == 3 ? 5.0f : 7.0f) });
    std::sort(gap.begin(), gap.end());
    float z = kGantry.z0 + .5f;
    for (const auto& q : gap) { guard(g, Vec3(kRailX, 0, z), Vec3(kRailX, 0, q.first)); z = q.second; }
    guard(g, Vec3(kRailX, 0, z), Vec3(kRailX, 0, kGantry.z1 - .5f));
    // the old bridges are to look at
    for (int k = 0; k < 2; ++k) guard(g, Vec3(kRailX + .4f, 0, 1385 + 40.0f * (float)k - 3.6f),
        Vec3(kRailX + .4f, 0, 1385 + 40.0f * (float)k + 3.6f), kRed * .6f);
    auto clear = [&](float at, float m) { for (const auto& q : gap) if (at > q.first - m && at < q.second + m) return false; return true; };
    for (float at = 938; at < 1975; at += 24) { const Vec3 p(1914.6f, 0, at); if (g.taken(p, .4f)) continue; lampPost(g.d, g.posts.at(p), p, 4.4f,
        kBlack, Vec3(1, .82f, .58f), 210); }
    int n = 0;
    for (float at = 944; at < 1972; at += 9, ++n) {
        if (at > 1224 && at < 1256) continue;                                   // the bridge has that
        const Vec3 p(1912.4f, 0, at);
        uint32_t s = seedAt(p.x, at);
        if (n % 3 == 1 || g.taken(p, 1)) continue;
        if (n % 3) { bench(g.d, g.small.at(p), p, -HALF_PI, kOak, kIron); if (rnd(s) < .55f) sitter(g, p + Vec3(0, .46f, pick(s, -.5f, .5f)),
            -HALF_PI, s); continue; }
        // Planters of old hull plate, grasses that hiss in the wind.
        box(g.of(p, S::Metal), p + kUp * .3f, Vec3(.6f, .3f, 1.9f), kRust); box(g.fine(p, S::Grass), p + kUp * .59f, Vec3(.54f, .03f, 1.84f),
            Vec3(.26f, .20f, .13f));
        g.d.solid(p + kUp * .3f, Vec3(.6f, .3f, 1.9f), Surface::Metal);
        for (int k = 0; k < 9; ++k) { const Vec3 o = p + Vec3(pick(s, -.35f, .35f), .6f, pick(s, -1.6f, 1.6f));
            tuft(g.fine(o, S::Grass), o, pick(s, .6f, 1.2f), .12f, k & 1 ? kReed : kLeaf, s, 4); }
    }
    // Those who lean on the rail.
    for (float at = 951; at < 1970; at += 21) { uint32_t s = seedAt(1901.2f, at); const float zz = at + pick(s, -5, 5);
        if (!clear(zz, 1) || rnd(s) < .35f) continue; append(g.small.at(Vec3(1901.1f, 0, zz)), anybody(rnd(s) < .5f ? Pose::Hold : Pose::Reach, s),
        nykit::pose(Vec3(1901.1f, 0, zz), -HALF_PI)); }
    // Bollards that ships were once tied to.
    for (float at = 975; at < 1970; at += 31) if (clear(at, 2)) { const Vec3 p(1902.2f, 0, at);
        lathe(g.of(p, S::Enamel), p, { { .26f, 0 }, { .17f, .12f }, { .15f, .42f }, { .27f, .5f }, { .27f, .58f }, { 0, .64f } }, kBlack, 10);
        g.d.solid(p + kUp * .32f, Vec3(.2f, .32f, .2f), Surface::Metal); }
}
}
} // namespace qpark

void riverside(const Here& h, NyDetail& out) {
    using namespace qpark;
    Grounds g(out, 170);
    for (const auto& b : h.city.decks().bents()) if (b.top.x > 1890 && b.top.x < 1985) g.hold(b.top.x, b.top.z, 2 + std::fabs(b.right.x) * b.half,
        2 + std::fabs(b.right.z) * b.half);
    for (float z : { 1491.0f, 1509.0f }) g.hold(1940, z, 3.2f, 3.6f);
    gantry(g, 1385, "POINT", "GANTRY");
    gantry(g, 1425, "GANTRY", "POINT");
    gardenCar(g, 1941, 1385 + 1.75f, kRust * 1.4f);
    gardenCar(g, 1934, 1425 - 1.75f, kSteel);
    for (int i = 0; i < 4; ++i) pier(g, i);
    ferry(g);
    seats(g);
    kayaks(g); beach(g); scriptSign(g); tugPlay(g); dogRun(g); allotments(g); lawns(g);
    promenade(g);
    // A row along the street, groves where nothing else is.
    for (float z = 936; z < 1976; z += 9.5f) if (z < 1224 || z > 1256) { uint32_t s = seedAt(1964, z); g.tree(Vec3(1964.5f, 0, z), pick(s, 7, 10),
        pick(s, 2.4f, 3.3f)); }
    for (int i = 0; i < 6; ++i) { static const NyRect r[6] = { { 1942, 1584, 1957, 1637 }, { 1922, 1436, 1957, 1484 }, { 1938, 1692, 1957, 1737 },
        { 1920, 1770, 1956, 1842 }, { 1920, 1884, 1956, 1964 }, { 1922, 1342, 1956, 1376 } }; g.grove(r[i], 6.5f, .62f, 26, 5u + (uint32_t)i); }
    for (int i = 0; i < 46; ++i) {                                              // the lawns on a warm day
        uint32_t s = seedAt((float)i, 12, 97);
        const Vec3 p(pick(s, 1922, 1957), .02f, pick(s, 1344, 1966));
        if (g.taken(p, 2) || g.toTree(p) < 1.6f || std::fabs(p.z - 1570) < 14 || std::fabs(p.z - 1750) < 14) continue;
        blanket(g, p, s);
        g.hold(p.x, p.z, 2, 2);
    }
    g.d.labels.push_back({ "Gantry Point", Vec3(1920, 0, 1405), 3 });
    place(out, NyUse::Look, Vec3(1911, 0, 1405), "The gantries: freight cars crossed here by barge", -HALF_PI);
}
}} // namespace pm::queenspart
