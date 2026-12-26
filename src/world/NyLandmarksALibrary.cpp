// The Aldersey Library: white marble, 1908. Lions and a stair from the avenue to
// a terrace, a second stair to a porch of three arches; reading room and book
// stacks behind; the last third of the block is its garden. Front (u) on the
// avenue, 63 m, looking east.
#include "NyLandmarksA.h"
#include "NyLandmarksAKit.h"
#include "NyHallsA.h"
#include "NyHallsAKit.h"
#include <algorithm>

namespace pm { namespace nya {
using namespace nymesh;
namespace {

const float kTerrace = 1.2f, kFloor = 3.0f;         // the two levels the stairs climb to
const float kEnt = 14.2f, kTop = 17.0f;             // entablature, and the roof edge over it
const Vec3 kBronzeGreen(.13f, .22f, .18f), kGravel(.46f, .42f, .34f), kLawn(.85f, .85f, .85f);

// Lying down with its head up, paws over the edge; about 3.4 m long at size 1.
void lion(SimpleMeshData& m, const Vec3& at0, const Vec3& ahead, float size, const Vec3& col, float turn) {
    const size_t from = m.verts.size();
    const Vec3 up(0, 1, 0), side = cross(up, ahead);
    const Vec3 X = side * size, Y = up * size, Z = ahead * size;
    auto at = [&](float x, float y, float z) { return at0 + X * x + Y * y + Z * z; };
    auto part = [&](float x, float y, float z, float a, float b, float c, int r = 8, int s = 14) { blob(m, at(x, y, z), X * a, Y * b, Z * c, col, r, s); };
    part(0, .58f, -.25f, .40f, .40f, 1.05f, 9, 16);                         // barrel
    part(0, .60f, -1.05f, .44f, .46f, .52f, 9, 16);                         // rump
    part(0, .72f, .62f, .43f, .55f, .55f, 9, 16);                           // chest
    // The head is turned a little to one side; the mane goes with it.
    const Vec3 look = normalize(ahead + side * turn), hs = cross(up, look), H = look * size, S = hs * size;
    const Vec3 neck = at(0, 1.22f, .78f);
    auto head = [&](float x, float y, float z) { return neck + S * x + Y * y + H * z; };
    blob(m, neck, S * .50f, Y * .60f, H * .46f, col, 9, 16);
    for (int row = 0; row < 4; ++row)                                       // locks, row over row, swept back
        for (int i = 0; i < 13; ++i) {
            const float a = -2.5f + 5.0f * ((float)i + .5f * (float)(row & 1)) / 12.5f, r = .36f + .07f * (float)row;
            const Vec3 d = S * std::sin(a) + Y * std::cos(a);
            const Vec3 b = head(0, .06f, .34f - .19f * (float)row) + d * r, e = b + d * .05f - H * .19f - Y * .13f;
            rod(m, b, e, .115f * size, .05f * size, col, 7);
        }
    for (int i = 0; i < 9; ++i) {                                           // the ruff down the breast
        const float x = -.32f + .08f * (float)i;
        rod(m, head(x, -.22f - .10f * (float)(i & 1), .36f), head(.8f * x, -.62f + .5f * std::fabs(x), .42f), .085f * size, .02f * size, col, 6);
    }
    blob(m, head(0, .16f, .36f), S * .25f, Y * .27f, H * .30f, col, 8, 14);
    blob(m, head(0, .07f, .64f), S * .16f, Y * .125f, H * .15f, col, 7, 12);
    blob(m, head(0, -.07f, .58f), S * .12f, Y * .065f, H * .15f, col, 6, 10);
    block(m, head(0, .155f, .745f), S * .07f, Y * .035f, H * .04f, col * .6f);
    for (float e : { -1.0f, 1.0f }) {
        rod(m, head(e * .06f, .30f, .60f), head(e * .19f, .29f, .52f), .055f * size, .04f * size, col, 7);      // brow
        blob(m, head(e * .105f, .225f, .605f), S * .035f, Y * .03f, H * .03f, col * .5f, 5, 8);
        blob(m, head(e * .075f, .045f, .70f), S * .085f, Y * .075f, H * .09f, col, 6, 10);                      // cheeks of the muzzle
        blob(m, head(e * .24f, .40f, .22f), S * .075f, Y * .10f, H * .05f, col, 6, 8);
        rod(m, at(e * .30f, .50f, .72f), at(e * .31f, .20f, 1.05f), .20f * size, .17f * size, col, 12);
        rod(m, at(e * .31f, .17f, 1.0f), at(e * .30f, .14f, 1.72f), .16f * size, .12f * size, col, 12);
        part(e * .30f, .12f, 1.82f, .165f, .12f, .22f, 7, 12);
        for (int t = 0; t < 4; ++t) part(e * .30f - .11f + .073f * (float)t, .075f, 1.98f, .042f, .062f, .07f, 5, 7);
        part(e * .36f, .44f, -.98f, .23f, .42f, .50f, 8, 14);               // thigh
        rod(m, at(e * .50f, .14f, -1.20f), at(e * .52f, .12f, -.42f), .13f * size, .10f * size, col, 10);
        part(e * .52f, .10f, -.33f, .12f, .10f, .19f, 6, 10);
    }
    Vec3 last = at(0, .42f, -1.5f);
    for (int i = 1; i <= 8; ++i) {                                          // the tail, round the near side
        const float a = .32f * (float)i;
        const Vec3 p = at(.62f * std::sin(a), std::max(.09f, .42f - .10f * (float)i), -1.5f - .16f * std::sin(a * 1.2f) + .11f * (float)i * (i > 4 ? 1.0f : .2f));
        rod(m, last, p, .065f * size, .06f * size, col, 7);
        last = p;
    }
    blob(m, last + Z * .1f, X * .09f, Y * .08f, Z * .19f, col, 6, 8);
    smooth(m, from, .35f);
}

// A gable: the flat triangle, sloped cornices over it, level one under it.
void pediment(Site& s, const Face& f, float x0, float x1, float y, float high, float out, const Vec3& col) {
    SimpleMeshData& m = s.of(NySkin::Stone);
    const float c = .5f * (x0 + x1);
    tri(m, f.n, f.at(x0 - .45f, y - .05f, .02f), f.at(x1 + .45f, y - .05f, .02f), f.at(c, y + high + .3f, .02f), col);
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 a = f.at(e < 0 ? x0 - .5f : x1 + .5f, y - .1f, 0), b = f.at(c, y + high + .15f, 0), d = b - a, n = normalize(cross(d, f.n)) * (e < 0 ? -1.0f : 1.0f);
        const Vec3 u = n.y < 0 ? -n : n;
        block(m, (a + b) * .5f + f.n * (.45f * out) + u * .16f, d * .5f, u * .16f, f.n * (.55f * out), col);
        block(m, (a + b) * .5f + f.n * (.5f * out) + u * .42f, d * .505f, u * .10f, f.n * (.68f * out), col * 1.05f);
    }
}

void approach(Site& s, float w) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0);
    const float mid = .5f * w;
    SimpleMeshData& stone = s.of(NySkin::Stone);
    const float a = mid - 11.5f, b = mid + 11.5f, edge = 3.64f;
    stairs(s, a, b, 0, kTerrace, 1.0f, edge, 8, kMarble);
    stairs(s, mid - 17, mid + 17, kTerrace, kFloor, 11.0f, 14.96f, 12, kMarble);
    // The terrace: flags in two marbles over one block, its wall to the avenue.
    s.solid(1, w - 1, 0, kTerrace, edge, 15);
    const int nu = 20, nv = 4;
    for (int i = 0; i < nu; ++i) for (int k = 0; k < nv; ++k) {
        const float u0 = 1 + (w - 2) * (float)i / nu, u1 = 1 + (w - 2) * (float)(i + 1) / nu, v0 = edge + (15 - edge) * (float)k / nv, v1 = edge + (15 - edge) * (float)(k + 1) / nv;
        facing(stone, up, p.at(u0, kTerrace, v0), p.at(u1, kTerrace, v0), p.at(u1, kTerrace, v1), p.at(u0, kTerrace, v1), kMarble * ((i + k) & 1 ? .82f : .70f));
    }
    const Face wall = p.front(1, w - 1, edge), l = p.left(1, edge, 20), r = p.right(w - 1, edge, 20);
    const std::vector<Pt> skirt = { { .18f, 0 }, { .18f, .3f }, { 0, .42f }, { 0, .98f }, { .14f, 1.04f }, { .14f, kTerrace }, { 0, kTerrace } };
    moulding(stone, wall, 0, a - 1, 0, skirt, kMarble * .92f, 1, 0);
    moulding(stone, wall, b - 1, wall.len, 0, skirt, kMarble * .92f, 0, 1);
    moulding(stone, l, 0, l.len, 0, skirt, kMarble * .92f, 0, 1);
    moulding(stone, r, 0, r.len, 0, skirt, kMarble * .92f, 1, 0);
    facing(stone, up, p.at(1, kTerrace, 15), p.at(3.2f, kTerrace, 15), p.at(3.2f, kTerrace, 20), p.at(1, kTerrace, 20), kMarble * .8f);
    facing(stone, up, p.at(w - 3.2f, kTerrace, 15), p.at(w - 1, kTerrace, 15), p.at(w - 1, kTerrace, 20), p.at(w - 3.2f, kTerrace, 20), kMarble * .8f);
    s.solid(1, 3, 0, kTerrace, 15, 20);
    s.solid(w - 3, w - 1, 0, kTerrace, 15, 20);
    const float top = kTerrace;
    balustrade(s, p.at(1.3f, top, edge + .3f), p.at(a - 4.4f, top, edge + .3f), 1.0f, kMarble);
    balustrade(s, p.at(b + 4.4f, top, edge + .3f), p.at(w - 1.3f, top, edge + .3f), 1.0f, kMarble);
    balustrade(s, p.at(1.3f, top, edge + .6f), p.at(1.3f, top, 19.6f), 1.0f, kMarble);
    balustrade(s, p.at(w - 1.3f, top, edge + .6f), p.at(w - 1.3f, top, 19.6f), 1.0f, kMarble);
    // The lions, each on a block beside the stair.
    for (float e : { -1.0f, 1.0f }) {
        const float c = mid + e * 13.6f, v0 = .5f, v1 = 5.2f;
        NyPart& part = s.fine.at(p.at(c, 0, 3));
        SimpleMeshData& m = part.of(NySkin::Stone);
        s.box(m, c - 1.35f, c + 1.35f, 0, .35f, v0 - .2f, v1 + .2f, kMarble * .85f);
        s.box(m, c - 1.1f, c + 1.1f, .35f, 1.75f, v0, v1, kMarble * .95f);
        band(m, p, c - 1.1f, c + 1.1f, v0, v1, 1.75f, { { 0, 0 }, { .16f, .12f }, { .16f, .30f }, { 0, .30f } }, kMarble);
        s.box(m, c - 1.05f, c + 1.05f, 2.0f, 2.06f, v0 + .05f, v1 - .05f, kMarble);
        letters(part.of(NySkin::Bronze), p.front(c - 1.1f, c + 1.1f, v0), 1.1f, .9f, .32f, e < 0 ? "WISDOM" : "WONDER", .03f, kBronze);
        lion(m, p.at(c, 2.06f, 2.95f), -p.in, 1.18f, kMarble * 1.08f, -e * .35f);
        s.solid(c - 1.3f, c + 1.3f, 0, 3.6f, v0 - .1f, v1 + .1f);
    }
    // Along the terrace: urns, flags in bronze sockets, lamps, orange trees in tubs.
    for (float e : { -1.0f, 1.0f }) {
        for (float u : { 18.2f, 29.6f }) {
            SimpleMeshData& m = s.fine.at(p.at(mid + e * u, 0, 5)).of(NySkin::Stone);
            const float v = edge + .5f;
            s.box(m, mid + e * u - .55f, mid + e * u + .55f, top, top + 1.15f, v - .5f, v + .6f, kMarble);
            urn(m, p.at(mid + e * u, top + 1.15f, v + .05f), 1.9f, kMarble);
        }
        flagpole(s, p.at(mid + e * 23.5f, top, 6.6f), 17, e < 0 ? Vec3(.07f, .11f, .27f) : Vec3(.10f, .24f, .14f), Vec3(.62f, .59f, .50f));
        for (float u : { 15.4f, 27.0f }) lampPost(s, p.at(mid + e * u, top, u < 20 ? 9.4f : 8.6f), 4.2f, 5, kBronzeGreen);
        for (float u : { 20.0f, 25.2f }) {
            SimpleMeshData& t = s.small.at(p.at(mid + e * u, 0, 10)).of(NySkin::Wood);
            s.box(t, mid + e * u - .5f, mid + e * u + .5f, top, top + .85f, 11.0f, 12.0f, Vec3(.10f, .18f, .12f));
            tree(s, p.at(mid + e * u, top + .8f, 11.5f), 3.0f, .8f, false);
            s.solid(mid + e * u - .5f, mid + e * u + .5f, top, top + .9f, 11.0f, 12.0f, Surface::Wood);
        }
        bench(s, p.at(mid + e * 22.6f, top, 13.6f), p.r, kMarble * .7f, kGranite, false);
    }
}

