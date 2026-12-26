// KingsInKit.cpp - the book, the shop front, and what stands inside.
#include "KingsInKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace kingsin {
Book& book() {
    static Book b;
    return b;
}
void House::person(const Face& f, float x, float d, Act act, const char* what, bool facing) {
    const Vec3 n = facing ? f.n : f.n * -1.0f;
    book().people.push_back({ place, f.at(x, 0, d), std::atan2(n.x, n.z), act, what });
}

void House::glass(int space, int wall, float a, float b, float y0, float y1, int cols, int rows, const Vec3& frame) {
    const Box3 o = hatch(space, wall, a, b, y0, y1, frame, .07f);
    const float deep = wall & 1 ? o.u1 - o.u0 : o.v1 - o.v0, foot = at(space).b.y0;
    const Face f = wallOf(space, wall);
    const float p = x(space, wall, a), q = x(space, wall, b), x0 = std::min(p, q), x1 = std::max(p, q), m = -.5f * deep;
    Mesh& t = h.forms.at(f.at(.5f * (x0 + x1), 0, m)).of(K::Metal);
    for (int i = 0; i <= cols; ++i) {
        const float e = i == 0 || i == cols ? .03f : .018f, c = lerpf(x0 + .03f, x1 - .03f, (float)i / (float)cols);
        crate(t, f, c - e, c + e, y0 - foot, y1 - foot, m - .025f, m + .025f, frame, kNoTop | kNoFoot);
    }
    for (int i = 0; i <= rows; ++i) {
        const float e = i == 0 || i == rows ? .03f : .015f, c = lerpf(y0 - foot + .03f, y1 - foot - .03f, (float)i / (float)rows);
        crate(t, f, x0 + .06f, x1 - .06f, c - e, c + e, m - .02f, m + .02f, frame, kNoEnds);
    }
    solidOn(s, f, x0, x1, y0 - foot, y1 - foot, m - .035f, m + .035f, Surface::Glass);
}
void House::entrance(int space, int wall, float a, float b, const Vec3& frame, bool atB, float high) {
    door(space, wall, a, b, high, frame, .09f);
    const Face f = wallOf(space, wall);
    const float edge = x(space, wall, atB ? b : a), side = edge < x(space, wall, atB ? a : b) ? -1.0f : 1.0f, wide = b - a - .03f;
    // The leaf at a right angle to the wall, its face looking along it.
    const Face l = facingTo(f.at(edge + side * .13f, 0, .02f), f.r * -side);
    const float dir = dot(l.r, f.n) > 0 ? 1.0f : -1.0f;
    auto part = [&](Mesh& m, float x0, float x1, float y0, float y1, float d0, float d1, const Vec3& c) {
        crate(m, l, dir > 0 ? x0 : -x1, dir > 0 ? x1 : -x0, y0, y1, d0, d1, c, 0);
    };
    NyPart& q = thing(l);
    Mesh& m = q.of(K::Wood);
    part(m, 0, .11f, .02f, high - .04f, 0, .045f, frame);
    part(m, wide - .11f, wide, .02f, high - .04f, 0, .045f, frame);
    part(m, .11f, wide - .11f, .02f, .34f, 0, .045f, frame);
    part(m, .11f, wide - .11f, high - .18f, high - .04f, 0, .045f, frame);
    part(m, .11f, wide - .11f, .92f, 1.02f, .003f, .042f, frame * 1.1f);
    part(q.of(K::Bronze), wide - .09f, wide - .05f, .80f, 1.16f, .045f, .085f, kBrass);
    part(q.of(K::Bronze), .11f, wide - .11f, .06f, .30f, .045f, .049f, kBrass * .8f);
}

