// NyWagonHorse.cpp - the open carriage that goes round the park, the horse in front of
// it and the coachman on the box; and the refuse that waits on the kerb.
//
// The horse is a skin of rings along its back and another up its neck. Its legs are
// the same two-boned ones the cyclists pedal with, on a circle the road cuts flat.
#include "NyWagonKit.h"
#include <cmath>

namespace pm {
namespace nywagon {
using namespace nymesh;

namespace {
struct Loop { Vec3 c, up; float wide, high; };            // an oval across the body; `up` its upright half
void hide(Kit& k, SimpleMeshData& m, const std::vector<Loop>& s, const Vec3& col) {
    const int n = k.fine ? 12 : 5;
    auto on = [&](size_t i, int j) {
        const float a = TWO_PI * (float)j / (float)n;
        return s[i].c + Vec3(std::sin(a) * s[i].wide, 0, 0) + s[i].up * (std::cos(a) * s[i].high);
    };
    // From far off every other ring will do.
    for (size_t i = 0, o; i + 1 < s.size(); i = o) {
        o = k.fine || i + 2 >= s.size() ? i + 1 : i + 2;
        for (int j = 0; j < n; ++j) {
            const Vec3 a = on(i, j), b = on(i, j + 1), c = on(o, j + 1), d = on(o, j);
            facing(m, (a + b + c + d) * .25f - (s[i].c + s[o].c) * .5f, a, b, c, d, col);
        }
    }
    for (int e = 0; e < 2; ++e) {
        const size_t i = e ? s.size() - 1 : 0, o = e ? i - 1 : 1;
        for (int j = 0; j < n; ++j) tri(m, s[i].c - s[o].c, s[i].c, on(i, j), on(i, j + 1), col);
    }
}
constexpr float kFore = 1.98f, kHind = .82f;              // the horse's shoulders and hips, along z

void horse(Kit& k, const Vec3& coat, const Vec3& mane) {
    SimpleMeshData& m = k.cloth();
    const Vec3 up(0, 1, 0);
    hide(k, m, { { Vec3(0, 1.33f, .52f), up, .10f, .13f }, { Vec3(0, 1.31f, .62f), up, .23f, .25f }, { Vec3(0, 1.28f, .88f), up, .275f, .295f }, { Vec3(0, 1.22f, 1.28f), up, .285f, .30f },
                 { Vec3(0, 1.22f, 1.62f), up, .27f, .305f }, { Vec3(0, 1.28f, 1.94f), up, .235f, .30f }, { Vec3(0, 1.30f, 2.12f), up, .15f, .21f }, { Vec3(0, 1.31f, 2.19f), up, .06f, .10f } }, coat);
    // Neck and head, held up and in by the reins.
    const Vec3 n0 = normalize(Vec3(0, .55f, -.84f)), n1 = normalize(Vec3(0, .45f, -.9f)), n2 = normalize(Vec3(0, .86f, .5f));
    hide(k, m, { { Vec3(0, 1.36f, 1.98f), n0, .17f, .27f }, { Vec3(0, 1.62f, 2.18f), n0, .115f, .20f }, { Vec3(0, 1.90f, 2.34f), n1, .085f, .145f }, { Vec3(0, 2.06f, 2.43f), n1, .075f, .11f } }, coat);
    hide(k, m, { { Vec3(0, 2.11f, 2.36f), n2, .06f, .07f }, { Vec3(0, 2.07f, 2.46f), n2, .098f, .125f }, { Vec3(0, 1.94f, 2.56f), n2, .083f, .110f }, { Vec3(0, 1.80f, 2.65f), n2, .060f, .078f }, { Vec3(0, 1.70f, 2.71f), n2, .058f, .062f }, { Vec3(0, 1.67f, 2.73f), n2, .03f, .035f } }, coat);
    for (float e : { -1.0f, 1.0f }) {
        rod(m, Vec3(e * .055f, 2.15f, 2.37f), Vec3(e * .075f, 2.30f, 2.38f), .034f, .004f, coat, k.fine ? 6 : 3);
        if (k.fine) { ball(m, Vec3(e * .082f, 2.06f, 2.53f), Vec3(.018f, .022f, .024f), ink::black, 5, 8); ball(m, Vec3(e * .045f, 1.72f, 2.74f), Vec3(.012f, .016f, .012f), ink::black, 4, 6); }
        // Shoulder and haunch, so that the legs grow out of something.
        ball(m, Vec3(e * .15f, 1.16f, kFore), Vec3(.115f, .26f, .17f), coat, k.fine ? 7 : 2, k.fine ? 10 : 5);
        ball(m, Vec3(e * .16f, 1.20f, kHind), Vec3(.125f, .28f, .23f), coat, k.fine ? 7 : 2, k.fine ? 10 : 5);
    }
    // Mane down the crest, tail.
    const Vec3 crest[] = { Vec3(0, 2.21f, 2.40f), Vec3(0, 2.02f, 2.22f), Vec3(0, 1.80f, 2.05f), Vec3(0, 1.58f, 1.86f) };
    for (int i = 0; i < 3; ++i) block(m, (crest[i] + crest[i + 1]) * .5f + Vec3(.035f, -.05f, 0), Vec3(.028f, 0, 0), normalize(cross(crest[i + 1] - crest[i], Vec3(1, 0, 0))) * .085f, (crest[i + 1] - crest[i]) * .52f, mane);
    hide(k, m, { { Vec3(0, 1.46f, .55f), Vec3(0, 0, 1), .035f, .035f }, { Vec3(0, 1.36f, .42f), Vec3(0, 0, 1), .055f, .055f }, { Vec3(0, 1.0f, .36f), Vec3(0, 0, 1), .075f, .07f }, { Vec3(0, .62f, .37f), Vec3(0, 0, 1), .045f, .045f }, { Vec3(0, .55f, .37f), Vec3(0, 0, 1), .01f, .01f } }, mane);
}
void tack(Kit& k, const Vec3& plume) {
    const Vec3 strap = ink::black;
    SimpleMeshData& m = k.cloth();
    const int n = k.fine ? 14 : 6;
    auto hoop = [&](const Vec3& c, const Vec3& up, float wide, float high, float half, const Vec3& col) {
        const Vec3 way = normalize(cross(Vec3(1, 0, 0), up)) * half;
        for (int j = 0; j < n; ++j) {
            const float a = TWO_PI * (float)j / (float)n, b = TWO_PI * (float)(j + 1) / (float)n;
            const Vec3 p = c + Vec3(std::sin(a) * wide, 0, 0) + up * (std::cos(a) * high), q = c + Vec3(std::sin(b) * wide, 0, 0) + up * (std::cos(b) * high);
            facing(m, p + q - c * 2.0f, p - way, q - way, q + way, p + way, col);
        }
    };
    hoop(Vec3(0, 1.36f, 2.00f), normalize(Vec3(0, .62f, -.78f)), .215f, .315f, .045f, ink::leather);     // the collar
    if (!k.fine) return;
    hoop(Vec3(0, 1.22f, 1.50f), Vec3(0, 1, 0), .285f, .315f, .035f, strap);
    hoop(Vec3(0, 1.30f, .96f), Vec3(0, 1, 0), .283f, .300f, .018f, strap);
    hoop(Vec3(0, 1.80f, 2.65f), normalize(Vec3(0, .86f, .5f)), .066f, .086f, .010f, strap);
    hoop(Vec3(0, 2.02f, 2.50f), normalize(Vec3(0, .86f, .5f)), .102f, .130f, .010f, strap);
    for (float e : { -1.0f, 1.0f }) {
        limb(k, Vec3(e * .098f, 2.03f, 2.49f), Vec3(e * .064f, 1.80f, 2.65f), .009f, .009f, strap);
        box(m, Vec3(e * .108f, 2.05f, 2.55f), Vec3(.006f, .045f, .045f), strap);                          // blinkers
        limb(k, Vec3(e * .066f, 1.79f, 2.65f), Vec3(e * .22f, 1.62f, 1.50f), .007f, .007f, ink::leather); // reins
        limb(k, Vec3(e * .22f, 1.62f, 1.50f), Vec3(e * .10f, 1.88f, -.16f), .007f, .007f, ink::leather);
        limb(k, Vec3(e * .235f, 1.20f, 1.96f), Vec3(e * .32f, .92f, .25f), .014f, .014f, strap);          // traces
    }
    limb(k, Vec3(0, 1.545f, 1.90f), Vec3(0, 1.60f, .72f), .012f, .012f, strap);
    ball(m, Vec3(0, 2.29f, 2.41f), Vec3(.032f, .085f, .040f), plume, 5, 8);
}
} // namespace

void carriage(Maker& m) {
    static const Vec3 coat[] = { Vec3(.24f, .125f, .065f), Vec3(.52f, .50f, .46f), Vec3(.085f, .07f, .065f) }, mane[] = { ink::black, Vec3(.60f, .58f, .53f), ink::black };
    static const Vec3 body[] = { ink::white, Vec3(.36f, .06f, .07f), Vec3(.06f, .15f, .12f) }, seat[] = { ink::red, ink::black, ink::leather };
    const Vec3 col = body[m.look], line = m.look == 0 ? ink::red : ink::yellow;
    const float zr = m.size.rear, zf = m.size.front, big = m.size.wheel, small = .40f;
    m.body([&](Kit& k) {
        horse(k, coat[m.look], mane[m.look]);
        tack(k, m.look == 2 ? ink::red : ink::white);
        // Shafts, springs, axles.
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 bend[] = { Vec3(e * .30f, .52f, -.36f), Vec3(e * .40f, .84f, .30f), Vec3(e * .37f, 1.02f, 1.10f), Vec3(e * .33f, 1.06f, 1.98f) };
            for (int i = 0; i < 3; ++i) rod(k.metal(), bend[i], bend[i + 1], .026f, .024f, line, k.fine ? 7 : 3);
            if (k.fine) for (float z : { zr, zf }) {
                const float y = z == zr ? .56f : .50f;
                for (float s : { -1.0f, 1.0f }) { k.bar(Vec3(e * .52f, y, z - .30f), Vec3(e * .52f, y + s * .075f, z), .014f, ink::black); k.bar(Vec3(e * .52f, y + s * .075f, z), Vec3(e * .52f, y, z + .30f), .014f, ink::black); }
            }
        }
        for (float z : { zr, zf }) k.bar(Vec3(-.68f, z == zr ? big : small, z), Vec3(.68f, z == zr ? big : small, z), .028f, ink::black);
        // The tub: a boat's side view, open on top, its doorway a dip in the middle.
        Shell t;
        t.top = { { -.24f, 1.02f }, { -.62f, 1.02f }, { -.80f, .80f }, { -1.34f, .80f }, { -1.52f, 1.06f }, { -2.44f, 1.24f } };
        t.bottom = { { -.24f, .74f }, { -.62f, .56f }, { -1.72f, .56f }, { -2.44f, .84f } };
        t.wide = .56f; t.belt = .92f; t.tuck = .12f; t.tail = .06f; t.nose = .05f; t.round = .3f; t.col = col; t.roof = ink::dark;
        k.shell(t);
        k.stripe(t, 0, -.66f, -1.50f, .655f, .672f, line);
        k.stripe(t, 0, -1.62f, -2.40f, .955f, .972f, line);
        k.seam(t, 0, -.86f, .58f, .79f); k.seam(t, 0, -1.30f, .58f, .79f);
        SimpleMeshData& c = k.cloth();
        auto bench = [&](float z, float y, float face, const Vec3& s) {
            box(c, Vec3(0, y, z), Vec3(.47f, .075f, .22f), s);
            block(c, Vec3(0, y + .30f, z - face * .25f), Vec3(.49f, 0, 0), Vec3(0, .27f, -face * .06f), Vec3(0, .012f, .05f), s);
            if (k.fine) for (int i = 0; i < 6; ++i) box(c, Vec3(-.40f + .16f * (float)i, y + .076f, z), Vec3(.006f, .004f, .20f), s * .5f);
        };
        bench(-2.02f, 1.12f, 1, seat[m.look]);
        if (k.fine) bench(-.78f, .98f, -1, seat[m.look]);
        // The hood, folded down behind.
        for (int i = 0; i < (k.fine ? 4 : 1); ++i) block(c, Vec3(0, 1.44f - .07f * (float)i, -2.42f - .045f * (float)i), Vec3(.56f - .01f * (float)i, 0, 0), Vec3(0, .05f, .02f), Vec3(0, -.05f, .14f), i % 2 ? ink::black : ink::dark);
        // The box: a high seat over the front axle, a dash, two brass lamps.
        k.box(0, 1.16f, -.14f, .40f, .20f, .15f, col);
        box(c, Vec3(0, 1.41f, -.16f), Vec3(.42f, .055f, .19f), seat[m.look]);
        k.bars(Vec3(.42f, 1.46f, -.32f), Vec3(.42f, 1.62f, -.32f), .012f, ink::black);
        if (k.fine) k.bar(Vec3(-.42f, 1.62f, -.32f), Vec3(.42f, 1.62f, -.32f), .012f, ink::black);
        k.box(0, .90f, .20f, .40f, .015f, .20f, ink::dark);
        block(k.metal(), Vec3(0, 1.10f, .42f), Vec3(.42f, 0, 0), Vec3(0, .20f, .05f), Vec3(0, -.003f, .010f), ink::black);
        if (k.fine) for (float e : { -1.0f, 1.0f }) {
            k.box(e * .52f, 1.20f, -.06f, .055f, .085f, .055f, ink::yellow);
            lathe(k.metal(), Vec3(e * .52f, 1.285f, -.06f), { { .065f, 0 }, { .03f, .05f }, { .02f, .09f }, { 0, .10f } }, ink::yellow, 8);
        }
        k.plate(.70f, -2.47f, -1, "HC 068");
        // Flowers, because it is for tourists.
        if (k.fine) for (int i = 0; i < 9; ++i) ball(c, Vec3(-.44f + .11f * (float)i, 1.055f + .012f * (float)(i % 3), -.42f), Vec3(.045f, .040f, .045f), i % 3 == 0 ? ink::white : i % 3 == 1 ? Vec3(.55f, .16f, .26f) : ink::yellow, 4, 7);
        Figure g;
        g.hip = Vec3(0, 1.54f, -.18f); g.chest = Vec3(0, 1.97f, -.17f); g.head = Vec3(0, 2.21f, -.13f);
        g.hand[0] = Vec3(-.10f, 1.86f, .20f); g.hand[1] = Vec3(.10f, 1.88f, .20f);
        g.foot[0] = Vec3(-.14f, 1.00f, .26f); g.foot[1] = Vec3(.14f, 1.00f, .26f);
        g.coat = m.look == 1 ? ink::dark : ink::navy; g.trousers = ink::dark; g.hat = ink::black; g.hatKind = 3; g.girth = 1.06f;
        m.person(k, g);
        if (m.look != 2) for (float e : { -1.0f, 1.0f }) {
            Figure p;
            p.hip = Vec3(e * .22f, 1.24f, -2.06f); p.chest = Vec3(e * .22f, 1.64f, -2.12f); p.head = Vec3(e * .21f, 1.88f, -2.08f);
            p.hand[0] = Vec3(e * .22f - .10f, 1.34f, -1.76f); p.hand[1] = Vec3(e * .22f + .10f, 1.34f, -1.76f);
            p.foot[0] = Vec3(e * .22f - .08f, .92f, -1.52f); p.foot[1] = Vec3(e * .22f + .08f, .92f, -1.50f);
            p.coat = e > 0 ? Vec3(.50f, .20f, .18f) : Vec3(.22f, .26f, .32f); p.trousers = e > 0 ? ink::cream * .8f : ink::navy; p.skin = m.look ? ink::skinDark : ink::skin;
            p.hat = e > 0 ? ink::leather : ink::black; p.girth = .95f;
            WagonSitter sits; sits.part = e > 0 ? 1 : 2;
            m.person(k, p, sits);
        }
        if (!k.fine) for (float z : { kFore, kHind }) for (float e : { -1.0f, 1.0f }) limb(k, Vec3(e * .15f, 1.05f, z), Vec3(e * .15f, .02f, z + (e > 0 ? .12f : -.12f)), .075f, .045f, coat[m.look]);
    });
    // Legs: a walk, each foot a quarter after the last.
    for (int pair = 0; pair < 2; ++pair) {
        const float z = pair ? kHind : kFore;
        for (int half = 0; half < 2; ++half) {
            WagonPiece p;
            p.move = half ? WagonMove::Lower : WagonMove::Upper;
            p.part.range = 140.0f;
            p.at = { { Vec3(-.155f, 1.08f, z), false, pair ? 0.0f : HALF_PI }, { Vec3(.155f, 1.08f, z), false, pair ? PI : -HALF_PI } };
            p.foot = Vec3(0, .085f, z); p.rise = .17f; p.reach = .30f; p.bone1 = .53f; p.bone2 = .52f; p.knee = pair ? -1.0f : 1.0f; p.ground = true;
            Kit k(p.part, true);
            if (half) {
                limb(k, Vec3(), Vec3(0, -.42f, 0), .058f, .036f, coat[m.look]);
                limb(k, Vec3(0, -.40f, 0), Vec3(0, -.52f, .035f), .040f, .044f, m.look == 0 ? ink::white : coat[m.look]);
                rod(k.cloth(), Vec3(0, -.605f, .045f), Vec3(0, -.505f, .03f), .068f, .050f, ink::black, 10);
            } else {
                limb(k, Vec3(0, .06f, 0), Vec3(0, -.53f, 0), pair ? .125f : .105f, .062f, coat[m.look]);
                ball(k.cloth(), Vec3(0, -.53f, 0), Vec3(.062f, .068f, .064f), coat[m.look], 5, 8);
            }
            k.smooth();
            m.m.pieces.push_back(std::move(p));
        }
    }
    m.wheels({ zf }, .71f, .05f, Hub::Wood, WagonMove::Steer, false, line, small);
    m.wheels({ zr }, .73f, .05f, Hub::Wood, WagonMove::Roll, false, line, big);
    m.lamps(WagonMove::Head, [&](NyPart& p) {
        for (float e : { -1.0f, 1.0f }) { lensOne(p, Vec3(e * .52f, 1.20f, .000f), .04f, .06f, Vec3(0, 0, 1), Vec3(1.0f, .72f, .35f)); lensOne(p, Vec3(e * .580f, 1.20f, -.06f), .04f, .06f, Vec3(e, 0, 0), Vec3(1.0f, .72f, .35f)); }
        lensOne(p, Vec3(0, .98f, -2.46f), .05f, .03f, Vec3(0, 0, -1), ink::lampRed);
    });
}

} // namespace nywagon

