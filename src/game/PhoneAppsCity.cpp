// PhoneAppsCity.cpp - the apps that look outwards: letters, calls, the map, the cab, the
// trains, the weather and the paper. See PhoneApps.h.
#include "PhoneAppsPen.h"
#include "../world/NyElevated.h"
#include "../world/NySubway.h"

namespace pm {
using namespace phoneink;
namespace {
const char* const kWay[8] = { "north", "north-east", "east", "south-east", "south", "south-west", "west", "north-west" };
const char* wayTo(const Vec3& d) { return kWay[((int)std::lround(std::atan2(d.x, d.z) / (PI / 4)) + 8) % 8]; }
std::string inMinutes(float s) { return s < 20 ? "now" : s < 90 ? jobText("%d s", (int)(s / 10) * 10) : jobText("%d min", (int)(s / 60 + 0.5f)); }
int roundTo(float v, int step) { return step * (int)std::lround(v / (float)step); }
// Upper case names as they are on the wall, in letters for reading.
std::string spoken(const std::string& t) { std::string s = t; bool first = true; for (char& c : s) { if (!first && c >= 'A' && c <= 'Z') c = (char)(c + 32); first = c == ' '; } return s; }
}

// ---- letters -----------------------------------------------------------------------------
void PhoneApps::messages(PhonePage& g, const PhoneFeed& f) {
    const std::vector<PhoneLine>& script = phoneScript();
    const std::vector<PhonePerson>& people = phonePeople();
    if (m_depth == 0) {
        std::vector<int> order;                             // who wrote last comes first
        for (size_t i = m_said.size(); i-- > 0;) { const int w = script[(size_t)m_said[i].line].who; if (std::find(order.begin(), order.end(), w) == order.end()) order.push_back(w); }
        if (order.empty()) { g.gap(3); g.text("Nobody has written yet. It is early.", kDim); }
        for (int who : order) {
            const Said* last = nullptr;
            for (const Said& s : m_said) if (script[(size_t)s.line].who == who) last = &s;
            const PhoneLine& l = script[(size_t)last->line];
            const std::string says = last->answer >= 0 ? (l.answers[(size_t)last->answer].reply.empty() ? "You: " + l.answers[(size_t)last->answer].say : l.answers[(size_t)last->answer].reply) : l.text;
            const int fresh = unreadOf(who);
            const std::string when = last->day == m_day ? clockText(last->hour) : jobText("day %d", last->day);
            g.draw(3.0f, [who, fresh, says, when, &people](JobPen& p, float x, float y, float w, float h, bool on) {
                const float L = p.line, C = p.cell, face = h - 0.5f * L;
                if (!on) p.fill(x, y, w, h - 0.12f * L, kCard);
                phoneFace(p, who, x + 0.6f * C, y + 0.2f * L, face);
                const float tx = x + face + 1.6f * C, room = x + w - C - tx;
                p.right(x + w - C, y + 0.3f * L, when, fresh ? kGold : kDim);
                p.text(tx, y + 0.3f * L, people[(size_t)who].name, kInk, room - p.width(when) - C);
                p.text(tx, y + 1.5f * L, says, fresh ? kInk : kDim, room);
            }, who);
        }
        const int hit = g.show();
        if (hit >= 0) { go(PhoneApp::Messages, 1, hit); m_toEnd = true; }
        return;
    }
    (void)f;
    const PhonePerson& q = people[(size_t)m_id];
    const int who = m_id;
    g.draw(2.9f, [who, &q](JobPen& p, float x, float y, float, float h, bool) {
        phoneFace(p, who, x + p.cell, y, h - 0.4f * p.line);
        p.text(x + h + 2 * p.cell, y + 0.1f * p.line, q.name, kInk); p.text(x + h + 2 * p.cell, y + 1.3f * p.line, q.trade, kDim, 24 * p.cell);
    });
    Said* open_ = nullptr;
    int day = 0, count = 0;
    for (Said& s : m_said) {
        const PhoneLine& l = script[(size_t)s.line];
        if (l.who != who) continue;
        ++count;
        if (s.day != day) { day = s.day; const std::string t = jobText("day %d, ", day) + clockText(s.hour); g.draw(1.5f, [t](JobPen& p, float x, float y, float w, float, bool) { p.middle(x + 0.5f * w, y + 0.2f * p.line, t, kFaint); }); }
        g.bubble(l.text, false);
        if (s.answer >= 0) { g.bubble(l.answers[(size_t)s.answer].say, true); if (!l.answers[(size_t)s.answer].reply.empty()) g.bubble(l.answers[(size_t)s.answer].reply, false); }
        else open_ = l.answers.empty() ? nullptr : &s;     // only the last word can still be answered
    }
    if (m_read[(size_t)who] != count) { m_read[(size_t)who] = count; m_toEnd = true; }
    if (open_) {
        const PhoneLine& l = script[(size_t)open_->line];
        for (size_t i = 0; i < l.answers.size(); ++i) g.button((int)i, l.answers[i].say, kBlue);
    }
    const int hit = g.show();
    if (hit >= 0 && open_) { open_->answer = hit; m_toEnd = true; m_look = -1; }
}

// ---- calls -------------------------------------------------------------------------------------
void PhoneApps::calls(PhonePage& g, const PhoneFeed& f) {
    if (!f.line) { g.gap(3); g.text("No service.", kDim); g.show(); return; }
    Phone& line = *f.line;
    const auto personOf = [](const std::string& name) { for (size_t i = 0; i < phonePeople().size(); ++i) if (name == phonePeople()[i].name) return (int)i; return -1; };
    if (m_depth == 1) {
        const int other = line.other();
        if (other < 0 || other >= line.contactCount()) { go(PhoneApp::Calls); return; }
        const std::string name = line.contact(other).name;
        const int who = personOf(name);
        const PhonePhase ph = line.phase();
        g.draw(6.0f, [who, name](JobPen& p, float x, float y, float w, float h, bool) {
            const float s = h - 0.8f * p.line;
            if (who >= 0) phoneFace(p, who, x + 0.5f * (w - s), y + 0.5f * p.line, s);
            else p.fill(x + 0.5f * (w - s), y + 0.5f * p.line, s, s, kCard);
        });
        g.draw(1.4f, [name](JobPen& p, float x, float y, float w, float, bool) { p.middle(x + 0.5f * w, y, name, kInk); });
        const std::string state = ph == PhonePhase::Ringing ? "is calling" : ph == PhonePhase::Dialing ? "ringing.." : ph == PhonePhase::Call ? jobClock(line.callT() * line.contact(other).talkFor) : "the line is dead";
        g.draw(1.8f, [state](JobPen& p, float x, float y, float w, float, bool) { p.middle(x + 0.5f * w, y, state, kDim); });
        if (ph == PhonePhase::Call) {
            int turn = 0;
            for (const Call& c : m_calls) turn += c.who == name && c.how < 2;
            // As fast as it is said.
            const std::string all = phoneCallLine(name, m_was, std::max(turn - 1, 0));
            size_t n = (size_t)(std::fmin(line.callT() * 1.35f, 1.0f) * (float)all.size());
            while (n < all.size() && n > 0 && all[n] != ' ') ++n;
            g.text(all.substr(0, n));
            g.gap(1);
        }
        if (ph == PhonePhase::Ringing) { g.button(0, "Answer", kGood); g.button(1, "Not now", kBad); }
        else if (ph == PhonePhase::Call || ph == PhonePhase::Dialing) g.button(2, "Hang up", kBad);
        const int hit = g.show();
        if (hit == 0) line.answer(); else if (hit == 1) line.decline(); else if (hit == 2) line.hangup();
        return;
    }
    if (line.lastHang() == PhoneHang::Rejected) { g.text("They will not pick up. Perhaps when the police have lost interest in you.", kBad); g.gap(); }
    g.head("PEOPLE");
    for (int i = 0; i < line.contactCount(); ++i) {
        const int who = personOf(line.contact(i).name);
        g.two(i, line.contact(i).name, who >= 0 ? phonePeople()[(size_t)who].trade : "in the book", "call", line.contact(i).canCall && f.stars <= line.contact(i).maxStars ? kGood : kFaint);
    }
    if (!m_calls.empty()) g.head("LATELY");
    static const char* const how[4] = { "you called", "called you", "missed", "refused" };
    for (size_t i = m_calls.size(); i-- > 0 && i + 8 >= m_calls.size();) g.pair(-1, m_calls[i].who, std::string(how[m_calls[i].how]) + ", " + (m_calls[i].day == m_day ? clockText(m_calls[i].hour) : jobText("day %d", m_calls[i].day)), m_calls[i].how == 2 ? kBad : kDim);
    const int hit = g.show();
    if (hit >= 0) {
        for (int k = 0; k < line.contactCount() && line.selected() != hit; ++k) line.cycle(1);
        line.update(0, f.stars);
        line.callSelected();
    }
}

// ---- the map ------------------------------------------------------------------------------------------
void PhoneApps::map(PhonePage& g, const PhoneFeed& f) {
    static const std::vector<PhonePlace> none;
    const std::vector<PhonePlace>& all = f.places ? *f.places : none;
    std::vector<std::pair<float, int>> near_;
    for (size_t i = 0; i < all.size(); ++i) near_.push_back({ lengthXZ(all[i].pos - f.pos), (int)i });
    std::sort(near_.begin(), near_.end());
    const float reach = near_.size() > 8 ? std::fmax(near_[8].first, 120.0f) : 600.0f;
    g.draw(8.0f, [&](JobPen& p, float x, float y, float w, float h, bool) {
        // What is round about, north up: a ring of streets for scale, then the places.
        const float s = 0.5f * h / reach, cx = x + 0.5f * w, cy = y + 0.5f * h - 0.1f * p.line, hh = 0.5f * h - 0.2f * p.line;
        p.fill(x, y, w, 2 * hh, UiColor(.10f, .125f, .15f, 1));
        for (float step = 80, v = -std::fmod(f.pos.z, step); v * s < hh; v += step) for (float sign : { 1.0f, -1.0f }) if (std::fabs(v) * s < hh) { p.fill(x, cy - sign * std::fabs(v) * s, w, 1, UiColor(.17f, .20f, .24f, 1)); }
        for (float a = 200, v = -1000; v <= 1000; v += a) { const float px = cx + (std::round(f.pos.x / a) * a + v - f.pos.x) * s; if (px > x && px < x + w - 2) p.fill(px, y, 2, 2 * hh, UiColor(.17f, .20f, .24f, 1)); }
        for (const auto& n : near_) {
            const Vec3 d = all[(size_t)n.second].pos - f.pos;
            const float px = cx + d.x * s, py = cy - d.z * s;
            if (px > x + 3 && px < x + w - 5 && py > y + 3 && py < y + 2 * hh - 5) p.fill(px - 2 * p.s, py - 2 * p.s, 4 * p.s, 4 * p.s, kBlue);
        }
        if (f.marker) {
            Vec3 d = f.markerPos - f.pos;                   // at the rim when it is farther off
            const float over = std::fmax(std::fabs(d.x) * s / (0.47f * w), std::fabs(d.z) * s / (0.9f * hh));
            if (over > 1) d = d / over;
            p.fill(cx + d.x * s - 3 * p.s, cy - d.z * s - 3 * p.s, 6 * p.s, 6 * p.s, kGold);
        }
        p.fill(cx - 3 * p.s, cy - 3 * p.s, 6 * p.s, 6 * p.s, kInk);
        p.text(x + p.cell, y + 0.1f * p.line, jobText("%s across", jobLength(2 * reach).c_str()), kDim);
    });
    if (f.marker) g.pair(-1, "Marked: " + (f.markerName.empty() ? std::string("a place") : f.markerName), jobLength(lengthXZ(f.markerPos - f.pos)), kGold);
    g.button(1000, "Open the large map");
    g.head("NEAR YOU");
    for (size_t i = 0; i < near_.size() && i < 40; ++i) g.two(near_[i].second, all[(size_t)near_[i].second].name, std::string(wayTo(all[(size_t)near_[i].second].pos - f.pos)) + ", " + jobClock(near_[i].first / 1.5f) + " on foot", jobLength(near_[i].first), kGold);
    const int hit = g.show();
    if (hit == 1000) { PhoneEvent e; e.what = PhoneEvent::OpenMap; m_events.push_back(e); }
    else if (hit >= 0) { PhoneEvent e; e.what = PhoneEvent::SetMarker; e.pos = all[(size_t)hit].pos; e.name = all[(size_t)hit].name; m_events.push_back(e); }
}

// ---- a cab ----------------------------------------------------------------------------------------------
void PhoneApps::cab(PhonePage& g, const PhoneFeed& f) {
    const float far_ = f.marker ? lengthXZ(f.markerPos - f.pos) * 1.3f : 0;      // streets have corners
    const int fare = (int)std::ceil(3.50f + 1.85f * far_ * 0.001f);
    g.text("One flag, one meter, no opinions. $3.50 when the door shuts, $1.85 for every kilometre.", kDim);
    g.gap(0.6f);
    g.pair(-1, "From", "where you stand", kInk);
    g.pair(-1, "To", f.marker ? (f.markerName.empty() ? "your mark on the map" : f.markerName) : "tell the driver", kInk);
    if (f.marker) { g.pair(-1, "About", jobLength(far_), kInk); g.pair(-1, "Fare, more or less", jobMoney(fare), kGold); }
    g.gap(0.6f);
    std::string why;
    if (f.stars > 2) why = "No driver will stop for you at the moment. You know why.";
    else if (f.cash < 4) why = "That is not enough to shut the door on.";
    else if (!f.cabNear) why = "No cab can stop here. Go out to a street with a kerb.";
    else if (f.marker && f.cash < fare) why = "You have " + jobMoney(f.cash) + ". He will put you out on the way.";
    if (!why.empty()) { g.text(why, kBad); g.gap(); }
    const bool can = f.stars <= 2 && f.cash >= 4 && f.cabNear;
    if (can) g.button(1, "Send me a cab", kGold);
    if (!f.marker) g.button(2, "Choose where to on the map", kBlue);
    const int hit = g.show();
    if (hit == 1) { PhoneEvent e; e.what = PhoneEvent::HailCab; e.pos = f.markerPos; e.id = f.marker; m_events.push_back(e); buzz(PhoneApp::Cab, "A cab is on its way", "Stay near the kerb. It is yellow; so are the others."); }
    if (hit == 2) go(PhoneApp::Map);
}

// ---- trains ------------------------------------------------------------------------------------------------
namespace {
struct Call_ { double at; int to; };                       // seconds into the round; where that train goes on to
struct Table { double round = 1; std::vector<std::vector<Call_>> of; };

// One whole round of a line, looked at once: when does a train come to a stand at each station?
template <class CarAt, class Next> Table tableOf(double round, int trains, int stations, CarAt at, Next next) {
    Table t;
    t.round = round;
    t.of.resize((size_t)stations);
    const double step = 2.0;
    for (int k = 0; k < trains; ++k) {
        int was = at(0.0, k);
        std::vector<std::pair<int, double>> stops;          // of this train, in order
        for (double s = step; s <= round + 0.5 * step; s += step) {
            const int now = at(s, k);
            if (now >= 0 && now != was) stops.push_back({ now, s });
            was = now;
        }
        for (size_t i = 0; i < stops.size(); ++i) t.of[(size_t)stops[i].first].push_back({ std::fmod(stops[i].second, round), next(stops, i) });
    }
    for (auto& v : t.of) std::sort(v.begin(), v.end(), [](const Call_& a, const Call_& b) { return a.at < b.at; });
    return t;
}
// The end of the line it is bound for: on along its stops until they turn back.
int boundFor(const std::vector<std::pair<int, double>>& stops, size_t i) {
    const size_t n = stops.size();
    int here = stops[i].first, on = stops[(i + 1) % n].first;
    const int way = on > here ? 1 : -1;
    for (size_t k = 1; k < n; ++k) { const int s = stops[(i + k) % n].first; if ((s - here) * way < 0) break; here = s; }
    return here;
}
}

const std::vector<PhoneStop>& phoneTrains(double seconds) {
    static const Table el = tableOf(nyel::cycle(), nyel::kTrains, nyel::kStations, [](double s, int k) { return nyel::car(s, k, 0).station; }, boundFor);
    static const Table sub = tableOf(nysub::cycle(), nysub::kTrains, nysub::kStations, [](double s, int k) { return nysub::car(s, k, 0).station; }, boundFor);
    static std::vector<PhoneStop> all;
    all.clear();
    const auto street = [](int n) { return jobText("%d%s Street", n, n == 1 ? "st" : n == 2 ? "nd" : n == 3 ? "rd" : "th"); };
    const auto subName = [](int i) { return spoken(nysub::kStation[i].name); };
    const auto add = [&](const Table& t, int i, const std::string& name, const std::string& line, const Vec3& pos, auto label) {
        PhoneStop s; s.name = name; s.line = line; s.pos = pos;
        const double now = std::fmod(std::fmod(seconds, t.round) + t.round, t.round);
        for (const Call_& c : t.of[(size_t)i]) {
            if (c.to == i) continue;
            double in = c.at - now;
            if (in < 0) in += t.round;
            s.due.push_back({ label(c.to), (float)in });
        }
        std::sort(s.due.begin(), s.due.end(), [](const PhoneStop::Due& a, const PhoneStop::Due& b) { return a.seconds < b.seconds; });
        if (s.due.size() > 6) s.due.resize(6);
        all.push_back(s);
    };
    for (int i = 0; i < nysub::kStations; ++i) if (nysub::kStation[i].stops()) {
        const nysub::Station& q = nysub::kStation[i];
        add(sub, i, subName(i), q.shuttle ? "Shuttle" : "Fifth Avenue line", q.shuttle ? Vec3(q.mid, 0, nysub::kShuttleZ) : Vec3(nysub::kX, 0, q.mid), subName);
    }
    for (int i = 0; i < nyel::kStations; ++i) add(el, i, street(nyel::kStation[i].street), "Third Avenue elevated", Vec3(nyel::kX, 0, nyel::kStation[i].z), [&](int k) { return street(nyel::kStation[k].street); });
    return all;
}

void PhoneApps::trains(PhonePage& g, const PhoneFeed& f) {
    const std::vector<PhoneStop>& all = phoneTrains(f.clock);
    if (m_depth == 1 && m_id < (int)all.size()) {
        const PhoneStop& s = all[(size_t)m_id];
        g.head(s.name + ", " + s.line);
        g.draw(1.5f + 1.45f * 6.0f, [&s](JobPen& p, float x, float y, float w, float h, bool) {
            // The board as it hangs over a platform: amber on black, the next train on top.
            const UiColor amber(1.0f, .70f, .22f, 1), faint(.55f, .38f, .12f, 1);
            const float L = p.line, C = p.cell;
            p.fill(x + 0.5f * C, y, w - C, h - 0.3f * L, UiColor(.015f, .013f, .010f, 1));
            p.edge(x + 0.5f * C, y, w - C, h - 0.3f * L, UiColor(.30f, .31f, .33f, 1), 2);
            p.text(x + 1.5f * C, y + 0.25f * L, "to", faint); p.right(x + w - 1.5f * C, y + 0.25f * L, "in", faint);
            for (size_t i = 0; i < s.due.size(); ++i) {
                const float yy = y + (1.5f + 1.35f * (float)i) * L;
                p.text(x + 1.5f * C, yy, s.due[i].to, amber); p.right(x + w - 1.5f * C, yy, inMinutes(s.due[i].seconds), amber);
            }
        });
        g.gap(0.4f);
        g.pair(-1, "From here", std::string(wayTo(s.pos - f.pos)) + ", " + jobLength(lengthXZ(s.pos - f.pos)), kInk);
        g.button(1, "Mark it on the map");
        g.gap(0.4f);
        g.text(s.line == "Shuttle" ? "Two stations, one track, no decisions." : s.line == "Fifth Avenue line" ? "Trains do not stop between Terminal and Hamilton Green. If you see a platform there, you did not." : "Hold on in the bend at 4th Street. Everybody says so afterwards.", kDim);
        if (g.show() == 1) { PhoneEvent e; e.what = PhoneEvent::SetMarker; e.pos = s.pos; e.name = s.name; m_events.push_back(e); }
        return;
    }
    std::vector<std::pair<float, int>> near_;
    for (size_t i = 0; i < all.size(); ++i) near_.push_back({ lengthXZ(all[i].pos - f.pos), (int)i });
    std::sort(near_.begin(), near_.end());
    g.head("THE NEAREST FIRST");
    for (const auto& n : near_) { const PhoneStop& s = all[(size_t)n.second]; g.two(n.second, s.name, s.line + ", " + jobLength(n.first), s.due.empty() ? "closed" : inMinutes(s.due[0].seconds), kGold); }
    const int hit = g.show();
    if (hit >= 0) go(PhoneApp::Trains, 1, hit);
}

// ---- weather ---------------------------------------------------------------------------------------------------
void PhoneApps::weather(PhonePage& g, const PhoneFeed& f) {
    static const char* const name[8] = { "Clear", "Some cloud", "Overcast", "Fog", "Rain", "Storm", "Snow", "Blizzard" };
    static const char* const advice[8] = { "A good day to be somewhere else.", "Take a coat. Do not wear it.", "The sky has no comment.", "The bridge is there. Take our word.", "The man in the terminal sells umbrellas at twice the price.",
                                           "Stay off the piers and out of the park.", "It is prettier than it is warm.", "Whoever you are meeting is not coming either." };
    const int sky = std::min(std::max(f.sky, 0), 7);
    const bool night = f.hour < 6 || f.hour > 20;
    const auto deg = [&](float c) { return settings.fahrenheit ? jobText("%d F", (int)std::lround(c * 1.8f + 32)) : jobText("%d C", (int)std::lround(c)); };
    g.draw(6.2f, [&](JobPen& p, float x, float y, float w, float h, bool) {
        const float L = p.line, C = p.cell;
        phoneSky(p, sky, night, x + 6.5f * C, y + 0.5f * h, 0.42f * h);
        const std::string t = std::to_string((int)std::lround(settings.fahrenheit ? f.degrees * 1.8f + 32 : f.degrees));
        phoneDigits(p, x + 15 * C, y + 0.6f * L, 2.8f * L, t, kInk);
        p.right(x + w - C, y + 0.6f * L, settings.fahrenheit ? "F" : "C", kDim);
        p.text(x + 15 * C, y + 4.0f * L, name[sky], kGold);
    });
    g.text(advice[sky], kDim);
    g.gap(0.5f);
    // The wind and the wet take their share of the warmth.
    const float feels = f.degrees - 1.6f * std::fmax(f.wind - 1, 0.0f) - (sky >= 4 ? 2.0f : 0.0f);
    g.pair(-1, "Feels like", deg(feels), kInk);
    g.pair(-1, "Wind", f.wind < 0.7f ? "hardly any" : f.wind < 1.5f ? "light" : f.wind < 2.5f ? "fresh" : "strong", kInk);
    g.head("WHAT IS COMING");
    if (f.coming >= 0) g.pair(-1, name[std::min(f.coming, 7)], "in " + inMinutes(std::fmax(f.comingIn, 60.0f)), kGold);
    // Nobody knows more than that. What holds now fades into what is usual, and the bureau says so in per cent.
    const float usual = 0.24f, wetNow = sky >= 4 ? 0.92f : sky == 2 ? 0.45f : sky == 1 ? 0.22f : sky == 3 ? 0.15f : 0.06f;
    const float cold = saturate((3.0f - f.degrees) / 6.0f);
    for (int i = 1; i <= 6; ++i) {
        const float hour = std::fmod(std::floor(f.hour) + (float)i * 2, 24.0f), chance = usual + (wetNow - usual) * std::exp(-0.32f * (float)i * 2);
        const float warm = f.degrees + 4.0f * (std::cos((hour - 15) * TWO_PI / 24) - std::cos((f.hour - 15) * TWO_PI / 24));
        const int looks = chance > 0.55f ? (cold > 0.5f ? 6 : 4) : chance > 0.33f ? 2 : chance > 0.14f ? 1 : 0;
        g.draw(1.7f, [=](JobPen& p, float x, float y, float w, float h, bool) {
            const float L = p.line, C = p.cell;
            p.fill(x, y, w, h - 0.12f * L, kCard);
            p.text(x + C, y + 0.25f * L, clockText(hour), kDim);
            phoneSky(p, looks, hour < 6 || hour > 20, x + 12 * C, y + 0.78f * L, 0.62f * L);
            p.bar(x + 15.5f * C, y + 0.65f * L, 6 * C, 0.25f * L, chance, kBlue);
            p.text(x + 22.5f * C, y + 0.25f * L, jobText("%d%%", roundTo(100 * chance, 5)), kDim);
            p.right(x + w - C, y + 0.25f * L, deg(warm), kInk);
        });
    }
    g.gap(0.4f);
    g.text("Per cent: how likely it is that you will wish you had listened.", kFaint);
    g.show();
}

// ---- the paper ----------------------------------------------------------------------------------------------------
void PhoneApps::news(PhonePage& g, const PhoneFeed&) {
    struct Item { std::string head, body; int day; float hour; bool own; };
    std::vector<Item> all;
    for (const Story& s : m_news) all.push_back({ s.head, s.body, s.day, s.hour, true });
    // Four small ones a day, always the same for that day, and none twice before the drawer is empty.
    const std::vector<PhoneFiller>& drawer = phoneFiller();
    const int n = (int)drawer.size(), edition[4] = { 6, 11, 16, 20 };
    for (int day = std::max(m_day - 2, 1); day <= m_day; ++day)
        for (int k = 0; k < 4; ++k)
            if (day < m_day || (float)edition[k] <= m_hour) { const PhoneFiller& q = drawer[(size_t)(((long long)(day - 1) * 4 + k) * 37 % n)]; all.push_back({ q.head, q.body, day, (float)edition[k], false }); }
    std::stable_sort(all.begin(), all.end(), [](const Item& a, const Item& b) { return a.day != b.day ? a.day > b.day : a.hour > b.hour; });
    m_seenNews = (int)m_news.size();
    if (m_depth == 1 && m_id < (int)all.size()) {
        const Item& q = all[(size_t)m_id];
        g.text(q.head, kGold);
        g.gap(0.3f);
        g.text((q.day == m_day ? "Today, " : jobText("Day %d, ", q.day)) + clockText(q.hour) + (q.own ? ". From our own correspondent" : ". City desk"), kFaint);
        g.gap(0.6f);
        g.text(q.body);
        g.gap(1);
        if (m_id + 1 < (int)all.size()) g.button(1, "Next", kBlue);
        if (g.show() == 1) go(PhoneApp::News, 1, m_id + 1);
        return;
    }
    g.draw(2.4f, [&](JobPen& p, float x, float y, float w, float h, bool) {
        p.fill(x, y, w, h - 0.3f * p.line, UiColor(.84f, .83f, .79f, 1));
        p.ui.textAt(x + 0.5f * (w - 19 * p.cell), y + 0.3f * p.line, L"THE EVENING LANTERN", UiColor(.08f, .08f, .10f, 1));
        p.fill(x + p.cell, y + 1.5f * p.line, w - 2 * p.cell, 1, UiColor(.3f, .3f, .3f, 1));
    });
    if (all.empty()) g.text("The first edition is not out yet.", kDim);
    for (size_t i = 0; i < all.size() && i < 40; ++i) g.two((int)i, all[i].head, all[i].body, all[i].day == m_day ? clockText(all[i].hour) : jobText("day %d", all[i].day), all[i].own ? kGold : kDim);
    const int hit = g.show();
    if (hit >= 0) go(PhoneApp::News, 1, hit);
}

} // namespace pm
