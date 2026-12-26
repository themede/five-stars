// ShoreRidesHud.cpp - what ShoreRides puts on the screen: two lines at the foot of the
// picture, the bar of a throw, the cross of a gun, the prize list, the telescope's rims.
#include <algorithm>
#include <cmath>
#include "Look.h"
#include "ShoreRides.h"

namespace pm {
using namespace nyshore;
void ShoreRides::hud(DevUI& ui, float w, float h) const {
    if (m_at == At::Foot) return;
    const float k = ui.scale(), row = ui.lineHeight();
    const look::Pen p(ui);
    const UiColor ink = look::kInk, dim = look::kFaint, gold = look::kLamp;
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
    std::vector<look::Flow> said;
    float bh = p.u(20.0f), most = 0.0f;
    for (size_t i = 0; i < text.size(); ++i) {
        const UiFont f = i ? UiFont::Text : UiFont::TextStrong;
        said.emplace_back(p.flow(f, look::say(wide(text[i])), std::min(0.6f * w, p.u(640.0f)), 4));
        for (const auto& l : said.back().lines)
            most = std::max(most, l.back().x + p.width(f, l.back().text));
        bh += said.back().high();
    }
    const float bw = most + p.u(32.0f), x = .5f * (w - bw), y = p.stack(DevUI::Dock::Bottom, bh);
    p.glass({ x, y, bw, bh });
    float ty = y + p.u(10.0f);
    for (size_t i = 0; i < said.size(); ++i)
        for (const auto& l : said[i].lines) {
            p.middle(said[i].font, .5f * w, ty, l[0].text, i ? look::kInk : look::kLamp);
            ty += said[i].pitch;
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
            const float mw = 220 * k, mh = 7 * k, mx = .5f * (w - mw), my = y - mh - 10 * k;
            p.meter({ mx, my, mw, mh }, m, m > .97f ? look::kGood : gold, 1.0f);
        }
    }
    if (m_at == At::Desk) {
        const float pw = std::min(460 * k, w - 24 * k), x0 = .5f * (w - pw),
                    y0 = std::min(.16f * h, std::max(8 * k, y - 30 * k - (row + 4 * k) * kShorePrizes)),
                    step = std::min(row + 8 * k, (y - y0 - 30 * k) / kShorePrizes);
        p.glass({ x0, y0, pw, step * (float)kShorePrizes + 20 * k });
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
