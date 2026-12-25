// NyCarsWheel.cpp - tyres and nine sorts of rim, the clamp a warden puts round one,
// and the glass that lies on the road when a window has gone.
#include "NyCarsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nycars {

// Turned about the axle: x outwards, r from it.
struct XR { float x, r; };
static void turned(Build& b, SimpleMeshData& to, const std::vector<XR>& line, int sides, const Vec3& col) {
    for (size_t k = 0; k + 1 < line.size(); ++k) {
        const XR p = line[k], q = line[k + 1];
        for (int i = 0; i < sides; ++i) {
            const float a0 = TWO_PI * (float)i / (float)sides, a1 = TWO_PI * (float)(i + 1) / (float)sides;
            const Vec3 u(0, std::cos(a0), std::sin(a0)), v(0, std::cos(a1), std::sin(a1)), X(1, 0, 0);
            // Lines run from the inside of the tyre outwards, then in to the hub: outside is on their left.
            const Vec3 out = (u + v) * (.5f * (q.x - p.x)) + X * (p.r - q.r);
            b.quad(to, out, u * p.r + X * p.x, v * p.r + X * p.x, v * q.r + X * q.x, u * q.r + X * q.x, col);
        }
    }
}
// A flat bar from r0 to r1 at angle `a`, `w0` and `w1` half wide, its face at x0 and x1, with cheeks `deep`.
static void spoke(Build& b, SimpleMeshData& to, float a, float r0, float r1, float w0, float w1, float x0, float x1, float deep, const Vec3& col, float sweep = 0) {
    const Vec3 X(1, 0, 0), d(0, std::cos(a), std::sin(a)), t(0, -std::sin(a), std::cos(a));
    const Vec3 p = d * r0 + X * x0, q = d * r1 + t * sweep + X * x1;
    b.quad(to, X, p - t * w0, p + t * w0, q + t * w1, q - t * w1, col);
    if (deep > 0)
        for (float e : { -1.0f, 1.0f }) b.quad(to, t * e, p + t * (e * w0), q + t * (e * w1), q + t * (e * w1) - X * deep, p + t * (e * w0) - X * deep, col * .7f);
}

