// =============================================================================
//  StreetHud.h - what the street says on the screen: the task at hand, answers to
//  choose from, the police radio, and black over the picture while he is led away.
//  Incidents and CityPolice both have such lines; only one of them asks at a time.
// =============================================================================
#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "Look.h"

namespace pm {

struct StreetHud {
    std::string task;                            // empty: none
    float left = -1.0f, share = 0.0f;            // seconds; how far F is held
    std::vector<std::string> choices;            // 1..4
    struct Radio { std::string text; float alpha; };
    std::vector<Radio> radio;
    float fade = 0.0f, grab = 0.0f;

    void draw(DevUI& ui, float w, float h) const {
        using namespace look;
        const Pen p(ui);
        if (fade > 0.0f) p.fill({ 0, 0, w, h }, UiColor(0, 0, 0, std::min(1.0f, fade)));
        const float held = std::max(share, grab);
        if (held > 0.01f) p.meter({ 0.5f * w - p.u(90.0f), p.stack(DevUI::Dock::Bottom, p.u(5.0f)), p.u(180.0f), p.u(5.0f) }, held, grab > share ? kBad : kLamp, 1.0f);
        std::wstring say_ = task.empty() ? L"" : say(widen(task));
        if (left >= 0.0f && !task.empty()) say_ += L"   " + std::to_wstring((int)left / 60) + ((int)left % 60 < 10 ? L":0" : L":") + std::to_wstring((int)left % 60);
        if (!choices.empty()) {
            const float row = p.capHeight() + p.u(7.0f), pad = p.u(14.0f), key = p.capHeight() + p.u(10.0f);
            float most = p.width(UiFont::TextStrong, say_);
            for (const std::string& c : choices) most = std::max(most, key + p.width(UiFont::Text, say(widen(c))));
            const float bw = most + 2.0f * pad, head = say_.empty() ? 0.0f : p.line(UiFont::TextStrong) + p.u(8.0f), bh = head + (float)choices.size() * row + 2.0f * pad - p.u(7.0f);
            const Box b{ 0.5f * (w - bw), p.stack(DevUI::Dock::Bottom, bh), bw, bh };
            p.glass(b);
            if (head > 0.0f) p.text(UiFont::TextStrong, b.x + pad, b.y + pad, say_, kLamp);
            for (size_t i = 0; i < choices.size(); ++i) {
                const float y = b.y + pad + head + (float)i * row;
                p.cap(b.x + pad, y, std::to_wstring(i + 1));
                p.text(UiFont::Text, b.x + pad + key, y + 0.5f * (p.capHeight() - p.line()), say(widen(choices[i])), kInk);
            }
        } else if (!say_.empty()) {
            const Flow f = p.flow(UiFont::TextStrong, say_, 0.5f * w, 3);
            float y = p.stack(DevUI::Dock::Bottom, f.high());
            for (const auto& l : f.lines) { p.middle(UiFont::TextStrong, 0.5f * w, y, l[0].text, kInk, kOnStreet); y += f.pitch; }
        }
        float y = 0.42f * h;
        for (const Radio& r : radio) {
            if (r.alpha < 0.08f) continue;
            const float a = std::min(1.0f, r.alpha), in = p.markSize() + p.u(8.0f);
            const Flow f = p.flow(UiFont::Text, say(widen(r.text)), 0.26f * w, 4);
            p.mark(uimark::Radio, p.u(kEdge), y, faded(kWay, a), false, kOnStreet);
            p.draw(f, p.u(kEdge) + in, y, faded(kInk, a), kOnStreet);
            y += f.high() + p.u(4.0f);
        }
    }
};

} // namespace pm
