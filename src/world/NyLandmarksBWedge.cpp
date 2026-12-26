// The Halloran Building, 1903: twenty-one storeys on a steel frame, on the sharp
// corner that the old post road cuts from the grid. Rusticated limestone below,
// twelve floors of terracotta with shallow oriels, arches and a heavy cornice on top.
// The road itself is a lane for walking now, with a triangular square before the prow
// and a garden behind.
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
const Vec3 kLime(.58f, .53f, .44f), kTerra(.60f, .51f, .38f), kTerraDark(.47f, .39f, .28f), kSash(.10f, .16f, .12f);

using namespace flatiron;

struct Wedge {
    Site& s;
    Mesh& stone;
    Mesh& metal;
    explicit Wedge(Site& site) : s(site), stone(site.big(NySkin::Stone)), metal(site.big(NySkin::Metal)) {}

    std::vector<Vec3> plan(float inset, float prow = kProwR, int prowParts = 7) const {
        std::vector<Vec3> p = outlineOf(inset, prow, prowParts);
        for (Vec3& q : p) q = s.at(q.x, q.z);
        return p;
    }

    // Three shallow three-sided oriels on each of the long walls.
    std::vector<Vec3> withOriels(const std::vector<Vec3>& p) const {
        std::vector<Vec3> out;
        for (size_t i = 0; i < p.size(); ++i) {
            const Vec3 a = p[i], b = p[(i + 1) % p.size()];
            out.push_back(a);
            const float run = length(b - a);
            if (run < 40.0f) continue;
            const Face f = Face::between(a, b);
            for (float t : { 0.2f, 0.5f, 0.8f }) {
                const float u = t * run;
                for (const P2& q : { P2{ -4.0f, 0 }, P2{ -3.0f, .8f }, P2{ 3.0f, .8f }, P2{ 4.0f, 0 } }) out.push_back(f.at(u + q.x, 0, q.y));
            }
        }
        return out;
    }

    struct Style {
        float bay, w, sill, head, point, reveal;
        Vec3 wall;
        bool rustic, carved, shop, attic = false;
    };
    // One storey all the way round. Returns nothing: what it builds is its own.
    void storey(const std::vector<Vec3>& p, float y0, float y1, const Style& st) {
        for (size_t i = 0; i < p.size(); ++i) {
            const Vec3 a = p[i], b = p[(i + 1) % p.size()];
            const Face f = Face::between(a, b);
            const float run = length(b - a);
            const bool prow = run < 1.25f && a.x < s.b.x0 + 70.0f;
            if (run < 1.6f && !(prow && (i & 1))) { panel(stone, f, 0, run, y0, y1, 0, st.wall); continue; }
            // The two entrances take a piece out of the row of shop windows.
            std::vector<P2> parts{ { 0, run } };
            if (st.shop && run > 40.0f) {
                const float u = dot(s.at(f.n.z < 0 ? kSouthDoorA : kLaneDoorA, f.n.z < 0 ? kSouthW : laneW(kLaneDoorA)) - f.o, f.u);
                pierced(stone, f, u - 3.4f, u + 3.4f, y0, y1, Open{ u, y0, kDoorTop, kDoorHalf, -1 }, .5f, st.wall);
                parts = { { 0, u - 3.4f }, { u + 3.4f, run } };
            }
            for (const P2& q : parts) {
                const int n = std::max(1, (int)std::lround((q.y - q.x) / st.bay));
                const float step = (q.y - q.x) / (float)n, w = std::min(st.w, prow ? 0.33f * run : 0.31f * step);
                for (int k = 0; k < n; ++k) {
                    const float u = q.x + step * ((float)k + 0.5f), door = st.attic && run > 30.0f ? dot(s.at(f.n.z < 0 ? kAtticSouthDoorA : kAtticLaneDoorA, 0) - f.o, f.u) : -99.0f;
                    if (std::fabs(u - door) < .5f * step) { pierced(stone, f, u - .5f * step, u + .5f * step, y0, y1, Open{ u, y0, y0 + st.head, w, -1 }, st.reveal, st.wall); continue; }
                    window(f, u - .5f * step, u + .5f * step, y0, y1, Open{ u, y0 + st.sill, y0 + st.head, w, st.point }, st);
                }
            }
        }
    }

