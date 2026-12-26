#include "NyLawns.h"
#include "NySeasons.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>

namespace pm {
namespace {

constexpr float kRise = 0.45f;               // and on a hill, where a tile is no level place, than this
constexpr float kLevel = 0.12f;              // sheets nearer in height than this are one lawn
constexpr float kOver = 0.0015f, kTop = 0.30f, kUnder = 0.35f;      // what lies on a lawn, and what lies beside it
constexpr float kLift = 0.006f;              // the ground is drawn so much over the sheet
constexpr float kUnit = 1.0f / 300.0f;       // of Raw::up and out, from Raw::y
constexpr int8_t kNone = -128;
constexpr float kNowhere = -1e9f;

int floorDiv(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }
float smooth(float a, float b, float x) { return smoothstep01((x - a) / (b - a)); }
int16_t s16(float v) { return (int16_t)std::lround(clampf(v, -1.0f, 1.0f) * 32767.0f); }
uint8_t u8(float v) { return (uint8_t)(saturate(v) * 255.0f + 0.5f); }
// Rounded up a little rather than down: the ground must not sink under its sheet.
int8_t units(float y) { return (int8_t)clampf(std::ceil(y / kUnit - 0.2f), -127.0f, 127.0f); }

// Gradient noise, the same shape as the park's (Terrain.cpp) with its directions in a table.
struct Dirs { std::array<float, 512> d; Dirs() { for (int i = 0; i < 256; ++i) { d[(size_t)i * 2] = std::cos(TWO_PI * (float)i / 256.0f); d[(size_t)i * 2 + 1] = std::sin(TWO_PI * (float)i / 256.0f); } } };
const Dirs kDirs;
uint32_t hash2(int x, int y, int s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    h *= 2246822519u;
    return h ^ (h >> 13);
}
float grad(float x, float y, int seed) {
    const int xi = (int)std::floor(x), yi = (int)std::floor(y);
    const float fx = x - (float)xi, fy = y - (float)yi, u = smootherstep01(fx), v = smootherstep01(fy);
    auto g = [&](int i, int j) { const float* d = &kDirs.d[(size_t)((hash2(xi + i, yi + j, seed) >> 7) & 255) * 2]; return d[0] * (fx - (float)i) + d[1] * (fy - (float)j); };
    return lerpf(lerpf(g(0, 0), g(1, 0), u), lerpf(g(0, 1), g(1, 1), u), v) * 1.4f;
}
float fbm(float x, float y, int oct, int seed) {
    float s = 0.0f, a = 1.0f, n = 0.0f;
    for (int i = 0; i < oct; ++i) { s += a * grad(x, y, seed + i * 19); n += a; x *= 2.03f; y *= 2.03f; a *= 0.5f; }
    return s / n;
}

// The bits of one tile a triangle covers, a row at a time. True when it has any.
bool cover(const Vec3* p, float x0, float z0, uint32_t* row, bool& full) {
    constexpr float S = NyLawns::kTile / 32.0f;
    bool some = false;
    full = true;
    for (int j = 0; j < 32; ++j) {
        const float z = z0 + ((float)j + 0.5f) * S;
        float a = 1e9f, b = -1e9f;
        for (int k = 0; k < 3; ++k) {
            const Vec3 &u = p[k], &v = p[(k + 1) % 3];
            if ((u.z <= z) == (v.z <= z)) continue;
            const float x = u.x + (v.x - u.x) * (z - u.z) / (v.z - u.z);
            a = std::min(a, x); b = std::max(b, x);
        }
        row[j] = 0;
        if (b >= a) {
            const int i0 = std::max(0, (int)std::ceil((a - x0) / S - 0.501f)), i1 = std::min(31, (int)std::floor((b - x0) / S - 0.499f));
            if (i0 <= i1) row[j] = (i1 - i0 == 31 ? ~0u : ((1u << (i1 - i0 + 1)) - 1u) << i0);
        }
        some |= row[j] != 0;
        full &= row[j] == ~0u;
    }
    return some;
}

struct Tri { Vec3 p[3]; };

// The plane of one, asked how high it is somewhere.
struct Slope {
    Vec3 o;
    float gx = 0.0f, gz = 0.0f;
    explicit Slope(const Tri& t) : o((t.p[0] + t.p[1] + t.p[2]) * (1.0f / 3.0f)) {
        const Vec3 n = cross(t.p[1] - t.p[0], t.p[2] - t.p[0]);
        if (std::fabs(n.y) > 1e-9f) { gx = -n.x / n.y; gz = -n.z / n.y; }
    }
    float at(float x, float z) const { return o.y + (x - o.x) * gx + (z - o.z) * gz; }
    float over(float half) const { return (std::fabs(gx) + std::fabs(gz)) * half; }      // how much it rises from the middle of a square to its corner
};

} // namespace

void NyLawns::clear() { m_times.clear(); m_blocks.clear(); m_raw.clear(); m_trees.clear(); m_area = 0.0; }

size_t NyLawns::bytes() const {
    size_t t = 0;
    for (const auto& k : m_trees) t += k.second.capacity() * sizeof(Tree);
    return m_blocks.size() * (sizeof(Patch) + 32) + m_raw.capacity() * sizeof(Raw) + t;
}

const NyLawns::Cell* NyLawns::cellAt(int tx, int tz) const {
    const int bx = floorDiv(tx, kTiles), bz = floorDiv(tz, kTiles);
    const auto q = m_blocks.find(key(bx, bz));
    return q == m_blocks.end() ? nullptr : &q->second.t[(tz - bz * kTiles) * kTiles + (tx - bx * kTiles)];
}

NyLawns::Raw& NyLawns::rawAt(Cell& c) {
    if (c.raw >= 0) return m_raw[(size_t)c.raw];
    c.raw = (int32_t)m_raw.size();
    m_raw.emplace_back();
    Raw& r = m_raw.back();
    std::fill(std::begin(r.out), std::end(r.out), kNone);
    const bool whole = c.y > -1e8f;
    if (whole) for (uint32_t& b : r.lawn) b = ~0u;
    std::fill(std::begin(r.up), std::end(r.up), whole ? (int8_t)0 : kNone);
    r.y = c.y;
    return r;
}

void NyLawns::build(const NewYork& city, const NyDetail& d, const std::vector<NyGreenery::Sheet>& sheets, const NyRect& except) {
    const auto t0 = std::chrono::steady_clock::now();
    clear();
    auto mark = [&](const char* what) {
        char s[64];
        std::snprintf(s, sizeof s, "%s%s at %.2f", m_times.empty() ? "" : ", ", what, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
        m_times += s;
    };
    auto cellMade = [&](int tx, int tz) -> Cell& {
        const int bx = floorDiv(tx, kTiles), bz = floorDiv(tz, kTiles);
        return m_blocks[key(bx, bz)].t[(tz - bz * kTiles) * kTiles + (tx - bx * kTiles)];
    };
    auto tilesOf = [&](const Vec3* p, int n, int (&o)[4]) {
        float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
        for (int i = 0; i < n; ++i) { x0 = std::min(x0, p[i].x); x1 = std::max(x1, p[i].x); z0 = std::min(z0, p[i].z); z1 = std::max(z1, p[i].z); }
        o[0] = (int)std::floor(x0 / kTile); o[1] = (int)std::floor(x1 / kTile); o[2] = (int)std::floor(z0 / kTile); o[3] = (int)std::floor(z1 / kTile);
    };
    auto rectTris = [](float x0, float z0, float x1, float z1, float y, Tri (&t)[2]) {
        const Vec3 a(x0, y, z0), b(x1, y, z0), c(x1, y, z1), e(x0, y, z1);
        t[0] = { { a, b, c } }; t[1] = { { a, c, e } };
    };

    // ---- the lawns, the largest first: what differs from it in height is another storey. But a hill
    // comes before them all: the flat lawn it was heaped on goes on underneath it.
    std::vector<Tri> lawns, hills;
    lawns.reserve(sheets.size() + 512);
    auto skip = [&](const Vec3& c) { return c.x > except.x0 && c.x < except.x1 && c.z > except.z0 && c.z < except.z1; };
    for (const NyGreenery::Sheet& s : sheets)
        if (!skip((s.p[0] + s.p[1] + s.p[2]) * (1.0f / 3.0f))) (s.hill ? hills : lawns).push_back({ { s.p[0], s.p[1], s.p[2] } });
    const std::vector<const NyBlock*> blocks = city.allBlocks();
    for (const NyBlock* b : blocks)
        for (const NyBox& x : b->boxes) {
            if (x.skin != NySkin::Grass || !x.drawn || x.round || x.half.y > 0.3f || skip(x.center)) continue;
            Tri t[2];
            rectTris(x.center.x - x.half.x, x.center.z - x.half.z, x.center.x + x.half.x, x.center.z + x.half.z, x.center.y + x.half.y, t);
            lawns.push_back(t[0]); lawns.push_back(t[1]);
        }
    auto size2 = [](const Tri& t) { return lengthSq(cross(t.p[1] - t.p[0], t.p[2] - t.p[0])); };
    std::stable_sort(lawns.begin(), lawns.end(), [&](const Tri& a, const Tri& b) { return size2(a) > size2(b); });
    lawns.insert(lawns.begin(), hills.begin(), hills.end());
    uint32_t row[32];
    std::vector<uint8_t> tilted;                                         // of m_raw: a hill has been here
    for (const Tri& t : lawns) {
        const Slope plane(t);
        const float lowest = std::min({ t.p[0].y, t.p[1].y, t.p[2].y }), highest = std::max({ t.p[0].y, t.p[1].y, t.p[2].y });
        const bool level = plane.over(1.0f) < 0.015f;                    // else its height is kept by the quarter metre
        int o[4];
        tilesOf(t.p, 3, o);
        for (int tz = o[2]; tz <= o[3]; ++tz) for (int tx = o[0]; tx <= o[1]; ++tx) {
            bool full;
            if (!cover(t.p, (float)tx * kTile, (float)tz * kTile, row, full)) continue;
            Cell& c = cellMade(tx, tz);
            const float y = clampf(plane.at(((float)tx + 0.5f) * kTile, ((float)tz + 0.5f) * kTile), lowest, highest) + (level ? plane.over(0.5f * kTile) : 0.0f);
            if (c.raw < 0 && level) {
                const bool whole = c.y > -1e8f;
                if (full && !whole) { c.y = y; continue; }
                if (whole && std::fabs(c.y - y) > kLevel) continue;
                if (whole && (full || y <= c.y)) { c.y = std::max(c.y, y); continue; }
            }
            Raw& r = rawAt(c);
            if (r.y < -1e8f) r.y = y;
            tilted.resize(m_raw.size(), 0);
            if (!level) tilted[(size_t)c.raw] = 1;
            if (std::fabs(r.y - y) > (tilted[(size_t)c.raw] ? kRise : kLevel)) continue;
            for (int j = 0; j < kFine; ++j) {
                r.lawn[j] |= row[j];
                if (row[j]) for (int i = 0; i < kPer; ++i) if (row[j] >> (i * 4) & 15u) {
                    int8_t& u = r.up[(j / 4) * kPer + i];
                    u = std::max(u, units((level ? y : plane.at(((float)tx + ((float)i + 0.5f) / kPer) * kTile, ((float)tz + ((float)(j / 4) + 0.5f) / kPer) * kTile) + plane.over(0.125f)) - r.y));
                }
            }
        }
    }
    // Two triangles make a whole tile between them more often than not.
    std::vector<Raw> kept;
    std::vector<std::pair<int, int>> beside;
    for (auto& b : m_blocks) {
        const int bx = (int)(uint32_t)(b.first >> 32), bz = (int)(uint32_t)b.first;
        for (int k = 0; k < kTiles * kTiles; ++k) {
            Cell& c = b.second.t[k];
            if (c.raw >= 0) {
                Raw& r = m_raw[(size_t)c.raw];
                bool all = true;
                for (uint32_t w : r.lawn) { all &= w == ~0u; for (uint32_t v = w; v; v &= v - 1) m_area += sq(kTile / (float)kFine); }
                for (int8_t u : r.up) all &= u == r.up[0];
                if (all) { c.y = r.y + (float)r.up[0] * kUnit; c.raw = -1; }
                else { c.raw = (int32_t)kept.size(); kept.push_back(r); }
            } else if (c.y > -1e8f) m_area += kTile * kTile;
            if (c.raw >= 0 || c.y > -1e8f)
                for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) if (i || j) beside.push_back({ bx * kTiles + k % kTiles + i, bz * kTiles + k / kTiles + j });
        }
    }
    m_raw.swap(kept);
    // The grass leans out over what is beside it, so the tiles there have to know their heights too.
    std::sort(beside.begin(), beside.end());
    beside.erase(std::unique(beside.begin(), beside.end()), beside.end());
    std::vector<std::pair<int, int>> empty;
    for (const auto& q : beside) { const Cell* c = cellAt(q.first, q.second); if (!c || (c->raw < 0 && c->y < -1e8f)) empty.push_back(q); }
    std::vector<float> level(empty.size());
    for (size_t e = 0; e < empty.size(); ++e) {
        float y = -1e9f;
        for (int j = -1; j <= 1 && y < -1e8f; ++j) for (int i = -1; i <= 1; ++i) {
            const Cell* c = cellAt(empty[e].first + i, empty[e].second + j);
            if (c && (c->raw >= 0 || c->y > -1e8f)) { y = c->raw >= 0 ? m_raw[(size_t)c->raw].y : c->y; break; }
        }
        level[e] = y;
    }
    for (size_t e = 0; e < empty.size(); ++e) rawAt(cellMade(empty[e].first, empty[e].second)).y = level[e];
    if (m_blocks.empty()) return;

    mark("lawns");

    // ---- everything else near them
    int X0 = 1 << 30, X1 = -(1 << 30), Z0 = 1 << 30, Z1 = -(1 << 30);
    for (const auto& b : m_blocks) {
        const int bx = (int)(uint32_t)(b.first >> 32), bz = (int)(uint32_t)b.first;
        X0 = std::min(X0, bx * kTiles); X1 = std::max(X1, bx * kTiles + kTiles - 1); Z0 = std::min(Z0, bz * kTiles); Z1 = std::max(Z1, bz * kTiles + kTiles - 1);
    }
    const int W = X1 - X0 + 1, H = Z1 - Z0 + 1;
    std::vector<float> at((size_t)W * (size_t)H, -1e9f);
    for (const auto& b : m_blocks) {
        const int bx = (int)(uint32_t)(b.first >> 32), bz = (int)(uint32_t)b.first;
        for (int k = 0; k < kTiles * kTiles; ++k) {
            const Cell& c = b.second.t[k];
            at[(size_t)(bz * kTiles + k / kTiles - Z0) * W + (size_t)(bx * kTiles + k % kTiles - X0)] = c.raw >= 0 ? m_raw[(size_t)c.raw].y : c.y;
        }
    }
    std::vector<std::vector<Tri>> about(d.parts.size());
    std::atomic<size_t> next(0);
    auto work = [&] {
        for (size_t i; (i = next.fetch_add(1)) < d.parts.size();)
            for (int s = 0; s < (int)NySkin::Count; ++s) {
                if (s == (int)NySkin::Grass) continue;
                const SimpleMeshData& m = d.parts[i].skin[s];
                for (size_t k = 0; k + 2 < m.idx.size(); k += 3) {
                    const Vec3 &a = m.verts[m.idx[k]].pos, &b = m.verts[m.idx[k + 1]].pos, &c = m.verts[m.idx[k + 2]].pos;
                    const float lo = std::min({ a.y, b.y, c.y }), hi = std::max({ a.y, b.y, c.y });
                    if (lo > 14.5f || hi < -1.0f) continue;
                    const int x0 = std::max(0, (int)std::floor(std::min({ a.x, b.x, c.x }) / kTile) - X0), x1 = std::min(W - 1, (int)std::floor(std::max({ a.x, b.x, c.x }) / kTile) - X0);
                    const int z0 = std::max(0, (int)std::floor(std::min({ a.z, b.z, c.z }) / kTile) - Z0), z1 = std::min(H - 1, (int)std::floor(std::max({ a.z, b.z, c.z }) / kTile) - Z0);
                    bool hit = false;
                    for (int z = z0; z <= z1 && !hit; ++z) for (int x = x0; x <= x1; ++x) {
                        const float y = at[(size_t)z * W + (size_t)x];
                        if (y > -1e8f && lo < y + kTop && hi > y - kUnder) { hit = true; break; }
                    }
                    if (hit) about[i].push_back({ { a, b, c } });
                }
            }
    };
    {
        std::vector<std::thread> pool;
        for (int i = 1; i < std::max(2, std::min((int)std::thread::hardware_concurrency(), 8)); ++i) pool.emplace_back(work);
        work();
        for (std::thread& t : pool) t.join();
    }
    mark("looked");
    auto found = [&](int tx, int tz) -> Cell* {
        if (tx < X0 || tx > X1 || tz < Z0 || tz > Z1 || at[(size_t)(tz - Z0) * W + (size_t)(tx - X0)] < -1e8f) return nullptr;
        return const_cast<Cell*>(cellAt(tx, tz));
    };
    auto levelOf = [&](const Cell& c) { return c.raw >= 0 ? m_raw[(size_t)c.raw].y : c.y; };
    // Something flat: over the lawn it takes the lawn's place, beside it it says how high the pavement is.
    auto lies = [&](const Tri& t) {
        const Slope plane(t);
        const float lowest = std::min({ t.p[0].y, t.p[1].y, t.p[2].y }), highest = std::max({ t.p[0].y, t.p[1].y, t.p[2].y });
        int o[4];
        tilesOf(t.p, 3, o);
        for (int tz = std::max(o[2], Z0); tz <= std::min(o[3], Z1); ++tz) for (int tx = std::max(o[0], X0); tx <= std::min(o[1], X1); ++tx) {
            Cell* c = found(tx, tz);
            if (!c) continue;
            const float y = clampf(plane.at(((float)tx + 0.5f) * kTile, ((float)tz + 0.5f) * kTile), lowest, highest), up = y - levelOf(*c);
            if (up > kTop || up < -kUnder || (up <= kOver && c->raw < 0)) continue;
            bool full;
            if (!cover(t.p, (float)tx * kTile, (float)tz * kTile, row, full)) continue;
            Raw& r = rawAt(*c);
            for (int j = 0; j < kFine; ++j) {
                if (!row[j]) continue;
                if (up > kOver) r.lawn[j] &= ~row[j];
                for (int i = 0; i < kPer; ++i) if (row[j] >> (i * 4) & 15u) { int8_t& u = r.out[(j / 4) * kPer + i]; u = std::max(u, units(y - r.y)); }
            }
        }
    };
    // Something upright: the line its foot makes.
    auto stands = [&](const Vec3& a, const Vec3& b) {
        const float len = lengthXZ(b - a), S = kTile / (float)kCoarse;
        const int n = std::max(1, (int)std::ceil(len / (S * 0.7f)));
        for (int i = 0; i <= n; ++i) {
            const Vec3 p = a + (b - a) * ((float)i / (float)n);
            const int cx = (int)std::floor(p.x / S), cz = (int)std::floor(p.z / S), tx = floorDiv(cx, kCoarse), tz = floorDiv(cz, kCoarse);
            Cell* c = found(tx, tz);
            if (c) rawAt(*c).hard[cz - tz * kCoarse] |= (uint16_t)(1u << (cx - tx * kCoarse));
        }
    };
    for (const std::vector<Tri>& list : about) for (const Tri& t : list) {
        const Vec3 n = cross(t.p[1] - t.p[0], t.p[2] - t.p[0]);
        const float l = length(n);
        if (l < 1e-7f) continue;
        const Vec3 mid = (t.p[0] + t.p[1] + t.p[2]) * (1.0f / 3.0f);
        if (std::fabs(n.y) > 0.95f * l) {
            // A line limed on a pitch is a hand wide and has grass under it.
            const float longest = std::sqrt(std::max({ lengthSq(t.p[1] - t.p[0]), lengthSq(t.p[2] - t.p[1]), lengthSq(t.p[0] - t.p[2]) }));
            const Cell* c = l < 0.30f * longest ? found((int)std::floor(mid.x / kTile), (int)std::floor(mid.z / kTile)) : nullptr;
            if (!c || mid.y > levelOf(*c) + 0.03f) lies(t);
            continue;
        }
        const Cell* c = found((int)std::floor(mid.x / kTile), (int)std::floor(mid.z / kTile));
        for (int k = 0; !c && k < 3; ++k) c = found((int)std::floor(t.p[k].x / kTile), (int)std::floor(t.p[k].z / kTile));
        if (!c) continue;
        const float y = levelOf(*c);
        for (float h : { y + 0.05f, y + 0.18f }) {
            Vec3 e[2];
            int k = 0;
            for (int i = 0; i < 3 && k < 2; ++i) {
                const Vec3 &a = t.p[i], &b = t.p[(i + 1) % 3];
                if ((a.y > h) != (b.y > h)) e[k++] = a + (b - a) * ((h - a.y) / (b.y - a.y));
            }
            if (k == 2) stands(e[0], e[1]);
        }
    }
    mark("things");
    for (const NyBlock* b : blocks) {
        for (const NyBox& x : b->boxes) {
            if (!x.drawn || x.skin == NySkin::Grass || skip(x.center)) continue;
            const float x0 = x.center.x - x.half.x, x1 = x.center.x + x.half.x, z0 = x.center.z - x.half.z, z1 = x.center.z + x.half.z, top = x.center.y + x.half.y, low = x.center.y - x.half.y;
            if (low > 14.0f || top < -0.5f) continue;
            Tri t[2];
            rectTris(x0, z0, x1, z1, top, t);
            if (x.half.y < 0.16f) { lies(t[0]); lies(t[1]); continue; }
            const Cell* c = found((int)std::floor(x.center.x / kTile), (int)std::floor(x.center.z / kTile));
            if (!c) c = found((int)std::floor(x0 / kTile), (int)std::floor(z0 / kTile));
            if (!c) c = found((int)std::floor(x1 / kTile), (int)std::floor(z1 / kTile));
            if (!c || low > levelOf(*c) + 0.2f) continue;
            if (!x.fence && x.half.x > 0.3f && x.half.z > 0.3f) {      // a house: nothing grows in it, nothing creeps up it
                const float y = levelOf(*c) + kTop * 0.9f;
                for (Tri& q : t) { for (Vec3& v : q.p) v.y = y; lies(q); }
            }
            stands(Vec3(x0, 0, z0), Vec3(x1, 0, z0)); stands(Vec3(x1, 0, z0), Vec3(x1, 0, z1)); stands(Vec3(x1, 0, z1), Vec3(x0, 0, z1)); stands(Vec3(x0, 0, z1), Vec3(x0, 0, z0));
        }
        if (b->zone == NyZone::Shore) continue;                         // the pavement of the block, where nothing covers it
        for (int tz = std::max(Z0, (int)std::floor(b->pz0 / kTile)); tz <= std::min(Z1, (int)std::floor(b->pz1 / kTile)); ++tz)
            for (int tx = std::max(X0, (int)std::floor(b->px0 / kTile)); tx <= std::min(X1, (int)std::floor(b->px1 / kTile)); ++tx) {
                Cell* c = found(tx, tz);
                if (!c || c->raw < 0) continue;
                Raw& r = m_raw[(size_t)c->raw];
                for (int k = 0; k < kPer * kPer; ++k) {
                    const float x = ((float)tx + ((float)(k % kPer) + 0.5f) / kPer) * kTile, z = ((float)tz + ((float)(k / kPer) + 0.5f) / kPer) * kTile;
                    if (r.out[k] == kNone && x > b->px0 && x < b->px1 && z > b->pz0 && z < b->pz1) r.out[k] = units(0.012f - r.y);
                }
            }
    }

    mark("blocks");
    // ---- what turned out to be nothing: covered all over, with nothing green beside it
    auto bare = [&](int tx, int tz) {
        const Cell* c = found(tx, tz);
        if (!c) return true;
        if (c->raw < 0) return c->y < -1e8f;
        for (uint32_t w : m_raw[(size_t)c->raw].lawn) if (w) return false;
        return true;
    };
    std::vector<Raw> last;
    std::vector<uint64_t> gone;
    std::vector<std::pair<Cell*, bool>> fate;
    for (auto& b : m_blocks) {
        const int bx = (int)(uint32_t)(b.first >> 32), bz = (int)(uint32_t)b.first;
        bool any = false;
        for (int k = 0; k < kTiles * kTiles; ++k) {
            Cell& c = b.second.t[k];
            const int tx = bx * kTiles + k % kTiles, tz = bz * kTiles + k / kTiles;
            bool drop = c.raw >= 0;
            for (int j = -1; j <= 1 && drop; ++j) for (int i = -1; i <= 1 && drop; ++i) drop = bare(tx + i, tz + j);
            any = any || (!drop && (c.raw >= 0 || c.y > -1e8f));
            if (c.raw >= 0) fate.push_back({ &c, drop });
        }
        if (!any) gone.push_back(b.first);
    }
    for (const auto& f : fate) {                                          // only now, when nobody asks a neighbour any more
        if (f.second) { *f.first = Cell{}; continue; }
        last.push_back(m_raw[(size_t)f.first->raw]);
        f.first->raw = (int32_t)last.size() - 1;
    }
    m_raw.swap(last);
    m_raw.shrink_to_fit();
    for (uint64_t k : gone) m_blocks.erase(k);

    // ---- trees, for their shade and their leaves
    auto tree = [&](const NyTree& t) {
        const Tree q{ t.pos.x, t.pos.z, 0.021f * t.height, t.radius, seasonCrown(300, (uint32_t)t.seed).tint * Vec3(0.150f, 0.165f, 0.105f) };
        const float reach = q.crown * 3.6f + 1.0f;
        for (int bz = (int)std::floor((q.z - reach) / kBlock); bz <= (int)std::floor((q.z + reach) / kBlock); ++bz)
            for (int bx = (int)std::floor((q.x - reach) / kBlock); bx <= (int)std::floor((q.x + reach) / kBlock); ++bx)
                if (m_blocks.count(key(bx, bz))) m_trees[key(bx, bz)].push_back(q);
    };
    for (const NyBlock* b : blocks) for (const NyTree& t : b->trees) tree(t);
    for (const NyTree& t : d.trees) tree(t);
    m_sec = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count();
}

bool NyLawns::on(float x, float z, float* y) const {
    const int tx = (int)std::floor(x / kTile), tz = (int)std::floor(z / kTile);
    const Cell* c = cellAt(tx, tz);
    if (!c) return false;
    if (c->raw < 0) { if (y) *y = c->y; return c->y > -1e8f; }
    const Raw& r = m_raw[(size_t)c->raw];
    const int i = std::min(kFine - 1, (int)((x / kTile - (float)tx) * kFine)), j = std::min(kFine - 1, (int)((z / kTile - (float)tz) * kFine));
    if (!(r.lawn[j] >> i & 1u)) return false;
    if (y) *y = r.y + (float)r.up[(j / 4) * kPer + i / 4] * kUnit;
    return true;
}

// ================================= painting ==================================
namespace {
// Metres from the middle of every texel to the nearest mark: `n` marks across, `step` of
// them to a texel, `pad` before the first, no further than `reach` of them.
void toNearest(const std::vector<uint8_t>& m, uint8_t what, int n, int step, int pad, int reach, float metre, std::vector<float>& out) {
    constexpr int N = NyLawns::kCells;
    out.assign((size_t)N * N, (float)reach * metre);
    std::vector<int> up((size_t)n, reach * 2), col((size_t)n);
    std::vector<int> down((size_t)n * (size_t)N, reach * 2);
    {
        std::vector<int> d((size_t)n, reach * 2);
        int row = N - 1;
        for (int z = n - 1; z >= 0 && row >= 0; --z) {
            for (int x = 0; x < n; ++x) d[(size_t)x] = m[(size_t)z * n + x] == what ? 0 : d[(size_t)x] + 1;
            if (z == pad + row * step + step / 2) { std::copy(d.begin(), d.end(), down.begin() + (size_t)row * n); --row; }
        }
    }
    int row = 0;
    for (int z = 0; z < n && row < N; ++z) {
        for (int x = 0; x < n; ++x) up[(size_t)x] = m[(size_t)z * n + x] == what ? 0 : up[(size_t)x] + 1;
        if (z != pad + row * step + step / 2 - 1) continue;
        for (int x = 0; x < n; ++x) col[(size_t)x] = std::min(std::min(up[(size_t)x], down[(size_t)row * n + x]), reach * 2);
        for (int i = 0; i < N; ++i) {
            const int c = pad + i * step + step / 2;                       // the mark to the right of the middle
            float best = sq((float)reach);
            for (int x = std::max(0, c - reach); x < std::min(n, c + reach); ++x) {
                if (col[(size_t)x] >= reach) continue;
                const float a = (float)x + 0.5f - (float)c, b = (float)col[(size_t)x] + 0.5f, q = a * a + b * b;
                if (q < best) best = q;
            }
            out[(size_t)row * N + i] = std::sqrt(best) * metre;
        }
        ++row;
    }
}
}

void NyLawns::bake(int bx, int bz, Block& o) const {
    constexpr int N = kCells;
    o.bx = bx; o.bz = bz;
    o.c0.assign((size_t)N * N * 4, 0);
    o.c1.assign((size_t)N * N * 4, 0);
    o.leaf.assign((size_t)kLeafs * kLeafs * 4, 0);
    std::fill(std::begin(o.kind), std::end(o.kind), Kind::None);
    std::fill(std::begin(o.y), std::end(o.y), 0.0f);
    std::fill(std::begin(o.grass), std::end(o.grass), false);

    // ---- what it is made of, with a tile round it
    constexpr int T = kTiles + 2, F = T * kFine, C = T * kCoarse, P = T * kPer;
    std::vector<uint8_t> lawn((size_t)F * F, 0), hard((size_t)C * C, 0);
    std::vector<float> up((size_t)P * P, kNowhere), beyond((size_t)P * P, kNowhere);
    bool plain = true, stood = false, some = false;
    for (int j = 0; j < T; ++j) for (int i = 0; i < T; ++i) {
        const Cell* c = cellAt(bx * kTiles + i - 1, bz * kTiles + j - 1);
        if (!c || (c->raw < 0 && c->y < -1e8f)) { plain = false; continue; }
        if (c->raw < 0) {
            some = true;
            for (int z = 0; z < kFine; ++z) std::fill_n(lawn.begin() + (size_t)(j * kFine + z) * F + i * kFine, kFine, (uint8_t)1);
            for (int z = 0; z < kPer; ++z) std::fill_n(up.begin() + (size_t)(j * kPer + z) * P + i * kPer, kPer, c->y);
            continue;
        }
        const Raw& r = m_raw[(size_t)c->raw];
        for (int z = 0; z < kFine; ++z) for (int x = 0; x < kFine; ++x) {
            const uint8_t in = (uint8_t)(r.lawn[z] >> x & 1u);
            lawn[(size_t)(j * kFine + z) * F + i * kFine + x] = in;
            plain = plain && in; some = some || in;
        }
        for (int z = 0; z < kCoarse; ++z) for (int x = 0; x < kCoarse; ++x) if (r.hard[z] >> x & 1u) { hard[(size_t)(j * kCoarse + z) * C + i * kCoarse + x] = 1; stood = true; }
        for (int k = 0; k < kPer * kPer; ++k) {
            const size_t q = (size_t)(j * kPer + k / kPer) * P + (size_t)(i * kPer + k % kPer);
            if (r.up[k] != kNone) up[q] = r.y + (float)r.up[k] * kUnit;
            if (r.out[k] != kNone) beyond[q] = r.y + (float)r.out[k] * kUnit;
        }
    }
    if (!some) return;

    std::vector<float> in, away, prop;                            // to the nearest lawn, to the nearest of anything else, to what stands
    if (plain) { in.assign((size_t)N * N, 0.0f); away.assign((size_t)N * N, kPathRange); }
    else {
        const int reach = (int)(kPathRange / kTile * kFine);
        toNearest(lawn, 0, F, kFine / kPer, kFine, reach, kTile / kFine, away);
        toNearest(lawn, 1, F, kFine / kPer, kFine, reach, kTile / kFine, in);
    }
    if (stood) toNearest(hard, 1, C, kCoarse / kPer, kCoarse, kCoarse, kTile / kCoarse, prop);
    else prop.assign((size_t)N * N, kPropRange);

    const auto trees = m_trees.find(key(bx, bz));
    const float OX = (float)bx * kBlock, OZ = (float)bz * kBlock;
    // The slow noises are asked every half metre and drawn between.
    constexpr int G = N / 2 + 2;
    std::vector<float> slow1((size_t)G * G), slow2((size_t)G * G);
    for (int j = 0; j < G; ++j) for (int i = 0; i < G; ++i) {
        const float x = OX + ((float)i * 2.0f - 0.5f) * kCell, z = OZ + ((float)j * 2.0f - 0.5f) * kCell;
        slow1[(size_t)j * G + i] = fbm(x * 0.075f, z * 0.075f, 3, 11);
        slow2[(size_t)j * G + i] = fbm(x * 0.31f, z * 0.31f, 3, 23);
    }
    auto between = [&](const std::vector<float>& s, int i, int j) {
        const float fx = ((float)i + 1.0f) * 0.5f, fz = ((float)j + 1.0f) * 0.5f;
        const int a = (int)fx, b = (int)fz;
        const float u = fx - (float)a, v = fz - (float)b;
        const float* q = &s[(size_t)b * G + a];
        return lerpf(lerpf(q[0], q[1], u), lerpf(q[G], q[G + 1], u), v);
    };
    // The nearest cell that has a height, looked for in widening rings.
    auto nearest = [&](const std::vector<float>& h, int i, int j, int rings, float& y) {
        const int ci = i + kPer, cj = j + kPer;
        int best = 1 << 20;
        y = kNowhere;
        for (int r = 0; r <= rings && y == kNowhere; ++r)
            for (int b = -r; b <= r; ++b) for (int a = -r; a <= r; ++a) {
                if (std::max(std::abs(a), std::abs(b)) != r) continue;
                const float v = h[(size_t)(cj + b) * P + (size_t)(ci + a)];
                if (v != kNowhere && a * a + b * b < best) { best = a * a + b * b; y = v; }
            }
        return y != kNowhere;
    };

    std::vector<float> land((size_t)N * N, 0.0f), path((size_t)N * N, -kPathRange);
    for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) {
        const size_t k = (size_t)j * N + i;
        const float x = OX + ((float)i + 0.5f) * kCell, z = OZ + ((float)j + 0.5f) * kCell;
        const float half = 0.5f * kTile / kFine;
        float dp = away[k] > in[k] ? away[k] - half : half - in[k];              // the edge of the sheet, inside above zero
        if (plain) dp = kPathRange;
        float base = 0.0f, other = 0.0f, dh = kHardRange, creep = 0.02f;
        if (dp < -0.75f || !nearest(up, i, j, 3, base)) {
            o.c0[k * 4] = s16(-1.0f);
            continue;
        }
        {   // One sheet over the rim of another: the ground is up on the higher before it comes to it. A slope is no such step.
            const size_t c = (size_t)(j + kPer) * P + (size_t)(i + kPer);
            float raise = 0.0f;
            if (up[c] != kNowhere) for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) {
                const float to = up[(size_t)((int)c + b * P + a)], from = up[(size_t)((int)c - b * P - a)], step = to - up[c];
                if (to == kNowhere || step < 0.002f || step > 0.04f) continue;
                raise = std::max(raise, step - (from == kNowhere ? 0.0f : std::max(0.0f, up[c] - from)));
            }
            base += raise;
        }
        float high = base + kLift;
        const float n3 = fbm(x * 1.15f, z * 1.15f, 3, 37);
        if (dp < 1.2f) {
            // Over the pavement in tongues here, trodden back from it there; but never up a
            // kerb, never over a drop, and where nobody knows what is beyond, not at all.
            const bool soft = nearest(beyond, i, j, 5, other) && other > base - 0.10f && other < base + 0.03f;
            if (soft) {
                const float slow = fbm(x * 0.55f, z * 0.55f, 2, 61), quick = fbm(x * 1.9f, z * 1.9f, 2, 67);
                creep = 0.01f - 0.46f * slow - 0.17f * quick;
                const float grown = clampf(0.075f + std::max(0.0f, -creep) + 0.10f * std::max(0.0f, quick + 0.25f), 0.075f, 0.36f);
                high = base + kLift + (other - base) * smooth(-0.12f, -0.32f, dp);   // level as far as the sheet goes, or that shows
                dp = std::min(dp + grown, kPathRange);
                creep = std::max(creep + grown, 0.02f);
            } else {
                dh = dp;
                dp = std::min(dp - 0.015f, kPathRange);
            }
        }
        land[k] = high; path[k] = dp;

