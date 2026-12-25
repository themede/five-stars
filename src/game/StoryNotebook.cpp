// StoryNotebook.cpp - the case so far: what is to be done, who was met, what was found.
// Everything in it is worked out from StoryBook, so it can never know too much.
#include "StoryScreen.h"
#include "StoryPen.h"

namespace pm {
using namespace jobink;

void StoryScreen::open(Page p) {
    m_open = true;
    m_page = p;
    m_pick = m_first = m_scroll = 0;
}

void StoryScreen::frame(DevUI& ui, Story& s, const StoryScreenInput& in, float w, float h, float dt) {
    StoryPen p(ui, w, h, trace);
    if (!m_paper.empty()) {
        m_paperTime += dt;
        if (const StoryPaper* page = StoryScript::paper(m_paper)) paper(p, *page);
        // Not by the same press that ended the talk before it.
        if (!StoryScript::paper(m_paper) || in.back || (m_paperTime > 0.25f && (in.ui.navActivate || in.ui.mouseClicked))) m_paper.clear();
        return;
    }
    if (!m_open) return;
    if (in.back) { m_open = false; return; }
    auto turn = [&](Page to) { m_page = to; m_pick = m_first = m_scroll = 0; };
    if (in.nextPage) turn((Page)(((int)m_page + 1) % (int)Page::Count));

    const float pad = 24.0f * p.s, top = 1.9f * p.line, ty = 0.45f * p.line;
    p.fill(0, 0, w, h, kBack);
    p.fill(0, 0, w, top, kBar);
    p.fill(0, h - top, w, top, kBar);
    static const char* const kPages[(int)Page::Count] = { "THE CASE", "PEOPLE", "CLUES", "PAPERS", "STRANGERS" };
    float x = pad;
    for (int i = 0; i < (int)Page::Count; ++i) {
        const float ww = p.width(kPages[i]) + 2.0f * p.cell;
        const bool here = i == (int)m_page, over = jobInside(in.ui, x, 0, ww, top);
        if (here) p.fill(x, top - 3.0f * p.s, ww, 3.0f * p.s, kGold);
        p.text(x + p.cell, ty, kPages[i], here ? kInk : over ? kGold : kDim);
        if (over && in.ui.mouseClicked) turn((Page)i);
        x += ww + p.cell;
    }
    const StoryBook& b = s.book();
    int told = 0, all = 0;
    for (const StoryMission& m : StoryScript::get().missions) if (!m.chapter) { ++all; told += b.finished(m.key); }
    const std::string count = std::to_string(b.clues.size()) + " clues, " + std::to_string(told) + " of " + std::to_string(all) + " strangers";
    if (p.width(count) < w - pad - x - p.cell) p.right(w - pad, ty, count, kGold);

    const Area a{ pad, top + 0.8f * p.line, w - 2.0f * pad, h - 2.0f * top - 1.6f * p.line };
    static const char* const kChoose = "Arrows: choose   Tab: next page   Esc: close";
    const char* hint = "Arrows, wheel: read on   Tab: next page   Esc: close";
    switch (m_page) {
    case Page::People: people(p, s, in, a); hint = kChoose; break;
    case Page::Clues:  clues(p, s, in, a); hint = kChoose; break;
    case Page::Papers: papers(p, s, in, a); hint = "Arrows: choose   Enter: hold it up   Tab: next page   Esc: close"; break;
    case Page::Strangers: {
        std::vector<Note> n;
        for (const StoryMission& m : StoryScript::get().missions) {
            if (m.chapter || !b.finished(m.key)) continue;
            if (!n.empty()) n.push_back({ "", 0 });
            n.push_back({ m.title, 1 });
            for (const StoryLine& l : m.known) if (b.holds(l.need)) n.push_back({ l.text, 0 });
        }
        if (n.empty()) n.push_back({ "The street is full of people who want one thing. Some of them stand still for long enough to be asked.", 2 });
        notes(p, in, { a.x, a.y, std::min(a.w, 96.0f * p.cell), a.h }, n, true);
        break;
    }
    default: theCase(p, s, in, a); hint = s.mission() ? hint : "Arrows: choose   Enter: go after it   Wheel: read on   Tab: next page   Esc: close";
    }
    p.text(pad, h - top + ty, hint, kDim, w - 2.0f * pad);
    m_mx = in.ui.mouseX;
    m_my = in.ui.mouseY;
}

// ===================================== parts =======================================
bool StoryScreen::list(StoryPen& p, const StoryScreenInput& in, const Area& a, const std::vector<std::string>& rows, const std::vector<std::string>& tails) {
    const int n = (int)rows.size();
    if (!n) return false;
    const float pitch = 1.9f * p.line, rowH = pitch - 3.0f * p.s, in0 = 0.5f * (rowH - p.line);
    const int fits = std::max((int)((a.h + 3.0f * p.s) / pitch), 1);
    if (in.ui.navDown) m_pick = (m_pick + 1) % n;
    if (in.ui.navUp) m_pick = (m_pick + n - 1) % n;
    m_pick = std::min(std::max(m_pick, 0), n - 1);
    if (jobInside(in.ui, a.x, a.y, a.w, a.h)) m_first -= (int)std::lround(in.ui.wheel);
    else m_first = std::min(std::max(m_first, m_pick - fits + 1), m_pick);
    if (in.ui.navDown || in.ui.navUp) m_first = std::min(std::max(m_first, m_pick - fits + 1), m_pick);
    m_first = std::min(std::max(m_first, 0), std::max(n - fits, 0));
    bool asked = in.ui.navActivate;
    for (int i = m_first; i < std::min(n, m_first + fits); ++i) {
        const float y = a.y + pitch * (float)(i - m_first);
        const bool over = jobInside(in.ui, a.x, y, a.w, rowH);
        if (over && in.ui.mouseClicked) { asked = asked || i == m_pick; m_pick = i; }
        const bool here = i == m_pick;
        p.fill(a.x, y, a.w, rowH, here ? kPicked : kRow);
        if (here) p.fill(a.x, y, 4.0f * p.s, rowH, kGold);
        const std::string tail = i < (int)tails.size() ? tails[(size_t)i] : "";
        const float tx = a.x + 4.0f * p.s + p.cell, r = a.x + a.w - p.cell;
        p.text(tx, y + in0, rows[(size_t)i], here || over ? kInk : kDim, r - tx - (tail.empty() ? 0.0f : p.width(tail) + p.cell));
        p.right(r, y + in0, tail, kGold);
    }
    // More above or below: a thread at the edge, as long as what is seen of it.
    if (n > fits) {
        const float bar = a.h * (float)fits / (float)n;
        p.fill(a.x + a.w + 3.0f * p.s, a.y + (a.h - bar) * (float)m_first / (float)(n - fits), 3.0f * p.s, bar, kFaint);
    }
    return asked;
}

void StoryScreen::notes(StoryPen& p, const StoryScreenInput& in, const Area& a, const std::vector<Note>& all, bool arrows) {
    struct Row { std::string t; int tone; };
    std::vector<Row> rows;
    for (const Note& n : all) {
        const std::vector<std::string> l = p.lines(n.text, a.w - 2.0f * p.cell);
        for (const std::string& t : l) rows.push_back({ t, n.tone });
    }
    const float lh = 1.2f * p.line;
    const int fits = std::max((int)((a.h + 0.2f * p.line) / lh), 1), most = std::max((int)rows.size() - fits, 0);
    if (jobInside(in.ui, a.x, a.y, a.w, a.h) || arrows) m_scroll -= 3 * (int)std::lround(in.ui.wheel);
    if (in.ui.navRight) m_scroll += fits - 2;
    if (in.ui.navLeft) m_scroll -= fits - 2;
    if (arrows) m_scroll += 3 * ((int)in.ui.navDown - (int)in.ui.navUp);
    m_scroll = std::min(std::max(m_scroll, 0), most);
    for (int i = m_scroll; i < std::min((int)rows.size(), m_scroll + fits); ++i) {
        const Row& r = rows[(size_t)i];
        p.text(a.x, a.y + lh * (float)(i - m_scroll), r.t, r.tone == 1 ? kGold : r.tone == 2 ? kDim : kInk);
    }
    if (most) {
        const float bar = a.h * (float)fits / (float)rows.size();
        p.fill(a.x + a.w - 3.0f * p.s, a.y + (a.h - bar) * (float)m_scroll / (float)most, 3.0f * p.s, bar, kFaint);
    }
}

// ===================================== pages =======================================
void StoryScreen::theCase(StoryPen& p, Story& s, const StoryScreenInput& in, const Area& a) {
    const StoryScript& script = StoryScript::get();
    const StoryBook& b = s.book();
    const float lw = std::min(std::max(36.0f * p.cell, 0.34f * a.w), 0.42f * a.w), x = a.x + lw + 24.0f * p.s, lh = 1.2f * p.line;
    float y = a.y;
    // ---- what there is to do ----
    if (const StoryMission* m = s.mission()) {
        p.text(a.x, y, "In hand", kGold);
        y += 1.6f * p.line;
        y += p.block(a.x, y, lw, 2, m->title, kInk) + 0.4f * p.line;
        y += p.block(a.x, y, lw, 12, m->chapter ? m->brief : std::string("At ") + s.world.place(m->place).name + ".", kDim) + 0.8f * p.line;
        // The steps gone by, and the one in hand; not those to come.
        const int from = std::max(b.step - 5, 0);
        for (int i = from; i <= b.step && i < (int)m->steps.size(); ++i) {
            const StoryStep& t = m->steps[(size_t)i];
            if (!b.holds(t.need)) continue;
            const std::vector<std::string> l = p.wrap(t.goal, lw - 2.5f * p.cell, 3);
            if (y + lh * (float)l.size() > a.y + a.h) break;
            const float dot = 0.45f * p.line;
            if (i < b.step) p.fill(a.x, y + 0.3f * p.line, dot, dot, kGood); else p.edge(a.x, y + 0.3f * p.line, dot, dot, kGold, 2.0f * p.s);
            for (const std::string& r : l) { p.text(a.x + 2.0f * p.cell, y, r, i < b.step ? kDim : kInk); y += lh; }
        }
    } else {
        const std::vector<int> can = s.open();
        p.text(a.x, y, can.empty() ? "The case is closed" : "To be done", kGold);
        y += 1.6f * p.line;
        std::vector<std::string> rows, tails;
        for (int i : can) { rows.push_back(script.missions[(size_t)i].title); tails.push_back(i == s.tracked() ? "marked" : ""); }
        const float listH = std::min(1.9f * p.line * (float)std::max((int)can.size(), 1), 0.5f * a.h);
        if (list(p, in, { a.x, y, lw, listH }, rows, tails)) s.track(can[(size_t)m_pick]);
        y += listH + 0.8f * p.line;
        if (!can.empty()) {
            const StoryMission& next = script.missions[(size_t)can[(size_t)std::min(m_pick, (int)can.size() - 1)]];
            const int left = std::max((int)((a.y + a.h - y) / (1.15f * p.line)), 1);
            y += p.block(a.x, y, lw, std::max(left - 4, 1), next.brief, kInk) + 0.4f * p.line;
            std::string where = std::string(storyPerson(next.giver).name) + ", " + s.world.place(next.place).name;
            if (next.hour1 - next.hour0 < 24.0f) where += ", from " + jobHour(next.hour0) + " to " + jobHour(next.hour1);
            p.block(a.x, y, lw, 3, where, kDim);
        }
    }
    // ---- what is known ----
    std::vector<Note> n;
    int chapter = 0;
    for (const StoryMission& m : script.missions) {
        if (!m.chapter || !b.finished(m.key)) continue;
        if (m.chapter != chapter) {
            if (chapter) n.push_back({ "", 0 });
            chapter = m.chapter;
            n.push_back({ jobText("%d  ", chapter) + StoryScript::chapter(chapter).title, 1 });
        }
        for (const StoryLine& l : m.known) if (b.holds(l.need)) n.push_back({ l.text, 0 });
    }
    if (n.empty()) n.push_back({ "Nothing is known so far. That is what the pages are for.", 2 });
    p.text(x, a.y, "Known so far", kGold);
    notes(p, in, { x, a.y + 1.6f * p.line, a.x + a.w - x, a.h - 1.6f * p.line }, n, s.mission() != nullptr);
}

void StoryScreen::people(StoryPen& p, const Story& s, const StoryScreenInput& in, const Area& a) {
    const StoryBook& b = s.book();
    std::vector<std::string> rows, tails;
    std::vector<StoryWho> who;
    for (int i = 1; i < kStoryCast; ++i) if (b.met[i]) { who.push_back((StoryWho)i); rows.push_back(storyPerson((StoryWho)i).name); }
    const float lw = std::min(std::max(30.0f * p.cell, 0.26f * a.w), 0.38f * a.w), x = a.x + lw + 24.0f * p.s, face = 5.0f * p.line;
    if (rows.empty()) { p.block(a.x, a.y, std::min(a.w, 80.0f * p.cell), 3, "Nobody yet. The card in the window of the Evening Lantern would be a beginning.", kDim); return; }
    list(p, in, { a.x, a.y, lw, a.h }, rows, tails);
    const StoryPerson& me = storyPerson(who[(size_t)m_pick]);
    p.emblem(x, a.y, face, who[(size_t)m_pick]);
    p.text(x + face + p.cell, a.y + 0.6f * p.line, me.name, StoryPen::colour(who[(size_t)m_pick]), a.x + a.w - x - face - p.cell);
    p.block(x + face + p.cell, a.y + 2.0f * p.line, a.x + a.w - x - face - p.cell, 2, me.trade, kDim);
    std::vector<Note> n{ { me.about, 0 } };
    if (me.later && b.holds(me.after)) { n.push_back({ "", 0 }); n.push_back({ me.later, 0 }); }
    // What they have said that is worth keeping: the first line of each time one met.
    bool first = true;
    for (const StoryMission& m : StoryScript::get().missions) {
        if (!b.finished(m.key) || m.giver != who[(size_t)m_pick]) continue;
        if (first) { n.push_back({ "", 0 }); n.push_back({ "Spoken to about", 1 }); first = false; }
        n.push_back({ m.title, 2 });
    }
    notes(p, in, { x, a.y + face + 0.8f * p.line, std::min(a.x + a.w - x, 84.0f * p.cell), a.h - face - 0.8f * p.line }, n);
}

void StoryScreen::clues(StoryPen& p, const Story& s, const StoryScreenInput& in, const Area& a) {
    const std::vector<std::string>& have = s.book().clues;
    std::vector<std::string> rows, tails;
    for (const std::string& k : have) rows.push_back(StoryScript::clue(k)->title);
    if (rows.empty()) { p.block(a.x, a.y, std::min(a.w, 80.0f * p.cell), 3, "No clues. It is only a stopped clock, after all.", kDim); return; }
    const float lw = std::min(std::max(34.0f * p.cell, 0.30f * a.w), 0.44f * a.w), x = a.x + lw + 24.0f * p.s, room = std::min(a.x + a.w - x, 84.0f * p.cell);
    list(p, in, { a.x, a.y, lw, a.h }, rows, tails);
    const StoryClue& c = *StoryScript::clue(have[(size_t)m_pick]);
    const float high = std::min(1.1f * p.line, 0.045f * room), head = p.headline(x, a.y, room, high, 2, c.title, kGold, false) + 1.2f * p.line;
    notes(p, in, { x, a.y + head, room, a.h - head }, { { c.text, 0 } });
}

void StoryScreen::papers(StoryPen& p, const Story& s, const StoryScreenInput& in, const Area& a) {
    const std::vector<std::string>& have = s.book().papers;
    static const char* const kKind[] = { "letter", "front page", "photograph", "ledger" };
    std::vector<std::string> rows, tails;
    for (const std::string& k : have) { rows.push_back(StoryScript::paper(k)->title); tails.push_back(kKind[(int)StoryScript::paper(k)->kind]); }
    if (rows.empty()) { p.block(a.x, a.y, std::min(a.w, 80.0f * p.cell), 3, "Nothing on paper. Peel would call that a rumour.", kDim); return; }
    if (list(p, in, { a.x, a.y, std::min(a.w, 90.0f * p.cell), a.h }, rows, tails)) { m_paper = have[(size_t)m_pick]; m_paperTime = 0.0f; }
}

} // namespace pm
