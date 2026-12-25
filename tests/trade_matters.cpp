// Everybody who comes to a business with something to say: each card for each kind of place, each
// answer to it, and nobody answering at all; then years of them with answers given at random.
//   bash tools/city/quick.sh 'src/game/Trade*.cpp src/game/Shops.cpp src/world/NyTradeThings.cpp' trade_matters
#include "../src/game/TradeMatters.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
using namespace pm;
static int g_failed = 0;
static void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); g_failed += !ok; }
static const int kId[kFirmKinds] = { 1, 11, 21, 31, 41, 51 };

struct Keep : TradeTown::Keeper { TradeMatters* m; void save(TradeWriter& w) override { m->save(w); } bool take(TradeReader& r) override { return m->take(r); } };
static std::unique_ptr<TradeTown> town(uint32_t seed, bool rich = true) {
    auto t = std::make_unique<TradeTown>();
    t->sites.init(nullptr, nullptr); t->reset(seed); t->purse(rich ? 200000 : 3000); t->advance(0, 0); t->deposit(dollars(rich ? 199000 : 2900));
    return t;
}
static void run(TradeTown& t, int d) { for (int h = 0; h < 24; ++h) t.advance(d, (float)h); t.advance(d + 1, 0); }
static void hire(TradeTown& t) { for (TradeFirm& f : t.firms) while (f.staff.size() < 4) { Worker w = makeWorker(t.rand.next(), f.info().role, t.day(), .5f); w.id = t.hands.nextId(); w.shift = (Shift)(f.staff.size() % 2); w.since = t.day() - 20; f.staff.push_back(w); } }

