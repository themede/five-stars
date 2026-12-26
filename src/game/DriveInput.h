// =============================================================================
//  DriveInput.h - what the player holds down, as a driver's hands and feet.
//
//  Keys and a pad go in, a CarInput comes out: the same for a car and a
//  motorcycle. It knows no window, so a test can drive with it.
//
//  A key is a switch and a foot is not. A pedal goes down in a fifth of a
//  second, so a tap is a dab. A steering key asks for the most the front tyres
//  can use at this speed and no more - at 80 km/h that is thirteen degrees, not
//  the twenty the lock allows - and the hands take their time to get there.
//  Let go, the rim is left to the road (CarInput::hands), which brings it back
//  and, in a slide, takes it to where the car is going.
//
//  The one thing here that a driver does not do himself is `counterSteer`: it
//  takes lock off as the tail comes round. It is an aid, it has this switch.
// =============================================================================
#pragma once
#include "../vehicle/Chassis.h"

namespace pm {

struct DriveKeys {
    bool ahead = false, back = false, left = false, right = false, hand = false;
};

// A pad's triggers and stick (input/Gamepad.h's PadDrive), 0 where there is none.
struct DriveSticks {
    float ahead = 0.0f, back = 0.0f;     // 0..1
    float steer = 0.0f;                  // -1 left .. +1 right
    float hand = 0.0f;
};

// What a driver knows of the car under them.
struct DriveSense {
    float along = 0.0f;                  // signed speed, m/s
    int   gear = 1;                      // -1 reverse, 0 neutral, 1 and up
    float lock = 0.6f;                   // radians, the front wheels' most
    float steer = 0.0f;                  // ... and where they are now
    float wheelbase = 2.6f;
    float grip = 10.0f;                  // m/s^2 the tyres hold sideways
    float tip = 20.0f;                   // ... and what it would fall over at
    float peak = 0.18f;                  // slip angle where a front tyre gives most
    float nose = 0.0f;                   // which way the front axle travels, + right of straight ahead
    float tail = 0.0f;                   // ... and the rear one
    bool  meant = false;                 // the parking brake put it into this slide
    float tailFree = 0.13f;              // how far this car lets that go before the aid takes lock off

    static DriveSense of(const Vehicle& car) {
        DriveSense s;
        s.along = car.speed();
        s.gear = car.pt().gear();
        s.lock = car.spec.steerMax;
        s.steer = car.steerAngle();
        s.wheelbase = car.spec.wheelbase;
        s.grip = car.gripAccel();
        s.tip = car.tipAccel();
        s.peak = std::tan(HALF_PI / car.spec.tyre.Clat) / car.spec.tyre.Blat;
        s.nose = car.axleSlip(0);
        s.tail = car.axleSlip(car.axleCount() - 1);
        s.tailFree = car.spec.tailFree;
        s.meant = car.slideMeant();
        return s;
    }
};

struct DriveTuning {
    // The aid: takes lock off as the tail comes out further than its tyres
    // work, this share of what would stop it at counterAngle more. Or never.
    bool  counterSteer = true;
    float counterShare = 0.90f;
    float counterAngle = 0.42f;
    float counterLead = 0.28f;           // s it sees the tail coming
    float meantAngle = 0.32f;            // the tail may hang this far once the parking brake asked for it

    float gasStart = 0.30f,   gasRise = 0.22f,   gasFall = 0.10f;    // what a key gives at once, s to all of it, s to nothing
    float liftFrom = 0.44f, liftOver = 0.22f, liftLead = 0.15f;      // rad, rad, s: the same aid's foot, coming off the gas
    float brakeStart = 0.35f, brakeRise = 0.14f, brakeFall = 0.08f;
    float handsSlow = 2.6f,   handsFast = 1.5f;                     // rad/s at the wheels, standing and at 35 m/s
    float gather = 0.12f;                                            // s until the hands move that fast
};

class PlayerDrive {
public:
    DriveTuning tune;

    void reset() { m_gas = m_brake = m_angle = m_share = m_held = m_tail = 0.0f; m_way = 0; }

