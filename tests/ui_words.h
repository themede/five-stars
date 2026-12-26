// ui_words.h - what a screen of the game says and where, in the real letters: the words
// Look.h drew, their boxes, and whether any lies over another or over the edge.
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "../src/game/JobBoard.h"
#include "../src/game/Look.h"
#include "../src/render/DevUI.h"

namespace uiwords {
struct Line { float x, y, right, bottom; std::wstring text; };
struct Seen {
    int outside = 0, over = 0, cut = 0;          // past the edge, word on word, shortened with dots
    std::wstring where, shortened;               // the first trouble, in words
    std::vector<Line> lines;
    bool fine() const { return outside + over == 0; }
    bool says(const std::wstring& s) const { for (const Line& l : lines) if (l.text.find(s) != std::wstring::npos) return true; return false; }
};
inline Seen read(const std::vector<pm::JobMark>& all, float w, float h) {
    Seen S;
    for (const pm::JobMark& m : all) {
        if (m.color.a <= 0.01f) continue;
        if (m.x0 < -0.6f || m.y0 < -0.6f || m.x1 > w + 0.6f || m.y1 > h + 0.6f)
            if (!S.outside++) S.where = L"outside: '" + m.s + L"' at " + std::to_wstring((int)m.x0) + L"," + std::to_wstring((int)m.y0);
        if (m.what != pm::JobMark::Text) continue;
        // Letters fill the middle of their line; the slack is the space above and below them.
        const Line q{ m.x0 + 0.5f, m.y0 + 0.2f * (m.y1 - m.y0), m.x1 - 0.5f, m.y1 - 0.2f * (m.y1 - m.y0), m.s };
        for (const Line& g : S.lines)
            if (q.x < g.right && q.right > g.x && q.y < g.bottom && q.bottom > g.y)
                if (!S.over++) S.where = L"'" + q.text + L"' over '" + g.text + L"'";
        if (!q.text.empty() && q.text.back() == L'\u2026' && !S.cut++) S.shortened = q.text;
        S.lines.push_back(q);
    }
    return S;
}
inline Seen look(pm::DevUI& ui, float w, float h, const std::function<void()>& draw) {
    std::vector<pm::JobMark> all;
    pm::look::watched() = &all;
    ui.begin((int)w, (int)h, pm::DevUIInput());
    draw();
    ui.end();
    pm::look::watched() = nullptr;
    return read(all, w, h);
}
} // namespace uiwords