void Build::wheels() {
    const float R = s.info.wheel, w = .5f * s.tread, lip = R * (s.rim == Rim::Star5 || s.rim == Rim::Multi || s.rim == Rim::Turbine ? .70f : .62f);
    const float zs[2] = { s.info.axleF, s.info.axleR };
    for (int i = 0; i < 4; ++i) m.wheelAt[i] = Vec3((i & 1 ? 1.0f : -1.0f) * (s.info.track - w - (s.skirt && i > 1 ? .07f : 0)), R, zs[i / 2]);
    if (lod == 2) {                                      // a dark disc on the flank, a pale one in it
        for (float z : zs) {
            const float x = std::max(s.info.track, z < s.tub.rear ? 0.0f : skin(s.tub.uz(z), R).x) + .004f;
            disc(m.wheels, Vec3(x, R, z), Vec3(1, 0, 0), R, 0, ink::rubber, n.round);
            disc(m.wheels, Vec3(x + .004f, R, z), Vec3(1, 0, 0), lip * .9f, 0, s.rimCol * .4f, 4);
        }
        return;
    }
    both = false;
    const Vec3 rimCol = s.rimCol * .55f, bright = ink::chrome * .6f;      // the whole wheel is one dull material: keep the metal down
    SimpleMeshData& g = m.wheel;
    const int N = n.round;
    if (lod) {
        turned(*this, g, { { -w, R * .97f }, { w * .8f, R }, { w, lip } }, N, ink::rubber);
        turned(*this, g, { { w, lip }, { w * .55f, 0 } }, N, rimCol * (s.rim == Rim::Star5 || s.rim == Rim::Multi || s.rim == Rim::Wire ? .5f : .8f));
    } else {
        turned(*this, g, { { -w * 1.02f, R * .93f }, { -w * .72f, R }, { w * .72f, R }, { w * 1.02f, R * .93f }, { w * .98f, lip * 1.12f } }, N, ink::rubber);
        if (s.whitewall) turned(*this, g, { { w * 1.035f, R * .87f }, { w * 1.02f, lip * 1.14f } }, N, ink::white * .7f);
        turned(*this, g, { { w * .98f, lip * 1.12f }, { w * 1.0f, lip * 1.02f }, { w * .82f, lip * .95f } }, N, s.rim == Rim::Steel || s.rim == Rim::Van ? rimCol * .8f : rimCol);
        const Vec3 dark(.035f, .035f, .037f), hole(.02f, .02f, .02f), X(1, 0, 0);
        const float well = w * .30f, face = w * .80f, in = lip * .95f;
        auto back = [&](const Vec3& col) { turned(*this, g, { { w * .82f, in }, { well, in * .96f } }, N, rimCol * .55f); disc(g, X * well, X, in * .97f, 0, col, N); };
        auto cap = [&](float r, float x, const Vec3& col) { disc(g, X * x, X, r, .012f, col, 8); };
        switch (s.rim) {
        case Rim::Steel:                                 // pressed steel, a ring of holes, a small cap
        case Rim::Van: {
            turned(*this, g, { { w * .82f, in }, { w * .50f, lip * .80f }, { w * .62f, lip * .44f }, { w * .66f, lip * .34f } }, N, rimCol);
            const int holes = s.rim == Rim::Van ? 6 : 10;
            for (int i = 0; i < holes; ++i) {
                const float a = TWO_PI * (float)i / (float)holes;
                const float h = s.rim == Rim::Van ? .032f : .020f;
                spoke(*this, g, a, lip * .56f, lip * .74f, h, h * 1.2f, w * .60f, w * .535f, 0, hole);
            }
            cap(lip * .35f, w * .66f, s.rim == Rim::Van ? rimCol * .6f : bright);
            break;
        }
        case Rim::Cap:                                   // a full chrome hub cap: a dish, a step, a dome
            turned(*this, g, { { w * .82f, in }, { w * .86f, lip * .80f }, { w * .74f, lip * .74f }, { w * .80f, lip * .42f }, { w * 1.00f, lip * .30f }, { w * 1.08f, lip * .12f }, { w * 1.09f, 0 } }, N, rimCol);
            for (int i = 0; i < 16; ++i) spoke(*this, g, TWO_PI * (float)i / 16.0f, lip * .48f, lip * .72f, .006f, .009f, w * .805f, w * .765f, 0, rimCol * .35f);
            break;
        case Rim::Star5:
            back(dark);
            for (int i = 0; i < 5; ++i) spoke(*this, g, TWO_PI * (float)i / 5.0f, lip * .12f, in, .050f, .034f, face * .92f, face, .035f, rimCol);
            disc(g, X * (face * .95f), X, lip * .24f, .01f, rimCol, 10);
            cap(lip * .11f, face * 1.05f, dark * 2.0f);
            break;
        case Rim::Multi:                                 // five pairs, swept a little
            back(dark);
            for (int i = 0; i < 5; ++i) for (float e : { -1.0f, 1.0f }) spoke(*this, g, TWO_PI * (float)i / 5.0f + e * .17f, lip * .14f, in, .016f, .013f, face * .86f, face, .03f, rimCol, e * .035f);
            disc(g, X * (face * .90f), X, lip * .22f, .01f, rimCol, 10);
            break;
        case Rim::Wire:                                  // laced spokes and a spinner
            back(dark * .8f);
            for (int i = 0; i < 20; ++i) spoke(*this, g, TWO_PI * (float)i / 20.0f, lip * .16f, in, .0035f, .0035f, face * (i & 1 ? .95f : .6f), w * .7f, 0, rimCol, (i & 2 ? .05f : -.05f));
            turned(*this, g, { { well, lip * .2f }, { face, lip * .18f }, { face * 1.15f, lip * .08f }, { face * 1.2f, 0 } }, 8, rimCol);
            for (float a : { 0.0f, PI }) spoke(*this, g, a, 0, lip * .32f, .016f, .009f, face * 1.22f, face * 1.05f, .01f, rimCol);
            break;
        case Rim::Mag:                                   // deep, dark between five thick legs, a wide polished lip
            back(dark);
            for (int i = 0; i < 5; ++i) spoke(*this, g, TWO_PI * (float)i / 5.0f, lip * .15f, lip * .88f, .042f, .058f, face * .62f, face * .38f, .03f, rimCol * .55f);
            turned(*this, g, { { well, lip * .30f }, { face * .78f, lip * .27f }, { face * .84f, 0 } }, 10, rimCol * .75f);
            for (int i = 0; i < 5; ++i) disc(g, X * (face * .68f) + Vec3(0, std::cos(.63f + 1.2566f * (float)i), std::sin(.63f + 1.2566f * (float)i)) * (lip * .20f), X, .011f, 0, bright, 5);
            break;
        case Rim::Turbine:                               // a closed face with slanting blades: the electric ones
            turned(*this, g, { { w * .82f, in }, { face * .90f, lip * .84f }, { face * .84f, lip * .2f } }, N, rimCol);
            for (int i = 0; i < 9; ++i) spoke(*this, g, TWO_PI * (float)i / 9.0f, lip * .34f, lip * .82f, .010f, .026f, face * .875f, face * .925f, 0, dark, .05f);
            cap(lip * .24f, face * .84f, rimCol);
            break;
        case Rim::Dish:                                  // smooth and body coloured with a chrome bowl in it
            turned(*this, g, { { w * .82f, in }, { w * .55f, lip * .78f }, { w * .60f, lip * .58f } }, N, rimCol);
            turned(*this, g, { { w * .62f, lip * .60f }, { w * .88f, lip * .40f }, { w * .98f, lip * .18f }, { w * 1.0f, 0 } }, N, bright);
            break;
        }
    }
    smooth(g, .6f);
    both = true;
    for (int i = 0; i < 4; ++i) {
        SimpleMeshData one = g;
        const float turn = i & 1 ? 0.0f : PI, spin = .7f * (float)i + .3f;        // no two stopped at the same place
        const Quat q = Quat::rotY(turn) * Quat::rotX(spin);
        for (SimpleVertex& v : one.verts) { v.pos = rotate(q, v.pos) + m.wheelAt[i]; v.nrm = rotate(q, v.nrm); }
        append(m.wheels, one);
    }
}

} // namespace nycars

