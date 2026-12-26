// Where the park is used: playground, ball court, chess tables, the small zoo - and
// the figures that watch, in bronze.
#include "NyParkPlan.h"

namespace pm {
namespace nypark {
NyPart horse(const Vec3& coat, const Vec3& mane, const Vec3& tack, bool saddled) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    SimpleMeshData& t = p.of(NySkin::Metal);
    ball(m, Vec3(0, 1.0f, -.36f), Vec3(.23f, .27f, .36f), coat, 6, 10);
    ball(m, Vec3(0, 1.0f, .02f), Vec3(.22f, .24f, .50f), coat, 6, 10);
    ball(m, Vec3(0, 1.04f, .36f), Vec3(.21f, .27f, .30f), coat, 6, 10);
    rod(m, Vec3(0, 1.08f, .46f), Vec3(0, 1.62f, .80f), .19f, .105f, coat, 9);
    ball(m, Vec3(0, 1.66f, .86f), Vec3(.095f, .12f, .15f), coat, 5, 8);
    rod(m, Vec3(0, 1.66f, .90f), Vec3(0, 1.44f, 1.14f), .092f, .055f, coat, 8);
    ball(m, Vec3(0, 1.43f, 1.15f), Vec3(.058f, .055f, .05f), coat * .8f, 4, 6);
    for (float s : { -1.0f, 1.0f }) {
        rod(m, Vec3(s * .05f, 1.74f, .80f), Vec3(s * .075f, 1.88f, .78f), .035f, .006f, coat, 5);
        ball(t, Vec3(s * .083f, 1.67f, .95f), Vec3(.012f, .016f, .016f), Vec3(.03f, .03f, .03f), 3, 5);
        // Fore legs lifted and bent, hind legs driving back.
        const Vec3 a(s * .11f, .86f, .42f), b(s * .11f, .66f, .78f), c(s * .11f, .36f, s > 0 ? .62f : .74f);
        rod(m, a, b, .095f, .055f, coat, 7); rod(m, b, c, .05f, .035f, coat, 7); rod(t, c, c + Vec3(0, -.09f, .02f), .045f, .055f, mane, 7);
        const Vec3 d(s * .12f, .88f, -.52f), e(s * .12f, .52f, -.52f - (s > 0 ? .12f : 0)), f(s * .12f, .18f, -.80f);
        rod(m, d, e, .12f, .06f, coat, 7); rod(m, e, f, .05f, .036f, coat, 7); rod(t, f, f + Vec3(0, -.10f, .03f), .046f, .056f, mane, 7);
    }
    for (int i = 0; i < 7; ++i) {                                     // mane and tail in locks
        const float u = (float)i / 6;
        const Vec3 r = lerp(Vec3(0, 1.22f, .38f), Vec3(0, 1.80f, .74f), u);
        ball(m, r, Vec3(.035f, .11f, .10f), mane, 4, 6);
        if (i < 5) ball(m, lerp(Vec3(0, 1.12f, -.70f), Vec3(0, .50f, -1.02f), (float)i / 4), Vec3(.06f, .13f, .08f + .012f * (float)i), mane, 4, 6);
    }
    if (saddled) {
        ball(t, Vec3(0, 1.19f, -.06f), Vec3(.21f, .08f, .27f), tack, 4, 9);
        for (float z : { -.30f, .17f }) block(t, Vec3(0, 1.28f, z), Vec3(.12f, 0, 0), kUp * .06f, Vec3(0, 0, .03f), tack * .7f);
        for (float s : { -1.0f, 1.0f }) {
            block(t, Vec3(s * .235f, 1.0f, -.05f), Vec3(.012f, 0, 0), kUp * .19f, Vec3(0, 0, .19f), tack);
            beam(t, Vec3(s * .10f, 1.52f, 1.06f), Vec3(s * .16f, 1.30f, .30f), .010f, kGilt);
            beam(t, Vec3(s * .215f, 1.13f, .50f), Vec3(s * .10f, 1.05f, .66f), .02f, kGilt);
        }
    }
    return p;
}

NyPart person(const Vec3& col, int stance) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float step = stance == 1 ? .14f : .06f;
    if (stance == 2) {                                                // astride: thighs out, boots down
        for (float s : { -1.0f, 1.0f }) { rod(m, Vec3(s * .10f, .92f, 0), Vec3(s * .27f, .74f, .26f), .10f, .075f, col, 8); rod(m, Vec3(s * .27f, .74f, .26f), Vec3(s * .29f, .34f, .14f), .07f, .055f, col, 8); block(m, Vec3(s * .29f, .31f, .20f), Vec3(.045f, 0, 0), kUp * .035f, Vec3(0, 0, .12f), col); }
    } else
        for (float s : { -1.0f, 1.0f }) { rod(m, Vec3(s * .10f, .06f, s * step), Vec3(s * .10f, .92f, 0), .06f, .10f, col, 8); block(m, Vec3(s * .11f, .04f, s * step + .06f), Vec3(.05f, 0, 0), kUp * .04f, Vec3(0, 0, .14f), col); }
    lathe(m, Vec3(), { { .21f, .82f }, { .17f, 1.04f }, { .20f, 1.30f }, { .17f, 1.45f }, { .07f, 1.50f }, { .06f, 1.58f } }, col, 12);
    if (stance != 2) lathe(m, Vec3(0, 0, -.02f), { { .27f, .48f }, { .22f, .84f }, { .18f, 1.04f } }, col * .92f, 12);        // a long coat
    ball(m, Vec3(0, 1.68f, .01f), Vec3(.09f, .125f, .105f), col, 7, 10);
    ball(m, Vec3(0, 1.67f, .11f), Vec3(.016f, .03f, .025f), col, 3, 5);
    auto arm = [&](float s, const Vec3& elbow, const Vec3& hand) { const Vec3 a(s * .20f, 1.40f, 0); ball(m, a, Vec3(.075f, .08f, .075f), col, 4, 7); rod(m, a, elbow, .062f, .05f, col, 7); rod(m, elbow, hand, .048f, .036f, col, 7); ball(m, hand, Vec3(.045f, .055f, .045f), col, 4, 6); };
    if (stance == 0) { arm(1, Vec3(.28f, 1.12f, .02f), Vec3(.16f, 1.10f, .22f)); arm(-1, Vec3(-.27f, 1.10f, -.04f), Vec3(-.25f, .84f, .05f)); block(m, Vec3(.10f, 1.12f, .25f), Vec3(.11f, 0, 0), Vec3(0, .02f, .02f), Vec3(0, -.10f, .10f), col); }
    else if (stance == 1) { arm(1, Vec3(.34f, 1.50f, .14f), Vec3(.40f, 1.78f, .30f)); arm(-1, Vec3(-.28f, 1.12f, -.06f), Vec3(-.20f, .95f, .12f)); rod(m, Vec3(.40f, 1.60f, .30f), Vec3(.40f, 2.08f, .30f), .03f, .07f, col, 7); ball(m, Vec3(.40f, 2.14f, .30f), Vec3(.09f, .12f, .09f), col, 4, 7); }
    else { arm(1, Vec3(.30f, 1.18f, .12f), Vec3(.12f, 1.05f, .34f)); arm(-1, Vec3(-.32f, 1.22f, .10f), Vec3(-.40f, 1.05f, .34f)); lathe(m, Vec3(0, 1.74f, 0), { { .19f, 0 }, { .19f, .02f }, { .10f, .03f }, { .09f, .12f }, { 0, .13f } }, col, 12); }
    return p;
}

