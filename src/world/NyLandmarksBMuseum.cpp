// The Ashgrove Museum of Art: a Beaux-Arts front of 1902 with four pairs of giant
// columns, three arches and a flight of steps a whole street sits on, looking west
// over Fifth Avenue at the park. Behind the front a long top-lit block, then a hall
// of steel and glass from the 1970s and a court for sculpture.
//
//   a: 0 forecourt, 15 steps, 26 portico, 31 wall, 150 glass hall, 200 court, 236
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
const Vec3 kStone(.63f, .58f, .48f), kStoneDim(.53f, .48f, .40f), kSteel(.42f, .43f, .43f), kPaneTint(.08f, .11f, .13f);

using namespace gallery;

struct Museum {
    Site& s;
    Mesh& stone;
    Mesh& metal;
    explicit Museum(Site& site) : s(site), stone(site.big(NySkin::Stone)), metal(site.big(NySkin::Metal)) {}
    Mesh& fine(const Vec3& p) { return s.fineAt(p, NySkin::Stone); }

    void steps() {
        const float land = kFloor - 12.0f * kRise;            // thirteen steps, a landing, twelve more
        const float a1 = kPorchA - 12.0f * kTread, a0 = a1 - 1.9f;
        s.stairs(Face(s.at(kPorchA, 0), kWest), -kStairW, kStairW, 12, kRise, kTread, kStoneDim, NySkin::Stone, land);
        s.stairs(Face(s.at(a0, 0), kWest), -kStairW, kStairW, 13, kRise, kTread, kStoneDim);
        lid(stone, rect(s.at(a0, -kStairW), s.at(a1, kStairW)), land, kStoneDim);
        s.solid(a0, kPorchA, -kStairW, kStairW, 0, land);
        // Two bronze rails split the crowd.
        for (float w : { -6.0f, 6.0f }) {
            const Vec3 p0 = s.at(a0 - 13.0f * kTread, w, .95f), p1 = s.at(a0, w, land + .95f), p2 = s.at(a1, w, land + .95f), p3 = s.at(kPorchA, w, kFloor + .95f);
            Mesh& m = s.midAt(p1, NySkin::Metal);
            for (const auto& q : { std::pair<Vec3, Vec3>{ p0, p1 }, { p1, p2 }, { p2, p3 } }) {
                rod(m, q.first, q.second, .035f, .035f, kBronze * 1.8f, 6);
                for (float t : { 0.02f, 0.5f, 0.98f }) { const Vec3 c = lerp(q.first, q.second, t); rod(m, c - kUp * 1.05f, c, .025f, .025f, kBronze * 1.8f, 6); }
            }
        }
        // Cheek walls in two blocks, each with something standing on it.
        for (float q : { -1.0f, 1.0f }) {
            const float w0 = std::min(q * kStairW, q * (kStairW + 2.6f)), w1 = std::max(q * kStairW, q * (kStairW + 2.6f));
            auto block2 = [&](float x0, float x1, float h) {
                const std::vector<Vec3> r = rect(s.at(x0, w0), s.at(x1, w1));
                sweep(stone, r, true, 0, { { .15f, 0 }, { .15f, .5f }, { 0, .65f }, { 0, h - .5f }, { .14f, h - .35f }, { .14f, h }, { 0, h } }, kStone);
                lid(stone, r, h, kStone);
                s.solid(x0, x1, w0, w1, 0, h);
            };
            block2(a0 - 13.0f * kTread - .6f, a0 + .9f, 2.5f);
            block2(a0 + .9f, kPorchA + .5f, 4.7f);
            s.lampPost(s.at(a0 - 3.6f, q * (kStairW + 1.3f), 2.5f), 3.6f, 4);
            urn(fine(s.at(a1, q * 18)), s.at(a1 + 2.0f, q * (kStairW + 1.3f), 4.7f), 2.0f, kStone);
        }
    }

