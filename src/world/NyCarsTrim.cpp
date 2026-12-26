// NyCarsTrim.cpp - what tells a car's age: lamps, grille, bumpers, handles, mirrors,
// mouldings, plates. All of it is laid on the skin of the body by asking where it is.
#include "NyCarsKit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace nycars {

// ================================= lamps =====================================
void Build::lamps() {
    const Loop& L = s.tub;
    // A piece of glass flush with the body, dark round it, and the same again a hair
    // further out for when it shines. `twice`: a stop lamp as well as a tail lamp.
    auto lens = [&](int lamp, Q a, Q b, Q c, Q d, const Vec3& col, bool rim = true, bool twice = true) {
        if (lod == 2 && lamp == (int)NyCarLamp::TurnRight) return;
        if (rim && !lod) {
            // As wide at the ends as above and below, however fast u runs there.
            auto edge = [&](float u) { const float v = clampf(u, .05f, 4.95f); return (a.u < b.u ? .011f : -.011f) * .04f / length(L.at(v + .02f) - L.at(v - .02f)); };
            const float h = .010f, ea = edge(a.u), eb = edge(b.u), ec = edge(c.u), ed = edge(d.u);
            patch(s.chromed ? m.gloss : m.trim, { a.u - ea, a.y - h }, { b.u + eb, b.y - h }, { c.u + ec, c.y + h }, { d.u - ed, d.y + h }, .003f, s.chromed ? ink::chrome : ink::gap);
        }
        patch(m.gloss, a, b, c, d, lod ? .008f : .007f, col);
        if (lod == 2) return;
        const bool turn = lamp == (int)NyCarLamp::TurnRight;
        both = !turn;
        patch(m.lit[lamp], a, b, c, d, .012f, ink::body);
        if (lamp == (int)NyCarLamp::Tail && twice) patch(m.lit[(int)NyCarLamp::Stop], a, b, c, d, .013f, ink::body);
        both = true;
    };
    auto bulb = [&](int lamp, float x, float y, float r, bool rear, const Vec3& col, float proud = .012f, const Vec3& shell = Vec3(-1, 0, 0)) {
        const Vec3 axis(0, 0, rear ? -1.0f : 1.0f);
        Vec3 c = face(x, y, rear);
        const Vec3 hi = face(x, y + r * .8f, rear), lo = face(x, y - r * .8f, rear), out = face(x + r * .7f, y, rear);
        // Out to the middle of what it covers: the brow is let into the wing, the chin stands clear of it.
        c.z = rear ? std::min(c.z, .5f * (hi.z + lo.z)) - proud : std::max(c.z, .5f * (hi.z + lo.z)) + proud;
        const float deep = std::fabs(c.z - out.z) + std::fabs(hi.z - lo.z) + .03f;
        const int N = lod == 0 ? 14 : 7;
        if (lod < 2) ringOf(shell.x >= .9f ? m.paint : shell.x >= 0 ? m.trim : s.chromed ? m.gloss : m.trim, c, axis, r * .92f, r * 1.13f, deep, shell.x >= 0 ? shell : s.chromed ? ink::chrome : ink::plastic, N);
        disc(m.gloss, c + axis * (lod ? .004f : -.004f), axis, r * (lod == 2 ? 1.1f : .95f), lod ? 0 : r * .24f, col, N);
        if (lod == 2) return;
        const bool turn = lamp == (int)NyCarLamp::TurnRight;
        both = !turn;
        disc(m.lit[lamp], c + axis * (r * .06f + .004f), axis, r * .93f, r * .24f, ink::body, 8);
        if (lamp == (int)NyCarLamp::Tail) disc(m.lit[(int)NyCarLamp::Stop], c + axis * (r * .07f + .005f), axis, r * .93f, r * .24f, ink::body, 8);
        both = true;
    };
    const int HEAD = (int)NyCarLamp::Head, TAIL = (int)NyCarLamp::Tail, TURN = (int)NyCarLamp::TurnRight;
    const float hx = s.headX * L.half, y = s.headY, w = s.headW, h = s.headH;
    auto fu = [&](float x) { return L.ux(x, false); };
    auto ru = [&](float x) { return L.ux(x, true); };
    switch (s.head) {
    case Head::Round: case Head::Bug:
        bulb(HEAD, hx, y, h, false, ink::lamp, s.head == Head::Bug ? .030f : .010f, s.head == Head::Bug ? ink::body : Vec3(-1, 0, 0));
        bulb(TURN, hx, y - h - .075f, .033f, false, ink::amber, .008f);
        break;
    case Head::Twin:
        bulb(HEAD, hx + h * 1.12f, y, h, false, ink::lamp);
        bulb(HEAD, hx - h * 1.12f, y, h, false, ink::lamp);
        lens(TURN, { fu(hx - .10f), y - h - .075f }, { fu(hx + .10f), y - h - .075f }, { fu(hx + .10f), y - h - .040f }, { fu(hx - .10f), y - h - .040f }, ink::amber);
        break;
    case Head::Square:
        lens(HEAD, { fu(hx - w), y - h }, { fu(hx + w * .55f), y - h }, { fu(hx + w * .55f), y + h }, { fu(hx - w), y + h }, ink::lamp);
        lens(TURN, { fu(hx + w * .65f), y - h }, { fu(hx + w * .65f + .12f), y - h }, { fu(hx + w * .65f + .12f), y + h }, { fu(hx + w * .65f), y + h }, ink::amber);
        break;
    case Head::SquareTwin:
        for (float e : { -.52f, .52f }) lens(HEAD, { fu(hx + w * (e - .47f)), y - h }, { fu(hx + w * (e + .47f)), y - h }, { fu(hx + w * (e + .47f)), y + h }, { fu(hx + w * (e - .47f)), y + h }, ink::lamp);
        lens(TURN, { fu(hx + w * 1.1f), y - h }, { 2.05f, y - h }, { 2.05f, y + h }, { fu(hx + w * 1.1f), y + h }, ink::amber);
        break;
    case Head::Swept:
        lens(HEAD, { fu(hx - w), y - h * .8f }, { 1.72f, y - h * .35f }, { 1.72f, y + h * 1.05f }, { fu(hx - w), y + h * .35f }, ink::lamp);
        lens(TURN, { 1.74f, y - h * .33f }, { 2.10f, y + h * .25f }, { 2.10f, y + h * 1.25f }, { 1.74f, y + h * 1.06f }, ink::amber * 1.2f);
        break;
    case Head::Slim:
        lens(HEAD, { fu(hx - w), y - h * .5f }, { 1.80f, y }, { 1.80f, y + h }, { fu(hx - w), y + h * .3f }, ink::lamp);
        lens(TURN, { 1.82f, y }, { 2.12f, y + h * .5f }, { 2.12f, y + h * 1.2f }, { 1.82f, y + h }, ink::lamp * .9f);
        if (!lod) bulb(HEAD, hx + .05f, s.bumpY - .06f, .035f, false, ink::lamp, .002f, ink::plastic);
        break;
    case Head::Popup:                                    // asleep under their lids; the slots below are the side lamps
        lens(TURN, { fu(hx - w), y - h }, { 1.9f, y - h }, { 1.9f, y }, { fu(hx - w), y }, ink::amber);
        lens(HEAD, { fu(hx - w * 2.1f), y - h }, { fu(hx - w * 1.1f), y - h }, { fu(hx - w * 1.1f), y }, { fu(hx - w * 2.1f), y }, ink::lamp);
        break;
    }
    if (s.chassis == 0) {
    const float tx = s.tailX * L.half, ty = s.tailY, tw = s.tailW, th = s.tailH;
    switch (s.tailLamp) {
    case Tail::Round:
        bulb(TAIL, tx, ty, th, true, ink::red);
        bulb(TURN, tx - th * 2.3f, ty, th * .7f, true, ink::amber);
        break;
    case Tail::Twin:
        bulb(TAIL, tx, ty, th, true, ink::red);
        bulb(TAIL, tx - th * 2.35f, ty, th, true, ink::red);
        lens(TURN, { ru(tx - .06f), s.bumpY + s.bumpH + .025f }, { ru(tx + .06f), s.bumpY + s.bumpH + .025f }, { ru(tx + .06f), s.bumpY + s.bumpH + .055f }, { ru(tx - .06f), s.bumpY + s.bumpH + .055f }, ink::amber);
        break;
    case Tail::Block:
        lens(TAIL, { ru(tx - tw * .3f), ty - th }, { ru(tx + tw), ty - th }, { ru(tx + tw), ty + th }, { ru(tx - tw * .3f), ty + th }, ink::red);
        lens(TURN, { ru(tx - tw * .62f), ty - th }, { ru(tx - tw * .34f), ty - th }, { ru(tx - tw * .34f), ty + th }, { ru(tx - tw * .62f), ty + th }, ink::amber);
        if (lod < 2) patch(m.gloss, { ru(tx - tw), ty - th }, { ru(tx - tw * .66f), ty - th }, { ru(tx - tw * .66f), ty + th }, { ru(tx - tw), ty + th }, .007f, ink::lamp * .7f);
        break;
    case Tail::Tall: {
        const float a = 3.92f, b = 3.45f;
        lens(TAIL, { a, ty - th }, { b, ty - th }, { b, ty + th * .25f }, { a, ty + th * .25f }, ink::red);
        lens(TURN, { a, ty + th * .30f }, { b, ty + th * .30f }, { b, ty + th * .68f }, { a, ty + th * .68f }, ink::amber);
        if (lod < 2) patch(m.gloss, { a, ty + th * .72f }, { b, ty + th * .72f }, { b, ty + th }, { a, ty + th }, .007f, ink::lamp * .7f);
        break;
    }
    case Tail::Swept:
        lens(TAIL, { ru(tx - tw), ty - th * .5f }, { 3.30f, ty - th * .9f }, { 3.05f, ty + th }, { ru(tx - tw), ty + th * .8f }, ink::red);
        lens(TURN, { ru(tx - tw * .9f), ty - th * .98f }, { 3.42f, ty - th * 1.5f }, { 3.40f, ty - th * .98f }, { ru(tx - tw * .9f), ty - th * .6f }, ink::amber, false);
        break;
    case Tail::Bar:
        lens(TAIL, { 5, ty - th }, { ru(L.half * .55f), ty - th }, { ru(L.half * .55f), ty + th }, { 5, ty + th }, ink::red, true, false);
        lens(TAIL, { ru(L.half * .57f), ty - th * 1.2f }, { 3.25f, ty - th * 1.2f }, { 3.15f, ty + th * 1.2f }, { ru(L.half * .57f), ty + th }, ink::red);
        lens(TURN, { 3.70f, ty - th * 2.0f }, { 3.25f, ty - th * 2.0f }, { 3.25f, ty - th * 1.4f }, { 3.70f, ty - th * 1.4f }, ink::amber, false);
        break;
    case Tail::Fin: {
        // The wing runs out past the boot into a blade with a rocket's exhaust in it.
        const float zt = L.rear + .02f, x = L.side(L.zR()) - .085f;
        const Vec3 a(x, ty + th * 1.6f + .10f, zt - .03f), foot(x, topY(x, zt + .95f) - .02f, zt + .95f);
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 l0(x + e * .055f, ty - .02f, zt + .06f), l1(x + e * .05f, topY(x, zt + .80f) - .05f, zt + .80f);
            quad(m.paint, Vec3(e, .4f, 0), l1, l0, a, foot, ink::body);
            quad(m.paint, Vec3(e, .3f, -.6f), l0, a, Vec3(x, ty, zt - .05f), l0, ink::body);
        }
        for (float dy : { -.02f, -.02f - 2.1f * th }) {
            const Vec3 c(x, ty + dy, zt - .055f), back(0, 0, -1);
            if (lod < 2) ringOf(m.gloss, c, back, th * .85f, th * 1.12f, .12f, ink::chrome, lod ? 7 : 12);
            disc(m.gloss, c + back * .002f, back, th * .95f, lod ? 0 : th * .9f, ink::red, lod ? 6 : 10);
            if (lod == 2) break;
            for (int k : { TAIL, (int)NyCarLamp::Stop }) disc(m.lit[k], c + back * (.008f + .001f * (float)k), back, th * .95f, th * .9f, ink::body, 8);
        }
        if (lod < 2) lens(TURN, { ru(L.half * .5f), s.bumpY + .10f }, { ru(L.half * .64f), s.bumpY + .10f }, { ru(L.half * .64f), s.bumpY + .14f }, { ru(L.half * .5f), s.bumpY + .14f }, ink::amber);
        break;
    }
    case Tail::Small:
        lens(TAIL, { ru(tx - tw), ty - th }, { ru(tx + tw), ty - th }, { ru(tx + tw), ty + th * .3f }, { ru(tx - tw), ty + th * .3f }, ink::red);
        lens(TURN, { ru(tx - tw), ty + th * .4f }, { ru(tx + tw), ty + th * .4f }, { ru(tx + tw), ty + th }, { ru(tx - tw), ty + th }, ink::amber);
        break;
    }
    m.tailAt[1] = face(tx, ty, true, .03f); m.tailAt[0] = Vec3(-m.tailAt[1].x, m.tailAt[1].y, m.tailAt[1].z);
    if (s.info.year >= 1987 && s.hat == Hat::Steel && s.rearGlass && lod < 2) {      // the third stop lamp
        const Vec3 a = house(4.72f, 4.72f, s.glass1 - .02f, .012f), b = house(5, 5, s.glass1 - .02f, .012f), d(0, .03f, 0);
        quad(m.gloss, Vec3(0, .2f, -1), a, b, b - d, a - d, ink::red);
        quad(m.lit[(int)NyCarLamp::Stop], Vec3(0, .2f, -1), a - Vec3(0, 0, .004f), b - Vec3(0, 0, .004f), b - d - Vec3(0, 0, .004f), a - d - Vec3(0, 0, .004f), ink::body);
    }
    }
    m.headAt[1] = face(hx, y, false, .03f); m.headAt[0] = Vec3(-m.headAt[1].x, m.headAt[1].y, m.headAt[1].z);
}

