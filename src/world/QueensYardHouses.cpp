// QueensYardHouses.cpp - the yard's buildings: an engine shed whose floor lies a yard
// above its rails, so that each road is its own pit; a signal box with a room of levers
// up a stair; the tower that fills sand boxes; the fuel stand; the office by the gate.
#include "QueensElKit.h"

namespace pm {
namespace queenspart {
namespace rail {
namespace {
const Vec3 kYardBrick(.34f, .15f, .105f), kTrim(.52f, .49f, .42f), kSash(.10f, .20f, .16f), kFloorGrey(.33f, .32f, .30f), kLadderPaint(.60f, .44f,
    .05f);

// A wall as nykit::wall draws it, with one box to run into for each stretch between doors.
void brick(Layers& k, SimpleMeshData& m, const Vec3& at, const Vec3& r, float len, float high, float thick, const std::vector<Hole>& holes,
    const Vec3& col) {
    NyDetail drawn;
    wall(drawn, m, at, r, len, high, thick, holes, col, Surface::Stone);
    const Vec3 n = cross(r, Y) * (.5f * thick);
    auto solid = [&](float a, float b, float y0, float y1) {
        if (b - a < .05f || y1 - y0 < .1f) return;
        const Vec3 c = at + r * (.5f * (a + b)) + Y * (.5f * (y0 + y1));
        k.out.solid(c, Vec3(std::fabs(r.x) * .5f * (b - a) + std::fabs(n.x), .5f * (y1 - y0), std::fabs(r.z) * .5f * (b - a) + std::fabs(n.z)),
            Surface::Stone);
    };
    float x = 0;
    for (const Hole& h : holes) if (h.y0 < .2f) { solid(x, h.x0, 0, high); solid(h.x0, h.x1, h.y1, high); x = h.x1; }
    solid(x, len, 0, high);
}
// Glazing bars in a hole, a sill, a flat arch of lighter stone.
void sash(Layers& k, const Vec3& at, const Vec3& r, const Hole& h, int cols, int rows, const Vec3& frame, float thick) {
    const Vec3 n = cross(r, Y), c = at + r * (.5f * (h.x0 + h.x1)) + Y * (.5f * (h.y0 + h.y1));
    const float w = .5f * (h.x1 - h.x0), v = .5f * (h.y1 - h.y0);
    SimpleMeshData &m = k.fine.at(c).of(NySkin::Metal), &s = k.fine.at(c).of(NySkin::Stone);
    for (int i = 0; i <= cols; ++i) bar(m, c + r * lerpf(-w, w, (float)i / (float)cols) - Y * v,
        c + r * lerpf(-w, w, (float)i / (float)cols) + Y * v, r * .028f, n * .035f, frame);
    for (int i = 0; i <= rows; ++i) bar(m, c - r * w + Y * lerpf(-v, v, (float)i / (float)rows), c + r * w + Y * lerpf(-v, v,
        (float)i / (float)rows), Y * .028f, n * .034f, frame);
    block(s, c - Y * (v + .07f), r * (w + .12f), Y * .07f, n * (.5f * thick + .07f), kTrim);
    block(s, c + Y * (v + .13f), r * (w + .14f), Y * .13f, n * (.5f * thick + .03f), kTrim);
}
void dishLamp(Layers& k, const Vec3& hook, float drop, float power, float range) {
    NyPart& c = k.fine.at(hook);
    const Vec3 at = hook - Y * drop;
    beam(c.of(NySkin::Ironwork), at + Y * .2f, hook, .012f, kIron);
    lathe(c.of(NySkin::Metal), at, { { .40f, 0 }, { .30f, .12f }, { .08f, .22f } }, kSash, 11);
    lathe(c.of(NySkin::Enamel), at, { { .29f, .118f }, { .395f, 0 } }, kWhite, 11);
    ball(c.glow, at + Y * .02f, Vec3(.13f, .13f, .13f), Vec3(1.0f, .86f, .62f), 5, 8);
    roomLamp(k.out, at - Y * .25f, Vec3(1.0f, .85f, .62f), power, range);
}

// ================================ the engine shed ===============================
void shed(Layers& k) {
    const float x0 = kShed.x0, x1 = kShed.x1, z0 = kShed.z0, z1 = kShed.z1, high = 7.0f, t = .42f, floor = .95f, rise = 3.4f, zm = .5f * (z0 + z1);
    const float ra = roadZ(kShedRoad[0]), rb = roadZ(kShedRoad[1]), gate = 2.35f, pit = 1.72f;
    const Vec3 mid(.5f * (x0 + x1), 0, zm);
    // ---- walls: tall windows down both sides, two mouths to the east ----
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 at(x0, 0, s < 0 ? z0 + .5f * t : z1 - .5f * t);
        std::vector<Hole> holes;
        for (int i = 0; i < 8; ++i) holes.push_back({ 3.0f + 6.2f * (float)i, 5.6f + 6.2f * (float)i, 2.6f, 5.9f });
        for (int half = 0; half < 2; ++half) {      // in two lengths, for the patches' sake
            const float a = half ? 26.0f : 0.0f;
            std::vector<Hole> mine;
            for (Hole h : holes) if ((h.x0 > 26) == (half == 1)) { h.x0 -= a; h.x1 -= a; mine.push_back(h); }
            NyDetail drawn;
            wall(drawn, k.base.at(at + X * a).of(NySkin::Brick), at + X * a, X, 26.0f, high, t, mine, kYardBrick, Surface::Stone);
        }
        k.out.solid(Vec3(mid.x, .5f * high, at.z), Vec3(.5f * (x1 - x0), .5f * high, .5f * t), Surface::Stone);
        for (const Hole& h : holes) sash(k, at, X, h, 4, 6, kSash, t);
        for (int i = 0; i <= 8; ++i) {
            const float x = std::min(x0 + 1.0f + 6.2f * (float)i, x1 - .5f);
            box(k.fine.at(Vec3(x, 0, at.z)).of(NySkin::Brick), Vec3(x, .5f * high, at.z + s * (.5f * t + .10f)), Vec3(.42f, .5f * high, .10f),
                kYardBrick * .92f);
        }
        box(k.base.at(at).of(NySkin::Stone), Vec3(mid.x, high + .12f, at.z), Vec3(.5f * (x1 - x0) + .2f, .16f, .38f), kTrim);
    }
    const Vec3 west(x0 + .5f * t, 0, z0 + t), east(x1 - .5f * t, 0, z0 + t);
    const float len = z1 - z0 - 2 * t;
    std::vector<Hole> lights;
    for (int i = 0; i < 4; ++i) lights.push_back({ 2.0f + 4.9f * (float)i, 4.6f + 4.9f * (float)i, 2.8f, 6.0f });
    brick(k, k.base.at(west).of(NySkin::Brick), west, Z, len, high, t, lights, kYardBrick);
    for (const Hole& h : lights) sash(k, west, Z, h, 4, 5, kSash, t);
    const std::vector<Hole> mouths{ { ra - gate - east.z, ra + gate - east.z, 0, 5.6f }, { rb - gate - east.z, rb + gate - east.z, 0, 5.6f } };
    brick(k, k.base.at(east).of(NySkin::Brick), east, Z, len, high, t, mouths, kYardBrick);
    int number = 1;
    for (float z : { ra, rb }) {
        NyPart& f = k.fine.at(Vec3(x1, 0, z));
        block(f.of(NySkin::Stone), Vec3(x1 - .15f, 5.85f, z), X * .30f, Y * .28f, Z * (gate + .3f), kTrim);
        for (float s : { -1.0f, 1.0f }) {           // timber leaves folded back on the outside
            const float w = z > zm && s > 0 ? .95f : 1.0f, c = z + s * (gate + .06f + w);
            block(f.of(NySkin::Wood), Vec3(x1 + .10f, 2.75f, c), X * .05f, Y * 2.7f, Z * w, kSash * 1.2f);
            strap(k.close.at(Vec3(x1, 0, c)).of(NySkin::Wood), Vec3(x1 + .16f, .3f, c - w * .85f), Vec3(x1 + .16f, 5.2f, c + w * .85f), Y * .09f,
                kSash * 1.7f);
            for (float y : { .4f, 2.8f, 5.1f }) block(k.close.at(Vec3(x1, 0, c)).of(NySkin::Wood), Vec3(x1 + .165f, y, c), X * .02f, Y * .09f, Z * w,
                kSash * 1.7f);
        }
        char n[4];
        std::snprintf(n, sizeof(n), "%d", number++);
        rod(f.of(NySkin::Enamel), Vec3(x1, 6.45f, z), Vec3(x1 + .06f, 6.45f, z), .30f, .30f, kCream, 14);
        text(f.of(NySkin::Metal), Vec3(x1 + .075f, 6.28f, z), X, .34f, n, kOxblood);
    }
    // ---- roof: two slopes and a lantern with louvres, for the smoke there used to be ----
    for (float s : { -1.0f, 1.0f }) {
        for (int i = 0; i < 2; ++i) {
            const float a = lerpf(x0 - .3f, x1 + .3f, .5f * (float)i), e = lerpf(x0 - .3f, x1 + .3f, .5f * (float)(i + 1)),
                eave = zm + s * (.5f * (z1 - z0) + .35f), ridge = zm + s * 1.6f, yr = high + rise * .86f;
            facing(k.base.at(Vec3(a + 1, 0, zm)).of(NySkin::Metal), Vec3(0, 2, s), Vec3(a, high + .22f, eave), Vec3(e, high + .22f, eave),
                Vec3(e, yr + .12f, ridge), Vec3(a, yr + .12f, ridge), Vec3(.17f, .175f, .18f));
            facing(k.base.at(Vec3(a + 1, 0, zm)).of(NySkin::Wood), Vec3(0, -2, -s), Vec3(a, high + .12f, eave), Vec3(e, high + .12f, eave),
                Vec3(e, yr, ridge), Vec3(a, yr, ridge), Vec3(.27f, .23f, .18f));
            facing(k.base.at(Vec3(a + 1, 0, zm)).of(NySkin::Metal), Z * s, Vec3(a, yr, ridge), Vec3(e, yr, ridge), Vec3(e, yr + 1.1f, ridge),
                Vec3(a, yr + 1.1f, ridge), Vec3(.10f, .12f, .12f));
            facing(k.base.at(Vec3(a + 1, 0, zm)).glow, Z * -s, Vec3(a, yr, ridge - s * .05f), Vec3(e, yr, ridge - s * .05f),
                Vec3(e, yr + 1.05f, ridge - s * .05f), Vec3(a, yr + 1.05f, ridge - s * .05f), Vec3(.40f, .44f, .46f));
            facing(k.base.at(Vec3(a + 1, 0, zm)).of(NySkin::Metal), Vec3(0, 3, s), Vec3(a, yr + 1.08f, ridge + s * .3f),
                Vec3(e, yr + 1.08f, ridge + s * .3f), Vec3(e, yr + 1.6f, zm), Vec3(a, yr + 1.6f, zm), Vec3(.15f, .155f, .16f));
            facing(k.base.at(Vec3(a + 1, 0, zm)).of(NySkin::Wood), Vec3(0, -3, -s), Vec3(a, yr + 1.02f, ridge + s * .3f),
                Vec3(e, yr + 1.02f, ridge + s * .3f), Vec3(e, yr + 1.54f, zm), Vec3(a, yr + 1.54f, zm), Vec3(.27f, .23f, .18f));
        }
        for (float d : { -1.0f, 1.0f }) {           // the gables
            const float x = d < 0 ? x0 + .1f : x1 - .1f;
            for (float o : { 1.0f, -1.0f }) {
                SimpleMeshData& g = k.base.at(Vec3(x, 0, zm)).of(NySkin::Brick);
                const Vec3 foot(x + o * .1f, high, zm), tip = foot + Y * (rise * .86f + 1.5f), knee = foot + Vec3(0, rise * .86f, s * 1.6f),
                    eave = foot + Z * (s * (.5f * (z1 - z0) - .05f));
                const Vec3 neck = knee + Y * 1.1f;
                tri(g, X * o, foot, tip, neck, kYardBrick * .95f); tri(g, X * o, foot, neck, knee, kYardBrick * .95f);
                tri(g, X * o, foot, knee, eave, kYardBrick * .95f);
            }
        }
    }
    text(k.base.at(Vec3(x1, 0, zm)).of(NySkin::Enamel), Vec3(x1 + .03f, high + 1.0f, zm), X, .85f, "MEADOW YARD", kCream, .04f);
    k.out.solid(Vec3(mid.x, high + .5f, zm), Vec3(.5f * (x1 - x0), .35f, .5f * (z1 - z0)), Surface::Metal);
    // Trusses of angle iron, every other window.
    for (int i = 0; i < 8; ++i) {
        const float x = x0 + 1.2f + 6.2f * (float)i, W = .5f * (z1 - z0) - t;
        SimpleMeshData& m = k.fine.at(Vec3(x, 0, zm)).of(NySkin::Metal);
        bar(m, Vec3(x, high - .15f, zm - W), Vec3(x, high - .15f, zm + W), X * .06f, Y * .07f, kSteel * .8f);
        for (float s : { -1.0f, 1.0f }) {
            bar(m, Vec3(x, high + .02f, zm + s * W), Vec3(x, high + rise * .82f, zm + s * 1.5f), X * .06f, Y * .06f, kSteel * .8f);
            for (int j = 1; j < 4; ++j) { const float a = W * (float)j / 4, y = high + rise * .82f * (W - a) / (W - 1.5f);
                strap(m, Vec3(x, high - .1f, zm + s * a), Vec3(x, y, zm + s * a), Z * .04f, kSteel * .8f); strap(m, Vec3(x, high - .1f, zm + s * a),
                Vec3(x, high + rise * .82f * (W - (a - W / 4)) / (W - 1.5f) * (j == 1 ? .86f : 1.0f), zm + s * (a - W / 4)), X * .04f,
                kSteel * .7f); }
        }
    }
    // ---- floors: raised between and beside the roads, so a man stands level with an engine's running board ----
    const float fx0 = x0 + t, fx1 = x1 - 7.0f, step = 1.75f;
    const float bay[3][2] = { { z0 + t, ra - pit }, { ra + pit, rb - pit }, { rb + pit, z1 - t } };
    for (const auto& b : bay) {
        const Vec3 top = kFloorGrey;
        slab(k.fine.at(Vec3(mid.x, 0, b[0])).of(NySkin::Pavement), Vec3(fx0, 0, b[0]), Vec3(fx1, floor, b[1]), kFloorGrey * .75f, &top);
        slabSolid(k.out, Vec3(fx0, 0, b[0]), Vec3(fx1, floor, b[1]), Surface::Concrete);
    }
    mat(k.fine.at(mid).of(NySkin::Pavement), fx0, z0 + t, x1 - t, z1 - t, .045f, kFloorGrey * .62f);
    for (float z : { ra, rb }) for (float s : { -1.0f, 1.0f }) {
        // A yellow edge; lamps let into the side of the pit; a drain along its foot.
        slab(k.fine.at(Vec3(mid.x, 0, z)).of(NySkin::Metal), Vec3(fx0, floor - .05f, z + s * (pit - .02f)), Vec3(fx1, floor + .012f,
            z + s * (pit + .16f)), Vec3(.60f, .44f, .05f));
        for (float x = fx0 + 2; x < fx1; x += 4.4f) {
            const Vec3 c(x, .52f, z + s * (pit - .012f));
            block(k.close.at(c).of(NySkin::Ironwork), c, X * .34f, Y * .10f, Z * .012f, kIron * 3);
            facing(k.close.at(c).glow, Z * -s, c - X * .28f - Y * .06f - Z * (s * .016f), c + X * .28f - Y * .06f - Z * (s * .016f),
                c + X * .28f + Y * .06f - Z * (s * .016f), c - X * .28f + Y * .06f - Z * (s * .016f), Vec3(1.0f, .92f, .72f));
        }
    }
    for (int i = 0; i < 2; ++i) {                   // up to the two wide floors from the doors
        const float c = .5f * (bay[i][0] + bay[i][1]), w = i ? 2.4f : 2.6f;
        nykit::stairs(k.out, k.fine.at(Vec3(fx1, 0, c)).of(NySkin::BoardConcrete), Vec3(fx1 + step, 0, c), -X, w, floor, step, 6, kConcrete, 0.0f,
            Surface::Stone);
        for (float s : { -1.0f, 1.0f }) railing(k.close.at(Vec3(fx1, 0, c)).of(NySkin::Metal), Vec3(fx1 + step, 0, c + s * (.5f * w + .05f)),
            Vec3(fx1, floor, c + s * (.5f * w + .05f)), 1.0f, 1.0f, Vec3(.60f, .44f, .05f), 2, .018f);
    }
    // ---- a road engine in for its brakes, on the far road; the near one is empty: one can walk in along it ----
    {
        const Vec3 at(x0 + 24.0f, kRailTop, rb);
        NyPart body, fine;
        stock(Stock::Diesel, body, fine);
        append(k.fine.at(at), body, nykit::pose(at, HALF_PI)); append(k.close.at(at), fine, nykit::pose(at, HALF_PI));
        k.out.solid(at + Y * 2.2f, Vec3(stockSize(Stock::Diesel).half, 2.0f, 1.42f), Surface::Metal);
        // A door in its hood stands open on a bank of cylinders; somebody's lead lamp hangs in it.
        SimpleMeshData& m = k.close.at(at).of(NySkin::Metal);
        for (int i = 0; i < 6; ++i) rod(m, Vec3(at.x - 4.4f + .62f * (float)i, 2.45f, at.z - .99f), Vec3(at.x - 4.4f + .62f * (float)i, 3.05f,
            at.z - 1.06f), .17f, .15f, Vec3(.36f, .30f, .12f), 9);
        ball(k.close.at(at).glow, Vec3(at.x - 1.2f, 2.7f, at.z - 1.15f), Vec3(.05f, .09f, .05f), Vec3(1.0f, .9f, .6f), 5, 7);
        beam(m, Vec3(at.x - 1.2f, 2.78f, at.z - 1.15f), Vec3(at.x - 1.2f, 3.4f, at.z - 1.02f), .01f, kIron);
        place(k.out, NyUse::Look, Vec3(at.x + 1.0f, floor, bay[1][1] - .7f), "Engine 4417, in for brakes", 0);
    }
    // ---- things on the floors ----
    auto on = [&](float x, float z) { return Vec3(x, floor, z); };
    uint32_t r = seedAt(x0, z0, 4);
    for (int i = 0; i < 3; ++i) {                   // benches with vices along the south wall, tools drawn on a board behind
        const Vec3 c = on(x0 + 6.0f + 9.0f * (float)i, z0 + t + .45f);
        NyPart& q = k.close.at(c);
        box(q.of(NySkin::Planks), c + Y * .88f, Vec3(1.7f, .05f, .40f), kPlank);
        for (float u : { -1.5f, 1.5f }) box(q.of(NySkin::Brushed), c + Vec3(u, .42f, 0), Vec3(.06f, .42f, .34f), kSteel * .7f);
        box(q.of(NySkin::Metal), c + Vec3(1.1f, 1.05f, .2f), Vec3(.10f, .13f, .16f), Vec3(.09f, .20f, .26f));
        box(q.of(NySkin::Planks), c + Vec3(0, 1.50f, -.36f), Vec3(1.7f, .42f, .02f), kPlank * .8f);
        for (int j = 0; j < 9; ++j) { const float l = pick(r, .12f, .30f); bar(q.of(NySkin::Metal), c + Vec3(-1.5f + .36f * (float)j, 1.50f - l,
            -.325f), c + Vec3(-1.5f + .36f * (float)j, 1.50f + l, -.325f), X * .025f, Z * .012f, j % 3 ? Vec3(.40f, .40f, .41f) : Vec3(.50f, .08f,
            .05f)); }
        for (int j = 0; j < 4; ++j) box(q.of(NySkin::Metal), c + Vec3(pick(r, -1.4f, .7f), .98f, pick(r, -.2f, .25f)), Vec3(pick(r, .05f, .16f),
            .05f, pick(r, .05f, .10f)), kRust * pick(r, .5f, 1.6f));
        k.out.solid(c + Y * .46f, Vec3(1.7f, .46f, .40f), Surface::Wood);
    }
    for (int i = 0; i < 7; ++i) {                   // oil in drums at the west end, two on their sides
        const Vec3 c = on(x0 + 1.4f + .66f * (float)(i % 3), bay[1][0] + 1.1f + .68f * (float)(i / 3));
        lathe(k.close.at(c).of(NySkin::Metal), c, { { .29f, 0 }, { .29f, .43f }, { .305f, .45f }, { .29f, .47f }, { .29f, .88f }, { 0, .86f } },
            i % 3 == 0 ? Vec3(.42f, .30f, .04f) : i % 3 == 1 ? Vec3(.07f, .17f, .30f) : kRust, 11);
    }
    k.out.solid(on(x0 + 2.05f, bay[1][0] + 1.75f) + Y * .44f, Vec3(.95f, .44f, .95f), Surface::Metal);
    {   // A lathe for wheels, a pair of them between its centres.
        const Vec3 c = on(x0 + 10.5f, .5f * (bay[1][0] + bay[1][1]));
        SimpleMeshData& m = k.fine.at(c).of(NySkin::Metal);
        box(m, c + Y * .35f, Vec3(2.2f, .35f, .55f), kSash * 1.5f);
        for (float s : { -1.0f, 1.0f }) box(m, c + Vec3(s * 1.75f, 1.0f, 0), Vec3(.42f, .50f, .50f), kSash * 1.8f);
        rod(m, c + Vec3(-1.3f, 1.25f, 0), c + Vec3(1.3f, 1.25f, 0), .08f, .08f, kRailHead, 8);
        for (float s : { -1.0f, 1.0f }) rod(m, c + Vec3(s * .66f, 1.25f, 0), c + Vec3(s * .80f, 1.25f, 0), .50f, .50f, kRailHead * 1.2f, 18);
        k.out.solid(c + Y * .8f, Vec3(2.2f, .8f, .55f), Surface::Metal);
    }
    {   // A crane that runs the length of the shed: a girder from wall to wall, its crab and hook.
        const float x = x0 + 30.5f, y = 6.15f;
        SimpleMeshData& m = k.fine.at(Vec3(x, 0, zm)).of(NySkin::Metal);
        const Vec3 sun(.62f, .43f, .05f);
        for (float d : { -.5f, .5f }) bar(m, Vec3(x + d, y, z0 + t + .1f), Vec3(x + d, y, z1 - t - .1f), X * .09f, Y * .28f, sun);
        for (float z : { z0 + t + .25f, z1 - t - .25f }) { box(m, Vec3(mid.x, y - .42f, z), Vec3(.5f * (x1 - x0) - t, .11f, .12f), kSteel * .8f);
            box(m, Vec3(x, y - .22f, z), Vec3(1.0f, .12f, .14f), sun * .8f); }
        const float z = zm - 1.0f;
        box(m, Vec3(x, y + .38f, z), Vec3(.62f, .12f, .55f), sun * .8f);
        rod(m, Vec3(x - .4f, y + .62f, z), Vec3(x + .4f, y + .62f, z), .18f, .18f, kIron * 2, 10);
        for (float d : { -.10f, .10f }) beam(m, Vec3(x + d, 3.7f, z), Vec3(x + d, y + .5f, z), .012f, kIron);
        box(m, Vec3(x, 3.55f, z), Vec3(.18f, .20f, .08f), sun);
        hoop(m, Vec3(x, 3.15f, z), X, Y, .14f, -PI * .9f, HALF_PI, 8, Z * .03f, .035f, kIron * 2);
        text(m, Vec3(x + .61f, y - .12f, zm + 3), X, .30f, "10 TONS", kIron);
    }
    for (float x : { x0 + 9.0f, x0 + 21.0f, x0 + 33.0f, x0 + 45.0f }) dishLamp(k,
        Vec3(x, high - .2f, x > x0 + 15 && x < x0 + 40 ? zm + 2.4f : zm - 2.4f), .7f, 210.0f, 17.0f);