    void window(const Face& f, float u0, float u1, float y0, float y1, const Open& o, const Style& st) {
        pierced(stone, f, u0, u1, y0, y1, o, st.reveal, st.wall, 4);
        const bool lit = s.rnd() < (st.shop ? 0.5f : 0.22f);
        infill(lit ? s.body.glow : metal, f, o, -st.reveal, lit ? kLitRoom : kGlass * (0.8f + 0.5f * s.rnd()), 4);
        const Vec3 at = f.at(o.u, o.spring);
        Mesh& m = s.fineAt(at, NySkin::Stone);
        Mesh& sash = s.fineAt(at, NySkin::Metal);
        const float mid = lerpf(o.y0, o.spring, st.shop ? 0.78f : 0.5f);
        panel(sash, f, o.u - o.w, o.u + o.w, mid - 0.04f, mid + 0.04f, -st.reveal + 0.05f, kSash);
        if (st.shop) for (float q : { -0.33f, 0.33f }) slab(sash, f, o.u + q * o.w - 0.03f, o.u + q * o.w + 0.03f, o.y0, o.spring, -st.reveal, -st.reveal + 0.09f, kSash);
        slab(m, f, o.u - o.w - 0.14f, o.u + o.w + 0.14f, o.y0 - 0.2f, o.y0, 0, 0.16f, kLime);
        if (st.rustic) {
            // Channelled courses on the piers either side of the opening.
            const int courses = (int)std::lround((y1 - y0) / 0.62f);
            const float h = (y1 - y0) / (float)courses;
            for (int c = 0; c < courses; ++c)
                for (const P2& q : { P2{ u0 + .03f, o.u - o.w - .04f }, P2{ o.u + o.w + .04f, u1 - .03f } }) {
                    const float y = y0 + h * (float)c;
                    if (q.y - q.x < 0.1f) continue;
                    panel(m, f, q.x, q.y, y + .05f, y + h - .05f, 0.09f, st.wall);
                    facing(m, -kUp, f.at(q.x, y + .05f), f.at(q.y, y + .05f), f.at(q.y, y + .05f, .09f), f.at(q.x, y + .05f, .09f), st.wall);
                }
            if (st.point < 0) slab(m, f, o.u - .16f, o.u + .16f, o.spring, o.spring + .5f, 0, .17f, kLime);      // keystone
        } else surround(m, f, o, 0.02f, 0.15f, 0, 0.08f, kTerraDark, 4);
        if (st.carved && u1 - u0 > 2.0f) {                                     // spandrel: a boss between two swags
            const float y = 0.5f * (o.spring + 0.15f + y1);
            disc(m, f, o.u, y, .23f, .06f, kTerraDark, 6);
            for (float q : { -1.0f, 1.0f }) bar(m, f, o.u + q * .25f, y + .1f, o.u + q * .72f, y - .06f, .05f, 0, .06f, kTerraDark);
        }
    }

    void tower() {
        const std::vector<Vec3> p = plan(0), bays = withOriels(p);
        const Style shop{ 3.9f, 1.35f, .75f, 4.6f, -1, .45f, kLime, true, false, true };
        const Style base{ 2.9f, .78f, .8f, 3.0f, -1, .42f, kLime, true, false, false };
        const Style round{ 2.9f, .78f, .8f, 2.25f, 0, .42f, kLime, true, false, false };
        const Style shaft{ 2.9f, .74f, .85f, 3.0f, -1, .3f, kTerra, false, true, false };
        const Style arch{ 2.9f, .86f, .7f, 6.4f, 0, .55f, kTerra, false, false, false };
        const std::vector<P2> string{ { 0, 0 }, { .2f, .16f }, { .2f, .32f }, { 0, .4f } };

        storey(p, 0, 6.0f, shop);
        storey(p, 6.0f, 9.9f, base);
        storey(p, 9.9f, 13.6f, base);
        storey(p, 13.6f, 17.2f, round);
        sweep(stone, p, true, 0, { { .28f, 0 }, { .28f, .45f }, { .10f, .62f } }, kGranite);
        sweep(stone, p, true, 5.55f, corniceProfile(.65f, .5f), kLime);
        sweep(stone, p, true, 16.7f, corniceProfile(.9f, .7f), kLime);

        float y = 17.2f;
        for (int k = 0; k < 12; ++k, y += 3.9f) {
            const bool out = k > 0 && k < 11;
            const std::vector<Vec3>& walk = out ? bays : p;
            storey(walk, y, y + 3.9f, shaft);
            for (size_t i = 0; i < walk.size(); ++i) {
                const Vec3 a = walk[i], b = walk[(i + 1) % walk.size()];
                sweep(s.fineAt(a, NySkin::Stone), { a, b }, false, y + 3.68f, string, kTerraDark);
            }
        }
        // Under and over the oriels: a moulded foot, a leaning cap.
        for (size_t i = 0; i < p.size(); ++i) {
            const Vec3 a = p[i], b = p[(i + 1) % p.size()];
            const float run = length(b - a);
            if (run < 40.0f) continue;
            const Face f = Face::between(a, b);
            for (float t : { 0.2f, 0.5f, 0.8f }) {
                const float u = t * run, lo = 17.2f + 3.9f, hi = lo + 39.0f;
                for (int end = 0; end < 2; ++end) {
                    const float at = end ? hi : lo, tip = end ? hi + 1.1f : lo - 1.3f;
                    const Vec3 dir = f.n + kUp * (end ? 1.0f : -1.0f);
                    facing(stone, dir, f.at(u - 3, at, .8f), f.at(u + 3, at, .8f), f.at(u + 3, tip, 0.01f), f.at(u - 3, tip, 0.01f), kTerraDark);
                    for (float q : { -1.0f, 1.0f }) tri(stone, dir + f.u * q, f.at(u + q * 3, at, .8f), f.at(u + q * 4, at, 0), f.at(u + q * 3, tip, .01f), kTerraDark);
                }
            }
        }
        // The crown: a floor of small windows, two storeys of arches, a frieze.
        storey(p, y, y + 4.0f, shaft);
        sweep(stone, p, true, y + 3.6f, corniceProfile(.8f, .75f), kTerra);
        storey(p, y + 4.0f, y + 12.0f, arch);
        for (size_t i = 0; i < p.size(); ++i) {
            const Vec3 a = p[i], b = p[(i + 1) % p.size()];
            const Face f = Face::between(a, b);
            const float run = length(b - a);
            if (run < 1.6f) continue;
            const int n = std::max(1, (int)std::lround(run / 2.9f));
            for (int k = 0; k <= n; ++k) {                // attached columns between the arches
                const float u = run * (float)k / (float)n;
                Mesh& m = s.fineAt(f.at(u, 0), NySkin::Stone);
                const Vec3 c = f.at(u, y + 4.6f, .12f);
                lathe(m, c, { { .30f, 0 }, { .30f, .25f }, { .2f, .4f }, { .19f, 1.6f }, { .24f, 1.7f }, { .19f, 1.8f }, { .17f, 5.0f }, { .32f, 5.6f }, { .32f, 5.8f } }, kTerraDark, 6);
                ball(m, f.at(u, y + 11.4f, .16f), Vec3(.27f, .33f, .27f), kTerraDark, 4, 6);     // lions' heads
            }
        }
        storey(p, y + 12.0f, y + 16.0f, shaft);
        const float top = y + 16.0f;
        sweep(stone, p, true, top - .2f, { { 0, 0 }, { .15f, .1f }, { .25f, .5f }, { .3f, .9f }, { 1.45f, 1.05f }, { 1.5f, 1.4f }, { 1.62f, 1.5f }, { 1.95f, 2.1f }, { 1.95f, 2.3f }, { 0, 2.45f } }, kTerra);
        for (size_t i = 0; i < p.size(); ++i) {
            const Vec3 a = p[i], b = p[(i + 1) % p.size()];
            const Face f = Face::between(a, b);
            const float run = length(b - a);
            const int cells = std::max(1, (int)(run / 50.0f + .5f));
            for (int c = 0; c < cells; ++c) {
                const float u0 = run * (float)c / (float)cells, u1 = run * (float)(c + 1) / (float)cells;
                Mesh& m = s.fineAt(f.at(.5f * (u0 + u1), 0), NySkin::Stone);
                blocks(m, f, u0, u1, top + .3f, top + .85f, .2f, 1.35f, .34f, 1.25f, kTerraDark);
                blocks(m, f, u0, u1, top + .02f, top + .24f, .1f, .34f, .2f, .5f, kTerraDark);
                blocks(m, f, u0, u1, top + 2.55f, top + 3.35f, .3f, .55f, .24f, .6f, kTerra);
            }
        }
        const std::vector<Vec3> rail = offset(p, true, .43f);
        sweep(stone, rail, true, top + 2.25f, { { .2f, 0 }, { .2f, .3f }, { -.2f, .3f }, { -.2f, 0 } }, kTerra);
        sweep(stone, rail, true, top + 3.35f, { { -.2f, 0 }, { .2f, 0 }, { .2f, .22f }, { -.2f, .22f }, { -.2f, 0 } }, kTerra);
        lid(stone, p, top + 2.3f, kRoofDark);
        attic(top + 2.3f);
        wedgeSolids();
        s.backing(70.0f, 107.2f, kSouthW + .4f, -22.4f, .02f, 5.4f, { kWest });
    }