    void portico() {
        const Face wall(s.at(kWallA, 0), kWest), front(s.at(kPorchA + 1.2f, 0), kWest);
        // The floor, and the podium's face beside the steps.
        lid(stone, rect(s.at(kPorchA, -kMidW), s.at(kWallA, kMidW)), kFloor, kStoneDim);
        for (float q : { -1.0f, 1.0f }) panel(stone, Face(s.at(kPorchA, 0), kWest), std::min(q * kStairW, q * kMidW), std::max(q * kStairW, q * kMidW), 0, kFloor, 0, kStone);
        for (const Vec3& n : { kNorth, kSouth }) {
            const Face side(s.at(kPorchA, n.z * kMidW), n);
            const float d = side.u.x > 0 ? 1.0f : -1.0f;
            panel(stone, side, std::min(0.0f, d * 7.0f), std::max(0.0f, d * 7.0f), 0, kFloor, 0, kStone);
            panel(stone, side, std::min(d * 5.0f, d * 6.0f), std::max(d * 5.0f, d * 6.0f), kFloor, kMidTop, 0, kStone);
            panel(stone, side, std::min(d * 6.0f, d * 40.0f), std::max(d * 6.0f, d * 40.0f), kSideTop - .4f, kMidTop, 0, kStone);     // lower down a wing stands there
        }
        s.solid(kPorchA, kWallA, -kMidW, kMidW, 0, kFloor);
        // Three arches; the middle one stands open under its transom.
        const float step = kArchStep;
        for (int i = -1; i <= 1; ++i) {
            const float u = step * (float)i;
            const Open o{ u, kFloor, 11.4f, 2.9f, 0 };
            pierced(stone, wall, u - .5f * step, u + .5f * step, kFloor, kArchitrave, o, 1.1f, kStone, 9);
            Open pane = o;
            if (i == 0) pane.y0 = kDoorHead;
            infill(metal, wall, pane, -1.1f, kGlass, 9);
            Mesh& m = fine(wall.at(u, 10));
            surround(m, wall, o, 0, .38f, 0, .16f, kStone, 9);
            surround(m, wall, o, .38f, .55f, 0, .26f, kStone, 9);
            slab(m, wall, u - .45f, u + .45f, 13.9f, 15.6f, 0, .55f, kStone);       // keystone, with a head on it
            ball(m, wall.at(u, 14.8f, .6f), Vec3(.34f, .45f, .34f), kStone, 6, 9);
            for (float q : { -1.0f, 1.0f }) {
                slab(m, wall, u + q * 3.75f - .85f, u + q * 3.75f + .85f, 11.1f, 11.5f, 0, .3f, kStone);
                ring(m, wall, u + q * 3.9f, 15.8f, .62f, .85f, 0, .2f, kStone, 16);
                ball(m, wall.at(u + q * 3.9f, 15.8f, .02f), Vec3(.42f, .52f, .3f), kStoneDim, 5, 8);
            }
            // Bronze grille: doors, a transom at 8 m, bars in the fan.
            Mesh& g = s.midAt(wall.at(u, 5), NySkin::Metal);
            for (float x : { -2.9f, -1.45f, 0.0f, 1.45f, 2.9f }) slab(g, wall, u + x - .07f, u + x + .07f, std::fabs(x) < 2 ? pane.y0 : kFloor, 11.4f, -1.1f, -.9f, kBronze * 1.5f);
            for (float y : { 4.12f, 6.78f, 7.1f, 9.2f, 11.4f }) if (i || y > 5) slab(g, wall, u - 2.9f, u + 2.9f, y - .08f, y + .08f, -1.1f, -.88f, kBronze * 1.5f);
            for (int k = 1; k < 6; ++k) { const float a = PI * ((float)k / 6.0f - .5f); bar(g, wall, u + std::sin(a) * .8f, 11.4f + std::cos(a) * .8f, u + std::sin(a) * 2.9f, 11.4f + std::cos(a) * 2.9f, .06f, -1.1f, -.92f, kBronze * 1.5f); }
            ring(g, wall, u, 11.4f, .7f, .85f, -1.1f, -.9f, kBronze * 1.5f, 14);
            if (i) for (int k = 0; k < 4; ++k) slab(g, wall, u - 2.4f + 1.45f * (float)k + .1f, u - 2.4f + 1.45f * (float)k + .16f, 4.9f, 5.6f, -1.0f, -.8f, Vec3(.5f, .38f, .16f));
            box(s.mid.at(wall.at(u, 5)).glow, wall.at(u, 17.2f, 1.8f), Vec3(.35f, .5f, .35f), kLampWarm);
            rod(g, wall.at(u, 17.6f, 1.8f), wall.at(u, kArchitrave, 1.8f), .03f, .03f, kBronze, 5);
            s.light(wall.at(u, 9.0f, 2.2f), 320, 20);
        }
        for (float q : { -1.0f, 1.0f }) {
            const float e = q * 1.5f * step;
            panel(stone, wall, std::min(e, q * kMidW), std::max(e, q * kMidW), kFloor, kArchitrave, 0, kStone);
        }
        for (float u : { -16.2f, -5.4f, 5.4f, 16.2f }) {
            for (float q : { -1.35f, 1.35f }) {
                column(stone, front.at(u + q, kFloor + .5f, -.35f), .9f, kArchitrave - kFloor - .5f, Order::Corinthian, kStone, 16);
                pilaster(fine(wall.at(u, 9)), wall, u + q, kFloor, kArchitrave, .8f, .35f, kStone, true);
            }
            slab(stone, front, u - 2.75f, u + 2.75f, kFloor, kFloor + .5f, -1.75f, 1.05f, kStone);
            s.solid(front, u - 2.6f, u + 2.6f, kFloor, kFloor + 9.0f, -1.5f, .9f);
            // The entablature steps out over each pair, and a group stands on that.
            slab(stone, front, u - 2.6f, u + 2.6f, kArchitrave, kArchitrave + 2.2f, .3f, .95f, kStone);
            sweep(stone, { front.at(u - 2.6f, 0, .3f), front.at(u - 2.6f, 0, .95f), front.at(u + 2.6f, 0, .95f), front.at(u + 2.6f, 0, .3f) }, false, kArchitrave + 2.2f, corniceProfile(1.4f, 1.1f), kStone);
            lid(stone, rect(front.at(u + 2.6f, 0, .95f), front.at(u - 2.6f, 0, .3f)), kAttic + .04f, kStoneDim);
            slab(stone, front, u - 2.2f, u + 2.2f, kAttic, kAttic + 1.5f, -1.3f, .75f, kStone);
            Mesh& m = fine(front.at(u, kAttic));
            const float y = kAttic + 1.5f;
            figure(m, front.at(u, y, -.2f), kWest, 3.6f, kStone, u < -10 ? Pose::Reading : u < 0 ? Pose::Reaching : u < 10 ? Pose::Blessing : Pose::Scales);
            for (float q : { -1.0f, 1.0f }) {
                figure(m, front.at(u + q * 1.35f, y, 0), Vec3(-1, 0, -.5f * q), 2.3f, kStoneDim, q > 0 ? Pose::Still : Pose::Reading, 0);
                ball(m, front.at(u + q * .7f, y + .3f, .35f), Vec3(.35f, .32f, .3f), kStoneDim, 4, 7);
            }
        }
        // Architrave, frieze with the name, cornice, and the attic behind the groups.
        const std::vector<Vec3> line{ s.at(kPorchA + 40.0f, kMidW), front.at(-kMidW, 0, .3f), front.at(kMidW, 0, .3f), s.at(kPorchA + 40.0f, -kMidW) };
        sweep(stone, line, false, kArchitrave, { { -1.4f, 0 }, { 0, 0 }, { 0, .45f }, { .06f, .45f }, { .06f, .95f }, { .16f, 1.0f }, { .16f, 1.12f }, { 0, 1.14f }, { 0, 2.2f } }, kStone);
        sweep(stone, line, false, kArchitrave + 2.2f, corniceProfile(1.4f, 1.1f), kStone);
        facing(stone, -kUp, front.at(-kMidW, kArchitrave + .02f, .3f), front.at(kMidW, kArchitrave + .02f, .3f), wall.at(kMidW, kArchitrave + .02f), wall.at(-kMidW, kArchitrave + .02f), kStoneDim);
        for (int i = 0; i < 6; ++i) blocks(fine(front.at(-16.0f + 6.5f * (float)i, 20)), front, -kMidW + 6.5f * (float)i, -kMidW + 6.5f * (float)(i + 1), kArchitrave + 2.25f, kArchitrave + 2.65f, .3f, .55f, .26f, .52f, kStoneDim);
        text(fine(front.at(0, 20)), front, 0, kArchitrave + 1.32f, .66f, "MUSEUM", Vec3(.30f, .25f, .17f), .3f, .36f);
        text(fine(front.at(-10, 20)), front, -10.8f, kArchitrave + 1.32f, .66f, "ASHGROVE", Vec3(.30f, .25f, .17f), .3f, .36f);
        text(fine(front.at(10, 20)), front, 10.8f, kArchitrave + 1.32f, .66f, "OF ART", Vec3(.30f, .25f, .17f), .3f, .36f);
        const Face attic(s.at(kPorchA + 2.8f, 0), kWest);
        panel(stone, attic, -kMidW, kMidW, kAttic, kMidTop, 0, kStone);
        facing(stone, kUp, front.at(-kMidW, kAttic + .02f, .3f), front.at(kMidW, kAttic + .02f, .3f), attic.at(kMidW, kAttic + .02f), attic.at(-kMidW, kAttic + .02f), kStoneDim);
        for (float q : { -1.0f, 1.0f }) panel(stone, Face(s.at(kPorchA + 2.8f, q * kMidW), q > 0 ? kNorth : kSouth), q > 0 ? -38.0f : 0.0f, q > 0 ? 0.0f : 38.0f, kAttic - 5.4f, kMidTop, 0.01f, kStone);
        for (int i = -1; i <= 1; ++i) {
            const Open p{ step * (float)i, kAttic + 1.1f, kMidTop - 1.1f, 2.4f, -1 };
            surround(fine(attic.at(p.u, p.y0)), attic, p, 0, .2f, 0, .12f, kStoneDim);
            bar(fine(attic.at(p.u, p.y0)), attic, p.u - 2.4f, p.y0, p.u + 2.4f, p.y0, .1f, 0, .12f, kStoneDim);
            for (int k = -2; k <= 2; ++k) ball(fine(attic.at(p.u, p.y0)), attic.at(p.u + .85f * (float)k, 25.0f - .12f * (float)((k * k) % 3), .02f), Vec3(.3f, .36f, .22f), kStone, 4, 7);
        }
        const std::vector<Vec3> hall = rect(s.at(kPorchA + 2.8f, -kMidW), s.at(kPorchA + 40.0f, kMidW));
        sweep(stone, hall, true, kMidTop - .5f, corniceProfile(.8f, .55f), kStone);
        panel(stone, Face(s.at(kPorchA + 40.0f, 0), kEast), -kMidW, kMidW, kSideTop, kMidTop, 0, kStoneDim);
        lid(stone, hall, kMidTop + .3f, kRoofDark);
        // Lunettes high in the sides of the hall, over the roofs of the wings.
        for (const Vec3& n : { kNorth, kSouth }) {
            const Face side(s.at(kPorchA + 21.0f, n.z * (kMidW + .02f)), n);
            for (int i = -1; i <= 1; ++i) {
                const Open o{ 11.0f * (float)i, 23.95f, 23.96f, 2.3f, 0 };
                infill(metal, side, o, .02f, kGlass, 7);
                Mesh& m = fine(side.at(o.u, 24));
                surround(m, side, o, 0, .3f, 0, .2f, kStoneDim, 7);
                for (int k = -1; k <= 1; ++k) bar(m, side, o.u, 23.95f, o.u + std::sin(.75f * (float)k) * 2.3f, 23.95f + std::cos(.75f * (float)k) * 2.3f, .07f, .02f, .12f, kBronze);
            }
        }
        // Three saucer domes with lanterns light the great hall.
        for (int i = 0; i < 3; ++i) {
            const Vec3 c = s.at(kPorchA + 9.0f + 11.5f * (float)i, 0, kMidTop + .3f);
            lathe(stone, c, { { 5.0f, 0 }, { 5.0f, 1.0f }, { 5.3f, 1.1f }, { 5.3f, 1.4f }, { 4.7f, 1.5f } }, kStoneDim, 28);
            lathe(metal, c, { { 4.7f, 1.5f }, { 4.2f, 2.5f }, { 3.2f, 3.3f }, { 1.9f, 3.8f } }, kVerdigris, 28);
            lathe(metal, c, { { 1.9f, 3.8f }, { 1.9f, 4.5f }, { 0, 5.2f } }, kPaneTint, 14);
        }
    }

