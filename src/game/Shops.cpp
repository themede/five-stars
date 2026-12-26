#include "Shops.h"
#include "../core/Math.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace pm {
namespace {

ShopItem thing(const char* name, const char* line, int price, int stock, ShopSort sort) {
    ShopItem i;
    i.name = name; i.line = line; i.price = price; i.stock = stock; i.sort = sort;
    return i;
}
ShopItem eat(const char* n, const char* l, int price, int stock, float health) { return thing(n, l, price, stock, ShopSort::Food).heals(health); }
ShopItem drink(const char* n, const char* l, int price, int stock, float share, float secs) { return thing(n, l, price, stock, ShopSort::Drink).carries(share, secs); }
ShopItem cloth(const char* n, const char* l, int price, int stock, float clo) { return thing(n, l, price, stock, ShopSort::Wear).kept(clo); }
ShopItem rounds(const char* n, const char* l, int price, int stock, int count) { ShopItem i = thing(n, l, price, stock, ShopSort::Rounds); i.ammo = count; return i; }
ShopItem trained(const char* n, const char* l, int price, float fit) { ShopItem i = thing(n, l, price, 0, ShopSort::Sport); i.fit = fit; return i; }
ShopItem horse(const char* n, const char* l, int stake, int odds) { ShopItem i = thing(n, l, stake, 0, ShopSort::Bet); i.odds = odds; return i; }
ShopItem song(const char* n, const char* l, int price, int which) { ShopItem i = thing(n, l, price, 0, ShopSort::Music); i.song = which; return i; }
ShopItem record(const char* n, const char* l, int price, int stock, int which) { ShopItem i = song(n, l, price, which); i.stock = stock; i.keep = true; return i; }
ShopItem gear(const char* n, const char* l, int price, int stock, ShopSort s) { return thing(n, l, price, stock, s).kept(); }
ShopItem haircut(const char* n, const char* l, int price, int look, int stars) { ShopItem i = thing(n, l, price, 0, ShopSort::Service); i.hair = look; i.stars = stars; return i; }
ShopItem radioSet(const char* n, const char* l, int price, int stock) { ShopItem i = gear(n, l, price, stock, ShopSort::Gadget); i.radio = true; return i; }
ShopItem umbrella(const char* n, const char* l, int price, int stock) { ShopItem i = gear(n, l, price, stock, ShopSort::Wear); i.dry = true; return i; }
ShopItem atlas(const char* n, const char* l, int price, int stock) { ShopItem i = gear(n, l, price, stock, ShopSort::Read); i.map = true; return i; }

// Prices are of a cheap avenue; shopPrice() makes them the shop's own.
std::vector<ShopItem> stockOf(ShopKind k) {
    switch (k) {
    case ShopKind::Deli: return {
        eat("Bacon, egg and cheese", "On a roll, wrapped in foil. The city runs on these.", 6, 14, 28),
        eat("Hero, cold cuts", "A foot of bread. Half now, half before you reach the corner.", 9, 10, 40),
        eat("Potato chips", "Mostly air, all salt.", 2, 24, 5),
        eat("Banana", "Two for a dollar, but you only want one.", 1, 20, 6),
        drink("Bottle of water", "Cold, from the back of the case.", 2, 30, .25f, 90).rests(.10f),
        drink("Bodega coffee", "Regular means milk and two sugars.", 2, 0, .35f, 150).warms(.20f),
        drink("Energy drink", "Tastes of batteries. Your legs will not care.", 4, 16, .60f, 80),
        umbrella("Folding umbrella", "Good for one storm, perhaps two.", 8, 6),
        atlas("Avenue guide", "Every counter on every avenue, marked on your map.", 5, 5) };
    case ShopKind::Diner: return {
        eat("Two eggs, any style", "With home fries and toast. Served all night.", 9, 0, 34),
        eat("Cheeseburger deluxe", "Deluxe means the fries.", 13, 0, 48),
        eat("Chicken noodle soup", "A cup of steam with a dinner roll.", 7, 0, 22).warms(.50f).mends(.8f, 40),
        eat("Pancake stack", "Three, and a jug that never empties.", 10, 0, 32).carries(.30f, 200),
        eat("Slice of cherry pie", "From the turning case by the till.", 6, 8, 16),
        drink("Bottomless coffee", "She fills it before you ask.", 3, 0, .40f, 240).warms(.25f),
        drink("Vanilla malted", "The tin comes with it.", 6, 0, .15f, 120).heals(10) };
    case ShopKind::Pizza: return {
        eat("Plain slice", "Fold it. Never a fork.", 3, 0, 14),
        eat("Pepperoni slice", "The small ones that curl into cups.", 4, 0, 18),
        eat("Square slice", "Thick, crisp at the corner.", 4, 12, 20),
        eat("Garlic knots, six", "Nobody will stand near you.", 4, 10, 12),
        eat("Whole pie", "Eighteen inches, tied with string. Three people, or you.", 21, 6, 70),
        drink("Fountain soda", "More ice than soda.", 2, 0, .20f, 90) };
    case ShopKind::Coffee: return {
        drink("Espresso", "Two sips at the bar.", 3, 0, .55f, 120).warms(.10f),
        drink("Flat white", "A leaf drawn on it, gone at the first mouthful.", 5, 0, .45f, 210).warms(.25f),
        drink("Filter, large", "Black, and a great deal of it.", 4, 0, .40f, 300).warms(.35f),
        drink("Cold brew", "Eighteen hours in the making, ninety seconds in the drinking.", 5, 14, .60f, 180).rests(.15f),
        eat("Almond croissant", "Yesterday's, soaked and baked again. Better so.", 5, 9, 14),
        eat("Oat bar", "It chews back.", 4, 12, 12),
        gear("Bag of beans", "Half a pound of the house roast.", 16, 8, ShopSort::Gift) };
    case ShopKind::Bakery: return {
        eat("Everything bagel", "With a schmear, still warm.", 4, 24, 20).warms(.05f),
        eat("Black and white cookie", "Start in the middle.", 3, 18, 9),
        eat("Rye loaf", "Seeded, heavy as a brick.", 7, 10, 26),
        eat("Cinnamon babka", "You meant to share it.", 13, 5, 38),
        eat("Cannoli", "Filled while you watch.", 4, 16, 12),
        eat("Cheesecake, a slice", "Two forks were offered.", 7, 8, 18).mends(.5f, 30) };
    case ShopKind::Bar: return {
        drink("Draught lager", "A short glass and a long face.", 6, 0, -.10f, 120).heals(4),
        drink("Whiskey, neat", "Warms where it goes.", 9, 0, -.15f, 150).warms(.35f).heals(6),
        drink("Club soda and lime", "On the house, says the look. It is not.", 2, 0, .15f, 60),
        eat("Bowl of peanuts", "Shells go on the floor.", 2, 0, 5),
        eat("Pastrami and mustard", "The kitchen shuts when the cook does.", 12, 9, 38),
        song("Jukebox: Slow Train Uptown", "A saxophone and rain on the window.", 1, 0),
        song("Jukebox: Fire Escape", "Loud. The regulars groan.", 1, 1),
        song("Jukebox: Ferry at Four", "Somebody at the end of the bar starts to sing.", 1, 2) };
    case ShopKind::Barber: return {
        haircut("Haircut", "Scissors, and the ball game on the radio.", 22, 1, 1),
        haircut("Skin fade", "Clippers all the way down.", 28, 2, 1),
        haircut("Clean shave", "Hot towel, cut-throat razor, no talking.", 18, 3, 1).rests(.35f),
        haircut("The works", "Cut, shave, tonic. Your mother would walk past you.", 45, 4, 2).rests(.60f),
        gear("Tin of pomade", "Smells of bay leaves.", 11, 9, ShopSort::Gift) };
    case ShopKind::Laundry: return {
        thing("Wash and dry", "Forty minutes in the warm. The blood comes out in cold water.", 7, 0, ShopSort::Service).hides(1).rests(.50f).warms(.45f),
        thing("Drop-off, by the pound", "Folded square and wrapped in blue paper.", 14, 0, ShopSort::Service).hides(1).rests(.20f),
        drink("Vending machine soda", "It takes the dollar on the third try.", 2, 20, .20f, 80),
        cloth("Unclaimed sweater", "Somebody's grandmother knitted it. Ninety days are up.", 9, 3, .25f),
        gear("Box of detergent", "Powder, for a year of washes.", 8, 12, ShopSort::Tool) };
    case ShopKind::Gym: return {
        trained("Hour on the bags", "Three minutes on, one off, till the bell means nothing.", 15, .06f).rests(-.30f),
        trained("Sparring, three rounds", "With somebody who has done it before.", 25, .10f).heals(-12),
        trained("Session with the old man", "He never raises his voice. You will wish he did.", 40, .15f).rests(-.40f),
        thing("Rub-down", "Liniment and hard thumbs.", 20, 0, ShopSort::Service).rests(.80f).mends(1.2f, 45),
        drink("Protein shake", "Chalk, with a banana in it.", 7, 0, .35f, 240).heals(12),
        gear("Hand wraps", "Fifteen feet of cotton, each.", 9, 10, ShopSort::Sport) };
    case ShopKind::Betting: return {
        horse("$5 on Second Avenue Sal", "The favourite. Two to one.", 5, 2),
        horse("$10 on Copper Kettle", "Likes it wet. Four to one.", 10, 4),
        horse("$20 on Slow Elevator", "It is in the name. Nine to one.", 20, 9),
        horse("$50 on Mister Tuesday", "A man in a hat said so. Four to one.", 50, 4),
        horse("$100 on Water Tower", "Even your hand is shaking. Two to one.", 100, 2),
        gear("Racing form", "Tomorrow's losers, today.", 3, 20, ShopSort::Read) };
    case ShopKind::Books: return {
        atlas("Street atlas of the city", "Every counter on every avenue, marked on your map.", 14, 7),
        gear("Paperback detective", "The butler is dead by page nine.", 6, 20, ShopSort::Read),
        gear("Cookbook, stained", "The stains are the good pages.", 12, 6, ShopSort::Read),
        gear("First edition, signed", "To Ruth, with regret. In a glass case.", 180, 1, ShopSort::Read),
        [] { ShopItem i = gear("Boxing, a manual", "How to stand, how to breathe, where not to be.", 18, 3, ShopSort::Read); i.fit = .05f; return i; }(),
        gear("Book of crosswords", "In pencil, if you are honest.", 7, 12, ShopSort::Read),
        gear("Tote bag", "Says you read.", 15, 14, ShopSort::Gift) };
    case ShopKind::Records: return {
        record("Slow Train Uptown, LP", "Tenor, bass, and a drummer who listens.", 24, 5, 0),
        record("Fire Escape, 12 inch", "Four minutes that broke the speakers of a borough.", 14, 7, 1),
        record("Ferry at Four, LP", "Strings. The sleeve is a photograph of fog.", 19, 4, 2),
        record("Dollar bin: Polka Party", "It was a dollar for a reason.", 1, 9, 3),
        radioSet("Pocket radio", "Two batteries and every station in town.", 28, 4),
        gear("Band T-shirt", "They split up before you were born.", 25, 8, ShopSort::Gift) };
    case ShopKind::Clothes: return {
        cloth("Red work jacket", "Canvas, with a pencil pocket.", 68, 5, .20f).dresses(6),
        cloth("Blue zip jacket", "Light, and has been in every crowd you ever saw.", 54, 6, .15f).dresses(7),
        cloth("Mustard overshirt", "They will see you coming.", 49, 6, .12f).dresses(8),
        cloth("Grey field coat", "Four pockets, no opinions.", 95, 4, .35f).dresses(9, 2),
        cloth("Dark city coat", "Down to the knee. Nobody looks twice.", 140, 3, .55f).dresses(10, 2),
        cloth("Sand sports coat", "For lunch with somebody's lawyer.", 120, 3, .30f).dresses(11),
        cloth("Wool scarf", "Six feet of it.", 22, 12, .12f),
        cloth("Knit cap", "Half your heat goes out of the top of you.", 14, 15, .10f) };
    case ShopKind::Shoes: return {
        cloth("Running shoes", "The sole does some of the work.", 85, 6, 0).carries(.35f, 600),
        cloth("High tops", "White for a day.", 75, 7, 0).carries(.20f, 600),
        cloth("Work boots", "Heavy as a debt, dry as a sermon.", 130, 5, .12f),
        cloth("Black oxfords", "For court, or a wedding.", 110, 4, .03f).hides(1),
        cloth("Wool socks, three pair", "The cheapest coat you will ever buy.", 15, 20, .08f),
        thing("Shine and new heels", "Ten minutes, and a story you have heard.", 12, 0, ShopSort::Service).rests(.25f) };
    case ShopKind::Flowers: return {
        gear("Dozen red roses", "You know what you did.", 30, 6, ShopSort::Gift),
        gear("Bunch of tulips", "Wrapped in brown paper.", 12, 12, ShopSort::Gift),
        gear("Carnation", "For the buttonhole.", 2, 25, ShopSort::Gift),
        gear("Fern in a pot", "Wants water and to be spoken to.", 18, 6, ShopSort::Gift),
        thing("Smell of the back room", "Eucalyptus and wet stone. She lets you stand a while.", 1, 0, ShopSort::Service).rests(.40f),
        gear("Cactus", "Wants nothing.", 9, 9, ShopSort::Gift) };
    case ShopKind::Hardware: return {
        gear("Claw hammer", "Hickory, sixteen ounces.", 18, 9, ShopSort::Tool),
        gear("Adjustable wrench", "Fits everything, badly.", 21, 7, ShopSort::Tool),
        gear("Flashlight", "Takes four big batteries and could stop a door.", 24, 8, ShopSort::Tool),
        gear("Roll of duct tape", "The rest of the shop, in one roll.", 7, 20, ShopSort::Tool),
        thing("Cup from the pot", "It stands behind the key machine and tastes of filings.", 2, 0, ShopSort::Drink).rests(.15f).warms(.05f),
        umbrella("Golf umbrella", "A roof with a handle.", 26, 4),
        cloth("Thermal gloves", "Rubber palms.", 13, 12, .08f),
        thing("First aid tin", "Plasters, iodine, a triangular bandage from another war.", 16, 6, ShopSort::Medicine).heals(35) };
    case ShopKind::Pawn: return {
        radioSet("Transistor radio", "Somebody's initials are scratched on the back.", 19, 2),
        gear("Wrist watch", "It runs. It has always run.", 65, 3, ShopSort::Gadget),
        gear("Wedding band", "Do not ask.", 140, 2, ShopSort::Gift),
        gear("Trumpet", "One valve sticks on the sad notes.", 210, 1, ShopSort::Music),
        gear("Electric guitar", "Sunburst, played hard.", 320, 1, ShopSort::Music),
        gear("Film camera", "There is still a roll in it.", 90, 2, ShopSort::Gadget),
        cloth("Leather jacket", "Creased at another man's elbows.", 88, 1, .30f).dresses(10),
        rounds("Box of mixed rounds", "He slides it over and looks at the ceiling.", 45, 3, 40) };
    case ShopKind::Pharmacy: return {
        thing("Painkillers", "Twenty-four, coated. Two will do.", 9, 18, ShopSort::Medicine).heals(15).mends(1.0f, 30),
        thing("Bandage and tape", "She shows you how, once.", 12, 14, ShopSort::Medicine).heals(35),
        thing("Full dressing kit", "Sutures, gauze, a pair of blunt scissors.", 34, 6, ShopSort::Medicine).heals(80),
        thing("Heat rub", "Your eyes water. Your back forgives you.", 8, 12, ShopSort::Medicine).rests(.45f).warms(.15f),
        thing("Vitamin tonic", "Tastes of iron and oranges.", 11, 10, ShopSort::Medicine).mends(.6f, 120),
        drink("Electrolyte drink", "For people who have been sweating.", 3, 20, .40f, 200).rests(.20f),
        gear("Reading glasses", "One and a half. Everyone is one and a half.", 12, 9, ShopSort::Gadget).hides(1) };
    case ShopKind::Electronics: return {
        radioSet("Boom box", "Eight batteries and no friends upstairs.", 79, 3),
        radioSet("Pocket radio, chrome", "A wire for the ear.", 32, 6),
        gear("Wind-up torch", "Thirty turns, five minutes.", 17, 9, ShopSort::Gadget),
        gear("Digital watch", "It beeps on the hour. So do forty others.", 24, 10, ShopSort::Gadget),
        gear("Portable television", "Four inches of snow, with a ball game in it.", 110, 2, ShopSort::Gadget),
        gear("Pack of batteries", "The good ones.", 9, 30, ShopSort::Gadget),
        gear("Pocket calculator", "Runs on daylight.", 12, 11, ShopSort::Gadget) };
    case ShopKind::Surplus: return {
        rounds("Rounds, box of 30", "Brass, boxed and dated.", 28, 12, 30),
        rounds("Rounds, can of 90", "A steel can with a rubber seal.", 75, 5, 90),
        rounds("Rounds, crate of 200", "He will help you to the kerb with it.", 150, 2, 200),
        cloth("Field jacket", "Olive, a name tape torn off.", 72, 5, .45f).dresses(9, 2),
        cloth("Winter parka", "Rated for places without a subway.", 135, 3, .90f),
        cloth("Wool blanket", "Grey, scratchy, unkillable.", 20, 8, .25f),
        eat("Ration pack", "Beef, allegedly. Keeps thirty years.", 8, 20, 30).carries(.25f, 240),
        thing("Field dressing", "Sealed in waxed paper.", 10, 12, ShopSort::Medicine).heals(30) };
    default: return {};
    }
}

uint32_t mix(uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16); }
float unit(uint32_t h) { return (float)(mix(h) >> 8) * (1.0f / 16777216.0f); }

