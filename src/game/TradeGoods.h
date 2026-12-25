// =============================================================================
//  TradeGoods.h - what is carted into the city, and what is made out of it.
//
//  Some fifty goods, as they are bought in the morning by those who sell them on: a
//  sack, a crate, a keg. Each comes from somewhere, keeps for so long, is plentiful
//  at one time of the year and wanted more in the heat, the cold or the rain. The
//  market (TradeMarket.h) does the arithmetic; here is only what is true of a thing
//  whatever day it is.
//
//  And the other way about: what is in a thing the shops sell. A cheeseburger is
//  beef, a roll and potatoes; when beef is dear the burger gets dearer, but only by
//  the part of its price that is beef. The rest is the cook and the rent.
// =============================================================================
#pragma once
#include "TradeKit.h"

namespace pm {

enum class Good : int {
    // eaten
    Flour = 0, Bread, Eggs, Milk, Butter, Cheese, Beef, Pork, Sausage, Chicken, Fish, Potatoes, Greens, Tomatoes, Fruit,
    Noodles, Sugar, Oil, Tins, Chestnuts, Pickles,
    // drunk
    Coffee, Tea, Soda, Water, Beer, Spirits, Wine, Ice,
    // sold in packets
    Snacks, Sweets, Tobacco, Papers, Magazines, Medicine, Soap, Batteries,
    // worn, read, given
    Cloth, Leather, Books, Records, Flowers, Umbrellas,
    // worked with
    Tools, Paint, Parts, Tyres, MotorOil, Petrol, Glass, Radios, Cartridges, Cups,
    Count
};
constexpr int kGoods = (int)Good::Count;

// The road by which a thing gets here: when that road is shut, all that uses it is short.
enum class GoodFrom : int { Farms = 0, Boats, Harbour, Works, City, Rail, Count };
constexpr int kGoodFroms = (int)GoodFrom::Count;
const char* goodFromName(GoodFrom f);                  // "the farms upstate"

struct GoodInfo {
    const char* key;                                   // for the save file
    const char* name;                                  // "ground beef"
    const char* unit;                                  // "lb", "dozen", "keg"
    int   cents;                                       // for one unit, in an ordinary week
    float keeps;                                       // days until half of it is lost; 0: for ever
    GoodFrom from;
    float peak;                                        // day of the year when there is most of it
    float swing;                                       // ... and by how much more, 0..0.6
    float heat;                                        // wanted more when it is warm (+) or cold (-)
    float rain;                                        // ... when it rains
    float bend;                                        // how far buyers draw back from a dear price: 0.2 bread, 1.2 flowers
    float nerve;                                       // how much its price wanders by itself in a day
    float daily;                                       // units the whole city uses in a day
};
const GoodInfo& goodInfo(Good g);
Good goodByKey(const std::string& key);                // Count: no such thing

// ---- what a thing is made of --------------------------------------------------------
struct GoodPart { Good good = Good::Count; float amount = 0; };
struct Recipe {
    static constexpr int kParts = 5;
    GoodPart part[kParts];
    int parts() const { int n = 0; while (n < kParts && part[n].good != Good::Count) ++n; return n; }
};
Cents recipeCost(const Recipe& r);                     // in an ordinary week

// Of the things in the shops (ShopItem ids): the material in one, and how much of the
// price it is. A haircut has none; a pound of coffee is mostly coffee.
struct ShopMake { Recipe of; float share = 0.0f; };
const ShopMake& shopMake(int shopItemId);

} // namespace pm
