// TradeFirm.cpp - the hours and nights of a business. See TradeFirm.h.
#include "TradeFirm.h"
#include "TradeBank.h"
#include "TradeTax.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
int   quarterOf(int hour) { return hour < 6 || hour >= 22 ? 0 : hour < 11 ? 1 : hour < 17 ? 2 : 3; }
float gearSum(const TradeFirm& f, float Gear::* what) {
    float s = 0;
    const std::vector<Gear>& g = firmGear(f.kind);
    for (int i = 0; i < (int)g.size(); ++i) if (f.has(i)) s += g[i].*what;
    return s;
}
// How the kind of street bends the hours: offices fill weekdays, bedrooms the ends of the day.
float streetHour(const TradeSite& s, int hour, bool weekend) {
    const bool work = hour >= 7 && hour < 19, edge = (hour >= 6 && hour < 10) || (hour >= 17 && hour < 23), late = hour >= 21 || hour < 5, noon = hour >= 10 && hour < 20;
    float v = .70f;
    v += s.offices * (work ? (weekend ? -.35f : .55f) : -.20f);
    v += s.homes * (edge ? .35f : weekend ? .20f : 0.0f);
    v += s.night * (late ? .90f : 0.0f);
    v += s.visitors * (noon ? (weekend ? .70f : .30f) : 0.0f);
    return std::max(.08f, v);
}
// Would one pay it? One half at a fifth over what it should cost.
float willing(float ratio) { return 1.0f / (1.0f + std::exp(7.0f * (ratio - 1.18f))); }
}

void DayBook::add(const DayBook& d) {
    const int n = served + d.served;
    joy = n > 0 ? (joy * (float)served + d.joy * (float)d.served) / (float)n : 0.0f;
    sales += d.sales; tax += d.tax;
    for (int i = 0; i < kCosts; ++i) cost[i] += d.cost[i];
    served = n; away += d.away; dear += d.dear; none += d.none;
    day = d.day;
}

void TradeFirm::begin(const TradeSite& s, int day) {
    *this = TradeFirm();
    id = s.id; kind = s.kind; name = s.name; site = s; since = day;
    const FirmInfo& f = info();
    open = f.open; close = f.shut;
    units = f.units;
    licenceTill = day + 365;
    paidFor = s.price;
    for (float& p : price) p = 1.0f;
    for (float& d : deal) d = 1.0f;
    const std::vector<Ware>& w = firmWares(kind);
    for (int i = 0; i < kWaresMost; ++i) sells[i] = i < (int)w.size() && w[i].needs < 0;
    for (float& p : m_push) p = 1.0f;
    // The first order goes by what the one before had written on the wall.
    float whole = 0, came = 0;
    for (int i = 0; i < (int)w.size(); ++i) if (sells[i]) whole += w[i].want;
    for (int h = 0; h < 24; ++h) if (isOpen(day, h)) came += f.hour[h] * streetHour(site, h, false);
    came *= f.crowd * site.foot * .6f;
    for (int i = 0; i < (int)w.size(); ++i) {
        if (!sells[i] || whole <= 0) continue;
        const float n = came * (w[i].want / whole + .35f * w[i].also);
        for (int k = 0; k < w[i].of.parts(); ++k) m_need[(int)w[i].of.part[k].good] += n * w[i].of.part[k].amount;
    }
}

