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
//  It can also be laid over a park whose paths somebody else draws, anywhere in
//  the world (TerrainSettings::overlay, originX/Z): New York's is.
//
//  Units: metres, world XZ. Same left-handed coords as the rest.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {

class Renderer;
namespace gpu { class Texture; struct Sampler; class ConstantBuffer; }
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
    float originX = 0.0f, originZ = 0.0f;    // the middle of the square

    // Laid over paving that somebody else draws. The walks are then told with
    // addWalk and its like, at the height they are drawn at: the soil thins out
    // over their edges and the rest of them is cut out of this ground.
    bool  overlay       = false;
    float base          = 0.0f;     // how high the lawn is drawn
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
    float gravel = 0.0f;            // of an overlay: the height of the nearest paving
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
    // Of an overlay: the colour its leaves lie in (linear). They are drawn on the
    // ground for the distance, where nobody can tell them from leaves.
    void addTree(const Vec3& base, float crownRadius, float trunkRadius, const Vec3& leaf);
    float leavesAt(float x, float z) const;      // how thick they lie, 0..1, at their thickest
    // A trail somebody in particular treads, on top of the generated ones.
    void addTrail(const Vec3& a, const Vec3& b, float width = 0.45f, float strength = 0.8f);
    // For an overlay. y is the height the paving is drawn at.
    struct Rect { float x0, z0, x1, z1; };
    void addLawn(const Rect& r)                                      { m_lawns.push_back(r); }
    void addPavedRect(const Rect& r, float y)                        { m_paved.push_back({ PavedRect, y, 0.0f, { Vec3(r.x0, 0, r.z0), Vec3(r.x1, 0, r.z1) } }); }
    void addPavedDisc(const Vec3& c, float radius, float y)          { m_paved.push_back({ PavedDisc, y, radius, { c } }); }
    void addWalk(const std::vector<Vec3>& line, float half, float y) { m_paved.push_back({ PavedWalk, y, half, line }); }
    void addPavedShape(const std::vector<Vec3>& outline, float y)    { m_paved.push_back({ PavedShape, y, 0.0f, outline }); }
    // Bare soil and old leaves: under a hedge, round a pit.
    void addBed(const Rect& r)                                       { m_beds.push_back(r); }
    void clear();

    // Paints the masks. Pure CPU and threaded; call again if the inputs change.
    void bake();
    bool baked() const { return !m_c1.empty(); }

    TerrainSample sample(float x, float z) const;
    float shoreDistance(float x, float z) const;
    float heightAt(float x, float z) const;      // the walkable height; of an overlay, the one it is drawn at

    // ---- drawing -----------------------------------------------------------
    // `dir` is the folder of the painted sets (assets/city/ground). False with a
    // message when a set is missing; the caller then keeps its old ground.
    bool createGpu(Renderer& r, const std::string& dir, std::string& error);
    void releaseGpu();
    bool ready() const { return m_gpu != nullptr; }

    // In the prepass and in the scene pass. A flat plane casts nothing, so in
    // the shadow passes this draws nothing either.
    void draw(Renderer& r) const;
    // For ground laid somewhere else with the same soil and grass (NyLawnField): its
    // constants say so, bindOther() binds the sets with that ground's own masks.
    struct Window { float span, height; };                      // metres its masks repeat after; metres one unit of height is
    gpu::ConstantBuffer* windowConstants(Renderer& r, const Window& w) const;
    void refresh(gpu::ConstantBuffer* cb, const Window& w) const;        // after the season has moved
    void bindOther(Renderer& r, gpu::Texture* c0, gpu::Texture* c1, gpu::Texture* leaf, gpu::Sampler* repeat, gpu::ConstantBuffer* cb) const;

    // Textures t10-t14, samplers s4 and s5, constants b11: for Grass too, which
    // reads the same masks in its vertex shader.
    void bind(Renderer& r) const;

    // The time of the year: how much of the leaf litter lies (1 as painted), how far
    // the grass has gone to straw and how many leaves are down, 0..1. Any time; it is
    // one constant.
    void setSeason(float litter, float straw, float leaves) { m_litter = litter; m_straw = straw; m_leaves = leaves; }
    // Bytes on the card.
    size_t gpuBytes() const { return m_gpuBytes; }

    const TerrainSettings& cfg() const { return settings; }
    // Seconds spent in the last bake() and in loading the sets.
    float bakeSeconds() const { return m_bakeSec; }
    float loadSeconds() const { return m_loadSec; }

    TerrainSettings settings;

private:
    struct Solid { Vec3 c, h; float yaw; };
    struct Tree { Vec3 p; float crown, trunk; Vec3 leaf; };
    struct Trail { Vec3 a, b; float w, s; };
    enum PavedKind { PavedRect, PavedDisc, PavedWalk, PavedShape };
    struct Paved { PavedKind kind; float y, r; std::vector<Vec3> p; };
    struct Gpu;

    void makeTrails(const std::vector<float>& path, std::vector<float>& wear, int N, float cell) const;
    void layPaved(std::vector<float>& path, std::vector<float>& high, int N, float cell) const;
    bool overlayMesh(Renderer& r) const;

    const Water*  m_water = nullptr;
    const Ground* m_ground = nullptr;
    Vec3 m_plaza;
    bool m_hasPlaza = false;
    std::vector<Solid> m_solids;
    std::vector<Tree>  m_trees;
    std::vector<Trail> m_trails;
    std::vector<Rect>  m_lawns, m_beds;
    std::vector<Paved> m_paved;
    std::vector<uint8_t> m_leaf;            // kLeafN squared: colour of the fallen leaves, how thick
    float  m_litter = 1.0f, m_straw = 0.0f, m_leaves = 0.0f;
    size_t m_gpuBytes = 0;

    // path, hard, prop, gravel as 16 bit signed; turf, wear, litter, wild as bytes
    std::vector<int16_t> m_c0;
    std::vector<uint8_t> m_c1;
    float m_bakeSec = 0.0f, m_loadSec = 0.0f;
    int   m_prog = -1;               // the renderer keeps the program itself

    Gpu* m_gpu = nullptr;
};

} // namespace pm