template <class T> auto find(T& all, uint32_t shop, int id) -> decltype(all.data()) {
    for (auto& e : all) if (e.shop == shop && e.id == id) return &e;
    return nullptr;
}

const char* afterwards(ShopSort s) {
    switch (s) {
    case ShopSort::Food:     return "You eat it on your feet";
    case ShopSort::Drink:    return "Down it goes";
    case ShopSort::Wear:     return "You keep it on";
    case ShopSort::Medicine: return "That is better";
    case ShopSort::Rounds:   return "Into the pockets";
    case ShopSort::Service:  return "Much obliged";
    case ShopSort::Sport:    return "You will feel that tomorrow";
    case ShopSort::Music:    return "The needle drops";
    default:                 return "Into the bag";
    }
}
}

const char* shopKindName(ShopKind k) {
    static const char* const names[(int)ShopKind::Count] = {
        "Delicatessen", "Diner", "Pizza", "Coffee bar", "Bakery", "Bar", "Barber", "Laundromat", "Boxing gym", "Betting shop",
        "Bookshop", "Record shop", "Clothes", "Shoes", "Flowers", "Hardware", "Pawnbroker", "Pharmacy", "Electronics", "Army surplus" };
    return (int)k >= 0 && k < ShopKind::Count ? names[(int)k] : "Shop";
}
const char* shopWhyText(ShopWhy w) {
    switch (w) {
    case ShopWhy::Closed:   return "Closed";
    case ShopWhy::SoldOut:  return "Sold out";
    case ShopWhy::TooDear:  return "Not enough money";
    case ShopWhy::HaveIt:   return "You have one";
    case ShopWhy::NotSold:  return "Not sold here";
    case ShopWhy::NotYours: return "You do not have one";
    default:                return "";
    }
}

