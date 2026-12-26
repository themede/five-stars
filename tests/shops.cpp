// What the shops sell, when, for how much and what comes of it; and the page one
// buys on, clicked where it was drawn. No window, no GPU.
//   build_ny\t.bat shops.cpp src\game\ShopMenu.cpp src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp
// With `pictures` it also writes the page to build_ny/ui_shop_*.bmp.
// Shops.cpp is included below: its object file would have the name of the test's.
#include "ui_picture.h"
#include "ui_words.h"
#include "ui_raster.h"
#include "../src/core/Lang.h"
#include "../src/game/Shops.cpp"
#include "../src/game/ShopMenu.h"
#include <cstring>
#include <set>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); g_failed += !ok; }

static float openHour(const ShopAt& s) { const ShopHours h = shopHours(s); return h.always() ? 12.0f : std::fmod(h.from + 1.0f, 24.0f); }
static float shutHour(const ShopAt& s) { const ShopHours h = shopHours(s); return h.always() ? -1.0f : std::fmod(h.from + 23.5f, 24.0f); }
static const ShopOffer* offer(const std::vector<ShopOffer>& v, int id, bool pledge = false) { for (const ShopOffer& o : v) if (o.id == id && o.pledge == pledge) return &o; return nullptr; }
// The first thing of a sort sold by the kind, in this shop.
template <class F> static int first(const ShopAt& s, F&& f) {
    for (int i = 0; i < (int)shopGoods(s.kind).size(); ++i) { const int id = (int)s.kind * 100 + i; if (shopShelf(s, id) != 0 && f(*shopItem(id))) return id; }
    return -1;
}

static void catalogue() {
    std::printf("the catalogue\n");
    bool words = true, sane = true, does = true, letters = true;
    int all = 0;
    for (int k = 0; k < (int)ShopKind::Count; ++k) {
        const std::vector<ShopItem>& g = shopGoods((ShopKind)k);
        std::set<std::string> names;
        words = words && g.size() >= 4 && g.size() < 100;
        for (const ShopItem& i : g) {
            ++all;
            words = words && std::strlen(i.name) > 2 && std::strlen(i.line) > 5 && names.insert(i.name).second;
            for (const char* t : { i.name, i.line }) for (; *t; ++t) letters = letters && *t >= 32 && *t < 127;
            sane = sane && i.price > 0 && i.price < 2000 && std::fabs(i.health) <= 100 && std::fabs(i.core) < 1.5f && i.legs < .9f && i.outfit < 12 && i.stars >= 0 && i.stars <= 5;
            const bool effect = i.health != 0 || i.mend > 0 || i.breath != 0 || i.legs != 0 || i.core != 0 || i.clo > 0 || i.outfit >= 0 || i.hair >= 0 || i.ammo > 0 || i.stars > 0 || i.fit > 0 || i.song >= 0 || i.odds > 0 || i.map || i.radio || i.dry;
            if (!effect && !i.keep) { does = false; std::printf("    %s does nothing\n", i.name); }
        }
    }
    std::printf("  %d things in %d kinds of shop\n", all, (int)ShopKind::Count);
    check(words, "every kind has a shelf, every thing a name of its own and a line");
    check(letters, "in letters the overlay has");
    check(sane, "prices and effects within reason");
    check(does, "everything does something or goes into the bag");
    check(!shopItem(-1) && !shopItem(99) && !shopItem((int)ShopKind::Count * 100), "numbers that are nothing");
}

