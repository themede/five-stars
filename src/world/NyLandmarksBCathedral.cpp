// St Aldric's Cathedral: white marble gothic of the 1870s on a whole block of
// Fifth Avenue. Two towers with open lanterns and crocketed spires, a rose between
// them, ten bays of nave, transepts, a five-sided apse with an ambulatory, and
// behind it a cloister garth and the parish house on Madison Avenue.
//
//   a: 4 steps, 12 west front, 23 nave, 93 transept, 109 choir, 130 apse, 146
//      garth, 186 parish house, 222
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
const Vec3 kMarble(.62f, .59f, .53f), kMarbleDim(.52f, .49f, .44f), kSlate(.13f, .15f, .155f);
const Vec3 kStain[6] = { { .030f, .050f, .150f }, { .140f, .022f, .020f }, { .030f, .095f, .110f }, { .150f, .098f, .025f }, { .045f, .100f, .035f }, { .090f, .030f, .110f } };

using namespace church;
constexpr float kSpireFoot = 59.5f, kSpireTop = 99.0f;

struct Church {
    Site& s;
    Mesh& stone;
    Mesh& metal;
    Mesh& roof;
    explicit Church(Site& site) : s(site), stone(site.big(NySkin::Stone)), metal(site.big(NySkin::Metal)), roof(site.big(NySkin::Stone)) {}

    Mesh& fine(const Vec3& p) { return s.fineAt(p, NySkin::Stone); }

    // Leaded glass: a dark sheet always, and up close panes that glow by night.
    void glaze(const Face& f, const Open& o, int lights, float depth) {
        infill(metal, f, o, -depth, kGlass, 4);
        const Vec3 at = f.at(o.u, o.spring);
        Mesh& g = s.fine.at(at).glow;
        const float each = 2.0f * o.w / (float)lights, high = o.spring - o.y0 - 0.3f * o.w;
        const int rows = std::max(2, (int)(high / (1.5f * each)));
        for (int i = 0; i < lights; ++i)
            for (int k = 0; k < rows; ++k) {
                const float u = o.u - o.w + each * ((float)i + 0.5f), y = o.y0 + high * ((float)k + 0.5f) / (float)rows;
                const float hw = each * 0.34f, hh = high / (float)rows * 0.44f;
                const Vec3 col = kStain[(i * 2 + k * 3 + (int)std::fabs(at.x)) % 6];
                if ((i + k) & 1) panel(g, f, u - hw, u + hw, y - hh, y + hh, -depth + 0.03f, col);
                else facing(g, f.n, f.at(u - hw, y, -depth + 0.03f), f.at(u, y - hh, -depth + 0.03f), f.at(u + hw, y, -depth + 0.03f), f.at(u, y + hh, -depth + 0.03f), col);
            }
        disc(g, f, o.u, o.spring + 0.45f * o.rise(), 0.24f * o.w, -depth + 0.03f, kStain[1], 10);
        tracery(fine(at), f, o, lights, -depth + 0.02f, -depth + 0.28f, kMarble);
    }

    // One bay of wall with a gothic window in it and a hood over that.
    void bay(const Face& f, float u0, float u1, float y0, float y1, const Open& o, int lights, float depth = 0.7f) {
        pierced(stone, f, u0, u1, y0, y1, o, depth, kMarble, 4);
        glaze(f, o, lights, depth);
        surround(fine(f.at(o.u, o.spring)), f, o, 0.10f, 0.34f, 0, 0.16f, kMarble, 5, false);
        slab(fine(f.at(o.u, o.y0)), f, o.u - o.w - 0.25f, o.u + o.w + 0.25f, o.y0 - 0.3f, o.y0, 0, 0.22f, kMarbleDim);
    }

    // A doorway of nested arches: each order steps in, stands on a shaft of its own
    // and frames the one behind it. `w` is the door's own half width.
    void portal(const Face& f, float u0, float u1, float y1, float u, float w, float spring, int orders, float gableTop) {
        const float step = 0.40f, deep = 0.38f, all = step * (float)orders, c = w;
        const Open door{ u, kFloor, spring, w, 1.0f }, outer{ u, kFloor, spring, w + all, c / (w + all) };
        pierced(stone, f, u0, u1, 0, y1, outer, 0.12f, kMarble, 6);
        Mesh& m = fine(f.at(u, spring));
        for (int k = 0; k < orders; ++k) {
            const float d = -deep * (float)(orders - 1 - k), e = step * (float)k;
            surround(stone, f, door, e, e + step + 0.001f, d - deep - 0.05f, d - 0.04f, k & 1 ? kMarbleDim : kMarble, 6);
            surround(m, f, door, e + 0.05f, e + 0.17f, d - 0.05f, d + 0.06f, kMarble, 6, false);
            for (float q : { -1.0f, 1.0f }) {
                const Vec3 foot = f.at(u + q * (w + e + step * 0.5f), kFloor, d + 0.02f);
                lathe(m, foot, { { .16f, 0 }, { .16f, .5f }, { .10f, .6f }, { .085f, .7f }, { .085f, spring - kFloor - .35f }, { .18f, spring - kFloor - .06f }, { .18f, spring - kFloor } }, kMarble, 8);
                if ((k & 1) && orders > 3)             // saints between the shafts
                    figure(m, f.at(u + q * (w + e + step * 0.5f), kFloor + 1.5f, d + 0.18f), f.n, 1.9f, kMarbleDim, k == 1 ? Pose::Reading : Pose::Still, 0);
            }
        }
        const float back = -deep * (float)orders;
        // Tympanum over the doors, carved.
        const Open over{ u, spring - 0.01f, spring, w, 1.0f };
        infill(stone, f, over, back, kMarbleDim, 6);
        slab(m, f, u - w, u + w, spring - 0.45f, spring, back, back + 0.2f, kMarble);
        const float big = 0.75f * w;
        figure(m, f.at(u, spring + 0.02f, back + 0.1f), f.n, big, kMarble, Pose::Blessing, 0);
        for (float q : { -1.0f, 1.0f }) figure(m, f.at(u + q * 0.45f * w, spring + 0.02f, back + 0.08f), f.n + f.u * (-0.6f * q), 0.62f * big, kMarble, Pose::Still, 0);
        // The doors stand open, folded back against the wall inside: only the frame is here.
        const float in = back - kPortalWall, head = spring - 0.45f;
        for (float q : { -1.0f, 1.0f }) facing(stone, f.u * -q, f.at(u + q * w, kFloor, back), f.at(u + q * w, head, back), f.at(u + q * w, head, in), f.at(u + q * w, kFloor, in), kMarbleDim);
        facing(stone, -kUp, f.at(u - w, head, back), f.at(u + w, head, back), f.at(u + w, head, in), f.at(u - w, head, in), kMarbleDim);
        facing(stone, kUp, f.at(u - w, kFloor + .012f, back + .3f), f.at(u + w, kFloor + .012f, back + .3f), f.at(u + w, kFloor + .012f, in), f.at(u - w, kFloor + .012f, in), kMarbleDim * .8f);
        if (gableTop > 0) {                          // the steep hood in front of the arch
            const float hw = w + all + 0.35f;
            raking(stone, f, u - hw, u + hw, spring + 0.8f, gableTop, 0.5f, 0, 0.5f, kMarble);
            for (int k = 0; k < 5; ++k)
                for (float q : { -1.0f, 1.0f }) {
                    const float t = ((float)k + 0.5f) / 5.0f;
                    ball(m, f.at(u + q * hw * (1 - t), lerpf(spring + 0.8f, gableTop, t) + 0.44f, 0.3f), Vec3(.18f, .18f, .18f), kMarble, 3, 5);
                }
            stoneCross(m, f.at(u, gableTop + 0.4f, 0.28f), f.u, 1.5f, kMarble);
            for (float q : { -1.0f, 1.0f }) pinnacle(m, f.at(u + q * (hw + 0.1f), kFloor, 0.42f), 0.34f, spring + 0.6f, 3.4f, kMarble);
        }
    }

