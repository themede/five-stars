// The Vandermeer County Court House, 1919: a granite hexagon behind a Corinthian
// temple front, a low copper dome over its rotunda, and twenty-eight steps up from a
// square with Justice in the middle. Behind it a garden court and the Hall of Records
// under a slate mansard.
//
//   a: 0 square, 37 steps, 47.5 portico, 59 west wall, 84 middle, 109 east wall,
//      142 Hall of Records, 222
#include "NyLandmarksB.h"
#include "NyLandmarksBKit.h"
#include "NyLandmarksBPlan.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;

namespace {
const Vec3 kUp(0, 1, 0);
const Vec3 kGran(.55f, .53f, .49f), kGranDim(.46f, .44f, .41f), kSlates(.14f, .15f, .17f), kGold(.52f, .38f, .13f);

using namespace justice;

struct Court {
    Site& s;
    Mesh& stone;
    Mesh& metal;
    explicit Court(Site& site) : s(site), stone(site.big(NySkin::Stone)), metal(site.big(NySkin::Metal)) {}
    Mesh& fine(const Vec3& p) { return s.fineAt(p, NySkin::Stone); }

    std::vector<Vec3> hexagon(float apothem) const {
        std::vector<Vec3> p;
        const float r = apothem * 1.1547005f;
        for (int i = 0; i < 6; ++i) { const float a = PI * (-1.0f / 6.0f + (float)i / 3.0f); p.push_back(s.at(kMidA + std::cos(a) * r, std::sin(a) * r)); }
        return p;                                  // walked with the street on the right; edge 3 looks west
    }

    void sashes(const Face& f, const Open& o, float depth, int across, int up, bool lit) {
        infill(lit ? s.body.glow : metal, f, o, -depth, lit ? kLitRoom : kGlass, 5);
        Mesh& m = s.fineAt(f.at(o.u, o.spring), NySkin::Metal);
        for (int i = 1; i < across; ++i) { const float u = lerpf(o.u - o.w, o.u + o.w, (float)i / (float)across); panel(m, f, u - .035f, u + .035f, o.y0, o.spring, -depth + .05f, kBronze); }
        for (int i = 1; i <= up; ++i) { const float y = lerpf(o.y0, o.spring, (float)i / (float)(up + 1)); panel(m, f, o.u - o.w, o.u + o.w, y - .035f, y + .035f, -depth + .05f, kBronze); }
    }

    void steps() {
        const int n = 28;
        const float rise = kFloor / (float)n, tread = .38f, w = 15.0f;
        s.stairs(Face(s.at(kPorchA, 0), kWest), -w, w, n, rise, tread, kGranDim);
        const float foot = kPorchA - tread * (float)n;
        for (float q : { -1.0f, 1.0f }) {
            const float w0 = std::min(q * w, q * (w + 3.4f)), w1 = std::max(q * w, q * (w + 3.4f));
            float x0 = foot - .8f;
            for (int i = 0; i < 3; ++i) {              // the cheek walls go up in three blocks
                const float x1 = i == 2 ? kPorchA + 12.0f : x0 + 4.0f, h = 1.7f + 1.55f * (float)i;
                const std::vector<Vec3> r = rect(s.at(x0, w0), s.at(x1, w1));
                sweep(stone, r, true, 0, { { .14f, 0 }, { .14f, .4f }, { 0, .5f }, { 0, h - .4f }, { .12f, h - .28f }, { .12f, h }, { 0, h } }, kGran);
                lid(stone, r, h, kGran);
                s.solid(x0, x1, w0, w1, 0, h);
                x0 = x1;
            }
            // A bronze tripod lamp on the lowest block, a seated figure's plinth on the next.
            const Vec3 p = s.at(foot + 1.2f, q * (w + 1.7f), 1.7f);
            Mesh& m = s.midAt(p, NySkin::Metal);
            lathe(m, p, { { .8f, 0 }, { .8f, .2f }, { .35f, .35f }, { .2f, 1.0f }, { .26f, 1.2f }, { .16f, 1.4f }, { .14f, 3.0f }, { .5f, 3.4f }, { .5f, 3.5f } }, kBronze, 12);
            for (int k = 0; k < 3; ++k) { const float a = TWO_PI * (float)k / 3.0f; const Vec3 d(std::sin(a), 0, std::cos(a)); beam(m, p + d * .95f, p + d * .3f + kUp * 1.9f, .05f, kBronze); ball(m, p + d * .95f + kUp * .08f, Vec3(.12f, .1f, .12f), kBronze, 3, 6); }
            ball(s.mid.at(p).glow, p + kUp * 3.95f, Vec3(.48f, .48f, .48f), kLampWarm, 8, 12);
            s.light(p + kUp * 4.6f, 300, 20);
            const Vec3 e = s.at(foot + 5.3f, q * (w + 1.7f), 3.25f);
            box(stone, e + kUp * .5f, Vec3(1.0f, .5f, 1.0f), kGran);
            figure(fine(e), e + kUp * 1.0f, kWest, 3.2f, kGran, q > 0 ? Pose::Reading : Pose::Blessing);
        }
        for (float u : { -5.0f, 5.0f }) {               // rails
            const Vec3 a = s.at(foot, u, .92f), b = s.at(kPorchA, u, kFloor + .92f);
            Mesh& m = s.midAt(a, NySkin::Metal);
            rod(m, a, b, .035f, .035f, kGold, 6);
            for (int i = 0; i <= 6; ++i) { const Vec3 c = lerp(a, b, (float)i / 6.0f); rod(m, c - kUp * .95f, c, .025f, .025f, kGold, 5); }
        }
    }

