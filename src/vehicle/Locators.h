// =============================================================================
//  Locators.h - named support points on a car.
//
//  The chassis is the physics. The body mesh is the look. This is the third
//  thing: the places other systems point at. A wheel plant, a seat, a door
//  handle, a lamp. They are not bones and they do not deform anything - they
//  are markers, evaluated from the current chassis pose, looked up by a
//  stable name.
//
//  Layout numbers are the same ones `doorwayFor` and `cockpitFor` already
//  used, and the panel / lamp centres match VehicleDamage, so a handle the
//  climb reads and a `door_l` queried here cannot drift apart.
// =============================================================================
#pragma once
#include "Chassis.h"

namespace pm {

constexpr int kVehicleLocatorMax = 28;

// Magenta on purpose: F3 already draws the chassis in grey / green / yellow.
inline Vec3 vehicleLocatorColor() { return Vec3(0.95f, 0.30f, 0.88f); }

// A hatch and a van have a second row. A sports car that sits on the road
// does not, even when the body is long enough to look like it might.
inline bool chassisHasRearSeats(const ChassisSpec& spec) {
    return spec.kind!=CarKind::BoxTruck && spec.bodyHeight >= 1.35f && spec.bodyLength >= 4.20f;
}

// The light emitter and damage volume share the same mounting point.
inline Vec3 vehicleLampLocal(const ChassisSpec& ch, bool head, bool right) {
    float sx = right ? 1.f : -1.f;
    // Optical centres measured on the fitted bodies. Height is relative
    // to the road, Z relative to the sprung mass, X mirrored for the left.
    struct Pair { Vec3 front, rear; };
    static const Pair lights[] = {
        {{.538f,.698f,1.628f},{.646f,.668f,-2.233f}}, // classic compact
        {{.668f,.644f,1.638f},{.734f,.918f,-2.041f}}, // hot hatch
        {{.666f,.580f,1.770f},{.760f,.840f,-1.960f}}, // coupe
        {{.657f,.725f,1.993f},{.537f,.785f,-2.486f}}, // muscle
        {{.619f,.674f,1.898f},{.618f,.761f,-2.233f}}, // rally
        {{.793f,.865f,2.040f},{.882f,.758f,-2.778f}}, // van
        {{.707f,.685f,1.929f},{.527f,.868f,-2.187f}}, // EV
        {{.683f,.650f,1.746f},{.634f,.792f,-2.268f}}, // sedan
        {{.646f,.698f,1.915f},{.574f,.872f,-2.434f}}, // wagon
        {{.614f,.859f,1.857f},{.918f,.927f,-2.508f}}, // SUV
        {{.549f,1.f,3.034f},{.818f,.662f,-2.725f}},    // delivery
        {{.757f,.964f,3.226f},{.963f,1.222f,-3.277f}} // bus
    };
    static_assert(sizeof(lights)/sizeof(lights[0])==kOriginalCars);
    if (const auto* v=fleetVariant(ch.kind)) {
        const auto& lamp=head?v->head:v->tail;
        return Vec3(sx*lamp.x,lamp.y-ch.cgHeight,lamp.z);
    }
    if (unsigned(ch.kind)<kOriginalCars) {
        const Pair& p=lights[(int)ch.kind];
        Vec3 lamp=head?p.front:p.rear;
        return Vec3(sx*lamp.x,lamp.y-ch.cgHeight,lamp.z);
    }
    return Vec3(sx*(head?.34f:.35f)*ch.bodyWidth,
                -ch.cgHeight+(head?.46f:.47f)*ch.bodyHeight,
                (head?.505f:-.455f)*ch.bodyLength);
}

// ---- shared layout (body space, CG origin) --------------------------------
// Kept as free functions so VehicleEntry / Seated can call them instead of
// carrying a second copy of the same millimetres.

struct VehicleDoorLocal {
    Vec3 handleOuter, handleInner, hinge, sill, roofGrab, stand;
    Vec3 hingeAxis = Vec3(0, 1, 0);
};

inline VehicleDoorLocal vehicleDoorLocal(float cgHeight, float groundClearance,
                                         float bodyWidth, float bodyLength,
                                         bool leftSide, float cabForward = 0.f) {
    VehicleDoorLocal d;
    const float side = leftSide ? -1.0f : 1.0f;
    const float halfW = bodyWidth * 0.5f;
    const float floorY = -cgHeight + groundClearance + 0.06f;
    const float doorZ = 0.08f + cabForward;
    const float L = std::max(bodyLength, 3.0f);
    d.hinge       = Vec3(side * halfW,            floorY + 0.18f, doorZ + 0.52f);
    d.hingeAxis   = Vec3(0.0f, side < 0.0f ? 1.0f : -1.0f, 0.0f);
    d.handleOuter = Vec3(side * (halfW + 0.03f),  floorY + 0.70f, doorZ - 0.22f * L / 4.3f);
    d.handleInner = Vec3(side * (halfW - 0.07f),  floorY + 0.70f, doorZ - 0.22f * L / 4.3f);
    d.sill        = Vec3(side * (halfW - 0.10f),  floorY + 0.10f, doorZ);
    d.roofGrab    = Vec3(side * (halfW - 0.16f),  floorY + 1.02f, doorZ + 0.04f);
    d.stand       = Vec3(side * (halfW + 0.70f), -cgHeight,       doorZ);
    return d;
}

struct VehicleCabinLocal {
    Vec3  hip, wheelHub;
    Vec3  pedalBrake, pedalGas;     // left foot / right foot in this cockpit
    Quat  wheelRot = Quat::identity();
    float wheelRadius = 0.175f;
};

inline VehicleCabinLocal vehicleCabinLocal(float cgHeight, float groundClearance,
                                           float bodyWidth, bool driverOnLeft = true, float cabForward = 0.f) {
    VehicleCabinLocal c;
    // Raised footwell on tall chassis. Apply the lift once to the complete
    // cockpit so the pedals, hands, camera and seat mesh stay in register.
    const float floorY = -cgHeight + groundClearance + 0.06f +
                         std::max(0.f,cgHeight-.56f)*1.18f;
    const float side = (driverOnLeft ? -1.f : 1.f)*(cabForward>0.f ? bodyWidth*.19f : .36f);
    c.hip = Vec3(side, floorY + 0.22f, -0.10f+cabForward);
    c.wheelRadius = std::min(0.185f, bodyWidth * 0.10f);
    c.wheelHub = Vec3(side, c.hip.y + 0.34f, c.hip.z + 0.40f);
    const Vec3 axis = normalize(Vec3(0.0f, 0.42f, -0.91f));
    const Vec3 up = normalize(Vec3(0.0f, 0.91f, 0.42f));
    c.wheelRot = quatFromBasis(cross(up, axis), up, axis);
    c.pedalBrake = Vec3(side - 0.13f, floorY + 0.02f, c.hip.z + 0.60f);
    c.pedalGas   = Vec3(side + 0.10f, floorY + 0.03f, c.hip.z + 0.62f);
    return c;
}

// Wheel contact XZ in body space, on the ground plane (y = -cgHeight). Same
// track / wheelbase split Vehicle::rebuild uses for the suspension anchors.
inline Vec3 vehicleWheelPlantLocal(const ChassisSpec& spec, int i) {
    const float L = std::max(spec.wheelbase, 0.5f);
    const float fw = clampf(spec.frontWeight, 0.2f, 0.8f);
    const float track = wheelIsFront(i) ? spec.trackFront : spec.trackRear;
    const float x = (wheelIsLeft(i) ? -0.5f : 0.5f) * track;
    const float z = wheelIsFront(i) ? (L - fw * L) : -(fw * L);
    return Vec3(x, -spec.cgHeight, z);
}

struct VehicleLocator {
    const char* name = "";
    Vec3  localPos;                          // body space, CG origin
    Quat  localRot = Quat::identity();
    Vec3  worldPos;
    Quat  worldRot = Quat::identity();
    int   wheel = -1;                        // WheelId, or -1
};

class VehicleLocators {
public:
    void bind(const ChassisSpec& spec, bool driverOnLeft = true);

    // Live wheels use the contact patch the chassis just solved. Everything
    // else is the bind local, rotated by the body.
    void evaluate(const Vehicle& car);
    void evaluate(const Vec3& origin, const Quat& bodyRot);

    int  count() const { return m_count; }
    bool hasRearSeats() const { return m_rear; }
    const ChassisSpec& spec() const { return m_spec; }

    int  find(const char* name) const;
    bool has(const char* name) const { return find(name) >= 0; }

    const VehicleLocator* get(const char* name) const;
    const VehicleLocator& at(int i) const { return m_list[i]; }

    bool worldMatrix(const char* name, Mat4& out) const;
    bool worldPosition(const char* name, Vec3& out) const;

private:
    void add(const char* name, const Vec3& local, const Quat& rot, int wheel = -1);
    void writeWorld(int i, const Vec3& origin, const Quat& bodyRot);

    ChassisSpec    m_spec;
    VehicleLocator m_list[kVehicleLocatorMax];
    int            m_count = 0;
    bool           m_rear = false;
};

} // namespace pm
