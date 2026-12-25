// StoryScreen.cpp - the panel, the talk, the cards. The notebook is in
// StoryNotebook.cpp, the papers in StoryPapers.cpp. See StoryScreen.h.
#include "StoryScreen.h"
#include "StoryPen.h"

namespace pm {
using namespace jobink;
namespace {
constexpr float kCard = 6.5f;                    // seconds a chapter's card stays
std::string key(const std::string& k, const std::string& what) { return "[" + k + "] " + what; }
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
    const bool failed = m.phase == StoryPhase::Failed;
    const float pad = 18.0f * p.s, in = 0.8f * p.cell, pw = std::min(std::max(36.0f * p.cell, 0.21f * p.w), 0.34f * p.w), x = p.w - pad - pw, r = x + pw - in, room = pw - 2.0f * in;
    const float lh = 1.15f * p.line, bar = 0.30f * p.line, gap = 0.35f * p.line;
    const std::vector<std::string> what = p.wrap(m.objective, room, 3), more = p.wrap(failed ? "Back to: " + m.detail : m.detail, room, 3);
    std::vector<std::string> press, said = m_noteLeft > 0.0f && !failed ? p.wrap(m_note, room, 2) : std::vector<std::string>();
    if (!m.prompt.empty()) press = p.wrap(key(keyUse, m.prompt), room, 2);
    if (failed) press.push_back(key(keyGiveUp, "put it aside"));
    const bool bars = m.bar >= 0.0f && !failed, hold = m.hold > 0.0f;
    float hh = gap + lh + gap + lh * (float)(what.size() + more.size()) + gap;
    if (bars) hh += lh;
    if (hold) hh += bar + gap;
    if (!press.empty()) hh += lh * (float)press.size() + gap;
    if (m.steps > 1) hh += bar + gap;
    if (!said.empty()) hh += lh * (float)said.size() + gap;
    p.fill(x, top, pw, hh, kPlate);
    p.fill(x, top, 3.0f * p.s, hh, failed ? kBad : kGold);

