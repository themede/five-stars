// JobBoardPlay.cpp - what is seen of a job while it is done, and when it is over. See JobBoard.h.
#include "JobBoardPen.h"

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
        const float pw = std::min(p.width(m_noteText) + 2.0f * p.cell, 0.4f * w), x = w - 18.0f * p.s - pw;
        p.fill(x, top, pw, 1.8f * p.line, kPlate);
        p.text(x + p.cell, top + 0.4f * p.line, m_noteText, kGold, pw - 2.0f * p.cell);
    }
}

// The panel grows with what there is to say: measured first, then drawn on its plate.
void JobBoard::working(JobPen& p, const JobCenter& c, float top, float dt) {
    (void)dt;
    const JobState& s = c.state();
    const float pad = 18.0f * p.s, in = 0.8f * p.cell, pw = std::min(std::max(36.0f * p.cell, 0.21f * p.w), 0.34f * p.w), x = p.w - pad - pw, r = x + pw - in, room = pw - 2.0f * in;
    const float lh = 1.15f * p.line, bar = 0.30f * p.line, gap = 0.35f * p.line;
    const std::vector<std::string> what = p.wrap(s.objective, room, 2), more = p.wrap(keys(s.detail), room, 2);
    const std::vector<std::string> said = m_note > 0.0f ? p.wrap(m_noteText, room, 2) : std::vector<std::string>();
    std::string count;
    if (s.steps > 1) count = std::to_string(std::min(s.step + 1, s.steps)) + " of " + std::to_string(s.steps);
    if (s.place > 0) count = "place " + std::to_string(s.place) + " of " + std::to_string(s.field);
    const bool mood = s.mood >= 0.0f, hold = s.hold > 0.0f;
    float hh = gap + lh + gap + lh * (float)(what.size() + more.size()) + gap + lh + bar + gap;
    if (mood) hh += lh;
    if (hold) hh += bar + gap;
    if (!said.empty()) hh += gap + lh * (float)said.size();
    p.fill(x, top, pw, hh, kPlate);
    p.fill(x, top, 3.0f * p.s, hh, kGold);

    float y = top + gap;
    std::string clock = s.timeLeft >= 0.0f ? jobClock(s.timeLeft) : "";
    const bool hurry = s.timeLeft >= 0.0f && s.timeLeft < std::max(0.2f * s.timeFull, 10.0f);
    p.text(x + in, y, jobName(s.kind), kGold, room - p.width(clock) - p.cell);
    p.right(r, y, clock, hurry ? kBad : kInk);
    y += lh + gap;
    for (const std::string& l : what) { p.text(x + in, y, l, kInk); y += lh; }
    for (const std::string& l : more) { p.text(x + in, y, l, kDim); y += lh; }
    if (mood) {
        // What the bar is of: people, a car, a thing in one's hands.
        static const char* const kOf[kJobKinds] = { "Mood", "Whole", "Whole", "Mood", "", "Car", "Group", "", "", "", "Grip", "", "" };
        const std::string of = kOf[(int)s.kind];
        p.text(x + in, y, of, kDim);
        const float bx = x + in + 7.0f * p.cell;
        p.bar(bx, y + 0.35f * p.line, r - bx, bar, s.mood, s.mood > 0.5f ? kGood : s.mood > 0.25f ? kGold : kBad);
        y += lh;
    }
    if (hold) { p.bar(x + in, y, room, bar, s.hold, kWay); y += bar + gap; }
    y += gap;
    p.text(x + in, y, count, kDim, 0.6f * room);
    if (s.earned) p.right(r, y, jobMoney(s.earned), s.earned < 0 ? kBad : kGood);
    y += lh;
    p.bar(x + in, y, room, bar, s.progress, kGold);
    y += bar;
    if (!said.empty()) {
        y += gap;
        for (const std::string& l : said) { p.text(x + in, y, l, kGold); y += lh; }
    }
}

// The tour wants to know something: over the middle of the lower edge, out of the
// way of the small map and the speed.
void JobBoard::question(JobPen& p, const JobState& s) {
    const float w = std::min(62.0f * p.cell, 0.46f * p.w), x = 0.5f * (p.w - w), in = p.cell, lh = 1.3f * p.line;
    const std::vector<std::string> ask = p.wrap(s.question, w - 2.0f * in, 2);
    const float h = 0.6f * p.line + lh * (float)(ask.size() + 3) + 0.4f * p.line, y0 = p.h - h - 2.2f * p.line;
    p.fill(x, y0, w, h, kBar);
    p.fill(x, y0, w, 3.0f * p.s, kGold);
    float y = y0 + 0.6f * p.line;
    for (const std::string& l : ask) { p.text(x + in, y, l, kInk); y += lh; }
    for (int i = 0; i < 3; ++i, y += lh) {
        p.text(x + in, y, std::to_string(i + 1), kGold);
        p.text(x + in + 3.0f * p.cell, y, s.answer[i], kDim, w - 2.0f * in - 3.0f * p.cell);
    }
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
