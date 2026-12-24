// =============================================================================
//  Story.h - the story of New York: who wants what of the player, and how it goes.
//
//  A mission is data: steps one after another, some only when an earlier choice
//  makes them true, each with something to do and something that is said when it is
//  done. The engine knows fourteen kinds of thing to do and nothing about the plot;
//  the plot is in StoryChapter*.cpp and StoryStreet.cpp and knows nothing of frames.
//
//      StoryWorld   names of places turned into spots in the live district: labels,
//                   counters, stations, quays, viewpoints, each tried for room to stand
//      StoryScript  the missions, the people, the papers
//      StoryBook    what is remembered, and its text for the save file
//      Story        the one object the game holds
//
//  Like the jobs (Jobs.h): told every frame what the player does, it answers with
//  what the player should see. It moves nobody, draws nothing. Screens are in
//  StoryScreen.h, people and things in the street in StoryProps.h.
//  Units: metres, seconds, whole dollars, hours of the day 0..24.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "Journal.h"
#include "Jobs.h"

namespace pm {

class WalkNet;
struct NyDetail;

// ---- who ------------------------------------------------------------------------
enum class StoryWho : int { You = 0, Peel, Tull, Abara, Nunn, Rosa, Lindqvist, Crake, Banks, GreyHat, Orme, Guest, Guest2, Count };
constexpr int kStoryCast = (int)StoryWho::Guest;          // those with a page in the notebook
struct StoryPerson {
    const char* name;             // as it stands over what they say
    const char* trade;
    const char* about;            // for the notebook, once met
    const char* later;            // added when `after` holds
    const char* after;
    int look;                     // StandIn::look; odd or even is which of the two bodies
};
const StoryPerson& storyPerson(StoryWho w);

// ---- what is said ---------------------------------------------------------------
// `need`: words that must all hold, with a space between; "!" before one that must
// not, "|" between two of which either will do.
// A word is a flag set by a choice or the key of a finished mission. "{now}" in a
// line is the time as somebody would say it who minds about it.
struct StoryLine { StoryWho who; const char* text; const char* need = nullptr; };
using StoryLines = std::vector<StoryLine>;
struct StoryOption {
    const char* label;
    const char* flag;             // remembered; null for an answer that is simply wrong
    StoryLines  reply;            // after a wrong one the question is put again
};

// ---- what is done ----------------------------------------------------------------
enum class StoryAct : int {
    Go = 0,                       // be there; `ride` says how one has to come
    Talk,                         // go up to somebody
    Follow,                       // behind somebody, unseen, to where they go
    Escape,                       // somebody is after the player
    Carry,                        // bring a thing there whole
    Find,                         // it is somewhere in a circle
    Photo,                        // take its picture
    Wait,                         // be there when the hour comes
    Reach,                        // be there before the time is up
    Protect,                      // stand by somebody while others come
    Chase,                        // catch somebody
    Choose,                       // answer
    Buy,                          // at any shop of a kind
    Listen,                       // near enough to hear, far enough not to be noticed
    Count
};
constexpr int kStoryActs = (int)StoryAct::Count;

// What the story puts into the city for the eye. See StoryProps.h.
enum class StoryThing : int { Person = 0, Car, Papers, Marks, Book, Cat, Barrel, Umbrella, Dog, Marker, Count };

struct StoryStep {
    StoryAct act = StoryAct::Go;
    const char* place = "";       // a key of StoryWorld
    std::string goal;             // what the panel says
    StoryWho who = StoryWho::You; // with or after whom
    StoryLines lines;             // said when it is done
    StoryLines onWay;             // said over it while it lasts; for Listen, what is heard
    std::vector<StoryOption> options;                    // asked after the lines
    const char* need = nullptr;
    bool  keep = false;           // a checkpoint: a failure further on comes back here
    bool  wheels = false;         // the player drives, or the one followed or chased does
    Travel ride = Travel::Foot;   // Train, Bus or Car: the way one has to come
    const char* from = nullptr;   // where a ride starts, or where somebody sets out
    float slack = 0.0f;           // the time given, as a multiple of an ordinary hand's
    float hour0 = 0.0f, hour1 = 24.0f;
    float size = 0.0f;            // Find: radius. Protect: seconds. Photo: most metres away
    int   purse = 0;              // money put into the player's hand as it begins, once
    int   shop = -1, item = -1;   // Buy: a ShopKind, and what of it (-1: anything)
    const char* thing = nullptr;  // what is carried, sought, bought
    StoryThing shape = StoryThing::Papers;               // Find: what it looks like
    const char* clue = nullptr;   // for the notebook, once done
    const char* paper = nullptr;  // a letter or a photograph shown, once done

