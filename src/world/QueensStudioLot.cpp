// QueensStudioLot.cpp - the back lot: a street of the old west that is one plank thick,
// a corner of Paris no deeper, a sea in a basin with its own sky, and the yard where what
// was too big for the store has been left out in the rain.
//
// The doors open. Behind them are props of timber, sandbags, and the back of a wall.
#include <array>
#include "QueensStudioKit.h"

namespace pm { namespace queenspart { namespace works {
namespace {
const Vec3 kDust(.44f, .34f, .23f), kSlate(.17f, .19f, .23f), kCream(.62f, .57f, .46f);

// ---- the west ----------------------------------------------------------------
enum class Look { Saloon, Store, Bank, Stable, Hotel, Office };
// One false front, `wide` across, looking along +z over a boardwalk.
void falseFront(Hand h, float wide, float high, Look look, const char* name, const char* under, const Vec3& col, uint32_t seed) {
    Pen &t = h.trim, &k = h.kit; const float w = .5f * wide; const bool barn = look == Look::Stable;
    const Coat front{ K::Planks, col }, back{ K::Planks, kPlank * .8f };
    const float dw = barn ? 1.7f : look == Look::Saloon ? .75f : .55f, dh = barn ? 3.2f : 2.35f;
    std::vector<Way> ways; if (!barn) ways.push_back({ -w + .7f, -w + 2.3f, .95f, 2.4f });
    ways.push_back({ -dw, dw, .16f, dh, look == Look::Bank ? .5f : 0, 1 }); if (!barn) ways.push_back({ w - 2.3f, w - .7f, .95f, 2.4f });
    wallAt(t, -w, w, 0, 3.4f, -.12f, 0, ways, front, back, Surface::Wood);
    std::vector<Way> upper;
    if (high > 6) for (float x : { -.55f * w, 0.0f, .55f * w }) upper.push_back({ x - .5f, x + .5f, 4.4f, 5.9f, look == Look::Hotel ? .3f : 0,
            1 }); else if (barn) upper.push_back({ -.7f, .7f, 3.9f, 5.0f });
    wallAt(t, -w, w, 3.4f, high, -.12f, 0, upper, front, back, Surface::Wood);
    // The lap of the boards; frames; panes with somebody's idea of curtains.
    for (float y = .3f; y < high; y += .30f) { if (y < 3.4f) { float x = -w;
            for (const Way& o : ways) { if (y > o.y0 - .1f && y < o.y1) { k.face(k.of(K::Wood), x, o.a - .1f, y, y + .03f, .008f, col * .7f);
                x = o.b + .1f; } } k.face(k.of(K::Wood), x, w, y, y + .03f, .008f, col * .7f); } }
    for (const auto* l : { &ways, &upper }) for (const Way& o : *l) {
        const Vec3 trim = lerp(col, ink::cream, .75f);
        for (float x : { o.a, o.b }) k.slab(K::Wood, x - .07f, x + .07f, o.y0, o.y1, -.14f, .05f, trim, fSides);
        k.slab(K::Wood, o.a - .12f, o.b + .12f, o.y1 - .03f, o.y1 + .13f, -.02f, .07f, trim, fAll);
        if (o.y0 < .5f) continue; k.slab(K::Wood, o.a - .12f, o.b + .12f, o.y0 - .10f, o.y0, -.02f, .10f, trim, fAll); if (barn) continue;
        for (float q : { 1.0f, -1.0f }) k.face(k.of(K::Metal), o.a, o.b, o.y0, o.y1, -.06f + .005f * q, kPane * 1.5f, q);
        k.slab(K::Wood, .5f * (o.a + o.b) - .02f, .5f * (o.a + o.b) + .02f, o.y0, o.y1, -.09f, -.02f, trim, fSides);
        k.face(k.of(K::Moulded), o.a + .02f, o.a + .3f, o.y0 + .02f, o.y1 - .05f, -.052f, rnd(seed) < .5f ? ink::red * .7f : ink::cream);
        k.face(k.of(K::Moulded), o.b - .3f, o.b - .02f, o.y0 + .02f, o.y1 - .05f, -.052f, ink::cream * .9f);
    }
    // The top: a step, a curve or a gable, by the trade.
    if (barn) { for (float q : { 1.0f, -1.0f }) nymesh::tri(t.of(K::Wood), t.f.z * q, t.at(Vec3(-w, high, q > 0 ? 0 : -.12f)),
            t.at(Vec3(w, high, q > 0 ? 0 : -.12f)), t.at(Vec3(0, high + 2.2f, q > 0 ? 0 : -.12f)), q > 0 ? col : back.col);
        t.slab(K::Planks, -.1f, .1f, high + 1.2f, high + 1.4f, 0, 1.6f, kPlank, fAll & ~fB);
        k.pipe(K::Ironwork, Vec3(0, high - .3f, 1.4f), Vec3(0, high + 1.2f, 1.4f), .02f, ink::iron, 3);
        for (float s : { -1.0f, 1.0f }) { k.slab(K::Wood, s * 2.65f - .85f, s * 2.65f + .85f, .2f, 3.1f, .02f, .09f, col * .8f, fAll);
            k.pipe(K::SignBoard, Vec3(s * 1.9f, .3f, .12f), Vec3(s * 3.4f, 3.0f, .12f), .05f, ink::cream, 4); } }
    else { const float mid = look == Look::Bank || look == Look::Hotel ? .55f * w : .72f * w;
        t.slab(K::Wood, -mid, mid, high, high + .9f, -.12f, 0, col, fStand);
        t.slab(K::SignBoard, -mid - .12f, mid + .12f, high + .9f, high + 1.05f, -.18f, .16f, lerp(col, ink::cream, .7f), fAll);
        for (float s : { -1.0f, 1.0f }) t.slab(K::Wood, s > 0 ? mid : -w - .1f, s > 0 ? w + .1f : -mid, high, high + .13f, -.18f, .14f,
            lerp(col, ink::cream, .7f), fAll); }
    board(t, name, 0, barn ? high - .1f : high - .05f, .03f, std::min(1.55f * w, 8.5f), .95f, look == Look::Bank ? ink::stone * .6f : col * .45f,
        look == Look::Saloon ? ink::yellow : ink::cream, under);
    // The boardwalk, its roof on posts, a rail to tie a horse to, barrels.
    t.slab(K::Planks, -w, w, 0, .16f, .0f, 2.1f, kPlank * .75f, fStand);
    for (float x = -w + .5f; x < w; x += .5f) k.floor(K::Planks, x - .012f, x + .012f, .02f, 2.08f, .164f, kPlank * .35f);
    h.solid(-w, w, 0, .16f, 0, 2.1f, Surface::Wood); h.solid(-dw, dw, 0, .1f, -.5f, 0, Surface::Wood);
    if (!barn) { t.sheet(t.of(K::Wood), Vec3(0, 1, .2f), Vec3(-w, 3.45f, .02f), Vec3(w, 3.45f, .02f), Vec3(w, 2.95f, 2.3f), Vec3(-w, 2.95f, 2.3f),
            kPlank * .6f, true); for (int i = 0; i < 4; ++i) { const float x = lerpf(-w + .1f, w - .1f, (float)i / 3);
            t.slab(K::SignBoard, x - .07f, x + .07f, .16f, 3.0f, 1.9f, 2.04f, lerp(col, ink::cream, .6f), fSides);
            h.solid(x - .07f, x + .07f, .16f, 3.0f, 1.9f, 2.04f, Surface::Wood);
            for (float s : { -1.0f, 1.0f }) k.pipe(K::Wood, Vec3(x, 2.5f, 1.97f), Vec3(x + s * .4f, 2.95f, 1.97f), .03f,
                lerp(col, ink::cream, .6f), 4); } }
    if (look == Look::Hotel) { t.slab(K::Planks, -w, w, 3.45f, 3.6f, 0, 1.9f, kPlank * .7f, fAll);
        for (float x = -w; x < w + .1f; x += .28f) k.slab(K::SignBoard, x - .02f, x + .02f, 3.6f, 4.4f, 1.8f, 1.84f, ink::cream, fSides);
        k.slab(K::SignBoard, -w, w, 4.4f, 4.47f, 1.76f, 1.88f, ink::cream, fAll); }
    if (look == Look::Saloon) for (float s : { -1.0f, 1.0f }) { Pen q = k.turned(s * dw, 0, -.05f, s * .55f);
        const float a = s > 0 ? -.7f : 0, c = s > 0 ? 0 : .7f; q.slab(K::Wood, a, c, .85f, 1.9f, -.02f, .02f, ink::oak * .8f, fAll);
        for (int i = 0; i < 5; ++i) q.slab(K::Wood, a + .08f, c - .08f, 1.0f + .16f * (float)i, 1.05f + .16f * (float)i, -.035f, .035f,
            ink::oak * 1.2f, fF | fB); }
    if (rnd(seed) < .7f) { const float x = (rnd(seed) < .5f ? -1 : 1) * (w - 1.4f);
        k.pipe(K::Planks, Vec3(x - 1, 1.0f, 3.0f), Vec3(x + 1, 1.0f, 3.0f), .05f, kPlank, 5);
        for (float s : { -.9f, .9f }) k.pipe(K::Planks, Vec3(x + s, 0, 3.0f), Vec3(x + s, 1.0f, 3.0f), .05f, kPlank, 5);
        h.solid(x - 1, x + 1, 0, 1.05f, 2.95f, 3.05f, Surface::Wood); k.slab(K::Planks, x - .9f, x + .9f, 0, .5f, 3.2f, 3.8f, kPlank * .7f);
        k.floor(K::Metal, x - .82f, x + .82f, 3.28f, 3.72f, .51f, Vec3(.16f, .24f, .28f)); }
    { const float x = (rnd(seed) < .5f ? -1 : 1) * (w - .5f);
        k.turnedOn(K::Wood, x, .16f, .5f, { { .26f, 0 }, { .33f, .4f }, { .26f, .8f }, { 0, .8f } }, ink::oak * .8f, 9);
        if (rnd(seed) < .6f) k.turnedOn(K::Wood, x, .96f, .5f, { { .24f, 0 }, { .30f, .35f }, { .24f, .7f }, { 0, .7f } }, ink::oak * .7f, 9); }
    flatBack(k, -w, -dw - .2f, high, -.12f, -1); flatBack(k, dw + .2f, w, high, -.12f, -1);
}
void cactus(Pen p, float high) { const Vec3 c(.12f, .30f, .13f); p.pipe(p.of(K::Plaster), Vec3(0, 0, 0), Vec3(0, high, 0), .22f, .19f, c, 9);
    p.ball(K::Plaster, 0, high, 0, .19f, .17f, .19f, c, 4, 9); for (float s : { -1.0f, 1.0f }) { const float y = high * (s > 0 ? .5f : .38f);
        p.pipe(K::Plaster, Vec3(0, y, 0), Vec3(s * .6f, y + .08f, 0), .13f, c, 7);
        p.pipe(K::Plaster, Vec3(s * .6f, y, 0), Vec3(s * .6f, y + .9f, 0), .13f, c, 7);
        p.ball(K::Plaster, s * .6f, y + .9f, 0, .13f, .12f, .13f, c, 4, 7); } p.slab(K::Wood, -.4f, .4f, .035f, .1f, -.4f, .4f, kPlank, fStand); }
} // namespace

void westernStreet(Sheets& s) {
    // A dirt road from the stages' west wall to Paris; north and south of it the fronts.
    uint32_t seed = 1882;
    for (int i = 0; i < 4; ++i) { Hand h = lot(s, 2095.0f + 20.0f * (float)i, 1620); h.trim.floor(K::Pavement, -10, 10, -9.2f, 9.2f, .034f, kDust);
        for (float z : { -1.1f, .8f }) h.kit.floor(K::Pavement, -10, 10, z - .14f, z + .14f, .042f, kDust * .75f);
        for (int j = 0; j < 7; ++j) h.kit.ball(K::Stone, pick(seed, -9.5f, 9.5f), .03f, pick(seed, -8, 8), pick(seed, .05f, .14f), .06f,
            pick(seed, .05f, .12f), kDust * .8f, 3, 5); }
    struct F { float x, w, high; Look look; const char *name, *under; Vec3 col; };
    static const F north[] = { { 2090.5f, 9, 5.2f, Look::Office, "SHERIFF", "BACK IN 5 MINUTES", { .36f, .27f, .19f }
        }, { 2102.5f, 14, 7.4f, Look::Saloon, "THE DRY TONGUE", "SALOON - NO CREDIT NO CRYING", { .42f, .12f, .08f }
        }, { 2116.0f, 12, 5.0f, Look::Store, "GENERAL STORE", "NAILS - BEANS - ROPE - HYMNALS", { .24f, .34f, .28f }
        }, { 2129.0f, 13, 7.6f, Look::Hotel, "GRAND HOTEL", "THREE ROOMS", { .52f, .46f, .32f }
        }, { 2142.5f, 13, 5.4f, Look::Stable, "LIVERY", "HORSES BY THE HOUR", { .33f, .17f, .10f }
        }, { 2155.0f, 11, 4.8f, Look::Office, "TELEGRAPH", "STOP", { .38f, .38f, .30f } } };
    static const F south[] = { { 2090.0f, 8, 4.8f, Look::Office, "UNDERTAKER", "ALSO HAIRCUTS", { .16f, .16f, .18f }
        }, { 2100.5f, 12, 6.6f, Look::Bank, "BANK OF NOWHERE", "ROBBED WEEKLY", { .46f, .42f, .35f }
        }, { 2113.0f, 12, 5.2f, Look::Store, "SADDLES & BOOTS", "R. PENNYFEATHER", { .44f, .28f, .14f }
        }, { 2126.0f, 13, 5.0f, Look::Store, "THE DAILY LIE", "PRINTED WHEN SOBER", { .28f, .32f, .38f }
        }, { 2139.0f, 12, 7.2f, Look::Hotel, "MISS ADA'S", "ROOMS & PIANO", { .46f, .24f, .28f }
        }, { 2152.0f, 13, 5.2f, Look::Store, "FEED & GRAIN", "ASSAYS WHILE YOU WAIT", { .46f, .38f, .18f } } };
    for (const F& f : north) falseFront(lot(s, f.x, 1631.5f, 2), f.w, f.high, f.look, f.name, f.under, f.col, seedAt(f.x, 1631, 5));
    for (const F& f : south) falseFront(lot(s, f.x, 1608.5f), f.w, f.high, f.look, f.name, f.under, f.col, seedAt(f.x, 1608, 5));
    // Where the street meets the wall of stage 2: a desert, painted, forty metres of it.
    Hand d = lot(s, 2171.5f, 1620, 3); Pen &b = d.bulk, &t = d.trim, &k = d.kit; const float w = 15, high = 12.5f;
    static const Vec3 sky[6] = { { .60f, .50f, .36f }, { .58f, .54f, .44f }, { .48f, .54f, .54f }, { .38f, .50f, .58f }, { .28f, .44f, .60f }, {
            .20f, .38f, .58f } };
    for (int i = 0; i < 6; ++i) b.face(b.of(K::Plaster), -w, w, 3.5f + 1.5f * (float)i, 5.0f + 1.5f * (float)i, 0, sky[i]);
    b.face(b.of(K::Plaster), -w, w, 0, 3.5f, 0, Vec3(.52f, .38f, .22f));
    static const struct { float x, w, h; Vec3 c; } mesa[5] = { { -10, 3.4f, 3.4f, { .44f, .22f, .14f } }, { -4.5f, 1.3f, 4.6f, { .40f, .20f, .13f }
        }, { 2.6f, 4.4f, 2.6f, { .46f, .25f, .17f } }, { 8.5f, 1.0f, 5.0f, { .42f, .21f, .13f } }, { 12, 2.6f, 3.0f, { .38f, .20f, .15f } } };
    for (const auto& m : mesa) {
        b.sheet(b.of(K::Plaster), Vec3(0, 0, 1), Vec3(m.x - m.w - .8f, 3.0f, .02f), Vec3(m.x + m.w + .8f, 3.0f, .02f),
            Vec3(m.x + m.w, 3.4f + m.h, .02f), Vec3(m.x - m.w, 3.4f + m.h, .02f), m.c);
        t.face(t.of(K::Plaster), m.x - m.w, m.x + m.w, 3.1f + .72f * m.h, 3.4f + .78f * m.h, .03f, m.c * 1.25f);
        t.sheet(t.of(K::Plaster), Vec3(0, 0, 1), Vec3(m.x + .3f * m.w, 3.0f, .034f), Vec3(m.x + m.w + .8f, 3.0f, .034f),
            Vec3(m.x + m.w, 3.4f + m.h, .034f), Vec3(m.x + .45f * m.w, 3.4f + m.h, .034f), m.c * .7f); }
    b.face(b.of(K::Plaster), -w, w, 0, 3.05f, .04f, Vec3(.50f, .36f, .21f));
    t.sheet(t.of(K::Plaster), Vec3(0, 0, 1), Vec3(-2.2f, 0, .05f), Vec3(2.2f, 0, .05f), Vec3(.35f, 3.0f, .05f), Vec3(-.35f, 3.0f, .05f),
        kDust * 1.05f); b.face(b.of(K::Planks), -w, w, 0, high, -.10f, kPlank * .8f, -1);
    b.slab(K::Planks, -w - .12f, w + .12f, high, high + .15f, -.14f, .08f, kPlank, fAll);
    for (float q : { -w - .06f, w + .06f }) b.slab(K::Planks, q - .06f, q + .06f, 0, high, -.14f, .08f, kPlank, fSides);
    d.solid(-w, w, 0, high, -.12f, .06f, Surface::Wood); flatBack(k, -w, w, high, -.10f, -1);
    // What the shot needs: the crane's cart on its rails, lamps, a coach, a gallows never used, cactus on boards.
    const Spot c = filmCrane(); Hand h = lot(s, c.at.x, c.at.z, 3); h.kit.slab(K::Ironwork, -.8f, .8f, .22f, .5f, -1.3f, 1.3f, ink::iron * 3, fAll);
    h.kit.pipe(K::Enamel, Vec3(0, .5f, 0), Vec3(0, c.at.y - .1f, 0), .16f, ink::red, 9);
    for (float x : { -.8f, .8f }) { h.kit.slab(K::Brushed, x - .035f, x + .035f, .05f, .12f, -6, 6, ink::steel, fT | fR | fL);
        for (float z : { -1.0f, 1.0f }) h.kit.pipe(K::Enamel, Vec3(x - .05f, .22f, z), Vec3(x + .05f, .22f, z), .13f, ink::black, 9);
    } for (int i = 0; i < 14; ++i) h.kit.slab(K::Planks, -1.1f, 1.1f, .036f, .055f, -5.9f + .9f * (float)i, -5.7f + .9f * (float)i, kPlank, fT);
    h.solid(-.8f, .8f, 0, 2.1f, -1.3f, 1.3f, Surface::Metal);
    Hand m = lot(s, 2103, 1620); lightStand(m.kit, 3.5f, -5.6f, 2.8f, -.9f, false); lightStand(m.kit, 5.2f, 5.0f, 3.0f, -2.2f, false);
    filmCamera(m.kit.in(4.4f, .03f, 2.6f, 3), false); directorsChair(m, 8.6f, -4.6f, 3, "DIRECTOR", ink::black * 3, "Sit and wait for the light");
    directorsChair(m, 8.8f, -5.8f, 3, "SHERIFF", ink::wine, nullptr);
    m.look(2.5f, 0, 0, "Dust on Sunday, day 31. The horse has asked for more lines");
    Hand v = lot(s, 2134, 1623, 3); { Pen& p = v.kit; p.slab(K::SignBoard, -.8f, .8f, 1.0f, 2.4f, -1.1f, 1.1f, ink::red * .8f, fAll);
        for (float q : { -1.0f, 1.0f }) { Pen f = beside(p, q, q * .8f); f.face(f.of(K::Moulded), -.45f, .45f, 1.6f, 2.2f, .01f, ink::black * 2);
            f.slab(K::Wood, -1.1f, 1.1f, 1.45f, 1.5f, 0, .03f, ink::yellow, fAll & ~fB);
            for (float z : { -1.15f, 1.35f }) { const float r = z < 0 ? .72f : .52f;
                for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12, b2 = TWO_PI * (float)(i + 1) / 12;
                const Vec3 o(q * 1.02f, r, z);
                p.pipe(K::Wood, o + Vec3(0, r * .94f * std::sin(a), r * .94f * std::cos(a)),
                    o + Vec3(0, r * .94f * std::sin(b2), r * .94f * std::cos(b2)), .04f, ink::yellow * .8f, 4);
                p.pipe(K::Wood, o, o + Vec3(0, r * .9f * std::sin(a), r * .9f * std::cos(a)), .022f, ink::yellow * .8f, 3);
                } } } p.slab(K::Varnished, -.7f, .7f, 1.5f, 1.62f, 1.1f, 1.9f, ink::walnut, fAll);
        p.slab(K::SignBoard, -.7f, .7f, 1.0f, 1.5f, 1.1f, 1.2f, ink::red * .7f, fAll);
        p.slab(K::Wood, -.7f, .7f, 2.4f, 2.75f, -.9f, .6f, ink::card, fAll);
        p.pipe(K::Wood, Vec3(0, .55f, 1.4f), Vec3(0, .5f, 4.2f), .05f, ink::oak, 5); letters(p, "W & N", 0, 2.0f, 1.115f, .22f, 1.2f, ink::yellow);
        v.solid(-1.05f, 1.05f, 0, 2.7f, -1.9f, 1.9f, Surface::Wood); }
    cactus(m.kit.in(45, 0, -4.5f), 2.6f); cactus(m.kit.in(62.5f, 0, 5.2f), 3.2f); cactus(m.kit.in(64, 0, -6.2f), 2.0f);
    { Hand g = lot(s, 2160, 1626.5f, 2);
        for (float x : { -1.4f, 1.4f }) g.kit.slab(K::Planks, x - .1f, x + .1f, 0, 4.4f, -.1f, .1f, kPlank * .7f, fSides);
        g.kit.slab(K::Planks, -1.8f, 1.8f, 4.4f, 4.6f, -.1f, .1f, kPlank * .7f, fAll);
        board(g.kit, "PERDITION", 0, 3.75f, .0f, 2.4f, .7f, kPlank * .8f, ink::black, "POP. 0");
        for (float x : { -1.4f, 1.4f }) g.solid(x - .1f, x + .1f, 0, 4.4f, -.1f, .1f, Surface::Wood); }
    for (float x : { 2098.0f, 2124.0f, 2150.0f }) lot(s, x, 1620).street(0, 7.5f, 0, kWarm, 160, 17);
}

namespace {
// A house on a boulevard, five floors in thirteen metres, as thick as a hand.
void parisFront(Hand h, float wide, const Vec3& col, const char* shop, const Vec3& awning, uint32_t seed) {
    Pen &b = h.bulk, &t = h.trim, &k = h.kit; const float w = .5f * wide, eaves = 10.8f; const int n = std::max(2, (int)(wide / 2.6f));
    const Vec3 stone = kCream * pick(seed, .92f, 1.08f), iron = ink::black * 1.6f;
    wallAt(b, -w, w, 0, 3.6f, -.12f, 0, { { -w + .5f, -.75f, .55f, 3.0f }, { -.55f, .55f, .02f, 2.9f }, { .75f, w - .5f, .55f, 3.0f } }, { K::Wood,
            col }, { K::Wood, kPlank * .8f }, Surface::Wood); b.slab(K::Plaster, -w, w, 3.6f, eaves, -.12f, 0, stone, fF | fR | fL);
    b.face(b.of(K::Planks), -w, w, 3.6f, eaves, -.12f, kPlank * .8f, -1); h.solid(-w, w, 3.6f, eaves, -.14f, 0, Surface::Wood);
    for (float q : { 1.0f, -1.0f }) { t.face(t.of(K::Metal), -w + .5f, -.75f, .55f, 3.0f, -.06f + .004f * q, kPane * 1.6f, q);
        t.face(t.of(K::Metal), .75f, w - .5f, .55f, 3.0f, -.06f + .004f * q, kPane * 1.6f, q); }
    // The slate roof leans back; round-headed dormers; pots.
    b.sheet(b.of(K::Metal), Vec3(0, .3f, 1), Vec3(-w, eaves + .25f, 0), Vec3(w, eaves + .25f, 0), Vec3(w, eaves + 2.7f, -.75f),
        Vec3(-w, eaves + 2.7f, -.75f), kSlate, true); b.slab(K::Metal, -w, w, eaves + 2.7f, eaves + 2.85f, -1.0f, -.6f, kSlate * .7f, fAll);
    t.slab(K::Stone, -w - .05f, w + .05f, eaves, eaves + .25f, -.12f, .35f, stone * 1.05f, fAll);
    t.slab(K::Stone, -w, w, 3.6f, 3.85f, 0, .2f, stone * 1.05f, fAll & ~fB);
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(-w, w, ((float)i + .5f) / (float)n);
        for (int f = 0; f < 3; ++f) { const float y = 4.1f + 2.25f * (float)f, hh = f == 2 ? 1.5f : 1.8f;
            t.face(t.of(K::Metal), x - .45f, x + .45f, y, y + hh, .012f, rnd(seed) < .25f ? Vec3(.40f, .34f, .20f) : kPane);
            for (float v : { -.47f, 0.0f, .47f }) k.slab(K::SignBoard, x + v - .025f, x + v + .025f, y, y + hh, .01f, .05f, ink::white, fSides);
            t.slab(K::Stone, x - .6f, x + .6f, y + hh, y + hh + .14f, 0, .14f, stone * 1.08f, fAll & ~fB);
            for (float q : { -1.0f, 1.0f }) {
                k.slab(K::Wood, x + q * .78f - .24f, x + q * .78f + .24f, y, y + hh, .012f, .05f, awning * .55f + Vec3(.12f, .13f, .13f),
                    fAll & ~fB); }
            if (f < 2) { k.slab(K::Stone, x - .75f, x + .75f, y - .12f, y, 0, .42f, stone, fAll & ~fB);
                for (int j = 0; j < 9; ++j) k.pipe(K::Metal, Vec3(x - .7f + .175f * (float)j, y, .38f), Vec3(x - .7f + .175f * (float)j, y + .75f,
                    .38f), .012f, iron, 3); k.pipe(K::Metal, Vec3(x - .74f, y + .77f, .38f), Vec3(x + .74f, y + .77f, .38f), .022f, iron, 4);
                if (rnd(seed) < .5f) for (int j = 0; j < 4; ++j) h.bits.ball(K::Grass, x - .5f + .32f * (float)j, y + .12f, .28f, .15f, .12f, .10f,
                    j & 1 ? ink::red : ink::leaf * 1.6f, 3, 6); } }
        t.slab(K::Stone, x - .5f, x + .5f, eaves + .5f, eaves + 1.9f, -.5f, .05f, stone, fSides | fT);
        t.face(t.of(K::Metal), x - .36f, x + .36f, eaves + .6f, eaves + 1.75f, .06f, kPane);
        k.pipe(K::Metal, Vec3(x - .55f, eaves + 1.92f, -.2f), Vec3(x + .55f, eaves + 1.92f, -.2f), .1f, kSlate * .8f, 6);
    }
    for (int i = 0; i < 4; ++i) k.pipe(K::Plaster, Vec3(-w + .5f + .3f * (float)i, eaves + 2.8f, -.8f),
        Vec3(-w + .5f + .3f * (float)i, eaves + 3.4f, -.8f), .1f, Vec3(.46f, .22f, .13f), 6);
    letters(t, shop, 0, 3.3f, .02f, .42f, 1.7f * w, ink::yellow); { const int m = std::max(4, (int)(wide / .6f));
        for (int i = 0; i < m; ++i) { const float a = lerpf(-w + .2f, w - .2f, (float)i / m), c = lerpf(-w + .2f, w - .2f, (float)(i + 1) / m);
            const Vec3 v = i & 1 ? ink::cream : awning;
            t.sheet(t.of(K::Plaster), Vec3(0, 1, .4f), Vec3(a, 3.05f, .02f), Vec3(c, 3.05f, .02f), Vec3(c, 2.5f, 1.45f), Vec3(a, 2.5f, 1.45f), v,
                true); t.sheet(t.of(K::Plaster), Vec3(0, 0, 1), Vec3(a, 2.25f, 1.45f), Vec3(c, 2.25f, 1.45f), Vec3(c, 2.5f, 1.45f),
                Vec3(a, 2.5f, 1.45f), v * .9f, true); } }
    // Behind: a scaffold, floors of plank, the props.
    for (float x = -w + .4f; x < w; x += 2.6f) {
        for (float z : { -.5f, -1.9f }) t.pipe(K::Brushed, Vec3(x, 0, z), Vec3(x, eaves + (z > -1 ? 1.4f : 0), z), .035f, ink::steel, 4);
        k.pipe(K::Planks, Vec3(x, 8.4f, -1.9f), Vec3(x, .05f, -5.2f), .07f, kPlank, 4); sandbags(k, x, -5.2f, 3);
        for (float y : { 3.4f, 6.9f, 10.2f }) k.pipe(K::Brushed, Vec3(x, y, -.1f), Vec3(x, y, -1.95f), .03f, ink::steel, 4);
    } for (float y : { 3.45f, 6.95f }) k.slab(K::Planks, -w, w, y, y + .06f, -1.8f, -.6f, kPlank * .9f, fAll);
}
}

void parisCorner(Sheets& s) {
    // A square of setts where the dirt stops: fronts on three sides, a kiosk, a lamp, the
    // stairs of a railway that goes down one step.
    Hand g = lot(s, 2066, 1620); Pen &t = g.trim, &k = g.kit; uint32_t seed = 1924;
    chequer(t, K::Stone, -17, 17, -13, 13, .034f, 2.0f, Vec3(.30f, .29f, .28f), Vec3(.33f, .32f, .31f));
    for (int i = 0; i < 150; ++i) { const float x = pick(seed, -16.6f, 16.2f), z = pick(seed, -12.6f, 12.4f);
        g.bits.floor(K::Stone, x, x + .42f, z, z + .22f, .042f + .00005f * (float)i, Vec3(.32f, .31f, .30f) * pick(seed, .7f, 1.2f)); }
    parisFront(lot(s, 2048.5f, 1613.5f, 1), 10, Vec3(.07f, .20f, .16f), "BOULANGERIE", ink::green * 2, 11);
    parisFront(lot(s, 2048.5f, 1624.5f, 1), 12, Vec3(.34f, .05f, .05f), "CAFE DE L'ENVERS", ink::red, 12);
    parisFront(lot(s, 2055.5f, 1633.5f, 2), 13, Vec3(.08f, .14f, .30f), "LIBRAIRIE", ink::blue, 13);
    parisFront(lot(s, 2069.5f, 1633.5f, 2), 14, Vec3(.30f, .22f, .10f), "CHAPEAUX", ink::orange, 14);
    parisFront(lot(s, 2056, 1606.5f), 13, Vec3(.24f, .10f, .26f), "PARFUMERIE", ink::violet * 1.5f, 15);
    parisFront(lot(s, 2070, 1606.5f), 14, Vec3(.12f, .24f, .28f), "FROMAGES", ink::mint, 16);
    // The cafe's tables, chairs of wire and cane.
    Hand c = lot(s, 2048.5f, 1624.5f, 1); for (int i = 0; i < 4; ++i) { const float x = -4.6f + 3.05f * (float)i, z = 2.1f + .9f * (float)(i % 2);
        c.kit.turnedOn(K::Metal, x, .035f, z, { { .22f, 0 }, { .03f, .05f }, { .03f, .70f }, { .36f, .71f }, { .36f, .74f }, { 0, .74f } },
            ink::white, 10); c.solid(x - .3f, x + .3f, 0, .75f, z - .3f, z + .3f, Surface::Metal);
        nyshop::chair(c.kit.in(x - .75f, .035f, z, 1), ink::oak, true); nyshop::chair(c.kit.in(x + .75f, .035f, z, 3), ink::oak, true);
        nyshop::cup(c.bits, x + .1f, .775f, z, ink::white); if (i < 2) c.seat(x - .75f, 0, z, 1, 0, "Sit in Paris"); }
    c.look(0, 0, 5.2f, "Cafe de l'Envers. The coffee is painted on");
    for (const Vec3& q : { Vec3(-9.5f, 0, 8.2f), Vec3(9.5f, 0, -8.0f), Vec3(8.5f, 0, 8.5f) }) { const Vec3 iron(.05f, .10f, .08f);
        t.turnedOn(K::Metal, q.x, .03f, q.z, { { .26f, 0 }, { .20f, .5f }, { .10f, .6f }, { .06f, .9f }, { .05f, 3.4f }, { .13f, 3.5f }, { .04f,
                    3.6f } }, iron, 9); t.pipe(t.glow(), Vec3(q.x, 3.62f, q.z), Vec3(q.x, 4.15f, q.z), .13f, .22f, kWarm * .8f, 6);
        t.turnedOn(K::Metal, q.x, 4.15f, q.z, { { .27f, 0 }, { .06f, .3f }, { 0, .45f } }, iron, 6);
        g.solid(q.x - .2f, q.x + .2f, 0, 4.2f, q.z - .2f, q.z + .2f, Surface::Metal); g.street(q.x, 3.9f, q.z, kWarm, 130, 13); }
    // A column for posters under a dome, and the arch of the metro, green iron like stalks.
    t.turnedOn(K::Metal, 4.2f, .03f, 6.5f, { { .95f, 0 }, { .95f, .3f }, { .85f, .35f }, { .85f, 2.9f }, { 1.1f, 3.0f }, { 1.1f, 3.15f }, { .7f,
                3.6f }, { .1f, 3.95f }, { .05f, 4.4f }, { 0, 4.5f } }, Vec3(.07f, .19f, .14f), 14);
    g.solid(3.45f, 4.95f, 0, 3.2f, 5.75f, 7.25f, Surface::Metal); for (int i = 0; i < 7; ++i) { const float a = TWO_PI * (float)i / 7;
        Pen q = k.turned(4.2f + .86f * std::sin(a), 0, 6.5f + .86f * std::cos(a), a);
        q.face(q.of(K::Moulded), -.32f, .32f, .8f, 2.6f, .02f, i % 3 == 0 ? ink::orange : i % 3 == 1 ? ink::cream : ink::sky);
        q.face(q.of(K::Moulded), -.22f, .22f, 1.5f, 2.3f, .03f, i % 3 == 1 ? ink::red : ink::black * 2); }
    { Hand m = g.in(-2.5f, 0, -8.2f); const Vec3 iron(.08f, .28f, .18f); for (float q : { -1.0f, 1.0f }) { Vec3 last(q * 1.6f, 0, 0);
            for (int i = 1; i <= 6; ++i) { const float u = (float)i / 6;
                const Vec3 v(q * (1.6f + .25f * std::sin(PI * u) - .35f * u * u), 3.3f * u, 0);
                m.trim.pipe(m.trim.of(K::Metal), last, v, .10f - .05f * u, .09f - .05f * u, iron, 6); last = v;
            } m.trim.pipe(m.trim.of(K::Metal), last, last + Vec3(-q * .5f, .25f, .1f), .05f, .02f, iron, 5);
            m.trim.ball(K::Plaster, last.x - q * .5f, last.y + .1f, .12f, .11f, .17f, .11f, ink::orange, 4, 7);
            m.trim.slab(K::Metal, q * 1.6f - .06f, q * 1.6f + .06f, .03f, 1.1f, -3.4f, 0, iron, fAll);
            m.solid(q * 1.6f - .06f, q * 1.6f + .06f, 0, 1.1f, -3.4f, 0, Surface::Metal);
        } m.trim.slab(K::Enamel, -1.5f, 1.5f, 2.55f, 3.1f, -.05f, .05f, kCream, fAll);
        for (float o : { 1.0f, -1.0f }) letters(m.trim, "METROPOLITAIN", 0, 2.83f, o * .06f, .3f, 2.7f, iron, .2f, o);
        m.kit.slab(K::Moulded, -1.54f, 1.54f, .034f, 1.05f, -3.4f, -3.3f, ink::black, fAll);
        m.kit.floor(K::Plaster, -1.54f, 1.54f, -3.3f, -.2f, .045f, ink::black * 2);
        for (int i = 0; i < 5; ++i) m.kit.floor(K::Plaster, -1.5f, 1.5f, -.7f - .6f * (float)i, -.4f - .6f * (float)i, .052f,
            Vec3(.34f, .33f, .30f) * (1 - .18f * (float)i)); m.solid(-1.54f, 1.54f, 0, 1.05f, -3.4f, -3.3f, Surface::Wood);
        m.look(0, 0, .9f, "Metropolitain. The stairs are painted on the ground"); }
    { Hand v = lot(s, 2060, 1617, 1); lightStand(v.kit, 6.0f, 9.0f, 2.8f, 2.4f, false);
        nystreet::Kit b(s.at(Sheets::Things, v.f.o), s.out, nystreet::Frame::turned(v.at(-3.5f, 0, -8.6f), .4f));
        nystreet::bicycle(b, ink::green * 1.5f); }
}

// The sea: a basin two feet deep before a painted sky, and the fleet that fights on it.
void seaTank(Hand h) {
    Pen &b = h.bulk, &t = h.trim, &k = h.kit; const float w = 15, d = 26; const Vec3 water(.07f, .20f, .24f);
    b.slab(K::Pavement, -w, w, .02f, .9f, d - .4f, d, kConcrete, fF | fB | fT);
    for (float q : { -1.0f, 1.0f }) b.slab(K::Pavement, q > 0 ? w - .4f : -w, q > 0 ? w : -w + .4f, .02f, .9f, 1.2f, d - .4f, kConcrete,
        fR | fL | fT); b.floor(K::Metal, -w + .4f, w - .4f, 1.2f, d - .4f, .72f, water); h.solid(-w, w, 0, .9f, d - .4f, d, Surface::Concrete);
    for (float q : { -1.0f, 1.0f }) h.solid(q > 0 ? w - .4f : -w, q > 0 ? w : -w + .4f, 0, .9f, 1.2f, d - .4f, Surface::Concrete);
    h.solid(-w + .4f, w - .4f, 0, .68f, 1.2f, d - .4f, Surface::Concrete);
    for (int i = 0; i < 40; ++i) { uint32_t s2 = 40u + 13u * (uint32_t)i; rnd(s2); const float x = pick(s2, -14, 13), z = pick(s2, 2, 24);
        t.floor(K::Metal, x, x + pick(s2, .5f, 1.6f), z, z + .12f, .735f, water * 1.8f); }
    static const Vec3 sky[7] = { { .56f, .50f, .44f }, { .54f, .54f, .50f }, { .46f, .52f, .54f }, { .38f, .47f, .55f }, { .31f, .42f, .54f }, {
            .25f, .37f, .52f }, { .20f, .32f, .50f } }; const float bw = 18;
    for (int i = 0; i < 7; ++i) b.face(b.of(K::Plaster), -bw, bw, .8f + 1.9f * (float)i, 2.7f + 1.9f * (float)i, 1.0f, sky[i]);
    b.face(b.of(K::Plaster), -bw, bw, .0f, .8f, 1.0f, water * 1.4f); b.face(b.of(K::Wood), -bw, bw, 0, 14.1f, .85f, kPlank * .8f, -1);
    b.slab(K::Planks, -bw - .1f, bw + .1f, 14.1f, 14.3f, .8f, 1.06f, kPlank, fAll);
    for (float x : { -bw - .05f, bw + .05f }) b.slab(K::Planks, x - .06f, x + .06f, 0, 14.1f, .8f, 1.06f, kPlank, fSides);
    h.solid(-bw, bw, 0, 14.2f, .85f, 1.05f, Surface::Wood);
    uint32_t seed = 77; for (int c = 0; c < 6; ++c) { const float cx = pick(seed, -14, 14), cy = pick(seed, 6, 12);
        for (int i = 0; i < 6; ++i) t.disc(t.of(K::Plaster), Vec3(cx + 1.1f * ((float)i - 2.5f), cy + pick(seed, -.2f, .5f),
            1.02f + .004f * (float)(i + 6 * c)), Vec3(0, 0, 1), pick(seed, .6f, 1.2f), Vec3(.62f, .61f, .60f) * pick(seed, .92f, 1.04f), 14); }
    for (float x = -bw + 1; x < bw; x += 4.2f) { k.pipe(K::Planks, Vec3(x, 9.5f, .8f), Vec3(x, .05f, -.6f), .08f, kPlank, 4); }
    // Three ships, a man's height from keel to pennant.
    for (int i = 0; i < 3; ++i) {
        Pen p = k.turned(-7.5f + 7.0f * (float)i, .72f, 8.0f + 5.0f * (float)(i % 2), .5f + .8f * (float)i);
        const Vec3 hull = i == 1 ? ink::black * 2.5f : ink::oak * .8f; const float l = 1.7f;
        for (float q : { -1.0f, 1.0f }) {
            p.sheet(p.of(K::Wood), Vec3(q, -.2f, 0), Vec3(q * .28f, -.05f, -l), Vec3(q * .30f, -.05f, .7f), Vec3(q * .46f, .5f, .7f),
                Vec3(q * .42f, .75f, -l), hull);
            p.sheet(p.of(K::Wood), Vec3(q, -.2f, .5f), Vec3(q * .30f, -.05f, .7f), Vec3(q * .02f, .05f, l), Vec3(q * .02f, .75f, l + .3f),
                Vec3(q * .46f, .5f, .7f), hull);
            p.sheet(p.of(K::Plaster), Vec3(q, 0, 0), Vec3(q * .41f, .26f, -l), Vec3(q * .43f, .22f, .7f), Vec3(q * .45f, .36f, .7f),
                Vec3(q * .43f, .42f, -l), ink::cream);
        } p.sheet(p.of(K::Wood), Vec3(0, 0, -1), Vec3(-.28f, -.05f, -l), Vec3(.28f, -.05f, -l), Vec3(.42f, .75f, -l), Vec3(-.42f, .75f, -l),
            ink::brass); p.sheet(p.of(K::Wood), kUp, Vec3(-.40f, .45f, -l), Vec3(.40f, .45f, -l), Vec3(.42f, .42f, .7f), Vec3(-.42f, .42f, .7f),
            kPlank);
        for (int m = 0; m < 3; ++m) { const float z = -1.1f + 1.0f * (float)m, top = m == 1 ? 3.0f : 2.5f;
            p.pipe(K::Wood, Vec3(0, .4f, z), Vec3(0, top, z), .03f, ink::oak, 4);
            for (int y = 0; y < 2; ++y) { const float a = .9f + (top - 1.0f) * .5f * (float)y, u = .75f - .2f * (float)y;
                for (int j = 0; j < 4; ++j) { const float v0 = (float)j / 4, v1 = (float)(j + 1) / 4, hh = (top - 1.1f) * .48f;
                    p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), Vec3(-u, a + hh * v0, z + .25f * std::sin(PI * v0)),
                        Vec3(u, a + hh * v0, z + .25f * std::sin(PI * v0)), Vec3(u * .93f, a + hh * v1, z + .25f * std::sin(PI * v1)),
                        Vec3(-u * .93f, a + hh * v1, z + .25f * std::sin(PI * v1)), i == 1 ? ink::black * 3 : ink::cream, true);
                } } } p.pipe(K::Wood, Vec3(0, .7f, l + .1f), Vec3(0, 1.15f, l + 1.0f), .025f, ink::oak, 4);
    }
    h.look(4, 0, d + 1.4f, "The sea. Depth two feet. Three navies have been lost here"); { Hand f = h.in(-16.2f, 0, 20, 1);
        f.kit.pipe(K::Ironwork, Vec3(0, 0, 0), Vec3(0, 1.1f, 0), .06f, ink::iron, 5);
        f.kit.pipe(K::Brushed, Vec3(-.15f, 1.3f, -.35f), Vec3(-.15f, 1.3f, .35f), .8f, ink::steel, 14);
        f.solid(-.8f, .8f, 0, 2.1f, -.5f, .5f, Surface::Metal); for (int i = 0; i < 6; ++i) { const float a = TWO_PI * (float)i / 6;
            f.kit.sheet(f.kit.of(K::Metal), Vec3(0, .3f, 1), Vec3(-.15f, 1.3f, .37f), Vec3(-.15f + .7f * std::cos(a), 1.3f + .7f * std::sin(a),
                .34f), Vec3(-.15f + .7f * std::cos(a + .5f), 1.3f + .7f * std::sin(a + .5f), .42f),
                Vec3(-.15f + .3f * std::cos(a + .5f), 1.3f + .3f * std::sin(a + .5f), .40f), ink::yellow, true); } }
}

