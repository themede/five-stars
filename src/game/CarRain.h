// =============================================================================
//  CarRain.h - the rain on the cars: beads, runs, road spray and the wipers.
//
//  A layer over bodies that have been drawn already, by whatever shader: the
//  same meshes a hair's breadth further out, blended, no depth written. So it
//  costs nothing on a dry day, and neither the paint nor the glass knows of it.
//
//  Once a frame, after Renderer::flushGlass:
//      begin(...)            a car
//      add(mesh, ...)        what it is made of, as often as needed
//      draw(...)             all of them
//  The meshes have to live until draw().
// =============================================================================
#pragma once
#include "../render/Renderer.h"
#include "BodyWater.h"
#include <vector>

namespace pm {

// Where a windscreen is, worked out from its mesh, and how it curves: the
// wipers move on it and the shader has to know what they have swept.
struct Windscreen {
    bool  ok = false;
    Vec3  foot, up, out;            // the middle of its lower edge; +x is across
    float half = 0.0f, height = 0.0f;
    static constexpr int kX = 13, kY = 9;
    float bulge[kY][kX] = {};       // m out of the plane

    void  fit(const std::vector<SimpleVertex>& v, const std::vector<uint32_t>& idx);
    float at(float x, float y) const;
    Vec3  point(float x, float y, float lift) const { return foot + Vec3(x, 0, 0) + up * y + out * (at(x, y) + lift); }
};

class CarRain {
public:
    bool init(Renderer& r);
    void release();

    struct Car {
        Mat4  toWorld;
        float ground = -0.5f;       // car space y of the road
        float seed = 0.0f;
        BodyWater water;
        const Windscreen* screen = nullptr;     // null: no wipers
    };
    // Off or too far to see any of it: false, and nothing need be added.
    bool begin(const Car& c, const Vec3& eye, const Renderer& r);
    void add(const GpuMesh& m, bool glass, const Mat4& toCar = Mat4::identity());
    void draw(Renderer& r, float wet, float rain);

private:
    struct Item { const GpuMesh* mesh; Mat4 toCar; int car; bool glass; };
    void blades(const Car& c, std::vector<SimpleVertex>& out) const;
    std::vector<Car>  m_cars;
    std::vector<Item> m_items;
    gpu::ConstantBuffer* m_cb = nullptr;
    int m_prog = -1;
};

} // namespace pm
