// QueensStudioKit.h - Silverline Pictures: the pieces and where they stand.
//
// In a yard's Hand x is east and z is north. The avenue runs west from the gate on
// Halfmoon Street along z = 1657; two stages on either side of it, the back lot beyond.
#pragma once
#include "QueensRepairKit.h"

namespace pm { namespace queenspart { namespace works {
constexpr float kAveS = 1647.0f, kAveN = 1667.0f, kStageHalf = 21.0f, kStageDeep = 54.0f, kStageHigh = 13.0f;
constexpr float kTowerX = 2293.0f, kTowerZ = 1616.0f;             // the tower of the offices: the searchlight is on it
inline Hand lot(Sheets& s, float x, float z, int q = 0) { return Hand(s, Frame::facing(Vec3(x, 0, z), Vec3(0, 0, 1))).in(0, 0, 0, q); }

void stageInside(Hand h);                                         // QueensStudioStage.cpp: stage 3, in the frame of its front
void propStore(Hand h);
void westernStreet(Sheets& s);                                    // QueensStudioLot.cpp
void parisCorner(Sheets& s);
void propsYard(Sheets& s);
void seaTank(Hand h);

// Things a film is made with.
void lightStand(Pen& p, float x, float z, float high, float yaw, bool lit);
void filmCamera(Pen p, bool dolly);                               // looks along +z
void directorsChair(Hand& h, float x, float z, int quarters, const char* name, const Vec3& cloth_, const char* sit = nullptr);
void flatBack(Pen& p, float x0, float x1, float high, float z, float side);        // the timber behind a painted wall
void sandbags(Pen& p, float x, float z, int n);
}}} // namespace pm::queenspart::works
