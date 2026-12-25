// =============================================================================
//  VehicleDef.h - what a vehicle is made of.
//
//  The skeleton every machine in the game is built on: a hatchback, a van, a
//  box truck, a tractor with a trailer. It says nothing about looks. It is a
//  list of PARTS (frame, cab, engine, doors, bonnet, bumpers, glass, lamps, a
//  cargo box) with where each one is, what it weighs, what it is made of and
//  how it is held on, plus a list of AXLES. Everything else is made from it:
//
//    phys/VehicleLattice   the nodes and beams that bend and tear
//    vehicle/Chassis       the axles, springs and tyres it drives on
//    phys/CarParts         what hangs when a latch goes and what falls off
//    phys/CarMech          what stops working when which part is crushed
//    game/VehicleShell     what is drawn: every part is a SLOT (below), filled
//                          with a plain panel until somebody puts a model and
//                          textures in it
//
//  A new vehicle is a new VehicleDef and nothing else: no code knows a truck
//  from a car except by what its def says.
//
//  Axes of the def (the author's, docs/physics/PLAN.md 5.1): +X right, +Y up,
//  +Z forward, y = 0 the road under the standing vehicle, z = 0 halfway
//  between the first and the last axle. Units are SI. The physics works from
//  the centre of mass; toBody() goes there.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "Drivetrain.h"

