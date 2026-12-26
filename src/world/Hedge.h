// =============================================================================
//  Hedge.h - clipped hedges with leaves on them.
//
//  Say where they stand, create() once, and they are made on the card: a lumpy
//  dark hull and, near enough to be told apart, the leaves standing out of it.
//  Nothing is stored but one line per two metres of hedge. shaders/hedge.hlsl.
//
//  They hang on the grass for its light, its wind and the masks of the ground,
//  so a GrassField has to be there first and to be updated before this.
//
//  Units: metres. Same left-handed coords as the rest.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {

class GrassField;
class Renderer;

class HedgeField {
public:
    HedgeField() = default;
    ~HedgeField() { release(); }
    HedgeField(const HedgeField&) = delete;
    HedgeField& operator=(const HedgeField&) = delete;

    // From a to b on the ground, `half` either side of that line.
    void add(const Vec3& a, const Vec3& b, float half, float high);
    void clear() { m_all.clear(); }

    bool create(Renderer& r, GrassField& grass, std::string& error);
    void release();
    bool ready() const { return m_gpu != nullptr; }

    // Every frame, before the passes, after the grass.
    void update(Renderer& r, const Vec3& camPos, const Vec3& camFwd, float fovY, float aspect);
    // In any pass. In the shadow ones only the hull.
    void draw(Renderer& r);

    int lengths() const    { return (int)m_all.size(); }
    int lastLeaves() const { return m_lastLeaves; }

private:
    struct Gpu;
    struct Length { float at[4], size[4], ends[4]; };       // hedge.hlsl HedgeIn
    struct Draw { int leaves; uint32_t first, count, nearby; };

    std::vector<Length> m_all, m_frame;
    std::vector<Draw>   m_draws;
    struct Span { uint32_t first = 0, count = 0; } m_fine, m_coarse, m_cast;
    int m_lastLeaves = 0, m_progLeaf = -1, m_progHull = -1;
    GrassField* m_grass = nullptr;
    Gpu* m_gpu = nullptr;
};

} // namespace pm
