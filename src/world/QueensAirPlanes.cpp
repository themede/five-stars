// QueensAirPlanes.cpp - what flies and what drives at Marsh Point, as meshes: three
// kinds of airliner, the club's aeroplane, the airship, and the carts and lorries.
// Each in its own space: x right, y up, z forward, on the ground between its wheels.
#include "QueensAir.h"

namespace pm { namespace queenspart { namespace air {
namespace {
const Vec3 kRubber(.03f, .03f, .033f), kAlloy(.50f, .52f, .54f), kSoot(.05f, .05f, .055f), kGlass(.045f, .06f, .08f), kLitPane(.20f, .165f, .11f),
    kYellow(.62f, .44f, .05f), kSafety(.66f, .28f, .04f);

// A wing: a section carried from root to tip. Both ends by their leading edge; the
// chord runs back along -z, `up` is the way its upper side looks.
void loft(SimpleMeshData& m, const Vec3& a, const Vec3& b, float ca, float cb, float ta, float tb, const Vec3& up, const Vec3& col,
    const Vec3* tip = nullptr) {
    static const float sec[8][2] = { { 0, 0 }, { .06f, .42f }, { .30f, .60f }, { .65f, .36f }, { 1, .02f }, { .65f, -.22f }, { .30f, -.40f },
        { .06f, -.30f } };
    auto at = [&](const Vec3& o, float c, float t, int i) { return o - Vec3(0, 0, sec[i & 7][0] * c) + up * (sec[i & 7][1] * t); };
    const Vec3 ma = a - Vec3(0, 0, .4f * ca), mb = b - Vec3(0, 0, .4f * cb), out = normalize(b - a);
    for (int i = 0; i < 8; ++i) {
        const Vec3 p = at(a, ca, ta, i), q = at(a, ca, ta, i + 1), r = at(b, cb, tb, i + 1), s = at(b, cb, tb, i);
        facing(m, (p + q) * .5f - ma + ((r + s) * .5f - mb) * .5f + up * (i < 4 ? .02f : -.02f), p, q, r, s, i == 0 || i == 7 ? kAlloy * 1.1f : col);
        tri(m, out, mb, s, r, tip ? *tip : col);
    }
}
void twin(const std::function<void(float)>& f) { f(1.0f); f(-1.0f); }
// A pod with an engine in it, its mouth at z = front.
void pod(NyPart& p, const Vec3& c, float r, float front, float back, const Vec3& col, const Vec3& lip) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float l = front - back;
    spindle(m, c, { { back, .62f * r, 0 }, { back + .30f * l, .90f * r, 0 }, { back + .62f * l, r, 0 }, { front - .10f * l, .97f * r, 0 },
        { front, .86f * r, 0 } }, 14, [&](float z, float) { return z > front - .12f * l ? lip : col; });
    spindle(m, c, { { front, .86f * r, 0 }, { front - .10f * l, .78f * r, 0 }, { front - .24f * l, .78f * r, 0 } }, 14,
        [&](float, float) { return lip * .55f; });
    const float zf = front - .22f * l;
    for (int i = 0; i < 14; ++i) {                                   // the fan, each blade in its own light
        const float a = TWO_PI * (float)i / 14.0f, b = TWO_PI * (float)(i + 1) / 14.0f;
        tri(m, Vec3(0, 0, 1), c + Vec3(0, 0, zf), c + Vec3(std::sin(a) * .79f * r, std::cos(a) * .79f * r, zf), c + Vec3(std::sin(b) * .79f * r,
            std::cos(b) * .79f * r, zf), kAlloy * (i & 1 ? .30f : .46f));
    }
    spindle(m, c, { { zf + .01f, .24f * r, 0 }, { zf + .10f * l, .14f * r, 0 }, { zf + .15f * l, .005f, 0 } }, 8,
        [&](float, float) { return kAlloy * .7f; });
    spindle(m, c, { { back - .20f * l, .10f * r, 0 }, { back, .40f * r, 0 } }, 10, [&](float, float) { return kSoot * 2.0f; });
    for (int i = 0; i < 10; ++i) {
        const float a = TWO_PI * (float)i / 10.0f, b = TWO_PI * (float)(i + 1) / 10.0f;
        tri(m, Vec3(0, 0, -1), c + Vec3(0, 0, back + .01f), c + Vec3(std::sin(a) * .63f * r, std::cos(a) * .63f * r, back + .01f),
            c + Vec3(std::sin(b) * .63f * r, std::cos(b) * .63f * r, back + .01f), kSoot);
    }
}
void light(NyPart& p, const Vec3& c, float h, const Vec3& col) { block(p.glow, c, Vec3(h, 0, 0), Vec3(0, h, 0), Vec3(0, 0, h), col); }

// ---- a fuselage and what is painted, cut and hung on it ------------------------------
struct Hull {
    NyPart& p; const Shape& s; std::vector<Hoop> h;
    Hull(NyPart& part, const Shape& shape, const Livery& l, int sides) : p(part), s(shape) {
        const float R = s.radius, T = s.tail, N = s.nose;
        h = { { T, .13f * R, .60f * R }, { T + 1.7f * R, .50f * R, .40f * R }, { T + 3.4f * R, .82f * R, .15f * R }, { T + 5.5f * R, R, 0 },
            { .5f * (T + N), R, 0 }, { N - 3.2f * R, R, 0 },
              { N - 2.0f * R, .90f * R, -.03f * R }, { N - 1.05f * R, .64f * R, -.13f * R }, { N - .38f * R, .34f * R, -.22f * R },
                  { N, .02f * R, -.27f * R } };
        spindle(p.of(NySkin::Metal), Vec3(0, s.axle, 0), h, sides, [&](float z, float a) {
            const float c = std::cos(a);
            if (z < T + 1.2f * R) return l.tail;
            return c < -.52f ? l.belly : c < -.18f ? l.stripe : l.body;
        });
    }
    // A point of the skin at z, a round from the top (to the right), `off` above it.
    Vec3 on(float z, float a, float off) const {
        for (size_t i = 0; i + 1 < h.size(); ++i)
            if (z <= h[i + 1].z || i + 2 == h.size()) {
                const float t = (z - h[i].z) / (h[i + 1].z - h[i].z), r = lerpf(h[i].r, h[i + 1].r, t) + off;
                return Vec3(std::sin(a) * r, s.axle + lerpf(h[i].y, h[i + 1].y, t) + std::cos(a) * r, z);
            }
        return Vec3();
    }
    void patch(SimpleMeshData& m, float z0, float z1, float a0, float a1, float off, const Vec3& col) const {
        const float a = .5f * (a0 + a1);
        facing(m, Vec3(std::sin(a), std::cos(a), 0), on(z0, a0, off), on(z1, a0, off), on(z1, a1, off), on(z0, a1, off), col);
    }
    void windows(float z0, float z1, float step, float wide, float high) const {
        const float a = std::acos(.34f), da = .5f * high / s.radius;
        for (float z = z0; z < z1; z += step) twin([&](float k) { patch(p.glow, z, z + wide, k * (a - da), k * (a + da), .014f, kLitPane); });
    }
    // The line round a door: four strips.
    void door(float z, float side, float wide, float y0, float high, const Vec3& col) const {
        const float R = s.radius + .012f, a0 = std::acos(clampf((y0 + high - s.axle) / R, -1, 1)), a1 = std::acos(clampf((y0 - s.axle) / R, -1, 1)),
            e = .03f / s.radius;
        SimpleMeshData& m = p.of(NySkin::Metal);
        patch(m, z - .5f * wide, z - .5f * wide + .035f, side * a0, side * a1, .016f, col); patch(m, z + .5f * wide - .035f, z + .5f * wide,
            side * a0, side * a1, .016f, col);
        patch(m, z - .5f * wide, z + .5f * wide, side * a0, side * (a0 + e), .018f, col); patch(m, z - .5f * wide, z + .5f * wide, side * (a1 - e),
            side * a1, .018f, col);
    }
    void cockpit() const {
        const float R = s.radius, N = s.nose;
        SimpleMeshData& m = p.of(NySkin::Metal);
        twin([&](float k) {
            patch(m, N - 1.90f * R, N - 1.18f * R, k * .06f, k * .62f, .018f, kGlass); patch(m, N - 1.98f * R, N - 1.36f * R, k * .68f, k * 1.14f,
                .018f, kGlass);
        });
    }
    void name(const char* t, float z, float high, const Vec3& col) const {    // on the shoulder, read from either side
        twin([&](float k) {
            const float a = k * .80f;                                 // clear of the windows
            const Vec3 n(std::sin(a), std::cos(a), 0);
            letters(p.of(NySkin::Metal), Vec3(0, s.axle, z) + n * (s.radius * 1.004f + .02f), Vec3(0, 0, k), Vec3(-k * std::cos(a),
                std::fabs(std::sin(a)), 0), high, .15f, t, col);
        });
    }
};
// Fin and tailplane. `tee`: the plane sits on top of the fin.
void tailOf(NyPart& p, const Shape& s, const Livery& l, float high, float root, float tip, float sweep, float half, bool tee) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float y0 = s.axle + .62f * s.radius, z0 = s.tail + .62f * root + sweep * .62f, y1 = s.axle + s.radius + high;
    const Vec3 X(1, 0, 0);
    loft(m, Vec3(0, y0, z0), Vec3(0, y1, z0 - sweep), root, tip, .11f * root, .11f * tip, X, l.tail);
    twin([&](float k) {                                              // two bands across the fin, on both sides
        auto at = [&](float u, float v) { const float c = lerpf(root, tip, v); return Vec3(k * (.068f * c + .03f), lerpf(y0, y1, v),
            z0 - sweep * v - u * c); };
        for (int i = 0; i < 2; ++i) { const float v = .56f + .17f * (float)i; facing(m, X * k, at(.12f, v), at(.66f, v), at(.66f, v + .10f),
            at(.12f, v + .10f), i ? l.stripe : l.body); }
    });
    const float yt = tee ? y1 - .02f : s.axle + .42f * s.radius, zt = tee ? z0 - sweep + .25f : s.tail + .30f * root + .40f * sweep,
        c0 = tee ? 1.05f * tip : .60f * root;
    twin([&](float k) { loft(m, Vec3(k * .02f, yt, zt), Vec3(k * half, yt + (tee ? .0f : .10f * half), zt - .42f * half), c0, .50f * c0, .10f * c0,
        .05f * c0, kUp, l.body * .95f); });
}
void aerials(NyPart& p, const Hull& f, std::initializer_list<float> z) {
    for (float q : z) { const Vec3 o = f.on(q, 0, 0); loft(p.of(NySkin::Metal), o + Vec3(0, -.02f, .2f), o + Vec3(0, .32f, .02f), .34f, .16f, .05f,
        .03f, Vec3(1, 0, 0), Vec3(.6f, .6f, .6f)); }
}
void sideLights(NyPart& p, const Vec3& tip, float k, float h) { light(p, tip, h, k > 0 ? Vec3(.1f, 1, .3f) : Vec3(1, .1f, .07f)); }

void jet(NyPart& p, const Livery& l, bool cowls) {
    const Shape& s = shapeOf(AirKind::Jet);
    SimpleMeshData& m = p.of(NySkin::Metal);
    Hull f(p, s, l, 20);
    f.cockpit();
    f.windows(-5.6f, 11.2f, .78f, .25f, .36f);
    f.door(s.doorZ, -1, .92f, s.doorY, 1.86f, l.stripe); f.door(s.doorZ, 1, .8f, s.doorY, 1.7f, l.stripe); f.door(-7.2f, -1, .8f, s.doorY + .1f,
        1.7f, l.stripe);
    f.door(s.holdZ, 1, 1.5f, 1.72f, .95f, l.belly * .5f); f.door(-3.6f, 1, 1.4f, 1.72f, .95f, l.belly * .5f);
    f.name(l.name, 6.6f, .74f, l.tail);
    const Vec3 wing(.40f, .42f, .44f);
    // The fairing the wing goes through, then the wing in two parts: it is broken at the engine.
    spindle(m, Vec3(0, 2.02f, 0), { { -3.4f, .05f, .3f }, { -1.6f, 1.02f, .06f }, { 2.6f, 1.10f, 0 }, { 5.4f, .05f, .3f } }, 12,
        [&](float, float) { return l.belly; });
    twin([&](float k) {
        const Vec3 a(k * .9f, 2.05f, 5.2f), b(k * 5.0f, 2.42f, 2.5f), c(k * 13.55f, 3.25f, -1.95f);
        loft(m, a, b, 6.3f, 3.7f, .72f, .42f, kUp, wing); loft(m, b, c, 3.7f, 1.45f, .42f, .16f, kUp, wing);
        loft(m, c, c + Vec3(k * .42f, 1.55f, -.95f), 1.42f, .62f, .10f, .05f, Vec3(k, 0, 0), l.tail);
        for (float x : { 3.2f, 6.8f, 9.4f }) {                       // the canoes the flaps slide in
            const float t = (x - 5.0f) / 8.55f, y = x < 5 ? 2.18f : lerpf(2.38f, 3.2f, t), z = x < 5 ? -1.0f : lerpf(-.9f, -3.2f, t);
            spindle(m, Vec3(k * x, y, z), { { -.85f, .02f, .05f }, { 0, .13f, 0 }, { 1.0f, .02f, .03f } }, 6,
                [&](float, float) { return wing * .9f; });
        }
        const Vec3 e(k * 4.85f, 1.62f, 0);
        if (cowls || k < 0) pod(p, e, .93f, 5.7f, 2.6f, l.body, kAlloy * 1.2f);
        else {                                                       // the core with its pipes showing, the covers off
            spindle(m, e, { { 2.2f, .30f, 0 }, { 2.9f, .44f, 0 }, { 3.6f, .40f, 0 }, { 4.2f, .58f, 0 }, { 4.9f, .80f, 0 }, { 5.3f, .80f, 0 } }, 14,
                [](float z, float a) { return z > 4.6f ? kAlloy * .8f : kRust * (1.1f + .5f * std::sin(5 * a)); });
            for (int i = 0; i < 9; ++i) { const float q = TWO_PI * (float)i / 9; rod(m, e + Vec3(std::sin(q) * .50f, std::cos(q) * .50f, 2.7f),
                e + Vec3(std::sin(q + .5f) * .66f, std::cos(q + .5f) * .66f, 4.8f), .035f, .035f, i % 3 ? kAlloy : kSafety, 5); }
            for (int i = 0; i < 14; ++i) { const float q = TWO_PI * (float)i / 14, r = q + .45f; tri(m, Vec3(0, 0, 1), e + Vec3(0, 0, 5.31f),
                e + Vec3(std::sin(q) * .8f, std::cos(q) * .8f, 5.31f), e + Vec3(std::sin(r) * .8f, std::cos(r) * .8f, 5.31f),
                kAlloy * (i & 1 ? .3f : .5f)); }
        }
        loft(m, e + Vec3(0, .80f, 4.6f), e + Vec3(0, 1.0f, 3.2f), 2.9f, 3.0f, .18f, .18f, Vec3(1, 0, 0), l.body * .9f);
        sideLights(p, c + Vec3(k * .02f, .02f, .02f), k, .09f);
    });
    tailOf(p, s, l, 4.6f, 5.0f, 2.0f, 4.2f, 5.3f, false);
    aerials(p, f, { 9.5f, 1.5f });
    light(p, Vec3(0, s.axle + .60f * s.radius, s.tail - .05f), .08f, Vec3(1, 1, .95f));
}
void prop(NyPart& p, const Livery& l) {
    const Shape& s = shapeOf(AirKind::Prop);
    SimpleMeshData& m = p.of(NySkin::Metal);
    Hull f(p, s, l, 18);
    f.cockpit();
    f.windows(-5.2f, 8.4f, .80f, .30f, .38f);
    f.door(s.doorZ, -1, .85f, s.doorY, 1.75f, l.stripe); f.door(-6.4f, -1, .8f, s.doorY + .05f, 1.7f, l.stripe);
    f.door(s.holdZ, 1, 1.4f, 1.45f, 1.4f, l.belly * .5f);
    f.name(l.name, 6.2f, .52f, l.tail);
    const Vec3 wing(.44f, .45f, .46f);
    const float y = s.axle + s.radius + .12f;
    spindle(m, Vec3(0, y - .22f, 0), { { -2.4f, .05f, -.1f }, { -.9f, .62f, 0 }, { 1.7f, .66f, 0 }, { 3.2f, .05f, -.1f } }, 12,
        [&](float, float) { return l.body; });
    twin([&](float k) {
        const Vec3 b(k * 4.2f, y + .06f, 2.3f), c(k * 13.3f, y + .30f, 1.75f);
        loft(m, Vec3(0, y, 2.3f), b, 2.75f, 2.75f, .44f, .42f, kUp, wing); loft(m, b, c, 2.75f, 1.35f, .42f, .15f, kUp, wing, &l.tail);
        // Long nacelles, the intake a chin under the spinner.
        spindle(m, Vec3(k * 4.15f, y - .12f, 0), { { -1.9f, .06f, .12f }, { -.4f, .42f, 0 }, { 1.6f, .56f, 0 }, { 3.6f, .52f, 0 },
            { 4.45f, .30f, .06f } }, 12, [&](float z, float) { return z > 3.7f ? l.stripe : l.body; });
        block(m, Vec3(k * 4.15f, y - .56f, 3.95f), Vec3(.24f, 0, 0), Vec3(0, .13f, 0), Vec3(0, 0, .42f), kSoot * 1.6f);
        rod(m, Vec3(k * 4.72f, y - .18f, 1.2f), Vec3(k * 4.86f, y - .22f, .4f), .13f, .12f, kRust * .7f, 8);
        sideLights(p, c + Vec3(k * .03f, 0, -.1f), k, .08f);
        // what the wheels go into
        spindle(m, Vec3(k * 1.42f, 1.62f, 0), { { -1.9f, .04f, .1f }, { -.7f, .40f, 0 }, { .9f, .42f, 0 }, { 2.0f, .04f, .1f } }, 10,
            [&](float, float) { return l.belly; });
    });
    tailOf(p, s, l, 3.6f, 3.9f, 2.0f, 2.1f, 4.1f, true);
    aerials(p, f, { 7.0f, -3.6f });
    light(p, Vec3(0, s.axle + .60f * s.radius, s.tail - .05f), .07f, Vec3(1, 1, .95f));
}
void business(NyPart& p, const Livery& l) {
    const Shape& s = shapeOf(AirKind::Business);
    SimpleMeshData& m = p.of(NySkin::Metal);
    Hull f(p, s, l, 16);
    f.cockpit();
    f.windows(-.4f, 5.0f, .92f, .46f, .34f);
    f.door(s.doorZ, -1, .75f, s.doorY, 1.3f, l.tail);
    twin([&](float k) {
        const Vec3 a(k * .55f, 1.02f, 2.4f), c(k * 7.45f, 1.42f, -1.35f);
        loft(m, a, c, 3.3f, .95f, .34f, .09f, kUp, l.body * .85f);
        loft(m, c, c + Vec3(k * .22f, 1.05f, -.62f), .95f, .45f, .07f, .04f, Vec3(k, 0, 0), l.tail);
        pod(p, Vec3(k * 1.42f, 2.18f, 0), .47f, -1.7f, -4.3f, l.body, kAlloy * 1.2f);
        loft(m, Vec3(k * .7f, 2.1f, -2.4f), Vec3(k * 1.1f, 2.16f, -2.4f), 1.5f, 1.5f, .14f, .14f, kUp, l.body * .9f);
        sideLights(p, c + Vec3(k * .02f, .02f, .02f), k, .06f);
    });
    tailOf(p, s, l, 2.5f, 2.9f, 1.5f, 2.1f, 2.7f, true);
    light(p, Vec3(0, s.axle + .6f * s.radius, s.tail - .04f), .05f, Vec3(1, 1, .95f));
}
void lightPlane(NyPart& p, const Livery& l) {                        // high wing on struts, wheels that stay out
    const Shape& s = shapeOf(AirKind::Light);
    SimpleMeshData& m = p.of(NySkin::Metal);
    spindle(m, Vec3(0, s.axle, 0), { { -5.2f, .10f, .22f }, { -2.4f, .32f, .12f }, { -.9f, .62f, .06f }, { .9f, .64f, .02f }, { 1.3f, .50f, -.12f },
        { 2.25f, .42f, -.12f }, { 2.42f, .22f, -.12f }, { 2.45f, .02f, -.12f } }, 12,
            [&](float z, float a) { return std::cos(a) < -.2f && z > -4.6f ? l.stripe : l.body; });
    const float y = s.axle + .74f;
    twin([&](float k) {
        facing(m, Vec3(k, .1f, 0), Vec3(k * .63f, s.axle + .12f, -.55f), Vec3(k * .63f, s.axle + .12f, .8f), Vec3(k * .56f, s.axle + .52f, .62f),
            Vec3(k * .56f, s.axle + .52f, -.75f), kGlass);
        loft(m, Vec3(0, y, .75f), Vec3(k * 5.4f, y + .12f, .68f), 1.55f, 1.15f, .20f, .12f, kUp, l.body, &l.stripe);
        beam(m, Vec3(k * .55f, .95f, .15f), Vec3(k * 2.9f, y + .02f, .1f), .035f, l.body);
        loft(m, Vec3(0, s.axle + .28f, -4.15f), Vec3(k * 1.7f, s.axle + .28f, -4.35f), .95f, .6f, .10f, .06f, kUp, l.body);
        beam(m, Vec3(k * .35f, .95f, 0), Vec3(k * 1.12f, .30f, 0), .04f, l.body); tyre(p, Vec3(k * 1.15f, .22f, 0), .22f, .07f);
        sideLights(p, Vec3(k * 5.42f, y + .14f, .3f), k, .05f);
    });
    facing(m, Vec3(0, .6f, 1), Vec3(-.42f, s.axle + .30f, 1.12f), Vec3(.42f, s.axle + .30f, 1.12f), Vec3(.40f, y - .06f, .78f),
        Vec3(-.40f, y - .06f, .78f), kGlass);
    loft(m, Vec3(0, s.axle + .3f, -3.7f), Vec3(0, s.axle + 1.45f, -4.6f), 1.5f, .75f, .10f, .06f, Vec3(1, 0, 0), l.tail);
    beam(m, Vec3(0, .95f, 1.7f), Vec3(0, .25f, 1.75f), .035f, kAlloy); tyre(p, Vec3(0, .20f, 1.75f), .20f, .06f);
}
void ship(NyPart& p, const Livery& l) {
    std::vector<Hoop> h;
    for (int i = 0; i <= 14; ++i) { const float a = PI * (float)i / 14.0f;
        h.push_back({ -28.0f * std::cos(a), std::max(.003f, 7.2f * std::pow(std::max(std::sin(a), 0.0f), .72f)), 0 }); }
    SimpleMeshData& m = p.of(NySkin::Metal);
    spindle(m, Vec3(), h, 24, [&](float z, float a) {
        return std::fabs(std::sin(a)) > .93f && std::fabs(z) < 23 ? l.stripe : (int)std::floor((a + 8) * 24 / TWO_PI) % 3 ? l.body : l.body * .94f; });
    for (int i = 0; i < 4; ++i) {
        const float a = PI * (.25f + .5f * (float)i);
        const Vec3 o(std::sin(a), std::cos(a), 0);
        loft(m, o * 4.2f + Vec3(0, 0, -16.5f), o * 9.4f + Vec3(0, 0, -21.5f), 8.0f, 4.4f, .5f, .3f, cross(o, Vec3(0, 0, 1)), l.tail);
    }
    // The car: a cabin with windows all round, an engine at either side.
    spindle(m, Vec3(0, -7.75f, 2), { { -4.2f, .2f, .3f }, { -3.2f, 1.0f, .05f }, { 2.6f, 1.05f, 0 }, { 4.2f, .4f, .2f } }, 12,
        [&](float, float a) { return std::cos(a) < -.3f ? l.tail : l.body; });
    twin([&](float k) {
        for (int i = 0; i < 6; ++i) { const float z = -.9f + .85f * (float)i; facing(p.glow, Vec3(k, 0, 0), Vec3(k * 1.07f, -7.8f, z),
            Vec3(k * 1.07f, -7.8f, z + .7f), Vec3(k * 1.04f, -7.25f, z + .7f), Vec3(k * 1.04f, -7.25f, z), kLitPane * 1.4f); }
        beam(m, Vec3(k * .9f, -7.7f, -1.6f), Vec3(k * 2.2f, -7.5f, -1.6f), .07f, kAlloy);
        spindle(m, Vec3(k * 2.3f, -7.5f, -1.6f), { { -.9f, .05f, 0 }, { -.4f, .32f, 0 }, { .6f, .34f, 0 }, { .8f, .18f, 0 } }, 10,
            [&](float, float) { return l.tail; });
        letters(p.glow, Vec3(k * 7.36f, 0, 0), Vec3(0, 0, k), kUp, 3.0f, .16f, l.name, Vec3(1.0f, .72f, .30f));
    });
}
}

void spindle(SimpleMeshData& m, const Vec3& c, const std::vector<Hoop>& h, int sides, const std::function<Vec3(float, float)>& tint) {
    for (size_t k = 0; k + 1 < h.size(); ++k) {
        const Hoop &p = h[k], &q = h[k + 1];
        const float dz = q.z - p.z, dr = p.r - q.r;
        auto slope = [&](size_t i) {                                 // the normal's lean at a ring: between the two pieces that meet there
            const Hoop &a = h[i ? i - 1 : 0], &b = h[std::min(i + 1, h.size() - 1)];
            return Vec3(b.z - a.z, a.r - b.r, a.y - b.y);
        };
        const Vec3 sp = slope(k), sn = slope(k + 1);
        for (int i = 0; i < sides; ++i) {
            const float a = TWO_PI * (float)i / (float)sides, b = TWO_PI * (float)(i + 1) / (float)sides, mid = .5f * (a + b);
            auto at = [&](const Hoop& o, float t) { return c + Vec3(std::sin(t) * o.r, o.y + std::cos(t) * o.r, o.z); };
            const Vec3 out = Vec3(std::sin(mid), std::cos(mid), 0) * dz + Vec3(0, 0, dr), col = tint(.5f * (p.z + q.z), mid);
            const size_t first = m.verts.size();
            if (p.r < .006f) tri(m, out, at(p, a), at(q, a), at(q, b), col);
            else if (q.r < .006f) tri(m, out, at(p, a), at(p, b), at(q, a), col);
            else facing(m, out, at(p, a), at(p, b), at(q, b), at(q, a), col);
            for (size_t v = first; v < m.verts.size(); ++v) {        // round to the light
                const float z = m.verts[v].pos.z - c.z;
                const bool ahead = std::fabs(z - q.z) < std::fabs(z - p.z);
                const Hoop& o = ahead ? q : p;
                const Vec3& s = ahead ? sn : sp;
                const Vec3 r = o.r < .03f ? Vec3() : normalizeSafe(Vec3(m.verts[v].pos.x - c.x, m.verts[v].pos.y - c.y - o.y, 0), Vec3());
                const Vec3 n = normalizeSafe(r * s.x + Vec3(0, 0, s.y + r.y * s.z), m.verts[v].nrm);
                if (dot(n, m.verts[v].nrm) > .3f) m.verts[v].nrm = n;
            }
        }
    }
}
void letters(SimpleMeshData& m, const Vec3& c, const Vec3& right, const Vec3& up, float high, float weight, const char* s, const Vec3& col) {
    const Vec3 out = cross(right, up) * -1.0f;                       // left handed: whoever reads it has `right` on his right
    const float u = high / 6, w = .5f * high * weight;
    float x = -.5f * textWidth(s, high);
    for (; *s; ++s, x += high * .95f)
        for (const char* p = strokes(*s); p[0] && p[1]; p += 2) {
            if (p[0] == '/') { --p; continue; }
            if (!p[2] || p[2] == '/') continue;
            const Vec3 a = c + right * (x + u * (float)(p[0] - '0')) + up * (u * ((float)(p[1] - '0') - 3)),
                b = c + right * (x + u * (float)(p[2] - '0')) + up * (u * ((float)(p[3] - '0') - 3));
            const Vec3 d = normalizeSafe(b - a, up), e = cross(out, d) * w, h = d * w;
            facing(m, out, a - h - e, b + h - e, b + h + e, a - h + e, col);
        }
}
void flatText(SimpleMeshData& m, const Vec3& c, const Vec3& up, float high, float weight, const char* s, const Vec3& col) {
    letters(m, c, cross(kUp, up), up, high, weight, s, col); }

const Livery& liveryOf(int which) {
    static const Livery all[8] = {
        { Vec3(.70f, .70f, .68f), Vec3(.40f, .42f, .44f), Vec3(.03f, .22f, .30f), Vec3(.03f, .30f, .34f), "LARKLINE" }, { Vec3(.70f, .69f, .64f),
            Vec3(.10f, .20f, .42f), Vec3(.66f, .40f, .05f), Vec3(.06f, .15f, .38f), "TIDEWAY" },
        { Vec3(.52f, .54f, .56f), Vec3(.46f, .48f, .50f), Vec3(.60f, .07f, .05f), Vec3(.55f, .05f, .04f), "MERIDIA" }, { Vec3(.72f, .71f, .68f),
            Vec3(.16f, .05f, .07f), Vec3(.52f, .38f, .14f), Vec3(.22f, .05f, .08f), "" },
        { Vec3(.66f, .54f, .10f), Vec3(.68f, .67f, .62f), Vec3(.10f, .20f, .42f), Vec3(.06f, .15f, .38f), "TIDEWAY" }, { Vec3(.70f, .69f, .66f),
            Vec3(.70f, .69f, .66f), Vec3(.55f, .10f, .06f), Vec3(.55f, .10f, .06f), "" },
        { Vec3(.60f, .62f, .64f), Vec3(.60f, .62f, .64f), Vec3(.05f, .24f, .32f), Vec3(.04f, .30f, .36f), "LARKLINE" }, { Vec3(.30f, .45f, .52f),
            Vec3(.62f, .62f, .58f), Vec3(.70f, .69f, .64f), Vec3(.12f, .24f, .32f), "" } };
    return all[which >= 0 && which < 8 ? which : 0];
}
void airframe(NyPart& p, AirKind k, const Livery& l, bool cowls) {
    switch (k) {
    case AirKind::Jet: jet(p, l, cowls); break;
    case AirKind::Prop: prop(p, l); break;
    case AirKind::Business: business(p, l); break;
    case AirKind::Light: lightPlane(p, l); break;
    default: ship(p, l);
    }
}
Vec3 hinge(AirKind k, int leg) {
    const Shape& s = shapeOf(k);
    static const float x[3] = { 2.7f, 1.62f, 1.75f }, y[3] = { 2.0f, 1.62f, 1.10f };
    const int i = std::min((int)k, 2);
    if (leg == 0) return Vec3(0, s.axle - .66f * s.radius, s.noseLeg);
    return Vec3(leg == 1 ? -x[i] : x[i], y[i], 0);
}
void wheels(NyPart& p, AirKind k, int leg) {
    static const float big[3] = { .52f, .42f, .30f }, small_[3] = { .34f, .30f, .22f };
    const int i = std::min((int)k, 2);
    const float r = leg ? big[i] : small_[i], down = hinge(k, leg).y - r, w = .30f * r;
    SimpleMeshData& m = p.of(NySkin::Metal);
    rod(m, Vec3(), Vec3(0, -down, 0), .16f * r + .03f, .12f * r + .02f, kWhite * .8f, 8);
    beam(m, Vec3(0, -.1f, leg ? .45f : -.4f), Vec3(0, -.62f * down, 0), .035f, kAlloy);
    rod(m, Vec3(-2.1f * w, -down, 0), Vec3(2.1f * w, -down, 0), .05f, .05f, kAlloy, 6);
    for (float e : { -1.6f, 1.6f }) tyre(p, Vec3(e * w, -down, 0), r, w * .8f);
    if (leg) return;
    for (float e : { -.16f, .16f }) {                                // the landing lamps
        const float y = -.42f * down;
        block(m, Vec3(e, y, .06f), Vec3(.09f, 0, 0), Vec3(0, .09f, 0), Vec3(0, 0, .05f), kAlloy * .6f);
        facing(p.glow, Vec3(0, 0, 1), Vec3(e - .08f, y - .08f, .115f), Vec3(e + .08f, y - .08f, .115f), Vec3(e + .08f, y + .08f, .115f),
            Vec3(e - .08f, y + .08f, .115f), Vec3(1, .97f, .88f));
    }
}
int engines(AirKind k, Vec3 at[2]) {
    const Shape& s = shapeOf(k);
    if (k == AirKind::Prop) { for (int i = 0; i < 2; ++i) at[i] = Vec3(i ? 4.15f : -4.15f, s.axle + s.radius + .06f, 4.45f); return 2; }
    if (k == AirKind::Light) { at[0] = Vec3(0, s.axle - .12f, 2.43f); return 1; }
    if (k == AirKind::Airship) { for (int i = 0; i < 2; ++i) at[i] = Vec3(i ? 2.3f : -2.3f, -7.5f, -.78f); return 2; }
    return 0;
}
void propeller(NyPart& p, AirKind k) {
    const int n = k == AirKind::Prop ? 6 : k == AirKind::Light ? 2 : 3;
    const float r = k == AirKind::Prop ? 1.92f : k == AirKind::Light ? .92f : .95f, hub = k == AirKind::Prop ? .28f : .14f;
    SimpleMeshData& m = p.of(NySkin::Metal);
    spindle(m, Vec3(), { { 0, hub, 0 }, { .9f * hub, .85f * hub, 0 }, { 2.1f * hub, .004f, 0 } }, 10,
        [](float, float) { return Vec3(.6f, .6f, .58f); });
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / (float)n;
        const Vec3 o(std::sin(a), std::cos(a), 0), t(std::cos(a), -std::sin(a), 0), z(0, 0, 1), f = z * (.6f * hub);
        const Vec3 b0 = o * (.8f * hub) + f, b1 = o * (.55f * r) + f, b2 = o * (.9f * r) + f, b3 = o * r + f;
        const Vec3 w0 = (t + z * .9f) * (.05f * r), w1 = (t + z * .5f) * (.065f * r), w2 = (t + z * .25f) * (.045f * r), w3 = w2 * .8f;
        for (float e : { 1.0f, -1.0f }) {
            facing(m, z * e, b0 - w0, b0 + w0, b1 + w1, b1 - w1, kSoot * 1.4f);
            facing(m, z * e, b1 - w1, b1 + w1, b2 + w2, b2 - w2, kSoot * 1.4f);
            facing(m, z * e, b2 - w2, b2 + w2, b3 + w3, b3 - w3, kYellow);
        }
    }
}

