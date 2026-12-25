#include "FolkGround.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace pm {
namespace {
constexpr float kSlice = 0.15f, kBin = 2.0f, kNone = -1e9f;
constexpr float kLow = 0.24f, kHigh = 1.80f;       // over the floor: what is lower is stepped over, what is higher is overhead
Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
}

FolkNode FolkWay::spot(float s, Vec3* dir) const {
    FolkNode o;
    if (at.empty()) return o;
    if (at.size() == 1) return at[0];
    if (ring) s -= long_ * std::floor(s / long_);
    const float step = long_ / (float)(at.size() - 1), u = clampf(s / std::max(step, 1e-4f), 0.0f, (float)(at.size() - 1) - 1e-3f);
    const size_t i = (size_t)u;
    const float f = u - (float)i;
    const FolkNode &a = at[i], &b = at[i + 1];
    o.p = lerp(a.p, b.p, f);
    o.left = std::min(a.left, b.left); o.right = std::min(a.right, b.right);
    if (dir) {
        // Bends are taken over a metre, not at a corner.
        const Vec3 d0 = b.p - a.p, d1 = f < 0.5f ? (i ? a.p - at[i - 1].p : d0) : (i + 2 < at.size() ? at[i + 2].p - b.p : d0);
        const Vec3 d = lerp(normalizeSafe(Vec3(d0.x, 0, d0.z), Vec3(0, 0, 1)), normalizeSafe(Vec3(d1.x, 0, d1.z), Vec3(0, 0, 1)), std::fabs(f - 0.5f));
        *dir = normalizeSafe(d, Vec3(0, 0, 1));
    }
    return o;
}

void FolkGround::fill(int cx, int cz, float y0, float y1) {
    if (cx < 0 || cz < 0 || cx >= m_w || cz >= m_h) return;
    const int a = std::max(0, (int)std::floor((y0 - m_base) / kSlice)), b = std::min(31, (int)std::floor((y1 - m_base) / kSlice));
    uint32_t& f = m_full[(size_t)(cz * m_w + cx)];
    for (int i = a; i <= b; ++i) f |= 1u << i;
}

