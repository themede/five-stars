// The three homes that stand on the ground, or on the water.
#include "NyHomesKit.h"

namespace pm {
namespace nyhome {
namespace {
using K = NySkin;
Face_ room(const Vec3& col, const Vec3& skirt) { Face_ f; f.col = col; f.skirt = skirt; return f; }
Face_ outside(K skin, const Vec3& col) { Face_ f; f.skin = skin; f.col = col; return f; }
Face_ tiled(const Vec3& tile, const Vec3& above) { Face_ f; f.col = above; f.low = tile; f.lowTo = 1.35f; f.skirt = tile * .6f; return f; }

// A window that is only looked at: a frame, dark glass, a blind half down. The pen is on the wall, +z out.
void blindWindow(Pen p, float w, float h, const Vec3& stone, const Vec3& frame, bool lit) {
    const float x = .5f * w; const Vec3 glass = lit ? Vec3(.42f, .30f, .16f) : ink::pane;
    if (lit) p.face(p.glow(), -x, x, 0, h, .012f, glass); else p.face(p.of(K::Metal), -x, x, 0, h, .012f, glass);
    p.face(p.of(K::Plaster), -x, x, h * .72f, h, .016f, Vec3(.46f, .42f, .32f));
    for (float a : { -x, x - .05f }) p.slab(K::Wood, a, a + .05f, 0, h, .012f, .06f, frame, Whole); for (float y : { 0.0f, .5f * h - .025f, h - .05f }) p.slab(K::Wood, -x + .05f, x - .05f, y, y + .05f, .012f, .05f, frame, Whole);
    p.slab(K::Stone, -x - .12f, x + .12f, -.13f, 0, 0, .13f, stone, Whole); p.slab(K::Stone, -x - .12f, x + .12f, h, h + .20f, 0, .09f, stone, Whole); p.slab(K::Stone, -x - .16f, x + .16f, h + .20f, h + .27f, 0, .15f, stone * 1.05f, Whole);
}
// Steps with a rail at each hand; the pen at the foot, going up along +z.
void stoop(Pen p, float w, int n, float rise, float tread, const Vec3& stone) {
    flight(p, w, n, rise, tread, stone, stone * .85f); const float top = rise * (float)n, len = tread * (float)n;
    for (float s : { -1.0f, 1.0f }) { const float x = s * (.5f * w + .06f); bar(p, Vec3(x, .95f, .05f), Vec3(x, top + .95f, len), .022f, ink::iron, K::Ironwork, 6); for (int i = 0; i <= n; ++i) { const float z = clampf(tread * (float)i, .05f, len); bar(p, Vec3(x, std::min(rise * (float)i, top), z), Vec3(x, .95f + top * z / len, z), .010f, ink::iron); } p.turnedOn(K::Ironwork, x, 0, .02f, { { .06f, 0 }, { .06f, .08f }, { .03f, .14f }, { .025f, .95f }, { .055f, 1.02f }, { .035f, 1.10f }, { 0, 1.12f } }, ink::iron, 8); p.solid(x - .05f, x + .05f, 0, top + .95f, len * .55f, len, Surface::Metal); p.solid(x - .05f, x + .05f, 0, .95f + .4f * top, 0, len * .55f, Surface::Metal); }
}
void bush(Pen p, Dice& g, float x, float z, float r, const Vec3& col) { for (int i = 0; i < 16; ++i) { const float a = TWO_PI * g.f(), u = g.f(); const Vec3 o(x + r * .5f * std::sin(a), .1f + u * r, z + r * .5f * std::cos(a)), t(x + r * 1.1f * std::sin(a), .15f + u * r * 1.5f, z + r * 1.1f * std::cos(a)), s(.10f * std::cos(a), .05f, -.10f * std::sin(a)); p.sheet(p.of(K::Grass), Vec3(std::sin(a), .7f, std::cos(a)), o - s * .4f, o + s * .4f, t + s, t - s, col * g.in(.7f, 1.4f), true); } p.ball(K::Grass, x, r * .55f, z, r * .75f, r * .6f, r * .75f, col * .6f, 4, 8); }
}

void buildBrownstone(Builder& b) {
    b.high = 3.3f; b.trim = Vec3(.30f, .16f, .08f); b.curtain = Vec3(.36f, .07f, .06f);
    const Vec3 brown(.30f, .165f, .115f), lip(.36f, .20f, .14f), skirt(.26f, .14f, .07f), green(.24f, .32f, .25f), cream(.62f, .57f, .44f);
    const float W = 14, D = 6.8f, G = -1.56f;                       // G: the ground, seen from the parlour floor
    Pen s = b.s();
    Face_ hall = room(Vec3(.50f, .42f, .28f), skirt), front = room(green, skirt), back = room(Vec3(.52f, .44f, .40f), skirt);
    hall.skin = front.skin = K::Damask; back.skin = K::StripePaper;
    const Face_ out = outside(K::Stone, brown), kit = room(cream, skirt), tile = tiled(Vec3(.56f, .58f, .54f), cream);
    // The house: a cellar storey, our floor, and two more over it that are only looked at.
    b.slab(0, W, 0, D, G, 0, Vec3(), Vec3(), brown * .85f, K::Stone);
    b.slab(0, W, 0, D, 3.3f, 3.6f, Vec3(.66f, .64f, .57f), Vec3(), brown, K::Stone);
    s.slab(K::Stone, 0, W, 3.6f, 10.4f, 0, D, brown, Left | Right | Front | Back); s.floor(K::Stone, 0, W, 0, D, 10.4f, Vec3(.09f, .09f, .095f)); s.solid(0, W, 3.6f, 10.4f, 0, D, Surface::Stone);
    b.wallX(.15f, .3f, 3.85f, .3f, kit, out, {}, 1); b.wallX(.15f, 3.85f, 8.03f, .3f, back, out, {}, 1); b.wallX(.15f, 8.03f, W - .3f, .3f, front, out, {}, 1);
    b.wallX(D - .15f, .3f, 3.85f, .3f, out, kit); b.wallX(D - .15f, 3.85f, 6.275f, .3f, out, tile); b.wallX(D - .15f, 6.275f, 8.03f, .3f, out, back); b.wallX(D - .15f, 8.03f, W - .3f, .3f, out, hall);
    b.wallZ(.15f, 0, D, .3f, kit, out, { leaf(1.3f, 2.5f, 2.35f), sash(3.3f, 4.7f, .85f, 2.6f) }, 1);
    b.wallZ(W - .15f, 0, 5.0f, .3f, out, front, { sash(.95f, 2.1f, .45f, 2.75f), sash(2.75f, 3.9f, .45f, 2.75f) }, -1); b.wallZ(W - .15f, 5.0f, D, .3f, out, hall, { door(5.2f, 6.4f, 2.45f) }, 0);
    b.wallZ(3.85f, .3f, 6.5f, .1f, back, kit, { arch(2.1f, 3.6f, 2.5f) }); b.wallZ(8.025f, .3f, 4.95f, .15f, front, back, { arch(1.5f, 3.3f, 2.6f) }); b.wallZ(8.025f, 4.95f, 6.5f, .15f, hall, back, { door(5.2f, 6.35f, 2.3f) });
    b.wallX(5.0f, 8.1f, 13.7f, .1f, hall, front, { arch(12.05f, 13.35f, 2.5f) }); b.wallX(4.675f, 3.9f, 6.35f, .15f, tile, back); b.wallZ(6.275f, 4.75f, 6.5f, .15f, back, tile, { door(5.0f, 6.15f) });
    b.floor(.3f, 3.85f, .3f, 6.5f, Boards::Checks, Vec3(.58f, .56f, .48f), Vec3(.20f, .10f, .07f)); b.floor(3.85f, 8.03f, .3f, 6.5f, Boards::Along, Vec3(.36f, .21f, .10f), Vec3(.27f, .15f, .07f)); b.floor(8.03f, 13.7f, .3f, 5.0f, Boards::Herring, Vec3(.38f, .22f, .10f), Vec3(.26f, .14f, .065f)); b.floor(8.03f, 13.7f, 5.0f, 6.5f, Boards::Tiles, Vec3(.56f, .52f, .44f), Vec3(.20f, .08f, .06f));
    b.f(0, .004f).floor(K::Stone, 3.9f, 6.2f, 4.75f, 6.5f, 0, Vec3(.50f, .52f, .50f));
    kitchen(b.f(3.75f, 0, 6.5f, 2), b.t(3.75f, 0, 6.5f, 2), 3.40f, Vec3(.20f, .30f, .26f), Vec3(.44f, .30f, .17f), 1.40f, 2.10f, 0, false);
    { Pen r = b.f(.35f, 0, .3f), q = b.t(.35f, 0, .3f); pad(r, .02f, .66f, .06f, 1.50f, .02f, .62f, .06f, Vec3(.62f, .63f, .60f), K::Metal); r.slab(K::Metal, .03f, .65f, .12f, 1.38f, .62f, .65f, Vec3(.66f, .67f, .64f), Whole); r.slab(K::Metal, .57f, .595f, .76f, 1.0f, .65f, .69f, ink::chrome, Whole); q.slab(K::Plaster, .12f, .28f, .96f, 1.16f, .6505f, .652f, ink::paper, Front); r.solid(0, .68f, 0, 1.5f, 0, .67f, Surface::Metal); }
    shower(b.f(4.80f, 0, 6.5f, 2), .88f, .88f, Vec3(.42f, .52f, .50f)); basin(b.f(5.12f, 0, 6.5f, 2), b.t(5.12f, 0, 6.5f, 2)); toilet(b.f(5.68f, 0, 6.5f, 2));
    closet(b.f(4.45f, 0, .3f), b.t(4.45f, 0, .3f), 1.0f, ink::walnut, false); telephone(b.f(2.4f, 0, .3f), b.t(2.4f, 0, .3f)); looseBrick(b.f(12.15f, 0, .3f), true); fireplace(b.f(10.9f, 0, .3f), b.t(10.9f, 0, .3f), 1.5f, Vec3(.52f, .50f, .46f), true); doormat(b.t(12.9f, 0, 5.8f, 1), Vec3(.26f, .19f, .11f)); radiator(b.f(8.5f, 0, 6.5f, 2), .6f);
    b.ceilingLamp(10.8f, 2.7f, 3.3f, Ceil::Globe, 100, 9); b.ceilingLamp(11.0f, 5.8f, 3.3f, Ceil::Lantern, 60, 8); b.ceilingLamp(5.8f, 2.9f, 3.3f, Ceil::Globe, 80, 8); b.ceilingLamp(1.9f, 3.6f, 3.3f, Ceil::Shade, 80, 8); b.ceilingLamp(5.0f, 5.5f, 3.3f, Ceil::Globe, 45, 5);
    // A plaster cornice in the front room and a rose round the lamp.
    Pen t = b.t(); for (int i = 0; i < 3; ++i) { const float o = .16f - .05f * (float)i, y = 3.14f + .05f * (float)i; t.slab(K::Plaster, 8.1f, 13.7f, y, y + .05f, .3f, .3f + o, cream, Under | Front); t.slab(K::Plaster, 8.1f, 13.7f, y, y + .05f, 4.95f - o, 4.95f, cream, Under | Back); }
    for (float r : { .42f, .30f, .18f }) t.disc(t.of(K::Plaster), Vec3(10.8f, 3.295f - (.45f - r) * .06f, 2.7f), Vec3(0, -1, 0), r, cream * (r > .35f ? .9f : 1.05f), 18);

    // The front, and the two houses beside it that share it.
    for (int h = -1; h <= 1; ++h) {
        const float z0 = D * (float)h; Pen f0 = b.s(0, 0, z0), f = b.f(W, 0, z0, 1);
        if (h) { f0.slab(K::Stone, 0, W, G, 10.4f, 0, D, h < 0 ? Vec3(.36f, .20f, .15f) : Vec3(.27f, .16f, .13f), Left | Right | (h < 0 ? Back : Front)); f0.floor(K::Stone, 0, W, 0, D, 10.4f, Vec3(.09f, .09f, .095f)); f0.solid(0, W, G, 10.4f, 0, D, Surface::Stone);
            for (float z : { 1.52f, 3.32f }) blindWindow(f.in(-z, .45f, 0), 1.15f, 2.3f, lip, b.trim, h > 0 && z < 2); f.in(-5.8f, 0, 0).slab(K::Wood, -.60f, .60f, 0, 2.4f, .01f, .05f, h < 0 ? Vec3(.05f, .12f, .20f) : Vec3(.22f, .05f, .05f), Whole);
            stoop(b.f(W + 3.42f, G, z0 + 5.8f, 3), 1.5f, 9, 1.56f / 9, .28f, lip * .9f); f0.slab(K::Stone, W, W + .90f, G, 0, 5.05f, 6.55f, lip * .9f); f0.solid(W - .01f, W + .90f, G, 0, 5.05f, 6.55f, Surface::Stone); }
        for (int k = 0; k < 2; ++k) for (float z : { 1.52f, 3.32f, 5.7f }) { blindWindow(f.in(-z, 4.25f + 3.1f * (float)k, 0), 1.05f, 1.95f, lip, b.trim, (h + 2 + k + (int)z) % 3 == 0); blindWindow(b.f(0, 4.25f + 3.1f * (float)k, z0 + z, 3), 1.0f, 1.85f, lip, b.trim, (h + 1 + k + (int)z) % 4 == 0); }
        for (float z : { 1.52f, 3.32f }) blindWindow(f.in(-z, G + .35f, 0), 1.0f, .85f, lip, ink::iron, false);
        f0.slab(K::Stone, W, W + .10f, -.18f, .02f, 0, D, lip, Whole); f0.slab(K::Wood, W, W + .55f, 10.05f, 10.55f, 0, D, Vec3(.13f, .08f, .06f), Whole); for (int i = 0; i < 8; ++i) f0.slab(K::Wood, W, W + .42f, 9.70f, 10.05f, .35f + .84f * (float)i, .50f + .84f * (float)i, Vec3(.16f, .10f, .07f), Whole);
        f0.slab(K::Stone, W, W + .22f, 2.50f, 2.80f, 4.98f, 6.62f, lip * 1.1f, Whole); for (float z : { 4.98f, 6.42f }) f0.slab(K::Stone, W, W + .16f, 0, 2.50f, z, z + .20f, lip, Whole);
    }
    stoop(b.f(W + 3.42f, G, 5.8f, 3), 1.5f, 9, 1.56f / 9, .28f, lip); b.s().slab(K::Stone, W, W + .90f, G, 0, 5.05f, 6.55f, lip); b.s().solid(W - .01f, W + .90f, G, 0, 5.05f, 6.55f, Surface::Stone);
    b.f(W, 0, 5.8f, 1).text(b.fit.of(K::Plaster), "17", 0, 2.65f, .235f, .17f, ink::brass, { .18f }); b.ceilingLamp(W + .45f, 4.86f, 2.45f, Ceil::Lantern, 55, 8);
    // Area railings and a path to the pavement.
    for (int h = -1; h <= 1; ++h) { railing(b.f(W + 1.5f, G, 0, 3), D * (float)h + .15f, D * (float)h + 4.85f, 1.0f, ink::iron, K::Ironwork); }
    for (int i = 0; i < 12; ++i) b.f(0, G).slab(K::Stone, W + 3.5f + .92f * (float)i, W + 4.38f + .92f * (float)i, -.10f, .075f, 5.1f, 6.5f, ink::stone * b.g.in(.8f, .95f)); b.f(0, G).solid(W + 3.5f, W + 14.5f, -.2f, .075f, 5.1f, 6.5f, Surface::Stone);

    // Behind: a wooden landing, steps, and the garden down to the water.
    Pen p = b.f(); const float Y = -1.5f; const Vec3 deck(.30f, .22f, .15f);
    b.slab(-2.2f, 0, .9f, 5.4f, -.16f, 0, Vec3(.16f, .11f, .08f), Vec3(), deck * .8f, K::Wood); b.floor(-2.2f, 0, .9f, 5.4f, Boards::Deck, deck, deck * .8f); for (float z : { 1.0f, 5.3f }) p.slab(K::Wood, -2.15f, -2.03f, Y, -.16f, z - .06f, z + .06f, deck);
    flight(b.f(-4.44f, Y, 1.9f, 1), 1.4f, 8, .1875f, .28f, deck, deck * .7f, false); railing(b.f(-2.16f, 0, 0, 3), 2.68f, 5.36f, 1.0f, deck * .8f, K::Wood); railing(b.f(0, 0, 5.36f), -2.12f, -.02f, 1.0f, deck * .8f, K::Wood); railing(b.f(0, 0, .94f), -2.12f, -.02f, 1.0f, deck * .8f, K::Wood);
    b.slab(-16, 0, 0, D, Y - .20f, Y, Vec3(), Vec3(), brown * .7f, K::Stone); p.floor(K::Grass, -16, 0, 0, D, Y, Vec3(.40f, .52f, .24f));
    for (int j = 0; j < 4; ++j) for (int i = 0; i < 5; ++i) p.slab(K::Stone, -10.7f + .84f * (float)i, -9.9f + .84f * (float)i, Y - .02f, Y + .012f, 1.75f + .84f * (float)j, 2.55f + .84f * (float)j, ink::stone * b.g.in(.75f, .95f), Standing); for (int i = 0; i < 6; ++i) p.slab(K::Stone, -6.4f + .75f * (float)(i % 3), -5.85f + .75f * (float)(i % 3), Y - .02f, Y + .010f, 1.7f + .4f * (float)(i % 3) + .0f * (float)i, 2.2f + .4f * (float)(i % 3), ink::stone * .8f, Standing);
    for (float z : { .06f, D - .06f }) { p.slab(K::Wood, -16, 0, Y, Y + 1.7f, z - .03f, z + .03f, Vec3(.26f, .19f, .13f)); p.solid(-16, 0, Y, Y + 1.7f, z - .05f, z + .05f); for (int i = 0; i < 9; ++i) p.slab(K::Wood, -15.95f + 1.98f * (float)i, -15.83f + 1.98f * (float)i, Y, Y + 1.82f, z - .06f, z + .06f, Vec3(.22f, .16f, .11f)); }
    railing(b.f(-15.94f, Y, 0, 3), .12f, D - .12f, 1.05f, ink::iron, K::Ironwork);
    for (int i = 0; i < 7; ++i) { bush(b.f(0, Y), b.g, -14.2f + 1.45f * (float)i, i % 2 ? 6.25f : 6.3f, .42f, ink::leaf); if (i > 1) bush(b.f(0, Y), b.g, -14.2f + 1.45f * (float)i, .55f, .36f, ink::leaf * 1.3f); }
    p.lamp(-1.2f, 2.2f, 3.0f, ink::warm, 50, 8); p.lamp(-8.6f, .6f, 6.2f, ink::warm, 35, 7); { Pen l = b.f(-8.6f, Y, 6.3f); bar(l, Vec3(0, 0, 0), Vec3(0, 2.0f, 0), .022f, ink::iron); l.slab(l.glow(), -.07f, .07f, 2.0f, 2.2f, -.07f, .07f, ink::warm, Whole); l.slab(K::Ironwork, -.10f, .10f, 2.2f, 2.24f, -.10f, .10f, ink::iron, Whole); }
    furnitureLedges(b, ink::walnut); b.rooms(.44f, .55f);
}

void buildHouseboat(Builder& b) {
    b.high = 2.3f; b.trim = Vec3(.62f, .60f, .52f); b.curtain = Vec3(.50f, .16f, .10f);
    const Vec3 hull(.045f, .09f, .11f), blue(.14f, .28f, .34f), cream(.62f, .56f, .42f), pine(.44f, .30f, .16f), skirt(.30f, .20f, .11f), deck(.36f, .27f, .18f);
    Face_ out = outside(K::Wood, blue), in = room(cream, skirt); in.low = pine; in.lowTo = 1.0f; in.lowSkin = K::Wainscot; const Face_ tile = tiled(Vec3(.42f, .54f, .56f), cream);
    Pen s = b.s(), p = b.f();
    // The hull: a barge's, its ends raked, a white line above the water.
    const float W = 18, D = 6; const Vec3 u[4] = { { 0, 0, 0 }, { W, 0, 0 }, { W, 0, D }, { 0, 0, D } }, l[4] = { { 1.4f, -1.6f, .35f }, { W - .7f, -1.6f, .35f }, { W - .7f, -1.6f, D - .35f }, { 1.4f, -1.6f, D - .35f } }, n[4] = { { 0, -.2f, -1 }, { 1, -.4f, 0 }, { 0, -.2f, 1 }, { -1, -.7f, 0 } };
    for (int i = 0; i < 4; ++i) { const int j = (i + 1) % 4; const Vec3 a = lerp(u[i], l[i], .16f), c = lerp(u[j], l[j], .16f); s.sheet(s.of(K::Enamel), n[i], u[i], u[j], c, a, ink::white); s.sheet(s.of(K::Enamel), n[i], a, c, l[j], l[i], hull); }
    s.solid(0, W, -1.6f, 0, 0, D, Surface::Wood); b.floor(0, 3.2f, 0, D, Boards::Deck, deck, deck * .8f); b.floor(14.6f, W, 0, D, Boards::Deck, deck, deck * .8f); b.floor(3.2f, 14.6f, 0, .35f, Boards::Along, deck, deck * .8f); b.floor(3.2f, 14.6f, 5.65f, D, Boards::Along, deck, deck * .8f);
    b.floor(3.32f, 14.48f, .47f, 5.53f, Boards::Along, Vec3(.46f, .32f, .18f), Vec3(.36f, .24f, .13f));
    b.wallX(.41f, 3.2f, 14.6f, .12f, in, out, { port(3.6f, 4.9f, 1.05f, 1.85f), port(8.9f, 11.1f, 1.18f, 1.88f) }, 1); b.wallX(5.59f, 3.2f, 14.6f, .12f, out, in, { port(9.0f, 11.4f, 1.12f, 1.85f), port(12.75f, 13.9f, 1.05f, 1.85f) }, -1);
    b.wallZ(3.26f, .47f, 5.53f, .12f, in, out, { door(1.0f, 2.15f, 2.0f), port(3.4f, 4.9f, 1.05f, 1.85f) }, 1); b.wallZ(14.54f, .47f, 5.53f, .12f, out, in, { door(4.1f, 5.25f, 2.0f) }, -1);
    b.wallZ(7.0f, .47f, 5.53f, .1f, in, in, { door(1.0f, 2.2f, 2.0f) }); b.wallZ(8.60f, 3.65f, 5.53f, .1f, in, tile); b.wallX(3.70f, 7.05f, 8.55f, .1f, tile, in, { door(7.25f, 8.4f, 2.0f) }); b.f(0, .004f).floor(K::Stone, 7.05f, 8.55f, 3.75f, 5.53f, 0, Vec3(.40f, .46f, .46f));
    // A roof one could sunbathe on, a pipe through it, a dinghy nobody has rowed for years.
    b.slab(3.0f, 14.8f, .15f, 5.85f, 2.3f, 2.44f, Vec3(.60f, .57f, .47f), Vec3(.42f, .42f, .40f), Vec3(.60f, .58f, .50f), K::Wood);
    for (int i = 0; i < 8; ++i) p.slab(K::Wood, 3.32f, 14.48f, 2.22f, 2.295f, .85f + .62f * (float)i, .92f + .62f * (float)i, pine * .8f, Front | Back | Under);
    { Pen r = b.f(12.4f, 2.44f, 3.0f); const Vec3 a[5] = { { -1.3f, .5f, 0 }, { -.5f, .42f, .52f }, { .9f, .42f, .45f }, { .9f, .42f, -.45f }, { -.5f, .42f, -.52f } }; for (int i = 0; i < 5; ++i) { const Vec3 q0 = a[i], q1 = a[(i + 1) % 5], c(0, .05f, 0), m0 = Vec3(q0.x * .75f, .02f, q0.z * .5f), m1 = Vec3(q1.x * .75f, .02f, q1.z * .5f); r.sheet(r.of(K::SignBoard), (q0 + q1) * .5f - c, q0, q1, m1, m0, ink::red * .8f, true); } r.floor(K::SignBoard, -.65f, .6f, -.2f, .2f, .05f, deck); r.slab(K::SignBoard, -.10f, .12f, .32f, .36f, -.46f, .46f, deck, Whole); }
    p.pipe(p.of(K::Ironwork), Vec3(13.9f, 2.44f, 3.9f), Vec3(13.9f, 3.35f, 3.9f), .07f, .07f, ink::iron, 9); p.pipe(p.of(K::Ironwork), Vec3(13.9f, 3.40f, 3.9f), Vec3(13.9f, 3.50f, 3.9f), .13f, .03f, ink::iron, 9);
    for (int i = 0; i < 3; ++i) { Pen q = b.f(4.2f + 1.3f * (float)i, 2.44f, 5.2f); q.slab(K::SignBoard, -.45f, .45f, 0, .24f, -.16f, .16f, i == 1 ? ink::red * .7f : ink::green * 1.4f); for (int k = 0; k < 5; ++k) bush(q.in(0, .15f, 0), b.g, -.34f + .17f * (float)k, 0, .14f, k % 2 ? ink::leaf * 1.5f : ink::leaf); }
    kitchen(b.f(11.55f, 0, 5.53f, 2), b.t(11.55f, 0, 5.53f, 2), 2.8f, Vec3(.20f, .36f, .40f), Vec3(.46f, .31f, .17f), 1.12f, 1.72f, 2, false); basin(b.f(7.75f, 0, 5.53f, 2), b.t(7.75f, 0, 5.53f, 2)); toilet(b.f(8.25f, 0, 5.53f, 2));
    closet(b.f(5.75f, 0, .47f), b.t(5.75f, 0, .47f), 1.0f, pine, true); telephone(b.f(12.25f, 0, 5.53f, 2), b.t(12.25f, 0, 5.53f, 2));
    { Pen h = b.t(13.4f, 0, 2.85f); h.slab(K::Wood, -.32f, .32f, 0, .008f, -.28f, .28f, pine * .7f, Standing); h.slab(K::Bronze, -.31f, .31f, .008f, .010f, -.27f, -.25f, ink::brass, Top); hoop(h.in(0, 0, .18f), 0, .02f, 0, .035f, .005f, ink::brass, K::Bronze, 8); }
    b.ceilingLamp(10.0f, 2.8f, 2.22f, Ceil::Lantern, 80, 8); b.ceilingLamp(13.2f, 3.4f, 2.22f, Ceil::Lantern, 55, 7); b.ceilingLamp(5.1f, 2.5f, 2.22f, Ceil::Lantern, 60, 6); b.ceilingLamp(7.8f, 4.5f, 2.3f, Ceil::Globe, 35, 4);
    // Rails, a wheel, a lifebuoy, her name.
    railing(b.f(.06f, 0, 0, 3), .10f, 5.90f, .95f, ink::white * .9f, K::Enamel, true, .5f); for (float z : { .06f, 5.94f }) railing(b.f(0, 0, z), .06f, 3.2f, .95f, ink::white * .9f, K::Enamel, true, .5f); railing(b.f(0, 0, .06f), 14.6f, 17.94f, .95f, ink::white * .9f, K::Enamel, true, .5f); railing(b.f(17.94f, 0, 0, 3), .10f, 5.90f, .95f, ink::white * .9f, K::Enamel, true, .5f); railing(b.f(0, 0, 5.94f), 16.75f, 17.94f, .95f, ink::white * .9f, K::Enamel, true, .5f);
    { Pen w = b.f(14.61f, 1.35f, 1.2f, 1); hoop(w, 0, 0, .05f, .30f, .055f, ink::white, K::Moulded, 16); for (int i = 0; i < 4; ++i) hoop(w, 0, 0, .05f, .30f, .060f, ink::red, K::Moulded, 1, HALF_PI * (float)i - .2f, HALF_PI * (float)i + .2f); }
    b.f(W - .02f, 0, 3.0f, 1).text(b.fit.of(K::Plaster), "SECOND WIND", 0, -.55f, .02f, .34f, ink::white, { .17f, .12f });
    // The finger pier: piles, planks, a gangway of three easy steps, lines to the bollards.
    const float y = -.40f; Pen q = b.f(0, y); s.solid(-2, 20.05f, y - .3f, y, 6.7f, 8.9f, Surface::Wood); b.base = y; b.floor(-2, 20.05f, 6.7f, 8.9f, Boards::Across, deck * .9f, deck * .65f); b.base = 0; q.slab(K::Wood, -2, 20.05f, -.30f, -.004f, 6.7f, 8.9f, deck * .5f, Left | Right | Front | Back | Under);
    for (int i = 0; i < 7; ++i) for (float z : { 6.72f, 8.88f }) { const float x = -1.7f + 3.4f * (float)i; if (x > 15.0f && x < 17.2f && z < 7) continue; q.pipe(q.of(K::Wood), Vec3(x, -3.5f, z), Vec3(x, .85f, z), .14f, .13f, Vec3(.17f, .13f, .10f), 8); q.solid(x - .12f, x + .12f, -1, .85f, z - .12f, z + .12f); if (i % 2 && z < 7) for (int k = 0; k < 6; ++k) { const float t0 = (float)k / 6, t1 = (float)(k + 1) / 6; const Vec3 a(x, .55f, 6.72f), c(x + 1.4f, .45f, 5.95f); auto at = [&](float t) { return lerp(a, c, t) - Vec3(0, .9f * t * (1 - t), 0); }; bar(q, at(t0), at(t1), .018f, Vec3(.40f, .34f, .22f), K::Plaster, 4); } }
    flight(b.f(16.0f, y, 7.4f, 2), 1.3f, 3, .40f / 3, .50f, deck * 1.1f, deck, false); { Pen r = b.f(); for (float x : { 15.33f, 16.67f }) { bar(r, Vec3(x, y + .95f, 7.4f), Vec3(x, .95f, 5.96f), .018f, ink::white * .9f); bar(r, Vec3(x, y, 7.38f), Vec3(x, y + .95f, 7.38f), .016f, ink::white * .9f); bar(r, Vec3(x, 0, 5.96f), Vec3(x, .95f, 5.96f), .016f, ink::white * .9f); r.solid(x - .03f, x + .03f, y, .95f, 5.95f, 7.4f, Surface::Metal); } }
    { Pen m = b.f(19.4f, y, 8.55f, 0); m.slab(K::Wood, -.05f, .05f, 0, 1.0f, -.05f, .05f, deck); m.slab(K::Metal, -.12f, .12f, 1.0f, 1.24f, -.18f, .18f, ink::red, Whole); m.text(m.of(K::Plaster), "3", 0, 1.12f, .185f, .13f, ink::white, { .2f }); m.solid(-.06f, .06f, 0, 1.24f, -.06f, .06f); }
    for (float x : { 2.0f, 13.6f }) { Pen o = b.f(x, y, 8.70f); bar(o, Vec3(0, 0, 0), Vec3(0, 2.6f, 0), .035f, ink::iron, K::Ironwork, 7); o.turnedOn(K::Ironwork, 0, 2.62f, 0, { { .18f, 0 }, { .05f, .10f }, { 0, .12f } }, ink::iron, 10); nymesh::ball(o.glow(), o.f.at(0, 2.56f, 0), Vec3(.07f, .07f, .07f), ink::warm, 5, 8); o.lamp(0, 2.4f, 0, ink::warm, 60, 9); }
    b.f().lamp(16.0f, 1.95f, 3.4f, ink::warm, 40, 6); { Pen e = b.f(14.61f, 1.95f, 3.7f, 1); e.slab(K::Bronze, -.06f, .06f, -.02f, .16f, 0, .03f, ink::brass, Whole); nymesh::ball(e.glow(), e.f.at(0, .07f, .08f), Vec3(.05f, .06f, .05f), ink::warm, 4, 7); }
    furnitureLedges(b, pine); b.rooms(.50f, .40f);
}

void buildPorch(Builder& b) {
    b.trim = Vec3(.64f, .63f, .58f); b.curtain = Vec3(.56f, .54f, .44f);
    const Vec3 board(.46f, .56f, .58f), white(.66f, .65f, .60f), skirt(.52f, .50f, .44f), plank(.42f, .29f, .16f), deck(.36f, .35f, .33f);
    const float W = 9, D = 10.5f, G = -.54f, U = 3.0f;
    const Face_ out = outside(K::Wood, board), live = room(Vec3(.62f, .52f, .34f), skirt), kit = room(Vec3(.46f, .56f, .48f), skirt), bed = room(Vec3(.52f, .58f, .62f), skirt), front = room(Vec3(.60f, .50f, .46f), skirt), hall = room(white * .95f, skirt), tile = tiled(Vec3(.44f, .56f, .58f), white);
    Pen s = b.s(), p = b.f();
    b.slab(0, W, 0, D, G, 0, Vec3(), Vec3(), Vec3(.36f, .33f, .30f), K::Stone);
    // Downstairs.
    b.high = 2.7f;
    b.wallX(.1f, 0, W, .2f, kit, out, { sash(4.35f, 5.75f, .9f, 2.2f), sash(6.4f, 7.8f, .9f, 2.2f) }, 1); b.wallX(D - .1f, 0, W, .2f, out, live, { sash(1.2f, 2.6f, .75f, 2.2f), sash(3.3f, 4.7f, .75f, 2.2f), leaf(6.15f, 7.35f) }, -1);
    b.wallZ(.1f, .2f, 5.35f, .2f, kit, out, { sash(1.4f, 2.5f, .95f, 2.2f) }, 1); b.wallZ(.1f, 5.35f, D - .2f, .2f, live, out); b.wallZ(W - .1f, .2f, 5.35f, .2f, out, kit, { sash(.8f, 2.0f, .95f, 2.2f) }, -1); b.wallZ(W - .1f, 5.35f, D - .2f, .2f, out, live);
    b.wallX(5.35f, .2f, 8.8f, .1f, live, kit, { arch(4.5f, 6.1f) }); b.wallZ(7.60f, 5.4f, 9.35f, .1f, live, live);
    b.floor(.2f, 8.8f, 5.35f, 10.3f, Boards::Along, plank, plank * .75f); b.floor(.2f, 8.8f, .2f, 5.35f, Boards::Checks, Vec3(.60f, .58f, .50f), Vec3(.16f, .28f, .32f));
    kitchen(b.f(.3f, 0, .2f), b.t(.3f, 0, .2f), 3.6f, Vec3(.62f, .61f, .56f), Vec3(.42f, .28f, .15f), 2.10f, 1.35f, 0, true); telephone(b.f(8.8f, 0, 2.9f, 3), b.t(8.8f, 0, 2.9f, 3)); looseBrick(b.f(2.4f, 0, 5.3f, 2), false); radiator(b.f(7.1f, 0, .2f), 1.1f); doormat(b.t(6.75f, 0, 9.75f), Vec3(.28f, .21f, .12f)); radiator(b.f(1.9f, 0, 10.3f, 2), 1.1f);
    flight(b.f(8.225f, 0, 9.35f, 2), 1.15f, 16, U / 16, .245f, plank, white, true); { Pen r = b.f(); bar(r, Vec3(8.76f, .92f, 9.4f), Vec3(8.76f, U + .92f, 5.45f), .024f, plank * .8f, K::Wood, 6); r.turnedOn(K::Wood, 7.60f, 0, 9.42f, { { .06f, 0 }, { .06f, .25f }, { .035f, .35f }, { .035f, .95f }, { .06f, 1.0f }, { .05f, 1.10f }, { 0, 1.13f } }, plank * .8f, 8); }
    b.ceilingLamp(3.0f, 7.8f, 2.7f, Ceil::Globe, 90, 9); b.ceilingLamp(6.6f, 9.0f, 2.7f, Ceil::Lantern, 50, 7); b.ceilingLamp(4.7f, 2.9f, 2.7f, Ceil::Shade, 90, 9);
    // The floor between, with the stair's hole in it.
    b.slab(0, W, 0, 5.43f, 2.7f, U, white, Vec3(), board, K::Wood); b.slab(0, 7.65f, 5.43f, D, 2.7f, U, white, Vec3(), board, K::Wood); b.slab(8.8f, W, 5.43f, D, 2.7f, U, Vec3(), Vec3(), board, K::Wood, false); b.slab(7.65f, 8.8f, 10.3f, D, 2.7f, U, Vec3(), Vec3(), board, K::Wood, false);
    // Upstairs.
    b.base = U; b.high = 2.6f;
    b.wallX(.1f, 0, 6.05f, .2f, bed, out, { sash(1.0f, 2.2f, .85f, 2.1f), glazed(3.35f, 4.55f, 2.15f), sash(4.95f, 5.7f, .85f, 2.1f) }, 1); b.wallX(.1f, 6.05f, W, .2f, tile, out, { sash(7.5f, 8.3f, 1.45f, 2.15f) }, 1);
    b.wallX(D - .1f, 0, W, .2f, out, front, { sash(1.0f, 2.3f), sash(3.0f, 4.3f), sash(5.0f, 6.3f), sash(7.8f, 8.6f, 1.0f, 2.2f) }, -1);
    b.wallZ(.1f, .2f, 5.35f, .2f, bed, out); b.wallZ(.1f, 5.35f, D - .2f, .2f, front, out, { sash(5.9f, 7.1f) }, 1); b.wallZ(W - .1f, .2f, 3.65f, .2f, out, tile); b.wallZ(W - .1f, 3.65f, D - .2f, .2f, out, hall, { sash(4.0f, 5.1f), sash(6.6f, 7.7f, 1.0f, 2.2f) }, -1);
    b.wallX(5.35f, .2f, 7.65f, .1f, front, bed, { door(6.25f, 7.4f) }); b.wallZ(6.05f, .2f, 5.3f, .1f, hall, bed, { door(3.9f, 5.05f) }); b.wallX(3.65f, 6.1f, 8.8f, .1f, hall, tile, { door(6.2f, 7.35f) }); b.wallZ(7.60f, 5.4f, 10.3f, .1f, hall, front);
    b.floor(.2f, 8.8f, .2f, 5.43f, Boards::Along, plank * .95f, plank * .7f); b.floor(.2f, 7.55f, 5.43f, 10.3f, Boards::Along, plank * .95f, plank * .7f); b.f(0, .004f).floor(K::Stone, 6.1f, 8.8f, .2f, 3.6f, 0, Vec3(.48f, .52f, .52f));
    tub(b.f(7.95f, 0, .2f), 1.6f, true, Vec3(.60f, .60f, .54f)); toilet(b.f(6.5f, 0, .2f)); basin(b.f(8.8f, 0, 1.95f, 3), b.t(8.8f, 0, 1.95f, 3)); closet(b.f(4.55f, 0, 5.3f, 2), b.t(4.55f, 0, 5.3f, 2), 1.05f, white * .9f, false); radiator(b.f(1.6f, 0, .2f), .9f); radiator(b.f(3.65f, 0, 10.3f, 2), 1.1f);
    b.ceilingLamp(3.2f, 2.8f, 2.6f, Ceil::Globe, 75, 8); b.ceilingLamp(3.6f, 7.8f, 2.6f, Ceil::Shade, 80, 9); b.ceilingLamp(7.4f, 4.5f, 2.6f, Ceil::Globe, 55, 7); b.ceilingLamp(7.4f, 2.0f, 2.6f, Ceil::Globe, 45, 5);
    b.slab(0, W, 0, D, 2.6f, 2.72f, white, Vec3(), board, K::Wood);
    // Its roof: two slopes with the gable to the street, and a chimney.
    const float e = 2.62f, r = 5.0f, o = .45f; Pen v = b.s();
    for (float x : { -1.0f, 1.0f }) { const Vec3 a(4.5f + x * (4.5f + o), e - .22f, -o), c(4.5f + x * (4.5f + o), e - .22f, D + o), d(4.5f, r, D + o), f(4.5f, r, -o); v.sheet(v.of(K::Stone), Vec3(x, 1.6f, 0), a, c, d, f, Vec3(.13f, .12f, .13f)); v.sheet(v.of(K::Wood), Vec3(-x, -1.6f, 0), a - Vec3(0, .10f, 0), c - Vec3(0, .10f, 0), d - Vec3(0, .10f, 0), f - Vec3(0, .10f, 0), white * .7f); for (float z : { -o, D + o }) v.sheet(v.of(K::Wood), Vec3(0, 0, z > 0 ? 1.0f : -1.0f), Vec3(a.x, a.y - .10f, z), Vec3(a.x, a.y + .02f, z), Vec3(4.5f, r + .02f, z), Vec3(4.5f, r - .16f, z), white); v.sheet(v.of(K::Wood), Vec3(x, 0, 0), a - Vec3(0, .10f, 0), c - Vec3(0, .10f, 0), c, a, white); }
    for (float z : { 0.0f, D }) v.sheet(v.of(K::Wood), Vec3(0, 0, z > 0 ? 1.0f : -1.0f), Vec3(0, 2.6f, z), Vec3(W, 2.6f, z), Vec3(4.5f, r - .05f, z), Vec3(4.5f, r - .05f, z), board * 1.05f); blindWindow(b.f(4.5f, 3.15f, D), .8f, .9f, white, white, true); chimney(b.s(2.2f, 2.9f, 4.4f), .8f, .6f, 2.5f, Vec3(.36f, .17f, .12f));
    // The balcony.
    b.base = 0; b.slab(2.6f, 6.4f, -1.6f, 0, U - .16f, U, white * .8f, Vec3(), white, K::Wood); b.base = U; b.floor(2.6f, 6.4f, -1.6f, 0, Boards::Deck, deck, deck * .85f); b.base = 0;
    railing(b.f(0, U, -1.55f), 2.65f, 6.35f, 1.02f, white, K::Wood); for (float x : { 2.65f, 6.35f }) { railing(b.f(x, U, 0, 3), -1.51f, -.02f, 1.02f, white, K::Wood); p.slab(K::Wood, x - .06f, x + .06f, G, U - .16f, -1.58f, -1.46f, white); p.solid(x - .06f, x + .06f, G, U - .16f, -1.58f, -1.46f); } p.lamp(3.0f, U + 2.0f, -.5f, ink::warm, 35, 6);
    // The porch: boards, posts, a rail, a roof of its own, three steps.
    b.slab(0, W, D, 12.9f, G, 0, Vec3(), Vec3(), Vec3(.34f, .31f, .28f), K::Stone); b.floor(0, W, D, 12.9f, Boards::Deck, deck, deck * .85f);
    s.sheet(s.of(K::Stone), Vec3(0, 1, .3f), Vec3(-.2f, 2.98f, D), Vec3(W + .2f, 2.98f, D), Vec3(W + .2f, 2.62f, 13.2f), Vec3(-.2f, 2.62f, 13.2f), Vec3(.13f, .12f, .13f)); s.sheet(s.of(K::Wood), Vec3(0, -1, 0), Vec3(-.2f, 2.58f, D), Vec3(W + .2f, 2.58f, D), Vec3(W + .2f, 2.56f, 13.2f), Vec3(-.2f, 2.56f, 13.2f), Vec3(.40f, .56f, .60f)); s.slab(K::Wood, -.2f, W + .2f, 2.44f, 2.64f, 13.06f, 13.21f, white, Whole); for (float x : { -.2f, W + .12f }) s.sheet(s.of(K::Wood), Vec3(x, 0, 0), Vec3(x, 2.56f, D), Vec3(x, 2.56f, 13.1f), Vec3(x, 2.63f, 13.1f), Vec3(x, 2.98f, D), white, true);
    for (float x : { .10f, 3.0f, 5.85f, 7.65f, 8.90f }) { p.turnedOn(K::Wood, x, 0, 12.80f, { { .085f, 0 }, { .085f, .95f }, { .05f, 1.05f }, { .065f, 1.6f }, { .045f, 2.15f }, { .085f, 2.25f }, { .085f, 2.56f } }, white, 8); p.solid(x - .07f, x + .07f, 0, 2.56f, 12.73f, 12.87f); for (float k : { -1.0f, 1.0f }) if (x + k * .4f > 0 && x + k * .4f < W) for (int i = 0; i < 4; ++i) { const float a = HALF_PI * (float)i / 4, c = a + HALF_PI / 4; bar(p, Vec3(x + k * (.38f - .30f * std::cos(a)), 2.18f + .30f * std::sin(a), 12.8f), Vec3(x + k * (.38f - .30f * std::cos(c)), 2.18f + .30f * std::sin(c), 12.8f), .018f, white, K::Wood, 4); } }
    railing(b.f(0, 0, 12.8f), .2f, 5.75f, .92f, white, K::Wood); railing(b.f(0, 0, 12.8f), 7.75f, 8.8f, .92f, white, K::Wood); for (float x : { .10f, 8.90f }) railing(b.f(x, 0, 0, 3), D + .05f, 12.7f, .92f, white, K::Wood);
    flight(b.f(6.75f, G, 13.80f, 2), 1.7f, 3, .18f, .30f, deck, white, true); b.ceilingLamp(4.6f, 11.7f, 2.57f, Ceil::Lantern, 55, 8); b.f(5.6f, 0, D).text(b.fit.of(K::Plaster), "29", 0, 1.75f, .008f, .17f, ink::black, { .19f });
    // The yard: a path, a letter box, a fence with a gate left open, dune grass.
    Pen y = b.f(0, G); for (int i = 0; i < 3; ++i) y.slab(K::Stone, 6.1f, 7.4f, -.05f, .035f, 13.85f + .72f * (float)i, 14.5f + .72f * (float)i, ink::stone * b.g.in(.8f, 1), Standing);
    railing(b.f(0, G, 15.6f), -3.0f, 5.7f, .85f, white, K::Wood, true, .22f); railing(b.f(0, G, 15.6f), 7.8f, 12.0f, .85f, white, K::Wood, true, .22f); { Pen m = b.f(8.2f, G, 16.0f); m.slab(K::Wood, -.04f, .04f, 0, 1.05f, -.04f, .04f, white); m.slab(K::Metal, -.10f, .10f, 1.05f, 1.25f, -.20f, .20f, ink::blue * 1.5f, Whole); m.solid(-.05f, .05f, 0, 1.25f, -.05f, .05f); }
    for (int i = 0; i < 9; ++i) bush(y, b.g, i < 5 ? .7f + 1.15f * (float)i : -2.2f + 13.0f * (float)(i % 2), i < 5 ? 13.45f : 2.0f + 2.2f * (float)(i - 5), .38f, i % 2 ? ink::leaf : Vec3(.26f, .30f, .13f));
    furnitureLedges(b, white); b.rooms(.46f, .45f);
}

} // namespace nyhome
} // namespace pm
