// NyElevatedStation.cpp - a station of the elevated railway: a stair from each
// pavement to a wooden house slung under the tracks, turnstiles, a second stair
// up to each platform, and the platforms with their iron canopies.
//
// The way up is the plan of it. A stair climbs north outside the columns to the
// mezzanine's south door; past the turnstiles the north door leads to the next
// stair, which climbs on north to the platform. So no stair needs a hole in a
// platform, and the pavement under the second one stays free.
#include "NyElevatedKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nyel {
using namespace nymesh;
using namespace paint;
namespace {
const Vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
constexpr float kCanopyHalf = 36.0f;       // the canopy covers the middle of a platform
constexpr float kBay = 4.5f;
constexpr float kDoor = 1.7f;              // the mezzanine's doorways
constexpr float kOut0 = kStair0 - 0.04f, kOut1 = kStair1 + 0.04f;   // the stairs' two railings

Vec3 at(float s, float off, float y, float z) { return Vec3(kX + s * off, y, z); }

// A box given by its two corners.
void slab(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& col, const Vec3* roof = nullptr) {
    const Vec3 lo = minV(a, b), hi = maxV(a, b);
    box(m, (lo + hi) * 0.5f, (hi - lo) * 0.5f, col, roof);
}
void slabSolid(Kit& k, const Vec3& a, const Vec3& b, Surface s) {
    const Vec3 lo = minV(a, b), hi = maxV(a, b);
    k.out.solid((lo + hi) * 0.5f, (hi - lo) * 0.5f, s);
}

// A wall of the kind both the mezzanine and the platforms have: a dado of
// matched boards, posts, dark panes with glazing bars, coloured lights on top.
void screen(Kit& k, const Vec3& a, const Vec3& b, float high) {
    const Vec3 d = normalizeSafe(b - a, Z), side = cross(Y, d);
    const float len = length(b - a), dado = 1.0f, lights = high - 0.42f;
    const int n = std::max(1, (int)std::lround(len / 2.2f));
    SimpleMeshData& w = k.base.at(a).of(NySkin::Wood);
    SimpleMeshData& f = k.fine.at(a).of(NySkin::Wood);
    const Vec3 mid = (a + b) * 0.5f;
    auto plank = [&](SimpleMeshData& m, float y0, float y1, float thick, const Vec3& col) {
        block(m, mid + Y * (0.5f * (y0 + y1)), d * (0.5f * len), Y * (0.5f * (y1 - y0)), side * thick, col);
    };
    plank(w, 0.0f, dado, 0.045f, kMaroon);
    plank(f, high - 0.09f, high, 0.075f, kMaroon);
    plank(f, dado, dado + 0.06f, 0.075f, kCream);
    plank(f, lights - 0.03f, lights + 0.03f, 0.05f, kCream);
    // The panes in one sheet: seen from both sides, set back behind the bars.
    bar(k.base.at(a).of(NySkin::Metal), a + Y * (0.5f * (dado + high)), b + Y * (0.5f * (dado + high)), side * 0.012f, Y * (0.5f * (high - dado) - 0.05f), kPane);
    static const Vec3 kLight[3] = { { .30f, .09f, .05f }, { .34f, .25f, .06f }, { .06f, .20f, .16f } };
    for (int i = 0; i <= n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n);
        bar(f, p, p + Y * high, d * 0.05f, side * 0.07f, kCream);
        if (i == n) break;
        const Vec3 q = lerp(a, b, ((float)i + 0.5f) / (float)n);
        for (float s : { -0.02f, 0.02f }) {
            const Vec3 o = side * s;
            facing(f, o, q + o - d * 0.02f + Y * (dado + 0.06f), q + o + d * 0.02f + Y * (dado + 0.06f), q + o + d * 0.02f + Y * (high - 0.09f), q + o - d * 0.02f + Y * (high - 0.09f), kCream);
            for (int j = 0; j < 3; ++j) {
                const float u0 = (float)j / 3.0f, u1 = (float)(j + 1) / 3.0f;
                const Vec3 e = lerp(p, lerp(a, b, (float)(i + 1) / (float)n), u0) + side * (s * 0.8f), h = lerp(p, lerp(a, b, (float)(i + 1) / (float)n), u1) + side * (s * 0.8f);
                facing(k.close.at(a).of(NySkin::Metal), o, e + Y * (lights + 0.03f), h + Y * (lights + 0.03f), h + Y * (high - 0.09f), e + Y * (high - 0.09f), kLight[(i + j) % 3]);
            }
            // The dado's panels.
            const Vec3 t = side * (s > 0 ? 0.06f : -0.06f);
            for (float e : { -1.0f, 1.0f })
                strap(k.close.at(a).of(NySkin::SignBoard), q + t + d * (e * 0.62f) + Y * 0.12f, q + t + d * (e * 0.62f) + Y * 0.88f, d * 0.02f, kCream * 0.55f);
        }
    }
}