NyPart seaLion(bool swimming) {
    // Swimming: the back, the neck and the head out of the water. Otherwise propped on its flippers.
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 hide(.055f, .042f, .034f);
    const float up = swimming ? .10f : .55f;
    ball(m, Vec3(0, swimming ? -.06f : .22f, -.35f), Vec3(.24f, swimming ? .17f : .22f, .72f), hide, 6, 10);
    rod(m, Vec3(0, swimming ? 0 : .30f, .10f), Vec3(0, up + .12f, .50f), .20f, .11f, hide, 9);
    ball(m, Vec3(0, up + .17f, .55f), Vec3(.11f, .10f, .13f), hide, 6, 9);
    rod(m, Vec3(0, up + .17f, .62f), Vec3(0, up + .20f, .78f), .07f, .045f, hide, 7);
    ball(m, Vec3(0, up + .20f, .78f), Vec3(.03f, .025f, .02f), Vec3(.02f, .02f, .02f), 3, 5);
    for (float s : { -1.0f, 1.0f }) {
        block(m, swimming ? Vec3(s * .32f, -.05f, .05f) : Vec3(s * .26f, .14f, .18f), swimming ? Vec3(.20f, -.02f, -.08f) : Vec3(.06f, -.14f, .02f), Vec3(.008f, .02f, 0), Vec3(0, 0, .10f), hide);
        block(m, Vec3(s * .10f, swimming ? -.06f : .10f, -1.10f), Vec3(.07f, 0, -.02f), kUp * .02f, Vec3(s * .03f, 0, .16f), hide);
    }
    return p;
}

