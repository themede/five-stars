// =============================================================================
//  CarBodyModel.h - the modelled cars: geometry, textures and the instanced
//                   draw that puts them on the screen.
//
//  tools/city_cars writes one `<name>.car` per CarKind into assets/city/cars:
//  three levels of detail of the same car, cut into the parts the damage model
//  already knows (panels with a hinge, panes, lamps, wheels), and the layout of
//  those parts - where a door hangs, where the steering wheel is. This loads
//  them, and owns shaders/car.hlsl.
//
//  Two kinds of draw go through here. The traffic asks for whole cars: every
//  opaque part of a level of detail is one range of the index buffer, so twenty
//  cars of five kinds are five instanced draws. The player's car asks for parts,
//  because its doors open, its glass bursts and its bonnet comes off.
//
//  Meshes are in author space: y = 0 is the road, z = 0 is half way between the
//  axles. `CarModel::toBody` is the matrix into the chassis' own space.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../render/Renderer.h"
#include "../vehicle/Chassis.h"
#include "../damage/VehicleDamage.h"

namespace pm {

// 36 bytes. The normal is sixteen bit because clear coat shows every one of
// them; the tangent only ever turns a texture.
struct CarVertex {
    Vec3    pos;
    int16_t nrm[4] = { 0, 32767, 0, 32767 };   // w = handedness of the tangent frame
    int8_t  tan[4] = { 127, 0, 0, 0 };
    float   uv[2] = { 0, 0 };
    uint8_t mat = 0, lamp = 0, ao = 255, extra = 0;
};

constexpr int kCarLods = 3;

// Parts as the file numbers them. tools/city_cars/body.h has the other copy.
enum CarPartId {
    kCarShell = 0, kCarPanel = 1, kCarPane = 16, kCarLamp = 24, kCarLens = 28,
    kCarWheel = 32, kCarWheelRear = 33, kCarHub = 34, kCarHubRear = 35,
    kCarSteer = 36, kCarCabin = 37, kCarDriver = 38, kCarFixGlass = 39,
    kCarParts = 40
};
inline bool carPartIsGlass(int p) {
    return (p >= kCarPane && p < kCarPane + 8) || (p >= kCarLens && p < kCarLens + 4) ||
           p == kCarFixGlass;
}

// What the file says about the car besides its triangles. Author space.
struct CarLayout {
    struct Panel { Vec3 pivot, center, half, axis; float hingeMax = 1.2f; int hinged = 0, present = 0, pad = 0; };
    struct Pane  { Vec3 center, u, v, normal; int present = 0, door = -1, pad[2] = {}; };
    struct LampG { Vec3 pos, dir, half; float pad = 0; };
    float wheelbase = 0, frontOverhang = 0, rearOverhang = 0, width = 0, height = 0, clearance = 0;
    float tyreRadius = 0, tyreWidth[2] = {}, track[2] = {}, steerRadius = 0.18f;
    Panel panel[10];
    Pane  pane[6];
    LampG lamp[4];
    Vec3  hip, steerHub, steerAxis, pedal[2];
    Vec3  plateFront, plateRear, exhaust[2];
    float seatRear = 0;
    uint32_t flags = 0;             // 1 sporty calipers, 2 roof sign, 4 beacons
    float reserved[16] = {};
};

struct CarRange { uint32_t first = 0, count = 0; Vec3 lo, hi; };

class CarModel {
public:
    bool load(Renderer& gfx, const std::string& path, std::string& error);
    void release();
    bool valid() const { return m_vb && m_ib; }

    // Author space to the chassis' body space (centre of mass at the origin).
    Mat4 toBody(const ChassisSpec& s) const;
    Vec3 pointToBody(const ChassisSpec& s, const Vec3& p) const;

    const CarRange& range(int lod, int part) const { return m_part[lod][part]; }
    const CarRange& opaque(int lod) const { return m_opaque[lod]; }
    const CarRange& glass(int lod) const { return m_glass[lod]; }
    const CarLayout& layout() const { return m_lay; }
    ID3D11Buffer* vb() const { return m_vb; }
    ID3D11Buffer* ib() const { return m_ib; }
    float radius() const { return m_radius; }
    uint32_t triangles(int lod) const { return (m_opaque[lod].count + m_glass[lod].count) / 3; }