namespace {
void dragon(Hand h) {
    // The head of Wyrm, four metres of plaster over chicken wire, jaw on the ground, on a lorry's flat bed once.
    Pen& t = h.trim; const Vec3 skin(.12f, .28f, .18f), belly(.42f, .38f, .22f), horn(.56f, .50f, .38f);
    t.slab(K::Planks, -2.0f, 2.0f, .03f, .4f, -3.4f, 3.4f, kPlank * .7f, fStand); h.solid(-1.9f, 1.9f, 0, 3.0f, -3.3f, 1.2f, Surface::Wood);
    h.solid(-1.1f, 1.1f, 0, 1.6f, 1.2f, 4.2f, Surface::Wood);
    t.ball(K::Plaster, 0, 2.3f, -1.4f, 1.55f, 1.35f, 1.9f, skin, 9, 13);
    t.pipe(t.of(K::Plaster), Vec3(0, 2.35f, -.4f), Vec3(0, 1.95f, 3.6f), 1.15f, .72f, skin, 11);
    t.ball(K::Plaster, 0, 2.0f, 3.6f, .74f, .62f, .6f, skin, 6, 10);
    t.pipe(t.of(K::Plaster), Vec3(0, 1.1f, -1.2f), Vec3(0, .72f, 3.4f), .85f, .50f, belly, 10);
    t.ball(K::Plaster, 0, .72f, 3.4f, .5f, .32f, .5f, belly, 5, 9);
    t.pipe(t.of(K::Moulded), Vec3(0, 1.32f, .8f), Vec3(0, 1.15f, 3.7f), .30f, .12f, ink::red, 7);
    for (float s : { -1.0f, 1.0f }) { t.ball(K::Plaster, s * 1.02f, 3.05f, -.3f, .36f, .40f, .40f, ink::orange, 6, 10);
        t.ball(K::Moulded, s * 1.26f, 3.08f, -.15f, .12f, .32f, .13f, ink::black, 5, 7);
        t.pipe(t.of(K::Plaster), Vec3(s * .8f, 3.35f, -.7f), Vec3(s * 1.45f, 3.5f, .3f), .28f, .16f, skin * .8f, 7);
        t.pipe(t.of(K::Plaster), Vec3(s * .75f, 3.2f, -2.0f), Vec3(s * 1.5f, 4.3f, -3.6f), .32f, .20f, horn, 8);
        t.pipe(t.of(K::Plaster), Vec3(s * 1.5f, 4.3f, -3.6f), Vec3(s * 1.6f, 5.4f, -4.1f), .20f, .02f, horn, 8);
        t.ball(K::Moulded, s * .34f, 2.45f, 4.0f, .15f, .13f, .17f, ink::black, 4, 7);
        for (int i = 0; i < 7; ++i) { const float z = 3.9f - .5f * (float)i, x = s * (.45f + .07f * (float)i);
            t.pipe(t.of(K::Moulded), Vec3(x, 1.62f + .03f * (float)i, z), Vec3(x, 1.15f + .04f * (float)i, z + .06f), .09f, .01f, ink::cream, 5);
            t.pipe(t.of(K::Moulded), Vec3(x * .82f, .98f, z - .22f), Vec3(x * .86f, 1.34f, z - .18f), .07f, .01f, ink::cream, 5);
        } for (int i = 0; i < 4; ++i) t.sheet(t.of(K::Plaster), Vec3(s, 0, .3f), Vec3(s * 1.3f, 1.4f + .45f * (float)i, -1.9f),
            Vec3(s * 1.4f, 1.8f + .45f * (float)i, -1.8f), Vec3(s * 2.3f, 2.0f + .6f * (float)i, -3.0f),
            Vec3(s * 2.2f, 1.7f + .6f * (float)i, -3.1f), ink::red * .7f, true); }
    for (int i = 0; i < 8; ++i) { const float z = 2.2f - .62f * (float)i, y = 3.05f + (i > 3 ? .5f : .13f * (float)i);
        t.pipe(t.of(K::Plaster), Vec3(0, y - .1f, z), Vec3(0, y + .55f, z - .35f), .20f, .02f, horn, 5);
    } h.look(0, 0, 5.4f, "Wyrm, mark two. The first one caught fire, which was not in the script");
}
void rocket(Hand h) {
    Pen &b = h.bulk, &t = h.trim; const Vec3 skin(.60f, .61f, .62f);
    b.turnedOn(K::Metal, 0, 1.7f, 0, { { .85f, 0 }, { 1.35f, 2.0f }, { 1.55f, 5.0f }, { 1.40f, 8.0f }, { .95f, 10.6f }, { .40f, 12.6f }, { .05f,
                13.8f }, { 0, 13.9f } }, skin, 18); t.turnedOn(K::Ironwork, 0, 1.1f, 0, { { .95f, 0 }, { .55f, .6f }, { 0, .6f } }, ink::iron, 14);
    for (float y : { 3.4f, 9.4f }) t.turnedOn(K::Enamel, 0, y + .3f, 0, { { y < 5 ? 1.37f : 1.42f, 0 }, { y < 5 ? 1.42f : 1.40f, .5f } }, ink::red,
        18);
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3 + .5f;
        const Vec3 o(std::cos(a), 0, std::sin(a)), n(-std::sin(a), 0, std::cos(a));
        for (float q : { -1.0f, 1.0f }) {
            b.sheet(b.of(K::Metal), n * q, o * 1.1f + Vec3(0, 2.4f, 0) + n * (.09f * q), o * 3.1f + Vec3(0, 0, 0) + n * (.09f * q),
                o * 3.3f + Vec3(0, 2.2f, 0) + n * (.09f * q), o * 1.4f + Vec3(0, 5.6f, 0) + n * (.09f * q), ink::red);
        } b.sheet(b.of(K::Metal), o, o * 3.1f - n * .09f, o * 3.1f + n * .09f, o * 3.3f + Vec3(0, 2.2f, 0) + n * .09f,
            o * 3.3f + Vec3(0, 2.2f, 0) - n * .09f, ink::red * .8f);
        b.sheet(b.of(K::Metal), o + kUp, o * 3.3f + Vec3(0, 2.2f, 0) - n * .09f, o * 3.3f + Vec3(0, 2.2f, 0) + n * .09f,
            o * 1.4f + Vec3(0, 5.6f, 0) + n * .09f, o * 1.4f + Vec3(0, 5.6f, 0) - n * .09f, ink::red * .8f); const Vec3 c = o * 2.6f;
        h.solid(c.x - .7f, c.x + .7f, 0, 2.6f, c.z - .7f, c.z + .7f, Surface::Metal); }
    for (int i = 0; i < 3; ++i) { const float y = 5.6f + 1.7f * (float)i, r = i == 2 ? 1.47f : 1.55f;
        for (int q : { 0, 2 }) { Pen f = t.in(0, 0, 0, q); f.disc(f.of(K::Bronze), Vec3(0, y, r + .02f), Vec3(0, 0, 1), .38f, ink::brass, 14);
            f.disc(f.of(K::Metal), Vec3(0, y, r + .035f), Vec3(0, 0, 1), .28f, ink::sky * .7f, 14);
        } } h.solid(-1.2f, 1.2f, 0, 14, -1.2f, 1.2f, Surface::Metal); h.look(0, 0, 4.2f, "Orbit of Two. It flew eleven metres, on a wire");
}
void columns(Hand h, uint32_t seed) {
    const Vec3 marble(.62f, .60f, .55f);
    for (int i = 0; i < 6; ++i) { const float x = -7.5f + 3.0f * (float)i, high = i == 2 ? 2.4f : i == 4 ? 4.1f : 6.4f;
        h.trim.slab(K::Stone, x - .75f, x + .75f, .03f, .45f, -.75f, .75f, marble);
        h.trim.turnedOn(K::Stone, x, .45f, 0, { { .62f, 0 }, { .52f, .2f }, { .52f, high * .4f }, { .44f, high }, { 0,
                    high + (high < 5 ? pick(seed, .2f, .6f) : 0) } }, marble, 14);
        for (int j = 0; j < 9; ++j) { const float a = TWO_PI * (float)j / 9;
            h.kit.pipe(h.kit.of(K::Stone), Vec3(x + .53f * std::cos(a), .7f, .53f * std::sin(a)), Vec3(x + .44f * std::cos(a), .45f + high,
                .44f * std::sin(a)), .035f, .03f, marble * .8f, 3);
        } if (high > 5) { h.trim.slab(K::Stone, x - .75f, x + .75f, .45f + high + .35f, .45f + high + .6f, -.75f, .75f, marble, fAll);
            h.trim.turnedOn(K::Stone, x, .45f + high, 0, { { .45f, 0 }, { .72f, .35f } }, marble * .95f, 12);
        } h.solid(x - .6f, x + .6f, 0, high, -.6f, .6f); }
    h.trim.slab(K::Stone, -8.3f, -3.7f, 7.45f, 8.3f, -.7f, .7f, marble, fAll);
    h.trim.pipe(h.trim.of(K::Stone), Vec3(-.3f, .5f, 2.2f), Vec3(3.4f, .5f, 3.0f), .50f, .46f, marble, 12);
    for (const Vec3& q : { Vec3(-.3f, .5f, 2.2f), Vec3(3.4f, .5f, 3.0f) }) h.trim.disc(h.trim.of(K::Stone), q,
        Vec3(q.x > 0 ? 1.0f : -1.0f, 0, q.x > 0 ? .2f : -.2f), .48f, marble * .8f, 12); h.solid(-.3f, 3.4f, 0, 1.0f, 2.0f, 3.2f);
    letters(h.kit, "HOLLOW - DO NOT LEAN", -6.0f, 7.87f, .715f, .32f, 4.2f, ink::red);
}
// The last eight metres of a pirate, on trestles: windows, a gallery, a lantern, half a mast.
void ship(Hand h) {
    Pen &b = h.bulk, &t = h.trim, &k = h.kit; const Vec3 wood(.26f, .15f, .08f), gold = ink::brass; const float l = 8.5f;
    auto rib = [&](float z) { const float u = (z + l) / l;
        return std::array<Vec3, 5>{
            Vec3(0, .9f, z), Vec3(2.0f + .5f * u, 1.6f, z), Vec3(2.9f + .5f * u, 3.2f, z), Vec3(2.7f + .5f * u, 5.2f - .3f * u, z),
                Vec3(2.45f + .4f * u, 7.2f - 1.2f * u, z) }; };
    for (int i = 0; i < 4; ++i) { const auto p = rib(-l + l * (float)i / 4), q = rib(-l + l * (float)(i + 1) / 4);
        for (size_t j = 0; j < 4; ++j) for (float s : { -1.0f, 1.0f }) { const Vec3 m(s, 1, 1);
            const Vec3 out(s, j == 0 ? -1.2f : j == 1 ? -.4f : .1f, 0);
            b.sheet(b.of(K::Wood), out, p[j] * 1.0f + Vec3((m.x - 1) * p[j].x, 0, 0), q[j] + Vec3((m.x - 1) * q[j].x, 0, 0),
                q[j + 1] + Vec3((m.x - 1) * q[j + 1].x, 0, 0), p[j + 1] + Vec3((m.x - 1) * p[j + 1].x, 0, 0),
                wood * (1 + .12f * (float)((i + (int)j) % 3)), true);
            if (j == 2) t.sheet(t.of(K::Wood), out, Vec3(s * (p[j].x + .03f), p[j].y + .1f, p[j].z),
                Vec3(s * (q[j].x + .03f), q[j].y + .1f, q[j].z), Vec3(s * (q[j].x + .02f), q[j].y + .35f, q[j].z),
                Vec3(s * (p[j].x + .02f), p[j].y + .35f, p[j].z), gold); } }
    // The transom faces the yard: h's +z is aft, so the hull goes back from z = 0.
    const auto a = rib(0);
    b.sheet(b.of(K::Wood), Vec3(0, 0, 1), Vec3(-a[2].x, a[2].y, .02f), Vec3(a[2].x, a[2].y, .02f), Vec3(a[4].x, a[4].y, .02f),
        Vec3(-a[4].x, a[4].y, .02f), wood * 1.2f);
    b.sheet(b.of(K::Wood), Vec3(0, 0, 1), Vec3(-a[1].x, a[1].y, .02f), Vec3(a[1].x, a[1].y, .02f), Vec3(a[2].x, a[2].y, .02f),
        Vec3(-a[2].x, a[2].y, .02f), wood * .9f);
    nymesh::tri(b.of(K::Wood), b.f.z, b.at(Vec3(-a[1].x, a[1].y, .02f)), b.at(Vec3(0, a[0].y, .02f)), b.at(Vec3(a[1].x, a[1].y, .02f)), wood * .8f);
    for (int i = 0; i < 5; ++i) { const float x = -2.2f + 1.1f * (float)i;
        t.slab(K::Wood, x - .42f, x + .42f, 3.7f, 5.0f, .02f, .12f, gold, fAll & ~fB);
        t.face(t.glow(), x - .34f, x + .34f, 3.8f, 4.9f, .125f, Vec3(.40f, .26f, .10f));
        for (float v : { -.12f, .12f }) k.slab(K::Metal, x + v - .015f, x + v + .015f, 3.8f, 4.9f, .125f, .14f, gold, fF);
        for (float y : { 4.15f, 4.5f }) k.slab(K::Metal, x - .34f, x + .34f, y - .015f, y + .015f, .125f, .14f, gold, fF); }
    for (float y : { 3.45f, 5.15f }) t.slab(K::Wood, -3.3f, 3.3f, y - .10f, y + .06f, 0, .5f, gold, fAll & ~fB);
    letters(t, "UNWISE VIRGIN", 0, 2.7f, .06f, .5f, 4.6f, gold, .2f);
    for (float s : { -1.0f, 1.0f }) {
        t.turnedOn(K::Wood, s * 3.15f, 3.35f, .2f, { { .1f, -.3f }, { .35f, 0 }, { .35f, 1.8f }, { .1f, 2.4f } }, gold * .8f, 9);
    } t.turnedOn(K::Metal, 0, 6.2f, .2f, { { .1f, 0 }, { .3f, .3f }, { .36f, .9f }, { .1f, 1.2f }, { 0, 1.5f } }, gold, 8);
    t.slab(t.glow(), -.16f, .16f, 6.6f, 6.9f, .53f, .56f, kWarm, fF); h.street(0, 6.6f, 1.2f, kWarm, 90, 10);
    b.sheet(b.of(K::Planks), kUp, Vec3(-2.6f, 6.0f, -l), Vec3(2.6f, 6.0f, -l), Vec3(2.8f, 5.3f, 0), Vec3(-2.8f, 5.3f, 0), kPlank * .7f, true);
    b.pipe(K::Wood, Vec3(0, 1.4f, -5.5f), Vec3(.3f, 13.0f, -5.8f), .24f, ink::oak, 8);
    t.pipe(K::Wood, Vec3(-3.6f, 10.0f, -5.4f), Vec3(3.8f, 10.4f, -5.6f), .11f, ink::oak, 6);
    for (int i = 0; i < 5; ++i) { const float u = -3.2f + 1.35f * (float)i;
        t.sheet(t.of(K::Plaster), Vec3(0, 0, 1), Vec3(u, 7.4f + .7f * std::sin((float)i * 2), -5.0f),
            Vec3(u + 1.35f, 7.4f + .7f * std::sin((float)(i + 1) * 2), -5.0f), Vec3(u + 1.35f, 10.2f, -5.5f), Vec3(u, 10.1f, -5.5f),
            kCream * (i & 1 ? .9f : 1.0f), true); }
    for (float z : { -7.0f, -4.2f, -1.4f }) {
        for (float s : { -1.0f, 1.0f }) t.pipe(K::Planks, Vec3(s * 2.9f, 0, z), Vec3(s * 1.6f, 1.6f, z), .12f, kPlank, 5);
        t.slab(K::Planks, -2.4f, 2.4f, .5f, .75f, z - .12f, z + .12f, kPlank, fAll); } h.solid(-2.7f, 2.7f, 0, 5.4f, -l, 0, Surface::Wood);
    h.look(0, 0, 1.8f, "The Unwise Virgin. Sunk four times, twice on purpose");
}
void woodenHorse(Hand h) {
    Pen& t = h.trim; const Vec3 c(.40f, .27f, .15f); t.slab(K::Wood, -1.3f, 1.3f, .55f, .8f, -2.6f, 2.6f, c * .7f, fAll);
    for (float x : { -1.4f, 1.4f }) for (float z : { -1.8f, 1.8f }) {
        t.pipe(K::Wood, Vec3(x - .1f, .5f, z), Vec3(x + .1f, .5f, z), .5f, c * .6f, 14);
        t.disc(t.of(K::Wood), Vec3(x > 0 ? x + .1f : x - .1f, .5f, z), Vec3(x, 0, 0), .5f, c * .8f, 14);
    } for (float x : { -.7f, .7f }) for (float z : { -1.5f, 1.5f }) t.pipe(t.of(K::Wood), Vec3(x, .8f, z), Vec3(x * .9f, 3.2f, z * .85f), .22f,
        .34f, c, 7);
    t.pipe(K::Wood, Vec3(0, 3.7f, -1.9f), Vec3(0, 3.7f, 1.8f), 1.05f, c, 12);
    for (float z : { -1.9f, 1.8f }) t.disc(t.of(K::Wood), Vec3(0, 3.7f, z), Vec3(0, 0, z), 1.05f, c * .85f, 12);
    for (int i = 0; i < 6; ++i) t.pipe(K::Metal, Vec3(0, 3.7f, -1.6f + .62f * (float)i), Vec3(0, 3.7f, -1.5f + .62f * (float)i), 1.08f, c * .6f,
        12); t.pipe(t.of(K::Wood), Vec3(0, 4.2f, 1.4f), Vec3(0, 6.3f, 2.7f), .62f, .40f, c, 9);
    t.pipe(t.of(K::Wood), Vec3(0, 6.5f, 2.4f), Vec3(0, 5.8f, 4.0f), .46f, .28f, c * 1.1f, 9);
    t.disc(t.of(K::Wood), Vec3(0, 5.8f, 4.0f), Vec3(0, -.4f, 1), .28f, c * .7f, 9);
    for (float s : { -.2f, .2f }) t.pipe(t.of(K::Wood), Vec3(s, 6.7f, 2.4f), Vec3(s * 1.4f, 7.3f, 2.4f), .12f, .02f, c, 5);
    for (int i = 0; i < 7; ++i) t.slab(K::Wood, -.08f, .08f, 4.9f + .28f * (float)i, 5.3f + .28f * (float)i, 1.0f + .19f * (float)i,
        1.6f + .19f * (float)i, c * .5f, fAll); t.pipe(t.of(K::Plaster), Vec3(0, 4.1f, -1.9f), Vec3(0, 2.4f, -2.8f), .16f, .04f, ink::card, 6);
    h.solid(-1.4f, 1.4f, 0, 4.7f, -2.6f, 2.6f, Surface::Wood); h.look(0, 0, 4.6f, "A gift. Seats nine");
}
}