void buildPlayground(Lawn& l) {
    const Vec3 c = kPlay, red(.52f, .07f, .05f), blue(.06f, .19f, .42f), yellow(.60f, .42f, .06f);
    l.paving(c, 11, 8, Vec3(.17f, .22f, .20f));                 // rubber
    for (int i = 0; i < 9; ++i) l.disc(c + Vec3(-8.8f + 2.2f * (float)i, 0, pick(l.rng, -6.5f, 6.5f)), pick(l.rng, .5f, 1.08f), i % 3 ? Vec3(.10f, .26f, .36f) : Vec3(.46f, .28f, .10f), .057f);
    // A low fence, open at the west and the east.
    for (float s : { -1.0f, 1.0f }) {
        rail(l.d, l.small(c, NySkin::Metal), c + Vec3(-11, 0, s * 8), c + Vec3(11, 0, s * 8), kGreen, .5f, 2);
        for (float e : { -1.0f, 1.0f }) rail(l.d, l.small(c, NySkin::Metal), c + Vec3(s * 11, 0, e * 1.4f), c + Vec3(s * 11, 0, e * 8), kGreen, .5f, 2);
    }
    SimpleMeshData& m = l.small(c, NySkin::Metal);
    SimpleMeshData& w = l.small(c, NySkin::Wood);
    {
        // The tower: a deck at 1.6 up eight steps, a slide, a pole, a pointed roof.
        const Vec3 t = c + Vec3(-5.4f, 0, 3.4f);
        const float D = 1.6f;
        box(w, t + kUp * (D - .05f), Vec3(1.2f, .05f, 1.2f), kOak);
        l.d.solid(t + kUp * (D - .15f), Vec3(1.2f, .15f, 1.2f), Surface::Wood);
        for (float x : { -1.15f, 1.15f }) for (float z : { -1.15f, 1.15f }) { rod(m, t + Vec3(x, 0, z), t + Vec3(x, 3.6f, z), .06f, .06f, blue, 8); l.d.solid(t + Vec3(x, 1.8f, z), Vec3(.07f, 1.8f, .07f), Surface::Metal); }
        for (int i = 0; i < 4; ++i) {
            const Vec3 a = heading(HALF_PI * (float)i + .785f) * 1.9f + kUp * 3.5f, b = heading(HALF_PI * (float)(i + 1) + .785f) * 1.9f + kUp * 3.5f;
            tri(m, a + b, t + a, t + b, t + kUp * 4.7f, i & 1 ? red : yellow);
            tri(m, -kUp, t + a - kUp * .03f, t + b - kUp * .03f, t + kUp * 4.6f, yellow * .7f);
        }
        stairs(l.d, w, t + Vec3(-1.2f - 2.6f, 0, 0), Vec3(1, 0, 0), 1.3f, D, 2.6f, 8, kOak * .9f, 0, Surface::Wood);
        for (float z : { -.7f, .7f }) railing(m, t + Vec3(-3.8f, 0, z), t + Vec3(-1.2f, D, z), .9f, .9f, red, 2);
        rail(l.d, m, t + Vec3(-1.15f, D, 1.15f), t + Vec3(1.15f, D, 1.15f), red, .3f, 1);
        // The chute, down to the east.
        const Vec3 a = t + Vec3(1.2f, D, 0), b = t + Vec3(4.0f, .45f, 0), e = t + Vec3(4.9f, .38f, 0);
        for (int i = 0; i < 2; ++i) {
            const Vec3 p = i ? b : a, q = i ? e : b;
            for (float s : { 1.0f, -1.0f }) facing(m, kUp * s, p + Vec3(0, .012f * s, -.3f), p + Vec3(0, .012f * s, .3f), q + Vec3(0, .012f * s, .3f), q + Vec3(0, .012f * s, -.3f), yellow);
            for (float z : { -.32f, .32f }) block(m, (p + q) * .5f + Vec3(0, .10f, z), (q - p) * .5f, kUp * .10f, Vec3(0, 0, .02f), red);
        }
        rod(m, b - kUp * .45f, b, .04f, .04f, blue, 6);
        l.d.solid(t + Vec3(3.2f, .5f, 0), Vec3(1.6f, .5f, .32f), Surface::Metal);
        rod(m, t + Vec3(.3f, 0, -1.75f), t + Vec3(.3f, 3.3f, -1.75f), .03f, .03f, yellow, 8);
        beam(m, t + Vec3(.3f, 3.3f, -1.75f), t + Vec3(.3f, 3.3f, -1.15f), .03f, yellow);
    }
    {
        // The swings' frame; the seats are the mover's.
        const Vec3 s(kSwingX, 0, kSwingZ);
        rod(m, s + Vec3(-3.4f, 2.45f, 0), s + Vec3(3.4f, 2.45f, 0), .06f, .06f, red, 8);
        for (float x : { -3.4f, 0.0f, 3.4f }) for (float z : { -1.1f, 1.1f }) rod(m, s + Vec3(x, 0, z), s + Vec3(x, 2.45f, 0), .05f, .05f, red, 8);
        for (float x : { -3.4f, 0.0f, 3.4f }) l.d.solid(s + Vec3(x, .8f, 0), Vec3(.08f, .8f, 1.0f), Surface::Metal);
        box(l.of(c, NySkin::Pavement), s + kUp * .05f, Vec3(4.0f, .022f, 2.0f), Vec3(.40f, .34f, .24f));
    }
    {
        // A dome of bars to climb.
        const Vec3 o = c + Vec3(6.2f, 0, -3.6f);
        const float r = 2.3f;
        auto at = [&](int j, float i) { const float t = HALF_PI * (float)j / 4, a = TWO_PI * (i + .5f * (float)(j & 1)) / 10; return o + Vec3(std::sin(a) * std::cos(t), .92f * std::sin(t), std::cos(a) * std::cos(t)) * r; };
        for (int j = 0; j < 4; ++j) for (int i = 0; i < 10; ++i) {
            const Vec3 p = at(j, (float)i), q = j == 3 ? o + kUp * (.92f * r) : at(j + 1, (float)i), e = j == 3 ? q : at(j + 1, (float)i + ((j & 1) ? 1.0f : -1.0f));
            rod(m, p, at(j, (float)i + 1), .025f, .025f, blue, 5);
            rod(m, p, q, .025f, .025f, yellow, 5);
            if (j < 3) rod(m, p, e, .025f, .025f, red, 5);
        }
        l.d.solid(o + kUp * .8f, Vec3(1.5f, .8f, 1.5f), Surface::Metal);
    }
    {
        // Sand, with a bucket and a castle; a seesaw; two horses on springs.
        const Vec3 o = c + Vec3(-5.6f, 0, -4.2f);
        box(l.of(c, NySkin::Pavement), o + kUp * .12f, Vec3(2.6f, .09f, 1.9f), Vec3(.60f, .49f, .32f));
        for (float s : { -1.0f, 1.0f }) { box(w, o + Vec3(0, .15f, s * 2.0f), Vec3(2.8f, .15f, .14f), kOak); box(w, o + Vec3(s * 2.7f, .15f, 0), Vec3(.14f, .15f, 1.9f), kOak); }
        for (int i = 0; i < 4; ++i) lathe(l.small(c, NySkin::Pavement), o + Vec3(.6f + .32f * (float)(i & 1), .20f, .3f + .32f * (float)(i / 2)), { { .15f, 0 }, { .11f, .26f }, { 0, .26f } }, Vec3(.56f, .45f, .28f), 9);
        lathe(m, o + Vec3(-.5f, .21f, -.4f), { { .08f, 0 }, { .12f, .22f }, { .10f, .22f }, { .07f, .03f }, { 0, .03f } }, red, 10);
        const Vec3 b = c + Vec3(.2f, 0, -3.4f), tilt(0, .32f, 1.75f);
        block(w, b + kUp * .52f, tilt, Vec3(.14f, 0, 0), normalize(cross(tilt, Vec3(1, 0, 0))) * .03f, blue);
        block(m, b + kUp * .25f, Vec3(.10f, 0, 0), kUp * .25f, Vec3(0, 0, .18f), red);
        for (float s : { -1.0f, 1.0f }) { const Vec3 e = b + kUp * .55f + tilt * (s * .74f); beam(m, e, e + kUp * .34f, .018f, yellow); beam(m, e + Vec3(-.17f, .34f, 0), e + Vec3(.17f, .34f, 0), .018f, yellow); }
        l.d.solid(b + kUp * .35f, Vec3(.16f, .35f, 1.7f), Surface::Wood);
        for (int i = 0; i < 2; ++i) {
            const Vec3 s = c + Vec3(2.0f + 1.8f * (float)i, 0, 1.0f);
            for (int k = 0; k < 14; ++k) { const float a = .9f * (float)k; beam(m, s + Vec3(std::sin(a) * .1f, .03f * (float)k, std::cos(a) * .1f), s + Vec3(std::sin(a + .9f) * .1f, .03f * (float)(k + 1), std::cos(a + .9f) * .1f), .015f, kIron); }
            append(l.fine.at(c), horse(i ? blue * 1.4f : red * 1.2f, kWhite, yellow, true), pose(s + kUp * .20f, PI, 0, 0, .52f));
            l.d.solid(s + kUp * .45f, Vec3(.2f, .45f, .45f), Surface::Wood);
        }
    }
    for (float x : { -3.0f, 1.5f, 6.0f }) bench(l.d, l.fine.at(c), c + Vec3(x, 0, -7.2f), 0, kOak, kIron);
}