NyPart makeBagPile(int which) {
    using namespace nywagon;
    NyPart part;
    part.range = 140.0f;
    Kit k(part, true);
    SimpleMeshData& m = k.cloth();
    static const Vec3 tint[] = { ink::black, ink::black * 1.3f, Vec3(.42f, .44f, .46f), Vec3(.06f, .11f, .22f) };
    const int n = 5 + 2 * (((which % 3) + 3) % 3);
    uint32_t rng = 977u + 31u * (uint32_t)which;
    auto unit = [&]() { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 8) / 16777216.0f; };
    for (int i = 0; i < n; ++i) {
        const bool upper = i >= (n + 2) / 2;
        const int row = upper ? i - (n + 2) / 2 : i;
        const float z = (upper ? -.5f : -.85f) + .47f * (float)row + .10f * unit(), x = (row & 1 ? .16f : -.14f) * (upper ? .3f : 1.0f);
        const float r = lerpf(.25f, .33f, unit()), h = lerpf(.24f, .32f, unit()), y = upper ? .34f + h * .8f : h * .92f;
        const Vec3 col = tint[(i * 3 + which) % 7 == 0 ? 2 : (i + which) % 5 == 0 ? 3 : i & 1];
        ball(m, Vec3(x, y, z), Vec3(r, h, r * .95f), col, 7, 10);
        rod(m, Vec3(x, y + h * .93f, z), Vec3(x + .02f, y + h + .10f, z + .02f), .035f, .075f, col, 7);
    }
    if (which % 3 != 1) {                                  // flattened boxes, tied
        for (int i = 0; i < 4; ++i) nymesh::block(m, Vec3(.34f + .05f * (float)i, .36f, 1.02f), Vec3(.018f, .003f, 0), Vec3(-.05f, .34f, 0), Vec3(0, 0, .36f - .03f * (float)i), ink::wood * (1.25f - .06f * (float)i));
    }
    k.smooth(1.0f);
    return part;
}

} // namespace pm
