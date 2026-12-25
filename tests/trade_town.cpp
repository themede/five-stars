// The whole economy for years in many cities, played by five sorts of people. Nobody may be
// ruined by doing nothing, nobody may find a machine that prints money, and the books must
// agree with the bank to the cent.
//   bash tools/city/quick.sh 'src/game/Trade*.cpp src/game/Shops.cpp src/world/NyTradeThings.cpp' trade_town
#include "../src/game/TradeTown.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <thread>
using namespace pm;
static int g_failed = 0;
static void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); g_failed += !ok; }

enum class Way { Nobody, Careful, Greedy, Landlord, Careless };
static const char* const kWay[] = { "does nothing", "careful owner", "greedy on credit", "landlord", "careless owner" };
struct Result { double owned = 0, half = 0, quarter = 0; int firms = 0, flats = 0, lost = 0, words = 0; bool sane = true; std::string text; };

struct Sky { TradeRand r; float t = 14, wet = 0; explicit Sky(uint32_t s) : r(s) {}
    void day(int d) { t = 13 + 13 * TradeDate{ d }.warmth() + 3 * r.bell(); wet = r.chance(.28f) ? r.in(.2f, 1) : 0; } };

static void run(TradeTown& t, int d) { for (int h = 0; h < 24; ++h) t.advance(d, (float)h + .5f); t.advance(d + 1, .1f); }
static void keep(TradeTown& t, Way way) {
    // What an owner does of a morning.
    for (TradeFirm& f : t.firms) {
        if (f.fit < (way == Way::Careless ? .15f : .7f)) t.service(f.id);
        if (way == Way::Careless) continue;
        for (int s = 0; s < 3; ++s) {
            int open = 0; const int from[3] = { 6, 14, 22 };
            for (int h = 0; h < 8; ++h) open += f.isOpen(t.day(), (from[s] + h) % 24);
            if (open < 4) continue;
            int have = 0; for (const Worker& w : f.staff) have += w.shift == (Shift)s && w.role == f.info().role;
            const int want = f.info().units ? 2 : 1;
            if (have >= want) continue;
            for (const Worker& w : t.hands.all()) if (w.role == f.info().role) { t.hire(f.id, w.id, (Shift)s); break; }
        }
    }
    for (const StaffWord& s : t.takeStaff()) {
        TradeFirm* f = t.firm(std::atoi(s.text.c_str()));
        if (!f || way == Way::Careless) continue;
        if (s.did == StaffDid::Caught) t.fire(f->id, s.worker);
        if (s.did == StaffDid::WantsMore) if (Worker* w = f->worker(s.worker)) if (w->hand > .4f) { w->wage = s.sum; w->mood = std::min(1.0f, w->mood + .2f); }
    }
    for (Flat& f : t.flats.all()) {
        Cents c = 0;
        if (f.fault != FlatFault::None && way != Way::Careless) t.flats.mend(f.id, t.bank, c);
        if (!f.let()) { int best = -1; float q = 0; for (int i = 0; i < 3; ++i) if (f.looks[i].seed) { const TenantInfo& k = tenantInfo(f.looks[i].kind); const float v = way == Way::Careless ? 1.0f + (float)i : k.pays * k.steady * (float)f.looks[i].offer; if (v > q) { q = v; best = i; } } if (best >= 0) t.flats.letTo(f.id, best, t.day(), t.rand); }
        else if (f.who.behind >= 3 && way != Way::Careless) t.flats.giveNotice(f.id, t.day());
        if (f.fit < .5f && way == Way::Landlord) if (const TradeSpot* s = t.sites.find(f.id)) t.flats.doUp(f.id, t.bank, s->flat.rooms, c);
    }
}
static void grow(TradeTown& t, Way way) {
    if (way == Way::Nobody) return;
    for (const TradeSpot& s : t.sites.all()) {
        if (s.isFlat != (way == Way::Landlord) || t.cannotBuy(s.id())) continue;
        const Cents price = t.asked(s.id());
        if (way == Way::Greedy) { for (double part : { .7, .4, 0.0 }) if (t.wealth() + shareOf(price, part) > price + dollars(150) && t.buy(s.id(), shareOf(price, part))) return; }
        else if (t.wealth() > price + dollars(400) && t.buy(s.id(), 0)) return;
    }
    if (way == Way::Greedy || way == Way::Careful)
        for (TradeFirm& f : t.firms) for (int g = 0; g < (int)firmGear(f.kind).size(); ++g) if (!f.has(g) && t.wealth() > firmGear(f.kind)[(size_t)g].cents + dollars(way == Way::Greedy ? 100 : 500)) { t.gear(f.id, g); break; }
}
static Result play(Way way, uint32_t seed, int days, int start = 1500) {
    auto t = std::make_unique<TradeTown>();
    t->sites.init(nullptr, nullptr); t->reset(seed);
    Result o; Sky sky(seed * 13 + 1);
    int purse = start; t->purse(purse); t->advance(0, 0);
    if (way != Way::Nobody) t->deposit(dollars(start - 50));
    for (int d = 0; d < days; ++d) {
        sky.day(d);
        t->purse(purse); t->weather(sky.t, sky.wet, 0, 0);
        const size_t before = t->firms.size() + t->flats.all().size();
        run(*t, d);
        o.lost += (int)(before - std::min(before, t->firms.size() + t->flats.all().size()));
        o.words += (int)t->takeWords().size();
        keep(*t, way);
        if (d % 3 == 0) grow(*t, way);
        purse += t->takeCash();
        if (purse < 0) o.sane = false;
        const double w = (double)t->owned() / 100;
        if (!std::isfinite(w) || w < -60000 || w > 5e7) o.sane = false;
        if (d == days / 4) o.quarter = w;
        if (d == days / 2) o.half = w;
    }
    o.owned = (double)t->owned() / 100; o.firms = (int)t->firms.size(); o.flats = (int)t->flats.all().size(); o.text = t->save();
    return o;
}

