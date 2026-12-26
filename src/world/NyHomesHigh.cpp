// The five homes that stand on roofs.
//
// The houses under them are the district's own solid boxes and are not touched: each
// home is one more storey inside the roof's edge, in the brick of its house, with its
// street door on the pavement below and a lift between the two.
#include "NyHomesKit.h"

namespace pm {
namespace nyhome {
namespace {
using K = NySkin;

// One storey of brick on a roof: the floor, the roof, a parapet with a stone on it.
void storey(Builder& b, float W, float D, const Vec3& brick, const Vec3& ceiling) {
    b.slab(0, W, 0, D, -.25f, 0, Vec3(), Vec3(), brick, K::Brick);
    b.slab(0, W, 0, D, b.high, b.high + .22f, ceiling, Vec3(.085f, .085f, .09f), brick, K::Brick);
    Pen p = b.s(0, b.high + .22f);
    const float t = .22f, h = .38f;
    for (float z : { 0.0f, D - t }) p.slab(K::Brick, 0, W, 0, h, z, z + t, brick);
    for (float x : { 0.0f, W - t }) p.slab(K::Brick, x, x + t, 0, h, t, D - t, brick);
    for (float z : { -.05f, D - t - .05f }) p.slab(K::Stone, -.05f, W + .05f, h, h + .07f, z, z + t + .10f, ink::stone, Whole);
    for (float x : { -.05f, W - t - .05f }) p.slab(K::Stone, x, x + t + .10f, h, h + .07f, t + .05f, D - t - .05f, ink::stone, Whole);
}
Face_ room(const Vec3& col, const Vec3& skirt) { Face_ f; f.col = col; f.skirt = skirt; return f; }
Face_ dado(const Vec3& col, const Vec3& low, float to, const Vec3& skirt) { Face_ f = room(col, skirt); f.low = low; f.lowTo = to; return f; }
Face_ papered(Face_ f, bool stripes) { f.skin = stripes ? K::StripePaper : K::Damask; f.lowSkin = K::Wainscot; return f; }     // paper above, painted boards below
Face_ outside(const Vec3& brick) { Face_ f; f.skin = K::Brick; f.col = brick; return f; }
Face_ tiled(const Vec3& tile, const Vec3& above) { Face_ f; f.col = above; f.low = tile; f.lowTo = 1.35f; f.skirt = tile * .6f; return f; }
// Four walls round a storey; the gaps of each in the home's own metres.
void around(Builder& b, float W, float D, float t, const Face_& in, const Face_& out, std::vector<Gap> south, std::vector<Gap> north, std::vector<Gap> west, std::vector<Gap> east) {
    b.wallX(.5f * t, 0, W, t, in, out, std::move(south), 1); b.wallX(D - .5f * t, 0, W, t, out, in, std::move(north), -1);
    b.wallZ(.5f * t, t, D - t, t, in, out, std::move(west), 1); b.wallZ(W - .5f * t, t, D - t, t, out, in, std::move(east), -1);
}
// Bulbs on a wire between two points, for a roof on a warm night.
void bulbs(Pen p, const Vec3& a, const Vec3& b, float sag, int n) {
    auto at = [&](float t) { return lerp(a, b, t) - Vec3(0, sag * 4 * t * (1 - t), 0); };
    for (int i = 0; i < n; ++i) { const float t0 = (float)i / (float)n, t1 = (float)(i + 1) / (float)n; bar(p, at(t0), at(t1), .006f, ink::black, K::Moulded, 3); const Vec3 m = at(.5f * (t0 + t1)); nymesh::ball(p.glow(), p.at(m - Vec3(0, .06f, 0)), Vec3(.032f, .042f, .032f), ink::warm, 4, 6); }
}
void washing(Pen p, Dice& g, float len) {
    for (float x : { 0.0f, len }) { bar(p, Vec3(x, 0, 0), Vec3(x, 1.9f, 0), .025f, ink::iron); bar(p, Vec3(x, 1.8f, -.25f), Vec3(x, 1.8f, .25f), .016f, ink::iron); }
    static const Vec3 kCloth[5] = { { .66f, .66f, .62f }, { .50f, .16f, .12f }, { .20f, .32f, .50f }, { .60f, .54f, .38f }, { .30f, .40f, .30f } };
    for (float z : { -.2f, .2f }) { bar(p, Vec3(0, 1.82f, z), Vec3(len, 1.78f, z), .004f, ink::white, K::Moulded, 3); float x = .2f; while (x < len - .6f) { const float w = g.in(.28f, .55f), h = g.in(.35f, .75f); p.sheet(p.of(K::Moulded), Vec3(0, 0, 1), Vec3(x, 1.80f - h, z + .02f), Vec3(x + w, 1.80f - h, z + .05f), Vec3(x + w, 1.80f, z), Vec3(x, 1.80f, z), g.of(kCloth), true); x += w + g.in(.04f, .25f); } }
}
void planter(Pen p, Dice& g, float len, const Vec3& box) {
    p.slab(K::Wood, 0, len, 0, .42f, 0, .38f, box); p.floor(K::Wood, .03f, len - .03f, .03f, .35f, .43f, Vec3(.05f, .035f, .025f)); p.solid(0, len, 0, .42f, 0, .38f);
    for (float x = .12f; x < len - .08f; x += .17f) { const float h = g.in(.18f, .42f); for (int k = 0; k < 4; ++k) { const float a = 1.57f * (float)k + g.f(); const Vec3 o(x, .42f, .19f), t(x + .13f * std::sin(a), .42f + h, .19f + .12f * std::cos(a)), s(.035f * std::cos(a), 0, -.035f * std::sin(a)); p.sheet(p.of(K::Grass), Vec3(std::sin(a), .5f, std::cos(a)), o - s * .3f, o + s * .3f, t + s, t - s, ink::leaf * g.in(.8f, 1.6f), true); } if (g.chance(.35f)) p.ball(K::Plaster, x, .43f + h, .19f, .035f, .03f, .035f, g.chance(.5f) ? ink::pink : ink::yellow, 3, 6); }
}
}

void buildWalkup(Builder& b) {
    b.high = 2.7f; b.trim = Vec3(.58f, .56f, .48f); b.curtain = Vec3(.42f, .16f, .10f);
    const Vec3 brick(.36f, .26f, .24f), wall(.58f, .53f, .40f), skirt(.36f, .33f, .27f);
    storey(b, 11, 8, brick, Vec3(.62f, .60f, .53f));
    const Face_ in = papered(room(wall, skirt), true), out = outside(brick), bath = tiled(Vec3(.50f, .58f, .54f), Vec3(.60f, .58f, .50f));
    around(b, 11, 8, .25f, in, out, {}, { sash(6.35f, 7.65f), sash(9.90f, 10.55f) }, {}, { sash(1.3f, 2.55f), sash(2.85f, 4.1f), leaf(4.6f, 5.7f), sash(6.0f, 7.1f) });
    b.wallX(2.80f, .25f, 2.85f, .1f, in, bath); b.wallZ(2.80f, .25f, 2.75f, .1f, in, bath, { door(1.45f, 2.60f) });
    b.floor(.25f, 10.75f, .25f, 7.75f, Boards::Along, Vec3(.40f, .25f, .13f), Vec3(.28f, .17f, .09f));
    b.f(0, .004f).floor(K::Stone, .25f, 2.75f, .25f, 2.75f, 0, Vec3(.46f, .46f, .43f));
    kitchen(b.f(3.2f, 0, .25f), b.t(3.2f, 0, .25f), 3.6f, Vec3(.36f, .46f, .38f), Vec3(.40f, .30f, .20f), 2.10f, 1.50f, 0, true);
    tub(b.f(1.12f, 0, .25f), 1.62f, true, Vec3(.62f, .60f, .52f)); basin(b.f(.25f, 0, 1.90f, 1), b.t(.25f, 0, 1.90f, 1)); toilet(b.f(1.15f, 0, 2.75f, 2));
    closet(b.f(2.3f, 0, 7.75f, 2), b.t(2.3f, 0, 7.75f, 2), 1.05f, ink::pine * .7f, false);
    entryDoor(b.f(.25f, 0, 6.9f, 1), b.t(.25f, 0, 6.9f, 1), Vec3(.20f, .10f, .07f), false); telephone(b.f(.25f, 0, 5.75f, 1), b.t(.25f, 0, 5.75f, 1));
    looseBrick(b.f(5.65f, 0, 7.75f, 2), true); radiator(b.f(10.75f, 0, 2.7f, 3), 1.1f); doormat(b.t(.95f, 0, 6.9f, 1), Vec3(.28f, .20f, .11f));
    b.ceilingLamp(6.3f, 4.2f, 2.7f, Ceil::Shade, 90, 10); b.ceilingLamp(1.5f, 1.5f, 2.7f, Ceil::Globe, 45, 5); b.ceilingLamp(1.6f, 5.6f, 2.7f, Ceil::Bulb, 45, 7);
    // The pipe that climbs from the flat below, and a crack in the plaster over it.
    Pen p = b.f(); bar(p, Vec3(10.68f, 0, .33f), Vec3(10.68f, 2.7f, .33f), .035f, ink::steel, K::Metal, 7); for (int i = 0; i < 7; ++i) b.t().face(b.fine.of(K::Plaster), 6.95f + .07f * (float)i, 7.02f + .07f * (float)i, 2.30f + .04f * (float)((i * 5) % 4), 2.31f + .04f * (float)((i * 5) % 4), .2515f, wall * .55f);
    // Outside: boards on the tar, a rail round them, washing, bulbs.
    b.slab(11, 14.15f, 0, 8, -.25f, 0, Vec3(), Vec3(), brick * .8f, K::Brick); b.floor(11, 14.15f, 0, 8, Boards::Deck, Vec3(.34f, .28f, .21f), Vec3(.26f, .21f, .16f));
    railing(b.f(14.10f, 0, 0, 3), .05f, 7.95f, 1.05f, ink::iron, K::Ironwork); for (float z : { .05f, 7.95f }) railing(b.f(0, 0, z), 11.0f, 14.06f, 1.05f, ink::iron, K::Ironwork);
    washing(b.t(11.5f, 0, 1.55f), b.g, 2.2f); bulbs(b.f(), Vec3(11.02f, 2.45f, 3.9f), Vec3(14.10f, 1.75f, 7.9f), .25f, 8); bar(p, Vec3(14.10f, 1.05f, 7.9f), Vec3(14.10f, 1.78f, 7.9f), .012f, ink::iron);
    b.f().lamp(12.4f, 2.0f, 6.0f, ink::warm, 45, 7);
    chimney(b.s(4.0f, 2.92f, 7.2f), 1.1f, .6f, 1.1f, brick * .9f); aerial(b.f(8.8f, 2.92f, 2.0f), 2.4f); aerial(b.f(1.2f, 2.92f, 5.2f), 1.8f);
    furnitureLedges(b, ink::pine); b.rooms(.40f, .55f);
    b.street(Vec3(-342.9f, 0, 531.2f), "214", false, Vec3()); b.lifts("Rooftop room, five flights up", "the street");
}

void buildRailroad(Builder& b) {
    b.high = 2.75f; b.trim = Vec3(.50f, .42f, .30f); b.curtain = Vec3(.56f, .52f, .40f);
    const Vec3 brick(.27f, .22f, .22f), skirt(.30f, .23f, .15f);
    const float W = 22.3f, D = 7.3f;
    storey(b, W, D, brick, Vec3(.60f, .57f, .49f));
    // Every room papered by a different tenant.
    const Vec3 paper[5] = { { .30f, .38f, .34f }, { .50f, .34f, .28f }, { .62f, .56f, .36f }, { .34f, .36f, .46f }, { .60f, .60f, .55f } };
    const float at[6] = { .2f, 5.2f, 9.35f, 14.45f, 19.95f, 22.1f };
    const Face_ out = outside(brick);
    const std::vector<Gap> north[5] = { {}, { sash(6.4f, 7.6f) }, { sash(12.6f, 13.9f) }, { sash(15.2f, 16.4f), sash(17.6f, 18.8f) }, {} };
    for (int i = 0; i < 5; ++i) {                                  // wall by wall, so that each room keeps its paper
        const Face_ in = i == 4 ? tiled(Vec3(.40f, .52f, .56f), paper[4]) : papered(dado(paper[i], paper[i] * .55f, .95f, skirt), i % 2 == 0);
        const float a = i ? at[i] : 0, c = i == 4 ? W : at[i + 1];
        b.wallX(.125f, a, c, .25f, in, out); b.wallX(D - .125f, a, c, .25f, out, in, north[i], -1);
        if (i == 0) b.wallZ(.125f, .25f, 7.05f, .25f, in, out, { sash(1.25f, 2.5f), sash(3.0f, 4.25f), sash(4.75f, 6.0f) }, 1);
        if (i == 4) b.wallZ(W - .125f, .25f, 7.05f, .25f, out, in, { sash(2.4f, 3.4f, 1.15f, 2.2f) }, -1);
        if (i < 4) b.wallZ(at[i + 1], .25f, 7.05f, .1f, i == 3 ? tiled(Vec3(.40f, .52f, .56f), paper[4]) : papered(dado(paper[i + 1], paper[i + 1] * .55f, .95f, skirt), i % 2 != 0), in, { i == 3 ? door(4.9f, 6.05f) : arch(4.5f, 5.75f) });
    }
    b.floor(.25f, 9.35f, .25f, 7.05f, Boards::Along, Vec3(.34f, .20f, .10f), Vec3(.25f, .14f, .07f)); b.floor(9.40f, 14.40f, .25f, 7.05f, Boards::Checks, Vec3(.60f, .58f, .50f), Vec3(.24f, .07f, .05f));
    b.floor(14.45f, 19.95f, .25f, 7.05f, Boards::Along, Vec3(.34f, .20f, .10f), Vec3(.25f, .14f, .07f)); b.floor(20.0f, 22.05f, .25f, 7.05f, Boards::Tiles, Vec3(.60f, .60f, .56f), Vec3(.06f, .07f, .09f));
    kitchen(b.f(9.5f, 0, .25f), b.t(9.5f, 0, .25f), 3.15f, Vec3(.60f, .55f, .40f), Vec3(.52f, .52f, .48f), 2.02f, 1.45f, 0, true); tub(b.f(13.55f, 0, .25f), 1.6f, false, Vec3());
    toilet(b.f(21.2f, 0, .25f)); basin(b.f(22.05f, 0, 4.6f, 3), b.t(22.05f, 0, 4.6f, 3)); radiator(b.f(20.0f, 0, 3.0f, 1), .8f);
    closet(b.f(8.45f, 0, 7.05f, 2), b.t(8.45f, 0, 7.05f, 2), 1.0f, ink::walnut, false); looseBrick(b.f(5.8f, 0, 7.05f, 2), false);
    entryDoor(b.f(10.55f, 0, 7.05f, 2), b.t(10.55f, 0, 7.05f, 2), Vec3(.10f, .16f, .12f), false, "5 R"); telephone(b.f(11.75f, 0, 7.05f, 2), b.t(11.75f, 0, 7.05f, 2)); doormat(b.t(10.55f, 0, 6.45f, 0), Vec3(.24f, .19f, .13f));
    radiator(b.f(.25f, 0, 3.62f, 1), 1.1f); radiator(b.f(7.0f, 0, 7.05f, 2), 1.0f); radiator(b.f(15.8f, 0, 7.05f, 2), 1.0f);
    b.ceilingLamp(2.7f, 3.7f, 2.75f, Ceil::Globe, 90, 9); b.ceilingLamp(7.2f, 3.8f, 2.75f, Ceil::Shade, 70, 8); b.ceilingLamp(12.0f, 3.6f, 2.75f, Ceil::Tube, 95, 9, Vec3(.92f, .96f, .90f)); b.ceilingLamp(17.1f, 3.8f, 2.75f, Ceil::Shade, 80, 9); b.ceilingLamp(21.0f, 3.4f, 2.75f, Ceil::Bulb, 50, 7);
    // Tin roses pressed in the parlour's ceiling, and a line across the bathroom.
    Pen q = b.t(); for (int j = 0; j < 9; ++j) for (int i = 0; i < 7; ++i) q.disc(q.of(K::Plaster), Vec3(.60f + .69f * (float)i, 2.742f, .62f + .76f * (float)j), Vec3(0, -1, 0), .16f, Vec3(.50f, .47f, .39f), 6);
    { Pen w = b.t(20.05f, 0, 6.6f); bar(w, Vec3(0, 2.2f, 0), Vec3(1.95f, 2.18f, 0), .004f, ink::white, K::Moulded, 3); for (int i = 0; i < 4; ++i) w.sheet(w.of(K::Moulded), Vec3(0, 0, 1), Vec3(.2f + .42f * (float)i, 1.75f - .1f * (float)(i % 2), .02f), Vec3(.52f + .42f * (float)i, 1.75f - .1f * (float)(i % 2), .03f), Vec3(.52f + .42f * (float)i, 2.19f, 0), Vec3(.2f + .42f * (float)i, 2.19f, 0), i % 2 ? ink::sky : ink::white, true); }
    chimney(b.s(9.3f, 2.97f, 6.4f), 1.3f, .6f, 1.2f, brick * .9f); aerial(b.f(3.0f, 2.97f, 2.0f), 2.2f); aerial(b.f(18.0f, 2.97f, 4.5f), 2.0f);
    furnitureLedges(b, ink::oak); b.rooms(.38f, .50f);
    b.street(Vec3(442.9f, 0, -330.0f), "61", false, Vec3()); b.lifts("Railroad flat, top floor", "the avenue");
}

void buildLoft(Builder& b) {
    b.high = 4.9f; b.trim = Vec3(.16f, .17f, .18f);
    const Vec3 brick(.25f, .20f, .20f), lime(.56f, .54f, .49f), skirt(.14f, .14f, .15f);
    storey(b, 18, 15, brick, Vec3(.36f, .30f, .23f));
    Face_ in; in.skin = K::Brick; in.col = Vec3(.40f, .25f, .20f); in.skirt = skirt;
    around(b, 18, 15, .3f, in, outside(brick), { steel(1.8f, 6.0f, .9f, 4.3f), steel(7.2f, 11.2f, .9f, 4.3f) }, { steel(3.7f, 7.1f, .9f, 4.3f), steel(8.4f, 11.9f, .9f, 4.3f) },
           { steel(1.0f, 4.7f, .9f, 4.3f), steel(5.7f, 9.4f, .9f, 4.3f), steel(10.4f, 14.0f, .9f, 4.3f) }, {});
    b.floor(.3f, 17.7f, .3f, 14.7f, Boards::Across, Vec3(.38f, .27f, .16f), Vec3(.24f, .17f, .11f));
    // The gallery: a floor on two columns, with the bath and the kitchen under it.
    const float up = 2.55f; const Vec3 plank(.42f, .29f, .16f);
    b.slab(12.3f, 17.7f, .3f, 7.6f, up - .2f, up, lime, Vec3(), Vec3(.09f, .095f, .10f), K::Metal);
    b.base = up; b.floor(12.3f, 17.7f, .3f, 7.6f, Boards::Along, plank, plank * .8f); b.base = 0;
    railing(b.f(12.35f, up, 0, 3), .32f, 7.55f, 1.05f, ink::iron, K::Ironwork); railing(b.f(0, up, 7.55f), 12.38f, 13.55f, 1.05f, ink::iron, K::Ironwork); railing(b.f(0, up, 7.55f), 14.85f, 17.68f, 1.05f, ink::iron, K::Ironwork);
    flight(b.f(14.2f, 0, 11.65f, 2), 1.2f, 15, up / 15.0f, .27f, plank, Vec3(.10f, .10f, .11f), false);
    { Pen r = b.f(); for (float x : { 13.57f, 14.83f }) { bar(r, Vec3(x, .95f, 11.65f), Vec3(x, up + .98f, 7.62f), .022f, ink::iron, K::Ironwork, 6); for (int i = 0; i < 6; ++i) { const float t = (float)i / 5.0f, z = 11.55f - 3.85f * t, y = std::floor((11.65f - z) / .27f + 1) * up / 15.0f; bar(r, Vec3(x, y, z), Vec3(x, .95f + (11.65f - z) / 4.03f * (up + .03f), z), .011f, ink::iron); } } }
    const float tall = b.high; b.high = up - .2f; const Face_ tile = tiled(Vec3(.18f, .34f, .36f), Vec3(.56f, .57f, .54f));
    b.wallZ(14.25f, .3f, 3.4f, .1f, tile, room(lime, skirt), { door(1.95f, 3.1f) }); b.wallX(3.45f, 14.2f, 17.7f, .1f, room(lime, skirt), tile); b.high = tall;
    b.f(0, .004f).floor(K::Stone, 14.3f, 17.7f, .3f, 3.4f, 0, Vec3(.12f, .14f, .15f)); toilet(b.f(14.8f, 0, .3f)); tub(b.f(16.72f, 0, .3f), 1.75f, true, Vec3(.55f, .56f, .54f)); basin(b.f(17.7f, 0, 2.0f, 3), b.t(17.7f, 0, 2.0f, 3)); b.f().lamp(16.0f, 2.1f, 2.0f, ink::warm, 50, 5);
    kitchen(b.f(17.7f, 0, 3.6f, 3), b.t(17.7f, 0, 3.6f, 3), 3.2f, Vec3(.13f, .16f, .18f), Vec3(.46f, .33f, .19f), 1.17f, 1.75f, 0, false);
    closet(b.f(17.7f, up, 6.92f, 3), b.t(17.7f, up, 6.92f, 3), 1.05f, Vec3(.30f, .22f, .14f), false);
    entryDoor(b.f(17.7f, 0, 11.6f, 3), b.t(17.7f, 0, 11.6f, 3), Vec3(.14f, .15f, .16f), true); telephone(b.f(17.7f, 0, 9.2f, 3), b.t(17.7f, 0, 9.2f, 3)); looseBrick(b.f(7.75f, 0, 14.7f, 2), true);
    // What held the warehouse up: timber on iron, a hoist left on its rail.
    Pen p = b.f(); for (float x : { 3.0f, 8.6f, 12.3f }) p.slab(K::Wood, x - .15f, x + .15f, 4.52f, 4.88f, .3f, 14.7f, Vec3(.26f, .17f, .10f), Left | Right | Under);
    for (int i = 0; i < 12; ++i) p.slab(K::Wood, .3f, 17.7f, 4.74f, 4.89f, .80f + 1.2f * (float)i, .90f + 1.2f * (float)i, Vec3(.30f, .20f, .12f), Front | Back | Under);
    auto column = [&](float x, float z, float h) { p.turnedOn(K::Metal, x, 0, z, { { .16f, 0 }, { .16f, .10f }, { .085f, .18f }, { .075f, h - .35f }, { .10f, h - .30f }, { .17f, h - .06f }, { .17f, h } }, Vec3(.10f, .14f, .13f), 10); p.solid(x - .08f, x + .08f, 0, h, z - .08f, z + .08f, Surface::Metal); };
    column(8.6f, 4.0f, 4.52f); column(8.6f, 9.75f, 4.52f); column(12.45f, .9f, up - .2f); column(12.45f, 5.6f, up - .2f);
    p.slab(K::Ironwork, .3f, 12.3f, 4.30f, 4.46f, 10.42f, 10.50f, ink::iron, Whole); p.slab(K::Ironwork, 5.0f, 5.35f, 4.05f, 4.30f, 10.32f, 10.60f, ink::yellow * .7f, Whole); bar(p, Vec3(5.17f, 4.05f, 10.46f), Vec3(5.17f, 3.1f, 10.46f), .012f, ink::iron); hoop(p, 5.17f, 3.03f, 10.46f, .07f, .015f, ink::iron, K::Ironwork, 8, -PI, HALF_PI);
    radiator(b.f(.3f, 0, 7.55f, 1), 1.8f); radiator(b.f(.3f, 0, 12.2f, 1), 1.8f); radiator(b.f(9.2f, 0, .3f), 1.8f);
    b.ceilingLamp(5.0f, 7.5f, 4.9f, Ceil::Factory, 170, 14); b.ceilingLamp(9.8f, 11.4f, 4.9f, Ceil::Factory, 150, 12); b.ceilingLamp(8.0f, 2.6f, 4.9f, Ceil::Factory, 120, 12); b.ceilingLamp(15.6f, 5.3f, up - .2f, Ceil::Tube, 80, 8, Vec3(1, .90f, .74f)); b.ceilingLamp(15.2f, 5.0f, 4.72f, Ceil::Globe, 70, 8); b.ceilingLamp(16.2f, 11.4f, 4.9f, Ceil::Factory, 110, 11);
    // The painted name of the firm, still on the inside of the wall.
    b.t(17.7f, 0, 9.2f, 3).text(b.fine.of(K::Plaster), "COOPERAGE", 1.6f, 3.75f, .010f, .55f, Vec3(.60f, .55f, .44f), { .18f });
    p.slab(K::Wood, 6.0f, 6.4f, 5.12f, 5.2f, 3.0f, 3.4f, ink::oak); aerial(b.f(15.5f, 5.12f, 12.5f), 2.6f);
    furnitureLedges(b, Vec3(.30f, .20f, .12f)); b.rooms(.52f, .40f);
    b.street(Vec3(1919.0f, 0, 693.4f), "THE COOPERAGE", false, Vec3()); b.lifts("Warehouse loft, top floor", "the quay");
}

void buildOverShop(Builder& b) {
    b.high = 2.75f; b.trim = Vec3(.62f, .60f, .54f); b.curtain = Vec3(.24f, .36f, .40f);
    const Vec3 brick(.26f, .29f, .32f), skirt(.52f, .50f, .44f);
    const float W = 18.2f, D = 7.65f;
    storey(b, W, D, brick, Vec3(.62f, .61f, .57f));
    const Vec3 paint[4] = { { .50f, .55f, .50f }, { .62f, .50f, .26f }, { .46f, .42f, .52f }, { .62f, .62f, .58f } };
    const float at[5] = { 0, 7.0f, 11.35f, 15.75f, W };
    const std::vector<Gap> north[4] = { { sash(2.75f, 4.15f), sash(4.95f, 6.25f) }, {}, { sash(13.0f, 14.3f) }, {} };
    const Face_ out = outside(brick), tile = tiled(Vec3(.56f, .36f, .34f), paint[3]);
    for (int i = 0; i < 4; ++i) {
        const Face_ in = i == 3 ? tile : i == 1 ? dado(paint[1], Vec3(.36f, .42f, .38f), 1.1f, skirt) : room(paint[i], skirt);
        b.wallX(.125f, at[i], at[i + 1], .25f, in, out); b.wallX(D - .125f, at[i], at[i + 1], .25f, out, in, north[i], -1);
        if (i == 0) b.wallZ(.125f, .25f, 7.4f, .25f, in, out, { sash(1.2f, 2.5f), sash(3.15f, 4.45f), sash(5.1f, 6.4f) }, 1);
        if (i == 3) b.wallZ(W - .125f, .25f, 7.4f, .25f, out, in, { sash(1.9f, 2.9f, 1.15f, 2.2f) }, -1);
        if (i < 3) b.wallZ(at[i + 1], .25f, 7.4f, .1f, i == 2 ? tile : i == 0 ? dado(paint[1], Vec3(.36f, .42f, .38f), 1.1f, skirt) : room(paint[i + 1], skirt), in, { i ? door(4.7f, 5.85f) : arch(4.6f, 5.9f) });
    }
    b.floor(.25f, 7.0f, .25f, 7.4f, Boards::Herring, Vec3(.42f, .27f, .14f), Vec3(.30f, .18f, .09f)); b.floor(7.05f, 11.3f, .25f, 7.4f, Boards::Checks, Vec3(.58f, .56f, .48f), Vec3(.14f, .24f, .24f)); b.floor(11.35f, 15.75f, .25f, 7.4f, Boards::Across, Vec3(.42f, .28f, .15f), Vec3(.32f, .20f, .10f)); b.floor(15.8f, 17.95f, .25f, 7.4f, Boards::Tiles, Vec3(.60f, .58f, .54f), Vec3(.40f, .16f, .14f));
    kitchen(b.f(7.15f, 0, .25f), b.t(7.15f, 0, .25f), 4.05f, Vec3(.62f, .59f, .48f), Vec3(.36f, .10f, .07f), 2.40f, 1.75f, 1, true);
    tub(b.f(16.88f, 0, .25f), 1.8f, true, Vec3(.60f, .40f, .36f)); basin(b.f(17.95f, 0, 3.6f, 3), b.t(17.95f, 0, 3.6f, 3)); toilet(b.f(17.95f, 0, 5.2f, 3));
    closet(b.f(12.3f, 0, 7.4f, 2), b.t(12.3f, 0, 7.4f, 2), 1.05f, ink::oak * .8f, true); looseBrick(b.f(11.4f, 0, 2.75f, 1), false);
    entryDoor(b.f(8.55f, 0, 7.4f, 2), b.t(8.55f, 0, 7.4f, 2), Vec3(.10f, .18f, .28f), false, "2"); telephone(b.f(10.25f, 0, 7.4f, 2), b.t(10.25f, 0, 7.4f, 2)); doormat(b.t(8.55f, 0, 6.8f), Vec3(.30f, .22f, .12f));
    radiator(b.f(.25f, 0, 3.8f, 1), 1.2f); radiator(b.f(5.6f, 0, 7.4f, 2), 1.1f); radiator(b.f(13.65f, 0, 7.4f, 2), 1.0f);
    ceilingFan(b.f(3.7f, 0, 4.0f), 2.75f);
    b.ceilingLamp(3.7f, 5.6f, 2.75f, Ceil::Globe, 80, 9); b.ceilingLamp(2.2f, 1.9f, 2.75f, Ceil::Globe, 60, 8); b.ceilingLamp(9.2f, 3.0f, 2.75f, Ceil::Shade, 90, 9); b.ceilingLamp(13.6f, 4.2f, 2.75f, Ceil::Globe, 75, 8); b.ceilingLamp(16.9f, 3.6f, 2.75f, Ceil::Globe, 50, 7);
    // A picture rail, and a flower box outside the front window.
    Pen p = b.t(); for (float z : { .25f, 7.375f }) p.slab(K::Wood, .25f, 6.95f, 2.42f, 2.46f, z, z + .025f, b.trim, Whole);
    planter(b.f(0, .22f, 3.15f, 3), b.g, 1.3f, Vec3(.10f, .20f, .14f));
    chimney(b.s(11.3f, 2.97f, 6.8f), 1.2f, .55f, 1.0f, brick * .85f); aerial(b.f(4.2f, 2.97f, 3.4f), 2.3f);
    furnitureLedges(b, ink::white * .9f); b.rooms(.42f, .50f);
    b.street(Vec3(2559.0f, 0, 771.0f), "8", false, Vec3()); b.lifts("Flat over the shop", "the street");
}

void buildPenthouse(Builder& b) {
    b.high = 3.1f; b.trim = Vec3(.10f, .10f, .105f);
    const Vec3 stone(.52f, .50f, .46f), white(.66f, .65f, .61f), skirt(.60f, .59f, .55f);
    const float W = 14.7f, D = 9.4f;
    storey(b, W, D, stone, Vec3(.66f, .65f, .62f));
    const Face_ in = room(white, skirt), out = outside(stone), tile = tiled(Vec3(.46f, .44f, .40f), white);
    Face_ warm = room(Vec3(.40f, .27f, .16f), skirt); warm.skin = K::Wood;
    around(b, W, D, .25f, in, out, {}, { steel(.55f, 5.2f, .22f, 2.85f), glazed(5.6f, 7.6f, 2.6f), steel(9.75f, 14.0f, .22f, 2.85f) }, {}, { steel(4.7f, 6.4f, .9f, 2.6f) });
    b.wallZ(9.25f, .25f, 9.15f, .1f, in, warm, { door(4.3f, 5.5f, 2.4f) }); b.wallX(3.95f, 9.3f, 14.45f, .1f, warm, tile, { door(9.7f, 10.9f, 2.3f) });
    b.floor(.25f, 14.45f, 3.95f, 9.15f, Boards::Herring, Vec3(.46f, .32f, .18f), Vec3(.36f, .24f, .13f)); b.floor(.25f, 9.2f, .25f, 3.95f, Boards::Herring, Vec3(.46f, .32f, .18f), Vec3(.36f, .24f, .13f)); b.floor(9.3f, 14.45f, .25f, 3.9f, Boards::Checks, Vec3(.60f, .59f, .55f), Vec3(.52f, .50f, .46f));
    kitchen(b.f(.35f, 0, .25f), b.t(.35f, 0, .25f), 4.0f, Vec3(.60f, .59f, .56f), Vec3(.09f, .09f, .10f), 2.70f, 1.95f, 1, true);
    shower(b.f(9.35f, 0, .25f), 1.1f, 1.0f, Vec3(.40f, .44f, .42f)); basin(b.f(12.2f, 0, .25f), b.t(12.2f, 0, .25f)); basin(b.f(11.55f, 0, .25f), b.t(11.55f, 0, .25f)); toilet(b.f(13.6f, 0, .25f)); tub(b.f(14.45f, 0, 2.7f, 3), 1.8f, false, Vec3());
    closet(b.f(9.3f, 0, 7.5f, 1), b.t(9.3f, 0, 7.5f, 1), 1.2f, Vec3(.40f, .27f, .16f), true); looseBrick(b.f(8.45f, 0, .25f), false);
    entryDoor(b.f(6.95f, 0, .25f), b.t(6.95f, 0, .25f), Vec3(.12f, .12f, .13f), true, "PH"); telephone(b.f(5.35f, 0, .25f), b.t(5.35f, 0, .25f));
    for (float x : { 1.85f, 4.2f, 11.0f, 12.9f }) radiator(b.f(x, 0, 9.15f, 2), 1.3f);
    b.ceilingLamp(3.0f, 6.4f, 3.1f, Ceil::Globe, 110, 10); b.ceilingLamp(6.8f, 5.6f, 3.1f, Ceil::Globe, 90, 10); b.ceilingLamp(2.7f, 3.0f, 3.1f, Ceil::Shade, 90, 8); b.ceilingLamp(6.9f, 1.9f, 3.1f, Ceil::Globe, 60, 7); b.ceilingLamp(12.0f, 6.6f, 3.1f, Ceil::Globe, 80, 9); b.ceilingLamp(12.0f, 2.1f, 3.1f, Ceil::Globe, 70, 7);
    // The terrace: slabs, planters along the edge, a pergola at the east end.
    b.slab(0, 15.3f, D, 13.4f, -.25f, 0, Vec3(), Vec3(), stone, K::Stone);
    Pen p = b.f(); for (int j = 0; j < 6; ++j) for (int i = 0; i < 20; ++i) p.floor(K::Stone, .765f * (float)i + .006f, .765f * (float)(i + 1) - .006f, D + .667f * (float)j + .006f, D + .667f * (float)(j + 1) - .006f, 0, Vec3(.46f, .44f, .40f) * b.g.in(.9f, 1.05f));
    p.floor(K::Stone, 0, 15.3f, D, 13.4f, -.008f, Vec3(.16f, .15f, .14f));
    railing(b.f(0, 0, 13.35f), .05f, 15.25f, 1.08f, ink::iron, K::Ironwork); railing(b.f(.05f, 0, 0, 3), D + .02f, 13.31f, 1.08f, ink::iron, K::Ironwork); railing(b.f(15.25f, 0, 0, 3), D + .02f, 13.31f, 1.08f, ink::iron, K::Ironwork);
    planter(b.f(1.2f, 0, 12.90f), b.g, 5.0f, Vec3(.20f, .20f, .20f)); planter(b.f(8.3f, 0, 12.90f), b.g, 5.4f, Vec3(.20f, .20f, .20f));
    for (float x : { 10.6f, 14.5f }) for (float z : { 9.75f, 12.35f }) { p.slab(K::Wood, x - .06f, x + .06f, 0, 2.35f, z - .06f, z + .06f, ink::oak * .8f); p.solid(x - .06f, x + .06f, 0, 2.35f, z - .06f, z + .06f); }
    for (float z : { 9.75f, 12.35f }) p.slab(K::Wood, 10.3f, 14.8f, 2.35f, 2.50f, z - .05f, z + .05f, ink::oak * .8f, Whole); for (int i = 0; i < 9; ++i) p.slab(K::Wood, 10.5f + .5f * (float)i, 10.57f + .5f * (float)i, 2.50f, 2.62f, 9.5f, 12.6f, ink::oak, Whole);
    p.slab(K::Wood, 11.3f, 13.6f, .38f, .44f, 9.62f, 10.08f, ink::oak, Whole); for (float x : { 11.4f, 13.4f }) p.slab(K::Wood, x, x + .10f, 0, .38f, 9.66f, 10.04f, ink::oak * .8f); p.solid(11.3f, 13.6f, 0, .44f, 9.62f, 10.08f);
    bulbs(p, Vec3(10.6f, 2.32f, 9.75f), Vec3(14.5f, 2.32f, 12.35f), .30f, 9); bulbs(p, Vec3(14.5f, 2.32f, 9.75f), Vec3(10.6f, 2.32f, 12.35f), .30f, 9); p.lamp(12.5f, 1.95f, 11.1f, ink::warm, 60, 8); p.lamp(3.2f, 2.3f, 9.9f, ink::warm, 45, 7);
    p.slab(K::Ironwork, 3.1f, 3.3f, 2.95f, 3.05f, D, D + .30f, ink::iron, Whole);
    b.s(0, 3.32f, 0).slab(K::Metal, 6.0f, 8.6f, 0, 1.3f, 3.0f, 5.0f, Vec3(.30f, .31f, .32f)); aerial(b.f(12.5f, 3.32f, 3.0f), 2.8f);
    furnitureLedges(b, Vec3(.40f, .27f, .16f)); b.rooms(.62f, .55f);
    b.street(Vec3(-190.0f, 0, 391.5f), "GREEN COURT", true, Vec3(.05f, .14f, .10f)); b.lifts("Penthouse", "the street");
}

} // namespace nyhome
} // namespace pm
