// NyCarsInside.cpp - what is seen through the glass: seats, a dashboard with its dials,
// a wheel to steer by, the door linings, and the shelf or the boxes behind.
#include "NyCarsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nycars {

void Build::inside() {
    if (!n.inside) {
        if (s.hat != Hat::Folded) return;                // an open car from across the street: a dark hole with seats in it
        const float za = base.zF(), zb = s.z3, xa = base.side(za) - .02f, xb = base.side(clampf(zb, base.zR(), za)) - .02f, y = topY(0, 0) - .10f;
        quad(m.trim, Vec3(0, 1, 0), Vec3(0, y, za), Vec3(xa, y, za), Vec3(xb, y, zb), Vec3(0, y, zb), ink::dark * 1.6f);
        box(m.trim, Vec3(.5f * xb, topY(0, zb) + .02f, zb + .06f), Vec3(.5f * xb, .06f, .12f), ink::canvas);
        for (float z : s.rows) if (lod == 1 || z == s.rows[0]) box(m.trim, Vec3(.5f * xb, y + .10f, z - .30f), Vec3(.42f * xb, .15f, .07f), s.seatCol, .2f);
        return;
    }
    const float zf = base.zF() - .02f, zr = s.hat == Hat::Folded ? s.z3 : base.zR() + .02f;
    const float screenFoot = topY(0, s.z0) - .03f, dash = s.dashY > 0 ? s.dashY : screenFoot;
    const Vec3 dark(.05f, .05f, .053f), carpet(.035f, .034f, .034f), up(0, 1, 0);
    // The tub: linings from the ledge to the floor, a bulkhead at each end.
    // Beside a wheel the car is no wider than the box the wheel turns in.
    auto well = [&](float a, float b, float x) {
        const float R = s.info.wheel + s.gapR;
        for (float axle : { s.info.axleF, s.info.axleR }) if (std::max(a, b) > axle - R && std::min(a, b) < axle + R) x = std::min(x, s.info.track - s.tread - .012f);
        return x;
    };
    const int steps = 6;
    for (int i = 0; i < steps; ++i) {
        const float za = lerpf(zf, zr, (float)i / (float)steps), zb = lerpf(zf, zr, (float)(i + 1) / (float)steps);
        const float xa = base.side(za) - .014f, xb = base.side(zb) - .014f, ya = topY(xa, za) + .004f, yb = topY(xb, zb) + .004f;
        const float la = well(za, zb, xa - .07f), lb = well(za, zb, xb - .07f);
        const float armA = lerpf(s.floorY, ya, .72f), armB = lerpf(s.floorY, yb, .72f);
        quad(m.trim, Vec3(-1, 0, 0), Vec3(xa, ya, za), Vec3(xb, yb, zb), Vec3(xb - .02f, armB, zb), Vec3(xa - .02f, armA, za), s.seatCol * .55f);
        quad(m.trim, up, Vec3(xa - .02f, armA, za), Vec3(xb - .02f, armB, zb), Vec3(lb, armB - .01f, zb), Vec3(la, armA - .01f, za), dark);
        quad(m.trim, Vec3(-1, 0, 0), Vec3(la, armA - .01f, za), Vec3(lb, armB - .01f, zb), Vec3(lb, s.floorY, zb), Vec3(la, s.floorY, za), s.seatCol * .45f);
        quad(m.trim, up, Vec3(la, s.floorY, za), Vec3(lb, s.floorY, zb), Vec3(0, s.floorY, zb), Vec3(0, s.floorY, za), carpet);
    }
    const float xf = base.side(zf) - .02f, xr = base.side(zr) - .02f;
    quad(m.trim, Vec3(0, 0, -1), Vec3(0, s.floorY, zf), Vec3(xf, s.floorY, zf), Vec3(xf, dash, zf), Vec3(0, dash, zf), carpet);
    quad(m.trim, Vec3(0, 0, 1), Vec3(0, s.floorY, zr), Vec3(xr, s.floorY, zr), Vec3(xr, topY(xr, zr), zr), Vec3(0, topY(0, zr), zr), carpet);
    // The dashboard: a shelf under the glass, a brow, a face that leans away.
    const float brow = std::min(zf - .16f, s.z1 + .55f), knee = brow + .07f;
    const float yd = dash - .015f;
    quad(m.trim, up, Vec3(0, screenFoot + .01f, s.z0 - .02f), Vec3(xf, screenFoot - .02f, zf), Vec3(xf, yd, brow), Vec3(0, yd, brow), dark);
    quad(m.trim, Vec3(0, 0, -1), Vec3(0, yd, brow), Vec3(xf, yd, brow), Vec3(xf, yd - .16f, knee), Vec3(0, yd - .16f, knee), s.chromed ? s.seatCol * .8f : dark * 1.5f);
    quad(m.trim, Vec3(0, -.3f, -1), Vec3(0, yd - .16f, knee), Vec3(xf, yd - .16f, knee), Vec3(xf, yd - .28f, knee + .12f), Vec3(0, yd - .28f, knee + .12f), dark);
    if (s.chromed) box(m.gloss, Vec3(.5f * xf, yd - .10f, .5f * (brow + knee) - .012f), Vec3(.46f * xf, .008f, .008f), ink::chrome);

    // Seats. A bench goes right across; a pair of buckets has a gap for the lever.
    for (size_t row = 0; row < s.rows.size(); ++row) {
        const float z = std::max(s.rows[row], zr + .52f), half = well(z - .40f, z + .24f, base.side(clampf(z, zr, zf)) - .11f);
        const bool bench = row > 0 || s.frontBench;
        // Under a low roof one sits low: hips, a back and a head have to go in between.
        const float over = z - .37f < s.z2 ? lerpf(topY(0, s.z3), roofY, saturate((z - .37f - s.z3) / std::max(s.z2 - s.z3, .05f))) : roofY;
        const float low = s.hat == Hat::Folded ? 9.0f : over - .055f - .10f - (row ? .76f : .82f);
        const float cushion = std::max(std::min({ topY(0, z) - .36f, s.floorY + .30f, low }), s.floorY + .10f), w = bench ? .5f * half : .245f, x = bench ? .5f * half : half - w;
        // No taller than the glass it stands in front of leaves room for.
        const float zb = z - .42f, slope = zb < s.z2 ? lerpf(topY(0, s.z3), roofY - .10f, saturate((zb - s.z3) / std::max(s.z2 - s.z3, .05f))) : roofY - .12f;
        float back = s.hat == Hat::Folded ? .24f : clampf(.5f * (slope - cushion - (s.chromed ? .05f : .16f)), .16f, .30f);
        // Nor so tall that its corner comes out through the pillar behind it.
        auto clear = [&](float top) {
            const float f = saturate((top - topY(0, s.z3)) / (roofY - topY(0, s.z3)));
            return z - .36f - .1f * f > lerpf(base.zR(), roof.zR(), f) && x + w < lerpf(base.side(clampf(zb, zr, zf)), roof.half, f) - .07f;
        };
        if (s.hat != Hat::Folded) while (back > .16f && !clear(cushion + 2 * back)) back -= .02f;
        const bool rest = !s.chromed && (s.hat == Hat::Folded || clear(cushion + 2 * back + .10f));
        if (row == 0) m.seat = Vec3(-(bench ? half * .62f : x), cushion + .10f, z - .10f);
        box(m.trim, Vec3(x, cushion - .06f, z), Vec3(w, .075f, .24f), s.seatCol, .08f);
        box(m.trim, Vec3(x, cushion + back - .03f, z - .28f - (bench && row ? .02f : 0.05f)), Vec3(w * .97f, back, .065f), s.seatCol, .24f);
        if (rest)                                  // head rests came in the seventies
            for (float hx : { bench ? half * .62f : x }) box(m.trim, Vec3(hx, cushion + 2 * back + .03f, z - .42f), Vec3(.12f, .075f, .045f), s.seatCol * .9f, .16f);
        if (bench && !s.chromed) continue;
        box(m.trim, Vec3(x, cushion - .16f, z), Vec3(w * .85f, .05f, .20f), dark);
    }
    // One side only: the wheel, the column, the dials, the glove box, the mirror.
    both = false;
    const float wx = -std::min(.37f, base.side(s.rows[0]) - .11f - .24f), tilt = s.z0 - s.z1 < .45f ? .75f : .40f;
    // Where arms get to it, however far the glass runs forward: the column is as long as that takes.
    const float reachZ = std::min(brow - .10f, m.seat.z + .50f), column = .20f + (brow - .10f - reachZ);
    const Vec3 hub(wx, yd - .02f, reachZ), axis = normalize(Vec3(0, std::sin(tilt), -std::cos(tilt)));
    m.rim = hub;
    m.seat.x = wx;
    const Vec3 ux(1, 0, 0), uy = cross(axis, ux);
    const float r = s.chromed ? .205f : .18f;
    m.rimAxis = axis; m.rimR = r;
    const Vec3 wheelCol = s.chromed ? s.seatCol * .5f : dark;
    for (int i = 0; i < 14; ++i) {
        const float a = TWO_PI * (float)i / 14.0f, c = TWO_PI * (float)(i + 1) / 14.0f;
        const Vec3 p = ux * std::cos(a) + uy * std::sin(a), q = ux * std::cos(c) + uy * std::sin(c);
        const float t = .013f;
        quad(m.trim, axis, hub + p * (r - t), hub + q * (r - t), hub + q * (r + t), hub + p * (r + t), wheelCol);
        quad(m.trim, p + q, hub + p * (r + t), hub + q * (r + t), hub + q * r - axis * .02f, hub + p * r - axis * .02f, wheelCol);
        quad(m.trim, -(p + q), hub + p * (r - t), hub + q * (r - t), hub + q * r - axis * .02f, hub + p * r - axis * .02f, wheelCol);
    }
    for (float a : { 0.0f, PI, s.chromed ? PI : 1.5f * PI }) rod(m.trim, hub - axis * .02f, hub + (ux * std::cos(a) + uy * std::sin(a)) * r, .011f, wheelCol, 4);
    disc(m.trim, hub - axis * .005f, axis, .055f, .012f, wheelCol * 1.2f, 8);
    rod(m.trim, hub - axis * .02f, hub - axis * column, .03f, dark, 6);
    const Vec3 face = normalize(Vec3(0, .12f, -1));
    for (float dx : { -.065f, .065f }) {
        const Vec3 at(wx + dx, yd - .055f, brow + .008f);
        disc(m.gloss, at, face, .043f, 0, ink::dark * 1.5f, 10);
        ringOf(m.trim, at + face * .001f, face, .040f, .046f, 0, s.chromed ? ink::chrome : ink::grey, 10);
        rod(m.trim, at + face * .003f, at + face * .003f + Vec3(-.022f, .018f, 0), .0022f, Vec3(.62f, .10f, .02f), 3);
    }
    box(m.trim, Vec3(0, yd - .09f, brow + .02f), Vec3(.09f, .055f, .02f), ink::dark);                  // the radio
    if (!s.chromed) box(m.gloss, Vec3(0, yd - .075f, brow - .002f), Vec3(.075f, .030f, .003f), Vec3(.10f, .13f, .16f));
    if (!s.frontBench) {
        box(m.trim, Vec3(0, s.floorY + .12f, s.rows[0] + .05f), Vec3(.085f, .13f, .36f), dark * 1.3f);
        rod(m.trim, Vec3(0, s.floorY + .24f, s.rows[0] + .22f), Vec3(0, s.floorY + .40f, s.rows[0] + .18f), .012f, ink::plastic, 5);
        disc(m.trim, Vec3(0, s.floorY + .40f, s.rows[0] + .18f), Vec3(0, 1, 0), .024f, .02f, dark, 6);
    }
    const Vec3 mirror = house(0, 0, .86f, -.09f);
    box(m.trim, mirror, Vec3(.11f, .032f, .014f), dark);
    box(m.gloss, mirror - Vec3(0, 0, .016f), Vec3(.10f, .026f, .002f), ink::lamp * .6f);
    both = true;
    if (s.hat == Hat::Folded) {                          // the top, folded behind the seats
        const float z = s.z3 + .10f, y = topY(0, s.z3) + .035f, x = base.side(clampf(z, zr, zf)) - .04f;
        for (int i = 0; i < 3; ++i) box(m.trim, Vec3(.5f * x, y + .028f * (float)(i & 1), z + .10f - .10f * (float)i), Vec3(.5f * x, .045f, .062f), ink::canvas * (1.0f + .25f * (float)i), .1f);
        return;
    }
    // Behind the last row: a shelf under a sloping window, or an open load floor.
    const float after = s.rows.back() - .42f;
    if (after - .1f > zr && s.rearGlass) {
        const bool shelf = s.z2 - s.z3 > .30f;
        const float x0 = base.side(clampf(after, zr, zf)) - .05f, x1 = base.side(zr) - .05f, y0 = shelf ? topY(0, s.z3) - .04f : topY(0, s.z3) - .30f;
        quad(m.trim, up, Vec3(0, y0, after), Vec3(x0, y0, after), Vec3(x1, y0, zr), Vec3(0, y0, zr), dark * 1.2f);
        if (!shelf) quad(m.trim, Vec3(0, 0, 1), Vec3(0, y0, after), Vec3(x0, y0, after), Vec3(x0, s.floorY, after), Vec3(0, s.floorY, after), dark);
        both = false;
        if (m.look && shelf) {                           // a box of paper towels and a hat
            box(m.trim, Vec3(.28f, y0 + .05f, lerpf(after, zr, .5f)), Vec3(.12f, .05f, .06f), Vec3(.20f, .33f, .46f));
            disc(m.trim, Vec3(-.25f, y0 + .012f, lerpf(after, zr, .5f)), up, .14f, .10f, Vec3(.35f, .26f, .15f), 10);
        } else if (m.look) {                             // shopping, a crate, a folded rug
            box(m.trim, Vec3(.25f, y0 + .13f, lerpf(after, zr, .5f)), Vec3(.17f, .13f, .13f), Vec3(.38f, .27f, .15f));
            box(m.trim, Vec3(-.22f, y0 + .09f, lerpf(after, zr, .4f)), Vec3(.20f, .09f, .15f), Vec3(.08f, .19f, .30f));
            box(m.trim, Vec3(-.05f, y0 + .05f, lerpf(after, zr, .8f)), Vec3(.24f, .05f, .10f), Vec3(.34f, .07f, .05f));
        }
        both = true;
    }
}

} // namespace nycars
} // namespace pm
