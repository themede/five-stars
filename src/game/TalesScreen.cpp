// TalesScreen.cpp - the panel, the talk, the small work, the cards. The book is in
// TalesNotebook.cpp, the papers in TalesPapers.cpp. See TalesScreen.h.
#include "TalesScreen.h"
#include "StoryPen.h"

namespace pm {
using namespace jobink;
namespace {
std::string key(const std::string& k, const std::string& what) { return "[" + k + "] " + what; }
UiColor inkOf(const Vec3& c) { return UiColor(c.x, c.y, c.z); }
}

void TaleScreen::showMessage(const Tale& from, const TaleMessage& t) {
    if (m_mails.empty()) m_mailLeft = taleReading(t.text) + 3.0f;
    m_mails.push_back({ from.people[(size_t)t.who].name, t.text });
}

int TaleScreen::play(DevUI& ui, Tales& s, const StoryScreenInput& in, float w, float h, float top, float dt, bool withPanel) {
    StoryPen p(ui, w, h, trace);
    TaleCard c;
    if (s.takeCard(c)) showCard(c);
    if (const TalePaper* q = s.takePaper()) showPaper(q);
    int pay = 0;
    if (s.takeEnded(m_endedText, pay)) { m_endedLeft = 7.0f; m_endedPay = "+" + jobMoney(pay); }
    const Tale* from = nullptr;
    if (const TaleMessage* t = s.takeMessage(&from)) showMessage(*from, *t);
    const TaleState& m = s.state();
    if (!m.s.note.empty()) { m_note = m.s.note; m_noteLeft = 3.5f; }
    m_noteLeft = std::max(m_noteLeft - dt, 0.0f);
    m_endedLeft = std::max(m_endedLeft - dt, 0.0f);
    // A card and a message wait until nobody speaks: one cannot read and listen at once.
    if (!m.s.talking()) {
        m_cardLeft = std::max(m_cardLeft - dt, 0.0f);
        if (!m_mails.empty() && m_cardLeft <= 0.0f && (m_mailLeft -= dt) <= 0.0f) {
            m_mails.erase(m_mails.begin());
            m_mailLeft = m_mails.empty() ? 0.0f : taleReading(m_mails[0].text) + 3.0f;
        }
    }
    const int chosen = shown(p, m, in, top, withPanel);
    if (m_cardLeft > 0.0f && !m.s.talking()) card(p);
    return chosen;
}
int TaleScreen::draw(DevUI& ui, const TaleState& m, const StoryScreenInput& in, float w, float h, float top, bool withPanel) {
    StoryPen p(ui, w, h, trace);
    return shown(p, m, in, top, withPanel);
}
int TaleScreen::shown(StoryPen& p, const TaleState& m, const StoryScreenInput& in, float top, bool withPanel) {
    if (m.s.talking() || !m.s.options.empty()) return talk(p, m, in);
    float under = top;
    if (withPanel && m_endedLeft > 0.0f && !m.s.running()) under = ended(p, top);
    else if (withPanel && !m.s.objective.empty()) under = panel(p, m, top);
    if (m_cardLeft > 0.0f) return -1;
    if (withPanel && !m_mails.empty()) mail(p, under + (under > top ? 0.6f * p.line : 0.0f));
    if (m.hand.on && m.s.phase == StoryPhase::Doing) hands(p, m.hand);
    if (!m.s.line.empty()) talk(p, m, in);
    return -1;
}

// ==================================== the panel ====================================
namespace {
struct Plate { float x, r, w, in, room, lh, gap; };
Plate plate(const StoryPen& p) {
    Plate a;
    a.in = 0.8f * p.cell;
    a.w = std::min(std::max(36.0f * p.cell, 0.21f * p.w), 0.34f * p.w);
    a.x = p.w - 18.0f * p.s - a.w;
    a.r = a.x + a.w - a.in;
    a.room = a.w - 2.0f * a.in;
    a.lh = 1.15f * p.line;
    a.gap = 0.35f * p.line;
    return a;
}
}

float TaleScreen::panel(StoryPen& p, const TaleState& t, float top) {
    const StoryState& m = t.s;
    const Plate a = plate(p);
    const bool failed = m.phase == StoryPhase::Failed;
    const float bar = 0.30f * p.line;
    const std::vector<std::string> what = p.wrap(failed && !t.whyText.empty() ? t.whyText : m.objective, a.room, 6), more = p.wrap(failed ? "Back to: " + m.detail : m.detail, a.room, 7);
    std::vector<std::string> press, said = m_noteLeft > 0.0f && !failed ? p.wrap(m_note, a.room, 2) : std::vector<std::string>();
    if (!m.prompt.empty()) press = p.wrap(key(keyUse, m.prompt), a.room, 3);
    if (failed) press.push_back(key(keyGiveUp, "put it aside"));
    const bool bars = m.bar >= 0.0f && !failed, hold = m.hold > 0.0f, beads = m.steps > 1;
    const std::string clock = m.timeLeft >= 0.0f && !failed ? jobClock(m.timeLeft) : "";
    const std::vector<std::string> title = p.wrap(m.title, a.room - p.width(clock) - p.cell, 2);
    float hh = a.gap + a.lh * (float)title.size() + a.gap + a.lh * (float)(what.size() + more.size()) + a.gap;
    if (bars) hh += a.lh;
    if (hold) hh += bar + a.gap;
    if (!press.empty()) hh += a.lh * (float)press.size() + a.gap;
    if (beads) hh += bar + a.gap;
    if (!said.empty()) hh += a.lh * (float)said.size() + a.gap;
    p.fill(a.x, top, a.w, hh, kPlate);
    p.fill(a.x, top, 3.0f * p.s, hh, failed ? kBad : kWay);

    float y = top + a.gap;
    const bool hurry = m.timeLeft >= 0.0f && m.timeLeft < std::max(0.2f * m.timeFull, 10.0f);
    p.right(a.r, y, clock, hurry ? kBad : kInk);
    for (const std::string& l : title) { p.text(a.x + a.in, y, l, kWay); y += a.lh; }
    y += a.gap;
    for (const std::string& l : what) { p.text(a.x + a.in, y, l, failed ? kBad : kInk); y += a.lh; }
    for (const std::string& l : more) { p.text(a.x + a.in, y, l, kDim); y += a.lh; }
    y += a.gap;
    if (bars) {
        const float bx = a.x + a.in + 9.0f * p.cell;
        const bool well = m.barBad ? m.bar < 0.4f : m.bar > 0.5f, badly = m.barBad ? m.bar > 0.75f : m.bar < 0.25f;
        p.text(a.x + a.in, y, m.barOf, kDim, 9.0f * p.cell);
        p.bar(bx, y + 0.35f * p.line, a.r - bx, bar, m.bar, badly ? kBad : well ? kGood : kGold);
        y += a.lh;
    }
    if (hold) { p.bar(a.x + a.in, y, a.room, bar, m.hold, kWay); y += bar + a.gap; }
    for (const std::string& l : press) { p.text(a.x + a.in, y, l, kWay); y += a.lh; }
    if (!press.empty()) y += a.gap;
    if (beads) {
        const float each = a.room / (float)m.steps, bead = std::max(each - 3.0f * p.s, 1.0f);
        for (int i = 0; i < m.steps; ++i) p.fill(a.x + a.in + each * (float)i, y, bead, bar, i < m.step ? kWay : i == m.step ? kInk : kTrough);
        y += bar + a.gap;
    }
    for (const std::string& l : said) { p.text(a.x + a.in, y, l, kGold); y += a.lh; }
    return top + hh;
}

float TaleScreen::ended(StoryPen& p, float top) {
    const Plate a = plate(p);
    const std::vector<std::string> l = p.wrap(m_endedText, a.room, 2);
    const float hh = 3.0f * a.gap + a.lh * (float)(l.size() + 2);
    p.fill(a.x, top, a.w, hh, kPlate);
    p.fill(a.x, top, 3.0f * p.s, hh, kGood);
    float y = top + a.gap;
    for (const std::string& t : l) { p.text(a.x + a.in, y, t, kInk); y += a.lh; }
    p.text(a.x + a.in, y, "Done", kGood);
    p.right(a.r, y, m_endedPay, kGood);
    y += a.lh + a.gap;
    p.text(a.x + a.in, y, key(keyBook, "how it stands"), kDim, a.room);
    return top + hh;
}

// On the handset: who it is from, and all of it.
void TaleScreen::mail(StoryPen& p, float top) {
    const Plate a = plate(p);
    const std::vector<std::string> l = p.wrap(m_mails[0].text, a.room, 14);
    const float hh = 3.0f * a.gap + a.lh * (float)(l.size() + 1);
    if (top + hh > p.h - 140.0f) return;                  // no room under a full panel: it is in the book
    p.fill(a.x, top, a.w, hh, kPlate);
    p.fill(a.x, top, 3.0f * p.s, hh, kGold);
    const bool both = p.width(m_mails[0].from) + 9.0f * p.cell < a.room;
    p.text(a.x + a.in, top + a.gap, m_mails[0].from, kGold, a.room);
    if (both) p.right(a.r, top + a.gap, "message", kFaint);
    float y = top + 2.0f * a.gap + a.lh;
    for (const std::string& t : l) { p.text(a.x + a.in, y, t, kInk); y += a.lh; }
}

// ==================================== the talk =====================================
// No portraits: a square in somebody's own colour with their letters on it.
void TaleScreen::face(StoryPen& p, float x, float y, float size, const std::string& name, const Vec3& c) {
    std::string two;
    for (size_t i = 0; i < name.size(); ++i) if ((!i || name[i - 1] == ' ') && name[i] >= 'A' && name[i] <= 'Z') two += name[i];
    if (two.size() > 2) two = std::string() + two.front() + two.back();
    if (two.empty()) two = "?";
    p.fill(x, y, size, size, UiColor(c.x * 0.22f, c.y * 0.22f, c.z * 0.22f, 0.95f));
    p.fill(x, y + size - 0.07f * size, size, 0.07f * size, inkOf(c));
    const float high = size * (two.size() > 1 ? 0.42f : 0.52f);
    p.large(x + 0.5f * (size - StoryPen::largeWidth(two, high)), y + 0.46f * size - 0.5f * high, high, two, inkOf(c));
}

int TaleScreen::talk(StoryPen& p, const TaleState& t, const StoryScreenInput& in) {
    const StoryState& m = t.s;
    const float lh = 1.15f * p.line, pad = 0.9f * p.cell, gap = 0.4f * p.line;
    // Between the small map and the speed, whatever the window.
    const float w = std::min(std::min(84.0f * p.cell, 0.56f * p.w), p.w - 540.0f), x = 0.5f * (p.w - w);
    const float size = m.over ? 1.9f * p.line : 3.2f * p.line, tx = x + pad + size + pad, room = x + w - pad - tx;
    const std::vector<std::string> all = p.wrap(m.line, room, 12);
    std::vector<std::vector<std::string>> answers;
    size_t rows = 0;
    for (const std::string& o : m.options) { answers.push_back(p.wrap(o, w - 2.0f * pad - 3.0f * p.cell, 3)); rows += answers.back().size(); }
    const bool hint = !m.over && m.options.empty(), temper = t.temper >= 0.0f;
    const float talk_ = std::max(lh * (float)(all.size() + 1), size), heat = temper ? lh + 0.5f * gap : 0.0f;
    float hh = gap + heat + talk_ + gap + (hint ? lh : 0.0f);
    if (rows) hh += lh * (float)rows + 2.0f * gap * (float)answers.size();
    const float y0 = p.h - hh - 2.2f * p.line;
    const UiColor ink = inkOf(t.colour);
    p.fill(x, y0, w, hh, m.over ? kPlate : kBar);
    p.fill(x, y0, w, 2.0f * p.s, ink);
    float y = y0 + gap;
    if (temper) {
        // How loud it has got; the mark is where they can be left to themselves.
        const float bx = x + pad + 8.0f * p.cell, bw = x + w - pad - bx, by = y + 0.35f * p.line, bh = 0.32f * p.line;
        p.text(x + pad, y, "Temper", kDim);
        p.bar(bx, by, bw, bh, t.temper, t.temper > 0.75f ? kBad : t.temper > 0.45f ? kGold : kGood);
        p.fill(bx + 0.45f * bw, by - 0.12f * p.line, 2.0f * p.s, bh + 0.24f * p.line, kInk);
        y += heat;
    }
    face(p, x + pad, y + 2.0f * p.s, size - 2.0f * p.s, m.speaker, t.colour);
    p.text(tx, y, m.speaker, ink, room);
    float ty = y + lh;
    // Broken before it is written out, so that no word jumps to the next line.
    int left = m.shown;
    for (const std::string& l : all) {
        if (left <= 0) break;
        p.text(tx, ty, l.substr(0, (size_t)left), kInk);
        left -= (int)l.size() + 1;
        ty += lh;
    }
    y += talk_ + gap;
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

// ================================ the small work ===================================
// In the middle, above where people speak: what the hands are at, and what is to press.
void TaleScreen::hands(StoryPen& p, const TaleHandView& v) {
    static const char* const kTitle[(int)TaleHandKind::Count] = { "By ear", "Three valves", "Three wheels", "Now", "Steady" };
    const float w = std::min(std::min(52.0f * p.cell, 0.40f * p.w), p.w - 2.0f * (plate(p).w + 36.0f * p.s)), x = 0.5f * (p.w - w), in = p.cell, room = w - 2.0f * in, lh = 1.15f * p.line, gap = 0.4f * p.line;
    const std::vector<std::string> how = p.wrap(v.hint, room, 3);
    const bool gauges = v.kind == TaleHandKind::Valves, lock = v.kind == TaleHandKind::Lock, echo = v.kind == TaleHandKind::Echo;
    const float body = gauges ? 3.0f * 1.5f * p.line + lh : echo ? 3.2f * p.line : lock ? 3.0f * p.line : 1.6f * p.line;
    const float hh = gap + lh + gap + body + gap + lh * (float)how.size() + gap, y0 = 0.52f * p.h - 0.5f * hh;
    p.fill(x, y0, w, hh, kBar);
    p.fill(x, y0, w, 2.0f * p.s, kWay);
    float y = y0 + gap;
    p.text(x + in, y, kTitle[(int)v.kind], kWay);
    // What is done of it and what has gone wrong, as beads.
    const float b = 0.45f * p.line;
    float bx = x + w - in - b;
    if (!gauges && !lock) for (int i = 0; i < v.most; ++i) { p.fill(bx, y + 0.3f * p.line, b, b, i < v.slips ? kBad : kTrough); bx -= 1.4f * b; }
    bx -= b;
    if (v.rounds > 1) for (int i = v.rounds; i-- > 0;) { p.fill(bx, y + 0.3f * p.line, b, b, i < v.round ? kGood : kTrough); bx -= 1.4f * b; }
    y += lh + gap;
    const float third = room / 3.0f;
    if (echo) {
        static const Vec3 kNote[3] = { { 0.40f, 0.72f, 0.98f }, { 0.96f, 0.72f, 0.28f }, { 0.94f, 0.46f, 0.42f } };
        for (int i = 0; i < 3; ++i) {
            const bool lit = v.lit == i;
            const float kx = x + in + third * (float)i + 0.08f * third, kh = body - 0.3f * p.line - 0.5f * p.line * (float)(2 - i);        // the higher the note, the taller the key
            p.fill(kx, y + body - kh, 0.84f * third, kh, UiColor(kNote[i].x, kNote[i].y, kNote[i].z, lit ? 1.0f : v.mine ? 0.34f : 0.16f));
            p.middle(kx + 0.42f * third, y + body - 1.2f * p.line, std::to_string(i + 1), lit || v.mine ? kInk : kFaint);
        }
    } else if (gauges) {
        for (int g = 0; g < 3; ++g) {
            const float gy = y + 1.5f * p.line * (float)g, gx = x + in + 8.0f * p.cell, each = (x + w - in - gx) / 5.0f;
            const bool right = v.gauge[g] == v.want[g];
            p.text(x + in, gy + 0.1f * p.line, "Gauge " + std::string(1, (char)('A' + g)), right ? kGood : kDim);
            for (int i = 0; i < 5; ++i) p.fill(gx + each * (float)i + 2.0f * p.s, gy + 0.15f * p.line, each - 4.0f * p.s, 0.7f * p.line, i <= v.gauge[g] ? (right ? kGood : kGold) : kTrough);
            p.edge(gx + each * (float)v.want[g], gy, each, p.line, kInk, 2.0f * p.s);
        }
        const float ky = y + 4.5f * p.line;
        for (int i = 0; i < 3; ++i) p.middle(x + in + third * ((float)i + 0.5f), ky, key(std::to_string(i + 1), third > 11.0f * p.cell ? "valve" : ""), kWay);
    } else if (lock) {
        for (int i = 0; i < 3; ++i) {
            const float kw = 3.2f * p.line, kx = x + in + third * ((float)i + 0.5f) - 0.5f * kw;
            p.fill(kx, y, kw, 2.6f * p.line, kTrough);
            const float high = 1.5f * p.line;
            p.large(kx + 0.5f * (kw - StoryPen::largeWidth("0", high)), y + 0.55f * p.line, high, std::to_string(v.gauge[i]), kInk);
        }
    } else {
        const float by = y + 0.45f * p.line, bh = 0.7f * p.line;
        p.fill(x + in, by, room, bh, kTrough);
        const bool well = v.needle >= v.lo && v.needle <= v.hi;
        p.fill(x + in + room * v.lo, by, room * (v.hi - v.lo), bh, UiColor(kGood.r, kGood.g, kGood.b, well ? 0.85f : 0.45f));
        p.fill(x + in + (room - 4.0f * p.s) * saturate(v.needle), by - 0.25f * p.line, 4.0f * p.s, bh + 0.5f * p.line, kInk);
        if (v.kind == TaleHandKind::Steady) p.bar(x + in, by + bh + 0.35f * p.line, room, 0.18f * p.line, v.held, kWay);
    }
    y += body + gap;
    for (const std::string& l : how) { p.text(x + in, y, l, kDim); y += lh; }
}

// ==================================== the cards ====================================
void TaleScreen::card(StoryPen& p) {
    const float t = kCard - m_cardLeft, a = std::min(std::min(t / 0.6f, m_cardLeft / 1.0f), 1.0f);
    auto fade = [&](UiColor k) { k.a *= a; return k; };
    const float high = std::min(0.070f * p.h, 0.045f * p.w), room = 0.8f * p.w;
    const std::vector<std::string> l = p.wrap(m_card.line, std::min(room, 74.0f * p.cell), 7);
    const float head = p.headline(0, 0, room, high, 2, m_card.title, kInk, true, true);
    const float hh = 1.2f * p.line + 1.6f * p.line + head + 1.2f * p.line + 1.3f * p.line * (float)l.size() + p.line;
    float y = std::max(std::min(0.42f * p.h - 0.5f * hh, p.h - 264.0f - hh), 0.0f);         // clear of the small map
    p.fill(0, y, p.w, hh, fade(UiColor(0.02f, 0.025f, 0.035f, 0.88f)));
    p.fill(0, y, p.w, 2.0f * p.s, fade(kWay));
    p.fill(0, y + hh - 2.0f * p.s, p.w, 2.0f * p.s, fade(kWay));
    y += 1.2f * p.line;
    p.middle(0.5f * p.w, y, m_card.end ? "And so it ended" : "Somebody one gets to know", fade(kWay));
    y += 1.6f * p.line;
    y += p.headline(0.1f * p.w, y, room, high, 2, m_card.title, fade(kInk), true) + 1.2f * p.line;
    for (const std::string& s : l) { p.middle(0.5f * p.w, y, s, fade(kDim)); y += 1.3f * p.line; }
}

} // namespace pm
