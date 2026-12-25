// =============================================================================
//  StreetHud.h - what the street says on the screen: the task at hand, answers to
//  choose from, the police radio, and black over the picture while he is led away.
//  Incidents and CityPolice both have such lines; only one of them asks at a time.
// =============================================================================
#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "../render/DevUI.h"

namespace pm {

struct StreetHud {
    std::string task;                            // empty: none
    float left = -1.0f, share = 0.0f;            // seconds; how far F is held
    std::vector<std::string> choices;            // 1..4
    struct Radio { std::string text; float alpha; };
    std::vector<Radio> radio;
    float fade = 0.0f, grab = 0.0f;

    void draw(DevUI& ui, float w, float h) const {
        const float k = ui.scale(), row = ui.lineHeight() + 4 * k;
        const UiColor ink(.96f, .94f, .86f), gold(1.0f, .80f, .36f), back(.03f, .04f, .07f, .72f);
        auto wide = [](const std::string& s) { return std::wstring(s.begin(), s.end()); };
        if (fade > 0.0f) ui.fillRect(0, 0, w, h, UiColor(0, 0, 0, std::min(1.0f, fade)));
        std::vector<std::wstring> text;
        if (!task.empty()) {
            std::string s = task;
            if (left >= 0.0f) s += "   " + std::to_string((int)left / 60) + ((int)left % 60 < 10 ? ":0" : ":") + std::to_string((int)left % 60);
            text.push_back(wide(s));
        }
        for (size_t i = 0; i < choices.size(); ++i) text.push_back(wide(std::to_string(i + 1) + "  " + choices[i]));
        float y = h - 84 * k;
        if (!text.empty()) {
            float most = 0;
            for (const std::wstring& s : text) most = std::max(most, ui.measureText(s.c_str()));
            const float bw = most + 32 * k, bh = (float)text.size() * row + 14 * k, x = .5f * (w - bw);
            y -= bh;
            ui.fillRect(x, y, bw, bh, back);
            for (size_t i = 0; i < text.size(); ++i)
                ui.textAt(x + 16 * k, y + 8 * k + (float)i * row, text[i].c_str(), i == 0 && !task.empty() ? gold : ink);
        }
        const float bar = std::max(share, grab);
        if (bar > 0.01f) {
            ui.fillRect(.5f * w - 90 * k, y - 14 * k, 180 * k, 6 * k, back);
            ui.fillRect(.5f * w - 90 * k, y - 14 * k, 180 * k * std::min(1.0f, bar), 6 * k, grab > share ? UiColor(.95f, .32f, .24f) : gold);
        }
        float ry = h * 0.60f;
        for (const Radio& r : radio) {
            if (r.alpha < 0.08f) continue;
            ui.textAt(18 * k, ry, wide(r.text).c_str(), UiColor(.62f, .82f, 1.0f, std::min(1.0f, r.alpha)));
            ry += row;
        }
    }
};

} // namespace pm
