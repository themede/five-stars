// Harlan Terminal: a Beaux-Arts railway station of 1911. Three great arches
// between paired columns, a clock with its group over the middle one, a drive for
// carriages in front; the concourse's copper vault, the office wing, the mail
// yard and its power house behind. Front (u) on the avenue, 60 m.
#include "NyLandmarksA.h"
#include "NyLandmarksAKit.h"
#include "NyHallsA.h"
#include "NyHallsAKit.h"
#include <algorithm>

namespace pm { namespace nya {
using namespace nymesh;
namespace {

const Vec3 kAsphalt(1, 1, 1);
const float kFront = 13.0f;       // the pedestals' face; the arches stand 1.8 m behind
const float kOrder = 5.6f;        // the columns stand on a storey this high
const float kEnt = 18.8f, kTop = 22.4f, kAttic = 27.0f;

// Someone half lying against the clock, leaning on an elbow.
void recliner(SimpleMeshData& m, const Vec3& seat, const Vec3& in, const Vec3& ahead, float h, const Vec3& col) {
    const size_t from = m.verts.size();
    const Vec3 up(0, 1, 0), f = ahead * h, i = in * h, u = up * h;
    auto at = [&](float a, float y, float z) { return seat + i * a + u * y + f * z; };
    blob(m, at(0, .16f, 0), i * .20f, u * .15f, f * .16f, col, 7, 12);                                      // hips
    blob(m, at(.13f, .36f, .01f), i * .12f + u * .05f, u * .22f + i * .06f, f * .13f, col, 7, 12);          // chest, leaning in
    blob(m, at(.21f, .68f, .03f), i * .068f, u * .085f, f * .075f, col, 6, 10);
    rod(m, at(.18f, .50f, .01f), at(.20f, .62f, .02f), .05f * h, .045f * h, col, 8);
    blob(m, at(-.30f, .20f, .08f), i * .27f + u * .02f, u * .10f, f * .11f, col, 6, 10);                    // thighs under cloth
    blob(m, at(-.28f, .13f, -.04f), i * .27f, u * .10f, f * .13f, col, 6, 10);
    rod(m, at(-.52f, .22f, .08f), at(-.80f, .05f, .10f), .075f * h, .05f * h, col, 8);
    rod(m, at(-.50f, .12f, -.03f), at(-.88f, .05f, .02f), .075f * h, .05f * h, col, 8);
    for (float z : { .02f, .10f }) blob(m, at(-.90f + z, .05f, z + .03f), i * .08f, u * .035f, f * .035f, col, 4, 6);
    rod(m, at(.20f, .50f, .12f), at(.32f, .28f, .16f), .045f * h, .04f * h, col, 8);                        // the arm leant on
    rod(m, at(.32f, .28f, .16f), at(.20f, .20f, .22f), .04f * h, .03f * h, col, 8);
    rod(m, at(.08f, .52f, .12f), at(-.08f, .36f, .20f), .045f * h, .038f * h, col, 8);
    rod(m, at(-.08f, .36f, .20f), at(-.26f, .33f, .18f), .038f * h, .028f * h, col, 8);
    for (int k = 0; k < 7; ++k)                                                                            // folds falling off the ledge
        rod(m, at(-.02f - .08f * (float)k, .20f - .012f * (float)k, .16f), at(-.05f - .085f * (float)k, .01f, .20f), .03f * h, .022f * h, col, 5);
    smooth(m, from, .45f);
}

void clockGroup(Site& s, const Face& f, float cx, float y) {
    SimpleMeshData &stone = s.of(NySkin::Stone), &metal = s.fine.at(f.at(cx, 0, 0)).of(NySkin::Metal);
    const Vec3 up(0, 1, 0);
    bar(stone, f, cx - 9.5f, cx + 9.5f, y, y + 1.3f, -2.6f, .5f, kLime);
    moulding(stone, f, cx - 9.5f, cx + 9.5f, y + 1.3f, { { .5f, 0 }, { .8f, .2f }, { .8f, .4f }, { .5f, .5f } }, kLime);
    facing(stone, up, f.at(cx - 9.5f, y + 1.8f, -2.6f), f.at(cx + 9.5f, y + 1.8f, -2.6f), f.at(cx + 9.5f, y + 1.8f, .5f), f.at(cx - 9.5f, y + 1.8f, .5f), kLimeDark);
    const float b = y + 1.8f;
    bar(stone, f, cx - 2.9f, cx + 2.9f, b, b + 5.2f, -2.4f, -.3f, kLime);
    facing(stone, -f.n, f.at(cx - 2.9f, b, -2.4f), f.at(cx + 2.9f, b, -2.4f), f.at(cx + 2.9f, b + 5.2f, -2.4f), f.at(cx - 2.9f, b + 5.2f, -2.4f), kLime);
    bar(stone, f, cx - 1.6f, cx + 1.6f, b + 5.2f, b + 6.4f, -2.2f, -.1f, kLime);
    for (float e : { -1.0f, 1.0f })                                       // scrolls holding the clock up
        for (int i = 0; i < 9; ++i) {
            const float a = PI * (.05f + .10f * (float)i), a2 = a + PI * .10f;
            auto p = [&](float t) { const float r = 2.8f - .55f * t; return f.at(cx + e * (1.2f + r * std::sin(t)), b + 3.0f + 2.5f * std::cos(t), .05f); };
            rod(stone, p(a), p(a2), .34f, .34f, kLime * 1.03f, 8);
        }
    // The dial: opal glass lit from behind, bronze ring, twelve marks, two hands.
    const Vec3 c = f.at(cx, b + 2.8f, -.3f);
    rod(stone, c, c + f.n * .5f, 2.35f, 2.2f, kLimeDark, 40);
    rod(s.body.glow, c + f.n * .5f, c + f.n * .56f, 1.85f, 1.85f, Vec3(.42f, .39f, .30f), 40);
    for (int i = 0; i < 40; ++i) {
        const float a = TWO_PI * (float)i / 40.0f, e = TWO_PI * (float)(i + 1) / 40.0f;
        auto d = [&](float t) { return f.r * std::sin(t) + up * std::cos(t); };
        facing(metal, f.n, c + d(a) * 1.85f + f.n * .62f, c + d(e) * 1.85f + f.n * .62f, c + d(e) * 2.12f + f.n * .62f, c + d(a) * 2.12f + f.n * .62f, kGold);
        facing(metal, -(d(a) + d(e)), c + d(a) * 1.85f + f.n * .62f, c + d(e) * 1.85f + f.n * .62f, c + d(e) * 1.85f + f.n * .5f, c + d(a) * 1.85f + f.n * .5f, kGold);
    }
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12.0f, l = i % 3 ? .17f : .30f;
        const Vec3 d = f.r * std::sin(a) + up * std::cos(a);
        block(metal, c + d * (1.68f - l) + f.n * .60f, d * l, cross(d, f.n) * .06f, f.n * .02f, kBlack);
    }
    for (int i = 0; i < 2; ++i) {
        const float a = i ? TWO_PI * 10.15f / 12.0f : TWO_PI * 9.0f / 60.0f, l = i ? .52f : .80f;
        const Vec3 d = f.r * std::sin(a) + up * std::cos(a);
        block(metal, c + d * (l - .2f) + f.n * (.65f + .03f * (float)i), d * l, cross(d, f.n) * .07f, f.n * .015f, kBlack);
    }
    // Speed standing over it; Labour and Trade leaning either side.
    figure(stone, f.at(cx, b + 6.4f, -1.2f), 5.6f, f.n, kLime * 1.05f, 1.0f, true);
    for (float e : { -1.0f, 1.0f }) recliner(stone, f.at(cx + e * 5.3f, b, -.6f), f.r * -e, f.n, 3.9f, kLime * 1.05f);
}

// The entablature steps forward over a pair of columns.
void overPair(Site& s, const Face& f, float c, float half, float out) {
    SimpleMeshData& m = s.of(NySkin::Stone);
    bar(m, f, c - half, c + half, kEnt, kTop - 1.2f, 0, out, kLime, kNoTop);
    moulding(m, f, c - half, c + half, kEnt + .75f, { { out, 0 }, { out + .12f, .1f }, { out + .12f, .28f }, { out, .32f } }, kLime);
    std::vector<Pt> k = cornice(1.2f, 1.1f);
    for (Pt& p : k) p.d += out;
    k.back().d = 0;
    moulding(m, f, c - half, c + half, kTop - 1.2f, k, kLime);
}

void front(Site& s, float w) {
    const Plan& p = s.plan;
    const Face f = p.front(1, w - 1, kFront + 1.8f);
    const float mid = .5f * f.len;
    SimpleMeshData &stone = s.of(NySkin::Stone), &metal = s.of(NySkin::Metal);
    NyPart& near_ = s.fine.at(f.at(mid, 0, 0));
    // The great arches, in a wall as thick as a room.
    const float cut[4] = { 0, mid - 8, mid + 8, f.len };
    for (int i = 0; i < 3; ++i) {
        const Arch a{ mid + 16.0f * (float)(i - 1), 4.35f, kOrder + .5f, 13.6f, 4.35f };
        archWall(stone, f, cut[i], cut[i + 1], kEnt, a, 0, 1.5f, kLime, 28);
        panel(stone, f, cut[i], cut[i + 1], kOrder, kOrder + .5f, 0, kLime);
        archRing(stone, f, a, .75f, 0, .22f, kLime * 1.04f, 28);
        archSheet(s.body.glow, f, a, -1.5f, kRoom * 2.6f, 28);
        archBars(metal, f, a, 4, 100, .16f, -1.5f, -1.0f, kBronze);
        archBars(near_.of(NySkin::Bronze), f, a, 16, 1.35f, .045f, -1.5f, -1.28f, kBronze);
        archRing(metal, f, { a.cx, a.half - .25f, a.foot, a.spring, a.rise - .25f }, .25f, -1.5f, -1.05f, kBronze, 28);
        block(stone, f.at(a.cx, a.spring + a.rise + .45f, .2f), f.r * .62f, Vec3(0, .95f, 0), f.n * .42f, kLime * 1.05f);
        blob(near_.of(NySkin::Stone), f.at(a.cx, a.spring + a.rise + .45f, .62f), f.r * .42f, Vec3(0, .55f, 0), f.n * .3f, kLime, 6, 10);
        panel(stone, f, cut[i], a.cx - 4.35f, 0, kOrder, 0, kLime);
        panel(stone, f, a.cx + 4.35f, cut[i + 1], 0, kOrder, 0, kLime);
        for (float x : { a.cx - 4.35f, a.cx + 4.35f }) facing(stone, f.r * (x < a.cx ? 1.0f : -1.0f), f.at(x, 0, -1.5f), f.at(x, 0, 0), f.at(x, kOrder + .5f, 0), f.at(x, kOrder + .5f, -1.5f), kLime);
        // Below it, doors behind an iron and glass canopy over the drive.
        const float l = a.cx - 4.35f, r = a.cx + 4.35f;
        for (float x : { l + 2.9f, l + 5.8f }) bar(stone, f, x - .35f, x + .35f, 0, 4.4f, -1.5f, -.6f, kLime, kNoTop | kNoFoot);
        panel(stone, f, l, r, 4.4f, kOrder, -.6f, kLime);
        facing(stone, Vec3(0, -1, 0), f.at(l, 4.4f, -1.5f), f.at(r, 4.4f, -1.5f), f.at(r, 4.4f, -.6f), f.at(l, 4.4f, -.6f), kLimeDark);
        facing(stone, Vec3(0, 1, 0), f.at(l, kOrder + .5f, -.6f), f.at(r, kOrder + .5f, -.6f), f.at(r, kOrder + .5f, 0), f.at(l, kOrder + .5f, 0), kLimeDark);
        for (int j = 0; j < 3; ++j) openDoors(s, f, l + 2.9f * (float)j + (j ? .35f : 0), l + 2.9f * (float)(j + 1) - (j < 2 ? .35f : 0), 0, 4.4f, -1.2f, kBronze);
        letters(near_.of(NySkin::GoldLeaf), f, a.cx, 4.72f, .5f, i == 0 ? "TICKETS" : i == 1 ? "TO ALL TRAINS" : "BAGGAGE", -.55f, kGold);
        const float y = 5.0f, reach = 4.4f;
        SimpleMeshData& iron = near_.of(NySkin::Metal);
        for (int k = 0; k <= 8; ++k) {
            const float x = l - .1f + (r - l + .2f) * (float)k / 8.0f;
            beam(iron, f.at(x, y + .75f, 0), f.at(x, y, reach), .045f, kIron);
        }
        for (int q = 1; q < 5; ++q) beam(iron, f.at(l - .1f, y + .75f - .15f * (float)q, reach * .2f * (float)q), f.at(r + .1f, y + .75f - .15f * (float)q, reach * .2f * (float)q), .03f, kIron);
        for (float up : { 1.0f, -1.0f }) facing(iron, Vec3(0, up, 0), f.at(l - .1f, y + .78f, 0), f.at(r + .1f, y + .78f, 0), f.at(r + .1f, y + .03f, reach), f.at(l - .1f, y + .03f, reach), kGlassTint * 2.2f);
        bar(iron, f, l - .3f, r + .3f, y - .35f, y + .15f, reach - .05f, reach + .06f, kIron);
        for (int k = 0; k < 14; ++k) {                                      // scalloped edge of coloured glass, bulbs
            const float x = l + (r - l) * ((float)k + .5f) / 14.0f;
            ball(near_.glow, f.at(x, y - .42f, reach), Vec3(.09f, .09f, .09f), kWarm * .7f, 4, 6);
        }
        for (float x : { l + 1.4f, r - 1.4f }) rod(iron, f.at(x, y + .1f, reach - .2f), f.at(x, y + 4.2f, -.0f), .035f, .035f, kIron, 6);
        s.lamp(f.at(a.cx, 4.6f, 2.6f), 330, 20);
    }
    // Pedestal storey, columns in pairs on it, the entablature breaking round them.
    for (int i = 0; i < 4; ++i) {
        const float c = mid + (i < 2 ? -24.0f + 16.0f * (float)i : 8.0f + 16.0f * (float)(i - 2)), half = 2.9f;
        for (int k = 0; k < 9; ++k)                                       // rusticated: each course stands proud of its joint
            bar(stone, f, c - half, c + half, .6f * (float)k + (k ? .07f : 0), .6f * (float)(k + 1), 0, 1.72f, k ? kLime : kGranite);
        bar(stone, f, c - half + .06f, c + half - .06f, 0, 5.4f, 0, 1.66f, kLimeDark, kNoFoot);
        moulding(stone, f, c - half, c + half, 5.2f, { { 1.72f, 0 }, { 1.95f, .12f }, { 1.95f, .32f }, { 1.75f, .4f } }, kLime);
        facing(stone, Vec3(0, 1, 0), f.at(c - half, kOrder, 0), f.at(c + half, kOrder, 0), f.at(c + half, kOrder, 1.75f), f.at(c - half, kOrder, 1.75f), kLime);
        for (float e : { -1.35f, 1.35f }) {
            column(stone, f.at(c + e, kOrder, .92f), kEnt - kOrder, .78f, Capital::Leaves, kLime * 1.05f, 14);
            bar(stone, f, c + e - .7f, c + e + .7f, kOrder, kEnt, 0, .16f, kLime, kNoTop | kNoFoot);
        }
        overPair(s, f, c, half - .3f, 1.75f);
        lantern(s, f.moved(0, 1.74f), c, 3.6f, 1.25f, kIron, i == 0 || i == 3);
        s.solid(1 + c - half, 1 + c + half, 0, kOrder, kFront, kFront + 1.8f);
        urn(stone, f.at(c, kAttic + 1.0f, -.6f), 2.6f, kLime);
    }
    letters(near_.of(NySkin::GoldLeaf), f, mid, kEnt + 1.25f, 1.0f, "HARLAN", .32f, kGold);
    for (float e : { -1.0f, 1.0f }) letters(near_.of(NySkin::GoldLeaf), f, mid + e * 16, kEnt + 1.25f, 1.0f, e < 0 ? "ANNO 1911" : "TERMINAL", .32f, kGold);
    clockGroup(s, f, mid, kAttic + .3f);
}

// Walls and roof of the hall behind the front.
void concourse(Site& s, float w, float v1) {
    const Plan& p = s.plan;
    SimpleMeshData &stone = s.of(NySkin::Stone), &metal = s.of(NySkin::Metal);
    const float u0 = 1, u1 = w - 1, v0 = kFront + 1.8f;
    const Face sides[2] = { p.right(u1, v0, v1), p.left(u0, v0, v1) };
    for (int e = 0; e < 2; ++e) {
        const Face& f = sides[e];
        const int n = 6;
        const float step = f.len / (float)n;
        for (int i = 0; i < n; ++i) {
            const float x = step * (float)i, c = x + .5f * step;
            const Arch a{ c, 4.0f, kOrder + 1.4f, 13.2f, 4.0f };
            panel(stone, f, x, x + step, kOrder, a.foot, 0, kLime);
            archWall(stone, f, x, x + step, kEnt, a, 0, .9f, kLime, 18);
            archRing(stone, f, a, .55f, 0, .16f, kLime * 1.04f, 18);
            archSheet(s.body.glow, f, a, -.9f, kRoom * 2.2f, 18);
            archBars(metal, f, a, 4, 3.4f, .10f, -.9f, -.6f, kBronze);
            archBars(s.fine.at(f.at(c, 0, 0)).of(NySkin::Bronze), f, a, 12, 1.13f, .03f, -.9f, -.78f, kBronze);
            block(stone, f.at(c, a.spring + a.rise + .3f, .14f), f.r * .45f, Vec3(0, .65f, 0), f.n * .28f, kLime * 1.05f);
            // Paired pilasters over the piers.
            for (float q : { x + .25f, x + step - 1.35f }) {
                bar(stone, f, q, q + 1.1f, kOrder, kEnt - 1.1f, 0, .32f, kLime, kNoFoot);
                moulding(stone, f, q, q + 1.1f, kEnt - 1.1f, { { .32f, 0 }, { .42f, .1f }, { .36f, .25f }, { .58f, .85f }, { .62f, 1.08f }, { .2f, 1.1f } }, kLime);
                bar(stone, f, q - .1f, q + 1.2f, kOrder, kOrder + .5f, 0, .42f, kLime, kNoFoot);
            }
        }
        if (e == 0) shops(s, f, 0, f.len, kOrder - .5f, { "NEWS", "OYSTER BAR", "SHOE SHINE", "LUGGAGE", "FLOWERS", "COFFEE", "TELEGRAMS", "HATS", "CHOCOLATES", "BOOKS" }, kIron);
        else        shops(s, f, 0, f.len, kOrder - .5f, { "DINER", "TRAVEL GOODS", "BARBER", "FRUIT", "MAPS", "TOBACCO", "WATCHES", "LUNCH", "PHARMACY", "TOYS" }, kIron);
        moulding(stone, f, 0, f.len, kOrder - .5f, { { 0, 0 }, { .35f, .1f }, { .35f, .4f }, { 0, .5f } }, kLime, 0, 0);
        dentils(s.fine.at(f.at(.5f * f.len, 0, 0)).of(NySkin::Stone), f, 0, f.len, kTop - .92f, .24f, .28f, .3f, .3f, .62f, kLime);
    }
    // One entablature, attic and balustrade round the whole of it.
    const std::vector<Pt> arch = { { 0, 0 }, { .2f, 0 }, { .2f, .7f }, { .32f, .8f }, { .32f, 1.05f }, { .22f, 1.1f }, { .22f, kTop - kEnt - 1.2f } };
    band(stone, p, u0, u1, v0, v1, kEnt, arch, kLime);
    std::vector<Pt> top = cornice(1.2f, 1.1f);
    for (Pt& q : top) q.d += .2f;
    band(stone, p, u0, u1, v0, v1, kTop - 1.2f, top, kLime);
    for (int i = 0; i < 4; ++i) {
        const Face f = p.wall(i, u0 + .6f, u1 - .6f, v0 + .6f, v1 - .6f);
        panel(stone, f, 0, f.len, kTop, kAttic, 0, kLime);
        const int n = (int)(f.len / 4.9f);
        for (int k = 0; k < n; ++k) {                                      // attic lights, square, in frames
            const float c = f.len * ((float)k + .5f) / (float)n;
            NyPart& q = s.fine.at(f.at(c, 0, 0));
            bar(q.of(NySkin::Stone), f, c - 1.25f, c + 1.25f, kTop + .9f, kTop + 3.4f, 0, .14f, kLime * 1.04f);
            panel(q.glow, f, c - .95f, c + .95f, kTop + 1.2f, kTop + 3.1f, .16f, s.rnd() < .5f ? kRoom : kRoomCool * .6f);
            bar(q.of(NySkin::Ironwork), f, c - .05f, c + .05f, kTop + 1.2f, kTop + 3.1f, .16f, .2f, kIron, kNoTop | kNoFoot);
        }
        moulding(stone, f, 0, f.len, kAttic - .7f, cornice(.7f, .5f), kLime, 1, 1);
    }
    roof(s, u0 + .6f, u1 - .6f, v0 + .6f, v1 - .6f, kAttic, 1.0f, kLime);
    // The vault: standing seam copper, a glazed ridge, a lunette at each end.
    const float c = .5f * w, half = 21, a0 = v0 + 9, a1 = v1 - 5;
    const Face end = p.front(0, w, a0), back = p.back(0, w, a1);
    const Arch a{ c, half, kAttic, kAttic + 1.4f, 9.0f };
    SimpleMeshData& copper = metal;
    const int seg = 28;
    for (int i = 0; i < seg; ++i) {
        const Vec3 q0 = archPoint(end, a, (float)i / seg, 0, 0), q1 = archPoint(end, a, (float)(i + 1) / seg, 0, 0), run = p.in * (a1 - a0);
        const bool glass = i >= 11 && i < 17;
        facing(glass ? s.body.glow : copper, (q0 + q1) * .5f - end.at(c, a.spring - 8, 0), q0, q1, q1 + run, q0 + run, glass ? kRoom * 1.8f : kCopper);
    }
    for (float e : { -1.0f, 1.0f }) { const Face q = e < 0 ? p.left(c - half, a0, a1) : p.right(c + half, a0, a1); panel(stone, q, 0, q.len, kAttic, a.spring, 0, kLime); }
    for (const Face* f : { &end, &back }) {
        archSheet(stone, *f, a, 0, kLime, seg);
        archRing(stone, *f, a, .5f, -.4f, .4f, kLime, seg);
        const Arch in{ c, 14.0f, kAttic + 1.6f, kAttic + 1.7f, 6.4f };
        archSheet(s.body.glow, *f, in, .06f, kRoom * 2.0f, 24);
        archRing(stone, *f, in, .6f, 0, .3f, kLime, 24);
        archBars(metal, *f, in, 10, 2.0f, .08f, .06f, .2f, kBronze);
    }
    for (int k = 0; k <= 22; ++k) {
        const float v = a0 + (a1 - a0) * (float)k / 22.0f;
        const Face r = p.front(0, w, v);
        SimpleMeshData& m = s.fine.at(p.at(c, 0, v)).of(NySkin::Metal);
        for (int i = 0; i < seg; ++i) beam(m, archPoint(r, a, (float)i / seg, .05f, 0), archPoint(r, a, (float)(i + 1) / seg, .05f, 0), k % 11 ? .07f : .16f, k % 11 ? kCopper * .75f : kCopper * 1.2f);
    }
    s.solid(c - half, c + half, kTop, kAttic + 6, a0, a1);
}

// Four floors of offices over the platforms, sheds of glass on the roof.
void wing(Site& s, float w, float v0, float v1) {
    const Plan& p = s.plan;
    SimpleMeshData &stone = s.of(NySkin::Stone), &metal = s.of(NySkin::Metal);
    const float u0 = 2, u1 = w - 2, low = 5.0f, high = 19.0f;
    Grid g;
    g.bay = 4.0f; g.pier = 1.9f; g.pierOut = 0; g.panes = 2; g.mullion = .12f; g.mullionOut = -.2f; g.mullionCol = kIron; g.sill = 1.0f; g.head = .6f;
    g.spanSkin = NySkin::Stone; g.spanCol = kLimeDark; g.spanOut = -.06f; g.glassIn = .35f; g.sash = 3; g.sills = true; g.lit = .35f;
    const Face right = p.right(u1, v0, v1), left = p.left(u0, v0, v1), back = p.back(u0, u1, v1);
    for (const Face* f : { &right, &left, &back }) {
        windowWall(s, *f, 0, f->len, low + .8f, high, 3, g);
        moulding(stone, *f, 0, f->len, low, { { 0, 0 }, { .4f, .15f }, { .4f, .6f }, { 0, .8f } }, kLime, 1, 1);
        moulding(stone, *f, 0, f->len, high, cornice(1.3f, 1.0f), kLime, 1, 1);
        // Ground floor: arched openings, some with roller doors for the baggage.
        const int n = (int)std::lround(f->len / 8.0f);
        const float step = f->len / (float)n;
        for (int i = 0; i < n; ++i) {
            const float x = step * (float)i, c = x + .5f * step;
            const Arch a{ c, 2.5f, 0, 2.6f, 1.6f };
            archWall(stone, *f, x, x + step, low, a, 0, .7f, kLime, 12);
            archRing(stone, *f, a, .4f, 0, .12f, kLime * 1.04f, 12);
            if (i % 3 == 1 && f != &back) {
                archSheet(metal, *f, { a.cx, a.half, 3.0f, 3.0f, 1.2f }, -.62f, kIron, 12);
                Face d = f->moved(0, -.66f);
                rollDoor(s, d, c - 2.3f, c + 2.3f, 2.9f);
            } else {
                archSheet(s.body.glow, *f, a, -.7f, kRoom * 1.6f, 12);
                archBars(s.fine.at(f->at(c, 0, 0)).of(NySkin::Ironwork), *f, a, 6, 1.05f, .05f, -.7f, -.55f, kIron);
            }
            if (i % 2 == 0) lantern(s, *f, x + .02f + (i ? 0.0f : .5f), 3.6f, .9f, kIron, i % 6 == 0);
        }
    }
    roof(s, u0, u1, v0, v1, high + 1.32f, 0, kLime);
    // Saw-tooth lights over the platforms, their glass to the north.
    const float y = high + 1.32f;
    for (float v = v0 + 6; v + 7 < v1 - 4; v += 8.2f) {
        const float a = u0 + 7, b = u1 - 7, h = 3.4f;
        facing(s.body.glow, -p.in, p.at(a, y, v), p.at(b, y, v), p.at(b, y + h, v), p.at(a, y + h, v), kRoomCool * 1.6f);
        facing(metal, p.in + Vec3(0, 1.5f, 0), p.at(a, y + h, v), p.at(b, y + h, v), p.at(b, y, v + 6.4f), p.at(a, y, v + 6.4f), kCopper * .8f);
        tri(stone, -p.r, p.at(a, y, v), p.at(a, y + h, v), p.at(a, y, v + 6.4f), kLimeDark);
        tri(stone, p.r, p.at(b, y, v), p.at(b, y + h, v), p.at(b, y, v + 6.4f), kLimeDark);
        SimpleMeshData& m = s.fine.at(p.at(.5f * w, 0, v)).of(NySkin::Metal);
        const Face f = p.front(a, b, v);
        for (int i = 0; i <= 20; ++i) bar(m, f, f.len * (float)i / 20.0f - .05f, f.len * (float)i / 20.0f + .05f, y, y + h, 0, .1f, kIron, kNoTop | kNoFoot);
    }
}

void forecourt(Site& s, float w) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0);
    SimpleMeshData& tar = s.of(NySkin::Asphalt);
    auto road = [&](float u0, float u1, float v0, float v1) { facing(tar, up, p.at(u0, .035f, v0), p.at(u1, .035f, v0), p.at(u1, .035f, v1), p.at(u0, .035f, v1), kAsphalt); };
    // In from the avenue at one end, along under the canopies, out at the other.
    road(3, w - 3, 5.2f, 10.0f);
    road(3, 8.2f, -4.7f, 5.2f);
    road(w - 8.2f, w - 3, -4.7f, 5.2f);
    for (float e : { 0.0f, 1.0f }) {                                       // cobbles where it crosses the pavement
        const float a = e > 0 ? w - 8.2f : 3.0f;
        SimpleMeshData& m = s.small.at(p.at(a, 0, 0)).of(NySkin::Stone);
        for (int i = 0; i < 7; ++i) facing(m, up, p.at(a + .74f * (float)i + .05f, .06f, -4.5f), p.at(a + .74f * (float)i + .68f, .06f, -4.5f), p.at(a + .74f * (float)i + .68f, .06f, -.2f), p.at(a + .74f * (float)i + .05f, .06f, -.2f), kGranite * (.8f + .3f * s.rnd()));
    }
    SimpleMeshData& paint = s.body.paint;
    for (float u = 12; u < w - 12; u += 3.0f) facing(paint, up, p.at(u, .055f, 7.55f), p.at(u + 1.5f, .055f, 7.55f), p.at(u + 1.5f, .055f, 7.67f), p.at(u, .055f, 7.67f), Vec3(200.75f, 200.75f, 200.72f));
    // The island: lawn, a founder in bronze on a drum, two flags, standard lamps.
    const float a = 9.4f, b = w - 9.4f, v0 = .4f, v1 = 4.4f, mid = .5f * w;
    SimpleMeshData& stone = s.small.at(p.at(mid, 0, 2)).of(NySkin::Stone);
    planter(s, a, mid - 5, v0, v1, .5f, kGranite, 12);
    planter(s, mid + 5, b, v0, v1, .5f, kGranite, 12);
    for (float u : { a + 4, b - 4 }) tree(s, p.at(u, .4f, 2.4f), 6.0f, 1.7f, false);
    for (int i = 0; i < 3; ++i) lathe(stone, p.at(mid, 0, 2.4f), { { 2.2f - .4f * (float)i, .18f * (float)i }, { 2.2f - .4f * (float)i, .18f * (float)(i + 1) }, { 1.0f, .18f * (float)(i + 1) } }, kGranite, 28);
    lathe(stone, p.at(mid, 0, 2.4f), { { 1.1f, .54f }, { 1.0f, .7f }, { .9f, 2.3f }, { 1.1f, 2.5f }, { 1.1f, 2.65f }, { 0, 2.65f } }, kGranite, 24);
    figure(s.fine.at(p.at(mid, 0, 2.4f)).of(NySkin::Metal), p.at(mid, 2.65f, 2.4f), 2.5f, -p.in, Vec3(.13f, .22f, .18f), .7f);
    s.solid(mid - 1.6f, mid + 1.6f, 0, 2.6f, .8f, 4.0f);
    for (float e : { -1.0f, 1.0f }) {
        flagpole(s, p.at(mid + e * 11, .42f, 2.4f), 14, e < 0 ? Vec3(.06f, .10f, .26f) : Vec3(.34f, .05f, .04f), Vec3(.60f, .56f, .46f));
        lampPost(s, p.at(mid + e * 3.7f, 0, 2.4f), 4.6f, 5, kIron);
        lampPost(s, p.at(mid + e * 28.2f, 0, 2.2f), 4.6f, 5, kIron);
    }
    bollards(s, p.at(a + .4f, 0, 11.0f), p.at(b - .4f, 0, 11.0f), 11);
    // Kerbs: low, so nothing to stop at.
    SimpleMeshData& kerb = s.fine.at(p.at(mid, 0, 10)).of(NySkin::Stone);
    s.box(kerb, 3, w - 3, 0, .13f, 10.0f, 10.18f, kGranite * 1.2f);
    s.box(kerb, 8.4f, w - 8.4f, 0, .13f, 5.0f, 5.18f, kGranite * 1.2f);
}