const std::vector<ShopItem>& shopGoods(ShopKind k) {
    static const std::vector<std::vector<ShopItem>> all = [] {
        std::vector<std::vector<ShopItem>> v;
        for (int i = 0; i < (int)ShopKind::Count; ++i) v.push_back(stockOf((ShopKind)i));
        return v;
    }();
    static const std::vector<ShopItem> none;
    return (int)k >= 0 && k < ShopKind::Count ? all[(size_t)k] : none;
}
const ShopItem* shopItem(int id) {
    if (id < 0) return nullptr;
    const std::vector<ShopItem>& g = shopGoods((ShopKind)(id / 100));
    return (size_t)(id % 100) < g.size() ? &g[(size_t)(id % 100)] : nullptr;
}

// ================================ one shop ===================================
ShopAt shopAt(ShopKind k, const char* name) {
    ShopAt s;
    s.kind = k;
    s.name = name ? name : "";
    s.key = 2166136261u ^ (uint32_t)k;
    for (char c : s.name) s.key = (s.key ^ (uint8_t)c) * 16777619u;
    s.key = mix(s.key);
    return s;
}

bool ShopHours::open(float hour) const {
    if (always()) return true;
    hour -= 24.0f * std::floor(hour / 24.0f);
    return from < to ? hour >= from && hour < to : hour >= from || hour < to;
}
ShopHours shopHours(const ShopAt& s) {
    static const ShopHours usual[(int)ShopKind::Count] = {
        { 0, 0 }, { 0, 0 }, { 11, 2 }, { 6.5f, 19 }, { 6, 18 }, { 14, 4 }, { 9, 19 }, { 6, 23 }, { 6, 22 }, { 10, 23 },
        { 10, 21 }, { 11, 21 }, { 10, 20 }, { 10, 20 }, { 7, 19 }, { 8, 18 }, { 9, 18.5f }, { 8, 22 }, { 10, 20 }, { 9, 18 } };
    ShopHours h = usual[(int)s.kind];
    if (h.always()) {                                         // a third of them do sleep
        if (unit(s.key + 1) < .34f) { h.from = 6; h.to = 1; }
        return h;
    }
    h.from = std::fmod(h.from + .5f * std::floor(unit(s.key + 2) * 3.0f) - .5f + 24.0f, 24.0f);
    h.to = std::fmod(h.to + .5f * std::floor(unit(s.key + 3) * 4.0f) - .5f + 24.0f, 24.0f);
    return h;
}
std::string shopHoursText(const ShopHours& h) {
    if (h.always()) return "Open all night";
    char t[40];
    auto clock = [](float v) { return (int)std::lround(v * 60.0f) % 1440; };
    const int a = clock(h.from), b = clock(h.to);
    std::snprintf(t, sizeof t, "%d:%02d - %d:%02d", a / 60, a % 60, b / 60, b % 60);
    return t;
}

