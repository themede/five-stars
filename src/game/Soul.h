// =============================================================================
//  Soul.h - the people who live here, all day and every day.
//
//  Minds (Minds.h) moves the bodies one sees. Here is whose bodies they are. Some nine
//  thousand people have a home, a household, a trade, money, needs, people they are fond
//  of and people they are not, and a week. They want something, make a plan for it, find
//  the shop shut or the friend not there, and think of something else. Nobody needs to be
//  looking: somebody is lived one step at a time, from "he goes to work" to "he is there",
//  and between two steps costs nothing at all.
//
//      SoulGround    the places, by kind and by quarter; how long the way takes
//      SoulNames     what they are called
//      SoulBirth     households, trades, habits: who there is on the first morning
//      SoulFirms     whoever gives work: hours, staff, wages, stock; who opens in the morning
//      SoulNeeds     what time does to somebody
//      SoulAims      what they could want now, weighed
//      SoulPlan      how one gets it: ways, and other ways
//      SoulDo        a step begun, done, or come to nothing
//      SoulDates     what is agreed with somebody else: made, kept, missed
//      SoulTies      who is what to whom, and how it changes
//      SoulMemory    what stays of a day
//      SoulTown      the clock, the queue, the save
//
//      souls.init(ground, seed);
//      each frame:  souls.update(feed, 0.0002);        // no more than so many seconds of work
//
//  Time is in hours since the midnight before day 0, and day 0 is a Monday. Places are
//  numbers of the ground, which are those of MindsPlaces. Souls are numbers from 0; the
//  player is kSoulPlayer in whatever they remember and know.
//
//  Units: metres, hours, dollars.
// =============================================================================
#pragma once
#include <cstdint>
#include <deque>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>
#include "Psyche.h"
#include "SoulGround.h"

