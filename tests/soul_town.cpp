// soul_town.cpp - nine thousand lives on a made-up town of streets, and by the clock alone:
// do they sleep at night, turn up for work, find another shop when one is shut, keep their
// dates, make friends, run out of money, and does it all cost next to nothing?
//   bash tools/city/test.sh soul_town src/game/Soul*.cpp
#include "../src/game/Soul.h"
#include "../src/game/SoulNames.h"
#include "../src/game/FolkBody.h"
#include "soul_grid.h"
#include <chrono>
#include <cstdio>
#include <map>
#include <set>
#include <string>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
template <class... A> static std::string fmt(const char* f, A... a) { char t[300]; std::snprintf(t, sizeof(t), f, a...); return t; }
static double secs() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static void sound(const Souls& w, const char* when) {
    // Everybody is somewhere, once; and nobody has been forgotten by the queue.
    int twice = 0, nowhere = 0, asleep = 0, late = 0, lost = 0;
    std::vector<int> seen(w.all().size(), 0);
    for (int p = 0; p < w.ground().size(); ++p) for (int i : w.here(p)) { ++seen[(size_t)i]; if (w.at(i).place != p) ++lost; }
    for (int i : w.onWay()) if (!w.at(i).going) ++lost;
    for (const Soul& s : w.all()) {
        if (s.going ? seen[(size_t)s.id] != 0 : seen[(size_t)s.id] != 1) ++twice;
        if (!s.going && s.place < 0) ++nowhere;
        if (s.with < 0 && !s.legs && s.wake < w.now() - 0.3 && ++late < 4) std::printf("    overdue by %.1f: %s\n", w.now() - s.wake, w.doing(s.id).c_str());
        if (s.with < 0 && !s.legs && s.wake > w.now() + 40.0) ++asleep;
        if (s.with >= 0 && w.at(s.with).home != s.home) ++lost;
    }
    check(twice + nowhere + late + asleep + lost == 0, fmt("the lists are sound, %s", when).c_str(), fmt("%d in two places, %d nowhere, %d overdue, %d never due, %d wrong", twice, nowhere, late, asleep, lost));
}

