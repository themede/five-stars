// NyEdges.h - where a pavement stops. Two flat sheets that meet in a ruled line look
// like cardboard, so between the pavement and the road there is a kerb of granite with
// a gutter that holds dirt, and along the foot of the walls lies what no broom reaches.
#pragma once
#include "NewYork.h"
#include "NyDetail.h"
#include "Roads.h"
#include <vector>

namespace pm {

class NyEdges {
public:
    NyEdges(const NyBlock& b, const RoadNet& net);

    // How much dirt lies at a point of the pavement, 0..1.
    float dirt(float x, float z) const;
    // A piece of the pavement cut along the lines where dirt() bends.
    void pieces(const NyRect& r, std::vector<NyRect>& out) const;
    // The colour that tells ground.hlsl about it.
    static Vec3 soiled(const Vec3& pavement, float dirt) { return Vec3(pavement.x, 20.0f + dirt, pavement.z); }
    // Kerb and gutter, but for the parts that lie in a hole of the ground.
    void lay(const std::vector<NyRect>& holes, NyPart& out) const;

private:
    struct Run {
        Vec3  from, along, in;
        float len;
        bool  corner[2];                       // an end where people cross: the kerb goes down
    };
    const NyBlock&   m_b;
    std::vector<Run> m_runs;
    bool             m_road[4] = {};           // south, north, west, east: a road along that side
    bool             m_walls = false;
};

} // namespace pm
