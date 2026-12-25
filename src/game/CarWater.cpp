#include "CarWater.h"
#include "../world/StreetWater.h"
#include "../world/Weather.h"
#include <algorithm>

namespace pm {

float gripWithoutPuddles(const Weather& w) {
    // The two terms of Weather::traction() that water is in, as it has them.
    const float puddle = w.puddleDepth(), film = std::max(w.waterFilm() - puddle, 0.0f);
    const float lost = 0.18f * saturate(film / 0.25f), all = lost + 0.12f * saturate(puddle / 2.5f);
    const float ice = 0.48f * saturate(film / 0.15f) * saturate((0.5f - w.temperature()) * 2.0f);
    return clampf(w.traction() + std::max(all, ice) - std::max(lost, ice), 0.05f, 1.0f);
}

float carwater::depthAhead(const StreetWater& w, const Vec3& at, const Vec3& vel, float width, float dt) {
    if (!onStreet(at)) return 0.0f;
    const float v = lengthXZ(vel);
    if (v < 0.05f) return w.depthMM(at.x, at.z);
    const Vec3 dir(vel.x / v, 0.0f, vel.z / v);
    // How far a push reaches past its end (StreetWater::push), and the cell
    // that the reading is blended from. A wheel that creeps reads where it is.
    const float past = (0.5f * width + StreetWater::kCell) * saturate(v / 2.0f);
    const Vec3 a = at + dir * past;
    return w.depthAlongMM(a, a + dir * (v * dt));
}

float carwater::roll(StreetWater& w, const Vec3& a, const Vec3& b, const Vec3& vel, float width, int who) {
    const int n = std::max(1, std::min(8, (int)std::ceil(lengthXZ(b - a) / 0.25f)));
    float litres = 0.0f;
    for (int k = 0; k < n; ++k)
        litres += w.push(lerp(a, b, (float)k / (float)n), lerp(a, b, (float)(k + 1) / (float)n), vel, width, WaterHitKind::Tyre, who);
    return litres;
}

// Of the wheel's middle over the ground, not of the tread, which stands still.
static Vec3 hubVelocity(const Vehicle& car, const Vec3& at) {
    const Vec3 v = car.velocity() + cross(car.angularVel(), at - car.position());
    return Vec3(v.x, 0.0f, v.z);
}

void WheelWater::feel(Vehicle& car, const StreetWater& w, float dt) const {
    for (int i = 0; i < car.wheelCount(); ++i) {
        const WheelState& s = car.wheel(i);
        car.setWheelWater(i, s.contact && !s.lost ? carwater::depthAhead(w, s.contactPoint, hubVelocity(car, s.contactPoint), car.axleOf(i).tyre.width, dt) : 0.0f);
    }
}

float WheelWater::push(const Vehicle& car, StreetWater& w, int who) {
    float litres = 0.0f;
    for (int i = 0; i < car.wheelCount(); ++i) {
        const WheelState& s = car.wheel(i);
        const Vec3 at = s.contactPoint;
        const bool on = s.contact && carwater::onStreet(at);
        // Four metres in a frame is a car that was put somewhere, not driven.
        if (on && m_on[i] && lengthSq(at - m_was[i]) < 16.0f)
            litres += carwater::roll(w, m_was[i], at, hubVelocity(car, at), car.axleOf(i).tyre.width, who);
        m_was[i] = at;
        m_on[i] = on;
    }
    return litres;
}

void WheelWater::clear(Vehicle& car) {
    for (int i = 0; i < kMaxWheels; ++i) { m_on[i] = false; car.setWheelWater(i, 0.0f); }
}

} // namespace pm
