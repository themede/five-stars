// =============================================================================
//  Tales.h - the side stories of New York: twelve people one comes to know.
//
//  Each tale is somebody's: four to seven missions with an arc, answers that count,
//  two endings or more, and something left in the city afterwards. The words are in
//  Tales<Name>.cpp as plain script (TalesScript.cpp says how it reads); nothing there
//  knows of frames, and nothing here knows of the plot.
//
//      TaleScript   the tales, their people, letters, notes, messages and traces
//      TaleWorld    the story's places and some sixty more, tried for room to stand
//      TaleBook     what is remembered, and its text for the save file
//      Tales        the one object the game holds
//
//  Going, meeting, following and so on are Story's own steps (StoryDo); what is new
//  here is ringing up, going round, calming a quarrel, small work for the hands, a
//  game at a table, watching, hiding, crossing by ferry and driving somebody.
//  It moves nobody and draws nothing. Screens: TalesScreen.h. Things: TalesProps.h.
//  Units: metres, seconds, whole dollars, hours 0..24.
// =============================================================================
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Story.h"
#include "TalesHands.h"

namespace pm {

float taleReading(const std::string& s);                  // seconds a line needs, read without hurry

// ---- the words ---------------------------------------------------------------------
enum class TaleAct : int {
    Go = 0, Talk, Follow, Escape, Carry, Find, Photo, Wait, Reach, Protect, Chase, Choose, Buy, Listen,       // as StoryAct
    Call,                         // the handset rings, wherever one is
    Round,                        // several stops, in any order
    Calm,                         // two people shouting: words, one round after another
    Hand,                         // small work: see TalesHands.h
    Play,                         // a game that is there already: chess in the park, darts, hoops
    Watch,                        // stay, and look at whatever moves before it is too late
    Hide,                         // somebody goes round looking
    Sail,                         // over the river on the ferry
    Cab,                          // drive somebody, gently
    Count
};
constexpr int kTaleActs = (int)TaleAct::Count;
enum class TaleGame : int { Chess = 0, Draughts, Darts, Pool, Hoops, Fishing, Count };
constexpr int kTaleGames = (int)TaleGame::Count;

// Things of the tales one can see. The first group are carried or found; the second stay.
enum class TaleThing : int {
    None = 0, Case, Horn, Sheet, Letter, Parcel, Bundle, Crate, Tin, Lamp, Tile, Pot, Basket, Sack, Seeds, Hive, Jar, Pizza, Box, Bicycle, Bell, Hat, Dress, Notebook, Key, Radio,
    Plaque, Poster, Board, Planter, Table, Stand, Chairs, Flowers, Marker, Count
};
constexpr int kTaleThings = (int)TaleThing::Count;

struct TaleLine { int who = 0; std::string text, need; };
using TaleLines = std::vector<TaleLine>;
struct TaleOption { std::string label, flag; TaleLines reply; int worth = 0; };        // worth: in a quarrel, 1 calms, 0 does little, -1 makes it worse
struct TaleStop {
    std::string place, prompt, hint;
    int who = -1;                 // somebody is there, or a thing
    TaleThing thing = TaleThing::None;
    TaleLines lines;
};
struct TaleRound { int who = 0; std::string text; std::vector<TaleOption> options; };

struct TaleStep {
    TaleAct act = TaleAct::Go;
    std::string place, goal, from, need, thing, paper, page;
    int   who = 0, with = 0;      // with whom; the second one of two
    TaleThing shape = TaleThing::Letter;
    TaleLines lines, onWay;
    std::vector<TaleOption> options;
    std::vector<TaleStop>  stops;
    std::vector<TaleRound> rounds;
    bool  wheels = false, blind = false, win = false;     // blind: the stops are told by riddles
    Travel ride = Travel::Foot;
    float slack = 0.0f, hour0 = 0.0f, hour1 = 24.0f, size = 0.0f;
    int   purse = 0, shop = -1, item = -1, times = 1;
    TaleHandKind hand = TaleHandKind::Echo;
    std::string code;
    TaleGame game = TaleGame::Chess;
};
struct TaleMission {
    std::string key, title, place, need, brief;
    int   giver = 1, reward = 0;
    float hour0 = 0.0f, hour1 = 24.0f;
    TaleLines known;
    std::vector<TaleStep> steps;
};
struct TalePerson { std::string id, name, trade, about; TaleLines later; int look = 1; Vec3 colour; std::string act; };       // act: how they stand, a FolkAct's name; later: what became of them
enum class TalePaperKind : int { Letter = 0, News, Poster, Ledger, Score, Photo, Count };
enum class TalePicture : int { None = 0, Horn, House, Chess, Tunnel, Pot, Cab, Garden, Night, Oven, Boat, Stage, Press, Count };
struct TalePaper { std::string key, title, text, foot; TalePaperKind kind = TalePaperKind::Letter; TalePicture picture = TalePicture::None; };
struct TalePage { std::string key, title, text; };
struct TaleMessage { std::string key, need, text; int who = 1; };
// What is left behind: somebody who is there now, or a thing to read.
struct TaleTrace { std::string need, place; int who = -1; TaleThing thing = TaleThing::None; float hour0 = 0.0f, hour1 = 24.0f; TaleLines says; };
struct TaleEnding { std::string need, title, text; };
struct Tale {
    std::string key, title, blurb;
    TalePicture picture = TalePicture::None;
    std::vector<TalePerson>  people;                      // 0 is the player
    std::vector<TaleMission> missions;
    std::vector<TalePaper>   papers;
    std::vector<TalePage>    pages;
    std::vector<TaleMessage> messages;
    std::vector<TaleTrace>   traces;
    std::vector<TaleEnding>  endings;
    const TalePaper* paper(const std::string& key_) const;
    const TalePage*  page(const std::string& key_) const;
};

class TaleScript {
public:
    static const TaleScript& get();
    std::vector<Tale> tales;
    std::vector<std::string> errors;                      // where the script does not read: for the test
    // "horn.pawned" to a tale and a mission; false: no such thing.
    bool find(const std::string& key, int& tale, int& mission) const;
    void read(const char* const* pieces, int count);      // one tale, in as many pieces as the compiler wants
    void more(const char* const* pieces, int count);      // small talk for tales that are there: `@on key` says which
};
// One file each. They return the pieces, and in `n` how many.
#define PM_TALES(X) X(Horn) X(Crier) X(House) X(Chess) X(Tunnel) X(Cook) X(Cab) X(Roof) X(Sleep) X(Ovens) X(Ferry) X(Stage)
#define PM_TALE_DECLARE(name) const char* const* tale##name(int& n);
PM_TALES(PM_TALE_DECLARE)
const char* const* taleTalkA(int& n);
const char* const* taleTalkB(int& n);
const char* const* taleTalkC(int& n);
const char* const* taleTalkD(int& n);
#undef PM_TALE_DECLARE

// ---- where ----------------------------------------------------------------------------
class TaleWorld {
public:
    // After StoryWorld::build, whose places are taken over.
    void build(const StoryWorld& story, const NewYork& city, const NyDetail& parts);
    bool ready() const { return m_all.ready(); }
    const StoryWorld& all() const { return m_all; }
    const StoryPlace& place(const std::string& key) const { return m_all.place(key.c_str()); }
    bool knows(const std::string& key) const;
    // Beside whoever waits there, for a second one or for a thing: `n` counts them.
    bool stands(const Vec3& p, float r, float& floor) const;   // as StoryWorld has it, and over the river as well
    Vec3 beside(const std::string& key, int n) const;
    int  own() const { return m_own; }                    // how many are the tales' own; they come last
private:
    struct Rule;
    static const std::vector<Rule>& rules();
    StoryWorld m_all;
    const NewYork* m_city = nullptr;
    int m_own = 0;
};

// ---- the frame ---------------------------------------------------------------------------
struct TaleFeed : StoryFeed {
    bool ferry = false;                                   // aboard one: CityRide::Kind::Ferry
    int  played[kTaleGames] = {}, won[kTaleGames] = {};   // since ever, as the games' records count; see TalesFeed.h
};
struct TaleProp { TaleThing thing = TaleThing::None; int who = -1; Vec3 pos; float yaw = 0.0f; bool car = false; int look = 0; std::string act; };

struct TaleState {
    StoryState s;                                         // the panel, as the story's; its `props` stay empty
    int   tale = -1, mission = -1;
    int   who = 0;                                        // speaking, of the tale's people
    Vec3  colour = Vec3(1, 1, 1);
    std::vector<TaleProp> props;
    TaleHandView hand;
    float temper = -1.0f;                                 // of a quarrel, 0..1
    std::string ringing;                                  // who is on the line
    std::string whyText;                                  // of a failure
};

// What a step of the tales' own works with; it writes into the state like a StoryDo.
class TaleDo {
public:
    static std::unique_ptr<TaleDo> make(const TaleStep& s);
    virtual ~TaleDo() = default;
    void start(const TaleWorld& w, const Tale& t, const TaleStep& s, uint32_t seed, const TaleFeed& f);
    void frame(const TaleFeed& f, TaleState& out);
    bool done() const { return m_done; }
    const std::string& failed() const { return m_why; }
    int  heard() const { return m_heard; }                // the line on the way to be shown now; -1: they go by the clock; -2: not yet
    int  takeStop() { const int s = m_stop; m_stop = -1; return s; }       // a stop was just reached: its lines are due
    uint32_t stopsLeft() const { return m_left; }
protected:
    virtual void begin(const TaleFeed&) {}
    virtual void step(const TaleFeed& f, TaleState& m) = 0;
    void fail(const char* why) { if (m_why.empty()) m_why = why; }
    void aim(TaleState& m, const StoryPlace& p, bool driving) const;
    bool stands(const TaleFeed& f, const Vec3& p, float reach) const;
    void person(TaleState& m, int who, const Vec3& pos, float yaw) const;
    const TaleWorld* m_world = nullptr;
    const Tale*      m_tale = nullptr;
    const TaleStep*  m_step = nullptr;
    const StoryPlace* m_place = nullptr;
    JobRand  m_rng{ 1 };
    float    m_time = 0.0f, m_clock = -1.0f, m_full = 0.0f;
    bool     m_done = false;
    int      m_heard = -1, m_stop = -1;
    uint32_t m_left = 0;
    std::string m_why;
};

// ---- what is remembered ---------------------------------------------------------------------
// Words are kept with their tale before them: "horn.pawned", "horn.kept".
class TaleBook {
public:
    static constexpr int kVersion = 1;
    std::vector<std::string> done, flags, paid, messages;
    std::string mission;                                  // in hand, or empty
    int  step = 0, earned = 0;

