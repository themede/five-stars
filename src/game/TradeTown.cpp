// TradeTown.cpp - see TradeTown.h.
#include "TradeTown.h"
#include "CityEvents.h"
#include <algorithm>
#include <cmath>

namespace pm {

void TradeTown::reset(uint32_t seed) {
    market.reset(seed);
    bank.reset(); tax.reset();
    hands = TradeHands(); flats = TradeFlats(); firms.clear();
    rand = TradeRand(tradeMix(seed + 77u));
    m_deals.clear(); m_words.clear(); m_log.clear(); m_papers.clear(); m_staff.clear(); m_seized.clear();
    m_day = -1; m_hour = 0; m_change = 0; m_seen = 0; m_warm = m_wet = m_white = 0;
    ownerAt = -1;
}

// ================================ the clock ===================================
void TradeTown::weather(float degrees, float rain, float snow, uint32_t events) {
    m_degrees = degrees; m_rain = rain; m_snow = snow; m_events = events;
}
TradeHour TradeTown::now() const {
    TradeHour h;
    h.day = m_day; h.hour = m_hour; h.degrees = m_degrees; h.rain = m_rain; h.snow = m_snow;
    auto on = [&](CityEventKind k) { return (m_events >> (int)k & 1u) != 0; };
    if (on(CityEventKind::Parade)) h.stir *= 1.25f;
    if (on(CityEventKind::StreetFair)) h.stir *= 1.12f;
    if (on(CityEventKind::Marathon)) h.stir *= 1.20f;
    if (on(CityEventKind::FirstSnow)) h.stir *= .85f;
    h.dark = on(CityEventKind::PowerCut) && m_hour >= 17;
    return h;
}
void TradeTown::advance(int day, float hour) {
    const int h = std::min(std::max((int)hour, 0), 23);
    if (m_day < 0) {                                   // the first look at the clock
        m_day = day; m_hour = h; bank.date(m_day);
        TradeDay d; d.day = day; d.degrees = m_degrees;
        market.day(d); market.takeNews();
        const float none[kWorkRoles] = {};
        hands.day(day, none, rand);
        return;
    }
    // Never back: a loaded game sets its own day, a clock put back stands still until it is caught up with.
    int64_t ahead = ((int64_t)day - m_day) * 24 + (h - m_hour);
    if (ahead <= 0) return;
    if (ahead > kCatchUp) {                            // a leap: the days between are not lived through, and nothing is owed for them
        const int64_t to = (int64_t)day * 24 + h - kCatchUp;
        const int skipped = (int)(to / 24) - m_day;
        m_day = (int)(to / 24); m_hour = (int)(to % 24); bank.date(m_day);
        for (TradeFirm& f : firms) { f.since += skipped; f.licenceTill += skipped; f.today.day = m_day; }
        ahead = kCatchUp;
    }
    for (; ahead > 0; --ahead) step();
}
void TradeTown::step() {
    // The hour that ends now is lived through, then the clock moves.
    m_warm += m_degrees; m_wet += m_rain; m_white += m_snow; ++m_seen;
    TradeHour h = now();
    shelves.now = m_hour;
    shelves.hour(m_day, m_hour, h.stir);
    for (TradeFirm& f : firms) {
        if (m_hour == 5) {
            std::vector<FirmWord> w;
            f.morning(h, market, bank, w);
            for (const FirmWord& k : w) say(f.id, k.bad, k.text);
        }
        h.owner = f.id == ownerAt; h.ownerSkill = ownerSkill;
        f.hour(h, market, rand);
    }
    if (listener) listener->hour(m_day, m_hour);
    if (++m_hour < 24) return;
    midnight();
    m_hour = 0; ++m_day; bank.date(m_day);
}
void TradeTown::midnight() {
    for (size_t i = 0; i < firms.size(); ++i) {
        std::vector<FirmWord> w; std::vector<StaffWord> s;
        const int id = firms[i].id;
        firms[i].midnight(m_day, market, bank, tax, rand, w, s);
        for (const FirmWord& k : w) say(id, k.bad, k.text);
        for (const StaffWord& k : s) {
            say(id, k.did != StaffDid::Learned && k.did != StaffDid::Brilliant, firms[i].name + ": " + k.text, k.did == StaffDid::Quits || k.did == StaffDid::Caught || k.did == StaffDid::WantsMore);
            if (k.did == StaffDid::Caught || k.did == StaffDid::WantsMore) { m_staff.push_back(k); m_staff.back().text = std::to_string(id); }
        }
    }
    std::vector<const FlatSite*> flat;
    for (const TradeSpot& s : sites.all()) if (s.isFlat) flat.push_back(&s.flat);
    std::vector<FlatWord> fw;
    flats.day(m_day, flat, bank, tax, market.index(), rand, fw);
    for (const FlatWord& k : fw) say(k.flat, k.bad, k.text);

    std::vector<TaxWord> tw;
    if (const Cents c = tax.day(m_day, tw, rand); c > 0 && !pay(c, "City tax office")) {
        // What cannot be paid is owed to the bank, which thinks the worse of it.
        bank.take(c, "City tax office"); bank.trustBy(-25);
    }
    for (const TaxWord& k : tw) say(-1, k.bad, k.text);
    std::vector<BankWord> bw;
    const Cents brought = bank.day(m_day, std::max<Cents>(0, pocket()), bw);
    m_change -= brought;
    for (const BankWord& k : bw) { say(k.firm, k.bad, k.text); if (k.seized && k.firm >= 0) m_seized.push_back(k); }
    for (const BankWord& k : m_seized) lose(k.firm, "");
    m_seized.clear();

    TradeDay d;
    d.day = m_day + 1; d.events = m_events;
    const double n = std::max(1, m_seen);
    d.degrees = (float)(m_warm / n); d.rain = (float)(m_wet / n); d.snow = (float)(m_white / n);
    m_warm = m_wet = m_white = 0; m_seen = 0;
    market.day(d);
    for (const TradeNews& k : market.takeNews()) { m_papers.push_back(k); if (m_papers.size() > 40) m_papers.erase(m_papers.begin()); }

    float need[kWorkRoles] = {};
    for (const TradeFirm& f : firms) { need[(int)f.info().role] += 1.2f; need[(int)WorkRole::Porter] += .15f; need[(int)WorkRole::Guard] += .15f; if (f.kind == FirmKind::CabFirm) need[(int)WorkRole::Dispatcher] += .5f; }
    hands.day(m_day + 1, need, rand);
    m_deals.erase(std::remove_if(m_deals.begin(), m_deals.end(), [&](const Deal& k) { return k.until <= m_day; }), m_deals.end());
    if (listener) listener->midnight(m_day);
}

// ================================ money =======================================
bool TradeTown::pay(Cents c, const std::string& what) {
    if (c <= 0) return true;
    if (wealth() < c && bank.reach() < c) return false;
    const Cents fromBank = std::min(c, std::max<Cents>(0, bank.balance()));
    if (fromBank == c || pocket() >= c - fromBank) {
        if (fromBank > 0) bank.pay(fromBank, what);
        m_change -= c - fromBank;
        return true;
    }
    return bank.pay(c, what);                          // on the overdraft
}
int TradeTown::takeCash() {
    // Whole dollars out, the coins stay here; never more than there is.
    Cents d = m_change / kDollar;
    if (m_change < 0 && m_change % kDollar != 0) --d;
    if (d < -(Cents)m_purse) d = -(Cents)m_purse;
    m_change -= d * kDollar;
    m_purse += (int)d;
    return (int)d;
}
bool TradeTown::deposit(Cents c) { if (c <= 0 || pocket() < c) return false; m_change -= c; bank.receive(c, "Paid in"); return true; }
bool TradeTown::withdraw(Cents c) { if (c <= 0 || bank.balance() < c || !bank.pay(c, "Cash")) return false; m_change += c; return true; }

// ================================ to be had ===================================
TradeFirm* TradeTown::firm(int id) { for (TradeFirm& f : firms) if (f.id == id) return &f; return nullptr; }
Cents TradeTown::asked(int id) const {
    const TradeSpot* s = sites.find(id);
    if (!s) return 0;
    for (const Deal& d : m_deals) if (d.id == id && d.until > m_day) return d.price;
    // An owner's idea of its worth goes up and down with his week.
    TradeRand r(tradeMix((uint32_t)id * 977u + (uint32_t)((m_day + id) / 7) * 31u));
    return shareOf(s->isFlat ? s->flat.price : s->site.price, (double)r.in(.94f, 1.14f) * market.index()) / 1000 * 1000;
}
void TradeTown::agree(int id, Cents c, int days) {
    m_deals.erase(std::remove_if(m_deals.begin(), m_deals.end(), [&](const Deal& k) { return k.id == id; }), m_deals.end());
    m_deals.push_back({ id, c, m_day + days });
}
const char* TradeTown::cannotBuy(int id) const {
    const TradeSpot* s = sites.find(id);
    if (!s) return "There is nothing here to be had.";
    if (owns(id)) return "It is yours already.";
    if (!s->isFlat && (int)firms.size() >= kFirmsMost) return "Eight businesses are as many as one head can hold.";
    return nullptr;
}
bool TradeTown::buy(int id, Cents loan) {
    if (cannotBuy(id)) return false;
    const TradeSpot& s = *sites.find(id);
    const Cents price = asked(id);
    loan = std::min(std::max<Cents>(loan, 0), price);
    const LoanKind k = s.isFlat ? LoanKind::Mortgage : LoanKind::Business;
    const int weeks = s.isFlat ? 104 : 52;
    if (wealth() + loan < price) return false;
    if (loan > 0 && !bank.borrow(k, loan, weeks, weekly(), price, id)) return false;
    if (!pay(price, s.name())) { if (loan > 0) { bank.take(loan, "Loan returned"); bank.forget(id); } return false; }
    if (s.isFlat) flats.buy(s.flat, m_day, price, rand);
    else {
        TradeFirm f;
        f.begin(s.site, m_day);
        f.id = id; f.paidFor = price;
        f.box = 5000;                                  // what was in the drawer
        firms.push_back(f);
        // Somebody comes with the place, who knows where things are.
        Worker w = makeWorker(rand.next(), f.info().role, m_day, .45f);
        w.id = hands.nextId(); w.shift = f.open < 14 ? Shift::Morning : Shift::Evening; w.since = m_day - 30;
        firms.back().staff.push_back(w);
        // The shelves are not bare either.
        TradeFirm& n = firms.back();
        for (int g = 0; g < kGoods; ++g) n.pantry[g] = n.needs((Good)g) * .8f;
    }
    m_deals.erase(std::remove_if(m_deals.begin(), m_deals.end(), [&](const Deal& d) { return d.id == id; }), m_deals.end());
    say(id, false, s.name() + " is yours.");
    return true;
}
Cents TradeTown::worth(int id) const {
    if (const TradeFirm* f = firm(id)) return f->value(market);
    const Flat* f = flats.find(id);
    const TradeSpot* s = sites.find(id);
    return f && s ? TradeFlats::value(s->flat, *f, market.index()) : 0;
}
bool TradeTown::sell(int id) {
    const TradeSpot* s = sites.find(id);
    if (!s || !owns(id)) return false;
    const Cents v = shareOf(worth(id), .94);           // the man who writes the contract takes his part
    const Cents paid = s->isFlat ? flats.find(id)->paidFor : firm(id)->paidFor;
    const Cents debt = bank.owedOn(id);
    if (v < debt && wealth() + v < debt) return false;
    if (TradeFirm* f = firm(id)) { if (f->box > 0) bank.receive(f->box, s->name() + ": the drawer"); if (f->owed > 0) bank.take(f->owed, s->name() + ": back rent"); }
    bank.receive(v, s->name() + " sold");
    if (debt > 0) { bank.take(debt, "Loan on " + s->name()); bank.forget(id); }
    if (v > paid) tax.gained(v - paid);
    lose(id, s->name() + " is sold for " + tradeMoney(v) + ".");
    return true;
}
void TradeTown::lose(int id, const std::string& why) {
    if (ownerAt == id) ownerAt = -1;
    flats.drop(id);
    for (size_t i = 0; i < firms.size(); ++i) if (firms[i].id == id) { for (Worker& w : firms[i].staff) hands.back(w); firms.erase(firms.begin() + (std::ptrdiff_t)i); break; }
    if (!why.empty()) say(-1, false, why);
}
Cents TradeTown::weekly() const {
    double c = 0;
    for (const TradeFirm& f : firms) c += 700.0 * std::max(0.0f, f.trailProfit.mean(14));
    for (const Flat& f : flats.all()) if (f.let() && f.who.behind < 2) c += (double)f.who.offer * .8;
    return (Cents)c + 20000;                            // and what he will earn with his hands
}
Cents TradeTown::owned() const {
    Cents c = pocket() + bank.balance() + bank.savings() - bank.owed();
    for (const Bond& b : bank.bonds()) c += b.sum;
    for (const TradeFirm& f : firms) c += f.value(market) + f.box - f.owed;
    for (const Flat& f : flats.all()) c += worth(f.id);
    return c;
}

// ================================ running it ==================================
int TradeTown::freeSpot(const TradeFirm& f, Shift s) const {
    int n = 0;
    for (const Worker& w : f.staff) n += w.shift == s && w.role == f.info().role;
    return f.info().most - n;
}
bool TradeTown::hire(int id, int hand, Shift s) {
    TradeFirm* f = firm(id);
    if (!f || f->staff.size() >= 20) return false;
    for (const Worker& w : hands.all()) if (w.id == hand && w.role == f->info().role && freeSpot(*f, s) <= 0) return false;
    Worker w;
    if (!hands.take(hand, w)) return false;
    w.since = m_day; w.shift = s; w.asked = m_day; w.unpaid = 0;
    // Two who work the same hours do not take the same day off, if it can be helped.
    for (const Worker& k : f->staff) if (k.shift == s && k.off == w.off) { w.off = (w.off + 2) % 7; break; }
    f->staff.push_back(w);
    say(id, false, w.name() + " starts at " + f->name + " tomorrow.", false);
    return true;
}
bool TradeTown::fire(int id, int worker) {
    TradeFirm* f = firm(id);
    if (!f) return false;
    for (size_t i = 0; i < f->staff.size(); ++i) {
        if (f->staff[i].id != worker) continue;
        const Worker w = f->staff[i];
        f->staff.erase(f->staff.begin() + (std::ptrdiff_t)i);
        // A week's wages, and the others have seen it.
        f->spend(bank, w.wage * std::min(6, w.days(m_day) / 5 + w.unpaid), Cost::Wages, "last wages");
        if (w.taken == 0) for (Worker& k : f->staff) k.mood = std::max(0.0f, k.mood - .06f);
        return true;
    }
    return false;
}
bool TradeTown::gear(int id, int which) {
    TradeFirm* f = firm(id);
    if (!f || which < 0 || which >= (int)firmGear(f->kind).size() || f->has(which)) return false;
    const Gear& g = firmGear(f->kind)[(size_t)which];
    if (!pay(shareOf(g.cents, market.index()), f->name + ": " + g.name)) return false;
    f->gear |= 1u << which;
    const std::vector<Ware>& w = firmWares(f->kind);
    for (int i = 0; i < (int)w.size(); ++i) if (w[(size_t)i].needs == which) f->sells[i] = true;
    return true;
}
bool TradeTown::unit(int id) {
    TradeFirm* f = firm(id);
    if (!f || !f->info().units || f->units >= f->info().unitsMost || !pay(shareOf(f->info().unitCents, market.index()), f->name + ": one more " + f->info().unit)) return false;
    ++f->units;
    return true;
}
Cents TradeTown::serviceCost(const TradeFirm& f) const {
    Cents all = f.site.price / 30 + (Cents)f.units * f.info().unitCents / 12;
    for (int i = 0; i < (int)firmGear(f.kind).size(); ++i) if (f.has(i)) all += firmGear(f.kind)[(size_t)i].cents / 14;
    return std::max<Cents>(500, shareOf(all, 1.0 - f.fit) * (f.kind == FirmKind::Garage ? 1 : 2));      // mechanics mend their own
}
bool TradeTown::service(int id) {
    TradeFirm* f = firm(id);
    if (!f || f->fit > .97f || !f->spend(bank, serviceCost(*f), Cost::Repairs, "service")) return false;
    f->fit = 1; f->clean = std::max(f->clean, .9f);
    return true;
}
Cents TradeTown::leafletCost(int size) { static const Cents c[] = { 1500, 6000, 20000 }; return c[std::min(std::max(size, 0), 2)]; }
bool TradeTown::leaflets(int id, int size) {
    TradeFirm* f = firm(id);
    if (!f || !f->spend(bank, leafletCost(size), Cost::Adverts, "leaflets")) return false;
    static const float to[] = { .15f, .35f, .65f };
    f->advert = std::min(1.0f, std::max(f->advert, to[std::min(std::max(size, 0), 2)]) + .05f);
    return true;
}

void TradeTown::say(int id, bool bad, const std::string& t, bool loud) {
    if (t.empty()) return;
    TownWord w; w.day = m_day; w.firm = id; w.bad = bad; w.loud = loud; w.text = t;
    m_words.push_back(w);
    if (m_words.size() > 40) m_words.erase(m_words.begin());
    m_log.push_back(w);
    if ((int)m_log.size() > kLog) m_log.erase(m_log.begin());
}

// ================================ kept ========================================
std::string TradeTown::save() {
    TradeWriter w;
    w.line("trade").num(1).num(m_day).num(m_hour).num(m_change).num(rand.s).real(m_warm, 2).real(m_wet, 3).real(m_white, 3).num(m_seen);
    market.save(w); shelves.save(w); bank.save(w); tax.save(w); hands.save(w); flats.save(w);
    for (const TradeFirm& f : firms) f.save(w);
    for (const Deal& d : m_deals) w.line("agreed").num(d.id).num(d.price).num(d.until);
    for (const TradeNews& n : m_papers) { w.line("paper").num(n.day).rest(n.head); if (!n.body.empty()) w.line("body").rest(n.body); }
    for (const TownWord& k : m_log) w.line("said").num(k.day).num(k.firm).num(k.bad).num(k.loud).rest(k.text);
    if (keeper) keeper->save(w);
    return w.text();
}
void TradeTown::load(const std::string& text) {
    TradeReader r(text);
    while (r.next()) {
        if (r.is("trade")) {
            r.num(1, 1000);
            m_day = (int)r.num(-1, 1000000, -1); m_hour = (int)r.num(0, 23); m_change = r.num(-kMostCents, kMostCents); rand.s = (uint32_t)r.num(1, 0xffffffffll, 1);
            m_warm = r.real(-2000, 2000); m_wet = r.real(0, 48); m_white = r.real(0, 48); m_seen = (int)r.num(0, 48);
        } else if (r.is("firm")) {
            TradeFirm f;
            if (f.take(r) && !firm(f.id) && (int)firms.size() < kFirmsMost) {
                // The ground is the city's as it is built now; what was agreed about it stays.
                if (const TradeSpot* s = sites.find(f.id); s && !s->isFlat && s->site.kind == f.kind) {
                    const Cents rent = f.site.rent;
                    f.site = s->site; f.site.rent = rent;
                    firms.push_back(f);
                }
            }
        } else if (r.is("agreed")) { Deal d; d.id = (int)r.num(0, 100000); d.price = r.num(1, kMostCents, 1); d.until = (int)r.num(0, 1000000); if (m_deals.size() < 64) m_deals.push_back(d); }
        else if (r.is("paper")) { TradeNews n; n.day = (int)r.num(0, 1000000); n.head = r.rest(); if (m_papers.size() < 40) m_papers.push_back(n); }
        else if (r.is("body")) { if (!m_papers.empty()) m_papers.back().body = r.rest(); }
        else if (r.is("said")) { TownWord k; k.day = (int)r.num(0, 1000000); k.firm = (int)r.num(-1, 100000, -1); k.bad = r.flag(); k.loud = r.flag(); k.text = r.rest(); if ((int)m_log.size() < kLog) m_log.push_back(k); }
        else if (market.take(r) || shelves.take(r) || bank.take(r) || tax.take(r) || hands.load(r) || flats.take(r)) {}
        else if (keeper) keeper->take(r);
    }
    for (const TradeFirm& f : firms) for (const Worker& w : f.staff) hands.atLeast(w.id);
}

} // namespace pm
