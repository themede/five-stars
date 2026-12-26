// =============================================================================
//  TradeFirm.h - a business of the player's own, hour by hour.
//
//  Six kinds, all run by the same rules: people go past, some come in, each wants one
//  thing or two at a price they think is right, somebody has to serve them, and what
//  they are given has to have been bought that morning. What is different between a
//  hot dog cart and a cab firm is in TradeWares.cpp: what is sold, when it is wanted,
//  who is needed to do it, what machines there are.
//
//  Nothing is decided by an average. Every customer of every hour walks in by himself,
//  so an empty shelf at noon, a slow boy at the counter or a price too high are felt
//  where they are, and show in the figures as what they are: gone away unserved, sold
//  out, put back on the shelf.
//
//  Money stays in the firm: its cash box pays the wages, the rent and the morning's
//  goods, and what is over the float goes to the bank at night. When the box is empty
//  the bank is asked, and after it nobody.
// =============================================================================
#pragma once
#include <array>
#include <string>
#include <vector>
#include "TradeMarket.h"
#include "TradeStaff.h"

namespace pm {

class TradeBank;
class TradeTax;

enum class FirmKind : int { Cart = 0, NewsStand, Bodega, Bar, Garage, CabFirm, Count };
constexpr int kFirmKinds = (int)FirmKind::Count;

// ---- what a kind of business sells --------------------------------------------------
struct Ware {
    const char* key;
    const char* name;
    Recipe of;
    int   cents;                                       // what one usually asks
    float want;                                        // of ten customers how many think of it first
    float hours[4];                                    // night, morning, midday, evening: how much then
    float heat, rain;                                  // as GoodInfo
    float minutes;                                     // to serve one
    int   needs;                                       // a FirmGear that must be there, -1: none
    float also;                                        // how gladly it is taken on top of something else
};
struct Gear {
    const char* key;
    const char* name;
    const char* line;
    int   cents;
    float speed, taste, draw, store, watch;            // added to: serving, quality, people coming, room for goods, eyes on the till
    int   power;                                       // cents a day
};
struct FirmInfo {
    const char* key;
    const char* name;                                  // "Hot dog cart"
    const char* line;
    int   price;                                       // dollars, for an ordinary one
    int   rent;                                        // dollars a week to whoever owns the ground
    int   licence;                                     // dollars a year
    float crowd;                                       // customers an hour at the best of times, on an ordinary corner
    float hour[24];                                    // against that
    float weekend;
    float sky;                                         // how much rain keeps them away, 0..1
    WorkRole role;                                     // who serves
    int   most;                                        // people on one shift
    int   open, shut;                                  // the usual hours; shut < open: past midnight
    float room;                                        // days of goods it can keep
    float wear;                                        // of the machines, a day
    int   units, unitsMost, unitCents;                 // cabs, lifts, taps: what caps how many are served at once; 0: only hands
    const char* unit;                                  // "cab"
    const char* custom;                                // what its customers are called: "fares"
};
const FirmInfo& firmInfo(FirmKind k);
const std::vector<Ware>& firmWares(FirmKind k);
const std::vector<Gear>& firmGear(FirmKind k);
constexpr int kWaresMost = 12, kGearMost = 9;
FirmKind firmByKey(const std::string& key);            // Count: none

// ---- the books ------------------------------------------------------------------------
enum class Cost : int { Goods = 0, Wages, Rent, Power, Repairs, Waste, Dues, Adverts, Lost, Other, Count };
constexpr int kCosts = (int)Cost::Count;
const char* costName(Cost c);
struct DayBook {
    int   day = 0;
    Cents sales = 0, tax = 0;                          // what went over the counter, and the city's part of it
    Cents cost[kCosts] = {};
    int   served = 0, away = 0, dear = 0, none = 0;    // went off unserved, thought it too dear, wanted what was gone
    float joy = 0;                                     // how those served felt, -1..1
    Cents costs() const { Cents c = 0; for (Cents k : cost) c += k; return c; }
    Cents profit() const { return sales - tax - costs(); }
    void  add(const DayBook& d);
};

// Where a business stands: worked out once from the city.
struct TradeSite {
    int   id = 0;
    FirmKind kind = FirmKind::Cart;
    std::string name;                                  // what it is called when it is bought
    std::string street;
    float foot = 1.0f;                                 // how many go past, against an ordinary corner
    float purse = 1.0f;                                // how much they have on them
    Cents price = 0, rent = 0;                         // for it, and a week for the ground
    // How the hours of a day are different here: offices, sleepers, night life. 0..1 each.
    float offices = .3f, homes = .5f, night = .2f, visitors = .2f;
};

// The hour as it is out on the pavement.
struct TradeHour {
    int   day = 0, hour = 0;
    float degrees = 14, rain = 0, snow = 0;
    float stir = 1.0f;                                 // more people than usual: a parade, or fewer: a blizzard
    bool  dark = false;                                // no current
    bool  owner = false;                               // the player stands behind the counter himself
    float ownerSkill = .7f;
};

// What a firm tells the one who owns it.
struct FirmWord { int firm = 0; bool bad = false; std::string text; };

class TradeFirm {
public:
    static constexpr int kTrail = 60;