void FolkGround::lay(const Vec3& lo, const Vec3& hi, float floor, float cell, const std::vector<NewYork::Solid>& solids,
                     const std::vector<FolkTri>& tris, const StandTops& tops) {
    m_lo = lo; m_hi = hi; m_floor = floor; m_cell = cell; m_tops = &tops; m_tris = &tris;
    m_base = floor - 0.6f;
    m_w = std::max(1, (int)std::ceil((hi.x - lo.x) / cell)); m_h = std::max(1, (int)std::ceil((hi.z - lo.z) / cell));
    const size_t n = (size_t)m_w * (size_t)m_h;
    m_full.assign(n, 0); m_y.assign(n, kNone); m_clear.assign(n, -1.0f);
    m_seen.assign(n, 0); m_drop.assign(n, 0); m_paved.assign(n, 0);
    m_free.clear(); m_solids.clear(); m_count = 0; m_anyPaved = false;
    const float top = m_base + 32.0f * kSlice;
    for (const NewYork::Solid& s : solids) {
        const float x0 = s.center.x - s.half.x, x1 = s.center.x + s.half.x, z0 = s.center.z - s.half.z, z1 = s.center.z + s.half.z;
        if (x1 < lo.x - 1.0f || x0 > hi.x + 1.0f || z1 < lo.z - 1.0f || z0 > hi.z + 1.0f || s.center.y + s.half.y < m_base || s.center.y - s.half.y > top) continue;
        m_solids.push_back(s);
        const int cx0 = std::max(0, (int)std::floor((x0 - lo.x) / cell)), cx1 = std::min(m_w - 1, (int)std::floor((x1 - lo.x) / cell));
        const int cz0 = std::max(0, (int)std::floor((z0 - lo.z) / cell)), cz1 = std::min(m_h - 1, (int)std::floor((z1 - lo.z) / cell));
        for (int z = cz0; z <= cz1; ++z)
            for (int x = cx0; x <= cx1; ++x) fill(x, z, s.center.y - s.half.y + 0.01f, s.center.y + s.half.y - 0.01f);
    }
    m_bw = (int)((hi.x - lo.x) / kBin) + 1; m_bh = (int)((hi.z - lo.z) / kBin) + 1;
    m_bin.assign((size_t)(m_bw * m_bh), {});
    for (int i = 0; i < (int)tris.size(); ++i) {
        const FolkTri& t = tris[(size_t)i];
        const float x0 = std::min({ t.a.x, t.b.x, t.c.x }), x1 = std::max({ t.a.x, t.b.x, t.c.x }), z0 = std::min({ t.a.z, t.b.z, t.c.z }), z1 = std::max({ t.a.z, t.b.z, t.c.z });
        const float y0 = std::min({ t.a.y, t.b.y, t.c.y }), y1 = std::max({ t.a.y, t.b.y, t.c.y });
        if (x1 < lo.x || x0 > hi.x || z1 < lo.z || z0 > hi.z || y1 < m_base || y0 > top) continue;
        if (t.paved && t.up > 0.9f && y1 < floor + 0.3f) {
            // A path or a floor, square by square.
            const float d = (t.b.x - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (t.b.z - t.a.z);
            if (std::fabs(d) > 1e-6f)
                for (int z = std::max(0, (int)((z0 - lo.z) / cell)); z <= std::min(m_h - 1, (int)((z1 - lo.z) / cell)); ++z)
                    for (int x = std::max(0, (int)((x0 - lo.x) / cell)); x <= std::min(m_w - 1, (int)((x1 - lo.x) / cell)); ++x) {
                        const float px = lo.x + cell * ((float)x + 0.5f), pz = lo.z + cell * ((float)z + 0.5f);
                        const float u = ((px - t.a.x) * (t.c.z - t.a.z) - (t.c.x - t.a.x) * (pz - t.a.z)) / d, v = ((t.b.x - t.a.x) * (pz - t.a.z) - (px - t.a.x) * (t.b.z - t.a.z)) / d;
                        if (u >= 0 && v >= 0 && u + v <= 1) { m_paved[(size_t)(z * m_w + x)] = 1; m_anyPaved = true; }
                    }
            continue;
        }
        const Vec3 e = t.b - t.a, f = t.c - t.a;
        // Walls and floors have solids of their own: only things are looked at closely.
        if (0.5f * length(cross(e, f)) > 6.0f || y1 < floor + 0.2f) continue;
        for (int bz = std::max(0, (int)((z0 - lo.z) / kBin)); bz <= std::min(m_bh - 1, (int)((z1 - lo.z) / kBin)); ++bz)
            for (int bx = std::max(0, (int)((x0 - lo.x) / kBin)); bx <= std::min(m_bw - 1, (int)((x1 - lo.x) / kBin)); ++bx) m_bin[(size_t)(bz * m_bw + bx)].push_back(i);
        const int k = std::min(80, 1 + (int)(std::max({ length(e), length(f), length(t.c - t.b) }) / (0.5f * cell)));
        for (int u = 0; u <= k; ++u)
            for (int v = 0; u + v <= k; ++v) {
                const Vec3 p = t.a + e * ((float)u / (float)k) + f * ((float)v / (float)k);
                fill((int)std::floor((p.x - lo.x) / cell), (int)std::floor((p.z - lo.z) / cell), p.y - 0.04f, p.y + 0.04f);
            }
    }
}

bool FolkGround::onFloor(const Vec3& p, float slack) const {
    float y = kNone;
    if (!m_tops->below(p.x, p.z, p.y + 0.1f, y)) y = kNone;
    if (p.y > -0.5f && !m_tops->noGround(p.x, p.z, p.y)) y = std::max(y, 0.0f);
    return std::fabs(y - p.y) <= slack;
}

void FolkGround::shut(const Vec3& lo, const Vec3& hi) {
    for (int z = std::max(0, (int)((lo.z - m_lo.z) / m_cell)); z <= std::min(m_h - 1, (int)((hi.z - m_lo.z) / m_cell)); ++z)
        for (int x = std::max(0, (int)((lo.x - m_lo.x) / m_cell)); x <= std::min(m_w - 1, (int)((hi.x - m_lo.x) / m_cell)); ++x) m_full[(size_t)(z * m_w + x)] = ~0u;
}

bool FolkGround::body(int c, float y) const {
    const int a = std::max(0, (int)std::floor((y + kLow - m_base) / kSlice)), b = std::min(31, (int)std::floor((y + kHigh - m_base) / kSlice));
    if (a > 31 || b < a) return false;
    uint32_t mask = 0;
    for (int i = a; i <= b; ++i) mask |= 1u << i;
    return !(m_full[(size_t)c] & mask);
}

int FolkGround::flood(const Vec3& from) {
    const int start = cellAt(from.x, from.z);
    if (start < 0) return 0;
    auto under = [&](int c, float y, float& out) {
        const float x = m_lo.x + m_cell * ((float)(c % m_w) + 0.5f), z = m_lo.z + m_cell * ((float)(c / m_w) + 0.5f);
        float t = kNone;
        const bool on = m_tops->below(x, z, y + kRise, t);
        const float ground = m_tops->noGround(x, z, y) ? kNone : 0.0f;
        out = on ? std::max(t, ground <= y + kRise ? ground : kNone) : ground;
        return std::fabs(out - y) <= kRise;
    };
    float y;
    if (m_seen[(size_t)start] || !under(start, from.y, y) || !body(start, y)) return 0;
    const size_t first = m_free.size();
    m_seen[(size_t)start] = 1; m_y[(size_t)start] = y; m_free.push_back(start);
    for (size_t i = first; i < m_free.size(); ++i) {
        const int c = m_free[i], x = c % m_w, z = c / m_w;
        const float h = m_y[(size_t)c];
        static const int kX[4] = { 1, -1, 0, 0 }, kZ[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; ++k) {
            const int nx = x + kX[k], nz = z + kZ[k];
            if (nx < 0 || nz < 0 || nx >= m_w || nz >= m_h) continue;
            const int o = nz * m_w + nx;
            if (m_seen[(size_t)o]) continue;
            float ny;
            if (!under(o, h, ny)) { if (body(o, h)) m_drop[(size_t)o] = 1; continue; }
            if (!body(o, ny)) continue;
            m_seen[(size_t)o] = 1; m_y[(size_t)o] = ny; m_free.push_back(o);
        }
    }
    m_count = (int)m_free.size();
    return (int)(m_free.size() - first);
}

void FolkGround::floodRest(float atLeast) {
    const int step = std::max(1, (int)(1.2f / m_cell));
    for (int z = step / 2; z < m_h; z += step)
        for (int x = step / 2; x < m_w; x += step) {
            const size_t had = m_free.size();
            const Vec3 p(m_lo.x + m_cell * ((float)x + 0.5f), m_floor, m_lo.z + m_cell * ((float)z + 0.5f));
            const int n = flood(p);
            if (n == 0 || (float)n * m_cell * m_cell >= atLeast) continue;
            // A cupboard, the top of a wall: seen, so not tried again, but nowhere to go.
            for (size_t i = had; i < m_free.size(); ++i) m_y[(size_t)m_free[i]] = kNone;
            m_free.resize(had);
            m_count = (int)had;
        }
}

void FolkGround::measure() {
    // Two sweeps: near enough to a circle for people.
    const float a = m_cell, b = m_cell * 1.4142f;
    for (size_t c = 0; c < m_clear.size(); ++c) m_clear[c] = m_y[c] > kNone ? 99.0f : m_drop[c] ? -0.22f : 0.0f;
    auto at = [&](int x, int z) -> float { return x < 0 || z < 0 || x >= m_w || z >= m_h ? 0.0f : m_clear[(size_t)(z * m_w + x)]; };
    auto relax = [&](int x, int z, int s) {
        float& c = m_clear[(size_t)(z * m_w + x)];
        if (m_y[(size_t)(z * m_w + x)] <= kNone) return;
        c = std::min({ c, at(x - s, z) + a, at(x, z - s) + a, at(x - s, z - s) + b, at(x + s, z - s) + b });
    };
    for (int z = 0; z < m_h; ++z) for (int x = 0; x < m_w; ++x) relax(x, z, 1);
    for (int z = m_h - 1; z >= 0; --z) for (int x = m_w - 1; x >= 0; --x) relax(x, z, -1);
    for (size_t c = 0; c < m_clear.size(); ++c) m_clear[c] = m_y[c] > kNone ? std::max(0.0f, m_clear[c] - 0.5f * m_cell) : -1.0f;
}

bool FolkGround::floorAt(float x, float z, float& y) const {
    const int c = cellAt(x, z);
    if (c < 0 || m_y[(size_t)c] <= kNone) return false;
    y = m_y[(size_t)c];
    return true;
}
float FolkGround::clear(float x, float z) const { const int c = cellAt(x, z); return c < 0 ? -1.0f : m_clear[(size_t)c]; }

bool FolkGround::settle(Vec3& p, float room, float within) const {
    float best = 1e9f;
    Vec3 at;
    const int r = (int)std::ceil(within / m_cell), cx = (int)std::floor((p.x - m_lo.x) / m_cell), cz = (int)std::floor((p.z - m_lo.z) / m_cell);
    for (int z = std::max(0, cz - r); z <= std::min(m_h - 1, cz + r); ++z)
        for (int x = std::max(0, cx - r); x <= std::min(m_w - 1, cx + r); ++x) {
            const int c = z * m_w + x;
            if (m_clear[(size_t)c] < room) continue;
            const Vec3 m = middle(c);
            const float d = lengthXZ(m - p) + 0.5f * std::fabs(m.y - p.y);
            if (d < best && d <= within + 0.5f) { best = d; at = m; }
        }
    if (best > 1e8f) return false;
    // The place itself, when it is good enough as it is.
    float y;
    if (clear(p.x, p.z) >= room && floorAt(p.x, p.z, y)) at = Vec3(p.x, y, p.z);
    p = at;
    return true;
}

bool FolkGround::towards(const Vec3& p, float reach, bool drop, Vec3& dir, float& dist) const {
    dist = 1e9f;
    for (int k = 0; k < 16; ++k) {
        const Vec3 d = heading(TWO_PI * (float)k / 16.0f);
        for (float s = 0.5f * m_cell; s < std::min(reach, dist); s += 0.5f * m_cell) {
            const int c = cellAt(p.x + d.x * s, p.z + d.z * s);
            if (c < 0) break;
            if (m_y[(size_t)c] > kNone) continue;
            if ((m_drop[(size_t)c] != 0) == drop) { dist = s; dir = d; }
            break;
        }
    }
    return dist < 1e8f;
}

float FolkGround::wall(const Vec3& p, const Vec3& dir) const {
    float best = 1e9f;
    for (const NewYork::Solid& s : m_solids) {
        // From the seat of the trousers to the shoulder blades, or it is no wall.
        if (s.center.y - s.half.y > p.y + 0.8f || s.center.y + s.half.y < p.y + 1.45f) continue;
        const bool x = std::fabs(dir.x) > 0.9f;
        const float side = x ? std::fabs(p.z - s.center.z) - s.half.z : std::fabs(p.x - s.center.x) - s.half.x;
        if (side > -0.30f) continue;                                // as wide as the back, and some
        const float face = x ? (s.center.x - p.x) * (dir.x > 0 ? 1.0f : -1.0f) - s.half.x : (s.center.z - p.z) * (dir.z > 0 ? 1.0f : -1.0f) - s.half.z;
        if (face > 0.0f) best = std::min(best, face);
    }
    return best;
}

bool FolkGround::pick(uint32_t n, float room, float most, Vec3& p) const {
    if (m_free.empty()) return false;
    uint32_t h = n * 2654435761u ^ 0x9E3779B9u;
    for (int k = 0; k < 40; ++k) {
        h ^= h >> 15; h = h * 2246822519u + 1013u; h ^= h >> 13;
        const int c = m_free[(size_t)(((uint64_t)h * m_free.size()) >> 32)];
        if (m_y[(size_t)c] <= kNone || m_clear[(size_t)c] < room || m_clear[(size_t)c] > most) continue;
        p = middle(c);
        return true;
    }
    return false;
}

// ---- ways ---------------------------------------------------------------------------
bool FolkGround::line(const Vec3& a, const Vec3& b, float room) const {
    const float l = lengthXZ(b - a);
    const int n = std::max(1, (int)std::ceil(l / (0.5f * m_cell)));
    const bool keep = m_anyPaved && paved(a.x, a.z) && paved(b.x, b.z);
    float was = a.y;
    for (int i = 0; i <= n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n);
        float y;
        if (clear(p.x, p.z) < room || !floorAt(p.x, p.z, y) || std::fabs(y - was) > kRise + 0.01f) return false;
        if (keep && !paved(p.x, p.z)) return false;
        was = y;
    }
    return true;
}

