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
    float across = 0.42f;                // ... and to the right of its front: the subway's only
    float facing = 99.0f;                // the way he looks, from its front; 99: the way it goes
    int   seat = -1;                     // of UnderRiders::seats()
    float speed = 0.0f;                  // of his own walk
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
        if (under) return nysub::inside(nysub::car(t, train, index), across, 0, along);
        const nyel::Car c = nyel::car(t, train, index);
        return Vec3(c.pos.x, nyel::kFloorY, c.pos.z + along);
    }
    float yaw(double t) const {
        if (under && facing < 90.0f) return nysub::car(t, train, index).yaw + facing;
        const Vec3 d = under ? nysub::car(t, train, index).dir : nyel::car(t, train, index).dir;
        return std::atan2(d.x, d.z);
    }
    // The eye stays in the car with him: where a ball going from a to b meets its walls, if before `hit`.
    bool walls(double t, const Vec3& a, const Vec3& b, float radius, float& hit) const {
        if (!under || !aboard()) return false;
        const nysub::Car c = nysub::car(t, train, index);
        const Vec3 o = nysub::inside(c, 0, 0, 0), side = nysub::inside(c, 1, 0, 0) - o, up = nysub::inside(c, 0, 1, 0) - o, ahead = nysub::inside(c, 0, 0, 1) - o;
        const Vec3 d = b - a;
        const float len = length(d), half[3] = { 1.24f - radius, 1.03f - radius, nysub::kCarHalf - 0.15f - radius };
        if (len < 1e-4f) return false;
        const Vec3 from = a - o - up * 1.10f, axis[3] = { side, up, ahead };
        float first = len;
        for (int i = 0; i < 3; ++i) {
            const float p = dot(from, axis[i]), v = dot(d, axis[i]) / len;
            if (std::fabs(v) < 1e-5f) continue;
            first = std::min(first, std::max(((v > 0 ? half[i] : -half[i]) - p) / v, 0.0f));
        }
        if (first >= std::min(len, hit)) return false;
        hit = first;
        return true;
    }
    // About the car on his own feet, and at its end through the door into the next.
    void walk(double t, float dt, const Vec3& dir) {
        speed = lengthXZ(dir);
        if (!under || seat >= 0 || speed < 0.05f) { speed = 0.0f; return; }
        const nysub::Car c = nysub::car(t, train, index);
        const Vec3 f(std::sin(c.yaw), 0, std::cos(c.yaw)), r = nysub::inside(c, 1, 0, 0) - nysub::inside(c, 0, 0, 0);
        const float z = dot(dir, f), x = dot(dir, r);
        facing = std::atan2(x, z);
        along += z * dt;
        across = clampf(across + x * dt, -0.62f, 0.62f);
        const float end = nysub::kCarHalf - 0.45f;
        const int all = nysub::carsOf(train), front = index < all / 2 ? -1 : 1, next = index + (along > 0 ? front : -front);      // the two halves of a train stand back to back
        if (std::fabs(along) > end) {
            if (std::fabs(across) < 0.45f && next >= 0 && next < all) {
                const int turned = next < all / 2 ? -1 : 1;
                along = next > index ? -(float)turned * end : (float)turned * end;
                if (turned != front) { across = -across; facing += PI; }
                index = next;
            }
            else along = clampf(along, -end, end);
        }
    }
    // Off onto the platform; false while the doors are shut.
    bool leave(double t, Vec3& p) {
        if (under) {
            float door = nysub::kDoorAt[0];              // the nearest
            for (float d : nysub::kDoorAt) if (std::fabs(d - along) < std::fabs(door - along)) door = d;
            if (!nysub::alight(t, train, index, door, p)) return false;
            seat = -1; across = 0.42f; facing = 99.0f;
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
        std::snprintf(out, (size_t)n, open ? "%s  -  F to get off" : seat >= 0 ? "next stop  %s      F  get up" : "next stop  %s", name);
    }
};

} // namespace pm