namespace pm {

enum class VehicleClass : uint8_t { Car = 0, Suv, Pickup, Van, Truck, Tractor, Bus, Trailer, Motorcycle, Count };

// What carries the load. A unibody's shell IS the structure: crush it and the
// car is bent. A ladder frame is two rails the cab and the box only sit on:
// the cab folds or tips and the rails stay straight, until they do not.
enum class FrameKind : uint8_t { Unibody = 0, Ladder, Count };

enum class PartKind : uint8_t {
    // structure
    Frame = 0,       // the ladder's rails, or a unibody's floor and sills
    FrontEnd,        // rails, aprons, crash boxes: what is meant to fold
    Cabin,           // the cell people sit in (a truck's cab)
    RearEnd,         // a unibody behind the cabin
    CargoBox, FlatBed, Tank,        // closed; open at the top (a pickup's bed, a tipper's tub); a barrel
    // what makes it go
    Engine, Gearbox, Radiator, Battery, FuelTank,
    // what opens and what bolts on
    Hood, Trunk, Tailgate, Door, SlideDoor, RollDoor,
    BumperFront, BumperRear, Fender, Mirror, Grille, SideSkirt, UnderrunBar,
    // glass and light
    Windscreen, RearWindow, SideWindow, HeadLamp, TailLamp, Indicator,
    // inside, and couplings
    Seat, SteerWheel, Hitch, FifthWheel,
    // under a truck: the beam between two wheel stations (its springs bolt to
    // the parent), and the legs a trailer stands on without a tractor
    Axle, LandingGear,
    Spoiler,                              // a lip or a wing over the tail
    // a motorcycle's. Its frame, engine, tank, seat and lamps are the kinds above
    Fork, SwingArm, Handlebar, Footpeg, Fairing, Exhaust, Chain,
    Count
};

enum class PartMaterial : uint8_t {
    Steel = 0, HighSteel, Aluminium, Plastic, Fibreglass, Laminated, Tempered, Rubber, Wood, Iron, Count
};

enum class HoldKind : uint8_t {
    Welded = 0,      // one piece with its parent: goes when the metal goes
    Bolted,          // a few points: tears off when they do
    Hinged,          // turns on `axis`, shut by a latch
    Sliding,         // runs along `axis`, shut by a latch
    Mounted,         // on rubber: an engine, a cab on its frame
    Glued,           // glass in its frame
    Count
};

// How a part is held to its parent. Points are in the def's axes.
struct PartJoint {
    HoldKind kind = HoldKind::Welded;
    std::vector<Vec3> at;             // hinges, bolts, mounts; empty: along the shared face
    Vec3  axis = Vec3(0, 1, 0);       // Hinged: positive turn opens it. Sliding: the way it opens
    float open = 0.0f;                // how far it opens: radians, or metres; above zero for what opens
    float strength = 0.0f;            // N each point holds before it tears; 0: from the material
    std::vector<Vec3> latch;          // where it is shut
    float latchStrength = 0.0f;       // N each latch holds
};

struct PartDef {
    std::string name;                 // unique: "door_fl", "cab", "box". Also its slot's name
    PartKind kind = PartKind::Frame;
    int   parent = -1;                // index into parts; -1: this is the root (the frame)
    Vec3  center, half;               // its box
    Quat  rot = Quat::identity();     // the box's turn (a windscreen's rake)
    float mass = 0.0f;                // kg
    PartMaterial material = PartMaterial::Steel;
    // Against the plain part of its kind: 1 as usual, 2 twice as hard to fold.
    float strength = 1.0f;
    PartJoint joint;
    int   side = 0;                   // -1 left, +1 right, 0 middle
};

enum class SuspensionKind : uint8_t { Strut = 0, Wishbone, TwistBeam, SolidLeaf, SolidAir, Bogie, Fork, SwingArm, Count };

struct AxleDef {
    float z = 0.0f;
    float track = 1.55f;              // centre to centre of the wheel stations
    float tyreRadius = 0.32f, tyreWidth = 0.21f;   // of one tyre
    bool  dual = false;               // two tyres a side
    // One wheel in the middle instead of one a side; `track` says nothing then.
    // All the axles of a vehicle or none: it is driven by vehicle/Bike, not Chassis.
    bool  single = false;
    bool  steered = false, driven = false;
    float steerShare = 1.0f;          // of the front axle's angle; negative steers the other way
    float brakeShare = 0.5f;          // of the whole brake torque
    bool  handbrake = false;
    float load = 0.0f;                // kg it carries standing, unladen; 0: from the mass and cg
    float ratedLoad = 0.0f;           // kg it is built for
    SuspensionKind suspension = SuspensionKind::Strut;
    float wheelMass = 18.0f;          // kg of one station: rims, tyres, hub, brake, knuckle
};

// What a motorcycle is ridden by: the steering head, what it rolls and stops on,
// and where the person goes. Only a single-track def has it (word `ride`).
struct RideDef {
    float rake = 0.42f;               // of the steering axis back from upright, radians
    float trail = 0.10f;              // m the front patch runs behind where that axis meets the road
    float dragArea = 0.50f;           // Cd * A with somebody on it, m^2
    float leanMax = 0.75f;            // radians: the pegs, or the engine, are on the road past it
    float mu[2] = { 1.10f, 1.10f };   // the tyres' peak friction, front and rear
    float camber[2] = { 0.95f, 0.95f };   // and TyreSpec::camberThrust
    float brakes = 1.0f;              // all of the brake torque, against what stops it at 1 g
    float rider = 78.0f;              // kg
    bool  abs = true;
    float hz[2] = { 2.1f, 2.2f };     // ride frequency, front and rear
    float travel[2] = { 0.12f, 0.12f };   // m to the bump stop
    // Def axes; the right hand's and the right foot's, the left's is its mirror.
    Vec3  hip = Vec3(0, 0.84f, -0.25f);
    Vec3  grip = Vec3(0.30f, 0.92f, 0.40f);
    Vec3  peg = Vec3(0.24f, 0.36f, -0.25f);
    Vec3  knee = Vec3(0.17f, 0.76f, 0.10f);
};

struct VehicleDef {
    std::string  name;                // "hatch", "box_truck": what files and tests call it
    VehicleClass cls = VehicleClass::Car;
    FrameKind    frame = FrameKind::Unibody;
    float mass = 1350.0f;             // kerb, kg: everything, wheels too
    Vec3  cg = Vec3(0, 0.52f, 0);     // centre of mass, def axes
    float length = 4.32f, width = 1.80f, height = 1.42f, clearance = 0.17f;
    float zFront = 2.16f;             // the front face; the back is zFront - length
    std::vector<AxleDef> axles;       // front to back
    std::vector<PartDef> parts;       // a parent always before its children; [0] is the root
    CarKind powertrain = CarKind::Hatchback;   // a car's, unless it has a diesel of its own:
    DieselDrive diesel;               // litres > 0 (Drivetrain.h: dieselDrive() has the usual four)
    MotorDrive  motor;                // litres > 0: a motorcycle's engine and box
    RideDef     ride;                 // a motorcycle's only
    float cargo = 0.0f;               // kg on board now, spread over the cargo part
    bool  hasPowertrain = true;       // a trailer has none
    float steerLock = 0.61f;          // the inner front wheel at full lock, radians
    float brakeDelay = 0.0f;          // s from the pedal to three quarters of the force: air. 0: hydraulic

