// TradeDeals.cpp - see TradeDeals.h.
#include "TradeDeals.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {

// ================================ talking =====================================
void TradeHaggle::begin(Cents asked, float soft, bool fault, uint32_t seed) {
    *this = TradeHaggle();
    m_r = TradeRand(seed);
    m_state = Talking;
    m_first = m_ask = asked;
    m_floor = shareOf(asked, m_r.in(.80f, .93f) - .06f * soft);
    m_patience = .75f + .25f * soft;
    m_fault = fault;
    m_said = "\"" + tradeMoney(asked) + ". And I am being kind.\"";
}
bool TradeHaggle::can(HaggleMove m) const {
    if (m_state != Talking) return false;
    if (m == HaggleMove::Fault && !m_fault) return false;
    return m == HaggleMove::Offer || !(m_used >> (int)m & 1u);
}
Cents TradeHaggle::offerFor(int k) const {
    static const float to[3] = { .74f, .85f, .94f };
    const Cents step = m_ask > 100000 ? 1000 : m_ask > 10000 ? 500 : 100;
    Cents c = shareOf(m_ask, to[std::min(std::max(k, 0), 2)]) / step * step;
    if (m_last > 0) c = std::max(c, std::min(m_ask - 1, m_last + (m_ask - m_last) * (k + 1) / 5 / step * step));       // nobody goes back below what he has said
    return std::max(step, c);
}
void TradeHaggle::cool(float d, const char* gone) {
    m_patience -= d;
    if (m_patience > 0) return;
    m_patience = 0; m_state = Gone; m_said = gone;
}
void TradeHaggle::offer(Cents c) {
    if (m_state != Talking || c <= 0) return;
    if (c >= m_ask) { m_state = Agreed; m_said = "\"Done.\" He says it before you have finished."; return; }
    if (c < m_last) { cool(.25f, "\"You are going the wrong way,\" he says, and turns to somebody else."); if (m_state == Talking) m_said = "\"You are going the wrong way.\""; return; }
    m_last = c;
    if (c >= m_floor && (c >= shareOf(m_ask, .97) || m_r.chance(.30f + 1.8f * (float)(c - m_floor) / (float)std::max<Cents>(1, m_ask)))) { m_ask = c; m_state = Agreed; m_said = "He looks at the ceiling, then at you. \"Done.\""; return; }
    if (c < shareOf(m_floor, .82)) {
        cool(.34f, "\"I have work to do,\" he says. The talk is over.");
        if (m_state == Talking) m_said = m_r.chance(.5f) ? "\"For that I can give you a photograph of it.\"" : "He laughs, and calls his wife, so that she can laugh too.";
        return;
    }
    // Some way toward the middle, less each time.
    const Cents was = m_ask;
    m_ask = std::max(m_floor, m_ask - shareOf(m_ask - c, m_r.in(.22f, .42f) * (.5f + .5f * m_patience)));
    cool(.17f, "\"No. No, that is it. Good day.\"");
    if (m_state != Talking) return;
    m_said = m_ask == was || m_ask == m_floor ? "\"" + tradeMoney(m_ask) + ". There is nothing under that but the floor.\"" : "\"" + tradeMoney(m_ask) + ", because it is " + tradeWeekday(m_r.dice(7)) + ".\"";
}
void TradeHaggle::move(HaggleMove m) {
    if (!can(m) || m == HaggleMove::Offer) return;
    m_used |= 1u << (int)m;
    auto down = [&](float share) { m_floor = shareOf(m_floor, 1.0 - share * .5); m_ask = std::max(m_floor, shareOf(m_ask, 1.0 - share)); };
    switch (m) {
    case HaggleMove::Fault: down(m_r.in(.04f, .08f)); cool(.05f, "\"Then do not buy it.\""); if (m_state == Talking) m_said = "He bends down, looks at it for the first time in years, and stays down there. \"" + tradeMoney(m_ask) + ".\""; break;
    case HaggleMove::Cash: down(m_r.in(.03f, .06f)); m_said = "You put some of it on the table. He tries not to look at it. \"" + tradeMoney(m_ask) + ".\""; break;
    case HaggleMove::Praise: m_patience = std::min(1.0f, m_patience + .22f); m_said = "\"My father built that,\" he says, and forgets for a moment that he is selling."; break;
    default:
        // The door: it is good once, and only when he wants to sell at all.
        if (m_r.chance(.35f + .4f * m_patience)) { down(m_r.in(.05f, .10f)); m_said = "You are half out of the door. \"" + tradeMoney(m_ask) + "!\" he calls. \"Close it, there is a draught.\""; }
        else { m_state = Gone; m_said = "You are out of the door. Nobody calls."; }
    }
}

