// =============================================================================
//  RoadsVisual.h - the street on the GPU.
//
//  Owns what RoadsLayout produced - one mesh, a decal list, a control map - and
//  the painted tiles from assets/city/roads, and draws all of it with one program
//  of its own (shaders/road.hlsl). It is a module of the renderer's rather than a
//  user of it, like the post chain: drawStatic could not carry a decal grid.
//
//  It uses the slots a module may use (Renderer.h, bindProgram) and draws in the
//  prepass and the scene pass. The traffic lights stay with RoadsRender.cpp, and
//  so does the plain street that is drawn when the painted sets are not on disk.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../render/Renderer.h"
#include "RoadsLayout.h"

namespace pm {

class RoadsVisual {
public:
    // Returns false, with `error` set, when a set is missing or a shader does not
    // compile; nothing is left half built.
    bool init(Renderer& r, const RoadNet& net, const std::vector<RoadPaving>& paving,
              const std::string& assetRoot, std::string& error);
    void release();
    bool ready() const { return m_mesh.vb != nullptr; }

    void draw(Renderer& r) const;

    // Where the time went at load, and how much was loaded.
    struct Stats { float layoutMs = 0, decodeMs = 0, encodeMs = 0; float textureMB = 0; int verts = 0, tris = 0, decals = 0; };
    const Stats& stats() const { return m_stats; }
    const RoadsLayout& layout() const { return m_layout; }

private:
    bool loadTiles(Renderer& r, const std::string& root, std::string& error);
    bool buildNoise(gpu::Device* dev);
    bool buildBuffers(gpu::Device* dev);

    RoadsLayout m_layout;
    Stats       m_stats;

    GpuMesh     m_mesh;
    int         m_prog = -1;                     // the renderer keeps the program itself

    gpu::Texture* m_tex[4] = {};                 // colour+height, normal, rough+ao, metal
    gpu::Texture *m_control = nullptr, *m_noise = nullptr, *m_symbols = nullptr;
    // The decal list and its grid. Lists, but read as textures: that is the one
    // kind of table the device has.
    gpu::Texture *m_decals = nullptr, *m_cells = nullptr, *m_cellIndex = nullptr;
    gpu::ConstantBuffer* m_cb = nullptr;
    gpu::Sampler *m_wrap = nullptr, *m_clamp = nullptr;    // the device's
};

} // namespace pm
