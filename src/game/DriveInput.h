// =============================================================================
//  DriveInput.h - what the player holds down, as a driver's hands and feet.
//
//  Keys (and, once there is one, a pad) go in, a CarInput comes out: the same
//  for a car and a motorcycle. It knows no window, so a test can drive with it.
//
//  Today a key is a switch: down is all of the pedal and all of the wheel. How
//  a tap becomes a small input is for the driving session to put in here, and
//  that is what `dt` and the state are for.
// =============================================================================
#pragma once
#include "../vehicle/Chassis.h"

namespace pm {

struct DriveKeys {
    bool ahead = false, back = false, left = false, right = false, hand = false;
};

class PlayerDrive {
public:
    void reset() {}

    // `along`: signed speed, m/s. `gear`: -1 reverse, 0 neutral, 1 and up.
    // W is "go", and which way "go" is depends on the gear, exactly like an
    // automatic: S brakes, and from a standstill backs up.
    CarInput update(float dt, const DriveKeys& k, float along, int gear) {
        (void)dt;
        CarInput in;
        if (gear >= 0) {
            in.throttle = k.ahead ? 1.0f : 0.0f;
            in.brake    = k.back ? 1.0f : 0.0f;
            if (k.back && !k.ahead && along < 0.6f) in.gearRequest = -1;
        } else {
            in.throttle = k.back ? 1.0f : 0.0f;
            in.brake    = k.ahead ? 1.0f : 0.0f;
            if (k.ahead && !k.back && along > -0.6f) in.gearRequest = 1;
        }
        in.steer = (k.right ? 1.0f : 0.0f) - (k.left ? 1.0f : 0.0f);
        in.handbrake = k.hand ? 1.0f : 0.0f;
        return in;
    }
};

// A driver's right hand: keeps a manual gearbox in its band so the player
// only has to steer. Automatics already shift themselves.
inline void autoGear(const Vehicle& car, CarInput& in) {
    const Powertrain& p = car.pt();
    if (in.gearRequest != kGearKeep) return;         // the driver asked for one
    if (p.gear() == 0 && in.throttle > 0.05f) { in.gearRequest = 1; return; }
    if (p.spec().gearbox.automatic || p.gear() <= 0) return;

    const float rpm = car.out().engineRpm;
    // Never past what the engine can do: a diesel stops at 4600.
    const float up = std::min(lerpf(4200.0f, 6400.0f, saturate(in.throttle)), 0.92f * p.spec().engine.limiterRpm);
    if (rpm > up && p.gear() < p.gearCount())      in.shiftUp = true;
    else if (rpm < 1450.0f && p.gear() > 1)        in.shiftDown = true;
}

} // namespace pm
