// PhoneAppsPen.cpp - rows of a page, and everything drawn out of rectangles. See PhoneAppsPen.h.
#include "PhoneAppsPen.h"

namespace pm {
using namespace phoneink;

// ---- rows -------------------------------------------------------------------------------
void PhonePage::head(const std::string& t) { PhoneRow r; r.a = phrase(t); r.ink = kGold; r.lines = 1.75f; r.font = UiFont::Caption; rows.push_back(r); }
void PhonePage::gap(float lines) { PhoneRow r; r.lines = lines; rows.push_back(r); }
void PhonePage::text(const std::string& t, const UiColor& c, UiFont f) {
    size_t at = 0;
    while (at <= t.size()) {                                // a line feed in it is a new paragraph
        const size_t end = std::min(t.find('\n', at), t.size());
        for (const std::wstring& l : p.wrap(t.substr(at, end - at), room(), 60, f)) { PhoneRow r; r.a = l; r.ink = c; r.font = f; r.lines = 1.15f * p.ui.lineHeight(f) / p.line; rows.push_back(r); }
        at = end + 1;
        if (at <= t.size()) gap(0.5f);
    }
}
void PhonePage::pair(int id, const std::string& a, const std::string& b, const UiColor& side) {
    PhoneRow r; r.kind = PhoneRow::Pair; r.a = phrase(a); r.b = phrase(b); r.id = id; r.side = side; r.lines = id < 0 ? 1.55f : 1.95f;
    rows.push_back(r);
}
void PhonePage::two(int id, const std::string& a, const std::string& under, const std::string& b, const UiColor& side) {
    PhoneRow r; r.kind = PhoneRow::Two; r.a = phrase(a); r.b = phrase(b); r.c = phrase(under); r.id = id; r.side = side; r.lines = 2.75f;
    rows.push_back(r);
}
void PhonePage::button(int id, const std::string& t, const UiColor& c) { PhoneRow r; r.kind = PhoneRow::Button; r.a = phrase(t); r.ink = c; r.id = id; r.lines = 2.1f; rows.push_back(r); }
void PhonePage::change(int id, const std::string& a, const std::string& b) { pair(id, a, b, kInk); rows.back().adjust = true; }
void PhonePage::draw(float lines, std::function<void(PagePen&, float, float, float, float, bool)> f, int id) { PhoneRow r; r.kind = PhoneRow::Draw; r.lines = lines; r.draw = std::move(f); r.id = id; rows.push_back(r); }
void PhonePage::bubble(const std::string& t, bool mine) {
    const std::vector<std::wstring> l = p.wrap(t, 0.80f * w - 2.0f * p.u(11.0f), 40);
    float wide = 0;
    for (const std::wstring& s : l) wide = std::max(wide, p.width(s));
    for (size_t i = 0; i < l.size(); ++i) {
        PhoneRow r; r.a = l[i]; r.bubble = mine ? 1 : -1; r.bubbleWide = wide; r.first = i == 0; r.last = i + 1 == l.size(); r.lines = 1.15f + 0.32f * (float)((int)r.first + (int)r.last);
        rows.push_back(r);
    }
    gap(0.4f);
}

int PhonePage::show(int* turned) {
    const DevUIInput& u = in.ui;
    const float L = p.line;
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
        const float in_ = p.u(8.0f), m = margin(), round = p.u(8.0f), left = x + m, right = x + w - m, inside = right - left;
        const look::Box b{ x + in_, yy, w - 2 * in_, rh - p.u(5.0f) };
        switch (r.kind) {
        case PhoneRow::Text:
            if (r.bubble) {
                // Its lines are rows of their own, so that a long letter can be scrolled through.
                const float pad = p.u(11.0f), bw = r.bubbleWide + 2 * pad, bx = r.bubble > 0 ? x + w - in_ - bw : x + in_, k = p.u(12.0f);
                const UiColor ground = r.bubble > 0 ? UiColor(0.270f, 0.205f, 0.095f, 1) : kCard;
                p.ui.clipTo(x, yy, w, rh + 0.5f);
                p.ui.fillRound(bx, yy - (r.first ? 0 : 2 * k), bw, rh + 0.5f + (r.first ? 0 : 2 * k) + (r.last ? 0 : 2 * k), k, ground);
                p.ui.noClip();
                p.text(bx + pad, yy + (r.first ? 0.32f : 0.0f) * L + 0.075f * L, r.a, r.ink);
            } else p.text(left, yy + (r.font == UiFont::Caption ? 0.78f : 0.5f) * (rh - p.ui.lineHeight(r.font)), r.a, r.ink, inside + p.u(4.0f), r.font);
            break;
        case PhoneRow::Pair:
        case PhoneRow::Two: {
            const bool two = r.kind == PhoneRow::Two;
            const bool card = r.id >= 0 || two;
            const float left = card ? b.x + p.u(13.0f) : x + m, right = card ? b.x + b.w - p.u(12.0f) : x + w - m, inside = right - left;
            if (card) p.q.fill(b, kCard, round); else p.q.fill({ left, yy + rh - p.u(2.0f), inside, p.q.hair() }, kLine);
            if (on) p.q.lampRow(b, 1.0f);
            const float mid = card ? yy + 0.5f * b.h : yy + 0.5f * (rh - p.u(2.0f)), low = p.ui.lineHeight(UiFont::Caption);
            const float base = two ? mid - 0.5f * (L + low) : mid - 0.5f * L, side = r.adjust ? p.q.markSize() + p.u(3.0f) : 0.0f;
            const std::wstring say = p.fit(r.b, 0.70f * inside - 2 * side);
            const float sayW = p.width(say);
            p.right(right - side, base, say, r.side);
            if (r.adjust) {
                const UiColor c = on ? kGold : kFaint;
                p.q.mark(uimark::Right, right - p.q.markSize(), mid - 0.5f * p.q.markSize(), c);
                p.q.mark(uimark::Left, right - side - sayW - side, mid - 0.5f * p.q.markSize(), c);
            }
            const UiColor name = r.id < 0 && !two ? kDim : r.ink;
            p.text(left, base, r.a, name, inside - (say.empty() ? 0.0f : sayW + 2 * side + p.u(10.0f)), two ? UiFont::TextStrong : UiFont::Text);
            if (two) p.text(left, base + L, r.c, kDim, inside, UiFont::Caption);
            if (r.share >= 0) p.bar(left, yy + b.h - p.u(4.0f), inside, p.u(2.5f), r.share, kGold);
            break;
        }
        case PhoneRow::Button: {
            p.q.fill(b, on ? r.ink : kCard, round);
            if (!on) p.q.outline(b, look::faded(r.ink, 0.35f), round, p.q.hair());
            p.q.inBox(UiFont::TextStrong, b, p.fit(r.a, inside, UiFont::TextStrong), on ? onTop(r.ink) : r.ink);
            break;
        }
        case PhoneRow::Draw:
            if (r.id >= 0) { p.q.fill(b, kCard, round); if (on) p.q.lampRow(b, 1.0f); }
            r.draw(p, x, yy, w, rh, on);
            break;
        }
        yy += rh;
    }
    if (last > 0) p.q.scroll({ x + w - p.u(4.0f), y, p.u(2.5f), h }, (float)top / (float)last, (float)(stop - top) / (float)n);
    if (turned) *turned = turn;
    return pressed;
}