namespace pm {

constexpr int kSoulNobody = -1;
constexpr int kSoulPlayer = -2;

// ---- what they are -------------------------------------------------------------------------
enum class SoulNeed : uint8_t { Sleep = 0, Food, Company, Fun, Quiet, Order, Body, Faith, Count };       // 0 content .. 1 cannot think of anything else
constexpr int kSoulNeeds = (int)SoulNeed::Count;
const char* soulNeedName(SoulNeed n);

enum class SoulTrade : uint8_t {
    Infant = 0, Pupil, Student, Clerk, Manager, Shopkeeper, ShopHand, Cook, Waiter, Barkeep, Builder, Docker, Mechanic, Cleaner, Porter, Courier,
    Nurse, Teacher, Librarian, Preacher, Artist, Broker, Watchman, Retired, Homemaker, Jobless, Count
};
constexpr int kSoulTrades = (int)SoulTrade::Count;
const char* soulTradeName(SoulTrade t);
constexpr bool soulWorks(SoulTrade t) { return t >= SoulTrade::Clerk && t <= SoulTrade::Watchman; }

// ---- what they want ---------------------------------------------------------------------------
enum class SoulAim : uint8_t {
    None = 0, Sleep, Rest, Eat, Work, School, Groceries, Clothes, Errand, Coffee, Drink, Walk, Dog, Bench, Windows, Church, Study, Sport, See,
    Visit, Meet, Fetch, Bring, Doctor, Medicine, SeekWork, Rent, Borrow, Repay, MakeUp, Present, Smoke, Paper, Play, Hide, Tell, Gather, Trim, Wash, Count
};
constexpr int kSoulAims = (int)SoulAim::Count;
struct SoulAimInfo {
    const char* name;                    // for the page and the tests
    const char* says;                    // "I am going to ...": the words after it
    float       again;                   // hours before it is thought of again
};
const SoulAimInfo& soulAimInfo(SoulAim a);

// ---- what they do ------------------------------------------------------------------------------
enum class SoulDo : uint8_t {
    None = 0, Go, Stay, Sleep, Eat, Buy, Work, Learn, Wait, Talk, Collect, Leave, Pay, Ask, Heal, Round, Pray, Count
};
const char* soulDoName(SoulDo d);
struct SoulStep {
    SoulDo what = SoulDo::None;
    int    place = -1;
    float  hours = 0.0f;
    int    who = kSoulNobody;            // to wait for, to talk to, to collect
    int    arg = 0;                      // Buy: SoulGood. Wait: the date
};
constexpr int kSoulSteps = 9;
struct SoulPlan {
    SoulAim  aim = SoulAim::None;
    int      who = kSoulNobody;          // for whom, with whom
    int      place = -1;                 // where it is to be, if that was given
    int      date = -1;                  // the number of the date it keeps
    int      way = 0;                    // which of the ways to it this is
    int      n = 0, at = 0;
    SoulStep step[kSoulSteps];
    bool     done() const { return at >= n; }
    SoulStep*       now()       { return at < n ? &step[at] : nullptr; }
    const SoulStep* now() const { return at < n ? &step[at] : nullptr; }
    void add(SoulDo what, int place_, float hours, int who_ = kSoulNobody, int arg = 0) { if (n < kSoulSteps) step[n++] = { what, place_, hours, who_, arg }; }
};
// Why something has come to nothing.
enum class SoulWhy : uint8_t { None = 0, Shut, NoStaff, Sold, Dear, Full, NotThere, NoWay, Rain, Late, Refused, Ill, Afraid, NoPlace, ChangedMind, Count };
const char* soulWhyName(SoulWhy w);

enum class SoulGood : uint8_t { Food = 0, Meal, Coffee, Drink, Clothes, Medicine, Present, Paper, Household, Flowers, Trim, Wash, Bet, Count };
constexpr int kSoulGoods = (int)SoulGood::Count;
const char* soulGoodName(SoulGood g);

// ---- what is between two of them --------------------------------------------------------------------
enum class SoulKin : uint8_t { None = 0, Spouse, Sweetheart, Parent, Child, Sibling, Grandparent, Grandchild, Flatmate, Friend, Neighbour, Colleague, Boss, Staff, Regular, Rival, Former, Count };
const char* soulKinName(SoulKin k);
constexpr bool soulFamily(SoulKin k) { return k == SoulKin::Spouse || (k >= SoulKin::Parent && k <= SoulKin::Grandchild); }
struct SoulTie {                         // one side of it: the other has his own
    int     who = kSoulNobody;
    SoulKin kin = SoulKin::None;         // what the other is to me
    float   like = 0.0f;                 // -1 cannot stand them .. 1
    float   trust = 0.3f;                // 0..1
    float   close = 0.2f;                // how well they know each other, 0..1
    float   owes = 0.0f;                 // dollars: the other to me; less than nothing, I to them
    float   sore = 0.0f;                 // a quarrel not yet made up, 0..1
    int16_t day = 0;                     // when they last spoke
    int16_t days = 0;                    // ... on how many days
};

// ---- what stays -----------------------------------------------------------------------------------------
enum class SoulWhat : uint8_t {
    Shut = 0, Sold, StoodUp, Met, Missed, Late, Praised, Scolded, Hired, Fired, Paid, Broke, Lent, Borrowed, Repaid, NotRepaid, Quarrel, MadeUp,
    Kissed, Parted, Wed, Moved, Ill, Well, Gift, GotGift, GoodMeal, BadMeal, NewFriend, SawCrime, SawCrash, SawFire, SawFight, Hurt, Robbed,
    Helped, WasHelped, Threatened, Greeted, Insulted, HeardNews, Wet, Party, Won, Lost, Birthday, Death, Raise, FirstDay, Lonely, GoodDay, BadDay, Count
};
constexpr int kSoulWhats = (int)SoulWhat::Count;
const char* soulWhatName(SoulWhat w);
struct SoulMemory {
    SoulWhat what = SoulWhat::Met;
    uint8_t  times = 1;
    bool     told = false;               // to anybody: what one has told once is told again only when asked
    int      who = kSoulNobody;          // the other one in it
    int      place = -1;
    float    amount = 0.0f;              // dollars, hours, whatever it is counted in
    double   at = 0.0;
    float    feel = 0.0f;                // -1 .. 1
    float    weight = 0.5f;              // how much of it there is left, at `at`
};

// ---- what is agreed ----------------------------------------------------------------------------------------
enum class SoulDateKind : uint8_t { Coffee = 0, Meal, Drinks, Walk, Visit, Date, Party, Game, Talk, Church, Count };
const char* soulDateName(SoulDateKind k);
struct SoulDate {
    static constexpr int kMost = 6;
    SoulDateKind kind = SoulDateKind::Coffee;
    int      n = 0;
    int      who[kMost] = { -1, -1, -1, -1, -1, -1 };    // the first has asked the others
    uint8_t  state[kMost] = {};          // 0 to come, 1 on the way, 2 there, 3 gone again, 4 has called it off
    int      place = -1;
    double   at = 0.0;
    float    hours = 1.0f;
    bool     live = false, begun = false;
    uint32_t serial = 0;
    int find(int soul) const { for (int i = 0; i < n; ++i) if (who[i] == soul) return i; return -1; }
    int there() const { int k = 0; for (int i = 0; i < n; ++i) k += state[i] == 2; return k; }
};

// Something done on the same days of every week.
struct SoulHabit {
    uint8_t days = 0;                    // bit 0 is Monday
    float   from = 12.0f, hours = 1.0f;
    int     place = -1;
    SoulAim aim = SoulAim::Coffee;
    int     who = kSoulNobody;           // with whom
    float   keen = 0.8f;                 // how surely
    int16_t last = -1;                   // the day it was last seen to
};

enum class SoulBy : uint8_t { Foot = 0, Train, Bus, Count };

struct Soul {
    int         id = 0;
    uint32_t    seed = 1, rng = 1;
    const char* first = "";
    const char* last = "";
    bool        woman = false, dog = false, regular = false;      // regular: one of MindsRegulars, with that number
    uint8_t     age = 30;
    uint16_t    born = 0;                // day of the year
    PsyKind     kind = PsyKind::Dreamer;
    float       is[kPsyTraits] = {};
    SoulTrade   trade = SoulTrade::Jobless;
    int         home = -1;               // a household
    int         firm = -1;
    uint8_t     shift = 0;
    int         school = -1;             // a place
    float       money = 100.0f, wage = 0.0f;       // an hour
    float       looks = 0.5f;            // how they look: for those who might fall in love