int main() {
    const int seeds = 30;
    std::vector<Result> all[5];
    std::vector<std::thread> pool;
    for (auto& a : all) a.resize(seeds);
    std::vector<int> jobs; for (int i = 0; i < 5 * seeds; ++i) jobs.push_back(i);
    for (int c = 0; c < 7; ++c) pool.emplace_back([&, c] { for (int i = c; i < 5 * seeds; i += 7) all[i % 5][(size_t)(i / 5)] = play((Way)(i % 5), 100u + (uint32_t)(i / 5), 365, i % 5 == 3 ? 6000 : 1500); });
    for (std::thread& x : pool) x.join();
    double mean[5] = {}, half[5] = {}, worst[5], best[5]; bool sane = true; int lost[5] = {}, words[5] = {};
    for (int w = 0; w < 5; ++w) {
        worst[w] = 1e12; best[w] = -1e12; double q = 0; int f = 0, k = 0;
        for (const Result& r : all[w]) { mean[w] += r.owned / seeds; half[w] += r.half / seeds; q += r.quarter / seeds; worst[w] = std::min(worst[w], r.owned); best[w] = std::max(best[w], r.owned); sane = sane && r.sane; lost[w] += r.lost; f += r.firms; k += r.flats; words[w] += r.words; }
        std::printf("  %-18s $1,500 -> quarter $%.0f, half $%.0f, year $%.0f (worst $%.0f, best $%.0f), %.1f firms, %.1f flats, %d lost, %.1f words a day\n", kWay[w], q, half[w], mean[w], worst[w], best[w], (double)f / seeds, (double)k / seeds, lost[w], (double)words[w] / seeds / 365);
    }
    check(sane, "a year in 30 cities, five ways each: no purse below nothing, no sum beyond reason");
    check(worst[0] > 1480 && best[0] < 1520, "whoever does nothing keeps what he has");
    check(mean[1] > 8000 && worst[1] > 1500, "a careful owner does well in every city");
    check(mean[1] - half[1] < 1.9 * 365 / 2 * 8 * 420, "and grows no faster than eight businesses can earn");
    check(mean[4] < .55 * mean[1], "carelessness costs half of it");
    check(mean[3] > 2500 && mean[3] < mean[1], "flats are slower, and safer");
    check(best[2] < 4 * std::max(1.0, mean[1]), "credit is not a way round it");
    {
        // Saved at any hour and gone on with, everything is the same a month later.
        auto a = std::make_unique<TradeTown>(), b = std::make_unique<TradeTown>();
        a->sites.init(nullptr, nullptr); a->reset(9); b->sites.init(nullptr, nullptr); b->reset(3);
        a->purse(30000); a->advance(0, 0); a->deposit(dollars(29000));
        for (int id : { 1, 11, 41, 1003 }) a->buy(id, id == 41 ? dollars(4000) : 0);
        for (int d = 0; d < 40; ++d) { run(*a, d); keep(*a, Way::Careful); }
        for (int h = 0; h < 11; ++h) a->advance(40, (float)h);
        a->takeCash();
        const std::string text = a->save();
        b->load(text); b->purse((int)(a->pocket() / 100));
        const std::string again = b->save();
        if (again != text) { size_t i = 0, line = 0; while (i < text.size() && i < again.size() && text[i] == again[i]) { if (text[i] == '\n') line = i + 1; ++i; } std::printf("    was: %.150s\n    is:  %.150s\n", text.c_str() + line, again.c_str() + line); }
        check(again == text, "what is loaded is what was saved");
        for (int d = 40; d < 70; ++d) for (int h = d == 40 ? 11 : 0; h < 24; ++h) { a->advance(d, (float)h); b->advance(d, (float)h); }
        std::printf("    %zu bytes; a month on: %s and %s\n", text.size(), tradeMoney(a->owned(), true).c_str(), tradeMoney(b->owned(), true).c_str());
        check(std::llabs(a->owned() - b->owned()) < shareOf(a->owned(), .02), "and goes on the same way");
        TradeRand x(5); int through = 0;
        for (int i = 0; i < 200; ++i) {
            std::string t = text;
            for (int k = 0; k < 30; ++k) t[(size_t)x.dice((int)t.size())] = (char)(32 + x.dice(90));
            auto c = std::make_unique<TradeTown>(); c->sites.init(nullptr, nullptr); c->reset(1); c->load(t); c->purse(100);
            const int day = std::max(0, c->day()); for (int h = 0; h < 30; ++h) c->advance(day + h / 24, (float)(h % 24)); ++through;
        }
        check(through == 200, "two hundred spoiled saves are lived with");
        auto c = std::make_unique<TradeTown>(); c->sites.init(nullptr, nullptr); c->reset(1); c->load(""); c->purse(100); c->advance(5, 3); c->advance(400, 3);
        check(c->day() == 400 && c->firms.empty(), "an old save has no economy and gets one; a leap of a year is survived");
    }
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
