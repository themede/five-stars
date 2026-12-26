// QueensGraves.cpp - Hillrest Cemetery: a hill laid over flat ground, the ways up it, its
// wall of iron, the gatehouse and the chapel. The stones are in QueensGravesStones.cpp.
#include "QueensParkHill.h"

namespace pm { namespace queenspart {
namespace qpark {
// =============================== the hill =============================================
float Hill::at(float x, float z) const {
    auto in = [&](float t) { const Level l = level(t); const float u = std::fabs(x - l.x), v = std::fabs(z - l.z);
        return (u < l.a && v < kCross * l.b) || (u < kCross * l.a && v < l.b); };
    if (!in(0)) return 0;
    if (in(1)) return kHigh;
    float lo = 0, hi = 1;
    for (int i = 0; i < 18; ++i) { const float m = .5f * (lo + hi); (in(m) ? lo : hi) = m; }
    return kHigh * lo;
}
Vec3 Hill::slope(float x, float z) const { return normalize(Vec3(at(x - 1.5f, z) - at(x + 1.5f, z), 3, at(x, z - 1.5f) - at(x, z + 1.5f))); }
void Hill::draw(Grounds& g) const {
    // From each level's outline to the next, in strips no longer than a grave plot: what is
    // drawn is then the rule itself, and the rows of creases fall where the steps are.
    auto corner = [](const Level& l, int i) {
        static const float u[12] = { 1, 1, kCross, kCross, -kCross, -kCross, -1, -1, -kCross, -kCross, kCross, kCross }, v[12] = { -kCross, kCross,
            kCross, 1, 1, kCross, kCross, -kCross, -kCross, -1, -1, -kCross };
        return Vec3(l.x + u[i % 12] * l.a, 0, l.z + v[i % 12] * l.b);
    };
    for (int k = 0; k <= kSteps; ++k) {
        const float t0 = (float)k / (float)kSteps, t1 = std::min(1.0f, (float)(k + 1) / (float)kSteps);
        const Level a = level(t0), b = level(t1);
        for (int i = 0; i < 12; ++i) {
            const Vec3 a0 = corner(a, i), a1 = corner(a, i + 1), b0 = corner(b, i), b1 = corner(b, i + 1);
            const int n = k == kSteps ? 1 : std::max(1, (int)std::ceil(length(a1 - a0) / 6));
            for (int j = 0; j < n; ++j) {
                const float s0 = (float)j / (float)n, s1 = (float)(j + 1) / (float)n;
                Vec3 p[4] = { lerp(a0, a1, s0), lerp(a0, a1, s1), lerp(b0, b1, s1), lerp(b0, b1, s0) };
                for (int c = 0; c < 4; ++c) p[c].y = kHigh * (c < 2 ? t0 : t1) + (c < 2 && !k ? 0 : .02f);
                Mesh& m = g.far_(p[0], S::Grass);
                const size_t first = m.verts.size();
                if (k == kSteps) tri(m, kUp, p[0], p[1], Vec3(a.x, kHigh + .02f, a.z), kTurf);          // the flat top
                else facing(m, kUp, p[0], p[1], p[2], p[3], kTurf);
                for (size_t q = first; q < m.verts.size(); ++q) m.verts[q].nrm = slope(m.verts[q].pos.x, m.verts[q].pos.z);
                nyFinish(m, first, NyFinish::Turf);
            }
        }
    }
}
void Hill::solids(NyDetail& d) const {
    for (int k = 1; k <= kSteps; ++k) {
        const Level l = level(((float)k - .5f) / (float)kSteps);
        const float y = kHigh * (float)k / (float)kSteps;
        d.solid(Vec3(l.x, .5f * y, l.z), Vec3(l.a, .5f * y, kCross * l.b), Surface::Grass);
        d.solid(Vec3(l.x, .5f * y, l.z), Vec3(kCross * l.a, .5f * y, l.b), Surface::Grass);
    }
}

namespace {
const Vec3 kBrown(.30f, .19f, .14f), kGravel(.47f, .42f, .33f);

// A path that lies on the hill: three points across, so it bends with the ground.
void hillPath(Grounds& g, const Hill& h, const std::vector<Vec3>& line, float half) {
    auto side = [&](size_t i) { return cross(kUp, normalizeSafe(line[std::min(i + 1, line.size() - 1)] - line[i ? i - 1 : 0], Vec3(0, 0, 1))); };
    for (size_t i = 0; i + 1 < line.size(); ++i) {
        const Vec3 r = side(i), q = side(i + 1);
        auto at = [&](const Vec3& p) { return h.on(p.x, p.z, .085f); };
        Mesh& m = g.far_(line[i], S::Pavement);
        const int n = std::max(1, (int)std::ceil(length(line[i + 1] - line[i]) / 1.2f));        // small pieces, or the hill comes up through it
        for (int k = 0; k < n; ++k) {
            const float t = (float)k / (float)n, u = (float)(k + 1) / (float)n;
            const Vec3 a = lerp(line[i], line[i + 1], t), b = lerp(line[i], line[i + 1], u), ra = lerp(r, q, t), rb = lerp(r, q, u);
            for (float s : { -1.0f, -.5f, 0.0f, .5f }) facing(m, kUp, at(a + ra * (s * half)), at(a + ra * ((s + .5f) * half)), at(b + rb * ((s + .5f) * half)), at(b + rb * (s * half)), kGravel);
        }
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 a = line[i] + r * (s * (half + .1f)), b = line[i + 1] + q * (s * (half + .1f)), mid = (a + b) * .5f;
            if (g.toWalk(mid) < .05f || g.taken(mid, .1f)) continue;
            const Vec3 c = r * (s * .07f), e = q * (s * .07f), up = kUp * .12f, a0 = h.on(a.x, a.z), b0 = h.on(b.x, b.z);
            Mesh& k = g.fine(a, S::Stone);
            facing(k, kUp, a0 - c + up, a0 + c + up, b0 + e + up, b0 - e + up, kGranite * .78f);
            facing(k, r * -s, a0 - c, b0 - e, b0 - e + up, a0 - c + up, kGranite * .65f);
            facing(k, r * s, a0 + c, b0 + e, b0 + e + up, a0 + c + up, kGranite * .65f);
        }
    }
    g.walks.push_back({ line, half });
}

void waysUp(Grounds& g, const Hill& h) {
    auto V = [](float x, float z) { return Vec3(x, 0, z); };
    // Straight up from the gate: the hill's own steps, faced with stone.
    Mesh& st = g.far_(V(2760, 1085), S::Stone);
    const float w = 1.6f, z = 1081;
    std::vector<Vec3> stair;
    for (int k = 1; k <= Hill::kSteps; ++k) {
        const Hill::Level l = Hill::level(((float)k - .5f) / (float)Hill::kSteps);
        const float x0 = l.x - l.a, y = Hill::kHigh * (float)k / (float)Hill::kSteps;
        float x1 = 2844;
        if (k < Hill::kSteps) { const Hill::Level n = Hill::level(((float)k + .5f) / (float)Hill::kSteps); x1 = n.x - n.a; }
        const float top = y + .082f, low = y - .068f;
        const Vec3 c = kGranite * (k & 1 ? 1.0f : 1.12f);
        mat(st, x0 + .28f, z - w, x1, z + w, top, c);
        mat(st, x0 - .03f, z - w, x0 + .28f, z + w, top + .004f, c * 1.18f);
        facing(st, Vec3(-1, 0, 0), Vec3(x0, low, z - w), Vec3(x0, low, z + w), Vec3(x0, top, z + w), Vec3(x0, top, z - w), c * .8f);
        for (float s : { -1.0f, 1.0f }) box(st, Vec3(.5f * (x0 + x1), y + .06f, z + s * (w + .18f)), Vec3(.5f * (x1 - x0), .22f, .18f),
            kBrown * 1.5f);
        stair.push_back(V(x0, z));
        // Yews like dark flames either side, a lamp now and then.
        if (k % 4 == 2) for (float s : { -1.0f, 1.0f }) {
            const Vec3 p = h.on(x0, z + s * 3.0f);
            if (k % 12 == 6) { lampPost(g.d, g.posts.at(p), p, 3.4f, kIron); continue; }
            uint32_t r = seedAt(p.x, p.z);
            const float H = pick(r, 2.6f, 3.9f);
            lathe(g.of(p, S::Grass), p, { { .30f, 0 }, { .52f, .25f * H }, { .50f, .6f * H }, { .26f, .88f * H }, { 0, H } }, Vec3(.20f, .30f, .17f),
                8);
            g.d.solid(p + kUp * (.5f * H), Vec3(.35f, .5f * H, .35f), Surface::Foliage);
        }
    }
    g.walks.push_back({ stair, w + .3f });
    // From the gate to its foot, and level all round.
    g.slab(2681.5f, 1078, 2712, 1088, .044f, kFlag);
    g.walks.push_back({ { V(2672, 1083), V(2714, 1083) }, 5.2f });
    g.walk({ V(2704, 1079), V(2703, 1042), V(2716, 1020), V(2780, 1016.5f), V(2840, 1016), V(2900, 1016.5f), V(2944, 1020), V(2957, 1046),
        V(2957, 1085), V(2957, 1116), V(2944, 1141), V(2900, 1145), V(2830, 1146), V(2760, 1145), V(2716, 1141), V(2704, 1120), V(2704, 1087) },
        1.4f, kGravel);
    g.walk({ V(2690, 1087), V(2690, 1108) }, 1.4f, kGravel);
    g.walk({ V(2830, 1153), V(2830, 1146) }, 1.6f, kGravel);
    g.walk({ V(2988, 1085), V(2957, 1085) }, 1.6f, kGravel);
    // Round and up, not quite twice, to the top.
    std::vector<Vec3> spiral;
    const float turn = TWO_PI * 1.72f;
    for (float a = .10f; a < turn;) { const float t = .02f + .86f * a / turn; const Vec3 p = Hill::round(t, a); spiral.push_back(p);
        const Hill::Level l = Hill::level(t); a += .9f / std::max(12.0f, std::sqrt(sq(l.a * std::sin(a)) + sq(l.b * std::cos(a)))); }
    {                                                                           // and in over the edge of the ring, without a corner
        const Vec3 p = spiral.back(), q = p + normalize(p - spiral[spiral.size() - 3]) * 6.0f, o = V(2851, 1080);
        for (int i = 1; i <= 12; ++i) { const float u = (float)i / 12; spiral.push_back(lerp(lerp(p, q, u), lerp(q, o, u), u)); }
    }
    hillPath(g, h, spiral, 1.25f);
    // The top: a paved ring, benches, the finest thing in the place.
    g.d.labels.push_back({ "Hillrest", V(2851, 1080), 2 });
    // Walls that hold the steeper side, where the path is cut in.
    for (int i = 0; i < 9; ++i) {
        const float x = 2768.0f + 17.0f * (float)i, zz = i % 2 ? 1052.0f - 3.0f * (float)(i % 3) : 1111.0f + 3.0f * (float)(i % 3), len = 5.5f;
        bool clear = true;
        for (float e = -len; e <= len; e += 1) clear = clear && g.toWalk(V(x + e, zz)) > .8f;
        if (!clear) continue;
        const float y0 = std::min(h.at(x - len, zz), h.at(x + len, zz)) - .3f, y1 = std::max(h.at(x - len, zz), h.at(x + len, zz)) + .75f;
        Mesh& m = g.of(V(x, zz), S::Stone);
        const size_t first = m.verts.size();
        block(m, Vec3(x, .5f * (y0 + y1), zz), Vec3(len, 0, 0), kUp * (.5f * (y1 - y0)), Vec3(0, 0, .24f), kBrown * 1.6f);
        nyFinish(m, first, NyFinish::Ashlar);
        block(m, Vec3(x, y1 + .05f, zz), Vec3(len + .08f, 0, 0), kUp * .06f, Vec3(0, 0, .32f), kGranite);
        g.d.solid(Vec3(x, .5f * (y0 + y1), zz), Vec3(len, .5f * (y1 - y0) + .06f, .26f));
        g.hold(x, zz, len + .3f, .5f);
    }
}

void railings(Grounds& g) {
    const float x0 = kGraves.x0 + .6f, x1 = kGraves.x1 - .6f, z0 = kGraves.z0 + .6f, z1 = kGraves.z1 - .6f, high = 2.1f;
    auto run = [&](const Vec3& a, const Vec3& b) {
        const Vec3 u = normalize(b - a);
        const Side f(a, cross(kUp, u) * -1.0f);                                 // its right hand runs from a to b
        const float len = length(b - a), way = dot(f.right, u);
        const int bays = std::max(1, (int)std::lround(len / 6));
        for (int i = 0; i <= bays; ++i) {
            const Vec3 p = lerp(a, b, (float)i / (float)bays);
            if (i % 3 == 0 || i == bays) { box(g.of(p, S::Stone), p + kUp * 1.15f, Vec3(.26f, 1.15f, .26f), kBrown * 1.4f);
                hip(g.of(p, S::Granite), p + kUp * 2.3f, .26f, .26f, .28f, .07f, kGranite); }
            else beam(g.of(p, S::Ironwork), p, p + kUp * (high + .2f), .05f, kIron);
            if (i == bays) break;
            const Vec3 q = lerp(a, b, (float)(i + 1) / (float)bays);
            for (float y : { .18f, high - .25f }) beam(g.of(p, S::Ironwork), p + kUp * y, q + kUp * y, .028f, kIron);
            Mesh& m = g.stones.at((p + q) * .5f).of(S::Metal);
            const int bars = (int)(length(q - p) / .22f);
            for (int k = 1; k < bars; ++k) f.slat(m, way * (dot(p - a, u) + .22f * (float)k), .1f, high + (k & 1 ? .10f : 0), 0, .012f, kIron);
        }
        fenceSolid(g.d, a, b, high, .06f);
    };
    run(Vec3(x0, 0, z0), Vec3(x1, 0, z0));
    run(Vec3(x0, 0, z1), Vec3(2827.4f, 0, z1)); run(Vec3(2832.6f, 0, z1), Vec3(x1, 0, z1));
    run(Vec3(x1, 0, z0), Vec3(x1, 0, 1082.4f)); run(Vec3(x1, 0, 1087.6f), Vec3(x1, 0, z1));
    run(Vec3(x0, 0, z0), Vec3(x0, 0, 1077.2f)); run(Vec3(x0, 0, 1092.8f), Vec3(x0, 0, z1));
    // At the two small gates the leaves stand open.
    for (const Vec3& p : { Vec3(2827.4f, 0, z1), Vec3(2832.6f, 0, z1), Vec3(x1, 0, 1082.4f), Vec3(x1, 0, 1087.6f) }) {
        const Vec3 in = p.x > 2900 ? Vec3(-1, 0, 0) : Vec3(0, 0, -1);
        railing(g.fine(p, S::Ironwork), p, p + in * 2.4f, 2.2f, .2f, kIron, 2, .012f);
        fenceSolid(g.d, p, p + in * 2.4f, 2.2f, .04f);
    }
}

void gatehouse(Grounds& g) {
    // Brownstone, at the end of Anvil Road: an arch between two turrets, a lodge beside it.
    const Vec3 c(2677, 0, 1085);
    const Side f(c, Vec3(-1, 0, 0));
    Mesh& st = g.far_(c, S::Stone);
    Mesh& m = g.far_(c, S::Metal);
    const size_t first = st.verts.size();
    const float half = 2.3f, spring = 3.4f, deep = 2.4f, top = 8.6f;
    for (float s : { -1.0f, 1.0f }) {
        f.box(st, s * (half + 1.5f), 4.3f, 0, 1.5f, 4.3f, deep, kBrown);
        solidAt(g.d, f, s * (half + 1.5f), 4.3f, 0, 1.5f, 4.3f, deep, Surface::Stone);
        for (float o : { -1.0f, 1.0f }) {                                       // buttresses and their pinnacles
            f.box(st, s * (half + 2.7f), 2.6f, o * (deep + .35f), .4f, 2.6f, .4f, kBrown * .9f);
            for (float q : { half + .35f, half + 2.65f }) { const Vec3 p = f.p(s * q, top, o * (deep - .35f));
                box(st, p + kUp * .5f, Vec3(.32f, .5f, .32f), kBrown * 1.15f); hip(st, p + kUp, .32f, .32f, 1.9f, .06f, kBrown * .9f); }
            solidAt(g.d, f, s * (half + 2.7f), 2.6f, o * (deep + .35f), .4f, 2.6f, .4f, Surface::Stone);
        }
        const Vec3 p = f.p(s * (half + 1.5f), top, 0);                          // the turret, eight-sided, with a spire
        lathe(st, p, { { 1.25f, 0 }, { 1.25f, 3.4f }, { 1.45f, 3.6f }, { 1.45f, 3.9f } }, kBrown * 1.05f, 8);
        lathe(m, p, { { 1.45f, 3.9f }, { .12f, 8.2f }, { .05f, 9.4f }, { 0, 9.4f } }, Vec3(.17f, .29f, .25f), 8);
        for (int i = 0; i < 8; ++i) { const Vec3 u = heading(TWO_PI * ((float)i + .5f) / 8), r = cross(kUp, u) * .22f, q = p + u * 1.175f;
            facing(m, u, q - r + kUp * .7f, q + r + kUp * .7f, q + r + kUp * 2.7f, q - r + kUp * 2.7f, kPane); }
    }
    // The wall over the arch, pointed: cut in strips that stop at the curve.
    auto arch = [&](float x) { const float R = 1.35f * 2 * half; return spring + std::sqrt(std::max(0.0f, sq(R) - sq(std::fabs(x) + R - half))); };
    const int n = 14;
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(-half, half, (float)i / n), b = lerpf(-half, half, (float)(i + 1) / n), ya = arch(a), yb = arch(b);
        for (float o : { -1.0f, 1.0f }) {
            facing(st, f.out * o, f.p(a, ya, o * (deep - .5f)), f.p(b, yb, o * (deep - .5f)), f.p(b, top, o * (deep - .5f)),
                f.p(a, top, o * (deep - .5f)), kBrown);
            beam(st, f.p(a, ya, o * (deep - .45f)), f.p(b, yb, o * (deep - .45f)), .16f, kBrown * 1.6f);
        }
        facing(st, kUp * -1.0f, f.p(a, ya, -deep + .5f), f.p(b, yb, -deep + .5f), f.p(b, yb, deep - .5f), f.p(a, ya, deep - .5f), kBrown * .7f);
    }
    nyFinish(st, first, NyFinish::Ashlar);
    f.box(st, 0, top + .1f, 0, half, .1f, deep - .4f, kBrown * 1.4f);
    solidAt(g.d, f, 0, 7.8f, 0, half, .8f, deep - .5f, Surface::Stone);
    for (float o : { -1.0f, 1.0f }) {                                           // a steep gable on it, a clock, the name
        const Vec3 d = f.out * o;
        tri(st, d, f.p(-half, top + .2f, o * (deep - .5f)), f.p(half, top + .2f, o * (deep - .5f)), f.p(0, top + 4.2f, o * (deep - .5f)),
            kBrown * 1.1f);
        for (int i = 0; i < 16; ++i) { auto q = [&](int k) { const float a = TWO_PI * (float)k / 16;
            return f.p(.62f * std::cos(a), top + 1.35f + .62f * std::sin(a), o * (deep - .47f)); };
            tri(m, d, q(i), q(i + 1), f.p(0, top + 1.35f, o * (deep - .47f)), kWhite); beam(m, q(i), q(i + 1), .04f, kGilt); }
        beam(m, f.p(0, top + 1.35f, o * (deep - .44f)), f.p(.22f, top + 1.7f, o * (deep - .44f)), .025f, kIron);
        beam(m, f.p(0, top + 1.35f, o * (deep - .44f)), f.p(-.1f, top + 1.85f, o * (deep - .44f)), .02f, kIron);
        text(m, f.p(0, 7.35f, o * (deep - .44f)), d, .42f, "HILLREST", kGilt, .02f);
    }
    for (float s : { -1.0f, 1.0f }) facing(m, kUp + f.right * s, f.p(s * half, top + .2f, -deep + .5f), f.p(s * half, top + .2f, deep - .5f),
        f.p(0, top + 4.2f, deep - .5f), f.p(0, top + 4.2f, -deep + .5f), Vec3(.15f, .15f, .17f));
    for (float o : { -1.0f, 1.0f }) { const Vec3 p = f.p(0, 5.0f, o * 1.0f); lathe(g.posts.at(p).glow, p, { { .08f, 0 }, { .16f, .3f } },
        kWarm * .8f, 6); beam(m, p + kUp * .3f, p + kUp * 1.3f, .015f, kIron); if (o > 0) g.d.lamps.push_back({ p, kWarm, 260, 16, 80, 26 }); }
    // The lodge: where one asks for a plot by number.
    const Vec3 l(2677.5f, 0, 1096.5f);
    box(g.far_(l, S::Stone), l + kUp * 1.7f, Vec3(3.2f, 1.7f, 4.6f), kBrown * 1.1f);
    gable(g.big.at(l), l + kUp * 3.4f, Vec3(0, 0, 1), 4.6f, 3.2f, 2.8f, .35f, Vec3(.15f, .15f, .17f), S::Stone, kBrown * 1.1f);
    box(g.far_(l, S::Brick), l + Vec3(1.4f, 5.4f, 2.6f), Vec3(.35f, 1.3f, .35f), kBrown);
    g.d.solid(l + kUp * 2.6f, Vec3(3.2f, 2.6f, 4.6f));
    for (float s : { -1.0f, 1.0f }) for (float zz : { -2.4f, 2.4f }) { const Side w(l + Vec3(s * 3.2f, 0, zz), Vec3(s, 0, 0));
        w.box(g.of(l, S::Stone), 0, 1.75f, 0, .75f, .85f, .06f, kLime); w.sheet(g.posts.at(l).glow, -.6f, .6f, 1.05f, 2.45f, .07f, kWarm * .6f);
        for (float x : { -.2f, .2f }) w.box(g.of(l, S::Wood), x, 1.75f, .08f, .025f, .7f, .02f, kIron); }
    const Side door(l + Vec3(3.2f, 0, 0), Vec3(1, 0, 0));
    door.box(g.of(l, S::Wood), 0, 1.1f, .02f, .55f, 1.1f, .05f, kParkGreen * 1.5f);
    text(g.of(l, S::GoldLeaf), door.p(0, 2.4f, .06f), door.out, .22f, "KEEPER", kGilt);
    append(g.small.at(l), anybody(Pose::Stand, 1871), nykit::pose(door.p(1.4f, .02f, 1.2f), HALF_PI));
    g.hold(2677.5f, 1090, 5, 13);
    poster(g, Vec3(2686.5f, 0, 1091.5f), Vec3(-1, 0, 0), "HILLREST CEMETERY", "GATES CLOSE AT DUSK");
    place(g.d, NyUse::Look, Vec3(2685, .04f, 1091.5f), "Hillrest Cemetery, founded on a farm", HALF_PI);
}

void chapel(Grounds& g) {
    const Vec3 c(2690, 0, 1118);
    const float hx = 4.4f, hz = 8.4f, high = 5.2f;
    NyPart& p = g.big.at(c);
    Mesh& st = p.of(S::Stone);
    const Vec3 wallTint(.50f, .45f, .37f);
    const size_t first = st.verts.size();
    wall(g.d, st, c + Vec3(-hx, 0, -hz), Vec3(1, 0, 0), 2 * hx, high, .4f, { { hx - .95f, hx + .95f, 0, 2.9f } }, wallTint, Surface::Stone);
    wall(g.d, st, c + Vec3(-hx, 0, hz), Vec3(1, 0, 0), 2 * hx, high, .4f, {}, wallTint, Surface::Stone);
    const std::vector<Hole> lights = { { 2.0f, 3.0f, 1.5f, 4.2f }, { 5.4f, 6.4f, 1.5f, 4.2f }, { 8.8f, 9.8f, 1.5f, 4.2f },
        { 12.2f, 13.2f, 1.5f, 4.2f } };
    for (float s : { -1.0f, 1.0f }) wall(g.d, st, c + Vec3(s * hx, 0, -hz + .2f), Vec3(0, 0, 1), 2 * hz - .4f, high, .4f, lights, wallTint,
        Surface::Stone);
    nyFinish(st, first, NyFinish::Ashlar);
    gable(p, c + kUp * high, Vec3(0, 0, 1), hz + .2f, hx + .2f, 4.6f, .4f, Vec3(.16f, .17f, .20f), S::Stone, wallTint);
    g.d.solid(c + kUp * (high + .5f), Vec3(hx, .5f, hz));
    // Glass that glows both ways: figures nobody can name, in lead.
    static const Vec3 pane[6] = { { .60f, .10f, .07f }, { .08f, .20f, .56f }, { .62f, .46f, .10f }, { .10f, .40f, .20f }, { .42f, .14f, .48f },
        { .50f, .54f, .58f } };
    NyPatches near_(40.0f, 60.0f);
    NyPart& q = near_.at(c);
    uint32_t r = 0x6A55u;
    for (float s : { -1.0f, 1.0f }) for (const Hole& w : lights) {
        const Side f(c + Vec3(s * hx, 0, -hz + .2f + .5f * (w.x0 + w.x1)), Vec3(s, 0, 0));
        for (int i = 0; i < 3; ++i) for (int k = 0; k < 8; ++k) {
            const float x0 = -.5f + (float)i / 3, y0 = 1.5f + 2.7f * (float)k / 8;
            const Vec3 col = pane[(i == 1 && k > 1 && k < 7) ? (k == 5 ? 2 : k & 1 ? 0 : 4) : dice(r, 2) ? 1 : dice(r, 6)] * .75f;
            for (float o : { -1.0f, 1.0f }) facing(q.glow, f.out * o, f.p(x0, y0, o * .02f), f.p(x0 + 1 / 3.0f, y0, o * .02f),
                f.p(x0 + 1 / 3.0f, y0 + .3375f, o * .02f), f.p(x0, y0 + .3375f, o * .02f), col);
        }
        for (float x : { -1 / 6.0f, 1 / 6.0f }) f.box(q.of(S::Ironwork), x, 2.85f, 0, .02f, 1.35f, .035f, kIron);
        f.box(st, 0, 1.45f, .22f, .62f, .07f, .1f, kLime);
        // A pointed hood over each, and a buttress between them.
        for (float e : { -1.0f, 1.0f }) beam(st, f.p(e * .62f, 4.2f, .23f), f.p(0, 4.85f, .23f), .08f, kLime);
        f.box(st, 1.7f, 1.8f, .45f, .28f, 1.8f, .28f, wallTint * .85f);
    }
    for (int i = 0; i < 18; ++i) mat(q.of(S::Pavement), c.x - hx + .2f, c.z - hz + .2f + .888f * (float)i, c.x + hx - .2f,
        c.z - hz + .2f + .888f * (float)(i + 1), .055f, i & 1 ? Vec3(.40f, .33f, .27f) : Vec3(.46f, .41f, .34f));
    mat(q.of(S::Plaster), c.x - .7f, c.z - hz + .3f, c.x + .7f, c.z + hz - 3, .066f, Vec3(.38f, .06f, .06f));
    mat(st, c.x - 1.2f, c.z - hz - 2.2f, c.x + 1.2f, c.z - hz + .2f, .05f, kFlag);
    // The bell in its gable, the porch, a round window over it.
    const Vec3 b = c + Vec3(0, high + 4.6f, -hz + .6f);
    for (float s : { -1.0f, 1.0f }) block(st, b + Vec3(s * .55f, .6f, 0), Vec3(.16f, 0, 0), kUp * .9f, Vec3(0, 0, .3f), wallTint);
    gable(p, b + kUp * 1.5f, Vec3(0, 0, 1), .4f, .7f, .8f, .12f, Vec3(.16f, .17f, .20f), S::Stone, wallTint);
    lathe(p.of(S::GoldLeaf), b + kUp * .35f, { { .34f, 0 }, { .26f, .2f }, { .18f, .5f }, { 0, .62f } }, kGilt * .7f, 12);
    beam(st, b + kUp * 2.3f, b + kUp * 3.5f, .06f, kLime); beam(st, b + Vec3(-.35f, 3.05f, 0), b + Vec3(.35f, 3.05f, 0), .06f, kLime);
    for (int i = 0; i < 12; ++i) { auto w = [&](float k, float a) { return c + Vec3(k * std::cos(a), high + 1.3f + k * std::sin(a), -hz - .24f); };
        const float a0 = TWO_PI * (float)i / 12, a1 = TWO_PI * (float)(i + 1) / 12; tri(q.glow, Vec3(0, 0, -1), w(0, 0), w(.85f, a0), w(.85f, a1),
        pane[i % 5] * .7f); beam(st, w(.92f, a0), w(.92f, a1), .1f, kLime); }
    for (float s : { -1.0f, 1.0f }) { beam(st, c + Vec3(s * 1.05f, 0, -hz - .25f), c + Vec3(s * 1.05f, 2.9f, -hz - .25f), .13f, kLime);
        beam(st, c + Vec3(s * 1.05f, 2.9f, -hz - .25f), c + Vec3(0, 4.2f, -hz - .25f), .13f, kLime);
        block(p.of(S::Wood), c + Vec3(s * 1.0f, 1.4f, -hz + .75f), Vec3(.04f, 0, 0), kUp * 1.38f, Vec3(0, 0, .48f), kOak * .5f); }
    // Pews, a lectern, a table with a cloth, a harmonium, candles.
    for (int i = 0; i < 5; ++i) for (float s : { -1.0f, 1.0f }) {
        const Vec3 o = c + Vec3(s * 2.45f, .055f, -5.2f + 1.7f * (float)i);
        box(q.of(S::Wood), o + kUp * .44f, Vec3(1.45f, .03f, .20f), kOak * .7f);
        block(q.of(S::Wood), o + Vec3(0, .55f, -.24f), Vec3(1.45f, 0, 0), kUp * .45f, Vec3(0, 0, .025f), kOak * .62f);
        for (float e : { -1.45f, 1.45f }) box(q.of(S::Wood), o + Vec3(e, .48f, -.02f), Vec3(.03f, .48f, .27f), kOak * .55f);
        g.d.solid(o + Vec3(0, .45f, -.05f), Vec3(1.48f, .45f, .26f), Surface::Wood);
        if ((i * 2 + (s > 0)) % 4 == 1) append(near_.at(c), anybody(Pose::Sit, 660u + (uint32_t)i * 7u), nykit::pose(o + Vec3(-.5f, .47f, 0), 0));
    }
    const Vec3 a = c + Vec3(0, .055f, hz - 1.5f);
    box(q.of(S::Stone), a + kUp * .45f, Vec3(1.3f, .45f, .4f), kLime); box(q.of(S::Plaster), a + kUp * .92f, Vec3(1.4f, .025f, .45f), kWhite);
    g.d.solid(a + kUp * .47f, Vec3(1.4f, .47f, .45f));
    for (float x : { -1.05f, -.8f, .8f, 1.05f }) { lathe(q.of(S::Metal), a + Vec3(x, .945f, 0), { { .07f, 0 }, { .02f, .04f }, { .02f, .22f },
        { .05f, .25f }, { 0, .25f } }, kGilt, 7); rod(q.of(S::Moulded), a + Vec3(x, 1.19f, 0), a + Vec3(x, 1.42f, 0), .02f, .02f, kWhite, 6);
        ball(q.glow, a + Vec3(x, 1.47f, 0), Vec3(.015f, .035f, .015f), kWarm, 4, 5); }
    for (int i = 0; i < 9; ++i) ball(q.of(S::Plaster), a + Vec3(-.24f + .06f * (float)i, 1.1f + .05f * (float)(i % 3), 0), Vec3(.06f, .06f, .06f),
        i % 3 ? kWhite : kRed, 4, 6);
    box(q.of(S::Wood), c + Vec3(-3.2f, .65f, hz - 1.1f), Vec3(.75f, .6f, .35f), kOak * .5f); g.d.solid(c + Vec3(-3.2f, .65f, hz - 1.1f),
        Vec3(.75f, .65f, .35f), Surface::Wood);
    for (float zz : { -4.5f, 1.0f, 6.0f }) { const Vec3 o = c + Vec3(0, 4.0f, zz); roomLamp(g.d, o, kWarm, 95, 11);
        hoop(q.of(S::Ironwork), o + kUp * .1f, Vec3(.6f, 0, 0), Vec3(0, 0, .6f), .02f, kIron * 1.6f, 10);
        beam(q.of(S::Ironwork), o + kUp * .1f, o + kUp * 1.2f, .012f, kIron); for (int i = 0; i < 6; ++i) ball(q.glow, onRing(o, .6f, (float)i, 6, .2f),
        Vec3(.03f, .06f, .03f), kWarm, 4, 5); }
    mat(q.of(S::Wood), c.x - hx + .2f, c.z - hz + .2f, c.x + hx - .2f, c.z + hz - .2f, high - .02f, kOak * .5f);
    facing(q.of(S::Wood), -kUp, Vec3(c.x - hx + .2f, high - .04f, c.z - hz + .2f), Vec3(c.x + hx - .2f, high - .04f, c.z - hz + .2f),
        Vec3(c.x + hx - .2f, high - .04f, c.z + hz - .2f), Vec3(c.x - hx + .2f, high - .04f, c.z + hz - .2f), kOak * .6f);
    for (int i = 0; i < 6; ++i) block(q.of(S::Wood), Vec3(c.x, high - .16f, c.z - hz + 1.6f + 2.65f * (float)i), Vec3(hx - .2f, 0, 0), kUp * .11f,
        Vec3(0, 0, .09f), kOak * .45f);
    near_.into(g.d);
    room(g.d, c + Vec3(-hx + .2f, 0, -hz + .2f), c + Vec3(hx - .2f, high, hz - .2f), "Hillrest chapel", .22f, .6f);
    place(g.d, NyUse::Seat, c + Vec3(1.6f, .06f, -2.85f), "Pew", 0);
    g.d.labels.push_back({ "Chapel", c, 2 });
    g.hold(c.x, c.z - 1, hx + 1.4f, hz + 2.4f);
}
}
} // namespace qpark

