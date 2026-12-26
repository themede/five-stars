#include "StreetEvent.h"
#include "../world/LandHeight.h"
#include <cstdio>
#include <cstring>

namespace pm {

const char* streetBeatName(StreetBeat k) {
    switch (k) {
        case StreetBeat::Mugging: return "mugging";
        case StreetBeat::Crash:   return "crash";
        case StreetBeat::Race:    return "race";
        case StreetBeat::Brawl:   return "brawl";
        default:                  return "none";
    }
}

void StreetDirector::reset(uint32_t seed) {
    m_scene = StreetScene();
    m_cool = cfg.firstWait;
    m_hours = 15.0f;
    m_stars = 0;
    m_pending = 0;
    m_rng = seed ? seed : 0x57EE7u;
    m_prompt[0] = 0;
}

void StreetDirector::setClock(float hours24) {
    float h = hours24;
    h -= std::floor(h / 24.0f) * 24.0f;
    if (h < 0.0f) h += 24.0f;
    m_hours = h;
}

uint32_t StreetDirector::rnd() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return m_rng;
}

float StreetDirector::rnd01() {
    return (float)(rnd() >> 8) * (1.0f / 16777216.0f);
}

float StreetDirector::lifeOf(StreetBeat k) const {
    switch (k) {
        case StreetBeat::Mugging: return cfg.lifeMug;
        case StreetBeat::Crash:   return cfg.lifeCrash;
        case StreetBeat::Race:    return cfg.lifeRace;
        case StreetBeat::Brawl:   return cfg.lifeBrawl;
        default:                  return 12.0f;
    }
}

int StreetDirector::payOf(StreetBeat k) const {
    switch (k) {
        case StreetBeat::Mugging: return 80;
        case StreetBeat::Crash:   return 40;
        case StreetBeat::Race:    return 120;
        case StreetBeat::Brawl:   return 60;
        default:                  return 0;
    }
}

StreetBeat StreetDirector::pick(int stars) {
    // Night is 21..5. Heat kills the petty stuff.
    const bool night = (m_hours >= 21.0f || m_hours < 5.0f);
    int wMug   = (stars >= 3) ? 0 : (night ? 3 : 4);
    int wCrash = night ? 4 : 2;
    int wRace  = (stars >= 4) ? 0 : (night ? 1 : 3);
    int wBrawl = night ? 4 : 2;
    const int sum = wMug + wCrash + wRace + wBrawl;
    if (sum <= 0) return StreetBeat::Crash;
    int roll = (int)(rnd() % (uint32_t)sum);
    if ((roll -= wMug) < 0)   return StreetBeat::Mugging;
    if ((roll -= wCrash) < 0) return StreetBeat::Crash;
    if ((roll -= wRace) < 0)  return StreetBeat::Race;
    return StreetBeat::Brawl;
}

void StreetDirector::begin(StreetBeat k, const Vec3& player) {
    const float ang = rnd01() * TWO_PI;
    const float dist = lerpf(cfg.spawnMin, cfg.spawnMax, rnd01());
    const Vec3 at(player.x + std::sin(ang) * dist,
                  0.0f,
                  player.z + std::cos(ang) * dist);
    const float spread = 2.4f + rnd01() * 2.2f;
    const float side = ang + HALF_PI;

    m_scene.kind = k;
    m_scene.a = at;
    m_scene.b = at + Vec3(std::sin(side) * spread, 0.0f, std::cos(side) * spread);
    stand();
    m_scene.age = 0.0f;
    m_scene.life = lifeOf(k);
    m_scene.reward = payOf(k);
    m_scene.witnessed = false;
    m_scene.resolved = false;
    refreshPrompt();
}

// Both on the ground under them, wherever the player is.
void StreetDirector::stand() {
    for (Vec3* p : { &m_scene.a, &m_scene.b }) p->y = Land::streetAt(p->x, p->z);
}

void StreetDirector::clear() {
    m_scene = StreetScene();
    m_cool = cfg.cooldown;
    m_prompt[0] = 0;
}

void StreetDirector::refreshPrompt() {
    if (m_scene.kind == StreetBeat::None) {
        m_prompt[0] = 0;
        return;
    }
    if (m_scene.resolved)
        std::snprintf(m_prompt, sizeof(m_prompt), "%s - paid $%d",
                      streetBeatName(m_scene.kind), m_scene.reward);
    else if (m_scene.witnessed)
        std::snprintf(m_prompt, sizeof(m_prompt), "%s - step in",
                      streetBeatName(m_scene.kind));
    else
        std::snprintf(m_prompt, sizeof(m_prompt), "%s nearby",
                      streetBeatName(m_scene.kind));
}

void StreetDirector::update(float dt, const Vec3& player, int stars) {
    if (dt < 0.0f) dt = 0.0f;
    m_stars = std::max(0, stars);

    if (m_scene.kind != StreetBeat::None) {
        m_scene.age += dt;
        if (!m_scene.witnessed)
            notice(player);
        if (m_scene.age >= m_scene.life) {
            // Resolved scenes have already paid; ignored ones just die.
            clear();
        }
        return;
    }

    m_cool -= dt;
    if (m_cool > 0.0f) return;
    begin(pick(m_stars), player);
}

bool StreetDirector::notice(const Vec3& player) {
    if (m_scene.kind == StreetBeat::None || m_scene.witnessed) return false;
    const float da = lengthXZ(player - m_scene.a);
    const float db = lengthXZ(player - m_scene.b);
    if (std::min(da, db) > cfg.noticeR) return false;
    m_scene.witnessed = true;
    refreshPrompt();
    return true;
}

bool StreetDirector::intervene() {
    if (m_scene.kind == StreetBeat::None || m_scene.resolved) return false;
    if (!m_scene.witnessed) return false;
    m_scene.resolved = true;
    m_pending += m_scene.reward;
    refreshPrompt();
    return true;
}

int StreetDirector::consumeReward() {
    const int n = m_pending;
    m_pending = 0;
    return n;
}

bool StreetDirector::force(StreetBeat k, const Vec3& at) {
    if (k == StreetBeat::None) return false;
    if (m_scene.kind != StreetBeat::None) return false;
    m_scene.kind = k;
    m_scene.a = Vec3(at.x, 0.0f, at.z);
    m_scene.b = m_scene.a + Vec3(2.6f, 0.0f, 0.4f);
    stand();
    m_scene.age = 0.0f;
    m_scene.life = lifeOf(k);
    m_scene.reward = payOf(k);
    m_scene.witnessed = false;
    m_scene.resolved = false;
    m_cool = 0.0f;
    refreshPrompt();
    return true;
}

} // namespace pm
