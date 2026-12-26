// NyShopsFront.cpp - the walls of a lot and the face it shows to the avenue.
//
// Three depths of it. The shell is a few dozen faces and always drawn: seen down
// the avenue it fills the gap under the house, walls, floor and ceiling and all, so
// one looks into a coloured room and not through the block. The front (sign, frames,
// awning) shows to 150 m. What is in the window belongs to the room.
#include "NyShopsKit.h"
#include <algorithm>
#include <cstdio>

namespace pm {
namespace nyshop {
namespace {
constexpr float kPier = .34f, kHead = 2.96f, kBandTop = 3.68f, kThick = kThickFront, kPost = .06f;

// The panes left and right of the door.
struct Span { float x0, x1; };
void spans(const Shop& s, Span out[2]) {
    const float e = .5f * s.W - kPier, d = kDoorHalf + kPost;
    out[0] = { -e, s.door - d };
    out[1] = { s.door + d, e };
}

// What hangs over the door at right angles to the wall, both ways round: x along the
// pavement's length is z here. The emblem is about 0.7 m across.
void emblem(Shop& s, Pen e) {
    SimpleMeshData &m = e.of(S::Plaster), &metal = e.of(S::Metal);
    const Vec3 a = s.look.board, b = s.look.letters;
    auto plate = [&](float r, const Vec3& col) { for (float k : { 1.0f, -1.0f }) e.disc(m, Vec3(0, 0, .03f * k), Vec3(0, 0, k), r, col, 18); e.pipe(metal, Vec3(0, 0, -.03f), Vec3(0, 0, .03f), r, r, ink::iron, 18); };
    auto both = [&](auto&& draw) { for (float k : { 1.0f, -1.0f }) draw(k, .036f * k); };
    switch (s.kind) {
    case ShopKind::Barber: {
        // The pole itself: white, with the red and blue going round it.
        const Vec3 stripes[3] = { ink::red, ink::white, ink::blue };
        for (int i = 0; i < 8; ++i)
            for (int k = 0; k < 9; ++k) {
                auto at = [&](int kk, float y) { const float t = TWO_PI * (float)kk / 9.0f; return Vec3(.11f * std::cos(t), y, .11f * std::sin(t)); };
                const float y = -.36f + .09f * (float)i;
                e.sheet(m, at(k, 0) + at(k + 1, 0), at(k, y), at(k + 1, y), at(k + 1, y + .09f), at(k, y + .09f), stripes[(i + k) % 3]);
            }
        for (float y : { -.44f, .36f }) e.turnedOn(S::Chrome, 0, y, 0, { { .06f, 0 }, { .13f, .03f }, { .13f, .06f }, { 0, .08f } }, ink::chrome, 10);
        break; }
    case ShopKind::Pawn:
        for (int i = 0; i < 3; ++i) {
            const Vec3 c(i == 0 ? 0 : i == 1 ? -.22f : .22f, i == 0 ? -.22f : .10f, 0);
            nymesh::ball(metal, e.at(c), Vec3(.15f, .15f, .15f), Vec3(.70f, .47f, .10f), 7, 11);
            e.pipe(metal, c + Vec3(0, .14f, 0), Vec3(0, .36f, 0), .012f, .012f, ink::iron, 4);
        }
        break;
    case ShopKind::Pharmacy:
        for (int i = 0; i < 2; ++i) e.slab(e.glow(), i ? -.12f : -.36f, i ? .12f : .36f, i ? -.36f : -.12f, i ? .36f : .12f, -.05f + .004f * (float)i, .05f - .004f * (float)i, ink::neonGreen * (i ? .8f : .82f), Whole);
        break;
    case ShopKind::Records:
        plate(.36f, ink::black);
        both([&](float k, float z) {
            for (float r : { .32f, .26f, .20f }) e.disc(m, Vec3(0, 0, z + k * (.36f - r) * .01f), Vec3(0, 0, k), r, Vec3(.05f, .05f, .055f) * (r > .3f ? 1.4f : r > .25f ? .7f : 1.5f), 18);
            e.disc(m, Vec3(0, 0, z + k * .004f), Vec3(0, 0, k), .13f, s.look.dado, 14);
            e.disc(m, Vec3(0, 0, z + k * .008f), Vec3(0, 0, k), .02f, ink::white, 7);
        });
        break;
    case ShopKind::Pizza:
        both([&](float k, float z) {
            auto wedge = [&](float r, float dz, const Vec3& c) { nymesh::tri(m, e.f.dir(0, 0, k), e.at(Vec3(0, -.42f * r, z + k * dz)), e.at(Vec3(-.32f * r, .30f * r, z + k * dz)), e.at(Vec3(.32f * r, .30f * r, z + k * dz)), c); };
            wedge(1.0f, 0, Vec3(.70f, .42f, .12f)); wedge(.84f, .006f, Vec3(.78f, .58f, .16f));
            for (int i = 0; i < 4; ++i) e.disc(m, Vec3(i == 0 ? 0 : i == 1 ? -.11f : i == 2 ? .10f : .01f, i == 0 ? -.12f : i == 3 ? .02f : .14f, z + k * .012f), Vec3(0, 0, k), .05f, ink::red, 8);
            e.slab(m, -.36f, .36f, .28f, .38f, std::min(z, 0.0f), std::max(z, 0.0f) + .001f, Vec3(.48f, .26f, .08f), Whole);
        });
        break;
    case ShopKind::Coffee: case ShopKind::Diner:
        plate(.36f, a);
        both([&](float k, float z) {
            e.sheet(m, Vec3(0, 0, k), Vec3(-.13f, -.14f, z + k * .004f), Vec3(.13f, -.14f, z + k * .004f), Vec3(.17f, .06f, z + k * .004f), Vec3(-.17f, .06f, z + k * .004f), b);
            e.face(m, -.22f, .22f, -.19f, -.165f, z + k * .004f, b, k);
            for (float u : { -.07f, .0f, .07f }) e.face(m, u - .012f, u + .012f, .11f, .24f, z + k * .004f, b, k);
        });
        break;
    case ShopKind::Books:
        both([&](float k, float z) {
            for (float d : { -1.0f, 1.0f }) {
                e.sheet(m, Vec3(0, 0, k), Vec3(0, -.24f, z), Vec3(d * .36f, -.18f, z), Vec3(d * .36f, .26f, z), Vec3(0, .20f, z), ink::paper);
                for (int i = 0; i < 4; ++i) e.sheet(m, Vec3(0, 0, k), Vec3(d * .05f, .10f - .08f * (float)i, z + k * .004f), Vec3(d * .31f, .15f - .08f * (float)i, z + k * .004f), Vec3(d * .31f, .165f - .08f * (float)i, z + k * .004f), Vec3(d * .05f, .115f - .08f * (float)i, z + k * .004f), ink::black);
            }
        });
        break;
    case ShopKind::Shoes:
        e.slab(m, -.30f, .32f, -.24f, -.16f, -.05f, .05f, ink::black, Whole);
        e.slab(m, -.30f, -.02f, -.16f, .30f, -.045f, .045f, s.look.dado * 1.1f + Vec3(.03f, .02f, .01f), Whole);
        e.slab(m, -.02f, .30f, -.16f, .0f, -.045f, .045f, s.look.dado * .9f + Vec3(.03f, .02f, .01f), Whole);
        e.slab(m, -.34f, .02f, .26f, .33f, -.055f, .055f, ink::cream, Whole);
        break;
    case ShopKind::Hardware:                                  // a key as long as an arm
        both([&](float k, float z) {
            for (int i = 0; i < 10; ++i) {
                const float t = TWO_PI * (float)i / 10.0f, u = TWO_PI * (float)(i + 1) / 10.0f;
                e.sheet(metal, Vec3(0, 0, k), Vec3(.17f * std::cos(t), .22f + .17f * std::sin(t), z), Vec3(.17f * std::cos(u), .22f + .17f * std::sin(u), z), Vec3(.08f * std::cos(u), .22f + .08f * std::sin(u), z), Vec3(.08f * std::cos(t), .22f + .08f * std::sin(t), z), ink::brass);
            }
            e.face(metal, -.04f, .04f, -.42f, .06f, z, ink::brass, k);
            e.face(metal, .04f, .17f, -.42f, -.35f, z, ink::brass, k); e.face(metal, .04f, .13f, -.29f, -.22f, z, ink::brass, k);
        });
        break;
    case ShopKind::Surplus:
        plate(.36f, a);
        both([&](float k, float z) {
            for (int i = 0; i < 5; ++i) {
                const float t = HALF_PI + TWO_PI * (float)i / 5.0f, d = .5f;
                nymesh::tri(m, e.f.dir(0, 0, k), e.at(Vec3(.31f * std::cos(t), .31f * std::sin(t), z + k * .004f)), e.at(Vec3(.14f * std::cos(t - d), .14f * std::sin(t - d), z + k * .004f)), e.at(Vec3(.14f * std::cos(t + d), .14f * std::sin(t + d), z + k * .004f)), b);
            }
            e.disc(m, Vec3(0, 0, z + k * .004f), Vec3(0, 0, k), .135f, b, 10);
        });
        break;
    case ShopKind::Flowers:
        both([&](float k, float z) {
            for (int i = 0; i < 6; ++i) { const float t = TWO_PI * (float)i / 6.0f; e.disc(m, Vec3(.19f * std::cos(t), .10f + .19f * std::sin(t), z + k * .002f * (float)i), Vec3(0, 0, k), .13f, i % 2 ? ink::pink : ink::pink * 1.12f, 10); }
            e.disc(m, Vec3(0, .10f, z + k * .016f), Vec3(0, 0, k), .10f, ink::yellow, 10);
            e.face(m, -.02f, .02f, -.42f, -.12f, z, ink::leaf, k);
        });
        break;
    case ShopKind::Gym:                                       // a red glove
        nymesh::ball(m, e.at(Vec3(0, .06f, 0)), Vec3(.24f, .26f, .24f), ink::red, 7, 11);
        nymesh::ball(m, e.at(Vec3(.20f, -.02f, 0)), Vec3(.12f, .17f, .12f), ink::red * .9f, 6, 8);
        e.turnedOn(S::Moulded, 0, -.40f, 0, { { .15f, 0 }, { .17f, .06f }, { .14f, .24f } }, ink::cream, 11);
        break;
    default: {                                                // a round board with a letter or two
        plate(.36f, a);
        const char* word = s.kind == ShopKind::Bar ? "BAR" : s.kind == ShopKind::Laundry ? "WASH" : s.kind == ShopKind::Betting ? "BETS" : s.kind == ShopKind::Electronics ? "TV"
                         : s.kind == ShopKind::Bakery ? "PIES" : s.kind == ShopKind::Clothes ? "WEAR" : "DELI";
        const float h = std::min(.24f, .56f / textWidth(word, 1.0f));
        both([&](float k, float z) {
            e.text(m, word, 0, 0, z + k * .004f, h, b, { .2f }, k);
            for (float y : { -.21f, .20f }) e.face(m, -.20f, .20f, y, y + .018f, z + k * .004f, b, k);
        });
        break; }
    }
}

void awning(Shop& s, Pen p) {
    const Look& l = s.look;
    const float x0 = -.5f * s.W + .12f, x1 = .5f * s.W - .12f, wall = s.zf + .01f, out = -1.05f, top = kHead + .02f, low = 2.62f, hem = 2.44f;
    SimpleMeshData& m = p.of(S::AwningCloth);
    const int n = std::max(4, (int)((x1 - x0) / .42f)) | 1;
    auto colour = [&](int i) { return l.awning == Awning::Striped && i % 2 ? l.awnB : l.awnA; };
    if (l.awning == Awning::Flat) {
        p.slab(S::Metal, x0, x1, 2.68f, 2.90f, out, wall, l.awnA, Whole);
        p.floor(S::Enamel, x0 + .1f, x1 - .1f, out + .1f, wall - .02f, 2.672f, ink::white * .7f, true);
        for (float x = x0 + .8f; x < x1 - .4f; x += 1.4f) p.floor(S::Enamel, x - .10f, x + .10f, .5f * (out + wall) - .1f, .5f * (out + wall) + .1f, 2.664f, ink::cream, true);
        for (float x : { x0 + .5f, x1 - .5f }) p.pipe(S::Ironwork, Vec3(x, 2.9f, out + .12f), Vec3(x, 3.75f, wall), .014f, ink::iron, 4);
        return;
    }
    const int bend = l.awning == Awning::Round ? 4 : 1;
    auto edge = [&](int k) {
        if (bend == 1) return Vec3(0, k ? low : top, k ? out : wall);
        const float t = HALF_PI * (float)k / (float)bend;
        return Vec3(0, low + (top - low) * std::cos(t), wall + (out - wall) * std::sin(t));
    };
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(x0, x1, (float)i / (float)n), b = lerpf(x0, x1, (float)(i + 1) / (float)n);
        for (int k = 0; k < bend; ++k) {
            const Vec3 u = edge(k), v = edge(k + 1);
            p.sheet(m, Vec3(0, 1, -.4f), Vec3(a, u.y, u.z), Vec3(b, u.y, u.z), Vec3(b, v.y, v.z), Vec3(a, v.y, v.z), colour(i) * (1.0f - .06f * (float)k), true);
        }
        // The hem hangs in tongues, or straight under a plain cloth.
        const float dip = l.awning == Awning::Striped ? .05f : 0.0f;
        p.sheet(m, Vec3(0, 0, -1), Vec3(a, low, out), Vec3(b, low, out), Vec3(b - dip, hem, out), Vec3(a + dip, hem, out), colour(i), true);
    }
    for (float x : { x0, x1 }) nymesh::tri(m, p.f.dir(x > 0 ? 1.0f : -1.0f, 0, 0), p.at(Vec3(x, top, wall)), p.at(Vec3(x, low, wall)), p.at(Vec3(x, low, out)), l.awnA * .85f);
    if (l.awning != Awning::Striped) p.text(m, l.pane, 0, .5f * (low + hem), out - .008f, std::min(.10f, .8f * (x1 - x0) / textWidth(l.pane, 1.0f)), l.awnB, { .18f }, -1);
}

void sign(Shop& s, Pen p) {
    const Look& l = s.look;
    const float x0 = -.5f * s.W + .10f, x1 = .5f * s.W - .10f, mid = .5f * (kHead + kBandTop) + .01f;
    SimpleMeshData& m = p.of(S::Plaster);
    float z = s.zf - .06f;                                    // the board's face
    Type t;
    t.weight = .19f;
    float most = .42f;
    if (l.sign == SignKind::Boxed) {                          // a lit box, letters across its face
        z = s.zf - .17f;
        p.slab(m, x0, x1, kHead + .03f, kBandTop - .03f, z, s.zf, l.board, Whole);
        p.slab(S::Brushed, x0 - .02f, x1 + .02f, kHead, kHead + .03f, z - .01f, s.zf, ink::steel, Whole);
        p.slab(S::Brushed, x0 - .02f, x1 + .02f, kBandTop - .03f, kBandTop, z - .01f, s.zf, ink::steel, Whole);
        t.weight = .23f; most = .44f;
    } else {
        p.slab(l.sign == SignKind::Neon ? S::Metal : S::SignBoard, x0, x1, kHead + .04f, kBandTop - .06f, z, s.zf, l.board, Whole);
        p.slab(S::SignBoard, x0 - .05f, x1 + .05f, kBandTop - .06f, kBandTop + .02f, z - .10f, s.zf, l.frame * 1.2f, Whole);
        p.slab(S::SignBoard, x0 - .02f, x1 + .02f, kHead - .02f, kHead + .04f, z - .04f, s.zf, l.frame * 1.2f, Whole);
    }
    if (l.sign == SignKind::Script) { t.slant = .22f; t.weight = .15f; t.gap = .24f; most = .46f; }
    if (l.sign == SignKind::Raised) { t.gap = .46f; most = .36f; }
    if (l.sign == SignKind::Board)  { t.wide = .9f; most = .42f; }
    const float high = std::min(most, (x1 - x0) * .88f / textWidth(s.name, 1.0f, t)), wide = textWidth(s.name, high, t);
    if (l.sign == SignKind::Neon) {
        // The tubes shine at night; by day the painted letters behind them are read.
        p.text(m, s.name, 0, mid, z - .012f, high, l.letters, t, -1);
        Type thin = t;
        thin.weight = .07f;
        const Vec3 hue[] = { ink::neonRed, ink::neonBlue, ink::neonPink, ink::neonGreen };
        p.text(p.glow(), s.name, 0, mid, z - .03f, high, hue[(s.nth + (int)s.kind) % 4], thin, -1);
        for (float y : { kHead + .09f, kBandTop - .12f }) p.slab(p.glow(), x0 + .1f, x1 - .1f, y, y + .02f, z - .03f, z - .01f, hue[(s.nth + (int)s.kind + 1) % 4], Whole);
    } else {
        if (l.sign == SignKind::Raised) p.text(m, s.name, .012f, mid - .012f, z - .008f, high, l.board * .4f + Vec3(.006f, .006f, .006f), t, -1);
        p.text(m, s.name, 0, mid, z - (l.sign == SignKind::Raised ? .035f : .012f), high, l.letters, t, -1);
        if (l.sign == SignKind::Board || l.sign == SignKind::Script) {
            for (float y : { kHead + .08f, kBandTop - .115f }) p.face(m, x0 + .08f, x1 - .08f, y, y + .014f, z - .006f, l.letters, -1);
            for (float k : { -1.0f, 1.0f }) if (wide < x1 - x0 - 1.4f) p.disc(m, Vec3(k * (.5f * wide + .42f), mid, z - .008f), Vec3(0, 0, -1), .07f, l.letters, 4);
        }
    }
    // Swan-necked lamps over a painted board.
    if (l.sign == SignKind::Board || l.sign == SignKind::Raised || l.sign == SignKind::Script) {
        const int n = std::max(2, (int)(s.W / 3.2f));
        for (int i = 0; i < n; ++i) {
            const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n);
            p.pipe(S::Enamel, Vec3(x, kBandTop + .10f, s.zf), Vec3(x, kBandTop + .26f, z - .30f), .014f, ink::black, 4);
            p.turnedOn(S::Enamel, x, kBandTop + .12f, z - .34f, { { .12f, 0 }, { .05f, .10f }, { 0, .15f } }, ink::black, 8);
            p.disc(p.glow(), Vec3(x, kBandTop + .13f, z - .34f), Vec3(0, -1, 0), .10f, ink::warm, 8);
        }
    }
}
}

