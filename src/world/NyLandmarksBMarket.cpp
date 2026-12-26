// Tannery Market, 1882: a brick hall with cast-iron windows, a nave lit by a monitor
// and two aisles, a front of three arches between towers. Fish comes in by the docks
// on the north, fruit goes out by the stalls on the south; behind it a yard of more
// stalls, the ice house with its chimney and the tank that fed the hoses.
//
//   a: 0 forecourt, 16 front, 118 back of the hall, 176        w: hall -21..21
#include "NyLandmarksB.h"
#include "NyLandmarksBKit.h"
#include "NyLandmarksBPlan.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;

namespace {
const Vec3 kUp(0, 1, 0);
const Vec3 kBrick(.43f, .17f, .115f), kBrickDark(.31f, .12f, .085f), kBand(.60f, .53f, .42f), kPaint(.07f, .20f, .15f), kTin(.30f, .32f, .33f);
const Vec3 kCream(.68f, .64f, .53f);
const Vec3 kCloths[6] = { { .48f, .07f, .06f }, { .08f, .24f, .16f }, { .08f, .16f, .36f }, { .58f, .36f, .07f }, { .32f, .10f, .22f }, { .10f, .28f, .32f } };

using namespace hall;

struct Hall {
    Site& s;
    Mesh& brick;
    Mesh& stone;
    Mesh& metal;
    explicit Hall(Site& site) : s(site), brick(site.big(NySkin::Brick)), stone(site.big(NySkin::Stone)), metal(site.big(NySkin::Metal)) {}

    // Iron and glass in a round-headed opening: uprights, rails, a fan.
    void ironWindow(const Face& f, const Open& o, float depth, int lights, bool lit) {
        infill(lit ? s.body.glow : metal, f, o, -depth, lit ? kLitRoom : kGlass, 6);
        const Vec3 at = f.at(o.u, o.spring);
        Mesh& m = s.fineAt(at, NySkin::Metal);
        const float d = -depth + .02f, D = -depth + .1f;
        for (int i = 1; i < lights; ++i) { const float u = lerpf(o.u - o.w, o.u + o.w, (float)i / (float)lights); bar(m, f, u, o.y0, u, o.spring, .035f, d, D, kPaint); }
        const int rails = std::max(1, (int)((o.spring - o.y0) / 1.1f));
        for (int i = 0; i <= rails; ++i) { const float y = lerpf(o.y0, o.spring, (float)i / (float)rails); bar(m, f, o.u - o.w, y, o.u + o.w, y, .035f, d, D, kPaint); }
        if (o.point < 0) return;
        for (int i = 1; i < 6; ++i) { const float a = PI * ((float)i / 6.0f - .5f); bar(m, f, o.u + std::sin(a) * .35f * o.w, o.spring + std::cos(a) * .35f * o.w, o.u + std::sin(a) * o.w, o.spring + std::cos(a) * o.w, .03f, d, D, kPaint); }
        surround(m, f, Open{ o.u, o.spring, o.spring, .35f * o.w, 0 }, -.03f, .04f, d, D, kPaint, 4, false);
    }

    // An arch of two rings of brick on stone springers, with a keystone.
    void brickArch(const Face& f, const Open& o, float key = .5f) {
        Mesh& b = s.fineAt(f.at(o.u, o.spring), NySkin::Brick);
        Mesh& t = s.fineAt(f.at(o.u, o.spring), NySkin::Stone);
        surround(b, f, o, 0, .28f, 0, .10f, kBrickDark, 6, false);
        surround(b, f, o, .28f, .5f, 0, .17f, kBrick * 1.12f, 6, false);
        for (float q : { -1.0f, 1.0f }) slab(t, f, o.u + q * (o.w + .27f) - .33f, o.u + q * (o.w + .27f) + .33f, o.spring - .3f, o.spring, 0, .22f, kBand);
        slab(t, f, o.u - .2f, o.u + .2f, o.spring + o.w - .05f, o.spring + o.w + key + .1f, 0, .26f, kBand);
    }

    void sign(const Face& f, float u, float y, float h, const char* words, const Vec3& board, const Vec3& letters, float d = .1f) {
        const float w = .5f * textWidth(words, h) + .5f * h;
        slab(s.midAt(f.at(u, y), NySkin::Wood), f, u - w, u + w, y - .45f * h, y + 1.45f * h, d - .08f, d, board);
        for (float e : { y - .45f * h, y + 1.38f * h }) slab(s.midAt(f.at(u, y), NySkin::Wood), f, u - w, u + w, e, e + .07f * h, d, d + .03f, letters);
        text(s.midAt(f.at(u, y), NySkin::Plaster), f, u, y, h, words, letters, d, d + .03f + .04f * h);
    }

