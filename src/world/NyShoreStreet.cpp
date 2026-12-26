// NyShoreStreet.cpp - Surf Row: nineteen shops one can walk into, no two fronts alike,
// and in the middle the terminus, where the line to town ends at the sea.
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
namespace {
enum class Sells { Suits, Taffy, Bread, Shells, Discs, Books, Toys, Fortune, Ink, Bikes, Drinks, Barber };
struct Shop {
    float x0, x1;
    const char* name;
    Sells what;
    int kind;
    int front;
    float high;
};    // kind: ShopKind, or -1: nothing sold by the game yet
const Shop kShops[] = {
    { 2761, 2773, "SALT N SALVE", Sells::Barber, 6, 0, 7.4f },
    { 2773, 2787, "TIDE TABLES", Sells::Books, 10, 1, 8.6f },
    { 2787, 2799, "OTTER TOGS", Sells::Suits, 12, 2, 6.8f },
    { 2799, 2815, "PULLED TAFFY", Sells::Taffy, 0, 3, 7.8f },
    { 2815, 2827, "LOW NOTE", Sells::Discs, 11, 1, 9.0f },
    { 2827, 2843, "THE RUSTY ANCHOR", Sells::Drinks, 5, 0, 8.0f },
    { 2843, 2855, "MADAM ZEPHYR", Sells::Fortune, -1, 2, 6.6f },
    { 2855, 2871, "SUNNY BUNS", Sells::Bread, 4, 3, 7.4f },
    { 2871, 2883, "SHE SELLS", Sells::Shells, -1, 0, 8.4f },
    { 2883, 2899, "WIND UP TOYS", Sells::Toys, -1, 1, 9.2f },
    { 2899, 2911, "BLUE HERON INK", Sells::Ink, -1, 2, 7.0f },
    { 2911, 2927, "SPOKES", Sells::Bikes, 11 + 4, 3, 7.8f },
    { 2927, 2939, "THE LAST TOWEL", Sells::Suits, 12, 1, 6.8f },
    { 2939, 2955, "FIZZ CORNER", Sells::Drinks, 1, 0, 8.8f },
    { 2955, 2971, "BUOY MEETS GULL", Sells::Toys, -1, 3, 7.4f },
    { 2971, 2987, "SECOND TIDE", Sells::Suits, 19, 2, 8.2f },
    { 3081, 3097, "NIGHT OWL EATS", Sells::Bread, 1, 0, 7.6f },
    { 3097, 3113, "DRIFTWOOD DISCS", Sells::Discs, 11, 1, 8.6f },
    { 3113, 3131, "THE SAND BAR", Sells::Drinks, 5, 3, 7.8f },
};
constexpr int kShopCount = (int)(sizeof(kShops) / sizeof(kShops[0]));

void goods(Hand& q, const Shop& p, float w, float d, uint32_t& rng) {
    // Counter at the back to one side, the goods along the walls and in the window.
    const Vec3 tone = paintOf(p.front * 2 + (int)p.what);
    const bool bar = p.what == Sells::Drinks;
    const float cx = bar ? 0 : -w * .35f, ch = bar ? w - 2.2f : 1.8f;
    q.counter(cx, -d + 3.0f, ch, .32f, tone * .8f, hue::timber * 1.8f);
    q.turned(S::GoldLeaf, cx + ch * .5f, 1.07f, -d + 3.0f, { { .16f, 0 }, { .16f, .16f }, { .10f, .28f }, { 0, .29f } }, hue::gold, 8);
    for (float e : { -1.0f, 1.0f })
        if (!bar) {    // shelving on both side walls
            Hand r = q.in(e * (w - .45f), 0, -.5f * d + .6f, e > 0 ? -HALF_PI : HALF_PI);
            const float half = .5f * d - 2.6f;
            r.solid(0, 1.0f, 0, half, 1.0f, .22f);
            for (int k = 0; k < 4; ++k) r.box(S::Planks, 0, .35f + .55f * (float)k, 0, half, .02f, .22f, hue::plank);
            for (float x : { -half, 0.0f, half }) r.box(S::Planks, x, 1.05f, -.02f, .025f, 1.05f, .22f, hue::plank * .9f);
            const int across = (int)(half / .23f);
            for (int k = 0; k < 4; ++k)
                for (int i = 0; i < across; ++i) {
                    const float x = -half + .2f + (2 * half - .4f) * (float)i / (float)(across - 1), y = .37f + .55f * (float)k;
                    const Vec3 c = paintOf(dice(rng, 10)) * pick(rng, .7f, 1.1f);
                    switch (p.what) {
                    case Sells::Books:
                    case Sells::Discs:
                        r.box(S::Plaster, x, y + (p.what == Sells::Books ? .14f : .16f), 0, .045f,
                            p.what == Sells::Books ? pick(rng, .10f, .15f) : .16f, .14f, c);
                        break;
                    case Sells::Suits: r.box(S::Plaster, x, y + .06f + .03f * (float)(i % 3), 0, .13f, .06f + .03f * (float)(i % 3), .15f, c); break;
                    case Sells::Taffy:
                        r.turned(S::Metal, x, y, 0, { { .09f, 0 }, { .10f, .22f }, { .06f, .27f }, { .07f, .31f }, { 0, .32f } }, c, 8);
                        break;
                    case Sells::Bread: r.orb(S::Plaster, x, y + .07f, 0, .12f, .07f, .14f, hue::plank * pick(rng, 1.2f, 1.7f), 4, 8); break;
                    case Sells::Shells:
                        if (i & 1) r.orb(S::Plaster, x, y + .07f, 0, .11f, .07f, .10f, lerp(hue::cream, hue::pink, rnd(rng)), 4, 8);
                        else
                            r.turned(S::Plaster, x, y, 0, { { .07f, 0 }, { .10f, .08f }, { .05f, .18f }, { .01f, .28f } },
                                lerp(hue::cream, hue::plank, rnd(rng)), 7);
                        break;
                    case Sells::Toys:
                        if (dice(rng, 2)) {
                            r.orb(S::Plaster, x, y + .12f, 0, .10f, .12f, .10f, c, 4, 7);
                            r.orb(S::Plaster, x, y + .29f, .01f, .08f, .08f, .08f, c, 4, 7);
                        } else {
                            r.box(S::Plaster, x, y + .09f, 0, .11f, .06f, .07f, c);
                            for (float u : { -.07f, .07f }) r.orb(S::Moulded, x + u, y + .035f, .06f, .035f, .035f, .02f, hue::black, 3, 7);
                        }
                        break;
                    case Sells::Bikes: r.turned(S::Metal, x, y, 0, { { .07f, 0 }, { .07f, .14f }, { .03f, .18f }, { 0, .19f } }, c, 7); break;
                    default:
                        r.turned(S::Plaster, x, y, 0, { { .055f, 0 }, { .055f, .16f }, { .02f, .22f }, { .02f, .27f }, { 0, .28f } }, c, 7);
                        break;
                    }
                }
        }
    switch (p.what) {
    case Sells::Drinks:
        for (int k = 0; k < 3; ++k) {
            q.box(S::Planks, 0, 1.2f + .45f * (float)k, -d + .75f, w - 2.4f, .025f, .16f, hue::timber * 1.6f);
            for (int i = 0; i < 26; ++i)
                q.turned(S::Metal, lerpf(-w + 2.7f, w - 2.7f, (float)i / 25), 1.22f + .45f * (float)k, -d + .75f,
                    { { .04f, 0 }, { .04f, .19f }, { .015f, .26f }, { .015f, .33f }, { 0, .34f } }, paintOf(dice(rng, 10)) * .8f, 6);
        }
        for (float x = -w + 3; x < w - 2.5f; x += 1.15f) q.stool(x, -d + 4.0f, hue::red);
        for (float x : { -w + 2.2f, 0.0f, w - 2.2f })
            for (float z : { -4.0f, -8.2f })
                if (x != 0) q.table(x, z, hue::iron * 2, false, tone);
        break;
    case Sells::Suits:
        for (int r = 0; r < 2; ++r) {
            const float z = -4.0f - 4.5f * (float)r;
            q.bar(S::Brushed, Vec3(-2.0f, 1.5f, z), Vec3(2.0f, 1.5f, z), .018f, hue::steel);
            for (float x : { -1.9f, 1.9f }) q.bar(S::Brushed, Vec3(x, 0, z), Vec3(x, 1.5f, z), .018f, hue::steel);
            for (int i = 0; i < 22; ++i) {
                const float x = -1.75f + .166f * (float)i;
                q.cloth(S::Plaster, Vec3(x, 1.45f, z - .22f), Vec3(x, 1.45f, z + .22f), Vec3(x + .03f, .75f - .1f * (float)(i % 3), z + .19f),
                    Vec3(x + .03f, .75f - .1f * (float)(i % 3), z - .19f), paintOf(dice(rng, 10)));
            }
            q.solid(0, .8f, z, 2.0f, .8f, .25f);
        }
        break;
    case Sells::Discs:
    case Sells::Books:
        for (float x : { -1.7f, 1.7f }) {
            q.wall(S::Wood, x, .42f, -6.0f, .8f, .42f, 2.4f, tone * .7f);
            for (int i = 0; i < 44; ++i)
                q.box(S::Plaster, x + (i % 2 ? .38f : -.38f), .92f, -8.2f + .10f * (float)i, .30f, .10f + .02f * (float)(i % 3), .015f,
                    paintOf(dice(rng, 10)));
        }
        break;
    case Sells::Bikes:
        for (int i = 0; i < 5; ++i) {
            Hand b = q.in(-2.2f + 1.1f * (float)i, 0, -5.5f, .25f);
            for (float z : { -.5f, .5f }) {
                for (int k = 0; k < 12; ++k) {
                    const float a = .5236f * (float)k, c = a + .5236f;
                    b.bar(S::Metal, Vec3(0, .34f + .33f * std::cos(a), z + .33f * std::sin(a)),
                        Vec3(0, .34f + .33f * std::cos(c), z + .33f * std::sin(c)), .016f, hue::black * 2);
                }
            }
            const Vec3 c = paintOf(i * 3);
            b.bar(S::Metal, Vec3(0, .34f, -.5f), Vec3(0, .85f, -.18f), .016f, c);
            b.bar(S::Metal, Vec3(0, .85f, -.18f), Vec3(0, .82f, .36f), .016f, c);
            b.bar(S::Metal, Vec3(0, .30f, 0), Vec3(0, .82f, .36f), .018f, c);
            b.bar(S::Metal, Vec3(0, .30f, 0), Vec3(0, .85f, -.18f), .016f, c);
            b.bar(S::Metal, Vec3(0, .34f, .5f), Vec3(0, .98f, .34f), .016f, c);
            b.bar(S::Brushed, Vec3(-.28f, .99f, .30f), Vec3(.28f, .99f, .30f), .014f, hue::steel);
            b.box(S::Moulded, 0, .92f, -.20f, .07f, .03f, .13f, hue::black * 2);
        }
        q.solid(0, .5f, -5.5f, 2.6f, .5f, .8f);
        break;
    case Sells::Fortune:
        for (int i = 0; i < 12; ++i) {
            const float a = .5236f * (float)i, b = a + .5236f;
            for (float f : { 1.0f, -1.0f })
                nymesh::tri(q.of(S::Plaster), kUp * f, q.f.p(2.4f * std::sin(a), 3.6f, -6 + 2.4f * std::cos(a)),
                    q.f.p(2.4f * std::sin(b), 3.6f, -6 + 2.4f * std::cos(b)), q.f.p(0, 4.4f, -6), i & 1 ? hue::plum : hue::gold * .7f);
        }
        q.turned(S::Plaster, 0, 0, -6, { { .8f, 0 }, { .62f, .72f }, { 0, .73f } }, hue::plum, 14);
        q.solid(0, .37f, -6, .6f, .37f, .6f);
        q.orb(S::Metal, 0, .93f, -6, .17f, .17f, .17f, hue::pane * 4, 8, 12);
        block(q.glow(), q.f.p(0, .93f, -5.83f), q.f.r * .03f, kUp * .03f, q.f.f * .01f, Vec3(.5f, .3f, .9f));
        q.lamp(0, 2.6f, -6, hue::rose, 60, 5, true);
        break;
    case Sells::Ink:
    case Sells::Barber:
        for (int i = 0; i < 3; ++i) {
            const float z = -3.6f - 2.3f * (float)i;
            q.turned(S::Brushed, 1.2f, 0, z, { { .34f, 0 }, { .34f, .04f }, { .07f, .1f }, { .07f, .45f } }, hue::steel, 10);
            q.box(S::Moulded, 1.2f, .55f, z, .28f, .09f, .28f, hue::red);
            q.box(S::Moulded, 1.2f - .30f, .98f, z, .06f, .42f, .26f, hue::red);
            q.box(S::Brushed, 1.2f, .74f, z - .30f, .24f, .03f, .04f, hue::steel);
            q.box(S::Brushed, 1.2f, .74f, z + .30f, .24f, .03f, .04f, hue::steel);
            q.solid(1.2f, .5f, z, .3f, .5f, .32f);
        }
        break;
    case Sells::Taffy:
        q.box(S::Brushed, 0, 1.0f, -5, .5f, .9f, .3f, hue::steel);
        q.solid(0, 1.0f, -5, .5f, 1.0f, .3f);
        break;
    default:
        q.wall(S::Wood, 0, .4f, -5.5f, 1.4f, .4f, .9f, tone);
        for (int i = 0; i < 24; ++i)
            q.orb(S::Plaster, -1.1f + .44f * (float)(i % 6), .87f, -6.1f + .4f * (float)(i / 6), .15f, .08f, .13f, paintOf(dice(rng, 10)), 4, 7);
        break;
    }
}
}

