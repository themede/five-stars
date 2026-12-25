// =============================================================================
//  TrafficWater.cpp - the traffic in the street's water (world/StreetWater.h).
//
//  Apart from Traffic.cpp so that the driving does not need the field to run:
//  wade() is called once a frame after update() and leaves on every car what its
//  wheels are in and what its driver sees in front of it; the next update()
//  reads those.
// =============================================================================
#include "Traffic.h"
#include "CarWater.h"
#include "../vehicle/TyreWater.h"
#include "../world/StreetWater.h"

namespace pm {

void Traffic::wade(StreetWater& w, float dt) {
    if (dt <= 0.0f) return;
    for (TrafficCar& c : m_cars) {
        const Vec3 f = c.forward(), rt = c.right();
        c.wading = 0.0f;
        c.afloat = 0.0f;
        c.puddleMM = 0.0f;
        if (!w.covers(c.pos.x, c.pos.z) || w.fill() <= 0.0f) {
            c.rolled = false;
            c.wet.update(dt, c.speed, 0.0f, m_rain, !c.wrecked());
            continue;
        }

        const Vec3 vel = c.wrecked() ? Vec3(c.vel.x, 0.0f, c.vel.z) : f * c.speed;
        const float kPa = tyrewater::pressure(c.mass * 9.81f * 0.25f);
        const float ground = c.pos.y - c.cgHeight;
        float litres = 0.0f;
        for (int i = 0; i < WheelCount; ++i) {
            const Vec3 off = rt * ((wheelIsLeft(i) ? -0.5f : 0.5f) * c.track) + f * (wheelIsFront(i) ? c.toFront : c.toFront - c.wheelBase);
            const Vec3 at(c.pos.x + off.x, ground, c.pos.z + off.z);
            // The tail swings: a corner of a car that turns has a speed of its own.
            const Vec3 v = vel + Vec3(off.z, 0.0f, -off.x) * c.yawRate;
            const TyreWater t = tyrewater::at(carwater::depthAhead(w, at, v, c.tyreWidth, dt), lengthXZ(v), c.tyreWidth, kPa);
            c.wading += t.drag / std::max(c.mass, 1.0f);
            c.afloat += 0.25f * (1.0f - t.grip);
            if (c.rolled && carwater::onStreet(at) && lengthSq(at - c.wheelWas[i]) < 16.0f)
                litres += carwater::roll(w, c.wheelWas[i], at, v, c.tyreWidth, kTrafficWaterId + (int)(&c - m_cars.data()));
            c.wheelWas[i] = at;
        }
        c.rolled = true;
        c.wet.update(dt, c.speed, litres, m_rain, !c.wrecked());

        // What the driver sees coming: the deepest of the two wheel tracks over
        // the next second and a half. Not round a corner: a street ahead is straight.
        if (c.wrecked() || c.inJunction) continue;
        const float look = 5.0f + c.speed * 1.5f;
        for (int k = 1; k <= 4; ++k) {
            const float d = c.halfLength + look * 0.25f * (float)k;
            const Vec3 p = c.pos + f * d, side = rt * (0.5f * c.track);
            const float mm = 0.5f * (w.depthMM(p.x + side.x, p.z + side.z) + w.depthMM(p.x - side.x, p.z - side.z));
            if (mm > c.puddleMM) { c.puddleMM = mm; c.puddleGap = d; }
        }
    }
}

} // namespace pm