// ============================ loose things ===================================
using namespace nycars;

SimpleMeshData makeNyCarClamp() {
    // A yellow boot: a jaw behind, a plate over the hub, a lock in the middle of it.
    static const Shape none = nyCarShape(NyCarId::Pip);
    NyCarModel scratch;
    Build b(none, scratch);
    b.both = false;
    SimpleMeshData m;
    const Vec3 yellow(.70f, .47f, .03f), X(1, 0, 0);
    b.disc(m, X * .155f, X, .215f, .03f, yellow, 16);
    b.ringOf(m, X * .155f, X, .19f, .225f, .05f, yellow * .8f, 16);
    b.disc(m, X * .186f, X, .05f, .01f, ink::chrome * .5f, 8);
    for (float a : { .9f, 2.6f, -1.2f }) {
        const Vec3 d(0, std::sin(a), std::cos(a));
        b.box(m, d * .27f + X * .14f, Vec3(.022f, .05f, .05f), yellow);
        b.rod(m, d * .27f + X * .15f, d * .335f + X * .10f, .024f, yellow, 6);
        b.rod(m, d * .345f + X * .12f, d * .345f - X * .13f, .024f, yellow, 6);
    }
    b.box(m, Vec3(.17f, -.05f, .12f), Vec3(.012f, .06f, .085f), Vec3(.60f, .60f, .58f));
    b.box(m, Vec3(.184f, -.03f, .12f), Vec3(.002f, .012f, .065f), Vec3(.42f, .02f, .015f));
    b.box(m, Vec3(.184f, -.07f, .12f), Vec3(.002f, .008f, .05f), ink::plastic);
    smooth(m, .6f);
    return m;
}

SimpleMeshData makeNyCarTicket() {
    static const Shape none = nyCarShape(NyCarId::Pip);
    NyCarModel scratch;
    Build b(none, scratch);
    b.both = false;
    const Vec3 up(0, 0, 1), orange(.72f, .26f, .03f);
    SimpleMeshData m;
    auto sheet = [&](float x0, float x1, float y0, float y1, float z, const Vec3& col) {
        for (const Vec3& out : { up, -up }) b.quad(m, out, Vec3(x0, y0, z), Vec3(x1, y0, z), Vec3(x1, y1, z), Vec3(x0, y1, z), col);
    };
    sheet(-.05f, .05f, -.11f, .11f, .012f, orange);
    sheet(-.038f, .038f, -.095f, .03f, .0145f, ink::white);
    for (int i = 0; i < 4; ++i) sheet(-.03f, i == 3 ? 0.0f : .03f, .012f - .024f * (float)i, .018f - .024f * (float)i, .0165f, ink::plastic);
    smooth(m, .5f);
    return m;
}

SimpleMeshData makeNyCarCrumbs() {
    static const Shape none = nyCarShape(NyCarId::Pip);
    NyCarModel scratch;
    Build b(none, scratch);
    b.both = false;
    SimpleMeshData m;
    uint32_t r = 0x51F15u;
    auto roll = [&] { r = r * 1664525u + 1013904223u; return (float)(r >> 16) / 65536.0f; };
    for (int i = 0; i < 110; ++i) {
        const float a = TWO_PI * roll(), d = .55f * std::sqrt(roll()) * (roll() < .2f ? 1.5f : 1.0f), size = .006f + .012f * roll(), t = TWO_PI * roll();
        const Vec3 c(d * std::cos(a), .004f, d * std::sin(a)), u(size * std::cos(t), .004f * roll(), size * std::sin(t)), v(-u.z, .008f * roll(), u.x);
        b.tri(m, Vec3(0, 1, 0), c - u, c + u, c + v, Vec3(.50f, .58f, .56f) * (.6f + .5f * roll()));
    }
    smooth(m, .1f);
    return m;
}

} // namespace pm
