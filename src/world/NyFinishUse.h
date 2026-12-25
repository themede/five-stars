// NyFinishUse.h - wall finishes drawn by the shader (NyFinish.h, with shaders/facade.hlsli),
// where there are any. Without that header the names stand and the walls stay plain.
#pragma once
#if __has_include("NyFinish.h")
#include "NyFinish.h"
#else
#include "../render/MeshBuilder.h"
namespace pm {
enum class NyFinish : int8_t {
    Skyline, CurtainWall, Brick, Limestone, Brownstone, Steel, Slate, PlainBrick,
    Flagstone, Turf, Ashlar, Transom, Bark, Crown, Bronze, Copper, Cornice, Sash, Basin
};
inline void nyFinish(SimpleMeshData&, size_t, NyFinish) {}
}
#endif
