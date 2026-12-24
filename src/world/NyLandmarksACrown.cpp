// The Castellane Tower: Art Deco, 1929, white brick with bands of grey, and a
// crown of steel: arches stacked inside one another on all four sides, each cut
// with triangular windows that burn at night. Front (u) on the avenue, 63 m.
#include "NyLandmarksA.h"
#include "NyLandmarksAKit.h"
#include <algorithm>

namespace pm { namespace nya {
using namespace nymesh;
namespace {

const Vec3 kWhite(.64f, .62f, .57f), kGrey(.21f, .21f, .215f), kShine(.60f, .62f, .64f);
const float kRootY = 176.0f;                        // where the crown starts

Grid brickGrid() {
    Grid g;
    g.bay = 3.3f; g.pier = 1.35f; g.pierOut = .12f; g.panes = 1; g.sill = .95f; g.head = .5f; g.spanOut = 0; g.glassIn = .30f; g.lit = .34f;
    g.pierSkin = g.spanSkin = NySkin::Stone; g.pierCol = kWhite; g.spanCol = kGrey;
    return g;
}

// One wall of the shaft: a middle of upright lines, dark between, and ends where
// the bands run round the corner instead.
void shaftWall(Site& s, const Face& f, float y0, float y1, int floors, float corner, int sash) {
    Grid mid = brickGrid();
    mid.pierOut = .35f; mid.sash = sash; mid.ribs = sash ? 3 : 0; mid.spanSkin = NySkin::Metal; mid.spanCol = Vec3(.24f, .25f, .26f);
    windowWall(s, f, corner, f.len - corner, y0, y1, floors, mid, 0, 0);
    SimpleMeshData &brick = s.of(NySkin::Stone), &metal = s.of(NySkin::Metal);
    const float fh = (y1 - y0) / (float)floors;
    for (int e = 0; e < 2; ++e) {
        const float a = e ? f.len - corner : 0, b = a + corner, w = 1.55f, c = .5f * (a + b);
        for (int k = 0; k < floors; ++k) {
            const float y = y0 + fh * (float)k, lo = y + .95f, hi = y + fh - .5f;
            panel(brick, f, a, b, y, lo, 0, kWhite);
            panel(brick, f, a, b, hi, y + fh, 0, kWhite);
            // The band at window height is grey, so the corner is striped.
            panel(brick, f, a, c - w, lo, hi, 0, kGrey);
            panel(brick, f, c + w, b, lo, hi, 0, kGrey);
            panel(brick, f, c - .28f, c + .28f, lo, hi, 0, kGrey);
            const bool on = s.rnd() < .34f;
            for (float q : { -1.0f, 1.0f }) {
                const float l = q < 0 ? c - w : c + .28f, r = q < 0 ? c - .28f : c + w;
                panel(on ? s.body.glow : metal, f, l, r, lo, hi, -.22f, on ? kRoom : kGlassTint);
                facing(brick, Vec3(0, 1, 0), f.at(l, lo, -.22f), f.at(r, lo, -.22f), f.at(r, lo, 0), f.at(l, lo, 0), kWhite);
                facing(brick, f.r, f.at(l, lo, -.22f), f.at(l, lo, 0), f.at(l, hi, 0), f.at(l, hi, -.22f), kGrey);
                facing(brick, -f.r, f.at(r, lo, -.22f), f.at(r, lo, 0), f.at(r, hi, 0), f.at(r, hi, -.22f), kGrey);
            }
        }
    }
}

void shaft(Site& s, float cu, float cv, float half, float y0, float y1, int floors, float corner, int sash) {
    for (int i = 0; i < 4; ++i) shaftWall(s, s.plan.wall(i, cu - half, cu + half, cv - half, cv + half), y0, y1, floors, corner, sash);
    s.solid(cu - half, cu + half, y0, y1, cv - half, cv + half);
}

// A steel coping with a zigzag under it, in place of a cornice.
void coping(Site& s, float u0, float u1, float v0, float v1, float y, float size) {
    band(s.of(NySkin::Metal), s.plan, u0, u1, v0, v1, y, { { .12f, 0 }, { .35f * size, .15f * size }, { .35f * size, .5f * size }, { .2f * size, .7f * size }, { .2f * size, size }, { -.4f, size } }, kShine);
    for (int i = 0; i < 4; ++i) {
        const Face f = s.plan.wall(i, u0, u1, v0, v1);
        const float pitch = 1.3f * size;
        const int n = (int)(f.len / pitch);
        for (int k = 0; k < n; ++k) {
            const float x = f.len * ((float)k + .5f) / (float)n;
            SimpleMeshData& m = s.fine.at(f.at(x, 0, 0)).of(NySkin::Metal);
            tri(m, f.n, f.at(x - .45f * pitch, y - .1f, .17f), f.at(x + .45f * pitch, y - .1f, .17f), f.at(x, y - 1.0f * size, .17f), kShine * .9f);
            tri(m, f.n, f.at(x - .2f * pitch, y - .1f, .19f), f.at(x + .2f * pitch, y - .1f, .19f), f.at(x, y - .5f * size, .19f), kGrey);
        }
    }
}

// A hawk's head looking out from a corner: beak, brow, swept feathers. `d` is the
// way it looks, level.
void hawk(SimpleMeshData& m, const Vec3& root, const Vec3& d, float size, const Vec3& col) {
    const size_t from = m.verts.size();
    const Vec3 up(0, 1, 0), r = cross(up, d);
    auto at = [&](float x, float y, float z) { return root + r * (x * size) + up * (y * size) + d * (z * size); };
    rod(m, at(0, 0, -.6f), at(0, .25f, 1.0f), .62f * size, .46f * size, col, 14);
    blob(m, at(0, .38f, 1.25f), r * (.44f * size), up * (.42f * size), d * (.62f * size), col, 9, 14);
    // The beak, in three pieces bending down.
    const Vec3 b0 = at(0, .36f, 1.65f), b1 = at(0, .30f, 2.15f), b2 = at(0, .06f, 2.42f), b3 = at(0, -.16f, 2.44f);
    rod(m, b0, b1, .27f * size, .19f * size, col * .9f, 10);
    rod(m, b1, b2, .19f * size, .10f * size, col * .9f, 10);
    rod(m, b2, b3, .10f * size, .01f * size, col * .9f, 10);
    for (float e : { -1.0f, 1.0f }) {
        rod(m, at(e * .16f, .62f, 1.85f), at(e * .40f, .55f, 1.05f), .07f * size, .09f * size, col, 8);
        blob(m, at(e * .33f, .46f, 1.62f), r * (.08f * size), up * (.09f * size), d * (.10f * size), kGold, 5, 8);
        for (int i = 0; i < 5; ++i) {                               // feathers laid back along the neck
            const float y = .44f - .24f * (float)i;
            const Vec3 a = at(e * .42f, y, 1.05f - .06f * (float)i), b = at(e * (.70f - .03f * (float)i), y + .12f, -.85f);
            const Vec3 q = normalize(b - a), t = normalize(cross(q, r));
            block(m, (a + b) * .5f, (b - a) * .5f, t * (.12f * size), normalize(cross(q, t)) * (.035f * size), col * (i & 1 ? .9f : 1.05f));
        }
    }
    smooth(m, from, .6f);
}

// A winged urn for the lower corners.
void wingedUrn(Site& s, const Vec3& foot, const Vec3& d, float size) {
    SimpleMeshData& m = s.of(NySkin::Metal);
    const size_t from = m.verts.size();
    const Vec3 up(0, 1, 0), r = cross(up, d);
    lathe(m, foot, { { .5f * size, 0 }, { .5f * size, .15f * size }, { .25f * size, .3f * size }, { .6f * size, .75f * size }, { .72f * size, 1.2f * size }, { .55f * size, 1.6f * size },
                     { .65f * size, 1.75f * size }, { .3f * size, 2.05f * size }, { .1f * size, 2.5f * size }, { 0, 2.6f * size } }, kShine, 16);
    smooth(m, from);
    for (float e : { -1.0f, 1.0f })
        for (int i = 0; i < 4; ++i) {
            const Vec3 a = foot + up * ((.75f + .28f * (float)i) * size) + r * (e * .6f * size), b = a + r * (e * (1.9f - .32f * (float)i) * size) - d * (.9f * size) + up * ((.75f - .05f * (float)i) * size);
            const Vec3 q = normalize(b - a), t = normalize(cross(q, d));
            block(m, (a + b) * .5f, (b - a) * .5f, t * (.13f * size), normalize(cross(q, t)) * (.04f * size), kShine * (i & 1 ? .85f : 1.0f));
        }
}

struct Lobe { float half, face, spring, rise; };    // one arch of the crown, out from the axis

// Each lobe is two vaults crossing: an arch on every side with its barrel running
// back to the axis. The next one is narrower, further in and higher, so what
// shows of it is the crescent between two curves; the windows are in that.
void crown(Site& s, float cu, float cv) {
    const Plan& p = s.plan;
    SimpleMeshData& steel = s.of(NySkin::Metal);
    const Lobe lobes[] = { { 13.6f, 15.0f, 0.5f, 14.0f }, { 12.4f, 13.6f, 7.0f, 14.5f }, { 11.0f, 12.0f, 13.5f, 15.0f }, { 9.4f, 10.2f, 20.0f, 15.0f },
                           { 7.6f, 8.2f, 26.5f, 14.5f }, { 5.7f, 6.2f, 32.5f, 13.5f }, { 3.8f, 4.1f, 38.0f, 12.0f } };
    const int n = (int)(sizeof lobes / sizeof lobes[0]);
    for (int side = 0; side < 4; ++side) {
        for (int k = 0; k < n; ++k) {
            const Lobe& l = lobes[k];
            const Face f = p.wall(side, cu - l.face, cu + l.face, cv - l.face, cv + l.face);
            const Arch a{ l.face, l.half, kRootY + (k ? lobes[k - 1].spring : 0.0f), kRootY + l.spring, l.rise };
            const int seg = 30;
            NyPart& near_ = s.fine.at(f.at(l.face, 0, 0));
            archSheet(steel, f, a, 0, kShine * (k & 1 ? .84f : 1.0f), seg);
            for (int i = 0; i < seg; ++i) {
                const Vec3 q0 = archPoint(f, a, (float)i / seg, 0, 0), q1 = archPoint(f, a, (float)(i + 1) / seg, 0, 0), run = f.n * -(l.face - .2f);
                facing(steel, (q0 + q1) * .5f - f.at(l.face, a.spring - 3, 0), q0, q1, q1 + run, q0 + run, kShine * (i & 1 ? .80f : .95f));
            }
            for (float e : { -1.0f, 1.0f })
                facing(steel, f.r * e, f.at(l.face + e * l.half, a.foot, 0), f.at(l.face + e * l.half, a.spring, 0), f.at(l.face + e * l.half, a.spring, -l.face), f.at(l.face + e * l.half, a.foot, -l.face), kShine * .85f);
            // The rim: a double roll of bright steel.
            archRing(steel, f, { a.cx, a.half - .55f, a.foot, a.spring, a.rise - .55f }, .55f, 0, .32f, kShine * 1.1f, seg);
            archRing(near_.of(NySkin::Metal), f, { a.cx, a.half - .95f, a.foot, a.spring, a.rise - .95f }, .22f, 0, .16f, kShine, seg);
            // Windows: triangles pointing out along the curve, in steel frames. Their
            // size is what the arch in front leaves uncovered.
            const Lobe& in = k ? lobes[k - 1] : l;
            const int count = k == 0 ? 11 : std::max(5, 13 - k - (k & 1));
            for (int i = 0; i < count; ++i) {
                const float t = PI * ((float)i + .5f) / (float)count;
                const Vec3 out = f.r * -std::cos(t) + Vec3(0, std::sin(t), 0), tip = f.at(a.cx - std::cos(t) * (a.half - 1.3f), a.spring + std::sin(t) * (a.rise - 1.3f), .10f);
                float len = k == 0 ? 4.6f : 3.6f;
                if (k) {
                    const float bottom = lerpf(a.spring, kRootY + in.spring + in.rise, std::sin(t));     // the arch in front, roughly
                    len = clampf(tip.y - bottom - .5f + 4.0f * std::fabs(std::cos(t)), 1.5f, 4.2f);
                }
                const Vec3 w = cross(out, f.n) * (.5f * std::min(.62f * len, .72f * PI * (a.half - 1.3f - .5f * len) / (float)count));
                const Vec3 b0 = tip - out * len - w, b1 = tip - out * len + w, mid = (tip + b0 + b1) * (1.0f / 3.0f);
                auto grow = [&](const Vec3& q, float g, float d) { return mid + (q - mid) * g + f.n * d; };
                tri(steel, f.n, grow(tip, 1.22f, -.04f), grow(b0, 1.22f, -.04f), grow(b1, 1.22f, -.04f), kGrey * .5f);
                tri(s.body.glow, f.n, tip, b0, b1, Vec3(.40f, .35f, .25f));
                for (int q = 0; q < 3; ++q) {
                    const Vec3 &x = q == 0 ? tip : q == 1 ? b0 : b1, &y = q == 0 ? b0 : q == 1 ? b1 : tip;
                    beam(near_.of(NySkin::Metal), x + f.n * .05f, y + f.n * .05f, .09f, kShine * 1.1f);
                }
            }
            // Ribs between the windows, running with the sun's rays.
            for (int i = 0; i <= count; ++i) {
                const float t = PI * (float)i / (float)count;
                const Vec3 out = f.r * -std::cos(t) + Vec3(0, std::sin(t), 0), tip = f.at(a.cx - std::cos(t) * (a.half - .9f), a.spring + std::sin(t) * (a.rise - .9f), .05f);
                beam(near_.of(NySkin::Metal), tip, tip - out * (k ? 3.8f : 7.0f), .07f, kShine * 1.1f);
            }
        }
        // Inside the first arch the brickwork goes up in three round-headed lights.
        const Lobe& l = lobes[0];
        const Face f = p.wall(side, cu - l.face, cu + l.face, cv - l.face, cv + l.face);
        for (int i = -1; i <= 1; ++i) {
            const Arch a{ l.face + 3.4f * (float)i, 1.25f, kRootY + .6f, kRootY + (i ? 4.4f : 6.2f), 1.25f };
            archRing(steel, f, a, .3f, 0, .22f, kShine * 1.1f, 12);
            archSheet(s.body.glow, f, a, .08f, kRoom * 3.0f, 12);
            archBars(s.fine.at(f.at(l.face, 0, 0)).of(NySkin::Metal), f, a, 2, 1.1f, .05f, .08f, .16f, kGrey);
        }
    }
    s.solid(cu - 13, cu + 13, kRootY, kRootY + 14, cv - 13, cv + 13);
    s.solid(cu - 7, cu + 7, kRootY + 14, kRootY + 46, cv - 7, cv + 7);
    // The needle: eight sides drawn to a point, collars where its lengths join.
    const Vec3 c = p.at(cu, kRootY, cv);
    lathe(steel, c, { { 2.9f, 46 }, { 2.6f, 50.5f }, { 1.9f, 51.4f }, { 1.5f, 55 }, { 1.7f, 55.3f }, { 1.7f, 55.9f }, { 1.05f, 56.4f }, { .7f, 63 }, { .85f, 63.2f }, { .85f, 63.6f }, { .45f, 64 }, { .06f, 78 }, { 0, 78.2f } }, kShine, 8);
    for (int i = 0; i < 8; ++i) {
        const float t = TWO_PI * (float)i / 8.0f;
        const Vec3 d(std::sin(t), 0, std::cos(t)), up(0, 1, 0);
        block(steel, c + d * 2.3f + up * 49.0f, d * .6f, up * 2.6f, cross(up, d) * .09f, kShine * .9f);
    }
    ball(s.body.glow, c + Vec3(0, 64.6f, .55f), Vec3(.2f, .25f, .2f), Vec3(.8f, .05f, .03f), 4, 6);
}

// A shrine of a door: black stone leaning in as it rises, zigzag glass over it.
void entrance(Site& s, const Face& f, float c, const char* name) {
    NyPart& q = s.fine.at(f.at(c, 0, 0));
    SimpleMeshData &stone = s.of(NySkin::Stone), &m = q.of(NySkin::Metal);
    const float high = 12.4f, foot = 5.6f, top = 3.5f, deep = 1.6f;
    for (int i = 0; i < 3; ++i) {                                          // three frames, each a step in and back
        const float g = 1.25f * (float)(2 - i), d0 = -deep, d1 = .65f - .25f * (float)i, h = high + g, reach = foot + g - (foot - top) * h / high + 1.25f;
        for (float e : { -1.0f, 1.0f }) {
            const float in0 = foot + g, in1 = in0 - (foot - top) * h / high, w = 1.25f;
            facing(stone, f.n, f.at(c + e * in0, 0, d1), f.at(c + e * (in0 + w), 0, d1), f.at(c + e * (in1 + w), h, d1), f.at(c + e * in1, h, d1), kBlack * (1.0f + .35f * (float)i));
            facing(stone, f.r * -e, f.at(c + e * in0, 0, d1), f.at(c + e * in1, h, d1), f.at(c + e * in1, h, d0), f.at(c + e * in0, 0, d0), kBlack * 1.5f);
            facing(stone, f.r * e, f.at(c + e * (in0 + w), 0, d1), f.at(c + e * (in1 + w), h, d1), f.at(c + e * (in1 + w), h, d0), f.at(c + e * (in0 + w), 0, d0), kBlack * 1.5f);
        }
        bar(stone, f, c - reach, c + reach, h, h + 1.25f, d0, d1, kBlack * (1.0f + .35f * (float)i));
    }
    // Glass in the opening, its bars a zigzag from sill to head.
    const float sill = 3.6f;
    auto half = [&](float y) { return lerpf(foot, top, y / high); };
    facing(s.body.glow, f.n, f.at(c - half(sill), sill, -deep + .1f), f.at(c + half(sill), sill, -deep + .1f), f.at(c + top, high, -deep + .1f), f.at(c - top, high, -deep + .1f), kRoom * 3.0f);
    for (int k = 0; k < 7; ++k) {
        const float y = sill + .3f + 1.2f * (float)k, h = half(y + 1.2f) - .1f;
        for (int i = 0; i < 6; ++i) {
            const float a = c - h + 2 * h * (float)i / 6.0f, b = c - h + 2 * h * (float)(i + 1) / 6.0f;
            beam(m, f.at(a, y + (i & 1 ? 1.1f : 0), -deep + .2f), f.at(b, y + (i & 1 ? 0 : 1.1f), -deep + .2f), .07f, k & 1 ? kGold : kShine);
        }
    }
    for (int i = -2; i <= 2; ++i) beam(m, f.at(c + 1.7f * (float)i, sill, -deep + .16f), f.at(c + 1.1f * (float)i, high, -deep + .16f), .06f, kShine);
    bar(stone, f, c - half(3.0f), c + half(3.0f), 3.0f, sill, -deep, -.55f, kBlack);
    letters(m, f, c, 3.12f, .40f, name, -.5f, kShine);
    doors(s, f, c - 4.8f, c + 4.8f, 0, 3.0f, 6, -deep + .06f, kShine * .8f);
    for (float e : { -1.0f, 1.0f }) {                                     // light columns either side
        bar(m, f, c + e * 5.1f - .16f, c + e * 5.1f + .16f, 0, 2.9f, -deep, -deep + .55f, kShine);
        for (int k = 0; k < 4; ++k) bar(q.glow, f, c + e * 9.95f - .28f, c + e * 9.95f + .28f, 2.6f + .8f * (float)k, 3.2f + .8f * (float)k, .1f, .42f - .05f * (float)k, kWarm * .5f);
        for (int k = 0; k < 5; ++k) bar(m, f, c + e * 9.95f - .4f, c + e * 9.95f + .4f, 2.4f + .8f * (float)k, 2.6f + .8f * (float)k, .1f, .55f - .05f * (float)k, kShine);
        s.lamp(f.at(c + e * 9.6f, 3.4f, 1.0f), 190, 15);
    }
    s.lamp(f.at(c, 3.0f, .2f), 260, 16);
}

void tower(Site& s, float w) {
    const Plan& p = s.plan;
    SimpleMeshData &stone = s.of(NySkin::Stone), &brick = s.of(NySkin::Stone);
    const float cu = .5f * w, cv = 31, shop = 5.8f, u0 = .6f, u1 = w - .6f, v0 = .6f, v1 = 62;
    // Four floors of white stone on black, filling the frontage.
    const Face front = p.front(u0, u1, v0), right = p.right(u1, v0, v1), left = p.left(u0, v0, v1), back = p.back(u0, u1, v1);
    const float c = .5f * front.len, open = 10.6f;
    Grid g = brickGrid();
    g.bay = 3.9f; g.pierSkin = NySkin::Stone; g.pierCol = kMarble; g.pierOut = .25f; g.sash = 6; g.ribs = 3; g.panes = 2; g.mullion = .1f; g.mullionOut = -.15f; g.spanSkin = NySkin::Metal; g.spanCol = Vec3(.14f, .14f, .15f);
    windowWall(s, front, 0, c - open, shop + .8f, 26, 5, g, 1, 0);
    windowWall(s, front, c + open, front.len, shop + .8f, 26, 5, g, 0, 1);
    windowWall(s, front, c - open, c + open, 17.0f, 26, 2, g, 0, 0);
    bar(stone, front, c - open, c + open, 14.9f, 17.0f, -1.6f, .25f, kMarble);
    for (float e : { -1.0f, 1.0f })                                       // the wall follows the frames as they lean
        facing(stone, front.n, front.at(c + e * open, 0, -.05f), front.at(c + e * 6.4f, 0, -.05f), front.at(c + e * 3.8f, 15.6f, -.05f), front.at(c + e * open, 15.6f, -.05f), kMarble);
    for (const Face* f : { &right, &left, &back }) windowWall(s, *f, 0, f->len, shop + .8f, 26, 5, g);
    entrance(s, front, c, "CASTELLANE TOWER");
    shops(s, front, 0, c - open, shop, { "MOTOR CARS", "PERFUMES" }, kShine * .8f);
    shops(s, front, c + open, front.len, shop, { "GLOVES", "OBSERVATORY" }, kShine * .8f);
    shops(s, right, 0, right.len, shop, { "CAMERAS", "SODA FOUNTAIN", "NEON", "BANKNOTES", "PENS", "TAILOR", "GRAMOPHONES", "CIGARS" }, kShine * .8f);
    shops(s, left, 0, left.len, shop, { "LIGHTERS", "FLORIST", "SHIRTS", "WIRELESS", "CORNER BAR", "LAMPS", "SILVER", "SHOES" }, kShine * .8f);
    panel(stone, back, 0, back.len, 0, shop, 0, kMarble);
    const std::vector<Pt> course = { { 0, 0 }, { .4f, .1f }, { .4f, .35f }, { .28f, .4f }, { .28f, .65f }, { 0, .8f } };
    moulding(stone, front, 0, c - open, shop, course, kBlack * 2, 1, 0);
    moulding(stone, front, c + open, front.len, shop, course, kBlack * 2, 0, 1);
    for (const Face* f : { &right, &left, &back }) moulding(stone, *f, 0, f->len, shop, course, kBlack * 2, 1, 1);
    coping(s, u0, u1, v0, v1, 26, 1.5f);
    roof(s, u0, u1, v0, v1, 27.5f, 0, kMarble);
    s.solid(u0, u0 + c - 5.6f, 0, 27.5f, v0, v1);
    s.solid(u0 + c + 5.6f, u1, 0, 27.5f, v0, v1);
    s.solid(u0 + c - 5.6f, u0 + c + 5.6f, 0, 27.5f, v0 + 1.6f, v1);
    // Setbacks, then the shaft.
    struct Step { float half, y0, y1; int floors; float corner; };
    const Step steps[] = { { 26.5f, 27.5f, 48, 6, 5.6f }, { 22.5f, 48, 69, 6, 5.6f }, { 18.8f, 69, 101, 9, 5.4f }, { 16.0f, 101, 163, 18, 5.2f } };
    for (int i = 0; i < 4; ++i) {
        const Step& t = steps[i];
        shaft(s, cu, cv, t.half, t.y0, t.y1, t.floors, t.corner, i == 0 ? 6 : i == 1 ? 2 : 0);
        roof(s, cu - t.half, cu + t.half, cv - t.half, cv + t.half, t.y1 + .02f, 0, kWhite);
        coping(s, cu - t.half, cu + t.half, cv - t.half, cv + t.half, t.y1 - .7f, 1.3f);
    }
    // A frieze of wheels where the shaft leaves its last shoulder, urns on the corners.
    for (int i = 0; i < 4; ++i) {
        const Face f = p.wall(i, cu - 18.8f, cu + 18.8f, cv - 18.8f, cv + 18.8f);
        bar(brick, f, 0, f.len, 96.4f, 99.6f, 0, .10f, kGrey, kNoEnds);
        for (int k = 0; k < 9; ++k) {
            const Vec3 hub = f.at(f.len * ((float)k + .5f) / 9.0f, 98.0f, .1f);
            SimpleMeshData& m = s.fine.at(hub).of(NySkin::Metal);
            rod(m, hub, hub + f.n * .22f, 1.25f, 1.15f, kShine, 18);
            rod(m, hub + f.n * .22f, hub + f.n * .3f, .85f, .85f, kGrey, 18);
            rod(m, hub + f.n * .3f, hub + f.n * .55f, .42f, .2f, kShine, 10);
        }
    }
    for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f }) {
        const Vec3 d = normalize(p.r * a + p.in * b);
        wingedUrn(s, p.at(cu + a * 17.6f, 101.0f, cv + b * 17.6f), d, 2.0f);
        hawk(s.of(NySkin::Metal), p.at(cu + a * 15.6f, 164.6f, cv + b * 15.6f), d, 1.75f, kShine);
        wingedUrn(s, p.at(cu + a * 25, 48, cv + b * 25), d, 1.2f);
    }
    // The drum of windows under the crown.
    Grid top = brickGrid();
    top.bay = 2.9f; top.pier = .9f; top.pierSkin = top.spanSkin = NySkin::Metal; top.pierCol = kShine; top.spanCol = kGrey * 1.4f; top.lit = .8f; top.pierOut = .3f;
    windowBox(s, cu - 15.0f, cu + 15.0f, cv - 15.0f, cv + 15.0f, 163, kRootY, 4, top);
    roof(s, cu - 15.0f, cu + 15.0f, cv - 15.0f, cv + 15.0f, kRootY, 0, kWhite);
    coping(s, cu - 15.0f, cu + 15.0f, cv - 15.0f, cv + 15.0f, kRootY - .6f, 1.1f);
    s.solid(cu - 15, cu + 15, 163, kRootY, cv - 15, cv + 15);
    crown(s, cu, cv);
}

// Behind the tower: a sunk-looking court with a pool of light, then the
// Castellane's own theatre and garage, and the lane they are served from.
void rest(Site& s, float w, float v0, float v1) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0);
    SimpleMeshData &stone = s.of(NySkin::Stone), &brick = s.of(NySkin::Stone), &metal = s.of(NySkin::Metal);
    const float mid = .5f * w, court = v0 + 17;
    // The court: a fan of two stones spreading from its middle.
    const Vec3 hub = p.at(mid, .035f, v0 + 8.5f);
    const int rays = 28;
    for (int i = 0; i < rays; ++i) {
        auto rim = [&](int k) {
            const float t = TWO_PI * (float)k / (float)rays, a = std::cos(t), b = std::sin(t);
            const float q = std::min((mid - .5f) / std::max(std::fabs(a), 1e-4f), 8.4f / std::max(std::fabs(b), 1e-4f));
            return p.at(mid + a * q, .035f, v0 + 8.5f + b * q);
        };
        tri(stone, up, hub, rim(i), rim(i + 1), i & 1 ? kGranite * .8f : kMarble * .8f);
    }
    SimpleMeshData& fs = s.fine.at(hub).of(NySkin::Stone);
    lathe(fs, p.at(mid, 0, v0 + 8.5f), { { 3.6f, 0 }, { 3.6f, .5f }, { 3.2f, .5f }, { 3.2f, .2f } }, kBlack * 2, 8);
    lathe(s.fine.at(hub).of(NySkin::Metal), p.at(mid, 0, v0 + 8.5f), { { 3.25f, .38f }, { .5f, .381f } }, kGlassTint * 1.4f, 8);
    for (int k = 0; k < 5; ++k)                                            // stacked steel fans, a small crown of its own
        for (int i = 0; i < 8; ++i) {
            const float t = TWO_PI * (float)i / 8.0f, r = 1.5f - .26f * (float)k, h = .4f + .75f * (float)k;
            const Vec3 d(std::sin(t), 0, std::cos(t)), c = p.at(mid, 0, v0 + 8.5f);
            tri(s.fine.at(hub).of(NySkin::Metal), d, c + d * r + cross(up, d) * (.42f * r) + up * h, c + d * r - cross(up, d) * (.42f * r) + up * h, c + d * (.5f * r) + up * (h + 1.3f), kShine);
            tri(s.fine.at(hub).of(NySkin::Metal), -d, c + d * r + cross(up, d) * (.42f * r) + up * h, c + d * r - cross(up, d) * (.42f * r) + up * h, c + d * (.5f * r) + up * (h + 1.3f), kShine * .8f);
        }
    lathe(s.fine.at(hub).glow, p.at(mid, 0, v0 + 8.5f), { { .5f, .4f }, { .35f, 3.4f }, { .05f, 5.2f } }, kWarm * .35f, 8);
    s.solid(mid - 3.4f, mid + 3.4f, 0, .5f, v0 + 5.1f, v0 + 11.9f);
    s.lamp(p.at(mid, 4.6f, v0 + 8.5f), 260, 18);
    for (float e : { -1.0f, 1.0f }) for (int k = 0; k < 2; ++k) {
        const float u = mid + e * (11.5f + 9.5f * (float)k);
        planter(s, u - 3, u + 3, v0 + 6.8f, v0 + 10.2f, .6f, kBlack * 2.4f, 7);
        tree(s, p.at(u, .5f, v0 + 8.5f), 6.5f, 1.9f, false);
        bench(s, p.at(u, .03f, v0 + 5.9f), p.r, Vec3(.30f, .19f, .11f), kIron, false);
        bench(s, p.at(u, .03f, v0 + 11.1f), p.r, Vec3(.30f, .19f, .11f), kIron, false);
        if (k) lampPost(s, p.at(mid + e * 28.5f, 0, v0 + 8.5f), 3.8f, 1, kIron);
    }
    const Face bk = p.back(.6f, w - .6f, v0);
    for (int i = 0; i < 9; ++i) {                                          // show cases in the tower's back wall
        const float x = 3 + 6.6f * (float)i;
        NyPart& q = s.fine.at(bk.at(x, 0, 0));
        bar(q.of(NySkin::Metal), bk, x, x + 4.6f, .9f, 4.6f, 0, .14f, kShine * .8f);
        panel(q.glow, bk, x + .15f, x + 4.45f, 1.05f, 4.45f, .16f, kRoom * 1.6f);
        bar(q.of(NySkin::Metal), bk, x + 1.5f, x + 1.58f, 1.05f, 4.45f, .16f, .2f, kShine * .8f, kNoTop | kNoFoot);
    }
    // The theatre: a windowless hall, a rounded marquee on each street, an upright sign.
    const float t0 = court, t1 = court + 46, high = 21;
    Grid g = brickGrid();
    g.bay = 4.2f; g.pier = 1.6f; g.pierOut = .3f; g.lit = .3f; g.sash = 4; g.sills = true;
    const Face right = p.right(w - .6f, t0, t1), left = p.left(.6f, t0, t1), fr = p.front(.6f, w - .6f, t0);
    windowWall(s, fr, 0, fr.len, 6.0f, high, 4, g, 1, 1);
    shops(s, fr, 0, fr.len, 5.2f, { "RECORDS", "COCKTAILS", "SHEET MUSIC", "GRILL ROOM", "BOX OFFICE", "SWEETS", "DANCE SHOES" }, kShine * .8f);
    bar(stone, fr, 0, fr.len, 5.2f, 6.0f, -.3f, .30f, kBlack * 2, 0);
    for (const Face* f : { &right, &left }) {
        const float c = .5f * f->len;
        for (int i = 0; i < 12; ++i) {                                     // brick laid in upright flutes
            const float x = f->len * (float)i / 12.0f, d = f->len / 12.0f;
            const bool gate = std::fabs(x + .5f * d - c) < 7.8f;
            panel(brick, *f, x, x + d, gate ? 4.6f : 0, high, 0, i & 1 ? kWhite * .92f : kWhite);
            for (int k = 0; k < 3; ++k) bar(brick, *f, x + d * (.2f + .25f * (float)k), x + d * (.32f + .25f * (float)k), 7.5f, high - 1.6f - (k == 1 ? 0.0f : .8f), 0, .28f, kGrey);
            if (gate) continue;
            NyPart& q = s.fine.at(f->at(x, 0, 0));                        // bills behind glass
            bar(q.of(NySkin::Metal), *f, x + .7f, x + d - .7f, 1.0f, 3.9f, 0, .12f, kShine * .8f);
            panel(q.glow, *f, x + .85f, x + d - .85f, 1.15f, 3.75f, .14f, kRoomCool * 2.0f);
            panel(q.of(NySkin::Plaster), *f, x + 1.1f, x + d - 1.1f, 1.4f, 2.7f, .16f, i % 3 ? Vec3(.42f, .08f, .06f) : Vec3(.08f, .16f, .34f));
            panel(q.of(NySkin::Plaster), *f, x + 1.1f, x + d - 1.1f, 2.85f, 3.4f, .16f, Vec3(.60f, .46f, .14f));
        }
        const float d = f->len / 12.0f, a = c - 2 * d, b = c + 2 * d;
        NyPart& q = s.fine.at(f->at(c, 0, 0));
        for (float x : { a, b }) facing(brick, f->r * (x == a ? 1.0f : -1.0f), f->at(x, 0, -2.2f), f->at(x, 0, 0), f->at(x, 4.6f, 0), f->at(x, 4.6f, -2.2f), kGrey);
        facing(stone, -up, f->at(a, 4.6f, -2.2f), f->at(b, 4.6f, -2.2f), f->at(b, 4.6f, 0), f->at(a, 4.6f, 0), kMarble);
        doors(s, *f, a, b, 0, 4.6f, 8, -2.2f, kShine * .8f);
        bar(stone, *f, c - .9f, c + .9f, 0, 3.0f, -2.0f, -.7f, kBlack * 2, 0);       // the ticket booth
        panel(q.glow, *f, c - .7f, c + .7f, 1.15f, 2.6f, -.68f, kRoom * 4.0f);
        // Marquee: a flat drum with bulbs under it and the bill round its edge.
        const int seg = 14;
        auto edge = [&](int i, float grow) { const float t = PI * (float)i / (float)seg; return f->at(c - std::cos(t) * (7.4f + grow), 0, std::sin(t) * (2.3f + grow)); };
        for (int i = 0; i < seg; ++i) {
            const Vec3 e0 = edge(i, 0), e1 = edge(i + 1, 0), o = e0 + e1 - f->at(c, 0, 0) * 2.0f;
            facing(q.glow, o, e0 + up * 4.3f, e1 + up * 4.3f, e1 + up * 5.3f, e0 + up * 5.3f, Vec3(.30f, .27f, .20f));
            for (float y : { 4.12f, 5.3f }) facing(q.of(NySkin::Metal), o, edge(i, .08f) + up * y, edge(i + 1, .08f) + up * y, edge(i + 1, .08f) + up * (y + .18f), edge(i, .08f) + up * (y + .18f), kShine);
            tri(q.of(NySkin::Metal), up, f->at(c, 5.48f, 0), edge(i, .08f) + up * 5.48f, edge(i + 1, .08f) + up * 5.48f, kGrey);
            tri(q.of(NySkin::Metal), -up, f->at(c, 4.12f, 0), edge(i, .08f) + up * 4.12f, edge(i + 1, .08f) + up * 4.12f, kShine * .8f);
            for (float g0 : { -.5f, -1.4f }) ball(q.glow, edge(i, g0) + (edge(i + 1, g0) - edge(i, g0)) * .5f + up * 4.08f, Vec3(.07f, .05f, .07f), kWarm * .7f, 3, 6);
        }
        letters(q.of(NySkin::Metal), *f, c, 4.52f, .56f, f == &right ? "THE LONG WAY UPTOWN" : "MIDNIGHT FERRY", 2.36f, kBlack);
        s.lamp(f->at(c - 3.4f, 4.0f, 1.0f), 260, 16);
        s.lamp(f->at(c + 3.4f, 4.0f, 1.0f), 260, 16);
        // The upright: letters one over the other on a fin.
        const float x = c + 9.6f;
        bar(metal, *f, x - .22f, x + .22f, 6.6f, 19.6f, 0, 2.0f, Vec3(.24f, .035f, .03f));
        for (int e = 0; e < 2; ++e) {
            const Face side{ f->at(x + (e ? .24f : -.24f), 0, e ? 2.0f : 0), e ? -f->n : f->n, e ? f->r : -f->r, 2.0f };
            const char* word = "CASTELLANE";
            for (int i = 0; word[i]; ++i) letters(q.glow, side, 1.0f, 18.3f - 1.25f * (float)i, .95f, std::string(1, word[i]), 0, kWarm * .5f, .17f);
        }
    }
    panel(brick, p.back(.6f, w - .6f, t1), 0, w - 1.2f, 9.0f, high, 0, kWhite);
    coping(s, .6f, w - .6f, t0, t1, high, 1.2f);
    roof(s, .6f, w - .6f, t0, t1, high + .5f, 0, kWhite);
    s.box(brick, 14, w - 14, high + .5f, 29, t0 + 14, t1 - 5, kWhite, &kRoof);
    coping(s, 14, w - 14, t0 + 14, t1 - 5, 28.2f, 1.0f);
    roofPlant(s, 4, w - 4, t0 + 1, t0 + 13, high + .5f, 5, false);
    // Solid round the two foyers, which are open to the street.
    const float gate0 = .5f * (t0 + t1) - (t1 - t0) / 6.0f, gate1 = .5f * (t0 + t1) + (t1 - t0) / 6.0f;
    s.solid(2.8f, w - 2.8f, 0, high, t0, t1);
    for (float u : { .6f, w - 2.8f }) {
        s.solid(u, u + 2.2f, 0, high, t0, gate0);
        s.solid(u, u + 2.2f, 0, high, gate1, t1);
        s.solid(u, u + 2.2f, 4.6f, high, gate0, gate1);
    }
    for (float u : { 1.95f, w - 1.95f }) s.solid(u - .65f, u + .65f, 0, 3.0f, .5f * (t0 + t1) - .9f, .5f * (t0 + t1) + .9f);
    // The garage: three open decks behind steel louvres, a ramp door to each street.
    const float a0 = t1, a1 = v1 - 13;
    for (int i = 0; i < 3; ++i) {
        const Face f = i == 0 ? p.right(w - .6f, a0, a1) : i == 1 ? p.left(.6f, a0, a1) : p.back(.6f, w - .6f, a1);
        const int n = (int)std::lround(f.len / 5.0f);
        const float d = f.len / (float)n;
        for (int k = 0; k < n; ++k) {
            const float x = d * (float)k;
            bar(brick, f, x, x + .8f, 0, 16, -.6f, .2f, kWhite, kNoTop | kNoFoot);
            for (int q = 0; q < 4; ++q) {
                const float y = 4.0f * (float)q;
                const bool door = q == 0 && (i == 2 ? k % 3 == 1 : k == n / 2);
                if (q || !door) bar(brick, f, x + .8f, x + d, y, y + 1.1f, -.6f, 0, q & 1 ? kGrey : kWhite, kNoEnds);
                panel(s.body.glow, f, x + .8f, x + d, y + (door ? 0 : 1.1f), y + 3.6f, -.6f, kRoomCool * (q ? .5f : .9f));
                bar(brick, f, x + .8f, x + d, y + 3.6f, y + 4.0f, -.6f, 0, kWhite, kNoEnds);
                NyPart& t = s.fine.at(f.at(x, 0, 0));
                if (door) { rollDoor(s, f.moved(0, -.5f), x + 1.0f, x + d - .2f, 3.4f); continue; }
                for (int j = 0; j < 5; ++j) block(t.of(NySkin::Metal), f.at(x + .4f + .5f * d, y + 1.45f + .47f * (float)j, -.2f), f.r * (.5f * d - .4f), up * .12f + f.n * .10f, (up * -.10f + f.n * .12f) * .15f, kShine * .7f);
            }
        }
        bar(brick, f, f.len - .02f, f.len, 0, 16, -.6f, 0, kWhite, kNoTop | kNoFoot | kNoFront);
        if (i < 2) letters(s.fine.at(f.at(.5f * f.len, 0, 0)).of(NySkin::Metal), f, .5f * f.len, 12.15f, 1.0f, "GARAGE", .25f, Vec3(.60f, .10f, .06f));
    }
    band(brick, p, .6f, w - .6f, a0, a1, 16, { { .2f, 0 }, { .35f, .2f }, { .35f, 1.2f }, { 0, 1.2f } }, kWhite);
    roof(s, .6f, w - .6f, a0, a1, 16.4f, 0, kWhite);
    roofPlant(s, 6, w - 6, a0 + 4, a1 - 3, 16.4f, 7, true);
    s.solid(.6f, w - .6f, 0, 17, a0, a1);
    // The lane at the back: bins, a dock, a wall with creeper along it.
    facing(s.of(NySkin::Asphalt), up, p.at(.3f, .03f, a1 + .7f), p.at(w - .3f, .03f, a1 + .7f), p.at(w - .3f, .03f, v1 - 2.6f), p.at(.3f, .03f, v1 - 2.6f), Vec3(1, 1, 1));
    s.box(stone, 5, w - 5, 0, 2.8f, v1 - .5f, v1 - .1f, kLimeDark);
    s.box(stone, 4.9f, w - 4.9f, 2.8f, 3.0f, v1 - .6f, v1, kLime);
    s.solid(5, w - 5, 0, 3, v1 - .5f, v1 - .1f);
    for (int i = 0; i < 6; ++i) {
        const float u = 7.5f + 8.4f * (float)i;
        planter(s, u, u + 6, v1 - 2.4f, v1 - .6f, .5f, kGranite, 9);
        if (i & 1) tree(s, p.at(u + 3, .4f, v1 - 1.5f), 5.5f, 1.4f, false);
        SimpleMeshData& g0 = s.small.at(p.at(u, 0, v1 - 1)).of(NySkin::Grass);
        for (int k = 0; k < 12; ++k) blob(g0, p.at(u + 6 * s.rnd(), .7f + 1.9f * s.rnd(), v1 - .6f), p.r * (.3f + .3f * s.rnd()), up * (.3f + .25f * s.rnd()), p.in * .16f, Vec3(.55f, .75f, .5f), 4, 7);
    }
    for (int i = 0; i < 5; ++i) {
        const float u = 12 + 1.0f * (float)i;
        SimpleMeshData& m = s.small.at(p.at(u, 0, a1 + 1)).of(NySkin::Metal);
        lathe(m, p.at(u, .03f, a1 + 1.3f), { { .27f, 0 }, { .32f, .8f }, { .35f, .8f }, { .35f, .85f }, { .1f, .98f }, { 0, .98f } }, kSteel * .7f, 12);
    }
    s.solid(11.6f, 16.4f, 0, .95f, a1 + .95f, a1 + 1.65f, Surface::Metal);
    lantern(s, p.back(.6f, w - .6f, a1).moved(0, .2f), 10.4f, 3.9f, .8f, kIron);
    lantern(s, p.back(.6f, w - .6f, a1).moved(0, .2f), w - 10.8f, 3.9f, .8f, kIron);
}
}

void crownTower(const NyBlock& b, NyDetail& out) {
    const Plan plan(b, Plan::West);
    Site s(out, plan, 0xC2077u);
    tower(s, plan.w);
    rest(s, plan.w, 62, plan.deep);
    out.labels.push_back({ "Castellane Tower", plan.at(.5f * plan.w, 0, 31), 1 });
}

} } // namespace pm::nya