    StoryStep& says(StoryLines l) { lines = std::move(l); return *this; }
    StoryStep& way(StoryLines l) { onWay = std::move(l); return *this; }
    StoryStep& asks(std::vector<StoryOption> o) { options = std::move(o); return *this; }
    StoryStep& when(const char* n) { need = n; return *this; }
    StoryStep& check() { keep = true; return *this; }
    StoryStep& drive() { wheels = true; return *this; }
    StoryStep& by(Travel t, const char* start) { ride = t; from = start; return *this; }
    StoryStep& start(const char* p) { from = p; return *this; }
    StoryStep& within(float times) { slack = times; return *this; }
    StoryStep& hours(float a, float b) { hour0 = a; hour1 = b; return *this; }
    StoryStep& wide(float v) { size = v; return *this; }
    StoryStep& pays(int d) { purse = d; return *this; }
    StoryStep& like(StoryThing t) { shape = t; return *this; }
    StoryStep& gives(const char* c) { clue = c; return *this; }
    StoryStep& shows(const char* p) { paper = p; return *this; }
};

struct StoryMission {
    const char* key;
    const char* title;
    int   chapter = 1;            // 0: met in the street, in any order
    StoryWho giver = StoryWho::Peel;
    const char* place = "";       // where the giver is
    const char* need = nullptr;
    float hour0 = 0.0f, hour1 = 24.0f;
    int   reward = 0;
    const char* guest = "", *guest2 = "";                 // names for StoryWho::Guest
    int   guestLook = 1;
    const char* brief = "";       // for the notebook while it is open
    StoryLines known;             // for the notebook when it is done; `who` is not used
    std::vector<StoryStep> steps;

