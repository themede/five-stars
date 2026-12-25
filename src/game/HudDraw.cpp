#include "Hud.h"
#include "../core/KeyMap.h"
#include "../render/DevUI.h"
#include <cmath>
#include <cstdio>
#include <cwchar>

namespace pm {

static void asciiToWide(const char* src, wchar_t* dst, int dstN) {
    if (!dst || dstN <= 0) return;
    int i = 0;
    if (src) {
        for (; src[i] && i < dstN - 1; ++i)
            dst[i] = (wchar_t)(unsigned char)src[i];
    }
    dst[i] = 0;
}

void Hud::paint(DevUI& ui) const {
    const HudLayout& L = m_lay;
    const float s = std::max(ui.scale(), 0.75f);
    const UiColor white(1.0f, 1.0f, 1.0f, 0.92f);
    const UiColor dim(0.85f, 0.88f, 0.92f, 0.78f);
    const UiColor warn(0.95f, 0.42f, 0.28f, 0.95f);
    const UiColor headC(1.00f, 0.82f, 0.28f, 0.95f);
    const UiColor bar(0.18f, 0.72f, 0.38f, 0.90f);
    const UiColor barLo(0.90f, 0.22f, 0.18f, 0.90f);
    const UiColor slot(0.05f, 0.06f, 0.07f, 0.55f);

    if (L.flash > 0.01f) {
        const float a = L.flash * 0.22f;
        ui.fillRect(0, 0, (float)m_in.screenW, (float)m_in.screenH,
                    UiColor(0.55f, 0.04f, 0.03f, a));
    }

    if (L.showCrosshair) {
        const float g = L.crosshairPx;
        const float t = L.tickLen * s;
        const float th = 1.6f * s;
        const UiColor c = m_in.empty ? warn : white;
        ui.fillRect(L.cx - g - t, L.cy - th * 0.5f, t, th, c);
        ui.fillRect(L.cx + g,     L.cy - th * 0.5f, t, th, c);
        ui.fillRect(L.cx - th * 0.5f, L.cy - g - t, th, t, c);
        ui.fillRect(L.cx - th * 0.5f, L.cy + g,     th, t, c);
        ui.fillRect(L.cx - 1.0f * s, L.cy - 1.0f * s, 2.0f * s, 2.0f * s, c);
    }

    if (L.hitmark > 0.01f) {
        const float a = L.hitmark;
        const UiColor c = L.hitHead ? UiColor(headC.r, headC.g, headC.b, a)
                                    : UiColor(white.r, white.g, white.b, a);
        const float r = 7.0f * s;
        ui.line2(L.cx - r, L.cy - r, L.cx - r * 0.25f, L.cy - r * 0.25f, c, 1.8f * s);
        ui.line2(L.cx + r, L.cy - r, L.cx + r * 0.25f, L.cy - r * 0.25f, c, 1.8f * s);
        ui.line2(L.cx - r, L.cy + r, L.cx - r * 0.25f, L.cy + r * 0.25f, c, 1.8f * s);
        ui.line2(L.cx + r, L.cy + r, L.cx + r * 0.25f, L.cy + r * 0.25f, c, 1.8f * s);
    }

    // One grid for everything at the edges: where you are at the top left, what
    // is around you and how you are at the bottom left, the machine in your hands
    // at the bottom right, money at the top right, what to do next in the middle.
    const float pad = 18.0f * s;
    const float line = ui.lineHeight();
    const float barH = 7.0f * s;
    const float barW = m_in.mapSide > 0.0f ? m_in.mapSide : 200.0f * s;
    const UiColor plate(0.035f, 0.045f, 0.060f, 0.62f);
    const UiColor accent(0.96f, 0.68f, 0.26f, 0.95f);
    const UiColor quiet(0.66f, 0.71f, 0.78f, 0.88f);
    float y = pad;
    if (L.place[0]) {
        wchar_t under[80];
        wchar_t where[48];
        asciiToWide(m_in.district, where, 48);
        under[0] = 0;
        if (m_in.clockHours >= 0.0f) {
            const int m = (int)(m_in.clockHours * 60.0f) % 1440;
            std::swprintf(under, 80, L"%02d:%02d%ls%ls", m / 60, m % 60, where[0] ? L"   " : L"", where);
        } else std::swprintf(under, 80, L"%ls", where);
        const float w = std::max(ui.measureText(L.place), ui.measureText(under)) + 26.0f * s;
        const float h = line * (under[0] ? 2.0f : 1.0f) + 12.0f * s;
        ui.fillRect(pad, y, w, h, plate);
        ui.fillRect(pad, y, 3.0f * s, h, accent);
        ui.textAt(pad + 13.0f * s, y + 6.0f * s, L.place, white);
        if (under[0]) ui.textAt(pad + 13.0f * s, y + 6.0f * s + line, under, quiet);
        y += h + 6.0f * s;
    }
    auto row = [&](const wchar_t* text, const UiColor& c) {
        ui.fillRect(pad, y, ui.measureText(text) + 22.0f * s, line + 6.0f * s, plate);
        ui.textAt(pad + 11.0f * s, y + 3.0f * s, text, c);
        y += line + 10.0f * s;
    };
    if (L.online[0]) row(L.online, UiColor(0.45f, 0.82f, 0.95f, 0.92f));
    for (int i = 0; i < m_in.noteCount; ++i) {
        wchar_t text[110];
        asciiToWide(m_in.notes[i], text, 110);
        row(text, UiColor(0.96f, 0.86f, 0.62f, 0.95f));
    }
    if (L.showHealth) {
        const float x = pad, hy = (float)m_in.screenH - pad - barH;
        ui.fillRect(x - 2.0f * s, hy - 2.0f * s, barW + 4.0f * s, barH + 4.0f * s, plate);
        ui.fillRect(x, hy, barW, barH, slot);
        ui.fillRect(x, hy, barW * L.health01, barH, L.health01 < 0.28f ? barLo : bar);
        if (m_in.mapSide <= 0.0f) ui.textAt(x, hy - line - 4.0f * s, L.health, dim);
    }

    if (m_in.navOn) {
        // What to do next, and how much is left after it.
        wchar_t turn[96], left[48], onto[48];
        asciiToWide(m_in.turnOnto, onto, 48);
        auto metres = [](float d, wchar_t* out, int n) {
            if (d >= 1000.0f) std::swprintf(out, (size_t)n, L"%.1f km", d * 0.001f);
            else std::swprintf(out, (size_t)n, L"%.0f m", std::floor(d / 10.0f + 0.5f) * 10.0f);
        };
        wchar_t far_[24], all[24];
        metres(m_in.turnDistance, far_, 24);
        metres(m_in.navLeft, all, 24);
        if (m_in.turnSide != 0)
            std::swprintf(turn, 96, L"%ls  %ls%ls%ls", far_, m_in.turnSide < 0 ? L"turn left" : L"turn right",
                          onto[0] ? L"  -  " : L"", onto);
        else std::swprintf(turn, 96, L"Straight on to the marker");
        std::swprintf(left, 48, L"%ls to go", all);
        const float w = std::max(ui.measureText(turn), ui.measureText(left)) + 74.0f * s, h = 2.0f * line + 14.0f * s;
        const float x = L.cx - 0.5f * w, ny = pad + (L.showWanted ? 3.4f * line : 0.0f);
        ui.fillRect(x, ny, w, h, plate);
        const UiColor blue(0.36f, 0.75f, 1.0f, 1.0f);
        ui.fillRect(x, ny + h - 3.0f * s, w, 3.0f * s, blue);
        const float ax = x + 28.0f * s, ay = ny + 0.5f * h, r = 11.0f * s, t = 3.2f * s;
        if (m_in.turnSide == 0) {
            ui.line2(ax, ay + r, ax, ay - r, blue, t);
            ui.line2(ax, ay - r, ax - 0.55f * r, ay - 0.35f * r, blue, t);
            ui.line2(ax, ay - r, ax + 0.55f * r, ay - 0.35f * r, blue, t);
        } else {
            const float d = (float)m_in.turnSide;
            const float bx = ax - d * 0.5f * r, tx = ax + d * r, ty = ay - 0.3f * r;
            ui.line2(bx, ay + r, bx, ty, blue, t);
            ui.line2(bx, ty, tx, ty, blue, t);
            ui.line2(tx, ty, tx - d * 0.6f * r, ty - 0.6f * r, blue, t);
            ui.line2(tx, ty, tx - d * 0.6f * r, ty + 0.6f * r, blue, t);
        }
        ui.textAt(x + 54.0f * s, ny + 6.0f * s, turn, white);
        ui.textAt(x + 54.0f * s, ny + 6.0f * s + line, left, quiet);
    }

    if (L.showAmmo) {
        wchar_t line[80];
        wchar_t wname[32];
        asciiToWide(m_in.weaponName, wname, 32);
        wchar_t wmode[16];
        asciiToWide(m_in.modeName, wmode, 16);
        if (wname[0])
            std::swprintf(line, 80, L"%s  %s  %s", wname, wmode, L.ammo);
        else
            std::swprintf(line, 80, L"%s", L.ammo);
        ui.textRight((float)m_in.screenW - pad,
                     (float)m_in.screenH - pad - ui.lineHeight(),
                     line, m_in.empty ? warn : dim);
    }

    if (L.showSpeedo) {
        const float cx = L.speedoCx;
        const float cy = L.speedoCy;
        const float R  = L.speedoR;
        const float a0 = Hud::needleAngle(0.0f);
        const float a1 = Hud::needleAngle(1.0f);
        const UiColor arc(0.78f, 0.82f, 0.88f, 0.88f);
        const UiColor arcDim(0.40f, 0.44f, 0.50f, 0.70f);
        const UiColor redZ(0.92f, 0.28f, 0.18f, 0.90f);
        const UiColor needle(1.00f, 0.95f, 0.90f, 0.96f);
        const UiColor rpmN(0.95f, 0.55f, 0.22f, 0.92f);
        const UiColor lampOff(0.32f, 0.30f, 0.22f, 0.40f);
        const UiColor lampOn(1.00f, 0.78f, 0.18f, 0.95f);

        auto angXY = [&](float a, float r, float& x, float& y) {
            x = cx + r * std::sin(a);
            y = cy - r * std::cos(a);
        };
        auto strokeArc = [&](float r, float from, float to, const UiColor& c, float th, int n) {
            float x0, y0, x1, y1;
            angXY(from, r, x0, y0);
            for (int i = 1; i <= n; ++i) {
                const float a = from + (to - from) * ((float)i / (float)n);
                angXY(a, r, x1, y1);
                ui.line2(x0, y0, x1, y1, c, th);
                x0 = x1; y0 = y1;
            }
        };

        ui.fillRect(cx - R - 10.0f * s, cy - R - 6.0f * s,
                    (R + 10.0f * s) * 2.0f, R + 22.0f * s, plate);

        strokeArc(R, a0, a1, arc, 2.0f * s, 28);
        strokeArc(R * 0.70f, a0, a1, arcDim, 1.4f * s, 22);
        const float red0 = Hud::needleAngle(0.86f);
        strokeArc(R * 0.70f, red0, a1, redZ, 2.0f * s, 6);

        for (int k = 0; k <= 12; ++k) {
            const float t = (float)k / 12.0f;
            const float a = Hud::needleAngle(t);
            const bool major = (k % 2) == 0;
            float ix, iy, ox, oy;
            angXY(a, R * (major ? 0.84f : 0.90f), ix, iy);
            angXY(a, R, ox, oy);
            ui.line2(ix, iy, ox, oy, major ? arc : arcDim, major ? 1.8f * s : 1.2f * s);
        }

        float nx, ny;
        angXY(L.rpmNeedle, R * 0.62f, nx, ny);
        ui.line2(cx, cy, nx, ny, rpmN, 1.6f * s);
        angXY(L.speedNeedle, R * 0.92f, nx, ny);
        ui.line2(cx, cy, nx, ny, needle, 2.2f * s);
        ui.fillRect(cx - 2.2f * s, cy - 2.2f * s, 4.4f * s, 4.4f * s, needle);

        const float numY = cy - ui.lineHeight() * 0.55f;
        const float tw = ui.measureText(L.speedo);
        ui.textAt(cx - tw * 0.5f, numY, L.speedo, white);
        const float gw = ui.measureText(L.gear);
        ui.textAt(cx - gw * 0.5f, numY + ui.lineHeight() * 0.92f, L.gear, dim);

        const float lampY = cy - R - 2.0f * s - ui.lineHeight();
        const wchar_t* lamps[3] = { L"ABS", L"TCS", L"ESC" };
        const bool lit[3] = { L.absOn, L.tcsOn, L.escOn };
        float rowW = 0.0f;
        for (int i = 0; i < 3; ++i) rowW += ui.measureText(lamps[i]) + 12.0f * s;
        float lx = cx - rowW * 0.5f;
        for (int i = 0; i < 3; ++i) {
            ui.textAt(lx, lampY, lamps[i], lit[i] ? lampOn : lampOff);
            lx += ui.measureText(lamps[i]) + 12.0f * s;
        }

        if (m_in.wreck > 0.15f) {
            wchar_t dmg[24];
            std::swprintf(dmg, 24, L"dmg %.0f%%", m_in.wreck * 100.0f);
            const float dw = ui.measureText(dmg);
            ui.textAt(cx - dw * 0.5f, lampY - ui.lineHeight() - 2.0f * s, dmg, warn);
        }
    }

    if (L.prompt > 0.02f && L.promptText[0]) {
        UiColor c = dim;
        c.a *= L.prompt;
        const std::wstring prompt = keyMap().prompt(L.promptText);
        const float tw = ui.measureText(prompt.c_str());
        ui.textAt(L.cx - tw * 0.5f,
                  (float)m_in.screenH - pad - ui.lineHeight() * 2.4f,
                  prompt.c_str(), c);
    }

    if (L.showWanted) {
        const float star = 11.0f * s;
        const float gap  = 6.0f * s;
        const int n = 5;
        const float rowW = n * star + (n - 1) * gap;
        const float x0 = L.cx - rowW * 0.5f;
        const float y0 = pad + 4.0f * s;
        const UiColor gold(1.00f, 0.82f, 0.22f, 0.95f + 0.05f * L.starFlash);
        const UiColor empty(0.22f, 0.20f, 0.16f, 0.55f);
        const UiColor hot(1.00f, 0.92f, 0.45f, 0.95f);
        for (int i = 0; i < n; ++i) {
            const float x = x0 + (float)i * (star + gap);
            const bool on = i < L.stars;
            const UiColor c = on ? (L.starFlash > 0.4f && i == L.stars - 1 ? hot : gold)
                                 : empty;
            // A plus of two bars reads as a star at HUD scale without a glyph.
            ui.fillRect(x + star * 0.35f, y0, star * 0.30f, star, c);
            ui.fillRect(x, y0 + star * 0.35f, star, star * 0.30f, c);
        }
        if (L.lose01 > 0.02f && !L.wantedSeen && !L.wantedBusted && !L.wantedWasted) {
            const float barW = rowW;
            const float barH = 3.0f * s;
            ui.fillRect(x0, y0 + star + 4.0f * s, barW, barH, slot);
            ui.fillRect(x0, y0 + star + 4.0f * s, barW * L.lose01, barH,
                        UiColor(0.75f, 0.78f, 0.82f, 0.85f));
        }
        if (L.wanted[0]) {
            UiColor tc = L.wantedBusted || L.wantedWasted ? warn : dim;
            if (L.wantedBusted || L.wantedWasted) tc.a = 0.95f;
            const float tw = ui.measureText(L.wanted);
            ui.textAt(L.cx - tw * 0.5f, y0 + star + 10.0f * s, L.wanted, tc);
        }
        if (L.wantedBusted || L.wantedWasted) {
            const float a = 0.18f;
            ui.fillRect(0, 0, (float)m_in.screenW, (float)m_in.screenH,
                        UiColor(0.04f, 0.03f, 0.03f, a));
        }
    }
}

} // namespace pm