    // Boxes that step along the lane. `thick` > 0: only the wall, that deep; 0: all the
    // way to the south side. `out`: how much of a step stands out over the lane.
    void steps(float a0, float a1, int n, float inset, float thick, float y0, float y1, float out = .5f) {
        for (int i = 0; i < n; ++i) {
            const float x0 = lerpf(a0, a1, (float)i / (float)n), x1 = lerpf(a0, a1, (float)(i + 1) / (float)n), w = laneW(lerpf(x0, x1, out), inset);
            s.solid(x0, x1, thick > 0 ? w - thick : kSouthW + inset, w, y0, y1);
        }
    }
    void wedgeSolids() {
        // Lobby: walls with a door in two of them, and what lies behind them.
        steps(62.2f, 70.0f, 3, 0, 0, 0, 5.6f);
        steps(kLobbyA1, kEastA, 5, 0, 0, 0, 5.6f);
        const float t = .8f, cut = kDoorHalf * std::cos(kLaneTurn);
        s.solid(70.0f, kSouthDoorA - kDoorHalf, kSouthW, kSouthW + .5f, 0, 5.6f);
        s.solid(kSouthDoorA + kDoorHalf, kLobbyA1, kSouthW, kSouthW + .5f, 0, 5.6f);
        s.solid(kSouthDoorA - kDoorHalf, kSouthDoorA + kDoorHalf, kSouthW, kSouthW + .5f, kDoorTop, 5.6f);
        steps(70.0f, kLaneDoorA - cut, 11, 0, t, 0, 5.6f);
        steps(kLaneDoorA + cut, kLobbyA1, 5, 0, t, 0, 5.6f);
        steps(kLaneDoorA - cut, kLaneDoorA + cut, 1, 0, t, kDoorTop, 5.6f);
        // Between the lobby and the newspaper, and from there up to the roof: solid. A
        // step may stand out over the lane there, but no floor may be missing.
        steps(62.2f, kEastA, 12, 0, 0, 5.6f, kOffice, 1.0f);
        steps(62.2f, kEastA, 12, 0, 0, kOfficeTop, kRoof, 1.0f);
        s.solid(62.2f, 66.4f, kSouthW, laneW(66.4f), kOffice, kOfficeTop);
        s.solid(66.4f, kEastA, kSouthW, kSouthW + .5f, kOffice, kOfficeTop);
        s.solid(kEastA - .5f, kEastA, kSouthW, laneW(kEastA), kOffice, kOfficeTop);
        steps(66.4f, kEastA, 18, 0, t, kOffice, kOfficeTop);
        // On the roof the balustrade, and the attic behind it: a room between two solids.
        const float rail = kRoof + 1.25f;
        s.solid(62.2f, 64.6f, kSouthW, laneW(64.6f), kRoof, rail);
        s.solid(64.6f, kEastA, kSouthW - .3f, kSouthW + .15f, kRoof, rail);
        s.solid(kEastA - .15f, kEastA + .3f, kSouthW, laneW(kEastA), kRoof, rail);
        steps(64.6f, kEastA, 18, -.2f, .6f, kRoof, rail);
        const float y1 = kRoof + 3.7f, in = kSouthW + kAtticIn;
        steps(71.5f, kBarA0, 3, kAtticIn, 0, kRoof, y1);
        steps(kBarA1, kEastA - kAtticIn, 4, kAtticIn, 0, kRoof, y1);
        const float ds = atticDoor(true), dl = atticDoor(false), h = .72f, c = h * std::cos(kLaneTurn);
        s.solid(kBarA0, ds - h, in, in + .3f, kRoof, y1);
        s.solid(ds + h, kBarA1, in, in + .3f, kRoof, y1);
        s.solid(ds - h, ds + h, in, in + .3f, kRoof + 2.4f, y1);
        steps(kBarA0, dl - c, 5, kAtticIn, .6f, kRoof, y1);
        steps(dl + c, kBarA1, 6, kAtticIn, .6f, kRoof, y1);
        steps(dl - c, dl + c, 1, kAtticIn, .6f, kRoof + 2.4f, y1);
    }