bool TradeFirm::isOpen(int day, int hour) const {
    if (shut || day <= sealed) return false;
    if (open == close) return true;
    return close > open ? hour >= open && hour < close : hour >= open || hour < close;
}
bool TradeFirm::has(const char* key) const {
    const std::vector<Gear>& g = firmGear(kind);
    for (int i = 0; i < (int)g.size(); ++i) if (std::string(g[i].key) == key) return has(i);
    return false;
}
int TradeFirm::onShift(int day, Shift s) const {
    int n = 0;
    for (const Worker& w : staff) n += w.works(day, s) && w.role == info().role ? 1 : 0;
    return n;
}
Worker* TradeFirm::worker(int wid) {
    for (Worker& w : staff) if (w.id == wid) return &w;
    return nullptr;
}
float TradeFirm::watch() const {
    float v = .10f + gearSum(*this, &Gear::watch);
    for (const Worker& w : staff) if (w.role == WorkRole::Guard) v += .30f;
    return clampf(v, 0, 1);
}
float TradeFirm::store() const { return info().room + gearSum(*this, &Gear::store); }
Cents TradeFirm::wagesADay() const {
    Cents c = 0;
    for (const Worker& w : staff) c += w.wage;
    return c;
}
Cents TradeFirm::value(const TradeMarket& m) const {
    // The ground and the door, what is bolted down at half price, the shelves, and the name.
    Cents v = shareOf(site.price, .62 + .55 * fame);
    const std::vector<Gear>& g = firmGear(kind);
    for (int i = 0; i < (int)g.size(); ++i) if (has(i)) v += shareOf(g[i].cents, .5 * fit);
    v += (Cents)std::max(0, units - info().units) * shareOf(info().unitCents, .55 * fit);
    for (int i = 0; i < kGoods; ++i) if (pantry[i] > 0) v += shareOf(m.price((Good)i), pantry[i] * .5);
    // A month of good weeks counts for something, a month of bad ones too, but nobody pays for a dream.
    const Cents aWeek = dollars(trailProfit.mean(28)) * 7;
    v += std::max(-site.price / 4, std::min(aWeek * 3, site.price / 2));
    return std::max(site.price / 5, v);
}
Cents TradeFirm::usual(int i) const {
    const std::vector<Ware>& w = firmWares(kind);
    if (i < 0 || i >= (int)w.size()) return 0;
    return shareOf(w[i].cents, .5 + .5 * site.purse);
}
Cents TradeFirm::asks(int i, const TradeMarket& m) const {
    const Cents c = shareOf(usual(i), clampf(price[std::min(std::max(i, 0), kWaresMost - 1)], .5f, 2.0f) * m.index());
    return std::max<Cents>(5, (c + 2) / 5 * 5);
}

float TradeFirm::fits(const Ware& w, int hour) const { return w.want * w.hours[quarterOf(hour)]; }
bool TradeFirm::stocked(const Ware& w) const {
    for (int k = 0; k < w.of.parts(); ++k) if (pantry[(int)w.of.part[k].good] < w.of.part[k].amount) return false;
    return true;
}
void TradeFirm::use(const Ware& w) {
    for (int k = 0; k < w.of.parts(); ++k) {
        const int g = (int)w.of.part[k].good;
        pantry[g] = std::max(0.0f, pantry[g] - w.of.part[k].amount);
        m_used[g] += w.of.part[k].amount;
    }
}
int TradeFirm::pick(const TradeHour& h, TradeRand& r, bool only) const {
    const std::vector<Ware>& w = firmWares(kind);
    const float warm = clampf((h.degrees - 14.0f) / 16.0f, -1.2f, 1.4f), wet = clampf(h.rain + h.snow * .6f, 0, 1);
    float weight[kWaresMost] = {}, whole = 0;
    for (int i = 0; i < (int)w.size() && i < kWaresMost; ++i) {
        if (!sells[i] || (w[i].needs >= 0 && !has(w[i].needs)) || (only && !stocked(w[i]))) continue;
        weight[i] = fits(w[i], h.hour) * std::max(.03f, 1.0f + w[i].heat * warm) * std::max(.05f, 1.0f + w[i].rain * wet);
        whole += weight[i];
    }
    if (whole <= 0) return -1;
    float at = r.unit() * whole;
    int last = -1;
    for (int i = 0; i < kWaresMost; ++i) {
        if (weight[i] <= 0) continue;
        last = i;
        if ((at -= weight[i]) <= 0) break;
    }
    return last;
}

