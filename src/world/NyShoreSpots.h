// =============================================================================
//  NyShoreSpots.h - where people belong on Halcyon Shore, as plain data. Whoever
//  fills the pavements (FolkWorld and its kind) reads three lists and needs to know
//  nothing else about the place:
//
//      shoreSpots()   somebody stands, sits or lies here and does this
//      shoreLanes()   ways to stroll along, back and forth, each with its share
//      shoreSeats()   the seats of a ride, moving: ask again each frame
// =============================================================================
#pragma once
#include "NyShoreWays.h"

namespace pm {
enum class ShoreDoes : uint8_t { Sunbathe, Bathe, Volley, Stroll, Queue, Sit, Eat, Play, Watch, Sell, Serve, Guard, Perform, Lean, Count };
const char* shoreDoesName(ShoreDoes d);

struct ShoreSpot {
    Vec3 pos;            // the ground under them; for Bathe the bed, wherever the water takes them
    float yaw = 0.0f;    // the way they look (Sunbathe: the way the head lies)
    ShoreDoes does = ShoreDoes::Watch;
    float from = 10.0f, to = 22.0f;    // hours of the day it is taken; to < from runs over midnight
    float share = 0.6f;                // how often it is taken in those hours, on a good day
    float sit = 0.0f;                  // height of what they sit on; 0: on their feet, or on the ground
};
struct ShoreLane {
    std::vector<Vec3> at;
    float half = 1.0f;
    float share = 1.0f;
};    // people for every 10 m at the best hour
struct ShoreSeat {
    Vec3 hips, fwd, up;
    bool scream = false;
    bool arms = false;
};    // arms: over the head

const std::vector<ShoreSpot>& shoreSpots();
const std::vector<ShoreLane>& shoreLanes();
// The seats of ride `r` taken at time `t` (the same people for a whole round of the
// ride). `but`: a seat somebody else has, the player, and his row with it; -1: none.
void shoreSeats(nyshore::Ride r, double t, std::vector<ShoreSeat>& out, int but = -1);
}    // namespace pm