    // Buttress of three stages with weathered offsets, seen in the plane of f.
    void buttress(const Face& f, float u, float hw, float y0, float y1, float depth, float shrink = 0.68f) {
        float d = depth, y = y0;
        for (int i = 0; i < 3; ++i) {
            const float top = lerpf(y0, y1, i == 0 ? 0.42f : i == 1 ? 0.76f : 1.0f), next = i == 2 ? 0.0f : d * shrink, lift = 0.9f * (d - next);
            slab(stone, f, u - hw, u + hw, y, top, 0, d, kMarble);
            facing(stone, kUp + f.n, f.at(u - hw, top, d), f.at(u + hw, top, d), f.at(u + hw, top + lift, next), f.at(u - hw, top + lift, next), kMarbleDim);
            for (float q : { -1.0f, 1.0f }) tri(stone, f.u * q, f.at(u + q * hw, top, d), f.at(u + q * hw, top + lift, next), f.at(u + q * hw, top, next), kMarble);
            y = top;
            d = next;
        }
    }

    void louvres(const Face& f, const Open& o, float depth) {
        infill(stone, f, o, -depth, Vec3(.03f, .03f, .035f), 4);
        Mesh& m = fine(f.at(o.u, o.spring));
        for (float y = o.y0 + 0.4f; y < o.spring + 0.2f; y += 0.62f)
            facing(m, f.n + kUp, f.at(o.u - o.w, y, -depth + 0.65f), f.at(o.u + o.w, y, -depth + 0.65f), f.at(o.u + o.w, y + 0.42f, -depth + 0.15f), f.at(o.u - o.w, y + 0.42f, -depth + 0.15f), kSlate * 1.6f);
        surround(m, f, o, -0.16f, 0.22f, -0.3f, 0.18f, kMarble, 4);
    }

    void tower(float side) {
        const Vec3 c = s.at(0.5f * (kFrontA + kTowerA1), side * kTowerW);
        const Vec3 outward = side > 0 ? kNorth : kSouth, dirs[4] = { kWest, outward, kEast, -outward };
        const float half[3] = { 5.5f, 5.3f, 5.05f }, foot[4] = { 0, 18.0f, 34.0f, 49.0f };
        // The front of the nave stands back from the towers: close the step between.
        const Face inner(c - outward * half[0], -outward);
        for (float q : { -1.0f, 1.0f }) if (q * dot(inner.u, kWest) > 0) panel(stone, inner, q > 0 ? half[0] - 1.1f : -half[0], q > 0 ? half[0] : 1.1f - half[0], 0, 18.0f, 0, kMarble);
        for (int d = 0; d < 4; ++d)
            for (int st = 0; st < 3; ++st) {
                if (st == 0 && d > 1) { if (d == 2) eastOfTower(Face(c + kEast * half[0], kEast), side, half[0]); continue; }
                const float h = half[st], y0 = foot[st], y1 = foot[st + 1];
                const Face f(c + dirs[d] * h, dirs[d]);
                if (st == 0 && d == 0) {
                    portal(f, -h, h, 11.0f, 0, 1.45f, 4.9f, 4, 11.4f);
                    bay(f, -h, h, 11.0f, y1, Open{ 0, 12.6f, 14.6f, 1.7f, 1.0f }, 2);
                } else if (st == 0) {
                    bay(f, -h, h, 0, y1, Open{ 0, 5.0f, 11.5f, 1.9f, 1.0f }, 3);
                } else if (st == 1) {
                    if (d < 2) bay(f, -h, h, y0, y1, Open{ 0, 21.0f, 27.6f, 1.9f, 1.1f }, 3);
                    else panel(stone, f, -h, h, y0, y1, 0, kMarble);
                } else {
                    for (float q : { -1.0f, 1.0f }) {
                        const Open o{ q * 1.65f, 36.2f, 43.0f, 0.95f, 1.3f };
                        pierced(stone, f, q < 0 ? -h : 0.0f, q < 0 ? 0.0f : h, y0, y1, o, 0.9f, kMarble, 4);
                        louvres(f, o, 0.9f);
                    }
                }
                // Angle buttresses climb with the tower and thin out as they go.
                for (float q : { -1.0f, 1.0f }) {
                    if (st == 0 && d == 1 && q * side < 0) continue;     // that corner is in the aisle wall
                    const float deep = 1.25f - 0.32f * (float)st;
                    slab(stone, f, q * (h - 0.75f) - 0.7f, q * (h - 0.75f) + 0.7f, y0, y1 - 1.2f, 0, deep, kMarble);
                    facing(stone, kUp + f.n, f.at(q * (h - 0.75f) - 0.7f, y1 - 1.2f, deep), f.at(q * (h - 0.75f) + 0.7f, y1 - 1.2f, deep), f.at(q * (h - 0.75f) + 0.7f, y1, 0.02f), f.at(q * (h - 0.75f) - 0.7f, y1, 0.02f), kMarbleDim);
                    Mesh& m = fine(f.at(0, y0));
                    const Open blind{ q * (h - 0.75f), y0 + 2.0f, y1 - 4.2f, 0.36f, 1.4f };
                    surround(m, f.by(0, 0, deep), blind, 0, 0.12f, 0, 0.09f, kMarbleDim, 3);
                }
            }
        const std::vector<P2> string{ { 0, -.35f }, { .22f, -.1f }, { .34f, 0 }, { .34f, .2f }, { 0, .55f } };
        for (int st = 1; st < 4; ++st) {
            const float h = half[st - 1] + (st < 3 ? 0.0f : 0.0f);
            sweep(stone, rect(c - Vec3(h, 0, h), c + Vec3(h, 0, h)), true, foot[st], string, kMarble);
            lid(stone, rect(c - Vec3(h, 0, h), c + Vec3(h, 0, h)), foot[st] + 0.3f, kMarbleDim);
        }
        // The lantern: an octagon open on every side, tall pinnacles at the corners
        // of the square below it, and the spire.
        const float r = 4.35f, y0 = 49.3f, y1 = 58.0f;
        std::vector<Vec3> oct;
        for (int i = 0; i < 8; ++i) { const float a = TWO_PI * ((float)i + 0.5f) / 8.0f; oct.push_back(c + Vec3(std::cos(a) * r, 0, std::sin(a) * r)); }
        for (int i = 0; i < 8; ++i) {
            const Vec3 p = oct[(size_t)i], q = oct[(size_t)(i + 1) % 8];
            Face f = Face::between(p, q);
            f.o = (p + q) * 0.5f;
            const float w = 0.5f * length(q - p);
            const Open o{ 0, y0 + 1.0f, y1 - 3.2f, 0.95f, 1.2f };
            pierced(stone, f, -w, w, y0, y1, o, 0.7f, kMarble, 4);
            louvres(f, o, 0.7f);
            gable(stone, f, -w, w, y1, y1 + 3.0f, 0.02f, kMarble);
            for (float v : { -1.0f, 1.0f }) tri(stone, kUp, f.at(v * w, y1, 0.02f), f.at(0, y1 + 3.0f, 0.02f), f.at(0, y1 + 3.0f, -1.6f), kMarbleDim);
            raking(fine(p), f, -w, w, y1, y1 + 3.0f, 0.3f, -0.3f, 0.25f, kMarble);
            ball(fine(p), f.at(0, y1 + 3.6f, 0), Vec3(.24f, .34f, .24f), kMarble, 4, 6);
            pinnacle(stone, p + Vec3(p.x - c.x, 0, p.z - c.z) * 0.06f + kUp * y0, 0.34f, y1 - y0 + 0.4f, 3.6f, kMarble);
        }
        for (float x : { -1.0f, 1.0f }) for (float z : { -1.0f, 1.0f })
            pinnacle(stone, c + Vec3(x * 4.25f, 49.2f, z * 4.25f), 0.72f, 5.2f, 7.4f, kMarble);
        sweep(stone, oct, true, y1, { { 0, 0 }, { .3f, .2f }, { .3f, .5f }, { -.6f, .7f } }, kMarble);
        const Vec3 foot8 = c + kUp * (kSpireFoot - 1.0f);
        spire(stone, foot8, 3.9f, kSpireTop - kSpireFoot, 8, kMarble, 14);
        for (int k = 1; k < 4; ++k) {                // bands of tracery round the spire
            const float t = 0.2f * (float)k, q = 3.9f * (1 - t), y = (kSpireTop - kSpireFoot) * t;
            lathe(fine(c), foot8 + kUp * y, { { q, -.3f }, { q + .14f, -.1f }, { q + .14f, .15f }, { q - .06f, .4f } }, kMarbleDim, 16);
        }
        const Vec3 tip = foot8 + kUp * (kSpireTop - kSpireFoot - 0.9f);
        lathe(stone, tip, { { .12f, 0 }, { .5f, .35f }, { .5f, .55f }, { .12f, .9f }, { .3f, 1.2f }, { 0, 1.5f } }, kMarble, 8);
        stoneCross(metal, tip + kUp * 1.2f, kNorth, 2.6f, Vec3(.50f, .36f, .10f));
        towerSolids(side);
    }