// =========================== grille and bumpers ==============================
void Build::front() {
    const Loop& L = s.tub;
    const float X = s.grilleX * L.half, y = s.grilleY, h = s.grilleH;
    auto fu = [&](float x) { return L.ux(x, false); };
    auto slab = [&](SimpleMeshData& to, float x0, float x1, float y0, float y1, float lift, const Vec3& col) {
        patch(to, { fu(x0), y0 }, { fu(x1), y0 }, { fu(x1), y1 }, { fu(x0), y1 }, lift, col);
    };
    // A rail stands out from the hole: its face, and its upper edge which catches the light.
    auto rail = [&](SimpleMeshData& to, float x0, float x1, float y0, float y1, float out, const Vec3& col, int nu) {
        slab(to, x0, x1, y0, y1, out, col);
        for (int i = 0; i < nu && !lod; ++i) {
            const float a = lerpf(fu(x0), fu(x1), (float)i / (float)nu), b = lerpf(fu(x0), fu(x1), (float)(i + 1) / (float)nu);
            quad(to, Vec3(0, 1, 0), wall(a, y1, out), wall(b, y1, out), wall(b, y1, 0), wall(a, y1, 0), col);
        }
    };
    if (s.grille != Grille::None) {
        const Vec3 metal = s.chromed ? ink::chrome : ink::chrome * .8f;
        if (s.grille != Grille::Split) slab(m.trim, 0, X, y - h, y + h, .004f, ink::dark);
        if (!lod) switch (s.grille) {
        case Grille::Bars:
            for (int i = 0; i < 4; ++i) { const float yy = lerpf(y - h, y + h, ((float)i + .5f) / 4.0f); rail(m.gloss, 0, X, yy - .007f, yy + .007f, .018f, metal, 3); }
            break;
        case Grille::Rods:
            for (int i = 0; i < 9; ++i) { const float x = X * ((float)i + .5f) / 9.0f; slab(m.gloss, x - .006f, x + .006f, y - h, y + h, .018f, metal); }
            break;
        case Grille::Egg:
            for (int i = 0; i < 3; ++i) { const float yy = lerpf(y - h, y + h, ((float)i + 1) / 4.0f); rail(m.gloss, 0, X, yy - .005f, yy + .005f, .020f, metal, 3); }
            for (int i = 0; i < 7; ++i) { const float x = X * ((float)i + .5f) / 7.0f; slab(m.gloss, x - .004f, x + .004f, y - h, y + h, .016f, metal * .9f); }
            break;
        case Grille::Mesh:
            for (int i = 0; i < 4; ++i) { const float yy = lerpf(y - h, y + h, ((float)i + 1) / 5.0f); slab(m.trim, 0, X * .98f, yy - .004f, yy + .004f, .010f, ink::plastic * 1.5f); }
            slab(m.gloss, 0, .055f, y - .035f, y + .035f, .018f, ink::chrome);                          // the maker's mark
            break;
        case Grille::Split:                              // two openings with a body-coloured post between
            slab(m.trim, .05f, X, y - h, y + h, .004f, ink::dark);
            for (int i = 0; i < 6; ++i) { const float x = lerpf(.05f, X, ((float)i + .5f) / 6.0f); slab(m.gloss, x - .005f, x + .005f, y - h, y + h, .013f, metal * .8f); }
            for (float yy : { y - h, y + h }) rail(m.gloss, .045f, X + .005f, yy - .006f, yy + .006f, .016f, metal, 2);
            for (float xx : { .048f, X }) slab(m.gloss, xx - .006f, xx + .006f, y - h, y + h, .016f, metal);
            break;
        case Grille::Crest: {                            // an upright chrome shell with rods in it
            for (int i = 0; i < 7; ++i) { const float x = X * ((float)i + .5f) / 7.0f; slab(m.gloss, x - .006f, x + .006f, y - h, y + h, .022f, metal); }
            const Vec3 c = face(0, y + h, false, .02f);
            quad(m.gloss, Vec3(0, 1, 0), c, c + Vec3(X + .02f, 0, -.01f), c + Vec3(X + .02f, -.01f, -.12f), c + Vec3(0, .01f, -.12f), metal);
            box(m.gloss, c + Vec3(0, .035f, -.05f), Vec3(.006f, .035f, .035f), metal, .4f);             // the mascot
            break;
        }
        default: break;
        }
        if (!lod && s.grille != Grille::Split && s.grille != Grille::Slot) {
            const Vec3 col = s.grille == Grille::Mesh && !s.chromed ? ink::plastic : metal;
            SimpleMeshData& to = s.grille == Grille::Mesh && !s.chromed ? m.trim : m.gloss;
            rail(to, 0, X + .012f, y + h - .003f, y + h + .013f, .020f, col, 3);
            rail(to, 0, X + .012f, y - h - .013f, y - h + .003f, .020f, col, 3);
            slab(to, X - .003f, X + .013f, y - h, y + h, .020f, col);
        }
    }
    if (lod == 2) {
        if (s.bumper != Bumper::Body) for (float u : { 0.0f, 3.2f }) if (u == 0 || s.chassis == 0) patch(s.bumper == Bumper::Plastic ? m.trim : m.gloss, { u, s.bumpY - .06f }, { u + 1.8f, s.bumpY - .06f }, { u + 1.8f, s.bumpY + .06f }, { u, s.bumpY + .06f }, .05f, s.bumper == Bumper::Plastic ? ink::plastic : ink::chrome);
        return;
    }
    const float yb = s.bumpY, hb = s.bumpH;
    const Vec3 dull = s.chromed ? ink::plastic * 1.6f : s.trimCol;
    switch (s.bumper) {
    case Bumper::Body: {                                 // moulded in with the car: an intake, a lip, a diffuser
        const float yl = along(s.low, L.front);
        slab(m.trim, 0, L.half * .62f, yl + .05f, yb - .05f, .005f, ink::dark);
        patch(m.trim, { 0, yl + .004f }, { 1.95f, yl + .004f }, { 1.95f, yl + .035f }, { 0, yl + .035f }, .012f, ink::plastic);
        const float yr = along(s.low, L.rear);
        patch(m.trim, { 5, yr + .004f }, { 3.5f, yr + .004f }, { 3.6f, yr + .11f }, { 5, yr + .11f }, .006f, ink::plastic);
        seam({ { 1.96f, s.headY - s.headH }, { 2.02f, yb + .04f }, { 2.03f, yb - .10f } });
        break;
    }
    case Bumper::Blade:
        band(m.gloss, 0, 2.06f, yb, hb, .055f, ink::chrome, 8);
        band(m.gloss, 2.94f, 5, yb, hb, .055f, ink::chrome, 8);
        if (!lod) for (bool rear : { false, true }) box(m.gloss, face(L.half * .42f, yb, rear, .07f), Vec3(.022f, hb * 1.5f, .025f), ink::chrome);
        break;
    case Bumper::Big:                                    // on rams, five miles an hour without a scratch
        band(m.gloss, 0, 2.08f, yb, hb, .115f, ink::chrome * .9f, 8);
        band(m.gloss, 2.92f, 5, yb, hb, .115f, ink::chrome * .9f, 8);
        if (!lod) { band(m.trim, 0, 2.07f, yb, hb * .30f, .128f, ink::rubber, 7); band(m.trim, 2.93f, 5, yb, hb * .30f, .128f, ink::rubber, 7); }
        break;
    case Bumper::Plastic:
        band(m.trim, 0, 2.10f, yb, hb, .030f, dull, 8);
        band(m.trim, 2.90f, 5, yb, hb, .030f, dull, 8);
        if (s.chromed && !lod) for (float u : { 0.0f, 2.90f }) band(m.gloss, u, u + 2.1f, yb + hb * .5f, .010f, .034f, ink::chrome, 8);     // a bright line along it
        slab(m.trim, 0, L.half * .55f, yb - hb - .075f, yb - hb - .015f, .005f, ink::dark);
        break;
    case Bumper::Pipe:                                   // a van's: a step behind, a black blade in front
        band(m.trim, 0, 1.95f, yb, hb, .045f, s.trimCol, 7);
        if (s.chassis == 0) band(m.trim, 3.3f, 5, yb, hb * .8f, .10f, s.trimCol, 5);
        break;
    }
}

