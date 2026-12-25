// =============================================================================
//  EntryDemo.h - the script behind `-entrydemo`, for pictures of the player
//  getting into a car and out of it again.
//
//    -entrydemo <from>[,<view>[,<kind>[,<height>]]]
//
//  from: 1 beside the driver's door, 2 the far side, 3 behind the car,
//        4 in front of it, 5 the far side with the driver's door against a wall,
//        6 a ride in the yellow cab, 7 a bench, 8 a cafe chair
//  view: 0 front quarter on the driver's side, 1 rear quarter on that side,
//        2 from above, 3 square on to the door, 4 the far side
//  kind: a CarKind; height: the player's, metres
//
//  It only presses the key and holds the camera: the way to the door, the door
//  and the seat are the game's own.
// =============================================================================
#pragma once
#include <algorithm>
#include "../core/Math.h"

namespace pm {

struct EntryDemo {
    int   from = 0, view = 0, kind = -1;
    float height = 0.0f;
    float drive = 0.0f;         // seconds of throttle between in and out

    bool on() const { return from > 0; }

    // Where the player starts, for a car of this size standing there.
    Vec3 start(const Vec3& car, const Quat& rot, float width, float length) const {
        Vec3 p(-(0.5f * width + 2.0f), 0.0f, -1.6f);
        if (from == 2 || from == 5) p = Vec3(0.5f * width + 1.6f, 0.0f, 0.4f);
        if (from == 3) p = Vec3(0.3f, 0.0f, -0.5f * length - 1.6f);
        if (from == 4) p = Vec3(0.2f, 0.0f, 0.5f * length + 1.6f);
        if (from == 9) p = Vec3(-(0.5f * width + 1.7f), 0.0f, -0.7f);
        return car + rotate(rot, p);
    }

    // The key, on the frame it goes down: in a second after the start, out again
    // a second and a half after the body has settled in the seat.
    bool press(float dt, bool driving, bool busy) {
        if (!on()) return false;
        m_t += dt;
        if (m_step == 0 && m_t > 1.0f) { m_step = 1; return true; }
        if (m_step == 1 && driving && !busy) { m_step = 2; m_t = 0.0f; }
        if (m_step == 2 && m_t > 1.5f + drive) { m_step = 3; return true; }
        return false;
    }
    bool car() const { return from > 0 && (from < 6 || from > 8); }
    bool cab() const { return from == 6; }
    bool seat() const { return from == 7 || from == 8; }
    // Onto the seat and off it again.
    bool pressSeat(float dt, bool seated) {
        m_t += dt;
        if (m_step == 0 && m_t > 1.0f) { m_step = 1; return true; }
        if (m_step == 1 && seated) { m_step = 2; m_t = 0.0f; }
        if (m_step == 2 && m_t > 2.5f) { m_step = 3; return true; }
        return false;
    }
    bool throttle() const { return m_step == 2 && m_t > 0.5f && m_t < 0.5f + drive; }

    // `width` and `seatZ` of this car: a lorry's door is far ahead of its middle.
    Vec3  base, out = Vec3(0, 0, 1);        // of the bench or the table
    bool  rode = false;                     // the cab has been paid
    void seatCamera(Vec3& eye, Vec3& at) const {
        const Vec3 right = cross(Vec3(0, 1, 0), out);
        const float s = view == 1 ? -1.0f : 1.0f;
        eye = base + out * (view == 2 ? 0.4f : 2.7f) + right * (s * (view == 2 ? 3.6f : 2.5f)) + Vec3(0, 1.45f, 0);
        at = base + out * 0.25f + Vec3(0, 0.75f, 0);
    }
    void camera(const Vec3& car, const Quat& rot, float width, float seatZ, Vec3& eye, Vec3& at) const {
        Vec3 e(-4.0f, 1.55f, 2.6f), t(-0.75f, 0.80f, -0.10f);
        if (view == 1) { e = Vec3(-3.4f, 1.70f, -3.2f); }
        if (view == 2) { e = Vec3(-2.6f, 4.60f, -0.6f); t = Vec3(-0.75f, 0.4f, 0.0f); }
        if (view == 3) { e = Vec3(-4.6f, 1.25f, 0.1f); }
        if (view == 4) { e = Vec3(4.0f, 1.70f, 2.6f); t.x = 0.75f; }
        const Vec3 by((e.x < 0.0f ? -1.0f : 1.0f) * std::max(0.0f, 0.5f * width - 0.9f), 0.0f, seatZ);
        e += by;
        t += by;
        eye = car + rotate(rot, e);
        at = car + rotate(rot, t);
    }

private:
    float m_t = 0.0f;
    int   m_step = 0;
};

} // namespace pm