    void portico() {
        const float wallA = kMidA - kApothem, hw = 14.4f, pitch = 3.62f;
        lid(stone, rect(s.at(kPorchA, -15), s.at(wallA, 15)), kFloor, kGranDim);
        s.solid(kPorchA, wallA, -15, 15, 0, kFloor);
        const Face front(s.at(kPorchA + 1.5f, 0), kWest);
        for (int i = 0; i < 8; ++i) {
            const float u = pitch * ((float)i - 3.5f);
            column(stone, front.at(u, kFloor), .78f, kColH, Order::Corinthian, kGran, 16);
            s.solid(front, u - .85f, u + .85f, kFloor, kTopY, -.85f, .85f);
        }
        for (float q : { -1.0f, 1.0f }) for (float d : { 3.7f, 7.4f }) {
            column(stone, front.at(q * 3.5f * pitch, kFloor, -d), .78f, kColH, Order::Corinthian, kGran, 16);
            s.solid(front, q * 3.5f * pitch - .85f, q * 3.5f * pitch + .85f, kFloor, kTopY, -d - .85f, -d + .85f);
        }
        // Entablature round three sides, its ceiling, the pediment and its roof.
        const std::vector<Vec3> line{ s.at(wallA, hw - .6f), front.at(-hw + .6f, 0, .72f), front.at(hw - .6f, 0, .72f), s.at(wallA, -hw + .6f) };
        sweep(stone, line, false, kTopY, { { -1.5f, 0 }, { 0, 0 }, { 0, .38f }, { .05f, .38f }, { .05f, .8f }, { .16f, .86f }, { .16f, .98f }, { 0, 1.0f }, { 0, 1.95f } }, kGran);
        sweep(stone, line, false, kTopY + 1.95f, corniceProfile(.95f, .85f), kGran);
        facing(stone, -kUp, front.at(-hw, kTopY + .3f, .6f), front.at(hw, kTopY + .3f, .6f), front.at(hw, kTopY + .3f, -10), front.at(-hw, kTopY + .3f, -10), kGranDim);
        for (int i = 0; i < 7; ++i) for (int k = 0; k < 2; ++k) {     // coffers
            const float u = pitch * ((float)i - 3.0f), d = -2.0f - 3.6f * (float)k;
            for (int e = 0; e < 4; ++e) { const Vec3 c = front.at(u, kTopY + .2f, d); const Vec3 x = e & 1 ? Vec3(1.3f, 0, 0) : Vec3(0, 0, 1.3f), o = (e & 1 ? Vec3(0, 0, 1.3f) : Vec3(1.3f, 0, 0)) * (e > 1 ? 1.0f : -1.0f); beam(fine(c), c + o - x, c + o + x, .1f, kGran); }
            if (k == 0 && i % 3 == 0) { const Vec3 c = front.at(u, kTopY - 3.0f, -4.0f); rod(s.midAt(c, NySkin::Bronze), c + kUp * .5f, c + kUp * 3.3f, .025f, .025f, kBronze, 5); lathe(s.mid.at(c).glow, c, { { .2f, -.4f }, { .42f, -.1f }, { .42f, .3f }, { .1f, .5f } }, kLampWarm, 10); s.light(c - kUp * .6f, 260, 19); }
        }
        text(fine(front.at(0, 19)), front, 0, kTopY + 1.12f, .7f, "LET EVERY CAUSE BE HEARD", Vec3(.24f, .22f, .19f), .72f, .78f);
        blocks(fine(front.at(-7, 20)), front, -hw + .4f, 0, kTopY + 2.0f, kTopY + 2.32f, .72f, 1.0f, .24f, .5f, kGranDim);
        blocks(fine(front.at(7, 20)), front, 0, hw - .4f, kTopY + 2.0f, kTopY + 2.32f, .72f, 1.0f, .24f, .5f, kGranDim);
        const float half = hw + .3f;
        gable(stone, front, -half, half, kPed, kPeak, -.25f, kGranDim);
        raking(stone, front, -half - .15f, half + .15f, kPed, kPeak, .75f, -.5f, 1.5f, kGran);
        raking(stone, front, -half + 1.0f, half - 1.0f, kPed, kPeak - .42f, .3f, -.3f, .95f, kGranDim);
        for (float q : { -1.0f, 1.0f })
            facing(metal, kUp, front.at(q * (half + .15f), kPed + .72f, 1.4f), front.at(0, kPeak + .72f, 1.4f), front.at(0, kPeak + .72f, -18.0f), front.at(q * (half + .15f), kPed + .72f, -9.95f), kVerdigris);
        for (float q : { -1.0f, 1.0f }) {              // the wall under that roof, either side
            const Face side(s.at(wallA, q * (hw - .6f)), q > 0 ? kNorth : kSouth);
            panel(stone, side, q > 0 ? 0 : -11.2f, q > 0 ? 11.2f : 0, kPed - .05f, kPed + .7f, .1f, kGran);
        }
        // The sculpture: a court in session, everyone as tall as the slope allows.
        Mesh& m = fine(front.at(0, 22));
        const float y = kPed + .05f;
        block(m, front.at(0, y + .25f, .25f), Vec3(0, 0, 1.3f), kUp * .25f, Vec3(.4f, 0, 0), kGran);
        figure(m, front.at(0, y + .5f, .3f), kWest, 3.6f, kGran, Pose::Blessing);
        const float at[4] = { 1.75f, 3.7f, 5.5f, 7.1f }, tall[4] = { 3.35f, 2.75f, 2.2f, 1.75f };
        for (float q : { -1.0f, 1.0f }) {
            for (int i = 0; i < 4; ++i)
                figure(m, front.at(q * at[i], y, .3f), Vec3(-1, 0, (i & 1 ? .7f : -.4f) * q), tall[i], kGran, i == 0 ? (q > 0 ? Pose::Reading : Pose::Still) : i == 1 ? Pose::Reaching : i == 2 ? Pose::Reading : Pose::Still, 0);
            lion(m, front.at(q * 9.4f, y, .3f), front.u * q, .95f, kGran);
            // One lying in the corner, on an elbow.
            const Vec3 c = front.at(q * 11.2f, y + .22f, .3f), along = front.u * q;
            rod(m, c - along * .5f + kUp * .12f, c + along * 1.2f, .24f, .10f, kGran, 7);
            ball(m, c - along * .7f + kUp * .32f, Vec3(.14f, .17f, .14f), kGran, 4, 7);
            urn(m, front.at(q * half, kPed + .9f, .6f), 1.6f, kGran);
        }
        figure(m, front.at(0, kPeak + .85f, .5f), kWest, 3.0f, kVerdigris, Pose::Scales);
    }