// A name board: enamel, a frame, and letters that read from the side it faces.
void board(Kit& k, const char* text, const Vec3& c, const Vec3& out, float high) {
    const Vec3 r = cross(Y, -out);
    const float w = 0.5f * lettersWide(text, high) + 0.35f * high;
    block(k.fine.at(c).of(NySkin::Enamel), c, r * (w + 0.05f), Y * (0.95f * high), out * 0.02f, kCream);
    SimpleMeshData& m = k.close.at(c).of(NySkin::Metal);
    const Vec3 f = c + out * 0.032f;
    facing(m, out, f - r * w - Y * (0.85f * high), f + r * w - Y * (0.85f * high), f + r * w + Y * (0.85f * high), f - r * w + Y * (0.85f * high), kSign);
    letters(m, text, c + out * 0.044f, out, high, kWhite);
}

// A lamp under a canopy: an enamel shade and the globe in it.
void pendant(Kit& k, const Vec3& hook, float drop, bool light) {
    NyPart& p = k.close.at(hook);
    const Vec3 c = hook - Y * drop;
    rod(p.of(NySkin::Metal), c + Y * 0.1f, hook, 0.015f, 0.015f, kSteelDark, 4);
    lathe(p.of(NySkin::Brushed), c, { { 0.24f, -0.02f }, { 0.17f, 0.07f }, { 0.05f, 0.13f } }, kSteel, 8);
    lathe(p.of(NySkin::Enamel), c, { { 0.17f, 0.065f }, { 0.235f, -0.02f } }, kWhite, 8);
    ball(p.glow, c - Y * 0.03f, Vec3(0.09f, 0.10f, 0.09f), kWarm, 4, 7);
    if (light) {
        CityLamp l;
        l.pos = c - Y * 0.15f; l.color = Vec3(1.0f, .76f, .48f); l.intensity = 120.0f; l.range = 13.0f; l.outerDeg = 66.0f;
        k.out.lamps.push_back(l);
    }
}

// ================================= stairs ====================================
// `rises` risers from (z, y) northwards; the last one ends on the floor beyond.
// Every tread is a box of its own, and each begins where the one before ends.
void flight(Kit& k, float s, float z, float y, int treads, float rise) {
    const float w0 = kStair0 - 0.01f, w1 = kStair1 + 0.01f;
    for (int i = 0; i < treads; ++i) {
        const float top = y + rise * (float)(i + 1), z0 = z + kRun * (float)i, z1 = z0 + kRun;
        const float under = std::max(top - 0.34f, 0.0f);
        slabSolid(k, at(s, w0, under, z0), at(s, w1, top, z1), Surface::Metal);
        slab(k.fine.at(at(s, 9, 0, z)).of(NySkin::Planks), at(s, w0, top - 0.045f, z0 - 0.025f), at(s, w1, top, z1), kPlank);
        SimpleMeshData& m = k.fine.at(at(s, 9, 0, z)).of(NySkin::Metal);
        strap(m, at(s, w0, top - 0.115f, z0 + 0.01f), at(s, w1, top - 0.115f, z0 + 0.01f), Y * (0.5f * rise - 0.024f), kSteelDark);
        strap(m, at(s, w0, top - 0.02f, z0 - 0.03f), at(s, w1, top - 0.02f, z0 - 0.03f), Y * 0.018f, kRailHead);
    }
}

// Both railings and both strings along a length of stair or landing.
void sides(Kit& k, float s, const Vec3& from, const Vec3& to, bool inner = true) {
    for (float off : { kOut0, kOut1 }) {
        if (off == kOut0 && !inner) continue;
        const Vec3 a(kX + s * off, from.y, from.z), b(kX + s * off, to.y, to.z);
        railing(k, a, b, 1.0f, 1.1f, kSteel);
        railingSolid(k, a, b, 1.0f);
        bar(k.base.at(a).of(NySkin::Brushed), a - Y * 0.08f, b - Y * 0.08f, X * 0.035f, Y * 0.17f, kSteel);
    }
}

// The little roof that follows a stair: a sheet of iron on hoops.
void stairRoof(Kit& k, float s, const Vec3& from, const Vec3& to, bool open) {
    const float x0 = 8.22f, x1 = 9.98f;
    const Vec3 up = Y * 2.45f, d = normalizeSafe(to - from, Z), n = normalize(cross(d, X));
    const Vec3 lift = n * (n.y < 0 ? -1.0f : 1.0f);
    const Vec3 a = at(s, 0.5f * (x0 + x1), from.y, from.z) + up, b = at(s, 0.5f * (x0 + x1), to.y, to.z) + up;
    block(k.base.at(a).of(NySkin::Metal), (a + b) * 0.5f, X * (0.5f * (x1 - x0)), lift * 0.025f, (b - a) * 0.5f, Vec3(.13f, .20f, .175f));
    SimpleMeshData& f = k.fine.at(a).of(NySkin::Metal);
    for (int i = 1; i < 6; ++i) {
        const Vec3 o = X * ((x1 - x0) * ((float)i / 6.0f - 0.5f)) + lift * 0.04f;
        bar(f, a + o, b + o, X * 0.018f, lift * 0.018f, Vec3(.10f, .155f, .135f));
    }
    const int posts = std::max(1, (int)std::lround(length(b - a) / 2.6f));
    for (int i = open ? 0 : 1; i <= posts; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)posts);
        for (float off : { kOut0, kOut1 }) {
            const float in = off == kOut0 ? s : -s;
            const Vec3 top(kX + s * off, p.y - 0.03f, p.z);
            bar(f, top - Y * 1.42f, top, X * 0.025f, Z * 0.025f, kSteel);
            hoop(f, top + Vec3(in * 0.42f, -0.42f, 0), X * -in, Y, 0.40f, 0.0f, HALF_PI, 4, Z * 0.025f, kSteel);
        }
    }
}