// The walls, always there.
void buildShell(Shop& s) {
    Pen p = s.shellPen();
    const Look& l = s.look;
    const float w = .5f * s.W, h = s.lot.high, D = s.D, zi = s.zf + kThick;
    const Vec3 brick = s.house;
    Span sp[2];
    spans(s, sp);
    // Outside: both sides, the rear, and the front down to the shop's own band.
    p.slab(s.houseSkin, -w, w, 0, h, 0, D, brick, Left | Right | Front);   // +z is the yard here
    p.slab(s.houseSkin, -w, w, kBandTop, h, s.zf, zi, brick, Front | Back);
    for (float k : { -1.0f, 1.0f }) {
        const float a = std::min(k * w, k * (w - kPier)), b = std::max(k * w, k * (w - kPier));
        p.slab(s.houseSkin, a, b, 0, kBandTop, s.zf, zi, brick, Front | Back | Left | Right);
    }
    if (s.zf > .05f) p.floor(S::Plaster, -w, w, 0, s.zf, h - .02f, l.ceiling * .7f, true);
    p.slab(S::Plaster, -w + kPier, w - kPier, kHead, kBandTop, s.zf, zi, l.board, Front | Back | Under);
    for (const Span& q : sp) if (q.x1 > q.x0 + .02f) p.slab(S::Wood, q.x0, q.x1, 0, l.sill, s.zf, zi, l.frame * 1.1f + Vec3(.01f, .01f, .01f), Front | Back | Top);
    // Inside: a box one looks into.
    const float in = s.half;
    auto inner = [&](float za, float zb, const Vec3& wall, S skin, const Vec3& floor_, float ceil) {
        p.sheet(p.of(S::Plaster), Vec3(1, 0, 0), Vec3(-in, 0, za), Vec3(-in, 0, zb), Vec3(-in, ceil, zb), Vec3(-in, ceil, za), wall);
        p.sheet(p.of(S::Plaster), Vec3(-1, 0, 0), Vec3(in, 0, za), Vec3(in, 0, zb), Vec3(in, ceil, zb), Vec3(in, ceil, za), wall);
        p.floor(skin, -in, in, za, zb, .02f, floor_);
        p.floor(l.tin ? S::PressedTin : l.lights == Lights::Tubes ? S::DropCeiling : S::Plaster, -in, in, za, zb, ceil, l.ceiling, true);
    };
    // Under tiles and boards their bed shows in the joints; the back room has bare concrete.
    const S laid = l.floor == FloorKind::Checks ? S::Lino : l.floor == FloorKind::Lino ? S::SheetLino : l.floor == FloorKind::Concrete ? S::Pavement : S::Stone;
    inner(zi, s.z1, l.wall, laid, l.floorA, s.ceil);
    inner(s.z1 + .15f, s.z2, Vec3(.46f, .45f, .41f), S::Pavement, Vec3(.26f, .25f, .24f), s.ceil);
    p.floor(S::Stone, -w + .01f, w - .01f, .0f, zi, .02f, ink::stone * .8f);
    // The partition, open at the way through.
    const float d0 = s.backDoor - .65f, d1 = s.backDoor + .65f, zp = s.z1 + .15f;
    p.slab(S::Plaster, -in, d0, 0, s.ceil, s.z1, zp, l.wall, Front | Back | Right);
    p.slab(S::Plaster, d1, in, 0, s.ceil, s.z1, zp, l.wall, Front | Back | Left);
    p.slab(S::Plaster, d0, d1, 2.30f, s.ceil, s.z1, zp, l.wall, Front | Back | Under);
    p.floor(laid, d0, d1, s.z1, zp, .02f, l.floorA * .7f);
    p.face(p.of(S::Plaster), -in, in, 0, s.ceil, s.z2, Vec3(.46f, .45f, .41f), -1);

    // ... and the same to walk into.
    for (float k : { -1.0f, 1.0f }) p.solid(k > 0 ? in : -w, k > 0 ? w : -in, 0, h - .02f, 0, D, Surface::Stone);
    p.solid(-in, in, 0, h - .02f, s.z2, D, Surface::Stone);
    p.solid(-in, d0, 0, s.ceil, s.z1, zp, Surface::Wood);
    p.solid(d1, in, 0, s.ceil, s.z1, zp, Surface::Wood);
    p.solid(d0, d1, 2.30f, s.ceil, s.z1, zp, Surface::Wood);
    p.solid(-in, in, s.ceil, s.ceil + .3f, zi, s.z2, Surface::Stone);
    p.solid(-in, in, 2.42f, h - .02f, s.zf, zi, Surface::Stone);
    p.solid(-in, sp[0].x1 + kPost, 0, 2.42f, s.zf, zi, Surface::Glass);
    p.solid(sp[1].x0 - kPost, in, 0, 2.42f, s.zf, zi, Surface::Glass);
}

