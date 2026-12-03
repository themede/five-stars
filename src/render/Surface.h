// =============================================================================
//  Surface.h - a scanned PBR surface loaded from a folder of PNGs.
//
//  The libraries of photogrammetry surfaces (ambientCG, Poly Haven, Megascans)
//  all ship the same thing under slightly different names: a colour map, a
//  tangent space normal map, roughness, and ambient occlusion, as separate
//  greyscale or RGB images. This takes a folder of them and produces the three
//  textures the shaders actually want.
//
//  Three decisions worth stating, because each of them is a classic bug when
//  taken the other way:
//
//  * Colour is uploaded as _SRGB and everything else as UNORM. A roughness map
//    read through the sRGB curve is wrong by about a stop in the midtones, and
//    a normal map read that way bends every surface towards the viewer.
//  * Roughness, occlusion and metalness are PACKED into one RGBA texture. Three
//    greyscale images are three samples and three sets of mips for one byte
//    each; one is one sample.
//  * The normal map is assumed DirectX convention (green = -dv). That is what
//    this engine's own procedural maps use, and it is not a matter of the API:
//    it follows from the bitangent, and getting it backwards makes every dent a
//    bump, which looks plausible until something casts a shadow.
// =============================================================================
#pragma once
#include "Textures.h"
#if PM_VULKAN
#include "../gpu/Gfx.h"
#else
#include <d3d11.h>
#endif
#include <string>

namespace pm {

struct SurfaceMaps {
    // Any of these may be empty; what is missing simply is not applied.
    std::string albedo;
    std::string normal;
    std::string roughness;
    std::string occlusion;
    std::string metallic;

    // How many times the set repeats per metre. A scan has a real world size -
    // ambientCG usually 1x1 m, Megascans often much smaller - and the number
    // here is what keeps a pebble the size of a pebble.
    float tilesPerMetre  = 1.0f;
    float normalStrength = 1.0f;
    // For a map authored the OpenGL way round (green = +dv).
    bool  flipGreen = false;
    // Multiply the mesh colour by the scan's variation, instead of replacing
    // it. A shirt is blue because the character is wearing a blue shirt; a
    // brick wall is red because the city painted it red. Asphalt is the
    // other way around: the scan IS the colour.
    bool  modulate = false;
};

// Looks in `folder` for the names the scan libraries use - Color/Albedo/Diffuse
// /BaseColor, NormalDX/Normal, Roughness/Rough, AmbientOcclusion/AO, Metallic -
// case insensitively, and fills in whatever it finds. NormalDX is preferred
// over NormalGL when both are present, because that is the convention here.
bool findSurfaceMaps(const std::string& folder, SurfaceMaps& out, std::string& error);

class SurfaceTexture {
public:
#if PM_VULKAN
    // `ctx` is the same device, kept so the call reads as it did under D3D.
    bool load(gpu::Device* dev, gpu::Device* ctx,
              const SurfaceMaps& maps, std::string& error);
#else
    bool load(ID3D11Device* dev, ID3D11DeviceContext* ctx,
              const SurfaceMaps& maps, std::string& error);
#endif
    void release();

#if PM_VULKAN
    bool valid() const { return m_albedoTex || m_normalTex || m_ormTex; }
    // Null when the folder had no such map.
    gpu::View* albedo() const { return m_albedoTex ? m_albedoTex->srv() : nullptr; }
    gpu::View* normal() const { return m_normalTex ? m_normalTex->srv() : nullptr; }
    gpu::View* orm()    const { return m_ormTex    ? m_ormTex->srv()    : nullptr; }
#else
    bool valid() const { return m_albedoSRV || m_normalSRV || m_ormSRV; }
    ID3D11ShaderResourceView* albedo() const { return m_albedoSRV; }
    ID3D11ShaderResourceView* normal() const { return m_normalSRV; }
    ID3D11ShaderResourceView* orm()    const { return m_ormSRV; }
#endif

    float tilesPerMetre()  const { return m_tiles; }
    float normalStrength() const { return m_normalStrength; }
    bool  modulates()      const { return m_modulate; }
    // Linear mean of the colour map, for the modulate path. 1 if there is none.
    float albedoMean()     const { return m_albedoMean; }
    void  setTilesPerMetre(float t)  { m_tiles = t; }
    void  setNormalStrength(float s) { m_normalStrength = s; }