    // how they are
    float       need[kSoulNeeds] = {};
    float       joy = 0.5f, anger = 0.0f, fear = 0.0f, sorrow = 0.0f;      // 0..1
    float       ill = 0.0f;              // hours of it left
    float       coat = 0.6f;             // 1 new .. 0 in rags
    double      lived = 0.0;             // needs and mood are as of then

    // where they are
    int         place = -1;              // when they are somewhere
    int         from = -1, to = -1;      // when they are on the way
    double      t0 = 0.0, t1 = 0.0;
    int         was = -1;                // where they came from,
    double      came = -1e6;             // and when
    SoulBy      by = SoulBy::Foot;
    bool        going = false;
    bool        legs = false;            // one can see them: Minds has them, and says when they are there
    int         with = kSoulNobody;      // goes along with somebody: does nothing of his own

    // what they are at
    SoulPlan    plan;
    double      wake = 0.0;              // when something is next to be done about them
    uint32_t    stamp = 0;
    double      since = 0.0;             // this step's beginning
    float       aimAt[kSoulAims];        // when each was last seen to, hours
    int         tried[4] = { -1, -1, -1, -1 };          // places that were no good just now
    int         triedAt = 0;
    int16_t     lateDays = 0, workDay = -1;             // workDay: the last one they turned up on
    bool        changed = false;         // is no longer what the seed made of them: goes into the save
    float       worked = 0.0f;           // hours not yet paid for
    bool        atWork = false;
    // Something that has been put into his head: he does it when he next has a choice.
    struct Wish { SoulAim aim = SoulAim::None; int who = kSoulNobody, place = -1; double till = 0.0; float keen = 0.0f; } wish;
    SoulWhy     why = SoulWhy::None;     // what the last thing failed for
    SoulAim     lost = SoulAim::None;    // ... and what it was

    std::vector<SoulTie>    ties;
    std::vector<SoulMemory> memories;
    std::vector<SoulHabit>  habits;
    std::vector<int>        dates;

    float trait(PsyTrait t) const { return is[(int)t]; }
    float& of(SoulNeed n) { return need[(int)n]; }
    float of(SoulNeed n) const { return need[(int)n]; }
    bool  child() const { return age < 14; }
    bool  old() const { return age >= 66; }
    float roll() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; }
    float mood() const { return joy - 0.8f * anger - 0.6f * fear - 0.8f * sorrow; }
    std::string name() const { return std::string(first) + " " + last; }
    Soul() { for (float& a : aimAt) a = -1e6f; }
};

struct SoulHome {
    int   place = -1;
    float rent = 90.0f;                  // a week
    float owed = 0.0f;
    float larder = 4.0f;                 // meals
    float order = 0.7f;                  // 1 tidy .. 0
    std::vector<int> who;
};

