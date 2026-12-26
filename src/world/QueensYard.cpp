// QueensYard.cpp - Meadow Yard: twelve roads between two ladders of points, wagons
// standing on them in cuts, ballast, buffers, lamps on tall masts, a footbridge from the
// road to the far side, stores of sleepers and rail, and the fence with its gate.
#include "QueensElKit.h"

namespace pm {
namespace queenspart {
namespace rail {
// ============================ what the kit promises ============================
void bumper(Layers& k, const Vec3& at, const Vec3& way) {
    const Vec3 r = cross(Y, way);
    NyPart& f = k.fine.at(at);
    SimpleMeshData& m = f.of(NySkin::Metal);
    for (float s : { -kGauge, kGauge }) {
        bar(m, at + r * s - way * 1.5f, at + r * s + Y * 1.0f, r * .06f, normalize(Y * 1.5f + way) * .06f, kRust * .8f);
        bar(m, at + r * s, at + r * s + Y * 1.12f, r * .06f, way * .06f, kRust * .8f);
        rod(m, at + r * s + Y * .98f - way * .12f, at + r * s + Y * .98f - way * .42f, .10f, .10f, kIron * 2, 8);
        rod(m, at + r * s + Y * .98f - way * .42f, at + r * s + Y * .98f - way * .47f, .21f, .20f, kIron * 1.5f, 12);
    }
    block(f.of(NySkin::Wood), at + Y * .98f, r * 1.25f, Y * .19f, way * .13f, Vec3(.50f, .06f, .04f));
    for (float s : { -.8f, 0.0f, .8f }) block(f.of(NySkin::SignBoard), at + Y * .98f + r * s - way * .135f, r * .17f, Y * .19f, way * .008f, kWhite);
    rod(m, at + Y * 1.17f, at + Y * 1.45f, .025f, .025f, kIron, 6);
    ball(f.glow, at + Y * 1.55f, Vec3(.10f, .11f, .10f), Vec3(1.0f, .06f, .03f), 5, 8);
    k.out.solid(at + Y * .55f, Vec3(std::fabs(r.x) * 1.25f + std::fabs(way.x) * .3f, .62f, std::fabs(r.z) * 1.25f + std::fabs(way.z) * .3f),
        Surface::Metal);
}
void netting(Layers& k, const Vec3& a, const Vec3& b, float high, const Vec3& post, bool wires) {
    const float len = length(b - a);
    if (len < .3f) return;
    const Vec3 d = (b - a) * (1 / len);
    const int n = std::max(1, (int)std::lround(len / 2.8f));
    for (int i = 0; i <= n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n);
        SimpleMeshData& f = k.fine.at(p).of(NySkin::Metal);
        bar(f, p, p + Y * (high + .06f), d * .028f, cross(Y, d) * .028f, post);
        if (i == n) break;
        const Vec3 q = lerp(a, b, (float)(i + 1) / (float)n);
        for (float y : { .06f, high }) strap(f, p + Y * y, q + Y * y, Y * .018f, post);
        if (!wires) { for (float y : { .3f, .6f }) strap(f, p + Y * (y * high), q + Y * (y * high), Y * .014f, post); continue; }
        // The mesh itself, wide enough apart to be drawn as wires.
        SimpleMeshData& c = k.close.at(p).of(NySkin::Metal);
        const int w = std::max(2, (int)std::lround(length(q - p) / .56f));
        const Vec3 s = (q - p) * (1 / (float)w);
        const int up = std::max(2, (int)std::lround(high / .66f));
        const Vec3 u = Y * ((high - .06f) / (float)up);
        for (int j = 0; j + up <= w + up - 1; ++j)
            for (int g = 0; g < 2; ++g) {
                const int from = j - up + 1, x0 = std::max(from, 0), x1 = std::min(from + up, w);
                if (x1 <= x0) continue;
                const Vec3 l = p + Y * .06f + s * (float)x0 + (g ? Y * (high - .06f) - u * (float)(x0 - from) : u * (float)(x0 - from)),
                    e = p + Y * .06f + s * (float)x1 + (g ? Y * (high - .06f) - u * (float)(x1 - from) : u * (float)(x1 - from));
                strap(c, l, e, normalizeSafe(cross(e - l, cross(d, Y)), Y) * .005f, post * .9f);
            }
    }
    k.out.solid((a + b) * .5f + Y * (.5f * high), Vec3(.5f * std::fabs(b.x - a.x) + .05f, .5f * high, .5f * std::fabs(b.z - a.z) + .05f),
        Surface::ThinMetal);
}
void floodlight(Layers& k, const Vec3& foot, float high, float yaw) {
    const Vec3 f = heading(yaw), r = cross(kUp, f);
    SimpleMeshData &b = k.base.at(foot).of(NySkin::Metal), &m = k.fine.at(foot).of(NySkin::Metal);
    box(k.base.at(foot).of(NySkin::BoardConcrete), foot + Y * .3f, Vec3(.7f, .3f, .7f), kConcrete);
    const Vec3 c[4] = { r + f, r - f, -r - f, -r + f };
    for (int i = 0; i < 4; ++i) {
        const Vec3 lo = foot + c[i] * .48f + Y * .6f, hi = foot + c[i] * .22f + Y * high;
        bar(b, lo, hi, X * .035f, Z * .035f, kSteel);
        const Vec3 lo2 = foot + c[(i + 1) % 4] * .48f + Y * .6f, hi2 = foot + c[(i + 1) % 4] * .22f + Y * high;
        for (int j = 0; j < 12; ++j) strap(m, lerp(i + j & 1 ? lo : lo2, i + j & 1 ? hi : hi2, (float)j / 12), lerp(i + j & 1 ? lo2 : lo,
            i + j & 1 ? hi2 : hi, (float)(j + 1) / 12), Y * .02f, kSteel * .85f);
    }
    block(b, foot + Y * (high + .06f), r * 1.7f, Y * .05f, f * .55f, kSteel * .8f);
    railing(m, foot + Y * (high + .1f) - r * 1.7f - f * .5f, foot + Y * (high + .1f) + r * 1.7f - f * .5f, 1.0f, 1.1f, kSteel, 2, .018f);
    for (int i = 0; i < 6; ++i) {
        const Vec3 at = foot + Y * (high + .55f + .72f * (float)(i / 3)) + r * (1.15f * (float)(i % 3 - 1)) + f * .5f, d = normalize(f - Y * .75f),
            u = cross(d, r);
        block(m, at, r * .36f, u * .26f, d * .14f, kIron * 2);
        facing(k.base.at(foot).glow, d, at + d * .15f - r * .32f - u * .22f, at + d * .15f + r * .32f - u * .22f,
            at + d * .15f + r * .32f + u * .22f, at + d * .15f - r * .32f + u * .22f, Vec3(1.0f, .93f, .78f));
    }
    CityLamp l;
    l.pos = foot + Y * (high - .3f) + f * 1.6f; l.color = Vec3(1.0f, .92f, .76f); l.intensity = 1300.0f; l.range = 46.0f; l.outerDeg = 72.0f;
    l.fixture = 0;
    k.out.lamps.push_back(l);
    k.out.solid(foot + Y * (.5f * high), Vec3(.5f, .5f * high, .5f), Surface::Metal);
}

namespace {
constexpr float kBed = .034f, kLine = .07f;        // ballast; the tops of the ties
constexpr float kBridgeX = 2560.0f, kBridgeY = 6.0f;
using S = Stock;

Line bend(const Vec3& a, const Vec3& corner, const Vec3& b) {
    Line l;
    for (int i = 0; i <= 7; ++i) { const float t = (float)i / 7; l.push_back(lerp(lerp(a, corner, t), lerp(corner, b, t), t)); }
    return l;
}
void lay(Layers& k, NyPatches& wood, const Line& l, uint32_t seed) {
    // Straights go down in lengths, so that no patch is wide.
    Line fineLine{ l[0] };
    for (size_t i = 0; i + 1 < l.size(); ++i) {
        const int n = std::max(1, (int)std::ceil(length(l[i + 1] - l[i]) / 60.0f));
        for (int j = 1; j <= n; ++j) fineLine.push_back(lerp(l[i], l[i + 1], (float)j / (float)n));
    }
    for (size_t i = 0; i + 1 < fineLine.size(); ++i) rails(k.base.at(fineLine[i]).of(NySkin::Metal), fineLine, kRailTop - kLine, .036f, kGauge,
        kRailHead, (int)i);
    ties([&](const Vec3& c) -> SimpleMeshData& { return wood.at(c).of(NySkin::Wood); }, fineLine, .96f, 1.28f, .05f, false, seed);
}

// A stand beside the points: a lever, a lamp and a target that says which way they lie.
void pointStand(Layers& k, const Vec3& at, bool thrown) {
    SimpleMeshData& m = k.close.at(at).of(NySkin::Metal);
    box(m, at + Y * .12f, Vec3(.30f, .10f, .18f), kIron * 2);
    rod(m, at + Y * .2f, at + Y * 1.35f, .022f, .022f, kIron * 2, 6);
    beam(m, at + Y * .22f, at + Vec3(.55f, .30f, .12f), .022f, kWhite * .8f);
    const Vec3 d = thrown ? X : Z, col = thrown ? Vec3(.56f, .06f, .04f) : Vec3(.60f, .46f, .07f);
    for (float s : { -1.0f, 1.0f }) rod(m, at + Y * 1.42f, at + Y * 1.42f + d * (s * .012f), .19f, .19f, col, 10);
    ball(k.close.at(at).glow, at + Y * 1.70f, Vec3(.07f, .08f, .07f), thrown ? Vec3(1.0f, .10f, .04f) : Vec3(.15f, 1.0f, .5f), 5, 7);
}

void tracks(Layers& k) {
    NyPatches wood(40.0f, 54.0f);
    auto way = [&](const Line& l, uint32_t salt) { lay(k, wood, l, seedAt(l[0].x, l[0].z, salt)); };
    const Vec3 up = normalize(Vec3(kLadder, 0, 1)), down = normalize(Vec3(kLadder, 0, -1));
    for (int i = 0; i < kRoads; ++i) {
        const float z = roadZ(i), a = roadW(i), b = roadE_(i);
        // ---- ballast: a strip for each road, its ends cut along the ladders ----
        const float z0 = z - (i ? 2.2f : 2.4f), z1 = z + (i + 1 < kRoads ? 2.2f : 2.4f), slope = kLadder;
        for (float x = 0; x < 1; x += .05f) {
            auto at = [&](float t, float q) { const float w = i ? kLadderW + slope * (q - kRoad0) - 19.0f : 2001.0f,
                e = i ? kLadderE - slope * (q - kRoad0) + 19.0f : 3594.0f; return Vec3(lerpf(w, e, t), kBed, q); };
            const float e = x + .05f;
            facing(k.base.at(at(.5f * (x + e), z)).of(NySkin::Pavement), Y, at(x, z0), at(e, z0), at(e, z1), at(x, z1),
                kBallast * (i & 1 ? 1.0f : .94f));
        }
        if (!i) { way({ Vec3(2004.5f, kLine, z), Vec3(3591.5f, kLine, z) }, 1); continue; }
        // ---- off one ladder, along, and on to the other ----
        const Vec3 w(a, kLine, z), e(b, kLine, z);
        Line l = i + 1 < kRoads ? Line{} : bend(Vec3(kLadderW - 14, kLine, kRoad0), Vec3(kLadderW, kLine, kRoad0),
            Vec3(kLadderW, kLine, kRoad0) + up * 14.0f);
        const Line in = bend(w - up * 14.0f, w, w + X * 14.0f), out = bend(e - X * 14.0f, e, e + down * 14.0f);
        l.insert(l.end(), in.begin(), in.end());
        l.insert(l.end(), out.begin(), out.end());
        if (i + 1 == kRoads) { const Line last = bend(Vec3(kLadderE, kLine, kRoad0) - down * 14.0f, Vec3(kLadderE, kLine, kRoad0),
            Vec3(kLadderE + 14, kLine, kRoad0)); l.insert(l.end(), last.begin(), last.end()); }
        for (Vec3& p : l) p.y += i + 1 < kRoads ? .008f : .004f;       // where two roads part their rails would share a plane
        way(l, 1);
        pointStand(k, w - up * 15.0f + Vec3(0, -kLine + kBed, -1.9f), i % 3 == 1);
        pointStand(k, e + down * 15.0f + Vec3(0, -kLine + kBed, -1.9f), i % 4 == 2);
    }
    auto spur = [&](float x0, float x1, float z) {
        for (float x = x0; x < x1 - .1f; x += 50.0f) mat(k.base.at(Vec3(x, 0, z)).of(NySkin::Pavement), x, z - 2.0f, std::min(x + 50.0f, x1),
            z + 2.0f, kBed + .012f, kBallast * .92f);
        way({ Vec3(x0, kLine, z), Vec3(x1, kLine, z) }, 2);
    };
    for (int i : kShedRoad) spur(kShed.x0 + 3.0f, roadW(i) + 13.0f, roadZ(i));
    spur(roadE_(9) - 13.0f, kTableX - kTableR, kTableZ);
    // ---- the turntable: a ring of stone, its rail, stubs with what waits for a turn ----
    const Vec3 c(kTableX, 0, kTableZ);
    SimpleMeshData &m = k.base.at(c).of(NySkin::Metal), &s = k.base.at(c).of(NySkin::Stone);
    for (int i = 0; i < 32; ++i) {
        const float a = TWO_PI * (float)i / 32, e = TWO_PI * (float)(i + 1) / 32;
        tri(k.base.at(c).of(NySkin::Pavement), Y, c + Y * .04f, c + Y * .04f + heading(a) * kTableR, c + Y * .04f + heading(e) * kTableR,
            Vec3(.10f, .10f, .105f));
    }
    hoop(s, c + Y * .06f, X, Z, kTableR + .22f, 0, TWO_PI, 32, Y * .07f, .22f, kGranite);
    hoop(m, c + Y * .08f, X, Z, kTableR - .6f, 0, TWO_PI, 32, Y * .05f, .04f, kRailHead);
    int n = 0;
    for (float a : { 90.0f, 66.0f }) {
        const Vec3 d = heading(a * PI / 180), p = c + d * kTableR + Y * kLine;
        const float len = n ? 26.0f : 46.0f;
        way({ p, p + d * len }, 3);
        bumper(k, p + d * len + Y * (kRailTop - kLine), d);
        NyPart &b = k.base.at(p), &f = k.fine.at(p);
        NyPart body, fine;
        stock(n ? S::Caboose : S::Switcher, body, fine);
        const Vec3 at = p + d * (n ? 15.0f : 26.0f) + Y * (kRailTop - kLine);
        append(b, body, nykit::pose(at, a * PI / 180)); append(f, fine, nykit::pose(at, a * PI / 180));
        const float h = stockSize(n ? S::Caboose : S::Switcher).half;
        for (float q : { -.5f, .5f }) k.out.solid(at + d * (h * q) + Y * 2.0f, Vec3(std::fabs(d.x) * h * .5f + std::fabs(d.z) * 1.4f, 2.0f,
            std::fabs(d.z) * h * .5f + std::fabs(d.x) * 1.4f), Surface::Metal);
        ++n;
    }
    bumper(k, Vec3(2004.5f, kRailTop, kRoad0), -X);
    bumper(k, Vec3(3591.5f, kRailTop, kRoad0), X);
    wood.into(k.out);
}

// Cuts of wagons on the roads, each with a likeness: grain with grain, oil with oil.
void standing(Layers& k) {
    static const S mix[10] = { S::Box, S::BoxB, S::BoxC, S::Tank, S::TankB, S::Hopper, S::HopperB, S::Gondola, S::Flat, S::Stack };
    NyPart body[(int)S::Count], fine[(int)S::Count];
    bool made[(int)S::Count] = {};
    for (int i = 1; i < kRoads; ++i) {
        if (i == kShuntRoad) continue;
        uint32_t r = seedAt((float)i, 77, 5);
        const float z = roadZ(i), end = roadE_(i) - 34.0f;
        float x = roadW(i) + 34.0f + pick(r, 0, 60);
        while (x < end) {
            const int n = 3 + dice(r, 8);
            const S kind = mix[dice(r, 10)];
            const bool mixed = rnd(r) < .4f;
            for (int j = 0; j < n; ++j) {
                const S s = j == n - 1 && rnd(r) < .12f ? S::Caboose : mixed ? mix[dice(r,
                    10)] : (kind == S::Box || kind == S::BoxC) && rnd(r) < .4f ? S::BoxB : kind;
                const float h = stockSize(s).half;
                if (x + 2 * h > end) { x = end; break; }
                if (!made[(int)s]) { stock(s, body[(int)s], fine[(int)s]); made[(int)s] = true; }
                const Vec3 at(x + h, kRailTop, z);
                const Mat4 a = nykit::pose(at, rnd(r) < .5f ? HALF_PI : -HALF_PI);
                append(k.base.at(at), body[(int)s], a);
                append(k.fine.at(at), fine[(int)s], a);
                const float high = stockSize(s).high;
                k.out.solid(at + Y * (.55f + .5f * (high - .55f) - .2f), Vec3(h, .5f * (high - .15f), 1.48f), Surface::Metal);
                x += 2 * h + .82f;
            }
            x += pick(r, 36.0f, 165.0f);
        }
    }
}

// From Yardmaster Road over every track to the strip along the stores.
void footbridge(Layers& k) {
    const float x = kBridgeX, y = kBridgeY, z0 = 927.7f, z1 = 986.6f, w = 1.0f;
    const int n = 32;
    const float run = .28f * n;
    for (float z = z0 - w; z < z1 + w - .1f; z += 15.225f) {
        const float e = std::min(z + 15.225f, z1 + w);
        SimpleMeshData &b = k.base.at(Vec3(x, 0, z)).of(NySkin::Metal), &f = k.fine.at(Vec3(x, 0, z)).of(NySkin::Metal);
        slab(k.base.at(Vec3(x, 0, z)).of(NySkin::Planks), Vec3(x - w, y - .09f, z), Vec3(x + w, y, e), kPlank);
        for (float s : { -1.0f, 1.0f }) {
            // At the ends the stair comes in from the side: there the lattice stops short on it.
            const float a = s > 0 && z < z0 ? z0 + w : z, c = s > 0 && e > z1 ? z1 - w : e, o = x + s * (w + .06f);
            for (float v : { -.32f, 1.25f }) bar(b, Vec3(o, y + v, a), Vec3(o, y + v, c), X * .05f, Y * .06f, kPaintDark);
            lacing(f, Vec3(o, y + .46f, a), Vec3(o, y + .46f, c), Y * .74f, 11, .028f, kPaintDark, true);
            k.out.solid(Vec3(o, y + .55f, .5f * (a + c)), Vec3(.07f, .72f, .5f * (c - a)), Surface::Metal);
        }
    }
    k.out.solid(Vec3(x, y - .12f, .5f * (z0 + z1)), Vec3(w, .12f, .5f * (z1 - z0) + w), Surface::Wood);
    for (float z : { z0 - w, z1 + w }) { railing(k.fine.at(Vec3(x, 0, z)).of(NySkin::Metal), Vec3(x - w, y, z), Vec3(x + w, y, z), 1.25f, .5f,
        kPaintDark, 3); k.out.solid(Vec3(x, y + .6f, z), Vec3(w, .6f, .06f), Surface::Metal); }
    // Trestles stand between two roads.
    for (float z : { z0, roadZ(2) + 2.2f, roadZ(5) + 2.2f, roadZ(8) + 2.2f, z1 }) {
        SimpleMeshData& b = k.base.at(Vec3(x, 0, z)).of(NySkin::Metal);
        for (float s : { -1.0f, 1.0f }) { bar(b, Vec3(x + s * 1.35f, 0, z), Vec3(x + s * .95f, y - .3f, z), X * .08f, Z * .08f, kPaintDark);
            k.out.solid(Vec3(x + s * 1.15f, 2.8f, z), Vec3(.24f, 2.8f, .10f), Surface::Metal); }
        for (float v : { .35f, 2.9f }) { strap(b, Vec3(x - 1.3f, v, z), Vec3(x + 1.1f, v + 2.5f, z), Y * .04f, kPaintDark);
            strap(b, Vec3(x + 1.3f, v, z), Vec3(x - 1.1f, v + 2.5f, z), Y * .04f, kPaintDark); }
    }
    for (float z : { z0, z1 }) {
        const Vec3 foot(x + w + run, 0, z), top(x + w, y, z);
        openStair(k, foot, -X, 1.6f, y, run, n, kPlank, kPaintDark);
        for (float s : { -.87f, .87f }) {
            railing(k.fine.at(foot).of(NySkin::Metal), foot + Z * s, top + Z * s, 1.05f, 1.2f, kPaintDark, 3);
            slopeSolid(k.out, foot + Z * s, top + Z * s, 1.05f, 2.2f);
        }
        const Vec3 l = foot + Vec3(.4f, 0, z > 960 ? 1.1f : -.0f);
        if (z > 960) lampPost(k.out, k.fine.at(l), l, 3.6f, kPaintDark);
    }
    for (float z : { 940.0f, 964.0f }) {
        const Vec3 c(x - w - .06f, y, z);
        rod(k.fine.at(c).of(NySkin::Metal), c + Y * 1.2f, c + Y * 3.0f, .035f, .03f, kPaintDark, 6);
        ball(k.fine.at(c).glow, c + Vec3(.25f, 2.95f, 0), Vec3(.15f, .12f, .15f), kWarm, 5, 8);
        k.out.lamps.push_back({ c + Vec3(.4f, 2.8f, 0), kWarm, 130.0f, 14.0f, 72.0f, 0.0f });
    }
    place(k.out, NyUse::Look, Vec3(x, y, 950.0f), "Meadow Yard: twelve roads, three hundred wagons", -HALF_PI, 0, 1.0f);
}

void stores(Layers& k) {
    // Along the service road, wherever there is nothing else: sleepers, rail, wheels, drums, a trolley.
    uint32_t r = seedAt(1, 2, 8);
    int kind = 0;
    for (float x = 2272.0f; x < 3576.0f; x += pick(r, 13.0f, 21.0f), ++kind) {
        if (x > 2532 && x < 2640) x = 2640;        // the footbridge comes down here
        if (x > 3366 && x < 3470) x = 3470;        // and the engines turn there
        const Vec3 c(x, .02f, x < 2546 ? 983.7f : 985.4f + pick(r, -.7f, .7f));      // west of the bridge the way to walk goes by
        NyPart &f = k.fine.at(c), &q = k.close.at(c);
        if (kind % 5 == 0 || kind % 5 == 3) {      // sleepers, layer across layer
            const int rows = 5 + dice(r, 5);
            for (int j = 0; j < rows; ++j) for (int i = 0; i < 6; ++i) {
                if (j == rows - 1 && rnd(r) < .35f) continue;
                const float o = -1.05f + .42f * (float)i;
                box(f.of(NySkin::Wood), c + Vec3(j & 1 ? 0 : o, .09f + .18f * (float)j, j & 1 ? o : 0), j & 1 ? Vec3(1.25f, .085f, .12f) : Vec3(.12f,
                    .085f, 1.25f), kTie * pick(r, .75f, 1.4f));
            }
            k.out.solid(c + Y * (.09f * (float)rows), Vec3(1.25f, .09f * (float)rows, 1.25f), Surface::Wood);
        } else if (kind % 5 == 1) {                // rails on bearers
            for (float u : { -3.6f, 0.0f, 3.6f }) box(f.of(NySkin::Planks), c + Vec3(u, .10f, 0), Vec3(.12f, .10f, 1.1f), kPlank * .7f);
            for (int j = 0; j < 3; ++j) for (int i = 0; i < 8 - j; ++i) box(f.of(NySkin::Metal), c + Vec3(pick(r, -.15f, .15f),
                .28f + .17f * (float)j, -.95f + .25f * (float)i + .12f * (float)j), Vec3(5.4f, .075f, .04f), kRust * pick(r, .7f, 1.2f));
            k.out.solid(c + Y * .36f, Vec3(5.5f, .36f, 1.1f), Surface::Metal);
        } else if (kind % 5 == 2) {                // wheels on their axles, in a row on a bit of track
            for (float s : { -kGauge, kGauge }) box(f.of(NySkin::Metal), c + Vec3(0, .06f, s), Vec3(4.0f, .06f, .035f), kRailSide);
            for (int i = 0; i < 7; ++i) {
                const Vec3 a = c + Vec3(-3.4f + 1.12f * (float)i, .56f, 0);
                rod(f.of(NySkin::Metal), a - Z * 1.0f, a + Z * 1.0f, .07f, .07f, kRust, 7);
                for (float s : { -1.0f, 1.0f }) { rod(f.of(NySkin::Metal), a + Z * (s * .68f), a + Z * (s * .80f), .46f, .46f, kRailHead * .6f, 14);
                    rod(q.of(NySkin::Metal), a + Z * (s * .80f), a + Z * (s * .84f), .16f, .15f, kRust, 8); }
            }
            k.out.solid(c + Y * .5f, Vec3(3.9f, .5f, .95f), Surface::Metal);
        } else {                                   // a platelayers' trolley, drums, a brazier
            box(f.of(NySkin::Planks), c + Vec3(-1.5f, .55f, 0), Vec3(1.1f, .06f, .75f), kPlank);
            for (float u : { -2.2f, -.8f }) for (float s : { -.72f, .72f }) rod(q.of(NySkin::Metal), c + Vec3(u, .26f, s),
                c + Vec3(u, .26f, s * 1.1f), .25f, .25f, kIron * 2, 10);
            for (int i = 0; i < 5; ++i) lathe(f.of(NySkin::Metal), c + Vec3(1.0f + .64f * (float)(i % 3), 0, -.35f + .68f * (float)(i / 3)),
                { { .29f, 0 }, { .29f, .43f }, { .305f, .45f }, { .29f, .47f }, { .29f, .88f }, { 0, .86f } }, i & 1 ? Vec3(.08f, .20f,
                .32f) : kRust, 11);
            k.out.solid(c + Vec3(-1.5f, .32f, 0), Vec3(1.1f, .32f, .75f), Surface::Wood);
            k.out.solid(c + Vec3(1.65f, .44f, 0), Vec3(.95f, .44f, .65f), Surface::Metal);
        }
    }
    for (float x : { 2660.0f, 2960.0f, 3230.0f }) {        // water columns for engines that no longer come
        const Vec3 c(x, 0, 981.7f);
        SimpleMeshData& m = k.fine.at(c).of(NySkin::Metal);
        lathe(m, c, { { .32f, 0 }, { .22f, .25f }, { .15f, .4f }, { .14f, 3.0f }, { .24f, 3.1f }, { .20f, 3.3f }, { 0, 3.4f } },
            Vec3(.30f, .07f, .05f), 11);
        rod(m, c + Y * 3.12f, c + Vec3(1.9f, 3.12f, 0), .11f, .10f, Vec3(.30f, .07f, .05f), 9);
        rod(m, c + Vec3(1.85f, 3.15f, 0), c + Vec3(1.85f, 2.2f, 0), .10f, .13f, kIron * 1.6f, 9);
        k.out.solid(c + Y * 1.6f, Vec3(.2f, 1.6f, .2f), Surface::Metal);
    }
}

// The room between the gate, the shed and the lead: bays of stone, sand and ash, an old van off its wheels
// for a mess, rows of sleepers; white lines and lamps that lead a man from the gate to his work.
void westEnd(Layers& k) {
    uint32_t r = seedAt(4, 4, 4);
    for (int i = 0; i < 4; ++i) {
        const Vec3 c(2010.0f + 8.4f * (float)i, 0, 946.5f);
        NyPart& f = k.fine.at(c);
        for (float s : { -4.2f, 4.2f }) if (s > 0 || !i) { box(f.of(NySkin::BoardConcrete), c + Vec3(s, .95f, 0), Vec3(.17f, .95f, 3.6f), kConcrete);
            k.out.solid(c + Vec3(s, .95f, 0), Vec3(.17f, .95f, 3.6f), Surface::Concrete); }
        box(f.of(NySkin::BoardConcrete), c + Vec3(0, .95f, -3.5f), Vec3(4.05f, .95f, .17f), kConcrete * .95f);
        k.out.solid(c + Vec3(0, .95f, -3.5f), Vec3(4.05f, .95f, .17f), Surface::Concrete);
        static const Vec3 what[4] = { { .36f, .34f, .32f }, { .56f, .46f, .30f }, { .13f, .125f, .125f }, { .38f, .22f, .15f } };
        const float h = pick(r, 1.0f, 1.8f);
        const int n = 12;
        auto at = [&](int a, float o) { const float t = TWO_PI * (float)a / n; return c + Vec3(3.6f * o * std::cos(t), 0,
            -.5f + 2.8f * o * std::sin(t)) + Y * (.025f + h * (1 - o) * (1 + .12f * std::sin(3 * t + (float)i))); };
        for (int a = 0; a < n; ++a) for (int j = 0; j < 3; ++j) {
            const float p = (float)j / 3, q = (float)(j + 1) / 3;
            const Vec3 mid = at(a, .5f * (p + q)) - c, col = what[i] * pick(r, .88f, 1.1f);
            if (!j) tri(f.of(NySkin::Stone), Vec3(mid.x * .3f, 1, mid.z * .3f), at(a, 0), at(a, q), at(a + 1, q), col);
            else facing(f.of(NySkin::Stone), Vec3(mid.x * .3f, 1, mid.z * .3f), at(a, p), at(a, q), at(a + 1, q), at(a + 1, p), col);
        }
        k.out.solid(c + Vec3(0, .25f * h, -.5f), Vec3(1.9f, .25f * h, 1.5f), Surface::Sand);
        text(f.of(NySkin::Metal), c + Vec3(0, 1.35f, -3.31f), Z, .30f, i == 0 ? "BALLAST" : i == 1 ? "SAND" : i == 2 ? "ASH" : "BRICK", kLime);
    }
    {   // the mess van
        const Vec3 c(2060.0f, 0, 962.5f);
        NyPart body, fine;
        stock(S::Caboose, body, fine);
        append(k.base.at(c), body, nykit::pose(c - Y * .55f, HALF_PI));       // its frames sunk among sleepers
        for (float u : { -3.6f, 0.0f, 3.6f }) box(k.fine.at(c).of(NySkin::Wood), c + Vec3(u, .14f, 0), Vec3(.16f, .14f, 1.6f), kTie);
        k.out.solid(c + Y * 1.7f, Vec3(5.4f, 1.7f, 1.45f), Surface::Wood);
        SimpleMeshData& w = k.fine.at(c).of(NySkin::Wood);
        box(w, c + Vec3(0, .74f, 3.6f), Vec3(1.3f, .03f, .40f), kPlank);      // a table outside and what they sit on
        for (float u : { -1.0f, 1.0f }) box(w, c + Vec3(u, .36f, 3.6f), Vec3(.05f, .36f, .34f), kPlank * .7f);
        k.out.solid(c + Vec3(0, .38f, 3.6f), Vec3(1.3f, .38f, .40f), Surface::Wood);
        for (float s : { -1.0f, 1.0f }) bench(k.out, k.close.at(c), c + Vec3(0, 0, 3.6f + s * 1.15f), s > 0 ? PI : 0, kPlank, kIron);
        place(k.out, NyUse::Seat, c + Vec3(.5f, 0, 5.6f), "the platelayers' table", PI);
    }
    for (int i = 0; i < 6; ++i) {
        const Vec3 c(2012.0f + 5.6f * (float)i, 0, 962.0f);
        const int rows = 3 + dice(r, 6);
        for (int j = 0; j < rows; ++j) for (int a = 0; a < 6; ++a) box(k.fine.at(c).of(NySkin::Wood), c + Vec3(j & 1 ? 0 : -1.05f + .42f * (float)a,
            .09f + .18f * (float)j, j & 1 ? -1.05f + .42f * (float)a : 0), j & 1 ? Vec3(1.25f, .085f, .12f) : Vec3(.12f, .085f, 1.25f),
            kTie * pick(r, .75f, 1.4f));
        k.out.solid(c + Y * (.09f * (float)rows), Vec3(1.25f, .09f * (float)rows, 1.25f), Surface::Wood);
    }
    // ---- the way to walk ----
    auto walk = [&](const Vec3& a, const Vec3& b) {
        const Vec3 d = normalize(b - a), s = cross(Y, d) * .8f, w = cross(Y, d) * .06f;
        for (float t = 0; t < length(b - a) - .1f; t += 24.0f) {
            const Vec3 p = a + d * t, q = a + d * std::min(t + 24.0f, length(b - a));
            for (float o : { -1.0f, 1.0f }) facing(k.fine.at(p).of(NySkin::Plaster), Y, p + s * o - w, q + s * o - w, q + s * o + w, p + s * o + w,
                Vec3(.58f, .57f, .52f));
        }
    };
    const float y = .052f;
    walk(Vec3(2034, y, 989), Vec3(2034, y, 977)); walk(Vec3(2034, y, 975.4f), Vec3(2077, y, 975.4f));
    walk(Vec3(2050, y, 986.8f), Vec3(2219, y, 986.8f)); walk(Vec3(2246, y, 987.0f), Vec3(2546, y, 987.0f));
    for (float x : { 2052.0f, 2100.0f, 2150.0f, 2204.0f, 2290.0f, 2340.0f, 2395.0f, 2450.0f, 2500.0f }) lampPost(k.out,
        k.fine.at(Vec3(x, 0, 988.6f)), Vec3(x, 0, 988.6f), 4.2f, kSteel);
    lampPost(k.out, k.fine.at(Vec3(2044, 0, 957)), Vec3(2044, 0, 957), 4.2f, kSteel);
}

// Chain and posts along the road, the big gate open, a small one by the signal box and at the bridge.
void fence(Layers& k) {
    const float z = 990.35f, high = 2.15f;
    const float gap[4][2] = { { 2030.0f, 2038.0f }, { 2241.0f, 2243.2f }, { 2566.8f, 2572.4f }, { 3596.0f, 3596.0f } };
    float from = 1998.0f;
    for (const auto& g : gap) {
        for (float x = from; x < g[0] - .1f; x += 56.0f) netting(k, Vec3(x, 0, z), Vec3(std::min(x + 56.0f, g[0]), 0, z), high);
        from = g[1];
    }
    for (float x = 1998.0f; x < 3596.0f; x += 57.0f) netting(k, Vec3(x, 0, 926.55f), Vec3(std::min(x + 57.0f, 3596.0f), 0, 926.55f), 1.4f, kSteel,
        false);
    netting(k, Vec3(1998, 0, 926.6f), Vec3(1998, 0, z), high);
    netting(k, Vec3(3596, 0, 926.6f), Vec3(3596, 0, z), high);
    for (float s : { -1.0f, 1.0f }) {              // two leaves swung in, brick piers with balls
        const Vec3 p(2034.0f + s * 4.3f, 0, z);
        NyPart& f = k.fine.at(p);
        box(f.of(NySkin::Brick), p + Y * 1.35f, Vec3(.30f, 1.35f, .30f), kBrickRed);
        box(f.of(NySkin::Stone), p + Y * 2.78f, Vec3(.38f, .08f, .38f), kLime);
        ball(f.of(NySkin::Stone), p + Y * 3.10f, Vec3(.24f, .26f, .24f), kLime, 6, 10);
        k.out.solid(p + Y * 1.4f, Vec3(.30f, 1.4f, .30f), Surface::Stone);
        const Vec3 h = p - Vec3(s * .35f, 0, .35f), e = h - Z * 3.5f;
        railing(f.of(NySkin::Ironwork), h + Y * .1f, e + Y * .1f, 1.9f, .32f, kIron, 2);
        k.out.solid((h + e) * .5f + Y * 1.0f, Vec3(.06f, 1.0f, 1.75f), Surface::Metal);
    }
    const Vec3 c(2034.0f, 4.35f, z);
    for (float s : { -4.3f, 4.3f }) rod(k.fine.at(c).of(NySkin::Metal), Vec3(c.x + s, 2.8f, z + .02f), Vec3(c.x + s, 4.8f, z + .02f), .05f, .05f,
        kIron, 6);
    box(k.fine.at(c).of(NySkin::Metal), c, Vec3(4.3f, .36f, .05f), kEnamel);
    for (float d : { -1.0f, 1.0f }) text(k.fine.at(c).of(NySkin::Enamel), c + Vec3(0, -.22f, d * .065f), Z * d, .46f, "MEADOW YARD", kCream);
    const Vec3 hut(2042.6f, 0, 987.4f);            // the gatekeeper's box and his barrier, up
    NyPart& f = k.fine.at(hut);
    box(f.of(NySkin::Wood), hut + Y * .6f, Vec3(1.0f, .6f, 1.0f), kEnamel * 2);
    box(f.of(NySkin::Metal), hut + Y * 1.65f, Vec3(.94f, .45f, .94f), kPane);
    for (float x : { -.95f, .95f }) for (float q : { -.95f, .95f }) box(f.of(NySkin::SignBoard), hut + Vec3(x, 1.65f, q), Vec3(.06f, .45f, .06f), kCream);
    box(f.glow, hut + Y * 2.04f, Vec3(.95f, .05f, .95f), Vec3(.75f, .58f, .32f));
    hip(f.of(NySkin::Metal), hut + Y * 2.12f, 1.0f, 1.0f, .55f, .25f, kEnamel * 1.6f);
    k.out.solid(hut + Y * 1.1f, Vec3(1.0f, 1.1f, 1.0f), Surface::Wood);
}
} // namespace

void yardGround(const Here&, Layers& k) {
    tracks(k);
    standing(k);
    footbridge(k);
    stores(k);
    westEnd(k);
    fence(k);
    for (int i = 0; i < 8; ++i) {
        const float x = 2170.0f + 190.0f * (float)i;
        const bool south = (i & 1) == 0;
        floodlight(k, Vec3(x, 0, south ? 927.9f : 983.2f), 19.0f, south ? 0.0f : PI);
    }
}
} // namespace rail

void yard(const Here& h, NyDetail& out) {
    rail::Layers k(out, 42.0f, 28.0f);
    rail::yardGround(h, k);
    rail::yardHouses(h, k);
    k.finish();
}
} // namespace queenspart
} // namespace pm