    // Stations: 2a and 2a + 1 are the ends of axle a; on single wheels, a is.
    bool singleTrack() const { return !axles.empty() && axles[0].single; }
    int  wheelCount() const { return (int)axles.size() * (singleTrack() ? 1 : 2); }
    const AxleDef& axleAt(int station) const { return axles[(size_t)(singleTrack() ? station : station / 2)]; }
    int  part(const char* partName) const;            // -1 if none
    int  firstOf(PartKind k, int side = 2) const;     // 2: any side
    Vec3 wheelAt(int station) const;                  // hub centre, def axes
    // With what is on board: `mass` and `cg` above are the empty vehicle's.
    float totalMass() const { return mass + cargo; }
    int   cargoPart() const;                          // what it rides in or on, -1 if nothing does
    Vec3  cargoCentre() const;                        // of the load, def axes
    Vec3  totalCg() const { return cargo > 0.0f ? (cg * mass + cargoCentre() * cargo) / totalMass() : cg; }
    // A point of the def in the physics' axes: the same turn, from the centre of mass.
    Vec3 toBody(const Vec3& p) const { return p - totalCg(); }
};

// ------------------------------------------------------------------ slots ----
// Where a model goes. Every part is one, under its own name, and so is every
// wheel station ("wheel_0" ...). A model made for a slot is authored about
// `origin` with the slot's axes, keeps between `lo` and `hi`, and closes the
// sides named in `shut`; bound to the part's lattice nodes it bends, hangs and
// falls off with the part. How it gets there from a file: game/VehicleSkin.h.
enum SlotSide : uint8_t { SlotLeft = 1, SlotRight = 2, SlotUnder = 4, SlotTop = 8, SlotBack = 16, SlotFront = 32 };
struct VehicleSlot {
    std::string name;
    int   part = -1;                  // index into parts, -1 for a wheel
    int   wheel = -1;                 // station, -1 for a part
    Vec3  origin;                     // def axes: the hinge for what hinges, the centre otherwise
    Quat  rot = Quat::identity();     // a wheel's +X is its outside, on both sides: one model does both
    // The room there is, the slot's axes, about the origin. A door's takes in
    // the frame round its window; the glass is a slot of its own.
    Vec3  lo, hi;
    // The sides it is looked at from (SlotSide, the slot's axes): from there
    // it has to hide as much as the plain panel does, or the inside shows. 0:
    // it is behind something, or a thing by itself.
    uint8_t shut = 0;
};
std::vector<VehicleSlot> vehicleSlots(const VehicleDef& d);

// -------------------------------------------------------------- catalogue ----
std::vector<std::string> vehicleNames();
// An unknown name gives a def with no axles.
VehicleDef vehicleDef(const std::string& name);
// The def of one of the cars the game already drives, from its ChassisSpec.
VehicleDef vehicleDefOf(CarKind k);
struct ChassisSpec;
ChassisSpec skeletonSheet(CarKind kind);      // the figures that skeleton is cut from

// ----------------------------------------------------------------- weight ----
// The inertia of a vehicle about its centre of mass, body axes: every part a
// box of its mass where the def puts it (a shell a hollow one), every wheel a
// point. The lattice is fitted to it and the chassis turns on it.
Vec3 vehicleInertia(const VehicleDef& d);
// Skin with room inside, not a solid lump.
bool isShell(PartKind k);

// What each axle carries standing on level ground, kg, `cargo` on board
// included. Axles closer than 2 m are one bogie and share alike; with more
// than two bogies the body is a stiff beam on them. A trailer (no powertrain,
// a Hitch ahead of its axles) also leans on its tractor: `coupling` gets that.
std::vector<float> axleLoads(const VehicleDef& d, float* coupling = nullptr);
// Centre of the parts and the wheels as they are listed, and their mass:
// what the def's own cg and mass have to agree with.
Vec3 partsCentre(const VehicleDef& d, float* kg = nullptr);

// Everything wrong with a def, in words; empty when it can be built: numbers
// that are not numbers, masses and axle loads that do not add up to what is
// claimed, parts that hang in the air or stick out of the vehicle, hinges that
// are not on their doors. The lattice, the chassis and the shell may assume a
// def that passes.
std::vector<std::string> checkVehicleDef(const VehicleDef& d);

// Names used in files and logs.
const char* partKindName(PartKind k);
const char* vehicleClassName(VehicleClass c);
const char* frameKindName(FrameKind k);
const char* partMaterialName(PartMaterial m);
const char* holdKindName(HoldKind k);
const char* suspensionKindName(SuspensionKind k);
const char* powertrainName(CarKind k);        // "hatch", "van" ...: the car it belongs to

} // namespace pm