enum class SoulTradeOf : uint8_t { Office = 0, Works, Shop, Eatery, Bar, School, Hall, Church, Count };
struct SoulFirm {
    int   place = -1;
    SoulTradeOf kind = SoulTradeOf::Office;
    int   shop = -1;                     // ShopKind
    int   boss = kSoulNobody;
    int   seats = 0;                     // how many it would like to have
    std::vector<int> staff;
    bool  own = false;                   // it has no souls: strangers from elsewhere keep it, and keep its hours
    float cash = 500.0f, stock = 1.0f, name = 0.5f;      // name: what people think of it, 0..1
    float taken = 0.0f;                  // today
    int   in = 0;                        // of the staff, at work now
    int16_t shutDay = -1;                // the last day nobody came to open
    int16_t brokeWeeks = 0;
};

// Somebody who is given: one of the two hundred of MindsRegulars.
struct SoulKnown {
    const char* name = "";
    bool  woman = false, dog = false;
    int   age = 40, home = -1, work = -1;                  // places
    SoulTrade trade = SoulTrade::Jobless;
    std::vector<SoulHabit> habits;
    std::vector<int> friends;                              // numbers of others who are given
};

struct SoulSettings {
    int   souls = 9000;
    float warm = 30.0f;                  // hours lived through before the first morning
    float illness = 0.004f;              // a day, in summer
};

struct SoulFeed {
    int    day = 0;                      // 0 is a Monday
    float  hour = 12.0f;
    int    year = 0;                     // day of the year of day 0
    float  rain = 0.0f, snow = 0.0f, degrees = 16.0f;
};

// What they believe of a place, by whoever keeps count of what they believe (SoulKnow.h).
struct SoulLore {
    virtual ~SoulLore() = default;
    virtual float shuns(int soul, int place) const = 0;    // 0: nothing against it .. 1: not for the world; less than 0: well spoken of
};

class Souls {
public:
    SoulLore* lore = nullptr;
    // `known` come first, and keep their numbers.
    void init(SoulGround ground, uint32_t seed = 0x50A15u, const SoulSettings& settings = {}, std::vector<SoulKnown> known = {});
    // Goes on until the clock of the feed, or until so many seconds have been spent on it;
    // what is left over is caught up with in the next frames.
    void update(const SoulFeed& f, double seconds = 0.0002);
    void live(double until, double seconds = 1e9);         // by the clock alone, for the warm up and for tests

    // ---- looking in ----
    const std::vector<Soul>&     all() const { return m_all; }
    const Soul&                  at(int i) const { return m_all[(size_t)i]; }
    bool                         is(int i) const { return i >= 0 && i < (int)m_all.size(); }
    const std::vector<SoulHome>& homes() const { return m_homes; }
    const std::vector<SoulFirm>& firms() const { return m_firms; }
    const std::vector<SoulDate>& dates() const { return m_dates; }
    const SoulGround&            ground() const { return m_ground; }
    const std::vector<int>&      here(int place) const { return m_here[(size_t)place]; }      // who is at a place
    const std::vector<int>&      onWay() const { return m_onWay; }
    const SoulFeed&              feed() const { return m_f; }
    double now() const { return m_now; }
    int    day() const { return (int)std::floor(m_now / 24.0); }
    float  hour() const { return (float)(m_now - 24.0 * std::floor(m_now / 24.0)); }
    int    weekday() const { return ((day() % 7) + 7) % 7; }
    bool   open(int place, double at) const;               // there is somebody to serve one
    const SoulTie* tie(int a, int b) const;
    int    firmAt(int place) const { return m_firmAt[(size_t)place]; }
    std::string about(int soul) const;                     // a page: who, how, what and why
    std::string doing(int soul) const;                     // "on the way to work"
    float  busy() const { return m_behind; }               // hours the clock of the souls is behind

    // ---- for the legs (SoulLegs.h) ----
    // Every setting out, the last few thousand of them, by a number that only grows.
    struct Trip { int soul = -1, from = -1, to = -1; double at = 0.0; };
    static constexpr size_t kTrips = 4096;
    size_t trips() const { return m_tripN; }
    const Trip& trip(size_t i) const { return m_trip[i % kTrips]; }
    // What has happened to anybody that others might talk about, and who has talked with whom: two more such lists.
    struct News { int soul = -1; SoulWhat what = SoulWhat::Met; int who = kSoulNobody, place = -1; double at = 0.0; float amount = 0.0f, feel = 0.0f, weight = 0.0f; };
    struct Talked { int a = -1, b = -1, place = -1; double at = 0.0; float hours = 0.0f, warmth = 0.0f; bool quarrel = false, near_ = false; };
    static constexpr size_t kNews = 4096, kTalked = 8192;
    size_t news() const { return m_newsN; }
    const News& news(size_t i) const { return m_news[i % kNews]; }
    size_t talked() const { return m_talkedN; }
    const Talked& talked(size_t i) const { return m_talked[i % kTalked]; }
    float late(int soul) const;                            // hours behind the shift that has begun
    // Somebody who is somewhere and has something to do soon does it now: true when he has set out.
    bool  setOut(int soul, float within);
    void  takeLegs(int soul);
    void  giveBack(int soul, bool arrived);                // the legs are gone: he is there, or goes on unseen
    bool  stepDone(int soul);                              // on his legs he has done the step he was at; true: there is another way to go
    void  setPlace(int soul, int place);

