// Living somewhere: sixty days of rent and wages, furniture, sleep, visitors, spoiled
// saves, and every page on every screen. No window, no GPU, no city.
//   bash build_ny/homes/mk.sh tests/homes_game.cpp game && build_ny/homes/homes_game.exe [pictures]
// (Not tests/homes.cpp: its object file would have the name of the game's.)
#include "ui_raster.h"
#include "../src/game/HomesScreen.h"
#include <chrono>
#include <cstring>
#include <set>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); g_failed += !ok; }

static Vec3 inside(HomeKind k) { return homePlan(k).spot(HomeSpotKind::Desk).at; }

// The game, as far as Homes can tell: a purse, a clock, a body.
struct Life {
    Homes homes;
    HomesFeed f;
    float strain = 0;
    int   notes = 0;
    explicit Life(int cash = 1000) { f.cash = cash; f.feet = Vec3(0, 0, 0); f.hour = 10; }
    HomesOut take(const HomesOut& o) {
        f.cash += o.cash;
        f.health = clampf(f.health + o.health, 0, 100);
        f.hour = std::fmod(f.hour + o.hours, 24.0f);
        f.stars = std::max(0, f.stars - o.stars);
        if (o.outfit != -2) f.outfit = o.outfit;
        notes += !o.say.empty();
        return o;
    }
    void pass(float hours) { for (float t = 0; t < hours; t += .25f) { f.hour = std::fmod(f.hour + .25f, 24.0f); take(homes.update(10.0f, f)); } }
    HomesOut tick() { return take(homes.update(.016f, f)); }
};
// The first empty place where the thing fits.
static int placeFor(const Homes& h, HomeKind k, int thing, const HomesFeed& f) {
    for (int i = 0; i < (int)homePlan(k).slots.size(); ++i) if (h.at(k, i) < 0 && h.fits(thing, k, i, f) == HomeWhy::Fine) return i;
    return -1;
}
static bool put(Life& l, HomeKind k, const char* name) {
    const int t = homeFind(name), s = placeFor(l.homes, k, t, l.f);
    const bool ok = s >= 0 && l.take(l.homes.buyThing(t, 0, k, s, l.f)).good;
    if (!ok) std::printf("    no place for %s in %s\n", name, homePlan(k).name);
    return ok;
}
// Nothing may be in two places, off the list, or where it does not fit.
static bool sound(const Homes& h) {
    std::vector<HomePlaced> all;
    h.standing(all);
    for (size_t i = 0; i < all.size(); ++i) {
        const HomePlaced& p = all[i];
        if (!homeThingValid(p.thing) || p.look < 0 || p.look >= homeThing(p.thing).looks() || !h.lives(p.home)) return false;
        if (p.slot >= (int)homePlan(p.home).slots.size() || !homeThing(p.thing).fits(homePlan(p.home).slots[(size_t)p.slot])) return false;
        for (size_t j = 0; j < i; ++j) if (all[j].home == p.home && (all[j].slot == p.slot || homeClash(all[j], p))) return false;
    }
    for (int k = 0; k < kHomes; ++k) { const HomeState& s = h.state((HomeKind)k); if (s.owed < 0 || s.stash < 0 || s.deposit < 0 || (s.hold == HomeHold::None && s.stash)) return false; }
    return h.playingAt() < (int)all.size();
}

