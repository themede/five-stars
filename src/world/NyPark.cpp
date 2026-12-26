// Hamilton Green: the lie of the land. Where things may stand, the winding paths and
// what goes along them, gates, hedges, beds and rocks. The places themselves are in
// NyParkSights.cpp and NyParkPlay.cpp.
#include <queue>
#include "NyParkPlan.h"

namespace pm {
namespace nypark {
float Lawn::toTree(const Vec3& p) const {
    float best = 1e9f;
    for (const NyTree& t : b.trees) best = std::min(best, lengthXZ(t.pos - p));
    return best;
}
float Lawn::toWalk(const Vec3& p) const {
    float best = 1e9f;
    for (const std::vector<Vec3>& w : walks)
        for (size_t i = 0; i + 1 < w.size(); ++i) {
            const Vec3 a = w[i], u = w[i + 1] - a;
            best = std::min(best, lengthXZ(p - a - u * clampf(dot(p - a, u) / std::max(dot(u, u), 1e-6f), 0, 1)));
        }
    return best;
}
bool Lawn::straight(const Vec3& p, float m) const {
    const float ax = std::fabs(p.x - c.x), az = std::fabs(p.z - c.z), hx = .5f * (b.x1 - b.x0), hz = .5f * (b.z1 - b.z0);
    if (ax < 3 + m || az < 3 + m || (ax < 22 + m && az < 22 + m)) return true;
    const bool ring = ax < hx - 16 + m && az < hz - 16 + m;
    return ring && (ax > hx - 20 - m || az > hz - 20 - m);
}
bool Lawn::taken(const Vec3& p, float m) const {
    for (const Keep& k : keep) if (p.x > k.x0 - m && p.x < k.x1 + m && p.z > k.z0 - m && p.z < k.z1 + m) return true;
    if (!shore.empty()) {
        const Vec3 o = p - kPond;
        const float a = std::atan2(o.x, o.z) / TWO_PI * (float)shore.size();
        const size_t i = (size_t)(a < 0 ? a + (float)shore.size() : a) % shore.size();
        if (lengthXZ(o) < std::max(lengthXZ(shore[i] - kPond), lengthXZ(shore[(i + 1) % shore.size()] - kPond)) + .5f + m) return true;
    }
    for (const CityFixture& f : b.fixtures) if (lengthXZ(f.base - p) < 1.1f + m) return true;
    for (const CityLamp& f : b.lamps) if (lengthXZ(Vec3(f.pos.x, 0, f.pos.z) - p) < .3f + m) return true;
    return p.x < b.x0 + 1 + m || p.x > b.x1 - 1 - m || p.z < b.z0 + 1 + m || p.z > b.z1 - 1 - m;
}
Vec3 Lawn::settle(const Vec3& p, float r) const {
    for (float q = 0; q < 40; q += .75f)
        for (int i = 0; i < 24; ++i) {
            const Vec3 o = p + heading(TWO_PI * (float)i / 24) * q;
            if (toTree(o) > r + .6f && !straight(o, r) && !taken(o, r) && toWalk(o) > r + 1.3f) return o;
        }
    return p;
}
void Lawn::paving(const Vec3& at, float hx, float hz, const Vec3& col, float y) {
    plan.rect(at.x - hx, at.z - hz, at.x + hx, at.z + hz, y);
    const int nx = std::max(1, (int)(hx / 4)), nz = std::max(1, (int)(hz / 4));
    for (int i = 0; i < nx; ++i) for (int k = 0; k < nz; ++k) {
        const float x0 = lerpf(-hx, hx, (float)i / (float)nx), x1 = lerpf(-hx, hx, (float)(i + 1) / (float)nx), z0 = lerpf(-hz, hz, (float)k / (float)nz), z1 = lerpf(-hz, hz, (float)(k + 1) / (float)nz);
        facing(of(at, NySkin::Pavement), kUp, at + Vec3(x0, y, z0), at + Vec3(x1, y, z0), at + Vec3(x1, y, z1), at + Vec3(x0, y, z1), col);
    }
}
void Lawn::disc(const Vec3& at, float r, const Vec3& col, float y) {
    plan.disc(at, r, y);
    const int n = std::max(12, (int)(r * 4));
    for (int i = 0; i < n; ++i)
        tri(of(at, NySkin::Pavement), kUp, at + heading(TWO_PI * (float)i / (float)n) * r + kUp * y, at + heading(TWO_PI * (float)(i + 1) / (float)n) * r + kUp * y, at + kUp * y, col);
}

namespace {
// The cheapest way over a metre grid whose ground is uneven at random, so it winds.
struct Pathfinder {
    const Lawn& l;
    int w, h;
    std::vector<float> cost;                   // 0: no way through
    explicit Pathfinder(const Lawn& lawn) : l(lawn), w((int)(l.b.x1 - l.b.x0)), h((int)(l.b.z1 - l.b.z0)), cost((size_t)(w * h)) {
        for (int z = 0; z < h; ++z) for (int x = 0; x < w; ++x) {
            const Vec3 p = at(x, z);
            const float t = l.toTree(p);
            if (t < 2.4f || l.taken(p, 1.5f)) continue;
            // Low hills nobody sees: the path goes round them.
            const float hill = std::sin(p.x * .13f + 2 * std::sin(p.z * .07f)) * std::sin(p.z * .11f + 1.3f);
            cost[(size_t)(z * w + x)] = 1 + 1.6f * sq(.5f + .5f * hill) + (t < 4 ? .5f : 0) + (l.straight(p, 1) ? 3.0f : 0);
        }
    }
    Vec3 at(int x, int z) const { return Vec3(l.b.x0 + (float)x + .5f, 0, l.b.z0 + (float)z + .5f); }
    std::vector<Vec3> find(const Vec3& a, const Vec3& b) const {
        auto cell = [&](const Vec3& p) { return std::clamp((int)(p.z - l.b.z0), 0, h - 1) * w + std::clamp((int)(p.x - l.b.x0), 0, w - 1); };
        const int from = cell(a), to = cell(b);
        std::vector<float> best((size_t)(w * h), 1e9f);
        std::vector<int> back((size_t)(w * h), -1);
        using Open = std::pair<float, int>;
        std::priority_queue<Open, std::vector<Open>, std::greater<Open>> open;
        best[(size_t)from] = 0;
        open.push({ 0.0f, from });
        while (!open.empty()) {
            const auto [d, c] = open.top();
            open.pop();
            if (c == to) break;
            if (d > best[(size_t)c]) continue;
            for (int k = 0; k < 9; ++k) {
                const int x = c % w + k % 3 - 1, z = c / w + k / 3 - 1;
                if (k == 4 || x < 0 || z < 0 || x >= w || z >= h) continue;
                const int e = z * w + x;
                float q = cost[(size_t)e];
                // The last steps to a door are inside what the door belongs to.
                if (q <= 0) { if ((lengthXZ(at(x, z) - a) > 3.6f && lengthXZ(at(x, z) - b) > 3.6f) || l.toTree(at(x, z)) < 1.6f) continue; q = 2.5f; }
                const float n = d + q * (k & 1 ? 1.0f : 1.4142f);
                if (n < best[(size_t)e]) { best[(size_t)e] = n; back[(size_t)e] = c; open.push({ n, e }); }
            }
        }
        std::vector<Vec3> p;
        if (back[(size_t)to] < 0) return p;
        p.push_back(b);
        for (int c = back[(size_t)to]; c != from && c >= 0; c = back[(size_t)c]) p.push_back(at(c % w, c / w));
        p.push_back(a);
        std::reverse(p.begin(), p.end());
        for (int pass = 0; pass < 14; ++pass)
            for (size_t i = 1; i + 1 < p.size(); ++i) {
                const Vec3 q = p[i] * .4f + (p[i - 1] + p[i + 1]) * .3f;
                if (l.toTree(q) > 2.0f && (!l.taken(q, 1.2f) || l.taken(p[i], 1.2f))) p[i] = q;
            }
        std::vector<Vec3> even{ p[0] };                                // a point every metre and a half
        for (size_t i = 1; i + 1 < p.size(); ++i) if (lengthXZ(p[i] - even.back()) > 1.5f && lengthXZ(p[i] - p.back()) > .8f) even.push_back(p[i]);
        even.push_back(p.back());
        return even;
    }
};

constexpr float kHalfPath = 1.15f;

void layWalks(Lawn& l) {
    const Vec3 c = l.c;
    // A place on the edge of a straight path, moved along it off any bench or lamp.
    auto edge = [&](Vec3 p, const Vec3& along) {
        for (float s = 0; s < 9; s += .5f) for (float k : { 1.0f, -1.0f }) if (!l.taken(p + along * (s * k), 1.5f)) return p + along * (s * k);
        return p;
    };
    const Vec3 X(1, 0, 0), Z(0, 0, 1);
    auto west = [&](float z) { return Vec3(c.x - 3, 0, z); };
    auto east = [&](float z) { return Vec3(c.x + 3, 0, z); };
    auto south = [&](float x) { return edge(Vec3(x, 0, c.z - 3), X); };
    auto north = [&](float x) { return edge(Vec3(x, 0, c.z + 3), X); };
    const Vec3 ride = kCarousel + Vec3(9.8f, 0, 0), zoo = kZoo + Vec3(12.2f, 0, 0), courtW = kCourt + Vec3(-12.4f, 0, -5.9f), courtE = kCourt + Vec3(12.4f, 0, 5.9f),
               playE = kPlay + Vec3(10.9f, 0, 0), playW = kPlay + Vec3(-10.9f, 0, 0), stage = kBandstand + Vec3(0, 0, -9.4f), folly = kFolly + Vec3(0, 0, -6),
               glassS = kGlasshouse + Vec3(0, 0, -6.9f), glassN = kGlasshouse + Vec3(0, 0, 6.9f), bridgeS = kPond + Vec3(0, 0, -12.3f), bridgeN = kPond + Vec3(0, 0, 12.3f);
    const std::pair<Vec3, Vec3> trips[] = {
        { west(456), ride }, { ride, zoo }, { zoo, south(c.x - 34) }, { zoo, Vec3(c.x - 103, 0, 540) }, { east(452), courtW }, { courtE, Vec3(c.x + 103, 0, 492) }, { courtE, playE },
        { playE, south(c.x + 52) }, { playW, kChess + Vec3(4.0f, 0, 0) }, { kChess + Vec3(-5.0f, 0, -4.6f), east(518) }, { south(kPond.x), bridgeS }, { bridgeN, glassS },
        { bridgeN, Vec3(c.x - 103, 0, 632) }, { kBoathouse + Vec3(6.6f, 0, 0), west(588) }, { glassS, west(646) }, { glassN, Vec3(c.x - 30, 0, 689) }, { north(c.x + 60), stage }, { stage, folly },
        { folly, east(634) }, { folly, Vec3(c.x + 60, 0, 689) }, { stage, Vec3(c.x + 103, 0, 604) } };
    const Pathfinder find(l);
    for (const auto& t : trips) {
        std::vector<Vec3> w = find.find(t.first, t.second);
        if (w.size() < 2) continue;
        // One height and one colour for all, so where two of them cross nothing shows.
        const float y = .034f;
        const Vec3 col = kGravel;
        // Offset by the bisector at every point, so the ribbon has no gaps.
        auto side = [&](size_t i, float s) {
            const Vec3 u = normalizeSafe(w[std::min(i + 1, w.size() - 1)] - w[i ? i - 1 : 0], Z);
            return w[i] + cross(kUp, u) * (s * kHalfPath) + kUp * y;
        };
        for (size_t i = 0; i + 1 < w.size(); ++i) {
            SimpleMeshData& m = l.of(w[i], NySkin::Pavement);
            facing(m, kUp, side(i, -1), side(i, 1), side(i + 1, 1), side(i + 1, -1), col);
        }
        l.plan.walk(w, kHalfPath, y);              // with its edging of setts, stone by stone (NyGreen)
        l.walks.push_back(std::move(w));
    }
    // Along them: a lamp, a bench, a bin, turn about.
    for (size_t k = 0; k < l.walks.size(); ++k) {
        const std::vector<Vec3>& w = l.walks[k];
        float run = 5;
        int turn_ = 0;
        for (size_t i = 1; i + 1 < w.size(); ++i) {
            run += lengthXZ(w[i] - w[i - 1]);
            if (run < 11) continue;
            const Vec3 u = normalizeSafe(w[i + 1] - w[i - 1], Z), r = cross(kUp, u);
            for (float s : { turn_ & 2 ? 1.0f : -1.0f, turn_ & 2 ? -1.0f : 1.0f }) {
                const bool lamp = turn_ % 2 == 0;
                const Vec3 p = w[i] + r * (s * (lamp ? 1.75f : 1.95f));
                if (l.toWalk(p) < 1.65f || l.toTree(p) < (lamp ? .9f : 1.7f) || l.straight(p, 1.0f) || l.taken(p, lamp ? .4f : 1.1f)) continue;
                if (lamp) lampPost(l.d, l.big.at(p), p, 3.5f, kIron);
                else {
                    // Set square to the nearest axis: its box is.
                    const Vec3 in = r * -s;
                    bench(l.d, l.fine.at(p), p, std::fabs(in.x) > std::fabs(in.z) ? (in.x > 0 ? HALF_PI : -HALF_PI) : (in.z > 0 ? 0 : PI), kOak, kIron);
                    const Vec3 q = p + u * 1.7f;
                    if (turn_ % 4 == 1 && l.toWalk(q) > 1.6f && l.toTree(q) > .8f && !l.taken(q, .4f)) {
                        lathe(l.small(q, NySkin::Metal), q, { { .24f, .02f }, { .29f, .10f }, { .29f, .82f }, { .32f, .86f }, { .22f, .88f }, { .20f, .5f }, { 0, .5f } }, kGreen, 12);
                        l.d.solid(q + kUp * .44f, Vec3(.27f, .44f, .27f), Surface::Metal);
                    }
                }
                run = 0; ++turn_;
                break;
            }
        }
    }
}

void buildGates(Lawn& l) {
    const Vec3 c = l.c;
    const float hx = .5f * (l.b.x1 - l.b.x0) - .4f, hz = .5f * (l.b.z1 - l.b.z0) - .4f;
    for (int i = 0; i < 4; ++i) {
        const Vec3 out = i == 0 ? Vec3(0, 0, -1) : i == 1 ? Vec3(1, 0, 0) : i == 2 ? Vec3(0, 0, 1) : Vec3(-1, 0, 0), r = cross(kUp, out);
        const Vec3 at = c + Vec3(out.x * hx, 0, out.z * hz);
        SimpleMeshData& st = l.of(at, NySkin::Stone);
        SimpleMeshData& m = l.of(at, NySkin::Metal);
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 p = at + r * (s * 5.35f);
            box(st, p + kUp * .3f, Vec3(.62f, .3f, .62f), kStone * .85f);
            for (int k = 0; k < 6; ++k) box(st, p + kUp * (.6f + .55f * (float)k + .26f), Vec3(.48f, .26f, .48f), kStone * pick(l.rng, .9f, 1.08f));
            box(st, p + kUp * 1.9f, Vec3(.44f, 1.35f, .44f), kStone * .6f);           // seen in the joints
            box(st, p + kUp * 4.0f, Vec3(.66f, .12f, .66f), kStone * 1.1f);
            lathe(st, p + kUp * 4.1f, { { .40f, 0 }, { .18f, .15f }, { .16f, .3f }, { .44f, .62f }, { .44f, .8f }, { .2f, .98f }, { .1f, 1.2f }, { 0, 1.22f } }, kStone, 14);
            l.d.solid(p + kUp * 2.05f, Vec3(.55f, 2.05f, .55f));
            const Vec3 n = p + out * .52f + kUp * 2.9f;
            lathe(l.big.at(at).glow, n + out * .22f, { { .07f, -.2f }, { .13f, .16f } }, Vec3(.80f, .62f, .38f), 6);
            lathe(m, n + out * .22f, { { .16f, .16f }, { .05f, .32f }, { 0, .34f } }, kIron, 6);
            beam(m, n + kUp * .25f, n + out * .22f + kUp * .25f, .02f, kIron);
            l.d.lamps.push_back({ n + out * .3f, Vec3(1, .77f, .47f), 190, 13, 70, 22 });
        }
        // An iron arch between them, the name in it, scrolls under.
        Vec3 last[2];
        for (int k = 0; k <= 16; ++k) {
            const float t = (float)k / 16, x = lerpf(-4.9f, 4.9f, t), y = 4.45f + 1.05f * std::sin(PI * t);
            const Vec3 p = at + r * x + kUp * y, q = at + r * x + kUp * (3.75f + .45f * std::sin(PI * t));
            if (k) { beam(m, last[0], p, .05f, kIron); beam(m, last[1], q, .05f, kIron); }
            if (k < 3 || k > 13) beam(m, p, q, .02f, kIron);
            last[0] = p; last[1] = q;
        }
        block(m, at + kUp * 4.61f, r * 3.6f, kUp * .32f, out * .02f, kGreen);
        for (float s : { -1.0f, 1.0f }) text(m, at + kUp * 4.35f + out * (s * .04f), out * s, .52f, "HAMILTON GREEN", kGilt, .02f);
        ball(m, at + kUp * 5.68f, Vec3(.14f, .18f, .14f), kGilt, 5, 8);
    }
}

void buildHedges(Lawn& l) {
    const Vec3 c = l.c;
    // Clipped yew along the long walk; gaps where a path comes in.
    for (float s : { -1.0f, 1.0f })
        for (float z = l.b.z0 + 21; z < l.b.z1 - 23; z += 2) {
            const Vec3 p(c.x + s * 4.1f, 0, z + 1);
            if (std::fabs(p.z - c.z) < 25.5f || l.toWalk(p) < 2.9f || l.taken(p, 1.1f)) continue;
            SimpleMeshData& g = l.small(p, NySkin::Grass);
            // The leaves are HedgeField's. This is the wood and the shade inside them.
            const float hw = .38f, top = .95f, in = .15f, foot = .20f;
            const Vec3 col = kLeaf * pick(l.rng, .16f, .20f);
            l.plan.hedge(p - Vec3(0, 0, 1), p + Vec3(0, 0, 1), hw, top);
            auto cap = [&](float dz) { return l.toWalk(p + Vec3(0, 0, dz)) < 2.9f || l.taken(p + Vec3(0, 0, dz), 1.1f) || std::fabs(p.z + dz - c.z) < 25.5f || p.z + dz < l.b.z0 + 21 || p.z + dz > l.b.z1 - 22; };
            const float z0 = cap(-2) ? -.75f : -1.0f, z1 = cap(2) ? .75f : 1.0f, x = hw - in, y = top - in;
            for (float k : { -1.0f, 1.0f }) {
                facing(g, Vec3(k, 0, 0), p + Vec3(k * x, foot, z0), p + Vec3(k * x, foot, z1), p + Vec3(k * x, y, z1), p + Vec3(k * x, y, z0), col);
                if (cap(2 * k)) facing(g, Vec3(0, 0, k), p + Vec3(-x, foot, k < 0 ? z0 : z1), p + Vec3(x, foot, k < 0 ? z0 : z1), p + Vec3(x, y, k < 0 ? z0 : z1), p + Vec3(-x, y, k < 0 ? z0 : z1), col);
            }
            facing(g, kUp, p + Vec3(-x, y, z0), p + Vec3(x, y, z0), p + Vec3(x, y, z1), p + Vec3(-x, y, z1), col);
            // Stems, where it is thin enough to see them.
            for (int k = 0; k < 5; ++k) {
                const Vec3 o = p + Vec3(pick(l.rng, -.12f, .12f), 0, -.9f + .42f * (float)k + pick(l.rng, -.12f, .12f));
                if (o.z - p.z < z0 || o.z - p.z > z1) continue;
                beam(l.small(p, NySkin::Wood), o, o + Vec3(pick(l.rng, -.10f, .10f), foot + .10f, pick(l.rng, -.12f, .12f)), pick(l.rng, .008f, .017f), Vec3(.16f, .12f, .09f));
            }
            // One long box for a run of them.
            if (!l.d.solids.empty() && std::fabs(l.d.solids.back().center.x - p.x) < .01f && std::fabs(l.d.solids.back().center.z + l.d.solids.back().half.z - (p.z - 1)) < .01f) {
                l.d.solids.back().center.z += 1; l.d.solids.back().half.z += 1;
            } else l.d.solid(p + kUp * (.5f * top), Vec3(hw, .5f * top, 1), Surface::Grass);
        }
    // Beds round the plaza, each its own planting, in a stone edge.
    const Vec3 bloom[5] = { Vec3(.62f, .08f, .07f), Vec3(.66f, .47f, .06f), Vec3(.44f, .16f, .50f), Vec3(.68f, .66f, .60f), Vec3(.66f, .28f, .40f) };
    for (int i = 0; i < 4; ++i)
        for (float s : { -1.0f, 1.0f })
            for (int k = 0; k < 4; ++k) {
                const Vec3 out = heading(HALF_PI * (float)i), r = cross(kUp, out), p = c + out * 23.8f + r * (s * (7.4f + 4.0f * (float)k));
                bool room = l.toTree(p) > 2.6f;
                for (float u : { -1.7f, 0.0f, 1.7f }) room = room && l.toWalk(p + r * u) > 2.5f && !l.taken(p + r * u, 1.2f);
                if (!room) continue;
                const Vec3 h(std::fabs(r.x) * 1.7f + std::fabs(out.x) * 1.0f, .11f, std::fabs(r.z) * 1.7f + std::fabs(out.z) * 1.0f), earth(.13f, .09f, .06f);
                box(l.small(p, NySkin::Stone), p + kUp * .11f, h, kStone * .8f, &earth);
                const Vec3 col = bloom[(i * 3 + k + (s > 0 ? 2 : 0)) % 5];
                for (int a = 0; a < 9; ++a) for (int e = 0; e < 5; ++e) {
                    const Vec3 o = p + r * (-1.5f + .375f * (float)a + pick(l.rng, -.06f, .06f)) + out * (-.78f + .39f * (float)e) + kUp * .22f;
                    const float high = e == 2 ? .42f : .28f;
                    // A tuft is a pyramid of leaf with a flower on it.
                    for (int q = 0; q < 3; ++q) tri(l.small(p, NySkin::Grass), heading(2.09f * (float)q + 1.05f) + kUp * .4f, o + heading(2.09f * (float)q) * .17f, o + heading(2.09f * (float)(q + 1)) * .17f, o + kUp * high, kLeaf * .8f);
                    const Vec3 hue = (e == 2 ? bloom[3] : col) * pick(l.rng, .85f, 1.1f);
                    for (int q = 0; q < 4; ++q) tri(l.small(p, NySkin::Plaster), heading(HALF_PI * (float)q + .785f) + kUp, o + heading(HALF_PI * (float)q) * .11f + kUp * high, o + heading(HALF_PI * (float)(q + 1)) * .11f + kUp * high, o + kUp * (high + .05f), hue);
                }
            }
}

void buildRocks(Lawn& l) {
    // The bedrock comes up through the grass, worn on one side and broken on the other.
    const Vec3 want[] = { Vec3(-232, 0, 498), Vec3(-166, 0, 478), Vec3(-120, 0, 532), Vec3(-280, 0, 640), Vec3(-150, 0, 654), Vec3(-250, 0, 646), Vec3(-116, 0, 672), Vec3(-226, 0, 446) };
    for (size_t i = 0; i < sizeof want / sizeof *want; ++i) {
        const float r = i % 3 == 0 ? 4.4f : 3.2f, high = r * .42f;
        const Vec3 p = l.settle(want[i], r);
        if (l.toTree(p) < r) continue;
        l.keep.push_back({ p.x - r, p.z - r, p.x + r, p.z + r });
        crag(l.of(p, NySkin::Stone), p, Vec3(r * .92f, high, r * .72f), 3000u + (uint32_t)i * 71u, kSchist, 13);
        crag(l.of(p, NySkin::Stone), p + Vec3(r * .30f, 0, -r * .40f), Vec3(r * .50f, high * .58f, r * .42f), 3500u + (uint32_t)i * 37u, kSchist * 1.12f, 9);
        // Up it in ledges.
        for (int k = 0; k < 3; ++k) {
            const float share = .74f - .17f * (float)k, top = high * (.40f + .25f * (float)k);
            l.d.solid(p + kUp * (.5f * top), Vec3(r * .92f * share, .5f * top, r * .72f * share));
        }
        for (int k = 0; k < 7; ++k) {                                 // grass at its foot
            const Vec3 o = p + Vec3(std::sin((float)k * .9f) * r * .92f, 0, std::cos((float)k * .9f) * r * .72f);
            ball(l.small(o, NySkin::Grass), o, Vec3(.45f, .16f, .35f), kLeaf * .55f, 3, 7);
        }
    }
}

void buildKiosks(Lawn& l) {
    struct Kiosk { Vec3 at; float yaw; const char* name; Vec3 col; };
    const Kiosk all[] = { { Vec3(-207, 0, 434), HALF_PI, "ROASTED NUTS", Vec3(.34f, .08f, .06f) }, { Vec3(-100, 0, 547), 0, "ICES", Vec3(.10f, .26f, .38f) },
                          { Vec3(-296, 0, 570), PI, "COFFEE", Vec3(.12f, .26f, .16f) }, { Vec3(-183, 0, 682), -HALF_PI, "PRETZELS", Vec3(.44f, .30f, .08f) } };
    for (const Kiosk& k : all) {
        const Vec3 p = l.settle(k.at, 2.1f), f = heading(k.yaw), r = cross(kUp, f);
        l.keep.push_back({ p.x - 2.1f, p.z - 2.1f, p.x + 2.1f, p.z + 2.1f });
        SimpleMeshData& w = l.small(p, NySkin::Wood);
        SimpleMeshData& m = l.small(p, NySkin::Metal);
        l.disc(p, 2.5f, Vec3(.48f, .44f, .37f));
        const float hx = 1.35f, hz = 1.0f, high = 2.5f;
        // Four sides, the front open over a counter.
        block(w, p + f * (hz - .04f) + kUp * .5f, r * hx, kUp * .5f, f * .04f, k.col);
        block(w, p - f * (hz - .04f) + kUp * (.5f * high), r * hx, kUp * (.5f * high), f * .04f, k.col);
        for (float s : { -1.0f, 1.0f }) { block(w, p + r * (s * (hx - .04f)) + kUp * (.5f * high), f * (hz - .08f), kUp * (.5f * high), r * .04f, k.col); block(w, p + r * (s * (hx - .085f)) + f * (hz - .085f) + kUp * (.5f * high), r * .1f, kUp * (.5f * high), f * .1f, kWhite * .8f); }
        block(w, p + f * (hz + .12f) + kUp * 1.03f, r * (hx + .05f), kUp * .03f, f * .24f, kOak);
        block(w, p + f * (hz - .04f) + kUp * 2.32f, r * hx, kUp * .18f, f * .05f, k.col);
        block(m, p + kUp * (high + .05f), r * (hx + .25f), kUp * .05f, f * (hz + .25f), k.col * .6f);
        lathe(m, p + kUp * (high + .1f), { { 1.25f, 0 }, { .95f, .35f }, { .25f, .75f }, { .08f, .95f }, { 0, 1.15f } }, kCopper, 8);
        text(m, p + f * (hz + .02f) + kUp * 2.23f, f, std::min(.22f, 2.3f / ((float)std::strlen(k.name) * .95f)), k.name, kGilt);
        for (int i = 0; i < 8; ++i) {                                 // a striped awning
            const Vec3 a = p + r * (-hx + 2 * hx * (float)i / 8) + f * hz + kUp * 2.12f, b = a + r * (2 * hx / 8), out = f * .85f - kUp * .32f;
            const Vec3 col = i & 1 ? kWhite : k.col * 1.3f;
            facing(m, kUp + f * .4f, a, b, b + out, a + out, col);
            facing(m, -kUp - f * .4f, a - kUp * .02f, b - kUp * .02f, b + out - kUp * .02f, a + out - kUp * .02f, col * .7f);
            facing(m, f, a + out, b + out, b + out - kUp * .16f, a + out - kUp * .16f, col);
        }
        for (int i = 0; i < 6; ++i) lathe(w, p + r * (-1.0f + .4f * (float)i) + f * .75f + kUp * 1.06f, { { .07f, 0 }, { .07f, .22f }, { .04f, .26f }, { 0, .26f } }, i & 1 ? kWhite : k.col * 1.6f, 8);
        block(w, p - f * .55f + kUp * 1.5f, r * (hx - .2f), kUp * .03f, f * .2f, kOak);
        lathe(l.fine.at(p).glow, p + kUp * 2.2f, { { .05f, 0 }, { .14f, .06f }, { .05f, .16f } }, Vec3(.85f, .70f, .45f), 8);
        l.d.lamps.push_back({ p + f * .4f + kUp * 2.1f, Vec3(1, .82f, .55f), 130, 9, 90, 24 });
        l.d.solid(p + kUp * 1.25f, Vec3(std::fabs(r.x) * hx + std::fabs(f.x) * hz, 1.25f, std::fabs(r.z) * hx + std::fabs(f.z) * hz), Surface::Wood);
        // A table to stand at.
        const Vec3 t = p + f * 2.0f + r * 1.2f;
        if (l.toTree(t) > 1 && l.toWalk(t) > 1.6f && !l.straight(t, .5f)) {
            lathe(m, t, { { .25f, 0 }, { .04f, .05f }, { .04f, 1.02f }, { .32f, 1.04f }, { .32f, 1.08f }, { 0, 1.08f } }, kGreen, 12);
            l.d.solid(t + kUp * .54f, Vec3(.25f, .54f, .25f), Surface::Metal);
        }
    }
}

void buildSigns(Lawn& l) {
    const Vec3 c = l.c;
    // Finger posts where the straight walks open into the plaza.
    struct Arm { const char* name; Vec3 to; };
    const Arm arms[] = { { "CAROUSEL", kCarousel }, { "MENAGERIE", kZoo }, { "PLAYGROUND", kPlay }, { "BALL COURT", kCourt }, { "BOATHOUSE", kBoathouse }, { "GLASSHOUSE", kGlasshouse }, { "BANDSTAND", kBandstand }, { "FOLLY", kFolly } };
    for (int i = 0; i < 4; ++i) {
        const Vec3 p = c + Vec3(i & 1 ? 4.4f : -4.4f, 0, i & 2 ? 20.6f : -20.6f);
        SimpleMeshData& m = l.small(p, NySkin::Metal);
        lathe(m, p, { { .13f, 0 }, { .13f, .1f }, { .05f, .2f }, { .045f, 3.2f }, { .09f, 3.28f }, { 0, 3.45f } }, kIron, 8);
        l.d.solid(p + kUp * 1.6f, Vec3(.08f, 1.6f, .08f), Surface::Metal);
        // The four nearest places; each arm points the way.
        std::vector<Arm> near_(arms, arms + 8);
        std::sort(near_.begin(), near_.end(), [&](const Arm& a, const Arm& b) { return lengthXZ(a.to - p) < lengthXZ(b.to - p); });
        for (int k = 0; k < 4; ++k) {
            const Vec3 f = normalize(near_[(size_t)k].to - p), side = cross(kUp, f);
            const Vec3 o = p + f * .78f + kUp * (2.98f - .24f * (float)k);
            block(m, o, f * .72f, kUp * .095f, side * .015f, kGreen);
            for (float s : { -1.0f, 1.0f }) { tri(m, side * s, o + f * .72f + kUp * .095f + side * (s * .015f), o + f * .72f - kUp * .095f + side * (s * .015f), o + f * .84f + side * (s * .015f), kGreen); text(m, o - kUp * .05f + side * (s * .020f), side * s, .105f, near_[(size_t)k].name, kWhite); }
        }
    }
    // A plan of the park inside each gate, on a slanting board; a drinking fountain beside it.
    for (int i = 0; i < 4; ++i) {
        const Vec3 out = i == 0 ? Vec3(0, 0, -1) : i == 1 ? Vec3(1, 0, 0) : i == 2 ? Vec3(0, 0, 1) : Vec3(-1, 0, 0), r = cross(kUp, out);
        const Vec3 at = c + Vec3(out.x * (.5f * (l.b.x1 - l.b.x0) - 11), 0, out.z * (.5f * (l.b.z1 - l.b.z0) - 11));
        const Vec3 p = l.settle(at + r * 5.2f, 1.0f), face = r * -1.0f;
        SimpleMeshData& m = l.small(p, NySkin::Metal);
        for (float s : { -.75f, .75f }) rod(m, p + out * s, p + out * s + kUp * 1.9f, .04f, .04f, kIron, 7);
        block(m, p + kUp * 1.35f, out * .72f, kUp * .52f, r * .03f, kGreen);
        const Vec3 o = p + face * .036f + kUp * 1.35f, u = cross(kUp, -face);
        auto pt = [&](float x, float z) { return o + u * ((x - c.x) / 246 * .9f) + kUp * ((z - c.z) / 298 * .86f - .03f); };
        auto patch = [&](float x0, float z0, float x1, float z1, const Vec3& col, float lift) { const Vec3 e = face * lift; facing(m, face, pt(x0, z0) + e, pt(x1, z0) + e, pt(x1, z1) + e, pt(x0, z1) + e, col); };
        patch(l.b.x0, l.b.z0, l.b.x1, l.b.z1, Vec3(.20f, .36f, .16f), .001f);
        patch(c.x - 3, l.b.z0, c.x + 3, l.b.z1, Vec3(.62f, .58f, .48f), .003f);
        patch(l.b.x0, c.z - 3, l.b.x1, c.z + 3, Vec3(.62f, .58f, .48f), .003f);
        patch(c.x - 22, c.z - 22, c.x + 22, c.z + 22, Vec3(.62f, .58f, .48f), .005f);
        patch(kPond.x - 24, kPond.z - 13, kPond.x + 24, kPond.z + 13, Vec3(.12f, .30f, .48f), .005f);
        for (const Arm& a : arms) patch(a.to.x - 6, a.to.z - 6, a.to.x + 6, a.to.z + 6, Vec3(.60f, .20f, .10f), .006f);
        text(m, p + face * .036f + kUp * 1.80f, face, .055f, "HAMILTON GREEN", kGilt);
        l.d.solid(p + kUp * .95f, Vec3(std::fabs(out.x) * .8f + .06f, .95f, std::fabs(out.z) * .8f + .06f), Surface::Metal);
        const Vec3 q = l.settle(at - r * 5.0f, .8f);
        lathe(l.small(q, NySkin::Stone), q, { { .34f, 0 }, { .34f, .1f }, { .18f, .2f }, { .16f, .7f }, { .36f, .86f }, { .38f, .95f }, { .30f, .95f }, { 0, .88f } }, kStone, 14);
        rod(l.small(q, NySkin::Metal), q + Vec3(.2f, .9f, 0), q + Vec3(.12f, 1.05f, 0), .018f, .014f, kGilt, 6);
        l.d.solid(q + kUp * .47f, Vec3(.3f, .47f, .3f));
    }
}
}
}