int shopPrice(const ShopAt& s, int id) {
    const ShopItem* i = shopItem(id);
    if (!i) return 0;
    if (i->odds > 0) return i->price;                         // a stake is a stake
    const float dear = lerpf(.88f, 1.24f, unit(s.key + 11)) * lerpf(.93f, 1.08f, unit(s.key + 977u * (uint32_t)(id + 1)));
    return std::max(1, (int)std::lround((float)i->price * dear));
}
int shopShelf(const ShopAt& s, int id) {
    const ShopItem* i = shopItem(id);
    if (!i || id / 100 != (int)s.kind) return 0;
    if (i->stock == 0) return -1;
    // Nobody stocks the whole catalogue: a shop goes without one thing in six,
    // but always has the first three, which are what its sign promises.
    if (id % 100 >= 3 && unit(s.key + 389u * (uint32_t)(id + 1)) < .17f) return 0;
    return std::max(1, (int)std::lround((float)i->stock * lerpf(.5f, 1.3f, unit(s.key + 71u * (uint32_t)(id + 1)))));
}

// ================================ the books ==================================
void Shops::reset() { ShopQuotes* q = quotes; *this = Shops(); quotes = q; }

void Shops::update(float dt, float hour) {
    // The clock only runs forward; half a day back is midnight gone by.
    if (m_hour >= 0.0f && hour < m_hour - 12.0f) { ++m_day; m_sold.clear(); }
    m_hour = hour;
    m_mendFor = std::max(0.0f, m_mendFor - dt);
    m_legsFor = std::max(0.0f, m_legsFor - dt);
}

