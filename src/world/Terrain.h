// =============================================================================
//  Terrain.h - what the ground of the city LOOKS like.
//
//  Ground.h says what a foot or a tyre is standing on and never changes its mind
//  about it; this says what is drawn there. The two read the same lawns, paths,
//  roads and sea, but this one is allowed to be soft about it: a path that Ground
//  knows as a rectangle is drawn with a ragged edge, soil washed over the last
//  row of blocks and a strip trodden bare beside it. Nothing here is ever asked
//  for a height - the mesh is the same field the bodies walk on.
//
//  Two halves:
//
//    * bake() - on the CPU, once: from the lawns, the paths, the road net, the
//      boxes and the trees it paints distance fields and cover masks over the
//      whole map. Grass.cpp grows from the very same masks, which is why there is
//      never a blade where the ground shows paving.
//    * the shader (terrain.hlsl) - nine painted layers in a texture array, blended
//      by height at the borders, with paving laid block by block: a block is
//      either there or it is not, so no block is ever cut by the edge of a path.
//
//  Units: metres, world XZ. Same left-handed coords as the rest.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"

struct ID3D11ShaderResourceView;
struct ID3D11Buffer;

namespace pm {

class Renderer;
class Water;
class Ground;

struct TerrainSettings {
    float halfSize      = 190.0f;   // the map is a square this far each way
    int   maskSize      = 2048;     // texels across it
    float pavementWidth = 4.5f;     // slab outside the asphalt: nothing of ours shows there
    float plazaRadius   = 9.0f;     // setts in rings round the plaza centre, blocks elsewhere
    float grassDistance = 64.0f;    // where GrassField stops drawing blades
    int   trails        = 18;       // desire lines trodden across the lawns
    float sandFrom      = -11.0f;   // shore distance where the soil starts turning into sand
    float sandFull      = -5.5f;    // ... and where it is nothing but sand
};

// One look at the masks. Distances are positive outside the thing.
struct TerrainSample {
    float path = 1.5f;              // metres to the edge of a park walk, clamped
    float hard = 4.0f;              // metres to asphalt, pavement or a building, clamped
    float prop = 2.0f;              // metres to a small solid: a bench leg, a fence, a trunk
    float turf = 0.0f;              // 0..1 grass cover
    float wear = 0.0f;              // 0..1 trodden bare
    float litter = 0.0f;            // 0..1 fallen leaves
    float wild = 0.0f;              // 0 mown .. 1 left to grow
    float gravel = 0.0f;
    float shore = -100.0f;          // metres out to sea; negative on land
};

class CityTerrain {
public:
    CityTerrain() = default;
    ~CityTerrain();
    CityTerrain(const CityTerrain&) = delete;
    CityTerrain& operator=(const CityTerrain&) = delete;

    // ---- what it is derived from ------------------------------------------
    void setWater(const Water* w)   { m_water = w; }
    void setGround(const Ground* g) { m_ground = g; }     // lawns, paths, road net
    void setPlaza(const Vec3& c)    { m_plaza = c; m_hasPlaza = true; }
    // Anything that stands on the ground. Boxes that hang above it are ignored.
    void addSolid(const Vec3& center, const Vec3& half, float yaw = 0.0f);
    // Roots, shade and leaf fall.
    void addTree(const Vec3& base, float crownRadius, float trunkRadius = 0.25f);
    // A trail somebody in particular treads, on top of the generated ones.
    void addTrail(const Vec3& a, const Vec3& b, float width = 0.45f, float strength = 0.8f);
    void clear();

    // Paints the masks. Pure CPU and threaded; call again if the inputs change.
    void bake();
    bool baked() const { return !m_c1.empty(); }

    TerrainSample sample(float x, float z) const;
    float shoreDistance(float x, float z) const;
    float heightAt(float x, float z) const;      // the walkable height, unchanged

    // ---- drawing -----------------------------------------------------------
    // `dir` is the folder of the painted sets (assets/city/ground). False with a
    // message when a set is missing; the caller then keeps its old ground.
    bool createGpu(Renderer& r, const std::string& dir, std::string& error);
    void releaseGpu();
    bool ready() const { return m_gpu != nullptr; }
    bool reloadShaders(Renderer& r, std::string& error);

    // In the depth prepass pass depthOnly = true, in the scene pass false. A flat
    // plane casts nothing, so it has no business in the shadow passes.
    void draw(Renderer& r, bool depthOnly) const;

    // For Grass, which reads the same masks in its vertex shader.
    void bindForVertex(Renderer& r) const;
    void unbindVertex(Renderer& r) const;

    const TerrainSettings& cfg() const { return settings; }
    // Seconds spent in the last bake() and in loading the sets.
    float bakeSeconds() const { return m_bakeSec; }
    float loadSeconds() const { return m_loadSec; }
    float shaderSeconds() const { return m_shaderSec; }   // of which compiling

    TerrainSettings settings;

private:
    struct Solid { Vec3 c, h; float yaw; };
    struct Tree  { Vec3 p; float crown, trunk; };
    struct Trail { Vec3 a, b; float w, s; };
    struct Gpu;

    void makeTrails(const std::vector<float>& path, std::vector<float>& wear, int N, float cell) const;

    const Water*  m_water = nullptr;
    const Ground* m_ground = nullptr;
    Vec3 m_plaza;
    bool m_hasPlaza = false;
    std::vector<Solid> m_solids;
    std::vector<Tree>  m_trees;
    std::vector<Trail> m_trails;

    // path, hard, prop, gravel as 16 bit signed; turf, wear, litter, wild as bytes
    std::vector<int16_t> m_c0;
    std::vector<uint8_t> m_c1;
    float m_bakeSec = 0.0f, m_loadSec = 0.0f, m_shaderSec = 0.0f;

    Gpu* m_gpu = nullptr;
};

} // namespace pm
