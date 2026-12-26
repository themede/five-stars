// QueensBridge.cpp - the steel of the Meridian Bridge. The road is a plain slab the
// highway code draws; this hangs it in a cantilever truss of two great humps, on
// four towers with stone feet and spires, lit along its upper edge by a string of
// lamps. Where it comes ashore the slab lies on tiled vaults between granite walls.
//
// Everything is measured from the road, deckY(x). Nothing of it comes nearer the
// middle of the road than 9 m, or crosses it lower than the lamps on the median.
#include "QueensKit.h"

namespace pm { namespace queenspart {
void bridgeRock(NyDetail& out);                       // QueensBridgeRock.cpp: the islet under the middle of it
namespace {
const Vec3 kBuff(.37f, .33f, .25f), kBuffDark(.27f, .24f, .19f), kFoot_(.45f, .42f, .37f), kFootDark(.33f, .31f, .28f), kTile(.62f, .57f, .46f),
    kVerdigris(.20f, .36f, .30f);
constexpr float kTruss = 10.35f, kOverRoad = 10.4f, kPeak = 40.0f;  // the plane of a truss; the lowest thing across; the humps
constexpr float kEnds[2] = { 832.0f, 1950.0f }, kTowers[4] = { 900, 1395, 1557, 1885 };

struct Span { float x0, x1, low; int panels; bool t0, t1; };        // low: how far the upper edge comes down; which ends are towers
const Span kSpans[5] = { { 832, 900, 12.4f, 5, false, true }, { 900, 1395, 14.5f, 34, true, true }, { 1395, 1557, 25, 10, true, true },
    { 1557, 1885, 14.5f, 22, true, true }, { 1885, 1950, 12.4f, 5, true, false } };
float upper(const Span& s, float x) {                               // over the road
    const float a = s.t0 ? (x - s.x0) : 1e9f, b = s.t1 ? (s.x1 - x) : 1e9f, half = s.t0 && s.t1 ? .5f * (s.x1 - s.x0) : s.x1 - s.x0;
    return s.low + (kPeak - s.low) * std::pow(1 - saturate(std::min(a, b) / half), 1.75f);
}

struct Steel {
    NyPart& far_;                                                   // always there: what makes the outline
    NyPatches lace{ 60, 170 };                                      // what one sees only from the road
    // A built-up member: two flat channels `gap` apart along `apart`, laced to and fro on both faces.
    void laced(const Vec3& a, const Vec3& b, const Vec3& apart, float gap, float half, const Vec3& col) {
        SimpleMeshData& m = far_.of(NySkin::RivetPlate);
        const Vec3 d = normalize(b - a), side = normalizeSafe(apart - d * dot(apart, d), kUp), over = cross(d, side), mid = (a + b) * .5f,
            along = (b - a) * .5f;
        for (float s : { -1.0f, 1.0f }) block(m, mid + side * (s * gap), along, side * .07f, over * half, col);
        SimpleMeshData& l = lace.at(mid).of(NySkin::Metal);
        const float len = 2 * length(along);
        const int n = std::max(2, (int)(len / (2.6f * gap)));
        for (int i = 0; i < n; ++i) {
            const Vec3 p = a + d * (len * (float)i / (float)n), q = a + d * (len * (float)(i + 1) / (float)n), g = side * (i & 1 ? gap : -gap),
                w = normalize(q - p - g * 2.0f);
            const Vec3 e = cross(w, over) * .07f;
            for (float s : { -1.0f, 1.0f }) { const Vec3 o = over * (s * (half - .03f)); facing(l, over, p + g + o - e, q - g + o - e, q - g + o + e,
                p + g + o + e, col * .85f); facing(l, -over, p + g + o - e, q - g + o - e, q - g + o + e, p + g + o + e, col * .7f); }
        }
    }
    void solidBeam(const Vec3& a, const Vec3& b, float wide, float high, const Vec3& col) {     // a box girder: high as near upright as it goes
        const Vec3 d = normalize(b - a), side = normalizeSafe(cross(kUp, d), Vec3(1, 0, 0)), over = cross(d, side);
        block(far_.of(NySkin::RivetPlate), (a + b) * .5f, (b - a) * .5f, side * wide, over * high, col);
    }
};

void truss(Steel& st) {
    const Vec3 X(1, 0, 0);
    int lamp = 0;
    for (const Span& s : kSpans) {
        const bool ashore = s.x0 > 1880;
        for (int i = 0; i <= s.panels; ++i) {
            const float w = (s.x1 - s.x0) / (float)s.panels, x = s.x0 + w * (float)i, h = upper(s, x), y = deckY(x);
            const bool tower = (i == 0 && s.t0) || (i == s.panels && s.t1);
            const float xn = x + w, hn = i < s.panels ? upper(s, xn) : 0, yn = i < s.panels ? deckY(xn) : 0, bottom = -1.7f;
            for (float side : { -1.0f, 1.0f }) {
                const float z = kBridgeZ + side * kTruss;
                const Vec3 lo(x, y + bottom, z), hi(x, y + h, z), lon(xn, yn + bottom, z), hin(xn, yn + hn, z);
                if (!tower) st.laced(lo, hi, X, .42f, .30f, kBuff);
                if (i == s.panels) continue;
                st.solidBeam(hi, hin, .42f, .55f, kBuff); st.solidBeam(lo, lon, .42f, .50f, kBuffDark);
                // Diagonals fall away from the nearer tower: they are ropes, the posts are posts.
                const bool west = s.t0 && (!s.t1 || i < s.panels / 2);
                const Vec3 a = west ? hi : lo, b = west ? lon : hin;
                if (h > 23 || hn > 23) {                             // tall panels are halved: a strut across the middle and short ties
                    const Vec3 m0 = lerp(lo, hi, .5f), m1 = lerp(lon, hin, .5f), c = (a + b) * .5f;
                    st.laced(a, b, X, .34f, .24f, kBuff); st.solidBeam(m0, m1, .16f, .20f, kBuff);
                    st.solidBeam(c, west ? hin : hi, .12f, .14f, kBuff); st.solidBeam(c, west ? lo : lon, .12f, .14f, kBuff);
                } else st.laced(a, b, X, .30f, .22f, kBuff);
                SimpleMeshData& l = st.lace.at(lo).of(NySkin::Metal); // plates where they meet
                for (const Vec3& q : { lo, hi }) block(l, q + Vec3(0, q.y < y ? .5f : -.5f, side * .46f), Vec3(1.15f, 0, 0), kUp * .75f,
                    Vec3(0, 0, .03f), kBuff * 1.08f);
                for (int k = 0; k < 2; ++k, ++lamp) {                // the necklace
                    const Vec3 c = lerp(hi, hin, .25f + .5f * (float)k) + kUp * 1.35f;
                    ball(st.far_.glow, c, Vec3(.24f, .24f, .24f), Vec3(1.0f, .80f, .50f), 3, 5);
                    beam(l, c - kUp * .85f, c - kUp * .2f, .05f, kBuffDark);
                }
            }
            // Across the road: struts from truss to truss, crosses between them, a frame at every post.
            if (!tower) {
                const Vec3 a(x, y + h, kBridgeZ - kTruss), b(x, y + h, kBridgeZ + kTruss);
                st.solidBeam(a, b, .22f, .34f, kBuff);
                const float foot = std::max(kOverRoad + .3f, h - 5.5f);
                if (h > kOverRoad + 1.6f) {
                    st.solidBeam(Vec3(x, y + foot, a.z), Vec3(x, y + foot, b.z), .16f, .22f, kBuff);
                    SimpleMeshData& l = st.lace.at(a).of(NySkin::Metal);
                    const int n = 6;
                    for (int k = 0; k < n; ++k) { const float z0 = lerpf(a.z, b.z, (float)k / n), z1 = lerpf(a.z, b.z, (float)(k + 1) / n);
                        beam(l, Vec3(x, y + (k & 1 ? foot : h), z0), Vec3(x, y + (k & 1 ? h : foot), z1), .07f, kBuff); }
                }
                if (h > 21) st.solidBeam(Vec3(x, y + kOverRoad + .5f, a.z), Vec3(x, y + kOverRoad + .5f, b.z), .16f, .24f, kBuff);
                if (!ashore) { st.solidBeam(Vec3(x, y - 1.75f, a.z), Vec3(x, y - 1.75f, b.z), .20f, .60f, kBuffDark); }
            }
            if (i < s.panels) for (float e : { -1.0f, 1.0f }) {
                beam(st.far_.of(NySkin::Metal), Vec3(x, y + h - .1f - .06f * e, kBridgeZ - e * kTruss), Vec3(xn, yn + hn - .1f - .06f * e,
                    kBridgeZ + e * kTruss), .09f, kBuff);
                if (!ashore) { beam(st.lace.at(Vec3(x, 0, kBridgeZ)).of(NySkin::Metal), Vec3(x, y - 2.0f - .06f * e, kBridgeZ - e * kTruss),
                    Vec3(xn, yn - 2.0f - .06f * e, kBridgeZ + e * kTruss), .09f, kBuffDark);
                    for (float q : { 3.0f, 7.0f }) beam(st.far_.of(NySkin::Metal), Vec3(x, y - 1.32f, kBridgeZ + e * q),
                    Vec3(xn, yn - 1.32f, kBridgeZ + e * q), .24f, kBuffDark); }
            }
        }
    }
    // Portals at both ends: a deep plate over the way in, with the name and the year.
    for (int e = 0; e < 2; ++e) {
        const float x = kEnds[e], y = deckY(x), out = e ? 1.0f : -1.0f;
        SimpleMeshData& m = st.far_.of(NySkin::Metal);
        block(m, Vec3(x + out * .5f, y + kOverRoad + 1.15f, kBridgeZ), Vec3(.12f, 0, 0), kUp * 1.05f, Vec3(0, 0, kTruss - .3f), kBuff);
        nykit::text(m, Vec3(x + out * .64f, y + kOverRoad + .75f, kBridgeZ), Vec3(out, 0, 0), .95f, "MERIDIAN BRIDGE", kWhite, .04f);
        for (float side : { -1.0f, 1.0f }) {                         // urns on the end posts
            const Vec3 c(x, y + 12.9f, kBridgeZ + side * kTruss);
            lathe(m, c, { { .8f, 0 }, { .8f, .3f }, { .4f, .5f }, { .3f, 1.0f }, { .8f, 1.8f }, { .9f, 2.4f }, { .5f, 2.7f }, { .2f, 3.2f },
                { 0, 3.9f } }, kVerdigris, 10);
        }
    }
}

// A tower: two granite shafts with an arch between them out of the water, on each a
// tapering cage of steel past the road, tied over it twice, and a spire on top.
void towerAt(Steel& st, NyDetail& out, float x) {
    const float y = deckY(x), stone = y - 2.9f, base = -13.0f;
    NyPart& p = st.far_;
    SimpleMeshData &g = p.of(NySkin::Stone), &m = p.of(NySkin::Metal);
    const float zs = 11.0f;
    for (float side : { -1.0f, 1.0f }) {
        const Vec3 c(x, 0, kBridgeZ + side * zs);
        auto course = [&](float y0, float y1, float hx, float hz, const Vec3& col) { box(g, Vec3(c.x, .5f * (y0 + y1), c.z),
            Vec3(hx, .5f * (y1 - y0), hz), col); };
        const float split = std::min(3.0f, stone - 1.6f);
        course(base, split - .8f, 4.6f, 3.6f, kFootDark); course(split - .8f, split, 4.3f, 3.3f, kFoot_); course(split, stone - .9f, 3.6f, 2.6f,
            kFoot_ * .94f); course(stone - .9f, stone, 4.0f, 3.0f, kFoot_ * 1.08f);
        // quoins
        for (int k = 0; (float)k * 1.5f + split + 1.2f < stone - 1.2f; ++k) for (float ex : { -1.0f, 1.0f }) for (float ez : { -1.0f,
            1.0f }) block(g, Vec3(c.x + ex * 3.3f, split + 1.2f + 1.5f * (float)k, c.z + ez * 2.3f), Vec3(k & 1 ? .42f : .62f, 0, 0), kUp * .55f,
            Vec3(0, 0, k & 1 ? .62f : .42f), kFoot_ * 1.1f);
        out.solid(Vec3(c.x, .5f * (base + stone), c.z), Vec3(3.9f, .5f * (stone - base), 2.9f));
        out.solid(Vec3(c.x, stone + 22, c.z), Vec3(2.0f, 22, 1.5f), Surface::Metal);
        // The cage.
        const float top = y + kPeak + 3;
        auto corner = [&](float ex, float ez, float yy) { const float t = saturate((yy - stone) / (top - stone));
            return Vec3(c.x + ex * lerpf(2.1f, 1.2f, t), yy, c.z + ez * lerpf(1.45f, .95f, t)); };
        const int n = 10;
        for (int k = 0; k < n; ++k) {
            const float y0 = lerpf(stone, top, (float)k / n), y1 = lerpf(stone, top, (float)(k + 1) / n);
            const float cx[5] = { -1, 1, 1, -1, -1 }, cz[5] = { -1, -1, 1, 1, -1 };
            for (int i = 0; i < 4; ++i) {
                const Vec3 a = corner(cx[i], cz[i], y0), b = corner(cx[i], cz[i], y1), e = corner(cx[i + 1], cz[i + 1], y0),
                    f = corner(cx[i + 1], cz[i + 1], y1);
                beam(m, a, b, .26f, kBuff); beam(m, b, f, .15f, kBuff); beam(m, a, f, .09f, kBuff); beam(m, e, b, .09f, kBuff);
            }
        }
        // Its head: a cornice, a lantern of four posts, a roof of green copper drawn out to a point.
        const Vec3 h(c.x, top, c.z);
        box(m, h + kUp * .25f, Vec3(1.9f, .25f, 1.6f), kBuff * 1.1f); box(m, h + kUp * .65f, Vec3(1.6f, .15f, 1.3f), kBuffDark);
        for (float ex : { -1.0f, 1.0f }) for (float ez : { -1.0f, 1.0f }) { box(m, h + Vec3(ex * 1.15f, 1.8f, ez * .9f), Vec3(.18f, 1.0f, .18f),
            kBuff); lathe(m, h + Vec3(ex * 1.55f, .8f, ez * 1.25f), { { .20f, 0 }, { .28f, .3f }, { .10f, .6f }, { 0, 1.3f } }, kVerdigris, 6); }
        ball(p.glow, h + kUp * 1.7f, Vec3(.42f, .6f, .42f), Vec3(1, .78f, .45f), 4, 8);
        lathe(m, h + kUp * 2.8f, { { 1.9f, 0 }, { 1.9f, .25f }, { 1.35f, .6f }, { .85f, 1.8f }, { .45f, 3.6f }, { .22f, 5.4f }, { .42f, 5.7f },
            { .42f, 6.1f }, { .12f, 6.5f }, { 0, 9.4f } }, kVerdigris, 8);
    }
    // Between the shafts below the road: an arch of stone, in steps round the curve.
    const float in = zs - 2.6f, crown = stone - 1.4f, spring = std::max(crown - in, 1.0f);
    for (int k = 0; k < 10; ++k) {
        const float a = PI * (float)k / 10, b = PI * (float)(k + 1) / 10;
        auto at = [&](float t) { return Vec3(0, spring + (crown - spring) * std::sin(t), kBridgeZ - in * std::cos(t)); };
        const Vec3 q = at(a), r = at(b);
        for (float s : { -1.0f, 1.0f }) facing(g, Vec3(s, 0, 0), q + Vec3(x + s * 2.2f, 0, 0), r + Vec3(x + s * 2.2f, 0, 0),
            Vec3(x + s * 2.2f, stone, r.z), Vec3(x + s * 2.2f, stone, q.z), kFoot_ * .94f);
        facing(g, Vec3(0, -1, .2f * std::cos(a)), q + Vec3(x - 2.2f, 0, 0), r + Vec3(x - 2.2f, 0, 0), r + Vec3(x + 2.2f, 0, 0),
            q + Vec3(x + 2.2f, 0, 0), kFootDark);
    }
    facing(g, kUp, Vec3(x - 2.2f, stone, kBridgeZ - in), Vec3(x + 2.2f, stone, kBridgeZ - in), Vec3(x + 2.2f, stone, kBridgeZ + in),
        Vec3(x - 2.2f, stone, kBridgeZ + in), kFoot_);
    // Over the road: a low tie and a high one, arched beneath and laced.
    for (int k = 0; k < 2; ++k) {
        const float y0 = y + (k ? 33.0f : kOverRoad + 3.2f), y1 = y0 + (k ? 6.0f : 3.4f);
        const float reach = zs - 1.0f;
        for (float ex : { -1.0f, 1.0f }) {
            const float xx = x + ex * (k ? 1.25f : 1.65f);
            beam(m, Vec3(xx, y1, kBridgeZ - reach), Vec3(xx, y1, kBridgeZ + reach), .28f, kBuff);
            const int n = 12;
            for (int i = 0; i < n; ++i) {
                auto low = [&](int j) { const float t = 2.0f * (float)j / n - 1; return Vec3(xx, y0 - (k ? 4.5f : 2.6f) * t * t,
                    kBridgeZ + reach * t); };
                const Vec3 a = low(i), b = low(i + 1);
                beam(m, a, b, .22f, kBuff); beam(m, a, Vec3(xx, y1, i & 1 ? a.z : b.z), .09f, kBuff); beam(m, Vec3(xx, y1, a.z), b, .09f, kBuff);
            }
        }
    }
    // the borough's shield on the high tie
    block(m, Vec3(x, y + 36, kBridgeZ), Vec3(1.4f, 0, 0), kUp * 1.7f, Vec3(0, 0, 1.5f), kVerdigris);
    for (float s : { -1.0f, 1.0f }) nykit::text(m, Vec3(x + s * 1.42f, y + 35.2f, kBridgeZ), Vec3(s, 0, 0), 1.7f, "M", kBuff * 1.6f, .05f);
}

// Ashore: vaults one can walk through, a pier under each of the slab's own legs.
void vaults(const Here& h, NyDetail& out) {
    std::vector<float> row;
    for (const Decks::Bent& b : h.city.decks().bents()) if (b.top.x > 1896 && b.top.x < 1976 && std::fabs(b.top.z - kBridgeZ) < 9) row.push_back(b.top.x);
    std::sort(row.begin(), row.end());
    std::vector<float> x;
    for (float v : row) if (x.empty() || v > x.back() + 3) x.push_back(v);
    if (x.size() < 2) return;
    NyPatches near_(40, 150);
    out.parts.emplace_back();
    NyPart& p = out.parts.back();
    SimpleMeshData& g = p.of(NySkin::Stone);
    const float wide = 8.75f, hp = 1.35f;
    for (size_t i = 0; i < x.size(); ++i) {
        const float top = deckY(x[i]) - 1.03f;
        box(g, Vec3(x[i], .5f * top, kBridgeZ), Vec3(hp, .5f * top, wide), kFoot_); out.solid(Vec3(x[i], .5f * top, kBridgeZ),
            Vec3(hp, .5f * top, wide));
        for (float s : { -1.0f, 1.0f }) { box(g, Vec3(x[i], .5f, kBridgeZ + s * wide), Vec3(hp + .2f, .5f, .3f), kFootDark);
            box(g, Vec3(x[i], .5f * top + .4f, kBridgeZ + s * (wide + .14f)), Vec3(.75f, .5f * top - .4f, .15f), kFoot_ * 1.08f); }
    }
    for (size_t i = 0; i + 1 < x.size(); ++i) {
        const float a = x[i] + hp, b = x[i + 1] - hp, r = .5f * (b - a), mid = .5f * (a + b), top = std::min(deckY(a), deckY(b)) - 1.03f,
            rise = std::min(r, 3.3f), spring = top - .45f - rise;
        NyPart& q = near_.at(Vec3(mid, 0, kBridgeZ));
        const int n = 14, m = 10;
        auto at = [&](int k, float z) { const float t = PI * (float)k / (float)n; return Vec3(mid - r * std::cos(t), spring + rise * std::sin(t),
            z); };
        for (int k = 0; k < n; ++k) {
            const Vec3 in(-(at(k, 0).x + at(k + 1, 0).x) * .5f + mid, -1.5f, 0);
            for (float s : { -1.0f, 1.0f }) {
                const float z = kBridgeZ + s * wide;
                const Vec3 c = at(k, z), d = at(k + 1, z);
                facing(g, Vec3(0, 0, s), c, d, Vec3(d.x, top, z), Vec3(c.x, top, z), kFoot_ * .95f);
                // the arch's own stones, standing proud
                const Vec3 rc = normalize(Vec3(c.x - mid, (c.y - spring) * r / rise, 0)), rd = normalize(Vec3(d.x - mid, (d.y - spring) * r / rise,
                    0));
                facing(g, Vec3(0, 0, s), c + Vec3(0, 0, s * .06f), d + Vec3(0, 0, s * .06f), d + rd * .42f + Vec3(0, 0, s * .06f),
                    c + rc * .42f + Vec3(0, 0, s * .06f), kFoot_ * (k & 1 ? 1.16f : 1.06f));
            }
            for (int j = 0; j < m; ++j) {                             // tiles, laid in a herringbone: two tones, a rib each third
                const float z0 = kBridgeZ - wide + 2 * wide * (float)j / m, z1 = z0 + 2 * wide / m;
                facing(q.of(NySkin::Plaster), in, at(k, z0), at(k + 1, z0), at(k + 1, z1), at(k, z1), kTile * ((k + j) & 1 ? .92f : 1.0f));
            }
        }
        for (float z : { kBridgeZ - 4.5f, kBridgeZ + 4.5f }) {
            const Vec3 c(mid, spring + rise - 1.5f, z);
            rod(q.of(NySkin::Ironwork), c, c + kUp * 1.5f, .03f, .03f, kIron, 5); lathe(q.of(NySkin::Ironwork), c, { { .45f, 0 }, { .30f, .22f },
                { .06f, .34f } }, kVerdigris, 10); ball(q.glow, c + kUp * .02f, Vec3(.2f, .16f, .2f), Vec3(1, .80f, .50f), 4, 8);
            if (z < kBridgeZ) roomLamp(out, c - kUp * .3f, kWarm, 150, 13);
        }
        mat(q.of(NySkin::Pavement), a, kBridgeZ - wide, b, kBridgeZ + wide, .022f, Vec3(.40f, .38f, .35f));
        if (i & 1) { bench(out, q, Vec3(b - .55f, .02f, kBridgeZ - 2), -HALF_PI, kPlank, kIron);
            place(out, NyUse::Seat, Vec3(b - .92f, .02f, kBridgeZ - 2), "Under the vaults", -HALF_PI); }
    }
    near_.into(out);
}
}

void bridge(const Here& h, NyDetail& out) {
    NyPart always;
    {
        Steel st{ always };
        truss(st);
        for (float x : kTowers) towerAt(st, out, x);
        st.lace.into(out);
    }
    {   // The last post of the truss stands ashore on two blocks of granite.
        const float x = kEnds[1], y = deckY(x) - 2.2f;
        for (float s : { -1.0f, 1.0f }) { const Vec3 c(x, .5f * y, kBridgeZ + s * (kTruss + .15f));
            box(always.of(NySkin::Stone), c, Vec3(1.7f, .5f * y, 1.15f), kFoot_); out.solid(c, Vec3(1.7f, .5f * y, 1.15f)); }
        const float x0 = kEnds[0], y0 = deckY(x0) - 2.2f;           // and at the other end in the water
        for (float s : { -1.0f, 1.0f }) { const Vec3 c(x0, .5f * (y0 - 13), kBridgeZ + s * (kTruss + .3f));
            box(always.of(NySkin::Stone), c, Vec3(2.0f, .5f * (y0 + 13), 1.35f), kFoot_); out.solid(c, Vec3(2.0f, .5f * (y0 + 13), 1.35f)); }
    }
    out.parts.push_back(std::move(always));
    vaults(h, out);
    bridgeRock(out);
}
}} // namespace pm::queenspart
