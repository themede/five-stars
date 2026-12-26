// QueensHigh.cpp - the stone viaduct that takes the far bridge's railway down to the
// edge of the land: a gate tower where the steel ends, some forty arches with open
// spandrels, a parapet with lamps, signals, and the house at the end that swallows trains.
#include "QueensElKit.h"

namespace pm {
namespace queenspart {
namespace rail {
namespace {
constexpr float kBody = 4.9f, kUnder = 1.15f;          // half the width of the arches; from the deck to the top of their walls
constexpr float kPylon0 = 2161.0f, kPylon1 = 2176.0f;
const Vec3 kAshlar(.53f, .50f, .44f), kAshlarDark(.40f, .38f, .34f), kConcretePale(.60f, .58f, .53f), kSoot(.29f, .275f, .25f),
    kCopper(.16f, .40f, .33f);
Vec3 P(float x, float y, float o) { return Vec3(x, y, kHighZ + o); }
float half(float x) { return lerpf(2.3f, 1.65f, saturate((x - kHighX0) / 1000.0f)); }     // of a pier, along the line
float top(float x) { return highY(x) - kUnder; }

// The intrados of a bay's arch by its angle: 0 at the east springing, pi at the west one.
struct Curve {
    float mid, a, rise, spring;
    Vec3 in(float t, float o) const { return P(mid + a * std::cos(t), spring + rise * std::sin(t), o); }
    Vec3 out(float t, float o) const { return P(mid + (a + 1.2f) * std::cos(t), spring + (rise + 1.0f) * std::sin(t), o); }
    float over(float x) const { return spring + (rise + 1.0f) * std::sqrt(std::max(0.0f, 1 - sq((x - mid) / (a + 1.2f)))); }
};
Curve curve(const HighBay& b) {
    const float a = .5f * (b.x1 - b.x0), crown = highY(b.x1) - kUnder - 1.25f, rise = std::min(a, crown - (b.street ? 7.0f : 4.4f));
    return { .5f * (b.x0 + b.x1), a, rise, crown - rise };
}

void arch(Layers& k, const HighBay& b) {
    const Curve c = curve(b);
    SimpleMeshData &m = k.base.at(P(c.mid, 0, 0)).of(NySkin::Stone), &f = k.fine.at(P(c.mid, 0, 0)).of(NySkin::Stone);
    const int n = 20;
    uint32_t r = seedAt(b.x0, 5, 2);
    for (int i = 0; i < n; ++i) {
        const float t = PI * (float)i / (float)n, e = PI * (float)(i + 1) / (float)n, q = .5f * (t + e);
        const Vec3 up(std::cos(q), std::sin(q), 0), tint = kAshlar * pick(r, .90f, 1.08f);
        facing(m, -up, c.in(t, -kBody), c.in(e, -kBody), c.in(e, kBody), c.in(t, kBody), kSoot * pick(r, .92f, 1.1f));
        facing(m, up, c.out(t, -kBody), c.out(e, -kBody), c.out(e, kBody), c.out(t, kBody), kAshlarDark);
        for (float s : { -1.0f, 1.0f }) {
            facing(m, Z * s, c.in(t, s * kBody), c.in(e, s * kBody), c.out(e, s * kBody), c.out(t, s * kBody), tint);
            // Every other stone of the ring stands out a hand's breadth; the key more, and lower.
            for (int j = 0; j < 2; ++j) {
                const float t0 = lerpf(t, e, .5f * (float)j + .02f), t1 = lerpf(t, e, .5f * (float)j + .25f), o = s * kBody, d = s * (kBody + .09f);
                facing(f, Z * s, c.in(t0, d), c.in(t1, d), c.out(t1, d), c.out(t0, d), tint * 1.08f);
                facing(f, -up, c.in(t0, o), c.in(t1, o), c.in(t1, d), c.in(t0, d), kSoot);
                for (float g : { t0, t1 }) facing(f, Vec3(-std::sin(g), std::cos(g), 0) * (g == t0 ? -1.0f : 1.0f), c.in(g, o), c.out(g, o),
                    c.out(g, d), c.in(g, d), tint * .85f);
            }
        }
    }
    const float y = c.spring + c.rise;
    for (float s : { -1.0f, 1.0f }) block(m, P(c.mid, y + .55f, s * (kBody + .12f)), X * .55f, Y * .85f, Z * .22f, kConcretePale);
    // ---- open spandrels: walls across on the back of the arch, small arches between them up to the deck ----
    const int bays = std::max(4, (int)std::lround((b.x1 - b.x0) / 3.7f));
    const float w = (b.x1 - b.x0) / (float)bays, thick = .42f;
    for (int i = 0; i < bays; ++i) {
        const float xa = b.x0 + w * (float)i, xb = xa + w, l = i ? xa + thick : xa, e = i + 1 < bays ? xb - thick : xb, R = .5f * (e - l),
            mid = .5f * (l + e);
        const float low = std::max(c.over(l), c.over(e)), crown = top(e) - .34f, spring = crown - R;
        const bool open = spring - low > .35f;
        if (i) {                                   // the wall at xa
            const float foot = c.over(xa) - .3f, head = top(xa);
            if (head - foot > .5f) {
                for (float s : { -1.0f, 1.0f }) {
                    facing(m, X * s, P(xa + s * thick, foot, -kBody), P(xa + s * thick, foot, kBody), P(xa + s * thick, head, kBody),
                        P(xa + s * thick, head, -kBody), kAshlarDark * 1.1f);
                    facing(m, Z * s, P(xa - thick, foot, s * kBody), P(xa + thick, foot, s * kBody), P(xa + thick, head, s * kBody),
                        P(xa - thick, head, s * kBody), kConcretePale * .95f);
                }
                if (open) for (float s : { -1.0f, 1.0f }) block(f, P(xa, spring, s * (kBody - .3f)), X * (thick + .10f), Y * .14f, Z * .42f,
                    kConcretePale);
            }
        }
        if (!open) {
            for (float s : { -1.0f, 1.0f })
                for (int j = 0; j < 3; ++j) {
                    const float p = lerpf(l, e, (float)j / 3), q = lerpf(l, e, (float)(j + 1) / 3);
                    facing(m, Z * s, P(p, c.over(p) - .05f, s * (kBody - .03f)), P(q, c.over(q) - .05f, s * (kBody - .03f)),
                        P(q, top(q), s * (kBody - .03f)), P(p, top(p), s * (kBody - .03f)), kConcretePale * .92f);
                }
            continue;
        }
        const int h = 8;
        for (int j = 0; j < h; ++j) {
            const float t = PI * (float)j / h, u = PI * (float)(j + 1) / h, xt = mid - R * std::cos(t), xu = mid - R * std::cos(u),
                yt = spring + R * std::sin(t), yu = spring + R * std::sin(u);
            for (float s : { -1.0f, 1.0f }) facing(m, Z * s, P(xt, yt, s * kBody), P(xu, yu, s * kBody), P(xu, top(xu), s * kBody),
                P(xt, top(xt), s * kBody), kConcretePale * .95f);
            facing(m, Vec3(mid - .5f * (xt + xu), spring - .5f * (yt + yu), 0), P(xt, yt, -kBody), P(xu, yu, -kBody), P(xu, yu, kBody),
                P(xt, yt, kBody), kSoot * 1.1f);
        }
    }
}

// A pier: plinth, shaft in courses, an impost where the arches spring, and a flat buttress on up to a refuge in the parapet.
void pier(Layers& k, float x, float h, float springL, float springR) {
    const float y = std::min(springL, springR), z = kBody + .22f, up = top(x);
    SimpleMeshData &m = k.base.at(P(x, 0, 0)).of(NySkin::Stone), &f = k.fine.at(P(x, 0, 0)).of(NySkin::Stone);
    box(m, P(x, .7f, 0), Vec3(h + .32f, .7f, z + .32f), kGranite * .9f);
    box(m, P(x, .5f * (1.4f + y), 0), Vec3(h, .5f * (y - 1.4f), z), kAshlar * .92f);
    box(m, P(x, y + .1f, 0), Vec3(h + .22f, .34f, z + .22f), kConcretePale);
    box(m, P(x, .5f * (y + .4f + up), 0), Vec3(h - .02f, .5f * (up - y - .4f), kBody - .01f), kAshlar * .96f);
    for (float s : { -1.0f, 1.0f }) box(m, P(x, .5f * (y + .4f + up), s * (kBody + .1f)), Vec3(h * .62f, .5f * (up - y - .4f), .26f), kAshlar);
    uint32_t r = seedAt(x, 3, 1);
    for (float c = 2.4f; c < y - .8f; c += 1.0f)     // the joints of the courses, which is what tells how big it is
        for (float s : { -1.0f, 1.0f }) {
            slab(f, P(x - h - .012f, c, s * (z + .012f)), P(x + h + .012f, c + .05f, s * (z - .02f)), kAshlarDark * .7f);
            for (int i = 0; i < 3; ++i) { const float a = x + h * pick(r, -.85f, .85f); const float t = std::min(c + 1.0f, y - .3f),
                o = s * (z + .010f); facing(f, Z * s, P(a, c + .05f, o), P(a + .04f, c + .05f, o), P(a + .04f, t, o), P(a, t, o),
                kAshlarDark * .75f); }
        }
    if (y > 16) for (float a = 9.0f; a < y - 4; a += 9.0f) box(m, P(x, a, 0), Vec3(h + .12f, .22f, z + .12f), kConcretePale);
    for (float s : { -1.0f, 1.0f }) {                 // damp from the drains
        const float a = h * .3f * s;
        facing(f, Z * s, P(x + a - .3f, 2.0f, s * (z + .016f)), P(x + a + .3f, 2.0f, s * (z + .016f)), P(x + a + .12f, y - .25f, s * (z + .016f)),
            P(x + a - .12f, y - .25f, s * (z + .016f)), kSoot * .75f);
        rod(f, P(x - s * h * .55f, .1f, s * (z + .10f)), P(x - s * h * .55f, y - .25f, s * (z + .10f)), .07f, .07f, kIron * 1.4f, 7);
    }
    k.out.solid(P(x, .5f * y, 0), Vec3(h, .5f * y, z), Surface::Stone);
    k.out.solid(P(x, .7f, 0), Vec3(h + .32f, .7f, z + .32f), Surface::Stone);
}

void deck(Layers& k, float x0, float x1) {
    // Course by course, along the slope: a corbel table, the cornice, the parapet.
    for (float a = x0; a < x1 - .1f; a += 40.0f) {
        const float e = std::min(a + 40.0f, x1);
        SimpleMeshData& m = k.base.at(P(a, 0, 0)).of(NySkin::Stone);
        auto course = [&](float o, float w, float y0, float y1, const Vec3& col) { bar(m, P(a, highY(a) + .5f * (y0 + y1), o),
            P(e, highY(e) + .5f * (y0 + y1), o), Z * w, Y * (.5f * (y1 - y0)), col); };
        course(0, kBody + .06f, -kUnder - .02f, -.80f, kAshlar);
        course(0, kHighHalf + .28f, -.52f, -.02f, kConcretePale);
        for (float s : { -1.0f, 1.0f }) {
            course(s * (kHighHalf - .06f), .17f, -.02f, .92f, kConcretePale * .94f);
            course(s * (kHighHalf - .06f), .27f, .92f, 1.08f, kConcretePale * 1.05f);
        }
        const Vec3 up = normalize(Vec3(highY(a) - highY(e), e - a, 0));
        facing(m, up, P(a, highY(a), -kHighHalf + .1f), P(e, highY(e), -kHighHalf + .1f), P(e, highY(e), kHighHalf - .1f),
            P(a, highY(a), kHighHalf - .1f), kBallast);
        for (float s : { -1.0f, 1.0f }) {
            Line l{ P(a, highY(a) + .03f, s * kHighTrack), P(e, highY(e) + .03f, s * kHighTrack) };
            rails(k.base.at(P(a, 0, 0)).of(NySkin::Metal), l, kHighRail - .03f);
            ties([&](const Vec3& c) -> SimpleMeshData& { return k.fine.at(c).of(NySkin::Wood); }, l, .8f, 1.3f, .06f, false, seedAt(a, s, 4));
            // Dentils under the cornice, sunk panels in the parapet.
            for (float x = a + .7f; x < e; x += 1.4f) {
                SimpleMeshData& f = k.fine.at(P(x, 0, 0)).of(NySkin::Stone);
                box(f, P(x, highY(x) - .66f, s * (kBody + .24f)), Vec3(.24f, .15f, .22f), kAshlar);
                facing(f, Z * s, P(x - .55f, highY(x - .55f) + .16f, s * (kHighHalf + .125f)), P(x + .55f, highY(x + .55f) + .16f,
                    s * (kHighHalf + .125f)), P(x + .55f, highY(x + .55f) + .76f, s * (kHighHalf + .125f)), P(x - .55f, highY(x - .55f) + .76f,
                    s * (kHighHalf + .125f)), kAshlarDark);
            }
            slabSolid(k.out, P(a, highY(e) - .2f, s * (kHighHalf - .3f)), P(e, highY(a) + 1.08f, s * (kHighHalf + .15f)), Surface::Stone);
        }
    }
    // To stand on: lengths short enough that the slope is a small step.
    for (float a = x0; a < x1 - .1f; a += 14.0f) { const float e = std::min(a + 14.0f, x1); slabSolid(k.out, P(a, highY(e) - 1.0f, -kHighHalf + .3f),
        P(e, highY(.5f * (a + e)) + .03f, kHighHalf - .3f), Surface::Stone); }
}

// A lamp on the parapet: a fluted post with one arm each way, or a single globe.
void deckLamp(Layers& k, float x, float s, bool light) {
    const Vec3 at = P(x, highY(x) + 1.08f, s * (kHighHalf - .06f));
    NyPart& p = k.fine.at(at);
    SimpleMeshData& m = p.of(NySkin::Metal);
    lathe(m, at, { { .16f, 0 }, { .14f, .3f }, { .07f, .5f }, { .055f, 2.9f }, { .10f, 3.0f }, { .03f, 3.35f } }, kCopper * .55f, 8);
    for (float d : { -1.0f, 1.0f }) {
        hoop(m, at + Vec3(d * .30f, 2.72f, 0), X * d, Y, .30f, 0, PI, 6, Z * .02f, .018f, kCopper * .55f);
        ball(p.glow, at + Vec3(d * .60f, 2.56f, 0), Vec3(.17f, .20f, .17f), Vec3(1.0f, .82f, .56f), 6, 9);
    }
    if (light) k.out.lamps.push_back({ at + Vec3(0, 2.4f, -s * .5f), Vec3(1.0f, .80f, .54f), 230.0f, 19.0f, 70.0f, 0.0f });
}

// A latticed bridge over both tracks with two signals each way.
void gantry(Layers& k, float x) {
    const float y = highY(x), h = y + 6.3f;
    SimpleMeshData &m = k.base.at(P(x, 0, 0)).of(NySkin::Metal), &f = k.fine.at(P(x, 0, 0)).of(NySkin::Metal);
    for (float s : { -4.55f, 4.55f }) for (float d : { -.3f, .3f }) bar(m, P(x + d, y, s), P(x + d, h + .7f, s), X * .05f, Z * .05f, kPaintDark);
    for (float d : { -.3f, .3f }) {
        for (float v : { 0.0f, .7f }) bar(m, P(x + d, h + v, -4.55f), P(x + d, h + v, 4.55f), X * .045f, Y * .045f, kPaintDark);
        lacing(f, P(x + d, h + .35f, -4.5f), P(x + d, h + .35f, 4.5f), Y * .35f, 10, .025f, kPaintDark);
    }
    for (float s : { -4.55f, 4.55f }) lacing(f, P(x, y + .2f, s), P(x, h, s), X * .28f, 9, .022f, kPaintDark);
    slab(f, P(x - .28f, h + .02f, -4.4f), P(x + .28f, h + .06f, 4.4f), kPlank * .7f);
    for (float t : { -1.0f, 1.0f }) {
        const Vec3 c = P(x + t * .46f, h + 1.45f, t * kHighTrack);     // eastbound keeps to the south
        block(f, c, X * .10f, Y * .62f, Z * .28f, Vec3(.025f, .025f, .025f));
        bar(f, P(x + t * .40f, h, t * kHighTrack), P(x + t * .40f, h + .9f, t * kHighTrack), X * .05f, Z * .05f, kPaintDark);
        for (int i = 0; i < 3; ++i) {
            const Vec3 l = c + Vec3(t * .11f, .38f - .38f * (float)i, 0);
            rod(i == 2 ? k.fine.at(c).glow : f, l, l + X * (t * .02f), .11f, .11f, i == 2 ? Vec3(.10f, 1.0f, .45f) : Vec3(.06f, .05f, .04f), 10);
        }
    }
}

// Where the steel ends: a gate of two towers over the tracks on a base as wide as the bridge.
void pylon(Layers& k) {
    const float mid = .5f * (kPylon0 + kPylon1), hx = .5f * (kPylon1 - kPylon0), y = kHighY0, W = 14.4f;
    SimpleMeshData &m = k.base.at(P(mid, 0, 0)).of(NySkin::Stone), &f = k.fine.at(P(mid, 0, 0)).of(NySkin::Stone),
        &c = k.base.at(P(mid, 0, 0)).of(NySkin::Metal);
    box(m, P(mid, 1.0f, 0), Vec3(hx + .5f, 1.0f, W + .5f), kGranite * .85f);
    const float shelf = 34.4f;                                         // the trusses' lower chords come to rest here
    box(m, P(mid, .5f * (2 + shelf), 0), Vec3(hx, .5f * (shelf - 2), W), kAshlar * .95f);
    box(m, P(mid, shelf, 0), Vec3(hx + .35f, .45f, W + .35f), kConcretePale);
    box(m, P(mid + 1.2f, .5f * (shelf + .45f + y - .02f), 0), Vec3(hx - 1.2f, .5f * (y - .02f - shelf - .45f), W - .8f), kAshlar * .9f);
    const float t0 = 6.1f, t1 = W - .6f, tz = .5f * (t0 + t1), th = .5f * (t1 - t0), roof = y + 15.0f;
    for (float s : { -1.0f, 1.0f }) {
        box(m, P(mid + 1.2f, .5f * (y + roof), s * tz), Vec3(hx - 1.4f, .5f * (roof - y), th), kAshlar);
        box(m, P(mid + 1.2f, roof + .4f, s * tz), Vec3(hx - .9f, .4f, th + .5f), kConcretePale);
        for (int i = 0; i < 3; ++i) box(m, P(mid + 1.2f, roof + 1.5f + 1.4f * (float)i, s * tz), Vec3((hx - 1.8f) * (1 - .27f * (float)i), .7f,
            th * (1 - .27f * (float)i)), kConcretePale * (.98f - .04f * (float)i));
        lathe(c, P(mid + 1.2f, roof + 5.0f, s * tz), { { 1.6f, 0 }, { 1.5f, .8f }, { .9f, 2.0f }, { .3f, 2.8f }, { .10f, 4.2f }, { 0, 6.4f } },
            kCopper, 12);
        ball(k.base.at(P(mid, 0, 0)).glow, P(mid + 1.2f, roof + 11.6f, s * tz), Vec3(.32f, .34f, .32f), Vec3(1.0f, .72f, .36f), 5, 8);
        // Tall slits on each flank, a round window high up, buttresses at the corners.
        for (float d : { -1.0f, 1.0f }) {
            const float fx = d < 0 ? mid + 1.2f - (hx - 1.4f) : mid + 1.2f + (hx - 1.4f);
            for (float g : { -1.7f, 0.0f, 1.7f }) {
                slab(c, P(fx + d * .02f, y + 2.6f, s * tz + g - .38f), P(fx - d * .1f, y + 8.8f, s * tz + g + .38f), kPane);
                rod(c, P(fx - d * .1f, y + 8.8f, s * tz + g), P(fx + d * .02f, y + 8.8f, s * tz + g), .38f, .38f, kPane, 12);
            }
            hoop(m, P(fx + d * .06f, y + 11.8f, s * tz), Y, Z, 1.15f, 0, TWO_PI, 14, X * .16f, .16f, kConcretePale);
            rod(k.base.at(P(mid, 0, 0)).glow, P(fx - d * .1f, y + 11.8f, s * tz), P(fx + d * .03f, y + 11.8f, s * tz), 1.05f, 1.05f,
                Vec3(.46f, .32f, .14f), 14);
            for (float g : { -1.0f, 1.0f }) box(m, P(fx, y + 6.4f, s * tz + g * (th - .35f)), Vec3(.45f, 6.4f, .45f), kConcretePale);
        }
        k.out.solid(P(mid + 1.2f, .5f * (y + roof), s * tz), Vec3(hx - 1.4f, .5f * (roof - y), th), Surface::Stone);
    }
    // The arch over the tracks and the attic it carries.
    const float spring = y + 6.6f, R = t0, x0 = mid + 1.2f - (hx - 2.2f), x1 = mid + 1.2f + (hx - 2.2f), attic = y + 14.2f;
    for (int i = 0; i < 12; ++i) {
        const float a = PI * (float)i / 12, b = PI * (float)(i + 1) / 12, za = -R * std::cos(a), zb = -R * std::cos(b),
            ya = spring + .9f * R * std::sin(a), yb = spring + .9f * R * std::sin(b);
        facing(m, Vec3(0, -std::sin(.5f * (a + b)), std::cos(.5f * (a + b))), P(x0, ya, za), P(x0, yb, zb), P(x1, yb, zb), P(x1, ya, za), kSoot);
        for (float d : { -1.0f, 1.0f }) { const float x = d < 0 ? x0 : x1; facing(m, X * d, P(x, ya, za), P(x, yb, zb), P(x, attic, zb),
            P(x, attic, za), kAshlar * 1.02f); }
    }
    facing(m, Y, P(x0, attic, -R), P(x1, attic, -R), P(x1, attic, R), P(x0, attic, R), kPitch);
    for (float d : { -1.0f, 1.0f }) {
        const float x = d < 0 ? x0 : x1;
        box(m, P(x, attic, 0), Vec3(.3f, .35f, R), kConcretePale);
        text(c, P(x + d * .05f, y + 13.05f, 0), X * d, .62f, d < 0 ? "MERIDIAN HIGH BRIDGE" : "TO THE ISLAND", kCopper * .7f, .05f);
    }
    // ---- at the foot, towards Gantry Street: bronze doors that stay shut, and who built it ----
    const float w = kPylon0;
    hoop(m, P(w - .10f, 6.2f, 0), Z, Y, 2.9f, 0, PI, 14, X * .30f, .38f, kConcretePale);
    for (float s : { -1.0f, 1.0f }) {
        box(m, P(w - .10f, 3.6f, s * 2.9f), Vec3(.32f, 2.6f, .40f), kConcretePale);
        slab(c, P(w - .08f, 1.0f, s * .04f), P(w + .1f, 6.2f, s * 2.5f), Vec3(.13f, .24f, .19f));
        for (int i = 0; i < 4; ++i) block(k.fine.at(P(w, 0, 0)).of(NySkin::Metal), P(w - .12f, 1.75f + 1.15f * (float)i, s * 1.27f), X * .05f,
            Y * .45f, Z * .92f, Vec3(.17f, .31f, .25f));
        box(m, P(w - 1.05f, .5f, s * 3.6f), Vec3(.5f, .5f, .5f), kGranite);
        lathe(k.base.at(P(w, 0, 0)).of(NySkin::Metal), P(w - 1.05f, 1.0f, s * 3.6f), { { .30f, 0 }, { .12f, .3f }, { .09f, 2.3f }, { .22f, 2.5f } },
            kCopper * .5f, 9);
        ball(k.base.at(P(w, 0, 0)).glow, P(w - 1.05f, 3.85f, s * 3.6f), Vec3(.34f, .38f, .34f), kWarm, 7, 10);
        k.out.lamps.push_back({ P(w - 1.3f, 3.7f, s * 3.6f), kWarm, 210.0f, 16.0f, 75.0f, 0.0f });
        k.out.solid(P(w - 1.05f, 1.6f, s * 3.6f), Vec3(.5f, 1.6f, .5f), Surface::Stone);
    }
    slab(c, P(w - .08f, 6.2f, -2.5f), P(w + .1f, 8.55f, 2.5f), Vec3(.06f, .10f, .09f));
    for (int i = 0; i < 6; ++i) box(m, P(w - .42f - .02f, .09f + .17f * (float)i, 0), Vec3(.42f - .062f * (float)i + .02f, .085f, 3.2f), kGranite);
    place(k.out, NyUse::Look, P(w - 1.6f, 0, 1.8f), "Meridian High Bridge: forty arches, nine years", HALF_PI);
    for (float s : { -1.0f, 1.0f }) for (float a = 4.0f; a < shelf - 3; a += 2.0f)
        for (float d : { -1.0f, 1.0f }) slab(f, P(d < 0 ? kPylon0 - .015f : kPylon1 + .015f, a, s * 4.2f), P(d < 0 ? kPylon0 + .05f : kPylon1 - .05f,
            a + .07f, s * W), kAshlarDark * .75f);
    k.out.solid(P(mid, .5f * shelf, 0), Vec3(hx, .5f * shelf, W), Surface::Stone);
    k.out.solid(P(mid, 1.0f, 0), Vec3(hx + .5f, 1.0f, W + .5f), Surface::Stone);
}

// The end of the land: a house over both tracks, dark inside, its far wall blind.
void portalHouse(Layers& k) {
    const float x0 = kPortalX0, x1 = kPortalX1, y = highY(x0), mid = .5f * (x0 + x1), hx = .5f * (x1 - x0), W = 6.6f, eave = y + 7.6f;
    NyPart& p = k.base.at(P(mid, 0, 0));
    SimpleMeshData &m = p.of(NySkin::Stone), &b = p.of(NySkin::Brick);
    box(m, P(mid, .5f * (y - .6f), 0), Vec3(hx, .5f * (y - .6f), W), kAshlar * .9f);
    box(m, P(mid, y - .4f, 0), Vec3(hx + .25f, .3f, W + .25f), kConcretePale);
    for (float s : { -1.0f, 1.0f }) {
        box(b, P(mid, .5f * (y - .1f + eave), s * (W - .35f)), Vec3(hx, .5f * (eave - y + .1f), .35f), kBrickRed * .95f);
        for (int i = 0; i < 5; ++i) box(m, P(x0 + 2.2f + 4.75f * (float)i, .5f * (y + eave), s * W), Vec3(.4f, .5f * (eave - y), .22f),
            kConcretePale * .9f);
        k.out.solid(P(mid, .5f * (y + eave), s * (W - .35f)), Vec3(hx, .5f * (eave - y), .35f), Surface::Stone);
        // Blind arches down on the street side of the base.
        for (int i = 0; i < 3; ++i) {
            const Vec3 c = P(x0 + 4.2f + 7.6f * (float)i, 6.5f, s * (W + .02f));
            slab(m, c - X * 2.4f - Y * 5.6f - Z * (s * .1f), c + X * 2.4f, kSoot * .8f);
            rod(m, c - Z * (s * .1f), c, 2.4f, 2.4f, kSoot * .8f, 16);
            hoop(m, c + Z * (s * .05f), X, Y, 2.55f, 0, PI, 10, Z * .12f, .22f, kConcretePale);
        }
    }
    box(b, P(x1 - .3f, .5f * (y + eave + 3), 0), Vec3(.3f, .5f * (eave + 3 - y), W - .01f), kBrickRed * .9f);
    facing(p.of(NySkin::Plaster), -X, P(x1 - .62f, y, -W + .7f), P(x1 - .62f, y, W - .7f), P(x1 - .62f, eave, W - .7f), P(x1 - .62f, eave, -W + .7f),
        Vec3(.03f, .03f, .03f));
    // The front: a wall with one wide mouth, a clock over it, a stepped gable.
    const float f = x0 + .4f, R = 5.3f, spring = y + 3.4f, high = eave + 2.6f;
    for (int i = 0; i < 12; ++i) {
        const float a = PI * (float)i / 12, c = PI * (float)(i + 1) / 12, za = -R * std::cos(a), zc = -R * std::cos(c),
            ya = spring + .68f * R * std::sin(a), yc = spring + .68f * R * std::sin(c);
        for (float d : { -1.0f, 1.0f }) facing(b, X * d, P(f + d * .4f, ya, za), P(f + d * .4f, yc, zc), P(f + d * .4f, high, zc),
            P(f + d * .4f, high, za), kBrickRed);
        facing(m, Vec3(0, -std::sin(.5f * (a + c)), std::cos(.5f * (a + c))), P(f - .4f, ya, za), P(f - .4f, yc, zc), P(f + .4f, yc, zc),
            P(f + .4f, ya, za), kSoot);
    }
    for (float s : { -1.0f, 1.0f }) box(b, P(f, .5f * (y + high), s * .5f * (R + W)), Vec3(.4f, .5f * (high - y), .5f * (W - R)), kBrickRed);
    box(m, P(f, high + .2f, 0), Vec3(.6f, .2f, W + .2f), kConcretePale);
    box(b, P(f, high + 1.2f, 0), Vec3(.4f, .8f, 3.2f), kBrickRed);
    box(m, P(f, high + 2.15f, 0), Vec3(.6f, .16f, 3.4f), kConcretePale);
    rod(p.glow, P(f - .55f, high + 1.2f, 0), P(f - .45f, high + 1.2f, 0), .68f, .68f, Vec3(.75f, .72f, .60f), 20);
    hoop(p.of(NySkin::Patina), P(f - .5f, high + 1.2f, 0), Y, Z, .74f, 0, TWO_PI, 20, X * .08f, .05f, kCopper);
    for (float a : { .9f, 3.6f }) strap(p.of(NySkin::Metal), P(f - .57f, high + 1.2f, 0),
        P(f - .57f, high + 1.2f + (a < 1 ? .5f : .34f) * std::cos(a), (a < 1 ? .5f : .34f) * std::sin(a)), Y * .03f, kIron);
    text(p.of(NySkin::Metal), P(f - .46f, eave + 1.35f, 0), -X, .62f, "EASTERN PORTAL", kConcretePale, .04f);
    // A roof of two slopes with a smoke lantern along the ridge.
    for (float s : { -1.0f, 1.0f }) {
        facing(p.of(NySkin::Metal), Vec3(0, 2, s), P(x0 + .8f, eave - .1f, s * (W + .4f)), P(x1 + .1f, eave - .1f, s * (W + .4f)),
            P(x1 + .1f, eave + 3.2f, 0), P(x0 + .8f, eave + 3.2f, 0), kCopper * .8f);
        facing(p.of(NySkin::Wood), Vec3(0, -2, -s), P(x0 + .8f, eave - .2f, s * (W + .4f)), P(x1 - .3f, eave - .2f, s * (W + .4f)),
            P(x1 - .3f, eave + 3.1f, 0), P(x0 + .8f, eave + 3.1f, 0), Vec3(.05f, .045f, .04f));
    }
    box(p.of(NySkin::Patina), P(mid, eave + 3.3f, 0), Vec3(hx * .7f, .7f, .8f), kCopper * .6f);
    slabSolid(k.out, P(x0, 0, -W), P(x1, y, W), Surface::Stone);
    slabSolid(k.out, P(x1 - .6f, y, -W), P(x1, eave, W), Surface::Stone);
}
} // namespace

std::vector<HighBay> highBays() {
    // Two piers just behind the building lines of each street, and as many between as keep the arches 30 to 37 m wide.
    std::vector<HighBay> all;
    float from = kPylon1;                          // the face the next arch springs from
    int block = 1;
    auto fill = [&](float to) {                    // to a pier's west face, or the end's
        const float len = to - from, want = lerpf(36.0f, 29.0f, saturate((from - kHighX0) / 1200.0f)), h = 2 * half(from);
        const int n = std::max(1, (int)std::lround((len + h) / (want + h)));
        const float clear = (len - h * (float)(n - 1)) / (float)n;
        for (int i = 0; i < n; ++i) all.push_back({ from + (clear + h) * (float)i, from + (clear + h) * (float)i + clear, false, block, i });
    };
    for (int i = 2; i < kCols; ++i) {
        const float h = 2 * half(kX[i]), w = kX[i] - lineX(i) - .4f, e = kX[i] + lineX(i) + .4f;
        fill(w - h);
        all.push_back({ w, e, true, block, -1 });
        from = e + h;
        ++block;
    }
    fill(kPortalX0);
    return all;
}
} // namespace rail

void viaduct(const Here&, NyDetail& out) {
    using namespace rail;
    Layers k(out, 54.0f, 23.0f);
    const std::vector<HighBay> bays = highBays();
    for (size_t i = 0; i < bays.size(); ++i) {
        arch(k, bays[i]);
        if (i + 1 < bays.size()) {
            const float x = .5f * (bays[i].x1 + bays[i + 1].x0);
            pier(k, x, .5f * (bays[i + 1].x0 - bays[i].x1), curve(bays[i]).spring, curve(bays[i + 1]).spring);
            deckLamp(k, x, i & 1 ? 1.0f : -1.0f, i % 3 == 0);
            // A bracket lamp under each arch, on the flank of the pier.
            const float s = i & 1 ? -1.0f : 1.0f;
            const Vec3 l = P(x + s * (half(x) + .7f), 3.75f, 0);
            NyPart& c = k.close.at(l);
            beam(c.of(NySkin::Ironwork), l + Vec3(-s * .7f, .5f, 0), l + Y * .5f, .025f, kIron);
            hoop(c.of(NySkin::Ironwork), l + Vec3(-s * .62f, -.02f, 0), X * s, Y, .5f, 0, HALF_PI, 5, Z * .015f, .012f, kIron);
            lathe(c.of(NySkin::Ironwork), l, { { .20f, .18f }, { .06f, .36f }, { .03f, .5f } }, kIron, 8);
            lathe(c.glow, l, { { .06f, -.12f }, { .15f, 0 }, { .16f, .18f } }, kWarm, 8);
            out.lamps.push_back({ l - Y * .2f, kWarm, 165.0f, 17.0f, 74.0f, 0.0f });
        }
    }
    deck(k, kHighX0, kPortalX1);
    for (float x : { 2255.0f, 2590.0f, 2925.0f, 3260.0f, 3530.0f }) gantry(k, x);
    pylon(k);
    portalHouse(k);
    // The rails go on over the steel bridge, which has none of its own.
    NyPatches far_(310.0f, 0.0f);
    for (float x = 300; x < kHighX0 - 1; x += 62.0f)
        for (float s : { -kHighTrack, kHighTrack }) {
            const Line l{ P(x, kHighY0 + .01f, s), P(std::min(x + 62.0f, kHighX0), kHighY0 + .01f, s) };
            rails(far_.at(l[0]).of(NySkin::Metal), l, kHighRail - .01f);
        }
    far_.into(out);
    underArches(bays, k);
    k.finish();
}
} // namespace queenspart
} // namespace pm
