// The clock, the queue and the save: whoever is due next is lived, until it is now.
#include "FolkBody.h"
#include "Soul.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace pm {
using folk::mix;
using folk::unit;
float soulFades(SoulWhat w);
float soulLeft(const SoulMemory& m, double now);
namespace {
double clockNow() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
} // namespace

void Souls::init(SoulGround ground, uint32_t seed, const SoulSettings& settings, std::vector<SoulKnown> known) {
    m_ground = std::move(ground);
    m_set = settings; m_seed = seed; m_rng = seed | 1u;
    m_known = std::move(known); m_words.clear();
    m_now = -(double)settings.warm;
    m_day = 24.0 * (soulDayOf(m_now) + 1.0);
    m_daily = 0;
    m_due = {}; m_dates.clear(); m_dateFree.clear(); m_onWay.clear(); m_here.assign((size_t)m_ground.size(), {});
    counts = Counts();
    settle(mix(seed, 1));
    m_wayAt.assign(m_all.size(), -1);
    for (Soul& s : m_all) { const int p = s.place; s.place = -1; putAt(s, p); }
    firms(mix(seed, 2));
    trades(mix(seed, 3));
    schools();
    ties(mix(seed, 4));
    habits(mix(seed, 5));
    for (Soul& s : m_all) {
        s.changed = false;
        s.lived = s.since = m_now;
        // It is midnight, or whatever it is: most are in bed.
        s.of(SoulNeed::Sleep) = 0.75f + 0.2f * s.roll();
        for (int i = 0; i < kSoulAims; ++i) s.aimAt[i] = (float)m_now - soulAimInfo((SoulAim)i).again * (0.2f + 1.2f * unit(s.seed, 0x500u + (uint32_t)i));
        schedule(s, m_now + 0.02 + 0.4 * s.roll());
    }
}

void Souls::midnight() {
    m_daily = 0;
    firmsDay();
    if (weekday() == 5) firmsWeek();                          // the packets are handed out on Friday night
    for (SoulHome& h : m_homes) {
        h.order = std::max(0.0f, h.order - 0.03f - 0.008f * (float)h.who.size());
        // Among family there is one purse, more or less.
        int rich = kSoulNobody, poor = kSoulNobody;
        for (int o : h.who) {
            if (at(o).age < 16) continue;
            if (rich < 0 || at(o).money > at(rich).money) rich = o;
            if (poor < 0 || at(o).money < at(poor).money) poor = o;
        }
        if (rich >= 0 && poor >= 0 && rich != poor && at(rich).money > 220.0f && at(poor).money < 60.0f)
            if (const SoulTie* k = tie(rich, poor)) if (soulFamily(k->kin) && k->like > -0.2f) { const float give = std::min(80.0f, 0.25f * at(rich).money); m_all[(size_t)rich].money -= give; m_all[(size_t)poor].money += give; }
        if (weekday() == 0) {
            // The rent, from all who earn.
            float due = h.rent + h.owed;
            h.owed = 0.0f;
            int earn = 0;
            for (int o : h.who) earn += at(o).money > 30.0f && at(o).age >= 18;
            for (int o : h.who) { Soul& s = m_all[(size_t)o]; if (s.age < 18 || s.money <= 30.0f || earn <= 0) continue; const float p = std::min(due / (float)earn, s.money - 20.0f); s.money -= p; due -= p; --earn; }
            if (due > 1.0f) h.owed = due;
            if (h.owed > 4.0f * h.rent) h.owed = 4.0f * h.rent;
        }
    }
    // Pensions, grants, help: the state is slow but it pays.
    if (weekday() == 2)
        for (Soul& s : m_all) {
            if (s.trade == SoulTrade::Retired) s.money += 470.0f;
            else if (s.trade == SoulTrade::Student) s.money += 310.0f;
            else if (s.trade == SoulTrade::Jobless && s.age >= 18) s.money += 190.0f;
            else if (s.trade == SoulTrade::Homemaker) s.money += 170.0f;
            else if (s.trade == SoulTrade::Pupil) s.money = std::min(60.0f, s.money + 8.0f);
            s.money = std::min(s.money, 60000.0f);
        }
    datesDay();
}