int main() {
    // A town with one of each, and a flat with somebody in it, copied by its own save for each try.
    auto base = town(5);
    for (int id : kId) base->buy(id, 0);
    base->buy(1003, 0); for (int i = 0; i < 3; ++i) if (base->flats.letTo(1003, i, 0, base->rand)) break;
    for (int d = 0; d < 12; ++d) run(*base, d);
    if (Flat* f = base->flats.find(1003)) { if (!f->let()) { f->looks[0].seed = 77; f->looks[0].offer = 20000; base->flats.letTo(1003, 0, 12, base->rand); } f->fault = FlatFault::Boiler; f->who.behind = 2; }
    hire(*base);
    base->takeCash();
    const std::string text = base->save();
    int cards = 0, bad = 0, unsaid = 0, wrong = 0, answers = 0, empty = 0, money = 0, longest = 0;
    for (const MatterKind& k : matterKinds()) for (int fk = 0; fk <= kFirmKinds; ++fk) {
        const int id = fk < kFirmKinds ? kId[fk] : 1003;
        if (!(k.firms & (fk < kFirmKinds ? 1u << fk : kMatterFlat))) continue;
        int n = 0;
        for (int which = -1; which < std::max(1, n); ++which) for (int go = 0; go < 3; ++go) {
            auto t = std::make_unique<TradeTown>(); t->sites.init(nullptr, nullptr); t->reset(1); t->load(text); t->purse(1000); t->rand.s = 100u + (uint32_t)go * 77u + (uint32_t)which;
            TradeMatters m;
            const int who = fk < kFirmKinds ? t->firm(id)->staff[0].id : 0;
            t->takeWords();
            m.begin(*t, k.key, id, 4000, who);
            const std::vector<TownWord> said = t->takeWords();
            if (m.open().empty()) { ++cards; if (std::strcmp(k.key, "slate_back") && std::strcmp(k.key, "ahead_over") && said.empty()) { ++unsaid; std::printf("    %s says nothing\n", k.key); } which = 99; break; }
            const MatterCard a = m.card(*t, m.open()[0]), b = m.card(*t, m.open()[0]);
            n = (int)a.answers.size();
            if (go == 0 && which < 0) { ++cards; longest = std::max(longest, (int)a.says.size()); if (n < 2 || n > 4 || a.who.empty() || a.says.size() < 40) { ++bad; std::printf("    %s for %d: %d answers, \"%s\"\n", k.key, id, n, a.says.c_str()); } }
            wrong += a.says != b.says || a.answers.size() != b.answers.size();
            for (size_t i = 0; i < a.answers.size() && i < b.answers.size(); ++i) wrong += a.answers[i].text != b.answers[i].text || a.answers[i].cost != b.answers[i].cost;
            if (which < 0) { for (int d = 12; d < 20 && !m.open().empty(); ++d) { run(*t, d); m.day(*t); } wrong += !m.open().empty() && m.open()[0].id == a.id; continue; }
            const Cents had = t->wealth() + (t->firm(id) ? t->firm(id)->box : 0), cost = a.answers[(size_t)which].cost;
            const std::string r = m.answer(*t, a.id, which);
            ++answers;
            if (r.empty() && a.answers[(size_t)which].can) { ++empty; std::printf("    %s for %d, answer %d: nothing comes of it (%s)\n", k.key, id, which, a.answers[(size_t)which].can ? "could" : "could not"); }
            const Cents has = t->wealth() + (t->firm(id) ? t->firm(id)->box : 0);
            if (cost > 0 && has > had && has - had > 200000) { ++money; std::printf("    %s for %d, answer %d costs %s and brings %s\n", k.key, id, which, tradeMoney(cost).c_str(), tradeMoney(has - had).c_str()); }
        }
    }
    std::printf("  %zu kinds of matter, %d cards, %d answers given, the longest text %d letters\n", matterKinds().size(), cards, answers, longest);
    check(bad == 0, "each has somebody, something and two to four answers");
    check(unsaid == 0, "what needs no answer is said");
    check(wrong == 0, "a card reads the same each time, and goes away when nobody answers");
    check(empty == 0, "every answer that can be given has something come of it");
    check(money == 0, "none is a way to print money");

    // Years, answered at random, and by one who never answers.
    double sum[3] = {}, lost = 0; int came = 0, openMost = 0, days = 0; std::map<std::string, int> kinds; bool sane = true, same = true; double worst = 1e12;
    for (int way = 0; way < 3; ++way) for (uint32_t seed = 1; seed <= 8; ++seed) {
        auto t = town(seed * 7);
        TradeMatters m; Keep k; k.m = &m; t->keeper = &k;
        for (int id : { 1, 21, 31, 41 }) t->buy(id, 0);
        t->buy(1002, 0);
        TradeRand r(seed);
        const double start = (double)t->owned() / 100;
        for (int d = 0; d < 365; ++d) {
            run(*t, d); hire(*t);
            for (Flat& f : t->flats.all()) if (!f.let()) for (int i = 0; i < 3; ++i) if (t->flats.letTo(f.id, i, d, t->rand)) break;
            for (TradeFirm& f : t->firms) if (f.fit < .6f) t->service(f.id);
            if (way < 2) m.day(*t);
            openMost = std::max(openMost, (int)m.open().size());
            if (way == 0) for (int i = 0; i < 4 && !m.open().empty(); ++i) { const Matter o = m.open()[0]; ++kinds[matterKinds()[(size_t)o.kind].key]; const MatterCard c = m.card(*t, o); m.answer(*t, o.id, r.dice((int)c.answers.size())); ++came; }
            ++days;
            const double w = (double)t->owned() / 100;
            sane = sane && std::isfinite(w) && w > -50000 && w < 2e6;
            for (const TradeFirm& f : t->firms) sane = sane && f.fame >= 0 && f.fame <= 1 && f.site.rent > 0 && f.site.rent < 1000000;
        }
        if (way == 0) { const std::string a = t->save(); auto u = std::make_unique<TradeTown>(); TradeMatters m2; Keep k2; k2.m = &m2; u->keeper = &k2; u->sites.init(nullptr, nullptr); u->reset(2); u->load(a); const std::string b = u->save(); if (b != a && same) { size_t i = 0, line = 0; while (i < a.size() && i < b.size() && a[i] == b[i]) { if (a[i] == '\n') line = i + 1; ++i; } std::printf("    was: %.160s\n    is:  %.160s\n", a.c_str() + line, b.c_str() + line); } same = same && b == a; }
        const double got = (double)t->owned() / 100 - start;
        sum[way] += got / 8; if (way == 0) worst = std::min(worst, got); lost += (double)(4 - std::min<size_t>(4, t->firms.size()));
    }
    std::printf("  four businesses and a flat in a year: answered at random %+.0f (worst %+.0f), never answered %+.0f, nobody ever comes %+.0f; %.2f a day to answer, %zu kinds seen, %d open at most\n", sum[0], worst, sum[1], sum[2], came / (8.0 * 365), kinds.size(), openMost);
    check(sane, "nothing runs away in 24 years");
    check(same, "what is remembered is saved to the letter");
    check(kinds.size() * 10 > matterKinds().size() * 6, "most kinds are met in eight years");
    check(came / (8.0 * 365) > .12 && came / (8.0 * 365) < .7, "one in some days, not a crowd");
    check(sum[1] < sum[2] && sum[1] > .3 * sum[2], "never answering costs something, and does not ruin");
    check(sum[0] > .5 * sum[2] && sum[0] < 1.5 * sum[2] && worst > 0, "answering at random is lived with");
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
