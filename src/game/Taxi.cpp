#include "Taxi.h"
#include <cstring>
#include <cstdio>
#include <cmath>

namespace pm {
namespace {

void copyStr(char* dst, int n, const char* src) {
    if (!dst || n <= 0) return;
    int i = 0;
    if (src) {
        for (; src[i] && i < n - 1; ++i) dst[i] = src[i];
    }
    dst[i] = 0;
}

bool same(const char* a, const char* b) {
    if (!a || !b) return a == b;
    return std::strcmp(a, b) == 0;
}

int pickCab(const Vec3& player, const TaxiCab* cabs, int n, float radius) {
    if (!cabs || n <= 0) return -1;
    int best = -1;
    float bestD = radius;
    for (int i = 0; i < n; ++i) {
        if (!cabs[i].free || cabs[i].wrecked) continue;
        const float d = lengthXZ(cabs[i].pos - player);
        if (d <= bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}

} // namespace

const char* taxiPhaseName(TaxiPhase p) {
    switch (p) {
        case TaxiPhase::Idle:     return "idle";
        case TaxiPhase::Hailing:  return "hailing";
        case TaxiPhase::Boarding: return "boarding";
        case TaxiPhase::Riding:   return "riding";
        case TaxiPhase::Arrived:  return "arrived";
        case TaxiPhase::Refused:  return "refused";
        default:                  return "?";
    }
}

const char* taxiRefuseName(TaxiRefuse r) {
    switch (r) {
        case TaxiRefuse::None:   return "none";
        case TaxiRefuse::NoCab:  return "no cab";
        case TaxiRefuse::TooHot: return "too hot";
        case TaxiRefuse::Broke:  return "broke";
        case TaxiRefuse::NoDest: return "no dest";
        case TaxiRefuse::Busy:   return "busy";
        default:                 return "?";
    }
}

void Taxi::copyName(char* dst, int n, const char* src) const {
    copyStr(dst, n, src);
}

void Taxi::reset() {
    m_phase = TaxiPhase::Idle;
    m_refuse = TaxiRefuse::None;
    m_cab = -1;
    m_dest = -1;
    m_hailAt = Vec3();
    m_cabPos = Vec3();
    m_meter = 0.0f;
    m_lastFare = 0.0f;
    m_travelled = 0.0f;
    m_waitT = 0.0f;
    m_moveT = 0.0f;
    m_haveCabPos = false;
    m_nWp = 0;
    m_atWp = 0;
    m_routeLeft = -1.0f;
    m_prompt[0] = 0;
}

void Taxi::clearStops() {
    m_nStop = 0;
    if (m_phase == TaxiPhase::Idle || m_phase == TaxiPhase::Refused)
        m_dest = -1;
}

bool Taxi::addStop(const char* name, const Vec3& pos, float radius) {
    if (m_nStop >= kMaxStops) return false;
    if (!name || !name[0]) return false;
    TaxiStop& s = m_stops[m_nStop];
    copyName(s.name, 32, name);
    s.pos = pos;
    s.radius = std::max(1.5f, radius);
    ++m_nStop;
    return true;
}

const TaxiStop* Taxi::stop(int i) const {
    if (i < 0 || i >= m_nStop) return nullptr;
    return &m_stops[i];
}

int Taxi::findStop(const char* name) const {
    for (int i = 0; i < m_nStop; ++i)
        if (same(m_stops[i].name, name)) return i;
    return -1;
}

int Taxi::nearestStop(const Vec3& p, int except) const {
    int best = -1;
    float bestD = 1.0e9f;
    for (int i = 0; i < m_nStop; ++i) {
        if (i == except) continue;
        const float d = lengthXZ(m_stops[i].pos - p);
        if (d < bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}

bool Taxi::destUsable(int i, const Vec3& from) const {
    if (i < 0 || i >= m_nStop) return false;
    return lengthXZ(m_stops[i].pos - from) >= cfg.minHop;
}

void Taxi::pickAutoDest(const Vec3& from) {
    int a = nearestStop(from, -1);
    if (destUsable(a, from)) {
        m_dest = a;
        return;
    }
    m_dest = nearestStop(from, a);
}

bool Taxi::hired() const {
    return m_phase == TaxiPhase::Hailing || m_phase == TaxiPhase::Boarding ||
           m_phase == TaxiPhase::Riding  || m_phase == TaxiPhase::Arrived;
}

const char* Taxi::destName() const {
    if (m_dest < 0 || m_dest >= m_nStop) return "";
    return m_stops[m_dest].name;
}

Vec3 Taxi::destPos() const {
    if (m_dest < 0 || m_dest >= m_nStop) return m_hailAt;
    return m_stops[m_dest].pos;
}

Vec3 Taxi::currentAim() const {
    if (m_phase == TaxiPhase::Hailing)
        return m_hailAt;
    if (m_nWp > 0 && m_atWp < m_nWp)
        return m_wp[m_atWp];
    return destPos();
}

Vec3 Taxi::aim() const {
    return currentAim();
}

float Taxi::desiredSpeed() const {
    if (m_phase == TaxiPhase::Hailing) return cfg.approach;
    if (m_phase == TaxiPhase::Riding)  return cfg.cruise;
    return 0.0f;
}

float Taxi::remain() const {
    if (m_phase == TaxiPhase::Arrived) return 0.0f;
    if (!hired() && m_phase != TaxiPhase::Idle) return 0.0f;
    if (m_dest < 0) return 0.0f;
    if (m_routeLeft >= 0.0f && m_phase == TaxiPhase::Riding) return m_routeLeft;
    float d = 0.0f;
    Vec3 at = m_haveCabPos ? m_cabPos : m_hailAt;
    if (m_nWp > 0) {
        for (int i = m_atWp; i < m_nWp; ++i) {
            d += lengthXZ(m_wp[i] - at);
            at = m_wp[i];
        }
        d += lengthXZ(destPos() - at);
        return d;
    }
    return lengthXZ(destPos() - at);
}

float Taxi::quote() const {
    if (m_dest < 0) return 0.0f;
    const Vec3 from = m_haveCabPos ? m_cabPos : m_hailAt;
    return cfg.flagDrop + lengthXZ(destPos() - from) * 0.001f * cfg.perKm;
}

float Taxi::skipFare() const {
    const float km = (m_travelled + remain()) * 0.001f;
    return cfg.flagDrop + km * cfg.perKm * cfg.skipMul;
}

float Taxi::eta() const {
    if (cfg.cruise <= 0.05f) return 0.0f;
    if (m_phase != TaxiPhase::Riding && m_phase != TaxiPhase::Hailing)
        return 0.0f;
    return remain() / cfg.cruise;
}

float Taxi::progress() const {
    const float gone = m_travelled;
    const float left = remain();
    const float all = gone + left;
    if (m_phase == TaxiPhase::Arrived) return 1.0f;
    if (all <= 0.05f) return 0.0f;
    return saturate(gone / all);
}

void Taxi::refreshMeter() {
    m_meter = cfg.flagDrop + m_travelled * 0.001f * cfg.perKm
            + m_waitT * cfg.perSecWait
            + m_moveT * cfg.perSecMove;
    if (m_meter < cfg.flagDrop) m_meter = cfg.flagDrop;
}

void Taxi::refreshPrompt() {
    switch (m_phase) {
    case TaxiPhase::Idle:
        copyStr(m_prompt, 64, "J  hail taxi");
        break;
    case TaxiPhase::Hailing:
        copyStr(m_prompt, 64, "cab approaching");
        break;
    case TaxiPhase::Boarding:
        sprintf_s(m_prompt, "J  get in  %s  $%.2f", destName(), quote());
        break;
    case TaxiPhase::Riding:
        sprintf_s(m_prompt, "$%.2f  %s  H  skip $%.2f",
                  m_meter, destName(), skipFare());
        break;
    case TaxiPhase::Arrived:
        sprintf_s(m_prompt, "J  pay $%.2f", m_meter);
        break;
    case TaxiPhase::Refused:
        sprintf_s(m_prompt, "refused: %s", taxiRefuseName(m_refuse));
        break;
    }
}

void Taxi::closeFare(float paid) {
    m_lastFare = paid;
    m_phase = TaxiPhase::Idle;
    m_refuse = TaxiRefuse::None;
    m_cab = -1;
    m_nWp = 0;
    m_atWp = 0;
    m_haveCabPos = false;
    refreshPrompt();
}

TaxiRefuse Taxi::hail(const Vec3& player, const TaxiCab* cabs, int n,
                      int dest, int stars, float cash) {
    if (hired()) {
        m_refuse = TaxiRefuse::Busy;
        refreshPrompt();
        return TaxiRefuse::Busy;
    }

    if (stars > cfg.maxStars) {
        m_phase = TaxiPhase::Refused;
        m_refuse = TaxiRefuse::TooHot;
        refreshPrompt();
        return TaxiRefuse::TooHot;
    }
    if (cash + 1.0e-4f < cfg.flagDrop) {
        m_phase = TaxiPhase::Refused;
        m_refuse = TaxiRefuse::Broke;
        refreshPrompt();
        return TaxiRefuse::Broke;
    }

    if (dest >= 0 && dest < m_nStop && destUsable(dest, player))
        m_dest = dest;
    else
        pickAutoDest(player);

    if (m_dest < 0 || !destUsable(m_dest, player)) {
        m_phase = TaxiPhase::Refused;
        m_refuse = TaxiRefuse::NoDest;
        m_dest = -1;
        refreshPrompt();
        return TaxiRefuse::NoDest;
    }

    const int pick = pickCab(player, cabs, n, cfg.hailRadius);
    if (pick < 0) {
        m_phase = TaxiPhase::Refused;
        m_refuse = TaxiRefuse::NoCab;
        refreshPrompt();
        return TaxiRefuse::NoCab;
    }

    m_phase = TaxiPhase::Hailing;
    m_refuse = TaxiRefuse::None;
    m_cab = cabs[pick].id >= 0 ? cabs[pick].id : pick;
    m_hailAt = player;
    m_cabPos = cabs[pick].pos;
    m_haveCabPos = true;
    m_meter = 0.0f;
    m_travelled = 0.0f;
    m_waitT = 0.0f;
    m_moveT = 0.0f;
    m_nWp = 0;
    m_atWp = 0;
    refreshPrompt();
    return TaxiRefuse::None;
}

bool Taxi::cycleDest(int dir, const Vec3& from) {
    if (m_nStop <= 0) return false;
    if (m_phase != TaxiPhase::Hailing && m_phase != TaxiPhase::Boarding &&
        m_phase != TaxiPhase::Riding)
        return false;
    const int step = dir < 0 ? -1 : 1;
    int i = m_dest < 0 ? 0 : m_dest;
    for (int n = 0; n < m_nStop; ++n) {
        i = (i + step) % m_nStop;
        if (i < 0) i += m_nStop;
        if (destUsable(i, from)) {
            m_dest = i;
            refreshPrompt();
            return true;
        }
    }
    return false;
}

bool Taxi::board(const Vec3& player) {
    if (m_phase != TaxiPhase::Boarding) return false;
    if (lengthXZ(player - m_cabPos) > cfg.boardRadius) return false;
    m_phase = TaxiPhase::Riding;
    m_travelled = 0.0f;
    m_waitT = 0.0f;
    m_moveT = 0.0f;
    refreshMeter();
    refreshPrompt();
    return true;
}

void Taxi::cancel() {
    if (m_phase != TaxiPhase::Hailing && m_phase != TaxiPhase::Boarding) return;
    m_phase = TaxiPhase::Idle;
    m_refuse = TaxiRefuse::None;
    m_cab = -1;
    m_haveCabPos = false;
    m_nWp = 0;
    refreshPrompt();
}

bool Taxi::skip(float& cash, Vec3& outPos) {
    if (m_phase != TaxiPhase::Riding && m_phase != TaxiPhase::Boarding)
        return false;
    const float cost = skipFare();
    if (cash + 1.0e-4f < cost) return false;
    cash -= cost;
    outPos = destPos();
    closeFare(cost);
    return true;
}

bool Taxi::pay(float& cash) {
    if (m_phase != TaxiPhase::Arrived) return false;
    if (cash + 1.0e-4f < m_meter) return false;
    cash -= m_meter;
    closeFare(m_meter);
    return true;
}

void Taxi::setWaypoints(const Vec3* pts, int n) {
    m_nWp = 0;
    m_atWp = 0;
    if (!pts || n <= 0) return;
    if (n > kMaxWp) n = kMaxWp;
    for (int i = 0; i < n; ++i) m_wp[i] = pts[i];
    m_nWp = n;
}

void Taxi::update(float dt, const Vec3& cabPos, bool moving) {
    if (dt < 0.0f) dt = 0.0f;

    if (m_haveCabPos && m_phase == TaxiPhase::Riding) {
        m_travelled += lengthXZ(cabPos - m_cabPos);
        if (moving) m_moveT += dt;
        else        m_waitT += dt;
        refreshMeter();
    }

    m_cabPos = cabPos;
    m_haveCabPos = true;

    if (m_phase == TaxiPhase::Hailing) {
        if (lengthXZ(cabPos - m_hailAt) <= cfg.stopRadius)
            m_phase = TaxiPhase::Boarding;
    } else if (m_phase == TaxiPhase::Riding) {
        if (m_nWp > 0 && m_atWp < m_nWp) {
            if (lengthXZ(cabPos - m_wp[m_atWp]) <= 3.0f)
                ++m_atWp;
        }
        const TaxiStop* s = stop(m_dest);
        const float rad = s ? s->radius : cfg.stopRadius;
        if (lengthXZ(cabPos - destPos()) <= rad)
            m_phase = TaxiPhase::Arrived;
    }

    refreshPrompt();
}

void Taxi::drive(float dt, Vec3& cabPos, float& yaw) {
    if (dt <= 0.0f) {
        update(0.0f, cabPos, false);
        return;
    }
    const Vec3 target = currentAim();
    Vec3 delta = target - cabPos;
    delta.y = 0.0f;
    const float dist = lengthXZ(delta);
    const float spd = desiredSpeed();
    if (spd <= 0.02f || dist < 0.04f) {
        update(dt, cabPos, false);
        return;
    }
    const Vec3 dir = delta * (1.0f / dist);
    const float step = std::min(spd * dt, dist);
    cabPos += dir * step;
    yaw = std::atan2(dir.x, dir.z);
    update(dt, cabPos, step > 0.01f);
}

} // namespace pm
