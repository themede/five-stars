// =============================================================================
//  VehicleLattice.h - the nodes and beams of any vehicle, from its VehicleDef.
//
//  CarLattice.h builds the cars (a unibody on four wheels, its crush tuned
//  against real crash figures). This is the door everything goes through: a
//  unibody car is handed to that generator, whatever stands on a frame is
//  built here, and both come back the same way - a SoftBody, a CarLattice,
//  and which group every part of the def became.
//
//  A vehicle on a frame is put together the way it is in the def, part by
//  part, and knows nothing of trucks:
//
//    frame          two rails, each an upper and a lower chord, on stations
//                   wherever something is bolted to them, with crossmembers.
//                   What a chord holds comes from the rail's depth and metal
//    shells         cab, box, bed, tank, front end: rings of nodes along the
//                   vehicle, folding at so many newtons a metre of section.
//                   A cab's floor goes up over an engine that stands in it
//    blocks         engine, gearbox, radiator, battery, tank: eight nodes
//    panels         doors, lids, tailgates: hinges and latch from the def,
//                   resting on what they close
//    bars           bumpers and underrun bars
//    joints         every part is held where its PartJoint says and tears off
//                   there at the newtons it says
//    wheels         two hub nodes a station, on the springs' hangers; a solid
//                   axle joins the two sides
//
//  What is too light or too small to bend by itself (lamps, seats, mirrors)
//  is weight on the part that carries it. Parts that meet in a crash - the
//  engine and the cab's floor, a box and the cab in front of it - are kept
//  out of each other by stops.
// =============================================================================
#pragma once
#include "CarLattice.h"
#include "../vehicle/VehicleDef.h"

namespace pm {

// False if there is no lattice for such a vehicle yet.
bool buildVehicleLattice(const VehicleDef& d, SoftBody& out, CarLattice& lat);

// The weights of what hangs on a car and the place of its engine, from its def.
void carHangs(const VehicleDef& d, CarDims& c);

// Fills lat.groupOfPart for a lattice buildCarLattice made.
void nameCarParts(const VehicleDef& d, CarLattice& lat);

// The inertia of a vehicle about its centre of mass, body axes: every part a
// box of its mass where the def puts it (a shell a hollow one), every wheel a
// point. The lattice is fitted to it, and a chassis that carries the same
// vehicle must turn on the same numbers.
Vec3 vehicleInertia(const VehicleDef& d);

} // namespace pm
