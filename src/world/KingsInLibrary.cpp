// KingsInLibrary.cpp - the Ropewalk branch library: a double-height reading room with an
// iron gallery along one side, a children's corner built as a boat, newspapers on sticks,
// a listening room, a workroom that mends spines, and upstairs the borough's own papers.
#include "KingsInKit.h"
#include <cmath>

namespace pm { namespace kingsin {
namespace {
void stack(House& w, float u, float v0, float v1, float y, const Vec3& wood, const char* sign) {
    // A free-standing case, books on both sides, its subject on a card at the end.
    const float half = .5f * (v1 - v0), v = .5f * (v0 + v1);
    for (float s : { -1.0f, 1.0f }) {
        const Face f = w.free(u + .02f * s, v, s < 0 ? kToLeft : kToRight, y);
        books(w.h, f, -half + .05f, half - .05f, .1f, 5, .34f, .045f, wood);
    }
    w.s.solid(u - .34f, u + .34f, y, y + 1.95f, v0, v1, Surface::Wood);
    for (int e = 0; e < 2; ++e) {
        const Face f = w.free(u, e ? v1 : v0, e ? kToBack : kToFront, y);
        NyPart& q = w.thing(f);
        crate(q.of(K::Wood), f, -.35f, .35f, 0, 2.02f, 0, .04f, wood * 1.15f, kNoFoot);
        crate(q.of(K::Paper), f, -.24f, .24f, 1.45f, 1.68f, .04f, .048f, kPaper, 0);
        written(q.of(K::Moulded), f, 0, 1.52f, .085f, .42f, sign, .053f, kBlack);
    }
}
void openBook(NyPart& q, const Face& f, float x, float y, float d, float size, const Vec3& cover) {
    const Vec3 o = f.at(x, y, d);
    block(q.of(K::Plaster), o + kUp * .004f, f.r * (size * 1.05f), kUp * .004f, f.n * (size * .74f), cover);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 a = o + kUp * .012f, b = o + f.r * (s * size) + kUp * .022f;
        facing(q.of(K::Paper), kUp, a - f.n * (.68f * size), b - f.n * (.68f * size), b + f.n * (.68f * size), a + f.n * (.68f * size), kPaper);
        for (int i = 0; i < 6; ++i) {
            const float z = size * (-.52f + .2f * (float)i);
            facing(q.of(K::Plaster), kUp, a + (b - a) * .14f + f.n * z + kUp * .004f, a + (b - a) * .88f + f.n * z + kUp * .004f,
                a + (b - a) * .88f + f.n * (z + .035f * size) + kUp * .004f, a + (b - a) * .14f + f.n * (z + .035f * size) + kUp * .004f,
                kSlate * 1.5f);
        }
    }
}
void readingLamp(NyPart& q, const Vec3& o, const Vec3& r) {    // brass, with a green glass hood
    lathe(q.of(K::Bronze), o, { { .09f, 0 }, { .08f, .025f }, { .015f, .04f }, { .015f, .34f }, { 0, .35f } }, kBrass, 10);
    const Vec3 n = cross(r, kUp);
    for (int i = 0; i < 5; ++i) {
        const float a = PI * (float)i / 5.0f, b = PI * (float)(i + 1) / 5.0f;
        const Vec3 p = o + kUp * (.32f + .10f * std::sin(a)) + n * (.11f * std::cos(a)),
                   s = o + kUp * (.32f + .10f * std::sin(b)) + n * (.11f * std::cos(b));
        facing(q.glow, normalize(p + s - (o + kUp * .32f) * 2.0f), p - r * .17f, p + r * .17f, s + r * .17f, s - r * .17f, Vec3(.05f, .30f, .13f));
    }
    facing(q.glow, kUp * -1.0f, o + kUp * .33f - r * .16f - n * .10f, o + kUp * .33f + r * .16f - n * .10f, o + kUp * .33f + r * .16f + n * .10f,
        o + kUp * .33f - r * .16f + n * .10f, kWarm);
}
void cardIndex(House& w, const Face& f, float x0, int cols, const Vec3& wood) {
    NyPart& q = w.thing(f);
    const float x1 = x0 + .24f * (float)cols;
    crate(q.of(K::Wood), f, x0, x1, 0, 1.18f, 0, .46f, wood, kNoFoot);
    crate(q.of(K::Wood), f, x0 - .03f, x1 + .03f, 1.18f, 1.22f, 0, .50f, wood * 1.2f, 0);
    for (int i = 0; i < cols; ++i)
        for (int r = 0; r < 6; ++r) {
            const float a = x0 + .24f * (float)i + .012f, y = .18f + .163f * (float)r, out = (i * 5 + r * 3) % 17 == 0 ? .22f : 0;
            crate(q.of(K::Wood), f, a, a + .216f, y, y + .145f, .46f, .475f + out, wood * 1.3f, 0);
            crate(q.of(K::Paper), f, a + .05f, a + .166f, y + .07f, y + .115f, .475f + out, .480f + out, kPaper, 0);
            ball(q.of(K::Bronze), f.at(a + .108f, y + .035f, .487f + out), Vec3(.012f, .012f, .012f), kBrass, 3, 6);
        }
    solidOn(w.s, f, x0, x1, 0, 1.22f, 0, .5f);
}
}

void library(const nya::Plan& plan, NyDetail& out) {
    House w(out, plan, Place::Library);
    const float W = plan.w, c = .5f * W, up = 4.60f, hi = 8.8f, b0 = 16.8f, b1 = 23.3f;
    const Vec3 stone = kLime * 1.02f, brick(.50f, .34f, .20f), wood = kWalnut * 1.8f, trim = kBottle * 1.6f;
    const int v = w.volume({ 0, W, 0, 9.5f, .4f, 23.7f }, K::Brick, brick, .7f);
    w.base(v, K::Stone, stone * .85f, 1.1f);
    Finish room = finish(Vec3(.58f, .54f, .42f), 1.1f, wood, Ground::Tiles, Vec3(.34f, .16f, .10f), Vec3(.30f, .14f, .09f));
    room.grain = .45f;
    room.ceiling = kCream;
    room.dress.crown = .4f;
    room.dress.crownOut = .22f;
    Finish kids = finish(Vec3(.30f, .50f, .54f), .9f, kYellow * .8f, Ground::Carpet, Vec3(.10f, .22f, .34f), Vec3(.09f, .20f, .31f));
    kids.dress.crown = .08f;
    kids.dress.crownOut = .05f;
    Finish news = finish(kSage * 1.45f, 1.0f, wood, Ground::Boards, kOak * 1.2f, kOak);
    news.dress.crown = .1f;
    news.dress.crownOut = .07f;
    Finish work = finish(kCream, 1.1f, kMint * .7f, Ground::Tiles, Vec3(.32f, .30f, .26f), Vec3(.28f, .26f, .23f));
    work.grain = .4f;
    work.dress.crown = 0;
    const int lobby = w.space({ 10.2f, 16.2f, kFoot, 4.2f, .75f, 6.0f }, room, "The Ropewalk branch library", .2f, .55f);
    const int child = w.space({ .35f, 9.9f, kFoot, 4.2f, .75f, 6.0f }, kids, "The children's corner", .22f, .75f);
    const int paper = w.space({ 16.5f, W - .35f, kFoot, 4.2f, .75f, 6.0f }, news, "Newspapers and arguments", .2f, .7f);
    const int hall = w.space({ .35f, W - .35f, kFoot, hi, 6.3f, 16.5f }, room, "The reading room", .24f, .8f);
    const int mend = w.space({ .35f, 9.9f, kFoot, 4.2f, b0, b1 }, work, "The mending room", .2f, .65f);
    const int stairs = w.space({ 10.2f, 16.2f, kFoot, 4.2f, b0, b1 }, room, "The library stair", .2f, .6f);
    const int ears = w.space({ 16.5f, W - .35f, kFoot, 4.2f, b0, b1 }, news, "The listening room", .18f, .9f);
    const int maps = w.space({ .35f, W - .35f, up, hi, b0, b1 }, news, "The Kings collection", .2f, .75f);
    const int talk = w.space({ .35f, W - .35f, up, hi, .75f, 6.0f }, news, "The long room", .2f, .7f);
    const Box3 well{ 10.4f, 13.2f, 4.2f, up, b0 + .1f, b1 - .1f };
    w.at(stairs).above.push_back(well);
    w.at(maps).holes.push_back(well);
    w.carve(well);
    w.door(lobby, 0, c - 1.2f, c + 1.2f, 2.8f, stone, .18f);
    w.door(lobby, 2, c - 1.3f, c + 1.3f, 2.8f, wood, .14f);
    w.door(lobby, 1, 3.0f, 4.4f, 2.4f, wood);
    w.door(lobby, 3, 3.0f, 4.4f, 2.4f, wood);
    w.door(hall, 2, 14.0f, 15.6f, 2.4f, wood);
    w.door(hall, 2, 5.0f, 6.2f, 2.2f, wood);
    w.door(hall, 2, 19.2f, 20.6f, 2.4f, wood);
    w.door(maps, 0, .75f, 1.95f, 2.2f, wood);
    w.door(talk, 2, .75f, 1.95f, 2.2f, wood);
    for (int i = 0; i < 2; ++i) {
        w.glass(child, 0, 1.4f + 4.2f * (float)i, 4.6f + 4.2f * (float)i, .95f, 3.5f, 4, 3, trim);
        w.glass(paper, 0, 17.6f + 4.2f * (float)i, 20.8f + 4.2f * (float)i, .95f, 3.5f, 4, 3, trim);
    }
    for (int i = 0; i < 5; ++i) w.glass(talk, 0, 1.5f + 5.0f * (float)i, 4.7f + 5.0f * (float)i, up + .9f, hi - .5f, 4, 3, trim);
    for (int i = 0; i < 3; ++i) w.glass(hall, 1, 7.2f + 3.2f * (float)i, 9.4f + 3.2f * (float)i, 4.2f, 8.1f, 3, 5, trim);
    w.raise();
    // ---- the front: pilasters, a frieze, a pair of owls by the door, steps nobody needs
    const Face f = w.outer(v, 0);
    NyPart& q = w.h.shells.at(f.at(c, 0, 0));
    for (int i = 0; i < 6; ++i) {
        const float x = .55f + (W - 1.1f) * (float)i / 5.0f;
        pilasterOn(w, f, x, .42f, 1.1f, 8.55f, .16f, stone);
    }
    course(w, f, 0, W, 8.55f, .85f, .30f, stone);
    course(w, f, 0, W, 4.12f, .22f, .13f, stone);
    named(q.of(K::Bronze), f, c, 8.76f, .42f, 20.0f, "ROPEWALK BRANCH  PUBLIC LIBRARY", .31f, kBronze * 2.2f);
    for (float s : { -1.0f, 1.0f }) {    // an owl on a pile of three books
        const Face o = shifted(f, c + 2.35f * s, .16f);
        Mesh& m = q.of(K::Stone);
        crate(m, o, -.42f, .42f, 0, 1.0f, 0, .62f, stone * .9f, kNoFoot);
        for (int i = 0; i < 3; ++i)
            crate(m, o, -.36f + .03f * (float)i, .36f - .04f * (float)i, 1.0f + .11f * (float)i, 1.10f + .11f * (float)i, .06f,
                .56f - .03f * (float)i, stone * (i & 1 ? 1.05f : .82f), 0);
        blob(m, o.at(0, 1.66f, .31f), o.r * .22f, kUp * .34f, o.n * .20f, stone, 7, 12);
        ball(m, o.at(0, 2.02f, .33f), Vec3(.19f, .17f, .19f), stone * 1.05f, 6, 12);
        for (float e : { -1.0f, 1.0f }) {
            rod(m, o.at(.075f * e, 2.05f, .49f), o.at(.075f * e, 2.05f, .53f), .062f, .055f, stone * 1.15f, 10);
            ball(m, o.at(.075f * e, 2.05f, .535f), Vec3(.028f, .028f, .02f), kSlate, 4, 8);
            beam(m, o.at(.12f * e, 2.14f, .33f), o.at(.17f * e, 2.28f, .33f), .028f, stone);
            blob(m, o.at(.20f * e, 1.62f, .30f), o.r * .06f, kUp * .27f, o.n * .15f, stone * .85f, 5, 8);
        }
        beam(m, o.at(0, 2.02f, .50f), o.at(0, 1.96f, .55f), .02f, kGold);
        solidOn(w.s, o, -.42f, .42f, 0, 2.2f, 0, .62f, Surface::Stone);
        lantern(w.s, f, c + 1.75f * s, 2.9f, .5f, kIron);
    }
    // ---- lobby: the desk of comings and goings, a case with the smallest book in the borough
    {
        const Face k = shifted(w.wallAt(lobby, 1, 1.9f), 0, .055f);
        showcase(w, k, -.8f, .8f, 1.0f, .5f, wood, Stock::Books);
        look(w, k, 0, 1.1f, "The smallest book in Kings, under a lens");
    }
    {
        const Face k = w.wallAt(lobby, 3, 1.9f);
        board(w, k, 0, 1.0f, 1.6f, 1.1f, false);
        papers(w.thing(k).of(K::Plaster), k, 0, 1.5f, .05f, 5, 921);
        look(w, k, 0, .9f, "Notices: a choir, a cat, a landlord");
    }
    pendant(w.h, w.h.at(c, 4.2f, 3.4f), .8f, .34f, Light::Lantern, 90);
    w.person(w.free(c - 1.7f, 5.2f, kToFront, kFoot), 0, 0, Act::Stand, "stamps the dates into a coat of rain", true);
    radiator(w, w.wallAt(lobby, 1, 5.2f), -.45f, .45f);
    // ---- the reading room: long tables with green lamps, stacks, an island desk, the gallery
    const Face D = w.free(c + .4f, 9.0f, kToFront, kFoot);
    buffet(w, D, -1.7f, 1.7f, 1.02f, .62f, K::Wood, wood, kOak * 1.5f, 5);
    w.person(D, .3f, -1.05f, Act::Work, "finds it from half a title and the colour", true);
    w.person(D, -1.0f, .55f, Act::Stand, "it was blue, and about a whale");
    {
        NyPart& t = w.thing(D);
        for (int i = 0; i < 5; ++i)
            crate(t.of(K::Plaster), D, .75f + .01f * (float)i, 1.15f - .015f * (float)i, 1.02f + .045f * (float)i, 1.063f + .045f * (float)i, -.44f,
                -.16f, w.g.of(kCloths), 0);
        crate(t.of(K::Ironwork), D, -.62f, -.40f, 1.02f, 1.16f, -.40f, -.24f, kIron, 0);
        readingLamp(t, D.at(-1.35f, 1.02f, -.32f), D.r);
    }
    serve(w, D, .3f, .5f, NyUse::Work, kGuide, "Reshelve a trolley: the long way round");
    trolley(w, w.free(c + 3.2f, 9.6f, kToRight, kFoot), wood, 2);
    cardIndex(w, w.wallAt(hall, 0, 8.0f), -1.7f, 14, kOak * 1.3f);
    w.person(w.wallAt(hall, 0, 8.0f), .2f, .95f, Act::Look, "walks two fingers through the cards");
    cardIndex(w, w.wallAt(hall, 0, 18.4f), -1.7f, 14, kOak * 1.3f);
    look(w, w.wallAt(hall, 0, 18.4f), 0, .95f, "The card index. Somebody drew a cat on SEA");
    for (int t = 0; t < 2; ++t) {
        const float u = 7.6f + 9.6f * (float)t, vt = 13.0f;
        const Face T = w.free(u, vt, kToFront, kFoot);
        squareTable(w, T, 5.2f, 1.3f, kOak * 1.35f, 0);
        for (int i = 0; i < 3; ++i) readingLamp(w.thing(T), T.at(-1.7f + 1.7f * (float)i, .755f, 0), T.r);
        w.s.out.lamps.push_back({ T.at(0, 1.25f, 0), Vec3(.75f, 1.0f, .62f), 52, 6, 0, 0 });
        static const char* const who[8] = { "copies a recipe out of a chemistry book", "reads the ending first", "sleeps on the atlas",
            "learns to be a citizen by Thursday", "moves lips, laughs", "writes to a landlord with footnotes", "is only here for the warmth",
            "draws the person opposite" };
        for (int s = 0; s < 2; ++s)
            for (int i = 0; i < 4; ++i) {
                const Face k = w.free(u - 1.95f + 1.3f * (float)i, vt + (s ? 1.02f : -1.02f), s ? kToFront : kToBack, kFoot);
                chair(w.thing(k), k, Seat::Slat, kWalnut * 1.9f);
                const int n = t * 8 + s * 4 + i;
                if (n % 3 != 1) {
                    openBook(w.thing(T), T, dot(k.o - T.o, T.r), .758f, dot(k.o - T.o, T.n) * .36f, .15f, w.g.of(kCloths));
                    w.person(k, 0, 0, Act::Sit, who[(n * 3) % 8], true);
                } else if (n == 4 || n == 13) sit(w, k, 0, 0, "A place under a green lamp");
            }
    }
    static const char* const sub[4] = { "SEA", "LAW", "BIRDS", "CRIME" };
    for (int i = 0; i < 4; ++i) stack(w, 21.4f + 0 + (i % 2) * 2.3f, i < 2 ? 7.4f : 12.4f, i < 2 ? 10.8f : 15.2f, kFoot, wood, sub[i]);
    look(w, w.free(21.0f, 9.0f, kToLeft, kFoot), 0, .75f, "SEA to SHIPWRECK, two shelves");
    w.person(w.free(23.7f, 13.8f, kToLeft, kFoot), 0, .75f, Act::Look, "reads the last page standing up");
    for (int i = 0; i < 3; ++i) pendant(w.h, w.h.at(5.0f + 8.2f * (float)i, hi, 11.6f), 2.6f, .75f, Light::Rings, 170);
    {
        const Face k = w.wallAt(hall, 2, 11.6f, 4.0f);
        clockOn(w, k, 0, 2.2f, .5f);
        written(w.h.forms.at(k.o).of(K::GoldLeaf), k, 0, 1.15f, .30f, 9.5f, "READ AND TELL SOMEBODY", .03f, kGold * 1.2f);
    }
    // The gallery: a plate floor on iron columns, books to the ceiling, a ladder on wheels.
    const float g1 = 2.35f;
    Mesh& iron = w.h.form(1.2f, 11).of(K::Metal);
    w.s.box(iron, .36f, g1, up - .14f, up, 6.31f, 16.49f, trim);
    w.s.solid(.35f, g1, up - .14f, up, 6.3f, 16.5f, Surface::Metal);
    railing(w.h, w.h.at(g1 - .05f, up, 6.36f), w.h.at(g1 - .05f, up, 16.44f), 1.0f, Rail::Iron);
    for (int i = 0; i < 4; ++i) {
        const Vec3 o = w.h.at(g1 - .12f, kFoot, 6.9f + 3.05f * (float)i);
        lathe(iron, o, { { .13f, 0 }, { .13f, .14f }, { .07f, .22f }, { .06f, 3.75f }, { .13f, 4.05f }, { .16f, 4.30f }, { 0, 4.30f } }, trim * 1.2f,
            10);
        w.s.solid(g1 - .19f, g1 - .05f, kFoot, 4.4f, 6.83f + 3.05f * (float)i, 6.97f + 3.05f * (float)i, Surface::Metal);
    }
    for (int i = 0; i < 2; ++i) {
        const Face low = w.wallAt(hall, 3, 9.0f + 4.7f * (float)i), high = shifted(low, 0, 0, up - kFoot);
        books(w.h, low, -2.1f, 2.1f, .1f, 7, .36f, .045f, wood);
        solidOn(w.s, low, -2.15f, 2.15f, 0, 2.75f, 0, .36f);
        books(w.h, high, -2.1f, 2.1f, .1f, 8, .36f, .045f, wood);
        solidOn(w.s, high, -2.15f, 2.15f, 0, 3.1f, 0, .36f);
    }
    {
        const Face k = w.wallAt(hall, 3, 11.35f, up - kFoot);
        look(w, k, 0, .9f, "From the gallery: everyone's bald spots");
        NyPart& p = w.thing(k);
        for (float s : { -.19f, .19f }) beam(p.of(K::Wood), k.at(s + .9f, .06f, .62f), k.at(s + .9f, 2.7f, .39f), .022f, kOak * 1.4f);
        for (int i = 0; i < 8; ++i)
            beam(p.of(K::Wood), k.at(.71f, .32f + .31f * (float)i, .60f - .027f * (float)i),
                k.at(1.09f, .32f + .31f * (float)i, .60f - .027f * (float)i), .018f, kOak * 1.4f);
        w.person(k, -1.6f, .95f, Act::Look, "up here to be nearer poetry");
    }
    // ---- the children: a boat to read in, a rug that is an island, a whale overhead
    {
        const Face B = w.free(3.6f, 3.3f, kToRight, kFoot);
        NyPart& p = w.thing(B);
        Mesh& m = p.of(K::Wood);
        const float L = 1.75f;
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 8; ++i)
                for (int r = 0; r < 3; ++r) {
                    auto hull = [&](int k, int row) {
                        const float t = (float)k / 8.0f, z = -L + 2 * L * t,
                                    wide = .85f * std::sqrt(std::max(0.0f, 1 - t * t * t)) * (.72f + .14f * (float)row);
                        return B.at((float)s * wide, .02f + .19f * (float)row + (row == 3 ? .22f * t * t : 0), z);
                    };
                    const Vec3 col = r == 2 ? kFoam : r == 1 ? kRed : kNavy * 2.2f;
                    const Vec3 a = hull(i, r), b = hull(i + 1, r), d = hull(i + 1, r + 1), e = hull(i, r + 1);
                    const Vec3 n = B.r * (float)s;
                    if (i < 7) {
                        facing(m, n, a, b, d, e, col);
                        facing(m, n * -1.0f, a - n * .03f, b - n * .03f, d - n * .03f, e - n * .03f, kOak * 1.3f);
                    } else {
                        tri(m, n, a, b, e, col);
                        tri(m, n, b, d, e, col);
                        tri(m, n * -1.0f, a - n * .03f, b - n * .03f, e - n * .03f, kOak * 1.3f);
                        tri(m, n * -1.0f, b - n * .03f, d - n * .03f, e - n * .03f, kOak * 1.3f);
                    }
                }
        crate(m, B, -.72f, .72f, .30f, .36f, -1.0f, -.68f, kOak * 1.4f, 0);
        crate(m, B, -.72f, .72f, .30f, .36f, .15f, .47f, kOak * 1.4f, 0);
        rod(m, B.at(0, .02f, .75f), B.at(0, 2.75f, .75f), .035f, .025f, kOak * 1.5f, 8);
        for (float z : { 1.0f, -1.0f })
            tri(p.of(K::Plaster), B.r * z, B.at(0, 2.6f, .70f) + B.r * (.004f * z), B.at(0, .75f, .70f) + B.r * (.004f * z),
                B.at(0, .75f, -.95f) + B.r * (.004f * z), kPaper);
        solidOn(w.s, B, -.80f, -.62f, 0, .62f, -1.7f, 1.1f);
        solidOn(w.s, B, .62f, .80f, 0, .62f, -1.7f, 1.1f);
        solidOn(w.s, B, -.5f, .5f, 0, .75f, 1.1f, 1.72f);
        w.person(B, -.25f, -.84f, Act::Sit, "is the captain", true);
        w.person(B, .28f, .31f, Act::Sit, "has seen land", true);
    }
    rug(w, 6.0f, 8.6f, 2.3f, 5.0f, kFoot + .012f, kSage * 1.5f, kSkyBlue);
    w.person(w.free(7.3f, 4.75f, kToFront, kFoot), 0, 0, Act::Stand, "does all the voices", true);
    {
        const Face k = w.free(6.6f, 3.2f, kToBack, kFoot);
        chair(w.thing(k), k, Seat::Stool, kRed);
        w.person(k, 0, 0, Act::Sit, "corrects the wolf", true);
    }
    {
        const Vec3 o = w.h.at(6.9f, 3.25f, 3.2f);
        Mesh& m = w.h.forms.at(o).of(K::Plaster);
        blob(m, o, plan.r * 1.25f, kUp * .36f, plan.in * .42f, Vec3(.10f, .20f, .32f), 8, 14);
        blob(m, o + plan.r * -.12f - kUp * .10f, plan.r * 1.05f, kUp * .29f, plan.in * .36f, kFoam, 6, 12);
        for (float s : { -1.0f, 1.0f }) {
            blob(m, o + plan.r * 1.5f + plan.in * (.24f * s) + kUp * .14f, plan.r * .18f + plan.in * (.16f * s), kUp * .035f, plan.in * .12f,
                Vec3(.10f, .20f, .32f), 4, 8);
            beam(w.h.forms.at(o).of(K::Brushed), o + plan.r * (.7f * s) + kUp * .3f, o + plan.r * (.7f * s) + kUp * .94f, .004f, kSteel);
            ball(m, o + plan.r * -.86f + plan.in * (.31f * s) + kUp * .05f, Vec3(.03f, .03f, .03f), kBlack, 4, 7);
        }
    }
    shelving(w, w.wallAt(child, 3, 3.3f), -2.2f, 2.2f, 1.24f, .32f, 3, Stock::Books, Stock::Books, kYellow * .8f);
    shelving(w, w.wallAt(child, 2, 6.2f), -2.6f, 2.6f, 1.24f, .32f, 3, Stock::Books, Stock::Books, kRed * .9f);
    written(w.h.form(5, 5.9f).of(K::Paper), w.wallAt(child, 2, 5.0f), 0, 2.6f, .34f, 8.0f, "ONCE THERE WAS A TUGBOAT", .02f, kPaper);
    globe(w, 3.2f, 4.2f, 3.2f, .2f, 70, .5f);
    globe(w, 8.4f, 4.2f, 2.2f, .2f, 50, .5f);
    // ---- the papers: racks of sticks, armchairs, a chess table with an audience
    {
        const Face k = shifted(w.wallAt(paper, 2, 21.4f), 0, .052f);
        NyPart& p = w.thing(k);
        crate(p.of(K::Wood), k, -2.4f, 2.4f, .1f, 1.9f, 0, .04f, wood * .8f, 0);
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 6; ++i) {
                const float x = -2.0f + .8f * (float)i, y = 1.62f - .56f * (float)r;
                rod(p.of(K::Wood), k.at(x - .34f, y + .12f, .10f + .03f * (float)(2 - r)), k.at(x + .34f, y + .12f, .10f + .03f * (float)(2 - r)),
                    .014f, .014f, kOak * 1.4f, 6);
                const float d = .12f + .03f * (float)(2 - r);
                panel(p.of(K::Paper), k, x - .28f, x + .28f, y - .30f, y + .11f, d, kPaper * w.g.in(.82f, .97f));
                crate(p.of(K::Plaster), k, x - .24f, x + .24f, y + .03f, y + .075f, d, d + .004f, kSlate, 0);
                for (int l = 0; l < 4; ++l)
                    crate(p.of(K::Plaster), k, x - .24f, x - .02f, y - .02f - .05f * (float)l, y - .005f - .05f * (float)l, d, d + .004f,
                        kSteel * .8f, 0);
                crate(p.of(K::Plaster), k, x + .02f, x + .24f, y - .17f, y - .01f, d, d + .004f, kSteel * w.g.in(.4f, .8f), 0);
            }
        solidOn(w.s, k, -2.4f, 2.4f, 0, 1.9f, 0, .22f);
        look(w, k, -.6f, .85f, "Yesterday, on sticks");
        w.person(k, 1.4f, .85f, Act::Look, "reads the ferry times out loud");
    }
    {
        const Face t = w.free(19.0f, 2.6f, kToRight, kFoot);
        squareTable(w, t, .8f, .8f, kOak * 1.3f, 0);
        NyPart& p = w.thing(t);
        for (int i = 0; i < 64; ++i) {
            const int a = i % 8, b = i / 8;
            crate(p.of(K::Wood), t, -.26f + .065f * (float)a, -.195f + .065f * (float)a, .755f, .762f + .0f, -.26f + .065f * (float)b,
                -.195f + .065f * (float)b, (a + b) & 1 ? kCream : kWalnut, 0);
            if ((b < 2 || b > 5) && (i * 7) % 5 != 0)
                lathe(p.of(K::Wood), t.at(-.2275f + .065f * (float)a, .762f, -.2275f + .065f * (float)b),
                    { { .022f, 0 }, { .012f, .015f }, { .010f, .035f }, { .015f, .045f }, { 0, .06f + ((b == 0 || b == 7) ? .025f : 0) } },
                    b < 2 ? kCream * 1.1f : kBlack * 1.4f, 7);
        }
        for (float s : { -1.0f, 1.0f }) {
            const Face k = w.free(19.0f + .85f * s, 2.6f, s < 0 ? kToRight : kToLeft, kFoot);
            chair(w.thing(k), k, Seat::Slat, kWalnut * 1.8f);
            if (s < 0) w.person(k, 0, 0, Act::Sit, "has been winning since the armistice", true);
            else sit(w, k, 0, 0, "A game of chess with somebody patient");
        }
        w.person(w.free(19.0f, 3.75f, kToFront, kFoot), 0, 0, Act::Look, "would not have moved the bishop", true);
    }
    for (int i = 0; i < 2; ++i) {
        const Face k = w.free(23.0f + 1.6f * (float)i, 2.4f, kToBack, kFoot);
        chair(w.thing(k), k, Seat::Club, i ? kOxblood : kBottle * 2.0f);
        solidOn(w.s, k, -.36f, .36f, 0, .42f, -.36f, .30f);
        w.person(k, 0, .02f, Act::Sit, i ? "holds the paper up, snores behind it" : "disagrees with the crossword", true);
    }
    globe(w, 19.4f, 4.2f, 3.4f, .2f, 62, .5f);
    globe(w, 24.0f, 4.2f, 3.4f, .2f, 56, .5f);
    // ---- mending: a press, glue pots, a sewing frame, the wounded in rows
    {
        const Face k = w.wallAt(mend, 3, 20.0f);
        counterTop(w, shifted(k, 0, .72f), -2.6f, 2.6f, .92f, .72f, K::Wood, kOak, kOak * 1.5f);
        NyPart& p = w.thing(k);
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 3 + i % 2; ++j)
                crate(p.of(K::Plaster), k, 1.05f + .36f * (float)i, 1.33f + .36f * (float)i, .94f + .05f * (float)j, .985f + .05f * (float)j, .14f,
                    .40f, w.g.of(kCloths), 0);
        crate(p.of(K::Ironwork), k, -2.3f, -1.6f, .92f, 1.0f, .12f, .62f, kIron, 0);
        for (float x : { -2.24f, -1.70f }) crate(p.of(K::Ironwork), k, x, x + .04f, 1.0f, 1.62f, .33f, .41f, kIron, 0);
        crate(p.of(K::Ironwork), k, -2.24f, -1.66f, 1.62f, 1.70f, .31f, .43f, kIron, 0);
        rod(p.of(K::Brushed), k.at(-1.95f, 1.22f, .37f), k.at(-1.95f, 1.92f, .37f), .025f, .025f, kSteel, 8);
        beam(p.of(K::Brushed), k.at(-2.25f, 1.92f, .37f), k.at(-1.65f, 1.92f, .37f), .018f, kSteel);
        crate(p.of(K::Ironwork), k, -2.18f, -1.72f, 1.14f, 1.22f, .18f, .56f, kIron * 1.3f, 0);
        crate(p.of(K::Hide), k, -2.12f, -1.78f, 1.0f, 1.14f, .2f, .5f, kOxblood, 0);
        for (int i = 0; i < 3; ++i) {
            lathe(p.of(K::Metal), k.at(-1.1f + .24f * (float)i, .92f, .30f), { { .07f, 0 }, { .075f, .11f }, { .065f, .11f }, { 0, .03f } }, kCopper,
                10);
            rod(p.of(K::Wood), k.at(-1.1f + .24f * (float)i, .95f, .30f), k.at(-1.04f + .24f * (float)i, 1.2f, .33f), .008f, .008f, kOak, 5);
        }
        openBook(p, k, .35f, .925f, .4f, .2f, kNavy);
        w.person(k, .3f, 1.12f, Act::Work, "sews the spine back into a dictionary");
        serve(w, k, -1.3f, 1.1f, NyUse::Work, kParcels, "Carry mended books to the ward");
    }
    shelving(w, w.wallAt(mend, 2, 5.0f), -3.6f, 3.6f, 2.2f, .36f, 5, Stock::Books, Stock::Books, kPine * .8f);
    sinkUnit(w, w.wallAt(mend, 1, 21.0f), -.6f, .6f, kMint * .8f);
    dish(w, 2.6f, 4.2f, 20.0f, 80, kBottle, .9f);
    dish(w, 7.0f, 4.2f, 20.0f, 60, kBottle, .9f);
    parcels(w, w.wallAt(mend, 0, 8.4f), -.2f, .9f, .7f, 1.1f, 77);
    squareTable(w, w.free(6.6f, 19.8f, kToFront, kFoot), 2.0f, 1.0f, kOak * 1.3f, 0);
    {
        const Face k = w.free(6.6f, 20.7f, kToFront, kFoot);
        chair(w.thing(k), k, Seat::Stool, kWalnut * 1.7f);
        w.person(k, 0, 0, Act::Sit, "rubs out two generations of moustaches", true);
    }
    // ---- listening: booths with a turntable and headphones each
    for (int i = 0; i < 4; ++i) {
        const float u = 17.7f + 2.05f * (float)i;
        if (i == 3) continue;
        const Face k = w.wallAt(ears, 2, u);
        NyPart& p = w.thing(k);
        for (float s : { -.95f, .95f }) {
            crate(p.of(K::Wood), k, s - .03f, s + .03f, 0, 1.9f, 0, 1.25f, wood, kNoFoot);
            solidOn(w.s, k, s - .03f, s + .03f, 0, 1.9f, 0, 1.25f);
        }
        crate(p.of(K::Wood), k, -.92f, .92f, .70f, .75f, 0, .62f, kOak * 1.4f, 0);
        solidOn(w.s, k, -.92f, .92f, .60f, .78f, 0, .62f);
        for (int j = 0; j < 7; ++j)
            for (int r = 0; r < 3; ++r)
                crate(p.of(K::Plaster), k, -.86f + .25f * (float)j, -.64f + .25f * (float)j, 1.05f + .24f * (float)r, 1.26f + .24f * (float)r, .0f,
                    .035f, (j + r) & 1 ? kSage : kSage * 1.3f, 0);
        crate(p.of(K::Varnished), k, -.30f, .14f, .75f, .86f, .10f, .50f, kWalnut * 1.4f, 0);
        rod(p.of(K::Brushed), k.at(-.10f, .86f, .30f), k.at(-.10f, .872f, .30f), .155f, .155f, kSteel, 16);
        w.moves(Mv::Record, shifted(k, -.10f, .30f, .874f), .145f, .4f * (float)i);
        beam(p.of(K::Chrome), k.at(.09f, .92f, .16f), k.at(-.03f, .89f, .34f), .008f, kChrome);
        for (float s : { -.09f, .09f }) rod(p.of(K::Moulded), k.at(.52f + s, .80f, .30f), k.at(.52f + s * .7f, .80f, .30f), .045f, .045f, kBlack, 10);
        for (int j = 0; j < 6; ++j) {
            const float a = PI * (float)j / 6.0f, b = PI * (float)(j + 1) / 6.0f;
            beam(p.of(K::Metal), k.at(.52f + .09f * std::cos(a), .80f + .12f * std::sin(a), .30f),
                k.at(.52f + .09f * std::cos(b), .80f + .12f * std::sin(b), .30f), .008f, kSteel);
        }
        const Face s = turnedBack(shifted(k, 0, 1.0f));
        chair(w.thing(s), s, Seat::Shell, kMustard);
        if (i == 1) sit(w, s, 0, 0, "Side two, with headphones");
        else w.person(s, 0, 0, Act::Sit, i ? "conducts with a pencil" : "learns Portuguese, too loudly", true);
    }
    shelving(w, w.wallAt(ears, 1, 19.4f), -2.2f, 2.2f, 2.0f, .36f, 5, Stock::Books, Stock::Books, wood);
    rug(w, 17.6f, 23.0f, 17.6f, 20.6f, kFoot + .012f, kOxblood, kMustard);
    globe(w, 20.4f, 4.2f, 19.6f, .22f, 70, .5f);
    {
        const Face k = w.wallAt(ears, 3, 19.0f);
        pictures(w, k, -1.6f, 1.6f, 1.5f, 7, 933);
        radiator(w, w.wallAt(ears, 0, 17.8f), -.6f, .6f);
    }
    // ---- the stair, and upstairs the borough's memory: map drawers, a model of the bridge, the long room
    w.dogleg({ well.u0, well.u1, 0, 0, well.v0, well.v1 }, kFoot, up, kMarble * .9f, kMarble * .7f, Rail::Iron);
    globe(w, 15.0f, 4.2f, 20.0f, .2f, 60, .5f);
    painting(w.h, w.wallAt(stairs, 1, 20.0f), 0, 1.3f, 1.8f, 1.3f, Picture::Harbour, kGold);
    for (float u : { well.u0 - .05f, well.u1 + .05f }) railing(w.h, w.h.at(u, up, well.v0 + 1.35f), w.h.at(u, up, b1 - .05f), 1.0f, Rail::Iron);
    {
        const Face k = w.wallAt(maps, 1, 20.0f);
        NyPart& p = w.thing(k);
        for (int j = 0; j < 2; ++j) {
            const float x = -1.9f + 1.95f * (float)j;
            crate(p.of(K::Wood), k, x, x + 1.85f, 0, 1.0f, 0, 1.0f, wood, kNoFoot);
            for (int i = 0; i < 9; ++i) {
                crate(p.of(K::Wood), k, x + .03f, x + 1.82f, .10f + .098f * (float)i, .185f + .098f * (float)i, 1.0f, 1.014f, wood * 1.3f, 0);
                for (float s : { .45f, 1.4f })
                    crate(p.of(K::Bronze), k, x + s - .06f, x + s + .06f, .125f + .098f * (float)i, .15f + .098f * (float)i, 1.014f, 1.03f, kBrass, 0);
            }
        }
        solidOn(w.s, k, -1.9f, 1.9f, 0, 1.0f, 0, 1.03f);
        painting(w.h, k, 0, 1.25f, 2.6f, 1.7f, Picture::Chart, kWalnut);
        look(w, k, 0, 1.5f, "Kings in 1868: farms, a rope walk, one road");
        w.person(k, 1.3f, 1.5f, Act::Look, "finds the house, and the pond under it");
    }
    {
        const Face t = w.free(18.6f, 20.4f, kToFront, up);
        NyPart& p = w.thing(t);
        squareTable(w, t, 4.4f, 1.1f, kOak * 1.2f, 0);
        Mesh& m = p.of(K::Metal);    // the bridge, to scale, with a drawing on each side
        crate(p.of(K::Plaster), t, -2.1f, 2.1f, .755f, .765f, -.45f, .45f, Vec3(.10f, .22f, .30f), 0);
        crate(m, t, -2.05f, 2.05f, .90f, .92f, -.10f, .10f, kSteel, 0);
        auto cable = [&](float x) {
            const float a = std::abs(x);
            return a < 1.1f ? .95f + .42f * a * a / 1.21f : 1.37f - .43f * (a - 1.1f) / .95f;
        };
        for (float s : { -1.1f, 1.1f }) {
            for (float z : { -.10f, .06f }) crate(p.of(K::Stone), t, s - .06f, s + .06f, .765f, 1.40f, z, z + .04f, kLimeDark, 0);
            crate(p.of(K::Stone), t, s - .07f, s + .07f, 1.28f, 1.42f, -.12f, .12f, kLimeDark * 1.1f, 0);
        }
        for (float z : { -.095f, .095f })
            for (int i = 0; i < 40; ++i) {
                const float a = -2.05f + 4.1f * (float)i / 40.0f, b = -2.05f + 4.1f * (float)(i + 1) / 40.0f;
                beam(m, t.at(a, cable(a), z), t.at(b, cable(b), z), .004f, kSteel * 1.2f);
                if (i % 2) beam(m, t.at(a, .92f, z), t.at(a, cable(a), z), .002f, kSteel);
            }
        look(w, t, 0, 1.0f, "The bridge in tin: nine winters' work");
    }
    for (int i = 0; i < 2; ++i) stack(w, 3.4f + 2.6f * (float)i, 18.4f, 22.0f, up, wood, i ? "SHIPS" : "STREETS");
    dish(w, 4.7f, hi, 20.2f, 90, kBottle, 1.2f);
    dish(w, 18.6f, hi, 20.4f, 120, kBottle, 1.2f);
    w.person(w.free(8.4f, 20.0f, kToLeft, up), 0, .7f, Act::Look, "traces a great-grandmother");
    lampOn(w, w.free(15.6f, 22.7f, kToFront, up), 46, kCream);
    {
        const Face k = w.free(14.6f, 22.4f, kToFront, up);
        chair(w.thing(k), k, Seat::Club, kOxblood);
        solidOn(w.s, k, -.36f, .36f, 0, .42f, -.36f, .30f);
        sit(w, k, 0, .02f, "The archivist's chair");
    }
    {
        for (int r = 0; r < 4; ++r)
            for (int i = 0; i < 5; ++i) {
                const Face k = w.free(13.0f + 1.7f * (float)r, 1.7f + .8f * (float)i, kToRight, up);
                chair(w.thing(k), k, Seat::Slat, kOak * 1.3f);
                if ((r * 3 + i * 2) % 5 < 2) w.person(k, 0, 0, Act::Sit, (r + i) & 1 ? "takes notes for a novel" : "came for the biscuits", true);
            }
        const Face s = w.wallAt(talk, 1, 3.4f);
        w.s.box(w.h.form(24.5f, 3).of(K::Wood), 23.0f, W - .36f, up, up + .18f, .76f, 5.99f, kOak);
        w.s.solid(23.0f, W - .35f, up, up + .18f, .75f, 6.0f, Surface::Wood);
        blackboard(w, shifted(s, 0, 0, .18f), 0, 2.6f, 2);
        w.person(shifted(s, 0, 0, .18f), .9f, 1.2f, Act::Stand, "lectures on the eel", true);
        {
            const Face d = w.free(24.2f, 1.9f, kToLeft, up + .18f);
            NyPart& p = w.thing(d);
            crate(p.of(K::Wood), d, -.32f, .32f, 0, 1.08f, -.22f, .22f, wood, kNoFoot);
            solidOn(w.s, d, -.32f, .32f, 0, 1.08f, -.22f, .22f);
        }
    }
    {
        const Face k = w.free(6.6f, 3.4f, kToFront, up);
        squareTable(w, k, 3.0f, 1.1f, kPine, 0);
        NyPart& p = w.thing(k);
        lathe(p.of(K::Chrome), k.at(-1.1f, .755f, 0), { { .15f, 0 }, { .16f, .30f }, { .05f, .38f }, { 0, .40f } }, kChrome, 13);
        for (int i = 0; i < 9; ++i)
            lathe(p.of(K::Stone), k.at(-.6f + .14f * (float)(i % 5), .755f, -.15f + .22f * (float)(i / 5)),
                { { .025f, 0 }, { .042f, .07f }, { .036f, .07f }, { 0, .02f } }, kFoam, 8);
        crate(p.of(K::Plaster), k, .45f, 1.2f, .755f, .775f, -.3f, .3f, kFoam, 0);
        for (int i = 0; i < 14; ++i)
            rod(p.of(K::Plaster), k.at(.54f + .1f * (float)(i % 7), .775f, -.15f + .26f * (float)(i / 7)),
                k.at(.54f + .1f * (float)(i % 7), .79f, -.15f + .26f * (float)(i / 7)), .04f, .04f, Vec3(.48f, .28f, .10f), 9);
        serve(w, k, 0, 1.0f, NyUse::Shop, 3, "Tea and a biscuit, a coin in the owl");
        w.person(k, .4f, -.95f, Act::Work, "pours for the poets", true);
    }
    pictures(w, w.wallAt(talk, 2, 8.6f), -4.6f, 4.6f, 1.5f, 12, 941);
    for (float u : { 5.0f, 13.0f, 21.0f }) globe(w, u, hi, 3.4f, .24f, 86, 1.0f);
    // What hangs and stands along the long walls: a mural of the river trades, busts over the
    // stacks, plan chests' older brothers, a ship nobody has finished rigging.
    {
        const Face k = w.wallAt(hall, 0, 13.6f, 4.6f);
        NyPart& p = w.h.forms.at(k.o);
        Mesh& m = p.of(K::Plaster);
        crate(p.of(K::Wood), k, -8.6f, 8.6f, -.12f, 3.32f, 0, .04f, wood, 0);
        panel(m, k, -8.5f, 8.5f, 0, 1.0f, .045f, Vec3(.10f, .24f, .30f));
        panel(m, k, -8.5f, 8.5f, 1.0f, 3.2f, .045f, Vec3(.58f, .46f, .28f));
        for (int i = 0; i < 26; ++i) {
            const float x = -8.3f + .65f * (float)i, high = .35f + .8f * w.g.f();
            panel(m, k, x, x + .58f, 1.0f, 1.0f + high, .050f + .003f * (float)(i % 2), Vec3(.34f, .22f, .20f) * w.g.in(.7f, 1.2f));
            for (int j = 0; j < (int)(high / .2f); ++j)
                panel(m, k, x + .12f, x + .22f, 1.10f + .2f * (float)j, 1.19f + .2f * (float)j, .058f, kYellow);
        }
        for (int i = 0; i < 4; ++i) {
            const float x = -6.6f + 4.2f * (float)i;
            facing(m, k.n, k.at(x - 1.1f, .72f, .064f), k.at(x - .85f, .32f, .064f), k.at(x + .85f, .32f, .064f), k.at(x + 1.15f, .78f, .064f),
                i & 1 ? kRed : kNavy * 2.0f);
            panel(m, k, x - .5f, x + .4f, .76f, 1.12f, .064f, kFoam);
            panel(m, k, x - .15f, x + .12f, 1.12f, 1.62f, .064f, kBlack);
            for (int s = 0; s < 3; ++s)
                blob(m, k.at(x + .15f + .42f * (float)s, 1.75f + .16f * (float)s, .066f), k.r * (.24f + .07f * (float)s),
                    kUp * (.12f + .03f * (float)s), k.n * .008f, kLinen, 3, 9);
        }
        for (int i = 0; i < 9; ++i) {
            const float x = -7.8f + 1.95f * (float)i, y = .0f;
            crate(m, k, x - .10f, x + .10f, y + .42f, y + .86f, .068f, .074f, kCloths[i % 6], 0);
            ball(m, k.at(x, y + .97f, .072f), Vec3(.085f, .10f, .035f), kLeather * 2.2f, 4, 9);
            for (float s : { -.06f, .06f }) beam(m, k.at(x + s, y + .44f, .072f), k.at(x + s * 1.8f, y + .02f, .072f), .035f, kNavy);
            beam(m, k.at(x + .08f, y + .80f, .078f), k.at(x + .42f, y + .92f + .1f * (float)(i % 3), .078f), .03f, kLeather * 2.2f);
            beam(m, k.at(x + .30f, y + .30f, .078f), k.at(x + .46f, y + 1.25f, .078f), .014f, kOak * 1.5f);
        }
    }
    for (int i = 0; i < 3; ++i) {
        const Face k = w.wallAt(maps, 2, 15.4f + 3.6f * (float)i);
        if (i) {
            books(w.h, k, -1.6f, 1.6f, .1f, 7, .36f, .045f, wood);
            solidOn(w.s, k, -1.65f, 1.65f, 0, 2.75f, 0, .36f);
        }
        const Face h = w.wallAt(maps, 0, 8.2f + 5.4f * (float)i);
        painting(w.h, h, 0, 1.35f, 1.9f, 1.4f, i == 1 ? Picture::Chart : Picture::Harbour, kGold);
    }
    {
        const Face k = w.wallAt(maps, 0, 21.6f);
        NyPart& p = w.thing(k);
        crate(p.of(K::Wood), k, -1.3f, 1.3f, 0, .85f, 0, .7f, wood, kNoFoot);
        solidOn(w.s, k, -1.3f, 1.3f, 0, 1.7f, 0, .7f);
        Mesh& m = p.of(K::Wood);    // the four-master
        for (int i = 0; i < 8; ++i) {
            const float a = -1.0f + .25f * (float)i, z = i == 0 || i == 7 ? .05f : .12f;
            crate(m, k, a, a + .25f, 1.0f + (i == 7 ? .06f : 0), 1.17f + (i == 0 || i == 7 ? .04f : 0), .35f - z, .35f + z,
                i & 1 ? kOak : kOak * 1.1f, 0);
        }
        crate(m, k, -.8f, .8f, .85f, 1.0f, .32f, .38f, kWalnut, 0);
        for (int i = 0; i < 4; ++i) {
            const float x = -.72f + .48f * (float)i;
            rod(m, k.at(x, 1.15f, .35f), k.at(x, 2.05f, .35f), .012f, .006f, kPine, 5);
            for (int r = 0; r < 3; ++r) {
                const float y = 1.32f + .22f * (float)r, e = .20f - .035f * (float)r;
                beam(m, k.at(x, y + .18f, .35f - e), k.at(x, y + .18f, .35f + e), .006f, kPine);
                if (i < 3)
                    for (float s : { 1.0f, -1.0f })
                        facing(p.of(K::Plaster), k.r * s, k.at(x + .012f, y + .17f, .35f - e), k.at(x + .012f, y + .17f, .35f + e),
                            k.at(x + .05f, y, .35f + e), k.at(x + .05f, y, .35f - e), kLinen);
            }
        }
        look(w, k, 0, 1.15f, "Four masts, and the fourth still bare");
    }
    for (int i = 0; i < 3; ++i) {
        const Face k = w.free(17.2f + 1.4f * (float)i, 21.35f, kToFront, up);
        chair(w.thing(k), k, Seat::Slat, kWalnut * 1.8f);
        if (i != 1) w.person(k, 0, 0, Act::Sit, i ? "counts the rivets, disagrees" : "copies out a deed in pencil", true);
    }
    for (int i = 0; i < 2; ++i) {
        const Face k = w.wallAt(talk, 2, 6.0f + 5.2f * (float)i);
        painting(w.h, shifted(k, 0, 0, 1.0f), 0, .9f, 1.7f, 1.2f, i ? Picture::Strokes : Picture::Discs, kWalnut);
    }
    {
        const Face k = w.wallAt(talk, 3, 2.6f);
        books(w.h, k, -1.3f, 1.3f, .1f, 7, .36f, .045f, wood);
        solidOn(w.s, k, -1.35f, 1.35f, 0, 2.75f, 0, .36f);
    }
    for (int i = 0; i < 2; ++i) {
        const Face k = w.free(19.0f + 2.8f * (float)i, 19.1f, i ? kToLeft : kToRight, kFoot);
        chair(w.thing(k), k, Seat::Club, i ? kMustard : kBottle * 2.2f);
        solidOn(w.s, k, -.36f, .36f, 0, .42f, -.36f, .30f);
        w.person(k, 0, .02f, Act::Sit, i ? "eyes shut, second movement" : "taps a foot nobody else can hear", true);
    }
    w.label("The Ropewalk branch library", c, 10);
}
}}    // namespace pm::kingsin
