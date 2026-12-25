// NyHarbourMove.h - what each model of the harbour's mover is, for its test.
#pragma once
#include "NyHarbour.h"

namespace pm {
namespace nyharbour {
// Rigging turns with its boat and rotors with their helicopter: Part. A Wake is foam.
enum class Craft { Boat, Flyer, Part, Wake, Buoy };
struct HarbourMover : NyMover {
    std::vector<Craft> kind;               // one for each of `models`
};
}
}