    void attic(float y) {
        // The twenty-first floor stands back behind the balustrade; studios with
        // skylights, the lift house and the tank on its legs.
        const std::vector<Vec3> p = plan(3.6f, 1.2f, 4);
        const Style st{ kWindowBay, .8f, .7f, 2.4f, -1, .22f, kTerra, false, false, false, true };
        storey(p, y, y + 3.6f, st);
        sweep(stone, p, true, y + 3.3f, corniceProfile(.5f, .45f), kTerraDark);
        lid(stone, p, y + 3.75f, kRoofDark);
        const float r = y + 3.75f;
        const Vec3 lift = s.at(112, -18, r);
        box(s.big(NySkin::Brick), lift + kUp * 2.2f, Vec3(4.0f, 2.2f, 3.2f), Vec3(.42f, .30f, .20f), &kRoofDark);
        for (float a : { 92.0f, 98.0f }) {
            const Vec3 c = s.at(a, -22.0f, r);
            const Face f(c + kNorth * 1.6f, kNorth);
            facing(metal, kNorth + kUp, f.at(-2, .4f), f.at(2, .4f), f.at(2, 1.9f, -2.2f), f.at(-2, 1.9f, -2.2f), kGlass);
            facing(metal, kSouth, f.at(-2, 0, -2.2f), f.at(2, 0, -2.2f), f.at(2, 1.9f, -2.2f), f.at(-2, 1.9f, -2.2f), kIron * 2.0f);
            for (float q : { -1.0f, 1.0f }) tri(metal, f.u * q, f.at(q * 2, .4f), f.at(q * 2, .2f, -2.2f), f.at(q * 2, 1.9f, -2.2f), kIron * 2.0f);
            panel(metal, f, -2, 2, 0, .4f, 0, kIron * 2.0f);
        }
        const Vec3 t = s.at(104, -21, r);
        for (float x : { -1.3f, 1.3f }) for (float z : { -1.3f, 1.3f }) {
            beam(metal, t + Vec3(x, 0, z), t + Vec3(x, 4.2f, z), .1f, kIron);
            beam(metal, t + Vec3(x, .2f, z), t + Vec3(-x, 4.0f, z), .04f, kIron);
        }
        box(s.big(NySkin::Wood), t + kUp * 4.3f, Vec3(1.8f, .12f, 1.8f), kOak);
        lathe(s.big(NySkin::Wood), t + kUp * 4.4f, { { 1.75f, 0 }, { 1.7f, 3.6f }, { 1.95f, 3.6f }, { .1f, 5.0f }, { 0, 5.1f } }, Vec3(.26f, .17f, .10f), 18);
        for (float h : { .4f, 1.3f, 2.3f, 3.2f }) lathe(s.fineAt(t, NySkin::Ironwork), t + kUp * (4.4f + h), { { 1.72f, 0 }, { 1.78f, .02f }, { 1.78f, .08f }, { 1.70f, .1f } }, kIron, 18);
        const Vec3 pole = s.at(66.5f, kSouthW + 2.6f, y);
        rod(metal, pole, pole + kUp * 11.0f, .11f, .05f, Vec3(.6f, .6f, .57f), 8);
        ball(metal, pole + kUp * 11.1f, Vec3(.2f, .2f, .2f), Vec3(.55f, .40f, .12f), 5, 8);
        s.flag(pole, 11.0f, Vec3(.09f, .16f, .34f), Vec3(.68f, .62f, .50f));
    }

