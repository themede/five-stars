// ShoreRidesHud.cpp - what ShoreRides puts on the screen: two lines at the foot of the
// picture, the bar of a throw, the cross of a gun, the prize list, the telescope's rims.
#include <algorithm>
#include <cmath>
#include "../render/DevUI.h"
#include "ShoreRides.h"

namespace pm {
using namespace nyshore;
void ShoreRides::hud(DevUI& ui, float w, float h) const {
    if (m_at == At::Foot) return;
    const float k = ui.scale(), row = ui.lineHeight();
    const UiColor ink(.96f, .94f, .86f), dim(.72f, .72f, .68f), gold(1.0f, .80f, .36f), back(.03f, .04f, .07f, .72f);
    std::vector<std::string> text;
    lines(text);
    auto wide = [](const std::string& s) { return std::wstring(s.begin(), s.end()); };    // all of it is plain ASCII

    if (m_at == At::Glasses) {    // two rims, black outside them
        const float r = .44f * h, cy = .5f * h, a = .5f * w - .55f * r, b = .5f * w + .55f * r, band = std::max(2.0f, h / 180);
        for (float y = 0; y < h; y += band) {    // `over`: bands overlap by a pixel, but not past the edge
            const float d = y + .5f * band - cy, run = std::fabs(d) < r ? std::sqrt(r * r - d * d) : 0, over = std::min(band + 1, h - y);
            const UiColor black(0, 0, 0, 1);
            if (run <= 0) {
                ui.fillRect(0, y, w, over, black);
                continue;
            }
            ui.fillRect(0, y, a - run, over, black);
            ui.fillRect(b + run, y, w - b - run, over, black);
            if (b - run > a + run) ui.fillRect(a + run, y, b - a - 2 * run, over, black);
        }
    }
    // A line longer than the picture is wide is broken at a word.
    const size_t room = (size_t)std::max(20.0f, (w - 72 * k) / std::max(1.0f, ui.charWidth()));
    for (size_t i = 0; i < text.size(); ++i) {
        const size_t cut = text[i].size() > room ? text[i].rfind(' ', room) : std::string::npos;
        if (cut == std::string::npos) continue;
        text.insert(text.begin() + (std::ptrdiff_t)i + 1, text[i].substr(cut + 1));
        text[i].resize(cut);
    }
    float most = 0;
    for (const std::string& s : text) most = std::max(most, ui.measureText(wide(s).c_str()));
    const float bw = most + 32 * k, bh = (float)text.size() * (row + 4 * k) + 16 * k, x = .5f * (w - bw), y = h - bh - 46 * k;
    ui.fillRect(x, y, bw, bh, back);
    for (size_t i = 0; i < text.size(); ++i) {
        const std::wstring s = wide(text[i]);
        ui.textAt(.5f * (w - ui.measureText(s.c_str())), y + 8 * k + (float)i * (row + 4 * k), s.c_str(), i ? ink : gold);
    }
    if (m_at == At::Stall) {
        const Stall s = m_game->game();
        const float cx = .5f * w, cy = .5f * h, a = 5 * k, b = 13 * k;
        if (s != Stall::Striker) {
            ui.line2(cx - b, cy, cx - a, cy, ink);
            ui.line2(cx + a, cy, cx + b, cy, ink);
            ui.line2(cx, cy - b, cx, cy - a, ink);
            ui.line2(cx, cy + a, cx, cy + b, ink);
        }
        const float m = m_game->meter();
        if (m >= 0) {
            const float mw = 220 * k, mh = 10 * k, mx = .5f * (w - mw), my = y - mh - 10 * k;
            ui.fillRect(mx - 2 * k, my - 2 * k, mw + 4 * k, mh + 4 * k, back);
            ui.fillRect(mx, my, mw * m, mh, m > .97f ? UiColor(.45f, .95f, .45f) : gold);
        }
    }
    if (m_at == At::Desk) {
        const float pw = std::min(460 * k, w - 24 * k), x0 = .5f * (w - pw),
                    y0 = std::min(.16f * h, std::max(8 * k, y - 30 * k - (row + 4 * k) * kShorePrizes)),
                    step = std::min(row + 8 * k, (y - y0 - 30 * k) / kShorePrizes);
        ui.fillRect(x0, y0, pw, step * (float)kShorePrizes + 20 * k, back);
        for (int i = 0; i < kShorePrizes; ++i) {
            const ShorePrize& p = shorePrize(i);
            const UiColor& c = m_tickets >= p.tickets ? ink : dim;
            const float ly = y0 + 10 * k + step * (float)i;
            ui.textAt(x0 + 14 * k, ly, (std::to_wstring((i + 1) % 10) + L"  " + wide(p.name)).c_str(), c);
            ui.textRight(x0 + pw - 14 * k, ly, std::to_wstring(p.tickets).c_str(), c);
        }
    }
}
}    // namespace pm
