// PhoneAppsTools.cpp - the apps that look inwards: the bank, deliveries, notes, the clock, the
// album and the settings. See PhoneApps.h.
#include "PhoneAppsPen.h"
#include "PhotoMode.h"

namespace pm {
using namespace phoneink;

// ---- the bank ----------------------------------------------------------------------------
void PhoneApps::bank(PhonePage& g, const PhoneFeed& f) {
    int in = 0, out = 0;
    for (const Entry& e : m_bank) if (e.day == m_day) (e.money > 0 ? in : out) += e.money;
    g.draw(5.4f, [&f](PagePen& p, float x, float y, float w, float h, bool) {
        const look::Box b{ x + p.u(8.0f), y, w - p.u(16.0f), h - p.u(8.0f) };
        const float in_ = p.u(14.0f);
        p.q.fade(b, UiColor(.120f, .330f, .340f, 1), UiColor(.050f, .135f, .160f, 1), true, p.u(12.0f));
        p.q.outline(b, UiColor(1, 1, 1, 0.12f), p.u(12.0f), p.q.hair());
        p.q.mark(uimark::Bank, b.x + b.w - in_ - p.q.markSize(true), b.y + in_, UiColor(1, 1, 1, 0.35f), true);
        p.text(b.x + in_, b.y + p.u(12.0f), "First Avenue Savings", UiColor(.74f, .90f, .88f), PagePen::kAll, UiFont::Caption);
        const float high = p.ui.lineHeight(UiFont::Display);
        p.text(b.x + in_, b.y + b.h - high - p.u(6.0f), jobMoney(std::min(f.cash, 999999999)), kInk, b.w - 2 * in_, UiFont::Display);
        p.text(b.x + in_, b.y + b.h - high - p.u(6.0f) - 0.86f * p.ui.lineHeight(UiFont::Caption), "In cash", UiColor(.74f, .90f, .88f), PagePen::kAll, UiFont::Caption);
    });
    g.pair(-1, "In today", jobMoney(in), kGood);
    g.pair(-1, "Out today", jobMoney(out), out ? kBad : kDim);
    if (branch) {
        const PhoneMoney& m = *branch;
        g.head("At the branch");
        g.pair(-1, "Account", jobMoney(m.account), m.account < 0 ? kBad : kInk);
        if (m.savings) g.pair(-1, "Put by", jobMoney(m.savings), kInk);
        if (m.owed) g.pair(-1, "Owed", jobMoney(m.owed) + ", Fridays " + jobMoney(m.friday), kBad);
        g.pair(-1, "All told", jobMoney(m.worth), kGood);
        if (!m.tax.empty()) g.text(m.tax, kDim);
        if (!m.trade.empty()) g.text(m.trade, kDim);
        if (!m.firms.empty()) g.head("Yours");
        for (size_t i = 0; i < m.firms.size(); ++i) g.two(-1, m.firms[i].name, m.firms[i].note, (m.firms[i].left > 0 ? "+" : "") + jobMoney(m.firms[i].left), m.firms[i].bad || m.firms[i].left < 0 ? kBad : kGood);
    }
    // The balance after each of the last entries.
    if (m_bank.size() > 2) g.draw(3.4f, [this](PagePen& p, float x, float y, float w, float h, bool) {
        const size_t n = std::min<size_t>(m_bank.size(), 24), from = m_bank.size() - n;
        int lo = m_bank[from].after, hi = lo;
        for (size_t i = from; i < m_bank.size(); ++i) { lo = std::min(lo, m_bank[i].after); hi = std::max(hi, m_bank[i].after); }
        const float hh = h - p.u(8.0f), left = x + p.u(14.0f), bw = (w - p.u(28.0f)) / (float)n;
        for (size_t i = 0; i < n; ++i) {
            const Entry& e = m_bank[from + i];
            const float t = 0.12f + 0.88f * (float)((double)e.after - lo) / (float)std::max((double)hi - lo, 1.0);
            p.fill(left + bw * (float)i, y + hh * (1 - t), std::max(bw * 0.72f, 1.0f), hh * t, look::faded(e.money > 0 ? kGood : kBad, 0.85f), 0.2f * bw);
        }
    });
    g.head("Statement");
    if (m_bank.empty()) g.text("Nothing has moved. The bank is very pleased with you.", kDim);
    int day = 0;
    for (size_t i = m_bank.size(); i-- > 0;) {
        const Entry& e = m_bank[i];
        if (e.day != day) { day = e.day; g.text(day == m_day ? "Today" : jobText("Day %d", day), kFaint); }
        g.two((int)i, e.why, clockText(e.hour) + ", then " + jobMoney(e.after), (e.money > 0 ? "+" : "") + jobMoney(e.money), e.money > 0 ? kGood : kBad);
    }
    g.show();
}

// ---- brought to the kerb ----------------------------------------------------------------------
void PhoneApps::shop(PhonePage& g, const PhoneFeed& f) {
    static const std::vector<PhoneShop> none;
    const std::vector<PhoneShop>& all = f.shops ? *f.shops : none;
    const auto fee = [](int price) { return 3 + price / 20; };
    int going = 0;
    for (const Order& o : m_orders) going += o.at >= 0;
    // m_id holds the shop, and past the first page the goods as well.
    const int at = m_id % 1000, item = m_id / 1000;
    if (m_depth == 2 && at < (int)all.size() && item < (int)all[(size_t)at].goods.size()) {
        const PhoneShop& s = all[(size_t)at];
        const PhoneGoods& q = s.goods[(size_t)item];
        const int total = q.price + fee(q.price);
        g.head(s.name);
        g.text(q.name, kInk, UiFont::Head); g.text(q.line, kDim);
        g.gap();
        g.pair(-1, "Price", jobMoney(q.price), kInk);
        g.pair(-1, "Brought to you", jobMoney(fee(q.price)), kInk);
        g.pair(-1, "At the door", jobMoney(total), kGold);
        g.gap();
        const char* why = !s.open ? "They are shut." : q.sold ? "Sold out until the morning." : going >= 3 ? "Three on the way already. He has two hands." : f.cash < total ? "You could not pay him." : nullptr;
        if (why) g.text(why, kBad); else g.button(1, "Have it brought", kGood);
        if (g.show() == 1) {
            Order o; o.id = q.id; o.price = total; o.name = q.name; o.shop = s.name;
            o.at = m_now + 50 + 25 * going + (double)((q.id * 37 + (int)m_now) % 40);
            m_orders.push_back(o);
            go(PhoneApp::Shop);
        }
        return;
    }
    if (m_depth >= 1 && at < (int)all.size()) {
        const PhoneShop& s = all[(size_t)at];
        g.head(s.name); g.text(s.hours, s.open ? kDim : kBad); g.gap();
        for (size_t i = 0; i < s.goods.size(); ++i) g.two((int)i, s.goods[i].name, s.goods[i].line, s.goods[i].sold ? "sold out" : jobMoney(s.goods[i].price), s.goods[i].sold ? kFaint : kGold);
        const int hit = g.show();
        if (hit >= 0) go(PhoneApp::Shop, 2, at + 1000 * hit);
        return;
    }
    if (going) {
        g.head("On the way");
        for (const Order& o : m_orders) if (o.at >= 0) { g.two(-1, o.name, o.shop + ", " + jobMoney(o.price), jobClock((float)std::max(o.at - m_now, 0.0)), kGold); g.rows.back().share = 1 - (float)std::min(std::max((o.at - m_now) / 140, 0.0), 1.0); }
    }
    g.head("They will bring it");
    if (all.empty()) g.text("Nobody delivers out here.", kDim);
    for (size_t i = 0; i < all.size(); ++i) g.two((int)i, all[i].name, all[i].hours, all[i].open ? "open" : "shut", all[i].open ? kGood : kFaint);
    const int hit = g.show();
    if (hit >= 0) go(PhoneApp::Shop, 1, hit);
}

// ---- notes ------------------------------------------------------------------------------------------
void PhoneApps::notes(PhonePage& g, const PhoneFeed&) {
    constexpr size_t kMostNotes = 12, kMostLetters = 160;
    if (m_depth == 0) {
        if (m_notes.size() < kMostNotes) g.button(1000, "A new one");
        if (m_notes.empty()) { g.gap(); g.text("Write it down. You will not remember; nobody does.", kDim); }
        for (size_t i = m_notes.size(); i-- > 0;) g.two((int)i, m_notes[i].text.empty() ? "(empty)" : m_notes[i].text, jobText("day %d", m_notes[i].day));
        const int hit = g.show();
        if (hit == 1000) { m_notes.push_back({ "", m_day }); go(PhoneApp::Notes, 2, (int)m_notes.size() - 1); }
        else if (hit >= 0) go(PhoneApp::Notes, 1, hit);
        return;
    }
    if (m_id >= (int)m_notes.size()) { go(PhoneApp::Notes); return; }
    PhoneNote& q = m_notes[(size_t)m_id];
    if (m_depth == 1) {
        if (q.text.empty()) { m_notes.erase(m_notes.begin() + m_id); go(PhoneApp::Notes); return; }
        g.text(jobText("Day %d", q.day), kFaint); g.gap(0.3f);
        g.text(q.text); g.gap(1);
        g.button(1, "Write on"); g.button(2, "Tear it out", kBad);
        const int hit = g.show();
        if (hit == 1) go(PhoneApp::Notes, 2, m_id);
        if (hit == 2) { m_notes.erase(m_notes.begin() + m_id); go(PhoneApp::Notes); }
        return;
    }
    // Writing: five lines of paper, and letters to press for whoever has none of his own.
    PagePen& p = g.p;
    const DevUIInput& u = g.in.ui;
    const float L = p.line;
    static const char* const keys[5] = { "1234567890", "abcdefghij", "klmnopqrst", "uvwxyz.,'?", "" };
    const char* const wide[3] = { "Space", "Erase", "Done" };
    const auto put = [&](char c) { if (c >= 32 && c < 127 && q.text.size() < kMostLetters && !(c == 32 && q.text.empty())) q.text += q.text.empty() || (q.text.size() > 1 && q.text[q.text.size() - 2] == '.') ? (char)(c >= 'a' && c <= 'z' ? c - 32 : c) : c; };
    for (char c : g.in.typed) put(c);
    if (g.in.erase && !q.text.empty()) q.text.pop_back();
    const std::vector<std::wstring> lines = p.wrap(look::widen(q.text) + L"_", g.w - p.u(36.0f), 9);
    const float paper = std::fmax(8.2f, 1.15f * (float)lines.size() + 0.8f) * L, low = p.ui.lineHeight(UiFont::Caption);
    p.q.fill({ g.x + p.u(8.0f), g.y, g.w - p.u(16.0f), paper }, kCard, p.u(9.0f));
    for (size_t i = 0; i < lines.size(); ++i) p.text(g.x + p.u(18.0f), g.y + (0.4f + 1.15f * (float)i) * L, lines[i], kInk);
    p.right(g.x + g.w - p.u(14.0f), g.y + paper + p.u(5.0f), jobText("%d left", (int)(kMostLetters - q.text.size())), kFaint, UiFont::Caption);
    const float ky = g.y + paper + low + p.u(12.0f), kh = std::fmin((g.y + g.h - ky) / 5, p.u(44.0f)), kx = g.x + p.u(6.0f), kw = (g.w - p.u(12.0f)) / 10;
    m_keyY = (m_keyY + (int)u.navDown - (int)u.navUp + 5) % 5;
    const int across = m_keyY == 4 ? 3 : 10;
    if (u.navDown || u.navUp) m_keyX = m_keyY == 4 ? m_keyX * 3 / 10 : u.navUp && m_keyY == 3 && m_keyX < 3 ? m_keyX * 4 : m_keyX;
    m_keyX = (std::min(m_keyX, across - 1) + (int)u.navRight - (int)u.navLeft + across) % across;
    int press = u.navActivate ? m_keyY * 10 + m_keyX : -1;
    for (int r = 0; r < 5; ++r) {
        const int n = r == 4 ? 3 : 10;
        const float w = r == 4 ? 10 * kw / 3 : kw;
        for (int i = 0; i < n; ++i) {
            const float x = kx + w * (float)i, y = ky + kh * (float)r;
            if (jobInside(u, x, y, w, kh)) { if (g.moved || u.mouseClicked) { m_keyX = i; m_keyY = r; } if (u.mouseClicked) press = r * 10 + i; }
            const bool on = m_keyX == i && m_keyY == r;
            const look::Box b{ x + p.u(2.0f), y + p.u(2.5f), w - p.u(4.0f), kh - p.u(5.0f) };
            p.q.fill(b, on ? kGold : kCard, p.u(6.0f));
            p.q.inBox(UiFont::Text, b, r == 4 ? phrase(wide[i]) : std::wstring(1, (wchar_t)keys[r][i]), on ? look::kOnLamp : kInk);
        }
    }
    if (press >= 40) { if (press == 40) put(' '); else if (press == 41) { if (!q.text.empty()) q.text.pop_back(); } else { q.day = m_day; if (q.text.empty()) m_notes.erase(m_notes.begin() + m_id); go(PhoneApp::Notes); } }
    else if (press >= 0) put(keys[press / 10][press % 10]);
}

// ---- the clock -----------------------------------------------------------------------------------------
void PhoneApps::clock(PhonePage& g, const PhoneFeed& f) {
    const float hour = m_hour;
    const bool twelve = settings.twelve;
    g.draw(6.4f, [hour, twelve](PagePen& p, float x, float y, float w, float h, bool) {
        const float r = 0.44f * h, cx = x + r + p.u(16.0f), cy = y + 0.48f * h;
        p.disc(cx, cy, r, kCard);
        for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12, k = i % 3 ? 0.88f : 0.80f; p.stroke(cx + r * k * std::sin(a), cy - r * k * std::cos(a), cx + 0.94f * r * std::sin(a), cy - 0.94f * r * std::cos(a), i % 3 ? kFaint : kInk, p.u(i % 3 ? 1.2f : 2.2f)); }
        const float a = TWO_PI * hour / 12, b = TWO_PI * hour;
        p.stroke(cx, cy, cx + 0.48f * r * std::sin(a), cy - 0.48f * r * std::cos(a), kInk, p.u(3.4f)); p.stroke(cx, cy, cx + 0.74f * r * std::sin(b), cy - 0.74f * r * std::cos(b), kGold, p.u(2.4f));
        p.disc(cx, cy, p.u(3.4f), kGold);
        const float shown = twelve ? std::fmod(hour + 11, 12.0f) + 1 : hour, high = p.ui.lineHeight(UiFont::Figure), end = x + w - p.u(18.0f);
        p.right(end, cy - 0.5f * high, look::widen(jobText("%d:%02d", (int)shown, (int)(hour * 60) % 60)), kInk, UiFont::Figure);
        if (twelve) p.right(end, cy + 0.40f * high, hour < 12 ? "am" : "pm", kDim);
    });
    g.head("Wake me");
    g.change(0, "Alarm", m_alarm ? "on" : "off");
    g.change(1, "Hour", clockText((float)(m_alarmAt / 60)));
    g.change(2, "Minute", jobText("%02d", m_alarmAt % 60));
    g.head("Count");
    const double run = m_watchFrom >= 0 ? m_now - m_watchFrom + m_watchHeld : m_watchHeld;
    g.pair(3, m_watchFrom >= 0 ? "Stop the watch" : run > 0 ? "Start it again" : "Start a watch", jobText("%d:%02d.%d", (int)(run / 60), (int)run % 60, (int)(run * 10) % 10), kInk);
    if (run > 0 && m_watchFrom < 0) g.pair(4, "Back to nothing", "", kDim);
    g.change(5, "Timer", jobText("%d min", m_timerSet));
    g.pair(6, m_timerAt >= 0 ? "Leave the timer" : "Set it going", m_timerAt >= 0 ? jobClock((float)(m_timerAt - m_now)) : "", kGold);
    g.gap(0.5f);
    g.text("Seven clocks in this city are wound by hand. This is not one of them.", kFaint);
    (void)f;
    int turn = 0;
    const int hit = g.show(&turn);
    const int by = turn ? turn : 1;
    if (hit == 0) m_alarm = !m_alarm;
    if (hit == 1) { m_alarmAt = (m_alarmAt + 60 * by + 1440) % 1440; m_alarm = true; }
    if (hit == 2) { m_alarmAt = m_alarmAt / 60 * 60 + (m_alarmAt % 60 / 5 * 5 + 5 * by + 60) % 60; m_alarm = true; }
    if (hit == 3) { if (m_watchFrom >= 0) { m_watchHeld = run; m_watchFrom = -1; } else m_watchFrom = m_now; }
    if (hit == 4) m_watchHeld = 0;
    if (hit == 5) m_timerSet = std::min(std::max(m_timerSet + by, 1), 60);
    if (hit == 6) m_timerAt = m_timerAt >= 0 ? -1 : m_now + 60 * m_timerSet;
}

