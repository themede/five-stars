// The whole economy at once, as the game runs it (Trade.h), a year long in many cities and with owners of
// four sorts. What is looked for: anything that runs away - prices, wealth, debts, the number of
// things - and whether care pays better than carelessness, and neither better than the city can bear.
//   bash tools/city/quick.sh 'src/game/Trade*.cpp src/game/Shops.cpp src/world/NyTradeThings.cpp' trade_year
#include "../src/game/Trade.h"
#include "../src/game/Shops.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace pm;
static int g_failed = 0;
static void check(bool ok, const char* what, double n) { std::printf("  %s  %s (%g)\n", ok ? "ok  " : "FAIL", what, n); g_failed += !ok; }

enum Way { Nobody, Careful, Eager, Careless, kWays };
static const char* const kWay[] = { "buys nothing, works", "careful", "takes everything", "careless" };
struct Year { double end = 0, most = 0, half = 0; float index[2] = { 9, 0 }, level[2] = { 9, 0 }; int firms = 0, signed_ = 0, won = 0, missed = 0, red = 0; bool same = true; size_t size = 0; };

static Year live(uint32_t seed, Way way) {
    Year y; Trade t; t.init(nullptr, nullptr, seed);
    TradeFeed f; TradeRand r(seed * 7u + (uint32_t)way); int cash = 2500;
    auto step = [&] { f.cash = cash; t.update(f); cash += t.takeCash(); f.choice = -1; if (cash < 0) ++y.red; };
    f.day = 0; f.hour = 6; f.dt = .1f; step();
    static const int want[] = { 1, 11, 1003, 21, 51, 31, 1005, 41, 12, 2, 32, 22, 52, 1006, 13, 23, 42, 33, 3, 14, 24, 4, 1002, 1008 };
    const int most = way == Careful ? 5 : way == Eager ? 24 : way == Careless ? 8 : 0;
    for (int day = 0; day < 364; ++day) for (int h = day ? 0 : 7; h < 24; ++h) {
        f.day = day; f.hour = (float)h + .3f;
        f.degrees = 12 - 14 * std::cos((float)(day + 290) * .01721f) + r.in(-4, 4); f.rain = r.chance(.12f) ? r.in(.2f, 1) : 0; f.snow = f.degrees < 0 ? .5f : 0; f.events = r.chance(.02f) ? 1u << r.dice(kCityEventKinds) : 0;
        step(); t.takeNotices(); t.takeNews();
        TradeTown& c = t.town;
        if (h == 10) {
            // A shift every other day while there is little: that is how it begins.
            if ((way == Nobody || c.owned() < dollars(3000)) && day % 2 == 0 && !t.startWork(r.chance(.5f) ? 11 : 1)) {
                f.player = Vec3(); for (int i = 0; i < 9000 && t.work.on(); ++i) { if (!t.choices().empty() && i % 25 == 0) f.choice = way == Careless ? r.dice(3) : r.chance(.75f) ? t.work.turn().right : 0; step(); }
            }
            if (c.pocket() > dollars(400)) { c.deposit(c.pocket() / kDollar * kDollar - dollars(200)); }
            for (int id : want) {
                if ((int)(c.firms.size() + c.flats.all().size()) >= most || c.owns(id)) continue;
                const Cents ask = c.asked(id), keep = way == Careful ? std::max(dollars(400), ask / 4) : 0;
                const Cents loan = way == Careful ? shareOf(ask, .4) : shareOf(ask, .7);
                if (c.cannotBuy(id)) continue;
                const bool lent = c.bank.terms(id > 1000 ? LoanKind::Mortgage : LoanKind::Business, loan, id > 1000 ? 104 : 52, c.weekly(), ask, id).ok;
                if (c.wealth() - (lent ? ask - loan : ask) < keep) { if (way == Careful) break; continue; }
                if (c.buy(id, lent ? loan : 0)) break;
            }
            for (TradeFirm& k : c.firms) {
                k.insured = way == Careful;
                for (Shift s : { Shift::Morning, Shift::Evening }) if (!k.onShift(day, s)) for (const Worker& w : c.hands.all()) if (w.role == k.info().role && c.hire(k.id, w.id, s)) break;
                if (way != Careless && day % 7 == 2) { if (k.fit < .7f || k.clean < .6f) c.service(k.id); if (c.wealth() > dollars(3000)) for (int g = 0; g < (int)firmGear(k.kind).size(); ++g) if (!k.has(g)) { c.gear(k.id, g); break; } }
                if (way == Eager && day % 21 == 0) c.leaflets(k.id, 1);
            }
            for (const Flat& a : std::vector<Flat>(c.flats.all())) if (!a.let()) { int best = 0; for (int i = 1; i < 3; ++i) if (a.looks[i].seed && a.looks[i].offer > a.looks[best].offer) best = i; if (a.looks[best].seed) c.flats.letTo(a.id, best, day, c.rand); } else if (a.fault != FlatFault::None && way != Careless) { Cents x; c.flats.mend(a.id, c.bank, x); }
            if (way != Careless) for (const Matter& m : std::vector<Matter>(t.matters.open())) { const MatterCard k = t.matters.card(c, m); for (int i = 0; i < (int)k.answers.size(); ++i) if (k.answers[(size_t)i].can) { t.matters.answer(c, m.id, way == Eager ? r.dice((int)k.answers.size()) : i); break; } }
            for (const Contract& k : std::vector<Contract>(t.contracts.all())) if (!k.signed_ && (way == Eager || (way == Careful && t.contracts.costToday(c, k) * 5 < k.each * 4))) y.signed_ += t.contracts.sign(k.id);
            if (c.tax.waiting()) { const Cents d = c.tax.hand(way == Careful ? 1.0f : way == Eager ? .6f : .3f, day); if (d > 0 && !c.pay(d, "tax")) c.bank.take(d, "tax"); }
            if (c.tax.audit().on && c.tax.audit().day <= day) { std::string s; const Cents d = c.tax.answer(true, c.rand, s); if (d > 0 && !c.pay(d, "tax")) c.bank.take(d, "tax"); }
        }
        // Saturday's sale, for those who like that.
        if (h == 14 && TradeAuction::dayOf(day) && (way == Careful || way == Eager) && day % 28 == 5) {
            const size_t had = t.curios.size(); t.auction.sit(day);
            for (int i = 0; i < 6000 && t.auction.sitting(); ++i) { const int a = t.auction.at(); if (a >= 0 && a < (int)t.auction.lots().size() && t.auction.leader() != 0 && t.auction.next() < shareOf(t.auction.lots()[(size_t)a].guess, way == Careful ? .6 : 1.0) && i % 15 == 7) t.auction.raise(c); step(); }
            y.won += (int)(t.curios.size() - had);
            while (t.curios.size() > 6) { Cents g; t.appraise(0); t.consign(0, g); }
        }
        y.index[0] = std::min(y.index[0], (float)c.market.index()); y.index[1] = std::max(y.index[1], (float)c.market.index());
        for (int g = 0; g < kGoods; ++g) { const float l = c.market.level((Good)g); y.level[0] = std::min(y.level[0], l); y.level[1] = std::max(y.level[1], l); }
        y.most = std::max(y.most, (double)c.owned() / 100);
        if (day == 182 && h == 12) { y.half = (double)c.owned() / 100; const std::string s = t.save(); Trade u; u.init(nullptr, nullptr, seed); u.load(s); y.same = u.save() == s; y.size = s.size(); }
    }
    y.end = (double)t.town.owned() / 100; y.firms = (int)(t.town.firms.size() + t.town.flats.all().size());
    return y;
}