// ================================= seams =====================================
void Build::seams() {
    if (lod) return;
    const Loop& L = s.tub;
    const float R = s.info.wheel + s.gapR + .015f;
    auto floorAt = [&](float z) {                        // the lowest a shut line may go: over the sill, round the arch
        float y = along(s.low, z) + .055f;
        for (float axle : { s.info.axleF, s.info.axleR }) if (std::fabs(z - axle) < R) y = std::max(y, s.info.wheel + std::sqrt(R * R - sq(z - axle)));
        return y;
    };
    const float top = s.sliding ? .02f : .012f;
    for (float z : s.doors) {
        std::vector<Q> line;
        const float y0 = floorAt(z), y1 = along(s.top, z) - top;
        for (int i = 0; i <= 1; ++i) line.push_back({ L.uz(z), lerpf(y0, y1, (float)i) });
        seam(line);
    }
    if (s.doors.size() > 1) {
        std::vector<Q> line;
        const int k = (int)((s.doors.front() - s.doors.back()) / .16f) + 1;
        for (int i = 0; i <= k; ++i) { const float z = lerpf(s.doors.front(), s.doors.back(), (float)i / (float)k); line.push_back({ L.uz(z), floorAt(z) }); }
        seam(line);
    }
    if (s.sliding) {                                     // the rail the side door runs on
        const float z0 = s.doors.size() > 2 ? s.doors[2] : -.5f, y = along(s.top, z0) - .12f;
        for (int i = 0; i < 4; ++i) {
            const float a = lerpf(z0, L.zR() + .1f, (float)i / 4.0f), b = lerpf(z0, L.zR() + .1f, (float)(i + 1) / 4.0f);
            patch(m.trim, { L.uz(a), y }, { L.uz(b), y }, { L.uz(b), y + .028f }, { L.uz(a), y + .028f }, .003f, ink::gap);
        }
    }
    // On top: bonnet and boot, drawn a little in from the wings.
    const float qh = .80f, zc = base.zF() + .02f;
    if (L.zF() - zc > .15f) {
        std::vector<Q> line;
        for (int i = 0; i <= 4; ++i) { const float z = lerpf(zc, L.zF() + .02f, (float)i / 4.0f); line.push_back({ L.side(z) * qh, z }); }
        lidSeam(line);
        const float y = std::min(edgeY(0) - s.round - .015f, s.grilleY + s.grilleH + .05f);
        seam({ { 0, y }, { .5f, y }, { 1, y }, { 1.5f, y } });
    }
    const float zb = base.zR() - .03f;
    if (s.chassis != 0) return;
    if (s.bed0 == s.bed1 && zb - L.zR() > .12f) {
        lidSeam({ { L.side(zb) * .82f, zb }, { L.side(L.zR()) * .82f, L.zR() - .02f } });
        const float u = L.ux(L.half * .74f, true), y0 = s.bumpY + s.bumpH + .02f;
        if (s.tailX > .74f || s.tailLamp == Tail::Bar) seam({ { u, edgeY(u) - .03f }, { u, y0 } });
        seam({ { 5, y0 }, { 4.5f, y0 }, { u, y0 } });
    } else {                                             // a tailgate, or two doors
        const float u = L.ux(L.half * .80f, true), y0 = s.bumpY + s.bumpH + .02f, y1 = edgeY(5) - .02f;
        seam({ { u, y1 }, { u, .5f * (y0 + y1) }, { u, y0 } });
        seam({ { 5, y0 }, { 4.5f, y0 }, { u, y0 } });
        if (s.info.sort == NyCarSort::Van) seam({ { 4.995f, y1 }, { 4.995f, .5f * (y0 + y1) }, { 4.995f, y0 } });
    }
    // The filler flap, on the right hand side.
    both = false;
    const float zf = s.info.axleR - .12f, yf = std::max(s.info.wheel + R + .06f, along(s.top, zf) - .17f), u0 = L.uz(zf + .075f), u1 = L.uz(zf - .075f);
    if (yf + .07f < along(s.top, zf)) seam({ { u0, yf }, { u1, yf }, { u1, yf + .13f }, { u0, yf + .13f }, { u0, yf } }, .005f);
    both = true;
}

