// =============================================================================
//  StreetProps.h - what the boxes of the street really look like.
//
//  The game knows its street furniture as boxes: the crowd walks round them, a
//  bumper shoves them, a round tips them over, a fence bay breaks and is gone.
//  None of that changes here. This module only replaces the DRAWING: it looks
//  at what the game already knows about a box - its size, its material, its
//  mass, where it stands - and says which model stands for it. From then on the
//  model follows the world matrix the game would have drawn the box with, and
//  disappears with it.
//
//  Three decisions worth stating:
//
//   * a model is authored to the box it replaces, in metres, and the box's
//     matrix carries a scale. So an instance is "model space -> unit box ->
//     the prop's own matrix", and whatever physics does to that matrix - a
//     bench on its back, a post leaning fifteen degrees - the model does too.
//   * several boxes are often one thing: a lamp is a post, a cap and a head. One
//     of them leads and carries the model, the others are simply not drawn.
//   * the vertex carries what a shared texture cannot: occlusion, a tint mask,
//     how sheltered from the rain a stone is. A slat's wood is painted once and
//     worn by forty slats; the dark under each of them is its own.
//
//  PropSet is the machinery (library + instances + classifier bookkeeping) and
//  is shared with Landmarks.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../core/Math.h"
#include "../weapon/WeaponTypes.h"

namespace pm {
namespace gpu { class DeviceBuffer; class Texture; struct Sampler; }

class Renderer;

constexpr int kPropLods = 3;

struct PropModelInfo {
    std::string name;
    Vec3 half;            // the box it was made for
    Vec3 pivot;           // where that box is centred, in model space
    Vec3 lo, hi;          // what it really occupies
    Vec3 centre;
    float radius = 1.0f;
    struct Lod { uint32_t first = 0, opaque = 0, cut = 0, base = 0; } lod[kPropLods];
};

// One mesh file and one painted atlas, shared by everything drawn out of it.
class PropLibrary {
public:
    // `dir` holds <name>.mesh and <name>_Color/_NormalDX/_Roughness/... .png.
    // `detail` is the strip of close-up tiles (assets/city/props/detail.png).
    bool load(Renderer& gfx, const std::string& dir, const std::string& name,
              const std::string& detail, std::string& error);
    void release();
    bool valid() const { return m_vb != nullptr; }

    int find(const char* name) const;
    int count() const { return (int)m_models.size(); }
    const PropModelInfo& model(int i) const { return m_models[(size_t)i]; }

    size_t gpuBytes() const { return m_gpuBytes; }
    float  loadMs() const { return m_loadMs; }

private:
    friend class PropSet;
    std::vector<PropModelInfo> m_models;
    gpu::DeviceBuffer* m_vb = nullptr;
    gpu::DeviceBuffer* m_ib = nullptr;
    gpu::Texture* m_albedo = nullptr;
    gpu::Texture* m_normal = nullptr;
    gpu::Texture* m_orm = nullptr;
    gpu::Texture* m_detail = nullptr;
    size_t m_gpuBytes = 0;
    float  m_loadMs = 0.0f;
};

struct PropStats { int instances = 0, drawn = 0, draws = 0; uint32_t triangles = 0; };

// What the classifier is allowed to look at. `Prop` in main.cpp has all of it.
struct PropBox {
    Vec3 center, half, tint;             // half of zero = nothing to look at
    Surface surface = Surface::Default;
    float mass = 0.0f;
    int breakable = -1;
};

struct PropLamp {
    Vec3  pos;
    Vec3  color = Vec3(1, 1, 1);
    float fixture = 18.0f;      // emissive strength of the fitting at full night
    bool  spot = true;          // false = one of the low colour washes
};

// A thing nobody bumps into yet: a model with no box behind it. `half` is the
// box it would need if the game wants one.
struct PropDecor { const char* model; Vec3 pos; float yaw; Vec3 half; float scale = 1.0f; };

class PropSet {
public:
    virtual ~PropSet() {}

