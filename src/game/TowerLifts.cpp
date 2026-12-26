// See TowerLifts.h.
#include "TowerLifts.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace towercore;
namespace {
constexpr float kPull = 1.15f, kStand = 3.6f, kDoorTime = 1.5f;         // metres a second squared; seconds
}

void TowerLifts::reset(int tower, uint32_t seed) {
    m_tower = tower;
    m_power = true; m_recalled = false;
    m_levels.clear();
    const std::vector<TowerStoreyPlan>& all = towerPlans(tower);
    for (size_t i = 0; i + 1 < all.size(); ++i) m_levels.push_back(all[i].y);
    for (int i = 0; i < kCars; ++i) {
        LiftCar& c = m_cars[i];
        c = LiftCar{};
        // Two always wait below, the others stand wherever they were last wanted.
        seed = seed * 1664525u + 1013904223u;
        c.at = i % 3 == 0 ? 0 : (int)((seed >> 12) % (uint32_t)std::max<size_t>(1, m_levels.size()));
        c.y = m_levels.empty() ? 0 : m_levels[(size_t)c.at];
        c.told.assign(m_levels.size(), 0);
    }
}
int TowerLifts::nearest(float y) const {
    int best = 0;
    for (int i = 1; i < (int)m_levels.size(); ++i) if (std::fabs(m_levels[(size_t)i] - y) < std::fabs(m_levels[(size_t)best] - y)) best = i;
    return best;
}
void TowerLifts::go(int car, int storey) {
    LiftCar& c = m_cars[(size_t)car];
    if (storey < 0 || storey >= storeys() || !m_power || m_recalled) return;
    if (storey == c.at && c.state != LiftState::Moving) { if (c.state == LiftState::Idle) c.state = LiftState::Opening; return; }
    c.told[(size_t)storey] |= 1;
    if (c.state == LiftState::Open) c.wait = std::max(c.wait, kStand - .8f);        // it was told: it need not wait longer
}
int TowerLifts::call(int storey, int way) {
    if (storey < 0 || storey >= storeys() || !m_power || m_recalled) return -1;
    int best = -1;
    float soon = 1e9f;
    for (int i = 0; i < kCars; ++i) {
        const LiftCar& c = m_cars[i];
        if (c.state == LiftState::Stuck || c.state == LiftState::Dead) continue;
        if (c.told[(size_t)storey] & 2) return i;               // somebody pressed it already
        float d = std::fabs(m_levels[(size_t)storey] - c.y);
        const bool toward = c.way == 0 || (float)c.way * (m_levels[(size_t)storey] - c.y) > 0;
        if (!toward) d += 60.0f;
        if (c.way && way && c.way != way) d += 15.0f;
        for (uint8_t t : c.told) if (t) d += 8.0f;
        if (d < soon) { soon = d; best = i; }
    }
    if (best < 0) return -1;
    LiftCar& c = m_cars[(size_t)best];
    if (c.at == storey && c.state != LiftState::Moving) {
        if (c.state == LiftState::Idle || c.state == LiftState::Closing) c.state = LiftState::Opening;
        c.wait = 0;
    } else c.told[(size_t)storey] |= 2;
    return best;
}
bool TowerLifts::called(int storey) const {
    for (const LiftCar& c : m_cars) if (storey >= 0 && storey < (int)c.told.size() && c.told[(size_t)storey] & 2) return true;
    return false;
}
int TowerLifts::openAt(int storey) const {
    for (int i = 0; i < kCars; ++i) if (m_cars[i].at == storey && m_cars[i].door > .6f && m_cars[i].state != LiftState::Closing) return i;
    return -1;
}
int TowerLifts::carOf(const Vec3& p) const {
    if (m_tower < 0) return -1;
    const TowerAt& t = towers()[(size_t)m_tower];
    if (!t.found) return -1;
    const Vec3 q = t.inPlan(p), c = towerCore(t);
    const float u = q.x - c.x, v = q.z - c.z;
    const bool left = u > kShaftL0 && u < kShaftL1 + .02f, right = u > kShaftR0 - .02f && u < kShaftR1;
    if (!left && !right) return -1;
    const int k = (int)std::floor((v + 1.5f * kShaftStep) / kShaftStep);
    if (k < 0 || k > 2) return -1;
    const int i = (left ? 0 : 3) + k;
    return std::fabs(p.y - m_cars[i].y) < 1.2f ? i : -1;
}

void TowerLifts::choose(LiftCar& c) {
    // On in the same direction while anything is wanted there; then back.
    auto next = [&](int way) {
        for (int i = c.at + way; i >= 0 && i < storeys(); i += way) if (c.told[(size_t)i]) return i;
        return -1;
    };
    int to = c.way ? next(c.way) : -1;
    if (to < 0) {
        const int up = next(1), down = next(-1);
        to = up < 0 ? down : down < 0 ? up : (c.way < 0 ? up : up - c.at <= c.at - down ? up : down);
        if (c.way && to < 0) c.way = 0;
    }
    c.to = to;
    c.way = to < 0 ? 0 : to > c.at ? 1 : -1;
}

