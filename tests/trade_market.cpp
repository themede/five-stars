// The morning market over years: nothing runs away, causes are felt and pass, and what
// is saved goes on as if it had not been.
//   bash tools/city/quick.sh 'src/game/Trade*.cpp' trade_market
#include "../src/game/TradeMarket.h"
#include "../src/game/CityEvents.h"
#include "../src/game/Shops.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); g_failed += !ok; }

// A sky with seasons and spells of its own.
struct Sky {
    TradeRand r;
    float wet = 0, off = 0;
    explicit Sky(uint32_t s) : r(s ^ 0x51Cu) {}
    TradeDay day(int d) {
        TradeDay t;
        t.day = d;
        off = off * .75f + 2.4f * r.bell();
        t.degrees = 12.5f + 13.5f * TradeDate{ d }.warmth() + off;
        wet = r.chance(wet > 0 ? .55f : .22f) ? r.in(.2f, 1.0f) : 0.0f;
        (t.degrees < 0 ? t.snow : t.rain) = wet;
        for (int k = 0; k < kCityEventKinds; ++k) if (r.chance(.07f)) t.events |= 1u << k;
        return t;
    }
};

int main() {
    std::printf("goods\n");
    bool sane = true;
    int made = 0;
    for (int k = 0; k < (int)ShopKind::Count; ++k)
        for (int i = 0; i < (int)shopGoods((ShopKind)k).size(); ++i) {
            const ShopMake& m = shopMake(k * 100 + i);
            const ShopItem& it = shopGoods((ShopKind)k)[(size_t)i];
            if (m.share > 0) ++made;
            // Everything that lies on a shelf is made of something, but for what had an owner before.
            const std::string name = it.name;
            if (it.stock > 0 && m.share <= 0 && k != (int)ShopKind::Pawn && name != "First edition, signed" && name != "Dollar bin: Polka Party") { std::printf("    %s is made of nothing\n", it.name); sane = false; }
            if (m.share > .70f) { std::printf("    %s: %.0f%% of the price is material\n", it.name, 100 * m.share); sane = false; }
        }
    std::printf("    %d things with a recipe\n", made);
    check(sane, "what is on a shelf has a recipe, and somebody can live on selling it");

    std::printf("40 cities, two years each\n");
    double low = 1e9, high = 0, meanAll = 0, worstMean = 0, overall[kGoods] = {};
    int n = 0, stuck = 0, causes = 0, edge = 0;
    float indexLow = 9, indexHigh = 0;
    for (uint32_t seed = 1; seed <= 40; ++seed) {
        TradeMarket m(seed);
        Sky sky(seed);
        double sum[kGoods] = {};
        for (int d = 0; d < 730; ++d) {
            m.day(sky.day(d));
            causes += (int)m.takeNews().size();
            for (int g = 0; g < kGoods; ++g) {
                const double l = m.level((Good)g);
                low = std::min(low, l); high = std::max(high, l);
                edge += l < .39 || l > 3.35;
                sum[g] += l; meanAll += l; ++n;
            }
        }
        for (int g = 0; g < kGoods; ++g) {
            const double a = sum[g] / 730;
            worstMean = std::max(worstMean, std::fabs(a - 1));
            overall[g] += a / 40;
        }
        indexLow = std::min(indexLow, m.index()); indexHigh = std::max(indexHigh, m.index());
    }
    for (int g = 0; g < kGoods; ++g)
        if (std::fabs(overall[g] - 1) > .12) { ++stuck; std::printf("    %s is on average at %.2f\n", goodInfo((Good)g).name, overall[g]); }
    std::printf("    levels %.2f .. %.2f, mean %.3f, worst mean off by %.2f, at an edge %.3f%%, news a week %.1f, index %.3f .. %.3f\n",
                low, high, meanAll / n, worstMean, 100.0 * edge / n, causes / (40.0 * 730 / 7), indexLow, indexHigh);
    check(std::fabs(meanAll / n - 1) < .08, "on average things cost what they usually cost");
    check(stuck == 0 && worstMean < .35, "no good is dear or cheap for good, and none for two years in any city");
    check(edge < n / 500, "prices hardly ever stand at their limits");
    check(high > 1.6 && low < .75, "but they do move enough to be worth watching");
    check(indexLow > .9f && indexHigh < 1.2f, "two years do not change what a dollar is worth by a fifth");

    std::printf("causes\n");
    {
        double with = 0, without = 0, later = 0;
        for (uint32_t s = 1; s <= 30; ++s) {
            TradeMarket a(s), b(s);
            Sky x(s), y(s);
            for (int d = 0; d < 100; ++d) {
                if (d == 40) a.begin("docks", 8);
                a.day(x.day(d)); b.day(y.day(d));
                if (d == 47) { with += a.level(Good::Coffee); without += b.level(Good::Coffee); }
                if (d == 80) later += a.level(Good::Coffee) / b.level(Good::Coffee);
            }
        }
        std::printf("    coffee after a week of a dock strike: %.2f, else %.2f; a month later %.2f of the other\n", with / 30, without / 30, later / 30);
        check(with > 1.12 * without, "a dock strike makes coffee dear");
        check(std::fabs(later / 30 - 1) < .1, "and a month later it is forgotten");
    }
    {
        TradeMarket m(5);
        Sky sky(5);
        for (int d = 0; d < 20; ++d) m.day(sky.day(d));
        m.begin("bakers", 4);
        for (int d = 20; d < 23; ++d) m.day(sky.day(d));
        check(m.why(Good::Bread) == "bakers' strike", "a dear thing says why it is dear");
        check(!m.begin("bakers"), "one strike at a time");
        const Cents one = m.quote(Good::Coffee, 1), much = m.quote(Good::Coffee, 9000);
        check(much > 9000 * one, "whoever buys the whole market pays for it");
        const float was = m.store(Good::Coffee);
        m.buy(Good::Coffee, 5000);
        check(m.store(Good::Coffee) < was, "what is bought is gone from the heap");
        // Buying and selling back must never earn anything.
        bool pump = false;
        for (int g = 0; g < kGoods; ++g) for (float u : { 1.0f, 10.0f, 200.0f }) {
            TradeMarket t = m;
            const float take = std::min(u, (float)t.offered((Good)g));
            const Cents paid = t.buy((Good)g, take);
            if (take > 0 && t.sell((Good)g, take) > paid) pump = true;
        }
        check(!pump, "nobody gets rich by buying and selling the same crate");
    }

    std::printf("tips\n");
    {
        int right = 0, said = 0;
        for (uint32_t s = 1; s <= 60; ++s) {
            TradeMarket m(s);
            Sky sky(s);
            for (int d = 0; d < 60; ++d) m.day(sky.day(d));
            TradeRand r(s);
            const std::string t = m.tip(r);
            for (int g = 0; g < kGoods; ++g) {
                if (t.find(goodInfo((Good)g).name) == std::string::npos) continue;
                const bool up = t.find("Buy ") == 0 || t.find("There is not") == 0 || t.find("If I had") == 0;
                const Cents was = m.price((Good)g);
                for (int d = 60; d < 65; ++d) m.day(sky.day(d));
                ++said; right += (m.price((Good)g) > was) == up;
                break;
            }
        }
        std::printf("    right %d of %d\n", right, said);
        check(said > 40 && right > said * 11 / 20, "an old hand is right more often than not");
        check(right < said, "but not always");
    }

    std::printf("keeping\n");
    {
        TradeMarket m(9);
        Sky sky(9);
        for (int d = 0; d < 200; ++d) m.day(sky.day(d));
        m.takeNews();
        TradeWriter w;
        m.save(w);
        const std::string text = w.text();
        TradeMarket k(77);
        TradeReader r(text);
        while (r.next()) if (!k.take(r)) { check(false, "the market knows its own lines"); break; }
        Sky a = sky, b = sky;
        float off = 0;
        for (int d = 200; d < 260; ++d) { m.day(a.day(d)); k.day(b.day(d)); }
        for (int g = 0; g < kGoods; ++g) off = std::max(off, std::fabs(m.level((Good)g) - k.level((Good)g)));
        std::printf("    %zu bytes; sixty days on they differ by %.4f\n", text.size(), off);
        check(off < .01f, "a loaded market goes on as the one that was saved");
        // Broken text must not break anything.
        TradeRand dice(3);
        bool fine = true;
        for (int t = 0; t < 400; ++t) {
            std::string bad = text;
            for (int i = 0; i < 12; ++i) bad[(size_t)dice.dice((int)bad.size())] = (char)(32 + dice.dice(90));
            if (t % 3 == 0) bad.resize((size_t)dice.dice((int)bad.size()));
            TradeMarket q(1);
            TradeReader x(bad);
            while (x.next()) q.take(x);
            for (int d = 0; d < 3; ++d) q.day(sky.day(300 + d));
            for (int g = 0; g < kGoods; ++g) fine = fine && std::isfinite(q.level((Good)g)) && q.price((Good)g) > 0;
        }
        check(fine, "four hundred spoiled saves leave a market that works");
    }
    std::printf("%d failed\n", g_failed);
    return g_failed ? 1 : 0;
}