// ================================ bidding =====================================
namespace {
struct CurioKind { const char* name; const char* real; const char* fake; int dollars; float odds; };
const CurioKind kCurio[] = {
    { "A sea painting with a small boat", "The small boat is by Verhaeren, and so is the rest.", "The small boat was added later, with a felt pen.", 900, .30f },
    { "A clock that runs backwards", "Made for a judge in 1788, who hated sentencing.", "It is a clock that has been put together wrong.", 420, .45f },
    { "A captain's telescope", "It was on the Marigold when she did not come back.", "It was in a school play.", 300, .50f },
    { "A stuffed bear, one arm up", "Shot by nobody: it died of old age in a circus, famous.", "It is two smaller bears.", 520, .55f },
    { "A baseball, signed", "Signed by the whole team, in the year they lost everything.", "Signed by the whole team, in one hand.", 360, .35f },
    { "A tin robot, boxed", "The first one off the line. The man who painted it wrote his name inside.", "The box is worth something.", 260, .55f },
    { "A violin with a crack", "The crack is from 1801. So is the violin.", "The crack is the oldest thing about it.", 1500, .22f },
    { "A neon sign: EAT", "From the first all-night counter on the island.", "From a film about it.", 340, .60f },
    { "A map with a sea where Queens is", "The surveyor was drunk, and there are only four copies.", "There are a great many copies.", 480, .40f },
    { "A lady's portrait, very stern", "She is a Rockwell of the banks, painted twice and paid for once.", "She is nobody. She looks as if she knew.", 700, .35f },
    { "A jukebox without its records", "The man who built it only built nine.", "It is a cupboard with lights.", 620, .50f },
    { "A mayor's hat", "There is a bullet hole, and it matches.", "There is a moth hole, and it matches.", 240, .50f },
};
constexpr int kCurios = (int)(sizeof kCurio / sizeof kCurio[0]);
const char* const kBidder[5] = { "You", "a lady in green", "a dealer with a pipe", "a man on the telephone", "somebody at the back" };
}
const char* TradeAuction::bidder(int i) { return kBidder[std::min(std::max(i, 0), 4)]; }
bool  Curio::real() const { return TradeRand(tradeMix(seed + 3u)).chance(kCurio[kind % kCurios].odds); }
std::string Curio::name() const { return kCurio[kind % kCurios].name; }
std::string Curio::story() const { return !known ? "Nobody has had a proper look at it." : real() ? kCurio[kind % kCurios].real : kCurio[kind % kCurios].fake; }
Cents Curio::guess() const { return dollars(kCurio[kind % kCurios].dollars * TradeRand(tradeMix(seed + 9u)).in(.8f, 1.25f)) / 1000 * 1000; }
Cents Curio::worth() const { TradeRand r(tradeMix(seed + 21u)); return dollars(kCurio[kind % kCurios].dollars * (real() ? r.in(1.7f, 3.2f) : r.in(.12f, .35f))); }

