// TradeMatters.cpp - who comes when, and what is remembered. See TradeMatters.h.
#include "TradeMatters.h"
#include <algorithm>
#include <cmath>

namespace pm {

const std::vector<MatterKind>& matterKinds() {
    static const std::vector<MatterKind> all = [] {
        std::vector<MatterKind> v;
        mattersOfRackets(v); mattersOfOffice(v); mattersOfCustom(v); mattersOfTrade(v); mattersOfHands(v); mattersOfRooms(v);
        return v;
    }();
    return all;
}
int matterByKey(const std::string& key) {
    const std::vector<MatterKind>& all = matterKinds();
    for (size_t i = 0; i < all.size(); ++i) if (key == all[i].key) return (int)i;
    return -1;
}

// ============================ one run of a matter =============================
void MatterPlay::answer(const std::string& text, Cents cost, const std::function<void()>& effect) {
    MatterAnswer a;
    a.text = text; a.cost = cost;
    a.can = cost <= 0 || (firm ? std::max<Cents>(0, firm->box) + std::max(town.wealth(), town.bank.reach()) : town.wealth()) >= cost;
    card.answers.push_back(a);
    if (m_at++ != m_chosen || !a.can) return;
    if (cost > 0) {
        if (firm) {                                    // the box, the bank, and then his own pocket
            const Cents in = std::max<Cents>(0, std::min(firm->box, cost));
            if (in < cost && !town.pay(cost - in, firm->name + ": " + card.who)) return;
            firm->box -= in; firm->cost(Cost::Other, cost);
        } else if (!town.pay(cost, card.who)) return;
    }
    did = true;
    effect();
}
bool MatterPlay::luck(float c) { return town.rand.chance(c); }
int  MatterPlay::note(const char* key) const { return all.note(matter.firm, key); }
void MatterPlay::note(const char* key, int v) { all.note(matter.firm, key, v); }
int  MatterPlay::city(const char* key) const { return all.note(0, key); }
void MatterPlay::city(const char* key, int v) { all.note(0, key, v); }
void MatterPlay::later(const char* kind, int days, Cents sum, int w) { all.later(town.day() + days, kind, matter.firm, sum, w); }
void MatterPlay::fame(float d) { if (firm) firm->fame = std::min(1.0f, std::max(.02f, firm->fame + d)); }
void MatterPlay::sway(float to) { if (firm) firm->sway = std::min(2.0f, std::max(.2f, to)); }
void MatterPlay::lose(Cents c, const std::string& what) {
    if (firm) { const Cents in = std::max<Cents>(0, std::min(firm->box, c)); firm->box -= in; firm->cost(Cost::Other, c); if (in < c) town.bank.take(c - in, firm->name + ": " + what); }
    else town.bank.take(c, what);
}
void MatterPlay::gain(Cents c, const std::string& what) {
    if (firm) { firm->today.sales += c; firm->box += c; } else town.bank.receive(c, what);
}
void MatterPlay::mood(float d) { if (firm) for (Worker& w : firm->staff) w.mood = std::min(1.0f, std::max(0.0f, w.mood + d)); }
Worker* MatterPlay::best() {
    Worker* b = nullptr;
    if (firm) for (Worker& w : firm->staff) if (!b || w.hand + .6f * w.manner > b->hand + .6f * b->manner) b = &w;
    return b;
}
std::string MatterPlay::place() const { const TradeSpot* s = town.sites.find(matter.firm); return firm ? firm->name : s ? s->name() : "the city"; }
Cents MatterPlay::about(Cents c) { c = shareOf(c, dice.in(.85f, 1.15f)); const Cents step = c > 50000 ? 1000 : c > 5000 ? 500 : 100; return std::max(step, (c + step / 2) / step * step); }

// ================================ who comes ===================================
const Matter* TradeMatters::at(int firm) const { for (const Matter& m : m_open) if (m.firm == firm) return &m; return nullptr; }
MatterCard TradeMatters::card(TradeTown& t, const Matter& m) {
    MatterPlay p(*this, t, m, -1);
    matterKinds()[(size_t)m.kind].play(p);
    p.card.id = m.id; p.card.firm = m.firm; p.card.days = std::max(0, m.until - t.day());
    return p.card;
}
std::string TradeMatters::answer(TradeTown& t, int id, int which) {
    for (size_t i = 0; i < m_open.size(); ++i) {
        if (m_open[i].id != id) continue;
        const Matter m = m_open[i];
        MatterPlay p(*this, t, m, which);
        matterKinds()[(size_t)m.kind].play(p);
        if (!p.did) return "";
        for (size_t k = 0; k < m_open.size(); ++k) if (m_open[k].id == id) { m_open.erase(m_open.begin() + (std::ptrdiff_t)k); break; }
        ++m_answered;
        if (p.result.empty()) p.result = "That is settled.";
        t.say(m.firm, false, p.result, false);
        return p.result;
    }
    return "";
}
bool TradeMatters::begin(TradeTown& t, const char* key, int firm, Cents sum, int worker) {
    const int k = matterByKey(key);
    if (k < 0 || (firm > 0 && !t.owns(firm)) || m_open.size() >= 12) return false;
    for (const Matter& m : m_open) if (m.kind == k && m.firm == firm) return false;
    Matter m;
    m.id = m_next++; m.kind = k; m.firm = firm; m.day = t.day(); m.until = t.day() + matterKinds()[(size_t)k].days;
    m.seed = t.rand.next() | 1u; m.sum = sum; m.worker = worker;
    // One that has nothing to ask is news: it happens at once.
    MatterPlay p(*this, t, m, -1);
    matterKinds()[(size_t)k].play(p);
    note(firm, (std::string("on.") + key).c_str(), t.day() + 1);
    if (p.card.answers.empty()) {
        MatterPlay q(*this, t, m, -2);
        matterKinds()[(size_t)k].play(q);
        if (!q.result.empty()) t.say(firm, false, q.result);
        return true;
    }
    m_open.push_back(m);
    t.say(firm, false, p.card.who + (firm ? " at " + p.place() : "") + (firm ? " would like a word." : " is looking for you."));
    return true;
}

void TradeMatters::day(TradeTown& t) {
    const int day = t.day();
    // Those who have waited long enough.
    for (size_t i = 0; i < m_open.size();) {
        const Matter m = m_open[i];
        const bool gone = m.firm > 0 && !t.owns(m.firm);
        if (!gone && day < m.until) { ++i; continue; }
        m_open.erase(m_open.begin() + (std::ptrdiff_t)i);
        if (gone) continue;
        MatterPlay p(*this, t, m, -2);
        matterKinds()[(size_t)m.kind].play(p);
        if (!p.result.empty()) t.say(m.firm, true, p.result);
    }
    // What was to come of something.
    for (size_t i = 0; i < m_later.size();) {
        if (m_later[i].day > day) { ++i; continue; }
        const Later l = m_later[i];
        m_later.erase(m_later.begin() + (std::ptrdiff_t)i);
        if (l.kind >= 0) begin(t, matterKinds()[(size_t)l.kind].key, l.firm, l.sum, l.worker);
    }
    // Weekly: those who are paid not to break the windows.
    if (TradeDate{ day }.weekday() == 5)
        for (TradeFirm& f : t.firms)
            if (const int dues = note(f.id, "dues"); dues > 0) {
                if (f.spend(t.bank, dues, Cost::Dues, "the Street Association")) note(f.id, "short", 0);
                else { note(f.id, "short", note(f.id, "short") + 1); if (note(f.id, "short") >= 2) { note(f.id, "dues", 0); later(day + 1, "racket_window", f.id, 0, 0); } }
            }
    // And somebody new. The more there is to run, the more often, but there are quiet weeks.
    const int n = (int)t.firms.size() + (int)t.flats.all().size();
    ++m_quiet;
    if (!n || (int)m_open.size() >= std::min(kOpen, 1 + n)) return;
    const float chance = std::min(.55f, .10f + .055f * (float)n) * (m_quiet < 2 ? .3f : 1.0f);
    if (!t.rand.chance(chance)) return;
    struct One { int kind, firm; float w; };
    std::vector<One> can;
    float whole = 0;
    const std::vector<MatterKind>& all = matterKinds();
    auto look = [&](int firm, unsigned bit, int since) {
        if (at(firm) || day - since < 3) return;       // one at a time in one place, and not on the first days
        for (size_t k = 0; k < all.size(); ++k) {
            if (!(all[k].firms & bit) || all[k].weight <= 0) continue;
            const int was = note(firm, (std::string("on.") + all[k].key).c_str());
            if (was && day + 1 - was < all[k].rest) continue;
            const float w = all[k].weight * (all[k].fits ? all[k].fits(t, *this, firm) : 1.0f);
            if (w > 0) { can.push_back({ (int)k, firm, w }); whole += w; }
        }
    };
    for (const TradeFirm& f : t.firms) if (!f.shut) look(f.id, 1u << (int)f.kind, f.since);
    for (const Flat& f : t.flats.all()) if (f.let()) look(f.id, kMatterFlat, f.since);
    if (can.empty()) return;
    float at_ = t.rand.unit() * whole;
    for (const One& o : can) if ((at_ -= o.w) <= 0) { if (begin(t, all[(size_t)o.kind].key, o.firm)) m_quiet = 0; return; }
}

namespace { std::string keyOf(TradeReader& r) { std::string k = r.token(); std::replace(k.begin(), k.end(), ' ', '_'); return k; } }      // token() makes spaces of the underlines a key has
// ================================ remembered ==================================
int TradeMatters::note(int firm, const char* key) const { for (const Note& n : m_notes) if (n.firm == firm && n.key == key) return n.value; return 0; }
void TradeMatters::note(int firm, const char* key, int v) {
    for (size_t i = 0; i < m_notes.size(); ++i) if (m_notes[i].firm == firm && m_notes[i].key == key) { if (v) m_notes[i].value = v; else m_notes.erase(m_notes.begin() + (std::ptrdiff_t)i); return; }
    if (v && m_notes.size() < 1500) m_notes.push_back({ firm, key, v });
}
void TradeMatters::save(TradeWriter& w) const {
    const std::vector<MatterKind>& all = matterKinds();
    w.line("matters").num(m_next).num(m_answered).num(m_quiet);
    for (const Matter& m : m_open) w.line("m.open").word(all[(size_t)m.kind].key).num(m.id).num(m.firm).num(m.day).num(m.until).num(m.seed).num(m.worker).num(m.sum);
    for (const Later& l : m_later) if (l.kind >= 0) w.line("m.later").word(all[(size_t)l.kind].key).num(l.day).num(l.firm).num(l.worker).num(l.sum);
    for (const Note& n : m_notes) w.line("m.note").num(n.firm).word(n.key).num(n.value);
}
bool TradeMatters::take(TradeReader& r) {
    if (r.is("matters")) { *this = TradeMatters(); m_next = (int)r.num(1, 1000000000, 1); m_answered = (int)r.num(0, 1000000000); m_quiet = (int)r.num(0, 10000); return true; }
    if (r.is("m.open")) {
        Matter m; m.kind = matterByKey(keyOf(r)); m.id = (int)r.num(0, 1000000000); m.firm = (int)r.num(0, 100000); m.day = (int)r.num(0, 1000000); m.until = (int)r.num(0, 1000000);
        m.seed = (uint32_t)r.num(1, 0xffffffffll, 1); m.worker = (int)r.num(0, 1000000000); m.sum = r.num(-kMostCents, kMostCents);
        if (m.kind >= 0 && m_open.size() < 12) { m_open.push_back(m); m_next = std::max(m_next, m.id + 1); }
        return true;
    }
    if (r.is("m.later")) { Later l; l.kind = matterByKey(keyOf(r)); l.day = (int)r.num(0, 1000000); l.firm = (int)r.num(0, 100000); l.worker = (int)r.num(0, 1000000000); l.sum = r.num(-kMostCents, kMostCents); if (l.kind >= 0 && m_later.size() < 60) m_later.push_back(l); return true; }
    if (r.is("m.note")) { const int f = (int)r.num(0, 100000); const std::string k = keyOf(r); note(f, k.c_str(), (int)r.num(-1000000000, 1000000000)); return true; }
    return false;
}

} // namespace pm