    StoryStep& add(StoryAct a, const char* at, const char* goal, StoryWho who = StoryWho::You) {
        steps.emplace_back();
        StoryStep& s = steps.back();
        s.act = a; s.place = at; s.goal = goal; s.who = who;
        return s;
    }
    StoryStep& go(const char* at, const char* goal) { return add(StoryAct::Go, at, goal); }
    StoryStep& talk(StoryWho w, const char* at, const char* goal) { return add(StoryAct::Talk, at, goal, w); }
    StoryStep& find(const char* at, const char* what, const char* goal, float radius) { StoryStep& s = add(StoryAct::Find, at, goal); s.thing = what; s.size = radius; return s; }
    StoryStep& carry(const char* at, const char* what, const char* goal) { StoryStep& s = add(StoryAct::Carry, at, goal); s.thing = what; return s; }
    StoryStep& buy(int kind, int which, const char* at, const char* what, const char* goal) {
        StoryStep& s = add(StoryAct::Buy, at, goal);
        s.shop = kind; s.item = which < 0 ? -1 : kind * 100 + which; s.thing = what;
        return s;
    }
};

struct StoryClue { const char* key; const char* title; const char* text; };
// What a paper looks like when it is held up to the eye.
enum class StoryPaperKind : int { Letter = 0, Front, Photograph, Ledger };
enum class StoryPicture : int { None = 0, Clock, Bridge, Platform, Tower, Ferry };
struct StoryPaper {
    const char* key;
    StoryPaperKind kind;
    const char* title;            // a headline, a caption, or who it is to
    const char* text;             // lines are broken at '\n' and where they have to be
    const char* foot;             // who signed it, or what is on the back
    StoryPicture picture = StoryPicture::None;
    float number = 0.0f;          // the hour a clock in it shows
};
struct StoryChapter { const char* title; const char* line; };       // for the card

class StoryScript {
public:
    static const StoryScript& get();                      // all there is, made once
    std::vector<StoryMission> missions;                   // chapters in order, then the street
    int  find(const std::string& key) const;              // -1: no such mission
    static const std::vector<StoryClue>&  clues();
    static const std::vector<StoryPaper>& papers();
    static const StoryClue*  clue(const std::string& key);
    static const StoryPaper* paper(const std::string& key);
    static const StoryChapter& chapter(int n);            // 1..kChapters
    static constexpr int kChapters = 4;
};
// Each adds its own; the order they are called in is the order of the story.
void storyChapter1(std::vector<StoryMission>& all);
void storyChapter2(std::vector<StoryMission>& all);
void storyChapter3(std::vector<StoryMission>& all);
void storyChapter4(std::vector<StoryMission>& all);
void storyStreet(std::vector<StoryMission>& all);
void storyStreetNight(std::vector<StoryMission>& all);

// ---- where -----------------------------------------------------------------------
struct StoryPlace {
    std::string key, name;        // "at the clock in Harlan Terminal"
    Vec3  stand;                  // where the player goes, feet
    Vec3  person;                 // where somebody waits for him
    float yaw = 0.0f;             // the way that person looks
    Vec3  at;                     // where a car pulls up for it
    float atYaw = 0.0f;
    Vec3  look;                   // what there is to see or photograph
    float spare = 2.0f;           // how much of the way to `look` may be inside it
    bool  ok = false;
    bool  second = false;         // the first choice is not in the district: this is the next best
    bool  road = false;           // reached at the wheel only
    bool  street = true;          // at the level of the street
    bool  indoors = false;
};

class StoryWorld {
public:
    // After JobWorld::build. All of them are kept, not copied.
    void build(const JobWorld& jobs, const WalkNet& walk, const NewYork& city, const NyDetail& parts);
    bool ready() const { return m_jobs != nullptr; }
    const StoryPlace& place(const char* key) const;
    const std::vector<StoryPlace>& places() const { return m_places; }
    // The counter nearest to `from` in a shop of a kind; `other` when there is none.
    StoryPlace shopNear(int kind, const Vec3& from, const StoryPlace& other) const;
    const JobWorld& jobs() const { return *m_jobs; }
    const WalkNet&  walks() const { return *m_walk; }
    // What an ordinary hand needs to get to it from here, seconds.
    float ordinary(const Vec3& from, const StoryPlace& to, bool driving) const;
    // Down the pavements, crossings included, a point every few metres.
    std::vector<Vec3> path(const Vec3& from, const Vec3& to) const;
    // The floor under a body, when there is one within a step of it, and room over it.
    bool stands(const Vec3& p, float r, float& floor) const;

private:
    struct Rule;
    static const std::vector<Rule>& rules();
    bool resolve(const Rule& r, StoryPlace& out) const;
    void putPerson(StoryPlace& p) const;
    const JobWorld* m_jobs = nullptr;
    const WalkNet*  m_walk = nullptr;
    const NewYork*  m_city = nullptr;
    const NyDetail* m_parts = nullptr;
    std::vector<StoryPlace> m_places;
};

// ---- the frame ---------------------------------------------------------------------
struct StoryFeed {
    float  dt = 1.0f / 60.0f;
    Vec3   pos;                   // the feet; at the wheel the car, on the road
    float  speed = 0.0f;          // m/s
    float  look = 0.0f, pitch = 0.0f;                     // the camera
    Travel travel = Travel::Foot;
    float  health = 100.0f;
    bool   arrested = false;
    bool   away = false;          // a menu, a map, a job in hand: the story holds its breath
    int    crashes = 0;           // as in JobFeed
    float  crashHard = 0.0f;
    float  hour = 12.0f, clockRate = 0.0f;                // hours a second; 0 when the clock stands
    int    money = 0;
    int    bought = -1;           // ShopResult::id of what was paid for in this frame
    bool   use = false;           // the key that does things, went down
    bool   next = false;          // go on with the talk
    bool   skip = false;          // to the end of the talk
    bool   giveUp = false;        // put the mission aside
    int    choice = -1;           // 0..2
    float  reading = 1.0f;        // how fast lines go by; 0: they wait for the key
};

enum class StoryPhase : int { Idle = 0, Doing, Saying, Asking, Failed };
enum class StoryFail : int {
    None = 0, TimeUp, Seen, LostSight, Caught, Broken, GotAway, NoFilm, Noticed, LostHeart, LeftAlone, Died, Arrested, Count
};
const char* storyFailText(StoryFail f);
std::string storyClock(float hour);          // "four minutes to nine"

struct StoryProp { StoryThing thing; Vec3 pos; float yaw = 0.0f; int id = 0; };          // id: a look, or a paint; a marker's chapter

struct StoryState {
    StoryPhase phase = StoryPhase::Idle;
    StoryFail  why = StoryFail::None;
    int   mission = -1, step = 0, steps = 0;              // of StoryScript::missions; steps that count
    int   chapter = 1;
    std::string title, objective, detail, note;           // note: just happened; empty most frames
    std::string prompt;           // what the use key would do now
    bool  hasTarget = false, targetDriving = false;
    Vec3  target;
    float targetRadius = 0.0f;
    float timeLeft = -1.0f, timeFull = 0.0f;
    float hold = 0.0f;
    float bar = -1.0f;            // 0..1 of whatever `barOf` says
    const char* barOf = "";
    bool  barBad = false;         // full is bad
    // What is being said: by whom, how much of it is out, and over the play or not.
    StoryWho    who = StoryWho::You;
    std::string speaker, line;
    int   shown = 0;              // letters of the line
    bool  over = false;           // said over the play: nothing to press
    std::vector<std::string> options;
    std::vector<StoryProp> props;
    bool running() const { return phase != StoryPhase::Idle; }
    bool talking() const { return !line.empty() && !over; }
};

// ---- one step ----------------------------------------------------------------------
// What a step gets to work with. It writes into the state what the player should see
// and says when it is over.
class StoryDo {
public:
    static std::unique_ptr<StoryDo> make(const StoryStep& s);
    virtual ~StoryDo() = default;
    void start(const StoryWorld& w, const StoryStep& s, const StoryMission& m, uint32_t seed, const StoryFeed& f);
    void frame(const StoryFeed& f, StoryState& out);
    bool done() const { return m_done; }
    StoryFail failed() const { return m_why; }
    // For Listen: which of the lines on the way has been heard so far; -1 leaves the
    // talk on the way to the clock.
    virtual int heard() const { return -1; }

protected:
    virtual void begin(const StoryFeed&) {}
    virtual void step(const StoryFeed& f, StoryState& m) = 0;
    void done_() { m_done = true; }
    void fail(StoryFail why) { if (m_why == StoryFail::None) m_why = why; }
    void aim(StoryState& m, const StoryPlace& p, bool driving) const;
    bool stands(const StoryFeed& f, const Vec3& p, float reach) const;
    bool pulledUp(const StoryFeed& f, const StoryPlace& p) const;
    bool hold(const StoryFeed& f, StoryState& m, bool on, float need);
    void clock(float seconds) { m_left = m_full = seconds; }
    // How far off the middle of the view, in radians.
    static float offView(const StoryFeed& f, const Vec3& at);

