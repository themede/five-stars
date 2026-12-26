// =============================================================================
//  PagePen.h - the pen of the pages one works at: the handset, the desk of a business.
//
//  Look.h's Pen draws parts; a page of figures wants columns. This one measures in the
//  height of a line and the width of a figure, takes the narrow English text the game's
//  systems speak, puts it into the player's language, and draws all of it in the one look.
//  Text given as std::string is translated, text given as std::wstring is drawn as it is.
//
//  `zoom` below 1 makes the letters smaller too: a page has to fit whatever size of
//  letters was asked for. It holds for as long as the pen lives.
// =============================================================================
#pragma once
#include <cstdio>
#include <string>
#include <vector>
#include "JobBoard.h"
#include "Look.h"

namespace pm {
namespace pageink {
const UiColor kInk = look::kInk, kDim(0.970f, 0.958f, 0.930f, 0.70f), kFaint(0.970f, 0.958f, 0.930f, 0.44f);
const UiColor kGold = look::kLamp, kGood = look::kGood, kBad = look::kBad, kWay = look::kWay, kRow = look::kSheet, kPicked(0.960f, 0.720f, 0.330f, 0.17f);
}

// The text in the player's language: whole, or put together from the parts between commas,
// colons and full stops when each of them is known or is a name. Else as it was.
std::wstring phrase(const std::string& t);
std::wstring phrase(const std::wstring& t);
UiColor onTop(const UiColor& c);                       // of letters on a button filled with `c`

class PagePen {
    struct Smaller { DevUI& ui; Smaller(DevUI& u, float k) : ui(u) { ui.shrink(k); } ~Smaller() { ui.shrink(1.0f); } } m_smaller;
public:
    PagePen(DevUI& u, float w_, float h_, std::vector<JobMark>* t, float zoom = 1.0f);
    PagePen(const PagePen&) = delete;
    look::Pen q;                                       // the parts
    DevUI& ui;
    const float w, h, s, line, cell;                   // the screen; a unit, a line, a figure
    static constexpr float kAll = 1e9f;

    float u(float v) const { return v * s; }
    void fill(float x, float y, float ww, float hh, const UiColor& c, float radius = 0.0f) const { if (ww > 0.0f && hh > 0.0f) q.fill({ x, y, ww, hh }, c, radius); }
    void edge(float x, float y, float ww, float hh, const UiColor& c, float t = 1.0f, float radius = 0.0f) const;
    void stroke(float x0, float y0, float x1, float y1, const UiColor& c, float t) const { ui.line2(x0, y0, x1, y1, c, t); }
    void disc(float cx, float cy, float r, const UiColor& c) const { ui.fillRound(cx - r, cy - r, 2 * r, 2 * r, r, c); }

    float width(const std::wstring& t, UiFont f = UiFont::Text) const { return q.width(f, t); }
    float width(const std::string& t, UiFont f = UiFont::Text) const { return width(phrase(t), f); }
    std::wstring fit(const std::wstring& t, float room, UiFont f = UiFont::Text) const { return room > 1e8f ? t : q.fit(f, t, room); }
    std::wstring fit(const std::string& t, float room, UiFont f = UiFont::Text) const { return fit(phrase(t), room, f); }
    void text(float x, float y, const std::wstring& t, const UiColor& c, float room = kAll, UiFont f = UiFont::Text) const { q.text(f, x, y, fit(t, room, f), c); }
    void text(float x, float y, const std::string& t, const UiColor& c, float room = kAll, UiFont f = UiFont::Text) const { text(x, y, phrase(t), c, room, f); }
    void right(float x, float y, const std::wstring& t, const UiColor& c, UiFont f = UiFont::Text) const { q.right(f, x, y, t, c); }
    void right(float x, float y, const std::string& t, const UiColor& c, UiFont f = UiFont::Text) const { right(x, y, phrase(t), c, f); }
    void middle(float x, float y, const std::wstring& t, const UiColor& c, UiFont f = UiFont::Text) const { q.middle(f, x, y, t, c); }
    void middle(float x, float y, const std::string& t, const UiColor& c, UiFont f = UiFont::Text) const { middle(x, y, phrase(t), c, f); }
    // Broken at the spaces into at most `most` lines; returns the height used.
    std::vector<std::wstring> wrap(const std::wstring& t, float room, int most, UiFont f = UiFont::Text) const;
    std::vector<std::wstring> wrap(const std::string& t, float room, int most, UiFont f = UiFont::Text) const { return wrap(phrase(t), room, most, f); }
    float block(float x, float y, float room, int most, const std::string& t, const UiColor& c, UiFont f = UiFont::Text) const;
    float block(float x, float y, float room, int most, const std::wstring& t, const UiColor& c, UiFont f = UiFont::Text) const;
    void  bar(float x, float y, float ww, float hh, float share, const UiColor& c) const { q.meter({ x, y, ww, hh }, share, c); }
};

} // namespace pm
