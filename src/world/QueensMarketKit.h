// =============================================================================
//  QueensMarketKit.h - the Lantern Market's plan. The stalls that stand still and
//  the lanterns, spits and steam that do not both read it, so a spit turns inside
//  the frame that was built for it.
//
//  Six rows along x: three pairs of backs. The middle two rows look at each other
//  across the hall under the bridge's deck; there are the long tables. A row is
//  three groups of seven stalls with a way through between the groups.
// =============================================================================
#pragma once
#include "QueensAveKit.h"

namespace pm { namespace queenspart { namespace lanterns {
using namespace shopkit;

enum class Ware : int { Skewers, Dumplings, Cakes, Cane, Noodles, Momo, Ice, Spit, Fry, Tea, Toys, Cases, Knives, Socks, Plants, Records, Watches,
    Lamps, Count };
struct Row { float back; float look; };                // z of its back wall, and the way it sells: +1 north, -1 south
constexpr Row kRows[6] = { { 1217.0f, -1 }, { 1217.0f, 1 }, { 1229.1f, 1 }, { 1250.9f, -1 }, { 1263.0f, -1 }, { 1263.0f, 1 } };
constexpr int   kGroups = 3, kEach = 7, kStalls = kGroups * kEach;
constexpr float kPitch = 3.7f, kGroupStep = 31.5f, kFirstX = 2009.0f, kDeep = 2.4f, kCounter = .95f;
constexpr float groupX0(int g) { return kFirstX + kGroupStep * (float)g; }
constexpr float stallX(int i) { return groupX0(i / kEach) + kPitch * ((float)(i % kEach) + .5f); }
constexpr float frontZ(int row) { return kRows[row].back + kRows[row].look * kDeep; }
// Food in the four rows in the middle, everything else outside. No two alike side by side.
constexpr Ware wareOf(int row, int i) { return row == 0 || row == 5 ? (Ware)(10 + (i * 3 + row) % 8) : (Ware)((i * 3 + row * 7) % 10); }
// The bridge's columns stand at these x, 5.75 m either side of its middle.
constexpr float kBent0 = 2010.4f, kBentStep = 24.96f, kDeckLow = 7.5f;

constexpr float kArchX = 2139.0f, kArchHalf = 5.0f;    // the way in from Gantry Street, across the hall's end
const Vec3 kPylon(2139.0f, 0, 1228.2f);                // ... and the sign that turns beside it
constexpr float kPylonHigh = 10.2f;
const Vec3 kStage(2036.0f, 0, 1303.0f);                // its middle; it looks south
const Vec3 kLightWheel(2108.0f, 5.6f, 1300.0f);        // hub
const Vec3 kBigCat(2122.0f, 0, 1240.0f);               // three metres of luck, looking at whoever comes in
constexpr float kCatHigh = 3.2f;
const Vec3 kDinerSign(2333.0f, 8.6f, 1316.0f);         // the star over the diner's corner
// The pan, the pot or the fire of a stall, in its own frame (x along, z toward the buyer).
constexpr float kFireX = -1.05f, kFireZ = -.36f;

void stall(Pen& shell, Pen& fine, NyDetail& out, Ware w, int look);
void green(const Here& h, NyDetail& out);
void stage(Sheets& far_, Sheets& near_, NyDetail& out);
} } } // namespace pm::queenspart::lanterns
