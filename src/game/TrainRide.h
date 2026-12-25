// =============================================================================
//  TrainRide.h - the player aboard a train, on the viaduct or under the street.
//
//  Both railways are pure functions of time (NyElevated.h, NySubway.h), so a ride
//  is only which car, and where along it.
// =============================================================================
#pragma once
#include <cstdio>
#include "../world/NewYork.h"
#include "../world/NyElevated.h"
#include "../world/NySubway.h"

namespace pm {

struct TrainRide {
    bool  under = false;                 // the subway's
    int   train = -1, index = 0;
    float along = 0.0f;                  // where in the car, metres from its middle
    bool  aboard() const { return train >= 0; }

    // A car with an open door within reach of someone on the platform.
    static bool find(double t, const Vec3& p, TrainRide& r) {
        if (p.y < -1.0f) {
            r.under = true;
            return nysub::board(t, p, r.train, r.index, r.along);
        }
        if (std::fabs(p.y - nyel::kFloorY) > 1.2f || std::fabs(p.x - nyel::kX) > 8.0f) return false;
        for (int i = 0; i < nyel::kTrains; ++i)
            for (int k = 0; k < nyel::kCars; ++k) {
                const nyel::Car c = nyel::car(t, i, k);
                if (c.door < 0.5f || std::fabs(p.z - c.pos.z) > nyel::kCarHalf) continue;
                const float side = (p.x - c.pos.x) * (float)c.side;
                if (side < 0.0f || side > nyel::kCarWide + 2.2f) continue;
                for (float d : nyel::kDoorZ)
                    if (std::fabs(p.z - c.pos.z - d) < 1.8f) { r.under = false; r.train = i; r.index = k; r.along = d; return true; }
            }
        return false;
    }
    Vec3 where(double t) const {
        if (under) return nysub::inside(nysub::car(t, train, index), 0.42f, 0, along);
        const nyel::Car c = nyel::car(t, train, index);
        return Vec3(c.pos.x, nyel::kFloorY, c.pos.z + along);
    }
    float yaw(double t) const {
        const Vec3 d = under ? nysub::car(t, train, index).dir : nyel::car(t, train, index).dir;
        return std::atan2(d.x, d.z);
    }
    // Off onto the platform; false while the doors are shut.
    bool leave(double t, Vec3& p) {
        if (under) {
            if (!nysub::alight(t, train, index, along, p)) return false;
        } else {
            const nyel::Car c = nyel::car(t, train, index);
            if (c.door < 0.5f || c.side == 0) return false;
            p = Vec3(c.pos.x + (float)c.side * (nyel::kCarWide + 1.1f), nyel::kFloorY, c.pos.z + along);
        }
        train = -1;
        return true;
    }
    // "next stop  17th Street", or what to press when the doors are open.
    void line(double t, char* out, int n) const {
        char name[32] = "";
        bool open = false;
        if (under) {
            open = nysub::car(t, train, index).door > 0.5f;
            const int s = nysub::nextStation(t, train);
            if (s >= 0) std::snprintf(name, sizeof(name), "%s", nysub::stationAt(s).name);
        } else {
            const nyel::Car c = nyel::car(t, train, index);
            open = c.door > 0.5f;
            int s = c.station;
            if (s < 0) {
                float best = 1e9f;
                for (int i = 0; i < nyel::kStations; ++i) {
                    const float d = (nyel::kStation[i].z - c.pos.z) * c.dir.z;
                    if (d > -20.0f && d < best) { best = d; s = i; }
                }
            }
            if (s >= 0) ny::streetName(nyel::kStation[s].street, name, 32);
        }
        std::snprintf(out, (size_t)n, open ? "%s  -  F to get off" : "next stop  %s", name);
    }
};

} // namespace pm
