// Pigeon, gull, sparrow, duck and hawk: one way of building, five sets of measures.
#include "NyAnimals.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
namespace nyanimal {
namespace {
struct Plumage {
    float len, wide, high;                    // the trunk, breast to the root of the tail
    float neckUp, neckOut, neckR, headR;      // from the trunk to the head
    float bill, billR, billDrop;              // drop: a hawk's hook
    float tailLen, tailWide;
    float span, chord;                        // one wing
    float leg, legR, toe;
    Vec3  back, belly, neckCol, head, billCol, tail, wing, wingUnder, tipCol, legCol, band;
    bool  webbed;
};
Plumage plumage(AnimalKind k, int look) {
    const Vec3 black(.022f, .022f, .025f), white(.62f, .62f, .60f), flesh(.46f, .16f, .13f);
    switch (k) {
    case AnimalKind::Pigeon: {
        Plumage p{ .205f, .060f, .063f, .070f, .050f, .031f, .0235f, .026f, .0052f, .001f, .115f, .043f, .315f, .115f, .085f, .0052f, .030f,
                   Vec3(.24f, .26f, .29f), Vec3(.27f, .28f, .31f), Vec3(.09f, .20f, .15f), Vec3(.15f, .17f, .20f), Vec3(.12f, .11f, .12f), Vec3(.15f, .16f, .19f),
                   Vec3(.30f, .32f, .35f), Vec3(.44f, .45f, .47f), Vec3(.10f, .11f, .13f), flesh, black, false };
        if (look == 1) { p.back = Vec3(.10f, .10f, .115f); p.belly = Vec3(.13f, .13f, .15f); p.wing = Vec3(.12f, .12f, .14f); p.head = Vec3(.07f, .07f, .085f); p.neckCol = Vec3(.13f, .08f, .16f); }
        if (look == 2) { p.back = Vec3(.36f, .22f, .15f); p.belly = Vec3(.50f, .42f, .37f); p.wing = Vec3(.42f, .29f, .21f); p.head = Vec3(.33f, .18f, .12f); p.neckCol = Vec3(.27f, .12f, .13f); p.band = Vec3(.20f, .09f, .06f); p.tail = Vec3(.44f, .34f, .28f); }
        return p;
    }
    case AnimalKind::Gull:
        return { .33f, .085f, .083f, .092f, .085f, .044f, .034f, .058f, .0085f, .006f, .13f, .055f, .64f, .165f, .105f, .0065f, .044f,
                 white, white, white, white, Vec3(.62f, .42f, .06f), white, Vec3(.38f, .41f, .45f), white, black, Vec3(.55f, .32f, .22f), Vec3(.38f, .41f, .45f), true };
    case AnimalKind::Sparrow: {
        Plumage p{ .088f, .029f, .031f, .022f, .020f, .021f, .0165f, .0115f, .0042f, 0, .055f, .013f, .105f, .052f, .032f, .0022f, .013f,
                   Vec3(.21f, .13f, .07f), Vec3(.40f, .36f, .31f), Vec3(.24f, .16f, .09f), Vec3(.22f, .19f, .17f), Vec3(.09f, .08f, .07f), Vec3(.13f, .09f, .06f),
                   Vec3(.23f, .14f, .07f), Vec3(.38f, .34f, .30f), Vec3(.11f, .07f, .045f), Vec3(.30f, .19f, .13f), Vec3(.50f, .45f, .38f), false };
        if (look == 1) { p.head = Vec3(.27f, .21f, .15f); p.neckCol = Vec3(.36f, .30f, .23f); p.back = Vec3(.25f, .18f, .12f); }
        return p;
    }
    case AnimalKind::Duck: {
        Plumage p{ .36f, .098f, .088f, .135f, .075f, .036f, .034f, .055f, .011f, -.003f, .085f, .05f, .42f, .13f, .075f, .0075f, .046f,
                   Vec3(.25f, .17f, .10f), Vec3(.36f, .26f, .16f), Vec3(.28f, .20f, .12f), Vec3(.24f, .17f, .10f), Vec3(.40f, .25f, .08f), Vec3(.33f, .25f, .17f),
                   Vec3(.23f, .16f, .10f), Vec3(.50f, .47f, .42f), Vec3(.12f, .09f, .07f), Vec3(.58f, .26f, .04f), Vec3(.07f, .12f, .34f), true };
        if (look == 1) { p.back = Vec3(.35f, .33f, .30f); p.belly = Vec3(.50f, .49f, .46f); p.neckCol = p.head = Vec3(.025f, .16f, .075f); p.billCol = Vec3(.55f, .48f, .07f); p.tail = Vec3(.05f, .05f, .055f); p.wing = Vec3(.36f, .33f, .29f); }
        return p;
    }
    default:
        return { .34f, .092f, .095f, .070f, .070f, .055f, .042f, .034f, .012f, .018f, .20f, .080f, .60f, .22f, .10f, .010f, .052f,
                 Vec3(.17f, .10f, .055f), Vec3(.50f, .42f, .32f), Vec3(.24f, .14f, .07f), Vec3(.19f, .11f, .06f), Vec3(.07f, .07f, .075f), Vec3(.42f, .17f, .06f),
                 Vec3(.18f, .11f, .06f), Vec3(.50f, .44f, .36f), Vec3(.07f, .05f, .04f), Vec3(.55f, .42f, .08f), Vec3(.13f, .08f, .05f), false };
    }
}

// A feather sheet: seen from above and from below, each in its own colour.
void sheet(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& top, const Vec3& under, float thick) {
    const Vec3 y = kUp * thick;
    facing(m, kUp, a + y, b + y, c + y, d + y, top);
    facing(m, -kUp, a - y, b - y, c - y, d - y, under);
}
// Half a wing along x: chords at both ends, the trailing edge cut into feathers.
void wing(SimpleMeshData& m, float side, float from, float to, float lead0, float lead1, float back0, float back1, int feathers, const Vec3& top, const Vec3& under, const Vec3& edge, float notch, const Vec3* band) {
    const float t = .0035f;
    for (int i = 0; i < feathers; ++i) {
        const float u0 = (float)i / (float)feathers, u1 = (float)(i + 1) / (float)feathers, x0 = lerpf(from, to, u0) * side, x1 = lerpf(from, to, u1) * side;
        const Vec3 a(x0, 0, lerpf(lead0, lead1, u0)), b(x1, 0, lerpf(lead0, lead1, u1));
        const float z0 = lerpf(back0, back1, u0), z1 = lerpf(back0, back1, u1);
        const Vec3 c(x1, -.004f, z1 + notch), d(x0, -.004f, z0 - notch * .4f), ma = lerp(a, d, .55f), mb = lerp(b, c, .55f), na = lerp(a, d, .78f), nb = lerp(b, c, .78f);
        sheet(m, a, b, mb, ma, top, under, t);
        sheet(m, ma, mb, nb, na, band ? *band : lerp(top, edge, .35f), lerp(under, edge, .10f), t);
        sheet(m, na, nb, c, d, edge, lerp(under, edge, .45f), t * .7f);
    }
    // The bone in front, so that the edge is not a knife's.
    rod(m, Vec3(from * side, 0, lead0 - .004f), Vec3(to * side, 0, lead1 - .004f), .009f * std::min(1.0f, (back0 - lead0) * -8), .004f, top, 5);
}
}

AnimalShape birdShape(AnimalKind k, int look) {
    const Plumage p = plumage(k, look);
    AnimalShape s;
    s.pitch = k == AnimalKind::Pigeon ? .30f : k == AnimalKind::Gull ? .10f : k == AnimalKind::Sparrow ? .42f : k == AnimalKind::Duck ? .10f : .75f;
    s.stand = p.leg + p.high * .72f;
    s.length = p.len + p.neckOut + p.bill + p.tailLen; s.wide = 2 * p.wide; s.high = s.stand + p.high + p.neckUp + p.headR;
    s.neck = Vec3(0, p.high * .35f + p.neckUp, p.len * .5f + p.neckOut - p.neckR);
    s.tail = Vec3(0, p.high * .10f, -p.len * .46f);
    s.shoulder = Vec3(p.wide * .78f, p.high * .42f, p.len * .22f);
    s.hip[0] = s.hip[1] = Vec3(p.wide * .45f, -p.high * .72f, -p.len * .02f);
    s.foot[0] = s.foot[1] = Vec3(p.wide * .52f, 0, p.len * .06f);
    s.thigh[0] = s.thigh[1] = p.leg * .52f; s.shank[0] = s.shank[1] = p.leg * .56f;
    s.ankle = p.legR * 1.4f;
    s.wingIn = p.span * .46f; s.wingOut = p.span * .54f;
    static const float go[5][6] = {      // walk, run, fly, climb, accel, beats
        { .30f, 1.1f, 9.5f, 4.2f, 15.0f, 6.2f }, { .38f, 1.2f, 9.0f, 3.2f, 9.0f, 2.8f }, { .45f, 1.4f, 7.5f, 4.0f, 18.0f, 11.0f },
        { .28f, .9f, 10.0f, 3.0f, 9.0f, 6.0f }, { .25f, .6f, 11.0f, 3.0f, 7.0f, 2.2f } };
    const float* g = go[(int)k];
    s.walk = g[0]; s.run = g[1]; s.fly = g[2]; s.climb = g[3]; s.accel = g[4]; s.flap = g[5];
    return s;
}

void buildBird(AnimalKind k, int look, Pieces& out) {
    const Plumage p = plumage(k, look);
    const AnimalShape s = birdShape(k, look);
    auto of = [&](AnimalPart q) -> SimpleMeshData& { return out[(size_t)q].of(NySkin::Plaster); };
    const float L = p.len, W = p.wide, H = p.high;
    {
        // From the tail's root over the breast up the neck, all one skin.
        const Vec3 n = s.neck, breast = lerp(p.belly, p.neckCol, k == AnimalKind::Pigeon ? .6f : .15f);
        loft(of(AnimalPart::Body), {
            { Vec3(0, H * .16f, -L * .56f), W * .22f, H * .16f, p.back, p.belly },
            { Vec3(0, H * .10f, -L * .42f), W * .55f, H * .44f, p.back, p.belly },
            { Vec3(0, 0, -L * .20f), W * .90f, H * .84f, p.back, p.belly },
            { Vec3(0, -H * .02f, L * .06f), W, H, p.back, p.belly },
            { Vec3(0, H * .04f, L * .28f), W * .88f, H * .92f, lerp(p.back, p.neckCol, .4f), breast },
            { lerp(Vec3(0, H * .10f, L * .42f), n, .22f), lerpf(W * .62f, p.neckR, .3f), lerpf(H * .70f, p.neckR, .3f), p.neckCol, lerp(breast, p.neckCol, .5f) },
            { lerp(Vec3(0, H * .10f, L * .40f), n, .62f), p.neckR * 1.05f, p.neckR * 1.08f, p.neckCol, p.neckCol },
            { n + Vec3(0, p.headR * .1f, 0), p.neckR * .74f, p.neckR * .74f, lerp(p.neckCol, p.head, .6f), lerp(p.neckCol, p.head, .5f) } }, 9);
    }
    {
        SimpleMeshData& m = of(AnimalPart::Head);
        const float r = p.headR;
        loft(m, { { Vec3(0, r * .1f, -r * .95f), r * .42f, r * .42f, p.head, p.head }, { Vec3(0, r * .22f, -r * .45f), r * .92f, r * .92f, p.head, p.head }, { Vec3(0, r * .28f, r * .15f), r, r * .98f, p.head, p.head },
                  { Vec3(0, r * .14f, r * .80f), r * .66f, r * .62f, p.head, p.head }, { Vec3(0, r * .04f, r * 1.12f), r * .30f, r * .30f, p.head, p.head } }, 8);
        const float flatBill = k == AnimalKind::Duck ? 1.7f : 1.0f;
        loft(m, { { Vec3(0, r * .06f, r * .95f), p.billR * flatBill, p.billR * 1.15f, p.billCol, p.billCol }, { Vec3(0, r * .04f - p.billDrop * .2f, r * .95f + p.bill * .6f), p.billR * .75f * flatBill, p.billR * .72f, p.billCol, p.billCol },
                  { Vec3(0, r * .02f - p.billDrop, r * .95f + p.bill), p.billR * (k == AnimalKind::Duck ? 1.2f : .2f), p.billR * .22f, p.billCol, p.billCol } }, 6);
        if (k == AnimalKind::Pigeon) for (float e : { -1.0f, 1.0f }) ball(m, Vec3(e * .0035f, r * .24f, r * 1.02f + .003f), Vec3(.004f, .0032f, .005f), Vec3(.56f, .55f, .52f), 3, 5);      // the white wattle
        const Vec3 eye = k == AnimalKind::Pigeon ? Vec3(.60f, .22f, .04f) : k == AnimalKind::Hawk || k == AnimalKind::Gull ? Vec3(.66f, .52f, .10f) : Vec3(.03f, .025f, .02f);
        for (float e : { -1.0f, 1.0f }) {
            ball(m, Vec3(e * r * .84f, r * .42f, r * .42f), Vec3(r * .15f, r * .22f, r * .22f), eye, 4, 6);
            ball(m, Vec3(e * r * .95f, r * .42f, r * .45f), Vec3(r * .09f, r * .13f, r * .13f), Vec3(.012f, .012f, .012f), 3, 5);
        }
        if (k == AnimalKind::Duck && look == 1) lathe(m, Vec3(0, -r * .80f, -r * .15f), { { p.neckR * .80f, 0 }, { p.neckR * .84f, .006f }, { p.neckR * .80f, .012f } }, Vec3(.62f, .62f, .60f), 9);      // a drake's collar
    }
    {
        // A fan of five feathers, the outer ones lower.
        SimpleMeshData& m = of(AnimalPart::Tail);
        for (int i = -2; i <= 2; ++i) {
            const float a = (float)i * .16f, w = p.tailWide * .30f, l = p.tailLen * (k == AnimalKind::Sparrow ? 1 - .10f * (2 - std::fabs((float)i)) : 1 - .035f * (float)(i * i));
            const Vec3 d(std::sin(a), 0, -std::cos(a)), x(std::cos(a), 0, std::sin(a)), o(0, -.002f * std::fabs((float)i), 0);
            const Vec3 mid = o + d * (l * .74f), end = o + d * l;
            const float t = p.tailWide * .035f;
            sheet(m, o - x * (w * .5f), o + x * (w * .5f), mid + x * w, mid - x * w, p.tail, lerp(p.tail, p.belly, .4f), t);
            sheet(m, mid - x * w, mid + x * w, end + x * (w * .8f), end - x * (w * .8f), k == AnimalKind::Pigeon ? p.band : k == AnimalKind::Gull ? p.tail : p.tail * .7f, p.tail, t);
        }
    }
    for (int i = 0; i < 2; ++i) {
        const float e = i ? -1.0f : 1.0f, c = p.chord;
        const Vec3* bar = k == AnimalKind::Pigeon || k == AnimalKind::Duck ? &p.band : nullptr;
        wing(of(i ? AnimalPart::WingInL : AnimalPart::WingInR), e, -W * .25f, s.wingIn, c * .30f, c * .42f, -c * .72f, -c * .60f, 5, p.wing, p.wingUnder, lerp(p.wing, p.tipCol, .35f), c * .05f, bar);
        // The hand: narrower, darker, its feathers long at the tip.
        const bool slim = k == AnimalKind::Gull;
        wing(of(i ? AnimalPart::WingOutL : AnimalPart::WingOutR), e, 0, s.wingOut, c * .42f, slim ? c * .06f : c * .10f, -c * .60f, slim ? -c * .14f : -c * .34f, 6, lerp(p.wing, p.tipCol, slim ? .15f : .3f), p.wingUnder, p.tipCol, c * (k == AnimalKind::Hawk ? .16f : .08f), nullptr);
    }
    {
        // Folded: a shield along each flank, the long feathers crossed over the root of the tail.
        SimpleMeshData& m = of(AnimalPart::Folded);
        for (float e : { -1.0f, 1.0f }) {
            const size_t from = m.verts.size();
            loft(m, { { Vec3(e * W * .66f, H * .34f, L * .30f), W * .10f, H * .22f, p.wing, p.wing }, { Vec3(e * W * .84f, H * .22f, L * .14f), W * .20f, H * .58f, p.wing, p.wing },
                      { Vec3(e * W * .84f, H * .20f, -L * .10f), W * .20f, H * .62f, p.wing, p.wing * .92f }, { Vec3(e * W * .66f, H * .26f, -L * .32f), W * .17f, H * .44f, lerp(p.wing, p.tipCol, .3f), lerp(p.wing, p.tipCol, .3f) },
                      { Vec3(e * W * .34f, H * .26f, -L * .56f), W * .12f, H * .20f, p.tipCol, p.tipCol }, { Vec3(e * W * .10f, H * .22f, -L * .72f - p.tailLen * .15f), W * .04f, H * .05f, p.tipCol, p.tipCol } }, 7);
            // Two dark bars across a pigeon's wing, the blue glass on a duck's.
            if (k == AnimalKind::Pigeon || k == AnimalKind::Duck)
                for (size_t i = from; i < m.verts.size(); ++i) { const float z = m.verts[i].pos.z / L; if (z < -.05f && z > -.35f && m.verts[i].pos.y < H * .45f) m.verts[i].col = lerp(m.verts[i].col, p.band, .8f); }
        }
    }
    {
        const float r = p.legR;
        SimpleMeshData& t = of(AnimalPart::Thigh);
        loft(t, { { Vec3(0, 0, -.05f), r * 3.4f, r * 3.2f, p.belly, p.belly }, { Vec3(0, 0, .55f), r * 2.1f, r * 2.1f, p.belly, p.belly }, { Vec3(0, 0, 1), r, r, p.legCol, p.legCol } }, 6);
        loft(of(AnimalPart::Shank), { { Vec3(), r * 1.05f, r * 1.05f, p.legCol, p.legCol }, { Vec3(0, 0, 1), r * .85f, r * .85f, p.legCol, p.legCol } }, 5);
        SimpleMeshData& f = of(AnimalPart::Foot);
        const Vec3 o(0, r * 1.2f, 0);
        const float spread[4] = { 0, .55f, -.55f, PI };
        for (int i = 0; i < 4; ++i) { const Vec3 d = heading(spread[i]) * (p.toe * (i == 3 ? .55f : 1.0f)); rod(f, o, d + kUp * (r * .5f), r * .95f, r * .45f, p.legCol, 4); }
        if (p.webbed) for (float e : { -1.0f, 1.0f }) { const Vec3 y = kUp * (r * .55f); for (float up : { 1.0f, -1.0f }) tri(f, kUp * up, o + kUp * (up * .001f), heading(0) * (p.toe * .92f) + y, heading(e * .55f) * (p.toe * .92f) + y, p.legCol * .9f); }
    }
}
}
} // namespace pm