// ---- small pictures ------------------------------------------------------------------------------
namespace {
void disc(PagePen& p, float cx, float cy, float r, const UiColor& c) { p.disc(cx, cy, r, c); }
void cloud(PagePen& p, float cx, float cy, float r, const UiColor& c) {
    disc(p, cx - 0.45f * r, cy + 0.12f * r, 0.32f * r, c); disc(p, cx + 0.05f * r, cy - 0.10f * r, 0.46f * r, c); disc(p, cx + 0.52f * r, cy + 0.14f * r, 0.30f * r, c);
    p.ui.fillRound(cx - 0.77f * r, cy + 0.02f * r, 1.59f * r, 0.42f * r, 0.21f * r, c);
}
float roll(uint32_t& s) { s = s * 1664525u + 1013904223u; return (float)(s >> 8) / 16777216.0f; }
}

void phoneCity(PagePen& p, int paper, float hour, float x, float y, float w, float h) {
    static const UiColor sky[6][2] = { { { .030f, .050f, .100f }, { .170f, .270f, .430f } }, { { .085f, .035f, .045f }, { .480f, .220f, .160f } }, { { .020f, .070f, .075f }, { .130f, .400f, .360f } },
                                       { { .065f, .045f, .035f }, { .620f, .400f, .150f } }, { { .055f, .060f, .072f }, { .300f, .330f, .380f } }, { { .055f, .030f, .095f }, { .430f, .190f, .460f } } };
    const UiColor *c = sky[std::min(std::max(paper, 0), 5)];
    const float dark = saturate(std::fabs(hour - 13.0f) / 6.0f - 0.35f);         // at noon the glow stands higher
    const float r = p.u(22.0f), low = 0.10f * h;
    p.ui.fillRound(x, y, w, h, r, c[0]);
    p.ui.fillFade(x, y + (0.18f + 0.22f * dark) * h, w, (0.72f - 0.22f * dark) * h, look::faded(c[1], 0.0f), look::faded(c[1], 0.62f), true);
    const float ground = y + h - low;
    uint32_t seed = 77u + (uint32_t)paper * 131u;
    p.ui.clipTo(x, y, w, h - low);
    for (int layer = 0; layer < 2; ++layer) {
        const UiColor wall = look::mixed(c[0], c[1], layer ? 0.06f : 0.34f);
        const int n = layer ? 9 : 13;
        float at = x - 0.02f * w;
        for (int i = 0; i < n; ++i) {
            const float bw = w / (float)n * (0.80f + 0.42f * roll(seed)), bh = h * (layer ? 0.05f + 0.15f * roll(seed) : 0.13f + 0.20f * roll(seed)), top = ground - bh;
            p.ui.fillRect(at, top, bw + 0.5f, bh, wall);
            const float k = roll(seed);
            if (k < 0.25f) p.ui.fillRect(at + 0.46f * bw, top - 0.028f * h, std::max(1.0f, 0.03f * bw), 0.028f * h, wall);                                   // a mast
            else if (k < 0.5f) { p.ui.fillRect(at + 0.24f * bw, top - 0.007f * h, 0.36f * bw, 0.008f * h, wall); p.ui.fillRound(at + 0.26f * bw, top - 0.024f * h, 0.32f * bw, 0.018f * h, 0.05f * bw, wall); }      // a water tank
            if (layer) {
                const float ww = p.u(2.0f), gap = p.u(7.0f);
                for (float wy = top + gap; wy < ground - gap; wy += gap) for (float wx = at + 0.7f * gap; wx < at + bw - gap; wx += gap)
                    if (roll(seed) < 0.12f + 0.26f * dark) p.ui.fillRect(wx, wy, ww, ww * 1.3f, UiColor(1.0f, 0.80f, 0.45f, 0.14f + 0.26f * roll(seed)));
            }
            at += bw;
        }
    }
    p.ui.noClip();
}