// Everybody's day is put away between midnight and five, a few at a time.
void Souls::smallHours(double until) {
    const double h = until - 24.0 * soulDayOf(until);
    const size_t to = h >= 5.0 ? m_all.size() : (size_t)((double)m_all.size() * h / 5.0);
    for (; m_daily < to; ++m_daily) { soulsDay(m_all[m_daily]); tiesDay(m_all[m_daily]); }
}

// It has begun to rain: up from the benches.
void Souls::weather(const SoulFeed& was) {
    if (!(was.rain < 0.3f && m_f.rain >= 0.3f)) return;
    for (MindPlace k : { MindPlace::Bench, MindPlace::Sight })
        for (int i : m_ground.kind(k)) {
            const std::vector<int> l = m_here[(size_t)i];
            for (int o : l) if (at(o).with < 0 && !at(o).legs) think(o);
        }
}

void Souls::live(double until, double seconds) {
    const double t0 = clockNow();
    cost.steps = 0;
    for (int n = 0;; ++n) {
        const double next = m_due.empty() ? 1e18 : m_due.top().at;
        const double to = std::min({ until, m_day, next });
        // In long leaps the small hours are not to pile up.
        const double upTo = std::min(to, m_now + 0.05);
        if (to > m_now) { m_now = upTo; smallHours(m_now); }
        if (m_now >= m_day - 1e-9) { m_day += 24.0; midnight(); }
        else if (m_now >= next - 1e-9 && next <= until) {
            const Due d = m_due.top();
            m_due.pop();
            Soul& s = m_all[(size_t)d.soul];
            if (d.stamp == s.stamp && !s.legs) { ++cost.steps; step(s); }
        } else if (m_now >= until - 1e-9) break;
        if ((n & 7) == 7 && clockNow() - t0 > seconds) break;
    }
    m_behind = (float)(until - m_now);
}

void Souls::update(const SoulFeed& f, double seconds) {
    const double t0 = clockNow();
    const SoulFeed was = m_f;
    m_f = f;
    weather(was);
    const double until = 24.0 * f.day + f.hour;
    // The clock has been put back: a save, a story. Life goes on from here, not from there.
    if (until < m_now - 1.0) { const double back = m_now - until; (void)back; m_behind = 0.0f; cost.last = 0.0; return; }
    if (until > m_now) live(until, until - m_now > 3.0 ? std::max(seconds, 0.006) : seconds);
    cost.last = clockNow() - t0;
    cost.worst = std::max(cost.worst, cost.last);
}

// ---- for the legs ----------------------------------------------------------------------------------
bool Souls::setOut(int soul, float within) {
    if (!is(soul)) return false;
    Soul& s = m_all[(size_t)soul];
    if (s.going || s.legs || s.with >= 0 || s.place < 0) return false;
    const SoulStep* now = s.plan.now();
    if (now && (now->what == SoulDo::Sleep || now->what == SoulDo::Wait || now->what == SoulDo::Learn)) return false;
    if (now && now->what == SoulDo::Work && s.wake - m_now > within) return false;
    if (!now || s.wake - m_now > within) return false;
    // What was left of it is left out.
    s.since -= s.wake - m_now;
    for (int i = 0; i < 3 && !s.going; ++i) { step(s); if (s.with >= 0) break; if (!s.going && s.wake - m_now > within) break; }
    return s.going;
}

void Souls::takeLegs(int soul) {
    if (!is(soul)) return;
    Soul& s = m_all[(size_t)soul];
    s.legs = true;
    ++s.stamp;
    for (int o : m_homes[(size_t)s.home].who) if (at(o).with == s.id) m_all[(size_t)o].legs = true;
}

void Souls::giveBack(int soul, bool arrived) {
    if (!is(soul) || !at(soul).legs) return;
    Soul& s = m_all[(size_t)soul];
    s.legs = false;
    for (int o : m_homes[(size_t)s.home].who) if (at(o).with == s.id) m_all[(size_t)o].legs = false;
    if (s.going) { if (arrived) { s.t1 = m_now; step(s); } else schedule(s, std::max(m_now + 0.03, std::min(s.t1, m_now + 0.25))); }
    else schedule(s, std::max(m_now + 0.02, s.wake > 1e17 ? m_now + 0.2 : s.wake));
}