    // One of the two doors, always open: a pair of columns, an entablature with the name on it.
    void entrance(const Face& f) {
        slab(stone, f, -3.4f, -2.2f, 0, 5.6f, 0, 1.0f, kLime);
        slab(stone, f, 2.2f, 3.4f, 0, 5.6f, 0, 1.0f, kLime);
        for (float q : { -1.75f, 1.75f }) column(s.fineAt(f.o, NySkin::Stone), f.at(q, 0, .72f), .33f, 4.7f, Order::Corinthian, kLime, 12);
        slab(stone, f, -3.4f, 3.4f, 4.7f, 5.6f, 0, 1.08f, kLime);
        for (float q : { -1.75f, 1.75f }) s.out.solid(f.at(q * 1.35f, 2.8f, .6f), Vec3(.9f, 2.8f, .5f));
        sweep(stone, { f.at(-3.4f, 0), f.at(-3.4f, 0, 1.08f), f.at(3.4f, 0, 1.08f), f.at(3.4f, 0) }, false, 5.6f, corniceProfile(.5f, .4f), kLime);
        facing(stone, kUp, f.at(-3.4f, 6.1f), f.at(3.4f, 6.1f), f.at(3.4f, 6.1f, 1.08f), f.at(-3.4f, 6.1f, 1.08f), kLime);
        raking(stone, f, -3.7f, 3.7f, 6.1f, 7.6f, .3f, 0, 1.3f, kLime);
        gable(stone, f, -3.4f, 3.4f, 6.1f, 7.5f, .9f, kTerraDark);
        disc(s.fineAt(f.o, NySkin::Patina), f, 0, 6.65f, .38f, .93f, kVerdigris, 12);
        text(s.fineAt(f.o, NySkin::Metal), f, 0, 4.95f, .42f, "HALLORAN BUILDING", Vec3(.50f, .36f, .12f), 1.08f, 1.13f);
        // Over the opening a pane in brass.
        slab(metal, f, -1.45f, 1.45f, kDoorTop, 4.6f, .05f, .12f, kGlass);
        for (float q : { -.7f, .7f }) slab(metal, f, q - .06f, q + .06f, kDoorTop, 4.6f, .05f, .22f, kBronze * 2.0f);
        for (float q : { -1.51f, 1.51f }) slab(metal, f, q - .06f, q + .06f, 0, 4.6f, .05f, .22f, kBronze * 2.0f);
        for (float h : { kDoorTop + .04f, 4.55f }) slab(metal, f, -1.45f, 1.45f, h - .06f, h + .06f, .05f, .2f, kBronze * 2.0f);
        for (float q : { -2.8f, 2.8f }) s.wallLantern(f, q, 3.2f, 1.0f, .9f);
        text(s.tinyAt(f.o, NySkin::Metal), f, 0, 3.55f, .4f, "175", Vec3(.55f, .40f, .14f), .12f, .16f);
    }

    void groundFloor() {
        entrance(Face(s.at(kSouthDoorA, kSouthW), kSouth));
        entrance(Face(s.at(kLaneDoorA, laneW(kLaneDoorA)), Vec3(-std::sin(kLaneTurn), 0, std::cos(kLaneTurn))));
        // The glazed shop in front of the prow, iron and glass, one storey.
        const std::vector<Vec3> p = plan(0);
        const Vec3 c = s.at(61.5f, kSouthW + 2.35f);
        std::vector<Vec3> nose{ s.at(65.5f, laneW(65.5f) + .35f) };
        for (int i = 0; i <= 8; ++i) { const float t = lerpf(.5f * PI + kLaneTurn, 1.5f * PI, (float)i / 8.0f); nose.push_back(c + Vec3(std::cos(t), 0, std::sin(t)) * 2.6f); }
        nose.erase(nose.begin() + 1);
        nose.push_back(s.at(65.5f, kSouthW - .25f));
        const float h = 4.3f;
        for (size_t i = 0; i + 1 < nose.size(); ++i) {
            const Face f = Face::between(nose[i], nose[i + 1]);
            const float run = length(nose[i + 1] - nose[i]);
            slab(metal, f, 0, run, 0, .6f, 0, .05f, kSash);
            panel(metal, f, 0, run, .6f, h - .5f, -.04f, kGlass * 1.3f);
            slab(metal, f, 0, run, h - .5f, h, 0, .05f, kSash);
            Mesh& m = s.midAt(f.o, NySkin::Metal);
            slab(m, f, 0, run, 3.0f, 3.08f, -.04f, .03f, kSash);
            rod(m, nose[i], nose[i] + kUp * h, .06f, .06f, kSash, 6);
            if (run > 1.7f) slab(m, f, .5f * run - .04f, .5f * run + .04f, .6f, 3.0f, -.04f, .03f, kSash);
        }
        sweep(metal, nose, false, h, corniceProfile(.4f, .35f), kSash);
        lid(metal, nose, h + .35f, kVerdigris);
        const Face front(s.at(58.75f, kSouthW + 2.35f), kWest);
        text(s.midAt(front.o, NySkin::Plaster), front, 0, h - .4f, .3f, "PROW NEWS", Vec3(.75f, .66f, .40f), .1f, .2f);
        s.solid(59.0f, 63.0f, kSouthW, kSouthW + 4.7f, 0, h + .4f, Surface::Glass);
        box(s.mid.at(c).glow, c + kUp * (h - .55f), Vec3(1.4f, .04f, 1.0f), kLampWarm);
        s.light(s.at(57.9f, kSouthW + 2.4f, 3.4f), 160, 13);
        // Awnings and shop names along both sides.
        const Face south(s.at(0, kSouthW), kSouth);
        const Vec3 green(.07f, .20f, .13f), cream(.66f, .62f, .52f), wine(.30f, .06f, .07f);
        for (float a : { 72.0f, 80.0f, 104.0f, 112.0f }) s.awning(south, a - 1.7f, a + 1.7f, 4.9f, .9f, 1.15f, a < 90 ? green : wine, cream);
        const Face lane(s.at(kApexA, kSouthW), Vec3(-std::sin(kLaneTurn), 0, std::cos(kLaneTurn)));
        for (float u : { 26.0f, 34.0f, 58.0f, 66.0f }) s.awning(lane, -u - 1.7f, -u + 1.7f, 4.9f, .9f, 1.3f, u < 40 ? wine : green, cream);
        const char* const names[] = { "HATTER", "PRINTS", "SEEDS", "TEA ROOM" };
        const float at[] = { 76.0f, 108.0f, 30.0f, 62.0f };
        for (int i = 0; i < 4; ++i) {
            const Face& f = i < 2 ? south : lane;
            const float u = i < 2 ? at[i] : -at[i];
            slab(s.midAt(f.at(u, 0), NySkin::Wood), f, u - 1.7f, u + 1.7f, 4.85f, 5.45f, .1f, .2f, i & 1 ? wine : green);
            text(s.midAt(f.at(u, 0), NySkin::Plaster), f, u, 4.98f, .34f, names[i], Vec3(.72f, .62f, .36f), .2f, .24f);
            s.light(f.at(u, 4.3f, 1.4f), 130, 11);
        }
    }

