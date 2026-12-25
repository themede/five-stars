// NyShoreScene.h - what the player's own doings put into the park this frame: the
// dodgem he steers, what he throws, the gun on the counter, the striker's puck.
#pragma once
#include <vector>
#include "NyDetail.h"

namespace pm {
struct ShoreScene {
    int ride = -1, seat = -1;    // nyshore::Ride and the seat he has: nobody else is drawn in his row
    int dodgem = -1;             // the car he sits in; -1: none, all run by themselves
    Mat4 dodgemAt;
    enum class Shot : int { Ring = 0, Ball, Dart, Hoop, Count };
    struct Flying {
        Shot what;
        Mat4 at;
    };
    std::vector<Flying> flying;    // in the air or lying where it landed
    uint32_t duckDown = 0;         // shooting gallery: a bit for each target that is knocked flat
    int stall = -1;                // which stall he plays at (nyshore::Stall), or -1
    int gun = -1;                  // 0 a rifle, 1 a water pistol
    Vec3 gunAt, gunDir;
    float jet = 0.0f;            // metres of water leaving the pistol
    float race[6] = {};          // water race: how far each boat is, 0..1
    float puck = 0.0f;           // strength tester, 0..1 of the way to the bell
    float hammer = 0.0f;         // 0 at rest .. 1 raised
    uint32_t bottlesDown = 0;    // ball throw: a bit for each bottle that has fallen
};
}    // namespace pm