    bool has(const std::string& word) const;
    // Of a tale: its own words first, then those of others with their tale before them. "," and; "/" or; "!" not.
    bool holds(const std::string& tale, const std::string& need) const;
    bool finished(const Tale& t, int mission_) const { return has(t.key + "." + t.missions[(size_t)mission_].key); }
    bool over(const Tale& t) const;
    int  ending(const Tale& t) const;                     // -1: not yet
    bool met(const Tale& t, int who) const;
    void seen(const Tale& t, std::vector<const TalePage*>& pages, std::vector<const TalePaper*>& papers) const;
    void mend();
    std::string save() const;
    bool load(const std::string& text, std::string& error);       // text of something else changes nothing
};

struct TaleCard { std::string title, line; bool end = false; };

class Tales {
public:
    TaleWorld world;

    void build(const StoryWorld& story, const NewYork& city, const NyDetail& parts);
    void update(const TaleFeed& f);

    const TaleState& state() const { return m; }
    const TaleBook&  book() const { return m_book; }
    const Tale*        tale() const { return m_tale; }
    const TaleMission* mission() const { return m_mission; }
    // One for each tale that is not over: its next mission, or -1.
    int  next(int tale) const;
    int  tracked() const { return m_tracked; }            // the tale the marker leads to, or -1
    void track(int tale) { m_tracked = tale == m_tracked ? -1 : tale; }
    bool busy() const { return m_mission != nullptr; }

