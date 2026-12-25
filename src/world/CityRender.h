#pragma once

#include "City.h"
#include "../render/Renderer.h"

namespace pm {

class Facades;

// Immutable, world-space batches. CityBox remains the gameplay representation.
class CityRender {
public:
    bool create(Renderer& gfx, const City& city, const std::vector<CityLamp>& lamps,
                const SurfaceTexture& stone, const SurfaceTexture& windows,
                const SurfaceTexture& door, const SurfaceTexture& wood,
                const SurfaceTexture& metal, const SurfaceTexture& signs,
                const SurfaceTexture& directions,
                const Facades* houses = nullptr,
                const SurfaceTexture* awnings = nullptr);     // draws them itself: none here
    void draw(Renderer& gfx, bool depthOnly, float lampDim = 0) const;
    void addShopLight(Renderer& gfx, const Vec3& camera, float lampDim) const;
    void release();

private:
    GpuMesh masonry, glass, oak, iron, fabric;
    GpuMesh timber, hardware, signs, directions, lenses;
    const SurfaceTexture *woodTile = nullptr, *metalTile = nullptr;
    const SurfaceTexture *signTile = nullptr, *directionTile = nullptr;
    std::vector<Vec3> shopfronts;
    const SurfaceTexture *stoneTile = nullptr, *windowTile = nullptr, *doorTile = nullptr, *awningTile = nullptr;
};

} // namespace pm