// A floor outside the columns on two posts of its own.
void landing(Kit& k, float s, float z0, float z1, float y) {
    slabSolid(k, at(s, kBack, y - 0.2f, z0), at(s, kOut1 + 0.05f, y, z1), Surface::Wood);
    slab(k.base.at(at(s, 9, 0, z0)).of(NySkin::Planks), at(s, kBack, y - 0.08f, z0), at(s, kOut1 + 0.05f, y, z1), kPlank);
    SimpleMeshData& m = k.base.at(at(s, 9, 0, z0)).of(NySkin::Metal);
    for (float z : { z0 + 0.06f, z1 - 0.06f }) bar(m, at(s, kBack, y - 0.16f, z), at(s, kOut1 + 0.05f, y - 0.16f, z), Z * 0.05f, Y * 0.08f, kSteel);
    // The inner side rests on the steel; both posts stand at the outer edge, clear
    // of the carts and news stands along the kerb.
    for (float z : { z0 + 0.2f, z1 - 0.2f }) {
        const Vec3 p = at(s, kOut1 - 0.05f, 0, z);
        bar(m, p + Y * 0.3f, p + Y * (y - 0.1f), X * 0.07f, Z * 0.07f, kSteel);
        box(k.base.at(p).of(NySkin::BoardConcrete), p + Y * 0.15f, Vec3(0.17f, 0.18f, 0.17f), kConcrete);
        k.out.solid(p + Y * (0.5f * y - 0.1f), Vec3(0.09f, 0.5f * y - 0.1f, 0.09f), Surface::Metal);
    }
}

void fence(Kit& k, const Vec3& a, const Vec3& b, float high = 1.0f) { railing(k, a, b, high, 1.1f, kSteel); railingSolid(k, a, b, high); }

void stairs(const StationPlan& p, Kit& k, float s, const char* name) {
    const float foot = p.foot(), halfUp = foot + 15.0f * kRun, yHalf = 15.0f * kRiseA;
    // ---- pavement to mezzanine ------------------------------------------------
    flight(k, s, foot, 0.0f, 15, kRiseA);
    // The landing half way is the sixteenth tread, a deep one.
    const float rest = halfUp + kRest, yRest = yHalf + kRiseA;
    slabSolid(k, at(s, kStair0 - 0.01f, yRest - 0.3f, halfUp), at(s, kStair1 + 0.01f, yRest, rest), Surface::Metal);
    slab(k.fine.at(at(s, 9, 0, halfUp)).of(NySkin::Planks), at(s, kStair0 - 0.01f, yRest - 0.05f, halfUp - 0.025f), at(s, kStair1 + 0.01f, yRest, rest), kPlank);
    flight(k, s, rest, yRest, kRisesA - 17, kRiseA);
    const Vec3 a = at(s, 0, 0, foot), b = at(s, 0, yRest, halfUp), c = at(s, 0, yRest, rest), d = at(s, 0, kMezzY, p.mz0);
    sides(k, s, a, b); sides(k, s, b, c); sides(k, s, c, d);
    stairRoof(k, s, a, b, true); stairRoof(k, s, b, c, false); stairRoof(k, s, c, d, false);
    // ---- the two landings beside the mezzanine ----------------------------------
    const float z1 = p.mz0 + kLanding, z2 = p.mz1 - kLanding, z3 = p.top(), z4 = z3 + 1.6f;
    landing(k, s, p.mz0, z1, kMezzY);
    fence(k, at(s, kBack + 0.05f, kMezzY, p.mz0 + 0.04f), at(s, kOut0, kMezzY, p.mz0 + 0.04f));
    fence(k, at(s, kBack + 0.05f, kMezzY, z1 - 0.04f), at(s, kOut1, kMezzY, z1 - 0.04f));
    sides(k, s, at(s, 0, kMezzY, p.mz0), at(s, 0, kMezzY, z1), false);
    stairRoof(k, s, d, at(s, 0, kMezzY, z1), false);
    landing(k, s, z2, p.mz1, kMezzY);
    fence(k, at(s, kBack + 0.05f, kMezzY, p.mz1 - 0.04f), at(s, kOut0, kMezzY, p.mz1 - 0.04f));
    fence(k, at(s, kBack + 0.05f, kMezzY, z2 + 0.04f), at(s, kOut1, kMezzY, z2 + 0.04f));
    sides(k, s, at(s, 0, kMezzY, z2), at(s, 0, kMezzY, p.mz1), false);
    stairRoof(k, s, at(s, 0, kMezzY, z2), at(s, 0, kMezzY, p.mz1), true);
    // ---- mezzanine to platform --------------------------------------------------
    flight(k, s, p.mz1, kMezzY, kRisesB - 1, kRiseB);
    sides(k, s, at(s, 0, kMezzY, p.mz1), at(s, 0, kFloorY, z3));
    stairRoof(k, s, at(s, 0, kMezzY, p.mz1), at(s, 0, kFloorY, z3), false);
    landing(k, s, z3, z4, kFloorY);
    fence(k, at(s, kBack + 0.05f, kFloorY, z3 + 0.04f), at(s, kOut0, kFloorY, z3 + 0.04f));
    fence(k, at(s, kBack + 0.05f, kFloorY, z4 - 0.04f), at(s, kOut1, kFloorY, z4 - 0.04f));
    sides(k, s, at(s, 0, kFloorY, z3), at(s, 0, kFloorY, z4), false);
    stairRoof(k, s, at(s, 0, kFloorY, z3), at(s, 0, kFloorY, z4), false);
    // ---- the entrance ------------------------------------------------------------
    // Newels with green globes, and over the first step the station's name.
    for (float off : { kOut0, kOut1 }) {
        const Vec3 n = at(s, off, 0, foot - 0.06f);
        SimpleMeshData& m = k.fine.at(n).of(NySkin::Metal);
        lathe(m, n, { { 0.13f, 0 }, { 0.13f, 0.18f }, { 0.07f, 0.28f }, { 0.055f, 1.15f }, { 0.10f, 1.22f }, { 0.045f, 1.34f }, { 0.04f, 1.55f }, { 0.09f, 1.62f } }, kSteel, 8);
        ball(k.fine.at(n).glow, n + Y * 1.76f, Vec3(0.15f, 0.15f, 0.15f), Vec3(.30f, .95f, .45f), 6, 10);
        hoop(k.close.at(n).of(NySkin::Metal), n + Y * 1.7f, X, Z, 0.16f, 0, TWO_PI, 10, Y * 0.015f, kSteelDark);
    }
    const Vec3 sign = at(s, 0.5f * (kStair0 + kStair1), 2.86f, foot - 0.10f);
    block(k.fine.at(sign).of(NySkin::Metal), sign, X * 0.86f, Y * 0.32f, Z * 0.03f, kMaroon);
    letters(k.close.at(sign).of(NySkin::Enamel), name, sign + Vec3(0, 0.13f, -0.045f), -Z, 0.20f, kWhite);
    letters(k.close.at(sign).of(NySkin::Enamel), s > 0 ? "UPTOWN TRAINS" : "DOWNTOWN TRAINS", sign + Vec3(0, -0.15f, -0.045f), -Z, 0.125f, kCream);
    hoop(k.close.at(sign).of(NySkin::Brushed), sign + Y * -0.05f, X, Y, 0.88f, 0.45f, PI - 0.45f, 10, Z * 0.04f, kSteel);
    CityLamp l;
    l.pos = sign + Vec3(0, -0.45f, -0.3f); l.color = Vec3(.85f, .95f, .75f); l.intensity = 90.0f; l.range = 10.0f; l.outerDeg = 64.0f;
    k.out.lamps.push_back(l);
}