void buildFront(Shop& s) {
    const Look& l = s.look;
    Pen p = s.frontPen();
    SimpleMeshData& wood = p.of(S::Wood);
    const float zf = s.zf, zi = zf + kThick, w = .5f * s.W;
    Span sp[2];
    spans(s, sp);
    // Pilasters on the house's piers, with a foot and a cap.
    for (float k : { -1.0f, 1.0f }) {
        const float c = k * (w - .5f * kPier);
        p.slab(wood, c - .13f, c + .13f, .0f, kHead, zf - .035f, zf, l.frame * 1.15f, Standing);
        p.slab(wood, c - .155f, c + .155f, .0f, .26f, zf - .055f, zf, l.frame, Standing);
        p.slab(wood, c - .155f, c + .155f, kHead - .12f, kHead, zf - .055f, zf, l.frame, Whole);
    }
    const float bar = kDoorHigh + .06f;
    for (int i = 0; i < 2; ++i) {
        const Span q = sp[i];
        const float len = q.x1 - q.x0;
        if (len < .1f) continue;
        // Mullions: a big sheet has none, a paned window has many.
        const int panes = l.glazing == Glazing::Paned ? std::max(2, (int)(len / .62f)) : l.glazing == Glazing::Wide ? std::max(1, (int)(len / 2.6f)) : std::max(1, (int)(len / 1.7f));
        for (int k = 0; k <= panes; ++k) {
            const float x = clampf(q.x0 + len * (float)k / (float)panes, q.x0 + .03f, q.x1 - .03f), t = k == 0 || k == panes ? .03f : .02f;
            p.slab(wood, x - t, x + t, l.sill, kHead, zf + .01f, zi, l.frame, Left | Right | Front | Back);
        }
        p.slab(wood, q.x0, q.x1, l.sill, l.sill + .07f, zf - .03f, zi, l.frame, Whole);
        p.slab(wood, q.x0, q.x1, bar, bar + .06f, zf - .01f, zi, l.frame, Whole);
        p.slab(wood, q.x0, q.x1, kHead - .06f, kHead, zf, zi, l.frame, Whole);
        if (l.glazing == Glazing::Paned) p.slab(wood, q.x0, q.x1, 1.62f, 1.65f, zf + .02f, zi - .02f, l.frame, Whole);
        if (l.glazing == Glazing::Half) {                     // painted dark up to the chest, a line of gold on it
            p.face(p.of(S::Plaster), q.x0 + .05f, q.x1 - .05f, l.sill + .07f, 1.62f, zf + .05f, l.board * .5f + Vec3(.01f, .01f, .01f), -1);
            p.face(p.of(S::Plaster), q.x0 + .05f, q.x1 - .05f, l.sill + .07f, 1.62f, zf + .06f, l.board * .5f + Vec3(.01f, .01f, .01f), 1);
            p.face(p.of(S::Plaster), q.x0 + .12f, q.x1 - .12f, 1.53f, 1.55f, zf + .044f, l.letters, -1);
        }
        const int n = std::max(1, (int)(len / 1.1f));         // panels under the sill
        for (int k = 0; k < n; ++k) p.slab(wood, q.x0 + len * ((float)k + .1f) / (float)n, q.x0 + len * ((float)k + .9f) / (float)n, .12f, l.sill - .10f, zf - .02f, zf, l.frame * 1.4f + Vec3(.012f, .012f, .012f), OnWall | Back);
    }
    // The line on the glass goes on the wider side.
    const Span q = sp[1].x1 - sp[1].x0 > sp[0].x1 - sp[0].x0 ? sp[1] : sp[0];
    if (l.pane && q.x1 - q.x0 > 1.2f) {
        const float y = l.glazing == Glazing::Half ? 1.30f : 2.22f;
        const float high = std::min(.17f, (q.x1 - q.x0) * .84f / textWidth(l.pane, 1.0f));
        p.text(p.of(S::Plaster), l.pane, .5f * (q.x0 + q.x1), y, zf + .035f, high, l.letters.x + l.letters.y + l.letters.z > .8f ? l.letters : ink::cream, { .16f }, -1);
    }
    // The doorway: posts, a pane over it with the number, the leaf held open inside.
    for (float k : { -1.0f, 1.0f }) {
        const float a = s.door + k * kDoorHalf, b = a + k * kPost;
        p.slab(wood, std::min(a, b), std::max(a, b), 0, kHead, zf - .02f, zi + .02f, l.frame * 1.2f, Left | Right | Front | Back);
    }
    p.slab(wood, s.door - kDoorHalf, s.door + kDoorHalf, kDoorHigh, bar + .06f, zf, zi, l.frame * 1.2f, Whole);
    char number[8];
    std::snprintf(number, sizeof number, "%d", 100 + (int)std::fabs(s.lot.at.z0) * 2 + (s.lot.out.x > 0 ? 1 : 0));
    p.text(p.of(S::Plaster), number, s.door, .5f * (bar + kHead) + .03f, zf + .05f, .17f, ink::brass, { .2f }, -1);
    const float hinge = s.door - s.a * (kDoorHalf - .02f), z1 = zi + 2 * kDoorHalf - .10f, x0 = std::min(hinge, hinge - s.a * .06f), x1 = x0 + .06f;
    const Vec3 leaf = l.frame * 1.3f;
    p.slab(wood, x0, x1, .02f, .32f, zi, z1, leaf, Whole);
    p.slab(wood, x0, x1, 2.18f, 2.30f, zi, z1, leaf, Whole);
    p.slab(wood, x0, x1, .32f, 2.18f, zi, zi + .10f, leaf, Whole);
    p.slab(wood, x0, x1, .32f, 2.18f, z1 - .10f, z1, leaf, Whole);
    p.pipe(S::Bronze, Vec3(hinge + s.a * .05f, .95f, z1 - .16f), Vec3(hinge + s.a * .05f, 1.25f, z1 - .16f), .013f, ink::brass, 5);
    p.solid(x0, x1, 0, 2.3f, zi, z1, Surface::Glass);
    // "OPEN", in neon, in the narrower window.
    const Span o = q.x0 == sp[0].x0 ? sp[1] : sp[0];
    if (o.x1 - o.x0 > .9f) {
        const float x = .5f * (o.x0 + o.x1);
        p.slab(S::Enamel, x - .34f, x + .34f, 1.86f, 2.12f, zf + .06f, zf + .08f, ink::black, Whole);
        p.text(p.of(S::Plaster), "OPEN", x, 1.99f, zf + .055f, .15f, ink::red, { .2f }, -1);
        p.text(p.glow(), "OPEN", x, 1.99f, zf + .045f, .15f, ink::neonRed, { .1f }, -1);
    }
    sign(s, p);
    if (l.awning != Awning::None) awning(s, p);
    // The emblem hangs clear of the awning, by the pier away from the door.
    const float ex = (s.door > 0 ? -1.0f : 1.0f) * (w - .30f), ey = l.awning == Awning::None ? 2.98f : 3.30f, ez = -.72f;
    p.pipe(S::Enamel, Vec3(ex, ey + .46f, s.zf), Vec3(ex, ey + .46f, ez - .30f), .018f, ink::black, 5);
    p.pipe(S::Enamel, Vec3(ex, ey + .75f, s.zf), Vec3(ex, ey + .47f, ez), .010f, ink::black, 4);
    for (float d : { -.2f, .2f }) p.pipe(S::Enamel, Vec3(ex, ey + .30f, ez + d), Vec3(ex, ey + .46f, ez + d), .006f, ink::black, 3);
    emblem(s, p.in(ex, ey, ez, 1));
}

} // namespace nyshop
} // namespace pm
