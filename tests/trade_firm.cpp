// The six kinds of business, each run for a year by somebody with ordinary sense, in many
// cities: what they earn, how long until they have paid for themselves, and whether the
// obvious ways of getting rich by a single setting are shut.
//   bash tools/city/quick.sh 'src/game/Trade*.cpp src/game/Shops.cpp' trade_firm
#include "../src/game/TradeFirm.h"
#include "../src/game/TradeBank.h"
#include "../src/game/TradeTax.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <thread>
#include <vector>
using namespace pm;
static int g_failed = 0;
static void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); g_failed += !ok; }

struct Way { float price = 1.0f; int hands = 1; int gear = 0; float cover = 1.6f; float wage = 1.0f; int units = 0; bool owner = false; float quality = .5f; int days = 365; };
struct Out { double profit = 0, first = 0, sales = 0, last = 0; int served = 0, away = 0, dear = 0, none = 0; double cost[kCosts] = {}; float fame = 0; int back = 9999, quits = 0, left = 0, words = 0; std::string text; double worth = 0; };

static TradeSite siteOf(FirmKind k) {
    TradeSite s; const FirmInfo& f = firmInfo(k);
    s.id = 1 + (int)k; s.kind = k; s.name = f.name; s.price = (Cents)f.price * kDollar; s.rent = (Cents)f.rent * kDollar;
    return s;
}
static void crew(TradeFirm& f, const Way& w, int day, TradeRand& r, int& id) {
    const FirmInfo& i = f.info();
    int count[3] = {};
    for (const Worker& k : f.staff) ++count[(int)k.shift];
    for (int s = 0; s < 3; ++s) {
        // Is it open in this shift at all?
        int open = 0; const int from[3] = { 6, 14, 22 };
        for (int h = 0; h < 8; ++h) open += f.isOpen(day, (from[s] + h) % 24);
        if (open < 3) continue;
        for (int n = count[s]; n < std::min(w.hands, i.most); ++n) {
            Worker k = makeWorker(r.next(), i.role, day, w.quality);
            k.id = ++id; k.shift = (Shift)s; k.off = 6 - n % 7; k.wage = shareOf(fairWage(k, 1.0f), w.wage);
            f.staff.push_back(k);
        }
    }
}
static Out run(FirmKind kind, const Way& w, uint32_t seed) {
    TradeMarket m(seed); TradeBank bank; TradeTax tax; TradeRand r(seed * 77 + 5);
    TradeFirm f; f.begin(siteOf(kind), 0);
    bank.receive(dollars(3000), "own"); f.box = 20000;
    f.cover = w.cover;
    if (w.units) f.units = w.units;
    for (int i = 0; i < w.gear && i < (int)firmGear(kind).size(); ++i) f.gear |= 1u << i;
    for (int i = 0; i < (int)firmWares(kind).size(); ++i) { f.price[i] = w.price; const int n = firmWares(kind)[i].needs; f.sells[i] = n < 0 || f.has(n); }
    Out o; int id = 0; double sum = 0;
    std::vector<FirmWord> words; std::vector<StaffWord> staff;
    const double paid = f.info().price;
    for (int d = 0; d < w.days; ++d) {
        TradeDay t; t.day = d; const float warm = TradeDate{ d }.warmth();
        t.degrees = 13 + 13 * warm + 3 * r.bell(); t.rain = r.chance(.28f) ? r.in(.2f, 1) : 0;
        m.day(t);
        crew(f, w, d, r, id);
        TradeHour h; h.day = d; h.degrees = t.degrees; h.rain = t.rain;
        for (int k = 0; k < 24; ++k) { h.hour = k; h.owner = w.owner && k >= 8 && k < 18; if (k == 5) f.morning(h, m, bank, words); f.hour(h, m, r); }
        f.midnight(d, m, bank, tax, r, words, staff);
        if (f.fit < .6f && f.spend(bank, f.info().unitCents / 10 + f.site.price / 80, Cost::Repairs, "service")) f.fit = 1;
        const double p = (double)f.yesterday.profit() / 100;
        sum += p;
        if (d < 30) o.first += p;
        if (d >= w.days - 90) o.last += p / 90;
        if (sum >= paid && o.back == 9999) o.back = d;
    }
    o.profit = sum / w.days; o.sales = (double)f.all.sales / 100 / w.days; o.first /= 30;
    o.served = f.all.served / w.days; o.away = f.all.away / w.days; o.dear = f.all.dear / w.days; o.none = f.all.none / w.days;
    for (int i = 0; i < kCosts; ++i) o.cost[i] = (double)f.all.cost[i] / 100 / w.days;
    for (const StaffWord& s : staff) o.quits += s.did == StaffDid::Quits;
    o.fame = f.fame; o.words = (int)words.size(); o.worth = (double)f.value(m) / 100;
    TradeWriter wr; f.save(wr); o.text = wr.text();
    return o;
}
static std::vector<Out> many(FirmKind k, const Way& w, int n, uint32_t first = 1) {
    std::vector<Out> o((size_t)n);
    std::vector<std::thread> t;
    for (int c = 0; c < 6; ++c) t.emplace_back([&, c] { for (int i = c; i < n; i += 6) o[(size_t)i] = run(k, w, first + (uint32_t)i); });
    for (std::thread& x : t) x.join();
    return o;
}
static Out mean(const std::vector<Out>& v) {
    Out m; m.back = 0; const double n = (double)v.size();
    double served = 0, away = 0, dear = 0, none = 0, back = 0, fame = 0, quits = 0;
    for (const Out& o : v) { m.profit += o.profit / n; m.first += o.first / n; m.last += o.last / n; m.sales += o.sales / n; m.worth += o.worth / n; served += o.served; away += o.away; dear += o.dear; none += o.none; back += o.back; fame += o.fame; quits += o.quits; for (int i = 0; i < kCosts; ++i) m.cost[i] += o.cost[i] / n; }
    m.served = (int)(served / n); m.away = (int)(away / n); m.dear = (int)(dear / n); m.none = (int)(none / n); m.back = (int)(back / n); m.fame = (float)(fame / n); m.quits = (int)(quits / n + .5);
    return m;
}