int Shops::sold(uint32_t shop, int id) const { const Sold* s = find(m_sold, shop, id); return s ? s->n : 0; }
int Shops::pledged(uint32_t shop, int id) const { const Pledge* p = find(m_pledged, shop, id); return p ? p->n : 0; }
int Shops::have(int id) const {
    for (const Own& o : m_bag) if (o.id == id) return o.n;
    return 0;
}
void Shops::add(int id, int n) {
    for (size_t i = 0; i < m_bag.size(); ++i) {
        if (m_bag[i].id != id) continue;
        m_bag[i].n += n;
        if (m_bag[i].n <= 0) m_bag.erase(m_bag.begin() + (std::ptrdiff_t)i);
        return;
    }
    if (n > 0) m_bag.push_back({ id, n });
}
bool Shops::owns(bool ShopItem::* what) const {
    for (const Own& o : m_bag) if (shopItem(o.id)->*what) return true;
    return false;
}
float Shops::clo() const {
    // Coats do not add up: the thickest counts whole, the rest a third.
    float most = 0, all = 0;
    for (const Own& o : m_bag) { const float c = shopItem(o.id)->clo; most = std::max(most, c); all += c; }
    return std::min(1.6f, most + (all - most) / 3.0f);
}
float Shops::strainScale() const {
    const float drink_ = m_legsFor > 0 ? 1.0f - m_legs : 1.0f;
    return std::min(1.3f, std::max(.2f, drink_)) * (1.0f - .35f * m_fit);
}

