#pragma once

#include "City.h"
#include "../render/Renderer.h"

namespace pm {

class TimesScreens;

// Immutable, world-space batches. CityBox remains the gameplay representation.
class CityRender {
public:
    bool create(Renderer& gfx, const City& city, const std::vector<CityLamp>& lamps,
                const SurfaceTexture& stone, const SurfaceTexture& windows,
                const SurfaceTexture& door, const SurfaceTexture& wood,
                const SurfaceTexture& metal, const SurfaceTexture& signs,
                const SurfaceTexture& directions, const SurfaceTexture& bricks,
                const SurfaceTexture& blades, const SurfaceTexture& petals,
                const TimesScreens& artwork, const SurfaceTexture& cedar, const SurfaceTexture& localSigns,
                const SurfaceTexture& fixtureSurface, const SurfaceTexture& cornerSurface,
                const SurfaceTexture& frontSurface);
    void draw(Renderer& gfx, bool depthOnly, const Vec3& camera, float lampDim = 0) const;
    void addShopLight(Renderer& gfx, const Vec3& camera, float lampDim) const;
    void release();

private:
    struct FlowerBed {
        Vec3 center;
        GpuMesh stems, leaves, petals, distant;
    };
    std::vector<FlowerBed> beds;
    struct LawnPatch { Vec3 center; GpuMesh blades; };
    std::vector<LawnPatch> lawns;
    struct WindowPlanting {
        GpuMesh full,distant;
        std::vector<Mat4> locations;
    };
    std::vector<WindowPlanting> plantings;
    struct TrimBlock { Vec3 center,lo,hi; GpuMesh details; };
    std::vector<TrimBlock> trimBlocks;
    gpu::Texture* districtFinish = nullptr;
    const SurfaceTexture *bladeTile = nullptr, *petalTile = nullptr;
    struct Section { Vec3 lo,hi; GpuMesh mesh; };
    using Sections=std::vector<Section>;
    Sections masonry,brick,glass,iron,fabric,hardware,fronts;
    const SurfaceTexture* frontTile = nullptr;
    GpuMesh oak,timber,tankStaves,signs,localSigns,directions,lenses;
    const SurfaceTexture* localSignTile = nullptr;
    GpuMesh fixtureSkin;
    const SurfaceTexture* fixtureTile = nullptr;
    GpuMesh cornerSkin;
    const SurfaceTexture* cornerTile = nullptr;
    const SurfaceTexture* cedarTile = nullptr;
    GpuMesh covers[CityScreen::sheets];
    const SurfaceTexture* prints[CityScreen::sheets]{};
    const SurfaceTexture *woodTile = nullptr, *metalTile = nullptr;
    const SurfaceTexture *signTile = nullptr, *directionTile = nullptr;
    std::vector<Vec3> shopfronts;
    const SurfaceTexture *stoneTile = nullptr, *windowTile = nullptr, *doorTile = nullptr, *brickTile = nullptr;
};

} // namespace pm
