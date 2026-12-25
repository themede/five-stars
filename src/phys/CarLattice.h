// =============================================================================
//  CarLattice.h - the structure of a car, as nodes and beams.
//
//  Built from the same handful of numbers the chassis drives on (mass, axle
//  places, track, body box, centre of mass), so every CarKind gets a lattice
//  without anybody drawing one. The forge writes the hand-tuned ones later in
//  the very same format (`phys_car`, docs/physics/PLAN.md 5.1); this is what
//  a car is until then, and what the format is tested with.
//
//  What a lattice is made of, front to back:
//
//    bumper beam    three nodes on two crash boxes; the boxes are Mounts, so
//                   a bumper pulled hard enough comes off
//    front end      lower rails and upper rails (aprons) with shear panels
//                   between them, a radiator support across the front, a
//                   subframe across the bottom. Its bays are given the yield
//                   force of a real crush curve, weakest at the front: the
//                   bumper and crash boxes, then the rails, then the rails
//                   beside the engine
//    engine         a stiff block of eight heavy nodes on breakable mounts,
//                   with slack compression-only Limit beams to the bumper in
//                   front and the bulkhead behind: crushed far enough, the
//                   front end stacks up against it and it is driven back
//                   into the bulkhead
//    cabin          a closed tube of rings (sills, floor, belt line, roof),
//                   triangulated, strong; its first bay (the footwell) is
//                   what gives way when the engine arrives
//    rear           the same tube, softer, ending in a rear bumper
//    hood, doors    their own nodes on Hinge and Latch beams, resting on the
//                   body on compression-only Support beams
//    wheels         two hub nodes each (inner, outer: the axle line, so a
//                   bent wheel shows its camber), the outer as big as the
//                   tyre, on Mount beams to the strut top and the subframe
//
//  Car axes as the chassis uses them: +X right, +Y up, +Z forward, origin at
//  the centre of mass, the ground at y = -cgHeight.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "Soft.h"
#include "../vehicle/Drivetrain.h"   // kMaxWheels

namespace pm {

enum class CarShape : uint8_t { Hatch = 0, Saloon, Van };
enum class CarEngine : uint8_t { Front = 0, Mid, Electric };

struct CarZH { float z = 0.0f, h = 0.0f; };   // a point of a side view: z along the car, h above the ground

// The drawn body a lattice is to wear (PLAN 3.6): where its glass, doors and
// bonnet are, so the nodes that carry a drawn panel are the ones under it.
// src/game/CarSkin measures it off the meshes. Unset, the lattice is built
// from CarDims alone, which is every physics test's car. Only the skin moves:
// the firewall, rails, engine and axles stay where CarDims puts them.
struct CarProfile {
    bool  set = false;
    float sideX = 0.0f;              // |x| of the body's side, below the belt
    float beltX = 0.0f, railX = 0.0f;   // |x| of a side window's foot and top
    float yBelt = 0.0f, yRoof = 0.0f;   // heights above the ground
    float doorFoot = 0.0f;           // a door's bottom edge, height
    int   doors = 4;                 // 2: one a side
    float zDoorF = 0.0f, zDoorR = 0.0f;  // front and rear edge of a side's door(s)
    float zScreenTop = 0.0f;         // windscreen meets the roof
    float zRearTop = 0.0f, zRearFoot = 0.0f;   // rear window: top and foot
    std::vector<CarZH> top;          // the middle of the roof line, nose to tail
    std::vector<CarZH> hood;         // the middle of the bonnet, nose to cowl
    // The right-hand lamps' lenses, car axes (the left ones are mirrored).
    // Unset (all zero), the lattice puts them at the corners.
    Vec3  headLamp, tailLamp;
};

// The numbers a lattice is built from: ChassisSpec's, plus what it does not
// say (where the engine is, what the back of the car looks like).
struct CarDims {
    float mass = 1350.0f;
    float wheelbase = 2.62f, trackFront = 1.55f, trackRear = 1.53f;
    float frontWeight = 0.60f, cgHeight = 0.52f;
    float length = 4.32f, width = 1.80f, height = 1.42f, clearance = 0.17f;
    float tyreRadius = 0.29f, tyreWidth = 0.195f;
    float rollInertiaScale = 0.70f;
    bool  rearSeats = true;           // four doors
    CarShape  shape = CarShape::Hatch;
    CarEngine engine = CarEngine::Front;
    CarProfile profile;               // the drawn body, when the lattice is skinned with it