// Seen to the end by somebody who is on his legs. What they do next, if it is to go on somewhere, they do on them.
bool Souls::stepDone(int soul) {
    if (!is(soul)) return false;
    Soul& s = m_all[(size_t)soul];
    if (!s.legs) return false;
    if (s.going) s.t1 = m_now;
    step(s);
    return s.going;
}

// ---- in words ------------------------------------------------------------------------------------------
std::string Souls::doing(int soul) const {
    if (!is(soul)) return "";
    const Soul& s = at(soul);
    if (s.with >= 0) return "along with " + std::string(at(s.with).first);
    const SoulStep* t = s.plan.now();
    if (s.going) return std::string("on the way ") + soulAimInfo(s.plan.aim).says;
    if (!t) return "nothing in particular";
    const MindPlace k = s.place >= 0 ? m_ground.at(s.place).kind : MindPlace::House;
    return std::string(soulDoName(t->what)) + (s.place == m_homes[(size_t)s.home].place ? " at home" : std::string(" at a ") + mindPlaceName(k)) + ", " + soulAimInfo(s.plan.aim).name;
}

std::string Souls::about(int soul) const {
    if (!is(soul)) return "";
    const Soul& s = at(soul);
    char t[400];
    std::string o;
    std::snprintf(t, sizeof t, "%s, %d, %s, %s\n", s.name().c_str(), (int)s.age, soulTradeName(s.trade), psyCharacter(s.kind).name); o += t;
    std::snprintf(t, sizeof t, "now: %s; $%.0f\n", doing(soul).c_str(), s.money); o += t;
    std::snprintf(t, sizeof t, "joy %.2f anger %.2f fear %.2f sorrow %.2f%s\nneeds:", s.joy, s.anger, s.fear, s.sorrow, s.ill > 0.0f ? ", ill" : ""); o += t;
    for (int i = 0; i < kSoulNeeds; ++i) if (s.need[i] > 0.35f) { std::snprintf(t, sizeof t, " %s %.1f", soulNeedName((SoulNeed)i), s.need[i]); o += t; }
    o += "\n";
    if (s.why != SoulWhy::None) { std::snprintf(t, sizeof t, "last came to nothing: %s, because %s\n", soulAimInfo(s.lost).name, soulWhyName(s.why)); o += t; }
    std::vector<const SoulTie*> l;
    for (const SoulTie& k : s.ties) l.push_back(&k);
    std::sort(l.begin(), l.end(), [](const SoulTie* a, const SoulTie* b) { return std::fabs(a->like) + a->close > std::fabs(b->like) + b->close; });
    for (size_t i = 0; i < l.size() && i < 6; ++i) { std::snprintf(t, sizeof t, "  %s, %s: %+.2f%s\n", is(l[i]->who) ? at(l[i]->who).name().c_str() : "you", soulKinName(l[i]->kin), l[i]->like, l[i]->sore > 0.1f ? ", not on speaking terms" : ""); o += t; }
    std::vector<SoulMemory> m = s.memories;
    std::sort(m.begin(), m.end(), [&](const SoulMemory& a, const SoulMemory& b) { return soulLeft(a, m_now) > soulLeft(b, m_now); });
    for (size_t i = 0; i < m.size() && i < 5; ++i) { std::snprintf(t, sizeof t, "  %s%s%s, %.0f h ago\n", soulWhatName(m[i].what), m[i].who == kSoulPlayer ? ", you" : is(m[i].who) ? ", " : "", is(m[i].who) ? at(m[i].who).name().c_str() : "", m_now - m[i].at); o += t; }
    return o;
}

