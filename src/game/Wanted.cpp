#include "Wanted.h"
#include <cmath>
#include <algorithm>

namespace pm {

float crimeHeat(Crime c) {
    switch (c) {
    case Crime::Discharge: return 0.24f;
    case Crime::Assault:   return 0.38f;
    case Crime::Murder:    return 0.85f;
    case Crime::Property:  return 0.42f;
    case Crime::Reckless:  return 0.30f;
    case Crime::CopHit:    return 1.40f;
    case Crime::CopKill:   return 2.20f;
    default:               return 0.20f;
    }
}

const char* crimeName(Crime c) {
    switch (c) {
    case Crime::Discharge: return "discharge";
    case Crime::Assault:   return "assault";
    case Crime::Murder:    return "murder";
    case Crime::Property:  return "property";
    case Crime::Reckless:  return "reckless";
    case Crime::CopHit:    return "cop-hit";
    case Crime::CopKill:   return "cop-kill";
    default:               return "crime";
    }
}

void Wanted::reset() {
    m_heat = 0.0f;
    m_stars = 0;
    m_lastCrime = Crime::Discharge;
    m_lastKnown = Vec3();
    m_since = 1.0e9f;
    m_hideAge = 0.0f;
    m_havePlayer = false;
    m_seen = false;
    m_searching = false;
    m_linger = 0.0f;
    m_end = WantedEnd::None;
    m_endAge = 0.0f;
    m_nCops = 0;
    m_rng = 0xC005u;
}

void Wanted::setWalls(const HearWall* walls, int count) {
    m_walls = walls;
    m_nWalls = count;
}

void Wanted::setStations(const Vec3& hospital, const Vec3& precinct) {
    m_hospital = hospital;
    m_precinct = precinct;
}

int Wanted::report(Crime c, const Vec3& where, const Witness* ears, int n,
                   float severity) {
    severity = saturate(severity);
    int heard = 0;
    if (ears && n > 0) {
        for (int i = 0; i < n; ++i) {
            const float open = hearOcclusion(where, ears[i].pos, m_walls, m_nWalls);
            const float d = length(ears[i].pos - where);
            const float reach = cfg.hearRange;
            const float loud = open * saturate(1.0f - d / std::max(reach, 1.0f));
            if (loud >= cfg.hearThresh) ++heard;
        }
    }

    const float base = crimeHeat(c) * severity;
    const float add = (heard <= 0)
        ? base * cfg.unheard
        : base * (0.70f + 0.14f * (float)heard);
    m_heat = std::min(m_heat + add, 5.0f);
    m_lastCrime = c;
    m_lastKnown = where;
    m_since = 0.0f;
    refreshStars();
    return heard;
}

void Wanted::spotted(const Vec3& p) {
    m_lastKnown = p;
    m_since = 0.0f;
}

void Wanted::setPursuit(const Vec3& player, const Vec3& vel, float yaw, bool driving) {
    m_player = player;
    m_playerVel = vel;
    m_playerYaw = yaw;
    m_driving = driving;
    m_havePlayer = true;
}

bool Wanted::inSearch(const Vec3& p) const {
    if (m_stars <= 0 && m_heat < 0.08f) return false;
    return lengthXZ(p - m_lastKnown) <= searchRadius();
}

float Wanted::searchRadius() const {
    const int s = std::max(m_stars, 1);
    return cfg.searchBase + cfg.searchStar * (float)s;
}

float Wanted::loseProgress() const {
    if (m_stars <= 0) return 0.0f;
    // How far the hide clock has run toward the next star dropping, as a
    // 0..1 the HUD can draw. Heat itself is the truth; this is the bar.
    return saturate(m_hideAge / 8.0f);
}

void Wanted::beginBust() {
    if (m_end == WantedEnd::Busted) return;
    m_end = WantedEnd::Busted;
    m_endAge = 0.0f;
}

void Wanted::finishEnding() {
    if (m_end == WantedEnd::Busted) {
        m_heat = 0.0f;
        m_stars = 0;
        m_nCops = 0;
        m_seen = false;
        m_searching = false;
        m_hideAge = 0.0f;
        m_since = 1.0e9f;
    }
    m_end = WantedEnd::None;
    m_endAge = 0.0f;
}

void Wanted::clearCops() { m_nCops = 0; }

void Wanted::placeCop(const Vec3& pos, float yaw) {
    if (m_nCops >= kMaxCops) return;
    Cop c;
    c.pos = pos;
    c.yaw = yaw;
    c.state = CopState::Chase;
    m_cops[m_nCops++] = c;
}

void Wanted::refreshStars() {
    static const float up[] = { 0.25f, 1.15f, 2.15f, 3.20f, 4.25f };
    static const float dn[] = { 0.10f, 0.80f, 1.80f, 2.80f, 3.80f };
    while (m_stars < 5 && m_heat >= up[m_stars]) ++m_stars;
    while (m_stars > 0 && m_heat < dn[m_stars - 1]) --m_stars;
}

float Wanted::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0x00FFFFFFu) * (1.0f / 16777216.0f);
}

