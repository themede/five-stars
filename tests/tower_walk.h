// tower_walk.h - where a body can get to among the solids of one or two storeys: a flood
// over their tops, a stride at a time. Doors count as open, lifts as shut.
#pragma once
#include "../src/world/NyTowerStorey.h"
#include <cmath>
#include <deque>
#include <vector>

namespace pm {
class TowerWalker {
public:
    static constexpr float kCell = .2f, kStep = .205f, kTall = 1.75f, kWide = .21f;
    TowerWalker(const Vec3& lo, const Vec3& hi) : m_lo(lo) {
        m_w = (int)((hi.x - lo.x) / kCell) + 1; m_h = (int)((hi.z - lo.z) / kCell) + 1;
        m_at.resize((size_t)(m_w * m_h)); m_seen.resize(m_at.size());
    }
    void add(const std::vector<NewYork::Solid>& all) {
        for (const NewYork::Solid& s : all) {
            const int id = (int)m_solids.size();
            m_solids.push_back(s);
            const int x0 = std::max(0, cx(s.center.x - s.half.x - kWide - kCell)), x1 = std::min(m_w - 1, cx(s.center.x + s.half.x + kWide + kCell));
            const int z0 = std::max(0, cz(s.center.z - s.half.z - kWide - kCell)), z1 = std::min(m_h - 1, cz(s.center.z + s.half.z + kWide + kCell));
            for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x) m_at[(size_t)(z * m_w + x)].push_back(id);
        }
    }
    int flood(const Vec3& from) {
        for (auto& s : m_seen) s.clear();
        std::deque<std::pair<int, float>> open;
        int n = 0;
        auto visit = [&](int c, float y) {
            float f;
            if (!stand(c, y, f)) return;
            for (float o : m_seen[(size_t)c]) if (std::fabs(o - f) < .1f) return;
            m_seen[(size_t)c].push_back(f);
            open.push_back({ c, f });
            ++n;
        };
        // A start between two cells: the nearest that holds a body.
        for (int r = 0; r < 4 && open.empty(); ++r)
            for (int dz = -r; dz <= r; ++dz) for (int dx = -r; dx <= r; ++dx) {
                const int x = cx(from.x) + dx, z = cz(from.z) + dz;
                if (open.empty() && x >= 0 && z >= 0 && x < m_w && z < m_h) visit(z * m_w + x, from.y);
            }
        while (!open.empty()) {
            const auto [c, y] = open.front();
            open.pop_front();
            const int x = c % m_w, z = c / m_w;
            if (x > 0) visit(c - 1, y);
            if (x + 1 < m_w) visit(c + 1, y);
            if (z > 0) visit(c - m_w, y);
            if (z + 1 < m_h) visit(c + m_w, y);
        }
        return n;
    }
    bool reached(const Vec3& p, float within) const {
        const int r = (int)(within / kCell) + 1;
        for (int dz = -r; dz <= r; ++dz) for (int dx = -r; dx <= r; ++dx) {
            const int x = cx(p.x) + dx, z = cz(p.z) + dz;
            if (x < 0 || z < 0 || x >= m_w || z >= m_h) continue;
            const float ex = px(x) - p.x, ez = pz(z) - p.z;
            if (ex * ex + ez * ez > within * within) continue;
            for (float y : m_seen[(size_t)(z * m_w + x)]) if (std::fabs(y - p.y) < .3f) return true;
        }
        return false;
    }
    // How much of a rectangle's floor was reached, in square metres.
    float area(const Vec3& lo, const Vec3& hi) const {
        int n = 0;
        for (int z = std::max(0, cz(lo.z)); z <= std::min(m_h - 1, cz(hi.z)); ++z) for (int x = std::max(0, cx(lo.x)); x <= std::min(m_w - 1, cx(hi.x)); ++x)
            for (float y : m_seen[(size_t)(z * m_w + x)]) if (y > lo.y - .3f && y < hi.y - 1) { ++n; break; }
        return (float)n * kCell * kCell;
    }
private:
    int cx(float x) const { return (int)std::floor((x - m_lo.x) / kCell); }
    int cz(float z) const { return (int)std::floor((z - m_lo.z) / kCell); }
    float px(int x) const { return m_lo.x + ((float)x + .5f) * kCell; }
    float pz(int z) const { return m_lo.z + ((float)z + .5f) * kCell; }
    bool stand(int c, float y, float& f) const {
        const float x = px(c % m_w), z = pz(c / m_w);
        f = -1e9f;
        for (int i : m_at[(size_t)c]) {
            const NewYork::Solid& s = m_solids[(size_t)i];
            const float top = s.center.y + s.half.y;
            if (top > y + kStep || top < f) continue;
            if (std::fabs(x - s.center.x) < s.half.x + .06f && std::fabs(z - s.center.z) < s.half.z + .06f) f = top;
        }
        if (f < y - kStep) return false;
        for (int i : m_at[(size_t)c]) {
            const NewYork::Solid& s = m_solids[(size_t)i];
            if (s.center.y + s.half.y < f + kStep + .01f || s.center.y - s.half.y > f + kTall) continue;
            if (std::fabs(x - s.center.x) < s.half.x + kWide && std::fabs(z - s.center.z) < s.half.z + kWide) return false;
        }
        return true;
    }
    Vec3 m_lo;
    int  m_w = 0, m_h = 0;
    std::vector<NewYork::Solid> m_solids;
    std::vector<std::vector<int>> m_at;
    std::vector<std::vector<float>> m_seen;
};
}
