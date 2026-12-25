// =============================================================================
//  Textures.h - procedural material detail maps.
//
//  Still no asset files. The maps that give surfaces their micro structure are
//  generated at startup as height fields and converted to normals, which is
//  both smaller than shipping textures and lets every material be described by
//  the handful of numbers that actually define it.
//
//  One Texture2DArray, one slice per material class. Channels:
//      rg  tangent space normal, xy, 0.5 = flat
//      b   roughness delta, 0.5 = no change
//      a   cavity, 1 = open surface, darker in the creases
// =============================================================================
#pragma once
#include "ShaderUtil.h"
#include "../gpu/Gfx.h"
#include <cstdint>
#include <vector>

namespace pm {

// Slice indices into the detail array. The character carries one of these per
// vertex; static geometry gets one per draw.
enum class Detail : int {
    Skin = 0,
    Cloth,
    Denim,
    Leather,
    Hair,
    Concrete,
    Ground,
    Count
};

// How many times each slice repeats per metre. Pores and concrete aggregate
// are four orders of magnitude apart in size, so one global tiling rate cannot
// serve both - the shader looks the rate up per slice.
float detailTilesPerMetre(Detail d);

// Periodic 3D cloud noise packed into an array of horizontal slices (t18).
gpu::Texture* buildCloudNoise(gpu::Device* dev);

class DetailMaps {
public:
    // `ctx` is the same device: the call keeps the shape it had under D3D,
    // where creating and filling a texture went through two objects.
    bool build(gpu::Device* dev, gpu::Device* ctx, int size = 256);
    void shutdown();

    gpu::View* srv() const { return m_tex ? m_tex->srv() : nullptr; }
    int size() const { return m_size; }

    // Pre-integrated subsurface scattering, the Penner lookup: how a diffuse
    // term actually falls off across a terminator once light has travelled
    // through skin and come back out. Indexed by (N.L, curvature).
    // Built once - it depends on the diffusion profile, not on the scene.
    gpu::View* sssSrv() const { return m_sssTex ? m_sssTex->srv() : nullptr; }
    // Curvature, in 1/metres, that the top of the table corresponds to.
    static float sssMaxCurvature() { return 12.0f; }

private:
    bool buildSssLut(gpu::Device* dev, int size);

    gpu::Texture* m_tex = nullptr;       // the detail array, full mip chain
    gpu::Texture* m_sssTex = nullptr;    // the SSS table, one mip
    int m_size = 0;
};

} // namespace pm