bool FolkGround::way(const Vec3& from, const Vec3& to, FolkWay& out) const {
    const int start = cellAt(from.x, from.z), g = cellAt(to.x, to.z);
    if (start < 0 || g < 0 || m_clear[(size_t)start] < kBody || m_clear[(size_t)g] < kBody) return false;
    static thread_local std::vector<float> cost;
    static thread_local std::vector<int> back;
    cost.assign(m_y.size(), 1e9f); back.assign(m_y.size(), -1);
    using Open = std::pair<float, int>;
    std::priority_queue<Open, std::vector<Open>, std::greater<Open>> open;
    const int gx = g % m_w, gz = g / m_w;
    auto guess = [&](int c) { const float dx = (float)(c % m_w - gx), dz = (float)(c / m_w - gz); return m_cell * std::sqrt(dx * dx + dz * dz); };
    cost[(size_t)start] = 0;
    open.push({ guess(start), start });
    while (!open.empty()) {
        const Open o = open.top();
        open.pop();
        const int c = o.second;
        if (c == g) break;
        if (o.first > cost[(size_t)c] + guess(c) + 1e-3f) continue;
        const int x = c % m_w, z = c / m_w;
        for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx) {
                if (!(dx | dz)) continue;
                const int nx = x + dx, nz = z + dz;
                if (nx < 0 || nz < 0 || nx >= m_w || nz >= m_h) continue;
                const int n = nz * m_w + nx;
                const float room = m_clear[(size_t)n];
                if (room < kBody || std::fabs(m_y[(size_t)n] - m_y[(size_t)c]) > kRise + 0.01f) continue;
                // People keep off the walls, and to the path where there is one.
                float w = 1.0f + 2.2f * saturate((0.95f - room) / 0.6f);
                if (m_anyPaved && !m_paved[(size_t)n]) w *= 2.6f;
                const float k = cost[(size_t)c] + w * m_cell * (dx && dz ? 1.4142f : 1.0f);
                if (k >= cost[(size_t)n]) continue;
                cost[(size_t)n] = k; back[(size_t)n] = c;
                open.push({ k + guess(n), n });
            }
    }
    if (back[(size_t)g] < 0) return false;
    std::vector<Vec3> raw;
    for (int c = g; c >= 0; c = back[(size_t)c]) raw.push_back(middle(c));
    std::reverse(raw.begin(), raw.end());

    // Pulled straight where it can be, but not so tight that it brushes the corners.
    std::vector<Vec3> bent{ raw.front() };
    for (size_t i = 0; i + 1 < raw.size();) {
        size_t next = i + 1;
        for (size_t j = std::min(raw.size() - 1, i + (size_t)(14.0f / m_cell)); j > i + 1; j -= std::max<size_t>(1, (j - i) / 8)) {
            const float room = std::min({ 0.55f, clear(raw[i].x, raw[i].z), clear(raw[j].x, raw[j].z) });
            if (line(raw[i], raw[j], std::max(kBody, room))) { next = j; break; }
        }
        bent.push_back(raw[next]);
        i = next;
    }
    for (int round = 0; round < 3; ++round) {                       // the corners cut, where there is floor to do it
        std::vector<Vec3> soft{ bent.front() };
        for (size_t i = 1; i + 1 < bent.size(); ++i) {
            const Vec3 in = bent[i] - bent[i - 1], on = bent[i + 1] - bent[i];
            const float cut = std::min({ 0.8f, 0.3f * lengthXZ(in), 0.3f * lengthXZ(on) });
            const Vec3 p = bent[i] - normalizeSafe(in, Vec3(0, 0, 1)) * cut, q = bent[i] + normalizeSafe(on, Vec3(0, 0, 1)) * cut;
            if (cut > 0.08f && line(p, q, kBody)) { soft.push_back(p); soft.push_back(q); } else soft.push_back(bent[i]);
        }
        soft.push_back(bent.back());
        bent.swap(soft);
    }
    float total = 0;
    for (size_t i = 0; i + 1 < bent.size(); ++i) total += lengthXZ(bent[i + 1] - bent[i]);
    if (total < 1.0f) return false;
    const int n = std::max(2, (int)std::lround(total / 0.5f));
    out = FolkWay();
    size_t leg = 0;
    float done = 0;
    for (int k = 0; k <= n; ++k) {
        const float want = total * (float)k / (float)n;
        while (leg + 2 < bent.size() && done + lengthXZ(bent[leg + 1] - bent[leg]) < want) { done += lengthXZ(bent[leg + 1] - bent[leg]); ++leg; }
        FolkNode node;
        node.p = lerp(bent[leg], bent[leg + 1], saturate((want - done) / std::max(lengthXZ(bent[leg + 1] - bent[leg]), 1e-4f)));
        if (!floorAt(node.p.x, node.p.z, node.p.y) || clear(node.p.x, node.p.z) < kBody - 0.5f * m_cell || !onFloor(node.p, kRise)) return false;
        // And between the two of them.
        if (k) {
            const Vec3& was = out.at.back().p;
            for (float u : { 0.25f, 0.5f, 0.75f }) {
                Vec3 m = lerp(was, node.p, u);
                if (!floorAt(m.x, m.z, m.y) || !onFloor(m, std::fabs(was.y - node.p.y) > 0.02f ? kRise : 0.05f)) return false;
            }
        }
        out.at.push_back(node);
        if (std::fabs(node.p.y - out.at.front().p.y) > 0.02f) out.level = false;
    }
    out.long_ = total;
    for (int k = 0; k <= n; ++k) {
        FolkNode& o = out.at[(size_t)k];
        const Vec3 d = normalizeSafe(out.at[(size_t)std::min(k + 1, n)].p - out.at[(size_t)std::max(k - 1, 0)].p, Vec3(0, 0, 1)), r = normalizeSafe(Vec3(d.z, 0, -d.x), Vec3(1, 0, 0));
        for (int side = 0; side < 2; ++side) {
            float w = 0;
            for (float s = 0.1f; s < 1.25f; s += 0.1f) {
                const Vec3 p = o.p + r * (side ? s : -s);
                float y;
                if (clear(p.x, p.z) < kBody + 0.03f || !floorAt(p.x, p.z, y) || std::fabs(y - o.p.y) > 0.02f || !onFloor(Vec3(p.x, y, p.z), 0.05f)) break;
                w = s;
            }
            (side ? o.right : o.left) = w;
        }
    }
    return true;
}