    float y = top + gap;
    const std::string clock = m.timeLeft >= 0.0f && !failed ? jobClock(m.timeLeft) : "";
    const bool hurry = m.timeLeft >= 0.0f && m.timeLeft < std::max(0.2f * m.timeFull, 10.0f);
    p.text(x + in, y, m.title, kGold, room - p.width(clock) - p.cell);
    p.right(r, y, clock, hurry ? kBad : kInk);
    y += lh + gap;
    for (const std::string& l : what) { p.text(x + in, y, l, failed ? kBad : kInk); y += lh; }
    for (const std::string& l : more) { p.text(x + in, y, l, kDim); y += lh; }
    y += gap;
    if (bars) {
        const float bx = x + in + 9.0f * p.cell;
        const bool well = m.barBad ? m.bar < 0.4f : m.bar > 0.5f, badly = m.barBad ? m.bar > 0.75f : m.bar < 0.25f;
        p.text(x + in, y, m.barOf, kDim, 9.0f * p.cell);
        p.bar(bx, y + 0.35f * p.line, r - bx, bar, m.bar, badly ? kBad : well ? kGood : kGold);
        y += lh;
    }
    if (hold) { p.bar(x + in, y, room, bar, m.hold, kWay); y += bar + gap; }
    for (const std::string& l : press) { p.text(x + in, y, l, kWay); y += lh; }
    if (!press.empty()) y += gap;
    if (m.steps > 1) {
        // The steps as beads: gone, now, to come.
        const float each = room / (float)m.steps, bead = std::max(each - 3.0f * p.s, 1.0f);
        for (int i = 0; i < m.steps; ++i) p.fill(x + in + each * (float)i, y, bead, bar, i < m.step ? kGold : i == m.step ? kInk : kTrough);
        y += bar + gap;
    }
    for (const std::string& l : said) { p.text(x + in, y, l, kGold); y += lh; }
}

void StoryScreen::ended(StoryPen& p, float top) {
    const float pad = 18.0f * p.s, in = 0.8f * p.cell, pw = std::min(std::max(36.0f * p.cell, 0.21f * p.w), 0.34f * p.w), x = p.w - pad - pw, room = pw - 2.0f * in, lh = 1.15f * p.line, gap = 0.35f * p.line;
    const std::vector<std::string> l = p.wrap(m_endedText, room, 2);
    const float hh = 3.0f * gap + lh * (float)(l.size() + 2);
    p.fill(x, top, pw, hh, kPlate);
    p.fill(x, top, 3.0f * p.s, hh, kGood);
    float y = top + gap;
    for (const std::string& t : l) { p.text(x + in, y, t, kInk); y += lh; }
    p.text(x + in, y, "Done", kGood);
    p.right(x + pw - in, y, m_endedPay, kGood);
    y += lh + gap;
    p.text(x + in, y, key(keyBook, "what is known now"), kDim, room);
}

// ==================================== the talk =====================================
int StoryScreen::talk(StoryPen& p, const StoryState& m, const StoryScreenInput& in) {
    const float lh = 1.15f * p.line, pad = 0.9f * p.cell, gap = 0.4f * p.line;
    // Between the small map and the speed, whatever the window.
    const float w = std::min(std::min(84.0f * p.cell, 0.56f * p.w), p.w - 540.0f), x = 0.5f * (p.w - w);
    const float face = m.over ? 1.9f * p.line : 3.2f * p.line, tx = x + pad + face + pad, room = x + w - pad - tx;
    const std::vector<std::string> all = p.wrap(m.line, room, 12);
    std::vector<std::vector<std::string>> answers;
    size_t rows = 0;
    for (const std::string& o : m.options) { answers.push_back(p.wrap(o, w - 2.0f * pad - 3.0f * p.cell, 3)); rows += answers.back().size(); }
    const bool hint = !m.over && m.options.empty();
    const float words = lh * (float)(all.size() + 1), talk_ = std::max(words, face);
    float hh = gap + talk_ + gap + (hint ? lh : 0.0f);
    if (rows) hh += lh * (float)rows + 2.0f * gap * (float)answers.size();
    const float y0 = p.h - hh - 2.2f * p.line;
    p.fill(x, y0, w, hh, m.over ? kPlate : kBar);
    p.fill(x, y0, w, 2.0f * p.s, StoryPen::colour(m.who));
    p.emblem(x + pad, y0 + gap + 2.0f * p.s, face - 2.0f * p.s, m.who);
    float y = y0 + gap;
    p.text(tx, y, m.speaker, StoryPen::colour(m.who), room);
    y += lh;
    // Broken before it is written out, so that no word jumps to the next line.
    int left = m.shown;
    for (const std::string& l : all) {
        if (left <= 0) break;
        p.text(tx, y, l.substr(0, (size_t)left), kInk);
        left -= (int)l.size() + 1;
        y += lh;
    }
    y = y0 + gap + talk_ + gap;
    if (hint) p.right(x + w - pad, y - 0.3f * gap, p.fit(key(keyNext, m.shown < (int)m.line.size() ? "all of it" : "go on") + "   " + key(keySkip, "skip"), w - 2.0f * pad), kFaint);
    int chosen = -1;
    for (size_t i = 0; i < answers.size(); ++i) {
        const float rh = lh * (float)answers[i].size() + gap;
        const bool over = jobInside(in.ui, x + 0.5f * pad, y, w - pad, rh);
        p.fill(x + 0.5f * pad, y, w - pad, rh, over ? kPicked : kRow);
        p.text(x + pad, y + 0.5f * gap, std::to_string(i + 1), kGold);
        for (size_t k = 0; k < answers[i].size(); ++k) p.text(x + pad + 3.0f * p.cell, y + 0.5f * gap + lh * (float)k, answers[i][k], over ? kInk : kDim);
        if (over && in.ui.mouseClicked) chosen = (int)i;
        y += rh + gap;
    }
    return chosen;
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