static void prices() {
    std::printf("prices and hours\n");
    const ShopAt a = shopAt(ShopKind::Deli, "Olmo Deli & Grocery"), again = shopAt(ShopKind::Deli, "Olmo Deli & Grocery");
    bool stable = true;
    int differ = 0, n = 0;
    Shops shops;
    for (int i = 0; i < (int)shopGoods(ShopKind::Deli).size(); ++i) {
        stable = stable && shopPrice(a, i) == shopPrice(again, i) && shopShelf(a, i) == shopShelf(again, i);
    }
    // Over all kinds: on a two dollar roll the difference is less than the dollar prices are kept in.
    for (int k = 0; k < (int)ShopKind::Count; ++k)
        for (int i = 0; i < (int)shopGoods((ShopKind)k).size(); ++i, ++n)
            differ += shopPrice(shopAt((ShopKind)k, "One"), k * 100 + i) != shopPrice(shopAt((ShopKind)k, "Two"), k * 100 + i);
    const std::vector<ShopOffer> before = shops.offers(a, 12, 1000);
    for (int d = 0; d < 3; ++d) { shops.update(1, 23.9f); shops.update(1, .1f); }
    const std::vector<ShopOffer> after = shops.offers(a, 12, 1000);
    for (size_t i = 0; i < before.size() && i < after.size(); ++i) stable = stable && before[i].price == after[i].price;
    check(stable && before.size() == after.size() && shops.day() == 3, "a shop's prices stay what they are, day after day");
    check(differ * 3 > n, "another shop asks something else");
    bool open = true, three = true, fair = true;
    for (int k = 0; k < (int)ShopKind::Count; ++k) for (const char* name : { "One", "Two", "Three", "Four" }) {
        const ShopAt s = shopAt((ShopKind)k, name);
        const ShopHours h = shopHours(s);
        open = open && h.open(openHour(s)) && (h.always() || !h.open(shutHour(s))) && h.open(openHour(s) + 24) && !shopHoursText(h).empty();
        for (int i = 0; i < 3; ++i) three = three && shopShelf(s, k * 100 + i) != 0;
        for (int i = 0; i < (int)shopGoods((ShopKind)k).size(); ++i) { const int p = shopPrice(s, k * 100 + i); fair = fair && p >= 1 && p <= shopItem(k * 100 + i)->price * 1.4f + 1; }
    }
    check(open, "every shop opens and shuts");
    check(three, "the first three things are always sold");
    check(fair, "no price runs away");
    const ShopHours late{ 14, 4 };
    check(late.open(23) && late.open(3.9f) && !late.open(4) && !late.open(13.9f), "a bar is open past midnight");
}