    bool begin(int tale, int mission);
    bool begin(int number);                               // the n-th of all, from 1, with what leads up to it: for -tale n
    void retry();
    void putAside();

    int   takeMoney() { const int d = m_due; m_due = 0; return d; }
    float takeHour() { const float h = m_hourAsked; m_hourAsked = -1.0f; return h; }
    bool  takeEnded(std::string& title, int& pay) { if (!m_ended) return false; m_ended = false; title = m_endedTitle; pay = m_endedPay; return true; }
    bool  takeCard(TaleCard& c) { if (m_card.title.empty()) return false; c = m_card; m_card = TaleCard(); return true; }
    const TalePaper*   takePaper() { const TalePaper* p = m_paper; m_paper = nullptr; return p; }
    // The newest message that has not been shown; null when there is none.
    const TaleMessage* takeMessage(const Tale** from);

    std::string save() const { return m_book.save(); }
    bool load(const std::string& text, std::string& error);

private:
    void idle(const TaleFeed& f);
    void traces(const TaleFeed& f);
    void enter(int step, const TaleFeed& f);
    void doing(const TaleFeed& f);
    void saying(const TaleFeed& f);
    void asking(const TaleFeed& f);
    void onTheWay(const TaleFeed& f);
    void say(const TaleLines& lines, bool ask, bool resume);
    void after(const TaleFeed& f);
    void quarrel(const TaleFeed& f);
    void stepDone(const TaleFeed& f);
    void finish();
    void failNow(const std::string& why);
    void mail();
    int  nextStep(int from) const;
    void shim(const TaleStep& s);                         // m_like and m_as: the same for Story's own steps
    void people(const std::vector<StoryProp>& from);
    void put(const Tale& t, int who, const StoryPlace& p, const Vec3* at = nullptr);

