// What stands on each page. How a page looks is HomesScreen.cpp.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "HomesScreen.h"
#include "HomesScreenPen.h"

namespace pm {
using namespace homeink;
namespace {
std::string when(int day, int today) { return day <= today ? "tonight" : day == today + 1 ? "tomorrow night" : "in " + std::to_string(day - today) + " days"; }
std::string health(float h) { return "+" + std::to_string((int)std::lround(h)) + " health"; }
const char* wonBy(HomeAward a) {
    static const char* const t[(int)HomeAward::Count] = { "Win a game of pool.", "Beat the strongest man at the chess tables.", "Finish a game of darts.", "Ten in a row at the hoop.",
        "Land something over ten pounds.", "Thirty shifts at the wheel of a cab.", "Thirty rounds of parcels.", "Win five races.", "Find thirty things people lost.", "See the story to its end." };
    return a == HomeAward::None ? "" : t[(int)a];
}
const char* giftText(HomeGift g) {
    switch (g) {
    case HomeGift::Sleep: return "To sleep in";
    case HomeGift::Cooking: return "The kitchen cooks more with it";
    case HomeGift::Music: return "It plays";
    case HomeGift::Calm: return "Quiet to be near";
    case HomeGift::Hiding: return "Room to hide more money";
    default: return "";
    }
}
std::string size(const HomeThing& t) {
    char b[64];
    std::snprintf(b, sizeof b, "%.2f wide, %.2f deep, %.2f high", (double)t.w, (double)t.d, (double)t.h);
    return b;
}
}

HomesScreen::Sheet HomesScreen::sheet(const Homes& homes, const HomesFeed& f) const {
    Sheet s;
    s.purse = homeMoney(f.cash);
    s.keys = "Up / Down: choose   Left / Right: button   Enter: do it   Esc: leave";
    switch (m_page) {
    case HomePage::Offer: offerSheet(s, homes, f); break;
    case HomePage::Desk: deskSheet(s, homes, f); break;
    case HomePage::Furnish: furnishSheet(s, homes, f); break;
    case HomePage::Sleep: sleepSheet(s, homes, f); break;
    case HomePage::Kitchen: kitchenSheet(s, homes, f); break;
    case HomePage::Wardrobe: wardrobeSheet(s, homes, f); break;
    case HomePage::Stash: stashSheet(s, homes, f); break;
    case HomePage::Caller:
        s.title = homes.caller().here ? homes.caller().who : "Nobody";
        s.under = "At the door";
        s.bare = homes.caller().here ? homes.caller().says : "Steps, going down.";
        s.head = homePlan(m_home).name;
        s.lines.push_back({ "They will not stand there for ever.", kDim });
        if (homes.caller().here) {
            s.buttons.push_back({ Press::Yes, homes.caller().answer[0], true });
            s.buttons.push_back({ Press::No, homes.caller().answer[1], true });
        }
        s.keys = "Left / Right: answer   Enter: say it   Esc: leave them there";
        break;
    default: break;
    }
    return s;
}

void HomesScreen::offerSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const {
    const HomePlan& p = homePlan(m_home);
    const HomeTerms& t = homeTerms(m_home);
    s.title = p.name;
    s.under = p.address;
    s.rows.push_back({ 0, "By the week", "", homeMoney(homes.entry(m_home)), f.cash >= homes.entry(m_home), false, Vec3() });
    s.rows.push_back({ 1, "For good", "", homeMoney(homes.price(m_home)), f.cash >= homes.price(m_home), false, Vec3() });
    s.art = Art::Plan;
    const bool good = m_row == 1;
    s.head = good ? "Buy it" : "Rent it";
    s.sum = homeMoney(good ? homes.price(m_home) : t.rent) + (good ? "" : " a week");
    s.lines.push_back({ p.line, kDim });
    if (good) s.lines.push_back({ "Dues of " + homeMoney(t.price / 400) + " a week. Sold again, it brings " + homeMoney((int)std::lround((float)t.price * kHomeResale)) + ".", kInk, true });
    else s.lines.push_back({ "The first week and a deposit of one more. The deposit counts if you buy.", kInk, true });
    s.lines.push_back({ "Gas, light and water: about " + homeMoney(t.bills) + " a week", kInk, true });
    s.lines.push_back({ std::to_string(p.slots.size()) + " places for furniture, " + std::to_string(p.rooms.size()) + " rooms and corners", kInk, true });
    const int ask = good ? homes.price(m_home) : homes.entry(m_home);
    s.buttons.push_back({ good ? Press::Buy : Press::Rent, f.cash >= ask ? (good ? "Buy it for " : "Take it for ") + homeMoney(ask) : "You are " + homeMoney(ask - f.cash) + " short", f.cash >= ask });
}

void HomesScreen::deskSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const {
    s.title = "The telephone";
    s.under = homePlan(m_home).name;
    for (int i = 0; i < kHomes; ++i) {
        const HomeKind k = (HomeKind)i;
        const HomeState& h = homes.state(k);
        Row r;
        r.id = i;
        r.name = homePlan(k).name;
        r.note = h.hold == HomeHold::Owned ? "yours" : h.hold == HomeHold::Rented ? "rented" : "";
        r.right = h.owed > 0 ? homeMoney(h.owed) + " due" : h.hold != HomeHold::None ? "paid" : homeMoney(homeTerms(k).rent) + " a week";
        r.can = h.hold != HomeHold::None;
        s.rows.push_back(r);
    }
    const HomeKind k = (HomeKind)std::min(std::max(m_row, 0), kHomes - 1);
    const HomeState& h = homes.state(k);
    s.art = Art::Plan;
    s.head = homePlan(k).name;
    s.lines.push_back({ homePlan(k).address, kDim });
    if (h.hold == HomeHold::None) {
        s.lines.push_back({ homePlan(k).line, kDim });
        s.lines.push_back({ "To let at " + homeMoney(homeTerms(k).rent) + " a week, or " + homeMoney(homeTerms(k).price) + " for good. Go and see it.", kInk, true });
        return;
    }
    s.sum = homeMoney(homes.weekly(k)) + " a week";
    if (h.owed > 0) s.lines.push_back({ "Owed: " + homeMoney(h.owed) + (h.late ? ", and late" : ""), kBad, true });
    s.lines.push_back({ "Next bill " + when(h.due - 1, homes.day()), kInk, true });
    char c[64];
    std::snprintf(c, sizeof c, "Comfort %d of 100", (int)std::lround(homes.comfort(k)));
    s.lines.push_back({ c, kGood, true });
    if (h.hold == HomeHold::Rented) s.lines.push_back({ h.late ? "One more missed week and the lock is changed." : "Deposit " + homeMoney(h.deposit), h.late ? kBad : kDim, true });
    else if (h.late) s.lines.push_back({ "The power is cut off.", kBad, true });
    if (k == m_home) s.buttons.push_back({ Press::Furnish, "Furnish it", true });
    if (h.owed > 0) s.buttons.push_back({ Press::Pay, "Pay " + homeMoney(std::min(h.owed, std::max(f.cash, 0))), f.cash > 0 });
    s.buttons.push_back({ Press::Standing, h.standing ? "Bills: by themselves" : "Bills: by hand", true });
    if (h.hold == HomeHold::Rented && h.owed == 0) s.buttons.push_back({ Press::Buy, "Buy for " + homeMoney(homes.price(k)), f.cash >= homes.price(k) });
    s.buttons.push_back({ Press::Leave, m_sure ? "Really? Once more" : h.hold == HomeHold::Owned ? "Sell for " + homeMoney(homes.resale(k)) : "Give notice", true });
}

int HomesScreen::chosenThing(const Sheet& s, const Homes& homes, int& item, int& look) const {
    item = -1; look = 0;
    if (m_moving >= 0 && m_moving < (int)homes.items().size()) { item = m_moving; look = homes.items()[(size_t)item].look; return homes.items()[(size_t)item].thing; }
    if (s.rows.empty()) return -1;
    const int id = s.rows[(size_t)std::min(m_row, (int)s.rows.size() - 1)].id;
    int thing = id;
    if (id < 0) { item = -id - 1; thing = homes.items()[(size_t)item].thing; look = homes.items()[(size_t)item].look; }
    if (m_look >= 0) look = std::min(m_look, homeThing(thing).looks() - 1);
    return thing;
}

void HomesScreen::furnishSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const {
    const HomePlan& p = homePlan(m_home);
    const HomeSlot& slot = p.slots[(size_t)m_slot];
    const std::vector<HomeItem>& all = homes.items();
    s.title = p.name;
    s.keys = m_moving >= 0 ? "Up / Down: where   Enter: there   Esc: back" : "Arrows: place, piece   Shift: colour, button";
    if (m_moving >= 0 && m_moving < (int)all.size()) {
        const HomeItem& it = all[(size_t)m_moving];
        for (int i = 0; i < (int)p.slots.size(); ++i) {
            if (i == it.slot && it.home == m_home) continue;
            const HomeWhy why = homes.fits(it.thing, m_home, i, f);
            if (why == HomeWhy::NoFit) continue;
            const int there = homes.at(m_home, i);
            s.rows.push_back({ i, std::string(p.slots[(size_t)i].name), there >= 0 ? "taken" : "", p.rooms[(size_t)p.slots[(size_t)i].room].name, why == HomeWhy::Fine, false, Vec3() });
        }
        s.bare = "It goes nowhere else in this home.";
        s.head = homeThing(it.thing).name;
        s.lines.push_back({ "Where to?", kDim });
        if (!s.rows.empty()) {
            const Row& r = s.rows[(size_t)std::min(m_row, (int)s.rows.size() - 1)];
            const int there = homes.at(m_home, r.id);
            if (there >= 0) s.lines.push_back({ std::string(homeThing(all[(size_t)there].thing).name) + " would go into a box.", kGold, true });
            s.buttons.push_back({ Press::MoveHere, r.can ? "Put it there" : homeWhyText(HomeWhy::InTheWay), r.can });
        }
        s.buttons.push_back({ Press::Back, "Leave it", true });
        return;
    }

    // What stands here, what waits in boxes, what the shop has, what is still to be won.
    const int here = homes.at(m_home, m_slot);
    if (here >= 0) s.rows.push_back({ -here - 1, homeThing(all[(size_t)here].thing).name, "", "stands here", true, false, Vec3() });
    for (int i = 0; i < (int)all.size(); ++i)
        if (all[(size_t)i].slot < 0 && homeThing(all[(size_t)i].thing).fits(slot)) s.rows.push_back({ -i - 1, homeThing(all[(size_t)i].thing).name, "", "in a box", true, false, Vec3() });
    std::vector<int> shop;
    for (int i = 0; i < homeThings(); ++i) if (homeThing(i).fits(slot) && (homeThing(i).price > 0 || !homes.won(homeThing(i).award))) shop.push_back(i);
    std::stable_sort(shop.begin(), shop.end(), [](int a, int b) { const HomeThing &x = homeThing(a), &y = homeThing(b); return x.sort != y.sort ? x.sort < y.sort : x.price < y.price; });
    for (int i : shop) s.rows.push_back({ i, homeThing(i).name, "", homeThing(i).price > 0 ? homeMoney(homeThing(i).price) : "to be won", homeThing(i).price > 0 && homeThing(i).price <= f.cash, false, Vec3() });

    int item = -1, look = 0;
    const int thing = chosenThing(s, homes, item, look);
    if (thing < 0) return;
    const HomeThing& t = homeThing(thing);
    s.head = t.name;
    s.art = t.looks() > 1 ? Art::Swatches : Art::None;
    s.sum = item >= 0 ? "yours" : t.price > 0 ? homeMoney(t.price) : "a trophy";
    s.lines.push_back({ t.line, kDim });
    std::vector<HomePlaced> now, then;
    homes.standing(now);
    homes.tried({ m_home, m_slot, thing, look }, item, then);
    const float a = homes.comfortOf(m_home, now), b = homes.comfortOf(m_home, then);
    char c[96];
    if (item == here && item >= 0) std::snprintf(c, sizeof c, "Comfort here: %.0f of 100", (double)a);
    else std::snprintf(c, sizeof c, "Comfort %.0f, with this %.0f", (double)a, (double)b);
    s.lines.push_back({ c, b > a + .05f || item == here ? kGood : b < a - .05f ? kBad : kInk, true });
    if (t.gift != HomeGift::None) s.lines.push_back({ giftText(t.gift), kGold, true });
    if (t.award != HomeAward::None && item < 0) s.lines.push_back({ wonBy(t.award), kGold, true });
    s.lines.push_back({ size(t), kDim, true });

    const HomeWhy why = homes.fits(thing, m_home, m_slot, f);
    if (item < 0) {
        if (t.price > 0) s.buttons.push_back({ Press::BuyThing, why != HomeWhy::Fine ? homeWhyText(why) : f.cash < t.price ? "You are " + homeMoney(t.price - f.cash) + " short" : "Buy for " + homeMoney(t.price), why == HomeWhy::Fine && f.cash >= t.price });
        return;
    }
    if (item == here) s.buttons.push_back({ Press::Move, "Move it", true });
    else s.buttons.push_back({ Press::Place, why == HomeWhy::Fine ? "Put it here" : homeWhyText(why), why == HomeWhy::Fine });
    if (look != all[(size_t)item].look) s.buttons.push_back({ Press::Paint, "Paint it, " + homeMoney(homes.paintCost(thing)), f.cash >= homes.paintCost(thing) });
    if (item == here) s.buttons.push_back({ Press::Box, "Into a box", true });
    if (t.price > 0) s.buttons.push_back({ Press::Sell, "Sell, " + homeMoney(homes.worth(item)), true });
}

void HomesScreen::sleepSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const {
    s.title = "Bed";
    s.under = "It is " + homeHour(f.hour) + ". Until when?";
    for (int i = 1; i <= 23; ++i) {
        const float to = std::fmod(std::floor(f.hour) + (float)i, 24.0f);
        const HomeSleep n = homes.sleepTill(m_home, to, f);
        const std::string hours = homeHour(n.hours);
        s.rows.push_back({ (int)to, homeHour(to), hours, health(n.health), n.why == HomeWhy::Fine, false, Vec3() });
    }
    const Row& r = s.rows[(size_t)std::min(m_row, 22)];
    const HomeSleep n = homes.sleepTill(m_home, (float)r.id, f);
    s.art = Art::Clock;
    s.head = "Up at " + r.name;
    s.lines.push_back({ health(n.health), kGood, true });
    char c[96];
    std::snprintf(c, sizeof c, "Tires %.0f%% slower for the day", (double)(12.0f * n.fresh));
    s.lines.push_back({ c, kGood, true });
    if (n.hours >= 3) s.lines.push_back({ "By then they look for you a little less.", kDim, true });
    s.lines.push_back({ n.fresh > .85f ? "A good bed in a good room." : "A better bed and a warmer room would make more of it.", kDim, true });
    s.buttons.push_back({ Press::Sleep, n.why == HomeWhy::Fine ? "Lie down" : homeWhyText(n.why), n.why == HomeWhy::Fine });
}

void HomesScreen::kitchenSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const {
    s.title = "The kitchen";
    const int have = homes.gifts(m_home, HomeGift::Cooking);
    s.under = have == 0 ? "A pan and a pot" : "A pan, a pot, and " + std::to_string(have) + (have == 1 ? " thing to cook with" : " things to cook with");
    for (int i = 0; i < homeMeals(); ++i) {
        const HomeMeal& m = homeMeal(i);
        s.rows.push_back({ i, m.name, "", homeMoney(m.cost), homes.canCook(m_home, i, f) == HomeWhy::Fine && have >= m.gear, false, Vec3() });
    }
    const int i = std::min(m_row, homeMeals() - 1);
    const HomeMeal& m = homeMeal(i);
    s.head = m.name;
    s.sum = homeMoney(m.cost);
    s.lines.push_back({ m.line, kDim });
    s.lines.push_back({ health(m.health), kGood, true });
    char c[96];
    std::snprintf(c, sizeof c, "Breath back: %.0f%%", (double)(100 * m.breath));
    s.lines.push_back({ c, kGood, true });
    s.lines.push_back({ m.minutes < 60 ? std::to_string(m.minutes) + " minutes" : m.minutes % 60 ? std::to_string(m.minutes / 60) + " hours and a half" : std::to_string(m.minutes / 60) + " hours", kInk, true });
    if (m.gear > 0) s.lines.push_back({ "Wants " + std::to_string(m.gear) + (m.gear == 1 ? " thing" : " things") + " more in the kitchen than a pan", have >= m.gear ? kDim : kBad, true });
    const HomeWhy why = homes.canCook(m_home, i, f);
    s.buttons.push_back({ Press::Cook, why != HomeWhy::Fine ? homeWhyText(why) : have < m.gear ? "Not with one pan" : "Cook it", why == HomeWhy::Fine && have >= m.gear });
}

void HomesScreen::wardrobeSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const {
    s.title = "The wardrobe";
    s.under = "What hangs in it";
    for (int i = -1; i < 12; ++i)
        if (i < 0 || (homes.clothes() >> i & 1u)) s.rows.push_back({ i, homeOutfitName(i), "", f.outfit == i ? "worn" : "", true, true, homeOutfitTint(i) });
    const Row& r = s.rows[(size_t)std::min(m_row, (int)s.rows.size() - 1)];
    s.art = Art::Cloth;
    s.head = r.name;
    s.lines.push_back({ "What a shop sold you hangs here too, in every home you have.", kDim });
    if (f.stars > 0) s.lines.push_back({ "They look for the clothes, not the face.", kGold, true });
    s.buttons.push_back({ Press::Wear, f.outfit == r.id ? "You have it on" : "Put it on", f.outfit != r.id });
}

void HomesScreen::stashSheet(Sheet& s, const Homes& homes, const HomesFeed& f) const {
    const int have = homes.state(m_home).stash, most = homes.stashMost(m_home);
    s.title = "The loose brick";
    s.under = homeMoney(have) + " behind it, room for " + homeMoney(most);
    // Rows are sums: plus goes in, minus comes out; the round millions mean everything.
    const int sums[8] = { 50, 200, 1000, kAll, -50, -200, -1000, -kAll };
    for (int n : sums) {
        const int real = n > 0 ? std::min({ n, std::max(f.cash, 0), most - have }) : std::min(-n, have);
        s.rows.push_back({ n, std::string(n > 0 ? "Put " : "Take ") + (std::abs(n) == kAll ? "all of it" : homeMoney(std::abs(n))), "", homeMoney(std::max(real, 0)), real > 0, false, Vec3() });
    }
    const Row& r = s.rows[(size_t)std::min(m_row, 7)];
    s.head = homeMoney(have);
    s.lines.push_back({ "Hospitals and policemen go through pockets. Nobody goes through walls.", kDim });
    s.lines.push_back({ homes.state(m_home).standing ? "The bills are paid from here first." : "The bills are paid by hand.", kInk, true });
    s.lines.push_back({ "Drawers, lockers and trunks hide more.", kInk, true });
    s.buttons.push_back({ Press::Stash, r.id > 0 ? "Put it there" : "Take it out", r.can });
}

} // namespace pm