    void aisles() {
        const float run = kBackA - kFrontA, bay = run / (float)kBays;
        for (float side : { -1.0f, 1.0f }) {
            const bool south = side < 0;
            const Face f(s.at(kFrontA, side * kAisle), south ? kSouth : kNorth), up(s.at(kFrontA, side * kNave), south ? kSouth : kNorth);
            const float d = south ? 1.0f : -1.0f;
            for (int i = 0; i < kBays; ++i) {
                const float u = d * bay * ((float)i + .5f), u0 = u - .5f * bay, u1 = u + .5f * bay;
                const bool gate = south ? i % 4 == 2 : i > 2 && i < 14 && i % 2 == 1;
                if (south || !gate) {
                    const Open o{ u, gate ? 0.0f : 1.3f, 4.3f, 2.0f, 0 };
                    pierced(brick, f, u0, u1, 0, kAisleY, o, .5f, kBrick, 6);
                    if (gate) {                          // doors folded back, light inside
                        Open fan = o;
                        fan.y0 = 3.4f;
                        infill(s.body.glow, f, fan, -.5f, kLitRoom * .8f, 6);
                        Mesh& w = s.midAt(f.at(u, 1), NySkin::Wood);
                        for (float q : { -1.0f, 1.0f }) { slab(w, f, u + q * 1.55f - .45f, u + q * 1.55f + .45f, 0, 3.4f, -.45f, -.3f, kPaint); for (float y : { .3f, 1.9f }) slab(w, f, u + q * 1.55f - .33f, u + q * 1.55f + .33f, y, y + 1.2f, -.3f, -.26f, kPaint * 1.4f); }
                        slab(w, f, u - 2.0f, u + 2.0f, 3.4f, 3.7f, -.5f, -.3f, kPaint);
                        s.light(f.at(u, 3.9f, .8f), 200, 14);
                    } else {
                        ironWindow(f, o, .42f, 4, s.rnd() < .35f);
                        slab(stone, f, u - 2.2f, u + 2.2f, 1.05f, 1.3f, 0, .2f, kBand);
                    }
                    brickArch(f, o);
                } else {
                    // A loading door behind the dock: a ribbed shutter, some up a little.
                    const Open o{ u, 1.1f, 4.2f, 1.7f, -1 };
                    pierced(brick, f, u0, u1, 0, kAisleY, o, .4f, kBrick);
                    const float open = dockOpen(i) ? 2.5f : 0.0f;
                    if (!dockOpen(i)) panel(metal, f, u - 1.7f, u + 1.7f, 1.1f, 4.2f, -.4f, Vec3(.02f, .02f, .02f));
                    Mesh& m = s.midAt(f.at(u, 2), NySkin::Metal);
                    for (float y = 1.1f + open; y < 4.1f; y += .3f) slab(m, f, u - 1.7f, u + 1.7f, y, y + .24f, -.4f, -.3f, i % 4 == 1 ? kTin : kPaint * 1.5f);
                    slab(stone, f, u - 2.0f, u + 2.0f, 4.2f, 4.55f, 0, .12f, kBand);
                    // Small round lights over it.
                    disc(metal, f, u, 6.0f, .62f, .03f, kGlass, 14);
                    ring(s.fineAt(f.at(u, 6), NySkin::Brick), f, u, 6.0f, .62f, .92f, 0, .12f, kBrickDark, 14);
                }
                // Pier between the bays, corbelled out to the eave.
                Mesh& b = s.fineAt(f.at(u0, 4), NySkin::Brick);
                slab(brick, f, u0 - .42f, u0 + .42f, 0, kAisleY - 1.2f, 0, .3f, kBrick);
                slab(stone, f, u0 - .5f, u0 + .5f, 0, .9f, 0, .4f, kBand * .85f);
                for (int c = 0; c < 3; ++c) slab(b, f, u0 - .42f - .1f * (float)c, u0 + .42f + .1f * (float)c, kAisleY - 1.2f + .2f * (float)c, kAisleY - 1.0f + .2f * (float)c, 0, .3f + .08f * (float)c, kBrickDark);
                blocks(b, f, u0, u1, kAisleY - .75f, kAisleY - .35f, 0, .22f, .22f, .5f, kBrickDark);
                // Clerestory: a pair of small arches to the bay.
                for (float q : { -.25f, .25f }) {
                    const Open o{ u + q * bay, kLeanY + .7f, kLeanY + 1.5f, .8f, 0 };
                    pierced(brick, up, q < 0 ? u0 : u, q < 0 ? u : u1, kLeanY - .6f, kNaveY, o, .25f, kBrick, 5);
                    ironWindow(up, o, .22f, 2, s.rnd() < .3f);
                    surround(s.fineAt(up.at(u, 12), NySkin::Brick), up, o, 0, .24f, 0, .08f, kBrickDark, 5, false);
                }
                slab(brick, up, u0 - .25f, u0 + .25f, kLeanY - .6f, kNaveY, 0, .16f, kBrick);
            }
            const std::vector<Vec3> eave = south ? std::vector<Vec3>{ s.at(kFrontA, -kAisle), s.at(kBackA, -kAisle) } : std::vector<Vec3>{ s.at(kBackA, kAisle), s.at(kFrontA, kAisle) };
            const std::vector<Vec3> high = south ? std::vector<Vec3>{ s.at(kFrontA, -kNave), s.at(kBackA, -kNave) } : std::vector<Vec3>{ s.at(kBackA, kNave), s.at(kFrontA, kNave) };
            sweep(stone, eave, false, kAisleY - .35f, { { 0, 0 }, { .3f, .05f }, { .3f, .3f }, { .45f, .4f }, { .45f, .55f }, { -.2f, .55f } }, kBand);
            sweep(stone, high, false, kNaveY - .3f, { { 0, 0 }, { .3f, .05f }, { .3f, .3f }, { .5f, .4f }, { .5f, .55f }, { -.2f, .55f } }, kBand);
            // Tin roofs with standing seams, skylights in the lean-to.
            const Vec3 e(0, kAisleY + .12f, 0), g(0, kLeanY, 0);
            facing(metal, kUp, eave[0] + e, eave[1] + e, high[1] + g, high[0] + g, kTin);
            facing(metal, kUp, s.at(kFrontA, side * (kNave + .35f), kNaveY + .25f), s.at(kBackA, side * (kNave + .35f), kNaveY + .25f), s.at(kBackA, 0, kRidgeY), s.at(kFrontA, 0, kRidgeY), kTin);
            for (float a = kFrontA + 1; a < kBackA; a += 1.5f) {
                Mesh& m = s.fineAt(s.at(a, side * 15), NySkin::Metal);
                beam(m, s.at(a, side * (kAisle + .2f), kAisleY + .14f), s.at(a, side * kNave, kLeanY + .02f), .035f, kTin * .75f);
                beam(m, s.at(a, side * (kNave + .35f), kNaveY + .27f), s.at(a, 0, kRidgeY + .02f), .035f, kTin * .75f);
            }
            for (int i = 0; i < kBays; i += 2) {
                const float a = kFrontA + bay * ((float)i + .5f);
                auto on = [&](float x, float t) { return s.at(x, side * lerpf(kAisle, kNave, t), lerpf(kAisleY + .12f, kLeanY, t) + .16f); };
                facing(metal, kUp, on(a - 1.1f, .3f), on(a + 1.1f, .3f), on(a + 1.1f, .72f), on(a - 1.1f, .72f), kGlass * 1.4f);
                Mesh& m = s.fineAt(s.at(a, side * 15), NySkin::Metal);
                for (float x : { a - 1.1f, a, a + 1.1f }) beam(m, on(x, .3f), on(x, .72f), .06f, kPaint);
                for (float t : { .3f, .72f }) beam(m, on(a - 1.1f, t), on(a + 1.1f, t), .06f, kPaint);
            }
            s.solid(kFrontA, kBackA, std::min(side * kNave, side * kAisle), std::max(side * kNave, side * kAisle), kLeanY - .1f, kLeanY + .3f);
            s.solid(kFrontA, kBackA, side * kNave - .15f, side * kNave + .15f, kLeanY, kNaveY);
            // The long wall, a stretch at a time between its doors.
            const float w0 = std::min(side * kAisle, side * (kAisle - .5f)), w1 = w0 + .5f;
            float from = kFrontA;
            for (int i = 0; i < kBays; ++i) {
                const bool way = south ? southGate(i) : dockOpen(i);
                if (!way) continue;
                const float hw = south ? 1.12f : 1.7f, a = bayA(i);
                s.solid(from, a - hw, w0, w1, 0, 3.5f);
                if (!south) s.solid(a - hw, a + hw, w0, w1, 0, kDock);
                from = a + hw;
            }
            s.solid(from, kBackA, w0, w1, 0, 3.5f);
            s.solid(kFrontA, kBackA, w0, w1, 3.5f, kLeanY);
        }
        s.solid(kFrontA, kBackA, -kNave, kNave, kNaveY, kNaveY + 1.0f);
        for (float a : { kFrontA, kBackA - .85f }) {
            for (float q : { -1.0f, 1.0f }) { s.solid(a, a + .85f, std::min(q * 4.4f, q * kAisle), std::max(q * 4.4f, q * kAisle), 0, kNaveY); s.solid(a, a + .85f, q * 1.467f - .09f, q * 1.467f + .09f, 0, 3.3f, Surface::Metal); }
            s.solid(a, a + .85f, -4.4f, 4.4f, 3.3f, kNaveY);
        }
    }