void TradeFirm::hour(const TradeHour& h, const TradeMarket& m, TradeRand& r) {
    today.day = h.day;
    if (!isOpen(h.day, h.hour)) { if (info().unit[0] == 0) m_wait = 0; return; }
    const FirmInfo& f = info();
    const std::vector<Ware>& w = firmWares(kind);
    // ---- who is there to serve
    float speed = 0, grace = 0, hand = 0, dispatch = 1.0f;
    int hands = 0;
    const Shift shift = shiftAt(h.hour);
    for (const Worker& k : staff) {
        if (!k.works(h.day, shift)) continue;
        if (k.role == WorkRole::Dispatcher && kind == FirmKind::CabFirm) dispatch += .10f + .18f * k.hand;
        if (k.role != f.role || hands >= f.most) continue;
        speed += k.speed(); grace += k.grace(); hand += k.hand; ++hands;
    }
    if (h.owner) { speed += .55f + .65f * h.ownerSkill; grace += .15f + .3f * h.ownerSkill; hand += h.ownerSkill; ++hands; }
    if (!hands) { m_wait = 0; return; }                // a locked door and a card in it
    grace /= (float)hands; hand /= (float)hands;
    speed *= (1.0f + gearSum(*this, &Gear::speed)) * dispatch * (h.dark ? .55f : 1.0f) * (.6f + .4f * fit);
    if (f.unit[0]) speed *= std::min(1.0f, (float)units / (float)hands);         // two men, one lift
    float minutes = 60.0f * speed;
    // ---- who comes
    const bool weekend = TradeDate{ h.day }.weekend();
    const float wet = clampf(h.rain + h.snow, 0, 1);
    float crowd = f.crowd * site.foot * f.hour[h.hour] * streetHour(site, h.hour, weekend) * (weekend ? f.weekend : 1.0f);
    crowd *= clampf(1.0f - f.sky * wet * (has("canopy") ? .55f : 1.0f), .1f, 1.6f);
    crowd *= (.45f + 1.0f * fame) * (1.0f - clampf(rival, 0, .6f)) * clampf(sway, .1f, 2.5f) * clampf(h.stir, .1f, 3.0f);
    crowd *= (1.0f + .6f * gearSum(*this, &Gear::draw)) * (1.0f + advert) * (h.dark ? .5f : 1.0f);
    const bool waits = f.unit[0] != 0 && kind != FirmKind::CabFirm;              // a car stays in the yard; a fare walks
    const int held = waits ? (int)m_wait : 0;
    const int come = std::min(400, held + r.poisson(crowd));
    m_wait = 0;
    const float taste = gearSum(*this, &Gear::taste);
    float old = 0; int olds = 0;
    for (int i = 0; i < come; ++i) {
        int at = pick(h, r, false);
        if (at < 0) { ++today.none; continue; }
        if (!stocked(w[at])) {
            ++today.none;
            for (int k = 0; k < w[at].of.parts(); ++k) m_used[(int)w[at].of.part[k].good] += w[at].of.part[k].amount;   // it would have gone
            if (r.chance(.45f)) { m_joy -= .5; ++m_joys; continue; }
            at = pick(h, r, true);
            if (at < 0) { m_joy -= .5; ++m_joys; continue; }
        }
        // Dearer goods are forgiven by half, a good name a little, and a habit slowly.
        const double was = (double)recipeCost(w[at].of), is = (double)m.cost(w[at].of);
        const double should = ((double)usual(at) + .5 * (is - was)) * m.index() * (1.0 + .16 * (fame - .3)) * (1.0 + .25 * (m_push[at] - 1.0));
        const float ratio = (float)((double)asks(at, m) / std::max(5.0, should));
        if (!r.chance(willing(ratio) / willing(.55f))) { ++today.dear; if (ratio > 1.25f) { m_joy -= .35; ++m_joys; } continue; }
        const float need = w[at].minutes * r.in(.75f, 1.3f);
        if (minutes < need * .5f) {
            if (waits && m_wait < (float)units * 3.0f) { m_wait += 1.0f; continue; }
            ++today.away; m_joy -= .30; ++m_joys;
            continue;
        }
        minutes -= need;
        Cents pays = asks(at, m);
        float stale = 0;
        for (int k = 0; k < w[at].of.parts(); ++k) stale = std::max(stale, age[(int)w[at].of.part[k].good]);
        old += stale; ++olds;
        use(w[at]);
        // And something with it.
        for (int k = 0; k < (int)w.size(); ++k) {
            if (k == at || !sells[k] || w[k].also <= 0 || (w[k].needs >= 0 && !has(w[k].needs)) || minutes < w[k].minutes * .3f || !stocked(w[k])) continue;
            const float r2 = (float)((double)asks(k, m) / std::max(5.0, (double)usual(k) * m.index()));
            if (!r.chance(w[k].also * .55f * std::min(1.6f, w[k].hours[quarterOf(h.hour)]) * willing(r2))) continue;
            pays += asks(k, m); minutes -= w[k].minutes * .3f; use(w[k]);
            break;
        }
        const Cents tax = (Cents)((double)pays * kSalesTax / (1.0 + kSalesTax) + .5);
        today.sales += pays; today.tax += tax; box += pays;
        ++today.served;
        const float good = .42f + .42f * hand + taste - .75f * stale - .30f * (1.0f - clean);
        const float joy = clampf(1.5f * (good - .55f) + .40f * grace + .8f * (1.0f - ratio) - .25f * (h.dark ? 1.0f : 0.0f) + .18f * r.bell(), -1, 1);
        today.joy += (joy - today.joy) / (float)today.served;
        m_joy += joy; ++m_joys;
    }
    quality = clampf(.42f + .42f * hand + taste - .75f * (olds ? old / (float)olds : 0.0f) - .30f * (1.0f - clean), 0, 1);
    clean = clampf(clean - .0016f * (float)std::min(come, 40) * (kind == FirmKind::NewsStand || kind == FirmKind::CabFirm ? .3f : 1.0f), 0, 1);
}