static void terms() {
    std::printf("renting and buying\n");
    Life l(179);
    check(!l.homes.rent(HomeKind::Walkup, l.f).good, "a dollar short is short");
    l.f.cash = 3000;
    check(l.take(l.homes.rent(HomeKind::Walkup, l.f)).good && l.f.cash == 3000 - 180 && l.homes.lives(HomeKind::Walkup), "a week and a deposit");
    check(!l.homes.rent(HomeKind::Walkup, l.f).good, "not twice");
    const int before = l.f.cash;
    check(l.take(l.homes.buy(HomeKind::Walkup, l.f)).good && before - l.f.cash == 2400 - 90, "the deposit counts towards the price");
    l.homes.putBy(HomeKind::Walkup, 100, l.f);
    const int stash = l.homes.state(HomeKind::Walkup).stash, cash = l.f.cash;
    l.take(l.homes.leave(HomeKind::Walkup, l.f));
    check(l.f.cash == cash + 2040 + stash && !l.homes.lives(HomeKind::Walkup), "sold for less, and the brick was emptied");

    bool loses = true, dearer = true;
    for (int k = 0; k < kHomes; ++k) {
        Life t(100000);
        t.take(t.homes.buy((HomeKind)k, t.f)); t.take(t.homes.leave((HomeKind)k, t.f));
        loses = loses && t.f.cash < 100000;
        dearer = dearer && homeTerms((HomeKind)k).price > 20 * homeTerms((HomeKind)k).rent;
        t.f.cash = 100000;
        t.take(t.homes.rent((HomeKind)k, t.f)); t.take(t.homes.leave((HomeKind)k, t.f));
        loses = loses && t.f.cash < 100000;
    }
    check(loses, "coming and going never earns");
    check(dearer, "half a year of rent does not buy a house");
}

static void furniture() {
    std::printf("furniture\n");
    const HomeKind k = HomeKind::Brownstone;
    Life l(60000);
    l.f.feet = inside(k);
    check(l.homes.buyThing(0, 0, k, 0, l.f).say == homeWhyText(HomeWhy::NotYours), "not in somebody else's house");
    l.take(l.homes.buy(k, l.f));
    const float bare = l.homes.comfort(k);
    check(put(l, k, "Iron bedstead") && put(l, k, "Two-seat sofa") && put(l, k, "Table lamp") && put(l, k, "Record player"), "bought and put in place");
    check(l.homes.comfort(k) > bare + 5, "it is more comfortable");
    const int bed = (int)l.homes.items().size() - 4;
    check(l.homes.at(k, l.homes.items()[(size_t)bed].slot) == bed, "the place knows what stands in it");
    const int slot = l.homes.items()[(size_t)bed].slot;
    l.take(l.homes.buyThing(homeFind("Four-poster"), 2, k, slot, l.f));
    check(l.homes.items()[(size_t)bed].slot < 0 && l.homes.boxed() >= 1 && sound(l.homes), "a new bed sends the old one to the boxes");
    check(l.homes.place(bed, k, slot, l.f).good && l.homes.boxed() >= 1, "and back again");
    const int look = l.homes.items()[(size_t)bed].look, paid = l.f.cash;
    check(l.take(l.homes.paint(bed, look + 1, l.f)).good && l.f.cash < paid && !l.homes.paint(bed, look + 1, l.f).good, "paint costs, once");
    check(!l.homes.buyThing(homeFind("Pool cup"), 0, k, 0, l.f).good, "a cup is not for sale");
    check(!l.homes.buyThing(homeFind("Upright piano"), 0, k, slot, l.f).good, "a piano is not a bed");
    HomesFeed on = l.f;
    on.feet = homePlan(k).slots[(size_t)slot].at + Vec3(.1f, 0, .1f);
    check(l.homes.fits(homeFind("Sleigh bed"), k, slot, on) == HomeWhy::InTheWay, "not on top of oneself");

    l.f.awards = 1u << (int)HomeAward::Pool;
    l.tick();
    const int cup = (int)l.homes.items().size() - 1;
    check(homeThing(l.homes.items()[(size_t)cup].thing).award == HomeAward::Pool && !l.homes.sell(cup).good, "a won game sends its cup, and nobody buys it");
    const size_t many = l.homes.items().size();
    l.tick();
    check(l.homes.items().size() == many, "once");

    // Trade in both directions, at random, for a long time: money only gets less.
    uint32_t s = 5;
    auto dice = [&](int n) { s = s * 1664525u + 1013904223u; return (int)((s >> 9) % (uint32_t)n); };
    bool ok = true;
    int worth = 1 << 30;
    for (int i = 0; i < 6000 && ok; ++i) {
        const int n = (int)l.homes.items().size();
        switch (dice(6)) {
        case 0: case 1: l.take(l.homes.buyThing(dice(homeThings()), dice(4), k, dice((int)homePlan(k).slots.size()), l.f)); break;
        case 2: if (n) l.take(l.homes.place(dice(n), k, dice((int)homePlan(k).slots.size()), l.f)); break;
        case 3: if (n) l.take(l.homes.box(dice(n))); break;
        case 4: if (n) l.take(l.homes.sell(dice(n))); break;
        default: if (n) l.homes.play(dice(n)); break;
        }
        int all = l.f.cash;
        for (int j = 0; j < (int)l.homes.items().size(); ++j) all += l.homes.worth(j);
        ok = sound(l.homes) && all <= worth && l.f.cash >= 0 && l.homes.boxed() <= kHomeBoxes;
        worth = all;
    }
    check(ok, "six thousand deals: nothing in two places, no money made");

    // The most comfortable each home can be, and a cheap one.
    bool full = true, cheap = true;
    for (int h = 0; h < kHomes; ++h) {
        Life t(200000);
        t.take(t.homes.buy((HomeKind)h, t.f));
        for (int j = 0; j < (int)homePlan((HomeKind)h).slots.size(); ++j) {
            int best = -1;
            for (int i = 0; i < homeThings(); ++i) if (homeThing(i).price > 0 && t.homes.fits(i, (HomeKind)h, j, t.f) == HomeWhy::Fine && (best < 0 || homeThing(i).comfort > homeThing(best).comfort)) best = i;
            t.take(t.homes.buyThing(best, 0, (HomeKind)h, j, t.f));
        }
        const float most = t.homes.comfort((HomeKind)h);
        Life c(200000);
        c.take(c.homes.rent((HomeKind)h, c.f));
        for (const char* n : { "Mattress on the floor", "Kitchen chair", "Rag rug", "Paper lantern", "Prize-fight poster" }) put(c, (HomeKind)h, n);
        const float some = c.homes.comfort((HomeKind)h);
        std::printf("    %-20s five cheap things %2.0f, all of the best %2.0f of 100\n", homePlan((HomeKind)h).name, (double)some, (double)most);
        full = full && most > 70 && most <= 100; cheap = cheap && some > 12 && some < 50;
    }
    check(full && cheap, "comfort has room to grow everywhere");
}