// ================================ mezzanine ==================================
void turnstile(Kit& k, const Vec3& p) {
    NyPart& f = k.close.at(p);
    SimpleMeshData& m = f.of(NySkin::Metal);
    box(m, p + Y * 0.46f, Vec3(0.12f, 0.46f, 0.45f), Vec3(.16f, .23f, .19f));
    box(m, p + Y * 0.95f, Vec3(0.14f, 0.03f, 0.48f), Vec3(.40f, .38f, .33f));
    box(m, p + Vec3(0, 1.02f, -0.3f), Vec3(0.05f, 0.05f, 0.05f), Vec3(.45f, .36f, .12f));      // the slot
    const Vec3 hub = p + Vec3(0.13f, 0.80f, 0);
    rod(m, hub, hub + X * 0.09f, 0.08f, 0.06f, kRailHead, 8);
    for (int i = 0; i < 3; ++i) {
        const float a = TWO_PI * (float)i / 3.0f;
        rod(m, hub + X * 0.05f, hub + Vec3(i == 0 ? 0.60f : 0.36f, i == 0 ? 0.0f : -0.28f, i == 0 ? 0.0f : 0.40f * std::sin(a)), 0.02f, 0.02f, kRailHead, 6);
    }
    k.out.solid(p + Y * 0.5f, Vec3(0.13f, 0.5f, 0.45f), Surface::Metal);
}