// ================================ fittings ===================================
void Build::fittings() {
    const Loop& L = s.tub;
    if (lod == 2) return;
    const Vec3 metal = s.chromed ? ink::chrome : s.trimCol;
    SimpleMeshData& shiny = s.chromed ? m.gloss : m.trim;
    // Mirrors: a pod on a short arm, open at the back where the glass is.
    if (!s.win.empty()) {
        const float z = s.mirrorZ != 0 ? s.mirrorZ : s.win.front().base - .10f;
        const bool tall = s.info.sort == NyCarSort::Van || s.info.sort == NyCarSort::Lorry;
        const float y = topY(L.side(z), z) + (tall ? .20f : .085f), x = L.side(z) + (s.chromed ? .045f : .075f), h = tall ? .15f : s.chromed ? .048f : .062f, w = tall ? .085f : s.chromed ? .052f : .095f;
        const Vec3 c(x, y, z);
        if (lod) box(shiny, c, Vec3(w, h, .05f), metal);
        else {
            SimpleMeshData& shell = s.chromed ? m.gloss : tall || s.trimCol.x < .1f ? m.trim : m.paint;
            const Vec3 col = s.chromed ? ink::chrome : s.trimCol.x < .1f ? s.trimCol : ink::body;
            auto rim = [&](int i, float k, float dz) { const float a = TWO_PI * ((float)i + .5f) / 8.0f; return c + Vec3(w * k * std::cos(a) * 1.12f, h * k * std::sin(a) * 1.12f, dz); };
            for (int i = 0; i < 8; ++i) {
                const Vec3 out = rim(i, 1, 0) + rim(i + 1, 1, 0) - c * 2;
                quad(shell, out, rim(i, 1, -.045f), rim(i + 1, 1, -.045f), rim(i + 1, .92f, .010f), rim(i, .92f, .010f), col);
                quad(shell, out + Vec3(0, 0, .15f), rim(i, .92f, .010f), rim(i + 1, .92f, .010f), rim(i + 1, .5f, .055f), rim(i, .5f, .055f), col);
                tri(shell, Vec3(0, 0, 1), rim(i, .5f, .055f), rim(i + 1, .5f, .055f), c + Vec3(0, 0, .062f), col);
                tri(m.gloss, Vec3(0, 0, -1), rim(i, 1, -.044f), rim(i + 1, 1, -.044f), c - Vec3(0, 0, .044f), ink::lamp * .55f);
            }
            rod(shiny, Vec3(L.side(z) - s.lean - s.round, topY(L.side(z), z) + .01f, z), c - Vec3(w * .5f, h * .5f, 0), s.chromed ? .010f : .022f, metal, 5);
        }
    }
    // Handles, near the trailing edge of each door.
    const size_t doors = s.doors.size() > 1 ? s.doors.size() - 1 : 0;
    for (size_t i = 0; i < doors && !lod; ++i) {
        const float z = s.doors[i + 1] + (s.sliding && i ? (s.doors[i] - s.doors[i + 1]) - .22f : .06f), y = s.handle;
        if (s.flushHandles) { patch(m.trim, { L.uz(z + .16f), y - .011f }, { L.uz(z), y - .011f }, { L.uz(z), y + .011f }, { L.uz(z + .16f), y + .011f }, .003f, ink::gap); continue; }
        if (!s.chromed) patch(m.trim, { L.uz(z + .15f), y - .022f }, { L.uz(z), y - .022f }, { L.uz(z), y + .018f }, { L.uz(z + .15f), y + .018f }, .002f, ink::gap);
        const Vec3 a = flank(z + .15f, y, .022f), b = flank(z + .01f, y, .022f);
        rod(s.chromed ? m.gloss : s.trimCol.x < .1f ? m.trim : m.paint, a, b, .009f, s.chromed ? ink::chrome : s.trimCol.x < .1f ? s.trimCol : ink::body, 5);
        if (s.chromed) for (const Vec3& p : { a, b }) rod(m.gloss, p, p - Vec3(.03f, 0, 0), .007f, ink::chrome, 4);
    }
    // Mouldings.
    const float R = s.info.wheel + s.gapR + .02f;
    if (s.rubStrip > 0) {
        const float pieces[3][2] = { { L.zF(), s.info.axleF + R }, { s.info.axleF - R, s.info.axleR + R }, { s.info.axleR - R, L.zR() } };
        const bool over = s.rubStrip > s.info.wheel + R;
        SimpleMeshData& to = s.chromed ? m.gloss : m.trim;
        if (over) band(to, L.uz(L.zF()), L.uz(L.zR()), s.rubStrip, .014f, .010f, metal, 8);
        else for (const auto& p : pieces) if (p[0] - p[1] > .12f) band(to, L.uz(p[0]), L.uz(p[1]), s.rubStrip, s.chromed ? .012f : .022f, .012f, metal, p == pieces[1] ? 6 : 2);
    }
    if (s.woody) {                                       // panels between ash rails, over the wheels and down between them
        const int k = lod ? 8 : 16;
        auto foot = [&](float z) {
            float y = along(s.low, z) + .16f;
            for (float axle : { s.info.axleF, s.info.axleR }) if (std::fabs(z - axle) < R + .03f) y = std::max(y, s.info.wheel + std::sqrt(std::max(sq(R + .03f) - sq(z - axle), 0.0f)));
            return y;
        };
        for (int i = 0; i < k; ++i) {
            const float a = lerpf(L.zF() - .06f, L.zR(), (float)i / (float)k), b = lerpf(L.zF() - .06f, L.zR(), (float)(i + 1) / (float)k);
            const float ta = along(s.top, a) - .085f, tb = along(s.top, b) - .085f, fa = foot(a), fb = foot(b);
            patch(m.trim, { L.uz(a), fa }, { L.uz(b), fb }, { L.uz(b), tb }, { L.uz(a), ta }, .005f, ink::wood * (i & 1 ? 1.0f : .9f));
            if (lod) continue;
            patch(m.trim, { L.uz(a), ta }, { L.uz(b), tb }, { L.uz(b), tb + .022f }, { L.uz(a), ta + .022f }, .010f, ink::tan);
            patch(m.trim, { L.uz(a), fa - .022f }, { L.uz(b), fb - .022f }, { L.uz(b), fb }, { L.uz(a), fa }, .010f, ink::tan);
        }
    }
    if (s.skirt) {                                       // a cover over the upper half of the rear wheel
        const float r = s.info.wheel + s.gapR, hub = s.info.wheel, z0 = s.info.axleR;
        for (int i = 0; i < 8; ++i) {
            const float a = z0 + r * std::cos(PI * (float)i / 8.0f), b = z0 + r * std::cos(PI * (float)(i + 1) / 8.0f);
            const float ya = hub + r * std::sin(PI * (float)i / 8.0f), yb = hub + r * std::sin(PI * (float)(i + 1) / 8.0f), low = hub - .02f;
            quad(m.paint, Vec3(1, 0, 0), flank(a, low, -.006f), flank(b, low, -.006f), flank(b, std::max(yb, low), -.004f), flank(a, std::max(ya, low), -.004f), ink::body);
        }
    }
    if (s.spoiler) {
        const float zs = L.zR() - .02f, x = L.side(zs) * .80f, y = topY(0, zs);
        if (s.info.sort == NyCarSort::Small) {           // a lip over the rear window
            for (int i = 0; i < 3; ++i) {
                const float u0 = 4 + (float)i / 3.0f, u1 = 4 + (float)(i + 1) / 3.0f;
                const Vec3 a = house(u0, u0, 1.4f), b = house(u1, u1, 1.4f), out(0, -.025f, -.12f), d(0, -.03f, .02f);
                quad(m.paint, Vec3(0, 1, 0), a, b, b + out, a + out, ink::body);
                quad(m.paint, Vec3(0, -.2f, -1), a + out, b + out, b + out + d, a + out + d, ink::body);
                quad(m.trim, Vec3(0, -1, 0), a + out + d, b + out + d, b + d, a + d, ink::plastic);
            }
        } else {
            box(m.paint, Vec3(.5f * x, y + .085f, zs - .05f), Vec3(.5f * x, .016f, .10f), ink::body, .10f);
            box(m.paint, Vec3(x * .80f, y + .035f, zs - .04f), Vec3(.014f, .05f, .06f), ink::body);
        }
    }
    if (lod) return;
    if (s.exhausts) for (float x : { .42f, .50f }) {
        const float z = L.rear + .03f, y = along(s.low, L.rear) + .015f;
        ringOf(m.gloss, Vec3(x * L.half * 1.1f, y, z), Vec3(0, 0, -1), .022f, .034f, .14f, ink::chrome, 9);
        disc(m.trim, Vec3(x * L.half * 1.1f, y, z + .004f), Vec3(0, 0, -1), .024f, 0, ink::dark, 9);
    }
    both = false;
    if (!s.exhausts && s.info.sort != NyCarSort::Lorry && s.rim != Rim::Turbine) {
        const float z = L.rear + .05f, y = along(s.low, L.rear) - .005f;
        ringOf(m.trim, Vec3(-.5f * L.half, y, z), Vec3(0, 0, -1), .016f, .024f, .18f, ink::iron * .6f, 7);
        disc(m.trim, Vec3(-.5f * L.half, y, z + .003f), Vec3(0, 0, -1), .018f, 0, ink::dark, 7);
    }
    // Wipers lie side by side, both leaning the way the driver looks.
    auto glass = [&](float x, float f, float lift) {
        const float xs = base.side(base.zF()) - base.cfx, u = std::min(std::fabs(x) / xs, .98f);
        Vec3 p = house(u, u, f, lift);
        p.x = x < 0 ? -p.x : p.x;
        return p;
    };
    const float reach = base.side(base.zF());
    for (float x : { -.60f, .06f }) {
        const Vec3 pivot = glass(x * reach, .02f, .015f), a = glass((x + .04f) * reach, s.glass0 + .03f, .012f), b = glass((x + .70f) * reach, s.glass0 + .11f, .012f), mid = (a + b) * .5f;
        rod(m.trim, pivot, mid + Vec3(0, .01f, .012f), .006f, ink::plastic, 3);
        rod(m.trim, a, mid, .007f, ink::rubber, 3);
        rod(m.trim, mid, b, .007f, ink::rubber, 3);
    }
    m.ticketAt = glass(.30f * reach, s.glass0 + .30f, .016f);
    m.ticketUp = normalizeSafe(glass(.30f * reach, s.glass0 + .5f, .016f) - m.ticketAt, Vec3(0, 1, 0));
    if (s.aerial) {
        const float z = base.zF() + .10f, x = L.side(z) * .86f;
        if (s.info.year < 1998 && L.zF() - base.zF() > .25f) rod(m.gloss, lid(x, z), lid(x, z) + Vec3(.02f, .78f, -.10f), .0035f, ink::chrome * .8f, 3);
        else if (s.hat == Hat::Steel) {                  // a fin on the roof
            const Vec3 at(0, roofY - .012f, s.z2 + .34f);
            for (float e : { -1.0f, 1.0f }) quad(m.trim, Vec3(e, .5f, 0), at + Vec3(e * .022f, 0, .07f), at + Vec3(0, .055f, -.05f), at + Vec3(0, .05f, -.07f), at + Vec3(e * .022f, 0, -.07f), ink::plastic);
        }
    }
    both = true;
    if (s.info.year > 1968 && s.info.sort != NyCarSort::Sports)          // side markers
        for (float e : { 1.0f, -1.0f }) {
            const float z = e > 0 ? L.zF() - .05f : L.zR() + .04f, y = s.bumpY + s.bumpH + .10f;
            patch(m.gloss, { L.uz(z + .035f), y }, { L.uz(z - .035f), y }, { L.uz(z - .035f), y + .022f }, { L.uz(z + .035f), y + .022f }, .006f, e > 0 ? ink::amber : ink::red);
        }
}