    // What shows of a tower's back: the corner past the aisle, and over the aisle's roof.
    void eastOfTower(const Face& f, float side, float h) {
        const float in = side * (kAisleW - kTowerW);
        panel(stone, f, std::min(in, side * h), std::max(in, side * h), 0, 18.0f, 0, kMarble);
        tri(stone, f.n, f.at(in, 14.9f), f.at(in, 18.0f), f.at(in - side * 4.5f, 18.0f), kMarble);
    }

    // The foot of a tower is a room: four walls with a door in three of them, and
    // another floor at the height of the triforium. Above that it is solid.
    void towerSolids(float side) {
        auto box3 = [&](float a0, float a1, float w0, float w1, float y0, float y1) { s.solid(a0, a1, std::min(side * w0, side * w1), std::max(side * w0, side * w1), y0, y1); };
        const float d0 = kTowerW - 1.45f, d1 = kTowerW + 1.45f, top = 58.0f, f0 = kFrontA - .6f;
        box3(f0, kInTowerA0, 8.0f, d0, 0, 18);
        box3(f0, kInTowerA0, d1, 20.0f, 0, 18);
        box3(f0, kInTowerA0, d0, d1, 4.45f, 18);
        box3(kInTowerA0, kTowerA1, kInTowerW1, 20.0f, 0, 18);
        box3(kInTowerA1, kTowerA1, 13.2f, kInTowerW1, 0, 18);              // east: into the aisle, and up on the triforium
        box3(kInTowerA1, kTowerA1, 10.8f, 13.2f, 4.6f, 18);
        box3(kInTowerA1, kTowerA1, kInNave, 10.8f, 0, kLoft);
        box3(kInTowerA1, kTowerA1, 9.6f, 10.8f, 16.2f, 18);
        box3(kInTowerA1, kTowerA1, kInNave, 9.6f, kLoft, 18);
        box3(kInTowerA0, kInTowerA1, kInNave, kInTowerW0, 0, kLoft);       // towards the nave, with a door to the loft
        box3(kInTowerA0, 20.85f, kInNave, kInTowerW0, kLoft, 18);
        box3(20.85f, 22.05f, kInNave, kInTowerW0, 16.2f, 18);
        box3(f0, kTowerA1, 8.0f, 20.0f, 18, top);
    }

    void rose(const Face& f, float y, float r) {
        disc(metal, f, 0, y, r, -0.75f, kGlass, 32);
        Mesh& m = fine(f.at(0, y));
        Mesh& g = s.fine.at(f.at(0, y)).glow;
        ring(stone, f, 0, y, r - 0.12f, r + 0.5f, -0.75f, 0.32f, kMarble, 32);
        ring(m, f, 0, y, r + 0.62f, r + 0.86f, 0, 0.2f, kMarble, 32);
        ring(m, f, 0, y, 0.16f * r, 0.23f * r, -0.72f, -0.2f, kMarble, 16);
        ring(m, f, 0, y, 0.55f * r, 0.60f * r, -0.72f, -0.32f, kMarble, 32);
        const int petals = 16;
        for (int i = 0; i < petals; ++i) {
            const float a = TWO_PI * (float)i / (float)petals, b = a + PI / (float)petals;
            const float sa = std::sin(a), ca = std::cos(a), sb = std::sin(b), cb = std::cos(b);
            bar(m, f, sa * 0.22f * r, y + ca * 0.22f * r, sa * 0.93f * r, y + ca * 0.93f * r, 0.055f, -0.72f, -0.3f, kMarble);
            ring(m, f, sb * 0.47f * r, y + cb * 0.47f * r, 0.055f * r, 0.082f * r, -0.72f, -0.36f, kMarble, 8);
            ring(m, f, sb * 0.80f * r, y + cb * 0.80f * r, 0.105f * r, 0.145f * r, -0.72f, -0.32f, kMarble, 10);
            disc(g, f, sb * 0.80f * r, y + cb * 0.80f * r, 0.10f * r, -0.70f, kStain[(i % 2) ? 1 : 3], 8);
            const float t0 = 0.25f * r, t1 = 0.53f * r;
            tri(g, f.n, f.at(sb * t0, y + cb * t0, -0.71f), f.at(sb * t1 - cb * 0.055f * r, y + cb * t1 + sb * 0.055f * r, -0.71f), f.at(sb * t1 + cb * 0.055f * r, y + cb * t1 - sb * 0.055f * r, -0.71f), kStain[(i % 3) * 2]);
        }
        disc(g, f, 0, y, 0.15f * r, -0.70f, kStain[3], 12);
    }

    void westFront() {
        const Face f(s.at(kFrontA + 0.9f, 0), kWest);
        portal(f, -kNaveW, kNaveW, 13.6f, 0, 2.3f, 6.2f, 5, 16.6f);
        // A gallery of saints, the rose in a square of blind arcading, the gable.
        panel(stone, f, -kNaveW, kNaveW, 13.6f, 17.3f, 0, kMarble);
        for (int i = 0; i < 4; ++i)
            for (float q : { -1.0f, 1.0f }) {
                const float u = q * (2.9f + 1.55f * (float)i);
                const Open niche{ u, 14.3f, 16.0f, 0.52f, 1.0f };
                infill(fine(f.o), f, niche, 0.02f, kMarbleDim * 0.7f, 3);
                surround(fine(f.o), f, niche, 0, 0.16f, 0, 0.42f, kMarble, 3);
                figure(fine(f.o), f.at(u, 14.3f, 0.2f), f.n, 1.85f, kMarble, i & 1 ? Pose::Reading : Pose::Still, 0);
            }
        slab(stone, f, -kNaveW, kNaveW, 17.3f, 17.8f, 0, 0.4f, kMarble);
        const float y = 23.2f, r = 4.5f;
        const Open eye{ 0, y, y, r, 0.0f };
        pierced(stone, f, -kNaveW, kNaveW, y, 30.4f, eye, 0, kMarble, 12);
        // The lower half of the round is the same wall upside down.
        const std::vector<P2> arc = outline(eye, 0, 12);
        for (size_t i = 1; i + 2 < arc.size(); ++i)
            facing(stone, f.n, f.at(arc[i].x, 2 * y - arc[i].y), f.at(arc[i + 1].x, 2 * y - arc[i + 1].y), f.at(arc[i + 1].x, 17.8f), f.at(arc[i].x, 17.8f), kMarble);
        for (float q : { -1.0f, 1.0f }) panel(stone, f, q < 0 ? -kNaveW : r, q < 0 ? -r : kNaveW, 17.8f, y, 0, kMarble);
        rose(f, y, r);
        for (float q : { -1.0f, 1.0f })
            for (float dy : { -3.9f, 3.9f }) {
                ring(fine(f.o), f, q * 6.3f, y + dy, 0.75f, 1.0f, 0, 0.18f, kMarble, 12);
                disc(fine(f.o), f, q * 6.3f, y + dy, 0.75f, 0.03f, kMarbleDim * 0.75f, 12);
            }
        slab(stone, f, -kNaveW, kNaveW, 30.4f, 31.0f, 0, 0.5f, kMarble);
        gable(stone, f, -kNaveW, kNaveW, 31.0f, kRidge + 0.8f, 0, kMarble);
        raking(stone, f, -kNaveW, kNaveW, 31.0f, kRidge + 0.8f, 0.7f, -0.6f, 0.45f, kMarble);
        gable(stone, Face(f.o, kEast).by(0, 0, -0.6f), -kNaveW, kNaveW, 31.0f, kRidge + 0.8f, 0, kMarble);
        for (float u : { -2.6f, 0.0f, 2.6f }) {
            const Open o{ u, 32.0f, u == 0.0f ? 36.0f : 34.2f, 0.62f, 1.2f };
            infill(fine(f.o), f, o, 0.03f, kGlass, 4);
            surround(fine(f.o), f, o, 0, 0.26f, 0, 0.26f, kMarble, 4);
        }
        stoneCross(stone, f.at(0, kRidge + 1.4f, -0.1f), kNorth, 3.0f, kMarble);
    }

