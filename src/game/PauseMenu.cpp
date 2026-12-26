// PauseMenu.cpp - what the menu holds and what pressing things does. See PauseMenu.h.
#include "PauseMenu.h"
#include "Look.h"
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <ctime>

namespace pm {
namespace {
const wchar_t* const kJournalTabs[] = { L"So far", L"Places", L"Achievements", L"Notes" };
constexpr int kJournalTabCount = 4;
constexpr float kOpening = 0.16f;            // seconds
constexpr float kTold = 5.0f;

const struct { const wchar_t* what; const wchar_t* key; } kFixed[] = {
    { L"Look around", L"Mouse" }, { L"Shoot, punch", L"Left button" }, { L"Aim, keep your guard up", L"Right button" },
    { L"Nearer, further", L"Wheel" }, { L"This menu", L"Esc" }, { L"Take a picture", L"F12" } };

std::wstring number(double v) { return std::to_wstring((long long)std::llround(v)); }
std::wstring money(double v) {
    std::wstring t = number(std::fabs(v));
    for (int i = (int)t.size() - 3; i > 0; i -= 3) t.insert((size_t)i, 1, L',');
    return (v < 0 ? L"-$" : L"$") + t;
}
std::wstring hourText(float hour) {
    const int m = ((int)(hour * 60.0f) % 1440 + 1440) % 1440;
    wchar_t b[16];
    std::swprintf(b, 16, L"%02d:%02d", m / 60, m % 60);
    return b;
}
std::wstring statText(const Settings& set, StatUnit unit, double v) {
    switch (unit) {
    case StatUnit::Time:     return playedText(v);
    case StatUnit::Distance: return set.distanceText(v);
    case StatUnit::Height:   return set.heightText((float)v);
    case StatUnit::Speed:    return set.speedText((float)v);
    case StatUnit::Money:    return money(v);
    default:                 return number(v);
    }
}
// What an option waits for: a small map that is off has no size.
bool matters(const Settings& s, Opt o) {
    switch (o) {
    case Opt::MinimapSize: case Opt::MinimapRotate: case Opt::MinimapReach: return s.on(Opt::Minimap);
    case Opt::DayLength: return s.on(Opt::ClockRuns);
    case Opt::HudClock:  return s.on(Opt::HudPlace);
    default:             return true;
    }
}
PauseBox controlBox(const PauseBox& row, float s) {
    const float w = std::min(0.46f * row.w, 300.0f * s);
    return { row.x + row.w - 14.0f * s - w, row.y, w, row.h };
}
std::wstring of(const std::wstring& a, const std::wstring& b) { return look::say(a) + L" " + look::say(L"of") + L" " + look::say(b); }
PauseRow entry(RowKind k, int ref, const std::wstring& title, const std::wstring& value = {}, const std::wstring& line = {}) {
    PauseRow r;
    r.kind = k; r.ref = ref; r.title = title; r.value = value; r.line = line;
    return r;
}
}

const wchar_t* pauseItemName(PauseItem i) {
    const wchar_t* n[] = { L"Resume", L"Map", L"Journal", L"Settings", L"Controls", L"Save", L"Load", L"Start screen", L"Quit" };
    return n[(int)i];
}
const wchar_t* PauseMenu::tabName(int t) const {
    return m_page == PausePage::Settings ? settingsPageName((SettingsPage)t) : m_page == PausePage::Journal ? kJournalTabs[t] : L"";
}
int PauseMenu::tabCount() const {
    return m_page == PausePage::Settings ? (int)SettingsPage::Count : m_page == PausePage::Journal ? kJournalTabCount : 0;
}

// ---- opening and closing --------------------------------------------------------
void PauseMenu::open(PauseItem at) {
    if (m_open) return;
    m_open = m_fresh = true;
    m_wait = m_dirty = false;
    m_page = PausePage::Root;
    m_item = PauseItem::Resume;
    m_ask = PauseAsk::None;
    m_told = 0.0f;
    m_rev = settings->revision();
    if (slots) slots->refresh();
    go(PausePage::Root, 0);
    if (at != PauseItem::Resume) { m_item = at; press(at); }
}
void PauseMenu::close() {
    if (!m_open) return;
    keepSettings();
    m_open = false;
    m_wait = true;
    m_drag = -1;
    m_ask = PauseAsk::None;
    say(PauseDo::Resume);
}
bool PauseMenu::next(PauseEvent& e) {
    if (m_events.empty()) return false;
    e = m_events.front();
    m_events.erase(m_events.begin());
    return true;
}
void PauseMenu::tell(const std::wstring& text, bool bad) {
    m_text = printable(text);
    m_toldBad = bad;
    m_told = kTold;
}
void PauseMenu::keepSettings() {
    std::string error;
    if (m_dirty && !settingsPath.empty() && !settings->save(settingsPath.c_str(), error))
        tell(look::say(L"The settings were not kept:") + L" " + printable(error), true);
    m_dirty = false;
}

// ---- pages ------------------------------------------------------------------------
void PauseMenu::go(PausePage p, int tab) {
    if (m_page == PausePage::Settings) keepSettings();
    m_page = p;
    m_tab = tab;
    m_top = 0;
    m_row = -1;                          // settled on the first live row by the next update
    m_erase = false;
    m_drag = -1;
    if (p == PausePage::Journal && journal) journal->looked();
}
void PauseMenu::turn(int by) {
    const int n = tabCount();
    if (n) go(m_page, (m_tab + by + n) % n);
}

void PauseMenu::press(PauseItem i) {
    m_item = i;
    switch (i) {
    case PauseItem::Resume:   close(); break;
    case PauseItem::Map:      close(); say(PauseDo::Map); break;
    case PauseItem::Journal:  go(PausePage::Journal, 0); break;
    case PauseItem::Settings: go(PausePage::Settings, 0); break;
    case PauseItem::Controls: go(PausePage::Settings, (int)SettingsPage::Controls); break;
    case PauseItem::Save:     go(PausePage::Save, 0); break;
    case PauseItem::Load:     go(PausePage::Load, 0); break;
    case PauseItem::Start:    ask(PauseAsk::Start, 0, 1); break;
    case PauseItem::Quit:     ask(PauseAsk::Quit, 0, 1); break;
    default: break;
    }
}

void PauseMenu::rowsOf(PauseLayout& L, const DevUI& ui) const {
    std::vector<PauseRow>& R = L.rows;
    const Settings& set = *settings;
    if (m_page == PausePage::Root) {
        R.push_back(entry(RowKind::Fact, 0, L"Place", moment.place));
        R.push_back(entry(RowKind::Fact, 0, L"District", moment.district));
        R.push_back(entry(RowKind::Fact, 0, L"Time", hourText(moment.hour)));
        R.push_back(entry(RowKind::Fact, 0, L"Money", money(moment.money)));
        if (journal) {
            R.push_back(entry(RowKind::Fact, 0, L"Played", playedText(journal->stat(Stat::Played))));
            R.push_back(entry(RowKind::Fact, 0, L"Travelled", set.distanceText(journal->travelled())));
            if (!journal->places().empty())
                R.push_back(entry(RowKind::Fact, 0, L"Places found here", of(number(journal->foundHere()), number((double)journal->places().size()))));
            R.push_back(entry(RowKind::Fact, 0, L"Achievements", of(number(journal->goalsDone()), number(goalCount()))));
        }
        const int last = slots ? slots->newest() : -1;
        R.push_back(entry(RowKind::Fact, 0, L"Last saved", last < 0 ? L"Never" : dateText(slots->slot(last).extra.when)));
        if (moment.online) R.push_back(entry(RowKind::Words, 0, L"Others are here with you: the city does not stop for this menu."));
    } else if (m_page == PausePage::Settings) {
        const SettingsPage p = (SettingsPage)m_tab;
        if (p == SettingsPage::Display) R.push_back(entry(RowKind::Quality, 0, L"Quality", qualityName(set.quality())));
        for (int i = 0; i < kOpts; ++i) {
            const OptDef& d = optDef((Opt)i);
            if (d.page != p) continue;
            R.push_back(entry(RowKind::Option, i, d.title, set.shown(d.id)));
            R.back().able = matters(set, d.id);
        }
        if (p == SettingsPage::Controls) {
            int group = -1;
            for (int i = 0; i < keyCount(); ++i) {
                const KeyDef& k = keyDef(i);
                if (k.group == KeyGroup::Tools) continue;
                if ((int)k.group != group) R.push_back(entry(RowKind::Heading, 0, keyGroupName(k.group)));
                group = (int)k.group;
                R.push_back(entry(RowKind::Key, i, k.title, keyName(set.key(i))));
            }
            R.push_back(entry(RowKind::Heading, 0, L"Always the same"));
            for (const auto& f : kFixed) R.push_back(entry(RowKind::Fact, 0, f.what, f.key));
        }
        R.push_back(entry(RowKind::Reset, 0, L"Put this page back as it was made"));
    } else if (m_page == PausePage::Journal && journal) {
        const Journal& J = *journal;
        if (m_tab == 0) {
            R.push_back(entry(RowKind::Fact, 0, L"Travelled in all", set.distanceText(J.travelled())));
            for (int i = 0; i < kStats; ++i) {
                const StatDef& d = statDef((Stat)i);
                if (i > (int)Stat::Highest && J.stat(d.id) <= 0.0) continue;
                R.push_back(entry(RowKind::Fact, 0, d.title, statText(set, d.unit, J.stat(d.id))));
            }
        } else if (m_tab == 1) {
            const wchar_t* sort[] = { L"A neighbourhood", L"A landmark", L"A corner worth seeing" };
            if (J.places().empty()) R.push_back(entry(RowKind::Words, 0, L"This district keeps no list of its places."));
            for (int pass = 0; pass < 2; ++pass)
                for (int i = 0; i < (int)J.places().size(); ++i) {
                    if (J.found(i) != (pass == 0)) continue;
                    const JournalPlace& p = J.places()[(size_t)i];
                    const std::wstring kind = look::say(sort[std::min(std::max(p.rank, 0), 2)]);
                    if (J.found(i)) {
                        R.push_back(entry(RowKind::Place, i, printable(p.name), L"Mark on the map", kind + L", " + look::say(L"found after") + L" " + look::say(playedText(J.foundAt(i)))));
                        continue;
                    }
                    const double away = 50.0 * std::max(1.0, std::round(lengthXZ(p.pos - moment.pos) / 50.0));
                    R.push_back(entry(RowKind::Place, i, L"Not found yet", {}, kind + L", " + look::say(L"about") + L" " + look::say(set.distanceText(away)) + L" " + look::say(std::wstring(L"to the ") + compassName(moment.pos, p.pos))));
                    R.back().able = false;
                }
            std::string district;
            for (const FoundPlace& e : J.foundEver()) {
                if (e.district == J.district()) continue;
                if (e.district != district) R.push_back(entry(RowKind::Heading, 0, printable(e.district)));
                district = e.district;
                R.push_back(entry(RowKind::Fact, 0, printable(e.name), playedText(e.at)));
            }
        } else if (m_tab == 2) {
            for (int pass = 0; pass < 2; ++pass)
                for (int i = 0; i < goalCount(); ++i) {
                    const GoalDef& g = goalDef(i);
                    if (J.done(i) != (pass == 0)) continue;
                    const StatUnit unit = statDef(g.stat).unit;
                    R.push_back(entry(RowKind::Goal, i, g.title, J.done(i) ? std::wstring(L"Done")
                        : of(statText(set, unit, J.stat(g.stat)), statText(set, unit, g.enough)), g.text));
                    R.back().able = J.done(i);
                }
        } else {
            for (int i = 0; i < noteCount(); ++i)
                if (J.knows(i)) R.push_back(entry(RowKind::Note, i, noteDef(i).title, {}, set.withKeys(look::say(noteDef(i).text).c_str(), true)));
            const int left = noteCount() - J.notesKnown();
            if (left > 0) R.push_back(entry(RowKind::Words, 0, number(left) + L" more will be written once you have tried the things they are about."));
        }
    } else if (slots) {
        const bool saving = m_page == PausePage::Save;
        std::vector<int> list;
        for (int i = 0; i < SaveSlots::kSlots; ++i)
            if (saving ? slots->slot(i).kind == SaveKind::Own : slots->slot(i).used) list.push_back(i);
        if (!saving)
            std::stable_sort(list.begin(), list.end(), [&](int a, int b) { return slots->slot(a).extra.when > slots->slot(b).extra.when; });
        if (saving && moment.noSave) R.push_back(entry(RowKind::Words, 0, moment.noSave));
        if (list.empty()) R.push_back(entry(RowKind::Words, 0, L"Nothing is saved yet."));
        for (int i : list) {
            const SlotInfo& s = slots->slot(i);
            PauseRow r = entry(RowKind::Slot, i, look::say(slotTitle(s)));
            if (!s.used) r.line = L"Empty";
            else if (!s.sound) r.line = look::say(L"Cannot be read:") + L" " + printable(s.trouble);
            else {
                if (!s.extra.place.empty()) r.title += L"   " + look::say(printable(s.extra.place));
                r.line = look::say(std::wstring(saveDistrict(s.world))) + L", " + hourText(s.world.clockHours);
                if (s.extra.played > 0.0) r.line += L"   " + money(s.extra.money) + L"   " + look::say(playedText(s.extra.played)) + L" " + look::say(L"played");
            }
            if (s.used) r.value = dateText(s.extra.when);
            r.able = saving ? !moment.noSave : s.sound;
            R.push_back(r);
        }
    }

    const look::Pen P(const_cast<DevUI&>(ui));
    for (PauseRow& r : R) { r.title = look::say(r.title); r.value = look::say(r.value); r.line = look::say(r.line); }
    const float inner = L.list.w - 36.0f * L.s;
    for (PauseRow& r : R) {
        const bool tall = r.kind == RowKind::Slot || r.kind == RowKind::Place || r.kind == RowKind::Goal;
        r.h = L.line + 12.0f * L.s;
        if (tall) r.h = 2.0f * L.line + 17.0f * L.s;
        if (r.kind == RowKind::Heading) r.h = L.line + 16.0f * L.s;
        if (r.kind == RowKind::Words) r.h = P.flow(UiFont::Text, r.title, inner, 9).high() + 12.0f * L.s;
        if (r.kind == RowKind::Note) r.h = L.line + P.flow(UiFont::Text, r.line, inner, 12).high() + 20.0f * L.s;
    }
}

// ---- where everything is ------------------------------------------------------------
PauseLayout PauseMenu::layout(const DevUI& ui, float w, float h) const {
    PauseLayout L;
    const look::Pen P(const_cast<DevUI&>(ui));           // only to measure with
    auto wide = [&](UiFont f, const wchar_t* t) { return P.width(f, look::say(t)); };
    const float s = L.s = P.s, line = L.line = P.line(UiFont::Text);
    const float mx = std::max(w * 0.05f, 18.0f * s), top = h * 0.07f, bottom = h - P.capHeight() - 34.0f * s;

    // ---- the column ----
    const float head = P.line(UiFont::Head), sign = P.markSize();
    float widest = 0.0f;
    for (int i = 0; i < (int)PauseItem::Count; ++i) widest = std::max(widest, wide(UiFont::Head, pauseItemName((PauseItem)i)));
    L.column = { mx, top, widest + sign + wide(UiFont::Caption, L"99") + 58.0f * s, bottom - top };
    if (pagesOnly) L.column.w = columnWidth;
    // The largest letters on the smallest screen: the items close up rather than run off it.
    float y = top + P.line(UiFont::Caption) + 20.0f * s;
    const float all = bottom - y - 10.0f * s, gap = 3.0f * s;
    const float ih = std::min(head + 13.0f * s, all / (float)PauseItem::Count - gap);
    const bool asked = m_ask != PauseAsk::None;
    for (int i = 0; i < (int)PauseItem::Count; ++i, y += ih + gap) {
        if (i == (int)PauseItem::Start) y += 10.0f * s;  // what leaves the game stands apart
        if (pagesOnly) continue;
        L.items[i] = { mx, y, L.column.w, ih };
        L.hits.push_back({ HitKind::Item, i, L.items[i] });
    }

    // ---- the page ----
    const float px = mx + L.column.w + 26.0f * s, pad = 22.0f * s;
    L.panel = { px, top, std::min(w - mx - px, 900.0f * s), bottom - top };
    y = top + 16.0f * s + head + 10.0f * s;
    if (const int n = tabCount()) {
        float all = 0.0f;
        for (int t = 0; t < n; ++t) all += wide(UiFont::TextStrong, tabName(t));
        const float room = L.panel.w - 2.0f * pad - all, between = 2.0f * s;
        const float side = std::max(std::min(12.0f * s, (room / (float)n - between) * 0.5f), 1.0f);
        float x = px + pad;
        for (int t = 0; t < n; ++t) {
            const float tw = wide(UiFont::TextStrong, tabName(t)) + 2.0f * side;
            L.hits.push_back({ HitKind::Tab, t, { x, y, tw, line + 13.0f * s } });
            x += tw + between;
        }
        y += line + 21.0f * s;
    }
    const float footH = 2.0f * P.flow(UiFont::Text, L"x", 100.0f * s).pitch + 14.0f * s;
    L.foot = { px + pad, bottom - footH - 8.0f * s, L.panel.w - 2.0f * pad, footH };
    L.list = { px + pad, y, L.panel.w - 2.0f * pad, L.foot.y - 6.0f * s - y };

    // ---- a question stands in the page's place ----
    if (asked) {
        L.hits.clear();
        const Question q = question();
        const float cw = std::min(L.panel.w, 560.0f * s), in = 24.0f * s, bh = P.line(UiFont::TextStrong) + 16.0f * s;
        L.card = { L.panel.x, L.panel.y, cw, 2.0f * in + head + 8.0f * s + P.flow(UiFont::Text, q.text, cw - 2.0f * in, 8).high() + 20.0f * s + bh };
        L.panel = L.card;
        float x = L.card.x + in;
        for (int i = 0; i < 2; ++i) {
            if (q.answers[i].empty()) continue;
            const float aw = P.width(UiFont::TextStrong, q.answers[i]) + 34.0f * s;
            L.hits.push_back({ HitKind::Answer, i, { x, L.card.y + L.card.h - in - bh, aw, bh } });
            x += aw + 10.0f * s;
        }
        return L;
    }

    // ---- the list ----
    rowsOf(L, ui);
    const int n = (int)L.rows.size();
    if (m_page == PausePage::Root) {
        // Where he stands in large letters, the rest as tiles under it, and no more plate
        // than that takes. The first three rows are the place, the district and the hour.
        const int across = L.list.w > 540.0f * s ? 3 : 2;
        const float step = 8.0f * s, tw = (L.list.w - step * (float)(across - 1)) / (float)across, th = P.line(UiFont::Caption) + head + 22.0f * s;
        L.shown = { 0 };
        L.boxes = { { L.list.x, top + 18.0f * s, L.list.w, P.line(UiFont::Display) + line + 4.0f * s } };
        y = L.boxes[0].y + L.boxes[0].h + 18.0f * s;
        int at = 0;
        for (int i = 3; i < n; ++i) {
            const PauseRow& r = L.rows[(size_t)i];
            const bool words = r.kind == RowKind::Words;
            if (at == across || (words && at)) { at = 0; y += th + step; }
            L.shown.push_back(i);
            L.boxes.push_back({ L.list.x + (tw + step) * (float)at, y, words ? L.list.w : tw, words ? r.h : th });
            if (words) y += r.h; else ++at;
        }
        L.panel.h = std::min(y + (at ? th : 0.0f) + pad - top, L.panel.h);
        return L;
    }
    const float step = 2.0f * s, bar = 12.0f * s;
    float used = 0.0f;
    L.last = n;
    while (L.last > 0 && used + L.rows[(size_t)L.last - 1].h <= L.list.h) used += L.rows[(size_t)--L.last].h + step;
    y = L.list.y;
    for (int i = std::min(m_top, L.last); i < n; ++i) {
        const PauseRow& r = L.rows[(size_t)i];
        if (y + r.h > L.list.y + L.list.h + 0.5f) break;
        const PauseBox b{ L.list.x, y, L.list.w - bar, r.h };
        L.shown.push_back(i);
        L.boxes.push_back(b);
        y += r.h + step;
        if (!r.live()) continue;
        L.hits.push_back({ HitKind::Row, i, b });
        const PauseBox c = controlBox(b, s);
        const bool slides = r.kind == RowKind::Option && optDef((Opt)r.ref).kind == OptKind::Slider;
        if (r.kind == RowKind::Quality || (r.kind == RowKind::Option && optDef((Opt)r.ref).kind == OptKind::Choice)) {
            L.hits.push_back({ HitKind::Less, i, { c.x, c.y, r.h, r.h } });
            L.hits.push_back({ HitKind::More, i, { c.x + c.w - r.h, c.y, r.h, r.h } });
        } else if (slides) {
            const float words = wide(UiFont::TextStrong, L"-0.00 min") + 8.0f * s;
            L.hits.push_back({ HitKind::Slide, i, { c.x, c.y, c.w - words, r.h } });
        } else if (r.kind == RowKind::Slot && slots->slot(r.ref).used) {
            const float ew = wide(UiFont::Text, L"Delete") + 20.0f * s;
            L.hits.push_back({ HitKind::Erase, i, { b.x + b.w - 8.0f * s - ew, b.y + 9.0f * s + line, ew, line + 5.0f * s } });
        }
    }
    return L;
}

// ---- input ------------------------------------------------------------------------------
void PauseMenu::moveRow(const PauseLayout& L, int by) {
    const int n = (int)L.rows.size();
    int i = m_row < 0 ? (by > 0 ? -1 : n) : m_row;
    for (int k = 0; k < n; ++k) {
        i = (i + by + n) % n;
        if (L.rows[(size_t)i].live()) { m_row = i; m_erase = false; return; }
    }
}

void PauseMenu::showRow(const DevUI& ui, float w, float h) {
    const PauseLayout L = layout(ui, w, h);
    const int n = (int)L.rows.size();
    if (m_row < 0 || m_row >= n) return;
    // With the heading over it, and with whatever words stand after the last one.
    int from = m_row, to = m_row;
    while (from > 0 && !L.rows[(size_t)from - 1].live()) --from;
    for (int i = m_row + 1; i < n && !L.rows[(size_t)i].live(); ++i) if (i == n - 1) to = i;
    if (from < m_top) m_top = from;
    float need = 0.0f;
    int first = to + 1;
    while (first > 0 && need + L.rows[(size_t)first - 1].h <= L.list.h) need += L.rows[(size_t)--first].h + 2.0f * L.s;
    m_top = std::min(std::max(m_top, std::min(first, m_row)), L.last);
}

void PauseMenu::saveTo(int slot) {
    if (!snapshot) return;
    WorldSave w;
    SlotExtra x;
    snapshot(w, x);
    if (x.when == 0) x.when = (int64_t)std::time(nullptr);
    std::string error;
    if (slots->write(slot, w, x, error)) tell(look::say(L"Saved:") + L" " + look::say(slotTitle(slots->slot(slot))) + L".");
    else tell(look::say(L"It was not saved:") + L" " + printable(error), true);
}

void PauseMenu::use(const PauseRow& r) {
    switch (r.kind) {
    case RowKind::Quality: settings->setQuality((Quality)(((int)settings->quality() + 1) % 4)); break;
    case RowKind::Option:
        if (optDef((Opt)r.ref).kind != OptKind::Slider) settings->nudge((Opt)r.ref, 1);
        break;
    case RowKind::Key:   ask(PauseAsk::KeyWait, r.ref, -1); break;
    case RowKind::Reset: ask(PauseAsk::ResetPage, m_tab, 1); break;
    case RowKind::Place:
        if (!journal->found(r.ref)) break;
        say(PauseDo::Marker, -1, journal->places()[(size_t)r.ref].pos);
        tell(r.title + L" " + look::say(L"is marked on the map."));
        break;
    case RowKind::Slot:
        if (!r.able) {
            tell(m_page == PausePage::Save && moment.noSave ? moment.noSave : L"This one cannot be loaded.", true);
        } else if (m_page == PausePage::Load && pagesOnly) { const int slot = r.ref; close(); say(PauseDo::Load, slot); }      // nothing to lose yet
        else if (m_page == PausePage::Load) ask(PauseAsk::Load, r.ref, 0);
        else if (slots->slot(r.ref).used) ask(PauseAsk::Overwrite, r.ref, 1);
        else saveTo(r.ref);
        break;
    default: break;
    }
}

void PauseMenu::ask(PauseAsk a, int about, int first) {
    m_ask = a;
    m_about = about;
    m_answer = first;
    m_refused = nullptr;
}

PauseMenu::Question PauseMenu::question() const {
    const std::wstring lost = look::say(L"What has happened since you last saved will be gone.");
    auto put = [](const wchar_t* title, const std::wstring& text, const wchar_t* yes, const wchar_t* no) {
        return Question{ look::say(title), text, { look::say(yes), look::say(no) } };
    };
    auto slotLine = [&]() {
        const SlotInfo& s = slots->slot(m_about);
        std::wstring t = look::say(slotTitle(s));
        if (!s.extra.place.empty()) t += L", " + look::say(printable(s.extra.place));
        return (s.extra.when ? t + L", " + look::say(dateText(s.extra.when)) : t) + L". ";
    };
    switch (m_ask) {
    case PauseAsk::Overwrite: return put(L"Write over it?", slotLine() + look::say(L"The day kept there will be gone."), L"Write over it", L"Leave it");
    case PauseAsk::Load:      return put(L"Load this one?", slotLine() + lost, L"Load", L"Stay here");
    case PauseAsk::Erase:     return put(L"Delete it?", slotLine() + look::say(L"It cannot be brought back."), L"Delete", L"Keep it");
    case PauseAsk::Start:     return put(L"Back to the start screen?", lost, L"Go back", L"Stay here");
    case PauseAsk::Quit:      return put(L"Quit the game?", lost, L"Quit", L"Stay here");
    case PauseAsk::ResetPage: return put(L"Put this page back?", look::say(L"Everything on this page goes back to how it was made."), L"Put it back", L"Leave it");
    case PauseAsk::KeyWait:   return put(keyDef(m_about).title, look::say(m_refused ? m_refused : L"Press the key you want for this."), L"Leave it as it is", L"");
    case PauseAsk::KeyClash: {
        int other = -1;
        settings->canBind(m_about, m_key, &other);
        const std::wstring who = other >= 0 ? look::say(keyDef(other).title) : L"";
        Question q = put(L"", look::say(L"It stands for:") + L" " + who + L". " + look::say(L"Exchange the two?"), L"Exchange", L"Leave it");
        q.title = look::say(keyName(m_key)) + L" " + look::say(L"is taken");
        return q;
    }
    default: return {};
    }
}

// Answer 0 is the one that does something, except while a key is awaited.
void PauseMenu::settle(int answer) {
    const PauseAsk was = m_ask;
    const int about = m_about;
    m_ask = PauseAsk::None;
    if (answer != 0 || was == PauseAsk::KeyWait) return;
    std::string error;
    switch (was) {
    case PauseAsk::Overwrite: saveTo(about); break;
    case PauseAsk::Load:      close(); say(PauseDo::Load, about); break;
    case PauseAsk::Start:     close(); say(PauseDo::StartScreen); break;
    case PauseAsk::Quit:      close(); say(PauseDo::Quit); break;
    case PauseAsk::ResetPage: settings->resetPage((SettingsPage)about); break;
    case PauseAsk::KeyClash:  settings->bind(about, m_key); break;
    case PauseAsk::Erase:
        if (slots->erase(about, error)) tell(L"Deleted.");
        else tell(printable(error), true);
        m_erase = false;
        break;
    default: break;
    }
}

void PauseMenu::updateAsk(const PauseInput& in, const PauseLayout& L) {
    for (const PauseHit& hit : L.hits) {
        if (!hit.box.has(in.mouseX, in.mouseY)) continue;
        if (in.mouseX != m_mx || in.mouseY != m_my) m_answer = hit.ref;
        if (in.clicked) { settle(hit.ref); return; }
    }
    if (in.back) { settle(1); return; }
    if (m_ask == PauseAsk::KeyWait) {
        if (!in.key) return;
        int other = -1;
        switch (settings->canBind(m_about, in.key, &other)) {
        case KeyTake::Free:  settings->bind(m_about, in.key); m_ask = PauseAsk::None; break;
        case KeyTake::Clash: m_key = in.key; ask(PauseAsk::KeyClash, m_about, 0); break;
        default:             m_refused = L"That one the game keeps for itself. Press another."; break;
        }
        return;
    }
    if (in.left || in.right || in.up || in.below) m_answer = 1 - m_answer;
    if (in.enter) settle(m_answer);
}

void PauseMenu::update(const PauseInput& in, const DevUI& ui) {
    const float rate = settings->on(Opt::StillMenus) ? 1e6f : 1.0f / kOpening;
    m_show = clampf(m_show + (m_open ? 1.0f : -1.0f) * rate * clampf(in.dt, 0.0f, 0.1f), 0.0f, 1.0f);
    m_told = std::max(m_told - in.dt, 0.0f);
    if (!m_open) { m_wait = m_wait && in.held; return; }
    // The very press that opened it must not close it again.
    if (m_fresh) {
        m_fresh = false;
        m_mx = in.mouseX; m_my = in.mouseY;
        return;
    }
    const PauseLayout L = layout(ui, in.w, in.h);
    if (m_ask != PauseAsk::None) updateAsk(in, L);
    else {
        const int rows = (int)L.rows.size();
        const bool inPage = m_page != PausePage::Root;
        if (inPage && (m_row < 0 || m_row >= rows)) { m_row = -1; moveRow(L, 1); }
        const bool moved = in.mouseX != m_mx || in.mouseY != m_my;
        if (!in.down) m_drag = -1;

        // ---- the mouse ----
        const PauseHit* at = nullptr;
        for (const PauseHit& hit : L.hits) if (hit.box.has(in.mouseX, in.mouseY)) at = &hit;
        const PauseHit* slid = nullptr;
        for (const PauseHit& hit : L.hits) if (hit.kind == HitKind::Slide && hit.ref == m_drag) slid = &hit;
        if (at && (moved || in.clicked)) {
            if (at->kind == HitKind::Item && !inPage) m_item = (PauseItem)at->ref;
            else if (at->kind != HitKind::Item && at->kind != HitKind::Tab && m_drag < 0) { m_row = at->ref; m_erase = at->kind == HitKind::Erase; }
        }
        if (at && in.clicked) {
            const PauseRow* r = at->kind == HitKind::Item || at->kind == HitKind::Tab ? nullptr : &L.rows[(size_t)at->ref];
            switch (at->kind) {
            case HitKind::Item:  press((PauseItem)at->ref); break;
            case HitKind::Tab:   go(m_page, at->ref); break;
            case HitKind::Row:   use(*r); break;
            case HitKind::Erase: ask(PauseAsk::Erase, r->ref, 1); break;
            case HitKind::Slide: m_drag = at->ref; slid = at; break;
            default:
                if (r->kind == RowKind::Quality) settings->setQuality((Quality)clampf((float)settings->quality() + (at->kind == HitKind::More ? 1.0f : -1.0f), 0.0f, 3.0f));
                else settings->nudge((Opt)r->ref, at->kind == HitKind::More ? 1 : -1);
            }
        }
        if (m_drag >= 0 && slid) {
            const float in01 = saturate((in.mouseX - slid->box.x - 8.0f * L.s) / std::max(slid->box.w - 16.0f * L.s, 1.0f));
            const OptDef& d = optDef((Opt)L.rows[(size_t)m_drag].ref);
            settings->set(d.id, lerpf(d.lo, d.hi, in01));
        }
        if (in.wheel != 0.0f) m_top = (int)clampf((float)std::min(m_top, L.last) - (in.wheel > 0 ? 2.0f : -2.0f), 0.0f, (float)L.last);

        // ---- the keys ----
        if (m_open && m_ask == PauseAsk::None && !in.clicked) {
            if (in.back) {
                if (inPage && !pagesOnly) go(PausePage::Root, 0);
                else close();
            } else if (!inPage) {
                const int n = (int)PauseItem::Count;
                if (in.below) m_item = (PauseItem)(((int)m_item + 1) % n);
                if (in.up) m_item = (PauseItem)(((int)m_item + n - 1) % n);
                if (in.enter || in.right) press(m_item);
            } else if (in.pageOn || in.pageBack) turn(in.pageOn ? 1 : -1);
            else if (m_row >= 0) {
                if (in.below) moveRow(L, 1);
                if (in.up) moveRow(L, -1);
                if (in.below || in.up) showRow(ui, in.w, in.h);
                const PauseRow r = L.rows[(size_t)m_row];
                const bool kept = r.kind == RowKind::Slot && slots->slot(r.ref).used;
                if (in.left != in.right) {
                    const int by = in.right ? 1 : -1;
                    if (r.kind == RowKind::Option) settings->nudge((Opt)r.ref, by);
                    else if (r.kind == RowKind::Quality) settings->setQuality((Quality)clampf((float)settings->quality() + (float)by, 0.0f, 3.0f));
                    else m_erase = kept && in.right;
                }
                if (kept && (in.remove || (in.enter && m_erase))) ask(PauseAsk::Erase, r.ref, 1);
                else if (in.enter) use(r);
            }
        }
    }
    m_mx = in.mouseX; m_my = in.mouseY;
    if (settings->revision() != m_rev) {
        m_rev = settings->revision();
        m_dirty = true;
        say(PauseDo::Settings);
    }
}

} // namespace pm