void buildCourt(Lawn& l) {
    const Vec3 c = kCourt;
    const float hx = 12.5f, hz = 7.0f, high = 3.6f;
    NyPart& p = l.big.at(c);
    l.paving(c, hx, hz, Vec3(.13f, .24f, .20f));
    l.paving(c, hx - 1.2f, hz - 1.0f, Vec3(.32f, .13f, .10f), .057f);
    SimpleMeshData& lines = p.of(NySkin::Plaster);
    const Vec3 white(.62f, .62f, .58f);
    auto line = [&](float x0, float z0, float x1, float z1) {
        const Vec3 a = c + Vec3(x0, .069f, z0), b = c + Vec3(x1, .069f, z1), u = normalizeSafe(b - a, Vec3(1, 0, 0)), s = cross(kUp, u) * .025f;
        facing(lines, kUp, a - s, b - s, b + s, a + s, white);
    };
    auto round_ = [&](float x, float z, float r, float from, float to, int n) {
        for (int i = 0; i < n; ++i) { const float a = lerpf(from, to, (float)i / n), b = lerpf(from, to, (float)(i + 1) / n); line(x + r * std::sin(a), z + r * std::cos(a), x + r * std::sin(b), z + r * std::cos(b)); }
    };
    const float X = hx - 1.25f, Z = hz - 1.05f;
    line(-X, -Z, X, -Z); line(-X, Z, X, Z); line(-X, -Z, -X, Z); line(X, -Z, X, Z); line(0, -Z, 0, Z);
    round_(0, 0, 1.6f, 0, TWO_PI, 24);
    for (float s : { -1.0f, 1.0f }) {
        line(s * X, -2.1f, s * (X - 4.8f), -2.1f); line(s * X, 2.1f, s * (X - 4.8f), 2.1f); line(s * (X - 4.8f), -2.1f, s * (X - 4.8f), 2.1f);
        round_(s * (X - 4.8f), 0, 1.6f, s > 0 ? PI : 0, s > 0 ? TWO_PI : PI, 14);
        round_(s * (X - 1.2f), 0, 5.4f, s > 0 ? PI : 0, s > 0 ? TWO_PI : PI, 22);
        // The basket: a gooseneck, a fan board, a ring with its chain net.
        const Vec3 b = c + Vec3(s * (X + .55f), 0, 0), face = c + Vec3(s * (X - .95f), 3.4f, 0), ring = c + Vec3(s * (X - 1.3f), 3.05f, 0);
        SimpleMeshData& m = p.of(NySkin::Metal);
        rod(m, b, b + kUp * 2.6f, .09f, .08f, kIron * 2, 10);
        rod(m, b + kUp * 2.6f, face + Vec3(s * .05f, 0, 0), .08f, .06f, kIron * 2, 10);
        block(m, face, Vec3(.02f, 0, 0), kUp * .5f, Vec3(0, 0, .85f), white);
        for (float y : { -.18f, .22f }) block(m, face + Vec3(-s * .025f, y, 0), Vec3(.004f, 0, 0), kUp * .02f, Vec3(0, 0, .29f), Vec3(.5f, .08f, .05f));
        for (float z : { -.29f, .29f }) block(m, face + Vec3(-s * .025f, .02f, z), Vec3(.004f, 0, 0), kUp * .22f, Vec3(0, 0, .02f), Vec3(.5f, .08f, .05f));
        for (int i = 0; i < 12; ++i) {
            auto at = [&](int k, float r, float y) { const float a = TWO_PI * (float)k / 12; return ring + Vec3(std::sin(a) * r, y, std::cos(a) * r); };
            beam(m, at(i, .23f, 0), at(i + 1, .23f, 0), .010f, Vec3(.60f, .20f, .04f));
            beam(m, at(i, .23f, 0), at(i + 1, .13f, -.42f), .005f, white * .7f);
            beam(m, at(i + 1, .23f, 0), at(i, .13f, -.42f), .005f, white * .7f);
        }
        l.d.solid(b + kUp * 1.4f, Vec3(.10f, 1.4f, .10f), Surface::Metal);
    }
    // Chain link: posts, three rails and a diamond mesh wide enough to see through. Gates at both ends' corners.
    SimpleMeshData& f = l.small(c, NySkin::Metal);
    auto fence = [&](const Vec3& a, const Vec3& b) {
        const float len = length(b - a);
        const int n = std::max(1, (int)std::lround(len / 2.6f));
        for (int i = 0; i <= n; ++i) { const Vec3 q = lerp(a, b, (float)i / (float)n); rod(f, q, q + kUp * high, .035f, .035f, kGreen, 6); }
        for (float y : { .08f, .5f * high, high }) beam(f, a + kUp * y, b + kUp * y, .02f, kGreen);
        const Vec3 u = (b - a) * (1 / len);
        const float cell = .42f;
        for (float t = -high; t < len; t += cell)
            for (int k = 0; k < 2; ++k) {                              // wires both ways, clipped to the panel
                const float t0 = std::max(t, 0.0f), t1 = std::min(t + high, len);
                if (t1 - t0 < .1f) continue;
                const float y0 = t0 - t, y1 = t1 - t;
                beam(f, a + u * t0 + kUp * (k ? high - y0 : y0), a + u * t1 + kUp * (k ? high - y1 : y1), .005f, kIron * 2.4f);
            }
        l.d.solid((a + b) * .5f + kUp * (.5f * high), Vec3(.5f * std::fabs(b.x - a.x) + .05f, .5f * high, .5f * std::fabs(b.z - a.z) + .05f), Surface::Metal);
    };
    const Vec3 q00 = c + Vec3(-hx, 0, -hz), q10 = c + Vec3(hx, 0, -hz), q11 = c + Vec3(hx, 0, hz), q01 = c + Vec3(-hx, 0, hz);
    fence(q00, q10); fence(q01, q11);
    fence(q00 + Vec3(0, 0, 2.2f), q01); fence(q10, q11 - Vec3(0, 0, 2.2f));
    for (float x : { -5.0f, 5.0f }) bench(l.d, l.fine.at(c), c + Vec3(x, 0, hz - .55f), PI, kOak, kIron);
    lampPost(l.d, p, c + Vec3(-hx - .7f, 0, hz - 1), 5.2f, kIron, Vec3(.95f, .92f, .80f), 260);
    lampPost(l.d, p, c + Vec3(hx + .7f, 0, -hz + 1), 5.2f, kIron, Vec3(.95f, .92f, .80f), 260);
    ball(f, c + Vec3(3.2f, .19f, -2.4f), Vec3(.12f, .12f, .12f), Vec3(.52f, .20f, .05f), 6, 10);
}