// Three arches, coupled columns between them, statues over the columns; behind
// it an open porch with the doors.
void portico(Site& s, float w) {
    const Plan& p = s.plan;
    const float mid = .5f * w, u0 = mid - 16.4f, u1 = mid + 16.4f, wall = 17.6f, back = 23.4f;
    const Vec3 up(0, 1, 0);
    SimpleMeshData& stone = s.of(NySkin::Stone);
    const Face f = p.front(u0, u1, wall), in = p.front(u0, u1, back), rear = p.back(u0, u1, wall + 1.2f);
    const float c = .5f * f.len;
    const float cut[4] = { 0, c - 4.1f, c + 4.1f, f.len };
    NyPart& near_ = s.fine.at(f.at(c, 0, 0));
    for (int i = 0; i < 3; ++i) {
        const Arch a{ c + 8.2f * (float)(i - 1), 2.75f, kFloor, 9.7f, 2.75f };
        archWall(stone, f, cut[i], cut[i + 1], kEnt, a, 0, 1.2f, kMarble, 24);
        const Arch b{ rear.len - a.cx, a.half, a.foot, a.spring, a.rise };
        archWall(stone, rear, rear.len - cut[i + 1], rear.len - cut[i], 13.2f, b, 0, .05f, kMarble * .9f, 24);
        archRing(stone, f, a, .55f, 0, .18f, kMarble * 1.05f, 24);
        block(stone, f.at(a.cx, a.spring + a.rise + .4f, .2f), f.r * .45f, up * .8f, f.n * .36f, kMarble * 1.05f);
        for (float e : { -1.0f, 1.0f }) bar(stone, f, a.cx + e * (a.half + .28f) - .42f, a.cx + e * (a.half + .28f) + .42f, a.spring - .35f, a.spring, 0, .30f, kMarble);
        // The door of each arch, bronze, under a glazed lunette.
        const Arch d{ a.cx, 1.7f, kFloor, 8.2f, 1.7f };
        archWall(stone, in, cut[i], cut[i + 1], 13.2f, d, 0, .5f, kMarble * .93f, 18);
        archRing(stone, in, d, .35f, 0, .14f, kMarble, 18);
        archSheet(s.body.glow, in, { d.cx, d.half, 7.4f, 8.2f, 1.7f }, -.5f, kRoom * 3.0f, 18);
        archBars(near_.of(NySkin::Bronze), in, { d.cx, d.half, 7.4f, 8.2f, 1.7f }, 6, .8f, .04f, -.5f, -.38f, kBronze);
        bar(stone, in, d.cx - 1.7f, d.cx + 1.7f, 6.7f, 7.4f, -.5f, -.1f, kMarble);
        Face g = in; g.o.y = 0;
        openDoors(s, g, d.cx - 1.7f, d.cx + 1.7f, kFloor, 6.7f, -.48f, kBronze);
        // A lantern hangs in each arch; it is a real light.
        const Vec3 l = p.at(u0 + a.cx, 7.6f, .5f * (wall + back) + .4f);
        rod(near_.of(NySkin::Bronze), l + up * .8f, l + up * 5.5f, .025f, .025f, kBronze, 6);
        lathe(near_.glow, l, { { .30f, -.5f }, { .42f, .45f } }, kWarm * .75f, 8);
        lathe(near_.of(NySkin::Bronze), l, { { 0, -.85f }, { .33f, -.55f }, { .33f, -.48f }, { 0, -.48f } }, kBronze, 8);
        lathe(near_.of(NySkin::Bronze), l, { { .47f, .45f }, { .47f, .52f }, { .2f, .8f }, { 0, .95f } }, kBronze, 8);
        for (int k = 0; k < 8; ++k) { const float t = TWO_PI * (float)k / 8.0f; const Vec3 v(std::sin(t), 0, std::cos(t)); beam(near_.of(NySkin::Bronze), l + v * .31f - up * .5f, l + v * .43f + up * .45f, .02f, kBronze); }
        s.lamp(l - up * .6f, 300, 18);
    }
    // Porch: floor, coffered ceiling, end walls.
    for (int i = 0; i < 16; ++i) for (int k = 0; k < 4; ++k) {
        const float a = u0 + (u1 - u0) * (float)i / 16.0f, b = u0 + (u1 - u0) * (float)(i + 1) / 16.0f, x = 14.96f + (back - 14.96f) * (float)k / 4.0f, y = 14.96f + (back - 14.96f) * (float)(k + 1) / 4.0f;
        facing(stone, up, p.at(a, kFloor, x), p.at(b, kFloor, x), p.at(b, kFloor, y), p.at(a, kFloor, y), (i + k) & 1 ? kMarble * .85f : Vec3(.42f, .33f, .28f));
    }
    facing(stone, -up, p.at(u0, 13.2f, wall), p.at(u1, 13.2f, wall), p.at(u1, 13.2f, back), p.at(u0, 13.2f, back), kMarble * .75f);
    for (int i = 0; i <= 12; ++i) s.box(near_.of(NySkin::Marble), u0 + (u1 - u0 - .3f) * (float)i / 12.0f, u0 + (u1 - u0 - .3f) * (float)i / 12.0f + .3f, 12.85f, 13.19f, wall + 1.2f, back, kMarble * .9f);
    for (int i = 1; i < 3; ++i) s.box(near_.of(NySkin::Marble), u0, u1, 12.9f, 13.18f, wall + 1.2f + 1.5f * (float)i - .15f, wall + 1.2f + 1.5f * (float)i + .15f, kMarble * .9f);
    for (float e : { -1.0f, 1.0f }) {
        const float u = e < 0 ? u0 : u1;
        facing(stone, p.r * -e, p.at(u, kFloor, wall), p.at(u, kFloor, back), p.at(u, 13.2f, back), p.at(u, 13.2f, wall), kMarble * .9f);
        facing(stone, p.r * e, p.at(u, 0, 14.96f), p.at(u, 0, 20), p.at(u, kFloor, 20), p.at(u, kFloor, 14.96f), kMarble * .9f);
        facing(stone, p.r * e, p.at(u, kFloor, wall), p.at(u, kFloor, 20), p.at(u, kEnt, 20), p.at(u, kEnt, wall), kMarble);
    }
    facing(stone, -p.in, p.at(u0, kTerrace, 14.96f), p.at(mid - 17, kTerrace, 14.96f), p.at(mid - 17, kFloor, 14.96f), p.at(u0, kFloor, 14.96f), kMarble);
    // Coupled columns on pedestals, the entablature breaking forward over them.
    for (int i = 0; i < 4; ++i) {
        const float x = c + (i < 2 ? -13.6f + 9.5f * (float)i : 4.1f + 9.5f * (float)(i - 2)), half = i == 0 || i == 3 ? 1.75f : 1.35f, q = i == 0 || i == 3 ? .85f : .68f;
        const float ph = 1.15f;
        bar(stone, f, x - half, x + half, kFloor, kFloor + ph, 0, 1.75f, kMarble);
        moulding(stone, f, x - half, x + half, kFloor + ph - .15f, { { 1.75f, 0 }, { 1.86f, .06f }, { 1.86f, .15f } }, kMarble);
        for (float e : { -q, q }) {
            column(stone, f.at(x + e, kFloor + ph, .92f), kEnt - kFloor - ph, .56f, Capital::Leaves, kMarble * 1.08f, 12);
            bar(stone, f, x + e - .5f, x + e + .5f, kFloor + ph, kEnt, 0, .14f, kMarble, kNoTop | kNoFoot);
        }
        bar(stone, f, x - half, x + half, kEnt, kTop - 1.0f, 0, 1.6f, kMarble, kNoTop);
        moulding(stone, f, x - half, x + half, kEnt + .6f, { { 1.6f, 0 }, { 1.72f, .1f }, { 1.72f, .25f }, { 1.6f, .3f } }, kMarble);
        std::vector<Pt> k = cornice(1.0f, .8f);
        for (Pt& t : k) t.d += 1.6f;
        k.back().d = 0;
        moulding(stone, f, x - half, x + half, kTop - 1.0f, k, kMarble);
        s.solid(u0 + x - half, u0 + x + half, kFloor, kEnt, wall - 1.75f, wall);
        // History, Poetry, Science, Law.
        bar(stone, f, x - .8f, x + .8f, kTop + .08f, kTop + .5f, .1f, 1.55f, kMarble);
        figure(stone, f.at(x, kTop + .5f, .8f), 3.3f, f.n, kMarble * 1.08f, i == 1 ? .8f : i == 2 ? .35f : 0.0f);
        // Piers of the arcade stop a body between the arches.
        s.solid(u0 + x - (i == 0 || i == 3 ? 2.75f : 1.35f), u0 + x + (i == 0 || i == 3 ? 2.75f : 1.35f), kFloor, kEnt, wall, wall + 1.2f);
    }
    // The attic, with what the place is called.
    moulding(stone, f, 0, f.len, kEnt, { { 0, 0 }, { .16f, 0 }, { .16f, .55f }, { .28f, .65f }, { .28f, .9f }, { .18f, .95f }, { .18f, kTop - 1.0f - kEnt } }, kMarble, 1, 1);
    std::vector<Pt> k = cornice(1.0f, .8f);
    for (Pt& t : k) t.d += .18f;
    const Face sides[2] = { p.left(u0, wall, 20), p.right(u1, wall, 20) };
    moulding(stone, f, 0, f.len, kTop - 1.0f, k, kMarble, 1, 1);
    moulding(stone, sides[0], 0, 2.4f, kTop - 1.0f, k, kMarble, 0, 1);
    moulding(stone, sides[1], 0, 2.4f, kTop - 1.0f, k, kMarble, 1, 0);
    for (const Face& q : sides) panel(stone, q, 0, 2.4f, kEnt, kTop - 1.0f, .18f, kMarble);
    s.box(stone, u0 + .4f, u1 - .4f, kTop, 22.0f, wall + .4f, wall + 7, kMarble * .80f, &kRoof);
    band(stone, p, u0 + .4f, u1 - .4f, wall + .4f, wall + 7, 21.2f, cornice(.9f, .6f), kMarble);
    const Face attic = p.front(u0 + .4f, u1 - .4f, wall + .4f);
    for (int i = 0; i < 3; ++i) {
        const float x = .5f * attic.len + 8.6f * (float)(i - 1);
        bar(near_.of(NySkin::Marble), attic, x - 3.4f, x + 3.4f, kTop + .9f, kTop + 3.6f, 0, .12f, kMarble * 1.05f);
        panel(near_.of(NySkin::Marble), attic, x - 3.1f, x + 3.1f, kTop + 1.2f, kTop + 3.3f, .14f, kMarble * .85f);
        static const char* line[3][2] = { { "OPEN TO", "ALL READERS" }, { "ALDERSEY", "LIBRARY" }, { "FOUNDED", "MDCCCXCV" } };
        for (int t = 0; t < 2; ++t) letters(near_.of(NySkin::Bronze), attic, x, kTop + 2.4f - .95f * (float)t, .62f, line[i][t], .18f, kBronze);
    }
    s.solid(u0, u1, 0, kFloor, 14.96f, back);
}

