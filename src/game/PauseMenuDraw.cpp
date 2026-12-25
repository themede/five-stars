// PauseMenuDraw.cpp - the menu, the notices and the hints, painted. See PauseMenu.h.
#include "PauseMenu.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// A word may be of two colours: "F," is a key and a comma.
struct Run  { std::wstring text; bool key; };
struct Word { std::vector<Run> runs; size_t letters = 0; };

std::vector<Word> wordsOf(const std::wstring& text) {
    std::vector<Word> all;
    Word w;
    bool key = false;
    auto put = [&](wchar_t c) {
        if (w.runs.empty() || w.runs.back().key != key) w.runs.push_back({ {}, key });
        w.runs.back().text += c;
        ++w.letters;
    };
    for (wchar_t c : text) {
        if (c == 1) key = true;
        else if (c == 2) key = false;
        else if (c == L' ' && !key) { if (w.letters) all.push_back(w); w = Word(); }
        else put(c);
    }
    if (w.letters) all.push_back(w);
    return all;
}

UiColor faded(UiColor c, float by) { c.a *= by; return c; }

// Draws moved by dx and faded: a thing on its way in or out is drawn as if it were there.
struct Brush {
    DevUI& ui;
    float  a = 1.0f, dx = 0.0f;
    void rect(const PauseBox& b, const UiColor& c) const { ui.fillRect(b.x + dx, b.y, b.w, b.h, faded(c, a)); }
    void rect(float x, float y, float w, float h, const UiColor& c) const { rect({ x, y, w, h }, c); }
    void line(float x0, float y0, float x1, float y1, const UiColor& c, float t) const { ui.line2(x0 + dx, y0, x1 + dx, y1, faded(c, a), t); }
    void text(float x, float y, const std::wstring& s, const UiColor& c) const { ui.textAt(x + dx, y, s.c_str(), faded(c, a)); }
    void right(float x, float y, const std::wstring& s, const UiColor& c) const { ui.textRight(x + dx, y, s.c_str(), faded(c, a)); }
    void middle(const PauseBox& b, const std::wstring& s, const UiColor& c) const {
        text(b.x + 0.5f * (b.w - ui.measureText(s.c_str())), b.y + 0.5f * (b.h - ui.lineHeight()), s, c);
    }
    int flow(const std::wstring& s, float x, float y, float w, int most, const UiColor& ink, const UiColor& key) const {
        return flowText(ui, s, w, most, &ui, x + dx, y, faded(ink, a), faded(key, a));
    }
};
} // namespace

std::wstring fitText(const DevUI& m, const std::wstring& text, float w) {
    if (m.measureText(text.c_str()) <= w) return text;
    std::wstring s = text;
    while (!s.empty() && m.measureText((s + L"..").c_str()) > w) s.pop_back();
    while (!s.empty() && s.back() == L' ') s.pop_back();
    return s + L"..";
}

int flowText(const DevUI& m, const std::wstring& text, float w, int most, DevUI* ui, float x, float y,
             const UiColor& ink, const UiColor& key) {
    const float letter = m.charWidth();
    const size_t across = (size_t)std::max(w / letter, 4.0f);
    int lines = 0;
    size_t used = 0;
    for (const Word& word : wordsOf(text)) {
        if (lines == 0 || used + 1 + word.letters > across) {
            if (lines == most) break;
            ++lines;
            used = 0;
        } else ++used;
        for (const Run& r : word.runs) {
            if (ui) ui->textAt(x + (float)used * letter, y + (float)(lines - 1) * m.lineHeight(), r.text.c_str(), r.key ? key : ink);
            used += r.text.size();
        }
    }
    return lines;
}

UiTheme::UiTheme(const Settings* s) {
    const int palette = s ? s->pick(Opt::Palette) : 0;
    const bool contrast = s && s->on(Opt::HighContrast);
    auto c = [&](float r, float g, float b, float a = 1.0f) { return settingsColor(UiColor(r, g, b, a), palette, contrast); };
    ink     = c(0.94f, 0.96f, 0.98f);
    dim     = c(0.60f, 0.66f, 0.74f);
    gold    = c(0.96f, 0.68f, 0.26f);
    plate   = c(0.045f, 0.058f, 0.080f, 0.88f);
    plateOn = c(0.13f, 0.17f, 0.24f, 0.96f);
    panel   = c(0.030f, 0.040f, 0.056f, 0.92f);
    shade   = UiColor(0.012f, 0.018f, 0.030f, contrast ? 0.80f : 0.62f);
    slot    = contrast ? UiColor(0.30f, 0.32f, 0.35f) : UiColor(0.16f, 0.19f, 0.24f);
    good    = c(0.36f, 0.80f, 0.48f);
    bad     = c(0.95f, 0.42f, 0.28f);
    blue    = c(0.36f, 0.75f, 1.00f);
}

