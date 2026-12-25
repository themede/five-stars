// =============================================================================
//  QueensElKit.h - what the three railways of the borough are made of: shapes of
//  riveted iron, rails and ties along any line, fences, and the rolling stock that
//  stands in the yard and runs over the viaduct. For QueensEl, QueensHigh, QueensYard.
// =============================================================================
#pragma once
#include "QueensEl.h"
#include "QueensKit.h"

namespace pm {
namespace queenspart {
namespace rail {
const Vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
const Vec3 kRailHead(.40f, .385f, .37f), kRailSide(.17f, .11f, .08f), kTie(.15f, .115f, .085f), kBallast(.30f, .285f, .265f);
// The el's paint: sea green gone pale in the sun, darker where the rain does not reach.
const Vec3 kPaint(.35f, .43f, .38f), kPaintDark(.21f, .27f, .235f), kCream(.60f, .52f, .37f), kOxblood(.27f, .075f, .05f), kEnamel(.035f, .11f, .10f);
constexpr float kGauge = .7175f;

struct Layers {                                    // across the borough, across a street, beside it
    NyPatches base, fine, close;
    NyDetail& out;
    explicit Layers(NyDetail& d, float mid = 130.0f, float small = 50.0f) : base(80.0f, 0.0f), fine(40.0f, mid), close(24.0f, small), out(d) {}
    void finish() { base.into(out); fine.into(out); close.into(out); }
};

// A bar with four long faces and open ends, half as wide as `x`, half as high as `y`.
inline void bar(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& x, const Vec3& y, const Vec3& col) {
    auto side = [&](const Vec3& o, const Vec3& u) { facing(m, o, a + o - u, b + o - u, b + o + u, a + o + u, col); };
    side(x, y); side(-x, y); side(y, x); side(-y, x);
}
// A flat iron seen from both sides; `w` is half its width.
inline void strap(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& w, const Vec3& col) {
    const Vec3 n = normalizeSafe(cross(b - a, w), Y);
    facing(m, n, a - w, b - w, b + w, a + w, col);
    facing(m, -n, a - w, b - w, b + w, a + w, col * .88f);
}
// Diagonals from chord to chord: the chords run a to b, `w` either side of it. Crossed, or a zigzag.
inline void lacing(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& w, int n, float half, const Vec3& col, bool crossed = false) {
    const Vec3 thick = normalizeSafe(b - a, Y) * half;
    for (int i = 0; i < n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n), q = lerp(a, b, (float)(i + 1) / (float)n);
        const float s = i & 1 ? -1.0f : 1.0f;
        strap(m, p - w * s, q + w * s, thick, col);
        if (crossed) strap(m, p + w * s, q - w * s, thick, col * .94f);
    }
}
// Part of a circle in the plane of u and v, as a bent bar.
inline void hoop(SimpleMeshData& m, const Vec3& c, const Vec3& u, const Vec3& v, float r, float a0, float a1, int parts, const Vec3& w, float thick,
    const Vec3& col) {
    auto at = [&](int i) { const float a = lerpf(a0, a1, (float)i / (float)parts); return u * std::cos(a) + v * std::sin(a); };
    for (int i = 0; i < parts; ++i) {
        const Vec3 p = at(i), q = at(i + 1);
        for (float s : { 1.0f, -1.0f }) facing(m, (p + q) * s, c + p * (r + s * thick) - w, c + q * (r + s * thick) - w, c + q * (r + s * thick) + w,
            c + p * (r + s * thick) + w, col);
        for (float s : { 1.0f, -1.0f }) facing(m, w * s, c + p * (r - thick) + w * s, c + q * (r - thick) + w * s, c + q * (r + thick) + w * s,
            c + p * (r + thick) + w * s, col);
    }
}
inline void slab(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& col, const Vec3* roof = nullptr) {
    const Vec3 lo = minV(a, b), hi = maxV(a, b);
    box(m, (lo + hi) * .5f, (hi - lo) * .5f, col, roof);
}
inline void slabSolid(NyDetail& d, const Vec3& a, const Vec3& b, Surface s) {
    const Vec3 lo = minV(a, b), hi = maxV(a, b);
    d.solid((lo + hi) * .5f, (hi - lo) * .5f, s);
}
// Something that leans on a slope: boxes in short lengths, so no body slips under or over.
inline void slopeSolid(NyDetail& d, const Vec3& a, const Vec3& b, float high, float every = 1.7f) {
    const int n = std::max(1, (int)std::ceil(lengthXZ(b - a) / (std::fabs(b.y - a.y) < .05f ? 40.0f : every)));
    for (int i = 0; i < n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n), q = lerp(a, b, (float)(i + 1) / (float)n), lo = minV(p, q), hi = maxV(p, q);
        d.solid(Vec3(.5f * (lo.x + hi.x), .5f * (lo.y + hi.y + high), .5f * (lo.z + hi.z)),
                Vec3(std::max(.5f * (hi.x - lo.x), .045f), .5f * (hi.y - lo.y + high), std::max(.5f * (hi.z - lo.z), .045f)), Surface::Metal);
    }
}

// A stair of planks between two strings, open under it: `foot` on the ground, climbing along the axis `dir`.
inline void openStair(Layers& k, const Vec3& foot, const Vec3& dir, float wide, float rise, float run, int n, const Vec3& planks, const Vec3& iron) {
    const Vec3 r = cross(Y, dir) * (.5f * wide), step = dir * (run / (float)n), up = Y * (rise / (float)n);
    for (int i = 0; i < n; ++i) {
        const Vec3 a = foot + step * (float)i + up * (float)(i + 1), e = a + step * 1.05f;       // each a finger under the next
        slab(k.fine.at(a).of(NySkin::Wood), a - r - Y * .05f - step * .08f, e + r, planks * (i & 1 ? 1.0f : 1.08f));
        slabSolid(k.out, a - r - Y * std::min(.34f, a.y - foot.y), e + r, Surface::Wood);
    }
    for (float s : { -1.0f, 1.0f }) bar(k.base.at(foot).of(NySkin::Metal), foot + r * (s * 1.03f) + Y * .02f,
        foot + r * (s * 1.03f) + dir * run + Y * (rise - .06f), r * (.035f / length(r)), Y * .17f, iron);
}

// ---- track ------------------------------------------------------------------
using Line = std::vector<Vec3>;                    // the tops of the ties, along the middle
// The right hand at each corner of a line, stretched so that a bend keeps its width.
inline Vec3 aside(const Line& l, size_t i) {
    const Vec3 in = normalizeSafe(l[i ? i : 1] - l[i ? i - 1 : 0], X),
        out = normalizeSafe(l[i + 1 < l.size() ? i + 1 : i] - l[i + 1 < l.size() ? i : i - 1], X);
    const Vec3 r = normalizeSafe(cross(Y, in + out), Z);
    return r * (1.0f / std::max(.5f, dot(r, normalizeSafe(cross(Y, in), Z))));
}
// Two rails: a head that shines and rusty sides.
inline void rails(SimpleMeshData& m, const Line& l, float high, float half = .036f, float gauge = kGauge, const Vec3& head = kRailHead,
    int only = -1) {
    for (size_t i = 0; i + 1 < l.size(); ++i) {
        if (only >= 0 && i != (size_t)only) continue;       // one stretch, mitred to its neighbours
        const Vec3 ra = aside(l, i), rb = aside(l, i + 1), up = Y * high;
        for (float s : { -gauge, gauge }) {
            const Vec3 a = l[i] + ra * s, b = l[i + 1] + rb * s, wa = ra * half, wb = rb * half;
            facing(m, Y, a - wa + up, b - wb + up, b + wb + up, a + wa + up, head);
            facing(m, -ra, a - wa, b - wb, b - wb + up, a - wa + up, kRailSide);
            facing(m, ra, a + wa, b + wb, b + wb + up, a + wa + up, kRailSide);
        }
    }
}
// Ties: a top and two long sides; `deep` more than the bed gives them an underside, for a track with nothing under it.
template <class Mesh> void ties(Mesh&& at, const Line& l, float pitch, float halfLong, float deep, bool under, uint32_t seed,
    const Vec3& col = kTie) {
    float left = .5f * pitch;
    for (size_t i = 0; i + 1 < l.size(); ++i) {
        const Vec3 d = l[i + 1] - l[i];
        const float len = length(d);
        const Vec3 f = d * (1.0f / std::max(len, 1e-4f)), r = normalizeSafe(cross(Y, f), Z) * halfLong, u = cross(f, normalizeSafe(r, Z));
        for (; left < len; left += pitch) {
            const Vec3 c = l[i] + f * left, w = f * .115f, k = col * pick(seed, .78f, 1.22f), dn = u * -deep;
            SimpleMeshData& m = at(c);
            facing(m, u, c - r - w, c + r - w, c + r + w, c - r + w, k);
            for (float s : { -1.0f, 1.0f }) facing(m, f * s, c - r + w * s, c + r + w * s, c + r + w * s + dn, c - r + w * s + dn, k * .8f);
            if (under) facing(m, -u, c - r - w + dn, c + r - w + dn, c + r + w + dn, c - r + w + dn, k * .7f);
        }
        left -= len;
    }
}
// ---- the elevated line --------------------------------------------------------
constexpr float kTieTop = 8.86f, kColumn = 7.75f, kBentTop = 8.16f, kBentLow = 6.95f, kFascia = 4.5f;
constexpr float kEdge = 3.50f, kBack = 7.30f, kMezzY = 5.80f, kMezzTop = 8.08f, kStair0 = 8.30f, kStair1 = 9.74f, kGoing = .28f, kRest = 1.2f,
    kLanding = 2.0f;
constexpr int   kRisesA = 31, kRisesB = 23;         // pavement to ticket house, ticket house to platform
struct ElStop {
    int   i;
    float x, half, w;                              // the middle of the ticket house, half its length, the way its stairs climb
    float footA() const { return -half - (float)(kRisesA - 2) * kGoing - kRest; }     // along the climb, from x
    float topB() const { return half + (float)(kRisesB - 1) * kGoing; }
};
struct ElPlan { std::vector<float> bents; std::vector<ElStop> stops; };
ElPlan elPlan(const Town& town);
void   elStation(const ElStop& s, Layers& k);
inline Vec3 elClock(int station, float side) { return Vec3(queensel::kStationX[station] - 2.4f, 12.56f, kElZ + side * 5.3f); }

// ---- the viaduct --------------------------------------------------------------
// two tracks; rail tops over the deck; the house its trains go into
constexpr float kHighTrack = 2.3f, kHighRail = .20f, kPortalX0 = 3576.0f, kPortalX1 = 3599.6f;
struct HighBay { float x0, x1; bool street; int block, n; };              // between two piers; which block, which bay of it
std::vector<HighBay> highBays();
void underArches(const std::vector<HighBay>& bays, Layers& k);

// The timber and iron that stops a train where the rails end; it is run into going `way` (an axis). Rail top at `at`.
void bumper(Layers& k, const Vec3& at, const Vec3& way);
// Wire netting on posts (or a few plain wires), with something to lean on.
void netting(Layers& k, const Vec3& a, const Vec3& b, float high, const Vec3& post = Vec3(.30f, .32f, .31f), bool wires = true);
// A tall mast with a frame of floodlights.
void floodlight(Layers& k, const Vec3& foot, float high, float yaw);

// ---- rolling stock ------------------------------------------------------------
// Own space: +z forward, origin on the rails under the middle. `body` is seen from
// across the yard, `fine` only from near by; a thing that moves gets both in one.
enum class Stock : int { Box = 0, BoxB, BoxC, Tank, TankB, Hopper, HopperB, Gondola, Flat, Stack, StackB, Caboose, Diesel, Switcher, Steam, Count };
struct StockSize { float half, high; };            // over the ends without the couplers; the roof's height
StockSize stockSize(Stock s);
void stock(Stock s, NyPart& body, NyPart& fine);
// Yard: standing wagons, houses.
void yardHouses(const Here& h, Layers& k);
void yardGround(const Here& h, Layers& k);
// Where the yard's tracks are: 12 of them between two ladders. z of track i; where it leaves the west ladder and joins the east one.
constexpr int   kRoads = 12;
constexpr float kRoadStep = 4.4f, kRoad0 = 931.0f, kLadder = 6.0f, kLadderW = 2046.0f, kLadderE = 3556.0f, kRailTop = .20f;
constexpr float roadZ(int i) { return kRoad0 + kRoadStep * (float)i; }
constexpr float roadW(int i) { return kLadderW + kLadder * kRoadStep * (float)i; }
constexpr float roadE_(int i) { return kLadderE - kLadder * kRoadStep * (float)i; }
constexpr int   kShuntRoad = 5;                    // kept free for the engine that works there
constexpr float kTableX = 3392.0f, kTableZ = roadZ(9), kTableR = 9.6f;   // the turntable, east
constexpr NyRect kShed{ 2084.0f, 963.0f, 2136.0f, 984.6f };            // the engine shed, west
constexpr int   kShedRoad[2] = { 9, 11 };
} // namespace rail
} // namespace queenspart
} // namespace pm