    void hexBody() {
        const std::vector<Vec3> hex = hexagon(kApothem);
        for (int e = 0; e < 6; ++e) {
            const Face f = Face::between(hex[(size_t)e], hex[(size_t)(e + 1) % 6]);
            const float run = kReach;
            const bool west = f.n.x < -.9f;
            const int n = west ? 5 : 6;
            const float bay = run / (float)n;
            for (int i = 0; i < n; ++i) {
                const float u0 = bay * (float)i, u1 = u0 + bay, u = .5f * (u0 + u1);
                Mesh& m = fine(f.at(u, 10));
                if (west) {
                    panel(stone, f, u0, u1, 0, kFloor, 0, kGran);
                    const bool door = i > 0 && i < 4;
                    const Open o{ u, kFloor + (door ? 0.0f : 1.6f), 9.6f, door ? 1.35f : 1.05f, -1 };
                    pierced(stone, f, u0, u1, kFloor, 11.8f, o, .6f, kGran);
                    if (door) {
                        Open over = o;                   // the doors stand open under a transom
                        over.y0 = kTransom;
                        infill(metal, f, over, -.6f, kGlass);
                        Mesh& b = s.midAt(f.at(u, 6), NySkin::Metal);
                        for (float x : { -1.35f, 0.0f, 1.35f }) slab(b, f, u + x - .09f, u + x + .09f, x == 0 ? kTransom : kFloor, 9.6f, -.6f, -.42f, kBronze * 1.4f);
                        for (float y : { 7.8f, 8.0f, 9.5f }) slab(b, f, u - 1.35f, u + 1.35f, y - .07f, y + .07f, -.6f, -.4f, kBronze * 1.4f);
                        for (int k = 0; k < 6; ++k) for (float x : { -.68f, .68f }) ring(b, f, u + x, 8.35f + .001f * (float)k, .1f + .09f * (float)(k % 3), .13f + .09f * (float)(k % 3), -.6f, -.5f, kBronze * 1.4f, 8);
                    } else sashes(f, o, .55f, 2, 3, false);
                    surround(m, f, o, 0, .35f, 0, .16f, kGranDim);
                    slab(m, f, u - 1.9f, u + 1.9f, 10.1f, 10.45f, 0, .55f, kGran);
                    if (i == 2) raking(m, f, u - 2.0f, u + 2.0f, 10.45f, 11.5f, .26f, 0, .6f, kGran);
                    const Open up{ u, 13.0f, 15.8f, 1.05f, -1 };
                    pierced(stone, f, u0, u1, 11.8f, kEave, up, .4f, kGran);
                    sashes(f, up, .4f, 2, 2, s.rnd() < .5f);
                    surround(m, f, up, 0, .24f, 0, .12f, kGranDim);
                } else {
                    const Open low{ u, 1.4f, 3.2f, .85f, -1 }, mid{ u, 6.2f, 10.0f, 1.05f, i % 2 ? 0.0f : -1.0f }, up{ u, 13.6f, 16.4f, .95f, -1 };
                    pierced(stone, f, u0, u1, 0, kFloor, low, .5f, kGranDim);
                    sashes(f, low, .45f, 2, 1, s.rnd() < .3f);
                    for (int c = 0; c < 6; ++c) for (float q : { -1.0f, 1.0f }) {            // rusticated ashlar
                        const float x0 = q < 0 ? u0 + .02f : u + .95f, x1 = q < 0 ? u - .95f : u1 - .02f;
                        slab(m, f, x0, x1, .55f + .65f * (float)c, .55f + .65f * (float)c + .58f, 0, .12f, kGranDim);
                    }
                    pierced(stone, f, u0, u1, kFloor, 12.2f, mid, .5f, kGran);
                    sashes(f, mid, .48f, 2, 3, s.rnd() < .4f);
                    surround(m, f, mid, 0, .26f, 0, .14f, kGranDim);
                    slab(m, f, u - 1.45f, u + 1.45f, 5.8f, 6.2f, 0, .34f, kGran);
                    if (i % 2 == 0) { slab(m, f, u - 1.6f, u + 1.6f, 10.5f, 10.75f, 0, .42f, kGran); raking(m, f, u - 1.7f, u + 1.7f, 10.75f, 11.6f, .22f, 0, .46f, kGran); }
                    pierced(stone, f, u0, u1, 12.2f, kEave, up, .4f, kGran);
                    sashes(f, up, .38f, 2, 2, s.rnd() < .4f);
                    surround(m, f, up, 0, .2f, 0, .1f, kGranDim);
                    disc(m, f, u, 12.6f, .28f, .06f, kGranDim, 10);
                    if (i) pilaster(stone, f, u0, kFloor + .3f, kTopY, .6f, .42f, kGran, true);
                }
            }
            for (float u : { .75f, run - .75f }) pilaster(stone, f, u, kFloor + .3f, kTopY, .6f, .42f, kGran, true);
        }
        sweep(stone, hex, true, 0, { { .4f, 0 }, { .4f, .4f }, { .12f, .55f } }, kGranDim);
        sweep(stone, hex, true, kFloor - .15f, { { 0, 0 }, { .5f, .1f }, { .5f, .42f }, { 0, .5f } }, kGran);
        sweep(stone, hex, true, kTopY, { { .5f, 0 }, { .5f, .4f }, { .56f, .4f }, { .56f, .85f }, { .68f, .95f }, { .52f, 1.0f }, { .52f, 1.95f } }, kGran);
        sweep(stone, hex, true, kTopY, { { 0, 0 }, { .5f, 0 } }, kGran);
        sweep(stone, hex, true, kTopY + 1.95f, { { .52f, 0 }, { .6f, .12f }, { .7f, .35f }, { 1.25f, .5f }, { 1.3f, .75f }, { 1.45f, 1.0f }, { 1.45f, 1.12f }, { -.6f, 1.2f } }, kGran);
        for (size_t e = 0; e < 6; ++e) {
            const Face f = Face::between(hex[e], hex[(e + 1) % 6]);
            if (f.n.x > -.9f) blocks(fine(f.at(.5f * kReach, 20)), f, 0, kReach, kTopY + 2.0f, kTopY + 2.36f, .52f, .95f, .26f, .62f, kGranDim);
        }
        // The wall goes on as a parapet, with a gutter walk behind it.
        sweep(stone, hex, true, kEave, { { 0, 0 }, { .12f, .02f }, { .12f, .2f }, { -.5f, .2f }, { -.5f, -1.0f } }, kGran);
        lid(stone, hex, kEave - 1.0f, kRoofDark);
        // Attic, set back, with a square window to each bay; then the rotunda.
        const std::vector<Vec3> attic = hexagon(kApothem - 1.6f);
        for (size_t e = 0; e < 6; ++e) {
            const Face f = Face::between(attic[e], attic[(e + 1) % 6]);
            const float run = length(attic[(e + 1) % 6] - attic[e]), bay = run / 6.0f;
            for (int i = 0; i < 6; ++i) {
                const Open o{ bay * ((float)i + .5f), 24.7f, 26.6f, .85f, -1 };
                pierced(stone, f, bay * (float)i, bay * (float)(i + 1), kEave - 1.0f, kAtticY, o, .35f, kGran);
                sashes(f, o, .33f, 2, 1, s.rnd() < .3f);
                surround(fine(f.at(o.u, 25)), f, o, 0, .2f, 0, .1f, kGranDim);
                if (i) slab(fine(f.at(o.u, 25)), f, bay * (float)i - .35f, bay * (float)i + .35f, kEave + .1f, kAtticY - .4f, 0, .16f, kGran);
            }
        }
        sweep(stone, attic, true, kAtticY - .5f, corniceProfile(.8f, .6f), kGran);
        lid(stone, attic, kAtticY + .3f, kRoofDark);
        const Vec3 c = s.at(kMidA, 0);
        const float drum = 13.0f, y0 = kAtticY + .3f, y1 = 34.6f;
        for (int i = 0; i < 24; ++i) {
            const float a = TWO_PI * (float)i / 24.0f, b = TWO_PI * (float)(i + 1) / 24.0f;
            const Vec3 p = c + Vec3(std::cos(a), 0, std::sin(a)) * drum, q = c + Vec3(std::cos(b), 0, std::sin(b)) * drum;
            const Face f = Face::between(p, q);
            const float w = length(q - p);
            const Open o{ .5f * w, y0 + 1.6f, y0 + 3.8f, .8f, 0 };
            pierced(stone, f, 0, w, y0, y1, o, .4f, kGran, 4);
            sashes(f, o, .38f, 2, 2, s.rnd() < .5f);
            surround(fine(f.at(0, 30)), f, o, 0, .2f, 0, .1f, kGranDim, 4);
            column(fine(p), p + Vec3(p.x - c.x, 0, p.z - c.z) * .035f + kUp * y0, .34f, y1 - y0 - .3f, Order::Doric, kGran, 0);
        }
        lathe(stone, c, { { drum - .3f, y1 - .3f }, { drum + .95f, y1 - .3f }, { drum + .95f, y1 + .4f }, { drum + 1.5f, y1 + .8f }, { drum + 1.5f, y1 + 1.1f }, { drum - .4f, y1 + 1.2f }, { drum - .4f, y1 + 2.0f }, { drum - 1.0f, y1 + 2.0f } }, kGran, 48);
        lathe(metal, c + kUp * (y1 + 2.0f), { { 12.0f, 0 }, { 11.4f, 1.5f }, { 10.0f, 2.9f }, { 7.9f, 4.1f }, { 5.2f, 5.0f }, { 2.4f, 5.4f } }, kVerdigris, 48);
        for (int i = 0; i < 24; ++i) {                  // standing seams
            const float a = TWO_PI * (float)i / 24.0f;
            const P2 r[6] = { { 12.0f, 0 }, { 11.4f, 1.5f }, { 10.0f, 2.9f }, { 7.9f, 4.1f }, { 5.2f, 5.0f }, { 2.4f, 5.4f } };
            const Vec3 d(std::sin(a), 0, std::cos(a));
            for (int k = 0; k < 5; ++k) beam(s.fineAt(c, NySkin::Patina), c + d * r[k].x + kUp * (y1 + 2.0f + r[k].y), c + d * r[k + 1].x + kUp * (y1 + 2.0f + r[k + 1].y), .07f, kVerdigris * .8f);
        }
        const Vec3 top = c + kUp * (y1 + 7.3f);
        lathe(metal, top, { { 2.5f, 0 }, { 2.5f, .5f }, { 2.0f, .6f }, { 2.0f, 2.6f }, { 2.5f, 2.9f }, { 2.5f, 3.1f }, { 1.7f, 3.9f }, { .5f, 4.5f }, { .2f, 5.4f }, { 0, 6.6f } }, kVerdigris, 16);
        for (int i = 0; i < 8; ++i) { const float a = TWO_PI * ((float)i + .5f) / 8.0f; const Face f(top + Vec3(std::sin(a), 0, std::cos(a)) * 1.97f, Vec3(std::sin(a), 0, std::cos(a))); infill(s.body.glow, f, Open{ 0, .9f, 1.8f, .4f, 0 }, .05f, kLitRoom * 1.6f, 4); }
        solids();
    }

