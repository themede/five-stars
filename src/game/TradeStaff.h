// =============================================================================
//  TradeStaff.h - those who work for the player: who they are, what they can do, what
//  they want for it, and what goes on in them while they do it.
//
//  Everybody has four numbers (hand, manner, honesty, stamina) and one thing people
//  say about them. The numbers move: a hand gets better by working, mostly beside a
//  better one; a mood follows the wage against what others pay, the hours, whether
//  the figures on Friday were on time, and how one was answered the last time one
//  asked. Out of the mood come the rest: who is late, who falls ill on fine days, who
//  stays when it is hard, and who has been putting a dollar aside that was not theirs.
//
//  Those looking for work change every few days. What they say about themselves is
//  not always so: the numbers are seen as they are only after some days at work.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "TradeKit.h"

namespace pm {

enum class WorkRole : int { Counter = 0, Cook, Barkeep, Mechanic, Driver, Dispatcher, Porter, Guard, Count };
constexpr int kWorkRoles = (int)WorkRole::Count;
const char* workRoleName(WorkRole r);
Cents workRoleWage(WorkRole r);                        // a day, for an ordinary hand

enum class WorkTrait : int {
    None = 0, EarlyBird, NightOwl, Careful, Charmer, Fingers, Proud, Student, Gossip, Clumsy, Singer, Gambler, Mother, Union, Honest, Dreamer, Strong, Cousin, Count
};
constexpr int kWorkTraits = (int)WorkTrait::Count;
struct TraitInfo { const char* key; const char* name; const char* line; };
const TraitInfo& traitInfo(WorkTrait t);

enum class Shift : int { Morning = 0, Evening, Night, Count };       // 6-14, 14-22, 22-6
inline Shift shiftAt(int hour) { return hour >= 6 && hour < 14 ? Shift::Morning : hour >= 14 && hour < 22 ? Shift::Evening : Shift::Night; }
const char* shiftName(Shift s);

struct Worker {
    int   id = 0;
    uint32_t seed = 1;                                 // the face, and the name
    WorkRole role = WorkRole::Counter;
    WorkTrait trait = WorkTrait::None;
    float hand = .5f, manner = .5f, honest = .8f, stamina = .6f;       // 0..1
    Cents wage = 3000;                                 // a day
    float mood = .65f;                                 // 0 about to go .. 1 would not work anywhere else
    float tired = 0;                                   // 0..1
    Shift shift = Shift::Morning;
    int   off = 6;                                     // the weekday that is free
    int   since = 0;                                   // the day they began
    int   sickTill = -1, awayTill = -1;
    int   asked = -100;                                // when they last asked for more
    int   unpaid = 0;                                  // wages owed, in days
    int   claims = 0;                                  // for one who only applies: by how much they flatter themselves, per cent
    Cents taken = 0;                                   // out of the till, all told

    std::string name() const;                          // "Rosa Imhof"
    std::string first() const;
    int   days(int day) const { return day - since; }
    bool  known(int day) const { return days(day) >= 6; }              // seen at work long enough to be judged
    bool  works(int day, Shift s) const;               // is he there
    float speed() const;                               // against an ordinary hand
    float grace() const;                               // how those served feel about it, -1..1
};

// What happened to somebody, for the one who runs the place.
enum class StaffDid : int { None = 0, Sick, Late, WantsMore, Quits, Caught, Learned, Broke, Brilliant };
struct StaffWord { StaffDid did = StaffDid::None; int worker = 0; Cents sum = 0; std::string text; };

Worker makeWorker(uint32_t seed, WorkRole role, int day, float quality);
// One day of somebody's life at work. `fair` is what others pay for it, `best` the best hand among those he works with.
void staffDay(Worker& w, int day, Cents fair, float best, bool busy, TradeRand& r, std::vector<StaffWord>& out);
Cents fairWage(const Worker& w, float index);
// What they take out of a till with so much in it today; `watch` 0..1 is how well it is looked after.
Cents staffTakes(Worker& w, Cents takings, float watch, TradeRand& r, bool& caught);

// Those who are looking for work in the city this week.
class TradeHands {
public:
    static constexpr int kMost = 9;
    void day(int day, const float need[kWorkRoles], TradeRand& r);
    const std::vector<Worker>& all() const { return m_all; }
    bool take(int id, Worker& out);                    // hires: off the list
    void back(Worker w) { if ((int)m_all.size() < kMost) m_all.push_back(w); }
    void save(TradeWriter& w) const;
    bool load(TradeReader& r);
    int  nextId() { return m_next++; }
    void atLeast(int id) { if (m_next <= id) m_next = id + 1; }
private:
    std::vector<Worker> m_all;
    int m_next = 1;
};

void putWorker(TradeWriter& w, const Worker& k);
bool getWorker(TradeReader& r, Worker& k);

} // namespace pm