    const StoryWorld* m_world = nullptr;
    const StoryStep*  m_step = nullptr;
    const StoryMission* m_mission = nullptr;
    const StoryPlace* m_place = nullptr;
    JobRand m_rng{ 1 };
    float m_time = 0.0f, m_left = -1.0f, m_full = 0.0f;
private:
    float m_held = 0.0f;
    bool  m_done = false;
    StoryFail m_why = StoryFail::None;
};
std::unique_ptr<StoryDo> makeStoryErrand(const StoryStep& s);     // StoryErrands.cpp: go, talk, reach, wait, carry, find, photo, buy, choose
std::unique_ptr<StoryDo> makeStoryShadow(const StoryStep& s);     // StoryShadow.cpp: follow, escape, chase, protect, listen
int storyLook(StoryWho w, const StoryMission& m);

// ---- what is remembered --------------------------------------------------------------
// Only what cannot be worked out again: the missions done, the answers given, and how
// far the one in hand has got. People met, clues and papers follow from those, so no
// save can hold a clue that nobody could have found.
class StoryBook {
public:
    static constexpr int kVersion = 1;
    std::vector<std::string> done, flags, paid;           // paid: money handed over in advance
    std::string mission;          // in hand, or empty
    int  step = 0;                // its checkpoint
    int  earned = 0;

