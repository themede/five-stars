// relief_walk.h - NyWalker on the hills: can a person get there when the ground climbs?
// The ground is what is underfoot in the game (Land::floorAt), the solids are the lifted ones,
// and a step is the game's (StandTops::kStep): higher is a wall. With `lifted` false the same
// walk over the flat plan, to tell a door the hill has shut from one that never opened.
#pragma once
#include "../src/world/LandHeight.h"
#include "../src/world/NyDetail.h"
#include "../src/world/NyRelief.h"
#include "../src/world/StandTops.h"
#include <algorithm>
#include <cmath>
#include <deque>
#include <vector>

namespace pm {

class ReliefWalker {
public:
    static constexpr float kCell = 0.2f, kStep = StandTops::kStep, kTall = 1.75f, kWide = 0.22f;

    // `plan`: solids where the flat plan has them. `cuts`: holes in the pavement.
    ReliefWalker(const std::vector<NewYork::Solid>& plan, const std::vector<NyRect>& cuts, const Vec3& lo, const Vec3& hi, bool lifted)
        : m_lo(lo), m_hi(hi), m_lifted(lifted), m_cuts(cuts) {
        for (const NewYork::Solid& s : plan) {
            if (s.center.x + s.half.x < lo.x || s.center.x - s.half.x > hi.x || s.center.z + s.half.z < lo.z || s.center.z - s.half.z > hi.z) continue;
            if (lifted) NyRelief::lift(s, m_solids); else m_solids.push_back(s);
        }
        m_w = (int)((hi.x - lo.x) / kCell) + 1; m_h = (int)((hi.z - lo.z) / kCell) + 1;
        m_at.resize((size_t)(m_w * m_h)); m_seen.resize(m_at.size());
        const float r = kWide + kCell;
        for (int i = 0; i < (int)m_solids.size(); ++i) {
            const NewYork::Solid& s = m_solids[(size_t)i];
            const int x0 = std::max(0, (int)((s.center.x - s.half.x - r - lo.x) / kCell)), x1 = std::min(m_w - 1, (int)((s.center.x + s.half.x + r - lo.x) / kCell) + 1);
            const int z0 = std::max(0, (int)((s.center.z - s.half.z - r - lo.z) / kCell)), z1 = std::min(m_h - 1, (int)((s.center.z + s.half.z + r - lo.z) / kCell) + 1);
            for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x) m_at[(size_t)(z * m_w + x)].push_back(i);
        }
    }

    float ground(float x, float z) const { return m_lifted ? Land::floorAt(x, z) : 0.0f; }

    // Everywhere a walk from here leads, starting on the ground. How many places that is.
    int flood(float fx, float fz) {
        for (auto& s : m_seen) s.clear();
        std::deque<std::pair<int, float>> open;
        int count = 0;
        auto visit = [&](int c, float y) {
            for (float s : m_seen[(size_t)c]) if (std::fabs(s - y) < 0.05f) return;
            m_seen[(size_t)c].push_back(y);
            open.push_back({ c, y });
            ++count;
        };
        const int cx = (int)((fx - m_lo.x) / kCell), cz = (int)((fz - m_lo.z) / kCell);
        float y;
        if (!stand(cx, cz, ground(fx, fz), y)) return 0;
        visit(cz * m_w + cx, y);
        while (!open.empty()) {
            const std::pair<int, float> at = open.front();
            open.pop_front();
            const int x = at.first % m_w, z = at.first / m_w;
            static const int dx[4] = { 1, -1, 0, 0 }, dz[4] = { 0, 0, 1, -1 };
            for (int k = 0; k < 4; ++k)
                if (stand(x + dx[k], z + dz[k], at.second, y)) visit((z + dz[k]) * m_w + x + dx[k], y);
        }
        return count;
    }
    // `p` where it really is: lifted when the walk is.
    bool reached(const Vec3& p, float loose = 0.3f) const {
        const int r = std::max(1, (int)(loose / kCell)), cx = (int)((p.x - m_lo.x) / kCell), cz = (int)((p.z - m_lo.z) / kCell);
        for (int z = std::max(0, cz - r); z <= std::min(m_h - 1, cz + r); ++z)
            for (int x = std::max(0, cx - r); x <= std::min(m_w - 1, cx + r); ++x)
                for (float s : m_seen[(size_t)(z * m_w + x)]) if (std::fabs(s - p.y) < 0.16f) return true;
        return false;
    }

private:
    // The floor under a cell for feet at height `h`, if a body fits over it.
    bool stand(int cx, int cz, float h, float& y) const {
        if (cx < 0 || cz < 0 || cx >= m_w || cz >= m_h) return false;
        const float x = m_lo.x + kCell * ((float)cx + 0.5f), z = m_lo.z + kCell * ((float)cz + 0.5f);
        const std::vector<int>& near_ = m_at[(size_t)(cz * m_w + cx)];
        y = ground(x, z);
        for (const NyRect& c : m_cuts) if (c.has(x, z)) y = -1e9f;
        for (int i : near_) {
            const NewYork::Solid& s = m_solids[(size_t)i];
            const float top = s.center.y + s.half.y;
            if (std::fabs(x - s.center.x) <= s.half.x && std::fabs(z - s.center.z) <= s.half.z && top <= h + kStep) y = std::max(y, top);
        }
        if (y < h - kStep || y > h + kStep) return false;
        for (int i : near_) {
            const NewYork::Solid& s = m_solids[(size_t)i];
            if (std::fabs(x - s.center.x) > s.half.x + kWide || std::fabs(z - s.center.z) > s.half.z + kWide) continue;
            if (s.center.y + s.half.y > y + kStep + 0.02f && s.center.y - s.half.y < y + kTall) return false;
        }
        return true;
    }
    Vec3 m_lo, m_hi;
    bool m_lifted;
    int m_w = 0, m_h = 0;
    const std::vector<NyRect>& m_cuts;
    std::vector<NewYork::Solid> m_solids;
    std::vector<std::vector<int>> m_at;
    std::vector<std::vector<float>> m_seen;
};

} // namespace pm