std::vector<ShopOffer> Shops::offers(const ShopAt& s, float hour, int cash) const {
    std::vector<ShopOffer> out;
    const bool open = shopHours(s).open(hour);
    auto offer = [&](int id, int price, int left, bool pledge) {
        ShopOffer o;
        o.id = id; o.price = price; o.left = left; o.pledge = pledge; o.have = have(id);
        const ShopItem& i = o.item();
        o.usual = pledge ? price : shopPrice(s, id);
        if (quotes && !pledge) o.note = quotes->note(s, id);
        o.why = !open ? ShopWhy::Closed : left == 0 ? ShopWhy::SoldOut
              : i.keep && o.have && (i.clo > 0 || i.outfit >= 0 || i.map || i.radio || i.dry || i.fit > 0) ? ShopWhy::HaveIt
              : i.fit > 0 && m_fit >= 1.0f ? ShopWhy::HaveIt
              : cash < price ? ShopWhy::TooDear : ShopWhy::Fine;
        out.push_back(o);
    };
    // What was pawned here comes first, at what a loan costs.
    for (const Pledge& p : m_pledged)
        if (p.shop == s.key) offer(p.id, std::max(2, (int)std::lround(shopPrice(s, p.id) * .75f)), p.n, true);
    for (int k = 0; k < (int)shopGoods(s.kind).size(); ++k) {
        const int id = 100 * (int)s.kind + k, shelf = shopShelf(s, id);
        if (shelf == 0) continue;
        int price = shopPrice(s, id), left = shelf < 0 ? -1 : std::max(0, shelf - sold(s.key, id));
        if (quotes && shopItem(id)->odds == 0) price = std::max(1, quotes->price(s, id, price));
        if (quotes && left >= 0) left = std::max(0, quotes->shelf(s, id, left));
        offer(id, price, left, false);
    }
    return out;
}