void mezzanine(const StationPlan& p, Kit& k, const char* name) {
    const float z0 = p.mz0, z1 = p.mz1, zm = 0.5f * (z0 + z1), w = kBack;
    const Vec3 c(kX, 0, zm);
    slabSolid(k, Vec3(kX - w, kMezzY - 0.2f, z0), Vec3(kX + w, kMezzY, z1), Surface::Wood);
    // ---- the floor, its joists, a ceiling of boards ------------------------------
    slab(k.base.at(c).of(NySkin::Wood), Vec3(kX - w, kMezzY - 0.07f, z0), Vec3(kX + w, kMezzY, z1), Vec3(.27f, .20f, .14f));
    for (int i = 0; i <= 5; ++i) {
        const float z = lerpf(z0 + 0.06f, z1 - 0.06f, (float)i / 5.0f);
        bar(k.base.at(c).of(NySkin::Brushed), Vec3(kX - w, kMezzY - 0.14f, z), Vec3(kX + w, kMezzY - 0.14f, z), Z * 0.05f, Y * 0.07f, kSteel);
    }
    slab(k.base.at(c).of(NySkin::SignBoard), Vec3(kX - w - 0.15f, kMezzTop, z0 - 0.12f), Vec3(kX + w + 0.15f, kMezzTop + 0.05f, z1 + 0.12f), kCream * 0.9f);
    // Hangers from the cross girders at both ends, with a curve where they meet it.
    for (float z : { z0 - 0.30f, z1 + 0.30f })
        for (float x : { -5.0f, 0.0f, 5.0f })
            bar(k.base.at(c).of(NySkin::Brushed), Vec3(kX + x, kMezzY - 0.2f, z), Vec3(kX + x, kBentLow, z), X * 0.05f, Z * 0.05f, kSteel);
    for (float z : { z0 - 0.15f, z1 + 0.15f })
        for (float x : { -5.0f, 0.0f, 5.0f })
            bar(k.base.at(c).of(NySkin::Brushed), Vec3(kX + x, kMezzY - 0.14f, z - 0.2f), Vec3(kX + x, kMezzY - 0.14f, z + 0.2f), X * 0.05f, Y * 0.05f, kSteel);
    // ---- walls, open at the four doors ---------------------------------------------
    const float high = kMezzTop - kMezzY;
    for (float z : { z0 + 0.08f, z1 - 0.08f }) {
        screen(k, Vec3(kX - w + 0.1f, kMezzY, z), Vec3(kX, kMezzY, z), high);
        screen(k, Vec3(kX, kMezzY, z), Vec3(kX + w - 0.1f, kMezzY, z), high);
        slabSolid(k, Vec3(kX - w, kMezzY, z - 0.07f), Vec3(kX + w, kMezzTop, z + 0.07f), Surface::Wood);
    }
    for (float s : { -1.0f, 1.0f }) {
        const float d0 = z0 + 0.16f + kDoor, d1 = z1 - 0.16f - kDoor;
        screen(k, at(s, w - 0.08f, kMezzY, d0), at(s, w - 0.08f, kMezzY, d1), high);
        slabSolid(k, at(s, w - 0.15f, kMezzY, d0), at(s, w, kMezzTop, d1), Surface::Wood);
        for (float d : { z0 + 0.16f, d1 }) {           // the lintel over each door
            slab(k.fine.at(c).of(NySkin::Wood), at(s, w - 0.15f, kMezzTop - 0.22f, d), at(s, w, kMezzTop, d + kDoor), kMaroon);
            const Vec3 n = at(s, w + 0.02f, kMezzTop - 0.11f, d + 0.5f * kDoor);
            letters(k.close.at(n).of(NySkin::Enamel), d < zm ? "TO TRAINS" : "EXIT", n, X * s, 0.13f, kWhite);
            letters(k.close.at(n).of(NySkin::Enamel), d < zm ? "EXIT" : s > 0 ? "UPTOWN" : "DOWNTOWN", n - X * (s * 0.19f), X * -s, 0.13f, kWhite);
        }
    }
    // ---- the barrier: a booth, turnstiles, an iron fence with a gate standing open --
    NyPart& b = k.fine.at(c);
    const Vec3 booth(kX, kMezzY, zm);
    slab(b.of(NySkin::Wood), booth + Vec3(-1.2f, 0, -0.9f), booth + Vec3(1.2f, 1.02f, 0.9f), kMaroon);
    slab(b.of(NySkin::SignBoard), booth + Vec3(-1.25f, 1.02f, -1.0f), booth + Vec3(1.25f, 1.07f, 1.0f), kCream);
    slab(b.of(NySkin::Metal), booth + Vec3(-1.12f, 1.07f, -0.82f), booth + Vec3(1.12f, 1.95f, 0.82f), kPane);
    slab(b.of(NySkin::Wood), booth + Vec3(-1.25f, 1.95f, -0.95f), booth + Vec3(1.25f, 2.2f, 0.95f), kMaroon);
    for (float x : { -1.14f, -0.38f, 0.38f, 1.14f }) for (float z : { -0.84f, 0.84f })
        bar(b.of(NySkin::SignBoard), booth + Vec3(x, 1.07f, z), booth + Vec3(x, 1.95f, z), X * 0.04f, Z * 0.04f, kCream);
    for (float z : { -1.0f, 1.0f }) letters(k.close.at(c).of(NySkin::Enamel), "TOKENS", booth + Vec3(0, 2.075f, z * 0.965f), Z * z, 0.15f, kWhite);
    box(b.glow, booth + Vec3(0, 1.75f, -0.825f), Vec3(0.9f, 0.05f, 0.012f), kWarm);
    k.out.solid(booth + Y * 1.1f, Vec3(1.2f, 1.1f, 0.9f), Surface::Wood);
    for (float s : { -1.0f, 1.0f }) {
        fence(k, at(s, 1.2f, kMezzY, zm), at(s, 1.75f, kMezzY, zm), 1.2f);
        for (float off : { 1.88f, 2.88f, 3.88f, 4.88f }) turnstile(k, at(s, off, kMezzY, zm));
        fence(k, at(s, 5.02f, kMezzY, zm), at(s, 6.0f, kMezzY, zm), 1.2f);
        railing(k, at(s, 6.04f, kMezzY, zm), at(s, 6.04f, kMezzY, zm + 1.0f), 1.2f, 1.0f, kSteelDark);     // the gate's leaf
        for (float z : { z0 + 1.9f, z1 - 1.9f }) pendant(k, at(s, 4.2f, kMezzTop, z), 0.18f, z < zm);
        // Benches of slats against the end wall, and bills on the boards above.
        for (int i = 0; i < 3; ++i) {
            static const Vec3 kBill[3] = { { .45f, .30f, .08f }, { .10f, .24f, .34f }, { .42f, .12f, .10f } };
            const Vec3 q = at(s, 1.6f + 1.5f * (float)i, kMezzY + 1.42f, z0 + 0.165f);
            slab(k.close.at(q).of(NySkin::Moulded), q - Vec3(0.36f, 0.42f, 0.005f), q + Vec3(0.36f, 0.42f, 0.01f), kWhite);
            slab(k.close.at(q).of(NySkin::Plaster), q + Vec3(-0.30f, -0.20f, 0.01f), q + Vec3(0.30f, 0.36f, 0.022f), kBill[(i + (s > 0 ? 1 : 0)) % 3]);
            letters(k.close.at(q).of(NySkin::Metal), i == 0 ? "RIVERFRONT" : i == 1 ? "THE GREEN" : "UPTOWN", q + Vec3(0, -0.31f, 0.024f), Z, 0.075f, kSteelDark);
        }
    }
    // Under the house, over the avenue: the station's name for whoever drives below.
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 q(kX, kMezzY + 0.52f, s < 0 ? z0 - 0.02f : z1 + 0.02f);
        board(k, name, q, Z * s, 0.42f);
    }
}