    // ---- what the world does to them ----
    void  happens(int soul, SoulWhat what, float feel, float weight, int who = kSoulNobody, int place = -1, float amount = 0.0f);
    void  shake(int soul, float fear, float anger);
    void  think(int soul);                                 // whatever they are at, they think again now
    // Puts something into their head for the next hours. `now`: they drop what they are at.
    void  wish(int soul, SoulAim a, int who, int place, float hours, float keen = 1.0f, bool now = false);
    // What one thinks of another, moved by what one has heard. Makes the tie when there is none and `make`.
    void  feels(int soul, int about, float like, float trust, float sore, bool make = false);
    void  earns(int soul, float dollars) { if (is(soul)) { m_all[(size_t)soul].money += dollars; m_all[(size_t)soul].changed = true; } }
    void  spoken(int firm, float better);                  // the name of a firm goes up or down
    // Between two who stand together: how it goes, and what comes of it. `hours` they have.
    struct Chat { int a = -1, b = -1; float warmth = 0.0f; bool quarrel = false, madeUp = false, invited = false, fresh = false; int date = -1; };
    Chat  speak(int a, int b, float hours, bool seen = false);

    std::string save() const;
    bool  load(const std::string& text, double shift = 0.0);           // shift: hours by which now is later than it was then

    struct Counts {
        long long steps = 0, aims[kSoulAims] = {}, kept[kSoulAims] = {}, failed[(int)SoulWhy::Count] = {}, lost[kSoulAims][(int)SoulWhy::Count] = {}, again = 0, dropped = 0, dates = 0, met = 0, stoodUp = 0, talks = 0,
                  quarrels = 0, madeUp = 0, pairs = 0, parted = 0, hired = 0, fired = 0, late = 0, ill = 0, shutDays = 0, friends = 0, sold = 0, trips = 0;
    } counts;
    struct Cost { double last = 0.0, worst = 0.0; int steps = 0; } cost;

private:
    friend class SoulKeeper;
    struct Due { double at; int soul; uint32_t stamp; bool operator<(const Due& o) const { return at > o.at; } };

    // --- SoulBirth.cpp
    void  settle(uint32_t seed);
    void  household(int place, uint32_t n);
    int   born(uint32_t n, bool woman, int age, const char* last);
    void  character(Soul& s);
    void  schools();
    void  trades(uint32_t seed);
    void  habits(uint32_t seed);
    // --- SoulFirms.cpp
    void  firms(uint32_t seed);
    void  hire(Soul& s, int firm, SoulTrade t);
    void  fire(Soul& s, SoulWhat how);
    bool  shiftOn(const Soul& s, int day, float& from, float& to) const;
    double shiftNext(const Soul& s, double from) const;    // when the next one begins; 1e18: none
    void  clockIn(Soul& s, double due);
    void  clockOut(Soul& s, float hours);
    void  firmsDay();
    void  firmsWeek();
    float price(const SoulFirm& f, SoulGood g) const;
    // --- SoulNeeds.cpp
    void  pass(Soul& s);                                   // the time since `lived`
    void  soulsDay(Soul& s);
    // --- SoulAims.cpp
    void  decide(Soul& s);
    float want(const Soul& s, SoulAim a, float free, int& who, int& place) const;
    struct Duty { double leave = 1e18, due = 1e18; SoulAim aim = SoulAim::None; int who = kSoulNobody, place = -1, date = -1, habit = -1, day = 0; };
    Duty  nextDuty(const Soul& s) const;                   // what he has to leave for first, and when
    bool  begin(Soul& s, SoulAim a, int who = kSoulNobody, int place = -1, int date = -1);
    bool  takeUp(Soul& s, const Duty& d);
    int   confidant(const Soul& s, float like) const;      // somebody one goes to with it
    // --- SoulPlan.cpp
    bool  plan(Soul& s, float free);                       // s.plan.aim by its way number `way`; false: no such way
    int   seek(const Soul& s, MindPlace k, int from, float most, int shop = -1) const;

