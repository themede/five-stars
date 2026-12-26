// =============================================================================
//  TradeWork.h - standing behind the counter oneself, and making a living of it.
//
//  A shift is some ten customers. Each wants something, and there are four answers, one
//  of them right: the order put together as it was said, the change out of a five, the
//  sum of two things, what is wrong with a car that whistles, which cab is nearest.
//  Who is quick is tipped; who is wrong is told so. It is the same work in a business of
//  the player's own, where the money goes into the box, and in other people's,
//  where there is a wage and a foreman.
//
//  A career is what comes of shifts for others: from helper to manager, trade by trade
//  what the hands have learnt, and what a name is worth when one asks for something.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "TradeFirm.h"

namespace pm {

struct WorkTurn {
    std::string who, says, ask;                        // ask: what has to be decided, for the line at the top
    std::string answer[4];
    int   n = 4, right = 0;
    float time = 9;                                    // seconds
    Cents worth = 0;                                   // over the counter
};
WorkTurn workTurn(FirmKind k, float level, TradeRand& r);              // level 0..1: how much there is to keep in mind

class TradeWork {
public:
    static constexpr int kTurns = 10;
    bool  on() const { return m_on; }
    int   site() const { return m_site; }
    bool  own() const { return m_own; }
    void  begin(int site, FirmKind k, bool own, float skill, uint32_t seed);
    void  stop();                                      // before the end: paid for what was done
    void  update(float dt, int key);                   // key 0..3, -1: none
    const WorkTurn& turn() const { return m_turn; }
    int   number() const { return m_n; }               // 1..kTurns
    float left() const { return m_left; }
    bool  between() const { return m_wait > 0; }       // the last one is going, the next has not spoken
    const std::string& said() const { return m_said; }
    int   lastKey() const { return m_key; }
    bool  lastRight() const { return m_ok; }

    struct Done { bool over = false; int site = 0; FirmKind kind = FirmKind::Cart; bool own = false; int right = 0, wrong = 0, served = 0; Cents sales = 0, tips = 0; float quick = 0; };
    bool  take(Done& out);                             // once, when the shift is over
private:
    void  next();
    bool  m_on = false, m_own = false, m_ok = false;
    int   m_site = 0, m_n = 0, m_key = -1;
    FirmKind m_kind = FirmKind::Cart;
    float m_skill = 0, m_left = 0, m_wait = 0, m_quick = 0;
    TradeRand m_r;
    WorkTurn m_turn;
    std::string m_said;
    Done  m_done;
};

enum class WorkRank : int { Stranger = 0, Helper, Hand, FirstHand, ShiftLeader, Manager, Count };
const char* workRankName(WorkRank r);
class TradeCareer {
public:
    float skill[kFirmKinds] = {};                      // 0..1
    int   shifts = 0, best = 0;                        // of all; right answers in the best one
    float name = 0;                                    // 0..100: what is said about him
    int   last = -1;                                   // the day of the last shift, and how many on it
    int   today = 0;
    Cents earned = 0;

    WorkRank rank() const;
    float toNext() const;                              // 0..1
    Cents wage(FirmKind k) const;                      // for a shift
    // nullptr: he may start.
    const char* refuses(int day, float hour, const TradeSite& s) const;
    // The foreman counts. What is paid, and what he says.
    Cents finish(const TradeWork::Done& d, int day, std::string& said);
    float asking() const { return .03f * (float)std::max(0, (int)rank() - 1); }          // off the price of a business: they know him
    void  save(TradeWriter& w) const;
    bool  take(TradeReader& r);
};

} // namespace pm