    void monitor() {
        // The raised lantern along the ridge: louvres and glass, its own little roof.
        const float a0 = kFrontA + 6.0f, a1 = kBackA - 6.0f, hw = 2.6f, y0 = 16.6f, y1 = 19.6f, ridge = 20.9f;
        const int n = 30;
        for (const Vec3& dir : { kNorth, kSouth }) {
            const Face f(s.at(.5f * (a0 + a1), dir.z * hw), dir);
            const float half = .5f * (a1 - a0), step = 2 * half / (float)n;
            panel(metal, f, -half, half, y0, y0 + 1.1f, 0, kPaint);
            for (int i = 0; i < n; ++i) {
                const float u = -half + step * ((float)i + .5f);
                const bool lit = s.rnd() < .5f;
                Mesh& m = s.fineAt(f.at(u, y0), NySkin::Metal);
                if (i % 3 == 1) for (int k = 0; k < 4; ++k) facing(metal, dir + kUp, f.at(u - .5f * step, y0 + 1.1f + .45f * (float)k, .12f), f.at(u + .5f * step, y0 + 1.1f + .45f * (float)k, .12f), f.at(u + .5f * step, y0 + 1.55f + .45f * (float)k, -.05f), f.at(u - .5f * step, y0 + 1.55f + .45f * (float)k, -.05f), kPaint * 1.3f);
                else { panel(lit ? s.body.glow : metal, f, u - .5f * step, u + .5f * step, y0 + 1.1f, y1 - .1f, 0, lit ? kLitRoom : kGlass); slab(m, f, u - .03f, u + .03f, y0 + 1.1f, y1 - .1f, 0, .06f, kPaint); }
                slab(m, f, u - .5f * step - .07f, u - .5f * step + .07f, y0 + 1.1f, y1, 0, .14f, kPaint);
            }
            facing(metal, kUp, s.at(a0 - .5f, dir.z * (hw + .6f), y1 - .1f), s.at(a1 + .5f, dir.z * (hw + .6f), y1 - .1f), s.at(a1 + .5f, 0, ridge), s.at(a0 - .5f, 0, ridge), kTin);
            facing(metal, -kUp, s.at(a0 - .5f, dir.z * (hw + .6f), y1 - .13f), s.at(a1 + .5f, dir.z * (hw + .6f), y1 - .13f), s.at(a1 + .5f, 0, ridge - .1f), s.at(a0 - .5f, 0, ridge - .1f), kTin * .6f);
        }
        for (float a : { a0, a1 }) {
            const Face e(s.at(a, 0), a < 60 ? kWest : kEast);
            panel(metal, e, -hw, hw, y0, y1, 0, kPaint);
            gable(metal, e, -hw - .6f, hw + .6f, y1 - .1f, ridge, .3f, kPaint * 1.3f);
        }
        for (float a = a0 + 9; a < a1; a += 18.0f) {      // spun ventilators
            const Vec3 p = s.at(a, 0, ridge - .15f);
            lathe(metal, p, { { .45f, 0 }, { .45f, .9f }, { .8f, 1.1f }, { .8f, 1.5f }, { .5f, 1.6f }, { .85f, 1.75f }, { .2f, 2.3f }, { 0, 2.35f } }, kTin * 1.3f, 12);
        }
    }

    void front(bool west) {
        const Face f(s.at(west ? kFrontA : kBackA, 0), west ? kWest : kEast);
        // The big arch: three doors and a fan of iron and glass.
        const Open big{ 0, 0, 6.2f, 4.4f, 0 };
        pierced(brick, f, -kNave, kNave, 0, 13.0f, big, .8f, kBrick, 12);
        Open fan = big;                                      // three ways in under it, always open
        fan.y0 = 3.3f;
        infill(metal, f, fan, -.8f, kGlass, 12);
        Mesh& m = s.midAt(f.at(0, 5), NySkin::Metal);
        for (int i = 0; i <= 6; ++i) { const float u = -4.4f + 4.4f * (float)i / 3.0f; bar(m, f, u, i % 2 ? 3.3f : 0.0f, u, 6.2f, .09f, -.8f, -.6f, kPaint); }
        for (float y : { 3.3f, 4.2f, 6.2f }) bar(m, f, -4.4f, y, 4.4f, y, .12f, -.8f, -.58f, kPaint);
        for (int i = 1; i < 12; ++i) { const float a = PI * ((float)i / 12.0f - .5f); bar(m, f, std::sin(a) * 1.2f, 6.2f + std::cos(a) * 1.2f, std::sin(a) * 4.4f, 6.2f + std::cos(a) * 4.4f, .06f, -.8f, -.64f, kPaint); }
        for (float r : { 1.2f, 2.9f }) surround(m, f, Open{ 0, 6.2f, 6.2f, r, 0 }, -.07f, .07f, -.8f, -.62f, kPaint, 10, false);
        brickArch(f, big, .9f);
        surround(s.fineAt(f.at(0, 6), NySkin::Stone), f, big, .5f, .75f, 0, .24f, kBand, 12, false);
        slab(s.midAt(f.at(0, 5), NySkin::Wood), f, -4.3f, 4.3f, 3.35f, 4.15f, -.6f, -.5f, kPaint * .6f);
        text(s.midAt(f.at(0, 5), NySkin::Plaster), f, 0, 3.52f, .46f, west ? "FISH - FRUIT - FLOWERS" : "TO THE YARD", kCream, -.5f, -.45f);
        // Stepped gable with bands of stone, a round window or the clock.
        const int steps = 5;
        for (int i = 0; i < steps; ++i) {
            const float w = kNave + .4f - 1.55f * (float)i, y0 = 13.0f + 1.35f * (float)i, y1 = y0 + 1.35f;
            slab(brick, f, -w, w, y0, y1, -.6f, 0, kBrick);
            panel(brick, Face(f.at(0, 0, -.6f), -f.n), -w, w, y0, y1, 0, kBrick);
            for (float q : { -1.0f, 1.0f }) slab(stone, f, q * (w - .78f) - .92f, q * (w - .78f) + .92f, y1, y1 + .22f, -.75f, .15f, kBand);
        }
        slab(stone, f, -3.0f, 3.0f, 19.75f, 20.1f, -.75f, .15f, kBand);
        slab(stone, f, -kNave, kNave, 11.35f, 11.6f, 0, .2f, kBand);
        slab(stone, f, -kNave, kNave, 13.0f, 13.3f, 0, .3f, kBand);
        blocks(s.fineAt(f.at(0, 13), NySkin::Brick), f, -kNave, kNave, 12.55f, 13.0f, 0, .24f, .24f, .55f, kBrickDark);
        if (west) {
            const Face c = f.by(0, 0, .02f);
            clockFace(s.fineAt(f.at(0, 16), NySkin::Metal), s.fineAt(f.at(0, 16), NySkin::Metal), s.body.glow, c, 0, 16.2f, 1.35f, .02f, 10.15f);
            ring(s.fineAt(f.at(0, 16), NySkin::Stone), c, 0, 16.2f, 1.6f, 2.0f, 0, .22f, kBand, 24);
            text(s.fineAt(f.at(0, 19), NySkin::Stone), f, 0, 18.75f, .6f, "1882", kBand, 0, .1f);
        } else {
            disc(metal, f, 0, 16.2f, 1.35f, .03f, kGlass, 20);
            ring(s.fineAt(f.at(0, 16), NySkin::Stone), f, 0, 16.2f, 1.35f, 1.75f, 0, .22f, kBand, 20);
            for (int k = 0; k < 4; ++k) { const float a = PI * (float)k / 4.0f; bar(s.fineAt(f.at(0, 16), NySkin::Metal), f, -std::sin(a) * 1.35f, 16.2f - std::cos(a) * 1.35f, std::sin(a) * 1.35f, 16.2f + std::cos(a) * 1.35f, .05f, .03f, .1f, kPaint); }
        }
        sign(f, 0, 11.85f, .62f, "TANNERY MARKET", kPaint * .7f, Vec3(.66f, .52f, .20f), .28f);
        // Lower walls either side, one arch each, up to the lean-to roofs.
        for (float q : { -1.0f, 1.0f }) {
            const float u0 = std::min(q * kNave, q * kAisle), u1 = std::max(q * kNave, q * kAisle), u = .5f * (u0 + u1);
            const Open o{ u, 1.3f, 4.6f, 2.6f, 0 };
            pierced(brick, f, u0, u1, 0, kAisleY, o, .5f, kBrick, 7);
            ironWindow(f, o, .45f, 5, s.rnd() < .5f);
            brickArch(f, o);
            slab(stone, f, u - 2.9f, u + 2.9f, 1.05f, 1.3f, 0, .22f, kBand);
            facing(brick, f.n, f.at(q * kNave, kAisleY), f.at(q * kAisle, kAisleY), f.at(q * kAisle, kAisleY + .9f), f.at(q * kNave, kLeanY + .9f), kBrick);
            facing(brick, -f.n, f.at(q * kNave, kAisleY, -.4f), f.at(q * kAisle, kAisleY, -.4f), f.at(q * kAisle, kAisleY + .9f, -.4f), f.at(q * kNave, kLeanY + .9f, -.4f), kBrick);
            facing(stone, kUp, f.at(q * kNave, kLeanY + .92f, .15f), f.at(q * kAisle, kAisleY + .92f, .15f), f.at(q * kAisle, kAisleY + .92f, -.45f), f.at(q * kNave, kLeanY + .92f, -.45f), kBand);
            slab(stone, f, u0, u1, kAisleY - .2f, kAisleY + .1f, 0, .22f, kBand);
            s.wallLantern(f, q * 5.9f, 4.4f, 0, 1.2f);
            if (west) turret(s.at(kFrontA + 1.6f, -q * (kAisle - .4f)));
        }
        slab(stone, f, -kAisle, -4.6f, 0, .8f, 0, .3f, kBand * .85f);
        slab(stone, f, 4.6f, kAisle, 0, .8f, 0, .3f, kBand * .85f);
        s.light(f.at(0, 5.2f, 2.0f), 280, 18);
    }