void buildChess(Lawn& l) {
    const Vec3 c = kChess;
    l.paving(c + Vec3(-1.4f, 0, 0), 5.6f, 5.2f, Vec3(.46f, .43f, .38f));
    SimpleMeshData& st = l.small(c, NySkin::Stone);
    SimpleMeshData& top = l.small(c, NySkin::Plaster);
    for (int i = 0; i < 6; ++i) {
        const Vec3 t = c + Vec3(-2.9f + 3.4f * (float)(i % 3), 0, i / 3 ? 2.3f : -2.3f);
        lathe(st, t, { { .30f, 0 }, { .14f, .08f }, { .12f, .60f }, { .26f, .68f } }, kStone * .8f, 10);
        box(st, t + kUp * .72f, Vec3(.46f, .04f, .46f), kStone);
        for (int a = 0; a < 8; ++a) for (int b = 0; b < 8; ++b) {
            const Vec3 q = t + Vec3(-.35f + .1f * (float)a, .772f, -.35f + .1f * (float)b);
            facing(top, kUp, q + Vec3(-.05f, 0, -.05f), q + Vec3(.05f, 0, -.05f), q + Vec3(.05f, 0, .05f), q + Vec3(-.05f, 0, .05f), (a + b) & 1 ? Vec3(.62f, .58f, .48f) : Vec3(.07f, .06f, .05f));
            if (i % 2 == 0 && rnd(l.rng) < ((b < 2 || b > 5) ? .75f : .13f))
                lathe(top, q, { { .030f, 0 }, { .014f, .03f }, { .014f, .06f }, { .022f, .075f }, { 0, .10f } }, b < 4 ? Vec3(.60f, .55f, .44f) : Vec3(.09f, .05f, .04f), 6);
        }
        l.d.solid(t + kUp * .38f, Vec3(.46f, .38f, .46f));
        for (float s : { -.95f, .95f }) {
            lathe(st, t + Vec3(0, 0, s), { { .20f, 0 }, { .15f, .08f }, { .15f, .36f }, { .23f, .40f }, { .23f, .45f }, { 0, .45f } }, kStone * .85f, 10);
            l.d.solid(t + Vec3(0, .22f, s), Vec3(.2f, .23f, .2f));
        }
    }
    lampPost(l.d, l.big.at(c), c + Vec3(-6.4f, 0, 0), 3.7f, kIron);
}