    // How far the rooms reach from the axis over a stretch of the hexagon.
    static float reach(float x0, float x1, float q) {
        struct Part { float a0, a1, w; };
        static const Part south[3] = { { kInWest, 71.9f, 9.3f }, { kCourtA0, kCourtA1, kInWide }, { 93.6f, kCellsA1, 18.0f } }, north[2] = { { kInWest, 71.9f, 14.5f }, { kCourtA0, 93.5f, kInWide } };
        float w = x1 > 71.9f ? kRound : 8.7f;
        for (const Part& p : south) if (q < 0 && x1 > p.a0 && x0 < p.a1) w = std::max(w, p.w);
        for (const Part& p : north) if (q > 0 && x1 > p.a0 && x0 < p.a1) w = std::max(w, p.w);
        return w;
    }
    void solids() {
        for (int i = 0; i < 14; ++i) {                  // slices of a hexagon: its foot, and what is left of it round the rooms
            const float x0 = kMidA - kApothem + 2 * kApothem * (float)i / 14.0f, x1 = x0 + 2 * kApothem / 14.0f, hw = halfW(.5f * (x0 + x1));
            s.solid(x0, x1, -hw, hw, 0, kFloor);
            for (float q : { -1.0f, 1.0f }) { const float in = reach(x0, x1, q); if (in < hw - .1f) s.solid(x0, x1, std::min(q * in, q * hw), std::max(q * in, q * hw), kFloor, kAtticY); }
        }
        const float w0 = kMidA - kApothem, d = kDoorPitch;
        for (float q : { -1.0f, 1.0f }) {
            s.solid(w0, kInWest, std::min(q * (d + kDoorHalf), q * 15.0f), std::max(q * (d + kDoorHalf), q * 15.0f), kFloor, kAtticY);
            s.solid(w0, kInWest, std::min(q * kDoorHalf, q * (d - kDoorHalf)), std::max(q * kDoorHalf, q * (d - kDoorHalf)), kFloor, kTransom);
        }
        s.solid(w0, kInWest, -d - kDoorHalf, d + kDoorHalf, kTransom, kAtticY);
        s.solid(kLibraryA1, kMidA + kApothem, -15, 15, kFloor, kAtticY);
        s.solid(kInWest, 71.9f, -14.5f, 14.5f, 17.0f, kAtticY);
        s.solid(96.1f, kLibraryA1, -kRound, kRound, 10.6f, kAtticY);
        s.backing(kInWest + .2f, kLibraryA1 + .3f, -4, 4, kFloor - .03f, 10.4f, { kWest });
    }

