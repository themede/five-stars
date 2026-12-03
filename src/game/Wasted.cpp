#include "Wasted.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>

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

} // namespace

const char* wastedPhaseName(WastedPhase p) {
    switch (p) {
        case WastedPhase::Alive:   return "alive";
        case WastedPhase::Banner:  return "banner";
        case WastedPhase::Warp:    return "warp";
        case WastedPhase::Recover: return "recover";
        default:                   return "?";
    }
}

int hospitalBill(int cash, const WastedConfig& cfg) {
    if (cash <= 0) return 0;
    const int frac = (int)std::lround((float)cash * saturate(cfg.billFrac));
    const int want = std::max(cfg.minBill, frac);
    return want > cash ? cash : want;
}

int treatCost(float health) {
    const float hp = clampf(health, 0.0f, 100.0f);
    const float miss = 1.0f - hp * 0.01f;
    if (miss <= 0.004f) return 0;
    const int c = (int)std::lround(miss * 80.0f);
    return c < 10 ? 10 : c;
}

void Wasted::init(const Vec3& hospital, float yaw, int cash) {
    cfg = WastedConfig();
    m_hospital = Vec3(hospital.x, 0.0f, hospital.z);
    m_hospitalYaw = wrapPi(yaw);
    reset();
    m_cash = (cash >= 0) ? cash : cfg.startCash;
}

void Wasted::reset() {
    m_phase = WastedPhase::Alive;
    m_t = 0.0f;
    m_fade = 0.0f;
    m_pendingBill = 0;
    m_billed = false;
    m_eject = false;
    m_ready = WastedWarp();
    m_prompt[0] = 0;
}

void Wasted::setHospital(const Vec3& p, float yaw) {
    m_hospital = Vec3(p.x, 0.0f, p.z);
    m_hospitalYaw = wrapPi(yaw);
}

void Wasted::setCash(int n) {
    m_cash = n < 0 ? 0 : n;
}

void Wasted::give(int n) {
    if (n > 0) m_cash += n;
}

bool Wasted::pay(int n) {
    if (n <= 0) return true;
    if (m_cash < n) return false;
    m_cash -= n;
    return true;
}

bool Wasted::nearPad(const Vec3& p) const {
    return lengthXZ(p - m_hospital) <= cfg.padRadius;
}

void Wasted::beginCut() {
    m_phase = WastedPhase::Banner;
    m_t = 0.0f;
    m_fade = 0.0f;
    m_billed = false;
    m_eject = m_driving;
    m_pendingBill = hospitalBill(m_cash, cfg);
    m_prompt[0] = 0;
    fillWarp();
}

void Wasted::fillWarp() {
    m_ready.pos = m_hospital;
    m_ready.yaw = m_hospitalYaw;
    m_ready.bill = m_pendingBill;
    m_ready.eject = m_eject;
}

void Wasted::charge(int bill) {
    if (m_billed) return;
    if (bill > 0) {
        m_cash = std::max(0, m_cash - bill);
        m_lastBill = bill;
        m_billFlash = 1.80f;
    } else {
        m_lastBill = 0;
    }
    m_billed = true;
}

void Wasted::refreshPrompt(float health) {
    m_prompt[0] = 0;
    if (m_phase != WastedPhase::Alive || !nearPad(m_pos)) return;
    if (health >= 99.5f) {
        copyStr(m_prompt, 40, "CITY HOSPITAL");
        return;
    }
    const int cost = treatCost(health);
    if (m_cash >= cost)
        std::snprintf(m_prompt, 40, "E  treatment $%d", cost);
    else
        std::snprintf(m_prompt, 40, "need $%d", cost);
}

void Wasted::update(float dt, float health, const Vec3& pos) {
    dt = clampf(dt, 0.0f, 0.25f);
    m_pos = Vec3(pos.x, 0.0f, pos.z);
    m_billFlash = std::max(0.0f, m_billFlash - dt);

    if (m_phase == WastedPhase::Alive && health <= 0.0f)
        beginCut();

    switch (m_phase) {
    case WastedPhase::Alive:
        m_fade = damp(m_fade, 0.0f, 10.0f, dt);
        refreshPrompt(health);
        break;

    case WastedPhase::Banner:
        m_t += dt;
        {
            const float span = std::max(0.08f, cfg.bannerHold - cfg.fadeInFrom);
            m_fade = saturate((m_t - cfg.fadeInFrom) / span);
        }
        if (m_t >= cfg.bannerHold) {
            m_phase = WastedPhase::Warp;
            m_t = 0.0f;
            m_fade = 1.0f;
            fillWarp();
        }
        break;

    case WastedPhase::Warp:
        m_fade = 1.0f;
        break;

    case WastedPhase::Recover:
        m_t += dt;
        m_fade = 1.0f - saturate(m_t / std::max(0.12f, cfg.recoverHold * 0.55f));
        if (m_t >= cfg.recoverHold) {
            m_phase = WastedPhase::Alive;
            m_t = 0.0f;
            refreshPrompt(100.0f);
        }
        break;
    }
}

bool Wasted::consumeWarp(WastedWarp& out) {
    if (m_phase != WastedPhase::Warp) return false;
    fillWarp();
    out = m_ready;
    charge(out.bill);
    m_phase = WastedPhase::Recover;
    m_t = 0.0f;
    m_fade = 1.0f;
    return true;
}

bool Wasted::treat(float& health) {
    if (m_phase != WastedPhase::Alive) return false;
    if (!nearPad(m_pos)) return false;
    if (health >= 99.5f) return false;
    const int cost = treatCost(health);
    if (!pay(cost)) return false;
    health = 100.0f;
    m_lastBill = cost;
    m_billFlash = 1.20f;
    refreshPrompt(health);
    return true;
}

} // namespace pm
