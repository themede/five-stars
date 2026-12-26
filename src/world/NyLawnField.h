// =============================================================================
//  NyLawnField.h - the lawns of the city on the graphics card.
//
//  NyLawns can paint any block of sixteen metres; this keeps those within a hundred
//  metres of the eye painted, on a thread of its own, in three small textures that
//  repeat, so that walking on only repaints what came into sight. The ground is drawn
//  by the park's shader over the flat sheet the city already has there, and GrassField
//  is told the tiles its blades stand on. Further off the sheet is all there is.
// =============================================================================
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Grass.h"
#include "NyLawns.h"

namespace pm {

class CityTerrain;

class NyLawnField : public GrassGround {
public:
    NyLawnField();
    ~NyLawnField() override;
    NyLawnField(const NyLawnField&) = delete;
    NyLawnField& operator=(const NyLawnField&) = delete;

    // `sets` lends its soil and grass and has to outlive this. Takes the lawns over.
    bool create(Renderer& r, const CityTerrain& sets, NyLawns&& lawns, std::string& error);
    void release();
    bool ready() const { return m_gpu != nullptr; }

    // Any lawn near enough to be more than its sheet.
    bool within(const Vec3& eye) const;
    // Every frame while within(), before the passes and before the grass. `wait`: until
    // everything in sight is painted, for a picture.
    void update(Renderer& r, const Vec3& eye, const Vec3& fwd, float fovY, float aspect, bool wait = false);
    // The ground itself, in the camera's passes.
    void draw(Renderer& r) const;

    void bind(Renderer& r) const override;
    void tiles(const Vec3& eye, float reach, std::vector<Tile>& out) const override;

    const NyLawns& lawns() const { return m_lawns; }
    size_t gpuBytes() const;
    int    drawn() const { return (int)(m_whole + m_edge); }
    int    waiting() const;

private:
    struct Gpu;
    struct Painter;
    static constexpr int kSlots = 16;            // blocks along the window
    struct Slot { int bx = 1 << 20, bz = 1 << 20; bool ready = false, some = false; NyLawns::Kind kind[64]; float y[64]; bool grass[64]; };

    NyLawns m_lawns;
    const CityTerrain* m_sets = nullptr;
    std::vector<Slot>  m_slot;
    std::vector<float> m_inst;
    uint32_t m_whole = 0, m_edge = 0;
    int m_prog = -1;
    Gpu* m_gpu = nullptr;
    std::unique_ptr<Painter> m_painter;
};

} // namespace pm