    void turret(const Vec3& p) {
        const float h = 2.6f;
        const std::vector<Vec3> r = rect(p - Vec3(h, 0, h), p + Vec3(h, 0, h));
        for (size_t e = 0; e < 4; ++e) {
            const Face f = Face::between(r[e], r[(e + 1) % 4]);
            panel(brick, f, 0, 2 * h, 0, 12.0f, 0, kBrick);
            for (float u : { .4f, 2 * h - .4f }) slab(brick, f, u - .4f, u + .4f, .8f, 17.4f, 0, .16f, kBrick);
            const Open slit{ h, 7.4f, 9.6f, .45f, 0 };
            infill(metal, f, slit, .02f, kGlass, 4);
            surround(s.fineAt(f.o, NySkin::Brick), f, slit, 0, .26f, 0, .12f, kBrickDark, 4);
            for (float q : { -.85f, .85f }) {
                const Open o{ h + q, 13.0f, 15.4f, .6f, 0 };
                pierced(brick, f, q < 0 ? 0 : h, q < 0 ? h : 2 * h, 12.0f, 17.4f, o, .4f, kBrick, 5);
                infill(metal, f, o, -.4f, Vec3(.02f, .02f, .02f), 5);
                Mesh& m = s.fineAt(f.o, NySkin::Wood);
                for (float y = 13.2f; y < 15.6f; y += .4f) facing(m, f.n + kUp, f.at(h + q - .6f, y, -.1f), f.at(h + q + .6f, y, -.1f), f.at(h + q + .6f, y + .3f, -.35f), f.at(h + q - .6f, y + .3f, -.35f), kPaint);
                surround(s.fineAt(f.o, NySkin::Brick), f, o, 0, .22f, 0, .1f, kBrickDark, 5);
            }
            blocks(s.fineAt(f.o, NySkin::Brick), f, 0, 2 * h, 17.0f, 17.4f, .1f, .34f, .24f, .5f, kBrickDark);
        }
        sweep(stone, r, true, 0, { { .3f, 0 }, { .3f, .75f }, { .16f, .85f } }, kBand * .85f);
        sweep(stone, r, true, 11.8f, { { 0, 0 }, { .3f, .05f }, { .3f, .35f }, { 0, .45f } }, kBand);
        sweep(stone, r, true, 17.4f, corniceProfile(.7f, .75f), kBand);
        const Vec3 top = p + kUp * 18.05f;
        spire(metal, top, (h + .5f) * 1.41421f, 6.2f, 4, kVerdigris, 0);
        lathe(metal, top + kUp * 5.6f, { { .3f, 0 }, { .35f, .3f }, { .1f, .5f }, { .08f, 1.8f }, { .2f, 2.0f }, { 0, 2.3f } }, kVerdigris, 8);
        for (const Vec3& n : { kWest, kEast, kNorth, kSouth }) {     // little dormers on the pyramid
            const Face f(top + n * 2.35f, n);
            slab(metal, f, -.55f, .55f, .3f, 1.5f, -1.0f, 0, kVerdigris * .85f);
            raking(metal, f, -.75f, .75f, 1.45f, 2.1f, .12f, -1.4f, .15f, kVerdigris);
            gable(metal, f, -.55f, .55f, 1.5f, 2.05f, 0, kVerdigris * .85f);
            infill(metal, f, Open{ 0, .5f, 1.0f, .28f, 0 }, .02f, kIron * .5f, 4);
        }
        s.solid(p.x - s.b.x0 - h, p.x - s.b.x0 + h, p.z - s.zc - h, p.z - s.zc + h, 0, 18.0f);
    }

    void docks() {
        // A platform at tailboard height along the north side, under a flat iron canopy.
        const float a0 = kFrontA + 16.5f, a1 = kBackA - 16.5f, w0 = kAisle, w1 = kAisle + 2.8f, h = 1.1f;
        const Face f(s.at(0, w1), kNorth);                 // u runs west: -a
        slab(stone, f, -a1, -a0, 0, h, -2.8f, 0, Vec3(.36f, .35f, .33f));
        s.solid(a0, a1, w0, w1, 0, h);
        for (float a = a0 + 1.5f; a < a1; a += 3.0f) slab(s.tinyAt(f.at(-a, 0), NySkin::Metal), f, -a - .25f, -a + .25f, .45f, 1.0f, 0, .14f, Vec3(.03f, .03f, .03f));
        slab(s.midAt(f.at(-50, 0), NySkin::Metal), f, -a1, -a0, h - .12f, h + .01f, 0, .05f, Vec3(.45f, .33f, .05f));
        for (float e : { a0, a1 }) s.stairs(Face(s.at(e, .5f * (w0 + w1)), e < 60 ? kWest : kEast), -1.2f, 1.2f, 6, h / 6.0f, .3f, Vec3(.36f, .35f, .33f));
        const float y = 4.9f;
        for (int k = 0; k < 2; ++k) {
            const float c0 = lerpf(a0, a1, .5f * (float)k), c1 = lerpf(a0, a1, .5f * (float)(k + 1));
            block(s.big(NySkin::Metal), s.at(.5f * (c0 + c1), w0 + 2.1f, y), Vec3(.5f * (c1 - c0), 0, 0), kUp * .1f, Vec3(0, 0, 2.1f), kPaint);
            slab(s.midAt(s.at(.5f * (c0 + c1), w0), NySkin::Metal), Face(s.at(0, w0 + 4.2f), kNorth), -c1, -c0, y - .3f, y + .16f, 0, .06f, kPaint * 1.3f);
        }
        for (float a = a0 + 2; a < a1; a += 6.0f) {       // hung on rods from the wall
            beam(s.midAt(s.at(a, w0), NySkin::Ironwork), s.at(a, w0 + .1f, 7.2f), s.at(a, w0 + 3.9f, y + .1f), .03f, kIron);
            box(s.mid.at(s.at(a, w0)).glow, s.at(a, w0 + 1.6f, y - .16f), Vec3(.16f, .05f, .16f), kLampWarm);
        }
        for (float a : { a0 + 8, .5f * (a0 + a1), a1 - 8 }) s.light(s.at(a, w0 + 2.4f, y - .4f), 240, 17);
        const Face wall(s.at(0, w0), kNorth);
        const float bay = (kBackA - kFrontA) / (float)kBays;
        const char* const goods[] = { "FISH", "MEAT", "EGGS", "ICE", "ROOTS", "GRAIN" };
        for (int i = 3, k = 0; i < 14; i += 2, ++k) sign(wall, -(kFrontA + bay * ((float)i + .5f)), 4.62f - 2.2f + 2.75f, .3f, goods[k], kBrickDark * .4f, kCream, .2f);
        // What waits on the platform.
        for (int i = 0; i < 9; ++i) {
            const float a = lerpf(a0 + 3, a1 - 3, (float)i / 8.0f) + s.rnd();
            if (i % 3 == 2) barrels(s.at(a, w0 + .7f, h), 3); else crates(s.at(a, w0 + .75f, h), 2 + i % 3);
        }
        s.paving(a0 - 6, a1 + 6, w1, s.half - .4f, Vec3(.20f, .20f, .205f));
        truck(s.at(a0 + 11.0f, w1 + 3.4f), kEast, Vec3(.60f, .57f, .48f), "HALE FISH");
        truck(s.at(a1 - 15.0f, w1 + 3.2f), kWest, Vec3(.10f, .24f, .18f), "DELL FARMS");
        for (float a = a0 - 5; a < a1 + 6; a += 9.5f) s.bollards(s.at(a, s.half - .6f), s.at(a + 2.0f, s.half - .6f), 2.0f);
    }