static void living() {
    std::printf("living there\n");
    const HomeKind k = HomeKind::OverShop;
    Life l(5000);
    l.f.feet = inside(k);
    l.f.hour = 23; l.f.health = 30;
    l.take(l.homes.rent(k, l.f));
    check(l.homes.sleepTill(k, 7, l.f).why == HomeWhy::NoBed, "no bed, no sleep");
    put(l, k, "Mattress on the floor");
    const float poor = l.homes.sleepTill(k, 7, l.f).health;
    put(l, k, "Persian carpet"); put(l, k, "Wing chair"); put(l, k, "Standing lamp"); put(l, k, "Rubber plant"); put(l, k, "Boats in fog");
    const float better = l.homes.sleepTill(k, 7, l.f).health;
    check(better > poor && poor > 20, "a warmer room makes the same night better");
    l.tick();
    const int day = l.homes.day();
    HomesFeed hot = l.f; hot.stars = 2;
    check(!l.homes.sleep(k, 7, hot).good, "nobody sleeps through sirens");
    const HomesOut z = l.take(l.homes.sleep(k, 7, l.f));
    l.tick();
    check(z.good && std::fabs(z.hours - 8) < .01f && std::fabs(l.f.hour - 7) < .01f && l.homes.day() == day + 1, "to seven, and it is the next day");
    check(l.homes.strainScale() < .97f && l.homes.strainScale() > .85f, "rested, a little");
    l.pass(16);
    check(l.homes.strainScale() == 1.0f, "till the evening");
    check(l.homes.mending(l.f) > 0 && l.homes.mending(l.f) < .8f, "wounds close a little at home");

    l.f.health = 20;
    l.pass(4);
    const HomesOut soup = l.take(l.homes.cook(k, 2, l.f));
    check(soup.good && soup.health > 0 && soup.cash < 0 && soup.hours > 0, "soup heals, costs and takes its time");
    check(!l.homes.cook(k, 1, l.f).good, "one is full for a while");
    check(!l.homes.cook(k, homeMeals() - 1, l.f).good, "a Sunday dinner wants a kitchen");
    l.f.clothes = 1u << 7;
    l.tick();
    check(l.take(l.homes.wear(7, l.f)).good && l.f.outfit == 7 && !l.homes.wear(7, l.f).good && !l.homes.wear(9, l.f).good && l.take(l.homes.wear(-1, l.f)).good, "clothes that are there, and no others");
    const int all = l.f.cash;
    l.take(l.homes.putBy(k, 1000000, l.f));
    check(l.homes.state(k).stash == std::min(all, l.homes.stashMost(k)) && l.f.cash + l.homes.state(k).stash == all, "behind the brick, as much as goes in");
    l.take(l.homes.putBy(k, -1000000, l.f));
    check(l.f.cash == all, "and out again");

    // What is in reach.
    std::set<int> seen;
    for (const HomeSpot& s : homePlan(k).spots) { HomesFeed f = l.f; f.feet = s.at; seen.insert((int)l.homes.reach(f).page); }
    check(seen.count((int)HomePage::Desk) && seen.count((int)HomePage::Kitchen) && seen.count((int)HomePage::Wardrobe) && seen.count((int)HomePage::Stash), "every spot offers its page");
    HomesFeed away = l.f; away.feet = Vec3(0, 0, 0);
    check(l.homes.reach(away).page == HomePage::None, "and the street does not");
    away.feet = homePlan(HomeKind::Porch).street;
    check(l.homes.reach(away).page == HomePage::Offer, "but for the board before a house to let");
}

