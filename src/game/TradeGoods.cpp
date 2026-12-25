#include "TradeGoods.h"
#include "Shops.h"
#include <algorithm>
#include <map>

namespace pm {
namespace {
using F = GoodFrom;
// key, name, unit, cents, keeps, from, peak, swing, heat, rain, bend, nerve, daily
const GoodInfo kInfo[kGoods] = {
    { "flour",     "flour",            "sack",    900, 180, F::Rail,    240, .20f, -.05f,  .00f, .30f, .008f,  5200 },
    { "bread",     "rolls and bread",  "dozen",   240,   1, F::City,      0, .00f,  .00f, -.04f, .25f, .012f, 26000 },
    { "eggs",      "eggs",             "dozen",   150,  20, F::Farms,   110, .18f, -.05f,  .00f, .30f, .022f, 24000 },
    { "milk",      "milk",             "gallon",  190,   7, F::Farms,   150, .12f, -.02f,  .02f, .25f, .012f, 21000 },
    { "butter",    "butter",           "lb",      210,  40, F::Farms,   160, .14f, -.10f,  .00f, .45f, .018f,  9000 },
    { "cheese",    "cheese",           "lb",      320,  45, F::Farms,   170, .10f,  .00f,  .00f, .50f, .012f, 12000 },
    { "beef",      "beef",             "lb",      310,   6, F::Rail,    300, .08f,  .08f, -.05f, .75f, .020f, 19000 },
    { "pork",      "pork and bacon",   "lb",      240,   8, F::Rail,    320, .10f, -.05f,  .00f, .70f, .020f, 15000 },
    { "sausage",   "frankfurters",     "lb",      220,  14, F::City,      0, .00f,  .20f, -.18f, .60f, .010f, 11000 },
    { "chicken",   "chicken",          "lb",      170,   5, F::Farms,   130, .08f,  .00f,  .00f, .70f, .022f, 17000 },
    { "fish",      "fish",             "lb",      360,   2, F::Boats,   200, .22f,  .05f, -.05f, .90f, .055f,  8000 },
    { "potatoes",  "potatoes",         "sack",    620, 120, F::Farms,   275, .30f, -.06f,  .00f, .35f, .014f,  3800 },
    { "greens",    "greens",           "crate",   880,   5, F::Farms,   190, .42f,  .22f, -.05f, .70f, .035f,  4600 },
    { "tomatoes",  "tomatoes",         "crate",   960,   6, F::Farms,   225, .45f,  .18f, -.04f, .70f, .035f,  3900 },
    { "fruit",     "fruit",            "crate",  1100,   8, F::Harbour, 230, .35f,  .30f, -.10f, .80f, .028f,  4400 },
    { "noodles",   "noodles and rice", "sack",   1000, 300, F::Harbour, 280, .10f, -.05f,  .06f, .35f, .010f,  2600 },
    { "sugar",     "sugar",            "sack",    760, 300, F::Harbour,  60, .15f, -.04f,  .00f, .30f, .014f,  2400 },
    { "oil",       "frying oil",       "tin",    1150, 240, F::Rail,    250, .10f,  .00f,  .00f, .35f, .016f,  2100 },
    { "tins",      "tinned goods",     "case",    980,   0, F::Rail,    260, .12f, -.15f,  .05f, .50f, .006f,  4800 },
    { "chestnuts", "chestnuts",        "lb",      160,  50, F::Harbour, 320, .60f, -.75f, -.10f, .90f, .030f,  2200 },
    { "pickles",   "pickles",          "tub",     700, 200, F::City,    230, .15f,  .10f,  .00f, .60f, .008f,   900 },
    { "coffee",    "coffee beans",     "lb",      430,  90, F::Harbour, 120, .12f, -.22f,  .12f, .35f, .020f, 14000 },
    { "tea",       "tea",              "lb",      520, 300, F::Harbour, 160, .10f, -.30f,  .15f, .40f, .010f,  2600 },
    { "soda",      "soda",             "case",    540,   0, F::Works,   200, .00f,  .45f, -.15f, .70f, .006f, 12500 },
    { "water",     "bottled water",    "case",    300,   0, F::Works,   200, .00f,  .60f, -.15f, .50f, .006f,  9800 },
    { "beer",      "beer",             "keg",    5600,  60, F::City,      0, .00f,  .28f, -.06f, .60f, .008f,  1500 },
    { "spirits",   "spirits",          "case",   7200,   0, F::Harbour, 330, .05f, -.18f,  .06f, .60f, .006f,   850 },
    { "wine",      "wine",             "case",   6000,   0, F::Harbour, 300, .12f, -.10f,  .03f, .80f, .010f,   600 },
    { "ice",       "ice",              "block",   180,   1, F::Works,    20, .10f,  .70f, -.18f, .40f, .014f,  6200 },
    { "snacks",    "crisps and nuts",  "carton",  620, 150, F::Works,   200, .00f,  .10f, -.02f, .60f, .006f,  7400 },
    { "sweets",    "sweets",           "carton",  780, 200, F::Works,   300, .00f, -.12f,  .00f, .60f, .006f,  6100 },
    { "tobacco",   "tobacco",          "carton", 2100, 240, F::Rail,    270, .06f,  .00f,  .00f, .30f, .006f,  4100 },
    { "papers",    "newspapers",       "bundle",  520, .7f, F::City,      0, .00f, -.05f, -.12f, .40f, .004f,  8800 },
    { "magazines", "magazines",        "bundle", 1400,  25, F::City,      0, .00f, -.05f,  .06f, .80f, .006f,  1900 },
    { "medicine",  "medicine",         "box",    1450, 400, F::Works,   200, .00f, -.32f,  .05f, .15f, .006f,  2300 },
    { "soap",      "soap powder",      "case",    820,   0, F::Works,   200, .00f,  .00f,  .00f, .35f, .005f,  3300 },
    { "batteries", "batteries",        "box",    1050, 700, F::Harbour, 200, .00f, -.12f,  .08f, .50f, .010f,  1300 },
    { "cloth",     "clothing",         "bale",   4200,   0, F::Harbour, 250, .08f, -.35f,  .04f, .90f, .010f,  1500 },
    { "leather",   "leather goods",    "crate",  5200,   0, F::Harbour, 270, .05f, -.22f,  .10f, .90f, .010f,   700 },
    { "books",     "books",            "parcel", 1900,   0, F::City,      0, .00f, -.15f,  .12f,1.00f, .004f,  1100 },
    { "records",   "records",          "crate",  2600,   0, F::Works,   340, .00f, -.10f,  .06f,1.10f, .006f,   600 },
    { "flowers",   "cut flowers",      "bucket",  850,   4, F::Farms,   150, .40f,  .15f, -.12f,1.15f, .045f,  2100 },
    { "umbrellas", "umbrellas",        "dozen",  2700,   0, F::Harbour, 200, .00f,  .00f,  .90f, .45f, .006f,   500 },
    { "tools",     "tools",            "crate",  3400,   0, F::Works,   200, .00f,  .10f, -.03f, .70f, .006f,   900 },
    { "paint",     "paint",            "case",   2400, 600, F::Works,   200, .00f,  .28f, -.12f, .70f, .006f,   650 },
    { "parts",     "car parts",        "crate",  4800,   0, F::Rail,    200, .00f, -.15f,  .06f, .35f, .012f,  1250 },
    { "tyres",     "tyres",            "tyre",   2300,   0, F::Rail,    200, .00f, -.12f,  .05f, .40f, .008f,  1700 },
    { "motoroil",  "motor oil",        "case",   1300,   0, F::Harbour, 200, .00f,  .00f,  .00f, .30f, .012f,  1500 },
    { "petrol",    "petrol",           "gallon",  120,   0, F::Harbour, 200, .00f,  .08f,  .03f, .25f, .024f,240000 },
    { "glass",     "window glass",     "pane",   1900,   0, F::Works,   200, .00f, -.05f,  .05f, .40f, .006f,   500 },
    { "radios",    "radios and sets",  "crate",  9800,   0, F::Harbour, 330, .00f, -.10f,  .03f,1.20f, .008f,   330 },
    { "rounds",    "cartridges",       "case",   3600,   0, F::Works,   310, .00f, -.10f, -.05f, .50f, .006f,   240 },
    { "cups",      "cups and napkins", "carton",  640,   0, F::Works,   200, .00f,  .08f,  .00f, .30f, .005f,  5600 },
};
static_assert(sizeof kInfo / sizeof kInfo[0] == (size_t)kGoods, "a line for each good");

using G = Good;
Recipe made(std::initializer_list<GoodPart> l) {
    Recipe r;
    int n = 0;
    for (const GoodPart& p : l) if (n < Recipe::kParts) r.part[n++] = p;
    return r;
}

// By the name in the catalogue, so that a thing put in between moves nothing here.
// Amounts are what goes into one; the share follows from the price.
const std::map<std::string, Recipe>& byName() {
    static const std::map<std::string, Recipe> m = {
        { "Bacon, egg and cheese",  made({ { G::Bread, .085f }, { G::Eggs, .17f }, { G::Pork, .15f }, { G::Cheese, .08f } }) },
        { "Hero, cold cuts",        made({ { G::Bread, .17f }, { G::Pork, .45f }, { G::Cheese, .15f }, { G::Tomatoes, .02f } }) },
        { "Potato chips",           made({ { G::Snacks, .12f } }) },
        { "Banana",                 made({ { G::Fruit, .025f } }) },
        { "Bottle of water",        made({ { G::Water, .22f } }) },
        { "Bodega coffee",          made({ { G::Coffee, .05f }, { G::Milk, .06f }, { G::Cups, .02f } }) },
        { "Energy drink",           made({ { G::Soda, .30f } }) },
        { "Folding umbrella",       made({ { G::Umbrellas, .12f } }) },
        { "Golf umbrella",          made({ { G::Umbrellas, .34f } }) },
        { "Two eggs, any style",    made({ { G::Eggs, .17f }, { G::Potatoes, .05f }, { G::Bread, .17f }, { G::Butter, .06f }, { G::Pork, .15f } }) },
        { "Cheeseburger deluxe",    made({ { G::Beef, .50f }, { G::Bread, .085f }, { G::Cheese, .08f }, { G::Potatoes, .09f }, { G::Oil, .03f } }) },
        { "Chicken noodle soup",    made({ { G::Chicken, .35f }, { G::Noodles, .04f }, { G::Greens, .04f }, { G::Bread, .085f } }) },
        { "Pancake stack",          made({ { G::Flour, .06f }, { G::Eggs, .17f }, { G::Milk, .10f }, { G::Sugar, .06f }, { G::Butter, .10f } }) },
        { "Slice of cherry pie",    made({ { G::Fruit, .06f }, { G::Flour, .03f }, { G::Butter, .12f }, { G::Sugar, .03f } }) },
        { "Bottomless coffee",      made({ { G::Coffee, .10f }, { G::Milk, .08f } }) },
        { "Vanilla malted",         made({ { G::Milk, .25f }, { G::Sugar, .05f }, { G::Ice, .10f } }) },
        { "Plain slice",            made({ { G::Flour, .03f }, { G::Cheese, .14f }, { G::Tomatoes, .015f } }) },
        { "Pepperoni slice",        made({ { G::Flour, .03f }, { G::Cheese, .14f }, { G::Tomatoes, .015f }, { G::Sausage, .10f } }) },
        { "Square slice",           made({ { G::Flour, .05f }, { G::Cheese, .16f }, { G::Tomatoes, .02f } }) },
        { "Garlic knots, six",      made({ { G::Flour, .05f }, { G::Butter, .12f } }) },
        { "Whole pie",              made({ { G::Flour, .22f }, { G::Cheese, 1.0f }, { G::Tomatoes, .12f } }) },
        { "Fountain soda",          made({ { G::Soda, .06f }, { G::Ice, .10f }, { G::Cups, .02f } }) },
        { "Espresso",               made({ { G::Coffee, .05f } }) },
        { "Flat white",             made({ { G::Coffee, .06f }, { G::Milk, .10f }, { G::Cups, .02f } }) },
        { "Filter, large",          made({ { G::Coffee, .09f }, { G::Cups, .03f } }) },
        { "Cold brew",              made({ { G::Coffee, .11f }, { G::Ice, .15f }, { G::Cups, .03f } }) },
        { "Almond croissant",       made({ { G::Flour, .03f }, { G::Butter, .22f }, { G::Sugar, .02f }, { G::Snacks, .05f } }) },
        { "Oat bar",                made({ { G::Snacks, .10f }, { G::Sugar, .03f } }) },
        { "Bag of beans",           made({ { G::Coffee, 1.3f } }) },
        { "Everything bagel",       made({ { G::Bread, .10f }, { G::Cheese, .12f } }) },
        { "Black and white cookie", made({ { G::Flour, .02f }, { G::Sugar, .04f }, { G::Butter, .10f } }) },
        { "Rye loaf",               made({ { G::Flour, .14f } }) },
        { "Cinnamon babka",         made({ { G::Flour, .12f }, { G::Butter, .55f }, { G::Sugar, .10f }, { G::Eggs, .25f } }) },
        { "Cannoli",                made({ { G::Cheese, .18f }, { G::Flour, .02f }, { G::Sugar, .03f } }) },
        { "Cheesecake, a slice",    made({ { G::Cheese, .40f }, { G::Eggs, .17f }, { G::Sugar, .04f } }) },
        { "Draught lager",          made({ { G::Beer, .014f } }) },
        { "Whiskey, neat",          made({ { G::Spirits, .018f } }) },
        { "Club soda and lime",     made({ { G::Soda, .05f }, { G::Fruit, .008f } }) },
        { "Bowl of peanuts",        made({ { G::Snacks, .09f } }) },
        { "Pastrami and mustard",   made({ { G::Beef, .80f }, { G::Bread, .17f }, { G::Pickles, .05f } }) },
        { "Tin of pomade",          made({ { G::Soap, .30f } }) },
        { "Vending machine soda",   made({ { G::Soda, .08f } }) },
        { "Unclaimed sweater",      made({ { G::Cloth, .02f } }) },
        { "Box of detergent",       made({ { G::Soap, .55f } }) },
        { "Protein shake",          made({ { G::Milk, .30f }, { G::Fruit, .03f }, { G::Eggs, .17f } }) },
        { "Hand wraps",             made({ { G::Cloth, .08f } }) },
        { "Racing form",            made({ { G::Papers, .25f } }) },
        { "Paperback detective",    made({ { G::Books, .14f } }) },
        { "Cookbook, stained",      made({ { G::Books, .22f } }) },
        { "Street atlas of the city", made({ { G::Books, .35f } }) },
        { "Avenue guide",           made({ { G::Magazines, .12f } }) },
        { "Boxing, a manual",       made({ { G::Books, .38f } }) },
        { "Book of crosswords",     made({ { G::Magazines, .22f } }) },
        { "Tote bag",               made({ { G::Cloth, .12f } }) },
        { "Slow Train Uptown, LP",  made({ { G::Records, .42f } }) },
        { "Fire Escape, 12 inch",   made({ { G::Records, .25f } }) },
        { "Ferry at Four, LP",      made({ { G::Records, .34f } }) },
        { "Pocket radio",           made({ { G::Radios, .16f } }) },
        { "Band T-shirt",           made({ { G::Cloth, .20f } }) },
        { "Red work jacket",        made({ { G::Cloth, .78f } }) },
        { "Blue zip jacket",        made({ { G::Cloth, .62f } }) },
        { "Mustard overshirt",      made({ { G::Cloth, .54f } }) },
        { "Grey field coat",        made({ { G::Cloth, 1.05f } }) },
        { "Dark city coat",         made({ { G::Cloth, 1.55f } }) },
        { "Sand sports coat",       made({ { G::Cloth, 1.30f } }) },
        { "Wool scarf",             made({ { G::Cloth, .25f } }) },
        { "Knit cap",               made({ { G::Cloth, .15f } }) },
        { "Running shoes",          made({ { G::Leather, .70f } }) },
        { "High tops",              made({ { G::Leather, .62f } }) },
        { "Work boots",             made({ { G::Leather, 1.15f } }) },
        { "Black oxfords",          made({ { G::Leather, 1.0f } }) },
        { "Wool socks, three pair", made({ { G::Cloth, .16f } }) },
        { "Dozen red roses",        made({ { G::Flowers, 1.7f } }) },
        { "Bunch of tulips",        made({ { G::Flowers, .65f } }) },
        { "Carnation",              made({ { G::Flowers, .10f } }) },
        { "Fern in a pot",          made({ { G::Flowers, .90f } }) },
        { "Cactus",                 made({ { G::Flowers, .40f } }) },
        { "Claw hammer",            made({ { G::Tools, .28f } }) },
        { "Adjustable wrench",      made({ { G::Tools, .33f } }) },
        { "Flashlight",             made({ { G::Tools, .22f }, { G::Batteries, .35f } }) },
        { "Roll of duct tape",      made({ { G::Tools, .10f } }) },
        { "Cup from the pot",       made({ { G::Coffee, .05f }, { G::Cups, .02f } }) },
        { "Thermal gloves",         made({ { G::Cloth, .14f } }) },
        { "First aid tin",          made({ { G::Medicine, .50f } }) },
        { "Painkillers",            made({ { G::Medicine, .28f } }) },
        { "Bandage and tape",       made({ { G::Medicine, .35f } }) },
        { "Full dressing kit",      made({ { G::Medicine, 1.05f } }) },
        { "Heat rub",               made({ { G::Medicine, .24f } }) },
        { "Vitamin tonic",          made({ { G::Medicine, .32f } }) },
        { "Electrolyte drink",      made({ { G::Soda, .22f } }) },
        { "Reading glasses",        made({ { G::Glass, .22f } }) },
        { "Boom box",               made({ { G::Radios, .48f } }) },
        { "Pocket radio, chrome",   made({ { G::Radios, .18f } }) },
        { "Wind-up torch",          made({ { G::Tools, .22f } }) },
        { "Digital watch",          made({ { G::Radios, .12f } }) },
        { "Portable television",    made({ { G::Radios, .70f } }) },
        { "Pack of batteries",      made({ { G::Batteries, .45f } }) },
        { "Pocket calculator",      made({ { G::Radios, .06f } }) },
        { "Rounds, box of 30",      made({ { G::Cartridges, .42f } }) },
        { "Rounds, can of 90",      made({ { G::Cartridges, 1.15f } }) },
        { "Rounds, crate of 200",   made({ { G::Cartridges, 2.4f } }) },
        { "Box of mixed rounds",    made({ { G::Cartridges, .60f } }) },
        { "Field jacket",           made({ { G::Cloth, .75f } }) },
        { "Winter parka",           made({ { G::Cloth, 1.45f } }) },
        { "Wool blanket",           made({ { G::Cloth, .22f } }) },
        { "Ration pack",            made({ { G::Tins, .32f } }) },
        { "Field dressing",         made({ { G::Medicine, .28f } }) },
    };
    return m;
}
}

const char* goodFromName(GoodFrom f) {
    static const char* const names[kGoodFroms] = { "the farms upstate", "the fishing boats", "the harbour", "the works over the river", "the city's own bakers and brewers", "the railway" };
    return (int)f >= 0 && f < GoodFrom::Count ? names[(int)f] : "somewhere";
}
const GoodInfo& goodInfo(Good g) { return kInfo[std::min(std::max((int)g, 0), kGoods - 1)]; }
Good goodByKey(const std::string& key) {
    for (int i = 0; i < kGoods; ++i) if (key == kInfo[i].key) return (Good)i;
    return Good::Count;
}
Cents recipeCost(const Recipe& r) {
    double c = 0;
    for (int i = 0; i < r.parts(); ++i) c += (double)goodInfo(r.part[i].good).cents * r.part[i].amount;
    return (Cents)(c + .5);
}

const ShopMake& shopMake(int id) {
    static const std::map<int, ShopMake> all = [] {
        std::map<int, ShopMake> m;
        for (int k = 0; k < (int)ShopKind::Count; ++k)
            for (int i = 0; i < (int)shopGoods((ShopKind)k).size(); ++i) {
                const ShopItem& item = shopGoods((ShopKind)k)[(size_t)i];
                const auto it = byName().find(item.name);
                if (it == byName().end()) continue;
                ShopMake s;
                s.of = it->second;
                // Nobody sells below what it costs him, whatever the recipe says.
                s.share = std::min(.85f, (float)recipeCost(s.of) / (100.0f * (float)std::max(1, item.price)));
                m[k * 100 + i] = s;
            }
        return m;
    }();
    static const ShopMake none;
    const auto it = all.find(id);
    return it == all.end() ? none : it->second;
}

} // namespace pm
