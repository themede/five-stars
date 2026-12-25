#include "Talk.h"
#include "../core/KeyMap.h"
#include "../core/Lang.h"
#include "../render/DevUI.h"
#include <algorithm>
#include <cwchar>
#include <cstdio>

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

void TalkPlayer::draw(DevUI& ui, float screenW, float screenH) const {
    if (!m_active || screenW < 8.0f || screenH < 8.0f) return;
    const float s = std::max(ui.scale(), 0.75f);
    const float pad = 22.0f * s;
    const float boxW = std::min(screenW - pad * 2.0f, 720.0f * s);
    const float boxH = (hasChoices() ? 118.0f : 86.0f) * s;
    const float x = (screenW - boxW) * 0.5f;
    const float y = screenH - pad - boxH;

    ui.fillRect(x, y, boxW, boxH, UiColor(0.04f, 0.05f, 0.07f, 0.82f));
    ui.strokeRect(x, y, boxW, boxH, UiColor(0.40f, 0.48f, 0.58f, 0.80f), 1.4f);

    wchar_t speakerW[40];
    asciiToWide(speaker(), speakerW, 40);
    if (speakerW[0])
        ui.textAt(x + 12.0f * s, y + 8.0f * s, speakerW,
                  UiColor(0.95f, 0.82f, 0.42f, 0.95f));

    char vis[256];
    revealed(vis, 256);
    wchar_t bodyW[256];
    asciiToWide(vis, bodyW, 256);
    // The other language is as long as it is: the same share of it is out.
    wchar_t fullW[256];
    asciiToWide(text(), fullW, 256);
    const std::wstring other = tr(std::wstring(fullW));
    if (fullW[0] && other != fullW) {
        const size_t shown = (other.size() * wcslen(bodyW) + wcslen(fullW) - 1) / wcslen(fullW);
        wcsncpy_s(bodyW, other.c_str(), std::min(shown, (size_t)255));
    }

    // Word wrap against the box, so a long line does not run off the edge.
    const float textX = x + 12.0f * s;
    const float textMax = boxW - 24.0f * s;
    float ty = y + 8.0f * s + ui.lineHeight() + 4.0f * s;
    wchar_t word[64];
    wchar_t line[256];
    line[0] = 0;
    int wi = 0;
    auto flush = [&]() {
        if (!line[0]) return;
        ui.textAt(textX, ty, line, UiColor(0.90f, 0.92f, 0.95f, 0.95f));
        ty += ui.lineHeight();
        line[0] = 0;
    };
    for (int i = 0; ; ++i) {
        const wchar_t c = bodyW[i];
        const bool end = (c == 0);
        const bool space = (c == L' ');
        if (!end && !space && wi < 63) { word[wi++] = c; continue; }
        word[wi] = 0;
        if (wi > 0) {
            wchar_t trial[256];
            if (line[0])
                std::swprintf(trial, 256, L"%s %s", line, word);
            else
                std::swprintf(trial, 256, L"%s", word);
            if (ui.measureText(trial) > textMax && line[0]) {
                flush();
                std::swprintf(line, 256, L"%s", word);
            } else {
                std::swprintf(line, 256, L"%s", trial);
            }
        }
        wi = 0;
        if (end) break;
    }
    flush();

    if (hasChoices() && canAdvance()) {
        for (int i = 0; i < choiceCount(); ++i) {
            const TalkChoice* c = choice(i);
            if (!c) continue;
            wchar_t lab[64];
            asciiToWide(c->label, lab, 64);
            const std::wstring row = KeyMap::keyName(keyMap().physical(i == 0 ? 'E' : 'Q')) + L"  " + lab;
            ui.textAt(textX, ty, row.c_str(), UiColor(0.70f, 0.86f, 1.00f, 0.95f));
            ty += ui.lineHeight();
        }
    } else {
        const std::wstring hint = keyMap().prompt(lineOpen() ? L"E  continue" : L"E  skip");
        ui.textRight(x + boxW - 12.0f * s,
                     y + boxH - ui.lineHeight() - 6.0f * s,
                     hint.c_str(), UiColor(0.55f, 0.60f, 0.66f, 0.85f));
    }
}

void TalkWorld::draw(DevUI& ui, float screenW, float screenH) const {
    if (m_talk.active()) {
        m_talk.draw(ui, screenW, screenH);
        return;
    }
    const char* p = prompt();
    if (!p || !p[0]) return;
    wchar_t w[48];
    asciiToWide(p, w, 48);
    const float s = std::max(ui.scale(), 0.75f);
    const std::wstring own = keyMap().prompt(w);
    const float tw = ui.measureText(own.c_str());
    ui.textAt(screenW * 0.5f - tw * 0.5f,
              screenH - 52.0f * s,
              own.c_str(), UiColor(0.85f, 0.88f, 0.92f, 0.82f));
}

} // namespace pm