// ============================ plates and names ===============================
void Build::plates() {
    if (lod == 2) return;
    // Three letters, four figures, nobody's.
    uint32_t r = 2654435761u * ((uint32_t)m.id * 7 + (uint32_t)m.look + 11);
    auto roll = [&](int k) { r = r * 1664525u + 1013904223u; return (int)((r >> 16) % (uint32_t)k); };
    static const char abc[] = "ABCDEFGHJKLMNPRSTUVWXYZ";
    char text[12];
    const int a = roll(23), b2 = roll(23), c = roll(23), num = roll(10000);
    std::snprintf(text, sizeof text, "%c%c%c %04d", abc[a], abc[b2], abc[c], num);
    const bool old = s.info.year < 1975, cab = s.info.sort == NyCarSort::Cab, trade = s.info.sort == NyCarSort::Lorry || s.info.sort == NyCarSort::Van;
    const Vec3 ground = cab ? Vec3(.62f, .60f, .52f) : old ? Vec3(.55f, .30f, .03f) : trade ? Vec3(.60f, .60f, .58f) : Vec3(.62f, .62f, .60f), type = old && !cab ? ink::plastic : Vec3(.035f, .06f, .20f);
    both = false;
    const float out = s.bumper == Bumper::Big ? .135f : s.bumper == Bumper::Body ? .012f : .065f;
    for (bool rear : { true, false }) {
        const float y = rear ? s.bumpY + s.bumpH + .115f : s.bumpY + (s.bumper == Bumper::Body ? .005f : -.01f);
        const float e = rear ? -1.0f : 1.0f, w = .152f, h = .076f;
        Vec3 p = face(0, y, rear), lo = face(0, y - h, rear), hi = face(0, y + h, rear);
        p.z = rear ? std::min(p.z, std::min(lo.z, hi.z)) - .012f : std::max(p.z, std::max(lo.z, hi.z)) + out;
        if (rear && s.chassis != 0) p = Vec3(0, .74f, s.chassis - .045f);
        const Vec3 n0(0, 0, e), X(-e, 0, 0), Y(0, 1, 0);                  // X: to the reader's right
        auto sheet = [&](float hw, float y0, float y1, float lift, const Vec3& col) {
            quad(m.trim, n0, p + n0 * lift - X * hw + Y * y0, p + n0 * lift + X * hw + Y * y0, p + n0 * lift + X * hw + Y * y1, p + n0 * lift - X * hw + Y * y1, col);
        };
        if (lod) { sheet(w, -h, h, 0, ground * .9f); continue; }
        sheet(w + .008f, -h - .008f, h + .008f, 0, s.chromed ? ink::chrome * .6f : ink::plastic);
        sheet(w, -h, h, .003f, ground);
        sheet(w, h - .022f, h - .004f, .005f, type);
        letters(text, p + n0 * .006f - Y * .012f, X, Y, .048f, type);
        if (rear) for (float k : { -1.0f, 1.0f }) box(m.gloss, p + n0 * .01f + X * (k * .06f) + Y * (h + .018f), Vec3(.012f, .008f, .01f), ink::lamp * .7f);
    }
    if (!lod && s.info.sort != NyCarSort::Lorry) {       // what it is called, low on the right of the tail
        char name[24];
        int n1 = 0;
        for (const char* q = s.info.name; *q && n1 < 20; ++q) name[n1++] = *q;
        name[n1] = 0;
        const float y = s.bumpY + s.bumpH + .30f < edgeY(5) - .06f ? s.bumpY + s.bumpH + .26f : s.bumpY + s.bumpH + .03f, x = .36f * s.tub.half;
        const Vec3 p0 = face(x, y - .02f, true, .008f), p1 = face(x, y + .02f, true, .008f);
        letters(name, (p0 + p1) * .5f - Vec3(0, 0, .006f), Vec3(1, 0, 0), normalizeSafe(p1 - p0, Vec3(0, 1, 0)), .036f, ink::chrome);
    }
    both = true;
}