// The long building: two storeys to each side street, a pavilion at each end of
// the front, the reading room's roof over the middle, the book stacks behind.
void hall(Site& s, float w) {
    const Plan& p = s.plan;
    SimpleMeshData &stone = s.of(NySkin::Stone), &metal = s.of(NySkin::Metal);
    const float u0 = 3, u1 = w - 3, v0 = 20, v1 = 116, mid = .5f * w;
    const std::vector<Pt> ent = { { 0, 0 }, { .16f, 0 }, { .16f, .55f }, { .28f, .65f }, { .28f, .9f }, { .18f, .95f }, { .18f, kTop - 1.0f - kEnt } };
    std::vector<Pt> top = cornice(1.0f, .8f);
    for (Pt& t : top) t.d += .18f;
    const std::vector<Pt> plinth = { { .35f, 0 }, { .35f, 1.0f }, { .2f, 1.2f }, { .2f, 2.7f }, { .3f, 2.8f }, { .3f, kFloor }, { 0, kFloor } };
    band(stone, p, u0, u1, v0, v1, 0, plinth, kMarble * .92f);
    band(stone, p, u0, u1, v0, v1, kEnt, ent, kMarble);
    band(stone, p, u0, u1, v0, v1, kTop - 1.0f, top, kMarble);
    // Side and back walls: a bay is a square window, a tall arched one over it, and a pilaster.
    const Face walls[3] = { p.right(u1, v0, v1), p.left(u0, v0, v1), p.back(u0, u1, v1) };
    for (const Face& f : walls) {
        const int n = (int)std::lround(f.len / 5.6f);
        const float step = f.len / (float)n;
        for (int i = 0; i < n; ++i) {
            const float x = step * (float)i, c = x + .5f * step;
            const Arch a{ c, 1.35f, 7.2f, 11.2f, 1.35f }, sq{ c, 1.0f, 3.6f, 5.6f, .25f };
            NyPart& q = s.fine.at(f.at(c, 0, 0));
            archWall(stone, f, x, x + step, kEnt, a, 0, .55f, kMarble * .95f, 14);
            archWall(stone, f, x, x + step, a.foot, sq, 0, .45f, kMarble * .95f, 4);
            panel(stone, f, x, x + step, kFloor, sq.foot, 0, kMarble * .95f);
            const bool lit = s.rnd() < .7f;
            archSheet(lit ? s.body.glow : metal, f, a, -.55f, lit ? kRoom * 1.6f : kGlassTint, 14);
            archSheet(s.rnd() < .5f ? s.body.glow : metal, f, sq, -.45f, kRoom, 4);
            archBars(q.of(NySkin::Bronze), f, a, 4, .95f, .035f, -.55f, -.45f, kBronze);
            archBars(q.of(NySkin::Bronze), f, sq, 4, .7f, .03f, -.45f, -.38f, kBronze);
            archRing(q.of(NySkin::Marble), f, a, .32f, 0, .12f, kMarble, 14);
            block(q.of(NySkin::Marble), f.at(c, a.spring + a.rise + .2f, .12f), f.r * .28f, Vec3(0, .42f, 0), f.n * .2f, kMarble);
            bar(q.of(NySkin::Marble), f, c - 1.75f, c + 1.75f, a.foot - .3f, a.foot, 0, .3f, kMarble);
            for (float e : { -1.35f, 1.35f }) block(q.of(NySkin::Marble), f.at(c + e, a.foot - .55f, .12f), f.r * .14f, Vec3(0, .25f, 0), f.n * .14f, kMarble);
            bar(q.of(NySkin::Marble), f, c - 1.4f, c + 1.4f, 5.95f, 6.2f, 0, .22f, kMarble);
            const float b = x - .45f;
            if (i > 0) {
                bar(stone, f, b, b + .9f, kFloor, kEnt - .9f, 0, .22f, kMarble, kNoFoot);
                moulding(stone, f, b, b + .9f, kEnt - .9f, { { .22f, 0 }, { .30f, .08f }, { .24f, .2f }, { .42f, .7f }, { .46f, .88f }, { .1f, .9f } }, kMarble);
            }
        }
        for (float x : { 0.0f, f.len - 1.0f }) bar(stone, f, x, x + 1.0f, kFloor, kEnt, 0, .22f, kMarble, kNoFoot | kNoTop);
        dentils(s.fine.at(f.at(.5f * f.len, 0, 0)).of(NySkin::Marble), f, 0, f.len, kTop - .76f, .2f, .22f, .24f, .2f, .5f, kMarble);
    }
    // The front either side of the porch: pavilions with a niche of water.
    for (float e : { -1.0f, 1.0f }) {
        const float a = e < 0 ? u0 : u1 - 9.6f, b = a + 9.6f, face = v0 - 1.4f;
        const Face f = p.front(a, b, face);
        const Arch n{ 4.8f, 1.7f, 4.6f, 9.4f, 1.7f };
        moulding(stone, f, 0, f.len, 0, plinth, kMarble * .92f, 1, 1);
        panel(stone, f, 0, f.len, kFloor, n.foot, 0, kMarble);
        archWall(stone, f, 0, f.len, kEnt, n, 0, 1.1f, kMarble, 18);
        archRing(stone, f, n, .4f, 0, .16f, kMarble * 1.05f, 18);
        archSheet(stone, f, n, -1.1f, kMarble * .6f, 18);
        figure(stone, f.at(4.8f, n.foot + .35f, -.55f), 3.4f, f.n, kMarble * 1.05f, e < 0 ? .3f : .6f);
        bar(stone, f, 4.0f, 5.6f, n.foot, n.foot + .35f, -1.0f, -.1f, kMarble);
        SimpleMeshData& m = s.fine.at(f.at(4.8f, 0, .8f)).of(NySkin::Stone);
        lathe(m, f.at(4.8f, kTerrace, .9f), { { .5f, 0 }, { .35f, .3f }, { .4f, .7f }, { 1.5f, 1.25f }, { 1.6f, 1.4f }, { 1.4f, 1.4f }, { 0, 1.2f } }, kMarble, 24);
        lathe(s.fine.at(f.at(4.8f, 0, .8f)).of(NySkin::Metal), f.at(4.8f, kTerrace, .9f), { { 1.42f, 1.33f }, { 0, 1.331f } }, kGlassTint * 1.6f, 20);
        s.solid(a, b, 0, kTop, face, v0 + 1);
        s.solid(a + 3.3f, a + 6.3f, kTerrace, kTerrace + 1.4f, face - 2.4f, face, Surface::Stone);
        for (float x : { .15f, 1.7f, 6.9f, 8.45f }) {
            bar(stone, f, x, x + 1.0f, kFloor, kEnt - .9f, 0, .26f, kMarble, kNoFoot);
            moulding(stone, f, x, x + 1.0f, kEnt - .9f, { { .26f, 0 }, { .34f, .08f }, { .28f, .2f }, { .46f, .7f }, { .50f, .88f }, { .1f, .9f } }, kMarble);
        }
        const Face sd[2] = { p.left(a, face, v0), p.right(b, face, v0) };
        for (int i = 0; i < 2; ++i) {
            panel(stone, sd[i], 0, 1.4f, kFloor, kEnt, 0, kMarble);
            moulding(stone, sd[i], 0, 1.4f, 0, plinth, kMarble * .92f, i ? 1 : 0, i ? 0 : 1);
            moulding(stone, sd[i], 0, 1.4f, kEnt, ent, kMarble, i ? 1 : 0, i ? 0 : 1);
            moulding(stone, sd[i], 0, 1.4f, kTop - 1.0f, top, kMarble, i ? 1 : 0, i ? 0 : 1);
        }
        moulding(stone, f, 0, f.len, kEnt, ent, kMarble, 1, 1);
        moulding(stone, f, 0, f.len, kTop - 1.0f, top, kMarble, 1, 1);
        pediment(s, f, -.2f, f.len + .2f, kTop + .1f, 2.7f, .9f, kMarble);
        // Its roof runs back into the main one.
        const Vec3 ridge = f.at(4.8f, kTop + 2.9f, 0), run = p.in * 12.0f;
        for (float q : { -1.0f, 1.0f }) {
            const Vec3 eave = f.at(4.8f + q * 5.1f, kTop + .05f, 0);
            facing(metal, f.r * q + Vec3(0, 1.5f, 0), eave, ridge, ridge + run, eave + run, kCopper);
        }
        tri(stone, p.in, f.at(-.3f, kTop, -12), f.at(9.9f, kTop, -12), ridge + run, kMarble);
        panel(stone, p.front(e < 0 ? b : mid + 16.4f, e < 0 ? mid - 16.4f : a, v0), 0, std::fabs(mid - 16.4f - (u0 + 9.6f)), kFloor, kEnt, 0, kMarble);
    }
    roof(s, u0, u1, v0, v1, kTop + .1f, 1.0f, kMarble);
    s.solid(u0, mid - 16.4f, 0, kTop, v0, 24.4f);
    s.solid(mid + 16.4f, u1, 0, kTop, v0, 24.4f);
    // The reading room: a clerestory of round-headed lights under a copper hip.
    const float a = 13, b = w - 13, c = 38, d = 108, eave = 24.6f;
    for (int i = 0; i < 4; ++i) {
        const Face f = p.wall(i, a, b, c, d);
        const int n = (int)std::lround(f.len / 5.2f);
        const float step = f.len / (float)n;
        for (int k = 0; k < n; ++k) {
            const Arch q{ step * ((float)k + .5f), 1.7f, kTop + 1.8f, kTop + 4.4f, 1.7f };
            panel(stone, f, step * (float)k, step * (float)(k + 1), kTop, q.foot, 0, kMarble);
            archWall(stone, f, step * (float)k, step * (float)(k + 1), eave, q, 0, .4f, kMarble, 14);
            archSheet(s.body.glow, f, q, -.4f, kRoom * 2.2f, 14);
            archBars(s.fine.at(f.at(q.cx, 0, 0)).of(NySkin::Bronze), f, q, 6, .8f, .035f, -.4f, -.3f, kBronze);
        }
        moulding(stone, f, 0, f.len, eave, cornice(.8f, .7f), kMarble, 1, 1);
    }
    const float y0 = eave + .85f, y1 = y0 + 5.4f, in = 12.5f, o = .6f;
    const Vec3 r0 = p.at(mid, y1, c + in + 3), r1 = p.at(mid, y1, d - in - 3), up(0, 1, 0);
    const Vec3 k[4] = { p.at(a - o, y0, c - o), p.at(b + o, y0, c - o), p.at(b + o, y0, d + o), p.at(a - o, y0, d + o) };
    tri(metal, up - p.in, k[0], k[1], r0, kCopper);
    tri(metal, up + p.in, k[2], k[3], r1, kCopper);
    facing(metal, up + p.r, k[1], k[2], r1, r0, kCopper);
    facing(metal, up - p.r, k[3], k[0], r0, r1, kCopper);
    SimpleMeshData& seam = s.fine.at(p.at(mid, 0, .5f * (c + d))).of(NySkin::Metal);
    for (int i = 1; i < 28; ++i) {                                           // standing seams, and a crest along the ridge
        const float t = (float)i / 28.0f;
        for (int q = 0; q < 2; ++q) {
            const Vec3 e = lerp(q ? k[1] : k[0], q ? k[2] : k[3], t);
            const float v = dot(e - p.o, p.in), run = in + 3 + o, near_ = std::min(1.0f, std::min(v - (c - o), d + o - v) / run);
            beam(seam, e + up * .02f, lerp(e, p.at(mid, y1, v), near_) + up * .02f, .05f, kCopper * .8f);
        }
    }
    beam(metal, r0, r1, .22f, kCopper * .8f);
    // The stacks: slits seven floors high between buttresses, no ornament at all.
    const float s0 = v1, s1 = 146;
    for (const Face& f : { p.right(w - 8, s0, s1), p.left(8, s0, s1), p.back(8, w - 8, s1) }) {
        const int n = (int)std::lround(f.len / 2.6f);
        const float step = f.len / (float)n;
        for (int i = 0; i < n; ++i) {
            const float x = step * (float)i;
            const bool side = i == 0 || i == n - 1;
            bar(stone, f, x, x + step - .9f, 0, 19, -.5f, 0, kMarble * .92f, kNoTop | kNoFoot | (i == 0 ? (unsigned)kNoLeft : 0u));
            bar(stone, f, x + step - .9f, x + step, 0, 3.4f, -.5f, -.1f, kMarble * .85f, kNoFoot | kNoEnds);
            bar(stone, f, x + step - .9f, x + step, 17.4f, 19, -.5f, -.1f, kMarble * .85f, kNoTop | kNoEnds);
            for (int q = 0; q < 7; ++q) {
                const bool lit = s.rnd() < .4f;
                panel(lit ? s.body.glow : metal, f, x + step - .9f, x + step, 3.4f + 2.0f * (float)q, 5.3f + 2.0f * (float)q, -.48f, lit ? kRoom * 1.2f : kGlassTint);
                bar(metal, f, x + step - .9f, x + step, 5.3f + 2.0f * (float)q, 5.4f + 2.0f * (float)q, -.5f, -.3f, kIron, kNoEnds);
            }
            if (!side) bar(stone, f, x + .5f, x + step - 1.4f, 0, 16, 0, .35f, kMarble * .92f, kNoFoot);
        }
        bar(stone, f, f.len - .02f, f.len, 0, 19, -.5f, 0, kMarble * .92f, kNoTop | kNoFoot | kNoFront);
        moulding(stone, f, 0, f.len, 19, cornice(.8f, .6f), kMarble, 1, 1);
    }
    roof(s, 8, w - 8, s0, s1, 19.85f, 0, kMarble);
    s.box(stone, 20, w - 20, 19.85f, 22.4f, s0 + 8, s1 - 8, kMarble * .9f, &kRoof);
    s.solid(8, w - 8, 0, 20, s0, s1);
    // Service strips either side of the stacks: planted, a door with a light over it.
    for (float e : { -1.0f, 1.0f }) {
        const float x0 = e < 0 ? 3.0f : w - 7.4f;
        planter(s, x0, x0 + 4.4f, s0 + 8, s1 - 1, .5f, kMarble * .8f, 14);
        for (float v : { s0 + 12, s0 + 21 }) tree(s, p.at(x0 + 2.2f, .4f, v), 6.5f, 1.8f, false);
        const Face f = e < 0 ? p.left(8, s0, s1) : p.right(w - 8, s0, s1);
        const float x = e < 0 ? f.len - 4 : 4;
        bar(s.small.at(f.at(x, 0, 0)).of(NySkin::Marble), f, x - 1.3f, x + 1.3f, 0, 3.0f, 0, .42f, kMarble, kNoFoot);
        doors(s, f, x - .9f, x + .9f, 0, 2.6f, 2, .44f, kBronzeGreen);
        lantern(s, f.moved(0, .42f), x, 3.3f, .7f, kBronzeGreen);
    }
}