    // The long block: pilasters, windows with pediments in turn, blind panels.
    void flank() {
        for (float side : { -1.0f, 1.0f }) {
            // Its short face to the avenue, with an exhibition's banner on it.
            const Face f(s.at(kWallA + 1.0f, side * .5f * (kMidW + kSideW)), kWest);
            const float w = .5f * (kSideW - kMidW);
            panel(stone, f, -w, w, 0, kSideTop, 0, kStone);
            for (float q : { -1.0f, 1.0f }) pilaster(stone, f, q * (w - .6f), kFloor, 15.0f, .5f, .28f, kStone, true);
            banner(f, side < 0);
            const Face g(s.at(kWallA + 1.0f, side * kSideW), side > 0 ? kNorth : kSouth);
            const float d = side > 0 ? -1.0f : 1.0f, run = kBackA - kWallA - 1.0f;
            const int n = kFlankBays;
            const float bay = run / (float)n;
            for (int i = 0; i < n; ++i) {
                const float u = d * bay * ((float)i + .5f), u0 = u - .5f * bay, u1 = u + .5f * bay;
                Mesh& m = fine(g.at(u, 8));
                const Open low{ u, 1.3f, 2.9f, .9f, -1 };
                pierced(stone, g, u0, u1, 0, kFloor, low, .35f, kStoneDim, 1);
                infill(metal, g, low, -.35f, kGlass);
                for (int k = -2; k <= 2; ++k) slab(s.tinyAt(g.at(u, 2), NySkin::Ironwork), g, u + .3f * (float)k - .02f, u + .3f * (float)k + .02f, 1.3f, 2.9f, -.2f, -.16f, kIron);
                const Open o{ u, 6.0f, i % 2 ? 9.6f : 10.2f, 1.15f, i % 2 ? 0.0f : -1.0f };
                pierced(stone, g, u0, u1, kFloor, kSideTop, o, .45f, kStone, 5);
                const bool lit = s.rnd() < .4f;
                infill(lit ? s.body.glow : metal, g, o, -.42f, lit ? kLitRoom : kGlass, 5);
                surround(m, g, o, 0, .3f, 0, .14f, kStone, 5);
                slab(m, g, u - 1.6f, u + 1.6f, 5.55f, 6.0f, 0, .32f, kStone);
                for (float q : { -1.0f, 1.0f }) slab(m, g, u + q * 1.35f - .13f, u + q * 1.35f + .13f, 5.0f, 5.55f, 0, .26f, kStoneDim);
                slab(m, g, u - .05f, u + .05f, 6.0f, o.spring, -.42f, -.3f, kBronze);
                for (float y : { 7.3f, 8.7f }) slab(m, g, u - 1.15f, u + 1.15f, y - .05f, y + .05f, -.42f, -.31f, kBronze);
                if (i % 2 == 0) {
                    slab(m, g, u - 1.75f, u + 1.75f, 10.7f, 11.0f, 0, .4f, kStone);
                    raking(m, g, u - 1.85f, u + 1.85f, 11.0f, 11.95f, .22f, 0, .42f, kStone);
                }
                const Open blind{ u, 12.6f, 14.0f, 1.5f, -1 };
                surround(m, g, blind, 0, .16f, 0, .1f, kStoneDim);
                bar(m, g, u - 1.6f, 12.6f, u + 1.6f, 12.6f, .08f, 0, .1f, kStoneDim);
                ring(m, g, u, 13.3f, .3f, .46f, 0, .12f, kStoneDim, 10);
                pilaster(stone, g, u0, kFloor + .3f, 15.0f, .48f, .3f, kStone, false);
            }
            const Vec3 p0 = s.at(kWallA + 1.0f, side * kMidW), p1 = s.at(kWallA + 1.0f, side * kSideW), p2 = s.at(kBackA, side * kSideW), p3 = s.at(kBackA, side * 5.0f);
            std::vector<Vec3> line = side > 0 ? std::vector<Vec3>{ p3, p2, p1, p0 } : std::vector<Vec3>{ p0, p1, p2, p3 };
            sweep(stone, line, false, 0, { { .35f, 0 }, { .35f, .7f }, { .12f, .95f } }, kGranite);
            sweep(stone, line, false, kFloor - .1f, { { 0, 0 }, { .2f, .1f }, { .2f, .35f }, { 0, .45f } }, kStone);
            sweep(stone, line, false, 15.0f, { { 0, 0 }, { .32f, 0 }, { .32f, .9f }, { .38f, .95f } }, kStone);
            sweep(stone, line, false, 15.9f, corniceProfile(1.1f, .95f), kStone);
            // A solid parapet, broken by runs of balusters.
            for (int i = 0; i < n; ++i) {
                const float u = d * bay * ((float)i + .5f);
                if (i % 2) balustrade(fine(g.at(u, 17)), g, u - .5f * bay, u + .5f * bay, 17.0f, -.3f, kStone, 1.2f);
                else slab(stone, g, u - .5f * bay, u + .5f * bay, 17.0f, 18.2f, -.5f, -.1f, kStone);
            }
            balustrade(fine(f.at(0, 17)), f, -w, w, 17.0f, -.3f, kStone, 1.2f);
        }
        const Face back(s.at(kBackA, 0), kEast);
        pierced(stone, back, -kSideW, kSideW, 0, kSideTop, Open{ 0, 0, 4.0f, kPassW - .4f, .0f }, .4f, kStoneDim, 6);
        lid(stone, rect(s.at(kWallA + 1.0f, -kSideW), s.at(kBackA, kSideW)), kSideTop - .3f, kRoofDark);
        blockSolids();
        s.backing(32.3f, kLandA0, -4.3f, 4.3f, kFloor - .03f, 10.0f, { kWest });
        // Galleries lit from above: three rows of glazed monitors, plant between them.
        for (float w : { -16.0f, 0.0f, 16.0f }) {
            const float a0 = kPorchA + 46.0f, a1 = kBackA - 5.0f, y = kSideTop - .3f, hw = 4.2f;
            const std::vector<Vec3> r = rect(s.at(a0, w - hw), s.at(a1, w + hw));
            sweep(stone, r, true, y, { { 0, 0 }, { 0, 1.1f }, { .15f, 1.15f }, { .15f, 1.3f } }, kStoneDim);
            for (float q : { -1.0f, 1.0f }) {
                facing(metal, kUp, s.at(a0, w + q * hw, y + 1.3f), s.at(a1, w + q * hw, y + 1.3f), s.at(a1, w, y + 3.6f), s.at(a0, w, y + 3.6f), kPaneTint);
                for (float a = a0; a < a1 + .1f; a += 2.4f) beam(s.fineAt(s.at(a, w), NySkin::Brushed), s.at(a, w + q * hw, y + 1.36f), s.at(a, w, y + 3.66f), .05f, kSteel);
            }
            for (float a : { a0, a1 }) gable(metal, Face(s.at(a, w), a < 100 ? kWest : kEast), -hw, hw, y + 1.3f, y + 3.6f, 0, kPaneTint);
            beam(metal, s.at(a0, w, y + 3.62f), s.at(a1, w, y + 3.62f), .12f, kSteel);
        }
        for (float w : { -8.0f, 8.0f }) for (float a : { 80.0f, 104.0f, 128.0f }) {
            const Vec3 p = s.at(a, w, kSideTop - .3f);
            box(s.fineAt(p, NySkin::Brushed), p + kUp * 1.0f, Vec3(2.2f, 1.0f, 1.3f), kSteel);
            for (float x : { -1.1f, 1.1f }) lathe(s.fineAt(p, NySkin::Brushed), p + Vec3(x, 2.0f, 0), { { .75f, 0 }, { .75f, .35f }, { .62f, .35f }, { 0, .1f } }, kSteel * .7f, 12);
        }
    }