int main() {
    const int cities = 16;
    bool pays = true, bounded = true, priceOk = true, steady = true;
    for (int k = 0; k < kFirmKinds; ++k) {
        const FirmKind kind = (FirmKind)k; const FirmInfo& f = firmInfo(kind);
        Way w; if (f.units) { w.hands = kind == FirmKind::CabFirm ? 2 : 2; }
        const std::vector<Out> v = many(kind, w, cities);
        const Out m = mean(v);
        std::printf("%-12s $%d: a day sells $%.0f earns $%.1f (first month %.1f, last quarter %.1f), paid back in %d days, fame %.2f, worth $%.0f, %d quit\n", f.key, f.price, m.sales, m.profit, m.first, m.last, m.back, m.fame, m.worth, m.quits);
        std::printf("             served %d, away %d, dear %d, none %d;", m.served, m.away, m.dear, m.none);
        for (int i = 0; i < kCosts; ++i) if (m.cost[i] > .05) std::printf(" %s %.1f", costName((Cost)i), m.cost[i]);
        std::printf("\n");
        double lo = 1e9, hi = -1e9;
        for (const Out& o : v) { lo = std::min(lo, o.profit); hi = std::max(hi, o.profit); }
        std::printf("             worst city %.1f, best %.1f a day\n", lo, hi);
        pays = pays && m.back >= 15 && m.back <= 70;
        steady = steady && lo > 0 && hi < 4 * std::max(1.0, m.profit);
        // Everything bought and three times the hands: more, but not a gold mine.
        Way big = w; big.gear = 9; big.hands = std::min(3, f.most); big.units = f.unitsMost; big.quality = .8f;
        const Out b = mean(many(kind, big, 8));
        std::printf("             with everything: earns $%.1f, fame %.2f, away %d\n", b.profit, b.fame, b.away);
        double spent = f.price + (f.unitsMost - f.units) * f.unitCents / 100.0;
        for (const Gear& g : firmGear(kind)) spent += g.cents / 100.0;
        bounded = bounded && b.profit > m.profit * 1.1 && b.profit < spent * .12;
        // The price that earns most lies near what is usual.
        double best = -1e9; float bestAt = 0; std::printf("             price:");
        for (float p : { .7f, .85f, 1.0f, 1.15f, 1.3f, 1.6f, 2.0f }) { Way q = w; q.price = p; q.days = 200; const Out o = mean(many(kind, q, 8)); std::printf(" %.2f->%.0f", p, o.profit); if (o.profit > best) { best = o.profit; bestAt = p; } }
        std::printf("\n");
        priceOk = priceOk && bestAt >= .85f && bestAt <= 1.3f;
        std::fflush(stdout);
    }
    check(pays, "each pays for itself in between two weeks and ten");
    check(steady, "in no city does one fail with ordinary sense, or run away");
    check(bounded, "a business with everything earns more, and not without end");
    check(priceOk, "the best price is near the usual one");
    {
        // Saved in the middle and gone on with, it is the same business to the cent.
        const Out a = run(FirmKind::Bodega, Way(), 4);
        TradeFirm f; TradeReader r(a.text);
        bool ok = r.next() && r.is("firm") && f.take(r);
        TradeWriter w; f.save(w);
        check(ok && w.text() == a.text, "saved, loaded and saved again it is the same text");
        // Spoiled saves: letters changed at random must not break anything.
        TradeRand x(9);
        for (int i = 0; i < 300; ++i) {
            std::string t = a.text;
            for (int k = 0; k < 12; ++k) t[(size_t)x.dice((int)t.size())] = (char)(32 + x.dice(90));
            TradeFirm g; TradeReader rr(t); TradeMarket mk(3); TradeBank bk; TradeTax tx; std::vector<FirmWord> fw; std::vector<StaffWord> sw; TradeRand q(4);
            while (rr.next()) if (rr.is("firm") && g.take(rr)) { TradeHour h; h.day = 400; for (h.hour = 0; h.hour < 24; ++h.hour) g.hour(h, mk, q); g.midnight(400, mk, bk, tx, q, fw, sw); }
        }
        check(true, "300 spoiled saves are survived");
    }
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