static void buying() {
    std::printf("buying\n");
    const ShopAt deli = shopAt(ShopKind::Deli, "Olmo Deli & Grocery");
    const float noon = openHour(deli);
    Shops shops;
    const int cost = shopPrice(deli, 0);
    ShopResult r = shops.buy(deli, 0, noon, cost - 1);
    check(!r.ok && r.why == ShopWhy::TooDear && r.cash == 0 && !r.say.empty(), "a dollar short is short");
    r = shops.buy(deli, 0, noon, 0);
    check(!r.ok && r.why == ShopWhy::TooDear, "no money, no sandwich");
    r = shops.buy(deli, 0, noon, cost);
    check(r.ok && r.cash == -cost && r.why == ShopWhy::Fine, "the last dollar buys");
    check(!shops.buy(deli, 100, noon, 999).ok && shops.buy(deli, 100, noon, 999).why == ShopWhy::NotSold, "a diner's eggs are not sold in a deli");
    check(!shops.buy(deli, -5, noon, 999).ok && !shops.buy(deli, 99, noon, 999).ok, "nor what does not exist");
    int got = 1;
    while (got < 200 && shops.buy(deli, 0, noon, 999).ok) ++got;
    r = shops.buy(deli, 0, noon, 999);
    check(got == shopShelf(deli, 0) && r.why == ShopWhy::SoldOut && r.cash == 0, "the shelf empties, and then it is sold out");
    const std::vector<ShopOffer> list = shops.offers(deli, noon, 999);
    check(offer(list, 0) && offer(list, 0)->left == 0 && offer(list, 0)->why == ShopWhy::SoldOut, "and the list says so");
    check(shops.buy(shopAt(ShopKind::Deli, "Corner Star Grocery"), 0, 12, 999).ok, "the next deli still has some");
    shops.update(1, 23); shops.update(1, 1);
    check(shops.buy(deli, 0, noon, 999).ok, "filled again after midnight");

    bool shut = true;
    int tried = 0;
    for (int k = 0; k < (int)ShopKind::Count; ++k) {
        const ShopAt s = shopAt((ShopKind)k, "Door");
        if (shopHours(s).always()) continue;
        ++tried;
        const ShopResult c = shops.buy(s, k * 100, shutHour(s), 9999);
        shut = shut && !c.ok && c.why == ShopWhy::Closed && c.cash == 0;
    }
    check(shut && tried > 14, "closed is closed");

    // What it does to one.
    Shops p;
    const ShopAt cafe = shopAt(ShopKind::Coffee, "Tall Order Coffee"), drugs = shopAt(ShopKind::Pharmacy, "Goodwell Pharmacy"), army = shopAt(ShopKind::Surplus, "Depot Army & Navy"), hall = shopAt(ShopKind::Gym, "Iron Bell Boxing Club");
    int id = first(cafe, [](const ShopItem& i) { return i.legs > 0; });
    check(id >= 0 && p.strainScale() == 1.0f && p.buy(cafe, id, openHour(cafe), 99).ok && p.strainScale() < 1.0f, "coffee makes the legs last");
    p.update(9999, 12);
    check(p.strainScale() == 1.0f && p.mending() == 0.0f, "for a while");
    id = first(drugs, [](const ShopItem& i) { return i.health > 0; });
    r = p.buy(drugs, id, openHour(drugs), 999);
    check(r.ok && r.health > 0, "the pharmacy heals");
    id = first(drugs, [](const ShopItem& i) { return i.mend > 0; });
    if (id >= 0) { p.buy(drugs, id, openHour(drugs), 999); float h = 0; for (int i = 0; i < 10000; ++i) { h += p.mending() * .1f; p.update(.1f, 12); } const ShopItem& i = *shopItem(id); check(std::fabs(h - i.mend * i.mendFor) < 1.0f, "and what heals slowly heals as much as it says"); }
    id = first(army, [](const ShopItem& i) { return i.ammo > 0; });
    r = p.buy(army, id, openHour(army), 999);
    check(r.ok && r.ammo == shopItem(id)->ammo, "rounds come by the box");
    const ShopAt rags = shopAt(ShopKind::Clothes, "Harlan Row");
    id = first(rags, [](const ShopItem& i) { return i.outfit >= 0; });
    { r = p.buy(rags, id, openHour(rags), 999); check(id >= 0 && r.ok && r.outfit == p.outfit() && r.stars > 0, "new clothes are worn and hide one"); check(p.buy(rags, id, openHour(rags), 999).why == ShopWhy::HaveIt, "one is enough"); }
    id = first(hall, [](const ShopItem& i) { return i.fit > 0; });
    int rounds = 0;
    while (rounds < 500 && p.buy(hall, id, openHour(hall), 9999).ok) ++rounds;
    p.update(9999, 12);
    check(rounds > 3 && rounds < 500 && p.fitness() == 1.0f && p.strainScale() < .7f && p.strainScale() > .5f, "training stays, up to a point");
}

static void betting() {
    std::printf("betting\n");
    const ShopAt b = shopAt(ShopKind::Betting, "Post Time Betting");
    Shops s;
    long paid = 0, back = 0;
    int won = 0, n = 0;
    for (int i = 0; i < (int)shopGoods(ShopKind::Betting).size(); ++i) {
        const int id = (int)ShopKind::Betting * 100 + i;
        if (shopItem(id)->odds == 0 || shopShelf(b, id) == 0) continue;
        for (int k = 0; k < 4000; ++k, ++n) {
            const int stake = shopPrice(b, id);
            const ShopResult r = s.buy(b, id, openHour(b), 99999);
            paid += stake; back += r.cash + stake; won += r.won;
            if (!r.ok || r.say.empty() || r.won != (r.cash > 0)) { check(false, "a bet is won or lost"); return; }
        }
    }
    std::printf("  %d bets, %d won, %.2f back for each dollar\n", n, won, (double)back / (double)paid);
    check(n > 0 && won > 0 && back < paid && back > paid * .65, "the bookmaker lives, and so does hope");
}