    // Podium, outer walls and roofs. What divides the rooms comes with the rooms.
    void blockSolids() {
        s.solid(kWallA, kStairA0, -kSideW, kSideW, 0, kFloor);
        s.solid(kPorchA + 1.0f, kInHallA0, -kMidW, kMidW, kArchitrave, kMidTop);
        s.solid(kWallA, kInHallA0, -2.85f, 2.85f, kDoorHead, kArchitrave);
        s.solid(kInHallA0, kPorchA + 40.0f, -kMidW, kMidW, kMidTop, kMidTop + .3f);
        s.solid(kInHallA1, kPorchA + 40.0f, -kMidW, kMidW, kSideTop, kMidTop);
        s.solid(kInHallA1, kBackA, -kSideW, kSideW, kSideTop - .3f, kSideTop);
        for (float q : { -1.0f, 1.0f }) {
            auto box3 = [&](float a0, float a1, float w0, float w1, float y0, float y1) { s.solid(a0, a1, std::min(q * w0, q * w1), std::max(q * w0, q * w1), y0, y1); };
            box3(kWallA, kInHallA0, 2.85f, kMidW, kFloor, kArchitrave);
            box3(kWallA + 1.0f, kWallA + 2.0f, kMidW, kSideW, kFloor, kSideTop);
            box3(kWallA + 1.0f, kStairA0, kInSide, kSideW, kFloor, kSideTop);
            box3(kInHallA0, kInHallA1, kMidW, kSideW, kSideTop - .3f, kSideTop);
            box3(kInHallA0, kInHallA1, kInHallW, kMidW, kSideTop, kMidTop);
            box3(kStairA0, kBackA, kPassW, kSideW, 0, kSideTop);
        }
        s.solid(kStairA0, kBackA, -kPassW, kPassW, kPassTop, kSideTop);
        s.solid(kBackA - .4f, kBackA, -kPassW, kPassW, 6.2f, kPassTop);
    }

