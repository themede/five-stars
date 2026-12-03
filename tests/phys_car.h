// =============================================================================
//  phys_car.h - the lattice numbers of each CarKind, from its ChassisSpec.
//  Shared by phys_car (the checks) and phys_view's crash scenes.
// =============================================================================
#pragma once
#include "../src/phys/CarLattice.h"
#include "../src/vehicle/Chassis.h"
#include "../src/vehicle/Locators.h"

inline pm::CarDims carDimsOf(pm::CarKind k) {
    using namespace pm;
    const ChassisSpec c = carChassis(k);
    CarDims d;
    d.mass = c.mass;
    d.wheelbase = c.wheelbase;
    d.trackFront = c.trackFront;
    d.trackRear = c.trackRear;
    d.frontWeight = c.frontWeight;
    d.cgHeight = c.cgHeight;
    d.length = c.bodyLength;
    d.width = c.bodyWidth;
    d.height = c.bodyHeight;
    d.clearance = c.groundClearance;
    d.tyreRadius = c.tyre.radius;
    d.tyreWidth = c.tyre.width;
    d.rollInertiaScale = c.rollInertiaScale;
    d.rearSeats = chassisHasRearSeats(c);
    switch (k) {
    case CarKind::Sports: d.shape = CarShape::Saloon; d.engine = CarEngine::Mid; break;
    case CarKind::Muscle: d.shape = CarShape::Saloon; d.engine = CarEngine::Front; break;
    case CarKind::Van:    d.shape = CarShape::Van;    d.engine = CarEngine::Front; break;
    case CarKind::EV:     d.shape = CarShape::Saloon; d.engine = CarEngine::Electric; break;
    default:              d.shape = CarShape::Hatch;  d.engine = CarEngine::Front; break;
    }
    return d;
}
