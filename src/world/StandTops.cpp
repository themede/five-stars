#include "StandTops.h"
#include <algorithm>
#include <cmath>

namespace pm {

void StandTops::clear() {
    m_boxes.clear();
    m_table.clear();
    m_cuts.clear();
    m_vaults.clear();
}

void StandTops::add(const Vec3& c, const Vec3& h, bool stand) {
    if (!(h.x > 0.0f) || !(h.z > 0.0f)) return;
    if (m_table.empty()) m_table.resize(kBuckets);
    const Box b{ c.x - h.x, c.z - h.z, c.x + h.x, c.z + h.z, c.y - h.y, c.y + h.y, stand };
    const uint32_t id = (uint32_t)m_boxes.size();
    m_boxes.push_back(b);
    const auto at = [](float v) { return (int32_t)std::floor(v / kCell); };
    for (int32_t z = at(b.z0); z <= at(b.z1); ++z)
        for (int32_t x = at(b.x0); x <= at(b.x1); ++x) {
            std::vector<Cell>& row = m_table[hash(x, z)];
            Cell* cell = nullptr;
            for (Cell& k : row) if (k.x == x && k.z == z) cell = &k;
            if (!cell) { row.push_back({ x, z, {} }); cell = &row.back(); }
            cell->boxes.push_back(id);
        }
}

const std::vector<uint32_t>* StandTops::at(float x, float z) const {
    if (m_table.empty()) return nullptr;
    const int32_t cx = (int32_t)std::floor(x / kCell), cz = (int32_t)std::floor(z / kCell);
    for (const Cell& k : m_table[hash(cx, cz)]) if (k.x == cx && k.z == cz) return &k.boxes;
    return nullptr;
}

bool StandTops::below(float x, float z, float maxY, float& y) const {
    const std::vector<uint32_t>* here = at(x, z);
    if (!here) return false;
    bool found = false;
    for (uint32_t id : *here) {
        const Box& b = m_boxes[id];
        if (!b.stand || x < b.x0 || x > b.x1 || z < b.z0 || z > b.z1 || b.top > maxY) continue;
        if (found && b.top <= y) continue;
        y = b.top;
        found = true;
    }
    return found;
}

bool StandTops::wallBetween(float x0, float z0, float x1, float z1, float y) const {
    const float len = std::sqrt((x1 - x0) * (x1 - x0) + (z1 - z0) * (z1 - z0));
    if (!(len < 8.0f)) return false;                 // not a body's length: not asked for
    const int n = std::max(1, (int)std::ceil(len / 0.04f));
    for (int i = 0; i <= n; ++i) {
        const float t = (float)i / (float)n, x = x0 + (x1 - x0) * t, z = z0 + (z1 - z0) * t;
        const std::vector<uint32_t>* here = at(x, z);
        if (!here) continue;
        for (uint32_t id : *here) {
            const Box& b = m_boxes[id];
            if (b.bottom < y && b.top > y && x >= b.x0 && x <= b.x1 && z >= b.z0 && z <= b.z1) return true;
        }
    }
    return false;
}

} // namespace pm
