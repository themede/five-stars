// PauseMenuDraw.cpp - the menu, the notices and the hints, painted. See PauseMenu.h, and
// Look.h for the parts it is made of.
#include "PauseMenu.h"
#include <algorithm>
#include <cmath>
#include "Look.h"

namespace pm {
using namespace look;
namespace {
Box at(const PauseBox& b) { return { b.x, b.y, b.w, b.h }; }
const wchar_t kSigns[(int)PauseItem::Count] = { uimark::Play, uimark::Map, uimark::Journal, uimark::Sliders, uimark::Keys, uimark::Save, uimark::Load, uimark::Home, uimark::Leave };
}

struct PausePainter {
    const PauseMenu& M;
    const PauseLayout& L;
    Pen p;
    const float s, line;

    PausePainter(const PauseMenu& menu, const PauseLayout& lay, DevUI& ui, float fade) : M(menu), L(lay), p(ui, fade), s(lay.s), line(lay.line) {}

    const PauseBox* hitOf(HitKind k, int ref) const {
        for (const PauseHit& h : L.hits) if (h.kind == k && h.ref == ref) return &h.box;
        return nullptr;
    }

    void column() const {
        const PauseBox& c = L.column;
        const std::wstring over = say(L"Paused");
        p.text(UiFont::Caption, c.x + 14.0f * s, c.y, over, kLamp);
        if (M.moment.online) p.text(UiFont::Caption, c.x + 24.0f * s + p.width(UiFont::Caption, over), c.y, say(L"online"), kSoft);
        const bool root = M.m_page == PausePage::Root;
        for (int i = 0; i < (int)PauseItem::Count; ++i) {
            const Box b = at(L.items[i]);
            const bool on = i == (int)M.m_item;
            if (on) p.lampRow(b, 1.0f);
            const UiColor ink = on ? kInk : faded(kSoft, root ? 1.0f : 0.72f);
            p.mark(kSigns[i], b.x + 14.0f * s, b.y + 0.5f * (b.h - p.markSize()), on ? kLamp : faded(ink, 0.8f));
            p.text(UiFont::Head, b.x + 26.0f * s + p.markSize(), b.y + 0.5f * (b.h - p.line(UiFont::Head)), say(pauseItemName((PauseItem)i)), ink);
            if (i == (int)PauseItem::Journal && M.journal && M.journal->fresh() > 0) {
                const std::wstring n = std::to_wstring(std::min(M.journal->fresh(), 99));
                const float bw = std::max(p.width(UiFont::Caption, n) + 11.0f * s, p.capHeight());
                const Box badge{ b.x + b.w - bw - 6.0f * s, b.y + 0.5f * (b.h - p.capHeight()), bw, p.capHeight() };
                p.fill(badge, kLamp, 0.5f * badge.h);
                p.inBox(UiFont::Caption, badge, n, kOnLamp);
            }
        }
    }

    std::wstring title() const {
        switch (M.m_page) {
        case PausePage::Settings: return say(L"Settings");
        case PausePage::Save:     return say(L"Save");
        case PausePage::Load:     return say(L"Load");
        default:                  return say(L"Journal");
        }
    }
    std::wstring count() const {
        const Journal* J = M.journal;
        if (!J || M.m_page != PausePage::Journal) return {};
        auto of = [](int a, size_t b) { return say(std::to_wstring(a) + L" of " + std::to_wstring(b)); };
        if (M.m_tab == 1) return of(J->foundHere(), J->places().size());
        if (M.m_tab == 2) return of(J->goalsDone(), (size_t)goalCount());
        if (M.m_tab == 3) return of(J->notesKnown(), (size_t)noteCount());
        return {};
    }

