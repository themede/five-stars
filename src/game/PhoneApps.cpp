// PhoneApps.cpp - the handset: what it notices, what it keeps, its frame and its home page.
// See PhoneApps.h. The apps are in PhoneAppsCity.cpp, PhoneAppsTools.cpp, PhoneAppsGames.cpp.
#include "PhoneAppsPen.h"
#include <cstdlib>
#include <cstring>
#include <sstream>

namespace pm {
using namespace phoneink;

const char* phoneAppName(PhoneApp a) {
    static const char* const n[kPhoneApps] = { "Home", "Messages", "Calls", "Map", "Cab", "Trains", "Weather", "News", "Bank", "Delivery", "Notes", "Clock", "Camera", "Pigeon Ledge", "Rounds", "Settings" };
    return n[(int)a];
}

int phoneFact(const PhoneFacts& f, const std::string& name) { const auto i = f.find(name); return i == f.end() ? 0 : i->second; }
bool phoneHolds(const PhoneFacts& f, const std::string& need) {
    std::istringstream all(need);
    std::string w, one;
    while (all >> w) {
        std::istringstream any(w);
        bool ok = false;
        while (std::getline(any, one, '|')) {
            const bool not_ = !one.empty() && one[0] == '!';
            const std::string bare = not_ ? one.substr(1) : one;
            const size_t c = bare.rfind(':');
            const int least = c == std::string::npos ? 1 : std::atoi(bare.c_str() + c + 1);
            ok = ok || (phoneFact(f, c == std::string::npos ? bare : bare.substr(0, c)) >= least) != not_;
        }
        if (!ok) return false;
    }
    return true;
}
int phoneLineOf(const std::string& key) {
    static const std::map<std::string, int> at = [] { std::map<std::string, int> m; for (size_t i = 0; i < phoneScript().size(); ++i) m[phoneScript()[i].key] = (int)i; return m; }();
    const auto i = at.find(key);
    return i == at.end() ? -1 : i->second;
}

PhoneApps::PhoneApps() : m_read(phonePeople().size(), 0) {}

std::vector<PhoneEvent> PhoneApps::take() { std::vector<PhoneEvent> e; e.swap(m_events); return e; }

std::string PhoneApps::clockText(float hour) const {
    if (!settings.twelve) return jobHour(hour);
    const int m = (int)(std::fmod(hour + 24.0f, 24.0f) * 60.0f + 0.5f) % 1440, h = m / 60;
    return jobText("%d:%02d %s", h % 12 ? h % 12 : 12, m % 60, h < 12 ? "am" : "pm");
}

// ---- noticing -------------------------------------------------------------------------------
void PhoneApps::buzz(PhoneApp a, const std::string& head, const std::string& body) {
    if (settings.banners && m_banners.size() < 6) m_banners.push_back({ head, body, 6.0f, a });
    PhoneEvent e; e.what = PhoneEvent::Buzz; e.id = settings.volume; e.name = head;
    m_events.push_back(e);
}
void PhoneApps::report(const std::string& head, const std::string& body) {
    m_news.push_back({ head, body, m_day, m_hour });
    if (m_news.size() > 40) { m_news.erase(m_news.begin()); m_seenNews = std::max(m_seenNews - 1, 0); }
}
void PhoneApps::book(int money, int after, const std::string& why) {
    // Small change of one kind within the hour goes on one line.
    if (!m_bank.empty() && m_bank.back().why == why && m_bank.back().day == m_day && (int)m_bank.back().hour == (int)m_hour && (m_bank.back().money < 0) == (money < 0)) { m_bank.back().money += money; m_bank.back().after = after; return; }
    m_bank.push_back({ money, after, m_day, m_hour, why });
    if (m_bank.size() > 60) m_bank.erase(m_bank.begin());
}

void PhoneApps::notice(const PhoneFeed& f) {
    PhoneFacts now = f.facts;
    now["day"] = f.day;
    now["stars"] = f.stars;
    now["cash"] = f.cash;
    now["photo.stars"] = f.photoStars; now["photo.found"] = f.photoFound;
    for (const Said& s : m_said) { const std::string k = std::string("said.") + phoneScript()[(size_t)s.line].key; now[k] = 1; if (s.answer >= 0) now[k + "." + std::to_string(s.answer)] = 1; }
    for (const Call& c : m_calls) if (c.how < 2) ++now["called." + c.who];
    const std::vector<PhoneLine>& script = phoneScript();
    std::vector<char> gone(script.size(), 0);
    for (const Said& s : m_said) gone[(size_t)s.line] = 1;
    for (const Pending& q : m_pending) gone[(size_t)q.line] = 1;
    if (!m_known) {
        // The first look at a life that may be half lived: what people would have written long
        // ago was written long ago. Only the last word of each is still to come.
        m_known = true; m_was = now; m_cash = f.cash;
        std::vector<int> last(phonePeople().size(), -1);
        for (bool more = true; more;) {                     // one letter leads to the next
            more = false;
            for (size_t i = 0; i < script.size(); ++i) {
                if (gone[i] || !phoneHolds(now, script[i].need)) continue;
                const int before = last[(size_t)script[i].who];
                if (before >= 0) { Said s; s.line = before; s.at = m_now; s.day = m_day; s.hour = m_hour; m_said.push_back(s); ++m_read[(size_t)script[i].who]; }
                last[(size_t)script[i].who] = (int)i;
                gone[i] = 1; more = true;
                now[std::string("said.") + script[i].key] = 1;
            }
        }
        double at = m_now + 20;
        for (int i : last) if (i >= 0) { m_pending.push_back({ i, at }); at += 40; }
        return;
    }
    for (const auto& q : now) {
        const int was = phoneFact(m_was, q.first);
        if (q.second <= was) continue;
        m_recent.push_back({ q.first, m_now });
        for (const PhoneReport& r : phoneReports()) {       // "cab.done:5" is told once, when it gets there
            const std::string at = r.fact;
            const size_t c = at.find(':');
            const int least = c == std::string::npos ? 0 : std::atoi(at.c_str() + c + 1);
            if (q.first == at.substr(0, c) && (!least || (was < least && q.second >= least))) report(r.head, jobText(r.body, q.second));
        }
    }
    m_recent.erase(std::remove_if(m_recent.begin(), m_recent.end(), [&](const std::pair<std::string, double>& r) { return m_now - r.second > 4; }), m_recent.end());
    const auto reason = [&](bool income) {
        std::string why;
        for (const auto& r : m_recent) if (const char* t = phoneReason(r.first, income)) why = t;
        for (const Order& o : m_orders) if (o.at < 0 && !income) why = o.shop;
        return why;
    };
    if (m_vague >= 0 && !m_bank.empty()) {                  // the deed may be counted a moment after the money
        const std::string why = reason(m_bank.back().money > 0);
        if (!why.empty()) m_bank.back().why = why;
        if (!why.empty() || m_now - m_vague > 3) m_vague = -1;
    }
    if (f.cash != m_cash) {
        const bool income = f.cash > m_cash;
        const std::string why = reason(income);
        book(f.cash - m_cash, f.cash, !why.empty() ? why : income ? "Paid in, cash" : "Drawn, cash");
        if (why.empty()) m_vague = m_now;
        m_cash = f.cash;
    }
    m_orders.erase(std::remove_if(m_orders.begin(), m_orders.end(), [&](const Order& o) { return o.at < 0 && m_now > -o.at + 5; }), m_orders.end());
    m_was = now;
    double at = m_now;
    for (const Pending& q : m_pending) at = std::max(at, q.at);
    for (size_t i = 0; i < script.size(); ++i)
        if (!gone[i] && m_pending.size() < 12 && phoneHolds(now, script[i].need)) {
            at = std::max(m_now + script[i].after, m_pending.empty() ? 0.0 : at + 25);
            m_pending.push_back({ (int)i, at });
        }
}

void PhoneApps::deliver(const PhoneFeed& f) {
    for (Order& o : m_orders) {
        if (o.at < 0 || m_now < o.at) continue;
        if (f.cash >= o.price) {
            PhoneEvent e; e.what = PhoneEvent::Deliver; e.id = o.id; e.money = o.price; e.name = o.name; e.shop = o.shop;
            m_events.push_back(e);
            buzz(PhoneApp::Shop, "At your feet: " + o.name, "Paid at the door, " + jobMoney(o.price) + ".");
            o.at = -std::max(m_now, 1.0);                   // paid; the bank may ask why in a moment
        } else { buzz(PhoneApp::Shop, "Sent back: " + o.name, "You could not pay for it. He was polite about it."); o.at = -1; }
    }
}

void PhoneApps::update(const PhoneFeed& f) {
    if (!std::isfinite(f.clock)) return;
    if (std::fabs(f.clock - m_now) > 86400.0) { for (Pending& q : m_pending) q.at = f.clock + 30; for (Order& o : m_orders) if (o.at >= 0) o.at = f.clock + 60; m_look = -1; m_timerAt = m_watchFrom = -1; }
    const int was = (int)(m_hour * 60.0f);
    m_now = f.clock; m_day = f.day; m_hour = std::isfinite(f.hour) ? clampf(f.hour, 0, 23.999f) : 12.0f;
    if (m_look < 0 || m_now - m_look >= 1.0 || m_now < m_look) { m_look = m_now; notice(f); }
    if (!f.away) deliver(f);
    for (size_t i = 0; i < m_pending.size() && !f.away; ++i) {
        if (m_now < m_pending[i].at) continue;
        const PhoneLine& l = phoneScript()[(size_t)m_pending[i].line];
        Said s; s.line = m_pending[i].line; s.at = m_now; s.day = m_day; s.hour = m_hour;
        m_said.push_back(s);
        m_pending.erase(m_pending.begin() + (std::ptrdiff_t)i);
        if (m_open && m_app == PhoneApp::Messages && m_depth == 1 && m_id == l.who) m_toEnd = true;
        else buzz(PhoneApp::Messages, phonePeople()[(size_t)l.who].name, l.text);
        break;                                              // one at a time
    }
    // The alarm, at the minute and once; also when the clock was put on past it by an hour or less.
    const int minute = (int)(m_hour * 60.0f), passed = ((minute - was) % 1440 + 1440) % 1440, to = ((m_alarmAt - was) % 1440 + 1440) % 1440;
    if (m_alarm && passed > 0 && passed <= 60 && to > 0 && to <= passed) { PhoneEvent e; e.what = PhoneEvent::Alarm; e.id = settings.volume; m_events.push_back(e); buzz(PhoneApp::Clock, "It is " + clockText((float)m_alarmAt / 60.0f), "You asked to be told."); }
    if (m_timerAt >= 0 && m_now >= m_timerAt) { m_timerAt = -1; PhoneEvent e; e.what = PhoneEvent::Alarm; e.id = settings.volume; m_events.push_back(e); buzz(PhoneApp::Clock, "Time is up", "Whatever it was, it is done."); }

    if (f.line) {
        Phone& line = *f.line;
        // Whoever one has got to know is in the book.
        for (const PhonePerson& q : phonePeople()) {
            if (!q.need || line.contactCount() >= Phone::kMaxContacts || !phoneHolds(f.facts, q.need)) continue;
            bool there = false;
            for (int i = 0; i < line.contactCount(); ++i) there = there || !std::strcmp(line.contact(i).name, q.name);
            if (!there) { PhoneContact c; c.name = q.name; c.talkFor = 7.0f; c.maxStars = 4; line.addContact(c); }
        }
        const PhonePhase ph = line.phase();
        const auto log = [&](int how) {
            if (m_other < 0 || m_other >= line.contactCount()) return;
            m_calls.push_back({ line.contact(m_other).name, m_day, m_hour, how });
            if (m_calls.size() > 30) m_calls.erase(m_calls.begin());
        };
        if (ph != m_phase) {
            if (ph == PhonePhase::Ringing || ph == PhonePhase::Dialing) m_other = line.other();
            if (ph == PhonePhase::Ringing) { PhoneEvent e; e.what = PhoneEvent::Ring; e.id = settings.volume; m_events.push_back(e); }
            if (ph == PhonePhase::Dialing) log(0);
            if (m_phase == PhonePhase::Ringing) { if (ph == PhonePhase::Call) log(1); else { log(2); if (line.lastHang() == PhoneHang::Missed && m_other >= 0 && m_other < line.contactCount()) buzz(PhoneApp::Calls, "Missed call", line.contact(m_other).name); } }
            const bool busy = ph == PhonePhase::Ringing || ph == PhonePhase::Dialing || ph == PhonePhase::Call;
            if (m_open && busy) { if (m_app != PhoneApp::Calls || m_depth != 1) go(PhoneApp::Calls, 1); }
            else if (m_open && m_app == PhoneApp::Calls && m_depth == 1) go(PhoneApp::Calls);
            if (m_open && ph == PhonePhase::Closed) line.open();
            m_phase = ph;
        }
    }
    for (Banner& b : m_banners) { b.left -= f.away ? 0 : f.dt; break; }
    if (!m_banners.empty() && m_banners.front().left <= 0) m_banners.erase(m_banners.begin());
}

int PhoneApps::unreadOf(int who) const {
    int n = -m_read[(size_t)who];
    for (const Said& s : m_said) n += phoneScript()[(size_t)s.line].who == who;
    return std::max(n, 0);
}
int PhoneApps::unread() const { int n = 0; for (int i = 0; i < (int)m_read.size(); ++i) n += unreadOf(i); return n; }

// ---- in the hand --------------------------------------------------------------------------------
void PhoneApps::go(PhoneApp a, int depth, int id) { m_app = a; m_depth = depth; m_id = id; m_pick = m_scroll = 0; m_toEnd = false; m_keyX = m_keyY = 0; }
void PhoneApps::open(PhoneApp a) {
    m_open = true; m_rise = 0;
    const bool busy = m_phase == PhonePhase::Ringing || m_phase == PhonePhase::Dialing || m_phase == PhonePhase::Call;
    busy ? go(PhoneApp::Calls, 1) : go(a);
    if (a != PhoneApp::Home) m_homePick = (int)a - 1;
}
void PhoneApps::close() { m_open = false; m_ledge.on = false; }
bool PhoneApps::back() {
    if (m_app == PhoneApp::Home) return false;
    if (m_depth > 0) { const int id = m_id; const PhoneApp a = m_app; go(a, a == PhoneApp::Shop || a == PhoneApp::Notes ? m_depth - 1 : 0, id); }
    else go(PhoneApp::Home);
    return true;
}

void PhoneApps::frame(DevUI& ui, const PhoneFeed& f, const PhoneInput& in, float w, float h, float dt) {
    if (!m_open) return;
    dt = clampf(dt, 0, 0.1f);
    if (f.line && f.line->phase() == PhonePhase::Closed) f.line->open();
    m_rise = std::fmin(m_rise + 5.0f * dt, 1.0f);
    if (in.back && !back()) { if (f.line) f.line->close(); close(); return; }
    JobPen p(ui, w, h, trace);
    const float L = p.line, C = p.cell, bezel = 1.0f * C;
    const float bw = 38.0f * C, bh = std::fmin(0.95f * h, 36.0f * L), bx = w - bw - 2.0f * C;
    const float ease = 1 - m_rise, by = 0.5f * (h - bh) + ease * ease * 0.6f * h;
    // The thing itself: a dark case with its corners taken off, a rim that catches the light.
    const UiColor body(0.018f, 0.020f, 0.026f, 1), rim(0.33f, 0.36f, 0.42f, 1);
    const float cut = 0.8f * C;
    p.fill(bx + cut, by - 0.5f * C, bw - 2 * cut, bh + C, body);
    p.fill(bx, by + 0.3f * C, bw, bh - 0.6f * C, body);
    p.fill(bx + bw, by + 6 * L, 0.3f * C, 2.4f * L, rim);
    p.stroke(bx + cut, by - 0.5f * C, bx + bw - cut, by - 0.5f * C, rim, 1); p.stroke(bx, by + 0.4f * C, bx, by + bh - 0.4f * C, rim, 1); p.stroke(bx + bw, by + 0.4f * C, bx + bw, by + bh - 0.4f * C, rim, 1);
    const float sx = bx + bezel, sw = bw - 2 * bezel, sy = by + 0.5f * C, sh = bh - C;
    static const UiColor paper[6] = { { .055f, .080f, .125f, 1 }, { .10f, .055f, .085f, 1 }, { .045f, .095f, .085f, 1 }, { .115f, .080f, .045f, 1 }, { .075f, .075f, .085f, 1 }, { .085f, .060f, .125f, 1 } };
    if (m_app == PhoneApp::Home) {
        const UiColor c = paper[std::min(std::max(settings.paper, 0), 5)];
        for (int i = 0; i < 12; ++i) { const float k = 1.0f + 0.09f * (float)i; p.fill(sx, sy + sh * (float)i / 12, sw, sh / 12 + 0.6f, UiColor(c.r * k, c.g * k, c.b * k, 1)); }
        for (int i = 0; i < 9; ++i) {                       // the city, from across the water
            const float tw = sw / 9, th = sh * (0.05f + 0.13f * (float)((i * 7 + settings.paper * 3) % 5) / 4.0f);
            p.fill(sx + tw * (float)i, sy + sh - th, tw + 0.5f, th, UiColor(c.r * 0.7f, c.g * 0.7f, c.b * 0.7f, 1));
        }
    } else p.fill(sx, sy, sw, sh, kPage);
    // The strip on top: the hour, the line, the charge.
    p.text(sx + C, sy + 0.2f * L, clockText(m_hour), kInk);
    p.right(sx + sw - 8.0f * C, sy + 0.2f * L, jobText("day %d", m_day), kDim);
    const bool under = f.pos.y < -2.0f;
    for (int i = 0; i < 4; ++i) p.fill(sx + sw - (6.6f - 0.75f * (float)i) * C, sy + (0.95f - 0.17f * (float)i) * L, 0.45f * C, (0.17f + 0.17f * (float)i) * L, f.line && i < (under ? 1 : 4) ? kInk : kFaint);
    p.edge(sx + sw - 3.1f * C, sy + 0.42f * L, 2.0f * C, 0.62f * L, kDim); p.fill(sx + sw - 1.05f * C, sy + 0.6f * L, 0.25f * C, 0.26f * L, kDim);
    const float charge = 0.35f + 0.6f * std::fabs(m_hour - 19.0f) / 19.0f;      // nobody ever remembers to charge it
    p.fill(sx + sw - 2.9f * C, sy + 0.52f * L, 1.6f * C * std::fmin(charge, 1.0f), 0.42f * L, kGood);

    PhonePage page(*this, p, in);
    page.moved = std::fabs(in.ui.mouseX - m_mx) + std::fabs(in.ui.mouseY - m_my) > 0.5f;
    m_mx = in.ui.mouseX; m_my = in.ui.mouseY;
    const float foot = 1.7f * L, fy = sy + sh - foot;
    page.x = sx; page.w = sw;
    page.y = sy + 1.5f * L;
    if (m_app != PhoneApp::Home) {
        p.text(sx + C, page.y + 0.2f * L, phoneAppName(m_app), kGold);
        p.fill(sx, page.y + 1.45f * L, sw, 1, kLine);
        page.y += 1.7f * L;
    }
    page.h = fy - page.y - 0.2f * L;
    const PhoneApp was = m_app; const int depth = m_depth, id = m_id;
    const auto key = [&](float kx, float kw, const char* t) {
        const bool over = jobInside(in.ui, kx, fy, kw, foot);
        p.fill(kx, fy, kw, foot, over ? kPick : UiColor(0.06f, 0.07f, 0.09f, 1));
        p.middle(kx + 0.5f * kw, fy + 0.35f * L, t, over ? kInk : kDim);
        return over && in.ui.mouseClicked;
    };
    const bool goBack = key(sx, 0.5f * sw, m_app == PhoneApp::Home ? "Put away" : "Back"), goHome = key(sx + 0.5f * sw, 0.5f * sw, "Home");
    switch (m_app) {
    case PhoneApp::Messages: messages(page, f); break;
    case PhoneApp::Calls:    calls(page, f); break;
    case PhoneApp::Map:      map(page, f); break;
    case PhoneApp::Cab:      cab(page, f); break;
    case PhoneApp::Trains:   trains(page, f); break;
    case PhoneApp::Weather:  weather(page, f); break;
    case PhoneApp::News:     news(page, f); break;
    case PhoneApp::Bank:     bank(page, f); break;
    case PhoneApp::Shop:     shop(page, f); break;
    case PhoneApp::Notes:    notes(page, f); break;
    case PhoneApp::Clock:    clock(page, f); break;
    case PhoneApp::Camera:   camera(page, f); break;
    case PhoneApp::Ledge:    ledge(page, dt); break;
    case PhoneApp::Rounds:   rounds(page); break;
    case PhoneApp::Settings: setup(page); break;
    default:                 home(page, f); break;
    }
    if (m_app == was && m_depth == depth && m_id == id) {
        if (goBack && !back()) { if (f.line) f.line->close(); close(); }
        else if (goHome) go(PhoneApp::Home);
    }
}

void PhoneApps::home(PhonePage& g, const PhoneFeed& f) {
    JobPen& p = g.p;
    const DevUIInput& u = g.in.ui;
    constexpr int kAcross = 3, kApps = kPhoneApps - 1, kDown = (kApps + kAcross - 1) / kAcross;
    const float L = p.line, C = p.cell;
    float y = g.y, room = g.h;
    if (room > (float)kDown * 3.9f * L + 3.6f * L) {        // a large clock when there is room for one
        const std::string t = jobHour(m_hour);
        const float high = 2.1f * L, wide = phoneDigits(p, 0, 0, high, t, kInk, true);
        phoneDigits(p, g.x + 0.5f * (g.w - wide), y + 0.5f * L, high, t, kInk);
        phoneSky(p, f.sky, m_hour < 6 || m_hour > 20, g.x + 3.5f * C, y + 1.5f * L, 0.9f * L);
        p.right(g.x + g.w - C, y + 1.1f * L, jobText("%d", settings.fahrenheit ? (int)std::lround(f.degrees * 1.8f + 32) : (int)std::lround(f.degrees)) + (settings.fahrenheit ? " F" : " C"), kDim);
        y += 3.3f * L; room -= 3.3f * L;
    }
    const float th = std::fmin(room / (float)kDown, 5.4f * L), tw = g.w / (float)kAcross, icon = std::fmin(th - 1.45f * L, 0.62f * tw);
    int press = -1;
    m_homePick += (int)u.navRight - (int)u.navLeft + kAcross * ((int)u.navDown - (int)u.navUp);
    m_homePick = ((m_homePick % kApps) + kApps) % kApps;
    for (int i = 0; i < kApps; ++i) {
        const float x = g.x + tw * (float)(i % kAcross), yy = y + th * (float)(i / kAcross);
        const bool over = jobInside(u, x, yy, tw, th);
        if (over && (g.moved || u.mouseClicked)) m_homePick = i;
        if (over && u.mouseClicked) press = i;
        const PhoneApp a = (PhoneApp)(i + 1);
        if (i == m_homePick) { p.fill(x + 0.3f * C, yy, tw - 0.6f * C, th - 0.1f * L, UiColor(0.35f, 0.50f, 0.75f, 0.35f)); }
        const float ix = x + 0.5f * (tw - icon), iy = yy + 0.15f * L;
        phoneIcon(p, a, ix, iy, icon);
        p.middle(x + 0.5f * tw, iy + icon + 0.1f * L, p.fit(phoneAppName(a), tw), i == m_homePick ? kInk : kDim);
        const int n = a == PhoneApp::Messages ? unread() : a == PhoneApp::News ? std::max((int)m_news.size() - m_seenNews, 0) : 0;
        if (n) { const std::string t = n > 9 ? "9+" : std::to_string(n); const float nw = p.width(t) + 0.8f * C; p.fill(ix + icon - 0.4f * nw, iy, nw, 1.05f * L, UiColor(.80f, .18f, .16f, 1)); p.text(ix + icon - 0.4f * nw + 0.4f * C, iy, t, kInk); }
    }
    if (u.navActivate) press = m_homePick;
    if (press >= 0) { if ((PhoneApp)(press + 1) == PhoneApp::News) m_seenNews = (int)m_news.size(); go((PhoneApp)(press + 1)); }
}

void PhoneApps::banner(DevUI& ui, float x, float y, float w) const {
    if (m_banners.empty()) return;
    const Banner& b = m_banners.front();
    JobPen p(ui, x + w, y + 4 * ui.lineHeight(), trace);
    const float L = p.line, C = p.cell, a = saturate(std::fmin(b.left, 6.0f - b.left) * 5.0f);
    const std::vector<std::string> body = p.wrap(b.body, w - 5.5f * C, 2);
    const float h = (1.5f + 1.15f * (float)body.size()) * L;
    p.fill(x, y, w, h, UiColor(0.035f, 0.045f, 0.060f, 0.9f * a));
    phoneIcon(p, b.app, x + 0.7f * C, y + 0.3f * L, 1.6f * L);
    const float tx = x + 0.7f * C + 1.6f * L + C;
    p.text(tx, y + 0.2f * L, b.head, UiColor(kGold.r, kGold.g, kGold.b, a), x + w - tx - C);
    for (size_t i = 0; i < body.size(); ++i) p.text(tx, y + (1.35f + 1.15f * (float)i) * L, body[i], UiColor(kInk.r, kInk.g, kInk.b, a), x + w - tx - 0.5f * C);
}

// ---- kept -----------------------------------------------------------------------------------------
namespace {
std::string clean(const std::string& t, size_t most) { std::string s; for (char c : t) if (c >= 32 && c < 127 && s.size() < most) s += c; return s; }
bool num(std::istream& in, double lo, double hi, double& out) {
    std::string w;
    if (!(in >> w)) return false;
    char* end = nullptr;
    const double v = std::strtod(w.c_str(), &end);
    if (end == w.c_str() || *end || !std::isfinite(v)) return false;
    out = std::min(std::max(v, lo), hi);
    return true;
}
bool num(std::istream& in, int lo, int hi, int& out) { double v; if (!num(in, (double)lo, (double)hi, v)) return false; out = (int)v; return true; }
bool num(std::istream& in, float lo, float hi, float& out) { double v; if (!num(in, (double)lo, (double)hi, v)) return false; out = (float)v; return true; }
std::string rest(std::istream& in, size_t most) { std::string s; std::getline(in, s); s = clean(s, 1000); const size_t a = s.find_first_not_of(' '); s = a == std::string::npos ? "" : s.substr(a, most); while (!s.empty() && s.back() == ' ') s.pop_back(); return s; }
constexpr int kMuch = 1000000000;
}

std::string PhoneApps::save() const {
    std::string s = jobText("person-handset %d\n", kVersion);
    s += jobText("set %d %d %d %d %d\n", settings.paper, settings.volume, (int)settings.banners, (int)settings.twelve, (int)settings.fahrenheit);
    s += jobText("alarm %d %d\nbest %d %d\nnews-read %d\n", (int)m_alarm, m_alarmAt, m_ledgeBest, m_roundsBest, m_seenNews);
    for (const Said& q : m_said) s += jobText("said %s %d %d %.3f\n", phoneScript()[(size_t)q.line].key, q.answer, q.day, (double)q.hour);
    for (const Pending& q : m_pending) s += jobText("due %s %.0f\n", phoneScript()[(size_t)q.line].key, std::max(q.at - m_now, 0.0));
    for (size_t i = 0; i < m_read.size(); ++i) if (m_read[i]) s += jobText("read %d ", m_read[i]) + phonePeople()[i].name + "\n";
    for (const Entry& q : m_bank) s += jobText("bank %d %d %d %.3f ", q.money, q.after, q.day, (double)q.hour) + q.why + "\n";
    for (const Story& q : m_news) s += jobText("news %d %.3f ", q.day, (double)q.hour) + q.head + "\nbody " + q.body + "\n";
    for (const Call& q : m_calls) s += jobText("call %d %d %.3f ", q.how, q.day, (double)q.hour) + q.who + "\n";
    for (const Order& q : m_orders) if (q.at >= 0) s += jobText("order %d %d %.0f ", q.id, q.price, std::max(q.at - m_now, 0.0)) + q.name + "\nfrom " + q.shop + "\n";
    for (const PhoneNote& q : m_notes) if (!q.text.empty()) s += jobText("note %d ", q.day) + q.text + "\n";
    return s + "end\n";
}

bool PhoneApps::load(const std::string& text, std::string& error) {
    error.clear();
    std::istringstream in(text);
    std::string line, word, key;
    PhoneApps a;
    a.m_now = m_now;
    bool head = false, body = false, from = false;
    int lines = 0, n = 0;
    while (std::getline(in, line) && ++lines < 3000) {
        std::istringstream l(line.substr(0, 1000));
        if (!(l >> word)) continue;
        if (!head) {
            if (word != "person-handset" || !num(l, 0, kMuch, n) || n < 1) { error = "not a handset"; return false; }
            if (n > kVersion) { error = "the handset is from a newer game"; return false; }
            head = true;
            continue;
        }
        if (word == "end") break;
        const bool was = body, order = from;
        body = from = false;
        if (word == "set") {
            int v[5];
            if (num(l, 0, 5, v[0]) && num(l, 0, 3, v[1]) && num(l, 0, 1, v[2]) && num(l, 0, 1, v[3]) && num(l, 0, 1, v[4])) { a.settings.paper = v[0]; a.settings.volume = v[1]; a.settings.banners = v[2]; a.settings.twelve = v[3]; a.settings.fahrenheit = v[4]; }
        } else if (word == "alarm") { int on, at; if (num(l, 0, 1, on) && num(l, 0, 1439, at)) { a.m_alarm = on; a.m_alarmAt = at; } }
        else if (word == "best") { int x, y; if (num(l, 0, 1000000, x) && num(l, 0, 1000000, y)) { a.m_ledgeBest = x; a.m_roundsBest = y; } }
        else if (word == "news-read") { if (num(l, 0, 1000, n)) a.m_seenNews = n; }
        else if (word == "said" && l >> key) {
            Said s; s.line = phoneLineOf(key);
            bool twice = false;
            for (const Said& q : a.m_said) twice = twice || q.line == s.line;
            if (s.line >= 0 && !twice && num(l, -1, 9, s.answer) && num(l, 1, 1000000, s.day) && num(l, 0.0f, 24.0f, s.hour)) {
                if (s.answer >= (int)phoneScript()[(size_t)s.line].answers.size()) s.answer = -1;
                a.m_said.push_back(s);
            }
        } else if (word == "due" && l >> key) {
            Pending q; q.line = phoneLineOf(key);
            double in_;
            bool twice = a.m_pending.size() >= 20;
            for (const Said& s : a.m_said) twice = twice || s.line == q.line;
            for (const Pending& s : a.m_pending) twice = twice || s.line == q.line;
            if (q.line >= 0 && !twice && num(l, 0.0, 3600.0, in_)) { q.at = m_now + in_; a.m_pending.push_back(q); }
        } else if (word == "read" && num(l, 0, 1000, n)) { key = rest(l, 60); for (size_t i = 0; i < a.m_read.size(); ++i) if (key == phonePeople()[i].name) a.m_read[i] = n; }
        else if (word == "bank") { Entry e; if (a.m_bank.size() < 60 && num(l, -kMuch, kMuch, e.money) && num(l, -kMuch, kMuch, e.after) && num(l, 1, 1000000, e.day) && num(l, 0.0f, 24.0f, e.hour)) { e.why = rest(l, 60); a.m_bank.push_back(e); } }
        else if (word == "news") { Story e; if (a.m_news.size() < 40 && num(l, 1, 1000000, e.day) && num(l, 0.0f, 24.0f, e.hour)) { e.head = rest(l, 90); a.m_news.push_back(e); body = true; } }
        else if (word == "body" && was) a.m_news.back().body = rest(l, 500);
        else if (word == "call") { Call c; if (a.m_calls.size() < 30 && num(l, 0, 3, c.how) && num(l, 1, 1000000, c.day) && num(l, 0.0f, 24.0f, c.hour)) { c.who = rest(l, 40); a.m_calls.push_back(c); } }
        else if (word == "order") { Order o; double in_; if (a.m_orders.size() < 3 && num(l, 0, 100000, o.id) && num(l, 0, 100000, o.price) && num(l, 0.0, 600.0, in_)) { o.at = m_now + in_; o.name = rest(l, 60); a.m_orders.push_back(o); from = true; } }
        else if (word == "from" && order) a.m_orders.back().shop = rest(l, 60);
        else if (word == "note") { PhoneNote q; if (a.m_notes.size() < 12 && num(l, 1, 1000000, q.day)) { q.text = rest(l, 160); if (!q.text.empty()) a.m_notes.push_back(q); } }
    }
    if (!head) { error = "not a handset"; return false; }
    for (size_t i = 0; i < a.m_read.size(); ++i) { int have = 0; for (const Said& s : a.m_said) have += phoneScript()[(size_t)s.line].who == (int)i; a.m_read[i] = std::min(a.m_read[i], have); }
    a.m_seenNews = std::min(a.m_seenNews, (int)a.m_news.size());
    a.trace = trace; a.m_day = m_day; a.m_hour = m_hour; a.m_phase = m_phase; a.m_other = m_other;
    *this = a;
    return true;
}

} // namespace pm
