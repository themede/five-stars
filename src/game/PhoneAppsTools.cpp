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
    g.draw(3.7f, [&f](JobPen& p, float x, float y, float w, float h, bool) {
        const float L = p.line, C = p.cell;
        p.fill(x, y, w, h - 0.3f * L, UiColor(.075f, .17f, .18f, 1));
        p.text(x + C, y + 0.25f * L, "First Avenue Savings", UiColor(.62f, .82f, .80f));
        p.text(x + C, y + 1.75f * L, "$", kInk);
        phoneDigits(p, x + 2.6f * C, y + 1.55f * L, 1.45f * L, std::to_string(std::min(f.cash, 999999999)), kInk);
    });
    g.pair(-1, "In today", jobMoney(in), kGood);
    g.pair(-1, "Out today", jobMoney(out), out ? kBad : kDim);
    if (f.money) {
        const PhoneMoney& m = *f.money;
        g.head("AT THE BRANCH");
        g.pair(-1, "Account", jobMoney(m.account), m.account < 0 ? kBad : kInk);
        if (m.savings) g.pair(-1, "Put by", jobMoney(m.savings), kInk);
        if (m.owed) g.pair(-1, "Owed", jobMoney(m.owed) + ", Fridays " + jobMoney(m.friday), kBad);
        g.pair(-1, "All told", jobMoney(m.worth), kGood);
        if (!m.tax.empty()) g.text(m.tax, kDim);
        if (!m.trade.empty()) g.text(m.trade, kDim);
        if (!m.firms.empty()) g.head("YOURS");
        for (size_t i = 0; i < m.firms.size(); ++i) g.two(-1, m.firms[i].name, m.firms[i].note, (m.firms[i].left > 0 ? "+" : "") + jobMoney(m.firms[i].left), m.firms[i].bad || m.firms[i].left < 0 ? kBad : kGood);
    }
    // The balance after each of the last entries.
    if (m_bank.size() > 2) g.draw(3.4f, [this](JobPen& p, float x, float y, float w, float h, bool) {
        const size_t n = std::min<size_t>(m_bank.size(), 24), from = m_bank.size() - n;
        int lo = m_bank[from].after, hi = lo;
        for (size_t i = from; i < m_bank.size(); ++i) { lo = std::min(lo, m_bank[i].after); hi = std::max(hi, m_bank[i].after); }
        const float hh = h - 0.5f * p.line, bw = (w - 2 * p.cell) / (float)n;
        for (size_t i = 0; i < n; ++i) {
            const Entry& e = m_bank[from + i];
            const float t = 0.12f + 0.88f * (float)((double)e.after - lo) / (float)std::max((double)hi - lo, 1.0);
            p.fill(x + p.cell + bw * (float)i, y + 0.2f * p.line + (hh - 0.2f * p.line) * (1 - t), bw * 0.8f, (hh - 0.2f * p.line) * t, e.money > 0 ? kGood : kBad);
        }
    });
    g.head("STATEMENT");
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
        g.text(q.name); g.text(q.line, kDim);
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
        g.head("ON THE WAY");
        for (const Order& o : m_orders) if (o.at >= 0) { g.two(-1, o.name, o.shop + ", " + jobMoney(o.price), jobClock((float)std::max(o.at - m_now, 0.0)), kGold); g.rows.back().share = 1 - (float)std::min(std::max((o.at - m_now) / 140, 0.0), 1.0); }
    }
    g.head("THEY WILL BRING IT");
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
        for (size_t i = m_notes.size(); i-- > 0;) g.two((int)i, m_notes[i].text.empty() ? "(empty)" : m_notes[i].text, m_notes[i].text.size() > 24 ? m_notes[i].text.substr(24) : std::string(), jobText("day %d", m_notes[i].day));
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
    JobPen& p = g.p;
    const DevUIInput& u = g.in.ui;
    const float L = p.line, C = p.cell;
    static const char* const keys[5] = { "1234567890", "abcdefghij", "klmnopqrst", "uvwxyz.,'?", "" };
    const char* const wide[3] = { "Space", "Erase", "Done" };
    const auto put = [&](char c) { if (c >= 32 && c < 127 && q.text.size() < kMostLetters && !(c == 32 && q.text.empty())) q.text += q.text.empty() || (q.text.size() > 1 && q.text[q.text.size() - 2] == '.') ? (char)(c >= 'a' && c <= 'z' ? c - 32 : c) : c; };
    for (char c : g.in.typed) put(c);
    if (g.in.erase && !q.text.empty()) q.text.pop_back();
    const std::vector<std::string> lines = p.wrap(q.text + "_", g.w - 2 * C, 7);
    p.fill(g.x, g.y, g.w, 8.4f * L, kCard);
    for (size_t i = 0; i < lines.size(); ++i) p.text(g.x + C, g.y + (0.3f + 1.13f * (float)i) * L, lines[i], kInk);
    p.right(g.x + g.w, g.y + 8.5f * L, jobText("%d left ", (int)(kMostLetters - q.text.size())), kFaint);
    const float ky = g.y + 9.8f * L, kh = std::fmin((g.h - 9.8f * L) / 5, 2.4f * L), kw = g.w / 10;
    m_keyY = (m_keyY + (int)u.navDown - (int)u.navUp + 5) % 5;
    const int across = m_keyY == 4 ? 3 : 10;
    if (u.navDown || u.navUp) m_keyX = m_keyY == 4 ? m_keyX * 3 / 10 : u.navUp && m_keyY == 3 && m_keyX < 3 ? m_keyX * 4 : m_keyX;
    m_keyX = (std::min(m_keyX, across - 1) + (int)u.navRight - (int)u.navLeft + across) % across;
    int press = u.navActivate ? m_keyY * 10 + m_keyX : -1;
    for (int r = 0; r < 5; ++r) {
        const int n = r == 4 ? 3 : 10;
        const float w = r == 4 ? g.w / 3 : kw;
        for (int i = 0; i < n; ++i) {
            const float x = g.x + w * (float)i, y = ky + kh * (float)r;
            if (jobInside(u, x, y, w, kh)) { if (g.moved || u.mouseClicked) { m_keyX = i; m_keyY = r; } if (u.mouseClicked) press = r * 10 + i; }
            const bool on = m_keyX == i && m_keyY == r;
            p.fill(x + 1, y + 1, w - 2, kh - 2, on ? kPick : kCard);
            p.middle(x + 0.5f * w, y + 0.5f * (kh - L), r == 4 ? std::string(wide[i]) : std::string(1, keys[r][i]), on ? kInk : kDim);
        }
    }
    if (press >= 40) { if (press == 40) put(' '); else if (press == 41) { if (!q.text.empty()) q.text.pop_back(); } else { q.day = m_day; if (q.text.empty()) m_notes.erase(m_notes.begin() + m_id); go(PhoneApp::Notes); } }
    else if (press >= 0) put(keys[press / 10][press % 10]);
}