    // What can come off it, kg, each with all it carries (a door's window and
    // mirror): it tugs at its latch and flies away with that weight. An
    // ordinary car's, as vehicleDefOf has them; a def brings its own.
    float doorKg[2] = { 32.7f, 26.6f };   // front, rear
    float hoodKg = 17.0f;
    float bumperKg[2] = { 9.0f, 8.0f };   // the covers: the beams behind are the body's
    float radiatorKg = 9.0f;
    float wheelKg = 18.0f;                // one, with its hub
    float doorLatch = 16.0e3f;            // N it holds a door shut with

    // Where the engine and the gearbox are, car axes, and what they weigh: the
    // def's (carHangs), there is no other source for them.
    struct Lump { Vec3 at, half; float kg = 0.0f; };
    Lump engineBox, gearbox;

    // The inertia the chassis gives the same car (Chassis.cpp): pitch about
    // X, yaw about Y, roll about Z. The lattice must match it to 5%.
    Vec3 chassisInertia() const;
};

enum : int { CarFL = 0, CarFR, CarRL, CarRR };

struct CarGroup {
    std::string name, kind;           // kind: PLAN 5.1 (body, hood, door_fl, ...)
};

// What a lattice is, beyond its nodes and beams: names for the parts other
// code asks about.
struct CarLattice {
    std::vector<CarGroup> groups;
    int wheels = 4;                      // stations in use (VehicleDef::wheelCount)
    int hubIn[kMaxWheels];               // inner hub node, -1 where there is none
    int hubOut[kMaxWheels];              // outer hub node: the wheel, tyre sized
    int strut[kMaxWheels];               // body node the strut top sits on
    int wheelGroup[kMaxWheels];          // the group of each wheel's nodes
    // The group each part of the VehicleDef became, by its index there; -1 for
    // a part with no nodes of its own (it goes with its parent). Empty for a
    // lattice that was not built from a def.
    std::vector<int> groupOfPart;
    CarLattice() { for (int k = 0; k < kMaxWheels; ++k) hubIn[k] = hubOut[k] = strut[k] = wheelGroup[k] = -1; }
    std::vector<int> engine;              // the block
    int bulkhead = -1;                    // middle of the firewall
    int pillarB[2] = { -1, -1 };          // foot of each B pillar: what crush is measured from
    std::vector<int> front;               // bumper beam
    std::vector<int> hood;
    std::vector<int> cabin;               // floor between the A and C pillars
    // On a frame: its rails, front to back, four a station (left and right
    // below, left and right above). Empty for a unibody.
    std::vector<int> rails;
    // Door openings in the body: A low, A high, B low, B high (front doors);
    // B low, B high, C low, C high (rear). -1 where a car has no such door.
    int aperture[4][4] = { { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 } };
    struct Hinge {                        // a hood or door: body nodes it turns on, its latch beams
        int group = 0;
        int a = -1, b = -1;
        std::vector<int> latch;
    };
    std::vector<Hinge> hinges;
    // A pane (PLAN 3.5, 5.1): its group, laminated (a windscreen: it cracks
    // and stays) or tempered (it bursts into crumbs), and its frame - the
    // nodes of the group's triangles, what bends it.
    struct Glass {
        int group = -1;
        bool laminated = false;
        std::vector<int> frame;
        std::string part;                 // the drawn pane, if the file names one
    };
    std::vector<Glass> glass;
    // A lamp: the skin triangle it sits in. Its id is VehicleDamage's lamp
    // (head_l, head_r, tail_l, tail_r).
    struct Lamp {
        std::string id;
        int tri = -1;
        std::string part;
    };
    std::vector<Lamp> lamps;
    // How far the masses missed the chassis (worst of mass, centre of mass,
    // three inertias, as a share): 0 when the lattice can carry them.
    float fitMiss = 0.0f;
    float fitMissEach[7] = {};   // mass, centre z, centre y, pitch, yaw, roll, centre x

    int groupOf(const char* kind) const;  // first group of that kind, -1 if none
};

void buildCarLattice(const CarDims& d, SoftBody& out, CarLattice& lat);

// Mass, centre of mass and inertia (about the centre of mass, car axes) of
// what a body's nodes are now.
void latticeMass(const SoftBody& b, float& mass, Vec3& cg, Vec3& inertia);

// `phys_car 1` text (PLAN 5.1), and back. Reading builds and finalizes the
// body; on failure `err` says which line.
std::string writePhysCar(const SoftBody& b, const CarLattice& lat, const CarDims& d);
bool readPhysCar(const std::string& text, SoftBody& b, CarLattice& lat, std::string& err);

} // namespace pm