// ---- the album ----------------------------------------------------------------------------------------------
void PhoneApps::camera(PhonePage& g, const PhoneFeed& f) {
    const std::vector<PhotoSubject>& subjects = photoSubjects();
    if (m_depth == 1 && f.album && m_id < (int)f.album->shots.size()) {
        const PhotoShot& s = f.album->shots[(size_t)m_id];
        g.draw((g.w - g.p.u(16.0f)) * 9.0f / 16.0f / g.p.line + 0.5f, [&s](PagePen& p, float x, float y, float w, float, bool) { JobPen old(p.ui, p.w, p.h, p.q.trace); photoSketch(old, s, x + p.u(8.0f), y, w - p.u(16.0f), (w - p.u(16.0f)) * 9.0f / 16.0f); });
        g.text(s.title);
        g.text(jobText("Day %d, ", s.day) + clockText(s.hour) + jobText(". %d points", s.points), kDim);
        if (s.subject >= 0) g.text(subjects[(size_t)s.subject].title + jobText(", %d of 3 stars", s.stars), kGold);
        if (!s.file.empty()) g.text("Kept as " + s.file, kFaint);
        g.gap();
        if (m_id + 1 < (int)f.album->shots.size()) g.button(1, "The one before it", kGold);
        if (g.show() == 1) go(PhoneApp::Camera, 1, m_id + 1);
        return;
    }
    if (m_depth == 2) {
        g.head("Things worth a picture");
        for (size_t i = 0; i < subjects.size(); ++i) { const int n = f.album ? f.album->stars[i] : 0; g.two((int)i, subjects[i].title, subjects[i].hint, n ? jobText("%d of 3", n) : "", n == 3 ? kGood : kGold); }
        g.show();
        return;
    }
    g.button(1000, "Take a photograph");
    g.pair(1001, "Things worth a picture", jobText("%d of %d", f.album ? f.album->found() : 0, (int)subjects.size()), kGold);
    if (!f.album || f.album->shots.empty()) { g.gap(); g.text("No pictures yet. The pigeon by the terminal is said to be patient.", kDim); }
    else {
        g.head("The album");
        for (size_t i = 0; i < f.album->shots.size(); ++i) {
            const PhotoShot& s = f.album->shots[i];
            const std::string when = jobText("day %d", s.day);
            g.draw(3.4f, [&s, when](PagePen& p, float x, float y, float w, float h, bool) {
                const float high = h - p.u(5.0f), ph = high - p.u(16.0f), pw = ph * 16 / 9, left = x + p.u(16.0f), tx = left + pw + p.u(11.0f), end = x + w - p.u(14.0f), low = p.ui.lineHeight(UiFont::Caption), top = y + 0.5f * (high - 3 * low - p.u(4.0f));
                JobPen old(p.ui, p.w, p.h, p.q.trace);
                photoSketch(old, s, left, y + 0.5f * (high - ph), pw, ph);
                const std::vector<std::wstring> t = p.wrap(s.title, end - tx, 2, UiFont::Caption);
                for (size_t k = 0; k < t.size(); ++k) p.text(tx, top + low * (float)k, t[k], kInk, PagePen::kAll, UiFont::Caption);
                p.text(tx, top + 2 * low + p.u(4.0f), when, kDim, PagePen::kAll, UiFont::Caption); p.right(end, top + 2 * low + p.u(4.0f), std::to_string(s.points), kGold, UiFont::Caption);
            }, (int)i);
        }
    }
    const int hit = g.show();
    if (hit == 1000) { PhoneEvent e; e.what = PhoneEvent::OpenCamera; m_events.push_back(e); }
    else if (hit == 1001) go(PhoneApp::Camera, 2);
    else if (hit >= 0) go(PhoneApp::Camera, 1, hit);
}