constexpr int kDays = 16;
int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    static Souls w;
    double t = secs();
    SoulSettings set;
    w.init(soulGrid(), 7, set);
    std::printf("  %zu people in %zu households, %zu firms, %d names; made in %.2f s\n", w.all().size(), w.homes().size(), w.firms().size(), soulNameCount(), secs() - t);
    t = secs();
    w.live(0.0);
    std::printf("  two days of warming up in %.2f s\n", secs() - t);
    sound(w, "on the first morning");
    {
        std::map<int, int> trades, sizes;
        int own = 0, kids = 0;
        for (const Soul& s : w.all()) { ++trades[(int)s.trade]; kids += s.age < 18; }
        for (const SoulFirm& f : w.firms()) own += f.own;
        for (const SoulHome& h : w.homes()) ++sizes[(int)h.who.size()];
        for (auto& k : trades) std::printf("    %-12s %5d\n", soulTradeName((SoulTrade)k.first), k.second);
        std::set<std::string> names;
        for (const Soul& s : w.all()) names.insert(s.name());
        check(names.size() > w.all().size() * 6 / 10, "they are not all called the same", fmt("%zu names for %zu people", names.size(), w.all().size()));
        check(trades[(int)SoulTrade::Jobless] < (int)w.all().size() / 12, "most have something to do", fmt("%d out of work, %d firms kept by strangers", trades[(int)SoulTrade::Jobless], own));
        double ties = 0; int none = 0;
        for (const Soul& s : w.all()) { ties += (double)s.ties.size(); none += s.ties.empty(); }
        check(ties / (double)w.all().size() > 4.0 && none < (int)w.all().size() / 50, "nobody is an island", fmt("%.1f ties each, %d have none", ties / (double)w.all().size(), none));
    }
    // A Monday, hour by hour.
    std::printf("    hour  asleep  home  work  school  shop  eatery  bar  open air  on the way\n");
    int asleep3 = 0, work11 = 0, bars21 = 0, bars9 = 0, way8 = 0, way3 = 0, lunch = 0, asleep14 = 0;
    const int all = (int)w.all().size();
    for (int h = 0; h < 24; ++h) {
        w.live(h + 0.6);
        int n[9] = {};
        for (const Soul& s : w.all()) {
            if (s.going) { ++n[8]; continue; }
            const SoulStep* d = s.plan.now();
            const MindPlace k = w.ground().at(s.place).kind;
            if (d && d->what == SoulDo::Sleep) ++n[0];
            else if (s.atWork) ++n[2];
            else if (k == MindPlace::House) ++n[1];
            else if (k == MindPlace::School || k == MindPlace::Hall) ++n[3];
            else if (k == MindPlace::Shop) ++n[4];
            else if (k == MindPlace::Eatery || k == MindPlace::Stall) ++n[5];
            else if (k == MindPlace::Bar) ++n[6];
            else ++n[7];
        }
        std::printf("    %4d  %6d %5d %5d  %6d %5d  %6d %4d  %8d  %10d\n", h, n[0], n[1], n[2], n[3], n[4], n[5], n[6], n[7], n[8]);
        if (h == 3) { asleep3 = n[0]; way3 = n[8]; }
        if (h == 11) work11 = n[2];
        if (h == 21) bars21 = n[6];
        if (h == 9) bars9 = n[6];
        if (h == 8) way8 = n[8];
        if (h == 12) lunch = n[5];
        if (h == 14) asleep14 = n[0];
    }
    int workers = 0;
    for (const Soul& s : w.all()) workers += s.firm >= 0;
    check(asleep3 > all * 8 / 10 && asleep14 < all / 12, "they sleep at night and not by day", fmt("%d of %d at half past three, %d in the afternoon", asleep3, all, asleep14));
    check(work11 > workers * 45 / 100, "they are at work in the morning", fmt("%d of %d who have work", work11, workers));
    check(way8 > 6 * std::max(way3, 1), "the streets fill in the morning", fmt("%d on the way at half past eight, %d at half past three", way8, way3));
    check(lunch > all / 60, "they eat at noon", fmt("%d in eateries and at carts", lunch));
    check(bars21 > 4 * std::max(bars9, 1), "bars are for the evening", fmt("%d, and %d in the morning", bars21, bars9));

    // Three weeks.
    t = secs();
    const Souls::Counts c0 = w.counts;
    const long long s0 = w.counts.steps;
    for (int d = 1; d <= kDays; ++d) w.live(24.0 * d + 12.0);
    const double took = secs() - t;
    sound(w, "after sixteen days");
    const Souls::Counts& c = w.counts;
    std::printf("  sixteen days: %.2f s, %lld steps, %.2f us each\n", took, c.steps - s0, 1e6 * took / (double)(c.steps - s0));
    std::printf("  begun / done:");
    for (int i = 1; i < kSoulAims; ++i) std::printf(" %s %lld/%lld,", soulAimInfo((SoulAim)i).name, c.aims[i] - c0.aims[i], c.kept[i] - c0.kept[i]);
    std::printf("\n  came to nothing:");
    for (int i = 1; i < (int)SoulWhy::Count; ++i) std::printf(" %s %lld,", soulWhyName((SoulWhy)i), c.failed[i] - c0.failed[i]);
    std::printf("\n  tried another way %lld, given up %lld; dates %lld, held %lld, stood up %lld; talks %lld, quarrels %lld, made up %lld, new friends %lld, new pairs %lld, parted %lld\n", c.again, c.dropped, c.dates, c.met, c.stoodUp, c.talks, c.quarrels, c.madeUp, c.friends, c.pairs, c.parted);
    std::printf("  late %lld, lost the job %lld, found one %lld, fell ill %lld, things sold %lld\n", c.late, c.fired, c.hired, c.ill, c.sold);
    for (int i = 1; i < kSoulAims; ++i) for (int k = 1; k < (int)SoulWhy::Count; ++k) if (c.lost[i][k] > 1500) std::printf("    %s: %s %lld\n", soulAimInfo((SoulAim)i).name, soulWhyName((SoulWhy)k), c.lost[i][k]);
    { std::map<int, std::pair<int, double>> m; std::map<int, int> b; for (const Soul& s : w.all()) if (s.age >= 18) { auto& x = m[(int)s.trade]; ++x.first; x.second += s.money; b[(int)s.trade] += s.money < 10; } for (auto& k : m) std::printf("    %s: %d, $%.0f each, %d broke\n", soulTradeName((SoulTrade)k.first), k.second.first, k.second.second / k.second.first, b[k.first]); }
    { double l = 0; int e = 0; for (const SoulHome& h : w.homes()) { l += h.larder; e += h.larder < 1; } std::printf("    larders %.1f, %d empty\n", l / w.homes().size(), e); }
    // The day at three hundred frames a minute's worth of game: one frame of a 48 minute day.
    const double frame = took / ((kDays - 0.5) * 24.0) * (24.0 / (48.0 * 60.0)) / 60.0;
    check(frame < 0.0003, "a frame of it is cheap", fmt("%.4f ms at 60 frames a second and a day of 48 minutes", 1e3 * frame));
    check(c.again - c0.again > 500 && c.dropped - c0.dropped < (c.again - c0.again) * 2, "when one way fails they try another", fmt("%lld times, %lld given up", c.again - c0.again, c.dropped - c0.dropped));
    check(c.met - c0.met > all / 4 && c.stoodUp - c0.stoodUp > 10 && (c.stoodUp - c0.stoodUp) * 3 < c.met - c0.met, "dates are kept, mostly", fmt("%lld held, %lld left standing", c.met - c0.met, c.stoodUp - c0.stoodUp));
    int broke = 0, rich = 0, hungry = 0, tired = 0, lonely = 0, fired = 0; double money = 0;
    for (const Soul& s : w.all()) { broke += s.money < 10 && s.age >= 18; rich += s.money > 12000; money += s.money; hungry += s.of(SoulNeed::Food) > 0.93f; tired += s.of(SoulNeed::Sleep) > 0.97f; lonely += s.of(SoulNeed::Company) > 0.9f; }
    fired = (int)(c.fired - c0.fired);
    check(broke > 0 && broke < all / 12 && rich < all / 100, "money comes and goes", fmt("%d have less than ten dollars, %d more than twelve thousand, %.0f on average", broke, rich, money / all));
    check(hungry < all / 30 && tired < all / 60, "nobody starves or walks in their sleep", fmt("%d hungry, %d worn out, %d lonely", hungry, tired, lonely));
    check(fired > 0 && fired < all / 40, "some lose their work", fmt("%d in sixteen days, %lld found some", fired, c.hired - c0.hired));
    check(c.friends > 50 && c.quarrels > 50 && c.madeUp > 20 && c.pairs > 2, "ties change", fmt("%lld friends, %lld quarrels, %lld made up, %lld pairs, %lld parted", c.friends, c.quarrels, c.madeUp, c.pairs, c.parted));
    // No two days alike, and yet the same person.
    {
        int same = 0, asked = 0;
        for (int i = 0; i < all; i += 37) { if (w.at(i).age < 20) continue; ++asked; same += w.at(i).memories.size() < 3; }
        check(same * 10 < asked, "they have something to look back on", fmt("%d of %d remember less than three things", same, asked));
    }
    // The save.
    {
        const std::string text = w.save();
        static Souls v;
        v.init(soulGrid(), 7, set);
        const bool ok = v.load(text);
        int jobs = 0, homes = 0, n = 0;
        for (const Soul& s : w.all()) if (s.changed) { ++n; const Soul& o = v.at(s.id); jobs += s.firm < 0 ? o.firm < 0 : o.firm >= 0 && w.firms()[(size_t)s.firm].place == v.firms()[(size_t)o.firm].place; homes += w.homes()[(size_t)s.home].place == v.homes()[(size_t)o.home].place; }
        check(ok && n > 0 && jobs == n && homes == n && text.size() < 900000, "the save brings back what life has changed", fmt("%zu kB, %d changed, %d jobs and %d homes right", text.size() / 1024, n, jobs, homes));
        v.live(30.0);
        sound(v, "after loading");
        static Souls u;
        u.init(soulGrid(), 7, set);
        check(!u.load("souls 1 99 3\n") && !u.load("") && !u.load("rubbish"), "a save that is none changes nothing", "");
    }
    // Some of them.
    for (int i : { 12, 400, 2222, 5000 }) std::printf("\n%s", w.about(i % all).c_str());
    std::printf("soul_town: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