static void visitors() {
    std::printf("visitors\n");
    std::set<std::string> who;
    int knocks = 0, days = 90;
    int cash0 = 20000;
    Life l(cash0);
    const HomeKind k = HomeKind::Porch;
    l.f.feet = inside(k);
    l.take(l.homes.rent(k, l.f));
    put(l, k, "Upright piano"); put(l, k, "Long sofa"); put(l, k, "Aquarium");
    bool ok = true, hours = true;
    int which = 0;
    for (int i = 0; i < days * 96; ++i) {
        l.f.hour = std::fmod(l.f.hour + .25f, 24.0f);
        const bool was = l.homes.caller().here;
        l.take(l.homes.update(5.0f, l.f));
        if (!was && l.homes.caller().here) {
            ++knocks; who.insert(l.homes.caller().who);
            hours = hours && l.f.hour > 9 && l.f.hour < 22;
            HomesFeed d = l.f; d.feet = homePlan(k).spot(HomeSpotKind::Door).at;
            ok = ok && l.homes.reach(d).page == HomePage::Caller;
            l.take(l.homes.answer(which++ % 2, l.f));
        }
        ok = ok && sound(l.homes) && l.f.cash >= 0;
    }
    std::printf("    %d knocks in %d days at home, %zu different; the purse went from %d to %d\n", knocks, days, who.size(), cash0, l.f.cash);
    check(ok, "each can be opened to, either answer, and nothing breaks");
    check(hours, "nobody comes at night");
    check(knocks > days && knocks < 3 * days && who.size() >= 11, "now and then, and not always the same");
    check(l.f.cash < cash0, "they are no living");
    l.f.stars = 0;
    l.homes.knock(l.f, 0);
    check(l.homes.caller().here, "someone waits");
    for (int i = 0; i < 120; ++i) l.take(l.homes.update(1.0f, l.f));
    check(!l.homes.caller().here, "and goes away again");
}

