// =============================================================================
//  Jobs.h - work to be had in the city.
//
//  Thirteen kinds of work, each a class behind one interface. A job is told every
//  frame what the player is doing (JobFeed) and answers with what the player
//  should see (JobState): a line of text, a place to go, a clock, who is aboard,
//  what has been earned, and in the end how it went. It never moves the player,
//  draws nothing and knows nothing of the renderer.
//
//      JobWorld    where in the city work can take you: kerbs, doors, quays and
//                  viewpoints, all taken from the roads and the blocks, all of
//                  them out of doors, and how long the way between them takes
//      JobOffer    one piece of work, written out in full before it is taken
//      Job         that work being done
//      JobCareer   what is remembered, and its text for the save file
//      JobCenter   the one object the game holds: the offers of the day, the job
//                  in hand, the career, the money that is due
//
//  Every balance number is in JobsTune.h. The screens are in JobBoard.h.
//  Units: metres, seconds, whole dollars, hours of the day 0..24.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "../core/Math.h"
#include "JobsTune.h"
#include "RouteDriver.h"

namespace pm {

class RoadNet;
class CityMap;
class CityFleet;
class NewYork;
struct NyPlace;

enum class JobKind : int {
    Cab = 0, Courier, Parcels, Bus, Papers, Tow, Guide, Photo, Race, TimeTrial, Harbour, Finds, Cards, Count
};
constexpr int kJobKinds = (int)JobKind::Count;
const char* jobName(JobKind k);
const char* jobAbout(JobKind k);          // one sentence

// Passenger: carried by somebody else, in a cab, a bus or a train.
enum class JobVehicle : int { Foot = 0, Bicycle, Car, Van, Bus, Passenger };
inline bool atWheel(JobVehicle v) { return v == JobVehicle::Car || v == JobVehicle::Van || v == JobVehicle::Bus; }

enum class JobPhase : int { Idle = 0, Running, Done, Failed };
enum class JobFail : int {
    None = 0, TimeUp, Abandoned, Died, Arrested, WalkedOut, Damaged, WrongVehicle, LeftRoute, MissedStops,
    Beaten, Dropped, LightGone, NoPapers, LostGroup, NoFilm, LostStake, Count
};
const char* jobFailText(JobFail f);

// What the game knows about the player this frame.
struct JobFeed {
    float dt = 1.0f / 60.0f;
    Vec3  pos;                        // on foot the feet; at the wheel the car, on the road
    float speed = 0.0f;               // m/s
    float yaw = 0.0f;                 // the way the body or the car faces
    float look = 0.0f, pitch = 0.0f;  // the way the camera looks; pitch up is positive
    JobVehicle vehicle = JobVehicle::Foot;
    float health = 100.0f;
    bool  arrested = false;
    int   crashes = 0;                // collisions worth the name, this frame
    float crashHard = 0.0f;           // m/s lost in the hardest of them; on foot, a fall
    float hour = 12.0f;
    float clockRate = 0.0f;           // hours of the day a second; 0 when the clock stands
    float rain = 0.0f;                // 0..1, snow too
    int   money = 0;
    bool  use = false;                // the key that does things, went down
    bool  next = false;               // the next drop, or leave the table
    int   choice = -1;                // a number key: 0 is the first answer
};

// A place work takes you to. `at` is where a vehicle pulls up, in the kerb lane;
// `walk` is on the pavement beside it. On the river walk the two are one.
struct JobSpot {
    Vec3  at, walk;
    float yaw = 0.0f;                 // the way the lane runs
    Vec3  look;                       // a door to aim at, or a sight to see
    std::string name;
    float due = 0.0f;                 // seconds an ordinary hand takes to get here from the
                                      // stop before; on a bus, the timetable from the start
    float metres = 0.0f;              // the same leg
    int   tag = 0;                    // what is special about it, for the job itself
    std::string extra;                // a second place on the way there, or nothing
};

struct JobOffer {
    JobKind kind = JobKind::Cab;
    int   level = 1, variant = 0, slot = 0;
    uint32_t seed = 0;
    std::string title, brief;
    std::vector<JobSpot> stops;       // 0 is where the work begins
    float metres = 0.0f, expect = 0.0f;          // for an ordinary hand
    float limit = 0.0f;               // seconds given, 0: as long as it takes
    float hour0 = 0.0f, hour1 = 24.0f;           // when it can be started; may run over midnight
    int   pay = 0, payMost = 0, stake = 0;
    int   route = -1;                 // the same road has the same number, for records
    float best = 0.0f;                // the record on it, 0: none
    bool  taken = false;              // done today
    bool  anyHour() const { return hour1 - hour0 >= 24.0f; }
};
bool jobHourIn(float hour, float from, float to);        // `to` below `from` runs over midnight
const char* jobRouteName(int route);      // 0..7 the races, 100..103 the trials; empty for no such road

struct JobLine { std::string text; int amount = 0; bool kept = false; };   // kept: already in the hand

// Something the job would like seen in the street. The game may draw it or not.
enum class JobThing : int { Person = 0, Parcel, Paper, Crate, DeadCar, TowedCar, Gate, Rival, Ghost, Tile, Table };
struct JobProp { JobThing thing = JobThing::Person; Vec3 pos; float yaw = 0.0f; int id = 0; };

struct JobTable {                     // the card or dice table, while one is played
    bool  live = false, dice = false;
    int   card[8] = {}, cards = 0;    // high-low: what has been turned, newest last
    int   die[2] = {};
    int   stake = 0;
    float pot = 0.0f;
    float chance[3] = {}, pays[3] = {};          // for each answer
    bool  mayStop = false;
    int   round = 0;
};

struct JobState {
    JobKind  kind = JobKind::Cab;
    JobPhase phase = JobPhase::Idle;
    JobFail  why = JobFail::None;
    std::string objective, detail;    // what to do; more about it
    std::string note;                 // something just happened; empty most frames
    bool  hasTarget = false, targetDriving = false;
    Vec3  target;
    float targetRadius = 0.0f;        // more than a few metres: search inside the circle
    float timeLeft = -1.0f, timeFull = 0.0f;     // -1: no clock is running
    float progress = 0.0f;            // of the whole
    float hold = 0.0f;                // of what takes a moment: boarding, hooking up
    int   step = 0, steps = 0;        // 3 of 8
    int   aboard = 0;
    float mood = -1.0f;               // of whoever or whatever is carried, 0..1
    int   place = 0, field = 0;       // in a race
    int   earned = 0;                 // so far
    int   money = 0;                  // when it is over: what to pay the player, may be negative
    int   reputation = 0;
    float quality = 0.0f;             // 0..1, how well
    float seconds = 0.0f, metres = 0.0f;         // spent and covered
    float record = 0.0f;              // seconds over the route, when it is one
    std::vector<JobLine> lines;       // the reckoning
    std::vector<JobProp> props;
    JobTable table;
    std::string question, answer[3];  // the tour is asked something
    bool running() const { return phase == JobPhase::Running; }
    bool over() const { return phase == JobPhase::Done || phase == JobPhase::Failed; }
};

// ---- where --------------------------------------------------------------------
class JobWorld {
public:
    // After every addSolids, addLabels and addUnder: work keeps out of whatever
    // stands on a pavement. `fleet` may be null, and then there are no bus jobs.
    void build(const RoadNet& net, const CityMap& map, const NewYork& city, const CityFleet* fleet);
    bool ready() const { return m_net != nullptr && !m_spots.empty(); }