    void banner(const Face& f, bool first) {
        const Vec3 cloth = first ? Vec3(.42f, .05f, .06f) : Vec3(.05f, .14f, .32f), gold(.70f, .55f, .22f), pale(.72f, .68f, .58f);
        Mesh& m = s.midAt(f.at(0, 9), NySkin::Plaster);
        Mesh& iron = s.midAt(f.at(0, 9), NySkin::Metal);
        for (float y : { 5.0f, 14.2f }) { rod(iron, f.at(-1.75f, y, .5f), f.at(1.75f, y, .5f), .05f, .05f, kIron, 6); for (float u : { -1.5f, 1.5f }) rod(iron, f.at(u, y, 0), f.at(u, y, .5f), .03f, .03f, kIron, 5); }
        slab(m, f, -1.6f, 1.6f, 5.0f, 14.2f, .47f, .52f, cloth);
        const char* const words[2][3] = { { "GOLD", "OF THE", "STEPPE" }, { "HARBOR", "LIGHT", "1840-1900" } };
        for (int i = 0; i < 3; ++i) text(m, f, 0, 7.6f - .8f * (float)i, std::min(.55f, .55f * 2.8f / textWidth(words[first ? 0 : 1][i], .55f)), words[first ? 0 : 1][i], pale, .52f, .55f);
        if (first) {                                   // a stag's collar of discs
            for (int k = 0; k < 9; ++k) { const float a = PI * ((float)k / 8.0f * 1.2f - .6f) + PI; ring(m, f, std::sin(a) * 1.05f, 11.7f + std::cos(a) * 1.05f, .10f, .20f, .52f, .56f, gold, 8); }
            disc(m, f, 0, 12.0f, .42f, .55f, gold, 14);
        } else {                                       // a sun over three waves
            disc(m, f, 0, 12.1f, .7f, .545f, Vec3(.75f, .48f, .16f), 18);
            for (int k = 0; k < 3; ++k) for (int j = 0; j < 6; ++j) bar(m, f, -1.4f + .47f * (float)j, 10.6f - .45f * (float)k + (j & 1 ? .16f : 0), -.93f + .47f * (float)j, 10.6f - .45f * (float)k + (j & 1 ? 0 : .16f), .05f, .52f, .56f, pale);
        }
    }

