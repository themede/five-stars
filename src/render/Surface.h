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
#include "../gpu/Gfx.h"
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
    // Project one complete panel onto each face of the unit box. Tiled
    // architecture can instead take broad variations in world space.
    bool  fitBox = false;
    bool  weathering = false;
    // Give the map the hue of pale stone: the city's tints were chosen over that, and
    // a brown map would make a brown tint red, a grey one a warm tint cold.
    bool  pale = false;
    // Keep it block compressed on the card: a quarter of the memory, a half where
    // the normal map carries a relief, which stays as it is.
    bool  packed = false;
    // Leave the finest level on the disk: paint, polished stone and bare concrete have
    // nothing in it, and it is three quarters of the memory. Packed maps only. A card
    // with little memory of its own takes every tile so.
    bool  soft = false;
    // tile_Height.png of a baked tile, and what it means: see tiles::Tile.
    std::string height;
    float deep = 0;
    int   across = 0, rows = 0;
};

// Looks in `folder` for the names the scan libraries use - Color/Albedo/Diffuse
// /BaseColor, NormalDX/Normal, Roughness/Rough, AmbientOcclusion/AO, Metallic -
// case insensitively, and fills in whatever it finds. NormalDX is preferred
// over NormalGL when both are present, because that is the convention here.
bool findSurfaceMaps(const std::string& folder, SurfaceMaps& out, std::string& error);

class SurfaceTexture {
public:
    // `ctx` is the same device, kept so the call reads as it did under D3D.
    bool load(gpu::Device* dev, gpu::Device* ctx,
              const SurfaceMaps& maps, std::string& error);
    void release();

    bool valid() const { return m_albedoTex || m_normalTex || m_ormTex; }
    // Null when the folder had no such map.
    gpu::View* albedo() const { return m_albedoTex ? m_albedoTex->srv() : nullptr; }
    gpu::View* normal() const { return m_normalTex ? m_normalTex->srv() : nullptr; }
    gpu::View* orm()    const { return m_ormTex    ? m_ormTex->srv()    : nullptr; }

    float tilesPerMetre()  const { return m_tiles; }
    // Relief the shader walks through; 0 when the folder had no height map.
    float deep()           const { return m_deep; }
    int   across()         const { return m_across; }
    int   rows()           const { return m_rows; }
    float normalStrength() const { return m_normalStrength; }
    bool  modulates()      const { return m_modulate; }
    bool  fitsBox()        const { return m_fitBox; }
    bool  weathering()     const { return m_weathering; }
    // Leaves let part of the sun through; the ground shader adds it.
    bool  foliage()        const { return m_foliage; }
    void  setFoliage(bool on)    { m_foliage = on; }
    // Masonry and paving out in a street: soot runs, splash, spills, gum.
    // Linear mean of the colour map, for the modulate path. 1 if there is none.
    float albedoMean()     const { return m_albedoMean; }
    void  setTilesPerMetre(float t)  { m_tiles = t; }
    void  setNormalStrength(float s) { m_normalStrength = s; }

    int width()  const { return m_width; }
    int height() const { return m_height; }
    const std::string& name() const { return m_name; }

private:
    gpu::Texture* m_albedoTex = nullptr;     // sRGB
    gpu::Texture* m_normalTex = nullptr;
    gpu::Texture* m_ormTex = nullptr;

    float m_tiles = 1.0f;
    float m_normalStrength = 1.0f;
    float m_albedoMean = 1.0f;
    bool  m_modulate = false;
    bool  m_fitBox = false, m_weathering = false, m_foliage = false;
    int   m_width = 0, m_height = 0;
    float m_deep = 0;
    int   m_across = 0, m_rows = 0;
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

    bool init(gpu::Device* dev, gpu::Device* ctx, std::string& error);
    // Loads one slice. Safe to call for some slices and not others; a slice
    // that was never given a scan keeps using the procedural detail map.
    bool setSlice(int slice, const SurfaceMaps& maps, std::string& error);
    // Call once after the last setSlice: the mip chains are built here, not per
    // slice, so loading five surfaces costs one GenerateMips rather than five.
    void finish();
    void release();

    bool any() const { return m_any; }
    // Texture2DArray views, kSlices layers each.
    gpu::View* albedo() const { return m_albedoTex ? m_albedoTex->srv() : nullptr; }
    gpu::View* normal() const { return m_normalTex ? m_normalTex->srv() : nullptr; }
    gpu::View* orm()    const { return m_ormTex    ? m_ormTex->srv()    : nullptr; }

    // x tiles per metre, y normal strength, z which maps this slice has as a
    // bit field (1 colour, 2 normal, 4 material), w linear mean of the colour.
    const float* sliceParams() const { return &m_params[0][0]; }

private:
    gpu::Device*  m_dev = nullptr;

    gpu::Texture* m_albedoTex = nullptr;     // sRGB
    gpu::Texture* m_normalTex = nullptr;
    gpu::Texture* m_ormTex = nullptr;

    float m_params[kSlices][4] = {};
    bool  m_any = false;
};

} // namespace pm