struct PausePainter {
    const PauseMenu& M;
    const PauseLayout& L;
    const UiTheme t;
    Brush b;
    const float s, line;

    PausePainter(const PauseMenu& menu, const PauseLayout& lay, DevUI& ui, float fade)
        : M(menu), L(lay), t(menu.settings), b{ ui, fade, 0.0f }, s(lay.s), line(lay.line) {}

    const PauseBox* hitOf(HitKind k, int ref) const {
        for (const PauseHit& h : L.hits) if (h.kind == k && h.ref == ref) return &h.box;
        return nullptr;
    }

    void column() const {
        const PauseBox& c = L.column;
        b.rect(c.x, c.y, 44.0f * s, 4.0f * s, t.gold);
        b.text(c.x, c.y + 12.0f * s, L"PAUSED", t.ink);
        if (M.moment.online) b.text(c.x, c.y + 12.0f * s + line * 1.1f, L"online", t.dim);
        const bool root = M.m_page == PausePage::Root;
        for (int i = 0; i < (int)PauseItem::Count; ++i) {
            const PauseBox& box = L.items[i];
            const bool on = i == (int)M.m_item;
            b.rect(box, on ? t.plateOn : t.plate);
            if (on) b.rect(box.x, box.y, 4.0f * s, box.h, t.gold);
            const float a = on || root ? 1.0f : 0.62f;
            b.text(box.x + 18.0f * s, box.y + 7.0f * s, pauseItemName((PauseItem)i), faded(on ? t.ink : t.dim, a));
            if (i == (int)PauseItem::Journal && M.journal && M.journal->fresh() > 0)
                b.right(box.x + box.w - 10.0f * s, box.y + 7.0f * s, std::to_wstring(std::min(M.journal->fresh(), 99)) + L" new", t.gold);
        }
    }

    std::wstring title() const {
        const Journal* J = M.journal;
        switch (M.m_page) {
        case PausePage::Root:     return L"Where you stand";
        case PausePage::Settings: return L"Settings";
        case PausePage::Save:     return L"Save";
        case PausePage::Load:     return L"Load";
        default: break;
        }
        std::wstring got = L"Journal";
        if (J && M.m_tab == 1) got += L"   " + std::to_wstring(J->foundHere()) + L" of " + std::to_wstring(J->places().size()) + L" found here";
        if (J && M.m_tab == 2) got += L"   " + std::to_wstring(J->goalsDone()) + L" of " + std::to_wstring(goalCount());
        if (J && M.m_tab == 3) got += L"   " + std::to_wstring(J->notesKnown()) + L" of " + std::to_wstring(noteCount());
        return got;
    }

    void chevron(const PauseBox& at, int way, const UiColor& c) const {
        const float x = at.x + 0.5f * at.w, y = at.y + 0.5f * at.h, r = 4.5f * s;
        b.line(x - way * r * 0.5f, y - r, x + way * r * 0.5f, y, c, 2.0f * s);
        b.line(x + way * r * 0.5f, y, x - way * r * 0.5f, y + r, c, 2.0f * s);
    }
    void meter(const PauseBox& at, float share, const UiColor& c) const {
        b.rect(at, t.slot);
        b.rect(at.x, at.y, at.w * saturate(share), at.h, c);
    }