    // The right-hand side of a row that has a value to choose.
    void control(int i, const PauseRow& r, const Box& box, bool on, float a) const {
        const float ty = box.y + 0.5f * (box.h - line), end = box.x + box.w - 14.0f * s;
        const UiColor ink = faded(on ? kInk : kSoft, a);
        if (const PauseBox* less = hitOf(HitKind::Less, i)) {
            const PauseBox* more = hitOf(HitKind::More, i);
            const UiColor way = faded(on ? kLamp : kFaint, a);
            p.markIn(uimark::Left, at(*less), way);
            p.markIn(uimark::Right, at(*more), way);
            p.inBox(UiFont::TextStrong, { less->x + less->w, box.y, more->x - less->x - less->w, box.h }, r.value, ink);
        } else if (const PauseBox* track = hitOf(HitKind::Slide, i)) {
            const OptDef& d = optDef((Opt)r.ref);
            const float in = 8.0f * s, span = d.hi - d.lo;
            Pen q = p;
            q.show *= a;
            q.slider({ track->x + in, track->y, track->w - 2.0f * in, track->h }, (M.settings->get(d.id) - d.lo) / span, (d.def - d.lo) / span, on);
            p.right(UiFont::TextStrong, end, ty, r.value, ink);
        } else {
            const float w = 36.0f * s, h = 19.0f * s;
            Pen q = p;
            q.show *= a;
            q.toggle({ end - w, box.y + 0.5f * (box.h - h), w, h }, M.settings->on((Opt)r.ref) ? 1.0f : 0.0f, on);
        }
    }

    void tile(int i, const PauseRow& r, const Box& b) const {
        if (i == 0) {
            const PauseMoment& m = M.moment;
            const std::wstring hour = L.rows[2].value;
            p.text(UiFont::Display, b.x, b.y, p.fit(UiFont::Display, r.value.empty() ? L.rows[1].value : r.value, b.w), kInk);
            const float y = b.y + p.line(UiFont::Display) + 4.0f * s;
            p.text(UiFont::TextStrong, b.x, y, hour, kLamp);
            if (!m.place.empty()) p.text(UiFont::Text, b.x + p.width(UiFont::TextStrong, hour) + 10.0f * s, y, L.rows[1].value, kSoft);
            return;
        }
        if (r.kind == RowKind::Words) { p.draw(p.flow(UiFont::Text, r.title, b.w, 9), b.x, b.y + 6.0f * s, kSoft); return; }
        p.fill(b, kSheet, kRoundSmall * s);
        const float in = 13.0f * s;
        p.text(UiFont::Caption, b.x + in, b.y + 10.0f * s, p.fit(UiFont::Caption, r.title, b.w - 2.0f * in), kFaint);
        // A long one, a date, in smaller letters rather than cut.
        const UiFont f = p.width(UiFont::Head, r.value) <= b.w - 2.0f * in ? UiFont::Head : p.width(UiFont::TextStrong, r.value) <= b.w - 2.0f * in ? UiFont::TextStrong : UiFont::Caption;
        p.text(f, b.x + in, b.y + 12.0f * s + p.line(UiFont::Caption) + 0.5f * (p.line(UiFont::Head) - p.line(f)), p.fit(f, r.value, b.w - 2.0f * in), kInk);
    }

    // In smaller letters before it is cut.
    void small(float x, float y, const std::wstring& t, float room, const UiColor& c) const {
        const UiFont f = p.width(UiFont::Text, t) <= room ? UiFont::Text : UiFont::Caption;
        p.text(f, x, y, p.fit(f, t, room), c);
    }