int Wanted::quota(int s) const {
    static const int k[] = { 0, 2, 3, 4, 5, 6 };
    if (s < 0) return 0;
    if (s > 5) return k[5];
    return k[s];
}

float Wanted::sightRange(int s) const {
    static const float k[] = { 0, 28.0f, 36.0f, 44.0f, 54.0f, 64.0f };
    if (s < 0) return 0.0f;
    if (s > 5) return k[5];
    return k[s];
}

float Wanted::copSpeed(int s, CopState st) const {
    float base = 4.1f + 0.55f * (float)std::max(s, 1);
    if (st == CopState::Chase || st == CopState::Arrest) base += 1.35f;
    if (st == CopState::Search) base *= 0.72f;
    return base;
}

bool Wanted::copSees(const Cop& c, const Vec3& target) const {
    const int s = std::max(m_stars, 1);
    const float d = lengthXZ(target - c.pos);
    if (d > sightRange(s)) return false;
    const Vec3 eyeA = c.pos + Vec3(0, 1.62f, 0);
    const Vec3 eyeB = target + Vec3(0, 1.55f, 0);
    if (hearOcclusion(eyeA, eyeB, m_walls, m_nWalls) < 0.32f) return false;
    if (d < 6.2f) return true;
    const Vec3 fwd(std::sin(c.yaw), 0.0f, std::cos(c.yaw));
    const Vec3 dir = normalizeSafe(Vec3(target.x - c.pos.x, 0.0f, target.z - c.pos.z),
                                   fwd);
    return dot(fwd, dir) >= cfg.sightCos;
}

bool Wanted::blocked(const Vec3& p) const {
    if (!m_walls) return false;
    for (int i = 0; i < m_nWalls; ++i) {
        const HearWall& w = m_walls[i];
        if (w.half.y < 0.80f) continue;
        if (std::fabs(p.x - w.center.x) < w.half.x + 0.38f &&
            std::fabs(p.z - w.center.z) < w.half.z + 0.38f)
            return true;
    }
    return false;
}

void Wanted::spawnOne() {
    if (m_nCops >= kMaxCops || !m_havePlayer) return;
    Vec3 at = m_player;
    bool ok = false;
    for (int t = 0; t < 10 && !ok; ++t) {
        const float ang = rnd01() * TWO_PI;
        const float dist = lerpf(cfg.spawnMin, cfg.spawnMax, rnd01());
        at = m_player + Vec3(std::sin(ang) * dist, 0.0f, std::cos(ang) * dist);
        at.y = m_player.y;
        if (blocked(at)) continue;
        if (lengthXZ(at - m_player) < cfg.spawnMin * 0.85f) continue;
        ok = true;
    }
    Cop c;
    c.pos = at;
    c.yaw = std::atan2(m_player.x - at.x, m_player.z - at.z);
    c.state = CopState::Arrive;
    m_cops[m_nCops++] = c;
}

void Wanted::syncCops(float dt) {
    const int need = quota(m_stars);
    if (m_stars <= 0) {
        m_linger += dt;
        if (m_linger >= cfg.linger) m_nCops = 0;
        return;
    }
    m_linger = 0.0f;
    while (m_nCops < need && m_nCops < kMaxCops)
        spawnOne();
    while (m_nCops > need) {
        int farI = -1;
        float farD = -1.0f;
        for (int i = 0; i < m_nCops; ++i) {
            if (m_cops[i].seeing) continue;
            const float d = lengthXZ(m_cops[i].pos - m_player);
            if (d > farD) { farD = d; farI = i; }
        }
        if (farI < 0) break;
        m_cops[farI] = m_cops[m_nCops - 1];
        --m_nCops;
    }
    for (int i = 0; i < m_nCops; ++i) {
        if (lengthXZ(m_cops[i].pos - m_player) < cfg.streamR) continue;
        const float ang = rnd01() * TWO_PI;
        const float dist = lerpf(cfg.spawnMin, cfg.spawnMax, rnd01());
        Vec3 at = m_player + Vec3(std::sin(ang) * dist, 0.0f, std::cos(ang) * dist);
        at.y = m_player.y;
        if (!blocked(at)) m_cops[i].pos = at;
    }
}