// ---- settings ----------------------------------------------------------------------------------------------------
void PhoneApps::setup(PhonePage& g) {
    static const char* const papers[6] = { "River at night", "Brick", "Glasshouse", "Lamplight", "Slate", "Late show" };
    static const char* const loud[4] = { "silent", "quiet", "as it should be", "for the whole car" };
    g.change(0, "Picture", papers[settings.paper]);
    g.change(1, "Bell", loud[settings.volume]);
    g.change(2, "Slips of paper", settings.banners ? "shown" : "not shown");
    g.change(3, "Hours", settings.twelve ? "12, am and pm" : "24");
    g.change(4, "Degrees", settings.fahrenheit ? "Fahrenheit" : "Celsius");
    g.gap(1);
    g.text("Model 14. Two batteries, one opinion. If it is dropped from a height, look for it at a lower height.", kFaint);
    int turn = 0;
    const int hit = g.show(&turn), by = turn ? turn : 1;
    if (hit == 0) settings.paper = (settings.paper + by + 6) % 6;
    if (hit == 1) { settings.volume = (settings.volume + by + 4) % 4; PhoneEvent e; e.what = PhoneEvent::Buzz; e.id = settings.volume; m_events.push_back(e); }
    if (hit == 2) settings.banners = !settings.banners;
    if (hit == 3) settings.twelve = !settings.twelve;
    if (hit == 4) settings.fahrenheit = !settings.fahrenheit;
}

} // namespace pm
