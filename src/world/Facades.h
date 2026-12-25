// =============================================================================
//  Facades.h - the houses the city boxes stand for.
//
//  City authors a house as a stack of boxes: that is what stops a car, a bullet
//  and a walker, and nothing here moves one of them. This module reads the list
//  and draws a building in the same place - a wall with real holes in it, a
//  window in every hole, a door, a stoop, a cornice, a roof.
//
//  Two kinds of geometry:
//
//   * WALLS are built per building, because no two have the same holes. They
//     are cheap: a grid of quads around the openings.
//   * Everything that repeats is a MODULE - a window, a sill, a bracket, a
//     flight of a fire escape - built once per level of detail and instanced.
//     A module's vertex is an offset from an ANCHOR, and the instance says how
//     far apart the anchors are. That is how one window mesh serves a hole of
//     any size without its frame getting fatter: the corners move, the 45 mm
//     stile stays 45 mm.
//
//  Colours come per building through tint slots, textures through two arrays
//  (2048 for the walls, 1024 for everything else), weather through what a
//  vertex knows about the ledge above it. See docs/city/facades.md.
//
//  Layout is in Facades.cpp, the module meshes in FacadesModules.cpp, the
//  drawing in FacadesRender.cpp - the first two build without a device.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {

class City;
class Renderer;

// ------------------------------------------------------------------ mesh ----
struct FacadeVertex {                 // 44 bytes
    Vec3    pos;                      // metres from the anchor
    int16_t anchor[4] = { 0, 0, 0, 0 };   // xyz: snorm * 4, in instance half sizes; w: per-piece random
    int8_t  nrm[4]    = { 0, 0, 127, 0 };
    int8_t  tan[4]    = { 127, 0, 0, 127 };
    float   uv[2]     = { 0, 0 };     // metres, or 0..1 for a sign
    uint8_t mat[4]    = { 0, 0, 255, 0 }; // x material, y tint slot, z ao, w flags
    int16_t wx[2]     = { -32767, 0 };    // x metres under a ledge / 32, y where across it / 4
};

struct FacadeMesh {
    std::vector<FacadeVertex> verts;
    std::vector<uint32_t>     idx;
};

// What a triangle is made of. Wall, Side and Trim are looked up per building.
enum class FMat : uint8_t {
    BrickFace = 0, BrickCommon, Plaster,                              // 2048 array
    Brownstone, Limestone, Granite, WoodPaint, WoodVarnish,
    Iron, Metal, Roof, Canvas, Cement,                                // 1024 array
    Count,
    Glass = 32, Sign, Lamp, Dark,
    Wall = 48, Side, Trim
};

// Whose colour it takes.
enum class FTint : uint8_t {
    Wall = 0, Side, Trim, Frame, Door, Accent, Cornice,               // the building's own
    Black = 8, Grey, Galvanised, White, Tar, Steps, Brass, Leaf, Soil
};

enum FFlag : uint8_t {
    FF_Ashlar   = 1,      // the shader cuts stone courses into it
    FF_Outdoor  = 2,      // faces the sky on its own; unused by shadows
    FF_NoWeather = 4,
    FF_Parallax = 8,      // a big flat wall: worth marching the relief up close
    FF_Curtain  = 16,     // glass: domestic (curtains, blinds)
    FF_Shop     = 32,     // glass: a shop window
    FF_Through  = 64      // glass: no room behind, only dark
};

enum class FModule : int {
    Win11 = 0, Win22, Win66, WinCross, WinSmall, WinArch,
    Sill, SillCorbel,
    LintelSlab, LintelHood, LintelPediment, LintelJack, LintelArch,
    ArchBrick, ArchFill,
    Shutters, AirCon, Grille, FlowerBox, BalconyRail,
    Door, DoorPair, SurroundPilaster, SurroundHood, BackDoor,
    Stoop, StoopRail, AreaHatch,
    CorniceCrown, CorniceBracket, CorniceDentil, FriezePanel, BrickCorbel,
    Coping, Belt, Quoin, WaterTable, Pilaster,
    Pipe, PipeHead, PipeShoe, PipeClamp,
    EscapePlatform, EscapeStair, EscapeLadder,
    ShopFront, SignBoard, Awning,
    Chimney, ChimneyPot, RoofVent, Bulkhead, WaterTank, Skylight, Antenna,
    Lamp, MeterBox, WallVent,
    Column, Entablature, Steps, Buttress, RoseWindow, Finial, GableRoof,
    Count
};

