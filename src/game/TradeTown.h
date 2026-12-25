// =============================================================================
//  TradeTown.h - the whole economy of the city and what the player has in it, by the hour.
//
//  Market, shelves, bank, tax office, those who look for work, the player's businesses
//  and flats, and the one clock that drives them all. No people, no pictures, no window:
//  a test runs years of it in a second.
//
//      town.weather(...)           whenever it is known
//      town.advance(day, hour)     every frame; whole hours that have gone by are lived through
//      town.takeCash()             what to add to the purse, whole dollars
//      town.takeWords()            what the player should hear of
//
//  Money of the player's own is in two places: the pocket (the game's purse, in whole
//  dollars) and the bank. pay() takes it from the account and, when that is not
//  enough, from the pocket.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "TradeBank.h"
#include "TradeFirm.h"
#include "TradeFlats.h"
#include "TradeMarket.h"
#include "TradeShelves.h"
#include "TradeSites.h"
#include "TradeStaff.h"
#include "TradeTax.h"

namespace pm {

struct TownWord { int day = 0, firm = -1; bool bad = false, loud = true; std::string text; };       // loud: worth a line on the screen

class TradeTown {
public:
    static constexpr int kLog = 60, kFirmsMost = 8, kCatchUp = 72;       // hours lived through one by one after a leap of the clock

    TradeTown() : shelves(market) {}
    TradeTown(const TradeTown&) = delete;
    void reset(uint32_t seed);

    TradeMarket  market;
    TradeShelves shelves;
    TradeBank    bank;
    TradeTax     tax;
    TradeHands   hands;
    TradeFlats   flats;
    TradeSites   sites;
    std::vector<TradeFirm> firms;
    TradeRand    rand{ 0x70B7u };

    // ---- the clock ---------------------------------------------------------
    void  weather(float degrees, float rain, float snow, uint32_t events);
    void  advance(int day, float hour);
    int   day() const { return m_day; }
    int   hour() const { return m_hour; }
    // Hooks for what is built on top (Trade.cpp): called after each hour and each midnight.
    struct Listener { virtual ~Listener() = default; virtual void hour(int day, int h) = 0; virtual void midnight(int day) = 0; };
    Listener* listener = nullptr;
    // The player himself behind a counter for the coming hour.
    int   ownerAt = -1; float ownerSkill = .6f;
    TradeHour now() const;

    // ---- the player's money --------------------------------------------------
    void  purse(int dollars) { m_purse = dollars; }
    Cents pocket() const { return (Cents)m_purse * kDollar + m_change; }
    Cents wealth() const { return pocket() + bank.balance(); }           // what can be paid at once
    bool  pay(Cents c, const std::string& what);
    void  give(Cents c) { m_change += c; }             // into the pocket
    int   takeCash();
    bool  deposit(Cents c), withdraw(Cents c);

    // ---- to be had -------------------------------------------------------------
    TradeFirm* firm(int id);
    const TradeFirm* firm(int id) const { return const_cast<TradeTown*>(this)->firm(id); }
    bool  owns(int id) const { return firm(id) || flats.find(id); }
    Cents asked(int id) const;                          // for a business or a flat, this week
    void  agree(int id, Cents c, int days);             // a price talked down to
    const char* cannotBuy(int id) const;                // nullptr: he can
    bool  buy(int id, Cents loan);                      // `loan` of it from the bank
    Cents worth(int id) const;                          // what somebody gives for it now
    bool  sell(int id);
    void  lose(int id, const std::string& why);         // the bank, the city, a card game
    Cents weekly() const;                               // what all of it brings in a week, as the bank reckons
    Cents owned() const;                                // everything the player has, less what is owed

    // ---- running it --------------------------------------------------------------
    bool  hire(int firm, int hand, Shift s);
    bool  fire(int firm, int worker);
    bool  gear(int firm, int which);
    bool  unit(int firm);                               // one more cab, one more lift
    bool  service(int firm);  Cents serviceCost(const TradeFirm& f) const;
    bool  leaflets(int firm, int size);  static Cents leafletCost(int size);
    int   freeSpot(const TradeFirm& f, Shift s) const;  // how many more could work then

    // ---- what is said ----------------------------------------------------------
    void  say(int firm, bool bad, const std::string& t, bool loud = true);
    std::vector<TownWord> takeWords() { std::vector<TownWord> w; w.swap(m_words); return w; }
    const std::vector<TownWord>& log() const { return m_log; }           // the newest last
    const std::vector<TradeNews>& papers() const { return m_papers; }    // what was in the news, the newest last
    std::vector<StaffWord> takeStaff() { std::vector<StaffWord> w; w.swap(m_staff); return w; }   // those that want an answer
    std::vector<BankWord>  seized() { std::vector<BankWord> w; w.swap(m_seized); return w; }

    std::string save();
    void load(const std::string& text);                 // over a town that has just been reset and has its sites
    // What another part keeps in the same text: it is given each line that is nobody's here.
    struct Keeper { virtual ~Keeper() = default; virtual void save(TradeWriter& w) = 0; virtual bool take(TradeReader& r) = 0; };
    Keeper* keeper = nullptr;

private:
    void step();                                        // one hour
    void midnight();
    struct Deal { int id = 0; Cents price = 0; int until = 0; };
    std::vector<Deal> m_deals;
    std::vector<TownWord> m_words, m_log;
    std::vector<TradeNews> m_papers;
    std::vector<StaffWord> m_staff;
    std::vector<BankWord> m_seized;
    int   m_day = -1, m_hour = 0, m_purse = 0;
    Cents m_change = 0;
    float m_degrees = 14, m_rain = 0, m_snow = 0;
    double m_warm = 0, m_wet = 0, m_white = 0; int m_seen = 0;           // of the day so far
    uint32_t m_events = 0;
};

} // namespace pm