void buildNyPark(const NewYork& city, const RoadNet&, NyDetail& out) {
    using namespace nypark;
    const NyBlock* green = nullptr;
    for (const NyBlock& b : city.blocks()) if (b.zone == NyZone::Park) green = &b;
    if (!green) return;
    Lawn l{ out, *green, green->centre() };
    auto keep = [&](const Vec3& p, float hx, float hz) { l.keep.push_back({ p.x - hx, p.z - hz, p.x + hx, p.z + hz }); };
    keep(kCarousel, 11.2f, 11.2f); keep(kZoo, 12.6f, 10.6f); keep(kCourt, 12.6f, 7.1f); keep(kPlay, 11.1f, 8.1f);
    keep(kChess + Vec3(-1.4f, 0, 0), 5.6f, 5.2f); keep(kBoathouse + Vec3(-1, 0, 0), 7.8f, 5.4f); keep(kGlasshouse, 13.4f, 7.0f);
    keep(kBandstand, 9.2f, 9.2f); keep(kFolly + Vec3(1.2f, 0, 0), 7.0f, 5.8f); keep(kPond, 2.7f, 13.0f);
    buildPond(l);
    buildBoathouse(l);
    buildCarousel(l);
    buildBandstand(l);
    buildGlasshouse(l);
    buildFolly(l);
    buildPlayground(l);
    buildCourt(l);
    buildChess(l);
    buildZoo(l);
    buildStatues(l);
    layWalks(l);
    buildGates(l);
    buildKiosks(l);
    buildSigns(l);
    buildRocks(l);
    buildHedges(l);
    for (float s : { -1.0f, 1.0f })                                   // boats waiting at the stage
        append(l.fine.at(kBoathouse), rowboat(s < 0 ? Vec3(.10f, .24f, .34f) : Vec3(.44f, .10f, .07f), false), pose(kBoathouse + Vec3(-12.9f, kPondY, s * 2.05f), -HALF_PI));
    struct Name { const char* text; Vec3 at; };
    for (const Name& n : { Name{ "Carousel", kCarousel }, { "Menagerie", kZoo }, { "Boathouse", kBoathouse }, { "Glasshouse", kGlasshouse }, { "Bandstand", kBandstand }, { "Ball court", kCourt } })
        out.labels.push_back({ n.text, n.at, 2 });
    // The ground under all of it, as NewYork::buildPark and the places above lay it.
    const Vec3 c = l.c;
    const NyBlock& b = *green;
    l.plan.lawn = { b.x0, b.z0, b.x1, b.z1 };
    l.plan.trees = b.trees;
    for (const NyRect& r : { NyRect{ b.x0, c.z - 3, b.x1, c.z + 3 }, { c.x - 3, b.z0, c.x + 3, b.z1 }, { b.x0 + 16, b.z0 + 16, b.x1 - 16, b.z0 + 20 }, { b.x0 + 16, b.z1 - 20, b.x1 - 16, b.z1 - 16 },
                             { b.x0 + 16, b.z0 + 16, b.x0 + 20, b.z1 - 16 }, { b.x1 - 20, b.z0 + 16, b.x1 - 16, b.z1 - 16 }, { c.x - 22, c.z - 22, c.x + 22, c.z + 22 } })
        l.plan.rect(r.x0, r.z0, r.x1, r.z1, .023f);
    {
        std::vector<Vec3> bank = l.shore;                             // out to where its ring of gravel ends
        for (size_t i = 0; i < bank.size(); ++i) bank[i] = bank[i] + heading(TWO_PI * (float)i / (float)bank.size()) * 1.5f;
        l.plan.shape(bank, .034f);
    }
    out.greens.push_back(std::move(l.plan));
    l.big.into(out);
    l.fine.into(out);
}
} // namespace pm