// ================================ platforms ==================================
void bench(Kit& k, float s, float z) {
    SimpleMeshData& m = k.close.at(at(s, 6, 0, z)).of(NySkin::Wood);
    SimpleMeshData& i = k.close.at(at(s, 6, 0, z)).of(NySkin::Metal);
    for (int j = 0; j < 4; ++j) slab(m, at(s, 6.62f + 0.12f * (float)j, kFloorY + 0.42f, z - 1.1f), at(s, 6.72f + 0.12f * (float)j, kFloorY + 0.45f, z + 1.1f), kPlank * 0.8f);
    for (int j = 0; j < 3; ++j) slab(m, at(s, 7.09f, kFloorY + 0.55f + 0.13f * (float)j, z - 1.1f), at(s, 7.12f, kFloorY + 0.65f + 0.13f * (float)j, z + 1.1f), kPlank * 0.8f);
    for (float d : { -1.0f, 0.0f, 1.0f }) {
        bar(i, at(s, 6.68f, kFloorY, z + d), at(s, 6.68f, kFloorY + 0.62f, z + d), X * 0.02f, Z * 0.02f, kSteelDark);
        strap(i, at(s, 6.62f, kFloorY + 0.62f, z + d), at(s, 7.12f, kFloorY + 0.62f, z + d), Z * 0.025f, kSteelDark);
        bar(i, at(s, 7.10f, kFloorY, z + d), at(s, 7.14f, kFloorY + 0.95f, z + d), X * 0.015f, Z * 0.02f, kSteelDark);
    }
    k.out.solid(at(s, 6.87f, kFloorY + 0.23f, z), Vec3(0.26f, 0.23f, 1.1f), Surface::Wood);
}