// ---- things to sit at ----------------------------------------------------------------
// The highest upward faces round a place, 5 cm at a time, over its floor.
struct FolkGround::Relief {
    static constexpr float kFine = 0.05f;
    Vec3 lo;
    int  n = 0;
    std::vector<float> h;
    float at(const Vec3& p) const {
        const int x = (int)std::floor((p.x - lo.x) / kFine), z = (int)std::floor((p.z - lo.z) / kFine);
        return x < 0 || z < 0 || x >= n || z >= n ? 0.0f : h[(size_t)(z * n + x)];
    }
    void put(const Vec3& p) {
        const int x = (int)std::floor((p.x - lo.x) / kFine), z = (int)std::floor((p.z - lo.z) / kFine);
        if (x < 0 || z < 0 || x >= n || z >= n) return;
        const float y = p.y - lo.y;
        if (y > 0.28f && y < 1.30f) h[(size_t)(z * n + x)] = std::max(h[(size_t)(z * n + x)], y);
    }
    Relief(const FolkGround& g, const Vec3& p, float half) {
        lo = p - Vec3(half, 0, half);
        n = (int)(2.0f * half / kFine);
        h.assign((size_t)(n * n), 0.0f);
        const int bx0 = std::max(0, (int)((lo.x - g.m_lo.x) / kBin)), bx1 = std::min(g.m_bw - 1, (int)((lo.x + 2 * half - g.m_lo.x) / kBin));
        const int bz0 = std::max(0, (int)((lo.z - g.m_lo.z) / kBin)), bz1 = std::min(g.m_bh - 1, (int)((lo.z + 2 * half - g.m_lo.z) / kBin));
        for (int bz = bz0; bz <= bz1; ++bz)
            for (int bx = bx0; bx <= bx1; ++bx)
                for (int i : g.m_bin[(size_t)(bz * g.m_bw + bx)]) {
                    const FolkTri& t = (*g.m_tris)[(size_t)i];
                    if (t.up < 0.6f || std::max({ t.a.y, t.b.y, t.c.y }) - p.y < 0.28f || std::min({ t.a.y, t.b.y, t.c.y }) - p.y > 1.30f) continue;
                    const Vec3 e = t.b - t.a, f = t.c - t.a;
                    const int k = std::min(160, 1 + (int)(std::max({ length(e), length(f), length(t.c - t.b) }) / (0.8f * kFine)));
                    for (int u = 0; u <= k; ++u) for (int v = 0; u + v <= k; ++v) put(t.a + e * ((float)u / (float)k) + f * ((float)v / (float)k));
                }
        // What stands there as a solid only counts too: a bench of one block. A box round
        // something that is drawn says nothing about its shape.
        const std::vector<float> drawn = h;
        for (const NewYork::Solid& s : g.m_solids) {
            const float y = s.center.y + s.half.y - p.y;
            if (y < 0.28f || y > 1.30f || s.half.x > 6.0f || s.half.z > 6.0f) continue;
            bool shape = false;
            for (int z = std::max(0, (int)((s.center.z - s.half.z - lo.z) / kFine)); z < std::min(n, (int)((s.center.z + s.half.z - lo.z) / kFine)) && !shape; ++z)
                for (int x = std::max(0, (int)((s.center.x - s.half.x - lo.x) / kFine)); x < std::min(n, (int)((s.center.x + s.half.x - lo.x) / kFine)) && !shape; ++x) shape = drawn[(size_t)(z * n + x)] > 0.0f;
            if (shape) continue;
            for (float z = std::max(lo.z, s.center.z - s.half.z); z <= std::min(lo.z + 2 * half, s.center.z + s.half.z); z += kFine)
                for (float x = std::max(lo.x, s.center.x - s.half.x); x <= std::min(lo.x + 2 * half, s.center.x + s.half.x); x += kFine) put(Vec3(x, s.center.y + s.half.y, z));
        }
    }
};