    bench(k.out, k.close.at(on(x0 + 34, z0 + 1)), on(x0 + 33.5f, z0 + t + .5f), 0, kPlank, kIron);
    place(k.out, NyUse::Seat, on(x0 + 33.5f, z0 + t + 1.0f), "the fitters' bench", 0);
    room(k.out, Vec3(x0 + t, 0, z0 + t), Vec3(x1 - t, high + .1f, z1 - t), "Meadow Yard engine shed", .34f, .45f);
}

// ================================ the signal box ================================
void signalBox(Layers& k) {
    const float x0 = 2222.0f, x1 = 2234.0f, z0 = 983.3f, z1 = 988.7f, y = 3.6f, high = 2.55f, t = .16f;
    const Vec3 mid(.5f * (x0 + x1), 0, .5f * (z0 + z1));
    NyPart &b = k.base.at(mid), &f = k.fine.at(mid), &c = k.close.at(mid);
    // ---- below: brick, where the rods come out; above: boards and glass on three sides ----
    box(b.of(NySkin::Brick), mid + Y * (.5f * (y - .2f)), Vec3(.5f * (x1 - x0), .5f * (y - .2f), .5f * (z1 - z0)), kYardBrick * 1.1f);
    k.out.solid(mid + Y * (.5f * (y - .2f)), Vec3(.5f * (x1 - x0), .5f * (y - .2f), .5f * (z1 - z0)), Surface::Stone);
    for (int i = 0; i < 4; ++i) {
        const Vec3 w(x0 + 1.8f + 2.8f * (float)i, 1.75f, z0 - .012f);
        block(f.of(NySkin::Metal), w, X * .55f, Y * .75f, Z * .02f, kPane);
        for (float u : { -.55f, 0.0f, .55f }) block(f.of(NySkin::Enamel), w + X * u, X * .03f, Y * .75f, Z * .035f, kCream);
        for (float v : { -.75f, 0.0f, .75f }) block(f.of(NySkin::Enamel), w + Y * v, X * .58f, Y * .03f, Z * .034f, kCream);
        block(f.of(NySkin::Stone), w + Y * .92f, X * .75f, Y * .13f, Z * .05f, kTrim);
    }
    for (int i = 0; i < 6; ++i) {                   // pull rods on rollers, away to the points
        const float z = z0 - .35f - .16f * (float)i;
        bar(c.of(NySkin::Metal), Vec3(x0 - 14, .13f, z), Vec3(x0 + 3.0f + 1.2f * (float)i, .13f, z), Y * .016f, Z * .016f, kRust);
        for (int j = 0; j < 5; ++j) if (i == 0) box(c.of(NySkin::Metal), Vec3(x0 - 12 + 3.2f * (float)j, .06f, z0 - .75f), Vec3(.05f, .05f, .55f),
            kIron * 2);
    }
    slab(b.of(NySkin::Planks), Vec3(x0 - .06f, y - .2f, z0 - .06f), Vec3(x1 + .06f, y, z1 + .06f), kPlank);
    slabSolid(k.out, Vec3(x0, y - .2f, z0), Vec3(x1, y, z1), Surface::Wood);
    for (int i = 0; i < 17; ++i) slab(c.of(NySkin::Wood), Vec3(x0 + .1f, y - .01f, z0 + .32f * (float)i + .10f), Vec3(x1 - .1f, y + .006f,
        z0 + .32f * (float)i + .112f), kPlank * .45f);
    // Windows are holes from the sill to the head; the door is at the east end.
    const float sill = .95f, head = 2.2f;
    auto side = [&](const Vec3& at, const Vec3& r, float len, const std::vector<Hole>& holes) {
        wall(k.out, b.of(NySkin::Wood), at, r, len, high, t, holes, kEnamel * 2.6f, Surface::Wood);
        const Vec3 n = cross(r, Y);
        for (const Hole& h : holes) {
            const int cols = std::max(1, (int)std::lround((h.x1 - h.x0) / .62f));
            for (int i = 0; i <= cols; ++i) if (h.y0 > .1f || i == 0 || i == cols) bar(f.of(NySkin::Wood), at + r * lerpf(h.x0, h.x1,
                (float)i / (float)cols) + Y * h.y0, at + r * lerpf(h.x0, h.x1, (float)i / (float)cols) + Y * h.y1, r * .032f, n * (.5f * t + .02f),
                kCream);
            for (float v : { h.y0, h.y0 + .72f, h.y1 }) if (h.y0 > .1f || v == h.y1) bar(f.of(NySkin::Wood), at + r * h.x0 + Y * v,
                at + r * h.x1 + Y * v, Y * .03f, n * (.5f * t + .015f), kCream);
        }
    };
    side(Vec3(x0, y, z0 + .5f * t), X, x1 - x0, { { .5f, 3.9f, sill, head }, { 4.3f, 7.7f, sill, head }, { 8.1f, 11.5f, sill, head } });
    side(Vec3(x0, y, z1 - .5f * t), X, x1 - x0, { { 1.2f, 3.0f, sill, head }, { 8.6f, 10.4f, sill, head } });
    side(Vec3(x0 + .5f * t, y, z0 + t), Z, z1 - z0 - 2 * t, { { .3f, 2.8f, sill, head } });
    side(Vec3(x1 - .5f * t, y, z0 + t), Z, z1 - z0 - 2 * t, { { .3f, 2.5f, sill, head }, { 3.3f, 4.5f, 0, 2.1f } });
    slab(b.of(NySkin::Moulded), Vec3(x0, y + high, z0), Vec3(x1, y + high + .06f, z1), kWhite * .9f);
    hip(b.of(NySkin::Metal), Vec3(mid.x, y + high + .56f, mid.z), .5f * (x1 - x0), .5f * (z1 - z0), 1.7f, .75f, Vec3(.17f, .175f, .19f));
    slabSolid(k.out, Vec3(x0, y + high, z0), Vec3(x1, y + high + .3f, z1), Surface::Wood);
    for (float x : { x0 + 1.3f, x1 - 1.3f }) lathe(f.of(NySkin::Metal), Vec3(x, y + high + 1.35f, mid.z), { { .06f, 0 }, { .05f, 1.0f },
        { .10f, 1.05f }, { 0, 1.3f } }, kIron, 7);
    box(f.of(NySkin::Metal), Vec3(mid.x, y - .55f, z0 - .05f), Vec3(2.7f, .28f, .04f), kEnamel);
    text(f.of(NySkin::Enamel), Vec3(mid.x, y - .72f, z0 - .10f), -Z, .34f, "MEADOW WEST BOX", kCream);
    // ---- the stair: up along the road side to a landing at the east end ----
    const float l0 = x1, l1 = x1 + 1.5f, dz = z0 + t + 3.9f, w = 1.3f, run = 20 * .28f;
    slab(b.of(NySkin::Planks), Vec3(l0, y - .12f, dz - 1.1f), Vec3(l1, y, dz + .9f), kPlank);
    slabSolid(k.out, Vec3(l0, y - .2f, dz - 1.1f), Vec3(l1, y, dz + .9f), Surface::Wood);
    for (float z : { dz - 1.0f, dz + .8f }) { bar(f.of(NySkin::Wood), Vec3(l1 - .1f, 0, z), Vec3(l1 - .1f, y - .1f, z), X * .07f, Z * .07f,
        kEnamel * 2.6f); }
    openStair(k, Vec3(l1 + run, 0, dz - .1f), -X, w, y, run, 20, kPlank, kEnamel * 2.6f);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 lo(l1 + run, 0, dz - .1f + s * (.5f * w + .06f)), hi(l1, y, dz - .1f + s * (.5f * w + .06f));
        railing(f.of(NySkin::Enamel), lo, hi, 1.05f, 1.1f, kCream, 2, .022f);
        slopeSolid(k.out, lo, hi, 1.05f, 2.0f);
        nykit::rail(k.out, f.of(NySkin::Metal), Vec3(l0 + .1f, y, s < 0 ? dz - 1.05f : dz + .85f), Vec3(l1, y, s < 0 ? dz - 1.05f : dz + .85f),
            kCream, .9f, 2);
    }
    // ---- the frame: levers in a row, each colour for what it moves; some are pulled ----
    uint32_t r = seedAt(x0, 4, 4);
    const float fz = z0 + 1.05f;
    box(f.of(NySkin::Ironwork), Vec3(mid.x - .4f, y + .17f, fz), Vec3(4.1f, .17f, .24f), kIron * 1.8f);
    k.out.solid(Vec3(mid.x - .4f, y + .55f, fz), Vec3(4.1f, .55f, .26f), Surface::Metal);
    static const Vec3 paint[5] = { { .52f, .05f, .03f }, { .05f, .10f, .26f }, { .05f, .05f, .05f }, { .60f, .46f, .07f }, { .54f, .53f, .50f } };
    for (int i = 0; i < 26; ++i) {
        const Vec3 foot(mid.x - .4f - 3.9f + .312f * (float)i, y + .32f, fz);
        const float lean = rnd(r) < .3f ? .36f : -.16f;
        const Vec3 top = foot + normalize(Vec3(0, 1, lean)) * 1.05f, col = paint[i < 5 || i > 22 ? 0 : i < 9 ? 3 : i < 16 ? 2 : i < 20 ? 1 : 4];
        bar(c.of(NySkin::Metal), foot, foot + (top - foot) * .72f, X * .022f, Z * .034f, col);
        rod(c.of(NySkin::Metal), foot + (top - foot) * .72f, top, .018f, .018f, Vec3(.58f, .58f, .58f), 6);
        beam(c.of(NySkin::Metal), foot + (top - foot) * .72f + Z * .05f, top + Z * .035f, .007f, Vec3(.50f, .42f, .20f));
        box(c.of(NySkin::Metal), foot + Vec3(0, .02f, .24f), Vec3(.11f, .045f, .01f), Vec3(.55f, .45f, .20f));
    }
    {   // Over it the diagram: the ladder and its twelve roads in white on black, lamps where trains stand.
        const Vec3 at(mid.x - .4f, y + 2.36f, z0 + .30f);
        box(c.of(NySkin::Wood), at + Y * .02f, Vec3(3.4f, .17f, .03f), kIron);
        for (int i = 0; i < 6; ++i) {
            const float v = .14f - .05f * (float)i, u = 2.9f - .36f * (float)(5 - i);
            strap(c.of(NySkin::Moulded), at + Vec3(-u, v, .035f), at + Vec3(u, v, .035f), Y * .006f, kWhite);
            if (i < 5) for (float s : { -1.0f, 1.0f }) strap(c.of(NySkin::Plaster), at + Vec3(s * u, v, .035f), at + Vec3(s * (u + .36f), v - .05f,
                .035f), Y * .006f, kWhite);
            for (int j = 0; j < 4; ++j) if (rnd(r) < .5f) rod(c.glow, at + Vec3(-1.4f + .9f * (float)j, v, .036f), at + Vec3(-1.4f + .9f * (float)j,
                v, .044f), .013f, .013f, Vec3(1.0f, .12f, .05f), 6);
        }
        place(k.out, NyUse::Look, Vec3(mid.x, y, fz + .95f), "Twenty six levers, and none may be pulled alone", PI);
    }
    {   // A desk with the train register, a lamp, a chair; a stove with its pipe; a clock.
        const Vec3 d(x0 + 1.4f, y, z1 - .75f);
        box(c.of(NySkin::Wood), d + Y * .76f, Vec3(.75f, .035f, .42f), Vec3(.30f, .17f, .09f));
        for (float u : { -.65f, .65f }) box(c.of(NySkin::Wood), d + Vec3(u, .37f, 0), Vec3(.05f, .37f, .36f), Vec3(.26f, .14f, .08f));
        for (float s : { -1.0f, 1.0f }) block(c.of(NySkin::Plaster), d + Vec3(s * .17f, .81f, -.05f), Vec3(.165f, s * -.012f, 0), Y * .008f,
            Z * .21f, kWhite);
        lathe(c.of(NySkin::Metal), d + Vec3(.5f, .795f, .12f), { { .09f, 0 }, { .02f, .03f }, { .015f, .30f }, { .15f, .30f }, { .06f, .42f } },
            kSash * 2, 9);
        ball(c.glow, d + Vec3(.5f, 1.08f, .12f), Vec3(.05f, .05f, .05f), kWarm, 4, 7);
        k.out.solid(d + Y * .4f, Vec3(.75f, .4f, .42f), Surface::Wood);
        const Vec3 s(x1 - 3.6f, y, z1 - .65f);
        lathe(c.of(NySkin::Ironwork), s, { { .30f, 0 }, { .24f, .12f }, { .30f, .3f }, { .30f, .75f }, { .22f, .88f }, { .07f, .92f } }, kIron * 1.4f,
            12);
        rod(c.of(NySkin::Ironwork), s + Y * .9f, s + Y * (high + .0f), .06f, .06f, kIron * 1.4f, 8);
        rod(f.of(NySkin::Ironwork), s + Y * (high + .3f), s + Y * (high + 2.3f), .08f, .08f, kIron * 2, 8);
        box(c.glow, s + Vec3(0, .45f, -.30f), Vec3(.10f, .07f, .015f), Vec3(1.0f, .36f, .08f));
        k.out.solid(s + Y * .45f, Vec3(.28f, .45f, .28f), Surface::Metal);
        const Vec3 q(mid.x, y + 1.9f, z1 - t - .02f);
        rod(c.of(NySkin::Metal), q, q - Z * .05f, .19f, .19f, Vec3(.30f, .17f, .09f), 14);
        rod(c.of(NySkin::Moulded), q - Z * .05f, q - Z * .056f, .165f, .165f, kWhite, 14);
        for (float a : { .6f, 3.8f }) strap(c.of(NySkin::Metal), q - Z * .064f, q + Vec3(-std::sin(a), std::cos(a),
            0) * (a < 1 ? .13f : .09f) - Z * .064f, X * .007f, kIron);
        const Vec3 o(mid.x + .6f, y, z1 - .75f);     // a leather chair for the night turn
        box(c.of(NySkin::Plaster), o + Y * .30f, Vec3(.36f, .15f, .34f), Vec3(.21f, .09f, .05f));
        box(c.of(NySkin::Plaster), o + Vec3(0, .68f, .30f), Vec3(.36f, .34f, .08f), Vec3(.21f, .09f, .05f));
        for (float s_ : { -.42f, .42f }) box(c.of(NySkin::Plaster), o + Vec3(s_, .40f, 0), Vec3(.07f, .25f, .34f), Vec3(.24f, .10f, .055f));
        k.out.solid(o + Y * .4f, Vec3(.45f, .4f, .36f), Surface::Wood);
        place(k.out, NyUse::Seat, o - Z * .75f, "the signalman's chair", PI);
    }
    dishLamp(k, Vec3(mid.x - 2.6f, y + high, mid.z + .5f), .35f, 70.0f, 8.0f);
    dishLamp(k, Vec3(mid.x + 2.6f, y + high, mid.z + .5f), .35f, 70.0f, 8.0f);
    room(k.out, Vec3(x0 + t, y, z0 + t), Vec3(x1 - t, y + high, z1 - t), "Meadow West signal box", .42f, .35f);
}

// ============================== sand, oil, the office =============================
void sandTower(Layers& k) {
    const Vec3 c(2176.0f, 0, .5f * (roadZ(9) + roadZ(11)));
    SimpleMeshData &m = k.base.at(c).of(NySkin::Metal), &f = k.fine.at(c).of(NySkin::Metal);
    for (float x : { -1.4f, 1.4f }) for (float z : { -1.4f, 1.4f }) {
        bar(m, c + Vec3(x, 0, z), c + Vec3(x, 8.0f, z), X * .10f, Z * .10f, kSteel);
        k.out.solid(c + Vec3(x, 4.0f, z), Vec3(.12f, 4.0f, .12f), Surface::Metal);
    }
    for (float y : { .4f, 4.2f }) for (float s : { -1.4f, 1.4f }) for (float d : { -1.0f, 1.0f }) { strap(m, c + Vec3(s, y, -1.4f * d),
        c + Vec3(s, y + 3.6f, 1.4f * d), Z * .05f, kSteel * .8f); strap(m, c + Vec3(-1.4f * d, y, s), c + Vec3(1.4f * d, y + 3.6f, s), X * .05f,
        kSteel * .8f); }
    lathe(m, c, { { .35f, 6.4f }, { 1.75f, 8.6f }, { 1.75f, 13.2f }, { .5f, 14.4f }, { 0, 14.5f } }, Vec3(.55f, .53f, .47f), 18);
    for (float y : { 8.6f, 10.9f, 13.1f }) hoop(f, c + Y * y, X, Z, 1.78f, 0, TWO_PI, 18, Y * .06f, .03f, kSteel);
    for (float s : { -1.0f, 1.0f }) {              // a hose for each road, looped up when not wanted
        const Vec3 a = c + Vec3(0, 6.3f, 0), b = c + Vec3(0, 5.7f, s * 3.0f);
        rod(f, a, b, .07f, .06f, kIron * 2, 7);
        for (int i = 0; i < 6; ++i) { const float u = (float)i / 6, v = (float)(i + 1) / 6;
            auto at = [&](float q) { return b + Vec3(.8f * std::sin(q * PI), -2.6f * std::sin(q * PI * .5f), 0); };
            rod(f, at(u), at(v), .05f, .05f, kIron, 6); }
        text(m, c + Vec3(0, 11.6f, s * 1.77f), Z * s, .75f, "SAND", kOxblood, .03f);
    }
    for (float d : { -.22f, .22f }) bar(f, c + Vec3(-1.62f, .4f, d), c + Vec3(-1.86f, 13.6f, d), X * .02f, Z * .02f, kLadderPaint);
    for (float y = .7f; y < 13.4f; y += .36f) beam(f, c + Vec3(-1.62f - .018f * y, y, -.22f), c + Vec3(-1.62f - .018f * y, y, .22f), .012f,
        kLadderPaint);
    // The dryer's hut under it and a heap of what is to go in.
    box(k.fine.at(c).of(NySkin::Brick), c + Y * 1.1f, Vec3(1.0f, 1.1f, 1.0f), kYardBrick);
    k.out.solid(c + Y * 1.1f, Vec3(1.0f, 1.1f, 1.0f), Surface::Stone);
    const Vec3 heap = c + X * 6.0f;
    lathe(k.fine.at(heap).of(NySkin::Stone), heap, { { 2.0f, .03f }, { 1.4f, .55f }, { .6f, 1.15f }, { 0, 1.35f } }, Vec3(.56f, .46f, .30f), 13);
    k.out.solid(heap + Y * .45f, Vec3(1.2f, .45f, 1.2f), Surface::Sand);
    // Fuel: a tank on cradles in a low wall, a pump with two arms.
    const Vec3 t(2203.0f, 0, c.z);
    SimpleMeshData &g = k.base.at(t).of(NySkin::Metal), &h = k.fine.at(t).of(NySkin::Metal);
    rod(g, t + Vec3(-4.6f, 1.95f, 0), t + Vec3(4.6f, 1.95f, 0), 1.25f, 1.25f, Vec3(.50f, .49f, .45f), 16);
    for (float s : { -1.0f, 1.0f }) { rod(g, t + Vec3(s * 4.6f, 1.95f, 0), t + Vec3(s * 4.95f, 1.95f, 0), 1.25f, .8f, Vec3(.46f, .45f, .41f), 16);
        box(k.fine.at(t).of(NySkin::BoardConcrete), t + Vec3(s * 3.0f, .5f, 0), Vec3(.25f, .5f, .95f), kConcrete); text(h, t + Vec3(0, 1.75f, s * 1.27f),
        Z * s, .50f, "FUEL OIL - NO LIGHTS", kOxblood); }
    k.out.solid(t + Y * 1.6f, Vec3(4.9f, 1.6f, 1.2f), Surface::Metal);
    const Vec3 p = t - X * 7.0f;
    box(h, p + Y * .75f, Vec3(.35f, .75f, .5f), Vec3(.52f, .07f, .04f));
    for (float s : { -1.0f, 1.0f }) { rod(h, p + Y * 1.5f, p + Vec3(0, 3.3f, s * .5f), .05f, .05f, kIron * 2, 7);
        rod(h, p + Vec3(0, 3.3f, s * .5f), p + Vec3(0, 3.1f, s * 2.0f), .05f, .05f, kIron * 2, 7); }
    k.out.solid(p + Y * .75f, Vec3(.35f, .75f, .5f), Surface::Metal);
}

void office(Layers& k) {
    // One storey of brick by the gate: a porch, lit windows, a flag, a bicycle rack, the day's notices.
    const Vec3 c(2014.0f, 0, 982.6f), h(8.0f, 2.0f, 4.2f);
    NyPart &b = k.base.at(c), &f = k.fine.at(c), &q = k.close.at(c);
    box(b.of(NySkin::Brick), c + Y * h.y, h, kBrickBuff * .8f);
    box(b.of(NySkin::Granite), c + Y * .28f, Vec3(h.x + .06f, .28f, h.z + .06f), kGranite * .9f);
    box(b.of(NySkin::Stone), c + Y * (2 * h.y - .1f), Vec3(h.x + .12f, .14f, h.z + .12f), kTrim);
    hip(b.of(NySkin::Metal), c + Y * (2 * h.y + .12f), h.x, h.z, 1.9f, .6f, Vec3(.24f, .13f, .10f));
    k.out.solid(c + Y * h.y, h, Surface::Stone);
    uint32_t r = seedAt(c.x, c.z, 2);
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 5; ++i) {
        const float x = c.x - 6.2f + 3.1f * (float)i, z = c.z + s * h.z;
        if (i == 2 && s > 0) continue;
        facing(rnd(r) < .6f ? f.glow : f.of(NySkin::Metal), Z * s, Vec3(x - .6f, 1.1f, z + s * .012f), Vec3(x + .6f, 1.1f, z + s * .012f),
            Vec3(x + .6f, 2.8f, z + s * .012f), Vec3(x - .6f, 2.8f, z + s * .012f), rnd(r) < .6f ? Vec3(.50f, .38f, .22f) : Vec3(.12f, .13f, .13f));
        for (float u : { -.6f, 0.0f, .6f }) block(f.of(NySkin::SignBoard), Vec3(x + u, 1.95f, z + s * .02f), X * .04f, Y * .88f, Z * .035f, kCream);
        for (float v : { 1.1f, 1.95f, 2.8f }) block(f.of(NySkin::SignBoard), Vec3(x, v, z + s * .02f), X * .64f, Y * .04f, Z * .034f, kCream);
        block(f.of(NySkin::Stone), Vec3(x, 3.0f, z + s * .02f), X * .8f, Y * .14f, Z * .06f, kTrim);
        block(f.of(NySkin::Stone), Vec3(x, 1.0f, z + s * .03f), X * .74f, Y * .06f, Z * .10f, kTrim);
    }
    const Vec3 d(c.x, 0, c.z + h.z);
    block(f.of(NySkin::Wood), d + Vec3(0, 1.25f, .02f), X * .55f, Y * 1.1f, Z * .03f, kSash * 1.4f);
    block(f.of(NySkin::Metal), d + Vec3(0, 1.75f, .055f), X * .36f, Y * .42f, Z * .01f, kPane);
    box(f.of(NySkin::Granite), d + Vec3(0, .07f, .75f), Vec3(1.5f, .07f, .75f), kGranite);
    for (float s : { -1.25f, 1.25f }) lathe(f.of(NySkin::Wood), d + Vec3(s, .14f, 1.25f), { { .13f, 0 }, { .10f, .12f }, { .08f, 2.3f },
        { .14f, 2.42f } }, kCream, 9);
    gable(f, d + Vec3(0, 2.56f, .72f), Z, .75f, 1.45f, .6f, .15f, Vec3(.24f, .13f, .10f), NySkin::SignBoard, kCream);
    text(f.of(NySkin::Metal), d + Vec3(4.6f, 3.22f, .05f), Z, .34f, "YARD OFFICE", kOxblood, .02f);
    ball(f.glow, d + Vec3(0, 2.35f, .75f), Vec3(.13f, .13f, .13f), kWarm, 5, 8);
    k.out.lamps.push_back({ d + Vec3(0, 2.2f, 1.0f), kWarm, 120.0f, 12.0f, 75.0f, 0.0f });
    const Vec3 pole = c + Vec3(10.0f, 0, 5.2f);
    rod(f.of(NySkin::Enamel), pole, pole + Y * 9.0f, .07f, .04f, kWhite, 8);
    ball(f.of(NySkin::Metal), pole + Y * 9.06f, Vec3(.09f, .09f, .09f), Vec3(.60f, .45f, .12f), 5, 8);
    for (int i = 0; i < 6; ++i) {                   // the line's flag: a white wheel's band on green
        const float u = .32f * (float)i, v = u + .32f, a = .07f * std::sin(1.4f * (float)i), e = .07f * std::sin(1.4f * (float)(i + 1));
        for (int j = 0; j < 3; ++j) cloth(q.of(NySkin::Plaster), pole + Vec3(u + .05f, 7.7f + .38f * (float)j, a),
            pole + Vec3(v + .05f, 7.7f + .38f * (float)j, e), pole + Vec3(v + .05f, 8.08f + .38f * (float)j, e),
            pole + Vec3(u + .05f, 8.08f + .38f * (float)j, a), j == 1 ? kWhite : Vec3(.05f, .24f, .16f));
    }
    k.out.solid(pole + Y * 1.2f, Vec3(.07f, 1.2f, .07f), Surface::Metal);
    const Vec3 n = d + Vec3(-4.4f, 0, 1.4f);
    for (float s : { -.8f, .8f }) bar(q.of(NySkin::Wood), n + X * s, n + X * s + Y * 2.0f, X * .045f, Z * .045f, kSash * 1.4f);
    box(q.of(NySkin::Planks), n + Y * 1.45f, Vec3(.80f, .48f, .03f), kPlank * .6f);
    for (int i = 0; i < 7; ++i) { const Vec3 a = n + Vec3(-.6f + .19f * (float)i, 1.45f + pick(r, -.22f, .22f), .036f);
        facing(q.of(NySkin::Plaster), Z, a - X * .08f - Y * .12f, a + X * .08f - Y * .12f, a + X * .08f + Y * .12f, a - X * .08f + Y * .12f,
        i % 3 ? kWhite : Vec3(.62f, .55f, .24f)); }
    k.out.solid(n + Y, Vec3(.85f, 1.0f, .06f), Surface::Wood);
    place(k.out, NyUse::Look, n + Z * .9f, "Yard notices: hot axle on road 7, dance on Saturday", PI);
}
} // namespace

void yardHouses(const Here&, Layers& k) {
    shed(k);
    signalBox(k);
    sandTower(k);
    office(k);
}
} // namespace rail
} // namespace queenspart
} // namespace pm