// Sixty days. Somebody who works brings home about what three or four jobs pay.
static void economy() {
    std::printf("sixty days\n");
    struct Plan { const char* who; int wage; bool climbs; };
    for (const Plan& w : { Plan{ "works every day", 130, true }, Plan{ "works now and then", 45, false }, Plan{ "does not work", 0, false } }) {
        Life l(400);
        HomeKind home = HomeKind::Walkup;
        l.take(l.homes.rent(home, l.f));
        l.f.feet = inside(home);
        int moves = 0, lost = -1, least = l.f.cash, bought = -1;
        const char* const want[] = { "Mattress on the floor", "Kitchen chair", "Table lamp", "Paper lantern", "Toaster", "Rag rug", "Iron bedstead", "Two-seat sofa", "Record player", "Tall bookcase" };
        size_t next = 0;
        for (int d = 0; d < 60; ++d) {
            l.pass(12);                                      // out, and at work
            l.f.cash += w.wage; l.f.health = 55;
            if (l.homes.lives(home)) {
                l.f.feet = inside(home);
                if (next < 10 && l.f.cash > homeThing(homeFind(want[next])).price + (w.wage ? 250 : 60)) { put(l, home, want[next]); ++next; }
                if (l.homes.canCook(home, 2, l.f) == HomeWhy::Fine) l.take(l.homes.cook(home, 2, l.f));
                if (w.climbs && l.homes.state(home).hold == HomeHold::Rented && l.f.cash > l.homes.price(home) + 400) { l.take(l.homes.buy(home, l.f)); bought = d; ++moves; }
                l.f.hour = 23;
                l.tick();
                if (l.homes.sleepTill(home, 8, l.f).bed) l.take(l.homes.sleep(home, 8, l.f)); else l.pass(9);
                l.tick();
            } else { if (lost < 0) lost = d; l.pass(12); }
            least = std::min(least, l.f.cash);
        }
        std::printf("    %-20s day %d: $%d in the pocket, comfort %.0f, %s%s\n", w.who, l.homes.day(), l.f.cash, (double)l.homes.comfort(home),
                    l.homes.state(home).hold == HomeHold::Owned ? ("bought on day " + std::to_string(bought)).c_str() : l.homes.lives(home) ? "still renting" : ("put out on day " + std::to_string(lost)).c_str(), sound(l.homes) ? "" : ", unsound");
        if (w.wage > 100) check(l.homes.state(home).hold == HomeHold::Owned && bought > 14 && bought < 55 && l.f.cash > 0 && l.f.cash < homeTerms(HomeKind::Penthouse).price / 4, "the roof is his in a month or so, the penthouse is far");
        else if (w.wage > 0) check(l.homes.lives(home) && least >= 0, "a job now and then keeps the roof");
        else check(!l.homes.lives(home) && lost > 14 && least >= 0 && l.homes.boxed() > 0, "no work, no roof; the things are in boxes and the purse never below nothing");
    }
    // One who owns and does not pay sits in the dark, and still owns.
    Life l(40000);
    l.take(l.homes.buy(HomeKind::Loft, l.f));
    l.homes.putBy(HomeKind::Loft, 0, l.f);
    l.f.cash = 0;
    l.pass(24 * 40);
    check(l.homes.state(HomeKind::Loft).hold == HomeHold::Owned && !l.homes.powered(HomeKind::Loft) && l.homes.canCook(HomeKind::Loft, 0, l.f) == HomeWhy::NoPower, "an owner who does not pay sits in the dark");
    l.f.cash = 9000;
    l.take(l.homes.pay(HomeKind::Loft, l.f));
    check(l.homes.powered(HomeKind::Loft), "till he pays");
    l.take(l.homes.putBy(HomeKind::Loft, 500, l.f));
    const int pocket = l.f.cash, week = l.homes.weekly(HomeKind::Loft);
    l.pass(24 * 7);
    check(l.f.cash == pocket && l.homes.state(HomeKind::Loft).stash == 500 - week, "bills come out of the brick before the pocket");
}

