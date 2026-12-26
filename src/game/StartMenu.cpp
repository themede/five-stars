// StartMenu.cpp - see StartMenu.h, and Look.h for the parts it is made of.
#include "StartMenu.h"
#include <algorithm>
#include <cmath>
#include "Look.h"

namespace pm {
using namespace look;
namespace {
const struct { const wchar_t *name, *line; const char* picture; } kPlaces[StartMenu::kDistricts] = {
    { L"New York", L"The big district: avenues, highways, the river and the bridge", "assets/ui/start_newyork.jpg" },
    { L"Times Square", L"Eight bright blocks around the square", "assets/ui/start_times.jpg" },
    { L"Washington Square", L"The park, brownstones and the beach", "assets/ui/start_village.jpg" } };
const wchar_t* const kWho[] = { L"Man", L"Woman" };
const wchar_t* const kHour[StartMenu::kHours] = { L"Day", L"Morning", L"Evening", L"Night" };
const wchar_t* const kSky[StartMenu::kSkies] = { L"As it comes", L"Clear", L"Cloudy", L"Overcast", L"Fog", L"Rain", L"Storm", L"Snow", L"Blizzard" };
constexpr float kMix = 0.7f, kIn = 0.18f;    // seconds
const UiColor kNight(0.010f, 0.014f, 0.022f);

Box at(const PauseBox& b) { return { b.x, b.y, b.w, b.h }; }
const wchar_t* nameOf(StartItem i, StartMode m) {
    switch (i) {
    case StartItem::Continue: return L"Continue";
    case StartItem::New:      return m == StartMode::Alone ? L"New game" : m == StartMode::Host ? L"Start the server" : L"Join";
    case StartItem::Load:     return L"Load";
    case StartItem::Settings: return L"Settings";
    default:                  return L"Quit";
    }
}
wchar_t signOf(StartItem i) {
    const wchar_t k[] = { uimark::Play, uimark::Flag, uimark::Load, uimark::Sliders, uimark::Leave };
    return k[(int)i];
}
const wchar_t* titleOf(StartRow r) { return r == StartRow::Who ? L"Character" : r == StartRow::Hour ? L"Time" : r == StartRow::Weather ? L"Weather" : L""; }
int round3(int i, int n) { return ((i % n) + n) % n; }
int districtOf(const WorldSave& w) { return w.newYork ? 0 : w.timesSquare ? 1 : 2; }

// The photograph, or the night when there is none.
void behindAll(const Pen& p, float w, float h) { p.fade({ 0, 0, w, h }, UiColor(0.045f, 0.060f, 0.095f), UiColor(0.150f, 0.115f, 0.110f), true); }

// Under "Continue": where, and when it was kept.
Flow savedLines(const Pen& p, const SlotInfo& s, float room) {
    Flow f = p.flow(UiFont::Caption, say(s.extra.place.empty() ? std::wstring(saveDistrict(s.world)) : printable(s.extra.place)), room, 4);
    const Flow when = p.flow(UiFont::Caption, say(dateText(s.extra.when)), room, 2);      // empty when the file does not say
    if (s.extra.when) f.lines.insert(f.lines.end(), when.lines.begin(), when.lines.end());
    return f;
}
}

const wchar_t* startDistrict(int i) { return kPlaces[i].name; }
float StartMenu::hourOf(int i) { const float h[kHours] = { 15.0f, 8.0f, 19.0f, 21.5f }; return h[i]; }

std::vector<StartItem> StartMenu::items() const {
    std::vector<StartItem> v;
    if (mode == StartMode::Alone) {
        const bool any = slots && slots->any();
        bool listed = false;                 // one that cannot be read is in the list too, to be deleted
        for (int i = 0; slots && i < SaveSlots::kSlots; ++i) listed = listed || slots->slot(i).used;
        if (any) v.push_back(StartItem::Continue);
        v.push_back(StartItem::New);
        if (listed) v.push_back(StartItem::Load);
    } else v.push_back(StartItem::New);
    v.push_back(StartItem::Settings);
    v.push_back(StartItem::Quit);
    return v;
}
std::vector<StartRow> StartMenu::rows() const {
    if (mode == StartMode::Visit) return { StartRow::Who, StartRow::Go };
    if (mode == StartMode::Host) return { StartRow::Who, StartRow::Hour, StartRow::Weather, StartRow::Go };
    return { StartRow::District, StartRow::Who, StartRow::Hour, StartRow::Weather, StartRow::Go };
}
std::wstring StartMenu::value(StartRow r) const {
    return say(r == StartRow::Who ? kWho[who] : r == StartRow::Hour ? kHour[hour] : r == StartRow::Weather ? kSky[sky] : L"");
}

void StartMenu::open() {
    m_pages.settings = settings;
    m_pages.slots = slots;
    m_pages.settingsPath = settingsPath;
    m_pages.pagesOnly = true;
    m_item = items().front();
    m_fresh = true;
    // Over the network there is one thing to do here, so it stands open.
    m_new = mode != StartMode::Alone;
    m_row = StartRow::Go;
    m_page = m_new ? 1.0f : 0.0f;
    m_shown = m_before = behind();
    m_mix = 0.0f;
    m_time = 0.0f;
}
int StartMenu::behind() const {
    if (m_item == StartItem::Continue && slots && slots->any()) return districtOf(slots->slot(slots->newest()).world);
    return district;
}

// ---- where everything is ------------------------------------------------------------
StartLayout StartMenu::layout(const DevUI& ui, float w, float h) const {
    StartLayout L;
    const Pen P(const_cast<DevUI&>(ui));                 // only to measure with
    const float s = L.s = P.s, line = P.line(), head = P.line(UiFont::Head);
    const float mx = std::max(w * 0.05f, 18.0f * s), top = h * 0.07f, bottom = h - P.capHeight() - 34.0f * s;
    float widest = std::max(216.0f * s, P.width(UiFont::Display, L"FIVE STARS") - 20.0f * s);
    L.items = items();
    for (StartItem i : L.items) widest = std::max(widest, P.width(UiFont::Head, say(nameOf(i, mode))) + P.markSize() + 44.0f * s);
    L.column = { mx, top, widest, bottom - top };

    // The items stand low, near the street; with large letters they rise as far as they have to.
    const float inset = 26.0f * s + P.markSize(), gap = 3.0f * s;
    const float under = L.items.front() == StartItem::Continue ? savedLines(P, slots->slot(slots->newest()), widest - inset - 8.0f * s).high() + 2.0f * s : 0.0f;
    const float least = top + P.line(UiFont::Display) + 26.0f * s;
    const float n = (float)L.items.size(), ih = std::min(head + 15.0f * s, (bottom - least - under - 8.0f * s) / n - gap);
    float y = std::max(least, std::min(h * 0.40f, bottom - n * (ih + gap) - under - 8.0f * s));
    for (StartItem i : L.items) {
        if (i == StartItem::Quit) y += 8.0f * s;
        const float high = ih + (i == StartItem::Continue ? under : 0.0f);
        L.itemBox.push_back({ mx, y, widest, high });
        y += high + gap;
    }
    if (!m_new) return L;

    // ---- a new game ----
    const float px = mx + widest + 26.0f * s, pad = 22.0f * s, pw = std::min(w - mx - px, 760.0f * s), in = pw - 2.0f * pad;
    L.rows = rows();
    y = top + 16.0f * s + head + 12.0f * s;
    if (mode != StartMode::Alone) y += line + 6.0f * s;
    for (StartRow r : L.rows) {
        PauseBox b{ px + pad, y, in, line + 14.0f * s };
        if (r == StartRow::District) {
            const float step = 8.0f * s, cw = (in - 2.0f * step) / 3.0f;
            float high = 0.0f;
            for (int i = 0; i < kDistricts; ++i)
                high = std::max(high, P.flow(UiFont::TextStrong, say(kPlaces[i].name), cw - 26.0f * s, 2).high() + P.flow(UiFont::Caption, say(kPlaces[i].line), cw - 26.0f * s, 5).high());
            b.h = high + 27.0f * s;
            for (int i = 0; i < kDistricts; ++i) L.card[i] = { b.x + (cw + step) * (float)i, y, cw, b.h };
            y += 10.0f * s;
        }
        if (r == StartRow::Go) {
            b.y = y += 14.0f * s;
            b.w = P.width(UiFont::TextStrong, say(mode == StartMode::Alone ? L"Start" : nameOf(StartItem::New, mode))) + 56.0f * s;
            b.h = P.line(UiFont::TextStrong) + 18.0f * s;
        }
        L.rowBox.push_back(b);
        y += b.h + 2.0f * s;
    }
    L.panel = { px, top, pw, y + pad - 2.0f * s - top };
    return L;
}

// ---- input ------------------------------------------------------------------------------
void StartMenu::turn(StartRow r, int by) {
    if (r == StartRow::District) district = round3(district + by, kDistricts);
    if (r == StartRow::Who) who = round3(who + by, 2);
    if (r == StartRow::Hour) hour = round3(hour + by, kHours);
    if (r == StartRow::Weather) sky = round3(sky + by, kSkies);
}
StartDo StartMenu::press(StartItem i) {
    m_item = i;
    m_new = i == StartItem::New;
    switch (i) {
    case StartItem::Continue: slot = slots->newest(); return StartDo::Load;
    case StartItem::New:      m_row = rows().front(); break;
    case StartItem::Load:     m_pages.open(PauseItem::Load); break;
    case StartItem::Settings: m_pages.open(PauseItem::Settings); break;
    case StartItem::Quit:     return StartDo::Quit;
    }
    return StartDo::None;
}

StartDo StartMenu::update(const PauseInput& in, const DevUI& ui) {
    const float dt = clampf(in.dt, 0.0f, 0.1f);
    const bool still = settings->on(Opt::StillMenus);
    m_time += dt;
    m_page = clampf(m_page + (m_new ? 1.0f : -1.0f) * (still ? 1.0f : dt / kIn), 0.0f, 1.0f);
    m_mix = still ? 1.0f : std::min(m_mix + dt / kMix, 1.0f);
    if (m_fresh) { m_fresh = false; m_mx = in.mouseX; m_my = in.mouseY; return StartDo::None; }

    const StartLayout L = layout(ui, in.w, in.h);
    const bool moved = in.mouseX != m_mx || in.mouseY != m_my;
    m_mx = in.mouseX; m_my = in.mouseY;
    int over = -1;
    for (size_t i = 0; i < L.itemBox.size(); ++i) if (L.itemBox[i].has(in.mouseX, in.mouseY)) over = (int)i;

    StartDo out = StartDo::None;
    if (m_pages.owns()) {
        // The column stays alive beside an open page, unless a question waits.
        const bool leave = in.clicked && over >= 0 && m_pages.isOpen() && m_pages.asking() == PauseAsk::None;
        m_pages.columnWidth = L.column.w;
        m_pages.update(in, ui);
        PauseEvent e;
        while (m_pages.next(e)) {
            if (e.what == PauseDo::Settings) out = StartDo::Settings;
            if (e.what == PauseDo::Load) { slot = e.slot; out = StartDo::Load; }
        }
        // The last save may have been deleted there.
        const std::vector<StartItem> now = items();
        if (std::find(now.begin(), now.end(), m_item) == now.end()) { if (m_pages.isOpen()) m_pages.close(); m_item = StartItem::New; }
        if (leave && out == StartDo::None) {
            if (m_pages.isOpen()) m_pages.close();
            m_pages.update(in, ui);
            while (m_pages.next(e)) {}
            if (L.items[(size_t)over] != m_item) out = press(L.items[(size_t)over]);
        }
    } else if (m_new) {
        int row = 0;
        for (size_t i = 0; i < L.rows.size(); ++i) if (L.rows[i] == m_row) row = (int)i;
        const int n = (int)L.rows.size();
        if (in.below) m_row = L.rows[(size_t)round3(row + 1, n)];
        if (in.up) m_row = L.rows[(size_t)round3(row - 1, n)];
        if (in.left != in.right) turn(m_row, in.right ? 1 : -1);
        for (size_t i = 0; i < L.rows.size(); ++i) {
            const PauseBox& b = L.rowBox[i];
            if (!b.has(in.mouseX, in.mouseY)) continue;
            if (moved || in.clicked) m_row = L.rows[i];
            if (!in.clicked) continue;
            if (m_row == StartRow::Go) out = StartDo::New;
            else if (m_row == StartRow::District) { for (int k = 0; k < kDistricts; ++k) if (L.card[k].has(in.mouseX, in.mouseY)) district = k; }
            else turn(m_row, in.mouseX > b.x + 0.5f * b.w && in.mouseX < b.x + 0.75f * b.w ? -1 : 1);      // the left half of the value goes back
        }
        if (in.enter) out = StartDo::New;
        else if (in.back) {
            if (mode == StartMode::Alone) m_new = false; else out = StartDo::Quit;
        } else if (in.clicked && over >= 0 && L.items[(size_t)over] != StartItem::New) out = press(L.items[(size_t)over]);
    } else {
        int i = 0;
        for (size_t k = 0; k < L.items.size(); ++k) if (L.items[k] == m_item) i = (int)k;
        const int n = (int)L.items.size();
        if (over >= 0 && (moved || in.clicked)) i = over;
        if (in.below) i = round3(i + 1, n);
        if (in.up) i = round3(i - 1, n);
        m_item = L.items[(size_t)i];
        if (in.back) out = StartDo::Quit;
        else if (in.enter || in.right || (in.clicked && over >= 0)) {
            // To the right there are pages; it must not start or leave the game.
            if (in.enter || in.clicked || (m_item != StartItem::Continue && m_item != StartItem::Quit)) out = press(m_item);
        }
    }
    if (const int b = behind(); b != m_shown) { m_before = m_shown; m_shown = b; m_mix = still ? 1.0f : 0.0f; }
    return out;
}

// ---- the picture -------------------------------------------------------------------------
void StartMenu::draw(DevUI& ui, float w, float h) const {
    const StartLayout L = layout(ui, w, h);
    const Pen p(ui);
    const float s = L.s;
    // It breathes a little: nearer and back again within a minute and a half.
    const float t = settings->on(Opt::StillMenus) ? 0.0f : m_time, zoom = 1.035f - 0.025f * std::cos(t * 0.07f), shift = 0.006f * std::sin(t * 0.05f);
    const bool under = m_before != m_shown && ui.picture(kPlaces[m_before].picture, 1.0f, zoom, shift);
    if (!ui.picture(kPlaces[m_shown].picture, ease(m_mix), zoom, shift) && !under) behindAll(p, w, h);
    // Dark behind the column, whatever hangs there, and clear from the middle on.
    const float side = std::floor(L.column.x + L.column.w);      // whole pixels: no seam where the two meet
    p.fade({ 0, 0, side, h }, faded(kNight, 0.88f), faded(kNight, 0.70f));
    p.fade({ side, 0, 0.32f * w, h }, faded(kNight, 0.70f), faded(kNight, 0.0f));
    p.fade({ 0, 0.72f * h, w, 0.28f * h }, faded(kNight, 0.0f), faded(kNight, 0.62f), true);

    // ---- the name ----
    p.text(UiFont::Display, L.column.x, L.column.y, L"FIVE STARS", kInk, kOnStreet);
    p.fill({ L.column.x + 1.0f * s, L.column.y + p.line(UiFont::Display) + 5.0f * s, 46.0f * s, std::max(3.0f * s, 2.0f) }, kLamp, 1.5f * s);

    // ---- the column ----
    const bool inside = m_new || m_pages.isOpen();
    for (size_t k = 0; k < L.items.size(); ++k) {
        const StartItem i = L.items[k];
        const Box b = at(L.itemBox[k]);
        const float under2 = i == StartItem::Continue ? b.h - L.itemBox.back().h : 0.0f, ih = b.h - under2;
        const bool on = i == m_item;
        if (on) p.lampRow(b, 1.0f);
        const UiColor ink = on ? kInk : faded(kPlain, inside ? 0.72f : 1.0f);
        const float x = b.x + 26.0f * s + p.markSize(), ty = b.y + 0.5f * (ih - p.line(UiFont::Head));
        p.mark(signOf(i), b.x + 14.0f * s, b.y + 0.5f * (ih - p.markSize()), on ? kLamp : ink, false, kOnStreet);
        p.text(UiFont::Head, x, ty, say(nameOf(i, mode)), ink, kOnStreet);
        if (i == StartItem::Continue)
            p.draw(savedLines(p, slots->slot(slots->newest()), b.x + b.w - x - 8.0f * s), x, ty + p.line(UiFont::Head) + 1.0f * s, faded(kPlain, inside ? 0.6f : 0.86f), kOnStreet);
    }

    // ---- a new game ----
    if (m_new && m_page > 0.0f) {
        Pen q = p;
        q.show = ease(m_page);
        q.dx = (1.0f - q.show) * 22.0f * s;
        const Box panel = at(L.panel);
        q.glass(panel, UiColor(0.030f, 0.038f, 0.054f, 0.70f));
        const float x = panel.x + 22.0f * s;
        q.text(UiFont::Head, x, panel.y + 16.0f * s, say(mode == StartMode::Alone ? L"New game" : mode == StartMode::Host ? L"Your server on the local network" : L"Joining a server"), kInk);
        if (mode != StartMode::Alone) q.text(UiFont::Text, x, panel.y + 22.0f * s + q.line(UiFont::Head), say(kPlaces[district].name), kSoft);
        for (size_t k = 0; k < L.rows.size(); ++k) {
            const StartRow r = L.rows[k];
            const Box b = at(L.rowBox[k]);
            const bool on = r == m_row;
            if (r == StartRow::District) {
                for (int i = 0; i < kDistricts; ++i) {
                    const Box c = at(L.card[i]);
                    const bool mine = i == district;
                    q.fill(c, mine ? faded(kLamp, on ? 0.20f : 0.12f) : kSheet, kRoundSmall * s);
                    if (mine) q.outline(c, faded(kLamp, on ? 1.0f : 0.6f), kRoundSmall * s, std::max(1.5f * s, 1.0f));
                    const Flow name = q.flow(UiFont::TextStrong, say(kPlaces[i].name), c.w - 26.0f * s, 2);
                    q.draw(name, c.x + 13.0f * s, c.y + 11.0f * s, mine ? kInk : kSoft);
                    q.draw(q.flow(UiFont::Caption, say(kPlaces[i].line), c.w - 26.0f * s, 5), c.x + 13.0f * s, c.y + 14.0f * s + name.high(), mine ? kSoft : kFaint);
                }
                continue;
            }
            if (r == StartRow::Go) {
                if (on) q.soft(b, kRoundSmall * s, 18.0f * s, faded(kLamp, 0.35f));
                q.fill(b, on ? kLamp : UiColor(1, 1, 1, 0.12f), kRoundSmall * s);
                q.inBox(UiFont::TextStrong, b, say(mode == StartMode::Alone ? L"Start" : nameOf(StartItem::New, mode)), on ? kOnLamp : kInk);
                continue;
            }
            if (on) q.lampRow(b, 1.0f); else q.fill({ b.x, b.y + b.h, b.w, q.hair() }, faded(kLine, 0.45f));
            const float ty = b.y + 0.5f * (b.h - q.line());
            q.text(UiFont::Text, b.x + 14.0f * s, ty, say(titleOf(r)), on ? kInk : kSoft);
            const Box v{ b.x + 0.5f * b.w, b.y, 0.5f * b.w, b.h };
            q.markIn(uimark::Left, { v.x, v.y, v.h, v.h }, on ? kLamp : kFaint);
            q.markIn(uimark::Right, { v.x + v.w - v.h, v.y, v.h, v.h }, on ? kLamp : kFaint);
            q.inBox(UiFont::TextStrong, v, value(r), on ? kInk : kSoft);
        }
    }
    m_pages.draw(ui, w, h);
    if (m_pages.isOpen()) return;                        // it says itself what its keys are

    std::vector<PromptPart> keys;
    auto add = [&](std::vector<std::wstring> k, const wchar_t* what) { keys.push_back({ k, say(what) }); };
    add({ L"\u2191", L"\u2193" }, L"Choose");
    if (m_new) add({ L"\u2190", L"\u2192" }, L"Change");
    add({ L"Enter" }, m_new ? L"Start" : L"Open");
    add({ L"Esc" }, m_new && mode == StartMode::Alone ? L"Back" : L"Quit");
    const float x = L.column.x + 14.0f * s;
    while (keys.size() > 1 && p.prompt(0, 0, keys, kPlain, true) > w - 2.0f * x) keys.erase(keys.end() - 2);
    p.prompt(x, h - p.capHeight() - 18.0f * s, keys, kPlain, false, Cap::Menu, kOnStreet);
}

void drawLoading(DevUI& ui, float w, float h, const Settings& set, int district, const wchar_t* what, float done, int tip) {
    const Pen p(ui);
    const float s = p.s, x = std::max(w * 0.05f, 18.0f * s), room = w - 2.0f * x;
    if (!ui.picture(kPlaces[district].picture, 1.0f, 1.01f)) behindAll(p, w, h);
    p.fade({ 0, 0.45f * h, w, 0.55f * h }, faded(kNight, 0.0f), faded(kNight, 0.88f), true);
    const float bar = std::max(4.0f * s, 2.0f), y = h - 34.0f * s - bar, ty = y - 14.0f * s - p.line(), left = 0.44f * room;
    p.text(UiFont::Text, x, ty, say(what), kPlain, kOnStreet);
    const Flow place = p.flow(UiFont::Display, say(kPlaces[district].name), left, 2);
    p.draw(place, x, ty - 4.0f * s - place.high(), kInk, kOnStreet);
    if (tip >= 0 && noteCount() > 0) {
        const NoteDef& n = noteDef(tip % noteCount());
        const Flow text = p.flow(UiFont::Text, set.withKeys(say(n.text).c_str(), true), 0.5f * room, 6);
        const float tx = x + 0.5f * room, top = ty + p.line() - text.high();
        p.text(UiFont::Caption, tx, top - p.line(UiFont::Caption) - 5.0f * s, say(n.title), kLamp, kOnStreet);
        p.draw(text, tx, top, kPlain, kOnStreet);
    }
    const float share = clampf(done, 0.0f, 1.0f);
    p.fill({ x, y, room, bar }, kGroove, 0.5f * bar);
    p.soft({ x, y, room * share, bar }, 0.5f * bar, 12.0f * s, faded(kLamp, 0.45f));
    p.fill({ x, y, std::max(room * share, bar), bar }, kLamp, 0.5f * bar);
}

} // namespace pm
