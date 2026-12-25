// See TowerNav.h.
#include "TowerNav.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace pm {

static constexpr uint8_t kIsle = 9;                          // a body fits, but no way leads there

void TowerNav::build(const TowerStorey& s) {
    const TowerAt& t = towers()[(size_t)s.tower];
    m_x0 = t.at.x0 - .6f; m_z0 = t.at.z0 - .6f; m_y = s.y;
    m_w = (int)((t.at.x1 - t.at.x0 + 1.2f) / kCell) + 1; m_h = (int)((t.at.z1 - t.at.z0 + 1.2f) / kCell) + 1;
    m_free.assign((size_t)(m_w * m_h), 0);
    // Only inside rooms: a storey smaller than the ground floor has no floor beyond its walls.
    for (const TowerRoom& r : s.places)
        for (int z = std::max(0, cz(r.lo.z)); z <= std::min(m_h - 1, cz(r.hi.z)); ++z)
            for (int x = std::max(0, cx(r.lo.x)); x <= std::min(m_w - 1, cx(r.hi.x)); ++x) m_free[(size_t)(z * m_w + x)] = 2;
    for (const TowerDoor& d : s.doors) {                       // the thickness of the wall in a doorway is in no room
        const Vec3 m = d.middle();
        for (float a = -.45f; a <= .45f; a += .15f) { const int x = cx(m.x + d.into.x * a), z = cz(m.z + d.into.z * a); if (x >= 0 && z >= 0 && x < m_w && z < m_h) m_free[(size_t)(z * m_w + x)] = 2; }
    }
    auto mark = [&](const NewYork::Solid& b, float grow, uint8_t to) {
        const float x0 = b.center.x - b.half.x - grow, x1 = b.center.x + b.half.x + grow, z0 = b.center.z - b.half.z - grow, z1 = b.center.z + b.half.z + grow;
        for (int z = std::max(0, cz(z0)); z <= std::min(m_h - 1, cz(z1)); ++z)
            for (int x = std::max(0, cx(x0)); x <= std::min(m_w - 1, cx(x1)); ++x) {
                const Vec3 p = mid(z * m_w + x);
                if (p.x > x0 && p.x < x1 && p.z > z0 && p.z < z1) { uint8_t& c = m_free[(size_t)(z * m_w + x)]; c = std::min(c, to); }
            }
    };
    for (const NewYork::Solid& b : s.rooms.solids) {
        if (b.center.y + b.half.y < s.y + .24f || b.center.y - b.half.y > s.y + 1.7f) continue;
        mark(b, .40f, 1);
        mark(b, .20f, 0);
    }
    // A gap between two rows of chairs where a body fits but which it cannot get out of is no floor:
    // whoever sits there starts from the aisle. Only small ones; a sealed room stays what it is.
    std::vector<uint8_t> seen(m_free.size(), 0);
    std::vector<int> isle;
    for (int c = 0; c < (int)m_free.size(); ++c) {
        if (!m_free[(size_t)c] || seen[(size_t)c]) continue;
        isle.assign(1, c); seen[(size_t)c] = 1;
        for (size_t i = 0; i < isle.size(); ++i) {
            const int x = isle[i] % m_w, z = isle[i] / m_w;
            const int by[4] = { x > 0 ? isle[i] - 1 : -1, x + 1 < m_w ? isle[i] + 1 : -1, z > 0 ? isle[i] - m_w : -1, z + 1 < m_h ? isle[i] + m_w : -1 };
            for (int n : by) if (n >= 0 && m_free[(size_t)n] && !seen[(size_t)n]) { seen[(size_t)n] = 1; isle.push_back(n); }
        }
        if (isle.size() < 40) for (int n : isle) m_free[(size_t)n] = kIsle;
    }
    m_stamp.assign(m_free.size(), 0); m_cost.assign(m_free.size(), 0); m_from.assign(m_free.size(), -1);
    m_run = 0;
}

