// Trade.cpp - see Trade.h.
#include "Trade.h"
#include "../world/LandHeight.h"
#include "Shops.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {

void Trade::init(IncidentGround* ground, const NyDetail* detail, uint32_t seed) {
    town.sites.init(ground, detail);
    town.shelves.clear();
    m_hasBank = m_hasHouse = m_hasEnquiry = false;
    if (detail) for (const NyPlace& p : detail->places) {
        const Vec3 up(0, Land::floorAt(p.pos.x, p.pos.z), 0);      // relief: the player stands before these
        if (p.use == NyUse::Shop && p.id >= 0 && p.id < (int)ShopKind::Count) town.shelves.add((ShopKind)p.id, p.name);
        if (!m_hasBank && std::strstr(p.name, "teller's window")) { m_bank = p.pos + up; m_hasBank = true; }
        if (!m_hasEnquiry && std::strstr(p.name, "enquiry window")) { m_enquiry = p.pos + up; m_hasEnquiry = true; }
        if (!m_hasHouse && std::strstr(p.name, "Deliver the horse")) { m_house = p.pos + up; m_hasHouse = true; }
    }
    scene.init(ground, town.sites);
    reset(seed);
}
void Trade::reset(uint32_t seed) {
    m_seed = seed;
    town.reset(seed);
    town.listener = this; town.keeper = this;
    matters.reset(); auction = TradeAuction(); contracts = TradeContracts(); career = TradeCareer(); work = TradeWork(); curios.clear();
    m_notices.clear(); m_news.clear(); m_choices.clear(); m_task.clear(); m_out.clear(); m_papers = -1; m_known = false; m_open = TradePlace::None; m_lastTurn = -1;
}

// ================================ the clock ===================================
void Trade::hour(int, int) {}
void Trade::midnight(int) {
    m_out.clear();
    for (const StaffWord& s : town.takeStaff()) {
        const int firm = std::atoi(s.text.c_str());
        matters.begin(town, s.did == StaffDid::Caught ? "caught" : "wage", firm, s.sum, s.worker);
    }
    matters.day(town);
    std::vector<TownWord> w;
    contracts.day(town, w);
    for (const TownWord& k : w) town.say(k.firm, k.bad, k.text);
    // A thing worth looking at on the wall is a reason to come.
    for (Curio& c : curios) if (c.shownAt) {
        TradeFirm* f = town.firm(c.shownAt);
        if (!f) c.shownAt = 0;
        else if (f->sway < 1.18f) f->sway = std::min(1.18f, f->sway + .012f);
    }
    auction.gather(town);
    if (TradeAuction::dayOf(town.day() + 1) && !auction.lots().empty()) m_news.push_back({ town.day() + 1, "UNDER THE HAMMER TODAY", "Six lots at the auction house from two o'clock, among them: " + auction.lots()[0].name + ". Estimate " + tradeMoney(auction.lots()[0].guess) + ". The house gives no guarantee that it is what it says." });
}
void Trade::words() {
    for (const TownWord& w : town.takeWords()) if (w.loud) note(w.bad, w.text);
    const std::vector<TradeNews>& p = town.papers();
    // The drawer is trimmed at the front, so what is new is counted from the back, by the day.
    size_t fresh = 0;
    while (fresh < p.size() && p[p.size() - 1 - fresh].day > m_papers) ++fresh;
    for (size_t i = p.size() - fresh; i < p.size(); ++i) m_news.push_back(p[i]);
    if (!p.empty()) m_papers = p.back().day;
}

