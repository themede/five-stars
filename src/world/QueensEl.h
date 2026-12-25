// =============================================================================
//  QueensEl.h - the elevated railway over Meridian Avenue, for whoever asks where
//  its trains and its iron are.
//
//  Two tracks along x at z = 1330, five stations, three trains of five cars. Where a
//  car is depends on the time and on nothing else, so the picture, a passenger in the
//  car and whatever it might hit all get the same answer.
// =============================================================================
#pragma once
#include "Queens.h"

namespace pm {
namespace queensel {
constexpr float kTrack = 2.1f;                     // each track's middle from the line's; eastbound runs on the south one
constexpr int   kTrains = 3, kCars = 5, kStations = 5;
constexpr float kCarHalf = 7.6f, kCarWide = 1.35f, kCarPitch = 15.7f, kFloor = queens::kElFloorY - queens::kElRailY;
constexpr float kDoorZ[3] = { -4.9f, 0.0f, 4.9f }, kDoorHalf = 0.65f;    // along a car, from its middle
constexpr float kPlatformHalf = 41.0f;
constexpr float kStationX[kStations] = { 2090, 2405, 2745, 3085, 3425 };

struct Car {
    Vec3  pos;                                     // on the rails, under the middle of the car
    float yaw = 0;                                 // the way its own front points; a car never turns round
    Vec3  dir;                                     // the way it goes, or is about to go
    float speed = 0;                               // along dir, never negative
    float door = 0;                                // 0 shut .. 1 open
    int   side = 0;                                // where the platform is: -1 south, +1 north, 0 between stations
    int   station = -1;                            // where it stands, or -1
};
// Car 0 is a train's western end, car 4 its eastern. Any time, also below 0.
Car    elCar(double seconds, int train, int index);
double elCycle();                                  // seconds after which every train is where it was
const char* stationName(int station);              // "GANTRY ST"
// The middle of the track that a train going `way` (+1 east) uses at x.
float  trackZ(float x, int way);
// Is there a column, a stair or a landing's post within r of this spot of pavement?
bool   covers(const queens::Town& town, float x, float z, float r);
} // namespace queensel
} // namespace pm