    // --- SoulDo.cpp
    void  step(Soul& s);                                   // what is due now
    void  start(Soul& s);                                  // the step plan.at
    void  finish(Soul& s);
    void  fail(Soul& s, SoulWhy w);
    void  arrive(Soul& s);
    void  effect(Soul& s, SoulAim a, float hours);         // what so many hours of it do to somebody
    void  go(Soul& s, int place);
    void  stay(Soul& s, float hours);
    void  leavePlace(Soul& s);
    void  putAt(Soul& s, int place);
    void  schedule(Soul& s, double at);
    SoulWhy buy(Soul& s, SoulGood g, int place);
    void  mingle(Soul& s, float hours);                    // whoever is there too
    void  bring(Soul& s, int place);                       // those who go along with him
    void  letGo(Soul& s);
    // --- SoulDates.cpp
    int   agree(SoulDateKind k, int host, const int* others, int n, int place, double at, float hours);
    bool  invite(Soul& a, Soul& b, SoulDateKind k);
    void  callOff(int date, int who, bool say);
    void  dateOver(int date);
    void  waitFor(Soul& s);
    bool  freeAt(const Soul& s, double from, double to) const;
    void  datesDay();
    // --- SoulTies.cpp
    SoulTie* tieOf(Soul& a, int b) { for (SoulTie& t : a.ties) if (t.who == b) return &t; return nullptr; }
    SoulTie& bond(Soul& a, int b, SoulKin k, float like, float trust, float close);
    void  bondBoth(int a, int b, SoulKin ab, SoulKin ba, float like, float close);
    void  ties(uint32_t seed);
    void  tiesDay(Soul& s);
    int   somebody(const Vec3& at, float radius, uint32_t n) const;        // who lives round there
    bool  couldLove(const Soul& a, const Soul& b) const;
    int   mate(const Soul& s) const { for (const SoulTie& t : s.ties) if (t.kin == SoulKin::Spouse || t.kin == SoulKin::Sweetheart) return t.who; return kSoulNobody; }
    float suits(const Soul& a, const Soul& b) const;       // -1..1: how well they get on
    void  quarrel(Soul& a, Soul& b, float hard);
    void  makeUp(Soul& a, Soul& b);
    void  pairUp(Soul& a, Soul& b);
    void  part(Soul& a, Soul& b);
    void  moveIn(Soul& s, int home);
    // --- SoulMemory.cpp
    void  remember(Soul& s, SoulWhat w, float feel, float weight, int who = kSoulNobody, int place = -1, float amount = 0.0f);
    // --- SoulTown.cpp
    void  midnight();
    void  weather(const SoulFeed& was);
    void  smallHours(double until);

    SoulGround  m_ground;
    SoulSettings m_set;
    SoulFeed    m_f;
    uint32_t    m_seed = 1, m_rng = 1, m_serial = 0;
    double      m_now = 0.0, m_day = 0.0;                  // m_day: the next midnight
    size_t      m_daily = 0;                               // how many have had their small hours
    float       m_behind = 0.0f;
    std::vector<Soul>     m_all;
    std::vector<SoulKnown> m_known;
    std::deque<std::string> m_words;                       // the names of those who are given, cut in two
    std::vector<SoulHome> m_homes;
    std::vector<SoulFirm> m_firms;
    std::vector<int>      m_firmAt;                        // by place, -1
    std::vector<SoulDate> m_dates;
    std::vector<int>      m_dateFree;
    std::vector<std::vector<int>> m_here;
    std::vector<int>      m_onWay, m_wayAt;                // m_wayAt: by soul, where in m_onWay
    std::vector<Trip>     m_trip = std::vector<Trip>(kTrips);
    size_t                m_tripN = 0;
    std::vector<News>     m_news = std::vector<News>(kNews);
    std::vector<Talked>   m_talked = std::vector<Talked>(kTalked);
    size_t                m_newsN = 0, m_talkedN = 0;
    std::priority_queue<Due> m_due;
    float roll() { m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5; return (float)(m_rng >> 8) / 16777216.0f; }
};

inline double soulDayOf(double t) { return std::floor(t / 24.0); }
inline float  soulHourOf(double t) { return (float)(t - 24.0 * std::floor(t / 24.0)); }

} // namespace pm
