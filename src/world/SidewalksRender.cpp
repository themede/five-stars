// =============================================================================
//  SidewalksRender.cpp - the footway graph, drawn.
//
//  Split off for the same reason the roads and the water are: the simulation
//  has to build and run with no device at all (tests/city_life.cpp), so the one
//  function that needs a Renderer lives on its own.
//
//  There is no geometry here - pavements are not modelled, they are the ground
//  the roads did not take. This is F3 debug only: the graph people walk on, and
//  the crossings coloured by what the drivers are being told about them.
// =============================================================================
#include "Sidewalks.h"
#include "Roads.h"

namespace pm {

void WalkNet::debugDraw(Renderer& r) const {
    const Vec3 lift(0.0f, 0.07f, 0.0f);

    for (const WalkEdge& e : m_edges) {
        const Vec3 a = m_nodes[(size_t)e.a].pos + lift;
        const Vec3 b = m_nodes[(size_t)e.b].pos + lift;
        if (e.kind == WalkKind::Crossing) {
            // Green while nobody is using it, amber when somebody is stood at
            // the kerb, red while somebody is out in it - the same three states
            // the drivers are reading off it.
            const Crossing& x = m_cross[(size_t)e.crossing];
            const Vec3 col = x.busy()     ? Vec3(1.0f, 0.15f, 0.12f)
                           : x.demanded() ? Vec3(1.0f, 0.70f, 0.10f)
                                          : Vec3(0.55f, 0.85f, 0.55f);
            // Drawn as the bars of a zebra rather than one line, so it reads as
            // a crossing and not as another pavement.
            const Vec3 step = (b - a) * (1.0f / 7.0f);
            const Vec3 side = normalizeSafe(Vec3(step.z, 0.0f, -step.x), Vec3(1, 0, 0));
            for (int i = 1; i < 7; ++i) {
                const Vec3 p = a + step * (float)i;
                r.line(p - side * 0.35f, p + side * 0.35f, col, 0.9f);
            }
            r.line(a, b, col, 0.35f);
        } else {
            const Vec3 col = (e.kind == WalkKind::Corner) ? Vec3(0.75f, 0.60f, 0.25f)
                                                          : Vec3(0.85f, 0.85f, 0.90f);
            r.line(a, b, col, 0.55f);
        }
    }
}

} // namespace pm
