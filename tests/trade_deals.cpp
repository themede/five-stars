// Talking a price down, bidding against the room, contracts over their time, and shifts behind six
// counters: each played by hundreds of hands, clever and stupid ones.
//   bash tools/city/quick.sh 'src/game/Trade*.cpp src/game/Shops.cpp src/world/NyTradeThings.cpp' trade_deals
#include "../src/game/TradeDeals.h"
#include "../src/game/TradeWork.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <set>
using namespace pm;
static int g_failed = 0;
static void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); g_failed += !ok; }
static void run(TradeTown& t, int d) { for (int h = 0; h < 24; ++h) t.advance(d, (float)h); t.advance(d + 1, 0); }

int main() {
    {   // ---- talking
        const char* const way[] = { "says yes at once", "bold and stubborn", "middling", "knows how" };
        double paid[4] = {}; int gone[4] = {}; bool sane = true; int longest = 0;
        for (int w = 0; w < 4; ++w) for (uint32_t s = 1; s <= 600; ++s) {
            TradeHaggle h; h.begin(dollars(4000), .4f, true, s);
            int n = 0; Cents was = h.asks();
            while (h.state() == TradeHaggle::Talking && n++ < 60) {
                if (w == 0) h.accept();
                else if (w == 1) h.offer(h.offerFor(0));
                else if (w == 2) h.offer(h.offerFor(1));
                else if (h.can(HaggleMove::Fault)) h.move(HaggleMove::Fault);
                else if (h.can(HaggleMove::Cash)) h.move(HaggleMove::Cash);
                else if (h.patience() < .5f && h.can(HaggleMove::Praise)) h.move(HaggleMove::Praise);
                else if (h.patience() < .3f) h.accept(); else h.offer(h.offerFor(h.patience() > .6f ? 1 : 2));
                sane = sane && h.asks() <= was && h.asks() > dollars(4000) / 2 && !h.said().empty(); was = h.asks();
            }
            longest = std::max(longest, n);
            if (h.state() == TradeHaggle::Agreed) paid[w] += (double)h.asks() / 400000; else ++gone[w];
        }
        for (int w = 0; w < 4; ++w) { paid[w] /= std::max(1, 600 - gone[w]); std::printf("  %-18s pays %.0f%% of what was asked, %d of 600 come away with nothing\n", way[w], 100 * paid[w], gone[w]); }
        check(sane && longest < 40, "a price only comes down, never by half, and every talk ends");
        check(paid[0] == 1.0 && gone[0] == 0, "who says yes pays it");
        check(gone[1] > 300, "an offer that is no offer ends the talk");
        check(paid[3] < .90 && paid[3] > .75 && gone[3] < 60 && paid[3] < paid[2], "reasons are worth more than numbers");
    }
    {   // ---- bidding
        int lots = 0, sold = 0, mine = 0, tricks = 0, places = 0; double spent = 0, worth = 0; bool sane = true;
        for (uint32_t s = 1; s <= 60; ++s) {
            auto t = std::make_unique<TradeTown>(); t->sites.init(nullptr, nullptr); t->reset(s); t->purse(20000); t->advance(0, 0); t->buy(21, 0);
            for (int d = 0; d < 5; ++d) run(*t, d);
            TradeAuction a; a.gather(*t);
            sane = sane && a.day() == 5 && (int)a.lots().size() == TradeAuction::kLots && a.open(5, 15) && !a.open(5, 13) && !a.open(4, 15);
            TradeWriter w; a.save(w); const std::string text = w.text(); TradeAuction b; TradeReader r(text); while (r.next()) b.take(r); TradeWriter w2; b.save(w2); sane = sane && w2.text() == text;
            const std::vector<Lot> all = a.lots();
            const Cents had = t->wealth();
            a.sit(5); int at = -1, steps = 0; Cents limit = 0;
            while (a.sitting() && steps++ < 200000) {
                a.update(.05f, *t);
                if (a.sitting() && a.at() != at) { at = a.at(); ++lots; limit = shareOf(all[(size_t)at].guess, .7); }
                if (a.sitting() && a.at() >= 0 && a.leader() != 0 && a.next() <= limit && a.left() < 3) a.raise(*t);
            }
            sold += a.won(); sane = sane && steps < 20000 && !a.open(5, 16);
            for (const Curio& c : a.takeWon()) { ++mine; spent += (double)c.paid; worth += (double)c.worth(); tricks += !c.real(); sane = sane && !c.name().empty() && !c.story().empty(); }
            for (const Lot& l : all) places += l.what == Lot::Place;
            sane = sane && t->wealth() > had - dollars(30000) && t->wealth() >= 0;
        }
        std::printf("  60 Saturdays, %d lots, %d won at seven tenths of the guess; curios cost $%.0f and are worth $%.0f, %d of %d not what they seem; %d places\n", lots, sold, spent / 100, worth / 100, tricks, mine, places);
        check(sane && lots == 360, "every sale goes from the first lot to the last, and only on Saturdays");
        check(sold > 60 && sold < 260, "the others bid too");
        check(worth > .6 * spent && worth < 2.0 * spent, "it is no way to print money, and no swindle");
        check(places > 10, "now and then somebody has gone broke");
    }
    {   // ---- signing
        int signed_ = 0, ended = 0; double with = 0, without = 0;
        for (uint32_t s = 1; s <= 24; ++s) for (int w = 0; w < 2; ++w) {
            auto t = std::make_unique<TradeTown>(); t->sites.init(nullptr, nullptr); t->reset(s); t->purse(20000); t->advance(0, 0); t->deposit(dollars(19000)); for (int id : { 1, 21, 31 }) t->buy(id, 0);
            TradeContracts c; std::vector<TownWord> out; const Cents was = t->owned();
            for (int d = 0; d < 150; ++d) { run(*t, d); for (TradeFirm& f : t->firms) if (f.staff.empty()) for (const Worker& k : t->hands.all()) if (k.role == f.info().role) { t->hire(f.id, k.id, Shift::Morning); break; }
                c.day(*t, out); if (w) for (const Contract& k : c.all()) if (!k.signed_) { signed_ += c.sign(k.id); break; } }
            for (const TownWord& k : out) ended += k.text.find("has run its time") != std::string::npos;
            TradeWriter q; c.save(q); const std::string text = q.text(); TradeContracts e; TradeReader r(text); while (r.next()) e.take(r); TradeWriter q2; e.save(q2); if (q2.text() != text) check(false, "contracts are saved");
            (w ? with : without) += (double)(t->owned() - was) / 2400;
        }
        std::printf("  %d signed in 24 half years, %d ran their time; three businesses made $%.0f with them and $%.0f without\n", signed_, ended, with, without);
        check(signed_ > 60 && ended > 20 && with > without && with < 1.6 * without, "contracts are worth having, and not more than the business");
    }
    {   // ---- shifts
        const char* const nm[] = { "cart", "news", "bodega", "bar", "garage", "cabs" };
        TradeRand r(4); bool sane = true; std::set<std::string> texts;
        for (int k = 0; k < kFirmKinds; ++k) for (int i = 0; i < 4000; ++i) {
            const WorkTurn t = workTurn((FirmKind)k, (float)(i % 11) / 10.0f, r);
            bool ok = t.n >= 2 && t.n <= 4 && t.right >= 0 && t.right < t.n && t.time > 5 && t.worth > 0 && !t.says.empty() && !t.ask.empty();
            for (int a = 0; a < t.n && ok; ++a) { ok = !t.answer[a].empty() && t.answer[a].size() < 60; for (int b = 0; b < a; ++b) ok = ok && t.answer[a] != t.answer[b]; }
            if (!ok && sane) { std::printf("    %s: %s |", nm[k], t.says.c_str()); for (int a = 0; a < t.n; ++a) std::printf(" [%s]", t.answer[a].c_str()); std::printf(" right %d\n", t.right); }
            sane = sane && ok; texts.insert(t.says);
        }
        std::printf("  24000 customers, %zu different things said\n", texts.size());
        check(sane, "each has two to four answers, no two the same, one of them right");
        double pay[3] = {}; float name[3] = {}; int rank[3] = {};
        for (int w = 0; w < 3; ++w) {                  // guesses; mostly right; always right and quick
            TradeCareer c; TradeRand q(9);
            for (int s = 0; s < 40; ++s) {
                TradeWork k; const FirmKind kind = (FirmKind)(s % kFirmKinds); k.begin(1, kind, false, c.skill[(int)kind], (uint32_t)s + 1);
                int n = 0, last = 0; float in = 0; TradeWork::Done d;
                while (k.on() && n++ < 20000) { if (!k.between() && k.number() != last) { last = k.number(); in = w == 2 ? 1.5f : w == 1 ? 4.0f : 3.0f; } in -= .05f; k.update(.05f, !k.between() && in <= 0 ? (w == 2 || (w == 1 && q.chance(.8f)) ? k.turn().right : q.dice(k.turn().n)) : -1); }
                std::string said; if (k.take(d)) pay[w] += (double)c.finish(d, s / 2, said) / 100; sane = sane && !said.empty() && !k.take(d);
            }
            name[w] = c.name; rank[w] = (int)c.rank();
            TradeWriter tw; c.save(tw); const std::string text = tw.text(); TradeCareer e; TradeReader rr(text); rr.next(); sane = sane && e.take(rr); TradeWriter t2; e.save(t2); sane = sane && t2.text() == text;
        }
        for (int w = 0; w < 3; ++w) std::printf("  %-14s forty shifts: $%.0f, %s (%.0f)\n", w == 0 ? "guesses" : w == 1 ? "mostly right" : "always right", pay[w], workRankName((WorkRank)rank[w]), name[w]);
        check(sane && rank[0] == 0 && rank[1] >= 3 && rank[2] == 5, "a career is made by those who listen");
        check(pay[2] > 2 * pay[0] && pay[2] < 6000, "and is paid like work");
    }
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
