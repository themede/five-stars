// NyEdges.h - where a pavement stops. Two flat sheets that meet in a ruled line look
// like cardboard, so between the pavement and the road there is a kerb of granite with
// a gutter. The dirt that gathers there is laid by NyGrime.h.
#pragma once
#include "NewYork.h"
#include "NyDetail.h"
#include "Roads.h"
#include <vector>

namespace pm {

class NyEdges {
public:
    NyEdges(const NyBlock& b, const RoadNet& net);

    static constexpr float kBack = .27f;       // from the edge to where the pavement is flat again
    struct Run {
        Vec3  from, along, in;
        float len;
        bool  corner[2];                       // an end where people cross: the kerb goes down
    };
    const std::vector<Run>& runs() const { return m_runs; }
    bool walls() const { return m_walls; }     // houses stand on the building line
    // The kerb, but for the parts that lie in a hole of the ground.
    void lay(const std::vector<NyRect>& holes, NyPart& out) const;

private:
    std::vector<Run> m_runs;
    bool             m_walls = false;
};

} // namespace pm
