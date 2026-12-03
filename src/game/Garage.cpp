#include "Garage.h"
#include <algorithm>
#include <cmath>

namespace pm {

const char* garagePhaseName(GaragePhase p) {
    switch (p) {
        case GaragePhase::Idle:  return "idle";
        case GaragePhase::Ready: return "ready";
        case GaragePhase::Busy:  return "busy";
        default:                 return "?";
    }
}

const char* garageDenyName(GarageDeny d) {
    switch (d) {
        case GarageDeny::None:      return "ok";
        case GarageDeny::Away:      return "away";
        case GarageDeny::TooFast:   return "too fast";
        case GarageDeny::NotSeated: return "not seated";
        case GarageDeny::Full:      return "full";
        case GarageDeny::Empty:     return "empty";
        case GarageDeny::NeedCar:   return "need car";
        case GarageDeny::NeedFoot:  return "need foot";
        default:                    return "?";
    }
}

void SafeGarage::reset() {
    m_phase = GaragePhase::Idle;
    m_deny  = GarageDeny::Away;
    m_cap   = cfg.slots;
    if (m_cap < 1) m_cap = 1;
    if (m_cap > 4) m_cap = 4;
    for (int i = 0; i < 4; ++i) m_slot[i] = GarageSlot();
    m_last   = -1;
    m_near   = false;
    m_inside = false;
    m_seated = false;
    m_foot   = true;
}

void SafeGarage::setBooth(const GarageBooth& b) {
    m_bay = b;
    if (m_bay.half.x < 0.5f) m_bay.half.x = 0.5f;
    if (m_bay.half.y < 0.5f) m_bay.half.y = 0.5f;
    if (m_bay.half.z < 0.5f) m_bay.half.z = 0.5f;
}

Vec3 SafeGarage::toLocal(const Vec3& p) const {
    const Vec3 d = p - m_bay.center;
    const float c = std::cos(m_bay.yaw);
    const float s = std::sin(m_bay.yaw);
    return Vec3(d.x * c + d.z * s, d.y, -d.x * s + d.z * c);
}

bool SafeGarage::pointInside(const Vec3& p, float shrink) const {
    const Vec3 L = toLocal(p);
    const float hx = std::max(m_bay.half.x - shrink, 0.05f);
    const float hy = std::max(m_bay.half.y - shrink, 0.05f);
    const float hz = std::max(m_bay.half.z - shrink, 0.05f);
    return std::fabs(L.x) <= hx && std::fabs(L.y) <= hy && std::fabs(L.z) <= hz;
}

bool SafeGarage::carInside(const GarageCar& car) const {
    return pointInside(car.pos, 0.0f);
}

bool SafeGarage::carFullyInside(const GarageCar& car) const {
    const float c = std::cos(car.yaw);
    const float s = std::sin(car.yaw);
    const Vec3 fwd(s, 0.0f, c);
    const Vec3 right(c, 0.0f, -s);
    const float hl = std::max(car.halfL, 0.2f);
    const float hw = std::max(car.halfW, 0.2f);
    const Vec3 corner[4] = {
        car.pos + fwd * hl + right * hw,
        car.pos + fwd * hl - right * hw,
        car.pos - fwd * hl + right * hw,
        car.pos - fwd * hl - right * hw,
    };
    const float shrink = std::max(cfg.inset, 0.0f);
    for (int i = 0; i < 4; ++i)
        if (!pointInside(corner[i], shrink)) return false;
    return true;
}

void SafeGarage::boothCorners(Vec3 out[8]) const {
    const float c = std::cos(m_bay.yaw);
    const float s = std::sin(m_bay.yaw);
    const Vec3 r(c, 0.0f, -s);
    const Vec3 f(s, 0.0f,  c);
    const Vec3 u(0.0f, 1.0f, 0.0f);
    int n = 0;
    for (int iy = 0; iy < 2; ++iy) {
        const float y = (iy == 0) ? -m_bay.half.y : m_bay.half.y;
        for (int iz = 0; iz < 2; ++iz) {
            const float z = (iz == 0) ? -m_bay.half.z : m_bay.half.z;
            for (int ix = 0; ix < 2; ++ix) {
                const float x = (ix == 0) ? -m_bay.half.x : m_bay.half.x;
                out[n++] = m_bay.center + r * x + u * y + f * z;
            }
        }
    }
}

int SafeGarage::firstEmpty() const {
    for (int i = 0; i < m_cap; ++i)
        if (!m_slot[i].filled) return i;
    return -1;
}

int SafeGarage::filled() const {
    int n = 0;
    for (int i = 0; i < m_cap; ++i)
        if (m_slot[i].filled) ++n;
    return n;
}

const GarageSlot& SafeGarage::slot(int i) const {
    static GarageSlot empty;
    if (i < 0 || i >= m_cap) return empty;
    return m_slot[i];
}

bool SafeGarage::canStore() const {
    return m_phase == GaragePhase::Ready && !m_foot && m_seated &&
           firstEmpty() >= 0;
}

bool SafeGarage::canTake() const {
    return m_phase == GaragePhase::Ready && m_foot && filled() > 0;
}

void SafeGarage::sense(float dt, const GarageCar* car, const Vec3& body,
                       bool onFoot) {
    (void)dt;
    m_foot = onFoot;
    const Vec3 who = (car && !onFoot) ? car->pos : body;
    m_near   = lengthXZ(who - m_bay.center) <= cfg.nearR;
    m_inside = pointInside(who, 0.0f);
    m_seated = (car && !onFoot) ? carFullyInside(*car) : false;

    if (m_phase == GaragePhase::Busy) {
        m_deny = GarageDeny::None;
        if (!m_inside) m_phase = GaragePhase::Idle;
        return;
    }

    if (!m_inside) {
        m_phase = GaragePhase::Idle;
        m_deny  = m_near ? GarageDeny::Away : GarageDeny::Away;
        return;
    }

    if (!onFoot) {
        if (!car) {
            m_phase = GaragePhase::Idle;
            m_deny  = GarageDeny::NeedCar;
            return;
        }
        if (!m_seated) {
            m_phase = GaragePhase::Idle;
            m_deny  = GarageDeny::NotSeated;
            return;
        }
        if (car->speed > cfg.maxSpeed) {
            m_phase = GaragePhase::Idle;
            m_deny  = GarageDeny::TooFast;
            return;
        }
        if (firstEmpty() < 0) {
            m_phase = GaragePhase::Idle;
            m_deny  = GarageDeny::Full;
            return;
        }
        m_phase = GaragePhase::Ready;
        m_deny  = GarageDeny::None;
        return;
    }

    if (filled() <= 0) {
        m_phase = GaragePhase::Idle;
        m_deny  = GarageDeny::Empty;
        return;
    }
    m_phase = GaragePhase::Ready;
    m_deny  = GarageDeny::None;
}

bool SafeGarage::store(const GarageCar& car) {
    if (m_phase == GaragePhase::Busy) return false;
    if (m_foot) {
        m_deny = GarageDeny::NeedCar;
        return false;
    }
    if (!carFullyInside(car)) {
        m_deny = GarageDeny::NotSeated;
        return false;
    }
    if (car.speed > cfg.maxSpeed) {
        m_deny = GarageDeny::TooFast;
        return false;
    }
    const int i = firstEmpty();
    if (i < 0) {
        m_deny = GarageDeny::Full;
        return false;
    }
    m_slot[i].filled = true;
    m_slot[i].kind   = car.kind;
    m_slot[i].paint  = car.paint;
    m_slot[i].wreck  = saturate(car.wreck);
    m_slot[i].yaw    = car.yaw;
    m_last  = i;
    m_phase = GaragePhase::Busy;
    m_deny  = GarageDeny::None;
    return true;
}

bool SafeGarage::take(int slot, GarageCar& out) {
    if (m_phase == GaragePhase::Busy) return false;
    if (slot < 0 || slot >= m_cap || !m_slot[slot].filled) {
        m_deny = GarageDeny::Empty;
        return false;
    }
    if (!m_foot) {
        m_deny = GarageDeny::NeedFoot;
        return false;
    }
    const GarageSlot& s = m_slot[slot];
    out.kind  = s.kind;
    out.paint = s.paint;
    out.wreck = s.wreck;
    out.yaw   = s.yaw;
    out.pos   = m_bay.center;
    out.speed = 0.0f;
    m_slot[slot] = GarageSlot();
    if (m_last == slot) {
        m_last = -1;
        for (int i = m_cap - 1; i >= 0; --i)
            if (m_slot[i].filled) { m_last = i; break; }
    }
    m_phase = GaragePhase::Busy;
    m_deny  = GarageDeny::None;
    return true;
}

bool SafeGarage::takeLast(GarageCar& out) {
    if (m_last < 0) {
        for (int i = m_cap - 1; i >= 0; --i)
            if (m_slot[i].filled) { m_last = i; break; }
    }
    if (m_last < 0) {
        m_deny = GarageDeny::Empty;
        return false;
    }
    return take(m_last, out);
}

} // namespace pm
