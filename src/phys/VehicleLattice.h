// =============================================================================
//  VehicleLattice.h - the nodes and beams of any vehicle, from its VehicleDef.
//
//  CarLattice.h builds the cars (a unibody on four wheels, its crush tuned
//  against real crash figures). This is the door everything goes through: a
//  unibody car is handed to that generator, whatever stands on a ladder frame
//  is built here, and both come back the same way - a SoftBody, a CarLattice,
//  and which group every part of the def became.
// =============================================================================
#pragma once
#include "CarLattice.h"
#include "../vehicle/VehicleDef.h"

namespace pm {

// False if there is no lattice for such a vehicle yet.
bool buildVehicleLattice(const VehicleDef& d, SoftBody& out, CarLattice& lat);

// Fills lat.groupOfPart for a lattice buildCarLattice made.
void nameCarParts(const VehicleDef& d, CarLattice& lat);

} // namespace pm
