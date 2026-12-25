// =============================================================================
//  RouteDriver.h - hands on the wheel of the player's own car, along a route.
//
//  Traffic slides its cars along their lanes; this one works the pedals of the
//  real chassis. It aims at a point down the road, slows for what the road does
//  before it gets there, and knows nothing else: no lights, no other cars. It is
//  what drives the district end to end in a test, and `-autodrive` in the game.
// =============================================================================
#pragma once
#include "../vehicle/Chassis.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace pm {

// The gear lever, for whoever is not holding it: out of neutral when the throttle
// goes down, and up and down the box by engine speed.
inline void shiftForDriver(const Vehicle& car, CarInput& in) {
    const Powertrain& p = car.pt();
    if (in.gearRequest != kGearKeep) return;         // the driver asked for one
    if (p.gear() == 0 && in.throttle > 0.05f) { in.gearRequest = 1; return; }
    if (p.spec().gearbox.automatic || p.gear() <= 0) return;
    const float rpm = car.out().engineRpm;
    const float up = lerpf(4200.0f, 6400.0f, saturate(in.throttle));
    if (rpm > up && p.gear() < p.gearCount())      in.shiftUp = true;
    else if (rpm < 1450.0f && p.gear() > 1)        in.shiftDown = true;
}

struct RoutePoint { Vec3 p; float speed; };        // speed: the limit there, m/s

class RouteDriver {
public:
    float hurry = 1.0f;                            // of the limit
    float corner = 3.2f;                           // sideways m/s^2 it will take

    void set(const std::vector<RoutePoint>& line) {
        m_line = line;
        m_at = 0;
        m_max.assign(line.size(), 0.0f);
        // How fast each point may be taken: the limit, and how sharply the line
        // turns over the ten metres either side; then no faster than the brakes
        // can undo before the next one.
        for (size_t i = 0; i < line.size(); ++i) {
            size_t a = i, b = i;
            while (a > 0 && lengthXZ(line[i].p - line[a].p) < 8.0f) --a;
            while (b + 1 < line.size() && lengthXZ(line[b].p - line[i].p) < 8.0f) ++b;
            const Vec3 u = line[i].p - line[a].p, w = line[b].p - line[i].p;
            const float lu = lengthXZ(u), lw = lengthXZ(w);
            float v = line[i].speed * hurry;
            if (lu > 0.5f && lw > 0.5f) {
                const float turn = std::fabs(std::atan2(u.x * w.z - u.z * w.x, u.x * w.x + u.z * w.z));
                const float bend = turn / (0.5f * (lu + lw));
                if (bend > 1e-4f) v = std::min(v, std::sqrt(corner / bend));
            }
            m_max[i] = std::max(v, 3.0f);
        }
        if (!m_max.empty()) m_max.back() = 0.0f;
        for (size_t i = m_max.size(); i-- > 1;) {
            const float d = length(line[i].p - line[i - 1].p);
            m_max[i - 1] = std::min(m_max[i - 1], std::sqrt(m_max[i] * m_max[i] + 2.0f * 2.6f * d));
        }
    }
    bool   empty() const { return m_line.size() < 2; }
    size_t at() const { return m_at; }
    bool   finished(const Vec3& p) const { return empty() || lengthXZ(p - m_line.back().p) < 7.0f; }
    // Somebody or something at `at`, this wide: if it stands in the way the car
    // will be able to stop short of it. Call for each before drive().
    void watch(const Vehicle& car, const Vec3& at, float radius) {
        const Vec3 f = rotate(car.rotation(), Vec3(0, 0, 1)), d = at - car.position();
        if (std::fabs(d.y) > 2.5f) return;
        const float along = d.x * f.x + d.z * f.z, side = std::fabs(d.z * f.x - d.x * f.z);
        if (along < 0.5f || side > 0.5f * car.spec.bodyWidth + radius + 0.45f + 0.02f * along) return;
        m_clear = std::min(m_clear, along - radius - 0.5f * car.spec.bodyLength);
    }
    // Metres from the line, sideways.
    float  off() const { return m_off; }

    void drive(const Vehicle& car, CarInput& in) {
        if (empty()) return;
        const Vec3 p = car.position();
        const Vec3 f = rotate(car.rotation(), Vec3(0, 0, 1));
        // Where it is: the nearest stretch from the last one on, never far ahead.
        float best = 1e18f, run = 0.0f, t = 0.0f;
        const size_t from = m_at;
        for (size_t i = from; i + 1 < m_line.size() && run < 60.0f; ++i) {
            const Vec3 a = m_line[i].p, d = m_line[i + 1].p - a;
            const float len = std::max(lengthXZ(d), 1e-3f);
            const float u = clampf(((p.x - a.x) * d.x + (p.z - a.z) * d.z) / (len * len), 0.0f, 1.0f);
            const Vec3 q = a + d * u;
            const float o = sq(q.x - p.x) + sq(q.z - p.z) + sq(q.y - p.y);
            if (o < best) { best = o; m_at = i; t = u; }
            run += len;
        }
        m_off = std::sqrt(best);
        const float v = std::max(car.speed(), 0.0f);
        const Vec3 aim = ahead(m_at, t, 4.5f + 0.55f * v);
        const Vec3 to = aim - p;
        const float dist = std::max(lengthXZ(to), 1.0f);
        const float err = (f.z * to.x - f.x * to.z) / dist;           // sine of the angle to it, + right
        const float wheel = std::atan(2.0f * car.spec.wheelbase * err / dist);
        in.steer = clampf(wheel / 0.55f * (1.0f + v * 0.030f), -1.0f, 1.0f);
        const float want = std::min(lerpf(m_max[m_at], m_max[m_at + 1], t),
                                    std::sqrt(2.0f * 3.5f * std::max(m_clear - 2.0f, 0.0f)));
        m_clear = 1e6f;
        const float gap = want - v;
        in.throttle = gap > 0.0f ? clampf(0.18f + 0.30f * gap, 0.0f, 0.85f) : 0.0f;
        in.brake = gap < -0.6f ? clampf(-0.22f * gap, 0.0f, 1.0f) : want < 0.2f ? 0.6f : 0.0f;
        if (in.brake > 0.0f) in.throttle = 0.0f;
    }

private:
    Vec3 ahead(size_t i, float t, float metres) const {
        Vec3 at = lerp(m_line[i].p, m_line[i + 1].p, t);
        while (i + 1 < m_line.size()) {
            const float d = lengthXZ(m_line[i + 1].p - at);
            if (d >= metres) return lerp(at, m_line[i + 1].p, metres / d);
            metres -= d;
            at = m_line[++i].p;
        }
        return at;
    }
    std::vector<RoutePoint> m_line;
    std::vector<float> m_max;
    size_t m_at = 0;
    float m_off = 0.0f, m_clear = 1e6f;
};

} // namespace pm