    // Cast iron and glass over a stair to the trains, under a ribbed vault.
    void station(const Vec3& p) {
        const Face f(p, kWest);
        const Vec3 paint(.07f, .16f, .11f);
        Mesh& m = s.midAt(p, NySkin::Metal);
        const float hw = 1.7f, deep = 5.6f, eave = 2.7f;
        const Vec3 corners[2][2] = { { f.at(-hw, 0, 0), f.at(-hw, 0, -deep) }, { f.at(hw, 0, 0), f.at(hw, 0, -deep) } };
        for (int sd = 0; sd < 2; ++sd) {
            const Face g((corners[sd][0] + corners[sd][1]) * .5f, sd ? f.u : -f.u);
            for (const Vec3& n : { 1.0f * g.n, -1.0f * g.n }) {
                const Face w(g.o, n);
                slab(m, w, -.5f * deep, .5f * deep, 0, .95f, 0, .05f, paint);
                panel(m, w, -.5f * deep, .5f * deep, .95f, eave, .01f, kPane());
                for (int i = 0; i < 4; ++i) { surround(s.tinyAt(p, NySkin::Metal), w, Open{ -2.1f + 1.4f * (float)i, 1.0f, 2.05f, .6f, 0 }, 0, .07f, 0, .05f, paint, 4); slab(s.tinyAt(p, NySkin::Metal), w, -2.6f + 1.4f * (float)i, -1.6f + 1.4f * (float)i, .2f, .8f, .05f, .08f, paint * 1.4f); }
                slab(m, w, -.5f * deep, .5f * deep, eave - .12f, eave + .08f, 0, .12f, paint);
            }
            for (int i = 0; i < 5; ++i) lathe(m, lerp(corners[sd][0], corners[sd][1], (float)i / 4.0f), { { .13f, 0 }, { .13f, .3f }, { .06f, .4f }, { .06f, 2.4f }, { .13f, 2.65f }, { .13f, 2.8f } }, paint, 8);
        }
        // The back is glazed, the front opens on the stair: treads going into the dark.
        const Face rear(f.at(0, 0, -deep), -f.n);
        panel(m, rear, -hw, hw, 0, eave, 0, kPane());
        panel(m, f, -hw, hw, 0, eave, -deep + .4f, Vec3(.012f, .012f, .014f));
        for (int i = 0; i < 6; ++i) slab(m, f, -hw + .1f, hw - .1f, .01f, .24f - .035f * (float)i, -deep + .5f + .3f * (float)(5 - i), -.9f - .3f * (float)i, Vec3(.09f, .09f, .095f) * (1.0f - .13f * (float)i));
        for (int i = 0; i < 9; ++i) slab(m, f, -hw + .38f * (float)i + .15f, -hw + .38f * (float)i + .18f, 0, 2.3f, -.75f, -.72f, kIron);     // the folding gate, shut
        for (float y : { .2f, 1.2f, 2.25f }) slab(m, f, -hw, hw, y, y + .05f, -.76f, -.71f, kIron);
        const int seg = 8;
        for (int i = 0; i < seg; ++i) {
            const float a = PI * (float)i / (float)seg, b = PI * (float)(i + 1) / (float)seg;
            const Vec3 p0 = f.at(-std::cos(a) * (hw + .15f), eave + std::sin(a) * 1.25f, .3f), p1 = f.at(-std::cos(b) * (hw + .15f), eave + std::sin(b) * 1.25f, .3f), in = f.n * (-deep - .6f);
            const Vec3 up = (p0 + p1) * .5f - f.at(0, eave, .3f);
            facing(m, up, p0, p1, p1 + in, p0 + in, i & 1 ? kPane() : kVerdigris);
            facing(m, -up, p0, p1, p1 + in, p0 + in, paint);
            tri(m, f.n, f.at(0, eave, .28f), p0, p1, kPane());
            tri(m, -f.n, f.at(0, eave, -deep - .28f), p0 + in, p1 + in, kPane());
            for (float k : { 0.0f, .25f, .5f, .75f, 1.0f }) beam(m, p0 + in * k, p1 + in * k, .05f, paint);
        }
        slab(m, f, -hw - .1f, hw + .1f, eave - .02f, eave + .52f, .28f, .38f, Vec3(.03f, .03f, .035f));
        text(s.midAt(p, NySkin::Plaster), f, 0, eave + .10f, .30f, "SUBWAY", Vec3(.75f, .75f, .72f), .38f, .41f);
        text(s.tinyAt(p, NySkin::Plaster), rear, 0, 2.2f, .20f, "COURT SQUARE", Vec3(.75f, .75f, .72f), .02f, .05f);
        for (float q : { -1.0f, 1.0f }) {
            const Vec3 l = f.at(q * (hw + .1f), 0, .55f);
            rod(m, l, l + kUp * 3.0f, .06f, .05f, paint, 8);
            ball(s.mid.at(p).glow, l + kUp * 3.2f, Vec3(.2f, .2f, .2f), Vec3(.25f, .85f, .35f), 6, 10);
            s.solid(f, q * hw - .1f, q * hw + .1f, 0, 3.0f, -deep, .6f, Surface::Metal);
        }
        s.light(f.at(0, 2.9f, .9f), 160, 13);
        s.solid(f, -hw, hw, 0, 2.5f, -deep - .1f, -.7f, Surface::Metal);
    }
    static Vec3 kPane() { return Vec3(.10f, .14f, .15f); }