std::vector<ShopOffer> Shops::wanted(const ShopAt& s, float hour) const {
    std::vector<ShopOffer> out;
    if (s.kind != ShopKind::Pawn) return out;
    const bool open = shopHours(s).open(hour);
    const float share = lerpf(.32f, .50f, unit(s.key + 5)) * (quotes ? std::min(1.6f, std::max(.5f, quotes->pawnShare(s))) : 1.0f);
    for (const Own& o : m_bag) {
        ShopOffer w;
        w.id = o.id; w.have = w.left = o.n;
        w.price = (int)std::floor((float)shopItem(o.id)->price * share);
        if (w.price < 1) continue;                            // not worth the ticket
        w.why = open ? ShopWhy::Fine : ShopWhy::Closed;
        out.push_back(w);
    }
    return out;
}

void Shops::race(const ShopAt& s, const ShopItem& item, int stake, ShopResult& r) {
    // The book keeps a sixth: at n to one the horse comes in less often than fair.
    m_luck = mix(m_luck + 0x9E3779B9u);
    r.won = unit(m_luck ^ s.key) < (5.0f / 6.0f) / (float)(item.odds + 1);
    const std::string horse_ = std::string(item.name).substr(std::string(item.name).find(" on ") + 4);
    if (r.won) r.cash += stake * (item.odds + 1);
    static const char* const lost[] = { ": fades in the straight.", ": is still running.", ": comes in fourth.", ": throws the rider." };
    r.say = horse_ + (r.won ? ": first by a neck! You collect $" + std::to_string(stake * (item.odds + 1)) + "." : lost[mix(m_luck) % 4]);
}

ShopResult Shops::buy(const ShopAt& s, int id, float hour, int cash, bool pledge) {
    ShopResult r;
    r.id = id;
    const std::vector<ShopOffer> all = offers(s, hour, cash);
    const auto it = std::find_if(all.begin(), all.end(), [&](const ShopOffer& o) { return o.id == id && o.pledge == pledge; });
    if (it == all.end()) { r.say = shopWhyText(r.why); return r; }
    r.why = it->why;
    if (r.why != ShopWhy::Fine) { r.say = shopWhyText(r.why); return r; }

    const ShopItem& i = it->item();
    r.ok = true;
    r.cash = -it->price;
    if (pledge) {
        Pledge* p = find(m_pledged, s.key, id);
        if (--p->n <= 0) m_pledged.erase(m_pledged.begin() + (p - m_pledged.data()));
    } else if (it->left > 0) {
        if (Sold* sold_ = find(m_sold, s.key, id)) ++sold_->n;
        else m_sold.push_back({ s.key, id, 1 });
    }
    if (quotes && !pledge) quotes->bought(s, id, it->price);
    if (i.keep) add(id, 1);
    r.health = i.health; r.breath = i.breath; r.core = i.core;
    r.ammo = i.ammo; r.stars = i.stars; r.song = i.song;
    r.outfit = i.outfit; r.hair = i.hair;
    if (i.outfit >= 0) m_outfit = i.outfit;
    if (i.hair >= 0) m_hair = i.hair;
    if (i.map) { m_map = true; r.map = true; }
    m_fit = std::min(1.0f, m_fit + i.fit);
    // The better of two lasts: a second coffee is not twice a coffee.
    if (i.mendFor > 0) { m_mend = m_mendFor > 0 ? std::max(m_mend, i.mend) : i.mend; m_mendFor = std::max(m_mendFor, i.mendFor); }
    if (i.legsFor > 0) { m_legs = m_legsFor > 0 && i.legs > 0 ? std::max(m_legs, i.legs) : i.legs; m_legsFor = std::max(m_legsFor, i.legsFor); }
    if (i.odds > 0) race(s, i, it->price, r);
    else r.say = std::string(i.name) + ". " + (pledge ? "Yours again" : afterwards(i.sort)) + ".";
    return r;
}