    void row(int i, const PauseRow& r, const Box& box) const {
        if (M.m_page == PausePage::Root) { tile(i, r, box); return; }
        const float x = box.x + 14.0f * s, end = box.x + box.w - 14.0f * s, ty = box.y + 0.5f * (box.h - line);
        const bool on = i == M.m_row && r.live();
        const float a = r.able ? 1.0f : 0.5f;
        if (r.kind == RowKind::Heading) { p.text(UiFont::Caption, x, box.y + box.h - p.line(UiFont::Caption) - 3.0f * s, r.title, kLamp); return; }
        if (r.kind == RowKind::Words) { p.draw(p.flow(UiFont::Text, r.title, box.w - 24.0f * s, 9), x, box.y + 6.0f * s, kSoft); return; }
        if (on) p.lampRow(box, 1.0f); else p.fill({ box.x, box.y + box.h, box.w, p.hair() }, faded(kLine, 0.45f));
        const UiColor ink = faded(on ? kInk : kSoft, a), dim = faded(kFaint, on ? 1.4f : 1.2f);
        const float y0 = box.y + 7.0f * s, under = y0 + line + 2.0f * s;
        switch (r.kind) {
        case RowKind::Fact: {
            const std::wstring v = p.fit(UiFont::TextStrong, r.value, 0.6f * box.w);
            p.text(UiFont::Text, x, ty, p.fit(UiFont::Text, r.title, end - x - p.width(UiFont::TextStrong, v) - 12.0f * s), ink);
            p.right(UiFont::TextStrong, end, ty, v, kInk);
            break;
        }
        case RowKind::Option: case RowKind::Quality:
            p.text(UiFont::Text, x, ty, r.title, ink);
            control(i, r, box, on, a);
            break;
        case RowKind::Key: {
            const bool mine = M.settings->key(r.ref) != keyDef(r.ref).vk;
            p.text(UiFont::Text, x, ty, r.title, ink);
            p.cap(end - p.capWidth(r.value), box.y + 0.5f * (box.h - p.capHeight()), r.value, mine ? Cap::Lit : Cap::Menu);
            break;
        }
        case RowKind::Reset: p.text(UiFont::Text, x, ty, r.title, ink); break;
        case RowKind::Slot: {
            const bool used = M.slots->slot(r.ref).used;
            p.text(UiFont::TextStrong, x, y0, p.fit(UiFont::TextStrong, r.title, end - x - p.width(UiFont::Text, r.value) - 14.0f * s), faded(kInk, r.able && used ? 1.0f : 0.6f));
            p.right(UiFont::Text, end, y0, r.value, dim);
            const PauseBox* erase = hitOf(HitKind::Erase, i);
            p.text(UiFont::Text, x, under, p.fit(UiFont::Text, r.line, (erase ? erase->x : end) - x - 10.0f * s), used && !r.able && !M.moment.noSave ? kBad : dim);
            if (erase && on) {
                p.fill(at(*erase), M.m_erase ? kBad : UiColor(1, 1, 1, 0.08f), kRoundSmall * s);
                p.inBox(UiFont::Text, at(*erase), say(L"Delete"), M.m_erase ? kOnLamp : kSoft);
            }
            break;
        }
        case RowKind::Place: {
            const float tx = x + p.markSize() + 10.0f * s;
            p.mark(uimark::Pin, x, y0 + 0.5f * (line - p.markSize()), r.able ? kLamp : faded(kFaint, 0.7f));
            p.text(UiFont::TextStrong, tx, y0, r.title, r.able ? kInk : dim);
            if (on) p.right(UiFont::Text, end, y0, r.value, kLamp);
            small(tx, under, r.line, end - tx, dim);
            break;
        }
        case RowKind::Goal: {
            const float share = M.journal->progress(r.ref), mw = 100.0f * s, tx = x + p.markSize() + 10.0f * s;
            p.mark(r.able ? uimark::Check : uimark::Trophy, x, y0 + 0.5f * (line - p.markSize()), r.able ? kGood : faded(kFaint, 0.8f));
            p.text(UiFont::TextStrong, tx, y0, r.title, r.able || on ? kInk : kSoft);
            p.right(UiFont::Text, end, y0, r.value, r.able ? kGood : kSoft);
            // With large letters the words need the room: the value above says the same as the bar.
            const bool bar = p.width(UiFont::Text, r.line) < end - tx - mw - 12.0f * s;
            small(tx, under, r.line, bar ? end - tx - mw - 12.0f * s : end - tx, dim);
            if (bar) p.meter({ end - mw, under + 0.5f * line - 2.0f * s, mw, 4.0f * s }, share, r.able ? kGood : kLamp);
            break;
        }
        case RowKind::Note:
            p.text(UiFont::TextStrong, x, box.y + 8.0f * s, r.title, on ? kInk : kSoft);
            p.draw(p.flow(UiFont::Text, r.line, L.list.w - 36.0f * s, 12), x, box.y + 11.0f * s + line, kSoft);
            break;
        default: break;
        }
    }

