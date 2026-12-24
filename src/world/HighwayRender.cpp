// =============================================================================
//  HighwayRender.cpp - the elevated roads and the bridge, as triangles.
//
//  Built from the strips Highway.h measures the surface from, so what is drawn
//  and what is driven on are the same numbers.
// =============================================================================
#include "NewYorkRender.h"
#include "Roads.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace pm {
using namespace nymesh;
namespace {
const Vec3 kConcrete(.46f, .45f, .42f), kSoffit(.33f, .33f, .32f), kGreen(.16f, .24f, .22f);
const Vec3 kWhite(.78f, .77f, .72f), kYellow(.72f, .60f, .22f);
const Vec3 kPaint(200.0f, 200.0f, 200.0f);         // see roadWear in pbr.hlsli
constexpr float kLift = 0.022f;                    // over the ground at the foot of a ramp

using Chunk = NewYorkRender::Chunk;

// Pieces of ground 160 m across, each its own chunk.
struct Pieces {
    std::map<std::pair<int, int>, Chunk> at;
    Chunk& of(const Vec3& p) { return at[{ (int)std::floor(p.x / 160.0f), (int)std::floor(p.z / 160.0f) }]; }
    void into(std::vector<Chunk>& out) {
        for (auto& c : at) { c.second.bound(); out.push_back(std::move(c.second)); }
    }
};

SimpleMeshData& skin(Chunk& c, NySkin s) { return c.data[(int)s]; }

// A quad that faces `out`, whichever way round its corners were named: a road has
// two mirrored sides and one of them always is.
void facing(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    if (dot(cross(b - a, d - a), out) >= 0.0f) quad(m, a, b, c, d, col);
    else quad(m, d, c, b, a, col);
}

// Road surface: the vertex colour says where on the road a point is.
void roadQuad(SimpleMeshData& m, const Vec3& l0, const Vec3& r0, const Vec3& r1, const Vec3& l1,
              float left, float right, float lane) {
    quad(m, l1, r1, r0, l0, Vec3());
    SimpleVertex* v = &m.verts[m.verts.size() - 4];
    v[0].col = v[3].col = Vec3(left, lane, 100.0f);
    v[1].col = v[2].col = Vec3(right, lane, 100.0f);
    for (int i = 0; i < 4; ++i) { v[i].uv[0] = v[i].pos.x; v[i].uv[1] = v[i].pos.z; }
}
}

