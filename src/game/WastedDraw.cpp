#include "Wasted.h"
#include "../core/KeyMap.h"
#include "../render/DevUI.h"
#include <cstdio>
#include <cwchar>

namespace pm {
namespace {

void asciiToWide(const char* src, wchar_t* dst, int dstN) {
    if (!dst || dstN <= 0) return;
    int i = 0;
    if (src) {
        for (; src[i] && i < dstN - 1; ++i)
            dst[i] = (wchar_t)(unsigned char)src[i];
    }
    dst[i] = 0;
}

} // namespace

void Wasted::draw(DevUI& ui, float screenW, float screenH) const {
    if (screenW < 8.0f || screenH < 8.0f) return;
    const float s = std::max(ui.scale(), 0.75f);
    const float pad = 18.0f * s;

    if (m_fade > 0.01f) {
        const float a = m_fade * (wasting() ? 0.78f : 0.62f);
        ui.fillRect(0.0f, 0.0f, screenW, screenH, UiColor(0.04f, 0.01f, 0.01f, a));
    }

    if (m_phase == WastedPhase::Banner || m_phase == WastedPhase::Warp) {
        const wchar_t* word = L"WASTED";
        const float tw = ui.measureText(word);
        const float x = screenW * 0.5f - tw * 0.5f;
        const float y = screenH * 0.42f;
        ui.fillRect(x - 18.0f * s, y - 10.0f * s,
                    tw + 36.0f * s, ui.lineHeight() + 20.0f * s,
                    UiColor(0.28f, 0.02f, 0.03f, 0.55f + 0.25f * m_fade));
        ui.textAt(x, y, word, UiColor(0.96f, 0.18f, 0.16f, 0.98f));
        ui.fillRect(x, y + ui.lineHeight() + 6.0f * s, tw, 2.0f * s,
                    UiColor(0.90f, 0.16f, 0.14f, 0.90f));
    }

    if (m_phase == WastedPhase::Recover) {
        const wchar_t* word = L"CITY HOSPITAL";
        const float tw = ui.measureText(word);
        ui.textAt(screenW * 0.5f - tw * 0.5f, screenH * 0.40f, word,
                  UiColor(0.86f, 0.90f, 0.94f, 0.92f));
        if (m_lastBill > 0) {
            wchar_t bill[40];
            std::swprintf(bill, 40, L"bill  $%d", m_lastBill);
            const float bw = ui.measureText(bill);
            ui.textAt(screenW * 0.5f - bw * 0.5f,
                      screenH * 0.40f + ui.lineHeight() + 6.0f * s,
                      bill, UiColor(0.95f, 0.42f, 0.32f, 0.90f));
        }
    }

    if (m_phase == WastedPhase::Alive || m_phase == WastedPhase::Recover) {
        wchar_t money[32];
        std::swprintf(money, 32, L"$%d", m_cash);
        const UiColor green(0.30f, 0.86f, 0.42f, 0.92f);
        ui.textRight(screenW - pad, pad, money, green);
        if (m_billFlash > 0.02f && m_lastBill > 0) {
            wchar_t lost[32];
            std::swprintf(lost, 32, L"-$%d", m_lastBill);
            UiColor red(0.95f, 0.32f, 0.26f, saturate(m_billFlash));
            ui.textRight(screenW - pad, pad + ui.lineHeight() + 2.0f * s, lost, red);
        }
    }

    if (m_phase == WastedPhase::Alive && m_prompt[0]) {
        wchar_t w[48];
        asciiToWide(m_prompt, w, 48);
        const std::wstring own = keyMap().prompt(w);
        const float tw = ui.measureText(own.c_str());
        ui.textAt(screenW * 0.5f - tw * 0.5f,
                  screenH - 52.0f * s,
                  own.c_str(), UiColor(0.85f, 0.88f, 0.92f, 0.84f));
    }
}

} // namespace pm