    int      id = 0;                                   // the site's
    FirmKind kind = FirmKind::Cart;
    std::string name;
    TradeSite site;
    int      since = 0;
    bool     shut = false;                             // by the player's own hand
    int      sealed = -1;                              // by the city, till this day
    int      open = 7, close = 19;
    float    price[kWaresMost];                        // against what one usually asks, .5..2
    bool     sells[kWaresMost];
    float    pantry[kGoods] = {};
    float    age[kGoods] = {};                         // of a perishable: 0 this morning's .. 1 fit for the bin
    float    cover = 1.6f;                             // days of goods to order for
    bool     orders = true;                            // the morning's order is made without asking
    float    deal[kGoods];                             // a contract's price for a good, against the market; 1: none
    std::vector<Worker> staff;
    uint32_t gear = 0;                                 // a bit for each Gear
    int      units = 0;
    float    fit = 1.0f, clean = 1.0f;                 // the machines, the floor
    float    fame = .32f;                              // 0 nobody has heard of it .. 1 people cross the river for it
    float    advert = 0;                               // what is still remembered of the last leaflets
    float    rival = 0;                                // the share somebody else has taken away, 0..0.6
    float    sway = 1.0f;                              // anything else that keeps people away or brings them; goes back to 1
    float    quality = .6f;                            // of what is given out, as of the last hour
    Cents    box = 0, hold = 20000;                    // the money there, and what stays in it overnight
    Cents    owed = 0;                                 // rent not paid
    int      rentLate = 0;
    int      licenceTill = 0;
    bool     insured = false;
    float    known = 0;                                // to the inspectors: what they found last time, 0 clean .. 1
    Cents    paidFor = 0;
    TradeTrail<kTrail> trailSales, trailProfit;
    DayBook  today, yesterday, week, lastWeek, all;

    void begin(const TradeSite& s, int day);
    const FirmInfo& info() const { return firmInfo(kind); }
    bool  isOpen(int day, int hour) const;             // the door, not whether anybody is there
    bool  has(const char* gearKey) const;
    bool  has(int g) const { return g >= 0 && (gear >> g & 1u); }
    int   onShift(int day, Shift s) const;
    Worker* worker(int id);
    float watch() const;                               // eyes on the till, 0..1
    float store() const;                               // days of goods there is room for
    Cents value(const TradeMarket& m) const;           // what somebody would give for it
    Cents wagesADay() const;
    Cents usual(int ware) const;
    Cents asks(int ware, const TradeMarket& m) const;  // what is on the card now
    float stars() const { return 1.0f + 4.0f * fame; }

    // One hour goes by.
    void hour(const TradeHour& h, const TradeMarket& m, TradeRand& r);
    // Six in the morning: the goods for the day. What could not be had is said in `out`.
    void morning(const TradeHour& h, TradeMarket& m, TradeBank& bank, std::vector<FirmWord>& out);
    // Midnight: the wages, what went bad, the books, what is over to the bank.
    void midnight(int day, const TradeMarket& m, TradeBank& bank, TradeTax& tax, TradeRand& r, std::vector<FirmWord>& out, std::vector<StaffWord>& staffOut);

    // By hand.
    Cents orderCost(const TradeMarket& m, Good g, float units) const;
    bool  buyGoods(TradeMarket& m, TradeBank& bank, Good g, float units);
    float needs(Good g) const;                         // units in a day like the last few
    bool  spend(TradeBank& bank, Cents c, Cost what, const std::string& why);      // the box, then the bank
    void  cost(Cost what, Cents c) { today.cost[(int)what] += c; }
    void  sold(Cents c, int customers, float joy);     // over the counter by the player's own hand

    void save(TradeWriter& w) const;
    bool take(TradeReader& r);                         // lines after "firm"

private:
    int   pick(const TradeHour& h, TradeRand& r, bool stocked) const;
    float fits(const Ware& w, int hour) const;
    bool  stocked(const Ware& w) const;
    void  use(const Ware& w);
    float m_used[kGoods] = {};                         // today
    float m_need[kGoods] = {};                         // of a day, going by the last week
    float m_wait = 0;                                  // customers left over from the last hour: a car waits, a hungry man does not
    double m_joy = 0; int m_joys = 0;
    float m_push[kWaresMost] = {};                     // what people think it should cost, from what they have paid here
};

} // namespace pm