static void pawning() {
    std::printf("selling\n");
    const ShopAt pawn = shopAt(ShopKind::Pawn, "Three Globe Pawn"), other = shopAt(ShopKind::Pawn, "Uncle Max Loans"), tv = shopAt(ShopKind::Electronics, "Loose Wire Electronics");
    const float day = openHour(pawn);
    Shops s;
    const int radio = first(tv, [](const ShopItem& i) { return i.radio; });
    check(s.wanted(pawn, day).empty() && s.sell(pawn, radio, day).why == ShopWhy::NotYours, "nothing to sell at first");
    const int paid = -s.buy(tv, radio, openHour(tv), 9999).cash;
    check(paid > 0 && s.have(radio) == 1 && s.radio(), "a radio in the bag plays");
    check(!s.sell(tv, radio, openHour(tv)).ok, "the shop does not take it back");
    check(s.sell(pawn, radio, shutHour(pawn)).why == ShopWhy::Closed && s.have(radio) == 1, "nor does a shut pawnshop");
    const std::vector<ShopOffer> w = s.wanted(pawn, day);
    const ShopResult r = s.sell(pawn, radio, day);
    check(w.size() == 1 && r.ok && r.cash == w[0].price && r.cash > 0 && r.cash < paid && s.have(radio) == 0 && !s.radio(), "the pawnbroker gives less than it cost");
    check(!s.sell(pawn, radio, day).ok, "once");
    const std::vector<ShopOffer> back = s.offers(pawn, day, 9999);
    const ShopOffer* ticket = offer(back, radio, true);
    check(ticket && ticket->price > r.cash && ticket->left == 1, "it waits behind his glass, dearer");
    check(!offer(s.offers(other, openHour(other), 9999), radio, true), "behind his alone");
    const ShopResult again = ticket ? s.buy(pawn, radio, day, 9999, true) : ShopResult();
    check(again.ok && s.have(radio) == 1 && !offer(s.offers(pawn, day, 9999), radio, true), "and can be bought back");
}

static void keeping() {
    std::printf("saving and loading\n");
    const ShopAt deli = shopAt(ShopKind::Deli, "Olmo Deli & Grocery"), army = shopAt(ShopKind::Clothes, "Harlan Row"), pawn = shopAt(ShopKind::Pawn, "Three Globe Pawn"), tv = shopAt(ShopKind::Electronics, "Loose Wire Electronics"), hall = shopAt(ShopKind::Gym, "Iron Bell Boxing Club");
    Shops a;
    a.update(1, 12);
    for (int i = 0; i < 3; ++i) a.buy(deli, 0, openHour(deli), 999);
    a.buy(army, first(army, [](const ShopItem& i) { return i.outfit >= 0; }), openHour(army), 999);
    a.buy(hall, first(hall, [](const ShopItem& i) { return i.fit > 0; }), openHour(hall), 999);
    const int r1 = first(tv, [](const ShopItem& i) { return i.radio; });
    a.buy(tv, r1, openHour(tv), 999); a.buy(tv, (int)ShopKind::Electronics * 100 + 2, openHour(tv), 999);
    a.sell(pawn, r1, openHour(pawn));
    const std::string line = a.save();
    std::printf("  %s\n", line.c_str());
    Shops b;
    check(line.find('\n') == std::string::npos && b.load(line) && b.save() == line, "one line, and the same line again");
    bool same = b.outfit() == a.outfit() && b.clo() == a.clo() && std::fabs(b.fitness() - a.fitness()) < .001f && b.have(r1) == a.have(r1) && b.day() == a.day();
    for (const ShopAt& s : { deli, army, pawn, tv }) {
        const std::vector<ShopOffer> x = a.offers(s, 12, 500), y = b.offers(s, 12, 500);
        same = same && x.size() == y.size();
        for (size_t i = 0; same && i < x.size(); ++i) same = x[i].id == y[i].id && x[i].price == y[i].price && x[i].left == y[i].left && x[i].why == y[i].why && x[i].have == y[i].have;
    }
    check(same, "shelves, bag, clothes and prices as they were left");
    const std::string was = b.save();
    bool refused = !b.load("") && !b.load("shops 2 1") && !b.load("lamps 1 0 0") && !b.load(line.substr(0, line.size() / 2));
    uint32_t seed = 5;
    for (int i = 0; i < 3000; ++i) { Shops c; c.load(uitest::damage(line, seed)); c.offers(deli, 12, 50); c.clo(); c.wanted(pawn, 12); }
    check(refused && b.save() == was, "a spoilt line changes nothing and breaks nothing");
}