    struct Trip { bool ok = false; float metres = 0.0f, seconds = 0.0f; std::vector<int> ways; float s0 = 0.0f, s1 = 0.0f; };
    Trip drive(const JobSpot& from, const JobSpot& to) const;
    Trip walk(const Vec3& from, const Vec3& to, float pace = jobtune::kFootPace) const;
    // The way round several places in the order that costs least, the first kept
    // where it is. Returns the order and what it costs.
    std::vector<int> bestOrder(const std::vector<JobSpot>& stops, float& seconds, float& metres) const;

    const std::vector<JobSpot>& spots() const { return m_spots; }     // on the streets
    const std::vector<JobSpot>& named() const { return m_named; }     // the kerb nearest a landmark
    const std::vector<JobSpot>& quays() const { return m_quays; }     // on the river walk
    const std::vector<JobSpot>& finds() const { return m_finds; }     // jobtune::kFindCount of them
    struct Home { Vec3 door, walk; std::string name; int row = 0; };  // row: one side of one street
    const std::vector<Home>& homes() const { return m_homes; }
    int homeRows() const { return m_rows; }
    struct Sight { std::string name; Vec3 at; std::vector<JobSpot> views; };
    const std::vector<Sight>& sights() const { return m_sights; }
    struct Line { std::string name; std::vector<JobSpot> stops; std::vector<float> run; };   // run: seconds to the next
    const std::vector<Line>& lines() const { return m_lines; }

