// QueensAirSheds.cpp - the working side of Marsh Point: the control tower, three
// hangars of which one stands open on its work, the fire station, the cargo shed,
// tanks of fuel, the radar and the flying club's hut.
#include "QueensAir.h"
#include "NyShapes.h"

namespace pm { namespace queenspart { namespace air {
namespace {
const Vec3 kStucco(.64f, .60f, .50f), kSea(.10f, .30f, .31f), kAlu(.55f, .57f, .58f), kSheet(.46f, .50f, .50f), kRed(.52f, .06f, .04f),
    kYellow(.62f, .44f, .05f), kFloor(.42f, .42f, .40f);
// Works glazing: panes a man can lift, in a steel frame that stands off the wall.
void glowPane(NyPart& p, const Vec3& out, const Vec3& a, const Vec3& b, float y0, float y1, const Vec3& col) {
    const float wide = length(b - a), high = y1 - y0;
    glazed(p.glow, p.of(NySkin::SteelPaint), (a + b) * .5f + kUp * (.5f * (y0 + y1)) + out * .03f, normalizeSafe(b - a, Vec3(1, 0, 0)), out, .5f * wide, .5f * high,
        std::max(1, (int)std::lround(wide / .80f)), std::max(1, (int)std::lround(high / .85f)), .055f, col, kSea * .8f, 2.5f);         // a deep frame: this part is as long as the field, and depth is coarse over such a length
}
// A box standing on the floor with a solid of its own.
void stand(NyDetail& out, SimpleMeshData& m, const Vec3& c, const Vec3& h, const Vec3& col, Surface s = Surface::Metal) { box(m, c + kUp * h.y, h,
    col); out.solid(c + kUp * h.y, h, s); }
void tools(NyDetail& out, NyPart& p, const Vec3& c, uint32_t seed) {  // a red chest on castors, a drawer open
    SimpleMeshData& m = p.of(NySkin::Metal);
    stand(out, m, c, Vec3(.45f, .52f, .26f), kRed);
    for (int i = 0; i < 5; ++i) block(m, c + Vec3(0, .16f + .17f * (float)i, -.27f - (i == 3 ? .10f : 0.0f)), Vec3(.41f, 0, 0), kUp * .07f,
        Vec3(0, 0, i == 3 ? .11f : .012f), kRed * 1.25f);
    for (int i = 0; i < 6; ++i) { const Vec3 q = c + Vec3(pick(seed, -.35f, .35f), 1.06f, pick(seed, -.18f, .18f));
        rod(m, q, q + heading(pick(seed, 0, 6)) * pick(seed, .12f, .3f), .014f, .02f, i & 1 ? kAlu : kYellow, 5); }
}
void staging(NyDetail& out, NyPart& p, const Vec3& c, float hx, float hz, float high, float yaw) {     // steps to work from
    SimpleMeshData& m = p.of(NySkin::Metal);
    const bool turn = std::fabs(std::sin(yaw)) > .5f;
    const Vec3 X = turn ? Vec3(0, 0, hx) : Vec3(hx, 0, 0), Z = turn ? Vec3(hz, 0, 0) : Vec3(0, 0, hz);
    for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f }) { const Vec3 q = c + X * a + Z * b; rod(m, q, q + kUp * (high + 1), .03f, .03f,
        kYellow, 6); }
    block(m, c + kUp * high, X, kUp * .04f, Z, kAlu * .8f);
    for (float b : { -1.0f, 1.0f }) { beam(m, c - X + Z * b + kUp * .2f, c + X + Z * b + kUp * (high - .1f), .022f, kYellow);
        beam(m, c - X + Z * b + kUp * (high + 1), c + X + Z * b + kUp * (high + 1), .022f, kYellow); }
    out.solid(c + kUp * (.5f * high), Vec3(std::fabs(X.x + Z.x), .5f * high, std::fabs(X.z + Z.z)), Surface::Metal);
}
}

// ================================= the tower ====================================
void tower(NyDetail& out) {
    out.parts.emplace_back();
    NyPart& p = out.parts.back();
    const Vec3 o(kTowerX, 0, kTowerZ);
    SimpleMeshData &w = p.of(NySkin::Plaster), &m = p.of(NySkin::Metal);
    auto ring = [&](SimpleMeshData& to, float r0, float y0, float r1, float y1, const Vec3& col, int sides = 16) {
        lathe(to, o, { { r0, y0 }, { r1, y1 } }, col, sides); };
    lathe(w, o, { { 3.6f, 0 }, { 3.6f, 4.2f }, { 2.75f, 4.4f }, { 2.6f, 15.4f }, { 3.0f, 16.2f }, { 5.2f, kCabY - .45f }, { 5.4f, kCabY - .32f },
        { 5.4f, kCabY } }, kStucco, 20);
    for (int i = 0; i < 6; ++i) { const float a = TWO_PI * ((float)i + .5f) / 6; const Vec3 d = heading(a), s = cross(kUp, d);
        block(w, o + d * 2.75f + kUp * 9.9f, d * .26f, kUp * 5.6f, s * .22f, kStucco * 1.08f); }
    for (int i = 0; i < 3; ++i) { ring(m, 3.66f, 3.2f + .3f * (float)i, 3.66f, 3.32f + .3f * (float)i, kSea, 20);
        ring(m, 5.46f, kCabY - .30f + .1f * (float)i, 5.46f, kCabY - .25f + .1f * (float)i, kSea, 20); }
    for (int i = 0; i < 6; ++i) { const Vec3 c = o + Vec3(0, 6.2f + 1.7f * (float)i, -2.71f + .012f * 1.7f * (float)i);
        rod(p.glow, c, c + Vec3(0, 0, -.05f), .34f, .34f, Vec3(.16f, .12f, .08f), 12); }
    lathe(p.of(NySkin::Stone), o, { { 5.4f, kCabY }, { 0, kCabY } }, Vec3(.24f, .24f, .24f), 20);
    // The cab: a ring of glass leaning out, under a flat lid.
    const int n = 8;
    const float r0 = 3.45f, r1 = 3.95f, sill = kCabY + .95f, head = kCabY + 3.0f;
    auto at = [&](int i, float r, float y) { const float a = TWO_PI * ((float)i + .5f) / (float)n; return o + heading(a) * r + kUp * (y); };
    for (int i = 0; i < n; ++i) {
        const Vec3 d = heading(TWO_PI * (float)(i + 1) / (float)n);
        const bool door = i == 3;                                    // the south face has the way out to the balcony
        for (float s : { 1.0f, -1.0f }) {
            if (!door) facing(w, d * s, at(i, r0 + .03f * s, kCabY), at(i + 1, r0 + .03f * s, kCabY), at(i + 1, r0 + .03f * s, sill),
                at(i, r0 + .03f * s, sill), s > 0 ? kStucco : kSea);
            facing(w, d * s, at(i, r1 + .03f * s, head), at(i + 1, r1 + .03f * s, head), at(i + 1, r1 + .03f * s, head + .3f),
                at(i, r1 + .03f * s, head + .3f), kStucco);
        }
        beam(m, at(i, r0, kCabY), at(i, r0, sill), .06f, kSea); beam(m, at(i, r0, sill), at(i, r1, head), .055f, kSea);
        // One way glass, as elsewhere: from within one looks out through nothing.
        if (!door) facing(p.glow, d, at(i, r0, sill), at(i + 1, r0, sill), at(i + 1, r1, head), at(i, r1, head), Vec3(.035f, .045f, .04f));
        tri(p.of(NySkin::Stone), kUp, o + kUp * (head + .56f), at(i, 4.7f, head + .5f), at(i + 1, 4.7f, head + .5f), kPitch);
        tri(w, -kUp, o + kUp * head + kUp * .30f, at(i, 4.7f, head + .3f), at(i + 1, 4.7f, head + .3f), kWhite * .9f);
        facing(m, d, at(i, 4.7f, head + .3f), at(i + 1, 4.7f, head + .3f), at(i + 1, 4.7f, head + .5f), at(i, 4.7f, head + .5f), kSea);
        nykit::railing(m, at(i, 5.25f, kCabY), at(i + 1, 5.25f, kCabY), 1.08f, 2.0f, kSea, 4, .018f);
    }
    // Desks round the glass, with their screens; a chair; a kettle.
    for (int i : { 0, 1, 6, 7, 5 }) {
        const Vec3 d = heading(TWO_PI * (float)(i + 1) / (float)n), s = cross(kUp, d), c = o + d * 2.78f + kUp * kCabY;
        block(p.of(NySkin::Planks), c + kUp * .74f, s * 1.1f, kUp * .03f, d * .36f, kPlank * .8f); block(m, c + kUp * .36f + d * .2f, s * 1.0f,
            kUp * .35f, d * .12f, kSheet * .7f);
        for (float e : { -.55f, .55f }) { const Vec3 q = c + s * e + kUp * 1.0f + d * .1f; block(m, q, s * .26f, kUp * .18f, d * .03f, kIron);
            facing(p.glow, -d, q - s * .23f - kUp * .15f - d * .035f, q + s * .23f - kUp * .15f - d * .035f, q + s * .23f + kUp * .15f - d * .035f,
            q - s * .23f + kUp * .15f - d * .035f, e < 0 ? Vec3(.10f, .55f, .30f) : Vec3(.15f, .30f, .55f)); }
    }
    // Up on the lid: aerials, and the drum the beacon turns on.
    rod(w, o + kUp * (head + .5f), o + kUp * (kCabY + 5.6f), .5f, .4f, kWhite, 12);
    for (int i = 0; i < 5; ++i) { const Vec3 c = o + heading(1.0f + 1.25f * (float)i) * 3.4f + kUp * (head + .5f);
        rod(m, c, c + kUp * (2.2f + .7f * (float)(i % 3)), .035f, .012f, i & 1 ? kRed : kWhite, 5); }
    block(p.glow, o + Vec3(1.2f, head + 2.9f, 1.2f), Vec3(.09f, 0, 0), kUp * .12f, Vec3(0, 0, .09f), Vec3(1, .1f, .06f));
    rod(m, o + Vec3(1.2f, head + .5f, 1.2f), o + Vec3(1.2f, head + 2.8f, 1.2f), .04f, .04f, kWhite, 6);
    // Its door at the foot, on the side of the apron, and what one stands on.
    const Vec3 foot = o + Vec3(0, 0, 3.64f);
    block(m, foot + kUp * 1.15f, Vec3(.75f, 0, 0), kUp * 1.15f, Vec3(0, 0, .06f), kSea); glowPane(p, Vec3(0, 0, 1), foot + Vec3(-.5f, 0, .07f),
        foot + Vec3(.5f, 0, .07f), 1.2f, 2.0f, Vec3(.16f, .12f, .08f)); block(w, foot + Vec3(0, 2.65f, .6f), Vec3(1.3f, 0, 0), kUp * .08f,
        Vec3(0, 0, .6f), kStucco);
    nykit::text(m, foot + Vec3(0, 2.76f, 1.0f), Vec3(0, 0, 1), .42f, "TOWER", kSea, .03f);
    out.lamps.push_back({ foot + Vec3(0, 2.4f, .8f), kWarm, 130, 11 });
    out.solid(o + kUp * (.5f * (kCabY - .5f)), Vec3(3.0f, .5f * (kCabY - .5f), 3.0f)); out.solid(o + kUp * (kCabY - .25f), Vec3(4.6f, .25f, 4.6f));
    const float h = 1.6f;                                            // the glass, as walls: the way out is to the south
    out.solid(o + Vec3(0, kCabY + h, 3.55f), Vec3(3.4f, h, .12f), Surface::Glass);
    for (float e : { -1.0f, 1.0f }) { out.solid(o + Vec3(e * 3.55f, kCabY + h, 0), Vec3(.12f, h, 3.4f), Surface::Glass);
        out.solid(o + Vec3(e * 2.25f, kCabY + h, -3.5f), Vec3(1.45f, h, .12f), Surface::Glass); out.solid(o + Vec3(e * 4.6f, kCabY + .54f, 0),
        Vec3(.08f, .54f, 4.6f), Surface::Metal); out.solid(o + Vec3(0, kCabY + .54f, e * 4.6f), Vec3(4.6f, .54f, .08f), Surface::Metal); }
    out.solid(o + Vec3(0, head + .4f, 0), Vec3(4.2f, .12f, 4.2f));
    room(out, o + Vec3(-3.4f, kCabY, -3.4f), o + Vec3(3.4f, head + .3f, 3.4f), "Control tower", .55f, .6f);
    roomLamp(out, o + kUp * (head - .1f), kCool, 80, 9);
    NyPlace up; up.use = NyUse::Lift; up.pos = foot + Vec3(0, 0, .8f); up.yaw = PI; up.to = o + Vec3(0, kCabY, -1.2f);
    std::snprintf(up.name, sizeof(up.name), "Lift to the tower cab"); out.places.push_back(up);
    NyPlace down; down.use = NyUse::Lift; down.pos = o + Vec3(1.2f, kCabY, 0); down.to = foot + Vec3(0, 0, .8f);
    std::snprintf(down.name, sizeof(down.name), "Lift down"); out.places.push_back(down);
    place(out, NyUse::Look, o + Vec3(-1.4f, kCabY, 1.7f), "Runway 27 in use, wind out of the west");
}

// ================================ the hangars ===================================
void hangars(NyDetail& out) {
    static const char* const name[3] = { "TIDEWAY", "BAYSIDE AERO WORKS", "MARSH POINT AIR" };
    static const Vec3 tint[3] = { { .40f, .46f, .50f }, { .50f, .47f, .38f }, { .44f, .50f, .48f } };
    const float half = 20, z0 = 1772, z1 = 1809, eave = 7.4f, rise = 5.2f;
    for (int i = 0; i < 3; ++i) {
        out.parts.emplace_back();
        NyPart& p = out.parts.back();
        SimpleMeshData &m = p.of(NySkin::Metal), &br = p.of(NySkin::Brick);
        const float cx = 2580 + 46.0f * (float)i;
        const bool open = i == 2;
        auto arch = [&](int k, float grow, float z) { const float a = PI * (float)k / 14; return Vec3(cx - (half + grow) * std::cos(a),
            eave + (rise + grow) * std::sin(a), z); };
        for (int k = 0; k < 14; ++k) {                               // the roof, ribs of it, a lantern of glass along the top
            const Vec3 a = arch(k, .3f, z0 - .4f), b = arch(k + 1, .3f, z0 - .4f), dz(0, 0, z1 - z0 + .8f), o((a.x + b.x) * .5f - cx,
                (a.y + b.y) * .5f - eave + 4, 0);
            facing(m, o, a, b, b + dz, a + dz, tint[i] * (k & 1 ? .92f : 1.0f));
            if (open) { const Vec3 c = arch(k, 0, z0), d = arch(k + 1, 0, z0), e(0, 0, z1 - z0); if (k == 5 || k == 8) facing(p.glow, -o, c, d,
                d + e, c + e, Vec3(.40f, .46f, .50f)); else facing(m, -o, c, d, d + e, c + e, kSheet * .8f); }
            for (float z : { z0 - .4f, z1 + .4f }) facing(m, Vec3(0, 0, z < 1790 ? -1.0f : 1.0f), arch(k, .3f, z), arch(k + 1, .3f, z),
                arch(k + 1, -.05f, z), arch(k, -.05f, z), kStucco);
            for (float s : { 1.0f, -1.0f }) if (open || s < 0) facing(m, Vec3(0, 0, s), Vec3(arch(k, 0, 0).x, eave - .1f, z0 + .06f * s),
                Vec3(arch(k + 1, 0, 0).x, eave - .1f, z0 + .06f * s), arch(k + 1, 0, z0 + .06f * s), arch(k, 0, z0 + .06f * s), tint[i] * .9f);
            // The gable over the doors: glass between bars, the name across it.
            const Vec3 q0 = arch(k, -.05f, z1), q1 = arch(k + 1, -.05f, z1);
            facing(p.glow, Vec3(0, 0, 1), Vec3(q0.x, eave + .5f, z1), Vec3(q1.x, eave + .5f, z1), Vec3(q1.x, std::max(q1.y, eave + .51f), z1),
                Vec3(q0.x, std::max(q0.y, eave + .52f), z1), Vec3(.05f, .06f, .055f));
            if (open) facing(m, Vec3(0, 0, -1), Vec3(q0.x, eave + .5f, z1 - .1f), Vec3(q1.x, eave + .5f, z1 - .1f),
                Vec3(q1.x, std::max(q1.y, eave + .51f), z1 - .1f), Vec3(q0.x, std::max(q0.y, eave + .52f), z1 - .1f), kSheet * .7f);
            beam(m, Vec3(q0.x, eave + .5f, z1 + .05f), Vec3(q0.x, std::max(q0.y, eave + .6f), z1 + .05f), .06f, kSea);
            // Rails across, and the lighter bars between the uprights.
            for (float y = eave + 1.35f; y < std::max(q0.y, q1.y); y += .85f) {
                const float s0 = clampf((y - q0.y) / (q1.y - q0.y + (q1.y >= q0.y ? 1e-4f : -1e-4f)), 0, 1);
                const float xa = q0.y >= y ? q0.x : lerpf(q0.x, q1.x, s0), xb = q1.y >= y ? q1.x : lerpf(q0.x, q1.x, s0);
                if (std::fabs(xb - xa) > .15f) facing(m, Vec3(0, 0, 1), Vec3(xa, y - .022f, z1 + .03f), Vec3(xb, y - .022f, z1 + .03f), Vec3(xb, y + .022f, z1 + .03f), Vec3(xa, y + .022f, z1 + .03f), kSea);
            }
            { const float xm = .5f * (q0.x + q1.x), ym = .5f * (q0.y + q1.y); if (ym > eave + .7f) facing(m, Vec3(0, 0, 1), Vec3(xm - .02f, eave + .5f, z1 + .03f), Vec3(xm + .02f, eave + .5f, z1 + .03f), Vec3(xm + .02f, ym, z1 + .03f), Vec3(xm - .02f, ym, z1 + .03f), kSea); }
        }
        for (float s : { -1.0f, 1.0f }) {
            facing(br, Vec3(s, 0, 0), Vec3(cx + s * half, 0, z0), Vec3(cx + s * half, 0, z1), Vec3(cx + s * half, eave + .1f, z1),
                Vec3(cx + s * half, eave + .1f, z0), kBrickBuff);
            if (open) facing(m, Vec3(-s, 0, 0), Vec3(cx + s * (half - .3f), 0, z0), Vec3(cx + s * (half - .3f), 0, z1), Vec3(cx + s * (half - .3f),
                eave + .1f, z1), Vec3(cx + s * (half - .3f), eave + .1f, z0), kWhite * .8f);
            for (int k = 0; k < 6; ++k) { const float z = z0 + 3.2f + 6.1f * (float)k; glowPane(p, Vec3(s, 0, 0), Vec3(cx + s * (half + .02f), 0,
                z - 1.6f), Vec3(cx + s * (half + .02f), 0, z + 1.6f), 3.4f, 6.2f, Vec3(.05f, .06f, .055f));
                box(br, Vec3(cx + s * (half + .14f), .5f * eave, z - 3.05f), Vec3(.16f, .5f * eave, .32f), kBrickBuff * .85f);
                if (open) glowPane(p, Vec3(-s, 0, 0), Vec3(cx + s * (half - .32f), 0, z - 1.6f), Vec3(cx + s * (half - .32f), 0, z + 1.6f), 3.4f,
                6.2f, Vec3(.40f, .46f, .50f)); }
        }
        facing(br, Vec3(0, 0, -1), Vec3(cx - half, 0, z0 - .06f), Vec3(cx + half, 0, z0 - .06f), Vec3(cx + half, eave, z0 - .06f),
            Vec3(cx - half, eave, z0 - .06f), kBrickBuff);
        for (int k = 0; k < 7; ++k) glowPane(p, Vec3(0, 0, -1), Vec3(cx - 17 + 5.2f * (float)k, 0, z0 - .08f), Vec3(cx - 14 + 5.2f * (float)k, 0,
            z0 - .08f), 3.4f, std::min(6.0f, eave - 1.95f), Vec3(.05f, .06f, .055f));
        nykit::text(m, Vec3(cx, eave - 1.3f, z0 - .1f), Vec3(0, 0, -1), .95f, name[i], kSea, .04f);
        box(m, Vec3(cx, eave + .22f, z1 + .1f), Vec3(half, .34f, .25f), kSea);
        nykit::text(m, Vec3(cx, eave + 1.7f, z1 + .16f), Vec3(0, 0, 1), i == 1 ? 1.2f : 1.7f, name[i], kWhite, .06f);
        // Doors in leaves on three rails; the open one has them run back to the sides.
        const int leaves = 8;
        for (int k = 0; k < leaves; ++k) {
            const float wide = 2 * half / (float)leaves;
            const float x = open ? cx + (k < 4 ? -1.0f : 1.0f) * (half - .5f * wide - .25f) : cx - half + wide * ((float)k + .5f),
                z = z1 + (open ? .20f + .22f * (float)(k & 3) : k & 1 ? .22f : .42f);
            block(m, Vec3(x, .5f * eave, z), Vec3(.5f * wide - .03f, 0, 0), kUp * (.5f * eave - .06f), Vec3(0, 0, .06f),
                tint[i] * (k & 1 ? .82f : .9f));
            glowPane(p, Vec3(0, 0, 1), Vec3(x - .38f * wide, 0, z + .07f), Vec3(x + .38f * wide, 0, z + .07f), 4.3f, 5.9f, Vec3(.05f, .06f, .055f));
            for (float y : { .5f, 2.6f }) block(m, Vec3(x, y, z + .075f), Vec3(.42f * wide, 0, 0), kUp * .05f, Vec3(0, 0, .02f), tint[i] * .6f);
        }
        if (!open) { out.solid(Vec3(cx, 5, .5f * (z0 + z1)), Vec3(half, 5, .5f * (z1 - z0) + .4f)); continue; }

        // ---- the open one ------------------------------------------------------
        out.solid(Vec3(cx, 5, z0), Vec3(half, 5, .2f));
        facing(m, Vec3(0, 0, 1), Vec3(cx - half, 0, z0 + .05f), Vec3(cx + half, 0, z0 + .05f), Vec3(cx + half, eave, z0 + .05f),
            Vec3(cx - half, eave, z0 + .05f), kWhite * .8f);
        for (float s : { -1.0f, 1.0f }) { out.solid(Vec3(cx + s * (half - .15f), .5f * eave, .5f * (z0 + z1)),
            Vec3(.2f, .5f * eave, .5f * (z1 - z0))); out.solid(Vec3(cx + s * (half - 2.75f), .5f * eave, z1 + .5f), Vec3(2.5f, .5f * eave, .42f),
            Surface::Metal); }
        out.solid(Vec3(cx, eave + 3, .5f * (z0 + z1)), Vec3(half, .2f, .5f * (z1 - z0)), Surface::ThinMetal);
        mat(p.of(NySkin::Pavement), cx - half + .3f, z0 + .06f, cx + half - .3f, z1 + 2.4f, .04f, kFloor);
        room(out, Vec3(cx - half + .4f, 0, z0 + .2f), Vec3(cx + half - .4f, eave + 2.6f, z1 - .1f), "Hangar 3", .42f, .3f);
        NyPatches inside(30, 110);
        for (int k = 1; k < 6; ++k) {                                // trusses under the roof
            const float z = z0 + 6.2f * (float)k;
            NyPart& q = inside.at(Vec3(cx, 0, z));
            for (int j = 0; j < 14; ++j) { const Vec3 a = arch(j, -.25f, z), b = arch(j + 1, -.25f, z), c = arch(j, -1.25f, z),
                d = arch(j + 1, -1.25f, z); beam(q.of(NySkin::Metal), a, b, .06f, kSea); beam(q.of(NySkin::Metal), c, d, .05f, kSea);
                beam(q.of(NySkin::Metal), j & 1 ? a : c, j & 1 ? d : b, .03f, kSea); }
        }
        // A jet with one engine bare, nose to the doors.
        const Vec3 jet(cx + 5.2f, .04f, 1789);
        NyPart one;
        airframe(one, AirKind::Jet, liveryOf(2), false);
        for (int j = 0; j < 3; ++j) { NyPart w; wheels(w, AirKind::Jet, j); append(one, w, nykit::pose(hinge(AirKind::Jet, j), 0)); }
        append(inside.at(jet), one, nykit::pose(jet, 0));
        out.solid(jet + Vec3(0, 3.1f, 1.2f), Vec3(1.55f, 1.6f, 14.6f), Surface::ThinMetal);
        for (float e : { -4.85f, 4.85f }) out.solid(jet + Vec3(e, 1.6f, 4.1f), Vec3(.85f, .9f, 1.6f), Surface::ThinMetal);
        out.solid(jet + Vec3(0, .7f, 0), Vec3(3.0f, .7f, .6f), Surface::Metal);
        // its covers, on the floor like two halves of a barrel
        for (float e : { -1.0f, 1.0f }) { NyPart& q = inside.at(jet + Vec3(8.3f, 0, 3)); const Vec3 c = jet + Vec3(8.5f, 0, 3.6f + e * 1.7f);
            for (int k = 0; k < 6; ++k) { const float a = .4f * (float)k, b = a + .4f; auto P = [&](float t, float z, float r) {
            return c + Vec3(.95f * std::cos(t) * r, .95f * std::sin(t) * r, z); }; const Vec3 o(std::cos(a + .2f), std::sin(a + .2f), 0);
            facing(q.of(NySkin::Metal), o, P(a, -1.3f, 1), P(b, -1.3f, 1), P(b, 1.3f, 1), P(a, 1.3f, 1), liveryOf(2).body);
            facing(q.of(NySkin::Metal), -o, P(a, -1.3f, .96f), P(b, -1.3f, .96f), P(b, 1.3f, .96f), P(a, 1.3f, .96f), kSheet * .7f); } }
        // The old one: wings off and leaning on trestles, bones of the fuselage showing, its engine on a stand.
        const Vec3 old(cx - 12.6f, .04f, 1790);
        {
            NyPart& q = inside.at(old);
            SimpleMeshData &f = q.of(NySkin::Plaster), &wd = q.of(NySkin::Wood), &mt = q.of(NySkin::Metal);
            const Vec3 yellow(.60f, .42f, .07f);
            const float y = 1.75f;
            const float st[7][3] = { { -6.2f, .10f, .10f }, { -4.2f, .30f, .36f }, { -2.2f, .46f, .55f }, { -.4f, .58f, .72f }, { 1.4f, .60f, .75f },
                { 2.6f, .52f, .62f }, { 3.2f, .46f, .55f } };
            for (int k = 0; k < 7; ++k) for (float s : { -1.0f, 1.0f }) { const Vec3 a(s * st[k][1], y - st[k][2], st[k][0]),
                b(s * st[k][1], y + .6f * st[k][2], st[k][0]); beam(wd, old + a, old + b, .025f, kPlank); beam(wd, old + a, old + Vec3(0, a.y, a.z),
                .022f, kPlank); beam(wd, old + b, old + Vec3(0, b.y, b.z), .022f, kPlank);
                if (k < 6) { const Vec3 c(s * st[k + 1][1], y - st[k + 1][2], st[k + 1][0]), d(s * st[k + 1][1], y + .6f * st[k + 1][2],
                    st[k + 1][0]); beam(wd, old + a, old + c, .03f, kPlank); beam(wd, old + b, old + d, .03f, kPlank);
                    beam(mt, old + a, old + d, .008f, kAlu);
                    if (k < 3) for (float g : { 1.0f, -1.0f }) facing(f, Vec3(s * g, 0, 0), old + a + Vec3(s * .03f * g, 0, 0),
                        old + c + Vec3(s * .03f * g, 0, 0), old + d + Vec3(s * .03f * g, 0, 0), old + b + Vec3(s * .03f * g, 0, 0),
                        yellow * (g > 0 ? 1.0f : .6f)); } }
            for (float g : { 1.0f, -1.0f }) { facing(f, Vec3(g, 0, 0), old + Vec3(g * .04f, y + .05f, -6.6f), old + Vec3(g * .04f, y + .05f, -5.3f),
                old + Vec3(g * .04f, y + 1.45f, -6.1f), old + Vec3(g * .04f, y + 1.3f, -6.7f), kRed);
                facing(f, Vec3(0, g, 0), old + Vec3(-1.7f, y + .12f + g * .03f, -6.5f), old + Vec3(1.7f, y + .12f + g * .03f, -6.5f),
                old + Vec3(1.4f, y + .12f + g * .03f, -5.4f), old + Vec3(-1.4f, y + .12f + g * .03f, -5.4f), yellow); }
            for (float z : { -4.0f, .4f, 2.4f }) for (float s : { -.7f, .7f }) { beam(wd, old + Vec3(s, 0, z), old + Vec3(.6f * s, y - .62f, z),
                .05f, kPlank * .8f); beam(wd, old + Vec3(-.75f, y - .66f, z), old + Vec3(.75f, y - .66f, z), .05f, kPlank * .8f); }
            out.solid(old + Vec3(0, 1.1f, -1.6f), Vec3(.75f, 1.1f, 4.9f), Surface::Wood);
            // The engine: seven cylinders round a drum, on its stand, the propeller beside it.
            const Vec3 e = old + Vec3(0, 1.35f, 6.4f);
            spindle(mt, e, { { -.3f, .22f, 0 }, { -.1f, .34f, 0 }, { .3f, .34f, 0 }, { .5f, .12f, 0 }, { .75f, .07f, 0 } }, 12,
                [&](float, float) { return kAlu * .7f; });
            for (int k = 0; k < 9; ++k) { const Vec3 d(std::sin(TWO_PI * (float)k / 9), std::cos(TWO_PI * (float)k / 9), 0); for (int j = 0; j < 4;
                ++j) rod(mt, e + d * (.36f + .10f * (float)j) + Vec3(0, 0, .1f), e + d * (.41f + .10f * (float)j) + Vec3(0, 0, .1f), .13f, .13f,
                j & 1 ? kSheet * .5f : kAlu * .8f, 8); rod(mt, e + d * .76f + Vec3(0, 0, .1f), e + d * .86f + Vec3(0, 0, .1f), .10f, .07f, kIron,
                7); }
            for (float s : { -.6f, .6f }) { beam(mt, e + Vec3(s, -1.35f, -.5f), e + Vec3(.3f * s, 0, -.35f), .04f, kRed);
                beam(mt, e + Vec3(s, -1.35f, .6f), e + Vec3(.3f * s, -.1f, -.35f), .04f, kRed); }
            out.solid(e - kUp * .3f, Vec3(.7f, 1.0f, .55f), Surface::Metal);
            for (float g : { 1.0f, -1.0f }) block(wd, old + Vec3(-3.2f, .30f, 5.6f) + Vec3(0, 0, g * .7f), Vec3(.08f, .05f, 0), kUp * .14f,
                Vec3(0, 0, .72f), Vec3(.34f, .17f, .07f));
            // two wings on edge against the wall: spars, ribs, half their cloth
            for (float x : { -6.35f, -5.75f }) for (int k = 0; k < 7; ++k) {
                const float z = -5.2f + 1.7f * (float)k;
                beam(wd, old + Vec3(x, .35f, z), old + Vec3(x - .15f, 2.0f, z), .022f, kPlank);
                if (k < 6) { beam(wd, old + Vec3(x, .5f, z), old + Vec3(x, .5f, z + 1.7f), .035f, kPlank); beam(wd, old + Vec3(x - .12f, 1.6f, z),
                    old + Vec3(x - .12f, 1.6f, z + 1.7f), .035f, kPlank); if (k > 2) for (float g : { 1.0f, -1.0f }) facing(f, Vec3(g, 0, 0),
                    old + Vec3(x + .035f * g, .33f, z), old + Vec3(x + .035f * g, .33f, z + 1.7f), old + Vec3(x - .15f + .035f * g, 2.05f, z + 1.7f),
                    old + Vec3(x - .15f + .035f * g, 2.05f, z), yellow * (g > 0 ? 1.0f : .8f)); }
            }
            out.solid(old + Vec3(-6.1f, 1.1f, 0), Vec3(.5f, 1.1f, 5.4f), Surface::Wood);
            place(out, NyUse::Look, old + Vec3(1.7f, 0, 1), "A mail plane of 1927, half way back to flying", -HALF_PI);
        }
        // Benches along the back, chests, drums, a hoist, a board with every tool's shadow.
        NyPart& q = inside.at(Vec3(cx, 0, z0 + 2));
        for (float x : { cx - 9.5f, cx - 5.0f, cx - .5f }) { stand(out, q.of(NySkin::Wood), Vec3(x, 0, z0 + .8f), Vec3(1.9f, .45f, .45f),
            kPlank * .7f, Surface::Wood); block(m, Vec3(x + 1.2f, 1.02f, z0 + .95f), Vec3(.12f, 0, 0), kUp * .12f, Vec3(0, 0, .2f), kSea); }
        box(q.of(NySkin::Plaster), Vec3(cx - 5, 2.1f, z0 + .2f), Vec3(6, .75f, .05f), kSea * 1.6f);
        uint32_t rng = 0x4A2u;
        for (int k = 0; k < 34; ++k) { const Vec3 a(cx - 10.6f + .33f * (float)k, pick(rng, 1.9f, 2.7f), z0 + .28f);
            rod(q.of(NySkin::Enamel), a, a - kUp * pick(rng, .2f, .45f), .018f, .035f, k % 3 ? kAlu : kRed, 5); }
        tools(out, q, Vec3(cx - 8.2f, .04f, 1797), 5); tools(out, q, Vec3(cx + 12.4f, .04f, 1791.5f), 9);
        staging(out, inside.at(jet), jet + Vec3(7.2f, 0, 7.6f), 1.3f, .7f, 1.4f, 0); staging(out, inside.at(jet), jet + Vec3(-3.4f, 0, -10.5f), .8f,
            1.4f, 3.2f, 0);
        for (int k = 0; k < 7; ++k) { const Vec3 c(cx + 17.2f + .72f * (float)(k % 3) - .3f, .04f, z0 + 2 + .75f * (float)(k / 3));
            lathe(q.of(NySkin::Metal), c, { { .29f, 0 }, { .29f, .3f }, { .31f, .31f }, { .29f, .33f }, { .29f, .86f }, { 0, .86f } },
            k % 3 == 1 ? kRed : k % 2 ? kSea : kYellow, 10); }
        out.solid(Vec3(cx + 17.7f, .45f, z0 + 2.7f), Vec3(1.15f, .45f, 1.1f), Surface::Metal);
        place(out, NyUse::Look, jet + Vec3(6.6f, 0, 4.2f), "Number two engine, with its covers off", -HALF_PI);
        for (float z : { 1780.0f, 1792.0f, 1803.0f }) for (float x : { cx - 9, cx + 9 }) { const Vec3 c(x, eave + 1.2f, z);
            lathe(q.of(NySkin::Metal), c, { { .42f, 0 }, { .30f, .22f }, { .08f, .34f }, { 0, .40f } }, kSea, 10);
            ball(q.glow, c + kUp * .06f, Vec3(.26f, .10f, .26f), Vec3(1, .95f, .82f), 4, 8); if (x < cx || z > 1785) roomLamp(out, c - kUp * .5f,
            Vec3(1, .93f, .80f), 260, 17); }
        inside.into(out);
    }
}

// ==================================== the rest ====================================
void sheds(NyDetail& out) {
    NyPatches fine(50, 110);
    out.parts.emplace_back();
    NyPart& p = out.parts.back();
    SimpleMeshData &br = p.of(NySkin::Brick), &m = p.of(NySkin::Metal), &w = p.of(NySkin::Plaster);
    // ---- the fire station: three bays, two of them open with a tender in each
    {
        const float x0 = 2712, x1 = 2744, z0 = 1772, z1 = 1791, h = 6.2f;
        const float bay = 9.2f, first = x0 + 2.2f;
        box(br, Vec3(.5f * (x0 + x1), .5f * h, z0 + .2f), Vec3(.5f * (x1 - x0), .5f * h, .2f), kBrickRed);
        out.solid(Vec3(.5f * (x0 + x1), .5f * h, z0 + .2f), Vec3(.5f * (x1 - x0), .5f * h, .2f));
        for (float x : { x0 + .2f, x1 - .2f }) { box(br, Vec3(x, .5f * h, .5f * (z0 + z1)), Vec3(.2f, .5f * h, .5f * (z1 - z0) - .4f), kBrickRed);
            out.solid(Vec3(x, .5f * h, .5f * (z0 + z1)), Vec3(.2f, .5f * h, .5f * (z1 - z0))); }
        box(p.of(NySkin::Stone), Vec3(.5f * (x0 + x1), h + .2f, .5f * (z0 + z1)), Vec3(.5f * (x1 - x0) + .3f, .2f, .5f * (z1 - z0) + .3f), kLime,
            &kPitch); out.solid(Vec3(.5f * (x0 + x1), h + .2f, .5f * (z0 + z1)), Vec3(.5f * (x1 - x0), .2f, .5f * (z1 - z0)));
        box(br, Vec3(.5f * (x0 + x1), h - .55f, z1 - .2f), Vec3(.5f * (x1 - x0) - .4f, .55f, .2f), kBrickRed);
        for (int i = 0; i < 4; ++i) { const float x = first - 1.0f + (bay + .0f) * (float)i, hw = i == 0 || i == 3 ? 1.0f : .6f;
            const float c = clampf(x, x0 + hw + .1f, x1 - hw - .1f); box(br, Vec3(c, .5f * h, z1 - .2f), Vec3(hw, .5f * h, .2f), kBrickRed);
            out.solid(Vec3(c, .5f * h, z1 - .2f), Vec3(hw, .5f * h, .25f)); }
        nykit::text(m, Vec3(.5f * (x0 + x1), h - .9f, z1 + .02f), Vec3(0, 0, 1), .75f, "FIRE AND RESCUE", kWhite, .04f);
        nykit::text(m, Vec3(.5f * (x0 + x1), h - 1.5f, z0 - .02f), Vec3(0, 0, -1), .75f, "FIRE AND RESCUE", kWhite, .04f);
        mat(p.of(NySkin::Pavement), x0 + .4f, z0 + .4f, x1 - .4f, z1 + 22, .032f, kFloor);
        for (float s : { 1.0f, -1.0f }) facing(w, Vec3(0, 0, s), Vec3(x0 + .4f, 0, s > 0 ? z0 + .41f : z1 - .41f), Vec3(s > 0 ? x1 - .4f : x0 + .41f,
            0, s > 0 ? z0 + .41f : z1 - .41f), Vec3(s > 0 ? x1 - .4f : x0 + .41f, h, s > 0 ? z0 + .41f : z1 - .41f),
            Vec3(x0 + .4f, h, s > 0 ? z0 + .41f : z1 - .41f), kWhite * .8f);
        facing(w, -kUp, Vec3(x0 + .4f, h - .01f, z0 + .4f), Vec3(x1 - .4f, h - .01f, z0 + .4f), Vec3(x1 - .4f, h - .01f, z1),
            Vec3(x0 + .4f, h - .01f, z1), kWhite * .8f);
        const float dx = first + 2 * bay + 3.6f;                      // the third bay is shut
        for (int k = 0; k < 5; ++k) block(m, Vec3(dx, .52f + 1.0f * (float)k, z1 - .35f), Vec3(3.9f, 0, 0), kUp * .49f, Vec3(0, 0, .05f),
            kRed * (k & 1 ? .9f : 1.0f));
        out.solid(Vec3(dx, 2.5f, z1 - .35f), Vec3(4.0f, 2.5f, .08f), Surface::Metal);
        room(out, Vec3(x0 + .4f, 0, z0 + .4f), Vec3(x1 - .4f, h, z1 - .4f), "Airfield fire station", .36f, .4f);
        for (int i = 0; i < 2; ++i) {                                // crash tenders: high, square, a gun on the roof
            const Vec3 c(first + 3.6f + bay * (float)i, .035f, 1782.5f + 4.5f * (float)i);
            NyPart t;
            SimpleMeshData& b = t.of(NySkin::Metal);
            const Vec3 lime(.52f, .62f, .08f);
            slabbed(b, { Vec3(0, .7f, -4.6f), Vec3(0, .7f, 4.0f), Vec3(0, 1.6f, 4.6f), Vec3(0, 3.0f, 4.2f), Vec3(0, 3.1f, -4.6f) }, 1.4f, lime);
            facing(b, Vec3(0, .3f, 1), Vec3(-1.3f, 1.75f, 4.57f), Vec3(1.3f, 1.75f, 4.57f), Vec3(1.3f, 2.85f, 4.26f), Vec3(-1.3f, 2.85f, 4.26f),
                kPane);
            for (float e : { -1.0f, 1.0f }) {
                facing(b, Vec3(e, 0, 0), Vec3(e * 1.41f, 1.8f, 2.3f), Vec3(e * 1.41f, 1.8f, 4.0f), Vec3(e * 1.41f, 2.8f, 3.9f),
                    Vec3(e * 1.41f, 2.8f, 2.3f), kPane); facing(b, Vec3(e, 0, 0), Vec3(e * 1.41f, 1.15f, -4.5f), Vec3(e * 1.41f, 1.15f, 4.0f),
                    Vec3(e * 1.41f, 1.4f, 4.0f), Vec3(e * 1.41f, 1.4f, -4.5f), kWhite);
                for (int k = 0; k < 3; ++k) facing(b, Vec3(e, 0, 0), Vec3(e * 1.41f, 1.55f, -4.2f + 2.05f * (float)k), Vec3(e * 1.41f, 1.55f,
                    -2.4f + 2.05f * (float)k), Vec3(e * 1.41f, 2.8f, -2.4f + 2.05f * (float)k), Vec3(e * 1.41f, 2.8f, -4.2f + 2.05f * (float)k),
                    kAlu * .8f);
                for (float z : { 2.6f, -1.6f, -3.2f }) tyre(t, Vec3(e * 1.15f, .66f, z), .66f, .24f);
                block(t.glow, Vec3(e * .8f, 3.2f, 3.7f), Vec3(.35f, 0, 0), kUp * .09f, Vec3(0, 0, .12f), Vec3(1, .08f, .05f));
            }
            rod(b, Vec3(0, 3.1f, 2.6f), Vec3(0, 3.45f, 2.6f), .16f, .16f, kRed, 8); rod(b, Vec3(0, 3.45f, 2.3f), Vec3(0, 3.6f, 4.6f), .10f, .07f,
                kRed, 8);
            append(fine.at(c), t, nykit::pose(c, 0));
            out.solid(c + kUp * 1.6f, Vec3(1.45f, 1.6f, 4.65f), Surface::Metal);
            roomLamp(out, Vec3(c.x + 4.4f, h - .5f, 1781), kCool, 150, 14);
        }
        for (int i = 0; i < 9; ++i) { const Vec3 c(x0 + 4 + 1.0f * (float)i, 0, z0 + .55f); NyPart& q = fine.at(c);
            block(q.of(NySkin::Plaster), c + kUp * 1.25f, Vec3(.24f, 0, 0), kUp * .5f, Vec3(0, 0, .10f), Vec3(.46f, .38f, .12f));
            lathe(q.of(NySkin::Enamel), c + kUp * 1.85f, { { .17f, 0 }, { .13f, .10f }, { 0, .17f } }, i % 4 ? kYellow : kWhite, 8);
            for (float e : { -.12f, .12f }) block(q.of(NySkin::Plaster), c + Vec3(e, .16f, .02f), Vec3(.06f, 0, 0), kUp * .16f, Vec3(0, 0, .10f),
            kIron); }
    }
    // ---- cargo: a long shed on a dock, doors at both sides, what came in piled before it
    {
        const float x0 = 2752, x1 = 2800, z0 = 1772, z1 = 1793, h = 6.8f, cx = .5f * (x0 + x1), cz = .5f * (z0 + z1);
        box(m, Vec3(cx, .5f * h + .5f, cz), Vec3(.5f * (x1 - x0), .5f * h, .5f * (z1 - z0)), kSheet, &kPitch);
        box(p.of(NySkin::Pavement), Vec3(cx, .5f, cz), Vec3(.5f * (x1 - x0) + .02f, .5f, .5f * (z1 - z0) + 1.6f), kConcrete);
        out.solid(Vec3(cx, .5f * h + .25f, cz), Vec3(.5f * (x1 - x0), .5f * h + .25f, .5f * (z1 - z0)));
        out.solid(Vec3(cx, .5f, cz), Vec3(.5f * (x1 - x0), .5f, .5f * (z1 - z0) + 1.6f));
        for (float x = x0 + .6f; x < x1; x += 1.2f) for (float s : { -1.0f, 1.0f }) block(m, Vec3(x, .5f * h + .6f,
            cz + s * (.5f * (z1 - z0) + .03f)), Vec3(.05f, 0, 0), kUp * (.5f * h - .4f), Vec3(0, 0, .03f), kSheet * .85f);
        for (int i = 0; i < 6; ++i) for (float s : { -1.0f, 1.0f }) { const Vec3 c(x0 + 5.2f + 7.5f * (float)i, 2.8f,
            cz + s * (.5f * (z1 - z0) + .08f)); for (int k = 0; k < 4; ++k) block(m, c + kUp * (-1.35f + .9f * (float)k), Vec3(1.9f, 0, 0),
            kUp * .43f, Vec3(0, 0, .03f), (i * 3 + (s > 0)) % 5 ? kSea : kRed); block(m, c + Vec3(0, 2.5f, s * .7f), Vec3(2.3f, 0, 0), kUp * .05f,
            Vec3(0, -.1f, .8f), kStucco); block(p.glow, c + Vec3(0, 2.3f, s * .25f), Vec3(.35f, 0, 0), kUp * .04f, Vec3(0, 0, .1f),
            Vec3(1, .9f, .7f)); }
        nykit::text(m, Vec3(cx, h - .8f, z0 - .1f), Vec3(0, 0, -1), 1.1f, "AIR FREIGHT AND MAIL", kWhite, .05f);
        nykit::text(m, Vec3(cx, h - .8f, z1 + .1f), Vec3(0, 0, 1), 1.1f, "AIR FREIGHT AND MAIL", kWhite, .05f);
        uint32_t rng = 0xCA60u;
        for (int i = 0; i < 9; ++i) {                                // boxes under nets on low pallets
            const Vec3 c(x0 + 3 + 5.2f * (float)i, 0, 1799.5f + 3.6f * (float)(i & 1));
            NyPart& q = fine.at(c);
            const float hh = pick(rng, .6f, 1.1f);
            box(q.of(NySkin::Metal), c + kUp * .08f, Vec3(1.5f, .08f, 1.2f), kAlu);
            for (int k = 0; k < 6; ++k) { const float a = pick(rng, .45f, hh), hx = pick(rng, .38f, .47f), hz = pick(rng, .42f, .54f);
                box(q.of(NySkin::Wood), c + Vec3(-.97f + .97f * (float)(k % 3), .17f + a, k < 3 ? -.57f : .57f), Vec3(hx, a, hz),
                k % 4 ? Vec3(.46f, .34f, .20f) * pick(rng, .8f, 1.2f) : kSea * 1.5f); }
            for (float e : { -.8f, 0.0f, .8f }) { const float t = .22f + 2 * hh; beam(q.of(NySkin::Plaster), c + Vec3(e, .16f, 1.22f),
                c + Vec3(e, t, 1.0f), .015f, kYellow); beam(q.of(NySkin::Moulded), c + Vec3(e, t, -1.0f), c + Vec3(e, t, 1.0f), .015f, kYellow); }
            out.solid(c + kUp * .8f, Vec3(1.5f, .8f, 1.2f), Surface::Wood);
        }
        place(out, NyUse::Work, Vec3(x1 - 4, 0, z1 + 3.2f), "Freight office: parcels for the city", PI, 2);
    }
    // ---- fuel: three tanks in a wall that would hold them, pumps, a loading arm
    {
        const Vec3 c(2523, 0, 1793);
        for (float s : { -1.0f, 1.0f }) { box(p.of(NySkin::Pavement), c + Vec3(0, .5f, s * 15), Vec3(20, .5f, .2f), kConcrete);
            box(p.of(NySkin::Pavement), c + Vec3(s * 20, .5f, 0), Vec3(.2f, .5f, 14.8f), kConcrete);
            out.solid(c + Vec3(0, .5f, s * 15), Vec3(20, .5f, .2f)); out.solid(c + Vec3(s * 20, .5f, 0), Vec3(.2f, .5f, 14.8f)); }
        for (int i = 0; i < 3; ++i) {
            const Vec3 t = c + Vec3(-12.5f + 12.5f * (float)i, 0, i == 1 ? 5.0f : -3.0f);
            lathe(m, t, { { 5.2f, 0 }, { 5.2f, 8.2f }, { 5.35f, 8.3f }, { 0, 9.2f } }, kWhite, 26); lathe(m, t, { { 5.23f, 5.6f }, { 5.23f, 6.6f } },
                i == 1 ? kRed : kSea, 26);
            for (int k = 0; k < 28; ++k) { const float a = .16f * (float)k; const Vec3 d = heading(a), s = cross(kUp, d);
                block(m, t + d * 5.65f + kUp * (.3f + .285f * (float)k), d * .42f, kUp * .02f, s * .40f, kSteel);
                if (k < 27) { const Vec3 e = heading(a + .16f); beam(m, t + d * 6.05f + kUp * (1.3f + .285f * (float)k),
                t + e * 6.05f + kUp * (1.585f + .285f * (float)k), .025f, kYellow);
                if (k % 3 == 0) beam(m, t + d * 6.05f + kUp * (.3f + .285f * (float)k), t + d * 6.05f + kUp * (1.3f + .285f * (float)k), .02f,
                kYellow); } }
            out.solid(t + kUp * 4.1f, Vec3(4.3f, 4.1f, 4.3f), Surface::Metal);
            rod(m, t + Vec3(0, .5f, -4.8f), Vec3(t.x, .5f, c.z - 12.6f), .14f, .14f, kSea, 8);
        }
        rod(m, c + Vec3(-13, .5f, -12.6f), c + Vec3(23.5f, .5f, -12.6f), .16f, .16f, kSea, 8);
        for (int i = 0; i < 2; ++i) { const Vec3 q = c + Vec3(25.2f, 0, -10.0f + 5.0f * (float)i); stand(out, m, q, Vec3(.4f, .9f, .6f), kRed);
            rod(m, q + kUp * 1.8f, q + kUp * 3.6f, .07f, .07f, kAlu, 7); rod(m, q + kUp * 3.6f, q + Vec3(2.6f, 3.3f, 0), .07f, .06f, kAlu, 7);
            rod(m, q + Vec3(2.6f, 3.3f, 0), q + Vec3(2.6f, 1.8f, 0), .05f, .05f, kIron, 7); }
        nykit::text(m, c + Vec3(0, 5.75f, -8.3f), Vec3(0, 0, -1), .7f, "", kWhite);
        for (float x : { -14.0f, 0.0f, 14.0f }) { block(m, c + Vec3(x, .55f, -15.22f), Vec3(1.6f, 0, 0), kUp * .3f, Vec3(0, 0, .02f), kRed);
            nykit::text(m, c + Vec3(x, .42f, -15.26f), Vec3(0, 0, -1), .26f, "NO SMOKING", kWhite); }
    }
    // ---- the radar's tower: four legs, a cabin, a deck; the sail on it turns
    {
        const Vec3 c(kRadarX, 0, kRadarZ);
        const Vec3 red(.55f, .12f, .05f);
        for (int k = 0; k < 4; ++k) {
            const float y0 = 3.6f * (float)k, y1 = y0 + 3.6f, a = lerpf(3.0f, 1.9f, y0 / 14.4f), b = lerpf(3.0f, 1.9f, y1 / 14.4f);
            for (int i = 0; i < 4; ++i) { const float sx = i == 0 || i == 3 ? -1.0f : 1.0f, sz = i < 2 ? -1.0f : 1.0f,
                tx = i == 3 || i == 2 ? -1.0f : 1.0f, tz = i == 0 || i == 3 ? -1.0f : 1.0f; const Vec3 p0 = c + Vec3(sx * a, y0, sz * a),
                p1 = c + Vec3(sx * b, y1, sz * b), q0 = c + Vec3(tx * a, y0, tz * a), q1 = c + Vec3(tx * b, y1, tz * b);
                beam(m, p0, p1, .11f, k & 1 ? kWhite : red); beam(m, p1, q1, .07f, k & 1 ? kWhite : red); beam(m, p0, q1, .045f, kSteel);
                beam(m, q0, p1, .045f, kSteel); }
        }
        box(m, c + kUp * 14.5f, Vec3(2.8f, .12f, 2.8f), kSteel); box(w, c + Vec3(0, 1.4f, 7), Vec3(2.4f, 1.4f, 1.6f), kStucco, &kPitch);
        box(w, c + kUp * 15.0f, Vec3(.9f, .6f, .9f), kWhite);
        nykit::railing(m, c + Vec3(-2.75f, 14.6f, -2.75f), c + Vec3(2.75f, 14.6f, -2.75f), 1, 1.4f, kYellow, 2);
        nykit::railing(m, c + Vec3(-2.75f, 14.6f, 2.75f), c + Vec3(2.75f, 14.6f, 2.75f), 1, 1.4f, kYellow, 2);
        for (float x : { -3.0f, 3.0f }) for (float z : { -3.0f, 3.0f }) out.solid(c + Vec3(x, 2, z), Vec3(.2f, 2, .2f), Surface::Metal);
        out.solid(c + Vec3(0, 1.4f, 7), Vec3(2.4f, 1.4f, 1.6f));
    }
    // ---- the flying club: a green hut with a porch, a flag, chairs on the grass
    {
        const Vec3 c(3248, 0, 1782);
        SimpleMeshData& wd = p.of(NySkin::Wood);
        const Vec3 green(.12f, .26f, .20f);
        box(wd, c + kUp * 1.6f, Vec3(9, 1.6f, 4), green); out.solid(c + kUp * 1.6f, Vec3(9, 1.6f, 4), Surface::Wood);
        gable(p, c + kUp * 3.2f, Vec3(1, 0, 0), 9, 4, 1.9f, .6f, Vec3(.30f, .13f, .09f), NySkin::Wood, green);
        box(wd, c + Vec3(0, .11f, 5.4f), Vec3(9, .11f, 1.4f), kPlank); out.solid(c + Vec3(0, .11f, 5.4f), Vec3(9, .11f, 1.4f), Surface::Wood);
        cloth(m, c + Vec3(-9.3f, 3.2f, 4.0f), c + Vec3(9.3f, 3.2f, 4.0f), c + Vec3(9.3f, 2.7f, 7.0f), c + Vec3(-9.3f, 2.7f, 7.0f), kRust);
        for (float x : { -8.7f, -2.9f, 2.9f, 8.7f }) { beam(wd, c + Vec3(x, .2f, 6.6f), c + Vec3(x, 2.75f, 6.6f), .07f, kWhite);
            out.solid(c + Vec3(x, 1.4f, 6.6f), Vec3(.08f, 1.3f, .08f), Surface::Wood); }
        for (float s : { -1.0f, 1.0f }) for (float x : { -6.5f, -3.0f, 3.0f, 6.5f }) { glowPane(p, Vec3(0, 0, s), c + Vec3(x - .8f, 0, s * 4.03f),
            c + Vec3(x + .8f, 0, s * 4.03f), 1.1f, 2.5f, Vec3(.20f, .15f, .09f)); for (float e : { -.85f, 0.0f, .85f }) block(wd,
            c + Vec3(x + e, 1.8f, s * 4.05f), Vec3(.05f, 0, 0), kUp * .75f, Vec3(0, 0, .03f), kWhite); }
        block(wd, c + Vec3(0, 1.3f, 4.05f), Vec3(.55f, 0, 0), kUp * 1.1f, Vec3(0, 0, .04f), kWhite); nykit::text(wd, c + Vec3(0, 2.75f, 7.02f),
            Vec3(0, 0, 1), .42f, "MARSH POINT FLYING CLUB", kWhite, .02f); nykit::text(wd, c + Vec3(0, 2.65f, -4.04f), Vec3(0, 0, -1), .42f,
            "MARSH POINT FLYING CLUB", kWhite, .02f);
        rod(m, c + Vec3(11, 0, 5), c + Vec3(11, 8, 5), .07f, .03f, kWhite, 7); for (int k = 0; k < 4; ++k) cloth(p.of(NySkin::Moulded),
            c + Vec3(11.05f + .5f * (float)k, 7.0f, 5 + .12f * std::sin(2.0f * (float)k)), c + Vec3(11.55f + .5f * (float)k, 7.0f,
            5 + .12f * std::sin(2.0f * (float)(k + 1))), c + Vec3(11.55f + .5f * (float)k, 7.9f, 5 + .12f * std::sin(2.0f * (float)(k + 1))),
            c + Vec3(11.05f + .5f * (float)k, 7.9f, 5 + .12f * std::sin(2.0f * (float)k)), k & 1 ? kWhite : kSea * 1.5f);
        for (float x : { -5.0f, -1.5f, 5.0f }) { NyPart& q = fine.at(c); nykit::bench(out, q, c + Vec3(x, .22f, 4.75f), 0, kPlank, kIron);
            place(out, NyUse::Seat, c + Vec3(x, .22f, 5.12f), "The club's porch"); }
        out.lamps.push_back({ c + Vec3(0, 2.6f, 5.4f), kWarm, 120, 11 });
    }
    // ---- winter waits at the far end: ploughs in a row, a heap of sand under a sheet
    for (int i = 0; i < 4; ++i) {
        const Vec3 c(3400 + 6.5f * (float)i, 0, 1786);
        NyPart t;
        SimpleMeshData& b = t.of(NySkin::Metal);
        slabbed(b, { Vec3(0, .8f, .6f), Vec3(0, .8f, 3.1f), Vec3(0, 1.8f, 3.2f), Vec3(0, 2.9f, 2.7f), Vec3(0, 2.9f, .6f) }, 1.2f, kYellow);
        slabbed(b, { Vec3(0, .9f, -3.6f), Vec3(0, .9f, .4f), Vec3(0, 2.2f, .5f), Vec3(0, 2.2f, -3.9f) }, 1.25f, kSheet);
        facing(b, Vec3(0, .3f, 1), Vec3(-1.05f, 1.9f, 3.19f), Vec3(1.05f, 1.9f, 3.19f), Vec3(1.05f, 2.8f, 2.78f), Vec3(-1.05f, 2.8f, 2.78f), kPane);
        for (int k = 0; k < 4; ++k) block(b, Vec3(0, .35f + .28f * (float)k, 4.4f + .12f * (float)(k * k) * .5f), Vec3(1.9f, 0, -.35f), kUp * .15f,
            Vec3(.01f, 0, .04f), i & 1 ? kRed : kYellow);
        for (float e : { -1.0f, 1.0f }) for (float z : { 2.0f, -2.6f }) tyre(t, Vec3(e * 1.05f, .55f, z), .55f, .18f);
        append(fine.at(c), t, nykit::pose(c, 0));
        out.solid(c + Vec3(0, 1.45f, .3f), Vec3(1.3f, 1.45f, 4.3f), Surface::Metal);
    }
    lathe(p.of(NySkin::Pavement), Vec3(3440, 0, 1788), { { 9, 0 }, { 6.4f, 2.0f }, { 3.0f, 4.0f }, { .8f, 4.8f }, { 0, 4.9f } },
        Vec3(.52f, .43f, .29f), 18); out.solid(Vec3(3440, 1.7f, 1788), Vec3(5.6f, 1.7f, 5.6f), Surface::Sand);
    fine.into(out);
}
}}} // namespace pm::queenspart::air
