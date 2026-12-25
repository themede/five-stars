// =============================================================================
//  TowerNav.h - the way through a storey, for the people in it.
//
//  A grid of the floor made from the storey's solids on the thread that built them:
//  where a body fits, and which room each place is in. path() is A* over it with the
//  corners cut where nothing is in the way, so that nobody walks along the squares.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../world/NyTowerStorey.h"

namespace pm {

class TowerNav {
public:
    static constexpr float kCell = .30f;
    void build(const TowerStorey& s);
    bool empty() const { return m_free.empty(); }
    bool open(const Vec3& p) const;
    // The nearest place a body fits, within `reach` metres; false: none.
    bool nearest(const Vec3& p, float reach, Vec3& out) const;
    // From a to b, both ends as given, the bends between them. false: there is no way.
    bool path(const Vec3& a, const Vec3& b, std::vector<Vec3>& out);
    bool sees(const Vec3& a, const Vec3& b) const;          // a body could walk straight
    int  cells() const { return m_w * m_h; }
private:
    int  cx(float x) const { return (int)std::floor((x - m_x0) / kCell); }
    int  cz(float z) const { return (int)std::floor((z - m_z0) / kCell); }
    Vec3 mid(int c) const { return Vec3(m_x0 + ((float)(c % m_w) + .5f) * kCell, m_y, m_z0 + ((float)(c / m_w) + .5f) * kCell); }
    int  snap(const Vec3& p, float reach) const;
    float m_x0 = 0, m_z0 = 0, m_y = 0;
    int   m_w = 0, m_h = 0;
    std::vector<uint8_t> m_free;                            // 0 blocked, 1 a body fits, 2 with room to spare, 9 fits but is cut off
    // Kept between searches: clearing eight thousand cells costs more than finding a way.
    std::vector<uint32_t> m_stamp;
    std::vector<float>    m_cost;
    std::vector<int>      m_from;
    uint32_t              m_run = 0;
};

} // namespace pm
