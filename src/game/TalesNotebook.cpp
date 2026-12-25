// TalesNotebook.cpp - how the tales stand: the twelve of them, what was learnt, who was
// met, what is on paper and what came on the handset. All of it is worked out from
// TaleBook, so it can never know too much.
#include "TalesScreen.h"
#include "StoryPen.h"

namespace pm {
using namespace jobink;

void TaleScreen::open(const Tales& s, Page p) {
    m_open = true;
    m_page = p;
    m_pick = m_first = m_scroll = 0;
    m_picked = -1;
    const Tale* now = s.tale();
    for (int i = 0; i < (int)TaleScript::get().tales.size() && p == Page::Tales; ++i) if (now ? now == &TaleScript::get().tales[(size_t)i] : i == s.tracked()) m_pick = i;
}

void TaleScreen::frame(DevUI& ui, Tales& s, const StoryScreenInput& in, float w, float h, float dt) {
    StoryPen p(ui, w, h, trace);
    if (m_paper) {
        m_paperTime += dt;
        paper(p, *m_paper);
        // Not by the same press that ended the talk before it.
        if (in.back || (m_paperTime > 0.25f && (in.ui.navActivate || in.ui.mouseClicked))) m_paper = nullptr;
        return;
    }
    if (!m_open) return;
    if (in.back) { m_open = false; return; }
    auto turn = [&](Page to) { m_page = to; m_pick = m_first = m_scroll = 0; m_picked = -1; };
    if (in.nextPage) turn((Page)(((int)m_page + 1) % (int)Page::Count));

    const float pad = 24.0f * p.s, top = 1.9f * p.line, ty = 0.45f * p.line;
    p.fill(0, 0, w, h, kBack);
    p.fill(0, 0, w, top, kBar);
    p.fill(0, h - top, w, top, kBar);
    static const char* const kPages[(int)Page::Count] = { "PEOPLE'S TALES", "NOTES", "PEOPLE", "PAPERS", "MESSAGES" };
    float x = pad;
    for (int i = 0; i < (int)Page::Count; ++i) {
        const float ww = p.width(kPages[i]) + 2.0f * p.cell;
        const bool here = i == (int)m_page, over = jobInside(in.ui, x, 0, ww, top);
        if (here) p.fill(x, top - 3.0f * p.s, ww, 3.0f * p.s, kWay);
        p.text(x + p.cell, ty, kPages[i], here ? kInk : over ? kWay : kDim);
        if (over && in.ui.mouseClicked) turn((Page)i);
        x += ww + p.cell;
    }
    int over = 0;
    const std::vector<Tale>& all = TaleScript::get().tales;
    for (const Tale& t : all) over += s.book().over(t);
    const std::string count = jobText("%d of %d told", over, (int)all.size());
    if (p.width(count) < w - pad - x - p.cell) p.right(w - pad, ty, count, kGold);

    const Area a{ pad, top + 0.8f * p.line, w - 2.0f * pad, h - 2.0f * top - 1.6f * p.line };
    const char* hint = "Arrows: choose   Wheel: read on   Tab: next page   Esc: close";
    switch (m_page) {
    case Page::Notes:    pages(p, s, in, a); break;
    case Page::People:   people(p, s, in, a); break;
    case Page::Papers:   papers(p, s, in, a); hint = "Arrows: choose   Enter: hold it up   Tab: next page   Esc: close"; break;
    case Page::Messages: messages(p, s, in, a); hint = "Arrows, wheel: read on   Tab: next page   Esc: close"; break;
    default:             tales(p, s, in, a); hint = "Arrows: choose   Enter: go after it   Wheel: read on   Tab: next page   Esc: close";
    }
    p.text(pad, h - top + ty, hint, kDim, w - 2.0f * pad);
}

// ===================================== parts =======================================
bool TaleScreen::list(StoryPen& p, const StoryScreenInput& in, const Area& a, const std::vector<std::string>& rows, const std::vector<std::string>& tails) {
    const int n = (int)rows.size();
    if (!n) return false;
    const float pitch = std::min(1.9f * p.line, std::max(a.h / (float)n, 1.45f * p.line)), rowH = pitch - 3.0f * p.s, in0 = 0.5f * (rowH - p.line);
    const int fits = std::max((int)((a.h + 3.0f * p.s) / pitch + 0.01f), 1);
    if (in.ui.navDown) m_pick = (m_pick + 1) % n;
    if (in.ui.navUp) m_pick = (m_pick + n - 1) % n;
    m_pick = std::min(std::max(m_pick, 0), n - 1);
    if (jobInside(in.ui, a.x, a.y, a.w, a.h) && in.ui.wheel != 0.0f) m_first -= (int)std::lround(in.ui.wheel);
    else if (m_pick != m_picked) m_first = std::min(std::max(m_first, m_pick - fits + 1), m_pick);
    m_first = std::min(std::max(m_first, 0), std::max(n - fits, 0));
    bool asked = in.ui.navActivate;
    for (int i = m_first; i < std::min(n, m_first + fits); ++i) {
        const float y = a.y + pitch * (float)(i - m_first);
        const bool over = jobInside(in.ui, a.x, y, a.w, rowH);
        if (over && in.ui.mouseClicked) { asked = asked || i == m_pick; m_pick = i; }
        const bool here = i == m_pick;
        p.fill(a.x, y, a.w, rowH, here ? kPicked : kRow);
        if (here) p.fill(a.x, y, 4.0f * p.s, rowH, kWay);
        const std::string tail = i < (int)tails.size() ? tails[(size_t)i] : "";
        const float tx = a.x + 4.0f * p.s + p.cell, r = a.x + a.w - p.cell;
        p.text(tx, y + in0, rows[(size_t)i], here || over ? kInk : kDim, r - tx - (tail.empty() ? 0.0f : p.width(tail) + p.cell));
        p.right(r, y + in0, tail, kGold);
    }
    if (n > fits) {
        const float bar = a.h * (float)fits / (float)n;
        p.fill(a.x + a.w + 3.0f * p.s, a.y + (a.h - bar) * (float)m_first / (float)(n - fits), 3.0f * p.s, bar, kFaint);
    }
    // Another row: its text begins at the top.
    if (m_pick != m_picked) { if (m_picked >= 0) m_scroll = 0; m_picked = m_pick; }
    return asked;
}

void TaleScreen::notes(StoryPen& p, const StoryScreenInput& in, const Area& a, const std::vector<Note>& all, bool arrows) {
    struct Row { std::string t; int tone; };
    std::vector<Row> rows;
    for (const Note& n : all) for (const std::string& t : p.lines(n.text, a.w - 2.0f * p.cell)) rows.push_back({ t, n.tone });
    const float lh = 1.2f * p.line;
    const int fits = std::max((int)((a.h + 0.2f * p.line) / lh), 1), most = std::max((int)rows.size() - fits, 0);
    if (jobInside(in.ui, a.x, a.y, a.w, a.h) || arrows) m_scroll -= 3 * (int)std::lround(in.ui.wheel);
    if (in.ui.navRight) m_scroll += std::max(fits - 2, 1);
    if (in.ui.navLeft) m_scroll -= std::max(fits - 2, 1);
    if (arrows) m_scroll += 3 * ((int)in.ui.navDown - (int)in.ui.navUp);
    m_scroll = std::min(std::max(m_scroll, 0), most);
    for (int i = m_scroll; i < std::min((int)rows.size(), m_scroll + fits); ++i) {
        const Row& r = rows[(size_t)i];
        p.text(a.x, a.y + lh * (float)(i - m_scroll), r.t, r.tone == 1 ? kWay : r.tone == 2 ? kDim : kInk);
    }
    if (most) {
        const float bar = a.h * (float)fits / (float)rows.size();
        p.fill(a.x + a.w - 3.0f * p.s, a.y + (a.h - bar) * (float)m_scroll / (float)most, 3.0f * p.s, bar, kFaint);
    }
}

// ===================================== pages =======================================
void TaleScreen::tales(StoryPen& p, Tales& s, const StoryScreenInput& in, const Area& a) {
    const std::vector<Tale>& all = TaleScript::get().tales;
    const TaleBook& b = s.book();
    std::vector<std::string> rows, tails;
    for (int i = 0; i < (int)all.size(); ++i) {
        const Tale& t = all[(size_t)i];
        int done = 0;
        for (int k = 0; k < (int)t.missions.size(); ++k) done += b.finished(t, k);
        rows.push_back(t.title);
        tails.push_back(s.tale() == &t ? "in hand" : b.over(t) ? "told" : s.tracked() == i ? "marked" : done ? jobText("%d of %d", done, (int)t.missions.size()) : "");
    }
    const float lw = std::min(std::max(38.0f * p.cell, 0.32f * a.w), 0.42f * a.w), x = a.x + lw + 24.0f * p.s, room = std::min(a.x + a.w - x, 92.0f * p.cell);
    const bool asked = list(p, in, { a.x, a.y, lw, a.h }, rows, tails);
    const Tale& t = all[(size_t)m_pick];
    const bool now = s.tale() == &t;
    if (asked && !s.busy() && !b.over(t)) s.track(m_pick);

    // Its picture, its name, and what to do next; below, all that is known.
    const float ph = std::min(6.0f * p.line, 0.22f * a.h), pw = 1.5f * ph, tx = x + pw + 1.5f * p.cell, tr = x + room - tx;
    picture(p, t.picture, x, a.y, pw, ph, b.over(t) ? Vec3(0.96f, 0.68f, 0.26f) : Vec3(0.30f, 0.72f, 1.0f));
    float y = a.y + p.headline(tx, a.y, tr, std::min(1.15f * p.line, 0.05f * tr), 2, t.title, kInk, false) + 0.5f * p.line;
    const int left = std::max((int)((a.y + ph - y) / (1.15f * p.line) + 0.2f), 2);
    y = std::max(a.y + ph, y + p.block(tx, y, tr, std::max(left, 6), t.blurb, kDim)) + 0.7f * p.line;
    std::vector<Note> n;
    if (now) {
        const TaleMission& m = *s.mission();
        n.push_back({ "In hand: " + m.title, 1 });
        n.push_back({ m.brief, 0 });
        for (int i = std::max(b.step - 4, 0); i <= b.step && i < (int)m.steps.size(); ++i) if (b.holds(t.key, m.steps[(size_t)i].need)) n.push_back({ (i < b.step ? "x  " : ">  ") + m.steps[(size_t)i].goal, i < b.step ? 2 : 0 });
        n.push_back({ "", 0 });
    } else if (const int i = s.next(m_pick); i >= 0) {
        const TaleMission& m = t.missions[(size_t)i];
        n.push_back({ "Next: " + m.title, 1 });
        n.push_back({ m.brief, 0 });
        std::string where = t.people[(size_t)m.giver].name + ", " + s.world.place(m.place).name;
        if (m.hour1 - m.hour0 < 24.0f) where += ", from " + jobHour(m.hour0) + " to " + jobHour(m.hour1);
        n.push_back({ where, 2 });
        n.push_back({ "", 0 });
    } else if (const int e = b.ending(t); e >= 0) {
        n.push_back({ t.endings[(size_t)e].title, 1 });
        n.push_back({ t.endings[(size_t)e].text, 0 });
        n.push_back({ "", 0 });
    }
    bool first = true;
    for (int i = 0; i < (int)t.missions.size(); ++i) {
        if (!b.finished(t, i)) continue;
        if (first) n.push_back({ "Known so far", 1 });
        first = false;
        for (const TaleLine& l : t.missions[(size_t)i].known) if (b.holds(t.key, l.need)) n.push_back({ l.text, 0 });
    }
    notes(p, in, { x, y, room, a.y + a.h - y }, n);
}

void TaleScreen::pages(StoryPen& p, const Tales& s, const StoryScreenInput& in, const Area& a) {
    std::vector<const TalePage*> have;
    std::vector<const TalePaper*> other;
    std::vector<std::string> rows, tails;
    std::vector<const Tale*> of;
    for (const Tale& t : TaleScript::get().tales) { s.book().seen(t, have, other); of.resize(have.size(), &t); }
    for (const TalePage* q : have) rows.push_back(q->title);
    if (rows.empty()) { p.block(a.x, a.y, std::min(a.w, 80.0f * p.cell), 3, "Nothing written down so far. One has to have been told something first.", kDim); return; }
    const float lw = std::min(std::max(34.0f * p.cell, 0.30f * a.w), 0.44f * a.w), x = a.x + lw + 24.0f * p.s, room = std::min(a.x + a.w - x, 84.0f * p.cell);
    list(p, in, { a.x, a.y, lw, a.h }, rows, tails);
    const TalePage& c = *have[(size_t)m_pick];
    p.text(x, a.y, of[(size_t)m_pick]->title, kDim, room);
    const float head = 1.6f * p.line + p.headline(x, a.y + 1.6f * p.line, room, std::min(1.1f * p.line, 0.045f * room), 2, c.title, kGold, false) + 1.2f * p.line;
    notes(p, in, { x, a.y + head, room, a.h - head }, { { c.text, 0 } });
}

void TaleScreen::people(StoryPen& p, const Tales& s, const StoryScreenInput& in, const Area& a) {
    const TaleBook& b = s.book();
    std::vector<std::string> rows, tails;
    struct Met { const Tale* t; const TalePerson* p; int i; };
    std::vector<Met> met;
    for (const Tale& t : TaleScript::get().tales)
        for (int i = 1; i < (int)t.people.size(); ++i) if (b.met(t, i)) { met.push_back({ &t, &t.people[(size_t)i], i }); rows.push_back(t.people[(size_t)i].name); }
    if (rows.empty()) { p.block(a.x, a.y, std::min(a.w, 80.0f * p.cell), 3, "Nobody yet. There are eight million of them, and one has to begin somewhere.", kDim); return; }
    const float lw = std::min(std::max(30.0f * p.cell, 0.26f * a.w), 0.38f * a.w), x = a.x + lw + 24.0f * p.s, size = 5.0f * p.line, r = a.x + a.w - x - size - p.cell;
    list(p, in, { a.x, a.y, lw, a.h }, rows, tails);
    const Met& m = met[(size_t)m_pick];
    face(p, x, a.y, size, m.p->name, m.p->colour);
    p.text(x + size + p.cell, a.y + 0.4f * p.line, m.p->name, UiColor(m.p->colour.x, m.p->colour.y, m.p->colour.z), r);
    const float used = p.block(x + size + p.cell, a.y + 1.7f * p.line, r, 2, m.p->trade, kInk);
    p.text(x + size + p.cell, a.y + 1.7f * p.line + used, m.t->title, kDim, r);
    std::vector<Note> n{ { m.p->about, 0 } };
    for (const TaleLine& l : m.p->later) if (b.holds(m.t->key, l.need)) { n.push_back({ "", 0 }); n.push_back({ l.text, 0 }); }
    bool first = true;
    for (int i = 0; i < (int)m.t->missions.size(); ++i) {
        if (!b.finished(*m.t, i) || m.t->missions[(size_t)i].giver != m.i) continue;
        if (first) { n.push_back({ "", 0 }); n.push_back({ "Asked for", 1 }); first = false; }
        n.push_back({ m.t->missions[(size_t)i].title, 2 });
    }
    notes(p, in, { x, a.y + size + 0.8f * p.line, std::min(a.x + a.w - x, 84.0f * p.cell), a.h - size - 0.8f * p.line }, n);
}

void TaleScreen::papers(StoryPen& p, const Tales& s, const StoryScreenInput& in, const Area& a) {
    static const char* const kKind[(int)TalePaperKind::Count] = { "letter", "front page", "poster", "ledger", "music", "photograph" };
    std::vector<const TalePage*> other;
    std::vector<const TalePaper*> have;
    std::vector<std::string> rows, tails;
    for (const Tale& t : TaleScript::get().tales) s.book().seen(t, other, have);
    for (const TalePaper* q : have) { rows.push_back(q->title); tails.push_back(kKind[(int)q->kind]); }
    if (rows.empty()) { p.block(a.x, a.y, std::min(a.w, 80.0f * p.cell), 3, "Nothing on paper so far.", kDim); return; }
    if (list(p, in, { a.x, a.y, std::min(a.w, 90.0f * p.cell), a.h }, rows, tails)) showPaper(have[(size_t)m_pick]);
}

// The newest first.
void TaleScreen::messages(StoryPen& p, const Tales& s, const StoryScreenInput& in, const Area& a) {
    std::vector<Note> n;
    const std::vector<std::string>& got = s.book().messages;
    for (size_t i = got.size(); i-- > 0;)
        for (const Tale& t : TaleScript::get().tales)
            for (const TaleMessage& g : t.messages)
                if (g.key == got[i]) {
                    if (!n.empty()) n.push_back({ "", 0 });
                    n.push_back({ t.people[(size_t)g.who].name, 1 });
                    n.push_back({ g.text, 0 });
                }
    if (n.empty()) n.push_back({ "No messages. The handset works. It is only that nobody has the number yet.", 2 });
    notes(p, in, { a.x, a.y, std::min(a.w, 92.0f * p.cell), a.h }, n, true);
}

} // namespace pm
