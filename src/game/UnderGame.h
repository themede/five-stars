// =============================================================================
//  UnderGame.h - everything that goes on below the pavement, as main.cpp sees it:
//  one thing to feed once a frame, and a few to read afterwards.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "TrainRide.h"
#include "../render/Renderer.h"

namespace pm {

struct UnderFeed {
    double seconds = 0.0;
    float  dt = 0.0f, hour = 12.0f, rain = 0.0f;
    int    day = 0;
    Vec3   eye, fwd = Vec3(0, 0, 1), player;
    bool   afoot = true;                   // on his own feet and nobody else's business
};

class UnderGame {
public:
    void init(const NewYork& city, const NyDetail& detail);
    void update(const UnderFeed& f, TrainRide& ride);

    // How light it is where the eye is, in place of the sky's share of a room.
    bool ambient(const Vec3& eye, const TrainRide& ride, float room, float& out) const;
    // The tubes in the cars: of the one he is in, else of those that stand before him.
    void lights(Renderer& gfx, double seconds, const Vec3& eye, const TrainRide& ride) const;

    // For pictures: the n-th of a round of views, some to every station. False past the last.
    static bool tour(int n, Vec3& feet, float& yaw);

private:
    const NewYork* m_city = nullptr;
    std::vector<NewYork::Solid> m_solids;  // those under the ground
    UnderFeed m_now;
};

} // namespace pm