    // The right-hand side of a row that has a value to choose.
    void control(int i, const PauseRow& r, const PauseBox& box, bool on, float a) const {
        const float ty = box.y + 5.0f * s, end = box.x + box.w - 14.0f * s;
        const UiColor ink = faded(on ? t.ink : t.dim, a), hot = faded(t.gold, a);
        if (const PauseBox* less = hitOf(HitKind::Less, i)) {
            const PauseBox* more = hitOf(HitKind::More, i);
            chevron(*less, -1, on ? hot : ink);
            chevron(*more, 1, on ? hot : ink);
            b.middle({ less->x + less->w, box.y, more->x - less->x - less->w, box.h }, r.value, ink);
        } else if (const PauseBox* track = hitOf(HitKind::Slide, i)) {
            const OptDef& d = optDef((Opt)r.ref);
            const float share = (M.settings->get(d.id) - d.lo) / (d.hi - d.lo), in = 8.0f * s;
            const float x = track->x + in, w = track->w - 2.0f * in, y = track->y + 0.5f * track->h, k = 5.0f * s;
            meter({ x, y - 2.0f * s, w, 4.0f * s }, share, hot);
            // Where it was made to stand.
            b.rect(x + w * (d.def - d.lo) / (d.hi - d.lo) - 0.5f * s, y - 5.0f * s, 1.5f * s, 10.0f * s, faded(t.dim, 0.6f * a));
            b.rect(x + w * share - 0.7f * k, y - 1.5f * k, 1.4f * k, 3.0f * k, on ? t.ink : ink);
            b.right(end, ty, r.value, ink);
        } else {
            const bool yes = M.settings->on((Opt)r.ref);
            const float w = 32.0f * s, h = 14.0f * s, y = box.y + 0.5f * (box.h - h);
            b.rect(end - w, y, w, h, yes ? hot : t.slot);
            b.rect(yes ? end - 0.5f * w : end - w + 2.0f * s, y + 2.0f * s, 0.5f * w - 2.0f * s, h - 4.0f * s, faded(yes ? t.ink : t.dim, a));
            b.right(end - w - 10.0f * s, ty, r.value, ink);
        }
    }

    void row(int i, const PauseRow& r, const PauseBox& box) const {
        const float x = box.x + 18.0f * s, end = box.x + box.w - 14.0f * s, ty = box.y + 5.0f * s;
        const bool on = i == M.m_row && r.live() && M.m_page != PausePage::Root;
        const float a = r.able ? 1.0f : 0.55f;
        if (r.kind == RowKind::Heading) {
            b.text(box.x, box.y + 11.0f * s, r.title, t.gold);
            return;
        }
        if (r.kind == RowKind::Words) {
            b.flow(r.title, x, box.y + 6.0f * s, box.w - 26.0f * s, 9, t.dim, t.gold);
            return;
        }
        if (M.m_page != PausePage::Root) b.rect(box, on ? t.plateOn : t.plate);
        else b.rect(box.x, box.y + box.h, box.w, 1.0f * s, faded(t.slot, 0.7f));
        if (on) b.rect(box.x, box.y, 4.0f * s, box.h, t.gold);
        const UiColor ink = faded(on || r.kind == RowKind::Slot ? t.ink : t.dim, a), dim = faded(t.dim, a);
        const float under = box.y + 9.0f * s + line;
        switch (r.kind) {
        case RowKind::Fact: {
            const float vw = b.ui.measureText(r.value.c_str());
            const std::wstring value = fitText(b.ui, r.value, 0.62f * box.w);
            b.text(x, ty, fitText(b.ui, r.title, end - x - std::min(vw, 0.62f * box.w) - 12.0f * s), t.dim);
            b.right(end, ty, value, t.ink);
            break;
        }
        case RowKind::Option: case RowKind::Quality:
            b.text(x, ty, r.title, faded(on ? t.ink : t.dim, a));
            control(i, r, box, on, a);
            break;
        case RowKind::Key: {
            const float w = std::max(b.ui.measureText(r.value.c_str()) + 16.0f * s, 34.0f * s);
            const PauseBox cap{ end - w, box.y + 3.0f * s, w, box.h - 6.0f * s };
            const bool mine = M.settings->key(r.ref) != keyDef(r.ref).vk;
            b.text(x, ty, r.title, ink);
            b.rect(cap, t.slot);
            b.rect(cap.x, cap.y + cap.h - 2.0f * s, cap.w, 2.0f * s, mine ? t.gold : faded(t.dim, 0.5f));
            b.middle(cap, r.value, mine ? t.gold : t.ink);
            break;
        }
        case RowKind::Reset: b.text(x, ty, r.title, ink); break;
        case RowKind::Slot: {
            const float vw = b.ui.measureText(r.value.c_str());
            const bool used = M.slots->slot(r.ref).used;
            b.text(x, ty, fitText(b.ui, r.title, end - x - vw - 14.0f * s), ink);
            b.right(end, ty, r.value, dim);
            const PauseBox* erase = hitOf(HitKind::Erase, i);
            const float stop = erase ? erase->x : end;
            b.text(x, under, fitText(b.ui, r.line, stop - x - 10.0f * s), used && !r.able && !M.moment.noSave ? t.bad : dim);
            if (erase && on) {
                if (M.m_erase) b.rect(*erase, t.bad);
                b.middle(*erase, L"Delete", M.m_erase ? t.panel : t.dim);
            }
            break;
        }
        case RowKind::Place: {
            const float k = 9.0f * s, my = ty + 0.5f * (line - k);
            const UiColor c = r.able ? t.gold : dim;
            if (r.able) b.rect(x, my, k, k, c);
            else {
                b.rect(x, my, k, 1.5f * s, c); b.rect(x, my + k - 1.5f * s, k, 1.5f * s, c);
                b.rect(x, my, 1.5f * s, k, c); b.rect(x + k - 1.5f * s, my, 1.5f * s, k, c);
            }
            b.text(x + k + 9.0f * s, ty, r.title, r.able ? t.ink : dim);
            if (on) b.right(end, ty, r.value, t.gold);
            b.text(x + k + 9.0f * s, under, fitText(b.ui, r.line, end - x - k - 9.0f * s), dim);
            break;
        }
        case RowKind::Goal: {
            const float share = M.journal->progress(r.ref);
            b.text(x, ty, r.title, r.able ? t.ink : t.dim);
            b.right(end, ty, r.value, r.able ? t.good : t.dim);
            b.text(x, under, fitText(b.ui, r.line, end - x - 110.0f * s), t.dim);
            meter({ end - 96.0f * s, under + 0.5f * line - 1.5f * s, 96.0f * s, 4.0f * s }, share, r.able ? t.good : t.gold);
            break;
        }
        case RowKind::Note:
            b.text(x, box.y + 7.0f * s, r.title, on ? t.ink : t.gold);
            b.flow(r.line, x, box.y + 10.0f * s + line, L.list.w - 36.0f * s, 12, t.dim, t.ink);
            break;
        default: break;
        }
    }