// ================================= the page ==================================
struct Till {
    ShopMenu menu;
    Shops shops;
    DevUI ui;
    uiwords::Seen seen;
    float w = 1280, h = 720, hour = 12;
    int cash = 200;
    explicit Till(ShopKind k, const char* name, float ww = 1280, float hh = 720, float scale = 1) : w(ww), h(hh) { ui.initMeasured(scale); menu.open(shopAt(k, name)); }
    ShopResult frame(DevUIInput in = {}) {
        const ShopResult r = menu.update(in, 1.0f / 60.0f, shops, hour, cash, w, h, ui);
        cash += r.cash;
        seen = uiwords::look(ui, w, h, [&] { menu.draw(ui, shops, hour, cash, w, h); });
        return r;
    }
    ShopResult key(bool DevUIInput::* k) { DevUIInput in; in.*k = true; return frame(in); }
    ShopResult click(const ShopMenu::Box& b) { DevUIInput in; in.mouseX = b.x + .5f * b.w; in.mouseY = b.y + .5f * b.h; in.mouseClicked = in.mouseDown = true; return frame(in); }
    void rest(float s) { for (int i = 0; i < (int)(s * 60); ++i) frame(); }
    bool says(const wchar_t* t) const { return seen.says(t); }
};

static void page() {
    std::printf("the page\n");
    Till t(ShopKind::Deli, "Olmo Deli & Grocery");
    t.frame();
    check(t.menu.isOpen() && t.says(L"Olmo Deli & Grocery") && t.says(L"$200"), "the name and the purse stand at the top");
    ShopResult r = t.key(&DevUIInput::navActivate);
    check(r.ok && r.id == 0 && t.cash == 200 + r.cash, "Enter buys the first thing");
    t.key(&DevUIInput::navDown);
    check(t.menu.selected() == 1, "Down goes down");
    t.key(&DevUIInput::navUp); t.key(&DevUIInput::navUp);
    check(t.menu.selected() == (int)t.shops.offers(t.menu.at(), 12, 1).size() - 1, "and Up from the top to the end");
    const std::vector<ShopOffer> all = t.shops.offers(t.menu.at(), t.hour, t.cash);
    r = t.click(t.menu.rowBox(2, t.w, t.h, t.ui));
    check(r.ok && r.id == all[(size_t)(t.menu.firstShown() + 2)].id, "a click buys the row it is on");
    r = t.click(t.menu.actBox(t.w, t.h, t.ui));
    check(r.ok && t.menu.selected() == t.menu.firstShown() + 2, "the button buys the chosen one");
    t.cash = 0;
    r = t.key(&DevUIInput::navActivate);
    t.frame();
    check(!r.ok && t.cash == 0 && t.menu.said() == "Not enough money" && t.says(L"Not enough money"), "an empty purse is told so");
    check(t.says(L"short"), "and by how much");
    t.menu.close();
    t.cash = 100;
    check(!t.key(&DevUIInput::navActivate).ok && t.cash == 100, "a closed page buys nothing");

    Till night(ShopKind::Hardware, "Mertz & Son Hardware");
    night.hour = shutHour(night.menu.at());
    r = night.key(&DevUIInput::navActivate);
    night.frame();
    check(!r.ok && r.why == ShopWhy::Closed && night.says(L"Closed now."), "at night it says closed");

    Till p(ShopKind::Pawn, "Three Globe Pawn");
    p.hour = openHour(p.menu.at());
    p.cash = 9999;
    p.key(&DevUIInput::navActivate);
    p.key(&DevUIInput::navRight);
    check(p.menu.selling(), "Right turns to pawning");
    const int before = p.cash;
    const bool had = !p.shops.wanted(p.menu.at(), p.hour).empty();
    r = p.key(&DevUIInput::navActivate);
    check(had == r.ok && (!had || p.cash > before), "what was bought can be pawned there");
    p.key(&DevUIInput::navActivate);
    check(p.says(L"nothing in your bag") || !p.shops.wanted(p.menu.at(), p.hour).empty(), "an empty bag is told so");
    p.key(&DevUIInput::navLeft);
    check(!p.menu.selling(), "Left turns back");

    // Every shop, on every screen: inside the edge, no text on another.
    const struct { float w, h, s; } screens[] = { { 1280, 720, 1 }, { 1920, 1080, 1 }, { 3440, 1440, 1.5f }, { 1280, 800, 1.35f }, { 1366, 768, 1.35f }, { 3840, 2160, 2 } };
    bool fine = true; int cut = 0; std::set<std::wstring> dots;
    for (Lang tongue : { Lang::English, Lang::Russian }) for (const auto& sc : screens)
        for (int k = 0; k < (int)ShopKind::Count; ++k) {
            language() = tongue;
            Till m((ShopKind)k, "The Unusually Long Name of a Shop", sc.w, sc.h, sc.s);
            m.hour = openHour(m.menu.at());
            const int n = (int)m.shops.offers(m.menu.at(), m.hour, m.cash).size();
            for (int i = 0; i <= n; ++i) {
                if (i == n / 2) { m.key(&DevUIInput::navActivate); m.rest(.1f); }
                m.key(&DevUIInput::navDown);
                const uiwords::Seen& l = m.seen; cut += l.cut; if (l.cut) dots.insert(l.shortened);
                if (!l.fine()) { if (fine) std::printf("    %s, row %d at %.0fx%.0f: %ls\n", shopKindName((ShopKind)k), i, sc.w, sc.h, l.where.c_str()); fine = false; }
            }
        }
    language() = Lang::English;
    std::printf("  shortened %d times, %zu different\n", cut, dots.size());
    check(fine, "every page of every kind fits six screens");
}

