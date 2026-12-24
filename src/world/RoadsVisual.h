// =============================================================================
//  RoadsVisual.h - the street on the GPU.
//
//  Owns what RoadsLayout produced - one mesh, a decal list, a control map - and
//  the painted tiles from assets/city/roads, and draws all of it with one program
//  of its own (shaders/road.hlsl). It is a module of the renderer's rather than a
//  user of it, like the post chain: drawStatic could not carry a decal grid.
//
//  It binds high slots (t40.., b12, s10..) that nothing else in the engine uses,
//  and leaves every state object as the renderer set it, so it can sit anywhere
//  inside the depth prepass, the scene pass or a shadow pass.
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
    bool reloadShaders(Renderer& r, std::string& error);

    void drawSurface(Renderer& r, bool depthOnly) const;
    void drawSignals(Renderer& r, const RoadNet& net, bool depthOnly) const;

    // Where the time went at load, and how much was loaded.
    struct Stats { float layoutMs = 0, decodeMs = 0, encodeMs = 0, shaderMs = 0; float textureMB = 0; int verts = 0, tris = 0, decals = 0; };
    const Stats& stats() const { return m_stats; }
    const RoadsLayout& layout() const { return m_layout; }

private:
    bool loadTiles(Renderer& r, const std::string& root, std::string& error);
    bool loadSignals(Renderer& r, const std::string& root, std::string& error);
    bool buildNoise(ID3D11Device* dev);
    bool buildBuffers(ID3D11Device* dev);

    RoadsLayout m_layout;
    Stats       m_stats;

    GpuMesh     m_mesh;
    GpuProgram  m_progScene, m_progPre;

    ID3D11Texture2D*          m_tex[4] = {};     // colour+height, normal, rough+ao, metal
    ID3D11ShaderResourceView* m_srv[4] = {};
    ID3D11Texture2D*          m_controlTex = nullptr;
    ID3D11ShaderResourceView* m_controlSRV = nullptr;
    ID3D11Texture2D*          m_noiseTex = nullptr;
    ID3D11ShaderResourceView* m_noiseSRV = nullptr;
    ID3D11Texture2D*          m_symbolTex = nullptr;
    ID3D11ShaderResourceView* m_symbolSRV = nullptr;
    ID3D11Buffer*             m_decalBuf = nullptr;
    ID3D11ShaderResourceView* m_decalSRV = nullptr;
    ID3D11Buffer*             m_cellBuf = nullptr;
    ID3D11ShaderResourceView* m_cellSRV = nullptr;
    ID3D11Buffer*             m_indexBuf = nullptr;
    ID3D11ShaderResourceView* m_indexSRV = nullptr;
    ID3D11Buffer*             m_cb = nullptr;
    ID3D11SamplerState*       m_wrap = nullptr;
    ID3D11SamplerState*       m_clamp = nullptr;

    // Traffic signals: one mesh per model and level, drawn instanced.
    static const int kSignalLods = 3;
    struct SignalMesh { GpuMesh body[kSignalLods]; };
    SignalMesh    m_signal[(int)SignalModel::Count];
    GpuMesh       m_lensVehicle, m_lensPed;
    ID3D11Buffer* m_instBuf = nullptr;
    int           m_instCapacity = 0;
    GpuProgram    m_progSigScene, m_progSigPre, m_progSigShadow, m_progLensScene, m_progLensPre;
    ID3D11Texture2D*          m_sigTex[3] = {};
    ID3D11ShaderResourceView* m_sigSRV[3] = {};
    bool          m_hasSignals = false;
};

} // namespace pm