    void glassHall() {
        // Two unequal slopes on steel frames 3.6 m apart, the high side to the north.
        const float a0 = kBackA, a1 = kGlassA, w0 = -22.0f, w1 = 22.0f, ridge = 6.0f, top = 15.5f, low = 5.0f;
        struct Plane { Vec3 p, q, r, t; };                 // foot, foot, head, head
        const Plane planes[4] = {
            { s.at(a0, w0, .5f), s.at(a1, w0, .5f), s.at(a1, w0, low), s.at(a0, w0, low) },
            { s.at(a0, w0, low), s.at(a1, w0, low), s.at(a1, ridge, top), s.at(a0, ridge, top) },
            { s.at(a0, ridge, top), s.at(a1, ridge, top), s.at(a1, w1, .5f + 4.0f), s.at(a0, w1, .5f + 4.0f) },
            { s.at(a0, w1, .5f), s.at(a1, w1, .5f), s.at(a1, w1, 4.5f), s.at(a0, w1, 4.5f) } };
        const Vec3 outs[4] = { kSouth, kUp + kSouth * .5f, kUp + kNorth * .5f, kNorth };
        const int nu = 14;
        for (int k = 0; k < 4; ++k) {
            const Plane& P = planes[k];
            const int nv = std::max(2, (int)(length(P.t - P.p) / 2.6f));
            const Vec3 n = normalize(cross(P.q - P.p, P.t - P.p)) * (dot(cross(P.q - P.p, P.t - P.p), outs[k]) > 0 ? 1.0f : -1.0f);
            for (int i = 0; i < nu; ++i)
                for (int j = 0; j < nv; ++j) {
                    const float u = (float)i / (float)nu, U = (float)(i + 1) / (float)nu, v = (float)j / (float)nv, V = (float)(j + 1) / (float)nv;
                    auto at = [&](float x, float y) { return lerp(lerp(P.p, P.q, x), lerp(P.t, P.r, x), y); };
                    const bool lit = s.rnd() < .28f;
                    facing(lit ? s.body.glow : metal, n, at(u, v), at(U, v), at(U, V), at(u, V), lit ? kLitRoom : kPaneTint * (.85f + .3f * s.rnd()));
                }
            for (int i = 0; i <= nu; ++i) { const float u = (float)i / (float)nu; beam(metal, lerp(P.p, P.q, u) + n * .06f, lerp(P.t, P.r, u) + n * .06f, .10f, kSteel); }
            for (int j = 0; j <= nv; ++j) { const float v = (float)j / (float)nv; for (int h = 0; h < 2; ++h) beam(s.fineAt(lerp(P.p, P.q, .25f + .5f * (float)h), NySkin::Brushed), lerp(P.p, P.t, v) + (P.q - P.p) * (.5f * (float)h) + n * .05f, lerp(P.p, P.t, v) + (P.q - P.p) * (.5f * (float)(h + 1)) + n * .05f, .05f, kSteel); }
        }
        // The gable to the court, with doors.
        const Face e(s.at(a1, 0), kEast);                  // its u runs north
        auto height = [&](float w) { return w < ridge ? lerpf(low, top, (w - w0) / (ridge - w0)) : lerpf(top, 4.5f, (w - ridge) / (w1 - ridge)); };
        const float dir = e.u.z;
        const int n = 16;
        for (int i = 0; i < n; ++i) {
            const float x0 = lerpf(w0, w1, (float)i / (float)n), x1 = lerpf(w0, w1, (float)(i + 1) / (float)n);
            const bool split = x0 < ridge && x1 > ridge + .01f;
            if (split) { tri(metal, kEast, e.at(dir * x0, height(x0)), e.at(dir * ridge, top), e.at(dir * x1, height(x1)), kPaneTint); }
            const float foot = std::fabs(.5f * (x0 + x1)) < 2.8f ? kGlassDoor : .5f;
            facing(metal, kEast, e.at(dir * x0, foot), e.at(dir * x1, foot), e.at(dir * x1, height(x1)), e.at(dir * x0, height(x0)), kPaneTint);
            beam(metal, e.at(dir * x0, 0, .05f), e.at(dir * x0, height(x0), .05f), .09f, kSteel);
        }
        beam(metal, e.at(dir * w1, 0, .05f), e.at(dir * w1, height(w1), .05f), .09f, kSteel);
        for (float y : { 3.0f, 5.6f, 8.2f, 10.8f, 13.2f }) {
            const float x0 = y < low ? w0 : lerpf(w0, ridge, (y - low) / (top - low)), x1 = y < 4.5f ? w1 : lerpf(w1, ridge, (y - 4.5f) / (top - 4.5f));
            beam(metal, e.at(dir * x0, y, .06f), e.at(dir * x1, y, .06f), .06f, kSteel);
        }
        for (float q : { -1.0f, 1.0f }) for (float x : { .15f, 2.85f }) slab(metal, e, q * x - .06f, q * x + .06f, 0, kGlassDoor, 0, .18f, kSteel * 1.4f);
        slab(s.midAt(e.o, NySkin::Brushed), e, -4, 4, 3.0f, 3.2f, 0, 2.4f, kSteel);      // canopy
        s.light(e.at(0, 2.8f, 1.6f), 200, 15);
        text(s.midAt(e.o, NySkin::Metal), e, 0, 3.4f, .42f, "SCULPTURE COURT", Vec3(.6f, .6f, .58f), .1f, .16f);
        sweep(stone, { s.at(a0, w0), s.at(a1, w0), s.at(a1, -3.0f) }, false, 0, { { .25f, 0 }, { .25f, .5f }, { -.1f, .55f } }, kGranite);
        sweep(stone, { s.at(a1, 3.0f), s.at(a1, w1), s.at(a0, w1) }, false, 0, { { .25f, 0 }, { .25f, .5f }, { -.1f, .55f } }, kGranite);
        s.solid(a0, a1, w0, w1, 0, kGlassFloor);
        s.solid(a0, a1, w0, w0 + .3f, 0, low, Surface::Glass);
        s.solid(a0, a1, w1 - .3f, w1, 0, 4.5f, Surface::Glass);
        for (float q : { -1.0f, 1.0f }) s.solid(a1 - .15f, a1 + .15f, std::min(q * 2.75f, q * w1), std::max(q * 2.75f, q * w1), 0, 6.0f, Surface::Glass);
        s.solid(a1 - .1f, a1 + .1f, -.15f, .15f, 0, kGlassDoor, Surface::Metal);
        s.solid(a1 - .15f, a1 + .15f, -2.75f, 2.75f, kGlassDoor, 6.0f, Surface::Glass);
        s.backing(a0, a1, w0 + .1f, w1 - .1f, .03f, 1.0f);
    }