// Two chairs and a round table, as they stand about in the garden.
void tableSet(Site& s, const Vec3& c, float turn) {
    NyPart& q = s.small.at(c);
    SimpleMeshData& m = q.of(NySkin::Metal);
    const Vec3 up(0, 1, 0), green(.07f, .20f, .12f);
    lathe(m, c, { { .22f, 0 }, { .03f, .05f }, { .03f, .70f }, { .36f, .70f }, { .36f, .73f }, { 0, .73f } }, green, 12);
    for (float e : { 0.0f, PI * .9f }) {
        const Vec3 d(std::sin(turn + e), 0, std::cos(turn + e)), r = cross(up, d), k = c + d * .72f;
        block(m, k + up * .45f, r * .20f, up * .015f, d * .20f, green);
        block(m, k + d * .22f + up * .74f, r * .20f, up * .10f, d * .012f, green);
        for (float x : { -.18f, .18f }) { beam(m, k + r * x - d * .2f, k + r * x + d * .17f + up * .45f, .012f, green); beam(m, k + r * x + d * .24f, k + r * x - d * .05f + up * .45f, .012f, green); beam(m, k + r * x + d * .17f + up * .45f, k + r * x + d * .23f + up * .85f, .012f, green); }
    }
}

void garden(Site& s, float w, float v0, float v1) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0), wood(.30f, .19f, .11f);
    const float mid = .5f * w;
    SimpleMeshData &pave = s.of(NySkin::Pavement), &grass = s.of(NySkin::Grass);
    facing(pave, up, p.at(1, .035f, v0), p.at(w - 1, .035f, v0), p.at(w - 1, .035f, v1 - 1), p.at(1, .035f, v1 - 1), kGravel);
    const float l0 = 17, l1 = w - 17, a = v0 + 24, b = v1 - 25;
    // The lawn, a hand high inside a stone kerb, and beds of flowers along it.
    facing(grass, up, p.at(l0, .16f, a), p.at(l1, .16f, a), p.at(l1, .16f, b), p.at(l0, .16f, b), kLawn);
    SimpleMeshData& kerb = s.of(NySkin::Stone);
    s.box(kerb, l0 - .35f, l1 + .35f, 0, .2f, a - .35f, a, kMarble * .8f); s.box(kerb, l0 - .35f, l1 + .35f, 0, .2f, b, b + .35f, kMarble * .8f);
    s.box(kerb, l0 - .35f, l0, 0, .2f, a, b, kMarble * .8f); s.box(kerb, l1, l1 + .35f, 0, .2f, a, b, kMarble * .8f);
    for (float e : { -1.0f, 1.0f }) {
        const float u0 = e < 0 ? l0 - 2.4f : l1 + .6f;
        for (float v = a + 1; v + 9 < b; v += 11.5f) {
            NyPart& q = s.small.at(p.at(u0, 0, v + 4));
            facing(q.of(NySkin::Grass), up, p.at(u0, .10f, v), p.at(u0 + 1.8f, .10f, v), p.at(u0 + 1.8f, .10f, v + 9), p.at(u0, .10f, v + 9), kLawn * .6f);
            for (int i = 0; i < 44; ++i) {
                const Vec3 c = p.at(u0 + .15f + 1.5f * s.rnd(), .10f, v + .2f + 8.6f * s.rnd());
                const float h = .22f + .2f * s.rnd(), t = s.rnd();
                tri(q.of(NySkin::Grass), p.r, c - p.in * .08f, c + p.in * .08f, c + up * h, Vec3(.8f, .85f, .7f));
                tri(q.of(NySkin::Grass), -p.r, c - p.in * .08f, c + p.in * .08f, c + up * h, Vec3(.8f, .85f, .7f));
                ball(q.of(NySkin::Plaster), c + up * h, Vec3(.065f, .05f, .065f), t < .35f ? Vec3(.62f, .10f, .12f) : t < .7f ? Vec3(.68f, .55f, .12f) : Vec3(.62f, .60f, .66f), 3, 5);
            }
        }
        // Two rows of planes down each side, benches and tables between.
        for (int i = 0; i < 8; ++i) {
            const float v = v0 + 9 + 11.2f * (float)i;
            for (float u : { 4.4f, 11.0f }) tree(s, p.at(e < 0 ? u : w - u, .03f, v), 10.5f + 1.5f * s.rnd(), 2.9f, true);
            if (i < 7) {
                const float u = e < 0 ? 5.0f : w - 5.0f;
                bench(s, p.at(u, .03f, v + 3.6f), p.in * -e, wood, kIron, true);
                bench(s, p.at(u, .03f, v + 7.4f), p.in * -e, wood, kIron, true);
                tableSet(s, p.at(e < 0 ? 9.4f : w - 9.4f, .03f, v + 5.6f), 6.0f * s.rnd());
                if (i % 2 == 0) lampPost(s, p.at(e < 0 ? 7.6f : w - 7.6f, .03f, v + 5.6f), 3.8f, 1, kBronzeGreen);
            }
        }
    }
    // Under the stack wall: a poet in bronze in his own small temple, a kiosk each side.
    const float ap = v0 + 6;
    SimpleMeshData& stone = s.fine.at(p.at(mid, 0, ap)).of(NySkin::Stone);
    for (int i = 0; i < 3; ++i) s.box(stone, mid - 4.4f + .4f * (float)i, mid + 4.4f - .4f * (float)i, .17f * (float)i, .17f * (float)(i + 1), ap - 3.2f, ap + 3.6f - .4f * (float)i, kMarble);
    for (float u : { -2.7f, -1.2f, 1.2f, 2.7f }) column(stone, p.at(mid + u, .51f, ap + 1.8f), 5.0f, .30f, Capital::Ionic, kMarble, 10);
    for (float u : { -2.7f, 2.7f }) column(stone, p.at(mid + u, .51f, ap - 1.9f), 5.0f, .30f, Capital::Ionic, kMarble, 10);
    s.box(stone, mid - 3.2f, mid + 3.2f, 5.51f, 6.5f, ap - 2.4f, ap + 2.3f, kMarble);
    band(stone, p, mid - 3.2f, mid + 3.2f, ap - 2.4f, ap + 2.3f, 6.5f, cornice(.4f, .35f), kMarble);
    lathe(stone, p.at(mid, 6.94f, ap), { { 2.2f, 0 }, { 2.2f, .3f }, { 1.9f, 1.0f }, { 1.2f, 1.6f }, { .3f, 1.9f }, { .15f, 2.4f }, { 0, 2.5f } }, kCopper, 24);
    letters(s.fine.at(p.at(mid, 0, ap)).of(NySkin::Bronze), p.back(mid - 3.2f, mid + 3.2f, ap + 2.3f), 3.2f, 5.75f, .42f, "SILENCE", .04f, kBronze);
    s.box(stone, mid - .7f, mid + .7f, .51f, 1.7f, ap - .8f, ap + .6f, kGranite);
    figure(s.fine.at(p.at(mid, 0, ap)).of(NySkin::Metal), p.at(mid, 1.7f, ap - .1f), 2.3f, p.in, kBronzeGreen, .25f);
    s.solid(mid - 4.4f, mid + 4.4f, 0, .51f, ap - 3.2f, ap + 2.8f);
    s.solid(mid - .7f, mid + .7f, .5f, 3.9f, ap - .8f, ap + .6f);
    for (float u : { -2.7f, -1.2f, 1.2f, 2.7f }) s.solid(mid + u - .3f, mid + u + .3f, .5f, 5.5f, ap + 1.5f, ap + 2.1f);
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 c = p.at(mid + e * 11.5f, .03f, ap + 6);
        NyPart& q = s.fine.at(c);
        SimpleMeshData &m = q.of(NySkin::Metal), &wd = q.of(NySkin::Wood);
        const float r = 1.9f;
        for (int i = 0; i < 6; ++i) {                                        // six sides, half of them counters with awnings
            const float t0 = TWO_PI * (float)i / 6.0f, t1 = TWO_PI * (float)(i + 1) / 6.0f;
            const Vec3 a0 = c + Vec3(std::sin(t0), 0, std::cos(t0)) * r, a1 = c + Vec3(std::sin(t1), 0, std::cos(t1)) * r, o = normalize(a0 + a1 - c * 2.0f);
            facing(wd, o, a0, a1, a1 + up * 1.1f, a0 + up * 1.1f, kBronzeGreen * .8f);
            facing(q.glow, o, a0 + up * 1.1f - o * .1f, a1 + up * 1.1f - o * .1f, a1 + up * 2.5f - o * .1f, a0 + up * 2.5f - o * .1f, kRoom * 2.4f);
            beam(m, a0, a0 + up * 2.6f, .07f, kBronzeGreen);
            block(wd, (a0 + a1) * .5f + up * 1.12f + o * .12f, (a1 - a0) * .5f, up * .03f, o * .2f, Vec3(.38f, .25f, .14f));
            for (float v : { 1.0f, -1.0f }) facing(q.of(NySkin::Plaster), (up + o) * v, a0 + up * 2.5f, a1 + up * 2.5f, a1 + up * 2.05f + o * .9f, a0 + up * 2.05f + o * .9f, i & 1 ? Vec3(.10f, .26f, .16f) : Vec3(.64f, .60f, .50f));
        }
        lathe(m, c, { { 2.15f, 2.5f }, { 2.15f, 2.65f }, { 1.5f, 3.2f }, { .5f, 3.7f }, { .12f, 3.8f }, { .1f, 4.3f }, { 0, 4.5f } }, kCopper, 12);
        s.out.solid(c + up * 1.4f, Vec3(1.8f, 1.4f, 1.8f), Surface::Wood);
        s.lamp(p.at(mid + e * 11.5f, 2.6f, ap + 8.6f), 160, 12);
    }
    // The far end: a basin with two bowls, water lying in each.
    const float fv = v1 - 13;
    const Vec3 c = p.at(mid, 0, fv);
    SimpleMeshData &fs = s.fine.at(c).of(NySkin::Stone), &fw = s.fine.at(c).of(NySkin::Metal);
    const size_t from = fs.verts.size();
    lathe(fs, c, { { 5.4f, 0 }, { 5.4f, .15f }, { 5.1f, .2f }, { 5.05f, .55f }, { 5.25f, .62f }, { 5.25f, .75f }, { 4.7f, .75f }, { 4.7f, .3f } }, kMarble, 40);
    lathe(fs, c, { { 1.0f, .3f }, { .9f, .9f }, { .45f, 1.3f }, { .5f, 1.8f }, { 2.3f, 2.4f }, { 2.4f, 2.6f }, { 2.15f, 2.6f }, { 1.8f, 2.45f }, { .3f, 2.4f } }, kMarble, 28);
    lathe(fs, c, { { .35f, 2.4f }, { .25f, 3.2f }, { .3f, 3.5f }, { 1.1f, 3.9f }, { 1.15f, 4.05f }, { .95f, 4.05f }, { .2f, 3.9f }, { .12f, 4.5f }, { .2f, 4.65f }, { 0, 4.9f } }, kMarble, 20);
    smooth(fs, from);
    lathe(fw, c, { { 4.72f, .55f }, { .8f, .551f } }, Vec3(.07f, .12f, .13f), 40);
    lathe(fw, c, { { 2.2f, 2.52f }, { .3f, 2.521f } }, Vec3(.08f, .13f, .14f), 28);
    lathe(fw, c, { { 1.0f, 4.0f }, { .15f, 4.001f } }, Vec3(.08f, .13f, .14f), 20);
    for (int i = 0; i < 24; ++i) {                                           // threads of water off the bowls
        const float t = TWO_PI * (float)i / 24.0f;
        const Vec3 d(std::sin(t), 0, std::cos(t));
        beam(fw, c + d * 2.42f + up * 2.58f, c + d * 2.62f + up * .56f, .012f, Vec3(.50f, .58f, .60f));
        if (i & 1) beam(fw, c + d * 1.17f + up * 4.03f, c + d * 1.32f + up * 2.53f, .010f, Vec3(.50f, .58f, .60f));
    }
    s.solid(mid - 5.0f, mid + 5.0f, 0, .75f, fv - 2.2f, fv + 2.2f);
    s.solid(mid - 3.6f, mid + 3.6f, 0, .75f, fv - 4.4f, fv + 4.4f);
    s.solid(mid - .9f, mid + .9f, .7f, 4.5f, fv - .9f, fv + .9f);
    for (int i = 0; i < 4; ++i) {
        const float e = i & 1 ? 1.0f : -1.0f, q = i & 2 ? 1.0f : -1.0f;
        lampPost(s, p.at(mid + e * 7.8f, .03f, fv + q * 5.5f), 4.0f, 3, kBronzeGreen);
        bench(s, p.at(mid + e * 6.9f, .03f, fv + q * 1.6f), p.in * -e, wood, kIron, true);
    }
    // A balustrade round it, open in the middle of each side and at both far corners.
    for (float u : { 1.3f, w - 1.3f }) {
        balustrade(s, p.at(u, 0, v0 + .5f), p.at(u, 0, .5f * (v0 + v1) - 4), 1.0f, kMarble);
        balustrade(s, p.at(u, 0, .5f * (v0 + v1) + 4), p.at(u, 0, v1 - 7), 1.0f, kMarble);
        for (float v : { .5f * (v0 + v1) - 4, .5f * (v0 + v1) + 4 }) {
            SimpleMeshData& m = s.small.at(p.at(u, 0, v)).of(NySkin::Stone);
            s.box(m, u - .4f, u + .4f, 0, 1.35f, v - .4f, v + .4f, kMarble);
            urn(m, p.at(u, 1.35f, v), 1.3f, kMarble);
        }
    }
    balustrade(s, p.at(7, 0, v1 - 1.3f), p.at(w - 7, 0, v1 - 1.3f), 1.0f, kMarble);
}
}

void library(const NyBlock& b, NyDetail& out) {
    const Plan plan(b, Plan::East);
    Site s(out, plan, 0x11B4A3u);
    approach(s, plan.w);
    portico(s, plan.w);
    hall(s, plan.w);
    garden(s, plan.w, 147, plan.deep);
    libraryHalls(s);                               // the rooms, and the solids of the building round them
    out.labels.push_back({ "Aldersey Library", plan.at(.5f * plan.w, 0, 60), 1 });
}

} } // namespace pm::nya