void buildZoo(Lawn& l) {
    const Vec3 c = kZoo, brick(.44f, .22f, .15f), wire(.12f, .16f, .14f);
    NyPart& p = l.big.at(c);
    SimpleMeshData& st = p.of(NySkin::Stone);
    SimpleMeshData& m = p.of(NySkin::Metal);
    l.paving(c, 12.4f, 10.4f, Vec3(.49f, .44f, .36f));
    // The pool: eight sides of kerb, a rail on them, a rock to lie on in the middle.
    const float r = kSealPool;
    for (int i = 0; i < 8; ++i) {
        auto at = [&](int k, float q, float y) { return c + heading(TWO_PI * ((float)k + .5f) / 8) * q + kUp * y; };
        const Vec3 out = heading(TWO_PI * (float)(i + 1) / 8);
        facing(st, out, at(i, r + .5f, 0), at(i + 1, r + .5f, 0), at(i + 1, r + .5f, .62f), at(i, r + .5f, .62f), kStone);
        facing(st, -out, at(i, r, 0), at(i + 1, r, 0), at(i + 1, r, .62f), at(i, r, .62f), kStone * .7f);
        facing(st, kUp, at(i, r, .62f), at(i + 1, r, .62f), at(i + 1, r + .5f, .62f), at(i, r + .5f, .62f), kStone * 1.12f);
        tri(m, kUp, at(i, r, kSealY), at(i + 1, r, kSealY), c + kUp * kSealY, Vec3(.035f, .095f, .10f));
        railing(m, at(i, r + .25f, .62f), at(i + 1, r + .25f, .62f), .55f, .9f, kIron, 1);
        // Straight sides are one box, slanting ones three.
        const Vec3 a = at(i, r + .25f, 0), b = at(i + 1, r + .25f, 0);
        const int n = std::min(std::fabs(b.x - a.x), std::fabs(b.z - a.z)) < .1f ? 1 : 5;
        for (int k = 0; k < n; ++k) {
            const Vec3 e = lerp(a, b, (float)k / (float)n), f = lerp(a, b, (float)(k + 1) / (float)n);
            l.d.solid((e + f) * .5f + kUp * .6f, Vec3(.5f * std::fabs(f.x - e.x) + .15f, .6f, .5f * std::fabs(f.z - e.z) + .15f));
        }
    }
    crag(st, c + kUp * .1f, Vec3(1.9f, .95f, 1.5f), 901u, kSchist);
    crag(st, c + Vec3(1.3f, .1f, .9f), Vec3(1.0f, .6f, .9f), 902u, kSchist * 1.1f, 9);
    append(p, seaLion(false), pose(c + Vec3(-.1f, .98f, .1f), 2.2f));
    // Along the north: an aviary, an arcade of dens; a pen of goats to the south.
    {
        const Vec3 a = c + Vec3(-8.2f, 0, 7.4f);
        const float R = 2.7f;
        SimpleMeshData& f = l.small(a, NySkin::Metal);
        lathe(st, a, { { R + .15f, 0 }, { R + .15f, .4f }, { R - .1f, .4f } }, kStone, 16);
        for (int i = 0; i < 16; ++i) {
            const Vec3 u = heading(TWO_PI * (float)i / 16), v = heading(TWO_PI * (float)(i + 1) / 16);
            beam(f, a + u * R + kUp * .4f, a + u * R + kUp * 3.0f, i % 4 ? .012f : .035f, wire);
            Vec3 p0 = a + u * R + kUp * 3.0f, q0 = a + v * R + kUp * 3.0f;
            for (int k = 1; k <= 5; ++k) {
                const float t = HALF_PI * (float)k / 5;
                const Vec3 p1 = a + u * (R * std::cos(t)) + kUp * (3.0f + 1.7f * std::sin(t)), q1 = a + v * (R * std::cos(t)) + kUp * (3.0f + 1.7f * std::sin(t));
                beam(f, p0, p1, i % 4 ? .012f : .03f, wire);
                beam(f, p0, q0, .012f, wire);
                p0 = p1; q0 = q1;
            }
            for (float y : { 1.0f, 1.7f, 2.4f }) beam(f, a + u * R + kUp * y, a + v * R + kUp * y, .012f, wire);
        }
        lathe(m, a + kUp * 4.65f, { { .18f, 0 }, { .06f, .2f }, { .12f, .4f }, { 0, .7f } }, kGilt, 8);
        rod(l.small(a, NySkin::Wood), a, a + Vec3(.2f, 2.9f, .1f), .12f, .07f, kOak * .7f, 7);
        for (int i = 0; i < 6; ++i) {                                  // branches, a parrot on each
            const Vec3 b = a + Vec3(.1f, 1.2f + .3f * (float)i, .05f), e = b + heading(1.9f * (float)i) * 1.3f + kUp * .25f, col = i % 3 == 0 ? Vec3(.55f, .07f, .05f) : i % 3 == 1 ? Vec3(.10f, .38f, .12f) : Vec3(.08f, .24f, .50f);
            rod(l.small(a, NySkin::Wood), b, e, .035f, .02f, kOak * .7f, 5);
            ball(l.small(a, NySkin::Plaster), e + kUp * .13f, Vec3(.06f, .12f, .07f), col, 5, 7);
            ball(l.small(a, NySkin::Plaster), e + kUp * .26f, Vec3(.05f, .05f, .06f), col, 4, 6);
            block(l.small(a, NySkin::Plaster), e - kUp * .08f, Vec3(.025f, 0, 0), kUp * .14f, Vec3(0, 0, .012f), col * .7f);
        }
        l.d.solid(a + kUp * 1.6f, Vec3(R * .92f, 1.6f, R * .72f), Surface::Metal);
        l.d.solid(a + kUp * 1.6f, Vec3(R * .72f, 1.6f, R * .92f), Surface::Metal);
    }
    {
        const Vec3 a = c + Vec3(4.6f, 0, 8.6f);
        const float hx = 7.4f, hz = 1.7f, high = 3.2f;
        wall(l.d, p.of(NySkin::Brick), a + Vec3(-hx, 0, -hz), Vec3(1, 0, 0), 2 * hx, high, .4f, { { .9f, 4.3f, .3f, 2.5f }, { 5.7f, 9.1f, .3f, 2.5f }, { 10.5f, 13.9f, .3f, 2.5f } }, brick, Surface::Stone);
        box(p.of(NySkin::Brick), a + Vec3(0, .5f * high, hz), Vec3(hx, .5f * high, .2f), brick);
        for (float x : { -hx, -2.4f, 2.4f, hx }) box(p.of(NySkin::Brick), a + Vec3(x + (x < -7 ? .2f : x > 7 ? -.2f : 0), .5f * high, 0), Vec3(.2f, .5f * high, hz - .2f), brick * .8f);
        box(st, a + kUp * (high + .12f), Vec3(hx + .4f, .12f, hz + .5f), kStone);
        for (float s : { -1.0f, 1.0f }) facing(m, Vec3(0, 1, s), a + Vec3(-hx - .5f, high + .22f, s * (hz + .6f)), a + Vec3(hx + .5f, high + .22f, s * (hz + .6f)), a + Vec3(hx + .1f, high + 1.5f, 0), a + Vec3(-hx - .1f, high + 1.5f, 0), Vec3(.20f, .33f, .28f));
        for (float s : { -1.0f, 1.0f }) tri(m, Vec3(s, 0, 0), a + Vec3(s * (hx + .4f), high + .22f, -hz - .6f), a + Vec3(s * (hx + .4f), high + .22f, hz + .6f), a + Vec3(s * (hx + .1f), high + 1.5f, 0), brick);
        l.d.solid(a + Vec3(0, .5f * high, .2f), Vec3(hx, .5f * high, hz - .1f));
        const char* const name[3] = { "BEARS", "WOLVES", "OTTERS" };
        for (int i = 0; i < 3; ++i) {
            const Vec3 o = a + Vec3(-4.8f + 4.8f * (float)i, 0, -hz);
            for (int k = 0; k < 15; ++k) rod(m, o + Vec3(-1.6f + .229f * (float)k, .3f, 0), o + Vec3(-1.6f + .229f * (float)k, 2.5f, 0), .016f, .016f, kIron, 5);
            box(p.of(NySkin::Pavement), o + Vec3(0, .15f, 1.6f), Vec3(2.0f, .15f, 1.4f), Vec3(.40f, .34f, .24f));
            text(m, o + Vec3(0, 2.68f, -.215f), Vec3(0, 0, -1), .30f, name[i], kGilt);
            // Whoever lives there, asleep at the back.
            const Vec3 coat = i == 0 ? Vec3(.12f, .07f, .04f) : i == 1 ? Vec3(.26f, .25f, .24f) : Vec3(.15f, .09f, .05f), q = o + Vec3(.4f - .5f * (float)i, .30f, 1.5f);
            const float s = i == 0 ? 1.0f : i == 1 ? .62f : .42f;
            SimpleMeshData& f = l.small(o, NySkin::Plaster);
            ball(f, q + kUp * (.36f * s), Vec3(.85f, .40f, .50f) * s, coat, 6, 10);
            ball(f, q + Vec3(.82f, .26f, -.15f) * s, Vec3(.30f, .23f, .25f) * s, coat, 5, 8);
            rod(f, q + Vec3(1.0f, .22f, -.2f) * s, q + Vec3(1.26f, .16f, -.28f) * s, .13f * s, .07f * s, coat * 1.4f, 7);
            for (float e : { -.17f, .10f }) ball(f, q + Vec3(.74f, .50f, e) * s, Vec3(.06f, .09f, .06f) * s, coat, 3, 5);
        }
    }
    {
        // The pen, split rails and three goats, one of them up on a barrel.
        const Vec3 a = c + Vec3(6.6f, 0, -8.1f);
        for (float s : { -1.0f, 1.0f }) { rail(l.d, l.small(a, NySkin::Wood), a + Vec3(-4.2f, 0, s * 1.8f), a + Vec3(4.2f, 0, s * 1.8f), kOak, 1.4f, 3); rail(l.d, l.small(a, NySkin::Wood), a + Vec3(s * 4.2f, 0, -1.8f), a + Vec3(s * 4.2f, 0, 1.8f), kOak, 1.2f, 3); }
        l.paving(a, 4.1f, 1.7f, Vec3(.34f, .27f, .16f), .058f);
        lathe(l.small(a, NySkin::Wood), a + Vec3(2.0f, 0, .3f), { { .28f, 0 }, { .34f, .35f }, { .28f, .7f }, { 0, .7f } }, kOak * .8f, 10);
        for (int i = 0; i < 3; ++i) {
            NyPart g;
            SimpleMeshData& f = g.of(NySkin::Plaster);
            const Vec3 coat = i == 1 ? Vec3(.16f, .11f, .08f) : Vec3(.58f, .54f, .46f);
            ball(f, Vec3(0, .52f, 0), Vec3(.16f, .18f, .34f), coat, 6, 9);
            rod(f, Vec3(0, .58f, .26f), Vec3(0, .80f, .42f), .09f, .06f, coat, 7);
            rod(f, Vec3(0, .82f, .40f), Vec3(0, .72f, .60f), .065f, .035f, coat, 7);
            for (float s : { -1.0f, 1.0f }) {
                for (float z : { -.22f, .22f }) rod(f, Vec3(s * .09f, 0, z), Vec3(s * .09f, .45f, z), .025f, .045f, coat, 6);
                rod(f, Vec3(s * .03f, .87f, .40f), Vec3(s * .07f, 1.04f, .28f), .018f, .006f, Vec3(.30f, .26f, .20f), 5);
                block(f, Vec3(s * .10f, .82f, .40f), Vec3(.05f, -.01f, 0), kUp * .008f, Vec3(0, 0, .025f), coat * .8f);
            }
            append(l.fine.at(a), g, pose(a + Vec3(-2.4f + 2.2f * (float)i, i == 2 ? .70f : .06f, .5f * (float)(1 - i) * (i == 2 ? -.6f : 1.0f)), 1.1f + 2.1f * (float)i, 0, 0, i == 2 ? .7f : 1.0f));
        }
    }
    box(m, c + Vec3(12.5f, 2.95f, 0), Vec3(.02f, .31f, 2.3f), kGreen);
    text(l.small(c, NySkin::GoldLeaf), c + Vec3(12.55f, 2.7f, 0), Vec3(1, 0, 0), .5f, "MENAGERIE", kGilt, .03f);
    for (float s : { -1.0f, 1.0f }) { const Vec3 g = c + Vec3(12.5f, 0, s * 2.6f); box(p.of(NySkin::Brick), g + kUp * 1.5f, Vec3(.35f, 1.5f, .35f), brick); box(st, g + kUp * 3.05f, Vec3(.45f, .07f, .45f), kStone); ball(st, g + kUp * 3.35f, Vec3(.25f, .25f, .25f), kStone, 6, 10); l.d.solid(g + kUp * 1.5f, Vec3(.35f, 1.5f, .35f)); }
    for (float y : { 2.62f, 3.28f }) beam(m, c + Vec3(12.5f, y, -2.3f), c + Vec3(12.5f, y, 2.3f), .03f, kIron);
    for (float s : { -4.0f, 4.0f }) bench(l.d, l.fine.at(c), c + Vec3(10.9f, 0, s), -HALF_PI, kOak, kIron);
}

