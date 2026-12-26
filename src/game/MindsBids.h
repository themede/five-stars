// =============================================================================
//  MindsBids.h - what the minds are told, put together from what the game has.
//
//  Kept out of Minds.h, which knows nothing of buses, traffic or talk. Each of these is
//  called once a frame into a list that is kept from frame to frame.
// =============================================================================
#pragma once
#include <vector>
#include "CityFleet.h"
#include "Minds.h"

namespace pm {

// The cars, for whoever steps off a kerb. C: VehicleSense, or anything with pos, vel, fwd
// and half a length and a width. Those on a bridge overhead are nobody's worry.
template <class C> void mindCars(const std::vector<C>& cars, const Vec3& eye, float within, std::vector<MindCar>& out) {
    out.clear();
    for (const C& c : cars) {
        if (lengthXZ(c.pos - eye) > within || std::fabs(Land::over(c.pos)) > 2.5f) continue;
        MindCar m;
        m.pos = Vec3(c.pos.x, 0, c.pos.z); m.vel = Vec3(c.vel.x, 0, c.vel.z); m.fwd = c.fwd;
        m.halfLength = c.halfLength; m.halfWidth = c.halfWidth;
        out.push_back(m);
    }
}

inline void mindBuses(const CityFleet& fleet, std::vector<MindBus>& out) {
    out.clear();
    for (size_t i = 0; i < fleet.buses().size() && i + 1 < fleet.poses().size(); ++i) {
        const FleetPose& p = fleet.poses()[i + 1];
        MindBus b;
        b.id = (int)i; b.line = fleet.buses()[i].line; b.pos = p.pos; b.fwd = p.forward();
        b.doors = p.doors; b.wait = fleet.buses()[i].wait;
        // The front door, on the right; a pace out from the body.
        b.door = p.pos + p.forward() * (p.halfLength - 1.5f) + p.right() * (p.halfWidth + 0.30f);
        b.door.y = Land::streetAt(b.door.x, b.door.z);
        out.push_back(b);
    }
}

// Chatter's orders, or anybody's that have the same names. Number for number the same
// words: ChatDo and MindBidding are in one order, which Minds' test holds them to.
template <class O> void mindBids(const std::vector<O>& orders, std::vector<MindBid>& out) {
    out.clear();
    for (const O& o : orders) {
        MindBid b;
        b.key = o.key; b.life = o.life; b.what = (MindBidding)(int)o.what; b.target = o.target;
        b.seconds = o.seconds; b.pace = o.pace; b.room = o.room; b.since = o.since; b.number = o.number;
        out.push_back(b);
    }
}

// Ground that is kept free: SceneKeep, Folk::Keep, whatever has `at` and `radius`.
template <class K> void mindKeeps(const std::vector<K>& keeps, std::vector<MindKeep>& out) {
    for (const K& k : keeps) out.push_back({ k.at, k.radius });
}

} // namespace pm