void bakeHighways(const Decks& decks, const RoadNet& net, std::vector<Chunk>& out) {
    Pieces pieces;
    const Vec3 up(0, 1, 0);
    for (const Decks::Strip& s : decks.strips()) {
        const RoadLink& L = net.link(s.link);
        const bool ramp = L.cls == RoadClass::Ramp;
        const float lift = ramp ? kLift - 0.008f : kLift;
        for (size_t i = 0; i + 1 < s.p.size(); ++i) {
            Chunk& c = pieces.of(s.p[i]);
            const Vec3 y(0, lift, 0);
            const Vec3 l0 = s.p[i] - s.right[i] * s.l[i] + y, r0 = s.p[i] + s.right[i] * s.r[i] + y;
            const Vec3 l1 = s.p[i + 1] - s.right[i + 1] * s.l[i + 1] + y, r1 = s.p[i + 1] + s.right[i + 1] * s.r[i + 1] + y;
            roadQuad(skin(c, NySkin::Asphalt), l0, r0, r1, l1, -s.l[i], s.r[i], L.laneWidth);
            const float high = std::min(s.p[i].y, s.p[i + 1].y);
            if (std::max(s.p[i].y, s.p[i + 1].y) > 0.05f) {
                // Low down it is an embankment with walls; higher, a deck on girders.
                const bool bank = high < 3.6f;
                auto low = [&](const Vec3& p) { return Vec3(p.x, bank ? -0.1f : p.y - Decks::kThick, p.z); };
                SimpleMeshData& conc = skin(c, NySkin::Plaster);
                facing(conc, s.right[i], low(r0), low(r1), r1, r0, kConcrete);
                facing(conc, -s.right[i], low(l1), low(l0), l0, l1, kConcrete);
                if (!bank) {
                    facing(conc, -up, low(l1), low(r1), low(r0), low(l0), kSoffit);
                    // Plate girders under it, painted the green such things are painted.
                    const int n = ramp ? 2 : 5;
                    for (int g = 0; g < n; ++g) {
                        const float t = ((float)g + 0.5f) / (float)n;
                        const Vec3 a = lerp(low(l0), low(r0), t) - up * 0.35f, b = lerp(low(l1), low(r1), t) - up * 0.35f;
                        const Vec3 side = s.right[i] * 0.14f, tall = up * 0.36f;
                        SimpleMeshData& st = skin(c, NySkin::Metal);
                        facing(st, side, a + side - tall, b + side - tall, b + side + tall, a + side + tall, kGreen);
                        facing(st, -side, b - side - tall, a - side - tall, a - side + tall, b - side + tall, kGreen);
                        facing(st, -up, b - side - tall, b + side - tall, a + side - tall, a - side - tall, kGreen * 0.7f);
                    }
                }
            }
            auto parapet = [&](const Vec3& a, const Vec3& b, const Vec3& in) {
                SimpleMeshData& conc = skin(c, NySkin::Plaster);
                const Vec3 h = up * (Decks::kRailHigh - 0.25f), w = in * 0.26f, foot = in * 0.36f;
                facing(conc, in, b + foot, a + foot, a + w + h, b + w + h, kConcrete);
                facing(conc, -in, a, b, b + h, a + h, kConcrete * 0.92f);
                facing(conc, up, a + h, b + h, b + h + w, a + h + w, kConcrete);
                // A steel tube on posts along the top.
                SimpleMeshData& st = skin(c, NySkin::Metal);
                const Vec3 t = h + in * 0.13f + up * 0.23f;
                beam(st, a + t, b + t, 0.055f, Vec3(.30f, .32f, .32f));
                beam(st, a + h + in * 0.13f, a + t, 0.04f, Vec3(.30f, .32f, .32f));
            };
            if (s.railL[i]) parapet(l0, l1, s.right[i]);
            if (s.railR[i]) parapet(r0, r1, -s.right[i]);
            const float along = (float)i;
            auto line = [&](float o0, float o1, float half, const Vec3& col, float from = 0.0f, float to = 1.0f) {
                const Vec3 a = lerp(s.p[i] + s.right[i] * o0, s.p[i + 1] + s.right[i + 1] * o1, from) + up * (lift + 0.013f);
                const Vec3 b = lerp(s.p[i] + s.right[i] * o0, s.p[i + 1] + s.right[i + 1] * o1, to) + up * (lift + 0.013f);
                facing(c.paint, up, a - s.right[i] * half, a + s.right[i] * half, b + s.right[i + 1] * half, b - s.right[i + 1] * half, col + kPaint);
            };
            if (s.median) {
                SimpleMeshData& conc = skin(c, NySkin::Plaster);
                const Vec3 m0 = s.p[i] + y, m1 = s.p[i + 1] + y, h = up * 0.85f;
                const Vec3 f0 = s.right[i] * 0.32f, f1 = s.right[i + 1] * 0.32f, t0 = f0 * 0.38f, t1 = f1 * 0.38f;
                facing(conc, f0, m0 + f0, m1 + f1, m1 + t1 + h, m0 + t0 + h, kConcrete);
                facing(conc, -f0, m1 - f1, m0 - f0, m0 - t0 + h, m1 - t1 + h, kConcrete);
                facing(conc, up, m0 - t0 + h, m0 + t0 + h, m1 + t1 + h, m1 - t1 + h, kConcrete);
                for (float e : { -1.0f, 1.0f })
                    line(e * (0.5f * L.median - 0.12f), e * (0.5f * L.median - 0.12f), 0.065f, kYellow);
            }
            for (int d = 0; d < 2; ++d) {
                const float sign = d ? -1.0f : 1.0f;
                for (int k = 0; k + 1 < L.lanes[d]; ++k)
                    if (((int)along & 1) == 0) {
                        const float o = sign * (L.laneOffset(d, k) + 0.5f * L.laneWidth);
                        line(o, o, 0.065f, kWhite, 0.1f, 0.75f);
                    }
            }
            if (!s.median) {
                if (s.railL[i] || ramp) line(-s.l[i] + 0.5f, -s.l[i + 1] + 0.5f, 0.065f, s.railL[i] ? kYellow : kWhite);
            }
            if (s.railR[i] || ramp) line(s.r[i] - 0.5f, s.r[i + 1] - 0.5f, 0.065f, kWhite);
            else if (s.median) line(s.r[i] - 0.5f, s.r[i + 1] - 0.5f, 0.065f, kWhite, 0.2f, 0.6f);
            if (s.median && s.railL[i]) line(-s.l[i] + 0.5f, -s.l[i + 1] + 0.5f, 0.065f, kWhite);
        }
    }
    // Lamp masts on the median, one arm over each side. NewYork::build puts the
    // lights at the same places.
    for (const Decks::Strip& s : decks.strips()) {
        if (!s.median) continue;
        for (size_t i = 4; i + 1 < s.p.size(); i += 7) {
            if (s.p[i].y <= 1.0f) continue;
            Chunk& c = pieces.of(s.p[i]);
            SimpleMeshData& st = skin(c, NySkin::Metal);
            const Vec3 grey(.34f, .35f, .35f), top = s.p[i] + up * 9.0f;
            beam(st, s.p[i] + up * 0.8f, top, 0.10f, grey);
            for (float e : { -1.0f, 1.0f }) {
                const Vec3 tip = top + s.right[i] * (e * 3.0f) + up * 0.45f;
                beam(st, top, tip, 0.055f, grey);
                box(st, tip + s.right[i] * (e * 0.3f), Vec3(0.34f, 0.07f, 0.34f), grey);
                box(c.glow, tip + s.right[i] * (e * 0.3f) - up * 0.08f, Vec3(0.26f, 0.03f, 0.26f), Vec3(1.0f, .74f, .44f));
            }
        }
    }
    for (const Decks::Bent& b : decks.bents()) {
        Chunk& c = pieces.of(b.top);
        SimpleMeshData& conc = skin(c, NySkin::Plaster);
        const Vec3 along(-b.right.z, 0, b.right.x);
        for (int k = b.half > 0 ? -1 : 0; k <= 1; k += 2) {
            const Vec3 at = b.top + b.right * (b.half * (float)k);
            const float w = b.half > 0 ? 0.50f : 0.62f;
            beam(conc, Vec3(at.x, b.foot, at.z), Vec3(at.x, b.top.y - 0.6f, at.z), w, kConcrete * 0.92f);
            box(conc, Vec3(at.x, b.foot + 0.3f, at.z), Vec3(w + 0.25f, 0.3f, w + 0.25f), kConcrete * 0.85f);
            if (b.half <= 0) break;
        }
        const Vec3 ends = b.right * (std::max(b.half, 0.9f) + 1.2f), mid = b.top - up * 1.05f;
        beam(conc, mid - ends, mid + ends, 0.42f, kConcrete * 0.88f);
        (void)along;
    }
    for (const Decks::Disc& d : decks.discs()) {
        // The rock: a flat top, a wall round it and boulders at the waterline.
        Chunk c;
        const int n = 56;
        auto rim = [&](int i, float r, float yy) {
            const float a = TWO_PI * (float)(i % n) / (float)n;
            return Vec3(d.c.x + std::sin(a) * r, yy, d.c.z + std::cos(a) * r);
        };
        for (int i = 0; i < n; ++i) {
            quad(skin(c, NySkin::Grass), rim(i, d.r, d.c.y - 0.01f), rim(i + 1, d.r, d.c.y - 0.01f),
                 rim(i + 1, 0.05f, d.c.y - 0.01f),
                 rim(i, 0.05f, d.c.y - 0.01f), Vec3(1, 1, 1));
            const float o0 = d.r + 5.0f + 3.0f * std::sin((float)(i % n) * 1.7f), o1 = d.r + 5.0f + 3.0f * std::sin((float)((i + 1) % n) * 1.7f);
            quad(skin(c, NySkin::Stone), rim(i, o0, -14.0f), rim(i + 1, o1, -14.0f), rim(i + 1, d.r, d.c.y), rim(i, d.r, d.c.y),
                 Vec3(.36f, .34f, .31f) * (0.85f + 0.15f * (float)(i & 1)));
        }
        c.bound();
        out.push_back(std::move(c));
    }
    pieces.into(out);
}