void TradeFirm::sold(Cents c, int customers, float joy) {
    if (c <= 0) return;
    today.sales += c; box += c;
    today.tax += (Cents)((double)c * kSalesTax / (1.0 + kSalesTax) + .5);
    for (int i = 0; i < customers; ++i) { ++today.served; today.joy += (joy - today.joy) / (float)today.served; m_joy += joy; ++m_joys; }
}

// ================================ the goods ===================================
float TradeFirm::needs(Good g) const { return m_need[(int)g]; }
Cents TradeFirm::orderCost(const TradeMarket& m, Good g, float n) const {
    return n > 0 ? shareOf(m.quote(g, n), clampf(deal[(int)g], .5f, 1.5f)) : 0;
}
bool TradeFirm::spend(TradeBank& bank, Cents c, Cost what, const std::string& why) {
    if (c <= 0) return true;
    const Cents in = std::max<Cents>(0, std::min(box, c));
    if (in < c && !bank.pay(c - in, name + ": " + why)) return false;
    box -= in;
    cost(what, c);
    return true;
}
bool TradeFirm::buyGoods(TradeMarket& m, TradeBank& bank, Good g, float n) {
    const int i = (int)g;
    n = std::min(n, (float)m.offered(g));
    if (n <= 0) return false;
    if (!spend(bank, orderCost(m, g, n), Cost::Goods, "goods")) return false;
    m.buy(g, n);
    age[i] = pantry[i] + n > 0 ? age[i] * pantry[i] / (pantry[i] + n) : 0.0f;
    pantry[i] += n;
    return true;
}
void TradeFirm::morning(const TradeHour& h, TradeMarket& m, TradeBank& bank, std::vector<FirmWord>& out) {
    if (!orders || shut || h.day <= sealed) return;
    bool wanted[kGoods] = {};
    const std::vector<Ware>& w = firmWares(kind);
    for (int i = 0; i < (int)w.size() && i < kWaresMost; ++i) {
        if (!sells[i] || (w[i].needs >= 0 && !has(w[i].needs))) continue;
        for (int k = 0; k < w[i].of.parts(); ++k) {
            const int g = (int)w[i].of.part[k].good;
            wanted[g] = true;
            if (m_need[g] <= 0) m_need[g] = w[i].of.part[k].amount * 6.0f;       // something new on the card: try six
        }
    }
    const bool weekend = TradeDate{ h.day }.weekend();
    std::string missing;
    bool broke = false;
    for (int g = 0; g < kGoods; ++g) {
        if (!wanted[g]) continue;
        const GoodInfo& gi = goodInfo((Good)g);
        // What turns tomorrow is not bought for the day after.
        float days = std::min(cover, store());
        if (gi.keeps > 0) days = std::min(days, std::max(1.15f, gi.keeps * .45f));
        const float want = m_need[g] * days * (weekend ? .5f + .5f * info().weekend : 1.0f) - pantry[g];
        if (want <= m_need[g] * .08f) continue;
        const float can = (float)m.offered((Good)g);
        if (can < want * .6f && missing.size() < 60) missing += (missing.empty() ? "" : ", ") + std::string(gi.name);
        if (can <= 0) continue;
        if (!buyGoods(m, bank, (Good)g, std::min(want, can))) broke = true;
    }
    if (broke) out.push_back({ id, true, name + " could not pay for the morning's goods." });
    else if (!missing.empty()) out.push_back({ id, true, name + ": the van came without enough " + missing + "." });
}