    TaleState m;
    TaleBook  m_book, m_before;
    const Tale*        m_tale = nullptr;
    const TaleMission* m_mission = nullptr;
    int   m_t = -1, m_i = -1, m_at = 0, m_tracked = -1;
    std::unique_ptr<StoryDo> m_do;
    std::unique_ptr<TaleDo>  m_own;
    StoryStep    m_like;
    StoryMission m_as;
    TaleLines m_lines;
    size_t m_line = 0, m_wayLine = 0;
    float  m_spoken = 0.0f, m_wayTime = 0.0f, m_wayGap = 0.0f, m_giveUpSure = 0.0f;
    bool   m_askAfter = false, m_resume = false, m_bound = false;
    Vec3   m_spot;
    int    m_round = -1;
    float  m_temper = 0.0f;
    std::vector<int> m_order;                             // the answers of a quarrel are not always in the same place
    TaleFeed m_feed;
    int    m_due = 0, m_endedPay = 0;
    bool   m_ended = false;
    float  m_hourAsked = -1.0f;
    std::string m_endedTitle;
    TaleCard m_card;
    const TalePaper* m_paper = nullptr;
    size_t m_told = 0;                                    // messages shown
    float m_mailIn = 0.0f;
    std::vector<Vec3> m_traceAt;                          // where each of them is, worked out once
    Vec3   m_second;                                      // where the other one of two stands
    int    m_reading = -1; size_t m_readLine = 0; float m_readTime = 0.0f;      // a trace that speaks
};

} // namespace pm
