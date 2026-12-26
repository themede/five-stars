// =============================================================================
//  CarRoom.h - where one can sit in a car, asked of the model itself.
//
//  A NyCarModel says where its driver's hip and the hub of its wheel are, and nothing
//  about anybody else. The rest is felt for with rays: the roof over a seat, the seat
//  beside, the bench behind (its back, then its cushion), the floor. So any car that
//  comes as a NyCarModel takes people, whoever has made it. No device.
// =============================================================================
#pragma once
#include <vector>
#include "../world/NyCars.h"

namespace pm {

enum class CarPlace : int { Driver = 0, Beside, RearRight, RearLeft };

struct CarSeat {
    float rest = -1e9f, restLean = .24f;       // the face of the backrest at the height of the hip, and how it leans, m per m
    CarPlace place = CarPlace::Driver;
    Vec3  hip;                           // between the hip joints of whoever sits there
    float roof = 99.0f;                  // the lowest of the roof over them; 99: the sky
    float floor = 0.0f;                  // under their feet
    float ahead = 0.0f;                  // z the feet do not go past
};
struct CarRoom {
    std::vector<CarSeat> seats;          // the driver's is the first. Empty: not a car to look into
    Vec3  rim;                           // hub of the steering wheel ...
    Vec3  axis = Vec3(0, .39f, -.92f);   // ... out of it, towards the driver
    float rimR = .18f;
    const CarSeat* at(CarPlace p) const { for (const CarSeat& s : seats) if (s.place == p) return &s; return nullptr; }
};

// The first thing behind a point: the face of a backrest, for one before a chest. Far behind: nothing.
float carBehind(const NyCarModel& finest, const Vec3& from);
CarRoom carRoom(const NyCarModel& finest);

} // namespace pm