// ================================== wear =====================================
void Build::wear() {
    if (!m.look || lod == 2) return;
    const Loop& L = s.tub;
    uint32_t r = 0x9E37u + 7919u * (uint32_t)m.id;
    auto roll = [&] { r = r * 1664525u + 1013904223u; return (float)(r >> 16) / 65536.0f; };
    auto dice = [&](int k) { return std::min((int)(roll() * (float)k), k - 1); };
    const NyCarSort sort = s.info.sort;
    both = false;
    // One door from a breaker's yard, on one side only.
    if (s.doors.size() > 2 && !s.woody && dice(3) == 0) {
        const float z0 = s.doors[1] - .012f, z1 = s.doors[2] + .012f, R = s.info.wheel + s.gapR + .03f;
        const int steps = lod ? 2 : 6;
        auto low = [&](float z) {
            const float d = std::fabs(z - s.info.axleR), y = along(s.low, z) + .065f;
            return d < R ? std::max(y, s.info.wheel + std::sqrt(R * R - d * d)) : y;
        };
        for (int i = 0; i < steps; ++i) {
            const float a = lerpf(z0, z1, (float)i / (float)steps), b = lerpf(z0, z1, (float)(i + 1) / (float)steps);
            patch(m.trim, { L.uz(a), low(a) }, { L.uz(b), low(b) }, { L.uz(b), along(s.top, b) - .02f }, { L.uz(a), along(s.top, a) - .02f }, .0018f, ink::primer);
        }
    }
    if (!lod) {                                          // stickers: one on the bumper, one on the tail
        static const char* const words[6] = { "I BRAKE FOR PIGEONS", "KINGS FERRY", "MY OTHER CAR IS A BUS", "WZNY 91.7", "LOCAL 88", "HARBOR BATHS" };
        static const Vec3 grounds[4] = { Vec3(.60f, .58f, .50f), Vec3(.05f, .16f, .34f), Vec3(.50f, .08f, .05f), Vec3(.60f, .44f, .06f) };
        for (int i = 0; i < 2; ++i) {
            const char* w = words[dice(6)];
            const Vec3 g = grounds[dice(4)], type = g.x + g.y > .9f ? ink::plastic : ink::white;
            const float x = (i ? .30f : -.45f) * L.half, y = i ? s.bumpY + s.bumpH + .21f : s.bumpY + s.bumpH + .055f, half = i ? .055f : .15f;
            Vec3 p = face(std::fabs(x), y, true, .006f), q = face(std::fabs(x), y + .03f, true, .006f);
            p.x = x; q.x = x;
            const Vec3 up = normalizeSafe(q - p, Vec3(0, 1, 0)), X(1, 0, 0);
            quad(m.trim, Vec3(0, 0, -1), p - X * half - up * .026f, p + X * half - up * .026f, p + X * half + up * .026f, p - X * half + up * .026f, g);
            if (i == 0) letters(w, p - Vec3(0, 0, .002f), X, up, std::min(.030f, 2 * half / (.82f * (float)std::char_traits<char>::length(w))), type);
            else disc(m.trim, p - Vec3(0, 0, .002f), Vec3(0, 0, -1), .020f, 0, type, 8);
        }
    }
    both = true;
    // Something on the roof.
    if (s.hat == Hat::Steel && s.roofCol.x < 0 && (sort == NyCarSort::Estate || sort == NyCarSort::Tall || sort == NyCarSort::Small || (sort == NyCarSort::Van && dice(2)))) {
        const float front = s.z1 - .22f, back = s.z2 + .22f, x = s.roofHalf * .80f, y = roofY + .075f;
        for (float z : { front, back }) {
            rod(m.trim, Vec3(0, y, z), Vec3(x, y, z), .015f, ink::iron, lod ? 3 : 5);
            box(m.trim, Vec3(x, y - .055f, z), Vec3(.02f, .055f, .035f), ink::plastic);
        }
        const int load = sort == NyCarSort::Van ? 2 : dice(3);
        const float zm = .5f * (front + back), hz = std::min(.5f * (front - back) + .16f, 1.05f);
        both = false;
        if (load == 0) {                                 // a box for skis, whatever is in it now
            for (int i = 0; i < 4; ++i) {
                static const float yy[5] = { .02f, .10f, .24f, .32f, .33f }, xx[5] = { .24f, .29f, .27f, .17f, 0 };
                for (float e : { -1.0f, 1.0f }) quad(m.trim, Vec3(e, i > 1 ? 1.5f : 0, 0), Vec3(.12f + e * xx[i], y + yy[i], zm - hz), Vec3(.12f + e * xx[i], y + yy[i], zm + hz), Vec3(.12f + e * xx[i + 1], y + yy[i + 1], zm + hz * .92f), Vec3(.12f + e * xx[i + 1], y + yy[i + 1], zm - hz * .96f), ink::plastic * 1.3f);
                for (float d : { -1.0f, 1.0f }) quad(m.trim, Vec3(0, 0, d), Vec3(.12f - xx[i], y + yy[i], zm + d * hz * (i ? .96f : 1)), Vec3(.12f + xx[i], y + yy[i], zm + d * hz * (i ? .96f : 1)), Vec3(.12f + xx[i + 1], y + yy[i + 1], zm + d * hz * .94f), Vec3(.12f - xx[i + 1], y + yy[i + 1], zm + d * hz * .94f), ink::plastic * 1.3f);
            }
        } else if (load == 1) {                          // somebody is moving: a mattress, a chair on its back, a trunk
            box(m.trim, Vec3(0, y + .10f, zm), Vec3(s.roofHalf * .82f, .085f, hz * .92f), Vec3(.50f, .48f, .44f), .02f);
            box(m.trim, Vec3(-.12f, y + .31f, zm + .25f), Vec3(.27f, .11f, .19f), Vec3(.22f, .11f, .05f));
            if (!lod) for (float e : { -.25f, .25f }) rod(m.trim, Vec3(.18f + .4f * e, y + .19f, zm - .35f), Vec3(.18f + .4f * e, y + .55f, zm - .45f), .014f, ink::wood * 1.6f, 4);
            box(m.trim, Vec3(.18f, y + .22f, zm - .30f), Vec3(.18f, .02f, .18f), ink::wood * 1.4f);
            for (float d : { -.45f, .1f }) box(m.trim, Vec3(0, y + .19f, zm + d), Vec3(s.roofHalf * .83f, .006f, .014f), Vec3(.60f, .20f, .03f));
        } else {                                         // ladders and a pipe
            for (float lx : { -.38f, -.02f }) for (float e : { 0.0f, .30f }) rod(m.trim, Vec3(lx + e, y + .04f, zm - hz * 1.15f), Vec3(lx + e, y + .04f, zm + hz * 1.15f), .017f, Vec3(.46f, .47f, .48f), 4);
            if (!lod) for (int i = 0; i < 6; ++i) rod(m.trim, Vec3(-.38f, y + .04f, zm - hz + hz * .4f * (float)i), Vec3(.28f, y + .04f, zm - hz + hz * .4f * (float)i), .010f, Vec3(.46f, .47f, .48f), 3);
            rod(m.trim, Vec3(.45f, y + .05f, zm - hz), Vec3(.45f, y + .05f, zm + hz), .045f, Vec3(.50f, .25f, .06f), 7);
        }
        both = true;
    }
}

