// =============================================================================
//  CurbCarsRender.h - the cars at the kerbs on the graphics card.
//
//  Not an NyMover: those are drawn untinted, without clear glass and one skin at a
//  time, and a car is colour, chrome and glass. The plan (CurbCarsPlan) says what is
//  drawn as what; this keeps the merged meshes for it, made anew on the stock's
//  thread when a car has come or gone.
//
//      update()   once a frame before the passes, after CurbCars::update
//      draw()     in every pass of the frame; clear glass goes to Renderer::queueGlass
// =============================================================================
#pragma once
#include <unordered_map>
#include "CurbCarsStock.h"

namespace pm {

class CurbCarsRender {
public:
    ~CurbCarsRender() { release(); }
    void create(CurbCarStock& stock) { m_stock = &stock; }
    void release();
    void update(Renderer& gfx, const CurbCars& curb, const Vec3& eye, float dt);
    void draw(Renderer& gfx, const CurbCars& curb, bool depthOnly);

    // Draw calls of the last frame, by CurbPass; shadows are all the cascades together.
    struct Stats { int draws[3] = {}; int meshes = 0; double microseconds = 0; };
    const Stats& stats() const { return m_last; }

private:
    struct Street {                      // a row or a square, merged
        GpuMesh  paint, trim, gloss;
        Vec3     origin;
        uint32_t version = 0, asked = 0; // of what is on the card, of what is on order
        uint64_t ticket = 0;             // 0: nothing on order
        float    idle = 0;
        bool     there = false;
        void release() { paint.release(); trim.release(); gloss.release(); there = false; }
    };
    static int keyOf(const CurbItem& i) { return i.index * 4 + (int)i.show - (int)CurbShow::Row; }
    void order(const CurbCars& curb, const CurbItem& i, Street& s, uint32_t version);

    CurbCarStock* m_stock = nullptr;
    CurbCarsPlan  m_plan;
    std::unordered_map<int, Street> m_streets;
    std::vector<CurbPose> m_cars;
    Stats m_now, m_last;
};

} // namespace pm
