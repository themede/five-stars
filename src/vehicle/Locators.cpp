// =============================================================================
//  Locators.cpp - evaluate the named car markers from the chassis pose.
// =============================================================================
#include "Locators.h"
#include <cstring>
#include <algorithm>

namespace pm {

static const char* kWheelName[WheelCount] = {
    "wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr"
};

// +Z along `z`, +Y toward `upHint`. Lamps and bumpers use this so a matrix
// query has a facing, not just a point.
static Quat lookAlongZ(const Vec3& z, const Vec3& upHint = Vec3(0, 1, 0)) {
    const Vec3 bz = normalizeSafe(z, Vec3(0, 0, 1));
    Vec3 by = normalizeSafe(upHint - bz * dot(upHint, bz), Vec3(1, 0, 0));
    const Vec3 bx = normalizeSafe(cross(by, bz), Vec3(1, 0, 0));
    by = normalizeSafe(cross(bz, bx), Vec3(0, 1, 0));
    return quatFromBasis(bx, by, bz);
}

// Panel and lamp centres. Same fractions VehicleDamage::init writes, so a
// `hood` here is the bonnet the damage model already owns. Measured from the
// middle of the body, which only an evenly loaded car keeps at its CG.
static Vec3 bodyPoint(const ChassisSpec& ch, float yH, float zL) {
    return Vec3(0.0f, -ch.cgHeight + yH * ch.bodyHeight,
                ch.bodyOffsetZ + zL * ch.bodyLength);
}
static void lampAt(const ChassisSpec& ch, bool head, bool right, Vec3& pos, Vec3& dir) {
    const float sx = right ? 1.0f : -1.0f;
    const float g = -ch.cgHeight;
    if (head) {
        pos = Vec3(sx * 0.34f * ch.bodyWidth, g + 0.46f * ch.bodyHeight,
                   ch.bodyOffsetZ + 0.505f * ch.bodyLength);
        dir = normalize(Vec3(sx * 0.10f, -0.16f, 1.0f));
    } else {
        pos = Vec3(sx * 0.35f * ch.bodyWidth, g + 0.47f * ch.bodyHeight,
                   ch.bodyOffsetZ - 0.455f * ch.bodyLength);
        dir = Vec3(0.0f, 0.0f, -1.0f);
    }
}

void VehicleLocators::add(const char* name, const Vec3& local, const Quat& rot, int wheel) {
    if (m_count >= kVehicleLocatorMax || !name) return;
    VehicleLocator& L = m_list[m_count++];
    L.name = name;
    L.localPos = local;
    L.localRot = rot;
    L.worldPos = local;
    L.worldRot = rot;
    L.wheel = wheel;
}

void VehicleLocators::bind(const ChassisSpec& spec, bool driverOnLeft) {
    m_spec = spec;
    m_count = 0;
    m_rear = chassisHasRearSeats(spec);

    for (int i = 0; i < WheelCount; ++i)
        add(kWheelName[i], vehicleWheelPlantLocal(spec, i), Quat::identity(), i);

    const VehicleCabinLocal cab = vehicleCabinLocal(spec.cgHeight, spec.groundClearance,
                                                    spec.bodyWidth, driverOnLeft);
    const float passX = -cab.hip.x;
    add("seat_driver",    cab.hip,       Quat::identity());
    add("seat_passenger", Vec3(passX, cab.hip.y, cab.hip.z), Quat::identity());
    if (m_rear) {
        const float rearZ = cab.hip.z - std::min(0.95f, spec.wheelbase * 0.28f);
        add("seat_rl", Vec3(-std::fabs(cab.hip.x), cab.hip.y, rearZ), Quat::identity());
        add("seat_rr", Vec3( std::fabs(cab.hip.x), cab.hip.y, rearZ), Quat::identity());
    }

    const VehicleDoorLocal dL = vehicleDoorLocal(spec.cgHeight, spec.groundClearance,
                                                 spec.bodyWidth, spec.bodyLength, true);
    const VehicleDoorLocal dR = vehicleDoorLocal(spec.cgHeight, spec.groundClearance,
                                                 spec.bodyWidth, spec.bodyLength, false);
    add("door_l",  dL.handleOuter, lookAlongZ(Vec3(-1, 0, 0)));
    add("door_r",  dR.handleOuter, lookAlongZ(Vec3( 1, 0, 0)));
    add("hinge_l", dL.hinge,       lookAlongZ(dL.hingeAxis));
    add("hinge_r", dR.hinge,       lookAlongZ(dR.hingeAxis));

    add("steering_wheel", cab.wheelHub,   cab.wheelRot);
    add("pedal_brake",    cab.pedalBrake, Quat::identity());
    add("pedal_gas",      cab.pedalGas,   Quat::identity());

    add("hood",         bodyPoint(spec, 0.66f,  0.30f),  lookAlongZ(Vec3(0, 1, 0)));
    add("trunk",        bodyPoint(spec, 0.62f, -0.34f),  lookAlongZ(Vec3(0, 1, 0)));
    add("bumper_front", bodyPoint(spec, 0.30f,  0.455f), lookAlongZ(Vec3(0, 0,  1)));
    add("bumper_rear",  bodyPoint(spec, 0.30f, -0.455f), lookAlongZ(Vec3(0, 0, -1)));

    Vec3 lp, ld;
    lampAt(spec, true,  false, lp, ld); add("headlight_l", lp, lookAlongZ(ld));
    lampAt(spec, true,  true,  lp, ld); add("headlight_r", lp, lookAlongZ(ld));
    lampAt(spec, false, false, lp, ld); add("taillight_l", lp, lookAlongZ(ld));
    lampAt(spec, false, true,  lp, ld); add("taillight_r", lp, lookAlongZ(ld));
}

void VehicleLocators::writeWorld(int i, const Vec3& origin, const Quat& bodyRot) {
    VehicleLocator& L = m_list[i];
    L.worldPos = origin + rotate(bodyRot, L.localPos);
    L.worldRot = bodyRot * L.localRot;
}

void VehicleLocators::evaluate(const Vec3& origin, const Quat& bodyRot) {
    for (int i = 0; i < m_count; ++i) writeWorld(i, origin, bodyRot);
}

void VehicleLocators::evaluate(const Vehicle& car) {
    evaluate(car.position(), car.rotation());

    // Contact patches follow the tyre, not the rest layout: a compressed
    // corner, a flat, a wheel in the air all move the plant.
    for (int i = 0; i < m_count; ++i) {
        VehicleLocator& L = m_list[i];
        if (L.wheel < 0 || L.wheel >= WheelCount) continue;
        const WheelState& w = car.wheel(L.wheel);
        const Vec3 n = normalizeSafe(w.contactNormal, Vec3(0, 1, 0));
        L.worldPos = w.contact ? w.contactPoint
                               : w.pos - n * car.tyreRadius(L.wheel);

        Vec3 fwd = rotate(car.rotation() * Quat::rotY(w.steer), Vec3(0, 0, 1));
        fwd = normalizeSafe(projectOnPlane(fwd, n), car.forward());
        Vec3 right = normalizeSafe(cross(n, fwd), car.right());
        fwd = normalizeSafe(cross(right, n), fwd);
        L.worldRot = quatFromBasis(right, n, fwd);
    }
}

int VehicleLocators::find(const char* name) const {
    if (!name) return -1;
    for (int i = 0; i < m_count; ++i)
        if (m_list[i].name && std::strcmp(m_list[i].name, name) == 0) return i;
    return -1;
}

const VehicleLocator* VehicleLocators::get(const char* name) const {
    const int i = find(name);
    return i >= 0 ? &m_list[i] : nullptr;
}

bool VehicleLocators::worldMatrix(const char* name, Mat4& out) const {
    const VehicleLocator* L = get(name);
    if (!L) return false;
    out = matFromQuatPos(L->worldRot, L->worldPos);
    return true;
}

bool VehicleLocators::worldPosition(const char* name, Vec3& out) const {
    const VehicleLocator* L = get(name);
    if (!L) return false;
    out = L->worldPos;
    return true;
}

} // namespace pm