// ==================================== on wheels =================================
void slabbed(SimpleMeshData& m, const std::vector<Vec3>& side, float half, const Vec3& col) {
    Vec3 mid;
    for (const Vec3& q : side) mid += q;
    mid = mid * (1.0f / (float)side.size());
    const Vec3 X(1, 0, 0);
    for (size_t i = 0; i < side.size(); ++i) {
        const Vec3 a = side[i], b = side[(i + 1) % side.size()];
        Vec3 out = cross(X, b - a);
        if (dot(out, (a + b) * .5f - mid) < 0) out = -out;
        facing(m, out, a - X * half, a + X * half, b + X * half, b - X * half, col);
        for (float k : { 1.0f, -1.0f }) tri(m, X * k, mid + X * (half * k), a + X * (half * k), b + X * (half * k), col * .94f);
    }
}
void tyre(NyPart& p, const Vec3& c, float r, float half) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    rod(m, c - Vec3(half, 0, 0), c + Vec3(half, 0, 0), r, r, kRubber, 12);
    for (float e : { -1.0f, 1.0f }) rod(m, c + Vec3(e * half, 0, 0), c + Vec3(e * (half + .012f), 0, 0), .52f * r, .46f * r, kAlloy * .8f, 8);
}
namespace {
Vec3 P(float z, float y) { return Vec3(0, y, z); }
void lamps(NyPart& p, float half, float front, float back, float y) {
    for (float e : { -1.0f, 1.0f }) { light(p, Vec3(e * half, y, front), .07f, Vec3(1, .95f, .8f)); light(p, Vec3(e * half, y, back), .06f,
        Vec3(1, .08f, .05f)); }
}
void fourTyres(NyPart& p, float half, float front, float back, float r) { for (float e : { -1.0f, 1.0f }) for (float z : { front, back }) tyre(p,
    Vec3(e * half, r, z), r, .11f); }
void flasher(NyPart& p, const Vec3& c) { rod(p.glow, c, c + kUp * .14f, .07f, .06f, Vec3(1.0f, .45f, .05f), 7); }
}
void tug(NyPart& p) {                                                // low and long, a bar out in front of it
    SimpleMeshData& m = p.of(NySkin::Metal);
    slabbed(m, { P(-2.1f, .28f), P(1.9f, .28f), P(2.1f, .55f), P(2.0f, .95f), P(-1.5f, 1.02f), P(-2.1f, .90f) }, 1.15f, kYellow);
    slabbed(m, { P(-1.4f, 1.0f), P(.0f, .98f), P(-.15f, 1.72f), P(-1.25f, 1.72f) }, .62f, kGlass * 1.4f);
    block(m, Vec3(0, 1.75f, -.7f), Vec3(.68f, 0, 0), Vec3(0, .035f, 0), Vec3(0, 0, .62f), kWhite);
    for (float e : { -1.0f, 1.0f }) facing(m, Vec3(e, 0, 0), Vec3(e * 1.165f, .34f, -1.9f), Vec3(e * 1.165f, .34f, 1.8f), Vec3(e * 1.165f, .48f,
        1.8f), Vec3(e * 1.165f, .48f, -1.9f), kSoot);
    fourTyres(p, 1.10f, 1.25f, -1.3f, .40f);
    rod(m, P(2.0f, .42f), P(4.4f, .36f), .06f, .05f, kSafety, 6);
    flasher(p, P(-.7f, 1.78f));
    lamps(p, .85f, 2.08f, -2.11f, .72f);
}
void stairsTruck(NyPart& p, float high) {                            // backs away along -z; its landing at z -.7 to 1
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float foot = -4.9f;
    const int n = std::max(5, (int)std::lround((high - .1f) / .2f));
    for (int i = 0; i < n; ++i) {
        const float z = lerpf(foot, -.6f, (float)i / (float)n), y = high * (float)(i + 1) / (float)n;
        block(m, P(z + .2f, y - .02f), Vec3(.62f, 0, 0), Vec3(0, .02f, 0), Vec3(0, 0, .22f), kAlloy * .8f);
    }
    block(m, P(.15f, high - .05f), Vec3(.80f, 0, 0), Vec3(0, .05f, 0), Vec3(0, 0, .82f), kAlloy);
    for (float e : { -.68f, .68f }) {
        beam(m, Vec3(e, .1f, foot), Vec3(e, high - .12f, -.6f), .07f, kWhite); beam(m, Vec3(e, 1.05f, foot), Vec3(e, high + .95f, -.6f), .025f,
            kYellow); beam(m, Vec3(e, high + .95f, -.6f), Vec3(e, high + .95f, .9f), .025f, kYellow);
        for (float z : { foot, -2.8f, -.6f, .85f }) { const float y = z >= -.6f ? high : lerpf(0, high, (z - foot) / (-.6f - foot));
            beam(m, Vec3(e, y, z), Vec3(e, y + .95f, z), .022f, kYellow); }
        beam(m, Vec3(e, .5f, -.1f), Vec3(e, high - .1f, .6f), .05f, kWhite); beam(m, Vec3(e, .5f, .6f), Vec3(e, high - .1f, -.1f), .05f, kWhite);
    }
    block(m, P(-1.6f, .52f), Vec3(.75f, 0, 0), Vec3(0, .10f, 0), Vec3(0, 0, 2.3f), Vec3(.08f, .20f, .30f));
    fourTyres(p, .78f, .1f, -3.0f, .34f);
    flasher(p, Vec3(.62f, high + .98f, .8f));
}
void tractor(NyPart& p) {
    SimpleMeshData &m = p.of(NySkin::Metal), &c = p.of(NySkin::Plaster);
    const Vec3 red(.58f, .16f, .05f);
    slabbed(m, { P(-1.2f, .30f), P(1.25f, .30f), P(1.3f, .62f), P(-1.2f, .62f) }, .62f, red);
    slabbed(m, { P(.25f, .62f), P(1.3f, .62f), P(1.24f, .84f), P(.35f, .95f) }, .58f, red);
    slabbed(m, { P(-1.2f, .62f), P(-.72f, .62f), P(-.86f, 1.02f), P(-1.2f, 1.02f) }, .58f, kSoot * 1.5f);
    for (float e : { -.52f, .52f }) for (float z : { -.95f, .32f }) beam(m, Vec3(e, .9f, z), Vec3(e, 1.75f, z), .025f, kSoot);
    block(m, P(-.3f, 1.78f), Vec3(.64f, 0, 0), Vec3(0, .03f, 0), Vec3(0, 0, .85f), kWhite);
    // Its driver: overalls, a cap, hands to the wheel.
    block(c, P(-.42f, .96f), Vec3(.20f, 0, 0), Vec3(0, .28f, 0), Vec3(0, 0, .12f), kSafety); ball(c, P(-.38f, 1.38f), Vec3(.10f, .13f, .11f),
        Vec3(.42f, .27f, .19f), 5, 7);
    for (float e : { -.2f, .2f }) beam(c, Vec3(e, 1.12f, -.36f), Vec3(e * .8f, .98f, .12f), .05f, kSafety);
    fourTyres(p, .58f, .85f, -.75f, .30f);
    lamps(p, .45f, 1.29f, -1.21f, .50f);
}
void cart(NyPart& p, uint32_t seed) {
    SimpleMeshData &m = p.of(NySkin::Metal), &c = p.of(NySkin::Plaster);
    static const Vec3 bag[6] = { { .10f, .12f, .20f }, { .42f, .06f, .05f }, { .20f, .22f, .20f }, { .36f, .24f, .12f }, { .06f, .06f, .07f },
        { .10f, .30f, .32f } };
    block(m, P(0, .46f), Vec3(.70f, 0, 0), Vec3(0, .05f, 0), Vec3(0, 0, 1.15f), kAlloy * .7f);
    beam(m, P(1.1f, .42f), P(1.85f, .40f), .03f, kSoot);
    for (float e : { -.67f, .67f }) for (float z : { -1.1f, 1.1f }) beam(m, Vec3(e, .5f, z), Vec3(e, 1.62f, z), .025f, kAlloy);
    block(m, P(0, 1.65f), Vec3(.74f, 0, 0), Vec3(0, .025f, 0), Vec3(0, 0, 1.2f), Vec3(.10f, .22f, .32f));
    for (int j = 0; j < 2; ++j) for (int i = 0; i < 4; ++i) for (float e : { -.33f, .33f }) {
        if (rnd(seed) < .16f) continue;
        const float h = pick(seed, .15f, .21f), x = pick(seed, -.03f, .03f), hx = pick(seed, .24f, .30f), hz = pick(seed, .18f, .24f);
        block(c, Vec3(e + x, .52f + .43f * (float)j + h, -.80f + .53f * (float)i), Vec3(hx, 0, 0), Vec3(0, h, 0), Vec3(0, 0, hz), bag[dice(seed, 6)]);
    }
    fourTyres(p, .60f, .8f, -.8f, .24f);
}
void motorCar(NyPart& p, const Vec3& paint, bool taxi) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    slabbed(m, { P(-2.25f, .32f), P(2.2f, .32f), P(2.28f, .62f), P(1.1f, .88f), P(-1.95f, .92f), P(-2.28f, .74f) }, .90f, paint);
    slabbed(m, { P(-1.55f, .88f), P(1.05f, .86f), P(.35f, 1.40f), P(-1.05f, 1.42f) }, .76f, kGlass * 1.3f);
    block(m, P(-.36f, 1.43f), Vec3(.70f, 0, 0), Vec3(0, .025f, 0), Vec3(0, 0, .74f), paint);
    for (float e : { -.765f, .765f }) beam(m, Vec3(e, .88f, -.25f), Vec3(e, 1.42f, -.32f), .04f, paint);
    // There are eighty of these about: plain wheels, one disc each.
    for (float e : { -1.0f, 1.0f }) for (float z : { 1.38f, -1.36f }) { rod(m, Vec3(e * .73f, .32f, z), Vec3(e * .95f, .32f, z), .32f, .32f, kRubber,
        8); facing(m, Vec3(e, 0, 0), Vec3(e * .953f, .20f, z - .12f), Vec3(e * .953f, .20f, z + .12f), Vec3(e * .953f, .44f, z + .12f),
        Vec3(e * .953f, .44f, z - .12f), kAlloy * .8f); }
    for (float e : { -.66f, .66f }) for (float s : { 1.0f, -1.0f }) { const float z = s > 0 ? 2.295f : -2.29f;
        facing(p.glow, Vec3(0, 0, s), Vec3(e - .12f, .58f, z), Vec3(e + .12f, .58f, z), Vec3(e + .12f, .68f, z), Vec3(e - .12f, .68f, z),
        s > 0 ? Vec3(1, .95f, .8f) : Vec3(1, .08f, .05f)); }
    if (!taxi) return;
    block(p.glow, P(-.3f, 1.54f), Vec3(.24f, 0, 0), Vec3(0, .08f, 0), Vec3(0, 0, .09f), Vec3(1, .85f, .5f));
    for (float e : { -1.0f, 1.0f }) for (int i = 1; i < 12; i += 2) { const float z = -1.8f + .3f * (float)i;
        facing(m, Vec3(e, 0, 0), Vec3(e * .912f, .66f, z), Vec3(e * .912f, .66f, z + .3f), Vec3(e * .912f, .74f, z + .3f), Vec3(e * .912f, .74f, z),
        kSoot); }
}
}}} // namespace pm::queenspart::air
