// =============================================================================
//  DriversWill.h - what a driver tells the car, and what the car tells the driver.
//
//  Traffic (Traffic.h) knows how to follow, to stop, to change lanes and to crash. It
//  does not know who is at the wheel. These two small structures sit in every
//  TrafficCar and are the whole of the talk between it and Drivers (Drivers.h):
//
//      DriverSees   written by Traffic::think: what is ahead and what it stops for
//      DriverWill   read by it: how this one drives. As it stands here: as always
//
//  A will only ever takes away room or asks for something that Traffic grants when it
//  is safe. It cannot run a light, cannot shorten a braking distance and cannot
//  move over into anybody: all the tests for that stay where they were.
// =============================================================================
#pragma once
#include <cstdint>

namespace pm {

// What a car stands or slows for, as bits.
enum DriverHalt : uint8_t { HaltLight = 1, HaltCrossing = 2, HaltJunction = 4, HaltExit = 8, HaltTurn = 16 };

struct DriverSees {
    float   gap = 1e9f, speed = 0.0f;    // to the bumper of the car ahead on its way, and what that one does
    int     ahead = -1;                  // its number among the cars of this frame; -1: nobody
    float   wall = 1e9f;                 // to whatever else is in the road
    int     wallId = -1;                 // TrafficObstacle::id
    bool    wallCar = false, wallStands = false;
    float   toLine = 1e9f;               // from the nose to the stop line; negative: over it
    uint8_t halt = 0;                    // DriverHalt
    bool    green = false;               // the light ahead, if there is one
    bool    wantsOver = false;           // it would change lanes, and there is no room
    int     overTo = 0;                  // ... to this lane's index
};

struct DriverWill {
    float   pace = 1.0f;                 // of the speed it would like, 0.3 .. 1.3
    float   cap = 99.0f;                 // no faster than this now, m/s
    float   gap = 1.0f;                  // of the seconds it keeps, 0.75 .. 2.5
    float   room = 0.0f;                 // metres more than usual to a car it stands behind
    float   foot = 1.0f;                 // of the pull it takes off with, 0.35 .. 1.3
    float   late = 0.0f;                 // seconds more before it moves off
    float   shy = 0.0f;                  // metres short of the stop line, more than usual
    // Something of its own to stop behind: a place at the kerb, a gap held open for somebody.
    float   ghost = 1e9f, ghostSpeed = 0.0f;          // metres from the nose
    int     turn = -2;                   // at the next junction: -1, 0, 1; -2: the dice of the road
    int     side = 0;                    // -1 a lane to the middle, +1 one to the kerb, when there is room; 0: as it sees fit
    bool    stay = false;                // changes lanes only for a turn
    float   lean = 0.0f;                 // off the middle of its lane, metres to the right
    bool    shut = false;                // does not move: stalled, or nobody at the wheel
    bool    gives = false;               // stops for whoever waits at a kerb without a light, from further off
    bool    takes = false;               // does not, when they only wait
    bool    mends = false;               // after a knock: back into the lane, if the car still can
    bool    flash = false;               // the headlights, for this moment: read by whoever draws
};

} // namespace pm