bool FolkGround::taken(const std::vector<FolkChair>& all, const Vec3& p) {
    for (const FolkChair& c : all) if (std::fabs(c.at.y - p.y) < 1.0f && lengthXZ(c.at - p) < 0.56f) return true;
    return false;
}

bool FolkGround::seat(const Relief& map, const Vec3& from, float yaw, float reach, FolkChair& c) const {
    const Vec3 d = heading(yaw), r(d.z, 0, -d.x);
    auto h = [&](float u, float v) { return map.at(from + d * u + r * v); };
    for (float u = 0.0f; u > -reach; u -= 0.05f) {
        const float y = h(u, 0);
        const bool chair = y > 0.36f && y < 0.58f, stool = y >= 0.58f && y < 0.86f;
        if ((!chair && !stool) || std::fabs(h(u + 0.05f, 0) - y) < 0.03f) continue;       // not its front edge
        float deep = 0.05f;
        while (deep < 0.8f && std::fabs(h(u - deep, 0) - y) < 0.045f) deep += 0.05f;
        if (deep < 0.24f || std::fabs(h(u - 0.15f, 0.11f) - y) > 0.045f || std::fabs(h(u - 0.15f, -0.11f) - y) > 0.045f) continue;
        // What is as high as a stool and wide is a table.
        if (stool && (deep > 0.48f || std::fabs(h(u - 0.15f, 0.30f) - y) < 0.045f || std::fabs(h(u - 0.15f, -0.30f) - y) < 0.045f)) continue;
        const float hips = stool ? u - 0.5f * deep : u - clampf(deep - 0.15f, 0.12f, 0.30f);
        c = FolkChair();
        c.at = from + d * hips; c.at.y = map.lo.y; c.yaw = yaw; c.seat = y;
        // Right behind the seat, or it is not its back but the bar.
        for (float b = hips - 0.10f; b > u - deep - (stool ? 0.06f : 0.13f); b -= 0.05f) if (h(b, 0) > y + 0.18f) c.back = true;
        for (float a = hips + 0.14f; a < hips + 0.66f; a += 0.05f) {
            const float t = std::max({ h(a, 0), h(a, 0.12f), h(a, -0.12f) }), over = t - y;
            if (t < 0.30f || std::fabs(over) < 0.05f) continue;
            // A back, a wall, another seat: no room for the knees.
            if (over <= 0.20f || over >= 0.44f) return false;
            c.table = t; c.tableAt = std::max(a - hips, 0.16f);
            break;
        }
        // Nothing tall where the back and the head go, nor a wall for a view.
        for (const NewYork::Solid& s : m_solids) {
            if (s.center.y + s.half.y < c.at.y + 1.30f || s.center.y - s.half.y > c.at.y + 1.35f) continue;
            for (float a : { 0.08f, 0.42f }) {
                const Vec3 q = c.at + d * a;
                if (std::fabs(q.x - s.center.x) < s.half.x + 0.09f && std::fabs(q.z - s.center.z) < s.half.z + 0.09f) return false;
            }
        }
        // The floor goes on under it: some benches stand at the edge of a pit.
        if (!onFloor(c.at, 0.05f)) return false;
        // Somebody has to be able to get there: from before it, or where a table is, from behind.
        for (float a : { 0.55f, -0.55f }) {
            Vec3 stand = c.at + d * a;
            if (a < 0 && !(c.table > 0)) break;
            if (settle(stand, 0.16f, 0.95f) && std::fabs(stand.y - c.at.y) <= 0.05f) return true;
        }
        return false;
    }
    return false;
}