    void crates(const Vec3& p, int n) {
        Mesh& m = s.tinyAt(p, NySkin::Wood);
        float y = 0;
        for (int i = 0; i < n; ++i) {
            const float turn = .5f * (s.rnd() - .5f), h = .17f + .05f * s.rnd();
            const Vec3 x(std::cos(turn), 0, std::sin(turn)), z(-x.z, 0, x.x), c = p + kUp * (y + h);
            block(m, c, x * .42f, kUp * (h - .02f), z * .30f, kOak * (1.6f + .8f * s.rnd()));
            for (float q : { -.5f, .5f }) for (float e : { -1.0f, 1.0f }) block(m, c + kUp * (q * h) + z * (e * .305f), x * .44f, kUp * (.35f * h), z * .012f, kOak * 2.4f);
            y += 2 * h;
        }
        s.out.solid(p + kUp * (.5f * y), Vec3(.45f, .5f * y, .36f), Surface::Wood);
    }
    void barrels(const Vec3& p, int n) {
        for (int i = 0; i < n; ++i) {
            const Vec3 c = p + Vec3(.66f * (float)i, 0, .12f * (float)(i % 2));
            lathe(s.tinyAt(p, NySkin::Wood), c, { { .24f, 0 }, { .31f, .3f }, { .31f, .55f }, { .24f, .85f }, { .22f, .85f }, { .22f, .8f }, { 0, .8f } }, kOak * 1.7f, 10);
            for (float y : { .12f, .34f, .52f, .74f }) lathe(s.tinyAt(p, NySkin::Ironwork), c, { { y < .2f || y > .7f ? .285f : .325f, y - .025f }, { y < .2f || y > .7f ? .285f : .325f, y + .025f } }, kIron, 10);
        }
        s.out.solid(p + Vec3(.33f * (float)(n - 1), .42f, .06f), Vec3(.33f * (float)n, .42f, .36f), Surface::Wood);
    }

    void truck(const Vec3& p, const Vec3& dir, const Vec3& col, const char* name) {
        // A small box van, 6.2 m, standing with its wheels on the apron.
        const Vec3 r = cross(kUp, dir);
        Mesh& m = s.midAt(p, NySkin::Metal);
        auto at = [&](float x, float y, float z) { return p + r * x + kUp * y + dir * z; };
        block(m, at(0, .62f, 0), r * .55f, kUp * .10f, dir * 3.0f, kIron);
        block(m, at(0, 1.95f, -.95f), r * 1.08f, kUp * 1.2f, dir * 2.15f, col);
        for (float y : { .78f, 3.12f }) block(m, at(0, y, -.95f), r * 1.11f, kUp * .05f, dir * 2.18f, kTin);
        // Cab: an outline seen from the side, pulled across.
        const P2 cab[7] = { { 1.3f, .7f }, { 3.05f, .7f }, { 3.05f, 1.35f }, { 2.75f, 1.5f }, { 2.25f, 2.35f }, { 1.3f, 2.4f }, { 1.3f, .7f } };
        for (int i = 0; i < 6; ++i) {
            const P2 a = cab[i], b = cab[i + 1];
            const Vec3 out = dir * (b.y - a.y) - kUp * (b.x - a.x);
            facing(m, out, at(-1, a.y, a.x), at(1, a.y, a.x), at(1, b.y, b.x), at(-1, b.y, b.x), i == 3 ? kGlass : col * .8f);
            for (float q : { -1.0f, 1.0f }) tri(m, r * q, at(q, 1.35f, 2.0f), at(q, a.y, a.x), at(q, b.y, b.x), col * .8f);
        }
        for (float q : { -1.0f, 1.0f }) {
            const Face side(at(q * 1.0f, 0, 0), r * q);
            const float d = dot(side.u, dir);
            facing(m, side.n, side.at(d * 1.45f, 1.5f, .02f), side.at(d * 2.6f, 1.5f, .02f), side.at(d * 2.2f, 2.2f, .02f), side.at(d * 1.45f, 2.25f, .02f), kGlass);
            text(s.midAt(p, NySkin::Plaster), side, -d * .95f, 1.95f, .42f, name, col.x > .4f ? Vec3(.10f, .16f, .34f) : kCream, .08f, .10f);
            for (float z : { 2.25f, -1.95f }) {
                rod(m, at(q * .72f, .42f, z), at(q * 1.02f, .42f, z), .42f, .42f, Vec3(.025f, .025f, .027f), 14);
                rod(m, at(q * 1.0f, .42f, z), at(q * 1.04f, .42f, z), .22f, .2f, kTin * 1.6f, 10);
            }
            block(m, at(q * .72f, 1.0f, 3.06f), r * .14f, kUp * .10f, dir * .03f, Vec3(.6f, .6f, .56f));
        }
        block(m, at(0, .55f, 3.1f), r * .98f, kUp * .09f, dir * .06f, kTin * 1.3f);
        const Vec3 half3(std::fabs(dir.x) * 3.1f + std::fabs(r.x) * 1.1f, 1.55f, std::fabs(dir.z) * 3.1f + std::fabs(r.z) * 1.1f);
        s.out.solid(p + kUp * 1.6f, half3, Surface::ThinMetal);
    }

