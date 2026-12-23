// =============================================================================
//  VehicleLattice.cpp - see VehicleLattice.h.
// =============================================================================
#include "VehicleLattice.h"
#include "CarHybrid.h"      // carDims

namespace pm {

void nameCarParts(const VehicleDef& d, CarLattice& lat) {
    lat.groupOfPart.assign(d.parts.size(), -1);
    for (size_t i = 0; i < d.parts.size(); ++i) {
        const PartDef& p = d.parts[i];
        const char* kind = nullptr;
        switch (p.kind) {
        case PartKind::Frame: kind = "body"; break;
        case PartKind::Hood: kind = "hood"; break;
        case PartKind::Engine: kind = "engine"; break;
        case PartKind::Radiator: kind = "radiator"; break;
        case PartKind::BumperFront: kind = "bumper_f"; break;
        case PartKind::BumperRear: kind = "bumper_r"; break;
        case PartKind::Windscreen: kind = "glass_front"; break;
        case PartKind::RearWindow: kind = "glass_rear"; break;
        case PartKind::SideWindow: kind = p.side < 0 ? "glass_side_l" : "glass_side_r"; break;
        case PartKind::Door: kind = p.name.c_str(); break;
        default: break;
        }
        if (kind) lat.groupOfPart[i] = lat.groupOf(kind);
    }
}

bool buildVehicleLattice(const VehicleDef& d, SoftBody& out, CarLattice& lat) {
    if (d.frame != FrameKind::Unibody || d.axles.size() != 2 || !d.hasPowertrain) return false;
    lat = CarLattice();
    buildCarLattice(carDims(carChassis(d.powertrain), d.powertrain), out, lat);
    nameCarParts(d, lat);
    return true;
}

} // namespace pm