int FolkGround::chairs(const Vec3& p, float yaw, std::vector<FolkChair>& out, int most) const {
    if (!m_tris) return 0;
    const Relief map(*this, p, 5.0f);
    const size_t had = out.size();
    FolkChair one;
    bool ok = false;
    // As the place says; or else it is a table one only stands at: whatever chair is at it.
    for (int turn = -1; turn < 4 && !ok; ++turn) {
        static const float kTurns[5] = { 0, 0, PI, HALF_PI, -HALF_PI };
        const float w = wrapPi(yaw + kTurns[turn + 1]);
        const Vec3 d = heading(w), r(d.z, 0, -d.x);
        for (int k = 0; k < 15 && !ok; ++k) {
            const float v = 0.1f * (float)((k + 1) / 2) * (k & 1 ? 1.0f : -1.0f);
            // Behind the place; before it, as a bar stool is; or anywhere about.
            const float from = turn < 0 ? 0.35f : turn == 0 ? 0.85f : 0.9f, back = turn < 0 ? 1.5f : turn == 0 ? 0.7f : 2.4f;
            ok = seat(map, p + r * v + d * from, w, back, one) && (turn < 0 || one.table > 0 || one.back) && !taken(out, one.at);
        }
    }
    if (!ok) return 0;
    // One gets up from a bar stool with one's back to the bar, but sits the other way round.
    if (!one.back && !(one.table > 0))
        for (int turn = 1; turn < 4; ++turn) {
            const float w = wrapPi(one.yaw + (turn == 1 ? PI : turn == 2 ? HALF_PI : -HALF_PI));
            FolkChair c;
            if (seat(map, one.at + heading(w) * 0.45f, w, 0.5f, c) && c.table > 0 && lengthXZ(c.at - one.at) < 0.25f) { one = c; break; }
        }
    out.push_back(one);
    // Others like it: along the same bench, in the rows before and behind.
    const Vec3 d = heading(one.yaw), r(d.z, 0, -d.x);
    for (int turn = 0; turn < 2; ++turn)
        for (int v = -7; v <= 7; ++v)
            for (float u = 4.4f; u > -4.4f && (int)(out.size() - had) < most; u -= 0.45f) {
                FolkChair c;
                if (!seat(map, one.at + r * (0.62f * (float)v) + d * u, turn ? wrapPi(one.yaw + PI) : one.yaw, 0.45f, c)) continue;
                if (std::fabs(c.seat - one.seat) > 0.04f || c.back != one.back || (c.table > 0) != (one.table > 0) || (turn && !c.back && !(c.table > 0))) continue;
                if (!taken(out, c.at) && lengthXZ(c.at - p) < 4.6f) out.push_back(c);
            }
    return (int)(out.size() - had);
}

