// TradeDeskFrame.h - private to TradeDesk*.cpp: one frame of a page, and the button that is drawn and asked in one call.
#pragma once
#include "TradeDesk.h"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace pm {
struct TradeDesk::Frame {
    Frame(TradeDesk& d_, Trade& t_, JobPen& p_, const DevUIInput& in_, bool moved_) : d(d_), t(t_), p(p_), in(in_), moved(moved_), L(p_.line) {}
    TradeDesk& d; Trade& t; JobPen& p; const DevUIInput& in;
    const bool moved; const float L;
    bool  taken = false;                               // one press does one thing, whatever the page looks like after it
    float x0 = 0, y0 = 0, w0 = 0, h0 = 0;               // the body of the page
    bool  button(float x, float y, float w, const std::string& text, bool can, const UiColor& ink, bool on = false);
    bool  pick(float x, float y, float w, float h, bool on);               // a row that can be chosen; write on it afterwards
    void  pair(float x, float& y, float w, const std::string& a, const std::string& b, const UiColor& c = jobink::kInk);
    void  gauge(float x, float& y, float w, const std::string& a, float v, const std::string& b, const UiColor& c = jobink::kWay);
    void  head(float x, float& y, const std::string& text);
};
} // namespace pm