    void foot() const {
        const Box f = at(L.foot);
        std::wstring t;
        UiColor c = kSoft;
        if (M.m_told > 0.0f) {
            t = say(M.m_text);
            c = M.m_toldBad ? kBad : kLamp;
        } else if (M.m_row >= 0 && M.m_row < (int)L.rows.size()) {
            const PauseRow& r = L.rows[(size_t)M.m_row];
            if (r.kind == RowKind::Quality) t = say(L"Everything below at once, as far as it costs time to draw.");
            if (r.kind == RowKind::Key) t = say(L"Enter, then the key you want.");
            if (r.kind == RowKind::Option) {
                t = say(optDef((Opt)r.ref).help);
                if (optDef((Opt)r.ref).restart) t += L" " + say(L"From the next start on.");
            }
            if (r.kind == RowKind::Slot && r.able) t = say(M.m_page == PausePage::Save ? L"Enter: save here." : L"Enter: go on from here.");
        }
        if (t.empty()) return;
        p.rule(f.x, f.y, f.w);
        p.draw(p.flow(UiFont::Text, t, f.w - 14.0f * s, 2), f.x + 14.0f * s, f.y + 9.0f * s, c);
    }

    void card() const {
        const PauseMenu::Question q = M.question();
        const Box c = at(L.card);
        const float in = 24.0f * s;
        p.text(UiFont::Head, c.x + in, c.y + in, p.fit(UiFont::Head, q.title, c.w - 2.0f * in), kInk);
        p.draw(p.flow(UiFont::Text, q.text, c.w - 2.0f * in, 8), c.x + in, c.y + in + p.line(UiFont::Head) + 8.0f * s, kSoft);
        for (const PauseHit& h : L.hits) {
            const bool on = h.ref == M.m_answer;
            p.fill(at(h.box), on ? kLamp : UiColor(1, 1, 1, 0.09f), kRoundSmall * s);
            p.inBox(UiFont::TextStrong, at(h.box), q.answers[h.ref], on ? kOnLamp : kInk);
        }
    }

    void page() const {
        const Box panel = at(L.panel);
        if (M.pagesOnly) p.glass(panel, UiColor(0.030f, 0.038f, 0.054f, 0.76f));        // the street behind it is not veiled
        else p.fill(panel, UiColor(0.020f, 0.026f, 0.038f, 0.50f), kRound * s);
        p.outline(panel, UiColor(1, 1, 1, 0.075f), kRound * s, p.hair());
        if (M.m_ask != PauseAsk::None) { card(); return; }
        if (M.m_page != PausePage::Root) {
            const float y = panel.y + 16.0f * s, x = L.list.x + 14.0f * s;
            p.text(UiFont::Head, x, y, title(), kInk);
            p.right(UiFont::Text, L.list.x + L.list.w - 26.0f * s, y + 0.5f * (p.line(UiFont::Head) - line), count(), kSoft);
        }
        const int n = M.tabCount();
        for (int i = 0; i < n; ++i) {
            const PauseBox* b = hitOf(HitKind::Tab, i);
            if (!b) continue;
            const bool on = i == M.m_tab;
            p.inBox(UiFont::TextStrong, at(*b), say(M.tabName(i)), on ? kInk : kFaint);
            if (on) {
                const float h = std::max(3.0f * s, 2.0f);
                p.soft({ b->x + 8.0f * s, b->y + b->h - h, b->w - 16.0f * s, h }, 0.5f * h, 10.0f * s, faded(kLamp, 0.5f));
                p.fill({ b->x + 8.0f * s, b->y + b->h - h, b->w - 16.0f * s, h }, kLamp, 0.5f * h);
            }
        }
        if (n) p.rule(L.list.x, L.list.y - 7.0f * s, L.list.w);
        for (size_t k = 0; k < L.shown.size(); ++k) row(L.shown[k], L.rows[(size_t)L.shown[k]], at(L.boxes[k]));
        if (L.last > 0 && !L.shown.empty())
            p.scroll({ L.list.x + L.list.w - 4.0f * s, L.list.y, 4.0f * s, L.list.h }, (float)std::min(L.shown.front(), L.last) / (float)L.last, (float)L.shown.size() / (float)L.rows.size());
        foot();
    }

