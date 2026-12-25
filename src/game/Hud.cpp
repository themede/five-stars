#include "Hud.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace pm {

void Hud::reset() {
    m_lay = HudLayout();
    m_in = HudFeed();
    m_hit = 0.0f;
    m_hitHead = false;
    m_prompt = 0.0f;
    m_flash = 0.0f;
    m_healthPrev = 100.0f;
    m_starsPrev = 0;
    m_starFlash = 0.0f;
}

float Hud::spreadPixels(float spreadRad, float fovY, float screenH) {
    const float half = std::tan(std::max(fovY, 0.05f) * 0.5f);
    return std::tan(std::max(spreadRad, 0.0f)) / half * (screenH * 0.5f);
}

float Hud::needleAngle(float t01) {
    const float sweep = 240.0f * DEG2RAD;
    return -0.5f * sweep + saturate(t01) * sweep;
}

void Hud::format() {
    HudLayout& L = m_lay;
    if (m_in.reloading)
        std::swprintf(L.ammo, 48, L"RELOAD");
    else if (m_in.empty)
        std::swprintf(L.ammo, 48, L"--  0 | %d", m_in.reserve);
    else
        std::swprintf(L.ammo, 48, L"%d | %d", m_in.ammo, m_in.reserve);

    if (m_in.boarding)
        std::swprintf(L.promptText, 48, L"");
    else
        std::swprintf(L.promptText, 48, L"F  get in");

    const int spd = (int)std::lround(m_in.speedKmh);
    std::swprintf(L.speedo, 48, L"%d", spd);
    if (m_in.gear < 0)
        std::swprintf(L.gear, 8, L"R");
    else if (m_in.gear == 0)
        std::swprintf(L.gear, 8, L"N");
    else
        std::swprintf(L.gear, 8, L"%d", m_in.gear);
    std::swprintf(L.rpm, 24, L"%.0f", std::max(m_in.rpm, 0.0f));

    std::swprintf(L.health, 24, L"%d", (int)std::lround(m_in.health));
    if (L.showAir)
        std::swprintf(L.air,40,L"AIR %.0f%%    %.1f m",100.f*L.air01,std::max(0.f,m_in.diveDepth));
    else L.air[0]=0;

    if (m_in.wantedBusted)
        std::swprintf(L.wanted, 40, L"BUSTED");
    else if (m_in.wantedWasted)
        std::swprintf(L.wanted, 40, L"WASTED");
    else if (m_in.wantedSeen)
        std::swprintf(L.wanted, 40, L"WANTED");
    else if (m_in.wantedStars > 0 && m_in.wantedLose > 0.12f)
        std::swprintf(L.wanted, 40, L"LOSING THEM");
    else if (m_in.wantedSearching)
        std::swprintf(L.wanted, 40, L"SEARCHING");
    else if (m_in.wantedStars > 0)
        std::swprintf(L.wanted, 40, L"WANTED");
    else
        L.wanted[0] = 0;

    L.place[0] = 0;
    if (m_in.placeName && m_in.placeName[0]) {
        int i = 0;
        for (; m_in.placeName[i] && i < 47; ++i)
            L.place[i] = (wchar_t)(unsigned char)m_in.placeName[i];
        L.place[i] = 0;
    }

    L.online[0] = 0;
    if (m_in.onlineLive) {
        std::swprintf(L.online, 56, L"ONLINE %d%s",
                      m_in.onlinePeers > 0 ? m_in.onlinePeers : 1,
                      m_in.onlineHost ? L"  HOST" : L"");
    } else if (m_in.onlineStatus && m_in.onlineStatus[0] &&
               std::strcmp(m_in.onlineStatus, "offline") != 0) {
        int i = 0;
        for (; m_in.onlineStatus[i] && i < 55; ++i)
            L.online[i] = (wchar_t)(unsigned char)m_in.onlineStatus[i];
        L.online[i] = 0;
    }
}

void Hud::update(const HudFeed& in) {
    m_in = in;
    const float dt = clampf(in.dt, 1.0f / 480.0f, 1.0f / 15.0f);

    if (in.shotHits > 0) {
        m_hit = 1.0f;
        m_hitHead = in.shotHead;
    } else {
        m_hit = std::max(0.0f, m_hit - dt / 0.16f);
    }

    if (in.health < m_healthPrev - 0.4f)
        m_flash = 1.0f;
    m_flash = std::max(0.0f, m_flash - dt / 0.28f);
    m_healthPrev = in.health;

    const float wantPrompt = (in.nearDoor && !in.driving && !in.boarding && !in.swimming) ? 1.0f : 0.0f;
    m_prompt = damp(m_prompt, wantPrompt, 14.0f, dt);

    HudLayout& L = m_lay;
    L.cx = in.screenW * 0.5f;
    L.cy = in.screenH * 0.5f;
    L.crosshairPx = std::max(spreadPixels(in.spreadRad, in.fovY, (float)in.screenH), 3.0f);
    L.tickLen = lerpf(10.0f, 6.0f, in.ads);
    L.hitmark = m_hit;
    L.hitHead = m_hitHead;
    L.prompt = m_prompt;
    L.flash = m_flash;
    L.health01 = saturate(in.health * 0.01f);
    L.speedo01 = saturate(in.speedKmh / kSpeedoMaxKmh);
    L.rpm01 = saturate(in.rpm / std::max(in.rpmMax, 1.0f));
    L.speedNeedle = needleAngle(L.speedo01);
    L.rpmNeedle = needleAngle(L.rpm01);
    const float s = std::max(1.0f, (float)in.screenH / 720.0f);
    L.speedoR = 56.0f * s;
    L.speedoCx = (float)in.screenW * 0.5f;
    L.speedoCy = (float)in.screenH - 18.0f * s - 14.0f * s;
    L.absOn = in.absLit;
    L.tcsOn = in.tcsLit;
    L.escOn = in.escLit;
    L.air01=saturate(in.breath);
    L.showAir=in.swimming && !in.driving && !in.boarding;
    L.showAmmo = in.armed && !in.driving && !in.swimming;
    L.showCrosshair = L.showAmmo && !in.hideReticle && !in.boarding && !in.reloading;
    L.showSpeedo = in.driving;
    L.showHealth = true;

    if (in.wantedStars > m_starsPrev) m_starFlash = 1.0f;
    m_starFlash = std::max(0.0f, m_starFlash - dt / 0.45f);
    m_starsPrev = in.wantedStars;
    L.showWanted = in.wantedStars > 0 || in.wantedBusted || in.wantedWasted;
    L.stars = in.wantedStars;
    L.lose01 = saturate(in.wantedLose);
    L.wantedSeen = in.wantedSeen;
    L.wantedBusted = in.wantedBusted;
    L.wantedWasted = in.wantedWasted;
    L.starFlash = m_starFlash;
    format();
}

} // namespace pm
