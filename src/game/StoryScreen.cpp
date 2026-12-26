// StoryScreen.cpp - the panel, the talk, the cards. The notebook is in
// StoryNotebook.cpp, the papers in StoryPapers.cpp. See StoryScreen.h.
#include "StoryScreen.h"
#include "StoryPen.h"
#include "TaskLook.h"

namespace pm {
using namespace jobink;
namespace {
constexpr float kCard = 6.5f;                    // seconds a chapter's card stays
}

int StoryScreen::play(DevUI& ui, Story& s, const StoryScreenInput& in, float w, float h, float top, float dt, bool withPanel) {
    StoryPen p(ui, w, h, trace);
    if (const int c = s.takeCard()) { m_card = c; m_cardLeft = kCard; }
    const std::string paper = s.takePaper();
    if (!paper.empty()) { m_paper = paper; m_paperTime = 0.0f; }
    if (s.takeEnded()) { m_endedLeft = 7.0f; m_endedText = s.endedTitle(); m_endedPay = "+" + jobMoney(s.endedPay()); }
    const StoryState& m = s.state();
    if (!m.note.empty()) { m_note = m.note; m_noteLeft = 3.5f; }
    m_noteLeft = std::max(m_noteLeft - dt, 0.0f);
    m_endedLeft = std::max(m_endedLeft - dt, 0.0f);
    m_cardLeft = std::max(m_cardLeft - dt, 0.0f);

    const int chosen = shown(p, m, in, top, withPanel);
    if (m_cardLeft > 0.0f && !m.talking()) card(p);
    return chosen;
}
int StoryScreen::draw(DevUI& ui, const StoryState& m, const StoryScreenInput& in, float w, float h, float top, bool withPanel) {
    StoryPen p(ui, w, h, trace);
    return shown(p, m, in, top, withPanel);
}
int StoryScreen::shown(StoryPen& p, const StoryState& m, const StoryScreenInput& in, float top, bool withPanel) {
    if (m.talking() || !m.options.empty()) return talk(p, m, in);
    if (withPanel && m_endedLeft > 0.0f && !m.running()) ended(p, top);
    else if (withPanel && !m.objective.empty()) panel(p, m, top);
    if (!m.line.empty() && m_cardLeft <= 0.0f) talk(p, m, in);
    return -1;
}

// ==================================== the panel ====================================
void StoryScreen::panel(StoryPen& p, const StoryState& m, float top) {
    look::Pen q(p.ui);
    q.trace = trace;
    look::TaskCard t = look::taskOf(m);
    if (m_noteLeft > 0.0f && m.phase != StoryPhase::Failed) t.note = look::say(look::widen(m_note));
    if (!m.prompt.empty()) t.keys.push_back({ look::widen(keyUse), look::say(look::widen(m.prompt)) });
    if (m.phase == StoryPhase::Failed) t.keys.push_back({ look::widen(keyGiveUp), look::say(L"put it aside") });
    q.card(t, top);
}

void StoryScreen::ended(StoryPen& p, float top) {
    look::Pen q(p.ui);
    q.trace = trace;
    look::TaskCard t;
    t.accent = look::kGood;
    t.title = look::say(L"Done");
    t.head = look::say(look::widen(m_endedText));
    t.sum = look::widen(m_endedPay);
    t.keys.push_back({ look::widen(keyBook), look::say(L"what is known now") });
    q.card(t, top);
}

// ==================================== the talk =====================================
int StoryScreen::talk(StoryPen& p, const StoryState& m, const StoryScreenInput& in) {
    look::Pen q(p.ui);
    q.trace = trace;
    look::Speech t = look::speechOf(m, StoryPen::colour(m.who));
    if (!m.over && m.options.empty())
        t.foot = { { { look::widen(keyNext) }, look::say(m.shown < (int)m.line.size() ? L"all of it" : L"go on") }, { { look::widen(keySkip) }, look::say(L"skip") } };
    return q.speech(t, in.ui);
}

// ==================================== the cards ====================================
void StoryScreen::card(StoryPen& p) {
    static const char* const kNumber[] = { "", "Chapter one", "Chapter two", "Chapter three", "Chapter four", "The end" };
    const StoryChapter& c = StoryScript::chapter(m_card);
    const float t = kCard - m_cardLeft, a = std::min(std::min(t / 0.6f, m_cardLeft / 1.0f), 1.0f);
    auto fade = [&](UiColor k) { k.a *= a; return k; };
    const float high = std::min(0.075f * p.h, 0.05f * p.w), room = 0.8f * p.w;
    const std::vector<std::string> l = p.wrap(c.line, std::min(room, 70.0f * p.cell), 3);
    const float head = p.headline(0, 0, room, high, 2, c.title, kInk, true, true);
    const float hh = 1.2f * p.line + 1.6f * p.line + head + 1.2f * p.line + 1.3f * p.line * (float)l.size() + p.line;
    float y = 0.40f * p.h - 0.5f * hh;
    p.fill(0, y, p.w, hh, fade(UiColor(0.02f, 0.025f, 0.035f, 0.86f)));
    p.fill(0, y, p.w, 2.0f * p.s, fade(kGold));
    p.fill(0, y + hh - 2.0f * p.s, p.w, 2.0f * p.s, fade(kGold));
    y += 1.2f * p.line;
    p.middle(0.5f * p.w, y, kNumber[std::min(std::max(m_card, 0), 5)], fade(kGold));
    y += 1.6f * p.line;
    y += p.headline(0.1f * p.w, y, room, high, 2, c.title, fade(kInk), true) + 1.2f * p.line;
    for (const std::string& t1 : l) { p.middle(0.5f * p.w, y, t1, fade(kDim)); y += 1.3f * p.line; }
}

} // namespace pm
