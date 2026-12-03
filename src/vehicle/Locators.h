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
// does not, even when the body is long enough to look like it might - and what
// is behind the driver of a box truck is a box.
inline bool chassisHasRearSeats(const ChassisSpec& spec) {
    return spec.bodyHeight >= 1.35f && spec.bodyHeight < 2.80f &&
           spec.bodyLength >= 4.00f;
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
                                         bool leftSide) {
    VehicleDoorLocal d;
    const float side = leftSide ? -1.0f : 1.0f;
    const float halfW = bodyWidth * 0.5f;
    const float floorY = -cgHeight + groundClearance + 0.06f;
    const float doorZ = 0.08f;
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
                                           float bodyWidth, bool driverOnLeft = true) {
    VehicleCabinLocal c;
    const float floorY = -cgHeight + groundClearance + 0.06f;
    const float side = driverOnLeft ? -0.36f : 0.36f;
    c.hip = Vec3(side, floorY + 0.22f, -0.10f);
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