// ================================= finish ====================================
void Build::finish() {
    uint32_t r = 0x51ED27u + 104729u * (uint32_t)m.id;
    auto roll = [&] { r = r * 1664525u + 1013904223u; return (float)(r >> 16) / 65536.0f; };
    const Loop& L = s.tub;
    // Dents: a round place pushed in, all the layers of it together.
    struct Dent { Vec3 at, in; float r; };
    std::vector<Dent> dents;
    if (m.look && lod < 2) {
        const Vec3 a = flank(lerpf(s.info.axleR, L.zR(), .2f), .62f), b = flank(.1f, .55f), c = face(L.half * .72f, s.bumpY - .03f, false), d = face(L.half * .55f, s.bumpY + .22f, true);
        const float side = roll() < .5f ? -1.0f : 1.0f;
        dents.push_back({ Vec3(a.x * side, a.y, a.z), Vec3(-.040f * side, 0, 0), .26f });
        dents.push_back({ Vec3(-b.x * side, b.y, b.z + .5f * roll()), Vec3(.030f * side, 0, 0), .30f });
        dents.push_back({ Vec3(c.x * side, c.y, c.z), Vec3(-.02f * side, .008f, -.050f), .21f });
        if (roll() < .6f) dents.push_back({ Vec3(-d.x * side, d.y, d.z), Vec3(0, .008f, .04f), .22f });
    }
    std::vector<SimpleMeshData*> all{ &m.paint, &m.trim, &m.gloss };
    for (SimpleMeshData& l : m.lit) all.push_back(&l);
    SimpleMeshData& left = m.lit[(int)NyCarLamp::TurnLeft] = m.lit[(int)NyCarLamp::TurnRight];
    for (SimpleVertex& v : left.verts) v.pos.x = -v.pos.x;
    for (size_t i = 0; i + 2 < left.idx.size(); i += 3) std::swap(left.idx[i + 1], left.idx[i + 2]);
    for (SimpleMeshData* mesh : all)
        for (SimpleVertex& v : mesh->verts) {
            Vec3 move;
            for (const Dent& d : dents) { const float k = 1 - lengthSq(v.pos - d.at) / (d.r * d.r); if (k > 0) move += d.in * (k * k); }
            v.pos += move;
        }
    // The road's dirt: over the sills, behind the wheels, up the tail. And rust where the paint was hit.
    const float much = m.look ? .85f : .30f;
    for (SimpleVertex& v : m.paint.verts) {
        const float speck = .5f + .5f * std::sin(v.pos.z * 5.3f + 1.7f * (float)m.id) * std::sin(v.pos.y * 9.1f + v.pos.z * 2.1f);
        float d = smoothstep01((.66f - v.pos.y) / .46f) * (.65f + .35f * speck);
        if (v.pos.z < L.rear + .12f) d = std::max(d, .45f * smoothstep01((1.1f - v.pos.y) / .7f));
        d *= much;
        v.col = v.col * lerp(Vec3(1, 1, 1), Vec3(.50f, .44f, .36f), d);
        for (const Dent& q : dents) {
            const float k = 1 - length(v.pos - q.at) / (q.r * .55f);
            if (k > 0 && q.at.z < 0) v.col = lerp(v.col, Vec3(.42f, .20f, .10f), .8f * k);
        }
    }
    smooth(m.paint, .62f);
    smooth(m.trim, .5f);
    smooth(m.gloss, .55f);
    if (lod == 2) smooth(m.wheels, .5f);
    for (SimpleMeshData& p : m.pane) smooth(p, .8f);
    for (SimpleMeshData& p : m.shard) smooth(p, .3f);
    for (SimpleMeshData& p : m.lit) smooth(p, .6f);
}

} // namespace nycars

