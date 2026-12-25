// =============================================================================
//  NyPark.h - what there is to find in Hamilton Green, the park.
//
//  NewYork::buildPark lays the lawn, the straight paths, the fountain and the
//  trees. This puts places between them and winds paths from one to another.
//  Every place has its fixed spot, picked where the trees leave room; the paths
//  are found by a search, so they go round whatever stands in the way.
// =============================================================================
#pragma once
#include <memory>
#include "NyDetail.h"

namespace pm {
class RoadNet;

void buildNyPark(const NewYork& city, const RoadNet& net, NyDetail& out);
std::unique_ptr<NyMover> makeNyPark();

namespace nypark {
const Vec3 kCarousel(-282, 0, 464), kZoo(-284, 0, 518), kCourt(-126, 0, 462), kPlay(-153, 0, 513), kChess(-184.5f, 0, 529),
           kPond(-248, 0, 588), kBoathouse(-211, 0, 588), kGlasshouse(-214, 0, 668), kBandstand(-112, 0, 592), kFolly(-104, 0, 640);
constexpr float kPondX = 27.0f, kPondZ = 17.0f;      // half extents before the trees bite into it
constexpr float kPondY = 0.10f;                      // its surface; the kerb stands 0.24
constexpr float kCarouselR = 7.2f, kCarouselY = 0.38f;
constexpr float kSealPool = 6.0f, kSealY = 0.42f;
constexpr float kSwingX = -146.5f, kSwingZ = 518.4f; // middle of the swings' beam, which runs along x
}
} // namespace pm
