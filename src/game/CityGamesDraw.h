// CityGamesDraw.h - private to CityGames*.cpp: a page in the look of JobBoard, and
// round and slanted shapes made out of the bars that DevUI has.
#pragma once
#include "CityGames.h"
#include "JobBoardPen.h"

namespace pm {
namespace gamedraw {
using namespace jobink;

// A shape by its left and right edge at a few heights, 0 at the top .. 1 at the bottom, in halves of its width.
struct Edge { float y, left, right; };
inline void shape(JobPen& p, float cx, float top, float size, const Edge* e, int n, const UiColor& c, float grow = 0) {
    const float step = std::max(1.0f, size / 46.0f);
    const float y0 = e[0].y * size - grow, y1 = e[n - 1].y * size + grow;
    for (float y = y0; y < y1 - .01f; y += step) {
        const float h = std::min(step, y1 - y), at = clampf((y + .5f * h) / size, e[0].y, e[n - 1].y);
        int i = 0;
        while (i < n - 2 && at > e[i + 1].y) ++i;
        const float k = e[i + 1].y > e[i].y ? saturate((at - e[i].y) / (e[i + 1].y - e[i].y)) : 0.0f;
        const float a = lerpf(e[i].left, e[i + 1].left, k) * .5f * size - grow, b = lerpf(e[i].right, e[i + 1].right, k) * .5f * size + grow;
        if (b - a > .3f) p.fill(cx + a, top + y, b - a, h, c);
    }
}
inline void disc(JobPen& p, float x, float y, float r, const UiColor& c) {
    if (r < .6f) return;
    const int n = std::min(std::max((int)(2 * r), 3), 72);
    const float h = 2 * r / (float)n;
    for (int i = 0; i < n; ++i) { const float q = -r + h * ((float)i + .5f), a = std::sqrt(std::max(r * r - q * q, 0.0f)); p.fill(x - a, y - r + h * (float)i, 2 * a, h, c); }
}
inline void ring(JobPen& p, float x, float y, float r, const UiColor& c, float t) {
    const int n = std::min(std::max((int)(r * .8f), 12), 60);
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / (float)n, b = TWO_PI * (float)(i + 1) / (float)n;
        p.stroke(x + r * std::sin(a), y - r * std::cos(a), x + r * std::sin(b), y - r * std::cos(b), c, t);
    }
}
inline UiColor alpha(UiColor c, float a) { c.a *= a; return c; }
}

struct CityGames::Page {
    JobPen& p;
    const GamesInput& in;
    float x, y, w, h;                            // between the bars
    bool  click;
    // A thing to press: true when the pointer does. `lit` marks the one the keys are on.
    bool button(float bx, float by, float bw, const std::string& t, bool lit, bool on = true) {
        const float bh = 1.7f * p.line;
        const bool over = on && jobInside(in.ui, bx, by, bw, bh);
        p.fill(bx, by, bw, bh, over || lit ? jobink::kPicked : jobink::kRow);
        if (lit) p.fill(bx, by, 3 * p.s, bh, jobink::kGold);
        p.middle(bx + .5f * bw, by + .35f * p.line, p.fit(t, bw - 12 * p.s), !on ? jobink::kFaint : over || lit ? jobink::kInk : jobink::kDim);
        return over && click;
    }
    void hint(const std::string& t) { p.text(x, p.h - 1.45f * p.line, t, jobink::kDim, w); }
};
} // namespace pm
