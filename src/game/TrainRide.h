// =============================================================================
//  TrainRide.h - the player as a passenger on the elevated railway.
//
//  The timetable is a pure function (NyElevated.h), so riding is only a matter of
//  remembering which car: where the passenger is follows from the time.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdio>
#include "../world/NyElevated.h"

namespace pm {

struct TrainRide {
    int   train = -1, index = 0;
    float along = 0.0f;                  // where in the car, metres from its middle
    bool  aboard() const { return train >= 0; }

    // A car with an open door within reach of someone on the platform.
    bool find(double t, const Vec3& p, int& tr, int& ix, float& at) const {
        if (std::fabs(p.y - nyel::kFloorY) > 1.2f || std::fabs(p.x - nyel::kX) > 8.0f) return false;
        for (int i = 0; i < nyel::kTrains; ++i)
            for (int k = 0; k < nyel::kCars; ++k) {
                const nyel::Car c = nyel::car(t, i, k);
                if (c.door < 0.5f || std::fabs(p.z - c.pos.z) > nyel::kCarHalf) continue;
                const float side = (p.x - c.pos.x) * (float)c.side;
                if (side < 0.0f || side > nyel::kCarWide + 2.2f) continue;
                for (float d : nyel::kDoorZ)
                    if (std::fabs(p.z - c.pos.z - d) < 1.8f) { tr = i; ix = k; at = d; return true; }
            }
        return false;
    }
    Vec3 where(double t) const {
        const nyel::Car c = nyel::car(t, train, index);
        return Vec3(c.pos.x, nyel::kFloorY, c.pos.z + along);
    }
    float yaw(double t) const {
        const nyel::Car c = nyel::car(t, train, index);
        return std::atan2(c.dir.x, c.dir.z);
    }
    // Off onto the platform; false while the doors are shut.
    bool leave(double t, Vec3& p) {
        const nyel::Car c = nyel::car(t, train, index);
        if (c.door < 0.5f || c.side == 0) return false;
        p = Vec3(c.pos.x + (float)c.side * (nyel::kCarWide + 1.1f), nyel::kFloorY, c.pos.z + along);
        train = -1;
        return true;
    }
    // "next stop  17th Street", or what to press when the doors are open.
    void line(double t, char* out, int n) const {
        const nyel::Car c = nyel::car(t, train, index);
        int s = c.station;
        if (s < 0) {
            float best = 1e9f;
            for (int i = 0; i < nyel::kStations; ++i) {
                const float d = (nyel::kStation[i].z - c.pos.z) * c.dir.z;
                if (d > -20.0f && d < best) { best = d; s = i; }
            }
        }
        char name[32] = "";
        if (s >= 0) ny::streetName(nyel::kStation[s].street, name, 32);
        std::snprintf(out, (size_t)n, c.door > 0.5f ? "%s  -  F to get off" : "next stop  %s", name);
    }
};

} // namespace pm