void TowerLifts::stick(int car) {
    LiftCar& c = m_cars[(size_t)car];
    if (c.state == LiftState::Stuck) return;
    c.state = LiftState::Stuck; c.v = 0; c.wait = 0; c.jolt = 1; c.slow = false;
    if (c.door < .5f) c.door = 0;
}
void TowerLifts::release(int car) {
    LiftCar& c = m_cars[(size_t)car];
    if (c.state != LiftState::Stuck && c.state != LiftState::Dead) return;
    c.to = nearest(c.y); c.slow = true; c.jolt = .5f; c.v = 0; c.wait = 0;
    c.way = m_levels[(size_t)c.to] > c.y ? 1 : -1;
    std::fill(c.told.begin(), c.told.end(), (uint8_t)0);
    c.told[(size_t)c.to] = 1;
    c.state = LiftState::Moving;
}
bool TowerLifts::pry(int car) {
    LiftCar& c = m_cars[(size_t)car];
    if (c.state != LiftState::Stuck && c.state != LiftState::Dead) return false;
    const int n = nearest(c.y);
    if (std::fabs(m_levels[(size_t)n] - c.y) > .42f) return false;             // no higher than one steps
    c.at = n; c.door = std::min(1.0f, c.door + .34f);
    return true;
}
void TowerLifts::power(bool on) {
    if (on == m_power) return;
    m_power = on;
    for (int i = 0; i < kCars; ++i) {
        LiftCar& c = m_cars[i];
        if (!on) {
            if (c.state == LiftState::Moving) { c.jolt = 1; c.v = 0; }
            c.state = LiftState::Dead; c.wait = 0;
        } else if (c.state == LiftState::Dead) release(i);
    }
}
void TowerLifts::recall() {
    m_recalled = true;
    for (LiftCar& c : m_cars) {
        std::fill(c.told.begin(), c.told.end(), (uint8_t)0);
        if (!c.told.empty()) c.told[0] = 1;
    }
}

void TowerLifts::update(float dt, const std::function<bool(int)>& ready, const std::function<bool(int)>& blocked) {
    const float most = m_levels.size() > 32 ? 7.0f : 5.4f;
    for (int i = 0; i < kCars; ++i) {
        LiftCar& c = m_cars[i];
        c.jolt = std::max(0.0f, c.jolt - 1.6f * dt);
        switch (c.state) {
        case LiftState::Dead: c.wait += dt; break;
        case LiftState::Stuck: c.wait += dt; break;
        case LiftState::Idle:
            if (m_recalled && c.at == 0) { c.state = LiftState::Opening; break; }
            choose(c);
            if (c.to >= 0) { c.state = LiftState::Moving; c.v = 0; }
            break;
        case LiftState::Moving: {
            if (!c.slow) {
                // Somebody may have called from a storey still ahead: stop there on the way.
                for (int n = c.at; n >= 0 && n < storeys() && n != c.to; n += c.way) {
                    const float d = (m_levels[(size_t)n] - c.y) * (float)c.way;
                    if (c.told[(size_t)n] && n != c.at && d > .5f * c.v * c.v / kPull + .1f) { c.to = n; break; }
                }
            }
            const float goal = m_levels[(size_t)c.to], left = (goal - c.y) * (float)c.way;
            const float top = c.slow ? .45f : most;
            c.v = std::min(std::min(c.v + kPull * dt, top), std::sqrt(std::max(0.0f, 2 * kPull * std::max(0.0f, left - .5f * c.v * dt))) + .03f);
            c.y += (float)c.way * std::min(c.v * dt, std::max(0.0f, left));
            while (c.at + c.way >= 0 && c.at + c.way < storeys() && c.at != c.to && (m_levels[(size_t)(c.at + c.way)] - c.y) * (float)c.way < .3f) c.at += c.way;
            if (left < .004f) {
                c.y = goal; c.v = 0; c.at = c.to; c.slow = false;
                c.told[(size_t)c.at] = 0;
                c.state = LiftState::Opening;
            }
            break;
        }
        case LiftState::Opening:
            if (c.door <= 0 && ready && !ready(c.at)) break;    // not before there is something behind the doors
            c.door = std::min(1.0f, c.door + dt / kDoorTime);
            if (c.door >= 1) { c.state = LiftState::Open; c.wait = 0; }
            break;
        case LiftState::Open:
            c.told[(size_t)c.at] = 0;
            c.wait += dt;
            if (m_recalled) break;                               // they stay open for the firemen
            if (blocked && blocked(i)) { c.wait = std::min(c.wait, kStand - 1.0f); break; }
            if (c.wait > kStand) c.state = LiftState::Closing;
            break;
        case LiftState::Closing:
            if (blocked && blocked(i)) { c.state = LiftState::Opening; break; }
            c.door = std::max(0.0f, c.door - dt / kDoorTime);
            if (c.door <= 0) { c.state = LiftState::Idle; c.told[(size_t)c.at] = 0; }
            break;
        }
    }
}

} // namespace pm