    void legend(float w, float h) const {
        std::vector<PromptPart> t;
        auto add = [&](std::vector<std::wstring> keys, const wchar_t* what) { for (std::wstring& k : keys) k = say(k); t.push_back({ keys, say(what) }); };
        const std::vector<std::wstring> across = { L"\u2190", L"\u2192" }, down = { L"\u2191", L"\u2193" };
        if (M.m_ask == PauseAsk::KeyWait) add({ L"Esc" }, L"Leave it as it is");
        else if (M.m_ask != PauseAsk::None) { add(across, L"Choose"); add({ L"Enter" }, L"Answer"); add({ L"Esc" }, L"Leave it"); }
        else {
            add(down, L"Choose");
            if (M.m_page == PausePage::Root) add({ L"Enter" }, L"Open");
            if (M.m_page == PausePage::Settings) add(across, L"Change");
            if (M.tabCount()) add({ L"Q", L"E" }, L"Page");
            if (M.m_page == PausePage::Journal && M.m_tab == 1) add({ L"Enter" }, L"Mark on the map");
            if (M.m_page == PausePage::Save || M.m_page == PausePage::Load) { add({ L"Enter" }, M.m_page == PausePage::Save ? L"Save" : L"Load"); add({ L"Del" }, L"Delete"); }
            add({ L"Esc" }, M.m_page == PausePage::Root ? L"Back to the game" : L"Back");
        }
        const float x = L.column.x + 14.0f * s;
        while (t.size() > 1 && p.prompt(0, 0, t, kSoft, true) > w - 2.0f * x) t.erase(t.end() - 2);
        p.prompt(x, h - p.capHeight() - 18.0f * s, t, kSoft, false, Cap::Menu, 0.0f);
    }
};

void PauseMenu::draw(DevUI& ui, float w, float h) const {
    if (m_show <= 0.0f || !settings) return;
    const PauseLayout L = layout(ui, w, h);
    const float e = ease(m_show);
    PausePainter p(*this, L, ui, e);
    if (!pagesOnly) {
        p.p.glass({ 0, 0, w, h }, kVeil, 0.0f);
        p.p.fade({ 0, 0, 0.5f * w, h }, UiColor(0.01f, 0.014f, 0.022f, 0.55f), UiColor(0.01f, 0.014f, 0.022f, 0.0f));
    }
    p.p.dx = -(1.0f - e) * std::min(22.0f * L.s, 0.5f * L.column.x);
    if (!pagesOnly) p.column();
    p.legend(w, h);
    p.p.dx = -p.p.dx;
    p.page();
}

void drawNotices(DevUI& ui, float w, float h, const Settings& set, const Journal& journal, const Hints& hints) {
    (void)h;
    const look::Pen p(ui);
    float shown = 0.0f;
    if (const Toast* note = journal.toast(shown)) {
        const bool place = note->kind == ToastKind::Place, titled = note->kind != ToastKind::Info;
        p.notice(!titled ? uimark::Journal : place ? uimark::Pin : uimark::Trophy, titled ? look::say(place ? L"New place" : L"Achievement") : L"",
                 look::say(note->title), look::say(note->text), p.u(look::kEdge) + ui.dock(DevUI::Dock::TopRight), shown);
    }
    const int i = hints.current(shown);
    if (i < 0) return;
    // A hint: over the speed or the weapon, and gone when it has been read.
    const float cw = std::min(p.u(330.0f), 0.30f * w), in = p.u(14.0f), room = cw - 2.0f * in;
    const look::Flow title = p.flow(UiFont::TextStrong, look::say(hintDef(i).title), room - p.markSize() - p.u(8.0f), 2), text = p.flow(UiFont::Text, set.withKeys(look::say(hintDef(i).text).c_str(), true), room, 7);
    const float ch = title.high() + text.high() + p.u(25.0f);
    look::Pen q = p;
    q.show = look::ease(shown);
    q.dx = (1.0f - look::ease(shown)) * p.u(28.0f);
    const look::Box box{ w - p.u(look::kEdge) - cw, p.stack(DevUI::Dock::BottomRight, ch), cw, ch };
    q.glass(box);
    q.mark(uimark::Lamp, box.x + in, box.y + p.u(10.0f) + 0.5f * (title.pitch - p.markSize()), look::kLamp);
    q.draw(title, box.x + in + p.markSize() + p.u(8.0f), box.y + p.u(10.0f), look::kInk);
    q.draw(text, box.x + in, box.y + p.u(13.0f) + title.high(), look::kSoft);
}

} // namespace pm