    void square() {
        const Vec3 slabs(.40f, .39f, .37f), dark(.24f, .235f, .23f);
        s.paving(.3f, 58.0f, -29.7f, 29.7f, slabs);
        s.joints(.3f, 35.0f, -29.7f, 29.7f, 4.4f, slabs * .7f);
        // Three rings of dark stone round the statue.
        const Vec3 c = s.at(18.5f, 0);
        for (float r : { 5.0f, 8.0f, 11.0f }) for (int i = 0; i < 32; ++i) {
            const float a = TWO_PI * (float)i / 32.0f, b = TWO_PI * (float)(i + 1) / 32.0f;
            const Vec3 d(std::sin(a), 0, std::cos(a)), e(std::sin(b), 0, std::cos(b)), y(0, .075f, 0);
            facing(s.midAt(c, NySkin::Pavement), kUp, c + d * r + y, c + e * r + y, c + e * (r + .7f) + y, c + d * (r + .7f) + y, dark);
        }
        for (int i = 0; i < 3; ++i) {                   // a stepped round, low enough to walk up
            const float r = 3.9f - .5f * (float)i;
            lathe(s.midAt(c, NySkin::Granite), c, { { r, .18f * (float)i }, { r, .18f * (float)(i + 1) }, { r - .5f, .18f * (float)(i + 1) } }, kGranDim, 24);
        }
        lathe(s.midAt(c, NySkin::Granite), c, { { 2.5f, .54f }, { 0, .545f } }, kGranDim, 24);
        for (int i = 0; i < 3; ++i) s.out.solid(c + kUp * (.09f + .18f * (float)i), Vec3((3.9f - .5f * (float)i) * .82f, .09f, (3.9f - .5f * (float)i) * .82f));
        s.statue(c + kUp * .54f, kWest, 3.0f, 4.2f, Pose::Scales, kBronze, "JUSTICE");
        station(s.at(7.0f, -21.0f));
        s.kiosk(s.at(7.5f, 21.0f), kWest, "LATE EDITION", Vec3(.10f, .15f, .28f));
        for (float q : { -1.0f, 1.0f }) {
            for (float a : { 18.0f, 27.0f, 36.0f, 45.0f }) s.treePit(s.at(a, q * 25.5f), 9.0f, 2.6f);
            for (float a : { 18.5f, 26.5f }) { s.bench(s.at(a, q * 14.5f), q > 0 ? kSouth : kNorth); s.lampPost(s.at(a + 4.0f, q * 15.5f), 4.0f, 3); }
            s.planter(s.at(31.0f, q * 11.0f), .9f, .8f, kGran); s.planter(s.at(7.5f, q * 11.0f), .9f, .8f, kGran);
            s.lampPost(s.at(5.0f, q * 14.8f), 4.0f, 3);
            s.flag(s.at(33.5f, q * 21.5f), 13.0f, Vec3(.08f, .14f, .34f), Vec3(.70f, .56f, .18f));
            s.solid(33.35f, 33.65f, q * 21.5f - .15f, q * 21.5f + .15f, 0, 5, Surface::Metal);
            s.bench(s.at(40.5f, q * 21.0f), q > 0 ? kSouth : kNorth); s.bench(s.at(31.5f, q * 28.2f), q > 0 ? kSouth : kNorth);
            s.hedge(50.0f, 58.0f, std::min(q * 22.0f, q * 23.0f), std::max(q * 22.0f, q * 23.0f), .9f);
        }
        s.cafeTable(s.at(12.5f, 21.5f), Vec3(.10f, .16f, .34f));
        s.cafeTable(s.at(12.5f, 25.0f), Vec3(.10f, .16f, .34f));
        s.cycleRack(s.at(3.4f, 27.5f), kWest, 4);
        s.bollards(s.at(.8f, -15), s.at(.8f, 15), 2.5f);
    }