    // The vertices of one part again, from disk: only a car that can be dented
    // needs a copy it can write to.
    bool readPart(int lod, int part, std::vector<CarVertex>& v, std::vector<uint32_t>& idx) const;

private:
    std::string m_path;
    CarLayout m_lay;
    CarRange  m_part[kCarLods][kCarParts];
    CarRange  m_opaque[kCarLods], m_glass[kCarLods];
    ID3D11Buffer* m_vb = nullptr;
    ID3D11Buffer* m_ib = nullptr;
    uint32_t m_vtxAt = 0, m_idxAt = 0, m_vtx = 0, m_idx = 0;
    float m_radius = 3.0f;
};

// How one car looks this frame.
struct CarLook {
    Vec3  paint = Vec3(0.5f, 0.5f, 0.5f);      // linear
    float flake = 0.0f;                        // 0 solid .. 1 metallic
    Vec3  paint2 = Vec3(0.02f, 0.02f, 0.02f);
    float dirt = 0.15f;
    Vec3  rim = Vec3(0.55f, 0.56f, 0.58f);
    float seed = 0.0f;                         // 0..1, plates and clothes
    Vec3  cabin = Vec3(0.05f, 0.05f, 0.05f);   // seat leather / cloth
    float damage = 0.0f;
    float coatRough = 0.06f, tint = 0.6f;
    float head = 0, tail = 0, brake = 0, reverse = 0;
    float indL = 0, indR = 0, beacon = 0, sign = 0;
    float dead[4] = { 0, 0, 0, 0 };
    bool  running = true, sporty = false;
};
// Paint, rims and upholstery out of a seed, with the odds a real street has.
// `paint` comes in as the game stores it (an sRGB-ish albedo).
CarLook carLook(CarKind kind, uint32_t seed, const Vec3& paint);

// Laid out as the shader's INSTANCE rows.
struct CarInstance {
    float w[3][4];
    float paint[4], paint2[4], lampA[4], lampB[4], rim[4], cabin[4], dead[4], coat[4];
};

// One per renderer, shared by the traffic and the player. Loading is lazy and
// counted, so whoever needs the cars first pays for them.
class CarBodies {
public:
    static CarBodies& get();

    bool acquire(Renderer& gfx, const std::string& assetRoot);
    void releaseRef();
    bool ready() const { return m_ready; }
    const CarModel* model(CarKind k) const;
    const std::string& error() const { return m_error; }
    float loadSeconds() const { return m_loadSeconds; }

    // ---- a frame's worth of draws ------------------------------------------
    // Collect, then flush once per pass. `gfx.inDepthPrepass()` and the shadow
    // flag pick the program; glass and opaque are flushed separately because
    // the glass has to wait until everything behind it has been drawn.
    void addRange(CarKind k, const CarRange& r, const Mat4& world, const CarLook& look);
    void addMesh(ID3D11Buffer* vb, ID3D11Buffer* ib, uint32_t first, uint32_t count,
                 const Mat4& world, const CarLook& look);
    void flush(Renderer& gfx, bool depthOnly, bool glass);
    bool empty() const { return m_items.empty(); }

    uint32_t drawCalls() const { return m_draws; }
    uint32_t drawnTriangles() const { return m_tris; }
    void resetStats() { m_draws = 0; m_tris = 0; }

private:
    bool compile(Renderer& gfx);
    bool loadAtlas(Renderer& gfx, const std::string& dir);
    void destroy();

    struct Item { ID3D11Buffer* vb; ID3D11Buffer* ib; uint32_t first, count, inst; };
    std::vector<Item> m_items;
    std::vector<CarInstance> m_inst;
    std::vector<CarInstance> m_sorted;
    CarModel m_model[(int)CarKind::Count];
    int  m_refs = 0;
    bool m_ready = false, m_tried = false;
    std::string m_error;
    float m_loadSeconds = 0.0f;
    uint32_t m_draws = 0, m_tris = 0;

    ID3D11VertexShader* m_vs = nullptr;
    ID3D11PixelShader*  m_ps = nullptr;
    ID3D11PixelShader*  m_psGlass = nullptr;
    ID3D11VertexShader* m_vsShadow = nullptr;
    ID3D11PixelShader*  m_psShadow = nullptr;
    ID3D11VertexShader* m_vsPre = nullptr;
    ID3D11PixelShader*  m_psPre = nullptr;
    ID3D11InputLayout*  m_il = nullptr;
    ID3D11Buffer*       m_instVB = nullptr;
    uint32_t            m_instCap = 0;
    ID3D11BlendState*        m_bsPremul = nullptr;
    ID3D11RasterizerState*   m_rsTwoSided = nullptr;
    ID3D11DepthStencilState* m_dsRead = nullptr;
    ID3D11Texture2D* m_tex[3] = {};
    ID3D11ShaderResourceView* m_srv[3] = {};
};

const char* carModelName(CarKind k);

} // namespace pm