    void flyer(const Vec3& pier, const Vec3& wall) {
        // A straight back and an arched belly, 0.7 m thick.
        const Vec3 t = normalize(Vec3(wall.x - pier.x, 0, wall.z - pier.z)), side = cross(kUp, t) * 0.35f;
        const int n = 6;
        auto top = [&](int i) { return lerp(pier, wall, (float)i / (float)n) + kUp * 0.9f; };
        auto low = [&](int i) {
            const float q = (float)i / (float)n;
            return lerp(pier, wall, q) - kUp * (3.2f * (1 - std::sqrt(1 - (1 - q) * (1 - q))));
        };
        for (int i = 0; i < n; ++i)
            for (float q : { -1.0f, 1.0f }) {
                facing(stone, side * q, low(i) + side * q, low(i + 1) + side * q, top(i + 1) + side * q, top(i) + side * q, kMarble);
                if (q > 0) continue;
                facing(stone, kUp, top(i) - side, top(i + 1) - side, top(i + 1) + side, top(i) + side, kMarbleDim);
                facing(stone, -kUp + t * 0.3f, low(i) - side, low(i + 1) - side, low(i + 1) + side, low(i) + side, kMarbleDim);
            }
    }

    // One bay of aisle and clerestory between two buttresses; p0 to p1 is the aisle
    // wall's foot, q0 to q1 the clerestory's.
    void naveBay(const Vec3& p0, const Vec3& p1, const Vec3& q0, const Vec3& q1, bool pier) {
        const Face low = Face::between(p0, p1), high = Face::between(q0, q1);
        const float w = length(p1 - p0), v = length(q1 - q0);
        const float reach = std::min(1.75f, 0.27f * v);
        bay(low, 0, w, 0, kAisleTop, Open{ 0.5f * w, 4.6f, 9.6f, 1.75f, 1.0f }, 3);
        bay(high, 0, v, kNaveFoot, kNaveTop, Open{ 0.5f * v, 20.9f, 26.0f, reach, 1.0f }, v > 6 ? 3 : 2);
        // Blind arcade along the aisle's foot, under the windows.
        const int arches = (int)(w / 1.3f);
        for (int i = 1; i < arches - 1; ++i)
            surround(fine(low.at(0.5f * w, 0)), low, Open{ w * ((float)i + 0.5f) / (float)arches, 1.5f, 3.1f, 0.42f, 1.0f }, 0, 0.11f, 0, 0.13f, kMarbleDim, 1);
        const std::vector<Vec3> lp{ p0, p1 }, hp{ q0, q1 };
        sweep(stone, lp, false, 0, { { .5f, 0 }, { .5f, .9f }, { .25f, 1.15f }, { 0, 1.35f } }, kMarbleDim);
        sweep(stone, lp, false, kAisleTop - 1.4f, { { 0, 0 }, { .35f, .3f }, { .35f, .6f }, { .1f, .75f }, { .1f, 2.0f }, { .25f, 2.05f }, { .25f, 2.25f }, { -.35f, 2.25f }, { -.35f, .9f } }, kMarble);
        sweep(stone, hp, false, kNaveTop - 0.5f, { { 0, 0 }, { .4f, .35f }, { .4f, .65f }, { .15f, .8f }, { .15f, 1.9f }, { .3f, 1.95f }, { .3f, 2.15f }, { -.3f, 2.15f }, { -.3f, .6f } }, kMarble);
        // Quatrefoils cut in both parapets.
        for (int i = 0; i < 4; ++i) {
            const float t = ((float)i + 0.5f) / 4.0f;
            disc(fine(low.at(0.5f * w, 0)), low, t * w, kAisleTop - 0.05f, .30f, .115f, kMarbleDim * 0.45f, 8);
            disc(fine(high.at(0.5f * v, 0)), high, t * v, kNaveTop + 0.85f, .28f, .165f, kMarbleDim * 0.45f, 8);
        }
        const Vec3 e(0, kAisleTop - 0.3f, 0), g(0, kNaveFoot + 0.7f, 0);
        facing(roof, kUp, p0 + e, p1 + e, q1 + g, q0 + g, kSlate);
        for (int i = 1; i < 6; ++i) {
            const float t = (float)i / 6.0f;
            beam(fine(low.at(0.5f * w, 0)), lerp(p0, p1, t) + e, lerp(q0, q1, t) + g, .05f, kSlate * 0.8f);
        }
        if (!pier) return;
        const Vec3 wallDir = low.n;
        const Face f(p0, wallDir);
        buttress(f, 0, 0.62f, 0, 14.0f, 2.1f);
        const Vec3 at = p0 + wallDir * 0.75f;
        pinnacle(stone, at + kUp * 14.0f, 0.62f, 5.4f, 6.2f, kMarble);
        flyer(Vec3(at.x, 18.6f, at.z), Vec3(q0.x, 26.4f, q0.z));
        slab(stone, Face(q0, wallDir), -0.45f, 0.45f, kNaveFoot, kNaveTop + 1.4f, 0, 0.5f, kMarble);
        pinnacle(fine(q0), q0 + wallDir * 0.2f + kUp * (kNaveTop + 1.4f), 0.32f, 0.9f, 2.6f, kMarble);
    }

    void pitched(float a0, float a1, float w, float y, float peak) {
        for (float q : { -1.0f, 1.0f }) {
            facing(roof, kUp, s.at(a0, q * w, y), s.at(a1, q * w, y), s.at(a1, 0, peak), s.at(a0, 0, peak), kSlate);
            for (float a = a0 + 1.0f; a < a1; a += 2.4f) beam(fine(s.at(a, 0)), s.at(a, q * w, y + .03f), s.at(a, 0, peak + .03f), .05f, kSlate * 0.8f);
        }
        for (float a = a0 + 0.8f; a < a1; a += 1.1f) {    // the iron cresting
            const Vec3 p = s.at(a, 0, peak);
            Mesh& m = s.fineAt(p, NySkin::Metal);
            beam(m, p, p + kUp * 0.9f, .035f, kVerdigris * 0.8f);
            ball(m, p + kUp * 0.55f, Vec3(.24f, .20f, .04f), kVerdigris * 0.8f, 2, 4);
            ball(m, p + kUp * 0.98f, Vec3(.08f, .13f, .08f), kVerdigris * 0.8f, 2, 4);
        }
        beam(s.big(NySkin::Patina), s.at(a0, 0, peak), s.at(a1, 0, peak), .14f, kVerdigris * 0.8f);
    }