    void records() {
        // Five floors and a mansard, the back of the block.
        const float a0 = 142, a1 = 222, w = 21, eave = 19.4f;
        const std::vector<Vec3> plan = rect(s.at(a0, -w), s.at(a1, w));
        for (size_t e = 0; e < 4; ++e) {
            const Vec3 p = plan[e], q = plan[(e + 1) % 4];
            const Face f = Face::between(p, q);
            const float run = length(q - p);
            const int n = (int)std::lround(run / 4.0f) | 1;
            const float bay = run / (float)n;
            for (int i = 0; i < n; ++i) {
                const float u0 = bay * (float)i, u1 = u0 + bay, u = .5f * (u0 + u1);
                Mesh& m = fine(f.at(u, 9));
                const bool door = i == n / 2;
                const Open ground{ u, door ? 0.0f : 1.1f, 3.2f, 1.1f, 0 };
                pierced(stone, f, u0, u1, 0, 5.2f, ground, .5f, kGranDim, 5);
                if (door) {
                    infill(s.big(NySkin::Wood), f, ground, -.48f, kOak, 5);
                    slab(s.midAt(f.o, NySkin::Wood), f, u - .05f, u + .05f, 0, 4.2f, -.48f, -.4f, kOak * .6f);
                    for (float k : { -1.0f, 1.0f }) { s.wallLantern(f, u + k * 2.55f, 2.9f, .1f, .9f, k > 0); column(m, f.at(u + k * 1.75f, 0, .75f), .3f, 5.2f, Order::Doric, kGran, 0); s.solid(f, u + k * 1.75f - .4f, u + k * 1.75f + .4f, 0, 5.2f, .3f, 1.15f); }
                    slab(stone, f, u - 2.3f, u + 2.3f, 5.2f, 5.8f, 0, 1.25f, kGran);
                    balustrade(m, f, u - 2.2f, u + 2.2f, 5.8f, 1.05f, kGran, .95f);
                    if (e == 1 || e == 3) text(s.midAt(f.o, NySkin::GoldLeaf), f, u, 5.3f, .34f, "HALL OF RECORDS", kGold, 1.25f, 1.30f);
                } else sashes(f, ground, .46f, 2, 2, s.rnd() < .3f);
                for (int c = 0; c < 5; ++c) for (float k : { -1.0f, 1.0f })
                    slab(m, f, k < 0 ? u0 + .02f : u + 1.22f, k < 0 ? u - 1.22f : u1 - .02f, .6f + .85f * (float)c, .6f + .85f * (float)c + .78f, 0, .1f, kGranDim);
                for (int fl = 0; fl < 3; ++fl) {
                    const float y0 = 5.2f + 4.3f * (float)fl, y1 = fl == 2 ? eave : y0 + 4.3f, h = fl == 2 ? 2.1f : 2.7f;
                    const Open o{ u, y0 + 1.0f, y0 + 1.0f + h, .82f, -1 };
                    pierced(stone, f, u0, u1, y0, y1, o, .38f, kGran);
                    sashes(f, o, .36f, 2, fl == 2 ? 1 : 2, s.rnd() < .32f);
                    surround(m, f, o, 0, .2f, 0, .1f, kGranDim);
                    slab(m, f, u - 1.15f, u + 1.15f, o.y0 - .25f, o.y0, 0, .24f, kGran);
                    if (fl == 0) slab(m, f, u - 1.2f, u + 1.2f, o.spring + .28f, o.spring + .5f, 0, .32f, kGran);
                }
                if (i) pilaster(stone, f, u0, 5.7f, 17.9f, .42f, .26f, kGran, false);
                // A dormer to every second bay, a round one between.
                const Face d = f.by(u, eave + .75f, -.35f);
                const Open o{ 0, .6f, i % 2 ? 1.9f : 2.0f, .62f, i % 2 ? -1.0f : 0.0f };
                if (i > 0 && i + 1 < n) {
                    pierced(stone, d, -.95f, .95f, 0, 3.0f, o, .2f, kGran, 4);
                    infill(metal, d, o, -.18f, kGlass, 4);
                    raking(m, d, -1.15f, 1.15f, 3.0f, 3.7f, .18f, -.2f, .25f, kGran);
                    gable(stone, d, -1.0f, 1.0f, 3.0f, 3.65f, 0, kGranDim);
                    for (float k : { -1.0f, 1.0f }) {
                        const Vec3 sideN = d.u * k;
                        facing(stone, sideN, d.at(k * .95f, 0), d.at(k * .95f, 3.0f), d.at(k * .95f, 3.0f, -2.2f), d.at(k * .95f, 0, -2.2f), kGranDim);
                        facing(s.midAt(f.o, NySkin::SlateRoof), kUp, d.at(k * 1.15f, 3.05f, .1f), d.at(0, 3.8f, .1f), d.at(0, 3.8f, -2.4f), d.at(k * 1.15f, 3.05f, -2.4f), kSlates);
                    }
                }
            }
        }
        sweep(stone, plan, true, 0, { { .3f, 0 }, { .3f, .45f }, { .1f, .55f } }, kGranDim);
        sweep(stone, plan, true, 4.95f, { { 0, 0 }, { .35f, .1f }, { .35f, .35f }, { 0, .45f } }, kGran);
        sweep(stone, plan, true, 17.9f, { { 0, 0 }, { .32f, 0 }, { .32f, .55f }, { .45f, .7f }, { .95f, .85f }, { 1.1f, 1.35f }, { 1.1f, 1.5f }, { -.3f, 1.55f } }, kGran);
        sweep(s.big(NySkin::SlateRoof), plan, true, eave + .05f, { { -.3f, 0 }, { -.55f, .8f }, { -1.6f, 3.6f }, { -2.2f, 4.6f }, { -2.1f, 4.7f }, { -2.4f, 4.9f } }, kSlates);
        lid(stone, offset(plan, true, -2.4f), eave + 4.9f, kRoofDark);
        for (float a : { 150.0f, 170.0f, 194.0f, 214.0f }) for (float q : { -1.0f, 1.0f }) {
            const Vec3 p = s.at(a, q * 15.0f, eave + 3.5f);
            sweep(stone, rect(p - Vec3(1.1f, 0, .7f), p + Vec3(1.1f, 0, .7f)), true, p.y, { { 0, 0 }, { 0, 3.4f }, { .18f, 3.5f }, { .18f, 3.9f }, { -.3f, 3.9f } }, kGranDim);
            for (float x : { -.55f, 0.0f, .55f }) lathe(fine(p), p + Vec3(x, 3.85f, 0), { { .2f, 0 }, { .16f, .7f }, { .2f, .75f }, { .1f, .75f } }, Vec3(.42f, .20f, .13f), 8);
        }
        const Vec3 sky = s.at(182, 0, eave + 4.9f);
        for (float q : { -1.0f, 1.0f }) { facing(metal, kUp + kNorth * q, sky + Vec3(-14, .8f, q * 5), sky + Vec3(14, .8f, q * 5), sky + Vec3(14, 3.2f, 0), sky + Vec3(-14, 3.2f, 0), kGlass); panel(metal, Face(sky + kNorth * (5.0f * q), kNorth * q), -14, 14, 0, .8f, 0, kIron * 2); }
        for (float q : { -1.0f, 1.0f }) { const Face g(sky + kEast * (14.0f * q), kEast * q); panel(metal, g, -5, 5, 0, .8f, 0, kIron * 2); gable(metal, g, -5, 5, .8f, 3.2f, 0, kGlass); }
        for (float x = -14; x < 14.1f; x += 2.0f) for (float q : { -1.0f, 1.0f }) beam(s.fineAt(sky, NySkin::Ironwork), sky + Vec3(x, .85f, q * 5), sky + Vec3(x, 3.25f, 0), .05f, kIron * 3);
        s.solid(a0, a1, -w, w, 0, eave + 3.0f);
    }