void surfRow(Sheets& s) {
    uint32_t rng = 0x50AFu;
    for (int n = 0; n < kShopCount; ++n) {
        const Shop& p = kShops[n];
        const float w = .5f * (p.x1 - p.x0) - .02f, d = 17.0f;
        Hand h(s, s.wide, Frame(Vec3(.5f * (p.x0 + p.x1), 0, kRowZ1), PI)), q(s, s.fine, h.f);
        Shell b;
        b.half = w;
        b.deep = d;
        b.high = p.high;
        b.skin = p.front == 0 ? S::Brick : p.front == 3 ? S::Wood : S::Plaster;
        const Vec3 body = p.front == 0   ? hue::brick * (n & 1 ? 1.0f : .8f)
                          : p.front == 1 ? paintOf(n * 3 + 1) * .55f + hue::white * .42f
                          : p.front == 2 ? hue::cream
                                         : paintOf(n * 3 + 2) * .7f + hue::white * .15f;
        b.out = body;
        b.in = paintOf(n + 4) * .25f + hue::cream * .8f;
        b.floor = n & 1 ? hue::tile : hue::plank;
        b.ambient = .55f;
        b.muffle = .4f;
        b.name = p.name;
        // The door in the middle or at a side, a window either hand of it.
        const float L = 2 * w, dx = p.front & 1 ? .5f * L : p.front == 0 ? 2.4f : L - 2.4f;
        if (dx - 1.0f > 2.5f) b.front.push_back({ .7f, dx - 1.0f, .62f, 3.0f });
        b.front.push_back({ dx - .75f, dx + .75f, 0, 2.7f });
        if (L - dx - 1.0f > 2.5f) b.front.push_back({ dx + 1.0f, L - .7f, .62f, 3.0f });
        shell(h, b);
        const Vec3 trim = paintOf(n * 7 + 3);
        for (const Hole& o : b.front)
            if (o.y0 > .1f) {
                const float a = -w + o.x0, c = -w + o.x1;
                for (float x : { a, .5f * (a + c), c }) h.box(S::Metal, x, 1.8f, -.12f, .035f, 1.2f, .05f, trim);
                h.box(S::Wood, .5f * (a + c), .60f, .02f, .5f * (c - a) + .06f, .04f, .20f, trim);
                for (float x = a + .5f; x < c - .3f; x += .85f) {
                    const Vec3 g = paintOf(dice(rng, 10));
                    q.box(S::SignBoard, x, .74f, -.65f, .30f, .10f, .26f, hue::white);
                    if (dice(rng, 2)) {
                        q.orb(S::Plaster, x, 1.06f, -.65f, .19f, .21f, .17f, g, 5, 8);
                        q.orb(S::Plaster, x, 1.36f, -.65f, .11f, .11f, .11f, g * .8f, 4, 7);
                    } else q.turned(S::Plaster, x, .84f, -.65f, { { .13f, 0 }, { .19f, .25f }, { .10f, .5f }, { .12f, .6f }, { 0, .61f } }, g, 9);
                }
            }
        // A name over it: neon on a board, or letters on the wall; an awning on every second.
        if (n % 3 == 0) h.board(p.name, 0, 3.95f, .12f, std::min(w - .4f, 4.8f), .5f, trim * .5f, bulbOf(n), n % 6);
        else {
            h.box(S::Wood, 0, 3.75f, .06f, w - .2f, .42f, .06f, trim);
            h.neon(p.name, 0, 3.52f, .15f, std::min(.55f, 1.6f * w / textWidth(p.name, 1.0f)), bulbOf(n));
        }
        if (n % 2) h.awning(-w + .4f, w - .4f, 3.3f, 2.75f, .1f, 1.3f, trim, hue::white);
        // Above: the upper floor's windows, each front its own top.
        const int panes = std::max(3, (int)(L / 2.6f));
        for (int i = 0; i < panes; ++i) {
            const float x = lerpf(-w + 1.4f, w - 1.4f, (float)i / (float)(panes - 1));
            if (p.high > 6.7f) {
                h.box(S::Metal, x, 5.35f, .02f, .5f, .68f, .03f, hue::pane);
                for (float e : { -.56f, .56f }) h.box(S::SignBoard, x + e, 5.35f, .05f, .06f, .78f, .05f, hue::white);
                for (float e : { -.76f, .76f }) h.box(S::SignBoard, x, 5.35f + e, .06f, .66f, .06f, .08f, hue::white);
                h.box(S::SignBoard, x, 5.35f, .06f, .5f, .03f, .02f, hue::white);
            }
        }
        switch (p.front) {
        case 0:
            h.box(S::Stone, 0, p.high - .35f, .16f, w, .12f, .20f, hue::stone);
            for (float x = -w + .3f; x < w; x += .8f) h.box(S::Stone, x, p.high - .58f, .12f, .10f, .12f, .14f, hue::stone);
            break;
        case 1: {
            const int k = 10;
            for (int i = 0; i < k; ++i) {
                const float a = PI * (float)i / k, c = PI * (float)(i + 1) / k;
                const Vec3 u(-w * .6f * std::cos(a), p.high + .12f + 1.6f * std::sin(a), -.12f),
                    v(-w * .6f * std::cos(c), p.high + .12f + 1.6f * std::sin(c), -.12f);
                for (float f : { 1.0f, -1.0f })
                    nymesh::tri(h.of(S::Plaster), h.f.f * f, h.f.p(0, p.high + .1f, -.12f + f * .10f), h.f.p(u.x, u.y, u.z + f * .10f),
                        h.f.p(v.x, v.y, v.z + f * .10f), body * .95f);
                h.bar(S::Stone, u + Vec3(0, 0, .03f), v + Vec3(0, 0, .03f), .10f, hue::white);
            }
            h.orb(S::Plaster, 0, p.high + .8f, .0f, .5f, .5f, .08f, trim, 6, 14);
            break;
        }
        case 2:
            for (int i = 0; i < 5; ++i)
                h.box(S::Plaster, 0, p.high + .35f + .4f * (float)i, -.15f, w * (.62f - .12f * (float)i), .2f, .15f, i & 1 ? trim : hue::cream);
            for (float x : { -w + .4f, w - .4f }) h.box(S::Plaster, x, .5f * p.high + .5f, .06f, .22f, .5f * p.high + .4f, .10f, trim);
            break;
        default: h.gable(S::Metal, 0, p.high + .1f, -2.6f, w - .1f, 2.7f, 1.5f, .25f, hue::pitch * 1.6f, S::Wood, body); break;
        }
        {
            Hand g(s, s.tiny, h.f);
            goods(g, p, w - .25f, d, rng);
        }
        for (float z : { -4.5f, -11.5f }) q.lamp(0, std::min(p.high - 1.0f, 4.4f), z, hue::warm, 200, 10, true);
        q.lamp(0, 3.0f, 1.0f, hue::warm, 130, 8);
        const bool bar = p.what == Sells::Drinks;
        if (p.kind >= 0) q.place(NyUse::Shop, bar ? 0 : -w * .35f, 0, -d + 4.1f, 1.8f, PI, p.name, p.kind);
        else
            q.place(NyUse::Look, -w * .35f, 0, -d + 4.1f, 1.5f, PI,
                p.what == Sells::Fortune ? "You will come to a railing, and lean on it"
                : p.what == Sells::Ink   ? "Anchors half price if it was your idea"
                                         : "Everything you can see was once in the sea");
    }
}

