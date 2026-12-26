// =============================================================================
//  BikeModel.h - what a motorcycle looks like: made here, by code, from its def.
//
//  One mesh per slot of the def (tank, seat, fork, exhaust, mirror_l ...), in
//  the def's axes, so that a part can be changed, painted or torn off by its
//  name; and the two wheels, about their own centres. Our own designs.
//
//  Building is free of the renderer (tests, tools); upload() and draw() are not.
// =============================================================================
#pragma once
#include <vector>
#include "../render/MeshBuilder.h"
#include "../vehicle/Bike.h"

namespace pm {

class BikeModel {
public:
    // What a piece moves with: Bike's matrix of the same name.
    enum class On : uint8_t { Body = 0, Fork, Slider, Arm, WheelFront, WheelRear };
    enum class Light : uint8_t { None = 0, Head, Tail, Indicator };

    struct Piece {
        SimpleMeshData mesh;
        On    on = On::Body;
        Light light = Light::None;
        int   part = -1;                 // of the def; -1 a wheel
        int   stand = 0;                 // 1: the side stand folded, 2: out, on the road
        bool  glass = false;             // seen through: the windscreen
        GpuMesh gpu;
    };

    // Any def with single wheels. The three of assets/vehicles have designs of
    // their own by name; another gets the one its engine and size are closest to.
    void build(const VehicleDef& def);
    void upload(Renderer& gfx);

    struct Look {
        Vec3  paint = Vec3(0.55f, 0.03f, 0.02f);
        float head = 1.0f, brake = 0.0f;  // 0..1 the lamps
        int   indicator = 0;              // -1 left, 1 right, lit right now
    };
    // Every pass: shadows and depth as well. `gone`: parts torn off, by index.
    void draw(Renderer& gfx, const Bike& bike, const Look& look, bool shadowPass, const std::vector<char>* gone = nullptr) const;

    const std::vector<Piece>& pieces() const { return m_pieces; }
    static Mat4 matrixOf(const Bike& bike, On on);
    // What its lamps throw on the road; `dark` 0 by day .. 1 at night.
    void lights(Renderer& gfx, const Bike& bike, const Look& look, float dark) const;
    static Vec3 usualPaint(const VehicleDef& def);

private:
    std::vector<Piece> m_pieces;
};

} // namespace pm