// ================================ the night ===================================
void TradeFirm::midnight(int day, const TradeMarket& m, TradeBank& bank, TradeTax& tax, TradeRand& r, std::vector<FirmWord>& out, std::vector<StaffWord>& staffOut) {
    const FirmInfo& f = info();
    today.day = day;
    auto say = [&](bool bad, const std::string& t) { out.push_back({ id, bad, t }); };
    const bool ran = today.served + today.away + today.dear + today.none > 0;
    // ---- hands in the till, before anybody counts it
    const Cents takings = today.sales;
    int serving = 0;
    for (const Worker& k : staff) serving += k.works(day, k.shift) ? 1 : 0;
    for (Worker& k : staff) {
        if (!k.works(day, k.shift) || !serving) continue;
        bool caught = false;
        const Cents c = std::min(std::max<Cents>(0, box), staffTakes(k, takings / serving, watch(), r, caught));
        if (c > 0) { box -= c; cost(Cost::Lost, c); }
        if (caught) staffOut.push_back({ StaffDid::Caught, k.id, k.taken, k.first() + " had " + tradeMoney(c, true) + " in the apron that was not wages." });
    }
    // ---- wages: those who were there
    const float best = [&] { float b = 0; for (const Worker& k : staff) b = std::max(b, k.hand); return b; }();
    const bool busy = today.away > today.served / 6;
    std::vector<int> gone;
    for (Worker& k : staff) {
        if (k.works(day, k.shift) && !shut) {
            const Cents due = k.wage * (1 + std::min(k.unpaid, 10));
            if (spend(bank, due, Cost::Wages, "wages")) k.unpaid = 0;
            else ++k.unpaid;
        }
        const size_t n = staffOut.size();
        staffDay(k, day, fairWage(k, m.index()), best, busy, r, staffOut);
        for (size_t i = n; i < staffOut.size(); ++i) {
            if (staffOut[i].did == StaffDid::Quits) gone.push_back(k.id);
            if (staffOut[i].did == StaffDid::Broke) spend(bank, staffOut[i].sum, Cost::Repairs, "breakages");
            if (staffOut[i].did == StaffDid::Brilliant) fame = clampf(fame + .015f, 0, 1);
        }
    }
    for (int g : gone) for (size_t i = 0; i < staff.size(); ++i) if (staff[i].id == g) { staff.erase(staff.begin() + (std::ptrdiff_t)i); break; }
    // ---- what went bad
    double spoilt = 0;
    for (int g = 0; g < kGoods; ++g) {
        const float keeps = goodInfo((Good)g).keeps;
        m_need[g] += ((ran ? m_used[g] : m_need[g]) - m_need[g]) * .22f;
        m_used[g] = 0;
        if (pantry[g] <= 0) { pantry[g] = 0; age[g] = 0; continue; }
        if (keeps <= 0) continue;
        const float cold = kind == FirmKind::Bodega && has("fridge") ? 1.6f : kind == FirmKind::Cart && has("chest") ? 1.35f : kind == FirmKind::Bar && has("cellar") ? 1.4f : 1.0f;
        const float lost = pantry[g] * (1.0f - std::pow(.5f, 1.0f / (keeps * cold)));
        pantry[g] -= lost;
        age[g] = clampf(age[g] + .5f / (keeps * cold), 0, 1);
        spoilt += (double)lost * (double)m.price((Good)g);
        if (pantry[g] < .02f) pantry[g] = 0;
    }
    // It was paid for when it was bought, so it is shown and not taken twice.
    const Cents bin = std::min((Cents)spoilt, std::max<Cents>(0, today.cost[(int)Cost::Goods]));
    today.cost[(int)Cost::Goods] -= bin; today.cost[(int)Cost::Waste] += bin;
    // ---- the machines and the floor
    int power = f.units ? 60 : 25;
    for (int i = 0; i < (int)firmGear(kind).size(); ++i) if (has(i)) power += firmGear(kind)[i].power;
    if (!shut) spend(bank, power, Cost::Power, "current");
    const float use = f.units ? .5f + .5f * std::min(1.0f, (float)today.served / std::max(1.0f, (float)units * 8.0f)) : 1.0f;
    if (ran) fit = clampf(fit - f.wear * use * r.in(.6f, 1.4f), .05f, 1);
    if (ran && fit < .55f && r.chance((.55f - fit) * .35f)) {
        const Cents c = shareOf(std::max<Cents>(f.unitCents / 6, site.price / 60), r.in(.5f, 1.4f));
        if (spend(bank, c, Cost::Repairs, "repairs")) { fit = clampf(fit + .25f, 0, 1); say(true, name + ": something gave way today. The repair was " + tradeMoney(c) + "."); }
        else { sway = std::min(sway, .6f); say(true, name + ": something gave way, and there is no money to mend it."); }
    }
    float wipe = .10f;
    for (const Worker& k : staff) if (k.works(day, k.shift)) wipe += k.role == WorkRole::Porter ? .35f : .035f + (k.trait == WorkTrait::Careful ? .04f : 0.0f);
    clean = clampf(clean + wipe, 0, 1);
    // ---- the landlord, on Mondays
    if (TradeDate{ day }.weekday() == 0 && site.rent > 0) {
        if (spend(bank, site.rent + owed, Cost::Rent, "rent")) { owed = 0; rentLate = 0; }
        else { owed += site.rent; ++rentLate; say(true, name + ": the rent is not there. " + tradeMoney(owed) + " is owed."); }
    }
    if (insured && TradeDate{ day }.weekday() == 0 && !spend(bank, std::max<Cents>(300, site.price / 400), Cost::Dues, "insurance")) { insured = false; say(true, name + " is no longer insured: the premium was not paid."); }
    if (day >= licenceTill) {
        if (spend(bank, (Cents)f.licence * kDollar, Cost::Dues, "licence")) { licenceTill = day + 365; say(false, name + ": the licence is good for another year. " + tradeMoney((Cents)f.licence * kDollar) + "."); }
        else if (licenceTill + 3 >= day) say(true, name + ": the licence has run out.");
    }
    // ---- the name
    if (m_joys > 0) {
        const float joy = (float)(m_joy / m_joys), weight = clampf((float)m_joys / 40.0f, .15f, 1.0f);
        fame = clampf(fame + weight * .030f * (clampf(.45f + .85f * joy, 0, 1) - fame), .02f, 1);
    } else fame = clampf(fame - .004f, .02f, 1);
    m_joy = 0; m_joys = 0;
    advert *= .80f; if (advert < .01f) advert = 0;
    rival = clampf(rival * .985f, 0, .6f);
    sway += (1.0f - sway) * .30f;
    for (int i = 0; i < kWaresMost; ++i) m_push[i] = clampf(m_push[i] + (price[i] - m_push[i]) * .025f, .6f, 1.4f);
    // ---- the books
    tax.earned(today.profit());
    tax.till(today.tax);
    trailSales.add((float)today.sales / 100.0f);
    trailProfit.add((float)today.profit() / 100.0f);
    yesterday = today;
    all.add(today); week.add(today);
    if (TradeDate{ day }.weekday() == 6) { lastWeek = week; week = DayBook(); }
    today = DayBook();
    today.day = day + 1;
    // ---- to the bank, or from it
    if (box > hold) { bank.receive(box - hold, name); box = hold; }
}