    const PropLibrary& library() const { return m_lib; }
    bool valid() const { return m_lib.valid() && m_prog >= 0; }
    // Buffers and textures. The programs belong to the renderer.
    void release() { m_lib.release(); m_prog = m_progCut = -1; }

    // True = this box is drawn by us (or is a part of something we draw): the
    // game must not draw its cube, in any pass.
    bool owns(int prop) const {
        return prop >= 0 && prop < (int)m_slot.size() && m_slot[(size_t)prop] != kFree;
    }

    // Once a frame, before the shadow passes. `night` 0..1 drives the lamps.
    void beginFrame(const Vec3& camera, float night, float time);
    // Every prop, every frame, with the matrix the cube would have been drawn
    // with (leaning included). Does nothing for a prop that is not ours.
    void place(int prop, const Mat4& world, bool gone);

    // The same call in every pass: cascades, lamp tiles, cube faces, prepass,
    // scene. Culls, picks the level and draws instanced.
    void draw(Renderer& gfx);

    // Things without a box.
    int  addDecor(const char* model, const Vec3& pos, float yaw, float scale = 1.0f,
                  const Vec3& tint = Vec3(1, 1, 1));
    void clearDecor();

    const PropStats& stats() const { return m_stats; }     // of the last draw()

protected:
    static const int kFree = -1, kPart = -2;
    struct Instance {
        int   model = -1;
        Mat4  fit;                // model space -> unit box
        Mat4  world;              // model space -> world
        Vec3  tint = Vec3(1, 1, 1);
        float fixture = 0.0f;
        float seed = 0.0f;
        bool  shown = false, decor = false;
        Vec3  centre;             // world, of the bounding sphere
        float radius = 0.0f;
        float lodDist = 0.0f;
    };
    bool initPrograms(Renderer& gfx, std::string& error);
    // Makes `prop` the leader of a model. `yaw` turns the model inside the box
    // (in quarter turns), `span` stretches it to a run other than authored.
    void lead(int prop, int model, int quarter = 0, const Vec3& span = Vec3(0, 0, 0));
    void part(int prop);
    void ensure(int props);
    void refresh(Instance& in);

    PropLibrary m_lib;
    std::vector<int> m_slot;                 // prop -> instance, kPart or kFree
    std::vector<Instance> m_inst;
    Vec3  m_camera;
    float m_night = 0.0f, m_time = 0.0f;
    PropStats m_stats;
    int m_prog = -1, m_progCut = -1;

private:
    gpu::Sampler* m_samp = nullptr;          // the device's, not ours
    std::vector<uint32_t> m_pick;            // scratch
    std::vector<float>    m_rows;            // scratch: what the instance stream gets
};

// -----------------------------------------------------------------------------
class StreetProps : public PropSet {
public:
    bool load(Renderer& gfx, const std::string& dir, std::string& error);

    // After every prop has been pushed and before the loop. Works on anything
    // with center, half, tint, surface, mass, breakable and batched; what is
    // batched CityRender already draws, and it is left alone.
    template <class P> void classify(const std::vector<P>& props) {
        std::vector<PropBox> b(props.size());
        for (size_t i = 0; i < props.size(); ++i) {
            if (props[i].batched) continue;
            b[i].center = props[i].center; b[i].half = props[i].half;
            b[i].tint = props[i].tint; b[i].surface = props[i].surface;
            b[i].mass = props[i].mass; b[i].breakable = props[i].breakable;
        }
        classifyBoxes(b.data(), (int)b.size());
    }
    void classifyBoxes(const PropBox* b, int n);

    // The lights the game places. A park lamp gets the colour of its own light;
    // a light with nothing under it gets a post (spots) or a stub (the washes),
    // and the game no longer draws its floating cube.
    void setLamps(const PropLamp* lamps, int n);

    // Letter boxes, signs, a bicycle: the furniture a street has and the box
    // list does not. Optional; `half` says what box each would need.
    static std::vector<PropDecor> streetDecor();
};

} // namespace pm