constexpr int kFacadeLods = 3;

struct FacadeInstance {               // 48 bytes
    Vec3  pos;
    float building = 0;               // index into the building constants
    Vec3  half = Vec3(1, 1, 1);
    float seed = 0;                   // 0..1
    float c = 1, s = 0;               // yaw
    float lit = 0;                    // glass: which fraction of the night it is lit for
    float misc = 0;                   // glass: room; sign: board; awning: stripe
};

// The module library: pure geometry, one mesh per (module, lod).
void buildFacadeModule(FModule m, int lod, FacadeMesh& out);

// ---------------------------------------------------------------- layout ----
// One wall of one building: its slice of the wall mesh and of the instances.
struct FacadeFace {
    Vec3 center, out;                 // of the wall plane
    float halfW = 0, halfH = 0;
    int   firstInstance = 0, instanceCount = 0;   // sorted by module
};

struct FacadeBuilding {
    Vec3 mn, mx;                      // everything it draws
    Vec3 coreMn, coreMx;              // the main mass
    uint32_t wallFirst = 0, wallCount = 0;        // indices
    uint32_t proxyFirst = 0, proxyCount = 0;      // shadow proxy indices
    FacadeFace faces[5];              // four walls and the roof
    float constants[10][4] = {};      // see facade.hlsl
};

struct FacadeStats {
    int buildings = 0, instances = 0, visible = 0, draws = 0;
    uint32_t triangles = 0;
    size_t textureBytes = 0, meshBytes = 0;
    double loadMs = 0;
};

class Facades {
public:
    Facades() {}
    ~Facades();
    Facades(const Facades&) = delete;
    Facades& operator=(const Facades&) = delete;

    // Reads the buildings out of the city and lays every one of them out.
    // Headless. Deterministic.
    void build(const City& city);

    // Meshes, textures, shaders. `assetRoot` is the assets folder; the sets are
    // under city\facades. False (with lastError) leaves valid() false, and the
    // game goes on drawing the boxes.
    bool createGpu(Renderer& r, const std::string& assetRoot);
    void releaseGpu();
    bool valid() const { return m_gpu != nullptr; }
    const std::string& lastError() const { return m_err; }

    // True when this entry of city.boxes() is drawn by this module now.
    bool replaces(int cityBox) const {
        return valid() && cityBox >= 0 && cityBox < (int)m_replaced.size() &&
               m_replaced[(size_t)cityBox] != 0;
    }
    // Where a shop window lights the pavement in front of it.
    std::vector<Vec3> shopfronts() const;

    // 0 by day, 1 at night - LightingState::lampDim is exactly it.
    void setNight(float n) { m_night = saturate(n); }

    // Once a frame, before the first pass.
    void beginFrame(const Vec3& camPos) { m_cam = camPos; m_fresh = false; }

    // The same call in every pass. The camera passes and the nearest sun
    // cascade get the real modules, every other shadow a plain shell.
    void draw(Renderer& r);

    const FacadeStats& stats() const { return m_stats; }
    const std::vector<FacadeBuilding>& buildings() const { return m_buildings; }
    const std::vector<FacadeInstance>& instances() const { return m_instances; }
    const FacadeMesh& walls() const { return m_walls; }

    float lodBias = 1.0f;             // > 1 keeps the detail further out

private:
    friend struct FacadeLayout;
    struct Gpu;
    void addRays(Renderer& r) const;

    std::vector<FacadeBuilding> m_buildings;
    std::vector<FacadeInstance> m_instances;
    std::vector<uint8_t>        m_instModule;      // parallel to m_instances
    std::vector<uint8_t>        m_replaced;
    FacadeMesh m_walls, m_proxy;

    Gpu*        m_gpu = nullptr;
    float       m_night = 0.0f;
    Vec3        m_cam;
    bool        m_fresh = false;       // the camera passes share one pick
    FacadeStats m_stats;
    std::string m_err;
};

} // namespace pm
