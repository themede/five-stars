// =============================================================================
//  phys_car.h - the lattice numbers of each CarKind, from its ChassisSpec.
//  Shared by phys_car (the checks) and phys_view's crash scenes.
// =============================================================================
#pragma once
#include "../src/phys/CarHybrid.h"
#include "../src/vehicle/Locators.h"

// The engine's own (CarHybrid builds the game's cars from the same numbers).
inline pm::CarDims carDimsOf(pm::CarKind k) { return pm::carDims(pm::carChassis(k), k); }