void TradeAuction::gather(TradeTown& t) {
    int d = t.day();
    while (!dayOf(d) || m_done == d) ++d;
    if (m_day == d && !m_lots.empty()) return;
    m_day = d; m_lots.clear();
    TradeRand r(tradeMix((uint32_t)d * 131u + 17u + t.rand.s % 97u));
    int was = -1;
    for (int i = 0; i < kLots; ++i) {
        Lot l;
        if (i == 2 || i == 4) {                        // a crate or a ton of something, off a ship nobody came for
            static const Good what[] = { Good::Coffee, Good::Spirits, Good::Radios, Good::Tyres, Good::Tobacco, Good::Tins, Good::Wine, Good::Parts, Good::Sugar };
            l.what = Lot::Goods; l.good = what[r.dice(9)];
            const GoodInfo& g = goodInfo(l.good);
            l.units = std::floor((float)r.in(180, 520) * 100.0f / (float)g.cents) + 1;
            l.guess = shareOf(t.market.price(l.good), l.units * r.in(.70f, .95f)) / 500 * 500;
            l.name = tradeCount(l.units) + " " + g.unit + (l.units > 1.5f && g.unit[std::strlen(g.unit) - 1] != 'n' && std::strcmp(g.unit, "lb") ? std::strcmp(g.unit, "box") ? "s" : "es" : "") + " of " + g.name; l.line = "Unclaimed freight, sold as it stands. What does not go into your own stores is sold on by the house.";
        } else if (i == kLots - 1 && r.chance(.45f)) {
            std::vector<int> free;
            for (const TradeSpot& s : t.sites.all()) if (!t.owns(s.id())) free.push_back(s.id());
            if (!free.empty()) {
                l.what = Lot::Place; l.place = free[(size_t)r.dice((int)free.size())];
                const TradeSpot* s = t.sites.find(l.place);
                l.name = s->name(); l.line = "By order of the bank. The last owner is said to be in Portugal.";
                l.guess = shareOf(s->isFlat ? s->flat.price : s->site.price, .85) / 1000 * 1000;
            }
        }
        if (l.name.empty()) {
            l.what = Lot::Thing; l.curio.seed = r.next() | 1u;
            do l.curio.kind = r.dice(kCurios); while (l.curio.kind == was);
            was = l.curio.kind; l.name = l.curio.name(); l.guess = l.curio.guess(); l.line = "From the house of a gentleman. The house does not say which gentleman.";
        }
        m_lots.push_back(l);
    }
}
void TradeAuction::sit(int day) { if (m_lots.empty() || m_day != day || m_done == day) return; m_on = true; m_at = -1; m_left = 0; m_won = 0; m_leader = -1; m_said = "\"Sit down, please. Yes, there.\""; m_bid = 0; m_left = 2.5f; }
Cents TradeAuction::next() const {
    if (m_at < 0) return 0;
    const Cents step = m_bid >= 200000 ? 10000 : m_bid >= 50000 ? 5000 : m_bid >= 10000 ? 1000 : 500;
    return m_leader < 0 ? m_bid : m_bid + step;
}
void TradeAuction::next_(TradeTown& t) {
    ++m_at;
    if (m_at >= (int)m_lots.size()) { m_on = false; m_done = m_day; m_said = "\"That was all. Mind the step.\""; m_lots.clear(); return; }
    const Lot& l = m_lots[(size_t)m_at];
    m_leader = -1; m_calls = 0; m_left = 9; m_think = 1.6f;
    m_bid = std::max<Cents>(500, shareOf(l.guess, .4) / 500 * 500);
    // Some of them know more than the catalogue does; two out of four do not want it at all.
    const double truth = l.what == Lot::Thing ? (double)l.curio.worth() / (double)std::max<Cents>(1, l.guess) : l.what == Lot::Goods ? 1.05 : 1.0;
    for (int i = 1; i < 5; ++i) { const double knows = i == 2 ? .55 : .12; m_limit[i] = t.rand.chance(.48f) ? shareOf(l.guess, (1.0 - knows + knows * truth) * t.rand.in(.55f, 1.12f)) : 0; }
    m_said = "\"Lot " + std::to_string(m_at + 1) + ". " + l.name + ". Who gives me " + tradeMoney(m_bid) + "?\"";
}
bool TradeAuction::raise(TradeTown& t) {
    if (!m_on || m_at < 0 || m_leader == 0) return false;
    const Cents c = next();
    if (t.wealth() < c) { m_said = "You count under the table. It is not enough."; return false; }
    m_bid = c; m_leader = 0; m_calls = 0; m_left = 6; m_think = t.rand.in(.9f, 2.6f);
    m_said = "\"" + tradeMoney(c) + ", there, thank you.\"";
    return true;
}
void TradeAuction::update(float dt, TradeTown& t) {
    if (!m_on) return;
    m_left -= dt; m_think -= dt;
    if (m_at < 0) { if (m_left <= 0) next_(t); return; }
    if (m_think <= 0) {
        // One of those who would still go so high puts a hand up.
        int who = 0; const Cents c = next();
        for (int go = 0, i = 1 + t.rand.dice(4); go < 4 && !who; ++go, i = i % 4 + 1) if (i != m_leader && m_limit[i] >= c) who = i;
        if (who) { m_bid = c; m_leader = who; m_calls = 0; m_left = 6; m_said = "\"" + tradeMoney(c) + ", " + kBidder[who] + ".\""; }
        m_think = t.rand.in(1.1f, 3.2f);
    }
    if (m_left <= 4 && m_calls == 0 && m_leader >= 0) { m_calls = 1; m_said = "\"" + tradeMoney(m_bid) + ". Once.\""; }
    if (m_left <= 2 && m_calls == 1) { m_calls = 2; m_said = "\"Twice.\""; }
    if (m_left > 0) return;
    if (m_leader == 0) {
        const Lot l = m_lots[(size_t)m_at];
        const bool place = l.what == Lot::Place && t.cannotBuy(l.place);
        if (!place && (l.what == Lot::Place ? t.wealth() >= m_bid : t.pay(m_bid, "Auction: " + l.name))) {
            ++m_won;
            if (l.what == Lot::Thing) { Curio c = l.curio; c.paid = m_bid; c.since = t.day(); m_got.push_back(c); }
            else if (l.what == Lot::Goods) {
                // As much as there is room for in the businesses that use it; the rest goes to a dealer.
                float n = l.units;
                for (TradeFirm& f : t.firms) if (const float a = f.needs(l.good); a > 0) { const float in = std::min(n, a * 12.0f); f.pantry[(int)l.good] += in; f.age[(int)l.good] = 0; n -= in; }
                if (n > 0) t.bank.receive(t.market.sell(l.good, n), "Freight sold on");
            } else { t.agree(l.place, m_bid, 1); if (!t.buy(l.place, 0)) --m_won; }
            t.say(-1, false, l.name + " is yours, for " + tradeMoney(m_bid) + ".");
        }
        m_said = "The hammer. \"Sold. To you.\"";
    } else m_said = m_leader > 0 ? std::string("The hammer. \"Sold, to ") + kBidder[m_leader] + ".\"" : "\"Nobody? Nobody. It goes back into the dark.\"";
    const std::string keep = m_said;
    if (m_at + 1 < (int)m_lots.size()) { next_(t); m_said = keep + " " + m_said; } else { next_(t); m_said = keep + " " + m_said; }
}
void curioWrite(TradeWriter& w, const Curio& c) { w.num(c.seed).num(c.kind).num(c.paid).num(c.since).num(c.shownAt).num(c.known); }
Curio curioRead(TradeReader& r) { Curio c; c.seed = (uint32_t)r.num(0, 0xffffffffll); c.kind = (int)r.num(0, kCurios - 1); c.paid = r.num(0, kMostCents); c.since = (int)r.num(0, 1000000); c.shownAt = (int)r.num(0, 100000); c.known = r.flag(); return c; }
void TradeAuction::save(TradeWriter& w) const {
    w.line("auction").num(m_day).num(m_done);
    for (const Lot& l : m_lots) { w.line("lot").num((int)l.what).num(l.guess).num((int)l.good).real(l.units, 1).num(l.place); curioWrite(w, l.curio); w.line("lot.name").rest(l.name); w.line("lot.line").rest(l.line); }
}
bool TradeAuction::take(TradeReader& r) {
    if (r.is("auction")) { *this = TradeAuction(); m_day = (int)r.num(-1, 1000000, -1); m_done = (int)r.num(-1, 1000000, -1); return true; }
    if (r.is("lot")) { Lot l; l.what = (Lot::What)r.num(0, 2); l.guess = r.num(100, kMostCents, 100); l.good = (Good)r.num(0, kGoods); l.units = (float)r.real(0, 1e6); l.place = (int)r.num(0, 100000); l.curio = curioRead(r); if (l.what == Lot::Goods && l.good == Good::Count) l.what = Lot::Thing; if (l.what == Lot::Thing && !l.curio.seed) l.curio.seed = 1; if (m_lots.size() < (size_t)kLots) m_lots.push_back(l); return true; }
    if (r.is("lot.name")) { if (!m_lots.empty()) m_lots.back().name = r.rest(); return true; }
    if (r.is("lot.line")) { if (!m_lots.empty()) m_lots.back().line = r.rest(); return true; }
    return false;
}