void Trade::update(const TradeFeed& f) {
    town.purse(f.cash);
    town.weather(f.degrees, f.rain, f.snow, f.events);
    m_hour = f.hour;
    if (!m_known) { m_known = true; if (town.day() < 0) { town.advance(f.day, f.hour); auction.gather(town); } }
    town.ownerAt = work.on() && work.own() ? work.site() : -1;
    if (town.ownerAt >= 0) if (const TradeFirm* k = town.firm(town.ownerAt)) town.ownerSkill = .5f + .5f * career.skill[(int)k->kind];
    town.advance(f.day, f.hour);

    // ---- a shift at the counter
    m_choices.clear(); m_task.clear(); m_taskLeft = -1;
    if (work.on()) {
        const TradeSpot* s = town.sites.find(work.site());
        const float far_ = s && s->placed ? lengthXZ(f.player - s->at) : 0;
        if (far_ > 7.0f || f.driving || f.busy) { note(true, "You have left the counter. The shift is over."); work.stop(); }
        else {
            if (!f.away) work.update(std::min(f.dt, .1f), f.choice);
            if (work.on() && work.number() > 0) {
                char b[64]; std::snprintf(b, sizeof b, "%d of %d   ", std::min(work.number(), TradeWork::kTurns), TradeWork::kTurns);
                if (work.between()) m_task = b + work.said();
                else {
                    m_task = b + work.turn().ask; m_taskLeft = std::max(0.0f, work.left());
                    for (int i = 0; i < work.turn().n; ++i) m_choices.push_back(work.turn().answer[i]);
                    if (m_lastTurn != work.number()) { m_lastTurn = work.number(); scene.say(work.site(), work.turn().who + ": " + work.turn().says, work.turn().time); }
                }
            } else if (work.on()) m_task = work.said();
        }
    }
    TradeWork::Done d;
    if (work.take(d)) {
        m_lastTurn = -1;
        std::string said;
        Cents c = career.finish(d, town.day(), said);
        if (d.own) { if (TradeFirm* k = town.firm(d.site)) k->sold(d.sales, d.served, d.right >= 8 ? .8f : d.right >= 5 ? .3f : -.4f); }
        town.give(c);
        char b[96]; std::snprintf(b, sizeof b, "%d of %d right. ", d.right, TradeWork::kTurns);
        note(d.right < 5, b + tradeMoney(c) + (d.own ? " in the jar" : " in your hand") + ". " + said);
    }

    // ---- what is here
    m_here = TradePlace::None; m_hereSite = 0;
    if (!f.driving && !f.busy && !f.away && !work.on()) {
        if (m_hasBank && lengthXZ(f.player - m_bank) < 1.5f && std::fabs(f.player.y - m_bank.y) < 1.2f) m_here = TradePlace::Bank;
        else if (m_hasEnquiry && lengthXZ(f.player - m_enquiry) < 1.5f && std::fabs(f.player.y - m_enquiry.y) < 1.2f) m_here = TradePlace::Bank;
        else if (m_hasHouse && lengthXZ(f.player - m_house) < 2.2f && std::fabs(f.player.y - m_house.y) < 1.5f && auction.open(town.day(), f.hour)) m_here = TradePlace::Auction;
        else if (const TradeSpot* s = town.sites.near_(f.player)) if (s->shop.empty()) { m_here = TradePlace::Site; m_hereSite = s->id(); }
        if (m_here != TradePlace::None && f.press) open(m_here, m_hereSite);
    }
    if (auction.sitting()) auction.update(std::min(f.dt, .1f), town);
    for (const Curio& c : auction.takeWon()) if (curios.size() < 40) curios.push_back(c);

    std::vector<int> wait;
    for (const Matter& m : matters.open()) wait.push_back(m.firm);
    if (!f.away) scene.update(f.dt, f.seconds, f.eye, town, work.on() ? work.site() : -1, wait);
    words();
}
bool Trade::offer(char* out, int n) const {
    if (m_here == TradePlace::None) return false;
    if (m_here == TradePlace::Bank) std::snprintf(out, (size_t)n, "F  the bank");
    else if (m_here == TradePlace::Auction) std::snprintf(out, (size_t)n, "F  sit down at the auction");
    else {
        const TradeSpot* s = town.sites.find(m_hereSite);
        if (!s) return false;
        const Matter* m = matters.at(m_hereSite);
        std::snprintf(out, (size_t)n, "F  %s: %s", s->name().c_str(), !town.owns(m_hereSite) ? (s->isFlat ? "a flat to be had" : "buy it, or work here") : m ? "somebody wants a word" : s->isFlat ? "your flat" : "your books");
    }
    return true;
}
bool Trade::wants(TradePlace& what, int& site) {
    if (m_open == TradePlace::None) return false;
    what = m_open; site = m_openSite; m_open = TradePlace::None;
    return true;
}

const char* Trade::startWork(int site) {
    const TradeSpot* s = town.sites.find(site);
    if (!s || s->isFlat) return "There is no counter here.";
    if (work.on()) return "One at a time.";
    const TradeFirm* f = town.firm(site);
    if (f) { if (f->sealed >= town.day()) return "The city has taped it shut."; if (!f->isOpen(town.day(), town.hour())) return "It is shut at this hour."; }
    else if (const char* no = career.refuses(town.day(), m_hour, s->site)) return no;
    work.begin(site, s->kind(), f != nullptr, career.skill[(int)s->kind()], town.rand.next());
    m_lastTurn = -1;
    return nullptr;
}
bool Trade::appraise(int i) {
    if (i < 0 || i >= (int)curios.size() || curios[(size_t)i].known || !town.pay(kLook, "Appraisal")) return false;
    curios[(size_t)i].known = true;
    return true;
}
bool Trade::consign(int i, Cents& got) {
    if (i < 0 || i >= (int)curios.size()) return false;
    const Curio c = curios[(size_t)i];
    // Unseen, the room believes about half of what the catalogue says of it.
    const double worth = c.known ? (double)c.worth() : .5 * (double)c.worth() + .32 * (double)c.guess();
    got = shareOf((Cents)worth, .85 * town.rand.in(.85f, 1.1f));
    town.bank.receive(got, c.name() + " sold");
    if (got > c.paid) town.tax.gained(got - c.paid);
    curios.erase(curios.begin() + i);
    return true;
}