static void saves() {
    std::printf("saves\n");
    Life l(50000);
    l.f.awards = 0x3ff; l.f.clothes = 0x380;
    for (HomeKind k : { HomeKind::Houseboat, HomeKind::Loft }) {
        l.take(k == HomeKind::Loft ? l.homes.rent(k, l.f) : l.homes.buy(k, l.f));
        for (int i = 0; i < homeThings(); i += 3) { const int s = placeFor(l.homes, k, i, l.f); if (s >= 0) l.take(l.homes.buyThing(i, i % 4, k, s, l.f)); }
        l.take(l.homes.putBy(k, 700, l.f));
    }
    l.pass(100);
    const std::string text = l.homes.save();
    Homes b;
    check(b.load(text) && b.save() == text && b.items().size() == l.homes.items().size() && sound(b), "kept and read back, the same to the letter");
    check(!b.load("") && !b.load("shops 1 2 3") && !b.load("homes 99\nday 1 1") && b.save() == text, "what is not ours changes nothing");
    bool ok = true, some = false;
    uint32_t seed = 9;
    Life t(500);
    for (int i = 0; i < 4000 && ok; ++i) {
        Homes c;
        std::string bad = text;
        for (int j = 0; j <= i % 5; ++j) bad = uitest::damage(bad, seed);
        if (!c.load(bad)) continue;
        some = true;
        t.homes = c;
        t.f = HomesFeed(); t.f.cash = 500; t.f.feet = inside(HomeKind::Loft);
        ok = sound(c);
        if (i % 40 == 0) t.pass(200); else t.tick();
        ok = ok && sound(t.homes) && t.f.cash >= 0 && t.homes.comfort(HomeKind::Loft) <= 100 && t.homes.comfort(HomeKind::Loft) >= 0;
        Homes again;
        const bool same = again.load(t.homes.save()) && again.save() == t.homes.save();
        if (!ok || !same) std::printf("    %d: %s\n--- from\n%s\n--- kept\n%s\n--- again\n%s\n", i, same ? "unsound" : "not the same", bad.c_str(), t.homes.save().c_str(), again.save().c_str());
        ok = ok && same;
    }
    check(ok && some, "four thousand spoiled ones do no harm");
    // A line lost is a line lost, not a home.
    std::string cut = text;
    cut.erase(cut.find("door "), cut.find('\n', cut.find("door ")) - cut.find("door "));
    check(b.load(cut) && b.lives(HomeKind::Loft) && b.items().size() == l.homes.items().size(), "the rest is kept");
}

// ---- the pages -----------------------------------------------------------------------------

struct Desk {
    DevUI ui;
    HomesScreen page;
    Life l{ 6000 };
    float w, h;
    explicit Desk(float ww = 1280, float hh = 720, float scale = 1, HomeKind k = HomeKind::Loft, bool filled = true) : w(ww), h(hh) {
        uitest::prepare(ui, scale);
        l.f.feet = inside(k); l.f.cash = 90000; l.f.awards = 5; l.f.clothes = 0x3c1; l.f.health = 40;
        l.take(l.homes.rent(k, l.f));
        l.tick();
        if (filled) for (const char* n : { "Sleigh bed", "Chesterfield", "Record player", "Aquarium", "Train set", "Persian carpet", "Arc lamp", "Toaster", "Large drips", "Copper pans" }) put(l, k, n);
        l.f.cash = 1234;
    }
    void open(HomePage p, HomeKind k = HomeKind::Loft) { page.open({ p, k, -1, "" }, l.homes, l.f); }
    HomesOut step(DevUIInput in, float dt = .016f) { ui.begin((int)w, (int)h, in); const HomesOut o = l.take(page.update(in, dt, l.homes, l.f, w, h, ui)); ui.end(); draw(); return o; }
    HomesOut key(bool DevUIInput::* k, bool fast = false) { DevUIInput in; in.*k = true; in.navFast = fast; return step(in); }
    HomesOut click(const HomesScreen::Box& b) { DevUIInput in; in.mouseX = b.x + .5f * b.w; in.mouseY = b.y + .5f * b.h; in.mouseClicked = true; return step(in); }
    HomesOut button(int i) { return click(page.buttonBox(i, l.homes, l.f, w, h, ui)); }
    HomesScreen::Box row(int i) { return page.rowBox(i, l.homes, l.f, w, h, ui); }
    void draw() { ui.begin((int)w, (int)h, DevUIInput()); page.draw(ui, l.homes, l.f, w, h); ui.end(); }
    uitest::Look look() { draw(); return uitest::look(ui, w, h); }
    bool says(const wchar_t* t) { return look().says(t); }
};