// ------------------------------------------------------------- shop fronts ---
void awning(House& w, const Face& f, float x0, float x1, float y, float out, const Vec3& a, const Vec3& b, int stripes) {
    NyPart& q = w.h.forms.at(f.at(.5f * (x0 + x1), 0, .5f * out));
    Mesh& m = q.of(K::Plaster);
    const int n = std::max(1, stripes);
    const float drop = .34f * out + .12f, lip = .20f;
    for (int i = 0; i < n; ++i) {
        const float p = lerpf(x0, x1, (float)i / (float)n), e = lerpf(x0, x1, (float)(i + 1) / (float)n);
        const Vec3 c = i & 1 ? b : a, slope = kUp + f.n * .4f;
        for (float s : { 1.0f, -1.0f }) {
            const float k = s < 0 ? -.006f : 0.0f;    // the underside a hair lower, darker
            facing(m, slope * s, f.at(p, y + k, .02f), f.at(e, y + k, .02f), f.at(e, y - drop + k, out), f.at(p, y - drop + k, out),
                c * (s < 0 ? .55f : 1.0f));
            facing(m, f.n * s, f.at(p + .02f, y - drop - lip, out + k), f.at(e - .02f, y - drop - lip, out + k), f.at(e, y - drop, out + k),
                f.at(p, y - drop, out + k), c * (s < 0 ? .6f : .94f));
        }
    }
    for (float x : { x0, x1 }) {
        const Vec3 o = f.r * (x == x0 ? -1.0f : 1.0f);
        tri(m, o, f.at(x, y, .02f), f.at(x, y - drop, .02f), f.at(x, y - drop, out), a * .85f);
        tri(m, -o, f.at(x, y, .02f), f.at(x, y - drop, .02f), f.at(x, y - drop, out), a * .5f);
        rod(q.of(K::Brushed), f.at(x, y - drop - .02f, .02f), f.at(x, y - drop - .02f, out - .02f), .012f, .012f, kSteel, 5);
    }
    rod(q.of(K::Brushed), f.at(x0, y - drop - .02f, out - .02f), f.at(x1, y - drop - .02f, out - .02f), .014f, .014f, kSteel, 5);
}
void neon(House& w, const Face& f, float cx, float y, float size, const char* t, float d, const Vec3& light) {
    NyPart& q = w.h.things.at(f.at(cx, 0, d));
    const float x0 = cx - .5f * nya::textWidth(t, size);
    print(q.glow, f, x0, y, size, t, d + .012f, light, .10f);
    print(q.of(K::Metal), f, x0 + .012f, y - .012f, size, t, d, light * .25f + Vec3(.02f, .02f, .02f), .15f);
}
void blade(House& w, const Face& f, float x, float y, float wide, float high, const char* t, const Vec3& board_, const Vec3& ink, bool lit) {
    NyPart& q = w.h.forms.at(f.at(x, 0, .6f));
    Mesh& m = q.of(K::Metal);
    rod(m, f.at(x, y + high + .10f, .0f), f.at(x, y + high + .10f, wide + .28f), .018f, .018f, kIron, 6);
    rod(m, f.at(x, y + high + .48f, .0f), f.at(x, y + high + .10f, .8f * wide), .010f, .010f, kIron, 5);
    for (float d : { .30f, wide + .08f }) rod(m, f.at(x, y + high, d), f.at(x, y + high + .10f, d), .006f, .006f, kIron, 4);
    block(m, f.at(x, y + .5f * high, .18f + .5f * wide), f.n * (.5f * wide), kUp * (.5f * high), f.r * .035f, board_);
    for (float s : { -1.0f, 1.0f }) {
        const Face k = facingTo(f.at(x + s * .036f, 0, .18f + .5f * wide), f.r * s);
        for (float e : { 0.0f, 1.0f })
            bar(m, k, -.5f * wide + .03f, .5f * wide - .03f, y + .03f + e * (high - .075f), y + .045f + e * (high - .075f), 0, .006f, ink, 0);
        const float size = std::min(.62f * high, .82f * wide / nya::textWidth(t, 1.0f));
        print(lit ? q.glow : m, k, -.5f * nya::textWidth(t, size), y + .5f * (high - size), size, t, .008f, ink, .16f);
    }
}
void aBoard(House& w, const Face& f, const char* top, const char* line_, const Vec3& col) {
    NyPart& q = w.thing(f);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 n = f.n * s, up = normalize(kUp * .95f - n * .22f), out = normalize(n + kUp * .23f);
        const Face k{ f.o + n * .20f + kUp * .47f, cross(n, kUp), n, 0 };
        block(q.of(K::Varnished), k.o, k.r * .31f, up * .47f, out * .012f, kWalnut * 1.3f);
        const Vec3 c = k.o + out * .0135f;
        facing(q.of(K::Plaster), out, c - k.r * .27f - up * .42f, c + k.r * .27f - up * .42f, c + k.r * .27f + up * .42f, c - k.r * .27f + up * .42f,
            col);
        nyshop::Pen p(q, w.s.out, { Vec3(0, 0, 0), Vec3(1, 0, 0), Vec3(0, 0, 1) });    // the letters are placed in the world: the board leans
        for (int i = 0; i < 2; ++i) {
            const char* t = i ? line_ : top;
            const float size = std::min(i ? .10f : .15f, .46f / nyshop::textWidth(t, 1.0f));
            p.textOn(q.of(K::Paper), t, c + out * .003f + up * (i ? -.12f : .14f), k.r, up, size, kPaper);
        }
    }
    solidOn(w.s, f, -.30f, .30f, 0, .9f, -.22f, .22f);
}