    // A stall: trestle with a tilted bed of boxes, a striped cloth on four poles.
    void stall(const Vec3& p, const Vec3& dir, int kind, const char* words = nullptr) {
        const Face f(p, dir);
        const Vec3 cloth = kCloths[kind % 6];
        Mesh& wood = s.tinyAt(p, NySkin::Wood);
        Mesh& goods = s.tinyAt(p, NySkin::Plaster);
        Mesh& roof = s.midAt(p, NySkin::Plaster);
        for (float u : { -1.45f, 1.45f }) {
            rod(s.midAt(p, NySkin::Ironwork), f.at(u, 0, .75f), f.at(u, 2.25f, .75f), .03f, .03f, kIron * 2, 6);
            rod(s.midAt(p, NySkin::Ironwork), f.at(u, 0, -.85f), f.at(u, 2.65f, -.85f), .03f, .03f, kIron * 2, 6);
        }
        const int stripes = 8;
        for (int i = 0; i < stripes; ++i) {
            const float u0 = -1.6f + 3.2f * (float)i / (float)stripes, u1 = u0 + 3.2f / (float)stripes;
            const Vec3 col = i & 1 ? kCream : cloth, a = f.at(u0, 2.25f, 1.05f), b = f.at(u1, 2.25f, 1.05f), c = f.at(u1, 2.72f, -.95f), e = f.at(u0, 2.72f, -.95f), v = kUp * -.24f;
            facing(roof, kUp, a, b, c, e, col);
            facing(roof, -kUp, a, b, c, e, col * .6f);
            facing(roof, f.n, a, b, b + v, a + v, col);
            facing(roof, -f.n, a, b, b + v, a + v, col * .6f);
        }
        // The front board hangs to the ground in cloth; boxes lie on a slope above it.
        slab(s.midAt(p, NySkin::Plaster), f, -1.4f, 1.4f, .05f, .74f, .1f, .62f, cloth * .6f);
        const Vec3 fruit[8] = { { .55f, .08f, .05f }, { .60f, .32f, .04f }, { .22f, .38f, .08f }, { .62f, .52f, .10f }, { .28f, .08f, .20f }, { .40f, .24f, .12f }, { .52f, .50f, .42f }, { .14f, .28f, .10f } };
        for (int row = 0; row < 2; ++row)
            for (int i = 0; i < 4; ++i) {
                const float u = -1.05f + .7f * (float)i, d = .42f - .46f * (float)row, y = .84f + .17f * (float)row;
                block(wood, f.at(u, y, d), f.u * .325f, kUp * .07f + f.n * .02f, f.n * .21f - kUp * .06f, kOak * 2.0f);
                const Vec3 col = fruit[(kind * 3 + i + 3 * row) % 8];
                for (int k = 0; k < 5; ++k) {
                    const float q = kind % 6 == 5 ? .125f : .105f;       // cabbages are bigger than apples
                    ball(goods, f.at(u - .2f + .2f * (float)(k % 3), y + .09f + (k < 3 ? -.03f : .03f), d + (k < 3 ? .1f : -.1f)), Vec3(q, q * .9f, q), col * (.85f + .3f * s.rnd()),  3, 5);
                }
            }
        slab(wood, f, -1.45f, 1.45f, .70f, .77f, -.3f, .66f, kOak * 1.5f);
        if (words) text(s.tinyAt(p, NySkin::Plaster), f, 0, 2.06f, std::min(.15f, .15f * 2.8f / textWidth(words, .15f)), words, kIron, 1.05f, 1.07f);
        // The scales, and stock behind.
        rod(s.tinyAt(p, NySkin::Ironwork), f.at(1.0f, 2.45f, .1f), f.at(1.0f, 1.75f, .1f), .008f, .008f, kIron, 4);
        lathe(s.tinyAt(p, NySkin::Metal), f.at(1.0f, 1.62f, .1f), { { .03f, 0 }, { .19f, .06f }, { .19f, .09f }, { 0, .03f } }, kTin * 1.6f, 8);
        disc(s.tinyAt(p, NySkin::Metal), f, 1.0f, 1.92f, .1f, .13f, kCream, 8);
        solidStall(f);
    }
    void solidStall(const Face& f) { s.solid(f, -1.45f, 1.45f, 0, .95f, -.3f, .66f, Surface::Wood); }

    void flowerStand(const Vec3& p) {
        Mesh& m = s.tinyAt(p, NySkin::Metal);
        const Vec3 bloom[5] = { { .65f, .10f, .16f }, { .70f, .55f, .10f }, { .55f, .30f, .55f }, { .75f, .70f, .62f }, { .70f, .32f, .10f } };
        for (int i = 0; i < 12; ++i) {
            const int row = i / 4;
            const Vec3 c = p + Vec3(.42f * (float)row, .22f * (float)row, -.75f + .5f * (float)(i % 4));
            if (row) box(s.tinyAt(p, NySkin::Wood), p + Vec3(.42f * (float)row, .11f * (float)row, 0), Vec3(.21f, .11f * (float)row, 1.0f), kOak * 1.6f);
            lathe(m, c, { { .11f, 0 }, { .15f, .34f }, { .14f, .34f }, { 0, .3f } }, kTin * 1.5f, 7);
            ball(s.tinyAt(p, NySkin::Grass), c + kUp * .46f, Vec3(.17f, .17f, .17f), Vec3(.20f, .42f, .13f), 3, 6);
            for (int k = 0; k < 7; ++k) { const float a = .9f * (float)k; ball(s.tinyAt(p, NySkin::Plaster), c + Vec3(std::sin(a) * .13f, .60f + .05f * (float)(k % 3), std::cos(a) * .13f), Vec3(.055f, .045f, .055f), bloom[(i * 2 + row) % 5], 2, 5); }
        }
        s.out.solid(p + Vec3(.42f, .4f, 0), Vec3(.63f, .4f, 1.0f), Surface::Wood);
    }

    void handCart(const Vec3& p, const Vec3& dir) {
        const Face f(p, dir);
        Mesh& w = s.tinyAt(p, NySkin::Wood);
        slab(w, f, -.55f, .55f, .55f, .62f, -.95f, .95f, kOak * 1.8f);
        for (float q : { -1.0f, 1.0f }) {
            slab(w, f, q * .53f - .02f, q * .53f + .02f, .62f, .85f, -.95f, .95f, kPaint);
            rod(w, f.at(q * .45f, .6f, -.95f), f.at(q * .45f, .85f, -1.7f), .025f, .025f, kOak * 1.8f, 6);
            const Face side(f.at(q * .62f, 0), f.u * q), in(f.at(q * .62f, 0), f.u * -q);
            for (const Face* g : { &side, &in }) { ring(s.tinyAt(p, NySkin::Wood), *g, 0, .42f, .36f, .42f, -.02f, .03f, kPaint * 1.5f, 14, false); for (int k = 0; k < 4; ++k) { const float a = PI * (float)k / 4.0f; bar(w, *g, -std::sin(a) * .37f, .42f - std::cos(a) * .37f, std::sin(a) * .37f, .42f + std::cos(a) * .37f, .015f, -.01f, .02f, kPaint * 1.5f); } }
        }
        s.solid(f, -.62f, .62f, 0, .85f, -.95f, .95f, Surface::Wood);
    }

