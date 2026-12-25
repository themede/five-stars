// =============================================================================
//  TradeDeals.h - three ways to a price: talking, bidding, and signing.
//
//  TradeHaggle    one seller, one thing. He has a price he says and one he would take, and
//                 some patience. What wears it out is an offer that is no offer; what
//                 helps is a reason: a fault one has seen, cash on the table, the door.
//  TradeAuction   Saturday afternoons at the auction house. Lots with a history, some of it
//                 true. Each of the others in the room has an idea of what a thing is
//                 worth and a purse, and the player sees neither.
//  TradeContracts work promised ahead: so many of a thing every day for some weeks at a
//                 price that does not move, whatever the market does meanwhile.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "TradeTown.h"

namespace pm {

// ================================ talking =====================================
enum class HaggleMove : int { Offer = 0, Fault, Cash, Praise, Door, Count };
class TradeHaggle {
public:
    enum State : int { Idle = 0, Talking, Agreed, Gone };
    // `soft` 0..1: how glad he would be to be rid of it, or how well he knows the player. `fault`: something
    // is wrong with the thing and can be pointed at.
    void begin(Cents asked, float soft, bool fault, uint32_t seed);
    void end() { m_state = Idle; }
    State state() const { return m_state; }
    Cents asks() const { return m_ask; }               // what he wants now
    Cents first() const { return m_first; }
    float patience() const { return m_patience; }      // 0..1
    const std::string& said() const { return m_said; }
    bool  can(HaggleMove m) const;                     // each reason only once
    Cents offerFor(int which) const;                   // three sums to offer: 0 bold, 1 middling, 2 close
    void  offer(Cents c);
    void  move(HaggleMove m);
    void  accept() { if (m_state == Talking) m_state = Agreed; }
private:
    void  cool(float d, const char* gone);
    State m_state = Idle;
    Cents m_first = 0, m_ask = 0, m_floor = 0, m_last = 0;
    float m_patience = 1;
    bool  m_fault = false;
    unsigned m_used = 0;
    TradeRand m_r;
    std::string m_said;
};

// ================================ bidding =====================================
struct Curio {                                         // a thing one owns for no reason
    uint32_t seed = 0;                                 // 0: none
    int   kind = 0;
    Cents paid = 0;
    int   since = 0, shownAt = 0;                      // the business it hangs in; 0: at home
    bool  known = false;                               // somebody has had a proper look at it
    std::string name() const, story() const;
    Cents guess() const;                               // what the catalogue says
    Cents worth() const;                               // what it is worth: seen only when `known`
    bool  real() const;
};
struct Lot {
    enum What : int { Thing = 0, Goods, Place } what = Thing;
    Curio curio;
    Good  good = Good::Count; float units = 0;
    int   place = 0;                                   // a site whose owner has gone broke
    std::string name, line;
    Cents guess = 0;
};
class TradeAuction {
public:
    static constexpr int kFrom = 14, kLots = 6, kWeekday = 5;          // Saturdays at two
    static bool dayOf(int day) { return TradeDate{ day }.weekday() == kWeekday; }
    bool open(int day, float hour) const { return dayOf(day) && hour >= (float)kFrom && hour < 18.0f && m_done != day; }
    void gather(TradeTown& t);                         // the catalogue of the coming Saturday
    const std::vector<Lot>& lots() const { return m_lots; }
    int   day() const { return m_day; }

    // In the room.
    bool  sitting() const { return m_on; }
    void  sit(int day);
    void  leave() { m_on = false; }
    void  update(float dt, TradeTown& t);
    int   at() const { return m_at; }                  // the lot under the hammer
    Cents bid() const { return m_bid; }
    Cents next() const;                                // what the next bid would be
    int   leader() const { return m_leader; }          // -1 nobody, 0 the player, else one of the others
    float left() const { return m_left; }              // until the hammer, seconds
    const std::string& said() const { return m_said; }
    static const char* bidder(int i);
    bool  raise(TradeTown& t);                         // the player
    int   won() const { return m_won; }
    std::vector<Curio> takeWon() { std::vector<Curio> w; w.swap(m_got); return w; }

    void save(TradeWriter& w) const;
    bool take(TradeReader& r);
private:
    void next_(TradeTown& t);
    std::vector<Lot> m_lots;
    std::vector<Curio> m_got;
    int   m_day = -1, m_done = -1, m_at = 0, m_leader = -1, m_calls = 0, m_won = 0;
    bool  m_on = false;
    Cents m_bid = 0, m_limit[5] = {};
    float m_left = 0, m_think = 0;
    std::string m_said;
};
void curioWrite(TradeWriter& w, const Curio& c);
Curio curioRead(TradeReader& r);

// ================================ signing =====================================
struct Contract {
    int   id = 0, firm = 0, ware = 0;                  // of firmWares(kind)
    std::string with;
    int   aDay = 0, days = 0, left = 0, missed = 0, offered = 0;
    Cents each = 0, penalty = 0;
    Cents got = 0, spent = 0;
    bool  signed_ = false;
};
class TradeContracts {
public:
    void  day(TradeTown& t, std::vector<TownWord>& out);         // each midnight: the vans have been
    const std::vector<Contract>& all() const { return m_all; }
    bool  sign(int id);
    bool  drop(TradeTown& t, int id);                  // with the penalty
    Cents costToday(const TradeTown& t, const Contract& c) const;  // of one
    void  save(TradeWriter& w) const;
    bool  take(TradeReader& r);
private:
    std::vector<Contract> m_all;
    int m_next = 1;
};

} // namespace pm
