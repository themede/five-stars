// JobBoardPen.h - private to JobBoard*.cpp: colours, and drawing that writes down what it drew.
#pragma once
#include "JobBoard.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace jobink {
// The start screen's ink, the map's bars, the play overlay's plates.
const UiColor kInk(0.94f, 0.96f, 0.98f), kDim(0.62f, 0.67f, 0.74f), kFaint(0.42f, 0.47f, 0.54f);
const UiColor kGold(0.96f, 0.68f, 0.26f), kGood(0.45f, 0.82f, 0.50f), kBad(0.95f, 0.42f, 0.36f), kWay(0.30f, 0.72f, 1.00f);
const UiColor kBack(0.030f, 0.038f, 0.052f, 0.96f), kBar(0.040f, 0.050f, 0.065f, 0.96f);
const UiColor kRow(0.045f, 0.058f, 0.080f, 0.88f), kPicked(0.130f, 0.170f, 0.240f, 0.96f), kPlate(0.035f, 0.045f, 0.060f, 0.72f);
const UiColor kTrough(0.16f, 0.18f, 0.22f, 1.0f);
}

template <class... A> std::string jobText(const char* fmt, A... a) {
    char b[240];
    std::snprintf(b, sizeof b, fmt, a...);
    return b;
}
std::string jobClock(float seconds);              // 4:05
std::string jobHour(float hour);                  // 06:30
std::string jobMoney(int dollars);                // $1,250 or -$20
std::string jobLength(float metres);

class JobPen {
public:
    JobPen(DevUI& u, float w_, float h_, std::vector<JobMark>* t)
        : ui(u), w(w_), h(h_), s(std::max(u.scale(), 0.75f)), line(u.lineHeight()), cell(u.measureText(L"0")), m_trace(t) {}
    DevUI& ui;
    const float w, h, s, line, cell;

    void fill(float x, float y, float ww, float hh, const UiColor& c) {
        if (ww <= 0.0f || hh <= 0.0f) return;
        ui.fillRect(x, y, ww, hh, c);
        mark(JobMark::Fill, x, y, x + ww, y + hh, c);
    }
    void edge(float x, float y, float ww, float hh, const UiColor& c, float t = 1.0f) { ui.strokeRect(x, y, ww, hh, c, t); mark(JobMark::Edge, x, y, x + ww, y + hh, c, t); }
    void stroke(float x0, float y0, float x1, float y1, const UiColor& c, float t) {
        ui.line2(x0, y0, x1, y1, c, t);
        mark(JobMark::Line, x0, y0, x1, y1, c, t);
    }
    // Measured, not counted: the letters are not all of one width, and figures have to end in one line.
    float width(const std::string& t) const { return t.empty() ? 0.0f : ui.measureText(std::wstring(t.begin(), t.end()).c_str()); }
    // Text that has to fit into `room` pixels; what does not is cut and says so.
    std::string fit(const std::string& t, float room) const {
        const int n = std::max((int)(room / cell + 0.01f), 0);
        if ((int)t.size() <= n) return t;
        return n < 3 ? t.substr(0, (size_t)n) : t.substr(0, (size_t)(n - 2)) + "..";
    }
    void text(float x, float y, const std::string& t, const UiColor& c, float room = 1e9f) { put(x, y, room < 1e8f ? fit(t, room) : t, c); }
    void right(float x, float y, const std::string& t, const UiColor& c) { put(x - width(t), y, t, c); }
    void middle(float x, float y, const std::string& t, const UiColor& c) { put(x - 0.5f * width(t), y, t, c); }
    // Broken at the spaces into at most `most` lines; returns the height used.
    float block(float x, float y, float room, int most, const std::string& t, const UiColor& c) {
        const std::vector<std::string> l = wrap(t, room, most);
        for (size_t i = 0; i < l.size(); ++i) put(x, y + 1.15f * line * (float)i, l[i], c);
        return 1.15f * line * (float)l.size();
    }
    std::vector<std::string> wrap(const std::string& t, float room, int most) const {
        const size_t n = (size_t)std::max((int)(room / cell + 0.01f), 4);
        std::vector<std::string> out;
        size_t at = 0;
        while (at < t.size() && (int)out.size() < most) {
            const bool last = (int)out.size() + 1 == most;
            if (t.size() - at <= n) { out.push_back(t.substr(at)); break; }
            if (last) { out.push_back(fit(t.substr(at), room)); break; }
            size_t cut = t.rfind(' ', at + n);
            if (cut == std::string::npos || cut <= at) cut = at + n;
            out.push_back(t.substr(at, cut - at));
            at = cut + (cut < t.size() && t[cut] == ' ');
        }
        return out;
    }
    void bar(float x, float y, float ww, float hh, float share, const UiColor& c) {
        fill(x, y, ww, hh, jobink::kTrough);
        fill(x, y, ww * std::min(std::max(share, 0.0f), 1.0f), hh, c);
    }
private:
    void put(float x, float y, const std::string& t, const UiColor& c) {
        if (t.empty()) return;
        std::wstring wide;
        for (char ch : t) wide += (wchar_t)(unsigned char)ch;
        ui.textAt(x + 1, y + 1, wide.c_str(), UiColor(0, 0, 0, 0.8f * c.a));
        ui.textAt(x, y, wide.c_str(), c);
        mark(JobMark::Text, x, y, x + width(t), y + line, c, 1.0f, wide);
    }
    void mark(JobMark::What what, float x0, float y0, float x1, float y1, const UiColor& c, float t = 1.0f, const std::wstring& text = L"") {
        if (!m_trace) return;
        JobMark m;
        m.what = what; m.x0 = x0; m.y0 = y0; m.x1 = x1; m.y1 = y1; m.color = c; m.thick = t; m.s = text;
        m_trace->push_back(m);
    }
    std::vector<JobMark>* m_trace;
};

inline bool jobInside(const DevUIInput& in, float x, float y, float w, float h) {
    return in.mouseX >= x && in.mouseX < x + w && in.mouseY >= y && in.mouseY < y + h;
}

} // namespace pm