    // A car.
    CarInput update(float dt, const DriveKeys& k, const DriveSticks& p, const DriveSense& s) {
        CarInput in = pedals(dt, k, p, s.along, s.gear);
        const float v = std::fabs(s.along);
        const int way = (k.right ? 1 : 0) - (k.left ? 1 : 0);
        const bool stick = way == 0 && std::fabs(p.steer) > 0.01f;
        const float ask = way ? (float)way : stick ? clampf(p.steer, -1.0f, 1.0f) : 0.0f;
        m_held = way && way == m_way ? m_held + dt : 0.0f;
        m_way = way;
        in.wholeLock = true;
        // The other half of catching a slide: past what the wheel alone can
        // catch the foot comes off, by as much. A trigger is the player's own.
        if (tune.counterSteer && k.ahead && p.ahead < 0.02f && v > 4.0f && s.along > 0.0f) {
            const float runs = std::fabs(s.tail + (tune.liftLead + dt) * clampf((s.tail - m_tail) / dt, -2.5f, 2.5f));
            in.throttle *= 1.0f - 0.9f * saturate((runs - tune.liftFrom) / tune.liftOver);
        }

        if (ask == 0.0f && v > 3.0f && s.along > 0.0f) {
            // Let go: the road brings the rim back and the hands help it and hold
            // it straight - a car left wholly to its caster wanders. In a slide
            // they open, and it runs to where the car is going.
            in.hands = lerpf(0.60f, 0.0f, saturate((std::fabs(s.tail) - 0.07f) / 0.07f));
            in.steer = 0.0f;
            // A tail that runs away faster than the caster winds the rim is
            // caught by the hands: to where the car goes, and ahead of the swing.
            if (tune.counterSteer) {
                const float swing = clampf((s.tail - m_tail) / dt, -2.5f, 2.5f);
                const float quick = saturate((std::fabs(s.tail) - 0.20f) / 0.12f) * saturate(swing * signf(s.tail) / 0.4f);
                in.steer = quick > 0.0f ? clampf(s.nose + (0.10f + 2.0f * dt) * swing, -s.lock, s.lock) / std::max(s.lock, 0.01f) : 0.0f;
                in.hands = std::max(in.hands, quick);
            }
            m_angle = s.steer;
            m_tail = s.tail;
            return in;
        }

        // The most the front axle has a use for: the angle of the corner itself
        // and what its tyres have to slip to hold it. One that would tip first
        // is asked for less than that.
        const float hold = std::min(s.grip, 0.56f * s.tip), share = hold / std::max(s.grip, 0.1f);
        const float slip = 0.95f * s.peak * share * share;
        const float corner = std::atan(s.wheelbase * hold / std::max(v * v, 0.5f));
        const float side = signf(ask);
        float most = std::min(corner + slip, s.lock);
        // Against a slide the wheel goes as far as the car goes sideways, and
        // a little more.
        const float out = v > 4.0f && s.along > 0.0f ? s.tail : 0.0f;
        const bool against = std::fabs(out) > 0.10f && out * side > 0.0f;
        if (against) most = std::min(std::max(most, s.nose * side + 0.5f * slip), s.lock);
        // A stick is finest in its middle.
        float want = side * most * (stick ? std::pow(std::fabs(ask), 1.4f) : std::fabs(ask));
        // The hands feel the front tyres let go, and do not wind on past that.
        if (!against && !k.hand && p.hand < 0.2f && v > 6.0f && s.along > 0.0f) want = side * std::min(want * side, std::max(s.nose * side + 1.10f * s.peak * share, 0.0f));
        if (tune.counterSteer && !against && ask != 0.0f) {
            // Steer by where the front is going instead of by the body, and ask
            // its tyres for less the further the tail is out: at counterAngle for
            // nothing, and past it for the other way.
            // It feels the tail go, it does not wait to see how far it went.
            const float soon = out + (tune.counterLead + dt) * clampf((s.tail - m_tail) / dt, -2.5f, 2.5f);
            const float over = std::max(soon * signf(out) - (s.meant ? tune.meantAngle : s.tailFree), 0.0f);
            const float held = s.nose + side * std::fabs(want) / std::max(most, 0.01f) * slip * (1.0f - over / tune.counterAngle);
            want = lerpf(want, held, tune.counterShare * saturate(over / 0.09f));
        }
        want = clampf(want, -s.lock, s.lock);

        float rate = lerpf(tune.handsSlow, tune.handsFast, saturate(v / 35.0f));
        if (stick) rate *= 2.0f;
        else rate *= lerpf(0.35f, 1.0f, saturate(m_held / tune.gather));
        // Back over the middle, and to catch a slide, hands are quicker.
        if (against || want * m_angle < 0.0f || std::fabs(want) < std::fabs(m_angle)) rate *= 1.9f;
        m_angle = moveTowards(m_angle, want, rate * dt);
        in.steer = m_angle / std::max(s.lock, 0.01f);
        m_tail = s.tail;
        return in;
    }

