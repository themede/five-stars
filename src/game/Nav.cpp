#include "Nav.h"
#include <algorithm>
#include <cmath>
#include <queue>
#include <utility>

namespace pm {
namespace {

constexpr float kSqrt2 = 1.41421356f;
constexpr int   kMaxDim = 192;

bool bodyBlocks(const Vec3& center, const Vec3& half) {
    const float top = center.y + half.y;
    const float bot = center.y - half.y;
    return top > 0.35f && bot < 1.20f && half.x > 0.05f && half.z > 0.05f;
}

} // namespace

float NavPath::length() const {
    float s = 0.0f;
    for (size_t i = 1; i < pts.size(); ++i)
        s += lengthXZ(pts[i] - pts[i - 1]);
    return s;
}

void NavGrid::init(const Vec3& originMin, float cell, int nx, int nz) {
    m_origin = originMin;
    m_cell = std::max(cell, 0.25f);
    m_nx = std::max(2, std::min(nx, kMaxDim));
    m_nz = std::max(2, std::min(nz, kMaxDim));
    m_walk.assign((size_t)m_nx * (size_t)m_nz, 1);
}

void NavGrid::resetWalkable(bool walk) {
    std::fill(m_walk.begin(), m_walk.end(), walk ? uint8_t(1) : uint8_t(0));
}

int NavGrid::blocked() const {
    int n = 0;
    for (uint8_t c : m_walk) if (!c) ++n;
    return n;
}

bool NavGrid::inBounds(int ix, int iz) const {
    return ix >= 0 && iz >= 0 && ix < m_nx && iz < m_nz;
}

bool NavGrid::walkable(int ix, int iz) const {
    return inBounds(ix, iz) && m_walk[(size_t)index(ix, iz)] != 0;
}

void NavGrid::setWalkable(int ix, int iz, bool w) {
    if (!inBounds(ix, iz)) return;
    m_walk[(size_t)index(ix, iz)] = w ? 1 : 0;
}

bool NavGrid::worldToCell(const Vec3& p, int& ix, int& iz) const {
    if (m_nx <= 0 || m_cell <= 0.0f) return false;
    ix = (int)std::floor((p.x - m_origin.x) / m_cell);
    iz = (int)std::floor((p.z - m_origin.z) / m_cell);
    return inBounds(ix, iz);
}

Vec3 NavGrid::cellCenter(int ix, int iz) const {
    return Vec3(m_origin.x + (ix + 0.5f) * m_cell,
                0.0f,
                m_origin.z + (iz + 0.5f) * m_cell);
}

void NavGrid::stampBox(const Vec3& center, const Vec3& half, float inflate) {
    if (m_nx <= 0) return;
    const float hx = half.x + inflate;
    const float hz = half.z + inflate;
    const float x0 = center.x - hx, x1 = center.x + hx;
    const float z0 = center.z - hz, z1 = center.z + hz;
    const float gx0 = m_origin.x;
    const float gz0 = m_origin.z;
    const float gx1 = gx0 + m_cell * (float)m_nx;
    const float gz1 = gz0 + m_cell * (float)m_nz;
    if (x1 < gx0 || x0 > gx1 || z1 < gz0 || z0 > gz1) return;

    int ix0 = (int)std::floor((x0 - gx0) / m_cell);
    int iz0 = (int)std::floor((z0 - gz0) / m_cell);
    int ix1 = (int)std::floor((x1 - gx0) / m_cell);
    int iz1 = (int)std::floor((z1 - gz0) / m_cell);
    if (ix0 > ix1) std::swap(ix0, ix1);
    if (iz0 > iz1) std::swap(iz0, iz1);
    ix0 = std::max(0, ix0); ix1 = std::min(m_nx - 1, ix1);
    iz0 = std::max(0, iz0); iz1 = std::min(m_nz - 1, iz1);
    if (ix0 > ix1 || iz0 > iz1) return;
    for (int iz = iz0; iz <= iz1; ++iz)
        for (int ix = ix0; ix <= ix1; ++ix)
            m_walk[(size_t)index(ix, iz)] = 0;
}

void NavGrid::stampDisc(const Vec3& center, float radius, float inflate) {
    if (m_nx <= 0) return;
    const float r = std::max(radius + inflate, 0.0f);
    const float r2 = r * r;
    int ix0, iz0, ix1, iz1;
    if (!worldToCell(Vec3(center.x - r, 0.0f, center.z - r), ix0, iz0)) {
        ix0 = 0; iz0 = 0;
        worldToCell(center, ix0, iz0);
        ix0 = std::max(0, ix0 - (int)std::ceil(r / m_cell) - 1);
        iz0 = std::max(0, iz0 - (int)std::ceil(r / m_cell) - 1);
    }
    if (!worldToCell(Vec3(center.x + r, 0.0f, center.z + r), ix1, iz1)) {
        ix1 = m_nx - 1; iz1 = m_nz - 1;
    }
    if (ix0 > ix1) std::swap(ix0, ix1);
    if (iz0 > iz1) std::swap(iz0, iz1);
    ix0 = std::max(0, ix0); ix1 = std::min(m_nx - 1, ix1);
    iz0 = std::max(0, iz0); iz1 = std::min(m_nz - 1, iz1);
    for (int iz = iz0; iz <= iz1; ++iz) {
        for (int ix = ix0; ix <= ix1; ++ix) {
            const Vec3 c = cellCenter(ix, iz);
            const float dx = c.x - center.x;
            const float dz = c.z - center.z;
            if (dx * dx + dz * dz <= r2)
                m_walk[(size_t)index(ix, iz)] = 0;
        }
    }
}

void NavGrid::stampSolid(const Vec3& center, const Vec3& half, float inflate) {
    if (!bodyBlocks(center, half)) return;
    stampBox(center, half, inflate);
}

bool NavGrid::lineClear(int x0, int z0, int x1, int z1) const {
    if (!walkable(x0, z0) || !walkable(x1, z1)) return false;
    const int dx = std::abs(x1 - x0);
    const int dz = std::abs(z1 - z0);
    const Vec3 a = cellCenter(x0, z0);
    const Vec3 b = cellCenter(x1, z1);
    const float dist = lengthXZ(b - a);
    const int steps = std::max(dx + dz, std::max(1, (int)std::ceil(dist / (m_cell * 0.45f))));
    int px = x0, pz = z0;
    for (int i = 0; i <= steps; ++i) {
        const float t = (float)i / (float)steps;
        const Vec3 p = lerp(a, b, t);
        int ix = 0, iz = 0;
        if (!worldToCell(p, ix, iz) || !walkable(ix, iz)) return false;
        if (ix != px && iz != pz) {
            if (!walkable(ix, pz) || !walkable(px, iz)) return false;
        }
        px = ix;
        pz = iz;
    }
    return true;
}

bool NavGrid::lineClearWorld(const Vec3& a, const Vec3& b) const {
    int ax, az, bx, bz;
    if (!worldToCell(a, ax, az) || !worldToCell(b, bx, bz)) return false;
    return lineClear(ax, az, bx, bz);
}

bool NavGrid::closestWalkable(const Vec3& p, int& ox, int& oz, int maxCells) const {
    int ix = 0, iz = 0;
    if (!worldToCell(p, ix, iz)) {
        const float gx1 = m_origin.x + m_cell * (float)m_nx - 1e-3f;
        const float gz1 = m_origin.z + m_cell * (float)m_nz - 1e-3f;
        const Vec3 q(clampf(p.x, m_origin.x, gx1), 0.0f, clampf(p.z, m_origin.z, gz1));
        if (!worldToCell(q, ix, iz)) return false;
    }
    if (walkable(ix, iz)) { ox = ix; oz = iz; return true; }

    const int lim = std::max(1, maxCells);
    float best = 1e18f;
    bool found = false;
    for (int r = 1; r <= lim; ++r) {
        for (int dz = -r; dz <= r; ++dz) {
            for (int dx = -r; dx <= r; ++dx) {
                if (std::max(std::abs(dx), std::abs(dz)) != r) continue;
                const int x = ix + dx, z = iz + dz;
                if (!walkable(x, z)) continue;
                const float d = (float)(dx * dx + dz * dz);
                if (d < best) { best = d; ox = x; oz = z; found = true; }
            }
        }
        if (found) return true;
    }
    return false;
}

void NavGrid::smoothPath(NavPath& path) const {
    if (path.pts.size() < 3) return;
    std::vector<Vec3> sm;
    sm.reserve(path.pts.size());
    sm.push_back(path.pts[0]);
    size_t i = 0;
    while (i + 1 < path.pts.size()) {
        size_t best = i + 1;
        for (size_t j = path.pts.size() - 1; j > i + 1; --j) {
            if (lineClearWorld(path.pts[i], path.pts[j])) { best = j; break; }
        }
        sm.push_back(path.pts[best]);
        i = best;
    }
    path.pts.swap(sm);
}

bool NavGrid::findPath(const Vec3& start, const Vec3& goal, NavPath& out,
                       bool smooth) const {
    out.clear();
    if (m_nx <= 0) return false;

    int sx, sz, gx, gz;
    if (!closestWalkable(start, sx, sz, 8)) return false;
    if (!closestWalkable(goal,  gx, gz, 8)) return false;

    if (sx == gx && sz == gz) {
        out.pts.push_back(start);
        if (lengthXZ(goal - start) > 0.04f) out.pts.push_back(goal);
        return true;
    }

    const int N = m_nx * m_nz;
    std::vector<float> gsc((size_t)N, 1e18f);
    std::vector<int> parent((size_t)N, -1);
    std::vector<uint8_t> closed((size_t)N, 0);

    const int sIdx = index(sx, sz);
    const int gIdx = index(gx, gz);
    gsc[(size_t)sIdx] = 0.0f;

    auto heur = [&](int x, int z) {
        const int dx = std::abs(x - gx);
        const int dz = std::abs(z - gz);
        const int mn = (dx < dz) ? dx : dz;
        const int mx = (dx < dz) ? dz : dx;
        return (float)(mx - mn) + (float)mn * kSqrt2;
    };

    using Node = std::pair<float, int>;
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;
    open.push(Node(heur(sx, sz), sIdx));

    static const int kOx[8] = {  1, -1,  0,  0,  1,  1, -1, -1 };
    static const int kOz[8] = {  0,  0,  1, -1,  1, -1,  1, -1 };
    static const float kC[8] = { 1, 1, 1, 1, kSqrt2, kSqrt2, kSqrt2, kSqrt2 };

    int found = -1;
    int expanded = 0;
    const int kMaxExp = N + 8;
    while (!open.empty() && expanded < kMaxExp) {
        const Node top = open.top();
        open.pop();
        const int i = top.second;
        if (closed[(size_t)i]) continue;
        closed[(size_t)i] = 1;
        ++expanded;
        if (i == gIdx) { found = i; break; }

        const int x = i % m_nx;
        const int z = i / m_nx;
        for (int k = 0; k < 8; ++k) {
            const int nx = x + kOx[k];
            const int nz = z + kOz[k];
            if (!walkable(nx, nz)) continue;
            if (k >= 4 && (!walkable(nx, z) || !walkable(x, nz))) continue;
            const int j = index(nx, nz);
            if (closed[(size_t)j]) continue;
            const float ng = gsc[(size_t)i] + kC[k];
            if (ng + 1e-4f >= gsc[(size_t)j]) continue;
            gsc[(size_t)j] = ng;
            parent[(size_t)j] = i;
            open.push(Node(ng + heur(nx, nz), j));
        }
    }
    if (found < 0) return false;

    std::vector<int> cells;
    for (int i = found; i >= 0; i = parent[(size_t)i])
        cells.push_back(i);
    std::reverse(cells.begin(), cells.end());

    out.pts.push_back(start);
    for (size_t k = 1; k + 1 < cells.size(); ++k) {
        const int i = cells[k];
        out.pts.push_back(cellCenter(i % m_nx, i / m_nx));
    }
    out.pts.push_back(goal);
    if (smooth) smoothPath(out);
    return !out.empty();
}

namespace {

float dotXZ(const Vec3& a, const Vec3& b) { return a.x * b.x + a.z * b.z; }

Vec3 projectSeg(const Vec3& a, const Vec3& b, const Vec3& p, float& t) {
    const Vec3 ab(b.x - a.x, 0.0f, b.z - a.z);
    const float L2 = dotXZ(ab, ab);
    if (L2 < 1e-8f) { t = 0.0f; return Vec3(a.x, 0.0f, a.z); }
    t = clampf(dotXZ(Vec3(p.x - a.x, 0.0f, p.z - a.z), ab) / L2, 0.0f, 1.0f);
    return Vec3(a.x + ab.x * t, 0.0f, a.z + ab.z * t);
}

} // namespace

void NavFollow::clear() {
    m_path.clear();
    m_i = 0;
    m_done = true;
}

void NavFollow::setPath(const NavPath& p) {
    m_path = p;
    m_i = 0;
    m_done = p.pts.size() < 2;
}

Vec3 NavFollow::lookPoint(const Vec3& pos) const {
    if (m_path.pts.empty()) return pos;
    if (m_path.count() == 1 || m_i >= m_path.count() - 1)
        return m_path.pts.back();

    // Closest point on the remaining polyline, then walk `lookAhead` metres
    // forward from there. Going back to a corner we have already passed is
    // what used to pin a body on the first bend.
    float best = 1e18f;
    int   seg = m_i;
    Vec3  on(pos.x, 0.0f, pos.z);
    const int last = m_path.count() - 1;
    for (int i = m_i; i < last; ++i) {
        float t = 0.0f;
        const Vec3 q = projectSeg(m_path.pts[(size_t)i], m_path.pts[(size_t)i + 1], pos, t);
        const float d = lengthXZ(q - pos);
        if (d < best) { best = d; seg = i; on = q; }
    }

    float need = std::max(lookAhead, 0.05f);
    Vec3 cur = on;
    {
        const Vec3 b = m_path.pts[(size_t)seg + 1];
        const Vec3 d(b.x - cur.x, 0.0f, b.z - cur.z);
        const float L = lengthXZ(d);
        if (L > need) return cur + d * (need / L);
        need -= L;
        cur = b;
    }
    for (int i = seg + 2; i <= last && need > 0.0f; ++i) {
        const Vec3 d = m_path.pts[(size_t)i] - cur;
        const float L = lengthXZ(d);
        if (L > need) return cur + d * (need / L);
        need -= L;
        cur = m_path.pts[(size_t)i];
    }
    return m_path.pts.back();
}

Vec3 NavFollow::steer(const Vec3& pos) {
    if (m_done || m_path.pts.empty()) return Vec3();
    const Vec3 last = m_path.pts.back();
    if (lengthXZ(last - pos) <= arriveR) {
        m_done = true;
        return Vec3();
    }

    // Consume corners we have reached or passed. Passing is a dot: if the
    // body is on the outgoing side of the corner, the corner is behind it.
    while (m_i + 1 < m_path.count()) {
        const Vec3 wp = m_path.pts[(size_t)m_i];
        if (lengthXZ(wp - pos) <= waypointR) { ++m_i; continue; }
        if (m_i + 1 < m_path.count()) {
            const Vec3 nxt = m_path.pts[(size_t)m_i + 1];
            const Vec3 out(nxt.x - wp.x, 0.0f, nxt.z - wp.z);
            const Vec3 rel(pos.x - wp.x, 0.0f, pos.z - wp.z);
            if (dotXZ(out, out) > 1e-6f && dotXZ(rel, out) > 0.0f &&
                lengthXZ(rel) > waypointR * 0.35f) {
                ++m_i;
                continue;
            }
        }
        break;
    }

    const Vec3 tgt = lookPoint(pos);
    Vec3 d(tgt.x - pos.x, 0.0f, tgt.z - pos.z);
    float L = lengthXZ(d);
    if (L < 1e-4f) {
        d = Vec3(last.x - pos.x, 0.0f, last.z - pos.z);
        L = lengthXZ(d);
        if (L < 1e-4f) return Vec3();
    }
    return d * (1.0f / L);
}

float NavFollow::remaining(const Vec3& pos) const {
    if (m_done || m_path.pts.empty()) return 0.0f;
    float s = 0.0f;
    Vec3 cur = pos;
    for (int i = m_i; i < m_path.count(); ++i) {
        s += lengthXZ(m_path.pts[(size_t)i] - cur);
        cur = m_path.pts[(size_t)i];
    }
    return s;
}

} // namespace pm
