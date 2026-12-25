// The shops with the economy behind them: a favour is a lower price at the till and not only
// words, a strike reaches the card, shelves empty and fill, and without all of it nothing changed.
//   bash tools/city/quick.sh 'src/game/Trade*.cpp src/game/Shops.cpp' trade_shops
#include "../src/game/TradeShelves.h"
#include <cmath>
#include <cstdio>
using namespace pm;
static int g_failed = 0;
static void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); g_failed += !ok; }
static const ShopOffer* find(const std::vector<ShopOffer>& o, int id) { for (const ShopOffer& k : o) if (k.id == id) return &k; return nullptr; }

int main() {
    TradeMarket m(5);
    TradeShelves t(m);
    std::vector<ShopAt> at;
    for (int k = 0; k < (int)ShopKind::Count; ++k) for (int i = 0; i < 4; ++i) {
        at.push_back(shopAt((ShopKind)k, (std::string("House ") + std::to_string(k) + "-" + std::to_string(i)).c_str()));
        t.add((ShopKind)k, at.back().name);
    }
    t.add(at[0].kind, at[0].name);
    check(t.count() == (int)at.size(), "a shop is counted once");
    Shops plain, live;
    int from = 0;
    live.quotes = &t;
    auto day = [&](int d) { TradeDay x; x.day = d; m.day(x); for (int h = 0; h < 24; ++h) t.hour(d, h, 1.0f); };
    {
        // On the first day nothing has happened yet: the same prices as ever.
        int same = 0, all = 0;
        for (const ShopAt& s : at) for (const ShopOffer& o : plain.offers(s, 12.0f, 100000)) { const auto l = live.offers(s, 12.0f, 100000); const ShopOffer* q = find(l, o.id); ++all; same += q && q->price == o.price; }
        std::printf("    %d of %d prices as before\n", same, all);
        check(all > 200 && same == all, "a new city charges what it always did");
    }
    {
        // Every kind of shop, a quarter off: off the card and out of the purse.
        t.now = 9;                                     // no baker is closing yet
        int wrong = 0, seen = 0, taken = 0;
        for (const ShopAt& s : at) {
            const float h = shopHours(s).from + 1.0f;
            const auto before = live.offers(s, h, 100000);
            t.favour[(int)s.kind] = 25;
            for (const ShopOffer& b : before) {
                if (b.price < 4 || b.why != ShopWhy::Fine || b.item().odds) continue;
                const auto l = live.offers(s, h, 100000);
                const ShopOffer* q = find(l, b.id);
                ++seen; t.regard(s, -100);
                if (!q || std::abs((float)q->price - .75f * (float)b.price) > 1.01f || q->note.find("% off") == std::string::npos) { ++wrong; std::printf("    %s, %s: %d then %d (%s)\n", s.name.c_str(), b.item().name, b.price, q ? q->price : -1, q ? q->note.c_str() : "gone"); continue; }
                Shops one = live;
                const ShopResult r = one.buy(s, b.id, h, 100000);
                taken += r.ok && r.cash == -q->price;
            }
            t.favour[(int)s.kind] = 0;
        }
        std::printf("    %d things, %d wrong, %d paid as shown\n", seen, wrong, taken);
        check(seen > 120 && wrong == 0 && taken == seen, "a discount announced is a discount given");
    }
    {
        // A dock strike: coffee dear on the card some days later, with the reason beside it.
        // Begun on a day when nothing else is the matter with coffee.
        int d = 0;
        for (; d < 20 || !m.why(Good::Coffee).empty() || std::fabs(m.level(Good::Coffee) - 1.0f) > .06f; ++d) day(d);
        const ShopAt s = shopAt(ShopKind::Coffee, "House 3-0");
        double before = 0, after = 0; int n = 0; bool why = false; float top = 0;
        for (const ShopOffer& o : live.offers(s, 12, 1000)) { before += t.price(s, o.id, 1000); ++n; }
        check(m.begin("docks", 16, 1.0f), "a strike begins");
        for (int to = d + 18; d < to; ++d) {
            day(d);
            double now = 0;
            for (const ShopOffer& o : live.offers(s, 12, 1000)) { now += t.price(s, o.id, 1000); why = why || o.note.find("strike") != std::string::npos; }
            after = std::max(after, now); top = std::max(top, m.level(Good::Coffee));
        }
        from = d;
        std::printf("    coffee house: %.0f before, %.0f after, coffee itself %.2f\n", before / n, after / n, top);
        check(after > before * 1.01 && why, "the shop charges for a strike and says why");
    }
    {
        // A year: every shelf is empty sometimes and full mostly, no price runs off.
        double fill = 0, empty = 0, count = 0; float lo = 9, hi = 0;
        for (int d = from; d < from + 365; ++d) {
            day(d);
            for (const ShopAt& s : at) for (int i = 0; i < (int)shopGoods(s.kind).size() && i < 12; ++i) {
                const int id = (int)s.kind * 100 + i, full = shopShelf(s, id);
                const float p = (float)t.price(s, id, 1000) / 1000.0f;
                lo = std::min(lo, p); hi = std::max(hi, p);
                if (full <= 0) continue;
                const int now = t.shelf(s, id, full);
                fill += (double)now / full; empty += now == 0; ++count;
            }
        }
        std::printf("    at midnight %.0f%% full, %.1f%% empty; prices %.2f..%.2f of the usual\n", 100 * fill / count, 100 * empty / count, lo, hi);
        check(fill / count > .15 && fill / count < .75 && empty / count < .30, "shelves are used and filled");
        check(lo > .5f && hi < 2.4f, "prices stay prices for a year");
    }
    {
        // Known at the counter, and a deal that lasts till midnight.
        const ShopAt s = shopAt(ShopKind::Hardware, "House 15-1");
        const int id = (int)ShopKind::Hardware * 100, was = t.price(s, id, 1000);
        t.agreed(s, id, 20);
        check(std::abs(t.price(s, id, 1000) - was * .8) < 2, "an agreed price holds");
        for (int h = 0; h < 24; ++h) t.hour(500, h, 1.0f);
        check(t.price(s, id, 1000) > was * .9, "until midnight");
        for (int i = 0; i < 30; ++i) t.bought(s, id, 40);
        check(t.known(s) == 2, "who buys every day is a friend of the house");
        for (int d = 0; d < 900; ++d) t.hour(d, 0, 1.0f);
        check(t.known(s) == 0, "who stays away is forgotten");
    }
    {
        TradeWriter w; m.save(w); t.save(w);
        const std::string text = w.text();
        TradeMarket m2(77); TradeShelves t2(m2);
        for (const ShopAt& s : at) t2.add(s.kind, s.name);
        TradeReader r(text);
        while (r.next()) if (!m2.take(r)) t2.take(r);
        int diff = 0;
        for (const ShopAt& s : at) for (int i = 0; i < (int)shopGoods(s.kind).size() && i < 12; ++i) { const int id = (int)s.kind * 100 + i; diff += t.price(s, id, 1000) != t2.price(s, id, 1000) || t.shelf(s, id, 9) != t2.shelf(s, id, 9); }
        std::printf("    %d differ after a load, %d kB\n", diff, (int)text.size() / 1024);
        check(diff == 0, "saved and loaded, the same shops");
    }
    {   // Asking for less: sometimes, more often where one is known, never twice for the same thing, and it is in the price.
        int yes[2] = {}, n = 0, wrong = 0, again = 0; float off = 0;
        for (int friend_ = 0; friend_ < 2; ++friend_) for (int d = 500; d < 540; ++d) {
            day(d);
            for (const ShopAt& s : at) {
                t.regard(s, friend_ ? 100.0f : -100.0f);
                const auto all = live.offers(s, 12.0f, 100000); if (all.empty()) continue;
                const ShopOffer o = all[(size_t)(d % (int)all.size())];
                const auto a = t.ask(s, o.id); wrong += a.say.empty(); ++n;
                const auto now = live.offers(s, 12.0f, 100000); const ShopOffer* q = find(now, o.id);
                if (a.yes) { ++yes[friend_]; wrong += !q || q->price > o.price; off += q ? 1.0f - (float)q->price / (float)std::max(1, o.price) : 0; } else wrong += !q || q->price < o.price;
                again += t.ask(s, o.id).yes;
            }
        }
        std::printf("    asked %d times: %d strangers and %d friends heard yes, %.0f%% off on average\n", n, yes[0], yes[1], 100.0 * off / std::max(1, yes[0] + yes[1]));
        check(wrong == 0 && again == 0, "what the shopkeeper says is what it costs");
        check(yes[0] > n / 20 && yes[1] > yes[0] * 3 / 2 && yes[1] < n / 2, "worth asking, and worth being known");
    }
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
