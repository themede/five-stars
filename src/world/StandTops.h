// =============================================================================
//  StandTops.h - what a person can stand on besides the ground and the roads.
//
//  A solid box is a wall to someone beside it and a floor to someone on top of it.
//  This keeps the tops of every fixed box of the district in a grid, so "what is
//  under these feet" is a look into one cell however many boxes there are. Stairs
//  are boxes one after another: a top within a step's reach is climbed.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"

namespace pm {

class StandTops {
public:
    // The most a body lifts its feet without climbing. Two steps of a stair are in
    // reach of a body's width at once, so this is a little over two rises.
    static constexpr float kStep = 0.45f;

    void clear();
    void add(const Vec3& centre, const Vec3& half, bool stand = true);
    // Below the pavement: where it is cut away, and the stretches with rooms under it.
    struct Area { float x0, z0, x1, z1; };
    void addCut(const Area& a) { m_cuts.push_back(a); }
    void addVault(const Area& a) { m_vaults.push_back(a); }
    // Nothing of the ground itself is under a body whose feet are at y.
    bool noGround(float x, float z, float y) const {
        for (const Area& a : m_cuts) if (x > a.x0 && x < a.x1 && z > a.z0 && z < a.z1) return true;
        if (y > -0.6f) return false;
        for (const Area& a : m_vaults) if (x > a.x0 && x < a.x1 && z > a.z0 && z < a.z1) return true;
        return false;
    }
    // Is there something solid at height y between two places close together?
    bool wallBetween(float x0, float z0, float x1, float z1, float y) const;
    bool empty() const { return m_boxes.empty(); }
    size_t count() const { return m_boxes.size(); }
    // The highest top at (x, z) no higher than maxY; false when there is none.
    bool below(float x, float z, float maxY, float& y) const;

private:
    struct Box { float x0, z0, x1, z1, bottom, top; bool stand; };
    const std::vector<uint32_t>* at(float x, float z) const;
    struct Cell { int32_t x, z; std::vector<uint32_t> boxes; };
    static constexpr float kCell = 8.0f;
    static size_t hash(int32_t x, int32_t z) {
        return ((uint32_t)x * 73856093u ^ (uint32_t)z * 19349663u) & (kBuckets - 1);
    }
    static constexpr size_t kBuckets = 1u << 14;
    std::vector<Area> m_cuts, m_vaults;
    std::vector<Box> m_boxes;
    std::vector<std::vector<Cell>> m_table;
};

} // namespace pm
