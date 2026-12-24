// =============================================================================
//  veh_defs.h - trucks for the running gear's tests, until the catalogue
//  (VehicleDef.cpp) has its own of the same classes.
//
//  Weights, wheelbases and plated axle loads are those of the ordinary machine
//  of each class; the few parts are there for the mass they carry and the
//  places they give (a cab, a box, a plate, a pin).
// =============================================================================
#pragma once
#include "../src/vehicle/VehicleDef.h"

namespace vehdefs {
using namespace pm;

inline AxleDef axleOf(float z, float track, float r, float w, bool dual, float load, float rated, float wheelMass, SuspensionKind s) {
    AxleDef a;
    a.z = z; a.track = track; a.tyreRadius = r; a.tyreWidth = w; a.dual = dual;
    a.load = load; a.ratedLoad = rated; a.wheelMass = wheelMass; a.suspension = s;
    a.brakeShare = rated;
    return a;
}

inline void part(VehicleDef& d, const char* name, PartKind k, const Vec3& lo, const Vec3& hi, float kg) {
    PartDef p;
    p.name = name; p.kind = k; p.parent = d.parts.empty() ? -1 : 0;
    p.center = (lo + hi) * 0.5f; p.half = (hi - lo) * 0.5f; p.mass = kg;
    d.parts.push_back(p);
}

// The root carries what the named parts and the wheels do not.
inline void close(VehicleDef& d) {
    float s = 0.0f;
    for (size_t i = 1; i < d.parts.size(); ++i) s += d.parts[i].mass;
    for (const AxleDef& a : d.axles) s += 2.0f * a.wheelMass;
    d.parts[0].mass = d.mass - s;
}

// Three axles, 26 tonnes, a box; the driven pair on a balancer.
inline VehicleDef rigid3() {
    VehicleDef d;
    d.name = "rigid_6x4"; d.cls = VehicleClass::Truck; d.frame = FrameKind::Ladder;
    d.mass = 10200.0f; d.cg = Vec3(0.0f, 1.05f, 0.389f);
    d.length = 9.45f; d.width = 2.50f; d.height = 3.85f; d.clearance = 0.30f; d.zFront = 4.375f;
    d.diesel = dieselDrive(DieselKind::Medium);
    d.steerLock = 0.84f; d.brakeDelay = 0.30f;
    d.axles = { axleOf(2.975f, 2.05f, 0.51f, 0.315f, false, 5200, 8000, 130, SuspensionKind::SolidLeaf),
                axleOf(-1.625f, 1.84f, 0.51f, 0.315f, true, 2500, 9500, 240, SuspensionKind::Bogie),
                axleOf(-2.975f, 1.84f, 0.51f, 0.315f, true, 2500, 9500, 240, SuspensionKind::Bogie) };
    d.axles[0].steered = true;
    d.axles[1].driven = d.axles[2].driven = d.axles[1].handbrake = d.axles[2].handbrake = true;
    part(d, "rails", PartKind::Frame, Vec3(-0.43f, 0.80f, -4.9f), Vec3(0.43f, 1.08f, 4.1f), 1);
    part(d, "cab", PartKind::Cabin, Vec3(-1.22f, 0.95f, 2.40f), Vec3(1.22f, 3.0f, 4.35f), 1100);
    part(d, "engine", PartKind::Engine, Vec3(-0.45f, 0.65f, 2.5f), Vec3(0.45f, 1.55f, 3.8f), 1250);
    part(d, "gearbox", PartKind::Gearbox, Vec3(-0.3f, 0.65f, 1.6f), Vec3(0.3f, 1.15f, 2.4f), 260);
    part(d, "fuel_tank", PartKind::FuelTank, Vec3(0.55f, 0.45f, -0.2f), Vec3(1.2f, 1.05f, 1.2f), 380);
    part(d, "box", PartKind::CargoBox, Vec3(-1.25f, 1.15f, -4.965f), Vec3(1.25f, 3.85f, 2.235f), 2300);
    close(d);
    return d;
}

// A 6x4 tractor on air behind.
inline VehicleDef tractor64() {
    VehicleDef d;
    d.name = "tractor_6x4"; d.cls = VehicleClass::Tractor; d.frame = FrameKind::Ladder;
    d.mass = 8900.0f; d.cg = Vec3(0.0f, 1.02f, 0.678f);
    d.length = 6.85f; d.width = 2.50f; d.height = 3.70f; d.clearance = 0.28f; d.zFront = 3.735f;
    d.diesel = dieselDrive(DieselKind::Heavy);
    d.steerLock = 0.87f; d.brakeDelay = 0.30f;
    d.axles = { axleOf(2.335f, 2.05f, 0.51f, 0.315f, false, 5200, 8000, 130, SuspensionKind::SolidLeaf),
                axleOf(-0.965f, 1.84f, 0.51f, 0.315f, true, 1850, 9500, 240, SuspensionKind::SolidAir),
                axleOf(-2.335f, 1.84f, 0.51f, 0.315f, true, 1850, 9500, 240, SuspensionKind::SolidAir) };
    d.axles[0].steered = true;
    d.axles[1].driven = d.axles[2].driven = d.axles[1].handbrake = d.axles[2].handbrake = true;
    part(d, "rails", PartKind::Frame, Vec3(-0.43f, 0.80f, -3.05f), Vec3(0.43f, 1.05f, 3.4f), 1);
    part(d, "cab", PartKind::Cabin, Vec3(-1.24f, 0.95f, 1.485f), Vec3(1.24f, 3.65f, 3.735f), 1500);
    part(d, "engine", PartKind::Engine, Vec3(-0.5f, 0.6f, 1.7f), Vec3(0.5f, 1.6f, 3.1f), 1350);
    part(d, "gearbox", PartKind::Gearbox, Vec3(-0.3f, 0.6f, 0.7f), Vec3(0.3f, 1.15f, 1.65f), 330);
    part(d, "fuel_tank", PartKind::FuelTank, Vec3(0.55f, 0.4f, -0.2f), Vec3(1.22f, 1.05f, 1.4f), 520);
    part(d, "fifth_wheel", PartKind::FifthWheel, Vec3(-0.45f, 1.05f, -1.65f), Vec3(0.45f, 1.17f, -0.85f), 160);
    close(d);
    return d;
}

// The 4x2 of a published road test (Commercial Motor, 8 October 2020): 420 hp,
// 12 gears direct, 2.31 final drive, 7120 kg, at 40 tonnes with a three-axle
// trailer: 0-80 km/h 54.8 s, 32-64 18.0 s, 48-80 35.0 s.
inline VehicleDef tractor42() {
    VehicleDef d = tractor64();
    d.name = "tractor_4x2";
    d.mass = 7120.0f; d.cg = Vec3(0.0f, 1.0f, 0.852f);
    d.length = 5.80f; d.width = 2.49f; d.height = 3.72f; d.zFront = 1.85f + 1.365f;
    DieselDrive& e = d.diesel;
    e.litres = 12.8f; e.torque = 2100.0f; e.torqueFrom = 860.0f; e.torqueTo = 1400.0f; e.powerKW = 309.0f; e.ratedRpm = 1800.0f;
    e.engineBrakeKW = 375.0f; e.gears = 12; e.firstGear = 14.94f; e.topGear = 1.0f; e.finalDrive = 2.31f;
    AxleDef f = d.axles[0], r = d.axles[1];
    f.z = 1.85f; r.z = -1.85f; f.tyreRadius = r.tyreRadius = 0.455f;
    f.load = 5200.0f; r.load = 1920.0f; r.ratedLoad = r.brakeShare = 11500.0f;
    d.axles = { f, r };
    const float back = d.zFront - tractor64().zFront;
    for (PartDef& p : d.parts) p.center.z += back;
    PartDef& w = d.parts[(size_t)d.part("fifth_wheel")];
    w.center.z = -1.85f + 0.55f;
    close(d);
    return d;
}

// 13.6 m on three axles, a box; 7 tonnes empty, 24 on the axles.
inline VehicleDef semi3() {
    VehicleDef d;
    d.name = "semi_3axle"; d.cls = VehicleClass::Trailer; d.frame = FrameKind::Ladder;
    d.hasPowertrain = false;
    d.mass = 7000.0f; d.cg = Vec3(0.0f, 1.35f, 1.89f);
    d.length = 13.60f; d.width = 2.55f; d.height = 4.00f; d.clearance = 0.45f; d.zFront = 9.40f;
    d.brakeDelay = 0.40f;
    for (int i = 0; i < 3; ++i) {
        d.axles.push_back(axleOf(1.31f * (float)(1 - i), 2.04f, 0.52f, 0.385f, false, 1767, 8000, 130, SuspensionKind::SolidAir));
        d.axles.back().handbrake = true;
    }
    part(d, "rails", PartKind::Frame, Vec3(-0.6f, 0.95f, -4.1f), Vec3(0.6f, 1.2f, 9.2f), 1);
    part(d, "box", PartKind::CargoBox, Vec3(-1.275f, 1.2f, -4.2f), Vec3(1.275f, 4.0f, 9.4f), 3900);
    part(d, "kingpin", PartKind::Hitch, Vec3(-0.05f, 1.12f, 7.75f), Vec3(0.05f, 1.22f, 7.85f), 40);
    close(d);
    return d;
}

// A 12 m two-axle city bus, its engine behind the rear axle.
inline VehicleDef bus12() {
    VehicleDef d;
    d.name = "bus_12m"; d.cls = VehicleClass::Bus; d.frame = FrameKind::Unibody;
    d.mass = 11500.0f; d.cg = Vec3(0.0f, 1.10f, -0.898f);
    d.length = 12.0f; d.width = 2.55f; d.height = 3.05f; d.clearance = 0.28f; d.zFront = 5.65f;
    d.diesel = dieselDrive(DieselKind::Bus);
    d.steerLock = 0.91f; d.brakeDelay = 0.30f;
    d.axles = { axleOf(2.95f, 2.10f, 0.475f, 0.275f, false, 4000, 7100, 110, SuspensionKind::SolidAir),
                axleOf(-2.95f, 1.86f, 0.475f, 0.275f, true, 7500, 12000, 210, SuspensionKind::SolidAir) };
    d.axles[0].steered = true;
    d.axles[1].driven = d.axles[1].handbrake = true;
    part(d, "floor", PartKind::Frame, Vec3(-1.2f, 0.32f, -6.2f), Vec3(1.2f, 0.65f, 5.5f), 1);
    part(d, "saloon", PartKind::Cabin, Vec3(-1.27f, 0.36f, -6.3f), Vec3(1.27f, 3.05f, 5.6f), 5200);
    part(d, "engine", PartKind::Engine, Vec3(-0.6f, 0.45f, -6.0f), Vec3(0.6f, 1.45f, -4.6f), 1100);
    part(d, "gearbox", PartKind::Gearbox, Vec3(-0.3f, 0.45f, -4.6f), Vec3(0.3f, 1.05f, -3.8f), 380);
    close(d);
    return d;
}

} // namespace vehdefs
