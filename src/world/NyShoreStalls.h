// =============================================================================
//  NyShoreStalls.h - where the targets of the midway are. NyShoreStalls.cpp draws
//  them there, src/game/ShoreRides throws and shoots at them, tests hold the two
//  together. A stall's own space: x to the left hand of whoever stands before it,
//  z out over the counter to the player, so everything to aim at has z < 0.
// =============================================================================
#pragma once
#include "NyShorePlan.h"

namespace pm {
namespace nyshore {
Vec3 stallPoint(Stall s, const Vec3& local);    // to the world
Vec3 stallWay(Stall s, const Vec3& local);      // a direction

constexpr float kStallDeep = 6.0f, kStallHand = 0.55f;    // behind the counter; and how far before it one stands

// Ring o Roses: bottles in rows on a slanting table. A ring that comes down over a neck stays.
constexpr int kPegs = 28;    // 7 across, 4 deep
constexpr float kNeckR = 0.034f, kRingR = 0.088f;
Vec3 peg(int i);    // the top of the neck
// Dead Eye: three chains of tin ducks, the middle one the other way and quicker, the back one small.
constexpr int kDucks = 21;
Vec3 duck(double t, int i);    // its middle
float duckR(int i);
int duckWorth(int i);
bool duckShown(double t, int i);    // not behind the painted waves at the ends
// Regatta: a clown's open mouth, which sways; water in it drives the boat above.
constexpr int kLanes = 6;
constexpr float kMouthR = 0.10f;
Vec3 mouth(double t, int lane);
// Milk Round: three pyramids of six tin bottles.
constexpr int kBottles = 18;
constexpr float kBottleR = 0.055f, kBottleHigh = 0.24f;
Vec3 bottle(int i);    // its middle
// Swish: two hoops, a little smaller than they look and a little higher.
constexpr float kHoopR = 0.205f, kBasketR = 0.115f;
Vec3 hoop(int i);
// Ring the Bell: the tower's rail, from the pad to the bell.
constexpr float kStrikerLow = 0.9f, kStrikerHigh = 5.6f;
}    // namespace nyshore
}    // namespace pm