    bool has(const std::string& word) const;
    bool holds(const char* need) const;
    bool finished(const std::string& mission_) const;

    // Follows from the above.
    std::vector<std::string> clues, papers;
    bool met[kStoryCast] = {};
    void derive();
    // Whatever was read, make of it something the story could have come to.
    void mend();

    std::string save() const;
    // Text that is not a story, or is from a newer game, changes nothing.
    bool load(const std::string& text, std::string& error);
};

// ---- the one the game holds ------------------------------------------------------------
class Story {
public:
    StoryWorld world;

    void build(const JobWorld& jobs, const WalkNet& walk, const NewYork& city, const NyDetail& parts);
    void update(const StoryFeed& f);

    const StoryState& state() const { return m; }
    const StoryBook&  book() const { return m_book; }
    const StoryMission* mission() const { return m_mission; }
    // Missions that could be begun, the hour aside; those met in the street are not in it.
    std::vector<int> open() const;
    int  tracked() const { return m_tracked; }            // the one the marker leads to, or -1
    void track(int mission) { m_tracked = mission; }
    bool over() const;                                    // the last chapter is closed

    bool begin(int mission);      // as if its giver had been spoken to
    void retry();                 // from the checkpoint, after a failure
    void putAside();              // back to before it was begun

    int  takeMoney() { const int d = m_due; m_due = 0; return d; }
    bool takeEnded() { const bool e = m_ended; m_ended = false; return e; }      // a mission was finished
    const std::string& endedTitle() const { return m_endedTitle; }
    int  endedPay() const { return m_endedPay; }
    int  takeCard() { const int c = m_card; m_card = 0; return c; }              // a chapter begins: 1..4; 5 the end
    std::string takePaper() { std::string p; p.swap(m_paper); return p; }        // to hold up to the eye
    // The hour the player has asked to wait for; the game sets its clock to it. -1: none.
    float takeHour() { const float h = m_hourAsked; m_hourAsked = -1.0f; return h; }

    std::string save() const { return (m_mission ? m_kept : m_book).save(); }
    bool load(const std::string& text, std::string& error);

private:
    void idle(const StoryFeed& f);
    void enter(int step, const StoryFeed& f);
    void doing(const StoryFeed& f);
    void saying(const StoryFeed& f);
    void asking(const StoryFeed& f);
    void onTheWay(const StoryFeed& f);
    void say(StoryLines lines, bool ask);
    void stepDone(const StoryFeed& f);
    void finish();
    void failNow(StoryFail why);
    std::string named(StoryWho w) const;
    std::string worded(const StoryLine& l) const;         // with the time put in
    int  nextStep(int from) const;

    StoryState m;
    StoryBook  m_book, m_kept, m_before;                  // now, at the checkpoint, before the mission
    const StoryMission* m_mission = nullptr;
    int   m_index = -1, m_at = 0, m_keptAt = 0, m_tracked = -1;
    std::unique_ptr<StoryDo> m_do;
    StoryLines m_lines;                                   // being said
    size_t m_line = 0;
    float  m_spoken = 0.0f;                               // seconds into the line
    float  m_said = 12.0f;                                // the hour it was begun
    bool   m_askAfter = false;
    size_t m_wayLine = 0;
    float  m_wayTime = 0.0f, m_wayGap = 0.0f;
    Vec3   m_spot;                                        // where the talk is
    bool   m_spotBound = false;
    StoryFeed m_feed;
    int    m_due = 0, m_card = 0, m_endedPay = 0;
    bool   m_ended = false;
    float  m_hourAsked = -1.0f, m_giveUpSure = 0.0f;
    std::string m_endedTitle, m_paper;
};

} // namespace pm
