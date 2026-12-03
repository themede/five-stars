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

namespace pm {

enum class CarShape : uint8_t { Hatch = 0, Saloon, Van };
enum class CarEngine : uint8_t { Front = 0, Mid, Electric };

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
    int hubIn[4] = { -1, -1, -1, -1 };   // inner hub node
    int hubOut[4] = { -1, -1, -1, -1 };  // outer hub node: the wheel, tyre sized
    int strut[4] = { -1, -1, -1, -1 };   // body node the strut top sits on
    std::vector<int> engine;              // the block
    int bulkhead = -1;                    // middle of the firewall
    int pillarB[2] = { -1, -1 };          // foot of each B pillar: what crush is measured from
    std::vector<int> front;               // bumper beam
    std::vector<int> hood;
    std::vector<int> cabin;               // floor between the A and C pillars
    // Door openings in the body: A low, A high, B low, B high (front doors);
    // B low, B high, C low, C high (rear). -1 where a car has no such door.
    int aperture[4][4] = { { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 } };
    struct Hinge {                        // a hood or door: body nodes it turns on, its latch beams
        int group = 0;
        int a = -1, b = -1;
        std::vector<int> latch;
    };
    std::vector<Hinge> hinges;
    // How far the masses missed the chassis (worst of mass, centre of mass,
    // three inertias, as a share): 0 when the lattice can carry them.
    float fitMiss = 0.0f;
    float fitMissEach[6] = {};   // mass, centre z, centre y, pitch, yaw, roll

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