// ---- the save ---------------------------------------------------------------------------------------------
// The seed makes them again; what is written down is what life has made of them since.
std::string Souls::save() const {
    std::string o = "souls 1 " + std::to_string(m_seed) + " " + std::to_string(m_all.size()) + "\n";
    char t[200];
    for (const Soul& s : m_all) {
        std::string mine;
        for (const SoulMemory& m : s.memories) {
            if (m.who != kSoulPlayer && (soulFades(m.what) < 15.0f || soulLeft(m, m_now) < 0.3f)) continue;
            std::snprintf(t, sizeof t, " m %d %d %d %d %.1f %.2f %.2f %.0f", (int)m.what, m.who, m.place, (int)m.times, m.at, m.feel, m.weight, m.amount);
            mine += t;
        }
        for (const SoulTie& k : s.ties) {
            const bool mate_ = k.kin == SoulKin::Spouse || k.kin == SoulKin::Sweetheart || k.kin == SoulKin::Former;
            if (k.who != kSoulPlayer && k.owes == 0.0f && !(s.changed && mate_)) continue;
            std::snprintf(t, sizeof t, " t %d %d %.2f %.2f %.2f %.0f %.2f %d %d", k.who, (int)k.kin, k.like, k.trust, k.close, k.owes, k.sore, (int)k.day, (int)k.days);
            mine += t;
        }
        if (mine.empty() && !s.changed) continue;
        std::snprintf(t, sizeof t, "s %d %.0f %d %d %d %.1f", s.id, s.money, s.changed ? (int)s.trade : -1, s.firm >= 0 ? m_firms[(size_t)s.firm].place : -1, m_homes[(size_t)s.home].place, s.wage);
        o += t; o += mine; o += "\n";
    }
    return o;
}

bool Souls::load(const std::string& text, double shift) {
    const int days_ = (int)std::floor(shift / 24.0 + 0.5);
    std::istringstream in(text);
    std::string word, line;
    int version = 0;
    uint32_t seed = 0;
    size_t many = 0;
    if (!(in >> word >> version >> seed >> many) || word != "souls" || version != 1 || seed != m_seed || many != m_all.size()) return false;
    std::getline(in, line);
    while (std::getline(in, line)) {
        std::istringstream l(line);
        int id = -1, trade = -1, firm = -1, home = -1;
        float money = 0.0f, wage = 0.0f;
        if (!(l >> word >> id >> money >> trade >> firm >> home >> wage) || word != "s" || !is(id)) continue;
        Soul& s = m_all[(size_t)id];
        s.money = clampf(money, 0.0f, 60000.0f);
        if (trade >= 0 && trade < kSoulTrades) {
            const int f = firm >= 0 && firm < m_ground.size() ? m_firmAt[(size_t)firm] : -1;
            if (f != s.firm) { const int had = s.firm; if (had >= 0) { fire(s, SoulWhat::Parted); s.memories.pop_back(); } if (f >= 0) hire(s, f, (SoulTrade)trade); }
            s.trade = (SoulTrade)trade; s.wage = wage; s.changed = true;
            if (home >= 0 && home < m_ground.size() && m_homes[(size_t)s.home].place != home) {
                int h = -1;
                for (int i = 0; i < (int)m_homes.size() && h < 0; ++i) if (m_homes[(size_t)i].place == home) h = i;
                if (h < 0) { SoulHome n; n.place = home; m_homes.push_back(n); h = (int)m_homes.size() - 1; }
                moveIn(s, h);
            }
        }
        while (l >> word) {
            if (word == "m") {
                int what, who, place, times; double when; float feel, weight, amount;
                if (!(l >> what >> who >> place >> times >> when >> feel >> weight >> amount)) break;
                if (what < 0 || what >= kSoulWhats || (who >= 0 && !is(who)) || place >= m_ground.size()) continue;
                SoulMemory m;
                m.what = (SoulWhat)what; m.who = who; m.place = place; m.times = (uint8_t)std::max(1, std::min(times, 255)); m.at = when + shift; m.feel = clampf(feel, -1.0f, 1.0f); m.weight = clampf(weight, 0.0f, 1.0f); m.amount = amount;
                if (s.memories.size() >= 24) s.memories.erase(s.memories.begin());
                s.memories.push_back(m);
            } else if (word == "t") {
                int who, kin, day_, days; float like, trust, close, owes, sore;
                if (!(l >> who >> kin >> like >> trust >> close >> owes >> sore >> day_ >> days)) break;
                if (kin < 0 || kin >= (int)SoulKin::Count || (who != kSoulPlayer && !is(who)) || who == id) continue;
                SoulTie& k = bond(s, who, (SoulKin)kin, like, trust, close);
                k.kin = (SoulKin)kin; k.like = clampf(like, -1.0f, 1.0f); k.trust = saturate(trust); k.close = saturate(close); k.owes = owes; k.sore = saturate(sore); k.day = (int16_t)(day_ + days_); k.days = (int16_t)days;
            } else break;
        }
    }
    return true;
}

} // namespace pm