void shopFront(House& w, int v, int sp, const Front& t) {
    const Box3& r = w.at(sp).b;
    const Face f = w.outer(v, 0);
    auto X = [&](float u) { return w.on(v, 0, u); };
    w.entrance(sp, 0, t.door0, t.door1, t.frame, t.door0 - r.u0 < r.u1 - t.door1, 2.35f);
    NyPart& q = w.h.shell(.5f * (r.u0 + r.u1), 0);
    NyPart& fine = w.h.forms.at(f.at(.5f * f.len, 0, 0));
    Mesh& m = q.of(t.skin);
    // The windows each side of the door, a riser with panels under each.
    const float gap[2][2] = { { r.u0 + .12f, t.door0 - .16f }, { t.door1 + .16f, r.u1 - .12f } };
    float widest = 0, mid = 0;
    for (auto& g : gap) {
        if (g[1] - g[0] < .5f) continue;
        const float wide = g[1] - g[0];
        w.glass(sp, 0, g[0], g[1], t.sill, t.head, std::max(1, (int)std::lround((float)t.cols * wide / (r.u1 - r.u0))), 1, t.frame);
        bar(m, f, X(g[0]) - .06f, X(g[1]) + .06f, t.sill - .06f, t.sill, 0, .10f, t.frame * 1.15f);
        const int n = std::max(1, (int)std::lround(wide / .8f));
        for (int i = 0; i < n; ++i)
            bar(fine.of(t.skin), f, X(g[0]) + wide * (float)i / (float)n + .05f, X(g[0]) + wide * (float)(i + 1) / (float)n - .05f, .14f,
                t.sill - .12f, 0, .025f, t.frame * 1.25f);
        if (wide > widest) {
            widest = wide;
            mid = .5f * (g[0] + g[1]);
        }
    }
    bar(m, f, X(r.u0) - .10f, X(r.u1) + .10f, .0f, .10f, 0, .035f, t.frame * .6f);
    // Pilasters at the ends, a board across the top of them with the name, a small cornice.
    for (float x : { .14f, f.len - .14f }) {
        bar(m, f, x - .13f, x + .13f, .10f, t.head + .22f, 0, .09f, t.frame);
        bar(m, f, x - .09f, x + .09f, .5f, t.head - .15f, .09f, .105f, t.frame * 1.3f);
        bar(m, f, x - .16f, x + .16f, t.head + .22f, t.head + .98f, 0, .19f, t.frame * 1.1f);
    }
    const float y0 = t.head + .24f, y1 = t.head + .86f;
    bar(m, f, .30f, f.len - .30f, y0, y1, 0, .11f, t.board);
    bar(fine.of(t.skin), f, .30f, f.len - .30f, y0, y0 + .035f, .11f, .135f, t.ink * .8f);
    bar(fine.of(t.skin), f, .30f, f.len - .30f, y1 - .035f, y1, .11f, .135f, t.ink * .8f);
    moulding(m, f, 0, f.len, t.head + .90f, cornice(.20f, .30f), t.frame * 1.1f);
    const float size = std::min(.40f, (f.len - 1.1f) / nya::textWidth(t.name, 1.0f));
    if (t.lit) print(q.glow, f, .5f * f.len - .5f * nya::textWidth(t.name, size), .5f * (y0 + y1) - .5f * size, size, t.name, .118f, t.ink, .17f);
    else letters(fine.of(K::Metal), f, .5f * f.len, .5f * (y0 + y1) - .5f * size, size, t.name, .11f, t.ink, .16f);
    if (t.pane) {    // gold on the glass, read from the street
        const float s2 = std::min(.13f, .8f * widest / nya::textWidth(t.pane, 1.0f));
        print(fine.of(K::Metal), f, X(mid) - .5f * nya::textWidth(t.pane, s2), t.head - .42f, s2, t.pane, -.10f, t.ink, .15f);
    }
    if (t.awning)
        awning(w, f, .22f, f.len - .22f, t.head + .22f, 1.35f, t.clothA, t.awning == 2 ? t.clothB : t.clothA,
            t.awning == 2 ? std::max(5, (int)(f.len / .42f)) | 1 : 1);
    // A lamp over the way in, and swan necks over the board.
    const float dx = X(.5f * (t.door0 + t.door1));
    w.s.out.lamps.push_back({ f.at(dx, t.head - .02f, .75f), kWarm, 70, 8, 66, 28 });
    for (float x = 1.1f; x < f.len - .8f; x += std::max(1.6f, (f.len - 2.2f) / 3.0f)) {
        Mesh& i = fine.of(K::Metal);
        const float y = t.head + 1.28f;
        rod(i, f.at(x, y, 0), f.at(x, y + .22f, .30f), .012f, .012f, kIron, 5);
        rod(i, f.at(x, y + .22f, .30f), f.at(x, y + .10f, .52f), .012f, .012f, kIron, 5);
        lathe(i, f.at(x, y - .06f, .54f), { { .12f, 0 }, { .05f, .10f }, { .02f, .16f } }, t.frame, 8);
        ball(fine.glow, f.at(x, y - .04f, .54f), Vec3(.045f, .04f, .045f), kWarm * .9f, 3, 6);
    }
}
void upstairs(House& w, int v, float y0, float storey, int floors, int n, float wide, Head head, const Vec3& stone, const Vec3& frame) {
    const Face f = w.outer(v, 0);
    const Vec3 tin = lerp(frame * 1.5f + Vec3(.05f, .05f, .05f), Vec3(.5f, .5f, .48f),
        std::max(0.0f, frame.x - .3f) * 2.4f);    // painted like the sashes, white a little dirty
    for (int k = 0; k < floors; ++k) {
        const float a = y0 + storey * (float)k + .72f, b = y0 + storey * (float)(k + 1) - .52f;
        for (int i = 0; i < n; ++i) {
            const float x = f.len * ((float)i + .5f) / (float)n;
            const Vec3 c = inPlan(w.s.plan, f.at(x, 0, 0));
            w.window(v, 0, c.x - .5f * wide, c.x + .5f * wide, a, b, 1, 2, frame, stone);
            NyPart& q = w.s.fine.at(f.at(x, 0, 0));
            Mesh& m = q.of(K::Stone);
            if (head == Head::Brow) {
                moulding(m, f, x - .5f * wide - .20f, x + .5f * wide + .20f, b + .24f, cornice(.16f, .20f), stone);
                for (float e : { -.5f * wide - .08f, .5f * wide + .08f })
                    bar(m, f, x + e - .06f, x + e + .06f, b - .02f, b + .24f, .05f, .14f, stone * .95f);
            } else if (head == Head::Arch) {
                const Arch a2{ x, .5f * wide + .02f, b + .24f, b + .24f, .22f };
                archSheet(m, f, a2, .055f, stone * .9f, 10);
                archRing(m, f, a2, .13f, 0, .11f, stone, 10);
                bar(m, f, x - .08f, x + .08f, b + .40f, b + .66f, .0f, .15f, stone * 1.08f);
            }
            if ((k * 7 + i * 3) % 5 == 1) {    // a window box somebody looks after
                bar(q.of(K::Planks), f, x - .45f * wide, x + .45f * wide, a - .02f, a + .16f, .12f, .34f, kOldWood);
                for (int j = 0; j < 4; ++j)
                    ball(q.of(j & 1 ? K::Plaster : K::Grass), f.at(x + (-.33f + .22f * (float)j) * wide, a + .24f, .24f), Vec3(.09f, .09f, .09f),
                        j & 1 ? kRed : kHedge, 3, 5);
            } else if ((k * 5 + i) % 7 == 3) {    // a box that hums all summer
                bar(q.of(K::Enamel), f, x - .30f, x + .30f, a, a + .38f, .0f, .36f, kWhitewash * .8f);
                for (int j = 0; j < 5; ++j)
                    bar(q.of(K::Metal), f, x - .26f, x + .26f, a + .05f + .06f * (float)j, a + .07f + .06f * (float)j, .36f, .37f, kSlate, kNoEnds);
            }
        }
        if (k) course(w, f, 0, f.len, y0 + storey * (float)k + .02f, .14f, .12f, stone);
    }
    const float top = y0 + storey * (float)floors;
    course(w, f, 0, f.len, top - .30f, .42f, .55f, tin);
    Mesh& m = w.s.fine.at(f.at(.5f * f.len, 0, 0)).of(K::Metal);
    for (float x = .35f; x < f.len; x += .8f) bar(m, f, x - .07f, x + .07f, top - .72f, top - .30f, 0, .26f, tin * .9f, kNoTop);
}