    int width()  const { return m_width; }
    int height() const { return m_height; }
    const std::string& name() const { return m_name; }

private:
#if PM_VULKAN
    gpu::Texture* m_albedoTex = nullptr;     // sRGB
    gpu::Texture* m_normalTex = nullptr;
    gpu::Texture* m_ormTex = nullptr;
#else
    ID3D11Texture2D*          m_albedoTex = nullptr;
    ID3D11ShaderResourceView* m_albedoSRV = nullptr;
    ID3D11Texture2D*          m_normalTex = nullptr;
    ID3D11ShaderResourceView* m_normalSRV = nullptr;
    ID3D11Texture2D*          m_ormTex = nullptr;
    ID3D11ShaderResourceView* m_ormSRV = nullptr;
#endif

    float m_tiles = 1.0f;
    float m_normalStrength = 1.0f;
    float m_albedoMean = 1.0f;
    bool  m_modulate = false;
    int   m_width = 0, m_height = 0;
    std::string m_name;
};


// A scan for each of the character's material slices at once.
//
// The skinned mesh is ONE draw call and every vertex already carries which
// material it is - skin, cloth, denim, leather, hair. So the textures have to
// arrive as arrays indexed by that same number, exactly like the procedural
// detail maps they replace. Binding one surface at a time would mean splitting
// the character into five draws and five meshes, which is a lot of machinery to
// avoid one array index.
//
// Everything is resampled to one size on load, because an array cannot hold
// layers of different dimensions. That is a real cost - a 4K scan loses detail
// going into a 512 layer - and it is the right trade here: cloth tiles many
// times per metre, so the texels per centimetre end up far higher than the
// resolution of the file suggests.
class SurfaceArray {
public:
    static const int kSize   = 512;
    static const int kSlices = (int)Detail::Count;

#if PM_VULKAN
    bool init(gpu::Device* dev, gpu::Device* ctx, std::string& error);
#else
    bool init(ID3D11Device* dev, ID3D11DeviceContext* ctx, std::string& error);
#endif
    // Loads one slice. Safe to call for some slices and not others; a slice
    // that was never given a scan keeps using the procedural detail map.
    bool setSlice(int slice, const SurfaceMaps& maps, std::string& error);
    // Call once after the last setSlice: the mip chains are built here, not per
    // slice, so loading five surfaces costs one GenerateMips rather than five.
    void finish();
    void release();

    bool any() const { return m_any; }
#if PM_VULKAN
    // Texture2DArray views, kSlices layers each.
    gpu::View* albedo() const { return m_albedoTex ? m_albedoTex->srv() : nullptr; }
    gpu::View* normal() const { return m_normalTex ? m_normalTex->srv() : nullptr; }
    gpu::View* orm()    const { return m_ormTex    ? m_ormTex->srv()    : nullptr; }
#else
    ID3D11ShaderResourceView* albedo() const { return m_albedoSRV; }
    ID3D11ShaderResourceView* normal() const { return m_normalSRV; }
    ID3D11ShaderResourceView* orm()    const { return m_ormSRV; }
#endif

    // x tiles per metre, y normal strength, z which maps this slice has as a
    // bit field (1 colour, 2 normal, 4 material), w linear mean of the colour.
    const float* sliceParams() const { return &m_params[0][0]; }

private:
#if PM_VULKAN
    gpu::Device*  m_dev = nullptr;

    gpu::Texture* m_albedoTex = nullptr;     // sRGB
    gpu::Texture* m_normalTex = nullptr;
    gpu::Texture* m_ormTex = nullptr;
#else
    ID3D11Device*        m_dev = nullptr;
    ID3D11DeviceContext* m_ctx = nullptr;

    ID3D11Texture2D*          m_albedoTex = nullptr;
    ID3D11ShaderResourceView* m_albedoSRV = nullptr;
    ID3D11Texture2D*          m_normalTex = nullptr;
    ID3D11ShaderResourceView* m_normalSRV = nullptr;
    ID3D11Texture2D*          m_ormTex = nullptr;
    ID3D11ShaderResourceView* m_ormSRV = nullptr;
#endif

    float m_params[kSlices][4] = {};
    bool  m_any = false;
};

} // namespace pm