    void transept(float side) {
        const float mid = 0.5f * (kTransA0 + kTransA1), h = 0.5f * (kTransA1 - kTransA0);
        const Vec3 dir = side > 0 ? kNorth : kSouth;
        const Face f(s.at(mid, side * kTransW), dir);
        portal(f, -h, h, 11.5f, 0, 1.7f, 5.4f, 4, 12.4f);
        bay(f, -h, h, 11.5f, kNaveTop, Open{ 0, 14.4f, 21.6f, 4.0f, 0.9f }, 6, 0.9f);
        slab(stone, f, -h, h, kNaveTop, kNaveTop + 0.5f, 0, 0.4f, kMarble);
        gable(stone, f, -h, h, kNaveTop + 0.5f, kRidge + 0.6f, 0, kMarble);
        raking(stone, f, -h, h, kNaveTop + 0.5f, kRidge + 0.6f, 0.7f, -0.6f, 0.45f, kMarble);
        ring(fine(f.o), f, 0, 35.4f, 1.3f, 1.75f, 0, 0.3f, kMarble, 18);
        disc(fine(f.o), f, 0, 35.4f, 1.3f, 0.04f, kGlass, 18);
        for (int k = 0; k < 6; ++k) { const float a = PI * (float)k / 3.0f; bar(fine(f.o), f, 0, 35.4f, std::sin(a) * 1.3f, 35.4f + std::cos(a) * 1.3f, .07f, .04f, .2f, kMarble); }
        stoneCross(stone, f.at(0, kRidge + 1.2f, -0.1f), kEast, 2.4f, kMarble);
        for (float q : { -1.0f, 1.0f }) {
            buttress(f, q * (h - 0.8f), 0.8f, 0, kNaveTop - 2.0f, 1.7f);
            pinnacle(stone, f.at(q * (h - 0.8f), kNaveTop - 1.0f, 0.1f), 0.9f, 5.5f, 8.0f, kMarble);
            // The sides of the arm, from the aisle out.
            const Face g(s.at(mid + (side > 0 ? -q : q) * h, side * 0.5f * (kTransW + kNaveW)), side > 0 ? (q < 0 ? kEast : kWest) : (q < 0 ? kWest : kEast));
            const float w = 0.5f * (kTransW - kNaveW);
            const float o = dot(g.u, dir) > 0 ? 1.0f : -1.0f, cut = o * (kAisleW - .5f * (kTransW + kNaveW));
            bay(g, std::min(cut, o * w), std::max(cut, o * w), 0, kNaveTop, Open{ o * 3.9f, 15.5f, 23.0f, 1.8f, 1.0f }, 3);
            // Below the aisle's roof this wall is inside the church, and open.
            facing(stone, g.n, g.at(cut, 14.9f), g.at(cut, kNaveTop), g.at(-o * w, kNaveTop), g.at(-o * w, kNaveFoot + .7f), kMarble);
            sweep(stone, { g.at(-w, 0), g.at(w, 0) }, false, kNaveTop - 0.5f, { { 0, 0 }, { .4f, .35f }, { .4f, .65f }, { .15f, .8f }, { .15f, 1.9f }, { .3f, 1.95f }, { .3f, 2.15f }, { -.3f, 2.15f }, { -.3f, .6f } }, kMarble);
        }
        for (float q : { -1.0f, 1.0f }) {
            facing(roof, kUp, s.at(mid + q * h, side * kTransW, kNaveTop + .4f), s.at(mid + q * h, 0, kNaveTop + .4f), s.at(mid, 0, kRidge), s.at(mid, side * kTransW, kRidge), kSlate);
        }
        beam(metal, s.at(mid, 0, kRidge), s.at(mid, side * kTransW, kRidge), .14f, kVerdigris * 0.8f);
        s.stairs(Face(s.at(mid, side * (kTransW + 0.9f)), dir), -4.2f, 4.2f, 7, kFloor / 7.0f, 0.38f, kMarbleDim);
        slab(stone, f, -4.2f, 4.2f, 0, kFloor, -1.6f, 0.9f, kMarbleDim);
        s.solid(f, -4.2f, 4.2f, 0, kFloor, 0, 0.9f);
        for (float q : { -1.0f, 1.0f }) s.wallLantern(f, q * 4.6f, 4.6f, 0.05f, 1.1f);
        auto box3 = [&](float a0, float a1, float w0, float w1, float y0, float y1) { s.solid(a0, a1, std::min(side * w0, side * w1), std::max(side * w0, side * w1), y0, y1); };
        box3(kTransA0, kTransA1, kAisleW, kTransW, 0, kFloor);
        box3(kTransA0, kInTransA0, kInAisle, kTransW, kFloor, kNaveTop);
        box3(kInTransA1, kTransA1, kInAisle, kTransW, kFloor, kNaveTop);
        box3(kInTransA0, mid - 1.7f, kInTrans, kTransW, kFloor, kNaveTop);
        box3(mid + 1.7f, kInTransA1, kInTrans, kTransW, kFloor, kNaveTop);
        box3(mid - 1.7f, mid + 1.7f, kInTrans, kTransW, 4.95f, kNaveTop);
        box3(kTransA0, kTransA1, kInNave, kTransW, kNaveTop, kNaveTop + 6);
        for (float q : { -1.0f, 1.0f }) s.solid(f, q * (h - 0.8f) - 0.8f, q * (h - 0.8f) + 0.8f, 0, 12.0f, 0, 1.7f);
    }

    void body() {
        for (float side : { -1.0f, 1.0f }) {
            auto run = [&](float a0, float a1, int bays) {
                for (int i = 0; i < bays; ++i) {
                    // Walked with the outside on the right: east on the south side.
                    const float t0 = lerpf(a0, a1, (float)i / (float)bays), t1 = lerpf(a0, a1, (float)(i + 1) / (float)bays);
                    const float s0 = side < 0 ? t0 : t1, s1 = side < 0 ? t1 : t0;
                    const bool pier = i > 0 || a0 > kTowerA1 + 1.0f;
                    const bool here = side < 0 ? pier : i + 1 < bays || a1 == kApseA;
                    naveBay(s.at(s0, side * kAisleW), s.at(s1, side * kAisleW), s.at(s0, side * kNaveW), s.at(s1, side * kNaveW), here && std::fabs(s0 - kTransA1) > 0.1f);
                    if (here && std::fabs(s0 - kTransA1) > 0.1f)
                        s.solid(s0 - 0.62f, s0 + 0.62f, side * (kAisleW + 1.05f) - 1.05f, side * (kAisleW + 1.05f) + 1.05f, 0, 14.0f);
                }
            };
            run(kTowerA1, kTransA0, 10);
            run(kTransA1, kApseA, 3);
            transept(side);
        }
        pitched(kFrontA + 1.4f, kApseA, kNaveW, kNaveTop + 0.3f, kRidge);
        // The apse, half a decagon walked from south to north.
        std::vector<Vec3> in, ex;
        for (int i = 0; i <= 5; ++i) {
            const float a = PI * ((float)i / 5.0f - 0.5f);
            in.push_back(s.at(kApseA + std::cos(a) * kNaveW, std::sin(a) * kNaveW));
            ex.push_back(s.at(kApseA + std::cos(a) * kAisleW, std::sin(a) * kAisleW));
        }
        for (size_t i = 0; i < 5; ++i) {
            naveBay(ex[i], ex[i + 1], in[i], in[i + 1], true);
            tri(roof, kUp, in[i] + kUp * (kNaveTop + .3f), in[i + 1] + kUp * (kNaveTop + .3f), s.at(kApseA, 0, kRidge), kSlate);
            beam(fine(in[i]), in[i] + kUp * (kNaveTop + .3f), s.at(kApseA, 0, kRidge), .07f, kSlate * 0.8f);
        }
        stoneCross(metal, s.at(kApseA, 0, kRidge), kNorth, 2.6f, Vec3(.50f, .36f, .10f));
        // A slender fleche of lead and oak over the crossing.
        const Vec3 x = s.at(0.5f * (kTransA0 + kTransA1), 0, kRidge - 2.0f);
        lathe(metal, x, { { 2.1f, 0 }, { 2.1f, 3.0f }, { 2.4f, 3.2f }, { 2.4f, 3.5f }, { 1.6f, 3.6f }, { 1.6f, 7.4f }, { 2.0f, 7.7f }, { 2.0f, 8.0f }, { 1.5f, 8.1f } }, kSlate * 1.3f, 8);
        for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * ((float)i + 0.5f) / 8.0f;
            const Face f(x + Vec3(std::sin(a), 0, std::cos(a)) * 1.49f, Vec3(std::sin(a), 0, std::cos(a)));
            infill(metal, f, Open{ 0, 4.0f, 6.0f, 0.36f, 1.2f }, 0.03f, kIron * 0.5f, 3);
            gable(metal, f, -0.75f, 0.75f, 8.0f, 9.7f, 0.2f, kSlate * 1.5f);
            pinnacle(metal, x + Vec3(std::sin(a + .39f), 0, std::cos(a + .39f)) * 2.2f + kUp * 3.4f, 0.15f, 3.8f, 1.9f, kSlate * 1.5f);
        }
        spire(metal, x + kUp * 8.0f, 1.55f, 17.0f, 8, kSlate * 1.3f, 7);
        stoneCross(metal, x + kUp * 24.6f, kNorth, 1.9f, Vec3(.50f, .36f, .10f));