    void court() {
        const Vec3 gravel(.44f, .40f, .33f);
        s.paving(kGlassA + .3f, s.len - .6f, -29.5f, 29.5f, gravel, 0.035f, NySkin::Gravel);
        s.lawn(205, 231, -28, -12); s.lawn(205, 231, 12, 28);
        // A still pool with a bronze ring standing in it.
        const Vec3 c = s.at(218, 0);
        const std::vector<Vec3> pool = rect(c - Vec3(7, 0, 4.2f), c + Vec3(7, 0, 4.2f));
        sweep(s.midAt(c, NySkin::Granite), pool, true, 0, { { .3f, 0 }, { .3f, .42f }, { -.3f, .42f }, { -.3f, .2f } }, kGranite);
        lid(s.midAt(c, NySkin::Metal), offset(pool, true, -.3f), .30f, kWaterTint);
        s.solid(211, 225, -4.4f, 4.4f, 0, .42f);
        Mesh& bronze = s.midAt(c, NySkin::Metal);
        for (int i = 0; i < 28; ++i) {                    // it twists once on its way round
            auto at = [&](int k, float r) { const float a = TWO_PI * (float)k / 28.0f; const Vec3 d(std::sin(a), -std::cos(a), 0); const Vec3 off = d * (std::cos(a * .5f) * r) + Vec3(0, 0, 1) * (std::sin(a * .5f) * r); return c + kUp * 2.5f + d * 1.9f + off; };
            const Vec3 a = at(i, -.42f), b = at(i, .42f), q = at(i + 1, .42f), r = at(i + 1, -.42f), n = cross(b - a, r - a);
            facing(bronze, n, a, b, q, r, kBronze * 1.7f);
            facing(bronze, -n, a, b, q, r, kBronze * 1.5f);
        }
        s.statue(s.at(208.5f, -20), kEast, 1.0f, 2.3f, Pose::Reaching, kBronze, "DAWN");
        s.statue(s.at(208.5f, 20), kEast, 1.0f, 2.3f, Pose::Reading, kVerdigris * .8f, "THE CLERK");
        // Cut steel leaves, and three stones balanced on each other.
        const Vec3 leaf = s.at(222, 20);
        for (int i = 0; i < 5; ++i) {
            const float a = 1.25f * (float)i, h = 2.2f + .5f * (float)i;
            const Vec3 d(std::sin(a), 0, std::cos(a)), w(d.z, 0, -d.x);
            block(s.midAt(leaf, NySkin::Metal), leaf + d * .7f + kUp * (.5f * h), w * (.6f - .06f * (float)i), kUp * (.5f * h) + d * (.12f * h), cross(w, normalize(kUp + d * .24f)) * .03f, i & 1 ? Vec3(.50f, .09f, .05f) : Vec3(.55f, .13f, .06f));
        }
        s.solid(220.8f, 223.2f, 18.8f, 21.2f, 0, 3.5f, Surface::Metal);
        const Vec3 cairn = s.at(222, -20);
        float y = 0;
        for (int i = 0; i < 6; ++i) {                     // slabs as they came from the quarry, each turned on the last
            const float a = .9f * (float)i, h = .22f + .07f * (float)((i * 5) % 4), k = 1.35f - .16f * (float)i;
            block(s.midAt(cairn, NySkin::Granite), cairn + Vec3(.12f * std::sin(a * 2), y + h, .1f * std::cos(a)), Vec3(std::cos(a), 0, std::sin(a)) * k, kUp * h, Vec3(-std::sin(a), 0, std::cos(a)) * (k * .62f), kGranite * (i & 1 ? 1.25f : .85f));
            y += 2 * h;
        }
        s.solid(220.8f, 223.2f, -21, -19, 0, 3.4f);
        for (float q : { -1.0f, 1.0f }) {
            for (float a : { 214.0f, 228.0f }) s.tree(s.at(a, q * 24.5f), 9.0f, 2.8f);
            for (float a : { 207.0f, 229.0f }) s.lampPost(s.at(a, q * 10.5f), 3.6f);
            for (float a : { 214.0f, 221.0f }) s.bench(s.at(a, q * 9.6f), q > 0 ? kSouth : kNorth);
            s.hedge(206, 230, std::min(q * 12.4f, q * 13.2f), std::max(q * 12.4f, q * 13.2f), .7f);
            const float e = s.len - .5f;
            for (int k = 0; k < 2; ++k) s.fence(s.at(e, q * (3.0f + 13.2f * (float)k)), s.at(e, q * (3.0f + 13.2f * (float)(k + 1))), 2.2f, false);
            urn(s.midAt(s.at(e, q * 2.6f), NySkin::Stone), s.at(e, q * 2.6f, 2.3f), .9f, kStone);
            box(s.midAt(s.at(e, q * 2.6f), NySkin::Stone), s.at(e, q * 2.6f, 1.15f), Vec3(.42f, 1.15f, .42f), kStone);
            s.solid(e - .42f, e + .42f, q * 2.6f - .42f, q * 2.6f + .42f, 0, 3.0f);
            // The narrow yards along the block: grass, a clipped hedge, small trees.
            for (float a = 36; a < 196; a += 40) {
                const float a1 = std::min(a + 39.0f, 197.0f), in = a >= kBackA - 5 ? 24.0f : 26.9f;
                s.lawn(a, a1, std::min(q * in, q * 29.9f), std::max(q * in, q * 29.9f));
                s.hedge(a + .5f, a1 - .5f, std::min(q * 29.0f, q * 29.7f), std::max(q * 29.0f, q * 29.7f), .7f);
            }
            for (float a = 152; a < 198; a += 9) s.tree(s.at(a, q * 26.6f), 6.5f, 1.8f);
        }
    }

