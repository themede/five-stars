// =============================================================================
//  Wardrobe.h - a person dressed piece by piece.
//
//  The item list is WardrobeItems.h, the meshes are assets/character/wardrobe
//  (made by forge/recipes/person/wardrobe). Only what is worn is in memory: an
//  item is read when it is put on, 0.3 to 0.8 MB.
//
//  Layers never cut through each other because they are fitted when the outfit
//  changes, not when it is drawn. Every garment knows, for some six thousand
//  cells of the skin, how high above it it lies; a lower layer is pressed under
//  an upper one, a soft one is pushed out over a hard one (trousers over a
//  boot), and whatever lies deep under cloth - skin, a shirt under a coat - is
//  not drawn at all.
// =============================================================================
#pragma once
#include "WardrobeFile.h"
#include "WardrobeItems.h"
#include "../render/Renderer.h"
#include <memory>
#include <string>
#include <vector>

namespace pm {

// What is worn: an item of the table (-1: nothing) and one of its dyes, per slot.
struct Outfit {
    int16_t item[WS_COUNT]; uint8_t dye[WS_COUNT];
    Outfit() { for (int i = 0; i < WS_COUNT; ++i) { item[i] = -1; dye[i] = 0; } }
    bool operator==(const Outfit& o) const { for (int i = 0; i < WS_COUNT; ++i) if (item[i] != o.item[i] || dye[i] != o.dye[i]) return false; return true; }
    bool operator!=(const Outfit& o) const { return !(*this == o); }
};
int  findWearItem(const char* id);                        // -1: no such item
Outfit defaultOutfit(bool woman);
// One line per slot for the save file: "top tee_crew 3". Unknown ids are dropped.
std::vector<std::string> outfitLines(const Outfit& o);
bool readOutfitLine(const char* text, Outfit& o);
// "tee_crew:2,jeans_straight": items with their dyes, for command lines and tools.
Outfit outfitFromList(const char* text);

// A garment as the file has it.
struct ClothData {
    ClothHeader head = {};
    std::vector<ClothVertex> v[3]; std::vector<uint16_t> i[3];
    std::vector<CellSpan> span; std::vector<float> hat;
    bool read(const std::string& path, std::string& error);
};

class Wardrobe {
public:
    static const int kLods = 3;
    // `dir`: assets/character/wardrobe; `who`: man or woman; `resident`: the
    // folder with that person's resident.mesh, whose hair goes under the hats.
    bool load(Renderer& gfx, const std::string& dir, const std::string& who, const std::string& resident, std::string& error);
    void release();
    bool valid() const { return m_ready; }
    // Puts the outfit on. Reads what is new and fits the layers; nothing to do if it is worn already.
    bool wear(Renderer& gfx, const Outfit& o, std::string& error);
    const Outfit& worn() const { return m_worn; }

    // Bones have to be set already. The body under the clothes, then the clothes.
    // `noHead`: the camera sits in the eyes, so no hat and no glasses.
    void draw(Renderer& gfx, float cameraDist, bool depthOnly, bool noHead = false) const;
    // The head with its hair pressed under the hat, or null when no hat is worn.
    const GpuMesh* hair(int lod) const { return m_hat ? &m_head[lod] : nullptr; }

    // How far every direction from the middle of the head is under the hat, kHatRows x kHatCols metres (0: open), or null; and
    // how thick the clothes lie on the shoulders, metres. For hair made of strands (HeadHair).
    const float* hatField() const { return m_hatField.empty() ? nullptr : m_hatField.data(); }
    float shoulders() const { return m_shoulders; }

    size_t gpuBytes() const { return m_bytes; }
    uint32_t triangles(int lod) const { return m_tris[lod]; }
    Vec3 tone = Vec3(1, 1, 1);           // of bare skin, as Soldier::tone
    float fitMs() const { return m_fitMs; }

private:
    struct GpuVertex { float pos[3]; int16_t nrm[4]; int8_t tan[4]; float uv[2]; uint8_t bone[4], weight[4], seam[4], kind[4]; };      // 48 bytes, matches kLayout
    struct Garment {
        std::string id; ClothData data; int item = -1, slot = 0;
        gpu::DeviceBuffer* vb[kLods] = {}; gpu::DeviceBuffer* ib[kLods] = {}; uint32_t count[kLods] = {};
        gpu::ConstantBuffer* cb = nullptr; uint8_t dye = 255;
        void release();
    };
    struct BodyPart { std::vector<SkinVertex> v; std::vector<uint32_t> i; std::vector<uint16_t> cell; };

    bool loadBody(const std::string& dir, const std::string& resident, std::string& error);
    void fit(Renderer& gfx);
    void pressUnder(int lod, std::vector<std::vector<GpuVertex>>& verts, const std::vector<std::vector<float>>& top, const std::vector<uint8_t>& hide) const;
    void raiseOver(int lod, std::vector<std::vector<GpuVertex>>& verts) const;
    void paint(Renderer& gfx, Garment& g, int dye);
    void rayCopy(Renderer& gfx);

    bool m_ready = false, m_hat = false;
    std::string m_dir;
    std::vector<BodyCell> m_cells;
    std::vector<std::vector<uint16_t>> m_near;           // the cells round each cell
    BodyPart m_body[kLods], m_headData[kLods];
    GpuMesh m_skin[kLods], m_head[kLods];
    GpuMesh m_ray;                                       // all that is worn as one plain mesh, for the traced light
    std::vector<SkinVertex> m_rayV; std::vector<uint32_t> m_rayI; std::vector<uint16_t> m_rayOf;   // and which garment and material a vertex is
    SurfaceTexture m_skinMaps;
    std::vector<std::unique_ptr<Garment>> m_on;
    Outfit m_worn;
    int m_program = -1;
    gpu::Texture* m_fabN = nullptr; gpu::Texture* m_fabM = nullptr; gpu::Sampler* m_samp = nullptr;
    std::vector<float> m_hatField; float m_shoulders = 0;
    size_t m_bytes = 0, m_fabBytes = 0; uint32_t m_tris[kLods] = {}; float m_fitMs = 0;
};

} // namespace pm