ShopResult Shops::sell(const ShopAt& s, int id, float hour) {
    ShopResult r;
    r.id = id;
    const std::vector<ShopOffer> all = wanted(s, hour);
    const auto it = std::find_if(all.begin(), all.end(), [&](const ShopOffer& o) { return o.id == id; });
    r.why = it != all.end() ? it->why : s.kind == ShopKind::Pawn && have(id) == 0 ? ShopWhy::NotYours : ShopWhy::NotSold;
    if (r.why != ShopWhy::Fine) { r.say = shopWhyText(r.why); return r; }
    r.ok = true;
    r.cash = it->price;
    add(id, -1);
    if (Pledge* p = find(m_pledged, s.key, id)) ++p->n;
    else m_pledged.push_back({ s.key, id, 1 });
    if (have(id) == 0 && shopItem(id)->outfit >= 0 && shopItem(id)->outfit == m_outfit) m_outfit = -1;
    r.say = std::string(shopItem(id)->name) + ": $" + std::to_string(it->price) + ", and a ticket you will lose.";
    return r;
}

// ================================ keeping it =================================
std::string Shops::save() const {
    std::ostringstream o;
    o << "shops 1 " << m_day << ' ' << m_outfit << ' ' << m_hair << ' ' << (m_map ? 1 : 0) << ' ' << std::lround(m_fit * 1000) << ' ' << m_luck << ' ' << m_hour
      << ' ' << m_mend << ' ' << m_mendFor << ' ' << m_legs << ' ' << m_legsFor;
    o << " bag " << m_bag.size();
    for (const Own& b : m_bag) o << ' ' << b.id << ' ' << b.n;
    o << " sold " << m_sold.size();
    for (const Sold& s : m_sold) o << ' ' << s.shop << ' ' << s.id << ' ' << s.n;
    o << " pawned " << m_pledged.size();
    for (const Pledge& p : m_pledged) o << ' ' << p.shop << ' ' << p.id << ' ' << p.n;
    return o.str();
}

bool Shops::load(const std::string& line) {
    std::istringstream in(line);
    Shops n;
    std::string word;
    int version = 0, map = 0, fit = 0;
    size_t count = 0;
    if (!(in >> word >> version) || word != "shops" || version != 1) return false;
    if (!(in >> n.m_day >> n.m_outfit >> n.m_hair >> map >> fit >> n.m_luck >> n.m_hour >> n.m_mend >> n.m_mendFor >> n.m_legs >> n.m_legsFor)) return false;
    n.m_map = map != 0;
    n.m_fit = std::min(1.0f, std::max(0.0f, (float)fit * .001f));
    if (n.m_outfit < -1 || n.m_outfit > 11) return false;
    // A list is its length and its entries; an item this build no longer sells is dropped.
    auto list = [&](const char* name, auto&& entry) {
        if (!(in >> word >> count) || word != name || count > 4096) return false;
        for (size_t i = 0; i < count; ++i) if (!entry()) return false;
        return true;
    };
    if (!list("bag", [&] { Own b; if (!(in >> b.id >> b.n)) return false; if (shopItem(b.id) && b.n > 0) n.m_bag.push_back(b); return true; })) return false;
    if (!list("sold", [&] { Sold s; if (!(in >> s.shop >> s.id >> s.n)) return false; if (shopItem(s.id) && s.n > 0) n.m_sold.push_back(s); return true; })) return false;
    if (!list("pawned", [&] { Pledge p; if (!(in >> p.shop >> p.id >> p.n)) return false; if (shopItem(p.id) && p.n > 0) n.m_pledged.push_back(p); return true; })) return false;
    n.quotes = quotes;
    *this = n;
    return true;
}

} // namespace pm
