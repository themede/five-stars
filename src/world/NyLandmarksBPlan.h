// =============================================================================
//  NyLandmarksBPlan.h - the measures a facade shares with the rooms behind it.
//
//  NyLandmarksB*.cpp builds the walls from outside, NyHallsB*.cpp what is within.
//  A window has to be in the same place on both sides, so both read it here.
//  a: metres east of the block's west building line; w: metres north of its middle.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "../core/Math.h"

namespace pm {
namespace nyb {

namespace church {
constexpr float kFloor = 1.05f;                     // seven steps up
constexpr float kFrontA = 12.0f, kTowerA1 = 23.0f, kTransA0 = 93.0f, kTransA1 = 109.0f, kApseA = 130.0f;
constexpr float kNaveW = 8.5f, kAisleW = 15.5f, kTransW = 24.0f, kTowerW = 14.0f;
constexpr float kAisleTop = 15.2f, kNaveFoot = 19.0f, kNaveTop = 31.0f, kRidge = 42.0f;
constexpr float kBay = 7.0f;
// Inner faces of the walls.
constexpr float kInNave = 7.3f, kInAisle = 14.3f, kInApse = 14.24f, kInFront = 15.1f, kInTrans = 22.18f, kInTransA0 = 93.9f, kInTransA1 = 108.1f;
constexpr int   kStairA = 16, kStairW = 18;           // steps of the tower stair along two of its walls and the others
constexpr float kInTowerA0 = 13.82f, kInTowerA1 = 22.2f, kInTowerW0 = 9.4f, kInTowerW1 = 18.4f;
constexpr float kLoft = 13.8f;                      // floor of the triforium and the organ loft
constexpr float kPortalWall = .3f;                  // wall left behind the innermost arch of a portal
}

namespace flatiron {
constexpr float kSouthW = -29.0f, kEastA = 122.0f, kApexA = 53.4f;
constexpr float kLaneTurn = 0.402f;                     // the post road's angle to the streets, 23 degrees
constexpr float kProwR = 2.2f;
constexpr float kSouthDoorA = 94.0f, kLaneDoorA = 96.0f, kDoorHalf = 1.45f, kDoorTop = 3.1f;
constexpr float kLobbyTop = 5.5f;                       // underside of the floor over the ground storey
constexpr float kOffice = 17.2f, kOfficeTop = 21.1f;    // the newspaper's floor, the first of the shaft
constexpr float kRoof = 82.3f, kAtticIn = 3.6f, kAtticH = 3.6f;
constexpr float kAtticSouthDoorA = 86.0f, kAtticLaneDoorA = 92.0f;    // the windows nearest to these are doors
constexpr float kLobbyA1 = 107.0f;                      // the east wall of the lobby
// The north side at a, moved into the building by `inset`.
inline float laneW(float a, float inset = 0.0f) { return kSouthW + (a - kApexA) * std::tan(kLaneTurn) - inset / std::cos(kLaneTurn); }
// The outline as (a, 0, w), every wall moved in by `inset`, corners rounded. It starts
// where the south wall reaches the east; the walk keeps the street on its right.
inline std::vector<Vec3> outlineOf(float inset, float prow = kProwR, int prowParts = 7) {
    std::vector<Vec3> p;
    const float lane = 0.5f * PI + kLaneTurn;               // of its outward normal, from +a towards +w
    auto corner = [&](float a, float w, float r, float n0, float n1, int parts) {
        for (int i = 0; i <= parts; ++i) {
            const float t = n0 + (n1 - n0) * (float)i / (float)parts;
            p.push_back(Vec3(a + std::cos(t) * r, 0, w + std::sin(t) * r));
        }
    };
    const float in = inset + prow, back = inset + 1.3f;
    const float prowA = kApexA + (in + in / std::cos(kLaneTurn)) / std::tan(kLaneTurn);
    corner(kEastA - back, kSouthW + back, 1.3f, -0.5f * PI, 0.0f, 3);
    corner(kEastA - back, laneW(kEastA - back, back), 1.3f, 0.0f, lane, 3);
    corner(prowA, kSouthW + in, prow, lane, 1.5f * PI, prowParts);
    return p;
}
// Windows of a storey stand at equal steps along a wall of this length.
constexpr float kWindowBay = 2.9f;
inline int windowsIn(float run) { return std::max(1, (int)std::lround(run / kWindowBay)); }
constexpr float kBarA0 = 78.0f, kBarA1 = 107.0f;        // the room in the attic
// Which window of the attic became a door: the plan's a of its middle.
inline float atticDoor(bool south) {
    const std::vector<Vec3> p = outlineOf(kAtticIn, 1.2f, 4);
    const Vec3 q0 = south ? p.back() : p[7], q1 = south ? p[0] : p[8];
    const int n = windowsIn(length(q1 - q0));
    float best = 0;
    for (int k = 0; k < n; ++k) { const float a = q0.x + (q1.x - q0.x) * ((float)k + .5f) / (float)n; if (std::fabs(a - (south ? kAtticSouthDoorA : kAtticLaneDoorA)) < std::fabs(best - (south ? kAtticSouthDoorA : kAtticLaneDoorA))) best = a; }
    return best;
}
}

namespace gallery {
constexpr float kFloor = 4.0f, kRise = 0.16f, kTread = 0.36f;
constexpr float kPorchA = 26.0f, kWallA = 31.0f, kBackA = 150.0f, kGlassA = 200.0f;
constexpr float kMidW = 19.5f, kSideW = 26.0f, kStairW = 17.0f;
constexpr float kArchitrave = 19.0f, kAttic = 22.6f, kMidTop = 27.0f, kSideTop = 17.4f;
constexpr float kArchStep = 10.8f, kArchHalf = 2.9f, kArchSpring = 11.4f;
constexpr int   kFlankBays = 17;
constexpr float kFlankBay = (kBackA - kWallA - 1.0f) / 17.0f;
constexpr float kUpper = 11.0f;                     // the floor of the picture galleries
constexpr float kInHallA0 = 32.4f, kInHallA1 = 62.0f, kInHallW = 18.4f, kInSide = 25.0f;
constexpr float kDoorHead = 6.7f;                   // of the middle arch, which stands open
constexpr float kInCourt = 11.3f, kLandA0 = 76.0f, kLandA1 = 84.0f, kCourtA1 = 124.0f;       // stair hall and court
constexpr float kStairA0 = 132.0f, kPassW = 3.6f, kPassTop = 9.0f;                          // the way down to the glass hall
constexpr float kGlassW = 22.0f;
constexpr float kGlassFloor = 0.15f, kGlassDoor = 2.95f;
}

namespace justice {
constexpr float kFloor = 4.5f, kPorchA = 47.5f, kMidA = 84.0f, kApothem = 25.0f, kReach = kApothem * 1.1547005f;
constexpr float kColH = 13.5f, kTopY = kFloor + kColH, kPed = 20.9f, kPeak = 26.4f, kEave = 23.0f, kAtticY = 28.2f;
constexpr float kDoorPitch = kReach / 5.0f, kDoorHalf = 1.35f, kDoorTop = 9.6f;
constexpr float kDrum = 13.0f, kDrumTop = 34.6f;
constexpr float kInWest = kMidA - kApothem + 1.0f;  // inner face of the west wall
constexpr float kRound = 11.5f;                     // half of the square hall round the rotunda
constexpr float kGallery = 11.0f;                   // its upper floor
constexpr float kTransom = 7.75f;                   // over the open doors
constexpr float kInWide = 23.0f, kCourtA0 = 75.0f, kCourtA1 = 93.0f, kCellsA1 = 101.0f, kLibraryA1 = 107.5f;
// Half the width of the hexagon at a.
inline float halfW(float a) { return kReach - std::fabs(a - kMidA) * .57735f; }
}

namespace hall {
constexpr float kFrontA = 16.0f, kBackA = 118.0f, kNave = 9.0f, kAisle = 21.0f;
constexpr float kAisleY = 8.4f, kLeanY = 11.2f, kNaveY = 14.0f, kRidgeY = 18.2f;
constexpr int   kBays = 17;
constexpr float kBay = (kBackA - kFrontA) / (float)kBays;
constexpr float kDoorTop = 3.2f, kDock = 1.1f;
constexpr float kMezz = 4.9f;                       // the gallery's floor
constexpr float kCellar = -3.7f, kCellarTop = -0.75f;
inline float bayA(int i) { return kFrontA + kBay * ((float)i + .5f); }
inline bool  southGate(int i) { return i % 4 == 2; }
inline bool  dockDoor(int i) { return i > 2 && i < 14 && i % 2 == 1; }
inline bool  dockOpen(int i) { return dockDoor(i) && i % 4 == 1; }      // the shutter is all the way up
}

} // namespace nyb
} // namespace pm
