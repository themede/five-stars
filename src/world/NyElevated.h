// =============================================================================
//  NyElevated.h - the elevated railway over Third Avenue.
//
//  Two tracks on a riveted steel viaduct, x = 430, from z = -934 to 147, five
//  stations and four six-car trains. Everything here is a pure function: where a
//  car is at a time depends on the time and nothing else, so the picture, a
//  passenger standing in the car and whatever it might hit can all ask the same
//  question and get the same answer.
// =============================================================================
#pragma once
#include <memory>
#include "NyDetail.h"

namespace pm {
class RoadNet;

void buildNyElevated(const NewYork& city, const RoadNet& net, NyDetail& out);
std::unique_ptr<NyMover> makeNyElevated();

namespace nyel {
constexpr float kX = 430.0f;               // the middle of the line
constexpr float kTrack = 2.1f;             // each track's centre from it
constexpr float kRailY = 9.0f;             // top of the rails
constexpr float kFloorY = 10.1f;           // car floors and platforms
constexpr float kZ0 = -934.0f, kZ1 = 147.0f;
constexpr int   kTrains = 4, kCars = 6, kStations = 5;
constexpr float kCarHalf = 7.5f;           // half a car body, without couplers
constexpr float kCarWide = 1.35f;          // half its width
constexpr float kCarPitch = 15.6f;
constexpr float kPlatformHalf = 49.0f;     // half a platform's length
constexpr float kDoorZ[3] = { -4.9f, 0.0f, 4.9f };   // door centres along a car
constexpr float kDoorHalf = 0.65f;

struct Station { int street; float z; };   // named after the street it stands at
constexpr Station kStation[kStations] = { { 1, -878.0f }, { 4, -640.0f }, { 7, -400.0f }, { 10, -160.0f }, { 13, 92.0f } };
// The double crossovers just outside the two terminals.
constexpr float kCrossover[2][2] = { { -820.0f, -776.0f }, { -10.0f, 34.0f } };

struct Car {
    Vec3  pos;            // on the rails under the middle of the car
    float yaw = 0.0f;     // the way the car's own front points; it never turns round
    Vec3  dir;            // the way it is going, or about to go: unit
    float speed = 0.0f;   // along dir, m/s, never negative
    float door = 0.0f;    // 0 shut .. 1 open
    int   side = 0;       // the platform side: -1 west, +1 east, 0 between stations
    int   station = -1;   // where it stands, or -1
};
// Car 0 is the southern end of a train, car 5 the northern. Any time, also below 0.
Car    car(double seconds, int train, int index);
double cycle();           // seconds after which every train is where it was

// Is this spot under the line's steel or a stair? For whoever plants street
// trees and lamp posts: nothing over 5 m tall can stand there. `r` is its radius.
bool covers(float x, float z, float r);
}
} // namespace pm
