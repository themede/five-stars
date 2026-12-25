// The businesses where they stand, in the whole district, without a window: every site has a place,
// queues walk and stand clear of walls, a shift can be worked, a year goes by through the front door
// of it all (Trade.h), and what it costs a frame.
//   bash tools/city/quick.sh 'src/game/Trade*.cpp src/game/Shops.cpp src/world/NyTradeThings.cpp' trade_scene
#include "incidents_bot.h"
#include "../src/game/Trade.h"
#include <chrono>
#include <cstring>
#include <map>
using namespace pm;
static int g_failed = 0;
static void check(bool ok, const char* what, double n = 0) { std::printf("  %s  %s (%g)\n", ok ? "ok  " : "FAIL", what, n); g_failed += !ok; }
static double ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    static Town town; static WalkNet walk; static Incidents inc; static EventGround solids;
    double t0 = ms();
    town.build(); walk.build(town.net);
    inc.init(town.city, town.net, town.tops, &town.d, walk);
    solids.init(town.city, town.net, town.tops, &town.d);
    if (argc > 1 && !std::strcmp(argv[1], "places")) {                   // the counters and desks there are
        for (const NyPlace& q : town.d.places) if (q.use == NyUse::Work || (q.use == NyUse::Shop && ((ShopKind)q.id == ShopKind::Deli || (ShopKind)q.id == ShopKind::Bar))) std::printf("%s %.0f %.1f %.0f  %s\n", q.use == NyUse::Work ? "work" : (ShopKind)q.id == ShopKind::Bar ? "bar " : "deli", (double)q.pos.x, (double)q.pos.y, (double)q.pos.z, q.name);
        return 0;
    }
    static Trade t; const double t1 = ms(); t.init(&inc.ground(), &town.d, 5);
    std::printf("the district in %.1f s, the sites in %.0f ms\n", (t1 - t0) / 1000, ms() - t1);
    int lost = 0, inWall = 0, noShop = 0;
    for (const TradeSpot& s : t.town.sites.all()) {
        std::printf("    %4d %-30s %7.1f %5.1f %7.1f  yaw %4.0f %s\n", s.id(), s.name().c_str(), (double)s.at.x, (double)s.at.y, (double)s.at.z, (double)(s.yaw * 57.2958f), s.placed ? s.shop.c_str() : "NOWHERE");
        lost += !s.placed; if (!s.placed) continue;
        if (!s.inside && !solids.free(Vec3(s.at.x, .1f, s.at.z), .25f)) { ++inWall; std::printf("      the customer would stand in something\n"); }
        if (s.kind() == FirmKind::Bodega || s.kind() == FirmKind::Bar) noShop += s.shop.empty();
    }
    check(lost == 0, "every business has a place", lost); check(inWall == 0, "and one can stand at it", inWall); check(noShop == 0, "those behind a shop's counter know which", noShop);
    std::printf("    bank %.0f %.0f %.0f  auction %.0f %.0f %.0f\n", (double)t.bankAt().x, (double)t.bankAt().y, (double)t.bankAt().z, (double)t.auctionAt().x, (double)t.auctionAt().y, (double)t.auctionAt().z);
    check(t.bankAt().x != 0 && t.auctionAt().x != 0, "the bank and the auction house are found");

    TradeFeed f; int cash = 0; f.day = 0; f.hour = 12.2f;
    auto step = [&] { f.cash = cash; t.update(f); cash += t.takeCash(); f.press = false; f.choice = -1; };
    step(); t.demo("1,2,3,4,11,12,13,14,51,52,1001,1002"); step();
    {   // Three minutes in front of every stand.
        double worst = 0, sum = 0; long frames = 0, seen = 0, stuck = 0, jumps = 0; int empty = 0, most = 0;
        for (const TradeSpot& s : t.town.sites.all()) {
            if (s.inside || s.isFlat || !s.placed) continue;
            f.player = s.at + Vec3(8, 0, 0); f.eye = f.player + Vec3(0, 1.7f, 0); f.hour = 12.4f;
            std::map<uint32_t, Vec3> was; std::set<uint32_t> who; int top = 0;
            for (int i = 0; i < 180 * 20; ++i) {
                f.dt = .05f; f.seconds += .05; f.hour += .05f / 40;
                const double a = ms(); step(); const double d = ms() - a; sum += d; ++frames; if (i > 2) worst = std::max(worst, d);
                EventScene q; t.scene.addTo(q); top = std::max(top, (int)q.people.size());
                std::map<uint32_t, Vec3> now;
                for (const EventPerson& p : q.people) if (p.pose == EventPose::Walk || p.act != FolkAct::Counter) {
                    if (lengthXZ(p.pos - s.at) > 30) continue;
                    who.insert(p.seed); ++seen;
                    if (lengthXZ(p.pos - s.queue) > 3.0f && !solids.free(Vec3(p.pos.x, .1f, p.pos.z), .12f)) ++stuck;
                    if (auto k = was.find(p.seed); k != was.end() && lengthXZ(k->second - p.pos) > .25f) ++jumps;
                    now[p.seed] = p.pos;
                }
                was = now;
            }
            const auto* pk = t.scene.parks(s.id());
            std::printf("    %-26s %2zu people in three minutes, %d at once, parks %zu, things %zu\n", s.name().c_str(), who.size(), top, pk ? pk->size() : 0, t.scene.things().size());
            most = std::max(most, top); empty += who.size() < 3;
        }
        std::printf("    a frame %.4f ms, the worst %.2f; %ld looks at people\n", sum / (double)frames, worst, seen);
        check(empty == 0, "people come to every stand", empty); check(stuck < seen / 200 + 1, "and walk round what stands there", (double)stuck / (double)std::max(1l, seen));
        check(jumps == 0, "nobody leaps", jumps); check(sum / (double)frames < .1, "what it costs a frame, ms", sum / (double)frames);
        check(most <= 12, "never a crowd", most);
    }
    {   // F at a cart, a shift behind it, ten customers answered.
        const TradeSpot& s = *t.town.sites.find(11);
        f.player = s.at; f.eye = s.at; f.dt = .05f; f.hour = 9; ++f.day; step();
        int site = 0; char line[128]; const TradePlace p = t.here(site); const bool says = t.offer(line, 128);
        f.press = true; step(); TradePlace what = TradePlace::None; const bool opens = t.wants(what, site);
        std::printf("    \"%s\"\n", line); check(p == TradePlace::Site && says && opens && site == 11, "F opens the ledger", site);
        const char* no = t.startWork(11); if (no) std::printf("    %s\n", no);
        int asked = 0, over = 0; for (int i = 0; i < 20 * 600 && t.work.on(); ++i) { if (!t.choices().empty() && i % 40 == 0) { f.choice = 0; ++asked; } step(); over += !t.scene.lines().empty(); }
        check(!no && asked >= 10 && !t.work.on() && over > 100, "a shift from the first to the last customer, and what they say hangs over them", asked);
        for (const TradeNotice& n : t.takeNotices()) std::printf("    %s\n", n.text.c_str());
        t.startWork(11); step(); f.player = s.at + Vec3(30, 0, 0); step(); check(!t.work.on(), "whoever walks away has finished"); 
    }
    {   // A year through the front door, half an hour at a time, saved and taken up again on the way.
        size_t news = 0, notes = 0; bool same = true; double worst = 0; int slow = 0;
        for (int h = 0; h < 364 * 48; ++h) {
            f.hour += .5f; if (f.hour >= 24) { f.hour -= 24; ++f.day; }
            f.degrees = 12 + 14 * std::sin((float)f.day * .0172f); f.rain = (f.day * 7 + (int)f.hour / 8) % 5 == 0 ? .6f : 0;
            const double a = ms(); step(); const double took = ms() - a; worst = std::max(worst, took); if (took > 4) { ++slow; if (slow < 12) std::printf("    day %d %.1f h: %.1f ms\n", f.day, (double)f.hour, took); }
            news += t.takeNews().size(); notes += t.takeNotices().size();
            if (h % 4001 == 4000) { const std::string k = t.save(); static Trade u; u.init(&inc.ground(), &town.d, 5); u.load(k); same = same && u.save() == k; t.load(k); }
        }
        std::printf("    after a year %s, %zu pieces of news, %zu notices, the dearest step %.1f ms, %d over four\n", tradeMoney(t.town.owned()).c_str(), news, notes, worst, slow);
        check(same, "a save in the middle is the same city"); check(news > 20 && news < 500, "the paper has something to write about, and other things too", (double)news);
        check(notes < 1500, "and one is not told of every egg", (double)notes); check(t.town.owned() > 0 && t.town.owned() < dollars(1500000), "nobody owns the city by then", (double)t.town.owned() / 100); check(cash >= 0, "the pocket", cash);
    }
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