    // Where work of a kind is handed out; from the places in the city when it has
    // any (NyUse::Work), else from the street.
    void setOffices(const std::vector<NyPlace>& places);
    const JobSpot& office(JobKind k) const { return m_office[(int)k]; }

    const JobSpot& nearest(const Vec3& p) const;
    std::string whereabouts(const Vec3& p) const;
    // Nothing to walk into within r, and the pavement is there.
    bool clear(const Vec3& p, float r) const;
    // From an eye at `from`: nothing tall in the way until `spare` metres short of it.
    bool sees(const Vec3& from, const Vec3& at, float spare) const;
    const RoadNet& roads() const { return *m_net; }
    const CityMap& map() const { return *m_map; }

private:
    void gridSolids(const NewYork& city);
    void findSpots();
    void findNamed(const NewYork& city);
    void findHomes(const NewYork& city);
    void findQuays(const NewYork& city);
    void findSights(const NewYork& city);
    void hideFinds();
    void readLines(const CityFleet& fleet);

    struct Box { Vec3 c, h; };
    const std::vector<uint32_t>* cell(float x, float z) const;
    const RoadNet* m_net = nullptr;
    const CityMap* m_map = nullptr;
    const NewYork* m_city = nullptr;
    std::vector<Box> m_boxes;
    std::vector<std::vector<uint32_t>> m_grid;
    float m_gx = 0, m_gz = 0;
    int   m_gw = 0, m_gh = 0;
    std::vector<JobSpot> m_spots, m_named, m_quays, m_finds;
    std::vector<Home> m_homes;
    int m_rows = 0;
    std::vector<Sight> m_sights;
    std::vector<Line> m_lines;
    JobSpot m_office[kJobKinds];
};

// A line down the road and when somebody of a given skill is where on it.
struct JobPace {
    std::vector<Vec3>  p;
    std::vector<float> s, t;
    float length() const { return s.empty() ? 0.0f : s.back(); }
    float time() const { return t.empty() ? 0.0f : t.back(); }
    Vec3  atTime(float seconds, float* yaw = nullptr) const;
    Vec3  atDistance(float metres) const;
    float when(float metres) const;
    // The nearest point of the line not far from `from` metres along: how far
    // along it is, and in `off` how far away.
    float along(const Vec3& q, float from, float& off) const;
    static JobPace make(const std::vector<RoutePoint>& line, float hurry, float corner = 3.0f, float accel = 2.6f, float brake = 4.0f);
};
// Through every stop in turn, down the kerb lanes.
JobPace jobRoute(const JobWorld& w, const std::vector<JobSpot>& stops, float hurry, float corner = 3.0f);

// ---- what ---------------------------------------------------------------------
struct JobRand {                      // the same number gives the same day
    uint32_t s;
    explicit JobRand(uint32_t seed) : s(seed + 0x9E3779B9u) {       // neighbouring seeds far apart
        s = (s ^ (s >> 16)) * 0x85EBCA6Bu;
        s = (s ^ (s >> 13)) * 0xC2B2AE35u;
        s ^= s >> 16;
        if (!s) s = 1;
    }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float unit() { return (float)(next() >> 8) * (1.0f / 16777216.0f); }
    float in(float a, float b) { return a + (b - a) * unit(); }
    int   dice(int n) { return n <= 1 ? 0 : (int)(next() % (uint32_t)n); }
};

// Writes out one piece of work. `found` is a bit for each find already made.
// False when the city has nothing of that kind to offer.
bool makeJobOffer(const JobWorld& w, JobKind k, int level, uint32_t seed, uint64_t found, JobOffer& out);
int   jobPay(JobKind k, int level, float metres, float seconds);
float jobLimit(JobKind k, int level, float expect);      // the seconds given for it

// ---- doing it -------------------------------------------------------------------
class Job {
public:
    static std::unique_ptr<Job> make(JobKind k);
    virtual ~Job() = default;
    void start(const JobWorld& w, const JobOffer& o, const JobFeed& f);
    void update(const JobFeed& f);
    void abandon();
    const JobState& state() const { return m; }
    const JobOffer& offer() const { return m_offer; }

protected:
    virtual void begin(const JobFeed&) {}
    virtual void step(const JobFeed& f) = 0;
    // The clock ran out. The kinds that can live with that say so.
    virtual void timeUp() { fail(JobFail::TimeUp); }

