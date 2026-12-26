// QueensHomesDetached.cpp - the wooden houses at the quiet end of the borough: five
// roofs, five ways to come to the door, a drive up one side with somebody's car on it
// and a garage at the end, a lawn before and another life behind.
#include "QueensHomesKit.h"

namespace pm { namespace queenspart { namespace qhomes {
namespace {
enum Entry { Veranda, HalfPorch, Portico, Glazed, Tower, Entries };
}

// The roof is what the street sees over its trees. Returns whether there is an attic window.
void roofOver(const Plot& p, Kit& r, Kit& b, const Vec3& tiles, int kind) {
    const float H = p.half, D = .5f * p.deep, y = p.h.high, over = .42f;
    const bool low = y < 4.5f;
    const Vec3 trim = kWhite * .92f, tint = p.h.tint;
    const S skin = p.wall == S::Brick && kind % 2 ? S::Plaster : p.wall;
    switch (kind) {
    case 0:                                                             // the gable to the street
        folded(r, false, 0, y, -D, D, { { -H, 0 }, { 0, .74f * H }, { H, 0 } }, over, tiles, skin, tint, trim);
        sash(r, 0, y + .27f * H + .1f, .03f, .62f, .62f, trim);
        for (float s : { -1.0f, 1.0f }) face(b, b[S::Wood], s * .78f - .13f, s * .78f + .13f, y + .27f * H - .55f, y + .27f * H + .75f, .035f,
            kDoors[p.h.look % 9]);
        break;
    case 1:                                                             // four slopes, one dormer or two
        hip(r[S::Metal], r.f.at(0, y, -D), p.h.out.x != 0 ? D : H, p.h.out.x != 0 ? H : D, .62f * H, over, tiles);
        if (low || p.h.look % 3) dormer(r, 0, y + .35f, -.9f, 1.05f, 1.0f, 2.2f, tiles, skin, tint);
        else for (float s : { -.42f, .42f }) dormer(r, s * H, y + .25f, -.8f, .72f, .95f, 1.7f, tiles, skin, tint);
        break;
    case 2: {                                                           // a barn's roof: a whole floor of bedrooms in it
        folded(r, true, 0, y, -D, H, { { -D, 0 }, { -.70f * D, .36f * D }, { 0, .60f * D }, { .70f * D, .36f * D }, { D, 0 } }, .30f, tiles, skin,
            tint, trim);
        const float w = .74f * H, dy = .06f * D, dz = -.10f * D;         // one long dormer under a lid
        slab(r, r[skin], -w, w, y + dy, y + .44f * D, dz - 1.6f, dz, tint, kFace3);
        r.sheet(r[S::Metal], Vec3(0, 1, .2f), Vec3(-w - .15f, y + .52f * D, dz - 1.9f), Vec3(w + .15f, y + .52f * D, dz - 1.9f),
            Vec3(w + .15f, y + .45f * D, dz + .22f), Vec3(-w - .15f, y + .45f * D, dz + .22f), tiles * 1.1f);
        face(r, r[S::Wood], -w - .15f, w + .15f, y + .45f * D - .13f, y + .45f * D, dz + .22f, trim);
        for (float s : { -.6f, 0.0f, .6f }) sash(r, s * w, y + .27f * D, dz + .02f, .46f, .55f, trim);
        break;
    }
    case 3: {                                                           // the ridge along the street, a wing across it
        folded(r, true, 0, y, -D, H, { { -D, 0 }, { 0, .52f * D }, { D, 0 } }, over, tiles, skin, tint, trim);
        const float x = (p.h.look & 2 ? .42f : -.42f) * H, w = .52f * H;
        folded(r, false, x, y, -.5f * D + .06f, .5f * D, { { -w, 0 }, { 0, .92f * w }, { w, 0 } }, .32f, tiles, skin, tint, trim);
        sash(r, x, y + .34f * w, .09f, .42f, .46f, trim, 1);
        if (low) dormer(r, -x, y + .45f, -1.0f, .8f, .95f, 1.9f, tiles, skin, tint);
        break;
    }
    default: {                                                          // a long slope to the street with two eyes in it
        folded(r, true, 0, y, -D, H, { { -D, 0 }, { -.05f * D, .66f * D }, { .05f * D, .66f * D }, { D, 0 } }, over, tiles, skin, tint, trim);
        for (float s : { -.5f, .5f }) dormer(r, s * H, y + .55f, -.95f, .78f, 1.05f, 2.0f, tiles, skin, tint);
    }
    }
    const float cx = (p.h.look & 4 ? 1.0f : -1.0f) * (H - .55f), top = kind == 2 ? .60f * D : kind == 0 ? .74f * H : .60f * D;
    if (p.h.look % 5 == 0) {                                            // up the outside of the wall, stepped in halfway
        const float s = 1.0f;                                           // the side away from the drive
        slab(r, r[S::Brick], s * H, s * (H + .52f), 0, .55f * y, -.55f * p.deep - .85f, -.55f * p.deep + .85f, kBrickRed * .9f, Standing & ~Left);
        slab(r, r[S::Brick], s * H, s * (H + .52f), .55f * y, y + top * .85f + .9f, -.55f * p.deep - .42f, -.55f * p.deep + .42f, kBrickRed * .9f,
            Standing);
    } else chimney(r, cx, -.62f * p.deep, y, y + top + .75f, kBrickRed * p.in(.75f, 1.0f), 1);
    if (p.h.look % 10 < 3) dish(b, -cx * .8f, y + .55f, -.7f, p.in(-.6f, .6f));
}

void porchPost(Kit& b, float x, float z, float y0, float y1, int look, const Vec3& col) {
    if (look == 0) b.lathe(b[S::Wood], x, y0, z, { { .15f, 0 }, { .10f, .14f }, { .085f, y1 - y0 - .16f }, { .15f, y1 - y0 } }, col, 6);
    else if (look == 1) {                                               // a tapered box on a brick pier
        slab(b, b[S::Brick], x - .22f, x + .22f, y0, y0 + .95f, z - .22f, z + .22f, kBrickRed, Sides);
        slab(b, b[S::Wood], x - .13f, x + .13f, y0 + .95f, y1, z - .13f, z + .13f, col, Sides);
        slab(b, b[S::Stone], x - .27f, x + .27f, y0 + .95f, y0 + 1.03f, z - .27f, z + .27f, kLime, Standing);
    } else { slab(b, b[S::Wood], x - .06f, x + .06f, y0, y1, z - .06f, z + .06f, col, Sides); for (float s : { -.32f, .32f }) b.pipe(b[S::Wood],
        Vec3(x, y1 - .36f, z), Vec3(x + s, y1 - .03f, z), .03f, col, 4); }
}
// Between two posts: turned or plain, a rail above and below.
void porchRail(const Plot& p, Kit& b, Kit& k, float x0, float x1, float z, const Vec3& col) {
    if (x0 > x1) std::swap(x0, x1);
    if (x1 - x0 < .35f) return;
    for (float y : { kPorch + .13f, kPorch + .84f }) b.box(b[S::Wood], .5f * (x0 + x1), y, z, .5f * (x1 - x0), .035f, .035f, col, Front | Back | Top);
    const int n = (int)((x1 - x0) / .5f);
    for (int i = 0; i < n; ++i) slat(k, k[S::Wood], lerpf(x0, x1, ((float)i + .5f) / (float)n), kPorch + .15f, kPorch + .82f, z, .022f, col);
    const Vec3 c = b.f.at(.5f * (x0 + x1), kPorch + .43f, z), h(.5f * (x1 - x0), .43f, .05f);
    p.out.solid(c, p.h.out.x != 0 ? Vec3(h.z, h.y, h.x) : h, Surface::Wood);
}
void porchFloor(const Plot& p, Kit& b, float x0, float x1, float d, float sx, const Vec3& boards) {
    slab(b, b[S::Wood], x0, x1, kPorch - .10f, kPorch, 0, d, boards, Standing);
    face(b, b[S::SignBoard], x0 + .04f, x1 - .04f, .01f, kPorch - .10f, d - .05f, kWhite * .5f);
    for (float x : { x0, x1 }) b.sheet(b[S::Wood], Vec3(x > .5f * (x0 + x1) ? 1.0f : -1.0f, 0, 0), Vec3(x, .01f, 0), Vec3(x, .01f, d),
        Vec3(x, kPorch - .1f, d), Vec3(x, kPorch - .1f, 0), kWhite * .5f);
    slab(b, b[S::Wood], sx - .85f, sx + .85f, 0, .5f * kPorch, d, d + .34f, boards * .95f);
    auto solid = [&](float a, float c, float top, float z0, float z1) {
        const Vec3 h(.5f * (c - a), .5f * top, .5f * (z1 - z0));
        p.out.solid(b.f.at(.5f * (a + c), .5f * top, .5f * (z0 + z1)), p.h.out.x != 0 ? Vec3(h.z, h.y, h.x) : h, Surface::Wood);
    };
    solid(x0, x1, kPorch, 0, d);
    solid(sx - .85f, sx + .85f, .5f * kPorch, d, d + .34f);
}
void porchLid(Kit& r, float x0, float x1, float d, const Vec3& tiles) {
    const Vec3 trim = kWhite * .92f;
    r.sheet(r[S::Metal], Vec3(0, 1, .2f), Vec3(x0, kLean, .02f), Vec3(x1, kLean, .02f), Vec3(x1, kEave, d), Vec3(x0, kEave, d), tiles * 1.08f);
    face(r, r[S::Wood], x0, x1, kEave - .22f, kEave, d, trim);
    r.sheet(r[S::Wood], Vec3(0, -1, 0), Vec3(x0, kEave - .2f, .02f), Vec3(x1, kEave - .2f, .02f), Vec3(x1, kEave - .2f, d), Vec3(x0, kEave - .2f, d),
        trim * .8f);
    for (float x : { x0, x1 }) {
        const float s = x > .5f * (x0 + x1) ? 1.0f : -1.0f;
        r.sheet(r[S::Wood], Vec3(s, 0, 0), Vec3(x, kEave - .22f, .02f), Vec3(x, kEave - .22f, d), Vec3(x, kEave, d), Vec3(x, kEave, .02f), trim);
        r.tri(r[S::Wood], Vec3(s, 0, 0), Vec3(x, kEave, .02f), Vec3(x, kEave, d), Vec3(x, kLean, .02f), trim * .9f);
    }
}

namespace {
// What stands on the porch.
void porchLife(const Plot& p, Kit& k, float x0, float x1, float d) {
    Kit q = k.in(0, kPorch, 0);
    const float x = .5f * (x0 + x1);
    if (x1 - x0 < 1.6f) return;
    switch (p.h.look % 5) {
    case 0:                                                             // a swing seat on chains
        for (float s : { -.62f, .62f }) k.pipe(k[S::Ironwork], Vec3(x + s, kPorch + .45f, .95f), Vec3(x + s, kEave - .2f, .95f), .009f, kIron, 3);
        slab(k, k[S::SignBoard], x - .68f, x + .68f, kPorch + .42f, kPorch + .47f, .72f, 1.18f, kWhite, Whole);
        slab(k, k[S::SignBoard], x - .68f, x + .68f, kPorch + .52f, kPorch + .98f, .66f, .71f, kWhite, Whole);
        break;
    case 1: gardenChair(q, x + .5f, .75f, -.2f, kCloth[0] * 1.3f); break;
    // a pumpkin that nobody carved
    case 2: lawnChair(q, x, .8f, .1f, kCloth[p.h.look % 8]); k.ball(k[S::Plaster], x + .75f, kPorch + .16f, .6f, .26f, .19f, .24f, kBloom[5], 3, 7);
    break;
    case 3: { Kit c = q.in(x, 0, .5f, HALF_PI); nystreet::bicycle(c, kBloom[p.h.look % 7]); break; }
    default: for (float s : { -.55f, .55f }) { k.lathe(k[S::Plaster], x + s, kPorch, d - .5f, { { .13f, 0 }, { .20f, .30f }, { 0, .27f } },
        Vec3(.42f, .20f, .12f), 7); bush(k, x + s, kPorch + .22f, d - .5f, .27f, kLeafy); }
    }
}
// A square bay on brackets, or one that stands on the ground, over a column of panes.
void bayBox(const Plot& p, Kit& r, Kit& k, float x, const Vec3& tiles) {
    const nyhouse::Bays& w = p.pane[0];
    const float hw = std::min(1.25f, w.w + .42f), d = .62f, y0 = p.h.look & 16 ? .28f : 0, y1 = w.y(0) + w.h + .30f;
    slab(r, r[p.wall], x - hw, x + hw, y0, y1, 0, d, p.h.tint * 1.04f, Whole & ~Back);
    r.sheet(r[S::Metal], Vec3(0, 1, .6f), Vec3(x - hw - .1f, y1 + .36f, .02f), Vec3(x + hw + .1f, y1 + .36f, .02f), Vec3(x + hw + .1f, y1, d + .12f),
        Vec3(x - hw - .1f, y1, d + .12f), tiles);
    face(r, r[S::SignBoard], x - hw - .1f, x + hw + .1f, y1 - .12f, y1, d + .12f, kWhite * .9f);
    const float hh = .46f * (y1 - .95f), cy = .75f + hh;
    for (int i = -1; i <= 1; ++i) sash(k, x + (float)i * hw * .64f, cy, d + .02f, hw * .24f, hh, kWhite * .95f, 1);
    if (y0 > 0) for (float s : { -.7f, .7f }) k.box(k[S::SignBoard], x + s * hw, .14f, .25f, .06f, .14f, .22f, kWhite * .8f, kOnWall);
}
} // namespace

void frontYard(const Plot& p, float pathX, float pathZ) {
    Kit b = p.body(), k = p.fine();
    const House& h = p.h;
    const float line = p.front - .14f, x0 = -p.half, x1 = p.half + .72f;
    uint32_t& g = p.rng;
    b.flat(b[S::Grass], x0 + .04f, .04f, pathX - .60f, line, .034f, kTurf * p.in(.85f, 1.1f));
    b.flat(b[S::Grass], pathX + .60f, .04f, x1, line, .034f, kTurf * p.in(.85f, 1.1f));
    b.flat(b[S::Stone], pathX - .56f, pathZ, pathX + .56f, p.front, .036f, kFlag);
    for (float z = pathZ + .75f; z < p.front - .2f; z += 1.1f) k.flat(k[S::Stone], pathX - .56f, z - .015f, pathX + .56f, z + .015f, .046f,
        kFlag * .6f);
    // Along the pavement: nothing at all, a hedge, pickets, a low wall.
    const int kind = h.look / 13 % 6;
    if (kind < 5) {
        const Fence f = kind < 2 ? Fence::Hedge : kind == 2 ? Fence::Pickets : kind == 3 ? Fence::Wall : Fence::Links;
        const Vec3 brick = lerp(h.tint, kBrickRed, .6f);
        fence(b, k, x0 + .10f, pathX - .62f, line, f, brick);
        fence(b, k, pathX + .62f, x1 - .04f, line, f, brick);
        p.fenceSolid(x0, line, pathX - .62f, line, .85f, f == Fence::Hedge ? .2f : .07f);
        p.fenceSolid(pathX + .62f, line, x1, line, .85f, f == Fence::Hedge ? .2f : .07f);
    }
    if (kind % 2 && p.nth + 1 < p.count) sideFence(b, x1, .3f, line - .3f, kind == 1 ? 3 : 2, kPine, .75f);
    // Against the wall, what was planted the year they moved in.
    for (int i = 0; i < 3; ++i) {
        const float x = lerpf(x0 + .6f, x1 - .9f, ((float)i + p.in(.2f, .8f)) / 3);
        if (std::fabs(x - pathX) > 1.5f && pathZ < 2.0f) bush(k, x, 0, p.in(.8f, 1.0f), p.in(.35f, .62f), kHedge * p.in(.8f, 1.15f));
        else if (std::fabs(x - pathX) > 1.2f) bush(k, x, 0, pathZ + p.in(-.1f, .25f), p.in(.28f, .42f), kHedge * p.in(.8f, 1.15f));
    }
    const float a = pathX > .3f * p.half ? x0 + 1.2f : pathX + 1.2f, c = pathX > .3f * p.half ? pathX - 1.2f : x1 - .8f, m = .5f * (a + c),
        z = line - 1.15f;
    switch (h.look / 17 % 11) {
    case 0: for (int i = 0; i < 3; ++i) flamingo(k, lerpf(a, c, ((float)i + p.f01()) / 3), z + p.in(-.5f, .5f), p.in(-2, 2)); break;
    case 1: for (int i = 0; i < 3; ++i) gnome(k, lerpf(a, c, ((float)i + p.f01()) / 3), z + p.in(-.5f, .5f), kBloom[i]); break;
    case 2: {                                                           // a sprinkler left on, the grass dark round it
        k.lathe(k[S::Grass], m, .036f, z, { { 1.25f, 0 }, { 0, .002f } }, Vec3(.40f, .55f, .30f), 10);
        k.box(k[S::GoldLeaf], m, .08f, z, .16f, .03f, .05f, kGilt);
        for (int i = 0; i < 5; ++i) { const float s = -.9f + .45f * (float)i; Vec3 q(m, .10f, z); for (int j = 1; j < 4;
            ++j) { const float t = (float)j / 3; const Vec3 n(m + s * t, .10f + 1.9f * t * (1.05f - t), z + .25f * t);
            k.sheet(k[S::Plaster], Vec3(0, .3f, 1), q - kUp * .008f, n - kUp * .008f, n + kUp * .008f, q + kUp * .008f, kVinyl, true); q = n; } }
        k.pipe(k[S::Plaster], Vec3(m, .06f, z), Vec3(m * .6f, .06f, .4f), .016f, kLeafy * .5f, 3);
        break;
    }
    case 3:                                                             // a flag pole in a ring of whitewashed stones
        k.pipe(b[S::Metal], Vec3(m, 0, z), Vec3(m, 6.2f, z), .035f, kVinyl, 5);
        b.ball(b[S::GoldLeaf], m, 6.25f, z, .07f, .07f, .07f, kGilt, 2, 5);
        for (int i = 0; i < 3; ++i) b.sheet(b[S::Plaster], Vec3(0, 0, 1), Vec3(m + .04f, 6.05f - .3f * (float)i, z),
            Vec3(m + 1.35f, 5.92f - .3f * (float)i, z + .12f), Vec3(m + 1.35f, 5.62f - .3f * (float)i, z + .12f),
            Vec3(m + .04f, 5.75f - .3f * (float)i, z), i == 1 ? kVinyl : kCloth[h.look % 8] * 1.3f, true);
        for (int i = 0; i < 7; ++i) k.ball(k[S::Stone], m + .55f * std::sin(.9f * (float)i), .06f, z + .55f * std::cos(.9f * (float)i), .11f, .08f,
            .11f, kWhite, 2, 4);
        break;
    case 4: saint(k, m, z - .2f); flowers(k, m - .8f, m + .8f, z + .3f, z + .8f, 4, g); break;
    case 5: bed(k, m - 1.0f, m + 1.0f, z - .5f, z + .5f, kEarth, kLime * .75f); for (int i = 0; i < 3; ++i) rose(k, m - .6f + .6f * (float)i,
        z + p.in(-.2f, .2f), p.in(.7f, 1.05f), kBloom[(h.look + i / 2) % 7], g); break;
    case 6: { Kit q = k.in(m, .05f, z, p.in(-2, 2)); nystreet::bicycle(q, kBloom[p.n(7)]); k.ball(k[S::Plaster], m + 1.0f, .12f, z + .4f, .12f, .12f,
        .12f, kBloom[5], 3, 6); break; }
    case 7:                                                             // for sale, and has been
        for (float s : { 0.0f, .75f }) slab(k, k[S::SignBoard], m + s - .035f, m + s + .035f, 0, s > 0 ? 1.05f : 1.45f, z - .035f, z + .035f, kWhite,
            Sides);
        slab(k, k[S::SignBoard], m, m + .78f, 1.32f, 1.38f, z - .03f, z + .03f, kWhite, Whole);
        slab(k, k[S::Plaster], m + .10f, m + .72f, .72f, 1.22f, z - .02f, z + .02f, kCloth[2], Whole);
        k.text(k[S::Enamel], "FOR SALE", Vec3(m + .41f, 1.05f, z + .026f), Vec3(-1, 0, 0), kUp, .10f, kWhite);
        k.text(k[S::GoldLeaf], "DUNMORE", Vec3(m + .41f, .85f, z + .026f), Vec3(-1, 0, 0), kUp, .075f, kGilt);
        break;
    case 8: flowers(k, a, c, z - .5f, z + .6f, 7, g); break;
    default: bush(k, m, 0, z, .55f, kHedge);
    }
    if (h.look % 5 < 2) {
        const float tx = pathX > 0 ? x0 + 1.3f : x1 - 1.4f;
        p.out.trees.push_back({ b.f.at(tx, 0, 3.1f), p.in(6.0f, 9.5f), p.in(1.9f, 2.8f), p.n(1000) });
        p.out.solid(b.f.at(tx, 1.5f, 3.1f), Vec3(.17f, 1.5f, .17f), Surface::Wood);
        k.lathe(k[S::Soil], tx, .036f, 3.1f, { { .75f, 0 }, { .7f, .05f }, { 0, .07f } }, kEarth, 8);
    }
    if (h.look % 3 == 0) letterBox(k, -p.half + .22f, line - .45f, h.look & 1 ? kIron : kVinyl);
}

void driveway(const Plot& p, bool van) {
    Kit b = p.body(), k = p.fine();
    const House& h = p.h;
    const float x0 = -p.half - 2.92f, x1 = -p.half - .06f, x = .5f * (x0 + x1), door = -10.4f;
    const Vec3 col = h.look % 9 == 0 ? Vec3(.16f, .16f, .165f) : kDrive * p.in(.85f, 1.05f);
    b.flat(b[S::Stone], x0, door, x1, p.front + 4.4f, .030f, col);        // over the pavement too, down to a dropped kerb
    for (float z = p.front - .3f; z > door + 1; z -= 3.4f) k.flat(k[S::Stone], x0, z - .018f, x1, z + .018f, .040f, col * .6f);
    k.flat(k[S::Stone], x - .5f, 1.0f, x + .35f, 2.1f, .042f, col * .45f);   // where the old one dripped
    Kit g = p.kit(p.L.body, door - 2.7f).in(0, 0, 0);
    garage(g, x0 + .02f, x1 + .04f, door - 5.5f, door, p.wall == S::Brick ? h.tint : lerp(h.tint, kVinyl, .4f),
        h.look % 2 ? kVinyl : kCloth[h.look % 8] * 1.2f, h.look / 3);
    const Vec3 c = b.f.at(x, 1.25f, door - 2.75f), half(1.47f, 1.25f, 2.75f);
    p.out.solid(c, h.out.x != 0 ? Vec3(half.z, half.y, half.x) : half);
    if (h.look % 7 == 1) hoop(b, x, door + .05f, 2.95f, false);
    // The way round the other side is shut with a gate.
    slab(b, b[S::SignBoard], p.half, p.half + .76f, .06f, 1.75f, door + .02f, door + .08f, kWhite * .85f, Front | Back | Top);
    p.fenceSolid(p.half, door + .05f, p.half + .80f, door + .05f, 1.8f);
    if (van) {                                                          // he lives here, and so does the cone on his roof
        Kit q = p.cars().in(x, 0, 2.3f);
        Mesh &m = q[S::Plaster], &t = q[S::Metal];
        slab(q, m, -.95f, .95f, .38f, 2.35f, -2.5f, 1.25f, Vec3(.68f, .66f, .62f), Whole);
        slab(q, m, -.92f, .92f, .38f, 1.15f, 1.25f, 2.45f, Vec3(.68f, .66f, .62f), Whole & ~Back);
        q.sheet(t, Vec3(0, .5f, 1), Vec3(-.86f, 1.15f, 2.3f), Vec3(.86f, 1.15f, 2.3f), Vec3(.80f, 2.15f, 1.45f), Vec3(-.80f, 2.15f, 1.45f), kPane);
        q.sheet(m, Vec3(0, 1, .2f), Vec3(-.80f, 2.15f, 1.45f), Vec3(.80f, 2.15f, 1.45f), Vec3(.9f, 2.35f, 1.25f), Vec3(-.9f, 2.35f, 1.25f),
            Vec3(.68f, .66f, .62f));
        for (float s : { -1.0f, 1.0f }) {
            q.sheet(m, Vec3(s, 0, 0), Vec3(s * .92f, 1.15f, 1.25f), Vec3(s * .92f, 1.15f, 2.4f), Vec3(s * .82f, 2.15f, 1.45f),
                Vec3(s * .88f, 2.3f, 1.25f), Vec3(.66f, .64f, .60f));
            q.sheet(m, Vec3(s, 0, 0), Vec3(s * .96f, .62f, -2.5f), Vec3(s * .96f, .62f, 1.25f), Vec3(s * .96f, 1.0f, 1.25f),
                Vec3(s * .96f, 1.0f, -2.5f), kPink);
            q.sheet(t, Vec3(s, 0, 0), Vec3(s * .96f, 1.15f, -1.5f), Vec3(s * .96f, 1.15f, .3f), Vec3(s * .96f, 1.95f, .3f),
                Vec3(s * .96f, 1.95f, -1.5f), kPane);
            q.text(m, "UNCLE COLD", Vec3(s * .965f, .81f, -.6f), Vec3(0, 0, s), kUp, .24f, kWhite);
            for (float z : { -1.6f, 1.6f }) { q.disc(m, Vec3(s * .97f, .36f, z), Vec3(s, 0, 0), .36f, ink::black, 9);
                q.disc(t, Vec3(s * .98f, .36f, z), Vec3(s, 0, 0), .2f, ink::steel, 7); }
        }
        q.text(m, "ICE CREAM", Vec3(0, 2.0f, -2.51f), Vec3(1, 0, 0), kUp, .22f, kPink);
        q.lathe(m, 0, 2.35f, .4f, { { .05f, 0 }, { .26f, .55f }, { .30f, .57f } }, Vec3(.56f, .36f, .16f), 9);
        for (int i = 0; i < 3; ++i) q.ball(m, 0, 3.02f + .22f * (float)i, .4f, .32f - .08f * (float)i, .17f, .32f - .08f * (float)i, kWhite, 3, 8);
        q.solid(0, 1.2f, 0, .95f, 1.2f, 2.5f);
    } else if (h.look % 20 < 3) {
        Kit q = p.cars().in(x + p.in(-.12f, .12f), 0, p.in(1.7f, 2.4f), h.look % 3 ? 0 : PI);
        const nystreet::Car kind = h.look % 7 == 0 ? nystreet::Car::Pickup : h.look % 7 == 1 ? nystreet::Car::Van : h.look % 2 ? nystreet::Car::Estate : nystreet::Car::Saloon;
        nystreet::car(q, kind, nystreet::carPaint(p.rng));
        nystreet::carSolid(q, kind);
    } else if (h.look % 20 < 11) {                                      // away: a ball, a scooter, chalk on the concrete
        k.ball(k[S::Plaster], x + .6f, .12f, 1.2f, .12f, .12f, .12f, kBloom[5], 3, 6);
        for (int i = 0; i < 5; ++i) { const float z = 1.6f + .5f * (float)i; for (float s : { -.25f, .25f }) k.flat(k[S::Plaster], x + s - .02f, z,
            x + s + .02f, z + .5f, .044f, kBloom[3]); k.flat(k[S::Plaster], x - .25f, z, x + .25f, z + .035f, .047f, kBloom[3]); }
    }
}

void backGarden(const Plot& p) {
    Kit k = p.yard();
    const House& h = p.h;
    uint32_t& g = p.rng;
    const float H = p.half, end = p.room, x0 = -H - .74f, x1 = H + 2.95f;   // the garage stands at x > H, down to z of about 5
    // Its own side of the line, and the back fence where the two gardens meet.
    const int kind = h.look % 4;
    const bool shown = p.real || p.nth == 0 || p.nth + 1 == p.count || h.look % 3 == 0;       // the rest have only their fences and trees to show
    sideFence(k, x0, .3f, end, kind == 3 || kind == 1 ? 0 : kind, kPine * p.in(.7f, 1.2f), kind == 1 ? 1.25f : 1.75f);
    if (h.out.z < 0 || h.out.x != 0) slab(k, k[S::Softwood], x0, x1, .05f, 1.7f, end - .03f, end + .03f, kPine * p.in(.75f, 1.15f), Front | Back | Top);
    // A deck or a patio at the kitchen door.
    const nyhouse::Bays& w = p.pane[1];
    const float dx = w.x(w.cols / 2);
    if (!p.real && shown) {
        slab(k, k[S::Moulded], dx - .72f, dx + .72f, 0, 2.62f, 0, .24f, kWhite * .85f, kFace3 | Top);
        face(k, k[S::Wood], dx - .45f, dx + .45f, .36f, 2.42f, .255f, kDoors[(h.look / 11) % 9]);
    }
    const bool deck = h.look & 32;
    if (deck) slab(k, k[S::Planks], dx - 2.0f, dx + 2.0f, .10f, .34f, p.real ? 0 : .24f, 3.3f, kPlank * p.in(.8f, 1.1f));
    else k.flat(k[S::Stone], dx - 2.0f, .02f, dx + 2.0f, 3.2f, .036f, kFlag * p.in(.8f, 1.1f));
    if (p.real || h.look % 4 == 0) { Kit q = k.in(0, deck ? .34f : 0, 0); barbecue(q, dx - 1.5f, 1.3f, h.look / 3);
        table(q, dx + .9f, 2.1f, .7f, .45f, .74f, kVinyl); gardenChair(q, dx + .9f, 1.3f, 0, kVinyl); }
    const float a = x0 + 2.4f, c = x1 - 2.6f, z = 4.8f + .5f * (end - 4.8f);
    // one thing on the lawn, two where there are children
    for (int part = 0; part < (p.real || h.look % 4 == 0 ? 2 : shown ? 1 : 0); ++part) {
        const float x = (part + h.look) & 1 ? c : a;
        switch ((h.look / 29 + part * (1 + h.look % 7)) % 9) {
        case 0: swing(k, x, z + 1.0f); break;
        case 1: trampoline(k, x, z + .8f, 1.75f); break;
        case 2: if (end > 14) treeHouse(k, x, end - 3.6f, 2.5f, kCloth[h.look % 8] * 1.2f); break;
        case 3: dogHouse(k, x, z, p.in(2, 4), kCloth[1] * 1.2f); k.flat(k[S::Plaster], x - .9f, z - 2.0f, x + .7f, z - .6f, .036f, kEarth * 1.5f);
        break;
        case 4: pool(k, x, z + 1.0f, 2.0f); break;
        case 5: shed(k, x, end - 1.5f, 1.4f, 1.1f, lerp(h.tint, kVinyl, .4f)); break;
        case 6: {                                                       // washing on a tree of its own
            k.pipe(k[S::ZincSheet], Vec3(x, 0, z), Vec3(x, 2.1f, z), .03f, kZinc, 4);
            for (int i = 0; i < 4; ++i) { const float t = HALF_PI * (float)i + .4f; k.pipe(k[S::Metal], Vec3(x, 1.5f, z),
                Vec3(x + 1.35f * std::sin(t), 2.05f, z + 1.35f * std::cos(t)), .013f, kZinc, 3); }
            for (int i = 0; i < 2; ++i) { const float t = HALF_PI * (float)i + .4f;
                washing(k, Vec3(x + 1.3f * std::sin(t), 2.03f, z + 1.3f * std::cos(t)), Vec3(x + 1.3f * std::sin(t + HALF_PI), 2.03f,
                z + 1.3f * std::cos(t + HALF_PI)), g); }
            break;
        }
        case 7: canes(k, x - 1.5f, x + 1.5f, end - 3.2f, end - .8f, 2, g); break;
        default: slide(k, x - .6f, z - .4f); k.lathe(k[S::Wood], x + 1.0f, 0, z + .8f, { { .85f, 0 }, { .85f, .22f }, { .75f, .22f }, { .75f, .12f },
            { 0, .12f } }, Vec3(.56f, .47f, .32f), 8); break;
        }
    }
    if (h.look % 3 != 0) p.out.trees.push_back({ k.f.at(p.in(x0 + 2, x1 - 2), 0, end - p.in(1.6f, 3.0f)), p.in(7.0f, 12.0f), p.in(2.2f, 3.4f),
        p.n(1000) });
}

void detached(const Plot& p) {
    Kit r = p.roof(), b = p.body(), k = p.fine();
    const House& h = p.h;
    const nyhouse::Bays& w = p.pane[0];
    const Vec3 tiles = kShingle[h.look / 5 % 6], trim = kWhite * p.in(.85f, 1.0f);
    const bool low = h.high < 4.5f;
    roofOver(p, r, b, tiles, h.look / 3 % 5);

    const Entry entry = (Entry)(h.look / 7 % Entries);
    // Over one of the panes in the middle of the wall.
    const int col = std::min(w.cols - 1, w.cols / 2 - (w.cols % 2 == 0 && (h.look & 1) ? 1 : 0));
    const float dx = w.x(col), H = p.half;
    const Vec3 leaf = kDoors[h.look / 11 % 9], boards = kPlank * p.in(.8f, 1.15f);
    const int posts = h.look / 23 % 3, other = col > 0 && dx > 0 ? 0 : w.cols - 1;
    float pathZ = 2.4f, covered0 = dx - 1.0f, covered1 = dx + 1.0f;        // panes between these are behind something
    switch (entry) {
    case Veranda: {
        const float D = 2.0f;
        porchFloor(p, b, -H, H, D, dx, boards);
        porchLid(r, -H - .15f, H + .15f, D + .22f, tiles);
        for (float x : { -H + .14f, dx - 1.0f, dx + 1.0f, H - .14f }) porchPost(b, x, D - .12f, kPorch, kEave - .2f, posts, trim);
        porchRail(p, b, k, -H + .2f, dx - 1.0f, D - .12f, trim);
        porchRail(p, b, k, dx + 1.0f, H - .2f, D - .12f, trim);
        doorway(b, k, dx, kPorch, 0, .24f, leaf, trim, h.look / 7);
        if (dx > 0) porchLife(p, k, -H + .4f, dx - 1.0f, D); else porchLife(p, k, dx + 1.0f, H - .4f, D);
        covered0 = -H; covered1 = H;
        break;
    }
    case HalfPorch: {
        const float D = 1.9f, s = dx > 0 || w.cols % 2 ? 1.0f : -1.0f, a = s > 0 ? dx - .95f : -H, c = s > 0 ? H : dx + .95f;
        porchFloor(p, b, a, c, D, dx, boards);
        porchLid(r, a - .12f, c + .12f, D + .2f, tiles);
        for (float x : { a + .12f, c - .12f }) porchPost(b, x, D - .12f, kPorch, kEave - .2f, posts, trim);
        if (s > 0) porchRail(p, b, k, dx + .95f, H - .2f, D - .12f, trim); else porchRail(p, b, k, -H + .2f, dx - .95f, D - .12f, trim);
        doorway(b, k, dx, kPorch, 0, .24f, leaf, trim, h.look / 7);
        if (s > 0) porchLife(p, k, dx + 1.0f, H - .3f, D); else porchLife(p, k, -H + .3f, dx - 1.0f, D);
        bayBox(p, r, k, w.x(s > 0 ? 0 : w.cols - 1), tiles);
        covered0 = a; covered1 = c;
        break;
    }
    case Portico: {
        const float D = 1.35f;
        porchFloor(p, b, dx - 1.15f, dx + 1.15f, D, dx, kGranite);
        folded(r, false, dx, 2.88f, .5f * D + .05f, .5f * D + .03f, { { -1.2f, 0 }, { 0, .62f }, { 1.2f, 0 } }, .14f, tiles, S::Wood, trim, trim);
        r.sheet(r[S::Wood], Vec3(0, -1, 0), Vec3(dx - 1.2f, 2.87f, 0), Vec3(dx + 1.2f, 2.87f, 0), Vec3(dx + 1.2f, 2.87f, D + .08f),
            Vec3(dx - 1.2f, 2.87f, D + .08f), trim * .8f);
        for (float s : { -1.0f, 1.0f }) porchPost(b, dx + s, D - .14f, kPorch, 2.88f, posts == 1 ? 0 : posts, trim);
        doorway(b, k, dx, kPorch, 0, .24f, leaf, trim, h.look / 7);
        if (w.cols > 2) bayBox(p, r, k, w.x(other), tiles);
        pathZ = D + .4f;
        break;
    }
    case Glazed: {                                                       // the porch the winters shut in
        const float D = 1.9f;
        slab(r, r[p.wall], -H + .02f, H - .02f, 0, kEave - .2f, 0, D, h.tint * 1.03f, kFace3);
        porchLid(r, -H - .12f, H + .12f, D + .18f, tiles);
        p.out.solid(b.f.at(0, 1.3f, .5f * D), h.out.x != 0 ? Vec3(.5f * D, 1.3f, H) : Vec3(H, 1.3f, .5f * D));
        for (float s : { -1.0f, 1.0f }) {
            const float a = s * (H - .3f), c = dx + s * 1.0f;
            if ((a - c) * s < .8f) continue;
            face(r, r[S::Metal], std::min(a, c), std::max(a, c), .95f, 2.32f, D + .02f, kPane);
            const int n = std::max(2, (int)std::lround(std::fabs(a - c) / .75f));
            for (int i = 0; i <= n; ++i) { const float q = lerpf(a, c, (float)i / (float)n); face(k, k[S::Wood], q - .045f, q + .045f, .95f, 2.32f,
                D + .045f, trim); };
            for (float y : { .95f, 1.75f, 2.32f }) face(k, k[S::Wood], std::min(a, c) - .04f, std::max(a, c) + .04f, y - .035f, y + .035f, D + .055f,
                trim);
        }
        doorway(b, k, dx, .18f, D, .06f, leaf, trim, h.look / 7, 2.02f, .30f);
        slab(b, b[S::Granite], dx - .8f, dx + .8f, 0, .18f, D, D + .55f, kGranite);
        p.out.solid(b.f.at(dx, .09f, D + .3f), h.out.x != 0 ? Vec3(.3f, .09f, .8f) : Vec3(.8f, .09f, .3f));
        covered0 = -H; covered1 = H;
        pathZ = D + .5f;
        break;
    }
    // a steep brick gable stood in front, one slope of it running nearly to the lawn
    default: {
        const float D = .95f, a = 1.25f, top = low ? 3.2f : 4.3f;
        slab(r, r[S::Brick], dx - a, dx + a, 0, top, 0, D, kBrickRed * .95f, kFace3);
        folded(r, false, dx, top, .5f * D + .02f, .5f * D, { { -a, 0 }, { 0, 1.75f }, { a + .75f, -1.3f } }, .10f, tiles, S::Brick, kBrickRed * .95f,
            trim);
        p.out.solid(b.f.at(dx, 1.5f, .5f * D), h.out.x != 0 ? Vec3(.5f * D, 1.5f, a) : Vec3(a, 1.5f, .5f * D));
        doorway(b, k, dx, .18f, D, .12f, leaf, kLime * .9f, 1 + 2 * (h.look % 4), 1.98f);
        if (!low) sash(k, dx, 3.62f, D + .02f, .24f, .42f, trim, 1);
        slab(b, b[S::Stone], dx - .8f, dx + .8f, 0, .18f, D, D + .7f, kFlag);
        p.out.solid(b.f.at(dx, .09f, D + .35f), h.out.x != 0 ? Vec3(.35f, .09f, .8f) : Vec3(.8f, .09f, .35f));
        for (int i = 0; i < 6; ++i) slab(k, k[S::Stone], dx + (i & 1 ? .78f : -1.05f), dx + (i & 1 ? 1.05f : -.78f), .3f + .42f * (float)(i / 2),
            .62f + .42f * (float)(i / 2), D, D + .10f, kLime * .85f, kOnWall);
        if (w.cols > 2) bayBox(p, r, k, w.x(other), tiles);
        covered0 = dx - 1.5f; covered1 = dx + 2.2f;
        pathZ = D + .65f;
    }
    }
    // Shutters on whatever is left bare, or awnings of striped aluminium.
    const bool shade = h.look % 9 < 3;
    const Vec3 shut = kDoors[h.look / 4 % 9], stripe = kCloth[h.look / 19 % 8];
    for (int row = 0; row < w.floors; ++row)
        for (int i = 0; i < w.cols; ++i) {
            const float x = w.x(i), y = w.y(row);
            if (row == 0 && ((x > covered0 && x < covered1) || (i == other && (entry == HalfPorch || entry == Portico || entry == Tower)))) continue;
            if (row == 1 && entry == Tower && std::fabs(x - dx) < 2.3f) continue;
            if (shade) awning(b, x - w.w - .15f, x + w.w + .15f, y + w.h + .12f, .15f, .72f, .55f, stripe, kVinyl, 5);
            else for (float s : { -1.0f, 1.0f }) slab(b, b[S::Wood], x + s * (w.w + .26f) - .15f, x + s * (w.w + .26f) + .15f, y - w.h, y + w.h, 0,
                .055f, shut, h.high < 4.5f ? kFace3 : (int)Front | (s < 0 ? Right : Left));
        }
    // Boards at the corners, a downpipe, the number, the meter box by the drive.
    if (nyBase(p.wall) == S::Wood) for (float s : { -1.0f, 1.0f }) b.pipe(b[S::Metal], Vec3(s * (H + .06f), .1f, .06f), Vec3(s * (H + .06f), h.high - .15f,
        .06f), .045f, trim, 4);
    // The number: on the board under the porch's roof, or over the door.
    const float nz = entry == Veranda ? 2.23f : entry == HalfPorch ? 2.11f : entry == Glazed ? 2.09f : entry == Portico ? 1.40f : .97f;
    number(k, dx, entry == Portico ? 2.98f : entry == Tower ? 2.90f : kEave - .11f, nz, .14f, 100 + (int)(h.at.x0 - 2400) / 85, 1 + 2 * (p.nth % 49),
        kIron);
    slab(k, k[S::ZincSheet], -H - .16f, -H, .9f, 1.35f, -1.6f, -1.3f, kZinc * .8f, Whole & ~Right);
    frontYard(p, dx, pathZ);
    driveway(p, h.look % 131 == 5);
    backGarden(p);
}
}}} // namespace pm::queenspart::qhomes