    void clockPost(const Vec3& p) {
        Mesh& m = s.midAt(p, NySkin::Metal);
        const Vec3 paint(.06f, .11f, .08f);
        sweep(m, rect(p - Vec3(.42f, 0, .42f), p + Vec3(.42f, 0, .42f)), true, .14f, { { .1f, 0 }, { .1f, .2f }, { 0, .3f }, { 0, 1.0f }, { .08f, 1.1f }, { -.2f, 1.3f } }, paint);
        lathe(m, p, { { .22f, 1.3f }, { .28f, 1.45f }, { .16f, 1.6f }, { .14f, 3.4f }, { .24f, 3.55f }, { .13f, 3.7f }, { .12f, 4.1f }, { .34f, 4.45f } }, paint, 14);
        const Vec3 c = p + kUp * 5.15f;
        box(m, c, Vec3(.50f, .70f, .50f), paint);
        for (const Vec3& n : { kWest, kEast, kNorth, kSouth }) {
            const Face f(c + n * .5f, n);
            clockFace(m, m, s.mid.at(p).glow, f, 0, 0, .46f, .03f, 10.15f);
            raking(m, f, -.62f, .62f, .68f, 1.12f, .1f, -.5f, .1f, paint);
            gable(m, f, -.5f, .5f, .7f, 1.1f, .02f, paint);
            text(m, f, 0, -.63f, .09f, "HALLORAN", Vec3(.55f, .40f, .14f), 0, .03f);
        }
        spire(m, c + kUp * .95f, .32f, 1.2f, 4, paint, 0);
        ball(m, c + kUp * 2.2f, Vec3(.1f, .1f, .1f), Vec3(.55f, .40f, .14f), 4, 8);
        s.light(p + kUp * 4.2f + kWest * .7f, 160, 13);
        s.out.solid(p + kUp * 2.9f, Vec3(.45f, 2.9f, .45f), Surface::Metal);
    }

    void square() {
        // The bow tie's other half: a triangle of granite that narrows towards the prow.
        const float w0 = -24.5f, a0 = 8.0f, a1 = 51.0f, w1 = w0 + (a1 - a0) * std::tan(kLaneTurn) * 1.35f;
        const std::vector<Vec3> tri3{ s.at(a0, w0), s.at(a1, w0), s.at(a0, w1) };
        Mesh& pave = s.big(NySkin::Pavement);
        sweep(stone, tri3, true, 0, { { .2f, 0 }, { .2f, .14f }, { -.25f, .14f } }, kGranite);
        lid(pave, tri3, .13f, Vec3(.42f, .39f, .35f));
        auto edge = [&](float a) { return w1 + (w0 - w1) * (a - a0) / (a1 - a0); };
        for (float a = a0 + 2.6f; a < a1 - 3; a += 2.6f) lid(s.tinyAt(s.at(a, w0), NySkin::Pavement), rect(s.at(a - .07f, w0 + .3f), s.at(a + .07f, edge(a) - .4f)), .15f, Vec3(.25f, .24f, .22f));
        clockPost(s.at(20.0f, w0 + 9.5f));
        // Beds along the two long sides, with seats that face the clock.
        for (float a : { 14.0f, 25.0f, 36.0f }) {
            bed(a - 3.6f, a + 3.6f, w0 + 1.0f, w0 + 2.4f);
            s.bench(s.at(a - 1.8f, w0 + 3.1f, .14f), kNorth);
            s.bench(s.at(a + 1.8f, w0 + 3.1f, .14f), kNorth);
            s.tree(s.at(a, w0 + 1.7f), 7.5f, 2.1f);
        }
        bed(a0 + 1.0f, a0 + 2.4f, w0 + 5.0f, w0 + 12.0f);
        bed(a0 + 1.0f, a0 + 2.4f, w0 + 15.0f, w0 + 20.5f);
        for (float a : { 14.5f, 27.5f }) s.planter(s.at(a, edge(a) - 1.6f, .14f), .65f, .7f, kLime);
        for (float a : { 13.5f, 17.0f, 24.5f, 29.0f }) s.cafeTable(s.at(a, w0 + (a < 20 ? 14.0f : 6.6f), .14f), Vec3(.10f, .25f, .16f), a < 20 || a > 28);
        s.lampPost(s.at(41, w0 + 1.8f, .14f), 3.8f, 2);
        s.lampPost(s.at(12, w0 + 13.3f, .14f), 3.8f, 2);
        s.statue(s.at(30.5f, w0 + 4.9f, .14f) + Vec3(4.0f, 0, 0), kWest, 1.5f, 2.2f, Pose::Reading, kBronze, "THE SURVEYOR");
        s.bollards(s.at(2, 14), s.at(2, 28), 1.9f);
        s.bollards(s.at(2, -28), s.at(2, 8), 2.0f);
    }