    void outside() {
        const Vec3 setts(.30f, .285f, .27f);
        s.paving(.4f, kFrontA, -31, 31, setts);
        s.joints(.4f, kFrontA, -31, 31, 3.1f, setts * .7f);
        s.paving(kFrontA, s.len - .4f, -31, -kAisle, setts * 1.1f);
        // The street of stalls along the south side, their backs to the kerb.
        const char* const words[] = { "APPLES", "MOORE AND SON", "SQUASH", "GREENS", "PLUMS 5", "HERBS" };
        const float bay = (kBackA - kFrontA) / (float)kBays;
        for (int i = 0; i < 16; ++i) {
            const float a = kFrontA + 4.0f + 6.2f * (float)i;
            stall(s.at(a, -28.0f), kNorth, i, words[i % 6]);
            if (i % 3 == 1) crates(s.at(a + 2.4f, -28.4f), 3);
            if (i % 4 == 2) barrels(s.at(a + 2.2f, -28.6f), 2);
        }
        const Face wall(s.at(kFrontA, -kAisle), kSouth);
        const char* const shops[] = { "OYSTERS", "BREAD", "CHEESE", "SPICES" };
        for (int i = 2, k = 0; i < kBays; i += 4, ++k) {
            const float u = bay * ((float)i + .5f);
            s.awning(wall, u - 2.6f, u + 2.6f, 5.0f, 1.0f, 2.2f, kCloths[k], kCream);
            sign(wall, u, 5.6f + 1.1f, .42f, shops[k], kPaint * .7f, Vec3(.66f, .52f, .20f), .3f);
        }
        for (float a = kFrontA + 14; a < kBackA; a += 23.0f) s.lampPost(s.at(a, -30.4f), 4.2f, 2);
        // Before the front: flowers, a cart, tables, trees, a kiosk for the paper.
        for (float q : { -1.0f, 1.0f }) {
            flowerStand(s.at(9.5f, q * 9.5f));
            flowerStand(s.at(9.5f, q * 12.4f));
            handCart(s.at(6.0f, q * 15.8f), Vec3(-1, 0, 0));
            s.treePit(s.at(4.5f, q * 21.0f), 8.0f, 2.4f);
            s.bench(s.at(8.5f, q * 21.0f), kWest);
            s.lampPost(s.at(4.0f, q * 6.5f), 4.2f, 3);
            stall(s.at(11.0f, q * 26.5f), kWest, q > 0 ? 3 : 5, q > 0 ? "HONEY" : "CABBAGE");
        }
        for (int i = 0; i < 4; ++i) s.cafeTable(s.at(4.0f + 3.4f * (float)(i % 2), 24.6f + 3.4f * (float)(i / 2)), kCloths[i], i % 3 == 0);
        s.kiosk(s.at(4.5f, -27.0f), kWest, "OYSTER BAR", kPaint);
        s.bollards(s.at(.8f, -19), s.at(.8f, 19), 2.24f);
        s.cycleRack(s.at(3.2f, 12.0f), kWest, 5);
    }

    void yard() {
        const Vec3 setts(.27f, .26f, .25f);
        s.paving(kBackA, s.len - .4f, -kAisle, 31, setts);
        s.joints(kBackA + 1, s.len - .4f, -kAisle, 31, 4.0f, setts * .7f);
        // The ice house: blind arcades, a corbelled cornice, a tall chimney.
        const float a0 = 144, a1 = 171, w0 = -20, w1 = 0, h = 11.0f;
        const std::vector<Vec3> plan = rect(s.at(a0, w0), s.at(a1, w1));
        for (size_t e = 0; e < 4; ++e) {
            const Face f = Face::between(plan[e], plan[(e + 1) % 4]);
            const float run = length(plan[(e + 1) % 4] - plan[e]);
            const int n = (int)std::lround(run / 4.0f);
            const float bay = run / (float)n;
            for (int i = 0; i < n; ++i) {
                const float u = bay * ((float)i + .5f);
                const Open o{ u, .8f, 6.6f, .36f * bay, 0 };
                pierced(brick, f, bay * (float)i, bay * (float)(i + 1), 0, h, o, .28f, kBrick, 6);
                infill(brick, f, o, -.28f, kBrickDark, 6);
                surround(s.fineAt(f.at(u, 6), NySkin::Brick), f, o, 0, .26f, 0, .1f, kBrickDark, 6, false);
                const bool door = e == 3 && (i == 1 || i == 3);
                if (door) { slab(s.midAt(f.at(u, 1), NySkin::Wood), f, u - 1.15f, u + 1.15f, .05f, 2.9f, -.28f, -.12f, kPaint); for (float y : { .6f, 2.2f }) slab(s.midAt(f.at(u, 1), NySkin::Metal), f, u - 1.15f, u + .6f, y, y + .1f, -.12f, -.08f, kIron); }
                else { const Open w{ u, 2.2f, 3.8f, .55f, -1 }; infill(metal, f, w, -.26f, kGlass); for (int k = -1; k < 2; ++k) slab(s.tinyAt(f.at(u, 3), NySkin::Ironwork), f, u + .3f * (float)k - .02f, u + .3f * (float)k + .02f, 2.2f, 3.8f, -.24f, -.2f, kIron); surround(s.fineAt(f.at(u, 3), NySkin::Stone), f, w, 0, .14f, -.28f, -.18f, kBand); }
                slab(stone, f, u - .2f, u + .2f, 6.6f + .36f * bay, 7.2f + .36f * bay, 0, .2f, kBand);
            }
            blocks(s.fineAt(f.at(0, h), NySkin::Brick), f, 0, run, h - .6f, h - .1f, 0, .26f, .26f, .55f, kBrickDark);
        }
        sweep(stone, plan, true, 0, { { .2f, 0 }, { .2f, .7f }, { 0, .8f } }, kBand * .8f);
        sweep(stone, plan, true, h - .1f, { { 0, 0 }, { .35f, .05f }, { .35f, .4f }, { 0, .42f }, { 0, 1.1f }, { .1f, 1.1f }, { .1f, 1.3f }, { -.35f, 1.3f }, { -.35f, .2f } }, kBand);
        lid(brick, plan, h + .1f, kRoofDark);
        s.solid(a0, a1, w0, w1, 0, h + 1);
        const Face lane(s.at(a0, -10), kWest);
        sign(lane, 0, 9.3f, .75f, "ICE AND COLD STORE", kBrickDark * .5f, kCream, .12f);
        s.awning(lane, -8.6f, -1.6f, 4.3f, .7f, 2.0f, kCloths[2], kCream);
        s.awning(lane, 1.6f, 8.6f, 4.3f, .7f, 2.0f, kCloths[2], kCream);
        s.light(lane.at(0, 3.8f, 1.2f), 220, 15);
        const Vec3 st = s.at(166, -15, h);
        box(brick, st + kUp * 1.5f, Vec3(1.7f, 1.5f, 1.7f), kBrick);
        lathe(brick, st, { { 1.45f, 3.0f }, { 1.05f, 17.0f }, { 1.3f, 17.4f }, { 1.3f, 18.0f }, { 1.45f, 18.2f }, { 1.45f, 18.7f }, { .9f, 18.8f }, { .9f, 17.5f } }, kBrick, 18);
        for (float y : { 6.0f, 10.0f, 14.0f }) lathe(s.fineAt(st, NySkin::Ironwork), st, { { 1.47f - .0285f * (y - 3), y }, { 1.51f - .0285f * (y - 3), y + .02f }, { 1.51f - .0285f * (y - 3), y + .16f } }, kIron, 18);
        for (float x : { 149.0f, 155.0f, 161.0f }) {     // condensers on the roof
            const Vec3 p = s.at(x, -7, h);
            box(s.fineAt(p, NySkin::Metal), p + kUp * 1.1f, Vec3(2.0f, .8f, 1.4f), kTin * 1.3f);
            for (float q : { -.95f, .95f }) lathe(s.fineAt(p, NySkin::Metal), p + Vec3(q, 1.9f, 0), { { .75f, 0 }, { .75f, .35f }, { .62f, .35f }, { 0, .1f } }, kTin * .7f, 12);
        }
        tank(s.at(127.5f, -13.5f));
        // Three rows of stalls in the open part, lanes between them.
        int k = 0;
        const char* const words[] = { "ONIONS", "EGGS", "PEARS", "MUSHROOMS" };
        for (float w : { 7.0f, 14.5f, 24.5f })
            for (float a = 125; a < 170; a += 7.4f) { stall(s.at(a, w), w < 10 || w > 20 ? kSouth : kNorth, k * 5 + 1, words[k % 4]); ++k; }
        for (float a : { 132.0f, 146.8f, 161.6f }) { s.lampPost(s.at(a, 19.4f), 4.4f, 2); crates(s.at(a - 3.7f, 24.6f), 3); barrels(s.at(a - 4.2f, 14.0f), 2); }
        for (float a = 124; a < 174; a += 9.8f) s.treePit(s.at(a, 29.2f), 8.0f, 2.3f);
        handCart(s.at(139.0f, 1.8f), kSouth);
        handCart(s.at(121.5f, 17.0f), kEast);
        // First Avenue: a gateway of iron letters over the way in.
        const Face gate(s.at(s.len - 1.0f, 15.0f), kEast);
        for (float q : { -5.2f, 5.2f }) {
            const Vec3 p = gate.at(q, 0);
            sweep(brick, rect(p - Vec3(.55f, 0, .55f), p + Vec3(.55f, 0, .55f)), true, 0, { { .1f, 0 }, { .1f, .5f }, { 0, .6f }, { 0, 4.4f } }, kBrick);
            sweep(stone, rect(p - Vec3(.55f, 0, .55f), p + Vec3(.55f, 0, .55f)), true, 4.4f, { { 0, 0 }, { .16f, .1f }, { .16f, .35f }, { -.5f, .8f } }, kBand);
            s.solid(s.len - 1.55f, s.len - .45f, 15.0f - q - .55f, 15.0f - q + .55f, 0, 4.8f);
            s.wallLantern(gate, q, 3.4f, .55f, 1.0f);
        }
        Mesh& iron = s.midAt(gate.o, NySkin::Metal);
        for (float y : { 4.5f, 5.7f }) slab(iron, gate, -4.7f, 4.7f, y, y + .1f, -.05f, .05f, kPaint);
        for (int i = 0; i <= 10; ++i) bar(iron, gate, -4.7f + .94f * (float)i, 4.5f, -4.7f + .94f * (float)i, 5.8f, .025f, -.02f, .02f, kPaint);
        text(iron, gate, 0, 4.72f, .82f, "TANNERY YARD", Vec3(.62f, .48f, .18f), .05f, .13f);
        s.fence(s.at(s.len - 1, 20.8f), s.at(s.len - 1, 30.8f), 2.2f);
        s.fence(s.at(s.len - 1, .6f), s.at(s.len - 1, 9.2f), 2.2f);
        for (float w : { -27.0f, -23.5f }) s.bench(s.at(150.0f, w), w < -25 ? kNorth : kSouth);
        for (float a : { 128.0f, 139.0f, 161.0f, 172.0f }) s.treePit(s.at(a, -28.0f), 8.5f, 2.5f);
        s.lampPost(s.at(155.0f, -25.5f), 4.2f, 2);
        s.cycleRack(s.at(133.5f, -26.5f), kSouth, 6);
        s.kiosk(s.at(145.0f, -27.5f), kSouth, "CHOWDER", kCloths[2]);
    }

