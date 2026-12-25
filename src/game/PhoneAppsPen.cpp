// PhoneAppsPen.cpp - rows of a page, and everything drawn out of rectangles. See PhoneAppsPen.h.
#include "PhoneAppsPen.h"

namespace pm {
using namespace phoneink;

// ---- rows -------------------------------------------------------------------------------
void PhonePage::head(const std::string& t) { PhoneRow r; r.a = t; r.ink = kGold; r.lines = 1.4f; rows.push_back(r); }
void PhonePage::gap(float lines) { PhoneRow r; r.lines = lines; rows.push_back(r); }
void PhonePage::text(const std::string& t, const UiColor& c) {
    size_t at = 0;
    while (at <= t.size()) {                                // a line feed in it is a new paragraph
        const size_t end = std::min(t.find('\n', at), t.size());
        for (const std::string& l : p.wrap(t.substr(at, end - at), (float)letters() * p.cell, 60)) { PhoneRow r; r.a = l; r.ink = c; r.lines = 1.15f; rows.push_back(r); }
        at = end + 1;
        if (at <= t.size()) gap(0.5f);
    }
}
void PhonePage::pair(int id, const std::string& a, const std::string& b, const UiColor& side) {
    PhoneRow r; r.kind = PhoneRow::Pair; r.a = a; r.b = b; r.id = id; r.side = side; r.lines = 1.5f;
    rows.push_back(r);
}
void PhonePage::two(int id, const std::string& a, const std::string& under, const std::string& b, const UiColor& side) {
    PhoneRow r; r.kind = PhoneRow::Two; r.a = a; r.b = b; r.c = under; r.id = id; r.side = side; r.lines = 2.6f;
    rows.push_back(r);
}
void PhonePage::button(int id, const std::string& t, const UiColor& c) { PhoneRow r; r.kind = PhoneRow::Button; r.a = t; r.ink = c; r.id = id; r.lines = 1.75f; rows.push_back(r); }
void PhonePage::change(int id, const std::string& a, const std::string& b) { pair(id, a, b, kInk); rows.back().adjust = true; }
void PhonePage::draw(float lines, std::function<void(JobPen&, float, float, float, float, bool)> f, int id) { PhoneRow r; r.kind = PhoneRow::Draw; r.lines = lines; r.draw = std::move(f); r.id = id; rows.push_back(r); }
void PhonePage::bubble(const std::string& t, bool mine) {
    const std::vector<std::string> l = p.wrap(t, (float)(letters() - 5) * p.cell, 40);
    size_t wide = 0;
    for (const std::string& s : l) wide = std::max(wide, s.size());
    for (const std::string& s : l) { PhoneRow r; r.a = s; r.bubble = mine ? 1 : -1; r.bubbleWide = (int)wide; r.lines = 1.15f; rows.push_back(r); }
    gap(0.45f);
}

int PhonePage::show(int* turned) {
    const DevUIInput& u = in.ui;
    const float L = p.line, C = p.cell;
    const int n = (int)rows.size();
    if (turned) *turned = 0;
    std::vector<int> can;                                   // the rows that can be chosen
    for (int i = 0; i < n; ++i) if (rows[(size_t)i].id >= 0) can.push_back(i);
    int& top = app.m_scroll; int& pick = app.m_pick;
    pick = std::min(std::max(pick, 0), std::max((int)can.size() - 1, 0));
    // How far down one can go: the last row has to be on the page.
    int last = n;
    for (float room = h / L; last > 0 && room - rows[(size_t)last - 1].lines >= -0.001f; --last) room -= rows[(size_t)last - 1].lines;
    if (app.m_toEnd) { top = last; app.m_toEnd = false; if (!can.empty()) pick = 0; for (size_t i = 0; i < can.size(); ++i) if (can[i] >= last) { pick = (int)i; break; } }
    top = std::min(std::max(top, 0), last);
    const auto end = [&](int from) { float room = h / L; int i = from; while (i < n && room - rows[(size_t)i].lines >= -0.001f) room -= rows[(size_t)i++].lines; return std::max(i, std::min(from + 1, n)); };
    if (u.wheel != 0.0f) top = std::min(std::max(top - (u.wheel > 0 ? 3 : -3), 0), last);
    const int by = (int)u.navDown - (int)u.navUp;
    if (by) {
        // To the next row that can be chosen, or a stretch of the text on the way there.
        const int next = pick + by, stop = end(top);
        const bool here = !can.empty() && can[(size_t)pick] >= top && can[(size_t)pick] < stop;
        int want = here ? next : -1;
        if (!here) for (int i = 0; i < (int)can.size(); ++i) if (can[(size_t)i] >= top && can[(size_t)i] < stop) { want = i; if (by > 0) break; }
        if (want >= 0 && want < (int)can.size()) {
            const int row = can[(size_t)want];
            int go = top;
            if (row < go) go = std::max(row, top - 8);
            while (row >= end(go) && go < top + 8 && go < last) ++go;
            top = go;
            if (row >= top && row < end(top)) pick = want;
        } else top = std::min(std::max(top + 4 * by, 0), last);
    }
    int pressed = -1, turn = 0;
    float yy = y;
    const int stop = end(top);
    for (int i = top; i < stop; ++i) {
        const PhoneRow& r = rows[(size_t)i];
        const float rh = r.lines * L;
        const bool mouse = r.id >= 0 && jobInside(u, x, yy, w, rh);
        if (mouse && (moved || u.mouseClicked)) for (size_t k = 0; k < can.size(); ++k) if (can[k] == i) pick = (int)k;
        const bool on = r.id >= 0 && can[(size_t)pick] == i;
        if (mouse && u.mouseClicked) { if (r.adjust) turn = u.mouseX < x + 0.62f * w ? -1 : 1; pressed = r.id; }
        if (on && u.navActivate) pressed = r.id;
        if (on && r.adjust && (u.navLeft || u.navRight)) { turn = u.navRight ? 1 : -1; pressed = r.id; }
        const float room = w - 2 * C;
        switch (r.kind) {
        case PhoneRow::Text:
            if (r.bubble) {
                const float bw = ((float)r.bubbleWide + 2.0f) * C, bx = r.bubble > 0 ? x + w - bw : x;
                p.fill(bx, yy, bw, rh + 0.5f, r.bubble > 0 ? UiColor(0.13f, 0.27f, 0.42f, 1) : kCard);
                p.text(bx + C, yy + 0.08f * L, r.a, r.ink);
            } else p.text(x + C, yy + (rh - L) * 0.5f, r.a, r.ink, room);
            break;
        case PhoneRow::Pair:
        case PhoneRow::Two: {
            p.fill(x, yy, w, rh - 0.12f * L, on ? kPick : kCard);
            const std::string b = r.adjust && on ? "< " + r.b + " >" : r.b;
            const float base = yy + (r.kind == PhoneRow::Two ? 0.17f : 0.2f) * L;
            const std::string right = p.fit(b, 0.62f * room);
            p.right(x + w - C, base, right, r.side);
            p.text(x + C, base, r.a, r.ink, room - (right.empty() ? 0 : p.width(right) + C));
            if (r.kind == PhoneRow::Two) p.text(x + C, base + 1.13f * L, r.c, kDim, room);
            break;
        }
        case PhoneRow::Button:
            p.fill(x + C, yy + 0.08f * L, w - 2 * C, rh - 0.24f * L, on ? kPick : kCard);
            p.edge(x + C, yy + 0.08f * L, w - 2 * C, rh - 0.24f * L, on ? r.ink : kLine);
            p.middle(x + 0.5f * w, yy + 0.32f * L, p.fit(r.a, room - 2 * C), r.ink);
            break;
        case PhoneRow::Draw:
            if (on) p.fill(x, yy, w, rh - 0.12f * L, kPick);
            r.draw(p, x, yy, w, rh, on);
            break;
        }
        if (r.share >= 0) p.bar(x + C, yy + rh - 0.32f * L, room, 0.12f * L, r.share, kBlue);
        yy += rh;
    }
    if (last > 0) {
        const float bh = h * std::fmax((float)(stop - top) / (float)n, 0.06f);
        p.fill(x + w - 2, y + (h - bh) * (float)top / (float)last, 2, bh, kFaint);
    }
    if (turned) *turned = turn;
    return pressed;
}

// ---- digits ---------------------------------------------------------------------------------
float phoneDigits(JobPen& p, float x, float y, float high, const std::string& t, const UiColor& c, bool dry) {
    // Seven strokes: top, right above, right below, bottom, left below, left above, middle.
    static const int kOn[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    const float wide = 0.52f * high, s = std::fmax(0.12f * high, 1.0f), x0 = x;
    for (char ch : t) {
        if (ch >= '0' && ch <= '9') {
            const int on = kOn[ch - '0'];
            const float m = 0.5f * (high - s);
            if (!dry) {
                if (on & 1)  p.fill(x, y, wide, s, c);
                if (on & 2)  p.fill(x + wide - s, y, s, m + s, c);
                if (on & 4)  p.fill(x + wide - s, y + m, s, high - m, c);
                if (on & 8)  p.fill(x, y + high - s, wide, s, c);
                if (on & 16) p.fill(x, y + m, s, high - m, c);
                if (on & 32) p.fill(x, y, s, m + s, c);
                if (on & 64) p.fill(x, y + m, wide, s, c);
            }
            x += wide + 1.3f * s;
        } else if (ch == ':') { if (!dry) { p.fill(x, y + 0.26f * high, s, s, c); p.fill(x, y + 0.64f * high, s, s, c); } x += 2.3f * s; }
        else if (ch == '.') { if (!dry) p.fill(x, y + high - s, s, s, c); x += 2.3f * s; }
        else if (ch == '-') { if (!dry) p.fill(x, y + 0.5f * (high - s), 0.6f * wide, s, c); x += 0.6f * wide + 1.3f * s; }
        else x += 0.5f * wide;
    }
    return x - x0 - (t.empty() ? 0 : 1.3f * s);
}

// ---- small pictures ------------------------------------------------------------------------------
namespace {
void disc(JobPen& p, float cx, float cy, float r, const UiColor& c) {
    const int n = std::min(std::max((int)(r * 0.7f), 5), 14);
    for (int i = 0; i < n; ++i) {
        const float a = -1 + 2 * ((float)i + 0.5f) / (float)n, half = r * std::sqrt(1 - a * a);
        p.fill(cx - half, cy + r * (a - 1.0f / (float)n), 2 * half, 2 * r / (float)n + 0.4f, c);
    }
}
void cloud(JobPen& p, float cx, float cy, float r, const UiColor& c) {
    disc(p, cx - 0.45f * r, cy + 0.10f * r, 0.36f * r, c); disc(p, cx + 0.05f * r, cy - 0.12f * r, 0.48f * r, c); disc(p, cx + 0.52f * r, cy + 0.12f * r, 0.32f * r, c);
    p.fill(cx - 0.45f * r, cy + 0.10f * r, 0.97f * r, 0.34f * r, c);
}
}

void phoneSky(JobPen& p, int sky, bool night, float cx, float cy, float r) {
    const UiColor sun = night ? UiColor(.84f, .87f, .94f, 1) : UiColor(1.0f, .78f, .30f, 1), pale(.72f, .76f, .82f, 1), dark(.45f, .49f, .56f, 1), blue(.42f, .66f, .95f, 1), white(.93f, .95f, .98f, 1);
    if (sky <= 1) {
        const float at = sky ? 0.35f * r : 0;
        disc(p, cx + at, cy - at, 0.52f * r, sun);
        if (!night) for (int i = 0; i < 8; ++i) { const float a = TWO_PI * (float)i / 8, c = std::cos(a), s = std::sin(a); p.stroke(cx + at + 0.66f * r * c, cy - at + 0.66f * r * s, cx + at + 0.9f * r * c, cy - at + 0.9f * r * s, sun, std::fmax(0.09f * r, 1.0f)); }
        if (sky) cloud(p, cx - 0.1f * r, cy + 0.25f * r, 0.85f * r, pale);
        return;
    }
    if (sky == 3) { for (int i = 0; i < 4; ++i) p.fill(cx - (i % 2 ? 0.6f : 0.85f) * r, cy + (-0.6f + 0.38f * (float)i) * r, (i % 2 ? 1.45f : 1.5f) * r, 0.16f * r, pale); return; }
    cloud(p, cx, cy - 0.2f * r, r, sky == 5 || sky == 7 ? dark : pale);
    if (sky == 4 || sky == 5) for (int i = 0; i < 4; ++i) { const float a = cx + (-0.6f + 0.4f * (float)i) * r; p.stroke(a, cy + 0.4f * r, a - 0.14f * r, cy + (i % 2 ? 0.75f : 0.9f) * r, blue, std::fmax(0.08f * r, 1.0f)); }
    if (sky == 5) { p.stroke(cx + 0.1f * r, cy + 0.15f * r, cx - 0.1f * r, cy + 0.5f * r, sun, 0.13f * r); p.stroke(cx - 0.1f * r, cy + 0.5f * r, cx + 0.12f * r, cy + 0.5f * r, sun, 0.13f * r); p.stroke(cx + 0.12f * r, cy + 0.5f * r, cx - 0.06f * r, cy + 0.92f * r, sun, 0.13f * r); }
    if (sky >= 6) for (int i = 0; i < (sky == 7 ? 6 : 4); ++i) { const float a = cx + (-0.6f + (sky == 7 ? 0.24f : 0.4f) * (float)i) * r, b = cy + (i % 2 ? 0.5f : 0.8f) * r; p.fill(a - 0.07f * r, b - 0.07f * r, 0.15f * r, 0.15f * r, white); }
}

void phoneFace(JobPen& p, int who, float x, float y, float s) {
    static const UiColor skin[5] = { { .93f, .78f, .66f, 1 }, { .80f, .60f, .46f, 1 }, { .60f, .42f, .31f, 1 }, { .42f, .29f, .22f, 1 }, { .88f, .70f, .55f, 1 } };
    static const UiColor hair[5] = { { .80f, .80f, .82f, 1 }, { .16f, .13f, .12f, 1 }, { .36f, .24f, .16f, 1 }, { .10f, .10f, .11f, 1 }, { .62f, .35f, .20f, 1 } };
    const PhonePerson& q = phonePeople()[(size_t)who];
    const auto at = [&](float ax, float ay, float w, float h, const UiColor& c) { p.fill(x + ax * s, y + ay * s, w * s, h * s, c); };
    at(0, 0, 1, 1, UiColor(q.colour.r * 0.45f, q.colour.g * 0.45f, q.colour.b * 0.45f, 1));
    at(.16f, .72f, .68f, .28f, q.colour);
    at(.40f, .60f, .20f, .16f, skin[(who * 7 + 3) % 5]);
    at(.29f, .22f, .42f, .44f, skin[(who * 7 + 3) % 5]);
    at(.25f, .14f, .50f, .14f, hair[(who * 3) % 5]);
    if (who % 3 == 0) { at(.22f, .20f, .09f, .36f, hair[(who * 3) % 5]); at(.69f, .20f, .09f, .36f, hair[(who * 3) % 5]); }
    if (who % 4 == 1) { at(.16f, .16f, .68f, .06f, q.colour); at(.28f, .04f, .44f, .14f, q.colour); }        // a hat
    at(.37f, .38f, .07f, .06f, UiColor(.08f, .08f, .10f, 1)); at(.56f, .38f, .07f, .06f, UiColor(.08f, .08f, .10f, 1));
    if (who % 5 == 3) { p.edge(x + .33f * s, y + .34f * s, .15f * s, .14f * s, UiColor(.08f, .08f, .10f, 1)); p.edge(x + .52f * s, y + .34f * s, .15f * s, .14f * s, UiColor(.08f, .08f, .10f, 1)); }
    at(.42f, .54f, .16f, .035f, UiColor(.45f, .20f, .18f, 1));
}

void phoneIcon(JobPen& p, PhoneApp a, float x, float y, float s) {
    static const UiColor back[kPhoneApps] = { { 0, 0, 0, 1 }, { .16f, .50f, .34f, 1 }, { .20f, .56f, .26f, 1 }, { .22f, .42f, .56f, 1 }, { .78f, .58f, .12f, 1 }, { .66f, .22f, .20f, 1 }, { .20f, .44f, .72f, 1 }, { .80f, .78f, .72f, 1 },
                                              { .13f, .30f, .32f, 1 }, { .64f, .34f, .16f, 1 }, { .84f, .74f, .40f, 1 }, { .12f, .12f, .15f, 1 }, { .34f, .34f, .40f, 1 }, { .46f, .52f, .66f, 1 }, { .30f, .20f, .38f, 1 }, { .28f, .31f, .36f, 1 } };
    const UiColor w(.95f, .96f, .98f, 1), k(.08f, .09f, .11f, 1);
    const auto at = [&](float ax, float ay, float ww, float hh, const UiColor& c) { p.fill(x + ax * s, y + ay * s, ww * s, hh * s, c); };
    const auto line = [&](float x0, float y0, float x1, float y1, const UiColor& c, float t) { p.stroke(x + x0 * s, y + y0 * s, x + x1 * s, y + y1 * s, c, t * s); };
    at(0, 0, 1, 1, back[(int)a]);
    switch (a) {
    case PhoneApp::Messages: at(.16f, .22f, .68f, .42f, w); at(.24f, .62f, .14f, .14f, w); for (int i = 0; i < 3; ++i) at(.28f + .18f * (float)i, .39f, .08f, .08f, back[1]); break;
    case PhoneApp::Calls:    at(.20f, .24f, .60f, .16f, w); at(.16f, .34f, .20f, .16f, w); at(.64f, .34f, .20f, .16f, w); at(.28f, .58f, .44f, .22f, w); at(.42f, .62f, .16f, .14f, back[2]); break;
    case PhoneApp::Map:      for (int i = 0; i < 3; ++i) { at(.12f + .29f * (float)i, .12f, .20f, .30f, w); at(.12f + .29f * (float)i, .54f, .20f, .32f, w); } line(.10f, .92f, .92f, .30f, UiColor(.96f, .72f, .30f, 1), .07f); break;
    case PhoneApp::Cab:      at(.10f, .46f, .80f, .24f, w); at(.26f, .28f, .46f, .20f, w); at(.42f, .18f, .16f, .10f, k); at(.20f, .66f, .16f, .16f, k); at(.64f, .66f, .16f, .16f, k); for (int i = 0; i < 6; ++i) at(.14f + .125f * (float)i, i % 2 ? .52f : .57f, .06f, .05f, k); break;
    case PhoneApp::Trains:   at(.24f, .14f, .52f, .60f, w); at(.31f, .24f, .16f, .20f, k); at(.53f, .24f, .16f, .20f, k); at(.31f, .56f, .10f, .08f, back[5]); at(.59f, .56f, .10f, .08f, back[5]); line(.32f, .76f, .18f, .92f, w, .06f); line(.68f, .76f, .82f, .92f, w, .06f); break;
    case PhoneApp::Weather:  phoneSky(p, 1, false, x + .5f * s, y + .5f * s, .40f * s); break;
    case PhoneApp::News:     at(.16f, .14f, .68f, .12f, k); at(.16f, .34f, .30f, .28f, k); for (int i = 0; i < 4; ++i) at(.52f, .34f + .09f * (float)i, .32f, .04f, k); for (int i = 0; i < 3; ++i) at(.16f, .70f + .08f * (float)i, .68f, .04f, k); break;
    case PhoneApp::Bank:     line(.12f, .36f, .5f, .14f, w, .07f); line(.5f, .14f, .88f, .36f, w, .07f); for (int i = 0; i < 4; ++i) at(.18f + .19f * (float)i, .42f, .08f, .30f, w); at(.12f, .76f, .76f, .09f, w); break;
    case PhoneApp::Shop:     at(.20f, .36f, .60f, .48f, w); line(.36f, .38f, .36f, .20f, w, .06f); line(.36f, .20f, .64f, .20f, w, .06f); line(.64f, .20f, .64f, .38f, w, .06f); at(.34f, .50f, .32f, .05f, back[9]); break;
    case PhoneApp::Notes:    for (int i = 0; i < 5; ++i) at(.18f, .22f + .13f * (float)i, i == 4 ? .34f : .64f, .05f, k); break;
    case PhoneApp::Clock:    disc(p, x + .5f * s, y + .5f * s, .38f * s, w); line(.5f, .5f, .5f, .20f, k, .06f); line(.5f, .5f, .66f, .60f, k, .06f); break;
    case PhoneApp::Camera:   at(.12f, .30f, .76f, .46f, w); at(.34f, .22f, .22f, .10f, w); disc(p, x + .5f * s, y + .53f * s, .18f * s, k); disc(p, x + .5f * s, y + .53f * s, .09f * s, back[6]); break;
    case PhoneApp::Ledge:    at(.06f, .72f, .88f, .16f, UiColor(.72f, .66f, .58f, 1)); at(.30f, .44f, .36f, .20f, w); at(.56f, .30f, .16f, .18f, w); at(.72f, .36f, .10f, .05f, UiColor(.96f, .62f, .25f, 1)); at(.40f, .62f, .04f, .10f, k); at(.52f, .62f, .04f, .10f, k); break;
    case PhoneApp::Rounds:   for (int i = 0; i < 9; ++i) disc(p, x + (.22f + .28f * (float)(i % 3)) * s, y + (.22f + .28f * (float)(i / 3)) * s, .11f * s, i == 4 ? UiColor(.96f, .72f, .30f, 1) : w); break;
    case PhoneApp::Settings: for (int i = 0; i < 3; ++i) { at(.16f, .26f + .22f * (float)i, .68f, .06f, w); at(.24f + .20f * (float)((i * 2) % 3), .20f + .22f * (float)i, .10f, .18f, UiColor(.96f, .72f, .30f, 1)); } break;
    default: break;
    }
}

} // namespace pm