void bakeBridge(const NewYork& city, std::vector<Chunk>& out) {
    Chunk span;
    Chunk skyline;
    for (const NyBox& b : city.landmarks()) {
        if (!b.drawn) continue;
        Chunk& c = b.center.x > 1700.0f ? skyline : span;
        box(skin(c, b.skin), b.center, b.half, b.tint);
    }
    // The cables: a parabola between the towers, straight to the anchorages.
    const Vec3 steel(.24f, .33f, .37f);
    const float top = 63.0f, x0 = ny::kTowerX0, x1 = ny::kTowerX1, mid = 0.5f * (x0 + x1);
    SimpleMeshData& m = skin(span, NySkin::Metal);
    auto deckY = [&](float x) {
        DeckHit h;
        return city.decks().below(x, ny::kCrossZ + 4.0f, 60.0f, h) ? h.y : 0.0f;
    };
    const float sag = deckY(mid) + 3.0f;
    for (int s : { -1, 1 }) {
        const float z = ny::kCrossZ + (float)s * 10.2f;
        auto cable = [&](float x) {
            if (x < x0) return lerpf(14.5f, top, (x - 784.0f) / (x0 - 784.0f));
            if (x > x1) return lerpf(top, 11.5f, (x - x1) / (1408.0f - x1));
            const float t = (x - mid) / (x1 - mid);
            return sag + (top - sag) * t * t;
        };
        for (float x = 784.0f; x < 1408.0f; x += 8.0f) {
            const float nx = std::min(x + 8.0f, 1408.0f);
            beam(m, Vec3(x, cable(x), z), Vec3(nx, cable(nx), z), 0.22f, steel);
            const float d = deckY(nx);
            if (cable(nx) > d + 1.0f && nx < 1400.0f) beam(m, Vec3(nx, d - 0.6f, z), Vec3(nx, cable(nx), z), 0.045f, steel * 0.8f);
        }
        // A stiffening truss along each side of the deck, below the parapet.
        for (float x = 790.0f; x < 1392.0f; x += 8.0f) {
            const float a = deckY(x) - 1.0f, b = deckY(x + 8.0f) - 1.0f;
            beam(m, Vec3(x, a - 2.6f, z - s * 0.5f), Vec3(x + 8, b - 2.6f, z - s * 0.5f), 0.16f, steel);
            beam(m, Vec3(x, a, z - s * 0.5f), Vec3(x + 4, 0.5f * (a + b) - 2.6f, z - s * 0.5f), 0.10f, steel);
            beam(m, Vec3(x + 4, 0.5f * (a + b) - 2.6f, z - s * 0.5f), Vec3(x + 8, b, z - s * 0.5f), 0.10f, steel);
        }
    }
    span.bound();
    skyline.bound();
    out.push_back(std::move(span));
    out.push_back(std::move(skyline));
}

} // namespace pm