static void pictures() {
    auto shot = [](Till& t, const char* name) { uipic::save(uipic::draw(t.ui, uipic::fitted(uipic::Picture(), (int)t.w, (int)t.h)), std::string("build_test/shops_") + name + ".png"); };
    Till a(ShopKind::Deli, "Olmo Deli & Grocery");
    a.frame(); a.key(&DevUIInput::navActivate); a.rest(.2f); shot(a, "deli");
    Till b(ShopKind::Surplus, "Depot Army & Navy", 1920, 1080, 1.25f);
    b.key(&DevUIInput::navDown); b.key(&DevUIInput::navDown); b.key(&DevUIInput::navDown); shot(b, "surplus");
    Till c(ShopKind::Pawn, "Three Globe Pawn");
    c.cash = 900; c.key(&DevUIInput::navActivate); c.key(&DevUIInput::navDown); c.key(&DevUIInput::navActivate); c.key(&DevUIInput::navRight); c.rest(6); shot(c, "pawn");
    Till d(ShopKind::Hardware, "Mertz & Son Hardware");
    d.hour = 23; d.cash = 12; d.key(&DevUIInput::navActivate); d.frame(); shot(d, "closed");
}

int main(int argc, char** argv) {
    language() = Lang::English;
    catalogue(); prices(); buying(); betting(); pawning(); keeping(); page();
    if (argc > 1 && !std::strcmp(argv[1], "pictures")) pictures();
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