        churchSolids();
        s.backing(kFrontA + 2.9f, 144.1f, -14.4f, 14.4f, kFloor - .05f, 14.0f, { kWest });
        s.backing(kInTransA0, kInTransA1, -kInTrans, kInTrans, kFloor - .06f, 12.0f);
    }

    // The floor, the outer walls, what is over the aisles and the vault. Piers and
    // furniture belong to the rooms.
    void churchSolids() {
        const float end = kApseA + 14.0f;
        s.solid(kFrontA + 1.0f, kApseA, -kAisleW, kAisleW, 0, kFloor);
        // West wall either side of the great door, and over it.
        for (float q : { -1.0f, 1.0f }) s.solid(kFrontA + .9f, kInFront, std::min(q * 2.3f, q * kNaveW), std::max(q * 2.3f, q * kNaveW), kFloor, kNaveTop);
        s.solid(kFrontA + .9f, kInFront, -2.3f, 2.3f, 5.75f, kNaveTop);
        for (float q : { -1.0f, 1.0f }) {
            auto box3 = [&](float a0, float a1, float w0, float w1, float y0, float y1) { s.solid(a0, a1, std::min(q * w0, q * w1), std::max(q * w0, q * w1), y0, y1); };
            for (const P2& run : { P2{ kTowerA1, kTransA0 }, P2{ kTransA1, kApseA } }) {
                box3(run.x, run.y, kInAisle, kAisleW, kFloor, kAisleTop);
                box3(run.x, run.y, kInNave, kAisleW, 13.3f, kLoft);         // the triforium's floor
                box3(run.x, run.y, 11.7f, kAisleW, kLoft, kNaveFoot);
                box3(run.x, run.y, kInNave, kNaveW, 18.2f, kNaveTop);       // clerestory
            }
            box3(kFrontA + .9f, kTowerA1, kInNave, kNaveW, 18, kNaveTop);
        }
        s.solid(kFrontA + .9f, kApseA + 4.0f, -kNaveW, kNaveW, kNaveTop, kNaveTop + 6.0f);
        // The round end: its wall in steps, the floor and the clerestory in slices.
        for (int i = 0; i < 4; ++i) {
            const float a0 = lerpf(kApseA, end, (float)i / 4.0f), a1 = lerpf(kApseA, end, (float)(i + 1) / 4.0f), d = a1 - kApseA;
            const float w = std::max(std::sqrt(std::max(kAisleW * kAisleW - d * d, 0.0f)), 4.8f);
            s.solid(a0, a1, -w, w, 0, kFloor);
            s.solid(a0, a1, -w, w, 13.3f, kNaveFoot);
        }
        s.solid(kApseA + 13.4f, kApseA + 14.74f, -5.2f, 5.2f, 0, kAisleTop);
        for (float q : { -1.0f, 1.0f }) {
            const P2 in[3] = { { kApseA, kInApse }, { kApseA + 8.37f, 11.52f }, { kApseA + 13.54f, 4.40f } };
            for (int k = 0; k < 2; ++k)
                for (int i = 0, n = k ? 5 : 3; i < n; ++i) {
                    const float a0 = lerpf(in[k].x, in[k + 1].x, (float)i / (float)n), a1 = lerpf(in[k].x, in[k + 1].x, (float)(i + 1) / (float)n), w = lerpf(in[k].y, in[k + 1].y, ((float)i + .5f) / (float)n);
                    s.solid(a0, a1, std::min(q * w, q * (w + 1.3f)), std::max(q * w, q * (w + 1.3f)), kFloor, kAisleTop);
                }
        }
    }

    void parvis() {
        const float top = kFrontA - 5.3f;
        s.stairs(Face(s.at(top, 0), kWest), -21.0f, 21.0f, 7, kFloor / 7.0f, 0.38f, kMarbleDim);
        const std::vector<Vec3> r = rect(s.at(top, -21), s.at(kFrontA + 4.0f, 21));
        for (int i = 0; i < 4; ++i) if (i != 3) { const Face f = Face::between(r[(size_t)i], r[(size_t)(i + 1) % 4]); panel(stone, f, 0, length(r[(size_t)(i + 1) % 4] - r[(size_t)i]), 0, kFloor, 0, kMarbleDim); }
        lid(stone, r, kFloor, kMarbleDim);
        s.solid(top, kFrontA + 1.0f, -21, 21, 0, kFloor);
        for (float q : { -1.0f, 1.0f }) {
            // A pier with a bronze standard at each end of the steps.
            const Vec3 p = s.at(top - 1.6f, q * 22.0f);
            sweep(stone, rect(p - Vec3(1.8f, 0, .9f), p + Vec3(1.8f, 0, .9f)), true, 0, { { .12f, 0 }, { .12f, .3f }, { 0, .4f }, { 0, 1.35f }, { .14f, 1.45f }, { .14f, 1.65f } }, kMarble);
            lid(stone, rect(p - Vec3(1.94f, 0, 1.04f), p + Vec3(1.94f, 0, 1.04f)), 1.65f, kMarble);
            s.solid(top - 3.5f, top + 0.3f, q * 22.0f - 1.0f, q * 22.0f + 1.0f, 0, 1.65f);
            s.lampPost(p + kUp * 1.65f, 4.2f, 4);
            for (float u : { 5.0f, 8.4f }) s.wallLantern(Face(s.at(kFrontA + 0.8f, 0), kWest), q * u, 5.4f, 0.1f, 1.2f, u < 6);
            s.wallLantern(Face(s.at(kFrontA - 1.25f, 0), kWest), q * 18.75f, 5.2f, 0, 1.1f, false);
            s.light(s.at(kFrontA - 2.5f, q * 14.0f, 5.5f), 220, 16);
        }
        s.light(s.at(kFrontA - 2.5f, 0, 6.5f), 300, 20);
        // Notice board of the parish by the steps.
        const Face f(s.at(3.2f, -25.6f), kWest);
        Mesh& w = s.midAt(f.o, NySkin::Wood);
        slab(w, f, -.95f, .95f, 1.0f, 2.3f, -.06f, .06f, kOak);
        slab(w, Face(f.o, kEast), -.95f, .95f, 1.0f, 2.3f, -.06f, .06f, kOak);
        for (float q : { -.85f, .85f }) box(w, f.at(q, .7f), Vec3(.06f, .7f, .06f), kOak);
        slab(s.midAt(f.o, NySkin::Plaster), f, -.82f, .82f, 1.1f, 2.2f, 0, .075f, Vec3(.04f, .04f, .045f));
        text(s.midAt(f.o, NySkin::Plaster), f, 0, 1.92f, .15f, "ST ALDRIC'S", Vec3(.72f, .70f, .62f), .07f, .09f);
        const char* const lines[] = { "MASS 7 9 12", "CHOIR 5.30", "ALL WELCOME" };
        for (int i = 0; i < 3; ++i) text(s.tinyAt(f.o, NySkin::Plaster), f, 0, 1.66f - .21f * (float)i, .10f, lines[i], Vec3(.72f, .70f, .62f), .07f, .085f);
        s.solid(f, -.95f, .95f, 0, 2.3f, -.08f, .08f, Surface::Wood);
        s.treePit(s.at(2.6f, 26.5f), 8.0f, 2.2f);
    }

    // The parish house: the same marble, but a house: square windows with labels,
    // three gables to Madison Avenue, chimneys.
    void parishHouse() {
        const float a0 = 186, a1 = 220, w = 13, eave = 10.8f, peak = 18.5f;
        const std::vector<Vec3> plan = rect(s.at(a0, -w), s.at(a1, w));
        Mesh& brick = s.big(NySkin::Stone);
        for (size_t e = 0; e < 4; ++e) {
            const Vec3 p = plan[e], q = plan[(e + 1) % 4];
            const Face f = Face::between(p, q);
            const float run = length(q - p);
            const int n = (int)(run / 3.4f);
            const float step = run / (float)n;
            for (int fl = 0; fl < 3; ++fl) {
                const float y0 = fl ? 0.8f + 3.4f * (float)fl : 0.0f, y1 = fl == 2 ? eave : 0.8f + 3.4f * (float)(fl + 1);
                for (int i = 0; i < n; ++i) {
                    const float u = step * ((float)i + 0.5f), base = 0.8f + 3.4f * (float)fl;
                    const bool door = fl == 0 && i == n / 2 && (e == 1 || e == 3);
                    const Open o = door ? Open{ u, 0.45f, 2.5f, 0.85f, 1.0f } : Open{ u, base + 0.95f, base + 2.75f, 0.72f, -1.0f };
                    pierced(brick, f, step * (float)i, step * (float)(i + 1), y0, y1, o, 0.32f, kMarbleDim, 3);
                    const bool lit = s.rnd() < 0.35f && !door;
                    infill(door ? s.big(NySkin::Wood) : lit ? s.body.glow : metal, f, o, -0.3f, door ? kOak : lit ? kLitRoom : kGlass, 3);
                    Mesh& m = fine(f.at(u, 0));
                    surround(m, f, o, 0, 0.16f, 0, 0.07f, kMarble, 3);
                    if (door) {
                        surround(m, f, o, 0.16f, 0.5f, 0, 0.32f, kMarble, 4);
                        s.stairs(f.by(u, 0, 0.9f), -1.6f, 1.6f, 3, 0.15f, 0.36f, kMarbleDim);
                        slab(brick, f, u - 1.6f, u + 1.6f, 0, 0.45f, -0.35f, 0.9f, kMarbleDim);
                        s.solid(f, u - 1.6f, u + 1.6f, 0, 0.45f, 0, 0.9f);
                        s.wallLantern(f, u + 1.7f, 2.7f, 0, 0.8f);
                        continue;
                    }
                    slab(m, f, u - 0.95f, u + 0.95f, o.spring + 0.18f, o.spring + 0.34f, 0, 0.2f, kMarble);      // label
                    for (float q2 : { -0.92f, 0.92f }) slab(m, f, u + q2 - 0.07f, u + q2 + 0.07f, o.spring - 0.35f, o.spring + 0.18f, 0, 0.18f, kMarble);
                    slab(m, f, u - 0.05f, u + 0.05f, o.y0, o.spring, -0.29f, -0.12f, kMarble);
                    slab(m, f, u - o.w, u + o.w, o.spring - 0.66f, o.spring - 0.56f, -0.29f, -0.13f, kMarble);
                }
            }
        }
        sweep(brick, plan, true, 0, { { .3f, 0 }, { .3f, .6f }, { 0, .85f } }, kMarbleDim);
        sweep(brick, plan, true, eave - 0.3f, { { 0, 0 }, { .4f, .3f }, { .4f, .5f }, { .2f, .6f } }, kMarble);
        // Roof along Madison Avenue with a cross gable in the middle of either side.
        const float mid = 0.5f * (a0 + a1), e = 0.4f;
        for (float q : { -1.0f, 1.0f }) {
            facing(roof, kUp, s.at(mid + q * (17 + e), -w - e, eave + .1f), s.at(mid + q * (17 + e), w + e, eave + .1f), s.at(mid, w + e, peak), s.at(mid, -w - e, peak), kSlate);
            const Face end(s.at(mid, q * w), q > 0 ? kNorth : kSouth), front(s.at(q > 0 ? a1 : a0, 0), q > 0 ? kEast : kWest);
            gable(brick, end, -17, 17, eave, peak - .2f, 0, kMarbleDim);
            raking(brick, end, -17.4f, 17.4f, eave, peak, 0.35f, -0.2f, 0.45f, kMarble);
            bay(end.by(0, 0, 0.03f), -1.7f, 1.7f, eave + 0.8f, eave + 4.6f, Open{ 0, eave + 1.4f, eave + 2.7f, 1.0f, 1.0f }, 2, 0.02f);
            for (float g : { -8.0f, 0.0f, 8.0f }) {
                const float hw = g == 0.0f ? 3.6f : 2.4f, top = eave + hw * 1.35f, back = (top - eave) / (peak - eave) * (17 + e);
                const Face d = front.by(g, 0, 0.05f);
                gable(brick, d, -hw, hw, eave + .1f, top, 0, kMarbleDim);
                raking(brick, d, -hw - .2f, hw + .2f, eave, top, .3f, -.1f, .3f, kMarble);
                for (float r : { -1.0f, 1.0f }) facing(roof, kUp, d.at(r * hw, eave + .1f), d.at(0, top), d.at(0, top, -back), d.at(r * hw, eave + .1f, -0.3f), kSlate);
                const Open o{ 0, eave + 0.7f, eave + 1.5f + (g == 0.0f ? .7f : 0), 0.5f, 1.0f };
                infill(metal, d, o, 0.03f, kGlass, 3);
                surround(fine(d.o), d, o, 0, 0.2f, 0, 0.16f, kMarble, 3);
            }
            for (float t : { -7.0f, 7.0f }) {           // chimneys in pairs of octagonal shafts
                const Vec3 p = s.at(mid + q * 6.0f, t, 13.5f);
                box(brick, p + kUp * 2.2f, Vec3(.6f, 2.2f, 1.1f), kMarbleDim);
                for (float z : { -.55f, .55f }) lathe(brick, p + Vec3(0, 4.4f, z), { { .45f, 0 }, { .36f, .3f }, { .36f, 2.0f }, { .5f, 2.2f }, { .5f, 2.5f }, { .3f, 2.5f }, { .3f, 2.2f } }, kMarble, 8);
            }
        }
        s.solid(a0, a1, -w, w, 0, eave + 3.0f);
    }

    void garth() {
        // Behind the apse: a cloister walk on the south, a lawn with a pool, a cross.
        const Vec3 pave(.40f, .38f, .34f);
        s.paving(148, 185, -26, 26, pave);
        s.joints(148, 185, -26, 26, 3.7f, pave * .7f);
        s.lawn(150.5f, 163, -15, -2.5f); s.lawn(170, 182.5f, -15, -2.5f);
        s.lawn(150.5f, 163, 2.5f, 21); s.lawn(170, 182.5f, 2.5f, 21);
        s.basin(s.at(166.5f, 0), 2.6f, 1, kMarbleDim);
        for (float q : { -1.0f, 1.0f }) for (float a : { 156.5f, 176.5f }) {
            s.tree(s.at(a, q * 9.0f), 8.5f, 2.6f);
            s.bench(s.at(a, q * 1.75f), q > 0 ? kSouth : kNorth);
        }
        for (float a : { 160.5f, 172.5f }) s.lampPost(s.at(a, 1.8f), 3.3f);
        s.statue(s.at(166.5f, 13), kSouth, 1.5f, 2.1f, Pose::Blessing, kMarble, "PAX");
        // The cloister: open to the garth on one side, a wall to the street.
        const float w0 = -25.5f, w1 = -20.5f, y = 4.6f;
        const Face in(s.at(166.5f, w1), kNorth), outer(s.at(166.5f, w0), kSouth), inner(s.at(166.5f, w1 - .45f), kSouth);
        const int n = 10;
        for (int i = 0; i < n; ++i) {
            const float u = -18.0f + 3.6f * ((float)i + .5f);
            const Open o{ u, i == 5 ? 0.0f : 0.75f, 2.2f, 1.3f, 0.8f };
            pierced(stone, in, u - 1.8f, u + 1.8f, 0, y, o, 0.45f, kMarble, 4);
            pierced(stone, inner, -u - 1.8f, -u + 1.8f, 0, y, Open{ -u, o.y0, o.spring, o.w, o.point }, 0, kMarble, 4);
            if (i != 5) tracery(fine(in.at(u, 0)), in, o, 2, -.3f, -.12f, kMarble);
            pierced(stone, outer, u - 1.8f, u + 1.8f, 0, y, Open{ u, 1.4f, 2.6f, .5f, 1.0f }, .3f, kMarbleDim, 3);
            infill(metal, outer, Open{ u, 1.4f, 2.6f, .5f, 1.0f }, -.3f, kGlass, 3);
            if (i) buttress(outer, u - 1.8f, .3f, 0, 3.6f, .7f);
            if (i) buttress(in, u - 1.8f, .22f, 0, 3.6f, .5f);
            if (i != 5) s.solid(in, u - 1.8f, u + 1.8f, 0, .75f, -.45f, 0);
            else for (float q : { -1.55f, 1.55f }) s.solid(in, u + q - .25f, u + q + .25f, 0, 3, -.45f, 0);
        }
        panel(stone, Face(s.at(166.5f, w0 + .3f), kNorth), -18, 18, 0, y, 0, kMarbleDim);
        for (float a : { 148.5f, 184.5f }) {
            const Face end(s.at(a, .5f * (w0 + w1)), a < 160 ? kWest : kEast);
            const Open o{ 0, 0, 2.6f, 1.1f, 1.0f };
            pierced(stone, end, -2.5f, 2.5f, 0, y, o, .4f, kMarble, 4);
            pierced(stone, Face(end.at(0, 0, -.4f), -end.n), -2.5f, 2.5f, 0, y, o, 0, kMarble, 4);
            gable(stone, end, -2.5f, 2.5f, y, 6.7f, 0, kMarble);
            raking(stone, end, -2.8f, 2.8f, y - .25f, 6.8f, .25f, -.2f, .3f, kMarble);
            for (float q : { -1.8f, 1.8f }) s.solid(end, q - .7f, q + .7f, 0, y, -.4f, 0);
        }
        for (float q : { -1.0f, 1.0f }) {
            const float e = q > 0 ? w1 + .3f : w0 - .3f, m = .5f * (w0 + w1);
            facing(roof, kUp, s.at(148.3f, e, y - .1f), s.at(184.7f, e, y - .1f), s.at(184.7f, m, 6.8f), s.at(148.3f, m, 6.8f), kSlate);
            facing(s.big(NySkin::Wood), -kUp, s.at(148.6f, e, y - .12f), s.at(184.4f, e, y - .12f), s.at(184.4f, m, 6.75f), s.at(148.6f, m, 6.75f), kOak);
        }
        s.solid(148.5f, 184.5f, w0, w0 + .3f, 0, y);
        for (float a : { 157.0f, 176.0f }) s.wallLantern(Face(s.at(a, w0 + .3f), kNorth), 0, 2.7f, 0, .7f);
    }

    void close() {
        // Lawns and railings along both streets and round the parish house.
        for (float q : { -1.0f, 1.0f }) {
            const float e = q * (s.half - 0.5f);
            for (float a : { 26.0f, 111.0f }) {
                const float a1 = a < 50 ? 89.0f : 144.0f, w0 = std::min(q * 19.2f, q * 28.4f), w1 = std::max(q * 19.2f, q * 28.4f);
                s.lawn(a, a1, w0, w1);
                for (float t = a + 5; t < a1 - 3; t += 10.5f) s.tree(s.at(t, q * 25.0f), 6.5f + 2.5f * s.rnd(), 1.9f + .5f * s.rnd());
                s.hedge(a + 1.0f, a1 - 1.0f, std::min(q * 27.2f, q * 28.1f), std::max(q * 27.2f, q * 28.1f), 0.95f);
                for (float t = a; t < a1 - 20; t += 28) s.fence(s.at(t, e), s.at(std::min(t + 28.0f, a1), e), 1.9f);
            }
            s.fence(s.at(14, e), s.at(26, e), 1.9f);
            s.fence(s.at(14, e), s.at(14, q * 21.0f), 1.9f);
            s.fence(s.at(82, e), s.at(94.5f, e), 1.9f);           // a gate at the transept door
            s.fence(s.at(107.5f, e), s.at(111, e), 1.9f);
            s.fence(s.at(139, e), s.at(163, e), 1.9f);
            s.fence(s.at(170, e), s.at(200, e), 1.9f);
            s.fence(s.at(200, e), s.at(s.len - .5f, e), 1.9f);
            s.fence(s.at(s.len - .5f, e), s.at(s.len - .5f, q * 3.0f), 1.9f);
            for (float a : { 94.5f, 107.5f, 163.0f, 170.0f }) {   // gate piers
                const Vec3 p = s.at(a, e);
                pinnacle(s.midAt(p, NySkin::Marble), p, .34f, 2.1f, 1.3f, kMarble);
                s.solid(a - .34f, a + .34f, e - .34f, e + .34f, 0, 2.6f);
            }
            s.lawn(188, 218, std::min(q * 15.5f, q * 28.4f), std::max(q * 15.5f, q * 28.4f));
            s.hedge(189, 217, std::min(q * 14.2f, q * 15.0f), std::max(q * 14.2f, q * 15.0f), 0.8f);
            for (float a : { 193.0f, 203.0f, 213.0f }) s.tree(s.at(a, q * 23.0f), 8.0f, 2.5f);
            s.lawn(223.5f, s.len - 1.4f, std::min(q * 3.2f, q * 28.4f), std::max(q * 3.2f, q * 28.4f));
            for (float w : { 8.0f, 18.0f }) s.tree(s.at(229.5f, q * w), 6.5f, 2.0f);
            s.lampPost(s.at(s.len - 3.0f, q * 2.4f), 3.6f);
            for (float a : { 91.0f, 111.5f }) s.lampPost(s.at(a, q * 28.4f), 3.4f);
        }
    }
};
} // namespace

void cathedral(const NewYork& city, NyDetail& out) {
    Site s(city, NySite::Cathedral, out);
    Church c(s);
    c.westFront();
    c.tower(-1);
    c.tower(1);
    c.body();
    c.parvis();
    c.parishHouse();
    c.garth();
    c.close();
    s.name("St Aldric's Cathedral", s.at(60, 0));
    s.done();
}

} // namespace nyb
} // namespace pm
