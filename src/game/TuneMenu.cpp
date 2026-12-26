#include "TuneMenu.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cwchar>

namespace pm {
namespace {

const UiColor kInk(0.94f, 0.96f, 0.98f), kDim(0.60f, 0.66f, 0.74f), kGold(0.96f, 0.68f, 0.26f);
const UiColor kGood(0.47f, 0.80f, 0.52f), kBad(0.93f, 0.42f, 0.34f), kRow(0.045f, 0.058f, 0.080f, 0.88f), kRowOn(0.13f, 0.17f, 0.24f, 0.96f);

UiColor faded(UiColor c, float a) { c.a *= a; return c; }
std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
std::wstring money(int n) { return (n < 0 ? L"-$" : L"$") + std::to_wstring(std::abs(n)); }
std::wstring number(float v, int digits) { wchar_t t[32]; std::swprintf(t, 32, L"%.*f", digits, (double)v); return t; }
std::wstring fitted(const DevUI& ui, std::wstring t, float most) {
    if (ui.measureText(t.c_str()) <= most) return t;
    while (t.size() > 1 && ui.measureText((t + L"..").c_str()) > most) t.pop_back();
    return t + L"..";
}

// The rest of what is felt at the wheel, below the part's own indicator.
struct Line { const wchar_t* name; const wchar_t* unit; float CarSheet::*v; int digits; bool less; };
const Line kLines[] = {
    { L"0 - 100 km/h", L"s", &CarSheet::sprint, 1, true },
    { L"Top speed", L"km/h", &CarSheet::top, 0, false },
    { L"Stop from 100", L"m", &CarSheet::stop, 1, true },
    { L"Grip in a corner", L"g", &CarSheet::grip, 2, false },
    { L"Lean at half a g", L"deg", &CarSheet::roll, 1, true },
    { L"Weight", L"kg", &CarSheet::mass, 0, true },
};

} // namespace

void TuneMenu::open(const std::string& car, const CarSetup& stock, bool own) {
    if (m_run.valid()) m_run.wait();
    m_run = {};
    if (car != m_car) m_sheets.clear();
    m_car = car;
    m_stock = stock;
    m_own = own;
    m_open = true;
    m_row = 0;
    m_age = 99.0f;
    m_change = 0;
    m_said.clear();
}

TuneMenu::Act TuneMenu::step(const CarSetup& stock, TuneSet& parts, TunePart p, int by, int cash) {
    Act a;
    const int now = parts.on.at(p), to = now + by;
    if (to < 0 || to > kTuneSteps) return a;
    if (to > parts.owned.at(p)) {
        const int price = tunePrice(stock, p, to);
        if (price > cash) return a;
        a.cash = -price;
        parts.owned.set(p, to);
    }
    parts.on.set(p, to);
    a.changed = true;
    return a;
}

const CarSheet* TuneMenu::sheet(const CarTune& t) const {
    const auto i = m_sheets.find(t.text());
    return i == m_sheets.end() ? nullptr : &i->second;
}

CarTune TuneMenu::next(const TuneSet& parts) const {
    CarTune t = parts.on;
    t.set((TunePart)m_row, t.at((TunePart)m_row) + 1);
    return t;
}

// One test drive at a time, beside the game.
void TuneMenu::work(const TuneSet& parts, bool wait) {
    for (;;) {
        if (m_run.valid()) {
            if (!wait && m_run.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
            m_sheets[m_runFor] = m_run.get();
        }
        const CarTune want[3] = { CarTune(), parts.on, next(parts) };
        const CarTune* t = nullptr;
        for (const CarTune& w : want) if (!t && !sheet(w)) t = &w;
        if (!t) return;
        const CarSheet* stock = sheet(CarTune());
        m_runFor = t->text();
        m_run = std::async(std::launch::async, [s = tunedSetup(m_stock, *t), from = stock ? stock->from : 0.0f] { return carSheet(s, from); });
        if (!wait) return;
    }
}
void TuneMenu::settle(const TuneSet& parts) { work(parts, true); }

TuneMenu::Page TuneMenu::page(float w, float h, const DevUI& ui) const {
    Page p;
    p.s = std::max(ui.scale(), .75f);
    p.line = ui.lineHeight();
    const float pad = 18.0f * p.s, wide_ = std::min(w * .92f, 1120.0f * p.s), high = std::min(h * .88f, std::max(600.0f * p.s, 25.0f * p.line));
    p.all = { .5f * (w - wide_), .5f * (h - high), wide_, high };
    const float top = p.all.y + 3.3f * p.line + 14.0f * p.s, foot = p.all.y + p.all.h - 2.2f * p.line;
    const float lw = .50f * (wide_ - 3 * pad);
    p.list = { p.all.x + pad, top, lw, foot - top - pad };
    p.side = { p.list.x + lw + pad, top, wide_ - 3 * pad - lw, p.list.h };
    p.rowH = p.list.h / (float)kTuneParts;
    const float in = p.side.w - 28.0f * p.s, bh = 1.9f * p.line, by = p.side.y + p.side.h - bh - .7f * p.line;
    p.less = { p.side.x + 14.0f * p.s, by, .34f * in - 8.0f * p.s, bh };
    p.more = { p.side.x + 14.0f * p.s + .34f * in, by, .66f * in, bh };
    const float lx = ui.measureText(L"Leave") + 28.0f * p.s;
    p.leave = { p.all.x + p.all.w - pad - lx, foot + .15f * p.line, lx, 1.6f * p.line };
    return p;
}
TuneMenu::Box TuneMenu::rowBox(int row, float w, float h, const DevUI& ui) const {
    const Page p = page(w, h, ui);
    return { p.list.x, p.list.y + (float)row * p.rowH, p.list.w, p.rowH - 6.0f * p.s };
}

TuneMenu::Act TuneMenu::update(const DevUIInput& in, float dt, TuneSet& parts, int cash, float w, float h, const DevUI& ui) {
    Act a;
    if (!m_open) return a;
    m_age += dt;
    const Page p = page(w, h, ui);
    const bool moved = in.mouseX != m_mouseX || in.mouseY != m_mouseY;
    m_mouseX = in.mouseX; m_mouseY = in.mouseY;
    if (in.mouseClicked && p.leave.has(in.mouseX, in.mouseY)) { m_open = false; return a; }
    if (in.navDown) m_row = (m_row + 1) % kTuneParts;
    if (in.navUp) m_row = (m_row + kTuneParts - 1) % kTuneParts;
    for (int i = 0; i < kTuneParts; ++i)
        if ((moved || in.mouseClicked) && rowBox(i, w, h, ui).has(in.mouseX, in.mouseY)) m_row = i;
    const TunePart part = (TunePart)m_row;
    int by = 0;
    if (in.navActivate || in.navRight || (in.mouseClicked && p.more.has(in.mouseX, in.mouseY))) by = 1;
    else if (in.navLeft || (in.mouseClicked && p.less.has(in.mouseX, in.mouseY))) by = -1;
    if (by) {
        const int was = parts.on.at(part);
        a = step(m_stock, parts, part, by, cash);
        const int now = parts.on.at(part);
        m_good = a.changed;
        m_change = a.cash;
        m_age = 0.0f;
        if (a.changed) m_said = by > 0 ? std::string(tuneStepName(m_stock, part, now)) + (a.cash ? ": bought and fitted." : ": fitted.") : std::string(tuneStepName(m_stock, part, was)) + ": taken out.";
        else if (by > 0 && was == kTuneSteps) m_said = "There is nothing better for it.";
        else if (by > 0) m_said = "Not enough money.";
        else m_said = "It is as it left the factory.";
    }
    work(parts, false);
    return a;
}

void TuneMenu::draw(DevUI& ui, const TuneSet& parts, int cash, float w, float h) const {
    if (!m_open) return;
    const Page p = page(w, h, ui);
    const float s = p.s, line = p.line, pad = 18.0f * s;
    ui.fillRect(0, 0, w, h, UiColor(0.0f, 0.0f, 0.0f, 0.34f));
    ui.fillRect(p.all.x, p.all.y, p.all.w, p.all.h, UiColor(0.022f, 0.030f, 0.045f, 0.95f));
    ui.strokeRect(p.all.x, p.all.y, p.all.w, p.all.h, UiColor(0.20f, 0.25f, 0.33f, 0.9f), std::max(1.0f, s));

    const float x0 = p.all.x + pad, x1 = p.all.x + p.all.w - pad, y0 = p.all.y + pad;
    ui.fillRect(x0, y0, 44.0f * s, 4.0f * s, kGold);
    ui.textAt(x0, y0 + 10.0f * s, wide(m_car).c_str(), kInk);
    ui.textAt(x0, y0 + 12.0f * s + line, m_own ? L"Parts" : L"Parts  -  not your car: they stay in it when you leave it for another", kDim);
    const float t = std::min(1.0f, m_age / .55f);
    ui.textRight(x1, y0 + 10.0f * s, money(cash - (int)std::lround((float)m_change * (1.0f - t))).c_str(), kGold);
    if (m_change != 0 && m_age < 1.6f) ui.textRight(x1, y0 + 12.0f * s + line, money(m_change).c_str(), faded(kBad, std::min(1.0f, 2.0f * (1.6f - m_age))));

    const CarSheet* stock = sheet(CarTune());
    const CarSheet* now = sheet(parts.on);
    const CarSheet* then = sheet(next(parts));
    if (!now) now = stock;                                       // a moment ago's better than nothing

    // The parts: name, the indicator, and how many of the three steps are in.
    for (int i = 0; i < kTuneParts; ++i) {
        const Box b = rowBox(i, w, h, ui);
        const bool on = i == m_row;
        const TunePart part = (TunePart)i;
        ui.fillRect(b.x, b.y, b.w, b.h, on ? kRowOn : kRow);
        if (on) ui.fillRect(b.x, b.y, 4.0f * s, b.h, kGold);
        const float tx = b.x + 16.0f * s, rx = b.x + b.w - 14.0f * s, ty = b.y + .5f * b.h - 1.08f * line;
        ui.textAt(tx, ty, wide(tunePartName(part)).c_str(), kInk);
        const float pw = 26.0f * s, gap = 6.0f * s, px = rx - 3 * pw - 2 * gap;
        for (int l = 0; l < kTuneSteps; ++l) {
            const float bx = px + (float)l * (pw + gap), py = ty + .5f * line - 4.0f * s;
            if (l < parts.on.at(part)) ui.fillRect(bx, py, pw, 8.0f * s, kGold);
            else if (l < parts.owned.at(part)) ui.strokeRect(bx, py, pw, 8.0f * s, kGold, std::max(1.0f, s));
            else ui.fillRect(bx, py, pw, 8.0f * s, UiColor(0.13f, 0.16f, 0.21f));
        }
        const float ly = ty + 1.16f * line;
        if (now) {
            const TuneGauge g = tuneGauge(*now, part);
            const std::wstring v = number(g.value, g.digits) + L" " + wide(g.unit);
            ui.textRight(rx, ly, v.c_str(), parts.on.at(part) ? kGold : kInk);
            ui.textAt(tx, ly, fitted(ui, wide(g.name), rx - tx - ui.measureText(v.c_str()) - 12.0f * s).c_str(), kDim);
        }
    }

    // The chosen part.
    ui.fillRect(p.side.x, p.side.y, p.side.w, p.side.h, kRow);
    const TunePart part = (TunePart)m_row;
    const int has = parts.on.at(part);
    const bool last = has == kTuneSteps;
    const float x = p.side.x + 14.0f * s, r = p.side.x + p.side.w - 14.0f * s;
    float y = p.side.y + 12.0f * s;
    ui.textAt(x, y, L"Now", kDim);
    ui.textAt(x + 4.2f * line, y, fitted(ui, wide(tuneStepName(m_stock, part, has)), r - x - 4.2f * line).c_str(), kInk);
    y += 1.15f * line;
    ui.textAt(x, y, L"Next", kDim);
    ui.textAt(x + 4.2f * line, y, last ? L"Nothing better is made" : fitted(ui, wide(tuneStepName(m_stock, part, has + 1)), r - x - 4.2f * line).c_str(), last ? kDim : kGold);
    y += 1.6f * line;

    // One row: what it is and what it becomes, better in green, worse in red.
    auto row = [&](const std::wstring& name, const std::wstring& unit, float a, float b, int digits, bool less, bool both, bool big) {
        if (y + line > p.more.y - .3f * line) return;
        if (big) ui.fillRect(x - 6.0f * s, y - .15f * line, r - x + 12.0f * s, 1.3f * line, UiColor(0.09f, 0.115f, 0.155f));
        ui.textAt(x, y, name.c_str(), big ? kInk : kDim);
        std::wstring to = both ? number(b, digits) : L"-";
        const bool same = !both || number(a, digits) == to;
        const std::wstring end = L" " + unit;
        float q = r - ui.measureText(end.c_str());
        ui.textAt(q, y, end.c_str(), kDim);
        if (!same) {
            q -= ui.measureText(to.c_str());
            ui.textAt(q, y, to.c_str(), (b < a) == less ? kGood : kBad);
            q -= ui.measureText(L" > ");
            ui.textAt(q, y, L" > ", kDim);
        }
        const std::wstring v = number(a, digits);
        ui.textAt(q - ui.measureText(v.c_str()), y, v.c_str(), kInk);
        y += (big ? 1.65f : 1.22f) * line;
    };
    if (now) {
        const bool both = then && !last;
        const TuneGauge a = tuneGauge(*now, part), b = both ? tuneGauge(*then, part) : a;
        row(wide(a.name), wide(a.unit), a.value, b.value, a.digits, a.lessIsBetter, both, true);
        for (const Line& l : kLines) {
            std::wstring name = l.name;
            if (now->from < 80.0f) { const size_t at = name.find(L"100"); if (at != std::wstring::npos) name.replace(at, 3, L"60"); }
            if (name == wide(a.name)) continue;
            row(name, l.unit, now->*l.v, both ? then->*l.v : now->*l.v, l.digits, l.less, both, false);
        }
    } else ui.textAt(x, y, L"On a test drive...", kDim);

    // The buttons: one step on, one step back.
    const bool mine = !last && has < parts.owned.at(part);
    const int price = last ? 0 : tunePrice(m_stock, part, has + 1);
    const bool can = !last && (mine || price <= cash);
    auto button = [&](const Box& b, const std::wstring& text, bool live, bool strong) {
        const bool over = live && b.has(m_mouseX, m_mouseY);
        ui.fillRect(b.x, b.y, b.w, b.h, !live ? UiColor(0.09f, 0.10f, 0.125f, 0.98f) : strong ? (over ? UiColor(0.56f, 0.37f, 0.11f, 0.98f) : UiColor(0.46f, 0.30f, 0.09f, 0.98f)) : over ? kRowOn : UiColor(0.10f, 0.13f, 0.18f, 0.98f));
        const std::wstring f = fitted(ui, text, b.w - 10.0f * s);
        ui.textAt(b.x + .5f * (b.w - ui.measureText(f.c_str())), b.y + .5f * (b.h - line), f.c_str(), live ? kInk : kDim);
    };
    button(p.more, last ? L"The best there is" : mine ? L"Put it back in" : can ? L"Buy and fit for " + money(price) : L"You are " + money(price - cash) + L" short", can, true);
    button(p.less, L"Take out", has > 0, false);

    const float fy = p.leave.y + .3f * line, room = p.leave.x - x0 - 14.0f * s;
    if (m_age < 4.0f && !m_said.empty()) ui.textAt(x0, fy, fitted(ui, wide(m_said), room).c_str(), faded(m_good ? kGood : kBad, std::min(1.0f, 4.0f - m_age)));
    else ui.textAt(x0, fy, fitted(ui, L"Up / Down: part   Enter: next step   Left: step back   Esc: leave", room).c_str(), kDim);
    ui.fillRect(p.leave.x, p.leave.y, p.leave.w, p.leave.h, p.leave.has(m_mouseX, m_mouseY) ? kRowOn : kRow);
    ui.textAt(p.leave.x + 14.0f * s, fy, L"Leave", kInk);
}

} // namespace pm