    void bed(float a0, float a1, float w0, float w1) {
        const std::vector<Vec3> o = rect(s.at(a0, w0), s.at(a1, w1));
        Mesh& m = s.midAt(s.at(.5f * (a0 + a1), .5f * (w0 + w1)), NySkin::Stone);
        sweep(m, o, true, 0, { { 0, 0 }, { 0, .5f }, { .06f, .52f }, { .06f, .6f }, { -.2f, .6f }, { -.2f, .5f } }, kLime);
        lid(m, offset(o, true, -.2f), .52f, Vec3(.09f, .06f, .04f));
        const Vec3 bloom[3] = { { .50f, .10f, .12f }, { .62f, .48f, .12f }, { .42f, .24f, .48f } };
        const bool along = a1 - a0 > w1 - w0;
        const int n = (int)(std::max(a1 - a0, w1 - w0) / .5f);
        for (int i = 0; i < n; ++i) {
            const float t = ((float)i + .5f) / (float)n, side = (i & 1 ? .24f : -.24f);
            const Vec3 q = along ? s.at(lerpf(a0 + .3f, a1 - .3f, t), .5f * (w0 + w1) + side) : s.at(.5f * (a0 + a1) + side, lerpf(w0 + .3f, w1 - .3f, t));
            const float h = .16f + .12f * s.rnd();
            ball(s.tinyAt(q, NySkin::Grass), q + kUp * (.52f + h * .7f), Vec3(.26f, h, .26f), Vec3(.24f, .42f, .13f), 3, 6);
            for (int k = 0; k < 2; ++k)
                ball(s.tinyAt(q, NySkin::Plaster), q + Vec3(.2f * s.rnd() - .1f, .55f + h * 1.7f, .2f * s.rnd() - .1f), Vec3(.07f, .05f, .07f), bloom[(i / 4) % 3], 2, 5);
        }
        s.solid(a0, a1, w0, w1, 0, .6f);
    }

    void pergola(float a0, float a1, float w0, float w1) {
        const int n = std::max(1, (int)((a1 - a0) / 3.4f));
        for (int i = 0; i <= n; ++i) {
            const float a = lerpf(a0, a1, (float)i / (float)n);
            for (float w : { w0, w1 }) {
                lathe(s.midAt(s.at(a, w), NySkin::Stone), s.at(a, w), { { .28f, 0 }, { .28f, .3f }, { .18f, .4f }, { .15f, 2.4f }, { .26f, 2.6f }, { .26f, 2.7f } }, kLime, 8);
                s.solid(a - .2f, a + .2f, w - .2f, w + .2f, 0, 2.7f);
            }
            block(s.midAt(s.at(a, w0), NySkin::Wood), s.at(a, .5f * (w0 + w1), 3.0f), Vec3(.08f, 0, 0), Vec3(0, .11f, 0), Vec3(0, 0, .5f * (w1 - w0) + .7f), kOak * 1.4f);
        }
        for (float w : { w0, w1 }) block(s.midAt(s.at(.5f * (a0 + a1), w), NySkin::Wood), s.at(.5f * (a0 + a1), w, 2.8f), Vec3(.5f * (a1 - a0) + .5f, 0, 0), Vec3(0, .1f, 0), Vec3(0, 0, .08f), kOak * 1.4f);
        for (float a = a0 - .3f; a < a1 + .4f; a += .75f)
            block(s.tinyAt(s.at(a, w0), NySkin::Wood), s.at(a, .5f * (w0 + w1), 3.16f), Vec3(.03f, 0, 0), Vec3(0, .06f, 0), Vec3(0, 0, .5f * (w1 - w0) + .6f), kOak * 1.6f);
        for (float a = a0; a < a1; a += 1.1f) {          // the vine along one side
            const Vec3 q = s.at(a + .4f * s.rnd(), w1 - .8f * s.rnd(), 3.25f + .1f * s.rnd());
            ball(s.tinyAt(q, NySkin::Grass), q, Vec3(.7f, .2f, .55f), Vec3(.20f, .40f, .12f), 3, 6);
        }
    }