// ================================= the terminus =================================
// A front of glazed tile with three arches and a clock, a hall under a vault, and behind
// it two short platforms with the buffers the sea looks at. No timetable here is the
// elevated's: the train that stands in it is a shed's old set, open to walk through.
void terminus(Sheets& s) {
    const Plot& p = kTerminus;
    const float w = .5f * (p.x1 - p.x0), hall = 22.0f, d = p.z1 - p.z0, high = 9.0f;
    Hand h(s, s.wide, Frame(Vec3(.5f * (p.x0 + p.x1), 0, p.z0), PI)), q(s, s.fine, h.f);
    Shell b;
    b.half = w;
    b.deep = hall;
    b.high = high;
    b.thick = .5f;
    b.skin = S::Stone;
    b.out = hue::cream;
    b.in = hue::tile;
    b.floor = hue::stone * 1.2f;
    b.ambient = .55f;
    b.muffle = .3f;
    b.name = "Surf Row Terminus";
    for (float x : { 14.0f, 38.5f, 63.0f }) {
        b.front.push_back({ x, x + 11.0f, 0, 5.6f });
        b.back.push_back({ x, x + 11.0f, 0, 4.4f });
    }
    shell(h, b);
    // Bands of tile, a frieze of waves and fish, arches in the holes, a clock in a broken gable.
    for (int i = 0; i < 4; ++i) {
        const float x = i == 0 ? -37.0f : i == 1 ? -12.3f : i == 2 ? 12.3f : 37.0f, hw = i == 0 || i == 3 ? 6.9f : 6.6f;
        for (int k = 0; k < 3; ++k)
            h.box(S::Stone, x, .5f + .06f + 1.0f * (float)k, .04f, hw, .5f - .03f, .05f,
                k == 0 ? hue::green * .8f : hue::teal * (.9f + .1f * (float)k));
        h.box(S::Metal, x, 4.4f, .05f, 2.0f, 1.0f, .04f, hue::pane);
        for (float e : { -2.1f, 0.0f, 2.1f }) h.box(S::Stone, x + e, 4.4f, .10f, .10f, 1.1f, .08f, hue::cream);
        for (float e : { 3.35f, 5.45f }) h.box(S::Stone, x, e, .10f, 2.3f, .10f, .10f, hue::cream);
    }
    for (float x : { -24.5f, 0.0f, 24.5f }) {
        const int n = 12;
        for (int i = 0; i < n; ++i) {
            const float a = PI * (float)i / n, c = PI * (float)(i + 1) / n;
            const Vec3 u(x - 5.5f * std::cos(a), 3.2f + 2.4f * std::sin(a), 0), v(x - 5.5f * std::cos(c), 3.2f + 2.4f * std::sin(c), 0);
            facing(h.of(S::Stone), h.f.f, h.f.p(u.x, u.y, -.02f), h.f.p(v.x, v.y, -.02f), h.f.p(v.x, 5.65f, -.02f), h.f.p(u.x, 5.65f, -.02f),
                hue::cream);
            facing(h.of(S::Stone), -h.f.f, h.f.p(u.x, u.y, -.45f), h.f.p(v.x, v.y, -.45f), h.f.p(v.x, 5.65f, -.45f), h.f.p(u.x, 5.65f, -.45f),
                hue::cream);
            facing(h.of(S::Stone), h.f.d(x - .5f * (u.x + v.x), 3.2f - .5f * (u.y + v.y), 0), h.f.p(u.x, u.y, 0), h.f.p(v.x, v.y, 0),
                h.f.p(v.x, v.y, -.5f), h.f.p(u.x, u.y, -.5f), hue::green);
            h.bar(S::Stone, Vec3(u.x, u.y, .06f), Vec3(v.x, v.y, .06f), .13f, i % 3 ? hue::green : hue::gold);
            if (i % 2) h.bulb(u.x, u.y, .28f, i, 0);
        }
        q.neon(x < -1 ? "TO THE TOWN" : x > 1 ? "TO THE TRAINS" : "TO THE SEA", x, 5.85f, .1f, .42f, bulbOf(2));
        h.lamp(x, 4.9f, 1.8f, hue::warm, 330, 13);
    }
    for (int i = 0; i < 44; ++i) {
        const float x = -w + 1.0f + 2.0f * (float)i;
        h.orb(S::Stone, x, 7.35f, .04f, .95f, .42f + .10f * (float)(i % 2), .10f, i & 1 ? hue::blue * 1.4f : hue::sky, 4, 9);
        if (i % 5 == 2) {
            h.orb(S::Stone, x, 8.1f, .06f, .8f, .28f, .10f, hue::orange, 5, 10);
            nymesh::tri(h.of(S::Stone), h.f.f, h.f.p(x + .7f, 8.1f, .08f), h.f.p(x + 1.2f, 8.42f, .08f), h.f.p(x + 1.2f, 7.8f, .08f), hue::orange);
        }
    }
    for (float y : { 6.7f, 8.75f }) h.box(S::Stone, 0, y, .12f, w, .10f, .16f, hue::green);
    h.box(S::Stone, 0, 10.6f, -.6f, 7.0f, 1.5f, .6f, hue::cream);
    h.gable(S::Metal, 0, 12.1f, -.6f, 7.0f, .8f, .8f, .2f, hue::green, S::Stone, hue::cream);
    h.pole(S::Metal, Vec3(0, 10.7f, 0), Vec3(0, 10.7f, .14f), 1.25f, hue::white, 26);
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12;
        h.bar(S::Metal, Vec3(1.0f * std::sin(a), 10.7f + 1.0f * std::cos(a), .16f), Vec3(1.15f * std::sin(a), 10.7f + 1.15f * std::cos(a), .16f),
            .03f, hue::black);
    }
    for (float x : { -26.0f, 26.0f })
        h.neon(x < 0 ? "SURF ROW" : "TERMINUS", x, 9.6f, .3f, 1.5f, bulbOf(1), .06f), h.box(S::Ironwork, x, 9.4f, .2f, 7.0f, .06f, .06f, hue::iron);
    for (float x : { -w + 1.5f, w - 1.5f }) {
        h.turned(S::Stone, x, high, -1.2f, { { 1.3f, 0 }, { 1.3f, 1.6f }, { 1.5f, 1.8f }, { 1.1f, 2.4f }, { .5f, 3.4f }, { .1f, 4.2f }, { 0, 4.3f } },
            hue::green, 14);
        h.flag(x, 13.2f, -1.2f, 2.6f, hue::red, 0);
    }
    // The hall: booths, boards, benches back to back, a mosaic of the shore in the floor.
    for (float x : { -31.0f, 31.0f }) {
        q.wall(S::Wood, x, 1.3f, -hall + 3.0f, 4.0f, 1.3f, 1.2f, hue::green * .8f);
        q.box(S::Wood, x, 2.75f, -hall + 3.0f, 4.2f, .15f, 1.4f, hue::gold * .8f);
        for (float e : { -2.4f, 0.0f, 2.4f }) {
            q.box(S::Metal, x + e, 1.6f, -hall + 4.22f, .7f, .5f, .02f, hue::pane);
            for (int i = 0; i < 6; ++i) q.box(S::GoldLeaf, x + e - .5f + .2f * (float)i, 1.6f, -hall + 4.26f, .012f, .5f, .012f, hue::gold);
            q.box(S::Brushed, x + e, 1.05f, -hall + 4.35f, .6f, .02f, .14f, hue::steel);
        }
        q.neon("TICKETS", x, 2.95f, -hall + 4.25f, .4f, bulbOf(0));
        q.place(NyUse::Look, x, 0, -hall + 5.2f, 1.6f, PI, "Every train from here goes the same way");
    }
    q.box(S::Metal, 0, 6.3f, -hall + .9f, 6.0f, .9f, .10f, hue::black * 2);
    q.neon("NEXT TRAIN WHEN THE SEA SAYS SO", 0, 6.4f, -hall + 1.02f, .30f, bulbOf(0));
    q.neon("MIND THE SAND", 0, 5.7f, -hall + 1.02f, .30f, bulbOf(3));
    for (float x : { -12.0f, 12.0f })
        for (float z : { -8.0f, -13.0f })
            for (float e : { -1.0f, 1.0f })
                for (float u : { -1.1f, 1.1f }) {
                    const Vec3 at = h.f.p(x + u, 0, z + e * .4f);
                    bench(s.out, s.fine.at(at), at, e > 0 ? PI : 0.0f, hue::timber * 1.7f, hue::iron);
                }
    for (int r = 1; r < 6; ++r)
        for (int i = 0; i < 28; ++i) {
            const float a = TWO_PI * (float)i / 28, c = TWO_PI * (float)(i + 1) / 28, r0 = .55f * (float)r, r1 = r0 + .52f;
            facing(q.of(S::Stone), kUp, q.f.p(r0 * std::sin(a), .026f, -10.5f + r0 * std::cos(a)),
                q.f.p(r1 * std::sin(a), .026f, -10.5f + r1 * std::cos(a)), q.f.p(r1 * std::sin(c), .026f, -10.5f + r1 * std::cos(c)),
                q.f.p(r0 * std::sin(c), .026f, -10.5f + r0 * std::cos(c)),
                r == 5            ? hue::gold
                : r == 4          ? hue::navy
                : (i / 2 + r) % 2 ? hue::teal
                                  : hue::cream);
        }
    for (float x : { -33.0f, -16.5f, 0.0f, 16.5f, 33.0f })
        for (float z : { -6.0f, -16.0f }) {
            q.bar(S::Ironwork, Vec3(x, high - .5f, z), Vec3(x, 6.6f, z), .02f, hue::iron);
            q.turned(S::Metal, x, 6.5f, z, { { .7f, 0 }, { .6f, .12f }, { .08f, .22f }, { 0, .22f } }, hue::green, 14);
            q.globe(x, 6.4f, z, .24f, hue::warm, 260, 14, true);
        }
    // The shed: a roof of ribs over two platforms and two tracks, open to the north.
    const float z0 = -hall, z1 = -d, mid = .5f * (z0 + z1);
    for (int k = 0; k <= 5; ++k)
        for (int i = 0; i < 14; ++i) {
            const float z = lerpf(z0 - .3f, z1 + .3f, (float)k / 5), a = PI * (float)i / 14, c = PI * (float)(i + 1) / 14;
            auto rim = [&](float u, float zz) { return Vec3(-std::cos(u) * (w - 2), 5.2f + 5.5f * std::sin(u), zz); };
            h.bar(S::Metal, rim(a, z), rim(c, z), .16f, hue::green * .7f);
            if (k == 5) continue;
            const float zn = lerpf(z0 - .3f, z1 + .3f, (float)(k + 1) / 5);
            if (i % 3 != 1)
                h.cloth(S::Brushed, rim(a, z) + kUp * .30f, rim(c, z) + kUp * .30f, rim(c, zn) + kUp * .30f, rim(a, zn) + kUp * .30f, hue::steel * .8f);
        }
    for (float x : { -w + 2, w - 2 })
        for (int k = 0; k <= 5; ++k) {
            const float z = lerpf(z0 - .3f, z1 + .3f, (float)k / 5);
            h.box(S::Metal, x, 2.6f, z, .18f, 2.6f, .18f, hue::green * .7f);
            h.solid(x, 2.6f, z, .18f, 2.6f, .18f, Surface::Metal);
        }
    for (float x : { -24.5f, 0.0f, 24.5f }) {    // three platforms, 1.05 m up, a ramp from the hall
        h.wall(S::Stone, x, .525f, mid - 1.8f, 6.0f, .525f, .5f * (d - hall) - 1.8f, hue::stone, Surface::Stone);
        h.floor(S::Pavement, x - 6, z1, x + 6, z0 - 3.6f, 1.056f, hue::stone * 1.1f);
        for (float e : { -1.0f, 1.0f }) h.floor(S::Stone, x + e * 5.7f - .2f, z1, x + e * 5.7f + .2f, z0 - 3.6f, 1.06f, hue::yellow);
        for (int i = 0; i < 7; ++i)
            h.solid(x, .075f * (float)(i + 1), z0 - .7f - .48f * (float)i, 5.0f, .075f * (float)(i + 1), .26f, Surface::Stone);
        facing(h.of(S::Pavement), kUp + h.f.f * .3f, h.f.p(x - 5, .02f, z0 - .4f), h.f.p(x + 5, .02f, z0 - .4f), h.f.p(x + 5, 1.056f, z0 - 3.7f),
            h.f.p(x - 5, 1.056f, z0 - 3.7f), hue::stone);
        for (float z : { z0 - 9, z0 - 20 }) {
            h.pole(S::Metal, Vec3(x, 1.05f, z), Vec3(x, 5.2f, z), .10f, hue::green, 8);
            h.solid(x, 3, z, .11f, 2, .11f, Surface::Metal);
            q.box(S::Metal, x, 4.2f, z, 1.4f, .22f, .12f, hue::navy);
            for (int e = 0; e < 2; ++e) {
                Hand g = q.in(x, 0, z + (e ? -.125f : .125f), e ? PI : 0);
                g.words("SURF ROW", 0, 4.1f, 0, .22f, hue::white);
            }
            q.lamp(x + .45f, 4.9f, z, hue::warm, 230, 13);
            const Vec3 at = h.f.p(x + 1.7f, 1.05f, z);
            bench(s.out, s.fine.at(at), at, HALF_PI, hue::timber * 1.7f, hue::iron);
        }
    }
    for (float x : { -12.25f, 12.25f }) {
        h.floor(S::Asphalt, x - 6.2f, z1, x + 6.2f, z0 - .5f, .03f, hue::stone * .6f);
        for (float z = z1 + .4f; z < z0 - 2.0f; z += .75f)
            for (float t : { -4.6f, 4.6f }) q.box(S::Planks, x + t, .08f, z, 1.25f, .06f, .11f, hue::timber);
        for (float t : { -4.6f, 4.6f }) {
            for (float e : { -.72f, .72f }) h.bar(S::Brushed, Vec3(x + t + e, .20f, z1), Vec3(x + t + e, .20f, z0 - 2.0f), .045f, hue::steel);
            h.wall(S::SignBoard, x + t, .85f, z0 - 1.7f, 1.3f, .22f, .16f, hue::red);
            for (float e : { -.8f, .8f }) {
                h.bar(S::Ironwork, Vec3(x + t + e, 0, z0 - 1.6f), Vec3(x + t + e, 1.1f, z0 - 1.6f), .10f, hue::iron);
                h.pole(S::Ironwork, Vec3(x + t + e, .85f, z0 - 1.85f), Vec3(x + t + e, .85f, z0 - 2.2f), .16f, hue::iron, 9);
            }
            block(q.glow(), q.f.p(x + t, 1.25f, z0 - 1.7f), q.f.r * .09f, kUp * .09f, q.f.f * .09f, Vec3(.9f, .1f, .05f));
        }
        h.fence(x - 6.1f, z0 - .8f, x + 6.1f, z0 - .8f, 1.1f, hue::green, 2);
    }
    // One old car stands at the middle platform's west side, its doors open: benches of cane, straps, enamel.
    const float cx = -7.65f, cz = mid - 2.0f, len = 11.5f, half = 1.45f, fl = 1.10f;
    Hand c = q.in(cx, 0, cz);
    c.wall(S::Ironwork, 0, fl - .12f, 0, half, .12f, len, hue::iron, Surface::Metal);
    c.floor(S::Wood, -half, -len, half, len, fl + .012f, hue::rust * 1.2f);
    for (float e : { -1.0f, 1.0f }) {
        for (int i = 0; i < 5; ++i) {
            const float a = -len + 4.6f * (float)i, z = a + 2.3f;
            const bool open = e > 0 && (i == 1 || i == 3);
            if (open) {
                for (float k : { -1.7f, 1.7f }) c.wall(S::Metal, e * half, fl + 1.1f, z + k, .04f, 1.1f, .6f, hue::green * .8f, Surface::Metal);
                continue;
            }
            c.wall(S::Metal, e * half, fl + .45f, z, .04f, .45f, 2.3f, hue::green * .8f, Surface::Metal);
            for (float k : { -2.15f, -.75f, .75f, 2.15f }) c.box(S::Metal, e * half, fl + 1.4f, z + k, .04f, .5f, .15f, hue::green * .8f);
            c.box(S::Metal, e * half, fl + 2.05f, z, .04f, .16f, 2.3f, hue::green * .8f);
            c.box(S::Metal, e * (half + .045f), fl + .72f, z, .01f, .05f, 2.3f, hue::cream);
            c.box(S::Planks, e * (half - .34f), fl + .42f, z, .28f, .05f, 1.9f, hue::plank * 1.5f);
            c.box(S::Planks, e * (half - .10f), fl + .75f, z, .04f, .28f, 1.9f, hue::plank * 1.5f);
            c.solid(e * (half - .34f), fl + .24f, z, .28f, .24f, 1.9f);
        }
        c.wall(S::Metal, 0, fl + 1.1f, e * len, half, 1.1f, .05f, hue::green * .8f, Surface::Metal);
        for (float x : { -.8f, .8f }) c.box(S::Metal, x, fl + 1.5f, e * (len + .06f), .36f, .36f, .02f, hue::pane);
        block(c.glow(), c.f.p(0, fl + 2.0f, e * (len + .07f)), c.f.r * .3f, kUp * .11f, c.f.f * .01f, hue::warm * .9f);
        for (float z : { -8.0f, 8.0f })
            for (float k : { -1.0f, 1.0f }) c.pole(S::Ironwork, Vec3(e * .6f, .62f, z + k), Vec3(e * .8f, .62f, z + k), .42f, hue::iron, 14);
        c.bar(S::GoldLeaf, Vec3(e * .6f, fl + 1.95f, -len + .5f), Vec3(e * .6f, fl + 1.95f, len - .5f), .018f, hue::gold);
        for (float z = -10; z < 10.5f; z += 1.0f) c.bar(S::Plaster, Vec3(e * .6f, fl + 1.95f, z), Vec3(e * .6f, fl + 1.72f, z), .014f, hue::cream);
    }
    for (float z : { -4.6f, 4.6f })
        c.wall(S::Brushed, half + .14f, fl - .05f, z, .14f, .05f, 1.0f, hue::steel, Surface::Metal);    // door sills over the gap
    c.box(S::Metal, 0, fl + 2.28f, 0, half + .08f, .06f, len + .1f, hue::stone);
    c.gable(S::Metal, 0, fl + 2.33f, 0, .7f, len, .22f, .05f, hue::stone, S::Metal, hue::stone);
    for (float z : { -8.0f, 0.0f, 8.0f }) c.lamp(0, fl + 2.1f, z, hue::warm, 60, 6, true);
    c.place(NyUse::Look, 0, fl, 0, 1.2f, 0, "Set 118: forty years to the sea and back");
}
void streetMoves(Moves& m) {
    // The station clock tells the city's time; a barber's pole and a giant top turn; pennants of the gate towers.
    NyPart a;
    block(a.of(S::Metal), Vec3(0, .38f, 0), Vec3(.05f, 0, 0), Vec3(0, .48f, 0), Vec3(0, 0, .012f), hue::black);
    const int hour = m.add(std::move(a), 260);
    NyPart b;
    block(b.of(S::Metal), Vec3(0, .50f, 0), Vec3(.032f, 0, 0), Vec3(0, .62f, 0), Vec3(0, 0, .012f), hue::black);
    const int minute = m.add(std::move(b), 260);
    NyPart p;
    for (int i = 0; i < 20; ++i)
        for (int k = 0; k < 6; ++k) {
            const float a0 = TWO_PI * (float)k / 6 + .3f * (float)i, a1 = a0 + TWO_PI / 6, y = .06f * (float)i;
            const Vec3 u = heading(a0) * .13f, v = heading(a1) * .13f, t = kUp * .06f;
            const Vec3 u1 = heading(a0 + .3f) * .13f, v1 = heading(a1 + .3f) * .13f;
            facing(p.of(S::Plaster), u + v, u + kUp * y, v + kUp * y, v1 + kUp * y + t, u1 + kUp * y + t,
                k % 3 == 0   ? hue::red
                : k % 3 == 1 ? hue::white
                             : hue::blue);
        }
    const int pole = m.add(std::move(p), 120);
    NyPart w;
    for (int i = 0; i < 12; ++i) {
        const float a0 = TWO_PI * (float)i / 12, a1 = a0 + TWO_PI / 12;
        const Vec3 u(std::sin(a0), std::cos(a0), 0), v(std::sin(a1), std::cos(a1), 0);
        beam(w.of(S::GoldLeaf), u * 1.5f, v * 1.5f, .06f, hue::gold);
        beam(w.of(S::Metal), Vec3(), u * 1.5f, .04f, i & 1 ? hue::red : hue::teal);
        ball(w.glow, u * 1.6f, Vec3(.09f, .09f, .09f), bulbOf(i), 3, 5);
    }
    const int wheel = m.add(std::move(w), 330);
    const Frame st(Vec3(kTerminus.mid().x, 0, kTerminus.z0), PI);
    m.piece(st.p(0, 10, 0), 300, [=](const Now& n) {
        const float h12 = std::fmod(n.hour, 12.0f), mi = n.hour - std::floor(n.hour);
        n.put(hour, rolled(st.p(0, 10.7f, .19f), st.yaw(), -TWO_PI * h12 / 12));
        n.put(minute, rolled(st.p(0, 10.7f, .22f), st.yaw(), -TWO_PI * mi));
    });
    m.piece(Vec3(2767, 0, kRowZ1), 130, [=](const Now& n) { n.put(pole, turned(Vec3(2772.6f, 1.5f, kRowZ1 - .35f), -TWO_PI * n.beat(2.4) / 2.4f)); });
    m.piece(Vec3(kGateX, 0, kRowZ0), 380, [=](const Now& n) {
        for (float k : { -1.0f, 1.0f })
            for (float e : { -1.0f, 1.0f })
                n.put(wheel, rolled(Vec3(kGateX + k * (kGateHalf + 1.7f), 13.6f, kRowZ0 - .8f + e * 1.35f), 0, k * TWO_PI * n.beat(7.0) / 7));
    });
}
}    // namespace nyshore
}    // namespace pm
