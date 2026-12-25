// =============================================================================
//  Homes.h - having somewhere to live, and what it costs.
//
//  Eight homes (NyHomesPlan) stand open to whoever wants to look. One takes a home
//  by the week or buys it, brings furniture (NyHomesThings) and puts it where there
//  is a place for it. Then it is a home: one sleeps there to a chosen hour, cooks,
//  changes, leaves money under a loose brick, and now and then somebody knocks.
//
//  All of it is plain arithmetic. The game hands over a HomesFeed each frame and gets
//  back a HomesOut: differences to apply, nothing applied here. No renderer, no
//  clock of its own: a day has passed when the hour is less than it was.
//
//    Homes.cpp        rent and bills, buying, the furniture
//    HomesLife.cpp    sleep, meals, clothes, money put by, visitors
//    HomesSave.cpp    the text it is kept as
//    HomesScreen*.cpp the pages one does it on
//
//  What it is all for is small on purpose: comfort makes sleep worth more, and sleep
//  makes one tire a little slower for some hours. Nobody has to have a home.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../world/NyHomesPlan.h"
#include "../world/NyHomesThings.h"

namespace pm {

struct HomesFeed {
    float    hour = 12.0f;            // of the day, 0..24
    int      cash = 0;
    float    health = 100.0f;         // 0..100
    Vec3     feet;
    int      stars = 0;               // of the police: nobody sleeps with sirens about
    bool     fighting = false;        // shots or blows a moment ago
    unsigned awards = 0;              // bits of HomeAward: done in the games, the jobs, the story
    unsigned clothes = 0;             // bits of the outfits 0..11 that were bought in a shop
    int      outfit = -1;             // worn now; -1 is what he came in
};

// What the game has to do about it. Everything is a difference unless it says so.
struct HomesOut {
    bool  good = false;               // it happened (or the news is good)
    int   cash = 0;
    float health = 0, breath = 0;
    float hours = 0;                  // let the clock run on by so much
    int   stars = 0;                  // that many fewer, if nobody is looking
    int   outfit = -2;                // -2: as it is; -1: his own clothes; else put that on
    bool  moved = false;              // furniture was put somewhere else: solids and models are old
    bool  music = false;              // something began to play, or stopped: see playing()
    std::string say;                  // one line for the screen; empty: nothing to say
    void add(const HomesOut& o);
};

enum class HomeHold : int { None = 0, Rented, Owned };

struct HomeTerms { int rent, price, bills; };     // a week, for good, a week
const HomeTerms& homeTerms(HomeKind k);
constexpr int   kHomeWeek = 7;                    // days between two bills
constexpr int   kHomeBoxes = 40;                  // pieces that may wait in boxes
constexpr float kHomeResale = .85f;               // of the price of a home
constexpr float kThingResale = .55f;              // of the price of a thing
constexpr float kThingPaint = .12f;               // of the price of a thing, for another colour

// One home as one has it.
struct HomeState {
    HomeHold hold = HomeHold::None;
    int  due = 0;                     // the day of the next bill
    int  owed = 0;                    // not paid yet
    int  late = 0;                    // bills in a row that came with something still owed
    int  deposit = 0;
    int  stash = 0;
    bool standing = true;             // bills are paid without asking: from the stash, then the pocket
};

// One piece of furniture. slot -1: in a box, and boxes are wherever one goes.
struct HomeItem { int thing = 0, look = 0; HomeKind home = HomeKind::Walkup; int slot = -1; };

enum class HomeWhy : int { Fine = 0, NotYours, TooDear, NoFit, InTheWay, NoRoom, NotForSale, Owing, NoPower, NoBed, NotNow, Nothing };
const char* homeWhyText(HomeWhy w);

struct HomeMeal { const char* name; const char* line; int cost, minutes; float health, breath; int gear; };
int              homeMeals();
const HomeMeal&  homeMeal(int i);
const char*      homeOutfitName(int outfit);       // -1..11
Vec3             homeOutfitTint(int outfit);

struct HomeSleep { HomeWhy why = HomeWhy::Fine; float hours = 0, health = 0, fresh = 0; bool bed = false; };

// Somebody at the door: what they say and what one may answer.
struct HomeCaller { bool here = false; std::string who, says, answer[2]; int price = 0; };

// What is within reach of the feet.
enum class HomePage : int { None = 0, Offer, Desk, Furnish, Sleep, Kitchen, Wardrobe, Stash, Caller, Play, Count };
struct HomeReach { HomePage page = HomePage::None; HomeKind home = HomeKind::Walkup; int item = -1; std::string text; };

class Homes {
public:
    void reset() { *this = Homes(); }

    // ---- every frame -------------------------------------------------------
    // Midnights, bills, what was won meanwhile, who knocks, what rest does.
    HomesOut update(float dt, const HomesFeed& f);
    int   day() const { return m_day; }
    int   homeAt(const Vec3& feet) const;                   // which home one stands in, -1: none
    HomeReach reach(const HomesFeed& f) const;              // what the use key would do here
    // Strain is multiplied by this; health a second comes on top. Both are small.
    float strainScale() const { return 1.0f - .12f * m_fresh * (m_freshFor > 0 ? 1.0f : 0.0f); }
    float mending(const HomesFeed& f) const;
    float freshFor() const { return m_freshFor; }           // hours of it left