// ================================ signing =====================================
namespace {
const char* const kWho[] = { "the Hotel Marchetti", "St. Barnabas Hospital", "the Harbour Works canteen", "the Lantern's night desk", "the Opera, back door", "Local 41, the riggers", "the Ferry Company", "P.S. 118", "the Court House", "Haddad & Daughters" };
}
Cents TradeContracts::costToday(const TradeTown& t, const Contract& c) const {
    const TradeFirm* f = t.firm(c.firm);
    if (!f || c.ware < 0 || c.ware >= (int)firmWares(f->kind).size()) return 0;
    const Recipe& r = firmWares(f->kind)[(size_t)c.ware].of;
    double s = 0;
    for (int i = 0; i < r.parts(); ++i) s += (double)t.market.price(r.part[i].good) * r.part[i].amount * f->deal[(int)r.part[i].good];
    return (Cents)(s + .5);
}
void TradeContracts::day(TradeTown& t, std::vector<TownWord>& out) {
    auto say = [&](int firm, bool bad, const std::string& s) { TownWord w; w.day = t.day(); w.firm = firm; w.bad = bad; w.text = s; out.push_back(w); };
    for (size_t i = 0; i < m_all.size();) {
        Contract& c = m_all[i];
        TradeFirm* f = t.firm(c.firm);
        if (!f || (!c.signed_ && t.day() - c.offered > 6)) { m_all.erase(m_all.begin() + (std::ptrdiff_t)i); continue; }
        if (!c.signed_) { ++i; continue; }
        const std::vector<Ware>& ws = firmWares(f->kind);
        const Ware& w = ws[(size_t)std::min(std::max(c.ware, 0), (int)ws.size() - 1)];
        // Out of the stores where there is something, the rest bought at today's price; and somebody has to have made it.
        const bool can = f->sealed < t.day() && !f->staff.empty();
        Cents bought = 0;
        if (can) for (int k = 0; k < w.of.parts(); ++k) {
            const Good g = w.of.part[k].good; const float want = w.of.part[k].amount * (float)c.aDay;
            const float have = std::min(want, f->pantry[(int)g]);
            f->pantry[(int)g] -= have;
            if (want > have) bought += shareOf(t.market.buy(g, want - have), f->deal[(int)g]);
        }
        --c.left;
        if (can && (bought <= 0 || f->spend(t.bank, bought, Cost::Goods, "for " + c.with))) {
            const Cents in = c.each * c.aDay;
            f->today.sales += in; f->box += in; c.got += in; c.spent += bought;
        } else {
            ++c.missed;
            f->spend(t.bank, c.penalty / 10, Cost::Other, "late for " + c.with);
            say(c.firm, true, "Nothing went out to " + c.with + " today. They have kept back " + tradeMoney(c.penalty / 10) + ".");
        }
        if (c.missed >= 4) { t.bank.take(c.penalty, "Broken contract: " + c.with); f->fame = std::max(.02f, f->fame - .05f); say(c.firm, true, c.with + " has torn up the contract with " + f->name + ", and wants " + tradeMoney(c.penalty) + "."); m_all.erase(m_all.begin() + (std::ptrdiff_t)i); continue; }
        if (c.left <= 0) { f->fame = std::min(1.0f, f->fame + .02f); say(c.firm, false, "The contract with " + c.with + " has run its time. It brought " + tradeMoney(c.got - c.spent) + " after the goods bought for it."); m_all.erase(m_all.begin() + (std::ptrdiff_t)i); continue; }
        ++i;
    }
    // Somebody asks, now and then, of a place that has a name.
    if (t.firms.empty() || m_all.size() >= 6) return;
    TradeFirm& f = t.firms[(size_t)t.rand.dice((int)t.firms.size())];
    if (!t.rand.chance(.07f + .12f * f.fame) || f.since + 6 > t.day()) return;
    for (const Contract& c : m_all) if (c.firm == f.id && !c.signed_) return;
    const std::vector<Ware>& ws = firmWares(f.kind);
    Contract c;
    c.firm = f.id; c.ware = t.rand.dice((int)ws.size());
    if (!f.sells[c.ware] || ws[(size_t)c.ware].of.parts() == 0) return;
    c.id = m_next++; c.with = kWho[t.rand.dice(10)]; c.offered = t.day();
    const Cents usual = f.usual(c.ware), cost = costToday(t, c);
    // By the dozen it is cheaper than over the counter, but nobody has to be waited for.
    c.each = std::max(shareOf(cost, 1.12), shareOf(cost + (usual - cost) * 30 / 100, t.rand.in(.88f, 1.12f)));
    c.aDay = std::max(1, (int)(t.rand.in(4000, 15000) / (float)std::max<Cents>(1, c.each)));
    c.days = c.left = 7 * (2 + t.rand.dice(7)); c.penalty = shareOf(c.each, c.aDay * 6);
    m_all.push_back(c);
    say(f.id, false, c.with + " would like " + std::to_string(c.aDay) + " " + ws[(size_t)c.ware].name + " a day from " + f.name + ". The paper lies on the desk.");
}
bool TradeContracts::sign(int id) { for (Contract& c : m_all) if (c.id == id && !c.signed_) return c.signed_ = true; return false; }
bool TradeContracts::drop(TradeTown& t, int id) {
    for (size_t i = 0; i < m_all.size(); ++i) if (m_all[i].id == id) { if (m_all[i].signed_ && !t.pay(m_all[i].penalty, "Out of the contract with " + m_all[i].with)) return false; m_all.erase(m_all.begin() + (std::ptrdiff_t)i); return true; }
    return false;
}
void TradeContracts::save(TradeWriter& w) const { for (const Contract& c : m_all) { w.line("contract").num(c.id).num(c.firm).num(c.ware).num(c.aDay).num(c.days).num(c.left).num(c.missed).num(c.offered).num(c.each).num(c.penalty).num(c.got).num(c.spent).num(c.signed_).rest(c.with); } }
bool TradeContracts::take(TradeReader& r) {
    if (!r.is("contract")) return false;
    Contract c;
    c.id = (int)r.num(1, 1000000000, 1); c.firm = (int)r.num(0, 100000); c.ware = (int)r.num(0, kWaresMost - 1); c.aDay = (int)r.num(1, 100000, 1); c.days = (int)r.num(1, 1000, 1); c.left = (int)r.num(1, 1000, 1); c.missed = (int)r.num(0, 10); c.offered = (int)r.num(0, 1000000);
    c.each = r.num(1, 10000000, 1); c.penalty = r.num(0, kMostCents); c.got = r.num(0, kMostCents); c.spent = r.num(0, kMostCents); c.signed_ = r.flag(); c.with = r.rest();
    m_next = std::max(m_next, c.id + 1);
    if (m_all.size() < 8) m_all.push_back(c);
    return true;
}

} // namespace pm
