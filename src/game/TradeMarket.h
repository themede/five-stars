// =============================================================================
//  TradeMarket.h - the morning market: how much there is of everything, and what
//  it costs today.
//
//  For each good the city holds a heap. Every day some is used and some arrives.
//  What arrives was sent on its way days ago, when the price then said it was worth
//  sending; what is used depends on the price now, the season, the sky and what is
//  going on. When the heap is low the price climbs, buyers draw back and more is
//  sent; when it is high the other way round. So every price finds its way home,
//  and nothing here can run away, however long the city goes on.
//
//  Causes are what pushes it: a strike in the harbour, a late frost, a heat wave, a
//  street fair. Each has a beginning that is in the news, an end that is too, and a
//  mark on the goods it touches, which is why something is dear.
//
//      market.day(today)            once each midnight
//      market.price(Good::Coffee)   cents for one unit, to those who buy by the unit
//      market.buy(...)              takes it off the heap, and moves the price
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "TradeGoods.h"

namespace pm {

// What the day was like, as the game has seen it.
struct TradeDay {
    int   day = 0;
    float degrees = 14.0f;                             // about noon
    float rain = 0.0f, snow = 0.0f;                    // 0..1, over the day
    uint32_t events = 0;                               // a bit for each CityEventKind that was on
};

struct CauseInfo {
    const char* key;                                   // for the save file
    const char* head;                                  // the news when it begins
    const char* body;
    const char* over;                                  // ... and when it is done
    const char* why;                                   // three words beside a price: "dock strike"
    int   from;                                        // GoodFrom whose road it shuts, -1: none
    Good  goods[4];                                    // or these goods only; Count: no more
    float supply;                                      // what still arrives, 1: all of it, 1.5: half as much again
    float demand;                                      // what is wanted, against an ordinary day
    int   least, most;                                 // days
    float weight;                                      // how often; 0: only when something calls it
    int   first, last;                                 // days of the year it can begin; may go over New Year
};
const std::vector<CauseInfo>& tradeCauses();
int causeByKey(const std::string& key);                // -1

struct TradeCause { int kind = 0, from = 0, until = 0; float strength = 1.0f; };
struct TradeNews  { int day = 0; std::string head, body; };

// How a price stands to an ordinary week.
enum class PriceMood : int { Cheap = 0, Fair, Dear, Scarce };

class TradeMarket {
public:
    static constexpr int kTrail = 30;

    explicit TradeMarket(uint32_t seed = 0x3A4Cu) { reset(seed); }
    void reset(uint32_t seed);
    // One day goes by. The news of it comes on top of what is waiting in news().
    void day(const TradeDay& d);

    Cents price(Good g) const { return (Cents)(m_g[(int)g].price + .5f); }
    // Against an ordinary week, the general level of prices left out: 1.3 is dear.
    float level(Good g) const { return m_g[(int)g].price / ((float)goodInfo(g).cents * m_index); }
    float trend(Good g) const;                         // a week ago to now: +0.1 is a tenth dearer
    float store(Good g) const { return m_g[(int)g].stock / target(g); }        // 1: as much as there should be
    PriceMood mood(Good g) const;
    const TradeTrail<kTrail>& trail(Good g) const { return m_g[(int)g].trail; }
    float index() const { return m_index; }            // what a dollar has come to: 1.04 is four per cent up
    std::string why(Good g) const;                     // the cause that weighs most on it; empty: none

    // How many could be had today at all, and what so many cost: a large order pays more.
    int   offered(Good g) const;
    Cents quote(Good g, float units) const;
    Cents buy(Good g, float units);                    // off the heap; what it cost
    Cents sell(Good g, float units);                   // back to a dealer, at two thirds
    Cents cost(const Recipe& r) const;                 // the material of one, today

    const std::vector<TradeCause>& causes() const { return m_causes; }
    // Something in the city that the market should know of: true when it began.
    bool  begin(const char* key, int days = 0, float strength = 1.0f);
    std::vector<TradeNews> takeNews() { std::vector<TradeNews> n; n.swap(m_news); return n; }
    // What an old hand in the market would say about the week to come. Right more often than not.
    std::string tip(TradeRand& r) const;
    int  today() const { return m_day; }

    void save(TradeWriter& w) const;
    bool take(TradeReader& r);                         // true: the line was the market's

private:
    static constexpr int kRoad = 3;                    // days between sending and arriving
    struct Heap {
        float price = 0, stock = 0, road[kRoad] = {}, drift = 0, habit = 0;      // habit: how much more the dealers send than they reckon, learned over months
        TradeTrail<kTrail> trail;
    };
    static float target(Good g);
    float supplyOf(Good g) const;
    float demandOf(Good g, const TradeDay& d) const;
    void  begin(int kind, int days, float strength);
    void  look(const TradeDay& d);

    Heap  m_g[kGoods];
    std::vector<TradeCause> m_causes;
    std::vector<TradeNews> m_news;
    TradeRand m_rng;
    int   m_day = -1;
    int   m_hot = 0, m_cold = 0, m_wet = 0;            // days on end
    float m_index = 1.0f, m_push = 0.0f;
};

} // namespace pm