static void pages() {
    std::printf("the pages\n");
    {
        Desk d;
        d.l.take(d.l.homes.leave(HomeKind::Loft, d.l.f)); d.l.f.cash = 1234;
        d.open(HomePage::Offer);
        check(d.says(L"By the week") && d.says(L"Take it for $520"), "the offer says what it costs");
        check(d.button(0).good && d.l.homes.lives(HomeKind::Loft) && !d.page.isOpen(), "clicked, taken, and the page is gone");
        check(d.l.f.cash == 1234 - 520, "and paid for");
    }
    {
        Desk d;
        d.l.f.cash = 5000;
        d.open(HomePage::Desk);
        check(d.says(L"Warehouse loft") && d.says(L"Furnish it"), "the telephone knows this home");
        d.button(0);
        check(d.page.page() == HomePage::Furnish, "to the furniture");
        std::vector<HomePlaced> now, shown;
        d.l.homes.standing(now);
        check(d.page.furniture(d.l.homes, d.l.f, shown) && shown.size() == now.size() + 1, "the chosen piece stands there before it is bought");
        Vec3 a, b;
        check(d.page.eye(a, b) && homePlan(HomeKind::Loft).holds(a), "seen from inside the room");
        const int was = d.page.slot();
        d.key(&DevUIInput::navRight);
        check(d.page.slot() == was + 1, "Right is the next place");
        d.key(&DevUIInput::navLeft);
        d.key(&DevUIInput::navRight, true);
        d.page.furniture(d.l.homes, d.l.f, shown);
        const int look = shown.back().look;
        const size_t had = d.l.homes.items().size();
        check(d.page.slot() == was && look == 1, "with Shift it is the colour");
        check(d.key(&DevUIInput::navActivate).good && d.l.homes.items().size() == had + 1 && d.l.homes.items().back().look == look && d.l.homes.at(HomeKind::Loft, was) == (int)had, "Enter buys it, in that colour, for that place");
        check(d.says(L"stands here") && d.says(L"Move it") && d.says(L"Sell"), "then the page is about one's own");
        d.button(0);
        check(d.says(L"Where to?"), "move");
        d.key(&DevUIInput::navActivate);
        check(d.l.homes.items()[had].slot >= 0 && d.l.homes.items()[had].slot != was && d.page.slot() == d.l.homes.items()[had].slot, "it went, and the page went with it");
        const int cash = d.l.f.cash;
        d.key(&DevUIInput::navUp, true); 
        d.key(&DevUIInput::navActivate);
        check(d.l.f.cash > cash && d.l.homes.items().size() == had, "the last button sells it");
        check(d.page.back(d.l.f, d.l.homes) && d.page.page() == HomePage::Desk && !d.page.back(d.l.f, d.l.homes), "Escape: to the telephone, then out");
    }
    {
        Desk d;
        d.open(HomePage::Desk);
        const int last = 3;
        d.button(last);
        check(d.l.homes.lives(HomeKind::Loft) && d.says(L"Really?"), "notice is asked for twice");
        d.button(last);
        check(!d.l.homes.lives(HomeKind::Loft) && !d.page.isOpen(), "and then given");
    }
    {
        Desk d;
        d.l.f.hour = 22.5f; d.l.tick();
        d.open(HomePage::Sleep);
        check(d.says(L"Up at 7:00"), "seven o'clock is offered");
        check(d.key(&DevUIInput::navActivate).good && std::fabs(d.l.f.hour - 7) < .05f && !d.page.isOpen(), "slept");
        d.open(HomePage::Stash);
        d.click(d.row(1)); d.button(0);
        check(d.l.homes.state(HomeKind::Loft).stash == 200, "two hundred behind the brick");
        d.open(HomePage::Wardrobe);
        d.click(d.row(2)); d.button(0);
        check(d.l.f.outfit == 6, "changed");
        d.l.homes.knock(d.l.f, 8);
        d.open(HomePage::Caller);
        check(d.says(L"ball") && d.button(0).good && !d.page.isOpen(), "a ball thrown down");
    }
    // Every page of every home, every row, on every screen.
    const struct { float w, h, s; } screens[] = { { 1280, 720, 1 }, { 1280, 720, .75f }, { 1366, 768, 1.25f }, { 1920, 1080, 1 }, { 1920, 1080, 1.5f }, { 2560, 1440, 1.75f }, { 3440, 1440, 1 }, { 3440, 1440, 2 } };
    bool fine = true;
    int looks = 0;
    for (const auto& sc : screens)
        for (int h = 0; h < kHomes; ++h) {
            if (h % 4 != (int)(sc.w * .01f) % 4 && h != 3) continue;           // each screen two or three homes; all homes in all
            Desk d(sc.w, sc.h, sc.s, (HomeKind)h);
            for (int p = 1; p < (int)HomePage::Play; ++p) {
                if (p == (int)HomePage::Caller) d.l.homes.knock(d.l.f, 5 + h % 4);
                d.open((HomePage)p, (HomeKind)h);
                const int slots = p == (int)HomePage::Furnish ? (int)homePlan((HomeKind)h).slots.size() : 1;
                for (int q = 0; q < slots; ++q) {
                    const int n = d.page.rows(d.l.homes, d.l.f), by = slots > 1 ? 3 : 1;
                    for (int i = 0; i <= n; i += by) {
                        const uitest::Look l = d.look();
                        ++looks;
                        if (!l.fine()) { if (fine) std::printf("    page %d of %s, place %d, row %d at %.0fx%.0f x%.2f: %ls\n", p, homePlan((HomeKind)h).name, q, i, (double)sc.w, (double)sc.h, (double)sc.s, l.where.c_str()); fine = false; }
                        for (int j = 0; j < by; ++j) d.key(&DevUIInput::navDown);
                    }
                    if (slots > 1) d.key(&DevUIInput::navRight);
                }
            }
        }
    std::printf("    %d looks\n", looks);
    check(fine, "inside the edge and no word on another, eight screens");
}