void graves(const Here&, NyDetail& out) {
    using namespace qpark;
    Grounds g(out, 120);
    // the stones take the most of what may be seen at once
    g.mid = NyPatches(48.0f, 115.0f); g.small = NyPatches(24.0f, 48.0f); g.stones = NyPatches(14.0f, 28.0f);
    const Hill hill;
    hill.draw(g);
    hill.solids(out);
    gatehouse(g);
    chapel(g);
    waysUp(g, hill);
    railings(g);
    monuments(g, hill);
    // Trees before stones: a stone gives way to a root.
    for (int i = 0; i < 900 && out.trees.size() - g.m_first < 105; ++i) {
        uint32_t s = seedAt((float)i, 11, 17);
        const float x = pick(s, 2676, 2984), z = pick(s, 1013, 1149), y = hill.at(x, z);
        if (y > 7.4f || (std::fabs(z - 1080) < 14 && rnd(s) < .7f)) continue;   // the view from the top stays open
        if (g.tree(Vec3(x, 0, z), pick(s, 7, 12), pick(s, 2.6f, 4.4f), 11)) out.trees.back().pos.y = y;
    }
    headstones(g, hill);
    for (size_t k = g.walks.size(); k-- > 0;) if (g.walks[k].half > 4 || g.walks[k].line.size() < 9) g.walks.erase(g.walks.begin() + (long long)k);
    // Benches along the level way and the spiral, on the ground wherever that is.
    float run = 0;
    for (const Grounds::Walk& w : g.walks)
        for (size_t i = 1; i + 1 < w.line.size(); ++i) {
            run += lengthXZ(w.line[i] - w.line[i - 1]);
            if (run < 34) continue;
            const Vec3 u = normalizeSafe(w.line[i + 1] - w.line[i - 1], Vec3(0, 0, 1)), r = cross(kUp, u), p = w.line[i] + r * (w.half + .75f);
            if (g.toWalk(p) < .6f || g.taken(p, .2f) || g.toTree(p) < 1.6f) continue;
            const float yaw = std::fabs(r.x) > std::fabs(r.z) ? (r.x > 0 ? -HALF_PI : HALF_PI) : (r.z > 0 ? PI : 0);
            const Vec3 q = hill.on(p.x, p.z);
            bench(out, g.small.at(q), q, yaw, kOak, kIron);
            if (seedAt(p.x, p.z) % 3 == 0) sitter(g, q + kUp * .46f, yaw, seedAt(p.x, p.z));
            run = 0;
        }
}
}} // namespace pm::queenspart
