// NyGrime.h - dirt, as a thing of its own. No tile and no surface of the city has any in
// it: walls, pavements and roads are drawn clean, and what rain, feet and engines leave is
// a layer of thin pieces laid over them where the place asks for it. Each piece has a kind,
// a size and a strength, grime.hlsl draws them as one multiplication over the finished
// picture, and the whole layer can be turned down or off (NewYorkRender::dirt).
#pragma once
#include "NewYork.h"
#include "NyEdges.h"
#include "Roads.h"
#include <functional>
#include <vector>

namespace pm {

enum class Grime : int {
    Skirt = 0,      // dust and soot on the floor where it meets a wall or a kerb
    Foot,           // what splashes up the bottom of a wall
    Streak,         // rain dragging soot down from a sill or a cornice
    Oil,            // engines drip where they wait
    Gum,            // trodden in, a handful to a piece
    Stain,          // something spilled, darkest at its rim
    Pond,           // silt where water stood on a roof
};

class NyGrime {
public:
    explicit NyGrime(SimpleMeshData& out) : m_out(out) {}

    // Lies on the floor. `lies` is how much at each corner: x0z1, x1z1, x1z0, x0z0.
    void floor(Grime k, const NyRect& r, float y, const float (&lies)[4], float seed);
    // Hangs on a wall: `top` is its upper left corner as one looks at the wall.
    void wall(Grime k, const Vec3& top, const Vec3& right, const Vec3& out, float wide, float high,
              float left, float right_, float seed);

    // The pieces of a block that no wall makes: pavement, kerbs, roofs, sills of windows.
    // `panes` holds the glass of the block, four corners to a window.
    void block(const NyBlock& b, const NyEdges& edges, const std::vector<NyRect>& holes, const SimpleMeshData& panes);
    // Every upright quad of a mesh that stands on the ground or ends in a cornice: its
    // foot, the floor in front of it, its top. `hidden` tells of a point whether it is in
    // something, or has no ground under it, so that nobody can stand there.
    void walls(const SimpleMeshData& m, const std::function<bool(const Vec3&)>& hidden);
    // Oil along the lanes. `at` picks the sheet for a place.
    static void roads(const RoadNet& net, const std::function<SimpleMeshData&(const Vec3&)>& at);

private:
    void foot(const Vec3& left, const Vec3& right, const Vec3& n, float wide, float up, const std::function<bool(const Vec3&)>& hidden);
    SimpleMeshData& m_out;
};

} // namespace pm