    // ---- the homes ---------------------------------------------------------
    const HomeState& state(HomeKind k) const { return m_home[(int)k]; }
    bool  lives(HomeKind k) const { return state(k).hold != HomeHold::None; }
    bool  powered(HomeKind k) const { return lives(k) && state(k).late < 1; }
    int   weekly(HomeKind k) const;                         // rent and bills, as things stand
    int   entry(HomeKind k) const { return 2 * homeTerms(k).rent; }          // the first week and the deposit
    int   price(HomeKind k) const;                          // to buy it now: a deposit counts
    int   resale(HomeKind k) const;
    float comfort(HomeKind k) const;                        // 0..100
    float comfortOf(HomeKind k, const std::vector<HomePlaced>& all) const;  // were it furnished like that
    HomesOut rent(HomeKind k, const HomesFeed& f);
    HomesOut buy(HomeKind k, const HomesFeed& f);
    HomesOut leave(HomeKind k, const HomesFeed& f);         // give notice, or sell it
    HomesOut pay(HomeKind k, const HomesFeed& f);
    void  setStanding(HomeKind k, bool on) { m_home[(int)k].standing = on; }

    // ---- the furniture -----------------------------------------------------
    const std::vector<HomeItem>& items() const { return m_items; }
    int   at(HomeKind k, int slot) const;                   // the item in a slot, -1: empty
    int   boxed() const;
    int   gifts(HomeKind k, HomeGift g) const;              // how many standing things do that
    bool  won(HomeAward a) const { return a != HomeAward::None && (m_awards >> (int)a & 1u); }
    HomeWhy fits(int thing, HomeKind k, int slot, const HomesFeed& f) const;      // room, purse not asked
    HomesOut buyThing(int thing, int look, HomeKind k, int slot, const HomesFeed& f);
    // What stood there, and what cannot stand beside it, goes into boxes.
    HomesOut place(int item, HomeKind k, int slot, const HomesFeed& f);
    HomesOut box(int item);
    HomesOut paint(int item, int look, const HomesFeed& f);
    HomesOut sell(int item);
    int   worth(int item) const;
    int   paintCost(int thing) const;
    // Everything that stands anywhere, for HomeFurniture and for whoever walks.
    void  standing(std::vector<HomePlaced>& out) const;
    // The same with one piece tried in a place, as the furnishing page shows it.
    void  tried(const HomePlaced& piece, int moving, std::vector<HomePlaced>& out) const;
    int   playing() const { return m_playing; }             // an item, -1: quiet
    int   playingAt() const;                                // its place in standing(), for HomeFurniture::playing
    HomesOut play(int item);

    // ---- living there --------------------------------------------------------
    HomeSleep sleepTill(HomeKind k, float hour, const HomesFeed& f) const;
    HomesOut  sleep(HomeKind k, float hour, const HomesFeed& f);
    HomeWhy   canCook(HomeKind k, int meal, const HomesFeed& f) const;
    HomesOut  cook(HomeKind k, int meal, const HomesFeed& f);
    unsigned  clothes() const { return m_clothes; }          // bits of the outfits in the wardrobe
    HomesOut  wear(int outfit, const HomesFeed& f);
    int       stashMost(HomeKind k) const;
    HomesOut  putBy(HomeKind k, int dollars, const HomesFeed& f);     // minus: take out
    const HomeCaller& caller() const { return m_caller; }
    HomesOut  answer(int which, const HomesFeed& f);         // 0 or 1
    void      knock(const HomesFeed& f, int who);            // for a test: that one comes now

    // ---- kept ------------------------------------------------------------------
    std::string save() const;
    // Any text at all: a line that makes no sense is left out, a number that cannot be
    // is made one that can. False (and nothing changed) if it is no text of ours.
    bool load(const std::string& text);

private:
    uint32_t dice() { m_luck = m_luck * 1664525u + 1013904223u; return m_luck >> 8; }
    float chance() { return (float)(dice() & 0xffffu) / 65536.0f; }
    HomesOut bill(HomeKind k, int cash);
    void  empty(HomeKind k);                                 // everything there into boxes
    void  drop(int item);
    void  schedule(float atLeast, float upTo);
    bool  mayVisit(int who, HomeKind k) const;

    HomeState m_home[kHomes];
    std::vector<HomeItem> m_items;
    int      m_day = 0;
    float    m_hour = -1.0f;                                 // -1: the clock was not seen yet
    unsigned m_awards = 0, m_clothes = 0;
    float    m_fresh = 0, m_freshFor = 0;                    // how well one slept, and for how long it does good
    float    m_full = 0;                                     // hours till one can eat again
    int      m_playing = -1;
    uint32_t m_luck = 0x3F1A77u;
    // The door.
    float    m_knock = 9.0f;                                 // hours at home till the next one comes
    float    m_wait = 0;                                     // seconds this one will still stand there
    int      m_who = -1, m_last = -1, m_about = -1;          // which caller, the one before, and the thing it is about
    HomeKind m_door = HomeKind::Walkup;
    HomeCaller m_caller;
    bool     m_owedPie = false, m_quiet = false;             // what earlier answers led to
};

} // namespace pm
