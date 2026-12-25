// =============================================================================
//  NyTowerMoving.h - what moves in a tower: the leaves of its doors, the lifts' cars and
//  their sliding doors. Each once, in a space of its own, for src/game/TowerRender.
//
//  A leaf: the foot of its hinge at the origin, one metre wide along x and one high; z is
//  the way it opens. `side` +1: it lies along +x, -1: along -x, so that nothing is mirrored.
//  A car: the middle of its floor at the origin, its doors to +z.
//  A sliding half: its closing edge at x = 0, lying along `side`, seen from +z and from -z.
// =============================================================================
#pragma once
#include "NyTowerStorey.h"

namespace pm {
void towerLeaf(TowerDoorLook look, int side, NyPart& out);
void towerLeafText(const TowerDoor& d, int side, SimpleMeshData& out);   // in metres, not scaled with the leaf
void towerCab(TowerKind kind, NyPart& out);
void towerSlide(TowerKind kind, int side, NyPart& out);
void towerFlame(NyPart& out);                // one tongue, a metre high, its foot at the origin
void towerCradleModel(NyPart& out);          // the window cleaners': 2.4 m along x, its floor at the origin, the wall at -z
constexpr float kLeafThick = .045f;
}
