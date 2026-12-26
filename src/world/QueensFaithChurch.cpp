// QueensFaithChurch.cpp - the parish church of the third borough: red brick and pale
// stone, a bell tower at one corner, a nave between two aisles, a chapel, a gallery
// with an organ that a stair in the tower goes up to, and a garden with a parish house.
//
// Lengths into the building are depths from the pavement (-z). Its floor is .45 up.
#include "QueensRepairKit.h"

namespace pm { namespace queenspart {
using namespace works;
namespace {
const Coat kBrickOut{ K::Brick, Vec3(.40f, .175f, .125f) }, kStoneOut{ K::Stone, Vec3(.60f, .55f, .46f) }, kLimewash{
    K::Plaster, Vec3(.60f, .56f, .47f) }, kSlates{ K::Metal, Vec3(.13f, .145f, .17f) },
           kCeiling{ K::Wood, Vec3(.22f, .135f, .08f) };
const Vec3 kCopper(.24f, .43f, .35f), kGold(.62f, .43f, .10f), kPew(.25f, .145f, .075f);
const float kFloor = .45f, kNave = 6.0f, kAisle = 10.0f, kEaves = 13.0f, kRise = 5.5f, kLoft = 4.15f, kTowerX = 13.5f, kTowerZ = -8.5f,
    kBelfry = 19.5f, kSpire = 27.2f;
const float kBays[6] = { 8.25f, 12.75f, 17.25f, 21.75f, 26.25f, 30.75f };

Hand axis(Sheets& s) {
    const Lot l = site(Site::Church);
    return Hand(s, Frame::facing(Vec3(l.at.x0, 0, .5f * (l.at.z0 + l.at.z1) - 12.0f), l.out));
}
// Glass in every tall window of a wall that flank() has made: the same ways, by depth.
void glaze(const Pen& p, float side, float x, const std::vector<Way>& ways, uint32_t seed) {
    Pen q = beside(p, side, x);
    for (Way w : ways) {
        if (w.y0 < kFloor + .6f || w.open) continue;
        if (side < 0) { const float a = w.a; w.a = -w.b; w.b = -a; }
        stained(q, w, -.28f, -1, seed++);
        // The mullion and the stone about the opening.
        q.slab(K::Stone, .5f * (w.a + w.b) - .05f, .5f * (w.a + w.b) + .05f, w.y0, w.y1 - .1f, -.24f, -.12f, kStoneOut.col, fSides & ~fB);
        q.slab(K::Stone, w.a - .16f, w.b + .16f, w.y0 - .18f, w.y0, 0, .12f, kStoneOut.col);
        for (float e : { w.a - .14f, w.b }) q.slab(K::Stone, e, e + .14f, w.y0, w.y1 - w.arch, 0, .05f, kStoneOut.col, fR | fL | fF);
    }
}
void candle(Pen& p, float x, float y, float z, float h) {
    p.pipe(p.of(K::Moulded), Vec3(x, y, z), Vec3(x, y + h, z), .022f, .020f, ink::cream, 5);
    nymesh::lathe(p.glow(), p.at(Vec3(x, y + h, z)), { { .004f, 0 }, { .018f, .03f }, { 0, .09f } }, Vec3(1, .72f, .30f), 4);
}
// Tiers of small lights in coloured glasses.
void votives(Hand h, float x, float z, int quarters, uint32_t seed) {
    Hand q = h.in(x, kFloor, z, quarters);
    for (int k = 0; k < 3; ++k) {
        const float y = .72f + .14f * (float)k, d = .30f - .2f * (float)k;
        q.kit.slab(K::Ironwork, -.7f, .7f, y - .03f, y, d - .1f, d + .1f, ink::iron, fAll);
        for (int i = 0; i < 9; ++i) {
            const float a = -.6f + .15f * (float)i;
            q.bits.turnedOn(K::Enamel, a, y, d, { { .035f, 0 }, { .04f, .07f } }, rnd(seed) < .5f ? ink::red * .8f : ink::blue, 6);
            if (rnd(seed) < .7f) nymesh::ball(q.bits.glow(), q.at(a, y + .08f, d), Vec3(.018f, .035f, .018f), Vec3(1, .66f, .25f), 3, 4);
        }
    }
    for (float a : { -.65f, .65f }) q.kit.pipe(K::Ironwork, Vec3(a, 0, .1f), Vec3(a, 1.0f, .1f), .02f, ink::iron, 4);
    q.solid(-.7f, .7f, 0, 1.0f, -.2f, .42f, Surface::Metal);
}
void figure(Pen& p, float x, float y, float z, float h, const Vec3& robe) {
    // A saint as a plaster saint is: robe, folded hands, bowed head, a ring of light.
    p.turnedOn(K::Plaster, x, y, z, { { .20f * h, 0 }, { .15f * h, .12f * h }, { .12f * h, .48f * h }, { .15f * h, .74f * h }, { .05f * h,
                .84f * h } }, robe, 9);
    p.ball(K::Plaster, x, y + .91f * h, z + .02f * h, .062f * h, .078f * h, .066f * h, Vec3(.56f, .46f, .38f), 5, 8);
    p.turnedOn(K::Plaster, x, y + .80f * h, z - .01f * h, { { .10f * h, 0 }, { .085f * h, .12f * h }, { 0, .21f * h } }, robe * .85f, 8);
    p.ball(K::Plaster, x, y + .62f * h, z + .13f * h, .05f * h, .07f * h, .045f * h, Vec3(.56f, .46f, .38f), 4, 6);
    p.disc(p.of(K::GoldLeaf), Vec3(x, y + .94f * h, z - .10f * h), Vec3(0, 0, 1), .13f * h, kGold, 12);
}

// ---- the shell ----------------------------------------------------------------
void shell(Hand& h) {
    Pen& p = h.bulk;
    // The west front: a gable over the nave, half gables over the aisles.
    wallAt(p, -kNave, kNave, 0, kEaves, -5.5f, -5, { { -1.5f, 1.5f, kFloor, 5.2f, 2.2f, 2 } }, kBrickOut, kLimewash, Surface::Stone, true, fR | fL);
    gableEnd(p, -kNave, kNave, kEaves, kRise, -5.5f, -5, kBrickOut, kLimewash);
    for (float s : { -1.0f, 1.0f }) {
        const float a = s > 0 ? kNave : -kAisle, b = s > 0 ? kAisle : -kNave;
        wallAt(p, a, b, 0, 7, -5.5f, -5, { { .5f * (a + b) - .7f, .5f * (a + b) + .7f, 2.4f, 5.9f, 1.1f, 2 } }, kBrickOut, kLimewash,
            Surface::Stone, true, 0);
        stained(p, { .5f * (a + b) - .7f, .5f * (a + b) + .7f, 2.4f, 5.9f }, -5.25f, -1, 5);
        wallAt(p, a, b, 0, 7, -33.5f, -33, {}, kLimewash, kBrickOut);
        for (float z : { -5.0f, -5.5f, -33.0f, -33.5f }) {
            const bool west = z > -20, out = z == -5.0f || z == -33.5f;
            nymesh::tri(p.of(out ? K::Brick : K::Plaster), p.f.z * (west == out ? 1.0f : -1.0f), p.at(Vec3(s * kAisle, 7, z)),
                p.at(Vec3(s * kNave, 7, z)), p.at(Vec3(s * kNave, 8.75f, z)), out ? kBrickOut.col : kLimewash.col);
        }
        // Aisle walls. On the right the tower takes the first bay, a chapel the fourth and fifth.
        std::vector<Way> low;
        if (s > 0) low = { { 5.75f, 6.85f, kLoft, 6.35f, 0, 0, true }, { 7.9f, 9.1f, kFloor, 2.75f } };
        for (int i = s > 0 ? 1 : 0; i < 6; ++i) {
            if (s > 0 && (i == 3 || i == 4)) low.push_back({ kBays[i] - 1.5f, kBays[i] + 1.5f, kFloor, 5.4f, 1.9f, 2 });
            else low.push_back({ kBays[i] - .85f, kBays[i] + .85f, 2.1f, 6.1f, 1.3f, 2 });
        }
        flank(p, s, s * kAisle, 5, 33.5f, 0, 7, .5f, low, kBrickOut, kLimewash, Surface::Stone, true, 0);
        glaze(p, s, s * kAisle, low, s > 0 ? 20u : 40u);
        // The arcade between nave and aisle, windows over it.
        std::vector<Way> arch, high, choir;
        for (float d : kBays) { arch.push_back({ d - 1.8f, d + 1.8f, kFloor, 6.6f, 2.0f, 2 });
            high.push_back({ d - .9f, d + .9f, 9.5f, 12.4f, 1.0f, 2 }); }
        flank(p, s, s * kNave, 5.5f, 33.1f, kFloor, 8.75f, .7f, arch, kLimewash, kLimewash, Surface::Stone, true, 0);
        flank(p, s, s * kNave, 5, 33.5f, 8.75f, kEaves, .7f, high, kBrickOut, kLimewash, Surface::Stone, false, 0);
        h.solid(s * 5.65f - .35f, s * 5.65f + .35f, 8.75f, kEaves, -33.5f, -5);
        glaze(p, s, s * kNave, high, s > 0 ? 60u : 80u);
        for (float d : { 36.2f, 39.8f }) choir.push_back({ d - .8f, d + .8f, 4.6f, 11.4f, 1.5f, 2 });
        flank(p, s, s * kNave, 33.5f, 43, 0, kEaves, .5f, choir, kBrickOut, kLimewash, Surface::Stone, true, fR | fL);
        glaze(p, s, s * kNave, choir, s > 0 ? 90u : 95u);
        slope(p, s * (kAisle + .4f), 6.82f, s * kNave, 8.75f, -33.7f, -4.8f, .16f, kSlates, kCeiling);
        h.solid(s > 0 ? kNave : -kAisle, s > 0 ? kAisle : -kNave, 7.2f, 8.2f, -33.5f, -5);
        // Columns where the arches come down.
        for (int i = 0; i <= 6; ++i) {
            const float z = -6.0f - 4.5f * (float)i + (i == 0 ? .25f : i == 6 ? .3f : 0.0f);
            h.trim.turnedOn(K::Stone, s * 5.65f, kFloor, z, { { .78f, 0 }, { .78f, .22f }, { .62f, .36f }, { .60f, 3.55f }, { .66f, 3.62f },
                    { .80f, 4.05f }, { .80f, 4.2f } }, Vec3(.50f, .47f, .41f), 14);
            h.trim.slab(K::Wood, s * 5.27f - .13f, s * 5.27f + .13f, 8.6f, kEaves, z - .12f, z + .12f, kCeiling.col, fSides);
        }
        // Buttresses, stepped, between the windows.
        for (int i = 0; i < 7; ++i) {
            const float d = 6.0f + 4.5f * (float)i;
            if (s > 0 && (i < 2 || (i > 2 && i < 6))) continue;
            Pen q = beside(p, s, s * kAisle).in(s * d, 0, 0);
            q.slab(K::Brick, -.32f, .32f, 0, 3.4f, 0, 1.0f, kBrickOut.col, fSides & ~fB);
            q.sheet(q.of(K::Stone), Vec3(0, 1, 1), Vec3(-.36f, 3.4f, 1.05f), Vec3(.36f, 3.4f, 1.05f), Vec3(.36f, 4.1f, .5f),
                Vec3(-.36f, 4.1f, .5f), kStoneOut.col);
            q.slab(K::Brick, -.32f, .32f, 3.4f, 5.7f, 0, .5f, kBrickOut.col, fSides & ~fB);
            q.sheet(q.of(K::Stone), Vec3(0, 1, 1), Vec3(-.36f, 5.7f, .55f), Vec3(.36f, 5.7f, .55f), Vec3(.36f, 6.5f, 0), Vec3(-.36f, 6.5f, 0),
                kStoneOut.col);
            q.solid(-.32f, .32f, 0, 3.6f, 0, 1.0f);
        }
    }
    // Between nave and chancel, and the east wall with its great window.
    wallAt(p, -kNave, kNave, kFloor, kEaves, -33.7f, -33.1f, { { -4.3f, 4.3f, kFloor, 11.6f, 4.2f, 2 } }, kLimewash, kLimewash, Surface::Stone,
        true, 0);
    gableEnd(p, -kNave, kNave, kEaves, kRise, -33.7f, -33.1f, kLimewash, kLimewash);
    const Way east{ -2.7f, 2.7f, 4.6f, 11.8f, 3.0f, 2 };
    wallAt(p, -kNave, kNave, 0, kEaves, -43, -42.5f, { east }, kLimewash, kBrickOut);
    gableEnd(p, -kNave, kNave, kEaves, kRise, -43, -42.5f, kLimewash, kBrickOut);
    stained(p, east, -42.75f, 1, 7);
    pitched(p, -kNave, kNave, -43, -5, kEaves, kRise, .35f, kSlates, kCeiling);
    for (float z = -9.0f; z > -42; z -= 4.5f) {                   // roof trusses: a tie, two braces, a king post
        const float y = kEaves - .2f;
        h.trim.slab(K::Wood, -5.4f, 5.4f, y, y + .28f, z - .13f, z + .13f, kCeiling.col * 1.2f, fAll & ~(fR | fL));
        h.trim.slab(K::Wood, -.11f, .11f, y + .28f, y + kRise - .1f, z - .11f, z + .11f, kCeiling.col * 1.2f, fSides);
        for (float s : { -1.0f, 1.0f }) h.trim.pipe(K::Wood, Vec3(s * 3.3f, y + .2f, z), Vec3(s * .1f, y + 2.6f, z), .10f, kCeiling.col * 1.2f, 4);
    }
    // Floors: tiles in the nave, stone in the choir.
    h.solid(-9.5f, 9.5f, 0, kFloor, -33.1f, -5.5f);
    chequer(h.trim, K::Stone, -9.5f, 9.5f, -33.1f, -5.5f, kFloor, .95f, Vec3(.46f, .42f, .35f), Vec3(.24f, .15f, .12f));
    stepsIn(h, h.trim, -5.5f, 5.5f, -32.4f, kFloor, .15f, .35f, 3, K::Stone, kStoneOut.col * .9f);
    h.solid(-5.5f, 5.5f, 0, .9f, -42.5f, -33.4f);
    chequer(h.trim, K::Stone, -5.5f, 5.5f, -42.5f, -33.45f, .905f, 1.1f, Vec3(.52f, .49f, .43f), Vec3(.30f, .31f, .28f));
    // The great door: three orders of stone, one in front of the other, steps up to it.
    for (int i = 0; i < 3; ++i) {
        const float w = 1.62f + .30f * (float)i, z = -5.0f + .30f * (float)i;
        wallAt(h.trim, -3.0f + .02f * (float)i, 3.0f - .02f * (float)i, kFloor, 6.4f, z, z + .30f, { { -w, w, kFloor, 5.3f + .25f * (float)i,
                    2.2f + .1f * (float)i, 2 } }, kStoneOut, kStoneOut, Surface::Stone, i == 0);
        for (float s : { -1.0f, 1.0f }) h.trim.turnedOn(K::Stone, s * (w + .10f), kFloor, z + .36f, { { .13f, 0 }, { .08f, .12f }, { .08f, 2.4f },
                { .14f, 2.65f } }, kStoneOut.col * .85f, 7);
    }
    gableEnd(h.trim, -3.0f, 3.0f, 6.4f, 1.9f, -5.0f, -4.1f, kStoneOut, kStoneOut);
    for (float s : { -1.0f, 1.0f }) h.trim.sheet(h.trim.of(K::Stone), Vec3(s * .6f, 1, 0), Vec3(s * 3.05f, 6.4f, -5),
        Vec3(s * 3.05f, 6.4f, -4.05f), Vec3(0, 8.35f, -4.05f), Vec3(0, 8.35f, -5), kStoneOut.col * .8f);
    figure(h.trim, 0, 6.55f, -4.0f, 1.3f, Vec3(.55f, .50f, .42f));
    stepsIn(h, h.trim, -3.6f, 3.6f, -2.2f, 0, .15f, .36f, 3, K::Granite, kGranite);
    h.solid(-3.6f, 3.6f, 0, kFloor, -5.0f, -3.2f);
    h.trim.floor(K::Granite, -3.6f, 3.6f, -5.0f, -3.27f, kFloor + .005f, kGranite);
    for (float s : { -1.0f, 1.0f }) {
        // the leaves, folded back
        h.trim.slab(K::Wood, s * 1.44f - .05f, s * 1.44f + .05f, kFloor, 4.1f, -7.0f, -5.5f, Vec3(.30f, .07f, .05f), fAll);
        for (float y : { 1.2f, 2.4f, 3.6f }) h.trim.slab(K::Ironwork, s * 1.44f - .065f, s * 1.44f + .065f, y, y + .09f, -6.8f, -5.5f, ink::iron,
            fAll);
        h.trim.pipe(K::Ironwork, Vec3(s * 3.3f, kFloor, -3.3f), Vec3(s * 3.3f, 1.4f, -3.3f), .03f, ink::iron, 5);
        h.trim.pipe(K::Ironwork, Vec3(s * 3.3f, 1.4f, -3.3f), Vec3(s * 3.3f, .95f, -2.2f), .03f, ink::iron, 5);
    }
    // The rose: a wheel of stone over dark glass outside, a wheel of light within.
    const Vec3 c(0, 10.7f, -5);
    p.disc(p.of(K::Stone), c + Vec3(0, 0, .03f), Vec3(0, 0, 1), 2.3f, kStoneOut.col, 28);
    p.disc(p.of(K::Metal), c + Vec3(0, 0, .06f), Vec3(0, 0, 1), 1.95f, Vec3(.05f, .06f, .10f), 28);
    p.disc(p.of(K::SignBoard), c + Vec3(0, 0, -.53f), Vec3(0, 0, -1), 2.1f, ink::black, 28);
    static const Vec3 petals[4] = { { .60f, .08f, .05f }, { .07f, .16f, .55f }, { .66f, .44f, .08f }, { .05f, .30f, .24f } };
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12.0f, e = TWO_PI * (float)(i + 1) / 12.0f, g = .045f;
        auto on = [&](float t, float r, float z) { return c + Vec3(r * std::sin(t), r * std::cos(t), z); };
        p.sheet(p.glow(), Vec3(0, 0, -1), on(a + g, .55f, -.55f), on(e - g, .55f, -.55f), on(e - g * .5f, 1.2f, -.55f),
            on(a + g * .5f, 1.2f, -.55f), petals[i % 2 + 1]);
        p.sheet(p.glow(), Vec3(0, 0, -1), on(a + g, 1.28f, -.55f), on(e - g, 1.28f, -.55f), on(e - g, 1.92f, -.55f), on(a + g, 1.92f, -.55f),
            petals[(i % 3) ? 0 : 3]);
        p.pipe(K::Stone, on(a, .5f, .08f), on(a, 1.95f, .08f), .06f, kStoneOut.col, 4);
        p.pipe(K::Stone, on(a, 1.45f, .08f), on(e, 1.45f, .08f), .05f, kStoneOut.col, 4);
    }
    p.disc(p.glow(), c + Vec3(0, 0, -.55f), Vec3(0, 0, -1), .48f, petals[2], 12);
    p.disc(p.of(K::Stone), c + Vec3(0, 0, .12f), Vec3(0, 0, 1), .5f, kStoneOut.col, 12);
    // Bands of stone, the cross on the gable.
    for (float s : { -1.0f, 1.0f }) h.trim.slab(K::Stone, s > 0 ? 3.0f : -kAisle, s > 0 ? kAisle : -3.0f, 1.05f, 1.27f, -5, -4.92f, kStoneOut.col,
        fStand & ~fB);
    p.slab(K::Stone, -kNave - .1f, kNave + .1f, kEaves - .32f, kEaves, -5, -4.86f, kStoneOut.col, fAll & ~fB);
    p.slab(K::Stone, -.09f, .09f, kEaves + kRise + .2f, kEaves + kRise + 2.0f, -5.2f, -5.02f, kStoneOut.col);
    p.slab(K::Stone, -.55f, .55f, kEaves + kRise + 1.25f, kEaves + kRise + 1.43f, -5.2f, -5.02f, kStoneOut.col, fAll);
    letters(h.trim, "CHURCH OF THE GOOD HARBOUR", 0, 8.62f, -4.90f, .30f, 5.6f, ink::brass, .2f);
}

// ---- the tower ----------------------------------------------------------------
void tower(Hand& h) {
    Pen& p = h.bulk;
    const float x0 = kAisle, x1 = 17, d0 = 5, d1 = 12;
    const Way slit{ kTowerX - .35f, kTowerX + .35f, 9, 12.2f, .6f, 2 }, side{ 8.15f, 8.85f, 9, 12.2f, .6f, 2 };
    wallAt(p, x0, x1, 0, 7.2f, -d0 - .6f, -d0, { { kTowerX - .5f, kTowerX + .5f, 2.2f, 5.4f, .8f, 2 } }, kBrickOut, kLimewash, Surface::Stone,
        true, fL);
    stained(p, { kTowerX - .5f, kTowerX + .5f, 2.2f, 5.4f }, -d0 - .3f, -1, 11);
    wallAt(p, x0, x1, 0, 7.2f, -d1, -d1 + .6f, {}, kLimewash, kBrickOut, Surface::Stone, true, fL);
    flank(p, 1, x1, d0 + .6f, d1 - .6f, 0, 7.2f, .6f, {}, kBrickOut, kLimewash, Surface::Stone, true, 0);
    for (float z : { -d0, -d1 + .6f }) p.slab(K::Brick, x1 - .6f, x1, 0, 7.2f, z - .6f, z, kBrickOut.col, fR);
    h.solid(x0, x1, 7.2f, kSpire, -d1, -d0);
    p.floor(K::Wood, x0, x1 - .6f, -d1 + .6f, -d0 - .6f, 7.2f, kCeiling.col, true);
    // Four faces up to the bells: narrow windows, then a pair of open arches a side.
    for (int k = 0; k < 4; ++k) {
        Pen q = p.in(kTowerX, 0, kTowerZ, k);
        wallAt(q, -3.5f, 3.5f, 7.2f, kBelfry, 2.9f, 3.5f, { { -.35f, .35f, 9, 12.2f, .6f, 2 } }, kBrickOut, kBrickOut, Surface::Stone, false, 0);
        q.face(q.of(K::Metal), -.35f, .35f, 9, 12.2f, 3.1f, kPane);
        wallAt(q, -3.5f, 3.5f, kBelfry, kSpire, 2.9f, 3.5f, { { -2.35f, -.45f, kBelfry + 1.1f, kSpire - 1.2f, 1.6f, 2 }, { .45f, 2.35f,
                    kBelfry + 1.1f, kSpire - 1.2f, 1.6f, 2 } }, kBrickOut, kBrickOut, Surface::Stone, false, 0);
        for (float y : { 1.05f, 7.2f, 14.6f, kBelfry, kSpire - .3f }) q.slab(K::Stone, -3.62f, 3.62f, y, y + .32f, 3.5f, 3.62f, kStoneOut.col,
            fAll & ~fB);
        for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 7; ++i) q.slab(K::Stone, s > 0 ? 2.75f : -3.5f, s > 0 ? 3.5f : -2.75f,
            1.9f + 3.4f * (float)i, 2.6f + 3.4f * (float)i, 3.5f, 3.56f, kStoneOut.col, fAll & ~fB);
        q.turnedOn(K::Stone, 3.2f, kSpire, 3.2f, { { .42f, 0 }, { .42f, 1.1f }, { .5f, 1.2f }, { .30f, 1.5f }, { 0, 3.4f } }, kStoneOut.col, 6);
        // A clock on each face of the third stage.
        nyshop::clock(q, 0, 17.1f, 3.5f, 1.15f);
        q.disc(q.of(K::Stone), Vec3(0, 17.1f, 3.508f), Vec3(0, 0, 1), 1.35f, kStoneOut.col, 20);
    }
    p.floor(K::Wood, 10.6f, 16.4f, -11.4f, -5.6f, kBelfry + .2f, kCeiling.col);
    p.floor(K::Wood, 10.6f, 16.4f, -11.4f, -5.6f, kSpire - .1f, kCeiling.col, true);
    p.turnedOn(K::Metal, kTowerX, kSpire + .02f, kTowerZ, { { 4.1f, 0 }, { 3.9f, .15f }, { 2.6f, 2.0f }, { 1.45f, 7.4f }, { .10f, 15.2f }, { 0,
                15.2f } }, kCopper, 8);
    p.turnedOn(K::Metal, kTowerX, kSpire + 15.1f, kTowerZ, { { .07f, 0 }, { .07f, .5f }, { .26f, .75f }, { .07f, 1.0f }, { .05f, 3.0f }, { 0,
                3.0f } }, kGold, 7);
    // The stair to the gallery: up along the far wall, a landing, back.
    Pen& t = h.kit;
    h.solid(x0, x1 - .6f, 0, kFloor, -d1 + .6f, -d0 - .6f);
    t.floor(K::Granite, x0, x1 - .6f, -d1 + .6f, -d0 - .6f, kFloor, kGranite);
    const float rise = (kLoft - kFloor) / 22.0f, mid = kFloor + 11 * rise;
    stepsIn(h, t, 14.8f, 16.4f, -6.8f, kFloor, rise, .30f, 11, K::Varnished, kPew * 1.4f, kFloor);
    t.slab(K::Varnished, 13.1f, 16.4f, mid - .2f, mid, -11.4f, -10.1f, kPew * 1.4f, fAll);
    h.solid(13.1f, 16.4f, mid - .2f, mid, -11.4f, -10.1f, Surface::Wood);
    Hand back = h.in(0, 0, 0, 2);
    Pen b = t.in(0, 0, 0, 2);
    stepsIn(back, b, -14.7f, -13.1f, 10.1f, mid, rise, .30f, 11, K::Varnished, kPew * 1.4f, mid - .2f);
    b.floor(K::Varnished, -14.7f, -13.1f, 6.8f, 10.1f, mid - .2f, kPew, true);
    t.slab(K::Varnished, x0, 14.7f, kLoft - .22f, kLoft, -6.8f, -5.6f, kPew * 1.4f, fAll);
    h.solid(x0, 14.7f, kLoft - .22f, kLoft, -6.8f, -5.6f, Surface::Wood);
    t.slab(K::Varnished, 14.72f, 14.80f, mid, kLoft + .95f, -10.1f, -5.6f, kPew, fAll);
    h.solid(14.72f, 14.80f, mid, kLoft + .95f, -10.1f, -5.6f, Surface::Wood);
    t.slab(K::Varnished, x0, 13.05f, kLoft, kLoft + 1, -6.85f, -6.76f, kPew, fAll);
    h.solid(x0, 13.05f, kLoft, kLoft + 1, -6.86f, -6.76f, Surface::Wood);
    for (int i = 0; i < 4; ++i) {
        t.pipe(K::SignBoard, Vec3(10.9f + .5f * (float)i, 7.2f, -10.6f), Vec3(10.9f + .5f * (float)i, 1.5f + .2f * (float)i, -10.6f), .018f, ink::cream,
            4); t.pipe(K::Plaster, Vec3(10.9f + .5f * (float)i, 1.6f + .2f * (float)i, -10.6f), Vec3(10.9f + .5f * (float)i, 2.3f + .2f * (float)i,
            -10.6f), .035f, ink::red, 5); }
    h.room(x0, x1 - .6f, kFloor, 7.2f, -11.4f, -5.6f, "Bell tower", .16f, .7f);
    h.lamp(12.4f, 6.6f, -8.6f, kWarm, 70, 9);
    nymesh::ball(t.glow(), h.at(12.4f, 6.8f, -8.6f), Vec3(.12f, .14f, .12f), kWarm, 4, 7);
    h.look(11.3f, kFloor, -9.9f, "Bell ropes: PLEASE DO NOT PULL");
}

// ---- what is in it --------------------------------------------------------------
void inside(Hand& h) {
    Pen &k = h.kit, &t = h.trim;
    h.room(-9.5f, 9.5f, kFloor, 13, -33.1f, -5.5f, "Church of the Good Harbour", .30f, .55f);
    h.room(-5.5f, 5.5f, .9f, 13, -42.5f, -33.1f, "Chancel", .32f, .55f);
    // Benches, two blocks of them, with a middle aisle wide enough for a wedding.
    for (int i = 0; i < 14; ++i) for (float s : { -1.0f, 1.0f }) {
        const float z = -13.2f - 1.28f * (float)i, a = s > 0 ? 1.0f : -4.7f, b = s > 0 ? 4.7f : -1.0f;
        k.slab(K::Varnished, a, b, kFloor + .40f, kFloor + .45f, z - .22f, z + .22f, kPew, fAll);
        k.sheet(k.of(K::Wood), Vec3(0, .1f, 1), Vec3(a, kFloor + .1f, z + .24f), Vec3(b, kFloor + .1f, z + .24f), Vec3(b, kFloor + .92f, z + .32f),
            Vec3(a, kFloor + .92f, z + .32f), kPew * 1.1f, true);
        k.slab(K::Varnished, a, b, kFloor + .92f, kFloor + .97f, z + .22f, z + .36f, kPew * .8f, fAll);
        for (float e : { a, b - .06f }) k.slab(K::Varnished, e, e + .06f, kFloor, kFloor + 1.0f, z - .26f, z + .34f, kPew * .85f);
        for (int j = 0; j < 4; ++j) if ((i * 7 + j * 3) % 5 < 3) h.bits.slab(K::Plaster, a + .5f + .8f * (float)j, a + .68f + .8f * (float)j,
            kFloor + .45f, kFloor + .49f, z - .1f, z + .13f, (i + j) & 1 ? ink::wine : ink::blue * .4f);
        h.solid(a, b, kFloor, kFloor + .95f, z - .1f, z + .34f, Surface::Wood);
        if (i % 5 == 2) h.seat(s * 2.6f, kFloor, z - .45f, 0, -1, "Sit in a pew");
    }
    t.floor(K::Plaster, -.62f, .62f, -32.3f, -7.4f, kFloor + .012f, Vec3(.38f, .05f, .05f));
    // The font by the door, a rack of leaflets.
    t.turnedOn(K::Stone, -3.6f, kFloor, -11.4f, { { .52f, 0 }, { .52f, .14f }, { .20f, .28f }, { .18f, .75f }, { .55f, .95f }, { .58f, 1.15f },
            { .46f, 1.12f }, { 0, 1.02f } }, kStoneOut.col, 8);
    h.solid(-4.1f, -3.1f, kFloor, 1.6f, -11.9f, -10.9f);
    h.look(-3.6f, kFloor, -10.4f, "The font. Every child of the parish since 1888");
    // The gallery, its front carved in arches; the organ.
    t.slab(K::Varnished, -6.0f, 9.5f, kLoft - .28f, kLoft, -10.2f, -5.5f, kPew * 1.3f, fAll);
    h.solid(-6.0f, 9.5f, kLoft - .28f, kLoft, -10.2f, -5.5f, Surface::Wood);
    t.slab(K::Varnished, -6.0f, 9.5f, kLoft - .4f, kLoft + 1.02f, -10.32f, -10.2f, kPew, fAll);
    h.solid(-6.0f, 9.5f, kLoft, kLoft + 1.02f, -10.32f, -10.2f, Surface::Wood);
    h.solid(-6.1f, -6.0f, kLoft, kLoft + 1.02f, -10.2f, -5.5f, Surface::Wood);
    t.slab(K::Varnished, -6.1f, -6.0f, kLoft - .28f, kLoft + 1.02f, -10.2f, -5.5f, kPew, fAll);
    for (int i = 0; i < 16; ++i) t.face(t.of(K::Wood), -5.7f + .95f * (float)i, -5.05f + .95f * (float)i, kLoft - .1f, kLoft + .85f, -10.335f,
        kPew * 1.9f, -1);
    for (float x : { -2.6f, 2.6f }) {
        t.turnedOn(K::Varnished, x, kFloor, -9.9f, { { .2f, 0 }, { .12f, .2f }, { .11f, 3.2f }, { .22f, 3.42f } }, kPew, 8);
        h.solid(x - .12f, x + .12f, kFloor, 3.9f, -10.02f, -9.78f, Surface::Wood); }
    for (float s : { -1.0f, 1.0f }) {
        const float a = s > 0 ? 2.35f : -5.1f;
        t.slab(K::Varnished, a, a + 2.75f, kLoft, kLoft + 1.5f, -6.6f, -5.7f, kPew * 1.2f);
        for (int i = 0; i < 9; ++i) {                              // tallest in the middle of each case
            const float x = a + .2f + .293f * (float)i, high = 4.6f - .55f * std::fabs((float)i - 4.0f), r = .115f;
            t.pipe(t.of(K::Metal), Vec3(x, kLoft + 1.5f, -6.45f), Vec3(x, kLoft + 1.9f, -6.45f), .05f, r, Vec3(.52f, .50f, .44f), 7);
            t.pipe(t.of(K::Metal), Vec3(x, kLoft + 1.9f, -6.45f), Vec3(x, kLoft + 1.5f + high, -6.45f), r, r, Vec3(.58f, .56f, .50f), 7);
            t.face(t.of(K::Enamel), x - .06f, x + .06f, kLoft + 1.95f, kLoft + 2.05f, -6.57f, ink::black, -1);
        }
        h.solid(a, a + 2.75f, kLoft, kLoft + 5.6f, -6.6f, -5.7f, Surface::Wood);
    }
    k.slab(K::Varnished, -.85f, .85f, kLoft, kLoft + 1.25f, -7.0f, -6.4f, kPew * 1.1f);
    for (int i = 0; i < 3; ++i) k.slab(K::Plaster, -.7f, .7f, kLoft + .72f + .07f * (float)i, kLoft + .75f + .07f * (float)i,
        -7.35f + .1f * (float)i, -7.0f, ink::white, fAll);
    k.slab(K::Varnished, -.6f, .6f, kLoft + .5f, kLoft + .55f, -8.15f, -7.85f, kPew, fAll);
    h.solid(-.85f, .85f, kLoft, kLoft + 1.25f, -7.3f, -6.4f, Surface::Wood);
    h.seat(0, kLoft, -8.4f, 0, 1, "Sit at the organ");
    // The sanctuary: altar, reredos, cross, candles, pulpit and lectern.
    k.slab(K::Stone, -1.6f, 1.6f, .9f, 1.05f, -39.8f, -37.4f, kStoneOut.col);
    k.slab(K::Stone, -1.25f, 1.25f, 1.05f, 1.95f, -39.0f, -38.2f, kStoneOut.col);
    k.slab(K::Moulded, -1.35f, 1.35f, 1.95f, 2.0f, -39.08f, -38.12f, ink::white, fAll);
    k.face(k.of(K::Plaster), -.7f, .7f, 1.25f, 1.95f, -38.11f, Vec3(.10f, .26f, .13f));
    k.face(k.of(K::GoldLeaf), -.06f, .06f, 1.35f, 1.85f, -38.10f, kGold); k.face(k.of(K::GoldLeaf), -.2f, .2f, 1.62f, 1.72f, -38.095f, kGold);
    h.solid(-1.35f, 1.35f, .9f, 2, -39.1f, -38.1f);
    for (float x : { -1.1f, -.8f, .8f, 1.1f }) {
        k.turnedOn(K::GoldLeaf, x, 2.0f, -38.6f, { { .08f, 0 }, { .02f, .05f }, { .02f, .22f }, { .05f, .25f } }, kGold, 6);
        candle(k, x, 2.25f, -38.6f, .30f); }
    t.slab(K::Varnished, -3.4f, 3.4f, .9f, 4.2f, -42.5f, -42.1f, kPew * 1.15f);
    for (int i = 0; i < 5; ++i) {
        const float x = -2.64f + 1.32f * (float)i;
        t.face(t.of(K::Plaster), x - .48f, x + .48f, 1.6f, 3.7f, -42.09f, i == 2 ? kGold * .7f : Vec3(.07f, .12f, .24f));
        if (i != 2) figure(t, x, 1.75f, -41.95f, 1.55f, i & 1 ? Vec3(.50f, .42f, .30f) : Vec3(.26f, .34f, .46f));
        for (float s : { -.52f, .52f }) t.slab(K::Wood, x + s - .05f, x + s + .05f, 1.4f, 4.6f, -42.1f, -41.95f, kGold * .8f);
        nymesh::tri(t.of(K::Wood), t.f.z, t.at(Vec3(x - .6f, 4.2f, -42.0f)), t.at(Vec3(x + .6f, 4.2f, -42.0f)), t.at(Vec3(x, 5.0f, -42.0f)),
            kGold * .8f);
    }
    t.slab(K::Varnished, -.07f, .07f, 1.75f, 3.6f, -42.06f, -41.98f, kPew * .6f);
    t.slab(K::Varnished, -.45f, .45f, 2.85f, 3.0f, -42.05f, -41.97f, kPew * .6f, fAll);
    h.solid(-3.4f, 3.4f, .9f, 4.2f, -42.5f, -42.0f, Surface::Wood);
    for (float s : { -1.0f, 1.0f }) {
        k.slab(K::Varnished, s > 0 ? 1.5f : -5.2f, s > 0 ? 5.2f : -1.5f, 1.5f, 1.58f, -34.4f, -34.2f, kPew, fAll);         // the rail one kneels at
        for (int i = 0; i < 6; ++i) k.turnedOn(K::Metal, s * (1.7f + .66f * (float)i), .9f, -34.3f, { { .05f, 0 }, { .02f, .1f }, { .04f, .3f },
                { .02f, .55f }, { .03f, .6f } }, kGold * .8f, 5);
        h.solid(s > 0 ? 1.5f : -5.2f, s > 0 ? 5.2f : -1.5f, .9f, 1.58f, -34.4f, -34.2f, Surface::Wood);
        for (int r = 0; r < 2; ++r) { const float x = s * (3.7f + .95f * (float)r);
            k.slab(K::Varnished, x - .22f, x + .22f, 1.3f, 1.36f, -40.6f, -35.8f, kPew, fAll);
            k.slab(K::Varnished, x + s * .22f - .03f, x + s * .22f + .03f, .9f, 1.95f + .5f * (float)r, -40.6f, -35.8f, kPew); }
        h.solid(s > 0 ? 3.5f : -5.0f, s > 0 ? 5.0f : -3.5f, .9f, 1.7f, -40.6f, -35.8f, Surface::Wood);
        t.turnedOn(K::GoldLeaf, s * 2.4f, .9f, -37.2f, { { .22f, 0 }, { .04f, .1f }, { .035f, 1.3f }, { .10f, 1.4f } }, kGold, 7);
        candle(t, s * 2.4f, 2.3f, -37.2f, .5f);
        h.solid(s * 2.4f - .1f, s * 2.4f + .1f, .9f, 2.4f, -37.3f, -37.1f, Surface::Metal);
    }
    t.turnedOn(K::Wood, -4.5f, kFloor, -31.0f, { { .5f, 0 }, { .32f, .25f }, { .30f, .9f }, { .78f, 1.3f }, { .82f, 2.25f }, { .72f, 2.25f },
            { .70f, 1.4f }, { 0, 1.4f } }, kPew * 1.2f, 8);
    t.turnedOn(K::Varnished, -4.5f, 4.0f, -31.0f, { { .95f, 0 }, { .95f, .15f }, { .2f, .6f }, { 0, .9f } }, kPew * 1.2f, 8);
    h.solid(-5.2f, -3.8f, kFloor, 2.7f, -31.7f, -30.3f, Surface::Wood);
    k.pipe(K::GoldLeaf, Vec3(3.4f, kFloor, -31.4f), Vec3(3.4f, 1.5f, -31.4f), .05f, kGold, 6);
    k.sheet(k.of(K::Metal), Vec3(0, 1, -1), Vec3(3.0f, 1.45f, -31.65f), Vec3(3.8f, 1.45f, -31.65f), Vec3(3.8f, 1.8f, -31.2f),
        Vec3(3.0f, 1.8f, -31.2f), kGold, true);
    h.solid(3.2f, 3.6f, kFloor, 1.7f, -31.6f, -31.2f, Surface::Metal);
    // Candles before the saints of the aisles, a confessional.
    votives(h, -8.95f, -24.0f, 1, 71); votives(h, -8.95f, -15.0f, 1, 77);
    for (float z : { -19.5f, -28.5f }) { t.slab(K::Stone, -9.5f, -8.9f, kFloor, 1.5f, z - .45f, z + .45f, kStoneOut.col);
        Pen q = t.in(-9.15f, 1.5f, z, 1); figure(q, 0, 0, 0, 1.6f, z > -20 ? Vec3(.18f, .30f, .50f) : Vec3(.40f, .27f, .17f));
        h.solid(-9.5f, -8.9f, kFloor, 3.0f, z - .45f, z + .45f); }
    t.slab(K::Varnished, 8.3f, 9.5f, kFloor, 3.0f, -19.6f, -16.8f, kPew * 1.15f);
    for (int i = 0; i < 3; ++i) t.sheet(t.of(K::Plaster), Vec3(-1, 0, 0), Vec3(8.29f, kFloor + .15f, -19.4f + .9f * (float)i),
        Vec3(8.29f, kFloor + .15f, -18.7f + .9f * (float)i), Vec3(8.29f, 2.6f, -18.7f + .9f * (float)i),
        Vec3(8.29f, 2.6f, -19.4f + .9f * (float)i), i == 1 ? kPew * .6f : ink::wine);
    h.solid(8.3f, 9.5f, kFloor, 3.0f, -19.6f, -16.8f, Surface::Wood);
    k.slab(K::Varnished, -8.9f, -7.4f, kFloor, kFloor + .85f, -7.6f, -7.0f, kPew); h.solid(-8.9f, -7.4f, kFloor, 1.3f, -7.6f, -7.0f, Surface::Wood);
    for (int i = 0; i < 5; ++i) k.slab(K::Plaster, -8.8f + .27f * (float)i, -8.6f + .27f * (float)i, 1.3f, 1.34f, -7.5f, -7.2f,
        i & 1 ? ink::white : Vec3(.62f, .56f, .30f));
    h.look(-8.1f, kFloor, -8.2f, "Parish notices: soup on Thursdays, choir needs tenors");
    // Lanterns of iron and glass on long chains.
    for (const Vec3& l : { Vec3(0, 6.4f, -14.5f), Vec3(0, 6.4f, -23.0f), Vec3(0, 6.4f, -31.0f), Vec3(-7.7f, 4.6f, -19.5f),
            Vec3(7.7f, 4.6f, -15.0f), Vec3(0, 7.2f, -37.0f) }) {
        const bool nave = l.x == 0;
        t.pipe(K::Ironwork, l + Vec3(0, .7f, 0), Vec3(l.x, nave ? 12.8f : 7.6f, l.z), .015f, ink::iron, 3);
        t.turnedOn(K::Ironwork, l.x, l.y, l.z, { { .05f, -.12f }, { .30f, 0 }, { .32f, .06f } }, ink::iron, 8);
        nymesh::lathe(t.glow(), h.at(l.x, l.y, l.z), { { .24f, .06f }, { .30f, .55f } }, kWarm * .9f, 8);
        t.turnedOn(K::Ironwork, l.x, l.y, l.z, { { .34f, .55f }, { .10f, .8f }, { 0, .85f } }, ink::iron, 8);
        h.lamp(l.x, l.y - .25f, l.z, kWarm, nave ? 170.0f : 95.0f, nave ? 16.0f : 11.0f);
    }
    // the one light that never goes out
    k.pipe(K::GoldLeaf, Vec3(4.6f, 12.8f, -34.7f), Vec3(4.6f, 4.1f, -34.7f), .01f, kGold, 3);
    nymesh::ball(k.glow(), h.at(4.6f, 4.0f, -34.7f), Vec3(.09f, .14f, .09f), Vec3(1, .16f, .08f), 5, 8);
}

void chapel(Hand& h) {
    Pen& p = h.bulk;
    const float x1 = 15.4f, d0 = 19.2f, d1 = 28.8f, high = 5.9f;
    const std::vector<Way> glass{ { 20.8f, 22.2f, 2.0f, 5.1f, 1.0f, 2 }, { 25.8f, 27.2f, 2.0f, 5.1f, 1.0f, 2 } };
    flank(p, 1, x1, d0, d1, 0, high, .45f, glass, kBrickOut, kLimewash);
    glaze(p, 1, x1, glass, 130);
    wallAt(p, kAisle, x1, 0, high, -d0 - .45f, -d0, {}, kBrickOut, kLimewash);
    wallAt(p, kAisle, x1, 0, high, -d1, -d1 + .45f, {}, kLimewash, kBrickOut);
    slope(p, x1 + .35f, high - .1f, kAisle, 7.0f, -d1 - .3f, -d0 + .3f, .16f, kSlates, kCeiling);
    for (float z : { -d0, -d0 - .45f, -d1 + .45f, -d1 }) {
        const bool out = z == -d0 || z == -d1, front = z == -d0 || z == -d1 + .45f;
        nymesh::tri(p.of(out ? K::Brick : K::Plaster), p.f.z * (front ? 1.0f : -1.0f), p.at(Vec3(x1, high, z)), p.at(Vec3(kAisle, high, z)),
            p.at(Vec3(kAisle, 7.0f, z)), out ? kBrickOut.col : kLimewash.col);
    }
    h.solid(kAisle, x1, high, 6.6f, -d1, -d0);
    h.solid(kAisle, x1 - .45f, 0, kFloor, -d1 + .45f, -d0 - .45f);
    chequer(h.trim, K::Stone, kAisle, x1 - .45f, -d1 + .45f, -d0 - .45f, kFloor, .6f, Vec3(.50f, .47f, .42f), Vec3(.16f, .20f, .30f));
    h.room(kAisle, x1 - .45f, kFloor, high, -d1 + .45f, -d0 - .45f, "Lady chapel", .24f, .6f);
    // A blue niche with stars, flowers, lights; two rows of rush chairs.
    Hand q = h.in(x1 - .45f, kFloor, -24, 3);
    q.trim.slab(K::Stone, -1.3f, 1.3f, 0, 1.0f, 0, .7f, kStoneOut.col); q.solid(-1.3f, 1.3f, 0, 3.0f, 0, .7f);
    q.trim.slab(K::Plaster, -1.1f, 1.1f, 1.0f, 4.1f, 0, .12f, Vec3(.06f, .13f, .34f));
    for (int i = 0; i < 14; ++i) q.bits.disc(q.bits.of(K::Metal), Vec3(-.95f + .146f * (float)i, 1.6f + .34f * (float)((i * 5) % 7), .13f),
        Vec3(0, 0, 1), .04f, kGold, 5);
    figure(q.trim, 0, 1.0f, .36f, 1.9f, Vec3(.60f, .60f, .58f));
    Dice g(91);
    for (float s : { -.9f, .9f }) { nyshop::bucket(q.kit, s, 1.0f, .4f, .13f, .26f, kGold);
        nyshop::bunch(q.kit, g, s, 1.12f, .4f, .6f, s > 0 ? ink::pink : ink::white); }
    votives(h, 10.9f, -27.9f, 0, 83);
    for (int i = 0; i < 6; ++i) { Pen c = h.kit.in(11.3f + .95f * (float)(i / 3), kFloor, -22.9f - 1.0f * (float)(i % 3), 1);
        nyshop::chair(c, ink::oak, false); }
    h.solid(11.05f, 12.5f, kFloor, .95f, -25.2f, -22.6f, Surface::Wood);
    h.lamp(12.6f, 5.0f, -24, kWarm, 95, 10);
    nymesh::ball(h.kit.glow(), h.at(12.6f, 5.3f, -24), Vec3(.15f, .15f, .15f), kWarm, 5, 8);
    h.look(13.4f, kFloor, -24, "Lady chapel: for those at sea");
}

// ---- the garden -----------------------------------------------------------------
void garden(Hand& h) {
    // From the church's axis the lot runs from -22.8 to 46.8.
    const float a = -22.7f, b = 46.7f;
    h.trim.floor(K::Grass, a, b, -46, -.4f, .035f, Vec3(.8f, .8f, .8f));
    h.trim.floor(K::Pavement, -3.6f, 3.6f, -3, 0, .06f, Vec3(.42f, .38f, .33f));
    h.trim.floor(K::Pavement, 30.0f, 32.6f, -17, 0, .06f, Vec3(.42f, .38f, .33f));
    h.trim.floor(K::Pavement, 18.4f, 30.0f, -9.6f, -7.6f, .06f, Vec3(.42f, .38f, .33f));
    railings(h, a, -3.4f, -.3f, 1.5f, ink::iron); railings(h, 3.4f, 29.8f, -.3f, 1.5f, ink::iron); railings(h, 32.8f, b, -.3f, 1.5f, ink::iron);
    Hand north = h.in(b, 0, 0, 1), south = h.in(a, 0, 0, 3);
    railings(north, .3f, 45.5f, -.05f, 1.5f, ink::iron, .22f); railings(south, -45.5f, -.3f, -.05f, 1.5f, ink::iron, .22f);
    for (float x : { -3.5f, 3.5f, 29.7f, 32.9f }) {
        h.trim.slab(K::Brick, x - .3f, x + .3f, 0, 2.1f, -.6f, 0, kBrickOut.col);
        h.trim.slab(K::Stone, x - .38f, x + .38f, 2.1f, 2.25f, -.68f, .08f, kStoneOut.col, fAll);
        h.trim.ball(K::Stone, x, 2.5f, -.3f, .24f, .26f, .24f, kStoneOut.col, 5, 9); h.solid(x - .3f, x + .3f, 0, 2.2f, -.6f, 0);
    }
    notice(h, 6.4f, -1.2f, "GOOD HARBOUR", ink::blue * .5f);
    h.look(6.4f, 0, .9f, "Mass 8, 10 and 12. Misa a la una. Bingo Friday");
    // The parish house: two storeys, a porch, lights upstairs.
    const float x0 = 24, x1 = 39, z0 = -31, z1 = -17;
    Pen& p = h.bulk;
    p.slab(K::Brick, x0, x1, 0, 6.6f, z0, z1, kBrickOut.col, fSides); h.solid(x0, x1, 0, 6.6f, z0, z1);
    hip(p.of(K::Metal), h.at(.5f * (x0 + x1), 6.6f, .5f * (z0 + z1)), .5f * (z1 - z0), .5f * (x1 - x0), 3.2f, .5f, kSlates.col);
    p.slab(K::Brick, 36, 37.2f, 6.6f, 10.8f, -26, -25, kBrickOut.col);
    p.slab(K::Stone, 35.9f, 37.3f, 10.8f, 11.0f, -26.1f, -24.9f, kStoneOut.col, fAll);
    for (int k = 0; k < 4; ++k) {
        Pen q = h.trim.in(.5f * (x0 + x1), 0, .5f * (z0 + z1), k);
        const float half = k & 1 ? .5f * (x1 - x0) : .5f * (z1 - z0), wide = k & 1 ? .5f * (z1 - z0) : .5f * (x1 - x0);
        const int n = k & 1 ? 4 : 5;
        for (int i = 0; i < n; ++i) for (float y : { 1.3f, 4.2f }) {
            const float x = wide * (-.8f + 1.6f * (float)i / (float)(n - 1));
            if (k == 0 && i == 2 && y < 2) continue;
            q.slab(K::Stone, x - .62f, x + .62f, y - .15f, y, half, half + .1f, kStoneOut.col);
            q.slab(K::Stone, x - .62f, x + .62f, y + 1.7f, y + 1.95f, half, half + .06f, kStoneOut.col);
            q.face(q.of(K::Metal), x - .5f, x + .5f, y, y + 1.7f, half + .02f, kPane);
            q.slab(K::SignBoard, x - .5f, x + .5f, y + .82f, y + .88f, half, half + .05f, ink::white);
            q.slab(K::SignBoard, x - .025f, x + .025f, y, y + 1.7f, half, half + .05f, ink::white);
        }
        q.slab(K::Stone, -wide - .05f, wide + .05f, 3.55f, 3.75f, half, half + .06f, kStoneOut.col);
    }
    Hand porch = h.in(.5f * (x0 + x1), 0, z1);
    stepsIn(porch, porch.trim, -1.6f, 1.6f, 2.3f, 0, .15f, .32f, 3, K::Granite, kGranite); porch.solid(-1.6f, 1.6f, 0, .45f, 0, 1.4f);
    porch.trim.slab(K::Granite, -1.6f, 1.6f, 0, .45f, 0, 1.36f, kGranite);
    porch.trim.slab(K::Wood, -.6f, .6f, .45f, 2.7f, 0, .08f, Vec3(.12f, .24f, .18f));
    porch.trim.slab(K::Stone, -1.7f, 1.7f, 3.0f, 3.25f, 0, 1.6f, kStoneOut.col, fAll);
    for (float s : { -1.4f, 1.4f }) {
        porch.trim.turnedOn(K::Stone, s, .45f, 1.3f, { { .17f, 0 }, { .12f, .12f }, { .11f, 2.35f }, { .18f, 2.55f } }, kStoneOut.col, 9); }
    letters(porch.trim, "PARISH HOUSE", 0, 3.12f, 1.62f, .16f, 2.4f, ink::iron);
    // A statue among roses, benches, trees; a bicycle against the rails.
    h.trim.turnedOn(K::Stone, 23, 0, -8.6f, { { 1.3f, 0 }, { 1.3f, .25f }, { .7f, .3f }, { .6f, 1.3f }, { .75f, 1.45f }, { 0, 1.45f } },
        kStoneOut.col, 8);
    figure(h.trim, 23, 1.45f, -8.6f, 1.9f, Vec3(.50f, .50f, .46f)); h.solid(22.4f, 23.6f, 0, 3.2f, -9.2f, -8.0f);
    Dice g(501);
    bed(h.kit, g, 18.8f, 21.0f, -7.2f, -2.2f, ink::red); bed(h.kit, g, 34.2f, 44.5f, -3.4f, -1.2f, ink::yellow);
    bed(h.kit, g, 24.6f, 29.4f, -16.6f, -15.2f, ink::pink); bed(h.kit, g, -19, -11.5f, -3.6f, -1.6f, ink::white);
    NyPart& seats = h.s.at(Sheets::Things, h.at(26, 0, -10));
    bench(h.s.out, seats, h.at(27.0f, 0, -10.6f), h.yaw(0, 1), kPlank, kIron); h.seat(27, 0, -10, 0, 1, "Sit in the garden");
    bench(h.s.out, seats, h.at(34.4f, 0, -8.6f), h.yaw(-1, 0), kPlank, kIron); h.seat(33.8f, 0, -8.6f, -1, 0, "Sit in the garden");
    for (const Vec3& t : { Vec3(41, 0, -11), Vec3(20.5f, 0, -22), Vec3(43, 0, -36), Vec3(-17.5f, 0, -20), Vec3(-17.5f, 0, -38),
            Vec3(26, 0, -4.4f) }) h.s.out.trees.push_back({ h.at(t.x, 0, t.z), 8.5f, 2.9f, (int)(t.x * 7 + 300) });
    nystreet::Kit bike(h.s.at(Sheets::Things, h.at(12, 0, -1)), h.s.out, nystreet::Frame::turned(h.at(12, 0, -.85f), h.yaw(1, 0)));
    nystreet::bicycle(bike, ink::green);
    for (const Vec3& l : { Vec3(5.0f, 0, -3.6f), Vec3(29, 0, -12.6f) }) lampPost(h.s.out, h.s.at(Sheets::Trim, h.f.o), h.at(l.x, 0, l.z), 3.6f,
        kIron);
    h.look(23, 0, -6.9f, "To the ferrymen of 1911, who went back twice");
}
} // namespace

void church(NyDetail& out) {
    Sheets s(out, .72f);
    Hand h = axis(s);
    shell(h); tower(h); inside(h); chapel(h); garden(h);
}
namespace works {
Vec3 churchBell() { NyDetail d; Sheets s(d); return axis(s).at(kTowerX, 24.6f, kTowerZ); }
Vec3 churchVane() { NyDetail d; Sheets s(d); return axis(s).at(kTowerX, kSpire + 17.4f, kTowerZ); }
}
}} // namespace pm::queenspart
