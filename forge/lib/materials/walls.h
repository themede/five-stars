// Walls and what is set into them: masonry, render, metal, windows, doors.
#pragma once
#include "walls_openings.h"
#include "walls_modern.h"
#include "walls_awning.h"

namespace materials {
// ao: reach of the occlusion, reach: of the drips, metres; even: how flat the
// tile must look from across the street.
inline kit::Finish wall(float ao, float reach = 0, Vec3 mean = Vec3(0,0,0), float even = 0) {
    kit::Finish f; f.ao = ao; f.reach = reach; f.mean = mean; f.even = even; return f;
}

inline void addWalls(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<Brickwork>(brick, wall(.018f, 0, Vec3(.560f,.402f,.338f), .7f)),
        kit::built<Limestone>(stone, wall(.016f, .22f, Vec3(.718f,.686f,.608f), .9f)),
        kit::built<Brownstone>(brownstone, wall(.016f, .25f, Vec3(0,0,0), .9f)),
        kit::built<Render>(plaster, wall(.012f, 0, Vec3(.792f,.753f,.682f), .8f)),
        kit::built<Sashes>(window, wall(.030f, .10f)),
        kit::built<Shopfront>(storefront, wall(.016f)),
        kit::built<FrontDoor>(door, wall(.022f)),
        kit::built<PaintedIron>(iron, wall(.004f, .045f, Vec3(.482f,.490f,.494f))),
        kit::built<PaintedBrick>(brickpaint, wall(.018f, 0, Vec3(0,0,0), .8f)),
        kit::built<CastConcrete>(concrete, wall(.012f, .30f, Vec3(0,0,0), .6f)),
        kit::built<GlazedTile>(glazedtile, wall(.006f, .05f)),
        kit::built<Corrugated>(corrugated, wall(.030f, .16f)),
        kit::built<BrushedSteel>(brushedsteel, wall(.002f)),
        kit::built<RollGate>(rollgate, wall(.016f, .06f)),
        kit::built<AwningCanvas>(awning, wall(.006f, .20f, Vec3(.62f,.615f,.60f), .85f)),
        kit::built<FaceBrick>(facebrick, wall(.012f, .18f, Vec3(.585f,.552f,.498f), .8f)),
    });
}
} // namespace materials