    void foot() const {
        const PauseBox& f = L.foot;
        if (M.m_page == PausePage::Root && M.m_told <= 0.0f) return;
        b.rect(f.x, f.y - 5.0f * s, f.w, 1.0f * s, t.slot);
        std::wstring say;
        UiColor c = t.dim;
        if (M.m_told > 0.0f) {
            say = M.m_text;
            c = M.m_toldBad ? t.bad : t.gold;
        } else if (M.m_row >= 0 && M.m_row < (int)L.rows.size()) {
            const PauseRow& r = L.rows[(size_t)M.m_row];
            if (r.kind == RowKind::Quality) say = L"Everything below at once, as far as it costs time to draw.";
            if (r.kind == RowKind::Key) say = L"Enter, then the key you want.";
            if (r.kind == RowKind::Option) {
                say = optDef((Opt)r.ref).help;
                if (optDef((Opt)r.ref).restart) say += L" From the next start on.";
            }
            if (r.kind == RowKind::Slot && r.able) say = M.m_page == PausePage::Save ? L"Enter: save here." : L"Enter: go on from here.";
        }
        b.flow(say, f.x + 2.0f * s, f.y + 3.0f * s, f.w - 4.0f * s, 2, c, t.gold);
    }

    void scrollBar() const {
        if (L.last <= 0 || L.shown.empty()) return;
        const PauseBox track{ L.list.x + L.list.w - 4.0f * s, L.list.y, 4.0f * s, L.list.h };
        const float n = (float)L.rows.size(), h = std::max(track.h * (float)L.shown.size() / n, 18.0f * s);
        const float at = (float)std::min(L.shown.front(), L.last) / (float)L.last;
        b.rect(track, faded(t.slot, 0.6f));
        b.rect(track.x, track.y + (track.h - std::min(h, track.h)) * at, track.w, std::min(h, track.h), t.dim);
    }

    void card() const {
        const PauseMenu::Question q = M.question();
        const float in = 20.0f * s;
        b.rect(L.card, t.plateOn);
        b.rect(L.card.x, L.card.y, L.card.w, 3.0f * s, t.gold);
        b.text(L.card.x + in, L.card.y + in, fitText(b.ui, q.title, L.card.w - 2.0f * in), t.ink);
        b.flow(q.text, L.card.x + in, L.card.y + in + 1.4f * line, L.card.w - 2.0f * in, 6, t.dim, t.gold);
        for (const PauseHit& h : L.hits) {
            const bool on = h.ref == M.m_answer;
            b.rect(h.box, on ? t.gold : t.slot);
            b.middle(h.box, q.answers[h.ref], on ? UiColor(0.03f, 0.04f, 0.056f) : t.ink);
        }
    }