int FolkGround::strays(std::vector<FolkChair>& out, int most) const {
    if (!m_tris) return 0;
    const size_t had = out.size();
    std::vector<uint8_t> done(m_y.size(), 0);
    // Square after square, but not in a row, so a hall with more than `most` has them all over.
    const size_t bins = m_bin.size();
    size_t hop = std::max<size_t>(1, bins * 5 / 8);
    auto common = [](size_t a, size_t b) { while (b) { const size_t t = a % b; a = b; b = t; } return a; };
    while (common(hop, bins) != 1) ++hop;
    for (size_t b = 0; b < bins; ++b)
        for (int i : m_bin[b * hop % bins]) {
            if ((int)(out.size() - had) >= most) return most;
            const FolkTri& t = (*m_tris)[(size_t)i];
            if (t.up < 0.9f) continue;
            Vec3 p = (t.a + t.b + t.c) * (1.0f / 3.0f), foot = p;
            const int cell = cellAt(p.x, p.z);
            if (cell < 0 || done[(size_t)cell]) continue;
            if (p.y < m_floor + 0.3f || p.y > m_floor + 1.2f) continue;
            foot.y = p.y - 0.45f;
            if (!settle(foot, 0.16f, 0.9f) || p.y - foot.y < 0.38f || p.y - foot.y > 0.54f) continue;
            done[(size_t)cell] = 1;
            p.y = foot.y;
            if (taken(out, p)) continue;
            const Relief map(*this, p, 1.6f);
            FolkChair best;
            float good = 0;
            for (int k = 0; k < 4; ++k) {
                const float w = wrapPi(HALF_PI * (float)k);
                const Vec3 d = heading(w);
                FolkChair c;
                if (!seat(map, p + d * 0.55f, w, 0.75f, c) || taken(out, c.at)) continue;
                // With its back behind; else to where there is more room.
                const float g = (c.back ? 12.0f : 0.0f) + (c.table > 0 ? 9.0f : 0.0f) + std::max(0.0f, clear(c.at.x + d.x, c.at.z + d.z)) + 0.1f;
                if (g > good) { good = g; best = c; }
            }
            if (good > 0) out.push_back(best);
        }
    return (int)(out.size() - had);
}

bool FolkGround::counter(const Vec3& p, float yaw, float& high, float& at) const {
    if (!m_tris) return false;
    const Relief map(*this, p, 1.4f);
    const Vec3 d = heading(yaw), r(d.z, 0, -d.x);
    for (float u = 0.12f; u < 0.75f; u += 0.05f) {
        const float y = map.at(p + d * u);
        if (y < 0.80f || y > 1.16f) continue;
        // Wide enough for two hands.
        if (map.at(p + d * (u + 0.05f) + r * 0.2f) < 0.7f || map.at(p + d * (u + 0.05f) - r * 0.2f) < 0.7f) continue;
        high = y; at = u;
        return true;
    }
    return false;
}

} // namespace pm