// ---- the clock -----------------------------------------------------------------------------------------
void PhoneApps::clock(PhonePage& g, const PhoneFeed& f) {
    const float hour = m_hour;
    const bool twelve = settings.twelve;
    g.draw(6.4f, [hour, twelve](JobPen& p, float x, float y, float w, float h, bool) {
        const float L = p.line, r = 0.46f * h - 0.2f * L, cx = x + r + 2 * p.cell, cy = y + 0.48f * h;
        for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12, k = i % 3 ? 0.88f : 0.76f; p.stroke(cx + r * k * std::sin(a), cy - r * k * std::cos(a), cx + r * std::sin(a), cy - r * std::cos(a), i % 3 ? kFaint : kInk, i % 3 ? 1.0f : 2.0f); }
        const float a = TWO_PI * hour / 12, b = TWO_PI * hour;
        p.stroke(cx, cy, cx + 0.5f * r * std::sin(a), cy - 0.5f * r * std::cos(a), kInk, 3 * p.s); p.stroke(cx, cy, cx + 0.8f * r * std::sin(b), cy - 0.8f * r * std::cos(b), kGold, 2 * p.s);
        const float shown = twelve ? std::fmod(hour + 11, 12.0f) + 1 : hour;
        const std::string t = jobText("%d:%02d", (int)shown, (int)(hour * 60) % 60);
        const float high = 1.9f * L, wide = phoneDigits(p, 0, 0, high, t, kInk, true);
        phoneDigits(p, x + w - wide - 2 * p.cell, y + 0.5f * (h - high) - 0.3f * L, high, t, kInk);
        if (twelve) p.right(x + w - 2 * p.cell, y + 0.5f * (h + high), hour < 12 ? "am" : "pm", kDim);
    });
    g.head("WAKE ME");
    g.change(0, "Alarm", m_alarm ? "on" : "off");
    g.change(1, "Hour", clockText((float)(m_alarmAt / 60)));
    g.change(2, "Minute", jobText("%02d", m_alarmAt % 60));
    g.head("COUNT");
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
        g.draw(std::floor(g.w / g.p.line * 9.0f / 16.0f * 10) / 10 + 0.4f, [&s](JobPen& p, float x, float y, float w, float h, bool) { photoSketch(p, s, x, y, w - 4, h - 0.4f * p.line); });
        g.text(s.title);
        g.text(jobText("Day %d, ", s.day) + clockText(s.hour) + jobText(". %d points", s.points), kDim);
        if (s.subject >= 0) g.text(subjects[(size_t)s.subject].title + jobText(", %d of 3 stars", s.stars), kGold);
        if (!s.file.empty()) g.text("Kept as " + s.file, kFaint);
        g.gap();
        if (m_id + 1 < (int)f.album->shots.size()) g.button(1, "The one before it", kBlue);
        if (g.show() == 1) go(PhoneApp::Camera, 1, m_id + 1);
        return;
    }
    if (m_depth == 2) {
        g.head("THINGS WORTH A PICTURE");
        for (size_t i = 0; i < subjects.size(); ++i) { const int n = f.album ? f.album->stars[i] : 0; g.two((int)i, subjects[i].title, subjects[i].hint, n ? jobText("%d of 3", n) : "", n == 3 ? kGood : kGold); }
        g.show();
        return;
    }
    g.button(1000, "Take a picture");
    g.pair(1001, "Things worth a picture", jobText("%d of %d", f.album ? f.album->found() : 0, (int)subjects.size()), kGold);
    if (!f.album || f.album->shots.empty()) { g.gap(); g.text("No pictures yet. The pigeon by the terminal is said to be patient.", kDim); }
    else {
        g.head("THE ALBUM");
        for (size_t i = 0; i < f.album->shots.size(); ++i) {
            const PhotoShot& s = f.album->shots[i];
            const std::string when = jobText("day %d", s.day);
            g.draw(3.4f, [&s, when](JobPen& p, float x, float y, float w, float h, bool on) {
                const float L = p.line, C = p.cell, ph = h - 0.5f * L, pw = ph * 16 / 9;
                if (!on) p.fill(x, y, w, h - 0.12f * L, kCard);
                photoSketch(p, s, x + 0.5f * C, y + 0.2f * L, pw, ph);
                const float tx = x + pw + 1.8f * C;
                const std::vector<std::string> t = p.wrap(s.title, x + w - C - tx, 2);
                for (size_t k = 0; k < t.size(); ++k) p.text(tx, y + (0.2f + 1.05f * (float)k) * L, t[k], kInk);
                p.text(tx, y + 2.25f * L, when, kDim); p.right(x + w - C, y + 2.25f * L, std::to_string(s.points), kGold);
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