    void fail(JobFail why);
    void finish(float quality);
    void say(const std::string& s) { m.note = s; }
    void earn(const std::string& what, int dollars, bool kept = false);
    void clock(float seconds) { m.timeLeft = m.timeFull = seconds; }
    void stopClock() { m.timeLeft = -1.0f; }
    void aimAt(const JobSpot& s, bool driving);
    void noTarget() { m.hasTarget = false; }
    bool pulledUp(const JobFeed& f, const JobSpot& s) const;
    bool standsAt(const JobFeed& f, const Vec3& p, float reach = jobtune::kHandReach) const;
    // True once `on` has held for `need` seconds.
    bool hold(const JobFeed& f, bool on, float need);
    void prop(JobThing t, const Vec3& p, float yaw = 0.0f, int id = 0) { m.props.push_back({ t, p, yaw, id }); }
    const JobSpot& stop(int i) const { return m_offer.stops[(size_t)i]; }
    int  stops() const { return (int)m_offer.stops.size(); }

    const JobWorld* m_world = nullptr;
    JobOffer m_offer;
    JobState m;
    JobRand  m_rng{ 1 };
    Vec3     m_was;                   // the feed's position a frame ago
private:
    float m_held = 0.0f;
    bool  m_first = true;
};
std::unique_ptr<Job> makeWheelJob(JobKind k);       // JobsWheel.cpp: cab, parcels, bus, tow
std::unique_ptr<Job> makeFootJob(JobKind k);        // JobsFoot.cpp: courier, papers, harbour, finds
std::unique_ptr<Job> makeSightJob(JobKind k);       // JobsSight.cpp: guide, photo
std::unique_ptr<Job> makeRaceJob(JobKind k);        // JobsRace.cpp: race, time trial
std::unique_ptr<Job> makeCardsJob();                // JobsCards.cpp

// ---- the table ------------------------------------------------------------------
// The odds, apart from the job so that a test can count them. The house keeps
// nothing: an answer pays the stake divided by its chance.
namespace jobcards {
struct Deck {
    uint8_t card[52] = {};            // rank 2..14 in the low four bits, suit above
    int     next = 0;
    void    shuffle(JobRand& r);
    int     draw() { return next < 52 ? card[next++] : 0; }
    int     left() const { return 52 - next; }
};
inline int rank(int card) { return card & 15; }
// Of the cards still in the deck: how likely the next one is higher, or lower.
// A pair is neither, and the stake stays as it was.
void  highLowChances(const Deck& d, int shown, float& higher, float& lower, float& same);
float highLowPays(float win, float same);           // for each dollar in the pot
float diceChance(int answer);                       // 0 under seven, 1 seven, 2 over
float dicePays(int answer);
}

// ---- what is remembered ----------------------------------------------------------
struct JobRecord {
    int   done = 0, failed = 0, abandoned = 0, streak = 0, bestStreak = 0;
    int   xp = 0, earned = 0, bestPay = 0;
    float seconds = 0.0f, metres = 0.0f, bestQuality = 0.0f;
    int   level() const;
    float toNext() const;             // 0..1 of the way to the next level
};
struct JobRouteRecord { int route = 0; float seconds = 0.0f; };

class JobCareer {
public:
    static constexpr int kVersion = 1;
    JobRecord record[kJobKinds];
    int  reputation = 0, earned = 0, day = 1;
    uint64_t found = 0;               // a bit for each hidden thing
    std::vector<JobRouteRecord> routes;
    // How many of today's offers in a slot are used up.
    static constexpr int kSlots = 3;
    int  used[kJobKinds][kSlots] = {};
    uint32_t hands = 0;               // tables sat down at, so a loaded game deals anew

