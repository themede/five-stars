// =============================================================================
//  NyUnder.h - what the newer part of the subway adds to NySubway.h: where the
//  moving stairs are and which way they go, and the machinery that moves by itself.
//
//  Everything here is, like the trains, a function of time.
// =============================================================================
#pragma once
#include <memory>
#include <utility>
#include "NySubway.h"

namespace pm { namespace nysub {

// The way from a deep platform to the hall above it: a stair in the middle, 1.1 m
// wide, and beside it on either hand a moving one. Measured along the deep line.
constexpr float kDeepRun = 0.30f;          // a step's tread
constexpr float kLane0 = 0.55f;            // half the stair in the middle
constexpr float kLaneMid = 1.14f;          // the middle of a moving stair, from the shaft's
constexpr float kLaneHalf = 0.40f;
constexpr float kStairSpeed = 0.5f;        // m/s along the slope
struct Shaft {
    bool  any = false;
    int   station = -1, rises = 0;
    int   dir = 0;                         // which way along the line it goes down
    float mid = 0;                         // its middle, across the line
    float top = 0, foot = 0;               // the first step down, the floor at the bottom
    float wall = 0;                        // the inner face of the hall's wall
    float yTop = 0, yBot = 0;
};
Shaft shaftOf(int station);
// The middle of its first platform, across the line; and which way from there the track is.
std::pair<float, float> platformMiddles(int station);

// Under this foot, is there a moving stair, and how fast does it carry? World
// velocity in `v`; false on the fixed one, on a landing, or where it stands still.
bool  carriedBy(const Vec3& feet, double seconds, Vec3& v);
// Lane 0 is on the side of -a, lane 1 of +a. +1 up, -1 down, 0 out of order.
int   laneGoes(int station, int lane, double seconds);
void  setLaneBroken(int station, int lane, bool broken);

// The day's own things: water between the rails, metres over the bed, and a stair to
// the street (one of allStairs()) with a barrier before it.
void  setWater(int station, float metres);
void  setStairShut(int stair, bool shut);

// Behind the scenes. Somebody welds in the shed: how bright, 0..1, and where. The chair
// in the signal room, for whoever has the night.
float weldingAt(double seconds);
Vec3  weldingPlace();
Vec3  signalSeat(float& yaw);

std::unique_ptr<NyMover> makeNyUnderBehind();            // the lamps on the signal room's wall, the arc in the shed
std::unique_ptr<NyMover> makeNyUnderWorks();             // the steps of every moving stair near the eye
std::unique_ptr<NyMover> makeNyUnderBoards();            // what comes next, over the platforms
std::unique_ptr<NyMover> makeNyUnderToday();             // water, barriers

}} // namespace pm::nysub
