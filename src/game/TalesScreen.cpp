// TalesScreen.cpp - the panel, the talk, the small work, the cards. The book is in
// TalesNotebook.cpp, the papers in TalesPapers.cpp. See TalesScreen.h.
#include "TalesScreen.h"
#include "StoryPen.h"
#include "TaskLook.h"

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

float TaleScreen::panel(StoryPen& p, const TaleState& s, float top) {
    const StoryState& m = s.s;
    const bool failed = m.phase == StoryPhase::Failed;
    look::Pen q(p.ui);
    q.trace = trace;
    look::TaskCard t = look::taskOf(m);
    t.headMost = 6; t.bodyMost = 9;
    if (failed) { if (!s.whyText.empty()) t.head = look::say(look::widen(s.whyText)); }
    else {
        t.accent = look::kWay;
        if (m_noteLeft > 0.0f) t.note = look::say(look::widen(m_note));
    }
    if (!m.prompt.empty()) t.keys.push_back({ look::widen(keyUse), look::say(look::widen(m.prompt)) });
    if (failed) t.keys.push_back({ look::widen(keyGiveUp), look::say(L"put it aside") });
    return q.card(t, top);
}

float TaleScreen::ended(StoryPen& p, float top) {
    look::Pen q(p.ui);
    q.trace = trace;
    look::TaskCard t;
    t.accent = look::kGood;
    t.title = look::say(L"Done");
    t.head = look::say(look::widen(m_endedText));
    t.sum = look::widen(m_endedPay);
    t.keys.push_back({ look::widen(keyBook), look::say(L"how it stands") });
    return q.card(t, top);
}

// On the handset: who it is from, and all of it.
void TaleScreen::mail(StoryPen& p, float top) {
    look::Pen q(p.ui);
    const std::wstring text = look::say(look::widen(m_mails[0].text));
    if (top + q.flow(UiFont::Text, text, q.cardWidth() - q.u(60.0f)).high() + 4.0f * q.line() > p.h - 140.0f) return;     // no room under a full panel: it is in the book
    q.trace = trace;
    q.notice(uimark::Phone, look::say(L"Message"), look::say(look::widen(m_mails[0].from)), text, top, std::min(std::max(m_mailLeft, 0.0f) / 0.4f, 1.0f), look::kWay, 16);
}

// ==================================== the talk =====================================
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

int TaleScreen::talk(StoryPen& p, const TaleState& s, const StoryScreenInput& in) {
    const StoryState& m = s.s;
    look::Pen q(p.ui);
    q.trace = trace;
    look::Speech t = look::speechOf(m, inkOf(s.colour));
    if (s.temper >= 0.0f) { t.temper = s.temper; t.temperOf = 0.45f; t.temperName = look::say(L"Temper"); t.passing = false; }
    if (!m.over && m.options.empty())
        t.foot = { { { look::widen(keyNext) }, look::say(m.shown < (int)m.line.size() ? L"all of it" : L"go on") }, { { look::widen(keySkip) }, look::say(L"skip") } };
    return q.speech(t, in.ui);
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
