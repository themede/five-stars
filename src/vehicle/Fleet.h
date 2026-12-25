#pragma once
#include "Drivetrain.h"

namespace pm {
// The offline fitter uses these same measurements for both levels of detail.
// Lamps are road-relative. All other dimensions are SI chassis parameters.
struct FleetVariant {
    CarKind kind, base;
    const char *name, *file;
    float length, width, height, mass, frontWeight, wheelbase;
    float radius, tyreWidth, clearance, cabForward, torqueScale, frontSplit;
    int spokes;
    float rim, blade, twist;
    bool split;
    struct Triple {
        float x,y,z;
        operator Vec3() const { return Vec3(x,y,z); }
    } paint, head, tail;
};
inline constexpr FleetVariant fleetVariants[] = {
#include "FleetData.inl"
};
constexpr int kFleetVariants = sizeof(fleetVariants)/sizeof(fleetVariants[0]);
static_assert(kOriginalCars+kFleetVariants==int(CarKind::Count));
constexpr bool fleetOrderValid() {
    for(int i=0;i<kFleetVariants;++i) {
        if(int(fleetVariants[i].kind)!=i+kOriginalCars ||
           unsigned(fleetVariants[i].base)>=kOriginalCars) return false;
    }
    return true;
}
static_assert(fleetOrderValid());
inline const FleetVariant* fleetVariant(CarKind kind) {
    const unsigned i=unsigned(kind)-kOriginalCars;
    return i<kFleetVariants ? &fleetVariants[i] : nullptr;
}
inline CarKind vehicleFamily(CarKind kind) {
    const auto* variant=fleetVariant(kind);
    return variant ? variant->base : kind;
}
}