    void garden() {
        const Vec3 slabs(.38f, .36f, .33f);
        s.paving(110, 141.5f, -29.5f, 29.5f, slabs);
        s.joints(111, 141, -29.5f, 29.5f, 5.0f, slabs * .72f);
        const Vec3 c = s.at(127, 0);
        s.basin(c, 3.4f, 2, kGranDim);
        for (float q : { -1.0f, 1.0f }) {
            s.lawn(114, 139, std::min(q * 8.0f, q * 25.0f), std::max(q * 8.0f, q * 25.0f));
            for (float a : { 119.0f, 134.0f }) { s.tree(s.at(a, q * 12.5f), 9.5f, 2.8f); s.tree(s.at(a, q * 21.0f), 8.0f, 2.4f); s.bench(s.at(a, q * 7.0f), q > 0 ? kSouth : kNorth); s.lampPost(s.at(a + 3.0f, q * 7.0f), 3.8f, 2); }
            s.statue(s.at(126.5f, q * 16.5f), q > 0 ? kSouth : kNorth, 1.2f, 2.1f, q > 0 ? Pose::Reading : Pose::Still, kVerdigris * .8f, q > 0 ? "THE JUROR" : "THE WITNESS");
            const float e = q * (s.half - .5f);
            s.fence(s.at(112, e), s.at(123, e), 2.1f);
            s.fence(s.at(131, e), s.at(141, e), 2.1f);
            for (float a : { 123.0f, 131.0f, 141.5f }) { const Vec3 p = s.at(a, e); box(s.midAt(p, NySkin::Stone), p + kUp * 1.2f, Vec3(.4f, 1.2f, .4f), kGran); ball(s.midAt(p, NySkin::Stone), p + kUp * 2.75f, Vec3(.34f, .36f, .34f), kGran, 6, 10); s.solid(a - .4f, a + .4f, e - .4f, e + .4f, 0, 2.4f); }
            // Along both sides of the Hall and of the hexagon's slanting backs.
            s.lawn(144, 176, std::min(q * 23.2f, q * 28.8f), std::max(q * 23.2f, q * 28.8f));
            s.lawn(188, 221, std::min(q * 23.2f, q * 28.8f), std::max(q * 23.2f, q * 28.8f));
            for (float a : { 150.0f, 160.0f, 170.0f, 194.0f, 204.0f, 214.0f }) s.tree(s.at(a, q * 26.4f), 7.0f, 1.9f);
            for (float a : { 144.0f, 188.0f }) s.hedge(a + .4f, a + 31.0f, std::min(q * 28.0f, q * 28.7f), std::max(q * 28.0f, q * 28.7f), .8f);
            s.cycleRack(s.at(179.0f, q * 26.5f), q > 0 ? kNorth : kSouth, 5);
            // Madison Avenue: beds and seats before the back door.
            s.lawn(224.5f, 234.5f, std::min(q * 5.0f, q * 28.8f), std::max(q * 5.0f, q * 28.8f));
            for (float w : { 10.0f, 18.0f, 25.0f }) s.tree(s.at(229.5f, q * w), 8.0f, 2.3f);
            s.lampPost(s.at(234.0f, q * 3.6f), 3.8f, 2);
            s.bench(s.at(228.0f, q * 3.9f), q > 0 ? kSouth : kNorth);
            s.hedge(98.0f, 109.0f, std::min(q * 28.2f, q * 29.0f), std::max(q * 28.2f, q * 29.0f), .8f);
            s.lawn(97.0f, 110.0f, std::min(q * 25.4f, q * 29.4f), std::max(q * 25.4f, q * 29.4f));
            s.lawn(60.0f, 70.5f, std::min(q * 25.4f, q * 29.4f), std::max(q * 25.4f, q * 29.4f));
            s.tree(s.at(63.0f, q * 27.2f), 8.0f, 2.2f);
        }
    }
};
} // namespace

void courthouse(const NewYork& city, NyDetail& out) {
    Site s(city, NySite::Courthouse, out);
    Court c(s);
    c.steps();
    c.portico();
    c.hexBody();
    c.square();
    c.records();
    c.garden();
    s.name("Vandermeer Court House", s.at(84, 0));
    s.done();
}

} // namespace nyb
} // namespace pm