// ================================ the models =================================
size_t NyCarModel::tris() const {
    size_t k = paint.idx.size() + trim.idx.size() + gloss.idx.size() + wheels.idx.size();
    for (const SimpleMeshData& p : pane) k += p.idx.size();
    return k / 3;
}

static const NyCarInfo& (*g_info)(NyCarId) = nullptr;
static NyCarModel (*g_make)(NyCarId, int, int) = nullptr;
void setNyCars(const NyCarInfo& (*info)(NyCarId), NyCarModel (*make)(NyCarId, int, int)) { g_info = info; g_make = make; }
bool nyCarsTheirOwn() { return g_make == nullptr; }

NyCarModel makeNyCar(NyCarId id, int lod, int look) {
    using namespace nycars;
    if (g_make) return g_make(id, lod, look);
    NyCarModel m;
    m.id = id; m.lod = lod; m.look = look;
    const Shape s = nyCarShape(id);
    Build b(s, m);
    b.body();
    b.cabin();
    b.wheels();
    b.inside();
    b.lamps();
    b.front();
    b.seams();
    b.fittings();
    b.plates();
    if (s.extra) s.extra(b);
    b.wear();
    b.finish();
    return m;
}

const NyCarInfo& nyCarInfo(NyCarId id) {
    if (g_info) return g_info(id);
    static const std::vector<NyCarInfo> all = [] {
        std::vector<NyCarInfo> v;
        for (int i = 0; i < kNyCars; ++i) {
            const nycars::Shape s = nycars::nyCarShape((NyCarId)i);
            NyCarInfo f = s.info;
            f.belt = nycars::along(s.top, .5f * (s.z0 + s.z3));
            if ((NyCarId)i == NyCarId::Spare) f.common = 0;                       // a place for one more of the game's own
            f.cabF = lerpf(s.z0, s.z1, .5f);
            f.cabR = (NyCarId)i == NyCarId::Stevedore ? -.5f * f.len : lerpf(s.z3, s.z2, .4f);
            v.push_back(f);
        }
        return v;
    }();
    return all[(size_t)id];
}

void appendNyCar(SimpleMeshData& to, const NyCarModel& m, const Mat4& at, const Vec3& paint) {
    const Vec3 o = transformPoint(at, Vec3());
    auto one = [&](const SimpleMeshData& from, const Vec3& tint) {
        const uint32_t base = (uint32_t)to.verts.size();
        for (SimpleVertex v : from.verts) {
            v.pos = transformPoint(at, v.pos);
            v.nrm = transformPoint(at, v.nrm) - o;
            const Vec3 t = transformPoint(at, Vec3((float)v.tan[0], (float)v.tan[1], (float)v.tan[2])) - o;
            v.tan[0] = (int8_t)t.x; v.tan[1] = (int8_t)t.y; v.tan[2] = (int8_t)t.z;
            v.col = v.col * tint;
            to.verts.push_back(v);
        }
        for (uint32_t i : from.idx) to.idx.push_back(base + i);
    };
    one(m.paint, paint);
    for (const SimpleMeshData* p : { &m.trim, &m.gloss, &m.wheels }) one(*p, Vec3(1, 1, 1));
}

} // namespace pm
