// QueensHomesTerrace.cpp - eight hundred brick houses six metres wide. A builder put
// up eight at a time to one drawing; then eighty years of owners each did what they
// liked with the porch, the awning and the three metres of ground before it.
#include "QueensHomesKit.h"

namespace pm { namespace queenspart { namespace qhomes {
namespace {
constexpr float kFloor = .36f;                            // two steps up
enum Style { Sunporch, BayFront, Hood, Vestibule, Tudor, Styles };

// A canted bay over one column of panes, from the ground to `top`.
void bay(const Plot& p, Kit& r, Kit& k, float x, float top, const Vec3& tiles) {
    const float hw = 1.06f, hf = .62f, d = .72f;
    const Vec3 a(x - hw, 0, 0), b(x - hf, 0, d), c(x + hf, 0, d), e(x + hw, 0, 0);
    const Vec3 at[4] = { a, b, c, e }, trim = kWhite * .92f;
    const nyhouse::Bays& w = p.pane[0];
    for (int i = 0; i < 3; ++i) {
        const Vec3 u = at[i], v = at[i + 1], n = i == 0 ? Vec3(-d, 0, hw - hf) : i == 1 ? Vec3(0, 0, 1) : Vec3(d, 0, hw - hf);
        r.sheet(r[S::Brick], n, u, v, v + kUp * top, u + kUp * top, p.h.tint * (i == 1 ? 1.04f : .97f));
        const Vec3 o = normalize(n), in = (v - u) * (i == 1 ? .10f : .16f);
        for (int f = 0; f < w.floors && w.y(f) + w.h < top; ++f) {
            const Vec3 y0 = kUp * (w.y(f) - .88f * w.h), y1 = kUp * (w.y(f) + .95f * w.h);
            r.sheet(r[S::Metal], n, u + in + o * .02f + y0, v - in + o * .02f + y0, v - in + o * .02f + y1, u + in + o * .02f + y1, kPane);
            const Vec3 ym = kUp * w.y(f), s = kUp * .035f;
            k.sheet(k[S::Wood], n, u + in + o * .035f + ym - s, v - in + o * .035f + ym - s, v - in + o * .035f + ym + s,
                u + in + o * .035f + ym + s, trim);
            for (const Vec3& q : { u + in, v - in }) { const Vec3 g = normalize(v - u) * .05f; k.sheet(k[S::Wood], n, q - g + o * .035f + y0,
                q + g + o * .035f + y0, q + g + o * .035f + y1, q - g + o * .035f + y1, trim); }
            k.sheet(k[S::Stone], n + kUp * .3f, u + o * .03f + y0 - kUp * .16f, v + o * .03f + y0 - kUp * .16f, v + o * .03f + y0, u + o * .03f + y0,
                kLime * .9f);
        }
    }
    const Vec3 peak(x, top + .15f, 0);                    // its own little hipped roof, or a parapet cap when it goes all the way up
    for (int i = 0; i < 3; ++i) {
        const Vec3 m = Vec3(x, 0, 0), u = m + (at[i] - m) * 1.10f + kUp * top, v = m + (at[i + 1] - m) * 1.10f + kUp * top;
        const Vec3 n = i == 0 ? Vec3(-1, 1.2f, .5f) : i == 1 ? Vec3(0, 1.2f, 1) : Vec3(1, 1.2f, .5f);
        r.tri(r[S::Metal], n, u, v, peak, tiles);
        r.sheet(r[S::Wood], Vec3(n.x, 0, n.z), u - kUp * .14f, v - kUp * .14f, v, u, trim);
    }
}

// Two steps to a landing before a door, and something to hold on to.
void stoop(const Plot& p, Kit& b, Kit& k, float x, float z, int look) {
    const float w = .82f, land = .95f;
    const S skin = look % 3 ? S::Stone : S::Brick;
    const Vec3 col = look % 3 ? kGranite * 1.05f : p.h.tint;
    slab(b, b[skin], x - w, x + w, 0, kFloor, z, z + land, col, kFace3 | Top);
    slab(b, b[skin], x - w, x + w, 0, .5f * kFloor, z + land, z + land + .32f, col * 1.06f, kFace3 | Top);
    p.out.solid(b.f.at(x, .5f * kFloor, z + .5f * land), Vec3(p.h.out.x != 0 ? .5f * land : w, .5f * kFloor, p.h.out.x != 0 ? w : .5f * land));
    Mesh& m = k[S::Metal];
    for (float s : { -1.0f, 1.0f }) {
        const float e = x + s * (w - .06f);
        if (look % 6 == 0) {                                            // cheeks of brick with a pot on each
            slab(b, b[S::Brick], e - .11f, e + .11f, 0, .82f, z + .10f, z + land + .30f, p.h.tint, kFace3);
            slab(k, k[S::Stone], e - .15f, e + .15f, .82f, .89f, z + .06f, z + land + .34f, kLime, kFace3 | Top);
            k.lathe(k[S::Plaster], e, .89f, z + land + .12f, { { .08f, 0 }, { .13f, .17f } }, Vec3(.42f, .20f, .12f), 5);
            k.ball(k[S::Plaster], e, 1.14f, z + land + .12f, .15f, .10f, .15f, kBloom[(look / 4) % 7], 2, 5);
            continue;
        }
        const Vec3 iron = look % 3 == 1 ? kIron : look % 3 == 2 ? kVinyl : kZinc * 1.2f, side(s, 0, 0);
        const float y = kFloor + .92f, z1 = z + land - .05f, e1 = z + land + .28f, t = .022f;
        auto bar = [&](float za, float ya, float zb, float yb, bool upright) {
            const Vec3 a(e, ya, za), c(e, yb, zb), o = upright ? Vec3(0, 0, t) : Vec3(0, t, 0);
            k.sheet(m, side, a - o, a + o, c + o, c - o, iron, true);
        };
        bar(z + .02f, y, z1, y, false); bar(z1, y, e1, .92f, false);
        bar(e1, 0, e1, .95f, true);
        bar(z + .42f, kFloor, z + .42f, y, true);
    }
}

void cooler(Kit& k, float x, float y) {
    slab(k, k[S::Metal], x - .31f, x + .31f, y, y + .38f, .04f, .42f, kVinyl * .92f, kFace3 | Top);
    face(k, k[S::ZincSheet], x - .24f, x + .24f, y + .05f, y + .30f, .43f, kZinc * .5f);
}

// What the owner has done with the ground between the stoop and the pavement.
// The strip lies at x0..x1, z0..z1, the path beside it.
void garden(const Plot& p, Kit& b, Kit& k, float x0, float x1, float z0, float z1) {
    if (x0 > x1) std::swap(x0, x1);
    const float cx = .5f * (x0 + x1), cz = .5f * (z0 + z1), hx = .5f * (x1 - x0);
    const int kind = (p.h.look / 3) % 17;
    const bool paved = kind == 1 || kind == 7 || kind == 10, dug = kind == 0 || kind == 4;
    if (paved) {
        const Vec3 tone = kind == 7 ? kDrive : p.h.look & 1 ? Vec3(.44f, .30f, .24f) : kFlag;
        b.flat(b[S::Stone], x0, z0, x1, z1, .032f, tone);
        for (float x = x0 + .7f; x < x1 - .2f; x += .95f) k.flat(k[S::Stone], x - .012f, z0, x + .012f, z1, .042f, tone * .6f);
    } else {
        b.flat(b[dug ? S::Soil : S::Grass], x0, z0, x1, z1, .032f, dug ? kEarth : kTurf * p.in(.8f, 1.05f));
        k.box(k[S::Stone], x0 < 0 && x1 < .3f ? x1 : x0, .05f, cz, .045f, .06f, .5f * (z1 - z0), kLime * .8f, Right | Left | Top);
    }
    uint32_t& g = p.rng;
    switch (kind) {
    case 0:                                                             // roses in rows, each tied to a stick
        for (int i = 0; i < 4; ++i) rose(k, lerpf(x0 + .3f, x1 - .3f, ((float)(i % 2) + .5f) / 2), i < 2 ? z0 + .4f : z1 - .5f, p.in(.6f, 1.0f),
            kBloom[(p.h.look + i / 2) % 7], g);
        break;
    case 1:                                                             // two chairs, a table, a geranium
        gardenChair(k, cx - .75f, cz, HALF_PI * .7f, p.h.look & 2 ? kVinyl : kCloth[0]);
        gardenChair(k, cx + .75f, cz - .1f, -HALF_PI * .7f, p.h.look & 2 ? kVinyl : kCloth[0]);
        k.lathe(k[S::Plaster], cx, 0, cz + .1f, { { .06f, 0 }, { .04f, .48f }, { .30f, .50f }, { 0, .52f } }, kVinyl, 6);
        k.ball(k[S::Plaster], cx, .62f, cz + .1f, .13f, .10f, .13f, kBloom[0], 2, 5);
        break;
    case 2: saint(k, cx, cz); flowers(k, x0 + .2f, x1 - .2f, cz + .5f, z1 - .35f, 4, g); break;
    case 3:
        // a fountain, dry since '78
        k.lathe(k[S::Stone], cx, 0, cz, { { .34f, 0 }, { .14f, .12f }, { .12f, .45f }, { .48f, .68f }, { .08f, .64f }, { 0, 1.0f } }, kLime, 7);
        bush(k, cx + std::min(1.1f, hx - .4f), 0, cz, .36f, kHedge);
        break;
    case 4: canes(k, x0 + .1f, x1 - .1f, z0 + .1f, z1 - .3f, 2, g); break;
    case 5: {
        const int n = 2;
        for (int i = 0; i < n; ++i) flamingo(k, lerpf(x0 + .4f, x1 - .4f, ((float)i + p.f01()) / (float)n), p.in(z0 + .3f, z1 - .5f), p.in(-2, 2));
        break;
    }
    case 6: figWrapped(k, cx, cz, p.in(1.7f, 2.3f), p.h.look & 1 ? Vec3(.30f, .24f, .16f) : ink::black * 2.0f); k.lathe(k[S::Plaster], cx, .032f, cz,
        { { .7f, 0 }, { .66f, .05f }, { 0, .06f } }, kEarth, 8); break;
    case 7: {
        const float w = p.in(-.2f, .2f);
        bin(k, x0 + 1.10f, z0 + .45f, kCloth[2]);
        trashCan(k, x1 - .40f, z0 + .42f + w);
        break;
    }
    case 8:                                                             // a plum tree, and a skirt of flowers round it
        if (p.nth % 2 == 0) p.out.trees.push_back({ b.f.at(cx, 0, cz), p.in(3.6f, 5.0f), p.in(1.2f, 1.7f), p.n(1000) });
        k.lathe(k[S::Stone], cx, .0f, cz, { { .62f, 0 }, { .62f, .16f }, { .52f, .16f } }, kLime * .8f, 8);
        flowers(k, cx - .4f, cx + .4f, cz - .4f, cz + .4f, 4, g);
        if (p.h.look & 1) gnome(k, x1 - .35f, z1 - .5f, kBloom[p.n(7)]);
        break;
    case 9:                                                             // clipped balls and a cone: somebody's Sunday
        for (float s : { -1.0f, 1.0f }) { bush(k, cx + s * (hx - .45f), 0, z1 - .55f, .32f, kHedge * 1.05f);
            bush(k, cx + s * (hx - .45f), .45f, z1 - .55f, .20f, kHedge * 1.1f, 5); }
        k.lathe(k[S::Grass], cx, 0, cz, { { .42f, .05f }, { .38f, .3f }, { 0, 1.55f } }, kHedge * .95f, 7);
        break;
    case 10: {                                                          // bicycles, a pram, a scooter: four children
        Kit c = k.in(cx - .2f, 0, cz, HALF_PI + .12f);
        if (p.h.look & 4) nystreet::bicycle(c, kBloom[p.n(7)]); else pram(k, cx + .55f, z1 - .55f, kCloth[p.n(8)]);
        break;
    }
    case 11:
        lawnChair(k, cx, cz, p.in(-.5f, .5f), kCloth[p.n(8)]);
        flowers(k, x0 + .15f, x1 - .15f, z0 + .12f, z0 + .4f, 6, g);
        break;
    case 13: case 14: case 15: case 16: if (p.h.look & 4) bush(k, cx, 0, cz, .45f, kHedge); break;          // mown, and that is all
    default:
        for (int i = 0; i < 2; ++i) bush(k, lerpf(x0 + .4f, x1 - .4f, ((float)i + .5f) / 2), 0, z0 + .42f, p.in(.28f, .46f),
            kHedge * p.in(.8f, 1.15f));
        flowers(k, x0 + .2f, x1 - .2f, z1 - .6f, z1 - .3f, 6, g);
    }
}
} // namespace

void terrace(const Plot& p) {
    Kit r = p.roof(), b = p.body(), k = p.fine();
    const House& h = p.h;
    const nyhouse::Bays& w = p.pane[0];
    uint32_t gs = p.group;                                               // the builder's choices, the same for the whole group
    const Style style = (Style)(gs / 7 % Styles);
    const bool pairs = gs / 64 % 3 != 0;                                 // doors two by two, or all on the same side
    const Vec3 tiles = kShingle[gs / 256 % 6], stone = lerp(h.tint, kLime, .75f);
    const float side = (pairs && p.nth % 2 ? -1.0f : 1.0f) * p.next;
    const int door = style == Hood || style == Tudor ? (w.cols % 2 ? w.cols / 2 : -1) : side > 0 ? w.cols - 1 : 0;
    const float dx = door < 0 ? 0 : w.x(door), H = p.half - .03f;
    const Vec3 leaf = kDoors[h.look % 9], brick = h.look % 11 == 0 ? kWhite * .85f : h.tint;
    const Vec3 ca = h.look % 7 == 0 ? kVinyl : kCloth[(h.look / 9) % 8], cb = h.look % 3 ? kVinyl : ca;
    float out = 0;                                                       // how far whatever covers the ground floor comes forward

    switch (style) {
    case Sunporch: {
        // Every one of the eight had an open porch. Seven have been glazed in.
        out = 1.22f;
        slab(r, r[S::Brick], -H, H, 0, 2.44f, 0, out, brick, kFace3);
        r.sheet(r[S::Metal], Vec3(0, 1, .3f), Vec3(-H, 2.78f, .02f), Vec3(H, 2.78f, .02f), Vec3(H, 2.46f, out + .16f), Vec3(-H, 2.46f, out + .16f),
            tiles);
        face(r, r[S::SignBoard], -H, H, 2.30f, 2.46f, out + .16f, kWhite * .9f);
        b.sheet(b[S::Wood], Vec3(0, -1, 0), Vec3(-H, 2.32f, out), Vec3(H, 2.32f, out), Vec3(H, 2.32f, out + .16f), Vec3(-H, 2.32f, out + .16f),
            kWhite * .7f);
        for (float s : { -1.0f, 1.0f }) b.tri(b[S::Brick], Vec3(s, 0, 0), Vec3(s * H, 2.44f, .0f), Vec3(s * H, 2.44f, out), Vec3(s * H, 2.78f, .02f),
            brick);
        const float a = -side * (H - .25f), e = dx - side * .95f;
        face(r, r[S::Metal], std::min(a, e), std::max(a, e), .98f, 2.20f, out + .02f, kPane);
        const int n = 4;
        for (int i = 0; i <= n; ++i) { const float c = lerpf(a, e, (float)i / (float)n); face(k, k[S::Wood], c - .045f, c + .045f, .98f, 2.20f,
            out + .045f, kWhite * .95f); };
        for (float y : { .98f, 1.72f, 2.20f }) face(k, k[S::Wood], std::min(a, e) - .04f, std::max(a, e) + .04f, y - .035f, y + .035f, out + .055f,
            kWhite * .95f);
        slab(k, k[S::Stone], std::min(a, e) - .1f, std::max(a, e) + .1f, .84f, .94f, out, out + .09f, stone, kOnWall);
        p.out.solid(r.f.at(0, 1.25f, .5f * out), h.out.x != 0 ? Vec3(.5f * out, 1.25f, H) : Vec3(H, 1.25f, .5f * out));
        doorway(b, k, dx, kFloor, out, .05f, leaf, stone, h.look / 7, 1.82f, .22f);
        break;
    }
    case BayFront:
        bay(p, r, k, w.x(door ? 0 : w.cols - 1), h.look % 4 == 0 ? w.step - .06f + .32f : 2 * w.step + .28f, tiles);
        doorway(b, k, dx, kFloor, 0, .24f, leaf, stone, h.look / 7, 1.92f);
        break;
    case Hood:
        doorway(b, k, dx, kFloor, 0, .24f, leaf, stone, h.look / 7, 1.92f);
        break;
    case Vestibule: {
        out = 1.15f;
        slab(r, r[S::Brick], dx - .92f, dx + .92f, 0, 2.30f, 0, out, brick, kFace3);
        folded(r, false, dx, 2.30f, .5f * out, .5f * out - .02f, { { -.92f, 0 }, { 0, .46f }, { .92f, 0 } }, .12f, tiles, S::Brick, brick,
            kWhite * .9f);
        p.out.solid(r.f.at(dx, 1.2f, .5f * out), h.out.x != 0 ? Vec3(.5f * out, 1.2f, .92f) : Vec3(.92f, 1.2f, .5f * out));
        doorway(b, k, dx, kFloor, out, .05f, leaf, stone, h.look / 7, 1.80f, .20f);
        for (float s : { -1.0f, 1.0f }) {                               // a slit of coloured glass in each cheek
            k.sheet(k[S::Metal], Vec3(s, 0, 0), Vec3(dx + s * .935f, 1.0f, .4f), Vec3(dx + s * .935f, 1.0f, .8f), Vec3(dx + s * .935f, 1.8f, .8f),
                Vec3(dx + s * .935f, 1.8f, .4f), kCloth[(h.look / 5) % 8] * .7f);
        }
        break;
    }
    default: {
        // Oak that holds nothing up, and a gable to go with it.
        const Vec3 oak(.13f, .085f, .055f);
        const float top = p.h.high, gx = (p.nth % 2 ? -1.0f : 1.0f) * .28f * p.half, gw = std::min(1.9f, p.half - std::fabs(gx) - .05f);
        folded(r, false, gx, top - .02f, -1.35f, 1.44f, { { -gw, 0 }, { 0, 1.45f * gw }, { gw, 0 } }, .14f, tiles, S::Plaster, kPlaster, oak);
        for (int i = -1; i <= 1; ++i) { const float hgt = 1.45f * gw * (1 - std::fabs((float)i) * .5f) - .22f;
            face(b, b[S::Wood], gx + .5f * gw * (float)i - .07f, gx + .5f * gw * (float)i + .07f, top, top + hgt, .105f, oak); }
        face(b, b[S::Wood], gx - .45f * gw, gx + .45f * gw, top + .56f * gw, top + .56f * gw + .13f, .115f, oak);
        for (int i = 0; i <= w.cols; ++i) { const float x = clampf(w.pier(i), -H + .1f, H - .1f); slab(b, b[S::Wood], x - .08f, x + .08f,
            w.step + .1f, top - .3f, 0, .13f, oak, kFace3); }
        slab(b, b[S::Wood], -H, H, w.step - .02f, w.step + .14f, 0, .21f, oak, kOnWall);
        doorway(b, k, dx, kFloor, 0, .24f, h.look & 1 ? Vec3(.20f, .11f, .06f) : leaf, stone, 1 + 2 * (h.look % 3), 1.80f);
    }
    }

    // Over the door: a little gable on brackets, or the awning that covers half the borough.
    if (style != Tudor) {
        const float y = style == Sunporch || style == Vestibule ? 0 : 2.66f;
        if (y > 0 && (style == Hood ? h.look % 3 != 0 : h.look % 5 == 0)) {
            folded(r, false, dx, y, .52f, .52f, { { -1.0f, 0 }, { 0, .30f }, { 1.0f, 0 } }, .10f, tiles, S::SignBoard, kWhite * .9f, kWhite * .9f);
            for (float s : { -.86f, .86f }) { k.pipe(k[S::SignBoard], Vec3(dx + s, y - .62f, .06f), Vec3(dx + s, y - .03f, .82f), .04f, kWhite * .85f, 4);
                k.pipe(k[S::SignBoard], Vec3(dx + s, y - .05f, .04f), Vec3(dx + s, y - .05f, .95f), .04f, kWhite * .85f, 4); }
        } else if (y > 0) awning(b, dx - .92f, dx + .92f, y + .05f, .06f, 1.15f, .42f, ca, cb, 4);
        else if (h.look % 3 == 0) {                                          // out on posts of its own over the stoop
            awning(b, dx - .86f, dx + .86f, 2.42f, out + (style == Vestibule ? .10f : .17f), .92f, .22f, ca, cb, 4);
            for (float s : { -.80f, .80f }) k.pipe(k[S::Metal], Vec3(dx + s, kFloor, out + .88f), Vec3(dx + s, 2.24f, out + .98f), .022f, kVinyl, 3);
        }
    }
    // Awnings over the panes left, coolers in others, a flag, the cornice.
    const bool shade = h.look % 10 < 3, all = h.look % 10 == 0;
    for (int row = style == Sunporch ? 1 : 0; row < w.floors; ++row)
        for (int i = 0; i < w.cols; ++i) {
            if (style == BayFront && i == (door ? 0 : w.cols - 1)) continue;
            if (row == 0 && std::fabs(w.x(i) - dx) < 1.3f) continue;
            const float x = w.x(i), y = w.y(row);
            if (style != Tudor && shade && (row == 0 || all)) awning(b, x - w.w - .14f, x + w.w + .14f, y + w.h + .10f, .15f, .62f, .48f, ca, cb, 3);
            else if (row > 0 && p.chance(.08f)) cooler(k, x, y - w.h);
            else if (row > 0 && p.chance(.04f)) { slab(k, k[S::Softwood], x - .5f, x + .5f, y - w.h - .02f, y - w.h + .18f, .19f, .40f, kPine * .7f,
                kFace3 | Top); for (int q = 0; q < 3; ++q) k.lathe(k[S::Plaster], x - .32f + .32f * (float)q, y - w.h + .22f, .30f,
                { { .17f, -.04f }, { 0, .12f } }, kBloom[(h.look + q % 2) % 7], 5); }
        }
    if (h.look % 17 == 0) flagOn(k, dx + side * -1.1f, 2.75f, out > 0 ? .1f : .3f, kBloom[p.n(7)], kWhite);
    if (style != Tudor) {
        const float top = h.high;
        slab(r, r[S::Enamel], -p.half, p.half, top - .10f, top + .16f, .04f, .34f, gs & 512 ? tiles * 1.4f : kWhite * .75f, Front | Top | Under);
        if (gs & 1024) for (int i = 0; i < 3; ++i) { const float x = p.half * (-.80f + .80f * (float)i); slab(b, b[S::Metal], x - .06f, x + .06f,
            top - .42f, top - .10f, .06f, .28f, kWhite * .7f, kFace3); }
        else slab(b, b[S::Stone], -p.half, p.half, w.step + .22f, w.step + .32f, .03f, .11f, stone, Front | Top);
        if (style == Hood && p.nth % 4 == 1)                             // one house in four with a stepped Dutch gable on the parapet
            for (int i = 0; i < 3; ++i) slab(r, r[S::Brick], -1.5f + .5f * (float)i, 1.5f - .5f * (float)i, top + .55f + .42f * (float)i,
                top + 1.02f + .42f * (float)i, -.24f, .02f, h.tint, Whole & ~Under);
    }
    if (p.nth % 3 == 0) chimney(r, p.next * (p.half - .02f), -p.deep * .42f, h.high, h.high + 1.55f + .3f * (float)(gs & 1), h.tint * .9f, 1);
    if (h.look % 5 == 0) dish(k, p.in(-.7f, .7f) * p.half, h.high + (style == Tudor ? .0f : .62f), -.6f, p.in(-.5f, .5f));
    number(k, dx + (style == Sunporch ? side : -side) * 1.16f, style == Sunporch ? 2.05f : 2.05f,
        style == Sunporch ? out + .07f : style == Vestibule ? .05f : .05f, .13f, 20 + (int)(std::fabs(h.at.x0) / 85) % 70, 1 + 2 * (p.nth % 49),
        h.look & 4 ? kWhite * .9f : kGilt);

    // The ground before it.
    stoop(p, b, k, dx, out + .02f + (out > 0 ? .05f : .24f), h.look / 5);
    const float z0 = out + 1.55f, line = p.front - .12f, g0 = dx - .62f, g1 = dx + .62f;
    b.flat(b[S::Stone], g0 + .06f, z0 - .02f, g1 - .06f, p.front, .036f, h.look % 3 ? kFlag * 1.05f : Vec3(.42f, .27f, .22f));
    const bool right = p.half - g1 > g0 + p.half;                         // the wider strip gets the garden, the other a few flowers
    if (right) garden(p, b, k, g1, p.half - .05f, out + .10f, line - .12f); else garden(p, b, k, -p.half + .05f, g0, out + .10f, line - .12f);
    const float n0 = right ? -p.half + .05f : g1, n1 = right ? g0 : p.half - .05f;
    if (n1 - n0 > .25f) { b.flat(b[S::Grass], n0, z0, n1, line - .12f, .032f, kTurf * .85f); if (n1 - n0 > .5f && h.look % 3 == 0) bush(k,
        .5f * (n0 + n1), 0, z0 + .5f, .30f, kHedge); }

    static const Fence kKinds[10] = { Fence::Hedge, Fence::Iron, Fence::Wall, Fence::Steel, Fence::Wall, Fence::Links, Fence::Balusters,
        Fence::Hedge, Fence::Pickets, Fence::Iron };
    const Fence kind = kKinds[(gs / 32 + (h.look % 4 == 0 ? h.look / 4 : 0)) % 10];
    const Vec3 fb = lerp(h.tint, kBrickRed, .5f);
    // Where two gardens meet one post does for both.
    const int first = p.next > 0 ? 1 : 2, ends = (p.nth == 0 ? first : 0) | first ^ 3;
    fence(b, k, -p.half + .03f, g0, line, kind, fb, ends & 1 ? 3 : 2);
    fence(b, k, g1, p.half - .03f, line, kind, fb, ends & 2 ? 3 : 1);
    p.fenceSolid(-p.half, line, g0, line, .95f);
    p.fenceSolid(g1, line, p.half, line, .95f);
    if (kind == Fence::Wall || kind == Fence::Balusters) {
        if (h.look % 5 == 0) for (float x : { g0 - .06f, g1 + .06f }) lion(k, x, .92f, line, h.look & 1 ? kVinyl * 1.05f : kLime);
    } else if (h.look % 3 == 0) {                                        // the gate, left open inwards
        for (float y : { .15f, .90f }) k.pipe(k[S::Metal], Vec3(g0, y, line), Vec3(g0 + .05f, y, line - 1.0f), .016f,
            kind == Fence::Pickets ? kWhite : kIron, 3);
    }
    // To the next garden: seen from the pavement as much as the front one.
    if (p.nth + 1 < p.count) {
        const float x = p.next * p.half;
        sideFence(k, x, out > 0 ? out + .05f : .10f, line - .1f, h.look % 3 == 0 ? 3 : h.look % 3 == 1 ? 1 : 2, kPine, .78f);
        p.fenceSolid(x, out, x, line, .8f);
    }
}

// ================================ behind it ==================================
void terraceYard(const Plot& p) {
    Kit k = p.yard();
    const House& h = p.h;
    const float H = p.half, garageDeep = 5.4f;
    const bool cars = p.behind != Behind::Yard;
    const float end = cars ? p.room - garageDeep : p.room;
    if (end < 2.5f) return;
    uint32_t& g = p.rng;
    // Nobody but a pigeon sees into a yard with yards all round it, save by the ways through.
    const bool shown = (cars && h.look % 5 == 0) || p.nth == 0 || p.nth + 1 == p.count;
    const nyhouse::Bays& w = p.pane[1];
    const float dx = w.x(p.nth % 2 ? 0 : w.cols - 1);
    if (shown) {                                                         // out of the kitchen: a door in a frame, steps
        slab(k, k[S::Moulded], dx - .72f, dx + .72f, 0, 2.62f, 0, .24f, kWhite * .85f, kFace3 | Top);
        face(k, k[S::Wood], dx - .45f, dx + .45f, .54f, 2.52f, .255f, kDoors[(h.look / 11) % 9]);
        slab(k, k[S::Granite], dx - .7f, dx + .7f, 0, .54f, .24f, 1.05f, kGranite, kFace3 | Top);
    }
    // Concrete by the house, grass or beds beyond.
    const float patio = std::min(p.in(2.6f, 4.2f), .6f * end);
    k.flat(k[S::Stone], -H + .06f, .02f, H - .06f, patio, .040f, kDrive * p.in(.8f, 1.05f));
    const int kind = shown ? (h.look / 7) % 9 : -1;
    if (kind != 4) k.flat(k[S::Grass], -H + .06f, patio, H - .06f, end - .05f, .034f, kTurf * p.in(.8f, 1.1f));
    if (p.nth + 1 < p.count) sideFence(k, -p.next * H, .05f, end, !shown ? 2 : h.look % 5 < 3 ? 0 : h.look % 5 < 4 ? 1 : 2, kPine * p.in(.7f, 1.2f),
        h.look % 5 < 2 ? 1.75f : 1.3f);
    const float mid = .5f * (patio + end), wide = H - .5f;
    switch (kind) {
    case 0: case 1: {                                                   // from the back wall to an iron pole, for sheets
        const Vec3 a(-dx * .5f, 2.9f, .1f), b(-dx * .5f - .8f, 2.6f, end - .5f);
        k.pipe(k[S::Ironwork], Vec3(b.x, 0, b.z), b + kUp * .2f, .045f, kIron * 1.5f, 4);
        washing(k, a, b, g);
        if (kind) { gardenChair(k, dx * .5f, patio - .6f, PI, kVinyl); barbecue(k, -dx, patio - .7f, h.look); }
        break;
    }
    case 2: shed(k, -.4f * H, end - 1.25f, 1.2f, .95f, kCloth[h.look % 8] * 1.1f + Vec3(.1f, .1f, .1f)); figWrapped(k, .6f * H, end - 1.0f, 2.2f,
        Vec3(.30f, .24f, .16f)); break;
    case 3: arbour(k, -wide, wide * .5f, 1.6f, std::min(patio + 1.6f, end - .4f), g); break;
    case 4: k.flat(k[S::Stone], -H + .06f, patio, H - .06f, end - .05f, .034f, kFlag); canes(k, -wide, wide, patio + .3f, end - .4f,
        end - patio > 5 ? 2 : 1, g); break;
    case 5: if (end - patio > 4.0f) pool(k, 0, end - 2.1f, std::min(1.75f, wide)); else gardenChair(k, 0, mid, 0, kCloth[2]); break;
    case 6:
        table(k, 0, patio - .9f, .9f, .5f, .74f, kVinyl);
        for (float s : { -1.0f, 1.0f }) { lawnChair(k, s * .5f, patio - .15f, PI, kCloth[h.look % 8]); }
        k.pipe(k[S::ZincSheet], Vec3(0, .7f, patio - .9f), Vec3(0, 2.2f, patio - .9f), .02f, kZinc, 3);
        { Kit q = k.in(0, 0, patio - .9f); nystreet::parasol(q, 0, 0, 1.25f, 2.05f, ink::cream, kCloth[(h.look / 3) % 8]); }
        break;
    case 7: slide(k, .3f * H, mid - .6f); dogHouse(k, -.5f * H, end - .9f, PI, kCloth[1]); break;
    case -1: if (h.look % 6 == 1) washing(k, Vec3(-dx * .5f, 2.9f, .1f), Vec3(-dx * .5f, 2.6f, end - .1f), g); break;
    default:
        p.out.trees.push_back({ k.f.at(p.in(-.4f, .4f) * H, 0, end - 1.6f), p.in(4.5f, 8.0f), p.in(1.6f, 2.6f), p.n(1000) });
        bed(k, -wide, wide, end - .75f, end - .2f, kEarth, kLime * .7f);
        flowers(k, -wide, wide, end - .7f, end - .25f, 8, g);
    }
    // What closes it: a fence shared with the plot behind, or a garage on the lane.
    if (!cars) {
        if (p.h.out.z < 0 || p.h.out.x != 0) { slab(k, k[S::Softwood], -H, H, .05f, 1.75f, end - .03f, end + .03f, kPine * p.in(.75f, 1.15f),
            Front | Back | Top); }
        return;
    }
    Kit q = p.kit(p.L.body, -p.deep - end - .5f * garageDeep).in(0, 0, -p.deep, PI);
    const float w0 = (p.nth % 2 ? -1.0f : 1.0f) * p.next;                 // neighbours' garages stand in pairs too
    const float a = w0 > 0 ? H - 3.5f : -H + .02f, b = w0 > 0 ? H - .02f : -H + 3.5f;
    garage(q, a, b, end, p.room, lerp(h.tint, kDrive, .4f), h.look % 3 ? kVinyl : kCloth[h.look % 8] * 1.2f, h.look / 3);
    if (h.look % 17 == 0) hoop(k, .5f * (a + b), p.room + .05f, 2.55f, false);
    const float c = w0 > 0 ? -H : b, d = w0 > 0 ? a : H;
    slab(k, k[S::Softwood], c, d, .05f, 1.9f, p.room - .10f, p.room - .04f, kPine * .8f, Front | Back | Top);
    if (h.look % 3 == 0) trashCan(k, .5f * (c + d), p.room + .35f);
    p.fenceSolid(-H, -p.deep - p.room + .04f, H, -p.deep - p.room + .04f, 2.3f, .08f);
}
}}} // namespace pm::queenspart::qhomes
