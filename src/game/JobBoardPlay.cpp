// JobBoardPlay.cpp - what is seen of a job while it is done, and when it is over. See JobBoard.h.
#include "JobBoardPen.h"
#include "Look.h"

namespace pm {
using namespace jobink;

void JobBoard::play(DevUI& ui, JobCenter& c, float w, float h, float top, float dt, bool dismiss) {
    JobPen p(ui, w, h, trace);
    m_sure = 0.0f;
    if (c.takeEnded()) m_summary = 9.0f;
    std::string note = c.takeNote();
    if (note.empty()) note = c.state().note;
    if (c.working() && !note.empty()) { m_noteText = note; m_note = 4.5f; }
    // Found outside of any job: the same line, by itself.
    else if (!note.empty() && !c.state().over()) { m_noteText = note; m_note = 4.5f; }
    m_note = std::max(m_note - dt, 0.0f);
    if (c.working()) {
        m_summary = 0.0f;
        working(p, c, top, dt);
        if (!c.state().question.empty()) question(p, c.state());
        if (c.state().table.live) table(p, c.state());
    } else if (m_summary > 0.0f) {
        m_summary = dismiss ? 0.0f : std::max(m_summary - dt, 0.0f);
        if (m_summary > 0.0f && c.offer()) summary(p, c);
    } else if (m_note > 0.0f) {
        look::Pen q(p.ui);
        q.trace = trace;
        q.notice(uimark::Check, L"", look::say(look::widen(m_noteText)), L"", top, std::min(m_note / 0.4f, 1.0f));
    }
}

// The panel grows with what there is to say: measured first, then drawn on its plate.
void JobBoard::working(JobPen& p, const JobCenter& c, float top, float dt) {
    (void)dt;
    const JobState& s = c.state();
    look::Pen q(p.ui);
    q.trace = trace;
    look::TaskCard t;
    t.title = look::say(look::widen(jobName(s.kind)));
    t.head = look::say(look::widen(s.objective));
    t.body = look::say(look::widen(keys(s.detail)));
    if (s.timeLeft >= 0.0f) t.clock = look::widen(jobClock(s.timeLeft));
    t.hurry = s.timeLeft >= 0.0f && s.timeLeft < std::max(0.2f * s.timeFull, 10.0f);
    if (s.place > 0) t.count = look::say(L"place " + std::to_wstring(s.place) + L" of " + std::to_wstring(s.field));
    else if (s.steps > 1) t.count = look::say(std::to_wstring(std::min(s.step + 1, s.steps)) + L" of " + std::to_wstring(s.steps));
    if (s.earned) { t.sum = look::widen(jobMoney(s.earned)); t.sumInk = s.earned < 0 ? look::kBad : look::kGood; }
    if (s.mood >= 0.0f) {
        // What the bar is of: people, a car, a thing in one's hands.
        static const wchar_t* const kOf[kJobKinds] = { L"Mood", L"Whole", L"Whole", L"Mood", L"", L"Car", L"Group", L"", L"", L"", L"Grip", L"", L"" };
        t.meterOf = look::say(kOf[(int)s.kind]);
        t.meter = s.mood;
        t.meterInk = s.mood > 0.5f ? look::kGood : s.mood > 0.25f ? look::kLamp : look::kBad;
    }
    t.hold = s.hold;
    t.progress = s.progress;
    if (m_note > 0.0f) t.note = look::say(look::widen(m_noteText));
    q.card(t, top);
}

// The tour wants to know something: over the middle of the lower edge, out of the
// way of the small map and the speed.
void JobBoard::question(JobPen& p, const JobState& s) {
    look::Pen q(p.ui);
    q.trace = trace;
    look::Speech t;
    t.who = look::say(look::widen(jobName(s.kind)));
    t.line = look::say(look::widen(s.question));
    for (int i = 0; i < 3; ++i) t.answers.push_back(look::say(look::widen(s.answer[i])));
    q.speech(t, look::noMouse());
}

// ==================================== the table ====================================
namespace {
// Seven by seven, a row a byte.
const uint8_t kSuit[4][7] = { { 0x08, 0x1C, 0x3E, 0x7F, 0x7F, 0x2A, 0x1C }, { 0x36, 0x7F, 0x7F, 0x7F, 0x3E, 0x1C, 0x08 },
                              { 0x08, 0x1C, 0x3E, 0x7F, 0x3E, 0x1C, 0x08 }, { 0x1C, 0x1C, 0x6B, 0x7F, 0x6B, 0x08, 0x1C } };
void suitAt(JobPen& p, float x, float y, float size, int suit, const UiColor& c) {
    const float q = size / 7.0f;
    for (int r = 0; r < 7; ++r)
        for (int a = 0; a < 7;) {
            int b = a;
            while (b < 7 && (kSuit[suit & 3][r] >> (6 - b) & 1)) ++b;
            if (b > a) p.fill(x + q * (float)a, y + q * (float)r, q * (float)(b - a), q, c);
            a = b + 1;
        }
}
void cardAt(JobPen& p, float x, float y, float w, float h, int card, bool last) {
    static const char* const kRank[15] = { "", "", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A" };
    const int suit = card >> 4 & 3;
    const UiColor paint = suit == 1 || suit == 2 ? UiColor(0.72f, 0.12f, 0.12f) : UiColor(0.08f, 0.09f, 0.11f);
    p.fill(x, y, w, h, last ? UiColor(0.95f, 0.94f, 0.90f) : UiColor(0.62f, 0.62f, 0.60f));
    const std::string t = kRank[std::min(card & 15, 14)];
    // No shadow on paper: written straight onto it.
    const float side = std::min(0.55f * w, h - 1.7f * p.line);
    suitAt(p, x + 0.5f * (w - side), y + h - side - 0.25f * p.line, side, suit, paint);
    p.fill(x + 0.5f * w - p.cell * 1.4f, y + 0.12f * p.line, 2.8f * p.cell, 1.05f * p.line, paint);
    p.middle(x + 0.5f * w, y + 0.12f * p.line, t, UiColor(1, 1, 1));
}
void dieAt(JobPen& p, float x, float y, float d, int n) {
    p.fill(x, y, d, d, UiColor(0.95f, 0.94f, 0.90f));
    static const uint16_t kPips[7] = { 0, 0x010, 0x101, 0x111, 0x145, 0x155, 0x16D };     // three by three
    const float q = d / 3.0f, pip = 0.20f * d;
    for (int i = 0; i < 9; ++i)
        if (kPips[std::min(std::max(n, 0), 6)] >> i & 1) p.fill(x + q * ((float)(i % 3) + 0.5f) - 0.5f * pip, y + q * ((float)(i / 3) + 0.5f) - 0.5f * pip, pip, pip, UiColor(0.10f, 0.11f, 0.13f));
}
}

void JobBoard::table(JobPen& p, const JobState& s) {
    const JobTable& t = s.table;
    const float w = std::min(62.0f * p.cell, 0.46f * p.w), x = 0.5f * (p.w - w), in = p.cell, lh = 1.3f * p.line;
    const float ch = 4.2f * p.line, h = 0.5f * p.line + lh + ch + 0.6f * p.line + lh * (t.dice ? 3.0f : 2.0f) + lh, y0 = p.h - h - 2.2f * p.line;
    p.fill(x, y0, w, h, kBar);
    p.fill(x, y0, w, 3.0f * p.s, kGold);
    float y = y0 + 0.5f * p.line;
    p.text(x + in, y, t.dice ? "Dice against the wall" : "High or low", kGold, 0.5f * w);
    p.right(x + w - in, y, "Pot " + jobMoney((int)t.pot), kGood);
    y += lh;
    if (t.dice) {
        const float d = 0.8f * ch;
        for (int i = 0; i < 2; ++i) dieAt(p, 0.5f * p.w + (i ? 0.15f : -1.15f) * d, y + 0.1f * ch, d, t.die[i]);
    } else {
        const float step = std::min((w - 2.0f * in) / 8.0f, 0.75f * ch), cw = 0.9f * step, all = step * (float)t.cards - 0.1f * step;
        for (int i = 0; i < t.cards; ++i) cardAt(p, 0.5f * (p.w - all) + step * (float)i, y, cw, ch, t.card[i], i + 1 == t.cards);
    }
    y += ch + 0.6f * p.line;
    static const char* const kDice[3] = { "Under seven", "Seven", "Over seven" }, * const kCards[2] = { "Higher", "Lower" };
    if (t.pot <= 0.0f) { p.text(x + in, y, "The stake is gone. Better luck elsewhere.", kInk, w - 2.0f * in); return; }
    for (int i = 0; i < (t.dice ? 3 : 2); ++i, y += lh) {
        const bool can = t.chance[i] > 0.0f;
        p.text(x + in, y, std::to_string(i + 1), can ? kGold : kFaint);
        p.text(x + in + 3.0f * p.cell, y, t.dice ? kDice[i] : kCards[i], can ? kInk : kFaint);
        p.right(x + w - in, y, can ? jobText("%d in 100   pot to %s", (int)std::lround(100.0f * t.chance[i]), jobMoney((int)(t.pot * t.pays[i])).c_str()) : "not to be had", can ? kDim : kFaint);
    }
    p.text(x + in, y, t.mayStop ? keyNext + ": take the pot and go" : "Win once and you may leave with the pot", kDim, w - 2.0f * in);
}

// =================================== the summary ===================================
void JobBoard::summary(JobPen& p, const JobCenter& c) {
    const JobState& s = c.state();
    const JobOffer& o = *c.offer();
    const JobRecord& rec = c.career.record[(int)o.kind];
    const bool done = s.phase == JobPhase::Done;
    const float lh = 1.3f * p.line, w = std::min(std::max(56.0f * p.cell, 0.30f * p.w), 0.6f * p.w), x = 0.5f * (p.w - w), in = 1.5f * p.cell, r = x + w - in;
    // A long shift has more lines than there is room for: the rest is summed up.
    const int fits = std::max(2, (int)((0.72f * p.h - 9.5f * lh) / lh)), all = (int)s.lines.size(), show = all <= fits ? all : fits - 1;
    const float h = 1.0f * p.line + 2.0f * lh + 0.5f * p.line + lh * (float)(std::min(all, fits)) + 0.6f * p.line + lh * (done ? 4.0f : 3.0f) + lh + 0.6f * p.line;
    const float y0 = std::max(0.44f * p.h - 0.5f * h, 2.0f * p.line);
    p.fill(x, y0, w, h, kBack);
    p.fill(x, y0, w, 4.0f * p.s, done ? kGood : kBad);
    float y = y0 + p.line;
    p.text(x + in, y, done ? "Done" : jobFailText(s.why), done ? kGood : kBad, w - 2.0f * in);
    y += lh;
    p.text(x + in, y, std::string(jobName(o.kind)) + ": " + o.title, kDim, w - 2.0f * in);
    y += lh + 0.5f * p.line;
    auto row = [&](const std::string& t, const std::string& v, const UiColor& a, const UiColor& b) {
        p.right(r, y, v, b);
        p.text(x + in, y, t, a, w - 2.0f * in - p.width(v) - p.cell);
        y += lh;
    };
    int rest = 0;
    for (int i = 0; i < all; ++i) {
        const JobLine& l = s.lines[(size_t)i];
        if (i < show) row(l.text, jobMoney(l.amount), kInk, l.amount < 0 ? kBad : kInk); else rest += l.amount;
    }
    if (show < all) row(jobText("and %d more", all - show), jobMoney(rest), kInk, kInk);
    p.fill(x + in, y + 0.2f * p.line, w - 2.0f * in, std::max(1.0f, p.s), kTrough);
    y += 0.6f * p.line;
    row("In all", jobMoney(s.money), kGold, s.money < 0 ? kBad : kGold);
    row("Time   " + jobClock(s.seconds) + (s.metres > 50.0f ? "   " + jobLength(s.metres) : ""), jobText("reputation %+d", s.reputation), kDim, s.reputation < 0 ? kBad : kDim);
    const float bx = x + in + 13.0f * p.cell;
    if (done) {
        p.text(x + in, y, "How well", kDim);
        p.bar(bx, y + 0.35f * p.line, r - bx, 0.35f * p.line, s.quality, s.quality > 0.85f ? kGood : kGold);
        y += lh;
    }
    const std::string lv = c.levelledUp() ? jobText("Now level %d", rec.level()) : jobText("Level %d", rec.level());
    p.text(x + in, y, lv, c.levelledUp() ? kGood : kDim);
    p.bar(bx, y + 0.35f * p.line, r - bx, 0.35f * p.line, rec.toNext(), kGold);
    y += lh;
    p.text(x + in, y, "Enter: go on   " + keyBoard + ": more work", kFaint, w - 2.0f * in);
}

} // namespace pm