// Behind the wing: the taxi rank, the mail dock and the power house.
void yard(Site& s, float w, float v0, float v1) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0), brick(.40f, .18f, .12f);
    SimpleMeshData &bricks = s.of(NySkin::Brick), &stone = s.of(NySkin::Stone), &metal = s.of(NySkin::Metal);
    facing(s.of(NySkin::Asphalt), up, p.at(.3f, .03f, v0 + .4f), p.at(w - .3f, .03f, v0 + .4f), p.at(w - .3f, .03f, v1 - .3f), p.at(.3f, .03f, v1 - .3f), kAsphalt);
    // The rank: an island under an iron and glass roof on five posts.
    const float mid = v0 + 11;
    s.box(s.fine.at(p.at(.5f * w, 0, mid)).of(NySkin::Pavement), 10, w - 10, 0, .14f, mid - 1.6f, mid + 1.6f, kPave);
    SimpleMeshData& iron = s.fine.at(p.at(.5f * w, 0, mid)).of(NySkin::Metal);
    for (int i = 0; i < 5; ++i) {
        const float u = 12 + (w - 24) * (float)i / 4.0f;
        lathe(iron, p.at(u, .14f, mid), { { .2f, 0 }, { .2f, .4f }, { .09f, .6f }, { .08f, 3.1f }, { .16f, 3.3f } }, kIron, 10);
        for (float e : { -1.0f, 1.0f }) { beam(iron, p.at(u, 2.6f, mid), p.at(u, 3.55f, mid + e * 2.6f), .05f, kIron); beam(iron, p.at(u, 3.4f, mid), p.at(u, 3.62f, mid + e * 2.8f), .05f, kIron); }
        s.solid(u - .15f, u + .15f, 0, 3.4f, mid - .15f, mid + .15f, Surface::Metal);
        if (i % 2 == 0) { ball(s.fine.at(p.at(u, 0, mid)).glow, p.at(u + .6f, 3.0f, mid), Vec3(.17f, .17f, .17f), kWarm * .8f); s.lamp(p.at(u + .6f, 2.8f, mid), 200, 16); }
        if (i < 4) bench(s, p.at(u + .125f * (w - 24), .14f, mid), p.r, Vec3(.30f, .19f, .11f), kIron, true);
    }
    for (float e : { -1.0f, 1.0f })
        for (float q : { 1.0f, -1.0f }) facing(iron, up * q, p.at(9, 3.45f, mid), p.at(w - 9, 3.45f, mid), p.at(w - 9, 3.70f, mid + e * 2.9f), p.at(9, 3.70f, mid + e * 2.9f), kGlassTint * 2.0f);
    for (float e : { -1.0f, 1.0f }) s.box(iron, 9, w - 9, 3.6f, 3.85f, mid + e * 2.9f - .05f, mid + e * 2.9f + .05f, kIron);
    letters(iron, p.back(9, w - 9, mid + 2.95f), .5f * (w - 18), 3.95f, .6f, "TAXICABS", 0, Vec3(.6f, .45f, .06f));
    for (float u = 11; u < w - 11; u += 6.0f) for (float e : { -4.6f, 4.6f })
        facing(s.body.paint, up, p.at(u, .05f, mid + e), p.at(u + .12f, .05f, mid + e), p.at(u + .12f, .05f, mid + e * .45f), p.at(u, .05f, mid + e * .45f), Vec3(200.7f, 200.52f, 200.08f));
    // The power house: tall round-headed windows, a tiled roof, one stack.
    const float a = 4, b = 42, c = v0 + 23, d = v1 - 3, eave = 12;
    for (int i = 0; i < 4; ++i) {
        const Face f = p.wall(i, a, b, c, d);
        const int n = std::max(1, (int)std::lround(f.len / 4.8f));
        const float step = f.len / (float)n;
        for (int k = 0; k < n; ++k) {
            const float x = step * (float)k;
            const Arch q{ x + .5f * step, 1.35f, 1.8f, 7.6f, 1.35f };
            panel(bricks, f, x, x + step, 0, q.foot, 0, brick * .8f);
            archWall(bricks, f, x, x + step, eave, q, 0, .4f, brick, 12);
            archRing(stone, f, q, .3f, 0, .08f, kLimeDark, 12);
            archSheet(s.body.glow, f, q, -.4f, kRoom * 1.4f, 12);
            archBars(s.fine.at(f.at(x, 0, 0)).of(NySkin::Ironwork), f, q, 4, .95f, .035f, -.4f, -.3f, kIron);
            bar(bricks, f, x, x + .5f, 0, eave, 0, .18f, brick * 1.08f, kNoTop | kNoFoot);
        }
        dentils(s.fine.at(f.at(.5f * f.len, 0, 0)).of(NySkin::Brick), f, 0, f.len, eave - .55f, .55f, .3f, .3f, 0, .25f, brick);
        moulding(stone, f, 0, f.len, eave, cornice(.6f, .5f), kLimeDark, 1, 1);
    }
    const float ridge = .5f * (c + d), y0 = eave + .65f, y1 = y0 + 4.6f;
    for (float e : { -1.0f, 1.0f }) {
        const float v = e < 0 ? c : d;
        facing(metal, p.in * e + up, p.at(a, y0, v), p.at(b, y0, v), p.at(b, y1, ridge), p.at(a, y1, ridge), kCopper * .8f);
        tri(bricks, p.r * e, p.at(e < 0 ? a : b, y0, c), p.at(e < 0 ? a : b, y0, d), p.at(e < 0 ? a : b, y1, ridge), brick);
    }
    s.box(s.body.glow, a + 5, b - 5, y1 - .5f, y1 + .8f, ridge - 1.2f, ridge + 1.2f, kRoomCool);
    s.box(metal, a + 4.6f, b - 4.6f, y1 + .8f, y1 + 1.05f, ridge - 1.6f, ridge + 1.6f, kCopper * .7f);
    s.solid(a, b, 0, eave + 2, c, d);
    const Vec3 st = p.at(50, 0, .5f * (c + d));
    const size_t from = bricks.verts.size();
    lathe(bricks, st, { { 2.7f, 0 }, { 2.7f, 3.0f }, { 2.3f, 3.4f }, { 1.6f, 33 }, { 2.0f, 34 }, { 2.0f, 35.2f }, { 1.6f, 36 }, { 1.2f, 36 } }, brick, 20);
    smooth(bricks, from);
    for (float h : { 12.0f, 20.0f, 28.0f }) { const float r = 2.3f - .7f * (h - 3.4f) / 29.6f; lathe(metal, st, { { r + .04f, h }, { r + .04f, h + .25f } }, kIron, 20); }
    s.solid(47.4f, 52.6f, 0, 34, .5f * (c + d) - 2.6f, .5f * (c + d) + 2.6f);
    // Railings to the streets, with ways in left at the taxi rank.
    for (float u : { .4f, w - .4f }) {
        const float from_ = c - 1;
        SimpleMeshData& m = s.small.at(p.at(u, 0, c + 8)).of(NySkin::Metal);
        s.box(stone, u - .22f, u + .22f, 0, .5f, from_, v1 - .3f, kGranite);
        for (float v = from_ + .1f; v < v1 - .3f; v += .32f) beam(m, p.at(u, .5f, v), p.at(u, 2.3f, v), .016f, kIron);
        for (float y : { .75f, 2.05f }) s.box(m, u - .03f, u + .03f, y, y + .06f, from_, v1 - .3f, kIron);
        s.solid(u - .12f, u + .12f, 0, 2.3f, from_, v1 - .3f, Surface::Metal);
    }
    SimpleMeshData& m = s.small.at(p.at(.5f * w, 0, v1)).of(NySkin::Metal);
    s.box(stone, .2f, w - .2f, 0, .5f, v1 - .62f, v1 - .18f, kGranite);
    for (float u = .5f; u < w - .3f; u += .32f) beam(m, p.at(u, .5f, v1 - .4f), p.at(u, 2.3f, v1 - .4f), .016f, kIron);
    for (float y : { .75f, 2.05f }) s.box(m, .2f, w - .2f, y, y + .06f, v1 - .43f, v1 - .37f, kIron);
    s.solid(.2f, w - .2f, 0, 2.3f, v1 - .52f, v1 - .28f, Surface::Metal);
    // Mail carts and a coal heap by the stack.
    for (int i = 0; i < 5; ++i) {
        const float u = 45.5f + 2.1f * (float)i, v = c + 1.5f;
        SimpleMeshData &t = s.small.at(p.at(u, 0, v)).of(NySkin::Wood), &ir = s.small.at(p.at(u, 0, v)).of(NySkin::Metal);
        s.box(t, u - .5f, u + .5f, .5f, .62f, v - 1.0f, v + 1.0f, Vec3(.32f, .22f, .13f));
        for (float e : { -.97f, .97f }) s.box(t, u - .5f, u + .5f, .62f, 1.3f, v + e - .03f, v + e + .03f, Vec3(.28f, .19f, .11f));
        for (float e : { -.52f, .52f }) for (float q : { -.6f, .6f }) rod(ir, p.at(u + e - .03f, .25f, v + q), p.at(u + e + .03f, .25f, v + q), .25f, .25f, kIron, 12);
        for (int k = 0; k < 3; ++k) blob(s.small.at(p.at(u, 0, v)).of(NySkin::Plaster), p.at(u + .15f * (s.rnd() - .5f), .85f, v - .55f + .55f * (float)k), p.r * .36f, up * .26f, p.in * .28f, Vec3(.45f, .40f, .30f), 5, 8);
    }
    s.solid(45, 54.4f, 0, 1.2f, c + .5f, c + 2.5f, Surface::Wood);
}
}

void terminal(const NyBlock& b, NyDetail& out) {
    const Plan plan(b, Plan::West);
    Site s(out, plan, 0x7E41Au);
    const float w = plan.w, hall = 98, end = 178;
    forecourt(s, w);
    front(s, w);
    concourse(s, w, hall);
    wing(s, w, hall, end);
    yard(s, w, end, plan.deep);
    terminalHalls(s);                              // the rooms, and the solids of hall and wing
    out.labels.push_back({ "Harlan Terminal", plan.at(.5f * w, 0, 50), 1 });
}

} } // namespace pm::nya