void platform(const StationPlan& p, const Plan& plan, Kit& k, float s, const char* name) {
    const float z0 = p.z - kPlatformHalf, z1 = p.z + kPlatformHalf;
    // ---- the floor ------------------------------------------------------------------
    for (int i = 0; i < 2; ++i) slabSolid(k, at(s, kEdge, kFloorY - 0.25f, i ? p.z : z0), at(s, kBack, kFloorY, i ? z1 : p.z), Surface::Wood);
    uint32_t rng = 0x51u + (uint32_t)p.street * 977u + (s > 0 ? 31u : 0u);
    auto rnd = [&] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; };
    for (int i = 0; i < 4; ++i) {
        const float a = lerpf(z0, z1, 0.25f * (float)i), b = lerpf(z0, z1, 0.25f * (float)(i + 1));
        NyPart& part = k.base.at(at(s, 5, 0, 0.5f * (a + b)));
        SimpleMeshData& m = part.of(NySkin::Metal);
        for (float off : { kEdge + 0.25f, 5.4f, kBack - 0.15f }) bar(m, at(s, off, kFloorY - 0.24f, a), at(s, off, kFloorY - 0.24f, b), X * 0.07f, Y * 0.16f, kSteel);
        SimpleMeshData& w = part.of(NySkin::Wood);
        facing(w, -Y, at(s, kEdge, kFloorY - 0.08f, a), at(s, kBack, kFloorY - 0.08f, a), at(s, kBack, kFloorY - 0.08f, b), at(s, kEdge, kFloorY - 0.08f, b), kPlank * 0.7f);
        for (float off : { kEdge, kBack }) facing(w, X * (off == kEdge ? -s : s), at(s, off, kFloorY - 0.08f, a), at(s, off, kFloorY - 0.08f, b), at(s, off, kFloorY, b), at(s, off, kFloorY, a), kPlank * 0.7f);
        // Bays of boards, no two weathered alike, and a pale strip along the edge.
        const int n = 14;
        for (int j = 0; j < n; ++j) {
            const float u = lerpf(a, b, (float)j / (float)n), v = lerpf(a, b, (float)(j + 1) / (float)n);
            const Vec3 col = kPlank * (0.80f + 0.35f * rnd());
            facing(w, Y, at(s, kEdge + 0.45f, kFloorY, u), at(s, kBack, kFloorY, u), at(s, kBack, kFloorY, v), at(s, kEdge + 0.45f, kFloorY, v), col);
        }
        facing(w, Y, at(s, kEdge, kFloorY, a), at(s, kEdge + 0.45f, kFloorY, a), at(s, kEdge + 0.45f, kFloorY, b), at(s, kEdge, kFloorY, b), Vec3(.58f, .47f, .16f));
    }
    for (float z : { z0, z1 }) facing(k.base.at(at(s, 5, 0, z)).of(NySkin::Planks), Z * (z == z0 ? -1.0f : 1.0f), at(s, kEdge, kFloorY - 0.08f, z), at(s, kBack, kFloorY - 0.08f, z), at(s, kBack, kFloorY, z), at(s, kEdge, kFloorY, z), kPlank * 0.7f);
    // Posts and beams up from the viaduct's bents.
    for (float z : plan.bents) {
        if (z < z0 || z > z1) continue;
        SimpleMeshData& m = k.base.at(at(s, 5, 0, z)).of(NySkin::Metal);
        bar(m, at(s, kEdge + 0.1f, 9.60f, z), at(s, kBack, 9.60f, z), Z * 0.08f, Y * 0.10f, kSteel);
        for (float off : { kEdge + 0.7f, kBack - 0.15f }) bar(m, at(s, off, kBentTop, z), at(s, off, 9.52f, z), X * 0.08f, Z * 0.08f, kSteel);
        SimpleMeshData& f = k.fine.at(at(s, 5, 0, z)).of(NySkin::Metal);
        strap(f, at(s, kEdge + 0.7f, kBentTop, z), at(s, kBack - 0.15f, 9.5f, z), Y * 0.05f, kSteelDark);
        strap(f, at(s, kBack - 0.15f, kBentTop, z + 0.02f), at(s, kEdge + 0.7f, 9.5f, z + 0.02f), Y * 0.05f, kSteelDark);
    }
    // ---- the back: screens under the canopy, railings beyond, open at the stair -------
    const float gap0 = p.top() + 0.08f, gap1 = p.top() + 1.52f, c0 = p.z - kCanopyHalf, c1 = p.z + kCanopyHalf;
    auto run = [&](float a, float b, bool glazed) {
        if (b - a < 0.3f) return;
        const Vec3 u = at(s, kBack - 0.09f, kFloorY, a), v = at(s, kBack - 0.09f, kFloorY, b);
        if (!glazed) { railing(k, u, v, 1.15f, 1.3f, kSteel); return; }
        const int n = std::max(1, (int)std::ceil((b - a) / 20.0f));
        for (int i = 0; i < n; ++i) screen(k, lerp(u, v, (float)i / (float)n), lerp(u, v, (float)(i + 1) / (float)n), 2.25f);
    };
    run(z0, std::min(c0, gap0), false); run(c0, std::min(c1, gap0), true); run(std::max(c0, gap1), c1, true); run(std::max(c1, gap1), z1, false);
    slabSolid(k, at(s, kBack - 0.16f, kFloorY, z0), at(s, kBack, kFloorY + 2.2f, gap0), Surface::Wood);
    slabSolid(k, at(s, kBack - 0.16f, kFloorY, gap1), at(s, kBack, kFloorY + 2.2f, z1), Surface::Wood);
    for (float z : { z0 + 0.05f, z1 - 0.05f }) fence(k, at(s, kEdge + 0.1f, kFloorY, z), at(s, kBack - 0.1f, kFloorY, z), 1.15f);
    // ---- the canopy ---------------------------------------------------------------------
    const float yBack = kFloorY + 2.95f, yEdge = kFloorY + 3.45f, rBack = 7.85f, rEdge = kEdge - 0.10f;
    const int bays = (int)std::lround(2.0f * kCanopyHalf / kBay);
    for (int i = 0; i <= bays; ++i) {
        const float z = c0 + kBay * (float)i;
        const Vec3 foot = at(s, kBack - 0.09f, kFloorY, z);
        SimpleMeshData& m = k.base.at(foot).of(NySkin::Metal);
        SimpleMeshData& f = k.fine.at(foot).of(NySkin::Metal);
        if (z < gap0 - 0.1f || z > gap1 + 0.1f) lathe(f, foot, { { 0.12f, 0 }, { 0.07f, 0.35f }, { 0.055f, 2.35f }, { 0.11f, 2.45f }, { 0.06f, 2.96f } }, kSteel, 6);
        // The rafter, its curved bracket and the scrolls that fill the corner.
        bar(m, at(s, rBack, yBack - 0.07f, z), at(s, rEdge, yEdge - 0.07f, z), Z * 0.04f, Y * 0.055f, kSteel);
        const float r = 1.35f;
        const Vec3 cc = at(s, kBack - 0.09f - r, kFloorY + 1.72f, z);
        hoop(f, cc, X * s, Y, r, 0.12f, HALF_PI, 6, Z * 0.035f, kSteel);
        SimpleMeshData& curl = k.close.at(foot).of(NySkin::Metal);
        hoop(curl, at(s, 6.72f, kFloorY + 2.62f, z), X, Y, 0.21f, 0, TWO_PI, 7, Z * 0.025f, kSteel);
        hoop(curl, at(s, 6.97f, kFloorY + 2.24f, z), X, Y, 0.11f, 0, TWO_PI, 5, Z * 0.02f, kSteel);
        hoop(curl, at(s, 6.22f, kFloorY + 2.95f, z), X, Y, 0.10f, 0, TWO_PI, 5, Z * 0.02f, kSteel);
        if (i == bays) break;
        // The sheet iron of the roof, four bays at a time, and a gutter along each edge.
        if (i % 4 == 0) {
            const float len = 4.0f * kBay;
            const Vec3 a = at(s, rBack, yBack, z + 0.5f * len), b = at(s, rEdge, yEdge, z + 0.5f * len), along = (b - a) * 0.5f;
            const Vec3 up = cross(along, Z) * (cross(along, Z).y < 0 ? -1.0f : 1.0f);
            block(k.base.at((a + b) * 0.5f).of(NySkin::Metal), (a + b) * 0.5f, along, normalize(up) * 0.025f, Z * (0.5f * len), Vec3(.13f, .20f, .175f));
            for (const Vec3& e : { a, b }) bar(k.base.at(e).of(NySkin::Brushed), e - Z * (0.5f * len), e + Z * (0.5f * len), X * 0.035f, Y * 0.06f, kSteel);
        }
        // One bay of it: boards beneath, standing seams above.
        const Vec3 a = at(s, rBack, yBack, z + 0.5f * kBay), b = at(s, rEdge, yEdge, z + 0.5f * kBay);
        const Vec3 along = (b - a) * 0.5f, n = normalize(cross(along, Z) * (cross(along, Z).y < 0 ? -1.0f : 1.0f));
        const Vec3 mid = (a + b) * 0.5f;
        facing(k.fine.at(mid).of(NySkin::SignBoard), -n, a - n * 0.04f - Z * (0.5f * kBay - 0.05f), b - n * 0.04f - Z * (0.5f * kBay - 0.05f), b - n * 0.04f + Z * (0.5f * kBay - 0.05f), a - n * 0.04f + Z * (0.5f * kBay - 0.05f), kCream);
        for (int j = 0; j < 4; ++j) {
            const Vec3 o = Z * (kBay * ((float)j / 4.0f - 0.5f)) + n * 0.045f;
            bar(k.fine.at(mid).of(NySkin::Metal), a + o, b + o, Z * 0.015f, n * 0.022f, Vec3(.10f, .155f, .135f));
        }
        // A valance of sheet iron cut in points along the edge over the train.
        for (int j = 0; j < 9; ++j) {
            const Vec3 h = at(s, rEdge + 0.03f, yEdge - 0.05f, z);
            const Vec3 u = h + Z * (kBay * (float)j / 9.0f), v = h + Z * (kBay * (float)(j + 1) / 9.0f), t = (u + v) * 0.5f - Y * 0.24f;
            for (const Vec3& o2 : { X, -X }) tri(k.fine.at(mid).of(NySkin::Metal), o2, u, v, t, kMaroon);
        }
        if (i % 2 == 0) pendant(k, at(s, 5.4f, yBack + 0.24f, z + 0.5f * kBay), 0.42f, i % 4 == 0);
    }
    // ---- names, benches, bins ---------------------------------------------------------------
    for (int i = 0; i < 5; ++i) {
        const float z = c0 + kBay * (1.5f + 3.0f * (float)i);
        if (z > gap0 - 2.0f && z < gap1 + 2.0f) continue;
        board(k, name, at(s, kBack - 0.20f, kFloorY + 1.55f, z), X * -s, 0.30f);
    }
    for (float z : { p.z - 27.0f, p.z, p.z + 22.5f }) {       // hung across the platform, read by who walks along it
        const Vec3 c = at(s, 5.2f, kFloorY + 2.56f, z);
        for (float d : { -1.0f, 1.0f }) board(k, name, c + Z * (0.022f * d), Z * d, 0.20f);
        for (float x : { -0.7f, 0.7f }) rod(k.close.at(c).of(NySkin::Metal), c + Vec3(x, 0.18f, 0), c + Vec3(x, 0.62f, 0), 0.012f, 0.012f, kSteelDark, 4);
    }
    for (float z : { p.z - 31.0f, p.z - 13.0f, p.z + 5.0f, p.z + 32.0f }) if (z < gap0 - 1.6f || z > gap1 + 1.6f) bench(k, s, z);
    for (float z : { p.z - 20.0f, p.z + 11.5f }) {
        const Vec3 c = at(s, 6.85f, kFloorY, z);
        lathe(k.close.at(c).of(NySkin::Metal), c, { { 0.20f, 0 }, { 0.24f, 0.75f }, { 0.26f, 0.78f }, { 0.22f, 0.8f }, { 0.18f, 0.5f } }, kSteelDark, 10);
    }
}
}

void layStation(const StationPlan& p, const Plan& plan, Kit& k) {
    char name[32];
    streetSign(p.street, name, sizeof name);
    mezzanine(p, k, name);
    for (float s : { -1.0f, 1.0f }) {
        stairs(p, k, s, name);
        platform(p, plan, k, s, name);
    }
}

}} // namespace pm::nyel