    void grounds() {
        const Vec3 sett(.27f, .25f, .23f), slabs(.40f, .37f, .33f);
        // The post road: granite setts from Fifth Avenue to the north-east corner.
        const Vec3 along(std::cos(kLaneTurn), 0, std::sin(kLaneTurn)), side(-along.z, 0, along.x);
        const Vec3 foot = s.at(kApexA, kSouthW) + side * 5.0f;
        for (int i = 0; i < 9; ++i) {
            const Vec3 p = foot + along * (8.0f * (float)i + 4.0f), q = p + along * 8.0f;
            facing(s.big(NySkin::Pavement), kUp, p - side * 2.6f + kUp * .035f, q - side * 2.6f + kUp * .035f, q + side * 2.6f + kUp * .035f, p + side * 2.6f + kUp * .035f, i & 1 ? sett : sett * 1.1f);
            for (float k : { -2.7f, 2.7f }) beam(s.tinyAt(p, NySkin::Granite), p + side * k + kUp * .0f, q + side * k, .055f, kGranite);
        }
        // North of the lane: a terrace of tables under trees, two stands, a lawn.
        s.paving(30, 124, 13.5f, 29.2f, slabs);
        s.joints(30, 124, 13.5f, 29.2f, 3.9f, slabs * .7f);
        s.kiosk(s.at(38, 25.5f), kSouth, "PRETZELS", Vec3(.10f, .20f, .15f));
        s.kiosk(s.at(56, 25.5f), kSouth, "COFFEE AND PIE", Vec3(.28f, .08f, .07f));
        for (int i = 0; i < 10; ++i) s.cafeTable(s.at(34.0f + 3.5f * (float)(i % 6) + (i > 5 ? 11.5f : 7.0f), i > 5 ? 20.6f : 16.6f), i % 3 ? Vec3(.12f, .26f, .32f) : Vec3(.50f, .13f, .08f), i % 2 == 0);
        for (float a = 33; a < 122; a += 11.5f) if (std::fabs(a - 38) > 3 && std::fabs(a - 56) > 3) s.treePit(s.at(a, 27.0f), 8.5f, 2.5f);
        for (float a : { 32.0f, 47.0f, 66.0f }) s.lampPost(s.at(a, 14.6f), 3.8f, 2);
        s.lawn(72, 120, 15.5f, 24.0f);
        for (float a : { 78.0f, 96.0f, 114.0f }) { s.tree(s.at(a, 20.0f), 10.5f, 3.4f); s.bench(s.at(a - 5, 14.6f), kSouth); s.bench(s.at(a + 1, 14.6f), kSouth); }
        for (float a : { 85.0f, 105.0f }) s.lampPost(s.at(a, 14.4f), 3.8f);
        s.cycleRack(s.at(24, 25.0f), kSouth, 7);

        // The garden east of the wedge: four lawns round a basin, a pergola, players.
        const float g0 = 128, g1 = s.len - 2.0f, c = .5f * (g0 + g1);
        s.paving(g0, g1, -28.5f, 28.5f, slabs);
        s.joints(g0, g1, -28.5f, 28.5f, 6.0f, slabs * .72f);
        s.basin(s.at(c, 0), 6.5f, 0, kGranite * 1.2f);
        for (float qa : { -1.0f, 1.0f }) for (float qw : { -1.0f, 1.0f }) {
            const float x0 = c + qa * 11.0f, x1 = c + qa * 45.0f, z0 = qw * 4.5f, z1 = qw * 17.5f;
            s.lawn(std::min(x0, x1), std::max(x0, x1), std::min(z0, z1), std::max(z0, z1));
            for (float k : { 17.0f, 28.0f, 39.0f }) {
                s.tree(s.at(c + qa * k, qw * 11.5f), 9.0f + 2.0f * s.rnd(), 2.8f);
                s.bench(s.at(c + qa * k, qw * 3.3f), qw > 0 ? kSouth : kNorth);
            }
            for (float k : { 11.5f, 33.5f }) s.lampPost(s.at(c + qa * k, qw * 3.5f), 3.8f, 2);
            s.planter(s.at(c + qa * 8.8f, qw * 8.8f), .8f, .8f, kLime);
            s.hedge(std::min(x0, x1) + 1, std::max(x0, x1) - 1, std::min(qw * 16.4f, qw * 17.3f), std::max(qw * 16.4f, qw * 17.3f), .9f);
        }
        pergola(c - 34, c + 34, 21.5f, 25.5f);
        for (float a = c - 29; a < c + 31; a += 13.6f) { s.bench(s.at(a, 24.3f), kSouth); }
        // Chess tables on the south side, stone, with fixed stools.
        for (int i = 0; i < 6; ++i) {
            const Vec3 p = s.at(c - 27.0f + 6.0f * (float)i, -22.0f);
            Mesh& m = s.tinyAt(p, NySkin::Stone);
            lathe(m, p, { { .3f, 0 }, { .16f, .1f }, { .16f, .66f }, { .5f, .7f }, { .5f, .78f }, { 0, .781f } }, kLime, 8);
            for (int k = 0; k < 64; ++k)
                if (((k % 8) + k / 8) & 1) {
                    const Vec3 q = p + Vec3(-.28f + .07f * (float)(k % 8), 0, -.28f + .07f * (float)(k / 8));
                    facing(m, kUp, q + kUp * .795f, q + Vec3(.07f, .795f, 0), q + Vec3(.07f, .795f, .07f), q + Vec3(0, .795f, .07f), Vec3(.08f, .08f, .08f));
                }
            for (float q : { -.85f, .85f }) { lathe(m, p + Vec3(q, 0, 0), { { .13f, 0 }, { .13f, .4f }, { .2f, .42f }, { .2f, .47f }, { 0, .471f } }, kLime, 10); s.out.solid(p + Vec3(q, .24f, 0), Vec3(.2f, .24f, .2f)); }
            s.out.solid(p + kUp * .39f, Vec3(.42f, .39f, .42f));
        }
        s.kiosk(s.at(c + 22, -23.5f), kNorth, "BOOKS", Vec3(.12f, .16f, .28f));
        s.kiosk(s.at(c + 36, -23.5f), kNorth, "FLOWERS", Vec3(.16f, .26f, .12f));
        for (float a = c - 46; a < c + 48; a += 9.2f) if (a < c + 16 || a > c + 41) s.treePit(s.at(a, -26.3f), 8.0f, 2.3f);
        for (float a : { c - 14, c + 14 }) s.lampPost(s.at(a, -20.0f), 3.8f, 2);
        s.cycleRack(s.at(c - 40, -20.5f), kNorth, 6);
        s.bollards(s.at(g1 + .5f, -27), s.at(g1 + .5f, 27), 3.0f);
    }
};
} // namespace

void wedge(const NewYork& city, NyDetail& out) {
    Site s(city, NySite::Wedge, out);
    Wedge w(s);
    w.tower();
    w.groundFloor();
    w.square();
    w.grounds();
    s.name("Halloran Building", s.at(90, -14));
    s.done();
}

} // namespace nyb
} // namespace pm