static void pictures() {
    const struct { float w, h, s; const char* tag; } screens[] = { { 1280, 720, 1, "" }, { 1920, 1080, 1.5f, "_big" }, { 3440, 1440, 1.25f, "_wide" } };
    for (const auto& sc : screens) {
        auto shot = [&](Desk& d, const char* n) { d.draw(); uitest::writeBmp(d.ui, (int)d.w, (int)d.h, (std::string("build_ny/homes/pic/ui_") + n + sc.tag + ".bmp").c_str()); };
        Desk d(sc.w, sc.h, sc.s);
        d.l.f.hour = 22.5f; d.l.tick();
        d.open(HomePage::Desk); shot(d, "desk");
        d.open(HomePage::Offer, HomeKind::Porch); shot(d, "offer");
        d.open(HomePage::Sleep); shot(d, "sleep");
        d.open(HomePage::Kitchen); for (int i = 0; i < 6; ++i) d.key(&DevUIInput::navDown); shot(d, "kitchen");
        d.open(HomePage::Wardrobe); d.key(&DevUIInput::navDown); d.key(&DevUIInput::navDown); shot(d, "wardrobe");
        d.open(HomePage::Stash); shot(d, "stash");
        d.l.f.hour = 15; d.l.homes.knock(d.l.f, 2); d.open(HomePage::Caller); shot(d, "caller");
        d.open(HomePage::Furnish); shot(d, "furnish");
        d.key(&DevUIInput::navDown); d.key(&DevUIInput::navRight, true); d.key(&DevUIInput::navActivate); shot(d, "furnish_own");
        d.button(0); shot(d, "furnish_move");
    }
}

int main(int argc, char** argv) {
    const auto t0 = std::chrono::steady_clock::now();
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    terms();
    furniture();
    living();
    visitors();
    economy();
    saves();
    pages();
    if (argc > 1 && !std::strcmp(argv[1], "pictures")) pictures();
    std::printf("%.1f s\n%s: %d failed\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), g_failed ? "FAILED" : "passed", g_failed);
    return g_failed ? 1 : 0;
}