int main(int argc, char** argv) {
    const int cities = argc > 1 ? std::atoi(argv[1]) : 24;
    double mean[kWays] = {}, half[kWays] = {}; float index[2] = { 9, 0 }, level[2] = { 9, 0 }; int red = 0, other = 0; double most = 0; size_t size = 0;
    for (int w = 0; w < kWays; ++w) {
        std::vector<double> end; int firms = 0, signed_ = 0, won = 0;
        for (int s = 1; s <= cities; ++s) {
            const Year y = live((uint32_t)s * 101u, (Way)w); end.push_back(y.end); firms += y.firms; signed_ += y.signed_; won += y.won; red += y.red; other += !y.same; half[w] += y.half / cities;
            index[0] = std::min(index[0], y.index[0]); index[1] = std::max(index[1], y.index[1]); level[0] = std::min(level[0], y.level[0]); level[1] = std::max(level[1], y.level[1]); most = std::max(most, y.most); size = std::max(size, y.size);
        }
        std::sort(end.begin(), end.end()); for (double e : end) mean[w] += e / cities;
        std::printf("    %-20s after half a year $%.0f, a year $%.0f (worst %.0f, middle %.0f, best %.0f); owns %.1f, contracts %.1f, lots %.1f\n", kWay[w], half[w], mean[w], end.front(), end[end.size() / 2], end.back(), (double)firms / cities, (double)signed_ / cities, (double)won / cities);
    }
    std::printf("    the city's prices %.2f .. %.2f, one good %.2f .. %.2f; the largest save %zu bytes\n", index[0], index[1], level[0], level[1], size);
    check(red == 0, "no purse below nothing", red); check(other == 0, "half way through, a save is the same city", other);
    check(index[0] > .8f && index[1] < 1.35f, "prices as a whole stay where they are", index[1]); check(level[0] > .2f && level[1] < 6, "no good for nothing or for gold", level[1]);
    check(mean[Careful] > mean[Nobody] * 2, "owning is better than only working", mean[Careful]); check(mean[Careful] > mean[Careless], "care pays", mean[Careless]);
    check(most < 900000, "nobody runs away with it", most);
    check(mean[Eager] < half[Eager] * 4 + 20000, "the second half of the year does not outgrow the first without end", mean[Eager] / std::max(1.0, half[Eager]));
    check(size < 60000, "the save stays small", (double)size);
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
