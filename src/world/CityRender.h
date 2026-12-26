#pragma once

#include "City.h"
#include "../render/MeshBuilder.h"
#include "../render/Renderer.h"

namespace pm {

class Facades;
// The triangles before they are on the card: what a worker thread can make.
struct CityBatches {
    // Which triangles are a thing that can be knocked off its foot (world/StreetKinds.h).
    struct Own { Vec3 foot; int batch; uint32_t first, count; };
    std::vector<Own> owned;
    static constexpr int kBatches = 10;
    SimpleMeshData& batch(int i) { SimpleMeshData* const all[kBatches] = { &masonry, &glass, &oak, &iron, &fabric, &timber, &hardware, &signs, &directions, &lenses }; return *all[i]; }
    // What `make` adds belongs to the thing standing at `foot`.
    template <class F> void own(const Vec3& foot, F make) {
        uint32_t was[kBatches];
        for (int i = 0; i < kBatches; ++i) was[i] = (uint32_t)batch(i).idx.size();
        make();
        for (int i = 0; i < kBatches; ++i) if (const uint32_t now = (uint32_t)batch(i).idx.size(); now > was[i]) owned.push_back({ foot, i, was[i], now - was[i] });
    }
    SimpleMeshData masonry, glass, oak, iron, fabric;
    SimpleMeshData timber, hardware, signs, directions, lenses;
    std::vector<Vec3> shopfronts;
};

struct CityTiles {
    const SurfaceTexture *stone = nullptr, *windows = nullptr, *door = nullptr;
    const SurfaceTexture *wood = nullptr, *metal = nullptr, *signs = nullptr, *directions = nullptr;
    const SurfaceTexture *awnings = nullptr;
};

// Immutable, world-space batches. CityBox remains the gameplay representation.
class CityRender {
public:
    // Which half of a facade: a district that streams keeps the panes loaded
    // everywhere and the relief around them only near the eye.
    enum class Part { All, Glass, Relief };
    static void bakeFacade(CityBatches& out, const CityFacade& f, int id, Part part);
    static void bakeFixture(CityBatches& out, const CityFixture& f);
    static void bakeLantern(CityBatches& out, const CityLamp& l);
    bool upload(Renderer& gfx, CityBatches& data, const CityTiles& tiles);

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
    // The thing that stood there is drawn by somebody else now, or here again.
    void hide(const Vec3& foot, bool on);

private:
    std::vector<CityBatches::Own> owned;
    GpuMesh masonry, glass, oak, iron, fabric;
    GpuMesh timber, hardware, signs, directions, lenses;
    const SurfaceTexture *woodTile = nullptr, *metalTile = nullptr;
    const SurfaceTexture *signTile = nullptr, *directionTile = nullptr;
    std::vector<Vec3> shopfronts;
    const SurfaceTexture *stoneTile = nullptr, *windowTile = nullptr, *doorTile = nullptr, *awningTile = nullptr;
};

} // namespace pm