    bool unlocked(JobKind k) const { return reputation >= jobtune::kUnlock[(int)k]; }
    int  foundCount() const;
    float best(int route) const;      // 0: none
    // Books a finished job. True when it went up a level.
    bool book(const JobOffer& o, const JobState& s);
    void newDay(int to);
    const char* rankName() const;

    std::string save() const;
    // Lines it does not know are passed over, numbers out of range are pulled in.
    // Text that is not a career, or is from a newer game, changes nothing.
    bool load(const std::string& text, std::string& error);
};

// ---- the one the game holds --------------------------------------------------------
enum class JobRefusal : int { None = 0, Busy, Locked, Taken, WrongHour, NoTime, NoMoney, Nothing };
const char* jobRefusalText(JobRefusal r);

class JobCenter {
public:
    JobWorld  world;
    JobCareer career;

    // Once, when the district stands.
    void build(const RoadNet& net, const CityMap& map, const NewYork& city, const CityFleet* fleet);
    // Every frame, whether there is work in hand or not: it also counts the days
    // and notices found things.
    void update(const JobFeed& f);

    const std::vector<JobOffer>& offers() const { return m_offers; }
    JobRefusal canTake(const JobOffer& o) const;
    JobRefusal take(int offer);
    JobRefusal take(const JobOffer& o);
    void abandon();
    bool working() const { return m_job && m_job->state().running(); }
    const JobState& state() const { return m_job ? m_job->state() : m_idle; }
    const JobOffer* offer() const { return m_job ? &m_job->offer() : nullptr; }
    // As the last frame told it: what the screens show.
    int   money() const { return m_feed.money; }
    float hour() const { return m_feed.hour; }

    // Dollars since the last call, to add to the wallet. Negative: a lost stake.
    int  takeMoney() { const int d = m_due; m_due = 0; return d; }
    // The job that has just ended, once: time for the summary.
    bool takeEnded() { const bool e = m_ended; m_ended = false; return e; }
    bool levelledUp() const { return m_levelUp; }
    // A line for the HUD about something found outside a job; empty after one call.
    std::string takeNote() { std::string s; s.swap(m_note); return s; }

    std::string save() const { return career.save(); }
    bool load(const std::string& text, std::string& error);
    // All offers of the day at once; update() does one kind a frame.
    void refreshAll();

private:
    void refresh(JobKind k);
    void settle();
    std::vector<JobOffer> m_offers;
    std::unique_ptr<Job> m_job;
    JobState m_idle;
    JobFeed  m_feed;
    float m_hour = -1.0f;
    int   m_due = 0;
    unsigned m_stale = 0;             // a bit for each kind whose offers are old
    bool  m_ended = false, m_levelUp = false, m_settled = true;
    std::string m_note;
};

} // namespace pm
