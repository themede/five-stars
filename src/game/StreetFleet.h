// =============================================================================
//  StreetFleet.h - our own cars in the streets of New York.
//
//  What stands at the kerbs and drives past used to be the invented models of
//  world/NyCars. Everything there works with a car as one NyCarModel and a page
//  of sizes, NyCarInfo; so here the thirty one cars a player can drive are made
//  into just that, and the parking, the traffic, the broken windows, the tickets
//  and the snow go on as before. The city bus is left to the bus lines.
//
//  The nearest level is the street version of the car as the village traffic has
//  it; the two further ones are folded together from it (render/MeshReduce).
//  A car taken from the kerb is the whole car: its own cabin, engine, sound,
//  damage and parts.
// =============================================================================
#pragma once
#include <string>
#include "../vehicle/Drivetrain.h"
#include "../world/NyCars.h"

namespace pm {

// From here on nyCarInfo() and makeNyCar() answer with our cars. Before the survey of
// the kerbs, once; `root` is the folder of the assets.
void streetFleet(const std::string& root);
bool streetFleetOn();
CarKind streetFleetKind(NyCarId id);
int  streetFleetSlot(int row);         // the place its row is written for: the table goes in the order of NyCarId
// From the centre of mass to the model's origin, in the car's own axes, springs at rest.
Vec3 streetFleetOrigin(NyCarId id);

// What the kerbs, the bullets and the walkers know of its shape.
struct StreetSize { float front = 0, rear = 0, wide = 0, high = 0, belt = 0, cabF = 0, cabR = 0; };
StreetSize streetFleetSize(CarKind kind);                                // as it is written down
StreetSize streetFleetMeasure(CarKind kind, const std::string& root);    // as the model is today

} // namespace pm