void Trade::demo(const std::string& sites) {
    town.give(dollars(60000)); town.deposit(dollars(20000));
    for (size_t i = 0; i < sites.size();) {
        const size_t k = std::min(sites.find(',', i), sites.size());
        const int id = std::atoi(sites.substr(i, k - i).c_str());
        i = k + 1;
        if (!town.buy(id, 0)) continue;
        if (Flat* f = town.flats.find(id)) { for (int n = 0; n < 3 && !f->let(); ++n) town.flats.letTo(id, n, town.day(), town.rand); continue; }
        TradeFirm* f = town.firm(id);
        for (int n = 0; f && n < 2; ++n) {
            Worker w = makeWorker(town.rand.next(), f->info().role, town.day(), .7f);
            w.id = town.hands.nextId(); w.since = town.day() - 1; w.shift = n ? Shift::Evening : Shift::Morning;
            f->staff.push_back(w);
        }
        if (f) for (int n = 0; n < 3; ++n) town.gear(id, n);
    }
}

PhoneMoney Trade::phone() const {
    PhoneMoney m;
    auto whole = [](Cents c) { return (int)std::min<Cents>(std::max<Cents>(c / kDollar, -999999999), 999999999); };
    m.account = whole(town.bank.balance()); m.savings = whole(town.bank.savings()); m.owed = whole(town.bank.owed());
    m.friday = whole(town.bank.weeklyDue()); m.worth = whole(town.owned());
    const int day = std::max(0, town.day());
    if (town.tax.waiting()) m.tax = "A tax form waits at the bank, to be handed in by " + tradeDateText(town.tax.deadline()) + ".";
    else if (town.tax.audit().on) m.tax = "Somebody from the tax office would like to see you at the bank.";
    else if (!town.firms.empty() || !town.flats.all().empty()) m.tax = "Next tax form in " + std::to_string(std::max(0, town.tax.daysLeft(day))) + " days.";
    if (career.shifts) m.trade = std::string(workRankName(career.rank())) + ", " + std::to_string(career.shifts) + " shifts.";
    auto add = [&](int id, const std::string& name, const std::string& note, Cents left, bool bad) {
        PhoneMoney::Firm f; f.name = name; f.note = note; f.left = whole(left); f.bad = bad;
        if (matters.at(id)) { f.note = "Somebody wants a word"; f.bad = true; }
        m.firms.push_back(f);
    };
    for (const TradeFirm& f : town.firms) {
        const bool sealed = f.sealed >= day;
        add(f.id, f.name, sealed ? "Closed by the city" : f.shut ? "Shut" : f.staff.empty() ? "Nobody works there" : std::to_string(f.yesterday.served) + " served, " + std::to_string((int)f.staff.size()) + " on the books", f.yesterday.profit(), sealed || f.staff.empty());
    }
    for (const Flat& f : town.flats.all()) {
        const TradeSpot* s = town.sites.find(f.id);
        add(f.id, s ? s->name() : "A flat", f.let() ? f.who.name() + (f.who.behind ? ", behind with the rent" : "") : "Empty", f.let() ? f.who.offer / 7 : 0, f.who.behind > 0 || !f.let());
    }
    return m;
}

// ================================ kept ========================================
void Trade::save(TradeWriter& w) {
    matters.save(w); auction.save(w); contracts.save(w); career.save(w);
    for (const Curio& c : curios) { w.line("curio"); curioWrite(w, c); }
    w.line("read").num(m_papers);
}
bool Trade::take(TradeReader& r) {
    if (r.is("curio")) { const Curio c = curioRead(r); if (c.seed && curios.size() < 40) curios.push_back(c); return true; }
    if (r.is("read")) { m_papers = (int)r.num(-1, 1000000, -1); return true; }
    return matters.take(r) || auction.take(r) || contracts.take(r) || career.take(r);
}
std::string Trade::save() { return town.save(); }
bool Trade::load(const std::string& text) {
    reset(m_seed);
    if (text.compare(0, 5, "trade") != 0) return false;
    town.load(text);
    m_known = town.day() >= 0;
    town.takeWords();
    return true;
}

} // namespace pm