void Wanted::stepCop(Cop& c, const Vec3& dest, float speed, float dt) {
    Vec3 d(dest.x - c.pos.x, 0.0f, dest.z - c.pos.z);
    const float dist = lengthXZ(d);
    if (dist < 0.28f) {
        c.vel = Vec3();
        return;
    }
    const Vec3 dir = d * (1.0f / dist);
    const Vec3 next = c.pos + dir * speed * dt;
    if (blocked(next)) {
        const Vec3 left(-dir.z, 0.0f, dir.x);
        const Vec3 a = c.pos + left * speed * dt;
        const Vec3 b = c.pos - left * speed * dt;
        if (!blocked(a)) c.pos = a;
        else if (!blocked(b)) c.pos = b;
        c.vel = Vec3();
        return;
    }
    c.pos = next;
    c.pos.y = dest.y;
    c.vel = dir * speed;
    c.yaw = std::atan2(dir.x, dir.z);
}

void Wanted::thinkCop(int i, float dt) {
    Cop& c = m_cops[i];
    c.age += dt;
    c.seeing = m_havePlayer && copSees(c, m_player);
    const int s = std::max(m_stars, 1);
    const Vec3 known = m_lastKnown;

    if (c.seeing) {
        c.state = (lengthXZ(m_player - c.pos) <= cfg.arrestR + 0.35f)
                ? CopState::Arrest : CopState::Chase;
        stepCop(c, m_player, copSpeed(s, c.state), dt);
        return;
    }

    const float toKnown = lengthXZ(known - c.pos);
    if (c.state == CopState::Arrive || c.state == CopState::Chase) {
        if (toKnown < 2.4f) {
            c.state = CopState::Search;
            c.searchT = rnd01() * TWO_PI;
        } else {
            stepCop(c, known, copSpeed(s, CopState::Chase), dt);
        }
        return;
    }

    c.searchT += dt * 0.85f;
    const float ring = 7.0f + 1.4f * (float)s;
    const Vec3 dest = known + Vec3(std::sin(c.searchT) * ring, 0.0f,
                                   std::cos(c.searchT) * ring);
    stepCop(c, dest, copSpeed(s, CopState::Search), dt);
}

void Wanted::update(float dt, bool hidden) {
    dt = clampf(dt, 1.0f / 480.0f, 0.10f);

    if (m_end != WantedEnd::None) {
        m_endAge += dt;
        m_seen = false;
        m_havePlayer = false;
        return;
    }

    m_since += dt;
    if (m_since >= cfg.hold && m_heat > 0.0f) {
        const float rate = cfg.cool * (hidden ? cfg.hideMul : 1.0f);
        m_heat = std::max(0.0f, m_heat - rate * dt);
        refreshStars();
    }

    if (hidden && !m_seen && m_stars > 0) m_hideAge += dt;
    else m_hideAge = 0.0f;

    m_seen = false;
    m_searching = false;

    if (m_havePlayer && cfg.autoSpawn)
        syncCops(dt);

    if (m_havePlayer && m_nCops > 0 && m_stars > 0) {
        bool anySee = false;
        for (int i = 0; i < m_nCops; ++i) {
            thinkCop(i, dt);
            if (m_cops[i].seeing) anySee = true;
            if (m_cops[i].state == CopState::Search) m_searching = true;
        }
        m_seen = anySee;
        if (anySee) {
            m_searching = false;
            spotted(m_player);
            m_hideAge = 0.0f;
            const float spd = lengthXZ(m_playerVel);
            if (spd <= cfg.arrestMaxSpeed) {
                for (int i = 0; i < m_nCops; ++i) {
                    if (!m_cops[i].seeing) continue;
                    if (lengthXZ(m_cops[i].pos - m_player) <= cfg.arrestR) {
                        beginBust();
                        m_havePlayer = false;
                        return;
                    }
                }
            }
        }
    }

    m_havePlayer = false;   // must be refreshed every frame
}

} // namespace pm