    void page() const {
        b.rect(L.panel, t.panel);
        const float x = L.list.x;
        b.text(x, L.panel.y + 14.0f * s, title(), t.ink);
        for (int i = 0; i < M.tabCount(); ++i) {
            const PauseBox* box = hitOf(HitKind::Tab, i);
            if (!box) continue;
            const bool on = i == M.m_tab;
            b.rect(*box, on ? t.plateOn : t.plate);
            if (on) b.rect(box->x, box->y + box->h - 3.0f * s, box->w, 3.0f * s, t.gold);
            b.middle(*box, M.tabName(i), on ? t.ink : t.dim);
        }
        if (M.m_ask != PauseAsk::None) { card(); return; }
        for (size_t k = 0; k < L.shown.size(); ++k) row(L.shown[k], L.rows[(size_t)L.shown[k]], L.boxes[k]);
        scrollBar();
        foot();
    }

    void legend(float w, float h) const {
        const wchar_t* say = L"Up / Down: choose    Enter: open    Esc: back to the game";
        if (M.m_ask == PauseAsk::KeyWait) say = L"Esc: leave it as it is";
        else if (M.m_ask != PauseAsk::None) say = L"Left / Right: choose    Enter: answer    Esc: leave it";
        else if (M.m_page == PausePage::Settings) say = L"Up / Down: choose    Left / Right: change    Q / E: page    Esc: back";
        else if (M.m_page == PausePage::Journal) say = M.m_tab == 1 ? L"Up / Down: choose    Q / E: page    Enter: mark on the map    Esc: back" : L"Up / Down: look through    Q / E: page    Esc: back";
        else if (M.m_page != PausePage::Root) say = L"Up / Down: choose    Enter: use    Del: delete    Esc: back";
        b.text(L.column.x, h - 1.65f * line, fitText(b.ui, say, w - 2.0f * L.column.x), t.dim);
    }
};

void PauseMenu::draw(DevUI& ui, float w, float h) const {
    if (m_show <= 0.0f || !settings) return;
    const PauseLayout L = layout(ui, w, h);
    const float e = m_show * m_show * (3.0f - 2.0f * m_show);
    PausePainter p(*this, L, ui, e);
    p.b.rect(0, 0, w, h, p.t.shade);
    p.b.dx = -(1.0f - e) * std::min(26.0f * L.s, 0.5f * L.column.x);
    p.column();
    p.legend(w, h);
    p.b.dx = -p.b.dx;
    p.page();
}

void drawNotices(DevUI& ui, float w, float h, const Settings& set, const Journal& journal, const Hints& hints, bool lower) {
    const float s = std::max(ui.scale(), 0.6f), line = ui.lineHeight(), pad = 18.0f * s, in = 13.0f * s;
    const UiTheme t(&set);
    float shown = 0.0f;
    if (const Toast* note = journal.toast(shown)) {
        const bool titled = note->kind != ToastKind::Info;
        const float cw = std::min(0.36f * w, 330.0f * s), tw = cw - 2.0f * in;
        const int lines = flowText(ui, note->text, tw, 2);
        const float ch = (float)(1 + titled + lines) * line + 18.0f * s;
        const Brush b{ ui, shown, (1.0f - shown) * 0.8f * pad };
        const PauseBox box{ w - pad - cw, lower ? 0.36f * h : pad + 2.4f * line + 6.0f * s, cw, ch };
        b.rect(box, t.plate);
        b.rect(box.x, box.y, 3.0f * s, box.h, t.gold);
        float y = box.y + 8.0f * s;
        if (titled) { b.text(box.x + in, y, note->kind == ToastKind::Place ? L"New place" : L"Achievement", t.gold); y += line; }
        b.text(box.x + in, y, fitText(ui, note->title, tw), t.ink);
        b.flow(note->text, box.x + in, y + line, tw, 2, t.dim, t.gold);
    }
    const int i = hints.current(shown);
    if (i < 0) return;
    const float cw = std::min(0.36f * w, 370.0f * s), tw = cw - 2.0f * in;
    const std::wstring text = set.withKeys(hintDef(i).text, true);
    const float ch = (float)(1 + flowText(ui, text, tw, 6)) * line + 20.0f * s;
    const Brush b{ ui, shown, (1.0f - shown) * 0.8f * pad };
    const PauseBox box{ w - pad - cw, h - pad - 1.8f * line - ch, cw, ch };
    b.rect(box, t.plate);
    b.rect(box.x, box.y, box.w, 2.0f * s, t.gold);
    b.text(box.x + in, box.y + 9.0f * s, fitText(ui, hintDef(i).title, tw), t.ink);
    b.flow(text, box.x + in, box.y + 11.0f * s + line, tw, 6, t.dim, t.gold);
}

} // namespace pm
