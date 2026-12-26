// HudDraw.cpp - the screen during play. See Hud.h for what is on it, Look.h for how it looks.
//
// Where you are at the top left, what to do next in the middle of the top, what you
// have and are at on the right. Around you and how you are at the bottom left, what
// can be done here in the middle, the machine in your hands at the bottom right.
#include "Hud.h"
#include <cmath>
#include <cwchar>
#include "Look.h"
#include "PagePen.h"

namespace pm {
using namespace look;
namespace {
std::wstring metres(float d) {
    wchar_t t[24];
    if (d >= 1000.0f) std::swprintf(t, 24, L"%.1f km", d * 0.001f);
    else std::swprintf(t, 24, L"%.0f m", std::floor(d / 10.0f + 0.5f) * 10.0f);
    return say(t);
}
std::wstring dollars(int n) {
    std::wstring t = std::to_wstring(std::abs(n));
    for (int i = (int)t.size() - 3; i > 0; i -= 3) t.insert((size_t)i, L",");
    return (n < 0 ? L"-$" : L"$") + t;
}

void crosshair(const Pen& p, const HudLayout& L, const HudFeed& in) {
    if (L.showCrosshair) {
        const float g = L.crosshairPx, t = p.u(L.tickLen), th = std::max(p.u(1.8f), 1.0f), o = std::max(p.u(1.0f), 1.0f);
        const UiColor c = in.empty ? kBad : kInk;
        const Box tick[5] = { { L.cx - g - t, L.cy - 0.5f * th, t, th }, { L.cx + g, L.cy - 0.5f * th, t, th },
                              { L.cx - 0.5f * th, L.cy - g - t, th, t }, { L.cx - 0.5f * th, L.cy + g, th, t },
                              { L.cx - 0.6f * th, L.cy - 0.6f * th, 1.2f * th, 1.2f * th } };
        // Dark round the light: seen on snow and at night alike.
        for (const Box& b : tick) p.fill({ b.x - o, b.y - o, b.w + 2 * o, b.h + 2 * o }, UiColor(0, 0, 0, 0.45f), o + 0.5f * th);
        for (const Box& b : tick) p.fill(b, c, 0.5f * th);
    }
    if (L.hitmark > 0.01f) {
        const float r = p.u(8.0f + 3.0f * L.hitmark), i = 0.42f * r;
        for (int pass = 0; pass < 2; ++pass) {
            const UiColor c = faded(pass ? (L.hitHead ? kLamp : kInk) : UiColor(0, 0, 0, 0.5f), L.hitmark);
            for (int k = 0; k < 4; ++k) {
                const float sx = k & 1 ? 1.0f : -1.0f, sy = k & 2 ? 1.0f : -1.0f;
                p.ui.line2(L.cx + sx * r, L.cy + sy * r, L.cx + sx * i, L.cy + sy * i, c, p.u(pass ? 2.0f : 4.0f));
            }
        }
    }
}

// Red from the edges inward: where one looks stays clear.
void hurt(const Pen& p, float amount) {
    if (amount <= 0.01f) return;
    const float w = p.ui.viewW(), h = p.ui.viewH(), a = 0.24f * w, b = 0.26f * h;
    const UiColor c(0.62f, 0.05f, 0.03f, 0.55f * amount), none(c.r, c.g, c.b, 0.0f);
    p.fade({ 0, 0, a, h }, c, none);
    p.fade({ w - a, 0, a, h }, none, c);
    p.fade({ 0, 0, w, b }, c, none, true);
    p.fade({ 0, h - b, w, b }, none, c, true);
}

void place(const Pen& p0, const HudLayout& L, const HudFeed& in, const std::vector<std::wstring>& status) {
    Pen p = p0;
    const float x = p.u(kEdge);
    if (L.place[0] || in.clockHours >= 0.0f) {
        p.show = L.placeShow;
        const std::wstring where = say(L.place), town = say(widen(in.district));
        const float head = where.empty() ? 0.0f : p.line(UiFont::Head);
        float y = p.stack(DevUI::Dock::TopLeft, head + p.line(UiFont::Text), 9.0f), at = x;
        p.shade({ x, y, std::max(p.width(UiFont::Head, where), p.width(UiFont::Text, town) + p.u(52.0f)), head + p.line(UiFont::Text) });
        if (head > 0.0f) p.text(UiFont::Head, x, y, where, kInk, kOnStreet);
        y += head;
        if (in.clockHours >= 0.0f) {
            wchar_t t[16];
            const int m = (int)(in.clockHours * 60.0f) % 1440;
            std::swprintf(t, 16, L"%02d:%02d", m / 60, m % 60);
            p.text(UiFont::TextStrong, at, y, t, kInk, kOnStreet);
            at += p.width(UiFont::TextStrong, t) + p.u(9.0f);
        }
        p.text(UiFont::Text, at, y, town, kPlain, kOnStreet);
    }
    p.show = 1.0f;
    for (const std::wstring& t : status) {
        const Flow f = p.flow(UiFont::Text, t, 0.30f * p.ui.viewW(), 2);
        p.draw(f, x, p.stack(DevUI::Dock::TopLeft, f.high(), 3.0f), kInk, kOnStreet);
    }
}

void police(const Pen& p, const HudLayout& L, float time) {
    // A light bar with a lamp for each step of trouble: it turns while they see you,
    // glows while they look, and runs down as you get away.
    const float w = p.u(26.0f), h = p.u(6.0f), gap = p.u(5.0f), all = 5.0f * w + 4.0f * gap, x = L.cx - 0.5f * all;
    const std::wstring words = say(L.wanted);
    const float tall = h + p.u(5.0f) + p.line(UiFont::TextStrong), y = p.stack(DevUI::Dock::Top, tall, 10.0f);
    const UiColor red(1.0f, 0.27f, 0.22f), blue(0.32f, 0.56f, 1.0f);
    const bool losing = L.lose01 > 0.02f && !L.wantedSeen;
    for (int i = 0; i < 5; ++i) {
        const Box b{ x + (float)i * (w + gap), y, w, h };
        p.fill({ b.x - 1, b.y - 1, b.w + 2, b.h + 2 }, UiColor(0.02f, 0.03f, 0.05f, 0.55f), 0.5f * h + 1);
        if (i >= L.stars) continue;
        UiColor c = i % 2 ? blue : red;
        float lit = 1.0f;
        if (L.wantedSeen) lit = 0.35f + 0.65f * (std::fmod(time * 2.6f + (i % 2 ? 0.5f : 0.0f), 1.0f) < 0.5f ? 1.0f : 0.0f);
        else { c = mixed(c, kInk, 0.55f); lit = 0.85f; }
        if (i == L.stars - 1) lit = std::max(lit, L.starFlash);
        // The last lamp drains.
        const float part = losing && i == L.stars - 1 ? 1.0f - L.lose01 : 1.0f;
        if (L.wantedSeen && lit > 0.5f) p.soft({ b.x - p.u(2), b.y - p.u(2), b.w + p.u(4), b.h + p.u(4) }, 0.5f * h, p.u(12.0f), faded(c, 0.55f));
        if (part > 0.03f) p.fill({ b.x, b.y, std::max(b.w * part, h), h }, faded(c, lit), 0.5f * h);
    }
    if (!L.wantedBusted && !L.wantedWasted) p.middle(UiFont::TextStrong, L.cx, y + h + p.u(5.0f), words, L.wantedSeen ? kInk : kPlain, kOnStreet);
}

void way(const Pen& p, const HudFeed& in, float cx) {
    // Near the turn it says all of it; on the long way there only how far.
    const bool turn = in.turnSide != 0, near_ = turn && in.turnDistance < 260.0f;
    const std::wstring left = metres(in.navLeft), first = near_ ? metres(in.turnDistance) : left;
    const std::wstring second = !near_ ? L"" : in.turnOnto && in.turnOnto[0] ? p.fit(UiFont::Text, say(widen(in.turnOnto)), 0.24f * p.ui.viewW())
                              : say(in.turnSide < 0 ? L"Turn left" : L"Turn right");
    const float pad = p.u(13.0f), icon = p.markSize(near_), gap = p.u(11.0f);
    const UiFont big = near_ ? UiFont::Head : UiFont::TextStrong;
    float w = pad + icon + gap + p.width(big, first) + pad;
    const float rest = near_ ? p.u(12.0f) + p.width(UiFont::Text, second) + p.u(16.0f) + p.width(UiFont::Text, left) : 0.0f;
    w += rest;
    const float h = p.u(near_ ? 44.0f : 32.0f), y = p.stack(DevUI::Dock::Top, h);
    const Box b{ cx - 0.5f * w, y, w, h };
    p.glass(b, kPlate, 0.5f * h / p.s);
    float x = b.x + pad;
    p.mark(near_ ? (in.turnSide < 0 ? uimark::TurnLeft : uimark::TurnRight) : uimark::Straight, x, y + 0.5f * (h - icon), kWay, near_);
    x += icon + gap;
    p.text(big, x, y + 0.5f * (h - p.line(big)), first, kInk);
    if (!near_) return;
    x += p.width(big, first) + p.u(12.0f);
    const float ty = y + 0.5f * (h - p.line(UiFont::Text));
    p.text(UiFont::Text, x, ty, second, kInk);
    x += p.width(UiFont::Text, second) + p.u(8.0f);
    p.fill({ x, y + 0.3f * h, p.hair(), 0.4f * h }, kLine);
    p.text(UiFont::Text, x + p.u(8.0f), ty, left, kSoft);
}

void money(const Pen& p0, const HudLayout& L) {
    if (L.moneyShow <= 0.01f && L.deltaShow <= 0.01f) return;
    Pen p = p0;
    p.show = std::max(L.moneyShow, L.deltaShow);
    const float r = p.ui.viewW() - p.u(kEdge), h = p.line(UiFont::Head), y = p.u(kEdge) + p.ui.dock(DevUI::Dock::TopRight);
    // The room comes and goes with it.
    p.ui.dock(DevUI::Dock::TopRight) += (h + p.u(12.0f)) * p.show;
    const std::wstring t = dollars(L.money);
    p.shade({ r - p.width(UiFont::Head, t), y, p.width(UiFont::Head, t), h });
    p.right(UiFont::Head, r, y, t, kInk, kOnStreet);
    if (L.deltaShow > 0.01f)
        p.right(UiFont::TextStrong, r - p.width(UiFont::Head, t) - p.u(12.0f), y + 0.5f * (h - p.line(UiFont::TextStrong)),
                (L.moneyDelta > 0 ? L"+" : L"") + dollars(L.moneyDelta), faded(L.moneyDelta > 0 ? kGood : kBad, L.deltaShow), kOnStreet);
}

void health(const Pen& p0, const HudLayout& L, const HudFeed& in) {
    if (!L.showHealth || L.healthShow <= 0.01f) return;
    Pen p = p0;
    p.show = L.healthShow;
    const float h = p.u(5.0f), y = p.ui.viewH() - p.u(kEdge) - h, x = p.u(kEdge);
    const bool low = L.health01 < 0.28f;
    if (in.mapSide > 0.0f) { p.meter({ x, y, in.mapSide, h }, L.health01, low ? kBad : kInk, 1.0f); return; }
    const float icon = p.markSize();
    p.mark(uimark::Heart, x, y + 0.5f * (h - icon), low ? kBad : kInk, false, kOnStreet);
    p.meter({ x + icon + p.u(8.0f), y, p.u(150.0f), h }, L.health01, low ? kBad : kInk, 1.0f);
}

void weapon(const Pen& p, const HudLayout& L, const HudFeed& in) {
    const float r = p.ui.viewW() - p.u(kEdge), h = p.line(UiFont::Figure) * 0.86f;
    const float y = p.stack(DevUI::Dock::BottomRight, h + p.line(UiFont::Text));
    std::wstring name = say(widen(in.weaponName));
    if (!name.empty() && in.modeName && in.modeName[0]) name += L" \u00B7 " + say(widen(in.modeName));
    p.right(UiFont::Text, r, y, capital(name), kPlain, kOnStreet);
    const float fy = y + p.line(UiFont::Text) - 0.07f * p.line(UiFont::Figure);
    if (in.reloading) { p.right(UiFont::Head, r, fy + 0.5f * (h - p.line(UiFont::Head)), say(L.ammo), kLamp, kOnStreet); return; }
    const std::wstring rest = L"/ " + std::to_wstring(in.reserve);
    p.right(UiFont::Head, r, fy + p.line(UiFont::Figure) * 0.80f - p.line(UiFont::Head) * 0.80f, rest, kPlain, kOnStreet);
    p.right(UiFont::Figure, r - p.width(UiFont::Head, rest) - p.u(8.0f), fy, std::to_wstring(in.empty ? 0 : in.ammo), in.empty ? kBad : kInk, kOnStreet);
}

void car(const Pen& p, const HudLayout& L, const HudFeed& in) {
    const float r = p.ui.viewW() - p.u(kEdge), w = p.u(168.0f), x = r - w, fh = p.line(UiFont::Figure), bar = p.u(4.0f);
    const float y = p.stack(DevUI::Dock::BottomRight, 0.86f * fh + p.u(6.0f) + bar);
    const float base = y + 0.80f * fh - 0.07f * fh;
    const std::wstring unit = say(in.miles ? L"mph" : L"km/h");
    p.right(UiFont::Text, r, base - 0.80f * p.line(UiFont::Text), unit, kPlain, kOnStreet);
    p.right(UiFont::Figure, r - p.width(UiFont::Text, unit) - p.u(8.0f), y - 0.07f * fh, L.speedo, kInk, kOnStreet);
    p.text(UiFont::Head, x, base - 0.80f * p.line(UiFont::Head), L.gear, L.rpm01 > 0.86f ? kBad : kPlain, kOnStreet);
    // The engine, and where it should not be.
    const float by = y + 0.86f * fh + p.u(6.0f);
    p.meter({ x, by, w, bar }, L.rpm01, L.rpm01 > 0.86f ? kBad : kInk, 1.0f);
    p.fill({ x + 0.86f * w, by + bar + p.u(2.0f), 0.14f * w, std::max(p.u(1.5f), 1.0f) }, faded(kBad, 0.9f));
    // A lamp is there when it is lit.
    const wchar_t* const name[3] = { L"ABS", L"TCS", L"ESC" };
    const bool lit[3] = { L.absOn, L.tcsOn, L.escOn };
    float lx = r;
    const bool any = lit[0] || lit[1] || lit[2];
    if (!any && in.wreck <= 0.15f) return;
    const float ly = p.stack(DevUI::Dock::BottomRight, p.capHeight());
    for (int i = 2; i >= 0; --i) if (lit[i]) { lx -= p.capWidth(name[i]); p.cap(lx, ly, name[i], Cap::Lit); lx -= p.u(5.0f); }
    if (in.wreck > 0.15f) {
        wchar_t t[16];
        std::swprintf(t, 16, L"%.0f%%", in.wreck * 100.0f);
        lx -= p.width(UiFont::TextStrong, t);
        p.text(UiFont::TextStrong, lx, ly + 0.5f * (p.capHeight() - p.line(UiFont::TextStrong)), t, kBad, kOnStreet);
        p.mark(uimark::Wrench, lx - p.markSize() - p.u(5.0f), ly + 0.5f * (p.capHeight() - p.markSize()), kBad, false, kOnStreet);
    }
}
}

void Hud::paint(DevUI& ui) const {
    const HudLayout& L = m_lay;
    Pen p(ui);
    hurt(p, std::max(L.flash, L.health01 < 0.28f ? 0.35f + 0.10f * std::sin(m_time * 4.0f) : 0.0f));
    crosshair(p, L, m_in);

    // What the game has to say: with a key in it it is something to do here, and stands
    // in the middle below; without, it is how things are, and stands under the place.
    std::vector<std::wstring> status;
    std::vector<std::vector<PromptPart>> doing;
    if (L.online[0]) for (const PromptPart& q : promptOf(L.online)) status.push_back(q.text);
    for (int i = 0; i < m_in.noteCount; ++i) {
        std::vector<PromptPart> q = promptOf(widen(m_in.notes[i]).c_str());
        for (PromptPart& t : q) t.text = phrase(t.text);
        if (hasKey(q)) doing.push_back(q);
        else for (const PromptPart& t : q) status.push_back(t.text);
    }
    place(p, L, m_in, status);
    if (L.showWanted) police(p, L, m_time);
    if (m_in.navOn) way(p, m_in, L.cx);
    if (m_in.moneyOn) money(p, L);
    health(p, L, m_in);
    if (L.showSpeedo) car(p, L, m_in); else if (L.showAmmo) weapon(p, L, m_in);
    auto offer = [&](const std::vector<PromptPart>& q, float show) {
        Pen k = p;
        k.show = show;
        k.offer(q);
    };
    for (const auto& q : doing) offer(q, 1.0f);
    if (L.prompt > 0.02f && L.promptText[0]) offer(promptOf(L.promptText), L.prompt);

    if (L.wantedBusted) {
        p.fill({ 0, 0, ui.viewW(), ui.viewH() }, UiColor(0.02f, 0.03f, 0.05f, 0.35f));
        p.middle(UiFont::Display, L.cx, 0.40f * ui.viewH(), say(L.wanted), kInk, kOnStreet);
    }
}

} // namespace pm