    // Anything that takes a share of its own (a motorcycle's lean): the pedals
    // as above, the steering a plain rise and release.
    CarInput update(float dt, const DriveKeys& k, float along, int gear) { return update(dt, k, DriveSticks(), along, gear); }
    CarInput update(float dt, const DriveKeys& k, const DriveSticks& p, float along, int gear) {
        CarInput in = pedals(dt, k, p, along, gear);
        const float way = (k.right ? 1.0f : 0.0f) - (k.left ? 1.0f : 0.0f);
        const float ask = way != 0.0f ? way : clampf(p.steer, -1.0f, 1.0f);
        const float rate = lerpf(7.0f, 3.5f, saturate(std::fabs(along) / 35.0f)) * (std::fabs(ask) < std::fabs(m_share) || ask * m_share < 0.0f ? 1.6f : 1.0f);
        in.steer = m_share = moveTowards(m_share, ask, rate * dt);
        return in;
    }

private:
    static float foot(float now, float key, float trigger, float start, float rise, float fall, float dt) {
        if (trigger > key) return trigger;                        // a trigger is a foot already
        if (key <= 0.0f) return moveTowards(now, 0.0f, dt / fall);
        return std::min(std::max(now, start) + (1.0f - start) * dt / rise, 1.0f);
    }

    // `along`: signed speed, m/s. `gear`: -1 reverse, 0 neutral, 1 and up.
    // W is "go", and which way "go" is depends on the gear, exactly like an
    // automatic: S brakes, and from a standstill backs up.
    CarInput pedals(float dt, const DriveKeys& k, const DriveSticks& p, float along, int gear) {
        CarInput in;
        const bool ahead = k.ahead || p.ahead > 0.02f, back = k.back || p.back > 0.02f, reverse = gear < 0;
        const float w = k.ahead ? 1.0f : 0.0f, s = k.back ? 1.0f : 0.0f;
        const DriveTuning& t = tune;
        // Setting off, the foot goes straight down; and it is one foot: on the
        // brake it is not on the gas.
        const float start = std::fabs(along) < 4.0f ? 1.0f : t.gasStart;
        if (reverse ? w > 0.0f : s > 0.0f) m_gas = 0.0f;
        m_gas   = foot(m_gas,   reverse ? s : w, reverse ? p.back : p.ahead, start, t.gasRise, t.gasFall, dt);
        m_brake = foot(m_brake, reverse ? w : s, reverse ? p.ahead : p.back, t.brakeStart, t.brakeRise, t.brakeFall, dt);
        in.throttle = m_gas;
        in.brake = m_brake;
        if (!reverse && back && !ahead && along < 0.6f) in.gearRequest = -1;
        if (reverse && ahead && !back && along > -0.6f) in.gearRequest = 1;
        in.handbrake = std::max(k.hand ? 1.0f : 0.0f, p.hand);
        return in;
    }

    float m_gas = 0.0f, m_brake = 0.0f;
    float m_angle = 0.0f;                // where the hands have the front wheels, radians
    float m_share = 0.0f;
    float m_tail = 0.0f;                 // DriveSense::tail a frame ago
    float m_held = 0.0f;                 // s the steering key has been down
    int   m_way = 0;
};

// A driver's right hand: keeps a manual gearbox in its band so the player
// only has to steer. Automatics already shift themselves.
inline void autoGear(const Vehicle& car, CarInput& in) {
    const Powertrain& p = car.pt();
    if (in.gearRequest != kGearKeep) return;         // the driver asked for one
    if (p.gear() == 0 && in.throttle > 0.05f) { in.gearRequest = 1; return; }
    if (p.spec().gearbox.automatic || p.gear() <= 0) return;

    const float rpm = car.out().engineRpm;
    // Never past what the engine can do: a diesel stops at 4600. One that lives above
    // seven thousand is let up there.
    const float most = p.spec().engine.limiterRpm, high = std::max(most / 7000.0f, 1.0f);
    const float up = std::min(lerpf(4200.0f, 6400.0f, saturate(in.throttle)) * high, 0.92f * most);
    if (rpm > up && p.gear() < p.gearCount())      in.shiftUp = true;
    else if (rpm < 1450.0f && p.gear() > 1)        in.shiftDown = true;
}

} // namespace pm