void propsYard(Sheets& s) {
    for (int i = 0; i < 6; ++i) lot(s, 2025.0f + 24.0f * (float)i, 1702).trim.floor(K::Pavement, -12, 12, -30, 30, .031f,
        Vec3(.36f, .34f, .31f) * (i & 1 ? .96f : 1.0f));
    dragon(lot(s, 2098, 1690, 2)); rocket(lot(s, 2078, 1716)); columns(lot(s, 2126, 1718, 2), 5); ship(lot(s, 2052, 1700, 2));
    woodenHorse(lot(s, 2118, 1694, 2));
    // Rows of flats on edge in a rack, a stack of streetlamps, a phone box, a giant hand holding nothing.
    { Hand h = lot(s, 2150, 1712, 3); Pen &t = h.trim; uint32_t seed = 8; for (int i = 0; i <= 10; ++i) { const float x = -8 + 1.6f * (float)i;
            t.slab(K::Planks, x - .06f, x + .06f, 0, 4.6f, -.1f, .1f, kPlank, fSides | fT);
            t.slab(K::Planks, x - .06f, x + .06f, 0, 4.6f, -4.1f, -3.9f, kPlank, fSides | fT);
            if (i < 10) for (int j = 0; j < 4; ++j) if (rnd(seed) < .8f) { const float u = x + .3f + .33f * (float)j;
                t.slab(K::Plaster, u - .03f, u + .03f, .05f, pick(seed, 2.8f, 4.4f), -4.6f, pick(seed, -.2f, .5f),
                    nystreet::carPaint(seed) * .8f + Vec3(.08f, .07f, .06f), fAll);
            } } t.slab(K::Planks, -8.2f, 8.2f, 4.6f, 4.75f, -4.3f, .3f, kPlank * .8f, fAll); h.solid(-8, 8, 0, 4.6f, -4.5f, .4f, Surface::Wood);
        board(t, "FLATS - RETURN TO SAME SLOT", 0, 5.2f, .1f, 9, .8f, ink::cream, ink::black); }
    { Hand h = lot(s, 2146, 1684, 3); Pen& t = h.trim; const Vec3 c(.62f, .52f, .44f);
        t.slab(K::Planks, -1.6f, 1.6f, .03f, .3f, -1.2f, 1.2f, kPlank);
        t.pipe(t.of(K::Plaster), Vec3(0, .3f, 0), Vec3(0, 2.2f, 0), .75f, .62f, c, 11); t.ball(K::Plaster, 0, 2.8f, 0, 1.15f, 1.0f, .5f, c, 7, 11);
        for (int i = 0; i < 4; ++i) { const float x = -.85f + .56f * (float)i, l = i == 1 || i == 2 ? 1.5f : 1.15f;
            t.pipe(t.of(K::Plaster), Vec3(x, 3.4f, 0), Vec3(x * 1.2f, 3.4f + .6f * l, .15f), .27f, .25f, c, 8);
            t.pipe(t.of(K::Plaster), Vec3(x * 1.2f, 3.4f + .6f * l, .15f), Vec3(x * 1.25f, 3.4f + l, .55f), .25f, .2f, c, 8);
            t.ball(K::Plaster, x * 1.25f, 3.4f + l, .55f, .2f, .2f, .2f, c, 4, 8);
        } t.pipe(t.of(K::Plaster), Vec3(1.0f, 2.6f, .1f), Vec3(1.75f, 3.4f, .5f), .30f, .22f, c, 8);
        t.ball(K::Plaster, 1.75f, 3.4f, .5f, .22f, .22f, .22f, c, 4, 8); h.solid(-1.2f, 1.2f, 0, 3.6f, -.6f, .6f, Surface::Wood);
        h.look(0, 0, 2.6f, "Left hand of a giant. The right one is in Ohio"); }
    { Hand h = lot(s, 2110, 1712, 2);
        for (int i = 0; i < 5; ++i) {
            h.trim.pipe(K::Metal, Vec3(-3, .15f + .13f * (float)(i % 2), .3f * (float)i), Vec3(1.8f, .15f + .13f * (float)(i % 2), .3f * (float)i),
                .07f, Vec3(.06f, .12f, .10f), 6);
            h.trim.ball(K::Plaster, 2.05f, .22f + .1f * (float)(i % 2), .3f * (float)i, .22f, .20f, .22f, kCream, 4, 8);
        } h.solid(-3, 2.2f, 0, .4f, -.1f, 1.4f, Surface::Metal); h.kit.slab(K::Enamel, 3.8f, 4.8f, .03f, 2.5f, 0, 1.0f, ink::red, fSides | fT);
        for (int q : { 0, 1, 3 }) { Pen f = h.kit.in(4.3f, 0, .5f, q);
            for (int i = 0; i < 8; ++i) f.face(f.of(K::Metal), i & 1 ? .04f : -.36f, i & 1 ? .36f : -.04f, .5f + .42f * (float)(i / 2),
                .84f + .42f * (float)(i / 2), .51f, kPane); } h.solid(3.8f, 4.8f, 0, 2.5f, 0, 1.0f, Surface::Metal); }
    // Between the great things the small: under tarpaulins, on pallets, heads in the grass; and the crew's cars.
    uint32_t seed = 606;
    for (int i = 0; i < 40; ++i) {
        const float x = 2032.0f + 9.6f * (float)(i % 13) + pick(seed, -2.5f, 2.5f), z = 1681.0f + 11.5f * (float)(i / 13) + 5.0f * (float)(i % 2) +
            pick(seed, -2, 2); if ((x > 2045 && x < 2059 && z > 1690 && z < 1712) || (x > 2092 && x < 2125 && z < 1700) ||
            (x > 2112 && z > 1700) || (x > 2140 && z < 1690) || (x > 2073 && x < 2083 && z > 1710)) continue;
        Hand h = lot(s, x, z, dice(seed, 4)); const float w = pick(seed, .9f, 1.7f), y = pick(seed, 1.0f, 2.0f);
        if (i % 4 == 0) { const Vec3 c = i % 8 ? Vec3(.10f, .24f, .34f) : Vec3(.24f, .28f, .16f);
            for (int q = 0; q < 4; ++q) { Pen f = h.trim.in(0, 0, 0, q);
                f.sheet(f.of(K::Tarpaulin), Vec3(0, .4f, 1), Vec3(-w * 1.15f, .04f, w * 1.15f), Vec3(w * 1.15f, .04f, w * 1.15f),
                    Vec3(w * .8f, y, w * .8f), Vec3(-w * .8f, y, w * .8f), c * (q & 1 ? .9f : 1.0f));
                f.pipe(K::Moulded, Vec3(-w, y * .55f, w + .02f), Vec3(w, y * .55f, w + .02f), .02f, ink::cream, 3);
            } h.trim.floor(K::Tarpaulin, -w * .8f, w * .8f, -w * .8f, w * .8f, y, c * 1.1f); h.solid(-w, w, 0, y, -w, w, Surface::Wood); }
        else if (i % 4 == 1) { pallets(h.kit, 0, 0, 1); const Vec3 m(.58f, .56f, .50f);
            h.trim.turnedOn(K::Stone, 0, .14f, 0, { { .5f, 0 }, { .42f, .5f }, { .30f, .6f } }, m, 9);
            h.trim.ball(K::Stone, 0, 1.15f, 0, .42f, .52f, .46f, m, 7, 10); h.trim.ball(K::Stone, 0, 1.12f, .44f, .07f, .16f, .10f, m, 4, 6);
            for (float q : { -.16f, .16f }) h.trim.ball(K::Stone, q, 1.25f, .38f, .07f, .05f, .05f, m * .7f, 3, 6);
            h.trim.ball(K::Stone, 0, 1.42f, -.08f, .46f, .34f, .46f, m * .85f, 5, 9); h.solid(-.5f, .5f, 0, 1.7f, -.5f, .5f); }
        else if (i % 4 == 2) { for (int j = 0; j < 4; ++j) { const float a = pick(seed, -.2f, .2f);
                Pen q = h.trim.turned(-1.2f + .8f * (float)j, 0, 0, a);
                for (int m = 0; m < 12; ++m) { const float u = TWO_PI * (float)m / 12, v = TWO_PI * (float)(m + 1) / 12;
                    q.pipe(K::Wood, Vec3(0, .7f + .66f * std::sin(u), .66f * std::cos(u)), Vec3(0, .7f + .66f * std::sin(v), .66f * std::cos(v)),
                        .045f, ink::oak, 4);
                    if (m % 2 == 0) q.pipe(K::Wood, Vec3(0, .7f, 0), Vec3(0, .7f + .64f * std::sin(u), .64f * std::cos(u)), .025f, ink::oak, 3);
                } } h.solid(-1.4f, 1.4f, 0, 1.4f, -.7f, .7f, Surface::Wood); }
        else { for (int j = 0; j < 5; ++j) { const float a = -.9f + .9f * (float)(j % 3), b = j > 2 ? .84f : 0.0f;
                h.trim.slab(K::Wood, a - .42f + (j > 2 ? .45f : 0), a + .42f + (j > 2 ? .45f : 0), b, b + .82f, -.42f, .42f,
                    ink::pine * pick(seed, .7f, 1.1f), fStand);
                h.kit.face(h.kit.of(K::Plaster), a - .2f + (j > 2 ? .45f : 0), a + .2f + (j > 2 ? .45f : 0), b + .3f, b + .55f, .425f,
                    j & 1 ? ink::red : ink::black); } h.solid(-1.35f, 1.35f, 0, .84f, -.42f, .42f, Surface::Wood);
            h.solid(-.9f, .9f, .84f, 1.66f, -.42f, .42f, Surface::Wood); }
    }
    for (int i = 0; i < 7; ++i) { static const nystreet::Car kind[4] = {
            nystreet::Car::Saloon, nystreet::Car::Pickup, nystreet::Car::Estate, nystreet::Car::Van };
        Hand h = lot(s, 2052.0f + 6.2f * (float)i, 1668); if (i != 3) parked(h, 0, 0, i & 1 ? 0 : PI, kind[(i * 3) % 4], nystreet::carPaint(seed));
        h.kit.floor(K::Plaster, 3.0f, 3.12f, -2.6f, 2.6f, .045f, ink::white); }
    for (float x : { 2040.0f, 2086.0f, 2136.0f }) { Hand h = lot(s, x, 1674);
        h.trim.pipe(K::Brushed, Vec3(0, 0, 0), Vec3(0, 8, 0), .09f, ink::steel, 6);
        h.trim.slab(K::Ironwork, -.5f, .5f, 7.8f, 8.15f, 0, .4f, ink::iron, fAll); h.trim.face(h.trim.glow(), -.42f, .42f, 7.84f, 8.1f, .41f, kCool);
        h.solid(-.09f, .09f, 0, 8, -.09f, .09f, Surface::Metal); h.street(0, 7.8f, 1.2f, kCool, 260, 22); }
}
}}} // namespace pm::queenspart::works