    void tank(const Vec3& p) {
        // Riveted steel on four braced legs, with the market's name round it.
        const float leg = 13.0f, r = 3.4f, high = 5.6f, foot = 2.9f, head = 2.2f;
        auto post = [&](int i, float t) { const float x = i == 0 || i == 3 ? -1.0f : 1.0f, z = i < 2 ? -1.0f : 1.0f, k = lerpf(foot, head, t); return p + Vec3(x * k, leg * t, z * k); };
        for (int i = 0; i < 4; ++i) {
            beam(metal, post(i, 0), post(i, 1), .17f, kIron * 1.6f);
            box(stone, post(i, 0) + kUp * .25f, Vec3(.5f, .25f, .5f), kBand * .7f);
            s.out.solid(post(i, 0) + kUp * 2.0f, Vec3(.4f, 2.0f, .4f), Surface::Metal);
            for (int k = 0; k < 3; ++k) {
                const float t0 = (float)k / 3.0f, t1 = (float)(k + 1) / 3.0f;
                beam(metal, post(i, t1), post((i + 1) % 4, t1), .09f, kIron * 1.6f);
                beam(s.fineAt(p, NySkin::Ironwork), post(i, t0 + .02f), post((i + 1) % 4, t1), .035f, kIron * 1.6f);
                beam(s.fineAt(p, NySkin::Ironwork), post((i + 1) % 4, t0 + .02f), post(i, t1), .035f, kIron * 1.6f);
            }
        }
        const Vec3 b = p + kUp * leg, paint(.36f, .13f, .09f);
        lathe(metal, b, { { 0, -.9f }, { 1.8f, -.6f }, { r, .3f }, { r, high }, { r + .35f, high }, { r * .5f, high + 1.35f }, { .3f, high + 1.8f }, { .3f, high + 2.2f }, { 0, high + 2.3f } }, paint, 24);
        for (float y : { .3f, 2.0f, 3.9f, 5.5f }) lathe(s.fineAt(p, NySkin::Metal), b, { { r, y - .06f }, { r + .06f, y - .05f }, { r + .06f, y + .05f }, { r, y + .06f } }, paint * .7f, 24);
        rod(metal, p, b + kUp * -.8f, .22f, .22f, kIron * 1.6f, 10);
        // A walk round the foot of the tank, a ladder up one leg.
        for (float y : { .25f, 1.25f }) lathe(s.fineAt(p, NySkin::Ironwork), b, { { r + .85f, y - .03f }, { r + .9f, y }, { r + .85f, y + .03f }, { r + .8f, y } }, kIron * 1.6f, 24);
        lathe(metal, b, { { r, .2f }, { r + .9f, .2f } }, kIron * 1.6f, 24);
        lathe(metal, b, { { r + .9f, .26f }, { r, .26f } }, kIron * 1.6f, 24);
        for (int i = 0; i < 24; ++i) { const float a = TWO_PI * (float)i / 24.0f; const Vec3 d = Vec3(std::sin(a), 0, std::cos(a)) * (r + .85f); beam(s.fineAt(p, NySkin::Ironwork), b + d + kUp * .25f, b + d + kUp * 1.25f, .025f, kIron * 1.6f); }
        const Vec3 l0 = post(0, .02f) - Vec3(.3f, 0, 0), l1 = post(0, 1) - Vec3(.3f, 0, 0), z(0, 0, .22f);
        Mesh& m = s.fineAt(p, NySkin::Metal);
        for (float q : { -1.0f, 1.0f }) beam(m, l0 + z * q, l1 + z * q, .025f, kIron * 1.6f);
        for (int i = 0; i < 36; ++i) { const Vec3 c = lerp(l0, l1, ((float)i + .5f) / 36.0f); beam(m, c - z, c + z, .014f, kIron * 1.6f); }
        // Letters set on the curve one by one, on the west and the east.
        const char* const word = "TANNERY";
        for (float half2 : { 0.0f, 1.0f })
            for (int i = 0; i < 7; ++i) {
                const float a = -.5f * PI + PI * half2 + .29f * (float)(3 - i);
                const Vec3 n(std::sin(a), 0, std::cos(a));
                const char one[2] = { word[i], 0 };
                text(s.fineAt(p, NySkin::Plaster), Face(b + n * (r * .985f), n), 0, 2.35f, 1.15f, one, kCream, .02f, .12f);
            }
    }
};
} // namespace

void market(const NewYork& city, NyDetail& out) {
    Site s(city, NySite::Market, out);
    Hall h(s);
    h.aisles();
    h.monitor();
    h.front(true);
    h.front(false);
    h.docks();
    h.outside();
    h.yard();
    s.name("Tannery Market", s.at(67, 0));
    s.done();
}

} // namespace nyb
} // namespace pm