// ================================ kept ========================================
namespace {
void putBook(TradeWriter& w, const char* key, const DayBook& b) {
    w.line(key).num(b.day).num(b.sales).num(b.tax).num(b.served).num(b.away).num(b.dear).num(b.none).real(b.joy);
    for (Cents c : b.cost) w.num(c);
}
void getBook(TradeReader& r, DayBook& b) {
    b.day = (int)r.num(0, 1000000); b.sales = r.num(0, kMostCents); b.tax = r.num(0, kMostCents);
    b.served = (int)r.num(0, 1000000000); b.away = (int)r.num(0, 1000000000); b.dear = (int)r.num(0, 1000000000); b.none = (int)r.num(0, 1000000000); b.joy = (float)r.real(-1, 1);
    for (Cents& c : b.cost) c = r.num(-kMostCents, kMostCents);
}
}
void TradeFirm::save(TradeWriter& w) const {
    w.line("firm").num(id).word(info().key).num(since).num(shut).num(sealed).num(open).num(close).num(units).num(box).num(hold).num(owed).num(rentLate).num(licenceTill).num(insured).num(paidFor);
    w.line("f.name").rest(name);
    w.line("f.site").num(site.price).num(site.rent).real(site.foot).real(site.purse).real(site.offices).real(site.homes).real(site.night).real(site.visitors).rest(site.street);
    w.line("f.how").real(fit).real(clean).real(fame).real(advert).real(rival).real(sway).real(quality).real(known).real(cover).num(orders).real(m_wait).real(m_joy).num(m_joys);
    w.line("f.gear");
    for (int i = 0; i < (int)firmGear(kind).size(); ++i) if (has(i)) w.word(firmGear(kind)[i].key);
    const std::vector<Ware>& ware = firmWares(kind);
    for (int i = 0; i < (int)ware.size(); ++i) w.line("f.ware").word(ware[i].key).num(sells[i]).real(price[i]).real(m_push[i]);
    for (int g = 0; g < kGoods; ++g)
        if (pantry[g] > 0 || m_need[g] > 0 || deal[g] != 1.0f) w.line("f.good").word(goodInfo((Good)g).key).real(pantry[g]).real(age[g]).real(m_need[g]).real(m_used[g]).real(deal[g]);
    for (const Worker& k : staff) { w.line("f.hand"); putWorker(w, k); }
    putBook(w, "f.today", today); putBook(w, "f.yesterday", yesterday); putBook(w, "f.week", week); putBook(w, "f.lastweek", lastWeek); putBook(w, "f.all", all);
    w.line("f.sales"); trailSales.put(w);
    w.line("f.profit"); trailProfit.put(w);
}
bool TradeFirm::take(TradeReader& r) {
    TradeSite s;
    s.id = (int)r.num(0, 1000000000, -1);
    s.kind = firmByKey(r.token());
    if (s.id < 0 || s.kind == FirmKind::Count) {       // of a newer game: its lines are passed over
        while (r.next()) if (r.word().compare(0, 2, "f.") != 0) { r.again(); break; }
        return false;
    }
    begin(s, 0);
    for (float& n : m_need) n = 0;
    since = (int)r.num(0, 1000000); shut = r.flag(); sealed = (int)r.num(-1, 1000000, -1); open = (int)r.num(0, 23, open); close = (int)r.num(0, 24, close);
    units = (int)r.num(info().units ? 1 : 0, info().unitsMost, info().units); box = r.num(-kMostCents, kMostCents); hold = r.num(0, 10000000, 20000); owed = r.num(0, kMostCents);
    rentLate = (int)r.num(0, 1000); licenceTill = (int)r.num(0, 1000000); insured = r.flag(); paidFor = r.num(0, kMostCents);
    const std::vector<Ware>& ware = firmWares(kind);
    while (r.next()) {
        if (r.word().compare(0, 2, "f.") != 0) { r.again(); break; }
        if (r.is("f.name")) { const std::string n = r.rest(); if (!n.empty()) name = n.substr(0, 40); }
        else if (r.is("f.site")) {
            site.price = r.num(0, kMostCents); site.rent = r.num(0, 100000000); site.foot = (float)r.real(.05, 5, 1); site.purse = (float)r.real(.2, 4, 1);
            site.offices = (float)r.real(0, 1); site.homes = (float)r.real(0, 1); site.night = (float)r.real(0, 1); site.visitors = (float)r.real(0, 1); site.street = r.rest();
        } else if (r.is("f.how")) {
            fit = (float)r.real(.05, 1, 1); clean = (float)r.real(0, 1, 1); fame = (float)r.real(.02, 1, .3); advert = (float)r.real(0, 1); rival = (float)r.real(0, .6);
            sway = (float)r.real(.1, 2.5, 1); quality = (float)r.real(0, 1, .6); known = (float)r.real(0, 1); cover = (float)r.real(.5, 20, 1.6); orders = r.flag();
            m_wait = (float)r.real(0, 100); m_joy = r.real(-100000, 100000); m_joys = (int)r.num(0, 100000);
        } else if (r.is("f.gear")) {
            while (r.more()) { const std::string k = r.token(); for (int i = 0; i < (int)firmGear(kind).size(); ++i) if (k == firmGear(kind)[i].key) gear |= 1u << i; }
        } else if (r.is("f.ware")) {
            const std::string k = r.token();
            for (int i = 0; i < (int)ware.size(); ++i) if (k == ware[i].key) { sells[i] = r.flag(); price[i] = (float)r.real(.5, 2, 1); m_push[i] = (float)r.real(.6, 1.4, 1); break; }
        } else if (r.is("f.good")) {
            const Good g = goodByKey(r.token());
            if (g == Good::Count) continue;
            const int i = (int)g;
            pantry[i] = (float)r.real(0, 100000); age[i] = (float)r.real(0, 1); m_need[i] = (float)r.real(0, 100000); m_used[i] = (float)r.real(0, 100000); deal[i] = (float)r.real(.5, 1.5, 1);
        } else if (r.is("f.hand")) { Worker k; if (getWorker(r, k) && staff.size() < 24) staff.push_back(k); }
        else if (r.is("f.today")) getBook(r, today);
        else if (r.is("f.yesterday")) getBook(r, yesterday);
        else if (r.is("f.week")) getBook(r, week);
        else if (r.is("f.lastweek")) getBook(r, lastWeek);
        else if (r.is("f.all")) getBook(r, all);
        else if (r.is("f.sales")) trailSales.get(r, 0, 1e9);
        else if (r.is("f.profit")) trailProfit.get(r, -1e9, 1e9);
    }
    return true;
}

} // namespace pm