        const float n1 = between(slow1, i, j), n2 = between(slow2, i, j), ds = prop[k];
        float sh = 0.0f;
        if (trees != m_trees.end())
            for (const Tree& t : trees->second) {
                const float reach = std::max(t.crown * 2.3f, 1.6f), dx = x - t.x, dz = z - t.z, r2 = dx * dx + dz * dz;
                if (r2 < reach * reach) sh = 1.0f - (1.0f - sh) * (1.0f - smooth(reach, t.trunk, std::sqrt(r2)));
            }
        // As a park's lawn: see CityTerrain::bake().
        const float edge = std::exp(-sq(std::max(dp, 0.0f) / 0.40f)) * saturate(-0.05f + 1.7f * n2 + 0.6f * n3);
        const float w = std::max(0.55f * smooth(0.30f, 0.55f, n1 + 0.35f * n2) * saturate(0.8f + n3), edge * 0.85f);
        const float strim = std::exp(-sq(std::max(ds, 0.0f) / 0.22f));
        float turf = 1.0f - 0.80f * smooth(0.34f, 0.66f, n2 + 0.35f * n3);
        turf -= sh * (0.18f + 0.55f * smooth(0.0f, 0.45f, n2 + 0.4f * n3)) * smooth(0.2f, 1.0f, sh);
        turf -= smooth(0.30f, 0.62f, sh * sh + 0.85f * n2 + 0.45f * n3 - 0.04f) * smooth(0.10f, 0.35f, sh) * 0.85f;
        turf = saturate(turf) * saturate(1.0f - 1.15f * w);
        turf = lerpf(turf, saturate(1.0f - 1.15f * w), 0.45f * smooth(0.95f, 0.55f, sh + 0.3f * n3));
        float wild = saturate(strim * 0.95f + 0.75f * smooth(0.08f, 0.42f, n1 + 0.45f * n2) * (1.0f - w) + 0.35f * sh * smooth(0.0f, 0.5f, n3));
        wild *= 1.0f - 0.4f * smooth(0.25f, 0.05f, std::max(dp, 0.0f));
        float litter = saturate(sh * 1.15f * saturate(0.42f + 0.9f * n2 + 0.5f * n3));
        litter = std::max(litter, 0.55f * std::exp(-sq(std::max(dp, 0.0f) / 0.22f)) * saturate(0.15f + 1.2f * n2 + 0.6f * n3) * smooth(0.02f, 0.5f, sh + 0.25f * n1));
        turf *= smooth(0.0f, 0.08f, dh) * smooth(creep - 0.05f, creep + 0.08f, dp);
        o.c0[k * 4] = s16(dp / kPathRange); o.c0[k * 4 + 1] = s16(dh / kHardRange); o.c0[k * 4 + 2] = s16(ds / kPropRange); o.c0[k * 4 + 3] = s16(high / kLandRange);
        o.c1[k * 4] = u8(turf); o.c1[k * 4 + 1] = u8(w); o.c1[k * 4 + 2] = u8(litter); o.c1[k * 4 + 3] = u8(wild);
    }

    // ---- what each tile is drawn as
    for (int t = 0; t < kTiles * kTiles; ++t) {
        float least = 1e9f, most = -1e9f, lo = 1e9f, hi = -1e9f;
        bool grass = false;
        for (int j = -1; j <= kPer; ++j) for (int i = -1; i <= kPer; ++i) {
            const int x = (t % kTiles) * kPer + i, z = (t / kTiles) * kPer + j;
            if (x < 0 || z < 0 || x >= N || z >= N) continue;
            const size_t k = (size_t)z * N + x;
            least = std::min(least, path[k]); most = std::max(most, path[k]);
            if (path[k] > -0.75f) { lo = std::min(lo, land[k]); hi = std::max(hi, land[k]); }
            grass = grass || o.c1[k * 4] > 5;
        }
        if (most < -0.12f) continue;
        // On a slope as even as a board one square will do as well, only not level.
        // It must not go under anywhere, nor float.
        float under = 0.0f, over = 0.0f;
        if (least > 0.75f) {
            const int x0 = (t % kTiles) * kPer, z0 = (t / kTiles) * kPer;
            auto corner = [&](int x, int z) {                          // as the card will read it: the mean of the four about it
                float s = 0.0f, n = 0.0f;
                for (int j = -1; j <= 0; ++j) for (int i = -1; i <= 0; ++i)
                    if (x + i >= 0 && z + j >= 0 && x + i < N && z + j < N) { s += land[(size_t)(z + j) * N + (size_t)(x + i)]; ++n; }
                return s / n;
            };
            const float a = corner(x0, z0), b = corner(x0 + kPer, z0), c = corner(x0, z0 + kPer), d = corner(x0 + kPer, z0 + kPer);
            for (int j = 0; j < kPer; ++j) for (int i = 0; i < kPer; ++i) {
                const float u = ((float)i + 0.5f) / kPer, v = ((float)j + 0.5f) / kPer, off = land[(size_t)(z0 + j) * N + (size_t)(x0 + i)] - lerpf(lerpf(a, b, u), lerpf(c, d, u), v);
                under = std::max(under, off); over = std::max(over, -off);
            }
        }
        o.kind[t] = least > 0.75f && under < 0.0035f && over < 0.03f ? Kind::Whole : Kind::Edge;
        o.y[t] = lo; o.grass[t] = grass;
    }

    if (trees == m_trees.end()) return;
    for (int j = 0; j < kLeafs; ++j) for (int i = 0; i < kLeafs; ++i) {
        const float x = OX + ((float)i + 0.5f) * kLeafCell, z = OZ + ((float)j + 0.5f) * kLeafCell;
        Vec3 col(0, 0, 0);
        float sum = 0.0f, bare = 1.0f;
        for (const Tree& t : trees->second) {
            const float dx = x - t.x - 0.45f * t.crown, dz = z - t.z + 0.30f * t.crown, reach = t.crown * 3.1f;
            const float k = smooth(reach, 0.35f * t.crown, std::sqrt(dx * dx + dz * dz));
            if (k <= 0.0f) continue;
            col = col + t.leaf * k; sum += k; bare *= 1.0f - 0.9f * k * k;
        }
        if (sum < 0.004f) continue;
        col = col * (1.0f / sum);
        const float drift = 0.55f + 0.95f * fbm(x * 0.23f, z * 0.23f, 3, 71);
        uint8_t* q = &o.leaf[((size_t)j * kLeafs + (size_t)i) * 4];
        q[0] = u8(std::sqrt(col.x)); q[1] = u8(std::sqrt(col.y)); q[2] = u8(std::sqrt(col.z)); q[3] = u8((1.0f - bare) * saturate(drift));
    }
}

} // namespace pm