    void forecourt() {
        const Vec3 slabs(.42f, .38f, .32f);
        s.paving(0, 25.5f, -29.8f, 29.8f, slabs);
        s.joints(0, 15, -29.8f, 29.8f, 3.4f, slabs * .72f);
        for (float q : { -1.0f, 1.0f }) {
            // Long basins either side of the steps, jets in a row.
            const Vec3 c = s.at(12.5f, q * 24.6f);
            const std::vector<Vec3> r = rect(c - Vec3(7.5f, 0, 3.4f), c + Vec3(7.5f, 0, 3.4f));
            Mesh& m = s.midAt(c, NySkin::Stone);
            sweep(m, r, true, 0, { { .25f, 0 }, { .25f, .15f }, { .05f, .2f }, { .05f, .45f }, { .18f, .5f }, { .18f, .62f }, { -.35f, .62f }, { -.35f, .3f } }, kGranite * 1.1f);
            lid(s.midAt(c, NySkin::Metal), offset(r, true, -.35f), .46f, kWaterTint);
            for (int i = 0; i < 9; ++i) {
                const Vec3 p = c + Vec3(-6.0f + 1.5f * (float)i, .46f, 0);
                const float h = 1.6f + 1.4f * std::sin(PI * ((float)i + .5f) / 9.0f);
                Mesh& jet = s.tinyAt(p, NySkin::Plaster);
                rod(jet, p, p + kUp * h, .05f, .03f, Vec3(.62f, .70f, .72f), 6);
                for (int k = 0; k < 5; ++k) { const float a = TWO_PI * (float)k / 5.0f; rod(jet, p + kUp * h, p + Vec3(std::sin(a) * .35f, h * .45f, std::cos(a) * .35f), .02f, .012f, Vec3(.62f, .70f, .72f), 4); }
            }
            s.solid(c.x - s.b.x0 - 7.6f, c.x - s.b.x0 + 7.6f, q * 24.6f - 3.5f, q * 24.6f + 3.5f, 0, .62f);
            for (float a : { 9.0f, 13.0f }) s.bench(s.at(a, q * 19.4f), kWest);
            s.kiosk(s.at(2.7f, q * 20.0f), kWest, q > 0 ? "ICES" : "HOT NUTS", q > 0 ? Vec3(.10f, .22f, .30f) : Vec3(.30f, .09f, .07f));
            s.cafeTable(s.at(4.2f, q * 9.8f), Vec3(.12f, .24f, .32f));
            s.cafeTable(s.at(8.0f, q * 11.6f), Vec3(.45f, .12f, .08f), false);
            s.treePit(s.at(2.0f, q * 28.0f), 7.5f, 2.2f);
            s.flag(s.at(6.0f, q * 6.0f), 11.0f, q > 0 ? Vec3(.42f, .05f, .06f) : Vec3(.05f, .14f, .32f), Vec3(.72f, .68f, .58f));
            s.out.solid(s.at(6.0f, q * 6.0f, 2.0f), Vec3(.12f, 2.0f, .12f), Surface::Metal);
            // Beds that close the gap between basin and building.
            s.hedge(21.0f, 25.0f, std::min(q * 21.0f, q * 28.0f), std::max(q * 21.0f, q * 28.0f), .8f);
            s.lampPost(s.at(28.6f, q * 24.0f), 3.8f, 2);
        }
        s.bollards(s.at(.4f, -26), s.at(.4f, 26), 2.48f);
    }
};
} // namespace

void museum(const NewYork& city, NyDetail& out) {
    Site s(city, NySite::Museum, out);
    Museum m(s);
    m.steps();
    m.portico();
    m.flank();
    m.glassHall();
    m.court();
    m.forecourt();
    s.name("Ashgrove Museum of Art", s.at(80, 0));
    s.done();
}

} // namespace nyb
} // namespace pm