bool TowerNav::open(const Vec3& p) const {
    const int x = cx(p.x), z = cz(p.z);
    return x >= 0 && z >= 0 && x < m_w && z < m_h && m_free[(size_t)(z * m_w + x)] > 0;
}
int TowerNav::snap(const Vec3& p, float reach) const {
    const int r = (int)(reach / kCell) + 1, px = cx(p.x), pz = cz(p.z);
    int best = -1;
    float gap = reach * reach;
    for (int z = std::max(0, pz - r); z <= std::min(m_h - 1, pz + r); ++z)
        for (int x = std::max(0, px - r); x <= std::min(m_w - 1, px + r); ++x) {
            const int c = z * m_w + x;
            if (!m_free[(size_t)c] || m_free[(size_t)c] == kIsle) continue;
            const Vec3 m = mid(c);
            const float d = sq(m.x - p.x) + sq(m.z - p.z);
            if (d < gap) { gap = d; best = c; }
        }
    return best;
}
bool TowerNav::nearest(const Vec3& p, float reach, Vec3& out) const {
    if (m_free.empty()) return false;
    const int c = snap(p, reach);
    if (c < 0) return false;
    out = mid(c);
    return true;
}
bool TowerNav::sees(const Vec3& a, const Vec3& b) const {
    const float len = std::sqrt(sq(b.x - a.x) + sq(b.z - a.z));
    const int n = std::max(1, (int)(len / (.5f * kCell)));
    for (int i = 0; i <= n; ++i) if (!open(lerp(a, b, (float)i / (float)n))) return false;
    return true;
}

bool TowerNav::path(const Vec3& a, const Vec3& b, std::vector<Vec3>& out) {
    out.clear();
    if (m_free.empty()) return false;
    int from = snap(a, 1.6f), to = snap(b, 1.6f);
    if (from < 0) from = snap(a, 3.0f);                         // the middle of a row of seats
    if (to < 0) to = snap(b, 3.0f);
    if (from < 0 || to < 0) return false;
    if (++m_run == 0) { std::fill(m_stamp.begin(), m_stamp.end(), 0u); m_run = 1; }
    using Open = std::pair<float, int>;
    std::priority_queue<Open, std::vector<Open>, std::greater<Open>> open_;
    const int tx = to % m_w, tz = to / m_w;
    auto left = [&](int c) { const float dx = (float)std::abs(c % m_w - tx), dz = (float)std::abs(c / m_w - tz); return std::max(dx, dz) + .414f * std::min(dx, dz); };
    m_stamp[(size_t)from] = m_run; m_cost[(size_t)from] = 0; m_from[(size_t)from] = -1;
    open_.push({ left(from), from });
    bool found = from == to;
    while (!open_.empty() && !found) {
        const auto [f, c] = open_.top();
        open_.pop();
        if (f > m_cost[(size_t)c] + left(c) + .01f) continue;      // an older, longer way here
        if (c == to) { found = true; break; }
        const int x = c % m_w, z = c / m_w;
        for (int dz = -1; dz <= 1; ++dz) for (int dx = -1; dx <= 1; ++dx) {
            if (!dx && !dz) continue;
            const int nx = x + dx, nz = z + dz;
            if (nx < 0 || nz < 0 || nx >= m_w || nz >= m_h) continue;
            const int n = nz * m_w + nx;
            if (!m_free[(size_t)n] || (dx && dz && (!m_free[(size_t)(z * m_w + nx)] || !m_free[(size_t)(nz * m_w + x)]))) continue;
            const float g = m_cost[(size_t)c] + (dx && dz ? 1.414f : 1.0f) * (m_free[(size_t)n] == 2 ? 1.0f : 1.8f);
            if (m_stamp[(size_t)n] == m_run && g >= m_cost[(size_t)n] - 1e-4f) continue;
            m_stamp[(size_t)n] = m_run; m_cost[(size_t)n] = g; m_from[(size_t)n] = c;
            open_.push({ g + left(n), n });
        }
    }
    if (!found) return false;
    std::vector<Vec3> way;
    for (int c = to; c >= 0; c = m_from[(size_t)c]) way.push_back(mid(c));
    std::reverse(way.begin(), way.end());
    // Straight wherever a body could go straight.
    size_t at = 0;
    out.push_back(a);
    while (at + 1 < way.size()) {
        size_t k = std::min(way.size() - 1, at + 40);
        while (k > at + 1 && !sees(way[at], way[k])) --k;
        out.push_back(way[k]);
        at = k;
    }
    if (out.size() > 1 && lengthXZ(out.back() - b) < 1.0f) out.back() = b; else out.push_back(b);
    for (Vec3& p : out) p.y = m_y;
    return true;
}

} // namespace pm