void phoneSky(PagePen& p, int sky, bool night, float cx, float cy, float r) {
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

void phoneFace(PagePen& p, int who, float x, float y, float s) {
    const PhonePerson& q = phonePeople()[(size_t)who];
    const look::Box b{ x, y, s, s };
    const UiColor bright(std::min(q.colour.r * 1.15f + 0.12f, 1.0f), std::min(q.colour.g * 1.15f + 0.12f, 1.0f), std::min(q.colour.b * 1.15f + 0.12f, 1.0f));
    p.q.fill(b, UiColor(q.colour.r * 0.42f, q.colour.g * 0.42f, q.colour.b * 0.42f, 1), 0.5f * s);
    p.q.outline(b, look::faded(bright, 0.75f), 0.5f * s, std::max(p.u(1.5f), 1.0f));
    std::wstring two;
    const std::wstring name = phrase(q.name);
    for (size_t i = 0; i < name.size(); ++i) if ((i == 0 || name[i - 1] == L' ') && ((name[i] >= L'A' && name[i] <= L'Z') || (name[i] >= 0x410 && name[i] <= 0x42F)) && two.size() < 2) two += name[i];
    if (q.name == std::string("Unknown number")) p.q.markIn(uimark::Person, b, bright, s > p.u(60.0f));
    else p.q.inBox(s > p.u(60.0f) ? UiFont::Head : s > p.u(30.0f) ? UiFont::TextStrong : UiFont::Caption, b, two, bright);
}

wchar_t phoneMark(PhoneApp a) {
    static const wchar_t m[kPhoneApps] = { uimark::Home, uimark::Talk, uimark::Call, uimark::Map, uimark::Cab, uimark::Train, uimark::Cloud, uimark::Paper, uimark::Bank, uimark::Bag, uimark::Note, uimark::Clock, uimark::Camera, uimark::Bird, uimark::Watch, uimark::Sliders };
    return m[(int)a];
}
UiColor phoneTone(PhoneApp a) {
    static const UiColor t[kPhoneApps] = { { .30f, .33f, .38f }, { .20f, .52f, .37f }, { .23f, .56f, .30f }, { .22f, .44f, .58f }, { .80f, .58f, .14f }, { .66f, .26f, .23f }, { .26f, .48f, .72f }, { .58f, .52f, .42f },
                                           { .15f, .40f, .42f }, { .68f, .38f, .18f }, { .70f, .58f, .26f }, { .25f, .27f, .34f }, { .40f, .40f, .48f }, { .42f, .46f, .66f }, { .44f, .30f, .54f }, { .33f, .37f, .43f } };
    return t[(int)a];
}
void phoneIcon(PagePen& p, PhoneApp a, float x, float y, float s) {
    const UiColor t = phoneTone(a), up(std::min(t.r * 1.16f, 1.0f), std::min(t.g * 1.16f, 1.0f), std::min(t.b * 1.16f, 1.0f)), down(t.r * 0.66f, t.g * 0.66f, t.b * 0.66f);
    const look::Box b{ x, y, s, s };
    p.q.fade(b, up, down, true, 0.27f * s);
    p.q.outline(b, UiColor(1, 1, 1, 0.14f), 0.27f * s, p.q.hair());
    p.q.markIn(phoneMark(a), b, UiColor(1.0f, 0.99f, 0.96f), s > p.q.markSize(true) + p.u(10.0f));
}

} // namespace pm