void buildStatues(Lawn& l) {
    const Vec3 c = l.c;
    auto plinth = [&](const Vec3& at, const Vec3& h, const char* name, const Vec3& out) {
        SimpleMeshData& s = l.of(at, NySkin::Stone);
        box(s, at + kUp * .12f, Vec3(h.x + .35f, .12f, h.z + .35f), kStone * .85f);
        box(s, at + kUp * .32f, Vec3(h.x + .18f, .10f, h.z + .18f), kStone * .95f);
        box(s, at + kUp * (.40f + h.y), h, kStone);
        box(s, at + kUp * (.46f + 2 * h.y), Vec3(h.x + .12f, .08f, h.z + .12f), kStone * 1.08f);
        l.d.solid(at + kUp * (.27f + h.y), Vec3(h.x + .18f, .27f + h.y, h.z + .18f));
        const float w = std::fabs(out.x) * h.x + std::fabs(out.z) * h.z;
        text(l.small(at, NySkin::Bronze), at + out * (w + .012f) + kUp * (.30f + h.y), out, std::min(.15f, 1.8f * w / ((float)std::strlen(name) * .95f)), name, kBronze * 1.5f);
        return at + kUp * (.54f + 2 * h.y);
    };
    struct Figure { float x, z; int stance; float yaw; const char* name; };
    const Figure four[4] = { { -14.5f, -14.5f, 0, 0.785f, "THE POET" }, { 14.5f, -14.5f, 1, -.785f, "LIBERTY OF THE PRESS" }, { -14.5f, 14.5f, 1, 2.356f, "THE LAMPLIGHTER" }, { 14.5f, 14.5f, 0, -2.356f, "THE ENGINEER" } };
    for (const Figure& f : four) {
        const Vec3 at = c + Vec3(f.x, 0, f.z), top = plinth(at, Vec3(.62f, .75f, .62f), f.name, Vec3(0, 0, f.z < 0 ? 1.0f : -1.0f));
        append(l.big.at(at), person(kBronze, f.stance), pose(top, f.yaw, 0, 0, 1.25f));
    }
    {
        // The general, facing the south gate from the middle of a round bed.
        const Vec3 at = l.settle(c + Vec3(13, 0, -112), 3.6f);
        l.keep.push_back({ at.x - 3, at.z - 3, at.x + 3, at.z + 3 });
        const Vec3 top = plinth(at, Vec3(.85f, 1.0f, 1.6f), "GENERAL AMOS HALE", Vec3(-1, 0, 0));
        append(l.big.at(at), horse(kBronze, kBronze * .8f, kBronze * .7f, true), pose(top - kUp * .08f, PI, 0, 0, 1.45f));
        append(l.big.at(at), person(kBronze, 2), pose(top + Vec3(0, .42f, .05f), PI, 0, 0, 1.35f));
        for (int i = 0; i < 14; ++i) {
            const Vec3 o = at + heading(TWO_PI * (float)i / 14) * 2.7f;
            ball(l.small(o, NySkin::Grass), o + kUp * .12f, Vec3(.55f, .28f, .55f), kLeaf * .8f, 4, 7);
            for (int k = 0; k < 4; ++k) ball(l.small(o, NySkin::Plaster), o + heading(1.6f * (float)k) * .3f + kUp * .36f, Vec3(.07f, .06f, .07f), i & 1 ? Vec3(.62f, .10f, .10f) : Vec3(.66f, .62f, .52f), 3, 5);
        }
    }
    {
        // An obelisk by the north walk, and a bronze dog with a rubbed nose near the playground.
        const Vec3 at = l.settle(c + Vec3(-12, 0, 74), 2.6f), top = plinth(at, Vec3(1.0f, .55f, 1.0f), "1811", Vec3(1, 0, 0));
        l.keep.push_back({ at.x - 2, at.z - 2, at.x + 2, at.z + 2 });
        const Vec3 pink(.48f, .36f, .31f);
        SimpleMeshData& s = l.of(at, NySkin::Stone);
        for (int i = 0; i < 4; ++i) {
            const Vec3 o = heading(HALF_PI * (float)i), r = cross(kUp, o);
            facing(s, o, top + o * .72f - r * .72f, top + o * .72f + r * .72f, top + o * .45f + r * .45f + kUp * 9, top + o * .45f - r * .45f + kUp * 9, pink);
            tri(s, o + kUp * .5f, top + o * .45f - r * .45f + kUp * 9, top + o * .45f + r * .45f + kUp * 9, top + kUp * 9.9f, kGilt);
            for (int k = 0; k < 9; ++k) block(s, top + o * (.715f - .03f * (.8f + .9f * (float)k)) + kUp * (.8f + .9f * (float)k), r * (.12f + .1f * (float)(k * 7 % 3)), kUp * (.10f + .06f * (float)(k % 2)), o * .012f, pink * .6f);
        }
        l.d.solid(top + kUp * 4.5f, Vec3(.6f, 4.5f, .6f));
        const Vec3 dog = l.settle(kPlay + Vec3(-15, 0, 5), 1.8f), up = plinth(dog, Vec3(.42f, .22f, .7f), "BISCUIT", Vec3(1, 0, 0));
        l.keep.push_back({ dog.x - 1, dog.z - 1.3f, dog.x + 1, dog.z + 1.3f });
        SimpleMeshData& m = l.small(dog, NySkin::Metal);
        ball(m, up + Vec3(0, .34f, -.10f), Vec3(.17f, .22f, .32f), kBronze, 6, 9);
        rod(m, up + Vec3(0, .42f, .12f), up + Vec3(0, .72f, .24f), .14f, .10f, kBronze, 8);
        ball(m, up + Vec3(0, .80f, .28f), Vec3(.12f, .12f, .14f), kBronze, 6, 9);
        rod(m, up + Vec3(0, .77f, .34f), up + Vec3(0, .75f, .50f), .065f, .045f, kBronze, 7);
        ball(m, up + Vec3(0, .765f, .51f), Vec3(.03f, .025f, .02f), kGilt, 3, 6);
        for (float e : { -1.0f, 1.0f }) { rod(m, up + Vec3(e * .09f, 0, .20f), up + Vec3(e * .09f, .42f, .14f), .04f, .06f, kBronze, 7); ball(m, up + Vec3(e * .13f, .10f, -.20f), Vec3(.07f, .11f, .17f), kBronze, 4, 7); block(m, up + Vec3(e * .115f, .82f, .24f), Vec3(.015f, 0, 0), kUp * .09f, Vec3(0, 0, .045f), kBronze * .8f); }
    }
}
}
} // namespace pm