// ------------------------------------------------------------------ inside ---
void upright(House& w, const Face& f, float x0, float x1, float y0, float y1, const Vec3& col, K skin) {
    crate(w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(skin), f, x0, x1, y0, y1, .012f, .035f, col, 0);
}
void tableFor(House& w, float u, float y, float v, float r, const Vec3& top, int chairs, float turn, Seat seat, const Vec3& col, bool cloth) {
    const Face c = w.stand(u, y, v, turn);
    roundTable(w.thing(c), c.o, r, top, cloth);
    solidOn(w.s, c, -.7f * r, .7f * r, 0, .74f, -.7f * r, .7f * r);
    for (int i = 0; i < chairs; ++i) {
        const float a = TWO_PI * (float)i / (float)chairs;
        const Vec3 d = c.n * std::cos(a) + c.r * std::sin(a);
        chair(w.thing(c), facingTo(c.o + d * (r + .27f), d * -1.0f), seat, col);
    }
}
void squareTable(House& w, const Face& f, float wide, float deep, const Vec3& top, int laid) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Wood), &p = q.of(K::Stone);
    const float a = .5f * wide, b = .5f * deep;
    crate(m, f, -a, a, .71f, .75f, -b, b, top, 0);
    for (float x : { -a + .06f, a - .06f })
        for (float d : { -b + .06f, b - .06f }) beam(m, f.at(x, 0, d), f.at(x, .71f, d), .025f, top * .7f);
    for (int i = 0; i < laid; ++i) {
        const float s = i & 1 ? 1.0f : -1.0f,
                    x = laid < 3 ? 0.0f : lerpf(-a + .32f, a - .32f, (float)(i / 2) / (float)std::max(1, (laid + 1) / 2 - 1));
        lathe(p, f.at(x, .752f, s * (b - .20f)), { { .06f, 0 }, { .125f, .018f }, { .11f, .020f }, { 0, .012f } }, kTileWhite, 10);
        lathe(q.of(K::Metal), f.at(x + .19f, .752f, s * (b - .24f)), { { .03f, 0 }, { .036f, .11f }, { .03f, .105f }, { 0, .02f } },
            Vec3(.40f, .46f, .48f), 7);
    }
    solidOn(w.s, f, -a, a, 0, .75f, -b, b);
}
void booth(House& w, const Face& f, float x0, float x1, const Vec3& seat, const Vec3& top) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, .5f));
    Mesh &c = q.of(K::Plaster), &m = q.of(K::Wood);
    for (float s : { 0.0f, 1.0f }) {
        const float b = s > 0 ? x1 : x0, in = s > 0 ? -1.0f : 1.0f;
        auto span = [&](float p, float e, float y0, float y1, const Vec3& col, Mesh& to) {
            crate(to, f, std::min(b + in * p, b + in * e), std::max(b + in * p, b + in * e), y0, y1, .02f, 1.12f, col, 0);
        };
        span(.02f, .11f, .0f, 1.12f, kWalnut * 1.4f, m);
        span(.11f, .20f, .50f, 1.05f, seat, c);
        span(.11f, .52f, .10f, .38f, seat * .5f, c);
        span(.11f, .55f, .38f, .48f, seat, c);
        for (float d : { .30f, .57f, .84f })
            crate(c, f, std::min(b + in * .20f, b + in * .206f), std::max(b + in * .20f, b + in * .206f), .52f, 1.03f, d - .006f, d + .006f,
                seat * .5f, 0);
        solidOn(w.s, f, std::min(b + in * .02f, b + in * .52f), std::max(b + in * .02f, b + in * .52f), 0, .48f, 0, 1.12f);
        solidOn(w.s, f, std::min(b + in * .02f, b + in * .14f), std::max(b + in * .02f, b + in * .14f), .48f, 1.12f, 0, 1.12f);
    }
    const float c0 = .5f * (x0 + x1);
    crate(m, f, c0 - .30f, c0 + .30f, .71f, .75f, .02f, 1.06f, top, 0);
    crate(q.of(K::Chrome), f, c0 - .305f, c0 + .305f, .705f, .745f, 1.06f, 1.075f, kChrome, 0);
    rod(q.of(K::Chrome), f.at(c0, 0, .8f), f.at(c0, .71f, .8f), .035f, .035f, kChrome, 8);
    lathe(q.of(K::Chrome), f.at(c0 - .1f, .75f, .16f), { { .03f, 0 }, { .035f, .08f }, { .02f, .11f }, { 0, .12f } }, kChrome, 7);
    lathe(c, f.at(c0 + .05f, .75f, .17f), { { .03f, 0 }, { .032f, .10f }, { .012f, .17f }, { 0, .18f } }, kRed, 7);
    solidOn(w.s, f, c0 - .30f, c0 + .30f, 0, .75f, .02f, 1.06f);
}
void barFront(House& w, const Face& f, float x0, float x1, const Vec3& wood, const Vec3& top, int stools, const Vec3& leather) {
    buffet(w, f, x0, x1, 1.08f, .62f, K::Wood, wood, top, std::max(2, (int)std::lround((x1 - x0) / .75f)));
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, .2f));
    rod(q.of(K::Bronze), f.at(x0 + .1f, .20f, .20f), f.at(x1 - .1f, .20f, .20f), .022f, .022f, kBrass, 7);
    const int n = std::max(2, (int)((x1 - x0) / 1.4f));
    for (int i = 0; i <= n; ++i) {
        const float x = lerpf(x0 + .2f, x1 - .2f, (float)i / (float)n);
        rod(q.of(K::Bronze), f.at(x, .20f, .20f), f.at(x, .20f, .0f), .012f, .012f, kBrass, 5);
    }
    for (int i = 0; i < stools; ++i) {
        const Face c = turnedBack(shifted(f, lerpf(x0, x1, ((float)i + .5f) / (float)stools), .55f));
        chair(w.thing(c), c, Seat::Stool, leather);
    }
}
void stoolRow(House& w, const Face& f, float x0, float x1, int n, float d, const Vec3& col) {
    for (int i = 0; i < n; ++i) {
        const Face c = turnedBack(shifted(f, lerpf(x0, x1, ((float)i + .5f) / (float)n), d));
        chair(w.thing(c), c, Seat::Stool, col);
    }
}
void mirrorOn(House& w, const Face& f, float x0, float x1, float y0, float y1, const Vec3& frame) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    panel(q.of(K::Metal), f, x0, x1, y0, y1, .03f, Vec3(.46f, .52f, .55f));
    // The light a mirror throws back, slantwise.
    for (int i = 0; i < 3; ++i) {
        const float a = lerpf(x0, x1, .18f + .26f * (float)i), e = .05f * (x1 - x0) * (i == 1 ? 1.6f : .8f), s = std::min(.16f * (x1 - x0), .3f);
        facing(q.of(K::Metal), f.n, f.at(a, y0, .033f), f.at(a + e, y0, .033f), f.at(std::min(x1, a + e + s), y1, .033f),
            f.at(std::min(x1, a + s), y1, .033f), Vec3(.56f, .62f, .65f));
    }
    Mesh& m = q.of(K::Wood);
    for (float y : { y0 - .07f, y1 }) bar(m, f, x0 - .07f, x1 + .07f, y, y + .07f, 0, .06f, frame, 0);
    for (float x : { x0 - .07f, x1 }) bar(m, f, x, x + .07f, y0, y1, 0, .06f, frame, kNoTop | kNoFoot);
}
void backBar(House& w, const Face& f, float x0, float x1, const Vec3& wood) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh& m = q.of(K::Wood);
    crate(m, f, x0, x1, 0, .92f, .02f, .52f, wood * .8f, kNoFoot);
    crate(q.of(K::Stone), f, x0 - .02f, x1 + .02f, .92f, .96f, .02f, .55f, kBlack * 1.8f, 0);
    const int n = std::max(2, (int)std::lround((x1 - x0) / 1.05f));
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(x0, x1, (float)i / (float)n) + .04f, b = lerpf(x0, x1, (float)(i + 1) / (float)n) - .04f;
        bar(m, f, a, b, .10f, .84f, .52f, .545f, wood * 1.2f, 0);
        rod(q.of(K::Bronze), f.at(b - .10f, .50f, .56f), f.at(b - .10f, .62f, .56f), .012f, .012f, kBrass, 5);
    }
    mirrorOn(w, f, x0 + .5f, x1 - .5f, 1.12f, 2.35f, wood * 1.2f);
    nyshop::Pen p = w.pen(f);
    for (int k = 0; k < 2; ++k) {
        const float y = 1.30f + .50f * (float)k;
        crate(m, f, x0 + .45f, x1 - .45f, y - .03f, y, .06f, .30f, wood * 1.4f, 0);
        nyshop::goods(p, w.g, Stock::Bottles, -(x1 - .5f), -(x0 + .5f), y, .26f, .2f, .36f);
        nyshop::goods(p, w.g, Stock::Bottles, -(x1 - .5f), -(x0 + .5f), y, .17f, .12f, .40f);
    }
    for (float x : { x0 + .16f, x1 - .16f })
        lathe(m, f.at(x, .96f, .20f), { { .13f, 0 }, { .13f, .08f }, { .08f, .14f }, { .075f, 1.3f }, { .13f, 1.42f }, { .14f, 1.5f } }, wood * 1.3f,
            10);
    bar(m, f, x0 - .05f, x1 + .05f, 2.46f, 2.62f, 0, .40f, wood, 0);
    bar(m, f, x0 - .12f, x1 + .12f, 2.62f, 2.70f, 0, .47f, wood * 1.3f, 0);
    till(q, f, .5f * (x0 + x1), .96f, .30f);
    for (int i = 0; i < 12; ++i)
        lathe(q.of(K::Metal), f.at(x0 + .55f + .09f * (float)(i % 6), .96f, .40f + .09f * (float)(i / 6)),
            { { .028f, 0 }, { .036f, .12f }, { .03f, .115f }, { 0, .02f } }, Vec3(.42f, .47f, .48f), 6);
    solidOn(w.s, f, x0, x1, 0, .96f, 0, .54f);
}
void shelving(
    House& w, const Face& f, float x0, float x1, float high, float deep, int rows, Stock lower, Stock upper, const Vec3& col, K skin, bool header) {
    nyshop::ShelfLook l;
    l.high = high;
    l.deep = deep;
    l.rows = rows;
    l.col = col;
    l.skin = skin;
    l.header = header;
    nyshop::shelves(w.pen(shifted(f, .5f * (x0 + x1), .01f)), w.g, x1 - x0, l, lower, upper);
}
void gondola(House& w, float u0, float u1, float y, float v, float high, int rows, Stock a, Stock b, const Vec3& col) {
    nyshop::ShelfLook l;
    l.high = high;
    l.deep = .34f;
    l.rows = rows;
    l.col = col;
    nyshop::island(w.pen(w.stand(.5f * (u0 + u1), y, v, kToFront)), w.g, u1 - u0, l, a, b);
}
void showcase(House& w, const Face& f, float x0, float x1, float high, float deep, const Vec3& body, Stock goods_) {
    // Glass above, drawers below. Only the bars and the shelves of the glass are drawn.
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh &m = q.of(K::Wood), &t = q.of(K::Metal);
    const float low = .42f * high;
    crate(m, f, x0, x1, 0, low, -deep, 0, body, kNoFoot);
    const int n = std::max(1, (int)std::lround((x1 - x0) / .7f));
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(x0, x1, (float)i / (float)n) + .04f, b = lerpf(x0, x1, (float)(i + 1) / (float)n) - .04f;
        bar(m, f, a, b, .09f, low - .06f, 0, .02f, body * 1.25f, 0);
        ball(t, f.at(.5f * (a + b), .5f * low, .035f), Vec3(.018f, .018f, .018f), kBrass, 3, 6);
    }
    crate(t, f, x0, x1, high - .03f, high, -deep, 0, kSteel, 0);
    for (float x : { x0 + .012f, x1 - .012f })
        for (float d : { -.012f, -deep + .012f }) beam(t, f.at(x, low, d), f.at(x, high - .03f, d), .011f, kSteel);
    const float mid = .5f * (low + high);
    crate(t, f, x0 + .02f, x1 - .02f, mid - .008f, mid + .004f, -deep + .03f, -.08f, Vec3(.36f, .42f, .42f), 0);
    nyshop::Pen p = w.pen(f);
    nyshop::goods(p, w.g, goods_, -x1 + .03f, -x0 - .03f, low + .002f, -.06f, deep - .12f, mid - low - .03f);
    nyshop::goods(p, w.g, goods_, -x1 + .03f, -x0 - .03f, mid + .006f, -.11f, deep - .18f, high - mid - .05f);
    solidOn(w.s, f, x0, x1, 0, high, -deep, 0, Surface::Glass);
}
void ceilingFan(House& w, float u, float y, float v, float r) {
    const Vec3 o = w.h.at(u, y, v);
    Mesh& m = w.h.things.at(o).of(K::Metal);
    rod(m, o - kUp * .38f, o, .014f, .014f, kBrass, 6);
    lathe(m, o - kUp * .56f, { { 0, 0 }, { .06f, .01f }, { .10f, .06f }, { .10f, .13f }, { .05f, .18f }, { 0, .19f } }, kBrass, 10);
    w.moves(Mv::Fan, { o - kUp * .46f, Vec3(1, 0, 0), Vec3(0, 0, -1), 0 }, r);
}
void radiator(House& w, const Face& f, float x0, float x1) {
    Mesh& m = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Metal);
    for (float x = x0 + .04f; x < x1; x += .09f) crate(m, f, x - .032f, x + .032f, .10f, .72f, .06f, .20f, kWhitewash * .9f, 0);
    for (float y : { .17f, .62f }) rod(m, f.at(x0, y, .13f), f.at(x1, y, .13f), .022f, .022f, kWhitewash * .8f, 6);
    rod(m, f.at(x1, .17f, .13f), f.at(x1 + .07f, .0f, .13f), .014f, .014f, kBrass, 5);
    solidOn(w.s, f, x0, x1, 0, .72f, .02f, .21f, Surface::Metal);
}
void crates(House& w, const Face& f, int n, const Vec3& col, uint32_t seed) {
    Dice d(seed * 31u + 5u);
    Mesh& m = w.thing(f).of(K::Wood);
    float top = 0;
    for (int i = 0; i < n; ++i) {
        const float a = d.in(-.14f, .14f) * (i ? 1.0f : 0.0f), y = .32f * (float)i;
        const Face k = facingTo(f.at(0, y, 0), normalize(f.n + f.r * a));
        const Vec3 c = col * d.in(.8f, 1.15f);
        for (float s : { -1.0f, 1.0f }) {
            for (int j = 0; j < 3; ++j)
                crate(m, k, -.25f, .25f, .02f + .10f * (float)j, .10f + .10f * (float)j, s * .17f - .008f, s * .17f + .008f,
                    c * (.9f + .1f * (float)(j & 1)), 0);
            crate(m, k, s * .25f - .01f, s * .25f + .01f, .01f, .31f, -.16f, .16f, c * .85f, 0);
        }
        crate(m, k, -.24f, .24f, .015f, .03f, -.16f, .16f, c * .7f, 0);
        top = y + .31f;
    }
    solidOn(w.s, f, -.26f, .26f, 0, top, -.18f, .18f);
}
void barrel(House& w, const Face& f, float r, float high, const Vec3& wood) {
    NyPart& q = w.thing(f);
    lathe(q.of(K::Wood), f.o,
        { { .82f * r, 0 }, { .95f * r, .2f * high }, { r, .5f * high }, { .95f * r, .8f * high }, { .82f * r, high }, { .76f * r, high },
            { .76f * r, high - .03f }, { 0, high - .03f } },
        wood, 14);
    for (float y : { .08f, .28f, .72f, .92f }) {
        const float k = r * (y < .5f ? lerpf(.86f, 1.0f, y * 2) : lerpf(1.0f, .86f, y * 2 - 1)) + .012f;
        lathe(q.of(K::Ironwork), f.o + kUp * (y * high - .025f), { { k, 0 }, { k, .05f } }, kIron * 1.5f, 14);
    }
    solidOn(w.s, f, -.8f * r, .8f * r, 0, high, -.8f * r, .8f * r);
}
void plantIn(House& w, const Face& f, float size, const Vec3& pot) { nyshop::plant(w.pen(f), w.g, 0, 0, 0, size, pot); }
void lampOn(House& w, const Face& f, float power, const Vec3& shade) {
    NyPart& q = w.thing(f);
    Mesh& m = q.of(K::Metal);
    lathe(m, f.o, { { .14f, 0 }, { .13f, .03f }, { .02f, .05f }, { .014f, 1.38f } }, kBrass, 9);
    lathe(q.of(K::Plaster), f.o + kUp * 1.34f, { { .22f, 0 }, { .13f, .27f } }, shade, 12);
    lathe(q.of(K::Plaster), f.o + kUp * 1.34f, { { .125f, .27f }, { .212f, 0 } }, shade * 1.3f, 12);
    ball(q.glow, f.o + kUp * 1.42f, Vec3(.05f, .07f, .05f), kWarm * .9f, 4, 7);
    w.h.lamp(f.o + kUp * 1.26f, power, clampf(5.0f + power * .05f, 6.0f, 12.0f));
}
void hangCoats(House& w, const Face& f, float x0, float x1, int n) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    crate(q.of(K::Varnished), f, x0, x1, 1.62f, 1.72f, .005f, .03f, kWalnut * 1.5f, 0);
    static const Vec3 coat[5] = { { .07f, .08f, .11f }, { .22f, .14f, .07f }, { .28f, .05f, .05f }, { .11f, .15f, .10f }, { .40f, .36f, .28f } };
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n), l = w.g.in(.62f, .95f);
        rod(q.of(K::Bronze), f.at(x, 1.67f, .03f), f.at(x, 1.70f, .13f), .008f, .008f, kBrass, 5);
        if (i % 4 == 3) {
            lathe(q.of(K::Plaster), f.at(x, 1.70f, .13f), { { .15f, 0 }, { .15f, .015f }, { .08f, .03f }, { .07f, .12f }, { 0, .115f } },
                coat[(i + 1) % 5], 9);
            continue;
        }
        block(q.of(K::Plaster), f.at(x, 1.66f - .5f * l, .115f + .007f * (float)(i % 3)), f.r * .14f + f.n * .01f, kUp * (.5f * l), f.n * .046f,
            coat[(i * 3 + n) % 5]);
        for (float s : { -1.0f, 1.0f })
            block(q.of(K::Plaster), f.at(x + s * .165f, 1.60f - .30f, .112f + .007f * (float)(i % 3) + (s > 0 ? .004f : 0)), f.r * .035f, kUp * .30f,
                f.n * .035f, coat[(i * 3 + n) % 5] * .85f);
    }
}
void kitchenRange(House& w, const Face& wall, float x0, const Vec3& enamel) {
    const Face f = shifted(wall, 0, .02f);    // clear of the rail of the panelling
    NyPart& q = w.h.things.at(f.at(x0, 0, 0));
    Mesh& m = q.of(K::Metal);
    crate(m, f, x0, x0 + .76f, .08f, .90f, .02f, .64f, enamel, 0);
    bar(m, f, x0 + .08f, x0 + .68f, .20f, .66f, .64f, .66f, enamel * 1.1f, 0);
    panel(m, f, x0 + .16f, x0 + .60f, .34f, .56f, .664f, kSlate);
    rod(m, f.at(x0 + .12f, .70f, .69f), f.at(x0 + .64f, .70f, .69f), .010f, .010f, kChrome, 5);
    for (int i = 0; i < 4; ++i) {
        const Vec3 c = f.at(x0 + .20f + .36f * (float)(i & 1), .90f, .18f + .28f * (float)(i / 2));
        lathe(m, c, { { .10f, 0 }, { .10f, .02f }, { .05f, .02f }, { .05f, .005f }, { 0, .005f } }, kBlack, 9);
        rod(m, f.at(x0 + .14f + .16f * (float)i, .80f, .64f), f.at(x0 + .14f + .16f * (float)i, .80f, .675f), .022f, .018f, kBlack, 8);
    }
    crate(m, f, x0, x0 + .76f, .90f, 1.10f, .02f, .07f, enamel, 0);
    lathe(m, f.at(x0 + .20f, .925f, .18f), { { .10f, 0 }, { .12f, .05f }, { .10f, .14f }, { .03f, .17f }, { .02f, .20f }, { 0, .20f } }, kRed * .8f,
        10);
    rod(m, f.at(x0 + .29f, 1.02f, .18f), f.at(x0 + .38f, 1.08f, .18f), .018f, .010f, kRed * .8f, 6);
    lathe(m, f.at(x0 + .56f, .925f, .46f), { { .12f, 0 }, { .13f, .15f }, { .12f, .15f }, { .11f, .02f }, { 0, .02f } }, kSteel, 10);
    solidOn(w.s, f, x0, x0 + .76f, 0, .92f, 0, .66f, Surface::Metal);
}
void sinkUnit(House& w, const Face& f, float x0, float x1, const Vec3& body) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh &m = q.of(K::Wood), &c = q.of(K::Metal), &s = q.of(K::Stone);
    crate(m, f, x0, x1, 0, .86f, .02f, .56f, body, kNoFoot);
    const int n = std::max(2, (int)std::lround((x1 - x0) / .5f));
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(x0, x1, (float)i / (float)n) + .02f, b = lerpf(x0, x1, (float)(i + 1) / (float)n) - .02f;
        bar(m, f, a, b, .12f, .82f, .56f, .58f, body * 1.15f, 0);
        ball(c, f.at(i & 1 ? a + .05f : b - .05f, .62f, .595f), Vec3(.015f, .015f, .015f), kBrass, 3, 6);
    }
    crate(s, f, x0 - .01f, x1 + .01f, .86f, .90f, .02f, .60f, kGranite, 0);
    const float cx = .5f * (x0 + x1);
    crate(c, f, cx - .26f, cx + .26f, .901f, .908f, .12f, .50f, kChrome, 0);
    panel(c, { f.at(0, .910f, .31f), f.r, kUp, 0 }, cx - .22f, cx + .22f, 0, 0, 0, kSteel * .5f);
    facing(c, kUp, f.at(cx - .22f, .910f, .15f), f.at(cx + .22f, .910f, .15f), f.at(cx + .22f, .910f, .47f), f.at(cx - .22f, .910f, .47f),
        kSteel * .45f);
    rod(c, f.at(cx, .90f, .08f), f.at(cx, 1.16f, .08f), .012f, .012f, kChrome, 6);
    rod(c, f.at(cx, 1.16f, .08f), f.at(cx, 1.10f, .26f), .012f, .012f, kChrome, 6);
    for (int i = 0; i < 5; ++i)
        lathe(s, f.at(x0 + .12f + .035f * (float)i, .905f, .30f), { { .02f, 0 }, { .10f, .10f }, { .095f, .10f }, { 0, .02f } },
            kTileWhite * (i & 1 ? .8f : 1.0f), 9);
    solidOn(w.s, f, x0, x1, 0, .90f, 0, .58f);
}
void fridge(House& w, const Face& f, float x, const Vec3& enamel) {
    NyPart& q = w.h.things.at(f.at(x, 0, 0));
    Mesh& m = q.of(K::Metal);
    crate(m, f, x - .36f, x + .36f, .06f, 1.66f, .03f, .64f, enamel, 0);
    bar(m, f, x - .35f, x + .35f, .10f, 1.18f, .64f, .69f, enamel * 1.06f, 0);
    bar(m, f, x - .35f, x + .35f, 1.20f, 1.64f, .64f, .69f, enamel * 1.06f, 0);
    for (float y : { .92f, 1.26f }) rod(m, f.at(x + .29f, y, .72f), f.at(x + .29f, y + .22f, .72f), .014f, .014f, kChrome, 6);
    for (int i = 0; i < 5; ++i)
        panel(q.of(K::Plaster), f, x - .28f + .11f * (float)i, x - .20f + .11f * (float)i, .84f + .07f * (float)((i * 2) % 3),
            .95f + .07f * (float)((i * 2) % 3), .694f,
            i & 1   ? kPaper
            : i & 2 ? kMustard
                    : kSkyBlue);
    solidOn(w.s, f, x - .36f, x + .36f, 0, 1.66f, 0, .69f, Surface::Metal);
}
void hoodOver(House& w, const Face& f, float x0, float x1, float ceiling) {
    Mesh& m = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Metal);
    const float y = 1.95f, top = ceiling - f.o.y, a = .5f * (x0 + x1);
    crate(m, f, x0, x1, y, y + .12f, .02f, .80f, kSteel, kNoTop);
    facing(m, normalize(f.n + kUp * .8f), f.at(x0, y + .12f, .80f), f.at(x1, y + .12f, .80f), f.at(a + .25f, y + .48f, .45f),
        f.at(a - .25f, y + .48f, .45f), kSteel * .9f);
    for (float s : { -1.0f, 1.0f })
        facing(m, normalize(f.r * s + kUp * .8f), f.at(s < 0 ? x0 : x1, y + .12f, .02f), f.at(s < 0 ? x0 : x1, y + .12f, .80f),
            f.at(a + s * .25f, y + .48f, .45f), f.at(a + s * .25f, y + .48f, .02f), kSteel * .8f);
    if (top > y + .5f) crate(m, f, a - .25f, a + .25f, y + .48f, top - .003f, .02f, .45f, kSteel * .85f, kNoTop | kNoFoot);
    for (float x = x0 + .1f; x < x1 - .08f; x += .16f) crate(m, f, x, x + .07f, y + .004f, y + .012f, .12f, .70f, kSteel * .4f, 0);
}
void panRack(House& w, const Face& f, float x0, float x1) {
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh& m = q.of(K::Metal);
    rod(m, f.at(x0, 1.92f, .10f), f.at(x1, 1.92f, .10f), .012f, .012f, kSteel, 6);
    for (float x : { x0 + .04f, x1 - .04f }) rod(m, f.at(x, 1.92f, 0), f.at(x, 1.92f, .10f), .010f, .010f, kSteel, 5);
    const int n = (int)((x1 - x0) / .27f);
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(x0 + .14f, x1 - .14f, ((float)i + .5f) / (float)n), r = .075f + .025f * (float)((i * 2) % 3), l = .24f;
        const Vec3 col = i % 3 == 1 ? Vec3(.42f, .19f, .08f) : i % 3 ? kBlack * 1.5f : kSteel;
        beam(m, f.at(x, 1.90f, .10f), f.at(x, 1.90f - l, .07f), .010f, kBlack);
        rod(m, f.at(x, 1.90f - l - r, .025f), f.at(x, 1.90f - l - r, .085f), r, r * .85f, col, 11);
    }
    crate(q.of(K::Softwood), f, x0, x1, 1.28f, 1.31f, .0f, .24f, kPine, 0);
    nyshop::Pen p = w.pen(f);
    nyshop::goods(p, w.g, Stock::Jars, -x1 + .02f, -x0 - .02f, 1.31f, .22f, .18f, .22f);
}
void counterTop(House& w, const Face& f, float x0, float x1, float high, float deep, K skin, const Vec3& body, const Vec3& top) {
    buffet(w, f, x0, x1, high, deep, skin, body, top, std::max(1, (int)std::lround((x1 - x0) / .7f)));
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    till(q, turnedBack(shifted(f, x1 - .45f, -.5f * deep)), 0, high, 0);
    lathe(q.of(K::Metal), f.at(x1 - .85f, high, -.18f), { { .05f, 0 }, { .06f, .14f }, { .05f, .16f }, { .045f, .15f }, { 0, .05f } },
        Vec3(.40f, .46f, .46f), 9);
    for (int i = 0; i < 4; ++i)
        crate(q.of(K::Plaster), f, x1 - .875f + .012f * (float)i, x1 - .83f + .012f * (float)i, high + .06f, high + .10f + .02f * (float)(i % 2),
            -.20f + .012f * (float)i, -.195f + .012f * (float)i, i % 2 ? kSage * 1.6f : kPaper * .8f, 0);
}
void menu(House& w, const Face& f, float cx, float y, float wide, float high, const char* title, const Vec3& board_, const Vec3& chalk) {
    nyshop::menuBoard(w.pen(shifted(f, cx, .012f)), w.g, 0, y + .5f * high, wide, high, title, board_, chalk);
}
void pictures(House& w, const Face& f, float x0, float x1, float y, int n, uint32_t seed) {
    Dice d(seed * 113u + 3u);
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n), a = d.in(.09f, .15f), b = d.in(.10f, .17f), c = y + d.in(-.16f, .16f),
                    g = d.in(.7f, 1.1f);
        crate(q.of(K::SignBoard), f, x - a - .02f, x + a + .02f, c - b - .02f, c + b + .02f, .004f, .019f, i % 3 ? kBlack * 1.4f : kGold * .8f, 0);
        panel(q.of(K::Plaster), f, x - a, x + a, c - b, c + b, .024f, Vec3(.46f, .43f, .38f) * g);
        panel(q.of(K::Plaster), f, x - a, x + a, c - b, c - .25f * b, .029f, Vec3(.20f, .19f, .17f) * g);
        for (int k = 0; k < 1 + i % 3; ++k) {    // whoever stood for it, in dark coats
            const float e = x + (((float)k + .5f) / (float)(1 + i % 3) - .5f) * 1.2f * a;
            panel(q.of(K::Plaster), f, e - .024f, e + .024f, c - .75f * b, c + .10f * b, .033f, Vec3(.07f, .065f, .06f));
            panel(q.of(K::Plaster), f, e - .014f, e + .014f, c + .12f * b, c + .12f * b + .034f, .033f, Vec3(.42f, .36f, .30f));
        }
    }
}
void mantel(House& w, const Face& f, float cx, const Vec3& stone, bool fire) {
    NyPart& q = w.h.things.at(f.at(cx, 0, 0));
    Mesh &m = q.of(K::Stone), &c = q.of(K::Metal);
    for (float s : { -1.0f, 1.0f }) {
        crate(m, f, cx + s * .68f - .13f, cx + s * .68f + .13f, 0, 1.02f, .0f, .24f, stone, 0);
        crate(m, f, cx + s * .68f - .08f, cx + s * .68f + .08f, .16f, .92f, .24f, .27f, stone * 1.1f, 0);
    }
    crate(m, f, cx - .55f, cx + .55f, .84f, 1.02f, 0, .20f, stone * .95f, 0);
    ball(m, f.at(cx, .93f, .20f), Vec3(.16f, .08f, .05f), stone * 1.1f, 5, 9);
    crate(m, f, cx - .90f, cx + .90f, 1.02f, 1.09f, 0, .32f, stone * 1.05f, 0);
    panel(q.of(K::Brick), f, cx - .55f, cx + .55f, 0, .84f, .012f, kSlate * .6f);
    crate(q.of(K::Stone), f, cx - .75f, cx + .75f, .0f, .02f, .24f, .62f, kSlate, 0);
    for (int i = 0; i < 7; ++i)
        rod(c, f.at(cx - .30f + .10f * (float)i, .06f, .20f), f.at(cx - .30f + .10f * (float)i, .24f, .20f), .008f, .008f, kIron, 4);
    for (float y : { .08f, .22f }) rod(c, f.at(cx - .32f, y, .20f), f.at(cx + .32f, y, .20f), .010f, .010f, kIron, 4);
    for (int i = 0; i < 4; ++i) {
        const Vec3 a = f.at(cx - .24f + .12f * (float)i, .13f + .05f * (float)(i & 1), .11f), d = (f.r * .13f + f.n * (.02f * (float)(i - 1)));
        rod(q.of(K::Planks), a - d, a + d, .04f, .035f, kOldWood * .6f, 6);
        if (fire) ball(q.glow, a + kUp * (.09f + .03f * (float)(i % 3)), Vec3(.05f, .10f, .03f), Vec3(1.0f, .42f, .08f), 3, 5);
    }
    if (fire) w.h.lamp(f.at(cx, .55f, .55f), 26, 5, Vec3(1.0f, .50f, .20f));
    solidOn(w.s, f, cx - .81f, cx + .81f, 0, 1.09f, 0, .28f, Surface::Stone);
}

}}    // namespace pm::kingsin
